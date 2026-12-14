# Build and test

This chapter lists the programs you need to change the project and the commands that check your change.

## What you need

| For | Programs |
|---|---|
| Firmware | [PlatformIO](https://platformio.org/). The platform version is fixed (`espressif32@6.12.0`), and libraries are downloaded at the first build |
| Computer tests and screen simulator | a C++17 compiler (`c++`) and `make`. The simulator also needs the LVGL library that `pio run` downloaded |
| Server, pairing page, handbook | Node.js 20 or newer (the automatic build uses 22) |

## Everything you can run

| What | Command | What it shows |
|---|---|---|
| Firmware, real meter | `pio run` | it builds (working memory about 23 %, flash about 72 % of the 3 MB space) |
| Firmware, pretend meter | `pio run -e sim` | the same, for bench work without a meter |
| Firmware, https only | `pio run -e release` | the same, refusing `http://` |
| Meter profiles and offline store | `make -C tools test` | 301 + 45 checks |
| Screens | `make -C sim run` | every screen fits the display in both languages (18 screens, 0 layout problems) |
| Server | `npm --prefix server test` | 11 tests |
| Pairing page, small tests | `npm --prefix app test` | 21 tests: Bluetooth encryption against a second implementation, the pairing steps, input checks, the flash file list |
| Pairing page, in a browser | `node app/e2e/pairing.e2e.mjs` | 33 checks in a browser without a window. Needs `npm i -D playwright` and `npx playwright install chromium` |
| Pairing page build | `npm --prefix app run build` | type check and packaging |
| Handbook tests | `npm --prefix docs/handbook test` | safety sentences, screen names and the two languages |
| Handbook links | `npm --prefix docs/handbook run check` | every link and heading link works |

Run the computer tests and the simulator after every change to the code they cover. They take seconds.

## What the tests are worth

- `tools/meter_test.cpp` builds a **pretend meter** from each profile, using the maker's register layout, and refuses to answer for registers the profile does not list. It decodes example messages from the manuals. It proves that the code does what the table says, **not** that the table matches a real meter.
- `tools/offline_test.cpp` runs the offline queue on a pretend file system that can fail writes or break them in half. It proves the recovery steps, **not** how SPIFFS behaves.
- `app/test/sec1.interop.test.ts` pairs the page with a pretend device written with Node's OpenSSL, following Espressif's protocol. It proves the page matches **our reading** of the protocol. Only a real device proves that it matches the firmware.
- `sim/` checks sizes and positions only. It does not check that text is easy to read, or touch.

## The automatic build

`.github/workflows/pages.yml` runs when a change to `app/`, `src/`, `data/`, `docs/`, `platformio.ini` or the workflow is pushed. It runs the computer tests, builds the standard firmware, tests and builds the pairing page and the handbook, and publishes them. See [Publish a release](how-release.md).

## Things that went wrong before

| Problem | Cause and fix |
|---|---|
| Build stops with exit code 137 | linking needs a lot of memory: close other programs |
| `iram0_0_seg overflowed` | do not add `LV_ATTRIBUTE_FAST_MEM=IRAM_ATTR`. Bluetooth and Wi-Fi leave little of that memory |
| The program was too big for two update spaces (118 % of one) | unused screen parts are switched off in `platformio.ini`, `-O2` is kept, and the `huge_app` layout was chosen |
| Text was cut off on the Trend screen | labels are one line with a fixed width. Widen the column, then run the simulator again |
