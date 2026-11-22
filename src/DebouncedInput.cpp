#include "DebouncedInput.h"

void DebouncedInput::begin(uint32_t nowMs) {
  pinMode(pin_, INPUT_PULLUP);
  raw_ = digitalRead(pin_) == HIGH;
  stable_ = raw_;
  rawSinceMs_ = nowMs;
}

DebouncedInput::Edge DebouncedInput::update(uint32_t nowMs) {
  const bool level = digitalRead(pin_) == HIGH;
  if (level != raw_) {
    raw_ = level;  // cambio: empieza a contar el tiempo estable
    rawSinceMs_ = nowMs;
    return Edge::None;
  }
  if (level == stable_.load() || nowMs - rawSinceMs_ < debounceMs_) return Edge::None;

  stable_ = level;
  return level ? Edge::Rose : Edge::Fell;
}
