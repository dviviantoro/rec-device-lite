#include "app.h"
#include "meter_profiles.h"
#include <Preferences.h>
#include <WiFi.h>
#include <mbedtls/sha256.h>
#include <time.h>

Config g_cfg;
static Preferences prefs;

void cfg_defaults() {
  memset(&g_cfg, 0, sizeof g_cfg);
  g_cfg.limit_w = 4400;
  g_cfg.tz_s = 7 * 3600;
  g_cfg.interval_s = 5;
  g_cfg.brightness = 70;
  snprintf(g_cfg.meter, sizeof g_cfg.meter, "pzem");
  g_cfg.maddr = 0xF8;
  g_cfg.mbaud = 9600;
  g_cfg.mpar = 0;
}

bool cfg_load() {
  cfg_defaults();
  if (!prefs.begin("rec", true)) return false;
  prefs.getString("ssid", g_cfg.ssid, sizeof g_cfg.ssid);
  prefs.getString("psk", g_cfg.psk, sizeof g_cfg.psk);
  prefs.getString("key", g_cfg.key, sizeof g_cfg.key);
  prefs.getString("url", g_cfg.url, sizeof g_cfg.url);
  prefs.getString("site", g_cfg.site, sizeof g_cfg.site);
  prefs.getString("psalt", g_cfg.pin_salt, sizeof g_cfg.pin_salt);
  prefs.getString("phash", g_cfg.pin_hash, sizeof g_cfg.pin_hash);
  g_cfg.limit_w = prefs.getUShort("limit", g_cfg.limit_w);
  g_cfg.tz_s = prefs.getInt("tz", g_cfg.tz_s);
  g_cfg.interval_s = prefs.getUShort("intv", g_cfg.interval_s);
  g_cfg.lang = prefs.getUChar("lang", 0);
  g_cfg.brightness = prefs.getUChar("bri", 70);
  g_cfg.configured = prefs.getBool("ok", false);
  prefs.getString("mtr", g_cfg.meter, sizeof g_cfg.meter);
  g_cfg.maddr = prefs.getUChar("maddr", g_cfg.maddr);
  g_cfg.mbaud = prefs.getUInt("mbaud", g_cfg.mbaud);
  g_cfg.mpar = prefs.getUChar("mpar", g_cfg.mpar);
  prefs.end();
  if (!mp_find(g_cfg.meter)) snprintf(g_cfg.meter, sizeof g_cfg.meter, "pzem");   // unknown key from a newer app: fall back
  if (g_cfg.maddr < 1 || g_cfg.maddr > 248) g_cfg.maddr = 0xF8;
  if (g_cfg.mbaud < 1200 || g_cfg.mbaud > 115200) g_cfg.mbaud = 9600;
  if (g_cfg.mpar > 3) g_cfg.mpar = 0;
  if (g_cfg.interval_s < 1) g_cfg.interval_s = 5;
  if (g_cfg.limit_w < 100) g_cfg.limit_w = 4400;
  if (g_cfg.brightness < 10) g_cfg.brightness = 70;
  return g_cfg.configured && g_cfg.ssid[0] && g_cfg.key[0] && g_cfg.url[0];
}

void cfg_save() {
  prefs.begin("rec", false);
  prefs.putString("ssid", g_cfg.ssid);
  prefs.putString("psk", g_cfg.psk);
  prefs.putString("key", g_cfg.key);
  prefs.putString("url", g_cfg.url);
  prefs.putString("site", g_cfg.site);
  prefs.putString("psalt", g_cfg.pin_salt);
  prefs.putString("phash", g_cfg.pin_hash);
  prefs.putUShort("limit", g_cfg.limit_w);
  prefs.putInt("tz", g_cfg.tz_s);
  prefs.putUShort("intv", g_cfg.interval_s);
  prefs.putUChar("lang", g_cfg.lang);
  prefs.putUChar("bri", g_cfg.brightness);
  prefs.putBool("ok", g_cfg.configured);
  prefs.putString("mtr", g_cfg.meter);
  prefs.putUChar("maddr", g_cfg.maddr);
  prefs.putUInt("mbaud", g_cfg.mbaud);
  prefs.putUChar("mpar", g_cfg.mpar);
  prefs.end();
}

void cfg_erase_credentials() {
  prefs.begin("rec", false);
  prefs.remove("ssid"); prefs.remove("psk"); prefs.remove("key"); prefs.remove("url");
  prefs.remove("site"); prefs.remove("psalt"); prefs.remove("phash");
  prefs.putBool("ok", false);
  prefs.end();
  g_cfg.configured = false;
}

void cfg_save_brightness(int pct) {
  g_cfg.brightness = pct;
  prefs.begin("rec", false);
  prefs.putUChar("bri", pct);
  prefs.end();
}
void cfg_save_lang(int lang) {
  g_cfg.lang = lang;
  prefs.begin("rec", false);
  prefs.putUChar("lang", lang);
  prefs.end();
}

static void hash_pin(const char *salt, const char *pin, char *hex /*65*/) {
  uint8_t d[32];
  mbedtls_sha256_context c;
  mbedtls_sha256_init(&c);
  mbedtls_sha256_starts(&c, 0);
  mbedtls_sha256_update(&c, (const unsigned char *)salt, strlen(salt));
  mbedtls_sha256_update(&c, (const unsigned char *)pin, strlen(pin));
  mbedtls_sha256_finish(&c, d);
  mbedtls_sha256_free(&c);
  for (int i = 0; i < 32; i++) sprintf(hex + i * 2, "%02x", d[i]);
}

void cfg_set_pin(const char *pin) {
  if (!pin || !pin[0]) { g_cfg.pin_salt[0] = 0; g_cfg.pin_hash[0] = 0; return; }
  uint32_t r1 = esp_random(), r2 = esp_random();
  snprintf(g_cfg.pin_salt, sizeof g_cfg.pin_salt, "%08x%08x", (unsigned)r1, (unsigned)r2);
  hash_pin(g_cfg.pin_salt, pin, g_cfg.pin_hash);
}

bool cfg_check_pin(const char *pin) {
  if (!g_cfg.pin_hash[0]) return true;
  char h[65];
  hash_pin(g_cfg.pin_salt, pin, h);
  uint8_t diff = 0;                                   // constant-time compare
  for (int i = 0; i < 64; i++) diff |= (uint8_t)(h[i] ^ g_cfg.pin_hash[i]);
  return diff == 0;
}

void device_name(char *out, size_t n) {
  uint8_t m[6];
  esp_efuse_mac_get_default(m);
  snprintf(out, n, "REC-%02X%02X", m[4], m[5]);
}
void chip_id(char *out, size_t n) {
  uint8_t m[6];
  esp_efuse_mac_get_default(m);
  snprintf(out, n, "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
}
bool time_valid() { return time(nullptr) > 1700000000; }
void clock_text(char *out, size_t n) {
  if (!time_valid()) { snprintf(out, n, "--:--"); return; }
  time_t t = time(nullptr) + g_cfg.tz_s;
  struct tm tm;
  gmtime_r(&t, &tm);
  snprintf(out, n, "%02d:%02d", tm.tm_hour, tm.tm_min);
}
