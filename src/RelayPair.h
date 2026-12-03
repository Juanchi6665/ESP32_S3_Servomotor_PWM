#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <mutex>

#include "Actuator.h"
#include "PulseSequencer.h"
#include "SettingsStore.h"
#include "TimeKeeper.h"

// Actuador "par de salidas" por PULSOS (salida 1 = relé 1, salida 2 = relé 2):
//   Abrir  = salida 1 encendida durante el tiempo de apertura y después apagada
//   Cerrar = salida 2 encendida durante el tiempo de cierre y después apagada
//   Reposo = las dos apagadas
// Nunca las dos a la vez: lo garantiza PulseSequencer (un solo pulso y un
// tiempo muerto entre una salida y la otra). Orden contraria durante un pulso:
// según Settings::pairReverse (esperar al final, volver lo recorrido o cortar
// y pulso completo; ver PulseSequencer.h).
//
// Tipo de salida (Settings::pairOutput.kind, las dos iguales):
//   Relé: encendido/apagado, con el "activo en BAJO" de cada relé.
//   PWM:  LEDC a 10 bits (MOSFET, activo = ALTO), ciclo útil y rampa del pulso.
//
// Estado abierto/cerrado = la última orden aceptada (cambia al empezar el
// pulso); se guarda en NVS y se restaura al arrancar SIN dar ningún pulso (el
// motor no se mueve solo al encender). Deshabilitado: corta el pulso, las dos
// apagadas; el estado se conserva (no se movió nada).
//
// Lo usan la web (tarea HTTPS) y loop(): todo bajo mutex. Los tiempos se toman
// con millis() dentro del mutex para que sean siempre crecientes entre tareas.
class RelayPair : public Actuator {
 public:
  static constexpr char kNvsNamespace[] = "relays";  // lo borra FactoryReset (All)
  static constexpr uint8_t kPwmResolutionBits = 10;  // 40 kHz x 1024 < 80 MHz del LEDC

  struct Status {
    OutputKind kind = OutputKind::Relay;
    bool pwmReady = false;                              // PWM: LEDC asignado
    ActuatorCommand active = ActuatorCommand::None;     // pulso en curso o en espera
    bool deadTime = false;                              // esperando el tiempo muerto
    ActuatorCommand queued = ActuatorCommand::None;     // orden para el final del pulso (Esperar)
    ReverseMode mode = ReverseMode::Wait;
    uint32_t remainingMs = 0;
    uint16_t level1 = 0;  // ‰ de la salida 1 (abrir)
    uint16_t level2 = 0;  // ‰ de la salida 2 (cerrar)
  };

  RelayPair(uint8_t relay1Pin, uint8_t relay2Pin, SettingsStore &settings, const TimeKeeper &clock);

  // Lo antes posible tras cargar la configuración: salidas apagadas y estado guardado.
  void begin();
  // Desde loop(): avanza el pulso (lo apaga al cumplirse el tiempo, rampa PWM).
  void update();
  void open(const char *source) override;
  void close(const char *source) override;
  DoorState state() const override;  // última orden aceptada
  bool ready() const override { return true; }
  void applySettings() override;     // tipo, tiempos, PWM, modo, niveles activos y habilitado

  bool relay1Energized() const;  // salida 1 encendida ahora (nivel > 0)
  bool relay2Energized() const;
  Status status() const;
  ActuatorAction lastAction() const;  // última orden aceptada: quién y cuándo
  uint8_t relay1Pin() const { return pin1_; }
  uint8_t relay2Pin() const { return pin2_; }

 private:
  void command(bool open, const char *source);        // con mutex_ tomado
  void setupHardware(OutputKind kind, uint32_t hz);   // con mutex_ tomado: salidas apagadas
  void writeLevels(const PulseSequencer::Levels &levels);  // con mutex_ tomado
  uint32_t dutyFor(uint16_t level) const;

  const uint8_t pin1_;
  const uint8_t pin2_;
  SettingsStore &settings_;
  const TimeKeeper &clock_;

  mutable std::mutex mutex_;
  ActuatorAction last_{DoorState::Closed, nullptr, 0};
  Preferences prefs_;
  PulseSequencer sequencer_;
  PulseSequencer::Levels levels_;  // lo que hay ahora en las salidas
  PairOutputSettings output_;      // copia de la configuración (tiempos de cada pulso)
  ReverseMode reverse_ = ReverseMode::Wait;  // orden contraria durante un pulso
  OutputKind hwKind_ = OutputKind::Relay;  // cómo están configurados los pines
  uint32_t hwHz_ = 0;
  bool pwmReady_ = false;
  bool open_ = false;     // última orden aceptada: abrir
  bool enabled_ = false;
  bool activeLow1_ = false;
  bool activeLow2_ = false;
};
