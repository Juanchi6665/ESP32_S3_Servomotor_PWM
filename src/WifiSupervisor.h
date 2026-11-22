#pragma once

#include <Arduino.h>
#include <atomic>

// Crea y vigila el punto de acceso (AP) Wi-Fi propio del ESP32, sin bloquear el loop.
//
// Máquina de estados:
//   Running --(AP se detiene solo)--> WaitingRetry --(backoff vencido)--> Running
//   Running --(conectado a otra red durante offDelay)--> Off
//   Off     --(sin la otra red durante restoreDelay, o red olvidada)--> Running
//
// Apagar el AP cuando el ESP32 ya está en otra red reduce la superficie de
// ataque (una red menos). Se vuelve a encender solo si esa red falla, para que
// nunca te quedes sin forma de entrar.
class WifiSupervisor {
 public:
  struct Config {
    const char *ssid;
    const char *password;  // 8-63 caracteres (WPA2/WPA3)
    const char *hostname;  // nombre en la red (DHCP) y para mDNS
    uint8_t channel;       // 1-13 (canales de 2,4 GHz)
    uint8_t maxClients;    // dispositivos conectados a la vez
    bool wpa3Only;         // true = solo WPA3 (más seguro, excluye equipos antiguos)
    bool offWhenStationConnected;
    uint32_t offDelayMs;      // tiempo conectado a la otra red antes de apagar el AP
    uint32_t restoreDelayMs;  // tiempo sin la otra red antes de volver a encenderlo
  };

  enum class State : uint8_t { Running, WaitingRetry, Off };

  static const IPAddress kApIp;  // 192.168.4.1 (debe coincidir con el certificado)

  explicit WifiSupervisor(const Config &config);

  void begin(uint32_t nowMs);
  // `stationConnected`: el ESP32 está conectado a otra red como cliente.
  // `stationConfigured`: hay una red guardada (aunque ahora no conecte).
  void update(uint32_t nowMs, bool stationConnected, bool stationConfigured);

  bool ready() const { return state_.load() == State::Running; }
  State state() const { return state_.load(); }
  const char *hostname() const { return config_.hostname; }
  const Config &config() const { return config_; }
  uint8_t clientCount() const { return clients_.load(); }
  // Segundos hasta que el AP se apague (-1 si no está previsto). Thread-safe.
  int32_t secondsUntilOff() const { return secondsUntilOff_.load(); }

 private:
  static constexpr uint32_t kInitialBackoffMs = 1000;
  static constexpr uint32_t kMaxBackoffMs = 60000;
  static constexpr uint32_t kRestartAfterFailingMs = 10UL * 60UL * 1000UL;

  static constexpr uint32_t kHealthCheckMs = 1000;

  static bool apRadioOn();  // ¿la interfaz AP está realmente activa en la radio?
  bool startAccessPoint();
  void stopAccessPoint();
  void scheduleRetry(uint32_t nowMs, const char *reason);
  void registerEvents();

  const Config config_;
  std::atomic<State> state_{State::WaitingRetry};
  uint32_t retryAtMs_ = 0;
  uint32_t backoffMs_ = kInitialBackoffMs;
  uint32_t failingSinceMs_ = 0;
  uint32_t lastHealthCheckMs_ = 0;

  // Seguimiento de la otra red (solo loop()).
  bool stationWasConnected_ = false;
  uint32_t stationChangedMs_ = 0;

  // Los escriben los eventos Wi-Fi (otra tarea de FreeRTOS): deben ser atómicos.
  std::atomic<uint8_t> clients_{0};
  std::atomic<int32_t> secondsUntilOff_{-1};
};
