# ServoGate (proyecto "ESP32_S3_Servomotor_PWM") — contexto para Claude

Firmware ESP32-S3 que abre/cierra con un servo desde una web HTTPS, con horario,
fechas anuladas, alarma por GPIO, AP propio + Wi-Fi cliente y valores de fábrica.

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

- Placa `4d_systems_esp32s3_gen4_r8n16` (8 MB PSRAM, consola USB nativa HWCDC).
  Plataforma fijada pioarduino `55.03.31` = Arduino-ESP32 **3.3.0** + ESP-IDF **5.5**.
- Compilar (desde la carpeta del proyecto):
  `~/.platformio/penv/Scripts/pio.exe run -e 4d_systems_esp32s3_gen4_r8n16`
- **Nunca grabar la placa (`-t upload`) sin permiso explícito**: lo hace el usuario.
- Python: solo el de PlatformIO (`~/.platformio/penv/Scripts/python.exe`, trae
  `cryptography`). No hay Python del sistema ni Node (el JS no se puede validar
  con herramientas: revisar a mano).
- Secretos: `tools/generate_secrets.py [--force] [--ip X] [--hostname servo-esp32] [--days 820]`.
  Sin TTY lee de stdin 4 líneas: SSID del AP, clave del AP, contraseña admin ×2.
  Escribe `include/secrets.h` (gitignored, marca `SERVO_SECRETS_FORMAT`) y
  `certs/servo-esp32.crt`. **Nunca copiar valores de secrets.h a ningún archivo.**
- Fuentes del core para consultar APIs:
  `~/.platformio/packages/framework-arduinoespressif32@src-6cb0a29b74dc1d1bc6e83adba584d1d5`
  (la carpeta sin sufijo es el core 2.0.17 de otro proyecto: no sirve) y
  `~/.platformio/packages/framework-arduinoespressif32-libs/esp32s3` (cabeceras y sdkconfig de IDF).
- No es repositorio git. El usuario habla español; proyecto de aprendizaje:
  explicar los conceptos nuevos.

## Arquitectura

```
loop() [tarea Arduino]                       tarea HTTPS (esp_https_server, 1 tarea)
  servo.update ─ rampa PWM LEDC               SecureWebServer handlers
  scheduler.update ─ alarma(GPIO4) + horario    ├─ WebAuth (sesión, CSRF, PBKDF2, bloqueos)
       └→ DoorController.open/close             ├─ DoorController / SettingsStore
  station.update ─ escaneo/conexión STA         ├─ StationManager.request*() (solo encola)
  wifi.update(staConectada, staConfigurada)     ├─ TimeKeeper.submitBrowserTime
  serviceWebServer / statusLed / wifiReport     └─ FactoryReset.request()
  heartbeat / consola
  factoryReset.update ─ pin GPIO5 + borrado
Tarea de eventos Wi-Fi: callbacks de WifiSupervisor/StationManager (solo atómicos + log)
Tarea de red: callback SNTP de TimeKeeper (solo atómicos)
```

- **Hilos:** la web corre en otra tarea. Regla: lo compartido es `std::atomic` o va
  bajo `std::mutex` (SettingsStore, DoorController, StationManager, Scheduler).
  WebAuth no es thread-safe a propósito: solo lo usa la tarea HTTPS.
  StationManager: la web solo deja peticiones; la radio se toca solo en `update()`.
- **Hora:** sistema en UTC; hora local = UTC + `tzOffsetMin` con `gmtime_r` (no se
  usa `TZ`/`setenv`, no es seguro entre tareas). Prioridad NTP > navegador (6 h).
- **Persistencia:** ver tabla NVS en CODEMAP. `Settings` se guarda como blob con
  `kFormatVersion` (hoy 2): cambiar el struct exige subir la versión, y eso
  **devuelve la configuración del usuario a los valores por defecto** (avisarle).
- **Arranque:** `door.begin` coloca el servo en el último estado guardado
  (abierto/cerrado) con la calibración guardada; AP siempre arranca; STA si hay red.
- **Monitor serie:** `WifiReport` imprime un bloque con todo el Wi-Fi a los 3 s del
  arranque, al abrir el monitor (`serviceConsole` → `printSummary`) y en cada cambio
  (muestreo 0,5 s, espera 1 s de estabilidad; el RSSI no cuenta como cambio). Si
  añades un dato de Wi-Fi que deba avisar al cambiar, añádelo a `WifiReport::Snapshot`
  (comparación + `describeChanges`). Nunca imprimir claves.
- **AP:** se apaga 60 s después de conectar la STA; vuelve si la STA cae 30 s o no
  hay red guardada. Web accesible por `https://servo-esp32.local/` (mDNS).

## Invariantes de seguridad (no romper)

- Solo HTTPS, sin puerto 80. Certificado ECDSA P-256; SAN = `servo-esp32`,
  `servo-esp32.local`, `192.168.4.1`. Validez total ≤ 825 días (Apple).
- Toda ruta `/api` exige sesión; toda POST pasa por `authorizeMutation` (sesión +
  Origin/Sec-Fetch-Site + `X-CSRF-Token`). Acciones destructivas: además
  `WebAuth::reauthenticate` (contraseña). Errores de reautenticación → 403, no 401
  (el JS redirige al login con 401).
- Cuerpos con tamaño máximo (`readFormBody`) y cada campo validado con su formato
  exacto (`parseUnsigned`, `parseClock`, `parseDate`…). Nunca `atoi`.
- JSON: cualquier texto ajeno (SSID) pasa por `jsonEscape`. En el JS, datos
  siempre con `textContent`, nunca `innerHTML`.
- CSP estricta: nada de `<script>`/`style=""`/`on*=` inline en `WebAssets.h`.
- `Referrer-Policy: same-origin` (con `no-referrer` el login se rompe, ver Lecciones).
- Contraseña admin solo como PBKDF2 en `secrets.h`; buffers con secretos se borran
  con `mbedtls_platform_zeroize`. El restablecimiento de fábrica no toca
  `secrets.h` (contraseña/AP/certificado).
- Pines de entrada con pull-up y lógica "falla segura": alarma cortada = cerrado;
  reset ignorado si el pin está a GND al arrancar.

## Recetas

- **Campo nuevo en Settings:** `Settings.h` (campo + valor por defecto) →
  validar en `normalizeSettings` → subir `kFormatVersion` (avisar del reinicio de
  configuración) → `sendSettings` (JSON) → `handleSettingsPost` (campo obligatorio,
  parseo estricto) → JS: `renderSettings`, `settingsParams` y el formulario → README.
- **Ruta nueva:** declarar handler en `SecureWebServer.h` y añadirlo a la tabla de
  `start()` (`max_uri_handlers = 20`, en uso: ver CODEMAP) → POST: `authorizeMutation`
  + `readFormBody` + `formField` → responder con `sendText`/`sendJsonError` →
  JS con `post()` → comentario de rutas del `.h`.
- **Módulo nuevo con NVS:** añadir su espacio a la lista que corresponda en
  `FactoryReset.cpp` (CODEMAP marca "**NO**" si falta).
- **Pin nuevo:** `constexpr` en `main.cpp`. Usados: 4 (alarma), 5 (reset), 9 (servo),
  48 (LED RGB WS2812; sin confirmar en la placa del usuario, alternativa 38).
  Accesibles en el conector gen4 (según el proyecto Indoor test): 10, 11, 13, 15.
  Evitar 0/3/45/46 (arranque), 19/20 (USB), 26–37 (flash/PSRAM).
- **Cambiar hostname/IP del AP:** `kHostname`/`kApIp` + regenerar secretos con el
  mismo `--hostname`/`--ip` (el certificado debe coincidir).

## Lecciones (bugs reales ya resueltos)

- HWCDC descarta lo escrito si el monitor no está abierto → resumen al conectar (`serviceConsole`).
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

## Decisiones del usuario

- AP «Servo» WPA2/WPA3 + PMF, máx. 2 clientes, IP fija 192.168.4.1; se apaga al estar en otra red.
- Servo seleccionable 45/90/180/360° (por defecto 360°, 500–2500 µs; 45/90 → 1000–2000 µs).
- Abrir/cerrar a ángulos configurables; horario con días; fechas anuladas = sin
  apertura automática (el cierre programado sí); alarma GPIO4: ALTO cierra, BAJO
  abre, solo por flanco y solo en fechas anuladas (opción: todos los días).
- Hora por NTP o desde el navegador; zona horaria del navegador.
- Valores de fábrica GPIO5: soltar a 5–10 s = solo Wi-Fi; 10 s = todo. Web: dos
  botones (Wi-Fi / Todo) con contraseña.
- LED RGB (50 % brillo): AP encendido = turquesa (parpadeo lento sin clientes, fijo
  con clientes); AP apagado = verde (parpadeo lento sin la otra red, fijo conectado).
  La definición de placa del core no declara LED: el pin 48 es una suposición.
- Monitor serie: toda la info del Wi-Fi al iniciar y en cada cambio.
- Estética negro/naranja, marca "ServoGate" en la web; el usuario añadió el log
  de arranque "Iniciando ServoMatic" en `setup()` (respetarlo).

## Límites conocidos

- Sin tests nativos; el JS no se valida automáticamente.
- El generador de CODEMAP no detecta constructores en `.cpp` (sí en las cabeceras).
