#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <mutex>

// Configuración editable desde la web y guardada en NVS (sobrevive a reinicios).
struct Settings {
  static constexpr size_t kMaxHolidays = 40;
  static constexpr uint16_t kMinPulseLimitUs = 500;   // límites seguros de la
  static constexpr uint16_t kMaxPulseLimitUs = 2500;  // calibración avanzada

  // Tipo de servo: recorrido en grados (45, 90, 180 o 360) y sus pulsos.
  uint16_t servoRange = 360;
  uint16_t minPulseUs = 500;
  uint16_t maxPulseUs = 2500;

  uint16_t openAngle = 90;   // ángulo de "abierto"
  uint16_t closedAngle = 0;  // ángulo de "cerrado"

  bool scheduleEnabled = false;
  uint16_t openMinute = 8 * 60;    // minutos desde medianoche (hora local)
  uint16_t closeMinute = 20 * 60;
  uint8_t days = 0b0111110;        // bit 0 = domingo ... bit 6 = sábado (por defecto L-V)

  // false: la alarma (GPIO) solo abre/cierra en fechas anuladas.
  // true:  también en días normales.
  bool alarmOnNormalDays = false;

  int16_t tzOffsetMin = -180;  // zona horaria (min respecto a UTC); la ajusta el navegador

  // Fechas anuladas (sin apertura automática), como AAAAMMDD, ordenadas.
  uint8_t holidayCount = 0;
  uint32_t holidays[kMaxHolidays] = {};

  bool isHoliday(uint32_t yyyymmdd) const;
};

bool isSupportedServoRange(uint16_t range);  // 45, 90, 180 o 360
// Pulsos habituales de cada tipo (punto de partida; cada modelo puede variar).
void typicalServoPulses(uint16_t range, uint16_t &minPulseUs, uint16_t &maxPulseUs);

// Valida y normaliza (ordena y quita duplicados de las fechas). Si `todayYmd`
// no es 0, descarta las fechas ya pasadas. Devuelve nullptr o un mensaje de error.
const char *normalizeSettings(Settings &settings, uint32_t todayYmd);

// Acceso thread-safe a la configuración (la lee loop() y la escribe la web).
class SettingsStore {
 public:
  void begin();
  Settings get() const;
  bool save(const Settings &settings);  // guarda en NVS y actualiza la copia en RAM

 private:
  // v2 añade el tipo de servo. Una configuración v1 guardada se ignora
  // (se vuelve a los valores por defecto) porque su formato es distinto.
  static constexpr uint16_t kFormatVersion = 2;

  mutable std::mutex mutex_;
  Preferences prefs_;
  Settings settings_;
};

bool isValidDate(uint32_t yyyymmdd);
