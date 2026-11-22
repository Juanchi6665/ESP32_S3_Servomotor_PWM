#pragma once

#include <Arduino.h>

#include "DebouncedInput.h"
#include "SettingsStore.h"

// Sensor de cierre (GPIO5): con él habilitado, el servo y el par de relés solo
// cierran si está ACTIVADO; si no, el cierre queda pendiente (ver CloseInterlock
// y ActuatorBank).
//
// Activado = nivel BAJO (contacto a GND). Con pull-up interno, un cable cortado
// o suelto se lee ALTO = NO activado: no se puede cerrar (falla hacia lo seguro).
// Se habilita/deshabilita desde la web (Settings::closeSensorEnabled).
//
// Hilos: begin()/update() solo desde loop(); active()/pin() desde cualquier tarea.
class CloseSensor {
 public:
  CloseSensor(uint8_t pin, SettingsStore &settings) : input_(pin, kDebounceMs), settings_(settings) {}

  void begin();
  void update(uint32_t nowMs);

  bool active() const { return !input_.high(); }  // BAJO = activado
  uint8_t pin() const { return input_.pin(); }

 private:
  static constexpr uint32_t kDebounceMs = 100;

  DebouncedInput input_;
  SettingsStore &settings_;
};
