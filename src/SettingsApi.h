#pragma once

#include "ActuatorBank.h"
#include "HttpRoute.h"
#include "SecureWebServer.h"
#include "SettingsStore.h"
#include "TimeKeeper.h"

// API de configuración:
//   GET  /api/settings   configuración guardada
//   POST /api/settings   configuración COMPLETA (cada campo obligatorio y validado)
//   POST /api/time       hora y zona horaria del navegador (la web la envía sola)
//   POST /api/led        LED de estado: brightness (0-100), nightOff (0|1),
//                        nightFrom y nightTo (HH:MM, hora local). Responde como GET /api/settings.
class SettingsApi {
 public:
  SettingsApi(SettingsStore &settings, ActuatorBank &actuators, TimeKeeper &clock);

  void registerRoutes(SecureWebServer &server);

 private:
  esp_err_t getSettings(http::Request &request);
  esp_err_t postSettings(http::Request &request);
  esp_err_t postTime(http::Request &request);
  esp_err_t postLed(http::Request &request);
  esp_err_t sendSettings(httpd_req_t *req, const Settings &cfg);

  SettingsStore &settings_;
  ActuatorBank &actuators_;
  TimeKeeper &clock_;
};
