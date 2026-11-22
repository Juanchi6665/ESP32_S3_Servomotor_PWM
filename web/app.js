// Lógica del panel: sondeo del estado, mandos, horario, ajustes y Wi-Fi.
// Datos del servidor SIEMPRE con textContent (nunca innerHTML): los SSID son texto hostil.
'use strict';
(() => {
  const $ = (id) => document.getElementById(id);
  const SVG_NS = 'http://www.w3.org/2000/svg';
  const POLL_MS = 1500;        // refresco del estado
  const TIMEOUT_MS = 5000;     // una petición más lenta se considera fallida
  const SEND_GAP_MS = 120;     // como mucho ~8 órdenes/s mientras se arrastra el slider
  const SCAN_LIMIT_MS = 20000;
  const TIME_SYNC_MS = 10 * 60 * 1000;
  const FIRMWARE_TIMEOUT_MS = 3 * 60 * 1000;  // subir y verificar ~1 MB por el AP
  const GAUGE = { cx: 110, cy: 110, r: 90 };
  const CIRC = 2 * Math.PI * GAUGE.r;
  // Lunes primero; el bit es el de getDay() (0 = domingo).
  const DAYS = [['L', 1], ['M', 2], ['X', 3], ['J', 4], ['V', 5], ['S', 6], ['D', 0]];
  const SERVO_TYPES = [45, 90, 180, 360];
  const SCALE_STEP = { 45: 15, 90: 30, 180: 45, 360: 90 };  // marcas grandes y etiquetas
  // Pulsos habituales de cada tipo (punto de partida; cada modelo puede variar).
  const typicalPulses = (range) => (range <= 90 ? [1000, 2000] : [500, 2500]);
  const SOURCES = { web: 'la web', horario: 'el horario', alarma: 'la alarma', arranque: 'el arranque' };
  const CLOCK_SOURCES = { ntp: 'Internet (NTP)', browser: 'tu dispositivo', retained: 'memoria interna', none: 'sin fuente' };

  let csrf = '';
  let state = null;
  let cfg = null;              // configuración tal como está guardada en el ESP32
  let holidays = [];           // lista en edición (se guarda con "Guardar horario")
  let dragging = false;
  let lastSendAt = 0;
  let pendingAngle = null;
  let sendTimer = null;
  let failures = 0;
  let selectedSsid = null;
  let lastTimeSync = 0;
  let gaugeMax = 0;            // recorrido con el que se dibujó el indicador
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
  function showError(message) {
    const box = $('error');
    box.textContent = message || '';
    box.hidden = !message;
    clearTimeout(toastTimer);
    if (message) toastTimer = setTimeout(() => { box.hidden = true; }, 6000);
  }

  function setMsg(id, text, isError) {
    const el = $(id);
    el.textContent = text;
    el.className = 'msg' + (isError ? ' err' : '');
  }

  // ------------------------------------------------------- pestañas ---
  const tabs = [['tabControl', 'paneControl'], ['tabSchedule', 'paneSchedule'], ['tabSettings', 'paneSettings']];
  function selectTab(tabId) {
    for (const [t, p] of tabs) {
      $(t).setAttribute('aria-selected', String(t === tabId));
      $(p).hidden = t !== tabId;
    }
    try { localStorage.setItem('tab', tabId); } catch (e) { /* sin almacenamiento: no pasa nada */ }
  }
  for (const [t] of tabs) $(t).addEventListener('click', () => selectTab(t));

  // ------------------------------------------------------ indicador ---
  function polar(angle, radius) {
    const rad = (angle - 90) * Math.PI / 180;  // 0° arriba, sentido horario
    return [GAUGE.cx + radius * Math.cos(rad), GAUGE.cy + radius * Math.sin(rad)];
  }

  // El indicador dibuja el ángulo REAL: un servo de 90° ocupa un cuarto de
  // círculo y uno de 360° el círculo entero, igual que gira físicamente.
  const dash = (angle) => (CIRC * Math.min(angle, 360) / 360).toFixed(1) + ' ' + CIRC.toFixed(1);

  function buildGaugeScale(max) {
    gaugeMax = max;
    $('gTrack').setAttribute('stroke-dasharray', dash(max));
    const group = $('gTicks');
    group.replaceChildren();
    const step = SCALE_STEP[max] || 90;
    const minor = max <= 90 ? 5 : 15;
    for (let a = 0; a <= max && a < 360; a += minor) {
      const major = a % step === 0;
      const [x1, y1] = polar(a, GAUGE.r - (major ? 22 : 17));
      const [x2, y2] = polar(a, GAUGE.r - 11);
      const line = document.createElementNS(SVG_NS, 'line');
      line.setAttribute('x1', x1); line.setAttribute('y1', y1);
      line.setAttribute('x2', x2); line.setAttribute('y2', y2);
      line.setAttribute('class', 'g-tick' + (major ? ' major' : ''));
      group.append(line);
    }
    // Etiquetas bajo el slider de posición manual.
    const scale = $('scale');
    scale.replaceChildren();
    for (let a = 0; a <= max; a += step) {
      const label = document.createElement('span');
      label.textContent = a + '°';
      scale.append(label);
    }
  }

  function placeMark(id, angle) {
    const [x, y] = polar(angle, GAUGE.r);
    $(id).setAttribute('cx', x);
    $(id).setAttribute('cy', y);
  }

  function renderGauge(door) {
    if (door.max !== gaugeMax) buildGaugeScale(door.max);
    $('gArc').setAttribute('stroke-dasharray', dash(door.current));
    const [x, y] = polar(door.current, GAUGE.r - 30);
    $('gNeedle').setAttribute('x2', x);
    $('gNeedle').setAttribute('y2', y);
    placeMark('gOpen', door.open);
    placeMark('gClosed', door.closed);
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
    const door = s.door;
    renderGauge(door);

    const labels = { open: 'ABIERTO', closed: 'CERRADO', manual: 'MANUAL' };
    const label = $('stateLabel');
    label.textContent = door.moving ? (door.state === 'open' ? 'ABRIENDO' : door.state === 'closed' ? 'CERRANDO' : 'MOVIENDO') : labels[door.state];
    label.className = 'state ' + door.state + (door.moving ? ' moving' : '');
    $('angleNow').textContent = door.current;
    $('angleTarget').textContent = door.target;
    $('legOpen').textContent = door.open;
    $('legClosed').textContent = door.closed;
    $('btnOpen').disabled = !door.ready;
    $('btnClose').disabled = !door.ready;

    $('angle').max = String(door.max);
    if (!dragging && pendingAngle === null) {
      $('angle').value = String(door.target);
      $('angleValue').textContent = door.target + '°';
    }

    const clock = s.clock;
    $('iClock').textContent = clock.valid ? clock.now.split(' ')[1] + ' · ' + friendlyDate(clock.now.split(' ')[0]) : 'Sin hora';
    $('clockInfo').textContent = clock.valid
      ? 'Hora: ' + clock.now + ' (' + tzLabel(clock.tz) + '), tomada de ' + CLOCK_SOURCES[clock.source] + '.'
      : 'El ESP32 aún no tiene hora: conéctalo a una red con Internet o pulsa sincronizar. Sin hora no se aplica el horario.';

    if (!s.schedule.enabled) $('iNext').textContent = 'Horario desactivado';
    else if (!clock.valid) $('iNext').textContent = 'Esperando hora';
    else if (s.next.valid) $('iNext').textContent = (s.next.action === 'open' ? 'Abrir ' : 'Cerrar ') + friendlyAt(s.next.at, clock.now);
    else $('iNext').textContent = 'Ninguna (sin días marcados)';

    $('rPin').textContent = s.reset.pin;
    $('rWifiHold').textContent = s.reset.wifiHold;
    $('rAllHold').textContent = s.reset.allHold;
    // Nombre real de la red propia (está en secrets.h y puede no ser «Servo»).
    for (const el of document.querySelectorAll('.apSsid')) el.textContent = s.ap.ssid;
    renderFirmware(s.firmware);
    $('iAlarmPin').textContent = s.alarm.pin;
    $('hAlarmPin').textContent = s.alarm.pin;
    $('iAlarm').textContent = s.alarm.high ? 'Puesta (alto)' : 'Quitada (bajo)';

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

    const last = s.last;
    const verbs = { open: 'Abierto', closed: 'Cerrado', manual: 'Posición manual' };
    $('iLast').textContent = last.source
      ? verbs[last.state] + ' por ' + (SOURCES[last.source] || last.source) + (last.at ? ' · ' + friendlyAt(last.at, clock.now) : '')
      : '—';

    renderSta(s.sta);
    renderAp(s.ap, s.sta);
    $('dot').className = 'dot ok';
    $('link').textContent = 'En línea · ' + s.clients + ' disp.';
  }

  // ---------------------------------------------------------- mando ---
  async function sendDoor(params) {
    if (!csrf) return;
    try {
      render(await post('/api/door', params));
    } catch (err) {
      showError('No se pudo enviar la orden: ' + err.message);
    }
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
  function buildDays() {
    for (const [letter, bit] of DAYS) {
      const b = document.createElement('button');
      b.type = 'button';
      b.textContent = letter;
      b.dataset.bit = String(bit);
      b.setAttribute('aria-pressed', 'false');
      b.addEventListener('click', () => b.setAttribute('aria-pressed', String(b.getAttribute('aria-pressed') !== 'true')));
      $('sDays').append(b);
    }
  }

  function readDays() {
    let mask = 0;
    for (const b of $('sDays').children) if (b.getAttribute('aria-pressed') === 'true') mask |= 1 << Number(b.dataset.bit);
    return mask;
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
    for (const b of $('sDays').children) b.setAttribute('aria-pressed', String((c.days & (1 << Number(b.dataset.bit))) !== 0));
    $('sAlarmAlways').checked = c.alarmAlways;
    holidays = c.holidays.slice();
    renderHolidays();
    $('aOpen').value = String(c.open);
    $('aClosed').value = String(c.closed);
  }

  // El servidor recibe siempre la configuración completa.
  function settingsParams(overrides) {
    const c = { ...cfg, ...overrides };
    return {
      servoRange: String(c.servoRange), minPulse: String(c.minPulse), maxPulse: String(c.maxPulse),
      open: String(c.open), closed: String(c.closed), enabled: c.enabled ? '1' : '0',
      openTime: c.openTime, closeTime: c.closeTime, days: String(c.days),
      alarmAlways: c.alarmAlways ? '1' : '0', holidays: c.holidays.join(','),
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
    const days = readDays();
    const enabled = $('sEnabled').checked;
    if (!openTime || !closeTime) return setMsg('scheduleMsg', 'Indica las dos horas', true);
    if (openTime === closeTime) return setMsg('scheduleMsg', 'Apertura y cierre no pueden ser a la misma hora', true);
    if (enabled && days === 0) return setMsg('scheduleMsg', 'Marca al menos un día', true);
    saveSettings({ enabled, openTime, closeTime, days, alarmAlways: $('sAlarmAlways').checked, holidays }, 'scheduleMsg');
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
      if (manual) showError(r.applied ? '' : 'El ESP32 ya tiene hora de Internet; se mantuvo esa hora.');
    } catch (err) {
      if (manual) showError('No se pudo sincronizar la hora: ' + err.message);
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
      if (!cfg) renderSettings(await request('/api/settings'));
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
  buildGaugeScale(360);
  buildDays();
  buildTypes();
  renderHolidays();
  try { const saved = localStorage.getItem('tab'); if (saved && $(saved)) selectTab(saved); } catch (e) { /* nada */ }

  $('btnOpen').addEventListener('click', () => sendDoor({ action: 'open' }));
  $('btnClose').addEventListener('click', () => sendDoor({ action: 'close' }));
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
