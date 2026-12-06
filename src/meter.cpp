// PZEM-004T v3 over Modbus RTU (UART2). With -DMETER_SIM=1 a simulated meter is used instead.
#include "meter.h"
#include <math.h>

#define PZEM_RX 35        // input-only pin, fine for RX. Confirm on your board before wiring.
#define PZEM_TX 22
#define PZEM_ADDR 0xF8    // "any address": works with a single meter on the bus

static MeterReading g_r;
static SemaphoreHandle_t g_mx;
static volatile bool g_reset_req = false;

static uint16_t crc16(const uint8_t *d, size_t n) {
  uint16_t c = 0xFFFF;
  for (size_t i = 0; i < n; i++) {
    c ^= d[i];
    for (int b = 0; b < 8; b++) c = (c & 1) ? (c >> 1) ^ 0xA001 : c >> 1;
  }
  return c;
}

#if !defined(METER_SIM)
static bool poll(MeterReading &r) {
  uint8_t req[8] = {PZEM_ADDR, 0x04, 0x00, 0x00, 0x00, 0x0A, 0, 0};
  uint16_t c = crc16(req, 6);
  req[6] = c & 0xFF; req[7] = c >> 8;
  while (Serial2.available()) Serial2.read();
  Serial2.write(req, 8);
  uint8_t buf[25];
  size_t n = 0;
  uint32_t t0 = millis();
  while (n < 25 && millis() - t0 < 300) {
    if (Serial2.available()) buf[n++] = Serial2.read();
    else delay(2);
  }
  if (n != 25 || buf[1] != 0x04 || buf[2] != 0x14) return false;
  uint16_t rc = buf[23] | (buf[24] << 8);
  if (crc16(buf, 23) != rc) return false;
  auto reg = [&](int i) -> uint32_t { return (buf[3 + i * 2] << 8) | buf[4 + i * 2]; };
  r.v = reg(0) / 10.0f;
  r.i = ((reg(2) << 16) | reg(1)) / 1000.0f;
  r.p = ((reg(4) << 16) | reg(3)) / 10.0f;
  r.e_wh = (float)((reg(6) << 16) | reg(5));
  r.f = reg(7) / 10.0f;
  r.pf = reg(8) / 100.0f;
  r.alarm = reg(9);
  return true;
}
static bool do_reset() {
  uint8_t req[4] = {PZEM_ADDR, 0x42, 0, 0};
  uint16_t c = crc16(req, 2);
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
static float sim_e = 142600;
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
#if !defined(METER_SIM)
  Serial2.begin(9600, SERIAL_8N1, PZEM_RX, PZEM_TX);
#endif
  xTaskCreatePinnedToCore(task, "meter", 4096, NULL, 2, NULL, 1);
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
bool meter_reset_energy() { g_reset_req = true; return true; }
