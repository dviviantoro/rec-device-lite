# REC test server

A small Node.js server for testing the REC energy monitor end to end. It has **no dependencies** (Node 20 or newer).

It does three things:

1. Implements the device API from the main README: `POST /v1/hello` and `POST /v1/readings`.
2. Shows the readings on a dashboard at `/`.
3. Serves the pairing web app (built from `../app`) at `/app/`.

It is a test tool. It has no accounts, no HTTPS by default, and the dashboard is open to anyone who can reach the port. Do not put it on the internet.

## Run

```sh
cd server
npm start
```

```
REC test server on http://localhost:8787   (dashboard: /, web app: /app/)
Device keys accepted: demo-key (default, set REC_KEYS to change)
  server URL for the device: http://192.168.1.20:8787/v1
```

Type the printed **server URL** and the key into the pairing app. The default environment of the firmware accepts plain `http://`. The `release` environment does not, and neither accepts a self-signed certificate (the firmware only trusts the Mozilla certificate bundle).

| Variable | Default | Meaning |
|---|---|---|
| `PORT` | `8787` | listening port |
| `REC_KEYS` | `demo-key` | device keys accepted, comma separated. Each device is told one of them during pairing. |
| `DATA_DIR` | `server/data` | readings are appended to `readings.ndjson` here and reloaded at start |
| `APP_DIR` | `../app/dist` | where the built web app is |
| `HTTPS` | off | set `HTTPS=1` to serve HTTPS (see below) |

## Check it without a device

```sh
npm run sample          # acts like a device: hello, then a reading every 5 s
```

Open <http://localhost:8787/>. A card for `REC-TEST` appears. `npm run sample -- <url> <key> <id>` changes the target.

## What the API checks

- `Authorization: Bearer <key>` must match a key in `REC_KEYS`, otherwise `401`. The device shows its "key rejected" screen.
- A readings body is one object or an array of up to 200. Each needs `id` (letters, digits, `_ . -`, up to 32), an integer `ts`, and numeric `v i p e_wh f pf`. `fw` and `rssi` are optional.
- If **any** reading in a batch is invalid the whole batch gets `400` and nothing is stored, so the device keeps it and sends it again.
- A reading with a real `ts` is stored once per device. A batch the device resent because it missed our answer is not duplicated. Readings with `ts` 0 (clock not set yet) are always stored.
- `e_wh` is kept as sent. It can be larger than 32 bits.
- Bodies over 256 KB get `413`.

Other endpoints (no key needed, for the dashboard): `GET /api/devices`, `GET /api/readings?id=REC-A1B2&limit=120`, `GET /api/info` (the LAN addresses of this machine, used by the web app to suggest a server URL).

## HTTPS for the web app

Web Bluetooth only works on a secure page: `https://`, or `http://localhost`. If you open the web app from a phone through the computer's LAN address over plain `http://`, Chrome hides Bluetooth. The ways around it are listed in [../app/README.md](../app/README.md). One of them is to serve this server over HTTPS with a self-signed certificate:

```sh
npm run cert            # writes certs/server.key and certs/server.crt (needs openssl)
HTTPS=1 npm start
```

Then open `https://<computer-ip>:8787/app/` on the phone and accept Chrome's certificate warning. This certificate is only for the **web app**. The device still talks to the server over plain `http://` (use a second instance without `HTTPS=1` on another `PORT`, or the hosted web app option).

## Tests

```sh
npm test                # 11 tests, uses only Node's built-in test runner
```
