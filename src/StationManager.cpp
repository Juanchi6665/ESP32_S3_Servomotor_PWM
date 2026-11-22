#include "StationManager.h"

#include <algorithm>
#include <cstring>
#include <mbedtls/platform_util.h>

#include "Log.h"

namespace {
constexpr char kPrefsSsid[] = "ssid";
constexpr char kPrefsPassword[] = "pass";

const char *reasonText(uint8_t reason) {
  switch (reason) {
    case WIFI_REASON_AUTH_FAIL:
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_HANDSHAKE_TIMEOUT:
      return "Clave incorrecta";
    case WIFI_REASON_NO_AP_FOUND:
      return "Red no encontrada";
    case WIFI_REASON_NO_AP_FOUND_W_COMPATIBLE_SECURITY:
    case WIFI_REASON_NO_AP_FOUND_IN_AUTHMODE_THRESHOLD:
      return "La red no usa WPA2/WPA3";
    case WIFI_REASON_BEACON_TIMEOUT:
      return "Señal perdida";
    default:
      return "No se pudo conectar";
  }
}
}  // namespace

// ------------------------------------------------------------ utilidades ---

bool StationManager::isSupportedAuth(wifi_auth_mode_t auth) {
  // Solo redes personales con WPA2 o WPA3. Abiertas, WEP y WPA1 son inseguras;
  // las empresariales (802.1X) necesitan usuario y certificados.
  switch (auth) {
    case WIFI_AUTH_WPA2_PSK:
    case WIFI_AUTH_WPA_WPA2_PSK:  // mixta: el ESP32 usará WPA2
    case WIFI_AUTH_WPA3_PSK:
    case WIFI_AUTH_WPA2_WPA3_PSK:
      return true;
    default:
      return false;
  }
}

const char *StationManager::authName(wifi_auth_mode_t auth) {
  switch (auth) {
    case WIFI_AUTH_OPEN: return "abierta";
    case WIFI_AUTH_WEP: return "WEP";
    case WIFI_AUTH_WPA_PSK: return "WPA";
    case WIFI_AUTH_WPA2_PSK: return "WPA2";
    case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/WPA2";
    case WIFI_AUTH_WPA3_PSK: return "WPA3";
    case WIFI_AUTH_WPA2_WPA3_PSK: return "WPA2/WPA3";
    case WIFI_AUTH_WPA2_ENTERPRISE: return "empresarial";
    default: return "otra";
  }
}

const char *StationManager::linkStateName(LinkState state) {
  switch (state) {
    case LinkState::Connecting: return "connecting";
    case LinkState::Connected: return "connected";
    case LinkState::WaitingRetry: return "retrying";
    case LinkState::Idle:
    default: return "idle";
  }
}

const char *StationManager::scanStateName(ScanState state) {
  switch (state) {
    case ScanState::Scanning: return "scanning";
    case ScanState::Done: return "done";
    case ScanState::Failed: return "failed";
    case ScanState::Idle:
    default: return "idle";
  }
}

void StationManager::wipe(Credentials &creds) { mbedtls_platform_zeroize(&creds, sizeof(creds)); }

// ------------------------------------------------------- API para la web ---

bool StationManager::requestScan(uint32_t nowMs) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (status_.scan == ScanState::Scanning || scanRequested_) return false;
  if (hasScanned_ && nowMs - lastScanRequestMs_ < kMinScanGapMs) return false;
  hasScanned_ = true;
  lastScanRequestMs_ = nowMs;
  scanRequested_ = true;
  hasRequests_ = true;
  status_.scan = ScanState::Scanning;  // la web ve "buscando" de inmediato
  return true;
}

bool StationManager::requestConnect(const char *ssid, const char *password) {
  const size_t ssidLen = strlen(ssid);
  const size_t passLen = strlen(password);
  if (ssidLen == 0 || ssidLen > kMaxSsidLen) return false;
  if (passLen < kMinPasswordLen || passLen > kMaxPasswordLen) return false;

  std::lock_guard<std::mutex> lock(mutex_);
  wipe(requested_);
  memcpy(requested_.ssid, ssid, ssidLen);
  memcpy(requested_.password, password, passLen);
  connectRequested_ = true;
  forgetRequested_ = false;
  hasRequests_ = true;
  return true;
}

void StationManager::requestForget() {
  std::lock_guard<std::mutex> lock(mutex_);
  forgetRequested_ = true;
  connectRequested_ = false;
  hasRequests_ = true;
  wipe(requested_);
}

StationManager::Status StationManager::status() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return status_;
}

size_t StationManager::copyNetworks(Network *out, size_t maxCount) const {
  std::lock_guard<std::mutex> lock(mutex_);
  const size_t count = min(networkCount_, maxCount);
  memcpy(out, networks_, count * sizeof(Network));
  return count;
}

// --------------------------------------------------------- lógica (loop) ---

void StationManager::begin(uint32_t nowMs) {
  WiFi.setAutoReconnect(false);             // la reconexión la gestiona update()
  WiFi.setMinSecurity(WIFI_AUTH_WPA2_PSK);  // nunca conectar a abiertas/WEP/WPA1

  WiFi.onEvent([this](arduino_event_id_t, arduino_event_info_t info) {
    disconnectReason_ = info.wifi_sta_disconnected.reason;
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);

  prefs_.begin(kNvsNamespace, false);
  // isKey() primero: leer una clave inexistente imprime un error del framework.
  if (prefs_.isKey(kPrefsSsid) && prefs_.isKey(kPrefsPassword)) {
    prefs_.getString(kPrefsSsid, saved_.ssid, sizeof(saved_.ssid));
    prefs_.getString(kPrefsPassword, saved_.password, sizeof(saved_.password));
  }

  if (saved_.valid()) {
    active_ = saved_;
    LOGI("sta", "Red guardada: \"%s\"", active_.ssid);
    startAttempt(nowMs);
  } else {
    LOGI("sta", "Sin red guardada (se configura desde la web)");
  }
}

void StationManager::update(uint32_t nowMs) {
  handleRequests(nowMs);
  serviceScan(nowMs);
  serviceLink(nowMs);
  publishStatus(nowMs);
}

void StationManager::publishStatus(uint32_t nowMs) {
  // Copia del estado para la web, solo cuando cambia. IP y RSSI se leen de la
  // radio al conectar y luego como mucho una vez por segundo.
  const bool changed = link_ != publishedLink_ || strcmp(active_.ssid, publishedSsid_) != 0;
  const bool readRadio = link_ == LinkState::Connected &&
                         (changed || nowMs - lastRadioReadMs_ >= kRadioReadPeriodMs);
  if (!changed && !readRadio) return;

  uint32_t ip = 0;
  int8_t rssi = 0;
  if (readRadio) {
    lastRadioReadMs_ = nowMs;
    ip = static_cast<uint32_t>(WiFi.localIP());
    rssi = static_cast<int8_t>(WiFi.RSSI());
  }
  publishedLink_ = link_;
  strlcpy(publishedSsid_, active_.ssid, sizeof(publishedSsid_));

  std::lock_guard<std::mutex> lock(mutex_);
  status_.link = link_;
  strlcpy(status_.ssid, active_.ssid, sizeof(status_.ssid));
  status_.ip = ip;
  status_.rssi = rssi;
}

void StationManager::handleRequests(uint32_t nowMs) {
  if (!hasRequests_.exchange(false)) return;  // nada pedido: ni mutex ni borrados
  bool scan = false, connect = false, forget = false;
  Credentials requested;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    scan = scanRequested_;
    connect = connectRequested_;
    forget = forgetRequested_;
    if (connect) requested = requested_;
    scanRequested_ = connectRequested_ = forgetRequested_ = false;
    wipe(requested_);
  }

  if (forget) {
    WiFi.disconnectAsync(false, true);  // desconecta y borra la config de la radio (sin bloquear)
    prefs_.clear();
    wipe(saved_);
    wipe(active_);
    activeIsPending_ = false;
    link_ = LinkState::Idle;
    {
      std::lock_guard<std::mutex> lock(mutex_);
      status_.error = nullptr;
    }
    LOGI("sta", "Red olvidada");
  }

  if (connect) {
    active_ = requested;
    activeIsPending_ = !(saved_.valid() && strcmp(saved_.ssid, requested.ssid) == 0 &&
                         strcmp(saved_.password, requested.password) == 0);
    pendingFailures_ = 0;
    backoffMs_ = kInitialBackoffMs;
    {
      std::lock_guard<std::mutex> lock(mutex_);
      status_.error = nullptr;
    }
    WiFi.disconnectAsync();
    LOGI("sta", "Probando la red \"%s\"", active_.ssid);
    if (scanning_) {
      scheduleRetry(nowMs);  // se conectará al terminar el escaneo
    } else {
      startAttempt(nowMs);
    }
  }
  wipe(requested);

  if (scan) startScan(nowMs);
}

void StationManager::startScan(uint32_t nowMs) {
  // La radio no puede escanear mientras negocia una conexión: se aplaza el intento.
  if (link_ == LinkState::Connecting) {
    WiFi.disconnectAsync();
    link_ = LinkState::WaitingRetry;
    retryAtMs_ = nowMs;
  }
  // Mientras escanea, la radio sale del canal del AP: cuanto más corto el
  // escaneo, menos se nota en la web. 120 ms por canal basta para escaneo
  // activo (13 canales ≈ 1,6 s; el valor por defecto, 300 ms, son ≈ 4 s).
  const int16_t result = WiFi.scanNetworks(true /*async*/, false /*ocultas*/, false /*pasivo*/,
                                           kScanMsPerChannel);
  std::lock_guard<std::mutex> lock(mutex_);
  if (result == WIFI_SCAN_FAILED) {
    status_.scan = ScanState::Failed;
    LOGW("sta", "No se pudo iniciar el escaneo");
    return;
  }
  scanning_ = true;
  scanStartMs_ = nowMs;
  status_.scan = ScanState::Scanning;
}

void StationManager::serviceScan(uint32_t nowMs) {
  if (!scanning_) return;
  const int16_t result = WiFi.scanComplete();
  if (result == WIFI_SCAN_RUNNING) {
    if (nowMs - scanStartMs_ < kScanTimeoutMs) return;
    WiFi.scanDelete();
    scanning_ = false;
    std::lock_guard<std::mutex> lock(mutex_);
    status_.scan = ScanState::Failed;
    return;
  }

  scanning_ = false;
  std::lock_guard<std::mutex> lock(mutex_);
  if (result < 0) {
    status_.scan = ScanState::Failed;
    return;
  }

  // Copia resultados sin duplicados (mismo SSID en varios puntos de acceso:
  // se queda el de mejor señal), ordenados de mejor a peor señal.
  networkCount_ = 0;
  for (int16_t i = 0; i < result; ++i) {
    const String ssid = WiFi.SSID(i);
    if (ssid.isEmpty() || ssid.length() > kMaxSsidLen) continue;
    const int8_t rssi = static_cast<int8_t>(WiFi.RSSI(i));

    Network *slot = nullptr;
    for (size_t j = 0; j < networkCount_; ++j) {
      if (strcmp(networks_[j].ssid, ssid.c_str()) == 0) { slot = &networks_[j]; break; }
    }
    if (slot != nullptr && slot->rssi >= rssi) continue;
    if (slot == nullptr) {
      if (networkCount_ >= kMaxNetworks) continue;
      slot = &networks_[networkCount_++];
    }
    strlcpy(slot->ssid, ssid.c_str(), sizeof(slot->ssid));
    slot->rssi = rssi;
    slot->channel = static_cast<uint8_t>(WiFi.channel(i));
    slot->auth = WiFi.encryptionType(i);
  }
  std::sort(networks_, networks_ + networkCount_,
            [](const Network &a, const Network &b) { return a.rssi > b.rssi; });
  WiFi.scanDelete();
  status_.scan = ScanState::Done;
  LOGI("sta", "Escaneo terminado: %u redes", static_cast<unsigned>(networkCount_));
}

void StationManager::startAttempt(uint32_t nowMs) {
  disconnectReason_ = 0;
  WiFi.begin(active_.ssid, active_.password);  // no bloquea
  link_ = LinkState::Connecting;
  attemptStartMs_ = nowMs;
}

void StationManager::scheduleRetry(uint32_t nowMs) {
  link_ = LinkState::WaitingRetry;
  retryAtMs_ = nowMs + backoffMs_;
  backoffMs_ = min(backoffMs_ * 2, kMaxBackoffMs);
}

void StationManager::attemptFailed(uint32_t nowMs, const char *reason) {
  WiFi.disconnectAsync();
  {
    std::lock_guard<std::mutex> lock(mutex_);
    status_.error = reason;
  }
  LOGW("sta", "\"%s\": %s", active_.ssid, reason);

  if (activeIsPending_ && ++pendingFailures_ >= kPendingMaxFailures) {
    // Las credenciales nuevas no funcionan: no se guardan y se vuelve a la anterior.
    activeIsPending_ = false;
    backoffMs_ = kInitialBackoffMs;
    if (saved_.valid()) {
      active_ = saved_;
      LOGI("sta", "Volviendo a la red guardada \"%s\"", active_.ssid);
      scheduleRetry(nowMs);
    } else {
      wipe(active_);
      link_ = LinkState::Idle;
    }
    return;
  }
  scheduleRetry(nowMs);
}

void StationManager::saveCredentials(const Credentials &creds) {
  prefs_.putString(kPrefsSsid, creds.ssid);
  prefs_.putString(kPrefsPassword, creds.password);
  saved_ = creds;
}

void StationManager::serviceLink(uint32_t nowMs) {
  switch (link_) {
    case LinkState::Idle:
      break;

    case LinkState::Connecting: {
      if (WiFi.status() == WL_CONNECTED) {
        link_ = LinkState::Connected;
        backoffMs_ = kInitialBackoffMs;
        pendingFailures_ = 0;
        if (activeIsPending_) {
          saveCredentials(active_);  // funciona: ahora sí se guarda
          activeIsPending_ = false;
        }
        {
          std::lock_guard<std::mutex> lock(mutex_);
          status_.error = nullptr;
        }
        LOGI("sta", "Conectado a \"%s\". IP %s, RSSI %d dBm", active_.ssid,
                      WiFi.localIP().toString().c_str(), WiFi.RSSI());
        break;
      }
      // ASSOC_LEAVE es la desconexión que provocamos nosotros: no es un fallo.
      const uint8_t reason = disconnectReason_.exchange(0);
      if (reason != 0 && reason != WIFI_REASON_ASSOC_LEAVE) {
        attemptFailed(nowMs, reasonText(reason));
      } else if (nowMs - attemptStartMs_ >= kConnectTimeoutMs) {
        attemptFailed(nowMs, "Tiempo de conexión agotado");
      }
      break;
    }

    case LinkState::Connected:
      if (WiFi.status() != WL_CONNECTED) {
        backoffMs_ = kInitialBackoffMs;
        {
          std::lock_guard<std::mutex> lock(mutex_);
          status_.error = "Conexión perdida";
        }
        LOGW("sta", "Conexion con \"%s\" perdida", active_.ssid);
        scheduleRetry(nowMs);
      }
      break;

    case LinkState::WaitingRetry:
      if (!scanning_ && static_cast<int32_t>(nowMs - retryAtMs_) >= 0) startAttempt(nowMs);
      break;
  }
}
