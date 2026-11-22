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
//   1. Sube SettingsStore::kFormatVersion (p. ej. a 3).
//   2. Cambia Settings (los campos nuevos con su valor por defecto).
//   3. migrate() ya sabe convertir v2 (fromV2 copia campo a campo; lo que no
//      exista en v2 queda con su valor por defecto). Si quitas o renombras un
//      campo, ajusta fromV2.
//   4. Antes del SIGUIENTE cambio, copia aquí la struct vigente como SettingsV3
//      y añade su `case 3`.
// Un static_assert en SettingsStore::begin() impide compilar si Settings cambia
// de tamaño o de orden sin subir la versión.
namespace settings_migration {

// Formato v2, tal cual está guardado en las placas. NO TOCAR.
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

// Convierte un blob guardado con el formato `version` a la Settings actual.
// false si esa versión no se sabe migrar (entonces se usan valores por defecto).
// El resultado debe pasar después por normalizeSettings().
bool migrate(uint16_t version, const uint8_t *blob, size_t size, Settings &out);

}  // namespace settings_migration
