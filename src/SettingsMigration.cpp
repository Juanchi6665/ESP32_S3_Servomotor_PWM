#include "SettingsMigration.h"

#include <algorithm>
#include <cstring>

namespace settings_migration {

namespace {
Settings fromV2(const SettingsV2 &old) {
  Settings s;  // lo que no exista en v2 queda con su valor por defecto
  s.servoRange = old.servoRange;
  s.minPulseUs = old.minPulseUs;
  s.maxPulseUs = old.maxPulseUs;
  s.openAngle = old.openAngle;
  s.closedAngle = old.closedAngle;
  s.scheduleEnabled = old.scheduleEnabled;
  s.openMinute = old.openMinute;
  s.closeMinute = old.closeMinute;
  s.days = old.days;
  s.alarmOnNormalDays = old.alarmOnNormalDays;
  s.tzOffsetMin = old.tzOffsetMin;
  const size_t count = std::min<size_t>(old.holidayCount, Settings::kMaxHolidays);
  std::copy(old.holidays, old.holidays + count, s.holidays);
  s.holidayCount = static_cast<uint8_t>(count);
  return s;
}
}  // namespace

bool migrate(uint16_t version, const uint8_t *blob, size_t size, Settings &out) {
  switch (version) {
    case 2: {
      if (size != sizeof(SettingsV2)) return false;
      SettingsV2 old;
      memcpy(&old, blob, sizeof(old));
      out = fromV2(old);
      return true;
    }
    default:  // v1 y desconocidas: no se pueden convertir
      return false;
  }
}

}  // namespace settings_migration
