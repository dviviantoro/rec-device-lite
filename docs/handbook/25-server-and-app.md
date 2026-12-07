# Server and pairing page

## Test server (`server/`)

Plain Node.js, no dependencies. It exists to try the device and to show the contract. Production servers are your own.

| File | Role |
|---|---|
| `src/server.mjs` | `createServer()`: routing, bearer-key check, body limit (256 KB), serves the dashboard and the pairing page |
| `src/validate.mjs` | checks every field of a reading. One bad reading rejects the whole batch with `400` |
| `src/store.mjs` | keeps the latest readings per device in memory, appends to `data/readings.ndjson`, ignores a repeated (`id`, `ts`) |
| `src/dashboard.mjs` | the HTML dashboard at `/` |
| `scripts/send-sample.mjs` | acts as a device (`npm run sample`) |
| `scripts/gen-cert.sh` | self-signed certificate for `HTTPS=1` (`npm run cert`) |
| `test/server.test.mjs` | 11 tests with `node --test` |

Routes: `POST /v1/hello`, `POST /v1/readings`, `GET /` (dashboard), `GET /api/devices`, `GET /api/readings?id=...`, `GET /api/info` (the server's LAN addresses, used by the pairing page to suggest a server URL), `GET /app/*` (the built pairing page).

Behaviour that matters to the device: a reading with `ts > 0` is stored once per (`id`, `ts`) and a repeat is **accepted and ignored**, so the device's resend after a restart is harmless. Readings with `ts` 0 are always stored. The store is not durable across a crash between the answer and the disk write: for a real server, write first, answer after.

## Pairing page (`app/`)

Vite + TypeScript, no framework. `@noble/curves` for X25519, the browser's WebCrypto for SHA-256 and AES, `esp-web-tools` for flashing.

```
app/src/
  protocomm/   pb.ts         minimal protobuf encode/decode
               ctr.ts        AES-256-CTR with a keystream that continues across messages
               sec1.ts       the security-1 handshake
               transport.ts  the Transport interface (send/receive on an endpoint)
               webble.ts     Transport over Web Bluetooth (finds endpoints by the 0x2901 descriptor)
  rec/         client.ts     RecClient: hello, scan, meters, set, commit, status, retry (one call at a time)
               types.ts      shared types
               validate.ts   limits that mirror the firmware
               meters.ts     fallback meter list for the simulated device
  mock/        mockDevice.ts a fake device that speaks the same protocol, with failure scenarios
  ui/          main.ts       the screens and flow
               flasher.ts    the install button (esp-web-tools)
               dom.ts, style.css
```

**The `Transport` interface is the seam.** `webble.ts` is the only code that needs a Bluetooth browser. Tests and the simulated device use a transport that talks straight to `mockDevice.ts`, which is how the whole flow is tested without a device. `mockDevice.ts` has four scenarios: `ok`, `wrong-wifi-password`, `key-rejected`, `wifi-not-found`.

Rules for changing it:

- A change to the wire protocol belongs to **both** sides: [pairing protocol](23-pairing-protocol.md).
- `validate.ts` copies the firmware's limits. Change them together.
- Never send a second request before the first answered: the shared keystream makes order matter. `RecClient` serializes calls, and a failed exchange ends the session.

Tests: `npm --prefix app test` (21 vitest tests: `sec1.interop` pairs the client with an OpenSSL-based device, `flow` runs the whole pairing against the mock, `firmware` checks the flash manifest). `node app/e2e/pairing.e2e.mjs` drives the built page in headless Chromium (33 checks) and needs Playwright installed locally (it is not a dependency of the project).

The flasher reads `firmware/manifest.json` next to the page. The workflow creates those files (bootloader at `0x1000`, partition table at `0x8000`, `boot_app0` at `0xe000`, firmware at `0x10000`) from the build: `app/scripts/collect-firmware.mjs`. A local `npm run build` has no firmware files, and the page says so.

Next: [Release](26-release.md).
