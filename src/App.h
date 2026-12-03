#pragma once

#include <Arduino.h>

#include "ActuatorBank.h"
#include "CloseSensor.h"
#include "DoorController.h"
#include "Ds3231.h"
#include "FactoryReset.h"
#include "FirmwareUpdater.h"
#include "IoApi.h"
#include "InputManager.h"
#include "PanelApi.h"
#include "RelayPair.h"
#include "Scheduler.h"
#include "SecureWebServer.h"
#include "ServoController.h"
#include "SettingsApi.h"
#include "SettingsStore.h"
#include "StationManager.h"
#include "StatusLed.h"
#include "SystemApi.h"
#include "TimeKeeper.h"
#include "UserAccount.h"
#include "WebAuth.h"
#include "WifiApi.h"
#include "WifiReport.h"
#include "WifiSupervisor.h"

// La aplicación completa: es dueña de todos los módulos, los crea en orden de
// dependencias, los arranca y los actualiza desde loop() sin bloquear.
// main.cpp solo aporta la configuración de hardware (pines, tiempos, secretos).
//
//   ServoController  PWM LEDC 50 Hz + rampa de velocidad.
//   DoorController   actuador servo: "abrir"/"cerrar" -> ángulos; recuerda el estado.
//   RelayPair        par de salidas por pulsos (abrir = relé 1, cerrar = relé 2; relé o PWM).
//   CloseSensor      sensor de cierre (GPIO5, activado = BAJO).
//   ActuatorBank     servo + par de relés: única puerta de entrada de las órdenes
//                    (habilitado y enclavamiento de cierre con cierres pendientes).
//   SettingsStore    servo, horario, fechas anuladas, actuadores y entradas (NVS).
//   Ds3231           reloj con pila por I2C (GPIO8/9): hora en UTC sin alimentación.
//   TimeKeeper       hora por NTP (Internet), desde el navegador o del DS3231 (por ese orden).
//   InputManager     3 entradas digitales -> órdenes a los actuadores asociados.
//   FactoryReset     valores de fábrica por pin o desde la web.
//   StatusLed        LED RGB de la placa: alarma, apertura y puerta (LedRules), botón de fábrica.
//   Scheduler        aplica el horario a los actuadores que lo tienen activado.
//   WifiSupervisor   punto de acceso Wi-Fi propio (WPA2/WPA3) con reintentos.
//   StationManager   escaneo y conexión opcional a otra red (elegida desde la web).
//   WifiReport       toda la info del Wi-Fi por el monitor serie.
//   UserAccount      contraseña de "Usuario" (solo Control), hash PBKDF2 en NVS.
//   WebAuth          Admin y Usuario: contraseña (PBKDF2), sesiones, CSRF y bloqueo por IP.
//   SecureWebServer  HTTPS (TLS 1.2, ECDSA P-256) con esp_https_server + router.
//   *Api             controladores de la API web (registran sus rutas en el servidor).
class App {
 public:
  struct Config {
    ServoController::Config servo;
    uint8_t inputPins[kInputCount];  // entradas digitales configurables (pull-up)
    uint8_t relay1Pin;
    uint8_t relay2Pin;
    uint8_t closeSensorPin;          // sensor de cierre (pull-up, activado = BAJO)
    uint8_t rtcSdaPin;               // DS3231 (I2C)
    uint8_t rtcSclPin;
    uint8_t factoryResetPin;
    uint32_t factoryResetWifiHoldMs;  // soltar entre este tiempo y el siguiente = solo Wi-Fi
    uint32_t factoryResetAllHoldMs;   // mantener hasta aquí = todo
    uint8_t statusLedPin;  // brillo y modo noche: en Settings (web)
    WifiSupervisor::Config wifi;
    WebAuth::Credentials admin;
    SecureWebServer::TlsMaterial tls;
  };

  explicit App(const Config &config);

  void begin();                 // desde setup()
  void update(uint32_t nowMs);  // desde loop(); nunca bloquea

 private:
  static constexpr uint32_t kHeartbeatMs = 60000;
  // El LED se decide cada 100 ms (copiar Settings en cada vuelta de loop() sería
  // caro); el parpadeo lo temporiza StatusLed en cada vuelta.
  static constexpr uint32_t kLedEvalMs = 100;

  void updateStatusLed(uint32_t nowMs);
  led_rules::Inputs ledInputs(uint32_t nowMs, const Settings &cfg) const;
  void printHeartbeat(uint32_t nowMs);
  void printSummary();
  void serviceConsole();

  const Config config_;

  // El orden de declaración es el de construcción: cada módulo después de
  // aquellos de los que depende (las referencias se pasan en el constructor).
  ServoController servo_;
  SettingsStore settings_;
  Ds3231 rtc_;
  TimeKeeper clock_;
  FactoryReset factoryReset_;
  StatusLed statusLed_;
  DoorController door_;
  RelayPair relays_;
  CloseSensor closeSensor_;
  ActuatorBank actuators_;
  InputManager inputs_;
  Scheduler scheduler_;
  WifiSupervisor wifi_;
  StationManager station_;
  WifiReport wifiReport_;
  UserAccount users_;
  WebAuth auth_;
  SecureWebServer web_;
  FirmwareUpdater firmware_;
  SystemApi systemApi_;
  WifiApi wifiApi_;
  SettingsApi settingsApi_;
  IoApi ioApi_;
  PanelApi panelApi_;

  uint32_t lastHeartbeatMs_ = 0;
  // LED (solo loop()).
  uint32_t ledBootMs_ = 0;  // inicio de la prueba de colores
  uint32_t lastLedEvalMs_ = 0;
  bool ledEvaluated_ = false;
  led_rules::Output led_{led_rules::Color::Off, led_rules::Pattern::Solid, ""};
  bool consoleWasConnected_ = false;
};
