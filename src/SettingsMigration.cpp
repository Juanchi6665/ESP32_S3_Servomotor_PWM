#include "SettingsMigration.h"

#include <algorithm>
#include <cstddef>
#include <cstring>

namespace settings_migration {

// Red de seguridad: mientras el formato sea v11, Settings debe tener EXACTAMENTE
// la disposición de SettingsV11 (lo que hay guardado en las placas). Si esto
// falla al compilar, cambiaste Settings: sube kSettingsFormatVersion y sigue los
// pasos de SettingsMigration.h para no borrar la configuración del usuario.
#define SERVO_SAME(T, Old, f) (offsetof(T, f) == offsetof(Old, f))
static_assert(kSettingsFormatVersion != 11 ||
                  (sizeof(Settings) == sizeof(SettingsV11) && SERVO_SAME(Settings, SettingsV11, servoRange) &&
                   SERVO_SAME(Settings, SettingsV11, minPulseUs) &&
                   SERVO_SAME(Settings, SettingsV11, maxPulseUs) &&
                   SERVO_SAME(Settings, SettingsV11, openAngle) &&
                   SERVO_SAME(Settings, SettingsV11, closedAngle) &&
                   SERVO_SAME(Settings, SettingsV11, scheduleEnabled) &&
                   SERVO_SAME(Settings, SettingsV11, openMinute) &&
                   SERVO_SAME(Settings, SettingsV11, closeMinute) &&
                   SERVO_SAME(Settings, SettingsV11, openDays) && SERVO_SAME(Settings, SettingsV11, closeDays) &&
                   SERVO_SAME(Settings, SettingsV11, tzOffsetMin) &&
                   SERVO_SAME(Settings, SettingsV11, holidayCount) &&
                   SERVO_SAME(Settings, SettingsV11, holidays) &&
                   SERVO_SAME(Settings, SettingsV11, actuators) && SERVO_SAME(Settings, SettingsV11, inputs) &&
                   SERVO_SAME(Settings, SettingsV11, closeSensorEnabled) &&
                   SERVO_SAME(Settings, SettingsV11, pairOutput) &&
                   SERVO_SAME(Settings, SettingsV11, led) && SERVO_SAME(Settings, SettingsV11, closeSensorOpenLow) &&
                   SERVO_SAME(Settings, SettingsV11, pairReverse) && sizeof(ReverseMode) == 1 &&
                   sizeof(LedSettings) == sizeof(LedV9) &&
                   SERVO_SAME(LedSettings, LedV9, nightStartMin) && SERVO_SAME(LedSettings, LedV9, nightEndMin) &&
                   SERVO_SAME(LedSettings, LedV9, brightnessPct) && SERVO_SAME(LedSettings, LedV9, nightOff) &&
                   sizeof(PairOutputSettings) == sizeof(PairOutputV6) &&
                   SERVO_SAME(PairOutputSettings, PairOutputV6, pwmFrequencyHz) &&
                   SERVO_SAME(PairOutputSettings, PairOutputV6, openTenths) &&
                   SERVO_SAME(PairOutputSettings, PairOutputV6, closeTenths) &&
                   SERVO_SAME(PairOutputSettings, PairOutputV6, pwmRampMs) &&
                   SERVO_SAME(PairOutputSettings, PairOutputV6, kind) &&
                   SERVO_SAME(PairOutputSettings, PairOutputV6, sameTime) &&
                   SERVO_SAME(PairOutputSettings, PairOutputV6, pwmDutyPercent) && sizeof(OutputKind) == 1 &&
                   sizeof(ActuatorSettings) == sizeof(ActuatorV3) &&
                   SERVO_SAME(ActuatorSettings, ActuatorV3, enabled) &&
                   SERVO_SAME(ActuatorSettings, ActuatorV3, scheduled) &&
                   SERVO_SAME(ActuatorSettings, ActuatorV3, activeLow) &&
                   sizeof(InputSettings) == sizeof(InputV8) &&
                   SERVO_SAME(InputSettings, InputV8, holidaysOnly) &&
                   SERVO_SAME(InputSettings, InputV8, bindings) &&
                   SERVO_SAME(InputSettings, InputV8, enabled) &&
                   SERVO_SAME(InputSettings, InputV8, activeLow) && sizeof(InputBinding) == sizeof(BindingV3) &&
                   sizeof(ActuatorCommand) == 1 && sizeof(InputMode) == 1),
              "Settings cambio: sube kSettingsFormatVersion y sigue SettingsMigration.h");
#undef SERVO_SAME

namespace {
// Desplaza cada día marcado al día siguiente (sábado -> domingo).
uint8_t nextDays(uint8_t days) { return static_cast<uint8_t>(((days << 1) | (days >> 6)) & 0x7F); }

// Campos comunes del servo, horario y fechas (v2, v3 y v4 tenían un único `days`).
template <class Old>
void copyCommon(const Old &old, Settings &s) {
  s.servoRange = old.servoRange;
  s.minPulseUs = old.minPulseUs;
  s.maxPulseUs = old.maxPulseUs;
  s.openAngle = old.openAngle;
  s.closedAngle = old.closedAngle;
  s.scheduleEnabled = old.scheduleEnabled;
  s.openMinute = old.openMinute;
  s.closeMinute = old.closeMinute;
  // Antes había un solo juego de días (los de apertura) y, en horario nocturno
  // (cierre antes que apertura), el cierre se hacía a la mañana siguiente. Con
  // días de cierre propios, eso es: cierre = el día siguiente a cada apertura.
  s.openDays = old.days;
  s.closeDays = old.closeMinute < old.openMinute ? nextDays(old.days) : old.days;
  s.tzOffsetMin = old.tzOffsetMin;
  const size_t count = std::min<size_t>(old.holidayCount, Settings::kMaxHolidays);
  std::copy(old.holidays, old.holidays + count, s.holidays);
  s.holidayCount = static_cast<uint8_t>(count);
}

InputBinding toBinding(const BindingV3 &b) {
  InputBinding out;
  out.action = static_cast<ActuatorCommand>(b.action);  // normalizeSettings valida el rango
  out.mode = static_cast<InputMode>(b.mode);
  return out;
}

Settings fromV2(const SettingsV2 &old) {
  Settings s;  // lo que no exista en v2 queda con su valor por defecto
  copyCommon(old, s);
  // La "alarma" (GPIO4) pasa a ser la Entrada 1 asociada al servo con el mismo
  // comportamiento (ALTO cierra, BAJO abre). Los relés empiezan deshabilitados
  // y el sensor de cierre, deshabilitado (valores por defecto).
  s.inputs[0].bindings[static_cast<size_t>(ActuatorId::Servo)] = {ActuatorCommand::Close,
                                                                   InputMode::WithReturn};
  s.inputs[0].bindings[static_cast<size_t>(ActuatorId::Relay1)] = {};  // v2 no tenía el par
  s.inputs[0].holidaysOnly = !old.alarmOnNormalDays;
  return s;
}

Settings fromV3(const SettingsV3 &old) {
  Settings s;
  copyCommon(old, s);
  for (size_t i = 0; i < kActuatorCount; ++i) {
    ActuatorSettings &a = s.actuators[i];
    memcpy(a.name, old.actuators[i].name, sizeof(a.name));
    a.name[sizeof(a.name) - 1] = '\0';
    a.enabled = old.actuators[i].enabled;
    a.scheduled = old.actuators[i].scheduled;
    a.activeLow = old.actuators[i].activeLow;
  }
  // v3 tenía 4 entradas (GPIO 4, 5, 6, 7). GPIO5 pasa a ser el sensor de cierre:
  // la entrada 2 se descarta y la 3 y la 4 pasan a ser la 2 y la 3. De cada
  // asociación se conservan las del servo y del relé 1 (ahora el par de relés).
  const size_t kept[kInputCount] = {0, 2, 3};
  for (size_t i = 0; i < kInputCount; ++i) {
    const InputV3 &in = old.inputs[kept[i]];
    InputSettings &out = s.inputs[i];
    memcpy(out.name, in.name, sizeof(out.name));
    out.name[sizeof(out.name) - 1] = '\0';
    out.holidaysOnly = in.holidaysOnly;
    for (size_t a = 0; a < kCommandableCount; ++a) out.bindings[a] = toBinding(in.bindings[a]);
  }
  s.closeSensorEnabled = false;  // nuevo: deshabilitado hasta que se cablee
  return s;
}

// Actuadores, entradas y sensor de cierre: misma forma en v4..v7 (lo común).
template <class Old>
void copyIo(const Old &old, Settings &s) {
  for (size_t i = 0; i < kActuatorCount; ++i) {
    ActuatorSettings &a = s.actuators[i];
    memcpy(a.name, old.actuators[i].name, sizeof(a.name));
    a.name[sizeof(a.name) - 1] = '\0';
    a.enabled = old.actuators[i].enabled;
    a.scheduled = old.actuators[i].scheduled;
    a.activeLow = old.actuators[i].activeLow;
  }
  for (size_t i = 0; i < kInputCount; ++i) {
    InputSettings &out = s.inputs[i];
    memcpy(out.name, old.inputs[i].name, sizeof(out.name));
    out.name[sizeof(out.name) - 1] = '\0';
    out.holidaysOnly = old.inputs[i].holidaysOnly;
    for (size_t a = 0; a < kCommandableCount; ++a) out.bindings[a] = toBinding(old.inputs[i].bindings[a]);
  }
  s.closeSensorEnabled = old.closeSensorEnabled;
}

Settings fromV4(const SettingsV4 &old) {
  Settings s;
  copyCommon(old, s);
  copyIo(old, s);
  return s;
}

// v5 y v6 comparten todo lo de v5 (días separados); v6 añade pairOutput.
template <class Old>
Settings fromV5Layout(const Old &old) {
  Settings s;  // lo que no exista en `old` queda con su valor por defecto
  s.servoRange = old.servoRange;
  s.minPulseUs = old.minPulseUs;
  s.maxPulseUs = old.maxPulseUs;
  s.openAngle = old.openAngle;
  s.closedAngle = old.closedAngle;
  s.scheduleEnabled = old.scheduleEnabled;
  s.openMinute = old.openMinute;
  s.closeMinute = old.closeMinute;
  s.openDays = old.openDays;
  s.closeDays = old.closeDays;
  s.tzOffsetMin = old.tzOffsetMin;
  const size_t count = std::min<size_t>(old.holidayCount, Settings::kMaxHolidays);
  std::copy(old.holidays, old.holidays + count, s.holidays);
  s.holidayCount = static_cast<uint8_t>(count);
  copyIo(old, s);  // entradas.enabled (nuevo en v7): habilitadas
  return s;
}

Settings fromV5(const SettingsV5 &old) { return fromV5Layout(old); }  // pairOutput por defecto

// v6 y v7: lo de v5 + pairOutput (v7 añade además entradas.enabled).
template <class Old>
Settings fromV6Layout(const Old &old) {
  Settings s = fromV5Layout(old);
  PairOutputSettings &p = s.pairOutput;
  p.pwmFrequencyHz = old.pairOutput.pwmFrequencyHz;
  p.openTenths = old.pairOutput.openTenths;
  p.closeTenths = old.pairOutput.closeTenths;
  p.pwmRampMs = old.pairOutput.pwmRampMs;
  p.kind = static_cast<OutputKind>(old.pairOutput.kind);  // normalizeSettings valida el rango
  p.sameTime = old.pairOutput.sameTime;
  p.pwmDutyPercent = old.pairOutput.pwmDutyPercent;
  return s;
}

Settings fromV6(const SettingsV6 &old) { return fromV6Layout(old); }  // entradas habilitadas

// v7 y v8: lo de v6 + entradas.enabled (v8 añade además entradas.activeLow).
template <class Old>
Settings fromV7Layout(const Old &old) {
  Settings s = fromV6Layout(old);
  for (size_t i = 0; i < kInputCount; ++i) s.inputs[i].enabled = old.inputs[i].enabled;
  return s;
}

// activeLow (nuevo en v8) queda en false: activas en ALTO, como funcionaban antes.
Settings fromV7(const SettingsV7 &old) { return fromV7Layout(old); }

// v8 y v9: lo de v7 + entradas.activeLow (v9 añade además el LED).
template <class Old>
Settings fromV8Layout(const Old &old) {
  Settings s = fromV7Layout(old);
  for (size_t i = 0; i < kInputCount; ++i) s.inputs[i].activeLow = old.inputs[i].activeLow;
  return s;
}

// El LED (nuevo en v9) queda con sus valores por defecto (5 %, sin modo noche).
Settings fromV8(const SettingsV8 &old) { return fromV8Layout(old); }

// v9 y v10: lo de v8 + el LED (v10 añade además la polaridad del sensor).
template <class Old>
Settings fromV9Layout(const Old &old) {
  Settings s = fromV8Layout(old);
  s.led.nightStartMin = old.led.nightStartMin;
  s.led.nightEndMin = old.led.nightEndMin;
  s.led.brightnessPct = old.led.brightnessPct;
  s.led.nightOff = old.led.nightOff;
  return s;
}

// Polaridad del sensor (nueva en v10): por defecto, puerta cerrada con el pin en
// BAJO, que es como funcionaba antes.
Settings fromV9(const SettingsV9 &old) { return fromV9Layout(old); }

// Orden contraria del par (nueva en v11): queda en «Esperar», el valor de fábrica.
Settings fromV10(const SettingsV10 &old) {
  Settings s = fromV9Layout(old);
  s.closeSensorOpenLow = old.closeSensorOpenLow;
  return s;
}
}  // namespace

bool migrate(uint16_t version, const uint8_t *blob, size_t size, Settings &out) {
  switch (version) {
    case 2: {
      if (size != sizeof(SettingsV2)) return false;
      SettingsV2 old;
      memcpy(&old, blob, sizeof(old));
      out = fromV2(old);
      return true;
    }
    case 3: {
      if (size != sizeof(SettingsV3)) return false;
      SettingsV3 old;
      memcpy(&old, blob, sizeof(old));
      out = fromV3(old);
      return true;
    }
    case 4: {
      if (size != sizeof(SettingsV4)) return false;
      SettingsV4 old;
      memcpy(&old, blob, sizeof(old));
      out = fromV4(old);
      return true;
    }
    case 5: {
      if (size != sizeof(SettingsV5)) return false;
      SettingsV5 old;
      memcpy(&old, blob, sizeof(old));
      out = fromV5(old);
      return true;
    }
    case 6: {
      if (size != sizeof(SettingsV6)) return false;
      SettingsV6 old;
      memcpy(&old, blob, sizeof(old));
      out = fromV6(old);
      return true;
    }
    case 7: {
      if (size != sizeof(SettingsV7)) return false;
      SettingsV7 old;
      memcpy(&old, blob, sizeof(old));
      out = fromV7(old);
      return true;
    }
    case 8: {
      if (size != sizeof(SettingsV8)) return false;
      SettingsV8 old;
      memcpy(&old, blob, sizeof(old));
      out = fromV8(old);
      return true;
    }
    case 9: {
      if (size != sizeof(SettingsV9)) return false;
      SettingsV9 old;
      memcpy(&old, blob, sizeof(old));
      out = fromV9(old);
      return true;
    }
    case 10: {
      if (size != sizeof(SettingsV10)) return false;
      SettingsV10 old;
      memcpy(&old, blob, sizeof(old));
      out = fromV10(old);
      return true;
    }
    default:  // v1 y desconocidas: no se pueden convertir
      return false;
  }
}

}  // namespace settings_migration
