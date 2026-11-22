#pragma once

#include <cstddef>

#include "Settings.h"

// Enclavamiento de cierre: el servo y el par de relés solo cierran con el
// sensor de cierre activado (si está habilitado). Un cierre pedido sin sensor
// queda PENDIENTE y se ejecuta en cuanto el sensor se activa; una orden de
// abrir mientras tanto lo cancela.
//
// Código puro (sin Arduino): se prueba en el PC. No es thread-safe: ActuatorBank
// lo usa bajo su mutex. Índice = ActuatorId de un actuador con órdenes.
class CloseInterlock {
 public:
  // ¿Se puede cerrar ahora? Con el sensor deshabilitado, siempre.
  static bool closeAllowed(bool sensorEnabled, bool sensorActive) {
    return !sensorEnabled || sensorActive;
  }

  // `source`: texto FIJO de quién lo pidió ("web", "horario", "entrada 1"...).
  void defer(size_t index, const char *source);
  void cancel(size_t index);
  bool isPending(size_t index) const;
  bool anyPending() const;

  // Si `allowed`, entrega en `sources` el origen de cada cierre pendiente
  // (nullptr donde no hay) y los borra. false si no había nada que entregar.
  bool release(bool allowed, const char *(&sources)[kCommandableCount]);

 private:
  const char *pending_[kCommandableCount] = {};  // nullptr = sin cierre pendiente
};
