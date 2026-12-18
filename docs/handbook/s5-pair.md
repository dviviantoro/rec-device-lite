# Step 5: Pair with your phone

**Pairing** means giving the screen its Wi-Fi password, server address, key and meter settings. You do it from a web page on your phone, over **Bluetooth**. You never type on the screen itself.

> Pairing has not been tried between the web page and a real board. Keep the serial log from step 3 open the first time.

## What you need

- The screen, showing the pairing screen.
- The server address and device key from [step 4](s4-server.md).
- Your Wi-Fi name and password.
- Your meter settings from [step 1](s1-parts.md).
- An Android phone with Chrome, Bluetooth on. A computer with Bluetooth and Chrome or Edge works too.

## Do this

### Open the pairing page

On the phone, open <https://dviviantoro.github.io/rec-device-lite/pair/> in Chrome.

### Connect to the screen

1. Read the 6-digit pairing code on the screen.
2. Type it into the page.
3. Tap **Find my device**.
4. Pick `REC-XXXX` in the list. `XXXX` is the name shown on your screen.

Instead of typing the code, you can paste the text the QR code contains into the same box.

> The screen says "Open the app, tap Add device, scan this code". The web page has no "Add device" button. Type the code and tap **Find my device** instead.

<img src="../screens/app-1-connect.png" width="200" alt="The connect screen of the pairing page">

### Choose the Wi-Fi

1. Tap **Scan for networks**.
2. Tap your network.
3. Type the password.

Only 2.4 GHz networks work.

<img src="../screens/app-2-wifi.png" width="200" alt="The Wi-Fi screen of the pairing page">

### Enter the server

1. Type the **server address** from step 4. The page does not fill it in for you.
2. Type the **device key**.
3. Type a site name if you like, for example the room.
4. Under **Display language**, choose English or Bahasa Indonesia. This sets the language of the screen.

Under **Admin PIN, limits and time zone** you can also set:

| Setting | Meaning | Standard value |
|---|---|---|
| Admin PIN | 6 digits that protect the screen's Settings | none |
| Power limit | the top of the power gauge | 4400 W |
| Upload every | how often a reading is sent | 5 seconds |
| Time zone | taken from your phone | your phone's |

### Choose the meter

1. Pick your meter from the list. The list comes from the screen itself.
2. Set the Modbus address, baud rate and serial format to match your meter.

With the pretend meter, pick any entry: the numbers are made up. You choose your real meter in [step 7](s7-connect-meter.md).

<img src="../screens/app-3-meter.png" width="200" alt="The meter screen of the pairing page">

### Send it

1. Tap **Send to the device**.
2. Wait while the page ticks each stage: Wi-Fi, address, server, key. The screen shows **You're connected**.
3. Tap **Save and finish** on the page.

The screen saves the settings, turns Bluetooth off and restarts. If you wait more than about 10 seconds, it does this by itself.

<img src="../screens/app-4-online.png" width="200" alt="All stages ticked">

While this happens, the screen follows along:

<table><tr>
<td><img src="../screens/en-p2-connected.png" width="150" alt="Screen: phone connected"><br>Phone connected</td>
<td><img src="../screens/en-p3-joining.png" width="150" alt="Screen: connecting"><br>Connecting</td>
<td><img src="../screens/en-p4-ready.png" width="150" alt="Screen: you are connected"><br><b>You're connected</b></td>
</tr></table>

### Other ways to open the page

Bluetooth in a web page works only on a secure page (`https://`, or `http://localhost`) in Chrome or Edge. An iPhone cannot do it.

| Way | When | How |
|---|---|---|
| The page on your computer | your computer has Bluetooth | build the page and start the server (commands below), open <http://localhost:8787/app/> |
| Android phone by USB cable | phone and computer together | turn on USB debugging, run `adb reverse tcp:8787 tcp:8787`, open <http://localhost:8787/app/> in Chrome on the phone |
| Phone over Wi-Fi with HTTPS | no cable. macOS or Linux only. Not tried on a phone | run `npm run cert` and `HTTPS=1 npm start` in `server`, open `https://<computer-ip>:8787/app/`, accept the warning |
| Chrome setting | a short test on a trusted network | set `chrome://flags/#unsafely-treat-insecure-origin-as-secure` to the server's address. It lowers the browser's protection: undo it afterwards |

To build the page on your computer and start the server:

```bash
cd app
npm install
npm run build
cd ../server
npm start
```

Here `<computer-ip>` is your computer's address, the numbers from step 4.

### Practise without the screen

On the first page, open **No device at hand? Try a simulated one** and use the code `123456`. It runs all the steps against a pretend device, failures too. It does not prove that your real screen works.

## You should see

- The page says **The device is set up**.
- The screen restarts and shows the **Live** screen. With the pretend meter it shows numbers.
- The dashboard on the computer shows a card for your device, marked online.

With way B and no meter connected yet, the screen shows **Meter not responding** instead. The dashboard card says "hello received, no readings yet" and turns quiet after half a minute. That is expected until [step 7](s7-connect-meter.md).

<img src="../screens/en-m1-live.png" width="200" alt="The Live screen">

## If you don't

| You see | What it means | What to do |
|---|---|---|
| The page says the pairing code is wrong | the code changes every 5 minutes and at every restart | read the new code on the screen |
| **Couldn't join Wi-Fi** | wrong password, network too far, or a 5 GHz network. The reason may say "Wrong password, or the network is out of range" or "Network not found" | tap **Change Wi-Fi settings** and correct it |
| **The server said no** | the server refused the key, or did not answer | check the key (`demo-key` for the test server), the address, that the server runs, that both are on the same network, and the firewall |
| Chrome's list shows no device | the screen is not in pairing mode, or Bluetooth or Location is off on the phone | check that the QR code is on the screen, and allow Chrome to find nearby devices |
| "connection lost" | the Bluetooth link dropped. After the last stage was ticked, it can mean that the screen has already saved by itself and restarted | if the screen shows **Live**, you are done. If not, start again from "Connect to the screen" |

<table><tr>
<td><img src="../screens/en-p5-wifi-fail.png" width="150" alt="Screen: could not join Wi-Fi"><br>Couldn't join Wi-Fi</td>
<td><img src="../screens/en-p6-key-fail.png" width="150" alt="Screen: server said no"><br>The server said no</td>
<td><img src="../screens/app-5-failure.png" width="150" alt="The page showing a failure"><br>The same on the page</td>
</tr></table>

To change a setting later, open **Settings**, then **Re-pair device** on the screen, and pair again. See [Daily use](use-daily.md).

## Next

Path A: [Step 6: Check the new board](s6-check-board.md).

Path B: [Step 7: Connect the meter](s7-connect-meter.md).
