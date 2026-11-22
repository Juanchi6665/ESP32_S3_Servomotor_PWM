# ServoGate (proyecto "ESP32_S3_Servomotor_PWM") — contexto para Claude

Firmware ESP32-S3 que abre/cierra con un servo desde una web HTTPS, con horario,
fechas anuladas, par de relés opuestos, sensor de cierre, 3 entradas digitales, AP propio +
Wi-Fi cliente y valores de fábrica.

## Cómo usar este contexto (léelo primero)

1. **`docs/CODEMAP.md`** = índice GENERADO (módulos, API pública con nº de línea,
   rutas HTTP, claves JSON, espacios NVS, pines/constantes, cableado de `main.cpp`,
   etiquetas de log, IDs y funciones JS). Consúltalo antes de buscar con grep.
   Se regenera solo en cada `pio run` (`tools/codemap_hook.py`); a mano:
   `python tools/gen_codemap.py` (`--check` dice si está desactualizado).
2. **Este archivo** = lo que el código no dice: arquitectura, hilos, invariantes,
   recetas, lecciones y decisiones del usuario.
3. **Mantenimiento (obligatorio en cada cambio):** compilar (regenera CODEMAP) y
   actualizar aquí las secciones afectadas: arquitectura, invariantes, recetas,
   decisiones. Cada bug real nuevo → una línea en *Lecciones*. Si el generador no
   capta algo útil, mejora `tools/gen_codemap.py` en lugar de documentarlo a mano.

## Entorno y comandos

- Placa física: **ESP32-S3 HW-678** (clon DevKitC-1, módulo N16R8, 3,3 V). Definición
  PlatformIO `4d_systems_esp32s3_gen4_r8n16` (qio_opi, 16 MB: encaja con el módulo).
  Consola USB nativa HWCDC. **Mapa de pines: `docs/PINOUT.md` — leerlo SIEMPRE antes de
  asignar o cambiar un GPIO.**
  Plataforma fijada pioarduino `55.03.31` = Arduino-ESP32 **3.3.0** + ESP-IDF **5.5**.
- Compilar (desde la carpeta del proyecto):
  `~/.platformio/penv/Scripts/pio.exe run -e 4d_systems_esp32s3_gen4_r8n16`
- **Nunca grabar la placa (`-t upload`) sin permiso explícito**: lo hace el usuario.
- Python: solo el de PlatformIO (`~/.platformio/penv/Scripts/python.exe`, trae
  `cryptography`). No hay Python del sistema ni Node (el JS no se puede ejecutar:
  revisar a mano; `build_web.py` solo comprueba las reglas de seguridad).
- Pre-scripts en cada compilación: `tools/web_assets_hook.py` (genera
  `src/WebAssets.h` desde `web/` con gzip; **falla** si se rompe la CSP o se usa
  innerHTML) y `tools/codemap_hook.py`. **La web se edita en `web/`, nunca en
  `WebAssets.h`.** A mano: `python tools/build_web.py [--check]`.
- Pruebas en el PC: `~/.platformio/penv/Scripts/pio.exe test -e native` (Unity,
  `test/test_*/`). Compila solo el código puro listado en `build_src_filter` de
  `[env:native]`; gcc de MSYS2 (`C:/msys64/mingw64/bin`, lo añade `native_gcc_hook.py`).
  `default_envs` = la placa, así `pio run` sin `-e` no compila las pruebas.
- OTA firmada: `tools/sign_firmware.py init` (lo ejecuta el USUARIO: crea
  `keys/ota_signing_key.pem` privada y `include/ota_key.h` pública, ambas gitignored;
  **nunca leer, copiar ni regenerar la clave privada**) y `post:tools/ota_sign_hook.py`
  genera `firmware.sgota` tras cada compilación si hay clave. Sin `ota_key.h` el
  firmware compila con la OTA desactivada (la ruta responde 501).
- Secretos: `tools/generate_secrets.py [--force] [--ip X] [--hostname servo-esp32] [--days 820]`.
  Sin TTY lee de stdin 4 líneas: SSID del AP, clave del AP, contraseña admin ×2.
  Escribe `include/secrets.h` (gitignored, marca `SERVO_SECRETS_FORMAT`) y
  `certs/servo-esp32.crt`. **Nunca copiar valores de secrets.h a ningún archivo.**
- Fuentes del core para consultar APIs:
  `~/.platformio/packages/framework-arduinoespressif32@src-6cb0a29b74dc1d1bc6e83adba584d1d5`
  (la carpeta sin sufijo es el core 2.0.17 de otro proyecto: no sirve) y
  `~/.platformio/packages/framework-arduinoespressif32-libs/esp32s3` (cabeceras y sdkconfig de IDF).
- Repositorio git (rama `main`). El usuario habla español; proyecto de aprendizaje:
  explicar los conceptos nuevos.

## Arquitectura

```
loop() → App::update [tarea Arduino]          tarea HTTPS (esp_https_server, 1 tarea)
  servo.update ─ rampa PWM LEDC               SecureWebServer handlers
  closeSensor/inputs.update ─ GPIO5 / 4,6,7      ├─ WebAuth (sesión, CSRF, PBKDF2, bloqueos)
  scheduler.update ─ horario                    ├─ ActuatorBank / DoorController / SettingsStore
       └→ ActuatorBank → servo / relé 1 / relé 2 (respeta "habilitado")
  station.update ─ escaneo/conexión STA         ├─ StationManager.request*() (solo encola)
  wifi.update(staConectada, staConfigurada)     ├─ TimeKeeper.submitBrowserTime
  web.update (arranque + reintentos)            ├─ FactoryReset.request()
  statusLed / wifiReport / heartbeat / consola  └─ FirmwareUpdater start/write/finish
  factoryReset.update ─ pin GPIO13 + borrado
  firmware.update ─ confirma OTA a prueba / reinicio pendiente
Tarea de eventos Wi-Fi: callbacks de WifiSupervisor/StationManager (solo atómicos + log)
Tarea de red: callback SNTP de TimeKeeper (solo atómicos)
```

- **Composición:** `main.cpp` solo tiene constantes de hardware y arma un `App::Config`
  (inicializadores designados, en el orden de los campos). `App` es dueña de todos
  los módulos (miembros en orden de dependencias; cada uno recibe referencias en su
  constructor) y los arranca/actualiza. Patrón común: `begin()` + `update(nowMs)`
  no bloqueante. Entradas digitales: `DebouncedInput` (lo usan InputManager y FactoryReset).
- **Actuadores:** interfaz `Actuator` (open/close/state/ready/applySettings) con dos
  implementaciones que reciben órdenes (`kCommandableCount = 2`, índice = ActuatorId):
  `DoorController` (servo) y `RelayPair` (relé 1 + relé 2 SIEMPRE opuestos: abrir =
  relé 1 activado, cerrar = relé 2 activado; al cambiar suelta primero y activa después;
  estado en NVS "relays"/"pair"; deshabilitado = los dos sueltos). `ActuatorId::Relay2`
  solo existe para nombre y nivel activo: no recibe órdenes (`NotCommandable`).
  TODA orden (horario, entradas, web) pasa por `ActuatorBank`, único sitio que aplica
  "deshabilitado = ignora" y el **enclavamiento de cierre**: con `closeSensorEnabled` y el
  `CloseSensor` (GPIO5, activado = BAJO) no activado, cerrar devuelve `Pending` y queda en
  `CloseInterlock` (puro); `ActuatorBank::update()` (loop) lo ejecuta al activarse el
  sensor; abrir lo cancela. No se persiste. La posición manual del servo no se bloquea.
  Antes de todo eso, abrir lo abierto o cerrar lo cerrado devuelve `AlreadyOpen`/`AlreadyClosed`
  (sin efecto ni pendiente; servo en Manual no cuenta). `/api/door` devuelve `command[]`
  con el resultado de cada actuador y la web lo muestra (aviso naranja `showInfo`).
  `InputManager`: 3 `DebouncedInput`; en cada flanco aplica `input_rules` (puro) a cada
  asociación entrada→(servo, par de relés).
- **Web:** `SecureWebServer` = TLS + router + login/logout + estáticos. La API está en
  controladores (`PanelApi`, `SettingsApi`, `IoApi`, `WifiApi`, `SystemApi`) que registran sus
  rutas en el constructor de `App`.
- **Código puro (sin Arduino/IDF, probado en el PC):** `FormParser`, `JsonWriter`,
  `Settings` (struct + validación; el NVS está en `SettingsStore`), `SettingsMigration`,
  `LocalTime` (calendario propio, sin gmtime), `ScheduleRules` (qué toca en un minuto y
  próxima acción; `Scheduler` solo lo aplica), `InputRules` (orden de cada flanco,
  "solo fechas anuladas"), `Actuator.h` y `DoorState.h`. Mantenerlos sin
  `Arduino.h`: si una regla nueva se puede expresar como función pura, va aquí con su test.
- **OTA:** `FirmwareUpdater` escribe el `.sgota` en la partición libre
  (`OTA_WITH_SEQUENTIAL_WRITES`), SHA-256 al vuelo y firma ECDSA con la clave de
  `ota_key.h`; solo entonces `esp_ota_set_boot_partition`. `verifyRollbackLater()`
  (extern "C") = true: el core ya no confirma solo; `update()` confirma tras 60 s con
  la web en marcha, o fuerza la vuelta atrás a los 5 min si no está sano.
- **Hilos:** la web corre en otra tarea. Regla: lo compartido es `std::atomic` o va
  bajo `std::mutex` (SettingsStore, DoorController, StationManager, Scheduler,
  ServoController: calibración + objetivo juntos, RelayPair, ActuatorBank: cierres
  pendientes). Orden de bloqueo: banco → puerta → servo; banco → relés → settings.
  WebAuth no es thread-safe a propósito: solo lo usa la tarea HTTPS.
  StationManager: la web solo deja peticiones; la radio se toca solo en `update()`.
- **Hora:** sistema en UTC; hora local = UTC + `tzOffsetMin` desglosada con
  `LocalTime::fromLocalEpoch` (no se usa `TZ`/`setenv`, no es seguro entre tareas).
  Prioridad NTP > navegador (6 h).
- **Persistencia:** ver tabla NVS en CODEMAP. `Settings` se guarda como blob con
  `kSettingsFormatVersion` (hoy 5: días de apertura y de cierre separados). Cambiar
  el struct exige subir la versión (un `static_assert` en `SettingsMigration.cpp`, que
  compila también en los tests, lo vigila contra la copia congelada `SettingsV5`) y
  `migrate()` convierte lo guardado (v2→v4: la alarma pasa a Entrada 1 → Servo → Cerrar
  con vuelta; v3→v4: se descarta la entrada de GPIO5, las de GPIO6/7 pasan a 2/3 y se
  descartan las asociaciones al relé 2; sensor deshabilitado; v2..v4→v5: openDays =
  days y closeDays = days, o el día siguiente si el horario era nocturno). Sin migración (p. ej.
  desde v1) vuelve a valores por defecto: avisar.
- **Logs:** `src/Log.h` → `LOGE/LOGW/LOGI/LOGD("tag", "formato", ...)` (sin `\n`;
  nivel con `-DSERVO_LOG_LEVEL`, por defecto 3 = info). Los bloques de informe
  (WifiReport, resumen y latido de App) usan `Serial` directamente.
- **Arranque:** `door.begin` coloca el servo en el último estado guardado
  (abierto/cerrado) con la calibración guardada; AP siempre arranca; STA si hay red.
- **Monitor serie:** `WifiReport` imprime un bloque con todo el Wi-Fi a los 3 s del
  arranque, al abrir el monitor (`App::serviceConsole` → `printSummary`) y en cada cambio
  (muestreo 0,5 s, espera 1 s de estabilidad; el RSSI no cuenta como cambio). Si
  añades un dato de Wi-Fi que deba avisar al cambiar, añádelo a `WifiReport::Snapshot`
  (comparación + `describeChanges`). Nunca imprimir claves.
- **AP:** se apaga 60 s después de conectar la STA; vuelve si la STA cae 30 s o no
  hay red guardada. Web accesible por `https://servo-esp32.local/` (mDNS).

## Invariantes de seguridad (no romper)

- Solo HTTPS, sin puerto 80. Certificado ECDSA P-256; SAN = `servo-esp32`,
  `servo-esp32.local`, `192.168.4.1`. Validez total ≤ 825 días (Apple).
- Router (`HttpRoute.h`): cada ruta declara `Access`. Toda ruta `/api` GET es
  `Session` y toda POST `/api` es `Mutation` (`SecureWebServer::handle` comprueba
  sesión + Origin/Sec-Fetch-Site + `X-CSRF-Token` + tipo + tamaño del cuerpo y lo
  borra al terminar). Nunca registrar una POST de la API como `Public`. Acciones
  destructivas: además `WebAuth::reauthenticate` (contraseña). Errores de
  reautenticación → 403, no 401 (el JS redirige al login con 401).
- `Activity::Background` para lo que la web hace sola (sondeos, hora): no renueva
  la inactividad de la sesión.
- Cuerpos con tamaño máximo (`Route::maxBody`, ≤ `kMaxBodyBytes`) y cada campo
  validado con su formato exacto (`form::parseUnsigned`, `parseClock`, `parseDate`…).
  Nunca `atoi`. Los búferes de `formField` deben admitir el valor CODIFICADO (×3).
- JSON siempre con `JsonWriter` (escapa todo texto: SSID ajenos). En el JS, datos
  siempre con `textContent`, nunca `innerHTML`.
- CSP estricta: nada de `<script>`/`<style>`/`style=""`/`on*=` inline en `web/*.html`
  (lo comprueba `tools/build_web.py` y la compilación falla).
- `Referrer-Policy: same-origin` (con `no-referrer` el login se rompe, ver Lecciones).
- Contraseña admin solo como PBKDF2 en `secrets.h`; buffers con secretos se borran
  con `mbedtls_platform_zeroize`. El restablecimiento de fábrica no toca
  `secrets.h` (contraseña/AP/certificado).
- Pines de entrada con pull-up y lógica "falla segura": alarma cortada = cerrado;
  reset ignorado si el pin está a GND al arrancar.
- OTA: solo se arranca firmware cuya firma ECDSA verifica con `ota_key.h` (nunca
  añadir un modo "sin firma"); la subida exige además sesión + CSRF + contraseña
  (`X-Confirm-Password`). Las claves (`keys/`, `include/ota_key.h`) no se suben a git.

## Recetas

- **Campo nuevo en Settings:** subir `kFormatVersion` → `Settings.h` (campo + valor
  por defecto) → revisar `fromV2` en `SettingsMigration.cpp` (y, antes del cambio
  SIGUIENTE, congelar la struct vigente como `SettingsV3` + su `case`) → validar
  en `normalizeSettings` → `SettingsApi::sendSettings` (JSON) → `SettingsApi::postSettings`
  (campo obligatorio, parseo estricto) → JS: `renderSettings`, `settingsParams` y el
  formulario → README.
- **Ruta nueva:** método `esp_err_t metodo(http::Request &)` en el controlador que
  corresponda (`*Api`) y `server.addRoute({uri, HTTP_x, Access::…, Activity::…,
  maxBody, this, &http::bind<Clase, &Clase::metodo>})` en su `registerRoutes`
  (`kMaxRoutes = 24`, en uso: ver CODEMAP). El handler lee campos de `request.body`
  con `http::formField` + `form::parse*` y responde con `HttpJsonWriter` /
  `sendJsonError` → JS con `post()` → comentario de rutas del controlador.
- **Dato nuevo en /api/state:** en `PanelApi::sendState` o en el `writeStatus` del
  controlador dueño del dato (IoApi, WifiApi, SystemApi) → JS `render()`.
- **Campo nuevo de E/S (actuador o entrada):** `Settings.h` (struct + versión +
  migración) → `IoApi::sendIo` y `IoApi::postIo` (claves `a<N>…`/`i<N>…`; el cuerpo de
  `/api/io` va cerca de 1 KB: medir antes de añadir texto) → JS `renderIo`/`saveIo`.
- **Módulo nuevo:** miembro en `App.h` (después de sus dependencias), construirlo en
  la lista de `App::App`, `begin()`/`update()` en `App::begin`/`App::update`; si
  necesita ajustes de hardware, campo en `App::Config` y valor en `main.cpp`.
- **Módulo nuevo con NVS:** `static constexpr char kNvsNamespace[]` público en su
  clase y añadirlo (la constante, no el texto) a la lista que corresponda en
  `FactoryReset.cpp` (CODEMAP marca "**NO**" si falta).
- **Pin nuevo o cambio de pin:** leer **`docs/PINOUT.md`** (mapa físico J1/J3, pines
  prohibidos, criterios) → elegir un GPIO seguro y libre → `constexpr` en `main.cpp` (+
  campo en `App::Config` si es nuevo) y añadirlo a `kUsedPins` → actualizar la tabla de
  `docs/PINOUT.md` y *Conexiones* del README. `src/BoardPins.h` + `static_assert` en
  `main.cpp` rechazan pines no recomendados o repetidos. Usados: 4/6/7 (entradas),
  5 (sensor de cierre), 17/18 (par de relés), 14 (servo), 13 (reset), 48 (LED integrado;
  alternativa 38).
  Reservados: 8/9 (I2C para un futuro DS3231). Todo el cableado en J1.
- **Actuador nuevo:** clase que herede de `Actuator` → subir `kActuatorCount` (cambia
  `Settings`: nueva versión + migración) → miembro en `App` y en el constructor de
  `ActuatorBank` → `idName` → NVS en `FactoryReset` si guarda estado → web.
- **Cambiar hostname/IP del AP:** `kHostname`/`kApIp` + regenerar secretos con el
  mismo `--hostname`/`--ip` (el certificado debe coincidir).
- **Lógica pura nueva / prueba nueva:** archivo sin `Arduino.h` → añadirlo a
  `build_src_filter` de `[env:native]` → `test/test_<tema>/test_main.cpp` con Unity
  (`setUp`/`tearDown` vacíos, `main` con `RUN_TEST`) → `pio test -e native`.
  Valores de referencia (fechas, minutos) calculados aparte (p. ej. Python), no con
  el mismo código que se prueba.
- **Regla de horario nueva:** en `ScheduleRules` (`actionAt` + `nextAction`, siempre
  las dos coherentes) + casos en `test/test_schedule`.

## Lecciones (bugs reales ya resueltos)

- HWCDC descarta lo escrito si el monitor no está abierto → resumen al conectar (`serviceConsole`).
- Core 3.x: `digitalWrite` antes de `pinMode` NO escribe (solo da error de periman) → para fijar
  el nivel de reposo de una salida antes de habilitarla, `gpio_set_level` y después `pinMode`.
- `Referrer-Policy: no-referrer` hace que el navegador envíe `Origin: null` en formularios → login 403.
- iOS rechaza sin opción certificados > 825 días contados desde `not_before`.
- El escaneo Wi-Fi saca la radio del canal del AP → timeouts en la web: 120 ms/canal y JS tolerante.
- `WiFi.disconnect()` bloquea hasta 100 ms → `disconnectAsync()`.
- `Preferences::getString` de una clave inexistente imprime error → `isKey()` antes.
- `display:grid/flex` anula el atributo `hidden` → regla global `[hidden]{display:none!important}`.
- `secrets.h` vacío compilaba con errores confusos → comprobación de `SERVO_SECRETS_FORMAT`.
- "Upload Filesystem Image" falla (mklittlefs roto) y no hace falta: no hay sistema de archivos.
- Pasar de v1 a v2 de Settings borró la configuración del usuario (esperado, pero hay que avisar).
- `WiFi.softAPdisconnect()` llama a `AP.clear()`: reconfigura el AP en marcha SIN clave antes de
  apagarlo (red abierta un instante) → apagar con `WiFi.enableAP(false)`.
- Reconfigurar el AP en marcha (`softAP` + otro `esp_wifi_set_config`) genera `AP_STOP` tardíos;
  usarlos para detectar caídas reiniciaba el AP en bucle → config del AP en UNA llamada y
  salud por sondeo de `WiFi.getMode()`.
- Limitación conocida: `WiFi.mode(WIFI_AP_STA)` arranca el AP con la config por defecto del
  driver (abierta) unos milisegundos antes de `startAccessPoint()`.
- El sondeo de `/api/state` (1,5 s) y el envío automático de `/api/time` (10 min) renovaban la
  inactividad: la sesión nunca caducaba con la pestaña abierta → `Activity::Background` no la renueva.
- `kMaxLoginBody` de 256 no cabía una contraseña de 128 símbolos codificada (`%XX` = ×3) → 512.
- Horario nocturno (cierre < apertura) con un solo juego de días: el fin de semana quedaba
  abierto → se resolvió primero con "el cierre pertenece al día de la apertura" y después (v5)
  con días de apertura y de cierre independientes (`openDays`/`closeDays`).
- `URLSearchParams` codifica la coma como `%2C`: el búfer de 11 B/fecha no cabía con
  más de ~34 fechas anuladas y guardar fallaba ("holidays") → 13 B/fecha (`kEncodedDatesSize`).
- El core Arduino confirma un firmware OTA "a prueba" antes de `setup()` (`initArduino`), lo que
  anula la vuelta atrás → `extern "C" bool verifyRollbackLater() { return true; }` y confirmar en
  `FirmwareUpdater::update`. Consecuencia: en el primer minuto tras una OTA, cualquier reinicio
  (incluido valores de fábrica) vuelve a la versión anterior.

## Decisiones del usuario

- AP «Servo» WPA2/WPA3 + PMF, máx. 2 clientes, IP fija 192.168.4.1; se apaga al estar en otra red.
- Servo seleccionable 45/90/180/360° (por defecto 360°, 500–2500 µs; 45/90 → 1000–2000 µs).
- Abrir/cerrar a ángulos configurables; horario con días; fechas anuladas = sin
  apertura automática (el cierre programado sí).
- Servo y par de relés con nombre, habilitado y "lo controla el horario". Los relés
  trabajan juntos y siempre opuestos (cerrar = relé 1 abierto/suelto + relé 2 activado);
  el relé 2 es esclavo (solo nombre y "activo en BAJO"). 3 entradas (GPIO4/6/7) con
  nombre y "solo fechas anuladas"; cada una se asocia al servo y/o a los relés con
  Abrir/Cerrar y "con vuelta" o "solo ALTO". Solo actúan por flanco. La antigua alarma
  = Entrada 1 → Servo → Cerrar con vuelta. Web: botones del servo, de los relés y
  generales (todos los habilitados).
- Sensor de cierre en GPIO5 (no configurable, solo habilitar/deshabilitar; viene
  deshabilitado): activado = BAJO. Con él habilitado, el servo y los relés solo cierran
  con el sensor activado; si no, el cierre queda PENDIENTE con aviso y se ejecuta al
  activarse; abrir lo cancela. Deshabilitado = cierra sin condición.
- Horario: días de apertura y días de cierre elegidos por separado (p. ej. cerrar todos
  los días y abrir solo L–V). Un cierre de madrugada se marca en el día en que ocurre.
- Hora por NTP o desde el navegador; zona horaria del navegador.
- Valores de fábrica GPIO13: soltar a 5–10 s = solo Wi-Fi; 10 s = todo. Web: dos
  botones (Wi-Fi / Todo) con contraseña.
- LED RGB (5 % brillo): AP encendido = turquesa (parpadeo lento sin clientes, fijo
  con clientes); AP apagado = verde (parpadeo lento sin la otra red, fijo conectado).
  La definición de placa del core no declara LED: el pin 48 es una suposición.
- Monitor serie: toda la info del Wi-Fi al iniciar y en cada cambio.
- Estética negro/naranja, marca "ServoGate" en la web; el usuario añadió el log
  de arranque "Iniciando ServoMatic" en `setup()` (respetarlo).
- Actualización por la web: contraseña + firma ECDSA + vuelta atrás automática
  (elegido frente a "solo contraseña"). La clave la genera el usuario.

## Límites conocidos

- El JS no se ejecuta en ninguna prueba (solo se comprueban reglas de seguridad).
- `FirmwareUpdater`, el router y los controladores HTTP no tienen pruebas en el PC
  (dependen de ESP-IDF): se verifican compilando y en la placa.
- Sin protección anti-downgrade: un `.sgota` antiguo pero firmado se puede instalar.
- La caché de CSS/JS (URL versionada, 1 año) no actúa en Chrome mientras el
  certificado no sea de confianza (Chrome no guarda en caché sitios con error de certificado).
- El generador de CODEMAP no detecta constructores en `.cpp` (sí en las cabeceras).
