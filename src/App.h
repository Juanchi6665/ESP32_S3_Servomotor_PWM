#pragma once

#include <Arduino.h>

#include "AlarmInput.h"
#include "DoorController.h"
#include "FactoryReset.h"
#include "FirmwareUpdater.h"
#include "PanelApi.h"
#include "Scheduler.h"
#include "SecureWebServer.h"
#include "ServoController.h"
#include "SettingsApi.h"
#include "SettingsStore.h"
#include "StationManager.h"
#include "StatusLed.h"
#include "SystemApi.h"
#include "TimeKeeper.h"
#include "WebAuth.h"
#include "WifiApi.h"
#include "WifiReport.h"
#include "WifiSupervisor.h"

// La aplicación completa: es dueña de todos los módulos, los crea en orden de
// dependencias, los arranca y los actualiza desde loop() sin bloquear.
// main.cpp solo aporta la configuración de hardware (pines, tiempos, secretos).
//
//   ServoController  PWM LEDC 50 Hz + rampa de velocidad.
//   DoorController   "abrir"/"cerrar" -> ángulos configurados; recuerda el estado.
//   SettingsStore    ángulos, horario, días y fechas anuladas (NVS).
//   TimeKeeper       hora por NTP (Internet) o desde el navegador.
//   AlarmInput       entrada de alarma con antirrebote.
//   FactoryReset     valores de fábrica por pin o desde la web.
//   StatusLed        LED RGB de la placa: estado del AP y de la red Wi-Fi.
//   Scheduler        aplica horario, fechas anuladas y alarma.
//   WifiSupervisor   punto de acceso Wi-Fi propio (WPA2/WPA3) con reintentos.
//   StationManager   escaneo y conexión opcional a otra red (elegida desde la web).
//   WifiReport       toda la info del Wi-Fi por el monitor serie.
//   WebAuth          contraseña (hash PBKDF2), sesión, CSRF y bloqueo por IP.
//   SecureWebServer  HTTPS (TLS 1.2, ECDSA P-256) con esp_https_server + router.
//   *Api             controladores de la API web (registran sus rutas en el servidor).
class App {
 public:
  struct Config {
    ServoController::Config servo;
    uint8_t alarmPin;
    uint8_t factoryResetPin;
    uint32_t factoryResetWifiHoldMs;  // soltar entre este tiempo y el siguiente = solo Wi-Fi
    uint32_t factoryResetAllHoldMs;   // mantener hasta aquí = todo
    uint8_t statusLedPin;
    uint8_t statusLedBrightnessPct;
    StatusLed::Color ledApOn;   // color con el AP encendido
    StatusLed::Color ledApOff;  // color con el AP apagado
    WifiSupervisor::Config wifi;
    WebAuth::Credentials admin;
    SecureWebServer::TlsMaterial tls;
  };

  explicit App(const Config &config);

  void begin();                 // desde setup()
  void update(uint32_t nowMs);  // desde loop(); nunca bloquea

 private:
  static constexpr uint32_t kHeartbeatMs = 60000;

  bool stationConnected() const;
  void updateStatusLed(uint32_t nowMs);
  void printHeartbeat(uint32_t nowMs);
  void printSummary();
  void serviceConsole();

  const Config config_;

  // El orden de declaración es el de construcción: cada módulo después de
  // aquellos de los que depende (las referencias se pasan en el constructor).
  ServoController servo_;
  SettingsStore settings_;
  TimeKeeper clock_;
  AlarmInput alarm_;
  FactoryReset factoryReset_;
  StatusLed statusLed_;
  DoorController door_;
  Scheduler scheduler_;
  WifiSupervisor wifi_;
  StationManager station_;
  WifiReport wifiReport_;
  WebAuth auth_;
  SecureWebServer web_;
  FirmwareUpdater firmware_;
  SystemApi systemApi_;
  WifiApi wifiApi_;
  SettingsApi settingsApi_;
  PanelApi panelApi_;

  uint32_t lastHeartbeatMs_ = 0;
  bool consoleWasConnected_ = false;
};
