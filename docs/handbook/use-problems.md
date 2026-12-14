# Fix problems

Find the part that does not work, then go down its table. If a table does not help, read the [serial log](#reading-the-serial-log).

## Loading the software

On path A, take the 5 V wire out of J2 before you plug in the USB cable, both to load software and to read the serial log.

| Problem | What to do |
|---|---|
| No serial port appears | use a USB cable that carries data. Install the driver for the board's USB chip |
| The page cannot connect while loading | hold the **BOOT** button while it connects, then let go |
| "Flashing needs Web Serial" | use Chrome or Edge on a computer. Android, Safari and Firefox cannot |
| The firmware card says "no firmware files" | you opened a copy of the page built on your own computer. Use the published page, or follow the [web page notes](../../app/README.md) |
| The build stops with exit code 137 | the computer ran out of memory. Close other programs and try again |
| Build error `iram0_0_seg overflowed` | do not add `LV_ATTRIBUTE_FAST_MEM=IRAM_ATTR`. Bluetooth and Wi-Fi already use most of that memory |

## Display

| Problem | What to do |
|---|---|
| The screen stays white or shows garbage | in `platformio.ini`, change `-DST7796_DRIVER=1` to `-DILI9488_DRIVER=1` |
| Colours are inverted, or red and blue are swapped | switch on `-DTFT_INVERSION_ON=1` or `-DTFT_RGB_ORDER=TFT_BGR` (there are commented lines in `platformio.ini`) |
| Touch is mirrored or turned | change `TOUCH_SWAP_XY`, `TOUCH_INVERT_X` and `TOUCH_INVERT_Y` in `src/display.cpp` |
| The light does nothing or shows the wrong colour | check `LED_R`, `LED_G` and `LED_B` in `src/led.cpp`. The light is on when the pin is low |

After a change, load the software again ([step 3](s3-load-software.md)).

## Pairing

| Problem | What to do |
|---|---|
| "This browser has no Web Bluetooth" | use Chrome or Edge. Not Safari, Firefox or any browser on an iPhone |
| "Web Bluetooth only works on https:// pages or on localhost" | open the page in [one of these ways](s5-pair.md#other-ways-to-open-the-page) |
| Chrome's list shows no device | the screen must show the QR code. On Android turn on Bluetooth and Location and let Chrome find nearby devices. Move closer |
| "The pairing code is wrong" | the code changes every 5 minutes and at every restart. Read the new one |
| `no "rec-cfg" endpoint` | the device is not in pairing mode, or runs other software |
| "connection lost" | start again from the first step. A broken session cannot continue |
| The pairing screen never appears | the device is already set up. Use **Settings**, **Re-pair device** |
| Pairing works on the page but the screen does not react | report it with the serial log. This part has never run on real hardware |

## Wi-Fi and server

| Problem | What to do |
|---|---|
| "Couldn't join Wi-Fi" | code 201 means the network was not found. Any other code is shown as wrong password, or network out of range (202 when the router gave no reason). Only 2.4 GHz works |
| "The server said no" with HTTP 401 or 403 | the server does not accept the device key. Check the server's `REC_KEYS`, and pair again with the right key |
| "The server said no" without an HTTP number | the device cannot reach the server. Use the computer's address with numbers (not `localhost`), the same network, the right port, and open the port in the firewall |
| "Plain http:// is not allowed in this build" | you loaded the `release` software. Use an `https://` address, or load the standard software |
| The server's certificate is refused | the device only trusts certificates from public authorities, not ones you made yourself |
| The clock shows `--:--` and Trend is empty | the device does not know the time yet. It gets it from the server or the internet once online |

## Meter

| Problem | What to do |
|---|---|
| **Meter not responding** (PZEM) | check the wiring and the voltage divider, the `METER_RX` and `METER_TX` pins in `src/meter.cpp`, and that the PZEM has mains and 5 V. Load the `sim` software to check that everything else works, then load the real software again |
| **Meter not responding** (RS-485) | check address, baud rate, parity and stop bits against the meter. Swap `A` and `B`. Check the module's voltage level. Check the pins |
| Numbers are shown but wrong | compare with the meter's display. Check the CT or VT ratio setting (how the meter scales big currents and voltages). See [how far each meter can be trusted](ref-meters.md) |
| The reset row is missing | only the PZEM has it |

## Offline and server data

| Problem | What to do |
|---|---|
| The waiting number stays above 0 while online | the server refuses or does not answer. Check its log. With `401` or `403` everything is kept. With `400` that group is thrown away |
| The dashboard shows points twice | the server is not ignoring a repeated `id` and `ts` |
| Readings have no time | they are kept back until the device knows the time |

## Pairing page

| Problem | What to do |
|---|---|
| The server address is empty on the published page | type it. It is only filled in when the page comes from the test server |
| **Find my device** is grey | the browser has no Web Bluetooth, or the page is not secure |

## Reading the serial log

```bash
pio device monitor
```

It runs at 115200 baud and shows what the device is doing.

| Lines starting with | About |
|---|---|
| `[prov]` | pairing |
| `[net]` | Wi-Fi, server and stored readings, for example `[net] hello -> 200`, `[net] clock set, ...`, `[net] server rejected ... dropped` |
| `[meter]` | the meter |

When you report a problem, send the log from the moment the device was switched on.
