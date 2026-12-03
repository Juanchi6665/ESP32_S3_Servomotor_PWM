#include "InputManager.h"

#include "InputRules.h"
#include "Log.h"

namespace {
// Origen de las órdenes (texto fijo: DoorController guarda el puntero).
const char *const kSources[kInputCount] = {"entrada 1", "entrada 2", "entrada 3"};
static_assert(kInputCount == 3, "actualiza kSources y los pines de InputManager");

const char *levelText(bool high) { return high ? "ALTO" : "BAJO"; }
}  // namespace

InputManager::InputManager(const uint8_t (&pins)[kInputCount], SettingsStore &settings,
                           TimeKeeper &clock, ActuatorBank &actuators)
    : inputs_{{pins[0], kDebounceMs}, {pins[1], kDebounceMs}, {pins[2], kDebounceMs}},
      settings_(settings),
      clock_(clock),
      actuators_(actuators) {}

void InputManager::begin() {
  const Settings s = settings_.get();
  const uint32_t now = millis();
  for (size_t i = 0; i < kInputCount; ++i) {
    inputs_[i].begin(now);  // el nivel inicial no es un cambio: no actúa al arrancar
    LOGI("entrada", "%s (GPIO%u) inicial: %s", s.inputs[i].name, inputs_[i].pin(),
         levelText(inputs_[i].high()));
  }
}

void InputManager::update(uint32_t nowMs) {
  for (size_t i = 0; i < kInputCount; ++i) {
    const DebouncedInput::Edge edge = inputs_[i].update(nowMs);
    if (edge != DebouncedInput::Edge::None) handleEdge(i, edge == DebouncedInput::Edge::Rose);
  }
}

void InputManager::handleEdge(size_t index, bool rose) {
  const Settings s = settings_.get();
  const InputSettings &input = s.inputs[index];
  // "Activada" según su nivel activo (ALTO por defecto; BAJO con activeLow).
  const bool activated = input_rules::isActiveLevel(rose, input.activeLow);
  LOGI("entrada", "%s (GPIO%u) -> %s (%s)", input.name, inputs_[index].pin(), levelText(rose),
       activated ? "activa" : "inactiva");

  const TimeKeeper::LocalTime now = clock_.now();
  const bool holiday = now.valid && s.isHoliday(now.ymd);
  if (!input_rules::isActive(input, now.valid, holiday)) {
    LOGI("entrada", "%s: cambio ignorado (%s)", input.name,
         !input.enabled ? "deshabilitada"
         : now.valid    ? "solo actua en fechas anuladas"
                        : "hora sin sincronizar");
    return;
  }
  // Asociaciones al servo y al par de relés. ActuatorBank aplica "habilitado" y
  // el enclavamiento de cierre (un cierre sin sensor queda pendiente).
  for (size_t a = 0; a < kCommandableCount; ++a) {
    const ActuatorCommand command = input_rules::commandOnEdge(input.bindings[a], activated);
    if (command != ActuatorCommand::None) {
      actuators_.command(static_cast<ActuatorId>(a), command, kSources[index]);
    }
  }
}
