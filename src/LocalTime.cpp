#include "LocalTime.h"

#include <cstdio>

namespace {
constexpr int64_t kSecondsPerDay = 86400;

// División que redondea hacia abajo también con negativos (-1 / 86400 = -1).
int64_t floorDiv(int64_t a, int64_t b) { return a / b - ((a % b != 0) && ((a < 0) != (b < 0))); }
// Resto siempre en [0, b) (en C++, -1 % 7 = -1).
int64_t floorMod(int64_t a, int64_t b) { return a - b * floorDiv(a, b); }
}  // namespace

LocalTime LocalTime::invalid() {
  LocalTime none{};
  none.valid = false;
  return none;
}

LocalTime LocalTime::fromLocalEpoch(int64_t localEpoch) {
  const int64_t days = floorDiv(localEpoch, kSecondsPerDay);
  const int64_t secondsOfDay = localEpoch - days * kSecondsPerDay;

  // Días desde 1970 -> año/mes/día del calendario gregoriano (algoritmo
  // "civil_from_days" de Howard Hinnant: eras de 400 años, años que empiezan
  // en marzo para que el 29 de febrero quede al final).
  const int64_t z = days + 719468;
  const int64_t era = floorDiv(z, 146097);
  const int64_t doe = z - era * 146097;                                  // [0, 146096]
  const int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;  // [0, 399]
  const int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);           // [0, 365]
  const int64_t mp = (5 * doy + 2) / 153;                                // [0, 11]
  const int64_t day = doy - (153 * mp + 2) / 5 + 1;                      // [1, 31]
  const int64_t month = mp < 10 ? mp + 3 : mp - 9;                       // [1, 12]
  const int64_t year = yoe + era * 400 + (month <= 2 ? 1 : 0);

  LocalTime out{};
  out.valid = true;
  out.localEpoch = localEpoch;
  out.year = static_cast<int>(year);
  out.month = static_cast<int>(month);
  out.day = static_cast<int>(day);
  out.hour = static_cast<int>(secondsOfDay / 3600);
  out.minute = static_cast<int>((secondsOfDay / 60) % 60);
  out.second = static_cast<int>(secondsOfDay % 60);
  out.weekday = static_cast<int>(floorMod(days + 4, 7));  // 1970-01-01 fue jueves (4)
  out.ymd = static_cast<uint32_t>(out.year * 10000 + out.month * 100 + out.day);
  out.minuteOfDay = static_cast<uint16_t>(out.hour * 60 + out.minute);
  return out;
}

void LocalTime::format(char *out, size_t size) const {
  if (size == 0) return;
  if (!valid) {
    out[0] = '\0';
    return;
  }
  snprintf(out, size, "%04d-%02d-%02d %02d:%02d", year, month, day, hour, minute);
}
