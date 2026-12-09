# REC Modbus interface board (rev A)

Connects the ESP32-3248S035 display to an industrial RS-485 Modbus RTU meter. It takes the 24 V found in a control cabinet, powers the display from it, and keeps the meter bus electrically isolated from the display.

> **Nothing here has been built or tested.** The design passes KiCad's electrical and design rule checks. That does not show that it works. Order a few boards, run the [first power-up checks](#first-power-up), and only then put one in a cabinet.

![3D view of the board](img/3d-angle.png)

| | |
|---|---|
| Size | 96 x 64 mm, 2 layers, four M3 holes (4 mm in from each corner) |
| Supply | 9 to 36 V DC. Resettable fuse (1.1 A), surge clamp, reverse-polarity diode |
| To the display | 5 V, GND, IO22, IO35 on screw terminals |
| Bus | RS-485 half duplex, A / B / signal ground, switchable 120 ohm termination, built-in bias |
| Isolation | ADM2587E (isolated data and power, 2.5 kVrms chip rating), 7.2 mm copper gap |
| Direction control | automatic: the firmware needs no direction pin and no change |
| Baud rate | designed for up to 38400. Higher speeds are not checked |
| Indicators | PWR, TX, RX LEDs, nine test points |

The isolation protects the electronics against ground differences and noise. It is **not a mains safety barrier**, and the board has not been tested for safety or EMC.

## Files

| File | What it is |
|---|---|
| [schematic.pdf](schematic.pdf) | schematic ([PNG](img/schematic.png)) |
| [board-2d.pdf](board-2d.pdf) | top copper, bottom copper (both seen from the top) and assembly drawing |
| [rec-modbus.step](rec-modbus.step) | 3D model, for checking the fit in an enclosure |
| `rec-modbus.kicad_pro` | KiCad 10 project: open this |
| [fab/](fab/) | Gerbers and drill (zip), JLCPCB bill of materials and placement file |
| [img/](img/) | 2D and 3D pictures |
| [gen/](gen/) | the scripts that generate all of the above |

![Top copper and silkscreen](img/2d-top.png)

## Wiring

| Terminal | Pin 1 | Pin 2 | Pin 3 |
|---|---|---|---|
| **J1** supply | +24 V | 0 V | |
| **J2** to display | 5V | GND | |
| **J3** to display | IO22 (display transmits) | IO35 (display receives) | |
| **J4** to meter | A (D+) | B (D-) | SG (bus signal ground) |

**To the display** (four short wires):

| This board | Display board |
|---|---|
| J2 `5V` | `VIN` on the display's serial connector (P1: VIN, TX, RX, GND). Leave TX and RX free |
| J2 `GND` | `GND` |
| J3 `IO22` | `IO22` on the expansion connector (P3: GND, IO35, IO22, IO21) |
| J3 `IO35` | `IO35` on the same connector |

> **Go by the names printed on your display board**, not by pin position or wire colour. Published pinouts of this board disagree about the order, and none was checked on a unit. Measure before you connect.

> **Never feed the display from USB and from J2 at the same time.** Take the 5 V wire out of J2 before you plug in USB to flash or read the log.

**To the meter:** use twisted pair for A and B, and connect SG to the meter's signal common if it has one. A and B are named differently by different makers: if the meter does not answer, swap them.

**Termination:** slide `SW1` to ON if this board is at one end of the bus (the usual case with one meter on a long cable), and make sure the other end is terminated too. In the middle of a bus, leave it OFF.

**Do not remove R13 and R14.** They are not only the usual idle bias: while the board transmits, they are what drives every "1" bit.

## Order from JLCPCB

1. Upload [fab/rec-modbus-gerbers.zip](fab/rec-modbus-gerbers.zip). 2 layers, 1.6 mm, 1 oz copper. The smallest features are 0.25 mm tracks, 0.2 mm gaps and 0.3 mm via holes.
2. Turn on **PCB assembly**, top side, and upload [the bill of materials](fab/rec-modbus-bom-jlcpcb.csv) and [the placement file](fab/rec-modbus-cpl-jlcpcb.csv).
3. **Check every part in the placement preview**, above all the polarity of C1, D2, D3, D4, D5, D6 and pin 1 of U1 to U4 and D7. The rotations were computed from JLCPCB's own footprints, but the preview is the only real check.
4. Check stock. The part numbers were looked up on 9 December 2026. The isolator (U4, about 8 USD) is the part to watch.
5. J1 to J4 are through-hole screw terminals. Have them assembled, or remove their rows from both files and solder them yourself.

The 3D model shows similar-looking Phoenix terminals and a scaled resistor for the fuse, because KiCad ships no model for the real parts. The footprints are for the real parts.

## First power-up

Use a bench supply set to 24 V with the current limit at 200 mA. Leave the display and meter disconnected.

| Check | Expected |
|---|---|
| Green PWR LED | on, supply current well under the limit |
| TP `5V` to TP `GND` | 4.8 to 5.1 V |
| TP `3V3` to TP `GND` | 3.2 to 3.4 V |
| TP `VISO` to TP `ISOG` | about 3.3 V |
| TP `GND` to TP `ISOG`, resistance, power off | open circuit |
| `SW1` ON, TP `A` to TP `B` | about +0.4 V |

Then raise the current limit to 1 A, connect the display, and connect one meter. Pair and choose the meter as described in the [handbook](https://dviviantoro.github.io/rec-device-lite/handbook/). The TX and RX LEDs should both flicker about once a second, and the numbers must match the meter's own display.

## How it works

- **Supply:** J1, fuse F1, clamp D1, series diode D2, then an LMR16030 step-down regulator makes 5 V. An AMS1117 makes 3.3 V for the logic. The fuse limits the board long before the regulator's 3 A rating.
- **Automatic direction:** an inverter (U3) turns the transmit line into the driver enable. The driver is on only while a "0" is sent; "1" bits are held by the bias resistors. The receiver is off while the driver is on, so the firmware never reads back its own request.
- **Isolation:** the ADM2587E carries data and power across the barrier. No copper crosses the 7.2 mm strip except inside that chip.
- **Bus protection:** 10 ohm series resistors and an SM712 clamp.

## Not verified

- No board has been made, so none of the circuit has run.
- The display's connector pinout and that IO35 / IO22 are usable on your unit.
- Behaviour at the bit timing limit: the isolator's driver can take up to 2.5 us to switch on.
- The ferrite beads FB1 and FB2 and the gap in the isolated ground plane around them follow Analog Devices' application note AN-1349 **as summarised by a web search**. The note itself could not be opened. Read it before relying on the board's radio emissions.
- Radio emissions in general. The isolator's internal converter is known to need care, and a 2-layer board has no stitching capacitance across the barrier.
- Surge and ESD survival, and temperature.

## Changing the design

The schematic and board are **generated**. `gen/design.py` holds the parts and nets, `gen/board_place.py` the positions. After editing, run:

```
gen/build.sh
```

It needs macOS with KiCad 10 in `/Applications` and Poppler (`pdftoppm`, `pdfunite`). It draws the schematic, runs the electrical rule check, places and routes the board, runs the design rule check, and exports everything. It stops if either check is not clean. `gen/route.py` is a small router written for this board.

**Edits made by hand in KiCad are overwritten by the next build.** Either change the scripts, or stop using them and treat the KiCad files as the source from then on.

After changing parts, recompute the placement corrections and recheck stock. In `gen/`, delete the `cache` folder, run `python3 parts_check.py` (it asks LCSC and EasyEDA and prints LCSC stock), then run `fpcheck.py` with KiCad's Python.
