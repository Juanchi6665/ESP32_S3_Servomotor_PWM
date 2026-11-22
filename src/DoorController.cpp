#include "DoorController.h"

namespace {
constexpr char kNamespace[] = "servo-door";
constexpr char kKeyState[] = "state";
constexpr time_t kMinValidEpoch = 1735689600;  // misma referencia que TimeKeeper
}  // namespace

DoorController::DoorController(ServoController &servo, SettingsStore &settings)
    : servo_(servo), settings_(settings) {}

const char *DoorController::stateName(DoorState state) {
  switch (state) {
    case DoorState::Open: return "open";
    case DoorState::Manual: return "manual";
    case DoorState::Closed:
    default: return "closed";
  }
}

void DoorController::begin(uint32_t nowMs) {
  std::lock_guard<std::mutex> lock(mutex_);
  prefs_.begin(kNamespace, false);
  if (prefs_.isKey(kKeyState) && prefs_.getUChar(kKeyState) == static_cast<uint8_t>(DoorState::Open)) {
    state_ = DoorState::Open;
  } else {
    state_ = DoorState::Closed;  // por defecto (y ante cualquier duda): cerrado
  }
  const Settings s = settings_.get();
  const uint16_t angle = state_ == DoorState::Open ? s.openAngle : s.closedAngle;
  servo_.setCalibration({s.servoRange, s.minPulseUs, s.maxPulseUs});
  servo_.begin(nowMs, angle);
  Serial.printf("[servo] Tipo %u grados, pulsos %u-%u us\n", s.servoRange, s.minPulseUs,
                s.maxPulseUs);
  last_ = {state_, "arranque", 0};
  Serial.printf("[puerta] Estado restaurado: %s (%u grados)\n",
                state_ == DoorState::Open ? "ABIERTO" : "CERRADO", angle);
}

void DoorController::set(DoorState state, uint16_t angle, const char *source) {
  std::lock_guard<std::mutex> lock(mutex_);
  servo_.setTarget(angle);
  const bool changed = state != state_;
  state_ = state;
  const time_t now = time(nullptr);
  last_ = {state, source, now >= kMinValidEpoch ? now : 0};
  // Solo abierto/cerrado se guarda (pocas escrituras: la flash se desgasta).
  if (changed && state != DoorState::Manual) {
    prefs_.putUChar(kKeyState, static_cast<uint8_t>(state));
  }
  if (state != DoorState::Manual) {
    Serial.printf("[puerta] %s por %s (%u grados)\n",
                  state == DoorState::Open ? "ABRIR" : "CERRAR", source, angle);
  }
}

void DoorController::open(const char *source) { set(DoorState::Open, settings_.get().openAngle, source); }

void DoorController::close(const char *source) {
  set(DoorState::Closed, settings_.get().closedAngle, source);
}

void DoorController::manual(uint16_t angle, const char *source) {
  set(DoorState::Manual, angle, source);
}

void DoorController::applySettings() {
  const Settings s = settings_.get();
  std::lock_guard<std::mutex> lock(mutex_);
  servo_.setCalibration({s.servoRange, s.minPulseUs, s.maxPulseUs});
  if (state_ == DoorState::Open) servo_.setTarget(s.openAngle);
  if (state_ == DoorState::Closed) servo_.setTarget(s.closedAngle);
}

DoorState DoorController::state() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return state_;
}

DoorController::Action DoorController::lastAction() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return last_;
}
