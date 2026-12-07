# Build and test

## Toolchain

| For | You need |
|---|---|
| Firmware | [PlatformIO](https://platformio.org/). The platform is pinned (`espressif32@6.12.0`), libraries are fetched on the first build |
| Host tests, simulator | a C++17 compiler (`c++`) and `make`. The simulator also needs the LVGL library that `pio run` downloaded |
| Server, pairing page, handbook | Node.js 20 or newer (22 in CI) |

## Everything you can run

| What | Command | Proves |
|---|---|---|
| Firmware, real meter | `pio run` | it compiles and links (RAM about 23 %, flash about 72 % of the 3 MB slot) |
| Firmware, simulated meter | `pio run -e sim` | same, with a fake meter for bench work |
| Firmware, https only | `pio run -e release` | same, refusing `http://` |
| Meter profiles **and** offline store | `make -C tools test` | 301 + 45 checks, see below |
| Screens | `make -C sim run` | every screen in both languages fits the display (18 screens, 0 layout problems) |
| Server | `npm --prefix server test` | 11 tests |
| Pairing page: unit tests | `npm --prefix app test` | 21 tests: the Bluetooth encryption against an independent implementation, the pairing flow, validation, the flash manifest |
| Pairing page: browser test | `node app/e2e/pairing.e2e.mjs` | 33 checks in headless Chromium. Needs `npm i -D playwright` and `npx playwright install chromium` |
| Pairing page build | `npm --prefix app run build` | type check and bundle |
| Handbook links | `npm --prefix docs/handbook run check` | every link and anchor resolves |

Run the host tests and the simulator after every change to the code they cover. They take seconds.

## What the tests are worth

- `tools/meter_test.cpp` builds a **simulated meter** from each profile, using the vendor's register layout, and strictly refuses reads of registers the profile does not declare. It decodes real example frames from the manuals. It proves the code does what the table says, **not** that the table matches a real meter.
- `tools/offline_test.cpp` runs the offline queue against an in-memory file system that can fail writes and tear them in half. It proves the recovery logic, **not** the behaviour of SPIFFS.
- `app/test/sec1.interop.test.ts` pairs the page's client with a device written with Node's OpenSSL, following the Espressif protocol, and covers a keystream that must stay in step across odd message lengths. It proves the page matches **our reading** of the protocol. Only a real device proves it matches the firmware.
- `sim/` checks geometry only: no widget outside its parent, no overlap of the display edge. It does not check legibility or touch.

## Continuous integration

`.github/workflows/pages.yml` runs on pushes that touch `app/`, `src/`, `data/`, `docs/`, `platformio.ini` or the workflow. It runs the host tests, builds the default firmware, tests and builds the pairing page and the handbook, and publishes them. See [Release](26-release.md).

## Things that went wrong before

| Problem | Cause and fix |
|---|---|
| Build killed, exit code 137 | linking uses a lot of memory: close other programs |
| `iram0_0_seg overflowed` | do not add `LV_ATTRIBUTE_FAST_MEM=IRAM_ATTR`. Bluetooth and Wi-Fi leave little IRAM |
| Image too big for two OTA slots (118 % of a slot) | unused LVGL widgets are switched off in `platformio.ini`, `-O2` is kept, and the `huge_app` layout (no OTA) was chosen |
| Text cut off on the Trend screen | labels are single-line with a fixed width and an ellipsis. Widen the column, then re-run the simulator |

Next: [Firmware](22-firmware.md).
