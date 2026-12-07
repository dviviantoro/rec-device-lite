import { describe, expect, it } from 'vitest';
import { MockDevice } from '../src/mock/mockDevice';
import { RecClient, DeviceError } from '../src/rec/client';
import { validateConfig } from '../src/rec/validate';
import { FIRMWARE_METERS } from '../src/rec/meters';
import type { DeviceConfig, DeviceStatus } from '../src/rec/types';

const cfg: DeviceConfig = { ssid: 'HomeWiFi', psk: 'secret123', key: 'demo-key', url: 'http://192.168.1.20:8787/v1', site: 'Rumah', pin: '123456', lang: 'id' };

async function untilSettled(c: RecClient, max = 12): Promise<DeviceStatus> {
  for (let i = 0; i < max; i++) {
    const s = await c.status();
    if (s.state === 'online' || s.state === 'wifi_fail' || s.state === 'key_fail') return s;
  }
  throw new Error('never settled');
}

describe('pairing flow against the simulated device', () => {
  it('hello, scan, meters, set, status to online, commit', async () => {
    const dev = new MockDevice({ pop: '482913' });
    const c = await RecClient.open(dev, '482913');
    expect(await c.hello('Pixel')).toMatchObject({ ok: true, name: 'REC-MOCK' });
    await c.startScan();
    let nets: { ssid: string }[] = [];
    for (let i = 0; i < 5 && !nets.length; i++) nets = (await c.scanResult()).nets;
    expect(nets.map((n) => n.ssid)).toContain('HomeWiFi');
    const meters = await c.meters();
    expect(meters.map((m) => m.key)).toEqual(FIRMWARE_METERS.map((m) => m.key));
    await c.set({ ...cfg, meter: 'sdm630', maddr: 3, mbaud: 9600, mpar: 0 });
    const s = await untilSettled(c);
    expect(s).toMatchObject({ state: 'online', step: 4, http: 200 });
    await c.commit();
    expect(dev.received.find((r) => r.cmd === 'set')).toMatchObject({ ssid: 'HomeWiFi', meter: 'sdm630', maddr: 3, pin: '123456' });
  });

  it('a wrong pairing code is refused', async () => {
    await expect(RecClient.open(new MockDevice({ pop: '482913' }), '000000')).rejects.toMatchObject({ kind: 'wrong-code' });
  });

  it('wrong Wi-Fi password: fails first, retry with new settings succeeds', async () => {
    const c = await RecClient.open(new MockDevice({ pop: '1', scenario: 'wrong-wifi-password' }), '1');
    await c.set(cfg);
    expect(await untilSettled(c)).toMatchObject({ state: 'wifi_fail', err: 'Wrong password' });
    await c.set({ ...cfg, psk: 'corrected1' });
    expect((await untilSettled(c)).state).toBe('online');
  });

  it('key rejected by the server: fails at step 3 with http 401', async () => {
    const c = await RecClient.open(new MockDevice({ pop: '1', scenario: 'key-rejected' }), '1');
    await c.set(cfg);
    expect(await untilSettled(c)).toMatchObject({ state: 'key_fail', step: 3, http: 401 });
    await c.retry();
    expect((await untilSettled(c)).state).toBe('online');
  });

  it('the device refuses an unknown meter and a bad PIN with its own message', async () => {
    const c = await RecClient.open(new MockDevice({ pop: '1' }), '1');
    await expect(c.set({ ...cfg, meter: 'nope' })).rejects.toThrow(DeviceError);
    await expect(c.set({ ...cfg, pin: '12' })).rejects.toThrow(/pin must be 6 digits/);
    await expect(c.set({ ...cfg, ssid: '' })).rejects.toThrow(/required/);
    expect(c.alive).toBe(true);
  });
});

describe('config validation (limits of the firmware Config struct)', () => {
  it('accepts a good config, with and without a PIN', () => {
    expect(validateConfig(cfg)).toEqual([]);
    expect(validateConfig({ ...cfg, pin: '' })).toEqual([]);
  });
  it('checks sizes in bytes, not characters', () => {
    expect(validateConfig({ ...cfg, ssid: 'é'.repeat(17) }).join()).toMatch(/ssid is too long \(34 bytes/);
    expect(validateConfig({ ...cfg, ssid: 'a'.repeat(32) })).toEqual([]);
    expect(validateConfig({ ...cfg, url: 'http://x/' + 'a'.repeat(90) }).join()).toMatch(/url is too long/);
    expect(validateConfig({ ...cfg, key: 'k'.repeat(65) }).join()).toMatch(/key is too long/);
  });
  it('checks URL, PIN, password and meter settings', () => {
    expect(validateConfig({ ...cfg, url: 'ftp://x' }).join()).toMatch(/http:\/\/ or https/);
    expect(validateConfig({ ...cfg, url: 'not a url' }).join()).toMatch(/http:\/\/ or https/);
    expect(validateConfig(cfg, { allowHttp: false }).join()).toMatch(/only accepts https/);
    expect(validateConfig({ ...cfg, pin: '12345' }).join()).toMatch(/6 digits/);
    expect(validateConfig({ ...cfg, pin: '12a456' }).join()).toMatch(/6 digits/);
    expect(validateConfig({ ...cfg, psk: 'short' }).join()).toMatch(/8 to 63/);
    expect(validateConfig({ ...cfg, psk: '' })).toEqual([]);   // open network
    expect(validateConfig({ ...cfg, meter: 'sdm630', maddr: 0 }).join()).toMatch(/1 to 248/);
    expect(validateConfig({ ...cfg, meter: 'sdm630', mbaud: 12345 }).join()).toMatch(/baud/);
    expect(validateConfig({ ...cfg, meter: 'sdm630', mpar: 9 }).join()).toMatch(/format/);
    expect(validateConfig({ ...cfg, meter: 'pzem', maddr: 0 })).toEqual([]);   // serial settings do not apply to the PZEM
  });
  it('every firmware meter default passes the same checks the firmware makes', () => {
    for (const m of FIRMWARE_METERS) {
      expect(validateConfig({ ...cfg, meter: m.key, maddr: m.addr, mbaud: m.baud, mpar: m.par }), m.key).toEqual([]);
    }
  });
});
