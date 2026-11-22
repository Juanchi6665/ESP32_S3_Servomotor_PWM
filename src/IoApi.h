#pragma once

#include "ActuatorBank.h"
#include "CloseSensor.h"
#include "HttpRoute.h"
#include "InputManager.h"
#include "JsonWriter.h"
#include "SecureWebServer.h"
#include "SettingsStore.h"
#include "TimeKeeper.h"

// API de entradas y salidas (E/S):
//   GET  /api/io   configuración de actuadores, entradas y sensor de cierre
//   POST /api/io   configuración COMPLETA de E/S (cada campo obligatorio):
//     a<N>name                      N = 0 servo, 1 relé 1, 2 relé 2
//     a<N>enabled, a<N>scheduled    N = 0 servo, 1 par de relés (el relé 2 sigue al 1)
//     a1activeLow, a2activeLow      nivel activo de cada módulo de relé
//     sensorEnabled                 sensor de cierre (GPIO5) habilitado: 1/0
//     i<N>name, i<N>holidays        N = 0..2 (entradas 1-3)
//     i<N>b<M> = "none" | "<open|close>,<return|high>"   M = 0 servo, 1 par de relés
//       return = con vuelta (BAJO hace la contraria); high = solo al pasar a ALTO
// Además aporta "actuators", "sensor" e "inputs" a /api/state (writeStatus).
class IoApi {
 public:
  IoApi(SettingsStore &settings, ActuatorBank &actuators, InputManager &inputs, CloseSensor &sensor,
        TimeKeeper &clock);

  void registerRoutes(SecureWebServer &server);
  void writeStatus(JsonWriter &json) const;

 private:
  esp_err_t getIo(http::Request &request);
  esp_err_t postIo(http::Request &request);
  esp_err_t sendIo(httpd_req_t *req, const Settings &cfg);

  SettingsStore &settings_;
  ActuatorBank &actuators_;
  InputManager &inputs_;
  CloseSensor &sensor_;
  TimeKeeper &clock_;
};
