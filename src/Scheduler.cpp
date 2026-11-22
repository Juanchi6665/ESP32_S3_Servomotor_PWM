#include "Scheduler.h"

#include "Log.h"

Scheduler::Scheduler(SettingsStore &settings, ActuatorBank &actuators, TimeKeeper &clock)
    : settings_(settings), actuators_(actuators), clock_(clock) {}

void Scheduler::update(uint32_t nowMs) {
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

  const Next next = schedule::nextAction(s, minute);
  std::lock_guard<std::mutex> lock(mutex_);
  next_ = next;
  todayHoliday_ = s.isHoliday(now.ymd);
}

void Scheduler::runMinute(int64_t localMinute, const Settings &s) {
  switch (schedule::actionAt(s, localMinute)) {
    case schedule::Action::Open:
      actuators_.commandScheduled(ActuatorCommand::Open, "horario");
      break;
    case schedule::Action::Close:
      actuators_.commandScheduled(ActuatorCommand::Close, "horario");
      break;
    case schedule::Action::OpenSkipped:
      LOGI("horario", "Apertura omitida: fecha anulada");
      break;
    case schedule::Action::None:
      break;
  }
}

Scheduler::Next Scheduler::next() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return next_;
}

bool Scheduler::todayIsHoliday() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return todayHoliday_;
}
