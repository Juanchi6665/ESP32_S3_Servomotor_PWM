#pragma once

#include "HttpRoute.h"
#include "JsonWriter.h"
#include "SecureWebServer.h"
#include "StationManager.h"
#include "WifiSupervisor.h"

// API de la red Wi-Fi cliente (el ESP32 conectado a otra red):
//   GET  /api/wifi/networks   resultado del último escaneo (la web lo sondea)
//   POST /api/wifi/scan       inicia un escaneo
//   POST /api/wifi/connect    ssid + password (se prueban antes de guardarse)
//   POST /api/wifi/forget     olvida la red guardada
// Además aporta "clients", "ap" y "sta" a /api/state (writeStatus).
//
// Solo deja peticiones en StationManager: la radio se toca en su update().
class WifiApi {
 public:
  WifiApi(WifiSupervisor &ap, StationManager &station);

  void registerRoutes(SecureWebServer &server);
  void writeStatus(JsonWriter &json) const;

 private:
  esp_err_t getNetworks(http::Request &request);
  esp_err_t postScan(http::Request &request);
  esp_err_t postConnect(http::Request &request);
  esp_err_t postForget(http::Request &request);

  WifiSupervisor &ap_;
  StationManager &station_;
};
