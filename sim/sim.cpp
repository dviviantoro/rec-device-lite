// Host-side UI simulator: renders every screen of src/ui/ui.cpp with LVGL into a framebuffer,
// writes PNG-able BMP contact sheets, and checks that no widget leaves its parent or the display.
#include <lvgl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/ui/ui.h"
#include "../src/i18n.h"

#define W 320
#define H 480
static lv_color_t fb[W * H];
static lv_disp_draw_buf_t draw_buf;
static lv_disp_drv_t drv;

static void flush_cb(lv_disp_drv_t *d, const lv_area_t *a, lv_color_t *px) {
  for (int y = a->y1; y <= a->y2; y++)
    for (int x = a->x1; x <= a->x2; x++) fb[y * W + x] = *px++;
  lv_disp_flush_ready(d);
}

// ------------------------------------------------------------ sample data
static void defaults(void) {
  memset(&g_ui, 0, sizeof g_ui);
  snprintf(g_ui.dev_name, sizeof g_ui.dev_name, "REC-A1B2");
  snprintf(g_ui.site, sizeof g_ui.site, "Workshop A");
  snprintf(g_ui.fw, sizeof g_ui.fw, "0.1.0");
  snprintf(g_ui.chip_id, sizeof g_ui.chip_id, "24:0A:C4:12:A1:B2");
  snprintf(g_ui.pop, sizeof g_ui.pop, "482913");
  snprintf(g_ui.qr, sizeof g_ui.qr, "{\"ver\":\"v1\",\"name\":\"REC-A1B2\",\"pop\":\"482913\",\"transport\":\"ble\"}");
  g_ui.pair_secs_left = 292;
  snprintf(g_ui.phone, sizeof g_ui.phone, "Pixel 8");
  snprintf(g_ui.ssid, sizeof g_ui.ssid, "Kantor_5G");
  snprintf(g_ui.ip, sizeof g_ui.ip, "192.168.1.42");
  snprintf(g_ui.server_host, sizeof g_ui.server_host, "api.example.com");
  snprintf(g_ui.key_tail, sizeof g_ui.key_tail, "7F2A");
  g_ui.rssi = -58;
  g_ui.join_secs_left = 17;
  g_ui.ready_secs_left = 3;
  g_ui.wifi_ok = g_ui.server_ok = g_ui.meter_ok = g_ui.meter_seen = true;
  g_ui.v = 229.8f; g_ui.i = 5.59f; g_ui.p = 1284; g_ui.f = 50.0f; g_ui.pf = 0.97f;
  g_ui.e_total_kwh = 142.6f; g_ui.e_today_kwh = 8.42f; g_ui.limit_w = 4400;
  float h[24] = {0.2f,0.2f,0.18f,0.2f,0.22f,0.3f,0.55f,0.9f,1.1f,1.2f,1.4f,1.3f,0.9f,0.7f,0.4f};
  memcpy(g_ui.bars_hour, h, sizeof h);
  for (int i = 0; i < 60; i++) g_ui.bars_min[i] = 900 + 400 * ((i * 7) % 11) / 10.0f;
  float d[7] = {9.2f, 10.4f, 8.8f, 11.2f, 7.9f, 10.1f, 8.42f};
  memcpy(g_ui.bars_day, d, sizeof d);
  g_ui.hour_now = 14; g_ui.yesterday_kwh = 10.1f; g_ui.month_kwh = 214; g_ui.peak_w = 2310;
  snprintf(g_ui.peak_time, sizeof g_ui.peak_time, "10:20");
  snprintf(g_ui.clock, sizeof g_ui.clock, "14:32");
  g_ui.brightness = 70; g_ui.pin_set = true; g_ui.pin_tries_left = 2;
  g_ui.meter_addr = 1; g_ui.meter_baud = 9600; snprintf(g_ui.meter_name, sizeof g_ui.meter_name, "Eastron SDM630"); g_ui.meter_can_reset = true; g_ui.uptime_s = 3 * 86400 + 4 * 3600; g_ui.heap_kb = 112;
  g_ui.last_push_s = 3; g_ui.storage_pct = 6;
  g_ui.trend_range = 1;
  g_ui.recv_mask = 7;
}

struct Scn { const char *name; ScreenId id; void (*setup)(void); };
static void s_pair(void) {}
static void s_conn(void) { g_ui.recv_mask = 7; }
static void s_conn2(void) { g_ui.recv_mask = 15; }
static void s_join(void) { g_ui.join_step = 1; }
static void s_ready(void) {}
static void s_wfail(void) {
  snprintf(g_ui.err_reason, sizeof g_ui.err_reason, "%s", tr("Wrong password, or the network is out of range"));
  snprintf(g_ui.err_code, sizeof g_ui.err_code, "AUTH_FAIL - reason 15 - signal -81 dBm");
}
static void s_kfail(void) { g_ui.err_http = 401; }
static void s_live(void) {}
static void s_trend0(void) { g_ui.trend_range = 0; }
static void s_trend1(void) { g_ui.trend_range = 1; }
static void s_trend2(void) { g_ui.trend_range = 2; }
static void s_fault(void) { g_ui.meter_ok = false; g_ui.meter_fault_secs = 12; g_ui.p = 0; }
static void s_offl(void) { g_ui.wifi_ok = false; g_ui.server_ok = false; g_ui.queued = 128; }
static void s_set(void) {}
static void s_info(void) {}
static void s_repair(void) {}
static void s_pin(void) { g_ui.pin_len = 4; }
static void s_big(void) { g_ui.p = 4400; g_ui.e_total_kwh = 12345.6f; g_ui.e_today_kwh = 99.99f; g_ui.v = 230.4f; }
static void s_long(void) {
  snprintf(g_ui.site, sizeof g_ui.site, "Gudang Utama Cabang Surabaya Timur 12");
  snprintf(g_ui.ssid, sizeof g_ui.ssid, "Kantor_Jaringan_Sangat_Panjang_5GHz_Lt3");
  snprintf(g_ui.server_host, sizeof g_ui.server_host, "ingest.perusahaan-energi-contoh.co.id");
  snprintf(g_ui.phone, sizeof g_ui.phone, "Samsung Galaxy S24 Ultra");
}

static const Scn SC[] = {
  {"p1-pair", SCR_PAIR, s_pair}, {"p2-connected", SCR_CONNECTED, s_conn}, {"p2b-connected", SCR_CONNECTED, s_conn2},
  {"p3-joining", SCR_JOINING, s_join}, {"p4-ready", SCR_READY, s_ready}, {"p5-wifi-fail", SCR_WIFI_FAIL, s_wfail},
  {"p6-key-fail", SCR_KEY_FAIL, s_kfail}, {"m1-live", SCR_LIVE, s_live}, {"m1b-live-big", SCR_LIVE, s_big},
  {"m2-trend-1h", SCR_TREND, s_trend0}, {"m2-trend-today", SCR_TREND, s_trend1}, {"m2-trend-7d", SCR_TREND, s_trend2},
  {"m3-fault", SCR_LIVE, s_fault}, {"m4-offline", SCR_LIVE, s_offl}, {"m5-settings", SCR_SETTINGS, s_set},
  {"m6-info", SCR_INFO, s_info}, {"m7-repair", SCR_REPAIR, s_repair}, {"m8-pin", SCR_PIN, s_pin},
};
static const int NSC = sizeof(SC) / sizeof(SC[0]);

// ------------------------------------------------------------ geometry checks
static int problems = 0;
static const char *cls(lv_obj_t *o) {
  if (lv_obj_check_type(o, &lv_label_class)) return "label";
  if (lv_obj_check_type(o, &lv_btnmatrix_class)) return "btnmatrix";
  if (lv_obj_check_type(o, &lv_arc_class)) return "arc";
  if (lv_obj_check_type(o, &lv_chart_class)) return "chart";
  if (lv_obj_check_type(o, &lv_bar_class)) return "bar";
  return "obj";
}
static void report(const char *scn, lv_obj_t *o, const char *why) {
  lv_area_t a; lv_obj_get_coords(o, &a);
  const char *txt = lv_obj_check_type(o, &lv_label_class) ? lv_label_get_text(o) : "";
  printf("  PROBLEM [%s] %s %s at (%d,%d)-(%d,%d) \"%.30s\"\n", scn, cls(o), why, a.x1, a.y1, a.x2, a.y2, txt);
  problems++;
}
static void check(const char *scn, lv_obj_t *o, lv_obj_t *parent, bool parent_scrolls) {
  lv_area_t a; lv_obj_get_coords(o, &a);
  if (a.x1 < 0 || a.y1 < 0 || a.x2 >= W || a.y2 >= H) {
    if (!parent_scrolls) report(scn, o, "outside the display");
  }
  if (parent && !parent_scrolls) {
    lv_area_t p; lv_obj_get_coords(parent, &p);
    if (a.x1 < p.x1 || a.x2 > p.x2 || a.y1 < p.y1 || a.y2 > p.y2) report(scn, o, "outside its parent");
  }
  if (lv_obj_check_type(o, &lv_label_class)) {
    // a label whose text is wider than a one-line box is truncated with "..." or wrapped; flag any that is not
    lv_label_long_mode_t m = lv_label_get_long_mode(o);
    if (m == LV_LABEL_LONG_CLIP || m == LV_LABEL_LONG_SCROLL || m == LV_LABEL_LONG_SCROLL_CIRCULAR) report(scn, o, "label clips");
    if (m == LV_LABEL_LONG_WRAP || m == LV_LABEL_LONG_DOT) {
      // text height beyond the box height means hidden text
      lv_point_t sz;
      const lv_font_t *f = lv_obj_get_style_text_font(o, 0);
      lv_txt_get_size(&sz, lv_label_get_text(o), f, 0, 0, lv_obj_get_content_width(o), LV_TEXT_FLAG_NONE);
      if (sz.y > lv_obj_get_content_height(o) + 1 && m == LV_LABEL_LONG_DOT) {
        // a DOT label shows "..." when the text does not fit; legitimate, but report so it can be reviewed
        printf("  note    [%s] label truncated with ... : \"%.40s\"\n", scn, lv_label_get_text(o));
      }
    }
  }
  bool scr = lv_obj_has_flag(o, LV_OBJ_FLAG_SCROLLABLE) && lv_obj_get_scroll_dir(o) != LV_DIR_NONE;
  uint32_t n = lv_obj_get_child_cnt(o);
  for (uint32_t i = 0; i < n; i++) check(scn, lv_obj_get_child(o, i), o, parent_scrolls || scr);
}

// ------------------------------------------------------------ output
static uint8_t *sheet = NULL;
static int sheet_w, sheet_h;
static void blit(int cx, int cy) {
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      lv_color_t c = fb[y * W + x];
      uint16_t v = c.full;
      uint8_t r = (v >> 11) & 31, g = (v >> 5) & 63, b = v & 31;
      uint8_t *p = sheet + ((cy + y) * sheet_w + (cx + x)) * 3;
      p[0] = (r << 3) | (r >> 2); p[1] = (g << 2) | (g >> 4); p[2] = (b << 3) | (b >> 2);
    }
}
static void write_bmp(const char *path) {
  FILE *f = fopen(path, "wb");
  int rowb = (sheet_w * 3 + 3) & ~3, size = 54 + rowb * sheet_h;
  uint8_t hd[54] = {'B', 'M'};
  *(uint32_t *)(hd + 2) = size; *(uint32_t *)(hd + 10) = 54; *(uint32_t *)(hd + 14) = 40;
  *(int32_t *)(hd + 18) = sheet_w; *(int32_t *)(hd + 22) = sheet_h; *(uint16_t *)(hd + 26) = 1; *(uint16_t *)(hd + 28) = 24;
  fwrite(hd, 1, 54, f);
  uint8_t *line = (uint8_t *)calloc(rowb, 1);
  for (int y = sheet_h - 1; y >= 0; y--) {
    for (int x = 0; x < sheet_w; x++) {
      uint8_t *p = sheet + (y * sheet_w + x) * 3;
      line[x * 3] = p[2]; line[x * 3 + 1] = p[1]; line[x * 3 + 2] = p[0];
    }
    fwrite(line, 1, rowb, f);
  }
  free(line); fclose(f);
}
static void render(const Scn &s, int lang) {
  defaults();
  g_ui.lang = lang;
  s.setup();
  ui_show(s.id);
  for (int i = 0; i < 6; i++) { lv_tick_inc(20); lv_timer_handler(); ui_refresh(); }
  lv_obj_update_layout(lv_scr_act());
  lv_refr_now(NULL);
}

int main(int argc, char **argv) {
  const char *outdir = argc > 1 ? argv[1] : "sim/out";
  lv_init();
  lv_disp_draw_buf_init(&draw_buf, fb, NULL, W * H);
  lv_disp_drv_init(&drv);
  drv.hor_res = W; drv.ver_res = H; drv.flush_cb = flush_cb; drv.draw_buf = &draw_buf; drv.full_refresh = 1;
  lv_disp_drv_register(&drv);
  ui_init();
  ui_set_animations(false);
  const int cols = 5;
  for (int lang = 0; lang < 2; lang++) {
    int rows = (NSC + cols - 1) / cols;
    sheet_w = cols * (W + 8) + 8; sheet_h = rows * (H + 8) + 8;
    sheet = (uint8_t *)malloc(sheet_w * sheet_h * 3);
    memset(sheet, 0x55, sheet_w * sheet_h * 3);
    for (int i = 0; i < NSC; i++) {
      render(SC[i], lang);
      char nm[64]; snprintf(nm, sizeof nm, "%s/%s", lang ? "ID" : "EN", SC[i].name);
      check(nm, lv_scr_act(), NULL, false);
      blit(8 + (i % cols) * (W + 8), 8 + (i / cols) * (H + 8));
      if (argc > 2 && strcmp(argv[2], "each") == 0) {
        // one image per screen, for close inspection
        uint8_t *keep = sheet; int kw = sheet_w, kh = sheet_h;
        sheet_w = W; sheet_h = H; sheet = (uint8_t *)malloc(W * H * 3);
        blit(0, 0);
        char path[200]; snprintf(path, sizeof path, "%s/%s-%s.bmp", outdir, lang ? "id" : "en", SC[i].name);
        write_bmp(path); free(sheet);
        sheet = keep; sheet_w = kw; sheet_h = kh;
      }
    }
    char path[200]; snprintf(path, sizeof path, "%s/sheet-%s.bmp", outdir, lang ? "id" : "en");
    write_bmp(path);
    free(sheet);
  }
  printf("%d screens x 2 languages, %d layout problem(s)\n", NSC, problems);
  return problems ? 1 : 0;
}
