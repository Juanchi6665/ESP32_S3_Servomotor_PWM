#pragma once

#include "ActuatorBank.h"
#include "DoorController.h"
#include "HttpRoute.h"
#include "IoApi.h"
#include "Scheduler.h"
#include "SecureWebServer.h"
#include "ServoController.h"
#include "SettingsStore.h"
#include "SystemApi.h"
#include "TimeKeeper.h"
#include "WebAuth.h"
#include "WifiApi.h"

// API del panel de control:
//   GET  /api/state   estado general (servo, actuadores, entradas, hora, próxima acción, Wi-Fi...)
//   POST /api/door    action=open|close|manual (+ angle)
//                     target=servo|relay1|relay2|all (todos los habilitados); por defecto servo.
//                     manual solo con el servo. Actuador deshabilitado -> 409.
//                     Responde el estado + "command": [{id, name, result}] con result =
//                     done | already_open | already_closed | pending | disabled.
// Las secciones de E/S, Wi-Fi y sistema las escriben IoApi, WifiApi y SystemApi.
// Las dos rutas las puede usar "Usuario" (solo Control): a él /api/state le da
// "role":"user" y omite Wi-Fi y sistema (valores de fábrica, firmware, usuarios).
class PanelApi {
 public:
  struct Services {
    ServoController &servo;
    DoorController &door;   // posición manual y última acción del servo
    ActuatorBank &actuators;  // abrir/cerrar (respeta "habilitado")
    SettingsStore &settings;
    Scheduler &scheduler;
    TimeKeeper &clock;
    const WebAuth &auth;  // solo para entregar el token CSRF de la sesión a la web
    WifiApi &wifi;
    SystemApi &system;
    IoApi &io;
  };

  explicit PanelApi(const Services &services);

  void registerRoutes(SecureWebServer &server);

 private:
  static constexpr uint32_t kMinCommandGapMs = 40;  // freno anti-inundación de órdenes

  esp_err_t getState(http::Request &request);
  esp_err_t postDoor(http::Request &request);
  // Resultado de una orden por actuador (solo los que la recibieron).
  struct CommandReport {
    bool present[kCommandableCount] = {};
    CommandResult results[kCommandableCount] = {};
  };

  // `report` != nullptr: añade "command": [{id, name, result}] (respuesta a /api/door).
  esp_err_t sendState(const http::Request &request, const CommandReport *report = nullptr);

  Services s_;
  uint32_t lastCommandMs_ = 0;  // solo la tarea HTTPS
};
