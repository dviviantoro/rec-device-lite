// REC test server. Run: node src/server.mjs   (see server/README.md)
import http from 'node:http';
import https from 'node:https';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import crypto from 'node:crypto';
import { fileURLToPath } from 'node:url';
import { Store } from './store.mjs';
import { validateReading, clean } from './validate.mjs';
import { DASHBOARD_HTML } from './dashboard.mjs';

const MAX_BODY = 256 * 1024;
const MAX_BATCH = 200;
const MIME = {
  '.html': 'text/html; charset=utf-8', '.js': 'text/javascript; charset=utf-8', '.css': 'text/css; charset=utf-8',
  '.svg': 'image/svg+xml', '.json': 'application/json', '.png': 'image/png', '.ico': 'image/x-icon', '.map': 'application/json',
};

function safeEqual(a, b) {
  const ha = crypto.createHash('sha256').update(a).digest();
  const hb = crypto.createHash('sha256').update(b).digest();
  return crypto.timingSafeEqual(ha, hb);
}

function lanAddresses() {
  const out = [];
  for (const list of Object.values(os.networkInterfaces()))
    for (const i of list ?? []) if (i.family === 'IPv4' && !i.internal) out.push(i.address);
  return out;
}

export function createServer(opts = {}) {
  const keys = opts.keys ?? ['demo-key'];
  const store = opts.store ?? new Store(opts.dataDir);
  const appDir = opts.appDir ?? null;
  const log = opts.log ?? (() => {});
  const tls = opts.tls ?? null;
  let port = opts.port ?? 8787;

  const send = (res, code, body, type = 'application/json') => {
    const data = typeof body === 'string' || Buffer.isBuffer(body) ? body : JSON.stringify(body);
    res.writeHead(code, { 'Content-Type': type, 'Cache-Control': 'no-store', 'Content-Length': Buffer.byteLength(data), ...(code === 413 ? { Connection: 'close' } : {}) });
    res.end(data);
  };

  const authed = (req) => {
    const h = req.headers.authorization ?? '';
    const m = /^Bearer (.+)$/.exec(h);
    return !!m && keys.some((k) => safeEqual(k, m[1]));
  };

  const readBody = (req) => new Promise((resolve, reject) => {
    const chunks = []; let n = 0, over = false;
    req.on('data', (c) => {
      n += c.length;
      if (n > 4 * MAX_BODY) { req.destroy(); return; }       // a client that keeps sending is cut off
      if (n > MAX_BODY) { over = true; return; }              // drain, so the 413 reaches a client that is still uploading
      chunks.push(c);
    });
    req.on('end', () => (over ? reject(Object.assign(new Error('too large'), { code: 413 })) : resolve(Buffer.concat(chunks).toString('utf8'))));
    req.on('error', reject);
  });

  async function handleDevice(req, res, route) {
    if (req.method !== 'POST') return send(res, 405, { error: 'POST only' });
    if (!authed(req)) { log('401', route, req.socket.remoteAddress); return send(res, 401, { error: 'bad device key' }); }
    let body;
    try { body = JSON.parse(await readBody(req)); }
    catch (e) { return send(res, e.code === 413 ? 413 : 400, { error: e.code === 413 ? 'body too large' : 'invalid JSON' }); }

    if (route === 'hello') {
      if (!body || typeof body.id !== 'string' || !/^[A-Za-z0-9_.-]{1,32}$/.test(body.id)) return send(res, 400, { error: 'bad id' });
      store.hello(body.id, typeof body.fw === 'string' ? body.fw.slice(0, 24) : '');
      log('hello', body.id);
      return send(res, 200, { time: Math.floor(Date.now() / 1000) });
    }
    // readings: one object or an array
    const list = Array.isArray(body) ? body : [body];
    if (list.length === 0 || list.length > MAX_BATCH) return send(res, 400, { error: `send 1 to ${MAX_BATCH} readings` });
    for (let i = 0; i < list.length; i++) {
      const bad = validateReading(list[i]);
      if (bad) return send(res, 400, { error: `reading ${i}: ${bad}` });   // all or nothing, so the device keeps and resends the batch
    }
    const added = store.addMany(list.map(clean));
    log('readings', list[0].id, `${list.length} (${added} new)`);
    return send(res, 200, { ok: true, received: list.length, stored: added });
  }

  function serveApp(req, res, rel) {
    if (!appDir || !fs.existsSync(appDir)) return send(res, 404, 'The web app is not built. Run: npm --prefix ../app run build', 'text/plain');
    let p;
    try { p = decodeURIComponent(rel); } catch { return send(res, 400, 'bad path', 'text/plain'); }
    p = p.replace(/^\/+/, '');
    if (p === '' || p.endsWith('/')) p += 'index.html';
    const root = path.resolve(appDir);
    const full = path.resolve(root, p);
    if (!full.startsWith(root + path.sep)) return send(res, 403, 'forbidden', 'text/plain');
    fs.readFile(full, (err, data) => {
      if (err) return send(res, 404, 'not found', 'text/plain');
      send(res, 200, data, MIME[path.extname(full)] ?? 'application/octet-stream');
    });
  }

  const handler = async (req, res) => {
    try {
      const url = new URL(req.url ?? '/', 'http://x');
      const p = url.pathname;
      if (p === '/v1/hello') return await handleDevice(req, res, 'hello');
      if (p === '/v1/readings') return await handleDevice(req, res, 'readings');
      if (req.method !== 'GET') return send(res, 405, { error: 'method not allowed' });
      if (p === '/' || p === '/index.html') return send(res, 200, DASHBOARD_HTML, 'text/html; charset=utf-8');
      if (p === '/api/devices') return send(res, 200, { devices: store.list(), now: Date.now() });
      if (p === '/api/readings') {
        const id = url.searchParams.get('id') ?? '';
        const limit = Math.min(Math.max(parseInt(url.searchParams.get('limit') ?? '120', 10) || 120, 1), 5000);
        return send(res, 200, { id, readings: store.readings(id, limit) });
      }
      if (p === '/api/info') return send(res, 200, { lan: lanAddresses(), port, https: !!tls, urls: lanAddresses().map((a) => `${tls ? 'https' : 'http'}://${a}:${port}/v1`) });
      if (p === '/app') { res.writeHead(302, { Location: '/app/' }); return res.end(); }
      if (p.startsWith('/app/')) return serveApp(req, res, p.slice(5));
      return send(res, 404, { error: 'not found' });
    } catch (e) {
      log('error', e?.message ?? e);
      if (!res.headersSent) send(res, 500, { error: 'server error' });
    }
  };

  const server = tls ? https.createServer(tls, handler) : http.createServer(handler);
  return {
    server, store,
    listen(p = port, host = opts.host ?? '0.0.0.0') {
      return new Promise((resolve) => server.listen(p, host, () => { port = server.address().port; resolve(port); }));
    },
    close() { return new Promise((resolve) => { server.close(() => resolve()); server.closeAllConnections?.(); }); },
  };
}

// ---- command line
if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  const here = path.dirname(fileURLToPath(import.meta.url));
  const keys = (process.env.REC_KEYS ?? 'demo-key').split(',').map((s) => s.trim()).filter(Boolean);
  const port = parseInt(process.env.PORT ?? '8787', 10);
  let tls = null;
  const keyFile = process.env.HTTPS_KEY ?? path.join(here, '..', 'certs', 'server.key');
  const crtFile = process.env.HTTPS_CERT ?? path.join(here, '..', 'certs', 'server.crt');
  if (process.env.HTTPS === '1') {
    if (!fs.existsSync(keyFile) || !fs.existsSync(crtFile)) { console.error('HTTPS=1 but no certificate. Run: npm run cert'); process.exit(1); }
    tls = { key: fs.readFileSync(keyFile), cert: fs.readFileSync(crtFile) };
  }
  const app = createServer({
    keys, port, tls,
    dataDir: process.env.DATA_DIR ?? path.join(here, '..', 'data'),
    appDir: process.env.APP_DIR ?? path.join(here, '..', '..', 'app', 'dist'),
    log: (...a) => console.log(new Date().toISOString().slice(11, 19), ...a),
  });
  await app.listen(port);
  const scheme = tls ? 'https' : 'http';
  console.log(`REC test server on ${scheme}://localhost:${port}   (dashboard: /, web app: /app/)`);
  console.log(`Device keys accepted: ${keys.length === 1 && keys[0] === 'demo-key' ? 'demo-key (default, set REC_KEYS to change)' : keys.length + ' key(s) from REC_KEYS'}`);
  for (const a of lanAddresses()) console.log(`  server URL for the device: ${scheme}://${a}:${port}/v1`);
}
