// Control de apertura con servo (45/90/180/360°) — ESP32-S3 (4D Systems gen4-ESP32-S3 R8N16)
//
// Arquitectura (todo no bloqueante; loop() nunca espera):
//   ServoController  PWM LEDC 50 Hz en GPIO9 + rampa de velocidad.
//   DoorController   "abrir"/"cerrar" -> ángulos configurados; recuerda el estado.
//   Settings         ángulos, horario, días y fechas anuladas (NVS).
//   TimeKeeper       hora por NTP (Internet) o desde el navegador.
//   AlarmInput       entrada de alarma en GPIO4 con antirrebote.
//   FactoryReset     valores de fábrica: GPIO5 a GND 5 s (Wi-Fi) o 10 s (todo), o desde la web.
//   StatusLed        LED RGB de la placa (GPIO48): estado del AP y de la red Wi-Fi.
//   Scheduler        aplica horario, fechas anuladas y alarma.
//   WifiSupervisor   punto de acceso Wi-Fi propio (WPA2/WPA3) con reintentos.
//   StationManager   escaneo y conexión opcional a otra red (elegida desde la web).
//   WifiReport       toda la info del Wi-Fi por el monitor serie, al arrancar y en cada cambio.
//   WebAuth          contraseña (hash PBKDF2), sesión, CSRF y bloqueo por IP.
//   SecureWebServer  HTTPS (TLS 1.2, ECDSA P-256) con esp_https_server de ESP-IDF.
//
// Antes de compilar: genera include/secrets.h (ver README.md).

#include <Arduino.h>
#include <ESPmDNS.h>
#include <esp_heap_caps.h>

#include "AlarmInput.h"
#include "DoorController.h"
#include "FactoryReset.h"
#include "Scheduler.h"
#include "SecureWebServer.h"
#include "ServoController.h"
#include "Settings.h"
#include "StationManager.h"
#include "StatusLed.h"
#include "TimeKeeper.h"
#include "WebAuth.h"
#include "WifiReport.h"
#include "WifiSupervisor.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "Falta include/secrets.h. Generalo con tools/generate_secrets.py (ver README.md)"
#endif
// El script define esta marca dentro del archivo: si no está, secrets.h
// está vacío, incompleto o escrito a mano con otro formato.
#ifndef SERVO_SECRETS_FORMAT
#error "include/secrets.h esta vacio o incompleto. Regeneralo con tools/generate_secrets.py --force"
#endif

namespace {

// ---------------------------------------------------------------- Ajustes ---
constexpr uint8_t kServoPin = 9;
// El tipo de servo (45/90/180/360°) y sus pulsos se eligen en la web
// (Ajustes → Servo) y se guardan en NVS. Debe ser un servo POSICIONAL: uno de
// "rotación continua" no puede ir a un ángulo.
constexpr float kServoSpeedDegPerSec = 120.0f;

// Entrada de la alarma: ALTO = cerrar, BAJO = abrir (ver AlarmInput.h y README).
constexpr uint8_t kAlarmPin = 4;

// Valores de fábrica con este pin a GND: soltar entre 5 y 10 s = solo Wi-Fi;
// mantener 10 s = todo.
constexpr uint8_t kFactoryResetPin = 5;
constexpr uint32_t kFactoryResetWifiHoldMs = 5000;
constexpr uint32_t kFactoryResetAllHoldMs = 10000;

// LED RGB de la placa (WS2812) que indica el estado del Wi-Fi. En la mayoría de
// placas ESP32-S3 N16R8 está en GPIO48; en algunas (DevKitC-1 v1.1) en GPIO38.
constexpr uint8_t kStatusLedPin = 48;
constexpr uint8_t kStatusLedBrightnessPct = 5;
constexpr StatusLed::Color kLedTurquoise = {64, 224, 208};  // AP encendido
constexpr StatusLed::Color kLedGreen = {0, 255, 0};         // AP apagado

// Punto de acceso. El nombre y la clave están en secrets.h.
constexpr uint8_t kApChannel = 6;
constexpr uint8_t kApMaxClients = 2;  // cuantos menos, menos superficie de ataque
constexpr bool kApWpa3Only = false;   // true = solo WPA3 (equipos antiguos no conectan)

// Con el ESP32 conectado a otra red, el AP se apaga (una red menos que atacar).
// Vuelve a encenderse solo si esa red falla, para no quedarte sin acceso.
constexpr bool kApOffWhenStationConnected = true;
constexpr uint32_t kApOffDelayMs = 60000;      // margen para ver la nueva dirección en la web
constexpr uint32_t kApRestoreDelayMs = 30000;  // red caída este tiempo -> AP de nuevo

// Nombre en la red: https://servo-esp32.local/ (mDNS). Debe coincidir con el
// --hostname de tools/generate_secrets.py para que el certificado sea válido.
constexpr char kHostname[] = "servo-esp32";

constexpr uint32_t kWebRetryInitialMs = 2000;
constexpr uint32_t kWebRetryMaxMs = 60000;
constexpr uint32_t kHeartbeatMs = 60000;

// --------------------------------------------------------------- Módulos ---
ServoController servo({kServoPin, kServoSpeedDegPerSec});
SettingsStore settings;
TimeKeeper timeKeeper;
AlarmInput alarmInput(kAlarmPin);
FactoryReset factoryReset(kFactoryResetPin, kFactoryResetWifiHoldMs, kFactoryResetAllHoldMs);
StatusLed statusLed(kStatusLedPin, kStatusLedBrightnessPct);
DoorController door(servo, settings);
Scheduler scheduler(settings, door, timeKeeper, alarmInput);

WifiSupervisor wifi({secrets::kWifiSsid, secrets::kWifiPassword, kHostname, kApChannel,
                     kApMaxClients, kApWpa3Only, kApOffWhenStationConnected, kApOffDelayMs,
                     kApRestoreDelayMs});
StationManager station;
WifiReport wifiReport(wifi, station);

WebAuth auth({secrets::kAdminSalt, sizeof(secrets::kAdminSalt), secrets::kAdminHash,
              secrets::kAdminPbkdf2Iterations});

SecureWebServer web({servo, door, settings, scheduler, timeKeeper, alarmInput, wifi, station, auth,
                     factoryReset},
                    {secrets::kServerCertPem, secrets::kServerKeyPem});

// Estado de las tareas periódicas de loop().
uint32_t webRetryDelayMs = kWebRetryInitialMs;
uint32_t lastWebAttemptMs = 0;
bool webAttempted = false;
uint32_t lastHeartbeatMs = 0;
bool consoleWasConnected = false;

bool stationConnected() {
  return station.status().link == StationManager::LinkState::Connected;
}

// Arranca el servidor cuando hay alguna red (AP propio u otra red). Si falla
// (p. ej. falta de RAM o certificado inválido), reintenta con espera creciente.
// Una vez en marcha atiende en todas las interfaces aunque el AP se apague.
void serviceWebServer(uint32_t now) {
  if (web.running() || (!wifi.ready() && !stationConnected())) return;
  if (webAttempted && now - lastWebAttemptMs < webRetryDelayMs) return;

  webAttempted = true;
  lastWebAttemptMs = now;
  if (!web.start()) {
    Serial.printf("[web] Reintento en %lu s\n", static_cast<unsigned long>(webRetryDelayMs / 1000));
    webRetryDelayMs = min(webRetryDelayMs * 2, kWebRetryMaxMs);
  }
}

// LED de estado del Wi-Fi:
//   AP encendido, nadie conectado      -> turquesa parpadeando lento
//   AP encendido, algún dispositivo    -> turquesa fijo
//   AP apagado, sin la otra red        -> verde parpadeando lento
//   AP apagado, conectado a otra red   -> verde fijo
// ("AP apagado" incluye cuando está reintentando arrancar tras un fallo.)
void serviceStatusLed(uint32_t now) {
  if (wifi.ready()) {
    statusLed.show(kLedTurquoise,
                   wifi.clientCount() > 0 ? StatusLed::Pattern::Solid : StatusLed::Pattern::SlowBlink,
                   now);
  } else {
    statusLed.show(kLedGreen,
                   stationConnected() ? StatusLed::Pattern::Solid : StatusLed::Pattern::SlowBlink, now);
  }
}

void serviceHeartbeat(uint32_t now) {
  if (now - lastHeartbeatMs < kHeartbeatMs) return;
  lastHeartbeatMs = now;
  char clock[20];
  TimeKeeper::format(timeKeeper.now(), clock, sizeof(clock));
  Serial.printf("[estado] %s puerta=%s servo=%u/%u ap=%s clientes=%u sta=%s heap=%u\n",
                clock[0] != '\0' ? clock : "(sin hora)", DoorController::stateName(door.state()),
                servo.currentAngle(), servo.targetAngle(),
                wifi.ready() ? "ok" : wifi.state() == WifiSupervisor::State::Off ? "apagado" : "caido",
                wifi.clientCount(), StationManager::linkStateName(station.status().link),
                static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)));
}

void printSummary() {
  const Settings cfg = settings.get();
  char clock[20];
  TimeKeeper::format(timeKeeper.now(), clock, sizeof(clock));

  wifiReport.print("monitor conectado", web.running());  // toda la info del Wi-Fi

  Serial.println("========== Control de apertura ==========");
  Serial.printf("Hora            : %s (%s)\n", clock[0] != '\0' ? clock : "sin sincronizar",
                TimeKeeper::sourceName(timeKeeper.source()));
  Serial.printf("Servo           : tipo %u grados, pulsos %u-%u us, GPIO%u %s\n", cfg.servoRange,
                cfg.minPulseUs, cfg.maxPulseUs, kServoPin, servo.ready() ? "PWM OK" : "PWM ERROR");
  Serial.printf("Puerta          : %s, %u/%u grados (abierto %u, cerrado %u)\n",
                DoorController::stateName(door.state()), servo.currentAngle(), servo.targetAngle(),
                cfg.openAngle, cfg.closedAngle);
  Serial.printf("Horario         : %s, abre %02u:%02u, cierra %02u:%02u, %u fecha(s) anulada(s)\n",
                cfg.scheduleEnabled ? "ACTIVO" : "desactivado", cfg.openMinute / 60,
                cfg.openMinute % 60, cfg.closeMinute / 60, cfg.closeMinute % 60, cfg.holidayCount);
  Serial.printf("Alarma          : GPIO%u %s\n", kAlarmPin,
                alarmInput.high() ? "ALTO (puesta)" : "BAJO (quitada)");
  Serial.printf("Valores fabrica : GPIO%u a GND %lu s = solo Wi-Fi, %lu s = todo (o desde la web)\n",
                kFactoryResetPin, static_cast<unsigned long>(kFactoryResetWifiHoldMs / 1000),
                static_cast<unsigned long>(kFactoryResetAllHoldMs / 1000));
  Serial.printf("Memoria libre   : interna %u B, PSRAM %u B\n",
                static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),
                static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
  Serial.println("=========================================");
}

// La consola USB nativa del ESP32-S3 descarta lo escrito mientras el PC no
// tiene el puerto abierto, así que los mensajes del arranque se pierden si el
// monitor se abre después. Por eso, al detectar que el monitor se conecta,
// se imprime un resumen del estado (sin bloquear el arranque esperándolo).
void serviceConsole() {
  const bool connected = static_cast<bool>(Serial);
  if (connected && !consoleWasConnected) printSummary();
  consoleWasConnected = connected;
}

}  // namespace

void setup() {
  Serial.begin(115200);  // consola USB nativa del ESP32-S3 (no esperamos al monitor)

  Serial.println("Iniciando ServoMatic");
  const uint32_t now = millis();
  statusLed.begin();   // LED apagado hasta que haya estado de Wi-Fi
  settings.begin();
  timeKeeper.setOffsetMinutes(settings.get().tzOffsetMin);
  door.begin(now);     // coloca el servo en el último estado guardado
  alarmInput.begin();
  factoryReset.begin();
  wifi.begin(now);     // primero el AP: fija el modo AP+STA
  station.begin(now);  // después la red cliente guardada (si hay)
  timeKeeper.begin();  // SNTP: necesita la pila de red ya iniciada

  // mDNS: anuncia "servo-esp32.local" en las redes a las que esté conectado,
  // para entrar sin saber la IP que le dio el router.
  if (MDNS.begin(kHostname)) {
    MDNS.addService("https", "tcp", 443);
  } else {
    Serial.println("[mdns] No se pudo iniciar mDNS (se puede entrar por IP)");
  }
  lastHeartbeatMs = now;
}

void loop() {
  const uint32_t now = millis();
  servo.update(now);
  scheduler.update(now);
  station.update(now);
  {
    const StationManager::LinkState link = station.status().link;
    wifi.update(now, link == StationManager::LinkState::Connected,
                link != StationManager::LinkState::Idle);
  }
  serviceWebServer(now);
  serviceStatusLed(now);
  wifiReport.update(now, web.running());  // informe del Wi-Fi al arrancar y en cada cambio
  serviceHeartbeat(now);
  serviceConsole();
  factoryReset.update(now);
  delay(1);  // cede la CPU a las tareas de Wi-Fi/HTTPS; no detiene la lógica
}
