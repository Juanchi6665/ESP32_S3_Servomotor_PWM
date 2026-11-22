#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <mutex>

#include "Actuator.h"
#include "DoorState.h"
#include "ServoController.h"
#include "SettingsStore.h"
#include "TimeKeeper.h"

// Actuador "servo": traduce "abrir" / "cerrar" a ángulos del servo según la
// configuración, y recuerda el último estado en NVS: tras un corte de luz
// vuelve a esa posición en lugar de moverse a un sitio inesperado.
//
// Si está deshabilitado lo decide ActuatorBank (aquí no se comprueba).
// Lo usan la web (tarea HTTPS) y loop(): todo bajo mutex.
class DoorController : public Actuator {
 public:
  static constexpr char kNvsNamespace[] = "servo-door";  // lo borra FactoryReset (All)

  struct Action {
    DoorState state;
    const char *source;  // "web", "horario", "entrada 1"... (texto fijo)
    time_t when;         // UTC; 0 si la hora no estaba fijada
  };

  DoorController(ServoController &servo, SettingsStore &settings, const TimeKeeper &clock);

  void begin(uint32_t nowMs);
  void open(const char *source) override;
  void close(const char *source) override;
  void manual(uint16_t angle, const char *source);
  // Tras guardar la configuración: aplica el tipo de servo y, si está
  // abierto/cerrado, va a la nueva posición.
  void applySettings() override;

  DoorState state() const override;
  bool ready() const override { return servo_.ready(); }
  Action lastAction() const;
  static const char *stateName(DoorState state);

 private:
  void set(DoorState state, uint16_t angle, const char *source);

  ServoController &servo_;
  SettingsStore &settings_;
  const TimeKeeper &clock_;
  mutable std::mutex mutex_;
  Preferences prefs_;
  DoorState state_ = DoorState::Closed;
  Action last_{DoorState::Closed, nullptr, 0};
};
