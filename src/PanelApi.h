#pragma once

#include "AlarmInput.h"
#include "DoorController.h"
#include "HttpRoute.h"
#include "Scheduler.h"
#include "SecureWebServer.h"
#include "ServoController.h"
#include "SettingsStore.h"
#include "SystemApi.h"
#include "TimeKeeper.h"
#include "WebAuth.h"
#include "WifiApi.h"

// API del panel de control:
//   GET  /api/state   estado general (puerta, hora, alarma, próxima acción, Wi-Fi...)
//   POST /api/door    action=open|close|manual (+ angle)
// Las secciones de Wi-Fi y del botón de fábrica las escriben WifiApi y SystemApi.
class PanelApi {
 public:
  struct Services {
    ServoController &servo;
    DoorController &door;
    SettingsStore &settings;
    Scheduler &scheduler;
    TimeKeeper &clock;
    AlarmInput &alarm;
    const WebAuth &auth;  // solo para entregar el token CSRF a la web
    WifiApi &wifi;
    SystemApi &system;
  };

  explicit PanelApi(const Services &services);

  void registerRoutes(SecureWebServer &server);

 private:
  static constexpr uint32_t kMinCommandGapMs = 40;  // freno anti-inundación de órdenes

  esp_err_t getState(http::Request &request);
  esp_err_t postDoor(http::Request &request);
  esp_err_t sendState(httpd_req_t *req);

  Services s_;
  uint32_t lastCommandMs_ = 0;  // solo la tarea HTTPS
};
