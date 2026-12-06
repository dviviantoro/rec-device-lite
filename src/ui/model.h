// Plain data shared between the firmware and the host-side UI simulator.
// No Arduino or ESP-IDF includes here on purpose.
#pragma once
#include <stdint.h>
#include <stdbool.h>

enum ScreenId {
  SCR_PAIR = 0,     // P1 pairing (QR + code)
  SCR_CONNECTED,    // P2 phone connected, settings arriving
  SCR_JOINING,      // P3 joining Wi-Fi / verifying key
  SCR_READY,        // P4 ready
  SCR_WIFI_FAIL,    // P5
  SCR_KEY_FAIL,     // P6
  SCR_LIVE,         // M1 (+ M3 fault / M4 offline banners)
  SCR_TREND,        // M2
  SCR_SETTINGS,     // M5
  SCR_INFO,         // M6
  SCR_REPAIR,       // M7
  SCR_PIN,          // M8
  SCR_COUNT
};

enum Lang { LANG_EN = 0, LANG_ID = 1 };

struct UiModel {
  // identity
  char dev_name[20];       // REC-A1B2
  char site[33];           // Workshop A
  char fw[12];
  char chip_id[24];
  // pairing
  char pop[8];             // 6 digit pairing code
  char qr[200];            // QR payload
  int  pair_secs_left;
  char phone[24];
  uint8_t recv_mask;       // bit0 wifi, bit1 key, bit2 server, bit3 rest
  // network
  char ssid[33];
  char ip[16];
  char server_host[48];
  char key_tail[8];
  int  rssi;               // dBm, 0 = unknown
  int  join_step;          // 0 joining, 1 ip, 2 server, 3 key, 4 done
  int  join_secs_left;
  int  ready_secs_left;
  char err_reason[80];
  char err_code[40];
  int  err_http;
  // status flags
  bool wifi_ok;
  bool server_ok;
  bool meter_ok;
  bool meter_seen;         // at least one good reading since boot
  int  meter_fault_secs;
  int  last_good_age_s;
  int  queued;
  int  storage_pct;
  int  retry_secs;
  int  last_push_s;
  // readings
  float v, i, p, f, pf;
  float e_total_kwh;
  float e_today_kwh;
  int   limit_w;
  // trend
  int   trend_range;       // 0 = 1 h, 1 = today, 2 = 7 days
  float bars_min[60];      // average W per minute, last 60 min
  float bars_hour[24];     // kWh per hour today
  float bars_day[7];       // kWh per day, oldest first
  int   hour_now;
  float yesterday_kwh;
  float month_kwh;
  float peak_w;
  char  peak_time[8];
  // misc
  char clock[8];           // "14:32" or "--:--"
  int  lang;
  int  brightness;         // 10..100
  bool pin_set;
  int  pin_len;            // digits typed
  int  pin_lock_secs;      // >0 = keypad locked
  int  pin_tries_left;
  int  meter_addr;
  uint32_t meter_baud;
  char meter_name[28];     // profile name, for example "Eastron SDM630"
  bool meter_can_reset;    // only the PZEM can reset its energy counter; other meters are read only
  uint32_t uptime_s;
  uint32_t heap_kb;
  bool offline_mode;       // user chose "continue offline"
};

struct UiActions {
  void (*continue_offline)(void);
  void (*set_lang)(int lang);
  void (*retry)(void);                 // P5 / P6
  void (*back_to_pairing)(void);
  void (*open_dashboard)(void);        // P4
  bool (*pin_enter)(const char *pin);  // true = accepted
  void (*pin_digit)(int digits);       // number of digits typed so far
  void (*reset_energy)(void);
  void (*repair)(void);                // erase credentials and restart in setup mode
  void (*set_brightness)(int pct);
  void (*touch)(void);                 // any user activity
};
