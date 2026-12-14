# Firmware

For people who change the device's software. It explains which file does what, how the meter is read and how readings are sent and stored.

Everything is in `src/`. Files that touch no hardware are plain C++, so they can be tested on a computer.

## The files

| File | Job | Testable on a computer |
|---|---|---|
| `main.cpp` | `setup()` chooses SETUP or RUN. `loop()` runs screens, touch, actions and dimming | no |
| `app.h`, `config_store.cpp` | the `Config` structure, saving it, and the admin PIN (salted SHA-256) | no |
| `prov.cpp/.h` | Bluetooth pairing: protocomm security 1, the `rec-cfg` endpoint, the pairing code, the waiting settings | no |
| `net.cpp/.h` | Wi-Fi, `hello`, sending, and the SPIFFS link for the offline store | no |
| `offline_store.cpp/.h` | the queue of readings in flash memory | **yes** (`tools/offline_test.cpp`) |
| `meter.cpp/.h` | the meter task: serial port, asking, fault timer | no |
| `meter_profiles.cpp/.h` | register maps, Modbus messages, what to read, decoding | **yes** (`tools/meter_test.cpp`) |
| `stats.cpp/.h` | energy per hour, day and minute for the Trend screen | no |
| `display.cpp`, `led.cpp` | screen and touch drivers, backlight, status light | no |
| `i18n.cpp/.h` | the English and Indonesian words | no |
| `ui/ui.cpp`, `ui/model.h` | every screen, with no hardware in it. `model.h` holds `g_ui` (data in) and `g_act` (actions out) | **yes** (`sim/`) |

## Reading the meter

`meter.cpp` runs a task. Once a second it:

1. asks `mb_plan()` which register ranges the chosen profile needs;
2. reads each range with a Modbus RTU request (function 03 or 04, built by `mb_build_read`);
3. checks the answer with `mb_parse_read` (checksum, address, function, length, error codes);
4. hands the ranges to `mb_decode()`.

A **register** is one numbered box of data inside the meter. The decoder multiplies each raw value by the field's `scale`, adds phases where the profile says `AGG_SUM2` or `AGG_SUM3`, corrects power factors coded in quadrants, and **returns false** for a value that is missing, not a number or not believable. Three seconds of failures is a fault: the sender then stops storing and sending.

The PZEM is just another profile (`pzem`) with `min_count = 10`, because it only answers a read of exactly 10 registers. It is the only profile with `can_reset`.

Two rules:

- **Read only.** Only function codes 03 and 04 are ever sent. The PZEM reset is the single exception and has its own code path.
- **Never guess the serial settings.** `prov.cpp` refuses an unknown meter name or a baud rate outside the standard list. The starting values for each meter come from its profile.

## Sending readings

`push_task` in `net.cpp` runs on core 0. Each round:

1. Keep Wi-Fi connected. When there is an address, call `hello` (it sets the clock from the answer and checks the key).
2. When the clock is first correct, call `store.clock_synced()` to give a time to readings taken without one.
3. Every `interval_s`: send the backlog (up to 4 groups of 40, oldest first), then build the newest record.
4. Send the newest record if the meter is healthy, the server is known, the clock is correct and the backlog is empty or small. Otherwise store it.

What happens after sending:

| Answer | What the device does |
|---|---|
| `2xx` | the records are removed from the queue |
| no answer, `401`, `403`, `5xx` | keeps everything and tries again |
| `400`, `413`, `422` for a **backlog** group | throws the group away, counts it and writes it to the log, so one bad group cannot block the queue |

## The offline queue

`OfflineStore` (`offline_store.h`) is a queue that only grows at one end, made of **segment files** on SPIFFS. It writes through a small file interface (`StoreFs`), so tests can use pretend memory.

| Topic | How it works |
|---|---|
| Records | 24 bytes: time, voltage (0.1 V), current (mA), power (0.1 W, can be negative), energy counter (48 bits, Wh), frequency (0.1 Hz), power factor (0.01), Wi-Fi signal |
| Files | `q%08x.q` (time known, ready to send) and `q%08x.u` (time unknown: it holds seconds since start, with the top bit set). At most 256 records per file and 128 files |
| Writing | `push()` collects records in working memory. `flush()` adds them to the newest file when there are 10, or when `maintain()` sees 120 s pass. A failed write removes the oldest file once and tries again. If that fails too, the records stay in memory. If memory fills, the oldest waiting record is dropped and counted |
| Reading | `peek()` returns the oldest ready records without removing them. `ack(n)` removes `n` of them and deletes a file once all of it is confirmed. The position is kept only in memory, so after a restart up to 255 confirmed records can be sent again. That is why the server must ignore repeats |
| Making room | at 21000 records, or when free flash drops below 48 KB plus one file, the oldest file is deleted |
| The clock | `clock_synced(unix_now, uptime_now)` rewrites each `.u` file: read it, add the difference to each time, write a `.t` file, rename it to `.q`, delete the `.u`. At start-up a `.t` is removed, a `.u` that also has a `.q` is removed, and a `.u` from an **earlier start** is dropped and counted, because its seconds can no longer become real time |
| Thinning | `net.cpp` stores every reading for the first `FULL_RATE_RECORDS` (720), then one per `THIN_MS` (30 s). This rule is in `net.cpp`, not in the store |
| Broken writes | a record cut in half by a power loss is ignored, and the next write starts a new file |

## Memory and size

Working memory is about 23 % full and flash about 72 % of the 3 MB space, so there is little room to grow. Before adding something, build all three kinds and check the numbers. The Bluetooth controller's memory is freed at start in RUN mode (`esp_bt_controller_mem_release`). Without that, secure connections fail for lack of memory.

## Settings the device keeps

`Config` (`app.h`) holds what pairing sets: `ssid`, `psk`, `key`, `url`, `site`, `pin_salt`, `pin_hash`, `limit_w` (standard 4400), `tz_s`, `interval_s` (standard 5), `lang`, `brightness`, `meter`, `maddr`, `mbaud`, `mpar`, `configured`.

Limits, also checked by the page: Wi-Fi name 32 bytes, password 64, key 64, address 96, site 32, PIN exactly 6 digits.

## Serial log

`[prov]` is pairing, `[net]` is Wi-Fi, `hello`, sending and the queue, `[meter]` is the meter task. See [Fix problems](use-problems.md#reading-the-serial-log).
