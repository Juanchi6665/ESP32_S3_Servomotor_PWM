#pragma once

#include "DoorState.h"

// Interfaz común de los actuadores (servo y relés). Quien manda (horario,
// entradas digitales, web) trabaja con esta interfaz a través de ActuatorBank
// y no necesita saber qué hay detrás. Implementaciones: DoorController (servo)
// y RelayPair (par de relés).
//
// Para añadir otro tipo de actuador basta con una clase nueva que herede de
// esta (polimorfismo: llamadas "virtuales" que resuelve la clase real).
//
// Hilos: todas las implementaciones deben ser thread-safe (las usan loop() y la web).
class Actuator {
 public:
  virtual ~Actuator() = default;

  // `source`: texto FIJO ("web", "horario", "entrada 1"...): se guarda el puntero.
  virtual void open(const char *source) = 0;
  virtual void close(const char *source) = 0;
  virtual DoorState state() const = 0;  // Open, Closed (o Manual en el servo)
  virtual bool ready() const = 0;       // hardware listo
  virtual void applySettings() = 0;     // tras guardar la configuración
};
