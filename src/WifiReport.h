#pragma once

#include <Arduino.h>

#include "StationManager.h"
#include "WifiSupervisor.h"

// Informe del Wi-Fi por el monitor serie: un bloque con toda la información
// (punto de acceso, dispositivos conectados, red cliente, acceso web) al
// arrancar, al abrir el monitor y cada vez que algo cambia. Nunca imprime claves.
//
// Detección de cambios sin bloquear: cada kSampleMs toma una "foto" de los
// datos relevantes; si difiere de la última impresa y se mantiene estable
// kSettleMs, imprime qué cambió y el bloque completo (así una ráfaga de
// cambios, como al arrancar, sale en un solo bloque). La señal (RSSI) no cuenta
// como cambio porque varía continuamente; sí aparece en el bloque.
class WifiReport {
 public:
  WifiReport(WifiSupervisor &ap, StationManager &station) : ap_(ap), station_(station) {}

  void update(uint32_t nowMs, bool webRunning);   // solo desde loop()
  void print(const char *reason, bool webRunning);  // bloque completo

 private:
  static constexpr uint32_t kSampleMs = 500;
  static constexpr uint32_t kSettleMs = 1000;
  static constexpr uint32_t kFirstReportMs = 3000;  // tras arrancar: AP y web ya en marcha

  struct Snapshot {
    WifiSupervisor::State apState;
    uint8_t apClients;
    uint8_t channel;
    StationManager::LinkState staLink;
    char staSsid[StationManager::kMaxSsidLen + 1];
    uint32_t staIp;
    const char *staError;
    bool webRunning;
    bool operator==(const Snapshot &other) const;
  };

  Snapshot take(bool webRunning) const;
  void describeChanges(const Snapshot &before, const Snapshot &after, char *out, size_t size) const;
  void printAccessPoint() const;
  void printStation() const;

  WifiSupervisor &ap_;
  StationManager &station_;

  Snapshot printed_{};       // lo último que se imprimió
  bool hasPrinted_ = false;
  Snapshot candidate_{};     // cambio detectado, esperando a estabilizarse
  bool hasCandidate_ = false;
  uint32_t candidateSinceMs_ = 0;
  uint32_t lastSampleMs_ = 0;
};
