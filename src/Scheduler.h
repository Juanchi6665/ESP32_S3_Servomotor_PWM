#pragma once

#include <Arduino.h>
#include <mutex>

#include "ActuatorBank.h"
#include "ScheduleRules.h"
#include "SettingsStore.h"
#include "TimeKeeper.h"

// Aplica el horario automático minuto a minuto. Se ejecuta en loop() sin bloquear.
//
//  - Las reglas (días marcados, horario nocturno, fechas anuladas) están en
//    ScheduleRules.h (código puro probado en el PC).
//  - Actúa sobre los actuadores habilitados que tengan "lo controla el horario".
//  - Si el ESP32 estaba apagado a la hora programada, esa acción se pierde (no
//    se "recupera" al encender, para evitar movimientos inesperados).
// Las entradas digitales las aplica InputManager.
class Scheduler {
 public:
  using Next = schedule::Next;  // {valid, action, localMinute}

  Scheduler(SettingsStore &settings, ActuatorBank &actuators, TimeKeeper &clock);

  void update(uint32_t nowMs);
  Next next() const;
  bool todayIsHoliday() const;

 private:
  static constexpr uint32_t kTickMs = 250;
  static constexpr int64_t kMaxCatchUpMinutes = 2;  // saltos mayores (ajuste de hora) no disparan

  void runMinute(int64_t localMinute, const Settings &s);

  SettingsStore &settings_;
  ActuatorBank &actuators_;
  TimeKeeper &clock_;

  uint32_t lastTickMs_ = 0;
  int64_t lastMinute_ = -1;

  mutable std::mutex mutex_;  // protege next_ y todayHoliday_ (los lee la web)
  Next next_{false, DoorState::Closed, 0};
  bool todayHoliday_ = false;
};
