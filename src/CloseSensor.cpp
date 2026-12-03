#include "CloseSensor.h"

#include "Log.h"

void CloseSensor::begin() {
  openLow_.store(settings_.get().closeSensorOpenLow);
  input_.begin(millis());
  LOGI("sensor", "Sensor de cierre (GPIO%u, puerta %s con el pin en BAJO): puerta %s%s", pin(),
       openLow() ? "ABIERTA" : "CERRADA", active() ? "CERRADA" : "abierta",
       settings_.get().closeSensorEnabled ? "" : " (deshabilitado: no bloquea cierres)");
}

void CloseSensor::applySettings() {
  const bool openLow = settings_.get().closeSensorOpenLow;
  if (openLow_.exchange(openLow) != openLow) {
    LOGI("sensor", "Sensor de cierre: puerta %s con el pin en BAJO -> ahora puerta %s",
         openLow ? "ABIERTA" : "CERRADA", active() ? "CERRADA" : "abierta");
  }
}

void CloseSensor::update(uint32_t nowMs) {
  if (input_.update(nowMs) == DebouncedInput::Edge::None) return;
  LOGI("sensor", "Sensor de cierre (GPIO%u, pin %s) -> puerta %s", pin(), pinHigh() ? "ALTO" : "BAJO",
       active() ? "CERRADA" : "abierta");
}
