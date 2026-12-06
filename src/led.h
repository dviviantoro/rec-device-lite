#pragma once
enum LedMode { LED_OFF, LED_PAIRING, LED_LINKED, LED_JOINING, LED_ONLINE, LED_OFFLINE, LED_FAULT, LED_ERROR };
void led_begin();
void led_set(LedMode m);
void led_tick();          // call from loop()
