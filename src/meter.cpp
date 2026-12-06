// Energy meter over Modbus RTU (UART2 + RS-485 module or the PZEM's own TTL serial).
// What is read and how it is decoded comes from the profile table in meter_profiles.cpp.
// The meters are only ever read (function 03 and 04), except the PZEM energy reset.
// With -DMETER_SIM=1 a simulated meter is used instead.
#include "meter.h"
#include "app.h"
#include "meter_profiles.h"
#include <math.h>

#define METER_RX 35       // input-only pin, fine for RX. Confirm on your board before wiring.
#define METER_TX 22       // use a TTL-to-RS-485 module with automatic direction control on these two pins

static MeterReading g_r;
static SemaphoreHandle_t g_mx;
static volatile bool g_reset_req = false;
static const MeterProfile *g_p = nullptr;
static uint8_t g_addr = 1;

#if !defined(METER_SIM)
static uint32_t serial_cfg(uint8_t par) {
  switch (par) {
    case 1: return SERIAL_8E1;
    case 2: return SERIAL_8O1;
    case 3: return SERIAL_8N2;
    default: return SERIAL_8N1;
  }
}

// One read request. Returns true with the registers filled.
static bool read_regs(uint16_t wire_reg, uint16_t count, uint16_t *regs) {
  uint8_t rq[8];
  mb_build_read(rq, g_addr, g_p->fc, wire_reg, count);
  while (Serial2.available()) Serial2.read();
  Serial2.write(rq, 8);
  Serial2.flush();
  uint8_t buf[5 + 2 * MB_BUF_REGS];
  size_t want = 5 + (size_t)count * 2, n = 0;
  uint32_t t0 = millis();
  uint32_t last_rx = t0;
  // wait for the full frame, or for a short exception frame (5 bytes) followed by silence
  while (millis() - t0 < 400 && n < sizeof buf) {
    if (Serial2.available()) { buf[n++] = Serial2.read(); last_rx = millis(); if (n >= want) break; }
    else {
      if (n >= 5 && millis() - last_rx > 15) break;
      delay(1);
    }
  }
  uint8_t exc = 0;
  int r = mb_parse_read(buf, n, g_addr, g_p->fc, count, regs, &exc);
  delay(5);                                          // inter-frame silence
  return r == 0;
}

static bool poll(MeterReading &r) {
  MbRange rg[MB_MAX_RANGES];
  int n = mb_plan(*g_p, rg);
  for (int k = 0; k < n; k++)
    if (!read_regs((uint16_t)(rg[k].start + g_p->addr_off), rg[k].count, rg[k].regs)) return false;
  MeterValues v;
  if (!mb_decode(*g_p, rg, n, &v)) return false;
  r.v = (float)v.v; r.i = (float)v.i; r.p = (float)v.p; r.f = (float)v.f; r.pf = (float)v.pf; r.e_wh = v.e_wh;
  r.alarm = 0;
  return true;
}

static bool do_reset() {                              // PZEM only: function 0x42 resets its energy counter
  if (!g_p->can_reset) return false;
  uint8_t req[4] = {g_addr, 0x42, 0, 0};
  uint16_t c = mb_crc16(req, 2);
  req[2] = c & 0xFF; req[3] = c >> 8;
  while (Serial2.available()) Serial2.read();
  Serial2.write(req, 4);
  uint32_t t0 = millis();
  size_t n = 0;
  uint8_t b[4];
  while (n < 4 && millis() - t0 < 300) { if (Serial2.available()) b[n++] = Serial2.read(); else delay(2); }
  return n == 4 && b[1] == 0x42;
}
#else
static double sim_e = 142600;
static bool poll(MeterReading &r) {
  float t = millis() / 1000.0f;
  float p = 1200 + 450 * sinf(t / 25.0f) + 80 * sinf(t / 3.1f);
  r.v = 229.8f + 1.5f * sinf(t / 40.0f);
  r.pf = 0.97f;
  r.i = p / (r.v * r.pf);
  r.p = p;
  r.f = 50.0f + 0.05f * sinf(t / 7.0f);
  sim_e += p / 3600.0f;
  r.e_wh = sim_e;
  r.alarm = 0;
  return true;
}
static bool do_reset() { sim_e = 0; return true; }
#endif

static void task(void *) {
  for (;;) {
    MeterReading n;
    xSemaphoreTake(g_mx, portMAX_DELAY);
    n = g_r;
    xSemaphoreGive(g_mx);
    if (g_reset_req) { do_reset(); g_reset_req = false; }
    bool ok = poll(n);
    uint32_t now = millis();
    if (ok) { n.ok = true; n.seen = true; n.last_ok_ms = now; n.fail_since_ms = 0; }
    else {
      if (n.fail_since_ms == 0) n.fail_since_ms = now;
      if (now - n.fail_since_ms >= 3000) n.ok = false;     // three seconds of silence is a fault
    }
    xSemaphoreTake(g_mx, portMAX_DELAY);
    g_r = n;
    xSemaphoreGive(g_mx);
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void meter_begin() {
  g_mx = xSemaphoreCreateMutex();
  memset(&g_r, 0, sizeof g_r);
  g_r.ok = true;                       // assume fine until the first poll fails
  g_p = mp_find(g_cfg.meter);
  if (!g_p) g_p = mp_find("pzem");
  g_addr = g_cfg.maddr;
#if !defined(METER_SIM)
  Serial2.begin(g_cfg.mbaud, serial_cfg(g_cfg.mpar), METER_RX, METER_TX);
  Serial2.setTimeout(50);
#endif
  Serial.printf("[meter] %s, address %u, %u baud, parity code %u\n", g_p->name, (unsigned)g_addr, (unsigned)g_cfg.mbaud, (unsigned)g_cfg.mpar);
  xTaskCreatePinnedToCore(task, "meter", 6144, NULL, 2, NULL, 1);
}
MeterReading meter_get() {
  MeterReading r;
  xSemaphoreTake(g_mx, portMAX_DELAY);
  r = g_r;
  xSemaphoreGive(g_mx);
  return r;
}
int meter_fail_secs() {
  MeterReading r = meter_get();
  if (r.ok || r.fail_since_ms == 0) return 0;
  return (int)((millis() - r.fail_since_ms) / 1000);
}
bool meter_can_reset() { return g_p && g_p->can_reset; }
bool meter_reset_energy() { if (!meter_can_reset()) return false; g_reset_req = true; return true; }
const char *meter_name() { return g_p ? g_p->name : "-"; }
