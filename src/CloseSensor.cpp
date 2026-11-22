#include "CloseSensor.h"

#include "Log.h"

void CloseSensor::begin() {
  input_.begin(millis());
  LOGI("sensor", "Sensor de cierre (GPIO%u): %s%s", pin(), active() ? "ACTIVADO" : "no activado",
       settings_.get().closeSensorEnabled ? "" : " (deshabilitado: no bloquea cierres)");
}

void CloseSensor::update(uint32_t nowMs) {
  if (input_.update(nowMs) == DebouncedInput::Edge::None) return;
  LOGI("sensor", "Sensor de cierre (GPIO%u) -> %s", pin(), active() ? "ACTIVADO" : "no activado");
}
