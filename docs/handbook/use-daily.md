# Daily use

What you see once the device is built and paired, and how to look after it.

After pairing, the device shows the **Live** screen and sends a reading every 5 seconds, or at the interval you chose.

## The screens

<table><tr>
<td><img src="../screens/en-m1-live.png" width="170" alt="Live screen"><br><b>Live</b></td>
<td><img src="../screens/en-m2-trend-today.png" width="170" alt="Trend screen"><br><b>Trend</b></td>
<td><img src="../screens/en-m5-settings.png" width="170" alt="Settings screen"><br><b>Settings</b></td>
<td><img src="../screens/en-m6-info.png" width="170" alt="Device info screen"><br><b>Device info</b></td>
</tr></table>

| Screen | What it shows |
|---|---|
| **Live** | power, voltage, current, frequency, power factor, energy today and in total (kWh), a gauge up to your power limit, and marks for Wi-Fi and server. A banner appears for a meter fault and when offline |
| **Trend** | energy per hour today, energy per day for 7 days, and watts per minute for the last hour. It needs the correct time, which the device gets from the server or the internet |
| **Settings** | brightness, language (English or Indonesian), **Device info**, **Re-pair device** and **Reset energy counter** (PZEM only) |
| **Device info** | name, site, software version, chip ID, Wi-Fi and server state, meter name and speed, number of readings waiting, time since start, free memory |

The screen gets darker, to 15 %, after 60 seconds without a touch. Touch it to wake it.

## The admin PIN

If you set a PIN during pairing, the whole **Settings** tab asks for it. Three wrong tries lock the keypad for 60 seconds.

There is no factory PIN. A forgotten PIN cannot be recovered. The only way is to erase the device: run `pio run -t erase` and load the software again, or load it from the web page with **Erase device** ticked ([step 3](s3-load-software.md)). Then pair again. A plain upload keeps the PIN. On path A, take the 5 V wire out of J2 before you plug in the USB cable.

<img src="../screens/en-m8-pin.png" width="170" alt="PIN keypad">

## Reset the energy counter (PZEM only)

1. Open **Settings**.
2. Tap **Reset energy counter**.
3. Confirm.

This clears the PZEM's own counter. The **Trend** figures carry on and ignore the jump back to zero. Industrial meters are only read, so this row does not appear for them.

## Pair the device again

Use this to move the device to another network or server, or to change the meter.

1. Open **Settings**.
2. Tap **Re-pair device**.
3. Confirm.

The device erases the Wi-Fi name and password, the server address, the device key, the site name and the PIN. Then it restarts in pairing mode. The meter settings stay until the next pairing replaces them.

<img src="../screens/en-m7-repair.png" width="170" alt="Confirm re-pairing">

## The status light

| Colour | Meaning |
|---|---|
| Blue, slow blink | waiting for a phone |
| Blue, steady | phone connected |
| Amber, pulsing | joining Wi-Fi |
| Green | online and sending |
| Amber, steady | offline: readings are being stored |
| Red, steady | the meter has not answered for 5 seconds (a banner appears too) |
| Red, 3 flashes then steady | pairing error |

## A routine check

- The light is **green** and the **Server** mark on the Live screen is good.
- The dashboard shows the device as **online**, with a reading a few seconds old.
- **Device info** shows 0 readings waiting. A number that stays above zero means the server is not accepting them. See [When the network is down](use-offline.md).
- Now and then, compare the energy total with the meter itself.

## Moving, changing, retiring

| What happens | What to do |
|---|---|
| Another Wi-Fi or server | pair again |
| A new key | add it to the server's accepted keys, pair the device with it, then remove the old key |
| New software | load it again over USB ([step 3](s3-load-software.md)). The settings stay. There is no update over Wi-Fi |
| The device is no longer used | erase it (`pio run -t erase`, or load from the web page with **Erase device** ticked), so the Wi-Fi password and key are gone. They are stored unencrypted |

On path A, take the 5 V wire out of J2 before you plug in the USB cable.
