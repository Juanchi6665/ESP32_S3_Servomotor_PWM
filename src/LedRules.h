#pragma once

#include <cstdint>

// Qué muestra el LED RGB de la placa (código puro, sin Arduino: se prueba en el PC).
//
// Prioridad (gana la primera que se cumple):
//   1. Prueba al arrancar: rojo, verde y azul, kBootStepMs cada uno.
//   2. Botón de valores de fábrica (GPIO13) pulsado o un borrado pedido:
//      amarillo parpadeando < 5 s; amarillo fijo = al soltar borra solo el Wi-Fi;
//      rojo fijo = borra TODO.
//   3. Modo noche (apagar de noche): apagado.
//   4. Cierre pendiente (esperando al sensor de cierre): ámbar fijo.
//   5. Tabla alarma x apertura x puerta (abajo). Durante un pulso de los relés (o
//      con el servo moviéndose) el color de la tabla parpadea rápido.
//
// Tabla con el sensor de cierre habilitado (puerta cerrada = sensor activado):
//   alarma  apertura  puerta   -> LED
//   no      abierto   abierta     verde fijo            abierto, normal
//   no      abierto   cerrada     verde parpadeando     abierto, la puerta aún no se abrió
//   no      cerrado   cerrada     blanco tenue          cerrado, en reposo
//   no      cerrado   abierta     ámbar parpadeando     puerta abierta sin orden
//   sí      cerrado   cerrada     azul fijo             todo seguro con alarma
//   sí      abierto   cerrada     magenta fijo          alarma puesta y orden de abrir
//   sí      abierto   abierta     rojo fijo             abierto con alarma
//   sí      cerrado   abierta     rojo parpadeo rápido  posible intrusión
// Sensor deshabilitado (no se sabe la puerta):
//   no/abierto verde fijo; no/cerrado blanco tenue; sí/cerrado azul; sí/abierto magenta.
namespace led_rules {

enum class Color : uint8_t { Off, Red, Amber, Yellow, Green, Blue, Magenta, DimWhite };
enum class Pattern : uint8_t { Solid, SlowBlink, FastBlink };
// Botón de valores de fábrica, visto desde el LED.
enum class ButtonStage : uint8_t { Idle, Holding, WifiReady, AllReady };

constexpr uint32_t kBootStepMs = 300;  // prueba al arrancar: 3 pasos

struct Inputs {
  uint32_t sinceBootMs = UINT32_MAX;  // ms desde el arranque (prueba del LED)
  ButtonStage button = ButtonStage::Idle;
  bool night = false;          // modo noche activo ahora mismo
  bool alarm = false;          // alarma puesta (Entrada 1 habilitada y activa)
  bool open = false;           // apertura (par de relés o servo): última orden = abrir
  bool sensorEnabled = false;  // sensor de cierre habilitado
  bool doorClosed = false;     // sensor de cierre activado (solo si está habilitado)
  bool closePending = false;   // cierre esperando al sensor
  bool moving = false;         // pulso de los relés en curso o servo moviéndose
};

struct Output {
  Color color;
  Pattern pattern;
  const char *meaning;  // para el monitor serie (sin tildes)
};

Output decide(const Inputs &in);

struct Rgb {
  uint8_t r, g, b;
};
Rgb rgb(Color color);  // a brillo máximo (StatusLed lo escala)
const char *colorName(Color color);
const char *patternName(Pattern pattern);

// ¿`minute` (0-1439, hora local) cae en la franja [start, end)? Cruza la
// medianoche si end < start (p. ej. 23:00-07:00). start == end = nunca.
bool inNightWindow(uint16_t minute, uint16_t start, uint16_t end);

}  // namespace led_rules
