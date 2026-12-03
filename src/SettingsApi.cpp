#include "SettingsApi.h"

#include <Arduino.h>

#include "FormParser.h"
#include "HttpUtil.h"
#include "Log.h"

using http::Access;
using http::Activity;

namespace {
constexpr size_t kMaxSettingsBody = 1024;  // 40 fechas codificadas + resto de campos
constexpr size_t kMaxTimeBody = 64;
constexpr size_t kMaxLedBody = 128;

// Cada fecha "AAAA-MM-DD" ocupa 10 caracteres y la coma que la separa llega
// codificada como "%2C" (3): 13 por fecha.
constexpr size_t kEncodedDatesSize = Settings::kMaxHolidays * 13 + 1;

// Lectores de campos obligatorios: false si falta, no cabe o no tiene el formato exacto.
bool readUnsigned(const char *body, const char *key, size_t maxDigits, uint64_t maxValue,
                  uint64_t &out) {
  char field[16];
  return http::formField(body, key, field, sizeof(field)) &&
         form::parseUnsigned(field, maxDigits, maxValue, out);
}

bool readFlag(const char *body, const char *key, bool &out) {
  char field[4];
  return http::formField(body, key, field, sizeof(field)) && form::parseFlag(field, out);
}

bool readClock(const char *body, const char *key, uint16_t &out) {
  char field[8];
  return http::formField(body, key, field, sizeof(field)) && form::parseClock(field, out);
}

bool readHolidays(const char *body, Settings &s) {
  char dates[kEncodedDatesSize];
  size_t count = 0;
  if (!http::formField(body, "holidays", dates, sizeof(dates)) ||
      !form::parseDateList(dates, s.holidays, Settings::kMaxHolidays, count)) {
    return false;
  }
  for (size_t i = 0; i < count; ++i) {
    if (!isValidDate(s.holidays[i])) return false;  // formato bien pero p. ej. 31 de febrero
  }
  s.holidayCount = static_cast<uint8_t>(count);
  return true;
}
}  // namespace

SettingsApi::SettingsApi(SettingsStore &settings, ActuatorBank &actuators, TimeKeeper &clock)
    : settings_(settings), actuators_(actuators), clock_(clock) {}

void SettingsApi::registerRoutes(SecureWebServer &server) {
  server.addRoute({"/api/settings", HTTP_GET, Access::Session, Activity::Background, 0, this,
                   &http::bind<SettingsApi, &SettingsApi::getSettings>});
  server.addRoute({"/api/settings", HTTP_POST, Access::Mutation, Activity::User, kMaxSettingsBody,
                   this, &http::bind<SettingsApi, &SettingsApi::postSettings>});
  // La web envía la hora sola cada 10 min: no renueva la inactividad de la sesión.
  // También "Usuario": su móvil puede dar la hora (NTP sigue teniendo prioridad).
  server.addRoute({"/api/time", HTTP_POST, Access::Mutation, Activity::Background, kMaxTimeBody,
                   this, &http::bind<SettingsApi, &SettingsApi::postTime>, Role::User});
  server.addRoute({"/api/led", HTTP_POST, Access::Mutation, Activity::User, kMaxLedBody, this,
                   &http::bind<SettingsApi, &SettingsApi::postLed>});
}

esp_err_t SettingsApi::sendSettings(httpd_req_t *req, const Settings &cfg) {
  char openTime[6], closeTime[6], nightFrom[6], nightTo[6];
  snprintf(openTime, sizeof(openTime), "%02u:%02u", cfg.openMinute / 60, cfg.openMinute % 60);
  snprintf(closeTime, sizeof(closeTime), "%02u:%02u", cfg.closeMinute / 60, cfg.closeMinute % 60);
  snprintf(nightFrom, sizeof(nightFrom), "%02u:%02u", cfg.led.nightStartMin / 60, cfg.led.nightStartMin % 60);
  snprintf(nightTo, sizeof(nightTo), "%02u:%02u", cfg.led.nightEndMin / 60, cfg.led.nightEndMin % 60);

  http::HttpJsonWriter json(req);
  json.beginObject();
  json.number("servoRange", cfg.servoRange);
  json.number("minPulse", cfg.minPulseUs);
  json.number("maxPulse", cfg.maxPulseUs);
  json.number("open", cfg.openAngle);
  json.number("closed", cfg.closedAngle);
  json.number("max", cfg.servoRange);
  json.boolean("enabled", cfg.scheduleEnabled);
  json.string("openTime", openTime);
  json.string("closeTime", closeTime);
  json.number("openDays", cfg.openDays);    // bit 0 = domingo ... bit 6 = sábado
  json.number("closeDays", cfg.closeDays);
  json.number("tz", cfg.tzOffsetMin);
  json.number("maxHolidays", Settings::kMaxHolidays);
  json.beginArray("holidays");
  for (size_t i = 0; i < cfg.holidayCount; ++i) {
    const uint32_t d = cfg.holidays[i];
    char date[11];
    snprintf(date, sizeof(date), "%04lu-%02lu-%02lu", static_cast<unsigned long>(d / 10000),
             static_cast<unsigned long>((d / 100) % 100), static_cast<unsigned long>(d % 100));
    json.item(date);
  }
  json.end();
  json.beginObject("led");  // LED de estado (POST /api/led)
  json.number("brightness", cfg.led.brightnessPct);
  json.boolean("nightOff", cfg.led.nightOff);
  json.string("nightFrom", nightFrom);
  json.string("nightTo", nightTo);
  json.end();
  json.end();
  return json.send();
}

esp_err_t SettingsApi::getSettings(http::Request &request) {
  return sendSettings(request.raw, settings_.get());
}

esp_err_t SettingsApi::postSettings(http::Request &request) {
  httpd_req_t *req = request.raw;
  const char *body = request.body;

  // Se parte de la configuración actual: la zona horaria no viene en el formulario.
  Settings next = settings_.get();
  uint64_t number = 0;

  // Cada campo es obligatorio y se valida con su formato exacto. Los rangos
  // que dependen de otros campos (ángulos <= recorrido, pulsos) los comprueba
  // normalizeSettings() más abajo.
  if (!readUnsigned(body, "servoRange", 3, 360, number) ||
      !isSupportedServoRange(static_cast<uint16_t>(number))) {
    return http::sendJsonError(req, "400 Bad Request", "servoRange");
  }
  next.servoRange = static_cast<uint16_t>(number);
  if (!readUnsigned(body, "minPulse", 4, 2500, number)) {
    return http::sendJsonError(req, "400 Bad Request", "minPulse");
  }
  next.minPulseUs = static_cast<uint16_t>(number);
  if (!readUnsigned(body, "maxPulse", 4, 2500, number)) {
    return http::sendJsonError(req, "400 Bad Request", "maxPulse");
  }
  next.maxPulseUs = static_cast<uint16_t>(number);
  if (!readUnsigned(body, "open", 3, 360, number)) {
    return http::sendJsonError(req, "400 Bad Request", "open");
  }
  next.openAngle = static_cast<uint16_t>(number);
  if (!readUnsigned(body, "closed", 3, 360, number)) {
    return http::sendJsonError(req, "400 Bad Request", "closed");
  }
  next.closedAngle = static_cast<uint16_t>(number);
  if (!readFlag(body, "enabled", next.scheduleEnabled)) {
    return http::sendJsonError(req, "400 Bad Request", "enabled");
  }
  if (!readClock(body, "openTime", next.openMinute)) {
    return http::sendJsonError(req, "400 Bad Request", "openTime");
  }
  if (!readClock(body, "closeTime", next.closeMinute)) {
    return http::sendJsonError(req, "400 Bad Request", "closeTime");
  }
  if (!readUnsigned(body, "openDays", 3, 0x7F, number)) {
    return http::sendJsonError(req, "400 Bad Request", "openDays");
  }
  next.openDays = static_cast<uint8_t>(number);
  if (!readUnsigned(body, "closeDays", 3, 0x7F, number)) {
    return http::sendJsonError(req, "400 Bad Request", "closeDays");
  }
  next.closeDays = static_cast<uint8_t>(number);
  if (!readHolidays(body, next)) return http::sendJsonError(req, "400 Bad Request", "holidays");

  const TimeKeeper::LocalTime today = clock_.now();
  const char *error = normalizeSettings(next, today.valid ? today.ymd : 0);
  if (error != nullptr) return http::sendJsonError(req, "400 Bad Request", error);
  if (!settings_.save(next)) return http::sendJsonError(req, "500 Internal Server Error", "nvs");

  actuators_.applySettings();  // servo y relés: calibración, nivel activo, habilitado
  LOGI("cfg", "Configuracion guardada desde la web");
  return sendSettings(req, next);
}

esp_err_t SettingsApi::postLed(http::Request &request) {
  httpd_req_t *req = request.raw;
  Settings next = settings_.get();
  uint64_t brightness = 0;
  if (!readUnsigned(request.body, "brightness", 3, LedSettings::kMaxBrightness, brightness)) {
    return http::sendJsonError(req, "400 Bad Request", "brightness");
  }
  next.led.brightnessPct = static_cast<uint8_t>(brightness);
  if (!readFlag(request.body, "nightOff", next.led.nightOff)) {
    return http::sendJsonError(req, "400 Bad Request", "nightOff");
  }
  if (!readClock(request.body, "nightFrom", next.led.nightStartMin)) {
    return http::sendJsonError(req, "400 Bad Request", "nightFrom");
  }
  if (!readClock(request.body, "nightTo", next.led.nightEndMin)) {
    return http::sendJsonError(req, "400 Bad Request", "nightTo");
  }

  const TimeKeeper::LocalTime today = clock_.now();
  const char *error = normalizeSettings(next, today.valid ? today.ymd : 0);
  if (error != nullptr) return http::sendJsonError(req, "400 Bad Request", error);
  if (!settings_.save(next)) return http::sendJsonError(req, "500 Internal Server Error", "nvs");
  LOGI("cfg", "LED: brillo %u %%, modo noche %s", next.led.brightnessPct, next.led.nightOff ? "si" : "no");
  return sendSettings(req, next);  // App lee el brillo nuevo en menos de 0,1 s
}

esp_err_t SettingsApi::postTime(http::Request &request) {
  char field[20];
  int64_t epochMs = 0;
  int64_t tz = 0;
  if (!http::formField(request.body, "epoch", field, sizeof(field)) ||
      !form::parseSigned(field, 15, 0, 4102444800000LL, epochMs) ||  // hasta el año 2100
      !http::formField(request.body, "tz", field, sizeof(field)) ||
      !form::parseSigned(field, 3, -720, 840, tz)) {
    return http::sendJsonError(request.raw, "400 Bad Request", "time");
  }

  // La zona horaria se toma siempre del navegador; se guarda solo si cambia.
  Settings cfg = settings_.get();
  if (cfg.tzOffsetMin != tz) {
    cfg.tzOffsetMin = static_cast<int16_t>(tz);
    settings_.save(cfg);
    LOGI("hora", "Zona horaria: UTC%+d:%02d", static_cast<int>(tz / 60),
                  static_cast<int>(llabs(tz % 60)));
  }
  clock_.setOffsetMinutes(static_cast<int16_t>(tz));
  const bool applied = clock_.submitBrowserTime(epochMs);
  return http::sendText(request.raw, "200 OK", "application/json",
                        applied ? "{\"applied\":true}" : "{\"applied\":false}");
}
