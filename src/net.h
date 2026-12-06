#pragma once
#include <Arduino.h>

struct NetStatus {
  bool wifi;
  bool server;
  int  rssi;
  char ip[16];
  int  last_push_s;     // seconds since the last accepted upload (-1 never)
  int  queued;          // readings waiting in flash
  int  storage_pct;
  int  retry_secs;
};

void net_begin_run();                 // RUN mode: join the saved Wi-Fi and start the upload task
NetStatus net_status();
int  net_hello(const char *url, const char *key, char *err, size_t errn);   // HTTP status, or <= 0 on failure
void net_start_ntp();
