# Server and web page

For people who change the test server or the pairing page.

## Test server (`server/`)

Plain Node.js with no extra libraries. It exists to try the device and to show what a server must do. A server for real use is your own.

| File | Job |
|---|---|
| `src/server.mjs` | `createServer()`: routing, key check, size limit (256 KB), serves the dashboard and the pairing page |
| `src/validate.mjs` | checks every field of a reading. One bad reading rejects the whole group with `400` |
| `src/store.mjs` | keeps the latest readings per device in memory, adds them to `data/readings.ndjson`, ignores a repeated (`id`, `ts`) |
| `src/dashboard.mjs` | the dashboard page at `/` |
| `scripts/send-sample.mjs` | pretends to be a device (`npm run sample`) |
| `scripts/gen-cert.sh` | makes your own certificate for `HTTPS=1` (`npm run cert`) |
| `test/server.test.mjs` | 11 tests with `node --test` |

Addresses it answers: `POST /v1/hello`, `POST /v1/readings`, `GET /` (dashboard), `GET /api/devices`, `GET /api/readings?id=...`, `GET /api/info` (the computer's network addresses, which the pairing page uses to suggest a server address), `GET /app/*` (the built pairing page).

A reading with `ts > 0` is stored once per (`id`, `ts`), and a repeat is **accepted and ignored**, so the device may safely send again after a restart. Readings with `ts` 0 are always stored.

> The test server can lose data if it stops between answering and writing to disk. A real server should write first and answer after.

## Pairing page (`app/`)

Vite and TypeScript, no framework. `@noble/curves` for X25519, the browser's WebCrypto for SHA-256 and AES, `esp-web-tools` for loading firmware.

```
app/src/
  protocomm/   pb.ts         small protobuf encoder and decoder
               ctr.ts        AES-256-CTR with a keystream that continues across messages
               sec1.ts       the security-1 handshake
               transport.ts  the Transport interface (send and receive on an endpoint)
               webble.ts     Transport over Web Bluetooth (finds endpoints by the 0x2901 descriptor)
  rec/         client.ts     RecClient: hello, scan, meters, set, commit, status, retry (one call at a time)
               types.ts      shared types
               validate.ts   limits copied from the firmware
               meters.ts     meter list for the pretend device
  mock/        mockDevice.ts a pretend device that speaks the same protocol, with failure cases
  ui/          main.ts       the screens and steps
               flasher.ts    the install button (esp-web-tools)
               dom.ts, style.css
```

**`Transport` is the seam.** `webble.ts` is the only code that needs a Bluetooth browser. Tests and the pretend device use a transport that talks straight to `mockDevice.ts`, so all the steps can be tested without a device. `mockDevice.ts` has four cases: `ok`, `wrong-wifi-password`, `key-rejected`, `wifi-not-found`.

Rules for changing it:

- A change to the messages belongs to **both** sides: see [the pairing protocol](how-pairing.md).
- `validate.ts` copies the firmware's limits. Change them together.
- Never send a second request before the first one is answered: the shared keystream makes order matter. `RecClient` sends one at a time, and a failed exchange ends the session.

Tests: `npm --prefix app test` (21 tests: `sec1.interop` pairs the page's code with an OpenSSL-based device, `flow` runs all the steps against the pretend device, `firmware` checks the flash file list). `node app/e2e/pairing.e2e.mjs` drives the built page in a browser without a window (33 checks). It needs Playwright installed on your computer.

The loader reads `firmware/manifest.json` next to the page. The automatic build makes those files from the firmware (bootloader at `0x1000`, partition table at `0x8000`, `boot_app0` at `0xe000`, firmware at `0x10000`) with `app/scripts/collect-firmware.mjs`. A page built on your own computer has no firmware files, and it says so.
