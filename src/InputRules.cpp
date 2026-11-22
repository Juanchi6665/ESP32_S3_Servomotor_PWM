#include "InputRules.h"

namespace input_rules {

ActuatorCommand commandOnEdge(const InputBinding &binding, bool rose) {
  if (binding.action == ActuatorCommand::None) return ActuatorCommand::None;
  if (rose) return binding.action;
  if (binding.mode != InputMode::WithReturn) return ActuatorCommand::None;
  return binding.action == ActuatorCommand::Open ? ActuatorCommand::Close : ActuatorCommand::Open;
}

bool isActive(const InputSettings &input, bool clockValid, bool todayIsHoliday) {
  return !input.holidaysOnly || (clockValid && todayIsHoliday);
}

}  // namespace input_rules
