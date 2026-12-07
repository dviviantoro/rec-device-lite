// Interoperability check: the device side here uses Node's own crypto (OpenSSL), not the libraries the app uses.
// It follows ESP-IDF protocomm security 1: one AES-256-CTR stream, shared by decrypt and encrypt, in message order.
import { describe, expect, it } from 'vitest';
import crypto from 'node:crypto';
import { fieldBytes, fieldVarint, firstBytes, firstNum, parse } from '../src/protocomm/pb';
import type { Transport } from '../src/protocomm/transport';
import { RecClient } from '../src/rec/client';
import { PairingError } from '../src/protocomm/sec1';

const PKCS8_X25519 = Buffer.from('302e020100300506032b656e04220420', 'hex');
const rawPub = (k: crypto.KeyObject) => new Uint8Array(k.export({ type: 'spki', format: 'der' }).subarray(-32));
const wrap = (msg: number, field: number, inner: number[]) =>
  Uint8Array.from([...fieldVarint(2, 1), ...fieldBytes(11, [...(msg ? fieldVarint(1, msg) : []), ...fieldBytes(field, inner)])]);

/** What the firmware does, written with OpenSSL. */
class NodeDevice implements Transport {
  private cipher!: crypto.Cipheriv;
  private pub!: Uint8Array;
  private clientPub!: Uint8Array;
  closed = false;
  readonly commands: any[] = [];
  constructor(private pop: string, private respond: (c: any) => any = (c) => ({ ok: true, echo: c })) {}

  async request(ep: string, data: Uint8Array): Promise<Uint8Array> {
    if (ep === 'proto-ver') return new TextEncoder().encode('v1.0');
    if (ep === 'prov-session') {
      const sec1 = parse(firstBytes(parse(data), 11)!);
      if (firstNum(sec1, 1) === 0) {
        this.clientPub = firstBytes(parse(firstBytes(sec1, 20)!), 1)!;
        const priv = crypto.createPrivateKey({ key: Buffer.concat([PKCS8_X25519, crypto.randomBytes(32)]), format: 'der', type: 'pkcs8' });
        this.pub = rawPub(crypto.createPublicKey(priv));
        const peer = crypto.createPublicKey({ key: Buffer.concat([Buffer.from('302a300506032b656e032100', 'hex'), this.clientPub]), format: 'der', type: 'spki' });
        const shared = crypto.diffieHellman({ privateKey: priv, publicKey: peer });
        const h = crypto.createHash('sha256').update(this.pop).digest();
        const key = Buffer.from(this.pop ? shared.map((b, i) => b ^ h[i]!) : shared);   // IDF only mixes the pop in when there is one
        const random = crypto.randomBytes(16);
        this.cipher = crypto.createCipheriv('aes-256-ctr', key, random);
        return wrap(1, 21, [...fieldBytes(2, this.pub), ...fieldBytes(3, random)]);
      }
      const verify = firstBytes(parse(firstBytes(sec1, 22)!), 2)!;
      const dec = new Uint8Array(this.cipher.update(verify));
      if (!Buffer.from(dec).equals(Buffer.from(this.pub))) throw new Error('verify mismatch');
      return wrap(3, 23, fieldBytes(3, new Uint8Array(this.cipher.update(this.clientPub))));
    }
    const req = JSON.parse(Buffer.from(this.cipher.update(data)).toString('utf8'));
    this.commands.push(req);
    return new Uint8Array(this.cipher.update(Buffer.from(JSON.stringify(this.respond(req)))));
  }
  close() { this.closed = true; }
}

describe('security 1 against an independent implementation', () => {
  it('completes the handshake and exchanges JSON in both directions', async () => {
    const dev = new NodeDevice('482913');
    const c = await RecClient.open(dev, '482913');
    const r = await c.call<any>({ cmd: 'hello', phone: 'Pixel' });
    expect(r).toEqual({ ok: true, echo: { cmd: 'hello', phone: 'Pixel' } });
    expect(dev.commands).toHaveLength(1);
  });

  it('keeps the keystream in step over many messages of odd lengths (partial blocks)', async () => {
    const dev = new NodeDevice('000000');
    const c = await RecClient.open(dev, '000000');
    for (let i = 0; i < 40; i++) {
      const phone = 'x'.repeat(1 + ((i * 7) % 61));
      const r = await c.call<any>({ cmd: 'hello', phone });
      expect(r.echo.phone).toBe(phone);
    }
  });

  it('handles unicode and a 400 byte request', async () => {
    const dev = new NodeDevice('123456');
    const c = await RecClient.open(dev, '123456');
    const ssid = 'Kantor Lantai 2 \u{1F4F6} café';
    const r = await c.call<any>({ cmd: 'set', ssid, pad: 'p'.repeat(350) });
    expect(r.echo.ssid).toBe(ssid);
    expect(r.echo.pad).toHaveLength(350);
  });

  it('a wrong pairing code fails with kind "wrong-code"', async () => {
    const dev = new NodeDevice('482913');
    await expect(RecClient.open(dev, '111111')).rejects.toMatchObject({ kind: 'wrong-code' });
  });

  it('an empty pop works when the device uses none', async () => {
    const dev = new NodeDevice('');
    const c = await RecClient.open(dev, '');
    expect((await c.call<any>({ cmd: 'hello' })).ok).toBe(true);
  });

  it('refuses a device that speaks another protocol version', async () => {
    const t: Transport = { request: async () => new TextEncoder().encode('v2.0'), close() {} };
    await expect(RecClient.open(t, '1')).rejects.toBeInstanceOf(PairingError);
  });

  it('a request that is too long is refused before it is sent and does not break the session', async () => {
    const dev = new NodeDevice('482913');
    const c = await RecClient.open(dev, '482913');
    await expect(c.call({ cmd: 'x', pad: 'p'.repeat(600) })).rejects.toThrow(/too long/);
    expect(c.alive).toBe(true);
    expect((await c.call<any>({ cmd: 'hello' })).ok).toBe(true);
  });

  it('a lost reply ends the session instead of continuing out of step', async () => {
    const dev = new NodeDevice('482913');
    const c = await RecClient.open(dev, '482913');
    const real = dev.request.bind(dev);
    dev.request = async (ep, d) => { await real(ep, d); throw new Error('GATT read failed'); };
    await expect(c.call({ cmd: 'hello' })).rejects.toThrow(/connection lost/);
    expect(c.alive).toBe(false);
    await expect(c.call({ cmd: 'hello' })).rejects.toThrow(/connection lost/);
  });

  it('calls issued together run one after the other', async () => {
    const dev = new NodeDevice('482913', (c) => ({ ok: true, n: c.n }));
    const c = await RecClient.open(dev, '482913');
    const rs = await Promise.all([1, 2, 3, 4, 5].map((n) => c.call<any>({ cmd: 'x', n })));
    expect(rs.map((r) => r.n)).toEqual([1, 2, 3, 4, 5]);
  });
});
