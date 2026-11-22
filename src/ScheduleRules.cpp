#include "ScheduleRules.h"

#include "LocalTime.h"

namespace schedule {

namespace {
constexpr int64_t kMinutesPerDay = 24 * 60;

LocalTime atMinute(int64_t localMinute) { return LocalTime::fromLocalEpoch(localMinute * 60); }
}  // namespace

bool isMarkedDay(const Settings &s, int weekday) { return (s.days & (1 << weekday)) != 0; }

bool isOvernight(const Settings &s) { return s.closeMinute < s.openMinute; }

Action actionAt(const Settings &s, int64_t localMinute) {
  if (!s.scheduleEnabled) return Action::None;
  const LocalTime t = atMinute(localMinute);

  if (t.minuteOfDay == s.openMinute && isMarkedDay(s, t.weekday)) {
    return s.isHoliday(t.ymd) ? Action::OpenSkipped : Action::Open;
  }
  if (t.minuteOfDay == s.closeMinute) {
    // Horario nocturno: el cierre de esta mañana es de la apertura de ayer.
    const int ownerWeekday = isOvernight(s) ? (t.weekday + 6) % 7 : t.weekday;
    if (isMarkedDay(s, ownerWeekday)) return Action::Close;
  }
  return Action::None;
}

Next nextAction(const Settings &s, int64_t localMinuteNow) {
  Next best{false, DoorState::Closed, 0};
  if (!s.scheduleEnabled || s.days == 0) return best;

  // Recorre los días "dueños" de cada pareja apertura/cierre: desde ayer (su
  // cierre nocturno puede caer hoy) hasta dentro de una semana, y se queda con
  // el evento futuro más cercano.
  const int64_t closeOffset = isOvernight(s) ? kMinutesPerDay : 0;
  int64_t todayStart = (localMinuteNow / kMinutesPerDay) * kMinutesPerDay;
  if (localMinuteNow < 0 && localMinuteNow % kMinutesPerDay != 0) todayStart -= kMinutesPerDay;
  for (int64_t d = -1; d <= 7; ++d) {
    const int64_t dayStart = todayStart + d * kMinutesPerDay;
    const LocalTime day = atMinute(dayStart);
    if (!isMarkedDay(s, day.weekday)) continue;

    const int64_t openAt = dayStart + s.openMinute;
    const int64_t closeAt = dayStart + s.closeMinute + closeOffset;
    if (openAt > localMinuteNow && !s.isHoliday(day.ymd) &&
        (!best.valid || openAt < best.localMinute)) {
      best = {true, DoorState::Open, openAt};
    }
    if (closeAt > localMinuteNow && (!best.valid || closeAt < best.localMinute)) {
      best = {true, DoorState::Closed, closeAt};
    }
  }
  return best;
}

}  // namespace schedule
