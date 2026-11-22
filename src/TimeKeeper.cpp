#include "TimeKeeper.h"

#include <esp_sntp.h>
#include <sys/time.h>

TimeKeeper *TimeKeeper::instance_ = nullptr;

void TimeKeeper::begin() {
  instance_ = this;
  // Tras un reinicio por software el ESP32 conserva la hora del sistema; tras
  // un corte de alimentación vuelve a 1970 y hay que esperar a una fuente.
  if (time(nullptr) >= kMinValidEpoch) source_ = Source::Retained;

  // SNTP corre en segundo plano y reintenta solo; funcionará en cuanto el
  // ESP32 tenga salida a Internet por la red cliente. Hora del sistema en UTC.
  sntp_set_time_sync_notification_cb(onNtpSync);
  configTime(0, 0, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
}

void TimeKeeper::onNtpSync(struct timeval *) {
  // Se ejecuta en la tarea de red: solo se tocan atómicos.
  if (instance_ == nullptr) return;
  const bool first = !instance_->everNtp_.exchange(true);
  instance_->lastNtpSyncMs_ = millis();
  instance_->source_ = Source::Ntp;
  if (first) Serial.println("[hora] Sincronizada por NTP");
}

bool TimeKeeper::submitBrowserTime(int64_t epochMs) {
  if (everNtp_ && millis() - lastNtpSyncMs_ < kNtpTrustMs) return false;
  if (epochMs / 1000 < kMinValidEpoch) return false;
  timeval tv{};
  tv.tv_sec = static_cast<time_t>(epochMs / 1000);
  tv.tv_usec = static_cast<suseconds_t>((epochMs % 1000) * 1000);
  settimeofday(&tv, nullptr);
  if (source_.exchange(Source::Browser) != Source::Browser) {
    Serial.println("[hora] Sincronizada desde el navegador");
  }
  return true;
}

bool TimeKeeper::valid() const { return time(nullptr) >= kMinValidEpoch; }

TimeKeeper::LocalTime TimeKeeper::now() const {
  const time_t utc = time(nullptr);
  if (utc < kMinValidEpoch) {
    LocalTime none{};
    none.valid = false;
    return none;
  }
  return fromLocalEpoch(static_cast<int64_t>(utc) + offsetMin_.load() * 60LL);
}

TimeKeeper::LocalTime TimeKeeper::fromLocalEpoch(int64_t localEpoch) {
  // gmtime_r sobre el epoch "local" = hora local sin depender de TZ (y es reentrante).
  const time_t t = static_cast<time_t>(localEpoch);
  tm parts{};
  gmtime_r(&t, &parts);
  LocalTime out{};
  out.valid = true;
  out.localEpoch = localEpoch;
  out.year = parts.tm_year + 1900;
  out.month = parts.tm_mon + 1;
  out.day = parts.tm_mday;
  out.hour = parts.tm_hour;
  out.minute = parts.tm_min;
  out.second = parts.tm_sec;
  out.weekday = parts.tm_wday;
  out.ymd = static_cast<uint32_t>(out.year * 10000 + out.month * 100 + out.day);
  out.minuteOfDay = static_cast<uint16_t>(out.hour * 60 + out.minute);
  return out;
}

void TimeKeeper::format(const LocalTime &time, char *out, size_t size) {
  if (!time.valid) {
    strlcpy(out, "", size);
    return;
  }
  snprintf(out, size, "%04d-%02d-%02d %02d:%02d", time.year, time.month, time.day, time.hour,
           time.minute);
}

const char *TimeKeeper::sourceName(Source source) {
  switch (source) {
    case Source::Ntp: return "ntp";
    case Source::Browser: return "browser";
    case Source::Retained: return "retained";
    case Source::None:
    default: return "none";
  }
}
