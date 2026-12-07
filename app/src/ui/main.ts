import './style.css';
import { h, bars } from './dom';
import { WebBleTransport, webBluetoothProblem } from '../protocomm/webble';
import { PairingError } from '../protocomm/sec1';
import { RecClient, DeviceError } from '../rec/client';
import { MockDevice, type MockScenario } from '../mock/mockDevice';
import { validateConfig } from '../rec/validate';
import { flasherCard } from './flasher';
import { BAUDS, PARITY_LABELS, type DeviceConfig, type DeviceStatus, type MeterInfo, type WifiNet } from '../rec/types';

const STEPS = ['Connect', 'Wi-Fi', 'Server', 'Meter', 'Send'];
const root = document.getElementById('app')!;
const params = new URLSearchParams(location.search);

interface State {
  step: number;
  client: RecClient | null;
  deviceName: string;
  fw: string;
  mock: boolean;
  nets: WifiNet[];
  meters: MeterInfo[];
  cfg: {
    ssid: string; psk: string; key: string; url: string; site: string; pin: string; pin2: string; lang: 'en' | 'id';
    meter: string; maddr: number; mbaud: number; mpar: number; limit_w: number; interval_s: number; tz_h: number;
  };
  suggestions: string[];
  notice: { kind: 'bad' | 'warn' | 'ok'; text: string } | null;
  finished: boolean;
}

const S: State = {
  step: 0, client: null, deviceName: '', fw: '', mock: false, nets: [], meters: [],
  cfg: {
    ssid: '', psk: '', key: '', url: '', site: '', pin: '', pin2: '', lang: 'en',
    meter: 'pzem', maddr: 248, mbaud: 9600, mpar: 0, limit_w: 4400, interval_s: 5,
    tz_h: Math.round((-new Date().getTimezoneOffset() / 60) * 4) / 4,
  },
  suggestions: [], notice: null, finished: false,
};

let epoch = 0;                         // bumped on every screen change, so a running poll loop knows to stop
const sleep = (ms: number) => new Promise((r) => setTimeout(r, ms));
const errText = (e: unknown) => (e instanceof Error ? e.message : String(e));

function go(step: number, notice: State['notice'] = null) {
  epoch++; S.step = step; S.notice = notice;
  render();
  window.scrollTo(0, 0);
}

function frame(...body: Node[]): void {
  root.replaceChildren(
    h('header', {}, h('h1', {}, '⚡ REC pairing'), S.mock ? h('span', { class: 'pill' }, 'simulated device') : null,
      S.deviceName ? h('span', { class: 'sub' }, S.deviceName) : null),
    h('div', { class: 'steps' }, ...STEPS.map((_, i) => h('i', { class: i < S.step ? 'done' : i === S.step ? 'now' : '' }))),
    ...body,
  );
}

const notice = () => (S.notice ? h('div', { class: `msg ${S.notice.kind}` }, S.notice.text) : null);
const field = (label: string, input: HTMLElement, hint?: string) => h('div', {}, h('label', {}, label), input, hint ? h('div', { class: 'hint' }, hint) : null);
function bind<T extends HTMLInputElement | HTMLSelectElement>(input: T, set: (v: string) => void): T {
  input.addEventListener('input', () => set(input.value));
  return input;
}

function lost(e: unknown) {
  S.client?.close(); S.client = null; S.deviceName = '';
  go(0, { kind: 'bad', text: `${errText(e)}. Pair again from the start.` });
}

// ------------------------------------------------------------------------------------------------ 1. connect
function parsePairing(text: string): { pop: string; name?: string } | null {
  const t = text.trim();
  if (/^\d{6}$/.test(t)) return { pop: t };
  try {
    const j = JSON.parse(t) as { pop?: unknown; name?: unknown };
    if (typeof j.pop === 'string' && /^\d{1,12}$/.test(j.pop)) return { pop: j.pop, name: typeof j.name === 'string' ? j.name : undefined };
  } catch { /* not JSON */ }
  return null;
}

function renderConnect() {
  const problem = webBluetoothProblem();
  let code = h('input', { class: 'code', inputmode: 'numeric', autocomplete: 'off', maxlength: 400, placeholder: '------', 'aria-label': 'Pairing code' });
  const status = h('div');
  const scenario = h('select', {}, ...([
    ['ok', 'Everything works'], ['wrong-wifi-password', 'Wrong Wi-Fi password the first time'],
    ['key-rejected', 'Server rejects the key the first time'], ['wifi-not-found', 'Wi-Fi network not found the first time'],
  ] as [MockScenario, string][]).map(([v, t]) => h('option', { value: v }, t)));

  const begin = async (open: (pop: string) => Promise<{ t: WebBleTransport | MockDevice; name: string }>, mock: boolean) => {
    const parsed = parsePairing(code.value);
    if (!parsed) { status.replaceChildren(h('div', { class: 'msg bad' }, 'Type the 6-digit pairing code that the device shows under its QR code.')); return; }
    status.replaceChildren(h('div', { class: 'msg' }, h('span', { class: 'spin' }), ' Connecting…'));
    try {
      const { t, name } = await open(parsed.pop);
      status.replaceChildren(h('div', { class: 'msg' }, h('span', { class: 'spin' }), ' Securing the link…'));
      S.client = await RecClient.open(t, parsed.pop);
      S.mock = mock;
      if (t instanceof WebBleTransport) t.onDisconnect = () => { if (!S.finished) lost(new Error('Bluetooth connection lost')); };
      const hello = await S.client.hello(navigator.userAgent.includes('Android') ? 'Android phone' : 'Web browser');
      S.deviceName = hello.name || name; S.fw = hello.fw;
      S.meters = await S.client.meters().catch(() => []);
      await loadSuggestions();
      go(1);
    } catch (e) {
      S.client?.close(); S.client = null;
      if (e instanceof DOMException && e.name === 'NotFoundError') { status.replaceChildren(); return; }   // chooser closed
      const wrong = e instanceof PairingError && e.kind === 'wrong-code';
      status.replaceChildren(h('div', { class: 'msg bad' }, wrong
        ? 'The pairing code is wrong. A new code appears every 5 minutes and every time the device restarts. Check the screen and try again.'
        : errText(e)));
    }
  };

  frame(
    h('div', { class: 'card' },
      h('h2', {}, 'Connect to the device'),
      h('p', { class: 'lead' }, 'Turn the device on in pairing mode. The screen shows a QR code and a 6-digit pairing code.'),
      problem ? h('div', { class: 'msg warn' }, problem) : null,
      notice(),
      field('Pairing code', code, 'You can also paste the text the QR code contains.'),
      h('button', { class: 'primary', disabled: !!problem, onclick: () => begin(async () => { const t = await WebBleTransport.pick(); return { t, name: t.name }; }, false) }, 'Find my device'),
      status,
    ),
    h('details', { class: 'card' },
      h('summary', {}, 'No device at hand? Try a simulated one'),
      h('p', { class: 'lead' }, 'Runs the same pairing steps against a fake device inside this page. Use the code 123456.'),
      field('Scenario', scenario),
      h('button', { onclick: () => { code.value = code.value || '123456'; void begin(async () => {
        const m = new MockDevice({ pop: '123456', scenario: scenario.value as MockScenario, latencyMs: 350 });
        return { t: m, name: m.name };
      }, true); } }, 'Start with the simulated device'),
    ),

    flasherCard(),
  );
  if (params.get('code')) code.value = params.get('code')!;
}

async function loadSuggestions() {
  try {
    const r = await fetch('/api/info', { cache: 'no-store' });
    if (!r.ok) return;
    const j = (await r.json()) as { urls?: string[] };
    S.suggestions = (j.urls ?? []).filter((u) => typeof u === 'string');
    if (!S.cfg.url && S.suggestions[0]) S.cfg.url = S.suggestions[0];
  } catch { /* not served by the test server */ }
}

// ------------------------------------------------------------------------------------------------ 2. Wi-Fi
function renderWifi() {
  const list = h('div');
  const ssid = bind(h('input', { value: S.cfg.ssid, placeholder: 'Network name', autocomplete: 'off', autocapitalize: 'none', spellcheck: 'false', maxlength: 32 }), (v) => { S.cfg.ssid = v; mark(); });
  const psk = bind(h('input', { type: 'password', value: S.cfg.psk, placeholder: 'Leave empty for an open network', autocomplete: 'off', maxlength: 63 }), (v) => { S.cfg.psk = v; });
  const show = h('input', { type: 'checkbox', style: 'width:auto;margin-right:8px' });
  show.addEventListener('change', () => { psk.type = show.checked ? 'text' : 'password'; });
  const scanBtn = h('button', {}, 'Scan for networks');
  const scanNote = h('div');
  const err = h('div');

  const mark = () => list.querySelectorAll('.net').forEach((b) => b.classList.toggle('sel', (b as HTMLElement).dataset.ssid === S.cfg.ssid));
  const draw = () => {
    list.replaceChildren(S.nets.length ? h('div', { class: 'nets' }, ...S.nets.map((n) => {
      const b = h('button', { class: 'net', 'data-ssid': n.ssid, onclick: () => { S.cfg.ssid = n.ssid; ssid.value = n.ssid; mark(); psk.focus(); } },
        h('span', { class: 'n' }, n.ssid || '(hidden)'), h('span', { class: 'bars' }, bars(n.rssi)), h('span', { class: 'r' }, n.enc ? '🔒' : 'open'));
      return b;
    })) : h('span'));
    mark();
  };
  const scan = async () => {
    const my = epoch;
    scanBtn.disabled = true; scanNote.replaceChildren(h('div', { class: 'msg' }, h('span', { class: 'spin' }), ' Scanning… the device is looking for 2.4 GHz networks.'));
    try {
      await S.client!.startScan();
      for (let i = 0; i < 20 && my === epoch; i++) {
        await sleep(1000);
        const r = await S.client!.scanResult();
        if (r.done) {
          S.nets = [...r.nets].sort((a, b) => b.rssi - a.rssi);
          scanNote.replaceChildren(S.nets.length ? h('span') : h('div', { class: 'msg warn' }, 'No networks found. Type the name below.'));
          draw(); scanBtn.disabled = false; return;
        }
      }
      if (my === epoch) { scanNote.replaceChildren(h('div', { class: 'msg warn' }, 'The scan took too long. Try again, or type the name.')); scanBtn.disabled = false; }
    } catch (e) { if (my === epoch) lost(e); }
  };
  scanBtn.addEventListener('click', () => void scan());

  frame(h('div', { class: 'card' },
    h('h2', {}, 'Wi-Fi'),
    h('p', { class: 'lead' }, 'Choose the network the device should use. It only supports 2.4 GHz.'),
    notice(), scanBtn, scanNote, list,
    field('Network name', ssid), field('Password', psk),
    h('label', { style: 'display:flex;align-items:center' }, show, 'Show password'),
    err,
    h('button', { class: 'primary', onclick: () => {
      if (!S.cfg.ssid) { err.replaceChildren(h('div', { class: 'msg bad' }, 'Choose or type the network name.')); return; }
      if (S.cfg.psk && S.cfg.psk.length < 8) { err.replaceChildren(h('div', { class: 'msg bad' }, 'A Wi-Fi password is 8 to 63 characters.')); return; }
      go(2);
    } }, 'Next'),
  ));
  draw();
  if (!S.nets.length) void scan();
}

// ------------------------------------------------------------------------------------------------ 3. server
function renderServer() {
  const c = S.cfg;
  const err = h('div');
  const url = bind(h('input', { value: c.url, placeholder: 'http://192.168.1.20:8787/v1', inputmode: 'url', autocapitalize: 'none', autocomplete: 'off', spellcheck: 'false', list: 'sugg', maxlength: 96 }), (v) => { c.url = v.trim(); });
  const key = bind(h('input', { value: c.key, placeholder: 'Device key from your server', autocapitalize: 'none', autocomplete: 'off', spellcheck: 'false', maxlength: 64 }), (v) => { c.key = v.trim(); });
  const site = bind(h('input', { value: c.site, placeholder: 'Optional, for example Rumah', maxlength: 32 }), (v) => { c.site = v; });
  const pin = bind(h('input', { value: c.pin, type: 'password', inputmode: 'numeric', placeholder: '6 digits, or leave empty', maxlength: 6, autocomplete: 'off' }), (v) => { c.pin = v; });
  const pin2 = bind(h('input', { value: c.pin2, type: 'password', inputmode: 'numeric', placeholder: 'Type it again', maxlength: 6, autocomplete: 'off' }), (v) => { c.pin2 = v; });
  const lang = h('select', {}, h('option', { value: 'en' }, 'English'), h('option', { value: 'id' }, 'Bahasa Indonesia'));
  lang.value = c.lang; lang.addEventListener('change', () => { c.lang = lang.value as 'en' | 'id'; });
  const num = (v: number, set: (n: number) => void, attrs = {}) => bind(h('input', { type: 'number', value: v, inputmode: 'decimal', ...attrs }), (s) => set(Number(s)));

  frame(h('div', { class: 'card' },
    h('h2', {}, 'Server'),
    h('p', { class: 'lead' }, 'Where the device sends its readings, and the key that proves it is yours.'),
    notice(),
    h('datalist', { id: 'sugg' }, ...S.suggestions.map((u) => h('option', { value: u }))),
    field('Server address', url, S.suggestions.length ? 'Suggested from this computer. The device must reach it over Wi-Fi.' : 'Include the path, for example http://192.168.1.20:8787/v1'),
    field('Device key', key, 'The test server accepts demo-key unless you set REC_KEYS.'),
    field('Site name', site),
    field('Display language', lang),
    h('details', {},
      h('summary', {}, 'Admin PIN, limits and time zone'),
      field('Admin PIN (protects the device Settings)', pin), field('Repeat the PIN', pin2),
      field('Power limit for the gauge (W)', num(c.limit_w, (n) => { c.limit_w = n; })),
      field('Upload every (seconds)', num(c.interval_s, (n) => { c.interval_s = n; })),
      field('Time zone (hours from UTC)', num(c.tz_h, (n) => { c.tz_h = n; }, { step: 0.25 }), 'Taken from this device. Jakarta is 7.'),
    ),
    err,
    h('div', { class: 'row' },
      h('button', { onclick: () => go(1) }, 'Back'),
      h('button', { class: 'primary', onclick: () => {
        const problems = validateConfig(toConfig());
        if (c.pin !== c.pin2) problems.push('The two PINs do not match.');
        if (problems.length) { err.replaceChildren(h('div', { class: 'msg bad' }, h('ul', {}, ...problems.map((p) => h('li', {}, p))))); return; }
        go(3);
      } }, 'Next'),
    ),
  ));
}

// ------------------------------------------------------------------------------------------------ 4. meter
function renderMeter() {
  const c = S.cfg;
  const list: MeterInfo[] = S.meters.length ? S.meters : [{ key: 'pzem', name: 'PZEM-004T v3', addr: 248, baud: 9600, par: 0 }];
  const sel = h('select', {}, ...list.map((m) => h('option', { value: m.key }, m.name)));
  sel.value = list.some((m) => m.key === c.meter) ? c.meter : list[0]!.key;
  const serial = h('div');
  const err = h('div');

  const drawSerial = () => {
    const m = list.find((x) => x.key === sel.value)!;
    if (m.key === 'pzem') {
      serial.replaceChildren(h('p', { class: 'lead' }, 'The PZEM-004T is read directly. No address or speed to set.'));
      return;
    }
    const addr = bind(h('input', { type: 'number', value: c.maddr, min: 1, max: 248, inputmode: 'numeric' }), (v) => { c.maddr = Number(v); });
    const baud = h('select', {}, ...BAUDS.map((b) => h('option', { value: b }, String(b))));
    baud.value = String(c.mbaud); baud.addEventListener('change', () => { c.mbaud = Number(baud.value); });
    const par = h('select', {}, ...PARITY_LABELS.map((t, i) => h('option', { value: i }, t)));
    par.value = String(c.mpar); par.addEventListener('change', () => { c.mpar = Number(par.value); });
    serial.replaceChildren(
      h('div', { class: 'msg warn' }, 'This meter is read over RS-485 Modbus. The register map comes from the manufacturer manual and has not been checked on a real meter yet. Compare the first readings with the meter display.'),
      h('div', { class: 'row' }, field('Modbus address', addr), field('Baud rate', baud)),
      field('Serial format', par),
      h('p', { class: 'hint' }, `Factory defaults for this meter: address ${m.addr}, ${m.baud} baud, ${PARITY_LABELS[m.par] ?? ''}. Match whatever is set on the meter itself.`),
    );
  };
  sel.addEventListener('change', () => {
    const m = list.find((x) => x.key === sel.value)!;
    c.meter = m.key; c.maddr = m.addr; c.mbaud = m.baud; c.mpar = m.par;     // start from the meter's factory settings
    drawSerial();
  });
  c.meter = sel.value;
  if (c.meter === 'pzem' || !list.some((m) => m.key === c.meter)) { const m = list.find((x) => x.key === sel.value)!; c.maddr = c.maddr || m.addr; }
  drawSerial();

  frame(h('div', { class: 'card' },
    h('h2', {}, 'Energy meter'),
    h('p', { class: 'lead' }, 'What the device reads its numbers from.'),
    notice(), field('Meter', sel), serial, err,
    h('div', { class: 'row' },
      h('button', { onclick: () => go(2) }, 'Back'),
      h('button', { class: 'primary', onclick: () => {
        const problems = validateConfig(toConfig());
        if (problems.length) { err.replaceChildren(h('div', { class: 'msg bad' }, h('ul', {}, ...problems.map((p) => h('li', {}, p))))); return; }
        go(4);
      } }, 'Next'),
    ),
  ));
}

function toConfig(): DeviceConfig {
  const c = S.cfg;
  const out: DeviceConfig = {
    ssid: c.ssid, psk: c.psk, key: c.key, url: c.url, site: c.site, pin: c.pin, lang: c.lang,
    limit_w: c.limit_w, interval_s: c.interval_s, tz_s: Math.round(c.tz_h * 3600), ts: Math.floor(Date.now() / 1000), meter: c.meter,
  };
  if (c.meter !== 'pzem') { out.maddr = c.maddr; out.mbaud = c.mbaud; out.mpar = c.mpar; }
  return out;
}

// ------------------------------------------------------------------------------------------------ 5. send
const CHECKS = ['Joining the Wi-Fi network', 'Getting an IP address', 'Reaching your server', 'Checking the device key'];

function renderSend() {
  const c = S.cfg;
  const stage = h('div');
  const meterName = (S.meters.find((m) => m.key === c.meter)?.name) ?? c.meter;
  frame(h('div', { class: 'card' },
    h('h2', {}, 'Check and send'),
    h('dl', {},
      h('dt', {}, 'Wi-Fi'), h('dd', {}, c.ssid), h('dt', {}, 'Server'), h('dd', {}, c.url),
      h('dt', {}, 'Site'), h('dd', {}, c.site || '–'), h('dt', {}, 'Meter'), h('dd', {}, meterName),
      h('dt', {}, 'Admin PIN'), h('dd', {}, c.pin ? 'set' : 'none'), h('dt', {}, 'Language'), h('dd', {}, c.lang === 'id' ? 'Bahasa Indonesia' : 'English')),
    notice(),
    stage,
  ));
  const start = h('div', {},
    h('button', { class: 'primary', onclick: () => void send(stage, false) }, 'Send to the device'),
    h('button', { onclick: () => go(3) }, 'Back'));
  stage.replaceChildren(start);
  if (S.notice?.kind === 'bad') return;
}

const checklist = (s: DeviceStatus | null, failAt = -1) => h('ul', { class: 'prog' }, ...CHECKS.map((t, i) => {
  const done = s?.state === 'online' || (s ? i < (failAt >= 0 ? failAt : s.step) : false);
  const now = !done && s?.state === 'joining' && i === s.step;
  const fail = i === failAt;
  return h('li', { class: fail ? 'fail' : done ? 'ok' : now ? 'now' : '' },
    h('span', { class: 'ic' }, fail ? '✕' : done ? '✓' : now ? '' : '·'), now ? h('span', { class: 'spin' }) : null, t);
}));

async function send(stage: HTMLElement, isRetry: boolean) {
  const my = epoch;
  const cfg = toConfig();
  const problems = validateConfig(cfg);
  if (problems.length) { stage.replaceChildren(h('div', { class: 'msg bad' }, problems.join(' '))); return; }
  stage.replaceChildren(h('div', { class: 'msg' }, h('span', { class: 'spin' }), ' Sending…'));
  try {
    if (isRetry) await S.client!.retry(); else await S.client!.set(cfg);
  } catch (e) {
    if (e instanceof DeviceError) { stage.replaceChildren(h('div', { class: 'msg bad' }, `The device refused the settings: ${e.message}`), h('button', { onclick: () => go(3) }, 'Back')); return; }
    if (my === epoch) lost(e); return;
  }
  let last: DeviceStatus | null = null;
  const t0 = Date.now();
  while (my === epoch && Date.now() - t0 < 90_000) {
    let s: DeviceStatus;
    try { s = await S.client!.status(); } catch (e) { if (my === epoch) lost(e); return; }
    last = s;
    if (s.state === 'online') { done(stage, s); return; }
    if (s.state === 'wifi_fail' || s.state === 'key_fail') { failed(stage, s); return; }
    stage.replaceChildren(checklist(s));
    await sleep(1000);
  }
  if (my === epoch) stage.replaceChildren(checklist(last, last?.step ?? 0),
    h('div', { class: 'msg warn' }, 'The device is taking too long. It may still be trying.'), h('button', { onclick: () => void send(stage, true) }, 'Try again'), h('button', { onclick: () => go(1) }, 'Change Wi-Fi'));
}

function failed(stage: HTMLElement, s: DeviceStatus) {
  const wifi = s.state === 'wifi_fail';
  const detail = wifi
    ? `${s.err || 'Could not join the network'}${s.code ? ` (${s.code})` : ''}. Check the password, and that the network is 2.4 GHz.`
    : s.http === 401 || s.http === 403
      ? 'The server answered, but it does not accept this device key.'
      : `The server did not answer${s.http ? ` (HTTP ${s.http})` : ''}. Check the address, that the server is running, and that the device and the server are on the same network.`;
  stage.replaceChildren(checklist(s, wifi ? 0 : 3), h('div', { class: 'msg bad' }, detail),
    h('button', { onclick: () => go(wifi ? 1 : 2) }, wifi ? 'Change Wi-Fi settings' : 'Change server settings'),
    h('button', { class: 'link', onclick: () => void send(stage, true) }, 'Try again with the same settings'));
}

function done(stage: HTMLElement, s: DeviceStatus) {
  stage.replaceChildren(checklist(s),
    h('div', { class: 'msg ok' }, `Online at ${s.ip || 'the network'}${s.rssi ? ` (${s.rssi} dBm)` : ''}. The server accepted the key.`),
    h('button', { class: 'primary', onclick: async () => {
      try { await S.client!.commit(); } catch (e) { /* the device restarts and may drop the link before answering */ void e; }
      S.finished = true; epoch++; S.client?.close(); renderFinished();
    } }, 'Save and finish'));
}

function renderFinished() {
  S.step = 5;
  frame(h('div', { class: 'card big' },
    h('div', { class: 'tick' }, '✓'), h('h2', {}, 'The device is set up'),
    h('p', { class: 'lead' }, 'It saved the settings and is restarting into monitoring mode. Bluetooth turns off. It will start sending readings within a few seconds.'),
    h('a', { href: `${location.origin}/`, style: 'color:var(--info)' }, location.protocol.startsWith('http') && !S.mock ? 'Open the server dashboard' : ''),
    h('button', { onclick: () => { Object.assign(S, { step: 0, finished: false, client: null, mock: false, deviceName: '', nets: [] }); render(); } }, 'Pair another device')));
}

function render() {
  switch (S.step) {
    case 0: return renderConnect();
    case 1: return renderWifi();
    case 2: return renderServer();
    case 3: return renderMeter();
    case 4: return renderSend();
  }
}

render();
