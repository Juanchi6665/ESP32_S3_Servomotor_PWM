#pragma once

#include <esp_http_server.h>

#include "JsonWriter.h"

// Utilidades HTTP comunes al servidor y a los controladores de la API.
namespace http {

// NoStore: nada en caché (lo normal; todo lo que lleva datos o sesión).
// Immutable: recurso estático con URL versionada (/app.js?v=<hash>), que el
// navegador puede guardar un año: si cambia el archivo, cambia la URL.
enum class Cache : uint8_t { NoStore, Immutable };

// Cabeceras de endurecimiento (CSP, HSTS, nosniff...) para TODAS las respuestas.
void setSecurityHeaders(httpd_req_t *req, Cache cache = Cache::NoStore);

esp_err_t sendText(httpd_req_t *req, const char *status, const char *type, const char *body);
// Recurso comprimido con gzip (Content-Encoding: gzip), generado en WebAssets.h.
esp_err_t sendGzip(httpd_req_t *req, const char *type, const uint8_t *data, size_t size, Cache cache);
// {"error":"<message>"}. `message` debe ser un texto FIJO del firmware (sin
// comillas ni datos del usuario): no se escapa.
esp_err_t sendJsonError(httpd_req_t *req, const char *status, const char *message);
esp_err_t redirect(httpd_req_t *req, const char *location);

// Lee una cabecera. false si no existe o no cabe en el búfer.
bool readHeader(httpd_req_t *req, const char *name, char *buf, size_t size);

// Defensa extra contra CSRF: si el navegador envía Sec-Fetch-Site u Origin,
// deben indicar que la petición viene de una página de este mismo origen.
bool isSameOriginRequest(httpd_req_t *req);
bool hasFormContentType(httpd_req_t *req);  // application/x-www-form-urlencoded
uint32_t clientIp(httpd_req_t *req);        // IPv4 del cliente (0 si no se pudo)

enum class BodyResult : uint8_t { Ok, TooLarge, Failed };
// Lee el cuerpo completo si cabe en `size` bytes (incluido el '\0' final).
BodyResult readBody(httpd_req_t *req, char *buf, size_t size);

// Campo de un formulario ya decodificado. false si falta, no cabe o está mal codificado.
// `size` debe admitir el valor CODIFICADO (%XX ocupa 3 bytes por carácter).
bool formField(const char *body, const char *key, char *out, size_t size);

// JSON enviado por trozos (chunked): no hace falta un búfer grande ni saber
// el tamaño de antemano. Las cabeceras se fijan al construirlo.
class HttpJsonWriter : public JsonWriter {
 public:
  explicit HttpJsonWriter(httpd_req_t *req, const char *status = "200 OK");
  esp_err_t send();  // cierra la respuesta; devuelve el resultado para el handler

 protected:
  bool write(const char *data, size_t len) override;

 private:
  httpd_req_t *req_;
};

}  // namespace http
