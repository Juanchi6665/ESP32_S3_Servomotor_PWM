#include "Settings.h"

#include <algorithm>

bool Settings::isHoliday(uint32_t yyyymmdd) const {
  return std::binary_search(holidays, holidays + holidayCount, yyyymmdd);
}

bool isValidDate(uint32_t yyyymmdd) {
  const uint32_t year = yyyymmdd / 10000;
  const uint32_t month = (yyyymmdd / 100) % 100;
  const uint32_t day = yyyymmdd % 100;
  if (year < 2024 || year > 2099 || month < 1 || month > 12 || day < 1) return false;
  static const uint8_t kDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
  const uint32_t maxDay = kDays[month - 1] + ((month == 2 && leap) ? 1 : 0);
  return day <= maxDay;
}

bool isSupportedServoRange(uint16_t range) {
  return range == 45 || range == 90 || range == 180 || range == 360;
}

const char *normalizeSettings(Settings &s, uint32_t todayYmd) {
  // Mensajes fijos: la web los muestra tal cual.
  if (!isSupportedServoRange(s.servoRange)) return "tipo de servo no válido";
  if (s.minPulseUs < Settings::kMinPulseLimitUs || s.maxPulseUs > Settings::kMaxPulseLimitUs) {
    return "pulsos fuera de 500-2500 µs";
  }
  if (s.maxPulseUs < s.minPulseUs + 200) return "el pulso máximo debe superar al mínimo en 200 µs o más";
  if (s.openAngle > s.servoRange || s.closedAngle > s.servoRange) {
    return "ángulo fuera del recorrido del servo";
  }
  if (s.openAngle == s.closedAngle) return "abierto y cerrado no pueden ser el mismo ángulo";
  if (s.openMinute >= 24 * 60 || s.closeMinute >= 24 * 60) return "hora no válida";
  if (s.openMinute == s.closeMinute) return "apertura y cierre no pueden ser a la misma hora";
  if (s.days > 0x7F) return "días no válidos";
  if (s.tzOffsetMin < -12 * 60 || s.tzOffsetMin > 14 * 60) return "zona horaria no válida";
  if (s.holidayCount > Settings::kMaxHolidays) return "demasiadas fechas anuladas";

  for (size_t i = 0; i < s.holidayCount; ++i) {
    if (!isValidDate(s.holidays[i])) return "fecha no válida";
  }
  std::sort(s.holidays, s.holidays + s.holidayCount);
  uint32_t *end = std::unique(s.holidays, s.holidays + s.holidayCount);
  if (todayYmd != 0) {
    end = std::remove_if(s.holidays, end, [todayYmd](uint32_t d) { return d < todayYmd; });
  }
  s.holidayCount = static_cast<uint8_t>(end - s.holidays);
  std::fill(end, s.holidays + Settings::kMaxHolidays, 0);
  return nullptr;
}
