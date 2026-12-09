# Before you start

## What you need

| Item | Notes |
|---|---|
| **ESP32-3248S035 board** | ESP32-WROOM, 3.5" 320x480 ST7796 display, GT911 touch, RGB LED, 4 MB flash |
| **A meter** | Either a **PZEM-004T v3** wired to the board, or an existing **RS-485 Modbus meter** from the [supported list](14-meters.md) with an RS-485 adapter |
| **A USB cable that carries data** | For flashing and the serial log. Some cables only charge |
| **A computer** with Chrome or Edge | To flash from the web page, and to run the test server |
| **An Android phone** with Chrome | To pair. iPhones cannot: Safari has no Web Bluetooth |
| **A 2.4 GHz Wi-Fi network** | The ESP32 does not join 5 GHz networks |
| **A server** | The included [test server](12-server.md) for trials, or your own server that speaks the [device API](12-server.md#the-device-api) |

You can start with **no meter and no mains at all**: the `sim` firmware build fakes a meter that reads about 1.2 kW, so you can try flashing, pairing and the server first.

## Safety

> **Mains electricity can kill.** A PZEM-004T measures mains voltage and its current sensor sits in the live wire. Wire the mains side with the circuit off, inside an enclosure, with correct fusing, or have a qualified electrician do it. Do not do your first test on live mains.
>
> An existing industrial meter is already installed and wired by someone qualified. The RS-485 connection is a low-voltage data line, but it runs to a device that is connected to mains: do not open or touch the meter's mains terminals, and use an isolated RS-485 adapter.
>
> This project is not a certified measuring instrument. Do not use its numbers for billing.

## Wiring

**PZEM-004T v3 to the board** (the PZEM serial side is 5 V logic, the ESP32 is 3.3 V, so the PZEM `TX` line needs a divider or level shifter):

```
PZEM-004T v3            ESP32-3248S035
  5V   ───────────────  5V
  GND  ───────────────  GND
  TX   ──[divider]────  IO35 (RX)        10 k + 20 k divider, or a level shifter
  RX   ───────────────  IO22 (TX)
```

**RS-485 meter:** there are two ways.

- A ready-made **isolated, auto-direction** TTL-to-RS-485 module (no direction pin to drive) with 3.3 V logic. Its `RXD`/`TXD` go to the same IO35/IO22 pins, and `A`/`B` go to the meter's RS-485 terminals. Check the module's logic voltage first.
- The project's own [interface board](https://github.com/dviviantoro/rec-device-lite/tree/main/hardware/rec-modbus): 24 V DC in, powers the display, isolated RS-485 on screw terminals. Its wiring is in its README. **It is a design that has not been built or tested yet.**

> **The pins are unverified.** IO35 (RX) and IO22 (TX) are a best guess for this board. Check which header pins your unit really breaks out before wiring, and change `PZEM_RX` / `PZEM_TX` in `src/meter.cpp` if they differ. The display, touch and LED pins come from a sibling project that uses the same board and are also not re-checked.

## Network requirements

- The device and the server must be able to reach each other. For the test server that means the **same Wi-Fi network**, the computer's **LAN address** (not `localhost`), and a firewall that allows the server's port (8787).
- The device's default firmware accepts `http://` server addresses, which is what you want for trials. The `release` build only accepts `https://` addresses with a certificate from a public authority. A self-signed certificate is **refused**.

## What you will end up with

1. A flashed device that shows a **pairing screen** with a QR code and a 6-digit code.
2. A running server that shows the device's readings on a dashboard.
3. A device that has been given its Wi-Fi, server address, key, site name and meter settings, shows live numbers, and keeps working (and storing readings) when the network drops.

Next: [Flash the firmware](11-flash.md).
