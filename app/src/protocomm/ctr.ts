// AES-256-CTR with one running keystream, like mbedtls_aes_crypt_ctr with a persistent counter and offset.
// Espressif's security 1 uses ONE keystream for both directions, in the order the messages happen:
// the device decrypts a request (advancing it), then encrypts the reply (advancing it again). The client must do the same.

const subtle = (): SubtleCrypto => {
  const s = globalThis.crypto?.subtle;
  if (!s) throw new Error('WebCrypto is not available (the page must be https:// or localhost)');
  return s;
};

/** iv + n as a 128-bit big-endian counter. */
function addToCounter(iv: Uint8Array, n: number): Uint8Array {
  const out = iv.slice();
  let carry = n;
  for (let i = 15; i >= 0 && carry > 0; i--) {
    const sum = out[i]! + (carry % 256);
    out[i] = sum & 0xff;
    carry = Math.floor(carry / 256) + (sum > 0xff ? 1 : 0);
  }
  return out;
}

export class CtrStream {
  private offset = 0;
  private constructor(private readonly key: CryptoKey, private readonly iv: Uint8Array) {}

  static async create(key32: Uint8Array, iv16: Uint8Array): Promise<CtrStream> {
    if (key32.length !== 32) throw new Error('AES key must be 32 bytes');
    if (iv16.length !== 16) throw new Error('counter block must be 16 bytes');
    const k = await subtle().importKey('raw', key32 as BufferSource, { name: 'AES-CTR' }, false, ['encrypt']);
    return new CtrStream(k, iv16.slice());
  }

  /** XOR with the next bytes of the keystream. Encrypt and decrypt are the same operation. */
  async apply(data: Uint8Array): Promise<Uint8Array> {
    if (data.length === 0) return new Uint8Array(0);
    const skip = this.offset % 16;
    const counter = addToCounter(this.iv, Math.floor(this.offset / 16));
    const zeros = new Uint8Array(skip + data.length);
    const ks = new Uint8Array(await subtle().encrypt({ name: 'AES-CTR', counter: counter as BufferSource, length: 128 }, this.key, zeros as BufferSource));
    const out = new Uint8Array(data.length);
    for (let i = 0; i < data.length; i++) out[i] = data[i]! ^ ks[skip + i]!;
    this.offset += data.length;
    return out;
  }
}
