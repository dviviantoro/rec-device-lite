# REC modular carrier board (rev A)

A second way to build the hardware: a simple two-layer board that holds **ready-made modules you can buy in Indonesia** and a few through-hole parts, all solderable by hand. It runs from 220 V, powers the display, and reads either an industrial RS-485 Modbus meter or a PZEM-004T.

> **This board carries 220 V mains, and it can kill.** Nothing here has been built or tested, and it has no safety certification. Have a qualified person check it before it goes on a wall. Unplug the mains before you open the box.

![3D view of the board](img/3d-angle.png)

| | |
|---|---|
| Size | 100 x 150 mm, 2 layers, five M3 holes |
| Supply | 220 V AC into a Hi-Link HLK-5M05 module (5 V, 1 A), 1 A slow fuse, varistor |
| To the display | 5 V, GND, IO22, IO35 on screw terminals |
| Meter | RS-485 through a plug-in TTL to RS-485 module, or a PZEM-004T v3 on the board |
| Box | [printable case](../enclosure/README.md) with its own cover over the mains parts |
| Firmware | no change needed |

Compared with the [rev A interface board](../rec-modbus/README.md): that one takes 24 V, uses surface-mount chips that a factory places, and has isolation built in. This one you solder yourself, and isolation depends on the RS-485 module you choose.

## Files

| File | What it is |
|---|---|
| [bom-indonesia.csv](bom-indonesia.csv) | shopping list, with words to search on Tokopedia or Shopee |
| [schematic.pdf](schematic.pdf) | schematic ([PNG](img/schematic.png)) |
| [board-2d.pdf](board-2d.pdf) | top copper, bottom copper (both seen from the top) and assembly drawing |
| [fab/](fab/) | Gerbers and drill files, zipped, for any PCB maker |
| [rec-modular.step](rec-modular.step) | 3D model |
| `rec-modular.kicad_pro` | KiCad 10 project: open this |
| [gen/](gen/) | the scripts that generate all of the above |

![Top copper and silkscreen](img/2d-top.png)

## Buying the parts

Prices seen in December 2026 were about Rp40.000 to 58.000 for the HLK-5M05, Rp132.000 to 200.000 for a PZEM-004T and Rp7.000 to 25.000 for a TTL to RS-485 module. They change, so compare sellers.

Check these before you order:

- **RS-485 module.** It must switch direction **by itself** (often sold as "auto flow control") and work from 3.3 V. Most cheap ones are not isolated: the meter's signal ground is then joined to the display. For a long cable into an electrical panel, look for an isolated one.
- **HLK-5M05.** It is widely copied. Buy from a seller you trust.
- **Fuse holder.** The board expects two pins 22.5 mm apart. Holders differ, so compare with your part.
- **RS-485 module size and pin order.** These differ between sellers. The board has sockets and a free space with tie holes, so a module that does not match the sockets can be tied down and joined with short wires.

## Ordering the bare board

Upload [fab/rec-modular-gerbers.zip](fab/rec-modular-gerbers.zip) to a local PCB service or to JLCPCB: 2 layers, FR-4, 1.6 mm, 1 oz copper, with solder mask. The smallest tracks are 0.4 mm and the smallest gaps 0.25 mm. The file has eight slotted holes: tell a maker who asks that they are not plated.

## Assembly

1. Solder from the lowest parts to the tallest: resistors, ceramic capacitors, LED, headers and sockets, regulator, electrolytic capacitors, varistor, fuse holder, screw terminals, and the HLK-5M05 last. Watch the direction of C1, C4, D1 and U1.
2. **Trim every lead under the board to 3 mm or less.** The case leaves 5 mm.
3. Turn the screw terminals so that their wire openings face the board edge (J2: toward the PZEM).
4. Fit the PZEM on 6 mm **nylon** spacers with M3 x 12 **nylon** screws, its mains terminals at the end marked `220V END`. No metal there.
5. Plug in or tie down the RS-485 module.

## Wiring

| Connector | Pins, in the order printed on the board |
|---|---|
| **J1** mains in | `L`, `N` |
| **J2** mains to the PZEM | `L` (after the fuse), `N` |
| **J3** to the display | `5V`, `GND`, `IO22` (display transmits), `IO35` (display receives) |
| **J4** to the PZEM's small plug | `5V`, `RX`, `TX`, `GND` (the names printed on the PZEM) |
| **J5** to an RS-485 meter | `A`, `B`, `SG` (signal ground) |
| **M1** module, logic side | `3V3`, `SIG1`, `SIG2`, `GND` |
| **M2** module, bus side | `A`, `B`, `G` |

**To the display:** `5V` goes to `VIN` on connector P1, `GND` to `GND`, `IO22` and `IO35` to the same names on connector P3. Go by the names printed on your display board, not by pin position or wire colour.

**PZEM:** two short mains wires from J2 to its voltage terminals, its current sensor (CT) to its CT terminals, and its small plug to J4. The sensor clamps around **one** wire of the circuit you measure, never around both.

**RS-485 meter:** twisted pair for A and B. If the meter does not answer, swap them.

## Jumpers

| Jumper | Setting |
|---|---|
| **JP1** display 5 V | cap on: the board powers the display. **Take it off before you plug in USB** |
| **JP2** meter | cap on pins 1-2: RS-485 meter. Cap on 2-3: PZEM |
| **JP3** swap | caps on 1-2 and 3-4: `SIG1` takes the display's transmit line, `SIG2` feeds its receive line. Caps on 1-3 and 2-4: the other way round |
| **JP4** termination | cap on: 120 ohm across A and B. Use it when this board is at one end of the cable |

Module makers disagree about what `TXD` and `RXD` mean. Set JP3 from your module's documents, and if the meter does not answer, move both caps to the other position. R6 limits the current while the caps are wrong.

## First power-up

1. **No mains, fuse out.** With a multimeter, check for no connection from each J1 pin to TP3 (ground).
2. **Still no mains.** Feed 5 V from a bench supply into TP1 (+) and TP3 (-). The PWR LED lights and TP2 reads 3.2 to 3.4 V. Remove the supply.
3. **Mains, a qualified person only.** Put in the fuse, fit the mains cover, and plug into a socket protected by an ELCB. TP1 reads 4.8 to 5.2 V against TP3. The test points are outside the cover.
4. Unplug, wait a minute, then connect the display and the meter.

To load firmware: unplug the mains, open the box, take off JP1, then plug USB into the display.

## How it works

- **Mains:** J1, fuse F1, then varistor RV1 across the lines, the HLK-5M05 and J2. Everything at 220 V sits in one corner, with no ground copper near it. The closest mains copper to any other copper is over 16 mm (the rule set in the design is 8 mm), and live to neutral is at least 3.5 mm.
- **5 V** from the HLK-5M05 goes to the display through JP1 and to the PZEM's logic side.
- **3.3 V** from an LD1117V33 feeds the RS-485 module, so its signals are safe for the display.
- **PZEM signal:** the PZEM can send 5 V, so R1 (22 k) and R2 (39 k) divide it down before it reaches IO35.
- **R3** holds the receive line high when no module is fitted.

## Not verified

- No board has been made, so none of the circuit has run.
- Safety, surge, radio noise and temperature. Hi-Link suggests an extra capacitor and choke on the mains side for certification; this board has neither.
- How warm the HLK-5M05 and the regulator get inside a closed box.
- The sizes of the RS-485 module, the PZEM and the fuse holder you will receive.
- That IO35 and IO22 are free on your display board.

## Changing the design

The schematic and board are **generated**: `gen/design.py` holds the parts and nets, `gen/board_place.py` the positions. After editing, run `gen/build.sh` (macOS, KiCad 10 in `/Applications`, Poppler). It draws, checks, places, routes, checks again and exports, and stops on any error. Edits made by hand in KiCad are overwritten by the next build.
