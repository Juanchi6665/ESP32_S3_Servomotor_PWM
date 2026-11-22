#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <mutex>

#include "Actuator.h"
#include "SettingsStore.h"

// Actuador "par de relés": dos relés que trabajan juntos y SIEMPRE están en
// estados opuestos (nunca los dos activados):
//   Abrir  = relé 1 activado + relé 2 suelto
//   Cerrar = relé 1 suelto   + relé 2 activado
// El relé 2 no recibe órdenes propias: sigue al 1. Al ser un único actuador con
// un único estado, es imposible que queden los dos en el mismo estado.
//
// Cada relé tiene su nivel activo (muchos módulos se activan con BAJO). El
// habilitado es del par (el del relé 1): deshabilitado = los dos sueltos.
// Recuerda su último estado en NVS y lo restaura al arrancar.
//
// Lo usan la web (tarea HTTPS) y loop(): todo bajo mutex.
class RelayPair : public Actuator {
 public:
  static constexpr char kNvsNamespace[] = "relays";  // lo borra FactoryReset (All)

  RelayPair(uint8_t relay1Pin, uint8_t relay2Pin, SettingsStore &settings);

  // Lo antes posible tras cargar la configuración: fija las salidas en reposo
  // y restaura el último estado (si está habilitado).
  void begin();
  void open(const char *source) override;
  void close(const char *source) override;
  DoorState state() const override;  // el del par = el del relé 1
  bool ready() const override { return true; }
  void applySettings() override;     // niveles activos y habilitado

  bool relay1Energized() const;
  bool relay2Energized() const;
  uint8_t relay1Pin() const { return pin1_; }
  uint8_t relay2Pin() const { return pin2_; }

 private:
  void set(bool open, const char *source);  // con mutex_ tomado
  void writeOutputs();                      // con mutex_ tomado

  const uint8_t pin1_;
  const uint8_t pin2_;
  SettingsStore &settings_;

  mutable std::mutex mutex_;
  Preferences prefs_;
  bool open_ = false;     // estado del par (relé 1 activado)
  bool enabled_ = false;  // deshabilitado: los dos sueltos
  bool activeLow1_ = false;
  bool activeLow2_ = false;
};
