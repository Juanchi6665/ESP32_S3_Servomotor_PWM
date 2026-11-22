# CODEMAP — índice generado del proyecto

> **Generado por `tools/gen_codemap.py` en cada compilación. No editar a mano.**
> Contexto curado (arquitectura, reglas, recetas): `CLAUDE.md`.
> Huella de las fuentes: `0f2c9aeb1753`

## Módulos y archivos

| Módulo / archivo | Líneas (.h / .cpp) | Propósito |
|---|---|---|
| `src/Actuator` | 24 / — | Interfaz común de los actuadores (servo y relés). Quien manda (horario, |
| `src/ActuatorBank` | 66 / 140 | Resultado de una orden. |
| `src/App` | 113 / 173 | La aplicación completa: es dueña de todos los módulos, los crea en orden de |
| `src/BoardPins` | 39 / — | Reglas de pines de la placa HW-678 (clon ESP32-S3-DevKitC-1, módulo N16R8). |
| `src/CloseInterlock` | 33 / 30 | Enclavamiento de cierre: el servo y el par de relés solo cierran con el |
| `src/CloseSensor` | 32 / 14 | Sensor de cierre (GPIO5): con él habilitado, el servo y el par de relés solo |
| `src/DebouncedInput` | 30 / 21 | Entrada digital con la resistencia pull-up interna y antirrebote por software, |
| `src/DoorController` | 54 / 82 | Actuador "servo": traduce "abrir" / "cerrar" a ángulos del servo según la |
| `src/DoorState` | 6 / — | Estado de la puerta. Se guarda en NVS como número: no cambiar los valores. |
| `src/FactoryReset` | 69 / 137 | Restablecer valores de fábrica, en dos niveles: |
| `src/FirmwareUpdater` | 80 / 231 | Actualización del firmware desde la web (OTA) con firma digital. |
| `src/FormParser` | 35 / 111 | Validación estricta de campos de formularios web: solo se acepta el formato |
| `src/HttpRoute` | 56 / — | Tipos del router de SecureWebServer: cada ruta DECLARA qué protección |
| `src/HttpUtil` | 57 / 147 | Utilidades HTTP comunes al servidor y a los controladores de la API. |
| `src/InputManager` | 40 / 58 | Las 3 entradas digitales configurables: las lee con antirrebote y, cuando una cambia de |
| `src/InputRules` | 22 / 16 | Reglas de las entradas digitales. Código puro: se prueba en el PC. |
| `src/IoApi` | 41 / 218 | API de entradas y salidas (E/S): |
| `src/JsonWriter` | 63 / 99 | Escribe JSON de forma incremental: pone las comas, las comillas y los cierres, |
| `src/LocalTime` | 21 / 59 | Fecha y hora "locales" desglosadas a partir de segundos locales desde 1970 |
| `src/Log` | 48 / — | Mensajes del firmware por el monitor serie, con etiqueta y nivel: |
| `src/PanelApi` | 59 / 187 | API del panel de control: |
| `src/RelayPair` | 56 / 103 | Actuador "par de relés": dos relés que trabajan juntos y SIEMPRE están en |
| `src/Scheduler` | 45 / 60 | Aplica el horario automático minuto a minuto. Se ejecuta en loop() sin bloquear. |
| `src/ScheduleRules` | 39 / 51 | Reglas del horario automático. Código puro (sin Arduino ni reloj): recibe la |
| `src/SecureWebServer` | 80 / 285 | Servidor web HTTPS (TLS) basado en el componente esp_https_server de ESP-IDF, |
| `src/ServoController` | 73 / 113 | Mueve un servo POSICIONAL (0..maxAngle grados) con el periférico LEDC del |
| `src/Settings` | 119 / 82 | Configuración editable desde la web. Código puro (sin Arduino): la struct y |
| `src/SettingsApi` | 28 / 187 | API de configuración: |
| `src/SettingsMigration` | 128 / 162 | Migración de la configuración guardada entre versiones de formato. |
| `src/SettingsStore` | 31 / 67 | Acceso thread-safe a la configuración (la lee loop() y la escribe la web) y |
| `src/StationManager` | 122 / 406 | Conexión del ESP32 como CLIENTE a otra red Wi-Fi (modo estación, STA), en |
| `src/StatusLed` | 38 / 29 | LED RGB direccionable de la placa (WS2812) que indica el estado del Wi-Fi. |
| `src/SystemApi` | 37 / 173 | API de sistema: acciones sobre el equipo entero. Ambas exigen repetir la |
| `src/TimeKeeper` | 52 / 64 | Reloj del sistema. El ESP32 no tiene pila de reloj: al quitarle la |
| `src/WebAssets` | 1290 / — | GENERADO por tools/build_web.py a partir de web/. NO EDITAR: edita web/ y compila. |
| `src/WebAuth` | 93 / 181 | Autenticación de un único administrador. |
| `src/WifiApi` | 32 / 107 | API de la red Wi-Fi cliente (el ESP32 conectado a otra red): |
| `src/WifiReport` | 55 / 211 | Informe del Wi-Fi por el monitor serie: un bloque con toda la información |
| `src/WifiSupervisor` | 76 / 184 | Crea y vigila el punto de acceso (AP) Wi-Fi propio del ESP32, sin bloquear el loop. |
| `src/main` | — / 141 | Control de apertura con servo y relés — ESP32-S3 (placa HW-678, clon DevKitC-1, N16R8) |
| `web/brand.html` | 2 | Marca: un dial con su aguja (mismo motivo que el indicador del panel). Se inserta en {{BRAND}}. |
| `web/index.html` | 199 | Panel de control (requiere sesión). {{CSS}}, {{JS}} y {{BRAND}} los sustituye |
| `web/login.html` | 13 | Página de acceso. El servidor inserta el mensaje de error (texto fijo) en el |
| `web/style.css` | 172 | Estilos de ServoGate (negro/naranja). Sin estilos inline: la CSP solo permite este archivo. |
| `web/app.js` | 1007 | Lógica del panel: sondeo del estado, mandos, horario, ajustes y Wi-Fi. |
| `tools/build_web.py` | 168 | Genera src/WebAssets.h a partir de los archivos reales de la web (web/). |
| `tools/codemap_hook.py` | 15 |  |
| `tools/gen_codemap.py` | 492 | Genera docs/CODEMAP.md: índice del código para encontrar cosas rápido. |
| `tools/generate_secrets.py` | 224 | Genera include/secrets.h para el firmware del servo. |
| `tools/native_gcc_hook.py` | 17 |  |
| `tools/ota_sign_hook.py` | 29 |  |
| `tools/sign_firmware.py` | 160 | Firma el firmware para la actualización desde la web (OTA). |
| `tools/web_assets_hook.py` | 16 |  |
| `platformio.ini` | 49 |  |

## Constantes de hardware y ajustes (`src/main.cpp`)

| Constante | Valor | Línea | Nota |
|---|---|---:|---|
| `kServoPin` | `14` | 33 | Señal del servo: J1 pin 20, junto a 5V (pin 21) y GND (pin 22). |
| `kServoSpeedDegPerSec` | `120.0f` | 37 | El tipo de servo (45/90/180/360°) y sus pulsos se eligen en la web |
| `kInput1Pin` | `4` | 42 | Entradas digitales configurables (pull-up interno; señal de 3,3 V como máximo). |
| `kInput2Pin` | `6` | 43 |  |
| `kInput3Pin` | `7` | 44 |  |
| `kCloseSensorPin` | `5` | 48 | Sensor de cierre (J1 pin 05): activado = BAJO (contacto a GND). Con él |
| `kRelay1Pin` | `17` | 52 | Par de relés (entrada IN de un módulo de relé): J1 pines 10-11. Siempre |
| `kRelay2Pin` | `18` | 53 |  |
| `kFactoryResetPin` | `13` | 57 | Valores de fábrica con este pin a GND (J1 pin 19): soltar entre 5 y 10 s = |
| `kFactoryResetWifiHoldMs` | `5000` | 58 |  |
| `kFactoryResetAllHoldMs` | `10000` | 59 |  |
| `kStatusLedPin` | `48` | 63 | LED RGB integrado (WS2812) que indica el estado del Wi-Fi: GPIO48 en la |
| `kStatusLedBrightnessPct` | `5` | 76 | brillo máximo = 100 (0 = apagado) |
| `kLedTurquoise` | `{64, 224, 208}` | 77 | AP encendido |
| `kLedGreen` | `{0, 255, 0}` | 78 | AP apagado |
| `kApChannel` | `6` | 81 | Punto de acceso. El nombre y la clave están en secrets.h. |
| `kApMaxClients` | `2` | 82 | cuantos menos, menos superficie de ataque |
| `kApWpa3Only` | `false` | 83 | true = solo WPA3 (equipos antiguos no conectan) |
| `kApOffWhenStationConnected` | `true` | 87 | Con el ESP32 conectado a otra red, el AP se apaga (una red menos que atacar). |
| `kApOffDelayMs` | `60000` | 88 | margen para ver la nueva dirección en la web |
| `kApRestoreDelayMs` | `30000` | 89 | red caída este tiempo -> AP de nuevo |
| `kHostname` | `"servo-esp32"` | 93 | Nombre en la red: https://servo-esp32.local/ (mDNS). Debe coincidir con el |

## Cableado (`src/main.cpp`)

- Instancias globales: `app` (App):126
- `setup()` (línea 130), en orden: `Serial.begin()` → `Serial.println()` → `app.begin()`
- `loop()` (línea 136), en orden: `app.update()` → `delay()`

## Cableado de módulos (`src/App.*`)

- Módulos, en orden de construcción: `servo_` (ServoController):88, `settings_` (SettingsStore):89, `clock_` (TimeKeeper):90, `factoryReset_` (FactoryReset):91, `statusLed_` (StatusLed):92, `door_` (DoorController):93, `relays_` (RelayPair):94, `closeSensor_` (CloseSensor):95, `actuators_` (ActuatorBank):96, `inputs_` (InputManager):97, `scheduler_` (Scheduler):98, `wifi_` (WifiSupervisor):99, `station_` (StationManager):100, `wifiReport_` (WifiReport):101, `auth_` (WebAuth):102, `web_` (SecureWebServer):103, `firmware_` (FirmwareUpdater):104, `systemApi_` (SystemApi):105, `wifiApi_` (WifiApi):106, `settingsApi_` (SettingsApi):107, `ioApi_` (IoApi):108, `panelApi_` (PanelApi):109
- `App::begin()` (`App.cpp:37`), en orden: `statusLed_.begin()` → `settings_.begin()` → `relays_.begin()` → `clock_.setOffsetMinutes()` → `door_.begin()` → `closeSensor_.begin()` → `inputs_.begin()` → `factoryReset_.begin()` → `wifi_.begin()` → `station_.begin()` → `clock_.begin()` → `firmware_.begin()` → `MDNS.addService()` → `LOGW()`
- `App::update()` (`App.cpp:62`), en orden: `servo_.update()` → `closeSensor_.update()` → `inputs_.update()` → `scheduler_.update()` → `actuators_.update()` → `station_.update()` → `wifi_.update()` → `web_.update()` → `updateStatusLed()` → `wifiReport_.update()` → `printHeartbeat()` → `serviceConsole()` → `factoryReset_.update()` → `firmware_.update()`

## Rutas HTTP (router de `SecureWebServer`)

19 rutas de 24 (`kMaxRoutes`). Acceso: Public = nada; Page = sesión o redirige a /login; Session = sesión o 401; Mutation = sesión + origen + CSRF + cuerpo (borrado al terminar). Background = no renueva la inactividad de la sesión.

| Método | Ruta | Acceso | Actividad | Cuerpo máx. | Handler | Definido en |
|---|---|---|---|---:|---|---|
| GET | `/` | Page | User | 0 | `SecureWebServer::getRoot` | `src/SecureWebServer.cpp:183` |
| POST | `/api/door` | Mutation | User | 64 | `PanelApi::postDoor` | `src/PanelApi.cpp:38` |
| POST | `/api/factory-reset` | Mutation | User | 512 | `SystemApi::postFactoryReset` | `src/SystemApi.cpp:84` |
| POST | `/api/firmware` | Mutation | User | 0 | `SystemApi::postFirmware` | `src/SystemApi.cpp:110` |
| GET | `/api/io` | Session | Background | 0 | `IoApi::getIo` | `src/IoApi.cpp:165` |
| POST | `/api/io` | Mutation | User | 1024 | `IoApi::postIo` | `src/IoApi.cpp:167` |
| GET | `/api/settings` | Session | Background | 0 | `SettingsApi::getSettings` | `src/SettingsApi.cpp:99` |
| POST | `/api/settings` | Mutation | User | 1024 | `SettingsApi::postSettings` | `src/SettingsApi.cpp:103` |
| GET | `/api/state` | Session | Background | 0 | `PanelApi::getState` | `src/PanelApi.cpp:36` |
| POST | `/api/time` | Mutation | Background | 64 | `SettingsApi::postTime` | `src/SettingsApi.cpp:164` |
| POST | `/api/wifi/connect` | Mutation | User | 384 | `WifiApi::postConnect` | `src/WifiApi.cpp:91` |
| POST | `/api/wifi/forget` | Mutation | User | 0 | `WifiApi::postForget` | `src/WifiApi.cpp:104` |
| GET | `/api/wifi/networks` | Session | Background | 0 | `WifiApi::getNetworks` | `src/WifiApi.cpp:60` |
| POST | `/api/wifi/scan` | Mutation | User | 0 | `WifiApi::postScan` | `src/WifiApi.cpp:83` |
| GET | `/app.js` | Public | Background | 0 | `SecureWebServer::getScript` | `src/SecureWebServer.cpp:278` |
| GET | `/login` | Public | Background | 0 | `SecureWebServer::getLogin` | `src/SecureWebServer.cpp:188` |
| POST | `/login` | Public | User | 0 | `SecureWebServer::postLogin` | `src/SecureWebServer.cpp:193` |
| POST | `/logout` | Public | User | 0 | `SecureWebServer::postLogout` | `src/SecureWebServer.cpp:254` |
| GET | `/style.css` | Public | Background | 0 | `SecureWebServer::getStyle` | `src/SecureWebServer.cpp:273` |

### Claves JSON de las respuestas (llamadas a `JsonWriter`)

- `IoApi::writeStatus` (`src/IoApi.cpp:84`): `actuators`, `id`, `name`, `commandable`, `enabled`, `scheduled`, `state`, `pending`, `ready`, `sensor`, `pin`, `active`, `inputs`, `high`, `holidaysOnly`
- `IoApi::sendIo` (`src/IoApi.cpp:123`): `nameMax`, `sensorEnabled`, `sensorPin`, `actuators`, `id`, `name`, `commandable`, `enabled`, `scheduled`, `activeLow`, `inputs`, `pin`, `holidaysOnly`, `bindings`, `action`, `mode`
- `PanelApi::sendState` (`src/PanelApi.cpp:109`): `csrf`, `door`, `state`, `target`, `current`, `moving`, `ready`, `open`, `closed`, `max`, `last`, `source`, `at`, `clock`, `valid`, `now`, `tz`, `today`, `holiday`, `schedule`, `enabled`, `next`, `action`, `command`, `id`, `name`, `result`
- `SettingsApi::sendSettings` (`src/SettingsApi.cpp:66`): `servoRange`, `minPulse`, `maxPulse`, `open`, `closed`, `max`, `enabled`, `openTime`, `closeTime`, `openDays`, `closeDays`, `tz`, `maxHolidays`, `holidays`
- `SystemApi::writeStatus` (`src/SystemApi.cpp:43`): `reset`, `pin`, `wifiHold`, `allHold`, `firmware`, `ota`, `pending`, `built`, `partition`
- `WifiApi::writeStatus` (`src/WifiApi.cpp:35`): `clients`, `ap`, `state`, `offIn`, `host`, `ssid`, `ip`, `sta`, `rssi`, `error`
- `WifiApi::getNetworks` (`src/WifiApi.cpp:60`): `scan`, `networks`, `ssid`, `rssi`, `ch`, `auth`, `ok`

## Espacios NVS (datos persistentes)

| Espacio | Definido en | Lo borra el restablecimiento |
|---|---|---|
| `servo-door` | `src/DoorController.h:21` | all |
| `relays` | `src/RelayPair.h:24` | all |
| `servo-cfg` | `src/SettingsStore.h:14` | all |
| `wifi-sta` | `src/StationManager.h:20` | wifi, all |

## Tipos y API pública (cabeceras)

- **`Actuator`** (class, `src/Actuator.h:14`)
  - 16: `virtual ~Actuator() = default;`
  - 19: `virtual void open(const char *source) = 0;`
  - 20: `virtual void close(const char *source) = 0;`
  - 21: `virtual DoorState state() const = 0;`
  - 22: `virtual bool ready() const = 0;`
  - 23: `virtual void applySettings() = 0;`
- **`CommandResult`** (enum, `src/ActuatorBank.h:11`): 
- **`ActuatorBank`** (class, `src/ActuatorBank.h:33`)
  - 35: `ActuatorBank(SettingsStore &settings, CloseSensor &sensor, Actuator &servo, Actuator &relays);`
  - 38: `static bool isCommandable(ActuatorId id) {…}`
  - 40: `Actuator &at(ActuatorId id);`
  - 41: `bool isEnabled(ActuatorId id) const;`
  - 43: `DoorState stateOf(ActuatorId id) const;`
  - 44: `bool closePending(ActuatorId id) const;`
  - 46: `CommandResult command(ActuatorId id, ActuatorCommand command, const char *source);`
  - 48: `void commandScheduled(ActuatorCommand command, const char *source);`
  - 51: `void commandAll(ActuatorCommand command, const char *source, CommandResult (&results)[kCommandableCount]);`
  - 52: `void applySettings();`
  - 55: `void update();`
  - 57: `static const char *idName(ActuatorId id);`
- **`App`** (class, `src/App.h:50`)
  - 70: `explicit App(const Config &config);`
  - 72: `void begin();`
  - 73: `void update(uint32_t nowMs);`
- **`App::Config`** (struct, `src/App.h:52`)
  - 53: `ServoController::Config servo;`
  - 54: `uint8_t inputPins[kInputCount];`
  - 55: `uint8_t relay1Pin;`
  - 56: `uint8_t relay2Pin;`
  - 57: `uint8_t closeSensorPin;`
  - 58: `uint8_t factoryResetPin;`
  - 59: `uint32_t factoryResetWifiHoldMs;`
  - 60: `uint32_t factoryResetAllHoldMs;`
  - 61: `uint8_t statusLedPin;`
  - 62: `uint8_t statusLedBrightnessPct;`
  - 63: `StatusLed::Color ledApOn;`
  - 64: `StatusLed::Color ledApOff;`
  - 65: `WifiSupervisor::Config wifi;`
  - 66: `WebAuth::Credentials admin;`
  - 67: `SecureWebServer::TlsMaterial tls;`
- **`CloseInterlock`** (class, `src/CloseInterlock.h:14`)
  - 17: `static bool closeAllowed(bool sensorEnabled, bool sensorActive) {…}`
  - 22: `void defer(size_t index, const char *source);`
  - 23: `void cancel(size_t index);`
  - 24: `bool isPending(size_t index) const;`
  - 25: `bool anyPending() const;`
  - 29: `bool release(bool allowed, const char *(&sources)[kCommandableCount]);`
- **`CloseSensor`** (class, `src/CloseSensor.h:17`)
  - 19: `CloseSensor(uint8_t pin, SettingsStore &settings) : input_(pin, kDebounceMs), settings_(settings) {…}`
  - 21: `void begin();`
  - 22: `void update(uint32_t nowMs);`
  - 24: `bool active() const {…}`
  - 25: `uint8_t pin() const {…}`
- **`DebouncedInput`** (class, `src/DebouncedInput.h:13`)
  - 17: `DebouncedInput(uint8_t pin, uint32_t debounceMs) : pin_(pin), debounceMs_(debounceMs) {…}`
  - 19: `void begin(uint32_t nowMs);`
  - 20: `Edge update(uint32_t nowMs);`
  - 21: `bool high() const {…}`
  - 22: `uint8_t pin() const {…}`
- **`DebouncedInput::Edge`** (enum, `src/DebouncedInput.h:15`): None, Rose, Fell
- **`DoorController`** (class, `src/DoorController.h:19`)
  - 21: `static constexpr char kNvsNamespace[] = "servo-door";`
  - 29: `DoorController(ServoController &servo, SettingsStore &settings, const TimeKeeper &clock);`
  - 31: `void begin(uint32_t nowMs);`
  - 32: `void open(const char *source) override;`
  - 33: `void close(const char *source) override;`
  - 34: `void manual(uint16_t angle, const char *source);`
  - 37: `void applySettings() override;`
  - 39: `DoorState state() const override;`
  - 40: `bool ready() const override {…}`
  - 41: `Action lastAction() const;`
  - 42: `static const char *stateName(DoorState state);`
- **`DoorController::Action`** (struct, `src/DoorController.h:23`)
  - 24: `DoorState state;`
  - 25: `const char *source;`
  - 26: `time_t when;`
- **`DoorState`** (enum, `src/DoorState.h:6`): Closed = 0, Open = 1, Manual = 2
- **`FactoryReset`** (class, `src/FactoryReset.h:28`)
  - 32: `FactoryReset(uint8_t pin, uint32_t wifiHoldMs, uint32_t allHoldMs) : input_(pin, kDebounceMs), wifiHoldMs_(wifiHoldMs),…`
  - 35: `void begin();`
  - 36: `void request(Scope scope, const char *source);`
  - 37: `void update(uint32_t nowMs);`
  - 39: `uint8_t pin() const {…}`
  - 40: `uint32_t wifiHoldSeconds() const {…}`
  - 41: `uint32_t allHoldSeconds() const {…}`
  - 42: `static const char *scopeName(Scope scope);`
- **`FactoryReset::Scope`** (enum, `src/FactoryReset.h:30`): None = 0, Wifi = 1, All = 2
- **`FirmwareUpdater`** (class, `src/FirmwareUpdater.h:24`)
  - 36: `static const char *resultText(Result result);`
  - 38: `static bool configured();`
  - 40: `void begin();`
  - 41: `void update(uint32_t nowMs, bool healthy);`
  - 43: `Result start(size_t packageSize);`
  - 44: `Result write(const uint8_t *data, size_t len);`
  - 45: `Result finish();`
  - 46: `void abort();`
  - 48: `bool pendingVerify() const {…}`
- **`FirmwareUpdater::Result`** (enum, `src/FirmwareUpdater.h:26`): 
- **`Access`** (enum, `src/HttpRoute.h:13`): 
- **`Activity`** (enum, `src/HttpRoute.h:23`): User, Background
- **`Request`** (struct, `src/HttpRoute.h:26`)
  - 27: `httpd_req_t *raw;`
  - 28: `char *body;`
  - 29: `uint32_t clientIp;`
- **`Route`** (struct, `src/HttpRoute.h:34`)
  - 35: `const char *uri;`
  - 36: `httpd_method_t method;`
  - 37: `Access access;`
  - 38: `Activity activity;`
  - 39: `size_t maxBody;`
  - 40: `void *target;`
  - 41: `Handler handler;`
- **`Cache`** (enum, `src/HttpUtil.h:13`): NoStore, Immutable
- **`BodyResult`** (enum, `src/HttpUtil.h:35`): Ok, TooLarge, Failed
- **`HttpJsonWriter`** (class, `src/HttpUtil.h:45`)
  - 47: `explicit HttpJsonWriter(httpd_req_t *req, const char *status = "200 OK");`
  - 48: `esp_err_t send();`
- **`InputManager`** (class, `src/InputManager.h:19`)
  - 21: `InputManager(const uint8_t (&pins)[kInputCount], SettingsStore &settings, TimeKeeper &clock, ActuatorBank &actuators);`
  - 24: `void begin();`
  - 25: `void update(uint32_t nowMs);`
  - 27: `bool high(size_t index) const {…}`
  - 28: `uint8_t pin(size_t index) const {…}`
- **`IoApi`** (class, `src/IoApi.h:23`)
  - 25: `IoApi(SettingsStore &settings, ActuatorBank &actuators, InputManager &inputs, CloseSensor &sensor, TimeKeeper &clock);`
  - 28: `void registerRoutes(SecureWebServer &server);`
  - 29: `void writeStatus(JsonWriter &json) const;`
- **`JsonWriter`** (class, `src/JsonWriter.h:23`)
  - 25: `virtual ~JsonWriter() = default;`
  - 28: `void beginObject(const char *key = nullptr);`
  - 29: `void beginArray(const char *key = nullptr);`
  - 30: `void end();`
  - 32: `void string(const char *key, const char *value);`
  - 33: `void number(const char *key, int64_t value);`
  - 34: `void boolean(const char *key, bool value);`
  - 35: `void item(const char *value) {…}`
  - 38: `bool finish();`
  - 39: `bool ok() const {…}`
- **`LocalTime`** (struct, `src/LocalTime.h:9`)
  - 10: `bool valid;`
  - 11: `int64_t localEpoch;`
  - 12: `int year, month, day, hour, minute, second;`
  - 13: `int weekday;`
  - 14: `uint32_t ymd;`
  - 15: `uint16_t minuteOfDay;`
  - 17: `static LocalTime fromLocalEpoch(int64_t localEpoch);`
  - 18: `static LocalTime invalid();`
  - 20: `void format(char *out, size_t size) const;`
- **`PanelApi`** (class, `src/PanelApi.h:24`)
  - 39: `explicit PanelApi(const Services &services);`
  - 41: `void registerRoutes(SecureWebServer &server);`
- **`PanelApi::Services`** (struct, `src/PanelApi.h:26`)
  - 27: `ServoController &servo;`
  - 28: `DoorController &door;`
  - 29: `ActuatorBank &actuators;`
  - 30: `SettingsStore &settings;`
  - 31: `Scheduler &scheduler;`
  - 32: `TimeKeeper &clock;`
  - 33: `const WebAuth &auth;`
  - 34: `WifiApi &wifi;`
  - 35: `SystemApi &system;`
  - 36: `IoApi &io;`
- **`RelayPair`** (class, `src/RelayPair.h:22`)
  - 24: `static constexpr char kNvsNamespace[] = "relays";`
  - 26: `RelayPair(uint8_t relay1Pin, uint8_t relay2Pin, SettingsStore &settings);`
  - 30: `void begin();`
  - 31: `void open(const char *source) override;`
  - 32: `void close(const char *source) override;`
  - 33: `DoorState state() const override;`
  - 34: `bool ready() const override {…}`
  - 35: `void applySettings() override;`
  - 37: `bool relay1Energized() const;`
  - 38: `bool relay2Energized() const;`
  - 39: `uint8_t relay1Pin() const {…}`
  - 40: `uint8_t relay2Pin() const {…}`
- **`Scheduler`** (class, `src/Scheduler.h:19`)
  - 21: `using Next = schedule::Next;`
  - 23: `Scheduler(SettingsStore &settings, ActuatorBank &actuators, TimeKeeper &clock);`
  - 25: `void update(uint32_t nowMs);`
  - 26: `Next next() const;`
  - 27: `bool todayIsHoliday() const;`
- **`Action`** (enum, `src/ScheduleRules.h:18`): 
- **`Next`** (struct, `src/ScheduleRules.h:25`)
  - 26: `bool valid;`
  - 27: `DoorState action;`
  - 28: `int64_t localMinute;`
- **`SecureWebServer`** (class, `src/SecureWebServer.h:26`)
  - 33: `static constexpr size_t kMaxRoutes = 24;`
  - 34: `static constexpr size_t kMaxBodyBytes = 1024;`
  - 36: `SecureWebServer(WebAuth &auth, const TlsMaterial &tls);`
  - 39: `bool addRoute(const http::Route &route);`
  - 45: `void update(uint32_t nowMs, bool networkUp);`
  - 46: `bool running() const {…}`
- **`SecureWebServer::TlsMaterial`** (struct, `src/SecureWebServer.h:28`)
  - 29: `const char *certPem;`
  - 30: `const char *keyPem;`
- **`ServoController`** (class, `src/ServoController.h:18`)
  - 31: `explicit ServoController(const Config &config);`
  - 35: `void setCalibration(const Calibration &calibration);`
  - 37: `bool begin(uint32_t nowMs, uint16_t initialAngle);`
  - 40: `void update(uint32_t nowMs);`
  - 42: `void setTarget(uint16_t angle);`
  - 43: `uint16_t targetAngle() const {…}`
  - 44: `uint16_t currentAngle() const {…}`
  - 45: `uint16_t maxAngle() const {…}`
  - 46: `bool moving() const {…}`
  - 47: `bool ready() const {…}`
- **`ServoController::Config`** (struct, `src/ServoController.h:20`)
  - 21: `uint8_t pin;`
  - 22: `float maxSpeedDegPerSec;`
- **`ServoController::Calibration`** (struct, `src/ServoController.h:25`)
  - 26: `uint16_t maxAngle;`
  - 27: `uint16_t minPulseUs;`
  - 28: `uint16_t maxPulseUs;`
- **`ActuatorId`** (enum, `src/Settings.h:28`): Servo = 0, Relay1 = 1, Relay2 = 2
- **`ActuatorCommand`** (enum, `src/Settings.h:32`): None = 0, Open = 1, Close = 2
- **`InputMode`** (enum, `src/Settings.h:35`): 
- **`ActuatorSettings`** (struct, `src/Settings.h:40`)
  - 41: `char name[kIoNameSize];`
  - 42: `bool enabled;`
  - 43: `bool scheduled;`
  - 44: `bool activeLow;`
- **`InputBinding`** (struct, `src/Settings.h:48`)
  - 49: `ActuatorCommand action = ActuatorCommand::None;`
  - 50: `InputMode mode = InputMode::WithReturn;`
- **`InputSettings`** (struct, `src/Settings.h:53`)
  - 54: `char name[kIoNameSize];`
  - 55: `bool holidaysOnly = true;`
  - 56: `InputBinding bindings[kCommandableCount] = {…}`
- **`Settings`** (struct, `src/Settings.h:59`)
  - 60: `static constexpr size_t kMaxHolidays = 40;`
  - 61: `static constexpr uint16_t kMinPulseLimitUs = 500;`
  - 62: `static constexpr uint16_t kMaxPulseLimitUs = 2500;`
  - 65: `uint16_t servoRange = 360;`
  - 66: `uint16_t minPulseUs = 500;`
  - 67: `uint16_t maxPulseUs = 2500;`
  - 69: `uint16_t openAngle = 90;`
  - 70: `uint16_t closedAngle = 0;`
  - 72: `bool scheduleEnabled = false;`
  - 73: `uint16_t openMinute = 8 * 60;`
  - 74: `uint16_t closeMinute = 20 * 60;`
  - 78: `uint8_t openDays = 0b0111110;`
  - 79: `uint8_t closeDays = 0b0111110;`
  - 81: `int16_t tzOffsetMin = -180;`
  - 84: `uint8_t holidayCount = 0;`
  - 85: `uint32_t holidays[kMaxHolidays] = {…}`
  - 88: `ActuatorSettings actuators[kActuatorCount] = {…}`
  - 96: `InputSettings inputs[kInputCount] = {…}`
  - 105: `bool closeSensorEnabled = false;`
  - 107: `bool isHoliday(uint32_t yyyymmdd) const;`
  - 108: `const ActuatorSettings &actuator(ActuatorId id) const {…}`
- **`SettingsApi`** (class, `src/SettingsApi.h:13`)
  - 15: `SettingsApi(SettingsStore &settings, ActuatorBank &actuators, TimeKeeper &clock);`
  - 17: `void registerRoutes(SecureWebServer &server);`
- **`SettingsV2`** (struct, `src/SettingsMigration.h:26`)
  - 27: `uint16_t servoRange;`
  - 28: `uint16_t minPulseUs;`
  - 29: `uint16_t maxPulseUs;`
  - 30: `uint16_t openAngle;`
  - 31: `uint16_t closedAngle;`
  - 32: `bool scheduleEnabled;`
  - 33: `uint16_t openMinute;`
  - 34: `uint16_t closeMinute;`
  - 35: `uint8_t days;`
  - 36: `bool alarmOnNormalDays;`
  - 37: `int16_t tzOffsetMin;`
  - 38: `uint8_t holidayCount;`
  - 39: `uint32_t holidays[40];`
- **`ActuatorV3`** (struct, `src/SettingsMigration.h:43`)
  - 44: `char name[25];`
  - 45: `bool enabled;`
  - 46: `bool scheduled;`
  - 47: `bool activeLow;`
- **`BindingV3`** (struct, `src/SettingsMigration.h:49`)
  - 50: `uint8_t action;`
  - 51: `uint8_t mode;`
- **`InputV3`** (struct, `src/SettingsMigration.h:55`)
  - 56: `char name[25];`
  - 57: `bool holidaysOnly;`
  - 58: `BindingV3 bindings[3];`
- **`SettingsV3`** (struct, `src/SettingsMigration.h:60`)
  - 61: `uint16_t servoRange;`
  - 62: `uint16_t minPulseUs;`
  - 63: `uint16_t maxPulseUs;`
  - 64: `uint16_t openAngle;`
  - 65: `uint16_t closedAngle;`
  - 66: `bool scheduleEnabled;`
  - 67: `uint16_t openMinute;`
  - 68: `uint16_t closeMinute;`
  - 69: `uint8_t days;`
  - 70: `int16_t tzOffsetMin;`
  - 71: `uint8_t holidayCount;`
  - 72: `uint32_t holidays[40];`
  - 73: `ActuatorV3 actuators[3];`
  - 74: `InputV3 inputs[4];`
- **`InputV4`** (struct, `src/SettingsMigration.h:79`)
  - 80: `char name[25];`
  - 81: `bool holidaysOnly;`
  - 82: `BindingV3 bindings[2];`
- **`SettingsV4`** (struct, `src/SettingsMigration.h:84`)
  - 85: `uint16_t servoRange;`
  - 86: `uint16_t minPulseUs;`
  - 87: `uint16_t maxPulseUs;`
  - 88: `uint16_t openAngle;`
  - 89: `uint16_t closedAngle;`
  - 90: `bool scheduleEnabled;`
  - 91: `uint16_t openMinute;`
  - 92: `uint16_t closeMinute;`
  - 93: `uint8_t days;`
  - 94: `int16_t tzOffsetMin;`
  - 95: `uint8_t holidayCount;`
  - 96: `uint32_t holidays[40];`
  - 97: `ActuatorV3 actuators[3];`
  - 98: `InputV4 inputs[3];`
  - 99: `bool closeSensorEnabled;`
- **`SettingsV5`** (struct, `src/SettingsMigration.h:104`)
  - 105: `uint16_t servoRange;`
  - 106: `uint16_t minPulseUs;`
  - 107: `uint16_t maxPulseUs;`
  - 108: `uint16_t openAngle;`
  - 109: `uint16_t closedAngle;`
  - 110: `bool scheduleEnabled;`
  - 111: `uint16_t openMinute;`
  - 112: `uint16_t closeMinute;`
  - 113: `uint8_t openDays;`
  - 114: `uint8_t closeDays;`
  - 115: `int16_t tzOffsetMin;`
  - 116: `uint8_t holidayCount;`
  - 117: `uint32_t holidays[40];`
  - 118: `ActuatorV3 actuators[3];`
  - 119: `InputV4 inputs[3];`
  - 120: `bool closeSensorEnabled;`
- **`SettingsStore`** (class, `src/SettingsStore.h:12`)
  - 14: `static constexpr char kNvsNamespace[] = "servo-cfg";`
  - 16: `void begin();`
  - 17: `Settings get() const;`
  - 18: `bool save(const Settings &settings);`
- **`StationManager`** (class, `src/StationManager.h:18`)
  - 20: `static constexpr char kNvsNamespace[] = "wifi-sta";`
  - 21: `static constexpr size_t kMaxSsidLen = 32;`
  - 22: `static constexpr size_t kMinPasswordLen = 8;`
  - 23: `static constexpr size_t kMaxPasswordLen = 63;`
  - 24: `static constexpr size_t kMaxNetworks = 20;`
  - 45: `void begin(uint32_t nowMs);`
  - 46: `void update(uint32_t nowMs);`
  - 49: `bool requestScan(uint32_t nowMs);`
  - 50: `bool requestConnect(const char *ssid, const char *password);`
  - 51: `void requestForget();`
  - 52: `Status status() const;`
  - 53: `size_t copyNetworks(Network *out, size_t maxCount) const;`
  - 55: `static bool isSupportedAuth(wifi_auth_mode_t auth);`
  - 56: `static const char *authName(wifi_auth_mode_t auth);`
  - 57: `static const char *linkStateName(LinkState state);`
  - 58: `static const char *scanStateName(ScanState state);`
- **`StationManager::LinkState`** (enum, `src/StationManager.h:26`): Idle, Connecting, Connected, WaitingRetry
- **`StationManager::ScanState`** (enum, `src/StationManager.h:27`): Idle, Scanning, Done, Failed
- **`StationManager::Network`** (struct, `src/StationManager.h:29`)
  - 30: `char ssid[kMaxSsidLen + 1];`
  - 31: `int8_t rssi;`
  - 32: `uint8_t channel;`
  - 33: `wifi_auth_mode_t auth;`
- **`StationManager::Status`** (struct, `src/StationManager.h:36`)
  - 37: `LinkState link;`
  - 38: `ScanState scan;`
  - 39: `char ssid[kMaxSsidLen + 1];`
  - 40: `const char *error;`
  - 41: `uint32_t ip;`
  - 42: `int8_t rssi;`
- **`StatusLed`** (class, `src/StatusLed.h:10`)
  - 20: `StatusLed(uint8_t pin, uint8_t brightnessPercent) : pin_(pin), brightness_(brightnessPercent) {…}`
  - 22: `void begin();`
  - 23: `void show(const Color &color, Pattern pattern, uint32_t nowMs);`
- **`StatusLed::Color`** (struct, `src/StatusLed.h:12`)
  - 13: `uint8_t r, g, b;`
  - 14: `bool operator==(const Color &o) const {…}`
- **`StatusLed::Pattern`** (enum, `src/StatusLed.h:17`): Solid, SlowBlink
- **`SystemApi`** (class, `src/SystemApi.h:17`)
  - 19: `SystemApi(FactoryReset &factoryReset, FirmwareUpdater &firmware, WebAuth &auth);`
  - 21: `void registerRoutes(SecureWebServer &server);`
  - 22: `void writeStatus(JsonWriter &json) const;`
- **`TimeKeeper`** (class, `src/TimeKeeper.h:18`)
  - 22: `using LocalTime = ::LocalTime;`
  - 24: `void begin();`
  - 25: `void setOffsetMinutes(int16_t offset) {…}`
  - 26: `int16_t offsetMinutes() const {…}`
  - 29: `bool submitBrowserTime(int64_t epochMs);`
  - 32: `time_t utcNow() const;`
  - 33: `Source source() const {…}`
  - 34: `LocalTime now() const;`
  - 36: `static LocalTime fromLocalEpoch(int64_t localEpoch) {…}`
  - 38: `static void format(const LocalTime &time, char *out, size_t size) {…}`
  - 39: `static const char *sourceName(Source source);`
- **`TimeKeeper::Source`** (enum, `src/TimeKeeper.h:20`): None, Retained, Browser, Ntp
- **`WebAuth`** (class, `src/WebAuth.h:19`)
  - 21: `static constexpr size_t kTokenHexLen = 64;`
  - 22: `static constexpr uint32_t kSessionIdleTimeoutMs = 15UL * 60UL * 1000UL;`
  - 23: `static constexpr uint32_t kSessionMaxLifetimeMs = 12UL * 60UL * 60UL * 1000UL;`
  - 34: `explicit WebAuth(const Credentials &credentials);`
  - 38: `LoginResult login(const char *password, uint32_t clientIp, uint32_t nowMs, char *sessionIdOut, uint32_t &retryAfterSecO…`
  - 43: `LoginResult reauthenticate(const char *password, uint32_t clientIp, uint32_t nowMs, uint32_t &retryAfterSecOut);`
  - 49: `bool validateSession(const char *sessionId, uint32_t clientIp, uint32_t nowMs, bool touch);`
  - 50: `bool validateCsrf(const char *token) const;`
  - 51: `const char *csrfToken() const {…}`
  - 52: `void logout();`
- **`WebAuth::LoginResult`** (enum, `src/WebAuth.h:25`): Ok, WrongPassword, LockedOut
- **`WebAuth::Credentials`** (struct, `src/WebAuth.h:27`)
  - 28: `const uint8_t *salt;`
  - 29: `size_t saltLen;`
  - 30: `const uint8_t *hash;`
  - 31: `uint32_t iterations;`
- **`WifiApi`** (class, `src/WifiApi.h:17`)
  - 19: `WifiApi(WifiSupervisor &ap, StationManager &station);`
  - 21: `void registerRoutes(SecureWebServer &server);`
  - 22: `void writeStatus(JsonWriter &json) const;`
- **`WifiReport`** (class, `src/WifiReport.h:17`)
  - 19: `WifiReport(WifiSupervisor &ap, StationManager &station) : ap_(ap), station_(station) {…}`
  - 21: `void update(uint32_t nowMs, bool webRunning);`
  - 22: `void print(const char *reason, bool webRunning);`
- **`WifiSupervisor`** (class, `src/WifiSupervisor.h:16`)
  - 32: `static const IPAddress kApIp;`
  - 34: `explicit WifiSupervisor(const Config &config);`
  - 36: `void begin(uint32_t nowMs);`
  - 39: `void update(uint32_t nowMs, bool stationConnected, bool stationConfigured);`
  - 41: `bool ready() const {…}`
  - 42: `State state() const {…}`
  - 43: `const char *hostname() const {…}`
  - 44: `const Config &config() const {…}`
  - 45: `uint8_t clientCount() const {…}`
  - 47: `int32_t secondsUntilOff() const {…}`
- **`WifiSupervisor::Config`** (struct, `src/WifiSupervisor.h:18`)
  - 19: `const char *ssid;`
  - 20: `const char *password;`
  - 21: `const char *hostname;`
  - 22: `uint8_t channel;`
  - 23: `uint8_t maxClients;`
  - 24: `bool wpa3Only;`
  - 25: `bool offWhenStationConnected;`
  - 26: `uint32_t offDelayMs;`
  - 27: `uint32_t restoreDelayMs;`
- **`WifiSupervisor::State`** (enum, `src/WifiSupervisor.h:30`): Running, WaitingRetry, Off

## Definiciones (`.cpp`)

- `src/ActuatorBank.cpp`: idName:20, at:29, isEnabled:33, stateOf:39, closePending:47, command:52, commandScheduled:96, commandAll:105, applySettings:114, update:124
  - auxiliares: commandResultName:5
- `src/App.cpp`: begin:37, update:62, stationConnected:81, updateStatusLed:91, printHeartbeat:103, printSummary:119, serviceConsole:169
- `src/CloseInterlock.cpp`: defer:3, cancel:7, isPending:11, anyPending:15, release:22
- `src/CloseSensor.cpp`: begin:5, update:11
- `src/DebouncedInput.cpp`: begin:3, update:10
- `src/DoorController.cpp`: stateName:12, begin:21, set:40, open:56, close:58, manual:62, applySettings:66, state:74, lastAction:79
- `src/FactoryReset.cpp`: scopeName:34, begin:43, request:52, readPin:61, update:113, perform:128
  - auxiliares: clearNamespace:25
- `src/FirmwareUpdater.cpp`: resultText:52, configured:66, begin:68, update:81, reset:106, start:119, parseHeader:149, write:169, finish:195, abort:228
  - auxiliares: readLe32:24, readLe16:29, verifySignature:31
- `src/FormParser.cpp`: —
  - auxiliares: hexValue:8, urlDecodeInPlace:16, parseUnsigned:37, parseSigned:51, parseClock:61, parseDate:71, parseDateList:84, parseFlag:99
- `src/HttpUtil.cpp`: write:138, send:142
  - auxiliares: setSecurityHeaders:11, sendText:34, sendGzip:41, sendJsonError:49, redirect:55, readHeader:62, headerPresent:69, isSameOriginRequest:74, hasFormContentType:89, clientIp:96, readBody:114, formField:128
- `src/InputManager.cpp`: begin:21, update:31, handleEdge:38
  - auxiliares: levelText:11
- `src/InputRules.cpp`: —
  - auxiliares: commandOnEdge:5, isActive:12
- `src/IoApi.cpp`: registerRoutes:77, writeStatus:84, sendIo:123, getIo:165, postIo:167
  - auxiliares: commandName:17, modeName:26, parseBinding:29, readName:59, readFlag:67
- `src/JsonWriter.cpp`: beginObject:7, beginArray:9, open:11, end:23, prefix:32, string:43, number:48, boolean:55, quoted:60, append:76, append:78, flush:89, finish:95
- `src/LocalTime.cpp`: invalid:14, fromLocalEpoch:20, format:52
  - auxiliares: floorDiv:9, floorMod:11
- `src/main.cpp`: —
  - auxiliares: setup:130, loop:136
- `src/PanelApi.cpp`: registerRoutes:28, getState:36, postDoor:38, sendState:109
  - auxiliares: formatUtc:16
- `src/RelayPair.cpp`: begin:20, open:44, close:49, state:54, relay1Energized:59, relay2Energized:64, applySettings:69, set:82, writeOutputs:94
  - auxiliares: writeLevel:10
- `src/Scheduler.cpp`: update:8, runMinute:36, next:52, todayIsHoliday:57
- `src/ScheduleRules.cpp`: —
  - auxiliares: atMinute:10, isMarkedDay:13, actionAt:15, nextAction:26
- `src/SecureWebServer.cpp`: addRoute:57, update:69, start:81, dispatch:122, handle:127, authenticated:176, getRoot:183, getLogin:188, postLogin:193, postLogout:254, getStyle:273, getScript:278, handleNotFound:283
  - auxiliares: sendLoginPage:25
- `src/ServoController.cpp`: calibration:9, setCalibration:14, begin:22, attachPwm:31, setTarget:46, update:53, writeAngle:101
- `src/Settings.cpp`: isHoliday:5
  - auxiliares: isValidDate:9, isSupportedServoRange:20, isValidIoName:24, validateIo:35, normalizeSettings:53
- `src/SettingsApi.cpp`: registerRoutes:56, sendSettings:66, getSettings:99, postSettings:103, postTime:164
  - auxiliares: readUnsigned:21, readFlag:28, readClock:33, readHolidays:38
- `src/SettingsMigration.cpp`: —
  - auxiliares: nextDays:42, copyCommon:46, toBinding:66, fromV2:73, fromV3:85, fromV4:111, migrate:134
- `src/SettingsStore.cpp`: begin:13, get:50, save:55, writeLocked:60
- `src/StationManager.cpp`: isSupportedAuth:34, authName:48, linkStateName:62, scanStateName:72, wipe:82, requestScan:86, requestConnect:98, requestForget:114, status:122, copyNetworks:127, begin:136, update:160, publishStatus:167, handleRequests:192, startScan:243, serviceScan:266, startAttempt:314, scheduleRetry:321, attemptFailed:327, saveCredentials:352, serviceLink:358
  - auxiliares: reasonText:13
- `src/StatusLed.cpp`: begin:3, show:7, write:21
- `src/SystemApi.cpp`: registerRoutes:35, writeStatus:43, confirmPassword:62, postFactoryReset:84, postFirmware:110, receiveFirmware:135
  - auxiliares: statusFor:17
- `src/TimeKeeper.cpp`: begin:10, onNtpSync:22, submitBrowserTime:31, utcNow:44, now:49, sourceName:56
- `src/WebAuth.cpp`: randomToken:23, verifyPassword:37, recordFor:53, shortestLockMs:77, remainingLockMs:86, login:92, reauthenticate:110, checkPassword:115, validateSession:159, validateCsrf:173, logout:178
  - auxiliares: constantTimeEquals:14
- `src/WifiApi.cpp`: registerRoutes:23, writeStatus:35, getNetworks:60, postScan:83, postConnect:91, postForget:104
  - auxiliares: apStateName:15
- `src/WifiReport.cpp`: take:51, update:65, describeChanges:95, print:127, printAccessPoint:155, printStation:192
  - auxiliares: apStateText:10, staStateText:19, currentChannel:29, ipText:35, append:38
- `src/WifiSupervisor.cpp`: begin:12, registerEvents:28, apRadioOn:49, startAccessPoint:53, stopAccessPoint:95, scheduleRetry:106, update:114

## Etiquetas de log del monitor serie

Niveles (`SERVO_LOG_LEVEL` en platformio.ini): E=error, W=aviso, I=información, D=depuración.

- `[actuador]`: ActuatorBank.cpp (I)
- `[auth]`: SecureWebServer.cpp (I), WebAuth.cpp (WID)
- `[cfg]`: IoApi.cpp (I), SettingsApi.cpp (I), SettingsStore.cpp (WI)
- `[cierre]`: ActuatorBank.cpp (WI)
- `[entrada]`: InputManager.cpp (I)
- `[estado]`: App.cpp
- `[hora]`: SettingsApi.cpp (I), TimeKeeper.cpp (I)
- `[horario]`: Scheduler.cpp (I)
- `[mdns]`: App.cpp (W)
- `[ota]`: FirmwareUpdater.cpp (EWI)
- `[puerta]`: DoorController.cpp (I)
- `[rele]`: RelayPair.cpp (I)
- `[reset]`: FactoryReset.cpp (WID)
- `[sensor]`: CloseSensor.cpp (I)
- `[servo]`: DoorController.cpp (I), ServoController.cpp (EI)
- `[sta]`: StationManager.cpp (WI)
- `[web]`: SecureWebServer.cpp (EWI)
- `[wifi]`: WifiSupervisor.cpp (EWI)

## Web (`web/` → `src/WebAssets.h` generado por `tools/build_web.py`)

- IDs de `web/index.html`: `dot`:8, `link`:8, `tabControl`:11, `tabSchedule`:12, `tabIo`:13, `tabSettings`:14, `apBanner`:16, `paneControl`:18, `pendingBanner`:19, `btnOpenAll`:23, `btnCloseAll`:24, `servoName`:29, `servoOff`:29, `servoPending`:29, `gTrack`:31, `gArc`:32, `gTicks`:33, `gClosed`:34, `gOpen`:35, `gNeedle`:36, `stateLabel`:39, `angleNow`:40, `angleTarget`:40, `legOpen`:41, `legClosed`:42, `btnOpen`:46, `btnClose`:47, `relays`:50, `sensorText`:54, `sensorTag`:54, `inputsList`:55, `iClock`:60, `iNext`:61, `iToday`:62, `iLast`:63, `angleValue`:69, `angle`:70, `scale`:71, `paneSchedule`:75, `sEnabled`:78, `sOpen`:80, `sClose`:81, `sOpenDays`:85, `sCloseDays`:88, `schedTargets`:90, `hDate`:96, `hAdd`:97, `hList`:98, `saveSchedule`:101, `scheduleMsg`:102, `paneIo`:105, `ioSensor`:109, `ioActuators`:115, `ioInputs`:121, `saveIo`:124, `ioMsg`:125, `paneSettings`:128, `sTypeLabel`:131, `sType`:132, `sTypeHint`:133, `aOpen`:135, `aOpenUse`:136, `aClosed`:137, `aClosedUse`:138, `pMin`:141, `pMax`:142, `pReset`:143, `saveServo`:145, `servoMsg`:146, `clockInfo`:151, `syncTime`:152, `staStatus`:157, `apStatus`:158, `scan`:159, `nets`:160, `joinForm`:161, `joinSsid`:162, `joinPass`:164, `forget`:167, `fwInfo`:172, `fwFile`:174, `fwPass`:176, `fwBtn`:177, `fwMsg`:178, `rPin`:185, `rWifiHold`:185, `rAllHold`:185, `rPass`:187, `rWifiBtn`:189, `rAllBtn`:190, `rMsg`:192, `logout`:195, `error`:198
- IDs de `web/login.html`: `password`:10
- Funciones de `web/app.js`: `request`:48, `post`:66, `showToast`:76, `setMsg`:88, `selectTab`:97, `polar`:107, `buildGaugeScale`:116, `placeMark`:143, `renderGauge`:149, `friendlyAt`:161, `friendlyDate`:175, `tzLabel`:180, `renderSta`:188, `renderAp`:201, `render`:218, `sourceLabel`:298, `relayTag`:307, `renderRelays`:314, `renderInputs`:365, `renderPending`:391, `checkbox`:403, `nameField`:415, `select`:431, `hint`:444, `renderIo`:451, `saveIo`:521, `sendDoor`:553, `reportCommand`:566, `queueAngle`:582, `buildDays`:597, `readDays`:613, `writeDays`:619, `renderHolidays`:623, `buildTypes`:652, `setPulseInputs`:665, `selectType`:673, `renderSettings`:688, `settingsParams`:705, `saveSettings`:715, `saveSchedule`:725, `saveServo`:737, `addHoliday`:756, `syncTime`:769, `factoryReset`:782, `renderFirmware`:805, `updateFirmware`:816, `signalLabel`:843, `selectNetwork`:848, `renderNetworks`:856, `scanNetworks`:882, `joinNetwork`:917, `forgetNetwork`:931, `poll`:941
- Endpoints usados por el JS: `/api/door`, `/api/factory-reset`, `/api/firmware`, `/api/io`, `/api/settings`, `/api/state`, `/api/time`, `/api/wifi/connect`, `/api/wifi/forget`, `/api/wifi/networks`, `/api/wifi/scan`, `/logout`

## `include/secrets.h` (generado, no versionar)

Existe. Exporta (solo nombres): `secrets::kWifiSsid`, `secrets::kWifiPassword`, `secrets::kAdminPbkdf2Iterations`, `secrets::kAdminSalt`, `secrets::kAdminHash`, `secrets::kServerCertPem`, `secrets::kServerKeyPem`, y la marca `SERVO_SECRETS_FORMAT`.

