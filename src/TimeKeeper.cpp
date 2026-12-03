#include "TimeKeeper.h"

#include <esp_sntp.h>
#include <sys/time.h>

#include "Log.h"

TimeKeeper *TimeKeeper::instance_ = nullptr;

void TimeKeeper::begin() {
  instance_ = this;
  const uint32_t now = millis();
  // Tras un reinicio por software el ESP32 conserva la hora del sistema; tras
  // un corte de alimentación vuelve a 1970 y hay que esperar a una fuente.
  const bool retained = time(nullptr) >= kMinValidEpoch;
  if (retained) source_ = Source::Retained;

  // DS3231: si tiene hora válida, manda sobre la retenida (no se ha parado nunca).
  rtc_.begin();
  lastRtcProbeMs_ = now;
  if (rtc_.present()) {
    if (!loadFromRtc("arranque", now) && retained) {
      rtcWritePending_ = true;  // DS3231 sin hora: se pone en hora con la retenida
    }
  } else {
    rtcState_ = RtcState::Absent;
    LOGW("rtc", "DS3231 no detectado (SDA GPIO%u, SCL GPIO%u): se buscara cada %lu s", rtc_.sdaPin(),
         rtc_.sclPin(), static_cast<unsigned long>(kRtcProbeMs / 1000));
  }

  // SNTP corre en segundo plano y reintenta solo; funcionará en cuanto el
  // ESP32 tenga salida a Internet por la red cliente. Hora del sistema en UTC.
  sntp_set_time_sync_notification_cb(onNtpSync);
  configTime(0, 0, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
}

void TimeKeeper::update(uint32_t nowMs) {
  if (rtcState_ == RtcState::Absent) {
    if (nowMs - lastRtcProbeMs_ < kRtcProbeMs) return;  // la escritura pendiente espera al módulo
    lastRtcProbeMs_ = nowMs;
    if (!rtc_.present()) return;
    LOGI("rtc", "DS3231 detectado");
    const Source s = source_;
    if (s == Source::Ntp || s == Source::Browser) {
      rtcWritePending_ = true;  // ya hay hora buena: se pone en hora con ella
    } else if (!loadFromRtc("modulo detectado", nowMs) && s == Source::Retained) {
      rtcWritePending_ = true;
    }
  }

  if (rtcWritePending_.exchange(false)) writeToRtc();

  // Mientras el DS3231 (o la hora retenida) sea la única fuente, se corrige con
  // él cada hora: su cristal compensado deriva mucho menos que el del ESP32.
  const Source s = source_;
  if ((s == Source::Rtc || s == Source::Retained) && rtcState_ == RtcState::Ok &&
      nowMs - lastRtcLoadMs_ >= kRtcResyncMs) {
    loadFromRtc("correccion horaria", nowMs);
  }
}

bool TimeKeeper::loadFromRtc(const char *why, uint32_t nowMs) {
  int64_t epoch = 0;
  const RtcState before = rtcState_;
  switch (rtc_.read(epoch)) {
    case Ds3231::ReadResult::Ok:
      if (epoch >= kMinValidEpoch) break;
      // Fecha anterior a 2025: el módulo no se puso en hora nunca.
      [[fallthrough]];
    case Ds3231::ReadResult::Stopped:
      rtcState_ = RtcState::Stopped;
      if (before != RtcState::Stopped) {
        LOGW("rtc", "DS3231 sin hora valida (oscilador parado: pila agotada o modulo nuevo); "
                    "se pondra en hora con la proxima sincronizacion");
      }
      return false;
    case Ds3231::ReadResult::Absent:
    default:
      rtcState_ = RtcState::Absent;
      LOGW("rtc", "DS3231 no responde");
      return false;
  }
  // NTP o el navegador pueden haber llegado mientras se leía el bus: no se pisan.
  const Source s = source_;
  if (s == Source::Ntp || s == Source::Browser) {
    rtcState_ = RtcState::Ok;
    return false;
  }
  timeval tv{};
  tv.tv_sec = static_cast<time_t>(epoch);
  settimeofday(&tv, nullptr);
  rtcState_ = RtcState::Ok;
  lastRtcLoadMs_ = nowMs;
  if (source_.exchange(Source::Rtc) != Source::Rtc) LOGI("hora", "Tomada del DS3231 (%s)", why);
  return true;
}

void TimeKeeper::writeToRtc() {
  const time_t utc = time(nullptr);
  if (utc < kMinValidEpoch) return;
  if (rtc_.write(utc)) {
    if (rtcState_.exchange(RtcState::Ok) != RtcState::Ok) LOGI("rtc", "DS3231 puesto en hora");
    LOGD("rtc", "DS3231 actualizado (hora de %s)", sourceName(source_));
    return;
  }
  LOGW("rtc", "no se pudo escribir en el DS3231");
  if (!rtc_.present()) {
    rtcState_ = RtcState::Absent;
    rtcWritePending_ = true;  // se reintenta cuando vuelva a aparecer
  }
}

void TimeKeeper::onNtpSync(struct timeval *) {
  // Se ejecuta en la tarea de red: solo se tocan atómicos.
  if (instance_ == nullptr) return;
  const bool first = !instance_->everNtp_.exchange(true);
  instance_->lastNtpSyncMs_ = millis();
  instance_->source_ = Source::Ntp;
  instance_->rtcWritePending_ = true;  // loop() lo escribirá en el DS3231
  if (first) LOGI("hora", "Sincronizada por NTP");
}

bool TimeKeeper::submitBrowserTime(int64_t epochMs) {
  if (everNtp_ && millis() - lastNtpSyncMs_ < kNtpTrustMs) return false;
  if (epochMs / 1000 < kMinValidEpoch) return false;
  timeval tv{};
  tv.tv_sec = static_cast<time_t>(epochMs / 1000);
  tv.tv_usec = static_cast<suseconds_t>((epochMs % 1000) * 1000);
  settimeofday(&tv, nullptr);
  rtcWritePending_ = true;  // loop() lo escribirá en el DS3231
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
    case Source::Rtc: return "rtc";
    case Source::Retained: return "retained";
    case Source::None:
    default: return "none";
  }
}

const char *TimeKeeper::rtcStateName(RtcState state) {
  switch (state) {
    case RtcState::Ok: return "ok";
    case RtcState::Stopped: return "stopped";
    case RtcState::Absent:
    default: return "absent";
  }
}
