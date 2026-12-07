// Host tests for the offline store: an in-memory file system with fault injection stands in for SPIFFS.
#include "../src/offline_store.h"
#include <map>
#include <string>
#include <vector>
#include <cstdio>
#include <cstring>

static int checks = 0, failed = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { failed++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

struct MemFs {
  std::map<std::string, std::vector<uint8_t>> files;
  size_t capacity = 1 << 30;           // free-space model: capacity minus the bytes stored
  int fail_appends = 0;                // fail the next n appends (nothing written)
  int tear_next_append = -1;           // write only this many bytes of the next append, then report failure
  size_t used() const { size_t u = 0; for (auto &f : files) u += f.second.size(); return u; }
};
static void f_list(void *c, void (*cb)(void *, const char *), void *u) { for (auto &f : ((MemFs *)c)->files) cb(u, f.first.c_str()); }
static int f_size(void *c, const char *n) { auto &m = ((MemFs *)c)->files; auto it = m.find(n); return it == m.end() ? -1 : (int)it->second.size(); }
static bool f_append(void *c, const char *n, const uint8_t *d, size_t len) {
  MemFs *m = (MemFs *)c;
  if (m->fail_appends > 0) { m->fail_appends--; return false; }
  if (m->tear_next_append >= 0) { auto &v = m->files[n]; v.insert(v.end(), d, d + m->tear_next_append); m->tear_next_append = -1; return false; }
  if (m->used() + len > m->capacity) return false;
  auto &v = m->files[n]; v.insert(v.end(), d, d + len); return true;
}
static int f_read(void *c, const char *n, size_t off, uint8_t *d, size_t len) {
  auto &m = ((MemFs *)c)->files; auto it = m.find(n); if (it == m.end()) return -1;
  if (off >= it->second.size()) return 0;
  size_t k = std::min(len, it->second.size() - off); memcpy(d, it->second.data() + off, k); return (int)k;
}
static bool f_write_new(void *c, const char *n, const uint8_t *d, size_t len) { ((MemFs *)c)->files[n] = std::vector<uint8_t>(d, d + len); return true; }
static bool f_remove(void *c, const char *n) { return ((MemFs *)c)->files.erase(n) > 0; }
static bool f_rename(void *c, const char *a, const char *b) { auto &m = ((MemFs *)c)->files; auto it = m.find(a); if (it == m.end()) return false; m[b] = it->second; m.erase(a); return true; }
static size_t f_free(void *c) { MemFs *m = (MemFs *)c; return m->capacity > m->used() ? m->capacity - m->used() : 0; }
static StoreFs fs_of(MemFs &m) { return StoreFs{&m, f_list, f_size, f_append, f_read, f_write_new, f_remove, f_rename, f_free}; }

static OfflineRec rec(uint32_t ts, uint32_t tag = 0) {
  OfflineRec r{}; r.ts = ts; r.i_ma = 5431; r.p_dw = 12034; r.e_lo = tag; r.v_dv = 2298; r.f_dhz = 500; r.pf_c = 97; return r;
}
static std::vector<OfflineRec> drain(OfflineStore &s, int batch = 40) {
  std::vector<OfflineRec> all; OfflineRec b[100];
  for (;;) { int n = s.peek(b, batch); if (n == 0) break; all.insert(all.end(), b, b + n); s.ack(n); }
  return all;
}

static void test_order_across_segments() {
  MemFs fs; OfflineStore s(fs_of(fs), 5000, 0); s.mount();
  for (uint32_t i = 0; i < 700; i++) s.push(rec(1700000000 + i * 5, i), true);
  CHECK(s.count() == 700, "count %u", s.count());
  auto got = drain(s);
  CHECK(got.size() == 700, "drained %zu", got.size());
  bool ordered = true; for (size_t i = 0; i < got.size(); i++) if (got[i].ts != 1700000000 + i * 5 || got[i].e_lo != i) ordered = false;
  CHECK(ordered, "records come back oldest first and unchanged");
  CHECK(s.count() == 0 && fs.files.empty(), "all segment files deleted after the acks (%zu left)", fs.files.size());
}

static void test_batches_span_segments_and_partial_ack() {
  MemFs fs; OfflineStore s(fs_of(fs), 5000, 0); s.mount();
  for (uint32_t i = 0; i < 600; i++) s.push(rec(1700000000 + i, i), true);
  OfflineRec b[300];
  int n = s.peek(b, 100); CHECK(n == 100 && b[0].e_lo == 0 && b[99].e_lo == 99, "first batch");
  s.ack(70);
  n = s.peek(b, 300); CHECK(n == 300 && b[0].e_lo == 70, "after a partial ack the next record is #70, got %u", b[0].e_lo);
  CHECK(b[299].e_lo == 369, "a batch of 300 spans the 256 record segment boundary, last %u", b[299].e_lo);
  s.ack(300);
  CHECK(s.count() == 230, "count %u", s.count());
}

static void test_survives_reboot() {
  MemFs fs; { OfflineStore s(fs_of(fs), 5000, 0); s.mount(); for (uint32_t i = 0; i < 300; i++) s.push(rec(1700000000 + i, i), true); s.flush(); }
  OfflineStore s2(fs_of(fs), 5000, 0); s2.mount();
  CHECK(s2.count() == 300, "after reboot %u", s2.count());
  s2.push(rec(1700001000, 999), true); s2.flush();
  auto got = drain(s2);
  CHECK(got.size() == 301 && got.back().e_lo == 999 && got[0].e_lo == 0, "old and new records in order");
}

static void test_unflushed_batch_is_lost_only_up_to_the_batch_size() {
  MemFs fs; { OfflineStore s(fs_of(fs), 5000, 0); s.mount(); for (uint32_t i = 0; i < 25; i++) s.push(rec(1700000000 + i, i), true); }  // 20 written, 5 only in RAM
  OfflineStore s2(fs_of(fs), 5000, 0); s2.mount();
  CHECK(s2.count() == 20, "a power cut loses at most the RAM batch (%u kept of 25)", s2.count());
}

static void test_maintain_flushes_old_batch() {
  MemFs fs; OfflineStore s(fs_of(fs), 5000, 0); s.mount();
  s.maintain(1000); s.push(rec(1700000000, 1), true);
  s.maintain(1060); CHECK(fs.files.empty(), "a young batch stays in RAM");
  s.maintain(1121); CHECK(fs.files.size() == 1, "after 120 s it is written");
}

static void test_torn_write() {
  MemFs fs; OfflineStore s(fs_of(fs), 5000, 0); s.mount();
  for (uint32_t i = 0; i < 20; i++) s.push(rec(1700000000 + i, i), true);
  fs.tear_next_append = 10;                                              // half a record reaches flash, then the power goes
  for (uint32_t i = 20; i < 30; i++) s.push(rec(1700000000 + i, i), true);
  OfflineStore s2(fs_of(fs), 5000, 0); s2.mount();
  CHECK(s2.count() == 20, "torn record ignored, %u counted", s2.count());
  s2.push(rec(1700000100, 777), true); s2.flush();
  auto got = drain(s2);
  bool clean = got.size() == 21 && got[20].e_lo == 777 && got[20].ts == 1700000100;
  CHECK(clean, "the next record is not misaligned by the torn tail (%zu records)", got.size());
}

static void test_failed_append_keeps_the_batch() {
  MemFs fs; OfflineStore s(fs_of(fs), 5000, 0); s.mount();
  fs.fail_appends = 1;
  for (uint32_t i = 0; i < 10; i++) s.push(rec(1700000000 + i, i), true);   // the flush at 10 fails once
  CHECK(s.count() == 10, "batch still counted after a failed write (%u)", s.count());
  s.push(rec(1700000010, 10), true);
  CHECK(s.flush(), "retry succeeds");
  CHECK(s.count() == 11, "all 11 stored (%u)", s.count());
  auto got = drain(s);
  CHECK(got.size() == 11, "drained %zu", got.size());
}

static void test_full_drops_the_oldest() {
  MemFs fs; OfflineStore s(fs_of(fs), 1000, 0); s.mount();
  for (uint32_t i = 0; i < 3000; i++) s.push(rec(1700000000 + i, i), true);
  s.flush();
  CHECK(s.count() <= 1000 && s.count() >= 1000 - OS_SEG_RECORDS, "bounded at the limit (%u)", s.count());
  CHECK(s.dropped_old > 1900, "dropped %u", s.dropped_old);
  auto got = drain(s);
  CHECK(!got.empty() && got.back().e_lo == 2999, "the newest record is kept");
  bool contiguous = true; for (size_t i = 1; i < got.size(); i++) if (got[i].e_lo != got[i - 1].e_lo + 1) contiguous = false;
  CHECK(contiguous, "what is left is one contiguous recent span of %zu records", got.size());
}

static void test_low_flash_evicts() {
  MemFs fs; fs.capacity = 40000;
  OfflineStore s(fs_of(fs), 100000, 12000); s.mount();
  for (uint32_t i = 0; i < 3000; i++) s.push(rec(1700000000 + i, i), true);
  s.flush();
  CHECK(fs.used() <= fs.capacity, "never exceeds the flash (%zu of %zu)", fs.used(), fs.capacity);
  CHECK(f_free(&fs) >= 12000 - OS_SEG_RECORDS * 24, "keeps a free reserve (%zu)", f_free(&fs));
  auto got = drain(s);
  CHECK(!got.empty() && got.back().e_lo == 2999, "newest kept when flash runs low");
}

static void test_clock_not_known_then_known() {
  MemFs fs; OfflineStore s(fs_of(fs), 5000, 0); s.mount();
  for (uint32_t i = 0; i < 30; i++) s.push(rec(100 + i * 5), false);      // uptime 100 s .. 245 s, no clock
  s.flush();
  OfflineRec b[50];
  CHECK(s.peek(b, 50) == 0, "readings without a clock are never offered for upload");
  CHECK(s.unsynced() == 30, "30 waiting for the clock (%u)", s.unsynced());
  s.clock_synced(1764200000 + 300, 300);                                   // at uptime 300 s the real time is known
  CHECK(s.unsynced() == 0, "none waiting after the clock is set");
  auto got = drain(s);
  bool good = got.size() == 30;
  for (size_t i = 0; good && i < got.size(); i++) good = got[i].ts == 1764200000 + 100 + i * 5;
  CHECK(good, "timestamps are real: first %u expected %u", got.empty() ? 0 : got[0].ts, 1764200100u);
  CHECK(got.size() == 30 && got[0].i_ma == 5431 && got[0].v_dv == 2298, "other fields untouched");
}

static void test_mixed_synced_and_unsynced_keep_order() {
  MemFs fs; OfflineStore s(fs_of(fs), 5000, 0); s.mount();
  for (uint32_t i = 0; i < 5; i++) s.push(rec(1764100000 + i, 1000 + i), true);           // earlier, clock was known
  for (uint32_t i = 0; i < 5; i++) s.push(rec(50 + i, 2000 + i), false);                  // then lost, uptime based
  CHECK(s.count() == 10, "count");
  s.flush();
  OfflineRec b[50]; int n = s.peek(b, 50);
  CHECK(n == 5 && b[4].e_lo == 1004, "only the synced readings are offered (%d)", n);
  s.ack(n);
  s.clock_synced(1764200055, 55);
  for (uint32_t i = 0; i < 5; i++) s.push(rec(1764200060 + i, 3000 + i), true);
  auto got = drain(s);
  bool ordered = got.size() == 10;
  for (size_t i = 1; ordered && i < got.size(); i++) ordered = got[i].ts > got[i - 1].ts;
  CHECK(ordered, "10 readings, timestamps strictly increasing (%zu)", got.size());
  CHECK(got.size() == 10 && got[0].ts == 1764200050, "first retro-stamped time is %u", got.empty() ? 0 : got[0].ts);
}

static void test_unsynced_from_an_earlier_boot_are_dropped_with_a_count() {
  MemFs fs; { OfflineStore s(fs_of(fs), 5000, 0); s.mount();
    for (uint32_t i = 0; i < 8; i++) s.push(rec(1764100000 + i, i), true);
    for (uint32_t i = 0; i < 12; i++) s.push(rec(30 + i), false);
    s.flush(); }
  OfflineStore s2(fs_of(fs), 5000, 0); s2.mount();                      // power cut, rebooted before any time source
  CHECK(s2.count() == 8, "only the 8 with a real time survive (%u)", s2.count());
  CHECK(s2.dropped_unsynced == 12, "12 counted as lost to an unknown clock (%u)", s2.dropped_unsynced);
}

static void test_power_cut_during_clock_rewrite() {
  // Case A: temp file written, power cut before the rename. Case B: renamed, but the .u was not removed yet.
  for (int mode = 0; mode < 2; mode++) {
    MemFs fs; OfflineStore s(fs_of(fs), 5000, 0); s.mount();
    for (uint32_t i = 0; i < 6; i++) s.push(rec(10 + i), false);
    s.flush();
    std::string u = fs.files.begin()->first;                            // "q00000001.u"
    std::string base = u.substr(0, 9);
    if (mode == 0) fs.files[base + ".t"] = fs.files[u];                 // half-done: a temp copy next to the intact original
    else { auto v = fs.files[u]; for (size_t i = 0; i < v.size() / 24; i++) { OfflineRec r; memcpy(&r, &v[i * 24], 24); r.ts = 1764200000 + i; memcpy(&v[i * 24], &r, 24); } fs.files[base + ".q"] = v; }
    OfflineStore s2(fs_of(fs), 5000, 0); s2.mount();
    bool no_temp = true; for (auto &f : fs.files) if (f.first.size() > 2 && f.first.substr(f.first.size() - 2) == ".t") no_temp = false;
    CHECK(no_temp, "mode %d: leftover temp file removed", mode);
    if (mode == 0) CHECK(s2.dropped_unsynced == 6 && s2.count() == 0, "mode 0: the unsynced original is dropped like any earlier boot's (%u, %u)", s2.dropped_unsynced, s2.count());
    else { CHECK(s2.count() == 6 && fs.files.count(u) == 0, "mode 1: the finished copy is kept, the old one removed (%u)", s2.count()); }
  }
}

static void test_garbage_files_are_ignored() {
  MemFs fs; fs.files["buf.bin"] = std::vector<uint8_t>(240, 1); fs.files["other.txt"] = std::vector<uint8_t>(5, 2); fs.files["q0000zz01.q"] = std::vector<uint8_t>(48, 3);
  OfflineStore s(fs_of(fs), 5000, 0); s.mount();
  CHECK(s.count() == 0 && fs.files.size() == 3, "unrelated files are left alone");
}

static void test_acked_cursor_is_lost_on_reboot_and_only_repeats() {
  MemFs fs; { OfflineStore s(fs_of(fs), 5000, 0); s.mount(); for (uint32_t i = 0; i < 100; i++) s.push(rec(1700000000 + i, i), true); s.flush();
    OfflineRec b[40]; s.peek(b, 40); s.ack(40); }
  OfflineStore s2(fs_of(fs), 5000, 0); s2.mount();
  auto got = drain(s2);
  CHECK(got.size() == 100 && got[0].e_lo == 0 && got.back().e_lo == 99, "after a reboot the acknowledged part is sent again, nothing is missing (%zu)", got.size());
}

static void test_keeps_working_when_every_write_fails_then_recovers() {
  MemFs fs; OfflineStore s(fs_of(fs), 5000, 0); s.mount();
  fs.fail_appends = 1000;
  for (uint32_t i = 0; i < 100; i++) s.push(rec(1700000000 + i, i), true);     // flash refuses everything
  CHECK(s.count() == OS_PEND_MAX && s.dropped_lost == 100 - OS_PEND_MAX, "RAM stays bounded, oldest lost and counted (%u, %u)", s.count(), s.dropped_lost);
  fs.fail_appends = 0;
  for (uint32_t i = 100; i < 120; i++) s.push(rec(1700000000 + i, i), true);
  s.flush();
  auto got = drain(s);
  CHECK(!got.empty() && got.back().e_lo == 119, "newest data stored once flash works again");
}

int main() {
  test_order_across_segments();
  test_batches_span_segments_and_partial_ack();
  test_survives_reboot();
  test_unflushed_batch_is_lost_only_up_to_the_batch_size();
  test_maintain_flushes_old_batch();
  test_torn_write();
  test_failed_append_keeps_the_batch();
  test_full_drops_the_oldest();
  test_low_flash_evicts();
  test_clock_not_known_then_known();
  test_mixed_synced_and_unsynced_keep_order();
  test_unsynced_from_an_earlier_boot_are_dropped_with_a_count();
  test_power_cut_during_clock_rewrite();
  test_garbage_files_are_ignored();
  test_acked_cursor_is_lost_on_reboot_and_only_repeats();
  test_keeps_working_when_every_write_fails_then_recovers();
  printf("%d checks, %d failed\n", checks, failed);
  return failed ? 1 : 0;
}
