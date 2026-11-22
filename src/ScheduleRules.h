#pragma once

#include <cstdint>

#include "DoorState.h"
#include "Settings.h"

// Reglas del horario automático. Código puro (sin Arduino ni reloj): recibe la
// configuración y un instante en "minutos locales desde 1970", así que se
// prueba en el PC. Scheduler lo aplica en marcha.
//
//  - Apertura: a openMinute los días marcados en openDays.
//  - Cierre: a closeMinute los días marcados en closeDays (independientes: p. ej.
//    intentar cerrar todos los días y abrir solo de lunes a viernes).
//  - Fecha anulada: no abre; el cierre sí se hace.
namespace schedule {

enum class Action : uint8_t {
  None,
  Open,
  Close,
  OpenSkipped,  // tocaba abrir, pero es una fecha anulada
};

struct Next {
  bool valid;
  DoorState action;     // Open o Closed
  int64_t localMinute;  // minutos locales desde 1970
};

bool isMarkedDay(uint8_t days, int weekday);  // 0 = domingo

// Qué toca hacer exactamente en este minuto.
Action actionAt(const Settings &s, int64_t localMinute);

// Próxima acción estrictamente posterior a `localMinuteNow` (busca hasta 8 días).
Next nextAction(const Settings &s, int64_t localMinuteNow);

}  // namespace schedule
