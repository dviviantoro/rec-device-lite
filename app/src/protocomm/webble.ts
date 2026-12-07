// Web Bluetooth transport for protocomm over BLE. One GATT characteristic per endpoint, named by its 0x2901 descriptor.
import type { Transport } from './transport';

export const SERVICE_UUID = 'e1c0ffee-5e1f-4b0a-9c3d-7a1b2c3d4e5f';
const USER_DESCRIPTION = '00002901-0000-1000-8000-00805f9b34fb';

export function webBluetoothProblem(): string | null {
  if (typeof navigator === 'undefined' || !('bluetooth' in navigator)) {
    return 'This browser has no Web Bluetooth. Use Chrome or Edge on Android, Windows, macOS or Linux (not Safari, not Firefox, not any iPhone browser).';
  }
  if (!globalThis.isSecureContext) {
    return 'Web Bluetooth only works on https:// pages or on localhost. This page is plain http:// on another address, so Chrome hides Bluetooth. See the app README for the ways around it.';
  }
  return null;
}

export class WebBleTransport implements Transport {
  private chars = new Map<string, BluetoothRemoteGATTCharacteristic>();
  private busy: Promise<unknown> = Promise.resolve();
  private closed = false;
  onDisconnect: (() => void) | null = null;

  private constructor(readonly device: BluetoothDevice) {}

  /** Opens Chrome's device chooser (needs a tap), connects and finds the endpoints. */
  static async pick(): Promise<WebBleTransport> {
    const problem = webBluetoothProblem();
    if (problem) throw new Error(problem);
    const device = await navigator.bluetooth.requestDevice({
      filters: [{ namePrefix: 'REC-' }],
      optionalServices: [SERVICE_UUID],
    });
    const t = new WebBleTransport(device);
    device.addEventListener('gattserverdisconnected', () => { t.closed = true; t.onDisconnect?.(); });
    await t.connect();
    return t;
  }

  get name(): string { return this.device.name ?? 'REC device'; }

  private async connect(): Promise<void> {
    const server = await this.device.gatt!.connect();
    const svc = await server.getPrimaryService(SERVICE_UUID);
    const chars = await svc.getCharacteristics();
    for (const c of chars) {
      try {
        const d = await c.getDescriptor(USER_DESCRIPTION);
        const name = new TextDecoder().decode(await d.readValue()).replace(/\0+$/, '');
        if (name) this.chars.set(name, c);
      } catch { /* a characteristic without the descriptor is not a protocomm endpoint */ }
    }
    for (const need of ['prov-session', 'proto-ver', 'rec-cfg']) {
      if (!this.chars.has(need)) throw new Error(`the device has no "${need}" endpoint. Is this a REC device in pairing mode?`);
    }
  }

  request(endpoint: string, data: Uint8Array): Promise<Uint8Array> {
    const run = async (): Promise<Uint8Array> => {
      if (this.closed) throw new Error('Bluetooth connection closed');
      const c = this.chars.get(endpoint);
      if (!c) throw new Error(`unknown endpoint ${endpoint}`);
      await c.writeValueWithResponse(data as BufferSource);    // a long write is split by the system (prepared writes)
      const v = await c.readValue();
      return new Uint8Array(v.buffer.slice(v.byteOffset, v.byteOffset + v.byteLength));
    };
    const p = this.busy.then(run, run);
    this.busy = p.catch(() => undefined);
    return p;
  }

  close(): void {
    this.closed = true;
    if (this.device.gatt?.connected) this.device.gatt.disconnect();
  }
}
