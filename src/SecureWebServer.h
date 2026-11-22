#pragma once

#include <esp_https_server.h>

#include "AlarmInput.h"
#include "DoorController.h"
#include "FactoryReset.h"
#include "Scheduler.h"
#include "ServoController.h"
#include "Settings.h"
#include "StationManager.h"
#include "TimeKeeper.h"
#include "WebAuth.h"
#include "WifiSupervisor.h"

// Servidor web HTTPS (TLS) basado en el componente esp_https_server de ESP-IDF,
// incluido en el core Arduino-ESP32 3.x. No hay puerto 80 (HTTP en claro).
//
// Rutas (todas las /api requieren sesión; las POST además token CSRF):
//   GET  /                 panel de control          GET  /login, POST /login, POST /logout
//   GET  /api/state        estado general (puerta, hora, alarma, próxima acción, Wi-Fi)
//   POST /api/door         abrir / cerrar / posición manual
//   GET  /api/settings     configuración (ángulos, horario, fechas anuladas)
//   POST /api/settings     guarda la configuración
//   POST /api/time         hora y zona horaria del navegador
//   POST /api/factory-reset  valores de fábrica, scope=wifi|all (exige repetir la contraseña)
//   GET  /api/wifi/networks, POST /api/wifi/scan|connect|forget   red cliente
//   GET  /style.css, /app.js   recursos estáticos
//
// Las peticiones se atienden en la tarea interna de esp_http_server, no en loop().
class SecureWebServer {
 public:
  struct TlsMaterial {
    const char *certPem;  // certificado del servidor (PEM)
    const char *keyPem;   // clave privada (PEM)
  };

  struct Services {
    ServoController &servo;
    DoorController &door;
    SettingsStore &settings;
    Scheduler &scheduler;
    TimeKeeper &clock;
    AlarmInput &alarm;
    WifiSupervisor &ap;
    StationManager &station;
    WebAuth &auth;
    FactoryReset &factoryReset;
  };

  SecureWebServer(const Services &services, const TlsMaterial &tls);

  bool start();
  bool running() const { return handle_ != nullptr; }

 private:
  static esp_err_t handleRoot(httpd_req_t *req);
  static esp_err_t handleLoginPage(httpd_req_t *req);
  static esp_err_t handleLoginSubmit(httpd_req_t *req);
  static esp_err_t handleLogout(httpd_req_t *req);
  static esp_err_t handleState(httpd_req_t *req);
  static esp_err_t handleDoor(httpd_req_t *req);
  static esp_err_t handleSettingsGet(httpd_req_t *req);
  static esp_err_t handleSettingsPost(httpd_req_t *req);
  static esp_err_t handleTime(httpd_req_t *req);
  static esp_err_t handleFactoryReset(httpd_req_t *req);
  static esp_err_t handleWifiNetworks(httpd_req_t *req);
  static esp_err_t handleWifiScan(httpd_req_t *req);
  static esp_err_t handleWifiConnect(httpd_req_t *req);
  static esp_err_t handleWifiForget(httpd_req_t *req);
  static esp_err_t handleStyle(httpd_req_t *req);
  static esp_err_t handleScript(httpd_req_t *req);
  static esp_err_t handleNotFound(httpd_req_t *req, httpd_err_code_t error);

  static SecureWebServer &self(httpd_req_t *req);
  bool authenticated(httpd_req_t *req);
  // Comprueba sesión + origen + token CSRF de una petición que cambia estado.
  // Si falla, ya ha enviado la respuesta de error y la deja en `response`.
  bool authorizeMutation(httpd_req_t *req, esp_err_t &response);
  esp_err_t sendState(httpd_req_t *req);
  esp_err_t sendSettings(httpd_req_t *req, const Settings &settings);

  Services s_;
  const TlsMaterial tls_;
  httpd_handle_t handle_ = nullptr;
  uint32_t lastCommandMs_ = 0;
};
