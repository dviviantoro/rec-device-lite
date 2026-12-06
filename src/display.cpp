#include <Arduino.h>
#include <Wire.h>
#include <TFT_eSPI.h>
#include <lvgl.h>
#include "display.h"

#define GT_SDA 33
#define GT_SCL 32
#define GT_INT 21
#define GT_RST 25
#define GT_ADDR 0x5D
#define TOUCH_SWAP_XY 0
#define TOUCH_INVERT_X 0
#define TOUCH_INVERT_Y 0
#define SCREEN_W 320
#define SCREEN_H 480
#define BL_PIN 27
#define BL_CH 3
#define DRAW_LINES 24

static TFT_eSPI tft = TFT_eSPI();
static lv_disp_draw_buf_t drawBuf;
static lv_color_t *buf1, *buf2;
static lv_disp_drv_t dispDrv;
static lv_indev_drv_t indevDrv;
static uint32_t lastTouch = 0;
static uint32_t lastTick = 0;

static void flush(lv_disp_drv_t *drv, const lv_area_t *a, lv_color_t *c) {
  uint32_t w = a->x2 - a->x1 + 1, h = a->y2 - a->y1 + 1;
  tft.dmaWait();
  tft.setAddrWindow(a->x1, a->y1, w, h);
  tft.pushPixelsDMA((uint16_t *)&c->full, w * h);
  lv_disp_flush_ready(drv);
}

static bool gtRead(uint16_t reg, uint8_t *b, uint8_t n) {
  Wire.beginTransmission(GT_ADDR);
  Wire.write(reg >> 8); Wire.write(reg & 0xFF);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom((int)GT_ADDR, (int)n) != n) return false;
  for (uint8_t i = 0; i < n; i++) b[i] = Wire.read();
  return true;
}
static void gtClear() {
  Wire.beginTransmission(GT_ADDR);
  Wire.write(0x81); Wire.write(0x4E); Wire.write(0);
  Wire.endTransmission();
}
static void gtInit() {
  pinMode(GT_RST, OUTPUT); pinMode(GT_INT, OUTPUT);
  digitalWrite(GT_INT, LOW); digitalWrite(GT_RST, LOW);
  delay(10);
  digitalWrite(GT_RST, HIGH);
  delay(10);
  pinMode(GT_INT, INPUT);
  delay(60);
  Wire.begin(GT_SDA, GT_SCL);
  Wire.setClock(400000);
}
static void touchRead(lv_indev_drv_t *, lv_indev_data_t *data) {
  static int16_t lx = 0, ly = 0;
  static bool pressed = false;
  uint8_t st;
  if (gtRead(0x814E, &st, 1) && (st & 0x80)) {
    uint8_t n = st & 0x0F;
    if (n > 0) {
      uint8_t p[5];
      if (gtRead(0x814F, p, 5)) {
        int x = p[1] | (p[2] << 8), y = p[3] | (p[4] << 8);
#if TOUCH_SWAP_XY
        { int t = x; x = y; y = t; }
#endif
#if TOUCH_INVERT_X
        x = SCREEN_W - 1 - x;
#endif
#if TOUCH_INVERT_Y
        y = SCREEN_H - 1 - y;
#endif
        lx = constrain(x, 0, SCREEN_W - 1);
        ly = constrain(y, 0, SCREEN_H - 1);
        pressed = true;
        lastTouch = millis();
      }
    } else pressed = false;
    gtClear();
  }
  data->point.x = lx; data->point.y = ly;
  data->state = pressed ? LV_INDEV_STATE_PR : LV_INDEV_STATE_REL;
}

void display_set_brightness(int pct) {
  pct = constrain(pct, 0, 100);
  ledcWrite(BL_CH, (uint32_t)(pct * 255 / 100));
}
uint32_t display_last_touch_ms() { return lastTouch; }

void display_begin() {
  tft.init();
  tft.setRotation(0);
  tft.fillScreen(TFT_BLACK);
  tft.initDMA();
  tft.startWrite();
  ledcSetup(BL_CH, 5000, 8);
  ledcAttachPin(BL_PIN, BL_CH);
  ledcWrite(BL_CH, 0);
  gtInit();
  lv_init();
  buf1 = (lv_color_t *)heap_caps_malloc(SCREEN_W * DRAW_LINES * sizeof(lv_color_t), MALLOC_CAP_DMA);
  buf2 = (lv_color_t *)heap_caps_malloc(SCREEN_W * DRAW_LINES * sizeof(lv_color_t), MALLOC_CAP_DMA);
  if (!buf1 || !buf2) { Serial.println("FATAL: draw buffers"); delay(1000); ESP.restart(); }
  lv_disp_draw_buf_init(&drawBuf, buf1, buf2, SCREEN_W * DRAW_LINES);
  lv_disp_drv_init(&dispDrv);
  dispDrv.hor_res = SCREEN_W; dispDrv.ver_res = SCREEN_H;
  dispDrv.flush_cb = flush; dispDrv.draw_buf = &drawBuf;
  lv_disp_drv_register(&dispDrv);
  lv_indev_drv_init(&indevDrv);
  indevDrv.type = LV_INDEV_TYPE_POINTER;
  indevDrv.read_cb = touchRead;
  lv_indev_drv_register(&indevDrv);
  lastTick = millis();
}

void display_tick() {
  uint32_t now = millis();
  lv_tick_inc(now - lastTick);
  lastTick = now;
  lv_timer_handler();
}
