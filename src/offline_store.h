// Flash-backed queue for readings that could not be uploaded. Pure C++ (no Arduino or ESP-IDF includes), so the host
// tests in tools/ compile it against an in-memory file system.
//
// Layout: segment files "q<seq>.q", at most 256 records each, written append-only. The oldest segment is deleted when the
// queue is full or flash runs low, so the newest data is always kept. Readings taken before the clock was set are kept in
// "q<seq>.u" segments with their uptime in seconds, and get their real time once the clock is known (clock_synced).
#pragma once
#include <stddef.h>
#include <stdint.h>

#pragma pack(push, 1)
struct OfflineRec {
  uint32_t ts;         // unix seconds (uptime seconds | OS_UNSYNCED_FLAG inside the store while the clock is unknown)
  uint32_t i_ma;
  int32_t  p_dw;       // 0.1 W, negative while exporting
  uint32_t e_lo;       // energy in Wh, low 32 bits
  uint16_t v_dv;       // 0.1 V
  uint16_t f_dhz;      // 0.1 Hz
  uint8_t  pf_c;       // 0.01
  int8_t   rssi;
  uint16_t e_hi;       // energy in Wh, bits 32 to 47
};                     // 24 bytes
#pragma pack(pop)
static_assert(sizeof(OfflineRec) == 24, "record size");

#define OS_UNSYNCED_FLAG 0x80000000u
#define OS_SEG_RECORDS 256
#define OS_MAX_SEGS 128
#define OS_PEND_MAX 10
#define OS_NAME_MAX 16

// The file system the store sits on. Names have no directory part. All calls return failure instead of throwing.
struct StoreFs {
  void *ctx;
  void   (*list)(void *ctx, void (*cb)(void *user, const char *name), void *user);
  int    (*size)(void *ctx, const char *name);                                         // bytes, -1 if missing
  bool   (*append)(void *ctx, const char *name, const uint8_t *d, size_t n);           // creates the file if needed
  int    (*read)(void *ctx, const char *name, size_t off, uint8_t *d, size_t n);       // bytes read, -1 on error
  bool   (*write_new)(void *ctx, const char *name, const uint8_t *d, size_t n);        // create or replace
  bool   (*remove)(void *ctx, const char *name);
  bool   (*rename)(void *ctx, const char *from, const char *to);
  size_t (*free_bytes)(void *ctx);
};

class OfflineStore {
public:
  OfflineStore(const StoreFs &fs, uint32_t max_records, size_t reserve_bytes);

  void mount();                                    // after every boot: repairs leftovers, counts what is stored
  bool push(const OfflineRec &r, bool clock_known);// r.ts is unix time, or uptime seconds when !clock_known
  bool flush();                                    // writes the RAM batch to flash
  void maintain(uint32_t uptime_s);                // flushes a batch that has waited too long (power-cut loss limit)
  uint32_t count() const { return total_ + (uint32_t)npend_; }
  uint32_t unsynced() const;                       // readings still waiting for the clock

  int  peek(OfflineRec *out, int max);             // oldest first, only readings with a real time. Does not remove.
  void ack(int n);                                 // the first n readings from peek() were accepted by the server
  void clock_synced(uint32_t unix_now, uint32_t uptime_now);   // gives the waiting readings their real time

  // what was lost, for logs
  uint32_t dropped_old = 0;        // evicted to make room
  uint32_t dropped_unsynced = 0;   // taken in an earlier boot before the clock was ever set
  uint32_t dropped_lost = 0;       // could not be written or read back

private:
  struct Seg { uint32_t seq; uint16_t cnt; bool uns; };
  StoreFs fs_;
  uint32_t max_records_;
  size_t reserve_;
  Seg segs_[OS_MAX_SEGS];
  int nseg_ = 0;
  uint32_t cur_off_ = 0;           // records of segs_[0] already acknowledged
  uint32_t next_seq_ = 1;
  uint32_t total_ = 0;             // records in segs_ (minus cur_off_)
  bool head_torn_ = false;
  OfflineRec pend_[OS_PEND_MAX];
  int npend_ = 0;
  bool pend_synced_ = true;
  uint32_t pend_first_s_ = 0;
  uint32_t now_s_ = 0;
  uint8_t buf_[OS_SEG_RECORDS * sizeof(OfflineRec)];

  void evict_oldest();
  bool roll(bool synced);
  void remove_seg_file(const Seg &s);
};
