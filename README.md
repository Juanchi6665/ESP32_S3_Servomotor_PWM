# ServoGate: control de apertura con servo (ESP32-S3)

> **¿Vas a usar el equipo, no a programarlo?** Lee el [manual de usuario](docs/MANUAL.md).

Firmware para la placa **ESP32-S3 HW-678** (clon de la DevKitC-1, módulo N16R8) que abre y
cierra un servo **posicional de 45°, 90°, 180° o 360°** (GPIO14) y un **par de salidas por
pulsos** (GPIO17 abre, GPIO18 cierra; relés o MOSFET con PWM), desde una web HTTPS protegida con contraseña,
con horario automático, fechas anuladas, **3 entradas digitales** configurables (GPIO4, 6 y 7)
y un **sensor de cierre** (GPIO5): con él habilitado, solo se cierra con la puerta cerrada.
Cada actuador y cada entrada tiene un nombre editable.

El ESP32 crea **su propia red Wi-Fi** (punto de acceso): te conectas a ella y abres
`https://192.168.4.1/`. Opcionalmente puede conectarse además a otra red (para tener
hora de Internet o usarlo desde tu red de casa).

## La web

**Dos usuarios.** En la página de acceso se elige quién entra:

| Usuario | Contraseña | Qué ve y qué puede hacer |
|---------|------------|--------------------------|
| **Admin** | La de `secrets.h` (se pone al generar los secretos) | Todo: Control, Horario, E/S y Ajustes |
| **Usuario** | La pone Admin en *Ajustes → Usuario (solo Control)* | Solo la pantalla **Control**: abrir, cerrar (cada actuador o todos) y posición manual. Su móvil también puede dar la hora al equipo |

- Usuario viene **desactivado**: no puede entrar hasta que Admin le pone una contraseña
  (8 a 128 caracteres). Admin puede cambiarla o desactivarlo cuando quiera (con su propia
  contraseña); cualquier cambio cierra la sesión abierta de Usuario.
- Admin y Usuario pueden estar conectados **a la vez** (una sesión cada uno). Entrar otra
  vez con el mismo usuario cierra su sesión anterior.
- La restricción la aplica el **ESP32**, no solo la web: a Usuario cualquier otra ruta de
  la API le responde 403, y su estado no incluye datos de Wi-Fi ni de sistema.
- **Salir** (arriba a la derecha) cierra la sesión.

Pestañas (las de Admin):

- **Control:** solo muestra lo **habilitado** (lo deshabilitado se configura en *E/S*).
  Botones **ABRIR TODO** / **CERRAR TODO** (todos los actuadores habilitados); el servo
  con su estado, sus grados (actual, objetivo, abierto y cerrado) y sus botones; la tarjeta
  de los relés (el par) con su estado, cada salida encendida/apagada, el pulso en curso con
  su tiempo restante y sus botones; el sensor de cierre y las entradas; un aviso si hay un
  **cierre pendiente**; hora del equipo, próxima acción programada, si hoy
  es fecha anulada y la última acción del servo y la de los relés (quién la hizo y cuándo). **Posición manual**
  (0–360°) para mover el servo a mano.
- **Horario:** activar/desactivar, hora de apertura y de cierre, **días de apertura** y
  **días de cierre** por separado (botones «Todos» y «L–V»), y **fechas anuladas**. Indica
  sobre qué actuadores actúa.
- **E/S:** **sensor de cierre** habilitado o no y su **polaridad** (*Puerta cerrada con valor
  BAJO* o *Puerta abierta con valor BAJO*); nombre de cada actuador y de cada entrada;
  si el servo y el par de relés están **habilitados** y si los controla el **horario**; si
  cada relé es **activo en BAJO**; las **salidas del par**: tipo (*relé* o *PWM para
  MOSFET*), tiempo de apertura y de cierre (0,1–600 s, o el mismo para los dos) y, en PWM,
  frecuencia, ciclo útil y rampa; y, para cada entrada, si está **habilitada**, su **nivel
  activo** (*Desactivada con valor BAJO* o *Activada con valor BAJO*), qué hace con el servo y con los relés
  (*Nada / Abrir / Cerrar* y *con vuelta / solo al activarse*) y si actúa **solo en fechas
  anuladas**.
- **Ajustes:** **tipo de servo** (45°, 90°, 180° o 360°), ángulos de *abierto* y *cerrado*
  (con "Usar actual" para tomarlos de la posición manual), calibración avanzada de
  pulsos, **LED de estado** (brillo y apagado de noche), reloj, conexión a otra red Wi-Fi,
  contraseña del usuario «Usuario»,
  actualizar firmware y valores de fábrica.

### Tipo de servo y calibración

Al elegir el tipo se cargan sus pulsos típicos (los puedes afinar en *Calibración
avanzada*, entre 500 y 2500 µs):

| Tipo | Pulso en 0° | Pulso en el máximo |
|------|-------------|--------------------|
| 45° y 90° | 1000 µs | 2000 µs |
| 180° y 360° | 500 µs | 2500 µs |

Cada modelo varía: si el servo no llega a los extremos, amplía el rango poco a poco; si
zumba o fuerza contra el tope, redúcelo. Al pasar a un servo de menor recorrido, los
ángulos de abierto/cerrado se recortan a ese recorrido.

## Reglas de funcionamiento

| Situación | Qué hace |
|-----------|----------|
| Día marcado en **días de apertura**, hora de apertura | Abre |
| Día marcado en **días de cierre**, hora de cierre | Cierra (p. ej. cerrar todos los días y abrir solo L–V) |
| Cierre de madrugada (p. ej. abre 20:00, cierra 06:00) | Marca como días de cierre los días en que ocurre el cierre (el día siguiente a cada apertura) |
| **Fecha anulada**, hora de apertura | **No abre** (solo con los botones o con una entrada) |
| Fecha anulada, hora de cierre | Cierra igualmente |
| Horario | Solo actúa sobre los actuadores **habilitados** con «lo controla el horario» |
| Entrada se **activa** (pin en ALTO; o en BAJO si es «Activada con valor BAJO») | Cada actuador asociado hace su acción (Abrir o Cerrar) |
| Entrada se **desactiva** | *Con vuelta:* la acción contraria. *Solo al activarse:* nada |
| Entrada con «solo en fechas anuladas» en un día normal (o sin hora) | Nada |
| Entrada **deshabilitada** | Nada (ignora sus cambios) y no se muestra en Control |
| Actuador **deshabilitado** | Ignora horario, entradas y botones. Par deshabilitado: corta el pulso y deja las dos salidas apagadas |
| **Cerrar** con el sensor de cierre habilitado y la **puerta abierta** | No se cierra: queda **pendiente** (aviso en la web y en el monitor) y se cierra solo en cuanto el sensor detecta la puerta cerrada |
| Orden de **abrir** con un cierre pendiente | Abre y cancela el cierre pendiente |
| **Cerrar** algo que ya está cerrado (o **abrir** algo ya abierto) | No hace nada y la web avisa «ya está cerrado» / «ya está abierto». Un cierre de algo ya cerrado nunca queda pendiente, aunque el sensor no esté activado |
| Sensor de cierre **deshabilitado** | Se cierra sin condición |
| Relés: **abrir** / **cerrar** | Abrir = pulso en el relé 1 durante el tiempo de apertura. Cerrar = pulso en el relé 2 durante el tiempo de cierre. En reposo, los dos apagados; nunca los dos encendidos |
| Orden contraria durante un pulso (p. ej. abrir mientras cierra) | Según *E/S → Orden contraria*: **Esperar** (de fábrica) = termina el pulso y después hace la orden entera; **Volver lo recorrido** = corta y vuelve el mismo tiempo que llevaba moviéndose; **Pulso completo** = corta y da el pulso entero. Siempre con 0,2 s de las dos salidas apagadas entre una y otra |
| ESP32 apagado a la hora programada | Esa acción se pierde (no se "recupera" al encender) |
| Corte de luz | Al volver, el servo vuelve a su último estado; el par recuerda si estaba abierto o cerrado pero **no** da ningún pulso (un pulso o un cierre pendiente se pierden) |
| Sin hora | No se aplica el horario; los botones y las entradas sin «solo en fechas anuladas» sí funcionan |

Las entradas actúan **solo cuando cambian de nivel**, no de forma continua: así los
botones de la web siguen funcionando aunque una entrada se quede en ALTO o en BAJO.

**La alarma** es la *Entrada 1* (GPIO4). De fábrica está asociada al servo y a los relés
con *Cerrar, con vuelta*: **alarma puesta = cerrar, alarma quitada = abrir**, solo en
fechas anuladas (salvo que quites esa opción). Si en *Relés* eliges *Solo al activarse*,
al quitar la alarma los relés **no** se abren. (Al actualizar desde una versión anterior
se conserva lo que tenías guardado.) Con **Nivel activo** eliges qué significa el pin:

| Nivel activo | Pin en ALTO (o cable cortado) | Pin en BAJO (a GND) |
|--------------|-------------------------------|---------------------|
| *Desactivada con valor BAJO* (por defecto) | Alarma **puesta** | Alarma quitada |
| *Activada con valor BAJO* | Alarma quitada | Alarma **puesta** |

Ojo: con *Activada con valor BAJO*, un cable cortado se lee como «alarma quitada».

## La hora

El ESP32 no tiene pila de reloj: sin alimentación pierde la hora. La obtiene de (por orden
de preferencia):

1. **Internet (NTP)**, si lo conectas a una red con Internet (Ajustes → Wi-Fi). Es la más fiable.
2. **Tu móvil o PC**, al entrar en la web, sea desde la red de casa o conectado a la red
   propia «Servo» (se envía sola cada 10 minutos o con el botón *Sincronizar*). Se ignora
   si hubo hora de Internet en las últimas 6 h.
3. **Un reloj DS3231** (opcional, GPIO8/9), en último lugar: tiene pila, así que tras un
   corte de luz el ESP32 recupera la hora al arrancar sin esperar a nadie. Cada vez que
   llega la hora de Internet o del navegador se pone en hora solo, y mientras sea la única
   fuente corrige el reloj del ESP32 cada hora. Guarda la hora en **UTC** (no le afectan
   la zona horaria ni el horario de verano). Si se le acaba la pila, la web avisa
   («sin hora válida») y se vuelve a poner en hora en la próxima sincronización.

La **zona horaria** se toma del dispositivo con el que entras a la web y se guarda.
Hace falta iniciar sesión para que el navegador pueda cambiar la hora (si no, cualquiera
conectado a la red podría adelantarla para provocar una apertura).

## Conexiones

| Elemento | Conectar a |
|----------|------------|
| Servo: señal (naranja) | GPIO14 (J1 pin 20) |
| Servo: + (rojo) | Fuente externa 5–6 V (**no** el pin 3V3 del ESP32) |
| Servo: − (marrón/negro) | GND de la fuente **y** GND del ESP32 (masa común) |
| Entradas 1, 2 y 3 | GPIO4, GPIO6 y GPIO7 (J1 pines 4, 6 y 7, ver abajo) y GND |
| Sensor de cierre | GPIO5 (J1 pin 5) y GND: de fábrica, contacto a GND = puerta cerrada (se puede invertir en *E/S*) |
| Salida 1 (abrir) y salida 2 (cerrar): IN del módulo de relé o driver/gate del MOSFET | GPIO17 y GPIO18 (J1 pines 10–11, ver abajo); GND común |
| Reloj DS3231 (opcional): SDA, SCL | GPIO8 (J1 pin 12) y GPIO9 (J1 pin 15); VCC a **3,3 V** y GND |
| Botón de valores de fábrica | GPIO13 (J1 pin 19) y GND (pulsador normalmente abierto) |
| LED RGB de la placa (WS2812) | GPIO48 (ya integrado; en algunas placas es GPIO38) |

Todo el cableado externo va en el conector izquierdo **J1**. El mapa completo de la placa,
los pines que no se deben usar y los criterios de esta asignación están en
[docs/PINOUT.md](docs/PINOUT.md): **consúltalo antes de cambiar un pin**. Si asignas un pin
no recomendado o repetido, la compilación falla.

**LED de estado** (brillo de fábrica 5 %; brillo y apagado de noche en *Ajustes → LED*).
Combina la **alarma** (Entrada 1), la **apertura** (el par de relés; si está deshabilitado,
el servo) y la **puerta** (sensor de cierre, según su polaridad):

| Alarma | Apertura | Puerta | LED | Significado |
|--------|----------|--------|-----|-------------|
| No | Abierto | Abierta | Verde fijo | Abierto, normal |
| No | Abierto | Cerrada | Verde parpadeando | Se abrió, pero la puerta aún no se movió |
| No | Cerrado | Cerrada | Blanco tenue | Cerrado, en reposo |
| No | Cerrado | Abierta | Ámbar parpadeando | Puerta abierta sin orden (no cerró o la abrieron a mano) |
| Sí | Cerrado | Cerrada | Azul fijo | Todo seguro con la alarma puesta |
| Sí | Abierto | Cerrada | Magenta fijo | Alarma puesta y orden de abrir |
| Sí | Abierto | Abierta | Rojo fijo | Abierto con la alarma puesta |
| Sí | Cerrado | Abierta | **Rojo parpadeo rápido** | **Posible intrusión**: puerta abierta sin orden con alarma |

Con el sensor de cierre **deshabilitado** no se mira la puerta: sin alarma, verde
(abierto) o blanco tenue (cerrado); con alarma, magenta (abierto) o azul (cerrado).

Además, por orden de prioridad:

| LED | Cuándo |
|-----|--------|
| Rojo, verde y azul (0,3 s cada uno) | Prueba del LED al arrancar |
| Amarillo parpadeando → amarillo fijo → rojo fijo | Botón de valores de fábrica: < 5 s / soltar ahora = solo Wi-Fi / 10 s = todo |
| Apagado | Modo noche (si está activado y hay hora); la señal del botón sí se ve |
| Ámbar fijo | Cierre pendiente: esperando a que el sensor detecte la puerta cerrada |
| El color de la tabla, parpadeo rápido | Los relés están dando un pulso (o el servo se mueve) |

El LED ya **no** indica el Wi-Fi: su estado está en *Ajustes* y en el monitor serie. El
monitor serie también dice qué muestra el LED (`[led] azul fijo: alarma puesta, todo cerrado`).

Si el LED no se enciende, cambia `kStatusLedPin` a 38 en `src/main.cpp`. Si los colores
salen cambiados (p. ej. rojo en vez de verde), el LED usa otro orden de color.

**Servo:** debe ser **posicional** (va a un ángulo). Un servo de "rotación continua"
(a veces vendido como "360°") no puede ir a un ángulo y no sirve para abrir/cerrar.
**Antes de conectar un servo nuevo, elige su tipo en la web**: con pulsos de otro tipo
puede forzar contra su tope. Un servo grande puede pedir más de 1 A: usa una fuente
adecuada.

**Entradas digitales (GPIO4, 6, 7) y sensor de cierre (GPIO5):** tienen la resistencia *pull-up* interna activada.
- Sin nada conectado o con el cable cortado, la entrada está en **ALTO**. Con el nivel
  activo por defecto (*Desactivada con valor BAJO*) eso cuenta como **activada**: asóciale la acción
  segura (p. ej. *Cerrar*, como la alarma). Si eliges *Activada con valor BAJO*, el cable
  cortado cuenta como **desactivada**.
- **Máximo 3,3 V.** Si la señal es de 12 V (p. ej. una central de alarma), usa un
  **optoacoplador** (p. ej. PC817) o un **relé** cuyo contacto lleve el pin a GND. Nunca
  conectes 12 V directamente al ESP32.
- Antirrebote de 100 ms: un nivel debe mantenerse ese tiempo para contar.
- **Sensor de cierre:** en *E/S → Polaridad* eliges qué significa GPIO5 a GND:

  | Polaridad | Pin en BAJO (a GND) | Pin en ALTO (o cable cortado) |
  |-----------|---------------------|-------------------------------|
  | *Puerta cerrada con valor BAJO* (por defecto) | Puerta **cerrada** | Puerta abierta: **no se cierra** (falla hacia lo seguro) |
  | *Puerta abierta con valor BAJO* | Puerta abierta | Puerta **cerrada**: ojo, un cable cortado **no** bloquea el cierre |

  Viene **deshabilitado**: habilítalo en *E/S* cuando esté cableado.

**Par de salidas (GPIO17 y GPIO18):** trabajan **por pulsos**: *Abrir* = la salida 1 se
enciende durante el **tiempo de apertura** y se apaga sola; *Cerrar* = la salida 2 se
enciende durante el **tiempo de cierre**. En reposo las dos están apagadas y nunca se
encienden a la vez: entre una y la otra pasan al menos 0,2 s con las dos apagadas.
Pedir abrir con el par ya abierto (o cerrar ya cerrado) no da otro pulso. Qué pasa si
llega la orden contraria **durante** un pulso se elige en *E/S* (*Orden contraria*):
- **Esperar a que termine** (de fábrica): la orden se guarda (en Control se ve
  «Cerrando… · después abrirá») y se hace entera cuando acaba el pulso en curso. Volver a
  pedir lo que estaba haciendo anula la orden guardada.
- **Volver solo lo recorrido:** se corta y el pulso nuevo dura lo que el motor llevaba
  moviéndose (cerraba desde hace 2 s → abre 2 s), para que el recorrido no se descuadre.
  Con varios cambios seguidos se lleva la cuenta: el pulso siempre lleva al extremo
  pedido. Es una estimación por tiempo (no hay sensor de posición): si el motor va más
  rápido en un sentido que en el otro, no será exacto.
- **Cortar y pulso completo:** se corta y la orden nueva dura su tiempo entero (como
  funcionaba antes).

El relé 2 no tiene órdenes propias. El tipo de salida se elige en *E/S* para las dos:
- **Relé:** usa un **módulo de relé** (con transistor y diodo), nunca la bobina directamente
  en el pin. Muchos módulos se activan con nivel **BAJO**: márcalo en *E/S* («Módulo activo
  en BAJO»).
- **PWM (MOSFET):** la salida es **activa en ALTO** (3,3 V). Usa un MOSFET de canal N de
  nivel lógico o, mejor, un driver de gate; resistencia de ~100 Ω en serie con el gate y
  10 kΩ del gate a GND (apagado mientras el ESP32 arranca), y diodo de libre circulación en
  la carga si es un motor o una bobina. Frecuencia 100 Hz–40 kHz (por defecto 20 kHz, no
  se oye), ciclo útil 1–100 % y una **rampa** opcional que sube al empezar y baja al
  terminar el pulso (subida + bajada deben caber en el tiempo más corto).
- Al encender, el pin queda unos milisegundos sin configurar antes de fijar el reposo:
  algunos módulos activos en BAJO dan un "clic" en ese momento.
- El par viene **deshabilitado**: habilítalo en *E/S* cuando esté conectado. Habilitarlo
  no da ningún pulso.

**Reloj DS3231 (GPIO8 SDA, GPIO9 SCL):** opcional; sin él todo funciona igual (se busca
cada minuto y el monitor serie dice si está).
- Alimenta el módulo a **3,3 V**, no a 5 V: sus resistencias pull-up de SDA/SCL van a su
  VCC y llevarían 5 V a los pines del ESP32.
- El módulo típico (ZS-042) trae un circuito que **carga la pila**. Con una CR2032 normal
  (no recargable) quita el diodo o la resistencia de carga (junto a los pines SCL/VCC), o usa
  una pila recargable LIR2032.
- Si en el monitor ves «sin hora valida», es un módulo nuevo o la pila se agotó: se arregla
  solo con la siguiente sincronización (Internet o la web).

## Valores de fábrica

Dos niveles; ambos reinician el ESP32:

| Nivel | Qué borra | Pin GPIO13 a GND | Web |
|-------|-----------|-----------------|-----|
| **Solo Wi-Fi** | La red Wi-Fi cliente guardada (vuelve la red «Servo»). El reinicio cierra las sesiones y levanta los bloqueos de login. Conserva servo, ángulos y horario | soltar entre **5 y 10 s** | botón **SOLO WI-FI** |
| **Todo** | Además: tipo de servo, ángulos, horario, días, fechas anuladas, zona horaria, nombres y asociaciones de E/S, último estado del servo y de los relés y la contraseña de «Usuario» (queda desactivado) | mantener **10 s** | botón **TODO** |

- **Pin:** soltar antes de 5 s cancela; el monitor serie muestra el tiempo y avisa al
  llegar a 5 s. El LED lo indica: amarillo parpadeando (aún nada), amarillo fijo (soltar
  ahora = solo Wi-Fi) y rojo fijo (todo). Si el pin ya está a GND al encender, se ignora
  hasta que se suelte (evita borrados en bucle por un cable mal puesto).
- **Web:** *Ajustes → Valores de fábrica*, escribiendo **otra vez la contraseña de
  administrador** (una sesión abierta olvidada no basta para borrar nada).

**No** cambia la contraseña de administrador, la red «Servo» ni el certificado: están
grabados en el firmware (`secrets.h`). Así, quien tenga acceso físico al pin puede
restablecer la configuración, pero no adueñarse de la web. Para cambiarlos, regenera
`secrets.h` y vuelve a grabar.

Tras restablecer **todo**, el servo vuelve al tipo por defecto (**360°**, 500–2500 µs) y a
la posición *cerrado* (0°): si tienes un servo de menor recorrido, desconecta su señal,
elige su tipo en la web y vuelve a conectarlo.

## Puesta en marcha

1. **Genera los secretos** (desde la carpeta del proyecto, con el Python de PlatformIO):

   ```powershell
   & "$env:USERPROFILE\.platformio\penv\Scripts\python.exe" tools\generate_secrets.py
   ```

   Pide el nombre y la clave de la red que creará el ESP32 y la contraseña de
   administrador (mínimo 12 caracteres). Crea `include/secrets.h` (ignorado por git) y
   `certs/servo-esp32.crt`, válido para `192.168.4.1`.

2. **Compila y graba:** `pio run -t upload` (no hace falta "Upload Filesystem Image").
   Al abrir el monitor serie (`pio device monitor`) se imprime un resumen del estado.

3. **Conéctate a la red** y abre `https://192.168.4.1/`. Si el móvil avisa de que la red
   no tiene Internet, elige mantener la conexión.

4. **Primera conexión:** el navegador avisará de que el certificado no es de confianza
   (es autofirmado). Compara la **huella SHA-256** que muestra con la que imprimió el
   script. Para quitar el aviso, importa `certs/servo-esp32.crt` como "entidad de
   certificación raíz de confianza" en tu equipo.

5. **Configura:** en *Ajustes* elige el tipo de servo y fija los ángulos de abierto y
   cerrado; en *Horario*, las horas, los días y las fechas anuladas.

## Conectar el ESP32 a otra red Wi-Fi (opcional)

*Ajustes → Conectar a otra red Wi-Fi → Buscar redes* → elige una → clave → **Conectar**.

- La red solo se guarda si la conexión funciona; si la clave es incorrecta, se descarta
  tras 2 intentos y se vuelve a la anterior.
- Solo WPA2/WPA3. Abiertas, WEP y WPA1 aparecen deshabilitadas.
- **El punto de acceso propio se apaga** 60 s después de conectarse (una red menos que
  atacar). La web muestra antes un aviso con la cuenta atrás y la nueva dirección.
- Después se entra desde esa red en **`https://servo-esp32.local/`** (mDNS; funciona en
  iPhone, Mac y Windows 10/11 aunque el router cambie la IP) o en la IP que mostraba la
  web. El certificado incluye `servo-esp32.local`, así que el nombre coincide.
- **El punto de acceso vuelve a encenderse solo** si esa red falla durante 30 s o si la
  olvidas: nunca te quedas sin forma de entrar.
- Para dejar el AP siempre encendido: `kApOffWhenStationConnected = false` en `src/main.cpp`.
- Mientras ambos están activos, el AP usa el canal de la otra red: el móvil puede
  desconectarse un instante del AP.

## Actualizar el firmware desde la web (OTA)

Solo se instala firmware **firmado con tu clave**: aunque alguien conozca la contraseña
de administrador, no puede meter un firmware ajeno.

1. Una sola vez, crea tu par de claves (con el Python de PlatformIO):
   `python tools/sign_firmware.py init`
   - `keys/ota_signing_key.pem`: clave **privada**. No sale de tu PC, no se sube a git.
     Haz una copia de seguridad: si la pierdes, la OTA deja de servir (por USB sí).
   - `include/ota_key.h`: clave **pública**, se compila dentro del firmware.
2. Compila y graba **por USB una vez** (ese firmware ya lleva tu clave pública).
3. A partir de ahí, cada compilación crea también
   `.pio/build/4d_systems_esp32s3_gen4_r8n16/firmware.sgota` (firmware + firma).
4. En la web: **Ajustes → Actualizar firmware**, elige el `.sgota`, escribe la contraseña
   y pulsa ACTUALIZAR. El ESP32 lo escribe en la partición libre, **comprueba la firma**
   y solo entonces reinicia con él.

**Vuelta atrás automática:** el firmware nuevo arranca "a prueba". Se confirma tras un
minuto funcionando con la web en marcha; si se cuelga o se reinicia antes (o no llega a
funcionar en 5 min), el ESP32 vuelve solo al firmware anterior. Por eso, en el primer
minuto tras actualizar, un reinicio (incluido el de valores de fábrica) también vuelve
a la versión anterior.

## Pruebas en el PC

La lógica que no depende del hardware (validación de formularios, JSON, configuración y
su migración, calendario y reglas del horario) tiene pruebas automáticas en `test/`:

```
pio test -e native
```

Necesitan un compilador de PC (gcc): si no está en el PATH se usa el de MSYS2
(`C:/msys64/mingw64/bin`).

## Medidas de seguridad

| Capa      | Medida                                                         | Qué evita |
|-----------|----------------------------------------------------------------|-----------|
| Transporte| Solo HTTPS (TLS 1.2), sin puerto 80. Certificado ECDSA P-256 único por dispositivo | Que alguien en la red lea la contraseña o la cookie |
|           | Clave ECDSA → solo cifrados ECDHE (*forward secrecy*)          | Descifrar tráfico grabado si un día se filtra la clave |
| Contraseña| En flash solo hay un hash PBKDF2-HMAC-SHA256 con sal aleatoria (Admin en el firmware, Usuario en NVS) | Obtener la contraseña leyendo la flash |
|           | Comparación en tiempo constante                                | Adivinarla midiendo tiempos de respuesta |
|           | Bloqueo por IP: 5 fallos → 1 min, luego 2, 4… hasta 1 h; máx. 1 fallo/s global | Fuerza bruta |
| Permisos  | Cada ruta declara su rol mínimo (por defecto Admin); Usuario solo llega a Control, el estado, abrir/cerrar y la hora | Que «Usuario» cambie la configuración aunque llame a la API a mano |
| Sesión    | Token aleatorio de 256 bits (RNG por hardware), nuevo en cada login; una sesión por usuario, cada una con su token CSRF | Adivinar o fijar la sesión |
|           | Cookie `__Host-` con `HttpOnly; Secure; SameSite=Strict`       | Robo de cookie por JS, envío desde otras webs |
|           | Ligada a la IP; caduca a los 15 min sin uso y a las 12 h. El refresco automático de la web no cuenta como uso | Reutilizar una cookie robada o una pestaña olvidada abierta |
| Peticiones| Token CSRF + comprobación de `Origin`/`Sec-Fetch-Site`         | Que otra web mande órdenes con tu sesión |
|           | Validación estricta de cada campo (ángulos, horas, fechas reales, días), límite de tamaño del cuerpo, máx. 25 órdenes/s | Datos maliciosos, inundación |
|           | Cambiar la hora exige sesión; NTP tiene prioridad              | Adelantar el reloj para forzar una apertura |
| Navegador | CSP sin scripts ni estilos inline, `X-Frame-Options`, `nosniff`, `no-store`… | XSS, *clickjacking*, caché de datos sensibles |
| Red Wi-Fi | AP WPA2/WPA3 (opción solo-WPA3), cifrado AES-CCMP, sin TKIP    | Escuchar o descifrar el tráfico Wi-Fi |
|           | PMF (802.11w) y SAE H2E                                        | Expulsar clientes con tramas falsas; ataques a WPA3 |
|           | Máx. 2 dispositivos conectados                                 | Que otros ocupen la red |
| Red cliente | Solo WPA2/WPA3; credenciales guardadas solo si funcionan     | Conectarse a redes inseguras |
|           | SSID escapados en JSON y mostrados solo como texto (`textContent`) | XSS con una red de nombre malicioso |
| Recursos  | Máx. 3 conexiones TLS (se cierra la más antigua) y *timeout* de handshake de 5 s | Agotar la RAM con conexiones |
| Física    | Entradas con pull-up: cable cortado = ALTO (con «Desactivada con valor BAJO» = activada: asociarle la acción segura) | Apertura por sabotaje del cable |
|           | Valores de fábrica: pin a GND 5 s (Wi-Fi) o 10 s (todo) seguidos; ignorado si está a GND al arrancar | Borrados por toques, rebotes o un cable mal puesto |
|           | El restablecimiento no toca contraseña, AP ni certificado      | Tomar el control de la web con acceso físico |
| Acciones peligrosas | Valores de fábrica y actualizar firmware exigen repetir la contraseña (con el mismo bloqueo por intentos) | Borrarlo todo o cambiar el firmware con una sesión abierta ajena |
| Firmware  | Solo se instala firmware firmado (ECDSA P-256) con tu clave privada; vuelta atrás automática si no arranca bien | Instalar un firmware malicioso aunque se conozca la contraseña |

### Lo que este firmware NO cubre (y cómo hacerlo)

- **Lectura física de la flash.** Quien tenga la placa en la mano puede leer las claves
  Wi-Fi y la clave TLS (y la configuración). La solución es **Flash Encryption**,
  **NVS Encryption** y **Secure Boot v2** del ESP32-S3. Son cambios **irreversibles** en
  eFuses: estúdialos antes (documentación de ESP-IDF "Security").
- **Exposición en la otra red.** Si conectas el ESP32 a tu red de casa, cualquier equipo
  de esa red puede llegar a la página de login (protegida por contraseña y bloqueo).
- **Clave Wi-Fi débil.** La seguridad de la red depende de la clave del AP: usa una larga.
- **Hora tras un corte sin Internet:** hasta que alguien entre a la web, no hay horario.
  Si es crítico, conecta el ESP32 a una red con Internet o añade un RTC (p. ej. DS3231).
- **TLS 1.3** no viene habilitado en el framework precompilado de Arduino; TLS 1.2 con
  ECDHE-ECDSA sigue considerándose seguro.

## Ajustes de compilación (`src/main.cpp`)

- `kServoPin`, `kServoSpeedDegPerSec`: pin y velocidad del servo (el tipo y los pulsos
  se configuran en la web).
- `kInput1Pin`…`kInput3Pin`: entradas digitales (GPIO4, 6, 7).
- `kCloseSensorPin`: sensor de cierre (GPIO5).
- `kRelay1Pin`, `kRelay2Pin`: salidas del par, abrir y cerrar (GPIO17, 18).
- `kRtcSdaPin`, `kRtcSclPin`: bus I2C del reloj DS3231 (GPIO8, 9).
- `kFactoryResetPin`, `kFactoryResetWifiHoldMs`, `kFactoryResetAllHoldMs`: pin y tiempos para
  valores de fábrica (GPIO13; 5 s solo Wi-Fi, 10 s todo).
- `kApChannel`, `kApMaxClients`, `kApWpa3Only`: punto de acceso.
- `kApOffWhenStationConnected`, `kApOffDelayMs`, `kApRestoreDelayMs`: apagar el AP al estar
  en otra red y cuándo reactivarlo.
- `kHostname`: nombre mDNS (`servo-esp32.local`); si lo cambias, regenera los secretos con
  el mismo `--hostname`.

En `platformio.ini`, `-DSERVO_LOG_LEVEL=N` elige cuántos mensajes salen por el monitor
serie: 1 = solo errores, 2 = + avisos, 3 = + información (por defecto), 4 = + depuración
(tiempo del hash de la contraseña, cuenta atrás del botón de fábrica).

**La web** (HTML, CSS y JS) está en `web/`. Al compilar, `tools/build_web.py` la comprime
con gzip dentro de `src/WebAssets.h` (archivo generado: no editarlo) y comprueba las reglas
de seguridad: si alguien añade un `<script>` o un `style=""` en línea, o usa `innerHTML`,
la compilación falla con el archivo y la línea.

## Monitor serie

Con `pio device monitor` (115200 baudios) se ve:

- **Informe del Wi-Fi** a los 3 s del arranque y **cada vez que algo cambia** (red propia
  encendida/apagada, dispositivos conectados, red cliente, IP, canal, servidor web).
  Primero una línea `[wifi] CAMBIO: ...` con lo que cambió y después el bloque completo:
  modo y canal de la radio; red propia (estado, seguridad, IP, MAC y cada dispositivo con
  su MAC, IP y señal); red cliente (estado, IP, máscara, puerta de enlace, DNS, señal,
  BSSID, MAC); y las direcciones para entrar a la web. **Las claves nunca se muestran.**
- Al **abrir el monitor** se repite el informe completo y un resumen del resto (hora,
  servo, horario, actuadores, entradas, memoria): la consola USB del ESP32-S3 pierde lo que se imprime
  mientras el monitor está cerrado.
- Cada minuto, una línea `[estado]` de control, y mensajes con etiqueta (`[puerta]`,
  `[horario]`, `[entrada]`, `[rele]`, `[auth]`, `[reset]`…) de cada acción. Los problemas llevan
  `ERROR:` o `AVISO:` tras la etiqueta.

## Gestión de fallos

- **Punto de acceso:** si no arranca o se detiene, reintenta (1 s → 60 s); tras 10 min sin
  poder levantarlo (y sin otra red), reinicia el ESP32. Si está apagado por estar en otra
  red y esa red cae 30 s, se reactiva.
- **Red cliente:** reintentos con espera creciente; nunca afecta al AP.
- **Servidor HTTPS:** si no arranca (p. ej. por falta de RAM), reintenta 2 s → 60 s.
- **Página web:** cada petición tiene un *timeout* de 5 s; si falla muestra "Sin conexión"
  y reintenta; si la sesión caduca, vuelve al login.
- **PWM:** si no se puede asignar el canal LEDC, reintenta cada 5 s.
- **Entradas:** antirrebote de 100 ms (filtra rebotes de contactos y ruido).

## Estructura

```
src/main.cpp              Ajustes de hardware (pines, tiempos, secretos)
src/App.*                 Dueña de los módulos: los crea, arranca y actualiza sin bloquear
src/ServoController.*     PWM LEDC 50 Hz/14 bits y rampa
src/DoorController.*      Abrir/cerrar -> ángulos; recuerda el último estado
src/Settings.*            Configuración (struct + validación, código puro)
src/SettingsStore.*       Guardado de la configuración en NVS (thread-safe)
src/SettingsMigration.*   Conversión de configuraciones guardadas con un formato anterior
src/TimeKeeper.*          Hora: NTP > navegador > DS3231; hora local con desfase fijo
src/LocalTime.*           Calendario: fecha/hora desde segundos (código puro)
src/DebouncedInput.*      Entrada digital con pull-up y antirrebote (entradas y reset)
src/InputManager.*        Las 3 entradas: en cada cambio, órdenes a los actuadores asociados
src/CloseSensor.*         Sensor de cierre (GPIO5, polaridad elegible: puerta cerrada con BAJO por defecto)
src/CloseInterlock.*      Cierres pendientes hasta que el sensor se activa (puro)
src/InputRules.*          Qué orden corresponde a cada cambio de entrada (puro)
src/Actuator.h            Interfaz común de los actuadores (servo y relés)
src/RelayPair.*           Par de salidas por pulsos: relé (activo en ALTO o BAJO) o PWM; recuerda su estado
src/PulseSequencer.*      Lógica pura de los pulsos (tiempos, rampa, tiempo muerto; probada en el PC)
src/Ds3231.*              Reloj DS3231 por I2C (leer, poner en hora, bit de oscilador parado)
src/RtcCodec.*            Lógica pura: hora UTC <-> registros BCD del DS3231 (probada en el PC)
src/ActuatorBank.*        Servo + par de relés: aplica «habilitado» y el sensor de cierre a todas las órdenes
src/FactoryReset.*        Valores de fábrica (pin o web)
src/StatusLed.*           LED RGB de la placa: dibuja color y parpadeo, con brillo variable
src/LedRules.*            Qué muestra el LED: alarma, apertura, puerta, botón, modo noche (puro)
src/Scheduler.*           Aplica el horario minuto a minuto a los actuadores elegidos
src/ScheduleRules.*       Reglas del horario: qué toca y cuál es la próxima acción (puro)
src/DoorState.h           Estado de la puerta (abierta/cerrada/manual)
src/WifiSupervisor.*      Punto de acceso Wi-Fi y su vigilancia
src/StationManager.*      Escaneo y conexión a otra red (modo estación)
src/WifiReport.*          Informe del Wi-Fi por el monitor serie (arranque y cambios)
src/WebAuth.*             Admin y Usuario: PBKDF2, una sesión por usuario, CSRF, bloqueo por IP
src/UserAccount.*         Contraseña de «Usuario» (hash PBKDF2 en NVS; la pone Admin)
src/AccessRules.*         Roles, rol mínimo de cada ruta y validación de la contraseña (puro)
src/SecureWebServer.*     HTTPS (TLS), router con la protección de cada ruta, login
src/HttpRoute.h, HttpUtil.*  Tipos del router, cabeceras de seguridad, respuestas
src/FormParser.*          Validación estricta de campos de formulario (sin Arduino)
src/JsonWriter.*          JSON por trozos con escape automático (sin Arduino)
src/PanelApi.*            API: estado del panel y abrir/cerrar/manual
src/SettingsApi.*         API: configuración y hora del navegador
src/WifiApi.*             API: escaneo y conexión a otra red
src/SystemApi.*           API: valores de fábrica, actualizar firmware y contraseña de «Usuario»
src/IoApi.*               API: configuración de entradas y salidas (pestaña E/S)
src/FirmwareUpdater.*     OTA: escribe, verifica la firma y gestiona la vuelta atrás
src/Log.h                 Mensajes del monitor serie con nivel (LOGE/LOGW/LOGI/LOGD)
src/WebAssets.h           GENERADO desde web/ (gzip); no editar
web/                      index.html, login.html, brand.html, footer.html (autoría), style.css, app.js
tools/build_web.py        Genera src/WebAssets.h y comprueba la CSP (en cada compilación)
tools/gen_codemap.py      Genera docs/CODEMAP.md (en cada compilación)
tools/generate_secrets.py Genera include/secrets.h y el certificado
tools/sign_firmware.py    Claves de firma OTA (init) y paquetes .sgota (sign)
test/test_*/              Pruebas en el PC (pio test -e native)
```

## Autoría

© 2026 **Juan Martin Muschietti**. Diseño, firmware y web de ServoGate. Todos los
derechos reservados: prohibida su copia, modificación o distribución, total o parcial, sin
autorización escrita del autor. El aviso aparece también en el pie de la web
(`web/footer.html`, en el panel y en la página de acceso).
