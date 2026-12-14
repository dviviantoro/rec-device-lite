# Step 2: Order the circuit board

Only for path A. If you chose the PZEM sensor, go to [step 3](s3-load-software.md).

The **interface board** sits between your meter and the screen. It takes 24 V from a power supply, gives the screen 5 V, and connects the meter's two wires safely. You order it ready assembled from **JLCPCB**, a factory that makes circuit boards and solders the parts on them.

<img src="../../hardware/rec-modbus/img/3d-angle.png" width="520" alt="3D picture of the interface board">

The 3D picture shows similar-looking screw terminals and a stand-in for the fuse.

> **The board has never been built or tested.** It passes the design checks of KiCad, the drawing program. That does not show that it works. Order only a few, and check each one in [step 6](s6-check-board.md) before you use it.

## What you need

- A computer with internet.
- A JLCPCB account and a way to pay.
- These three files from the [board folder](https://github.com/dviviantoro/rec-device-lite/tree/main/hardware/rec-modbus). Click each one to download it:

| File | What it is |
|---|---|
| [rec-modbus-gerbers.zip](https://github.com/dviviantoro/rec-device-lite/raw/main/hardware/rec-modbus/fab/rec-modbus-gerbers.zip) | **Gerber** files: the drawings the factory makes the board from |
| [rec-modbus-bom-jlcpcb.csv](https://github.com/dviviantoro/rec-device-lite/raw/main/hardware/rec-modbus/fab/rec-modbus-bom-jlcpcb.csv) | **BOM**: the list of parts |
| [rec-modbus-cpl-jlcpcb.csv](https://github.com/dviviantoro/rec-device-lite/raw/main/hardware/rec-modbus/fab/rec-modbus-cpl-jlcpcb.csv) | **CPL**: where each part goes and which way it points |

## Do this

### Upload the board

1. Open jlcpcb.com and sign in.
2. Upload `rec-modbus-gerbers.zip`. Do not unzip it.
3. Check the settings: 2 layers, 1.6 mm thick, 1 oz copper. The size is 96 x 64 mm.

The finest details are 0.25 mm tracks, 0.2 mm gaps and 0.3 mm holes.

### Add the parts

1. Turn on **PCB Assembly** (the factory solders the parts) for the top side.
2. Upload the BOM file and the CPL file.
3. Check that every part has been found and is in stock.

### Check the direction of the parts

Some parts only work one way round. Look at each of these in the factory's preview picture and compare with the drawing below.

| Parts | What to compare |
|---|---|
| C1, D2, D3, D4, D5, D6 | the side marked plus, or the stripe |
| U1, U2, U3, U4, D7 | pin 1, shown by a dot or notch |

<img src="../../hardware/rec-modbus/img/2d-assembly.png" width="620" alt="Assembly drawing with every part and its name">

### Check the stock and order

The part numbers were looked up on 9 December 2026. The part most likely to be out of stock is U4, the isolator (about 8 USD on that date).

J1 to J4 are screw terminals with legs that go through the board. Have the factory solder them. If you want to solder them yourself, delete their lines from both CSV files.

Order the smallest number of boards the factory offers.

While the boards are on their way, do steps 3, 4 and 5. They only need the screen, your computer and your phone.

## You should see

- An order that shows 2 layers, 96 x 64 mm and assembly on the top side.
- Every part matched, and every part in the preview pointing the right way.

## If you don't

| Problem | What to do |
|---|---|
| The site cannot read the Gerber file | Download it again with the link above. The download must be a `.zip` file, not a web page |
| A part is out of stock | Do not swap in another part unless you understand what it does. Ask someone who knows electronics, or wait |
| A part points the wrong way | Do not confirm the order. Ask JLCPCB support, or correct that part's rotation in the CPL file |

## Next

[Step 3: Put the software on the screen](s3-load-software.md).
