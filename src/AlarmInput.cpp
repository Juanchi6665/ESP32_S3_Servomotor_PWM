#include "AlarmInput.h"
#include "Log.h"

namespace {
const char *levelText(bool high) { return high ? "ALTO (puesta)" : "BAJO (quitada)"; }
}  // namespace

void AlarmInput::begin() {
  input_.begin(millis());
  LOGI("alarma", "GPIO%u inicial: %s", pin(), levelText(high()));
}

AlarmInput::Edge AlarmInput::update(uint32_t nowMs) {
  const Edge edge = input_.update(nowMs);
  if (edge != Edge::None) {
    LOGI("alarma", "GPIO%u -> %s", pin(), levelText(edge == Edge::Rose));
  }
  return edge;
}
