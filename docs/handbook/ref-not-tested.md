# What is not tested

Read this before you trust the project for anything real.

> Nothing in this project has run on real hardware yet. The firmware builds and links. The most important logic is tested on a computer. The first real run will probably need small fixes.

## What was tested, and how

| Tested | How |
|---|---|
| Every screen fits the display, in English and Indonesian | a computer program that draws each screen and checks the edges |
| Meter register tables, decoding and read planning, for 11 meter families and the PZEM | 301 checks against the makers' example messages and a strict pretend meter |
| Offline storage: order, restarts, power cuts, full memory, clock set late | 45 checks on a pretend file system with faults added |
| The test server | 11 tests |
| The pairing page, with the Bluetooth encryption checked against a second implementation | 21 tests, and 33 checks in a browser without a window |
| All three kinds of firmware build | `pio run` |

## Never run on real hardware

| Gap | What to do |
|---|---|
| **Every meter**, including the PZEM after its driver was rewritten as a profile | wire one and compare with the meter's display. Start with the PZEM or an Eastron SDM |
| **RS-485 pins** IO35 (receive) and IO22 (send) | check which pins your board brings out. Change `METER_RX` and `METER_TX` in `src/meter.cpp` |
| **Bluetooth pairing** between the page and the real firmware | pair once with the serial log open. The handshake is tested against a second implementation of the protocol, not against the device |
| The firmware must link `protocomm_ble` | it does. If a future Arduino version drops it, use the ESP-IDF part or NimBLE with the same GATT layout |
| **Loading firmware from the web page** | try it with a spare board. If it fails, use PlatformIO and note what the page said |
| **Web Bluetooth** in a real browser | Chrome on Android, or Chrome or Edge with a Bluetooth adapter. The test browser has no Bluetooth |
| **Display, touch and light pins** | copied from the related project `washable-node` |
| **The offline queue on the real flash memory** | run the device offline for some hours and watch `queued` and `storage_pct` (the waiting count and how full the store is). Wear after weeks of writing is unknown |
| **Sending 21000 stored readings** over a real network | time it once |

## The interface board

The [interface board](s2-order-board.md) passes KiCad's electrical and design rule checks and **has never been manufactured**.

| Gap | What to do |
|---|---|
| The whole circuit | order a few and do [step 6](s6-check-board.md) |
| Part directions for assembly | check every part with a direction in JLCPCB's preview |
| The layout of the ferrite beads and ground plane around the isolator | read Analog Devices' note AN-1349. It could not be opened while designing |
| Radio emissions, surge, static shocks, temperature | not tested |
| Speeds above 38400 baud | not checked |

## The modular board and the printed boxes

The [modular carrier board](../../hardware/rec-modular/README.md) passes the same KiCad checks and **has never been manufactured**. The [boxes](../../hardware/enclosure/README.md) **have never been printed**.

| Gap | What to do |
|---|---|
| Mains safety of the modular board and its box | have a qualified person check both before 220 V is connected |
| The whole circuit of the modular board | follow the first power-up steps on its page |
| Sizes of the display, the PZEM and the RS-485 module | measure yours, and print the box lid first |
| Heat inside a closed box | run it open first and feel how warm the supply gets |

## Guesses inside the meter profiles

None has been checked on a meter. Impossible values are rejected and show as a meter fault, but a wrong guess can still give believable, wrong numbers. Compare with the meter's display.

| Meter | Guess |
|---|---|
| Lovato DMED330 | address rule (off by one or not), standard Modbus address and speed |
| Siemens 7KT PAC1600 | same table as the DMED: the same guess |
| Siemens PAC3120/3200/4200 | the table's address offset, the order of the halves of 32-bit float values, standard serial settings |
| ABB B23/B24 | order of the halves of 32-bit values |
| Carlo Gavazzi EM210 | frequency scale (the manual says "Hz") |
| Chint DTSU666 | scaling, and **CT/VT ratios are not applied**: values are as the meter reports them. Only the `0x2000` register map is covered |
| Schneider iEM3150 to iEM3355 | standard speed and parity (set them on the meter), order of the halves of 32-bit values |

**No profile:** Selec, Socomec, Schneider PM2100/PM5100, Carlo Gavazzi EM24. No official table could be found. If you have the manual, [add one](how-add-meter.md).

The sources are in the [research notes](../power-meter-research.md).

## Not planned

- No update over Wi-Fi. There is one 3 MB program space, because two do not fit. Update by USB.
- One meter per device, totals only: no screens per phase, no tariffs, no cost.
- Industrial meters are read only.
- Upright screen only. English and Indonesian only.
- iPhones cannot pair: no browser on iOS has Web Bluetooth.
- The device cannot change one setting on its own: to change the server or Wi-Fi you pair again.

## Security limits

- The Wi-Fi password and device key are stored **unencrypted**. Anyone with the device and a USB cable can read them. Flash and NVS encryption are off.
- The pairing code protects the Bluetooth link, but anyone who can see the screen can read it. There is no button to confirm.
- The admin PIN protects the screen's Settings only. It does not stop someone with a USB cable.
- The test server has no accounts and a public standard key. It is not for the internet.
- The device does not accept certificates you made yourself.

## Behaviour to know about

- A power cut loses up to 10 readings in memory (up to 2 minutes of them).
- Readings from an earlier start that never got a time are dropped when the device restarts again.
- After a restart the device can send up to 255 readings again, so the server must ignore repeats.
- A server that answers `400`, `413` or `422` to a group loses that group.

## When you close a gap

Test it, then update this chapter and the start page: say what was checked, when, and with what. A gap that turns out to be a fault should also get a test.
