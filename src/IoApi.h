#pragma once

#include "ActuatorBank.h"
#include "CloseSensor.h"
#include "HttpRoute.h"
#include "InputManager.h"
#include "JsonWriter.h"
#include "RelayPair.h"
#include "SecureWebServer.h"
#include "SettingsStore.h"
#include "TimeKeeper.h"

// API de entradas y salidas (E/S):
//   GET  /api/io   configuración de actuadores, entradas y sensor de cierre
//   POST /api/io   configuración COMPLETA de E/S (cada campo obligatorio):
//     a<N>name                      N = 0 servo, 1 relé 1, 2 relé 2
//     a<N>enabled, a<N>scheduled    N = 0 servo, 1 par de relés (el relé 2 = salida de cerrar)
//     a1activeLow, a2activeLow      nivel activo de cada módulo de relé (solo tipo relé)
//     sensorEnabled                 sensor de cierre (GPIO5) habilitado: 1/0
//     sensorOpenLow                 1 = puerta ABIERTA con el pin en BAJO; 0 = CERRADA (defecto)
//     i<N>name, i<N>enabled, i<N>activeLow, i<N>holidays   N = 0..2 (entradas 1-3)
//       activeLow = 1: la entrada está activa con el pin en BAJO (0: en ALTO)
//     i<N>b<M> = "none" | "<open|close>,<return|high>"   M = 0 servo, 1 par de relés
//       return = con vuelta (al desactivarse, la contraria); high = solo al activarse
//     pkind = relay | pwm           tipo de las dos salidas del par
//     popen, pclose                 tiempos de los pulsos en DÉCIMAS de segundo (1-6000)
//     psame                         1 = cerrar usa el tiempo de apertura
//     phz, pduty, pramp             PWM: Hz (100-40000), % (1-100), ms de rampa (0-10000)
//     pmode = wait | return | cut   orden contraria durante un pulso: esperar al final,
//                                   volver lo recorrido o cortar y pulso completo
// Además aporta "actuators", "pulse", "relayLast", "sensor" e "inputs" a /api/state (writeStatus).
class IoApi {
 public:
  IoApi(SettingsStore &settings, ActuatorBank &actuators, RelayPair &relays, InputManager &inputs,
        CloseSensor &sensor, TimeKeeper &clock);

  void registerRoutes(SecureWebServer &server);
  void writeStatus(JsonWriter &json) const;

 private:
  esp_err_t getIo(http::Request &request);
  esp_err_t postIo(http::Request &request);
  esp_err_t sendIo(httpd_req_t *req, const Settings &cfg);

  SettingsStore &settings_;
  ActuatorBank &actuators_;
  RelayPair &relays_;
  InputManager &inputs_;
  CloseSensor &sensor_;
  TimeKeeper &clock_;
};
