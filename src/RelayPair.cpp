#include "RelayPair.h"

#include <driver/gpio.h>

#include "Log.h"

namespace {
constexpr char kKeyState[] = "pair";  // 1 = abierto (última orden: abrir)

void writeRelay(uint8_t pin, bool energized, bool activeLow) {
  // gpio_set_level escribe el registro de salida aunque el pin aún no sea
  // salida (digitalWrite antes de pinMode no escribe en el core 3.x).
  gpio_set_level(static_cast<gpio_num_t>(pin), energized != activeLow ? 1 : 0);
}

const char *kindName(OutputKind kind) { return kind == OutputKind::Pwm ? "PWM" : "rele"; }

const char *reverseName(ReverseMode mode) {
  switch (mode) {
    case ReverseMode::Return: return "volver lo recorrido";
    case ReverseMode::Cut: return "cortar y pulso completo";
    case ReverseMode::Wait:
    default: return "esperar al final";
  }
}
}  // namespace

RelayPair::RelayPair(uint8_t relay1Pin, uint8_t relay2Pin, SettingsStore &settings, const TimeKeeper &clock)
    : pin1_(relay1Pin), pin2_(relay2Pin), settings_(settings), clock_(clock) {}

void RelayPair::begin() {
  const Settings s = settings_.get();
  std::lock_guard<std::mutex> lock(mutex_);
  activeLow1_ = s.actuator(ActuatorId::Relay1).activeLow;
  activeLow2_ = s.actuator(ActuatorId::Relay2).activeLow;
  enabled_ = s.actuator(ActuatorId::Relay1).enabled;
  output_ = s.pairOutput;
  reverse_ = s.pairReverse;
  setupHardware(output_.kind, output_.pwmFrequencyHz);

  prefs_.begin(kNvsNamespace, false);
  // isKey() primero: leer una clave inexistente imprime un error del framework.
  open_ = prefs_.isKey(kKeyState) && prefs_.getUChar(kKeyState) == 1;
  last_ = {open_ ? DoorState::Open : DoorState::Closed, "arranque", 0};
  // Se supone que el motor está en el extremo de la última orden (sin pulso al arrancar).
  sequencer_.resetAt(open_ ? ActuatorCommand::Open : ActuatorCommand::Close);
  LOGI("rele",
       "%s (GPIO%u, abrir) / %s (GPIO%u, cerrar): %s, pulsos %u,%u s / %u,%u s, orden contraria: %s, "
       "ultimo estado %s%s",
       s.actuator(ActuatorId::Relay1).name, pin1_, s.actuator(ActuatorId::Relay2).name, pin2_,
       kindName(output_.kind), output_.openTenths / 10, output_.openTenths % 10,
       output_.closePulseTenths() / 10, output_.closePulseTenths() % 10, reverseName(reverse_),
       open_ ? "ABIERTO" : "CERRADO", enabled_ ? "" : " (deshabilitado)");
}

void RelayPair::update() {
  std::lock_guard<std::mutex> lock(mutex_);
  const ActuatorCommand before = sequencer_.active();
  const ActuatorCommand queued = sequencer_.queued();
  const PulseSequencer::Levels levels = sequencer_.update(millis());
  if (levels.open != levels_.open || levels.close != levels_.close) writeLevels(levels);
  const ActuatorCommand after = sequencer_.active();
  if (before != ActuatorCommand::None && after == ActuatorCommand::None) {
    LOGI("rele", "pulso terminado: salidas apagadas");
  } else if (queued != ActuatorCommand::None && after == queued) {
    LOGI("rele", "pulso terminado: ahora %s (orden guardada), pulso de %lu ms",
         queued == ActuatorCommand::Open ? "ABRIR" : "CERRAR", static_cast<unsigned long>(sequencer_.pulseMs()));
  }
}

void RelayPair::open(const char *source) {
  std::lock_guard<std::mutex> lock(mutex_);
  command(true, source);
}

void RelayPair::close(const char *source) {
  std::lock_guard<std::mutex> lock(mutex_);
  command(false, source);
}

DoorState RelayPair::state() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return open_ ? DoorState::Open : DoorState::Closed;
}

bool RelayPair::relay1Energized() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return levels_.open > 0;
}

bool RelayPair::relay2Energized() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return levels_.close > 0;
}

RelayPair::Status RelayPair::status() const {
  std::lock_guard<std::mutex> lock(mutex_);
  Status st;
  st.kind = hwKind_;
  st.pwmReady = pwmReady_;
  st.active = sequencer_.active();
  st.deadTime = sequencer_.phase() == PulseSequencer::Phase::DeadTime;
  st.queued = sequencer_.queued();
  st.mode = reverse_;
  st.remainingMs = sequencer_.remainingMs(millis());
  st.level1 = levels_.open;
  st.level2 = levels_.close;
  return st;
}

ActuatorAction RelayPair::lastAction() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return last_;
}

void RelayPair::applySettings() {
  const Settings s = settings_.get();
  std::lock_guard<std::mutex> lock(mutex_);
  activeLow1_ = s.actuator(ActuatorId::Relay1).activeLow;
  activeLow2_ = s.actuator(ActuatorId::Relay2).activeLow;
  const bool wasEnabled = enabled_;
  enabled_ = s.actuator(ActuatorId::Relay1).enabled;
  const PairOutputSettings &next = s.pairOutput;
  const bool hardwareChanged =
      next.kind != hwKind_ || (next.kind == OutputKind::Pwm && next.pwmFrequencyHz != hwHz_);
  output_ = next;  // tiempos, ciclo útil y rampa: valen para el PRÓXIMO pulso
  reverse_ = s.pairReverse;

  if (!enabled_ || hardwareChanged) {
    // Cortar antes de tocar los pines: nunca se reconfigura con una salida encendida.
    if (sequencer_.active() != ActuatorCommand::None) {
      LOGI("rele", "pulso cortado (%s)", !enabled_ ? "deshabilitado" : "cambio de tipo de salida");
    }
    sequencer_.stop(millis());
    writeLevels({});
  }
  if (hardwareChanged) {
    setupHardware(next.kind, next.pwmFrequencyHz);
  } else {
    writeLevels(levels_);  // por si cambió el nivel activo de un relé
  }
  if (wasEnabled != enabled_) LOGI("rele", "par %s", enabled_ ? "habilitado" : "deshabilitado: salidas apagadas");
}

void RelayPair::command(bool open, const char *source) {
  if (!enabled_) return;  // ActuatorBank ya lo filtra; por si acaso
  const ActuatorCommand cmd = open ? ActuatorCommand::Open : ActuatorCommand::Close;
  const uint32_t now = millis();
  // Misma dirección que el pulso en marcha: solo anula la orden guardada (Esperar).
  const bool alreadyRunning =
      sequencer_.phase() == PulseSequencer::Phase::Pulsing && sequencer_.active() == cmd;
  sequencer_.start(cmd, PulseSequencer::timingFor(output_, cmd), now, reverse_);
  writeLevels(sequencer_.update(now));
  if (open != open_) {
    open_ = open;
    prefs_.putUChar(kKeyState, open ? 1 : 0);  // solo si cambia (la flash se desgasta)
  }
  last_ = {open ? DoorState::Open : DoorState::Closed, source, clock_.utcNow()};
  const char *verb = open ? "ABRIR" : "CERRAR";
  if (alreadyRunning) {
    LOGI("rele", "%s por %s: ya en marcha; se anula la orden contraria guardada", verb, source);
  } else if (sequencer_.queued() == cmd) {
    LOGI("rele", "%s por %s: se hara al terminar el pulso en curso (%s)", verb, source, reverseName(reverse_));
  } else if (sequencer_.active() == cmd) {
    const Settings s = settings_.get();
    LOGI("rele", "%s por %s: pulso de %lu ms en %s%s", verb, source,
         static_cast<unsigned long>(sequencer_.pulseMs()),
         s.actuator(open ? ActuatorId::Relay1 : ActuatorId::Relay2).name,
         sequencer_.phase() == PulseSequencer::Phase::DeadTime ? " (tras el tiempo muerto)" : "");
  } else {
    LOGI("rele", "%s por %s: ya estaba en ese extremo, sin pulso", verb, source);
  }
}

void RelayPair::setupHardware(OutputKind kind, uint32_t hz) {
  // 1) Las dos apagadas en el modo actual y, si había PWM, soltar el LEDC.
  //    Antes de soltarlo se deja el registro GPIO a 0: al desconectar el LEDC
  //    el pin pasa a la salida GPIO sin cambiar de nivel (sin pulsos).
  if (pwmReady_) {
    ledcWrite(pin1_, 0);
    ledcWrite(pin2_, 0);
    gpio_set_level(static_cast<gpio_num_t>(pin1_), 0);
    gpio_set_level(static_cast<gpio_num_t>(pin2_), 0);
    ledcDetach(pin1_);
    ledcDetach(pin2_);
    pwmReady_ = false;
  }
  // 2) Nivel de reposo del modo nuevo y después habilitar la salida.
  const bool pwm = kind == OutputKind::Pwm;
  writeRelay(pin1_, false, !pwm && activeLow1_);
  writeRelay(pin2_, false, !pwm && activeLow2_);
  pinMode(pin1_, OUTPUT);
  pinMode(pin2_, OUTPUT);
  hwKind_ = kind;
  hwHz_ = pwm ? hz : 0;
  levels_ = {};
  if (!pwm) return;

  // 3) PWM: los dos pines comparten un temporizador LEDC (misma frecuencia y
  //    resolución); el servo usa otro (50 Hz, 14 bits).
  const bool ok1 = ledcAttach(pin1_, hz, kPwmResolutionBits);
  const bool ok2 = ok1 && ledcAttach(pin2_, hz, kPwmResolutionBits);
  if (!ok1 || !ok2) {
    if (ok1) ledcDetach(pin1_);
    pinMode(pin1_, OUTPUT);  // vuelve a salida GPIO a 0 (apagada)
    LOGE("rele", "no se pudo asignar PWM a GPIO%u/GPIO%u (%lu Hz): salidas apagadas", pin1_, pin2_,
         static_cast<unsigned long>(hz));
    return;
  }
  ledcWrite(pin1_, 0);
  ledcWrite(pin2_, 0);
  pwmReady_ = true;
  LOGI("rele", "PWM listo en GPIO%u/GPIO%u (%lu Hz, %u bits)", pin1_, pin2_, static_cast<unsigned long>(hz),
       kPwmResolutionBits);
}

void RelayPair::writeLevels(const PulseSequencer::Levels &levels) {
  // Primero se apaga la que debe apagarse y después se enciende la otra (el
  // secuenciador ya no enciende nunca las dos; esto es una segunda barrera).
  if (hwKind_ == OutputKind::Pwm) {
    if (!pwmReady_) {
      levels_ = {};
      return;  // sin LEDC no se enciende nada
    }
    if (levels.open == 0) ledcWrite(pin1_, 0);
    if (levels.close == 0) ledcWrite(pin2_, 0);
    if (levels.open > 0) ledcWrite(pin1_, dutyFor(levels.open));
    if (levels.close > 0) ledcWrite(pin2_, dutyFor(levels.close));
  } else {
    if (levels.open == 0) writeRelay(pin1_, false, activeLow1_);
    if (levels.close == 0) writeRelay(pin2_, false, activeLow2_);
    if (levels.open > 0) writeRelay(pin1_, true, activeLow1_);
    if (levels.close > 0) writeRelay(pin2_, true, activeLow2_);
  }
  levels_ = levels;
}

uint32_t RelayPair::dutyFor(uint16_t level) const {
  // ‰ -> cuentas del LEDC (0..1023), redondeando. 1023 = encendida del todo
  // (ledcWrite lo convierte en 1024: sin ningún flanco de bajada).
  constexpr uint32_t kMax = (1u << kPwmResolutionBits) - 1;
  return (static_cast<uint32_t>(level) * kMax + PulseSequencer::kFullLevel / 2) / PulseSequencer::kFullLevel;
}
