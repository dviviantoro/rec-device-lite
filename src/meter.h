#pragma once
#include <Arduino.h>

struct MeterReading {
  float v, i, p, f, pf;
  double e_wh;           // Wh, double: industrial meters count past what a float can resolve
  uint16_t alarm;
  bool ok;               // last poll succeeded
  bool seen;             // at least one good poll since boot
  uint32_t fail_since_ms;
  uint32_t last_ok_ms;
};

void meter_begin();                 // starts the polling task (Serial2) with the profile, address and serial format from g_cfg
MeterReading meter_get();
int  meter_fail_secs();             // seconds since the meter last answered (0 if ok)
bool meter_can_reset();             // true only for the PZEM: every other meter is read only
bool meter_reset_energy();          // PZEM "reset energy" command, ignored for other meters
const char *meter_name();           // profile name for the screen
