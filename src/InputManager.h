#pragma once

#include <Arduino.h>

#include "ActuatorBank.h"
#include "DebouncedInput.h"
#include "SettingsStore.h"
#include "TimeKeeper.h"

// Las 3 entradas digitales configurables: las lee con antirrebote y, cuando una cambia de
// nivel, ordena a los actuadores asociados lo que diga su configuración (reglas
// en InputRules.h, código puro probado en el PC).
//
// Pull-up interno: un cable cortado o suelto deja la entrada en ALTO. Asocia
// a ALTO la acción segura (p. ej. "Cerrar", como la antigua alarma).
// Las señales deben ser de 3,3 V como máximo (optoacoplador o relé a GND).
//
// Hilos: begin()/update() solo desde loop(); high()/pin() desde cualquier tarea.
class InputManager {
 public:
  InputManager(const uint8_t (&pins)[kInputCount], SettingsStore &settings, TimeKeeper &clock,
               ActuatorBank &actuators);

  void begin();
  void update(uint32_t nowMs);

  bool high(size_t index) const { return inputs_[index].high(); }
  uint8_t pin(size_t index) const { return inputs_[index].pin(); }

 private:
  // Un nivel debe mantenerse este tiempo para aceptarse (rebotes y ruido en cables largos).
  static constexpr uint32_t kDebounceMs = 100;

  void handleEdge(size_t index, bool rose);

  DebouncedInput inputs_[kInputCount];
  SettingsStore &settings_;
  TimeKeeper &clock_;
  ActuatorBank &actuators_;
};
