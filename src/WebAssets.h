#pragma once

// Páginas servidas desde flash. Sin JavaScript ni CSS "inline": la cabecera
// Content-Security-Policy solo permite recursos propios ('self'), lo que
// bloquea la inyección de scripts (XSS) aunque algo se colara en el HTML.
// Tampoco hay fuentes ni librerías externas: el punto de acceso no tiene Internet.

namespace web_assets {

constexpr char kStyleCss[] = R"CSS(
:root{color-scheme:dark;--bg:#0a0a0a;--card:#141414;--card-2:#1b1b1b;--line:#262626;
--text:#f4f4f4;--muted:#8d8d8d;--orange:#ff7a00;--orange-2:#ffa040;--orange-dim:rgba(255,122,0,.14);
--danger:#ff5a4e;--ok:#ff7a00;--radius:14px}
*{box-sizing:border-box}
[hidden]{display:none!important}
html{background:var(--bg)}
body{margin:0;min-height:100vh;font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;
color:var(--text);line-height:1.45;
background:radial-gradient(900px 360px at 50% -160px,rgba(255,122,0,.22),transparent 70%),var(--bg)}
.wrap{max-width:520px;margin:0 auto;padding:16px 16px 96px}
/* Cabecera y marca */
.top{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:6px 0 14px}
.brand{display:flex;align-items:center;gap:10px}
.logo{width:40px;height:40px;flex:none}
.logo .ring{fill:none;stroke:var(--orange);stroke-width:3}
.logo .needle{stroke:var(--text);stroke-width:3;stroke-linecap:round}
.logo .hub{fill:var(--orange)}
.wordmark{display:block;font-weight:800;letter-spacing:.2em;font-size:1.05rem}
.wordmark b{color:var(--orange);font-weight:800}
.brand small{display:block;color:var(--muted);font-size:.72rem;letter-spacing:.08em;text-transform:uppercase}
.pill{display:inline-flex;align-items:center;gap:6px;font-size:.75rem;color:var(--muted);
border:1px solid var(--line);border-radius:999px;padding:5px 10px;background:var(--card)}
.dot{width:8px;height:8px;border-radius:50%;background:var(--muted)}
.dot.ok{background:var(--orange);box-shadow:0 0 8px var(--orange)}.dot.err{background:var(--danger)}
/* Pestañas */
.tabs{display:grid;grid-template-columns:repeat(3,1fr);gap:4px;background:var(--card);
border:1px solid var(--line);border-radius:12px;padding:4px;margin-bottom:16px}
.tabs button{border:0;background:transparent;color:var(--muted);font:inherit;font-weight:600;
padding:10px 4px;border-radius:9px;cursor:pointer;min-height:42px}
.tabs button[aria-selected=true]{background:var(--orange);color:#111}
/* Tarjetas */
.card{background:var(--card);border:1px solid var(--line);border-radius:var(--radius);padding:18px;margin-bottom:14px}
.card h2{font-size:.72rem;text-transform:uppercase;letter-spacing:.12em;color:var(--orange);margin:0 0 12px}
.hint{color:var(--muted);font-size:.85rem;margin:0 0 12px}
/* Indicador */
.hero{text-align:center;padding:22px 18px 18px}
.gauge{width:min(240px,70vw);height:auto;display:block;margin:0 auto}
.g-track{fill:none;stroke:var(--card-2);stroke-width:14}
.g-arc{fill:none;stroke:var(--orange);stroke-width:14;stroke-linecap:round;transition:stroke-dasharray .25s linear}
.g-tick{stroke:#3a3a3a;stroke-width:2}
.g-tick.major{stroke:#5a5a5a;stroke-width:3}
.g-needle{stroke:var(--text);stroke-width:4;stroke-linecap:round}
.g-hub{fill:var(--text)}
.g-mark-open{fill:var(--orange);stroke:var(--bg);stroke-width:3}
.g-mark-closed{fill:var(--text);stroke:var(--bg);stroke-width:3}
.state{display:block;margin-top:10px;font-size:1.7rem;font-weight:800;letter-spacing:.14em}
.state.open{color:var(--orange)}.state.closed{color:var(--text)}.state.manual{color:var(--muted)}
.angle-now{color:var(--muted);font-variant-numeric:tabular-nums}
.moving{animation:pulse 1s ease-in-out infinite}
@keyframes pulse{50%{opacity:.45}}
.legend{display:flex;justify-content:center;gap:16px;font-size:.78rem;color:var(--muted);margin-top:8px}
.legend i{display:inline-block;width:9px;height:9px;border-radius:50%;margin-right:5px;vertical-align:-1px}
.legend .lo{background:var(--orange)}.legend .lc{background:var(--text)}
/* Botones */
button{font:inherit}
.btn{cursor:pointer;border-radius:12px;font-weight:800;letter-spacing:.12em;min-height:52px;padding:12px 16px;
border:2px solid var(--line);background:var(--card-2);color:var(--text)}
.btn:disabled{opacity:.45;cursor:not-allowed}
.btn-primary{background:var(--orange);border-color:var(--orange);color:#111}
.btn-primary:active{background:var(--orange-2)}
.btn-outline{background:transparent;border-color:var(--text)}
.btn-ghost{background:transparent;letter-spacing:.04em;font-weight:600;color:var(--muted)}
.btn-small{min-height:40px;padding:8px 12px;font-size:.82rem;letter-spacing:.04em;font-weight:600}
.wide{width:100%}
.actions{display:grid;grid-template-columns:1fr 1fr;gap:12px;margin-bottom:14px}
.actions .btn{min-height:64px;font-size:1.05rem}
/* Datos */
.grid{display:grid;grid-template-columns:1fr 1fr;gap:14px;margin:0}
.grid div{min-width:0}
.grid .span{grid-column:1/-1}
dt{font-size:.7rem;text-transform:uppercase;letter-spacing:.1em;color:var(--muted)}
dd{margin:2px 0 0;font-weight:600;overflow-wrap:anywhere}
.tag{display:inline-block;font-size:.72rem;font-weight:700;letter-spacing:.06em;padding:2px 8px;border-radius:999px;
background:var(--orange-dim);color:var(--orange)}
/* Formularios */
label{display:block;font-size:.85rem;color:var(--muted);margin-bottom:6px}
input[type=password],input[type=number],input[type=time],input[type=date]{width:100%;padding:11px 12px;font:inherit;
font-size:1rem;border:1px solid var(--line);border-radius:10px;background:var(--bg);color:var(--text)}
input:focus-visible,button:focus-visible{outline:2px solid var(--orange);outline-offset:2px}
input[type=range]{width:100%;accent-color:var(--orange);height:36px;margin:8px 0 2px}
.row{display:flex;justify-content:space-between;align-items:baseline;gap:8px}
.big{font-size:1.9rem;font-weight:800;font-variant-numeric:tabular-nums}
.scale{display:flex;justify-content:space-between;font-size:.75rem;color:var(--muted)}
.two{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.field{margin-bottom:14px}
.inline{display:grid;grid-template-columns:1fr auto;gap:8px;align-items:end}
.switch-row{display:flex;justify-content:space-between;align-items:center;gap:12px;margin-bottom:14px}
.switch-row h2{margin:0}
.switch{position:relative;width:52px;height:30px;flex:none}
.switch input{position:absolute;opacity:0;width:100%;height:100%;margin:0;cursor:pointer}
.switch span{position:absolute;inset:0;border-radius:999px;background:var(--card-2);border:1px solid var(--line);pointer-events:none}
.switch span::after{content:"";position:absolute;top:3px;left:3px;width:22px;height:22px;border-radius:50%;
background:var(--muted);transition:transform .15s}
.switch input:checked+span{background:var(--orange-dim);border-color:var(--orange)}
.switch input:checked+span::after{transform:translateX(22px);background:var(--orange)}
.days{display:grid;grid-template-columns:repeat(7,1fr);gap:6px}
.days button{min-height:44px;border-radius:10px;border:1px solid var(--line);background:var(--card-2);
color:var(--muted);font-weight:700;cursor:pointer}
.days button[aria-pressed=true]{background:var(--orange);border-color:var(--orange);color:#111}
.chips{list-style:none;padding:0;margin:12px 0 0;display:flex;flex-wrap:wrap;gap:8px}
.chips li{display:flex;align-items:center;gap:6px;background:var(--card-2);border:1px solid var(--line);
border-radius:999px;padding:4px 4px 4px 12px;font-size:.88rem}
.chips li.empty{border:0;background:transparent;padding:0;color:var(--muted)}
.chips button{width:30px;height:30px;border-radius:50%;border:0;background:transparent;color:var(--muted);cursor:pointer;font-size:1rem}
.chips button:hover{color:var(--danger)}
.check{display:flex;gap:10px;align-items:flex-start;color:var(--text);font-size:.92rem;cursor:pointer}
.check input{width:20px;height:20px;accent-color:var(--orange);margin:1px 0 0;flex:none}
.msg{min-height:1.2em;font-size:.88rem;color:var(--orange);margin:10px 0 0}
.msg.err{color:var(--danger)}
/* Wi-Fi */
.sta{margin:0 0 12px;font-size:.9rem;overflow-wrap:anywhere}
.nets{list-style:none;margin:12px 0 0;padding:0;display:grid;gap:8px}
.nets li{color:var(--muted);font-size:.9rem}
.net{width:100%;display:flex;justify-content:space-between;align-items:center;gap:8px;text-align:left;cursor:pointer;
border-radius:10px;border:1px solid var(--line);background:var(--card-2);color:var(--text);padding:12px;min-height:48px}
.net:disabled{opacity:.45;cursor:not-allowed}
.net span{font-weight:600;overflow-wrap:anywhere}
.net small{color:var(--muted);white-space:nowrap}
.join{margin-top:12px}
.join p{margin:0 0 10px;overflow-wrap:anywhere}
/* Tipo de servo */
.segmented{display:grid;grid-template-columns:repeat(4,1fr);gap:6px;margin-bottom:8px}
.segmented button{min-height:52px;border-radius:10px;border:1px solid var(--line);background:var(--card-2);
color:var(--muted);font-weight:800;font-size:1rem;cursor:pointer}
.segmented button[aria-checked=true]{background:var(--orange);border-color:var(--orange);color:#111}
details.adv{border-top:1px solid var(--line);margin:4px 0 14px;padding-top:6px}
details.adv summary{cursor:pointer;color:var(--muted);font-size:.88rem;padding:8px 0;min-height:40px}
details.adv[open] summary{color:var(--orange)}
details.adv .two{margin-bottom:10px}
/* Zona peligrosa */
.card.danger{border-color:rgba(255,90,78,.45)}
.card.danger h2{color:var(--danger)}
.card.danger input{margin-bottom:12px}
.btn-danger{background:transparent;border-color:var(--danger);color:var(--danger)}
.btn-danger:active{background:rgba(255,90,78,.12)}
/* Aviso de cambio de red */
.notice{border:1px solid var(--orange);background:var(--orange-dim);color:var(--text);border-radius:12px;
padding:12px 14px;margin-bottom:14px;font-size:.9rem;overflow-wrap:anywhere}
/* Aviso flotante */
.toast{position:fixed;left:16px;right:16px;bottom:16px;max-width:488px;margin:0 auto;background:#2a1410;
border:1px solid var(--danger);color:#ffd9d4;border-radius:12px;padding:12px 14px;font-size:.9rem}
/* Login */
.login{max-width:400px;padding-top:12vh}
.login .brand{justify-content:center;margin-bottom:22px}
.error{color:var(--danger);font-size:.9rem;margin:12px 0 0}
)CSS";

// Logo: un dial con su aguja (mismo motivo que el indicador del panel).
#define SERVO_LOGO_SVG                                                                  \
  "<svg class=\"logo\" viewBox=\"0 0 40 40\" aria-hidden=\"true\">"                     \
  "<circle class=\"ring\" cx=\"20\" cy=\"20\" r=\"16\"/>"                               \
  "<line class=\"needle\" x1=\"20\" y1=\"20\" x2=\"29\" y2=\"10\"/>"                    \
  "<circle class=\"hub\" cx=\"20\" cy=\"20\" r=\"3.5\"/></svg>"

#define SERVO_BRAND_HTML                                                                \
  "<div class=\"brand\">" SERVO_LOGO_SVG                                                \
  "<div><span class=\"wordmark\">SERVO<b>GATE</b></span>"                               \
  "<small>control de apertura</small></div></div>"

// La página de login se envía en dos trozos para poder insertar, en medio,
// un mensaje de error generado por el servidor (texto fijo, nunca datos del usuario).
constexpr char kLoginHead[] =
    "<!doctype html><html lang=\"es\"><head><meta charset=\"utf-8\">"
    "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
    "<title>ServoGate · Acceso</title><link rel=\"stylesheet\" href=\"/style.css\"></head>"
    "<body><main class=\"wrap login\">" SERVO_BRAND_HTML
    "<form class=\"card\" method=\"post\" action=\"/login\">"
    "<h2>Acceso restringido</h2>"
    "<label for=\"password\">Contraseña de administrador</label>"
    "<input id=\"password\" name=\"password\" type=\"password\" autocomplete=\"current-password\""
    " maxlength=\"128\" required autofocus>";

constexpr char kLoginTail[] =
    "<button class=\"btn btn-primary wide\" type=\"submit\">ENTRAR</button>"
    "</form></main></body></html>";

constexpr char kAppHtml[] =
    "<!doctype html><html lang=\"es\"><head><meta charset=\"utf-8\">"
    "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
    "<title>ServoGate</title><link rel=\"stylesheet\" href=\"/style.css\">"
    "<script src=\"/app.js\" defer></script></head><body><div class=\"wrap\">"
    "<header class=\"top\">" SERVO_BRAND_HTML
    "<span class=\"pill\"><span class=\"dot\" id=\"dot\"></span><span id=\"link\">Conectando…</span></span>"
    "</header>"
    R"HTML(
<nav class="tabs" role="tablist">
<button type="button" role="tab" id="tabControl" aria-selected="true" aria-controls="paneControl">Control</button>
<button type="button" role="tab" id="tabSchedule" aria-selected="false" aria-controls="paneSchedule">Horario</button>
<button type="button" role="tab" id="tabSettings" aria-selected="false" aria-controls="paneSettings">Ajustes</button>
</nav>
<div class="notice" id="apBanner" role="status" hidden></div>

<section id="paneControl" role="tabpanel">
<div class="card hero">
<svg class="gauge" viewBox="0 0 220 220" aria-hidden="true">
<circle class="g-track" id="gTrack" cx="110" cy="110" r="90" transform="rotate(-90 110 110)"/>
<circle class="g-arc" id="gArc" cx="110" cy="110" r="90" transform="rotate(-90 110 110)" stroke-dasharray="0 566"/>
<g id="gTicks"></g>
<circle class="g-mark-closed" id="gClosed" cx="110" cy="20" r="7"/>
<circle class="g-mark-open" id="gOpen" cx="110" cy="20" r="7"/>
<line class="g-needle" id="gNeedle" x1="110" y1="110" x2="110" y2="40"/>
<circle class="g-hub" cx="110" cy="110" r="9"/>
</svg>
<span class="state" id="stateLabel">—</span>
<span class="angle-now"><span id="angleNow">--</span>° · objetivo <span id="angleTarget">--</span>°</span>
<div class="legend"><span><i class="lo"></i>Abierto <span id="legOpen">--</span>°</span>
<span><i class="lc"></i>Cerrado <span id="legClosed">--</span>°</span></div>
</div>

<div class="actions">
<button type="button" class="btn btn-primary" id="btnOpen">ABRIR</button>
<button type="button" class="btn btn-outline" id="btnClose">CERRAR</button>
</div>

<div class="card">
<dl class="grid">
<div><dt>Hora del equipo</dt><dd id="iClock">—</dd></div>
<div><dt>Próxima acción</dt><dd id="iNext">—</dd></div>
<div><dt>Alarma (GPIO<span id="iAlarmPin">4</span>)</dt><dd id="iAlarm">—</dd></div>
<div><dt>Hoy</dt><dd id="iToday">—</dd></div>
<div class="span"><dt>Última acción</dt><dd id="iLast">—</dd></div>
</dl>
</div>

<div class="card">
<h2>Posición manual</h2>
<div class="row"><label for="angle">Llevar el servo a</label><span class="big" id="angleValue">--°</span></div>
<input id="angle" type="range" min="0" max="360" step="1" value="0">
<div class="scale" id="scale"></div>
</div>
</section>

<section id="paneSchedule" role="tabpanel" hidden>
<div class="card">
<div class="switch-row"><div><h2>Horario automático</h2></div>
<span class="switch"><input type="checkbox" id="sEnabled" aria-label="Horario automático activado"><span></span></span></div>
<div class="two field">
<div><label for="sOpen">Hora de apertura</label><input type="time" id="sOpen" required></div>
<div><label for="sClose">Hora de cierre</label><input type="time" id="sClose" required></div>
</div>
<label>Días</label>
<div class="days" id="sDays"></div>
</div>

<div class="card">
<h2>Fechas anuladas</h2>
<p class="hint">Esos días <strong>no se abre</strong> a la hora programada: solo con el botón ABRIR o al quitar la alarma. El cierre programado sí se hace.</p>
<div class="inline"><div><label for="hDate">Fecha</label><input type="date" id="hDate"></div>
<button type="button" class="btn btn-small" id="hAdd">Añadir</button></div>
<ul class="chips" id="hList"></ul>
</div>

<div class="card">
<h2>Alarma</h2>
<p class="hint">Entrada GPIO<span id="hAlarmPin">4</span>: en ALTO (alarma puesta) cierra; en BAJO (alarma quitada) abre. Actúa solo cuando cambia.</p>
<label class="check"><input type="checkbox" id="sAlarmAlways"><span>Usar la alarma también en días normales (por defecto solo en fechas anuladas)</span></label>
</div>

<button type="button" class="btn btn-primary wide" id="saveSchedule">GUARDAR HORARIO</button>
<p class="msg" id="scheduleMsg" role="status"></p>
</section>

<section id="paneSettings" role="tabpanel" hidden>
<div class="card">
<h2>Servo</h2>
<label id="sTypeLabel">Tipo de servo (recorrido)</label>
<div class="segmented" id="sType" role="radiogroup" aria-labelledby="sTypeLabel"></div>
<p class="hint" id="sTypeHint">—</p>
<p class="hint">Ángulos: mueve el servo con "Posición manual" hasta el punto deseado y pulsa "Usar actual".</p>
<div class="field inline"><div><label for="aOpen">Abierto (grados)</label><input type="number" id="aOpen" min="0" max="360" step="1" inputmode="numeric"></div>
<button type="button" class="btn btn-small" id="aOpenUse">Usar actual</button></div>
<div class="field inline"><div><label for="aClosed">Cerrado (grados)</label><input type="number" id="aClosed" min="0" max="360" step="1" inputmode="numeric"></div>
<button type="button" class="btn btn-small" id="aClosedUse">Usar actual</button></div>
<details class="adv"><summary>Calibración avanzada (pulsos)</summary>
<p class="hint">Ancho de pulso para 0° y para el recorrido máximo. Si el servo no llega a los extremos, amplía el rango poco a poco; si zumba o fuerza contra el tope, redúcelo. Límites: 500–2500 µs.</p>
<div class="two"><div><label for="pMin">Pulso en 0° (µs)</label><input type="number" id="pMin" min="500" max="2500" step="10" inputmode="numeric"></div>
<div><label for="pMax">Pulso en el máximo (µs)</label><input type="number" id="pMax" min="500" max="2500" step="10" inputmode="numeric"></div></div>
<button type="button" class="btn btn-small wide" id="pReset">Valores típicos del tipo elegido</button>
</details>
<button type="button" class="btn btn-primary wide" id="saveServo">GUARDAR SERVO</button>
<p class="msg" id="servoMsg" role="status"></p>
</div>

<div class="card">
<h2>Reloj</h2>
<p class="hint" id="clockInfo">—</p>
<button type="button" class="btn btn-small wide" id="syncTime">Sincronizar con este dispositivo</button>
</div>

<div class="card">
<h2>Conectar a otra red Wi-Fi</h2>
<p class="sta" id="staStatus">Sin red configurada</p>
<p class="hint" id="apStatus">—</p>
<button type="button" class="btn btn-small wide" id="scan">Buscar redes</button>
<ul class="nets" id="nets" hidden></ul>
<form class="join" id="joinForm" hidden>
<p>Red elegida: <strong id="joinSsid"></strong></p>
<label for="joinPass">Clave de esa red</label>
<input id="joinPass" type="password" autocomplete="off" minlength="8" maxlength="63" required>
<button class="btn btn-primary wide" type="submit">CONECTAR</button>
</form>
<button type="button" class="btn btn-ghost btn-small wide" id="forget" hidden>Olvidar la red guardada</button>
</div>

<div class="card danger">
<h2>Valores de fábrica</h2>
<p class="hint"><strong>Solo Wi-Fi:</strong> olvida la red Wi-Fi guardada (vuelve la red «Servo») y cierra las sesiones. Conserva servo, ángulos y horario.<br>
<strong>Todo:</strong> además borra el tipo de servo, los ángulos, el horario y las fechas anuladas.<br>
Ninguno cambia la contraseña de administrador ni la red «Servo». Con el GPIO<span id="rPin">5</span> a GND: soltar a los <span id="rWifiHold">5</span> s = solo Wi-Fi; mantener <span id="rAllHold">10</span> s = todo.</p>
<label for="rPass">Confirma con la contraseña de administrador</label>
<input type="password" id="rPass" autocomplete="current-password" maxlength="128">
<div class="two">
<button type="button" class="btn btn-danger btn-small" id="rWifiBtn">SOLO WI-FI</button>
<button type="button" class="btn btn-danger btn-small" id="rAllBtn">TODO</button>
</div>
<p class="msg" id="rMsg" role="status"></p>
</div>

<button type="button" class="btn btn-ghost wide" id="logout">Cerrar sesión</button>
</section>
</div>
<div class="toast" id="error" role="alert" hidden></div>
</body></html>
)HTML";

constexpr char kAppJs[] = R"JS('use strict';
(() => {
  const $ = (id) => document.getElementById(id);
  const SVG_NS = 'http://www.w3.org/2000/svg';
  const POLL_MS = 1500;        // refresco del estado
  const TIMEOUT_MS = 5000;     // una petición más lenta se considera fallida
  const SEND_GAP_MS = 120;     // como mucho ~8 órdenes/s mientras se arrastra el slider
  const SCAN_LIMIT_MS = 20000;
  const TIME_SYNC_MS = 10 * 60 * 1000;
  const GAUGE = { cx: 110, cy: 110, r: 90 };
  const CIRC = 2 * Math.PI * GAUGE.r;
  // Lunes primero; el bit es el de getDay() (0 = domingo).
  const DAYS = [['L', 1], ['M', 2], ['X', 3], ['J', 4], ['V', 5], ['S', 6], ['D', 0]];
  const SERVO_TYPES = [45, 90, 180, 360];
  const SCALE_STEP = { 45: 15, 90: 30, 180: 45, 360: 90 };  // marcas grandes y etiquetas
  // Mismos valores que typicalServoPulses() en el firmware.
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
    const password = $('rPass').value;
    if (!password) return setMsg('rMsg', 'Escribe la contraseña de administrador', true);
    const question = scope === 'wifi'
      ? '¿Olvidar la red Wi-Fi guardada? El ESP32 se reiniciará con la red «Servo» encendida. El resto de la configuración se conserva.'
      : '¿Restablecer TODO? Se borrará toda la configuración (servo, ángulos, horario, fechas, Wi-Fi) y el ESP32 se reiniciará.';
    if (!confirm(question)) return;
    $('rPass').value = '';
    try {
      await post('/api/factory-reset', { scope, password });
      $('rWifiBtn').disabled = true;
      $('rAllBtn').disabled = true;
      setMsg('rMsg', 'Restableciendo… El ESP32 se reinicia. Si estabas en otra red, conéctate a la red «Servo» y entra en https://192.168.4.1/', false);
      setTimeout(() => location.replace('/login'), 12000);
    } catch (err) {
      setMsg('rMsg', 'No se restableció: ' + err.message, true);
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
)JS";

}  // namespace web_assets

#undef SERVO_BRAND_HTML
#undef SERVO_LOGO_SVG
