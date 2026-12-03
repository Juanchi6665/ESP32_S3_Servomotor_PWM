#pragma once

#include <Arduino.h>

#include <atomic>

#include "DebouncedInput.h"
#include "SettingsStore.h"

// Sensor de cierre (GPIO5): con él habilitado, el servo y el par de relés solo
// cierran si está ACTIVADO (= puerta cerrada); si no, el cierre queda pendiente
// (ver CloseInterlock y ActuatorBank).
//
// Polaridad elegible en la web (Settings::closeSensorOpenLow):
//   por defecto  puerta CERRADA con el pin en BAJO (contacto a GND). Con el pull-up
//                interno, un cable cortado o suelto se lee ALTO = puerta abierta:
//                no se puede cerrar (falla hacia lo seguro).
//   invertida    puerta ABIERTA con el pin en BAJO. Ojo: un cable cortado se lee
//                ALTO = puerta CERRADA (el cierre no se bloquea).
// Se habilita/deshabilita desde la web (Settings::closeSensorEnabled).
//
// Hilos: begin()/update() solo desde loop(); applySettings() desde la tarea de
// la web (tras guardar E/S); active()/pin() desde cualquier tarea.
class CloseSensor {
 public:
  CloseSensor(uint8_t pin, SettingsStore &settings) : input_(pin, kDebounceMs), settings_(settings) {}

  void begin();
  void update(uint32_t nowMs);
  void applySettings();  // relee la polaridad guardada

  // Activado = puerta cerrada, según la polaridad elegida.
  bool active() const { return input_.high() == openLow_.load(); }
  bool pinHigh() const { return input_.high(); }
  bool openLow() const { return openLow_.load(); }
  uint8_t pin() const { return input_.pin(); }

 private:
  static constexpr uint32_t kDebounceMs = 100;

  DebouncedInput input_;
  SettingsStore &settings_;
  std::atomic<bool> openLow_{false};
};
