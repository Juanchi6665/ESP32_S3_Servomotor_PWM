#include "HttpUtil.h"

#include <cstdio>
#include <cstring>
#include <lwip/sockets.h>

#include "FormParser.h"

namespace http {

void setSecurityHeaders(httpd_req_t *req, Cache cache) {
  // Solo scripts/estilos propios, nada de iframes, formularios solo hacia aquí.
  httpd_resp_set_hdr(req, "Content-Security-Policy",
                     "default-src 'none'; script-src 'self'; style-src 'self'; "
                     "connect-src 'self'; img-src 'self'; form-action 'self'; "
                     "frame-ancestors 'none'; base-uri 'none'");
  // Fuerza HTTPS en visitas futuras (el navegador la ignora mientras el
  // certificado no sea de confianza; ver README).
  httpd_resp_set_hdr(req, "Strict-Transport-Security", "max-age=31536000");
  httpd_resp_set_hdr(req, "X-Content-Type-Options", "nosniff");
  httpd_resp_set_hdr(req, "X-Frame-Options", "DENY");  // anti-clickjacking (navegadores viejos)
  // "same-origin": nunca se envía la dirección a otras webs. (Con "no-referrer"
  // el navegador manda "Origin: null" al enviar formularios y el login fallaría
  // la comprobación de origen.)
  httpd_resp_set_hdr(req, "Referrer-Policy", "same-origin");
  httpd_resp_set_hdr(req, "Permissions-Policy", "camera=(), microphone=(), geolocation=()");
  httpd_resp_set_hdr(req, "Cross-Origin-Opener-Policy", "same-origin");
  httpd_resp_set_hdr(req, "Cross-Origin-Resource-Policy", "same-origin");
  httpd_resp_set_hdr(req, "Cache-Control", cache == Cache::Immutable
                                               ? "public, max-age=31536000, immutable"
                                               : "no-store");  // nada sensible en caché
}

esp_err_t sendText(httpd_req_t *req, const char *status, const char *type, const char *body) {
  setSecurityHeaders(req);
  httpd_resp_set_status(req, status);
  httpd_resp_set_type(req, type);
  return httpd_resp_send(req, body, HTTPD_RESP_USE_STRLEN);
}

esp_err_t sendGzip(httpd_req_t *req, const char *type, const uint8_t *data, size_t size, Cache cache) {
  // Todos los navegadores actuales aceptan gzip; no se negocia con Accept-Encoding.
  setSecurityHeaders(req, cache);
  httpd_resp_set_type(req, type);
  httpd_resp_set_hdr(req, "Content-Encoding", "gzip");
  return httpd_resp_send(req, reinterpret_cast<const char *>(data), static_cast<ssize_t>(size));
}

esp_err_t sendJsonError(httpd_req_t *req, const char *status, const char *message) {
  char body[128];
  snprintf(body, sizeof(body), "{\"error\":\"%s\"}", message);  // mensajes fijos, sin datos del usuario
  return sendText(req, status, "application/json", body);
}

esp_err_t redirect(httpd_req_t *req, const char *location) {
  setSecurityHeaders(req);
  httpd_resp_set_status(req, "303 See Other");
  httpd_resp_set_hdr(req, "Location", location);
  return httpd_resp_send(req, nullptr, 0);
}

bool readHeader(httpd_req_t *req, const char *name, char *buf, size_t size) {
  const size_t len = httpd_req_get_hdr_value_len(req, name);
  if (len == 0 || len >= size) return false;
  return httpd_req_get_hdr_value_str(req, name, buf, size) == ESP_OK;
}

namespace {
bool headerPresent(httpd_req_t *req, const char *name) {
  return httpd_req_get_hdr_value_len(req, name) > 0;
}
}  // namespace

bool isSameOriginRequest(httpd_req_t *req) {
  char value[96];
  if (headerPresent(req, "Sec-Fetch-Site")) {
    if (!readHeader(req, "Sec-Fetch-Site", value, sizeof(value))) return false;
    if (strcmp(value, "same-origin") != 0) return false;
  }
  if (headerPresent(req, "Origin")) {
    char host[72];
    if (!readHeader(req, "Origin", value, sizeof(value))) return false;
    if (!readHeader(req, "Host", host, sizeof(host))) return false;
    if (strncmp(value, "https://", 8) != 0 || strcmp(value + 8, host) != 0) return false;
  }
  return true;
}

bool hasFormContentType(httpd_req_t *req) {
  static constexpr char kForm[] = "application/x-www-form-urlencoded";
  char type[64];
  return readHeader(req, "Content-Type", type, sizeof(type)) &&
         strncmp(type, kForm, sizeof(kForm) - 1) == 0;
}

uint32_t clientIp(httpd_req_t *req) {
  // esp_http_server usa sockets IPv6 que representan IPv4 como
  // "::ffff:a.b.c.d": los 4 últimos bytes son la IPv4.
  sockaddr_storage addr{};
  socklen_t len = sizeof(addr);
  if (getpeername(httpd_req_to_sockfd(req), reinterpret_cast<sockaddr *>(&addr), &len) != 0) {
    return 0;
  }
  if (addr.ss_family == AF_INET) {
    return reinterpret_cast<const sockaddr_in *>(&addr)->sin_addr.s_addr;
  }
  uint32_t ipv4 = 0;
  if (addr.ss_family == AF_INET6) {
    memcpy(&ipv4, &reinterpret_cast<const sockaddr_in6 *>(&addr)->sin6_addr.s6_addr[12], 4);
  }
  return ipv4;
}

BodyResult readBody(httpd_req_t *req, char *buf, size_t size) {
  if (req->content_len >= size) return BodyResult::TooLarge;
  size_t received = 0;
  uint8_t timeouts = 0;
  while (received < req->content_len) {
    const int r = httpd_req_recv(req, buf + received, req->content_len - received);
    if (r == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts <= 2) continue;
    if (r <= 0) return BodyResult::Failed;
    received += static_cast<size_t>(r);
  }
  buf[received] = '\0';
  return BodyResult::Ok;
}

bool formField(const char *body, const char *key, char *out, size_t size) {
  return httpd_query_key_value(body, key, out, size) == ESP_OK && form::urlDecodeInPlace(out);
}

HttpJsonWriter::HttpJsonWriter(httpd_req_t *req, const char *status) : req_(req) {
  setSecurityHeaders(req);
  httpd_resp_set_status(req, status);
  httpd_resp_set_type(req, "application/json");
}

bool HttpJsonWriter::write(const char *data, size_t len) {
  return httpd_resp_send_chunk(req_, data, static_cast<ssize_t>(len)) == ESP_OK;
}

esp_err_t HttpJsonWriter::send() {
  if (!finish()) return ESP_FAIL;  // cierra el socket: el JSON quedaría a medias
  return httpd_resp_send_chunk(req_, nullptr, 0);
}

}  // namespace http
