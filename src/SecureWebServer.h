#pragma once

#include <esp_https_server.h>

#include "HttpRoute.h"
#include "WebAuth.h"

// Servidor web HTTPS (TLS) basado en el componente esp_https_server de ESP-IDF,
// incluido en el core Arduino-ESP32 3.x. No hay puerto 80 (HTTP en claro).
//
// Rutas propias (sesión y archivos):
//   GET  /                 panel de control (Page: sin sesión redirige a /login)
//   GET  /login, POST /login, POST /logout
//   GET  /style.css, /app.js   recursos estáticos
// Las rutas /api las registran los controladores con addRoute() antes de arrancar:
//   PanelApi     GET /api/state, POST /api/door
//   SettingsApi  GET|POST /api/settings, POST /api/time
//   WifiApi      GET /api/wifi/networks, POST /api/wifi/scan|connect|forget
//   IoApi        GET|POST /api/io
//   SystemApi    POST /api/factory-reset, /api/firmware, /api/user
// (Tabla completa con su protección: docs/CODEMAP.md, "Rutas HTTP".)
//
// Router: cada ruta declara su protección (http::Access) y dispatch() hace las
// comprobaciones comunes antes del handler; ver HttpRoute.h. Además cada ruta
// declara el rol mínimo (Route::minRole, por defecto Admin): "Usuario" solo
// llega a /, /api/state, /api/door y /api/time; lo demás le responde 403.
//
// Las peticiones se atienden en la tarea interna de esp_http_server, no en loop().
class SecureWebServer {
 public:
  struct TlsMaterial {
    const char *certPem;  // certificado del servidor (PEM)
    const char *keyPem;   // clave privada (PEM)
  };

  static constexpr size_t kMaxRoutes = 24;       // = max_uri_handlers (unos bytes por ruta)
  static constexpr size_t kMaxBodyBytes = 1024;  // cuerpo máximo de cualquier ruta

  SecureWebServer(WebAuth &auth, const TlsMaterial &tls);

  // Antes de que arranque el servidor. false (y aviso) si no cabe o es inválida.
  bool addRoute(const http::Route &route);

  // Solo desde loop(). Arranca el servidor en cuanto hay alguna red
  // (`networkUp`: AP propio u otra red); si falla (p. ej. falta de RAM o
  // certificado inválido) reintenta con espera creciente. Una vez en marcha
  // atiende en todas las interfaces aunque el AP se apague.
  void update(uint32_t nowMs, bool networkUp);
  bool running() const { return handle_ != nullptr; }

 private:
  static constexpr uint32_t kRetryInitialMs = 2000;
  static constexpr uint32_t kRetryMaxMs = 60000;

  struct Slot {
    SecureWebServer *server;
    http::Route route;
  };

  bool start();
  static esp_err_t dispatch(httpd_req_t *req);
  static esp_err_t handleNotFound(httpd_req_t *req, httpd_err_code_t error);
  esp_err_t handle(const http::Route &route, httpd_req_t *req);
  // Sesión válida (cookie + IP + caducidad); `role` = de quién es.
  bool authenticated(httpd_req_t *req, http::Activity activity, Role &role);

  esp_err_t getRoot(http::Request &request);
  esp_err_t getLogin(http::Request &request);
  esp_err_t postLogin(http::Request &request);
  esp_err_t postLogout(http::Request &request);
  esp_err_t getStyle(http::Request &request);
  esp_err_t getScript(http::Request &request);

  WebAuth &auth_;
  const TlsMaterial tls_;
  httpd_handle_t handle_ = nullptr;
  Slot slots_[kMaxRoutes] = {};
  size_t routeCount_ = 0;

  // Reintentos de arranque (solo loop()).
  bool startAttempted_ = false;
  uint32_t lastStartAttemptMs_ = 0;
  uint32_t retryDelayMs_ = kRetryInitialMs;
};
