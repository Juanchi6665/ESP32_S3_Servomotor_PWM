// Control de apertura con servo (45/90/180/360°) — ESP32-S3 (4D Systems gen4-ESP32-S3 R8N16)
//
// Este archivo solo contiene la configuración de hardware (pines, tiempos y
// secretos). La lógica está en App (src/App.h): crea los módulos, los arranca
// y los actualiza sin bloquear; loop() nunca espera.
//
// Antes de compilar: genera include/secrets.h (ver README.md).

#include <Arduino.h>

#include "App.h"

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

// Inicializadores designados (.campo = valor): deben ir en el orden en que
// están declarados los campos en cada struct.
const App::Config kConfig{
    .servo = {.pin = kServoPin, .maxSpeedDegPerSec = kServoSpeedDegPerSec},
    .alarmPin = kAlarmPin,
    .factoryResetPin = kFactoryResetPin,
    .factoryResetWifiHoldMs = kFactoryResetWifiHoldMs,
    .factoryResetAllHoldMs = kFactoryResetAllHoldMs,
    .statusLedPin = kStatusLedPin,
    .statusLedBrightnessPct = kStatusLedBrightnessPct,
    .ledApOn = kLedTurquoise,
    .ledApOff = kLedGreen,
    .wifi = {.ssid = secrets::kWifiSsid,
             .password = secrets::kWifiPassword,
             .hostname = kHostname,
             .channel = kApChannel,
             .maxClients = kApMaxClients,
             .wpa3Only = kApWpa3Only,
             .offWhenStationConnected = kApOffWhenStationConnected,
             .offDelayMs = kApOffDelayMs,
             .restoreDelayMs = kApRestoreDelayMs},
    .admin = {.salt = secrets::kAdminSalt,
              .saltLen = sizeof(secrets::kAdminSalt),
              .hash = secrets::kAdminHash,
              .iterations = secrets::kAdminPbkdf2Iterations},
    .tls = {.certPem = secrets::kServerCertPem, .keyPem = secrets::kServerKeyPem},
};

App app(kConfig);

}  // namespace

void setup() {
  Serial.begin(115200);  // consola USB nativa del ESP32-S3 (no esperamos al monitor)
  Serial.println("Iniciando ServoMatic");
  app.begin();
}

void loop() {
  app.update(millis());
  // Cede la CPU a las tareas de Wi-Fi/HTTPS. 5 ms (~200 vueltas/s) sobran: el
  // servo avanza cada 20 ms y el antirrebote necesita 100 ms estables.
  delay(5);
}
