#pragma once

#include <ctime>

#include "DoorState.h"

// Última orden que ejecutó un actuador (la web la muestra: "Cerrado por el horario · hoy 19:30").
struct ActuatorAction {
  DoorState state;
  const char *source;  // "web", "horario", "entrada 1", "arranque"... (texto fijo)
  time_t when;         // UTC; 0 si la hora no estaba fijada
};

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
