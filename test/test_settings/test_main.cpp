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
  TEST_ASSERT_EQUAL_UINT8(0x41, s.days);
  TEST_ASSERT_TRUE(s.alarmOnNormalDays);
  TEST_ASSERT_EQUAL_INT16(60, s.tzOffsetMin);
  TEST_ASSERT_EQUAL(1, s.holidayCount);
  TEST_ASSERT_EQUAL_UINT32(20261225, s.holidays[0]);
  TEST_ASSERT_NULL(normalizeSettings(s, 0));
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
  RUN_TEST(test_rejects_inconsistent_values);
  RUN_TEST(test_sorts_dedups_and_drops_past_dates);
  RUN_TEST(test_migrates_v2_blob);
  RUN_TEST(test_rejects_unknown_or_truncated_blobs);
  return UNITY_END();
}
