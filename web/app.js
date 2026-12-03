// Lógica del panel: sondeo del estado, mandos, horario, ajustes y Wi-Fi.
// Datos del servidor SIEMPRE con textContent (nunca innerHTML): los SSID son texto hostil.
'use strict';
(() => {
  const $ = (id) => document.getElementById(id);
  const POLL_MS = 1500;        // refresco del estado
  const TIMEOUT_MS = 5000;     // una petición más lenta se considera fallida
  const SEND_GAP_MS = 120;     // como mucho ~8 órdenes/s mientras se arrastra el slider
  const SCAN_LIMIT_MS = 20000;
  const TIME_SYNC_MS = 10 * 60 * 1000;
  const FIRMWARE_TIMEOUT_MS = 3 * 60 * 1000;  // subir y verificar ~1 MB por el AP
  // Lunes primero; el bit es el de getDay() (0 = domingo).
  const DAYS = [['L', 1], ['M', 2], ['X', 3], ['J', 4], ['V', 5], ['S', 6], ['D', 0]];
  const SERVO_TYPES = [45, 90, 180, 360];
  const SCALE_STEP = { 45: 15, 90: 30, 180: 45, 360: 90 };  // marcas grandes y etiquetas
  // Pulsos habituales de cada tipo (punto de partida; cada modelo puede variar).
  const typicalPulses = (range) => (range <= 90 ? [1000, 2000] : [500, 2500]);
  const SOURCES = { web: 'la web', horario: 'el horario', arranque: 'el arranque' };
  const ACTION_LABELS = [['none', 'Nada'], ['open', 'Abrir'], ['close', 'Cerrar']];
  const MODE_LABELS = [['return', 'Con vuelta'], ['high', 'Solo al activarse']];
  // Nivel activo de una entrada: qué significa el pin en BAJO (a GND) para la alarma.
  const LEVEL_LABELS = [['high', 'Desactivada con valor BAJO'], ['low', 'Activada con valor BAJO']];
  // Polaridad del sensor de cierre: qué significa su pin en BAJO.
  const SENSOR_LABELS = [['closed', 'Puerta cerrada con valor BAJO'], ['open', 'Puerta abierta con valor BAJO']];
  const STATE_LABELS = { open: 'ABIERTO', closed: 'CERRADO', manual: 'MANUAL' };
  const CLOCK_SOURCES = { ntp: 'Internet (NTP)', browser: 'tu dispositivo', rtc: 'el reloj DS3231',
    retained: 'memoria interna', none: 'sin fuente' };
  const RTC_TEXT = {
    ok: 'Reloj DS3231 conectado: guarda la hora aunque se vaya la luz.',
    stopped: 'El reloj DS3231 no tiene hora válida (¿pila agotada o módulo nuevo?): se pondrá en hora con la próxima sincronización.',
    absent: 'Sin reloj DS3231: tras un corte de luz hará falta Internet o entrar en la web para recuperar la hora.',
  };

  let csrf = '';
  let role = null;             // 'admin' | 'user' (Usuario: solo la pantalla Control)
  let state = null;
  let cfg = null;              // configuración tal como está guardada en el ESP32
  let ioCfg = null;            // configuración de E/S guardada (pestaña E/S)
  let ioUi = null;             // campos del formulario de E/S
  let holidays = [];           // lista en edición (se guarda con "Guardar horario")
  let dragging = false;
  let lastSendAt = 0;
  let pendingAngle = null;
  let sendTimer = null;
  let failures = 0;
  let selectedSsid = null;
  let lastTimeSync = 0;
  let scaleMax = 0;            // recorrido con el que se dibujó la escala del slider
  let selectedRange = null;    // tipo de servo elegido en Ajustes (sin guardar aún)
  let uploading = false;       // subida de firmware en curso

  const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

  // ------------------------------------------------------------ red ---
  // fetch con timeout: si la red se cae, no deja la petición colgada.
  async function request(path, options = {}, timeoutMs = TIMEOUT_MS) {
    const ctrl = new AbortController();
    const timer = setTimeout(() => ctrl.abort(), timeoutMs);
    try {
      const res = await fetch(path, { ...options, signal: ctrl.signal,
        credentials: 'same-origin', cache: 'no-store' });
      if (res.status === 401) { location.replace('/login'); throw new Error('sesión caducada'); }
      if (res.status === 429) throw new Error('demasiado seguido, espera unos segundos');
      let data = null;
      try { data = await res.json(); } catch (e) { data = null; }
      if (!res.ok) throw new Error(data && data.error ? data.error : 'el servidor respondió ' + res.status);
      return data;
    } finally {
      clearTimeout(timer);
    }
  }

  // POST con el token CSRF: sin él, el servidor rechaza cualquier cambio.
  function post(path, params) {
    return request(path, {
      method: 'POST',
      headers: { 'Content-Type': 'application/x-www-form-urlencoded', 'X-CSRF-Token': csrf },
      body: new URLSearchParams(params).toString(),
    });
  }

  let toastTimer = null;
  // Aviso flotante: rojo para errores, naranja para información.
  function showToast(message, isInfo) {
    const box = $('error');
    box.textContent = message || '';
    box.className = 'toast' + (isInfo ? ' info' : '');
    box.setAttribute('role', isInfo ? 'status' : 'alert');
    box.hidden = !message;
    clearTimeout(toastTimer);
    if (message) toastTimer = setTimeout(() => { box.hidden = true; }, 6000);
  }
  const showError = (message) => showToast(message, false);
  const showInfo = (message) => showToast(message, true);

  function setMsg(id, text, isError) {
    const el = $(id);
    el.textContent = text;
    el.className = 'msg' + (isError ? ' err' : '');
  }

  // ------------------------------------------------------- pestañas ---
  const tabs = [['tabControl', 'paneControl'], ['tabSchedule', 'paneSchedule'], ['tabIo', 'paneIo'],
    ['tabSettings', 'paneSettings']];
  function selectTab(tabId, remember = true) {
    for (const [t, p] of tabs) {
      $(t).setAttribute('aria-selected', String(t === tabId));
      $(p).hidden = t !== tabId;
    }
    if (!remember) return;
    try { localStorage.setItem('tab', tabId); } catch (e) { /* sin almacenamiento: no pasa nada */ }
  }
  for (const [t] of tabs) $(t).addEventListener('click', () => selectTab(t));

  // Usuario solo ve Control (el servidor además le niega el resto de la API).
  function applyRole(newRole) {
    if (newRole === role) return;
    role = newRole;
    $('who').textContent = role === 'admin' ? 'Admin' : 'Usuario';
    // Las pestañas empiezan ocultas (index.html) hasta saber quién ha entrado.
    $('tabs').hidden = role !== 'admin';
    if (role === 'admin') {
      try { const saved = localStorage.getItem('tab'); if (saved && $(saved)) selectTab(saved); } catch (e) { /* nada */ }
    } else {
      $('apBanner').hidden = true;
      selectTab('tabControl', false);  // no pisa la pestaña recordada de Admin
      $('noActuators').textContent = 'No hay ningún actuador habilitado (lo configura el administrador).';
    }
  }

  // ------------------------------------------- escala del slider ---
  // Etiquetas bajo el slider de posición manual según el recorrido del servo.
  function buildScale(max) {
    scaleMax = max;
    const step = SCALE_STEP[max] || 90;
    const scale = $('scale');
    scale.replaceChildren();
    for (let a = 0; a <= max; a += step) {
      const label = document.createElement('span');
      label.textContent = a + '°';
      scale.append(label);
    }
  }

  // --------------------------------------------------------- textos ---
  // "2026-11-21 08:00" -> "hoy 08:00" / "mañana 08:00" / "vie 21/11 08:00"
  function friendlyAt(at, nowText) {
    if (!at) return '';
    const [date, time] = at.split(' ');
    const today = (nowText || '').split(' ')[0];
    if (date === today) return 'hoy ' + time;
    if (today) {
      const t = new Date(today + 'T00:00:00');
      t.setDate(t.getDate() + 1);
      const tomorrow = t.getFullYear() + '-' + String(t.getMonth() + 1).padStart(2, '0') + '-' + String(t.getDate()).padStart(2, '0');
      if (date === tomorrow) return 'mañana ' + time;
    }
    return friendlyDate(date) + ' ' + time;
  }

  function friendlyDate(ymd) {
    const d = new Date(ymd + 'T00:00:00');
    return d.toLocaleDateString('es', { weekday: 'short', day: '2-digit', month: '2-digit', year: 'numeric' });
  }

  function tzLabel(minutes) {
    const sign = minutes < 0 ? '-' : '+';
    const abs = Math.abs(minutes);
    return 'UTC' + sign + String(Math.floor(abs / 60)).padStart(2, '0') + ':' + String(abs % 60).padStart(2, '0');
  }

  // IMPORTANTE: los SSID los elige cualquiera que esté cerca, así que se tratan
  // como texto hostil: siempre textContent, nunca innerHTML.
  function renderSta(sta) {
    let text;
    if (sta.state === 'connected') text = 'Conectada a «' + sta.ssid + '» · IP ' + sta.ip + ' · ' + sta.rssi + ' dBm';
    else if (sta.state === 'connecting') text = 'Conectando a «' + sta.ssid + '»…';
    else if (sta.state === 'retrying') text = '«' + sta.ssid + '»: reintentando…';
    else text = 'Sin red configurada';
    if (sta.error) text += ' — ' + sta.error;
    $('staStatus').textContent = text;
    $('forget').hidden = sta.state === 'idle';
  }

  // Al conectarse a otra red, el AP propio se apaga: hay que avisar ANTES de
  // que este dispositivo pierda la conexión y decirle dónde seguir.
  function renderAp(ap, sta) {
    const apTexts = {
      on: 'Red propia del ESP32: encendida.',
      off: 'Red propia del ESP32: apagada. Se vuelve a encender sola si esta red falla 30 s o si la olvidas.',
      failing: 'Red propia del ESP32: reintentando…',
    };
    $('apStatus').textContent = apTexts[ap.state] || '';
    const banner = $('apBanner');
    if (ap.offIn >= 0 && sta.state === 'connected') {
      banner.textContent = 'Conectado a «' + sta.ssid + '». La red propia del ESP32 se apagará en ' + ap.offIn +
        ' s. Después conéctate a «' + sta.ssid + '» y entra en https://' + ap.host + '/ o https://' + sta.ip + '/';
      banner.hidden = false;
    } else {
      banner.hidden = true;
    }
  }

  function render(s) {
    state = s;
    csrf = s.csrf;
    applyRole(s.role);
    const door = s.door;
    if (door.max !== scaleMax) buildScale(door.max);

    const labels = { open: 'ABIERTO', closed: 'CERRADO', manual: 'MANUAL' };
    const label = $('stateLabel');
    label.textContent = door.moving ? (door.state === 'open' ? 'ABRIENDO' : door.state === 'closed' ? 'CERRANDO' : 'MOVIENDO') : labels[door.state];
    label.className = 'state ' + door.state + (door.moving ? ' moving' : '');
    $('angleNow').textContent = door.current;
    $('angleTarget').textContent = door.target;
    $('legOpen').textContent = door.open;
    $('legClosed').textContent = door.closed;
    const servo = s.actuators[0];
    $('servoName').textContent = servo.name;
    // Lo deshabilitado no se muestra en Control (se configura en la pestaña E/S).
    $('servoBox').hidden = !servo.enabled;
    $('manualCard').hidden = !servo.enabled;
    $('lastBox').hidden = !servo.enabled;
    const anyEnabled = s.actuators.some((a) => a.commandable && a.enabled);
    $('allCard').hidden = !anyEnabled;
    $('noActuators').hidden = anyEnabled;
    $('btnOpen').disabled = !door.ready;
    $('btnClose').disabled = !door.ready;
    $('servoPending').hidden = !servo.pending;
    renderRelays(s.actuators, s.pulse);
    renderInputs(s.inputs, s.sensor);
    renderPending(s.actuators, s.sensor);
    const scheduled = s.actuators.filter((a) => a.commandable && a.enabled && a.scheduled)
      .map((a) => (a.id === 'relay1' ? 'los relés' : a.name));
    $('schedTargets').textContent = scheduled.length
      ? 'Actúa sobre: ' + scheduled.join(', ') + ' (se elige en la pestaña E/S).'
      : 'Ningún actuador habilitado lo usa (se elige en la pestaña E/S).';

    $('angle').max = String(door.max);
    if (!dragging && pendingAngle === null) {
      $('angle').value = String(door.target);
      $('angleValue').textContent = door.target + '°';
    }

    const clock = s.clock;
    $('iClock').textContent = clock.valid ? clock.now.split(' ')[1] + ' · ' + friendlyDate(clock.now.split(' ')[0]) : 'Sin hora';
    $('clockInfo').textContent = (clock.valid
      ? 'Hora: ' + clock.now + ' (' + tzLabel(clock.tz) + '), tomada de ' + CLOCK_SOURCES[clock.source] + '.'
      : 'El ESP32 aún no tiene hora: conéctalo a una red con Internet o pulsa sincronizar. Sin hora no se aplica el horario.') +
      ' ' + (RTC_TEXT[clock.rtc] || '');

    if (!s.schedule.enabled) $('iNext').textContent = 'Horario desactivado';
    else if (!clock.valid) $('iNext').textContent = 'Esperando hora';
    else if (s.next.valid) $('iNext').textContent = (s.next.action === 'open' ? 'Abrir ' : 'Cerrar ') + friendlyAt(s.next.at, clock.now);
    else $('iNext').textContent = 'Ninguna (sin días marcados)';

    if (s.reset) {  // solo Admin recibe sistema y Wi-Fi
      $('rPin').textContent = s.reset.pin;
      $('rWifiHold').textContent = s.reset.wifiHold;
      $('rAllHold').textContent = s.reset.allHold;
      renderFirmware(s.firmware);
      renderUser(s.user);
    }
    // Nombre real de la red propia (está en secrets.h y puede no ser «Servo»).
    if (s.ap) for (const el of document.querySelectorAll('.apSsid')) el.textContent = s.ap.ssid;

    const today = $('iToday');
    today.replaceChildren();
    if (!clock.valid) {
      today.textContent = '—';
    } else if (s.today.holiday) {
      const tag = document.createElement('span');
      tag.className = 'tag';
      tag.textContent = 'FECHA ANULADA';
      today.append(tag);
    } else {
      today.textContent = 'Día normal';
    }

    // Última acción del servo y del par de relés: "Cerrado por el horario · hoy 19:30".
    const verbs = { open: 'Abierto', closed: 'Cerrado', manual: 'Posición manual' };
    const lastText = (last) => (last && last.source
      ? verbs[last.state] + ' por ' + sourceLabel(last.source, s.inputs) + (last.at ? ' · ' + friendlyAt(last.at, clock.now) : '')
      : '—');
    $('iLast').textContent = lastText(s.last);
    const relays = s.actuators.find((a) => a.id === 'relay1');
    $('relayLastBox').hidden = !relays || !relays.enabled;  // deshabilitado: no se muestra
    $('iRelayLast').textContent = lastText(s.relayLast);

    if (s.sta) {
      renderSta(s.sta);
      renderAp(s.ap, s.sta);
    }
    $('dot').className = 'dot ok';
    $('link').textContent = typeof s.clients === 'number' ? 'En línea · ' + s.clients + ' disp.' : 'En línea';
  }

  // "entrada 2" -> nombre que le dio el usuario.
  function sourceLabel(source, inputs) {
    const m = /^entrada (\d)$/.exec(source);
    if (m && inputs[Number(m[1]) - 1]) return 'la entrada «' + inputs[Number(m[1]) - 1].name + '»';
    return SOURCES[source] || source;
  }

  // ------------------------------------------- relés y entradas ---
  const relayUiPair = {};  // tarjeta del par de relés en Control

  // Salida del par ahora mismo: nivel en ‰ (0 = apagada). En PWM se muestra el %.
  function relayTag(el, level, pwm) {
    const on = level > 0;
    el.textContent = on ? (pwm ? 'ENCENDIDA ' + Math.round(level / 10) + ' %' : 'ENCENDIDA') : 'apagada';
    el.className = 'tag' + (on ? '' : ' off');
  }

  const seconds = (ms) => (ms / 1000).toFixed(1).replace('.', ',') + ' s';

  // Pulso en curso: "Abriendo… 3,2 s", "Cerrando… 1,0 s · después abrirá",
  // "Cerrar tras el tiempo muerto…" o nada.
  function pulseText(pulse) {
    if (!pulse || pulse.active === 'none') return '';
    if (pulse.deadTime) return (pulse.active === 'open' ? 'Abrir' : 'Cerrar') + ' tras el tiempo muerto…';
    const now = (pulse.active === 'open' ? 'Abriendo… ' : 'Cerrando… ') + seconds(pulse.remainingMs);
    if (pulse.queued === 'open') return now + ' · después abrirá';
    if (pulse.queued === 'close') return now + ' · después cerrará';
    return now;
  }

  // Los relés trabajan en par por pulsos: una sola tarjeta con los botones del
  // par (orden al relé 1), la salida de cada relé y el pulso en curso.
  function renderRelays(actuators, pulse) {
    const r1 = actuators.find((a) => a.id === 'relay1');
    const r2 = actuators.find((a) => a.id === 'relay2');
    if (!r1 || !r2) return;
    const ui = relayUiPair;
    if (!ui.card) {
      ui.card = document.createElement('div');
      ui.card.className = 'card relay';
      const head = document.createElement('div');
      head.className = 'io-head';
      ui.title = document.createElement('h2');
      ui.tag = document.createElement('span');
      ui.pending = document.createElement('span');
      ui.pending.className = 'tag';
      ui.pending.textContent = 'CIERRE PENDIENTE';
      ui.pulse = document.createElement('span');
      ui.pulse.className = 'tag';
      head.append(ui.title, ui.tag, ui.pending, ui.pulse);
      const states = document.createElement('div');
      states.className = 'relay-states';
      ui.r1Name = document.createElement('span');
      ui.r1Tag = document.createElement('span');
      ui.r2Name = document.createElement('span');
      ui.r2Tag = document.createElement('span');
      states.append(ui.r1Name, ui.r1Tag, ui.r2Name, ui.r2Tag);
      const actions = document.createElement('div');
      actions.className = 'actions';
      ui.open = document.createElement('button');
      ui.open.type = 'button';
      ui.open.className = 'btn btn-primary';
      ui.open.textContent = 'ABRIR';
      ui.open.addEventListener('click', () => sendDoor({ action: 'open', target: 'relay1' }));
      ui.close = document.createElement('button');
      ui.close.type = 'button';
      ui.close.className = 'btn btn-outline';
      ui.close.textContent = 'CERRAR';
      ui.close.addEventListener('click', () => sendDoor({ action: 'close', target: 'relay1' }));
      actions.append(ui.open, ui.close);
      ui.card.append(head, states, actions);
      $('relays').append(ui.card);
    }
    ui.card.hidden = !r1.enabled;  // deshabilitado: no se muestra en Control
    if (!r1.enabled) return;
    const pwm = pulse && pulse.kind === 'pwm';
    ui.title.textContent = pwm ? 'Salidas PWM' : 'Relés';
    // Estado del par = última orden aceptada (los relés solo se encienden durante el pulso).
    ui.tag.textContent = STATE_LABELS[r1.state];
    ui.tag.className = 'tag' + (r1.state === 'open' ? '' : ' off');
    ui.pending.hidden = !r1.pending;
    const text = pulseText(pulse);
    ui.pulse.hidden = !text;
    ui.pulse.textContent = text;
    ui.r1Name.textContent = r1.name + ' (abrir):';
    relayTag(ui.r1Tag, pulse ? pulse.out1 : 0, pwm);
    ui.r2Name.textContent = r2.name + ' (cerrar):';
    relayTag(ui.r2Tag, pulse ? pulse.out2 : 0, pwm);
    if (pwm && !pulse.pwmReady) {
      ui.pulse.hidden = false;
      ui.pulse.textContent = 'ERROR PWM';
    }
  }

  // Sensor y entradas HABILITADOS (lo deshabilitado no se muestra en Control).
  function renderInputs(allInputs, sensor) {
    $('sensorList').hidden = !sensor.enabled;
    $('sensorText').textContent = 'Sensor de cierre · GPIO' + sensor.pin;
    $('sensorTag').textContent = sensor.active ? 'PUERTA CERRADA' : 'puerta abierta';
    $('sensorTag').className = 'tag' + (sensor.active ? '' : ' off');

    const inputs = allInputs.filter((input) => input.enabled);
    $('ioCard').hidden = !sensor.enabled && inputs.length === 0;
    $('inputsList').hidden = inputs.length === 0;
    const list = $('inputsList');
    if (list.children.length !== inputs.length) {
      list.replaceChildren();
      for (let i = 0; i < inputs.length; i++) {
        const li = document.createElement('li');
        const text = document.createElement('span');
        const tag = document.createElement('span');
        li.append(text, tag);
        list.append(li);
      }
    }
    inputs.forEach((input, i) => {
      const [text, tag] = list.children[i].children;
      // Estado lógico (según su nivel activo) y, en el texto, el nivel real del pin.
      text.textContent = input.name + ' · GPIO' + input.pin + ' en ' + (input.high ? 'ALTO' : 'BAJO') +
        (input.holidaysOnly ? ' · solo fechas anuladas' : '');
      tag.textContent = input.active ? 'ACTIVA' : 'inactiva';
      tag.className = 'tag' + (input.active ? '' : ' off');
    });
  }

  // Aviso de cierres esperando al sensor de cierre.
  function renderPending(actuators, sensor) {
    const waiting = actuators.filter((a) => a.pending).map((a) => (a.id === 'relay1' ? 'los relés' : a.name));
    const banner = $('pendingBanner');
    banner.hidden = waiting.length === 0;
    if (waiting.length) {
      banner.textContent = 'Cierre pendiente de ' + waiting.join(' y ') + ': se hará en cuanto el sensor de cierre (GPIO' +
        sensor.pin + ') detecte la puerta cerrada. Una orden de abrir lo cancela.';
    }
  }

  // Pestaña E/S: el formulario se construye al cargar y tras guardar (no en cada sondeo,
  // para no pisar lo que el usuario está editando).
  function checkbox(labelText, checked) {
    const label = document.createElement('label');
    label.className = 'check';
    const input = document.createElement('input');
    input.type = 'checkbox';
    input.checked = checked;
    const span = document.createElement('span');
    span.textContent = labelText;
    label.append(input, span);
    return { label, input };
  }

  function nameField(id, labelText, value, max) {
    const wrap = document.createElement('div');
    wrap.className = 'field';
    const label = document.createElement('label');
    label.htmlFor = id;
    label.textContent = labelText;
    const input = document.createElement('input');
    input.type = 'text';
    input.id = id;
    input.maxLength = max;
    input.value = value;
    input.autocomplete = 'off';
    wrap.append(label, input);
    return { wrap, input };
  }

  function select(options, value, labelText) {
    const el = document.createElement('select');
    el.setAttribute('aria-label', labelText);
    for (const [v, text] of options) {
      const o = document.createElement('option');
      o.value = v;
      o.textContent = text;
      el.append(o);
    }
    el.value = value;
    return el;
  }

  function hint(text) {
    const p = document.createElement('p');
    p.className = 'hint';
    p.textContent = text;
    return p;
  }

  function renderIo(io) {
    ioCfg = io;
    ioUi = { actuators: [], inputs: [], sensor: null, sensorLevel: null };

    const sensorBox = $('ioSensor');
    sensorBox.replaceChildren();
    const sensor = checkbox('Sensor de cierre habilitado (GPIO' + io.sensorPin + ')', io.sensorEnabled);
    const levelWrap = document.createElement('div');
    levelWrap.className = 'field';
    const levelLabel = document.createElement('label');
    levelLabel.htmlFor = 'ioSensorLevel';
    levelLabel.textContent = 'Polaridad';
    const level = select(SENSOR_LABELS, io.sensorOpenLow ? 'open' : 'closed', 'Polaridad del sensor de cierre');
    level.id = 'ioSensorLevel';
    levelWrap.append(levelLabel, level);
    sensorBox.append(sensor.label, levelWrap);
    ioUi.sensor = sensor.input;
    ioUi.sensorLevel = level;

    const titles = { servo: 'Servo', relay1: 'Relé 1', relay2: 'Relé 2' };
    const acts = $('ioActuators');
    acts.replaceChildren();
    io.actuators.forEach((a, i) => {
      const block = document.createElement('div');
      block.className = 'io-block';
      const name = nameField('ioA' + i, titles[a.id] + ': nombre', a.name, io.nameMax);
      const checks = document.createElement('div');
      checks.className = 'checks';
      let enabled = null;
      let scheduled = null;
      if (a.commandable) {
        enabled = checkbox(a.id === 'relay1' ? 'Relés habilitados (el par)' : 'Habilitado', a.enabled);
        scheduled = checkbox('Lo controla el horario', a.scheduled);
        checks.append(enabled.label, scheduled.label);
      }
      let activeLow = null;
      if (a.id !== 'servo') {
        activeLow = checkbox('Módulo activo en BAJO', a.activeLow);
        checks.append(activeLow.label);
      }
      block.append(name.wrap, checks);
      if (!a.commandable) block.append(hint('Salida de cerrar del par: recibe el pulso de cierre (no tiene órdenes propias).'));
      acts.append(block);
      ioUi.actuators.push({ name: name.input, enabled: enabled ? enabled.input : null,
        scheduled: scheduled ? scheduled.input : null, activeLow: activeLow ? activeLow.input : null });
    });

    // Asociaciones: al servo y al par de relés (el relé 2 sigue al 1).
    const targets = [io.actuators[0].name, 'Relés (' + io.actuators[1].name + ' / ' + io.actuators[2].name + ')'];
    const ins = $('ioInputs');
    ins.replaceChildren();
    io.inputs.forEach((input, i) => {
      const block = document.createElement('div');
      block.className = 'io-block';
      const name = nameField('ioI' + i, 'Entrada ' + (i + 1) + ' (GPIO' + input.pin + '): nombre', input.name, io.nameMax);
      const enabled = checkbox('Habilitada', input.enabled);
      const holidays = checkbox('Solo en fechas anuladas', input.holidaysOnly);
      const checks = document.createElement('div');
      checks.className = 'checks';
      checks.append(enabled.label, holidays.label);
      // Nivel activo: qué nivel del pin cuenta como "activa" (alarma puesta).
      const levelWrap = document.createElement('div');
      levelWrap.className = 'field';
      const levelLabel = document.createElement('label');
      levelLabel.htmlFor = 'ioL' + i;
      levelLabel.textContent = 'Nivel activo';
      const level = select(LEVEL_LABELS, input.activeLow ? 'low' : 'high', 'Nivel activo');
      level.id = 'ioL' + i;
      levelWrap.append(levelLabel, level);
      block.append(name.wrap, checks, levelWrap);
      const binds = [];
      input.bindings.forEach((b, a) => {
        const row = document.createElement('div');
        row.className = 'io-bind';
        const label = document.createElement('span');
        label.textContent = targets[a];
        const action = select(ACTION_LABELS, b.action, 'Acción sobre ' + targets[a]);
        const mode = select(MODE_LABELS, b.mode, 'Al desactivarse');
        mode.disabled = b.action === 'none';
        action.addEventListener('change', () => { mode.disabled = action.value === 'none'; });
        row.append(label, action, mode);
        block.append(row);
        binds.push({ action, mode });
      });
      ins.append(block);
      ioUi.inputs.push({ name: name.input, enabled: enabled.input, level, holidays: holidays.input, binds });
    });

    // Salidas del par: los tiempos llegan en décimas de segundo.
    const p = io.pair;
    $('poKind').value = p.kind;
    $('poOpen').value = (p.open / 10).toFixed(1);
    $('poClose').value = (p.close / 10).toFixed(1);
    $('poSame').checked = p.same;
    $('poHz').value = String(p.hz);
    $('poDuty').value = String(p.duty);
    $('poRamp').value = String(p.ramp);
    $('poMode').value = p.mode;
    updatePairForm();
  }

  // Campos PWM solo en modo PWM; tiempo de cierre desactivado con "mismo tiempo".
  function updatePairForm() {
    $('poPwm').hidden = $('poKind').value !== 'pwm';
    $('poClose').disabled = $('poSame').checked;
    if ($('poSame').checked) $('poClose').value = $('poOpen').value;
  }

  // Segundos con un decimal (acepta coma) -> décimas, o null si no es válido.
  function readTenths(input) {
    const text = input.value.trim().replace(',', '.');
    if (!/^\d{1,3}(\.\d)?$/.test(text)) return null;
    const tenths = Math.round(Number(text) * 10);
    return tenths >= 1 && tenths <= 6000 ? tenths : null;
  }

  // Entero en [min, max] o null.
  function readInt(input, min, max) {
    const text = input.value.trim();
    if (!/^\d{1,5}$/.test(text)) return null;
    const n = Number(text);
    return n >= min && n <= max ? n : null;
  }

  // Parámetros del par para /api/io, o un texto de error.
  function pairParams() {
    const kind = $('poKind').value;
    const open = readTenths($('poOpen'));
    const same = $('poSame').checked;
    const close = same ? open : readTenths($('poClose'));
    if (open === null || close === null) return 'Los tiempos deben ir de 0,1 a 600 s (con un decimal como mucho)';
    const pwm = kind === 'pwm';
    // En modo relé los campos PWM no se usan: si no son válidos se envían los guardados.
    const orSaved = (value, saved) => (value !== null || pwm ? value : saved);
    const hz = orSaved(readInt($('poHz'), 100, 40000), ioCfg.pair.hz);
    const duty = orSaved(readInt($('poDuty'), 1, 100), ioCfg.pair.duty);
    const ramp = orSaved(readInt($('poRamp'), 0, 10000), ioCfg.pair.ramp);
    if (hz === null) return 'Frecuencia PWM: de 100 a 40000 Hz';
    if (duty === null) return 'Ciclo útil: de 1 a 100 %';
    if (ramp === null) return 'Rampa: de 0 a 10000 ms';
    if (pwm && 2 * ramp > 100 * Math.min(open, close)) {
      return 'La rampa (subida + bajada = ' + seconds(2 * ramp) + ') no cabe en el pulso más corto';
    }
    return { pkind: kind, popen: String(open), pclose: String(close), psame: same ? '1' : '0',
      phz: String(hz), pduty: String(duty), pramp: String(ramp), pmode: $('poMode').value };
  }

  // Bytes en UTF-8 (el ESP32 admite 24 bytes por nombre; «ñ» o «é» ocupan 2).
  const utf8Length = (text) => new TextEncoder().encode(text).length;

  async function saveIo() {
    if (!ioUi) return setMsg('ioMsg', 'Todavía cargando la configuración, prueba en un momento', true);
    const flag = (input) => (input && input.checked ? '1' : '0');
    const params = { sensorEnabled: flag(ioUi.sensor), sensorOpenLow: ioUi.sensorLevel.value === 'open' ? '1' : '0' };
    const names = [...ioUi.actuators.map((a) => a.name), ...ioUi.inputs.map((i) => i.name)];
    for (const n of names) {
      n.value = n.value.trim();
      if (!n.value) return setMsg('ioMsg', 'Todos los nombres son obligatorios', true);
      if (utf8Length(n.value) > ioCfg.nameMax) return setMsg('ioMsg', '«' + n.value + '» es demasiado largo', true);
    }
    ioUi.actuators.forEach((a, i) => {
      params['a' + i + 'name'] = a.name.value;
      if (a.enabled) params['a' + i + 'enabled'] = flag(a.enabled);       // servo y par de relés
      if (a.scheduled) params['a' + i + 'scheduled'] = flag(a.scheduled);
      if (a.activeLow) params['a' + i + 'activeLow'] = flag(a.activeLow); // relés
    });
    const pair = pairParams();
    if (typeof pair === 'string') return setMsg('ioMsg', pair, true);
    Object.assign(params, pair);
    ioUi.inputs.forEach((input, i) => {
      params['i' + i + 'name'] = input.name.value;
      params['i' + i + 'enabled'] = flag(input.enabled);
      params['i' + i + 'activeLow'] = input.level.value === 'low' ? '1' : '0';
      params['i' + i + 'holidays'] = flag(input.holidays);
      input.binds.forEach((b, a) => {
        params['i' + i + 'b' + a] = b.action.value === 'none' ? 'none' : b.action.value + ',' + b.mode.value;
      });
    });
    try {
      renderIo(await post('/api/io', params));
      setMsg('ioMsg', 'Guardado ✓', false);
    } catch (err) {
      setMsg('ioMsg', 'No se guardó: ' + err.message, true);
    }
  }

  // ---------------------------------------------------------- mando ---
  async function sendDoor(params) {
    if (!csrf) return;
    try {
      const result = await post('/api/door', params);
      render(result);
      reportCommand(result.command);
    } catch (err) {
      showError('No se pudo enviar la orden: ' + err.message);
    }
  }

  // Qué pasó con cada actuador: "ya está cerrado", "cierre pendiente"...
  // (si se ejecutó normalmente no hace falta decir nada).
  function reportCommand(results) {
    if (!results) return;
    const texts = [];
    for (const r of results) {
      const relays = r.id === 'relay1';
      const who = relays ? 'Los relés' : '«' + r.name + '»';
      if (r.result === 'already_open') texts.push(who + (relays ? ' ya están abiertos' : ' ya está abierto'));
      else if (r.result === 'already_closed') texts.push(who + (relays ? ' ya están cerrados' : ' ya está cerrado'));
      else if (r.result === 'pending') texts.push(who + ': cierre pendiente hasta que el sensor detecte la puerta cerrada');
      else if (r.result === 'disabled') texts.push(who + (relays ? ' están deshabilitados' : ' está deshabilitado'));
    }
    if (texts.length) showInfo(texts.join('. ') + '.');
  }

  // Envía el ángulo del slider sin saturar al ESP32: como mucho uno cada
  // SEND_GAP_MS, y siempre se envía el último valor.
  function queueAngle(value) {
    pendingAngle = value;
    if (sendTimer) return;
    const wait = Math.max(0, lastSendAt + SEND_GAP_MS - Date.now());
    sendTimer = setTimeout(async () => {
      sendTimer = null;
      const angle = pendingAngle;
      lastSendAt = Date.now();
      await sendDoor({ action: 'manual', angle: String(angle) });
      if (pendingAngle === angle) pendingAngle = null;
    }, wait);
  }

  // ------------------------------------------------ configuración ---
  // Dos filas de días: apertura (sOpenDays) y cierre (sCloseDays).
  function buildDays(containerId, label) {
    for (const [letter, bit] of DAYS) {
      const b = document.createElement('button');
      b.type = 'button';
      b.textContent = letter;
      b.dataset.bit = String(bit);
      b.setAttribute('aria-pressed', 'false');
      b.setAttribute('aria-label', label + ' ' + letter);
      b.addEventListener('click', () => {
        b.setAttribute('aria-pressed', String(b.getAttribute('aria-pressed') !== 'true'));
        setMsg('scheduleMsg', 'Cambios sin guardar', false);
      });
      $(containerId).append(b);
    }
  }

  function readDays(containerId) {
    let mask = 0;
    for (const b of $(containerId).children) if (b.getAttribute('aria-pressed') === 'true') mask |= 1 << Number(b.dataset.bit);
    return mask;
  }

  function writeDays(containerId, mask) {
    for (const b of $(containerId).children) b.setAttribute('aria-pressed', String((mask & (1 << Number(b.dataset.bit))) !== 0));
  }

  function renderHolidays() {
    const list = $('hList');
    list.replaceChildren();
    if (holidays.length === 0) {
      const li = document.createElement('li');
      li.className = 'empty';
      li.textContent = 'Ninguna fecha anulada';
      list.append(li);
      return;
    }
    for (const date of holidays) {
      const li = document.createElement('li');
      const text = document.createElement('span');
      text.textContent = friendlyDate(date);
      const remove = document.createElement('button');
      remove.type = 'button';
      remove.textContent = '✕';
      remove.setAttribute('aria-label', 'Quitar ' + date);
      remove.addEventListener('click', () => {
        holidays = holidays.filter((d) => d !== date);
        renderHolidays();
        setMsg('scheduleMsg', 'Cambios sin guardar', false);
      });
      li.append(text, remove);
      list.append(li);
    }
  }

  // ------------------------------------------------- tipo de servo ---
  function buildTypes() {
    for (const range of SERVO_TYPES) {
      const b = document.createElement('button');
      b.type = 'button';
      b.textContent = range + '°';
      b.dataset.range = String(range);
      b.setAttribute('role', 'radio');
      b.setAttribute('aria-checked', 'false');
      b.addEventListener('click', () => selectType(range, true));
      $('sType').append(b);
    }
  }

  function setPulseInputs(range) {
    const [min, max] = typicalPulses(range);
    $('pMin').value = String(min);
    $('pMax').value = String(max);
  }

  // `fromUser`: al cambiar de tipo se cargan sus pulsos típicos y los ángulos
  // se recortan al nuevo recorrido (un servo de 90° no puede ir a 180°).
  function selectType(range, fromUser) {
    selectedRange = range;
    for (const b of $('sType').children) b.setAttribute('aria-checked', String(Number(b.dataset.range) === range));
    $('aOpen').max = String(range);
    $('aClosed').max = String(range);
    const [min, max] = typicalPulses(range);
    $('sTypeHint').textContent = 'Recorrido 0–' + range + '°. Pulsos típicos: ' + min + '–' + max + ' µs.';
    if (!fromUser) return;
    setPulseInputs(range);
    for (const id of ['aOpen', 'aClosed']) {
      if (Number($(id).value) > range) $(id).value = String(range);
    }
    setMsg('servoMsg', 'Cambios sin guardar', false);
  }

  function renderSettings(c) {
    cfg = c;
    selectType(c.servoRange, false);
    $('pMin').value = String(c.minPulse);
    $('pMax').value = String(c.maxPulse);
    $('sEnabled').checked = c.enabled;
    $('sOpen').value = c.openTime;
    $('sClose').value = c.closeTime;
    writeDays('sOpenDays', c.openDays);
    writeDays('sCloseDays', c.closeDays);
    holidays = c.holidays.slice();
    renderHolidays();
    $('aOpen').value = String(c.open);
    $('aClosed').value = String(c.closed);
    renderLed(c.led);
  }

  // ------------------------------------------------------------ LED ---
  function renderLed(led) {
    if (!led) return;
    $('ledBright').value = String(led.brightness);
    $('ledBrightValue').textContent = led.brightness + '%';
    $('ledNight').checked = led.nightOff;
    $('ledFrom').value = led.nightFrom;
    $('ledTo').value = led.nightTo;
    updateLedForm();
  }

  function updateLedForm() {
    $('ledFrom').disabled = !$('ledNight').checked;
    $('ledTo').disabled = !$('ledNight').checked;
  }

  async function saveLed() {
    const from = $('ledFrom').value;
    const to = $('ledTo').value;
    if (!from || !to) return setMsg('ledMsg', 'Elige las horas del modo noche', true);
    if ($('ledNight').checked && from === to) return setMsg('ledMsg', 'Las horas «desde» y «hasta» deben ser distintas', true);
    setMsg('ledMsg', 'Guardando…', false);
    try {
      renderSettings(await post('/api/led', {
        brightness: $('ledBright').value, nightOff: $('ledNight').checked ? '1' : '0', nightFrom: from, nightTo: to,
      }));
      setMsg('ledMsg', 'Guardado ✓', false);
    } catch (err) {
      setMsg('ledMsg', 'No se pudo guardar: ' + err.message, true);
    }
  }

  // El servidor recibe siempre la configuración completa.
  function settingsParams(overrides) {
    const c = { ...cfg, ...overrides };
    return {
      servoRange: String(c.servoRange), minPulse: String(c.minPulse), maxPulse: String(c.maxPulse),
      open: String(c.open), closed: String(c.closed), enabled: c.enabled ? '1' : '0',
      openTime: c.openTime, closeTime: c.closeTime, openDays: String(c.openDays), closeDays: String(c.closeDays),
      holidays: c.holidays.join(','),
    };
  }

  async function saveSettings(overrides, msgId) {
    if (!cfg) return setMsg(msgId, 'Todavía cargando la configuración, prueba en un momento', true);
    try {
      renderSettings(await post('/api/settings', settingsParams(overrides)));
      setMsg(msgId, 'Guardado ✓', false);
    } catch (err) {
      setMsg(msgId, 'No se guardó: ' + err.message, true);
    }
  }

  function saveSchedule() {
    const openTime = $('sOpen').value;
    const closeTime = $('sClose').value;
    const openDays = readDays('sOpenDays');
    const closeDays = readDays('sCloseDays');
    const enabled = $('sEnabled').checked;
    if (!openTime || !closeTime) return setMsg('scheduleMsg', 'Indica las dos horas', true);
    if (openTime === closeTime) return setMsg('scheduleMsg', 'Apertura y cierre no pueden ser a la misma hora', true);
    if (enabled && openDays === 0 && closeDays === 0) return setMsg('scheduleMsg', 'Marca al menos un día de apertura o de cierre', true);
    saveSettings({ enabled, openTime, closeTime, openDays, closeDays, holidays }, 'scheduleMsg');
  }

  function saveServo() {
    const servoRange = selectedRange;
    const open = Number($('aOpen').value);
    const closed = Number($('aClosed').value);
    const minPulse = Number($('pMin').value);
    const maxPulse = Number($('pMax').value);
    const inRange = (v, lo, hi) => Number.isInteger(v) && v >= lo && v <= hi;
    if (!SERVO_TYPES.includes(servoRange)) return setMsg('servoMsg', 'Elige el tipo de servo', true);
    if (!inRange(open, 0, servoRange) || !inRange(closed, 0, servoRange)) {
      return setMsg('servoMsg', 'Los ángulos deben ser enteros entre 0 y ' + servoRange, true);
    }
    if (open === closed) return setMsg('servoMsg', 'Abierto y cerrado no pueden ser iguales', true);
    if (!inRange(minPulse, 500, 2500) || !inRange(maxPulse, 500, 2500)) {
      return setMsg('servoMsg', 'Los pulsos deben estar entre 500 y 2500 µs', true);
    }
    if (maxPulse < minPulse + 200) return setMsg('servoMsg', 'El pulso máximo debe superar al mínimo en 200 µs o más', true);
    saveSettings({ servoRange, minPulse, maxPulse, open, closed }, 'servoMsg');
  }

  function addHoliday() {
    const value = $('hDate').value;  // AAAA-MM-DD
    if (!/^\d{4}-\d{2}-\d{2}$/.test(value)) return setMsg('scheduleMsg', 'Elige una fecha', true);
    if (holidays.includes(value)) return setMsg('scheduleMsg', 'Esa fecha ya está en la lista', true);
    if (cfg && holidays.length >= cfg.maxHolidays) return setMsg('scheduleMsg', 'Máximo ' + cfg.maxHolidays + ' fechas', true);
    holidays = [...holidays, value].sort();
    $('hDate').value = '';
    renderHolidays();
    setMsg('scheduleMsg', 'Cambios sin guardar', false);
  }

  // Envía la hora y la zona horaria de este dispositivo. El ESP32 la ignora
  // si ya tiene hora de Internet reciente (pero guarda la zona horaria).
  async function syncTime(manual) {
    if (!csrf) return;
    lastTimeSync = Date.now();
    try {
      const r = await post('/api/time', { epoch: String(Date.now()), tz: String(-new Date().getTimezoneOffset()) });
      if (manual) showInfo(r.applied ? '' : 'El ESP32 ya tiene hora de Internet; se mantuvo esa hora.');
    } catch (err) {
      if (manual) showError('No se pudo sincronizar la hora: ' + err.message);
    }
  }

  // ------------------------------------------------ usuario «Usuario» ---
  function renderUser(user) {
    if (!user) return;
    $('uStatus').textContent = user.enabled
      ? 'Activado: puede entrar eligiendo «Usuario» con su contraseña.'
      : 'Desactivado: no puede entrar hasta que le pongas una contraseña.';
    $('uDisable').disabled = !user.enabled;
  }

  // Cambiar la contraseña o desactivarlo pide la contraseña de Admin.
  async function saveUser(action) {
    const admin = $('uAdmin').value;
    const params = { action, adminPassword: admin };
    if (action === 'set') {
      const password = $('uPass').value;
      const chars = [...password].length;
      if (chars < 8 || chars > 128) return setMsg('uMsg', 'La contraseña de Usuario debe tener de 8 a 128 caracteres', true);
      if (password !== $('uPass2').value) return setMsg('uMsg', 'Las dos contraseñas no coinciden', true);
      params.password = password;
    }
    if (!admin) return setMsg('uMsg', 'Escribe la contraseña de administrador', true);
    if (action === 'disable' && !confirm('¿Desactivar el usuario «Usuario»? No podrá entrar hasta que le pongas una contraseña nueva.')) return;
    setMsg('uMsg', 'Guardando…', false);
    try {
      const r = await post('/api/user', params);
      renderUser(r.user);
      $('uPass').value = '';
      $('uPass2').value = '';
      setMsg('uMsg', action === 'set' ? 'Contraseña de Usuario guardada' : 'Usuario desactivado', false);
    } catch (err) {
      setMsg('uMsg', 'No se pudo guardar: ' + err.message, true);
    } finally {
      $('uAdmin').value = '';
    }
  }

  // ---------------------------------------------- valores de fábrica ---
  // Acción destructiva: pide la contraseña otra vez y una confirmación.
  async function factoryReset(scope) {
    const apSsid = state ? state.ap.ssid : 'Servo';
    const apIp = state ? state.ap.ip : '192.168.4.1';
    const password = $('rPass').value;
    if (!password) return setMsg('rMsg', 'Escribe la contraseña de administrador', true);
    const question = scope === 'wifi'
      ? '¿Olvidar la red Wi-Fi guardada? El ESP32 se reiniciará con la red «' + apSsid + '» encendida. El resto de la configuración se conserva.'
      : '¿Restablecer TODO? Se borrará toda la configuración (servo, ángulos, horario, fechas, Wi-Fi) y el ESP32 se reiniciará.';
    if (!confirm(question)) return;
    $('rPass').value = '';
    try {
      await post('/api/factory-reset', { scope, password });
      $('rWifiBtn').disabled = true;
      $('rAllBtn').disabled = true;
      setMsg('rMsg', 'Restableciendo… El ESP32 se reinicia. Si estabas en otra red, conéctate a la red «' + apSsid +
        '» y entra en https://' + apIp + '/', false);
      setTimeout(() => location.replace('/login'), 12000);
    } catch (err) {
      setMsg('rMsg', 'No se restableció: ' + err.message, true);
    }
  }

  // ------------------------------------------------ actualizar firmware ---
  function renderFirmware(fw) {
    let text = fw.ota
      ? 'Firmware compilado el ' + fw.built + ' (partición ' + fw.partition + ').'
      : 'Actualización web desactivada: crea tu clave con  tools/sign_firmware.py init  y graba una vez por USB.';
    if (fw.pending) text += ' Recién instalado: se confirma tras un minuto funcionando.';
    $('fwInfo').textContent = text;
    $('fwBtn').disabled = uploading || !fw.ota;
  }

  // El paquete va tal cual en el cuerpo; la contraseña, en una cabecera
  // (codificada: puede tener caracteres no ASCII). El ESP32 comprueba la firma.
  async function updateFirmware() {
    const file = $('fwFile').files[0];
    const password = $('fwPass').value;
    if (!file) return setMsg('fwMsg', 'Elige el archivo .sgota', true);
    if (!password) return setMsg('fwMsg', 'Escribe la contraseña de administrador', true);
    if (!confirm('¿Instalar «' + file.name + '»? El ESP32 se reiniciará con el firmware nuevo.')) return;
    $('fwPass').value = '';
    uploading = true;
    $('fwBtn').disabled = true;
    setMsg('fwMsg', 'Subiendo y verificando… no cierres esta página.', false);
    try {
      await request('/api/firmware', {
        method: 'POST',
        headers: { 'Content-Type': 'application/octet-stream', 'X-CSRF-Token': csrf,
          'X-Confirm-Password': encodeURIComponent(password) },
        body: file,
      }, FIRMWARE_TIMEOUT_MS);
      setMsg('fwMsg', 'Firmware verificado e instalado. Reiniciando… vuelve a entrar en unos segundos.', false);
      setTimeout(() => location.replace('/login'), 15000);
    } catch (err) {
      uploading = false;
      $('fwBtn').disabled = false;
      setMsg('fwMsg', 'No se instaló: ' + err.message, true);
    }
  }

  // ---------------------------------------------------------- Wi-Fi ---
  function signalLabel(rssi) {
    const quality = rssi >= -60 ? 'buena' : rssi >= -75 ? 'media' : 'débil';
    return 'señal ' + quality + ' (' + rssi + ' dBm)';
  }

  function selectNetwork(ssid) {
    selectedSsid = ssid;
    $('joinSsid').textContent = ssid;
    $('joinPass').value = '';
    $('joinForm').hidden = false;
    $('joinPass').focus();
  }

  function renderNetworks(networks) {
    const list = $('nets');
    list.replaceChildren();
    if (networks.length === 0) {
      const empty = document.createElement('li');
      empty.textContent = 'No se encontraron redes';
      list.append(empty);
    }
    for (const net of networks) {
      const item = document.createElement('li');
      const button = document.createElement('button');
      button.type = 'button';
      button.className = 'net';
      button.disabled = !net.ok;  // abiertas/WEP/WPA1: no se permiten
      const name = document.createElement('span');
      name.textContent = net.ssid;
      const meta = document.createElement('small');
      meta.textContent = signalLabel(net.rssi) + ' · ' + net.auth + (net.ok ? '' : ' · no segura');
      button.append(name, meta);
      button.addEventListener('click', () => selectNetwork(net.ssid));
      item.append(button);
      list.append(item);
    }
    list.hidden = false;
  }

  async function scanNetworks() {
    const btn = $('scan');
    btn.disabled = true;
    btn.textContent = 'Buscando…';
    $('joinForm').hidden = true;
    try {
      // Mientras escanea, la radio sale un momento del canal del AP y alguna
      // petición puede cortarse por timeout: eso no es un error, se reintenta.
      try {
        await post('/api/wifi/scan', {});
      } catch (err) {
        if (err.name !== 'AbortError') throw err;
      }
      const deadline = Date.now() + SCAN_LIMIT_MS;
      let result = null;
      while (Date.now() < deadline) {
        await sleep(1500);
        try {
          result = await request('/api/wifi/networks', {}, 8000);
        } catch (err) {
          if (err.name === 'AbortError' || err instanceof TypeError) continue;  // timeout o red caída un instante
          throw err;
        }
        if (result.scan !== 'scanning') break;
      }
      if (!result || result.scan !== 'done') throw new Error('el escaneo no terminó, prueba otra vez');
      renderNetworks(result.networks);
    } catch (err) {
      showError('Búsqueda de redes: ' + err.message);
    } finally {
      btn.disabled = false;
      btn.textContent = 'Buscar redes';
    }
  }

  async function joinNetwork(event) {
    event.preventDefault();
    if (!selectedSsid) return;
    const password = $('joinPass').value;
    $('joinPass').value = '';  // no dejar la clave en el formulario
    try {
      await post('/api/wifi/connect', { ssid: selectedSsid, password });
      $('joinForm').hidden = true;
      $('nets').hidden = true;
    } catch (err) {
      showError('No se pudo enviar la red: ' + err.message);
    }
  }

  async function forgetNetwork() {
    if (!confirm('¿Olvidar la red guardada? El ESP32 dejará de conectarse a ella.')) return;
    try {
      await post('/api/wifi/forget', {});
    } catch (err) {
      showError('No se pudo olvidar la red: ' + err.message);
    }
  }

  // ------------------------------------------------------- refresco ---
  async function poll() {
    try {
      render(await request('/api/state'));
      failures = 0;
      if (role === 'admin' && !cfg) renderSettings(await request('/api/settings'));
      if (role === 'admin' && !ioCfg) renderIo(await request('/api/io'));
      if (Date.now() - lastTimeSync > TIME_SYNC_MS) syncTime(false);
    } catch (err) {
      failures += 1;
      $('dot').className = 'dot err';
      $('link').textContent = 'Sin conexión';
    }
    // Reintento con espera creciente si hay fallos, sin pasar de 10 s.
    setTimeout(poll, Math.min(POLL_MS * (1 + failures), 10000));
  }

  // --------------------------------------------------------- inicio ---
  buildScale(360);
  buildDays('sOpenDays', 'Abrir el');
  buildDays('sCloseDays', 'Cerrar el');
  for (const b of document.querySelectorAll('[data-days]')) {
    b.addEventListener('click', () => {
      writeDays(b.dataset.days, Number(b.dataset.mask));
      setMsg('scheduleMsg', 'Cambios sin guardar', false);
    });
  }
  buildTypes();
  renderHolidays();

  $('btnOpen').addEventListener('click', () => sendDoor({ action: 'open', target: 'servo' }));
  $('btnClose').addEventListener('click', () => sendDoor({ action: 'close', target: 'servo' }));
  $('btnOpenAll').addEventListener('click', () => sendDoor({ action: 'open', target: 'all' }));
  $('btnCloseAll').addEventListener('click', () => sendDoor({ action: 'close', target: 'all' }));
  $('saveIo').addEventListener('click', saveIo);
  $('poKind').addEventListener('change', updatePairForm);
  $('poSame').addEventListener('change', updatePairForm);
  $('poOpen').addEventListener('input', () => { if ($('poSame').checked) $('poClose').value = $('poOpen').value; });
  $('angle').addEventListener('pointerdown', () => { dragging = true; });
  $('angle').addEventListener('change', () => { dragging = false; });
  $('angle').addEventListener('input', () => {
    $('angleValue').textContent = $('angle').value + '°';
    queueAngle(Number($('angle').value));
  });
  $('saveSchedule').addEventListener('click', saveSchedule);
  $('saveServo').addEventListener('click', saveServo);
  $('pReset').addEventListener('click', () => {
    if (selectedRange) setPulseInputs(selectedRange);
    setMsg('servoMsg', 'Cambios sin guardar', false);
  });
  $('hAdd').addEventListener('click', addHoliday);
  $('aOpenUse').addEventListener('click', () => { if (state) $('aOpen').value = String(state.door.current); });
  $('aClosedUse').addEventListener('click', () => { if (state) $('aClosed').value = String(state.door.current); });
  $('syncTime').addEventListener('click', () => syncTime(true));
  $('ledBright').addEventListener('input', () => { $('ledBrightValue').textContent = $('ledBright').value + '%'; });
  $('ledNight').addEventListener('change', updateLedForm);
  $('saveLed').addEventListener('click', saveLed);
  $('uSave').addEventListener('click', () => saveUser('set'));
  $('uDisable').addEventListener('click', () => saveUser('disable'));
  $('rWifiBtn').addEventListener('click', () => factoryReset('wifi'));
  $('rAllBtn').addEventListener('click', () => factoryReset('all'));
  $('fwBtn').addEventListener('click', updateFirmware);
  $('scan').addEventListener('click', scanNetworks);
  $('joinForm').addEventListener('submit', joinNetwork);
  $('forget').addEventListener('click', forgetNetwork);
  $('logout').addEventListener('click', async () => {
    try {
      await fetch('/logout', { method: 'POST', headers: { 'X-CSRF-Token': csrf }, credentials: 'same-origin' });
    } finally {
      location.replace('/login');
    }
  });

  poll();
})();
