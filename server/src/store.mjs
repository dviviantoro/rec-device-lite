// In-memory store with an append-only NDJSON log, so a restart keeps the history.
import fs from 'node:fs';
import path from 'node:path';

const PER_DEVICE_MAX = 5000;

export class Store {
  constructor(dataDir) {
    this.devices = new Map();   // id -> { id, fw, rssi, lastSeen, helloAt, readings: [], seen: Set }
    this.file = null;
    if (dataDir) {
      fs.mkdirSync(dataDir, { recursive: true });
      this.file = path.join(dataDir, 'readings.ndjson');
      this.#load();
    }
  }

  #device(id) {
    let d = this.devices.get(id);
    if (!d) {
      d = { id, fw: '', rssi: 0, lastSeen: 0, helloAt: 0, readings: [], seen: new Set() };
      this.devices.set(id, d);
    }
    return d;
  }

  #load() {
    if (!fs.existsSync(this.file)) return;
    for (const line of fs.readFileSync(this.file, 'utf8').split('\n')) {
      if (!line.trim()) continue;
      try { this.#add(JSON.parse(line), false); } catch { /* skip a torn last line */ }
    }
  }

  #add(r, persist) {
    const d = this.#device(r.id);
    // The device resends a batch if it did not see our answer. A sample with a real timestamp is stored once.
    const key = r.ts > 0 ? r.ts : null;
    if (key !== null) {
      if (d.seen.has(key)) return false;
      d.seen.add(key);
    }
    d.readings.push(r);
    if (d.readings.length > PER_DEVICE_MAX) {
      const old = d.readings.shift();
      if (old.ts > 0) d.seen.delete(old.ts);
    }
    if (r.fw) d.fw = r.fw;
    if (r.rssi) d.rssi = r.rssi;
    d.lastSeen = Math.max(d.lastSeen, r.ts > 0 ? r.ts * 1000 : Date.now());
    if (persist && this.file) fs.appendFileSync(this.file, JSON.stringify(r) + '\n');
    return true;
  }

  hello(id, fw) {
    const d = this.#device(id);
    d.fw = fw || d.fw;
    d.helloAt = Date.now();
    d.lastSeen = Math.max(d.lastSeen, d.helloAt);
  }

  addMany(list) {
    let added = 0;
    for (const r of list) if (this.#add(r, true)) added++;
    return added;
  }

  list() {
    return [...this.devices.values()].map((d) => ({
      id: d.id, fw: d.fw, rssi: d.rssi, lastSeen: d.lastSeen, helloAt: d.helloAt,
      count: d.readings.length, latest: d.readings.length ? d.readings[d.readings.length - 1] : null,
    }));
  }

  readings(id, limit) {
    const d = this.devices.get(id);
    return d ? d.readings.slice(-limit) : [];
  }
}
