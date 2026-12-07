# Add a meter

A meter is one row in the profile table in `src/meter_profiles.cpp`. No other firmware file, and no page code, needs to change: the pairing page gets its list from the device (`meters` command).

> **Only add a meter whose official register table you have read.** A profile built from forum posts or from memory produces wrong energy numbers that look plausible. Put the source in the comment above the row and in [power-meter-research.md](../power-meter-research.md).

## What you need from the manual

1. The **function code** for measurements (03 holding or 04 input).
2. The **register address** of each of: voltage, current, active power, frequency, power factor, total active energy.
3. The **data format** of each: 16 or 32 or 64 bit, signed or unsigned, or IEEE float.
4. The **scale**: what one count means (0.1 V, 0.001 A, ...).
5. The **word order** of 32 and 64 bit values (high word first, or low word first).
6. Whether the manual's addresses are **0-based or 1-based** (some count the first register as 1). That is `addr_off`.
7. The **defaults**: Modbus address, baud rate, parity and stop bits.
8. The **limits**: how many registers one request may read, and whether the meter accepts a read across a gap.
9. For three-phase: whether there is an **average or total** register, or only per-phase ones.

## The row

```cpp
// Eastron SDM120 (protocol V2.4): FC04, float32 high word first, default 2400 baud.
{"sdm120", "Eastron SDM120", 4, false, 0, 1, 2400, 0, 40, 0, 0, false, false,
 F(0x0000, MF_F32, 1.0), F(0x0006, MF_F32, 1.0), F(0x000C, MF_F32, 1.0), F(0x0046, MF_F32, 1.0), F(0x001E, MF_F32, 1.0),
 F(0x0048, MF_F32, 1000.0)},
```

| Position | Field | Meaning |
|---|---|---|
| 1, 2 | `key`, `name` | `key` is stored in NVS, so **never rename a released one**. `name` is shown in the pairing list |
| 3 | `fc` | 3 or 4 |
| 4 | `lo_word_first` | `true` if the least significant word comes first |
| 5 | `addr_off` | added to every register address on the wire (for 1-based tables use `-1`) |
| 6, 7, 8 | `addr_def`, `baud_def`, `par_def` | defaults shown on the page. `par_def`: 0 8N1, 1 8E1, 2 8O1, 3 8N2 |
| 9 | `max_regs` | most registers per request the meter accepts |
| 10 | `merge_gap` | read across unlisted registers up to this many, to save requests (0 = only touching fields) |
| 11 | `min_count` | read at least this many (the PZEM wants exactly 10) |
| 12 | `can_reset` | PZEM only |
| 13 | `pf_quadrant` | the power factor is coded -2 to 2 and 1.2 means 0.8 (Schneider iEM3x50) |
| then | `v, i, p, f, pf, e_wh` | `F(register, format, scale)` for a plain value. For the sum of 3 consecutive values (the three phase currents) use `S3(register, format, scale)`. For the sum of 2 (two tariffs) write `MbField{register, format, AGG_SUM2, scale}` out in full: there is no `S2` macro |

The energy field's scale converts the raw value to **Wh**. A meter that counts kWh with 2 decimals uses `10.0`.

Formats: `MF_U16 MF_I16 MF_U32 MF_I32 MF_U64 MF_F32 MF_F64`.

## The test

`tools/meter_test.cpp` has a helper that builds a **simulated meter from the profile**: it places each value in the registers where the vendor's table says, and **refuses any read of a register the profile did not declare**. Add:

1. Nothing to register: the test walks the whole table, checks each profile's basic sanity (function code, default address, key length, no duplicate key) and runs the generic simulated-meter test on it. Raise the expected count in `test_profile_table` if you like.
2. A test that uses **an example frame from the manual**, if the manual has one, and checks the decoded numbers. This is what makes the test worth more than a self-check.
3. Any special case you introduced (a new scale, a sign convention, quadrant coding).

```bash
make -C tools test
```

Also update `FIRMWARE_METERS` in `app/src/rec/meters.ts`. That is a copy of the table used only by the **simulated device** in the pairing page. A real device reports its own list, so nothing breaks if you forget, but the simulation then shows a stale list, and **no test compares the two**.

## Then

1. `pio run` to confirm the image still fits (flash is about 72 % of the slot).
2. Add the meter to the table in [Meters](14-meters.md) and to the research document, **with its guesses written down**: word order assumed, address rule assumed, anything not verified on a real meter.
3. Say in the commit message that it was **not run on a real meter**, unless it was.

## Things that go wrong

- **Off by one register.** Many manuals use 1-based addresses. If every value is shifted, change `addr_off`.
- **Word order.** If a 32-bit value looks like a huge number or a tiny one, flip `lo_word_first`.
- **Scale.** The meter may report primary values (after the CT ratio) or secondary values: check which, on the meter itself.
- **Energy as float.** A 32-bit float loses precision above 16 million: for the energy counter use an integer or a 64-bit format when the meter offers it.
- **Meters that need a write** to start measuring or to select a mode are out of scope: the firmware never writes.
