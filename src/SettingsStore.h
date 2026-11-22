#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <mutex>

#include "Settings.h"

// Acceso thread-safe a la configuración (la lee loop() y la escribe la web) y
// su guardado en NVS (sobrevive a reinicios). La struct y su validación están
// en Settings.h (código puro, probado en el PC).
class SettingsStore {
 public:
  static constexpr char kNvsNamespace[] = "servo-cfg";  // lo borra FactoryReset (All)

  void begin();
  Settings get() const;
  bool save(const Settings &settings);  // guarda en NVS y actualiza la copia en RAM

 private:
  // Para cambiar Settings sin perder la configuración del usuario, ver
  // SettingsMigration.h (v1 no se migra; v2 sí).
  static constexpr uint16_t kFormatVersion = kSettingsFormatVersion;
  static constexpr size_t kMaxBlobBytes = 512;  // mayor blob antiguo que se intenta migrar

  bool writeLocked(const Settings &settings);  // con mutex_ ya tomado

  mutable std::mutex mutex_;
  Preferences prefs_;
  Settings settings_;
};
