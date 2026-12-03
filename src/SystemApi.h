#pragma once

#include "FactoryReset.h"
#include "FirmwareUpdater.h"
#include "HttpRoute.h"
#include "JsonWriter.h"
#include "SecureWebServer.h"
#include "UserAccount.h"
#include "WebAuth.h"

// API de sistema: acciones sobre el equipo entero (solo Admin). Todas exigen
// repetir la contraseña de administrador (con el mismo bloqueo por intentos que el login).
//   POST /api/factory-reset   scope=wifi|all + password (formulario)
//   POST /api/firmware        paquete .sgota firmado (application/octet-stream);
//                             contraseña en la cabecera X-Confirm-Password
//                             (codificada con encodeURIComponent)
//   POST /api/user            usuario "Usuario" (solo Control): action=set + password
//                             (8-128 caracteres) | action=disable; + adminPassword.
//                             Cierra la sesión abierta de Usuario. Responde {"user":{...}}.
// Además aporta "reset", "firmware" y "user" a /api/state de Admin (writeStatus).
class SystemApi {
 public:
  SystemApi(FactoryReset &factoryReset, FirmwareUpdater &firmware, WebAuth &auth, UserAccount &users);

  void registerRoutes(SecureWebServer &server);
  void writeStatus(JsonWriter &json) const;

 private:
  static constexpr size_t kUploadChunk = 4096;

  esp_err_t postFactoryReset(http::Request &request);
  esp_err_t postFirmware(http::Request &request);
  esp_err_t postUser(http::Request &request);
  void writeUser(JsonWriter &json) const;
  esp_err_t receiveFirmware(httpd_req_t *req);
  // Comprueba la contraseña (y la borra de `password`). Si no vale, ya ha
  // enviado la respuesta de error y la deja en `response`.
  bool confirmPassword(http::Request &request, char *password, size_t size, esp_err_t &response);

  FactoryReset &factoryReset_;
  FirmwareUpdater &firmware_;
  WebAuth &auth_;
  UserAccount &users_;
};
