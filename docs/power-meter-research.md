# Industrial power meters: how to read them from the REC device

Research for adding a **read-only connection to existing industrial power meters** (instead of, or next to, the PZEM-004T). Vendors covered: Schneider Electric, Eastron, Chint, Selec, ABB, Siemens, Carlo Gavazzi, Socomec, Lovato.

Written 2026-12-06. Register tables below were read from the vendor documents listed in [Sources](#sources), unless a row says otherwise. **Always check the manual for your exact model and firmware before relying on an address.** Several vendors reuse a family name for meters with different maps.

---

## 1. Short answer

- **Every vendor here supports Modbus RTU over RS-485** on at least part of its range. That is the one interface the device needs. Modbus TCP exists on some Ethernet models and can be a second option because the ESP32 has Wi-Fi.
- **The meters do not share a register map.** What differs per family: 0-based or 1-based addresses, function code 03 or 04, number format (float32, scaled 32-bit integer, 64-bit counter), word order, and scale factors. The firmware therefore needs a **meter profile table**, not one hard-coded map.
- **Defaults differ**, so connection settings (address, baud, parity) must be entered or discovered. Factory address is 1 for most, **254 for the Chint DTSU666** doc I read. Factory baud is 9600 for most, **2400 for the Eastron SDM120** doc I read, 4800 or 9600 for the Carlo Gavazzi EM24-IS.
- **What we need per meter is small:** voltage, current, active power, frequency, power factor and cumulative import energy. Every meter below has these.

### What was and was not verified

| Vendor | Models checked | Evidence level |
|---|---|---|
| Eastron | SDM630 (protocol V1.8), SDM120 (V2.4) | **Register table read** |
| Carlo Gavazzi | EM210 (v4 r3), EM24-IS SFA/SFB (r2.0) | **Register table read** |
| Lovato | DMED (I315IGB08_22) | **Register table read**. DMG manual read for protocol rules only, not the register table. |
| Siemens | 7KT PAC1600 (manual 08/2018), PAC2200CLP (12/2022), PAC3120/PAC3220 (10/2019), PAC3200 (12/2016), PAC4200 | **Register table read** |
| ABB | B23/B24 (2CMC485003M0201 rev A) | **Register table read**. M4M manual read for frame format only. |
| Chint | DTSU666 user manual ZTY0.464.1541 (11/2022), plus the Sungrow-hosted protocol sheet | **Register table read** (float32 map at `0x2000`, scale factors printed). A second, older map generation exists (the Sungrow sheet). See section 3. |
| Schneider Electric | iEM3150/3155/3250/3255/3350/3355 (DOCA0005EN-14, 08/2023) | **Register table read** |
| Carlo Gavazzi | EM330/EM340 (EM300 series protocol v2 r13, EM24-IS SFA/SFB, EM210) | **Register tables read** |
| Schneider Electric | PM2100, PM5100 | **Documents located only.** The manuals are on Schneider's site, but its servers answer scripted downloads with "Access Denied" (not bypassed), so no register addresses were read. |
| Selec | MFM384, EM3490, EM2M | **Not verified.** Only third-party hints, and I found no official map for EM3490 or EM2M. |
| Socomec | COUNTIS E, DIRIS A | **Not verified.** Socomec's own table pages are behind a bot check, which I did not try to bypass. Only third-party hints. |

---

## 2. Cross-vendor comparison

| Vendor / model | Interface | Read function | Address base | Number format | Word order | Default serial settings (from the doc) |
|---|---|---|---|---|---|---|
| Eastron SDM630 | RS-485 RTU | 04 (input) | 0-based, 2 regs per value | float32 | high word first (default, switchable) | address 1, 9600, 8N1 (baud 2400 to 38400) |
| Eastron SDM120 | RS-485 RTU | 04 (input) | 0-based | float32 | high word first | address 1, **2400**, 8N1 (1200 to 9600 selectable) |
| Chint DTSU666 (user manual map) | RS-485 RTU | 03 (write 10) | 0-based | float32 with scale in the table | high word first ("ABCD") | address **1** (the Sungrow-branded sheet says 254), 9600, n.1 |
| Carlo Gavazzi EM210 | RS-485 RTU | 03 or 04 | 0-based (physical address) | INT32 and INT16, scaled | **low word first** | set at the meter. Baud register 0 = 9600 (default), parity 0 = none |
| Carlo Gavazzi EM24-IS SFA | RS-485 RTU | 03 or 04 | 0-based | INT32 and INT16, scaled | **low word first** | baud register 0 = 4800, 1 = 9600. 1 stop bit, no parity, fixed |
| Lovato DMED | RS-485 RTU (ASCII and TCP on some models) | 04 (03 also works) | 0-based, **request address minus 1** per the manual's example | unsigned or signed 32-bit, 64-bit for energy, scaled | high word first | set at the meter (setup menu) |
| Lovato DMG | RS-485 RTU, ASCII, TCP | 03, 04 | not read | not read | big endian, high word first | node number set at the meter |
| Siemens 7KT PAC1600 | RS-485 RTU or ASCII | 03, 04 | 0-based | scaled 32-bit, same layout as Lovato DMED | high word first | address 1, 9600, 8N1 (7KT1682 only has the interface) |
| Siemens PAC3120 (built-in RS-485), PAC3200 / PAC4200 (RS-485 expansion module) | RS-485 RTU | 03, 04 | offsets start at 1 | float32, energy float64 | high word first (not stated) | PAC3120 delivery state: address **126**, **19200**, **8N2** |
| Siemens PAC2200CLP | **Modbus TCP only** (per the manual's appendix) | 03, 04 | offsets start at 1 | float32 | high word first (not stated explicitly) | TCP port configurable |
| ABB B23/B24 | RS-485 RTU (also EQ-Bus) | 03 | start registers as printed (hex) | unsigned and signed, scaled, 1, 2 or 4 regs | not stated in text I read | address 1 to 247, baud 1200 to 115200, parity none/odd/even, set from the front |
| Schneider iEM3150/3155/3250/3255/3350/3355 | RS-485 RTU | 03 (16 and 43/14 also) | 0-based, "Address" column is the wire address, "Register" = address + 1 | float32, 64-bit Wh | not stated | address 1 to 247, baud 9600/19200/38400, parity odd/even/none, 1 stop bit. Defaults not stated |
| Schneider PM2100/PM5100, Selec, Socomec | RS-485 RTU on listed models | not verified | not verified | not verified | not verified | not verified |

---

## 3. Per-vendor notes and key registers

Notation: "reg" means one 16-bit Modbus register. Addresses are the on-the-wire (0-based) address in hex unless stated.

### Eastron

SDM630 and SDM120 (and the rest of the SDM line) use the same layout: **function 04, every value is a float32 in two registers, address must be even, read length must be even.**

| Quantity | SDM630 (3-phase) | SDM120 (1-phase) |
|---|---|---|
| Voltage L1-N | `0x0000` | `0x0000` |
| Current L1 | `0x0006` | `0x0006` |
| Active power | L1 `0x000C`, **total `0x0034`** | `0x000C` |
| Power factor | total `0x003E` | `0x001E` |
| Frequency | `0x0046` | `0x0046` |
| Import active energy (kWh) | `0x0048` | `0x0048` |
| Export active energy (kWh) | `0x004A` | `0x004A` |

Other SDM630 rows: L2/L3 voltage `0x0002`/`0x0004`, L2/L3 current `0x0008`/`0x000A`, total VA `0x0038`, total VAr `0x003C`, sum of currents `0x0030`, average L-N voltage `0x002A`, line-to-line voltages from `0x00C8`.

Limits and settings (SDM630 doc): at most 40 values (80 registers) per request. Config is in holding registers, float32 as well: node address at `0x0014` (1 to 247, default 1), baud at `0x001C` (0 = 2400, 1 = 4800, **2 = 9600 default**, 3 = 19200, 4 = 38400), parity/stop at `0x0012` (0 = none and 1 stop, default). SDM120 baud register: **0 = 2400 (default)**. Changes need a restart.

Gotcha seen in the field: using the SDM630 map on an SDM120 returns zeros for the registers the SDM120 does not have.

### Chint (DTSU666, DDSU666)

**User manual map (ZTY0.464.1541, used by the firmware).** Modbus RTU, function 03 (read) and 10 (write), factory address **1**, **9600 baud, no parity, 1 stop bit** (n.1), baud selectable 1200 to 9600. Floats are IEEE 754 single precision, byte order "ABCD" (high word first). The table lists a scale next to each unit; the value to display is the register value times that scale.

| Quantity | Address | Regs | Type | Scale |
|---|---|---|---|---|
| Voltage Uab / Ubc / Uca | `0x2000` / `0x2002` / `0x2004` | 2 | float32 | x 0.1 V |
| Voltage Ua / Ub / Uc | `0x2006` / `0x2008` / `0x200A` | 2 | float32 | x 0.1 V (invalid on a three-wire network) |
| Current Ia / Ib / Ic | `0x200C` / `0x200E` / `0x2010` | 2 | float32 | x 0.001 A |
| Active power, total | `0x2012` | 2 | float32 | x 0.1 W |
| Power factor, total | `0x202A` | 2 | float32 | x 0.001 (sign: inductive / capacitive) |
| Frequency | `0x2044` | 2 | float32 | x 0.01 Hz |
| Forward active energy, total | `0x101E` | 2 | float32 | kWh |

- The manual does **not** say whether the `0x2000` block is primary or secondary side when a CT or VT ratio is set. The firmware applies no ratio. Check against the display when the ratio is not 1.
- Address and baud are in the meter's settings. The manual's own register table lists `0x0006` current ratio, `0x0007` voltage ratio and `0x0002` energy reset (a write, never done by this firmware).
- **Another map is in circulation.** The Sungrow-branded protocol sheet I read earlier uses a different layout (phase voltages `0x0061` to `0x0063`, total active power `0x016A`, forward energy `0x000A`, **factory address 254**) with no scale factors in its text. Meters sold with an inverter may carry that map. The firmware profile `dtsu666` is the user manual map only. If a meter answers with an exception at `0x2006`, it is probably the other generation.
- A forum thread reports that on the single-phase DDSU666 `0x2006` is reactive power, not active power. The DDSU666 is **not** covered by the profile.

### Carlo Gavazzi (EM210, EM24, EM340/EM330)

Function 03 and 04 are identical. **32-bit values are low word first** (the document says "word order is LSW to MSW"), the opposite of Eastron. Values are integers with a weight.

| Quantity | EM210 address | Type | Weight |
|---|---|---|---|
| Voltage L-N (system) | `0x0024` | INT32 | V x 10 |
| Voltage L1-N | `0x0000` | INT32 | V x 10 |
| Current L1 | `0x000C` | INT32 | A x 1000 |
| Active power (system) | `0x0028` | INT32 | W x 10 |
| Power factor | `0x0031` | INT16 | PF x 1000 (negative = export) |
| Frequency | `0x0033` | INT16 | Hz (per the EM210 table, check against the display) |
| Import active energy | `0x0034` | INT32 | kWh x 10 |
| Export active energy | `0x004E` | INT32 | kWh x 10 |

- **EM210:** reads of up to 61 registers per request. Serial config in holding registers: address `0x2000` (1 to 247), baud `0x2001` (0 = 9.6 kbps default, 1 = 19.2, 2 = 38.4, 3 = 57.6, 4 = 115.2), parity `0x2002` (0 = none default, 1 = even).
- **EM24-IS SFA/SFB:** same style, different addresses: voltage L1-N `0x0000`, current L1 `0x000C`, PF `0x0032` (INT16, x 1000), Hz `0x0037` (x 10), total import kWh `0x003E` (x 10). Address `0x110A`, baud `0x110B` (0 = 4800, 1 = 9600), fixed 1 stop bit and no parity. At most 11 registers per request. I did not see a total active power row in the part of the table I read.
- **EM330/EM340 (and ET330/ET340)**, EM300 series protocol v2 r13: functions 03 and 04, INT32/UINT64 **low word first**, at most **50 registers per request**. The layout matches the EM210 for every row used here: voltage L-N system `0x0024` (V x 10), current L1 to L3 `0x000C` (A x 1000), active power system `0x0028` (W x 10), PF system `0x0031` (INT16, x 1000), frequency `0x0033` (INT16, **Hz x 10**), import energy total `0x0034` (kWh x 10). Serial settings are holding registers `0x2000` address (default 1), `0x2001` baud (1 = 9.6 kbps default, 2 = 19.2, 3 = 38.4, 4 = 57.6, 5 = 115.2), `0x2002` parity (1 = none default, 2 = even), `0x2003` stop bits. Energy on EM340 units made from October 2018 also has 3-decimal totalizers.
- The family has several protocol documents (EM24-DIN, EM24-IS, EM210, EM100/ET100 single-phase). **Match the document to the exact model.**

### Lovato (DMED energy meters, DMG analyzers)

DMED table (function 04, 03 also accepted). Values are 32-bit, **high word first**, scaled:

| Quantity | Address | Type | Scale |
|---|---|---|---|
| Phase voltage L1 | `0x0002` | unsigned 32 | V / 100 |
| Phase current L1 | `0x0008` | unsigned 32 | A / 10000 |
| Active power L1 | `0x0014` | signed 32 | W / 100 |
| Equivalent (total) active power | `0x003A` | signed 32 | W / 100 |
| Frequency | `0x0032` | unsigned 32 | Hz / 100 (DMED310T2, 320), Hz / 1000 (DMED330) |
| Equivalent power factor | `0x0040` | signed 32 | / 10000 |
| Total imported active energy | `0x1B20` | 64-bit, 4 registers | kWh / 100 |
| Total exported active energy | `0x1B24` | 64-bit | kWh / 100 |

- **Address gotcha:** the manual's worked example reads active power L2 (table address `0x0016`) by sending `0x0015`, described as "the address of the register decreased by one". Check this on the real meter before trusting a table address.
- Which rows exist differs per model (310T2, 320, 330), and the table's availability marks did not survive text extraction. Check the table for your model.
- DMG series (DMG7000 to 9000, EXS4 modules): RTU, ASCII and TCP, functions 03, 04, 06, 10, big endian with the high word first, node number identifies the device. I did not read its register table. Document: I676IGB11_23.

### Siemens (7KT PAC1600, SENTRON PAC2200, PAC3200)

- **7KT PAC1600 (7KT1682 has the Modbus interface):** Modbus RTU or ASCII, default **address 1, 9600 baud, 8 data bits no parity, 1 stop bit**. Its register table is, in the rows I compared, the **same as the Lovato DMED table** (voltage `0x0002` V/100, current `0x0008` A/10000, frequency `0x0032` Hz/100, total active import energy `0x1B20` kWh/100, same signed and unsigned long formats). One map can therefore serve both families, but verify per model.
- **PAC2200CLP:** the equipment manual (12/2022) documents **Modbus TCP only**. Values are float32 with offsets starting at 1: voltage L1-N offset 1, frequency 55, total active power 65 (W), total power factor 69. For RTU on a PAC2200, use the plain 7KM PAC2200 variant and its own manual. I did not read that one.
- **PAC3120, PAC3200, PAC4200 share one float32 table** for every row needed here (checked in the PAC3120/3220 manual 10/2019, the PAC3200 manual and the PAC4200 manual). Functions 03 and 04, offsets start at 1:

| Quantity | Offset | Regs | Type | Unit |
|---|---|---|---|---|
| Voltage L1-N / L2-N / L3-N | 1 / 3 / 5 | 2 | float32 | V |
| Current L1 / L2 / L3 | 13 / 15 / 17 | 2 | float32 | A |
| Frequency | 55 | 2 | float32 | Hz |
| Average voltage L-N | 57 | 2 | float32 | V |
| Average current | 61 | 2 | float32 | A |
| Total active power | 65 | 2 | float32 | W |
| Total power factor | 69 | 2 | float32 | |
| Active energy import, tariff 1 / tariff 2 | 801 / 805 | **4** | **float64** | Wh |

  Total import energy is tariff 1 plus tariff 2. Only the **PAC3120** has RS-485 built in (the PAC3220 has Ethernet). The PAC3200 and PAC4200 need the **SENTRON PAC RS485 expansion module** for Modbus RTU. PAC3120 delivery state: **address 126, 19200 baud, 8N2**. Settings registers (PAC3120 manual): address 63019, baud 63021 (0 = 4800, 1 = 9600, 2 = 19200, 3 = 38400, 4 = 57600, 5 = 115200), format 63023 (0 = 8N2, 1 = 8E1, 2 = 8O1, 3 = 8N1). Whether the wire address is the offset or offset minus 1 is not shown in the manuals (no example frame). The firmware assumes offset minus 1 and rejects out-of-range values, so a wrong guess shows as a fault, not as wrong numbers. Check this on the first real meter.

### ABB (B21, B23, B24, A43, M4M, EQ meters)

B23/B24 (2CMC485003M0201 rev A): Modbus RTU on RS-485 (the same port can be switched to ABB's EQ-Bus), **function 03**, address 1 to 247, baud 1200 to 115200, parity none/odd/even. Settings are changed from the front buttons.

| Quantity | Start reg | Regs | Resolution | Type |
|---|---|---|---|---|
| Voltage L1-N | `0x5B00` | 2 | 0.1 V | unsigned |
| Current L1 | `0x5B0C` | 2 | 0.01 A | unsigned |
| Active power, total | `0x5B14` | 2 | 0.01 W | signed |
| Frequency | `0x5B2C` | 1 | 0.01 Hz | unsigned |
| Power factor, total | `0x5B3A` | 1 | 0.001 | signed |
| Active energy import | `0x5000` | **4** | 0.01 kWh | unsigned |
| Active energy export | `0x5004` | 4 | 0.01 kWh | unsigned |

Word order across multi-register values is not stated in the text I read. Confirm with a known reading. The B21 and A43/A44 manuals have their own Modbus chapters and **may not use these addresses**. The M4M analyzer manual shows the same `0x5Bxx` style start addresses in its examples, but I only read its frame description, not its map.

### Schneider Electric

**iEM3150, iEM3155, iEM3250, iEM3255, iEM3350, iEM3355** (user manual DOCA0005EN-14, 08/2023). Modbus RTU, **function 03** (also 16 and 43/14 device identification). The manual's "Address" column is the address on the wire and "Register" is address plus 1, so use the Address column. Settings are made on the meter display: baud 9600, 19200 or 38400, parity odd, even or none, 1 stop bit, address 1 to 247. The manual does not state the factory defaults.

| Quantity | Address | Regs | Type | Unit |
|---|---|---|---|---|
| Current I1 / I2 / I3 | `0x0BB7` / `0x0BB9` / `0x0BBB` | 2 | float32 | A |
| Current average | `0x0BC1` | 2 | float32 | A |
| Voltage L-N average | `0x0BDB` | 2 | float32 | V |
| Voltage L1-N / L2-N / L3-N | `0x0BD3` / `0x0BD5` / `0x0BD7` | 2 | float32 | V |
| Total active power | `0x0BF3` | 2 | float32 | **kW** |
| Total power factor | `0x0C0B` | 2 | float32 | quadrant coded (below) |
| Frequency | `0x0C25` | 2 | float32 | Hz |
| Total active energy import | `0x0C83` | **4** | **int64** | **Wh** |
| Total active energy import (float) | `0xB02B` | 2 | float32 | kWh |

- **Power factor** at `0x0C0B` runs from -2 to +2: 0 to 1 and -1 to 0 are two quadrants, and values beyond 1 in magnitude belong to the other two. The magnitude is the value if it is at most 1, otherwise 2 minus the value. Models iEM3155/3255/3355 with newer firmware also have a plain -1 to +1 register at `0x0C77`.
- Total reactive and apparent power are **not available** on iEM3150, iEM3250 and iEM3350.
- **Float and 64-bit word order is not stated.** High word first is assumed.
- The iEM3100/3200/3300 series also has BACnet and M-Bus models (iEM3165, iEM3175, iEM3135 and others). Only the models above have Modbus RTU.

**PM2100 and PM5100/PM5300 are not verified.** The documents exist: PM5100 user manual EAV15105-EN11 (10/2023), PM2100 user manual NHA2779002-11 (06/2024), and the PM5100/PM5300 register list spreadsheet from Schneider FAQ FA234017. Schneider's servers refused scripted downloads ("Access Denied"), which I did not try to get around. If you download the manuals and put them in the repo, the profile can be added the same way.

### Selec

Not verified. A third-party site reports for the MFM374/MFM383A/EM2M-1P family: RS-485 Modbus, **default 9600 baud, 9600 or 19200 selectable, 1 stop bit, no parity, 32-bit float values in input registers (3xxxx)**. I found **no official register map** for the MFM384 or EM3490, and the MFM384 default address is unconfirmed. Next step: get the manuals from Selec's download page.

### Socomec

Not verified. Socomec publishes "MODBUS TABLES" pages per product (for example COUNTIS P44 and DIRIS Digiware I-35, in decimal and hex, function 03), but the site served a bot check to scripted requests, so they were not read. Third-party maps describe COUNTIS E-series address and baud settings in a configuration block and hex registers such as `0x9001`. Treat all of that as unconfirmed. For DIRIS A10, A40 and A41 an official RS-485 JBUS/MODBUS guide exists.

---

## 4. What this means for the device

### Hardware

1. **RS-485 transceiver.** Add a 3.3 V RS-485 transceiver. A ready-made **TTL to RS-485 module with automatic direction control** removes the need for a DE/RE pin. Use an **isolated** one when the meter is in a switchboard.
2. **Pins.** The firmware currently uses UART2 on IO35 (RX) and IO22 (TX) for the PZEM. Those PZEM pins are still unverified on this board. An RS-485 transceiver needs the same two pins (three without auto-direction). Confirm which GPIO the board actually exposes before ordering hardware.
3. **Termination and bias.** 120 ohm termination at both ends of a long run, shielded twisted pair, A/B polarity matters (labels differ between vendors).
4. **Serial format.** Support 8N1, 8E1, 8O1 and 8N2, with baud from 1200 to 115200.

### Firmware: a meter profile table

One driver, many profiles. A profile holds:

- read function (03 or 04) and address base,
- word order (high word first or low word first) and byte order,
- per quantity: register, register count, type (float32, int16, int32, uint32, uint64), signedness, scale,
- how to build the PZEM-style set the UI already shows: V, I, P, f, PF, kWh,
- limits: maximum registers per request (11, 40, 61 or 80 depending on family).

Rules to build in from what was found:

- **Read only.** Never write to a meter. The device never needs function 06 or 10.
- Eastron needs even addresses and even lengths. Carlo Gavazzi is low word first. Lovato's example uses address minus 1.
- Poll once per second, in blocks, and keep the "never upload invented numbers" rule: a failed or implausible read is a fault, not a zero.
- Energy: send `e_wh` as Wh for every meter (convert from kWh with the right scale).
- Three-phase meters give per-phase values. The current UI shows one set. See the open decisions below.

### Connecting without guessing

- The app (or the device settings) asks for: meter model (profile), Modbus address, baud, parity and stop bits.
- **Optional auto-scan:** try common combinations (address 1, 254 and a few more, bauds 9600, 4800, 2400, 19200, parities none and even) and test each with a known read, such as Eastron `0x0000` float voltage between 80 and 300, or the Chint device-type register. Scanning a shared bus is slow and can disturb other masters, so it should be a user-triggered action with a time limit.
- Some meters offer an identity read (Lovato function 17 report slave ID, Siemens PAC2200 function 0x2B, Chint device-type register) which makes model detection safer.

### Protocol options besides RS-485

- **Modbus TCP** works for meters with Ethernet (for example Siemens PAC2200CLP) over the Wi-Fi LAN. It needs the meter's IP and a network path, so it is a later option.
- Pulse (S0) outputs only give energy, not live power, so they are not a substitute.

---

## 5. Decisions

Decided on 2026-12-06:

| Question | Decision |
|---|---|
| Display for three-phase meters | **Totals only.** Same screens as today: total active power, average voltage, summed or average current, frequency, power factor, import kWh. |
| Meter families, first version | **Eastron SDM**, **Carlo Gavazzi EM210 / EM24**, **Lovato DMED and Siemens PAC1600**, **ABB B23/B24**, and other industrial meters too. The profile table is built so more families can be added. Chint, Schneider, Selec and Socomec still need their register maps verified from the manuals first (see section 1). |
| Hardware | **Isolated TTL-to-RS-485 module with automatic direction on this board**, using two free GPIO pins. Which pins the board exposes still has to be confirmed from its schematic. |
| Server API | **Unchanged.** `/readings` keeps its current fields and carries totals only. |

Still open: the exact GPIO pins, and the register maps for the unverified vendors.

### Implemented in firmware (2026-12-06)

Profiles live in `src/meter_profiles.cpp`. The Modbus framing, decoding and read planning is plain C++ and is tested on a computer with `make -C tools test` (the vendors' own example frames plus a strict simulated slave per profile). The app picks a profile with the `meters` and `set` commands of the `rec-cfg` endpoint (see the README).

| Profile key | Meter | Notes |
|---|---|---|
| `pzem` | PZEM-004T v3 | Default. The only meter whose energy can be reset (function 0x42). |
| `sdm120` | Eastron SDM120 | Default 2400 baud per the V2.4 document. |
| `sdm630` | Eastron SDM630 | Average L-N voltage, sum of line currents, total power. |
| `em210` | Carlo Gavazzi EM210 | Low word first. The table gives the frequency weight as whole hertz, so frequency has 1 Hz resolution. Check it against the meter display. |
| `dmed330` | Lovato DMED330 | Wire address is the table address minus one. Default address and baud are guesses. |
| `pac1600` | Siemens 7KT PAC1600 | Same table as the DMED in the rows used. The minus-one address rule is assumed, not confirmed. |
| `em340` | Carlo Gavazzi EM330/EM340 | Same layout as the EM210 with frequency x 0.1. Max 50 registers per request (the meter limit). |
| `dtsu666` | Chint DTSU666 | User manual float32 map. Voltage is phase A only, CT/VT ratio not applied, the other map generation is not covered. |
| `b23` | ABB B23/B24 | High word first assumed (the manual does not say). Voltage is L1-N only. |
| `pac3x00` | Siemens PAC3120 / PAC3200 / PAC4200 | Float32 table plus float64 energy (tariff 1 + 2). Wire address assumed to be offset minus 1. Defaults are the PAC3120 delivery state (address 126, 19200, 8N2). |
| `iem3x50` | Schneider iEM3150 to iEM3355 | Float32, power in kW, quadrant-coded power factor, 64-bit Wh. Default serial settings are guesses. |

Not included: Schneider PM2100 and PM5100 (manuals blocked, see above), Carlo Gavazzi EM24-IS (the table has no active power row) and EM24-DIN (protocol not read), Selec (the MFM384 datasheet lists the interface only, and I found no official register map; the third-party page builds its table with a script), and Socomec (the register tables are on pages behind a bot check, not bypassed; the E23/E24 manual only points there).

Behaviour: every meter except the PZEM is read only. Total energy is carried as a 48-bit Wh counter in the offline buffer and the upload, so large industrial counters do not wrap. Power can be negative while exporting; power factor is shown as its absolute value.

**None of the non-PZEM profiles has been tried on a real meter.** The first test on hardware should compare each value with the meter's own display, and check the guesses above: the Lovato, PAC1600 and PAC3x00 address rules, ABB, Schneider and Siemens float word order, the EM210 frequency weight, and the Schneider default serial settings. The decoder rejects implausible values (voltage above 100 kV, frequency above 1 kHz, power factor above 1.5), so a wrong address or word order should show as a meter fault, not as wrong numbers.

---

## Sources

Primary documents I downloaded and read:

- Eastron SDM630 Modbus protocol V1.8: <https://communityarchive.victronenergy.com/storage/attachments/sdm630-modbus-protocol.pdf>
- Eastron SDM120 Modbus protocol V2.4: <https://res.cloudinary.com/fastron-electronics/image/upload/v1625456706/Eastron%20Europe/SDM120-MODBUS_Protocol.pdf>
- Chint DTSU666 communication protocol (Sungrow-branded copy, 2021-06-01): <https://forum.iobroker.net/assets/uploads/files/1666790912100-dtsu666-meter-communication-protocol_20210601.pdf>
- Carlo Gavazzi EM210 communication protocol v4 r3: <https://www.gavazziautomation.com/fileadmin/images/PIM/OTHERSTUFF/COMPRO/EM210_CP.pdf>
- Carlo Gavazzi EM24-IS SFA/SFB protocol r2.0: <https://www.gavazziautomation.com/fileadmin/images/PIM/OTHERSTUFF/COMPRO/EM24_IS_SFA_SFB.pdf>
- Lovato DMED Modbus instructions (I315IGB08_22): <https://datasheet.lovatoelectric.com/DOWNLOAD/Technical/TechInstructions/28.%20CONTATORI%20DI%20ENERGIA%20E%20ANALIZZATORI%20DI%20RETE/I315IGB08_22.pdf>
- Lovato DMG Modbus manual (I676IGB11_23): <https://datasheet.lovatoelectric.com/DOWNLOAD/Technical/TechInstructions/28.%20CONTATORI%20DI%20ENERGIA%20E%20ANALIZZATORI%20DI%20RETE/I676IGB11_23.pdf>
- ABB B23/B24 user manual (2CMC485003M0201): <https://library.e.abb.com/public/6d7783fdb45ace75c1257c3f00474022/B23_B24_User_Manual.pdf.pdf>
- ABB M4M Modbus manual v1.05: <https://library.e.abb.com/public/ca20a071b8514cc484e55c46ac191436/Modbus%20manual%20v.%201.05.pdf>
- Siemens 7KT PAC1600 manual (08/2018): <https://assets.new.siemens.com/siemens/assets/api/uuid:4669b2cb-315b-469c-b196-b8720b47e30f/manuale-7kt-multimetri-pac1600.pdf>
- Siemens SENTRON PAC2200CLP equipment manual (12/2022): <https://cache.industry.siemens.com/dl/files/220/109783220/att_1123451/v2/MAN_L1V30820585B-04_en_en-US.pdf>

Pointers only (documents not read, or only partly read):

- Schneider iEM3150/3250 Modbus maps thread: <https://community.se.com/t5/Metering-Power-Quality/iEM3150-iEM3250-iEM3350-Modbus-Maps/m-p/185026>
- Schneider PM5100/PM5300 register list FAQ: <https://www.se.com/uk/en/faqs/FA234017>
- Selec MFM384 (third-party register page): <https://www.aggsoft.com/serial-data-logger/tutorials/modbus-data-logging/selec-mfm384.htm>
- Socomec COUNTIS P44 Modbus tables (bot-protected): <https://www.socomec.co.in/sites/default/files/2025-12/COUNTIS-P44-4QCT-COM-tables_COMMUNICATION-TABLE_2025-12-11-17-09-41_English_PLURI.html>
- Carlo Gavazzi EM330/EM340 protocol (third-party copy only): <https://www.scribd.com/document/623315071/em330-em340-et330-et340-cp>
- DTSU666-H Arduino reader (example of the Huawei/Chint variant): <https://github.com/Etyop/DTSU666-H-Arduino-Reader>
