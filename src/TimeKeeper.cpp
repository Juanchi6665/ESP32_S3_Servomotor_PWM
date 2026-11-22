#include "TimeKeeper.h"

#include <esp_sntp.h>
#include <sys/time.h>

#include "Log.h"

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
  if (first) LOGI("hora", "Sincronizada por NTP");
}

bool TimeKeeper::submitBrowserTime(int64_t epochMs) {
  if (everNtp_ && millis() - lastNtpSyncMs_ < kNtpTrustMs) return false;
  if (epochMs / 1000 < kMinValidEpoch) return false;
  timeval tv{};
  tv.tv_sec = static_cast<time_t>(epochMs / 1000);
  tv.tv_usec = static_cast<suseconds_t>((epochMs % 1000) * 1000);
  settimeofday(&tv, nullptr);
  if (source_.exchange(Source::Browser) != Source::Browser) {
    LOGI("hora", "Sincronizada desde el navegador");
  }
  return true;
}

time_t TimeKeeper::utcNow() const {
  const time_t utc = time(nullptr);
  return utc >= kMinValidEpoch ? utc : 0;
}

TimeKeeper::LocalTime TimeKeeper::now() const {
  const time_t utc = time(nullptr);
  if (utc < kMinValidEpoch) return LocalTime::invalid();
  // Hora local = UTC + desfase fijo, sin depender de TZ (no es segura entre tareas).
  return fromLocalEpoch(static_cast<int64_t>(utc) + offsetMin_.load() * 60LL);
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
