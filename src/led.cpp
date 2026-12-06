// On-board RGB LED (GPIO 4 / 16 / 17, active low). Pins taken from the washable-node firmware; verify on this unit.
#include "led.h"
#include <Arduino.h>

#define LED_R 4
#define LED_G 16
#define LED_B 17
#define CH_R 4
#define CH_G 5
#define CH_B 6
#define LEVEL 90        // overall brightness 0..255

static LedMode mode = LED_OFF;
static uint32_t t_mode = 0;

static void rgb(uint8_t r, uint8_t g, uint8_t b) {
  ledcWrite(CH_R, 255 - (r * LEVEL / 255));
  ledcWrite(CH_G, 255 - (g * LEVEL / 255));
  ledcWrite(CH_B, 255 - (b * LEVEL / 255));
}
void led_begin() {
  const int pins[3] = {LED_R, LED_G, LED_B};
  const int ch[3] = {CH_R, CH_G, CH_B};
  for (int i = 0; i < 3; i++) { ledcSetup(ch[i], 5000, 8); ledcAttachPin(pins[i], ch[i]); }
  rgb(0, 0, 0);
}
void led_set(LedMode m) { if (m != mode) { mode = m; t_mode = millis(); } }
void led_tick() {
  uint32_t t = millis() - t_mode;
  switch (mode) {
    case LED_OFF: rgb(0, 0, 0); break;
    case LED_PAIRING: ((t / 800) & 1) ? rgb(0, 0, 0) : rgb(0, 60, 255); break;       // blue, slow blink
    case LED_LINKED: rgb(0, 60, 255); break;                                          // blue, solid
    case LED_JOINING: {                                                               // amber, pulsing
      float k = 0.5f + 0.5f * sinf(t / 180.0f);
      rgb((uint8_t)(255 * k), (uint8_t)(140 * k), 0);
      break;
    }
    case LED_ONLINE: rgb(0, 220, 60); break;                                          // green
    case LED_OFFLINE: rgb(255, 140, 0); break;                                        // amber, solid
    case LED_FAULT: rgb(255, 0, 0); break;                                            // red, solid
    case LED_ERROR:                                                                   // red, 3 flashes then solid
      if (t < 1800) ((t / 300) & 1) ? rgb(0, 0, 0) : rgb(255, 0, 0);
      else rgb(255, 0, 0);
      break;
  }
}
