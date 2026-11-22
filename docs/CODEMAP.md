# CODEMAP — índice generado del proyecto

> **Generado por `tools/gen_codemap.py` en cada compilación. No editar a mano.**
> Contexto curado (arquitectura, reglas, recetas): `CLAUDE.md`.
> Huella de las fuentes: `6a4a5507ee8b`

## Módulos y archivos

| Módulo / archivo | Líneas (.h / .cpp) | Propósito |
|---|---|---|
| `src/AlarmInput` | 34 / 23 | Entrada digital de la alarma, con antirrebote por software (sin bloquear). |
| `src/DoorController` | 48 / 83 |  |
| `src/FactoryReset` | 64 / 128 | Restablecer valores de fábrica, en dos niveles: |
| `src/Scheduler` | 55 / 102 | Aplica el horario y la alarma. Se ejecuta en loop() sin bloquear. |
| `src/SecureWebServer` | 87 / 844 | Servidor web HTTPS (TLS) basado en el componente esp_https_server de ESP-IDF, |
| `src/ServoController` | 68 / 93 | Mueve un servo POSICIONAL (0..maxAngle grados) con el periférico LEDC del |
| `src/Settings` | 64 / 100 | Configuración editable desde la web y guardada en NVS (sobrevive a reinicios). |
| `src/StationManager` | 115 / 398 | Conexión del ESP32 como CLIENTE a otra red Wi-Fi (modo estación, STA), en |
| `src/StatusLed` | 38 / 29 | LED RGB direccionable de la placa (WS2812) que indica el estado del Wi-Fi. |
| `src/TimeKeeper` | 55 / 91 | Reloj del sistema. El ESP32 no tiene pila de reloj: al quitarle la |
| `src/WebAssets` | 984 / — | Páginas servidas desde flash. Sin JavaScript ni CSS "inline": la cabecera |
| `src/WebAuth` | 94 / 175 | Autenticación de un único administrador. |
| `src/WifiReport` | 55 / 211 | Informe del Wi-Fi por el monitor serie: un bloque con toda la información |
| `src/WifiSupervisor` | 76 / 182 | Crea y vigila el punto de acceso (AP) Wi-Fi propio del ESP32, sin bloquear el loop. |
| `src/main` | — / 255 | Control de apertura con servo (45/90/180/360°) — ESP32-S3 (4D Systems gen4-ESP32-S3 R8N16) |
| `tools/codemap_hook.py` | 15 |  |
| `tools/gen_codemap.py` | 423 | Genera docs/CODEMAP.md: índice del código para encontrar cosas rápido. |
| `tools/generate_secrets.py` | 224 | Genera include/secrets.h para el firmware del servo. |
| `platformio.ini` | 23 |  |

## Constantes de hardware y ajustes (`src/main.cpp`)

| Constante | Valor | Línea | Nota |
|---|---|---:|---|
| `kServoPin` | `9` | 52 |  |
| `kServoSpeedDegPerSec` | `120.0f` | 56 | El tipo de servo (45/90/180/360°) y sus pulsos se eligen en la web |
| `kAlarmPin` | `4` | 59 | Entrada de la alarma: ALTO = cerrar, BAJO = abrir (ver AlarmInput.h y README). |
| `kFactoryResetPin` | `5` | 63 | Valores de fábrica con este pin a GND: soltar entre 5 y 10 s = solo Wi-Fi; |
| `kFactoryResetWifiHoldMs` | `5000` | 64 |  |
| `kFactoryResetAllHoldMs` | `10000` | 65 |  |
| `kStatusLedPin` | `48` | 69 | LED RGB de la placa (WS2812) que indica el estado del Wi-Fi. En la mayoría de |
| `kStatusLedBrightnessPct` | `5` | 70 |  |
| `kLedTurquoise` | `{64, 224, 208}` | 71 | AP encendido |
| `kLedGreen` | `{0, 255, 0}` | 72 | AP apagado |
| `kApChannel` | `6` | 75 | Punto de acceso. El nombre y la clave están en secrets.h. |
| `kApMaxClients` | `2` | 76 | cuantos menos, menos superficie de ataque |
| `kApWpa3Only` | `false` | 77 | true = solo WPA3 (equipos antiguos no conectan) |
| `kApOffWhenStationConnected` | `true` | 81 | Con el ESP32 conectado a otra red, el AP se apaga (una red menos que atacar). |
| `kApOffDelayMs` | `60000` | 82 | margen para ver la nueva dirección en la web |
| `kApRestoreDelayMs` | `30000` | 83 | red caída este tiempo -> AP de nuevo |
| `kHostname` | `"servo-esp32"` | 87 | Nombre en la red: https://servo-esp32.local/ (mDNS). Debe coincidir con el |
| `kWebRetryInitialMs` | `2000` | 89 |  |
| `kWebRetryMaxMs` | `60000` | 90 |  |
| `kHeartbeatMs` | `60000` | 91 |  |

## Cableado (`src/main.cpp`)

- Instancias globales: `servo` (ServoController):94, `settings` (SettingsStore):95, `timeKeeper` (TimeKeeper):96, `alarmInput` (AlarmInput):97, `factoryReset` (FactoryReset):98, `statusLed` (StatusLed):99, `door` (DoorController):100, `scheduler` (Scheduler):101, `wifi` (WifiSupervisor):103, `station` (StationManager):106, `wifiReport` (WifiReport):107, `auth` (WebAuth):109, `web` (SecureWebServer):112
- `setup()` (línea 213), en orden: `Serial.begin()` → `Serial.println()` → `statusLed.begin()` → `settings.begin()` → `timeKeeper.setOffsetMinutes()` → `door.begin()` → `alarmInput.begin()` → `factoryReset.begin()` → `wifi.begin()` → `station.begin()` → `timeKeeper.begin()` → `MDNS.addService()` → `Serial.println()`
- `loop()` (línea 238), en orden: `servo.update()` → `scheduler.update()` → `station.update()` → `wifi.update()` → `serviceWebServer()` → `serviceStatusLed()` → `wifiReport.update()` → `serviceHeartbeat()` → `serviceConsole()` → `factoryReset.update()` → `delay()`

## Rutas HTTP (`src/SecureWebServer.cpp`)

| Método | Ruta | Handler | Línea |
|---|---|---|---:|
| GET | `/` | `handleRoot` | 482 |
| GET | `/login` | `handleLoginPage` | 487 |
| POST | `/login` | `handleLoginSubmit` | 492 |
| POST | `/logout` | `handleLogout` | 552 |
| GET | `/api/state` | `handleState` | 566 |
| POST | `/api/door` | `handleDoor` | 572 |
| GET | `/api/settings` | `handleSettingsGet` | 611 |
| POST | `/api/settings` | `handleSettingsPost` | 617 |
| POST | `/api/time` | `handleTime` | 686 |
| POST | `/api/factory-reset` | `handleFactoryReset` | 717 |
| GET | `/api/wifi/networks` | `handleWifiNetworks` | 763 |
| POST | `/api/wifi/scan` | `handleWifiScan` | 794 |
| POST | `/api/wifi/connect` | `handleWifiConnect` | 805 |
| POST | `/api/wifi/forget` | `handleWifiForget` | 826 |
| GET | `/style.css` | `handleStyle` | 834 |
| GET | `/app.js` | `handleScript` | 838 |

### Claves JSON de las respuestas

- `sendState` (línea 398): `csrf`, `clients`, `door`, `state`, `target`, `current`, `moving`, `ready`, `open`, `closed`, `max`, `last`, `source`, `at`, `clock`, `valid`, `now`, `tz`, `alarm`, `pin`, `high`, `always`, `reset`, `wifiHold`, `allHold`, `today`, `holiday`, `schedule`, `enabled`, `next`, `action`, `ap`, `offIn`, `host`, `sta`, `ssid`, `ip`, `rssi`, `error`
- `sendSettings` (línea 457): `servoRange`, `minPulse`, `maxPulse`, `open`, `closed`, `max`, `enabled`, `openTime`, `closeTime`, `days`, `alarmAlways`, `tz`, `maxHolidays`, `holidays`

## Espacios NVS (datos persistentes)

| Espacio | Definido en | Lo borra el restablecimiento |
|---|---|---|
| `servo-door` | `src/DoorController.cpp:4` | all |
| `servo-cfg` | `src/Settings.cpp:6` | all |
| `wifi-sta` | `src/StationManager.cpp:8` | wifi, all |

## Tipos y API pública (cabeceras)

- **`AlarmInput`** (class, `src/AlarmInput.h:14`)
  - 18: `explicit AlarmInput(uint8_t pin) : pin_(pin) {…}`
  - 20: `void begin();`
  - 21: `Edge update(uint32_t nowMs);`
  - 22: `bool high() const {…}`
  - 23: `uint8_t pin() const {…}`
- **`AlarmInput::Edge`** (enum, `src/AlarmInput.h:16`): None, Rose, Fell
- **`DoorState`** (enum, `src/DoorController.h:10`): Closed = 0, Open = 1, Manual = 2
- **`DoorController`** (class, `src/DoorController.h:17`)
  - 25: `DoorController(ServoController &servo, SettingsStore &settings);`
  - 27: `void begin(uint32_t nowMs);`
  - 28: `void open(const char *source);`
  - 29: `void close(const char *source);`
  - 30: `void manual(uint16_t angle, const char *source);`
  - 33: `void applySettings();`
  - 35: `DoorState state() const;`
  - 36: `Action lastAction() const;`
  - 37: `static const char *stateName(DoorState state);`
- **`DoorController::Action`** (struct, `src/DoorController.h:19`)
  - 20: `DoorState state;`
  - 21: `const char *source;`
  - 22: `time_t when;`
- **`FactoryReset`** (class, `src/FactoryReset.h:25`)
  - 29: `FactoryReset(uint8_t pin, uint32_t wifiHoldMs, uint32_t allHoldMs) : pin_(pin), wifiHoldMs_(wifiHoldMs), allHoldMs_(all…`
  - 32: `void begin();`
  - 33: `void request(Scope scope, const char *source);`
  - 34: `void update(uint32_t nowMs);`
  - 36: `uint8_t pin() const {…}`
  - 37: `uint32_t wifiHoldSeconds() const {…}`
  - 38: `uint32_t allHoldSeconds() const {…}`
  - 39: `static const char *scopeName(Scope scope);`
- **`FactoryReset::Scope`** (enum, `src/FactoryReset.h:27`): None = 0, Wifi = 1, All = 2
- **`Scheduler`** (class, `src/Scheduler.h:22`)
  - 30: `Scheduler(SettingsStore &settings, DoorController &door, TimeKeeper &clock, AlarmInput &alarm);`
  - 32: `void update(uint32_t nowMs);`
  - 33: `Next next() const;`
  - 34: `bool todayIsHoliday() const;`
- **`Scheduler::Next`** (struct, `src/Scheduler.h:24`)
  - 25: `bool valid;`
  - 26: `DoorState action;`
  - 27: `int64_t localMinute;`
- **`SecureWebServer`** (class, `src/SecureWebServer.h:31`)
  - 51: `SecureWebServer(const Services &services, const TlsMaterial &tls);`
  - 53: `bool start();`
  - 54: `bool running() const {…}`
- **`SecureWebServer::TlsMaterial`** (struct, `src/SecureWebServer.h:33`)
  - 34: `const char *certPem;`
  - 35: `const char *keyPem;`
- **`SecureWebServer::Services`** (struct, `src/SecureWebServer.h:38`)
  - 39: `ServoController &servo;`
  - 40: `DoorController &door;`
  - 41: `SettingsStore &settings;`
  - 42: `Scheduler &scheduler;`
  - 43: `TimeKeeper &clock;`
  - 44: `AlarmInput &alarm;`
  - 45: `WifiSupervisor &ap;`
  - 46: `StationManager &station;`
  - 47: `WebAuth &auth;`
  - 48: `FactoryReset &factoryReset;`
- **`ServoController`** (class, `src/ServoController.h:15`)
  - 28: `explicit ServoController(const Config &config);`
  - 31: `void setCalibration(const Calibration &calibration);`
  - 33: `bool begin(uint32_t nowMs, uint16_t initialAngle);`
  - 36: `void update(uint32_t nowMs);`
  - 38: `void setTarget(uint16_t angle);`
  - 39: `uint16_t targetAngle() const {…}`
  - 40: `uint16_t currentAngle() const {…}`
  - 41: `uint16_t maxAngle() const {…}`
  - 42: `bool moving() const {…}`
  - 43: `bool ready() const {…}`
- **`ServoController::Config`** (struct, `src/ServoController.h:17`)
  - 18: `uint8_t pin;`
  - 19: `float maxSpeedDegPerSec;`
- **`ServoController::Calibration`** (struct, `src/ServoController.h:22`)
  - 23: `uint16_t maxAngle;`
  - 24: `uint16_t minPulseUs;`
  - 25: `uint16_t maxPulseUs;`
- **`Settings`** (struct, `src/Settings.h:8`)
  - 9: `static constexpr size_t kMaxHolidays = 40;`
  - 10: `static constexpr uint16_t kMinPulseLimitUs = 500;`
  - 11: `static constexpr uint16_t kMaxPulseLimitUs = 2500;`
  - 14: `uint16_t servoRange = 360;`
  - 15: `uint16_t minPulseUs = 500;`
  - 16: `uint16_t maxPulseUs = 2500;`
  - 18: `uint16_t openAngle = 90;`
  - 19: `uint16_t closedAngle = 0;`
  - 21: `bool scheduleEnabled = false;`
  - 22: `uint16_t openMinute = 8 * 60;`
  - 23: `uint16_t closeMinute = 20 * 60;`
  - 24: `uint8_t days = 0b0111110;`
  - 28: `bool alarmOnNormalDays = false;`
  - 30: `int16_t tzOffsetMin = -180;`
  - 33: `uint8_t holidayCount = 0;`
  - 34: `uint32_t holidays[kMaxHolidays] = {…}`
  - 36: `bool isHoliday(uint32_t yyyymmdd) const;`
- **`SettingsStore`** (class, `src/Settings.h:48`)
  - 50: `void begin();`
  - 51: `Settings get() const;`
  - 52: `bool save(const Settings &settings);`
- **`StationManager`** (class, `src/StationManager.h:18`)
  - 20: `static constexpr size_t kMaxSsidLen = 32;`
  - 21: `static constexpr size_t kMinPasswordLen = 8;`
  - 22: `static constexpr size_t kMaxPasswordLen = 63;`
  - 23: `static constexpr size_t kMaxNetworks = 20;`
  - 44: `void begin(uint32_t nowMs);`
  - 45: `void update(uint32_t nowMs);`
  - 48: `bool requestScan(uint32_t nowMs);`
  - 49: `bool requestConnect(const char *ssid, const char *password);`
  - 50: `void requestForget();`
  - 51: `Status status() const;`
  - 52: `size_t copyNetworks(Network *out, size_t maxCount) const;`
  - 54: `static bool isSupportedAuth(wifi_auth_mode_t auth);`
  - 55: `static const char *authName(wifi_auth_mode_t auth);`
  - 56: `static const char *linkStateName(LinkState state);`
  - 57: `static const char *scanStateName(ScanState state);`
- **`StationManager::LinkState`** (enum, `src/StationManager.h:25`): Idle, Connecting, Connected, WaitingRetry
- **`StationManager::ScanState`** (enum, `src/StationManager.h:26`): Idle, Scanning, Done, Failed
- **`StationManager::Network`** (struct, `src/StationManager.h:28`)
  - 29: `char ssid[kMaxSsidLen + 1];`
  - 30: `int8_t rssi;`
  - 31: `uint8_t channel;`
  - 32: `wifi_auth_mode_t auth;`
- **`StationManager::Status`** (struct, `src/StationManager.h:35`)
  - 36: `LinkState link;`
  - 37: `ScanState scan;`
  - 38: `char ssid[kMaxSsidLen + 1];`
  - 39: `const char *error;`
  - 40: `uint32_t ip;`
  - 41: `int8_t rssi;`
- **`StatusLed`** (class, `src/StatusLed.h:10`)
  - 20: `StatusLed(uint8_t pin, uint8_t brightnessPercent) : pin_(pin), brightness_(brightnessPercent) {…}`
  - 22: `void begin();`
  - 23: `void show(const Color &color, Pattern pattern, uint32_t nowMs);`
- **`StatusLed::Color`** (struct, `src/StatusLed.h:12`)
  - 13: `uint8_t r, g, b;`
  - 14: `bool operator==(const Color &o) const {…}`
- **`StatusLed::Pattern`** (enum, `src/StatusLed.h:17`): Solid, SlowBlink
- **`TimeKeeper`** (class, `src/TimeKeeper.h:16`)
  - 29: `void begin();`
  - 30: `void setOffsetMinutes(int16_t offset) {…}`
  - 31: `int16_t offsetMinutes() const {…}`
  - 34: `bool submitBrowserTime(int64_t epochMs);`
  - 36: `bool valid() const;`
  - 37: `Source source() const {…}`
  - 38: `LocalTime now() const;`
  - 40: `static LocalTime fromLocalEpoch(int64_t localEpoch);`
  - 41: `static void format(const LocalTime &time, char *out, size_t size);`
  - 42: `static const char *sourceName(Source source);`
- **`TimeKeeper::Source`** (enum, `src/TimeKeeper.h:18`): None, Retained, Browser, Ntp
- **`TimeKeeper::LocalTime`** (struct, `src/TimeKeeper.h:20`)
  - 21: `bool valid;`
  - 22: `int64_t localEpoch;`
  - 23: `int year, month, day, hour, minute, second;`
  - 24: `int weekday;`
  - 25: `uint32_t ymd;`
  - 26: `uint16_t minuteOfDay;`
- **`WebAuth`** (class, `src/WebAuth.h:19`)
  - 21: `static constexpr size_t kTokenHexLen = 64;`
  - 22: `static constexpr uint32_t kSessionIdleTimeoutMs = 15UL * 60UL * 1000UL;`
  - 23: `static constexpr uint32_t kSessionMaxLifetimeMs = 12UL * 60UL * 60UL * 1000UL;`
  - 34: `explicit WebAuth(const Credentials &credentials);`
  - 38: `LoginResult login(const char *password, uint32_t clientIp, uint32_t nowMs, char *sessionIdOut, uint32_t &retryAfterSecO…`
  - 43: `LoginResult reauthenticate(const char *password, uint32_t clientIp, uint32_t nowMs, uint32_t &retryAfterSecOut);`
  - 47: `bool validateSession(const char *sessionId, uint32_t clientIp, uint32_t nowMs);`
  - 48: `bool validateCsrf(const char *token) const;`
  - 49: `const char *csrfToken() const {…}`
  - 50: `void logout();`
- **`WebAuth::LoginResult`** (enum, `src/WebAuth.h:25`): Ok, WrongPassword, LockedOut
- **`WebAuth::Credentials`** (struct, `src/WebAuth.h:27`)
  - 28: `const uint8_t *salt;`
  - 29: `size_t saltLen;`
  - 30: `const uint8_t *hash;`
  - 31: `uint32_t iterations;`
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

- `src/AlarmInput.cpp`: begin:3, update:11
- `src/DoorController.cpp`: stateName:12, begin:21, set:40, open:57, close:59, manual:63, applySettings:67, state:75, lastAction:80
- `src/FactoryReset.cpp`: scopeName:26, begin:35, request:44, readPin:53, update:104, perform:119
  - auxiliares: clearNamespace:17
- `src/main.cpp`: —
  - auxiliares: stationConnected:123, serviceWebServer:130, serviceStatusLed:148, serviceHeartbeat:159, printSummary:172, serviceConsole:205, setup:213, loop:238
- `src/Scheduler.cpp`: update:11, handleAlarm:43, runMinute:59, computeNext:74, next:94, todayIsHoliday:99
- `src/SecureWebServer.cpp`: self:317, start:321, authenticated:376, authorizeMutation:383, sendState:398, sendSettings:457, handleRoot:482, handleLoginPage:487, handleLoginSubmit:492, handleLogout:552, handleState:566, handleDoor:572, handleSettingsGet:611, handleSettingsPost:617, handleTime:686, handleFactoryReset:717, handleWifiNetworks:763, handleWifiScan:794, handleWifiConnect:805, handleWifiForget:826, handleStyle:834, handleScript:838, handleNotFound:842
  - auxiliares: setSecurityHeaders:22, sendText:43, sendJsonError:50, redirect:56, readHeader:64, headerPresent:70, isSameOriginRequest:77, hasFormContentType:92, clientIp:101, readBody:120, readFormBody:136, hexValue:154, urlDecodeInPlace:162, parseUnsigned:186, parseSigned:199, parseClock:210, parseDate:221, parseDateList:235, parseFlag:250, formField:257, jsonEscape:265, sendLoginPage:288, formatUtc:303
- `src/ServoController.cpp`: setCalibration:7, begin:16, attachPwm:25, setTarget:40, update:42, writeAngle:81
- `src/Settings.cpp`: isHoliday:11, begin:71, get:89, save:94
  - auxiliares: isValidDate:15, isSupportedServoRange:26, typicalServoPulses:30, normalizeSettings:41
- `src/StationManager.cpp`: isSupportedAuth:33, authName:47, linkStateName:61, scanStateName:71, wipe:81, requestScan:85, requestConnect:96, requestForget:111, status:118, copyNetworks:123, begin:132, update:156, setLink:183, handleRequests:185, startScan:235, serviceScan:258, startAttempt:306, scheduleRetry:313, attemptFailed:319, saveCredentials:344, serviceLink:350
  - auxiliares: reasonText:12
- `src/StatusLed.cpp`: begin:3, show:7, write:21
- `src/TimeKeeper.cpp`: begin:8, onNtpSync:20, submitBrowserTime:29, valid:42, now:44, fromLocalEpoch:54, format:74, sourceName:83
- `src/WebAuth.cpp`: randomToken:18, verifyPassword:32, recordFor:48, shortestLockMs:72, remainingLockMs:81, login:87, reauthenticate:105, checkPassword:110, validateSession:154, validateCsrf:167, logout:172
  - auxiliares: constantTimeEquals:8
- `src/WifiReport.cpp`: take:51, update:65, describeChanges:95, print:127, printAccessPoint:155, printStation:192
  - auxiliares: apStateText:10, staStateText:19, currentChannel:29, ipText:35, append:38
- `src/WifiSupervisor.cpp`: begin:10, registerEvents:26, apRadioOn:47, startAccessPoint:51, stopAccessPoint:93, scheduleRetry:104, update:112

## Etiquetas de log del monitor serie

- `[alarma]`: AlarmInput.cpp, Scheduler.cpp
- `[auth]`: SecureWebServer.cpp, WebAuth.cpp
- `[cfg]`: SecureWebServer.cpp, Settings.cpp
- `[estado]`: main.cpp
- `[hora]`: SecureWebServer.cpp, TimeKeeper.cpp
- `[horario]`: Scheduler.cpp
- `[mdns]`: main.cpp
- `[puerta]`: DoorController.cpp
- `[reset]`: FactoryReset.cpp
- `[servo]`: DoorController.cpp, ServoController.cpp
- `[sta]`: StationManager.cpp
- `[web]`: SecureWebServer.cpp, main.cpp
- `[wifi]`: WifiSupervisor.cpp

## Web (`src/WebAssets.h`)

- Bloques: `kStyleCss`:10, `kLoginHead`:172, `kLoginTail`:183, `kAppHtml`:187, `kAppJs`:336
- IDs del HTML: `password`:180, `dot`:193, `link`:193, `tabControl`:197, `tabSchedule`:198, `tabSettings`:199, `apBanner`:201, `paneControl`:203, `gTrack`:206, `gArc`:207, `gTicks`:208, `gClosed`:209, `gOpen`:210, `gNeedle`:211, `stateLabel`:214, `angleNow`:215, `angleTarget`:215, `legOpen`:216, `legClosed`:217, `btnOpen`:221, `btnClose`:222, `iClock`:227, `iNext`:228, `iAlarmPin`:229, `iAlarm`:229, `iToday`:230, `iLast`:231, `angleValue`:237, `angle`:238, `scale`:239, `paneSchedule`:243, `sEnabled`:246, `sOpen`:248, `sClose`:249, `sDays`:252, `hDate`:258, `hAdd`:259, `hList`:260, `hAlarmPin`:265, `sAlarmAlways`:266, `saveSchedule`:269, `scheduleMsg`:270, `paneSettings`:273, `sTypeLabel`:276, `sType`:277, `sTypeHint`:278, `aOpen`:280, `aOpenUse`:281, `aClosed`:282, `aClosedUse`:283, `pMin`:286, `pMax`:287, `pReset`:288, `saveServo`:290, `servoMsg`:291, `clockInfo`:296, `syncTime`:297, `staStatus`:302, `apStatus`:303, `scan`:304, `nets`:305, `joinForm`:306, `joinSsid`:307, `joinPass`:309, `forget`:312, `rPin`:319, `rWifiHold`:319, `rAllHold`:319, `rPass`:321, `rWifiBtn`:323, `rAllBtn`:324, `rMsg`:326, `logout`:329, `error`:332
- Funciones JS: `request`:374, `post`:392, `showError`:401, `setMsg`:409, `selectTab`:417, `polar`:427, `buildGaugeScale`:436, `placeMark`:463, `renderGauge`:469, `friendlyAt`:481, `friendlyDate`:495, `tzLabel`:500, `renderSta`:508, `renderAp`:521, `render`:538, `sendDoor`:605, `queueAngle`:616, `buildDays`:630, `readDays`:642, `renderHolidays`:648, `buildTypes`:677, `setPulseInputs`:690, `selectType`:698, `renderSettings`:713, `settingsParams`:730, `saveSettings`:740, `saveSchedule`:750, `saveServo`:761, `addHoliday`:780, `syncTime`:793, `factoryReset`:806, `signalLabel`:826, `selectNetwork`:831, `renderNetworks`:839, `scanNetworks`:865, `joinNetwork`:900, `forgetNetwork`:914, `poll`:924
- Endpoints usados por el JS: `/api/door`, `/api/factory-reset`, `/api/settings`, `/api/state`, `/api/time`, `/api/wifi/connect`, `/api/wifi/forget`, `/api/wifi/networks`, `/api/wifi/scan`, `/logout`

## `include/secrets.h` (generado, no versionar)

Existe. Exporta (solo nombres): `secrets::kWifiSsid`, `secrets::kWifiPassword`, `secrets::kAdminPbkdf2Iterations`, `secrets::kAdminSalt`, `secrets::kAdminHash`, `secrets::kServerCertPem`, `secrets::kServerKeyPem`, y la marca `SERVO_SECRETS_FORMAT`.

