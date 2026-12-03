// Pruebas de Settings: validación/normalización y migración del formato guardado.
#include <unity.h>

#include <cstring>

#include "Settings.h"
#include "SettingsMigration.h"

void setUp() {}
void tearDown() {}

static void test_valid_dates() {
  TEST_ASSERT_TRUE(isValidDate(20260101));
  TEST_ASSERT_TRUE(isValidDate(20280229));   // bisiesto
  TEST_ASSERT_FALSE(isValidDate(20270229));  // no bisiesto
  TEST_ASSERT_FALSE(isValidDate(21000229));  // 2100 no es bisiesto (y fuera de rango)
  TEST_ASSERT_FALSE(isValidDate(20260431));
  TEST_ASSERT_FALSE(isValidDate(20261301));
  TEST_ASSERT_FALSE(isValidDate(20230101));  // antes de 2024
}

// Valor de fábrica: la Entrada 1 (alarma) cierra el servo y el par al activarse y
// los abre al desactivarse.
static void test_default_alarm_closes_and_reopens_both() {
  const Settings s;
  TEST_ASSERT_EQUAL(ActuatorCommand::Close, s.inputs[0].bindings[0].action);
  TEST_ASSERT_EQUAL(InputMode::WithReturn, s.inputs[0].bindings[0].mode);
  TEST_ASSERT_EQUAL(ActuatorCommand::Close, s.inputs[0].bindings[1].action);
  TEST_ASSERT_EQUAL(InputMode::WithReturn, s.inputs[0].bindings[1].mode);
  TEST_ASSERT_EQUAL(ActuatorCommand::None, s.inputs[1].bindings[1].action);
  TEST_ASSERT_FALSE(s.closeSensorOpenLow);  // puerta cerrada con el pin en BAJO
}

static void test_defaults_are_valid() {
  Settings s;
  TEST_ASSERT_NULL(normalizeSettings(s, 0));
}

static void test_rejects_inconsistent_values() {
  Settings s;
  s.servoRange = 100;
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));

  s = Settings{};
  s.servoRange = 90;
  s.openAngle = 120;  // fuera del recorrido de un servo de 90°
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));

  s = Settings{};
  s.openAngle = s.closedAngle;
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));

  s = Settings{};
  s.minPulseUs = 1500;
  s.maxPulseUs = 1600;  // menos de 200 µs de margen
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));

  s = Settings{};
  s.openMinute = s.closeMinute;
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));

  s = Settings{};
  s.holidayCount = 1;
  s.holidays[0] = 20260230;
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));
}

static void test_sorts_dedups_and_drops_past_dates() {
  Settings s;
  const uint32_t dates[] = {20261225, 20260101, 20261225, 20260601};
  memcpy(s.holidays, dates, sizeof(dates));
  s.holidayCount = 4;
  TEST_ASSERT_NULL(normalizeSettings(s, 20260301));  // hoy: 1 de marzo de 2026
  TEST_ASSERT_EQUAL(2, s.holidayCount);
  TEST_ASSERT_EQUAL_UINT32(20260601, s.holidays[0]);
  TEST_ASSERT_EQUAL_UINT32(20261225, s.holidays[1]);
  TEST_ASSERT_EQUAL_UINT32(0, s.holidays[2]);  // el resto queda a cero
  TEST_ASSERT_TRUE(s.isHoliday(20261225));
  TEST_ASSERT_FALSE(s.isHoliday(20260101));
}

static void test_migrates_v2_blob() {
  settings_migration::SettingsV2 old{};
  old.servoRange = 180;
  old.minPulseUs = 600;
  old.maxPulseUs = 2400;
  old.openAngle = 170;
  old.closedAngle = 10;
  old.scheduleEnabled = true;
  old.openMinute = 7 * 60;
  old.closeMinute = 19 * 60;
  old.days = 0x41;
  old.alarmOnNormalDays = true;
  old.tzOffsetMin = 60;
  old.holidayCount = 1;
  old.holidays[0] = 20261225;
  uint8_t blob[sizeof(old)];
  memcpy(blob, &old, sizeof(old));

  Settings s;
  TEST_ASSERT_TRUE(settings_migration::migrate(2, blob, sizeof(blob), s));
  TEST_ASSERT_EQUAL_UINT16(180, s.servoRange);
  TEST_ASSERT_EQUAL_UINT16(600, s.minPulseUs);
  TEST_ASSERT_EQUAL_UINT16(170, s.openAngle);
  TEST_ASSERT_TRUE(s.scheduleEnabled);
  TEST_ASSERT_EQUAL_UINT16(19 * 60, s.closeMinute);
  TEST_ASSERT_EQUAL_UINT8(0x41, s.openDays);   // horario de día: mismos días
  TEST_ASSERT_EQUAL_UINT8(0x41, s.closeDays);  // para abrir y para cerrar
  TEST_ASSERT_EQUAL_INT16(60, s.tzOffsetMin);
  TEST_ASSERT_EQUAL(1, s.holidayCount);
  TEST_ASSERT_EQUAL_UINT32(20261225, s.holidays[0]);

  // v2 -> v3: la alarma pasa a ser la Entrada 1 -> Servo -> Cerrar, con vuelta.
  // "También en días normales" (alarmOnNormalDays = true) -> sin "solo fechas anuladas".
  TEST_ASSERT_FALSE(s.inputs[0].holidaysOnly);
  TEST_ASSERT_EQUAL(ActuatorCommand::Close, s.inputs[0].bindings[0].action);
  TEST_ASSERT_EQUAL(InputMode::WithReturn, s.inputs[0].bindings[0].mode);
  TEST_ASSERT_EQUAL(ActuatorCommand::None, s.inputs[0].bindings[1].action);  // relés: sin asociar
  TEST_ASSERT_EQUAL(ActuatorCommand::None, s.inputs[1].bindings[0].action);  // entradas nuevas
  // El servo sigue habilitado y con horario; los relés nuevos empiezan deshabilitados.
  TEST_ASSERT_TRUE(s.actuators[0].enabled);
  TEST_ASSERT_TRUE(s.actuators[0].scheduled);
  TEST_ASSERT_FALSE(s.actuators[1].enabled);
  TEST_ASSERT_FALSE(s.actuators[2].enabled);
  TEST_ASSERT_FALSE(s.closeSensorEnabled);  // el sensor de cierre nuevo no bloquea nada
  TEST_ASSERT_NULL(normalizeSettings(s, 0));
}

static void test_migrates_v3_blob() {
  using namespace settings_migration;
  SettingsV3 old{};
  old.servoRange = 180;
  old.minPulseUs = 500;
  old.maxPulseUs = 2500;
  old.openAngle = 150;
  old.closedAngle = 20;
  old.openMinute = 8 * 60;
  old.closeMinute = 20 * 60;
  old.days = 0x3E;
  old.tzOffsetMin = -180;
  old.holidayCount = 1;
  old.holidays[0] = 20270101;
  const char *actuatorNames[3] = {"Portón", "Luz", "Sirena"};
  for (int i = 0; i < 3; ++i) {
    strcpy(old.actuators[i].name, actuatorNames[i]);
    old.actuators[i].enabled = true;
    old.actuators[i].scheduled = (i != 2);
    old.actuators[i].activeLow = (i == 2);
  }
  // v3: 4 entradas en GPIO 4, 5, 6, 7; asociaciones a servo, relé 1 y relé 2.
  const char *inputNames[4] = {"Alarma", "Pulsador", "Barrera", "Llave"};
  for (int i = 0; i < 4; ++i) {
    strcpy(old.inputs[i].name, inputNames[i]);
    old.inputs[i].holidaysOnly = (i == 0);
  }
  old.inputs[0].bindings[0] = {2, 0};  // Alarma -> servo cerrar, con vuelta
  old.inputs[2].bindings[1] = {1, 1};  // Barrera -> relé 1 abrir, solo ALTO
  old.inputs[3].bindings[2] = {1, 0};  // Llave -> relé 2 (desaparece: el relé 2 sigue al 1)
  uint8_t blob[sizeof(old)];
  memcpy(blob, &old, sizeof(old));

  Settings s;
  TEST_ASSERT_TRUE(migrate(3, blob, sizeof(blob), s));
  TEST_ASSERT_EQUAL_UINT16(150, s.openAngle);
  TEST_ASSERT_EQUAL_UINT32(20270101, s.holidays[0]);
  TEST_ASSERT_EQUAL_STRING("Portón", s.actuators[0].name);
  TEST_ASSERT_EQUAL_STRING("Sirena", s.actuators[2].name);
  TEST_ASSERT_TRUE(s.actuators[2].activeLow);
  // GPIO5 ("Pulsador") pasa a ser el sensor de cierre: se descarta.
  TEST_ASSERT_EQUAL_STRING("Alarma", s.inputs[0].name);
  TEST_ASSERT_EQUAL_STRING("Barrera", s.inputs[1].name);
  TEST_ASSERT_EQUAL_STRING("Llave", s.inputs[2].name);
  TEST_ASSERT_TRUE(s.inputs[0].holidaysOnly);
  TEST_ASSERT_EQUAL(ActuatorCommand::Close, s.inputs[0].bindings[0].action);
  TEST_ASSERT_EQUAL(ActuatorCommand::Open, s.inputs[1].bindings[1].action);  // relé 1 = el par
  TEST_ASSERT_EQUAL(InputMode::HighOnly, s.inputs[1].bindings[1].mode);
  TEST_ASSERT_EQUAL(ActuatorCommand::None, s.inputs[2].bindings[0].action);
  TEST_ASSERT_EQUAL(ActuatorCommand::None, s.inputs[2].bindings[1].action);
  TEST_ASSERT_FALSE(s.closeSensorEnabled);
  TEST_ASSERT_NULL(normalizeSettings(s, 0));
}

static void test_migrates_v4_blob() {
  using namespace settings_migration;
  SettingsV4 old{};
  old.servoRange = 90;
  old.minPulseUs = 1000;
  old.maxPulseUs = 2000;
  old.openAngle = 80;
  old.closedAngle = 5;
  old.scheduleEnabled = true;
  old.openMinute = 20 * 60;  // horario nocturno: abre 20:00...
  old.closeMinute = 6 * 60;  // ...y cierra 06:00 de la mañana siguiente
  old.days = 0b1100010;      // lunes, viernes y sábado
  old.tzOffsetMin = 60;
  for (int i = 0; i < 3; ++i) strcpy(old.actuators[i].name, i == 0 ? "Portón" : i == 1 ? "Luz" : "Freno");
  old.actuators[1].enabled = true;
  old.actuators[2].activeLow = true;
  for (int i = 0; i < 3; ++i) strcpy(old.inputs[i].name, i == 0 ? "Alarma" : i == 1 ? "Barrera" : "Llave");
  old.inputs[1].bindings[1] = {2, 1};  // Barrera -> relés cerrar, solo ALTO
  old.closeSensorEnabled = true;
  uint8_t blob[sizeof(old)];
  memcpy(blob, &old, sizeof(old));

  Settings s;
  TEST_ASSERT_TRUE(migrate(4, blob, sizeof(blob), s));
  // Antes el cierre nocturno pertenecía al día de la apertura: ahora son los
  // días siguientes (martes, sábado y domingo). Mismo comportamiento.
  TEST_ASSERT_EQUAL_UINT8(0b1100010, s.openDays);
  TEST_ASSERT_EQUAL_UINT8(0b1000101, s.closeDays);
  TEST_ASSERT_EQUAL_STRING("Freno", s.actuators[2].name);
  TEST_ASSERT_TRUE(s.actuators[1].enabled);
  TEST_ASSERT_TRUE(s.actuators[2].activeLow);
  TEST_ASSERT_EQUAL_STRING("Barrera", s.inputs[1].name);
  TEST_ASSERT_EQUAL(ActuatorCommand::Close, s.inputs[1].bindings[1].action);
  TEST_ASSERT_EQUAL(InputMode::HighOnly, s.inputs[1].bindings[1].mode);
  TEST_ASSERT_TRUE(s.closeSensorEnabled);
  TEST_ASSERT_NULL(normalizeSettings(s, 0));
}

static void test_migrates_v5_blob() {
  using namespace settings_migration;
  SettingsV5 old{};
  old.servoRange = 180;
  old.minPulseUs = 550;
  old.maxPulseUs = 2450;
  old.openAngle = 120;
  old.closedAngle = 30;
  old.scheduleEnabled = true;
  old.openMinute = 7 * 60 + 30;
  old.closeMinute = 21 * 60;
  old.openDays = 0b0111110;   // L-V
  old.closeDays = 0b1111111;  // todos los días
  old.tzOffsetMin = -180;
  old.holidayCount = 2;
  old.holidays[0] = 20270101;
  old.holidays[1] = 20271225;
  for (int i = 0; i < 3; ++i) strcpy(old.actuators[i].name, i == 0 ? "Portón" : i == 1 ? "Motor" : "Freno");
  old.actuators[1].enabled = true;
  old.actuators[1].scheduled = true;
  old.actuators[2].activeLow = true;
  for (int i = 0; i < 3; ++i) strcpy(old.inputs[i].name, i == 0 ? "Alarma" : i == 1 ? "Barrera" : "Llave");
  old.inputs[2].holidaysOnly = false;
  old.inputs[2].bindings[1] = {1, 1};  // Llave -> par abrir, solo ALTO
  old.closeSensorEnabled = true;
  uint8_t blob[sizeof(old)];
  memcpy(blob, &old, sizeof(old));

  Settings s;
  TEST_ASSERT_TRUE(migrate(5, blob, sizeof(blob), s));
  TEST_ASSERT_EQUAL_UINT16(180, s.servoRange);
  TEST_ASSERT_EQUAL_UINT16(550, s.minPulseUs);
  TEST_ASSERT_EQUAL_UINT16(2450, s.maxPulseUs);
  TEST_ASSERT_EQUAL_UINT16(120, s.openAngle);
  TEST_ASSERT_EQUAL_UINT16(30, s.closedAngle);
  TEST_ASSERT_TRUE(s.scheduleEnabled);
  TEST_ASSERT_EQUAL_UINT16(7 * 60 + 30, s.openMinute);
  TEST_ASSERT_EQUAL_UINT16(21 * 60, s.closeMinute);
  TEST_ASSERT_EQUAL_UINT8(0b0111110, s.openDays);  // v5 ya tenía días separados: sin cambios
  TEST_ASSERT_EQUAL_UINT8(0b1111111, s.closeDays);
  TEST_ASSERT_EQUAL_INT16(-180, s.tzOffsetMin);
  TEST_ASSERT_EQUAL(2, s.holidayCount);
  TEST_ASSERT_EQUAL_UINT32(20271225, s.holidays[1]);
  TEST_ASSERT_EQUAL_STRING("Motor", s.actuators[1].name);
  TEST_ASSERT_TRUE(s.actuators[1].enabled);
  TEST_ASSERT_TRUE(s.actuators[1].scheduled);
  TEST_ASSERT_TRUE(s.actuators[2].activeLow);
  TEST_ASSERT_EQUAL_STRING("Llave", s.inputs[2].name);
  TEST_ASSERT_FALSE(s.inputs[2].holidaysOnly);
  TEST_ASSERT_EQUAL(ActuatorCommand::Open, s.inputs[2].bindings[1].action);
  TEST_ASSERT_EQUAL(InputMode::HighOnly, s.inputs[2].bindings[1].mode);
  TEST_ASSERT_TRUE(s.closeSensorEnabled);
  // Nuevo en v6: valores por defecto (relé, 5,0 s, mismo tiempo).
  TEST_ASSERT_EQUAL(OutputKind::Relay, s.pairOutput.kind);
  TEST_ASSERT_EQUAL_UINT16(50, s.pairOutput.openTenths);
  TEST_ASSERT_TRUE(s.pairOutput.sameTime);
  TEST_ASSERT_EQUAL_UINT32(20000, s.pairOutput.pwmFrequencyHz);
  TEST_ASSERT_EQUAL_UINT8(100, s.pairOutput.pwmDutyPercent);
  TEST_ASSERT_EQUAL_UINT16(0, s.pairOutput.pwmRampMs);
  TEST_ASSERT_NULL(normalizeSettings(s, 0));
}

static void test_migrates_v6_blob() {
  using namespace settings_migration;
  SettingsV6 old{};
  old.servoRange = 90;
  old.minPulseUs = 1000;
  old.maxPulseUs = 2000;
  old.openAngle = 80;
  old.closedAngle = 10;
  old.openMinute = 9 * 60;
  old.closeMinute = 18 * 60;
  old.openDays = 0b0011110;
  old.closeDays = 0b1000001;
  old.tzOffsetMin = 120;
  for (int i = 0; i < 3; ++i) strcpy(old.actuators[i].name, i == 0 ? "Portón" : i == 1 ? "Motor" : "Freno");
  old.actuators[1].enabled = true;
  for (int i = 0; i < 3; ++i) strcpy(old.inputs[i].name, i == 0 ? "Alarma" : i == 1 ? "Barrera" : "Llave");
  old.inputs[1].bindings[1] = {2, 0};  // Barrera -> par cerrar, con vuelta
  old.pairOutput.pwmFrequencyHz = 1000;
  old.pairOutput.openTenths = 123;
  old.pairOutput.closeTenths = 45;
  old.pairOutput.pwmRampMs = 200;
  old.pairOutput.kind = 1;  // PWM
  old.pairOutput.sameTime = false;
  old.pairOutput.pwmDutyPercent = 60;
  uint8_t blob[sizeof(old)];
  memcpy(blob, &old, sizeof(old));

  Settings s;
  TEST_ASSERT_TRUE(migrate(6, blob, sizeof(blob), s));
  TEST_ASSERT_EQUAL_UINT16(80, s.openAngle);
  TEST_ASSERT_EQUAL_UINT8(0b0011110, s.openDays);
  TEST_ASSERT_EQUAL_UINT8(0b1000001, s.closeDays);
  TEST_ASSERT_EQUAL_INT16(120, s.tzOffsetMin);
  TEST_ASSERT_EQUAL_STRING("Motor", s.actuators[1].name);
  TEST_ASSERT_TRUE(s.actuators[1].enabled);
  TEST_ASSERT_EQUAL_STRING("Barrera", s.inputs[1].name);
  TEST_ASSERT_EQUAL(ActuatorCommand::Close, s.inputs[1].bindings[1].action);
  TEST_ASSERT_EQUAL(OutputKind::Pwm, s.pairOutput.kind);
  TEST_ASSERT_EQUAL_UINT32(1000, s.pairOutput.pwmFrequencyHz);
  TEST_ASSERT_EQUAL_UINT16(123, s.pairOutput.openTenths);
  TEST_ASSERT_EQUAL_UINT16(45, s.pairOutput.closeTenths);
  TEST_ASSERT_EQUAL_UINT16(200, s.pairOutput.pwmRampMs);
  TEST_ASSERT_FALSE(s.pairOutput.sameTime);
  TEST_ASSERT_EQUAL_UINT8(60, s.pairOutput.pwmDutyPercent);
  // Nuevo en v7: todas las entradas quedan habilitadas (como funcionaban antes).
  for (const InputSettings &in : s.inputs) TEST_ASSERT_TRUE(in.enabled);
  TEST_ASSERT_NULL(normalizeSettings(s, 0));
}

static void test_migrates_v7_blob() {
  using namespace settings_migration;
  SettingsV7 old{};
  old.servoRange = 180;
  old.minPulseUs = 500;
  old.maxPulseUs = 2500;
  old.openAngle = 170;
  old.closedAngle = 5;
  old.openMinute = 7 * 60;
  old.closeMinute = 22 * 60;
  old.openDays = 0b0111110;
  old.closeDays = 0b1111111;
  old.tzOffsetMin = -180;
  for (int i = 0; i < 3; ++i) strcpy(old.actuators[i].name, i == 0 ? "Portón" : i == 1 ? "Motor" : "Freno");
  for (int i = 0; i < 3; ++i) strcpy(old.inputs[i].name, i == 0 ? "Alarma" : i == 1 ? "Barrera" : "Llave");
  old.inputs[0].bindings[0] = {2, 0};  // Alarma -> servo cerrar, con vuelta
  old.inputs[0].enabled = true;
  old.inputs[1].enabled = false;       // Barrera deshabilitada
  old.inputs[2].enabled = true;
  old.pairOutput.pwmFrequencyHz = 20000;
  old.pairOutput.openTenths = 80;
  old.pairOutput.closeTenths = 80;
  old.pairOutput.sameTime = true;
  old.pairOutput.pwmDutyPercent = 100;
  uint8_t blob[sizeof(old)];
  memcpy(blob, &old, sizeof(old));

  Settings s;
  TEST_ASSERT_TRUE(migrate(7, blob, sizeof(blob), s));
  TEST_ASSERT_EQUAL_UINT16(170, s.openAngle);
  TEST_ASSERT_EQUAL_UINT8(0b1111111, s.closeDays);
  TEST_ASSERT_EQUAL_STRING("Alarma", s.inputs[0].name);
  TEST_ASSERT_EQUAL(ActuatorCommand::Close, s.inputs[0].bindings[0].action);
  TEST_ASSERT_TRUE(s.inputs[0].enabled);
  TEST_ASSERT_FALSE(s.inputs[1].enabled);  // se conserva lo deshabilitado
  TEST_ASSERT_TRUE(s.inputs[2].enabled);
  TEST_ASSERT_EQUAL_UINT16(80, s.pairOutput.openTenths);
  // Nuevo en v8: todas activas en ALTO (como funcionaban antes).
  for (const InputSettings &in : s.inputs) TEST_ASSERT_FALSE(in.activeLow);
  TEST_ASSERT_NULL(normalizeSettings(s, 0));
}

static void test_migrates_v8_blob() {
  using namespace settings_migration;
  SettingsV8 old{};
  old.servoRange = 90;
  old.minPulseUs = 1000;
  old.maxPulseUs = 2000;
  old.openAngle = 80;
  old.closedAngle = 10;
  old.openMinute = 8 * 60;
  old.closeMinute = 20 * 60;
  old.openDays = 0b0111110;
  old.closeDays = 0b1111111;
  old.tzOffsetMin = -180;
  for (int i = 0; i < 3; ++i) strcpy(old.actuators[i].name, i == 0 ? "Servo" : i == 1 ? "Motor" : "Freno");
  for (int i = 0; i < 3; ++i) strcpy(old.inputs[i].name, i == 0 ? "Alarma" : i == 1 ? "Barrera" : "Llave");
  old.inputs[0].bindings[1] = {2, 1};  // Alarma -> relés cerrar, solo al activarse
  old.inputs[0].enabled = true;
  old.inputs[0].activeLow = true;      // alarma activada con valor BAJO
  old.inputs[1].enabled = false;
  old.inputs[2].enabled = true;
  old.closeSensorEnabled = true;
  old.pairOutput.pwmFrequencyHz = 20000;
  old.pairOutput.openTenths = 30;
  old.pairOutput.closeTenths = 40;
  old.pairOutput.pwmDutyPercent = 100;
  uint8_t blob[sizeof(old)];
  memcpy(blob, &old, sizeof(old));

  Settings s;
  TEST_ASSERT_TRUE(migrate(8, blob, sizeof(blob), s));
  TEST_ASSERT_EQUAL_UINT16(80, s.openAngle);
  TEST_ASSERT_EQUAL_STRING("Alarma", s.inputs[0].name);
  TEST_ASSERT_TRUE(s.inputs[0].activeLow);   // se conserva el nivel activo
  TEST_ASSERT_FALSE(s.inputs[2].activeLow);
  TEST_ASSERT_FALSE(s.inputs[1].enabled);
  // La configuración guardada manda sobre el nuevo valor de fábrica (con vuelta).
  TEST_ASSERT_EQUAL(ActuatorCommand::Close, s.inputs[0].bindings[1].action);
  TEST_ASSERT_EQUAL(InputMode::HighOnly, s.inputs[0].bindings[1].mode);
  TEST_ASSERT_EQUAL(ActuatorCommand::None, s.inputs[0].bindings[0].action);
  TEST_ASSERT_TRUE(s.closeSensorEnabled);
  TEST_ASSERT_EQUAL_UINT16(40, s.pairOutput.closeTenths);
  // Nuevo en v9: LED con sus valores por defecto.
  const LedSettings defaults;
  TEST_ASSERT_EQUAL_UINT8(defaults.brightnessPct, s.led.brightnessPct);
  TEST_ASSERT_FALSE(s.led.nightOff);
  TEST_ASSERT_NULL(normalizeSettings(s, 0));
}

static void test_migrates_v9_blob() {
  using namespace settings_migration;
  SettingsV9 old{};
  old.servoRange = 180;
  old.minPulseUs = 500;
  old.maxPulseUs = 2500;
  old.openAngle = 120;
  old.closedAngle = 0;
  old.openMinute = 8 * 60;
  old.closeMinute = 20 * 60;
  old.openDays = 0b1111111;
  old.closeDays = 0b1111111;
  for (int i = 0; i < 3; ++i) strcpy(old.actuators[i].name, i == 0 ? "Servo" : i == 1 ? "Motor" : "Freno");
  for (int i = 0; i < 3; ++i) strcpy(old.inputs[i].name, i == 0 ? "Alarma" : i == 1 ? "B" : "C");
  old.inputs[0].activeLow = true;
  old.closeSensorEnabled = true;
  old.pairOutput.pwmFrequencyHz = 20000;
  old.pairOutput.openTenths = 50;
  old.pairOutput.closeTenths = 50;
  old.pairOutput.pwmDutyPercent = 100;
  old.led.brightnessPct = 40;
  old.led.nightOff = true;
  old.led.nightStartMin = 22 * 60;
  old.led.nightEndMin = 6 * 60;
  uint8_t blob[sizeof(old)];
  memcpy(blob, &old, sizeof(old));

  Settings s;
  TEST_ASSERT_TRUE(migrate(9, blob, sizeof(blob), s));
  TEST_ASSERT_EQUAL_UINT16(120, s.openAngle);
  TEST_ASSERT_TRUE(s.inputs[0].activeLow);
  TEST_ASSERT_TRUE(s.closeSensorEnabled);
  TEST_ASSERT_EQUAL_UINT8(40, s.led.brightnessPct);  // el LED se conserva
  TEST_ASSERT_TRUE(s.led.nightOff);
  TEST_ASSERT_EQUAL_UINT16(22 * 60, s.led.nightStartMin);
  TEST_ASSERT_EQUAL_UINT16(6 * 60, s.led.nightEndMin);
  // Nuevo en v10: puerta cerrada con el pin en BAJO, como funcionaba antes.
  TEST_ASSERT_FALSE(s.closeSensorOpenLow);
  TEST_ASSERT_NULL(normalizeSettings(s, 0));
}

static void test_migrates_v10_blob() {
  using namespace settings_migration;
  SettingsV10 old{};
  old.servoRange = 180;
  old.minPulseUs = 500;
  old.maxPulseUs = 2500;
  old.openAngle = 120;
  old.closedAngle = 0;
  old.openMinute = 8 * 60;
  old.closeMinute = 20 * 60;
  old.openDays = 0b1111111;
  old.closeDays = 0b1111111;
  for (int i = 0; i < 3; ++i) strcpy(old.actuators[i].name, i == 0 ? "Servo" : i == 1 ? "Motor" : "Freno");
  for (int i = 0; i < 3; ++i) strcpy(old.inputs[i].name, i == 0 ? "Alarma" : i == 1 ? "B" : "C");
  old.closeSensorEnabled = true;
  old.pairOutput.pwmFrequencyHz = 20000;
  old.pairOutput.openTenths = 70;
  old.pairOutput.closeTenths = 50;
  old.pairOutput.pwmDutyPercent = 100;
  old.led.brightnessPct = 30;
  old.closeSensorOpenLow = true;
  uint8_t blob[sizeof(old)];
  memcpy(blob, &old, sizeof(old));

  Settings s;
  TEST_ASSERT_TRUE(migrate(10, blob, sizeof(blob), s));
  TEST_ASSERT_EQUAL_UINT16(120, s.openAngle);
  TEST_ASSERT_EQUAL_UINT16(70, s.pairOutput.openTenths);
  TEST_ASSERT_EQUAL_UINT8(30, s.led.brightnessPct);
  TEST_ASSERT_TRUE(s.closeSensorOpenLow);  // la polaridad se conserva
  // Nuevo en v11: «Esperar», el valor de fábrica.
  TEST_ASSERT_EQUAL(ReverseMode::Wait, s.pairReverse);
  TEST_ASSERT_NULL(normalizeSettings(s, 0));
}

static void test_reverse_mode_validation() {
  Settings s;
  TEST_ASSERT_EQUAL(ReverseMode::Wait, s.pairReverse);  // de fábrica
  s.pairReverse = ReverseMode::Return;
  TEST_ASSERT_NULL(normalizeSettings(s, 0));
  s.pairReverse = ReverseMode::Cut;
  TEST_ASSERT_NULL(normalizeSettings(s, 0));
  s.pairReverse = static_cast<ReverseMode>(3);
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));
}

static void test_led_validation() {
  Settings s;
  TEST_ASSERT_EQUAL_UINT8(5, s.led.brightnessPct);
  s.led.brightnessPct = 100;
  TEST_ASSERT_NULL(normalizeSettings(s, 0));
  s.led.brightnessPct = 0;  // apagado: válido
  TEST_ASSERT_NULL(normalizeSettings(s, 0));
  s.led.brightnessPct = 101;
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));

  s = Settings{};
  s.led.nightStartMin = 24 * 60;
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));

  s = Settings{};
  s.led.nightOff = true;
  s.led.nightStartMin = s.led.nightEndMin = 600;  // franja vacía
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));
  s.led.nightOff = false;  // sin modo noche da igual
  TEST_ASSERT_NULL(normalizeSettings(s, 0));
}

static void test_pair_output_validation() {
  Settings s;
  s.pairOutput.openTenths = 0;  // menos de 0,1 s
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));
  s = Settings{};
  s.pairOutput.closeTenths = 6001;  // más de 600,0 s (aunque se use el mismo tiempo)
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));
  s = Settings{};
  s.pairOutput.openTenths = 1;
  s.pairOutput.closeTenths = 6000;
  TEST_ASSERT_NULL(normalizeSettings(s, 0));  // límites incluidos
  s = Settings{};
  s.pairOutput.kind = static_cast<OutputKind>(2);
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));

  // En modo relé los parámetros PWM no se comprueban.
  s = Settings{};
  s.pairOutput.pwmFrequencyHz = 5;
  s.pairOutput.pwmDutyPercent = 0;
  s.pairOutput.pwmRampMs = 60000;
  TEST_ASSERT_NULL(normalizeSettings(s, 0));

  // En modo PWM sí.
  s = Settings{};
  s.pairOutput.kind = OutputKind::Pwm;
  TEST_ASSERT_NULL(normalizeSettings(s, 0));  // valores por defecto válidos
  s.pairOutput.pwmFrequencyHz = 99;
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));
  s.pairOutput.pwmFrequencyHz = 40001;
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));
  s.pairOutput.pwmFrequencyHz = 40000;
  s.pairOutput.pwmDutyPercent = 0;
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));
  s.pairOutput.pwmDutyPercent = 101;
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));
  s.pairOutput.pwmDutyPercent = 1;
  TEST_ASSERT_NULL(normalizeSettings(s, 0));

  // Rampa: subida + bajada deben caber en el pulso más corto.
  s = Settings{};
  s.pairOutput.kind = OutputKind::Pwm;
  s.pairOutput.sameTime = false;
  s.pairOutput.openTenths = 100;  // 10 s
  s.pairOutput.closeTenths = 20;  // 2 s
  s.pairOutput.pwmRampMs = 1000;  // 2 x 1 s = 2 s: cabe justo en el cierre
  TEST_ASSERT_NULL(normalizeSettings(s, 0));
  s.pairOutput.pwmRampMs = 1001;
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));
  s.pairOutput.sameTime = true;   // ahora el cierre también dura 10 s
  TEST_ASSERT_NULL(normalizeSettings(s, 0));
  s.pairOutput.pwmRampMs = 10001;  // máximo absoluto
  s.pairOutput.openTenths = 6000;
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));
}

static void test_migration_keeps_holidays_only_alarm() {
  settings_migration::SettingsV2 old{};
  old.servoRange = 360;
  old.minPulseUs = 500;
  old.maxPulseUs = 2500;
  old.openAngle = 90;
  old.closeMinute = 60;
  old.alarmOnNormalDays = false;  // valor por defecto de v2: solo fechas anuladas
  uint8_t blob[sizeof(old)];
  memcpy(blob, &old, sizeof(old));
  Settings s;
  TEST_ASSERT_TRUE(settings_migration::migrate(2, blob, sizeof(blob), s));
  TEST_ASSERT_TRUE(s.inputs[0].holidaysOnly);
}

static void test_io_names_and_bindings() {
  TEST_ASSERT_TRUE(isValidIoName("Portón", 25));
  TEST_ASSERT_FALSE(isValidIoName("", 25));
  TEST_ASSERT_FALSE(isValidIoName("con\nsalto", 25));
  const char full[25] = {'x', 'x', 'x', 'x', 'x', 'x', 'x', 'x', 'x', 'x', 'x', 'x', 'x',
                         'x', 'x', 'x', 'x', 'x', 'x', 'x', 'x', 'x', 'x', 'x', 'x'};
  TEST_ASSERT_FALSE(isValidIoName(full, sizeof(full)));  // sin '\0' dentro

  Settings s;
  TEST_ASSERT_EQUAL_STRING("Servo", s.actuators[0].name);
  TEST_ASSERT_EQUAL_STRING("Entrada 3", s.inputs[2].name);
  TEST_ASSERT_FALSE(s.closeSensorEnabled);  // por defecto no bloquea cierres
  s.actuators[1].name[0] = '\0';
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));

  s = Settings{};
  s.inputs[2].bindings[1].action = static_cast<ActuatorCommand>(7);  // valor fuera de rango
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));

  s = Settings{};
  s.inputs[2].bindings[1].mode = static_cast<InputMode>(2);
  TEST_ASSERT_NOT_NULL(normalizeSettings(s, 0));
}

static void test_rejects_unknown_or_truncated_blobs() {
  uint8_t blob[sizeof(settings_migration::SettingsV2)] = {};
  Settings s;
  TEST_ASSERT_FALSE(settings_migration::migrate(1, blob, sizeof(blob), s));       // v1: no se migra
  TEST_ASSERT_FALSE(settings_migration::migrate(2, blob, sizeof(blob) - 1, s));   // tamaño erróneo
  TEST_ASSERT_FALSE(settings_migration::migrate(99, blob, sizeof(blob), s));      // desconocida
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_valid_dates);
  RUN_TEST(test_defaults_are_valid);
  RUN_TEST(test_default_alarm_closes_and_reopens_both);
  RUN_TEST(test_rejects_inconsistent_values);
  RUN_TEST(test_sorts_dedups_and_drops_past_dates);
  RUN_TEST(test_migrates_v2_blob);
  RUN_TEST(test_migrates_v3_blob);
  RUN_TEST(test_migrates_v4_blob);
  RUN_TEST(test_migrates_v5_blob);
  RUN_TEST(test_migrates_v6_blob);
  RUN_TEST(test_migrates_v7_blob);
  RUN_TEST(test_migrates_v8_blob);
  RUN_TEST(test_migrates_v9_blob);
  RUN_TEST(test_migrates_v10_blob);
  RUN_TEST(test_reverse_mode_validation);
  RUN_TEST(test_led_validation);
  RUN_TEST(test_pair_output_validation);
  RUN_TEST(test_migration_keeps_holidays_only_alarm);
  RUN_TEST(test_io_names_and_bindings);
  RUN_TEST(test_rejects_unknown_or_truncated_blobs);
  return UNITY_END();
}
