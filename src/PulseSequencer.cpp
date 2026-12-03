#include "PulseSequencer.h"

PulseSequencer::Timing PulseSequencer::timingFor(const PairOutputSettings &settings, ActuatorCommand command) {
  Timing t;
  const uint16_t tenths = command == ActuatorCommand::Close ? settings.closePulseTenths() : settings.openTenths;
  t.durationMs = 100u * tenths;
  if (settings.kind == OutputKind::Pwm) {
    t.rampMs = settings.pwmRampMs;
    t.level = static_cast<uint16_t>(settings.pwmDutyPercent * 10u);
  }
  return t;
}

void PulseSequencer::start(ActuatorCommand command, const Timing &timing, uint32_t nowMs) {
  if (command == ActuatorCommand::None) return;
  if (phase_ == Phase::Pulsing) {
    if (command == running_) return;  // ya está en marcha: no se alarga
    finish(nowMs);                     // contraria: se corta ya
  }
  // Tras apagar la salida contraria hace falta el tiempo muerto.
  if (lastOff_ != ActuatorCommand::None && lastOff_ != command && nowMs - lastOffMs_ < kDeadTimeMs) {
    phase_ = Phase::DeadTime;
    queued_ = command;
    queuedTiming_ = timing;
    return;
  }
  begin(command, timing, nowMs);
}

void PulseSequencer::stop(uint32_t nowMs) {
  if (phase_ == Phase::Pulsing) finish(nowMs);
  phase_ = Phase::Idle;
  queued_ = ActuatorCommand::None;
}

PulseSequencer::Levels PulseSequencer::update(uint32_t nowMs) {
  if (phase_ == Phase::DeadTime && nowMs - lastOffMs_ >= kDeadTimeMs) {
    begin(queued_, queuedTiming_, nowMs);
  }
  if (phase_ == Phase::Idle && lastOff_ != ActuatorCommand::None && nowMs - lastOffMs_ >= kDeadTimeMs) {
    lastOff_ = ActuatorCommand::None;  // tiempo muerto cumplido: se olvida (evita la vuelta de millis)
  }

  Levels levels;
  if (phase_ != Phase::Pulsing) return levels;
  const uint32_t elapsed = nowMs - startMs_;
  if (elapsed >= timing_.durationMs) {
    finish(nowMs);
    return levels;
  }
  const uint16_t level = levelAt(elapsed);
  if (running_ == ActuatorCommand::Open) {
    levels.open = level;
  } else {
    levels.close = level;
  }
  return levels;
}

ActuatorCommand PulseSequencer::active() const {
  switch (phase_) {
    case Phase::Pulsing: return running_;
    case Phase::DeadTime: return queued_;
    case Phase::Idle:
    default: return ActuatorCommand::None;
  }
}

uint32_t PulseSequencer::remainingMs(uint32_t nowMs) const {
  switch (phase_) {
    case Phase::Pulsing: {
      const uint32_t elapsed = nowMs - startMs_;
      return elapsed >= timing_.durationMs ? 0 : timing_.durationMs - elapsed;
    }
    case Phase::DeadTime: {
      const uint32_t waited = nowMs - lastOffMs_;
      const uint32_t wait = waited >= kDeadTimeMs ? 0 : kDeadTimeMs - waited;
      return wait + queuedTiming_.durationMs;
    }
    case Phase::Idle:
    default: return 0;
  }
}

void PulseSequencer::begin(ActuatorCommand command, const Timing &timing, uint32_t nowMs) {
  phase_ = Phase::Pulsing;
  running_ = command;
  timing_ = timing;
  startMs_ = nowMs;
  queued_ = ActuatorCommand::None;
}

void PulseSequencer::finish(uint32_t nowMs) {
  lastOff_ = running_;
  lastOffMs_ = nowMs;
  running_ = ActuatorCommand::None;
  phase_ = Phase::Idle;
}

uint16_t PulseSequencer::levelAt(uint32_t elapsedMs) const {
  const uint32_t level = timing_.level;
  const uint32_t ramp = timing_.rampMs;
  if (ramp == 0) return static_cast<uint16_t>(level);
  // Subida al principio y bajada al final; en medio, el nivel de régimen.
  const uint32_t left = timing_.durationMs - elapsedMs;  // > 0 (lo garantiza update)
  uint32_t out = level;
  if (elapsedMs < ramp) out = level * elapsedMs / ramp;
  if (left < ramp) {
    const uint32_t down = level * left / ramp;
    if (down < out) out = down;
  }
  return static_cast<uint16_t>(out);
}
