#include "App.h"

#include <ESPmDNS.h>
#include <esp_heap_caps.h>

#include "Log.h"

App::App(const Config &c)
    : config_(c),
      servo_(c.servo),
      alarm_(c.alarmPin),
      factoryReset_(c.factoryResetPin, c.factoryResetWifiHoldMs, c.factoryResetAllHoldMs),
      statusLed_(c.statusLedPin, c.statusLedBrightnessPct),
      door_(servo_, settings_, clock_),
      scheduler_(settings_, door_, clock_, alarm_),
      wifi_(c.wifi),
      wifiReport_(wifi_, station_),
      auth_(c.admin),
      web_(auth_, c.tls),
      systemApi_(factoryReset_, firmware_, auth_),
      wifiApi_(wifi_, station_),
      settingsApi_(settings_, door_, clock_),
      panelApi_({servo_, door_, settings_, scheduler_, clock_, alarm_, auth_, wifiApi_, systemApi_}) {
  // Las rutas se registran antes de que el servidor arranque (en update()).
  panelApi_.registerRoutes(web_);
  settingsApi_.registerRoutes(web_);
  wifiApi_.registerRoutes(web_);
  systemApi_.registerRoutes(web_);
}

void App::begin() {
  const uint32_t now = millis();
  statusLed_.begin();  // LED apagado hasta que haya estado de Wi-Fi
  settings_.begin();
  clock_.setOffsetMinutes(settings_.get().tzOffsetMin);
  door_.begin(now);  // coloca el servo en el último estado guardado
  alarm_.begin();
  factoryReset_.begin();
  wifi_.begin(now);     // primero el AP: fija el modo AP+STA
  station_.begin(now);  // después la red cliente guardada (si hay)
  clock_.begin();       // SNTP: necesita la pila de red ya iniciada
  firmware_.begin();    // ¿firmware nuevo a prueba tras una actualización web?

  // mDNS: anuncia "<hostname>.local" en las redes a las que esté conectado,
  // para entrar sin saber la IP que le dio el router.
  if (MDNS.begin(config_.wifi.hostname)) {
    MDNS.addService("https", "tcp", 443);
  } else {
    LOGW("mdns", "No se pudo iniciar mDNS (se puede entrar por IP)");
  }
  lastHeartbeatMs_ = now;
}

void App::update(uint32_t now) {
  servo_.update(now);
  scheduler_.update(now);
  station_.update(now);
  const StationManager::LinkState link = station_.status().link;
  wifi_.update(now, link == StationManager::LinkState::Connected,
               link != StationManager::LinkState::Idle);
  web_.update(now, wifi_.ready() || link == StationManager::LinkState::Connected);
  updateStatusLed(now);
  wifiReport_.update(now, web_.running());  // informe del Wi-Fi al arrancar y en cada cambio
  printHeartbeat(now);
  serviceConsole();
  factoryReset_.update(now);
  firmware_.update(now, web_.running());  // confirma un firmware nuevo si funciona
}

bool App::stationConnected() const {
  return station_.status().link == StationManager::LinkState::Connected;
}

// LED de estado del Wi-Fi:
//   AP encendido, nadie conectado      -> color "AP encendido" parpadeando lento
//   AP encendido, algún dispositivo    -> color "AP encendido" fijo
//   AP apagado, sin la otra red        -> color "AP apagado" parpadeando lento
//   AP apagado, conectado a otra red   -> color "AP apagado" fijo
// ("AP apagado" incluye cuando está reintentando arrancar tras un fallo.)
void App::updateStatusLed(uint32_t now) {
  if (wifi_.ready()) {
    statusLed_.show(config_.ledApOn,
                    wifi_.clientCount() > 0 ? StatusLed::Pattern::Solid : StatusLed::Pattern::SlowBlink,
                    now);
  } else {
    statusLed_.show(config_.ledApOff,
                    stationConnected() ? StatusLed::Pattern::Solid : StatusLed::Pattern::SlowBlink,
                    now);
  }
}

void App::printHeartbeat(uint32_t now) {
  if (now - lastHeartbeatMs_ < kHeartbeatMs) return;
  lastHeartbeatMs_ = now;
  char clock[20];
  TimeKeeper::format(clock_.now(), clock, sizeof(clock));
  Serial.printf("[estado] %s puerta=%s servo=%u/%u ap=%s clientes=%u sta=%s heap=%u\n",
                clock[0] != '\0' ? clock : "(sin hora)", DoorController::stateName(door_.state()),
                servo_.currentAngle(), servo_.targetAngle(),
                wifi_.ready() ? "ok" : wifi_.state() == WifiSupervisor::State::Off ? "apagado" : "caido",
                wifi_.clientCount(), StationManager::linkStateName(station_.status().link),
                static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)));
}

void App::printSummary() {
  const Settings cfg = settings_.get();
  char clock[20];
  TimeKeeper::format(clock_.now(), clock, sizeof(clock));

  wifiReport_.print("monitor conectado", web_.running());  // toda la info del Wi-Fi

  Serial.println("========== Control de apertura ==========");
  Serial.printf("Hora            : %s (%s)\n", clock[0] != '\0' ? clock : "sin sincronizar",
                TimeKeeper::sourceName(clock_.source()));
  Serial.printf("Servo           : tipo %u grados, pulsos %u-%u us, GPIO%u %s\n", cfg.servoRange,
                cfg.minPulseUs, cfg.maxPulseUs, config_.servo.pin,
                servo_.ready() ? "PWM OK" : "PWM ERROR");
  Serial.printf("Puerta          : %s, %u/%u grados (abierto %u, cerrado %u)\n",
                DoorController::stateName(door_.state()), servo_.currentAngle(),
                servo_.targetAngle(), cfg.openAngle, cfg.closedAngle);
  Serial.printf("Horario         : %s, abre %02u:%02u, cierra %02u:%02u, %u fecha(s) anulada(s)\n",
                cfg.scheduleEnabled ? "ACTIVO" : "desactivado", cfg.openMinute / 60,
                cfg.openMinute % 60, cfg.closeMinute / 60, cfg.closeMinute % 60, cfg.holidayCount);
  Serial.printf("Alarma          : GPIO%u %s\n", alarm_.pin(),
                alarm_.high() ? "ALTO (puesta)" : "BAJO (quitada)");
  Serial.printf("Valores fabrica : GPIO%u a GND %lu s = solo Wi-Fi, %lu s = todo (o desde la web)\n",
                factoryReset_.pin(), static_cast<unsigned long>(factoryReset_.wifiHoldSeconds()),
                static_cast<unsigned long>(factoryReset_.allHoldSeconds()));
  Serial.printf("Memoria libre   : interna %u B, PSRAM %u B\n",
                static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),
                static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
  Serial.println("=========================================");
}

// La consola USB nativa del ESP32-S3 descarta lo escrito mientras el PC no
// tiene el puerto abierto, así que los mensajes del arranque se pierden si el
// monitor se abre después. Por eso, al detectar que el monitor se conecta,
// se imprime un resumen del estado (sin bloquear el arranque esperándolo).
void App::serviceConsole() {
  const bool connected = static_cast<bool>(Serial);
  if (connected && !consoleWasConnected_) printSummary();
  consoleWasConnected_ = connected;
}
