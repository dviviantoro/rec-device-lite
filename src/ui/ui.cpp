// REC energy monitor UI (LVGL 8.3, 320x480 portrait).
// Layout rule: every screen is a flex column (status bar, content, tab bar), so nothing is placed by
// absolute coordinates except the gauge text, and nothing can run off the display. The host simulator
// (sim/) renders every screen and checks the bounds of every widget.
#include "ui.h"
#include "../i18n.h"
#include <lvgl.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

UiModel g_ui;
UiActions g_act;

// ------------------------------------------------------------------ design tokens
#define C_BG     0x0D1214
#define C_CARD   0x161F23
#define C_RAISE  0x1D292E
#define C_LINE   0x2A3A40
#define C_TEXT   0xEAF2F3
#define C_MUTED  0x93A8AE
#define C_AMBER  0xFFB547
#define C_TEAL   0x4FD1C5
#define C_RED    0xFF7A7A
#define C_BLUE   0x7DB4FF
#define C_INK    0x1A1200
#define C_TEAL_BG 0x12302D
#define C_RED_BG  0x3A1F1F
#define C_AMB_BG  0x33290F

#define F12 (&lv_font_montserrat_12)
#define F14 (&lv_font_montserrat_14)
#define F16 (&lv_font_montserrat_16)
#define F20 (&lv_font_montserrat_20)
#define F28 (&lv_font_montserrat_28)
#define F48 (&lv_font_montserrat_48)

#define COL(x) lv_color_hex(x)
#define SCR_W 320
#define SCR_H 480
#define SB_H  32
#define TB_H  56

// ------------------------------------------------------------------ state
static lv_obj_t *s_scr = NULL;
static ScreenId s_id = SCR_PAIR;
static uint32_t s_variant = 0xFFFFFFFF;
static bool s_anim = true;
static bool s_pin_wrong = false;
static char s_pin_buf[8];

struct Refs {
  lv_obj_t *a, *b, *c, *d, *e, *f, *g, *h;
  lv_obj_t *arr[12];
} R;

// ------------------------------------------------------------------ helpers
static lv_obj_t *plain(lv_obj_t *p) {
  lv_obj_t *o = lv_obj_create(p);
  lv_obj_remove_style_all(o);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  return o;
}
static lv_obj_t *col(lv_obj_t *p, int gap) {
  lv_obj_t *o = plain(p);
  lv_obj_set_flex_flow(o, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(o, gap, 0);
  return o;
}
static lv_obj_t *row(lv_obj_t *p, int gap) {
  lv_obj_t *o = plain(p);
  lv_obj_set_flex_flow(o, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(o, gap, 0);
  return o;
}
static void align3(lv_obj_t *o, lv_flex_align_t m, lv_flex_align_t c) {
  lv_obj_set_flex_align(o, m, c, c);
}
static void fill(lv_obj_t *o, uint32_t hex, int radius) {
  lv_obj_set_style_bg_color(o, COL(hex), 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(o, radius, 0);
}
static void border(lv_obj_t *o, uint32_t hex) {
  lv_obj_set_style_border_color(o, COL(hex), 0);
  lv_obj_set_style_border_width(o, 1, 0);
  lv_obj_set_style_border_opa(o, LV_OPA_COVER, 0);
}
static lv_obj_t *card(lv_obj_t *p) {
  lv_obj_t *o = col(p, 0);
  lv_obj_set_width(o, lv_pct(100));
  lv_obj_set_height(o, LV_SIZE_CONTENT);
  fill(o, C_CARD, 12);
  border(o, C_LINE);
  return o;
}
static lv_obj_t *label(lv_obj_t *p, const char *txt, const lv_font_t *f, uint32_t hex) {
  lv_obj_t *l = lv_label_create(p);
  lv_label_set_text(l, txt);
  lv_obj_set_style_text_font(l, f, 0);
  lv_obj_set_style_text_color(l, COL(hex), 0);
  return l;
}
// label that wraps inside the parent width (never overflows sideways)
static lv_obj_t *wrap(lv_obj_t *p, const char *txt, const lv_font_t *f, uint32_t hex, bool center) {
  lv_obj_t *l = label(p, txt, f, hex);
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(l, lv_pct(100));
  if (center) lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  return l;
}
// single line that truncates with "..." instead of overflowing
static lv_obj_t *line(lv_obj_t *p, const char *txt, const lv_font_t *f, uint32_t hex, int w) {
  lv_obj_t *l = label(p, txt, f, hex);
  lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
  if (w != 0) lv_obj_set_width(l, w);
  lv_obj_set_height(l, lv_font_get_line_height(f));
  return l;
}
static void setf(lv_obj_t *l, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static void setf(lv_obj_t *l, const char *fmt, ...) {
  char b[96];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(b, sizeof b, fmt, ap);
  va_end(ap);
  if (strcmp(lv_label_get_text(l), b) != 0) lv_label_set_text(l, b);
}
static void thousands(char *out, size_t n, int v) {
  char t[16];
  snprintf(t, sizeof t, "%d", v < 0 ? 0 : v);
  int len = (int)strlen(t), o = 0;
  for (int i = 0; i < len && o < (int)n - 2; i++) {
    out[o++] = t[i];
    int rem = len - 1 - i;
    if (rem > 0 && rem % 3 == 0) out[o++] = ',';
  }
  out[o] = 0;
}
static lv_obj_t *circle_icon(lv_obj_t *p, int size, uint32_t bg, const char *sym, uint32_t fg) {
  lv_obj_t *o = plain(p);
  lv_obj_set_size(o, size, size);
  fill(o, bg, LV_RADIUS_CIRCLE);
  lv_obj_t *l = label(o, sym, size >= 56 ? F28 : F16, fg);
  lv_obj_center(l);
  return o;
}
static lv_obj_t *bar(lv_obj_t *p, int pct, uint32_t color) {
  lv_obj_t *b = lv_bar_create(p);
  lv_obj_remove_style_all(b);
  lv_obj_set_size(b, lv_pct(100), 6);
  lv_bar_set_range(b, 0, 100);
  lv_bar_set_value(b, pct, LV_ANIM_OFF);
  fill(b, C_LINE, 3);
  lv_obj_set_style_bg_color(b, COL(color), LV_PART_INDICATOR);
  lv_obj_set_style_bg_opa(b, LV_OPA_COVER, LV_PART_INDICATOR);
  lv_obj_set_style_radius(b, 3, LV_PART_INDICATOR);
  return b;
}
static lv_obj_t *spinner(lv_obj_t *p, int size) {
  lv_obj_t *s = lv_spinner_create(p, 1000, 70);
  lv_obj_set_size(s, size, size);
  lv_obj_set_style_arc_width(s, 3, LV_PART_MAIN);
  lv_obj_set_style_arc_color(s, COL(C_LINE), LV_PART_MAIN);
  lv_obj_set_style_arc_width(s, 3, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(s, COL(C_AMBER), LV_PART_INDICATOR);
  lv_obj_clear_flag(s, LV_OBJ_FLAG_CLICKABLE);
  return s;
}
static void activity(void) { if (g_act.touch) g_act.touch(); }

typedef void (*Cb)(void);
static void ev_cb(lv_event_t *e) {
  Cb f = (Cb)lv_event_get_user_data(e);
  activity();
  if (f) f();
}
static lv_obj_t *button(lv_obj_t *p, const char *txt, bool primary, Cb cb, uint32_t fg_override = 0, uint32_t bg_override = 0) {
  lv_obj_t *b = plain(p);
  lv_obj_set_size(b, lv_pct(100), 48);
  uint32_t bg = bg_override ? bg_override : (primary ? C_AMBER : C_RAISE);
  uint32_t fg = fg_override ? fg_override : (primary ? C_INK : C_TEXT);
  fill(b, bg, 12);
  if (!primary && !bg_override) border(b, C_LINE);
  lv_obj_set_style_bg_opa(b, LV_OPA_80, LV_STATE_PRESSED);
  lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_t *l = label(b, txt, F16, fg);
  lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
  lv_obj_set_width(l, lv_pct(92));
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_center(l);
  lv_obj_add_event_cb(b, ev_cb, LV_EVENT_CLICKED, (void *)cb);
  return b;
}
static void go(ScreenId id) { activity(); ui_show(id); }

// ------------------------------------------------------------------ screen scaffolding
static lv_obj_t *scr_new(void) {
  lv_obj_t *s = lv_obj_create(NULL);
  lv_obj_remove_style_all(s);
  lv_obj_set_size(s, SCR_W, SCR_H);
  lv_obj_clear_flag(s, LV_OBJ_FLAG_SCROLLABLE);
  fill(s, C_BG, 0);
  lv_obj_set_flex_flow(s, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(s, 0, 0);
  return s;
}
// state: 0 hidden, 1 ok (teal), 2 bad (grey symbol followed by an amber cross, so it is not colour alone)
static void sym_text(char *out, size_t n, const char *sym, int state) {
  if (state == 1) snprintf(out + strlen(out), n - strlen(out), "#4FD1C5 %s#  ", sym);
  else if (state == 2) snprintf(out + strlen(out), n - strlen(out), "#93A8AE %s##FFB547 %s#  ", sym, LV_SYMBOL_CLOSE);
}
static lv_obj_t *statusbar(lv_obj_t *root, const char *left, bool ble, int wifi, int cloud, bool clock) {
  lv_obj_t *b = row(root, 0);
  lv_obj_set_size(b, SCR_W, SB_H);
  lv_obj_set_style_pad_hor(b, 12, 0);
  align3(b, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER);
  line(b, left, F12, C_MUTED, 150);
  char t[120] = "";
  if (ble) sym_text(t, sizeof t, LV_SYMBOL_BLUETOOTH, 1);
  sym_text(t, sizeof t, LV_SYMBOL_WIFI, wifi);
  sym_text(t, sizeof t, LV_SYMBOL_UPLOAD, cloud);
  size_t l = strlen(t);
  if (l >= 2 && t[l - 1] == ' ' && t[l - 2] == ' ') t[l - 2] = 0;
  lv_obj_t *r = label(b, t, F12, C_MUTED);
  lv_label_set_recolor(r, true);
  lv_obj_set_style_text_align(r, LV_TEXT_ALIGN_RIGHT, 0);
  R.h = NULL;
  if (clock) {
    R.h = label(b, g_ui.clock, F12, C_MUTED);
    lv_obj_set_style_pad_left(R.h, 8, 0);
  }
  return b;
}
static lv_obj_t *content(lv_obj_t *root, int pad, int gap) {
  lv_obj_t *c = col(root, gap);
  lv_obj_set_width(c, SCR_W);
  lv_obj_set_flex_grow(c, 1);
  lv_obj_set_style_pad_all(c, pad, 0);
  align3(c, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
  return c;
}
static void tab_cb(lv_event_t *e) {
  intptr_t t = (intptr_t)lv_event_get_user_data(e);
  if (t == 0) go(SCR_LIVE);
  else if (t == 1) go(SCR_TREND);
  else {
    activity();
    if (g_ui.pin_set) { g_ui.pin_len = 0; s_pin_buf[0] = 0; ui_show(SCR_PIN); }
    else ui_show(SCR_SETTINGS);
  }
}
static lv_obj_t *tabbar(lv_obj_t *root, int active) {
  static const char *syms[3] = {LV_SYMBOL_CHARGE, LV_SYMBOL_LIST, LV_SYMBOL_SETTINGS};
  const char *names[3] = {tr("Live"), tr("Trend"), tr("Settings")};
  lv_obj_t *t = row(root, 0);
  lv_obj_set_size(t, SCR_W, TB_H);
  fill(t, C_BG, 0);
  lv_obj_set_style_border_side(t, LV_BORDER_SIDE_TOP, 0);
  border(t, C_LINE);
  for (int i = 0; i < 3; i++) {
    lv_obj_t *b = col(t, 0);
    lv_obj_set_size(b, SCR_W / 3, TB_H - 1);
    align3(b, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    uint32_t c = (i == active) ? C_AMBER : C_MUTED;
    label(b, syms[i], F20, c);
    label(b, names[i], F12, c);
    lv_obj_add_event_cb(b, tab_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
  }
  return t;
}
static lv_obj_t *kv_row(lv_obj_t *card_, const char *k, const char *v, uint32_t vcol, int h, bool last) {
  lv_obj_t *r = row(card_, 8);
  lv_obj_set_size(r, lv_pct(100), h);
  lv_obj_set_style_pad_hor(r, 14, 0);
  align3(r, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER);
  if (!last) {
    lv_obj_set_style_border_side(r, LV_BORDER_SIDE_BOTTOM, 0);
    border(r, C_LINE);
  }
  line(r, k, F14, C_MUTED, 110);
  lv_obj_t *val = line(r, v, F14, vcol, 150);
  lv_obj_set_style_text_align(val, LV_TEXT_ALIGN_RIGHT, 0);
  return val;
}

// ------------------------------------------------------------------ P1 pairing
static void cb_offline(void) { if (g_act.continue_offline) g_act.continue_offline(); }
static void lang_cb(lv_event_t *e) {
  lv_obj_t *m = lv_event_get_target(e);
  uint32_t id = lv_btnmatrix_get_selected_btn(m);
  activity();
  if (g_act.set_lang) g_act.set_lang(id == 1 ? LANG_EN : LANG_ID);
}
static lv_obj_t *lang_toggle(lv_obj_t *p, int w) {
  static const char *map[] = {"ID", "EN", ""};
  lv_obj_t *m = lv_btnmatrix_create(p);
  lv_obj_remove_style_all(m);
  lv_obj_set_size(m, w, 48);
  lv_btnmatrix_set_map(m, map);
  lv_btnmatrix_set_btn_ctrl_all(m, LV_BTNMATRIX_CTRL_CHECKABLE);
  lv_btnmatrix_set_one_checked(m, true);
  lv_btnmatrix_set_btn_ctrl(m, g_ui.lang == LANG_ID ? 0 : 1, LV_BTNMATRIX_CTRL_CHECKED);
  fill(m, C_CARD, 12);
  border(m, C_LINE);
  lv_obj_set_style_pad_all(m, 3, 0);
  lv_obj_set_style_pad_gap(m, 3, 0);
  lv_obj_set_style_bg_opa(m, LV_OPA_TRANSP, LV_PART_ITEMS);
  lv_obj_set_style_border_width(m, 0, LV_PART_ITEMS);
  lv_obj_set_style_shadow_width(m, 0, LV_PART_ITEMS);
  lv_obj_set_style_radius(m, 9, LV_PART_ITEMS);
  lv_obj_set_style_text_font(m, F14, LV_PART_ITEMS);
  lv_obj_set_style_text_color(m, COL(C_MUTED), LV_PART_ITEMS);
  lv_obj_set_style_bg_color(m, COL(C_AMBER), LV_PART_ITEMS | LV_STATE_CHECKED);
  lv_obj_set_style_bg_opa(m, LV_OPA_COVER, LV_PART_ITEMS | LV_STATE_CHECKED);
  lv_obj_set_style_text_color(m, COL(C_INK), LV_PART_ITEMS | LV_STATE_CHECKED);
  lv_obj_add_event_cb(m, lang_cb, LV_EVENT_VALUE_CHANGED, NULL);
  return m;
}
static void build_pair(void) {
  statusbar(s_scr, g_ui.dev_name, true, 0, 0, false);
  lv_obj_t *c = content(s_scr, 12, 8);
  lv_obj_set_style_pad_top(c, 4, 0);
  wrap(c, tr("Pair with the REC app"), F20, C_TEXT, true);
  wrap(c, tr("Open the app, tap Add device, scan this code"), F12, C_MUTED, true);
  lv_obj_t *q = plain(c);
  lv_obj_set_size(q, 184, 184);
  fill(q, 0xFFFFFF, 12);
  lv_obj_t *qr = lv_qrcode_create(q, 160, COL(C_BG), COL(0xFFFFFF));
  lv_qrcode_update(qr, g_ui.qr, strlen(g_ui.qr));
  lv_obj_center(qr);
  lv_obj_t *r = row(c, 8);
  lv_obj_set_size(r, lv_pct(100), 44);
  align3(r, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *l1 = col(r, 0);
  lv_obj_set_size(l1, 140, LV_SIZE_CONTENT);
  line(l1, tr("Device name"), F12, C_MUTED, 140);
  line(l1, g_ui.dev_name, F20, C_TEXT, 140);
  lv_obj_t *l2 = col(r, 0);
  lv_obj_set_size(l2, 140, LV_SIZE_CONTENT);
  line(l2, tr("Pairing code"), F12, C_MUTED, 140)->user_data = NULL;
  lv_obj_set_style_text_align(lv_obj_get_child(l2, 0), LV_TEXT_ALIGN_RIGHT, 0);
  R.a = line(l2, "", F20, C_TEXT, 140);
  lv_obj_set_style_text_align(R.a, LV_TEXT_ALIGN_RIGHT, 0);
  lv_obj_t *pill = row(c, 8);
  lv_obj_set_size(pill, lv_pct(100), 36);
  fill(pill, C_CARD, 18);
  border(pill, C_LINE);
  align3(pill, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  label(pill, LV_SYMBOL_BLUETOOTH, F14, C_BLUE);
  label(pill, tr("Waiting for phone..."), F14, C_TEXT);
  R.b = label(pill, "", F14, C_MUTED);
  lv_obj_t *sp = plain(c);
  lv_obj_set_size(sp, 1, 1);
  lv_obj_set_flex_grow(sp, 1);
  lv_obj_t *bt = row(c, 8);
  lv_obj_set_size(bt, lv_pct(100), 48);
  lang_toggle(bt, 120);
  lv_obj_t *ob = button(bt, tr("Continue offline"), false, cb_offline);
  lv_obj_set_size(ob, 168, 48);
}
static void upd_pair(void) {
  char t[16];
  snprintf(t, sizeof t, "%.3s %.3s", g_ui.pop, g_ui.pop + 3);
  setf(R.a, "%s", t);
  int s = g_ui.pair_secs_left;
  setf(R.b, "%d:%02d", s / 60, s % 60);
}

// ------------------------------------------------------------------ P2 phone connected
static void cb_back_pair(void) { if (g_act.back_to_pairing) g_act.back_to_pairing(); }
static void recv_row(lv_obj_t *p, const char *k, const char *v, bool done, bool last) {
  lv_obj_t *r = row(p, 12);
  lv_obj_set_size(r, lv_pct(100), 48);
  lv_obj_set_style_pad_hor(r, 12, 0);
  align3(r, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
  if (!last) { lv_obj_set_style_border_side(r, LV_BORDER_SIDE_BOTTOM, 0); border(r, C_LINE); }
  lv_obj_t *ic = plain(r);
  lv_obj_set_size(ic, 24, 24);
  if (done) { lv_obj_t *l = label(ic, LV_SYMBOL_OK, F16, C_TEAL); lv_obj_center(l); }
  else lv_obj_center(spinner(ic, 22));
  lv_obj_t *t = col(r, 0);
  lv_obj_set_size(t, 230, LV_SIZE_CONTENT);
  line(t, k, F12, C_MUTED, 230);
  line(t, v, F14, done ? C_TEXT : C_MUTED, 230);
}
static void build_connected(void) {
  statusbar(s_scr, g_ui.dev_name, true, 0, 0, false);
  lv_obj_t *c = content(s_scr, 12, 4);
  circle_icon(c, 56, C_TEAL_BG, LV_SYMBOL_BLUETOOTH, C_TEAL);
  lv_obj_t *g = plain(c); lv_obj_set_size(g, 1, 4);
  wrap(c, tr("Phone connected"), F20, C_TEXT, true);
  char s[64];
  snprintf(s, sizeof s, "%s - %s", g_ui.phone[0] ? g_ui.phone : tr("Phone"), tr("secure link verified"));
  wrap(c, s, F12, C_MUTED, true);
  g = plain(c); lv_obj_set_size(g, 1, 8);
  line(c, tr("Receiving settings from the app"), F12, C_MUTED, lv_pct(100));
  lv_obj_t *cd = card(c);
  uint8_t m = g_ui.recv_mask;
  char b[48];
  recv_row(cd, tr("Wi-Fi network"), (m & 1) ? g_ui.ssid : "...", m & 1, false);
  snprintf(b, sizeof b, "**** **** %s", g_ui.key_tail);
  recv_row(cd, tr("Device key"), (m & 2) ? b : "...", m & 2, false);
  recv_row(cd, tr("Server"), (m & 4) ? g_ui.server_host : "...", m & 4, false);
  recv_row(cd, tr("Site, PIN, power limit, language"), (m & 8) ? g_ui.site : tr("Receiving..."), m & 8, true);
  lv_obj_t *sp = plain(c); lv_obj_set_size(sp, 1, 1); lv_obj_set_flex_grow(sp, 1);
  wrap(c, tr("Keep the app open until this finishes"), F12, C_MUTED, true);
  button(c, tr("Cancel"), false, cb_back_pair);
}

// ------------------------------------------------------------------ P3 joining
static void step_row(lv_obj_t *p, int state, const char *t, const char *d, bool last) {
  // state: 0 pending, 1 active, 2 done
  lv_obj_t *r = row(p, 12);
  lv_obj_set_size(r, lv_pct(100), 52);
  lv_obj_set_style_pad_hor(r, 12, 0);
  align3(r, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
  if (!last) { lv_obj_set_style_border_side(r, LV_BORDER_SIDE_BOTTOM, 0); border(r, C_LINE); }
  lv_obj_t *ic = plain(r);
  lv_obj_set_size(ic, 28, 28);
  if (state == 2) {
    fill(ic, C_TEAL_BG, LV_RADIUS_CIRCLE);
    lv_obj_center(label(ic, LV_SYMBOL_OK, F14, C_TEAL));
  } else if (state == 1) {
    lv_obj_center(spinner(ic, 28));
  } else {
    lv_obj_set_style_radius(ic, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(ic, 2, 0);
    lv_obj_set_style_border_color(ic, COL(C_LINE), 0);
  }
  lv_obj_t *tx = col(r, 0);
  lv_obj_set_size(tx, 230, LV_SIZE_CONTENT);
  line(tx, t, F16, state == 0 ? C_MUTED : C_TEXT, 230);
  line(tx, d, F12, C_MUTED, 230);
}
static void build_joining(void) {
  statusbar(s_scr, g_ui.dev_name, true, 0, 0, false);
  lv_obj_t *c = content(s_scr, 12, 8);
  char s[80];
  wrap(c, tr("Connecting..."), F20, C_TEXT, false);
  snprintf(s, sizeof s, "%s%s%d dBm", g_ui.ssid, g_ui.rssi ? " - " : "", g_ui.rssi);
  if (!g_ui.rssi) snprintf(s, sizeof s, "%s", g_ui.ssid);
  line(c, s, F12, C_MUTED, lv_pct(100));
  lv_obj_t *cd = card(c);
  int st = g_ui.join_step;
  step_row(cd, st > 0 ? 2 : 1, tr("Joining Wi-Fi"), g_ui.ssid, false);
  step_row(cd, st > 1 ? 2 : (st == 1 ? 1 : 0), tr("Getting an IP address"), st > 1 ? g_ui.ip : tr("DHCP, usually under 3 s"), false);
  step_row(cd, st > 2 ? 2 : (st == 2 ? 1 : 0), tr("Reaching the server"), g_ui.server_host, false);
  step_row(cd, st > 3 ? 2 : (st == 3 ? 1 : 0), tr("Checking the device key"), tr("The server must accept it"), true);
  lv_obj_t *sp = plain(c); lv_obj_set_size(sp, 1, 1); lv_obj_set_flex_grow(sp, 1);
  lv_obj_t *r = row(c, 0);
  lv_obj_set_size(r, lv_pct(100), 16);
  align3(r, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER);
  R.a = label(r, "", F12, C_MUTED);
  R.b = label(r, "", F12, C_MUTED);
  R.c = bar(c, 0, C_AMBER);
}
static void upd_joining(void) {
  int st = g_ui.join_step; if (st > 3) st = 3;
  setf(R.a, "%s %d / 4", tr("Step"), st + 1);
  setf(R.b, "%s %d s", tr("Times out in"), g_ui.join_secs_left);
  lv_bar_set_value(R.c, (st + 1) * 25 - 12, LV_ANIM_OFF);
}

// ------------------------------------------------------------------ P4 ready
static void cb_open(void) { if (g_act.open_dashboard) g_act.open_dashboard(); }
static void build_ready(void) {
  statusbar(s_scr, g_ui.dev_name, false, 1, 1, true);
  lv_obj_t *c = content(s_scr, 12, 6);
  circle_icon(c, 56, C_TEAL_BG, LV_SYMBOL_OK, C_TEAL);
  wrap(c, tr("You're connected"), F20, C_TEXT, true);
  char s[64]; snprintf(s, sizeof s, "%s - %s", g_ui.site, g_ui.dev_name);
  lv_obj_set_style_text_align(line(c, s, F14, C_MUTED, lv_pct(100)), LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_t *cd = card(c);
  char n[64];
  snprintf(n, sizeof n, "%s %d dBm", g_ui.ssid, g_ui.rssi);
  kv_row(cd, tr("Network"), n, C_TEXT, 40, false);
  kv_row(cd, tr("IP address"), g_ui.ip, C_TEXT, 40, false);
  kv_row(cd, tr("Server"), tr("Key accepted"), C_TEAL, 40, false);
  kv_row(cd, tr("Energy meter"), g_ui.meter_ok ? tr("Meter found") : tr("Not detected yet"), g_ui.meter_ok ? C_TEAL : C_AMBER, 40, true);
  wrap(c, tr("Bluetooth is now off to save memory and power"), F12, C_MUTED, true);
  lv_obj_t *sp = plain(c); lv_obj_set_size(sp, 1, 1); lv_obj_set_flex_grow(sp, 1);
  R.a = bar(c, 0, C_TEAL);
  button(c, tr("Open dashboard"), true, cb_open);
  R.b = wrap(c, "", F12, C_MUTED, true);
}
static void upd_ready(void) {
  setf(R.b, "%s %d s", tr("Opens automatically in"), g_ui.ready_secs_left);
  lv_bar_set_value(R.a, (3 - g_ui.ready_secs_left) * 33 + 10, LV_ANIM_OFF);
}

// ------------------------------------------------------------------ P5 / P6 errors
static void cb_retry(void) { if (g_act.retry) g_act.retry(); }
static void build_wifi_fail(void) {
  statusbar(s_scr, g_ui.dev_name, true, 0, 0, false);
  lv_obj_t *c = content(s_scr, 12, 8);
  circle_icon(c, 56, C_RED_BG, LV_SYMBOL_WARNING, C_RED);
  wrap(c, tr("Couldn't join Wi-Fi"), F20, C_TEXT, true);
  line(c, g_ui.ssid, F12, C_MUTED, lv_pct(100));
  lv_obj_set_style_text_align(lv_obj_get_child(c, lv_obj_get_child_cnt(c) - 1), LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_t *cd = card(c);
  lv_obj_set_style_pad_all(cd, 12, 0);
  lv_obj_set_style_pad_row(cd, 4, 0);
  line(cd, tr("What happened"), F12, C_MUTED, lv_pct(100));
  wrap(cd, g_ui.err_reason, F16, C_TEXT, false);
  wrap(cd, g_ui.err_code, F12, C_MUTED, false);
  wrap(c, tr("Bluetooth is still connected. Re-send the password from the app, or move the device closer to the router."), F12, C_MUTED, true);
  lv_obj_t *sp = plain(c); lv_obj_set_size(sp, 1, 1); lv_obj_set_flex_grow(sp, 1);
  button(c, tr("Retry"), true, cb_retry);
  button(c, tr("Back to pairing"), false, cb_back_pair);
}
static void check_row(lv_obj_t *p, bool ok, const char *t, const char *right, bool last) {
  lv_obj_t *r = row(p, 10);
  lv_obj_set_size(r, lv_pct(100), 44);
  lv_obj_set_style_pad_hor(r, 12, 0);
  align3(r, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
  if (!last) { lv_obj_set_style_border_side(r, LV_BORDER_SIDE_BOTTOM, 0); border(r, C_LINE); }
  label(r, ok ? LV_SYMBOL_OK : LV_SYMBOL_CLOSE, F16, ok ? C_TEAL : C_RED);
  line(r, t, F14, C_TEXT, 170);
  if (right) { lv_obj_t *l = line(r, right, F12, C_RED, 60); lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_RIGHT, 0); }
}
static void build_key_fail(void) {
  statusbar(s_scr, g_ui.dev_name, true, 0, 0, false);
  lv_obj_t *c = content(s_scr, 12, 8);
  circle_icon(c, 56, C_RED_BG, LV_SYMBOL_CLOSE, C_RED);
  wrap(c, tr("The server said no"), F20, C_TEXT, true);
  wrap(c, tr("Wi-Fi works, but the device key was not accepted"), F12, C_MUTED, true);
  lv_obj_t *cd = card(c);
  char h[24] = "";
  if (g_ui.err_http) snprintf(h, sizeof h, "HTTP %d", g_ui.err_http);
  check_row(cd, true, tr("Wi-Fi joined"), NULL, false);
  check_row(cd, g_ui.err_http != 0, tr("Server reachable"), g_ui.err_http ? NULL : tr("no reply"), false);
  check_row(cd, false, tr("Device key rejected"), h[0] ? h : NULL, true);
  wrap(c, tr("The key may be mistyped or revoked. In the app open Devices, then Key, and send it again."), F12, C_MUTED, true);
  lv_obj_t *sp = plain(c); lv_obj_set_size(sp, 1, 1); lv_obj_set_flex_grow(sp, 1);
  button(c, tr("Retry"), true, cb_retry);
  button(c, tr("Back to pairing"), false, cb_back_pair);
}

// ------------------------------------------------------------------ M1 live (+ M3 fault, M4 offline)
static int live_banner(void) {
  if (!g_ui.meter_ok && g_ui.meter_fault_secs >= 5) return 1;     // fault
  if (!g_ui.wifi_ok || !g_ui.server_ok) return g_ui.offline_mode ? 3 : 2;  // offline
  return 0;
}
static lv_obj_t *banner(lv_obj_t *p, const char *sym, const char *t, const char *d, uint32_t bg, uint32_t border_c, uint32_t fg, uint32_t sub) {
  lv_obj_t *b = row(p, 10);
  lv_obj_set_size(b, lv_pct(100), 58);
  fill(b, bg, 12);
  border(b, border_c);
  lv_obj_set_style_pad_hor(b, 12, 0);
  align3(b, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
  label(b, sym, F20, fg);
  lv_obj_t *x = col(b, 0);
  lv_obj_set_size(x, 236, LV_SIZE_CONTENT);
  line(x, t, F14, C_TEXT, 236);
  R.d = line(x, d, F12, sub, 236);
  return b;
}
static void metric(lv_obj_t *p, int idx, const char *k, uint32_t vcol) {
  lv_obj_t *c = col(p, 2);
  lv_obj_set_size(c, 96, 62);
  fill(c, C_CARD, 12);
  border(c, C_LINE);
  lv_obj_set_style_pad_all(c, 8, 0);
  lv_obj_set_style_pad_top(c, 6, 0);
  line(c, k, F12, C_MUTED, 78);
  R.arr[idx] = line(c, "", F20, vcol, 78);
}
static lv_obj_t *s_arc;
static void build_live(void) {
  int bn = live_banner();
  bool compact = bn != 0;
  int wst = (g_ui.wifi_ok) ? 1 : 2;
  int cst = (g_ui.server_ok) ? 1 : 2;
  statusbar(s_scr, g_ui.site, false, wst, cst, true);
  lv_obj_t *c = content(s_scr, 8, 8);
  lv_obj_set_style_pad_top(c, 4, 0);
  R.d = NULL;
  if (bn == 1) {
    banner(c, LV_SYMBOL_WARNING, tr("Meter not responding"), "", C_RED_BG, 0x7A3B3B, C_RED, 0xE7C3C3);
    R.e = R.d;
  } else if (bn == 2 || bn == 3) {
    banner(c, LV_SYMBOL_WARNING, bn == 3 ? tr("Offline mode") : tr("Offline, saving readings"), "", C_AMB_BG, 0x7A6224, C_AMBER, 0xE6D3A6);
    R.e = R.d;
  } else R.e = NULL;
  int size = compact ? 150 : 178;
  lv_obj_t *g = plain(c);
  lv_obj_set_size(g, size, size);
  s_arc = lv_arc_create(g);
  lv_obj_remove_style_all(s_arc);
  lv_obj_set_size(s_arc, size, size);
  lv_arc_set_rotation(s_arc, 0);
  lv_arc_set_bg_angles(s_arc, 135, 45);
  lv_arc_set_range(s_arc, 0, 100);
  lv_arc_set_value(s_arc, 0);
  lv_obj_set_style_arc_width(s_arc, 12, LV_PART_MAIN);
  lv_obj_set_style_arc_color(s_arc, COL(C_LINE), LV_PART_MAIN);
  lv_obj_set_style_arc_rounded(s_arc, true, LV_PART_MAIN);
  lv_obj_set_style_arc_width(s_arc, 12, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(s_arc, COL(C_AMBER), LV_PART_INDICATOR);
  lv_obj_set_style_arc_rounded(s_arc, true, LV_PART_INDICATOR);
  lv_obj_set_style_bg_opa(s_arc, LV_OPA_TRANSP, LV_PART_KNOB);
  lv_obj_set_style_pad_all(s_arc, 0, LV_PART_KNOB);
  lv_obj_clear_flag(s_arc, LV_OBJ_FLAG_CLICKABLE);
  // text inside the ring (intentional overlay on the gauge, kept inside the ring's inner circle)
  lv_obj_t *t = col(g, 0);
  lv_obj_set_size(t, size - 30, LV_SIZE_CONTENT);
  align3(t, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_center(t);
  lv_obj_t *l = line(t, tr("Active power"), F12, C_MUTED, size - 30);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  R.a = line(t, "", compact ? F28 : F48, bn == 1 ? C_MUTED : C_TEXT, size - 30);
  lv_obj_set_style_text_align(R.a, LV_TEXT_ALIGN_CENTER, 0);
  R.b = line(t, "", F12, C_MUTED, size - 30);
  lv_obj_set_style_text_align(R.b, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_t *grid = plain(c);
  lv_obj_set_size(grid, lv_pct(100), 62 * 2 + 8);
  lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
  lv_obj_set_style_pad_row(grid, 8, 0);
  lv_obj_set_style_pad_column(grid, 8, 0);
  align3(grid, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  uint32_t vc = bn == 1 ? C_MUTED : C_TEXT;
  metric(grid, 0, tr("Voltage (V)"), vc);
  metric(grid, 1, tr("Current (A)"), vc);
  metric(grid, 2, tr("Freq. (Hz)"), vc);
  metric(grid, 3, tr("Power factor"), vc);
  metric(grid, 4, tr("Today kWh"), C_TEXT);
  metric(grid, 5, tr("Total kWh"), C_TEXT);
  if (bn == 0) {
    lv_obj_t *s = row(c, 6);
    lv_obj_set_size(s, lv_pct(100), 16);
    align3(s, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    label(s, LV_SYMBOL_UPLOAD, F12, C_TEAL);
    R.f = label(s, "", F12, C_MUTED);
  } else R.f = NULL;
  tabbar(s_scr, 0);
}
static void upd_live(void) {
  int bn = live_banner();
  char b[24];
  if (R.h) setf(R.h, "%s", g_ui.clock);
  bool ok = g_ui.meter_ok || g_ui.meter_fault_secs < 5;
  if (bn == 1) {
    setf(R.a, "-- --");
    setf(R.b, "W");
  } else {
    thousands(b, sizeof b, (int)(g_ui.p + 0.5f));
    setf(R.a, "%s", b);
    {
      const lv_font_t *big = bn ? F28 : F48;
      lv_point_t sz;
      int avail = lv_obj_get_width(lv_obj_get_parent(R.a)) - 6;
      lv_txt_get_size(&sz, b, big, 0, 0, 10000, LV_TEXT_FLAG_NONE);
      const lv_font_t *use = (sz.x <= avail) ? big : (bn ? F20 : F28);
      lv_obj_set_style_text_font(R.a, use, 0);
      lv_obj_set_height(R.a, lv_font_get_line_height(use));
    }
    int lim = g_ui.limit_w > 0 ? g_ui.limit_w : 1;
    int pct = (int)(g_ui.p * 100.0f / lim + 0.5f);
    if (pct > 100) pct = 100;
    setf(R.b, "W - %d%% %s", pct, tr("of limit"));
    lv_arc_set_value(s_arc, pct);
  }
  if (bn == 1) { for (int i = 0; i < 4; i++) setf(R.arr[i], "--"); }
  else {
    setf(R.arr[0], "%.1f", g_ui.v);
    setf(R.arr[1], "%.2f", g_ui.i);
    setf(R.arr[2], "%.1f", g_ui.f);
    setf(R.arr[3], "%.2f", g_ui.pf);
  }
  setf(R.arr[4], "%.2f", g_ui.e_today_kwh);
  setf(R.arr[5], "%.1f", g_ui.e_total_kwh);
  if (R.e) {
    if (bn == 1) setf(R.e, "%s %d s", tr("No reply for"), g_ui.meter_fault_secs);
    else if (bn == 3) setf(R.e, "%s", tr("Readings are shown but not sent"));
    else setf(R.e, "%d %s", g_ui.queued, tr("stored, upload when online"));
  }
  if (R.f) setf(R.f, "%s %d s %s", tr("Sent to server"), g_ui.last_push_s, tr("ago"));
  (void)ok;
}

// ------------------------------------------------------------------ M2 trend
static void range_cb(lv_event_t *e) {
  lv_obj_t *m = lv_event_get_target(e);
  g_ui.trend_range = (int)lv_btnmatrix_get_selected_btn(m);
  activity();
  ui_show(SCR_TREND);
}
static void build_trend(void) {
  statusbar(s_scr, g_ui.site, false, g_ui.wifi_ok ? 1 : 2, g_ui.server_ok ? 1 : 2, true);
  lv_obj_t *c = content(s_scr, 12, 8);
  lv_obj_set_style_pad_top(c, 4, 0);
  static const char *map[] = {"1 h", "Today", "7 d", ""};
  static char m1[12], m2[12], m3[12];
  snprintf(m1, sizeof m1, "1 h");
  snprintf(m2, sizeof m2, "%s", tr("Today"));
  snprintf(m3, sizeof m3, "%s", tr("7 days"));
  static const char *dmap[4];
  dmap[0] = m1; dmap[1] = m2; dmap[2] = m3; dmap[3] = "";
  (void)map;
  lv_obj_t *m = lv_btnmatrix_create(c);
  lv_obj_remove_style_all(m);
  lv_obj_set_size(m, lv_pct(100), 44);
  lv_btnmatrix_set_map(m, dmap);
  lv_btnmatrix_set_btn_ctrl_all(m, LV_BTNMATRIX_CTRL_CHECKABLE);
  lv_btnmatrix_set_one_checked(m, true);
  lv_btnmatrix_set_btn_ctrl(m, g_ui.trend_range, LV_BTNMATRIX_CTRL_CHECKED);
  fill(m, C_CARD, 12);
  border(m, C_LINE);
  lv_obj_set_style_pad_all(m, 3, 0);
  lv_obj_set_style_pad_gap(m, 3, 0);
  lv_obj_set_style_bg_opa(m, LV_OPA_TRANSP, LV_PART_ITEMS);
  lv_obj_set_style_border_width(m, 0, LV_PART_ITEMS);
  lv_obj_set_style_shadow_width(m, 0, LV_PART_ITEMS);
  lv_obj_set_style_radius(m, 9, LV_PART_ITEMS);
  lv_obj_set_style_text_font(m, F14, LV_PART_ITEMS);
  lv_obj_set_style_text_color(m, COL(C_MUTED), LV_PART_ITEMS);
  lv_obj_set_style_bg_color(m, COL(C_AMBER), LV_PART_ITEMS | LV_STATE_CHECKED);
  lv_obj_set_style_bg_opa(m, LV_OPA_COVER, LV_PART_ITEMS | LV_STATE_CHECKED);
  lv_obj_set_style_text_color(m, COL(C_INK), LV_PART_ITEMS | LV_STATE_CHECKED);
  lv_obj_add_event_cb(m, range_cb, LV_EVENT_VALUE_CHANGED, NULL);

  lv_obj_t *r = row(c, 8);
  lv_obj_set_size(r, lv_pct(100), 50);
  align3(r, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_END);
  lv_obj_t *l = col(r, 0);
  lv_obj_set_size(l, 158, LV_SIZE_CONTENT);
  R.a = line(l, "", F12, C_MUTED, 158);
  R.b = line(l, "", F28, C_TEXT, 158);
  lv_obj_t *rr = col(r, 0);
  lv_obj_set_size(rr, 126, LV_SIZE_CONTENT);
  R.c = line(rr, "", F12, C_MUTED, 126);
  lv_obj_set_style_text_align(R.c, LV_TEXT_ALIGN_RIGHT, 0);
  R.d = line(rr, "", F14, C_TEXT, 126);
  lv_obj_set_style_text_align(R.d, LV_TEXT_ALIGN_RIGHT, 0);

  lv_obj_t *cd = col(c, 4);
  lv_obj_set_size(cd, lv_pct(100), 170);
  fill(cd, C_CARD, 12);
  border(cd, C_LINE);
  lv_obj_set_style_pad_all(cd, 8, 0);
  int n = g_ui.trend_range == 0 ? 60 : (g_ui.trend_range == 1 ? 24 : 7);
  lv_obj_t *ch = lv_chart_create(cd);
  lv_obj_remove_style_all(ch);
  lv_obj_set_size(ch, lv_pct(100), 118);
  lv_chart_set_type(ch, LV_CHART_TYPE_BAR);
  lv_chart_set_point_count(ch, n);
  lv_chart_set_div_line_count(ch, 0, 0);
  lv_obj_set_style_pad_column(ch, n > 30 ? 1 : 3, 0);
  lv_obj_set_style_radius(ch, 2, LV_PART_ITEMS);
  lv_obj_set_style_bg_opa(ch, LV_OPA_COVER, LV_PART_ITEMS);
  lv_obj_set_style_bg_color(ch, COL(C_AMBER), LV_PART_ITEMS);
  R.e = ch;
  R.arr[0] = (lv_obj_t *)lv_chart_add_series(ch, COL(C_AMBER), LV_CHART_AXIS_PRIMARY_Y);
  lv_obj_t *ax = row(cd, 0);
  lv_obj_set_size(ax, lv_pct(100), 16);
  align3(ax, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER);
  const char *a1[5], *a2[5];
  static const char *h1[5] = {"-60", "-45", "-30", "-15", "now"};
  static const char *h2[5] = {"00", "06", "12", "18", "24"};
  static const char *h3[5] = {"-6d", "-4d", "-2d", "-1d", "0"};
  for (int i = 0; i < 5; i++) { a1[i] = g_ui.trend_range == 0 ? h1[i] : (g_ui.trend_range == 1 ? h2[i] : h3[i]); a2[i] = NULL; }
  for (int i = 0; i < 5; i++) label(ax, a1[i], F12, C_MUTED);
  R.f = line(cd, "", F12, C_MUTED, lv_pct(100));

  lv_obj_t *g = row(c, 8);
  lv_obj_set_size(g, lv_pct(100), 62);
  for (int i = 0; i < 2; i++) {
    lv_obj_t *x = col(g, 2);
    lv_obj_set_size(x, 144, 62);
    fill(x, C_CARD, 12);
    border(x, C_LINE);
    lv_obj_set_style_pad_all(x, 8, 0);
    line(x, i == 0 ? tr("Yesterday kWh") : tr("This month kWh"), F12, C_MUTED, 126);
    R.arr[1 + i] = line(x, "", F20, C_TEXT, 126);
  }
  tabbar(s_scr, 1);
}
static void upd_trend(void) {
  if (R.h) setf(R.h, "%s", g_ui.clock);
  lv_chart_series_t *ser = (lv_chart_series_t *)R.arr[0];
  int n = g_ui.trend_range == 0 ? 60 : (g_ui.trend_range == 1 ? 24 : 7);
  float mx = 0.01f;
  const float *src = g_ui.trend_range == 0 ? g_ui.bars_min : (g_ui.trend_range == 1 ? g_ui.bars_hour : g_ui.bars_day);
  for (int i = 0; i < n; i++) if (src[i] > mx) mx = src[i];
  float top = mx * 1.15f;
  lv_chart_set_range(R.e, LV_CHART_AXIS_PRIMARY_Y, 0, 1000);
  for (int i = 0; i < n; i++) {
    float v = src[i];
    if (g_ui.trend_range == 1 && i > g_ui.hour_now) v = 0;
    ser->y_points[i] = (lv_coord_t)(v * 1000.0f / top);
  }
  lv_chart_refresh(R.e);
  char b[24];
  if (g_ui.trend_range == 0) {
    thousands(b, sizeof b, (int)(g_ui.p + 0.5f));
    setf(R.a, "%s", tr("Power now"));
    setf(R.b, "%s W", b);
    setf(R.c, "%s", tr("Peak"));
    setf(R.d, "%d W", (int)(mx + 0.5f));
    setf(R.f, "%s", tr("Average W per minute, last hour"));
  } else if (g_ui.trend_range == 1) {
    setf(R.a, "%s", tr("Energy today"));
    setf(R.b, "%.2f kWh", g_ui.e_today_kwh);
    setf(R.c, "%s", tr("Peak power"));
    setf(R.d, "%.2f kW %s %s", g_ui.peak_w / 1000.0f, tr("at"), g_ui.peak_time);
    setf(R.f, "%s", tr("kWh per hour. The latest hour is still filling."));
  } else {
    float s = 0; for (int i = 0; i < 7; i++) s += g_ui.bars_day[i];
    setf(R.a, "%s", tr("Last 7 days"));
    setf(R.b, "%.1f kWh", s);
    setf(R.c, "%s", tr("Best day"));
    setf(R.d, "%.1f kWh", mx);
    setf(R.f, "%s", tr("kWh per day"));
  }
  setf(R.arr[1], "%.1f", g_ui.yesterday_kwh);
  setf(R.arr[2], "%.0f", g_ui.month_kwh);
}

// ------------------------------------------------------------------ M5 settings
static void row_cb(lv_event_t *e) {
  intptr_t k = (intptr_t)lv_event_get_user_data(e);
  activity();
  switch (k) {
    case 0: case 1: case 4: ui_show(SCR_INFO); break;
    case 2: {
      int b = g_ui.brightness >= 100 ? 30 : (g_ui.brightness >= 70 ? 100 : 70);
      if (g_act.set_brightness) g_act.set_brightness(b);
      ui_show(SCR_SETTINGS);
      break;
    }
    case 3: if (g_act.set_lang) g_act.set_lang(g_ui.lang == LANG_EN ? LANG_ID : LANG_EN); break;
    case 5: if (g_act.reset_energy) g_act.reset_energy(); ui_show(SCR_SETTINGS); break;
    case 6: ui_show(SCR_REPAIR); break;
  }
}
static void set_row(lv_obj_t *p, int k, const char *t, const char *v, bool danger, bool last) {
  lv_obj_t *r = row(p, 6);
  lv_obj_set_size(r, lv_pct(100), 44);
  lv_obj_set_style_pad_hor(r, 14, 0);
  align3(r, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
  if (!last) { lv_obj_set_style_border_side(r, LV_BORDER_SIDE_BOTTOM, 0); border(r, C_LINE); }
  lv_obj_add_flag(r, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_bg_color(r, COL(C_RAISE), LV_STATE_PRESSED);
  lv_obj_set_style_bg_opa(r, LV_OPA_COVER, LV_STATE_PRESSED);
  line(r, t, F16, danger ? C_RED : C_TEXT, (v && v[0]) ? 150 : 240);
  lv_obj_t *s = plain(r); lv_obj_set_size(s, 1, 1); lv_obj_set_flex_grow(s, 1);
  if (v && v[0]) { lv_obj_t *l = line(r, v, F12, C_MUTED, 90); lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_RIGHT, 0); }
  if (!danger) label(r, LV_SYMBOL_RIGHT, F12, C_MUTED);
  lv_obj_add_event_cb(r, row_cb, LV_EVENT_CLICKED, (void *)(intptr_t)k);
}
static void build_settings(void) {
  statusbar(s_scr, g_ui.site, false, g_ui.wifi_ok ? 1 : 2, g_ui.server_ok ? 1 : 2, true);
  lv_obj_t *c = content(s_scr, 12, 8);
  lv_obj_set_style_pad_top(c, 2, 0);
  wrap(c, tr("Settings"), F20, C_TEXT, false);
  lv_obj_t *g1 = card(c);
  char a[48], b[24], d[24];
  snprintf(a, sizeof a, "%s", g_ui.ssid);
  set_row(g1, 0, tr("Network"), a, false, false);
  snprintf(a, sizeof a, "%s", g_ui.server_host);
  set_row(g1, 1, tr("Server"), a, false, false);
  snprintf(b, sizeof b, "%d%%", g_ui.brightness);
  set_row(g1, 2, tr("Display"), b, false, false);
  set_row(g1, 3, tr("Language"), g_ui.lang == LANG_ID ? "Indonesia" : "English", false, false);
  snprintf(d, sizeof d, "v%s", g_ui.fw);
  set_row(g1, 4, tr("Device info"), d, false, true);
  line(c, tr("Maintenance"), F12, C_MUTED, lv_pct(100));
  lv_obj_t *g2 = card(c);
  if (g_ui.meter_can_reset) set_row(g2, 5, tr("Reset energy counter"), "", true, false);
  set_row(g2, 6, tr("Re-pair device"), "", true, true);
  tabbar(s_scr, 2);
}

// ------------------------------------------------------------------ M6 device info
static void cb_back_settings(void) { ui_show(SCR_SETTINGS); }
static void info_card(lv_obj_t *p, const char *title, int n, const char *const *k, const char *const *v) {
  lv_obj_t *cd = card(p);
  lv_obj_set_style_pad_all(cd, 8, 0);
  line(cd, title, F12, C_MUTED, lv_pct(100));
  for (int i = 0; i < n; i++) kv_row(cd, k[i], v[i], C_TEXT, 30, i == n - 1);
}
static char ib[18][40];
static void build_info(void) {
  lv_obj_t *h = row(s_scr, 4);
  lv_obj_set_size(h, SCR_W, 48);
  lv_obj_set_style_pad_hor(h, 8, 0);
  align3(h, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *back = plain(h);
  lv_obj_set_size(back, 44, 44);
  lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_center(label(back, LV_SYMBOL_LEFT, F20, C_TEXT));
  lv_obj_add_event_cb(back, ev_cb, LV_EVENT_CLICKED, (void *)cb_back_settings);
  label(h, tr("Device info"), F20, C_TEXT);
  lv_obj_t *sc = col(s_scr, 8);
  lv_obj_set_width(sc, SCR_W);
  lv_obj_set_flex_grow(sc, 1);
  lv_obj_set_style_pad_all(sc, 12, 0);
  lv_obj_add_flag(sc, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(sc, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(sc, LV_SCROLLBAR_MODE_ACTIVE);
  int i = 0;
  snprintf(ib[i++], 40, "%s", g_ui.dev_name);
  snprintf(ib[i++], 40, "%s", g_ui.site);
  snprintf(ib[i++], 40, "%s", g_ui.fw);
  snprintf(ib[i++], 40, "%s", g_ui.chip_id);
  snprintf(ib[i++], 40, "%s", g_ui.ssid);
  snprintf(ib[i++], 40, "%s", g_ui.ip);
  snprintf(ib[i++], 40, "%d dBm", g_ui.rssi);
  snprintf(ib[i++], 40, "%s", g_ui.meter_name);
  snprintf(ib[i++], 40, "0x%02X / %lu", g_ui.meter_addr, (unsigned long)g_ui.meter_baud);
  snprintf(ib[i++], 40, "%d W", g_ui.limit_w);
  snprintf(ib[i++], 40, "%s", g_ui.server_host);
  snprintf(ib[i++], 40, "%d s", g_ui.last_push_s);
  snprintf(ib[i++], 40, "%d", g_ui.queued);
  snprintf(ib[i++], 40, "%lu h %lu m", (unsigned long)(g_ui.uptime_s / 3600), (unsigned long)((g_ui.uptime_s / 60) % 60));
  snprintf(ib[i++], 40, "%lu KB", (unsigned long)g_ui.heap_kb);
  const char *k0[] = {tr("Name"), tr("Site"), tr("Firmware"), tr("Chip ID")};
  const char *v0[] = {ib[0], ib[1], ib[2], ib[3]};
  info_card(sc, tr("Identity"), 4, k0, v0);
  const char *k1[] = {tr("Wi-Fi"), tr("IP address"), tr("Signal")};
  const char *v1[] = {ib[4], ib[5], ib[6]};
  info_card(sc, tr("Network"), 3, k1, v1);
  const char *k2[] = {tr("Sensor"), tr("Modbus"), tr("Power limit")};
  const char *v2[] = {ib[7], ib[8], ib[9]};
  info_card(sc, tr("Energy meter"), 3, k2, v2);
  const char *k3[] = {tr("Endpoint"), tr("Last upload"), tr("Queued readings")};
  const char *v3[] = {ib[10], ib[11], ib[12]};
  info_card(sc, tr("Server"), 3, k3, v3);
  const char *k4[] = {tr("Uptime"), tr("Free memory")};
  const char *v4[] = {ib[13], ib[14]};
  info_card(sc, tr("System"), 2, k4, v4);
}

// ------------------------------------------------------------------ M7 re-pair confirm
static void cb_do_repair(void) { if (g_act.repair) g_act.repair(); }
static void build_repair(void) {
  lv_obj_t *c = col(s_scr, 12);
  lv_obj_set_width(c, SCR_W);
  lv_obj_set_flex_grow(c, 1);
  lv_obj_set_style_pad_all(c, 16, 0);
  align3(c, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *d = col(c, 10);
  lv_obj_set_width(d, lv_pct(100));
  lv_obj_set_height(d, LV_SIZE_CONTENT);
  fill(d, C_CARD, 16);
  border(d, C_LINE);
  lv_obj_set_style_pad_all(d, 16, 0);
  align3(d, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
  circle_icon(d, 52, C_RED_BG, LV_SYMBOL_WARNING, C_RED);
  wrap(d, tr("Re-pair this device?"), F20, C_TEXT, true);
  wrap(d, tr("The saved Wi-Fi, server key and site name are erased and the device restarts in setup mode. Readings stop uploading until you pair it again."), F14, C_MUTED, true);
  button(d, tr("Re-pair"), true, cb_do_repair, C_INK, C_RED);
  button(d, tr("Cancel"), false, cb_back_settings);
}

// ------------------------------------------------------------------ M8 PIN
static void pin_dots_update(void) {
  for (int i = 0; i < 6; i++) {
    lv_obj_t *d = R.arr[i];
    bool on = i < g_ui.pin_len;
    lv_obj_set_style_bg_opa(d, on ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    lv_obj_set_style_bg_color(d, COL(s_pin_wrong ? C_RED : C_AMBER), 0);
    lv_obj_set_style_border_color(d, COL(s_pin_wrong ? C_RED : (on ? C_AMBER : C_MUTED)), 0);
  }
}
static void cb_pin_cancel(void) { g_ui.pin_len = 0; ui_show(SCR_LIVE); }
static void pin_cb(lv_event_t *e) {
  lv_obj_t *m = lv_event_get_target(e);
  uint32_t id = lv_btnmatrix_get_selected_btn(m);
  const char *t = lv_btnmatrix_get_btn_text(m, id);
  if (!t) return;
  activity();
  if (g_ui.pin_lock_secs > 0) return;
  s_pin_wrong = false;
  if (strcmp(t, LV_SYMBOL_BACKSPACE) == 0) {
    if (g_ui.pin_len > 0) s_pin_buf[--g_ui.pin_len] = 0;
  } else if (t[0] >= '0' && t[0] <= '9' && g_ui.pin_len < 6) {
    s_pin_buf[g_ui.pin_len++] = t[0];
    s_pin_buf[g_ui.pin_len] = 0;
  }
  pin_dots_update();
  if (g_act.pin_digit) g_act.pin_digit(g_ui.pin_len);
  if (g_ui.pin_len == 6) {
    bool ok = g_act.pin_enter ? g_act.pin_enter(s_pin_buf) : false;
    g_ui.pin_len = 0; s_pin_buf[0] = 0;
    if (ok) ui_show(SCR_SETTINGS);
    else { s_pin_wrong = true; pin_dots_update(); }
  }
}
static void build_pin(void) {
  statusbar(s_scr, g_ui.site, false, g_ui.wifi_ok ? 1 : 2, 0, true);
  lv_obj_t *c = content(s_scr, 12, 8);
  wrap(c, tr("Enter admin PIN"), F20, C_TEXT, true);
  wrap(c, tr("The 6 digits you set in the REC app"), F12, C_MUTED, true);
  lv_obj_t *dots = row(c, 14);
  lv_obj_set_size(dots, lv_pct(100), 22);
  align3(dots, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  for (int i = 0; i < 6; i++) {
    lv_obj_t *d = plain(dots);
    lv_obj_set_size(d, 14, 14);
    lv_obj_set_style_radius(d, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(d, 2, 0);
    R.arr[i] = d;
  }
  R.a = wrap(c, "", F12, C_MUTED, true);
  static const char *kmap[] = {"1", "2", "3", "\n", "4", "5", "6", "\n", "7", "8", "9", "\n", " ", "0", LV_SYMBOL_BACKSPACE, ""};
  lv_obj_t *m = lv_btnmatrix_create(c);
  lv_obj_remove_style_all(m);
  lv_obj_set_size(m, 264, 4 * 56 + 3 * 8);
  lv_btnmatrix_set_map(m, kmap);
  lv_obj_set_style_pad_gap(m, 8, 0);
  lv_obj_set_style_bg_opa(m, LV_OPA_COVER, LV_PART_ITEMS);
  lv_obj_set_style_bg_color(m, COL(C_CARD), LV_PART_ITEMS);
  lv_obj_set_style_border_width(m, 1, LV_PART_ITEMS);
  lv_obj_set_style_border_color(m, COL(C_LINE), LV_PART_ITEMS);
  lv_obj_set_style_shadow_width(m, 0, LV_PART_ITEMS);
  lv_obj_set_style_radius(m, 12, LV_PART_ITEMS);
  lv_obj_set_style_text_font(m, F28, LV_PART_ITEMS);
  lv_obj_set_style_text_color(m, COL(C_TEXT), LV_PART_ITEMS);
  lv_obj_set_style_bg_color(m, COL(C_RAISE), LV_PART_ITEMS | LV_STATE_PRESSED);
  lv_obj_add_event_cb(m, pin_cb, LV_EVENT_VALUE_CHANGED, NULL);
  lv_btnmatrix_set_btn_ctrl(m, 9, LV_BTNMATRIX_CTRL_HIDDEN);
  lv_obj_t *cb = button(c, tr("Cancel"), false, cb_pin_cancel);
  lv_obj_set_size(cb, 264, 44);
  pin_dots_update();
}
static void upd_pin(void) {
  if (R.h) setf(R.h, "%s", g_ui.clock);
  if (g_ui.pin_lock_secs > 0) setf(R.a, "%s %d s", tr("Keypad locked for"), g_ui.pin_lock_secs);
  else if (s_pin_wrong) setf(R.a, "%s %d", tr("Wrong PIN. Tries left:"), g_ui.pin_tries_left);
  else setf(R.a, "%s", tr("3 wrong tries lock the keypad for 60 s"));
  pin_dots_update();
}

// ------------------------------------------------------------------ dispatch
static uint32_t variant_of(ScreenId id) {
  uint32_t v = (uint32_t)id | ((uint32_t)g_ui.lang << 8);
  switch (id) {
    case SCR_LIVE: v |= (uint32_t)live_banner() << 12 | (g_ui.wifi_ok ? 1u << 16 : 0) | (g_ui.server_ok ? 1u << 17 : 0); break;
    case SCR_CONNECTED: v |= (uint32_t)g_ui.recv_mask << 12; break;
    case SCR_JOINING: v |= (uint32_t)g_ui.join_step << 12; break;
    case SCR_TREND: v |= (uint32_t)g_ui.trend_range << 12 | (g_ui.wifi_ok ? 1u << 16 : 0) | (g_ui.server_ok ? 1u << 17 : 0); break;
    case SCR_SETTINGS: v |= (uint32_t)g_ui.brightness << 12 | (g_ui.wifi_ok ? 1u << 20 : 0) | (g_ui.server_ok ? 1u << 21 : 0); break;
    case SCR_READY: v |= g_ui.meter_ok ? 1u << 12 : 0; break;
    default: break;
  }
  return v;
}
static void build(ScreenId id) {
  memset(&R, 0, sizeof R);
  switch (id) {
    case SCR_PAIR: build_pair(); break;
    case SCR_CONNECTED: build_connected(); break;
    case SCR_JOINING: build_joining(); break;
    case SCR_READY: build_ready(); break;
    case SCR_WIFI_FAIL: build_wifi_fail(); break;
    case SCR_KEY_FAIL: build_key_fail(); break;
    case SCR_LIVE: build_live(); break;
    case SCR_TREND: build_trend(); break;
    case SCR_SETTINGS: build_settings(); break;
    case SCR_INFO: build_info(); break;
    case SCR_REPAIR: build_repair(); break;
    case SCR_PIN: build_pin(); break;
    default: break;
  }
}
static void update(ScreenId id) {
  switch (id) {
    case SCR_PAIR: upd_pair(); break;
    case SCR_JOINING: upd_joining(); break;
    case SCR_READY: upd_ready(); break;
    case SCR_LIVE: upd_live(); break;
    case SCR_TREND: upd_trend(); break;
    case SCR_PIN: upd_pin(); break;
    default: break;
  }
}
void ui_set_animations(bool on) { s_anim = on; }
void ui_init(void) {
  s_scr = NULL;
  s_variant = 0xFFFFFFFF;
  i18n_set_lang(g_ui.lang);
}
void ui_show(ScreenId id) {
  i18n_set_lang(g_ui.lang);
  lv_obj_t *old = s_scr;
  s_scr = scr_new();
  s_id = id;
  s_variant = variant_of(id);
  build(id);
  update(id);
  if (s_anim && old) lv_scr_load_anim(s_scr, LV_SCR_LOAD_ANIM_FADE_ON, 150, 0, true);
  else { lv_scr_load(s_scr); if (old) lv_obj_del(old); }
}
ScreenId ui_current(void) { return s_id; }
void ui_refresh(void) {
  if (!s_scr) { ui_show(s_id); return; }
  if (variant_of(s_id) != s_variant) { ui_show(s_id); return; }
  update(s_id);
}
void ui_set_pin_error(bool wrong) { s_pin_wrong = wrong; }
