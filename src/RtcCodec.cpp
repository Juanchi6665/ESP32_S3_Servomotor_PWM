#include "RtcCodec.h"

#include "LocalTime.h"

namespace rtc_codec {
namespace {
constexpr int64_t kSecondsPerDay = 86400;
constexpr int64_t kEpoch2000 = 946684800;  // 2000-01-01 00:00:00 UTC
constexpr int64_t kEpoch2100 = 4102444800;  // 2100-01-01 00:00:00 UTC

uint8_t toBcd(int value) { return static_cast<uint8_t>(((value / 10) << 4) | (value % 10)); }

// BCD -> número; -1 si alguna cifra pasa de 9 (registro corrupto).
int fromBcd(uint8_t bcd) {
  const int high = bcd >> 4;
  const int low = bcd & 0x0F;
  return high > 9 || low > 9 ? -1 : high * 10 + low;
}

bool isLeap(int year) { return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0; }

int daysInMonth(int year, int month) {
  static const uint8_t kDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  return kDays[month - 1] + (month == 2 && isLeap(year) ? 1 : 0);
}

// Año/mes/día -> días desde 1970 ("days_from_civil" de Howard Hinnant, la
// inversa del cálculo de LocalTime). Años >= 2000: sin negativos.
int64_t daysFromCivil(int year, int month, int day) {
  const int64_t y = year - (month <= 2 ? 1 : 0);
  const int64_t era = y / 400;
  const int64_t yoe = y - era * 400;                                        // [0, 399]
  const int64_t mp = month > 2 ? month - 3 : month + 9;                     // marzo = 0
  const int64_t doy = (153 * mp + 2) / 5 + day - 1;                         // [0, 365]
  const int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;                // [0, 146096]
  return era * 146097 + doe - 719468;
}
}  // namespace

bool encode(int64_t utcEpoch, Registers &out) {
  if (utcEpoch < kEpoch2000 || utcEpoch >= kEpoch2100) return false;
  const LocalTime t = LocalTime::fromLocalEpoch(utcEpoch);  // desfase 0 = UTC
  out[0] = toBcd(t.second);
  out[1] = toBcd(t.minute);
  out[2] = toBcd(t.hour);  // bit 6 a 0: modo 24 h
  out[3] = static_cast<uint8_t>(t.weekday + 1);
  out[4] = toBcd(t.day);
  out[5] = toBcd(t.month);  // bit 7 (siglo) a 0: 20xx
  out[6] = toBcd(t.year - 2000);
  return true;
}

bool decode(const Registers &regs, int64_t &utcEpoch) {
  const int second = fromBcd(regs[0] & 0x7F);
  const int minute = fromBcd(regs[1] & 0x7F);
  int hour;
  if (regs[2] & 0x40) {  // modo 12 h: 1-12 y bit 5 = PM
    const int h12 = fromBcd(regs[2] & 0x1F);
    if (h12 < 1 || h12 > 12) return false;
    hour = (h12 % 12) + ((regs[2] & 0x20) ? 12 : 0);
  } else {
    hour = fromBcd(regs[2] & 0x3F);
  }
  const int day = fromBcd(regs[4] & 0x3F);
  if (regs[5] & 0x80) return false;  // siglo siguiente (2100+): fuera de rango
  const int month = fromBcd(regs[5] & 0x1F);
  const int yy = fromBcd(regs[6]);
  if (second < 0 || second > 59 || minute < 0 || minute > 59 || hour < 0 || hour > 23 || month < 1 ||
      month > 12 || yy < 0 || day < 1) {
    return false;
  }
  const int year = 2000 + yy;
  if (day > daysInMonth(year, month)) return false;
  // El día de la semana (registro 3) no se usa: se deduce de la fecha.
  utcEpoch = daysFromCivil(year, month, day) * kSecondsPerDay + hour * 3600 + minute * 60 + second;
  return true;
}

}  // namespace rtc_codec
