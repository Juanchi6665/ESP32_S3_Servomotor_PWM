#pragma once

#include <cstddef>
#include <cstdint>

// Fecha y hora "locales" desglosadas a partir de segundos locales desde 1970
// (UTC + desfase de la zona horaria). Código puro con su propio cálculo de
// calendario (sin gmtime ni TZ): reentrante y probado en el PC.
struct LocalTime {
  bool valid;
  int64_t localEpoch;  // segundos "locales" desde 1970 (UTC + desfase)
  int year, month, day, hour, minute, second;
  int weekday;          // 0 = domingo
  uint32_t ymd;         // AAAAMMDD
  uint16_t minuteOfDay;

  static LocalTime fromLocalEpoch(int64_t localEpoch);
  static LocalTime invalid();
  // "AAAA-MM-DD HH:MM" ("" si no es válida).
  void format(char *out, size_t size) const;
};
