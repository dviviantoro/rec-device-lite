# Architecture

## The big picture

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

## Parts

| Part | Where | What it is |
|---|---|---|
| Firmware | `src/` | Arduino framework on ESP32, PlatformIO, LVGL 8.3 for the screens, TFT_eSPI, ArduinoJson |
| UI simulator | `sim/` | compiles `src/ui/ui.cpp` for a computer, renders each screen to PNG and checks bounds |
| Host tests | `tools/` | meter profile tests and offline store tests, plain C++ |
| Test server | `server/` | Node, no dependencies: the device API, a dashboard, serves the pairing page |
| Pairing page | `app/` | Vite + TypeScript, Web Bluetooth and Web Serial, a simulated device |
| Handbook | `docs/handbook/` | this book, built to the Pages site |
| Research | `docs/power-meter-research.md` | register maps and the evidence for each meter profile |

## Two boot modes

| Mode | When | What runs |
|---|---|---|
| **SETUP** | nothing saved in NVS | Bluetooth pairing, screens P1 to P6 |
| **RUN** | settings saved | Wi-Fi, meter, uploader, screens M1 to M8. The Bluetooth controller's memory is released at boot so that Wi-Fi, TLS and LVGL have the RAM |

A successful pairing saves the configuration and **restarts** into RUN. Bluetooth does not run again until the device is re-paired. The two modes never run together, which is what makes the RAM fit.

## Tasks

| Task | Core, priority, stack | Does |
|---|---|---|
| Arduino `loop` | core 1 | LVGL, touch, UI actions, model sync, dimming |
| `meter` | core 1, 2, 6 KB | polls the meter every second, decodes, keeps the latest `MeterReading` and the fault timer |
| `push` | core 0, 1, 12 KB | Wi-Fi supervision, server `hello`, builds records, uploads, the offline queue, the clock fix-up |
| Bluetooth host task | (protocomm) | runs the `rec-cfg` handler. It only stages what it receives. `prov_tick()` on the main task applies it |
| `hello` | 8 KB, short lived | the server check during pairing |

Data is shared through small structs: `g_ui` (what the screens read, see `src/ui/model.h`), `g_act` (callbacks the screens call), `NetStatus` (a copy taken under no lock, fields are plain values), and `g_cfg` (the configuration).

## Storage

| What | Where | Notes |
|---|---|---|
| Settings | NVS namespace `rec` | `ssid psk key url site psalt phash limit tz intv lang bri ok mtr maddr mbaud mpar`. Wi-Fi password and key are **stored unencrypted** |
| Offline queue | SPIFFS, files `q<n>.q` / `q<n>.u` | see [Firmware](22-firmware.md#the-offline-queue) |
| Trend statistics | NVS (saved every 5 minutes and at midnight rollover) | hourly and daily energy; the per-minute graph lives in RAM only |
| Program | one 3 MB slot (`huge_app` layout), 896 KB SPIFFS | no over-the-air update: the image does not fit two slots |

## Security model

- Pairing uses Espressif's protocomm **security 1**: an X25519 key exchange whose key is mixed with SHA-256 of the 6-digit pairing code, then AES-256-CTR. Someone in Bluetooth range **without** the code cannot complete the handshake. The code is random, new at every boot of setup mode and every 5 minutes.
- The admin PIN is stored as `SHA-256(salt + pin)` with a random salt, compared in constant time, with a 60 s lockout after three wrong tries.
- The device key is a bearer token sent in the `Authorization` header.
- HTTPS validates against the Mozilla certificate bundle embedded at build time. The `release` build refuses `http://`.
- **Not protected:** NVS and flash are not encrypted, so anyone with the device and a USB cable can read the Wi-Fi password and key. Pairing does not authenticate the *phone* beyond the code on the device screen.

## Decisions already made

These were settled with the project owner. Change them deliberately.

| Decision | Choice | Why / notes |
|---|---|---|
| Provisioning | Espressif BLE provisioning with one custom endpoint | well documented, secure; a phone app was the original wish, later replaced by a web page |
| Upload | HTTPS POST of JSON | simple servers, works through firewalls |
| Meters | one per device; totals only (no per-phase screens); read only except the PZEM reset | keeps the UI and the safety story simple |
| Admin PIN | 6 digits, set during pairing, no factory default | |
| Language | English and Indonesian, switchable | |
| Orientation | portrait; kWh only (no tariffs or costs) | |
| Server API | unchanged by the meter work | `/hello` and `/readings` only |
| Flash layout | `huge_app` (3 MB app, no OTA) | the image does not fit two OTA slots |
| Companion app | **web page only** (Web Bluetooth); the React Native app was dropped on 2026-12-07 | nothing to install, runs from GitHub Pages |
| Offline storage | about 7 days: full rate for 1 hour, then one reading per 30 s; drop the oldest when full | |

Next: [Build and test](21-build-and-test.md).
