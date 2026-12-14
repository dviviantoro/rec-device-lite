# Step 7: Connect the meter

Now you join the parts together. Switch everything off before you touch a wire.

> **Mains electricity can kill.** Do not open or touch the meter's mains terminals. An installed meter was wired by a qualified person: you only connect its low-voltage data wires.

> **Never power the display from USB and from J2 at the same time.** Before you plug in the USB cable, take the 5 V wire out of J2.

> The board keeps the screen side and the meter side apart. This protects the electronics from voltage differences and noise. It is not a mains safety barrier.

> The screen's connector pins have not been checked on a real board. Go by the names printed on your screen board, not by position or wire colour. Measure before you connect.

## What you need

- The screen, already paired ([step 5](s5-pair.md)).
- Path A: the checked interface board ([step 6](s6-check-board.md)), a 24 V supply, the meter, twisted-pair cable and four short wires.
- Path B: the PZEM sensor, two resistors (10 k and 20 k) and wires.
- A small screwdriver.

## Do this

### First, if you used the pretend meter

1. Connect the screen to the computer with USB, with nothing else connected to it.
2. Load the real software: `pio run -t upload`.
3. On the screen, open **Settings**, tap **Re-pair device** and pair again ([step 5](s5-pair.md)). This time choose your real meter, with its address, baud rate and serial format.
4. Unplug the USB cable from the screen before you wire anything.

### Path A: industrial meter

> **Mains electricity can kill.** The meter's data terminals, and your 24 V supply, may sit inside a panel with live parts. Switch the panel off before you open it, or ask a qualified electrician. A plug-in 24 V adapter avoids mains wiring.

<img src="img/wiring-board.svg" width="700" alt="Wiring between the 24 V supply, the interface board, the screen and the meter">

The screw terminals on the board:

| Terminal | Pin 1 | Pin 2 | Pin 3 |
|---|---|---|---|
| **J1** supply | +24 V | 0 V | |
| **J2** to the screen | 5V | GND | |
| **J3** to the screen | IO22 (screen sends) | IO35 (screen receives) | |
| **J4** to the meter | A (D+) | B (D-) | SG (signal ground) |

With the USB cable unplugged, join the screen with four short wires. **P1** and **P3** are the names of two connectors on the screen board.

| Interface board | Screen board |
|---|---|
| J2 `5V` | `VIN` on connector P1 (its pins: VIN, TX, RX, GND). Leave TX and RX free |
| J2 `GND` | `GND` |
| J3 `IO22` | `IO22` on connector P3 (its pins: GND, IO35, IO22, IO21) |
| J3 `IO35` | `IO35` on connector P3 |

Then the meter:

1. Connect the meter's `A` to J4 `A` and its `B` to J4 `B`. Use one twisted pair for the two.
2. If the meter has a signal ground (also called common), connect it to J4 `SG`.
3. Slide `SW1` to **ON** if the board is at one end of the cable. This adds a **termination** resistor that stops echoes on the wires. With one meter on a long cable, it is ON. In the middle of a chain of devices, leave it OFF.
4. Make sure the other end of the cable is terminated too.
5. Do not remove the resistors R13 and R14. The board needs them to send.
6. Unplug the USB cable from the screen. Then connect the 24 V supply to J1 and switch on. With a bench supply, set the current limit to 1 A.

Makers name `A` and `B` differently. If the meter does not answer, swap the two wires.

A ready-made RS-485 module instead of the board: its two data pins (often named `RXD` and `TXD`) go to `IO22` (screen sends) and `IO35` (screen receives). Check that the module uses 3.3 V logic.

### Path B: PZEM sensor

> **Mains electricity can kill.** The PZEM measures mains voltage, and its current sensor sits around the live wire. Wire the mains side with the power off, inside an enclosure, with a fuse, or ask a qualified electrician. Follow the PZEM's own manual. Do not do your first test on live mains: try the pretend meter first.

<img src="img/wiring-pzem.svg" width="700" alt="Wiring between the PZEM sensor and the screen, with two resistors on the PZEM TX wire">

| PZEM | Screen board |
|---|---|
| `5V` | `VIN` |
| `GND` | `GND` |
| `RX` | `IO22` |
| `TX` | `IO35`, through a voltage divider |

The PZEM sends 5 V signals, but the screen takes only 3.3 V. The **voltage divider** lowers them: 10 k from PZEM `TX` to `IO35`, and 20 k from `IO35` to `GND`. A ready-made level shifter does the same job.

Wire with the USB cable unplugged. Before you connect the PZEM's `5V`, plug the screen into a phone charger with a USB output and measure `VIN` against `GND`: it must be about 5 V. Unplug it again, connect the wire, and then power the screen from the charger.

### Compare the numbers with the meter

1. Look at the **Live** screen.
2. Compare voltage, current, power and the energy total with the meter's own display.
3. They must agree. If your meter shows values multiplied by a current transformer (CT) ratio, compare like with like.

The meter settings were chosen in [step 5](s5-pair.md). To change them, pair again.

<img src="../screens/en-m1-live.png" width="200" alt="The Live screen with numbers from the meter">

### If your screen board uses other pins

The software expects the screen to receive on IO35 and send on IO22. These are a best guess. To change them, edit `METER_RX` and `METER_TX` in `src/meter.cpp`, then load the software again ([step 3](s3-load-software.md)).

## You should see

- The Live screen shows the same numbers as the meter.
- The light on the screen board is green.
- Path A: the `TX` and `RX` lights on the interface board flicker about once a second.

## If you don't

After 3 seconds without an answer, the screen treats the meter as faulty and stops storing and sending readings. After 5 seconds it shows a banner and the light turns red. With the real software, it never shows made-up or old numbers.

<img src="../screens/en-m3-fault.png" width="200" alt="The meter fault banner">

| Problem | What to do |
|---|---|
| **Meter not responding** (path A) | check address, baud rate, parity and stop bits against the meter. Swap `A` and `B`. Check the four screen wires |
| **Meter not responding** (path B) | check the wiring and the divider, and that the PZEM has mains and 5 V |
| The numbers are wrong | compare with the meter's display. Check the CT ratio. See [how far each meter can be trusted](ref-meters.md) |
| The numbers drift around 1200 W and do not match the meter (path A: the `TX` and `RX` lights stay dark) | the screen still has the pretend-meter software: load the real software (`pio run -t upload`) and pair again |

To find out whether the fault is in the screen or the meter, load the pretend-meter software ([step 3](s3-load-software.md)). Afterwards load the real software again (`pio run -t upload`).

## Next

[Step 8: Mount it and do a final check](s8-mount.md).
