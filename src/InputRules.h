#pragma once

#include "Settings.h"

// Reglas de las entradas digitales. Código puro: se prueba en el PC.
//
// Cada entrada puede asociarse a cada actuador con una acción (Abrir/Cerrar) y
// un modo. Solo se actúa en el CAMBIO de nivel (así los botones de la web siguen
// funcionando aunque la entrada se quede en un nivel):
//   - se activa: se hace la acción asociada;
//   - se desactiva: con "WithReturn" se hace la contraria; con "HighOnly", nada.
// "Activa" = su nivel activo: ALTO por defecto, BAJO con InputSettings::activeLow.
namespace input_rules {

// ¿Está activa la entrada con este nivel del pin?
bool isActiveLevel(bool pinHigh, bool activeLow);

// Orden para un actuador cuando su entrada asociada cambia de nivel
// (`activated` = pasó a su nivel activo). None si no hay que hacer nada.
ActuatorCommand commandOnEdge(const InputBinding &binding, bool activated);

// ¿Puede actuar esta entrada ahora? Deshabilitada: nunca. Con "solo en fechas
// anuladas", únicamente si hay hora y hoy es fecha anulada.
bool isActive(const InputSettings &input, bool clockValid, bool todayIsHoliday);

}  // namespace input_rules
