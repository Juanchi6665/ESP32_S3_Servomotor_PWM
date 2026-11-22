#pragma once

#include <Arduino.h>

#include "DebouncedInput.h"

// Entrada digital de la alarma, con antirrebote por software (sin bloquear).
//   ALTO (alarma puesta)  -> cerrar
//   BAJO (alarma quitada) -> abrir
//
// Usa la resistencia pull-up interna: si el cable se corta o se desconecta,
// el pin queda en ALTO, es decir "cerrado" (falla hacia el lado seguro).
// La señal debe ser de 3,3 V como máximo: usa un optoacoplador o un relé que
// lleve el pin a GND cuando la alarma se quita (ver README).
class AlarmInput {
 public:
  using Edge = DebouncedInput::Edge;

  explicit AlarmInput(uint8_t pin) : input_(pin, kDebounceMs) {}

  void begin();
  Edge update(uint32_t nowMs);  // solo desde loop()
  bool high() const { return input_.high(); }
  uint8_t pin() const { return input_.pin(); }

 private:
  // Un nivel debe mantenerse este tiempo para aceptarse (filtra rebotes de
  // contactos y ruido en cables largos).
  static constexpr uint32_t kDebounceMs = 100;

  DebouncedInput input_;
};
