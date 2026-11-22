#include "FactoryReset.h"

#include <Preferences.h>

namespace {
// Espacios de NVS con configuración de usuario. Si añades un módulo que guarde
// datos en NVS, añádelo a la lista del nivel que corresponda.
constexpr const char *kWifiNamespaces[] = {
    "wifi-sta",    // StationManager: red Wi-Fi cliente guardada
};
constexpr const char *kAllNamespaces[] = {
    "wifi-sta",    // StationManager: red Wi-Fi cliente guardada
    "servo-cfg",   // Settings: servo, ángulos, horario, fechas anuladas, zona horaria
    "servo-door",  // DoorController: último estado abierto/cerrado
};

void clearNamespace(const char *ns) {
  Preferences prefs;
  if (prefs.begin(ns, false)) {
    prefs.clear();
    prefs.end();
  }
}
}  // namespace

const char *FactoryReset::scopeName(Scope scope) {
  switch (scope) {
    case Scope::Wifi: return "solo Wi-Fi";
    case Scope::All: return "TODO";
    case Scope::None:
    default: return "nada";
  }
}

void FactoryReset::begin() {
  pinMode(pin_, INPUT_PULLUP);
  armed_ = digitalRead(pin_) == HIGH;
  if (!armed_) {
    Serial.printf("[reset] GPIO%u en BAJO al arrancar: ignorado hasta que vuelva a ALTO\n", pin_);
    warned_ = true;
  }
}

void FactoryReset::request(Scope scope, const char *source) {
  // Si llegan dos peticiones, gana la de mayor alcance.
  uint8_t current = requested_.load();
  const uint8_t wanted = static_cast<uint8_t>(scope);
  while (wanted > current && !requested_.compare_exchange_weak(current, wanted)) {
  }
  source_ = source;
}

void FactoryReset::readPin(uint32_t nowMs) {
  const bool low = digitalRead(pin_) == LOW;

  if (!armed_) {
    if (!low) {
      armed_ = true;
      if (warned_) Serial.printf("[reset] GPIO%u en ALTO: boton de restablecer activo\n", pin_);
    }
    return;
  }

  if (low) {
    if (!holding_) {
      holding_ = true;
      wifiStageAnnounced_ = false;
      lowSinceMs_ = nowMs;
      lastCountdownSec_ = 0;
      Serial.printf("[reset] GPIO%u en BAJO: suelta entre %lu y %lu s = solo Wi-Fi; "
                    "mantén %lu s = TODO\n",
                    pin_, static_cast<unsigned long>(wifiHoldMs_ / 1000),
                    static_cast<unsigned long>(allHoldMs_ / 1000),
                    static_cast<unsigned long>(allHoldMs_ / 1000));
      return;
    }
    const uint32_t heldMs = nowMs - lowSinceMs_;
    const uint32_t heldSec = heldMs / 1000;
    if (heldSec != lastCountdownSec_ && heldMs < allHoldMs_) {
      lastCountdownSec_ = heldSec;
      Serial.printf("[reset] %lu s\n", static_cast<unsigned long>(heldSec));
    }
    if (heldMs >= wifiHoldMs_ && !wifiStageAnnounced_) {
      wifiStageAnnounced_ = true;
      Serial.printf("[reset] Si sueltas ahora: solo Wi-Fi. Sigue hasta %lu s para restablecer TODO\n",
                    static_cast<unsigned long>(allHoldMs_ / 1000));
    }
    if (heldMs >= allHoldMs_ && requested_.load() == 0) request(Scope::All, "pin");
    return;
  }

  if (holding_) {
    // Soltado (cualquier lectura en alto; también filtra rebotes al pulsar).
    holding_ = false;
    if (requested_.load() != 0) return;
    if (nowMs - lowSinceMs_ >= wifiHoldMs_) {
      request(Scope::Wifi, "pin");
    } else {
      Serial.println("[reset] Soltado antes de tiempo: cancelado");
    }
  }
}

void FactoryReset::update(uint32_t nowMs) {
  readPin(nowMs);

  const Scope scope = static_cast<Scope>(requested_.load());
  if (scope == Scope::None) return;
  if (!requestSeen_) {
    requestSeen_ = true;
    requestSeenMs_ = nowMs;
    const char *source = source_.load();
    Serial.printf("[reset] Restablecer %s pedido desde %s\n", scopeName(scope),
                  source != nullptr ? source : "?");
  }
  if (nowMs - requestSeenMs_ >= kExecuteDelayMs) perform(scope);
}

void FactoryReset::perform(Scope scope) {
  if (scope == Scope::All) {
    for (const char *ns : kAllNamespaces) clearNamespace(ns);
  } else {
    for (const char *ns : kWifiNamespaces) clearNamespace(ns);
  }
  Serial.printf("[reset] Restablecido (%s). Reiniciando...\n", scopeName(scope));
  Serial.flush();
  ESP.restart();
}
