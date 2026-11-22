#include "ServoController.h"

#include <cmath>

ServoController::ServoController(const Config &config) : config_(config) {}

void ServoController::setCalibration(const Calibration &calibration) {
  minPulseUs_ = calibration.minPulseUs;
  maxPulseUs_ = calibration.maxPulseUs;
  maxAngle_ = calibration.maxAngle;
  // Si el recorrido nuevo es menor, el objetivo no puede quedar fuera de él.
  if (target_.load() > calibration.maxAngle) target_ = calibration.maxAngle;
  recalibrated_ = true;
}

bool ServoController::begin(uint32_t nowMs, uint16_t initialAngle) {
  const uint16_t angle = min(initialAngle, maxAngle_.load());
  position_ = angle;
  target_ = angle;
  current_ = angle;
  lastUpdateMs_ = nowMs;
  return attachPwm();
}

bool ServoController::attachPwm() {
  // API LEDC del core Arduino 3.x: el canal se asigna solo (ledcSetup/ledcAttachPin
  // son la API antigua 2.x y ya no existen).
  if (!ledcAttach(config_.pin, kPwmFrequencyHz, kPwmResolutionBits)) {
    Serial.printf("[servo] ERROR: no se pudo asignar PWM al GPIO%u\n", config_.pin);
    attached_ = false;
    return false;
  }
  attached_ = true;
  writeAngle(position_);
  Serial.printf("[servo] PWM listo en GPIO%u (%u Hz, %u bits)\n", config_.pin,
                static_cast<unsigned>(kPwmFrequencyHz), kPwmResolutionBits);
  return true;
}

void ServoController::setTarget(uint16_t angle) { target_ = min(angle, maxAngle_.load()); }

void ServoController::update(uint32_t nowMs) {
  if (!attached_) {
    // Reintento espaciado sin bloquear el loop.
    if (nowMs - lastAttachAttemptMs_ >= kAttachRetryMs) {
      lastAttachAttemptMs_ = nowMs;
      attachPwm();
      lastUpdateMs_ = nowMs;
    }
    return;
  }

  // Resta sin signo: funciona aunque millis() desborde (~49 días).
  const uint32_t elapsedMs = nowMs - lastUpdateMs_;
  if (elapsedMs < kUpdatePeriodMs) return;
  lastUpdateMs_ = nowMs;

  // Cambió el tipo de servo o sus pulsos: la misma posición necesita otro
  // pulso, así que se reescribe el PWM aunque el servo no se esté moviendo.
  const bool recalibrated = recalibrated_.exchange(false);
  const float maxAngle = static_cast<float>(maxAngle_.load());
  if (position_ > maxAngle) position_ = maxAngle;

  const float target = static_cast<float>(target_.load());
  const float delta = target - position_;
  if (fabsf(delta) < 0.01f) {
    if (recalibrated) writeAngle(position_);
    return;  // ya en posición: no reescribimos el PWM
  }

  // Rampa: avanzar como mucho maxSpeed * dt. El tope de 100 ms evita un salto
  // brusco si el loop estuvo detenido (p. ej. durante un handshake TLS largo).
  const float dtSec = static_cast<float>(min<uint32_t>(elapsedMs, 100)) / 1000.0f;
  const float maxStep = config_.maxSpeedDegPerSec * dtSec;
  position_ += constrain(delta, -maxStep, maxStep);

  writeAngle(position_);
  current_ = static_cast<uint16_t>(lroundf(position_));
}

void ServoController::writeAngle(float angle) {
  const float maxAngle = static_cast<float>(maxAngle_.load());
  const float minPulse = static_cast<float>(minPulseUs_.load());
  const float maxPulse = static_cast<float>(maxPulseUs_.load());
  const float clamped = constrain(angle, 0.0f, maxAngle);
  const float pulseUs = minPulse + (maxPulse - minPulse) * clamped / maxAngle;

  // duty = pulso / periodo * (2^bits). Periodo a 50 Hz = 20 000 µs.
  constexpr float kPeriodUs = 1000000.0f / kPwmFrequencyHz;
  constexpr uint32_t kMaxDuty = (1UL << kPwmResolutionBits);
  const uint32_t duty = static_cast<uint32_t>(lroundf(pulseUs / kPeriodUs * kMaxDuty));
  ledcWrite(config_.pin, duty);
}
