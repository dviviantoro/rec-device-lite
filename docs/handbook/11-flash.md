# Flash the firmware

A new board has no firmware. You can write it from the web page (a computer with Chrome or Edge) or with PlatformIO.

## Option A: from the web page

1. Open the pairing page: <https://dviviantoro.github.io/rec-device-lite/> (or your own copy, see [Release](26-release.md)).
2. Open **Fresh ESP32? Install the firmware from this page**.
3. Connect the board with the USB cable, press **Install firmware**, and pick the board's serial port in Chrome's list.
4. Confirm the erase. Everything on the board is wiped, including any saved settings.
5. Wait for the progress to finish. The device restarts and shows the pairing screen.

This needs **Chrome or Edge on a computer** (Web Serial). Chrome on Android, Safari and Firefox cannot flash.

If it cannot connect, hold the board's **BOOT** button while it tries, and check that the cable carries data. If no port appears at all, your computer may need the driver for the board's USB-serial chip.

The page installs the **default build** (`http://` server addresses allowed). The https-only build is not offered here: use Option B for it.

> Flashing from the page has not been tried on a real board. If it fails, use Option B and report what the page said.

## Option B: PlatformIO

Install [PlatformIO](https://platformio.org/) (VS Code extension or command line). In the project folder:

```bash
pio run -t upload            # build and flash over USB
pio device monitor           # serial log, 115200 baud
```

The first build downloads the platform and libraries and takes several minutes. Linking needs a lot of memory: if the build is killed (exit code 137), close other programs and run it again.

There are three environments:

| Environment | Command | Meter | `http://` server address |
|---|---|---|---|
| `esp32-3248s035` (default) | `pio run -t upload` | the real meter | allowed |
| `sim` | `pio run -e sim -t upload` | **simulated** (about 1.2 kW with noise) | allowed |
| `release` | `pio run -e release -t upload` | the real meter | **refused**, `https://` only |

Use `sim` on a bench with no meter. Use `release` for anything deployed, with an HTTPS server that has a public certificate.

To wipe a board completely (settings included): `pio run -t erase`, then flash again.

## Check that it worked

On the serial monitor you should see, near the start:

```
REC energy monitor 0.1.0
[prov] BLE started, name REC-A1B2, pop 482913, free heap ...
```

and the screen shows the pairing screen: a QR code, the device name `REC-XXXX` and a 6-digit pairing code. The LED blinks blue.

<img src="../screens/en-p1-pair.png" width="200" alt="Pairing screen">

If the screen stays white or garbled, or the colours are wrong, see [Troubleshooting](17-troubleshooting.md#display).

There is **no over-the-air update**. The flash holds one 3 MB program, because the image does not fit two update slots. To update a device, flash it again over USB. Flashing erases the settings, so pair it again afterwards.

Next: [Run the server](12-server.md).
