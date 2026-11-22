#include "WifiReport.h"

#include <WiFi.h>
#include <cstring>
#include <esp_netif.h>
#include <esp_wifi.h>

namespace {

const char *apStateText(WifiSupervisor::State state) {
  switch (state) {
    case WifiSupervisor::State::Running: return "encendida";
    case WifiSupervisor::State::Off: return "apagada";
    case WifiSupervisor::State::WaitingRetry:
    default: return "reintentando";
  }
}

const char *staStateText(StationManager::LinkState state) {
  switch (state) {
    case StationManager::LinkState::Connecting: return "conectando";
    case StationManager::LinkState::Connected: return "conectada";
    case StationManager::LinkState::WaitingRetry: return "reintentando";
    case StationManager::LinkState::Idle:
    default: return "sin red guardada";
  }
}

uint8_t currentChannel() {
  uint8_t primary = 0;
  wifi_second_chan_t second;
  return esp_wifi_get_channel(&primary, &second) == ESP_OK ? primary : 0;
}

String ipText(uint32_t ip) { return ip == 0 ? String("-") : IPAddress(ip).toString(); }

// Añade "texto" a `out` separando con "; ".
void append(char *out, size_t size, const char *text) {
  if (out[0] != '\0') strlcat(out, "; ", size);
  strlcat(out, text, size);
}

}  // namespace

bool WifiReport::Snapshot::operator==(const Snapshot &o) const {
  return apState == o.apState && apClients == o.apClients && channel == o.channel &&
         staLink == o.staLink && strcmp(staSsid, o.staSsid) == 0 && staIp == o.staIp &&
         staError == o.staError && webRunning == o.webRunning;
}

WifiReport::Snapshot WifiReport::take(bool webRunning) const {
  const StationManager::Status sta = station_.status();
  Snapshot s{};
  s.apState = ap_.state();
  s.apClients = ap_.clientCount();
  s.channel = currentChannel();
  s.staLink = sta.link;
  strlcpy(s.staSsid, sta.ssid, sizeof(s.staSsid));
  s.staIp = sta.link == StationManager::LinkState::Connected ? static_cast<uint32_t>(WiFi.localIP()) : 0;
  s.staError = sta.error;
  s.webRunning = webRunning;
  return s;
}

void WifiReport::update(uint32_t nowMs, bool webRunning) {
  if (!hasPrinted_ && nowMs < kFirstReportMs) return;
  if (nowMs - lastSampleMs_ < kSampleMs) return;
  lastSampleMs_ = nowMs;

  const Snapshot now = take(webRunning);
  if (!hasPrinted_) {
    // Primera muestra: informe de arranque (si el monitor no está abierto se
    // pierde, pero se repite al abrirlo; ver serviceConsole en main.cpp).
    print("arranque", webRunning);
    return;
  }
  if (now == printed_) {
    hasCandidate_ = false;  // volvió a como estaba: no hay nada que contar
    return;
  }
  if (!hasCandidate_ || !(now == candidate_)) {
    candidate_ = now;  // cambio nuevo: esperar a que se estabilice
    hasCandidate_ = true;
    candidateSinceMs_ = nowMs;
    return;
  }
  if (nowMs - candidateSinceMs_ < kSettleMs) return;

  char changes[256] = "";
  describeChanges(printed_, now, changes, sizeof(changes));
  Serial.printf("\n[wifi] CAMBIO: %s\n", changes);
  print("cambio", webRunning);
}

void WifiReport::describeChanges(const Snapshot &a, const Snapshot &b, char *out, size_t size) const {
  char item[128];
  if (a.apState != b.apState) {
    snprintf(item, sizeof(item), "red propia %s -> %s", apStateText(a.apState), apStateText(b.apState));
    append(out, size, item);
  }
  if (a.apClients != b.apClients) {
    snprintf(item, sizeof(item), "dispositivos %u -> %u", a.apClients, b.apClients);
    append(out, size, item);
  }
  if (a.staLink != b.staLink || strcmp(a.staSsid, b.staSsid) != 0) {
    snprintf(item, sizeof(item), "red cliente %s -> %s \"%s\"", staStateText(a.staLink),
             staStateText(b.staLink), b.staSsid);
    append(out, size, item);
  }
  if (a.staIp != b.staIp) {
    snprintf(item, sizeof(item), "IP cliente %s -> %s", ipText(a.staIp).c_str(), ipText(b.staIp).c_str());
    append(out, size, item);
  }
  if (a.staError != b.staError && b.staError != nullptr) {
    snprintf(item, sizeof(item), "error: %s", b.staError);
    append(out, size, item);
  }
  if (a.channel != b.channel) {
    snprintf(item, sizeof(item), "canal %u -> %u", a.channel, b.channel);
    append(out, size, item);
  }
  if (a.webRunning != b.webRunning) {
    append(out, size, b.webRunning ? "servidor web en marcha" : "servidor web parado");
  }
}

void WifiReport::print(const char *reason, bool webRunning) {
  printed_ = take(webRunning);
  hasPrinted_ = true;
  hasCandidate_ = false;

  wifi_mode_t mode = WIFI_MODE_NULL;
  esp_wifi_get_mode(&mode);
  const char *modeText = mode == WIFI_MODE_APSTA ? "AP + cliente"
                         : mode == WIFI_MODE_AP  ? "solo AP"
                         : mode == WIFI_MODE_STA ? "solo cliente"
                                                 : "apagado";

  Serial.printf("\n=============== Wi-Fi (%s) ===============\n", reason);
  Serial.printf("Modo radio      : %s, canal %u\n", modeText, printed_.channel);
  printAccessPoint();
  printStation();
  Serial.printf("Acceso web      : servidor %s\n", webRunning ? "ESCUCHANDO (443)" : "PARADO");
  if (ap_.ready()) {
    Serial.printf("                  https://%s/  (desde la red propia)\n",
                  WifiSupervisor::kApIp.toString().c_str());
  }
  if (printed_.staIp != 0) {
    Serial.printf("                  https://%s.local/  o  https://%s/  (desde \"%s\")\n",
                  ap_.hostname(), ipText(printed_.staIp).c_str(), printed_.staSsid);
  }
  Serial.println("==================================================");
}

void WifiReport::printAccessPoint() const {
  const WifiSupervisor::Config &cfg = ap_.config();
  Serial.printf("-- Red propia (AP) \"%s\" --\n", cfg.ssid);
  if (!ap_.ready()) {
    Serial.printf("Estado          : %s\n", ap_.state() == WifiSupervisor::State::Off
                                               ? "APAGADA (el ESP32 está en otra red)"
                                               : "REINTENTANDO (no arrancó)");
    return;
  }
  const int32_t offIn = ap_.secondsUntilOff();
  if (offIn >= 0) {
    Serial.printf("Estado          : ENCENDIDA (se apagará en %ld s)\n", static_cast<long>(offIn));
  } else {
    Serial.println("Estado          : ENCENDIDA");
  }
  Serial.printf("Seguridad       : %s, AES-CCMP, PMF; clave: (oculta)\n",
                cfg.wpa3Only ? "WPA3" : "WPA2/WPA3");
  Serial.printf("IP / MAC        : %s/24  %s\n", WiFi.softAPIP().toString().c_str(),
                WiFi.softAPmacAddress().c_str());

  // Dispositivos conectados con su MAC y la IP que les dio el DHCP del AP.
  wifi_sta_list_t list{};
  if (esp_wifi_ap_get_sta_list(&list) != ESP_OK) list.num = 0;
  Serial.printf("Dispositivos    : %d de %u\n", list.num, cfg.maxClients);
  esp_netif_pair_mac_ip_t pairs[ESP_WIFI_MAX_CONN_NUM] = {};
  for (int i = 0; i < list.num; ++i) memcpy(pairs[i].mac, list.sta[i].mac, 6);
  esp_netif_t *netif = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
  const bool haveIps = netif != nullptr && list.num > 0 &&
                       esp_netif_dhcps_get_clients_by_mac(netif, list.num, pairs) == ESP_OK;
  for (int i = 0; i < list.num; ++i) {
    const uint8_t *m = list.sta[i].mac;
    Serial.printf("  - %02X:%02X:%02X:%02X:%02X:%02X  IP %s  señal %d dBm\n", m[0], m[1], m[2], m[3],
                  m[4], m[5], haveIps && pairs[i].ip.addr != 0 ? ipText(pairs[i].ip.addr).c_str() : "(sin IP aún)",
                  list.sta[i].rssi);
  }
}

void WifiReport::printStation() const {
  const StationManager::Status sta = station_.status();
  Serial.println("-- Red cliente (STA) --");
  if (sta.link == StationManager::LinkState::Idle) {
    Serial.printf("Estado          : sin red guardada%s%s\n", sta.error != nullptr ? " - último error: " : "",
                  sta.error != nullptr ? sta.error : "");
    Serial.printf("MAC             : %s\n", WiFi.macAddress().c_str());
    return;
  }
  Serial.printf("Estado          : %s a \"%s\"%s%s; clave: (oculta)\n", staStateText(sta.link), sta.ssid,
                sta.error != nullptr ? " - " : "", sta.error != nullptr ? sta.error : "");
  if (sta.link == StationManager::LinkState::Connected) {
    Serial.printf("IP              : %s  máscara %s\n", WiFi.localIP().toString().c_str(),
                  WiFi.subnetMask().toString().c_str());
    Serial.printf("Puerta / DNS    : %s / %s\n", WiFi.gatewayIP().toString().c_str(),
                  WiFi.dnsIP(0).toString().c_str());
    Serial.printf("Señal / BSSID   : %d dBm / %s\n", WiFi.RSSI(), WiFi.BSSIDstr().c_str());
  }
  Serial.printf("MAC             : %s\n", WiFi.macAddress().c_str());
}
