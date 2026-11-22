#include "ActuatorBank.h"

#include "Log.h"

const char *commandResultName(CommandResult result) {
  switch (result) {
    case CommandResult::AlreadyOpen: return "already_open";
    case CommandResult::AlreadyClosed: return "already_closed";
    case CommandResult::Pending: return "pending";
    case CommandResult::Disabled: return "disabled";
    case CommandResult::NotCommandable: return "not_commandable";
    case CommandResult::Done:
    default: return "done";
  }
}

ActuatorBank::ActuatorBank(SettingsStore &settings, CloseSensor &sensor, Actuator &servo, Actuator &relays)
    : settings_(settings), sensor_(sensor), actuators_{&servo, &relays} {}

const char *ActuatorBank::idName(ActuatorId id) {
  switch (id) {
    case ActuatorId::Relay1: return "relay1";
    case ActuatorId::Relay2: return "relay2";
    case ActuatorId::Servo:
    default: return "servo";
  }
}

Actuator &ActuatorBank::at(ActuatorId id) {
  return *actuators_[isCommandable(id) ? static_cast<size_t>(id) : static_cast<size_t>(ActuatorId::Relay1)];
}

bool ActuatorBank::isEnabled(ActuatorId id) const {
  // El relé 2 comparte el habilitado del par (el del relé 1).
  const ActuatorId owner = isCommandable(id) ? id : ActuatorId::Relay1;
  return settings_.get().actuator(owner).enabled;
}

DoorState ActuatorBank::stateOf(ActuatorId id) const {
  if (isCommandable(id)) return actuators_[static_cast<size_t>(id)]->state();
  // Relé 2: activado ("abierto") cuando el par está cerrado; deshabilitado, suelto.
  if (!isEnabled(id)) return DoorState::Closed;
  return actuators_[static_cast<size_t>(ActuatorId::Relay1)]->state() == DoorState::Open ? DoorState::Closed
                                                                                          : DoorState::Open;
}

bool ActuatorBank::closePending(ActuatorId id) const {
  std::lock_guard<std::mutex> lock(mutex_);
  return interlock_.isPending(static_cast<size_t>(id));
}

CommandResult ActuatorBank::command(ActuatorId id, ActuatorCommand command, const char *source) {
  if (command == ActuatorCommand::None) return CommandResult::Done;
  if (!isCommandable(id)) return CommandResult::NotCommandable;
  const size_t index = static_cast<size_t>(id);
  const Settings s = settings_.get();
  const ActuatorSettings &cfg = s.actuators[index];
  if (!cfg.enabled) {
    LOGI("actuador", "%s deshabilitado: orden de %s ignorada", cfg.name, source);
    return CommandResult::Disabled;
  }

  std::lock_guard<std::mutex> lock(mutex_);
  const DoorState current = at(id).state();  // Manual (servo) no cuenta como abierto ni cerrado
  if (command == ActuatorCommand::Open) {
    if (interlock_.isPending(index)) {
      interlock_.cancel(index);
      LOGI("cierre", "%s: cierre pendiente cancelado (orden de abrir de %s)", cfg.name, source);
    }
    if (current == DoorState::Open) {
      LOGI("actuador", "%s ya esta abierto: orden de %s sin efecto", cfg.name, source);
      return CommandResult::AlreadyOpen;
    }
    at(id).open(source);
    return CommandResult::Done;
  }
  // Cerrar algo ya cerrado no hace nada (ni espera al sensor).
  if (current == DoorState::Closed) {
    interlock_.cancel(index);
    LOGI("actuador", "%s ya esta cerrado: orden de %s sin efecto", cfg.name, source);
    return CommandResult::AlreadyClosed;
  }
  // Cerrar: solo con el sensor de cierre activado (si está habilitado).
  if (!CloseInterlock::closeAllowed(s.closeSensorEnabled, sensor_.active())) {
    if (!interlock_.isPending(index)) {
      LOGW("cierre", "%s: cierre PENDIENTE (sensor de cierre no activado), pedido por %s", cfg.name, source);
    }
    interlock_.defer(index, source);
    return CommandResult::Pending;
  }
  interlock_.cancel(index);
  at(id).close(source);
  return CommandResult::Done;
}

void ActuatorBank::commandScheduled(ActuatorCommand command, const char *source) {
  const Settings s = settings_.get();
  for (size_t i = 0; i < kCommandableCount; ++i) {
    if (s.actuators[i].enabled && s.actuators[i].scheduled) {
      this->command(static_cast<ActuatorId>(i), command, source);
    }
  }
}

void ActuatorBank::commandAll(ActuatorCommand command, const char *source,
                              CommandResult (&results)[kCommandableCount]) {
  const Settings s = settings_.get();
  for (size_t i = 0; i < kCommandableCount; ++i) {
    results[i] = s.actuators[i].enabled ? this->command(static_cast<ActuatorId>(i), command, source)
                                        : CommandResult::Disabled;
  }
}

void ActuatorBank::applySettings() {
  const Settings s = settings_.get();
  std::lock_guard<std::mutex> lock(mutex_);
  for (size_t i = 0; i < kCommandableCount; ++i) {
    actuators_[i]->applySettings();
    // Un actuador deshabilitado no conserva cierres pendientes.
    if (!s.actuators[i].enabled) interlock_.cancel(i);
  }
}

void ActuatorBank::update() {
  const char *sources[kCommandableCount];
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!interlock_.anyPending()) return;  // lo normal: nada pendiente
  }
  const Settings s = settings_.get();
  const bool allowed = CloseInterlock::closeAllowed(s.closeSensorEnabled, sensor_.active());
  std::lock_guard<std::mutex> lock(mutex_);
  if (!interlock_.release(allowed, sources)) return;
  for (size_t i = 0; i < kCommandableCount; ++i) {
    if (sources[i] == nullptr || !s.actuators[i].enabled) continue;
    LOGI("cierre", "%s: sensor de cierre activado, se ejecuta el cierre pendiente de %s", s.actuators[i].name,
         sources[i]);
    actuators_[i]->close(sources[i]);
  }
}
