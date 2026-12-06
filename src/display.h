#pragma once
void display_begin();            // TFT + LVGL + touch
void display_set_brightness(int pct);
void display_tick();             // lv_timer_handler + LVGL tick
uint32_t display_last_touch_ms();
