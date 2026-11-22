#pragma once

#include "Settings.h"

// Reglas de las entradas digitales. Código puro: se prueba en el PC.
//
// Cada entrada puede asociarse a cada actuador con una acción (Abrir/Cerrar) y
// un modo. Solo se actúa en el CAMBIO de nivel (así los botones de la web siguen
// funcionando aunque la entrada se quede en un nivel):
//   - pasa a ALTO: se hace la acción asociada;
//   - pasa a BAJO: con "WithReturn" se hace la contraria; con "HighOnly", nada.
namespace input_rules {

// Orden para un actuador cuando su entrada asociada cambia de nivel
// (`rose` = pasó a ALTO). None si no hay que hacer nada.
ActuatorCommand commandOnEdge(const InputBinding &binding, bool rose);

// ¿Puede actuar esta entrada ahora? Con "solo en fechas anuladas", únicamente
// si hay hora y hoy es fecha anulada.
bool isActive(const InputSettings &input, bool clockValid, bool todayIsHoliday);

}  // namespace input_rules
