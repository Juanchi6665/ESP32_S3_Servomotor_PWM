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

void PulseSequencer::resetAt(ActuatorCommand endpoint) {
  endpoint_ = endpoint;
  travelMs_ = 0;
}

void PulseSequencer::start(ActuatorCommand command, const Timing &full, uint32_t nowMs, ReverseMode mode) {
  if (command == ActuatorCommand::None) return;
  if (phase_ == Phase::Pulsing) {
    if (command == running_) {
      next_ = ActuatorCommand::None;  // no se alarga; y anula la contraria guardada (Wait)
      return;
    }
    if (mode == ReverseMode::Wait) {  // se hará al terminar el pulso en curso
      next_ = command;
      nextTiming_ = full;
      return;
    }
    finish(nowMs, false);  // Return y Cut: se corta ya
  } else if (phase_ == Phase::DeadTime) {
    phase_ = Phase::Idle;  // la orden nueva sustituye a la que esperaba
  }
  schedule(command, full, nowMs, mode);
}

void PulseSequencer::stop(uint32_t nowMs) {
  if (phase_ == Phase::Pulsing) finish(nowMs, false);
  phase_ = Phase::Idle;
  next_ = ActuatorCommand::None;
}

PulseSequencer::Levels PulseSequencer::update(uint32_t nowMs) {
  if (phase_ == Phase::DeadTime && nowMs - lastOffMs_ >= kDeadTimeMs) {
    begin(next_, nextTiming_, nowMs);
  }
  if (phase_ == Phase::Idle && lastOff_ != ActuatorCommand::None && nowMs - lastOffMs_ >= kDeadTimeMs) {
    lastOff_ = ActuatorCommand::None;  // tiempo muerto cumplido: se olvida (evita la vuelta de millis)
  }

  Levels levels;
  if (phase_ != Phase::Pulsing) return levels;
  const uint32_t elapsed = nowMs - startMs_;
  if (elapsed >= timing_.durationMs) {
    const ActuatorCommand pending = next_;  // orden guardada en modo Wait
    const Timing pendingTiming = nextTiming_;
    finish(nowMs, true);
    if (pending != ActuatorCommand::None) schedule(pending, pendingTiming, nowMs, ReverseMode::Wait);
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
    case Phase::DeadTime: return next_;
    case Phase::Idle:
    default: return ActuatorCommand::None;
  }
}

uint32_t PulseSequencer::pulseMs() const {
  switch (phase_) {
    case Phase::Pulsing: return timing_.durationMs;
    case Phase::DeadTime: return nextTiming_.durationMs;
    case Phase::Idle:
    default: return 0;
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
      return wait + nextTiming_.durationMs;
    }
    case Phase::Idle:
    default: return 0;
  }
}

void PulseSequencer::schedule(ActuatorCommand command, const Timing &full, uint32_t nowMs, ReverseMode mode) {
  next_ = ActuatorCommand::None;
  Timing timing = full;
  if (mode != ReverseMode::Cut && endpoint_ != ActuatorCommand::None) {
    if (command == endpoint_ && travelMs_ == 0) return;  // ya está en ese extremo: sin pulso
    if (mode == ReverseMode::Return) {
      if (command == endpoint_) {
        // Hacia el último extremo: lo recorrido (nunca más que un pulso completo).
        timing.durationMs = travelMs_ < full.durationMs ? travelMs_ : full.durationMs;
      } else {
        // Hacia el otro: lo que falta del recorrido completo.
        timing.durationMs = full.durationMs > travelMs_ ? full.durationMs - travelMs_ : 0;
      }
    }
  }
  if (timing.durationMs == 0) {
    arrive(command);  // nada que recorrer
    return;
  }
  // Tras apagar la salida contraria hace falta el tiempo muerto.
  if (lastOff_ != ActuatorCommand::None && lastOff_ != command && nowMs - lastOffMs_ < kDeadTimeMs) {
    phase_ = Phase::DeadTime;
    next_ = command;
    nextTiming_ = timing;
    return;
  }
  begin(command, timing, nowMs);
}

void PulseSequencer::begin(ActuatorCommand command, const Timing &timing, uint32_t nowMs) {
  phase_ = Phase::Pulsing;
  running_ = command;
  timing_ = timing;
  startMs_ = nowMs;
  next_ = ActuatorCommand::None;
}

void PulseSequencer::finish(uint32_t nowMs, bool completed) {
  if (completed) {
    arrive(running_);
  } else if (endpoint_ != ActuatorCommand::None) {
    uint32_t moved = nowMs - startMs_;
    if (moved > timing_.durationMs) moved = timing_.durationMs;
    if (running_ == endpoint_) {
      travelMs_ = travelMs_ > moved ? travelMs_ - moved : 0;  // volvió hacia el extremo
    } else {
      constexpr uint32_t kMaxTravelMs = 0x7FFFFFFFu;  // sin desbordar
      travelMs_ = moved > kMaxTravelMs - travelMs_ ? kMaxTravelMs : travelMs_ + moved;
    }
  }
  lastOff_ = running_;
  lastOffMs_ = nowMs;
  running_ = ActuatorCommand::None;
  phase_ = Phase::Idle;
}

void PulseSequencer::arrive(ActuatorCommand command) {
  endpoint_ = command;
  travelMs_ = 0;
}

uint16_t PulseSequencer::levelAt(uint32_t elapsedMs) const {
  const uint32_t level = timing_.level;
  const uint32_t ramp = timing_.rampMs;
  if (ramp == 0) return static_cast<uint16_t>(level);
  // Subida al principio y bajada al final; en medio, el nivel de régimen. Si
  // el pulso es más corto que las dos rampas (vuelta de lo recorrido), el
  // nivel se queda en un triángulo más bajo.
  const uint32_t left = timing_.durationMs - elapsedMs;  // > 0 (lo garantiza update)
  uint32_t out = level;
  if (elapsedMs < ramp) out = level * elapsedMs / ramp;
  if (left < ramp) {
    const uint32_t down = level * left / ramp;
    if (down < out) out = down;
  }
  return static_cast<uint16_t>(out);
}
