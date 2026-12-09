# Meters

The device reads **one meter**. Choose it during pairing.

## Which meter

| Meter | Connection | Typical use |
|---|---|---|
| **PZEM-004T v3** | its serial port, wired directly (9600 baud) | a single circuit: the cheap default |
| **An existing industrial meter** | RS-485 Modbus RTU through an RS-485 adapter | reading a meter that is already installed |

The device only **reads** industrial meters: it never writes a setting or resets a counter on them. The one exception is the PZEM's "reset energy" command, which you trigger from the Settings screen.

## Supported meters

| Pairing list name | Default address | Baud | Format | What to know |
|---|---|---|---|---|
| PZEM-004T v3 | any (`0xF8`) | 9600 | 8N1 | Address and speed are fixed: nothing to set |
| Eastron SDM120 | 1 | 2400 | 8N1 | single phase |
| Eastron SDM630 | 1 | 9600 | 8N1 | three phase |
| Carlo Gavazzi EM210 | 1 | 9600 | 8N1 | frequency scale is a guess, see below |
| Carlo Gavazzi EM330/EM340 | 1 | 9600 | 8N1 | |
| Lovato DMED330 | 1 | 9600 | 8N1 | address rule and default speed are guesses |
| Siemens 7KT PAC1600 | 1 | 9600 | 8N1 | same register table as the Lovato DMED |
| Siemens PAC3120/3200/4200 | 126 | 19200 | 8N2 | PAC3200 and PAC4200 need Siemens' RS-485 expansion module |
| ABB B23/B24 | 1 | 9600 | 8N1 | 32-bit word order is a guess |
| Chint DTSU666 | 1 | 9600 | 8N1 | covers the `0x2000` register map only. CT/VT ratio is not applied |
| Schneider iEM3150 to iEM3355 | 1 | 19200 | 8E1 | default speed is a guess: set it on the meter |

The list in the pairing page always comes from the device itself, so it matches the firmware. **Not supported:** Selec, Socomec, Schneider PM2100/PM5100, Carlo Gavazzi EM24. No official register table could be reached for them. [Power meter research](../power-meter-research.md) has the evidence for each entry.

### How trustworthy is each profile

Every profile was built from the manufacturer's manual and is **checked by tests against the manual's own example frames**. **None has run on a real meter.** The guesses that remain are: the address rule of the Lovato, PAC1600 and PAC3120/3200/4200 tables (one off), the order of the two halves of 32-bit values for ABB, Schneider and Siemens, the EM210 frequency scale, the Schneider default serial settings, and the default Lovato address and speed.

The decoder rejects implausible numbers (a voltage above 100 kV, a frequency above 1 kHz, a power factor above 1.5), so a wrong guess should show up as **"meter not responding"**, not as wrong numbers on the screen.

## Setting up an industrial meter

1. **On the meter**, note its Modbus address, baud rate, parity and stop bits (the front panel menu or its manual). The device must be told the same values.
2. **Wire** the RS-485 adapter (or the [interface board](https://github.com/dviviantoro/rec-device-lite/tree/main/hardware/rec-modbus), not yet built or tested): `A`/`B` to the meter, `RXD`/`TXD` to the board's IO35/IO22 (unverified pins, see [Before you start](10-before-you-start.md#wiring)). Many meters need `A` and `B` the right way round: if nothing answers, swap them.
3. **Pair** the device and choose the meter on the *Meter* step. The page fills in the factory defaults for that meter. Change them to match what the meter is really set to.
4. **Check the numbers.** Open the Live screen and compare voltage, current, power and the energy counter with the meter's own display. They must agree. If the meter is set to show primary values with a CT ratio, compare like with like.

<table><tr>
<td><img src="../screens/en-m1-live.png" width="190" alt="Live screen"></td>
<td><img src="../screens/en-m3-fault.png" width="190" alt="Meter fault banner"></td>
</tr></table>

**Meter fault:** after 3 seconds without an answer the device treats the meter as faulty and stops storing and sending readings. After 5 seconds the screen shows a banner ("No reply for ...") and the LED turns red. Normal operation resumes by itself as soon as the meter answers. The device never sends invented or stale numbers.

If the first test shows nonsense or a fault, [Troubleshooting](17-troubleshooting.md#meter) lists the usual causes. To help fix a profile, send the meter model, its settings and what the device shows, and see [Add a meter](24-add-a-meter.md).

## What the device reads

For every meter the device reads six totals: **voltage, current, active power, frequency, power factor and the cumulative energy counter** (as watt-hours). On three-phase meters it shows a single voltage (the average, or phase 1 where the table has no average), the **sum** of the three phase currents, and the total power. There are no per-phase screens. The energy counter is the meter's own, so it only ever changes when the meter's does.
