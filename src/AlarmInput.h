#pragma once

#include <Arduino.h>
#include <atomic>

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
  enum class Edge : uint8_t { None, Rose, Fell };

  explicit AlarmInput(uint8_t pin) : pin_(pin) {}

  void begin();
  Edge update(uint32_t nowMs);  // solo desde loop()
  bool high() const { return stable_.load(); }
  uint8_t pin() const { return pin_; }

 private:
  // Un nivel debe mantenerse este tiempo para aceptarse (filtra rebotes de
  // contactos y ruido en cables largos).
  static constexpr uint32_t kDebounceMs = 100;

  const uint8_t pin_;
  bool raw_ = true;
  uint32_t rawSinceMs_ = 0;
  std::atomic<bool> stable_{true};
};
