#pragma once

#include <cstdint>

#include "Settings.h"

// Secuenciador de pulsos del par de salidas (código puro, probado en el PC).
//
//   abrir  = salida 1 encendida durante el tiempo de apertura y después apagada
//   cerrar = salida 2 encendida durante el tiempo de cierre y después apagada
//   reposo = las dos apagadas
//
// Nunca están encendidas las dos: solo hay UN pulso en marcha. Una orden
// contraria corta el pulso en curso y deja kDeadTimeMs con las dos apagadas
// antes de empezar el otro (protege motores, puentes y MOSFET). Lo mismo si la
// orden contraria llega justo después de terminar un pulso.
//
// Niveles en tantos por mil (0-1000) de la potencia: el que lo usa los traduce
// a relé (> 0 = activado) o a ciclo útil PWM. Con rampa, el nivel sube
// linealmente al empezar y baja al terminar, dentro del tiempo del pulso.
//
// Tiempos con millis() de 32 bits: se usan restas sin signo (soporta la vuelta
// a cero cada ~49 días). No es thread-safe: lo protege su dueño (RelayPair).
class PulseSequencer {
 public:
  static constexpr uint32_t kDeadTimeMs = 200;
  static constexpr uint16_t kFullLevel = 1000;

  struct Timing {
    uint32_t durationMs = 0;
    uint32_t rampMs = 0;      // 0 = sin rampa (siempre en modo relé)
    uint16_t level = kFullLevel;  // nivel de régimen, 1-1000
  };

  struct Levels {
    uint16_t open = 0;   // salida 1 (abrir)
    uint16_t close = 0;  // salida 2 (cerrar)
  };

  enum class Phase : uint8_t { Idle, Pulsing, DeadTime };

  // Tiempos de un pulso según la configuración (relé: nivel completo, sin rampa).
  static Timing timingFor(const PairOutputSettings &settings, ActuatorCommand command);

  // Pide un pulso. Misma dirección que el pulso en curso: se ignora (no se
  // alarga). Contraria: corta, tiempo muerto y después el pulso nuevo.
  void start(ActuatorCommand command, const Timing &timing, uint32_t nowMs);

  // Corta al instante (deshabilitado): las dos apagadas y sin pulso pendiente.
  void stop(uint32_t nowMs);

  // Avanza el tiempo y devuelve los niveles de las dos salidas.
  Levels update(uint32_t nowMs);

  Phase phase() const { return phase_; }
  // Dirección del pulso en curso o del que espera el tiempo muerto (None en reposo).
  ActuatorCommand active() const;
  // Lo que falta del pulso en curso (o del que espera, contando el tiempo muerto).
  uint32_t remainingMs(uint32_t nowMs) const;

 private:
  void begin(ActuatorCommand command, const Timing &timing, uint32_t nowMs);
  void finish(uint32_t nowMs);  // el pulso en curso se apaga ahora
  uint16_t levelAt(uint32_t elapsedMs) const;

  Phase phase_ = Phase::Idle;
  ActuatorCommand running_ = ActuatorCommand::None;  // pulso en curso
  Timing timing_;
  uint32_t startMs_ = 0;

  ActuatorCommand queued_ = ActuatorCommand::None;  // espera el tiempo muerto
  Timing queuedTiming_;

  ActuatorCommand lastOff_ = ActuatorCommand::None;  // última salida apagada...
  uint32_t lastOffMs_ = 0;                            // ...y cuándo
};
