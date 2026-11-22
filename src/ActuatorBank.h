#pragma once

#include <mutex>

#include "Actuator.h"
#include "CloseInterlock.h"
#include "CloseSensor.h"
#include "SettingsStore.h"

// Resultado de una orden.
enum class CommandResult : uint8_t {
  Done,            // ejecutada
  AlreadyOpen,     // ya estaba abierto: sin efecto
  AlreadyClosed,   // ya estaba cerrado: sin efecto (no se crea cierre pendiente)
  Pending,         // cierre pendiente: el sensor de cierre no está activado
  Disabled,        // actuador deshabilitado: ignorada
  NotCommandable,  // el relé 2 no recibe órdenes (sigue al relé 1)
};

const char *commandResultName(CommandResult result);  // para la API: "done", "already_open"...

// Los actuadores que reciben órdenes (servo y par de relés) detrás de una sola
// puerta de entrada. TODAS las órdenes (horario, entradas digitales, web) pasan
// por aquí, así las reglas están en un único sitio:
//   - deshabilitado: ignora las órdenes;
//   - ya en ese estado (abrir lo abierto, cerrar lo cerrado): sin efecto, y se
//     informa (un cierre de algo ya cerrado nunca queda pendiente);
//   - enclavamiento de cierre: con el sensor de cierre habilitado y no activado,
//     un cierre queda pendiente y se ejecuta en update() en cuanto el sensor se
//     activa (una orden de abrir lo cancela).
//
// Thread-safe (mutex): lo usan loop() y la tarea HTTPS.
class ActuatorBank {
 public:
  ActuatorBank(SettingsStore &settings, CloseSensor &sensor, Actuator &servo, Actuator &relays);

  // Índice con órdenes: Servo o Relay1 (el par). Relay2 no.
  static bool isCommandable(ActuatorId id) { return static_cast<size_t>(id) < kCommandableCount; }

  Actuator &at(ActuatorId id);  // solo Servo o Relay1
  bool isEnabled(ActuatorId id) const;
  // Estado de cualquiera de las 3 salidas (el relé 2 es el contrario del par).
  DoorState stateOf(ActuatorId id) const;
  bool closePending(ActuatorId id) const;

  CommandResult command(ActuatorId id, ActuatorCommand command, const char *source);
  // A todos los habilitados que controla el horario.
  void commandScheduled(ActuatorCommand command, const char *source);
  // A todos los habilitados (botones generales de la web). `results[i]` recibe el
  // resultado de cada uno (Disabled para los deshabilitados).
  void commandAll(ActuatorCommand command, const char *source, CommandResult (&results)[kCommandableCount]);
  void applySettings();  // tras guardar la configuración

  // Solo desde loop(): ejecuta los cierres pendientes cuando el sensor lo permite.
  void update();

  static const char *idName(ActuatorId id);  // "servo", "relay1", "relay2" (para la API)

 private:
  SettingsStore &settings_;
  CloseSensor &sensor_;
  Actuator *actuators_[kCommandableCount];

  mutable std::mutex mutex_;  // protege interlock_
  CloseInterlock interlock_;
};
