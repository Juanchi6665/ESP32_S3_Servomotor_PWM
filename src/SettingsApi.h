#pragma once

#include "DoorController.h"
#include "HttpRoute.h"
#include "SecureWebServer.h"
#include "SettingsStore.h"
#include "TimeKeeper.h"

// API de configuración:
//   GET  /api/settings   configuración guardada
//   POST /api/settings   configuración COMPLETA (cada campo obligatorio y validado)
//   POST /api/time       hora y zona horaria del navegador (la web la envía sola)
class SettingsApi {
 public:
  SettingsApi(SettingsStore &settings, DoorController &door, TimeKeeper &clock);

  void registerRoutes(SecureWebServer &server);

 private:
  esp_err_t getSettings(http::Request &request);
  esp_err_t postSettings(http::Request &request);
  esp_err_t postTime(http::Request &request);
  esp_err_t sendSettings(httpd_req_t *req, const Settings &cfg);

  SettingsStore &settings_;
  DoorController &door_;
  TimeKeeper &clock_;
};
