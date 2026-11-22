// Pruebas de InputRules: qué orden recibe cada actuador cuando una entrada cambia.
#include <unity.h>

#include "InputRules.h"

void setUp() {}
void tearDown() {}

namespace {
constexpr bool kRose = true;   // pasó a ALTO
constexpr bool kFell = false;  // pasó a BAJO

InputBinding binding(ActuatorCommand action, InputMode mode) {
  InputBinding b;
  b.action = action;
  b.mode = mode;
  return b;
}
}  // namespace

static void test_unbound_does_nothing() {
  const InputBinding none;  // por defecto: sin asociar
  TEST_ASSERT_EQUAL(ActuatorCommand::None, input_rules::commandOnEdge(none, kRose));
  TEST_ASSERT_EQUAL(ActuatorCommand::None, input_rules::commandOnEdge(none, kFell));
}

static void test_with_return_does_opposite_on_low() {
  // Como la antigua alarma: asociada a "Cerrar" -> ALTO cierra, BAJO abre.
  const InputBinding close = binding(ActuatorCommand::Close, InputMode::WithReturn);
  TEST_ASSERT_EQUAL(ActuatorCommand::Close, input_rules::commandOnEdge(close, kRose));
  TEST_ASSERT_EQUAL(ActuatorCommand::Open, input_rules::commandOnEdge(close, kFell));

  const InputBinding open = binding(ActuatorCommand::Open, InputMode::WithReturn);
  TEST_ASSERT_EQUAL(ActuatorCommand::Open, input_rules::commandOnEdge(open, kRose));
  TEST_ASSERT_EQUAL(ActuatorCommand::Close, input_rules::commandOnEdge(open, kFell));
}

static void test_high_only_ignores_low() {
  const InputBinding open = binding(ActuatorCommand::Open, InputMode::HighOnly);
  TEST_ASSERT_EQUAL(ActuatorCommand::Open, input_rules::commandOnEdge(open, kRose));
  TEST_ASSERT_EQUAL(ActuatorCommand::None, input_rules::commandOnEdge(open, kFell));
}

static void test_holidays_only() {
  InputSettings input{};
  input.holidaysOnly = true;
  TEST_ASSERT_TRUE(input_rules::isActive(input, true, true));     // hoy es fecha anulada
  TEST_ASSERT_FALSE(input_rules::isActive(input, true, false));   // día normal
  TEST_ASSERT_FALSE(input_rules::isActive(input, false, false));  // sin hora: no se sabe
  input.holidaysOnly = false;
  TEST_ASSERT_TRUE(input_rules::isActive(input, true, false));
  TEST_ASSERT_TRUE(input_rules::isActive(input, false, false));  // actúa aunque no haya hora
}

static void test_default_input1_is_old_alarm() {
  const Settings s;
  const InputSettings &in1 = s.inputs[0];
  TEST_ASSERT_TRUE(in1.holidaysOnly);
  TEST_ASSERT_EQUAL(ActuatorCommand::Close,
                    input_rules::commandOnEdge(in1.bindings[static_cast<int>(ActuatorId::Servo)], kRose));
  TEST_ASSERT_EQUAL(ActuatorCommand::Open,
                    input_rules::commandOnEdge(in1.bindings[static_cast<int>(ActuatorId::Servo)], kFell));
  TEST_ASSERT_EQUAL(ActuatorCommand::None,
                    input_rules::commandOnEdge(in1.bindings[static_cast<int>(ActuatorId::Relay1)], kRose));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_unbound_does_nothing);
  RUN_TEST(test_with_return_does_opposite_on_low);
  RUN_TEST(test_high_only_ignores_low);
  RUN_TEST(test_holidays_only);
  RUN_TEST(test_default_input1_is_old_alarm);
  return UNITY_END();
}
