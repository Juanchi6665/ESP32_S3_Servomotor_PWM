#include "RelayPair.h"

#include <driver/gpio.h>

#include "Log.h"

namespace {
constexpr char kKeyState[] = "pair";  // 1 = abierto (relé 1 activado)

void writeLevel(uint8_t pin, bool energized, bool activeLow) {
  // gpio_set_level escribe el registro de salida aunque el pin aún no sea
  // salida (digitalWrite antes de pinMode no escribe en el core 3.x).
  gpio_set_level(static_cast<gpio_num_t>(pin), energized != activeLow ? 1 : 0);
}
}  // namespace

RelayPair::RelayPair(uint8_t relay1Pin, uint8_t relay2Pin, SettingsStore &settings)
    : pin1_(relay1Pin), pin2_(relay2Pin), settings_(settings) {}

void RelayPair::begin() {
  std::lock_guard<std::mutex> lock(mutex_);
  const Settings s = settings_.get();
  activeLow1_ = s.actuator(ActuatorId::Relay1).activeLow;
  activeLow2_ = s.actuator(ActuatorId::Relay2).activeLow;

  // Primero los dos sueltos y después habilitar las salidas: así no hay un
  // pulso que active un relé un instante.
  writeLevel(pin1_, false, activeLow1_);
  writeLevel(pin2_, false, activeLow2_);
  pinMode(pin1_, OUTPUT);
  pinMode(pin2_, OUTPUT);

  prefs_.begin(kNvsNamespace, false);
  // isKey() primero: leer una clave inexistente imprime un error del framework.
  open_ = prefs_.isKey(kKeyState) && prefs_.getUChar(kKeyState) == 1;
  enabled_ = s.actuator(ActuatorId::Relay1).enabled;
  if (!enabled_) open_ = false;
  writeOutputs();
  LOGI("rele", "%s (GPIO%u) / %s (GPIO%u): %s%s", s.actuator(ActuatorId::Relay1).name, pin1_,
       s.actuator(ActuatorId::Relay2).name, pin2_, open_ ? "ABIERTO" : "CERRADO",
       enabled_ ? "" : " (deshabilitados: los dos sueltos)");
}

void RelayPair::open(const char *source) {
  std::lock_guard<std::mutex> lock(mutex_);
  set(true, source);
}

void RelayPair::close(const char *source) {
  std::lock_guard<std::mutex> lock(mutex_);
  set(false, source);
}

DoorState RelayPair::state() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return open_ ? DoorState::Open : DoorState::Closed;
}

bool RelayPair::relay1Energized() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return enabled_ && open_;
}

bool RelayPair::relay2Energized() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return enabled_ && !open_;
}

void RelayPair::applySettings() {
  const Settings s = settings_.get();
  std::lock_guard<std::mutex> lock(mutex_);
  activeLow1_ = s.actuator(ActuatorId::Relay1).activeLow;
  activeLow2_ = s.actuator(ActuatorId::Relay2).activeLow;
  enabled_ = s.actuator(ActuatorId::Relay1).enabled;
  if (!enabled_ && open_) {
    set(false, "deshabilitado");  // queda cerrado (y sin energía: ver writeOutputs)
  } else {
    writeOutputs();  // por si cambió el nivel activo o el habilitado
  }
}

void RelayPair::set(bool open, const char *source) {
  const bool changed = open != open_;
  open_ = open;
  writeOutputs();
  if (!changed) return;
  prefs_.putUChar(kKeyState, open ? 1 : 0);  // solo si cambia (la flash se desgasta)
  const Settings s = settings_.get();
  LOGI("rele", "%s por %s: %s %s, %s %s", open ? "ABRIR" : "CERRAR", source,
       s.actuator(ActuatorId::Relay1).name, open ? "activado" : "suelto",
       s.actuator(ActuatorId::Relay2).name, open ? "suelto" : "activado");
}

void RelayPair::writeOutputs() {
  // Primero se suelta el que debe soltarse y después se activa el otro: nunca
  // quedan los dos activados, ni un instante.
  const bool relay1On = enabled_ && open_;
  const bool relay2On = enabled_ && !open_;
  if (!relay1On) writeLevel(pin1_, false, activeLow1_);
  if (!relay2On) writeLevel(pin2_, false, activeLow2_);
  if (relay1On) writeLevel(pin1_, true, activeLow1_);
  if (relay2On) writeLevel(pin2_, true, activeLow2_);
}
