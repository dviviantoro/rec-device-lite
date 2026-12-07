import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { createServer } from '../src/server.mjs';

const sample = (over = {}) => ({ id: 'REC-A1B2', ts: 1764200000, v: 229.8, i: 5.431, p: 1203.4, e_wh: 142600, f: 50.0, pf: 0.97, fw: '0.1.0', rssi: -58, ...over });

async function withServer(opts, fn) {
  const s = createServer({ keys: ['good-key', 'other-key'], ...opts });
  const port = await s.listen(0, '127.0.0.1');
  const base = `http://127.0.0.1:${port}`;
  const post = (p, body, key = 'good-key', raw = false) => fetch(base + p, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json', ...(key ? { Authorization: `Bearer ${key}` } : {}) },
    body: raw ? body : JSON.stringify(body),
  });
  try { await fn({ s, base, post }); } finally { await s.close(); }
}

test('hello accepts a good key and returns the time', () => withServer({}, async ({ post }) => {
  const r = await post('/v1/hello', { id: 'REC-A1B2', fw: '0.1.0' });
  assert.equal(r.status, 200);
  const t = (await r.json()).time;
  assert.ok(Math.abs(t - Date.now() / 1000) < 5);
}));

test('a wrong or missing key gets 401 on both endpoints', () => withServer({}, async ({ post }) => {
  for (const key of ['nope', '', null]) {
    assert.equal((await post('/v1/hello', { id: 'X' }, key)).status, 401);
    assert.equal((await post('/v1/readings', sample(), key)).status, 401);
  }
}));

test('a second configured key works', () => withServer({}, async ({ post }) => {
  assert.equal((await post('/v1/hello', { id: 'REC-A1B2' }, 'other-key')).status, 200);
}));

test('one reading and a batch are stored; a resent batch is not duplicated', () => withServer({}, async ({ post, base }) => {
  assert.equal((await post('/v1/readings', sample())).status, 200);
  const batch = [sample({ ts: 1764200005 }), sample({ ts: 1764200010 }), sample({ ts: 1764200000 })];
  const r = await post('/v1/readings', batch);
  assert.deepEqual(await r.json(), { ok: true, received: 3, stored: 2 });
  await post('/v1/readings', batch);                                   // the device did not see our answer and resends
  const got = await (await fetch(base + '/api/readings?id=REC-A1B2')).json();
  assert.equal(got.readings.length, 3);
  const devs = await (await fetch(base + '/api/devices')).json();
  assert.equal(devs.devices[0].count, 3);
  assert.equal(devs.devices[0].latest.e_wh, 142600);
}));

test('energy above 32 bits is kept exactly', () => withServer({}, async ({ post, base }) => {
  await post('/v1/readings', sample({ e_wh: 9876543210 }));
  const got = await (await fetch(base + '/api/readings?id=REC-A1B2')).json();
  assert.equal(got.readings[0].e_wh, 9876543210);
}));

test('a bad reading rejects the whole batch (the device keeps it and resends)', () => withServer({}, async ({ post, base }) => {
  const r = await post('/v1/readings', [sample({ ts: 1 + 1764200000 }), sample({ v: 'x' })]);
  assert.equal(r.status, 400);
  assert.match((await r.json()).error, /reading 1: bad v/);
  const devs = await (await fetch(base + '/api/devices')).json();
  assert.equal(devs.devices.length, 0);
}));

test('validation: ids, ranges, types and sizes', () => withServer({}, async ({ post }) => {
  for (const bad of [sample({ id: '../x' }), sample({ id: '' }), sample({ ts: -1 }), sample({ ts: 1.5 }), sample({ v: 2e6 }),
    sample({ f: -1 }), sample({ e_wh: -5 }), sample({ pf: null }), sample({ fw: 5 }), 5, 'text', null]) {
    assert.equal((await post('/v1/readings', bad)).status, 400, JSON.stringify(bad));
  }
  assert.equal((await post('/v1/readings', [])).status, 400);
  assert.equal((await post('/v1/readings', Array.from({ length: 201 }, (_, i) => sample({ ts: 10 + i })))).status, 400);
  assert.equal((await post('/v1/readings', '{not json', 'good-key', true)).status, 400);
  assert.equal((await post('/v1/readings', 'x'.repeat(300 * 1024), 'good-key', true)).status, 413);
}));

test('readings with ts 0 (device clock not set) are all stored', () => withServer({}, async ({ post, base }) => {
  await post('/v1/readings', sample({ ts: 0 }));
  await post('/v1/readings', sample({ ts: 0 }));
  const got = await (await fetch(base + '/api/readings?id=REC-A1B2')).json();
  assert.equal(got.readings.length, 2);
}));

test('GET on a device endpoint is 405 and unknown paths are 404', () => withServer({}, async ({ base }) => {
  assert.equal((await fetch(base + '/v1/readings')).status, 405);
  assert.equal((await fetch(base + '/nothing')).status, 404);
  assert.equal((await fetch(base + '/')).status, 200);
}));

test('history survives a restart', async () => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'rec-srv-'));
  await withServer({ dataDir: dir }, async ({ post }) => { await post('/v1/readings', [sample(), sample({ ts: 1764200005 })]); });
  await withServer({ dataDir: dir }, async ({ base }) => {
    const got = await (await fetch(base + '/api/readings?id=REC-A1B2')).json();
    assert.equal(got.readings.length, 2);
  });
  fs.rmSync(dir, { recursive: true });
});

test('the web app is served from appDir and cannot escape it', async () => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'rec-app-'));
  fs.writeFileSync(path.join(dir, 'index.html'), '<h1>app</h1>');
  fs.mkdirSync(path.join(dir, 'assets'));
  fs.writeFileSync(path.join(dir, 'assets', 'a.js'), 'x');
  await withServer({ appDir: dir }, async ({ base }) => {
    const r = await fetch(base + '/app/');
    assert.equal(r.status, 200);
    assert.match(await r.text(), /<h1>app<\/h1>/);
    assert.match((await fetch(base + '/app/assets/a.js')).headers.get('content-type'), /javascript/);
    assert.equal((await fetch(base + '/app/missing.js')).status, 404);
    const esc = await fetch(base + '/app/%2e%2e/%2e%2e/package.json');
    assert.ok([403, 404].includes(esc.status), `status ${esc.status}`);
  });
  fs.rmSync(dir, { recursive: true });
});
