# ServoGate — Manual de usuario

> **Resumen.** ServoGate es un equipo basado en ESP32-S3 que abre y cierra una puerta o
> mecanismo mediante un servomotor y un par de relés. Se maneja desde el móvil por una
> web segura, con horario automático, fechas anuladas, alarma, sensor de puerta, LED de
> estado y dos usuarios con distintos permisos.

---

## Índice

1. [Qué es ServoGate](#1-qué-es-servogate)
2. [Antes de empezar](#2-antes-de-empezar)
3. [Entrar en la web](#3-entrar-en-la-web)
4. [Pantalla Control](#4-pantalla-control)
5. [Pantalla Horario](#5-pantalla-horario)
6. [Pantalla E/S (entradas y salidas)](#6-pantalla-es-entradas-y-salidas)
7. [Pantalla Ajustes](#7-pantalla-ajustes)
8. [Cómo se comporta el equipo](#8-cómo-se-comporta-el-equipo)
9. [El LED de estado](#9-el-led-de-estado)
10. [La hora del equipo](#10-la-hora-del-equipo)
11. [Valores de fábrica](#11-valores-de-fábrica)
12. [Actualizar el firmware](#12-actualizar-el-firmware)
13. [Solución de problemas](#13-solución-de-problemas)
14. [Seguridad y buenas prácticas](#14-seguridad-y-buenas-prácticas)
15. [Anexo para el instalador: conexiones](#15-anexo-para-el-instalador-conexiones)
16. [Glosario](#16-glosario)

---

## 1. Qué es ServoGate

ServoGate es una pequeña placa electrónica (un ESP32-S3) que maneja **dos actuadores**:

| Actuador | Qué es | Cómo abre y cierra |
|----------|--------|--------------------|
| **Servo** | Un servomotor posicional | Gira hasta un ángulo de «abierto» o de «cerrado» y se queda ahí |
| **Relés** (el par) | Dos salidas que mueven un motor, una cerradura, etc. | **Abrir** = la salida 1 se enciende un tiempo y se apaga sola. **Cerrar** = lo mismo con la salida 2 |

Se pueden usar los dos o solo uno: el que no se use se **deshabilita** y desaparece de la
pantalla principal.

Además puede tener conectados:

- **Hasta 3 entradas** (por ejemplo una **alarma**, un pulsador o un contacto de otro
  equipo) que abren o cierran según cómo se configuren.
- Un **sensor de cierre** que dice si la puerta está cerrada. Con él activado, el equipo
  **solo cierra cuando la puerta está realmente cerrada**.
- Un **reloj con pila** (DS3231, opcional) para no perder la hora en un corte de luz.
- Un **LED de colores** en la placa que indica de un vistazo cómo está todo.
- Un **botón de valores de fábrica**.

Todo se maneja desde una **página web** que abre cualquier móvil, tableta u ordenador. No
hace falta instalar ninguna aplicación ni tener Internet.

---

## 2. Antes de empezar

El instalador debe entregarte estos datos:

| Dato | Para qué sirve |
|------|----------------|
| **Nombre de la red Wi-Fi del equipo** y su **clave** | Conectarte al equipo directamente |
| **Contraseña de Admin** | Entrar con todos los permisos |
| **Contraseña de Usuario** (si se va a usar) | Entrar solo a abrir y cerrar |
| Si el equipo está conectado a la red de tu casa u oficina | Entrar desde esa red, sin cambiar de Wi-Fi |

> Guarda las contraseñas en un lugar seguro. La de Admin **no se puede recuperar** ni se
> borra con los valores de fábrica: si se pierde, el instalador tiene que volver a
> programar el equipo.

---

## 3. Entrar en la web

### 3.1 Conectarse al equipo

Hay dos formas de llegar a la web:

**A) Por la red Wi-Fi propia del equipo** (siempre disponible si el equipo no está en otra red):

1. En el móvil, abre los ajustes de Wi-Fi y conéctate a la red del equipo con su clave.
2. Si el móvil avisa de que **«esta red no tiene Internet»**, elige **mantener la conexión**.
3. Abre el navegador y escribe: **`https://192.168.4.1/`**

Solo se pueden conectar **2 dispositivos a la vez** a esta red.

**B) Desde la red de tu casa u oficina** (si el instalador conectó el equipo a ella):

- Escribe en el navegador **`https://servo-esp32.local/`** (o la dirección IP que te haya
  indicado el instalador).

> Escribe siempre **`https://`** al principio. El equipo no responde por `http://`.

### 3.2 El aviso de «conexión no segura»

La primera vez, el navegador mostrará un aviso parecido a *«La conexión no es privada»*.
Es normal: el equipo usa un certificado propio, no uno comprado a una empresa. La
conexión **sí está cifrada**.

- Pulsa **Avanzado → Continuar** (el texto cambia según el navegador).
- Para que el aviso no vuelva a salir, el instalador puede instalar el certificado del
  equipo en tus dispositivos.

### 3.3 Iniciar sesión

En la página **Acceso restringido**:

1. En **Usuario** elige **Admin** o **Usuario (solo Control)**.
2. Escribe la **Contraseña** y pulsa **ENTRAR**.

| Usuario | Qué puede hacer |
|---------|-----------------|
| **Admin** | Todo: las cuatro pestañas (Control, Horario, E/S y Ajustes) |
| **Usuario** | Solo la pantalla **Control**: abrir, cerrar y mover el servo a mano |

- **Usuario viene desactivado.** Admin lo activa poniéndole una contraseña (ver
  [7.6](#76-usuario-solo-control)).
- Admin y Usuario pueden estar conectados **a la vez**. Si alguien entra con el mismo
  usuario desde otro dispositivo, la sesión anterior se cierra.
- Para cerrar la sesión pulsa **Salir**, arriba a la derecha (junto al nombre del
  usuario conectado).

### 3.4 Cuándo se cierra la sesión sola

- Tras **15 minutos sin usarla** (el refresco automático de la pantalla no cuenta como uso).
- Tras **12 horas**, aunque se esté usando.
- Al reiniciarse el equipo.

Si pasa, la web vuelve sola a la página de acceso.

### 3.5 Contraseña equivocada

Tras **5 intentos fallidos** el equipo bloquea ese dispositivo **1 minuto**. Si se sigue
fallando, el bloqueo dura cada vez más (2, 4, 8… minutos, hasta 1 hora). Espera y vuelve
a intentarlo con calma.

---

## 4. Pantalla Control

Es la pantalla principal y la única que ve **Usuario**. Se actualiza sola cada segundo y
medio. **Solo muestra lo que está habilitado.**

### 4.1 Botones generales

**ABRIR TODO** y **CERRAR TODO** dan la orden a **todos los actuadores habilitados** a la vez.

### 4.2 Tarjeta del servo

- **Estado:** ABIERTO, CERRADO o MANUAL (si se movió a mano a otro ángulo).
- **Grados:** dónde está ahora, a dónde va y cuáles son los ángulos de abierto y cerrado.
- Botones **ABRIR** y **CERRAR**.

### 4.3 Tarjeta de los relés

- **Estado** del par: ABIERTO o CERRADO (es la **última orden** dada).
- Cada salida, **encendida** o **apagada** (solo se encienden durante el pulso).
- El **pulso en curso**, por ejemplo *«Abriendo… 3,2 s»*. Si se pidió la orden contraria
  mientras se movía, puede verse *«Cerrando… 1,0 s · después abrirá»* (ver
  [8.4](#84-relés-orden-contraria-mientras-se-mueven)).
- Botones **ABRIR** y **CERRAR**.

### 4.4 Avisos que pueden aparecer

| Aviso | Qué significa |
|-------|---------------|
| **CIERRE PENDIENTE** | Se pidió cerrar, pero el sensor dice que la puerta está abierta. Se cerrará **solo** en cuanto la puerta quede cerrada. Si se pulsa **ABRIR**, se cancela |
| *«Ya está abierto»* / *«ya está cerrado»* | Se pidió algo que ya estaba hecho: no se hace nada |
| **Sin conexión** | El móvil no llega al equipo (fuera de alcance, otra red, equipo apagado). Reintenta solo |

### 4.5 Sensor y entradas

Muestra el estado del **sensor de cierre** (*PUERTA CERRADA* o *puerta abierta*) y de cada
**entrada** habilitada (por ejemplo, si la alarma está puesta).

### 4.6 Información

- **Hora del equipo** y de dónde la sacó.
- **Próxima acción** programada por el horario.
- Si **hoy es fecha anulada**.
- **Última acción** del servo y de los relés: qué se hizo, **quién** (la web, el horario,
  una entrada…) y **cuándo**.

### 4.7 Posición manual (servo)

Con **Llevar el servo a** se arrastra la barra para mover el servo a cualquier ángulo. El
estado pasa a **MANUAL**. Con **ABRIR** o **CERRAR** vuelve a sus posiciones normales.

---

## 5. Pantalla Horario

*(Solo Admin.)* Programa una apertura y un cierre automáticos al día.

1. Marca **Horario automático** para activarlo.
2. Elige la **Hora de apertura** y la **Hora de cierre**.
3. Elige los **Días de apertura** y los **Días de cierre**. Los botones **Todos** y **L–V**
   marcan los días rápidamente. Son independientes: por ejemplo, cerrar **todos los
   días** y abrir solo **de lunes a viernes**.
4. Añade las **Fechas anuladas** que necesites (feriados, vacaciones): elige la **Fecha**
   y pulsa **Añadir**. Para quitar una, pulsa la **✕** que tiene al lado.
5. Pulsa **GUARDAR HORARIO**.

**Cosas a tener en cuenta:**

- En una **fecha anulada no se abre automáticamente**, pero el **cierre programado sí se
  hace** (por seguridad).
- **Horario nocturno** (por ejemplo, abrir a las 20:00 y cerrar a las 06:00): el cierre
  ocurre el día siguiente, así que en **Días de cierre** hay que marcar los días en que
  realmente se cierra.
- El horario solo mueve los actuadores **habilitados** que tengan marcado **«Lo controla
  el horario»** (en la pantalla E/S). Debajo se indica sobre cuáles actúa.
- Se admiten hasta **40 fechas anuladas**. Las fechas pasadas se borran solas.
- Si el equipo está **apagado** a la hora programada, esa acción **no se recupera** después.
- Sin hora válida, el horario no actúa (ver [10](#10-la-hora-del-equipo)).

---

## 6. Pantalla E/S (entradas y salidas)

*(Solo Admin.)* Aquí se decide qué está conectado y cómo se comporta. Al terminar, pulsa
**GUARDAR E/S**.

### 6.1 Sensor de cierre

- **Habilitado:** con él activado, **solo se cierra con la puerta cerrada**; si no, el
  cierre queda pendiente. Viene **deshabilitado** (actívalo solo si está instalado).
- **Polaridad** (cómo está cableado; normalmente lo elige el instalador):
  - *Puerta cerrada con valor BAJO* (de fábrica, la más segura: si se corta el cable, el
    equipo cree que la puerta está abierta y **no cierra**).
  - *Puerta abierta con valor BAJO*. Ojo: con esta opción un cable cortado **no** impide
    el cierre.

### 6.2 Actuadores

Para el **servo** y para los **relés**:

- **Nombre:** el que verás en Control (por ejemplo «Portón» o «Cerradura»). Hasta 24 letras.
- **Habilitado:** si está desmarcado, el actuador ignora botones, horario y entradas, y
  no se muestra en Control.
- **Lo controla el horario:** si el horario automático lo mueve.
- **Módulo activo en BAJO** (cada relé): depende del módulo de relés instalado. Lo fija el
  instalador; no lo cambies si no sabes qué módulo es.

### 6.3 Salidas del par (relés o MOSFET)

| Campo | Qué hace |
|-------|----------|
| **Tipo de salida** | *Relé (encendido / apagado)* o *PWM para MOSFET*. Lo elige el instalador según lo conectado |
| **Tiempo de apertura / de cierre** | Cuánto tiempo (0,1 a 600 s) se enciende la salida en cada maniobra. Debe ser lo que tarda el mecanismo en hacer el recorrido completo |
| **Usar el mismo tiempo para abrir y cerrar** | Un solo tiempo para las dos |
| **Orden contraria durante un pulso** | Qué hacer si se pide abrir mientras cierra (o al revés). Ver [8.4](#84-relés-orden-contraria-mientras-se-mueven) |
| **Frecuencia, Ciclo útil, Rampa** | Solo en PWM: potencia del motor y arranque/parada suaves |

### 6.4 Entradas digitales

Para cada una de las 3 entradas:

- **Nombre** (por ejemplo «Alarma»).
- **Habilitada:** si está desmarcada, se ignora y no se muestra en Control.
- **Nivel activo:** cómo está cableada. *Desactivada con valor BAJO* (de fábrica) o
  *Activada con valor BAJO*. Lo elige el instalador.
- **Qué hace con el servo y qué hace con los relés:**
  - Acción al activarse: **Nada**, **Abrir** o **Cerrar**.
  - **Con vuelta:** al desactivarse hace lo contrario (alarma puesta = cerrar; alarma
    quitada = abrir).
  - **Solo al activarse:** al desactivarse no hace nada.
- **Solo en fechas anuladas:** la entrada solo actúa los días marcados como fecha anulada.

**De fábrica**, la **Entrada 1 es la alarma**: al ponerse la alarma **cierra** el servo y los
relés y al quitarse los **abre**, y solo en fechas anuladas.

> Las entradas actúan **solo cuando cambian** (al activarse o desactivarse), no todo el
> tiempo. Por eso los botones de la web siguen funcionando aunque una entrada se quede
> activada.

---

## 7. Pantalla Ajustes

*(Solo Admin.)*

### 7.1 Servo

- **Tipo de servo (recorrido):** 45°, 90°, 180° o 360°. **Elígelo antes de conectar un
  servo nuevo:** con el tipo equivocado puede forzar contra su tope.
- **Abierto (grados)** y **Cerrado (grados)**: posiciones de abrir y cerrar. Truco: mueve
  el servo con la posición manual de Control hasta el punto exacto y pulsa **Usar actual**.
- **Calibración avanzada** (*Pulso en 0°* y *Pulso en el máximo*): solo si el servo no llega
  a sus extremos o zumba contra el tope. **Valores típicos del tipo elegido** los restaura.
- Pulsa **GUARDAR SERVO**.

### 7.2 LED de estado

- **Brillo:** de 0 % (apagado) a 100 %. De fábrica, 5 %.
- **Apagar de noche:** apaga el LED entre las horas **Desde** y **Hasta** (necesita que el
  equipo tenga hora).
- Pulsa **GUARDAR LED**.

### 7.3 Reloj

Muestra la hora del equipo y de dónde la obtiene. **Sincronizar con este dispositivo** le
pasa la hora de tu móvil u ordenador (ver [10](#10-la-hora-del-equipo)).

### 7.4 Conectar a otra red Wi-Fi

Sirve para que el equipo tenga hora de Internet y para entrar desde la red de casa u
oficina sin cambiar de Wi-Fi.

1. Pulsa **Buscar redes** y elige la tuya.
2. Escribe la **Clave de esa red** y pulsa **CONECTAR**.
3. Si funciona, la web muestra la nueva dirección y una cuenta atrás: **la red propia del
   equipo se apaga a los 60 segundos**. A partir de ahí entra por
   **`https://servo-esp32.local/`** desde esa red.

- La red solo se guarda **si la conexión funciona**. Con una clave errónea se descarta.
- Solo redes con seguridad **WPA2 o WPA3**.
- Si esa red falla durante **30 segundos**, la red propia del equipo **vuelve a encenderse
  sola**: nunca te quedas sin forma de entrar.
- **Olvidar la red guardada** borra esa red: el equipo se reinicia con su red propia
  encendida y conserva el resto de la configuración.

### 7.5 Actualizar firmware

Ver [12](#12-actualizar-el-firmware).

### 7.6 Usuario (solo Control)

Da acceso a otra persona solo para abrir y cerrar.

- **Activar o cambiar la contraseña:** escribe la **Nueva contraseña** (8 a 128
  caracteres), **Repítela**, confirma con **tu** contraseña de Admin y pulsa **GUARDAR
  CONTRASEÑA**.
- **DESACTIVAR:** Usuario ya no podrá entrar.
- Cualquier cambio **cierra la sesión** que Usuario tenga abierta.

### 7.7 Valores de fábrica

Ver [11](#11-valores-de-fábrica).

---

## 8. Cómo se comporta el equipo

### 8.1 Situaciones habituales

| Situación | Qué pasa |
|-----------|----------|
| Se pide **cerrar** con el sensor habilitado y la **puerta abierta** | No cierra: queda **CIERRE PENDIENTE** y cierra solo en cuanto la puerta queda cerrada |
| Se pide **abrir** con un cierre pendiente | Abre y cancela el cierre pendiente |
| Se pide abrir algo **ya abierto** (o cerrar algo ya cerrado) | No hace nada y la web lo avisa |
| Actuador **deshabilitado** | Ignora todo. Si son los relés, se apagan las dos salidas al momento |
| Sensor de cierre **deshabilitado** | Cierra sin comprobar la puerta |
| **Fecha anulada** a la hora de apertura | No abre (sí con los botones o las entradas) |
| **Fecha anulada** a la hora de cierre | Cierra igualmente |
| Equipo **sin hora** | El horario no actúa. Los botones y las entradas sí funcionan |

### 8.2 Corte de luz

Al volver la luz:

- El **servo** vuelve a la posición que tenía (abierto o cerrado).
- Los **relés** recuerdan si estaban abiertos o cerrados pero **no se mueven**: no dan
  ningún pulso al encender. Un pulso que estuviera en marcha o un cierre pendiente se
  pierden.
- Las acciones del horario que tocaban mientras no había luz **no se recuperan**.
- La hora se recupera del reloj con pila (si está instalado), de Internet o del primer
  móvil que entre en la web.

### 8.3 Relés: cómo funcionan los pulsos

- **Abrir:** la salida 1 se enciende el **tiempo de apertura** y se apaga sola.
- **Cerrar:** la salida 2 se enciende el **tiempo de cierre** y se apaga sola.
- En reposo las dos están apagadas. **Nunca se encienden las dos a la vez**: entre una y
  otra siempre pasan al menos 0,2 segundos con las dos apagadas, para proteger el motor.
- Pedir abrir cuando ya está abierto no da otro pulso.

### 8.4 Relés: orden contraria mientras se mueven

Si se pide **abrir mientras está cerrando** (o al revés), el equipo hace lo que se haya
elegido en *E/S → Orden contraria durante un pulso*:

| Opción | Qué hace | Ejemplo (cerrar dura 5 s; a los 2 s se pide abrir) |
|--------|----------|---------------------------------------------------|
| **Esperar a que termine y después hacerla** (de fábrica) | Termina la maniobra en curso y después hace la nueva entera. En Control se ve *«· después abrirá»*. Si antes se vuelve a pedir lo que estaba haciendo, la orden guardada se anula | Termina de cerrar (3 s más) y después abre 5 s |
| **Cortar y volver solo lo recorrido** | Corta y vuelve el mismo tiempo que llevaba moviéndose, para que el recorrido no se descuadre | Corta y abre 2 s |
| **Cortar y dar el pulso completo** | Corta y hace la nueva maniobra con su tiempo entero | Corta y abre 5 s |

> «Volver lo recorrido» calcula por tiempo (no hay sensor de posición): si el motor va
> más rápido en un sentido que en el otro, puede no quedar exacto.

---

## 9. El LED de estado

El LED de la placa combina tres datos: si la **alarma** (Entrada 1) está puesta, si los
relés están **abiertos** (si están deshabilitados, se mira el servo) y si la **puerta** está
cerrada (solo con el sensor habilitado).

| Alarma | Apertura | Puerta | LED | Significado |
|--------|----------|--------|-----|-------------|
| No | Abierto | Abierta | 🟢 Verde fijo | Abierto, normal |
| No | Abierto | Cerrada | 🟢 Verde parpadeando | Se dio la orden de abrir pero la puerta aún no se movió |
| No | Cerrado | Cerrada | ⚪ Blanco tenue | Cerrado, en reposo |
| No | Cerrado | Abierta | 🟠 Ámbar parpadeando | Puerta abierta sin orden (no cerró o la abrieron a mano) |
| Sí | Cerrado | Cerrada | 🔵 Azul fijo | Todo seguro con la alarma puesta |
| Sí | Abierto | Cerrada | 🟣 Magenta fijo | Alarma puesta y orden de abrir |
| Sí | Abierto | Abierta | 🔴 Rojo fijo | Abierto con la alarma puesta |
| Sí | Cerrado | Abierta | 🔴 **Rojo parpadeo rápido** | **Posible intrusión**: puerta abierta sin orden con la alarma puesta |

Con el sensor de cierre **deshabilitado**: sin alarma, verde (abierto) o blanco tenue
(cerrado); con alarma, magenta (abierto) o azul (cerrado).

Otras señales, de mayor a menor prioridad:

| LED | Cuándo |
|-----|--------|
| Rojo, verde y azul seguidos | Prueba del LED al encender (1 segundo) |
| 🟡 Amarillo parpadeando → amarillo fijo → 🔴 rojo fijo | Se está manteniendo pulsado el botón de valores de fábrica (ver [11](#11-valores-de-fábrica)) |
| Apagado | Modo noche (si está activado) |
| 🟠 Ámbar fijo | Cierre pendiente: esperando a que la puerta quede cerrada |
| El color de la tabla con **parpadeo rápido** | Los relés están dando un pulso (o el servo se está moviendo) |

> El LED **no** indica el estado del Wi-Fi.

---

## 10. La hora del equipo

La hora es necesaria para el horario y las fechas anuladas. El equipo la obtiene, por
orden de preferencia, de:

1. **Internet**, si está conectado a una red con Internet. Es la más fiable.
2. **Tu móvil u ordenador**, cada vez que alguien (Admin o Usuario) entra en la web: se
   envía sola cada 10 minutos, o al pulsar *Sincronizar con este dispositivo*.
3. **El reloj con pila** (DS3231, opcional), que la conserva aunque se corte la luz.

- La **zona horaria** se toma del dispositivo con el que se entra en la web.
- **Sin reloj con pila ni Internet**, tras un corte de luz el equipo **no tiene hora** hasta
  que alguien entra en la web: mientras tanto, el horario no actúa.
- Si en Ajustes → Reloj aparece *«El reloj DS3231 no tiene hora válida»*, la pila del reloj
  está agotada o es nuevo: se corrige solo en la próxima sincronización. Si se repite,
  cambia la pila.

---

## 11. Valores de fábrica

Hay dos niveles. **Los dos reinician el equipo.**

| Nivel | Qué borra | Qué conserva |
|-------|-----------|--------------|
| **Solo Wi-Fi** | La red de casa u oficina guardada (vuelve la red propia del equipo) | Todo lo demás |
| **Todo** | Además: servo, ángulos, horario, fechas anuladas, nombres, configuración de E/S, LED y la contraseña de Usuario (queda desactivado) | Contraseña de Admin, red propia del equipo y certificado |

### Desde la web

*Ajustes → Valores de fábrica*: pulsa **SOLO WI-FI** o **TODO** y escribe la contraseña de
Admin para confirmar.

### Con el botón de la placa

Mantén pulsado el botón de valores de fábrica y fíjate en el LED:

| Tiempo pulsado | LED | Al soltar |
|----------------|-----|-----------|
| Menos de 5 s | 🟡 Amarillo parpadeando | No pasa nada (se cancela) |
| Entre 5 y 10 s | 🟡 Amarillo fijo | Se borra **solo el Wi-Fi** |
| 10 s o más | 🔴 Rojo fijo | Se borra **todo** |

> Tras borrar **todo**, el servo vuelve al tipo de fábrica (360°). Si el servo instalado es
> de menor recorrido, **desconéctalo**, elige su tipo en Ajustes y vuelve a conectarlo.
> Después hay que volver a configurar horario, E/S y ángulos.

---

## 12. Actualizar el firmware

Solo se aceptan actualizaciones **firmadas por el autor**: un archivo de otra procedencia
se rechaza aunque se conozca la contraseña.

1. Consigue el archivo de actualización (termina en **`.sgota`**) de quien mantiene el equipo.
2. *Ajustes → Actualizar firmware*: elige el **Archivo**, escribe la contraseña de Admin en
   **Confirma con la contraseña de administrador** y pulsa **ACTUALIZAR**.
3. Espera sin cerrar la página (puede tardar un par de minutos). El equipo comprueba el
   archivo y se reinicia.

**Vuelta atrás automática:** si la versión nueva no arranca bien, el equipo vuelve solo a la
anterior. Durante el **primer minuto** tras actualizar, no lo desenchufes ni hagas valores de
fábrica: un reinicio en ese momento también vuelve a la versión anterior.

Tu configuración se conserva al actualizar.

---

## 13. Solución de problemas

| Problema | Qué hacer |
|----------|-----------|
| No veo la red Wi-Fi del equipo | Puede estar conectado a la red de casa (la propia se apaga): entra por `https://servo-esp32.local/`. Si no, haz *valores de fábrica → solo Wi-Fi* con el botón (5–10 s) |
| La página no carga | Escribe `https://` (no `http://`). Comprueba que estás conectado a la red correcta. Si el móvil cambia solo a otra red porque esta «no tiene Internet», desactiva los datos móviles un momento |
| `servo-esp32.local` no funciona | Algunos Android antiguos no lo admiten: usa la dirección IP que te dio el instalador o la que muestra Ajustes |
| Aviso de «conexión no segura» | Normal la primera vez (ver [3.2](#32-el-aviso-de-conexión-no-segura)) |
| «Demasiados intentos. Espera… s» al entrar | Espera el tiempo de bloqueo (ver [3.5](#35-contraseña-equivocada)) |
| Usuario no puede entrar | Admin debe activarlo poniéndole contraseña (Ajustes → Usuario) |
| Me echa de la sesión | Pasaron 15 minutos sin uso o el equipo se reinició: vuelve a entrar |
| Un actuador no aparece en Control | Está **deshabilitado** en E/S |
| No cierra y sale «CIERRE PENDIENTE» | El sensor dice que la puerta está abierta. Ciérrala; o revisa el sensor y su polaridad en E/S |
| El horario no hace nada | Comprueba: horario activado y guardado, días marcados, el actuador con «Lo controla el horario», que no sea fecha anulada (solo para abrir) y que el equipo **tenga hora** |
| La hora está mal | Entra en la web desde un móvil con la hora correcta y pulsa *Sincronizar con este dispositivo* |
| Los relés no llegan al final del recorrido | Aumenta el **tiempo de apertura / cierre** en E/S |
| El servo zumba o fuerza en un extremo | Revisa el **tipo de servo** y la calibración en Ajustes |
| El LED no se enciende | Brillo a 0 %, modo noche activo, o (raro) la placa usa otro pin para el LED: avisa al instalador |
| La alarma abre cuando no debería | Revisa en E/S el **nivel activo** de la entrada y si es *Con vuelta* o *Solo al activarse* |

---

## 14. Seguridad y buenas prácticas

- **No compartas la contraseña de Admin.** Para quien solo tenga que abrir y cerrar, usa
  **Usuario**.
- Pulsa **Salir** al terminar, sobre todo en dispositivos compartidos.
- La conexión está **cifrada** (HTTPS) y la red propia usa **WPA2/WPA3**.
- Las acciones delicadas (valores de fábrica, actualizar, cambiar la contraseña de
  Usuario) **piden de nuevo la contraseña** de Admin.
- Quien tenga acceso físico a la placa puede borrar la configuración con el botón, pero
  **no** puede cambiar la contraseña de Admin. Instala la placa en un lugar protegido.
- Si una entrada es una alarma o un sensor de seguridad, deja el **nivel activo** de forma
  que un **cable cortado** lleve a la acción segura (normalmente, cerrar).

---

## 15. Anexo para el instalador: conexiones

Placa: **ESP32-S3 HW-678** (compatible con la ESP32-S3-DevKitC-1). El mapa completo de la
placa está en [PINOUT.md](PINOUT.md).

### 15.1 Cómo encontrar cada pin

Coloca la placa **con los conectores USB hacia abajo**, mirando los componentes:

- El conector de la **izquierda** es **J1** y el de la **derecha** es **J3**.
- Los pines se numeran **de arriba abajo, del 01 al 22**: el 01 es el más alejado de los USB.
- Todo el cableado va en **J1**. De J3 solo se usan sus pines **GND** si hacen falta más masas.

```
              ┌──────────────────────────┐
  J1 (izq.)   │                          │   J3 (der.)
 01  3V3  ●───┤  → VCC del DS3231 (3,3V) │───●  GND   01
 02  3V3  ●───┤                          │───●  TX    02   (no usar)
 03  RST  ●───┤                          │───●  RX    03   (no usar)
 04  IO4  ●───┤  ← Entrada 1 (alarma)    │───●  IO1   04
 05  IO5  ●───┤  ← Sensor de cierre      │───●  IO2   05
 06  IO6  ●───┤  ← Entrada 2             │───●  IO42  06
 07  IO7  ●───┤  ← Entrada 3             │───●  IO41  07
 08  IO15 ●───┤                          │───●  IO40  08
 09  IO16 ●───┤                          │───●  IO39  09
 10  IO17 ●───┤  → Salida 1 (ABRIR)      │───●  IO38  10
 11  IO18 ●───┤  → Salida 2 (CERRAR)     │───●  IO37  11   (no usar)
 12  IO8  ●───┤  ↔ DS3231 SDA            │───●  IO36  12   (no usar)
 13  IO3  ●───┤    (no usar)             │───●  IO35  13   (no usar)
 14  IO46 ●───┤    (no usar)             │───●  IO0   14   (no usar)
 15  IO9  ●───┤  ↔ DS3231 SCL            │───●  IO45  15   (no usar)
 16  IO10 ●───┤                          │───●  IO48  16   LED (integrado)
 17  IO11 ●───┤                          │───●  IO47  17
 18  IO12 ●───┤                          │───●  IO21  18
 19  IO13 ●───┤  ← Botón valores fábrica │───●  IO20  19   (no usar)
 20  IO14 ●───┤  → Servo (señal)         │───●  IO19  20   (no usar)
 21  5V   ●───┤                          │───●  GND   21
 22  GND  ●───┤  masa común              │───●  GND   22
              │      [USB]    [USB]      │
              └──────────────────────────┘
```

Los pines marcados **(no usar)** tienen funciones internas (arranque, memoria, USB): no
conectes nada en ellos.

### 15.2 Dónde va cada cable

| Periférico | Cable del periférico | Pin de la placa |
|------------|----------------------|-----------------|
| **Servo** | Señal (naranja / amarillo) | **J1-20** (GPIO14) |
| | + (rojo) | **Fuente externa de 5–6 V** (no la placa) |
| | − (marrón / negro) | − de la fuente **y** **J1-22** (GND) |
| **Salidas del par** (módulo de 2 relés o drivers MOSFET) | IN1 (abrir) | **J1-10** (GPIO17) |
| | IN2 (cerrar) | **J1-11** (GPIO18) |
| | GND | **J1-22** (GND) |
| | VCC del módulo | Según el módulo: **J1-21** (5V) si es de 5 V y consume poco; si no, fuente externa (con GND común) |
| **Entrada 1** (alarma) | Contacto: un extremo | **J1-04** (GPIO4) |
| | Contacto: otro extremo | GND (**J1-22** o **J3-01/21/22**) |
| **Entrada 2** | Contacto | **J1-06** (GPIO6) y GND |
| **Entrada 3** | Contacto | **J1-07** (GPIO7) y GND |
| **Sensor de cierre** (final de carrera, reed, contacto) | Contacto | **J1-05** (GPIO5) y GND |
| **Botón de valores de fábrica** (pulsador normalmente abierto) | Contacto | **J1-19** (GPIO13) y GND |
| **Reloj DS3231** (opcional) | VCC | **J1-01** (3V3) — **nunca a 5 V** |
| | GND | **J1-22** (GND) |
| | SDA | **J1-12** (GPIO8) |
| | SCL | **J1-15** (GPIO9) |
| **LED de estado** | — | Integrado en la placa (GPIO48, J3-16): no se conecta nada |

**Masas (GND) disponibles:** J1-22, J3-01, J3-21 y J3-22. Como varios periféricos necesitan
GND y J1 solo tiene uno, usa una **regleta o bornera de masa común** unida a J1-22.

**Alimentación disponible:** 3,3 V en J1-01 y J1-02; 5 V en J1-21 (viene del USB o de la
fuente de la placa, con poca corriente: no alimentes el servo ni motores desde aquí).

**Recomendaciones:**

- Usa **módulos de relé** (con transistor y diodo), nunca la bobina de un relé directa al pin.
- Con MOSFET (PWM): MOSFET de canal N de nivel lógico o driver de gate, ~100 Ω en serie con
  el gate, 10 kΩ de gate a GND y diodo de libre circulación en motores o bobinas.
- Las entradas tienen resistencia *pull-up* interna: sin nada conectado se leen como
  **ALTO**.
- Los relés y el sensor de cierre vienen **deshabilitados**: habilítalos en E/S cuando estén
  conectados. Habilitar los relés no da ningún pulso.
- Ajusta los **tiempos de pulso** midiendo cuánto tarda el mecanismo en su recorrido completo.
- La puesta en marcha técnica (programar la placa, generar contraseñas y certificado,
  claves de actualización) está en el [README](../README.md).

---

## 16. Glosario

| Término | Significado |
|---------|-------------|
| **Actuador** | Lo que se mueve: el servo o el par de relés |
| **Par de relés** | Las dos salidas que trabajan juntas: la 1 abre y la 2 cierra |
| **Pulso** | El tiempo que una salida del par permanece encendida en cada maniobra |
| **Habilitado** | Activo. Un elemento deshabilitado se ignora y no se muestra en Control |
| **Fecha anulada** | Día sin apertura automática (feriados, vacaciones) |
| **Cierre pendiente** | Orden de cerrar que espera a que el sensor detecte la puerta cerrada |
| **Con vuelta** | La entrada hace una acción al activarse y la contraria al desactivarse |
| **Valor BAJO / ALTO** | Pin conectado a GND (BAJO) o sin conectar / a 3,3 V (ALTO) |
| **Red propia del equipo (AP)** | La red Wi-Fi que crea el equipo para conectarse a él directamente |
| **Firmware** | El programa que lleva dentro el equipo |

---

© 2026 **Juan Martin Muschietti**. ServoGate: diseño, firmware y web. Todos los derechos
reservados.
