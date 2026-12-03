#include "LedRules.h"

namespace led_rules {

namespace {
Output table(const Inputs &in) {
  if (!in.sensorEnabled) {
    if (in.alarm) {
      return in.open ? Output{Color::Magenta, Pattern::Solid, "alarma puesta y abierto"}
                     : Output{Color::Blue, Pattern::Solid, "alarma puesta y cerrado"};
    }
    return in.open ? Output{Color::Green, Pattern::Solid, "abierto"}
                   : Output{Color::DimWhite, Pattern::Solid, "cerrado, en reposo"};
  }
  if (in.alarm) {
    if (in.open) {
      return in.doorClosed ? Output{Color::Magenta, Pattern::Solid, "alarma puesta y orden de abrir"}
                           : Output{Color::Red, Pattern::Solid, "abierto con la alarma puesta"};
    }
    return in.doorClosed ? Output{Color::Blue, Pattern::Solid, "alarma puesta, todo cerrado"}
                         : Output{Color::Red, Pattern::FastBlink, "POSIBLE INTRUSION: puerta abierta sin orden"};
  }
  if (in.open) {
    return in.doorClosed ? Output{Color::Green, Pattern::SlowBlink, "abierto, la puerta aun no se abrio"}
                         : Output{Color::Green, Pattern::Solid, "abierto"};
  }
  return in.doorClosed ? Output{Color::DimWhite, Pattern::Solid, "cerrado, en reposo"}
                       : Output{Color::Amber, Pattern::SlowBlink, "puerta abierta sin orden"};
}
}  // namespace

Output decide(const Inputs &in) {
  if (in.sinceBootMs < kBootStepMs) return {Color::Red, Pattern::Solid, "prueba del LED"};
  if (in.sinceBootMs < 2 * kBootStepMs) return {Color::Green, Pattern::Solid, "prueba del LED"};
  if (in.sinceBootMs < 3 * kBootStepMs) return {Color::Blue, Pattern::Solid, "prueba del LED"};

  switch (in.button) {
    case ButtonStage::Holding:
      return {Color::Yellow, Pattern::SlowBlink, "boton de fabrica pulsado"};
    case ButtonStage::WifiReady:
      return {Color::Yellow, Pattern::Solid, "valores de fabrica: solo Wi-Fi"};
    case ButtonStage::AllReady:
      return {Color::Red, Pattern::Solid, "valores de fabrica: TODO"};
    case ButtonStage::Idle:
    default:
      break;
  }

  if (in.night) return {Color::Off, Pattern::Solid, "apagado (modo noche)"};
  if (in.closePending) return {Color::Amber, Pattern::Solid, "cierre pendiente (esperando al sensor)"};

  Output out = table(in);
  if (in.moving) out.pattern = Pattern::FastBlink;  // los relés (o el servo) están actuando
  return out;
}

Rgb rgb(Color color) {
  switch (color) {
    case Color::Red: return {255, 0, 0};
    case Color::Amber: return {255, 70, 0};
    case Color::Yellow: return {255, 170, 0};
    case Color::Green: return {0, 255, 0};
    case Color::Blue: return {0, 0, 255};
    case Color::Magenta: return {255, 0, 255};
    case Color::DimWhite: return {90, 90, 90};
    case Color::Off:
    default: return {0, 0, 0};
  }
}

const char *colorName(Color color) {
  switch (color) {
    case Color::Red: return "rojo";
    case Color::Amber: return "ambar";
    case Color::Yellow: return "amarillo";
    case Color::Green: return "verde";
    case Color::Blue: return "azul";
    case Color::Magenta: return "magenta";
    case Color::DimWhite: return "blanco tenue";
    case Color::Off:
    default: return "apagado";
  }
}

const char *patternName(Pattern pattern) {
  switch (pattern) {
    case Pattern::SlowBlink: return "parpadeando";
    case Pattern::FastBlink: return "parpadeo rapido";
    case Pattern::Solid:
    default: return "fijo";
  }
}

bool inNightWindow(uint16_t minute, uint16_t start, uint16_t end) {
  if (start == end) return false;
  if (start < end) return minute >= start && minute < end;
  return minute >= start || minute < end;  // cruza la medianoche
}

}  // namespace led_rules
