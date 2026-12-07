# Troubleshooting

Find the part that is not working, then go down the table.

## Flashing

| Symptom | Try |
|---|---|
| No serial port appears | Use a USB cable that carries data. Install the driver for the board's USB-serial chip |
| The page cannot connect while flashing | Hold the **BOOT** button while it connects, then release |
| "Flashing needs Web Serial" | Use Chrome or Edge on a computer. Android, Safari and Firefox cannot flash |
| The firmware card says "no firmware files" | You opened a local build. Use the published page, or follow the app README to add the files |
| Build killed with exit code 137 | Out of memory while linking. Close other programs and run it again |
| Link error `iram0_0_seg overflowed` | Do not add `LV_ATTRIBUTE_FAST_MEM=IRAM_ATTR`. Bluetooth and Wi-Fi already use most of the IRAM |

## Display

| Symptom | Try |
|---|---|
| Screen stays white or garbled | In `platformio.ini` swap `-DST7796_DRIVER=1` for `-DILI9488_DRIVER=1` |
| Colours inverted, or red and blue swapped | Enable `-DTFT_INVERSION_ON=1` and/or `-DTFT_RGB_ORDER=TFT_BGR` (commented in `platformio.ini`) |
| Touch mirrored or rotated | Change `TOUCH_SWAP_XY`, `TOUCH_INVERT_X`, `TOUCH_INVERT_Y` in `src/display.cpp` |
| LED does nothing or the wrong colour | Check `LED_R/G/B` in `src/led.cpp` (they are active low) |

## Pairing

| Symptom | Try |
|---|---|
| "This browser has no Web Bluetooth" | Use Chrome or Edge. Not Safari, Firefox or any iPhone browser |
| "Web Bluetooth only works on https:// pages or on localhost" | Open the page one of the ways in [Pairing](13-pairing.md#opening-the-pairing-page) |
| Chrome's list shows no device | The device must show the QR code. On Android turn on Bluetooth and Location and allow Chrome to find nearby devices. Move closer |
| "The pairing code is wrong" | The code changes every 5 minutes and at every restart. Read the new one |
| `no "rec-cfg" endpoint` | The device is not in pairing mode, or runs other firmware |
| "connection lost" | Start again from the first step. A session cannot resume after a lost message |
| The pairing screen never appears | The device is already configured. Use Settings, Re-pair |
| Pairing works on the page but the device screen does not react | Report it with the serial log: this is the part that has never run on real hardware |

## Wi-Fi and server

| Symptom | Try |
|---|---|
| P5 "Couldn't join Wi-Fi" | Code 201 is "network not found". Anything else is shown as "wrong password, or the network is out of range" (202 when the router gave no reason). The ESP32 only joins 2.4 GHz |
| P6 "The server said no" with HTTP 401/403 | The device key is not accepted. Check the server's `REC_KEYS`, re-pair with the right key |
| P6 "The server said no" with no HTTP status | The device cannot reach the server. Use the computer's **LAN** address (not `localhost`), the same network, the right port, and allow the port in the firewall |
| "Plain http:// is not allowed in this build" | You flashed the `release` build. Use an `https://` address or flash the default build |
| Server refuses a certificate | The device only trusts certificates from public authorities. Self-signed ones are refused |
| Clock shows `--:--`, Trend empty | The device has no time yet. It gets it from the server's `hello` answer or from the internet once online |

## Meter

| Symptom | Try |
|---|---|
| "Meter not responding" (PZEM) | Check the wiring and the 5 V to 3.3 V divider, the `PZEM_RX`/`PZEM_TX` pins in `src/meter.cpp`, and that the PZEM has mains and 5 V. Use the `sim` build to confirm everything else works |
| "Meter not responding" (RS-485) | Check address, baud rate, parity and stop bits against the meter's own settings. Swap `A` and `B`. Check the adapter's logic voltage. Check the pins |
| Numbers are shown but wrong | Compare with the meter's display. Check the CT/VT ratio setting. This is the unverified part: [Meters](14-meters.md#how-trustworthy-is-each-profile) |
| The reset-energy row is missing | Only the PZEM has it |

## Offline and server data

| Symptom | Try |
|---|---|
| Queue number stays above zero when online | The server is refusing or not answering `readings`. Check its log. A `401`/`403` keeps everything, a `400` drops the batch |
| Duplicate points on the dashboard | The server is not ignoring a repeated `id`+`ts` |
| Readings with no time | They are held back, not sent. They wait for the clock |

## Pairing page

| Symptom | Try |
|---|---|
| Server address is empty on the hosted page | Type it. The suggestion only works when the page comes from the test server |
| "Find my device" is greyed out | The browser has no Web Bluetooth, or the page is not secure |

## Reading the serial log

`pio device monitor` (115200 baud) shows what the device is doing. Lines starting `[prov]` are pairing, `[net]` are Wi-Fi, server and the offline queue (for example `[net] hello -> 200`, `[net] clock set, ...`, `[net] server rejected ... dropped`). When reporting a problem, send the log from power-on.
