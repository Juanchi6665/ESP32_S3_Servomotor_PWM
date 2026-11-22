#include "WifiSupervisor.h"

#include <WiFi.h>
#include <esp_wifi.h>

const IPAddress WifiSupervisor::kApIp(192, 168, 4, 1);

WifiSupervisor::WifiSupervisor(const Config &config) : config_(config) {}

void WifiSupervisor::begin(uint32_t nowMs) {
  WiFi.persistent(false);              // no guardar la configuración en NVS por cuenta propia
  WiFi.setHostname(config_.hostname);  // antes de arrancar el Wi-Fi para que se aplique
  // AP + estación: la red propia y, opcionalmente, conexión a otra red como
  // cliente (la gestiona StationManager).
  WiFi.mode(WIFI_AP_STA);
  registerEvents();
  failingSinceMs_ = nowMs;
  stationChangedMs_ = nowMs;
  if (startAccessPoint()) {
    state_ = State::Running;
  } else {
    scheduleRetry(nowMs, "No se pudo crear el punto de acceso");
  }
}

void WifiSupervisor::registerEvents() {
  // Estos callbacks se ejecutan en la tarea de eventos de Wi-Fi, no en loop():
  // solo actualizan variables atómicas y escriben un log corto.
  WiFi.onEvent([this](arduino_event_id_t, arduino_event_info_t info) {
    clients_ = WiFi.softAPgetStationNum();
    const uint8_t *mac = info.wifi_ap_staconnected.mac;
    Serial.printf("[wifi] Dispositivo conectado %02X:%02X:%02X:%02X:%02X:%02X\n", mac[0],
                  mac[1], mac[2], mac[3], mac[4], mac[5]);
  }, ARDUINO_EVENT_WIFI_AP_STACONNECTED);

  WiFi.onEvent([this](arduino_event_id_t, arduino_event_info_t info) {
    clients_ = WiFi.softAPgetStationNum();
    const uint8_t *mac = info.wifi_ap_stadisconnected.mac;
    Serial.printf("[wifi] Dispositivo desconectado %02X:%02X:%02X:%02X:%02X:%02X\n", mac[0],
                  mac[1], mac[2], mac[3], mac[4], mac[5]);
  }, ARDUINO_EVENT_WIFI_AP_STADISCONNECTED);
  // Las caídas del AP NO se detectan con el evento AP_STOP: reconfigurar el AP
  // en marcha también lo genera (y llega tarde), y eso provocaba reinicios en
  // bucle. update() comprueba el modo real de la radio (apRadioOn()).
}

bool WifiSupervisor::apRadioOn() {
  return (WiFi.getMode() & WIFI_MODE_AP) != 0;
}

bool WifiSupervisor::startAccessPoint() {
  if (!WiFi.enableAP(true)) return false;

  // Configuración completa de una sola vez (cada cambio con el AP en marcha lo
  // reinicia y desconecta a los dispositivos):
  //  - WPA2/WPA3 de transición: WPA3 para quien lo soporte, WPA2 para el resto.
  //  - Cifrado CCMP (AES) solamente; TKIP es inseguro.
  //  - PMF (802.11w): dificulta expulsar clientes con tramas "deauth" falsas.
  //  - SAE H2E: método de WPA3 resistente a ataques de canal lateral.
  wifi_config_t conf{};
  strlcpy(reinterpret_cast<char *>(conf.ap.ssid), config_.ssid, sizeof(conf.ap.ssid));
  conf.ap.ssid_len = static_cast<uint8_t>(strlen(config_.ssid));
  strlcpy(reinterpret_cast<char *>(conf.ap.password), config_.password, sizeof(conf.ap.password));
  conf.ap.channel = config_.channel;
  conf.ap.max_connection = config_.maxClients;
  conf.ap.beacon_interval = 100;
  conf.ap.authmode = config_.wpa3Only ? WIFI_AUTH_WPA3_PSK : WIFI_AUTH_WPA2_WPA3_PSK;
  conf.ap.pairwise_cipher = WIFI_CIPHER_TYPE_CCMP;
  conf.ap.pmf_cfg.capable = true;
  conf.ap.pmf_cfg.required = config_.wpa3Only;
  conf.ap.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
  const esp_err_t err = esp_wifi_set_config(WIFI_IF_AP, &conf);
  memset(&conf, 0, sizeof(conf));  // la clave no queda en la pila
  if (err != ESP_OK) {
    Serial.printf("[wifi] ERROR configurando el punto de acceso: %s\n", esp_err_to_name(err));
    WiFi.enableAP(false);
    return false;
  }

  // IP fija: el certificado TLS se genera para 192.168.4.1.
  if (!WiFi.softAPConfig(kApIp, kApIp, IPAddress(255, 255, 255, 0))) {
    WiFi.enableAP(false);
    return false;
  }

  backoffMs_ = kInitialBackoffMs;
  Serial.printf("[wifi] Punto de acceso \"%s\" activo (%s, max %u dispositivos)\n", config_.ssid,
                config_.wpa3Only ? "WPA3" : "WPA2/WPA3", config_.maxClients);
  Serial.printf("[wifi] Conectate a esa red y abre https://%s/\n", kApIp.toString().c_str());
  return true;
}

void WifiSupervisor::stopAccessPoint() {
  state_ = State::Off;
  // enableAP(false) apaga solo la interfaz AP (la conexión cliente sigue).
  // No usar softAPdisconnect(): antes de apagar reconfigura el AP en marcha
  // SIN clave, dejando una red abierta durante un instante.
  WiFi.enableAP(false);
  clients_ = 0;
  Serial.printf("[wifi] Punto de acceso APAGADO (el ESP32 sigue en la otra red: https://%s.local/)\n",
                config_.hostname);
}

void WifiSupervisor::scheduleRetry(uint32_t nowMs, const char *reason) {
  state_ = State::WaitingRetry;
  retryAtMs_ = nowMs + backoffMs_;
  Serial.printf("[wifi] %s. Reintento en %lu s\n", reason,
                static_cast<unsigned long>(backoffMs_ / 1000));
  backoffMs_ = min(backoffMs_ * 2, kMaxBackoffMs);
}

void WifiSupervisor::update(uint32_t nowMs, bool stationConnected, bool stationConfigured) {
  // Cuánto tiempo lleva la otra red en su estado actual (conectada o no).
  if (stationConnected != stationWasConnected_) {
    stationWasConnected_ = stationConnected;
    stationChangedMs_ = nowMs;
  }
  const uint32_t stableMs = nowMs - stationChangedMs_;

  const bool wantOff = config_.offWhenStationConnected && stationConnected &&
                       stableMs >= config_.offDelayMs;
  // Sin red guardada se enciende al momento; con red caída, tras restoreDelay.
  const bool wantOn = !stationConfigured || (!stationConnected && stableMs >= config_.restoreDelayMs);

  // Cuenta atrás para la web: avisar antes de que el AP desaparezca.
  const bool offScheduled = config_.offWhenStationConnected && stationConnected &&
                            state_.load() == State::Running;
  secondsUntilOff_ = offScheduled ? static_cast<int32_t>(
                                        (config_.offDelayMs - min(stableMs, config_.offDelayMs)) / 1000)
                                  : -1;

  switch (state_.load()) {
    case State::Running:
      if (wantOff) {
        stopAccessPoint();
      } else if (nowMs - lastHealthCheckMs_ >= kHealthCheckMs) {
        lastHealthCheckMs_ = nowMs;
        clients_ = WiFi.softAPgetStationNum();  // por si se perdió algún evento
        if (!apRadioOn()) {
          failingSinceMs_ = nowMs;
          clients_ = 0;
          scheduleRetry(nowMs, "El punto de acceso se detuvo");
        }
      }
      break;

    case State::Off:
      if (wantOn) {
        Serial.println(stationConfigured ? "[wifi] La otra red no responde: reactivando el punto de acceso"
                                         : "[wifi] Sin red guardada: reactivando el punto de acceso");
        failingSinceMs_ = nowMs;
        if (startAccessPoint()) {
          state_ = State::Running;
        } else {
          scheduleRetry(nowMs, "No se pudo crear el punto de acceso");
        }
      }
      break;

    case State::WaitingRetry:
      if (wantOff) {
        // Ya está en otra red: no hace falta seguir intentando levantar el AP.
        stopAccessPoint();
      } else if (static_cast<int32_t>(nowMs - retryAtMs_) >= 0) {
        // (int32_t)(a - b) >= 0 compara instantes de forma segura ante el desborde de millis().
        if (startAccessPoint()) {
          state_ = State::Running;
        } else {
          scheduleRetry(nowMs, "No se pudo crear el punto de acceso");
        }
      }
      break;
  }

  // Último recurso: el AP no arranca y tampoco hay otra red por la que entrar.
  if (state_.load() == State::WaitingRetry && !stationConnected &&
      nowMs - failingSinceMs_ >= kRestartAfterFailingMs) {
    Serial.println("[wifi] Sin punto de acceso ni red durante 10 min: reiniciando el ESP32");
    Serial.flush();
    ESP.restart();
  }
}
