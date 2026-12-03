#pragma once

#include <cstddef>
#include <cstdint>

#include "Settings.h"

// Migración de la configuración guardada entre versiones de formato.
//
// En NVS se guarda la copia en bruto de `Settings` (un "blob"), así que el
// formato depende de los campos, de su tipo y de su orden. Si cambia Settings,
// el blob de las placas ya instaladas deja de encajar.
//
// Para cambiar Settings SIN perder la configuración del usuario:
//   1. Sube kSettingsFormatVersion (p. ej. de 8 a 9).
//   2. Cambia Settings (los campos nuevos con su valor por defecto).
//   3. Añade en migrate() el `case 8:` que convierte SettingsV8 -> Settings
//      (y revisa fromV2..fromV7: lo que no exista en el formato viejo queda por defecto).
//   4. Congela aquí la struct NUEVA como SettingsV9 y apunta a ella el
//      static_assert de SettingsMigration.cpp.
// Ese static_assert impide compilar si Settings cambia de tamaño o de orden sin
// subir la versión.
namespace settings_migration {

// Formato v2 (antes de los relés y las entradas). NO TOCAR.
struct SettingsV2 {
  uint16_t servoRange;
  uint16_t minPulseUs;
  uint16_t maxPulseUs;
  uint16_t openAngle;
  uint16_t closedAngle;
  bool scheduleEnabled;
  uint16_t openMinute;
  uint16_t closeMinute;
  uint8_t days;
  bool alarmOnNormalDays;
  int16_t tzOffsetMin;
  uint8_t holidayCount;
  uint32_t holidays[40];
};

// Piezas comunes a v3 y v4. NO TOCAR.
struct ActuatorV3 {
  char name[25];
  bool enabled;
  bool scheduled;
  bool activeLow;
};
struct BindingV3 {
  uint8_t action;
  uint8_t mode;
};

// Formato v3: servo + 2 relés independientes y 4 entradas (asociables a los 3). NO TOCAR.
struct InputV3 {
  char name[25];
  bool holidaysOnly;
  BindingV3 bindings[3];
};
struct SettingsV3 {
  uint16_t servoRange;
  uint16_t minPulseUs;
  uint16_t maxPulseUs;
  uint16_t openAngle;
  uint16_t closedAngle;
  bool scheduleEnabled;
  uint16_t openMinute;
  uint16_t closeMinute;
  uint8_t days;
  int16_t tzOffsetMin;
  uint8_t holidayCount;
  uint32_t holidays[40];
  ActuatorV3 actuators[3];
  InputV3 inputs[4];
};

// Formato v4: par de relés, 3 entradas (asociables al servo y al par)
// y sensor de cierre. NO TOCAR.
struct InputV4 {
  char name[25];
  bool holidaysOnly;
  BindingV3 bindings[2];
};
struct SettingsV4 {
  uint16_t servoRange;
  uint16_t minPulseUs;
  uint16_t maxPulseUs;
  uint16_t openAngle;
  uint16_t closedAngle;
  bool scheduleEnabled;
  uint16_t openMinute;
  uint16_t closeMinute;
  uint8_t days;
  int16_t tzOffsetMin;
  uint8_t holidayCount;
  uint32_t holidays[40];
  ActuatorV3 actuators[3];
  InputV4 inputs[3];
  bool closeSensorEnabled;
};

// Formato v5: días de apertura y de cierre por separado. NO TOCAR.
struct SettingsV5 {
  uint16_t servoRange;
  uint16_t minPulseUs;
  uint16_t maxPulseUs;
  uint16_t openAngle;
  uint16_t closedAngle;
  bool scheduleEnabled;
  uint16_t openMinute;
  uint16_t closeMinute;
  uint8_t openDays;
  uint8_t closeDays;
  int16_t tzOffsetMin;
  uint8_t holidayCount;
  uint32_t holidays[40];
  ActuatorV3 actuators[3];
  InputV4 inputs[3];
  bool closeSensorEnabled;
};

// Formato v6: v5 + el par de salidas por pulsos (relé o PWM). NO TOCAR.
struct PairOutputV6 {
  uint32_t pwmFrequencyHz;
  uint16_t openTenths;
  uint16_t closeTenths;
  uint16_t pwmRampMs;
  uint8_t kind;
  bool sameTime;
  uint8_t pwmDutyPercent;
};
struct SettingsV6 {
  uint16_t servoRange;
  uint16_t minPulseUs;
  uint16_t maxPulseUs;
  uint16_t openAngle;
  uint16_t closedAngle;
  bool scheduleEnabled;
  uint16_t openMinute;
  uint16_t closeMinute;
  uint8_t openDays;
  uint8_t closeDays;
  int16_t tzOffsetMin;
  uint8_t holidayCount;
  uint32_t holidays[40];
  ActuatorV3 actuators[3];
  InputV4 inputs[3];
  bool closeSensorEnabled;
  PairOutputV6 pairOutput;
};

// Formato v7: v6 + cada entrada con "habilitada". NO TOCAR.
struct InputV7 {
  char name[25];
  bool holidaysOnly;
  BindingV3 bindings[2];
  bool enabled;
};
struct SettingsV7 {
  uint16_t servoRange;
  uint16_t minPulseUs;
  uint16_t maxPulseUs;
  uint16_t openAngle;
  uint16_t closedAngle;
  bool scheduleEnabled;
  uint16_t openMinute;
  uint16_t closeMinute;
  uint8_t openDays;
  uint8_t closeDays;
  int16_t tzOffsetMin;
  uint8_t holidayCount;
  uint32_t holidays[40];
  ActuatorV3 actuators[3];
  InputV7 inputs[3];
  bool closeSensorEnabled;
  PairOutputV6 pairOutput;
};

// Formato v8 (vigente): v7 + nivel activo de cada entrada. NO TOCAR: describe lo
// que hay guardado en las placas con v8.
struct InputV8 {
  char name[25];
  bool holidaysOnly;
  BindingV3 bindings[2];
  bool enabled;
  bool activeLow;
};
struct SettingsV8 {
  uint16_t servoRange;
  uint16_t minPulseUs;
  uint16_t maxPulseUs;
  uint16_t openAngle;
  uint16_t closedAngle;
  bool scheduleEnabled;
  uint16_t openMinute;
  uint16_t closeMinute;
  uint8_t openDays;
  uint8_t closeDays;
  int16_t tzOffsetMin;
  uint8_t holidayCount;
  uint32_t holidays[40];
  ActuatorV3 actuators[3];
  InputV8 inputs[3];
  bool closeSensorEnabled;
  PairOutputV6 pairOutput;
};

// Convierte un blob guardado con el formato `version` a la Settings actual.
// false si esa versión no se sabe migrar (entonces se usan valores por defecto).
// El resultado debe pasar después por normalizeSettings().
bool migrate(uint16_t version, const uint8_t *blob, size_t size, Settings &out);

}  // namespace settings_migration
