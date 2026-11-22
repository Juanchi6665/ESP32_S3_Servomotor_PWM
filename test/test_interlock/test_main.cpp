// Pruebas de CloseInterlock: cierres que esperan al sensor de cierre (GPIO5).
#include <unity.h>

#include "CloseInterlock.h"

void setUp() {}
void tearDown() {}

namespace {
constexpr size_t kServo = static_cast<size_t>(ActuatorId::Servo);
constexpr size_t kRelays = static_cast<size_t>(ActuatorId::Relay1);
}  // namespace

static void test_close_allowed() {
  TEST_ASSERT_TRUE(CloseInterlock::closeAllowed(false, false));  // sensor deshabilitado: siempre
  TEST_ASSERT_TRUE(CloseInterlock::closeAllowed(false, true));
  TEST_ASSERT_TRUE(CloseInterlock::closeAllowed(true, true));    // habilitado y activado
  TEST_ASSERT_FALSE(CloseInterlock::closeAllowed(true, false));  // habilitado y NO activado
}

static void test_pending_waits_for_sensor() {
  CloseInterlock lock;
  const char *sources[kCommandableCount];
  TEST_ASSERT_FALSE(lock.anyPending());
  lock.defer(kServo, "horario");
  TEST_ASSERT_TRUE(lock.isPending(kServo));
  TEST_ASSERT_FALSE(lock.isPending(kRelays));

  // Sensor aún no activado: no se entrega nada y sigue pendiente.
  TEST_ASSERT_FALSE(lock.release(false, sources));
  TEST_ASSERT_TRUE(lock.isPending(kServo));

  // Se activa: se entrega con su origen y deja de estar pendiente.
  TEST_ASSERT_TRUE(lock.release(true, sources));
  TEST_ASSERT_EQUAL_STRING("horario", sources[kServo]);
  TEST_ASSERT_NULL(sources[kRelays]);
  TEST_ASSERT_FALSE(lock.anyPending());
  TEST_ASSERT_FALSE(lock.release(true, sources));  // no se repite
}

static void test_open_cancels_pending() {
  CloseInterlock lock;
  const char *sources[kCommandableCount];
  lock.defer(kServo, "web");
  lock.defer(kRelays, "entrada 1");
  lock.cancel(kServo);  // llegó una orden de abrir el servo
  TEST_ASSERT_FALSE(lock.isPending(kServo));
  TEST_ASSERT_TRUE(lock.release(true, sources));
  TEST_ASSERT_NULL(sources[kServo]);
  TEST_ASSERT_EQUAL_STRING("entrada 1", sources[kRelays]);
}

static void test_latest_request_wins_and_bad_index_ignored() {
  CloseInterlock lock;
  const char *sources[kCommandableCount];
  lock.defer(kRelays, "web");
  lock.defer(kRelays, "horario");  // otra petición mientras espera: se recuerda la última
  lock.defer(7, "web");            // índice fuera de rango: ignorado
  TEST_ASSERT_FALSE(lock.isPending(7));
  TEST_ASSERT_TRUE(lock.release(true, sources));
  TEST_ASSERT_EQUAL_STRING("horario", sources[kRelays]);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_close_allowed);
  RUN_TEST(test_pending_waits_for_sensor);
  RUN_TEST(test_open_cancels_pending);
  RUN_TEST(test_latest_request_wins_and_bad_index_ignored);
  return UNITY_END();
}
