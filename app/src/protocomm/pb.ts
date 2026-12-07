// Just enough protobuf for Espressif's session messages: varints and length-delimited fields.

export function encodeVarint(n: number): number[] {
  const out: number[] = [];
  let v = n >>> 0;
  while (v > 0x7f) { out.push((v & 0x7f) | 0x80); v >>>= 7; }
  out.push(v);
  return out;
}

export function fieldVarint(field: number, value: number): number[] {
  return [...encodeVarint((field << 3) | 0), ...encodeVarint(value)];
}

export function fieldBytes(field: number, bytes: ArrayLike<number>): number[] {
  return [...encodeVarint((field << 3) | 2), ...encodeVarint(bytes.length), ...Array.from(bytes)];
}

export type PbValue = number | Uint8Array;

/** Parses one message level. Repeated fields keep every value. Unknown wire types 1 and 5 are skipped by length. */
export function parse(buf: Uint8Array): Map<number, PbValue[]> {
  const out = new Map<number, PbValue[]>();
  let i = 0;
  const readVarint = (): number => {
    let shift = 0, result = 0;
    for (;;) {
      if (i >= buf.length) throw new Error('protobuf: truncated varint');
      const b = buf[i++]!;
      result += (b & 0x7f) * 2 ** shift;       // multiplication, so values above 31 bits do not wrap
      if (!(b & 0x80)) return result;
      shift += 7;
      if (shift > 63) throw new Error('protobuf: varint too long');
    }
  };
  const push = (f: number, v: PbValue) => { const a = out.get(f); if (a) a.push(v); else out.set(f, [v]); };
  while (i < buf.length) {
    const tag = readVarint();
    const field = Math.floor(tag / 8), wire = tag & 7;
    if (wire === 0) push(field, readVarint());
    else if (wire === 2) {
      const len = readVarint();
      if (i + len > buf.length) throw new Error('protobuf: truncated field');
      push(field, buf.slice(i, i + len));
      i += len;
    } else if (wire === 1) { i += 8; if (i > buf.length) throw new Error('protobuf: truncated'); }
    else if (wire === 5) { i += 4; if (i > buf.length) throw new Error('protobuf: truncated'); }
    else throw new Error(`protobuf: unsupported wire type ${wire}`);
  }
  return out;
}

export const firstBytes = (m: Map<number, PbValue[]>, f: number): Uint8Array | undefined => {
  const v = m.get(f)?.[0];
  return v instanceof Uint8Array ? v : undefined;
};
export const firstNum = (m: Map<number, PbValue[]>, f: number, dflt = 0): number => {
  const v = m.get(f)?.[0];
  return typeof v === 'number' ? v : dflt;
};
