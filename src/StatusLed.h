#pragma once

#include <Arduino.h>

#include "LedRules.h"

// LED RGB direccionable de la placa (WS2812). Qué color y ritmo mostrar lo
// decide LedRules (código puro); esta clase solo lo dibuja.
// Usa rgbLedWrite() del core (periférico RMT, sin librerías externas).
//
// Solo se escribe en el LED cuando cambia lo que debe mostrar, y el parpadeo
// se temporiza con millis(): nunca bloquea el loop. Solo desde loop().
class StatusLed {
 public:
  using Pattern = led_rules::Pattern;

  explicit StatusLed(uint8_t pin) : pin_(pin) {}

  void begin();
  // 0-100 % (escala todos los colores; 0 = apagado). Se aplica al momento.
  void setBrightness(uint8_t percent) { brightness_ = percent > 100 ? 100 : percent; }
  void show(const led_rules::Rgb &color, Pattern pattern, uint32_t nowMs);

 private:
  static constexpr uint32_t kSlowHalfPeriodMs = 1000;  // 1 s encendido / 1 s apagado
  static constexpr uint32_t kFastHalfPeriodMs = 150;   // parpadeo rápido

  static bool same(const led_rules::Rgb &a, const led_rules::Rgb &b) {
    return a.r == b.r && a.g == b.g && a.b == b.b;
  }
  void write(const led_rules::Rgb &color);

  const uint8_t pin_;
  uint8_t brightness_ = 5;
  led_rules::Rgb color_{0, 0, 0};
  Pattern pattern_ = Pattern::Solid;
  bool lit_ = false;  // estado actual del LED en el parpadeo
  bool written_ = false;  // ya se escribió algo alguna vez
  led_rules::Rgb lastWritten_{0, 0, 0};
  uint32_t phaseStartMs_ = 0;
};
