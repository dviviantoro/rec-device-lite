#include "prov.h"
#include "app.h"
#include "net.h"
#include "led.h"
#include "meter_profiles.h"
#include "i18n.h"
#include "ui/ui.h"
#include <WiFi.h>
#include <ArduinoJson.h>
#include <protocomm.h>
#include <protocomm_ble.h>
#include <protocomm_security1.h>
#include <esp_bt.h>

// 128-bit service UUID, least significant byte first: e1c0ffee-5e1f-4b0a-9c3d-7a1b2c3d4e5f
static const uint8_t SVC_UUID[16] = {0x5f, 0x4e, 0x3d, 0x2c, 0x1b, 0x7a, 0x3d, 0x9c, 0x0a, 0x4b, 0x1f, 0x5e, 0xee, 0xff, 0xc0, 0xe1};
#define SVC_UUID_STR "e1c0ffee-5e1f-4b0a-9c3d-7a1b2c3d4e5f"

#define PAIR_WINDOW_S 300
#define JOIN_TIMEOUT_MS 20000

static protocomm_t *pc = nullptr;
static char pop_buf[8];
static protocomm_security_pop_t pop_t;
static char dev[20];

static ProvPhase phase = PP_ADVERT;
static uint32_t phase_ms = 0, pair_start_ms = 0, last_cmd_ms = 0;

// staged by the BLE task, consumed by prov_tick() on the main task
static Config st;
static volatile bool have_set = false, hello_req = false, commit_req = false, retry_req = false, scan_req = false;
static char phone[24] = "";
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

// reported through "status"
static volatile int rep_step = 0;
static char rep_state[16] = "idle";
static char rep_err[80] = "";
static char rep_code[40] = "";
static volatile int rep_http = 0;
static char rep_ip[16] = "";
static volatile int rep_rssi = 0;

// scan
struct ScanNet { char ssid[33]; int rssi; int enc; };
static ScanNet nets[12];
static int net_n = 0;
static volatile int scan_state = 0;        // 0 idle, 1 scanning, 2 done

static int join_step = 0;
static uint32_t join_ms = 0, step_ms = 0;
static volatile int hello_result = -999;   // set by the hello task
static char hello_err[80];
static int last_disc_reason = 0;
static uint32_t commit_at = 0;
static bool saved = false;
static volatile bool open_now = false;
static uint32_t recv_ms = 0;

static void new_pop() { snprintf(pop_buf, sizeof pop_buf, "%06u", (unsigned)(esp_random() % 1000000)); }
static void build_qr() {
  snprintf(g_ui.qr, sizeof g_ui.qr, "{\"ver\":\"v1\",\"name\":\"%s\",\"pop\":\"%s\",\"transport\":\"ble\",\"svc\":\"%s\"}", dev, pop_buf, SVC_UUID_STR);
  snprintf(g_ui.pop, sizeof g_ui.pop, "%s", pop_buf);
}

// ------------------------------------------------------------------ the "rec-cfg" endpoint (runs on the BLE task)
static esp_err_t reply(uint8_t **out, ssize_t *outl, const String &s) {
  *outl = s.length();
  *out = (uint8_t *)malloc(*outl);
  if (!*out) return ESP_ERR_NO_MEM;
  memcpy(*out, s.c_str(), *outl);
  return ESP_OK;
}
static void copy(char *dst, size_t n, JsonVariantConst v) {
  const char *s = v.as<const char *>();
  snprintf(dst, n, "%s", s ? s : "");
}

static esp_err_t rec_cfg(uint32_t, const uint8_t *in, ssize_t inl, uint8_t **out, ssize_t *outl, void *) {
  JsonDocument d;
  String r;
  if (deserializeJson(d, (const char *)in, inl)) { r = "{\"ok\":false,\"err\":\"json\"}"; return reply(out, outl, r); }
  const char *cmd = d["cmd"] | "";
  last_cmd_ms = millis();
  JsonDocument o;
  if (!strcmp(cmd, "hello")) {
    portENTER_CRITICAL(&mux);
    snprintf(phone, sizeof phone, "%s", (const char *)(d["phone"] | "Phone"));
    portEXIT_CRITICAL(&mux);
    hello_req = true;
    o["ok"] = true; o["name"] = dev; o["fw"] = FW_VERSION; o["v"] = 1;
  } else if (!strcmp(cmd, "scan")) {
    scan_req = true;
    o["ok"] = true;
  } else if (!strcmp(cmd, "scan_result")) {
    o["done"] = scan_state == 2;
    JsonArray a = o["nets"].to<JsonArray>();
    if (scan_state == 2) for (int i = 0; i < net_n; i++) {
      JsonObject n = a.add<JsonObject>();
      n["ssid"] = nets[i].ssid; n["rssi"] = nets[i].rssi; n["enc"] = nets[i].enc;
    }
  } else if (!strcmp(cmd, "set")) {
    Config c; memset(&c, 0, sizeof c);
    copy(c.ssid, sizeof c.ssid, d["ssid"]);
    copy(c.psk, sizeof c.psk, d["psk"]);
    copy(c.key, sizeof c.key, d["key"]);
    copy(c.url, sizeof c.url, d["url"]);
    copy(c.site, sizeof c.site, d["site"]);
    c.limit_w = d["limit_w"] | 4400;
    c.tz_s = d["tz_s"] | (7 * 3600);
    c.interval_s = d["interval_s"] | 5;
    c.lang = (strcmp(d["lang"] | "en", "id") == 0) ? 1 : 0;
    c.brightness = 70;
    // energy meter: optional, defaults to the PZEM. Unknown profile or bad serial settings are refused, not guessed.
    const char *mkey = d["meter"] | "pzem";
    const MeterProfile *mp = mp_find(mkey);
    snprintf(c.meter, sizeof c.meter, "%s", mp ? mkey : "pzem");
    c.maddr = mp ? (uint8_t)(d["maddr"] | (int)mp->addr_def) : 0xF8;
    c.mbaud = mp ? (uint32_t)(d["mbaud"] | (int)mp->baud_def) : 9600;
    c.mpar = mp ? (uint8_t)(d["mpar"] | (int)mp->par_def) : 0;
    bool baud_ok = c.mbaud == 1200 || c.mbaud == 2400 || c.mbaud == 4800 || c.mbaud == 9600 || c.mbaud == 19200 ||
                   c.mbaud == 38400 || c.mbaud == 57600 || c.mbaud == 115200;
    const char *pin = d["pin"] | "";
    long ts = d["ts"] | 0L;
    if (!c.ssid[0] || !c.key[0] || !c.url[0]) {
      o["ok"] = false; o["err"] = "ssid, key and url are required";
    } else if (!mp) {
      o["ok"] = false; o["err"] = "unknown meter";
    } else if (c.maddr < 1 || c.maddr > 248 || !baud_ok || c.mpar > 3) {
      o["ok"] = false; o["err"] = "meter address 1-248, baud 1200-115200, parity 0-3";
    } else if (pin[0] && strlen(pin) != 6) {
      o["ok"] = false; o["err"] = "pin must be 6 digits";
    } else {
      if (ts > 1700000000) { struct timeval tv = {ts, 0}; settimeofday(&tv, NULL); }
      cfg_set_pin(pin);                         // fills g_cfg.pin_* ; copied into the staged config below
      snprintf(c.pin_salt, sizeof c.pin_salt, "%s", g_cfg.pin_salt);
      snprintf(c.pin_hash, sizeof c.pin_hash, "%s", g_cfg.pin_hash);
      c.configured = true;
      portENTER_CRITICAL(&mux);
      st = c;
      portEXIT_CRITICAL(&mux);
      have_set = true;
      o["ok"] = true;
    }
  } else if (!strcmp(cmd, "meters")) {          // list of supported meters with their default serial settings
    JsonArray a = o["meters"].to<JsonArray>();
    for (int i = 0; i < mp_count(); i++) {
      const MeterProfile *m = mp_at(i);
      JsonObject e = a.add<JsonObject>();
      e["key"] = m->key; e["name"] = m->name; e["addr"] = m->addr_def; e["baud"] = m->baud_def; e["par"] = m->par_def;
    }
  } else if (!strcmp(cmd, "status")) {
    o["state"] = rep_state; o["step"] = (int)rep_step; o["err"] = rep_err; o["code"] = rep_code;
    o["http"] = (int)rep_http; o["ip"] = rep_ip; o["rssi"] = (int)rep_rssi;
  } else if (!strcmp(cmd, "commit")) {
    commit_req = true;
    o["ok"] = true;
  } else if (!strcmp(cmd, "retry")) {
    retry_req = true;
    o["ok"] = true;
  } else {
    o["ok"] = false; o["err"] = "unknown command";
  }
  serializeJson(o, r);
  return reply(out, outl, r);
}

// ------------------------------------------------------------------ main-task state machine
static void set_phase(ProvPhase p) {
  phase = p;
  phase_ms = millis();
  switch (p) {
    case PP_ADVERT: led_set(LED_PAIRING); ui_show(SCR_PAIR); break;
    case PP_CONNECTED: led_set(LED_LINKED); ui_show(SCR_CONNECTED); break;
    case PP_JOINING: led_set(LED_JOINING); ui_show(SCR_JOINING); break;
    case PP_READY: led_set(LED_ONLINE); ui_show(SCR_READY); break;
    case PP_WIFI_FAIL: led_set(LED_ERROR); ui_show(SCR_WIFI_FAIL); break;
    case PP_KEY_FAIL: led_set(LED_ERROR); ui_show(SCR_KEY_FAIL); break;
  }
}
static void mirror_staged_to_ui() {
  snprintf(g_ui.ssid, sizeof g_ui.ssid, "%s", st.ssid);
  size_t kl = strlen(st.key);
  snprintf(g_ui.key_tail, sizeof g_ui.key_tail, "%s", kl > 4 ? st.key + kl - 4 : st.key);
  const char *h = strstr(st.url, "://");
  h = h ? h + 3 : st.url;
  snprintf(g_ui.server_host, sizeof g_ui.server_host, "%s", h);
  char *slash = strchr(g_ui.server_host, '/');
  if (slash) *slash = 0;
  snprintf(g_ui.site, sizeof g_ui.site, "%s", st.site);
  g_ui.limit_w = st.limit_w;
  g_ui.lang = st.lang;
}
static void rep(const char *state, int step) { snprintf(rep_state, sizeof rep_state, "%s", state); rep_step = step; }

static void begin_join() {
  g_ui.join_step = 0;
  g_ui.err_http = 0;
  rep_err[0] = 0; rep_code[0] = 0; rep_http = 0;
  rep("joining", 0);
  saved = false; commit_req = false;
  join_step = 0; join_ms = step_ms = millis();
  last_disc_reason = 0;
  hello_result = -999;
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);
  delay(50);
  WiFi.begin(st.ssid, st.psk);
  set_phase(PP_JOINING);
}
static void fail_wifi(int reason) {
  const char *why = (reason == 201) ? tr("Network not found") : tr("Wrong password, or the network is out of range");
  snprintf(g_ui.err_reason, sizeof g_ui.err_reason, "%s", why);
  snprintf(g_ui.err_code, sizeof g_ui.err_code, "WIFI - reason %d", reason);
  snprintf(rep_err, sizeof rep_err, "%s", why);
  snprintf(rep_code, sizeof rep_code, "reason %d", reason);
  rep("wifi_fail", 0);
  WiFi.disconnect(true);
  set_phase(PP_WIFI_FAIL);
}
static void hello_task(void *) {
  hello_result = net_hello(st.url, st.key, hello_err, sizeof hello_err);
  vTaskDelete(NULL);
}

static void on_wifi_event(WiFiEvent_t ev, WiFiEventInfo_t info) {
  if (ev == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) last_disc_reason = info.wifi_sta_disconnected.reason;
}

void prov_begin() {
  device_name(dev, sizeof dev);
  new_pop();
  build_qr();
  pop_t.data = (const uint8_t *)pop_buf;
  pop_t.len = strlen(pop_buf);
  WiFi.mode(WIFI_STA);
  WiFi.onEvent(on_wifi_event);

  pc = protocomm_new();
  protocomm_set_security(pc, "prov-session", &protocomm_security1, &pop_t);
  protocomm_set_version(pc, "proto-ver", "v1.0");
  protocomm_add_endpoint(pc, "rec-cfg", rec_cfg, NULL);
  static protocomm_ble_name_uuid_t nu[] = {{"prov-session", 0xFF51}, {"proto-ver", 0xFF53}, {"rec-cfg", 0xFF54}};
  protocomm_ble_config_t cfg;
  memset(&cfg, 0, sizeof cfg);
  snprintf(cfg.device_name, sizeof cfg.device_name, "%s", dev);
  memcpy(cfg.service_uuid, SVC_UUID, 16);
  cfg.nu_lookup_count = 3;
  cfg.nu_lookup = nu;
  esp_err_t e = protocomm_ble_start(pc, &cfg);
  Serial.printf("[prov] BLE %s, name %s, pop %s, free heap %u\n", e == ESP_OK ? "started" : "FAILED", dev, pop_buf, (unsigned)ESP.getFreeHeap());
  pair_start_ms = millis();
  set_phase(PP_ADVERT);
}

ProvPhase prov_phase() { return phase; }

void prov_retry() { retry_req = true; }
void prov_back_to_pairing() {
  WiFi.disconnect(true);
  g_ui.recv_mask = 0;
  rep("idle", 0);
  pair_start_ms = millis();
  set_phase(PP_ADVERT);
}
void prov_open_dashboard() { open_now = true; }

static void finish_and_restart() {
  Serial.println("[prov] saved, restarting into RUN mode");
  if (pc) protocomm_ble_stop(pc);
  delay(200);
  ESP.restart();
}

void prov_tick() {
  uint32_t now = millis();

  // scan requests (async, polled by the app with "scan_result")
  if (scan_req) {
    scan_req = false;
    scan_state = 1;
    WiFi.scanNetworks(true);
  }
  if (scan_state == 1) {
    int n = WiFi.scanComplete();
    if (n >= 0) {
      net_n = 0;
      for (int i = 0; i < n && net_n < 12; i++) {
        String s = WiFi.SSID(i);
        if (s.length() == 0) continue;
        bool dup = false;
        for (int k = 0; k < net_n; k++) if (s == nets[k].ssid) dup = true;
        if (dup) continue;
        snprintf(nets[net_n].ssid, sizeof nets[net_n].ssid, "%s", s.c_str());
        nets[net_n].rssi = WiFi.RSSI(i);
        nets[net_n].enc = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
        net_n++;
      }
      WiFi.scanDelete();
      scan_state = 2;
    }
  }

  switch (phase) {
    case PP_ADVERT: {
      int left = PAIR_WINDOW_S - (int)((now - pair_start_ms) / 1000);
      if (left <= 0) {                                   // window closed: new code, start again
        new_pop(); pop_t.len = strlen(pop_buf); build_qr();
        pair_start_ms = now; left = PAIR_WINDOW_S;
        ui_show(SCR_PAIR);
      }
      g_ui.pair_secs_left = left;
      if (hello_req) {
        hello_req = false;
        portENTER_CRITICAL(&mux);
        snprintf(g_ui.phone, sizeof g_ui.phone, "%s", phone);
        portEXIT_CRITICAL(&mux);
        g_ui.recv_mask = 0;
        set_phase(PP_CONNECTED);
      }
      break;
    }
    case PP_CONNECTED:
      if (have_set) {
        have_set = false;
        portENTER_CRITICAL(&mux);
        Config c = st;
        portEXIT_CRITICAL(&mux);
        st = c;
        mirror_staged_to_ui();
        g_ui.recv_mask = 7;
        recv_ms = now;
        ui_show(SCR_CONNECTED);
      }
      if (g_ui.recv_mask == 7 && now - recv_ms > 600) { g_ui.recv_mask = 15; ui_show(SCR_CONNECTED); }
      if (g_ui.recv_mask == 15 && now - recv_ms > 1600) begin_join();
      if (now - last_cmd_ms > 120000 && g_ui.recv_mask == 0) prov_back_to_pairing();
      hello_req = false;
      break;
    case PP_JOINING: {
      int total = (int)((JOIN_TIMEOUT_MS + 12000 - (now - join_ms)) / 1000);
      g_ui.join_secs_left = total < 0 ? 0 : total;
      if (join_step == 0) {
        if (WiFi.status() == WL_CONNECTED) { join_step = 1; step_ms = now; g_ui.join_step = 1; rep("joining", 1); }
        else if (now - join_ms > JOIN_TIMEOUT_MS) fail_wifi(last_disc_reason ? last_disc_reason : 202);
        else if (WiFi.status() == WL_NO_SSID_AVAIL && now - join_ms > 6000) fail_wifi(201);
      }
      if (join_step == 1) {
        if (WiFi.localIP() != IPAddress(0, 0, 0, 0)) {
          snprintf(g_ui.ip, sizeof g_ui.ip, "%s", WiFi.localIP().toString().c_str());
          snprintf(rep_ip, sizeof rep_ip, "%s", g_ui.ip);
          g_ui.rssi = WiFi.RSSI(); rep_rssi = g_ui.rssi;
          join_step = 2; step_ms = now; g_ui.join_step = 2; rep("joining", 2);
          net_start_ntp();
          hello_result = -999;
          xTaskCreate(hello_task, "hello", 8192, NULL, 1, NULL);
        } else if (now - step_ms > 10000) {
          snprintf(g_ui.err_reason, sizeof g_ui.err_reason, "%s", tr("Could not get an IP address"));
          snprintf(g_ui.err_code, sizeof g_ui.err_code, "DHCP");
          snprintf(rep_err, sizeof rep_err, "%s", g_ui.err_reason);
          rep("wifi_fail", 0);
          set_phase(PP_WIFI_FAIL);
        }
      }
      if (join_step == 2 && now - step_ms > 700) { join_step = 3; g_ui.join_step = 3; rep("joining", 3); }
      if ((join_step == 2 || join_step == 3) && hello_result != -999) {
        int c = hello_result;
        if (c >= 200 && c < 300) {
          g_ui.join_step = 4; join_step = 4;
          rep("online", 4);
          g_ui.ready_secs_left = 3;
          g_ui.meter_ok = true;
          set_phase(PP_READY);
        } else {
          g_ui.err_http = c > 0 ? c : 0;
          rep_http = g_ui.err_http;
          snprintf(rep_err, sizeof rep_err, "%s", hello_err);
          snprintf(g_ui.err_reason, sizeof g_ui.err_reason, "%s", hello_err);
          rep("key_fail", 3);
          set_phase(PP_KEY_FAIL);
        }
      }
      break;
    }
    case PP_READY: {
      if (!saved && (commit_req || open_now || now - phase_ms > 10000)) {   // the app committed, or we do it ourselves
        g_cfg = st;
        g_cfg.configured = true;
        cfg_save();
        saved = true;
        commit_at = now;
      }
      if (saved && (open_now || now - commit_at >= 3000)) finish_and_restart();
      int left = saved ? 3 - (int)((now - commit_at) / 1000) : 3;
      g_ui.ready_secs_left = left < 0 ? 0 : left;
      break;
    }
    case PP_WIFI_FAIL:
    case PP_KEY_FAIL:
      if (have_set) {                                    // the app sent corrected settings
        have_set = false;
        portENTER_CRITICAL(&mux);
        Config c = st;
        portEXIT_CRITICAL(&mux);
        st = c;
        mirror_staged_to_ui();
        begin_join();
      } else if (retry_req) {
        retry_req = false;
        begin_join();
      }
      break;
  }
  if (phase != PP_WIFI_FAIL && phase != PP_KEY_FAIL) retry_req = false;
  if (phase != PP_READY) { commit_req = false; open_now = false; }
}
