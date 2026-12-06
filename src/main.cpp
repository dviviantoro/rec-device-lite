// REC energy monitor (ESP32-3248S035): PZEM readings on a 3.5" touch screen, uploaded over Wi-Fi.
// Boot: no saved settings -> SETUP mode (Bluetooth pairing, screens P1-P6);
//       saved settings    -> RUN mode (Bluetooth memory released, screens M1-M8).
#include <Arduino.h>
#include <WiFi.h>
#include <esp_bt.h>
#include "app.h"
#include "display.h"
#include "led.h"
#include "meter.h"
#include "net.h"
#include "prov.h"
#include "stats.h"
#include "i18n.h"
#include "ui/ui.h"

// Keep the Bluetooth controller memory available in SETUP (Arduino would release it at startup otherwise).
extern "C" bool btInUse() { return true; }

static bool setup_mode = false;
static uint32_t last_act = 0;
static bool dimmed = false;
static int pin_wrong = 0;
static uint32_t pin_lock_until = 0;

// ------------------------------------------------------------------ UI actions
static void act_touch() { last_act = millis(); }
static void act_continue_offline() {
  g_ui.offline_mode = true;
  setup_mode = false;
  led_set(LED_OFFLINE);
  ui_show(SCR_LIVE);
}
static void act_set_lang(int l) {
  g_cfg.lang = l;
  cfg_save_lang(l);
  g_ui.lang = l;
  ui_show(ui_current());
}
static bool act_pin_enter(const char *pin) {
  if (millis() < pin_lock_until) return false;
  if (cfg_check_pin(pin)) { pin_wrong = 0; g_ui.pin_tries_left = 3; return true; }
  pin_wrong++;
  g_ui.pin_tries_left = 3 - pin_wrong;
  if (pin_wrong >= 3) { pin_lock_until = millis() + 60000; pin_wrong = 0; g_ui.pin_tries_left = 3; }
  return false;
}
static void act_reset_energy() { meter_reset_energy(); stats_energy_was_reset(); }
static void act_repair() {
  cfg_erase_credentials();
  Serial.println("[app] credentials erased, restarting into SETUP");
  delay(200);
  ESP.restart();
}
static void act_brightness(int pct) {
  cfg_save_brightness(pct);
  g_ui.brightness = pct;
  display_set_brightness(pct);
}

// ------------------------------------------------------------------ model sync
static void sync_model() {
  uint32_t now = millis();
  clock_text(g_ui.clock, sizeof g_ui.clock);
  g_ui.pin_lock_secs = now < pin_lock_until ? (int)((pin_lock_until - now) / 1000) + 1 : 0;
  g_ui.uptime_s = now / 1000;
  g_ui.heap_kb = ESP.getFreeHeap() / 1024;
  g_ui.brightness = g_cfg.brightness;
  g_ui.pin_set = g_cfg.pin_hash[0] != 0;
  g_ui.lang = g_cfg.lang;
  if (setup_mode) return;                                  // pairing screens are driven by prov.cpp

  MeterReading m = meter_get();
  g_ui.meter_ok = m.ok;
  g_ui.meter_seen = m.seen;
  g_ui.meter_fault_secs = meter_fail_secs();
  if (m.ok) {
    g_ui.v = m.v; g_ui.i = m.i; g_ui.p = m.p; g_ui.f = m.f; g_ui.pf = m.pf;
    g_ui.e_total_kwh = m.e_wh / 1000.0f;
  }
  g_ui.limit_w = g_cfg.limit_w;
  if (!g_ui.offline_mode) {
    NetStatus n = net_status();
    g_ui.wifi_ok = n.wifi;
    g_ui.server_ok = n.server;
    g_ui.rssi = n.rssi;
    snprintf(g_ui.ip, sizeof g_ui.ip, "%s", n.ip);
    g_ui.queued = n.queued;
    g_ui.storage_pct = n.storage_pct;
    g_ui.retry_secs = n.retry_secs;
    g_ui.last_push_s = n.last_push_s < 0 ? 0 : n.last_push_s;
    snprintf(g_ui.ssid, sizeof g_ui.ssid, "%s", g_cfg.ssid);
    snprintf(g_ui.site, sizeof g_ui.site, "%s", g_cfg.site[0] ? g_cfg.site : g_ui.dev_name);
    const char *h = strstr(g_cfg.url, "://");
    h = h ? h + 3 : g_cfg.url;
    snprintf(g_ui.server_host, sizeof g_ui.server_host, "%s", h);
    char *sl = strchr(g_ui.server_host, '/');
    if (sl) *sl = 0;
  } else {
    g_ui.wifi_ok = g_ui.server_ok = false;
    snprintf(g_ui.site, sizeof g_ui.site, "%s", g_ui.dev_name);
    snprintf(g_ui.ssid, sizeof g_ui.ssid, "-");
    snprintf(g_ui.server_host, sizeof g_ui.server_host, "-");
    snprintf(g_ui.ip, sizeof g_ui.ip, "-");
  }
  stats_fill(g_ui);
}

static void update_led() {
  if (setup_mode) return;                                  // prov.cpp owns the LED during pairing
  if (!g_ui.meter_ok && g_ui.meter_fault_secs >= 5) led_set(LED_FAULT);
  else if (g_ui.offline_mode || !g_ui.wifi_ok || !g_ui.server_ok) led_set(LED_OFFLINE);
  else led_set(LED_ONLINE);
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.printf("\nREC energy monitor %s\n", FW_VERSION);
  led_begin();
  bool configured = cfg_load();
  stats_begin();
  setup_mode = !configured;
  i18n_set_lang(g_cfg.lang);

  display_begin();
  memset(&g_ui, 0, sizeof g_ui);
  device_name(g_ui.dev_name, sizeof g_ui.dev_name);
  chip_id(g_ui.chip_id, sizeof g_ui.chip_id);
  snprintf(g_ui.fw, sizeof g_ui.fw, "%s", FW_VERSION);
  g_ui.meter_addr = g_cfg.maddr;
  g_ui.meter_baud = g_cfg.mbaud;
  g_ui.trend_range = 1;
  g_ui.pin_tries_left = 3;
  g_ui.lang = g_cfg.lang;
  g_ui.limit_w = g_cfg.limit_w;
  g_ui.brightness = g_cfg.brightness;

  g_act.touch = act_touch;
  g_act.continue_offline = act_continue_offline;
  g_act.set_lang = act_set_lang;
  g_act.retry = prov_retry;
  g_act.back_to_pairing = prov_back_to_pairing;
  g_act.open_dashboard = prov_open_dashboard;
  g_act.pin_enter = act_pin_enter;
  g_act.reset_energy = act_reset_energy;
  g_act.repair = act_repair;
  g_act.set_brightness = act_brightness;

  ui_init();
  meter_begin();
  snprintf(g_ui.meter_name, sizeof g_ui.meter_name, "%s", meter_name());
  g_ui.meter_can_reset = meter_can_reset();
  display_set_brightness(g_cfg.brightness);

  if (setup_mode) {
    Serial.println("[boot] SETUP mode (nothing saved)");
    prov_begin();
  } else {
    Serial.println("[boot] RUN mode");
    esp_bt_controller_mem_release(ESP_BT_MODE_BTDM);       // hand the Bluetooth RAM back to Wi-Fi, TLS and LVGL
    net_begin_run();
    ui_show(SCR_LIVE);
  }
  Serial.printf("[boot] free heap %u\n", (unsigned)ESP.getFreeHeap());
  last_act = millis();
}

void loop() {
  static uint32_t t250 = 0, t1000 = 0, t300s = 0;
  uint32_t now = millis();
  display_tick();
  if (setup_mode) prov_tick();

  uint32_t lt = display_last_touch_ms();
  uint32_t act = lt > last_act ? lt : last_act;
  bool want_dim = !setup_mode && now - act > 60000;
  if (want_dim != dimmed) {
    dimmed = want_dim;
    display_set_brightness(dimmed ? 15 : g_cfg.brightness);
  }

  if (now - t250 >= 250) {
    t250 = now;
    sync_model();
    ui_refresh();
  }
  if (now - t1000 >= 1000) {
    t1000 = now;
    MeterReading m = meter_get();
    if (m.ok && m.seen) stats_on_reading(m.p, m.e_wh);
    update_led();
  }
  if (now - t300s >= 300000) { t300s = now; stats_save(); }
  led_tick();
  delay(5);
}
