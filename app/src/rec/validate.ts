import type { DeviceConfig } from './types';
import { BAUDS } from './types';

// Limits of the firmware's Config struct (src/app.h). The firmware cuts longer text silently, so the app refuses it first.
const MAX_BYTES = { ssid: 32, psk: 64, key: 64, url: 96, site: 32 } as const;
const bytes = (s: string) => new TextEncoder().encode(s).length;

/** Returns one message per problem. Empty means the config can be sent. */
export function validateConfig(c: DeviceConfig, opts: { allowHttp?: boolean } = {}): string[] {
  const e: string[] = [];
  if (!c.ssid) e.push('Choose or type the Wi-Fi network name.');
  for (const k of Object.keys(MAX_BYTES) as (keyof typeof MAX_BYTES)[]) {
    const v = c[k];
    if (typeof v === 'string' && bytes(v) > MAX_BYTES[k]) e.push(`${k} is too long (${bytes(v)} bytes, the device keeps ${MAX_BYTES[k]}).`);
  }
  if (c.psk && c.psk.length > 0 && c.psk.length < 8) e.push('A Wi-Fi password is 8 to 63 characters.');
  if (!c.key) e.push('Enter the device key from your server.');
  if (!c.url) e.push('Enter the server address.');
  else {
    let u: URL | null = null;
    try { u = new URL(c.url); } catch { /* handled below */ }
    if (!u || !/^https?:$/.test(u.protocol)) e.push('The server address must start with http:// or https://.');
    else if (u.protocol === 'http:' && opts.allowHttp === false) e.push('This firmware only accepts https:// server addresses.');
  }
  if (c.pin && !/^\d{6}$/.test(c.pin)) e.push('The admin PIN is exactly 6 digits, or leave it empty.');
  if (c.meter && c.meter !== 'pzem') {
    if (c.maddr !== undefined && (!Number.isInteger(c.maddr) || c.maddr < 1 || c.maddr > 248)) e.push('Meter address is 1 to 248.');
    if (c.mbaud !== undefined && !BAUDS.includes(c.mbaud)) e.push('Meter baud rate must be one of ' + BAUDS.join(', ') + '.');
    if (c.mpar !== undefined && ![0, 1, 2, 3].includes(c.mpar)) e.push('Meter serial format is not valid.');
  }
  if (c.limit_w !== undefined && (!Number.isFinite(c.limit_w) || c.limit_w < 1)) e.push('Power limit must be above 0.');
  if (c.interval_s !== undefined && (!Number.isInteger(c.interval_s) || c.interval_s < 1 || c.interval_s > 3600)) e.push('Upload interval is 1 to 3600 seconds.');
  return e;
}
