#pragma once

#include "FactoryReset.h"
#include "FirmwareUpdater.h"
#include "HttpRoute.h"
#include "JsonWriter.h"
#include "SecureWebServer.h"
#include "WebAuth.h"

// API de sistema: acciones sobre el equipo entero. Ambas exigen repetir la
// contraseña de administrador (con el mismo bloqueo por intentos que el login).
//   POST /api/factory-reset   scope=wifi|all + password (formulario)
//   POST /api/firmware        paquete .sgota firmado (application/octet-stream);
//                             contraseña en la cabecera X-Confirm-Password
//                             (codificada con encodeURIComponent)
// Además aporta "reset" y "firmware" a /api/state (writeStatus).
class SystemApi {
 public:
  SystemApi(FactoryReset &factoryReset, FirmwareUpdater &firmware, WebAuth &auth);

  void registerRoutes(SecureWebServer &server);
  void writeStatus(JsonWriter &json) const;

 private:
  static constexpr size_t kUploadChunk = 4096;

  esp_err_t postFactoryReset(http::Request &request);
  esp_err_t postFirmware(http::Request &request);
  esp_err_t receiveFirmware(httpd_req_t *req);
  // Comprueba la contraseña (y la borra de `password`). Si no vale, ya ha
  // enviado la respuesta de error y la deja en `response`.
  bool confirmPassword(http::Request &request, char *password, size_t size, esp_err_t &response);

  FactoryReset &factoryReset_;
  FirmwareUpdater &firmware_;
  WebAuth &auth_;
};
