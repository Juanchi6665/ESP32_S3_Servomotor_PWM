#pragma once

#include <Arduino.h>
#include <atomic>
#include <ctime>

// Reloj del sistema. El ESP32 no tiene pila de reloj: al quitarle la
// alimentación pierde la hora. Fuentes, de mejor a peor:
//   1. NTP (Internet), cuando está conectado como cliente a una red con salida.
//   2. El navegador del administrador al iniciar sesión (solo si no hubo NTP en
//      las últimas 6 h, para que un PC con la hora mal no pise la hora buena).
//
// La hora del sistema se guarda en UTC. La hora local se calcula sumando un
// desfase fijo (minutos), que toma el navegador del dispositivo que se conecta.
// Así no se usa la variable de entorno TZ, que no es segura entre tareas.
class TimeKeeper {
 public:
  enum class Source : uint8_t { None, Retained, Browser, Ntp };

  struct LocalTime {
    bool valid;
    int64_t localEpoch;  // segundos "locales" desde 1970 (UTC + desfase)
    int year, month, day, hour, minute, second;
    int weekday;          // 0 = domingo
    uint32_t ymd;         // AAAAMMDD
    uint16_t minuteOfDay;
  };

  void begin();
  void setOffsetMinutes(int16_t offset) { offsetMin_ = offset; }
  int16_t offsetMinutes() const { return offsetMin_.load(); }

  // Thread-safe. Devuelve false si se ignoró (hay una sincronización NTP reciente).
  bool submitBrowserTime(int64_t epochMs);

  bool valid() const;
  Source source() const { return source_.load(); }
  LocalTime now() const;

  static LocalTime fromLocalEpoch(int64_t localEpoch);
  static void format(const LocalTime &time, char *out, size_t size);  // "AAAA-MM-DD HH:MM"
  static const char *sourceName(Source source);

 private:
  static constexpr time_t kMinValidEpoch = 1735689600;  // 2025-01-01: antes = hora sin fijar
  static constexpr uint32_t kNtpTrustMs = 6UL * 60UL * 60UL * 1000UL;

  static void onNtpSync(struct timeval *tv);
  static TimeKeeper *instance_;

  std::atomic<int16_t> offsetMin_{0};
  std::atomic<Source> source_{Source::None};
  std::atomic<uint32_t> lastNtpSyncMs_{0};
  std::atomic<bool> everNtp_{false};
};
