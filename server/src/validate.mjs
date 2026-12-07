// Reading validation. The device sends numbers only; anything else is rejected, not coerced.
const num = (x) => typeof x === 'number' && Number.isFinite(x);

export function validateReading(r) {
  if (!r || typeof r !== 'object' || Array.isArray(r)) return 'reading must be an object';
  if (typeof r.id !== 'string' || !/^[A-Za-z0-9_.-]{1,32}$/.test(r.id)) return 'bad id';
  if (!Number.isInteger(r.ts) || r.ts < 0) return 'bad ts';
  for (const k of ['v', 'i', 'p', 'e_wh', 'f', 'pf']) if (!num(r[k])) return `bad ${k}`;
  if (r.v < 0 || r.v > 1e5) return 'v out of range';
  if (r.f < 0 || r.f > 1000) return 'f out of range';
  if (r.e_wh < 0) return 'e_wh out of range';
  if (r.fw !== undefined && (typeof r.fw !== 'string' || r.fw.length > 24)) return 'bad fw';
  if (r.rssi !== undefined && !num(r.rssi)) return 'bad rssi';
  return null;
}

export function clean(r) {
  return {
    id: r.id, ts: r.ts, v: r.v, i: r.i, p: r.p, e_wh: r.e_wh, f: r.f, pf: r.pf,
    fw: r.fw ?? '', rssi: r.rssi ?? 0,
  };
}
