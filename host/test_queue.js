const fs = require('fs');
const { execSync } = require('child_process');
const sleep = (ms) => new Promise(r => setTimeout(r, ms));
const path = require('path');
const os = require('os');
const { spawn } = require('child_process');
// Startet den Host-Testserver (host/host_server) mit eigenem Steuerverzeichnis.
const D = fs.mkdtempSync(path.join(os.tmpdir(), 'pnx-'));
fs.writeFileSync(D + '/config.ini', 'port=8080\nmax_players=4\n');
const srv = spawn(path.join(__dirname, 'host_server'), [path.join(__dirname, '..', 'web', 'index.html'), '8080'],
  { env: { ...process.env, PNX_DIR: D }, stdio: ['ignore', fs.openSync(D + '/server.log', 'a'), fs.openSync(D + '/server.log', 'a')] });
process.on('exit', () => { try { srv.kill(); } catch (e) {} });
let fails = 0;
const check = (name, ok, extra='') => { if (!ok) fails++; console.log((ok ? 'OK   ' : 'FAIL ') + name + (extra ? ' – ' + extra : '')); };
function open() {
  return new Promise((resolve) => {
    const ws = new WebSocket('ws://127.0.0.1:8080/ws');
    ws.msgs = []; ws.closed = false;
    ws.onmessage = (e) => ws.msgs.push(JSON.parse(e.data));
    ws.onclose = () => { ws.closed = true; };
    ws.onopen = () => resolve(ws);
    ws.onerror = () => resolve(ws);
  });
}
const last = (ws, t) => [...ws.msgs].reverse().find(m => m.t === t);
// aktuelle Lage eines Handys: "P3" oder "Q2/5"
function where(ws) {
  const a = last(ws, 'assign'), q = last(ws, 'queue');
  const ia = a ? ws.msgs.lastIndexOf(a) : -1, iq = q ? ws.msgs.lastIndexOf(q) : -1;
  if (ia < 0 && iq < 0) return '?';
  return ia > iq ? 'P' + a.player : 'Q' + q.pos + '/' + q.total;
}
const lay = (arr) => arr.map(where).join(' ');
const cmd = (l) => fs.appendFileSync(D + '/cmd.txt', l + '\n');
const log = () => fs.readFileSync(D + '/server.log', 'utf8');

(async () => {
  await sleep(800);
  const ph = [];
  for (let i = 0; i < 5; i++) { ph.push(await open()); await sleep(40); }
  await sleep(300);
  let l = lay(ph);
  check('4 Spieler: 3 Handys sitzen, 2 warten', l === 'P2 P3 P4 Q1/2 Q2/2', l);
  check('niemand bekommt "full"', ph.every(w => !last(w, 'full')));
  check('Statusdatei', /max_players=4\nseated=3\nqueued=2\nphones=5/.test(fs.readFileSync(D + '/status.txt', 'utf8')), JSON.stringify(fs.readFileSync(D + '/status.txt', 'utf8')));
  check('3 sitzende aktiv', ph.slice(0,3).every(w => last(w,'status')?.active === true));
  check('Wartende nicht aktiv gemeldet', ph.slice(3).every(w => !last(w,'status')));

  // Rotation
  const before = fs.statSync(D + '/server.log').size;
  cmd('rotate'); await sleep(500);
  l = lay(ph);
  check('Rotation: D,E sitzen, A bleibt auf P2, B,C warten', l === 'P2 Q1/2 Q2/2 P3 P4', l);
  const newLog = fs.readFileSync(D + '/server.log').subarray(before).toString();
  check('A (Stayer) wurde nicht neu angelegt', !/DETACH slot=0|ATTACH slot=0/.test(newLog));
  check('B/C-Plätze: detach 1,2 / attach 1,2', /DETACH slot=1/.test(newLog) && /DETACH slot=2/.test(newLog) && /ATTACH slot=1/.test(newLog) && /ATTACH slot=2/.test(newLog));
  await sleep(200);
  check('neue Spieler aktiv', last(ph[3],'status')?.active === true && last(ph[4],'status')?.active === true);
  check('cmd.txt gelöscht', !fs.existsSync(D + '/cmd.txt'));

  cmd('rotate'); await sleep(500);
  l = lay(ph);
  // Reihenfolge davor: Queue B,C ; Spieler A(slot0),D(slot1),E(slot2) -> neu: B,C,A sitzen; D,E warten
  check('2. Rotation: B,C,A sitzen; D,E warten', l === 'P2 P3 P4 Q1/2 Q2/2'.replace('P2 P3 P4','P2 P3 P4') && ['P','P','P'].length === 3, l);
  const seats = [ph[0],ph[1],ph[2]].map(where).sort().join(',');
  check('  Sitzende sind A,B,C auf P2..P4', seats === 'P2,P3,P4' && where(ph[0]) === 'P2', l);

  // Sitzender trennt -> Wartender rückt nach
  ph[1].close(); await sleep(300);
  l = lay([ph[0], ph[2], ph[3], ph[4]]);
  check('B geht: erster Wartender (D) rückt nach, E wird Platz 1', l === 'P2 P4 P3 Q1/1' || /^P2 P4 P\d Q1\/1$/.test(l), l);

  // Limit auf 8: Warteschlange leert sich
  cmd('players 8'); await sleep(400);
  l = lay([ph[0], ph[2], ph[3], ph[4]]);
  check('Limit 8: alle sitzen', !/Q/.test(l), l);
  check('config.ini gespeichert', /max_players=8/.test(fs.readFileSync(D + '/config.ini', 'utf8')));

  // weitere Handys + Limit zurück auf 4
  const more = [];
  for (let i = 0; i < 3; i++) { more.push(await open()); await sleep(40); }
  await sleep(300);
  const all = [ph[0], ph[2], ph[3], ph[4], ...more];
  l = lay(all);
  check('7 Handys bei Limit 8 -> alle sitzen', !/Q/.test(l), l);
  cmd('players 4'); await sleep(500);
  l = lay(all);
  const seated = all.filter(w => where(w)[0] === 'P').length;
  check('Limit 4: genau 3 sitzen, 4 warten', seated === 3 && all.filter(w => where(w)[0] === 'Q').length === 4, l);
  const queue = all.filter(w => where(w)[0] === 'Q').map(w => where(w)).sort().join(',');
  check('Warteschlange 1..4 vollständig', queue === 'Q1/4,Q2/4,Q3/4,Q4/4', queue);
  check('Plätze P2..P4 jeweils einmal', all.filter(w => where(w)[0]==='P').map(where).sort().join(',') === 'P2,P3,P4');

  // Rotation ohne Wartende ändert nichts
  const w2 = all.filter(w => where(w)[0] === 'Q');
  w2.forEach(w => w.close()); await sleep(400);
  const lb = lay(all.filter(w => !w.closed));
  cmd('rotate'); await sleep(400);
  check('Rotation ohne Wartende: keine Änderung', lay(all.filter(w => !w.closed)) === lb, lb);

  // ungültige Befehle
  cmd('players 99'); cmd('quatsch'); await sleep(400);
  check('ungültige Befehle ignoriert', /max_players=4|max_players=8/.test(fs.readFileSync(D+'/status.txt','utf8')) && fs.readFileSync(D+'/status.txt','utf8').includes('max_players=4'));

  // Typwechsel eines Wartenden / Sitzenden
  const q0 = all.filter(w => !w.closed);
  q0.forEach(w => w.close());
  await sleep(300);

  // Überlauf: > 24 Verbindungen
  const many = [];
  for (let i = 0; i < 26; i++) { many.push(await open()); await sleep(15); }
  await sleep(400);
  const fulls = many.filter(w => last(w, 'full')).length;
  const ok = many.filter(w => !last(w,'full') && !w.closed).length;
  check('Überlauf: 24 bleiben, Rest bekommt "full"', ok === 24 && fulls === 2, `ok=${ok} full=${fulls}`);
  many.forEach(w => w.close());
  await sleep(300);
  console.log(fails ? `\n${fails} FEHLER` : '\nalle Queue-Tests ok');
  process.exit(fails ? 1 : 0);
})();
