// Pruebas de LedRules: color y ritmo del LED según alarma, apertura, puerta y botón.
#include <unity.h>

#include <initializer_list>

#include "LedRules.h"

using led_rules::ButtonStage;
using led_rules::Color;
using led_rules::Inputs;
using led_rules::Pattern;

void setUp() {}
void tearDown() {}

namespace {

// Estado normal (ya pasada la prueba del arranque).
Inputs state(bool alarm, bool open, bool sensorEnabled, bool doorClosed) {
  Inputs in;
  in.sinceBootMs = 10000;
  in.alarm = alarm;
  in.open = open;
  in.sensorEnabled = sensorEnabled;
  in.doorClosed = doorClosed;
  return in;
}

void expect(const Inputs &in, Color color, Pattern pattern) {
  const led_rules::Output out = led_rules::decide(in);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(color), static_cast<int>(out.color));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(pattern), static_cast<int>(out.pattern));
  TEST_ASSERT_NOT_NULL(out.meaning);
}

void test_table_with_sensor() {
  //                 alarma  abierto sensor cerrada
  expect(state(false, true, true, false), Color::Green, Pattern::Solid);
  expect(state(false, true, true, true), Color::Green, Pattern::SlowBlink);
  expect(state(false, false, true, true), Color::DimWhite, Pattern::Solid);
  expect(state(false, false, true, false), Color::Amber, Pattern::SlowBlink);
  expect(state(true, false, true, true), Color::Blue, Pattern::Solid);
  expect(state(true, true, true, true), Color::Magenta, Pattern::Solid);
  expect(state(true, true, true, false), Color::Red, Pattern::Solid);
  expect(state(true, false, true, false), Color::Red, Pattern::FastBlink);  // intrusión
}

void test_table_without_sensor_ignores_door() {
  for (bool door : {false, true}) {
    expect(state(false, true, false, door), Color::Green, Pattern::Solid);
    expect(state(false, false, false, door), Color::DimWhite, Pattern::Solid);
    expect(state(true, false, false, door), Color::Blue, Pattern::Solid);
    expect(state(true, true, false, door), Color::Magenta, Pattern::Solid);
  }
}

void test_moving_blinks_fast_with_table_color() {
  Inputs in = state(false, true, true, true);
  in.moving = true;
  expect(in, Color::Green, Pattern::FastBlink);
  in = state(true, false, true, true);
  in.moving = true;
  expect(in, Color::Blue, Pattern::FastBlink);
}

void test_close_pending_beats_table_and_movement() {
  Inputs in = state(true, true, true, false);
  in.closePending = true;
  in.moving = true;
  expect(in, Color::Amber, Pattern::Solid);
}

void test_night_turns_off_but_not_the_button() {
  Inputs in = state(true, false, true, false);  // incluso la intrusión
  in.night = true;
  expect(in, Color::Off, Pattern::Solid);
  in.button = ButtonStage::Holding;
  expect(in, Color::Yellow, Pattern::SlowBlink);
}

void test_button_stages() {
  Inputs in = state(false, true, false, false);
  in.closePending = true;
  in.button = ButtonStage::Holding;
  expect(in, Color::Yellow, Pattern::SlowBlink);
  in.button = ButtonStage::WifiReady;
  expect(in, Color::Yellow, Pattern::Solid);
  in.button = ButtonStage::AllReady;
  expect(in, Color::Red, Pattern::Solid);
}

void test_boot_sequence_then_normal() {
  Inputs in = state(false, true, false, false);
  in.button = ButtonStage::AllReady;  // la prueba va antes que todo
  in.sinceBootMs = 0;
  expect(in, Color::Red, Pattern::Solid);
  in.sinceBootMs = 299;
  expect(in, Color::Red, Pattern::Solid);
  in.sinceBootMs = 300;
  expect(in, Color::Green, Pattern::Solid);
  in.sinceBootMs = 600;
  expect(in, Color::Blue, Pattern::Solid);
  in.sinceBootMs = 900;
  in.button = ButtonStage::Idle;
  expect(in, Color::Green, Pattern::Solid);
}

void test_night_window() {
  // 23:00-07:00 cruza la medianoche.
  TEST_ASSERT_TRUE(led_rules::inNightWindow(23 * 60, 23 * 60, 7 * 60));
  TEST_ASSERT_TRUE(led_rules::inNightWindow(0, 23 * 60, 7 * 60));
  TEST_ASSERT_TRUE(led_rules::inNightWindow(7 * 60 - 1, 23 * 60, 7 * 60));
  TEST_ASSERT_FALSE(led_rules::inNightWindow(7 * 60, 23 * 60, 7 * 60));
  TEST_ASSERT_FALSE(led_rules::inNightWindow(12 * 60, 23 * 60, 7 * 60));
  TEST_ASSERT_FALSE(led_rules::inNightWindow(23 * 60 - 1, 23 * 60, 7 * 60));
  // 01:00-05:00 en el mismo día.
  TEST_ASSERT_TRUE(led_rules::inNightWindow(60, 60, 300));
  TEST_ASSERT_FALSE(led_rules::inNightWindow(300, 60, 300));
  TEST_ASSERT_FALSE(led_rules::inNightWindow(0, 60, 300));
  // Inicio = fin: nunca.
  TEST_ASSERT_FALSE(led_rules::inNightWindow(100, 100, 100));
}

void test_colors_are_distinct() {
  const Color all[] = {Color::Red, Color::Amber, Color::Yellow, Color::Green,
                       Color::Blue, Color::Magenta, Color::DimWhite};
  for (Color a : all) {
    for (Color b : all) {
      if (a == b) continue;
      const led_rules::Rgb x = led_rules::rgb(a);
      const led_rules::Rgb y = led_rules::rgb(b);
      TEST_ASSERT_FALSE(x.r == y.r && x.g == y.g && x.b == y.b);
    }
  }
  const led_rules::Rgb off = led_rules::rgb(Color::Off);
  TEST_ASSERT_EQUAL_UINT8(0, off.r + off.g + off.b);
}

}  // namespace

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_table_with_sensor);
  RUN_TEST(test_table_without_sensor_ignores_door);
  RUN_TEST(test_moving_blinks_fast_with_table_color);
  RUN_TEST(test_close_pending_beats_table_and_movement);
  RUN_TEST(test_night_turns_off_but_not_the_button);
  RUN_TEST(test_button_stages);
  RUN_TEST(test_boot_sequence_then_normal);
  RUN_TEST(test_night_window);
  RUN_TEST(test_colors_are_distinct);
  return UNITY_END();
}
