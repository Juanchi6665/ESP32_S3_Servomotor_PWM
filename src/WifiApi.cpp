#include "WifiApi.h"

#include <Arduino.h>
#include <mbedtls/platform_util.h>

#include "HttpUtil.h"

using http::Access;
using http::Activity;

namespace {
// SSID y clave codificados (%XX = 3 bytes por carácter) caben de sobra.
constexpr size_t kMaxWifiBody = 384;

const char *apStateName(const WifiSupervisor &ap) {
  if (ap.ready()) return "on";
  return ap.state() == WifiSupervisor::State::Off ? "off" : "failing";
}
}  // namespace

WifiApi::WifiApi(WifiSupervisor &ap, StationManager &station) : ap_(ap), station_(station) {}

void WifiApi::registerRoutes(SecureWebServer &server) {
  // La web sondea /networks mientras dura un escaneo que pidió el usuario: Background.
  server.addRoute({"/api/wifi/networks", HTTP_GET, Access::Session, Activity::Background, 0, this,
                   &http::bind<WifiApi, &WifiApi::getNetworks>});
  server.addRoute({"/api/wifi/scan", HTTP_POST, Access::Mutation, Activity::User, 0, this,
                   &http::bind<WifiApi, &WifiApi::postScan>});
  server.addRoute({"/api/wifi/connect", HTTP_POST, Access::Mutation, Activity::User, kMaxWifiBody,
                   this, &http::bind<WifiApi, &WifiApi::postConnect>});
  server.addRoute({"/api/wifi/forget", HTTP_POST, Access::Mutation, Activity::User, 0, this,
                   &http::bind<WifiApi, &WifiApi::postForget>});
}

void WifiApi::writeStatus(JsonWriter &json) const {
  json.number("clients", ap_.clientCount());

  json.beginObject("ap");
  json.string("state", apStateName(ap_));
  json.number("offIn", ap_.secondsUntilOff());
  char host[48];
  snprintf(host, sizeof(host), "%s.local", ap_.hostname());
  json.string("host", host);
  json.string("ssid", ap_.config().ssid);  // la web lo muestra en lugar de un nombre fijo
  json.string("ip", WifiSupervisor::kApIp.toString().c_str());
  json.end();

  const StationManager::Status sta = station_.status();
  char ip[16] = "";
  if (sta.ip != 0) strlcpy(ip, IPAddress(sta.ip).toString().c_str(), sizeof(ip));
  json.beginObject("sta");
  json.string("state", StationManager::linkStateName(sta.link));
  json.string("ssid", sta.ssid);  // texto ajeno: JsonWriter lo escapa
  json.string("ip", ip);
  json.number("rssi", sta.rssi);
  json.string("error", sta.error);  // textos fijos (nullptr -> "")
  json.end();
}

esp_err_t WifiApi::getNetworks(http::Request &request) {
  StationManager::Network networks[StationManager::kMaxNetworks];
  const size_t count = station_.copyNetworks(networks, StationManager::kMaxNetworks);
  const StationManager::Status sta = station_.status();

  http::HttpJsonWriter json(request.raw);
  json.beginObject();
  json.string("scan", StationManager::scanStateName(sta.scan));
  json.beginArray("networks");
  for (size_t i = 0; i < count; ++i) {
    json.beginObject();
    json.string("ssid", networks[i].ssid);  // los SSID los elige cualquiera: siempre escapados
    json.number("rssi", networks[i].rssi);
    json.number("ch", networks[i].channel);
    json.string("auth", StationManager::authName(networks[i].auth));
    json.boolean("ok", StationManager::isSupportedAuth(networks[i].auth));
    json.end();
  }
  json.end();
  json.end();
  return json.send();
}

esp_err_t WifiApi::postScan(http::Request &request) {
  if (!station_.requestScan(millis())) {
    httpd_resp_set_hdr(request.raw, "Retry-After", "5");
    return http::sendJsonError(request.raw, "429 Too Many Requests", "rate");
  }
  return http::sendText(request.raw, "202 Accepted", "application/json", "{\"scan\":\"scanning\"}");
}

esp_err_t WifiApi::postConnect(http::Request &request) {
  // Búferes del tamaño codificado; tras decodificar, StationManager valida las
  // longitudes reales (SSID 1-32, clave 8-63).
  char ssid[StationManager::kMaxSsidLen * 3 + 1];
  char password[StationManager::kMaxPasswordLen * 3 + 1];
  const bool ok = http::formField(request.body, "ssid", ssid, sizeof(ssid)) &&
                  http::formField(request.body, "password", password, sizeof(password)) &&
                  station_.requestConnect(ssid, password);
  mbedtls_platform_zeroize(password, sizeof(password));  // la clave no queda en esta pila
  if (!ok) return http::sendJsonError(request.raw, "400 Bad Request", "invalid");
  return http::sendText(request.raw, "202 Accepted", "application/json", "{\"sta\":\"connecting\"}");
}

esp_err_t WifiApi::postForget(http::Request &request) {
  station_.requestForget();
  return http::sendText(request.raw, "202 Accepted", "application/json", "{\"sta\":\"idle\"}");
}
