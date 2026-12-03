#include "FactoryReset.h"

#include <Preferences.h>

#include "DoorController.h"
#include "RelayPair.h"
#include "SettingsStore.h"
#include "StationManager.h"
#include "UserAccount.h"
#include "Log.h"

namespace {
// Espacios de NVS con configuración de usuario. Si añades un módulo que guarde
// datos en NVS, dale su `kNvsNamespace` y añádelo a la lista que corresponda
// (se usan las constantes de cada módulo: una errata no compila).
constexpr const char *kWifiNamespaces[] = {
    StationManager::kNvsNamespace,  // red Wi-Fi cliente guardada
};
constexpr const char *kAllNamespaces[] = {
    StationManager::kNvsNamespace,   // red Wi-Fi cliente guardada
    SettingsStore::kNvsNamespace,    // servo, horario, fechas, actuadores, entradas, zona horaria
    DoorController::kNvsNamespace,   // último estado del servo (abierto/cerrado)
    RelayPair::kNvsNamespace,        // último estado del par de relés
    UserAccount::kNvsNamespace,      // contraseña de "Usuario" (queda desactivado)
};

void clearNamespace(const char *ns) {
  Preferences prefs;
  if (prefs.begin(ns, false)) {
    prefs.clear();
    prefs.end();
  }
}
}  // namespace

FactoryReset::Stage FactoryReset::stage(uint32_t nowMs) const {
  const uint8_t requested = requested_.load();
  if (requested == static_cast<uint8_t>(Scope::All)) return Stage::AllReady;
  if (requested == static_cast<uint8_t>(Scope::Wifi)) return Stage::WifiReady;
  if (!holding_) return Stage::Idle;
  const uint32_t heldMs = nowMs - lowSinceMs_;
  if (heldMs >= allHoldMs_) return Stage::AllReady;
  return heldMs >= wifiHoldMs_ ? Stage::WifiReady : Stage::Holding;
}

const char *FactoryReset::scopeName(Scope scope) {
  switch (scope) {
    case Scope::Wifi: return "solo Wi-Fi";
    case Scope::All: return "TODO";
    case Scope::None:
    default: return "nada";
  }
}

void FactoryReset::begin() {
  input_.begin(millis());
  armed_ = input_.high();
  if (!armed_) {
    LOGW("reset", "GPIO%u en BAJO al arrancar: ignorado hasta que vuelva a ALTO", pin());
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
  input_.update(nowMs);
  const bool low = !input_.high();  // nivel ya sin rebotes

  if (!armed_) {
    if (!low) {
      armed_ = true;
      if (warned_) LOGI("reset", "GPIO%u en ALTO: boton de restablecer activo", pin());
    }
    return;
  }

  if (low) {
    if (!holding_) {
      holding_ = true;
      wifiStageAnnounced_ = false;
      lowSinceMs_ = nowMs;
      lastCountdownSec_ = 0;
      LOGI("reset", "GPIO%u en BAJO: suelta entre %lu y %lu s = solo Wi-Fi; "
                    "mantén %lu s = TODO",
                    pin(), static_cast<unsigned long>(wifiHoldMs_ / 1000),
                    static_cast<unsigned long>(allHoldMs_ / 1000),
                    static_cast<unsigned long>(allHoldMs_ / 1000));
      return;
    }
    const uint32_t heldMs = nowMs - lowSinceMs_;
    const uint32_t heldSec = heldMs / 1000;
    if (heldSec != lastCountdownSec_ && heldMs < allHoldMs_) {
      lastCountdownSec_ = heldSec;
      LOGD("reset", "%lu s", static_cast<unsigned long>(heldSec));
    }
    if (heldMs >= wifiHoldMs_ && !wifiStageAnnounced_) {
      wifiStageAnnounced_ = true;
      LOGI("reset", "Si sueltas ahora: solo Wi-Fi. Sigue hasta %lu s para restablecer TODO",
                    static_cast<unsigned long>(allHoldMs_ / 1000));
    }
    if (heldMs >= allHoldMs_ && requested_.load() == 0) request(Scope::All, "pin");
    return;
  }

  if (holding_) {
    // Soltado (nivel alto estable durante kDebounceMs).
    holding_ = false;
    if (requested_.load() != 0) return;
    if (nowMs - lowSinceMs_ >= wifiHoldMs_) {
      request(Scope::Wifi, "pin");
    } else {
      LOGI("reset", "Soltado antes de tiempo: cancelado");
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
    LOGI("reset", "Restablecer %s pedido desde %s", scopeName(scope),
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
  LOGI("reset", "Restablecido (%s). Reiniciando...", scopeName(scope));
  Serial.flush();
  ESP.restart();
}
