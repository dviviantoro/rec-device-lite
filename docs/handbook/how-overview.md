# The big picture

This chapter is for people who want to change the project or understand how it works. It shows the parts and how they fit together. You do not need it to build a device.

```
                         ┌──────────────────────── ESP32-3248S035 ────────────────────────┐
  meter ──UART/RS-485──► │ meter task ──► MeterReading ──┬──► stats ──► LVGL screens       │
  (PZEM or Modbus)       │ (profile table,               │                                 │
                         │  Modbus RTU)                  └──► push task ──► HTTP POST ─────┼──► server
                         │                                       │                         │
                         │                              OfflineStore (SPIFFS queue)        │
                         │                                                                 │
  phone / browser ──BLE─►│ prov (protocomm sec1 + "rec-cfg") ──► Config (NVS) ──► restart  │
                         └─────────────────────────────────────────────────────────────────┘
```

## The parts

| Part | Folder | What it is |
|---|---|---|
| Firmware (the device's software) | `src/` | Arduino framework on ESP32, built with PlatformIO. LVGL 8.3 draws the screens, with TFT_eSPI and ArduinoJson |
| Screen simulator | `sim/` | builds `src/ui/ui.cpp` for a computer, draws each screen to a picture and checks that everything fits |
| Computer tests | `tools/` | tests of the meter profiles and the offline store, in plain C++ |
| Test server | `server/` | Node, no extra libraries: the device interface, a dashboard, and the pairing page |
| Pairing page | `app/` | Vite and TypeScript, Web Bluetooth and Web Serial, and a pretend device |
| Handbook | `docs/handbook/` | this book, published with the pairing page |
| Research | `docs/power-meter-research.md` | register maps and the evidence for each meter profile |
| Circuit board | `hardware/rec-modbus/` | the KiCad design of the interface board |

A **meter profile** is one row of a table that says where each value is inside a meter. A **task** is a small program that runs alongside the others.

## Two start-up modes

| Mode | When | What runs |
|---|---|---|
| **SETUP** | nothing is saved yet | Bluetooth pairing, screens P1 to P6 |
| **RUN** | settings are saved | Wi-Fi, meter, sender, screens M1 to M8. The memory of the Bluetooth controller is freed at start, so Wi-Fi, TLS and LVGL have enough |

A successful pairing saves the settings and restarts into RUN. Bluetooth does not run again until you pair again. The two modes never run at the same time. That is what makes the memory fit.

## The tasks

| Task | Core, priority, stack | Job |
|---|---|---|
| Arduino `loop` | core 1 | screens, touch, button actions, data for the screens, dimming |
| `meter` | core 1, 2, 6 KB | asks the meter every second, decodes the answer, keeps the latest `MeterReading` and the fault timer |
| `push` | core 0, 1, 12 KB | watches Wi-Fi, says `hello` to the server, builds records, sends them, runs the offline queue, fixes the time |
| Bluetooth host task | (protocomm) | runs the `rec-cfg` handler. It only keeps what it receives. `prov_tick()` on the main task applies it |
| `hello` | 8 KB, short life | the server check during pairing |

The tasks share data through small structures: `g_ui` (what the screens read, see `src/ui/model.h`), `g_act` (the actions the screens can call), `NetStatus` (a copy of the network state, taken without a lock) and `g_cfg` (the settings).

## Where things are stored

| What | Where | Notes |
|---|---|---|
| Settings | NVS (the ESP32's small settings memory), namespace `rec` | `ssid psk key url site psalt phash limit tz intv lang bri ok mtr maddr mbaud mpar`. The Wi-Fi password and device key are **not encrypted** |
| Offline queue | SPIFFS (a small file system in flash memory), files `q<n>.q` and `q<n>.u` | see [the offline queue](how-firmware.md#the-offline-queue) |
| Trend figures | NVS, saved every 5 minutes and at midnight | energy per hour and per day. The per-minute graph is kept in working memory only |
| Program | one 3 MB space (`huge_app` layout), 896 KB SPIFFS | no update over Wi-Fi: two copies of the program do not fit |

## Security

- Pairing uses Espressif's protocomm **security 1**: an X25519 key exchange, mixed with SHA-256 of the 6-digit pairing code, then AES-256-CTR encryption. Someone in Bluetooth range **without** the code cannot connect. The code is random and new at every start of setup mode and every 5 minutes.
- The admin PIN is stored as `SHA-256(salt + pin)` with a random salt, compared in constant time, and locked for 60 seconds after three wrong tries.
- The device key is sent with every request in the `Authorization` header.
- HTTPS checks the server against the Mozilla certificate list built into the program. The `release` build refuses `http://`.

> **Not protected:** NVS and flash memory are not encrypted. Anyone with the device and a USB cable can read the Wi-Fi password and key. Pairing checks nothing about the phone beyond the code on the screen.

## Decisions already made

These were agreed with the project owner. Change them on purpose, not by accident.

| Topic | Choice | Why |
|---|---|---|
| Setting up | Espressif Bluetooth provisioning with one extra endpoint | well documented and secure. A phone app was wished for first, later replaced by a web page |
| Sending | HTTPS POST of JSON | simple servers, works through firewalls |
| Meters | one per device, totals only (no per-phase screens), read only except the PZEM reset | keeps the screens and safety simple |
| Admin PIN | 6 digits, set during pairing, no factory PIN | |
| Language | English and Indonesian | |
| Screen | upright; kWh only (no tariffs or costs) | |
| Server interface | unchanged by the meter work: only `/hello` and `/readings` | |
| Memory layout | `huge_app` (3 MB program, no update over Wi-Fi) | two update spaces do not fit |
| Companion app | a web page only (Web Bluetooth). The React Native app was dropped on 2026-12-07 | nothing to install |
| Offline storage | about 7 days: every reading for 1 hour, then one per 30 seconds, oldest dropped when full | |
