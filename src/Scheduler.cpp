#include "Scheduler.h"

namespace {
constexpr int64_t kMinutesPerDay = 24 * 60;
}

Scheduler::Scheduler(SettingsStore &settings, DoorController &door, TimeKeeper &clock,
                     AlarmInput &alarm)
    : settings_(settings), door_(door), clock_(clock), alarm_(alarm) {}

void Scheduler::update(uint32_t nowMs) {
  // La alarma se revisa en cada vuelta (el antirrebote necesita lecturas frecuentes).
  const AlarmInput::Edge edge = alarm_.update(nowMs);
  if (edge != AlarmInput::Edge::None) handleAlarm(edge);

  if (nowMs - lastTickMs_ < kTickMs) return;
  lastTickMs_ = nowMs;

  const TimeKeeper::LocalTime now = clock_.now();
  if (!now.valid) {
    lastMinute_ = -1;
    std::lock_guard<std::mutex> lock(mutex_);
    next_.valid = false;
    todayHoliday_ = false;
    return;
  }

  const Settings s = settings_.get();
  const int64_t minute = now.localEpoch / 60;
  if (lastMinute_ >= 0 && minute > lastMinute_ && minute - lastMinute_ <= kMaxCatchUpMinutes) {
    // Recorre los minutos que han pasado desde la última vuelta (normalmente
    // uno). Así no se salta un evento aunque el loop tarde algo más.
    for (int64_t m = lastMinute_ + 1; m <= minute; ++m) runMinute(m, s);
  }
  lastMinute_ = minute;

  const Next next = computeNext(minute, s);
  std::lock_guard<std::mutex> lock(mutex_);
  next_ = next;
  todayHoliday_ = s.isHoliday(now.ymd);
}

void Scheduler::handleAlarm(AlarmInput::Edge edge) {
  const Settings s = settings_.get();
  const TimeKeeper::LocalTime now = clock_.now();
  const bool holiday = now.valid && s.isHoliday(now.ymd);
  if (!holiday && !s.alarmOnNormalDays) {
    Serial.println(now.valid ? "[alarma] Cambio ignorado: hoy no es una fecha anulada"
                             : "[alarma] Cambio ignorado: hora sin sincronizar");
    return;
  }
  if (edge == AlarmInput::Edge::Fell) {
    door_.open("alarma");
  } else {
    door_.close("alarma");
  }
}

void Scheduler::runMinute(int64_t localMinute, const Settings &s) {
  if (!s.scheduleEnabled) return;
  const TimeKeeper::LocalTime t = TimeKeeper::fromLocalEpoch(localMinute * 60);
  if ((s.days & (1 << t.weekday)) == 0) return;

  if (t.minuteOfDay == s.openMinute) {
    if (s.isHoliday(t.ymd)) {
      Serial.println("[horario] Apertura omitida: fecha anulada");
    } else {
      door_.open("horario");
    }
  }
  if (t.minuteOfDay == s.closeMinute) door_.close("horario");
}

Scheduler::Next Scheduler::computeNext(int64_t localMinuteNow, const Settings &s) const {
  Next best{false, DoorState::Closed, 0};
  if (!s.scheduleEnabled || s.days == 0) return best;

  const int64_t todayStart = (localMinuteNow / kMinutesPerDay) * kMinutesPerDay;
  for (int64_t d = 0; d <= 7 && !best.valid; ++d) {
    const int64_t dayStart = todayStart + d * kMinutesPerDay;
    const TimeKeeper::LocalTime day = TimeKeeper::fromLocalEpoch(dayStart * 60);
    if ((s.days & (1 << day.weekday)) == 0) continue;

    const int64_t openAt = dayStart + s.openMinute;
    const int64_t closeAt = dayStart + s.closeMinute;
    if (openAt > localMinuteNow && !s.isHoliday(day.ymd)) best = {true, DoorState::Open, openAt};
    if (closeAt > localMinuteNow && (!best.valid || closeAt < best.localMinute)) {
      best = {true, DoorState::Closed, closeAt};
    }
  }
  return best;
}

Scheduler::Next Scheduler::next() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return next_;
}

bool Scheduler::todayIsHoliday() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return todayHoliday_;
}
