# 3D-printed wall cases

One case for each board. Both show the screen on the front, hold the board behind it, take cables in through glands at the bottom, and screw to the wall by four ears.

> **Neither case has been printed.** The checks here are on the computer model: parts are solid, printable and do not collide with the electronics as modelled. Several display and module sizes are estimates, listed [below](#measure-before-you-print). Print the lid first and try your display in it.

| Case for | [rev A interface board](../rec-modbus/README.md) (24 V) | [modular carrier](../rec-modular/README.md) (220 V) |
|---|---|---|
| | ![](img/rec-modbus-closed.png) | ![](img/rec-modular-closed.png) |
| | ![](img/rec-modbus-exploded.png) | ![](img/rec-modular-exploded.png) |
| Size without ears | 91 x 143 x 42 mm | 119 x 189 x 57 mm |
| Printed parts | `rec-modbus-rear-box`, `rec-modbus-front-lid` | `rec-modular-rear-box`, `rec-modular-front-lid`, `rec-modular-mains-cover` |
| Cable glands | 2 x PG7 (supply, meter) | 1 x PG9 (mains), 2 x PG7 (current sensor, RS-485) |
| Assembled model | [step/rec-modbus.step](step/rec-modbus.step) | [step/rec-modular.step](step/rec-modular.step) |

The print files are in [stl/](stl/), already turned the way they print.

## Printing

| | |
|---|---|
| Material | 24 V case: PETG. **Mains case: a flame-retardant filament rated V-0** (ABS-FR or PC-FR). Never PLA: it softens with heat |
| Layers and walls | 0.2 mm layers, 4 walls, 30 % infill |
| Supports | none. The mains cover has one 35 mm bridge |
| Bed | 220 x 220 mm is enough |

## Other parts

| Item | 24 V case | Mains case |
|---|---|---|
| Brass heat-set inserts, M3 x 4 mm, about 4.6 mm outside | 12 | 15 |
| M3 x 8 screws (lid) | 4 | 4 |
| M3 x 6 screws (display, board, cover) | 8 | 11 |
| M3 x 12 **nylon** screws and nuts, 6 mm nylon spacers (PZEM) | | 4 |
| Wall screws and plugs | 4 | 4 |

PG9 takes a cable of 4 to 8 mm. For mains, 2 x 0.75 mm² round flexible cable (NYMHY) fits. For a thicker cable, change the hole in `case_modular.py`.

## Assembly

1. Press the inserts in with a soldering iron: in the four corners, on the bosses for the board and the display, and in the mains case on the two posts for the cover.
2. Screw the board into the rear box. Its leads underneath must be trimmed to 3 mm or less.
3. Screw the display onto the lid's four bosses, USB socket toward the bottom.
4. Fit the glands, pull the cables through, and connect them. Leave about 150 mm of slack in the wires to the display, so the lid can lie open.
5. Mains case: screw the orange mains cover onto its posts.
6. Close the lid with the four long screws.

There is no hole for USB. To load firmware, switch the power off, open the lid, take the display's 5 V wire off (modular board: the JP1 cap), and then plug in.

## The mains cover

![](img/rec-modular-cover.png)

It covers the mains parts from the front and sides, so a hand or a loose tool does not land on them while the lid is off. **It is open at the bottom, where the cables come in, so it is not touch-proof.** Unplug the mains before you open the case.

## Measure before you print

The display's outline and holes come from the maker's drawing. These do not, so check them on your unit and change them at the top of `common.py` or the case file:

| Name | Value used | What it is |
|---|---|---|
| `GLASS_T` | 4.5 mm | front of the glass to the front of the display's circuit board |
| `ACTIVE_DY` | 2.0 mm | how far the picture sits above the middle of the board |
| `BACK_DEPTH` | 7.9 mm | tallest part behind the display board |
| `LED_X`, `LED_Y` | -15.45, 47.25 mm | the light, from the middle of the board |
| `PZEM_HEIGHT` | 19 mm | height of the PZEM. Its outline is taken as 74 x 31 mm |

The depth and light values are from [ra3vld/esp32-cases](https://github.com/ra3vld/esp32-cases). The design also assumes that with the USB socket at the bottom the picture is the right way up. If yours is upside down, turn it round in the firmware instead of changing the case: the screen rotation in `src/display.cpp`, and the touch positions with it.

## Rebuilding

```bash
python3.11 -m venv .venv
.venv/bin/pip install -r requirements.txt
.venv/bin/python build.py modbus
.venv/bin/python build.py modular
```

Each run rebuilds one case from the board's own files, writes STL, STEP and pictures, and stops with an error if a part is not a single solid, the parts or the electronics overlap, a mesh is open, or a part is too big for the bed.
