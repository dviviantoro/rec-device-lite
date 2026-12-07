// Host tests for src/meter_profiles.*: CRC, framing, decoding and the read plan of every meter profile.
// Run: make -C tools test
// Frames marked [manual] are copied from the vendor documents, so they check the code against the vendors' own examples.
#include "meter_profiles.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <map>
#include <vector>

static int fails = 0, checks = 0;
#define CHECK(cond, ...) do { checks++; if (!(cond)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static bool near(double a, double b, double tol) { return fabs(a - b) <= tol; }

static std::vector<uint8_t> hex(const char *s) {
  std::vector<uint8_t> v;
  unsigned x; int n;
  while (sscanf(s, " %2x%n", &x, &n) == 1) { v.push_back((uint8_t)x); s += n; }
  return v;
}

// ------------------------------------------------------------------------------------ vendor frames
static void test_manual_frames() {
  // Eastron SDM120 protocol V2.4: read Volts 1, node 1
  auto rq = hex("01 04 00 00 00 02 71 CB");
  CHECK(mb_crc16(rq.data(), 6) == (0xCB71), "SDM120 request CRC");
  uint8_t b[8]; mb_build_read(b, 1, 4, 0, 2);
  CHECK(memcmp(b, rq.data(), 8) == 0, "SDM120 request bytes");
  auto rs = hex("01 04 04 43 66 33 34 1B 38");
  uint16_t regs[2]; uint8_t exc = 0;
  CHECK(mb_parse_read(rs.data(), rs.size(), 1, 4, 2, regs, &exc) == 0, "SDM120 response parses");
  const MeterProfile *p = mp_find("sdm120");
  MbRange r{}; r.start = 0; r.count = 2; r.regs[0] = regs[0]; r.regs[1] = regs[1];
  MbField v = p->v; double raw = 0;
  // decode through a one-field range: use the voltage field directly
  MeterValues mv{};
  (void)v; (void)raw; (void)mv;
  uint32_t u = ((uint32_t)regs[0] << 16) | regs[1]; float f; memcpy(&f, &u, 4);
  CHECK(near(f, 230.2, 0.01), "SDM120 voltage example is 230.2, got %f", f);

  // Lovato DMED: request with address minus one, response 00 01 FB 00 = 129792 (1.29792 kW)
  const MeterProfile *lv = mp_find("dmed330");
  mb_build_read(b, 1, lv->fc, (uint16_t)(0x0016 + lv->addr_off), 2);
  auto lrq = hex("01 04 00 15 00 02 60 0F");
  CHECK(memcmp(b, lrq.data(), 8) == 0, "Lovato request uses address minus one and matches the manual");
  auto lrs = hex("01 04 04 00 01 FB 00 E9 74");
  CHECK(mb_parse_read(lrs.data(), lrs.size(), 1, 4, 2, regs, &exc) == 0, "Lovato response parses");
  CHECK(((uint32_t)regs[0] << 16 | regs[1]) == 129792, "Lovato raw value");
  CHECK(near(129792 * lv->p.scale, 1297.92, 0.001), "Lovato active power scale W/100");

  // ABB B23/B24 manual request: FC03 0x5000 x 0x18
  mb_build_read(b, 1, 3, 0x5000, 0x18);
  auto arq = hex("01 03 50 00 00 18 54 C0");
  CHECK(memcmp(b, arq.data(), 8) == 0, "ABB request matches the manual");
}

static void test_parse_errors() {
  uint16_t regs[4]; uint8_t exc = 0;
  auto ex = hex("01 84 02");
  uint16_t c = mb_crc16(ex.data(), 3); ex.push_back(c & 0xFF); ex.push_back(c >> 8);
  CHECK(mb_parse_read(ex.data(), ex.size(), 1, 4, 2, regs, &exc) == -4 && exc == 2, "exception 02 is reported");
  auto bad = hex("01 04 04 43 66 33 34 1B 39");
  CHECK(mb_parse_read(bad.data(), bad.size(), 1, 4, 2, regs, &exc) == -2, "bad CRC rejected");
  auto wrong = hex("02 04 04 43 66 33 34 1B 38");
  CHECK(mb_parse_read(wrong.data(), wrong.size(), 1, 4, 2, regs, &exc) == -3, "wrong address rejected");
  auto shortf = hex("01 04");
  CHECK(mb_parse_read(shortf.data(), shortf.size(), 1, 4, 2, regs, &exc) == -1, "short frame rejected");
  auto rs = hex("01 04 04 43 66 33 34 1B 38");
  CHECK(mb_parse_read(rs.data(), rs.size(), 1, 3, 2, regs, &exc) == -3, "wrong function rejected");
  CHECK(mb_parse_read(rs.data(), rs.size(), 1, 4, 3, regs, &exc) == -5, "wrong register count rejected");
}

// ------------------------------------------------------------------------------------ simulated slaves
struct Target { double v = 230.4, i = 12.6, p = 2750.0, f = 50.02, pf = 0.95, e_wh = 12345678.0; };

static int nregs(MbFmt f) { return (f == MF_U16 || f == MF_I16) ? 1 : ((f == MF_U64 || f == MF_F64) ? 4 : 2); }
static void put(std::map<uint16_t, uint16_t> &m, const MeterProfile &p, uint16_t reg, MbFmt fmt, double raw) {
  int n = nregs(fmt);
  uint16_t w[4] = {0, 0, 0, 0};   // w[0] most significant
  if (fmt == MF_F32) { float f = (float)raw; uint32_t u; memcpy(&u, &f, 4); w[0] = u >> 16; w[1] = u & 0xFFFF; }
  else if (fmt == MF_U16 || fmt == MF_I16) w[0] = (uint16_t)(int16_t)llround(raw);
  else if (fmt == MF_U32 || fmt == MF_I32) { uint32_t u = (uint32_t)(int32_t)llround(raw); w[0] = u >> 16; w[1] = u & 0xFFFF; }
  else if (fmt == MF_F64) { uint64_t u; memcpy(&u, &raw, 8); w[0] = u >> 48; w[1] = u >> 32; w[2] = u >> 16; w[3] = u; }
  else { uint64_t u = (uint64_t)llround(raw); w[0] = u >> 48; w[1] = u >> 32; w[2] = u >> 16; w[3] = u; }
  for (int k = 0; k < n; k++) m[reg + k] = p.lo_word_first ? w[n - 1 - k] : w[k];
}
static void fill_field(std::map<uint16_t, uint16_t> &m, const MeterProfile &p, const MbField &f, double eng) {
  if (f.agg != AGG_NONE) {
    int ph = f.agg == AGG_SUM3 ? 3 : 2;
    for (int k = 0; k < ph; k++) put(m, p, f.reg + k * nregs(f.fmt), f.fmt, eng / ph / f.scale);
  } else put(m, p, f.reg, f.fmt, eng / f.scale);
}
// strict slave: any register that is not listed (or within the profile's allowed gap) answers with exception 02
static std::vector<uint8_t> slave(const MeterProfile &p, const std::map<uint16_t, uint16_t> &m, const uint8_t *rq, size_t n, int *reads_in_gap) {
  uint8_t addr = rq[0], fc = rq[1];
  uint16_t reg = (uint16_t)((rq[2] << 8) | rq[3]), cnt = (uint16_t)((rq[4] << 8) | rq[5]);
  uint16_t table = (uint16_t)(reg - p.addr_off);
  std::vector<uint8_t> o{addr, fc};
  bool ok = fc == p.fc && mb_crc16(rq, n - 2) == (uint16_t)(rq[n - 2] | (rq[n - 1] << 8));
  std::vector<uint16_t> vals;
  for (uint16_t k = 0; ok && k < cnt; k++) {
    auto it = m.find(table + k);
    if (it == m.end()) {
      // allowed only inside a gap that the profile may merge across
      bool before = false, after = false;
      for (auto &kv : m) { if (kv.first < table + k) before = true; if (kv.first > table + k) after = true; }
      if (p.merge_gap == 0 || !(before && after)) ok = false;
      else { vals.push_back(0); (*reads_in_gap)++; }
    } else vals.push_back(it->second);
  }
  if (!ok) { o[1] |= 0x80; o.push_back(2); }
  else { o.push_back((uint8_t)(cnt * 2)); for (auto v : vals) { o.push_back(v >> 8); o.push_back(v & 0xFF); } }
  uint16_t c = mb_crc16(o.data(), o.size()); o.push_back(c & 0xFF); o.push_back(c >> 8);
  return o;
}

static void test_profile(const MeterProfile &p) {
  Target t;
  std::map<uint16_t, uint16_t> m;
  fill_field(m, p, p.v, t.v); fill_field(m, p, p.i, t.i); fill_field(m, p, p.p, t.p);
  fill_field(m, p, p.f, t.f); fill_field(m, p, p.pf, t.pf); fill_field(m, p, p.e_wh, t.e_wh);
  if (p.min_count) {                                   // PZEM: the 10th register (alarm status) exists on the real meter
    uint16_t first = m.begin()->first;
    for (int k = 0; k < p.min_count; k++) m.emplace((uint16_t)(first + k), (uint16_t)0);
  }

  MbRange rg[MB_MAX_RANGES];
  int n = mb_plan(p, rg);
  CHECK(n >= 1 && n <= MB_MAX_RANGES, "%s: plan has %d ranges", p.key, n);
  int gap_reads = 0;
  for (int k = 0; k < n; k++) {
    CHECK(rg[k].count >= 1 && rg[k].count <= p.max_regs && rg[k].count <= MB_BUF_REGS, "%s: range %d count %d", p.key, k, rg[k].count);
    uint8_t rq[8];
    mb_build_read(rq, p.addr_def, p.fc, (uint16_t)(rg[k].start + p.addr_off), rg[k].count);
    auto rs = slave(p, m, rq, 8, &gap_reads);
    uint8_t exc = 0;
    int r = mb_parse_read(rs.data(), rs.size(), p.addr_def, p.fc, rg[k].count, rg[k].regs, &exc);
    CHECK(r == 0, "%s: range %d read failed (%d, exception %d)", p.key, k, r, exc);
  }
  MeterValues v{};
  bool ok = mb_decode(p, rg, n, &v);
  CHECK(ok, "%s: decode failed", p.key);
  // tolerance: one count of the least precise field
  CHECK(near(v.v, t.v, 0.11), "%s: V %f vs %f", p.key, v.v, t.v);
  CHECK(near(v.i, t.i, 0.012), "%s: I %f vs %f", p.key, v.i, t.i);
  CHECK(near(v.p, t.p, 0.11), "%s: P %f vs %f", p.key, v.p, t.p);
  CHECK(near(v.f, t.f, 1.01) , "%s: f %f vs %f", p.key, v.f, t.f);
  CHECK(near(v.pf, t.pf, 0.0011), "%s: PF %f vs %f", p.key, v.pf, t.pf);
  CHECK(near(v.e_wh, t.e_wh, 100.5), "%s: E %f vs %f", p.key, v.e_wh, t.e_wh);
  printf("  %-8s %d request(s), %d register(s) read inside gaps, V %.1f I %.2f P %.1f f %.2f PF %.2f E %.0f Wh\n",
         p.key, n, gap_reads, v.v, v.i, v.p, v.f, v.pf, v.e_wh);
}

static void test_plans() {
  MbRange r[MB_MAX_RANGES];
  int n = mb_plan(*mp_find("pzem"), r);
  CHECK(n == 1 && r[0].start == 0 && r[0].count == 10, "PZEM reads one block of 10 registers (got %d ranges, start %d count %d)", n, r[0].start, r[0].count);
  n = mb_plan(*mp_find("em210"), r);
  CHECK(n == 2, "EM210 plan: 2 requests, got %d", n);
  n = mb_plan(*mp_find("sdm630"), r);
  CHECK(n == 5, "SDM630 plan: 5 requests (no reads across unlisted registers), got %d", n);
  n = mb_plan(*mp_find("pac3x00"), r);
  CHECK(n == 5, "PAC3x00 plan: 5 requests, got %d", n);
  n = mb_plan(*mp_find("iem3x50"), r);
  CHECK(n == 6, "iEM3x50 plan: 6 requests, got %d", n);
  n = mb_plan(*mp_find("dmed330"), r);
  CHECK(n == 3, "DMED330 plan: 3 requests, got %d", n);
}

static void test_bad_values() {
  const MeterProfile &p = *mp_find("sdm120");
  MbRange rg[MB_MAX_RANGES];
  int n = mb_plan(p, rg);
  for (int k = 0; k < n; k++) for (int j = 0; j < rg[k].count; j++) rg[k].regs[j] = 0x7FC0;   // NaN pattern in the high word
  MeterValues v;
  CHECK(!mb_decode(p, rg, n, &v), "NaN floats are rejected, not shown as numbers");
  CHECK(!mb_decode(p, rg, 0, &v), "missing registers are rejected");
}

static void test_quadrant_and_ranges() {
  const MeterProfile &p = *mp_find("iem3x50");
  MbRange rg[MB_MAX_RANGES];
  MeterValues v;
  struct { double raw, expect; } pfs[] = {{0.95, 0.95}, {-0.95, 0.95}, {1.2, 0.8}, {-1.2, 0.8}, {-0.5, 0.5}, {1.0, 1.0}};
  for (auto &c : pfs) {
    std::map<uint16_t, uint16_t> m;
    Target t;
    fill_field(m, p, p.v, t.v); fill_field(m, p, p.i, t.i); fill_field(m, p, p.p, t.p);
    fill_field(m, p, p.f, t.f); fill_field(m, p, p.e_wh, t.e_wh);
    put(m, p, p.pf.reg, MF_F32, c.raw);
    int n = mb_plan(p, rg);
    for (int k = 0; k < n; k++) for (int j = 0; j < rg[k].count; j++) {
      auto it = m.find(rg[k].start + j); rg[k].regs[j] = it == m.end() ? 0 : it->second;
    }
    CHECK(mb_decode(p, rg, n, &v) && near(v.pf, c.expect, 0.001), "quadrant PF %.2f -> %.3f, expected %.2f", c.raw, v.pf, c.expect);
  }
  // range checks: implausible values (what a shifted read would produce) are rejected
  {
    const MeterProfile &q = *mp_find("sdm630");
    std::map<uint16_t, uint16_t> m; Target t; t.v = 5.0e6;   // 5 MV
    fill_field(m, q, q.v, t.v); fill_field(m, q, q.i, t.i); fill_field(m, q, q.p, t.p);
    fill_field(m, q, q.f, t.f); fill_field(m, q, q.pf, t.pf); fill_field(m, q, q.e_wh, t.e_wh);
    int n = mb_plan(q, rg);
    for (int k = 0; k < n; k++) for (int j = 0; j < rg[k].count; j++) { auto it = m.find(rg[k].start + j); rg[k].regs[j] = it == m.end() ? 0 : it->second; }
    CHECK(!mb_decode(q, rg, n, &v), "a 5 MV voltage reading is rejected");
    t.v = 230.0; t.f = 5000.0; m.clear();
    fill_field(m, q, q.v, t.v); fill_field(m, q, q.i, t.i); fill_field(m, q, q.p, t.p);
    fill_field(m, q, q.f, t.f); fill_field(m, q, q.pf, t.pf); fill_field(m, q, q.e_wh, t.e_wh);
    for (int k = 0; k < n; k++) for (int j = 0; j < rg[k].count; j++) { auto it = m.find(rg[k].start + j); rg[k].regs[j] = it == m.end() ? 0 : it->second; }
    CHECK(!mb_decode(q, rg, n, &v), "a 5 kHz frequency reading is rejected");
  }
}

static void test_profile_table() {
  CHECK(mp_count() >= 11, "profile count %d", mp_count());
  for (int i = 0; i < mp_count(); i++) {
    const MeterProfile *p = mp_at(i);
    CHECK(p->fc == 3 || p->fc == 4, "%s function code", p->key);
    CHECK(p->addr_def >= 1 && p->addr_def <= 248, "%s default address", p->key);
    CHECK(p->par_def <= 3, "%s default parity", p->key);
    CHECK(strlen(p->key) < 16 && strlen(p->name) < 28, "%s key/name length fits the config and UI", p->key);
    for (int j = i + 1; j < mp_count(); j++) CHECK(strcmp(p->key, mp_at(j)->key) != 0, "duplicate key %s", p->key);
  }
  CHECK(mp_find("nope") == nullptr, "unknown key returns null");
  CHECK(mp_find("pzem") != nullptr, "pzem profile exists");
}

int main() {
  test_manual_frames();
  test_parse_errors();
  test_profile_table();
  test_plans();
  test_bad_values();
  test_quadrant_and_ranges();
  printf("simulated slave, strict about unlisted registers:\n");
  for (int i = 0; i < mp_count(); i++) test_profile(*mp_at(i));
  printf("%d checks, %d failed\n", checks, fails);
  return fails ? 1 : 0;
}
