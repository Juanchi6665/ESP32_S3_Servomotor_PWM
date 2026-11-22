#include "AlarmInput.h"

void AlarmInput::begin() {
  pinMode(pin_, INPUT_PULLUP);
  raw_ = digitalRead(pin_) == HIGH;
  stable_ = raw_;
  rawSinceMs_ = millis();
  Serial.printf("[alarma] GPIO%u inicial: %s\n", pin_, raw_ ? "ALTO (puesta)" : "BAJO (quitada)");
}

AlarmInput::Edge AlarmInput::update(uint32_t nowMs) {
  const bool level = digitalRead(pin_) == HIGH;
  if (level != raw_) {
    raw_ = level;  // cambio: empieza a contar el tiempo estable
    rawSinceMs_ = nowMs;
    return Edge::None;
  }
  if (level == stable_.load() || nowMs - rawSinceMs_ < kDebounceMs) return Edge::None;

  stable_ = level;
  Serial.printf("[alarma] GPIO%u -> %s\n", pin_, level ? "ALTO (puesta)" : "BAJO (quitada)");
  return level ? Edge::Rose : Edge::Fell;
}
