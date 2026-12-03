# CODEMAP — índice generado del proyecto

> **Generado por `tools/gen_codemap.py` en cada compilación. No editar a mano.**
> Contexto curado (arquitectura, reglas, recetas): `CLAUDE.md`.
> Huella de las fuentes: `4ab7e575a536`

## Módulos y archivos

| Módulo / archivo | Líneas (.h / .cpp) | Propósito |
|---|---|---|
| `src/AccessRules` | 30 / 56 | Usuarios de la web y sus permisos (código puro, sin Arduino: se prueba en el PC). |
| `src/Actuator` | 33 / — | Última orden que ejecutó un actuador (la web la muestra: "Cerrado por el horario · hoy 19:30"). |
| `src/ActuatorBank` | 66 / 138 | Resultado de una orden. |
| `src/App` | 126 / 239 | La aplicación completa: es dueña de todos los módulos, los crea en orden de |
| `src/BoardPins` | 39 / — | Reglas de pines de la placa HW-678 (clon ESP32-S3-DevKitC-1, módulo N16R8). |
| `src/CloseInterlock` | 33 / 30 | Enclavamiento de cierre: el servo y el par de relés solo cierran con el |
| `src/CloseSensor` | 44 / 25 | Sensor de cierre (GPIO5): con él habilitado, el servo y el par de relés solo |
| `src/DebouncedInput` | 30 / 21 | Entrada digital con la resistencia pull-up interna y antirrebote por software, |
| `src/DoorController` | 50 / 82 | Actuador "servo": traduce "abrir" / "cerrar" a ángulos del servo según la |
| `src/DoorState` | 6 / — | Estado de la puerta. Se guarda en NVS como número: no cambiar los valores. |
| `src/Ds3231` | 42 / 78 | Reloj DS3231 por I2C (dirección 0x68). Guarda la hora en UTC con su pila |
| `src/FactoryReset` | 73 / 149 | Restablecer valores de fábrica, en dos niveles: |
| `src/FirmwareUpdater` | 80 / 231 | Actualización del firmware desde la web (OTA) con firma digital. |
| `src/FormParser` | 35 / 111 | Validación estricta de campos de formularios web: solo se acepta el formato |
| `src/HttpRoute` | 63 / — | Tipos del router de SecureWebServer: cada ruta DECLARA qué protección |
| `src/HttpUtil` | 57 / 147 | Utilidades HTTP comunes al servidor y a los controladores de la API. |
| `src/InputManager` | 42 / 63 | Las 3 entradas digitales configurables: las lee con antirrebote y, cuando una cambia de |
| `src/InputRules` | 26 / 18 | Reglas de las entradas digitales. Código puro: se prueba en el PC. |
| `src/IoApi` | 51 / 341 | API de entradas y salidas (E/S): |
| `src/JsonWriter` | 63 / 99 | Escribe JSON de forma incremental: pone las comas, las comillas y los cierres, |
| `src/LedRules` | 69 / 100 | Qué muestra el LED RGB de la placa (código puro, sin Arduino: se prueba en el PC). |
| `src/LocalTime` | 21 / 59 | Fecha y hora "locales" desglosadas a partir de segundos locales desde 1970 |
| `src/Log` | 48 / — | Mensajes del firmware por el monitor serie, con etiqueta y nivel: |
| `src/PanelApi` | 61 / 182 | API del panel de control: |
| `src/PulseSequencer` | 108 / 181 | Secuenciador de pulsos del par de salidas (código puro, probado en el PC). |
| `src/RelayPair` | 93 / 243 | Actuador "par de salidas" por PULSOS (salida 1 = relé 1, salida 2 = relé 2): |
| `src/RtcCodec` | 27 / 79 | Conversión entre un instante UTC (segundos desde 1970) y los 7 registros de |
| `src/Scheduler` | 45 / 60 | Aplica el horario automático minuto a minuto. Se ejecuta en loop() sin bloquear. |
| `src/ScheduleRules` | 39 / 51 | Reglas del horario automático. Código puro (sin Arduino ni reloj): recibe la |
| `src/SecureWebServer` | 84 / 302 | Servidor web HTTPS (TLS) basado en el componente esp_https_server de ESP-IDF, |
| `src/ServoController` | 73 / 113 | Mueve un servo POSICIONAL (0..maxAngle grados) con el periférico LEDC del |
| `src/Settings` | 188 / 117 | Configuración editable desde la web. Código puro (sin Arduino): la struct y |
| `src/SettingsApi` | 31 / 225 | API de configuración: |
| `src/SettingsMigration` | 288 / 313 | Migración de la configuración guardada entre versiones de formato. |
| `src/SettingsStore` | 31 / 67 | Acceso thread-safe a la configuración (la lee loop() y la escribe la web) y |
| `src/StationManager` | 122 / 406 | Conexión del ESP32 como CLIENTE a otra red Wi-Fi (modo estación, STA), en |
| `src/StatusLed` | 41 / 32 | LED RGB direccionable de la placa (WS2812). Qué color y ritmo mostrar lo |
| `src/SystemApi` | 44 / 229 | API de sistema: acciones sobre el equipo entero (solo Admin). Todas exigen |
| `src/TimeKeeper` | 84 / 167 | Reloj del sistema. El ESP32 no tiene pila de reloj: al quitarle la |
| `src/UserAccount` | 35 / 97 | Contraseña del usuario "Usuario" (solo pantalla Control). La pone Admin desde |
| `src/WebAssets` | 1580 / — | GENERADO por tools/build_web.py a partir de web/. NO EDITAR: edita web/ y compila. |
| `src/WebAuth` | 114 / 198 |  |
| `src/WifiApi` | 32 / 107 | API de la red Wi-Fi cliente (el ESP32 conectado a otra red): |
| `src/WifiReport` | 55 / 211 | Informe del Wi-Fi por el monitor serie: un bloque con toda la información |
| `src/WifiSupervisor` | 76 / 184 | Crea y vigila el punto de acceso (AP) Wi-Fi propio del ESP32, sin bloquear el loop. |
| `src/main` | — / 143 | Control de apertura con servo y relés — ESP32-S3 (placa HW-678, clon DevKitC-1, N16R8) |
| `web/brand.html` | 2 | Marca: un dial con su aguja. Se inserta en {{BRAND}}. |
| `web/footer.html` | 5 | Pie de página común con la autoría. Se inserta en {{FOOTER}} (index.html y login.html). |
| `web/index.html` | 243 | Panel de control (requiere sesión). {{CSS}}, {{JS}}, {{BRAND}} y {{FOOTER}} los sustituye |
| `web/login.html` | 15 | Página de acceso. El servidor inserta el mensaje de error (texto fijo) en el |
| `web/style.css` | 168 | Estilos de ServoGate (negro/naranja). Sin estilos inline: la CSP solo permite este archivo. |
| `web/app.js` | 1202 | Lógica del panel: sondeo del estado, mandos, horario, ajustes y Wi-Fi. |
| `tools/build_web.py` | 171 | Genera src/WebAssets.h a partir de los archivos reales de la web (web/). |
| `tools/codemap_hook.py` | 15 |  |
| `tools/gen_codemap.py` | 495 | Genera docs/CODEMAP.md: índice del código para encontrar cosas rápido. |
| `tools/generate_secrets.py` | 224 | Genera include/secrets.h para el firmware del servo. |
| `tools/native_gcc_hook.py` | 17 |  |
| `tools/ota_sign_hook.py` | 29 |  |
| `tools/sign_firmware.py` | 160 | Firma el firmware para la actualización desde la web (OTA). |
| `tools/web_assets_hook.py` | 16 |  |
| `platformio.ini` | 53 |  |

## Constantes de hardware y ajustes (`src/main.cpp`)

| Constante | Valor | Línea | Nota |
|---|---|---:|---|
| `kServoPin` | `14` | 33 | Señal del servo: J1 pin 20, junto a 5V (pin 21) y GND (pin 22). |
| `kServoSpeedDegPerSec` | `120.0f` | 37 | El tipo de servo (45/90/180/360°) y sus pulsos se eligen en la web |
| `kInput1Pin` | `4` | 42 | Entradas digitales configurables (pull-up interno; señal de 3,3 V como máximo). |
| `kInput2Pin` | `6` | 43 |  |
| `kInput3Pin` | `7` | 44 |  |
| `kCloseSensorPin` | `5` | 48 | Sensor de cierre (J1 pin 05): activado = BAJO (contacto a GND). Con él |
| `kRelay1Pin` | `17` | 52 | Par de salidas por pulsos (IN de un módulo de relé o gate de un MOSFET, según |
| `kRelay2Pin` | `18` | 53 |  |
| `kRtcSdaPin` | `8` | 57 | Reloj DS3231 (I2C, dirección 0x68): J1 pines 12 (GPIO8, SDA) y 15 (GPIO9, SCL). |
| `kRtcSclPin` | `9` | 58 |  |
| `kFactoryResetPin` | `13` | 62 | Valores de fábrica con este pin a GND (J1 pin 19): soltar entre 5 y 10 s = |
| `kFactoryResetWifiHoldMs` | `5000` | 63 |  |
| `kFactoryResetAllHoldMs` | `10000` | 64 |  |
| `kStatusLedPin` | `48` | 68 | LED RGB integrado (WS2812) que indica el estado del Wi-Fi: GPIO48 en la |
| `kApChannel` | `6` | 84 | Punto de acceso. El nombre y la clave están en secrets.h. |
| `kApMaxClients` | `2` | 85 | cuantos menos, menos superficie de ataque |
| `kApWpa3Only` | `false` | 86 | true = solo WPA3 (equipos antiguos no conectan) |
| `kApOffWhenStationConnected` | `true` | 90 | Con el ESP32 conectado a otra red, el AP se apaga (una red menos que atacar). |
| `kApOffDelayMs` | `60000` | 91 | margen para ver la nueva dirección en la web |
| `kApRestoreDelayMs` | `30000` | 92 | red caída este tiempo -> AP de nuevo |
| `kHostname` | `"servo-esp32"` | 96 | Nombre en la red: https://servo-esp32.local/ (mDNS). Debe coincidir con el |

## Cableado (`src/main.cpp`)

- Instancias globales: `app` (App):128
- `setup()` (línea 132), en orden: `Serial.begin()` → `Serial.println()` → `app.begin()`
- `loop()` (línea 138), en orden: `app.update()` → `delay()`

## Cableado de módulos (`src/App.*`)

- Módulos, en orden de construcción: `servo_` (ServoController):94, `settings_` (SettingsStore):95, `rtc_` (Ds3231):96, `clock_` (TimeKeeper):97, `factoryReset_` (FactoryReset):98, `statusLed_` (StatusLed):99, `door_` (DoorController):100, `relays_` (RelayPair):101, `closeSensor_` (CloseSensor):102, `actuators_` (ActuatorBank):103, `inputs_` (InputManager):104, `scheduler_` (Scheduler):105, `wifi_` (WifiSupervisor):106, `station_` (StationManager):107, `wifiReport_` (WifiReport):108, `users_` (UserAccount):109, `auth_` (WebAuth):110, `web_` (SecureWebServer):111, `firmware_` (FirmwareUpdater):112, `systemApi_` (SystemApi):113, `wifiApi_` (WifiApi):114, `settingsApi_` (SettingsApi):115, `ioApi_` (IoApi):116, `panelApi_` (PanelApi):117
- `App::begin()` (`App.cpp:40`), en orden: `statusLed_.begin()` → `settings_.begin()` → `statusLed_.setBrightness()` → `relays_.begin()` → `clock_.setOffsetMinutes()` → `door_.begin()` → `closeSensor_.begin()` → `inputs_.begin()` → `factoryReset_.begin()` → `users_.begin()` → `wifi_.begin()` → `station_.begin()` → `clock_.begin()` → `firmware_.begin()` → `MDNS.addService()` → `LOGW()`
- `App::update()` (`App.cpp:68`), en orden: `servo_.update()` → `closeSensor_.update()` → `inputs_.update()` → `clock_.update()` → `scheduler_.update()` → `actuators_.update()` → `relays_.update()` → `station_.update()` → `wifi_.update()` → `web_.update()` → `updateStatusLed()` → `wifiReport_.update()` → `printHeartbeat()` → `serviceConsole()` → `factoryReset_.update()` → `firmware_.update()`

## Rutas HTTP (router de `SecureWebServer`)

21 rutas de 24 (`kMaxRoutes`). Acceso: Public = nada; Page = sesión o redirige a /login; Session = sesión o 401; Mutation = sesión + origen + CSRF + cuerpo (borrado al terminar). Rol = rol mínimo (`Route::minRole`, por defecto Admin; User = también «Usuario»). Background = no renueva la inactividad de la sesión.

| Método | Ruta | Acceso | Rol | Actividad | Cuerpo máx. | Handler | Definido en |
|---|---|---|---|---|---:|---|---|
| GET | `/` | Page | User | User | 0 | `SecureWebServer::getRoot` | `src/SecureWebServer.cpp:193` |
| POST | `/api/door` | Mutation | User | User | 64 | `PanelApi::postDoor` | `src/PanelApi.cpp:29` |
| POST | `/api/factory-reset` | Mutation | Admin | User | 512 | `SystemApi::postFactoryReset` | `src/SystemApi.cpp:96` |
| POST | `/api/firmware` | Mutation | Admin | User | 0 | `SystemApi::postFirmware` | `src/SystemApi.cpp:166` |
| GET | `/api/io` | Session | Admin | Background | 0 | `IoApi::getIo` | `src/IoApi.cpp:251` |
| POST | `/api/io` | Mutation | Admin | User | 1024 | `IoApi::postIo` | `src/IoApi.cpp:253` |
| POST | `/api/led` | Mutation | Admin | User | 128 | `SettingsApi::postLed` | `src/SettingsApi.cpp:176` |
| GET | `/api/settings` | Session | Admin | Background | 0 | `SettingsApi::getSettings` | `src/SettingsApi.cpp:111` |
| POST | `/api/settings` | Mutation | Admin | User | 1024 | `SettingsApi::postSettings` | `src/SettingsApi.cpp:115` |
| GET | `/api/state` | Session | User | Background | 0 | `PanelApi::getState` | `src/PanelApi.cpp:27` |
| POST | `/api/time` | Mutation | User | Background | 64 | `SettingsApi::postTime` | `src/SettingsApi.cpp:202` |
| POST | `/api/user` | Mutation | Admin | User | 1024 | `SystemApi::postUser` | `src/SystemApi.cpp:122` |
| POST | `/api/wifi/connect` | Mutation | Admin | User | 384 | `WifiApi::postConnect` | `src/WifiApi.cpp:91` |
| POST | `/api/wifi/forget` | Mutation | Admin | User | 0 | `WifiApi::postForget` | `src/WifiApi.cpp:104` |
| GET | `/api/wifi/networks` | Session | Admin | Background | 0 | `WifiApi::getNetworks` | `src/WifiApi.cpp:60` |
| POST | `/api/wifi/scan` | Mutation | Admin | User | 0 | `WifiApi::postScan` | `src/WifiApi.cpp:83` |
| GET | `/app.js` | Public | — | Background | 0 | `SecureWebServer::getScript` | `src/SecureWebServer.cpp:295` |
| GET | `/login` | Public | — | Background | 0 | `SecureWebServer::getLogin` | `src/SecureWebServer.cpp:198` |
| POST | `/login` | Public | — | User | 0 | `SecureWebServer::postLogin` | `src/SecureWebServer.cpp:204` |
| POST | `/logout` | Public | — | User | 0 | `SecureWebServer::postLogout` | `src/SecureWebServer.cpp:270` |
| GET | `/style.css` | Public | — | Background | 0 | `SecureWebServer::getStyle` | `src/SecureWebServer.cpp:290` |

### Claves JSON de las respuestas (llamadas a `JsonWriter`)

- `IoApi::writeStatus` (`src/IoApi.cpp:127`): `actuators`, `id`, `name`, `commandable`, `enabled`, `scheduled`, `state`, `pending`, `ready`, `pulse`, `kind`, `pwmReady`, `active`, `deadTime`, `queued`, `mode`, `remainingMs`, `out1`, `out2`, `relayLast`, `source`, `at`, `sensor`, `pin`, `high`, `openLow`, `inputs`, `activeLow`, `holidaysOnly`
- `IoApi::sendIo` (`src/IoApi.cpp:195`): `nameMax`, `sensorEnabled`, `sensorOpenLow`, `sensorPin`, `actuators`, `id`, `name`, `commandable`, `enabled`, `scheduled`, `activeLow`, `pair`, `kind`, `open`, `close`, `same`, `hz`, `duty`, `ramp`, `mode`, `inputs`, `pin`, `holidaysOnly`, `bindings`, `action`
- `PanelApi::sendState` (`src/PanelApi.cpp:100`): `csrf`, `role`, `door`, `state`, `target`, `current`, `moving`, `ready`, `open`, `closed`, `max`, `last`, `source`, `at`, `clock`, `valid`, `rtc`, `now`, `tz`, `today`, `holiday`, `schedule`, `enabled`, `next`, `action`, `command`, `id`, `name`, `result`
- `SettingsApi::sendSettings` (`src/SettingsApi.cpp:70`): `servoRange`, `minPulse`, `maxPulse`, `open`, `closed`, `max`, `enabled`, `openTime`, `closeTime`, `openDays`, `closeDays`, `tz`, `maxHolidays`, `holidays`, `led`, `brightness`, `nightOff`, `nightFrom`, `nightTo`
- `SystemApi::writeUser` (`src/SystemApi.cpp:47`): `user`, `enabled`
- `SystemApi::writeStatus` (`src/SystemApi.cpp:53`): `reset`, `pin`, `wifiHold`, `allHold`, `firmware`, `ota`, `pending`, `built`, `partition`
- `WifiApi::writeStatus` (`src/WifiApi.cpp:35`): `clients`, `ap`, `state`, `offIn`, `host`, `ssid`, `ip`, `sta`, `rssi`, `error`
- `WifiApi::getNetworks` (`src/WifiApi.cpp:60`): `scan`, `networks`, `ssid`, `rssi`, `ch`, `auth`, `ok`

## Espacios NVS (datos persistentes)

| Espacio | Definido en | Lo borra el restablecimiento |
|---|---|---|
| `servo-door` | `src/DoorController.h:21` | all |
| `relays` | `src/RelayPair.h:34` | all |
| `servo-cfg` | `src/SettingsStore.h:14` | all |
| `wifi-sta` | `src/StationManager.h:20` | wifi, all |
| `users` | `src/UserAccount.h:16` | all |

## Tipos y API pública (cabeceras)

- **`Role`** (enum, `src/AccessRules.h:10`): User = 0, Admin = 1
- **`ActuatorAction`** (struct, `src/Actuator.h:8`)
  - 9: `DoorState state;`
  - 10: `const char *source;`
  - 11: `time_t when;`
- **`Actuator`** (class, `src/Actuator.h:23`)
  - 25: `virtual ~Actuator() = default;`
  - 28: `virtual void open(const char *source) = 0;`
  - 29: `virtual void close(const char *source) = 0;`
  - 30: `virtual DoorState state() const = 0;`
  - 31: `virtual bool ready() const = 0;`
  - 32: `virtual void applySettings() = 0;`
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
- **`App`** (class, `src/App.h:54`)
  - 73: `explicit App(const Config &config);`
  - 75: `void begin();`
  - 76: `void update(uint32_t nowMs);`
- **`App::Config`** (struct, `src/App.h:56`)
  - 57: `ServoController::Config servo;`
  - 58: `uint8_t inputPins[kInputCount];`
  - 59: `uint8_t relay1Pin;`
  - 60: `uint8_t relay2Pin;`
  - 61: `uint8_t closeSensorPin;`
  - 62: `uint8_t rtcSdaPin;`
  - 63: `uint8_t rtcSclPin;`
  - 64: `uint8_t factoryResetPin;`
  - 65: `uint32_t factoryResetWifiHoldMs;`
  - 66: `uint32_t factoryResetAllHoldMs;`
  - 67: `uint8_t statusLedPin;`
  - 68: `WifiSupervisor::Config wifi;`
  - 69: `WebAuth::Credentials admin;`
  - 70: `SecureWebServer::TlsMaterial tls;`
- **`CloseInterlock`** (class, `src/CloseInterlock.h:14`)
  - 17: `static bool closeAllowed(bool sensorEnabled, bool sensorActive) {…}`
  - 22: `void defer(size_t index, const char *source);`
  - 23: `void cancel(size_t index);`
  - 24: `bool isPending(size_t index) const;`
  - 25: `bool anyPending() const;`
  - 29: `bool release(bool allowed, const char *(&sources)[kCommandableCount]);`
- **`CloseSensor`** (class, `src/CloseSensor.h:24`)
  - 26: `CloseSensor(uint8_t pin, SettingsStore &settings) : input_(pin, kDebounceMs), settings_(settings) {…}`
  - 28: `void begin();`
  - 29: `void update(uint32_t nowMs);`
  - 30: `void applySettings();`
  - 33: `bool active() const {…}`
  - 34: `bool pinHigh() const {…}`
  - 35: `bool openLow() const {…}`
  - 36: `uint8_t pin() const {…}`
- **`DebouncedInput`** (class, `src/DebouncedInput.h:13`)
  - 17: `DebouncedInput(uint8_t pin, uint32_t debounceMs) : pin_(pin), debounceMs_(debounceMs) {…}`
  - 19: `void begin(uint32_t nowMs);`
  - 20: `Edge update(uint32_t nowMs);`
  - 21: `bool high() const {…}`
  - 22: `uint8_t pin() const {…}`
- **`DebouncedInput::Edge`** (enum, `src/DebouncedInput.h:15`): None, Rose, Fell
- **`DoorController`** (class, `src/DoorController.h:19`)
  - 21: `static constexpr char kNvsNamespace[] = "servo-door";`
  - 23: `using Action = ActuatorAction;`
  - 25: `DoorController(ServoController &servo, SettingsStore &settings, const TimeKeeper &clock);`
  - 27: `void begin(uint32_t nowMs);`
  - 28: `void open(const char *source) override;`
  - 29: `void close(const char *source) override;`
  - 30: `void manual(uint16_t angle, const char *source);`
  - 33: `void applySettings() override;`
  - 35: `DoorState state() const override;`
  - 36: `bool ready() const override {…}`
  - 37: `Action lastAction() const;`
  - 38: `static const char *stateName(DoorState state);`
- **`DoorState`** (enum, `src/DoorState.h:6`): Closed = 0, Open = 1, Manual = 2
- **`Ds3231`** (class, `src/Ds3231.h:13`)
  - 15: `static constexpr uint8_t kAddress = 0x68;`
  - 16: `static constexpr uint32_t kBusHz = 100000;`
  - 17: `static constexpr uint16_t kTimeoutMs = 20;`
  - 25: `Ds3231(uint8_t sdaPin, uint8_t sclPin);`
  - 27: `void begin();`
  - 28: `bool present();`
  - 29: `ReadResult read(int64_t &utcEpoch);`
  - 30: `bool write(int64_t utcEpoch);`
  - 32: `uint8_t sdaPin() const {…}`
  - 33: `uint8_t sclPin() const {…}`
- **`Ds3231::ReadResult`** (enum, `src/Ds3231.h:19`): 
- **`FactoryReset`** (class, `src/FactoryReset.h:28`)
  - 35: `FactoryReset(uint8_t pin, uint32_t wifiHoldMs, uint32_t allHoldMs) : input_(pin, kDebounceMs), wifiHoldMs_(wifiHoldMs),…`
  - 38: `void begin();`
  - 39: `void request(Scope scope, const char *source);`
  - 40: `void update(uint32_t nowMs);`
  - 41: `Stage stage(uint32_t nowMs) const;`
  - 43: `uint8_t pin() const {…}`
  - 44: `uint32_t wifiHoldSeconds() const {…}`
  - 45: `uint32_t allHoldSeconds() const {…}`
  - 46: `static const char *scopeName(Scope scope);`
- **`FactoryReset::Scope`** (enum, `src/FactoryReset.h:30`): None = 0, Wifi = 1, All = 2
- **`FactoryReset::Stage`** (enum, `src/FactoryReset.h:33`): Idle, Holding, WifiReady, AllReady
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
- **`Access`** (enum, `src/HttpRoute.h:15`): 
- **`Activity`** (enum, `src/HttpRoute.h:25`): User, Background
- **`Request`** (struct, `src/HttpRoute.h:28`)
  - 29: `httpd_req_t *raw;`
  - 30: `char *body;`
  - 31: `uint32_t clientIp;`
  - 32: `Role role;`
- **`Route`** (struct, `src/HttpRoute.h:37`)
  - 38: `const char *uri;`
  - 39: `httpd_method_t method;`
  - 40: `Access access;`
  - 41: `Activity activity;`
  - 42: `size_t maxBody;`
  - 43: `void *target;`
  - 44: `Handler handler;`
  - 47: `Role minRole = Role::Admin;`
- **`Cache`** (enum, `src/HttpUtil.h:13`): NoStore, Immutable
- **`BodyResult`** (enum, `src/HttpUtil.h:35`): Ok, TooLarge, Failed
- **`HttpJsonWriter`** (class, `src/HttpUtil.h:45`)
  - 47: `explicit HttpJsonWriter(httpd_req_t *req, const char *status = "200 OK");`
  - 48: `esp_err_t send();`
- **`InputManager`** (class, `src/InputManager.h:21`)
  - 23: `InputManager(const uint8_t (&pins)[kInputCount], SettingsStore &settings, TimeKeeper &clock, ActuatorBank &actuators);`
  - 26: `void begin();`
  - 27: `void update(uint32_t nowMs);`
  - 29: `bool high(size_t index) const {…}`
  - 30: `uint8_t pin(size_t index) const {…}`
- **`IoApi`** (class, `src/IoApi.h:32`)
  - 34: `IoApi(SettingsStore &settings, ActuatorBank &actuators, RelayPair &relays, InputManager &inputs, CloseSensor &sensor, T…`
  - 37: `void registerRoutes(SecureWebServer &server);`
  - 38: `void writeStatus(JsonWriter &json) const;`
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
- **`Color`** (enum, `src/LedRules.h:31`): Off, Red, Amber, Yellow, Green, Blue, Magenta, DimWhite
- **`Pattern`** (enum, `src/LedRules.h:32`): Solid, SlowBlink, FastBlink
- **`ButtonStage`** (enum, `src/LedRules.h:34`): Idle, Holding, WifiReady, AllReady
- **`Inputs`** (struct, `src/LedRules.h:38`)
  - 39: `uint32_t sinceBootMs = UINT32_MAX;`
  - 40: `ButtonStage button = ButtonStage::Idle;`
  - 41: `bool night = false;`
  - 42: `bool alarm = false;`
  - 43: `bool open = false;`
  - 44: `bool sensorEnabled = false;`
  - 45: `bool doorClosed = false;`
  - 46: `bool closePending = false;`
  - 47: `bool moving = false;`
- **`Output`** (struct, `src/LedRules.h:50`)
  - 51: `Color color;`
  - 52: `Pattern pattern;`
  - 53: `const char *meaning;`
- **`Rgb`** (struct, `src/LedRules.h:58`)
  - 59: `uint8_t r, g, b;`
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
- **`PanelApi`** (class, `src/PanelApi.h:26`)
  - 41: `explicit PanelApi(const Services &services);`
  - 43: `void registerRoutes(SecureWebServer &server);`
- **`PanelApi::Services`** (struct, `src/PanelApi.h:28`)
  - 29: `ServoController &servo;`
  - 30: `DoorController &door;`
  - 31: `ActuatorBank &actuators;`
  - 32: `SettingsStore &settings;`
  - 33: `Scheduler &scheduler;`
  - 34: `TimeKeeper &clock;`
  - 35: `const WebAuth &auth;`
  - 36: `WifiApi &wifi;`
  - 37: `SystemApi &system;`
  - 38: `IoApi &io;`
- **`PulseSequencer`** (class, `src/PulseSequencer.h:37`)
  - 39: `static constexpr uint32_t kDeadTimeMs = 200;`
  - 40: `static constexpr uint16_t kFullLevel = 1000;`
  - 56: `static Timing timingFor(const PairOutputSettings &settings, ActuatorCommand command);`
  - 59: `void resetAt(ActuatorCommand endpoint);`
  - 65: `void start(ActuatorCommand command, const Timing &full, uint32_t nowMs, ReverseMode mode = ReverseMode::Cut);`
  - 68: `void stop(uint32_t nowMs);`
  - 71: `Levels update(uint32_t nowMs);`
  - 73: `Phase phase() const {…}`
  - 75: `ActuatorCommand active() const;`
  - 77: `ActuatorCommand queued() const {…}`
  - 79: `uint32_t pulseMs() const;`
  - 81: `uint32_t remainingMs(uint32_t nowMs) const;`
  - 83: `ActuatorCommand endpoint() const {…}`
  - 84: `uint32_t travelMs() const {…}`
- **`PulseSequencer::Timing`** (struct, `src/PulseSequencer.h:42`)
  - 43: `uint32_t durationMs = 0;`
  - 44: `uint32_t rampMs = 0;`
  - 45: `uint16_t level = kFullLevel;`
- **`PulseSequencer::Levels`** (struct, `src/PulseSequencer.h:48`)
  - 49: `uint16_t open = 0;`
  - 50: `uint16_t close = 0;`
- **`PulseSequencer::Phase`** (enum, `src/PulseSequencer.h:53`): Idle, Pulsing, DeadTime
- **`RelayPair`** (class, `src/RelayPair.h:32`)
  - 34: `static constexpr char kNvsNamespace[] = "relays";`
  - 35: `static constexpr uint8_t kPwmResolutionBits = 10;`
  - 49: `RelayPair(uint8_t relay1Pin, uint8_t relay2Pin, SettingsStore &settings, const TimeKeeper &clock);`
  - 52: `void begin();`
  - 54: `void update();`
  - 55: `void open(const char *source) override;`
  - 56: `void close(const char *source) override;`
  - 57: `DoorState state() const override;`
  - 58: `bool ready() const override {…}`
  - 59: `void applySettings() override;`
  - 61: `bool relay1Energized() const;`
  - 62: `bool relay2Energized() const;`
  - 63: `Status status() const;`
  - 64: `ActuatorAction lastAction() const;`
  - 65: `uint8_t relay1Pin() const {…}`
  - 66: `uint8_t relay2Pin() const {…}`
- **`RelayPair::Status`** (struct, `src/RelayPair.h:37`)
  - 38: `OutputKind kind = OutputKind::Relay;`
  - 39: `bool pwmReady = false;`
  - 40: `ActuatorCommand active = ActuatorCommand::None;`
  - 41: `bool deadTime = false;`
  - 42: `ActuatorCommand queued = ActuatorCommand::None;`
  - 43: `ReverseMode mode = ReverseMode::Wait;`
  - 44: `uint32_t remainingMs = 0;`
  - 45: `uint16_t level1 = 0;`
  - 46: `uint16_t level2 = 0;`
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
- **`SecureWebServer`** (class, `src/SecureWebServer.h:29`)
  - 36: `static constexpr size_t kMaxRoutes = 24;`
  - 37: `static constexpr size_t kMaxBodyBytes = 1024;`
  - 39: `SecureWebServer(WebAuth &auth, const TlsMaterial &tls);`
  - 42: `bool addRoute(const http::Route &route);`
  - 48: `void update(uint32_t nowMs, bool networkUp);`
  - 49: `bool running() const {…}`
- **`SecureWebServer::TlsMaterial`** (struct, `src/SecureWebServer.h:31`)
  - 32: `const char *certPem;`
  - 33: `const char *keyPem;`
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
- **`ActuatorId`** (enum, `src/Settings.h:33`): Servo = 0, Relay1 = 1, Relay2 = 2
- **`ActuatorCommand`** (enum, `src/Settings.h:37`): None = 0, Open = 1, Close = 2
- **`InputMode`** (enum, `src/Settings.h:41`): 
- **`ActuatorSettings`** (struct, `src/Settings.h:46`)
  - 47: `char name[kIoNameSize];`
  - 48: `bool enabled;`
  - 49: `bool scheduled;`
  - 50: `bool activeLow;`
- **`InputBinding`** (struct, `src/Settings.h:54`)
  - 55: `ActuatorCommand action = ActuatorCommand::None;`
  - 56: `InputMode mode = InputMode::WithReturn;`
- **`InputSettings`** (struct, `src/Settings.h:59`)
  - 60: `char name[kIoNameSize];`
  - 61: `bool holidaysOnly = true;`
  - 62: `InputBinding bindings[kCommandableCount] = {…}`
  - 63: `bool enabled = true;`
  - 66: `bool activeLow = false;`
- **`OutputKind`** (enum, `src/Settings.h:70`): 
- **`PairOutputSettings`** (struct, `src/Settings.h:77`)
  - 78: `static constexpr uint16_t kMinTenths = 1;`
  - 79: `static constexpr uint16_t kMaxTenths = 6000;`
  - 80: `static constexpr uint32_t kMinPwmHz = 100;`
  - 81: `static constexpr uint32_t kMaxPwmHz = 40000;`
  - 82: `static constexpr uint16_t kMaxRampMs = 10000;`
  - 84: `uint32_t pwmFrequencyHz = 20000;`
  - 85: `uint16_t openTenths = 50;`
  - 86: `uint16_t closeTenths = 50;`
  - 87: `uint16_t pwmRampMs = 0;`
  - 88: `OutputKind kind = OutputKind::Relay;`
  - 89: `bool sameTime = true;`
  - 90: `uint8_t pwmDutyPercent = 100;`
  - 92: `uint16_t closePulseTenths() const {…}`
- **`ReverseMode`** (enum, `src/Settings.h:96`): 
- **`LedSettings`** (struct, `src/Settings.h:104`)
  - 105: `static constexpr uint8_t kMaxBrightness = 100;`
  - 106: `static constexpr uint16_t kMinutesPerDay = 24 * 60;`
  - 107: `uint16_t nightStartMin = 23 * 60;`
  - 108: `uint16_t nightEndMin = 7 * 60;`
  - 109: `uint8_t brightnessPct = 5;`
  - 110: `bool nightOff = false;`
- **`Settings`** (struct, `src/Settings.h:113`)
  - 114: `static constexpr size_t kMaxHolidays = 40;`
  - 115: `static constexpr uint16_t kMinPulseLimitUs = 500;`
  - 116: `static constexpr uint16_t kMaxPulseLimitUs = 2500;`
  - 119: `uint16_t servoRange = 360;`
  - 120: `uint16_t minPulseUs = 500;`
  - 121: `uint16_t maxPulseUs = 2500;`
  - 123: `uint16_t openAngle = 90;`
  - 124: `uint16_t closedAngle = 0;`
  - 126: `bool scheduleEnabled = false;`
  - 127: `uint16_t openMinute = 8 * 60;`
  - 128: `uint16_t closeMinute = 20 * 60;`
  - 132: `uint8_t openDays = 0b0111110;`
  - 133: `uint8_t closeDays = 0b0111110;`
  - 135: `int16_t tzOffsetMin = -180;`
  - 138: `uint8_t holidayCount = 0;`
  - 139: `uint32_t holidays[kMaxHolidays] = {…}`
  - 142: `ActuatorSettings actuators[kActuatorCount] = {…}`
  - 150: `InputSettings inputs[kInputCount] = {…}`
  - 160: `bool closeSensorEnabled = false;`
  - 163: `PairOutputSettings pairOutput;`
  - 166: `LedSettings led;`
  - 170: `bool closeSensorOpenLow = false;`
  - 173: `ReverseMode pairReverse = ReverseMode::Wait;`
  - 175: `bool isHoliday(uint32_t yyyymmdd) const;`
  - 176: `const ActuatorSettings &actuator(ActuatorId id) const {…}`
- **`SettingsApi`** (class, `src/SettingsApi.h:15`)
  - 17: `SettingsApi(SettingsStore &settings, ActuatorBank &actuators, TimeKeeper &clock);`
  - 19: `void registerRoutes(SecureWebServer &server);`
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
- **`SettingsV5`** (struct, `src/SettingsMigration.h:103`)
  - 104: `uint16_t servoRange;`
  - 105: `uint16_t minPulseUs;`
  - 106: `uint16_t maxPulseUs;`
  - 107: `uint16_t openAngle;`
  - 108: `uint16_t closedAngle;`
  - 109: `bool scheduleEnabled;`
  - 110: `uint16_t openMinute;`
  - 111: `uint16_t closeMinute;`
  - 112: `uint8_t openDays;`
  - 113: `uint8_t closeDays;`
  - 114: `int16_t tzOffsetMin;`
  - 115: `uint8_t holidayCount;`
  - 116: `uint32_t holidays[40];`
  - 117: `ActuatorV3 actuators[3];`
  - 118: `InputV4 inputs[3];`
  - 119: `bool closeSensorEnabled;`
- **`PairOutputV6`** (struct, `src/SettingsMigration.h:123`)
  - 124: `uint32_t pwmFrequencyHz;`
  - 125: `uint16_t openTenths;`
  - 126: `uint16_t closeTenths;`
  - 127: `uint16_t pwmRampMs;`
  - 128: `uint8_t kind;`
  - 129: `bool sameTime;`
  - 130: `uint8_t pwmDutyPercent;`
- **`SettingsV6`** (struct, `src/SettingsMigration.h:132`)
  - 133: `uint16_t servoRange;`
  - 134: `uint16_t minPulseUs;`
  - 135: `uint16_t maxPulseUs;`
  - 136: `uint16_t openAngle;`
  - 137: `uint16_t closedAngle;`
  - 138: `bool scheduleEnabled;`
  - 139: `uint16_t openMinute;`
  - 140: `uint16_t closeMinute;`
  - 141: `uint8_t openDays;`
  - 142: `uint8_t closeDays;`
  - 143: `int16_t tzOffsetMin;`
  - 144: `uint8_t holidayCount;`
  - 145: `uint32_t holidays[40];`
  - 146: `ActuatorV3 actuators[3];`
  - 147: `InputV4 inputs[3];`
  - 148: `bool closeSensorEnabled;`
  - 149: `PairOutputV6 pairOutput;`
- **`InputV7`** (struct, `src/SettingsMigration.h:153`)
  - 154: `char name[25];`
  - 155: `bool holidaysOnly;`
  - 156: `BindingV3 bindings[2];`
  - 157: `bool enabled;`
- **`SettingsV7`** (struct, `src/SettingsMigration.h:159`)
  - 160: `uint16_t servoRange;`
  - 161: `uint16_t minPulseUs;`
  - 162: `uint16_t maxPulseUs;`
  - 163: `uint16_t openAngle;`
  - 164: `uint16_t closedAngle;`
  - 165: `bool scheduleEnabled;`
  - 166: `uint16_t openMinute;`
  - 167: `uint16_t closeMinute;`
  - 168: `uint8_t openDays;`
  - 169: `uint8_t closeDays;`
  - 170: `int16_t tzOffsetMin;`
  - 171: `uint8_t holidayCount;`
  - 172: `uint32_t holidays[40];`
  - 173: `ActuatorV3 actuators[3];`
  - 174: `InputV7 inputs[3];`
  - 175: `bool closeSensorEnabled;`
  - 176: `PairOutputV6 pairOutput;`
- **`InputV8`** (struct, `src/SettingsMigration.h:180`)
  - 181: `char name[25];`
  - 182: `bool holidaysOnly;`
  - 183: `BindingV3 bindings[2];`
  - 184: `bool enabled;`
  - 185: `bool activeLow;`
- **`SettingsV8`** (struct, `src/SettingsMigration.h:187`)
  - 188: `uint16_t servoRange;`
  - 189: `uint16_t minPulseUs;`
  - 190: `uint16_t maxPulseUs;`
  - 191: `uint16_t openAngle;`
  - 192: `uint16_t closedAngle;`
  - 193: `bool scheduleEnabled;`
  - 194: `uint16_t openMinute;`
  - 195: `uint16_t closeMinute;`
  - 196: `uint8_t openDays;`
  - 197: `uint8_t closeDays;`
  - 198: `int16_t tzOffsetMin;`
  - 199: `uint8_t holidayCount;`
  - 200: `uint32_t holidays[40];`
  - 201: `ActuatorV3 actuators[3];`
  - 202: `InputV8 inputs[3];`
  - 203: `bool closeSensorEnabled;`
  - 204: `PairOutputV6 pairOutput;`
- **`LedV9`** (struct, `src/SettingsMigration.h:208`)
  - 209: `uint16_t nightStartMin;`
  - 210: `uint16_t nightEndMin;`
  - 211: `uint8_t brightnessPct;`
  - 212: `bool nightOff;`
- **`SettingsV9`** (struct, `src/SettingsMigration.h:214`)
  - 215: `uint16_t servoRange;`
  - 216: `uint16_t minPulseUs;`
  - 217: `uint16_t maxPulseUs;`
  - 218: `uint16_t openAngle;`
  - 219: `uint16_t closedAngle;`
  - 220: `bool scheduleEnabled;`
  - 221: `uint16_t openMinute;`
  - 222: `uint16_t closeMinute;`
  - 223: `uint8_t openDays;`
  - 224: `uint8_t closeDays;`
  - 225: `int16_t tzOffsetMin;`
  - 226: `uint8_t holidayCount;`
  - 227: `uint32_t holidays[40];`
  - 228: `ActuatorV3 actuators[3];`
  - 229: `InputV8 inputs[3];`
  - 230: `bool closeSensorEnabled;`
  - 231: `PairOutputV6 pairOutput;`
  - 232: `LedV9 led;`
- **`SettingsV10`** (struct, `src/SettingsMigration.h:236`)
  - 237: `uint16_t servoRange;`
  - 238: `uint16_t minPulseUs;`
  - 239: `uint16_t maxPulseUs;`
  - 240: `uint16_t openAngle;`
  - 241: `uint16_t closedAngle;`
  - 242: `bool scheduleEnabled;`
  - 243: `uint16_t openMinute;`
  - 244: `uint16_t closeMinute;`
  - 245: `uint8_t openDays;`
  - 246: `uint8_t closeDays;`
  - 247: `int16_t tzOffsetMin;`
  - 248: `uint8_t holidayCount;`
  - 249: `uint32_t holidays[40];`
  - 250: `ActuatorV3 actuators[3];`
  - 251: `InputV8 inputs[3];`
  - 252: `bool closeSensorEnabled;`
  - 253: `PairOutputV6 pairOutput;`
  - 254: `LedV9 led;`
  - 255: `bool closeSensorOpenLow;`
- **`SettingsV11`** (struct, `src/SettingsMigration.h:260`)
  - 261: `uint16_t servoRange;`
  - 262: `uint16_t minPulseUs;`
  - 263: `uint16_t maxPulseUs;`
  - 264: `uint16_t openAngle;`
  - 265: `uint16_t closedAngle;`
  - 266: `bool scheduleEnabled;`
  - 267: `uint16_t openMinute;`
  - 268: `uint16_t closeMinute;`
  - 269: `uint8_t openDays;`
  - 270: `uint8_t closeDays;`
  - 271: `int16_t tzOffsetMin;`
  - 272: `uint8_t holidayCount;`
  - 273: `uint32_t holidays[40];`
  - 274: `ActuatorV3 actuators[3];`
  - 275: `InputV8 inputs[3];`
  - 276: `bool closeSensorEnabled;`
  - 277: `PairOutputV6 pairOutput;`
  - 278: `LedV9 led;`
  - 279: `bool closeSensorOpenLow;`
  - 280: `uint8_t pairReverse;`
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
- **`StatusLed`** (class, `src/StatusLed.h:13`)
  - 15: `using Pattern = led_rules::Pattern;`
  - 17: `explicit StatusLed(uint8_t pin) : pin_(pin) {…}`
  - 19: `void begin();`
  - 21: `void setBrightness(uint8_t percent) {…}`
  - 22: `void show(const led_rules::Rgb &color, Pattern pattern, uint32_t nowMs);`
- **`SystemApi`** (class, `src/SystemApi.h:21`)
  - 23: `SystemApi(FactoryReset &factoryReset, FirmwareUpdater &firmware, WebAuth &auth, UserAccount &users);`
  - 25: `void registerRoutes(SecureWebServer &server);`
  - 26: `void writeStatus(JsonWriter &json) const;`
- **`TimeKeeper`** (class, `src/TimeKeeper.h:26`)
  - 31: `using LocalTime = ::LocalTime;`
  - 33: `explicit TimeKeeper(Ds3231 &rtc) : rtc_(rtc) {…}`
  - 35: `void begin();`
  - 36: `void update(uint32_t nowMs);`
  - 37: `void setOffsetMinutes(int16_t offset) {…}`
  - 38: `int16_t offsetMinutes() const {…}`
  - 41: `bool submitBrowserTime(int64_t epochMs);`
  - 44: `time_t utcNow() const;`
  - 45: `Source source() const {…}`
  - 46: `RtcState rtcState() const {…}`
  - 47: `LocalTime now() const;`
  - 49: `static LocalTime fromLocalEpoch(int64_t localEpoch) {…}`
  - 51: `static void format(const LocalTime &time, char *out, size_t size) {…}`
  - 53: `static void formatUtc(time_t utc, int16_t offsetMin, char *out, size_t size) {…}`
  - 60: `static const char *sourceName(Source source);`
  - 61: `static const char *rtcStateName(RtcState state);`
- **`TimeKeeper::Source`** (enum, `src/TimeKeeper.h:28`): None, Retained, Rtc, Browser, Ntp
- **`TimeKeeper::RtcState`** (enum, `src/TimeKeeper.h:29`): Absent, Stopped, Ok
- **`UserAccount`** (class, `src/UserAccount.h:14`)
  - 16: `static constexpr char kNvsNamespace[] = "users";`
  - 17: `static constexpr size_t kSaltLen = 16;`
  - 18: `static constexpr uint32_t kPbkdf2Iterations = 20000;`
  - 20: `void begin();`
  - 21: `bool enabled() const {…}`
  - 23: `bool credentials(WebAuth::Credentials &out) const;`
  - 27: `bool setPassword(const char *password);`
  - 28: `bool disable();`
- **`WebAuth`** (class, `src/WebAuth.h:26`)
  - 28: `static constexpr size_t kTokenHexLen = 64;`
  - 29: `static constexpr size_t kHashLen = 32;`
  - 30: `static constexpr uint32_t kSessionIdleTimeoutMs = 15UL * 60UL * 1000UL;`
  - 31: `static constexpr uint32_t kSessionMaxLifetimeMs = 12UL * 60UL * 60UL * 1000UL;`
  - 43: `WebAuth(const Credentials &admin, const UserAccount &users);`
  - 48: `LoginResult login(Role role, const char *password, uint32_t clientIp, uint32_t nowMs, char *sessionIdOut, uint32_t &ret…`
  - 53: `LoginResult reauthenticate(const char *password, uint32_t clientIp, uint32_t nowMs, uint32_t &retryAfterSecOut);`
  - 60: `bool validateSession(const char *sessionId, uint32_t clientIp, uint32_t nowMs, bool touch, Role &roleOut);`
  - 63: `bool validateCsrf(Role role, const char *token) const;`
  - 64: `const char *csrfToken(Role role) const {…}`
  - 65: `void logout(Role role);`
  - 69: `static bool derive(const char *password, const uint8_t *salt, size_t saltLen, uint32_t iterations, uint8_t *out);`
- **`WebAuth::LoginResult`** (enum, `src/WebAuth.h:33`): Ok, WrongPassword, LockedOut
- **`WebAuth::Credentials`** (struct, `src/WebAuth.h:35`)
  - 36: `const uint8_t *salt;`
  - 37: `size_t saltLen;`
  - 38: `const uint8_t *hash;`
  - 39: `uint32_t iterations;`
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

- `src/AccessRules.cpp`: —
  - auxiliares: allowed:7, parseRole:11, roleName:24, roleLabel:26, validUserPassword:28
- `src/ActuatorBank.cpp`: idName:20, at:29, isEnabled:33, stateOf:39, closePending:45, command:50, commandScheduled:94, commandAll:103, applySettings:112, update:122
  - auxiliares: commandResultName:5
- `src/App.cpp`: begin:40, update:68, ledInputs:90, updateStatusLed:122, printHeartbeat:140, printSummary:156, serviceConsole:235
- `src/CloseInterlock.cpp`: defer:3, cancel:7, isPending:11, anyPending:15, release:22
- `src/CloseSensor.cpp`: begin:5, applySettings:13, update:21
- `src/DebouncedInput.cpp`: begin:3, update:10
- `src/DoorController.cpp`: stateName:12, begin:21, set:40, open:56, close:58, manual:62, applySettings:66, state:74, lastAction:79
- `src/Ds3231.cpp`: begin:18, present:27, read:33, write:42, readRegisters:62, writeRegisters:72
- `src/FactoryReset.cpp`: stage:36, scopeName:46, begin:55, request:64, readPin:73, update:125, perform:140
  - auxiliares: clearNamespace:27
- `src/FirmwareUpdater.cpp`: resultText:52, configured:66, begin:68, update:81, reset:106, start:119, parseHeader:149, write:169, finish:195, abort:228
  - auxiliares: readLe32:24, readLe16:29, verifySignature:31
- `src/FormParser.cpp`: —
  - auxiliares: hexValue:8, urlDecodeInPlace:16, parseUnsigned:37, parseSigned:51, parseClock:61, parseDate:71, parseDateList:84, parseFlag:99
- `src/HttpUtil.cpp`: write:138, send:142
  - auxiliares: setSecurityHeaders:11, sendText:34, sendGzip:41, sendJsonError:49, redirect:55, readHeader:62, headerPresent:69, isSameOriginRequest:74, hasFormContentType:89, clientIp:96, readBody:114, formField:128
- `src/InputManager.cpp`: begin:21, update:31, handleEdge:38
  - auxiliares: levelText:11
- `src/InputRules.cpp`: —
  - auxiliares: isActiveLevel:5, commandOnEdge:7, isActive:14
- `src/IoApi.cpp`: registerRoutes:120, writeStatus:127, sendIo:195, getIo:251, postIo:253
  - auxiliares: commandName:20, modeName:29, parseBinding:32, readName:62, readFlag:70, readNumber:78, kindName:88, reverseName:90, parseReverse:99
- `src/JsonWriter.cpp`: beginObject:7, beginArray:9, open:11, end:23, prefix:32, string:43, number:48, boolean:55, quoted:60, append:76, append:78, flush:89, finish:95
- `src/LedRules.cpp`: —
  - auxiliares: table:6, decide:32, rgb:57, colorName:71, patternName:85, inNightWindow:94
- `src/LocalTime.cpp`: invalid:14, fromLocalEpoch:20, format:52
  - auxiliares: floorDiv:9, floorMod:11
- `src/main.cpp`: —
  - auxiliares: setup:132, loop:138
- `src/PanelApi.cpp`: registerRoutes:18, getState:27, postDoor:29, sendState:100
- `src/PulseSequencer.cpp`: timingFor:3, resetAt:14, start:19, stop:38, update:44, active:71, pulseMs:80, remainingMs:89, schedule:105, begin:134, finish:142, arrive:161, levelAt:166
- `src/RelayPair.cpp`: begin:31, update:56, open:71, close:76, state:81, relay1Energized:86, relay2Energized:91, status:96, lastAction:111, applySettings:116, command:145, setupHardware:175, writeLevels:217, dutyFor:238
  - auxiliares: writeRelay:10, kindName:16, reverseName:18
- `src/RtcCodec.cpp`: —
  - auxiliares: toBcd:11, fromBcd:14, isLeap:20, daysInMonth:22, daysFromCivil:29, encode:40, decode:53
- `src/Scheduler.cpp`: update:8, runMinute:36, next:52, todayIsHoliday:57
- `src/ScheduleRules.cpp`: —
  - auxiliares: atMinute:10, isMarkedDay:13, actionAt:15, nextAction:26
- `src/SecureWebServer.cpp`: addRoute:58, update:70, start:82, dispatch:123, handle:128, authenticated:186, getRoot:193, getLogin:198, postLogin:204, postLogout:270, getStyle:290, getScript:295, handleNotFound:300
  - auxiliares: sendLoginPage:25
- `src/ServoController.cpp`: calibration:9, setCalibration:14, begin:22, attachPwm:31, setTarget:46, update:53, writeAngle:101
- `src/Settings.cpp`: isHoliday:5
  - auxiliares: isValidDate:9, isSupportedServoRange:20, isValidIoName:24, validateIo:35, validatePairOutput:52, validateLed:74, normalizeSettings:85
- `src/SettingsApi.cpp`: registerRoutes:57, sendSettings:70, getSettings:111, postSettings:115, postLed:176, postTime:202
  - auxiliares: readUnsigned:22, readFlag:29, readClock:34, readHolidays:39
- `src/SettingsMigration.cpp`: —
  - auxiliares: nextDays:58, copyCommon:62, toBinding:82, fromV2:89, fromV3:102, copyIo:131, fromV4:150, fromV5Layout:159, fromV5:179, fromV6Layout:183, fromV6:196, fromV7Layout:200, fromV7:207, fromV8Layout:211, fromV8:218, fromV9Layout:222, fromV9:233, fromV10:236, migrate:243
- `src/SettingsStore.cpp`: begin:13, get:50, save:55, writeLocked:60
- `src/StationManager.cpp`: isSupportedAuth:34, authName:48, linkStateName:62, scanStateName:72, wipe:82, requestScan:86, requestConnect:98, requestForget:114, status:122, copyNetworks:127, begin:136, update:160, publishStatus:167, handleRequests:192, startScan:243, serviceScan:266, startAttempt:314, scheduleRetry:321, attemptFailed:327, saveCredentials:352, serviceLink:358
  - auxiliares: reasonText:13
- `src/StatusLed.cpp`: begin:3, show:7, write:24
- `src/SystemApi.cpp`: registerRoutes:36, writeUser:47, writeStatus:53, confirmPassword:74, postFactoryReset:96, postUser:122, postFirmware:166, receiveFirmware:191
  - auxiliares: statusFor:17
- `src/TimeKeeper.cpp`: begin:10, update:37, loadFromRtc:62, writeToRtc:98, onNtpSync:113, submitBrowserTime:123, utcNow:137, now:142, sourceName:149, rtcStateName:160
- `src/UserAccount.cpp`: begin:17, credentials:38, setPassword:44, disable:85
- `src/WebAuth.cpp`: randomToken:24, derive:38, verifyPassword:49, recordFor:60, shortestLockMs:84, remainingLockMs:93, login:99, reauthenticate:119, checkPassword:124, validateSession:168, validateCsrf:188, logout:194
  - auxiliares: constantTimeEquals:15
- `src/WifiApi.cpp`: registerRoutes:23, writeStatus:35, getNetworks:60, postScan:83, postConnect:91, postForget:104
  - auxiliares: apStateName:15
- `src/WifiReport.cpp`: take:51, update:65, describeChanges:95, print:127, printAccessPoint:155, printStation:192
  - auxiliares: apStateText:10, staStateText:19, currentChannel:29, ipText:35, append:38
- `src/WifiSupervisor.cpp`: begin:12, registerEvents:28, apRadioOn:49, startAccessPoint:53, stopAccessPoint:95, scheduleRetry:106, update:114

## Etiquetas de log del monitor serie

Niveles (`SERVO_LOG_LEVEL` en platformio.ini): E=error, W=aviso, I=información, D=depuración.

- `[actuador]`: ActuatorBank.cpp (I)
- `[auth]`: SecureWebServer.cpp (I), UserAccount.cpp (EI), WebAuth.cpp (WID)
- `[cfg]`: IoApi.cpp (I), SettingsApi.cpp (I), SettingsStore.cpp (WI)
- `[cierre]`: ActuatorBank.cpp (WI)
- `[entrada]`: InputManager.cpp (I)
- `[estado]`: App.cpp
- `[hora]`: SettingsApi.cpp (I), TimeKeeper.cpp (I)
- `[horario]`: Scheduler.cpp (I)
- `[led]`: App.cpp (I)
- `[mdns]`: App.cpp (W)
- `[ota]`: FirmwareUpdater.cpp (EWI)
- `[puerta]`: DoorController.cpp (I)
- `[rele]`: RelayPair.cpp (EI)
- `[reset]`: FactoryReset.cpp (WID)
- `[rtc]`: Ds3231.cpp (E), TimeKeeper.cpp (WID)
- `[sensor]`: CloseSensor.cpp (I)
- `[servo]`: DoorController.cpp (I), ServoController.cpp (EI)
- `[sta]`: StationManager.cpp (WI)
- `[web]`: SecureWebServer.cpp (EWI)
- `[wifi]`: WifiSupervisor.cpp (EWI)

## Web (`web/` → `src/WebAssets.h` generado por `tools/build_web.py`)

- IDs de `web/index.html`: `dot`:9, `link`:9, `who`:10, `logout`:10, `tabs`:13, `tabControl`:14, `tabSchedule`:15, `tabIo`:16, `tabSettings`:17, `apBanner`:19, `paneControl`:21, `pendingBanner`:22, `noActuators`:23, `allCard`:24, `btnOpenAll`:27, `btnCloseAll`:28, `servoBox`:32, `servoName`:34, `servoPending`:34, `stateLabel`:35, `angleNow`:36, `angleTarget`:36, `legOpen`:37, `legClosed`:38, `btnOpen`:42, `btnClose`:43, `relays`:47, `ioCard`:49, `sensorList`:51, `sensorText`:51, `sensorTag`:51, `inputsList`:52, `iClock`:57, `iNext`:58, `iToday`:59, `lastBox`:60, `iLast`:60, `relayLastBox`:61, `iRelayLast`:61, `manualCard`:65, `angleValue`:67, `angle`:68, `scale`:69, `paneSchedule`:73, `sEnabled`:76, `sOpen`:78, `sClose`:79, `sOpenDays`:83, `sCloseDays`:86, `schedTargets`:88, `hDate`:94, `hAdd`:95, `hList`:96, `saveSchedule`:99, `scheduleMsg`:100, `paneIo`:103, `ioSensor`:107, `ioActuators`:113, `poKind`:120, `poOpen`:121, `poClose`:122, `poSame`:123, `poMode`:125, `poPwm`:127, `poHz`:128, `poDuty`:129, `poRamp`:130, `ioInputs`:138, `saveIo`:141, `ioMsg`:142, `paneSettings`:145, `sTypeLabel`:148, `sType`:149, `sTypeHint`:150, `aOpen`:152, `aOpenUse`:153, `aClosed`:154, `aClosedUse`:155, `pMin`:158, `pMax`:159, `pReset`:160, `saveServo`:162, `servoMsg`:163, `ledBrightValue`:169, `ledBright`:170, `ledNight`:171, `ledFrom`:172, `ledTo`:173, `saveLed`:174, `ledMsg`:175, `clockInfo`:180, `syncTime`:181, `staStatus`:186, `apStatus`:187, `scan`:188, `nets`:189, `joinForm`:190, `joinSsid`:191, `joinPass`:193, `forget`:196, `fwInfo`:201, `fwFile`:203, `fwPass`:205, `fwBtn`:206, `fwMsg`:207, `uStatus`:212, `uPass`:214, `uPass2`:215, `uAdmin`:217, `uSave`:219, `uDisable`:220, `uMsg`:222, `rPin`:229, `rWifiHold`:229, `rAllHold`:229, `rPass`:231, `rWifiBtn`:233, `rAllBtn`:234, `rMsg`:236, `error`:242
- IDs de `web/login.html`: `user`:10, `password`:12
- Funciones de `web/app.js`: `request`:56, `post`:74, `showToast`:84, `setMsg`:96, `selectTab`:105, `applyRole`:116, `buildScale`:133, `friendlyAt`:147, `friendlyDate`:161, `tzLabel`:166, `renderSta`:174, `renderAp`:187, `render`:204, `sourceLabel`:300, `relayTag`:310, `pulseText`:320, `renderRelays`:331, `renderInputs`:394, `renderPending`:425, `checkbox`:437, `nameField`:449, `select`:465, `hint`:478, `renderIo`:485, `updatePairForm`:587, `readTenths`:594, `readInt`:602, `pairParams`:610, `saveIo`:635, `sendDoor`:672, `reportCommand`:685, `queueAngle`:701, `buildDays`:716, `readDays`:732, `writeDays`:738, `renderHolidays`:742, `buildTypes`:771, `setPulseInputs`:784, `selectType`:792, `renderSettings`:807, `renderLed`:825, `updateLedForm`:835, `saveLed`:840, `settingsParams`:857, `saveSettings`:867, `saveSchedule`:877, `saveServo`:889, `addHoliday`:908, `syncTime`:921, `renderUser`:933, `saveUser`:942, `factoryReset`:970, `renderFirmware`:993, `updateFirmware`:1004, `signalLabel`:1031, `selectNetwork`:1036, `renderNetworks`:1044, `scanNetworks`:1070, `joinNetwork`:1105, `forgetNetwork`:1119, `poll`:1129
- Endpoints usados por el JS: `/api/door`, `/api/factory-reset`, `/api/firmware`, `/api/io`, `/api/led`, `/api/settings`, `/api/state`, `/api/time`, `/api/user`, `/api/wifi/connect`, `/api/wifi/forget`, `/api/wifi/networks`, `/api/wifi/scan`, `/logout`

## `include/secrets.h` (generado, no versionar)

Existe. Exporta (solo nombres): `secrets::kWifiSsid`, `secrets::kWifiPassword`, `secrets::kAdminPbkdf2Iterations`, `secrets::kAdminSalt`, `secrets::kAdminHash`, `secrets::kServerCertPem`, `secrets::kServerKeyPem`, y la marca `SERVO_SECRETS_FORMAT`.

