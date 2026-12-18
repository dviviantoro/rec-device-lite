# REC Energy Monitor (ESP32-3248S035)

A wall-mounted energy monitor. A **PZEM-004T v3** meter feeds an **ESP32-3248S035** (3.5" 320x480 touch display). The device shows live readings and pushes them to a server over Wi-Fi.

**Website:** <https://dviviantoro.github.io/rec-device-lite/> is the home page. The step-by-step handbook, from buying parts to a mounted meter, is at <https://dviviantoro.github.io/rec-device-lite/handbook/> (source in [docs/handbook](docs/handbook/index.md)), and the pairing tool is at <https://dviviantoro.github.io/rec-device-lite/pair/>.

Wi-Fi, the server address and the device key are **not typed on the device**. A web page on a phone (Chrome, Web Bluetooth) pairs with the ESP32 over Bluetooth LE and sends them, the way a Bardi smart-home device is set up.

```
  mains ── PZEM-004T v3 ──UART──► ESP32-3248S035 ──Wi-Fi / HTTPS──► your server
  (or an existing meter over RS-485 Modbus RTU: Eastron, Carlo Gavazzi, Lovato, Siemens, ABB)
                                       ▲
                          Bluetooth LE │ (setup only)
                                  phone app
```

---

## Status

| Part | Folder | State |
|---|---|---|
| Firmware (display UI, meter drivers, BLE pairing, uploader, offline buffer) | `src/` | Source complete. See "Verification" below. |
| Meter profile tests (host side) | `tools/` | Working. `make -C tools test`: 301 meter checks and 45 offline-store checks. |
| UI simulator (host-side layout check) | `sim/` | Working. 18 screens x 2 languages, 0 layout problems. |
| Test server (Node, no dependencies) | `server/` | Working. `npm test` in `server/`, 11 tests. See [server/README.md](server/README.md). |
| Pairing web app (TypeScript, Web Bluetooth) | `app/` | Working in a browser against a simulated device, and against an independent implementation of the protocol (21 tests, 33 browser checks), and can flash the firmware to a fresh ESP32 from desktop Chrome. **Never run against a real device.** See [app/README.md](app/README.md). |

Everything needed for an end-to-end run is in the repo: flash the firmware, start the server, pair from Chrome. That run has not been done yet, so expect small fixes on the first real attempt. Without hardware you can still build and flash the firmware, run it with the simulated meter, look at every screen, and walk through pairing against the app's simulated device.

### Verification

- **Layout:** `make -C sim run` renders every screen in English and Indonesian and checks that no widget leaves the display or its parent. Last run: 0 problems.
- **Firmware build:** all three environments (`esp32-3248s035`, `sim`, `release`) build and link: RAM 22.7 %, flash 72.4 to 72.5 % of the 3 MB app slot (2.28 MB image). Checked 2026-12-07 after the offline store was added. The BLE provisioning symbols link.
- **Meter drivers:** `make -C tools test` checks the Modbus framing, decoding and read plan of every meter profile against the vendors' own example frames and a strict simulated slave. This proves the code matches the manuals, not that a real meter answers.
- **Not tested on hardware:** every meter (including the PZEM after the driver rewrite), the RS-485 pins, the BLE handshake against a real phone, touch orientation and the LED pins. Each is listed under [Known gaps](#known-gaps).

---

## Features

- **Live screen:** active power, voltage, current, frequency, power factor, today and total kWh, a gauge against a configurable power limit.
- **Trend screen:** energy per hour for today, per day for 7 days, and watts per minute for the last hour.
- **Settings:** brightness, language (English / Indonesian), device info, reset energy counter, re-pair. Settings are guarded by a 6-digit admin PIN.
- **Pairing from a phone:** secure BLE session, Wi-Fi scan list, credentials and settings sent in one go, live progress on the device screen, clear errors for a wrong Wi-Fi password and for a rejected device key.
- **Upload:** HTTPS POST of JSON readings every few seconds with a bearer key.
- **Offline buffer:** while Wi-Fi or the server is down, readings are stored in flash (about 7 days) with their timestamps and sent oldest first when it is back. See [Offline buffer](#offline-buffer).
- **Status LED:** blue pairing, amber joining or offline, green online, red fault.
- **Portrait only**, kWh only (no cost display), Indonesian and English.

---

## Screenshots

These images are rendered by the firmware's own UI code (`src/ui/ui.cpp`, same LVGL version, same fonts, same 320x480 portrait size) running on a computer through the [UI simulator](#ui-simulator). They are not photos of the physical display. Colours and anti-aliasing on the real ST7796 panel can differ slightly. The values shown (1,284 W, 229.8 V, "Workshop A", and so on) are sample data.

### Pairing (setup mode)

<table>
  <tr>
    <td align="center"><img src="docs/screens/en-p1-pair.png" width="190"><br><b>P1 Pair</b><br>QR + code</td>
    <td align="center"><img src="docs/screens/en-p2-connected.png" width="190"><br><b>P2 Phone connected</b><br>settings arriving</td>
    <td align="center"><img src="docs/screens/en-p3-joining.png" width="190"><br><b>P3 Connecting</b><br>Wi-Fi, IP, server, key</td>
    <td align="center"><img src="docs/screens/en-p4-ready.png" width="190"><br><b>P4 Ready</b><br>opens dashboard</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/screens/en-p2b-connected.png" width="190"><br><b>P2 (all received)</b></td>
    <td align="center"><img src="docs/screens/en-p5-wifi-fail.png" width="190"><br><b>P5 Wi-Fi failed</b><br>wrong password / range</td>
    <td align="center"><img src="docs/screens/en-p6-key-fail.png" width="190"><br><b>P6 Key rejected</b><br>HTTP 401</td>
    <td align="center"><img src="docs/screens/id-p1-pair.png" width="190"><br><b>P1 in Indonesian</b></td>
  </tr>
</table>

### Monitoring (run mode)

<table>
  <tr>
    <td align="center"><img src="docs/screens/en-m1-live.png" width="190"><br><b>M1 Live</b></td>
    <td align="center"><img src="docs/screens/en-m1b-live-big.png" width="190"><br><b>M1 at the limit</b><br>gauge full, 4,400 W</td>
    <td align="center"><img src="docs/screens/en-m3-fault.png" width="190"><br><b>M3 Meter fault</b><br>no PZEM reply</td>
    <td align="center"><img src="docs/screens/en-m4-offline.png" width="190"><br><b>M4 Offline</b><br>readings buffered</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/screens/en-m2-trend-1h.png" width="190"><br><b>M2 Trend, 1 h</b></td>
    <td align="center"><img src="docs/screens/en-m2-trend-today.png" width="190"><br><b>M2 Trend, today</b></td>
    <td align="center"><img src="docs/screens/en-m2-trend-7d.png" width="190"><br><b>M2 Trend, 7 days</b></td>
    <td align="center"><img src="docs/screens/id-m1-live.png" width="190"><br><b>M1 in Indonesian</b></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/screens/en-m5-settings.png" width="190"><br><b>M5 Settings</b></td>
    <td align="center"><img src="docs/screens/en-m6-info.png" width="190"><br><b>M6 Device info</b></td>
    <td align="center"><img src="docs/screens/en-m7-repair.png" width="190"><br><b>M7 Re-pair?</b></td>
    <td align="center"><img src="docs/screens/en-m8-pin.png" width="190"><br><b>M8 Admin PIN</b></td>
  </tr>
</table>

Full contact sheets: [English](docs/screens/sheet-en.png), [Indonesian](docs/screens/sheet-id.png).

---

## Flow

### Overall flow

```mermaid
flowchart TD
    A([Power on]) --> B{Settings saved?}
    B -- no --> C["SETUP mode<br/>BLE on, screen P1"]
    B -- yes --> R["RUN mode<br/>BLE memory released<br/>Wi-Fi + meter + uploader"]
    C --> D["Phone pairs over BLE<br/>P2, P3"]
    C -. "Continue offline" .-> M
    D -- "Wi-Fi + key OK" --> E["P4 Ready<br/>settings saved"]
    D -- "Wi-Fi failed" --> F["P5"]
    D -- "key rejected" --> G["P6"]
    F -- "Retry or new settings" --> D
    G -- "Retry or new settings" --> D
    F -- "Back to pairing" --> C
    G -- "Back to pairing" --> C
    E --> H[Restart]
    H --> R
    R --> M["M1 Live dashboard"]
    M <--> T["M2 Trend"]
    M -- "Settings tab" --> P["M8 PIN keypad<br/>(only if a PIN is set)"]
    P -- "PIN ok" --> S["M5 Settings"]
    S --> I["M6 Device info"]
    S --> Q["M7 Re-pair?"]
    Q -- "Re-pair" --> X["Erase Wi-Fi, key, site<br/>restart"]
    X --> C
```

### Pairing sequence

```mermaid
sequenceDiagram
    autonumber
    participant U as User
    participant A as Phone app
    participant D as ESP32 (REC-XXXX)
    participant S as Server

    D->>D: Show QR + 6-digit code (P1)
    U->>A: Scan QR (name, pop, service UUID)
    A->>D: BLE connect, security 1 handshake (pop)
    D-->>A: Secure link verified
    A->>D: hello {phone}
    Note over D: P2 Phone connected
    A->>D: scan, then scan_result (poll)
    D-->>A: Nearby Wi-Fi networks
    U->>A: Pick network, type password, PIN, site
    A->>D: set {ssid, psk, key, url, pin, ...}
    Note over D: P2 shows what was received
    D->>D: Join Wi-Fi, get IP (P3 steps 1-2)
    D->>S: POST /hello (Bearer key)
    alt key accepted (2xx)
        S-->>D: {"time": epoch}
        D-->>A: status: online
        Note over D: P4 Ready
        A->>D: commit
        D->>D: Save to NVS, restart, Bluetooth off
    else Wi-Fi failed
        D-->>A: status: wifi_fail (reason code)
        Note over D: P5, send new set or retry
    else key rejected (401 / 403)
        S-->>D: 401
        D-->>A: status: key_fail
        Note over D: P6, send new set or retry
    end
```

### Run-mode data flow

```mermaid
flowchart LR
    PZ["Energy meter<br/>PZEM or RS-485"] -- "Modbus RTU, 1 s" --> MT["meter task"]
    MT --> UI["LVGL screens<br/>M1 to M8"]
    MT --> ST["stats<br/>hour, day, minute"]
    ST --> UI
    MT -- "every interval_s" --> UP["push task"]
    UP -- "Wi-Fi up and server ok" --> SV[("Server<br/>POST /readings")]
    UP -- "otherwise" --> BF[("flash queue<br/>about 7 days")]
    BF -- "oldest first, 40 per batch,<br/>up to 4 batches per interval" --> UP
```

### Same flow on the display

The two rows below are the real screens in order. Top: first-time setup. Bottom: everyday use.

<table>
  <tr>
    <td align="center"><img src="docs/screens/en-p1-pair.png" width="120"><br>P1</td>
    <td>&rarr;</td>
    <td align="center"><img src="docs/screens/en-p2b-connected.png" width="120"><br>P2</td>
    <td>&rarr;</td>
    <td align="center"><img src="docs/screens/en-p3-joining.png" width="120"><br>P3</td>
    <td>&rarr;</td>
    <td align="center"><img src="docs/screens/en-p4-ready.png" width="120"><br>P4</td>
    <td>&rarr;</td>
    <td align="center"><img src="docs/screens/en-m1-live.png" width="120"><br>M1</td>
  </tr>
</table>

<table>
  <tr>
    <td align="center"><img src="docs/screens/en-m1-live.png" width="120"><br>M1 Live</td>
    <td>&harr;</td>
    <td align="center"><img src="docs/screens/en-m2-trend-today.png" width="120"><br>M2 Trend</td>
    <td>&rarr;</td>
    <td align="center"><img src="docs/screens/en-m8-pin.png" width="120"><br>M8 PIN</td>
    <td>&rarr;</td>
    <td align="center"><img src="docs/screens/en-m5-settings.png" width="120"><br>M5 Settings</td>
    <td>&rarr;</td>
    <td align="center"><img src="docs/screens/en-m7-repair.png" width="120"><br>M7 Re-pair</td>
  </tr>
</table>

---

## Hardware

| Item | Notes |
|---|---|
| ESP32-3248S035 board | ESP32-WROOM, 3.5" 320x480 ST7796 display, GT911 capacitive touch, RGB LED, 4 MB flash |
| PZEM-004T v3 (one per device) | Modbus RTU, 9600 baud, address `0xF8` ("any address", fine with a single meter) |
| USB cable | Flashing and serial log |

### Pins used by the firmware

| Function | Pin | Source |
|---|---|---|
| TFT SCLK / MOSI / MISO | 14 / 13 / 12 | `platformio.ini` |
| TFT CS / DC / RST | 15 / 2 / none | `platformio.ini` |
| Backlight (PWM) | 27 | `platformio.ini`, `src/display.cpp` |
| Touch SDA / SCL | 33 / 32 | `src/display.cpp` |
| Touch INT / RST | 21 / 25 | `src/display.cpp` |
| RGB LED R / G / B (active low) | 4 / 16 / 17 | `src/led.cpp` |
| **Meter RX / TX** (PZEM or RS-485 module) | **35 / 22** | `src/meter.cpp` |

The display, touch and LED pins come from the sibling project `washable-node`, which uses the same board. **The PZEM pins (IO35 for RX, IO22 for TX) are not verified on this board.** IO35 is input only, which is fine for RX. Check which header pins are actually broken out on your unit and change `METER_RX` / `METER_TX` in `src/meter.cpp` if needed.

### Interface board for RS-485 meters

[hardware/rec-modbus/](hardware/rec-modbus/) is a KiCad design for a board that takes 24 V DC, powers the display and connects it to an industrial Modbus meter over isolated RS-485. Schematic, board, 3D model and JLCPCB order files are included. **It has not been manufactured or tested.**

<img src="hardware/rec-modbus/img/3d-angle.png" width="600" alt="3D view of the interface board">

[hardware/rec-modular/](hardware/rec-modular/) is a second version for hand assembly from **modules sold in Indonesia**: a Hi-Link 220 V supply, a TTL to RS-485 module or a PZEM-004T on the board, and through-hole parts. It carries mains voltage, and **it has not been manufactured, tested or safety checked.**

<img src="hardware/rec-modular/img/3d-angle.png" width="420" alt="3D view of the modular carrier board">

[hardware/enclosure/](hardware/enclosure/) has a 3D-printable wall case for each of the two boards. **Neither has been printed.**

<img src="hardware/enclosure/img/rec-modular-exploded.png" width="420" alt="The case for the modular board, opened up">

### Wiring the PZEM

```
PZEM-004T v3            ESP32-3248S035
  5V   ───────────────  5V
  GND  ───────────────  GND
  TX   ──[divider]────  IO35 (RX)
  RX   ───────────────  IO22 (TX)
```

The PZEM serial side is a 5 V logic level. Put a resistor divider (for example 10 k and 20 k) or a level shifter on the PZEM TX line before it reaches the ESP32.

> **Mains safety.** The PZEM-004T measures mains voltage and its current coil or shunt sits on the live wire. Wire the mains side with the circuit off, in an enclosure, with correct fusing, or have a qualified person do it. For first tests use the simulated meter (`pio run -e sim`), which needs no mains at all.

---

## Quick start

### 1. Prerequisites

- [PlatformIO](https://platformio.org/) (VS Code extension or CLI)
- Python 3 is only needed by PlatformIO itself
- Optional, for the simulator: a C/C++ compiler (`cc`, `c++`) and `make`. On macOS the `sips` tool converts the output to PNG.

### 2. Build and flash

```bash
pio run                      # real PZEM meter, http:// allowed (for a laptop test server)
pio run -t upload            # flash over USB
pio device monitor           # serial log, 115200 baud
```

Three environments are defined in `platformio.ini`:

| Environment | Command | Meter | Plain `http://` server URL |
|---|---|---|---|
| `esp32-3248s035` (default) | `pio run` | real PZEM | allowed |
| `sim` | `pio run -e sim` | simulated (about 1.2 kW with noise) | allowed |
| `release` | `pio run -e release` | real PZEM | **refused**, `https://` only |

Use `sim` on a bench with no PZEM and no mains. Use `release` for anything deployed.

The first build downloads the pinned platform (`espressif32@6.12.0`) and the libraries (TFT_eSPI, LVGL 8.3, ArduinoJson). Expect it to take several minutes and a few GB of RAM while linking. If the build is killed (exit code 137), close other apps and run it again.

### 3. Start the server and open the pairing page

```bash
cd app && npm install && npm run build      # once
cd ../server && npm start                   # dashboard on :8787, pairing page at /app/
```

Open <http://localhost:8787/app/> in Chrome (on the computer, or on an Android phone through `adb reverse`, see [app/README.md](app/README.md)). The server prints the address the device must use, for example `http://192.168.1.20:8787/v1`. The default device key is `demo-key`.

### 4. First boot and pairing

A fresh device has nothing saved, so it starts in **setup mode** and shows the pairing screen: a QR code, the device name (`REC-XXXX`, from the MAC address) and a 6-digit pairing code. Everything after that is done from the pairing web app (step 3 above).

To start over at any time: Settings tab (asks for the PIN), then **Re-pair device** and confirm. This erases the saved Wi-Fi network and password, server address, device key, site name and PIN, and restarts in setup mode. Erasing the flash (`pio run -t erase`) does the same.

---

## How it works

### Two boot modes

| Mode | When | What runs |
|---|---|---|
| **SETUP** | nothing saved in NVS | Bluetooth LE pairing, screens P1 to P6 |
| **RUN** | settings saved | Wi-Fi, meter, uploader, screens M1 to M8. The Bluetooth controller memory is released at boot (`esp_bt_controller_mem_release`) so Wi-Fi, TLS and LVGL have the RAM. |

After a successful pairing the device saves the settings and restarts into RUN mode. Bluetooth does not run again until the device is re-paired.

"Continue offline" on the pairing screen skips setup for this session: readings are shown but never sent.

### Screens

| ID | Screen | Notes |
|---|---|---|
| P1 | Pair with the REC app | QR, device name, pairing code, 5 minute window, then a new code |
| P2 | Phone connected | secure link verified, settings arriving (Wi-Fi, key, server, other) |
| P3 | Connecting | join Wi-Fi, get an IP, reach the server, check the key |
| P4 | You're connected | summary, Bluetooth off notice, opens the dashboard after 3 s |
| P5 | Couldn't join Wi-Fi | reason and code, Retry, Back to pairing |
| P6 | The server said no | device key rejected, how to fix it in the app |
| M1 | Live | readings, power gauge, status chips. Banners for a meter fault and for offline mode |
| M2 | Trend | Today, 7 days, last hour |
| M5 | Settings | brightness, language, links to info, re-pair, reset energy |
| M6 | Device info | name, site, firmware, chip ID, Wi-Fi, server, meter, queue, uptime, free memory |
| M7 | Re-pair confirmation | |
| M8 | PIN keypad | 6 digits, 3 wrong tries lock the keypad for 60 s |

The screen dims to 15 % after 60 s without a touch (not in setup mode).

### Status LED

| Colour | Meaning |
|---|---|
| Blue, slow blink | waiting for a phone |
| Blue, solid | phone connected |
| Amber, pulsing | joining Wi-Fi |
| Green | online, uploading |
| Amber, solid | offline, readings are being buffered |
| Red, solid | meter not responding for 5 s |
| Red, 3 flashes then solid | pairing error |

---

## Pairing protocol (implemented by `app/`)

The device uses Espressif's **protocomm** over BLE with **security 1**, plus one custom endpoint named `rec-cfg`.

### Discovery

- Advertised name: `REC-XXXX` (last two MAC bytes in hex).
- Service UUID: `e1c0ffee-5e1f-4b0a-9c3d-7a1b2c3d4e5f`.
- The QR code on screen contains this JSON:

```json
{"ver":"v1","name":"REC-A1B2","pop":"482913","transport":"ble","svc":"e1c0ffee-5e1f-4b0a-9c3d-7a1b2c3d4e5f"}
```

`pop` is the proof of possession. It is a random 6-digit number, new at every boot of setup mode and every 5 minutes. The pairing code shown under the QR is the same number, so a user without a camera can type it.

### GATT endpoints

Each protocomm endpoint is a characteristic whose Characteristic User Description descriptor (0x2901) holds the endpoint name. Characteristic UUIDs are the service UUID with bytes 12 and 13 replaced by the 16-bit id below.

| Endpoint name | 16-bit id | Purpose |
|---|---|---|
| `prov-session` | `0xFF51` | security 1 handshake |
| `proto-ver` | `0xFF53` | returns the protocol version string `v1.0` |
| `rec-cfg` | `0xFF54` | custom JSON commands (below) |

Read the descriptors rather than hard-coding UUIDs. Each endpoint is written with a request and read back for the response, as in the ESP-IDF provisioning clients.

### Security 1 handshake (`prov-session`)

1. Client generates an X25519 key pair and sends `SessionCmd0` with its public key.
2. Device replies with `SessionResp0`: its public key and a 16-byte random.
3. Both sides compute the X25519 shared secret and XOR it with `SHA-256(pop)`.
4. AES-256-CTR is initialised with that key and the device random as the initial counter block.
5. Client encrypts the device public key and sends it as `SessionCmd1.client_verify_data`.
6. Device replies with `SessionResp1.device_verify_data`. Decrypting it must give the client public key. If it does not, the pop is wrong and the session is closed.

After this, every write and read on `rec-cfg` is AES-CTR encrypted with the running keystream.

Protobuf field numbers used: `SessionData` (`sec_ver` = 2, `sec1` = 11), `Sec1Payload` (`msg` = 1, `sc0` = 20, `sr0` = 21, `sc1` = 22, `sr1` = 23), `SessionCmd0.client_pubkey` = 1, `SessionResp0` (`status` = 1, `device_pubkey` = 2, `device_random` = 3), `SessionCmd1.client_verify_data` = 2, `SessionResp1` (`status` = 1, `device_verify_data` = 3).

### `rec-cfg` commands

Each request is a JSON object with a `cmd` field. Each response is a JSON object.

| `cmd` | Request fields | Response |
|---|---|---|
| `hello` | `phone` (name shown on the device) | `{"ok":true,"name":"REC-A1B2","fw":"0.1.0","v":1}` |
| `scan` | none | `{"ok":true}`. Starts an async Wi-Fi scan. |
| `scan_result` | none | `{"done":true,"nets":[{"ssid":"Home","rssi":-52,"enc":1}]}`. Up to 12 networks. Poll until `done`. |
| `set` | see below | `{"ok":true}` or `{"ok":false,"err":"..."}` |
| `meters` | none | `{"meters":[{"key":"sdm630","name":"Eastron SDM630","addr":1,"baud":9600,"par":0}, ...]}`. The list for the app's meter picker, with default serial settings. |
| `status` | none | see below |
| `commit` | none | `{"ok":true}`. Saves the settings and restarts into RUN mode. |
| `retry` | none | `{"ok":true}`. Joins again with the same settings. |

`set` fields:

| Field | Required | Meaning |
|---|---|---|
| `ssid`, `psk` | `ssid` yes | Wi-Fi network and password |
| `key` | yes | device key, sent as `Authorization: Bearer <key>` |
| `url` | yes | server base URL, for example `https://api.example.com/v1` |
| `site` | no | site name shown on the dashboard |
| `pin` | no | 6 digits. Stored as a salted SHA-256 hash. Empty means no PIN. |
| `limit_w` | no | power limit for the gauge, default 4400 |
| `tz_s` | no | seconds east of UTC, default 25200 (UTC+7) |
| `interval_s` | no | seconds between uploads, default 5 |
| `lang` | no | `"en"` or `"id"` |
| `ts` | no | current Unix time, used to set the clock before NTP answers |
| `meter` | no | meter profile key from the `meters` command, default `"pzem"`. Unknown keys are refused. |
| `maddr` | no | Modbus address of the meter, 1 to 248. Default is the profile's own. |
| `mbaud` | no | RS-485 baud rate: 1200, 2400, 4800, 9600, 19200, 38400, 57600 or 115200. Default is the profile's own. |
| `mpar` | no | serial format: 0 = 8N1, 1 = 8E1, 2 = 8O1, 3 = 8N2. Default is the profile's own. |

`status` response:

```json
{"state":"joining","step":2,"err":"","code":"","http":0,"ip":"192.168.1.42","rssi":-58}
```

| `state` | `step` | Meaning |
|---|---|---|
| `idle` | 0 | waiting |
| `joining` | 0 to 3 | 0 joining Wi-Fi, 1 getting an IP, 2 reaching the server, 3 checking the key |
| `wifi_fail` | 0 | see `err` and `code`. Send a corrected `set`, or `retry`. |
| `key_fail` | 3 | server answered 401 or 403 (or did not answer). See `http` and `err`. |
| `online` | 4 | all checks passed. Send `commit`. |

### Typical sequence

```
phone                                   device
  │── connect, security 1 handshake ──►│  P1 -> P2
  │── hello {phone}                  ──►│
  │── scan / scan_result (poll)      ──►│
  │── set {ssid, psk, key, url, ...} ──►│  device shows what it received
  │── status (poll every 1 s)        ──►│  P3: step 0..3
  │◄─ state: online                     │  P4
  │── commit                         ──►│  saves, restarts, Bluetooth off
```

If the app does not send `commit`, the device saves by itself 10 s after reaching `online`. A pairing session with no command for 2 minutes returns to the QR screen.

Limits worth knowing: Wi-Fi join times out after 20 s, a failed DHCP after 10 s, and the pairing code window is 5 minutes.

---

## Server API (implemented by `server/`)

The base URL is whatever the app sent in `url`. Every request carries `Authorization: Bearer <device key>` and `Content-Type: application/json`.

### `POST {url}/hello`

Called during pairing and again whenever the device reconnects to the server.

```json
{"id":"REC-A1B2","fw":"0.1.0"}
```

| Response | Meaning |
|---|---|
| `200` with `{"time": 1764200000}` | key accepted. `time` is the current Unix time and is used if NTP is not available yet. |
| `401` or `403` | key rejected. The device shows screen P6. |

### `POST {url}/readings`

Body is one object, or an array of objects when the device is sending buffered readings (up to 40 per request).

```json
{"id":"REC-A1B2","ts":1764200000,"v":229.8,"i":5.431,"p":1203.4,"e_wh":142600,"f":50.0,"pf":0.97,"fw":"0.1.0","rssi":-58}
```

| Field | Unit | Notes |
|---|---|---|
| `id` | | device name |
| `ts` | Unix seconds | time the sample was taken. Never `0` from this firmware: a reading taken before the clock was known is held back and stamped when the clock is set |
| `v` | V | |
| `i` | A | |
| `p` | W | active power |
| `e_wh` | Wh | cumulative imported energy of the meter. For a PZEM it resets only when the user resets the counter. Other meters are read only, so it follows the meter's own counter. Can exceed 32 bits. |
| `f` | Hz | |
| `pf` | | power factor, 0 to 1 |
| `fw` | | firmware version |
| `rssi` | dBm | Wi-Fi signal, `0` for samples stored while offline |

Any `2xx` response counts as accepted. On no answer, `401`, `403` or `5xx` the device keeps the samples and tries again. On `400`, `413` or `422` it **drops that batch** (the server will never take it, and it must not block the readings behind it) and says so on the serial log.

**The server must treat a resent reading as the same reading.** If power or Wi-Fi fails after the server accepted a batch but before the device noted it, the device sends that batch again. The test server ignores a second reading with the same `id` and `ts`.

The device never uploads invented values: if the meter is not answering, nothing is sent and nothing is stored for that interval.

### Offline buffer

What is stored: the same 24 bytes the upload needs (timestamp, voltage, current, power, energy counter, frequency, power factor, Wi-Fi signal), in flash (SPIFFS, 896 KB partition), so it survives a restart.

| | |
|---|---|
| Capacity | 21,000 readings, about 500 KB, in segment files of 256 readings (`q<number>.q`) |
| What is kept | every reading for the first hour offline (720 at 5 s), then one reading every 30 s. That is about 7 days in total. The energy counter is cumulative, so the totals stay exact even in the 30 s steps |
| When full, or flash runs low (less than 48 KB free) | the **oldest segment is deleted**, so the newest data is always kept |
| Order of upload | oldest first, 40 per request, up to 4 requests per upload interval (160 readings per 5 s), then the live reading. 21,000 readings take about 11 minutes to catch up |
| Resilience | readings are written in groups of 10, or after 120 s, so a power cut loses at most that group. A half-written record at the end of a file is ignored at the next start. A segment is deleted only after the server accepted it. A restart can make the device resend up to 255 readings it had already sent, which is why the server must ignore duplicates |
| Clock not known yet | after a power cut with no Wi-Fi, the device has no real time. Readings are kept with their uptime in `.u` segments and **never uploaded**. When the clock is set (NTP, or the time in the server's `hello` reply) they get real timestamps and join the queue. If the device restarts again before the clock was ever set, those readings are lost (counted on the serial log) |
| Rejected batches | a batch the server refuses with `400`, `413` or `422` is dropped so it cannot block the queue |

The code is `src/offline_store.cpp` (no Arduino code) and `tools/offline_test.cpp`: 45 checks against an in-memory file system with injected write failures and torn writes, covering order across segments, partial acknowledgement, restarts, power cuts mid-write and mid-rewrite, a full queue, low flash, and the clock arriving late. What is **not** tested: SPIFFS itself on the board, its flash wear after weeks of 5 s writes, and the time to upload 21,000 readings over a real network.

---

## Configuration and security

- Settings live in NVS under the namespace `rec`: `ssid`, `psk`, `key`, `url`, `site`, `psalt`, `phash`, `limit`, `tz`, `intv`, `lang`, `bri`, `ok`.
- The pairing link uses security 1 with a per-session 6-digit pop. Someone within Bluetooth range but without the code cannot complete the handshake.
- The admin PIN is stored as `SHA-256(salt + pin)` with a random salt, compared in constant time. There is no factory default PIN: it is set from the app during pairing. Three wrong tries lock the keypad for 60 s.
- HTTPS uses the Mozilla certificate bundle in `data/cert/x509_crt_bundle.bin`, embedded in the firmware at build time.
- The `release` environment refuses `http://` server URLs. The default environment accepts them so a laptop on the same network can act as the server during development.
- Wi-Fi password and device key are stored in NVS in plain form. NVS encryption and flash encryption are not enabled.

---

## UI simulator

The whole UI is built with LVGL from `src/ui/ui.cpp`, which has no hardware dependency. `sim/` compiles it for your computer, renders every screen into PNG files and checks that no widget leaves the display or its parent.

```bash
make -C sim run      # needs the LVGL library that PlatformIO downloaded (run `pio run` once first)
open sim/out         # one PNG per screen and language, for example en-m1-live.png
make -C sim clean
```

To refresh the README screenshots after a UI change: `cp sim/out/en-*.png sim/out/id-m1-live.png sim/out/id-p1-pair.png sim/out/sheet-*.png docs/screens/`.

The run ends with a line like `18 screens x 2 languages, 0 layout problem(s)`. Run it after every UI change.

Layout rules the UI follows, so the check stays green: columns are flex containers, text labels are single-line with a fixed height and truncate with an ellipsis, and only ASCII is used in the translation table because the built-in LVGL fonts have no typographic dashes or ellipsis.

To add a translation, add an `{English, Indonesian}` pair to `TABLE` in `src/i18n.cpp`. `tr()` falls back to the English text when no pair exists.

---

## Project structure

```
platformio.ini            environments, pinned platform, LVGL / TFT_eSPI settings, pin defines
data/cert/                CA bundle embedded for HTTPS
src/
  main.cpp                boot modes, UI actions, model sync, dimming, main loop
  prov.cpp / prov.h       BLE provisioning: protocomm, rec-cfg endpoint, pairing state machine
  net.cpp / net.h         Wi-Fi supervision, hello, HTTPS/HTTP upload, SPIFFS adapter for the offline store
  offline_store.cpp / .h  flash queue of readings: segments, eviction, clock fix-up (no Arduino code, host-tested)
  meter.cpp / meter.h     Modbus RTU polling task (UART2), simulated meter for -e sim
  meter_profiles.cpp / .h meter profile table, Modbus framing and decoding (no Arduino code, host-tested)
  stats.cpp / stats.h     hourly, daily and per-minute energy statistics for the trend screen
  config_store.cpp        NVS settings, PIN hashing, device name, clock helpers
  display.cpp / .h        TFT_eSPI + LVGL + GT911 touch, DMA flush, backlight PWM
  led.cpp / led.h         status LED patterns
  i18n.cpp / i18n.h       English to Indonesian string table
  ui/ui.cpp, ui.h         all 12 screens
  ui/model.h              data the UI reads (UiModel) and callbacks it calls (UiActions)
sim/                      host-side renderer and layout checker
tools/                    host-side tests for the meter profiles (make -C tools test)
server/                   test server: device API, dashboard, serves the web app (Node, no dependencies)
app/                      pairing web app (Vite + TypeScript, Web Bluetooth), simulated device, tests
hardware/rec-modbus/      KiCad design of the 24 V isolated RS-485 interface board (not yet built)
hardware/rec-modular/     KiCad design of the 220 V carrier for ready-made modules (not yet built)
hardware/enclosure/       3D-printable cases for both boards (not yet printed)
docs/screens/            UI screenshots used by this README (copied from sim/out)
docs/power-meter-research.md   industrial meter registers and decisions
```

---

## Troubleshooting

| Symptom | Try |
|---|---|
| Screen stays white or garbled | In `platformio.ini` swap `-DST7796_DRIVER=1` for `-DILI9488_DRIVER=1` |
| Colours are inverted or red and blue are swapped | Enable `-DTFT_INVERSION_ON=1` and/or `-DTFT_RGB_ORDER=TFT_BGR` (commented in `platformio.ini`) |
| Touch is mirrored or rotated | Change `TOUCH_SWAP_XY`, `TOUCH_INVERT_X`, `TOUCH_INVERT_Y` in `src/display.cpp` |
| LED does nothing or the wrong colour | Check `LED_R/G/B` in `src/led.cpp` (active low) |
| Link error `iram0_0_seg overflowed` | Do not add `LV_ATTRIBUTE_FAST_MEM=IRAM_ATTR`. Bluetooth and Wi-Fi already use most of the IRAM. |
| Build killed with exit code 137 | Out of memory while linking. Close other apps and rebuild. |
| "Meter not responding" | Check wiring and the divider, check `METER_RX` / `METER_TX`, check the PZEM has mains and 5 V. Use `-e sim` to confirm the rest works. |
| "Plain http:// is not allowed in this build" | You flashed the `release` environment. Use an `https://` URL or flash the default environment. |
| P5 "Couldn't join Wi-Fi" | Wrong password (reason 15 or 202) or network out of range (201). The ESP32 only joins 2.4 GHz networks. |
| P6 "The server said no" | The device key is wrong or revoked. Send it again from the app. |
| Clock shows `--:--` | The device has no time yet. It takes it from the server `hello` reply or NTP once online. Trend history needs a valid clock. |

---

## Known gaps

- **PZEM pins (IO35 / IO22)** are a best guess for this board. Verify before wiring.
- **BLE handshake** is implemented against Espressif's protocomm. It has not yet been run against a phone, and the Arduino core in use must expose `protocomm_ble`. If the link step fails on those symbols, switch to the ESP-IDF component or to NimBLE with the same GATT layout.
- **Web app on real hardware:** the pairing page has never talked to a real device, and Web Bluetooth itself has never run (no Bluetooth-capable browser was available). Chrome on Android and desktop Chrome/Edge are the only browsers that can do it. iPhones cannot. A page opened over plain `http://` from another machine cannot use Bluetooth at all: see [app/README.md](app/README.md) for five ways to open it securely.
- **Offline store on the real SPIFFS:** the logic is tested on a model of a file system, not on the board. SPIFFS may use more flash per small append than the model assumes. The store evicts old data when less than 48 KB is free, so it should degrade by keeping less history, not by failing, but check `queued` and `storage_pct` after a few hours offline.
- **Touch calibration and LED pins** were copied from `washable-node` and not re-checked here.
- No OTA update (the flash layout is one 3 MB app slot, because the image does not fit two OTA slots), no multiple meters per device, no cost or tariff display.
- **Industrial meters** over RS-485 Modbus (Eastron SDM, Carlo Gavazzi EM210/EM340, Lovato DMED, Siemens PAC1600/PAC3x00, ABB B23/B24, Chint DTSU666, Schneider iEM3x50, plus the PZEM) are implemented as read-only profiles and pass the host tests, but **none has run on a real meter or on this board's RS-485 pins yet**. Selec, Socomec and Schneider PM2100/PM5100 have no profile. Details and open guesses: [docs/power-meter-research.md](docs/power-meter-research.md).

---

## References

- Same board, earlier project: <https://github.com/dviviantoro/washable-node>
- Design plan (19 boards: pairing, monitoring, flow, sequence, spec, architecture, roadmap): <https://claude.ai/artifact/B343X5HE4qcpwK9dyGFRLP>
- Espressif unified provisioning and protocomm security 1: ESP-IDF documentation, "Unified Provisioning"
- PZEM-004T v3 Modbus register map: manufacturer datasheet
