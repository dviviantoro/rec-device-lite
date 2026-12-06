#pragma once
#include "model.h"

extern UiModel g_ui;
extern UiActions g_act;

void ui_init(void);                 // call after lv_init + display registration
void ui_show(ScreenId id);          // switch screen (rebuilds it)
ScreenId ui_current(void);
void ui_refresh(void);              // call ~4x per second; updates labels, rebuilds on structural change
void ui_set_animations(bool on);    // screen fade on/off (off in the host simulator)
void ui_set_pin_error(bool wrong);  // flash PIN dots after a wrong code
