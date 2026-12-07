// A simulated REC device: the same security 1 handshake and rec-cfg commands as the firmware, in the browser.
// Lets you walk through the whole pairing flow without hardware. It uses the same crypto libraries as the client, so it
// proves the flow and the screens, not the interoperability with the real firmware (test/sec1.interop.test.ts does that
// with Node's own crypto).
import { x25519 } from '@noble/curves/ed25519.js';
import { fieldBytes, fieldVarint, firstBytes, firstNum, parse } from '../protocomm/pb';
import { CtrStream } from '../protocomm/ctr';
import type { Transport } from '../protocomm/transport';
import { FIRMWARE_METERS } from '../rec/meters';

export type MockScenario = 'ok' | 'wrong-wifi-password' | 'key-rejected' | 'wifi-not-found';

export interface MockOptions {
  pop: string;
  name?: string;
  scenario?: MockScenario;
  /** milliseconds to wait before each reply, to make the screens show their progress */
  latencyMs?: number;
}

const NETS = [
  { ssid: 'HomeWiFi', rssi: -48, enc: 3 }, { ssid: 'Kantor-Lt2', rssi: -61, enc: 3 },
  { ssid: 'IndiHome_7F2A', rssi: -72, enc: 3 }, { ssid: 'GuestOpen', rssi: -80, enc: 0 },
];

const wrap = (msg: number, field: number, inner: number[]): Uint8Array => {
  const sec1 = [...(msg ? fieldVarint(1, msg) : []), ...fieldBytes(field, inner)];
  return Uint8Array.from([...fieldVarint(2, 1), ...fieldBytes(11, sec1)]);
};

export class MockDevice implements Transport {
  readonly name: string;
  private stream: CtrStream | null = null;
  private secret: Uint8Array = new Uint8Array(0);
  private devicePub: Uint8Array = new Uint8Array(0);
  private clientPub: Uint8Array = new Uint8Array(0);
  private random: Uint8Array = new Uint8Array(0);
  private cfg: Record<string, unknown> | null = null;
  private polls = 0;
  private attempt = 0;
  private scanPolls = -1;
  closed = false;
  readonly received: Record<string, unknown>[] = [];

  constructor(private readonly o: MockOptions) { this.name = o.name ?? 'REC-MOCK'; }

  async request(endpoint: string, data: Uint8Array): Promise<Uint8Array> {
    if (this.closed) throw new Error('closed');
    if (this.o.latencyMs) await new Promise((r) => setTimeout(r, this.o.latencyMs));
    if (endpoint === 'proto-ver') return new TextEncoder().encode('v1.0');
    if (endpoint === 'prov-session') return this.session(data);
    if (endpoint === 'rec-cfg') return this.recCfg(data);
    throw new Error(`unknown endpoint ${endpoint}`);
  }

  close(): void { this.closed = true; }

  private async session(data: Uint8Array): Promise<Uint8Array> {
    const sec1 = parse(firstBytes(parse(data), 11) ?? new Uint8Array(0));
    const msg = firstNum(sec1, 1);
    if (msg === 0) {
      this.clientPub = firstBytes(parse(firstBytes(sec1, 20) ?? new Uint8Array(0)), 1) ?? new Uint8Array(0);
      this.secret = x25519.utils.randomSecretKey();
      this.devicePub = x25519.getPublicKey(this.secret);
      this.random = crypto.getRandomValues(new Uint8Array(16));
      const key = new Uint8Array(x25519.getSharedSecret(this.secret, this.clientPub));
      const h = new Uint8Array(await crypto.subtle.digest('SHA-256', new TextEncoder().encode(this.o.pop)));
      for (let i = 0; i < 32; i++) key[i] = key[i]! ^ h[i]!;
      this.stream = await CtrStream.create(key, this.random);
      return wrap(1, 21, [...fieldBytes(2, this.devicePub), ...fieldBytes(3, this.random)]);
    }
    if (msg === 2 && this.stream) {
      const verify = firstBytes(parse(firstBytes(sec1, 22) ?? new Uint8Array(0)), 2) ?? new Uint8Array(0);
      const plain = await this.stream.apply(verify);
      if (plain.length !== 32 || !plain.every((b, i) => b === this.devicePub[i])) throw new Error('verification failed');
      return wrap(3, 23, fieldBytes(3, await this.stream.apply(this.clientPub)));
    }
    throw new Error('unexpected session message');
  }

  private async recCfg(data: Uint8Array): Promise<Uint8Array> {
    if (!this.stream) throw new Error('no session');
    const req = JSON.parse(new TextDecoder().decode(await this.stream.apply(data))) as Record<string, unknown>;
    this.received.push(req);
    const reply = this.handle(req);
    return this.stream.apply(new TextEncoder().encode(JSON.stringify(reply)));
  }

  private handle(req: Record<string, unknown>): Record<string, unknown> {
    switch (req.cmd) {
      case 'hello': return { ok: true, name: this.name, fw: '0.1.0-mock', v: 1 };
      case 'scan': this.scanPolls = 0; return { ok: true };
      case 'scan_result': {
        if (this.scanPolls < 0) return { done: false, nets: [] };
        const done = ++this.scanPolls >= 2;
        return { done, nets: done ? NETS : [] };
      }
      case 'meters': return { meters: FIRMWARE_METERS };
      case 'set': {
        for (const k of ['ssid', 'key', 'url']) if (!req[k]) return { ok: false, err: 'ssid, key and url are required' };
        if (typeof req.pin === 'string' && req.pin && req.pin.length !== 6) return { ok: false, err: 'pin must be 6 digits' };
        if (req.meter && !FIRMWARE_METERS.some((m) => m.key === req.meter)) return { ok: false, err: 'unknown meter' };
        this.cfg = req; this.polls = 0; this.attempt++;
        return { ok: true };
      }
      case 'status': return this.status();
      case 'retry': this.polls = 0; this.attempt++; return { ok: true };
      case 'commit': return { ok: true };
      default: return { ok: false, err: 'unknown command' };
    }
  }

  private status(): Record<string, unknown> {
    if (!this.cfg) return { state: 'idle', step: 0, err: '', code: '', http: 0, ip: '', rssi: 0 };
    const n = ++this.polls;
    const first = this.attempt <= 1;
    const sc = this.o.scenario ?? 'ok';
    if (sc === 'wifi-not-found' && first && n >= 2)
      return { state: 'wifi_fail', step: 0, err: 'Network not found', code: 'NO_AP_FOUND', http: 0, ip: '', rssi: 0 };
    if (sc === 'wrong-wifi-password' && first && n >= 2)
      return { state: 'wifi_fail', step: 0, err: 'Wrong password', code: 'AUTH_FAIL', http: 0, ip: '', rssi: 0 };
    if (n < 2) return { state: 'joining', step: 0, err: '', code: '', http: 0, ip: '', rssi: 0 };
    if (n < 3) return { state: 'joining', step: 1, err: '', code: '', http: 0, ip: '', rssi: -55 };
    if (n < 4) return { state: 'joining', step: 2, err: '', code: '', http: 0, ip: '192.168.1.42', rssi: -55 };
    if (sc === 'key-rejected' && first)
      return { state: 'key_fail', step: 3, err: 'Server rejected the key', code: '', http: 401, ip: '192.168.1.42', rssi: -55 };
    if (n < 5) return { state: 'joining', step: 3, err: '', code: '', http: 0, ip: '192.168.1.42', rssi: -55 };
    return { state: 'online', step: 4, err: '', code: '', http: 200, ip: '192.168.1.42', rssi: -55 };
  }
}
