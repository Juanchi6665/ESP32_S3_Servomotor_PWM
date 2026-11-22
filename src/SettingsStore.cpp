#include "SettingsStore.h"

#include <cstddef>

#include "Log.h"
#include "SettingsMigration.h"

namespace {
constexpr char kKeyVersion[] = "ver";
constexpr char kKeyBlob[] = "cfg";
}  // namespace

void SettingsStore::begin() {
  // Red de seguridad: mientras el formato sea v2, Settings debe tener EXACTAMENTE
  // la disposición de SettingsV2 (lo que hay guardado en las placas). Si esto
  // falla al compilar, cambiaste Settings: sube kFormatVersion y sigue los
  // pasos de SettingsMigration.h para no borrar la configuración del usuario.
  using settings_migration::SettingsV2;
#define SERVO_SAME_FIELD(f) (offsetof(Settings, f) == offsetof(SettingsV2, f))
  static_assert(kFormatVersion != 2 ||
                    (sizeof(Settings) == sizeof(SettingsV2) && SERVO_SAME_FIELD(servoRange) &&
                     SERVO_SAME_FIELD(minPulseUs) && SERVO_SAME_FIELD(maxPulseUs) &&
                     SERVO_SAME_FIELD(openAngle) && SERVO_SAME_FIELD(closedAngle) &&
                     SERVO_SAME_FIELD(scheduleEnabled) && SERVO_SAME_FIELD(openMinute) &&
                     SERVO_SAME_FIELD(closeMinute) && SERVO_SAME_FIELD(days) &&
                     SERVO_SAME_FIELD(alarmOnNormalDays) && SERVO_SAME_FIELD(tzOffsetMin) &&
                     SERVO_SAME_FIELD(holidayCount) && SERVO_SAME_FIELD(holidays)),
                "Settings cambio: sube kFormatVersion y sigue SettingsMigration.h");
#undef SERVO_SAME_FIELD

  std::lock_guard<std::mutex> lock(mutex_);
  prefs_.begin(kNvsNamespace, false);
  // isKey() primero: leer una clave inexistente imprime un error del framework.
  const uint16_t version = prefs_.isKey(kKeyVersion) ? prefs_.getUShort(kKeyVersion) : 0;
  const size_t size = prefs_.isKey(kKeyBlob) ? prefs_.getBytesLength(kKeyBlob) : 0;

  Settings loaded;
  bool ok = false;
  bool migrated = false;
  if (version == kFormatVersion && size == sizeof(Settings)) {
    ok = prefs_.getBytes(kKeyBlob, &loaded, sizeof(loaded)) == sizeof(loaded);
  } else if (version != 0 && size > 0 && size <= kMaxBlobBytes) {
    // Formato antiguo: se convierte en lugar de perder la configuración.
    uint8_t raw[kMaxBlobBytes];
    ok = prefs_.getBytes(kKeyBlob, raw, size) == size &&
         settings_migration::migrate(version, raw, size, loaded);
    migrated = ok;
  }

  if (ok && normalizeSettings(loaded, 0) == nullptr) {
    settings_ = loaded;
    if (migrated && writeLocked(loaded)) {
      LOGI("cfg", "Configuracion migrada de v%u a v%u", version, kFormatVersion);
    } else {
      LOGI("cfg", "Configuracion cargada");
    }
    return;
  }
  if (version != 0 && version != kFormatVersion) {
    LOGW("cfg", "Formato v%u no migrable: valores por defecto", version);
  } else {
    LOGI("cfg", "Sin configuracion guardada: valores por defecto");
  }
}

Settings SettingsStore::get() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return settings_;
}

bool SettingsStore::save(const Settings &settings) {
  std::lock_guard<std::mutex> lock(mutex_);
  return writeLocked(settings);
}

bool SettingsStore::writeLocked(const Settings &settings) {
  // Primero el bloque y después la versión: si se corta la luz en medio, la
  // versión vieja no encaja con el tamaño nuevo y se descarta (o se migra).
  const bool ok = prefs_.putBytes(kKeyBlob, &settings, sizeof(settings)) == sizeof(settings) &&
                  prefs_.putUShort(kKeyVersion, kFormatVersion) == sizeof(uint16_t);
  if (ok) settings_ = settings;
  return ok;
}
