#pragma once

#include <Arduino.h>
#include <atomic>
#include <mutex>

// Mueve un servo POSICIONAL (0..maxAngle grados) con el periférico LEDC del
// ESP32 (PWM por hardware). Solo sabe "ir a un ángulo": qué significa abierto o
// cerrado lo decide DoorController.
//
// El tipo de servo (recorrido y pulsos) se elige desde la web, así que la
// calibración puede cambiar en marcha con setCalibration().
//
// Hilos: setTarget()/setCalibration() pueden llamarse desde cualquier tarea
// (web, loop); update() solo desde loop(). La calibración y el objetivo se
// cambian juntos bajo un mutex (nunca se lee una mezcla de calibración vieja y
// nueva); los valores que solo se consultan son atómicos.
class ServoController {
 public:
  struct Config {
    uint8_t pin;
    float maxSpeedDegPerSec;  // rampa: limita golpes mecánicos y picos de corriente
  };

  struct Calibration {
    uint16_t maxAngle;    // recorrido del servo: 45, 90, 180 o 360
    uint16_t minPulseUs;  // pulso para 0°
    uint16_t maxPulseUs;  // pulso para maxAngle
  };

  explicit ServoController(const Config &config);

  // Fija la calibración: antes de begin() (la inicial) o en marcha, al
  // guardar otro tipo de servo desde la web (el PWM se reescribe solo).
  void setCalibration(const Calibration &calibration);
  // Configura el PWM y se coloca directamente en `initialAngle`. Si falla, update() reintenta.
  bool begin(uint32_t nowMs, uint16_t initialAngle);

  // Ejecuta un paso de la rampa. No bloquea: solo hace trabajo cada kUpdatePeriodMs.
  void update(uint32_t nowMs);

  void setTarget(uint16_t angle);  // se recorta a [0, maxAngle]
  uint16_t targetAngle() const { return target_.load(); }
  uint16_t currentAngle() const { return current_.load(); }
  uint16_t maxAngle() const { return calibration().maxAngle; }
  bool moving() const { return target_.load() != current_.load(); }
  bool ready() const { return attached_.load(); }

 private:
  static constexpr uint32_t kPwmFrequencyHz = 50;    // estándar servo: periodo 20 ms
  static constexpr uint8_t kPwmResolutionBits = 14;  // máximo del LEDC del ESP32-S3
  static constexpr uint32_t kUpdatePeriodMs = 20;    // un paso por periodo PWM
  static constexpr uint32_t kAttachRetryMs = 5000;

  bool attachPwm();
  void writeAngle(float angle, const Calibration &calibration);
  Calibration calibration() const;  // copia coherente (bajo mutex)

  const Config config_;

  mutable std::mutex mutex_;  // protege calibration_, recalibrated_ y las escrituras de target_
  Calibration calibration_{180, 1000, 2000};
  bool recalibrated_ = false;  // fuerza a reescribir el PWM

  std::atomic<uint16_t> target_{0};
  std::atomic<uint16_t> current_{0};  // ángulo aplicado, redondeado
  std::atomic<bool> attached_{false};

  // Solo los toca loop(): no necesitan ser atómicos.
  float position_ = 0.0f;
  uint32_t lastUpdateMs_ = 0;
  uint32_t lastAttachAttemptMs_ = 0;
};
