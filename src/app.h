#pragma once
#include <Arduino.h>

struct Config {
  char ssid[33];
  char psk[65];
  char key[65];      // device key (bearer token)
  char url[97];      // e.g. https://api.example.com/v1  or  http://192.168.1.10:8080/v1
  char site[33];
  char pin_salt[17];
  char pin_hash[65]; // hex sha256(salt + pin); empty = no PIN
  uint16_t limit_w;
  int32_t  tz_s;     // seconds east of UTC
  uint16_t interval_s;
  uint8_t  lang;     // 0 EN, 1 ID
  uint8_t  brightness;
  char     meter[16];   // meter profile key, see meter_profiles.cpp ("pzem", "sdm630", ...)
  uint8_t  maddr;       // Modbus address of the meter
  uint32_t mbaud;       // RS-485 baud rate
  uint8_t  mpar;        // 0 8N1, 1 8E1, 2 8O1, 3 8N2
  bool     configured;
};
extern Config g_cfg;

// config_store
bool cfg_load();                       // true if a complete configuration is stored
void cfg_save();
void cfg_erase_credentials();          // used by "Re-pair"
void cfg_set_pin(const char *pin);     // "" clears
bool cfg_check_pin(const char *pin);
void cfg_save_brightness(int pct);
void cfg_save_lang(int lang);
void cfg_defaults();

// helpers
void device_name(char *out, size_t n);      // REC-A1B2
void chip_id(char *out, size_t n);          // 24:0A:C4:12:A1:B2
bool time_valid();
void clock_text(char *out, size_t n);       // "14:32" or "--:--"
