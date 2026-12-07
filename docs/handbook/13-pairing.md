# Pair the device

Pairing gives the device its Wi-Fi network and password, the server address and key, a site name, an optional admin PIN, the display language, and which meter it reads. It happens over **Bluetooth LE** from a web page, so you never type on the device.

## Opening the pairing page

Web Bluetooth only works on a **secure page** (`https://`, or `http://localhost`) in **Chrome or Edge**. Pick the way that suits you:

| Way | When | How |
|---|---|---|
| **Hosted page** (easiest) | You have the published GitHub Pages site | Open <https://dviviantoro.github.io/rec-device-lite/> in Chrome on the phone. The server address is not suggested there, so type it in |
| **Computer + test server** | Your computer has Bluetooth | `cd app && npm install && npm run build`, start the server (`cd ../server && npm start`), open <http://localhost:8787/app/> |
| **Android phone over USB** | Phone and computer, test server | Turn on USB debugging, run `adb reverse tcp:8787 tcp:8787`, open <http://localhost:8787/app/> in Chrome **on the phone**. The page suggests the computer's LAN address for the device |
| **Phone over Wi-Fi, HTTPS** | No cable | `npm run cert` and `HTTPS=1 npm start` in `server/`, open `https://<computer-ip>:8787/app/` and accept the certificate warning. Not tried on a phone |
| Chrome flag | Quick test on a trusted network | `chrome://flags/#unsafely-treat-insecure-origin-as-secure`, add the server's address. It lowers the browser's protection: undo it afterwards |

An iPhone cannot pair: no browser on iOS has Web Bluetooth. Use an Android phone or a computer.

## The steps

1. **Put the device in pairing mode.** A new or erased device is already there. For a configured one use Settings, **Re-pair device**. The screen shows a QR code and a 6-digit pairing code, and the LED blinks blue.

   <img src="../screens/en-p1-pair.png" width="190" alt="Device pairing screen">

2. **Connect.** On the page type the 6-digit code, then tap **Find my device** and pick `REC-XXXX` in Chrome's list. The code secures the link: without it the connection fails. (You can paste the text that the QR code contains instead, and the page reads the code from it.)

   <img src="../screens/app-1-connect.png" width="190" alt="Connect screen">

3. **Wi-Fi.** The device scans and lists networks. Tap yours and enter the password. Only 2.4 GHz networks work.

   <img src="../screens/app-2-wifi.png" width="190" alt="Wi-Fi screen">

4. **Server.** Enter the server address, the device key and an optional site name. Under *Admin PIN, limits and time zone* you can set a 6-digit PIN that protects the device's Settings, the power limit for the gauge (default 4400 W), the upload interval (default 5 s) and the time zone (taken from the phone).

5. **Meter.** Pick the meter from the list the device sends. For an industrial meter set its Modbus address, baud rate and serial format to match the meter's own settings. See [Meters](14-meters.md).

   <img src="../screens/app-3-meter.png" width="190" alt="Meter screen">

6. **Send.** The device joins the Wi-Fi, gets an address, reaches the server and checks the key. The page ticks each stage as the device reports it.

   <img src="../screens/app-4-online.png" width="190" alt="Progress, all stages ticked">

7. **Save and finish.** The device saves, turns Bluetooth off and restarts into monitoring mode.

While this happens the device screen follows along:

<table><tr>
<td><img src="../screens/en-p2-connected.png" width="150" alt="P2 phone connected"><br>Phone connected</td>
<td><img src="../screens/en-p3-joining.png" width="150" alt="P3 connecting"><br>Connecting</td>
<td><img src="../screens/en-p4-ready.png" width="150" alt="P4 connected"><br>You're connected</td>
</tr></table>

## If something goes wrong

| What you see | What it means | What to do |
|---|---|---|
| Page says the pairing code is wrong | The code changes every 5 minutes and at every restart | Read the new code from the device screen |
| **Couldn't join Wi-Fi** on the device and the page (`Wrong password`, `Network not found`) | Wrong password, network out of range, or a 5 GHz network | Tap *Change Wi-Fi settings* on the page and correct it |
| **The server said no** | The server answered but refused the key (`401`/`403`), or did not answer | If it refused: fix the key (the test server accepts `demo-key`). If it did not answer: check the address, that the server runs, that both are on the same network, and the firewall |
| Chrome's list shows no device | The device is not in pairing mode, or Bluetooth/Location is off on the phone | Check the QR code is on the device screen. On Android allow Chrome to find nearby devices |
| "connection lost" | The Bluetooth link dropped | The encrypted session cannot resume. Start again from step 2 |

<table><tr>
<td><img src="../screens/en-p5-wifi-fail.png" width="150" alt="P5 could not join Wi-Fi"><br>Couldn't join Wi-Fi</td>
<td><img src="../screens/en-p6-key-fail.png" width="150" alt="P6 server said no"><br>The server said no</td>
<td><img src="../screens/app-5-failure.png" width="150" alt="Failure shown in the page"><br>The same on the page</td>
</tr></table>

More in [Troubleshooting](17-troubleshooting.md).

## Trying it without a device

On the first screen of the page, **No device at hand? Try a simulated one** runs the whole flow against a fake device inside the page (use the code `123456`), including the failure screens. It proves the page and the flow, not that the page works with the real firmware.

## Changing settings later

There is no way to edit one setting on a configured device. To change the Wi-Fi, server, key, site name or meter, go to **Settings, Re-pair device** (it asks for the PIN if one is set), confirm, and pair again. Re-pairing erases the Wi-Fi network and password, the server address, the key, the site name and the PIN. To change only the language or brightness, use the device's Settings screen.

Next: [Meters](14-meters.md).
