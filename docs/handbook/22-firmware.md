# Firmware

Everything is in `src/`. Files that touch no hardware are plain C++ so they can be tested on a computer.

| File | Role | Host-testable |
|---|---|---|
| `main.cpp` | `setup()` chooses SETUP or RUN, `loop()` runs LVGL, touch, actions, dimming | no |
| `app.h`, `config_store.cpp` | the `Config` struct and its NVS storage, the admin PIN (salted SHA-256) | no |
| `prov.cpp/.h` | BLE pairing: protocomm security 1, the `rec-cfg` endpoint, the pairing code, the staged config | no |
| `net.cpp/.h` | Wi-Fi supervision, `hello`, upload, SPIFFS adapter for the offline store | no |
| `offline_store.cpp/.h` | the flash queue of readings | **yes** (`tools/offline_test.cpp`) |
| `meter.cpp/.h` | the meter task: UART setup, polling, fault timer | no |
| `meter_profiles.cpp/.h` | register maps, Modbus framing, read plan, decoding | **yes** (`tools/meter_test.cpp`) |
| `stats.cpp/.h` | hourly, daily and per-minute energy for the Trend screen | no |
| `display.cpp`, `led.cpp` | TFT and touch drivers, backlight, RGB LED | no |
| `i18n.cpp/.h` | English and Indonesian text table | no |
| `ui/ui.cpp`, `ui/model.h` | every screen, built with LVGL, no hardware dependency. `model.h` holds `g_ui` (data in) and `g_act` (actions out) | **yes** (`sim/`) |

## The meter path

`meter.cpp` runs a task that, once a second, asks `mb_plan()` which register ranges the active profile needs, reads each with a Modbus RTU request (function 03 or 04, built by `mb_build_read`), checks the answer with `mb_parse_read` (CRC, address, function, length, exception codes), and hands the ranges to `mb_decode()`. The decoder multiplies raw values by the field's `scale`, sums phases where the profile says `AGG_SUM2` / `AGG_SUM3`, fixes quadrant-coded power factors, and **returns false** for a missing, non-finite or implausible value. Three seconds of failures is a fault, and the push task stops storing and sending.

The PZEM is just another profile (`pzem`) with `min_count = 10`, because it only answers a read of exactly 10 registers. It is the only profile with `can_reset`.

Rules:

- **Read only.** Only function codes 03 and 04 are ever built. The PZEM reset is the single exception and has its own path.
- **Never guess a serial format.** `prov.cpp` refuses an unknown meter key or a baud rate outside the standard list. The default for each meter comes from its profile.

## The upload path

`push_task` in `net.cpp` runs on core 0. Each cycle:

1. Keep Wi-Fi connected. Once the IP is up, call `hello` (sets the clock from the answer, checks the key).
2. When the clock first becomes valid, call `store.clock_synced()` to stamp readings that were taken without a clock.
3. Every `interval_s`: flush the backlog (up to 4 batches of 40, oldest first), then build the live record.
4. Post the live record if the meter is healthy, the server is known, the clock is valid and the backlog is empty or small. Otherwise store it.

Outcomes of a POST:

| Result | The device |
|---|---|
| `2xx` | acknowledge: the records are gone from the queue |
| no answer, `401`, `403`, `5xx` | keep everything, try next cycle |
| `400`, `413`, `422` on a **backlog** batch | drop the batch, count it, log it (so one bad batch cannot jam the queue) |

## The offline queue

`OfflineStore` (`offline_store.h`) is an append-only queue made of **segment files** on SPIFFS, written through a small file-system interface (`StoreFs`) so the tests can swap in memory.

**Records** are 24 bytes: timestamp, voltage (0.1 V), current (mA), power (0.1 W, signed), energy counter (48 bits, Wh), frequency (0.1 Hz), power factor (0.01), Wi-Fi signal.

**Files** are `q%08x.q` (clock known, safe to upload) and `q%08x.u` (clock unknown: timestamp is uptime in seconds with the top bit set). A segment holds at most 256 records. At most 128 segments exist.

**Writing.** `push()` collects records in RAM. `flush()` appends them to the newest segment when there are 10, or when `maintain()` sees 120 s pass. A failed append evicts the oldest segment once and retries; if it still fails the records stay in RAM. If RAM fills, the oldest pending record is dropped and counted.

**Reading.** `peek()` returns the oldest uploadable records without removing them. `ack(n)` removes `n` of them, deleting a segment file once it is fully acknowledged. The cursor is **in RAM only**, so after a restart up to 255 acknowledged records can be sent again. That is why the server must ignore repeats.

**Eviction.** When the record cap (21,000) is reached or free flash drops below 48 KB plus a segment, the oldest segment is deleted.

**The clock.** `clock_synced(unix_now, uptime_now)` rewrites each `.u` segment: read, add the offset to each timestamp, write to a `.t` temp file, rename it to `.q`, delete the `.u`. At mount, a `.t` is removed, a `.u` that also has a `.q` is removed (the rename happened, the delete did not), and a `.u` from an **earlier boot** is dropped and counted: its uptime can no longer be turned into real time.

**Thinning.** `net.cpp` stores every reading for the first `FULL_RATE_RECORDS` (720), then only one per `THIN_MS` (30 s). That is policy and lives in `net.cpp`, not in the store.

**Torn writes.** A record cut in half by a power loss is ignored (the file size is rounded down to whole records) and the next write starts a new segment.

## Memory and size

RAM is about 23 % and flash about 72 % of the 3 MB slot, so there is little room to grow. Before adding a feature, build all three environments and check the numbers. The Bluetooth controller memory is released at boot in RUN mode (`esp_bt_controller_mem_release`); without that, TLS fails for lack of heap.

## Configuration keys

`Config` (`app.h`) holds what pairing sets:

`ssid`, `psk`, `key`, `url`, `site`, `pin_salt`, `pin_hash`, `limit_w` (default 4400), `tz_s`, `interval_s` (default 5), `lang`, `brightness`, `meter`, `maddr`, `mbaud`, `mpar`, `configured`.

Limits (also enforced by the page): SSID 32 bytes, password 64, key 64, URL 96, site 32, PIN exactly 6 digits.

## Serial log tags

`[prov]` pairing, `[net]` Wi-Fi, hello, upload and queue, `[meter]` meter task. See [Troubleshooting](17-troubleshooting.md#reading-the-serial-log).

Next: [Pairing protocol](23-pairing-protocol.md).
