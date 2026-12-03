// Pruebas de PulseSequencer: pulsos de abrir/cerrar del par de salidas.
#include <unity.h>

#include "PulseSequencer.h"

void setUp() {}
void tearDown() {}

namespace {
using Seq = PulseSequencer;
constexpr ActuatorCommand kOpen = ActuatorCommand::Open;
constexpr ActuatorCommand kClose = ActuatorCommand::Close;

Seq::Timing relay(uint32_t ms) {
  Seq::Timing t;
  t.durationMs = ms;
  return t;
}

void assertLevels(uint16_t open, uint16_t close, const Seq::Levels &l) {
  TEST_ASSERT_EQUAL_UINT16(open, l.open);
  TEST_ASSERT_EQUAL_UINT16(close, l.close);
}
}  // namespace

static void test_timing_from_settings() {
  PairOutputSettings p;  // por defecto: relé, 5,0 s, mismo tiempo
  Seq::Timing t = Seq::timingFor(p, kOpen);
  TEST_ASSERT_EQUAL_UINT32(5000, t.durationMs);
  TEST_ASSERT_EQUAL_UINT32(0, t.rampMs);
  TEST_ASSERT_EQUAL_UINT16(1000, t.level);

  p.openTenths = 12;    // 1,2 s
  p.closeTenths = 345;  // 34,5 s (no se usa mientras sameTime)
  TEST_ASSERT_EQUAL_UINT32(1200, Seq::timingFor(p, kClose).durationMs);
  p.sameTime = false;
  TEST_ASSERT_EQUAL_UINT32(34500, Seq::timingFor(p, kClose).durationMs);
  TEST_ASSERT_EQUAL_UINT32(1200, Seq::timingFor(p, kOpen).durationMs);

  p.pwmRampMs = 300;  // en modo relé no hay rampa ni ciclo útil
  p.pwmDutyPercent = 40;
  TEST_ASSERT_EQUAL_UINT32(0, Seq::timingFor(p, kOpen).rampMs);
  TEST_ASSERT_EQUAL_UINT16(1000, Seq::timingFor(p, kOpen).level);
  p.kind = OutputKind::Pwm;
  t = Seq::timingFor(p, kOpen);
  TEST_ASSERT_EQUAL_UINT32(300, t.rampMs);
  TEST_ASSERT_EQUAL_UINT16(400, t.level);
}

static void test_relay_pulse_turns_off_by_itself() {
  Seq s;
  assertLevels(0, 0, s.update(0));
  s.start(kOpen, relay(5000), 1000);
  TEST_ASSERT_EQUAL(Seq::Phase::Pulsing, s.phase());
  TEST_ASSERT_EQUAL(kOpen, s.active());
  assertLevels(1000, 0, s.update(1000));
  TEST_ASSERT_EQUAL_UINT32(1, s.remainingMs(5999));
  assertLevels(1000, 0, s.update(5999));
  assertLevels(0, 0, s.update(6000));  // 5 s exactos
  TEST_ASSERT_EQUAL(Seq::Phase::Idle, s.phase());
  TEST_ASSERT_EQUAL(ActuatorCommand::None, s.active());
  TEST_ASSERT_EQUAL_UINT32(0, s.remainingMs(6000));

  s.start(kClose, relay(100), 7000);  // mucho después: sin tiempo muerto
  assertLevels(0, 1000, s.update(7000));
  assertLevels(0, 0, s.update(7100));
}

static void test_pwm_ramp_inside_pulse() {
  Seq s;
  Seq::Timing t;
  t.durationMs = 1000;
  t.rampMs = 200;
  t.level = 800;  // 80 %
  s.start(kClose, t, 0);
  assertLevels(0, 0, s.update(0));      // empieza en 0
  assertLevels(0, 400, s.update(100));  // mitad de la subida
  assertLevels(0, 800, s.update(200));  // régimen
  assertLevels(0, 800, s.update(800));  // empieza la bajada
  assertLevels(0, 400, s.update(900));  // mitad de la bajada
  assertLevels(0, 4, s.update(999));
  assertLevels(0, 0, s.update(1000));   // fin
  TEST_ASSERT_EQUAL(Seq::Phase::Idle, s.phase());
}

static void test_opposite_order_cuts_and_waits_dead_time() {
  Seq s;
  s.start(kOpen, relay(5000), 0);
  assertLevels(1000, 0, s.update(400));
  s.start(kClose, relay(1000), 500);  // contraria a mitad del pulso
  TEST_ASSERT_EQUAL(Seq::Phase::DeadTime, s.phase());
  TEST_ASSERT_EQUAL(kClose, s.active());
  TEST_ASSERT_EQUAL_UINT32(200 + 1000, s.remainingMs(500));
  assertLevels(0, 0, s.update(500));  // cortado al instante
  assertLevels(0, 0, s.update(699));  // tiempo muerto
  assertLevels(0, 1000, s.update(700));
  assertLevels(0, 1000, s.update(1699));
  assertLevels(0, 0, s.update(1700));  // 1 s desde que empezó
}

static void test_opposite_right_after_end_waits_dead_time() {
  Seq s;
  s.start(kOpen, relay(1000), 0);
  assertLevels(0, 0, s.update(1000));  // terminó solo
  s.start(kClose, relay(1000), 1050);
  TEST_ASSERT_EQUAL(Seq::Phase::DeadTime, s.phase());
  assertLevels(0, 0, s.update(1199));
  assertLevels(0, 1000, s.update(1200));

  // Misma dirección justo después de terminar: no necesita tiempo muerto.
  Seq again;
  again.start(kOpen, relay(1000), 0);
  again.update(1000);
  again.start(kOpen, relay(1000), 1010);
  assertLevels(1000, 0, again.update(1010));
}

static void test_same_direction_is_ignored_while_pulsing() {
  Seq s;
  s.start(kOpen, relay(1000), 0);
  s.start(kOpen, relay(9000), 600);  // no se alarga ni se reinicia
  TEST_ASSERT_EQUAL_UINT32(400, s.remainingMs(600));
  assertLevels(0, 0, s.update(1000));
}

static void test_return_during_dead_time() {
  Seq s;
  s.start(kOpen, relay(5000), 0);
  s.start(kClose, relay(1000), 100);  // corta abrir: espera tiempo muerto
  s.start(kOpen, relay(2000), 150);   // vuelve a abrir: es la salida que se apagó, sin espera
  TEST_ASSERT_EQUAL(Seq::Phase::Pulsing, s.phase());
  assertLevels(1000, 0, s.update(150));
  assertLevels(0, 0, s.update(2150));
}

static void test_stop_cuts_and_drops_queue() {
  Seq s;
  s.start(kOpen, relay(5000), 0);
  s.start(kClose, relay(1000), 100);  // en espera
  s.stop(120);
  TEST_ASSERT_EQUAL(Seq::Phase::Idle, s.phase());
  assertLevels(0, 0, s.update(400));  // el cierre en espera se descartó

  Seq t;
  t.start(kClose, relay(5000), 0);
  t.stop(100);  // deshabilitado a mitad del pulso
  assertLevels(0, 0, t.update(100));
  t.start(kOpen, relay(1000), 150);  // la contraria sigue respetando el tiempo muerto
  assertLevels(0, 0, t.update(299));
  assertLevels(1000, 0, t.update(300));
}

static void test_never_both_outputs_on() {
  Seq s;
  // Órdenes alternas cada poco tiempo: en ningún instante pueden estar las dos encendidas.
  for (uint32_t now = 0; now < 20000; now += 10) {
    if (now % 370 == 0) s.start(kOpen, relay(500), now);
    if (now % 530 == 0) s.start(kClose, relay(300), now);
    const Seq::Levels l = s.update(now);
    TEST_ASSERT_TRUE(l.open == 0 || l.close == 0);
  }
}

static void test_millis_wraparound() {
  Seq s;
  const uint32_t start = 0xFFFFFF00u;  // 256 ms antes de que millis() vuelva a 0
  s.start(kOpen, relay(1000), start);
  assertLevels(1000, 0, s.update(start + 500));  // ya dio la vuelta
  assertLevels(1000, 0, s.update(start + 999));
  assertLevels(0, 0, s.update(start + 1000));
}

// --- Orden contraria según el modo (ReverseMode) ---

static void test_wait_mode_queues_opposite_until_end() {
  Seq s;
  s.resetAt(kClose);
  s.start(kOpen, relay(5000), 0, ReverseMode::Wait);
  s.start(kClose, relay(5000), 3000, ReverseMode::Wait);  // a mitad: se guarda
  TEST_ASSERT_EQUAL(Seq::Phase::Pulsing, s.phase());
  TEST_ASSERT_EQUAL(kOpen, s.active());
  TEST_ASSERT_EQUAL(kClose, s.queued());
  assertLevels(1000, 0, s.update(4999));  // la apertura sigue entera
  assertLevels(0, 0, s.update(5000));     // terminó: tiempo muerto antes de cerrar
  TEST_ASSERT_EQUAL(Seq::Phase::DeadTime, s.phase());
  TEST_ASSERT_EQUAL(kClose, s.active());
  TEST_ASSERT_EQUAL(ActuatorCommand::None, s.queued());
  assertLevels(0, 0, s.update(5199));
  assertLevels(0, 1000, s.update(5200));   // cierre completo
  assertLevels(0, 1000, s.update(10199));
  assertLevels(0, 0, s.update(10200));
  TEST_ASSERT_EQUAL(kClose, s.endpoint());
  TEST_ASSERT_EQUAL_UINT32(0, s.travelMs());
}

static void test_wait_mode_same_direction_cancels_queue() {
  Seq s;
  s.resetAt(kClose);
  s.start(kOpen, relay(5000), 0, ReverseMode::Wait);
  s.start(kClose, relay(5000), 1000, ReverseMode::Wait);
  s.start(kOpen, relay(5000), 2000, ReverseMode::Wait);  // se arrepiente: anula el cierre
  TEST_ASSERT_EQUAL(ActuatorCommand::None, s.queued());
  TEST_ASSERT_EQUAL_UINT32(3000, s.remainingMs(2000));  // no se alarga
  assertLevels(0, 0, s.update(5000));
  assertLevels(0, 0, s.update(5300));
  TEST_ASSERT_EQUAL(Seq::Phase::Idle, s.phase());
  TEST_ASSERT_EQUAL(kOpen, s.endpoint());
}

static void test_wait_mode_back_to_reached_end_needs_no_pulse() {
  Seq s;
  s.resetAt(kClose);
  s.start(kOpen, relay(1000), 0, ReverseMode::Wait);
  s.start(kClose, relay(1000), 500, ReverseMode::Wait);
  assertLevels(0, 0, s.update(1000));  // abrió entera; el cierre espera el tiempo muerto
  TEST_ASSERT_EQUAL(Seq::Phase::DeadTime, s.phase());
  s.start(kOpen, relay(1000), 1100, ReverseMode::Wait);  // ya está abierta: nada que hacer
  TEST_ASSERT_EQUAL(Seq::Phase::Idle, s.phase());
  assertLevels(0, 0, s.update(1300));
  assertLevels(0, 0, s.update(3000));
}

static void test_return_mode_goes_back_elapsed_time() {
  Seq s;
  s.resetAt(kClose);
  s.start(kOpen, relay(5000), 0, ReverseMode::Return);
  assertLevels(1000, 0, s.update(3000));
  s.start(kClose, relay(8000), 3000, ReverseMode::Return);  // llevaba 3 s abriendo
  TEST_ASSERT_EQUAL(Seq::Phase::DeadTime, s.phase());
  TEST_ASSERT_EQUAL_UINT32(3000, s.pulseMs());  // no los 8 s del cierre completo
  TEST_ASSERT_EQUAL_UINT32(200 + 3000, s.remainingMs(3000));
  assertLevels(0, 0, s.update(3199));
  assertLevels(0, 1000, s.update(3200));
  assertLevels(0, 1000, s.update(6199));
  assertLevels(0, 0, s.update(6200));
  TEST_ASSERT_EQUAL(kClose, s.endpoint());
  TEST_ASSERT_EQUAL_UINT32(0, s.travelMs());
}

static void test_return_mode_nested_reversals_keep_travel() {
  Seq s;
  s.resetAt(kClose);
  s.start(kOpen, relay(5000), 0, ReverseMode::Return);
  s.start(kClose, relay(5000), 3000, ReverseMode::Return);  // 3 s abierto: vuelve 3 s
  assertLevels(0, 1000, s.update(3200));
  s.start(kOpen, relay(5000), 4200, ReverseMode::Return);   // 1 s cerrando: quedan 2 s abiertos
  TEST_ASSERT_EQUAL_UINT32(2000, s.travelMs());
  TEST_ASSERT_EQUAL_UINT32(3000, s.pulseMs());  // 5 s completos - 2 s ya abiertos
  assertLevels(0, 0, s.update(4399));
  assertLevels(1000, 0, s.update(4400));
  assertLevels(1000, 0, s.update(7399));
  assertLevels(0, 0, s.update(7400));
  TEST_ASSERT_EQUAL(kOpen, s.endpoint());
  TEST_ASSERT_EQUAL_UINT32(0, s.travelMs());
}

static void test_return_mode_without_known_end_uses_full_pulse() {
  Seq s;  // sin resetAt: no se sabe dónde está
  s.start(kOpen, relay(5000), 0, ReverseMode::Return);
  s.start(kClose, relay(5000), 1000, ReverseMode::Return);
  TEST_ASSERT_EQUAL_UINT32(5000, s.pulseMs());
}

static void test_cut_mode_gives_full_pulse() {
  Seq s;
  s.resetAt(kClose);
  s.start(kOpen, relay(5000), 0, ReverseMode::Cut);
  s.start(kClose, relay(5000), 1000, ReverseMode::Cut);
  TEST_ASSERT_EQUAL(Seq::Phase::DeadTime, s.phase());
  TEST_ASSERT_EQUAL_UINT32(5000, s.pulseMs());
  assertLevels(0, 0, s.update(1000));
  assertLevels(0, 1000, s.update(1200));
  assertLevels(0, 0, s.update(6200));
  TEST_ASSERT_EQUAL(kClose, s.endpoint());
}

static void test_stop_keeps_travel_for_return() {
  Seq s;
  s.resetAt(kClose);
  s.start(kOpen, relay(5000), 0, ReverseMode::Return);
  s.stop(2000);  // deshabilitado a los 2 s
  TEST_ASSERT_EQUAL(kClose, s.endpoint());
  TEST_ASSERT_EQUAL_UINT32(2000, s.travelMs());
  s.start(kClose, relay(5000), 3000, ReverseMode::Return);
  TEST_ASSERT_EQUAL(Seq::Phase::Pulsing, s.phase());  // tiempo muerto ya cumplido
  TEST_ASSERT_EQUAL_UINT32(2000, s.pulseMs());
}

static void test_return_short_pwm_pulse_is_a_lower_triangle() {
  Seq s;
  s.resetAt(kClose);
  Seq::Timing pwm;
  pwm.durationMs = 5000;
  pwm.rampMs = 500;
  pwm.level = 1000;
  s.start(kOpen, pwm, 0, ReverseMode::Return);
  s.start(kClose, pwm, 400, ReverseMode::Return);  // aún subiendo: vuelve 400 ms
  TEST_ASSERT_EQUAL_UINT32(400, s.pulseMs());
  s.update(600);                           // empieza tras el tiempo muerto
  assertLevels(0, 400, s.update(800));     // a mitad: min(subida, bajada) = 200/500
  assertLevels(0, 0, s.update(1000));
}

static void test_never_both_outputs_on_any_mode() {
  const ReverseMode modes[] = {ReverseMode::Wait, ReverseMode::Return, ReverseMode::Cut};
  for (ReverseMode mode : modes) {
    Seq s;
    s.resetAt(kClose);
    ActuatorCommand last = ActuatorCommand::None;
    uint32_t lastOffMs = 0;
    for (uint32_t now = 0; now < 30000; now += 10) {
      if (now % 370 == 0) s.start(kOpen, relay(900), now, mode);
      if (now % 530 == 0) s.start(kClose, relay(700), now, mode);
      const Seq::Levels l = s.update(now);
      TEST_ASSERT_TRUE(l.open == 0 || l.close == 0);
      // Cambio de salida: al menos el tiempo muerto con las dos apagadas.
      const ActuatorCommand on = l.open ? kOpen : (l.close ? kClose : ActuatorCommand::None);
      if (on != ActuatorCommand::None) {
        if (last != ActuatorCommand::None && on != last) {
          TEST_ASSERT_TRUE(now - lastOffMs >= Seq::kDeadTimeMs);
        }
        last = on;
        lastOffMs = now + 10;  // si en la próxima vuelta está apagada, se apagó entre medias
      }
    }
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_timing_from_settings);
  RUN_TEST(test_relay_pulse_turns_off_by_itself);
  RUN_TEST(test_pwm_ramp_inside_pulse);
  RUN_TEST(test_opposite_order_cuts_and_waits_dead_time);
  RUN_TEST(test_opposite_right_after_end_waits_dead_time);
  RUN_TEST(test_same_direction_is_ignored_while_pulsing);
  RUN_TEST(test_return_during_dead_time);
  RUN_TEST(test_stop_cuts_and_drops_queue);
  RUN_TEST(test_never_both_outputs_on);
  RUN_TEST(test_millis_wraparound);
  RUN_TEST(test_wait_mode_queues_opposite_until_end);
  RUN_TEST(test_wait_mode_same_direction_cancels_queue);
  RUN_TEST(test_wait_mode_back_to_reached_end_needs_no_pulse);
  RUN_TEST(test_return_mode_goes_back_elapsed_time);
  RUN_TEST(test_return_mode_nested_reversals_keep_travel);
  RUN_TEST(test_return_mode_without_known_end_uses_full_pulse);
  RUN_TEST(test_cut_mode_gives_full_pulse);
  RUN_TEST(test_stop_keeps_travel_for_return);
  RUN_TEST(test_return_short_pwm_pulse_is_a_lower_triangle);
  RUN_TEST(test_never_both_outputs_on_any_mode);
  return UNITY_END();
}
