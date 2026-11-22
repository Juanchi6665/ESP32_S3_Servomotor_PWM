#pragma once

#include <Arduino.h>
#include <atomic>

// Entrada digital con la resistencia pull-up interna y antirrebote por software,
// sin bloquear. Un nivel nuevo solo se acepta si se mantiene `debounceMs`
// seguidos: así se filtran los rebotes de contactos y el ruido de cables largos.
// update() devuelve el flanco (Rose = pasa a ALTO, Fell = pasa a BAJO) en la
// vuelta en que se acepta el nivel nuevo.
//
// Hilos: begin()/update() solo desde loop(); high() desde cualquier tarea.
class DebouncedInput {
 public:
  enum class Edge : uint8_t { None, Rose, Fell };

  DebouncedInput(uint8_t pin, uint32_t debounceMs) : pin_(pin), debounceMs_(debounceMs) {}

  void begin(uint32_t nowMs);  // configura el pin y toma el nivel inicial (sin flanco)
  Edge update(uint32_t nowMs);
  bool high() const { return stable_.load(); }  // nivel aceptado (ya sin rebotes)
  uint8_t pin() const { return pin_; }

 private:
  const uint8_t pin_;
  const uint32_t debounceMs_;
  bool raw_ = true;          // última lectura directa del pin
  uint32_t rawSinceMs_ = 0;  // desde cuándo se lee ese nivel
  std::atomic<bool> stable_{true};
};
