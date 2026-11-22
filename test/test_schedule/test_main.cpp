// Pruebas del calendario (LocalTime) y de las reglas del horario (ScheduleRules):
// días de apertura y de cierre independientes.
// Los minutos de referencia se calcularon aparte con Python (datetime, UTC):
//   viernes 2026-11-20 20:00 = 29920080      sábado 2026-11-21 06:00 = 29920680
//   domingo 2026-11-22 00:00 = 29921760      lunes  2026-11-23 06:00 = 29923560
#include <unity.h>

#include "LocalTime.h"
#include "ScheduleRules.h"

void setUp() {}
void tearDown() {}

namespace {
constexpr int64_t kFri2000 = 29920080;  // viernes 20 nov 2026, 20:00
constexpr int64_t kSat0600 = 29920680;  // sábado 21 nov 2026, 06:00
constexpr int64_t kSun0000 = 29921760;  // domingo 22 nov 2026, 00:00
constexpr int64_t kMon0600 = 29923560;  // lunes 23 nov 2026, 06:00
constexpr uint8_t kWeekdays = 0b0111110;    // lunes a viernes
constexpr uint8_t kTueToSat = 0b1111100;    // martes a sábado
constexpr uint8_t kEveryDay = 0b1111111;

Settings overnight() {  // abre 20:00 L-V, cierra 06:00 la mañana siguiente (M-S)
  Settings s;
  s.scheduleEnabled = true;
  s.openDays = kWeekdays;
  s.closeDays = kTueToSat;
  s.openMinute = 20 * 60;
  s.closeMinute = 6 * 60;
  return s;
}

Settings daytime() {  // abre 08:00, cierra 20:00, L-V
  Settings s;
  s.scheduleEnabled = true;
  s.openDays = kWeekdays;
  s.closeDays = kWeekdays;
  s.openMinute = 8 * 60;
  s.closeMinute = 20 * 60;
  return s;
}
}  // namespace

static void test_calendar() {
  LocalTime t = LocalTime::fromLocalEpoch(kFri2000 * 60);
  TEST_ASSERT_EQUAL(2026, t.year);
  TEST_ASSERT_EQUAL(11, t.month);
  TEST_ASSERT_EQUAL(20, t.day);
  TEST_ASSERT_EQUAL(5, t.weekday);  // viernes
  TEST_ASSERT_EQUAL_UINT16(20 * 60, t.minuteOfDay);
  TEST_ASSERT_EQUAL_UINT32(20261120, t.ymd);

  t = LocalTime::fromLocalEpoch(0);  // 1970-01-01 00:00, jueves
  TEST_ASSERT_EQUAL_UINT32(19700101, t.ymd);
  TEST_ASSERT_EQUAL(4, t.weekday);

  t = LocalTime::fromLocalEpoch(-60);  // 1969-12-31 23:59, miércoles
  TEST_ASSERT_EQUAL_UINT32(19691231, t.ymd);
  TEST_ASSERT_EQUAL(3, t.weekday);
  TEST_ASSERT_EQUAL_UINT16(23 * 60 + 59, t.minuteOfDay);

  t = LocalTime::fromLocalEpoch(30590674LL * 60);  // 2028-02-29 12:34, martes
  TEST_ASSERT_EQUAL_UINT32(20280229, t.ymd);
  TEST_ASSERT_EQUAL(2, t.weekday);

  char text[20];
  t.format(text, sizeof(text));
  TEST_ASSERT_EQUAL_STRING("2028-02-29 12:34", text);
  LocalTime::invalid().format(text, sizeof(text));
  TEST_ASSERT_EQUAL_STRING("", text);
}

static void test_daytime_schedule() {
  const Settings s = daytime();
  TEST_ASSERT_EQUAL(schedule::Action::Close, schedule::actionAt(s, kFri2000));
  TEST_ASSERT_EQUAL(schedule::Action::None, schedule::actionAt(s, kFri2000 + 1));
  // Sábado 08:00: no es día marcado.
  TEST_ASSERT_EQUAL(schedule::Action::None, schedule::actionAt(s, kSat0600 + 120));
  // Lunes 08:00 abre.
  TEST_ASSERT_EQUAL(schedule::Action::Open, schedule::actionAt(s, kMon0600 + 120));
}

static void test_overnight_with_own_close_days() {
  const Settings s = overnight();
  TEST_ASSERT_EQUAL(schedule::Action::Open, schedule::actionAt(s, kFri2000));
  // Sábado marcado como día de cierre (aunque no de apertura): cierra.
  TEST_ASSERT_EQUAL(schedule::Action::Close, schedule::actionAt(s, kSat0600));
  // Lunes no es día de cierre: no cierra a las 06:00.
  TEST_ASSERT_EQUAL(schedule::Action::None, schedule::actionAt(s, kMon0600));
}

static void test_close_every_day_open_weekdays() {
  // El caso pedido: intentar cerrar todos los días, abrir solo L-V.
  Settings s = daytime();
  s.closeDays = kEveryDay;
  TEST_ASSERT_EQUAL(schedule::Action::None, schedule::actionAt(s, kSat0600 + 120));   // sábado 08:00
  TEST_ASSERT_EQUAL(schedule::Action::Close, schedule::actionAt(s, kSat0600 + 840));  // sábado 20:00
  TEST_ASSERT_EQUAL(schedule::Action::Close, schedule::actionAt(s, kSun0000 + 1200)); // domingo 20:00
  // Próxima acción desde el sábado 07:00: el cierre del sábado (no hay apertura).
  schedule::Next next = schedule::nextAction(s, kSat0600 + 60);
  TEST_ASSERT_EQUAL(DoorState::Closed, next.action);
  TEST_ASSERT_EQUAL_INT64(kSat0600 + 840, next.localMinute);
  // Solo días de cierre (ninguno de apertura) también es un horario válido.
  s.openDays = 0;
  next = schedule::nextAction(s, kMon0600);
  TEST_ASSERT_TRUE(next.valid);
  TEST_ASSERT_EQUAL(DoorState::Closed, next.action);
  TEST_ASSERT_EQUAL_INT64(kMon0600 + 840, next.localMinute);
}

static void test_holiday_skips_open_but_still_closes() {
  Settings s = overnight();
  s.holidayCount = 1;
  s.holidays[0] = 20261120;  // el viernes es fecha anulada
  TEST_ASSERT_EQUAL(schedule::Action::OpenSkipped, schedule::actionAt(s, kFri2000));
  TEST_ASSERT_EQUAL(schedule::Action::Close, schedule::actionAt(s, kSat0600));
}

static void test_disabled_does_nothing() {
  Settings s = daytime();
  s.scheduleEnabled = false;
  TEST_ASSERT_EQUAL(schedule::Action::None, schedule::actionAt(s, kFri2000));
  TEST_ASSERT_FALSE(schedule::nextAction(s, kFri2000).valid);
  s = daytime();
  s.openDays = 0;
  s.closeDays = 0;
  TEST_ASSERT_FALSE(schedule::nextAction(s, kFri2000).valid);
}

static void test_next_action() {
  // Nocturno, viernes 21:00 -> sábado 06:00 cerrar.
  const Settings night = overnight();
  schedule::Next next = schedule::nextAction(night, kFri2000 + 60);
  TEST_ASSERT_TRUE(next.valid);
  TEST_ASSERT_EQUAL(DoorState::Closed, next.action);
  TEST_ASSERT_EQUAL_INT64(kSat0600, next.localMinute);

  // Nocturno, sábado 07:00 -> lunes 20:00 abrir (se salta el fin de semana).
  next = schedule::nextAction(night, kSat0600 + 60);
  TEST_ASSERT_EQUAL(DoorState::Open, next.action);
  TEST_ASSERT_EQUAL_INT64(kMon0600 + 14 * 60, next.localMinute);

  // Diurno, domingo 00:00 -> lunes 08:00 abrir.
  next = schedule::nextAction(daytime(), kSun0000);
  TEST_ASSERT_EQUAL(DoorState::Open, next.action);
  TEST_ASSERT_EQUAL_INT64(kMon0600 + 120, next.localMinute);

  // Exactamente a la hora de un evento, el "próximo" es el siguiente.
  next = schedule::nextAction(daytime(), kFri2000);
  TEST_ASSERT_EQUAL_INT64(kMon0600 + 120, next.localMinute);
}

static void test_next_action_skips_holiday_open() {
  Settings s = daytime();
  s.holidayCount = 1;
  s.holidays[0] = 20261123;  // el lunes es fecha anulada
  const schedule::Next next = schedule::nextAction(s, kSun0000);
  // No abre el lunes: lo próximo es su cierre de las 20:00.
  TEST_ASSERT_EQUAL(DoorState::Closed, next.action);
  TEST_ASSERT_EQUAL_INT64(kMon0600 + 14 * 60, next.localMinute);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_calendar);
  RUN_TEST(test_daytime_schedule);
  RUN_TEST(test_overnight_with_own_close_days);
  RUN_TEST(test_close_every_day_open_weekdays);
  RUN_TEST(test_holiday_skips_open_but_still_closes);
  RUN_TEST(test_disabled_does_nothing);
  RUN_TEST(test_next_action);
  RUN_TEST(test_next_action_skips_holiday_open);
  return UNITY_END();
}
