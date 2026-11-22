#pragma once

#include <Arduino.h>
#include <mutex>

#include "AlarmInput.h"
#include "DoorController.h"
#include "ScheduleRules.h"
#include "SettingsStore.h"
#include "TimeKeeper.h"

// Aplica el horario y la alarma. Se ejecuta en loop() sin bloquear.
//
// Reglas:
//  - Horario (días marcados, horario nocturno, fechas anuladas): ScheduleRules.h,
//    código puro probado en el PC. Aquí solo se aplica minuto a minuto.
//    En fecha anulada solo se abre con el botón de la web o al quitar la alarma.
//  - Alarma: al pasar a BAJO abre y al pasar a ALTO cierra; actúa en fechas
//    anuladas (o todos los días si está activada esa opción). Solo actúa en el
//    CAMBIO de nivel, así los botones de la web siguen funcionando.
//  - Si el ESP32 estaba apagado a la hora programada, esa acción se pierde (no
//    se "recupera" al encender, para evitar movimientos inesperados).
class Scheduler {
 public:
  using Next = schedule::Next;  // {valid, action, localMinute}

  Scheduler(SettingsStore &settings, DoorController &door, TimeKeeper &clock, AlarmInput &alarm);

  void update(uint32_t nowMs);
  Next next() const;
  bool todayIsHoliday() const;

 private:
  static constexpr uint32_t kTickMs = 250;
  static constexpr int64_t kMaxCatchUpMinutes = 2;  // saltos mayores (ajuste de hora) no disparan

  void handleAlarm(AlarmInput::Edge edge);
  void runMinute(int64_t localMinute, const Settings &s);

  SettingsStore &settings_;
  DoorController &door_;
  TimeKeeper &clock_;
  AlarmInput &alarm_;

  uint32_t lastTickMs_ = 0;
  int64_t lastMinute_ = -1;

  mutable std::mutex mutex_;  // protege next_ y todayHoliday_ (los lee la web)
  Next next_{false, DoorState::Closed, 0};
  bool todayHoliday_ = false;
};
