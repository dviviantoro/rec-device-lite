# Step 8: Mount it and do a final check

You can print a box or buy one. There is a [printable design](../../hardware/enclosure/README.md) for the interface board and screen. **It has not been printed yet.** These rules hold for any box.

> **Mains electricity can kill.** Path B: Put the PZEM and its mains terminals in an insulated box, with a fuse, so nobody can touch a live part. Work on it only with the mains off.

## What you need

- A box big enough for the screen board, with an opening for the screen.
- Path A: room for the interface board too, with four M3 screws and four spacers for it.
- Path B: a second insulated box, or a closed space, for the PZEM and its mains terminals, a fuse in a holder, and a phone charger for the screen.
- A screwdriver.

The interface board measures 96 x 64 mm. Its four holes are 4 mm in from each corner. The [3D model](../../hardware/rec-modbus/rec-modbus.step) helps you check the fit before you buy a box.

There is also a [modular carrier board](../../hardware/rec-modular/README.md) built from ready-made modules, with its own printable box. It takes 220 V directly and has never been built: read its page first.

## Do this

### Put it in the box

1. Switch everything off.
2. Path A: fix the interface board with the four screws. Use spacers, so that nothing on the underside touches metal.
3. Fix the screen board so the screen can be seen and touched.
4. Keep mains wires away from the low-voltage wires.
5. Hold each cable where it enters the box, so it cannot be pulled out of a screw terminal.
6. Tighten every screw terminal, then pull gently on each wire.

### Final check

Switch on and go through this list:

1. The light on the screen board is green.
2. The **Live** screen shows the **Server** mark as good.
3. The server dashboard shows the device as online, with a reading a few seconds old.
4. **Settings**, then **Device info**, shows 0 readings waiting.
5. Voltage, current, power and energy agree with the meter.
6. Stop the server for a few minutes. The light turns amber and the waiting count rises.
7. Start the server again. The light turns green and the count falls back to 0.

See [When the network is down](use-offline.md) for what happens in points 6 and 7.

## You should see

- All seven points pass.

## If you don't

| Problem | Where to look |
|---|---|
| The screen or light stays off | path A: the 5 V and GND wires, and the 24 V supply. Path B: the charger and its cable |
| Server or dashboard problems | [Fix problems](use-problems.md#wi-fi-and-server) |
| Meter problems | [Step 7](s7-connect-meter.md#if-you-dont) |

## Next

You have built it. Read [Daily use](use-daily.md) to look after it.
