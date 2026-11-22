#include "SecureWebServer.h"

#include <WiFi.h>
#include <cstring>
#include <lwip/sockets.h>
#include <mbedtls/platform_util.h>

#include "WebAssets.h"

namespace {

// Prefijo "__Host-": el navegador solo acepta la cookie si es Secure, Path=/ y
// sin Domain, así que no puede ser fijada ni leída por otro (sub)dominio.
constexpr char kSessionCookie[] = "__Host-sid";
constexpr size_t kMaxLoginBody = 256;
constexpr size_t kMaxCommandBody = 64;
constexpr size_t kMaxWifiBody = 384;      // SSID y clave codificados (%XX) caben de sobra
constexpr size_t kMaxSettingsBody = 1024; // 40 fechas codificadas + resto de campos
constexpr uint32_t kMinCommandGapMs = 40;  // freno anti-inundación de órdenes

// Cabeceras de endurecimiento enviadas en TODAS las respuestas.
void setSecurityHeaders(httpd_req_t *req) {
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
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");  // nada sensible en caché
}

esp_err_t sendText(httpd_req_t *req, const char *status, const char *type, const char *body) {
  setSecurityHeaders(req);
  httpd_resp_set_status(req, status);
  httpd_resp_set_type(req, type);
  return httpd_resp_send(req, body, HTTPD_RESP_USE_STRLEN);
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

// Lee una cabecera. Devuelve false si no existe o no cabe en el buffer.
bool readHeader(httpd_req_t *req, const char *name, char *buf, size_t size) {
  const size_t len = httpd_req_get_hdr_value_len(req, name);
  if (len == 0 || len >= size) return false;
  return httpd_req_get_hdr_value_str(req, name, buf, size) == ESP_OK;
}

bool headerPresent(httpd_req_t *req, const char *name) {
  return httpd_req_get_hdr_value_len(req, name) > 0;
}

// Defensa extra contra CSRF: las peticiones que cambian estado deben venir de
// una página de este mismo origen. Los navegadores modernos envían
// Sec-Fetch-Site y Origin; si llegan, se exige que coincidan.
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

// IP del cliente a partir del socket. esp_http_server usa sockets IPv6 que
// representan IPv4 como "::ffff:a.b.c.d": los 4 últimos bytes son la IPv4.
uint32_t clientIp(httpd_req_t *req) {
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

enum class BodyResult : uint8_t { Ok, TooLarge, Failed };

// Lee el cuerpo completo con límite estricto de tamaño (evita agotar la RAM).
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

// Lee el cuerpo de un formulario y envía el error correspondiente si falla.
// Devuelve false si no hay que seguir; en ese caso `response` es el resultado.
bool readFormBody(httpd_req_t *req, char *buf, size_t size, esp_err_t &response) {
  if (!hasFormContentType(req)) {
    response = sendJsonError(req, "415 Unsupported Media Type", "type");
    return false;
  }
  const BodyResult read = readBody(req, buf, size);
  if (read == BodyResult::TooLarge) {
    sendJsonError(req, "413 Payload Too Large", "size");
    response = ESP_FAIL;  // cierra el socket: no seguimos leyendo un cuerpo enorme
    return false;
  }
  if (read == BodyResult::Failed) {
    response = ESP_FAIL;
    return false;
  }
  return true;
}

int hexValue(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

// Decodifica application/x-www-form-urlencoded ("%41" -> "A", "+" -> " ").
bool urlDecodeInPlace(char *text) {
  char *out = text;
  for (const char *in = text; *in != '\0'; ++in) {
    if (*in == '+') {
      *out++ = ' ';
    } else if (*in == '%') {
      const int hi = hexValue(in[1]);
      const int lo = hi >= 0 ? hexValue(in[2]) : -1;
      if (lo < 0) return false;
      const char decoded = static_cast<char>((hi << 4) | lo);
      if (decoded == '\0') return false;  // rechaza bytes nulos incrustados
      *out++ = decoded;
      in += 2;
    } else {
      *out++ = *in;
    }
  }
  *out = '\0';
  return true;
}

// ---- Validación estricta de campos: solo el formato exacto esperado. ----

// Entero sin signo: solo dígitos, 1..maxDigits cifras, dentro de [0, maxValue].
bool parseUnsigned(const char *text, size_t maxDigits, uint64_t maxValue, uint64_t &out) {
  const size_t len = strlen(text);
  if (len == 0 || len > maxDigits) return false;
  uint64_t value = 0;
  for (size_t i = 0; i < len; ++i) {
    if (text[i] < '0' || text[i] > '9') return false;
    value = value * 10 + static_cast<uint64_t>(text[i] - '0');
  }
  if (value > maxValue) return false;
  out = value;
  return true;
}

bool parseSigned(const char *text, size_t maxDigits, int64_t minValue, int64_t maxValue, int64_t &out) {
  const bool negative = text[0] == '-';
  uint64_t magnitude = 0;
  if (!parseUnsigned(text + (negative ? 1 : 0), maxDigits, INT64_MAX, magnitude)) return false;
  const int64_t value = negative ? -static_cast<int64_t>(magnitude) : static_cast<int64_t>(magnitude);
  if (value < minValue || value > maxValue) return false;
  out = value;
  return true;
}

// "HH:MM" -> minutos desde medianoche.
bool parseClock(const char *text, uint16_t &minuteOfDay) {
  if (strlen(text) != 5 || text[2] != ':') return false;
  const char hh[3] = {text[0], text[1], '\0'};
  const char mm[3] = {text[3], text[4], '\0'};
  uint64_t h = 0, m = 0;
  if (!parseUnsigned(hh, 2, 23, h) || !parseUnsigned(mm, 2, 59, m)) return false;
  minuteOfDay = static_cast<uint16_t>(h * 60 + m);
  return true;
}

// "AAAA-MM-DD" -> AAAAMMDD (validando que la fecha exista).
bool parseDate(const char *text, size_t len, uint32_t &ymd) {
  if (len != 10 || text[4] != '-' || text[7] != '-') return false;
  char digits[9];
  memcpy(digits, text, 4);
  memcpy(digits + 4, text + 5, 2);
  memcpy(digits + 6, text + 8, 2);
  digits[8] = '\0';
  uint64_t value = 0;
  if (!parseUnsigned(digits, 8, 99999999, value)) return false;
  ymd = static_cast<uint32_t>(value);
  return isValidDate(ymd);
}

// Lista "AAAA-MM-DD,AAAA-MM-DD,..." (puede estar vacía).
bool parseDateList(const char *text, Settings &settings) {
  settings.holidayCount = 0;
  const char *p = text;
  while (*p != '\0') {
    const char *comma = strchr(p, ',');
    const size_t len = comma != nullptr ? static_cast<size_t>(comma - p) : strlen(p);
    if (settings.holidayCount >= Settings::kMaxHolidays) return false;
    if (!parseDate(p, len, settings.holidays[settings.holidayCount])) return false;
    ++settings.holidayCount;
    if (comma == nullptr) break;
    p = comma + 1;
  }
  return true;
}

bool parseFlag(const char *text, bool &out) {
  if (strcmp(text, "1") == 0) { out = true; return true; }
  if (strcmp(text, "0") == 0) { out = false; return true; }
  return false;
}

// Lee un campo de formulario ya decodificado. false si falta, no cabe o está mal codificado.
bool formField(const char *body, const char *key, char *out, size_t size) {
  return httpd_query_key_value(body, key, out, size) == ESP_OK && urlDecodeInPlace(out);
}

// Escapa texto para meterlo en una cadena JSON. Imprescindible con los SSID:
// cualquiera cerca puede crear una red llamada  "};alert(1)//  o  <script>.
// Además de " y \ se escapan < > & para que nunca se interpreten como HTML.
// Devuelve false si no cabe (el llamador no debe enviar el resultado).
bool jsonEscape(const char *in, char *out, size_t outSize) {
  static const char kHex[] = "0123456789abcdef";
  size_t o = 0;
  for (const unsigned char *p = reinterpret_cast<const unsigned char *>(in); *p != '\0'; ++p) {
    const unsigned char c = *p;
    const bool escapeAsUnicode = c < 0x20 || c == '<' || c == '>' || c == '&' || c == 0x7F;
    const size_t need = escapeAsUnicode ? 6 : (c == '"' || c == '\\') ? 2 : 1;
    if (o + need >= outSize) return false;
    if (escapeAsUnicode) {
      out[o++] = '\\'; out[o++] = 'u'; out[o++] = '0'; out[o++] = '0';
      out[o++] = kHex[c >> 4]; out[o++] = kHex[c & 0x0F];
    } else {
      if (need == 2) out[o++] = '\\';
      out[o++] = static_cast<char>(c);
    }
  }
  out[o] = '\0';
  return true;
}

// Peor caso: cada byte del SSID ocupa 6 caracteres escapado.
constexpr size_t kEscapedSsidSize = StationManager::kMaxSsidLen * 6 + 1;

esp_err_t sendLoginPage(httpd_req_t *req, const char *status, const char *message) {
  setSecurityHeaders(req);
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

// Hora local "AAAA-MM-DD HH:MM" de un instante UTC ("" si no hay hora).
void formatUtc(time_t utc, int16_t offsetMin, char *out, size_t size) {
  if (utc == 0) {
    out[0] = '\0';
    return;
  }
  TimeKeeper::format(TimeKeeper::fromLocalEpoch(static_cast<int64_t>(utc) + offsetMin * 60LL), out,
                     size);
}

}  // namespace

SecureWebServer::SecureWebServer(const Services &services, const TlsMaterial &tls)
    : s_(services), tls_(tls) {}

SecureWebServer &SecureWebServer::self(httpd_req_t *req) {
  return *static_cast<SecureWebServer *>(req->user_ctx);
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
  config.httpd.max_uri_handlers = 20;
  config.httpd.max_resp_headers = 16;
  config.httpd.max_req_hdr_len = 2048;  // los navegadores actuales superan 1 kB de cabeceras
  config.httpd.recv_wait_timeout = 5;
  config.httpd.send_wait_timeout = 5;
  config.httpd.stack_size = 12288;  // margen para PBKDF2 + TLS

  const esp_err_t err = httpd_ssl_start(&handle_, &config);
  if (err != ESP_OK) {
    Serial.printf("[web] ERROR al iniciar HTTPS: %s\n", esp_err_to_name(err));
    handle_ = nullptr;
    return false;
  }

  const httpd_uri_t routes[] = {
      {"/", HTTP_GET, handleRoot, this},
      {"/login", HTTP_GET, handleLoginPage, this},
      {"/login", HTTP_POST, handleLoginSubmit, this},
      {"/logout", HTTP_POST, handleLogout, this},
      {"/api/state", HTTP_GET, handleState, this},
      {"/api/door", HTTP_POST, handleDoor, this},
      {"/api/settings", HTTP_GET, handleSettingsGet, this},
      {"/api/settings", HTTP_POST, handleSettingsPost, this},
      {"/api/time", HTTP_POST, handleTime, this},
      {"/api/factory-reset", HTTP_POST, handleFactoryReset, this},
      {"/api/wifi/networks", HTTP_GET, handleWifiNetworks, this},
      {"/api/wifi/scan", HTTP_POST, handleWifiScan, this},
      {"/api/wifi/connect", HTTP_POST, handleWifiConnect, this},
      {"/api/wifi/forget", HTTP_POST, handleWifiForget, this},
      {"/style.css", HTTP_GET, handleStyle, this},
      {"/app.js", HTTP_GET, handleScript, this},
  };
  for (const httpd_uri_t &route : routes) httpd_register_uri_handler(handle_, &route);
  httpd_register_err_handler(handle_, HTTPD_404_NOT_FOUND, handleNotFound);

  Serial.println("[web] Servidor HTTPS escuchando en el puerto 443");
  return true;
}

bool SecureWebServer::authenticated(httpd_req_t *req) {
  char sessionId[WebAuth::kTokenHexLen + 1];
  size_t len = sizeof(sessionId);
  if (httpd_req_get_cookie_val(req, kSessionCookie, sessionId, &len) != ESP_OK) return false;
  return s_.auth.validateSession(sessionId, clientIp(req), millis());
}

bool SecureWebServer::authorizeMutation(httpd_req_t *req, esp_err_t &response) {
  // Orden de comprobaciones: sesión -> origen -> token CSRF.
  if (!authenticated(req)) {
    response = sendJsonError(req, "401 Unauthorized", "auth");
    return false;
  }
  char csrf[WebAuth::kTokenHexLen + 1];
  if (!isSameOriginRequest(req) || !readHeader(req, "X-CSRF-Token", csrf, sizeof(csrf)) ||
      !s_.auth.validateCsrf(csrf)) {
    response = sendJsonError(req, "403 Forbidden", "csrf");
    return false;
  }
  return true;
}

esp_err_t SecureWebServer::sendState(httpd_req_t *req) {
  const Settings cfg = s_.settings.get();
  const int16_t tz = s_.clock.offsetMinutes();

  const TimeKeeper::LocalTime now = s_.clock.now();
  char nowText[20];
  TimeKeeper::format(now, nowText, sizeof(nowText));

  const DoorController::Action last = s_.door.lastAction();
  char lastAt[20];
  formatUtc(last.when, tz, lastAt, sizeof(lastAt));

  const Scheduler::Next next = s_.scheduler.next();
  char nextAt[20] = "";
  if (next.valid) TimeKeeper::format(TimeKeeper::fromLocalEpoch(next.localMinute * 60), nextAt, sizeof(nextAt));

  const StationManager::Status sta = s_.station.status();
  char ssid[kEscapedSsidSize];
  if (!jsonEscape(sta.ssid, ssid, sizeof(ssid))) ssid[0] = '\0';
  char ip[16] = "";
  if (sta.ip != 0) strlcpy(ip, IPAddress(sta.ip).toString().c_str(), sizeof(ip));

  // Todos los textos son fijos o formateados aquí, salvo el SSID (escapado arriba).
  char body[1280];
  snprintf(body, sizeof(body),
           "{\"csrf\":\"%s\",\"clients\":%u,"
           "\"door\":{\"state\":\"%s\",\"target\":%u,\"current\":%u,\"moving\":%s,\"ready\":%s,"
           "\"open\":%u,\"closed\":%u,\"max\":%u},"
           "\"last\":{\"state\":\"%s\",\"source\":\"%s\",\"at\":\"%s\"},"
           "\"clock\":{\"valid\":%s,\"source\":\"%s\",\"now\":\"%s\",\"tz\":%d},"
           "\"alarm\":{\"pin\":%u,\"high\":%s,\"always\":%s},"
           "\"reset\":{\"pin\":%u,\"wifiHold\":%lu,\"allHold\":%lu},"
           "\"today\":{\"holiday\":%s},"
           "\"schedule\":{\"enabled\":%s},"
           "\"next\":{\"valid\":%s,\"action\":\"%s\",\"at\":\"%s\"},"
           "\"ap\":{\"state\":\"%s\",\"offIn\":%ld,\"host\":\"%s.local\"},"
           "\"sta\":{\"state\":\"%s\",\"ssid\":\"%s\",\"ip\":\"%s\",\"rssi\":%d,\"error\":\"%s\"}}",
           s_.auth.csrfToken(), static_cast<unsigned>(WiFi.softAPgetStationNum()),
           DoorController::stateName(s_.door.state()), s_.servo.targetAngle(),
           s_.servo.currentAngle(), s_.servo.moving() ? "true" : "false",
           s_.servo.ready() ? "true" : "false", cfg.openAngle, cfg.closedAngle,
           s_.servo.maxAngle(),
           DoorController::stateName(last.state), last.source != nullptr ? last.source : "",
           lastAt,
           now.valid ? "true" : "false", TimeKeeper::sourceName(s_.clock.source()), nowText, tz,
           s_.alarm.pin(), s_.alarm.high() ? "true" : "false",
           cfg.alarmOnNormalDays ? "true" : "false",
           s_.factoryReset.pin(), static_cast<unsigned long>(s_.factoryReset.wifiHoldSeconds()),
           static_cast<unsigned long>(s_.factoryReset.allHoldSeconds()),
           s_.scheduler.todayIsHoliday() ? "true" : "false",
           cfg.scheduleEnabled ? "true" : "false",
           next.valid ? "true" : "false", DoorController::stateName(next.action), nextAt,
           s_.ap.ready() ? "on" : s_.ap.state() == WifiSupervisor::State::Off ? "off" : "failing",
           static_cast<long>(s_.ap.secondsUntilOff()), s_.ap.hostname(),
           StationManager::linkStateName(sta.link), ssid, ip, sta.rssi,
           sta.error != nullptr ? sta.error : "");  // errores: textos fijos sin comillas
  return sendText(req, "200 OK", "application/json", body);
}

esp_err_t SecureWebServer::sendSettings(httpd_req_t *req, const Settings &cfg) {
  char body[1024];
  int n = snprintf(body, sizeof(body),
                   "{\"servoRange\":%u,\"minPulse\":%u,\"maxPulse\":%u,"
                   "\"open\":%u,\"closed\":%u,\"max\":%u,\"enabled\":%s,"
                   "\"openTime\":\"%02u:%02u\",\"closeTime\":\"%02u:%02u\",\"days\":%u,"
                   "\"alarmAlways\":%s,\"tz\":%d,\"maxHolidays\":%u,\"holidays\":[",
                   cfg.servoRange, cfg.minPulseUs, cfg.maxPulseUs,
                   cfg.openAngle, cfg.closedAngle, cfg.servoRange,
                   cfg.scheduleEnabled ? "true" : "false", cfg.openMinute / 60,
                   cfg.openMinute % 60, cfg.closeMinute / 60, cfg.closeMinute % 60, cfg.days,
                   cfg.alarmOnNormalDays ? "true" : "false", cfg.tzOffsetMin,
                   static_cast<unsigned>(Settings::kMaxHolidays));
  for (size_t i = 0; i < cfg.holidayCount && n > 0 && n < static_cast<int>(sizeof(body)); ++i) {
    const uint32_t d = cfg.holidays[i];
    n += snprintf(body + n, sizeof(body) - n, "%s\"%04lu-%02lu-%02lu\"", i == 0 ? "" : ",",
                  static_cast<unsigned long>(d / 10000), static_cast<unsigned long>((d / 100) % 100),
                  static_cast<unsigned long>(d % 100));
  }
  if (n > 0 && n < static_cast<int>(sizeof(body))) {
    snprintf(body + n, sizeof(body) - n, "]}");
  }
  return sendText(req, "200 OK", "application/json", body);
}

esp_err_t SecureWebServer::handleRoot(httpd_req_t *req) {
  if (!self(req).authenticated(req)) return redirect(req, "/login");
  return sendText(req, "200 OK", "text/html; charset=utf-8", web_assets::kAppHtml);
}

esp_err_t SecureWebServer::handleLoginPage(httpd_req_t *req) {
  if (self(req).authenticated(req)) return redirect(req, "/");
  return sendLoginPage(req, "200 OK", nullptr);
}

esp_err_t SecureWebServer::handleLoginSubmit(httpd_req_t *req) {
  SecureWebServer &server = self(req);
  if (!isSameOriginRequest(req)) {
    Serial.println("[web] Login rechazado: el origen de la peticion no es esta web");
    return sendLoginPage(req, "403 Forbidden",
                         "Solicitud rechazada: envía el formulario desde esta misma página.");
  }
  if (!hasFormContentType(req)) {
    return sendText(req, "415 Unsupported Media Type", "text/plain", "Tipo no soportado");
  }

  char body[kMaxLoginBody];
  const BodyResult read = readBody(req, body, sizeof(body));
  if (read == BodyResult::TooLarge) {
    sendText(req, "413 Payload Too Large", "text/plain", "Demasiado grande");
    return ESP_FAIL;  // cierra el socket: no seguimos leyendo un cuerpo enorme
  }
  if (read == BodyResult::Failed) return ESP_FAIL;

  char password[kMaxLoginBody];
  const bool parsed = formField(body, "password", password, sizeof(password));
  mbedtls_platform_zeroize(body, sizeof(body));
  if (!parsed) {
    mbedtls_platform_zeroize(password, sizeof(password));
    return sendLoginPage(req, "400 Bad Request", "Solicitud no válida.");
  }

  char sessionId[WebAuth::kTokenHexLen + 1];
  uint32_t retryAfterSec = 0;
  const WebAuth::LoginResult result =
      server.s_.auth.login(password, clientIp(req), millis(), sessionId, retryAfterSec);
  mbedtls_platform_zeroize(password, sizeof(password));  // la contraseña no queda en RAM

  switch (result) {
    case WebAuth::LoginResult::Ok: {
      char cookie[160];
      snprintf(cookie, sizeof(cookie), "%s=%s; Path=/; Max-Age=%lu; HttpOnly; Secure; SameSite=Strict",
               kSessionCookie, sessionId,
               static_cast<unsigned long>(WebAuth::kSessionMaxLifetimeMs / 1000));
      httpd_resp_set_hdr(req, "Set-Cookie", cookie);  // `cookie` vive hasta el envío
      const esp_err_t err = redirect(req, "/");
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

esp_err_t SecureWebServer::handleLogout(httpd_req_t *req) {
  SecureWebServer &server = self(req);
  char csrf[WebAuth::kTokenHexLen + 1];
  if (isSameOriginRequest(req) && server.authenticated(req) &&
      readHeader(req, "X-CSRF-Token", csrf, sizeof(csrf)) && server.s_.auth.validateCsrf(csrf)) {
    server.s_.auth.logout();
    Serial.println("[auth] Sesion cerrada");
  }
  // Siempre se ordena al navegador borrar la cookie.
  httpd_resp_set_hdr(req, "Set-Cookie",
                     "__Host-sid=; Path=/; Max-Age=0; HttpOnly; Secure; SameSite=Strict");
  return sendText(req, "204 No Content", "text/plain", "");
}

esp_err_t SecureWebServer::handleState(httpd_req_t *req) {
  SecureWebServer &server = self(req);
  if (!server.authenticated(req)) return sendJsonError(req, "401 Unauthorized", "auth");
  return server.sendState(req);
}

esp_err_t SecureWebServer::handleDoor(httpd_req_t *req) {
  SecureWebServer &server = self(req);
  // Orden de comprobaciones: sesión/origen/CSRF -> formato -> ritmo -> datos.
  esp_err_t response;
  if (!server.authorizeMutation(req, response)) return response;

  const uint32_t now = millis();
  if (now - server.lastCommandMs_ < kMinCommandGapMs) {
    httpd_resp_set_hdr(req, "Retry-After", "1");
    return sendJsonError(req, "429 Too Many Requests", "rate");
  }

  char body[kMaxCommandBody];
  if (!readFormBody(req, body, sizeof(body), response)) return response;

  char action[8];
  if (!formField(body, "action", action, sizeof(action))) {
    return sendJsonError(req, "400 Bad Request", "action");
  }
  if (strcmp(action, "open") == 0) {
    server.s_.door.open("web");
  } else if (strcmp(action, "close") == 0) {
    server.s_.door.close("web");
  } else if (strcmp(action, "manual") == 0) {
    char angleText[4];
    uint64_t angle = 0;
    if (!formField(body, "angle", angleText, sizeof(angleText)) ||
        !parseUnsigned(angleText, 3, server.s_.servo.maxAngle(), angle)) {
      return sendJsonError(req, "400 Bad Request", "angle");
    }
    server.s_.door.manual(static_cast<uint16_t>(angle), "web");
  } else {
    return sendJsonError(req, "400 Bad Request", "action");
  }

  server.lastCommandMs_ = now;
  return server.sendState(req);
}

esp_err_t SecureWebServer::handleSettingsGet(httpd_req_t *req) {
  SecureWebServer &server = self(req);
  if (!server.authenticated(req)) return sendJsonError(req, "401 Unauthorized", "auth");
  return server.sendSettings(req, server.s_.settings.get());
}

esp_err_t SecureWebServer::handleSettingsPost(httpd_req_t *req) {
  SecureWebServer &server = self(req);
  esp_err_t response;
  if (!server.authorizeMutation(req, response)) return response;

  char body[kMaxSettingsBody];
  if (!readFormBody(req, body, sizeof(body), response)) return response;

  // Se parte de la configuración actual: la zona horaria no viene en el formulario.
  Settings next = server.s_.settings.get();
  char field[16];
  char dates[Settings::kMaxHolidays * 11 + 1];
  uint64_t number = 0;

  // Cada campo es obligatorio y se valida con su formato exacto. Los rangos
  // que dependen de otros campos (ángulos <= recorrido, pulsos) los comprueba
  // normalizeSettings() más abajo.
  if (!formField(body, "servoRange", field, sizeof(field)) || !parseUnsigned(field, 3, 360, number) ||
      !isSupportedServoRange(static_cast<uint16_t>(number))) {
    return sendJsonError(req, "400 Bad Request", "servoRange");
  }
  next.servoRange = static_cast<uint16_t>(number);
  if (!formField(body, "minPulse", field, sizeof(field)) || !parseUnsigned(field, 4, 2500, number)) {
    return sendJsonError(req, "400 Bad Request", "minPulse");
  }
  next.minPulseUs = static_cast<uint16_t>(number);
  if (!formField(body, "maxPulse", field, sizeof(field)) || !parseUnsigned(field, 4, 2500, number)) {
    return sendJsonError(req, "400 Bad Request", "maxPulse");
  }
  next.maxPulseUs = static_cast<uint16_t>(number);
  if (!formField(body, "open", field, sizeof(field)) || !parseUnsigned(field, 3, 360, number)) {
    return sendJsonError(req, "400 Bad Request", "open");
  }
  next.openAngle = static_cast<uint16_t>(number);
  if (!formField(body, "closed", field, sizeof(field)) || !parseUnsigned(field, 3, 360, number)) {
    return sendJsonError(req, "400 Bad Request", "closed");
  }
  next.closedAngle = static_cast<uint16_t>(number);
  if (!formField(body, "enabled", field, sizeof(field)) || !parseFlag(field, next.scheduleEnabled)) {
    return sendJsonError(req, "400 Bad Request", "enabled");
  }
  if (!formField(body, "openTime", field, sizeof(field)) || !parseClock(field, next.openMinute)) {
    return sendJsonError(req, "400 Bad Request", "openTime");
  }
  if (!formField(body, "closeTime", field, sizeof(field)) || !parseClock(field, next.closeMinute)) {
    return sendJsonError(req, "400 Bad Request", "closeTime");
  }
  if (!formField(body, "days", field, sizeof(field)) || !parseUnsigned(field, 3, 0x7F, number)) {
    return sendJsonError(req, "400 Bad Request", "days");
  }
  next.days = static_cast<uint8_t>(number);
  if (!formField(body, "alarmAlways", field, sizeof(field)) ||
      !parseFlag(field, next.alarmOnNormalDays)) {
    return sendJsonError(req, "400 Bad Request", "alarmAlways");
  }
  if (!formField(body, "holidays", dates, sizeof(dates)) || !parseDateList(dates, next)) {
    return sendJsonError(req, "400 Bad Request", "holidays");
  }

  const TimeKeeper::LocalTime today = server.s_.clock.now();
  const char *error = normalizeSettings(next, today.valid ? today.ymd : 0);
  if (error != nullptr) return sendJsonError(req, "400 Bad Request", error);
  if (!server.s_.settings.save(next)) return sendJsonError(req, "500 Internal Server Error", "nvs");

  server.s_.door.applySettings();
  Serial.println("[cfg] Configuracion guardada desde la web");
  return server.sendSettings(req, next);
}

esp_err_t SecureWebServer::handleTime(httpd_req_t *req) {
  SecureWebServer &server = self(req);
  esp_err_t response;
  if (!server.authorizeMutation(req, response)) return response;

  char body[kMaxCommandBody];
  if (!readFormBody(req, body, sizeof(body), response)) return response;

  char field[20];
  int64_t epochMs = 0;
  int64_t tz = 0;
  if (!formField(body, "epoch", field, sizeof(field)) ||
      !parseSigned(field, 15, 0, 4102444800000LL, epochMs) ||  // hasta el año 2100
      !formField(body, "tz", field, sizeof(field)) || !parseSigned(field, 3, -720, 840, tz)) {
    return sendJsonError(req, "400 Bad Request", "time");
  }

  // La zona horaria se toma siempre del navegador; se guarda solo si cambia.
  Settings cfg = server.s_.settings.get();
  if (cfg.tzOffsetMin != tz) {
    cfg.tzOffsetMin = static_cast<int16_t>(tz);
    server.s_.settings.save(cfg);
    Serial.printf("[hora] Zona horaria: UTC%+d:%02d\n", static_cast<int>(tz / 60),
                  static_cast<int>(llabs(tz % 60)));
  }
  server.s_.clock.setOffsetMinutes(static_cast<int16_t>(tz));
  const bool applied = server.s_.clock.submitBrowserTime(epochMs);
  return sendText(req, "200 OK", "application/json",
                  applied ? "{\"applied\":true}" : "{\"applied\":false}");
}

esp_err_t SecureWebServer::handleFactoryReset(httpd_req_t *req) {
  SecureWebServer &server = self(req);
  esp_err_t response;
  if (!server.authorizeMutation(req, response)) return response;

  char body[kMaxLoginBody];
  if (!readFormBody(req, body, sizeof(body), response)) return response;

  char scopeText[8];
  FactoryReset::Scope scope = FactoryReset::Scope::None;
  if (formField(body, "scope", scopeText, sizeof(scopeText))) {
    if (strcmp(scopeText, "wifi") == 0) scope = FactoryReset::Scope::Wifi;
    if (strcmp(scopeText, "all") == 0) scope = FactoryReset::Scope::All;
  }
  if (scope == FactoryReset::Scope::None) {
    mbedtls_platform_zeroize(body, sizeof(body));
    return sendJsonError(req, "400 Bad Request", "alcance no válido");
  }

  // Acción destructiva: además de la sesión y el token CSRF se exige repetir la
  // contraseña (una sesión olvidada abierta no basta para borrarlo todo).
  char password[kMaxLoginBody];
  const bool parsed = formField(body, "password", password, sizeof(password));
  mbedtls_platform_zeroize(body, sizeof(body));
  if (!parsed) {
    mbedtls_platform_zeroize(password, sizeof(password));
    return sendJsonError(req, "400 Bad Request", "falta la contraseña");
  }
  uint32_t retryAfterSec = 0;
  const WebAuth::LoginResult result =
      server.s_.auth.reauthenticate(password, clientIp(req), millis(), retryAfterSec);
  mbedtls_platform_zeroize(password, sizeof(password));

  if (result == WebAuth::LoginResult::LockedOut) {
    char retry[12];
    snprintf(retry, sizeof(retry), "%lu", static_cast<unsigned long>(retryAfterSec));
    httpd_resp_set_hdr(req, "Retry-After", retry);
    return sendJsonError(req, "429 Too Many Requests", "demasiados intentos, espera");
  }
  // 403 (no 401): la sesión sigue siendo válida, solo falló la confirmación.
  if (result != WebAuth::LoginResult::Ok) return sendJsonError(req, "403 Forbidden", "contraseña incorrecta");

  server.s_.factoryReset.request(scope, "web");
  return sendText(req, "202 Accepted", "application/json", "{\"reset\":true}");
}

esp_err_t SecureWebServer::handleWifiNetworks(httpd_req_t *req) {
  SecureWebServer &server = self(req);
  if (!server.authenticated(req)) return sendJsonError(req, "401 Unauthorized", "auth");

  StationManager::Network networks[StationManager::kMaxNetworks];
  const size_t count = server.s_.station.copyNetworks(networks, StationManager::kMaxNetworks);
  const StationManager::Status sta = server.s_.station.status();

  // Respuesta por trozos (chunked): no hace falta un buffer grande en la pila.
  setSecurityHeaders(req);
  httpd_resp_set_type(req, "application/json");
  char chunk[kEscapedSsidSize + 96];
  snprintf(chunk, sizeof(chunk), "{\"scan\":\"%s\",\"networks\":[",
           StationManager::scanStateName(sta.scan));
  httpd_resp_sendstr_chunk(req, chunk);
  bool first = true;
  for (size_t i = 0; i < count; ++i) {
    char ssid[kEscapedSsidSize];
    if (!jsonEscape(networks[i].ssid, ssid, sizeof(ssid))) continue;
    snprintf(chunk, sizeof(chunk),
             "%s{\"ssid\":\"%s\",\"rssi\":%d,\"ch\":%u,\"auth\":\"%s\",\"ok\":%s}",
             first ? "" : ",", ssid, networks[i].rssi, networks[i].channel,
             StationManager::authName(networks[i].auth),
             StationManager::isSupportedAuth(networks[i].auth) ? "true" : "false");
    httpd_resp_sendstr_chunk(req, chunk);
    first = false;
  }
  httpd_resp_sendstr_chunk(req, "]}");
  return httpd_resp_sendstr_chunk(req, nullptr);
}

esp_err_t SecureWebServer::handleWifiScan(httpd_req_t *req) {
  SecureWebServer &server = self(req);
  esp_err_t response;
  if (!server.authorizeMutation(req, response)) return response;
  if (!server.s_.station.requestScan(millis())) {
    httpd_resp_set_hdr(req, "Retry-After", "5");
    return sendJsonError(req, "429 Too Many Requests", "rate");
  }
  return sendText(req, "202 Accepted", "application/json", "{\"scan\":\"scanning\"}");
}

esp_err_t SecureWebServer::handleWifiConnect(httpd_req_t *req) {
  SecureWebServer &server = self(req);
  esp_err_t response;
  if (!server.authorizeMutation(req, response)) return response;

  char body[kMaxWifiBody];
  if (!readFormBody(req, body, sizeof(body), response)) return response;

  // Buffers del tamaño codificado (%XX = 3 bytes por carácter); tras decodificar
  // StationManager valida las longitudes reales (SSID 1-32, clave 8-63).
  char ssid[StationManager::kMaxSsidLen * 3 + 1];
  char password[StationManager::kMaxPasswordLen * 3 + 1];
  const bool ok = formField(body, "ssid", ssid, sizeof(ssid)) &&
                  formField(body, "password", password, sizeof(password)) &&
                  server.s_.station.requestConnect(ssid, password);
  mbedtls_platform_zeroize(body, sizeof(body));
  mbedtls_platform_zeroize(password, sizeof(password));  // la clave no queda en esta pila
  if (!ok) return sendJsonError(req, "400 Bad Request", "invalid");
  return sendText(req, "202 Accepted", "application/json", "{\"sta\":\"connecting\"}");
}

esp_err_t SecureWebServer::handleWifiForget(httpd_req_t *req) {
  SecureWebServer &server = self(req);
  esp_err_t response;
  if (!server.authorizeMutation(req, response)) return response;
  server.s_.station.requestForget();
  return sendText(req, "202 Accepted", "application/json", "{\"sta\":\"idle\"}");
}

esp_err_t SecureWebServer::handleStyle(httpd_req_t *req) {
  return sendText(req, "200 OK", "text/css; charset=utf-8", web_assets::kStyleCss);
}

esp_err_t SecureWebServer::handleScript(httpd_req_t *req) {
  return sendText(req, "200 OK", "text/javascript; charset=utf-8", web_assets::kAppJs);
}

esp_err_t SecureWebServer::handleNotFound(httpd_req_t *req, httpd_err_code_t /*error*/) {
  return sendText(req, "404 Not Found", "text/plain", "No encontrado");
}
