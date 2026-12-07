#include "meter_profiles.h"
#include <math.h>
#include <string.h>

// ---------------------------------------------------------------------------------------------
// Profiles. Register addresses, formats and scales come from the vendor manuals, see
// docs/power-meter-research.md. "total" values are used on three-phase meters:
//   voltage  = average or equivalent phase voltage (or L1-N where the table has no average)
//   current  = sum of L1, L2 and L3
//   power    = total active power
//   energy   = total imported active energy, converted to Wh
// Nothing here has been run against a real meter yet except the PZEM, whose map is the same as the
// original driver. Defaults for address, baud and parity are what the manual states, or a guess where noted.
// ---------------------------------------------------------------------------------------------
#define F(r, fmt, sc) MbField{r, fmt, AGG_NONE, sc}
#define S3(r, fmt, sc) MbField{r, fmt, AGG_SUM3, sc}

static const MeterProfile PROFILES[] = {
  // PZEM-004T v3: FC04 block 0..9, 16-bit and 32-bit values with the low word first.
  {"pzem", "PZEM-004T v3", 4, true, 0, 0xF8, 9600, 0, 10, 0, 10, true, false,
   F(0, MF_U16, 0.1), F(1, MF_U32, 0.001), F(3, MF_U32, 0.1), F(7, MF_U16, 0.1), F(8, MF_U16, 0.01), F(5, MF_U32, 1.0)},

  // Eastron SDM120 (protocol V2.4): FC04, float32 high word first, default 2400 baud.
  {"sdm120", "Eastron SDM120", 4, false, 0, 1, 2400, 0, 40, 0, 0, false, false,
   F(0x0000, MF_F32, 1.0), F(0x0006, MF_F32, 1.0), F(0x000C, MF_F32, 1.0), F(0x0046, MF_F32, 1.0), F(0x001E, MF_F32, 1.0),
   F(0x0048, MF_F32, 1000.0)},

  // Eastron SDM630 (protocol V1.8): FC04, float32. Average L-N voltage, sum of line currents, total power.
  {"sdm630", "Eastron SDM630", 4, false, 0, 1, 9600, 0, 40, 0, 0, false, false,
   F(0x002A, MF_F32, 1.0), F(0x0030, MF_F32, 1.0), F(0x0034, MF_F32, 1.0), F(0x0046, MF_F32, 1.0), F(0x003E, MF_F32, 1.0),
   F(0x0048, MF_F32, 1000.0)},

  // Carlo Gavazzi EM210 (protocol v4 r3): INT32 with the LOW word first, weights V*10, A*1000, W*10, PF*1000, kWh*10.
  // The table gives the frequency weight as "Hz" (whole hertz). Check it against the display on the real meter.
  {"em210", "Carlo Gavazzi EM210", 4, true, 0, 1, 9600, 0, 40, 16, 0, false, false,
   F(0x0024, MF_I32, 0.1), S3(0x000C, MF_I32, 0.001), F(0x0028, MF_I32, 0.1), F(0x0033, MF_I16, 1.0), F(0x0031, MF_I16, 0.001),
   F(0x0034, MF_I32, 100.0)},

  // Carlo Gavazzi EM330/EM340 and ET330/ET340 (EM300 series protocol v2 r13): same INT32 low-word-first layout as the EM210,
  // frequency weight Hz*10 (the EM210 table says whole hertz). Function 03 and 04, address on the wire as printed.
  // The meter accepts at most 50 words per request. Defaults: address 1, 9600, no parity, 1 stop bit.
  {"em340", "Carlo Gavazzi EM330/EM340", 4, true, 0, 1, 9600, 0, 40, 16, 0, false, false,
   F(0x0024, MF_I32, 0.1), S3(0x000C, MF_I32, 0.001), F(0x0028, MF_I32, 0.1), F(0x0033, MF_I16, 0.1), F(0x0031, MF_I16, 0.001),
   F(0x0034, MF_I32, 100.0)},

  // Lovato DMED330 (I315IGB08_22): FC04, unsigned/signed 32-bit high word first. The manual's own examples send
  // the table address minus one, hence addr_off = -1. Address and baud defaults are guesses: set them in the app.
  {"dmed330", "Lovato DMED330", 4, false, -1, 1, 9600, 0, 40, 16, 0, false, false,
   F(0x0034, MF_U32, 0.01), S3(0x0008, MF_U32, 0.0001), F(0x003A, MF_I32, 0.01), F(0x0032, MF_U32, 0.001),
   F(0x0040, MF_I32, 0.0001), F(0x1B20, MF_U64, 10.0)},

  // Siemens 7KT PAC1600 (7KT1682): same table as the Lovato DMED in the rows used here. Frequency is Hz/100.
  // The address-minus-one rule is assumed to carry over from Lovato and is not confirmed in the Siemens manual.
  {"pac1600", "Siemens 7KT PAC1600", 4, false, -1, 1, 9600, 0, 40, 16, 0, false, false,
   F(0x0034, MF_U32, 0.01), S3(0x0008, MF_U32, 0.0001), F(0x003A, MF_I32, 0.01), F(0x0032, MF_U32, 0.01),
   F(0x0040, MF_I32, 0.0001), F(0x1B20, MF_U64, 10.0)},

  // ABB B23/B24 (2CMC485003M0201): FC03. Word order across registers is not stated in the manual: high word first assumed.
  // Voltage is L1-N (the table has no average). Energy is 0.01 kWh in four registers.
  {"b23", "ABB B23/B24", 3, false, 0, 1, 9600, 0, 40, 10, 0, false, false,
   F(0x5B00, MF_U32, 0.1), S3(0x5B0C, MF_U32, 0.01), F(0x5B14, MF_I32, 0.01), F(0x5B2C, MF_U16, 0.01), F(0x5B3A, MF_I16, 0.001),
   F(0x5000, MF_U64, 10.0)},

  // Chint DTSU666 (manual ZTY0.464.1541): FC03, IEEE754 float32 "ABCD" (high word first), address as printed.
  // Table scales: V x0.1, I x0.001, P x0.1, PF x0.001, f x0.01. Energy at 0x101E is forward active kWh. Voltage is phase A only
  // (the line-to-line registers are the only others), so use a four-wire network. Defaults: address 1, 9600, n.1.
  // CT and VT ratios are not applied. Whether the 0x2000 block is primary or secondary side is not clear from the manual.
  {"dtsu666", "Chint DTSU666", 3, false, 0, 1, 9600, 0, 40, 8, 0, false, false,
   F(0x2006, MF_F32, 0.1), S3(0x200C, MF_F32, 0.001), F(0x2012, MF_F32, 0.1), F(0x2044, MF_F32, 0.01), F(0x202A, MF_F32, 0.001),
   F(0x101E, MF_F32, 1000.0)},

  // Siemens SENTRON PAC3120 (built-in RS-485), PAC3200 and PAC4200 (RS-485 expansion module): the same float32 table.
  // Offsets in the manual start at 1, so the wire address is offset - 1 (assumed, the manual does not give an example frame).
  // Energy is a 64-bit float in Wh per tariff: tariff 1 + tariff 2. Defaults are the PAC3120 delivery state.
  {"pac3x00", "Siemens PAC3120/3200/4200", 4, false, -1, 126, 19200, 3, 40, 0, 0, false, false,
   F(57, MF_F32, 1.0), S3(13, MF_F32, 1.0), F(65, MF_F32, 1.0), F(55, MF_F32, 1.0), F(69, MF_F32, 1.0),
   MbField{801, MF_F64, AGG_SUM2, 1.0}},

  // Schneider iEM3150/3155/3250/3255/3350/3355 (DOCA0005EN-14): FC03, the "Address" column is the wire address.
  // Float32 and 64-bit Wh. Power is in kW. Power factor is quadrant coded. Word order is not stated: high word first assumed.
  // Default serial settings are not stated in the manual: the values here are guesses, set them in the app.
  {"iem3x50", "Schneider iEM3150-3355", 3, false, 0, 1, 19200, 1, 40, 0, 0, false, true,
   F(0x0BDB, MF_F32, 1.0), S3(0x0BB7, MF_F32, 1.0), F(0x0BF3, MF_F32, 1000.0), F(0x0C25, MF_F32, 1.0), F(0x0C0B, MF_F32, 1.0),
   F(0x0C83, MF_U64, 1.0)},
};
#undef F
#undef S3

int mp_count(void) { return (int)(sizeof(PROFILES) / sizeof(PROFILES[0])); }
const MeterProfile *mp_at(int idx) { return (idx >= 0 && idx < mp_count()) ? &PROFILES[idx] : nullptr; }
const MeterProfile *mp_find(const char *key) {
  if (!key) return nullptr;
  for (int i = 0; i < mp_count(); i++)
    if (strcmp(PROFILES[i].key, key) == 0) return &PROFILES[i];
  return nullptr;
}

// ---------------------------------------------------------------------------------------------
// Modbus RTU framing
// ---------------------------------------------------------------------------------------------
uint16_t mb_crc16(const uint8_t *d, size_t n) {
  uint16_t c = 0xFFFF;
  for (size_t i = 0; i < n; i++) {
    c ^= d[i];
    for (int b = 0; b < 8; b++) c = (c & 1) ? (uint16_t)((c >> 1) ^ 0xA001) : (uint16_t)(c >> 1);
  }
  return c;
}

size_t mb_build_read(uint8_t *out, uint8_t addr, uint8_t fc, uint16_t wire_reg, uint16_t count) {
  out[0] = addr; out[1] = fc;
  out[2] = wire_reg >> 8; out[3] = wire_reg & 0xFF;
  out[4] = count >> 8; out[5] = count & 0xFF;
  uint16_t c = mb_crc16(out, 6);
  out[6] = c & 0xFF; out[7] = c >> 8;
  return 8;
}

int mb_parse_read(const uint8_t *buf, size_t n, uint8_t addr, uint8_t fc, uint16_t count, uint16_t *regs, uint8_t *exc) {
  if (n < 5) return -1;
  if (buf[0] != addr) return -3;
  uint16_t crc_ok = mb_crc16(buf, n - 2);
  uint16_t crc_rx = buf[n - 2] | (buf[n - 1] << 8);
  if (crc_ok != crc_rx) return -2;
  if (buf[1] == (uint8_t)(fc | 0x80)) { if (exc) *exc = buf[2]; return -4; }
  if (buf[1] != fc) return -3;
  if (buf[2] != count * 2 || n != (size_t)(5 + count * 2)) return -5;
  for (uint16_t i = 0; i < count; i++) regs[i] = (uint16_t)((buf[3 + i * 2] << 8) | buf[4 + i * 2]);
  return 0;
}

// ---------------------------------------------------------------------------------------------
// Read plan and decoding
// ---------------------------------------------------------------------------------------------
static int nregs_of(MbFmt f) {
  switch (f) {
    case MF_U16: case MF_I16: return 1;
    case MF_U32: case MF_I32: case MF_F32: return 2;
    case MF_U64: case MF_F64: return 4;
  }
  return 1;
}
static int phases_of(const MbField &f) { return f.agg == AGG_SUM3 ? 3 : (f.agg == AGG_SUM2 ? 2 : 1); }
static int span_of(const MbField &f) { return nregs_of(f.fmt) * phases_of(f); }

int mb_plan(const MeterProfile &p, MbRange *out) {
  struct Seg { uint16_t s, e; };               // [s, e) in table registers
  const MbField *fs[6] = {&p.v, &p.i, &p.p, &p.f, &p.pf, &p.e_wh};
  Seg seg[6];
  for (int k = 0; k < 6; k++) seg[k] = {fs[k]->reg, (uint16_t)(fs[k]->reg + span_of(*fs[k]))};
  for (int a = 1; a < 6; a++) {                // insertion sort by start
    Seg t = seg[a]; int b = a - 1;
    while (b >= 0 && seg[b].s > t.s) { seg[b + 1] = seg[b]; b--; }
    seg[b + 1] = t;
  }
  int n = 0;
  Seg cur = seg[0];
  uint8_t cap = p.max_regs < MB_BUF_REGS ? p.max_regs : MB_BUF_REGS;
  for (int k = 1; k <= 6; k++) {
    bool join = false;
    if (k < 6) {
      uint16_t ne = seg[k].e > cur.e ? seg[k].e : cur.e;
      bool near = seg[k].s <= (uint16_t)(cur.e + p.merge_gap);
      join = near && (ne - cur.s) <= cap;
      if (join) cur.e = ne;
    }
    if (!join) {
      if (n < MB_MAX_RANGES) {
        uint16_t cnt = cur.e - cur.s;
        if (cnt < p.min_count) cnt = p.min_count;
        out[n].start = cur.s; out[n].count = (uint8_t)cnt; n++;
      }
      if (k < 6) cur = seg[k];
    }
  }
  return n;
}

static bool raw_of(const MeterProfile &p, const MbField &f, uint16_t reg, const MbRange *r, int nr, double *out) {
  int n = nregs_of(f.fmt);
  const uint16_t *w = nullptr;
  for (int k = 0; k < nr && !w; k++)
    if (reg >= r[k].start && (int)(reg - r[k].start) + n <= r[k].count) w = &r[k].regs[reg - r[k].start];
  if (!w) return false;
  uint16_t q[4];
  for (int k = 0; k < n; k++) q[k] = p.lo_word_first ? w[n - 1 - k] : w[k];   // q[0] is now the most significant word
  switch (f.fmt) {
    case MF_U16: *out = q[0]; return true;
    case MF_I16: *out = (int16_t)q[0]; return true;
    case MF_U32: *out = (double)(((uint32_t)q[0] << 16) | q[1]); return true;
    case MF_I32: *out = (double)(int32_t)(((uint32_t)q[0] << 16) | q[1]); return true;
    case MF_U64: *out = (double)(((uint64_t)q[0] << 48) | ((uint64_t)q[1] << 32) | ((uint64_t)q[2] << 16) | q[3]); return true;
    case MF_F64: {
      uint64_t u = ((uint64_t)q[0] << 48) | ((uint64_t)q[1] << 32) | ((uint64_t)q[2] << 16) | q[3];
      double d; memcpy(&d, &u, 8);
      if (!isfinite(d)) return false;
      *out = d;
      return true;
    }
    case MF_F32: {
      uint32_t u = ((uint32_t)q[0] << 16) | q[1];
      float fl; memcpy(&fl, &u, 4);
      if (!isfinite(fl)) return false;
      *out = fl;
      return true;
    }
  }
  return false;
}

static bool value_of(const MeterProfile &p, const MbField &f, const MbRange *r, int nr, double *out) {
  int phases = phases_of(f);
  int n = nregs_of(f.fmt);
  double sum = 0;
  for (int k = 0; k < phases; k++) {
    double raw;
    if (!raw_of(p, f, (uint16_t)(f.reg + k * n), r, nr, &raw)) return false;
    sum += raw;
  }
  *out = sum * f.scale;
  return true;
}

bool mb_decode(const MeterProfile &p, const MbRange *r, int nr, MeterValues *o) {
  double pf;
  if (!value_of(p, p.v, r, nr, &o->v)) return false;
  if (!value_of(p, p.i, r, nr, &o->i)) return false;
  if (!value_of(p, p.p, r, nr, &o->p)) return false;
  if (!value_of(p, p.f, r, nr, &o->f)) return false;
  if (!value_of(p, p.pf, r, nr, &pf)) return false;
  if (!value_of(p, p.e_wh, r, nr, &o->e_wh)) return false;
  o->pf = fabs(pf);                            // the sign only says import or export
  if (p.pf_quadrant && o->pf > 1.0) o->pf = 2.0 - o->pf;   // 1 < |PF| < 2 is the other pair of quadrants
  // Range checks: a read at a wrong address or word order gives plausible-looking garbage, which must not reach the display.
  if (o->v < 0 || o->v > 1.0e5 || o->f < 0 || o->f > 1000.0 || o->pf > 1.5 || o->i < 0 || o->i > 1.0e6 || o->e_wh < 0) return false;
  return true;
}
