#include "SecureWebServer.h"

#include <Arduino.h>
#include <cstring>
#include <mbedtls/platform_util.h>

#include "HttpUtil.h"
#include "WebAssets.h"
#include "Log.h"

using http::Access;
using http::Activity;
using http::BodyResult;
using http::Request;
using http::Route;

namespace {

// Prefijo "__Host-": el navegador solo acepta la cookie si es Secure, Path=/ y
// sin Domain, así que no puede ser fijada ni leída por otro (sub)dominio.
constexpr char kSessionCookie[] = "__Host-sid";

// La página de login se envía en trozos para insertar, en medio, un mensaje de
// error generado por el servidor (texto fijo, nunca datos del usuario).
esp_err_t sendLoginPage(httpd_req_t *req, const char *status, const char *message) {
  http::setSecurityHeaders(req);
  httpd_resp_set_status(req, status);
  httpd_resp_set_type(req, "text/html; charset=utf-8");
  httpd_resp_send_chunk(req, web_assets::kLoginHead, HTTPD_RESP_USE_STRLEN);
  if (message != nullptr) {
    httpd_resp_send_chunk(req, "<p class=\"error\" role=\"alert\">", HTTPD_RESP_USE_STRLEN);
    httpd_resp_send_chunk(req, message, HTTPD_RESP_USE_STRLEN);
    httpd_resp_send_chunk(req, "</p>", HTTPD_RESP_USE_STRLEN);
  }
  httpd_resp_send_chunk(req, web_assets::kLoginTail, HTTPD_RESP_USE_STRLEN);
  return httpd_resp_send_chunk(req, nullptr, 0);  // fin de la respuesta
}

}  // namespace

SecureWebServer::SecureWebServer(WebAuth &auth, const TlsMaterial &tls) : auth_(auth), tls_(tls) {
  // Rutas propias; las de /api las añaden los controladores.
  // El panel lo pueden abrir los dos usuarios: la web muestra a "Usuario" solo Control.
  addRoute({"/", HTTP_GET, Access::Page, Activity::User, 0, this,
            &http::bind<SecureWebServer, &SecureWebServer::getRoot>, Role::User});
  addRoute({"/login", HTTP_GET, Access::Public, Activity::Background, 0, this,
            &http::bind<SecureWebServer, &SecureWebServer::getLogin>});
  addRoute({"/login", HTTP_POST, Access::Public, Activity::User, 0, this,
            &http::bind<SecureWebServer, &SecureWebServer::postLogin>});
  addRoute({"/logout", HTTP_POST, Access::Public, Activity::User, 0, this,
            &http::bind<SecureWebServer, &SecureWebServer::postLogout>});
  addRoute({"/style.css", HTTP_GET, Access::Public, Activity::Background, 0, this,
            &http::bind<SecureWebServer, &SecureWebServer::getStyle>});
  addRoute({"/app.js", HTTP_GET, Access::Public, Activity::Background, 0, this,
            &http::bind<SecureWebServer, &SecureWebServer::getScript>});
}

bool SecureWebServer::addRoute(const Route &route) {
  const bool bodyOk = route.maxBody <= kMaxBodyBytes &&
                      (route.maxBody == 0 || route.access == Access::Mutation);
  if (handle_ != nullptr || routeCount_ >= kMaxRoutes || route.handler == nullptr || !bodyOk) {
    LOGE("web", "ruta %s no registrada (servidor ya en marcha, tabla llena o "
                  "cuerpo no válido)", route.uri);
    return false;
  }
  slots_[routeCount_++] = {this, route};
  return true;
}

void SecureWebServer::update(uint32_t nowMs, bool networkUp) {
  if (running() || !networkUp) return;
  if (startAttempted_ && nowMs - lastStartAttemptMs_ < retryDelayMs_) return;

  startAttempted_ = true;
  lastStartAttemptMs_ = nowMs;
  if (!start()) {
    LOGW("web", "Reintento en %lu s", static_cast<unsigned long>(retryDelayMs_ / 1000));
    retryDelayMs_ = min(retryDelayMs_ * 2, kRetryMaxMs);
  }
}

bool SecureWebServer::start() {
  if (handle_ != nullptr) return true;

  httpd_ssl_config_t config = HTTPD_SSL_CONFIG_DEFAULT();
  // mbedTLS exige que la longitud del PEM incluya el '\0' final.
  config.servercert = reinterpret_cast<const uint8_t *>(tls_.certPem);
  config.servercert_len = strlen(tls_.certPem) + 1;
  config.prvtkey_pem = reinterpret_cast<const uint8_t *>(tls_.keyPem);
  config.prvtkey_len = strlen(tls_.keyPem) + 1;
  config.session_tickets = false;
  config.tls_handshake_timeout_ms = 5000;  // un cliente lento no acapara el servidor

  // Cada conexión TLS ocupa ~40 kB de RAM interna: pocas conexiones y, si se
  // llenan, se cierra la menos usada (evita que alguien las acapare todas).
  config.httpd.max_open_sockets = 3;
  config.httpd.lru_purge_enable = true;
  config.httpd.max_uri_handlers = kMaxRoutes;
  config.httpd.max_resp_headers = 16;
  config.httpd.max_req_hdr_len = 2048;  // los navegadores actuales superan 1 kB de cabeceras
  config.httpd.recv_wait_timeout = 5;
  config.httpd.send_wait_timeout = 5;
  config.httpd.stack_size = 12288;  // margen para PBKDF2 + TLS + cuerpo de 1 kB

  const esp_err_t err = httpd_ssl_start(&handle_, &config);
  if (err != ESP_OK) {
    LOGE("web", "no se pudo iniciar HTTPS: %s", esp_err_to_name(err));
    handle_ = nullptr;
    return false;
  }

  for (size_t i = 0; i < routeCount_; ++i) {
    const httpd_uri_t uri{slots_[i].route.uri, slots_[i].route.method, dispatch, &slots_[i]};
    httpd_register_uri_handler(handle_, &uri);
  }
  httpd_register_err_handler(handle_, HTTPD_404_NOT_FOUND, handleNotFound);

  LOGI("web", "Servidor HTTPS escuchando en el puerto 443 (%u rutas)",
                static_cast<unsigned>(routeCount_));
  return true;
}

esp_err_t SecureWebServer::dispatch(httpd_req_t *req) {
  const Slot &slot = *static_cast<const Slot *>(req->user_ctx);
  return slot.server->handle(slot.route, req);
}

esp_err_t SecureWebServer::handle(const Route &route, httpd_req_t *req) {
  char empty[1] = "";
  Request request{req, empty, http::clientIp(req), Role::User};

  switch (route.access) {
    case Access::Public:
      break;
    case Access::Page:
      if (!authenticated(req, route.activity, request.role)) return http::redirect(req, "/login");
      if (!access_rules::allowed(route.minRole, request.role)) {
        return http::sendText(req, "403 Forbidden", "text/plain", "Sin permiso");
      }
      break;
    case Access::Session:
      if (!authenticated(req, route.activity, request.role)) {
        return http::sendJsonError(req, "401 Unauthorized", "auth");
      }
      if (!access_rules::allowed(route.minRole, request.role)) {
        return http::sendJsonError(req, "403 Forbidden", "sin permiso");
      }
      break;
    case Access::Mutation: {
      // Orden: sesión -> origen -> token CSRF -> rol -> tipo de contenido -> cuerpo.
      if (!authenticated(req, route.activity, request.role)) {
        return http::sendJsonError(req, "401 Unauthorized", "auth");
      }
      char csrf[WebAuth::kTokenHexLen + 1];
      if (!http::isSameOriginRequest(req) || !http::readHeader(req, "X-CSRF-Token", csrf, sizeof(csrf)) ||
          !auth_.validateCsrf(request.role, csrf)) {
        return http::sendJsonError(req, "403 Forbidden", "csrf");
      }
      if (!access_rules::allowed(route.minRole, request.role)) {
        return http::sendJsonError(req, "403 Forbidden", "sin permiso");
      }
      break;
    }
  }

  if (route.maxBody == 0) return route.handler(route.target, request);

  // Cuerpo de formulario con tamaño máximo (evita agotar la RAM).
  if (!http::hasFormContentType(req)) {
    return http::sendJsonError(req, "415 Unsupported Media Type", "type");
  }
  char body[kMaxBodyBytes];
  const BodyResult read = http::readBody(req, body, route.maxBody);
  if (read == BodyResult::TooLarge) {
    http::sendJsonError(req, "413 Payload Too Large", "size");
    return ESP_FAIL;  // cierra el socket: no seguimos leyendo un cuerpo enorme
  }
  if (read == BodyResult::Failed) return ESP_FAIL;

  request.body = body;
  const esp_err_t result = route.handler(route.target, request);
  mbedtls_platform_zeroize(body, route.maxBody);  // puede contener contraseñas
  return result;
}

bool SecureWebServer::authenticated(httpd_req_t *req, Activity activity, Role &role) {
  char sessionId[WebAuth::kTokenHexLen + 1];
  size_t len = sizeof(sessionId);
  if (httpd_req_get_cookie_val(req, kSessionCookie, sessionId, &len) != ESP_OK) return false;
  return auth_.validateSession(sessionId, http::clientIp(req), millis(), activity == Activity::User, role);
}

esp_err_t SecureWebServer::getRoot(Request &request) {
  return http::sendGzip(request.raw, "text/html; charset=utf-8", web_assets::kAppHtmlGz,
                        sizeof(web_assets::kAppHtmlGz), http::Cache::NoStore);
}

esp_err_t SecureWebServer::getLogin(Request &request) {
  Role role;
  if (authenticated(request.raw, Activity::Background, role)) return http::redirect(request.raw, "/");
  return sendLoginPage(request.raw, "200 OK", nullptr);
}

esp_err_t SecureWebServer::postLogin(Request &request) {
  // Ruta pública que responde con HTML (no JSON): lee su propio cuerpo.
  httpd_req_t *req = request.raw;
  if (!http::isSameOriginRequest(req)) {
    LOGW("web", "Login rechazado: el origen de la peticion no es esta web");
    return sendLoginPage(req, "403 Forbidden",
                         "Solicitud rechazada: envía el formulario desde esta misma página.");
  }
  if (!http::hasFormContentType(req)) {
    return http::sendText(req, "415 Unsupported Media Type", "text/plain", "Tipo no soportado");
  }

  char body[http::kMaxPasswordBody];
  const BodyResult read = http::readBody(req, body, sizeof(body));
  if (read == BodyResult::TooLarge) {
    http::sendText(req, "413 Payload Too Large", "text/plain", "Demasiado grande");
    return ESP_FAIL;  // cierra el socket: no seguimos leyendo un cuerpo enorme
  }
  if (read == BodyResult::Failed) return ESP_FAIL;

  // Usuario elegido en la página de acceso: "admin" | "user".
  char userText[8];
  Role role = Role::Admin;
  char password[http::kMaxPasswordBody];
  const bool parsed = http::formField(body, "user", userText, sizeof(userText)) &&
                      access_rules::parseRole(userText, role) &&
                      http::formField(body, "password", password, sizeof(password));
  mbedtls_platform_zeroize(body, sizeof(body));
  if (!parsed) {
    mbedtls_platform_zeroize(password, sizeof(password));
    return sendLoginPage(req, "400 Bad Request", "Solicitud no válida.");
  }

  char sessionId[WebAuth::kTokenHexLen + 1];
  uint32_t retryAfterSec = 0;
  const WebAuth::LoginResult result =
      auth_.login(role, password, request.clientIp, millis(), sessionId, retryAfterSec);
  mbedtls_platform_zeroize(password, sizeof(password));  // la contraseña no queda en RAM

  switch (result) {
    case WebAuth::LoginResult::Ok: {
      char cookie[160];
      snprintf(cookie, sizeof(cookie), "%s=%s; Path=/; Max-Age=%lu; HttpOnly; Secure; SameSite=Strict",
               kSessionCookie, sessionId,
               static_cast<unsigned long>(WebAuth::kSessionMaxLifetimeMs / 1000));
      httpd_resp_set_hdr(req, "Set-Cookie", cookie);  // `cookie` vive hasta el envío
      const esp_err_t err = http::redirect(req, "/");
      mbedtls_platform_zeroize(sessionId, sizeof(sessionId));
      mbedtls_platform_zeroize(cookie, sizeof(cookie));
      return err;
    }
    case WebAuth::LoginResult::LockedOut: {
      char retry[12];
      char message[96];
      snprintf(retry, sizeof(retry), "%lu", static_cast<unsigned long>(retryAfterSec));
      snprintf(message, sizeof(message), "Demasiados intentos. Espera %lu s.",
               static_cast<unsigned long>(retryAfterSec));
      httpd_resp_set_hdr(req, "Retry-After", retry);
      return sendLoginPage(req, "429 Too Many Requests", message);
    }
    case WebAuth::LoginResult::WrongPassword:
    default:
      return sendLoginPage(req, "401 Unauthorized", "Contraseña incorrecta.");
  }
}

esp_err_t SecureWebServer::postLogout(Request &request) {
  // Pública a propósito: aunque la sesión ya no valga, se borra la cookie.
  // Solo se cierra la sesión del servidor con origen + token CSRF correctos.
  httpd_req_t *req = request.raw;
  char csrf[WebAuth::kTokenHexLen + 1];
  Role role;
  if (http::isSameOriginRequest(req) && authenticated(req, Activity::Background, role) &&
      http::readHeader(req, "X-CSRF-Token", csrf, sizeof(csrf)) && auth_.validateCsrf(role, csrf)) {
    auth_.logout(role);  // solo la sesión de quien sale: la del otro usuario sigue
    LOGI("auth", "Sesion de %s cerrada", access_rules::roleLabel(role));
  }
  char cookie[96];
  snprintf(cookie, sizeof(cookie), "%s=; Path=/; Max-Age=0; HttpOnly; Secure; SameSite=Strict",
           kSessionCookie);
  httpd_resp_set_hdr(req, "Set-Cookie", cookie);  // `cookie` vive hasta el envío
  return http::sendText(req, "204 No Content", "text/plain", "");
}

// CSS y JS se piden con URL versionada (?v=<hash>, ver tools/build_web.py):
// el navegador puede guardarlos en caché sin riesgo de quedarse con uno viejo.
esp_err_t SecureWebServer::getStyle(Request &request) {
  return http::sendGzip(request.raw, "text/css; charset=utf-8", web_assets::kStyleCssGz,
                        sizeof(web_assets::kStyleCssGz), http::Cache::Immutable);
}

esp_err_t SecureWebServer::getScript(Request &request) {
  return http::sendGzip(request.raw, "text/javascript; charset=utf-8", web_assets::kAppJsGz,
                        sizeof(web_assets::kAppJsGz), http::Cache::Immutable);
}

esp_err_t SecureWebServer::handleNotFound(httpd_req_t *req, httpd_err_code_t /*error*/) {
  return http::sendText(req, "404 Not Found", "text/plain", "No encontrado");
}
