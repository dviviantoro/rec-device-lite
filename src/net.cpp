// Wi-Fi supervision and HTTPS/HTTP upload with a flash-backed offline buffer.
#include "net.h"
#include "app.h"
#include "meter.h"
#include "i18n.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <SPIFFS.h>
#include <time.h>
#include <esp_timer.h>
#include "offline_store.h"

extern const uint8_t bundle_start[] asm("_binary_data_cert_x509_crt_bundle_bin_start");

#ifndef ALLOW_HTTP
#define ALLOW_HTTP 0
#endif

#define MAX_RECORDS 21000         // 1 hour at full rate plus 30 s steps afterwards: about 7 days, about 500 KB of the 896 KB partition
#define FLASH_RESERVE (48 * 1024) // SPIFFS needs free blocks to garbage collect: evict old data before this is used
#define FULL_RATE_RECORDS 720     // while offline, keep every reading for this many (1 hour at 5 s) ...
#define THIN_MS 30000             // ... then one every 30 s
#define BATCH 40
#define BATCHES_PER_CYCLE 4       // backlog catch-up: up to 160 readings per upload interval

static volatile NetStatus S;
static uint32_t last_push_ms = 0;
static uint32_t last_wifi_try = 0;
static uint32_t last_hello_try = 0;
static bool spiffs_ok = false;
static uint32_t dropped_bad = 0;

static uint32_t uptime_s() { return (uint32_t)(esp_timer_get_time() / 1000000ULL); }

// ------------------------------------------------------------------ offline store on SPIFFS
static String P(const char *n) { return String("/") + n; }
static void fs_list(void *, void (*cb)(void *, const char *), void *user) {
  File root = SPIFFS.open("/");
  if (!root) return;
  for (File f = root.openNextFile(); f; f = root.openNextFile()) {
    const char *n = f.name();
    cb(user, n[0] == '/' ? n + 1 : n);
  }
}
static int fs_size(void *, const char *n) {
  String p = P(n);
  if (!SPIFFS.exists(p)) return -1;
  File f = SPIFFS.open(p, "r");
  if (!f) return -1;
  int sz = f.size(); f.close();
  return sz;
}
static bool fs_append(void *, const char *n, const uint8_t *d, size_t len) {
  File f = SPIFFS.open(P(n), "a");
  if (!f) return false;
  size_t w = f.write(d, len); f.close();
  return w == len;
}
static int fs_read(void *, const char *n, size_t off, uint8_t *d, size_t len) {
  File f = SPIFFS.open(P(n), "r");
  if (!f) return -1;
  if (off && !f.seek(off)) { f.close(); return -1; }
  int r = f.read(d, len); f.close();
  return r;
}
static bool fs_write_new(void *, const char *n, const uint8_t *d, size_t len) {
  File f = SPIFFS.open(P(n), "w");
  if (!f) return false;
  size_t w = f.write(d, len); f.close();
  return w == len;
}
static bool fs_remove(void *, const char *n) { return SPIFFS.remove(P(n)); }
static bool fs_rename(void *, const char *a, const char *b) { return SPIFFS.rename(P(a), P(b)); }
static size_t fs_free(void *) { return SPIFFS.totalBytes() - SPIFFS.usedBytes(); }

static OfflineStore store(StoreFs{nullptr, fs_list, fs_size, fs_append, fs_read, fs_write_new, fs_remove, fs_rename, fs_free}, MAX_RECORDS, FLASH_RESERVE);

// ------------------------------------------------------------------ http
static bool url_ok(const char *url, char *err, size_t en) {
  bool https = strncmp(url, "https://", 8) == 0;
  bool http = strncmp(url, "http://", 7) == 0;
  if (!https && !http) { snprintf(err, en, "%s", tr("Server address is not valid")); return false; }
  if (http && !ALLOW_HTTP) { snprintf(err, en, "%s", tr("Plain http:// is not allowed in this build")); return false; }
  return true;
}
// returns HTTP status; <= 0 on transport failure
static int http_post(const char *base, const char *path, const char *key, const String &body, String *resp) {
  char err[64];
  if (!url_ok(base, err, sizeof err)) return -2;
  String url = String(base) + path;
  HTTPClient http;
  http.setConnectTimeout(6000);
  http.setTimeout(8000);
  int code;
  if (strncmp(base, "https://", 8) == 0) {
    WiFiClientSecure c;
    c.setCACertBundle(bundle_start);
    if (!http.begin(c, url)) return -1;
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Authorization", String("Bearer ") + key);
    code = http.POST(body);
    if (resp && code > 0) *resp = http.getString();
    http.end();
  } else {
    WiFiClient c;
    if (!http.begin(c, url)) return -1;
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Authorization", String("Bearer ") + key);
    code = http.POST(body);
    if (resp && code > 0) *resp = http.getString();
    http.end();
  }
  return code;
}

int net_hello(const char *url, const char *key, char *err, size_t errn) {
  err[0] = 0;
  if (!url_ok(url, err, errn)) return -2;
  char name[20]; device_name(name, sizeof name);
  String body = String("{\"id\":\"") + name + "\",\"fw\":\"" + FW_VERSION + "\"}";
  String resp;
  int code = http_post(url, "/hello", key, body, &resp);
  if (code >= 200 && code < 300) {
    int p = resp.indexOf("\"time\":");
    if (p >= 0 && !time_valid()) {
      long t = resp.substring(p + 7).toInt();
      if (t > 1700000000) { struct timeval tv = {t, 0}; settimeofday(&tv, NULL); }
    }
  } else if (code <= 0) {
    snprintf(err, errn, "%s", tr("The server did not answer"));
  } else if (code == 401 || code == 403) {
    snprintf(err, errn, "%s", tr("Key not recognised or revoked"));
  }
  return code;
}

void net_start_ntp() { configTime(g_cfg.tz_s, 0, "pool.ntp.org", "time.google.com"); }

// ------------------------------------------------------------------ upload
static String json_one(const OfflineRec &r, const char *name) {
  char b[220];
  snprintf(b, sizeof b,
           "{\"id\":\"%s\",\"ts\":%u,\"v\":%.1f,\"i\":%.3f,\"p\":%.1f,\"e_wh\":%llu,\"f\":%.1f,\"pf\":%.2f,\"fw\":\"%s\",\"rssi\":%d}",
           name, (unsigned)r.ts, r.v_dv / 10.0f, r.i_ma / 1000.0f, r.p_dw / 10.0f, (((unsigned long long)r.e_hi) << 32) | r.e_lo, r.f_dhz / 10.0f,
           r.pf_c / 100.0f, FW_VERSION, (int)r.rssi);
  return String(b);
}
// Sends stored readings oldest first. Returns false when the server cannot be reached or refuses us (keep everything).
static bool flush_backlog(const char *name) {
  for (int round = 0; round < BATCHES_PER_CYCLE; round++) {
    OfflineRec b[BATCH];
    int n = store.peek(b, BATCH);
    if (n == 0) return true;
    String body = "[";
    for (int i = 0; i < n; i++) { if (i) body += ","; body += json_one(b[i], name); }
    body += "]";
    int code = http_post(g_cfg.url, "/readings", g_cfg.key, body, nullptr);
    if (code >= 200 && code < 300) { store.ack(n); continue; }
    if (code == 400 || code == 413 || code == 422) {      // the server will never take this batch: do not let it block everything behind it
      dropped_bad += n;
      Serial.printf("[net] server rejected %d stored readings (HTTP %d), dropped; %u dropped so far\n", n, code, (unsigned)dropped_bad);
      store.ack(n);
      continue;
    }
    return false;                                         // no answer, 401/403, 5xx: try again later
  }
  return true;
}

static void push_task(void *) {
  char name[20]; device_name(name, sizeof name);
  uint32_t next = millis() + 2000;
  bool was_wifi = false;
  bool clock_done = false;
  uint32_t offline_n = 0;             // readings kept since the last successful upload
  uint32_t last_store_ms = 0;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(500));
    uint32_t now = millis();
    bool w = WiFi.status() == WL_CONNECTED;
    S.wifi = w;
    if (!w) {
      S.server = false;
      if (now - last_wifi_try > 10000) { last_wifi_try = now; WiFi.disconnect(); WiFi.begin(g_cfg.ssid, g_cfg.psk); }
      int left = 10 - (int)((now - last_wifi_try) / 1000);
      S.retry_secs = left < 0 ? 0 : left;
    } else {
      S.rssi = WiFi.RSSI();
      snprintf((char *)S.ip, sizeof S.ip, "%s", WiFi.localIP().toString().c_str());
      if (!was_wifi) last_hello_try = 0;
    }
    was_wifi = w;
    store.maintain(uptime_s());
    if (!clock_done && time_valid()) {                     // readings taken before the clock was set get their real time now
      clock_done = true;
      store.clock_synced((uint32_t)time(nullptr), uptime_s());
      Serial.printf("[net] clock set, %u readings queued, %u lost earlier to an unknown clock\n", (unsigned)store.count(), (unsigned)store.dropped_unsynced);
    }
    S.queued = (int)store.count();
    S.storage_pct = (int)(store.count() * 100 / MAX_RECORDS);
    S.last_push_s = last_push_ms ? (int)((now - last_push_ms) / 1000) : -1;

    if (w && !S.server && now - last_hello_try > 15000) {
      last_hello_try = now;
      char err[64];
      int c = net_hello(g_cfg.url, g_cfg.key, err, sizeof err);
      if (c >= 200 && c < 300) S.server = true;
      Serial.printf("[net] hello -> %d %s\n", c, err);
    }

    if ((int32_t)(now - next) >= 0) {
      next = now + (uint32_t)g_cfg.interval_s * 1000;
      bool backlog_ok = true;
      if (w && S.server && time_valid()) {           // catch up first, also while the meter is not answering
        backlog_ok = flush_backlog(name);
        if (!backlog_ok) S.server = false;
      }
      MeterReading m = meter_get();
      if (!m.ok) continue;                           // never upload stale or invented numbers
      OfflineRec r{};
      bool clk = time_valid();
      r.ts = clk ? (uint32_t)time(nullptr) : uptime_s();      // without a clock the store keeps the uptime and fixes it later
      r.i_ma = (uint32_t)(m.i * 1000);
      r.p_dw = (int32_t)lroundf(m.p * 10.0f);
      uint64_t e = m.e_wh > 0 ? (uint64_t)(m.e_wh + 0.5) : 0;
      r.e_lo = (uint32_t)e;
      r.e_hi = (uint16_t)(e >> 32);
      r.v_dv = (uint16_t)(m.v * 10);
      r.f_dhz = (uint16_t)(m.f * 10);
      r.pf_c = (uint8_t)(m.pf * 100);
      r.rssi = (int8_t)(w ? WiFi.RSSI() : 0);
      bool sent = false;
      if (w && S.server && clk && backlog_ok) {
        int code = http_post(g_cfg.url, "/readings", g_cfg.key, json_one(r, name), nullptr);
        if (code >= 200 && code < 300) { sent = true; last_push_ms = millis(); offline_n = 0; }
        else { S.server = false; Serial.printf("[net] push failed: %d\n", code); }
      }
      if (!sent) {                                    // keep it for later: every reading for the first hour, then one per 30 s
        if (offline_n < FULL_RATE_RECORDS || now - last_store_ms >= THIN_MS) { store.push(r, clk); last_store_ms = now; }
        offline_n++;
      }
    }
  }
}

void net_begin_run() {
  spiffs_ok = SPIFFS.begin(true);
  if (spiffs_ok) {
    SPIFFS.remove("/buf.bin");                     // the first firmware's single-file buffer: its format has no way to repair timestamps
    SPIFFS.remove("/buf.tmp");
    store.mount();
    Serial.printf("[net] offline store: %u readings, %u lost to an unknown clock earlier\n", (unsigned)store.count(), (unsigned)store.dropped_unsynced);
  }
  S.last_push_s = -1;
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(g_cfg.ssid, g_cfg.psk);
  last_wifi_try = millis();
  net_start_ntp();
  xTaskCreatePinnedToCore(push_task, "push", 12288, NULL, 1, NULL, 0);
}

NetStatus net_status() {
  NetStatus n;
  memcpy(&n, (const void *)&S, sizeof n);
  return n;
}
