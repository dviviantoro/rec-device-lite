# Known gaps

What is **not** verified, what is a guess, and what is missing. Check this list before you trust the project for anything real, and shorten it as you test.

## Never run on real hardware

| Gap | What to do |
|---|---|
| **Every meter**, including the PZEM after its driver was rewritten as a profile | Wire one, compare the numbers with the meter's display. Start with the PZEM or an Eastron SDM |
| **RS-485 pins** IO35 (RX) and IO22 (TX) | Check which header pins your board breaks out. Change `PZEM_RX` / `PZEM_TX` in `src/meter.cpp` |
| **Bluetooth pairing** between the page and the real firmware | Pair once with the serial monitor open. The handshake is tested against an independent implementation of the protocol, not against the device |
| The firmware must **link `protocomm_ble`** | It does link. If a future Arduino core drops it, use the ESP-IDF component or NimBLE with the same GATT layout |
| **Flashing from the page** | Try it with a spare board. If it fails, flash with PlatformIO and note what the page said |
| **Web Bluetooth** in a real browser | Chrome on Android, or Chrome/Edge with a Bluetooth adapter. The headless test browser has no Bluetooth |
| **Touch orientation and LED pins** | Copied from the sibling project `washable-node` |
| **The offline queue on real SPIFFS** | Run the device offline for a few hours and watch `queued` and `storage_pct`. Wear after weeks of writes is unknown |
| **Upload of 21,000 queued readings** over a real network | Time it once |

## The interface board

The [RS-485 interface board](https://github.com/dviviantoro/rec-device-lite/tree/main/hardware/rec-modbus) passes KiCad's electrical and design rule checks and **has never been manufactured**. Before using one:

| Gap | What to do |
|---|---|
| The whole circuit | Order a few and follow the first power-up checks in its README |
| Placement rotations for assembly | Check every polarised part in JLCPCB's preview |
| Ferrite and ground plane layout around the isolator | Read Analog Devices AN-1349: it could not be opened while designing |
| Radio emissions, surge, ESD, temperature | Not tested |
| Speeds above 38400 baud | Not checked |

## Guesses inside the meter profiles

None of these has been checked on a meter. The decoder rejects implausible values, so a wrong guess should show as a **meter fault**, not as a wrong number. Compare with the display anyway.

| Meter | Guess |
|---|---|
| Lovato DMED330 | address rule (offset by one), default Modbus address and speed |
| Siemens 7KT PAC1600 | same table as the DMED: same guess |
| Siemens PAC3120/3200/4200 | the table's address offset (one off), 32-bit float word order, default serial settings |
| ABB B23/B24 | 32-bit word order |
| Carlo Gavazzi EM210 | frequency scale (the manual says "Hz") |
| Chint DTSU666 | scaling, and **CT/VT ratios are not applied**: values are as the meter reports them. Only the `0x2000` register map is covered |
| Schneider iEM3150 to iEM3355 | default speed and parity (set them on the meter), 32-bit word order |

**No profile:** Selec, Socomec, Schneider PM2100/PM5100, Carlo Gavazzi EM24. No official table could be reached. If you have the manual, [add one](24-add-a-meter.md).

Evidence and sources: [Power meter research](../power-meter-research.md).

## By design (not planned)

- **No over-the-air update.** One 3 MB application slot, because the image does not fit two. Update by USB.
- **One meter per device**, totals only: no per-phase screens, no tariffs, no cost display.
- **Read only** for industrial meters.
- **Portrait only.** English and Indonesian only.
- **iPhones cannot pair**: no browser on iOS has Web Bluetooth.
- **The device cannot edit one setting**: to change the server or Wi-Fi you pair again.

## Security limits

- **Wi-Fi password and device key are stored unencrypted** in NVS. Anyone with the device and a USB cable can read them. Flash encryption and NVS encryption are off.
- The pairing code protects the Bluetooth link, but anyone who can see the screen can read it. There is no physical confirmation button.
- The admin PIN protects the screen's Settings only. It does not stop someone with a USB cable.
- The test server has no accounts and a public default key. It is not for the internet.
- Self-signed server certificates are not accepted by the device.

## Behaviour to be aware of

- A power cut loses up to 10 readings in RAM (up to 2 minutes of them).
- Readings from an earlier boot that never got a clock are dropped when the device restarts again.
- After a restart the device can resend up to 255 readings, so the server must ignore repeats.
- A server that answers `400`, `413` or `422` to a batch loses that batch.

## How to close a gap

Test it, then change this chapter: move the line from here to the place where it says what was verified (the README status section and the first chapter), with the date and what you used. A gap that was found wrong should also get a test.
