#include "InputRules.h"

namespace input_rules {

bool isActiveLevel(bool pinHigh, bool activeLow) { return pinHigh != activeLow; }

ActuatorCommand commandOnEdge(const InputBinding &binding, bool activated) {
  if (binding.action == ActuatorCommand::None) return ActuatorCommand::None;
  if (activated) return binding.action;
  if (binding.mode != InputMode::WithReturn) return ActuatorCommand::None;
  return binding.action == ActuatorCommand::Open ? ActuatorCommand::Close : ActuatorCommand::Open;
}

bool isActive(const InputSettings &input, bool clockValid, bool todayIsHoliday) {
  return input.enabled && (!input.holidaysOnly || (clockValid && todayIsHoliday));
}

}  // namespace input_rules
