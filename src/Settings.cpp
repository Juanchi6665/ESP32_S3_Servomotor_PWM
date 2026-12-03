#include "Settings.h"

#include <algorithm>

bool Settings::isHoliday(uint32_t yyyymmdd) const {
  return std::binary_search(holidays, holidays + holidayCount, yyyymmdd);
}

bool isValidDate(uint32_t yyyymmdd) {
  const uint32_t year = yyyymmdd / 10000;
  const uint32_t month = (yyyymmdd / 100) % 100;
  const uint32_t day = yyyymmdd % 100;
  if (year < 2024 || year > 2099 || month < 1 || month > 12 || day < 1) return false;
  static const uint8_t kDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
  const uint32_t maxDay = kDays[month - 1] + ((month == 2 && leap) ? 1 : 0);
  return day <= maxDay;
}

bool isSupportedServoRange(uint16_t range) {
  return range == 45 || range == 90 || range == 180 || range == 360;
}

bool isValidIoName(const char *name, size_t size) {
  size_t len = 0;
  while (len < size && name[len] != '\0') {
    const unsigned char c = static_cast<unsigned char>(name[len]);
    if (c < 0x20 || c == 0x7F) return false;  // nada de controles (saltos de línea, etc.)
    ++len;
  }
  return len > 0 && len < size;  // no vacío y con su '\0' dentro
}

namespace {
const char *validateIo(const Settings &s) {
  for (const ActuatorSettings &a : s.actuators) {
    if (!isValidIoName(a.name, sizeof(a.name))) return "nombre de actuador no válido";
  }
  for (const InputSettings &in : s.inputs) {
    if (!isValidIoName(in.name, sizeof(in.name))) return "nombre de entrada no válido";
    for (const InputBinding &b : in.bindings) {
      // Los enum vienen de la web o de la flash: se comprueba su valor numérico.
      if (static_cast<uint8_t>(b.action) > static_cast<uint8_t>(ActuatorCommand::Close) ||
          static_cast<uint8_t>(b.mode) > static_cast<uint8_t>(InputMode::HighOnly)) {
        return "asociación de entrada no válida";
      }
    }
  }
  return nullptr;
}

const char *validatePairOutput(const PairOutputSettings &p) {
  using P = PairOutputSettings;
  if (static_cast<uint8_t>(p.kind) > static_cast<uint8_t>(OutputKind::Pwm)) return "tipo de salida no válido";
  if (p.openTenths < P::kMinTenths || p.openTenths > P::kMaxTenths || p.closeTenths < P::kMinTenths ||
      p.closeTenths > P::kMaxTenths) {
    return "tiempo de pulso fuera de 0,1-600 s";
  }
  // Los parámetros del PWM solo se exigen en modo PWM: así cambiar a relé no
  // obliga a corregir una rampa que ya no se usa.
  if (p.kind != OutputKind::Pwm) return nullptr;
  if (p.pwmFrequencyHz < P::kMinPwmHz || p.pwmFrequencyHz > P::kMaxPwmHz) {
    return "frecuencia PWM fuera de 100-40000 Hz";
  }
  if (p.pwmDutyPercent < 1 || p.pwmDutyPercent > 100) return "ciclo útil fuera de 1-100 %";
  if (p.pwmRampMs > P::kMaxRampMs) return "rampa fuera de 0-10000 ms";
  // La rampa sube al empezar y baja al terminar, dentro del pulso: caben las dos.
  const uint32_t shortestMs = 100u * std::min(p.openTenths, p.closePulseTenths());
  if (2u * p.pwmRampMs > shortestMs) return "la rampa (subida + bajada) no cabe en el pulso";
  return nullptr;
}
}  // namespace

const char *validateLed(const LedSettings &led) {
  if (led.brightnessPct > LedSettings::kMaxBrightness) return "brillo del LED no válido";
  if (led.nightStartMin >= LedSettings::kMinutesPerDay || led.nightEndMin >= LedSettings::kMinutesPerDay) {
    return "hora del modo noche no válida";
  }
  if (led.nightOff && led.nightStartMin == led.nightEndMin) {
    return "el modo noche necesita horas de inicio y de fin distintas";
  }
  return nullptr;
}

const char *normalizeSettings(Settings &s, uint32_t todayYmd) {
  // Mensajes fijos: la web los muestra tal cual.
  if (!isSupportedServoRange(s.servoRange)) return "tipo de servo no válido";
  if (s.minPulseUs < Settings::kMinPulseLimitUs || s.maxPulseUs > Settings::kMaxPulseLimitUs) {
    return "pulsos fuera de 500-2500 µs";
  }
  if (s.maxPulseUs < s.minPulseUs + 200) return "el pulso máximo debe superar al mínimo en 200 µs o más";
  if (s.openAngle > s.servoRange || s.closedAngle > s.servoRange) {
    return "ángulo fuera del recorrido del servo";
  }
  if (s.openAngle == s.closedAngle) return "abierto y cerrado no pueden ser el mismo ángulo";
  if (s.openMinute >= 24 * 60 || s.closeMinute >= 24 * 60) return "hora no válida";
  if (s.openMinute == s.closeMinute) return "apertura y cierre no pueden ser a la misma hora";
  if (s.openDays > 0x7F || s.closeDays > 0x7F) return "días no válidos";
  if (s.tzOffsetMin < -12 * 60 || s.tzOffsetMin > 14 * 60) return "zona horaria no válida";
  if (s.holidayCount > Settings::kMaxHolidays) return "demasiadas fechas anuladas";
  if (const char *error = validateIo(s)) return error;
  if (const char *error = validatePairOutput(s.pairOutput)) return error;
  if (const char *error = validateLed(s.led)) return error;
  if (static_cast<uint8_t>(s.pairReverse) >= kReverseModeCount) return "modo de orden contraria no válido";

  for (size_t i = 0; i < s.holidayCount; ++i) {
    if (!isValidDate(s.holidays[i])) return "fecha no válida";
  }
  std::sort(s.holidays, s.holidays + s.holidayCount);
  uint32_t *end = std::unique(s.holidays, s.holidays + s.holidayCount);
  if (todayYmd != 0) {
    end = std::remove_if(s.holidays, end, [todayYmd](uint32_t d) { return d < todayYmd; });
  }
  s.holidayCount = static_cast<uint8_t>(end - s.holidays);
  std::fill(end, s.holidays + Settings::kMaxHolidays, 0);
  return nullptr;
}
