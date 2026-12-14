# Step 6: Check the new board

Only for path A. Do this before the board touches your screen or your meter.

> This board has not been built or tested before. These checks are how you find out whether yours works.

## What you need

- The new interface board.
- A bench power supply set to 24 V, with a current limit.
- A multimeter.
- Nothing else connected: no screen, no meter.

A **test point** (TP) is a small metal pad on the board with its name printed next to it. You touch it with a probe of the multimeter.

## Do this

### Look at the board first

1. Compare the board with the picture. Every chip and diode must point the same way as in the [assembly drawing](s2-order-board.md#check-the-direction-of-the-parts).
2. Look for blobs of solder that join two neighbouring legs.

<img src="../../hardware/rec-modbus/img/3d-top.png" width="520" alt="3D picture of the board seen from above">

### Switch it on

1. Set the supply to 24 V and the current limit to 200 mA. Keep its output off.
2. Connect the supply's plus to `+24V` on terminal J1.
3. Connect the supply's minus to `0V` on terminal J1.
4. Switch the output on.

### Measure

Set the multimeter to DC voltage, except where the table says otherwise. Put the black probe on the second point named.

| Check | Expected |
|---|---|
| Green **PWR** light | on, and the supply current well under the limit |
| TP `5V` to TP `GND` | 4.8 to 5.1 V |
| TP `3V3` to TP `GND` | 3.2 to 3.4 V |
| TP `VISO` to TP `ISOG` | about 3.3 V |

The last one is the separate supply for the meter side.

### Check that the two sides are separated

1. Switch the supply off.
2. Set the multimeter to resistance (Ω).
3. Measure between TP `GND` and TP `ISOG`.

The multimeter must show **open circuit** (often `OL` or `1`). That means no wire joins the screen side and the meter side.

### Check the bus

1. Slide the switch `SW1` to **ON**.
2. Switch the supply on.
3. Measure between TP `A` and TP `B`, black probe on `B`.

You should read about +0.4 V.

## You should see

- Every value in the table, no resistance between `GND` and `ISOG`, and about +0.4 V between `A` and `B`.

## If you don't

Switch the supply off. Do not connect the screen.

| Problem | What to check |
|---|---|
| The supply hits its current limit | a short circuit: parts pointing the wrong way, or solder joining two legs |
| The PWR light stays off | plus and minus on J1 are the right way round, and the output is on |
| A voltage is missing or wrong | the parts near that test point. Ask someone who knows electronics if you cannot find it |
| `GND` and `ISOG` are connected | solder or dirt across the gap on the board. The board must not be used like this |

## Next

[Step 7: Connect the meter](s7-connect-meter.md).
