# Step 3: Put the software on the screen

The software inside a device is called **firmware**. A new ESP32 board has none, so you load it once over a USB cable. This is called **flashing**.

## What you need

- The ESP32-3248S035 board.
- A USB cable that carries data.
- A computer with Chrome or Edge.

## Do this

### Choose how to load it

| Way | Choose it when |
|---|---|
| **A: with PlatformIO** (a free programming tool) | you want to practise with a pretend meter first. Best for your first build |
| **B: from the web page** | your meter is already wired, and you do not want to install programming tools |

The web page installs only the software for a **real** meter. Until a meter is connected, the screen shows **Meter not responding**. That is normal. You can still do steps 4 and 5.

> Neither way has been tried on a real board yet. If the web page fails, use way A and note what the page said.

### Way A: with PlatformIO, using a pretend meter

1. Download the [project files](https://github.com/dviviantoro/rec-device-lite/archive/refs/heads/main.zip).
2. Unzip the download. You get a folder called `rec-device-lite-main`.
3. Install [Visual Studio Code](https://code.visualstudio.com/), a free text editor.
4. In Visual Studio Code, open **Extensions**.
5. Search for `PlatformIO IDE` and install it. Restart when it asks.
6. Choose **File**, **Open Folder**, and pick the `rec-device-lite-main` folder.
7. Connect the board to the computer with the USB cable.
8. Open the PlatformIO terminal (a window where you type commands): click the PlatformIO icon, then **PlatformIO Core CLI**.
9. Type this and press Enter:

```bash
pio run -e sim -t upload
```

The first time, it downloads many tools and takes several minutes. Step 7 replaces the pretend meter with your real one.

To watch what the screen's software reports, type:

```bash
pio device monitor
```

This is the **serial log**. It runs at 115200 baud. Press Ctrl+C to stop it.

### Way B: from the web page

1. On the computer, open <https://dviviantoro.github.io/rec-device-lite/pair/> in Chrome or Edge.
2. Open **Fresh ESP32? Install the firmware from this page**.
3. Connect the board with the USB cable.
4. Press **Install firmware** and pick the board's serial port in the list.
5. In the window that opens, choose **Install REC energy monitor**.
6. Tick **Erase device**, then press **Next**. For a new board this is right: it wipes everything on it, saved settings too. The page text says that everything is erased, but that only happens when this box is ticked.
7. Press **Install** and wait until it finishes. The board restarts.

Chrome on Android, Safari and Firefox cannot do this.

### The three kinds of software

| Command | Meter | Server addresses starting with `http://` |
|---|---|---|
| `pio run -t upload` | real | allowed |
| `pio run -e sim -t upload` | pretend, about 1200 W | allowed |
| `pio run -e release -t upload` | real | refused: only `https://` |

The first kind is called `esp32-3248s035`, and the web page installs it. Use `release` for a device in real use, together with a server that has a public certificate.

To wipe a board completely, run this and then load the software again:

```bash
pio run -t erase
```

There is no update over Wi-Fi. To update a device, load it again over USB. Its settings stay unless you erase the board (`pio run -t erase`, or **Erase device** ticked on the web page).

## You should see

The screen shows a QR code, a name like `REC-A1B2` and a 6-digit **pairing code**. The light on the board blinks blue. At the bottom, tap **ID** or **EN** to choose the screen's language. Do not tap **Continue offline**: it leaves the pairing screen. If you did, switch the board off and on.

<img src="../screens/en-p1-pair.png" width="200" alt="Pairing screen with QR code and 6-digit code">

The serial log shows lines like these near the start:

```output
REC energy monitor 0.1.0
[prov] BLE started, name REC-A1B2, pop 482913, free heap ...
```

## If you don't

| Problem | What to do |
|---|---|
| No serial port appears | Use a cable that carries data. Install the driver for the board's USB chip |
| It cannot connect | Hold the **BOOT** button on the board while it connects |
| The build stops with exit code 137 | Your computer ran out of memory. Close other programs and try again |
| The screen stays white or shows garbage | See [Fix problems](use-problems.md#display) |
| The colours are wrong | See [Fix problems](use-problems.md#display) |

## Next

[Step 4: Start the server](s4-server.md).
