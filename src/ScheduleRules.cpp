#include "ScheduleRules.h"

#include "LocalTime.h"

namespace schedule {

namespace {
constexpr int64_t kMinutesPerDay = 24 * 60;

LocalTime atMinute(int64_t localMinute) { return LocalTime::fromLocalEpoch(localMinute * 60); }
}  // namespace

bool isMarkedDay(uint8_t days, int weekday) { return (days & (1 << weekday)) != 0; }

Action actionAt(const Settings &s, int64_t localMinute) {
  if (!s.scheduleEnabled) return Action::None;
  const LocalTime t = atMinute(localMinute);

  if (t.minuteOfDay == s.openMinute && isMarkedDay(s.openDays, t.weekday)) {
    return s.isHoliday(t.ymd) ? Action::OpenSkipped : Action::Open;
  }
  if (t.minuteOfDay == s.closeMinute && isMarkedDay(s.closeDays, t.weekday)) return Action::Close;
  return Action::None;
}

Next nextAction(const Settings &s, int64_t localMinuteNow) {
  Next best{false, DoorState::Closed, 0};
  if (!s.scheduleEnabled || (s.openDays == 0 && s.closeDays == 0)) return best;

  // Recorre hoy y los 7 días siguientes y se queda con el evento futuro más cercano.
  int64_t todayStart = (localMinuteNow / kMinutesPerDay) * kMinutesPerDay;
  if (localMinuteNow < 0 && localMinuteNow % kMinutesPerDay != 0) todayStart -= kMinutesPerDay;
  for (int64_t d = 0; d <= 7; ++d) {
    const int64_t dayStart = todayStart + d * kMinutesPerDay;
    const LocalTime day = atMinute(dayStart);

    const int64_t openAt = dayStart + s.openMinute;
    if (isMarkedDay(s.openDays, day.weekday) && openAt > localMinuteNow && !s.isHoliday(day.ymd) &&
        (!best.valid || openAt < best.localMinute)) {
      best = {true, DoorState::Open, openAt};
    }
    const int64_t closeAt = dayStart + s.closeMinute;
    if (isMarkedDay(s.closeDays, day.weekday) && closeAt > localMinuteNow &&
        (!best.valid || closeAt < best.localMinute)) {
      best = {true, DoorState::Closed, closeAt};
    }
  }
  return best;
}

}  // namespace schedule
