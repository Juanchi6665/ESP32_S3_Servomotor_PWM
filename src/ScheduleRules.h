#pragma once

#include <cstdint>

#include "DoorState.h"
#include "Settings.h"

// Reglas del horario automático. Código puro (sin Arduino ni reloj): recibe la
// configuración y un instante en "minutos locales desde 1970", así que se
// prueba en el PC. Scheduler lo aplica en marcha.
//
//  - Días marcados = días en que ABRE. Abre a openMinute y cierra a closeMinute.
//  - Horario nocturno (cierre antes que apertura, p. ej. 20:00 -> 06:00): el
//    cierre pertenece a la apertura del día anterior, así que se hace aunque
//    ese día no esté marcado (viernes 20:00 abre -> sábado 06:00 cierra).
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

bool isMarkedDay(const Settings &s, int weekday);  // 0 = domingo
bool isOvernight(const Settings &s);               // cierre antes que apertura

// Qué toca hacer exactamente en este minuto.
Action actionAt(const Settings &s, int64_t localMinute);

// Próxima acción estrictamente posterior a `localMinuteNow` (busca hasta 8 días).
Next nextAction(const Settings &s, int64_t localMinuteNow);

}  // namespace schedule
