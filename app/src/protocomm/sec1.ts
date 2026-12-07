// Espressif protocomm "security 1" handshake, client side.
//   client key pair (X25519) -> shared secret -> XOR with SHA-256(pop) -> AES-256-CTR key
//   counter block = the device's 16 random bytes
import { x25519 } from '@noble/curves/ed25519.js';
import { fieldBytes, fieldVarint, firstBytes, firstNum, parse } from './pb';
import { CtrStream } from './ctr';
import type { Transport } from './transport';

const SEC_SCHEME_1 = 1;
const MSG_CMD0 = 0, MSG_RESP0 = 1, MSG_CMD1 = 2, MSG_RESP1 = 3;

export class PairingError extends Error {
  constructor(readonly kind: 'wrong-code' | 'protocol' | 'transport', message: string) { super(message); this.name = 'PairingError'; }
}

// SessionData { sec_ver = 2, sec1 = 11 }, Sec1Payload { msg = 1, sc0 = 20, sr0 = 21, sc1 = 22, sr1 = 23 }
function sessionData(msg: number, payloadField: number, payload: number[]): Uint8Array {
  const sec1 = [...(msg ? fieldVarint(1, msg) : []), ...fieldBytes(payloadField, payload)];   // proto3 leaves out msg = 0
  return Uint8Array.from([...fieldVarint(2, SEC_SCHEME_1), ...fieldBytes(11, sec1)]);
}

export const buildCmd0 = (clientPub: Uint8Array) => sessionData(MSG_CMD0, 20, fieldBytes(1, clientPub));
export const buildCmd1 = (verify: Uint8Array) => sessionData(MSG_CMD1, 22, fieldBytes(2, verify));

function sec1Payload(resp: Uint8Array, expectMsg: number): Map<number, (number | Uint8Array)[]> {
  let top, inner;
  try {
    top = parse(resp);
    const raw = firstBytes(top, 11);
    if (!raw) throw new Error('no sec1 payload');
    inner = parse(raw);
  } catch (e) { throw new PairingError('protocol', `bad handshake reply (${(e as Error).message})`); }
  if (firstNum(inner, 1) !== expectMsg) throw new PairingError('protocol', 'unexpected handshake message type');
  return inner;
}

export function parseResp0(resp: Uint8Array): { devicePub: Uint8Array; deviceRandom: Uint8Array } {
  const inner = sec1Payload(resp, MSG_RESP0);
  const body = firstBytes(inner, 21);
  if (!body) throw new PairingError('protocol', 'handshake reply 0 is empty');
  const m = parse(body);
  const status = firstNum(m, 1);
  if (status !== 0) throw new PairingError('protocol', `device refused the session (status ${status})`);
  const devicePub = firstBytes(m, 2), deviceRandom = firstBytes(m, 3);
  if (!devicePub || devicePub.length !== 32 || !deviceRandom || deviceRandom.length !== 16)
    throw new PairingError('protocol', 'handshake reply 0 has wrong key or random length');
  return { devicePub, deviceRandom };
}

export function parseResp1(resp: Uint8Array): Uint8Array {
  const inner = sec1Payload(resp, MSG_RESP1);
  const body = firstBytes(inner, 23);
  if (!body) throw new PairingError('protocol', 'handshake reply 1 is empty');
  const m = parse(body);
  const status = firstNum(m, 1);
  if (status !== 0) throw new PairingError('wrong-code', 'the device rejected the pairing code');
  const v = firstBytes(m, 3);
  if (!v || v.length !== 32) throw new PairingError('protocol', 'handshake reply 1 has no verify data');
  return v;
}

const equal = (a: Uint8Array, b: Uint8Array) => a.length === b.length && a.every((x, i) => x === b[i]);

export async function sec1Handshake(t: Transport, pop: string, endpoint = 'prov-session'): Promise<CtrStream> {
  const secret = x25519.utils.randomSecretKey();
  const clientPub = x25519.getPublicKey(secret);

  let r0: Uint8Array;
  try { r0 = await t.request(endpoint, buildCmd0(clientPub)); }
  catch (e) { throw new PairingError('transport', `could not start the session: ${(e as Error).message}`); }
  const { devicePub, deviceRandom } = parseResp0(r0);

  const shared = x25519.getSharedSecret(secret, devicePub);
  const key = new Uint8Array(shared);
  if (pop) {
    const h = new Uint8Array(await crypto.subtle.digest('SHA-256', new TextEncoder().encode(pop)));
    for (let i = 0; i < 32; i++) key[i] = key[i]! ^ h[i]!;
  }
  const stream = await CtrStream.create(key, deviceRandom);

  const verify = await stream.apply(devicePub);       // proves we derived the same key: encrypt the device's public key
  let r1: Uint8Array;
  try { r1 = await t.request(endpoint, buildCmd1(verify)); }
  catch (e) {
    // The device closes the session when verification fails, which shows up as a failed write.
    throw new PairingError('wrong-code', `the device did not accept the pairing code (${(e as Error).message})`);
  }
  const back = await stream.apply(parseResp1(r1));    // the device encrypted OUR public key with the next keystream bytes
  if (!equal(back, clientPub)) throw new PairingError('wrong-code', 'the device answered with a different key: wrong pairing code');
  return stream;
}
