import { sec1Handshake, PairingError } from '../protocomm/sec1';
import type { CtrStream } from '../protocomm/ctr';
import type { Transport } from '../protocomm/transport';
import type { DeviceConfig, DeviceStatus, HelloReply, MeterInfo, WifiNet } from './types';

const MAX_REQUEST = 480;   // the longest BLE attribute value is 512 bytes

export class DeviceError extends Error {
  constructor(message: string) { super(message); this.name = 'DeviceError'; }
}

/** A paired session with one device. Calls run strictly one after another: the keystream depends on message order. */
export class RecClient {
  private chain: Promise<unknown> = Promise.resolve();
  private dead: Error | null = null;

  private constructor(private readonly t: Transport, private readonly stream: CtrStream) {}

  static async open(t: Transport, pop: string): Promise<RecClient> {
    let version: Uint8Array;
    try { version = await t.request('proto-ver', new TextEncoder().encode('---')); }
    catch (e) { throw new PairingError('transport', `could not read the protocol version: ${(e as Error).message}`); }
    const v = new TextDecoder().decode(version);
    if (!v.startsWith('v1.')) throw new PairingError('protocol', `unsupported device protocol "${v}"`);
    const stream = await sec1Handshake(t, pop);
    return new RecClient(t, stream);
  }

  close(): void { this.dead ??= new Error('closed'); this.t.close(); }
  get alive(): boolean { return !this.dead; }

  /** Sends one JSON command and returns the JSON reply. A transport or decryption failure ends the session. */
  call<T = Record<string, unknown>>(cmd: Record<string, unknown>): Promise<T> {
    const run = async (): Promise<T> => {
      if (this.dead) throw this.dead;
      const plain = new TextEncoder().encode(JSON.stringify(cmd));
      if (plain.length > MAX_REQUEST) throw new DeviceError(`request too long (${plain.length} bytes)`);   // nothing sent, session stays usable
      try {
        const reply = await this.t.request('rec-cfg', await this.stream.apply(plain));
        const text = new TextDecoder('utf-8', { fatal: true }).decode(await this.stream.apply(reply));
        return JSON.parse(text) as T;
      } catch (e) {
        // After a failed exchange the two keystreams may no longer agree, so the session cannot be reused.
        this.dead = new PairingError('transport', `connection lost (${(e as Error).message})`);
        throw this.dead;
      }
    };
    const p = this.chain.then(run, run);
    this.chain = p.catch(() => undefined);
    return p;
  }

  hello(phone: string) { return this.call<HelloReply>({ cmd: 'hello', phone }); }
  async startScan() { await this.call({ cmd: 'scan' }); }
  async scanResult(): Promise<{ done: boolean; nets: WifiNet[] }> {
    const r = await this.call<{ done: boolean; nets?: WifiNet[] }>({ cmd: 'scan_result' });
    return { done: !!r.done, nets: r.nets ?? [] };
  }
  async meters(): Promise<MeterInfo[]> {
    const r = await this.call<{ meters?: MeterInfo[] }>({ cmd: 'meters' });
    return r.meters ?? [];
  }
  async set(cfg: DeviceConfig): Promise<void> {
    const r = await this.call<{ ok: boolean; err?: string }>({ cmd: 'set', ...cfg });
    if (!r.ok) throw new DeviceError(r.err || 'the device refused the settings');
  }
  status() { return this.call<DeviceStatus>({ cmd: 'status' }); }
  async commit() { const r = await this.call<{ ok: boolean }>({ cmd: 'commit' }); if (!r.ok) throw new DeviceError('commit refused'); }
  async retry() { const r = await this.call<{ ok: boolean }>({ cmd: 'retry' }); if (!r.ok) throw new DeviceError('retry refused'); }
}
