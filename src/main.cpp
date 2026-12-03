// Control de apertura con servo y relés — ESP32-S3 (placa HW-678, clon DevKitC-1, N16R8)
//
// Este archivo solo contiene la configuración de hardware (pines, tiempos y
// secretos). La lógica está en App (src/App.h): crea los módulos, los arranca
// y los actualiza sin bloquear; loop() nunca espera.
//
// PINES: antes de cambiar uno, consulta docs/PINOUT.md (mapa de la placa y
// restricciones). Al final de este bloque, un static_assert comprueba que todos
// sean GPIO recomendados y que no se repita ninguno.
//
// Antes de compilar: genera include/secrets.h (ver README.md).

#include <Arduino.h>

#include "App.h"
#include "BoardPins.h"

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
// Señal del servo: J1 pin 20, junto a 5V (pin 21) y GND (pin 22).
constexpr uint8_t kServoPin = 14;
// El tipo de servo (45/90/180/360°) y sus pulsos se eligen en la web
// (Ajustes → Servo) y se guardan en NVS. Debe ser un servo POSICIONAL: uno de
// "rotación continua" no puede ir a un ángulo.
constexpr float kServoSpeedDegPerSec = 120.0f;

// Entradas digitales configurables (pull-up interno; señal de 3,3 V como máximo).
// Qué hace cada una se configura en la web (pestaña E/S). La 1 es la antigua
// "alarma". J1 pines 04, 06 y 07.
constexpr uint8_t kInput1Pin = 4;
constexpr uint8_t kInput2Pin = 6;
constexpr uint8_t kInput3Pin = 7;

// Sensor de cierre (J1 pin 05): activado = BAJO (contacto a GND). Con él
// habilitado en la web, el servo y los relés solo cierran con el sensor activado.
constexpr uint8_t kCloseSensorPin = 5;

// Par de salidas por pulsos (IN de un módulo de relé o gate de un MOSFET, según
// el tipo elegido en la web): J1 pines 10-11. Abrir = pulso en la 1, cerrar = en la 2.
constexpr uint8_t kRelay1Pin = 17;
constexpr uint8_t kRelay2Pin = 18;

// Reloj DS3231 (I2C, dirección 0x68): J1 pines 12 (GPIO8, SDA) y 15 (GPIO9, SCL).
// Alimentar el módulo a 3,3 V: sus pull-up de SDA/SCL van a su VCC.
constexpr uint8_t kRtcSdaPin = 8;
constexpr uint8_t kRtcSclPin = 9;

// Valores de fábrica con este pin a GND (J1 pin 19): soltar entre 5 y 10 s =
// solo Wi-Fi; mantener 10 s = todo.
constexpr uint8_t kFactoryResetPin = 13;
constexpr uint32_t kFactoryResetWifiHoldMs = 5000;
constexpr uint32_t kFactoryResetAllHoldMs = 10000;

// LED RGB integrado (WS2812) que indica el estado del Wi-Fi: GPIO48 en la
// mayoría de lotes de la HW-678; en algunos, GPIO38.
constexpr uint8_t kStatusLedPin = 48;

// Comprobación de pines contra docs/PINOUT.md.
constexpr uint8_t kUsedPins[] = {kServoPin,  kInput1Pin, kInput2Pin, kInput3Pin,       kCloseSensorPin, kRelay1Pin,
                                 kRelay2Pin, kRtcSdaPin, kRtcSclPin, kFactoryResetPin, kStatusLedPin};
static_assert(board::allDistinct(kUsedPins), "Hay un GPIO asignado dos veces (ver docs/PINOUT.md)");
static_assert(board::isGeneralPurpose(kServoPin) && board::isGeneralPurpose(kInput1Pin) &&
                  board::isGeneralPurpose(kInput2Pin) && board::isGeneralPurpose(kInput3Pin) &&
                  board::isGeneralPurpose(kCloseSensorPin) && board::isGeneralPurpose(kRelay1Pin) &&
                  board::isGeneralPurpose(kRelay2Pin) && board::isGeneralPurpose(kRtcSdaPin) &&
                  board::isGeneralPurpose(kRtcSclPin) && board::isGeneralPurpose(kFactoryResetPin),
              "GPIO no recomendado para esta placa: consulta docs/PINOUT.md");
static_assert(board::isOnboardRgbLed(kStatusLedPin), "El LED de estado es el RGB integrado (48 o 38)");
constexpr uint8_t kStatusLedBrightnessPct = 5; // brillo máximo = 100 (0 = apagado)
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
    .inputPins = {kInput1Pin, kInput2Pin, kInput3Pin},
    .relay1Pin = kRelay1Pin,
    .relay2Pin = kRelay2Pin,
    .closeSensorPin = kCloseSensorPin,
    .rtcSdaPin = kRtcSdaPin,
    .rtcSclPin = kRtcSclPin,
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
