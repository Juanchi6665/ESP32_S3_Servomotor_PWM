#pragma once

#include <cstddef>
#include <cstdint>

// Reglas de pines de la placa HW-678 (clon ESP32-S3-DevKitC-1, módulo N16R8).
// Documento completo: docs/PINOUT.md (consultarlo SIEMPRE antes de cambiar un pin).
// main.cpp las usa en static_assert: un pin no recomendado o repetido no compila.
namespace board {

// GPIO de propósito general seguros (docs/PINOUT.md, "Pines seguros"). Quedan
// fuera: 0/3/45/46 (arranque), 19/20 (USB nativo), 35-37 (PSRAM octal),
// 43/44 (UART0) y 48 (LED integrado).
constexpr bool isGeneralPurpose(uint8_t gpio) {
  switch (gpio) {
    case 1: case 2: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11:
    case 12: case 13: case 14: case 15: case 16: case 17: case 18: case 21: case 38:
    case 39: case 40: case 41: case 42: case 47:
      return true;
    default:
      return false;
  }
}

// LED RGB WS2812 integrado: GPIO48 en la mayoría de lotes, GPIO38 en algunos.
constexpr bool isOnboardRgbLed(uint8_t gpio) { return gpio == 48 || gpio == 38; }

// ¿Ningún GPIO repetido?
template <size_t N>
constexpr bool allDistinct(const uint8_t (&pins)[N]) {
  for (size_t i = 0; i < N; ++i) {
    for (size_t j = i + 1; j < N; ++j) {
      if (pins[i] == pins[j]) return false;
    }
  }
  return true;
}

}  // namespace board
