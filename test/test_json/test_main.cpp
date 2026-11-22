// Pruebas de JsonWriter: estructura, comas y escape de textos hostiles.
#include <unity.h>

#include <string>

#include "JsonWriter.h"

void setUp() {}
void tearDown() {}

// Destino de prueba: acumula el JSON en una cadena.
class StringJsonWriter : public JsonWriter {
 public:
  std::string out;

 protected:
  bool write(const char *data, size_t len) override {
    out.append(data, len);
    return true;
  }
};

// Destino que falla: comprueba que el error se propaga.
class FailingJsonWriter : public JsonWriter {
 protected:
  bool write(const char *, size_t) override { return false; }
};

static void test_structure() {
  StringJsonWriter w;
  w.beginObject();
  w.string("a", "x");
  w.number("n", -42);
  w.boolean("b", true);
  w.beginArray("l");
  w.item("1");
  w.item("2");
  w.end();
  w.beginObject("o");
  w.end();
  w.string("nul", nullptr);
  w.end();
  TEST_ASSERT_TRUE(w.finish());
  TEST_ASSERT_EQUAL_STRING("{\"a\":\"x\",\"n\":-42,\"b\":true,\"l\":[\"1\",\"2\"],\"o\":{},\"nul\":\"\"}",
                           w.out.c_str());
}

static void test_escapes_hostile_text() {
  // Un SSID puede contener cualquier cosa: comillas, barras, HTML, controles.
  StringJsonWriter w;
  w.beginObject();
  w.string("ssid", "\"};alert(1)//<script>&\\\n\x7f");
  w.end();
  TEST_ASSERT_TRUE(w.finish());
  TEST_ASSERT_EQUAL_STRING(
      "{\"ssid\":\"\\\"};alert(1)//\\u003cscript\\u003e\\u0026\\\\\\u000a\\u007f\"}", w.out.c_str());
}

static void test_large_output_crosses_buffer() {
  StringJsonWriter w;
  std::string expected = "[";
  w.beginArray();
  for (int i = 0; i < 100; ++i) {
    w.item("2026-01-01");
    expected += (i == 0 ? "\"2026-01-01\"" : ",\"2026-01-01\"");
  }
  w.end();
  expected += "]";
  TEST_ASSERT_TRUE(w.finish());
  TEST_ASSERT_EQUAL_STRING(expected.c_str(), w.out.c_str());
}

static void test_detects_misuse() {
  StringJsonWriter unclosed;
  unclosed.beginObject();
  TEST_ASSERT_FALSE(unclosed.finish());

  StringJsonWriter extraEnd;
  extraEnd.end();
  TEST_ASSERT_FALSE(extraEnd.finish());

  FailingJsonWriter failing;
  failing.beginObject();
  failing.end();
  TEST_ASSERT_FALSE(failing.finish());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_structure);
  RUN_TEST(test_escapes_hostile_text);
  RUN_TEST(test_large_output_crosses_buffer);
  RUN_TEST(test_detects_misuse);
  return UNITY_END();
}
