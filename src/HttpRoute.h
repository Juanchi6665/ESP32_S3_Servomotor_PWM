#pragma once

#include <esp_http_server.h>

#include <cstddef>
#include <cstdint>

#include "AccessRules.h"

// Tipos del router de SecureWebServer: cada ruta DECLARA qué protección
// necesita y el servidor hace las comprobaciones comunes antes de llamar al
// handler (así no se pueden olvidar en una ruta nueva).
namespace http {

enum class Access : uint8_t {
  Public,    // sin sesión: login, logout, recursos estáticos
  Page,      // página con sesión; si no hay, redirige a /login
  Session,   // GET de la API con sesión; si no hay, 401 en JSON
  Mutation,  // POST que cambia algo: sesión + mismo origen + token CSRF
             //   (+ cuerpo de formulario con tamaño máximo, borrado al terminar)
};

// User: la petición la provoca el usuario y renueva el plazo de inactividad de
// la sesión. Background: la hace la web sola (sondeo, hora) y no lo renueva.
enum class Activity : uint8_t { User, Background };

// Petición ya autorizada que recibe un handler.
struct Request {
  httpd_req_t *raw;
  char *body;         // cuerpo del formulario ya leído (sin decodificar); "" si no hay
  uint32_t clientIp;  // IPv4 del cliente (0 si no se pudo leer)
  Role role;          // quién ha iniciado la sesión (sin sentido en rutas Public)
};

using Handler = esp_err_t (*)(void *target, Request &request);

struct Route {
  const char *uri;
  httpd_method_t method;
  Access access;
  Activity activity;
  size_t maxBody;   // bytes del cuerpo, '\0' incluido (0 = no se lee; solo Mutation)
  void *target;     // objeto controlador al que se llama
  Handler handler;  // http::bind<Clase, &Clase::metodo>
  // Rol mínimo (Page, Session y Mutation). Por defecto Admin: una ruta nueva
  // solo la usa "Usuario" si se marca Role::User a propósito (fallo cerrado).
  Role minRole = Role::Admin;
};

// Adaptador de un método de clase a la firma Handler. Ejemplo:
//   server.addRoute({"/api/x", HTTP_GET, Access::Session, Activity::Background, 0,
//                    this, &http::bind<MiApi, &MiApi::getX>});           // solo Admin
//   server.addRoute({..., &http::bind<MiApi, &MiApi::getX>, Role::User}); // también Usuario
template <class T, esp_err_t (T::*Method)(Request &)>
esp_err_t bind(void *target, Request &request) {
  return (static_cast<T *>(target)->*Method)(request);
}

// Cuerpo con una contraseña de hasta 128 caracteres: codificada (%XX) puede
// triplicarse (9 + 384) + otros campos pequeños.
constexpr size_t kMaxPasswordBody = 512;

}  // namespace http
