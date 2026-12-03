#include "IoApi.h"

#include <cstring>

#include "DoorController.h"
#include "FormParser.h"
#include "HttpUtil.h"
#include "InputRules.h"
#include "Log.h"

using http::Access;
using http::Activity;

namespace {
// 6 nombres de hasta 24 bytes codificados (%XX = ×3) + flags + 6 asociaciones
// + 8 campos del par (≈ 93 B) + 3 "i<N>enabled" y 3 "i<N>activeLow" (≈ 85 B)
// ≈ 916 B en el peor caso (< 1024: queda poco margen).
constexpr size_t kMaxIoBody = SecureWebServer::kMaxBodyBytes;

const char *commandName(ActuatorCommand c) {
  switch (c) {
    case ActuatorCommand::Open: return "open";
    case ActuatorCommand::Close: return "close";
    case ActuatorCommand::None:
    default: return "none";
  }
}

const char *modeName(InputMode m) { return m == InputMode::HighOnly ? "high" : "return"; }

// "none" | "open,return" | "open,high" | "close,return" | "close,high"
bool parseBinding(const char *text, InputBinding &out) {
  if (strcmp(text, "none") == 0) {
    out = InputBinding{};
    return true;
  }
  const char *comma = strchr(text, ',');
  if (comma == nullptr) return false;
  const size_t actionLen = static_cast<size_t>(comma - text);
  ActuatorCommand action;
  if (actionLen == 4 && strncmp(text, "open", 4) == 0) {
    action = ActuatorCommand::Open;
  } else if (actionLen == 5 && strncmp(text, "close", 5) == 0) {
    action = ActuatorCommand::Close;
  } else {
    return false;
  }
  InputMode mode;
  if (strcmp(comma + 1, "return") == 0) {
    mode = InputMode::WithReturn;
  } else if (strcmp(comma + 1, "high") == 0) {
    mode = InputMode::HighOnly;
  } else {
    return false;
  }
  out.action = action;
  out.mode = mode;
  return true;
}

// Nombre: 1-24 bytes sin caracteres de control (el búfer admite el valor codificado).
bool readName(const char *body, const char *key, char (&out)[kIoNameSize]) {
  char field[kIoNameSize * 3 + 1];
  if (!http::formField(body, key, field, sizeof(field))) return false;
  if (strlen(field) >= kIoNameSize || !isValidIoName(field, kIoNameSize)) return false;
  strlcpy(out, field, sizeof(out));
  return true;
}

bool readFlag(const char *body, const char *key, bool &out) {
  char field[4];
  return http::formField(body, key, field, sizeof(field)) && form::parseFlag(field, out);
}

// Entero sin signo de hasta 5 cifras y como mucho `maxValue` (el rango fino lo
// comprueba normalizeSettings, con mensajes claros).
template <class T>
bool readNumber(const char *body, const char *key, uint32_t maxValue, T &out) {
  char field[8];
  uint64_t value = 0;
  if (!http::formField(body, key, field, sizeof(field)) || !form::parseUnsigned(field, 5, maxValue, value)) {
    return false;
  }
  out = static_cast<T>(value);
  return true;
}

const char *kindName(OutputKind kind) { return kind == OutputKind::Pwm ? "pwm" : "relay"; }

const char *reverseName(ReverseMode mode) {
  switch (mode) {
    case ReverseMode::Return: return "return";
    case ReverseMode::Cut: return "cut";
    case ReverseMode::Wait:
    default: return "wait";
  }
}

bool parseReverse(const char *text, ReverseMode &out) {
  const ReverseMode modes[] = {ReverseMode::Wait, ReverseMode::Return, ReverseMode::Cut};
  for (ReverseMode m : modes) {
    if (strcmp(text, reverseName(m)) == 0) {
      out = m;
      return true;
    }
  }
  return false;
}
}  // namespace

IoApi::IoApi(SettingsStore &settings, ActuatorBank &actuators, RelayPair &relays, InputManager &inputs,
             CloseSensor &sensor, TimeKeeper &clock)
    : settings_(settings),
      actuators_(actuators),
      relays_(relays),
      inputs_(inputs),
      sensor_(sensor),
      clock_(clock) {}

void IoApi::registerRoutes(SecureWebServer &server) {
  server.addRoute({"/api/io", HTTP_GET, Access::Session, Activity::Background, 0, this,
                   &http::bind<IoApi, &IoApi::getIo>});
  server.addRoute({"/api/io", HTTP_POST, Access::Mutation, Activity::User, kMaxIoBody, this,
                   &http::bind<IoApi, &IoApi::postIo>});
}

void IoApi::writeStatus(JsonWriter &json) const {
  const Settings cfg = settings_.get();
  json.beginArray("actuators");
  for (size_t i = 0; i < kActuatorCount; ++i) {
    const ActuatorId id = static_cast<ActuatorId>(i);
    const ActuatorSettings &a = cfg.actuators[i];
    const bool commandable = ActuatorBank::isCommandable(id);
    json.beginObject();
    json.string("id", ActuatorBank::idName(id));
    json.string("name", a.name);  // texto del usuario: JsonWriter lo escapa
    json.boolean("commandable", commandable);  // false = relé 2 (sigue al relé 1)
    json.boolean("enabled", actuators_.isEnabled(id));
    json.boolean("scheduled", commandable && a.scheduled);
    // Par: última orden aceptada (abierto/cerrado); el relé 2 devuelve la del par.
    json.string("state", DoorController::stateName(actuators_.stateOf(id)));
    json.boolean("pending", commandable && actuators_.closePending(id));  // cierre esperando al sensor
    json.boolean("ready", actuators_.at(id).ready());
    json.end();
  }
  json.end();

  // Pulso del par en este momento (lo que hay de verdad en las salidas).
  const RelayPair::Status pulse = relays_.status();
  json.beginObject("pulse");
  json.string("kind", kindName(pulse.kind));
  json.boolean("pwmReady", pulse.pwmReady);
  json.string("active", commandName(pulse.active));  // pulso en curso o esperando el tiempo muerto
  json.boolean("deadTime", pulse.deadTime);
  json.string("queued", commandName(pulse.queued));  // orden para el final del pulso (Esperar)
  json.string("mode", reverseName(pulse.mode));
  json.number("remainingMs", pulse.remainingMs);
  json.number("out1", pulse.level1);  // ‰ (0 = apagada)
  json.number("out2", pulse.level2);
  json.end();

  // Última orden del par (como "last" del servo en PanelApi): quién y cuándo.
  const ActuatorAction last = relays_.lastAction();
  char lastAt[20];
  TimeKeeper::formatUtc(last.when, clock_.offsetMinutes(), lastAt, sizeof(lastAt));
  json.beginObject("relayLast");
  json.string("state", DoorController::stateName(last.state));
  json.string("source", last.source);
  json.string("at", lastAt);
  json.end();

  json.beginObject("sensor");  // sensor de cierre (GPIO5)
  json.number("pin", sensor_.pin());
  json.boolean("enabled", cfg.closeSensorEnabled);
  json.boolean("active", sensor_.active());  // activado = puerta cerrada (según la polaridad)
  json.boolean("high", sensor_.pinHigh());
  json.boolean("openLow", sensor_.openLow());
  json.end();

  json.beginArray("inputs");
  for (size_t i = 0; i < kInputCount; ++i) {
    json.beginObject();
    json.string("name", cfg.inputs[i].name);
    json.number("pin", inputs_.pin(i));
    json.boolean("high", inputs_.high(i));
    json.boolean("activeLow", cfg.inputs[i].activeLow);
    json.boolean("active", input_rules::isActiveLevel(inputs_.high(i), cfg.inputs[i].activeLow));
    json.boolean("holidaysOnly", cfg.inputs[i].holidaysOnly);
    json.boolean("enabled", cfg.inputs[i].enabled);  // deshabilitada: Control no la muestra
    json.end();
  }
  json.end();
}

esp_err_t IoApi::sendIo(httpd_req_t *req, const Settings &cfg) {
  http::HttpJsonWriter json(req);
  json.beginObject();
  json.number("nameMax", kIoNameSize - 1);
  json.boolean("sensorEnabled", cfg.closeSensorEnabled);
  json.boolean("sensorOpenLow", cfg.closeSensorOpenLow);  // true = puerta abierta con el pin en BAJO
  json.number("sensorPin", sensor_.pin());
  json.beginArray("actuators");
  for (size_t i = 0; i < kActuatorCount; ++i) {
    const ActuatorId id = static_cast<ActuatorId>(i);
    const ActuatorSettings &a = cfg.actuators[i];
    json.beginObject();
    json.string("id", ActuatorBank::idName(id));
    json.string("name", a.name);
    json.boolean("commandable", ActuatorBank::isCommandable(id));
    json.boolean("enabled", a.enabled);      // relé 2: no se usa (manda el relé 1)
    json.boolean("scheduled", a.scheduled);  // relé 2: no se usa
    json.boolean("activeLow", a.activeLow);
    json.end();
  }
  json.end();
  const PairOutputSettings &p = cfg.pairOutput;
  json.beginObject("pair");
  json.string("kind", kindName(p.kind));
  json.number("open", p.openTenths);  // décimas de segundo
  json.number("close", p.closeTenths);
  json.boolean("same", p.sameTime);
  json.number("hz", p.pwmFrequencyHz);
  json.number("duty", p.pwmDutyPercent);
  json.number("ramp", p.pwmRampMs);
  json.string("mode", reverseName(cfg.pairReverse));
  json.end();
  json.beginArray("inputs");
  for (size_t i = 0; i < kInputCount; ++i) {
    const InputSettings &in = cfg.inputs[i];
    json.beginObject();
    json.string("name", in.name);
    json.number("pin", inputs_.pin(i));
    json.boolean("enabled", in.enabled);
    json.boolean("activeLow", in.activeLow);
    json.boolean("holidaysOnly", in.holidaysOnly);
    json.beginArray("bindings");  // índice = actuador
    for (const InputBinding &b : in.bindings) {
      json.beginObject();
      json.string("action", commandName(b.action));
      json.string("mode", modeName(b.mode));
      json.end();
    }
    json.end();
    json.end();
  }
  json.end();
  json.end();
  return json.send();
}

esp_err_t IoApi::getIo(http::Request &request) { return sendIo(request.raw, settings_.get()); }

esp_err_t IoApi::postIo(http::Request &request) {
  httpd_req_t *req = request.raw;
  const char *body = request.body;
  Settings next = settings_.get();  // solo se cambia la parte de E/S
  char key[12];

  for (size_t i = 0; i < kActuatorCount; ++i) {
    const ActuatorId id = static_cast<ActuatorId>(i);
    ActuatorSettings &a = next.actuators[i];
    snprintf(key, sizeof(key), "a%uname", static_cast<unsigned>(i));
    if (!readName(body, key, a.name)) return http::sendJsonError(req, "400 Bad Request", "nombre de actuador no válido");
    if (ActuatorBank::isCommandable(id)) {  // el relé 2 no tiene habilitado ni horario propios
      snprintf(key, sizeof(key), "a%uenabled", static_cast<unsigned>(i));
      if (!readFlag(body, key, a.enabled)) return http::sendJsonError(req, "400 Bad Request", "enabled");
      snprintf(key, sizeof(key), "a%uscheduled", static_cast<unsigned>(i));
      if (!readFlag(body, key, a.scheduled)) return http::sendJsonError(req, "400 Bad Request", "scheduled");
    }
    if (id == ActuatorId::Servo) {
      a.activeLow = false;  // no aplica al servo
    } else {
      snprintf(key, sizeof(key), "a%uactiveLow", static_cast<unsigned>(i));
      if (!readFlag(body, key, a.activeLow)) return http::sendJsonError(req, "400 Bad Request", "activeLow");
    }
  }
  if (!readFlag(body, "sensorEnabled", next.closeSensorEnabled)) {
    return http::sendJsonError(req, "400 Bad Request", "sensorEnabled");
  }
  if (!readFlag(body, "sensorOpenLow", next.closeSensorOpenLow)) {
    return http::sendJsonError(req, "400 Bad Request", "sensorOpenLow");
  }

  PairOutputSettings &p = next.pairOutput;
  char kind[8];
  if (!http::formField(body, "pkind", kind, sizeof(kind))) return http::sendJsonError(req, "400 Bad Request", "pkind");
  if (strcmp(kind, "relay") == 0) {
    p.kind = OutputKind::Relay;
  } else if (strcmp(kind, "pwm") == 0) {
    p.kind = OutputKind::Pwm;
  } else {
    return http::sendJsonError(req, "400 Bad Request", "tipo de salida no válido");
  }
  if (!readNumber(body, "popen", PairOutputSettings::kMaxTenths, p.openTenths) ||
      !readNumber(body, "pclose", PairOutputSettings::kMaxTenths, p.closeTenths)) {
    return http::sendJsonError(req, "400 Bad Request", "tiempo de pulso fuera de 0,1-600 s");
  }
  if (!readFlag(body, "psame", p.sameTime)) return http::sendJsonError(req, "400 Bad Request", "psame");
  if (!readNumber(body, "phz", PairOutputSettings::kMaxPwmHz, p.pwmFrequencyHz)) {
    return http::sendJsonError(req, "400 Bad Request", "frecuencia PWM fuera de 100-40000 Hz");
  }
  if (!readNumber(body, "pduty", 100, p.pwmDutyPercent)) {
    return http::sendJsonError(req, "400 Bad Request", "ciclo útil fuera de 1-100 %");
  }
  if (!readNumber(body, "pramp", PairOutputSettings::kMaxRampMs, p.pwmRampMs)) {
    return http::sendJsonError(req, "400 Bad Request", "rampa fuera de 0-10000 ms");
  }
  char mode[8];
  if (!http::formField(body, "pmode", mode, sizeof(mode)) || !parseReverse(mode, next.pairReverse)) {
    return http::sendJsonError(req, "400 Bad Request", "modo de orden contraria no válido");
  }

  for (size_t i = 0; i < kInputCount; ++i) {
    InputSettings &in = next.inputs[i];
    snprintf(key, sizeof(key), "i%uname", static_cast<unsigned>(i));
    if (!readName(body, key, in.name)) return http::sendJsonError(req, "400 Bad Request", "nombre de entrada no válido");
    snprintf(key, sizeof(key), "i%uenabled", static_cast<unsigned>(i));
    if (!readFlag(body, key, in.enabled)) return http::sendJsonError(req, "400 Bad Request", "enabled");
    snprintf(key, sizeof(key), "i%uactiveLow", static_cast<unsigned>(i));
    if (!readFlag(body, key, in.activeLow)) return http::sendJsonError(req, "400 Bad Request", "activeLow");
    snprintf(key, sizeof(key), "i%uholidays", static_cast<unsigned>(i));
    if (!readFlag(body, key, in.holidaysOnly)) return http::sendJsonError(req, "400 Bad Request", "holidays");
    for (size_t a = 0; a < kCommandableCount; ++a) {  // servo y par de relés
      char value[24];
      snprintf(key, sizeof(key), "i%ub%u", static_cast<unsigned>(i), static_cast<unsigned>(a));
      if (!http::formField(body, key, value, sizeof(value)) || !parseBinding(value, in.bindings[a])) {
        return http::sendJsonError(req, "400 Bad Request", "asociación de entrada no válida");
      }
    }
  }

  const TimeKeeper::LocalTime today = clock_.now();
  const char *error = normalizeSettings(next, today.valid ? today.ymd : 0);
  if (error != nullptr) return http::sendJsonError(req, "400 Bad Request", error);
  if (!settings_.save(next)) return http::sendJsonError(req, "500 Internal Server Error", "nvs");

  sensor_.applySettings();     // polaridad del sensor (antes que el banco: cierres pendientes)
  actuators_.applySettings();  // p. ej. par deshabilitado o cambio relé/PWM: corta el pulso
  LOGI("cfg", "Entradas y salidas guardadas desde la web");
  return sendIo(req, next);
}
