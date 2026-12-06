#pragma once
#include <Arduino.h>

// Bluetooth pairing (Espressif protocomm: Curve25519 + AES-256-CTR session, proof of possession = the
// 6-digit code on screen) with one custom JSON endpoint, "rec-cfg".
enum ProvPhase { PP_ADVERT, PP_CONNECTED, PP_JOINING, PP_READY, PP_WIFI_FAIL, PP_KEY_FAIL };

void prov_begin();                 // call in SETUP mode after the display is up
void prov_tick();                  // call from loop()
void prov_retry();                 // UI: Retry on P5 / P6
void prov_back_to_pairing();       // UI: Back to pairing
void prov_open_dashboard();        // UI: Open dashboard on P4
ProvPhase prov_phase();
