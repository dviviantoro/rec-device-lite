# Add a meter

For people who can change C++ code and have a meter that is not on the list.

A meter is one row in the profile table in `src/meter_profiles.cpp`. No other firmware file and no page code needs to change: the pairing page gets its list from the device (the `meters` command).

> **Only add a meter whose official register table you have read.** A profile built from forum posts or from memory gives wrong energy numbers that look right. Put the source in the comment above the row and in [the research notes](../power-meter-research.md).

## What you need from the manual

1. The **function code** for measurements (03 holding, or 04 input).
2. The **register address** of each of: voltage, current, active power, frequency, power factor, total active energy.
3. The **data format** of each: 16, 32 or 64 bit, signed or unsigned, or IEEE float.
4. The **scale**: what one count means (0.1 V, 0.001 A, and so on).
5. The **word order** of 32 and 64 bit values: high half first, or low half first.
6. Whether the manual counts addresses from **0 or from 1**. That is `addr_off`.
7. The **starting values**: Modbus address, baud rate, parity and stop bits.
8. The **limits**: how many registers one request may read, and whether the meter accepts a read across a gap.
9. For three phases: whether there is an **average or total** register, or only one per phase.

## The row

```cpp
// Eastron SDM120 (protocol V2.4): FC04, float32 high word first, default 2400 baud.
{"sdm120", "Eastron SDM120", 4, false, 0, 1, 2400, 0, 40, 0, 0, false, false,
 F(0x0000, MF_F32, 1.0), F(0x0006, MF_F32, 1.0), F(0x000C, MF_F32, 1.0), F(0x0046, MF_F32, 1.0), F(0x001E, MF_F32, 1.0),
 F(0x0048, MF_F32, 1000.0)},
```

| Position | Field | Meaning |
|---|---|---|
| 1, 2 | `key`, `name` | `key` is stored on devices, so **never rename a released one**. `name` is shown in the pairing list |
| 3 | `fc` | 3 or 4 |
| 4 | `lo_word_first` | `true` if the low half comes first |
| 5 | `addr_off` | added to every register address when sending (for tables counted from 1, use `-1`) |
| 6, 7, 8 | `addr_def`, `baud_def`, `par_def` | starting values shown on the page. `par_def`: 0 8N1, 1 8E1, 2 8O1, 3 8N2 |
| 9 | `max_regs` | most registers per request the meter accepts |
| 10 | `merge_gap` | read across this many unlisted registers to save requests (0 = only neighbours) |
| 11 | `min_count` | read at least this many (the PZEM wants exactly 10) |
| 12 | `can_reset` | PZEM only |
| 13 | `pf_quadrant` | the power factor is coded from -2 to 2, and 1.2 means 0.8 (Schneider iEM3x50) |
| then | `v, i, p, f, pf, e_wh` | `F(register, format, scale)` for a plain value. For the sum of 3 values in a row (the three phase currents) use `S3(register, format, scale)`. For the sum of 2 (two tariffs) write `MbField{register, format, AGG_SUM2, scale}` in full: there is no `S2` shortcut |

The energy field's scale turns the raw value into **Wh**. A meter that counts kWh with 2 decimals uses `10.0`.

Formats: `MF_U16 MF_I16 MF_U32 MF_I32 MF_U64 MF_F32 MF_F64`.

## Test it

`tools/meter_test.cpp` builds a **pretend meter** from the profile: it puts each value in the registers the maker's table names, and **refuses any read of a register the profile did not list**.

1. You do not need to register the meter: the test goes through the whole table, checks each profile (function code, address, name length, no double names) and runs the pretend-meter test on it. Raise the expected count in `test_profile_table` if you like.
2. If the manual has an example message, add a test that uses it and checks the decoded numbers. This is what makes the test worth more than checking itself.
3. Test any special case you added (a new scale, a sign rule, quadrant coding).

```bash
make -C tools test
```

Also update `FIRMWARE_METERS` in `app/src/rec/meters.ts`. It is a copy used only by the **pretend device** in the pairing page. A real device reports its own list, so nothing breaks if you forget, but **no test compares the two**.

## Then

1. Run `pio run` to check the program still fits (flash is about 72 % full).
2. Add the meter to [the meter list](ref-meters.md) and to the research notes, **with its guesses written down**: word order assumed, address rule assumed, anything not checked on a real meter.
3. Say in the commit message that it was **not run on a real meter**, unless it was.

## Things that go wrong

| Problem | What to do |
|---|---|
| Every value is shifted by one register | many manuals count from 1: change `addr_off` |
| A 32-bit value is huge or tiny | swap the word order (`lo_word_first`) |
| Values are off by a factor | check whether the meter reports values before or after the CT ratio |
| The energy total loses precision | a 32-bit float is not exact above 16 million. Use a whole number or 64-bit format if the meter has one |
| The meter needs a setting written before it measures | not supported: the firmware never writes |
