#include "SystemApi.h"

#include <Arduino.h>
#include <cstring>
#include <esp_app_desc.h>
#include <memory>
#include <mbedtls/platform_util.h>
#include <new>

#include "FormParser.h"
#include "HttpUtil.h"

using http::Access;
using http::Activity;

namespace {
const char *statusFor(FirmwareUpdater::Result result) {
  switch (result) {
    case FirmwareUpdater::Result::NotConfigured: return "501 Not Implemented";
    case FirmwareUpdater::Result::Busy: return "409 Conflict";
    case FirmwareUpdater::Result::TooLarge: return "413 Payload Too Large";
    case FirmwareUpdater::Result::FlashError: return "500 Internal Server Error";
    case FirmwareUpdater::Result::Ok:
    case FirmwareUpdater::Result::BadPackage:
    case FirmwareUpdater::Result::BadImage:
    case FirmwareUpdater::Result::BadSignature:
    default: return "400 Bad Request";
  }
}
}  // namespace

SystemApi::SystemApi(FactoryReset &factoryReset, FirmwareUpdater &firmware, WebAuth &auth,
                     UserAccount &users)
    : factoryReset_(factoryReset), firmware_(firmware), auth_(auth), users_(users) {}

void SystemApi::registerRoutes(SecureWebServer &server) {
  server.addRoute({"/api/factory-reset", HTTP_POST, Access::Mutation, Activity::User,
                   http::kMaxPasswordBody, this, &http::bind<SystemApi, &SystemApi::postFactoryReset>});
  // Cuerpo binario de ~1 MB: no lo lee el router (maxBody 0), lo recibe el handler por trozos.
  server.addRoute({"/api/firmware", HTTP_POST, Access::Mutation, Activity::User, 0, this,
                   &http::bind<SystemApi, &SystemApi::postFirmware>});
  // Dos contraseñas de hasta 128 caracteres codificadas (x3) + campos: cabe en 1 KB.
  server.addRoute({"/api/user", HTTP_POST, Access::Mutation, Activity::User,
                   SecureWebServer::kMaxBodyBytes, this, &http::bind<SystemApi, &SystemApi::postUser>});
}

void SystemApi::writeUser(JsonWriter &json) const {
  json.beginObject("user");
  json.boolean("enabled", users_.enabled());
  json.end();
}

void SystemApi::writeStatus(JsonWriter &json) const {
  json.beginObject("reset");
  json.number("pin", factoryReset_.pin());
  json.number("wifiHold", factoryReset_.wifiHoldSeconds());
  json.number("allHold", factoryReset_.allHoldSeconds());
  json.end();

  const esp_app_desc_t *app = esp_app_get_description();
  char built[32];
  snprintf(built, sizeof(built), "%s %s", app->date, app->time);
  const esp_partition_t *running = esp_ota_get_running_partition();
  json.beginObject("firmware");
  json.boolean("ota", FirmwareUpdater::configured());
  json.boolean("pending", firmware_.pendingVerify());  // firmware nuevo aún a prueba
  json.string("built", built);
  json.string("partition", running != nullptr ? running->label : "");
  json.end();

  writeUser(json);
}

bool SystemApi::confirmPassword(http::Request &request, char *password, size_t size,
                                esp_err_t &response) {
  uint32_t retryAfterSec = 0;
  const WebAuth::LoginResult result =
      auth_.reauthenticate(password, request.clientIp, millis(), retryAfterSec);
  mbedtls_platform_zeroize(password, size);  // la contraseña no queda en RAM

  if (result == WebAuth::LoginResult::LockedOut) {
    char retry[12];
    snprintf(retry, sizeof(retry), "%lu", static_cast<unsigned long>(retryAfterSec));
    httpd_resp_set_hdr(request.raw, "Retry-After", retry);  // `retry` vive hasta el envío
    response = http::sendJsonError(request.raw, "429 Too Many Requests", "demasiados intentos, espera");
    return false;
  }
  if (result != WebAuth::LoginResult::Ok) {
    // 403 (no 401): la sesión sigue siendo válida, solo falló la confirmación.
    response = http::sendJsonError(request.raw, "403 Forbidden", "contraseña incorrecta");
    return false;
  }
  return true;
}

esp_err_t SystemApi::postFactoryReset(http::Request &request) {
  httpd_req_t *req = request.raw;
  char scopeText[8];
  FactoryReset::Scope scope = FactoryReset::Scope::None;
  if (http::formField(request.body, "scope", scopeText, sizeof(scopeText))) {
    if (strcmp(scopeText, "wifi") == 0) scope = FactoryReset::Scope::Wifi;
    if (strcmp(scopeText, "all") == 0) scope = FactoryReset::Scope::All;
  }
  if (scope == FactoryReset::Scope::None) {
    return http::sendJsonError(req, "400 Bad Request", "alcance no válido");
  }

  // Acción destructiva: además de la sesión y el token CSRF se exige repetir la
  // contraseña (una sesión olvidada abierta no basta para borrarlo todo).
  char password[http::kMaxPasswordBody];
  if (!http::formField(request.body, "password", password, sizeof(password))) {
    mbedtls_platform_zeroize(password, sizeof(password));
    return http::sendJsonError(req, "400 Bad Request", "falta la contraseña");
  }
  esp_err_t response;
  if (!confirmPassword(request, password, sizeof(password), response)) return response;

  factoryReset_.request(scope, "web");
  return http::sendText(req, "202 Accepted", "application/json", "{\"reset\":true}");
}

esp_err_t SystemApi::postUser(http::Request &request) {
  httpd_req_t *req = request.raw;
  char action[8];
  if (!http::formField(request.body, "action", action, sizeof(action)) ||
      (strcmp(action, "set") != 0 && strcmp(action, "disable") != 0)) {
    return http::sendJsonError(req, "400 Bad Request", "action");
  }
  const bool set = action[0] == 's';

  // Un solo búfer para las dos contraseñas (pila de la tarea HTTPS): primero se
  // valida la nueva, después se confirma la de Admin y al final se vuelve a leer la nueva.
  char password[http::kMaxPasswordBody];
  if (set) {
    const bool valid = http::formField(request.body, "password", password, sizeof(password)) &&
                       access_rules::validUserPassword(password);
    mbedtls_platform_zeroize(password, sizeof(password));
    if (!valid) return http::sendJsonError(req, "400 Bad Request", "la contraseña debe tener de 8 a 128 caracteres");
  }

  if (!http::formField(request.body, "adminPassword", password, sizeof(password))) {
    mbedtls_platform_zeroize(password, sizeof(password));
    return http::sendJsonError(req, "400 Bad Request", "falta la contraseña de administrador");
  }
  esp_err_t response;
  if (!confirmPassword(request, password, sizeof(password), response)) return response;

  bool ok;
  if (set) {
    http::formField(request.body, "password", password, sizeof(password));  // ya validada arriba
    ok = users_.setPassword(password);
    mbedtls_platform_zeroize(password, sizeof(password));
  } else {
    ok = users_.disable();
  }
  auth_.logout(Role::User);  // la sesión abierta de Usuario (si hay) deja de valer
  if (!ok) return http::sendJsonError(req, "500 Internal Server Error", "no se pudo guardar");

  http::HttpJsonWriter json(req);
  json.beginObject();
  writeUser(json);
  json.end();
  return json.send();
}

esp_err_t SystemApi::postFirmware(http::Request &request) {
  httpd_req_t *req = request.raw;
  if (!FirmwareUpdater::configured()) {
    return http::sendJsonError(req, "501 Not Implemented",
                               FirmwareUpdater::resultText(FirmwareUpdater::Result::NotConfigured));
  }
  char type[40];
  if (!http::readHeader(req, "Content-Type", type, sizeof(type)) ||
      strcmp(type, "application/octet-stream") != 0) {
    return http::sendJsonError(req, "415 Unsupported Media Type", "type");
  }

  // Contraseña antes de aceptar un solo byte del firmware.
  char password[http::kMaxPasswordBody];
  if (!http::readHeader(req, "X-Confirm-Password", password, sizeof(password)) ||
      !form::urlDecodeInPlace(password)) {
    mbedtls_platform_zeroize(password, sizeof(password));
    return http::sendJsonError(req, "400 Bad Request", "falta la contraseña");
  }
  esp_err_t response;
  if (!confirmPassword(request, password, sizeof(password), response)) return response;

  return receiveFirmware(req);
}

esp_err_t SystemApi::receiveFirmware(httpd_req_t *req) {
  FirmwareUpdater::Result result = firmware_.start(req->content_len);
  if (result != FirmwareUpdater::Result::Ok) {
    http::sendJsonError(req, statusFor(result), FirmwareUpdater::resultText(result));
    return ESP_FAIL;  // cierra el socket: no se lee el resto del cuerpo
  }
  // Búfer en el montón (no en la pila de la tarea HTTPS), solo durante la subida.
  std::unique_ptr<uint8_t[]> buffer(new (std::nothrow) uint8_t[kUploadChunk]);
  if (!buffer) {
    firmware_.abort();
    http::sendJsonError(req, "503 Service Unavailable", "sin memoria");
    return ESP_FAIL;
  }

  size_t remaining = req->content_len;
  uint8_t timeouts = 0;
  while (remaining > 0) {
    const int n = httpd_req_recv(req, reinterpret_cast<char *>(buffer.get()), min(remaining, kUploadChunk));
    if (n == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts <= 3) continue;
    if (n <= 0) {
      firmware_.abort();  // conexión cortada: se queda el firmware actual
      return ESP_FAIL;
    }
    timeouts = 0;
    remaining -= static_cast<size_t>(n);
    result = firmware_.write(buffer.get(), static_cast<size_t>(n));
    if (result != FirmwareUpdater::Result::Ok) {
      firmware_.abort();
      http::sendJsonError(req, statusFor(result), FirmwareUpdater::resultText(result));
      return ESP_FAIL;
    }
  }

  result = firmware_.finish();
  if (result != FirmwareUpdater::Result::Ok) {
    return http::sendJsonError(req, statusFor(result), FirmwareUpdater::resultText(result));
  }
  return http::sendText(req, "202 Accepted", "application/json", "{\"firmware\":\"ok\"}");
}
