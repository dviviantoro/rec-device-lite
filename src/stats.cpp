#include "stats.h"
#include "app.h"
#include <Preferences.h>
#include <time.h>
#include <string.h>

struct DayRec { uint32_t day; float wh; };
struct Blob {
  uint32_t day;
  float hour_wh[24];
  DayRec daily[32];
  float peak_w;
  uint32_t peak_local;     // local seconds of day
};
static Blob B;
static double last_e = -1;
static float min_ring[60];
static float min_sum = 0;
static int min_n = 0;
static uint32_t pseudo_start_ms = 0;

static uint32_t cur_day() {
  if (!time_valid()) return 0;
  return (uint32_t)((time(nullptr) + g_cfg.tz_s) / 86400);
}
static int cur_hour() {
  if (!time_valid()) return (int)(((millis() - pseudo_start_ms) / 3600000UL) % 24);
  return (int)(((time(nullptr) + g_cfg.tz_s) % 86400) / 3600);
}
static float today_wh() { float s = 0; for (int i = 0; i < 24; i++) s += B.hour_wh[i]; return s; }

static void push_daily(uint32_t day, float wh) {
  if (day == 0 || wh <= 0) return;
  for (int i = 0; i < 32; i++) if (B.daily[i].day == day) { B.daily[i].wh = wh; return; }
  memmove(&B.daily[0], &B.daily[1], sizeof(DayRec) * 31);
  B.daily[31] = {day, wh};
}
static float daily_for(uint32_t day) {
  for (int i = 0; i < 32; i++) if (B.daily[i].day == day) return B.daily[i].wh;
  return 0;
}

void stats_begin() {
  pseudo_start_ms = millis();
  memset(&B, 0, sizeof B);
  Preferences p;
  if (p.begin("recstats", true)) {
    if (p.getBytesLength("b") == sizeof B) p.getBytes("b", &B, sizeof B);
    p.end();
  }
}

static void rollover_if_needed() {
  uint32_t d = cur_day();
  if (d == 0) return;
  if (B.day == 0) { B.day = d; return; }
  if (d != B.day) {
    push_daily(B.day, today_wh());
    memset(B.hour_wh, 0, sizeof B.hour_wh);
    B.peak_w = 0;
    B.day = d;
    stats_save();
  }
}

void stats_energy_was_reset() { last_e = -1; }

void stats_on_reading(float p, double e_wh) {
  rollover_if_needed();
  if (last_e >= 0 && e_wh >= last_e) {
    float d = (float)(e_wh - last_e);
    if (d < 5000) B.hour_wh[cur_hour()] += d;       // ignore absurd jumps
  }
  last_e = e_wh;
  if (p > B.peak_w) {
    B.peak_w = p;
    B.peak_local = time_valid() ? (uint32_t)((time(nullptr) + g_cfg.tz_s) % 86400) : 0;
  }
  min_sum += p;
  if (++min_n >= 60) {
    memmove(min_ring, min_ring + 1, sizeof(float) * 59);
    min_ring[59] = min_sum / min_n;
    min_sum = 0; min_n = 0;
  }
}

void stats_fill(UiModel &m) {
  for (int i = 0; i < 24; i++) m.bars_hour[i] = B.hour_wh[i] / 1000.0f;
  memcpy(m.bars_min, min_ring, sizeof min_ring);
  if (min_n > 0) m.bars_min[59] = min_sum / min_n;
  m.hour_now = cur_hour();
  m.e_today_kwh = today_wh() / 1000.0f;
  uint32_t d = cur_day();
  for (int i = 0; i < 7; i++) {
    uint32_t dd = d ? d - (6 - i) : 0;
    m.bars_day[i] = (i == 6) ? today_wh() / 1000.0f : daily_for(dd) / 1000.0f;
  }
  m.yesterday_kwh = d ? daily_for(d - 1) / 1000.0f : 0;
  float month = today_wh();
  if (d) {
    time_t t = (time_t)d * 86400; struct tm tm; gmtime_r(&t, &tm);
    for (int i = 0; i < 32; i++) {
      if (!B.daily[i].day || B.daily[i].day >= d) continue;
      time_t t2 = (time_t)B.daily[i].day * 86400; struct tm tm2; gmtime_r(&t2, &tm2);
      if (tm2.tm_year == tm.tm_year && tm2.tm_mon == tm.tm_mon) month += B.daily[i].wh;
    }
  }
  m.month_kwh = month / 1000.0f;
  m.peak_w = B.peak_w;
  snprintf(m.peak_time, sizeof m.peak_time, "%02u:%02u", (unsigned)(B.peak_local / 3600), (unsigned)((B.peak_local / 60) % 60));
}

void stats_save() {
  Preferences p;
  if (p.begin("recstats", false)) { p.putBytes("b", &B, sizeof B); p.end(); }
}
