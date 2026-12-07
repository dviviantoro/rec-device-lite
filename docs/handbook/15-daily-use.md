# Daily use

After pairing the device starts on the **Live** screen and sends a reading every 5 seconds (or the interval you chose).

## The screens

<table><tr>
<td><img src="../screens/en-m1-live.png" width="170" alt="M1 Live"><br><b>Live</b></td>
<td><img src="../screens/en-m2-trend-today.png" width="170" alt="M2 Trend"><br><b>Trend</b></td>
<td><img src="../screens/en-m5-settings.png" width="170" alt="M5 Settings"><br><b>Settings</b></td>
<td><img src="../screens/en-m6-info.png" width="170" alt="M6 Device info"><br><b>Device info</b></td>
</tr></table>

- **Live:** power, voltage, current, frequency, power factor, today's and total energy in kWh, and a gauge against the power limit you set. Status chips show Wi-Fi and server state. A banner appears for a meter fault and for offline mode.
- **Trend:** energy per hour for today, per day for the last 7 days, and watts per minute for the last hour. Needs a valid clock, which the device takes from the server's `hello` answer or from the internet.
- **Settings:** brightness, language (English or Indonesian), the device info screen, **Re-pair device**, and **Reset energy counter** (PZEM only).
- **Device info:** name, site, firmware version, chip ID, Wi-Fi and server state, meter name and speed, the number of readings waiting in the offline queue, uptime and free memory.

The screen dims to 15 % after 60 seconds without a touch. Touch it to wake it.

## The admin PIN

If you set a PIN during pairing, the **whole Settings tab** asks for it. Three wrong tries lock the keypad for 60 seconds. There is **no factory PIN** and no way to recover a forgotten one except erasing the device: re-flash it (see [Flash](11-flash.md)) and pair again.

<img src="../screens/en-m8-pin.png" width="170" alt="PIN keypad">

## Reset the energy counter (PZEM only)

Settings, then **Reset energy counter**, then confirm. This clears the PZEM's own counter. The Trend statistics carry on: they ignore the jump back to zero. Industrial meters are read only, so the row does not appear for them.

## Re-pair the device

Settings, **Re-pair device**, confirm. It erases the Wi-Fi network and password, the server address, the device key, the site name and the PIN, and restarts into pairing mode. The meter settings stay until the next pairing replaces them. Use it to move the device to another network or server, or to change the meter.

<img src="../screens/en-m7-repair.png" width="170" alt="Re-pair confirmation">

## Status LED

| Colour | Meaning |
|---|---|
| Blue, slow blink | waiting for a phone |
| Blue, solid | phone connected |
| Amber, pulsing | joining Wi-Fi |
| Green | online, uploading |
| Amber, solid | offline: readings are being stored |
| Red, solid | meter not responding for 5 seconds (the banner appears at the same time) |
| Red, 3 flashes then solid | pairing error |

## A routine check

- LED **green** and the *Server* chip on the Live screen ok: readings are reaching the server.
- On the server dashboard the card for the device shows **online** and the time since the last reading is a few seconds.
- *Device info* shows **0** readings in the queue. A number that stays above zero means the server is not accepting readings, see [Offline behaviour](16-offline.md).
- Now and then compare the energy counter with the meter itself.

## Moving, replacing, retiring

- **Moved to another Wi-Fi or server:** re-pair.
- **New key:** add it to the server's accepted keys, re-pair the device with it, then remove the old one.
- **Firmware update:** re-flash over USB ([Flash](11-flash.md)), then pair again. There is no over-the-air update.
- **Retiring a device:** erase it (`pio run -t erase` or flash from the page) so the Wi-Fi password and key are gone. They are stored unencrypted on the device.

Next: [Offline behaviour](16-offline.md).
