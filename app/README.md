# REC pairing web app

A web page that sets up a REC device over **Bluetooth LE**, the way a Bardi-style smart-home app does. It sends the Wi-Fi network, the server address and device key, the site name, the admin PIN and the meter choice to the device, and shows the device's own progress while it joins the Wi-Fi and checks the key.

It is a plain TypeScript page (Vite, no framework). The Bluetooth part uses **Web Bluetooth**, so there is nothing to install on the phone, only a browser.

| Screen | | | |
|---|---|---|---|
| ![](../docs/screens/app-1-connect.png) | ![](../docs/screens/app-2-wifi.png) | ![](../docs/screens/app-3-meter.png) | ![](../docs/screens/app-4-online.png) |

These screenshots come from headless Chromium running the page against the **simulated device** (see below), not from a real device.

## Which browsers work

| Browser | Works |
|---|---|
| Chrome on Android | yes |
| Chrome or Edge on Windows, macOS, Linux, ChromeOS | yes (needs a Bluetooth adapter) |
| Safari, any browser on iPhone/iPad, Firefox | **no**, they do not have Web Bluetooth |

Web Bluetooth also needs a **secure page**: `https://`, or `http://localhost`. That decides how you open the page. See the next section.

## Run it

Build the page once, then let the test server serve it:

```sh
cd app
npm install
npm run build

cd ../server
npm start            # serves the page at /app/ and the dashboard at /
```

Then open the page in one of these ways.

### A. On the computer that runs the server (simplest)

Open <http://localhost:8787/app/> in Chrome. `localhost` counts as secure. This is the quickest way to test the flow with a real device if your computer has Bluetooth.

### B. On an Android phone over USB (`adb reverse`)

1. Turn on USB debugging on the phone and connect it.
2. Run `adb reverse tcp:8787 tcp:8787`.
3. Open <http://localhost:8787/app/> in Chrome **on the phone**. To the phone, `localhost` is now your computer, so the page counts as secure.

The page suggests the server address from `/api/info` (your computer's LAN address, for example `http://192.168.1.20:8787/v1`). That is the address the **device** must use, so keep it and do not change it to `localhost`.

### C. On an Android phone over Wi-Fi, with HTTPS

```sh
cd server
npm run cert             # self-signed certificate that includes your LAN address
HTTPS=1 npm start
```

Open `https://<computer-ip>:8787/app/` on the phone, tap *Advanced* and *Proceed* on Chrome's certificate warning. This certificate is only for the page. The device must still send its readings to a plain `http://` address, so run a second server without `HTTPS=1` on another port, and give the device that address.

I have not tried this on a phone. If Chrome still hides Bluetooth on the page after you accepted the warning, use option B or D.

### D. Host the built page on any HTTPS static host

The page only needs to be delivered securely. It does not send anything to the host, and the readings go from the device to your server. `npm run build` writes `app/dist/`, which can be uploaded to GitHub Pages, Netlify or similar. Paths are relative, so it works under a sub-path. This repository includes a workflow (`.github/workflows/pages.yml`) that builds the firmware, tests and builds the page, and publishes the whole site (home page, pairing page, handbook) to GitHub Pages on every push that changes `app/`, `src/`, `data/`, `docs/`, `site/` or `platformio.ini`. Turn it on once under *Settings, Pages, Source: GitHub Actions*. The site is then at `https://dviviantoro.github.io/rec-device-lite/`, with the pairing page at `/pair/` and the handbook at `/handbook/`. Pages on a private repository needs a paid GitHub plan.

### E. Chrome flag (for a quick test on a trusted network)

In Chrome on the phone open `chrome://flags/#unsafely-treat-insecure-origin-as-secure`, add `http://<computer-ip>:8787`, enable it and restart Chrome. It weakens the browser's protection, so undo it afterwards.

## Flashing a fresh ESP32 from the page

The first screen has a card **Fresh ESP32? Install the firmware from this page**. It uses ESP Web Tools (esptool-js over **Web Serial**) to write the bootloader, partition table and firmware to a board connected by USB, erasing everything first.

- It needs **Chrome or Edge on a computer**. Chrome on Android, Safari and Firefox have no Web Serial. Flash from a computer, then pair from the phone.
- It needs a USB cable that carries data. If it cannot connect, hold the BOOT button while it tries.
- The firmware files are published with the page: the GitHub workflow builds the default environment (`esp32-3248s035`, `http://` server addresses allowed), and `scripts/collect-firmware.mjs` writes `firmware/manifest.json` with the offsets of the `huge_app` layout (`0x1000` bootloader, `0x8000` partitions, `0xe000` boot_app0, `0x10000` firmware).
- A local `npm run build` has no firmware, so the card says so. To add it: `pio run` in the repo root, then `node scripts/collect-firmware.mjs ../.pio/build/esp32-3248s035 ~/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin`, then build again. `public/firmware/` is not committed.
- The `release` build (https-only) is not offered. Flash it with `pio run -e release -t upload`.

Not verified: the browser flash itself has never been run on a board (no board and no serial port were available). The checks cover the manifest, the offsets against the board's partition table, that the four files are served, and that the install button appears.

## Using it

1. Turn the device on in **pairing mode** (a fresh device, or *Re-pair device* in its Settings). It shows a QR code and a 6-digit pairing code.
2. Tap **Find my device**. Chrome lists nearby devices named `REC-XXXX`. Pick yours. Type the 6-digit code first, because the page uses it to secure the link. If you paste the text the QR code contains, the page reads the code from it.
3. **Wi-Fi:** the device scans and lists networks. Pick one and enter the password. Only 2.4 GHz networks work.
4. **Server:** address, device key and site name. Optional: admin PIN, display language, power limit, upload interval, time zone.
5. **Meter:** the list comes from the device, so it always matches the firmware. For an industrial meter set the Modbus address, baud rate and serial format to match the meter.
6. **Send:** the device joins Wi-Fi, gets an IP address, reaches the server and checks the key. Each step is ticked as the device reports it. If something fails the page says which step, and offers to change the Wi-Fi or server settings, or to try again.
7. **Save and finish:** the device saves, turns Bluetooth off and restarts into monitoring mode.

## No device? Use the simulated one

On the first screen open *No device at hand? Try a simulated one*. It runs the same Bluetooth security handshake and the same commands against a fake device inside the page. Use the code `123456`. Pick a scenario to see the error screens: wrong Wi-Fi password, server rejects the key, network not found.

The simulated device uses the same crypto libraries as the page, so it proves the screens and the flow. It does **not** prove that the page works with the real firmware. That is what the next section is for.

## What has been verified, and what has not

Done and repeatable:

- `npm test` (21 tests): the page's **security 1 handshake and encryption against a device written with Node's own crypto (OpenSSL)**, which is not the library the page uses. It covers messages of odd lengths, so the shared keystream stays in step, unicode, a 400-byte request, a wrong code, no code, a lost reply, and calls issued at the same time. It also runs the whole pairing flow and failure cases against the simulated device, and checks the settings against the firmware's own limits.
- `node e2e/pairing.e2e.mjs` (needs `npm i -D playwright` and `npx playwright install chromium`): drives the real page in headless Chromium on a phone-size screen through the happy path, input checks, both failure scenarios with retry, and a wrong pairing code. 33 checks, no console errors.

**Not done:** the page has never talked to a real device, and Web Bluetooth itself (the chooser, connect, long writes) has never run, because no browser with Bluetooth and no hardware was available. The handshake follows Espressif's documented protocomm security 1 and the firmware uses Espressif's own implementation, so the first real test is expected to reveal small things, not design problems. If the pairing code is accepted by the device but the screen says it is wrong, or the other way round, the likely cause is in `src/protocomm/sec1.ts`.

## Troubleshooting

| Symptom | Try |
|---|---|
| "This browser has no Web Bluetooth" | Use Chrome or Edge. Not Safari, Firefox or iPhone. |
| "Web Bluetooth only works on https:// pages or on localhost" | Open the page one of the ways above (A to E). |
| The chooser shows no device | The device must be in pairing mode (QR code on screen). On Android also turn Bluetooth and Location on, and allow Chrome to find nearby devices. |
| "The pairing code is wrong" | The code changes every 5 minutes and at every restart. Read it again from the device screen. |
| "no \"rec-cfg\" endpoint" | The device is not in pairing mode, or runs different firmware. |
| "connection lost" | The link dropped, or a reply was lost. The encrypted session cannot continue after that, so pair again from the start. |
| Pairing works but the device says "The server said no" | The device key is not in the server's `REC_KEYS`. |
| Pairing works but the server is not reachable | The device and the server must be on the same network, the address must be the computer's LAN address (not `localhost`), and the computer's firewall must allow the port. |

## Layout

```
src/protocomm/pb.ts        protobuf bits for the session messages
src/protocomm/ctr.ts       AES-256-CTR with one running keystream (shared by both directions)
src/protocomm/sec1.ts      the security 1 handshake: X25519, XOR with SHA-256(code), verify
src/protocomm/webble.ts    Web Bluetooth transport, endpoints found by their 0x2901 descriptor
src/rec/client.ts          rec-cfg commands, one at a time, session ends on a failed exchange
src/rec/validate.ts        the firmware's size and range limits, checked before sending
src/rec/meters.ts          meter list used by the simulated device only
src/mock/mockDevice.ts     the simulated device
src/ui/                    the page (no framework, text is never inserted as HTML)
test/                      vitest tests
e2e/                       browser test (optional)
```

The protocol itself is specified in the main README under *Pairing protocol*.
