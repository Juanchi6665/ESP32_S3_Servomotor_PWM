#include "App.h"

#include <ESPmDNS.h>
#include <esp_heap_caps.h>

#include "InputRules.h"
#include "Log.h"

App::App(const Config &c)
    : config_(c),
      servo_(c.servo),
      rtc_(c.rtcSdaPin, c.rtcSclPin),
      clock_(rtc_),
      factoryReset_(c.factoryResetPin, c.factoryResetWifiHoldMs, c.factoryResetAllHoldMs),
      statusLed_(c.statusLedPin),
      door_(servo_, settings_, clock_),
      relays_(c.relay1Pin, c.relay2Pin, settings_, clock_),
      closeSensor_(c.closeSensorPin, settings_),
      actuators_(settings_, closeSensor_, door_, relays_),
      inputs_(c.inputPins, settings_, clock_, actuators_),
      scheduler_(settings_, actuators_, clock_),
      wifi_(c.wifi),
      wifiReport_(wifi_, station_),
      auth_(c.admin, users_),
      web_(auth_, c.tls),
      systemApi_(factoryReset_, firmware_, auth_, users_),
      wifiApi_(wifi_, station_),
      settingsApi_(settings_, actuators_, clock_),
      ioApi_(settings_, actuators_, relays_, inputs_, closeSensor_, clock_),
      panelApi_({servo_, door_, actuators_, settings_, scheduler_, clock_, auth_, wifiApi_, systemApi_,
                 ioApi_}) {
  // Las rutas se registran antes de que el servidor arranque (en update()).
  panelApi_.registerRoutes(web_);
  settingsApi_.registerRoutes(web_);
  ioApi_.registerRoutes(web_);
  wifiApi_.registerRoutes(web_);
  systemApi_.registerRoutes(web_);
}

void App::begin() {
  const uint32_t now = millis();
  statusLed_.begin();  // LED apagado hasta la prueba de colores
  settings_.begin();
  statusLed_.setBrightness(settings_.get().led.brightnessPct);
  relays_.begin();  // cuanto antes: las dos salidas del par apagadas
  clock_.setOffsetMinutes(settings_.get().tzOffsetMin);
  door_.begin(now);  // coloca el servo en el último estado guardado
  closeSensor_.begin();
  inputs_.begin();
  factoryReset_.begin();
  users_.begin();       // contraseña de "Usuario" (antes de que arranque la web)
  wifi_.begin(now);     // primero el AP: fija el modo AP+STA
  station_.begin(now);  // después la red cliente guardada (si hay)
  clock_.begin();       // DS3231 + SNTP (necesita la pila de red ya iniciada)
  firmware_.begin();    // ¿firmware nuevo a prueba tras una actualización web?

  // mDNS: anuncia "<hostname>.local" en las redes a las que esté conectado,
  // para entrar sin saber la IP que le dio el router.
  if (MDNS.begin(config_.wifi.hostname)) {
    MDNS.addService("https", "tcp", 443);
  } else {
    LOGW("mdns", "No se pudo iniciar mDNS (se puede entrar por IP)");
  }
  lastHeartbeatMs_ = now;
  ledBootMs_ = millis();  // la prueba de colores empieza al terminar el arranque
}

void App::update(uint32_t now) {
  servo_.update(now);
  closeSensor_.update(now);
  inputs_.update(now);  // entradas digitales -> actuadores asociados
  clock_.update(now);   // DS3231: hora al arrancar, puesta en hora y corrección horaria
  scheduler_.update(now);
  actuators_.update();   // cierres pendientes: se ejecutan al activarse el sensor
  relays_.update();      // pulsos del par: los apaga al cumplirse el tiempo (y rampa PWM)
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

// Datos para LedRules (qué color toca: ver la tabla en LedRules.h).
led_rules::Inputs App::ledInputs(uint32_t now, const Settings &cfg) const {
  led_rules::Inputs in;
  in.sinceBootMs = now - ledBootMs_;
  switch (factoryReset_.stage(now)) {
    case FactoryReset::Stage::Holding: in.button = led_rules::ButtonStage::Holding; break;
    case FactoryReset::Stage::WifiReady: in.button = led_rules::ButtonStage::WifiReady; break;
    case FactoryReset::Stage::AllReady: in.button = led_rules::ButtonStage::AllReady; break;
    case FactoryReset::Stage::Idle:
    default: break;
  }
  // Modo noche: solo con hora válida (sin hora no se sabe si es de noche).
  const TimeKeeper::LocalTime local = clock_.now();
  in.night = cfg.led.nightOff && local.valid &&
             led_rules::inNightWindow(local.minuteOfDay, cfg.led.nightStartMin, cfg.led.nightEndMin);
  // Alarma = Entrada 1 habilitada y en su nivel activo ("solo fechas anuladas" no cuenta).
  const InputSettings &alarm = cfg.inputs[0];
  in.alarm = alarm.enabled && input_rules::isActiveLevel(inputs_.high(0), alarm.activeLow);
  // Apertura: el par de relés; si está deshabilitado, el servo; sin ninguno, "cerrado".
  if (actuators_.isEnabled(ActuatorId::Relay1)) {
    in.open = actuators_.stateOf(ActuatorId::Relay1) != DoorState::Closed;
    in.closePending = actuators_.closePending(ActuatorId::Relay1);
    in.moving = relays_.status().active != ActuatorCommand::None;  // pulso (o su tiempo muerto)
  } else if (actuators_.isEnabled(ActuatorId::Servo)) {
    in.open = actuators_.stateOf(ActuatorId::Servo) != DoorState::Closed;  // manual = abierto
    in.closePending = actuators_.closePending(ActuatorId::Servo);
    in.moving = servo_.moving();
  }
  in.sensorEnabled = cfg.closeSensorEnabled;
  in.doorClosed = closeSensor_.active();
  return in;
}

void App::updateStatusLed(uint32_t now) {
  if (!ledEvaluated_ || now - lastLedEvalMs_ >= kLedEvalMs) {
    lastLedEvalMs_ = now;
    const Settings cfg = settings_.get();
    statusLed_.setBrightness(cfg.led.brightnessPct);
    const led_rules::Inputs in = ledInputs(now, cfg);
    const led_rules::Output out = led_rules::decide(in);
    const bool changed = !ledEvaluated_ || out.color != led_.color || out.pattern != led_.pattern;
    if (changed && in.sinceBootMs >= 3 * led_rules::kBootStepMs) {
      LOGI("led", "%s %s: %s", led_rules::colorName(out.color), led_rules::patternName(out.pattern),
           out.meaning);
    }
    led_ = out;
    ledEvaluated_ = true;
  }
  statusLed_.show(led_rules::rgb(led_.color), led_.pattern, now);
}

void App::printHeartbeat(uint32_t now) {
  if (now - lastHeartbeatMs_ < kHeartbeatMs) return;
  lastHeartbeatMs_ = now;
  char clock[20];
  TimeKeeper::format(clock_.now(), clock, sizeof(clock));
  Serial.printf("[estado] %s puerta=%s servo=%u/%u rele1=%s rele2=%s sensor=%s entradas=%c%c%c ap=%s "
                "clientes=%u sta=%s heap=%u\n",
                clock[0] != '\0' ? clock : "(sin hora)", DoorController::stateName(door_.state()),
                servo_.currentAngle(), servo_.targetAngle(), relays_.relay1Energized() ? "on" : "off",
                relays_.relay2Energized() ? "on" : "off", closeSensor_.active() ? "activado" : "no",
                inputs_.high(0) ? '1' : '0', inputs_.high(1) ? '1' : '0', inputs_.high(2) ? '1' : '0',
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
  const TimeKeeper::RtcState rtc = clock_.rtcState();
  Serial.printf("Reloj DS3231    : %s (SDA GPIO%u, SCL GPIO%u)\n",
                rtc == TimeKeeper::RtcState::Ok        ? "OK, con hora"
                : rtc == TimeKeeper::RtcState::Stopped ? "SIN HORA (se pondra en hora al sincronizar; revisa la pila)"
                                                       : "no detectado",
                rtc_.sdaPin(), rtc_.sclPin());
  Serial.printf("Servo           : tipo %u grados, pulsos %u-%u us, GPIO%u %s\n", cfg.servoRange,
                cfg.minPulseUs, cfg.maxPulseUs, config_.servo.pin,
                servo_.ready() ? "PWM OK" : "PWM ERROR");
  Serial.printf("Puerta          : %s, %u/%u grados (abierto %u, cerrado %u)\n",
                DoorController::stateName(door_.state()), servo_.currentAngle(),
                servo_.targetAngle(), cfg.openAngle, cfg.closedAngle);
  Serial.printf("Horario         : %s, abre %02u:%02u, cierra %02u:%02u, %u fecha(s) anulada(s)\n",
                cfg.scheduleEnabled ? "ACTIVO" : "desactivado", cfg.openMinute / 60,
                cfg.openMinute % 60, cfg.closeMinute / 60, cfg.closeMinute % 60, cfg.holidayCount);
  for (size_t i = 0; i < kActuatorCount; ++i) {
    const ActuatorId id = static_cast<ActuatorId>(i);
    const ActuatorSettings &a = cfg.actuators[i];
    const bool follower = !ActuatorBank::isCommandable(id);  // relé 2: la salida de cerrar del par
    Serial.printf("Actuador %u      : %s - %s%s, %s%s\n", static_cast<unsigned>(i + 1), a.name,
                  actuators_.isEnabled(id) ? "habilitado" : "DESHABILITADO",
                  !follower && a.scheduled ? " (con horario)" : "",
                  DoorController::stateName(actuators_.stateOf(id)),
                  follower ? " (salida de cerrar del par)"
                  : actuators_.closePending(id) ? " - CIERRE PENDIENTE"
                                                : "");
  }
  const PairOutputSettings &po = cfg.pairOutput;
  const RelayPair::Status rs = relays_.status();
  Serial.printf("Par de salidas  : GPIO%u abre, GPIO%u cierra, tipo %s, pulsos abrir %u,%u s / cerrar %u,%u s%s\n",
                relays_.relay1Pin(), relays_.relay2Pin(), po.kind == OutputKind::Pwm ? "PWM" : "rele",
                po.openTenths / 10, po.openTenths % 10, po.closePulseTenths() / 10, po.closePulseTenths() % 10,
                po.sameTime ? " (mismo tiempo)" : "");
  if (po.kind == OutputKind::Pwm) {
    Serial.printf("PWM del par     : %lu Hz, ciclo %u %%, rampa %u ms, %s\n",
                  static_cast<unsigned long>(po.pwmFrequencyHz), po.pwmDutyPercent, po.pwmRampMs,
                  rs.pwmReady ? "LEDC OK" : "LEDC ERROR");
  }
  Serial.printf("Sensor cierre   : GPIO%u en %s = puerta %s (puerta %s con BAJO), %s\n", closeSensor_.pin(),
                closeSensor_.pinHigh() ? "ALTO" : "BAJO", closeSensor_.active() ? "CERRADA" : "abierta",
                closeSensor_.openLow() ? "abierta" : "cerrada",
                cfg.closeSensorEnabled ? "habilitado (cerrar exige sensor)" : "deshabilitado (no bloquea)");
  for (size_t i = 0; i < kInputCount; ++i) {
    Serial.printf("Entrada %u       : %s - GPIO%u %s (%s, activa en %s)%s\n", static_cast<unsigned>(i + 1),
                  cfg.inputs[i].name, inputs_.pin(i), inputs_.high(i) ? "ALTO" : "BAJO",
                  input_rules::isActiveLevel(inputs_.high(i), cfg.inputs[i].activeLow) ? "ACTIVA" : "inactiva",
                  cfg.inputs[i].activeLow ? "BAJO" : "ALTO",
                  !cfg.inputs[i].enabled         ? " (DESHABILITADA)"
                  : cfg.inputs[i].holidaysOnly ? " (solo fechas anuladas)"
                                               : "");
  }
  Serial.printf("LED             : %s %s - %s (brillo %u %%%s)\n", led_rules::colorName(led_.color),
                led_rules::patternName(led_.pattern), led_.meaning, cfg.led.brightnessPct,
                cfg.led.nightOff ? ", modo noche" : "");
  Serial.printf("Usuario web     : %s\n",
                users_.enabled() ? "activado (solo pantalla Control)" : "desactivado (Admin le pone contrasena en Ajustes)");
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
