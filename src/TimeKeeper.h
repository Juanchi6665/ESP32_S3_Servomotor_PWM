#pragma once

#include <Arduino.h>
#include <atomic>
#include <ctime>

#include "Ds3231.h"
#include "LocalTime.h"

// Reloj del sistema. El ESP32 no tiene pila de reloj: al quitarle la
// alimentación pierde la hora. Fuentes, de mejor a peor:
//   1. NTP (Internet), cuando está conectado como cliente a una red con salida.
//   2. El navegador del administrador al iniciar sesión, desde la red de casa o
//      desde un móvil conectado al AP (solo si no hubo NTP en las últimas 6 h,
//      para que un PC con la hora mal no pise la hora buena).
//   3. El reloj DS3231 (I2C, con pila), en último lugar: al arrancar sin hora y,
//      mientras sea la única fuente, cada hora (el reloj del ESP32 deriva más).
// Cada hora buena de NTP o del navegador se escribe en el DS3231.
//
// La hora del sistema se guarda en UTC. La hora local se calcula sumando un
// desfase fijo (minutos), que toma el navegador del dispositivo que se conecta.
// Así no se usa la variable de entorno TZ, que no es segura entre tareas.
//
// Hilos: el aviso de NTP (tarea de red) y el navegador (tarea HTTPS) solo tocan
// atómicos; el bus I2C solo se usa en begin()/update(), desde la tarea de loop().
class TimeKeeper {
 public:
  enum class Source : uint8_t { None, Retained, Rtc, Browser, Ntp };
  enum class RtcState : uint8_t { Absent, Stopped, Ok };  // DS3231: sin módulo / sin hora / bien

  using LocalTime = ::LocalTime;  // fecha/hora desglosada (LocalTime.h, código puro)

  explicit TimeKeeper(Ds3231 &rtc) : rtc_(rtc) {}

  void begin();
  void update(uint32_t nowMs);  // desde loop(): DS3231 (leer, poner en hora, buscarlo)
  void setOffsetMinutes(int16_t offset) { offsetMin_ = offset; }
  int16_t offsetMinutes() const { return offsetMin_.load(); }

  // Thread-safe. Devuelve false si se ignoró (hay una sincronización NTP reciente).
  bool submitBrowserTime(int64_t epochMs);

  // Instante UTC actual, o 0 si la hora todavía no está fijada. Thread-safe.
  time_t utcNow() const;
  Source source() const { return source_.load(); }
  RtcState rtcState() const { return rtcState_.load(); }
  LocalTime now() const;

  static LocalTime fromLocalEpoch(int64_t localEpoch) { return LocalTime::fromLocalEpoch(localEpoch); }
  // "AAAA-MM-DD HH:MM" ("" si no hay hora).
  static void format(const LocalTime &time, char *out, size_t size) { time.format(out, size); }
  // Hora local "AAAA-MM-DD HH:MM" de un instante UTC con el desfase dado ("" si utc = 0).
  static void formatUtc(time_t utc, int16_t offsetMin, char *out, size_t size) {
    if (utc == 0) {
      if (size > 0) out[0] = '\0';
      return;
    }
    format(fromLocalEpoch(static_cast<int64_t>(utc) + offsetMin * 60LL), out, size);
  }
  static const char *sourceName(Source source);
  static const char *rtcStateName(RtcState state);  // "absent", "stopped", "ok"

 private:
  static constexpr time_t kMinValidEpoch = 1735689600;  // 2025-01-01: antes = hora sin fijar
  static constexpr uint32_t kNtpTrustMs = 6UL * 60UL * 60UL * 1000UL;
  static constexpr uint32_t kRtcProbeMs = 60UL * 1000UL;          // buscar un DS3231 ausente
  static constexpr uint32_t kRtcResyncMs = 60UL * 60UL * 1000UL;  // corregir con el DS3231

  static void onNtpSync(struct timeval *tv);
  static TimeKeeper *instance_;

  bool loadFromRtc(const char *why, uint32_t nowMs);  // solo begin()/update()
  void writeToRtc();                  // solo update()

  Ds3231 &rtc_;
  uint32_t lastRtcProbeMs_ = 0;   // solo tarea de loop()
  uint32_t lastRtcLoadMs_ = 0;
  std::atomic<int16_t> offsetMin_{0};
  std::atomic<Source> source_{Source::None};
  std::atomic<RtcState> rtcState_{RtcState::Absent};
  std::atomic<bool> rtcWritePending_{false};  // hay hora buena nueva para el DS3231
  std::atomic<uint32_t> lastNtpSyncMs_{0};
  std::atomic<bool> everNtp_{false};
};
