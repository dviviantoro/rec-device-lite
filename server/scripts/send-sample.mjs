// Acts like a device: hello, then one reading every few seconds. Usage: node scripts/send-sample.mjs [url] [key] [id]
const url = (process.argv[2] ?? 'http://localhost:8787/v1').replace(/\/$/, '');
const key = process.argv[3] ?? 'demo-key';
const id = process.argv[4] ?? 'REC-TEST';
const headers = { 'Content-Type': 'application/json', Authorization: `Bearer ${key}` };

const hello = await fetch(`${url}/hello`, { method: 'POST', headers, body: JSON.stringify({ id, fw: 'sample' }) });
if (!hello.ok) { console.error(`hello refused: HTTP ${hello.status} (wrong key?)`); process.exit(1); }
console.log('hello ok, server time', (await hello.json()).time);

let e = 142600, n = 0;
for (;;) {
  const p = 1200 + 300 * Math.sin(n / 6) + Math.random() * 40;
  e += p * 5 / 3600;
  const r = { id, ts: Math.floor(Date.now() / 1000), v: 229 + Math.random() * 2, i: p / 230, p, e_wh: Math.round(e), f: 50 + (Math.random() - 0.5) * 0.1, pf: 0.96, fw: 'sample', rssi: -58 };
  const res = await fetch(`${url}/readings`, { method: 'POST', headers, body: JSON.stringify(r) });
  console.log(`reading ${n++}: HTTP ${res.status}  P=${p.toFixed(0)} W`);
  await new Promise((ok) => setTimeout(ok, 5000));
}
