#pragma once
#include "ui/model.h"
void stats_begin();
void stats_on_reading(float p_w, double e_wh);   // call once per second with a valid reading
void stats_fill(UiModel &m);                    // bars, today, yesterday, month, peak
void stats_save();                              // writes to flash (call every few minutes)
void stats_energy_was_reset();                  // PZEM counter went back to 0
