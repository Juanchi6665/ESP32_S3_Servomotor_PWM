// Pruebas de FormParser: validación estricta de los campos que llegan de la web.
#include <unity.h>

#include <cstdint>
#include <cstring>

#include "FormParser.h"

void setUp() {}
void tearDown() {}

static void test_parse_unsigned() {
  uint64_t v = 0;
  TEST_ASSERT_TRUE(form::parseUnsigned("360", 3, 360, v));
  TEST_ASSERT_EQUAL_UINT64(360, v);
  TEST_ASSERT_FALSE(form::parseUnsigned("361", 3, 360, v));    // fuera de rango
  TEST_ASSERT_FALSE(form::parseUnsigned("1000", 3, 9999, v));  // demasiadas cifras
  TEST_ASSERT_FALSE(form::parseUnsigned("12a", 3, 999, v));    // no solo dígitos
  TEST_ASSERT_FALSE(form::parseUnsigned("-1", 3, 999, v));
  TEST_ASSERT_FALSE(form::parseUnsigned(" 1", 3, 999, v));
  TEST_ASSERT_FALSE(form::parseUnsigned("", 3, 999, v));
  TEST_ASSERT_FALSE(form::parseUnsigned("99999999999999999999", 25, UINT64_MAX, v));  // 20 cifras
}

static void test_parse_signed() {
  int64_t v = 0;
  TEST_ASSERT_TRUE(form::parseSigned("-180", 3, -720, 840, v));
  TEST_ASSERT_EQUAL_INT64(-180, v);
  TEST_ASSERT_TRUE(form::parseSigned("840", 3, -720, 840, v));
  TEST_ASSERT_FALSE(form::parseSigned("-721", 3, -720, 840, v));
  TEST_ASSERT_FALSE(form::parseSigned("-", 3, -720, 840, v));
  TEST_ASSERT_FALSE(form::parseSigned("+5", 3, -720, 840, v));
}

static void test_parse_clock() {
  uint16_t m = 0;
  TEST_ASSERT_TRUE(form::parseClock("08:30", m));
  TEST_ASSERT_EQUAL_UINT16(510, m);
  TEST_ASSERT_TRUE(form::parseClock("23:59", m));
  TEST_ASSERT_EQUAL_UINT16(1439, m);
  TEST_ASSERT_FALSE(form::parseClock("24:00", m));
  TEST_ASSERT_FALSE(form::parseClock("12:60", m));
  TEST_ASSERT_FALSE(form::parseClock("8:30", m));
  TEST_ASSERT_FALSE(form::parseClock("08-30", m));
}

static void test_parse_date_list() {
  uint32_t dates[3] = {};
  size_t count = 99;
  TEST_ASSERT_TRUE(form::parseDateList("", dates, 3, count));
  TEST_ASSERT_EQUAL(0, count);
  TEST_ASSERT_TRUE(form::parseDateList("2026-01-01,2026-12-31", dates, 3, count));
  TEST_ASSERT_EQUAL(2, count);
  TEST_ASSERT_EQUAL_UINT32(20260101, dates[0]);
  TEST_ASSERT_EQUAL_UINT32(20261231, dates[1]);
  TEST_ASSERT_FALSE(form::parseDateList("2026-1-01", dates, 3, count));
  TEST_ASSERT_FALSE(form::parseDateList("2026/01/01", dates, 3, count));
  TEST_ASSERT_FALSE(form::parseDateList("2026-01-01,2026-01-02,2026-01-03,2026-01-04", dates, 3, count));
}

static void test_url_decode() {
  char ok[] = "a%2Cb+c%41%c3%b1";
  TEST_ASSERT_TRUE(form::urlDecodeInPlace(ok));
  TEST_ASSERT_EQUAL_STRING("a,b cA\xc3\xb1", ok);  // "ñ" en UTF-8
  char nul[] = "a%00b";
  TEST_ASSERT_FALSE(form::urlDecodeInPlace(nul));  // byte nulo incrustado
  char cut[] = "a%4";
  TEST_ASSERT_FALSE(form::urlDecodeInPlace(cut));
  char bad[] = "a%zz";
  TEST_ASSERT_FALSE(form::urlDecodeInPlace(bad));
}

static void test_parse_flag() {
  bool f = false;
  TEST_ASSERT_TRUE(form::parseFlag("1", f));
  TEST_ASSERT_TRUE(f);
  TEST_ASSERT_TRUE(form::parseFlag("0", f));
  TEST_ASSERT_FALSE(f);
  TEST_ASSERT_FALSE(form::parseFlag("true", f));
  TEST_ASSERT_FALSE(form::parseFlag("", f));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_parse_unsigned);
  RUN_TEST(test_parse_signed);
  RUN_TEST(test_parse_clock);
  RUN_TEST(test_parse_date_list);
  RUN_TEST(test_url_decode);
  RUN_TEST(test_parse_flag);
  return UNITY_END();
}
