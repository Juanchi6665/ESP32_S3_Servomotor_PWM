#pragma once

#include <Arduino.h>

// LED RGB direccionable de la placa (WS2812) que indica el estado del Wi-Fi.
// Usa rgbLedWrite() del core (periférico RMT, sin librerías externas).
//
// Solo se escribe en el LED cuando cambia lo que debe mostrar, y el parpadeo
// se temporiza con millis(): nunca bloquea el loop.
class StatusLed {
 public:
  struct Color {
    uint8_t r, g, b;
    bool operator==(const Color &o) const { return r == o.r && g == o.g && b == o.b; }
  };

  enum class Pattern : uint8_t { Solid, SlowBlink };

  // `brightnessPercent` escala todos los colores (100 = brillo máximo del LED).
  StatusLed(uint8_t pin, uint8_t brightnessPercent) : pin_(pin), brightness_(brightnessPercent) {}

  void begin();
  void show(const Color &color, Pattern pattern, uint32_t nowMs);  // solo desde loop()

 private:
  static constexpr uint32_t kBlinkHalfPeriodMs = 1000;  // parpadeo lento: 1 s encendido / 1 s apagado

  void write(const Color &color);

  const uint8_t pin_;
  const uint8_t brightness_;
  Color color_{0, 0, 0};
  Pattern pattern_ = Pattern::Solid;
  bool lit_ = false;            // estado actual del LED en el parpadeo
  bool written_ = false;        // ya se escribió algo alguna vez
  Color lastWritten_{0, 0, 0};
  uint32_t phaseStartMs_ = 0;
};
