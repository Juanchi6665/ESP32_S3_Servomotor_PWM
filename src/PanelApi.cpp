#include "PanelApi.h"

#include <Arduino.h>
#include <cstring>

#include "FormParser.h"
#include "HttpUtil.h"

using http::Access;
using http::Activity;

namespace {
constexpr size_t kMaxCommandBody = 64;
}  // namespace

PanelApi::PanelApi(const Services &services) : s_(services) {}

void PanelApi::registerRoutes(SecureWebServer &server) {
  // Sondeo automático de la web cada 1,5 s: no cuenta como actividad.
  // Pantalla Control: también para "Usuario".
  server.addRoute({"/api/state", HTTP_GET, Access::Session, Activity::Background, 0, this,
                   &http::bind<PanelApi, &PanelApi::getState>, Role::User});
  server.addRoute({"/api/door", HTTP_POST, Access::Mutation, Activity::User, kMaxCommandBody, this,
                   &http::bind<PanelApi, &PanelApi::postDoor>, Role::User});
}

esp_err_t PanelApi::getState(http::Request &request) { return sendState(request); }

esp_err_t PanelApi::postDoor(http::Request &request) {
  httpd_req_t *req = request.raw;
  const uint32_t now = millis();
  if (now - lastCommandMs_ < kMinCommandGapMs) {
    httpd_resp_set_hdr(req, "Retry-After", "1");
    return http::sendJsonError(req, "429 Too Many Requests", "rate");
  }

  char action[8];
  if (!http::formField(request.body, "action", action, sizeof(action))) {
    return http::sendJsonError(req, "400 Bad Request", "action");
  }
  // target: servo | relay1 | relay2 | all (todos los habilitados). Sin target: el servo.
  char targetText[8] = "servo";
  if (httpd_query_key_value(request.body, "target", targetText, sizeof(targetText)) ==
      ESP_ERR_HTTPD_RESULT_TRUNC) {
    return http::sendJsonError(req, "400 Bad Request", "target");
  }
  bool all = strcmp(targetText, "all") == 0;
  ActuatorId target = ActuatorId::Servo;
  if (!all) {
    bool known = false;
    for (size_t i = 0; i < kActuatorCount && !known; ++i) {
      if (strcmp(targetText, ActuatorBank::idName(static_cast<ActuatorId>(i))) == 0) {
        target = static_cast<ActuatorId>(i);
        known = true;
      }
    }
    if (!known) return http::sendJsonError(req, "400 Bad Request", "target");
  }

  // Resultado de cada actuador, para que la web diga "ya está cerrado", "cierre
  // pendiente"... (solo los que recibieron la orden).
  CommandReport report;
  if (strcmp(action, "open") == 0 || strcmp(action, "close") == 0) {
    const ActuatorCommand command =
        action[0] == 'o' ? ActuatorCommand::Open : ActuatorCommand::Close;
    if (all) {
      s_.actuators.commandAll(command, "web", report.results);
      for (bool &p : report.present) p = true;
    } else {
      const CommandResult result = s_.actuators.command(target, command, "web");
      if (result == CommandResult::Disabled) {
        return http::sendJsonError(req, "409 Conflict", "actuador deshabilitado");
      }
      if (result == CommandResult::NotCommandable) {
        return http::sendJsonError(req, "400 Bad Request", "el relé 2 sigue al relé 1");
      }
      report.present[static_cast<size_t>(target)] = true;
      report.results[static_cast<size_t>(target)] = result;
    }
  } else if (strcmp(action, "manual") == 0) {
    if (all || target != ActuatorId::Servo) return http::sendJsonError(req, "400 Bad Request", "target");
    if (!s_.actuators.isEnabled(ActuatorId::Servo)) {
      return http::sendJsonError(req, "409 Conflict", "actuador deshabilitado");
    }
    char angleText[4];
    uint64_t angle = 0;
    if (!http::formField(request.body, "angle", angleText, sizeof(angleText)) ||
        !form::parseUnsigned(angleText, 3, s_.servo.maxAngle(), angle)) {
      return http::sendJsonError(req, "400 Bad Request", "angle");
    }
    s_.door.manual(static_cast<uint16_t>(angle), "web");
  } else {
    return http::sendJsonError(req, "400 Bad Request", "action");
  }

  lastCommandMs_ = now;
  return sendState(request, &report);
}

esp_err_t PanelApi::sendState(const http::Request &request, const CommandReport *report) {
  httpd_req_t *req = request.raw;
  const bool admin = request.role == Role::Admin;
  const Settings cfg = s_.settings.get();
  const int16_t tz = s_.clock.offsetMinutes();

  const TimeKeeper::LocalTime now = s_.clock.now();
  char nowText[20];
  TimeKeeper::format(now, nowText, sizeof(nowText));

  const DoorController::Action last = s_.door.lastAction();
  char lastAt[20];
  TimeKeeper::formatUtc(last.when, tz, lastAt, sizeof(lastAt));

  const Scheduler::Next next = s_.scheduler.next();
  char nextAt[20] = "";
  if (next.valid) TimeKeeper::format(TimeKeeper::fromLocalEpoch(next.localMinute * 60), nextAt, sizeof(nextAt));

  http::HttpJsonWriter json(req);
  json.beginObject();
  json.string("csrf", s_.auth.csrfToken(request.role));
  json.string("role", access_rules::roleName(request.role));  // la web oculta a "user" todo menos Control

  json.beginObject("door");
  json.string("state", DoorController::stateName(s_.door.state()));
  json.number("target", s_.servo.targetAngle());
  json.number("current", s_.servo.currentAngle());
  json.boolean("moving", s_.servo.moving());
  json.boolean("ready", s_.servo.ready());
  json.number("open", cfg.openAngle);
  json.number("closed", cfg.closedAngle);
  json.number("max", s_.servo.maxAngle());
  json.end();

  json.beginObject("last");
  json.string("state", DoorController::stateName(last.state));
  json.string("source", last.source);
  json.string("at", lastAt);
  json.end();

  json.beginObject("clock");
  json.boolean("valid", now.valid);
  json.string("source", TimeKeeper::sourceName(s_.clock.source()));
  json.string("rtc", TimeKeeper::rtcStateName(s_.clock.rtcState()));  // DS3231: absent | stopped | ok
  json.string("now", nowText);
  json.number("tz", tz);
  json.end();

  s_.io.writeStatus(json);      // "actuators", "inputs"
  if (admin) s_.system.writeStatus(json);  // "reset", "firmware", "user"

  json.beginObject("today");
  json.boolean("holiday", s_.scheduler.todayIsHoliday());
  json.end();

  json.beginObject("schedule");
  json.boolean("enabled", cfg.scheduleEnabled);
  json.end();

  json.beginObject("next");
  json.boolean("valid", next.valid);
  json.string("action", DoorController::stateName(next.action));
  json.string("at", nextAt);
  json.end();

  if (admin) s_.wifi.writeStatus(json);  // "clients", "ap", "sta"

  if (report != nullptr) {  // solo en la respuesta a una orden de la web
    json.beginArray("command");
    for (size_t i = 0; i < kCommandableCount; ++i) {
      if (!report->present[i]) continue;
      json.beginObject();
      json.string("id", ActuatorBank::idName(static_cast<ActuatorId>(i)));
      json.string("name", cfg.actuators[i].name);
      json.string("result", commandResultName(report->results[i]));
      json.end();
    }
    json.end();
  }

  json.end();
  return json.send();
}
