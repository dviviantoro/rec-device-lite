#pragma once
#include <Arduino.h>

struct MeterReading {
  float v, i, p, e_wh, f, pf;
  uint16_t alarm;
  bool ok;               // last poll succeeded
  bool seen;             // at least one good poll since boot
  uint32_t fail_since_ms;
  uint32_t last_ok_ms;
};

void meter_begin();                 // starts the polling task (Serial2, 9600 8N1)
MeterReading meter_get();
int  meter_fail_secs();             // seconds since the meter last answered (0 if ok)
bool meter_reset_energy();          // PZEM "reset energy" command
