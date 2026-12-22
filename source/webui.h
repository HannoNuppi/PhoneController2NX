// GENERIERT von tools/embed_web.py aus web/index.html. Nicht von Hand ändern.
#pragma once
#include <cstddef>

static const char kIndexHtml[] = R"PNXHTML(<!doctype html>
<html lang="de">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no, viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<meta name="theme-color" content="#0e1014">
<title>PhoneController2NX</title>
<style>
:root {
  /* Alle Größen skalieren mit der kleineren Bildschirmseite, damit Handy und Tablet passen. */
  --s: min(1vh, 0.55vw);
  --bg: #0e1014;
  --panel: #1a1e26;
  --key: #2a303b;
  --key-edge: #3a4250;
  --txt: #eef1f6;
  --muted: #8d97a8;
  --pc: #ff4554;
  --ok: #4ade80;
  --warn: #fbbf24;
  --bad: #f87171;
}
* { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
html, body {
  margin: 0; height: 100%; overflow: hidden; background: var(--bg); color: var(--txt);
  font-family: system-ui, -apple-system, "Segoe UI", Roboto, sans-serif;
  touch-action: none; overscroll-behavior: none;
  -webkit-user-select: none; user-select: none; -webkit-touch-callout: none;
}
@supports (height: 100dvh) { html, body { height: 100dvh; } }

#app {
  position: fixed; inset: 0;
  padding: env(safe-area-inset-top) env(safe-area-inset-right) env(safe-area-inset-bottom) env(safe-area-inset-left);
  display: grid; grid-template-columns: 1fr calc(var(--s) * 32) 1fr;
  align-items: center; justify-items: center;
}

.side { position: relative; width: calc(var(--s) * 62); height: calc(var(--s) * 90); }
.left { justify-self: end; margin-right: calc(var(--s) * 1); }
.right { justify-self: start; margin-left: calc(var(--s) * 1); }

.key {
  position: absolute; display: flex; align-items: center; justify-content: center;
  background: var(--key); border: calc(var(--s) * 0.35) solid var(--key-edge); color: var(--txt);
  font-weight: 700; font-size: calc(var(--s) * 4.2); border-radius: calc(var(--s) * 3);
  transition: transform 40ms, background 40ms;
}
.key.on, .arrow.on { background: var(--pc); border-color: var(--pc); transform: scale(0.94); color: #fff; }

.shoulder { top: 0; width: calc(var(--s) * 28); height: calc(var(--s) * 13); }
.zl { left: calc(var(--s) * 2); }  .l { left: calc(var(--s) * 33); }
.r { left: calc(var(--s) * 2); }   .zr { left: calc(var(--s) * 33); }

.stick {
  position: absolute; width: calc(var(--s) * 34); height: calc(var(--s) * 34); border-radius: 50%;
  background: radial-gradient(circle at 50% 50%, #12151b 0%, #181c24 62%, #232a35 100%);
  border: calc(var(--s) * 0.5) solid var(--key-edge);
}
.stick .knob {
  position: absolute; left: 50%; top: 50%; width: 46%; height: 46%; margin: -23% 0 0 -23%;
  border-radius: 50%; background: radial-gradient(circle at 35% 30%, #556070, #333b49);
  border: calc(var(--s) * 0.4) solid #6b7788; will-change: transform; pointer-events: none;
}
.stick.on { border-color: var(--pc); }
.stick-l { left: calc(var(--s) * 14); top: calc(var(--s) * 16); }
.stick-r { left: calc(var(--s) * 14); top: calc(var(--s) * 54); }

.tiny { width: calc(var(--s) * 11); height: calc(var(--s) * 11); border-radius: 50%; font-size: calc(var(--s) * 3.2); }
.l3 { left: calc(var(--s) * 50); top: calc(var(--s) * 40); }
.r3 { left: calc(var(--s) * 1); top: calc(var(--s) * 40); }

.dpad { position: absolute; left: calc(var(--s) * 14); top: calc(var(--s) * 54); width: calc(var(--s) * 36); height: calc(var(--s) * 36); }
.arrow {
  position: absolute; width: calc(var(--s) * 12); height: calc(var(--s) * 12); display: flex; align-items: center; justify-content: center;
  background: var(--key); border: calc(var(--s) * 0.35) solid var(--key-edge); font-size: calc(var(--s) * 4); color: var(--txt);
  pointer-events: none;
}
.arrow.up { left: calc(var(--s) * 12); top: 0; border-radius: calc(var(--s) * 3) calc(var(--s) * 3) 0 0; }
.arrow.down { left: calc(var(--s) * 12); top: calc(var(--s) * 24); border-radius: 0 0 calc(var(--s) * 3) calc(var(--s) * 3); }
.arrow.lft { left: 0; top: calc(var(--s) * 12); border-radius: calc(var(--s) * 3) 0 0 calc(var(--s) * 3); }
.arrow.rgt { left: calc(var(--s) * 24); top: calc(var(--s) * 12); border-radius: 0 calc(var(--s) * 3) calc(var(--s) * 3) 0; }
.dpad .mid { position: absolute; left: calc(var(--s) * 12); top: calc(var(--s) * 12); width: calc(var(--s) * 12); height: calc(var(--s) * 12); background: var(--key); }

.face { position: absolute; left: calc(var(--s) * 14); top: calc(var(--s) * 15); width: calc(var(--s) * 36); height: calc(var(--s) * 36); }
.face .key { width: calc(var(--s) * 13); height: calc(var(--s) * 13); border-radius: 50%; font-size: calc(var(--s) * 5); }
.face .bx { left: calc(var(--s) * 11.5); top: 0; }
.face .by { left: 0; top: calc(var(--s) * 11.5); }
.face .ba { left: calc(var(--s) * 23); top: calc(var(--s) * 11.5); }
.face .bb { left: calc(var(--s) * 11.5); top: calc(var(--s) * 23); }

.center { display: flex; flex-direction: column; align-items: center; gap: calc(var(--s) * 1.6); text-align: center; width: 100%; }
.badge {
  width: calc(var(--s) * 15); height: calc(var(--s) * 15); border-radius: 50%; background: var(--pc);
  display: flex; align-items: center; justify-content: center; color: #101216; font-weight: 800;
  font-size: calc(var(--s) * 8.5); box-shadow: 0 0 calc(var(--s) * 3) color-mix(in srgb, var(--pc) 55%, transparent);
  transition: background 150ms;
}
.badge.idle { background: #3a4250; color: var(--muted); box-shadow: none; }
#app.queued .side, #app.queued .menu-row, #app.queued .rails { opacity: 0.28; filter: grayscale(1); }
#app.queued .badge { font-size: calc(var(--s) * 6); }
.pname { font-weight: 700; font-size: calc(var(--s) * 3.8); }
.status { font-size: calc(var(--s) * 2.8); color: var(--muted); min-height: calc(var(--s) * 7.2); line-height: 1.25; display: flex; align-items: flex-start; gap: calc(var(--s) * 1); justify-content: center; }
.dot { width: calc(var(--s) * 1.8); height: calc(var(--s) * 1.8); border-radius: 50%; background: var(--muted); flex: none; margin-top: calc(var(--s) * 0.5); }
.dot.ok { background: var(--ok); } .dot.warn { background: var(--warn); } .dot.bad { background: var(--bad); }

.chip {
  font: inherit; font-size: calc(var(--s) * 3); font-weight: 600; color: var(--txt); background: var(--panel);
  border: calc(var(--s) * 0.35) solid var(--key-edge); border-radius: 99px; padding: calc(var(--s) * 1.6) calc(var(--s) * 3.2);
}
.chip:active { background: var(--key); }

.menu-row, .rails { display: flex; gap: calc(var(--s) * 2); }
.pill { position: static; width: calc(var(--s) * 11); height: calc(var(--s) * 8); font-size: calc(var(--s) * 5); }
.rails { display: none; }
.rail { position: static; width: calc(var(--s) * 13); height: calc(var(--s) * 10); font-size: calc(var(--s) * 3.4); }

#app[data-type="left"] .right, #app[data-type="right"] .left { display: none; }
#app[data-type="left"] .rails, #app[data-type="right"] .rails { display: flex; }
#app[data-type="left"] [data-b="PLUS"], #app[data-type="right"] [data-b="MINUS"] { display: none; }

/* Auswahl des Controller-Typs */
#sheet { position: fixed; inset: 0; background: rgba(6, 8, 11, 0.82); display: none; align-items: center; justify-content: center; padding: 16px; z-index: 10; touch-action: auto; }
#sheet.open { display: flex; }
.sheet-box { background: var(--panel); border: 1px solid var(--key-edge); border-radius: 16px; padding: 16px; width: min(560px, 100%); max-height: 100%; overflow: auto; }
.sheet-box h2 { margin: 0 0 10px; font-size: 17px; }
.opts { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; }
.opt { font: inherit; color: var(--txt); text-align: left; background: var(--key); border: 2px solid transparent; border-radius: 12px; padding: 10px 12px; }
.opt b { display: block; font-size: 15px; } .opt span { font-size: 12.5px; color: var(--muted); }
.opt.sel { border-color: var(--pc); }
.row { display: flex; align-items: center; justify-content: space-between; margin-top: 12px; font-size: 14px; gap: 12px; }
.row button { font: inherit; font-weight: 600; color: var(--txt); background: var(--key); border: 1px solid var(--key-edge); border-radius: 10px; padding: 8px 14px; }
.hint { margin-top: 10px; font-size: 12.5px; color: var(--muted); line-height: 1.4; }

/* Hochkant-Hinweis nur auf schmalen Geräten (Handy) */
#rotate { position: fixed; inset: 0; background: rgba(6, 8, 11, 0.94); display: none; flex-direction: column; gap: 14px; align-items: center; justify-content: center; text-align: center; padding: 24px; z-index: 20; }
#rotate .ico { font-size: 54px; }
#rotate small { color: var(--muted); }
@media (orientation: portrait) and (max-width: 640px) { #rotate:not(.dismissed) { display: flex; } }
</style>
</head>
<body>
<div id="app" data-type="pro">

  <section class="side left">
    <div class="key shoulder zl" data-b="ZL">ZL</div>
    <div class="key shoulder l" data-b="L">L</div>
    <div class="stick stick-l" data-stick="l"><div class="knob"></div></div>
    <div class="key tiny l3" data-b="L3">L3</div>
    <div class="dpad">
      <div class="mid"></div>
      <div class="arrow up" data-b="UP">▲</div>
      <div class="arrow lft" data-b="LEFT">◀</div>
      <div class="arrow rgt" data-b="RIGHT">▶</div>
      <div class="arrow down" data-b="DOWN">▼</div>
    </div>
  </section>

  <section class="center">
    <div class="badge idle" id="badge"><span id="pnum">–</span></div>
    <div class="pname" id="pname">Verbinde…</div>
    <div class="status"><span class="dot" id="dot"></span><span id="status"></span></div>
    <button class="chip" id="typeBtn" type="button">Pro-Controller</button>
    <div class="menu-row">
      <div class="key pill" data-b="MINUS">−</div>
      <div class="key pill" data-b="PLUS">+</div>
    </div>
    <div class="rails">
      <div class="key rail" data-b="SL">SL</div>
      <div class="key rail" data-b="SR">SR</div>
    </div>
  </section>

  <section class="side right">
    <div class="key shoulder r" data-b="R">R</div>
    <div class="key shoulder zr" data-b="ZR">ZR</div>
    <div class="face">
      <div class="key bx" data-b="X">X</div>
      <div class="key by" data-b="Y">Y</div>
      <div class="key ba" data-b="A">A</div>
      <div class="key bb" data-b="B">B</div>
    </div>
    <div class="key tiny r3" data-b="R3">R3</div>
    <div class="stick stick-r" data-stick="r"><div class="knob"></div></div>
  </section>
</div>

<div id="sheet">
  <div class="sheet-box">
    <h2>Controller-Typ</h2>
    <div class="opts" id="opts"></div>
    <div class="row"><span>Vibration beim Tippen (nur Android)</span><button id="hapticBtn" type="button"></button></div>
    <div class="hint">Spieler 5 bis 8 funktionieren nur in Spielen, die mehr als 4 Spieler unterstützen. Dein Platz wird von der Switch vergeben.</div>
    <div class="row"><span></span><button id="closeSheet" type="button">Fertig</button></div>
  </div>
</div>

<div id="rotate">
  <div class="ico">⟳</div>
  <div><b>Bitte das Gerät quer halten</b></div>
  <small>Der Controller wird im Querformat angezeigt.</small>
  <small>(Tippen zum Ausblenden)</small>
</div>

<script>
(() => {
  'use strict';

  const BTN = { A: 0, B: 1, X: 2, Y: 3, L3: 4, R3: 5, L: 6, R: 7, ZL: 8, ZR: 9, PLUS: 10, MINUS: 11,
                LEFT: 12, UP: 13, RIGHT: 14, DOWN: 15, SL: 16, SR: 17 };
  const TYPES = [
    { key: 'pro',   name: 'Pro-Controller', desc: 'Alle Tasten, beide Sticks' },
    { key: 'dual',  name: 'Doppel-Joy-Con', desc: 'Beide Joy-Con zusammen' },
    { key: 'left',  name: 'Joy-Con links',  desc: 'Einzeln, quer gehalten' },
    { key: 'right', name: 'Joy-Con rechts', desc: 'Einzeln, quer gehalten' },
  ];
  // Spieler 2..8
  const COLORS = ['#ff4554', '#35c8ff', '#ffd23f', '#5be37d', '#c07bff', '#ff9a3d', '#f06fb7'];
  const MSG_STATE = 1, MSG_SET_TYPE = 2;

  const $ = (s) => document.querySelector(s);
  const app = $('#app');

  function lsGet(k) { try { return localStorage.getItem(k); } catch (e) { return null; } }
  function lsSet(k, v) { try { localStorage.setItem(k, v); } catch (e) { /* privater Modus */ } }

  let padType = (() => { const v = parseInt(lsGet('pnx.type'), 10); return v >= 0 && v < 4 ? v : 0; })();
  let haptics = lsGet('pnx.haptics') !== '0';

  let ws = null, retryTimer = null, wasConnected = false;
  let player = 0, active = false, reason = '', connected = false, full = false;
  let queuePos = 0, queueTotal = 0; // > 0: Handy wartet in der Warteschlange
  const input = { buttons: 0, lx: 0, ly: 0, rx: 0, ry: 0 };

  /* ---------- Anzeige ---------- */
  function refresh() {
    const queued = connected && queuePos > 0 && player === 0;
    app.classList.toggle('queued', queued);
    app.dataset.type = TYPES[padType].key;
    $('#typeBtn').textContent = TYPES[padType].name;

    const badge = $('#badge');
    const color = player >= 2 ? COLORS[(player - 2) % COLORS.length] : null;
    if (color) document.documentElement.style.setProperty('--pc', color);
    badge.classList.toggle('idle', !color || !connected);
    $('#pnum').textContent = queued ? '#' + queuePos : (player && connected ? String(player) : '–');
    $('#pname').textContent = queued ? 'Warteschlange' : (player && connected ? 'Spieler ' + player : 'PhoneController');

    let text, dot;
    if (full) { text = 'Alle Plätze sind belegt. Es wird erneut versucht…'; dot = 'bad'; }
    else if (!connected) { text = wasConnected ? 'Verbindung getrennt. Verbinde neu…' : 'Verbinde mit der Switch…'; dot = 'warn'; }
    else if (queued) { text = 'Platz ' + queuePos + ' von ' + queueTotal + ' – du kommst bald dran.'; dot = 'warn'; }
    else if (active) { text = 'Verbunden'; dot = 'ok'; }
    else if (reason === 'p1') { text = 'Warte auf echten Controller (Spieler 1)'; dot = 'warn'; }
    else if (reason === 'attach') { text = 'Controller wird angelegt…'; dot = 'warn'; }
    else { text = 'Warte auf die Switch…'; dot = 'warn'; }
    $('#status').textContent = text;
    $('#dot').className = 'dot ' + dot;
  }

  /* ---------- Verbindung ---------- */
  function wsSend(buf) { if (ws && ws.readyState === 1) ws.send(buf); }

  function sendType() { wsSend(new Uint8Array([MSG_SET_TYPE, padType]).buffer); }

  let lastSent = 0, sendTimer = null;
  function sendState() {
    if (!ws || ws.readyState !== 1) return;
    const dv = new DataView(new ArrayBuffer(13));
    dv.setUint8(0, MSG_STATE);
    dv.setUint32(1, input.buttons >>> 0, true);
    dv.setInt16(5, input.lx, true);
    dv.setInt16(7, input.ly, true);
    dv.setInt16(9, input.rx, true);
    dv.setInt16(11, input.ry, true);
    ws.send(dv.buffer);
    lastSent = performance.now();
  }
  function emit() {
    const wait = 8 - (performance.now() - lastSent);
    if (wait <= 0) { sendState(); return; }
    if (!sendTimer) sendTimer = setTimeout(() => { sendTimer = null; sendState(); }, wait);
  }

  function connect() {
    clearTimeout(retryTimer);
    full = false;
    const url = (location.protocol === 'https:' ? 'wss://' : 'ws://') + location.host + '/ws';
    try { ws = new WebSocket(url); } catch (e) { scheduleRetry(1500); return; }
    ws.binaryType = 'arraybuffer';
    ws.onopen = () => { connected = true; wasConnected = true; sendType(); sendState(); refresh(); };
    ws.onmessage = (ev) => {
      if (typeof ev.data !== 'string') return;
      let m; try { m = JSON.parse(ev.data); } catch (e) { return; }
      if (m.t === 'assign') { if (m.player !== player && navigator.vibrate && haptics) navigator.vibrate([60, 40, 60]); player = m.player; queuePos = 0; queueTotal = 0; }
      else if (m.t === 'queue') { player = 0; queuePos = m.pos | 0; queueTotal = m.total | 0; active = false; reason = ''; releaseAll(); }
      else if (m.t === 'status') { active = !!m.active; reason = m.reason || ''; }
      else if (m.t === 'full') { full = true; }
      refresh();
    };
    ws.onclose = () => {
      const wasFull = full;
      connected = false; active = false; reason = ''; queuePos = queueTotal = 0; player = 0;
      releaseAll();
      refresh();
      scheduleRetry(wasFull ? 3000 : 1000);
    };
    ws.onerror = () => {};
  }
  function scheduleRetry(ms) { clearTimeout(retryTimer); retryTimer = setTimeout(connect, ms); }

  setInterval(sendState, 100); // Heartbeat, hält die Verbindung wach
  document.addEventListener('visibilitychange', () => {
    if (!document.hidden && (!ws || ws.readyState > 1)) connect();
  });

  /* ---------- Eingabe ---------- */
  const keyEls = {};
  document.querySelectorAll('[data-b]').forEach((el) => { (keyEls[el.dataset.b] = keyEls[el.dataset.b] || []).push(el); });

  const pts = new Map();       // pointerId -> { x, y, stick }
  const stickOwner = new Map(); // stick-Element -> pointerId

  function setButtons(mask) {
    const changed = mask ^ input.buttons;
    if (!changed) return;
    for (const name in BTN) {
      const bit = 1 << BTN[name];
      if (changed & bit) (keyEls[name] || []).forEach((el) => el.classList.toggle('on', !!(mask & bit)));
    }
    if (haptics && navigator.vibrate && (mask & changed)) navigator.vibrate(8);
    input.buttons = mask;
    emit();
  }

  function dpadMask(el, x, y) {
    const r = el.getBoundingClientRect();
    const dx = x - (r.left + r.width / 2), dy = y - (r.top + r.height / 2);
    if (Math.hypot(dx, dy) < r.width * 0.1) return 0;
    const a = Math.atan2(dy, dx) * 180 / Math.PI; // 0 = rechts, 90 = unten
    let m = 0;
    if (a > -67.5 && a < 67.5) m |= 1 << BTN.RIGHT;
    if (a > 22.5 && a < 157.5) m |= 1 << BTN.DOWN;
    if (Math.abs(a) > 112.5) m |= 1 << BTN.LEFT;
    if (a > -157.5 && a < -22.5) m |= 1 << BTN.UP;
    return m;
  }

  function recompute() {
    let m = 0;
    for (const p of pts.values()) {
      if (p.stick) continue;
      const el = document.elementFromPoint(p.x, p.y);
      if (!el) continue;
      const dp = el.closest('.dpad');
      if (dp) { m |= dpadMask(dp, p.x, p.y); continue; }
      const k = el.closest('[data-b]');
      if (k) m |= 1 << BTN[k.dataset.b];
    }
    setButtons(m);
  }

  function moveStick(el, p) {
    const r = el.getBoundingClientRect();
    const travel = r.width * 0.3;
    let dx = p.x - (r.left + r.width / 2), dy = p.y - (r.top + r.height / 2);
    const d = Math.hypot(dx, dy);
    if (d > travel) { dx = dx / d * travel; dy = dy / d * travel; }
    el.firstElementChild.style.transform = 'translate(' + dx + 'px,' + dy + 'px)';
    el.classList.add('on');
    const nx = Math.round(dx / travel * 32767), ny = Math.round(-dy / travel * 32767);
    if (el.dataset.stick === 'l') { input.lx = nx; input.ly = ny; } else { input.rx = nx; input.ry = ny; }
    emit();
  }

  function releaseStick(el) {
    el.firstElementChild.style.transform = '';
    el.classList.remove('on');
    if (el.dataset.stick === 'l') { input.lx = 0; input.ly = 0; } else { input.rx = 0; input.ry = 0; }
    stickOwner.delete(el);
    emit();
  }

  function releaseAll() {
    for (const el of Array.from(stickOwner.keys())) releaseStick(el);
    pts.clear();
    setButtons(0);
    input.lx = input.ly = input.rx = input.ry = 0;
    emit();
  }

  let sheetOpen = false;

  document.addEventListener('pointerdown', (e) => {
    if (sheetOpen) return;
    if (queuePos > 0 && player === 0 && !e.target.closest('#typeBtn, #sheet, #rotate')) { e.preventDefault(); return; }
    if (e.target.closest('#typeBtn, #sheet, #rotate')) return;
    e.preventDefault();
    const p = { x: e.clientX, y: e.clientY, stick: null };
    const st = e.target.closest('.stick');
    if (st && !stickOwner.has(st)) {
      p.stick = st;
      stickOwner.set(st, e.pointerId);
      try { st.setPointerCapture(e.pointerId); } catch (err) { /* ignorieren */ }
    }
    pts.set(e.pointerId, p);
    if (p.stick) moveStick(p.stick, p); else recompute();
  }, { passive: false });

  document.addEventListener('pointermove', (e) => {
    const p = pts.get(e.pointerId);
    if (!p) return;
    e.preventDefault();
    p.x = e.clientX; p.y = e.clientY;
    if (p.stick) moveStick(p.stick, p); else recompute();
  }, { passive: false });

  function endPointer(e) {
    const p = pts.get(e.pointerId);
    if (!p) return;
    pts.delete(e.pointerId);
    if (p.stick) releaseStick(p.stick);
    recompute();
  }
  document.addEventListener('pointerup', endPointer);
  document.addEventListener('pointercancel', endPointer);
  window.addEventListener('blur', releaseAll);

  // Zoom-, Kontextmenü- und Auswahl-Gesten abschalten (iOS Safari)
  ['gesturestart', 'gesturechange', 'gestureend', 'contextmenu', 'dblclick'].forEach((n) =>
    document.addEventListener(n, (e) => e.preventDefault()));
  document.addEventListener('touchmove', (e) => { if (!e.target.closest('#sheet')) e.preventDefault(); }, { passive: false });

  /* ---------- Typ-Auswahl ---------- */
  const opts = $('#opts');
  TYPES.forEach((t, i) => {
    const b = document.createElement('button');
    b.type = 'button'; b.className = 'opt'; b.dataset.i = i;
    b.innerHTML = '<b></b><span></span>';
    b.firstChild.textContent = t.name; b.lastChild.textContent = t.desc;
    b.addEventListener('click', () => setType(i));
    opts.appendChild(b);
  });
  function markOpts() { opts.querySelectorAll('.opt').forEach((b) => b.classList.toggle('sel', +b.dataset.i === padType)); }
  function setType(i) {
    if (i === padType) return;
    releaseAll();
    padType = i; lsSet('pnx.type', String(i));
    sendType(); markOpts(); refresh();
  }
  function setSheet(open) {
    sheetOpen = open;
    $('#sheet').classList.toggle('open', open);
    if (open) { releaseAll(); markOpts(); }
  }
  function markHaptics() { $('#hapticBtn').textContent = haptics ? 'An' : 'Aus'; }
  $('#typeBtn').addEventListener('click', () => setSheet(true));
  $('#closeSheet').addEventListener('click', () => setSheet(false));
  $('#hapticBtn').addEventListener('click', () => { haptics = !haptics; lsSet('pnx.haptics', haptics ? '1' : '0'); markHaptics(); });
  $('#rotate').addEventListener('click', () => $('#rotate').classList.add('dismissed'));
  markHaptics();

  // Bildschirm wach halten, soweit der Browser es erlaubt (iOS/Android nur über HTTPS; hier best effort).
  try { if (navigator.wakeLock) navigator.wakeLock.request('screen').catch(() => {}); } catch (e) { /* ignorieren */ }

  refresh();
  connect();
})();
</script>
</body>
</html>
)PNXHTML";
static const size_t kIndexHtmlSize = 22310;
static_assert(sizeof(kIndexHtml) - 1 == kIndexHtmlSize, "HTML-Größe stimmt nicht");
