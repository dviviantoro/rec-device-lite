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

extern const uint8_t bundle_start[] asm("_binary_data_cert_x509_crt_bundle_bin_start");

#ifndef ALLOW_HTTP
#define ALLOW_HTTP 0
#endif

#pragma pack(push, 1)
struct Rec {
  uint32_t ts;
  uint32_t i_ma;
  int32_t  p_dw;       // 0.1 W, negative while exporting
  uint32_t e_lo;       // energy in Wh, low 32 bits
  uint16_t v_dv;       // 0.1 V
  uint16_t f_dhz;      // 0.1 Hz
  uint8_t  pf_c;       // 0.01
  int8_t   rssi;
  uint16_t e_hi;       // energy in Wh, bits 32 to 47: exact up to 2.8e14 Wh
};                     // 24 bytes
#pragma pack(pop)
static_assert(sizeof(Rec) == 24, "record size");

#define BUF_FILE "/buf.bin"
#define BUF_MAX_REC 3600          // about 5 hours at one record per 5 s (86 KB of the 128 KB partition)
#define BATCH 40

static volatile NetStatus S;
static uint32_t last_push_ms = 0;
static uint32_t last_wifi_try = 0;
static uint32_t last_hello_try = 0;
static bool spiffs_ok = false;

// ------------------------------------------------------------------ buffer
static int buf_count() {
  if (!spiffs_ok) return 0;
  File f = SPIFFS.open(BUF_FILE, "r");
  if (!f) return 0;
  int n = f.size() / sizeof(Rec);
  f.close();
  return n;
}
static void buf_compact() {          // drop every second record: keeps the whole time span at half resolution
  File in = SPIFFS.open(BUF_FILE, "r");
  File out = SPIFFS.open("/buf.tmp", "w");
  if (!in || !out) { if (in) in.close(); if (out) out.close(); return; }
  Rec r; int i = 0;
  while (in.read((uint8_t *)&r, sizeof r) == sizeof r) if ((i++ & 1) == 0) out.write((uint8_t *)&r, sizeof r);
  in.close(); out.close();
  SPIFFS.remove(BUF_FILE);
  SPIFFS.rename("/buf.tmp", BUF_FILE);
}
static void buf_append(const Rec &r) {
  if (!spiffs_ok) return;
  if (buf_count() >= BUF_MAX_REC) buf_compact();
  File f = SPIFFS.open(BUF_FILE, "a");
  if (f) { f.write((const uint8_t *)&r, sizeof r); f.close(); }
}
static void buf_drop_first(int n) {
  File in = SPIFFS.open(BUF_FILE, "r");
  if (!in) return;
  in.seek((size_t)n * sizeof(Rec));
  File out = SPIFFS.open("/buf.tmp", "w");
  uint8_t chunk[240];
  int got;
  while ((got = in.read(chunk, sizeof chunk)) > 0) out.write(chunk, got);
  in.close(); out.close();
  SPIFFS.remove(BUF_FILE);
  SPIFFS.rename("/buf.tmp", BUF_FILE);
}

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
static String json_one(const Rec &r, const char *name) {
  char b[220];
  snprintf(b, sizeof b,
           "{\"id\":\"%s\",\"ts\":%u,\"v\":%.1f,\"i\":%.3f,\"p\":%.1f,\"e_wh\":%llu,\"f\":%.1f,\"pf\":%.2f,\"fw\":\"%s\",\"rssi\":%d}",
           name, (unsigned)r.ts, r.v_dv / 10.0f, r.i_ma / 1000.0f, r.p_dw / 10.0f, (((unsigned long long)r.e_hi) << 32) | r.e_lo, r.f_dhz / 10.0f,
           r.pf_c / 100.0f, FW_VERSION, (int)r.rssi);
  return String(b);
}
static bool flush_backlog(const char *name) {
  int n = buf_count();
  if (n == 0) return true;
  int take = n > BATCH ? BATCH : n;
  File f = SPIFFS.open(BUF_FILE, "r");
  if (!f) return true;
  String body = "[";
  Rec r;
  for (int i = 0; i < take && f.read((uint8_t *)&r, sizeof r) == sizeof r; i++) {
    if (i) body += ",";
    body += json_one(r, name);
  }
  f.close();
  body += "]";
  int code = http_post(g_cfg.url, "/readings", g_cfg.key, body, nullptr);
  if (code >= 200 && code < 300) { buf_drop_first(take); return true; }
  return false;
}

static void push_task(void *) {
  char name[20]; device_name(name, sizeof name);
  uint32_t next = millis() + 2000;
  bool was_wifi = false;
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
    S.queued = buf_count();
    S.storage_pct = S.queued * 100 / BUF_MAX_REC;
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
      MeterReading m = meter_get();
      if (!m.ok) continue;                           // never upload stale or invented numbers
      Rec r{};
      r.ts = time_valid() ? (uint32_t)time(nullptr) : 0;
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
      if (w && S.server) {
        if (flush_backlog(name)) {
          int code = http_post(g_cfg.url, "/readings", g_cfg.key, json_one(r, name), nullptr);
          if (code >= 200 && code < 300) { sent = true; last_push_ms = millis(); }
          else { S.server = false; Serial.printf("[net] push failed: %d\n", code); }
        } else { S.server = false; }
      }
      if (!sent) buf_append(r);
    }
  }
}

void net_begin_run() {
  spiffs_ok = SPIFFS.begin(true);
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
