#pragma once

#include <cstdint>

#include "Settings.h"

// Secuenciador de pulsos del par de salidas (código puro, probado en el PC).
//
//   abrir  = salida 1 encendida durante el tiempo de apertura y después apagada
//   cerrar = salida 2 encendida durante el tiempo de cierre y después apagada
//   reposo = las dos apagadas
//
// Nunca están encendidas las dos: solo hay UN pulso en marcha y entre una
// salida y la otra pasan al menos kDeadTimeMs con las dos apagadas (protege
// motores, puentes y MOSFET).
//
// Orden contraria mientras hay un pulso en marcha (ReverseMode, elegible en la web):
//   Wait    se guarda y se hace (pulso completo) al terminar el pulso en curso.
//           Otra orden igual a la del pulso en curso la cancela.
//   Return  corta y vuelve SOLO lo recorrido: el pulso nuevo dura lo que el
//           motor llevaba moviéndose desde el último extremo.
//   Cut     corta y da el pulso completo de la orden nueva.
//
// Para Return se lleva la cuenta del RECORRIDO: `endpoint_` = último extremo
// alcanzado (Open/Close; None = desconocido) y `travelMs_` = ms movidos desde
// él. Hacia ese extremo el pulso dura travelMs_; hacia el otro, el tiempo
// completo menos travelMs_. Un pulso que se cumple entero deja el motor en su
// extremo. El tiempo se cuenta tal cual (con rampa PWM incluida): es una
// estimación, no una medida de posición.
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
    uint32_t rampMs = 0;          // 0 = sin rampa (siempre en modo relé)
    uint16_t level = kFullLevel;  // nivel de régimen, 1-1000
  };

  struct Levels {
    uint16_t open = 0;   // salida 1 (abrir)
    uint16_t close = 0;  // salida 2 (cerrar)
  };

  enum class Phase : uint8_t { Idle, Pulsing, DeadTime };

  // Tiempos de un pulso completo según la configuración (relé: nivel completo, sin rampa).
  static Timing timingFor(const PairOutputSettings &settings, ActuatorCommand command);

  // Dónde está el motor (sin pulso): al arrancar, el último estado guardado.
  void resetAt(ActuatorCommand endpoint);

  // Pide un pulso; `full` = el pulso completo de esa dirección. Misma dirección
  // que el pulso en curso: no se alarga (y cancela una orden contraria guardada).
  // Contraria: según `mode` (ver arriba). En Wait y Return, si el motor ya está
  // en ese extremo, no da pulso. Cut (por defecto) = comportamiento clásico.
  void start(ActuatorCommand command, const Timing &full, uint32_t nowMs, ReverseMode mode = ReverseMode::Cut);

  // Corta al instante (deshabilitado): las dos apagadas y sin pulso pendiente.
  void stop(uint32_t nowMs);

  // Avanza el tiempo y devuelve los niveles de las dos salidas.
  Levels update(uint32_t nowMs);

  Phase phase() const { return phase_; }
  // Dirección del pulso en curso o del que espera el tiempo muerto (None en reposo).
  ActuatorCommand active() const;
  // Orden guardada para cuando termine el pulso en curso (modo Wait), o None.
  ActuatorCommand queued() const { return phase_ == Phase::Pulsing ? next_ : ActuatorCommand::None; }
  // Duración del pulso en curso o del que espera el tiempo muerto (0 en reposo).
  uint32_t pulseMs() const;
  // Lo que falta del pulso en curso (o del que espera, contando el tiempo muerto).
  uint32_t remainingMs(uint32_t nowMs) const;
  // Recorrido estimado: último extremo (None = desconocido) y ms movidos desde él.
  ActuatorCommand endpoint() const { return endpoint_; }
  uint32_t travelMs() const { return travelMs_; }

 private:
  void schedule(ActuatorCommand command, const Timing &full, uint32_t nowMs, ReverseMode mode);
  void begin(ActuatorCommand command, const Timing &timing, uint32_t nowMs);
  void finish(uint32_t nowMs, bool completed);  // el pulso en curso se apaga ahora
  void arrive(ActuatorCommand command);         // el motor llegó a ese extremo
  uint16_t levelAt(uint32_t elapsedMs) const;

  Phase phase_ = Phase::Idle;
  ActuatorCommand running_ = ActuatorCommand::None;  // pulso en curso
  Timing timing_;
  uint32_t startMs_ = 0;

  // Siguiente pulso: espera el tiempo muerto (fase DeadTime) o, en modo Wait,
  // a que termine el pulso en curso (fase Pulsing; nextTiming_ = pulso completo).
  ActuatorCommand next_ = ActuatorCommand::None;
  Timing nextTiming_;

  ActuatorCommand lastOff_ = ActuatorCommand::None;  // última salida apagada...
  uint32_t lastOffMs_ = 0;                            // ...y cuándo

  ActuatorCommand endpoint_ = ActuatorCommand::None;  // último extremo alcanzado
  uint32_t travelMs_ = 0;                             // ms movidos desde él
};
