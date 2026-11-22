#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <atomic>
#include <mutex>

// Conexión del ESP32 como CLIENTE a otra red Wi-Fi (modo estación, STA), en
// paralelo al punto de acceso propio, que sigue siempre activo.
//
// Hilos: la web (tarea HTTPS) solo deja peticiones con request*() y lee copias
// con status()/copyNetworks(). Todo el trabajo con la radio se hace en update(),
// llamado desde loop(). Los datos compartidos se protegen con un mutex.
//
// Credenciales nuevas: se prueban primero y solo se guardan en NVS (memoria no
// volátil) si la conexión funciona. Si fallan, se vuelve a la red guardada.
class StationManager {
 public:
  static constexpr char kNvsNamespace[] = "wifi-sta";  // lo borra FactoryReset (Wifi y All)
  static constexpr size_t kMaxSsidLen = 32;      // límite del estándar 802.11
  static constexpr size_t kMinPasswordLen = 8;   // WPA2/WPA3-PSK
  static constexpr size_t kMaxPasswordLen = 63;
  static constexpr size_t kMaxNetworks = 20;

  enum class LinkState : uint8_t { Idle, Connecting, Connected, WaitingRetry };
  enum class ScanState : uint8_t { Idle, Scanning, Done, Failed };

  struct Network {
    char ssid[kMaxSsidLen + 1];
    int8_t rssi;
    uint8_t channel;
    wifi_auth_mode_t auth;
  };

  struct Status {
    LinkState link;
    ScanState scan;
    char ssid[kMaxSsidLen + 1];  // red configurada o en prueba ("" si ninguna)
    const char *error;           // último error (texto fijo) o nullptr
    uint32_t ip;                 // válido si link == Connected
    int8_t rssi;
  };

  void begin(uint32_t nowMs);
  void update(uint32_t nowMs);

  // --- API thread-safe para la web ---
  bool requestScan(uint32_t nowMs);  // false si ya hay un escaneo o fue hace muy poco
  bool requestConnect(const char *ssid, const char *password);
  void requestForget();
  Status status() const;
  size_t copyNetworks(Network *out, size_t maxCount) const;

  static bool isSupportedAuth(wifi_auth_mode_t auth);
  static const char *authName(wifi_auth_mode_t auth);
  static const char *linkStateName(LinkState state);
  static const char *scanStateName(ScanState state);

 private:
  struct Credentials {
    char ssid[kMaxSsidLen + 1] = {};
    char password[kMaxPasswordLen + 1] = {};
    bool valid() const { return ssid[0] != '\0'; }
  };

  static constexpr uint32_t kConnectTimeoutMs = 20000;
  static constexpr uint32_t kInitialBackoffMs = 2000;
  static constexpr uint32_t kMaxBackoffMs = 60000;
  static constexpr uint32_t kScanTimeoutMs = 15000;
  static constexpr uint32_t kScanMsPerChannel = 120;
  static constexpr uint32_t kMinScanGapMs = 5000;
  static constexpr uint8_t kPendingMaxFailures = 2;
  static constexpr uint32_t kRadioReadPeriodMs = 1000;

  void handleRequests(uint32_t nowMs);
  void startScan(uint32_t nowMs);
  void serviceScan(uint32_t nowMs);
  void serviceLink(uint32_t nowMs);
  void startAttempt(uint32_t nowMs);
  void attemptFailed(uint32_t nowMs, const char *reason);
  void scheduleRetry(uint32_t nowMs);
  void saveCredentials(const Credentials &creds);
  void publishStatus(uint32_t nowMs);
  static void wipe(Credentials &creds);

  mutable std::mutex mutex_;

  // Protegidos por mutex_ (los escribe la web o se leen desde la web).
  bool scanRequested_ = false;
  bool connectRequested_ = false;
  bool forgetRequested_ = false;
  Credentials requested_;
  Network networks_[kMaxNetworks] = {};
  size_t networkCount_ = 0;
  Status status_{LinkState::Idle, ScanState::Idle, "", nullptr, 0, 0};
  uint32_t lastScanRequestMs_ = 0;
  bool hasScanned_ = false;

  // Solo los usa loop().
  Preferences prefs_;
  Credentials saved_;   // la que está en NVS
  Credentials active_;  // la que se está usando o probando
  bool activeIsPending_ = false;  // active_ todavía no se ha guardado
  uint8_t pendingFailures_ = 0;
  LinkState link_ = LinkState::Idle;
  bool scanning_ = false;
  uint32_t scanStartMs_ = 0;
  uint32_t attemptStartMs_ = 0;
  uint32_t retryAtMs_ = 0;
  uint32_t backoffMs_ = kInitialBackoffMs;
  uint32_t lastRadioReadMs_ = 0;
  // Lo último copiado a status_: si no cambia, no se toma el mutex.
  LinkState publishedLink_ = LinkState::Idle;
  char publishedSsid_[kMaxSsidLen + 1] = {};

  // La web lo pone a true al dejar una petición: el loop solo toma el mutex
  // para recogerla cuando hay algo (y no ~200 veces por segundo).
  std::atomic<bool> hasRequests_{false};
  // Los escribe el evento de desconexión (tarea de eventos Wi-Fi).
  std::atomic<uint8_t> disconnectReason_{0};
};
