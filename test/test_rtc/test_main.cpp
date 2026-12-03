// Pruebas de RtcCodec: instante UTC <-> registros BCD del DS3231.
// Valores de referencia calculados aparte con Python (datetime, UTC).
#include <unity.h>

#include "RtcCodec.h"

void setUp() {}
void tearDown() {}

namespace {
void assertRegs(const uint8_t (&expected)[7], const rtc_codec::Registers &actual) {
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, actual, 7);
}
}  // namespace

static void test_encode_known_dates() {
  rtc_codec::Registers r;
  // 2026-12-03 14:05:09 UTC, jueves (registro 5: 1 = domingo).
  TEST_ASSERT_TRUE(rtc_codec::encode(1796306709, r));
  assertRegs({0x09, 0x05, 0x14, 5, 0x03, 0x12, 0x26}, r);
  // 2000-01-01 00:00:00, sábado (7).
  TEST_ASSERT_TRUE(rtc_codec::encode(946684800, r));
  assertRegs({0x00, 0x00, 0x00, 7, 0x01, 0x01, 0x00}, r);
  // 2028-02-29 23:59:59 (bisiesto), martes (3).
  TEST_ASSERT_TRUE(rtc_codec::encode(1835481599, r));
  assertRegs({0x59, 0x59, 0x23, 3, 0x29, 0x02, 0x28}, r);
  // 2099-12-31 23:59:59, jueves (5): último instante admitido.
  TEST_ASSERT_TRUE(rtc_codec::encode(4102444799, r));
  assertRegs({0x59, 0x59, 0x23, 5, 0x31, 0x12, 0x99}, r);
}

static void test_encode_out_of_range() {
  rtc_codec::Registers r;
  TEST_ASSERT_FALSE(rtc_codec::encode(946684799, r));   // 1999-12-31 23:59:59
  TEST_ASSERT_FALSE(rtc_codec::encode(4102444800, r));  // 2100-01-01
  TEST_ASSERT_FALSE(rtc_codec::encode(0, r));
}

static void test_decode_known_dates() {
  int64_t t = 0;
  const rtc_codec::Registers a = {0x09, 0x05, 0x14, 5, 0x03, 0x12, 0x26};
  TEST_ASSERT_TRUE(rtc_codec::decode(a, t));
  TEST_ASSERT_EQUAL_INT64(1796306709, t);
  const rtc_codec::Registers b = {0x00, 0x00, 0x00, 4, 0x01, 0x01, 0x25};  // 2025-01-01
  TEST_ASSERT_TRUE(rtc_codec::decode(b, t));
  TEST_ASSERT_EQUAL_INT64(1735689600, t);
  // El día de la semana no se usa: aunque esté mal, la fecha manda.
  const rtc_codec::Registers c = {0x00, 0x00, 0x00, 2, 0x01, 0x01, 0x25};
  TEST_ASSERT_TRUE(rtc_codec::decode(c, t));
  TEST_ASSERT_EQUAL_INT64(1735689600, t);
}

static void test_decode_12_hour_mode() {
  int64_t t = 0;
  // 2026-07-04 12:30:00 = 12 PM (bit 6 modo 12 h, bit 5 PM, 0x12).
  const rtc_codec::Registers noon = {0x00, 0x30, 0x40 | 0x20 | 0x12, 7, 0x04, 0x07, 0x26};
  TEST_ASSERT_TRUE(rtc_codec::decode(noon, t));
  TEST_ASSERT_EQUAL_INT64(1783168200, t);
  // 00:30 = 12 AM.
  const rtc_codec::Registers midnight = {0x00, 0x30, 0x40 | 0x12, 7, 0x04, 0x07, 0x26};
  TEST_ASSERT_TRUE(rtc_codec::decode(midnight, t));
  TEST_ASSERT_EQUAL_INT64(1783125000, t);
  const rtc_codec::Registers zero12 = {0x00, 0x30, 0x40 | 0x00, 7, 0x04, 0x07, 0x26};  // "0 h" en 12 h
  TEST_ASSERT_FALSE(rtc_codec::decode(zero12, t));
}

static void test_decode_rejects_impossible_registers() {
  int64_t t = 0;
  const rtc_codec::Registers badBcd = {0x0A, 0x00, 0x00, 1, 0x01, 0x01, 0x26};  // cifra "A"
  TEST_ASSERT_FALSE(rtc_codec::decode(badBcd, t));
  const rtc_codec::Registers sec60 = {0x60, 0x00, 0x00, 1, 0x01, 0x01, 0x26};
  TEST_ASSERT_FALSE(rtc_codec::decode(sec60, t));
  const rtc_codec::Registers hour24 = {0x00, 0x00, 0x24, 1, 0x01, 0x01, 0x26};
  TEST_ASSERT_FALSE(rtc_codec::decode(hour24, t));
  const rtc_codec::Registers month13 = {0x00, 0x00, 0x00, 1, 0x01, 0x13, 0x26};
  TEST_ASSERT_FALSE(rtc_codec::decode(month13, t));
  const rtc_codec::Registers april31 = {0x00, 0x00, 0x00, 1, 0x31, 0x04, 0x26};
  TEST_ASSERT_FALSE(rtc_codec::decode(april31, t));
  const rtc_codec::Registers feb29 = {0x00, 0x00, 0x00, 1, 0x29, 0x02, 0x27};  // 2027 no es bisiesto
  TEST_ASSERT_FALSE(rtc_codec::decode(feb29, t));
  const rtc_codec::Registers day0 = {0x00, 0x00, 0x00, 1, 0x00, 0x01, 0x26};
  TEST_ASSERT_FALSE(rtc_codec::decode(day0, t));
  const rtc_codec::Registers century = {0x00, 0x00, 0x00, 1, 0x01, 0x81, 0x00};  // 2100
  TEST_ASSERT_FALSE(rtc_codec::decode(century, t));
}

static void test_round_trip() {
  // Recorre ~100 años a saltos irregulares: encode y decode deben ser inversas.
  for (int64_t t = 946684800; t < 4102444800; t += 7777777) {
    rtc_codec::Registers r;
    int64_t back = 0;
    TEST_ASSERT_TRUE(rtc_codec::encode(t, r));
    TEST_ASSERT_TRUE(rtc_codec::decode(r, back));
    TEST_ASSERT_EQUAL_INT64(t, back);
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_encode_known_dates);
  RUN_TEST(test_encode_out_of_range);
  RUN_TEST(test_decode_known_dates);
  RUN_TEST(test_decode_12_hour_mode);
  RUN_TEST(test_decode_rejects_impossible_registers);
  RUN_TEST(test_round_trip);
  return UNITY_END();
}
