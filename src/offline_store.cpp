#include "offline_store.h"
#include <stdio.h>
#include <string.h>

#define REC sizeof(OfflineRec)
#define PEND_MAX_AGE_S 120

static void seg_name(char *o, uint32_t seq, char kind) { snprintf(o, OS_NAME_MAX, "q%08x.%c", (unsigned)seq, kind); }

static bool parse_name(const char *n, uint32_t *seq, char *kind) {
  if (strlen(n) != 11 || n[0] != 'q' || n[9] != '.') return false;
  uint32_t v = 0;
  for (int i = 1; i <= 8; i++) {
    char c = n[i]; int d;
    if (c >= '0' && c <= '9') d = c - '0'; else if (c >= 'a' && c <= 'f') d = c - 'a' + 10; else return false;
    v = (v << 4) | (uint32_t)d;
  }
  char k = n[10];
  if (k != 'q' && k != 'u' && k != 't') return false;
  *seq = v; *kind = k;
  return true;
}

OfflineStore::OfflineStore(const StoreFs &fs, uint32_t max_records, size_t reserve_bytes)
    : fs_(fs), max_records_(max_records), reserve_(reserve_bytes) {}

void OfflineStore::remove_seg_file(const Seg &s) {
  char n[OS_NAME_MAX];
  seg_name(n, s.seq, s.uns ? 'u' : 'q');
  fs_.remove(fs_.ctx, n);
}

// ------------------------------------------------------------------------------------------------ mount
namespace {
struct Ent { uint32_t seq; char kind; bool dead; };
struct Collect { Ent e[256]; int n = 0; uint32_t max_seq = 0; };
void collect_cb(void *u, const char *name) {
  Collect *c = (Collect *)u;
  uint32_t seq; char kind;
  if (!parse_name(name, &seq, &kind)) return;
  if (seq > c->max_seq) c->max_seq = seq;
  if (c->n < 256) c->e[c->n++] = Ent{seq, kind, false};
}
}

void OfflineStore::mount() {
  nseg_ = 0; cur_off_ = 0; total_ = 0; npend_ = 0; head_torn_ = false;
  Collect c;
  fs_.list(fs_.ctx, collect_cb, &c);
  char n[OS_NAME_MAX];

  for (int i = 0; i < c.n; i++) if (c.e[i].kind == 't') {            // an interrupted rewrite: the original is still there
    seg_name(n, c.e[i].seq, 't'); fs_.remove(fs_.ctx, n); c.e[i].dead = true;
  }
  for (int i = 0; i < c.n; i++) if (c.e[i].kind == 'u' && !c.e[i].dead) {
    for (int j = 0; j < c.n; j++) if (c.e[j].kind == 'q' && c.e[j].seq == c.e[i].seq) {   // the rewrite finished, the old copy was not removed
      seg_name(n, c.e[i].seq, 'u'); fs_.remove(fs_.ctx, n); c.e[i].dead = true; break;
    }
  }
  for (int i = 0; i < c.n; i++) {
    if (c.e[i].dead) continue;
    if (c.e[i].kind == 'u') {                                         // from an earlier boot: its uptime clock is gone
      seg_name(n, c.e[i].seq, 'u');
      int sz = fs_.size(fs_.ctx, n);
      if (sz > 0) dropped_unsynced += (uint32_t)sz / REC;
      fs_.remove(fs_.ctx, n);
      continue;
    }
    seg_name(n, c.e[i].seq, 'q');
    int sz = fs_.size(fs_.ctx, n);
    if (sz < (int)REC) { if (sz >= 0) fs_.remove(fs_.ctx, n); continue; }
    if (nseg_ < OS_MAX_SEGS) segs_[nseg_++] = Seg{c.e[i].seq, (uint16_t)((uint32_t)sz / REC > OS_SEG_RECORDS ? OS_SEG_RECORDS : (uint32_t)sz / REC), false};
  }
  for (int i = 1; i < nseg_; i++) {                                    // ascending by sequence
    Seg k = segs_[i]; int j = i - 1;
    while (j >= 0 && segs_[j].seq > k.seq) { segs_[j + 1] = segs_[j]; j--; }
    segs_[j + 1] = k;
  }
  while (nseg_ > OS_MAX_SEGS - 1) evict_oldest();
  for (int i = 0; i < nseg_; i++) total_ += segs_[i].cnt;
  if (nseg_) {                                                         // a power cut can leave half a record at the end of the newest file
    char hn[OS_NAME_MAX]; seg_name(hn, segs_[nseg_ - 1].seq, 'q');
    int sz = fs_.size(fs_.ctx, hn);
    head_torn_ = sz >= 0 && ((uint32_t)sz % REC != 0 || (uint32_t)sz / REC > OS_SEG_RECORDS);
  }
  next_seq_ = c.max_seq + 1;
  while (total_ > max_records_) evict_oldest();
}

uint32_t OfflineStore::unsynced() const {
  uint32_t u = 0;
  for (int i = 0; i < nseg_; i++) if (segs_[i].uns) u += segs_[i].cnt;
  return u + (npend_ && !pend_synced_ ? (uint32_t)npend_ : 0);
}

// ------------------------------------------------------------------------------------------------ writing
void OfflineStore::evict_oldest() {
  if (nseg_ == 0) return;
  uint32_t gone = segs_[0].cnt - cur_off_;
  if (segs_[0].uns) dropped_unsynced += gone; else dropped_old += gone;
  total_ -= gone < total_ ? gone : total_;
  remove_seg_file(segs_[0]);
  for (int i = 1; i < nseg_; i++) segs_[i - 1] = segs_[i];
  nseg_--; cur_off_ = 0;
}

bool OfflineStore::roll(bool synced) {
  while (nseg_ > 0 && (total_ + OS_SEG_RECORDS > max_records_ || nseg_ >= OS_MAX_SEGS - 1 ||
                       fs_.free_bytes(fs_.ctx) < reserve_ + OS_SEG_RECORDS * REC))
    evict_oldest();
  segs_[nseg_++] = Seg{next_seq_++, 0, !synced};
  head_torn_ = false;
  return true;
}

bool OfflineStore::flush() {
  if (npend_ == 0) return true;
  bool need_new = nseg_ == 0 || segs_[nseg_ - 1].uns == pend_synced_ || segs_[nseg_ - 1].cnt + npend_ > OS_SEG_RECORDS || head_torn_;
  if (need_new) roll(pend_synced_);
  Seg &h = segs_[nseg_ - 1];
  char n[OS_NAME_MAX]; seg_name(n, h.seq, h.uns ? 'u' : 'q');
  bool ok = fs_.append(fs_.ctx, n, (const uint8_t *)pend_, (size_t)npend_ * REC);
  if (!ok && nseg_ > 1) {                                              // flash is full: make room by dropping the oldest data
    evict_oldest();
    Seg &h2 = segs_[nseg_ - 1];
    seg_name(n, h2.seq, h2.uns ? 'u' : 'q');
    ok = fs_.append(fs_.ctx, n, (const uint8_t *)pend_, (size_t)npend_ * REC);
  }
  if (!ok) {
    if (segs_[nseg_ - 1].cnt == 0) nseg_--;                            // the empty segment was never created
    else head_torn_ = true;                                            // part of it may have been written: do not append after it
    return false;                                                      // the batch stays in RAM and is tried again
  }
  Seg &t = segs_[nseg_ - 1];
  t.cnt = (uint16_t)(t.cnt + npend_);
  total_ += (uint32_t)npend_;
  npend_ = 0;
  return true;
}

bool OfflineStore::push(const OfflineRec &r, bool clock_known) {
  if (npend_ > 0 && pend_synced_ != clock_known) flush();
  if (npend_ >= OS_PEND_MAX && !flush()) {                              // a failed write is retried here; if it keeps failing, lose the oldest waiting one
    for (int i = 1; i < npend_; i++) pend_[i - 1] = pend_[i];
    npend_--; dropped_lost++;
  }
  if (npend_ == 0) { pend_synced_ = clock_known; pend_first_s_ = now_s_; }
  OfflineRec s = r;
  if (!clock_known) s.ts = (r.ts & 0x7fffffffu) | OS_UNSYNCED_FLAG;
  pend_[npend_++] = s;
  if (!clock_known) now_s_ = r.ts;                                      // uptime is the only clock available
  if (npend_ >= OS_PEND_MAX) return flush();
  return true;
}

void OfflineStore::maintain(uint32_t uptime_s) {
  now_s_ = uptime_s;
  if (npend_ > 0 && uptime_s - pend_first_s_ >= PEND_MAX_AGE_S) flush();
}

// ------------------------------------------------------------------------------------------------ reading back
int OfflineStore::peek(OfflineRec *out, int max) {
  flush();
  int got = 0;
  for (int i = 0; i < nseg_ && got < max && !segs_[i].uns; i++) {
    uint32_t start = i == 0 ? cur_off_ : 0;
    uint32_t want = segs_[i].cnt > start ? segs_[i].cnt - start : 0;
    if (want == 0) continue;
    if (want > (uint32_t)(max - got)) want = (uint32_t)(max - got);
    char n[OS_NAME_MAX]; seg_name(n, segs_[i].seq, 'q');
    int r = fs_.read(fs_.ctx, n, (size_t)start * REC, (uint8_t *)(out + got), (size_t)want * REC);
    if (r < (int)REC) {                                                 // unreadable: drop it rather than block the queue forever
      uint32_t gone = segs_[i].cnt - start;
      dropped_lost += gone; total_ -= gone < total_ ? gone : total_;
      if (i == 0) { remove_seg_file(segs_[0]); for (int k = 1; k < nseg_; k++) segs_[k - 1] = segs_[k]; nseg_--; cur_off_ = 0; i = -1; got = 0; continue; }
      break;
    }
    uint32_t have = (uint32_t)r / REC;
    got += (int)have;
    if (have < want) break;
  }
  return got;
}

void OfflineStore::ack(int n) {
  if (n <= 0) return;
  uint32_t left = (uint32_t)n;
  while (left > 0 && nseg_ > 0 && !segs_[0].uns) {
    uint32_t remain = segs_[0].cnt - cur_off_;
    if (left >= remain) {
      left -= remain; total_ -= remain < total_ ? remain : total_;
      remove_seg_file(segs_[0]);
      for (int i = 1; i < nseg_; i++) segs_[i - 1] = segs_[i];
      nseg_--; cur_off_ = 0;
    } else {
      cur_off_ += left; total_ -= left < total_ ? left : total_; left = 0;
    }
  }
}

// ------------------------------------------------------------------------------------------------ clock
void OfflineStore::clock_synced(uint32_t unix_now, uint32_t uptime_now) {
  flush();
  int64_t off = (int64_t)unix_now - (int64_t)uptime_now;
  for (int i = 0; i < nseg_; i++) {
    if (!segs_[i].uns) continue;
    char un[OS_NAME_MAX], qn[OS_NAME_MAX], tn[OS_NAME_MAX];
    seg_name(un, segs_[i].seq, 'u'); seg_name(qn, segs_[i].seq, 'q'); seg_name(tn, segs_[i].seq, 't');
    int r = fs_.read(fs_.ctx, un, 0, buf_, (size_t)segs_[i].cnt * REC);
    uint32_t n = r > 0 ? (uint32_t)r / REC : 0, keep = 0;
    OfflineRec *rs = (OfflineRec *)buf_;
    for (uint32_t k = 0; k < n; k++) {
      int64_t t = (int64_t)(rs[k].ts & 0x7fffffffu) + off;
      if (t < 1 || t > 0x7fffffffLL) continue;                          // cannot be a real time
      rs[k].ts = (uint32_t)t;
      if (keep != k) rs[keep] = rs[k];
      keep++;
    }
    uint32_t before = segs_[i].cnt;
    bool ok = keep > 0 && fs_.write_new(fs_.ctx, tn, buf_, (size_t)keep * REC) && fs_.rename(fs_.ctx, tn, qn);
    if (ok) fs_.remove(fs_.ctx, un);
    else { fs_.remove(fs_.ctx, tn); fs_.remove(fs_.ctx, un); keep = 0; }
    dropped_lost += before - keep;
    total_ -= before < total_ ? before : total_;
    total_ += keep;
    segs_[i].cnt = (uint16_t)keep;
    segs_[i].uns = false;
  }
  for (int i = 0; i < nseg_;) {                                         // a segment that lost everything leaves the list
    if (segs_[i].cnt == 0) {
      char n[OS_NAME_MAX]; seg_name(n, segs_[i].seq, 'q'); fs_.remove(fs_.ctx, n);
      for (int k = i + 1; k < nseg_; k++) segs_[k - 1] = segs_[k];
      nseg_--;
      if (i == 0) cur_off_ = 0;
    } else i++;
  }
}
