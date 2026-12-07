// Meter profiles and Modbus RTU framing/decoding. Pure C++: no Arduino or ESP-IDF includes,
// so the host tests in tools/ can compile it. Read-only: only function codes 03 and 04 are built.
#pragma once
#include <stddef.h>
#include <stdint.h>

enum MbFmt : uint8_t { MF_U16, MF_I16, MF_U32, MF_I32, MF_U64, MF_F32, MF_F64 };
enum MbAgg : uint8_t { AGG_NONE, AGG_SUM2, AGG_SUM3 };   // SUMn: n consecutive values of the same size added together (L1+L2+L3, or tariff 1 + tariff 2)

// value = raw * scale. Registers are the vendor's table addresses; the profile's addr_off is added on the wire.
struct MbField {
  uint16_t reg;
  MbFmt fmt;
  MbAgg agg;
  double scale;
};

struct MeterProfile {
  const char *key;          // stored in NVS and used by the app, for example "sdm630"
  const char *name;         // shown on screen
  uint8_t fc;               // 3 or 4
  bool lo_word_first;       // 32 and 64 bit values: least significant word first
  int8_t addr_off;          // added to the table register address to get the address on the wire
  uint8_t addr_def;
  uint32_t baud_def;
  uint8_t par_def;          // 0 8N1, 1 8E1, 2 8O1, 3 8N2
  uint8_t max_regs;         // registers per request the meter accepts
  uint8_t merge_gap;        // read across unlisted registers up to this size (0 = only touching fields)
  uint8_t min_count;        // read at least this many registers per request (the PZEM wants exactly 10)
  bool can_reset;           // meter energy can be reset over Modbus (PZEM only). Others are read only.
  bool pf_quadrant;         // power factor is quadrant coded (-2..2, Schneider iEM3x50): 1.2 means 0.8
  MbField v, i, p, f, pf;
  MbField e_wh;             // scale converts the raw value to Wh
};

struct MeterValues { double v, i, p, f, pf, e_wh; };

#define MB_BUF_REGS 48
#define MB_MAX_RANGES 6
struct MbRange {
  uint16_t start;           // table address of regs[0]
  uint8_t count;
  uint16_t regs[MB_BUF_REGS];
};

const MeterProfile *mp_find(const char *key);        // NULL if unknown
const MeterProfile *mp_at(int idx);                  // NULL past the end
int mp_count(void);

uint16_t mb_crc16(const uint8_t *d, size_t n);
size_t mb_build_read(uint8_t *out, uint8_t addr, uint8_t fc, uint16_t wire_reg, uint16_t count);   // 8 bytes
// 0 = ok. -1 too short, -2 bad CRC, -3 wrong address or function, -4 exception (code in *exc), -5 wrong length
int mb_parse_read(const uint8_t *buf, size_t n, uint8_t addr, uint8_t fc, uint16_t count, uint16_t *regs, uint8_t *exc);

int mb_plan(const MeterProfile &p, MbRange *out);    // number of ranges to read (start and count filled)
bool mb_decode(const MeterProfile &p, const MbRange *r, int nr, MeterValues *out);   // false if a field is missing or not finite
