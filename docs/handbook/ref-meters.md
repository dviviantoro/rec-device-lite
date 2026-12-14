# Meter list

Which meters the device can read, and how far each entry can be trusted. The device reads **one meter**. You choose it during pairing.

## Which kind

| Meter | Connection | Typical use |
|---|---|---|
| **PZEM-004T v3** | wired straight to the screen board (9600 baud) | one circuit: the cheap choice |
| **An existing industrial meter** | RS-485 Modbus RTU, through the interface board or an RS-485 module | a meter that is already installed |

The device only **reads** industrial meters. It never writes a setting or resets a counter on them. The one exception is the PZEM's "reset energy" command, which you start from the Settings screen.

## Supported meters

| Name in the pairing list | Address | Baud | Format | What to know |
|---|---|---|---|---|
| PZEM-004T v3 | any (`0xF8`) | 9600 | 8N1 | address and speed are fixed: nothing to set |
| Eastron SDM120 | 1 | 2400 | 8N1 | single phase |
| Eastron SDM630 | 1 | 9600 | 8N1 | three phase |
| Carlo Gavazzi EM210 | 1 | 9600 | 8N1 | the frequency scale is a guess |
| Carlo Gavazzi EM330/EM340 | 1 | 9600 | 8N1 | |
| Lovato DMED330 | 1 | 9600 | 8N1 | address rule and standard speed are guesses |
| Siemens 7KT PAC1600 | 1 | 9600 | 8N1 | same register table as the Lovato DMED |
| Siemens PAC3120/3200/4200 | 126 | 19200 | 8N2 | PAC3200 and PAC4200 need Siemens' RS-485 extra module |
| ABB B23/B24 | 1 | 9600 | 8N1 | the order of the halves of 32-bit values is a guess |
| Chint DTSU666 | 1 | 9600 | 8N1 | covers the `0x2000` register map only. The CT/VT ratio is not applied |
| Schneider iEM3150 to iEM3355 | 1 | 19200 | 8E1 | the standard speed is a guess: set it on the meter |

The list in the pairing page always comes from the device, so it matches the software on it.

**Not supported:** Selec, Socomec, Schneider PM2100/PM5100, Carlo Gavazzi EM24. No official register table could be found for them.

The evidence for each entry is in the [research notes](../power-meter-research.md). To add a meter, see [Add a meter](how-add-meter.md).

## How far to trust them

> Every entry was built from the maker's manual and is checked by tests against the manual's own example messages. None has run on a real meter.

The guesses that remain:

- the address rule of the Lovato, PAC1600 and PAC3120/3200/4200 tables (off by one or not)
- the order of the two halves of 32-bit values for ABB, Schneider and Siemens
- the EM210 frequency scale
- the Schneider standard serial settings
- the standard Lovato address and speed

The device rejects numbers that cannot be true (a voltage above 100 kV, a frequency above 1 kHz, a power factor above 1.5) and then shows **Meter not responding**. Not every wrong guess is caught: some can still give believable, wrong numbers. Always compare with the meter's display.

## What the device reads

Six totals: **voltage, current, active power, frequency, power factor and the total energy** (as watt-hours).

On three-phase meters it shows one voltage (the average, or phase 1 if the table has no average), the **sum** of the three currents, and the total power. There are no screens per phase. The energy total is the meter's own, so it only changes when the meter's does.

## When the meter stops answering

After 3 seconds without an answer the device treats the meter as faulty and stops storing and sending readings. After 5 seconds the screen shows a banner ("No reply for ...") and the light turns red. It carries on by itself when the meter answers again. With the real software, the device never sends made-up or old numbers.

To help fix an entry, report the meter model, its settings and what the device shows.
