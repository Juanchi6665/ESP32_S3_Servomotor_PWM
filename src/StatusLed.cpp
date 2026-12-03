#include "StatusLed.h"

void StatusLed::begin() {
  write({0, 0, 0});  // inicializa el RMT y deja el LED apagado
}

void StatusLed::show(const led_rules::Rgb &color, Pattern pattern, uint32_t nowMs) {
  if (!same(color, color_) || pattern != pattern_) {
    // Cambio de estado: se muestra al momento (empieza encendido).
    color_ = color;
    pattern_ = pattern;
    lit_ = true;
    phaseStartMs_ = nowMs;
  } else if (pattern_ != Pattern::Solid) {
    const uint32_t half = pattern_ == Pattern::FastBlink ? kFastHalfPeriodMs : kSlowHalfPeriodMs;
    if (nowMs - phaseStartMs_ >= half) {
      lit_ = !lit_;
      phaseStartMs_ = nowMs;
    }
  }
  write(lit_ || pattern_ == Pattern::Solid ? color_ : led_rules::Rgb{0, 0, 0});
}

void StatusLed::write(const led_rules::Rgb &color) {
  const led_rules::Rgb scaled{static_cast<uint8_t>(color.r * brightness_ / 100),
                              static_cast<uint8_t>(color.g * brightness_ / 100),
                              static_cast<uint8_t>(color.b * brightness_ / 100)};
  if (written_ && same(scaled, lastWritten_)) return;  // nada que cambiar
  rgbLedWrite(pin_, scaled.r, scaled.g, scaled.b);
  lastWritten_ = scaled;
  written_ = true;
}
