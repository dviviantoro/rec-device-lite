# The server

The device sends its readings to a server over HTTP or HTTPS. The repository includes a small **test server** for trials. For real use you can write your own, because the [device API](#the-device-api) is only two endpoints.

## The test server

It needs Node.js 20 or newer and has no other dependencies.

```bash
cd server
npm start
```

```
REC test server on http://localhost:8787   (dashboard: /, web app: /app/)
Device keys accepted: demo-key (default, set REC_KEYS to change)
  server URL for the device: http://192.168.1.20:8787/v1
```

- Use the printed **server URL** when you pair the device. It is your computer's address on the Wi-Fi network.
- The device key is `demo-key` unless you set `REC_KEYS` (comma separated, so you can give each device its own).
- Open <http://localhost:8787/> for the **dashboard**: one card per device with voltage, current, power, energy, frequency, power factor and a small power graph.
- Readings are also appended to `server/data/readings.ndjson` and reloaded at the next start.

| Setting | Default | Meaning |
|---|---|---|
| `PORT` | `8787` | listening port |
| `REC_KEYS` | `demo-key` | accepted device keys |
| `DATA_DIR` | `server/data` | where `readings.ndjson` goes |
| `HTTPS=1` | off | serve HTTPS (self-signed, for the pairing page only, see below) |

> It is a **test tool**: no accounts, the dashboard is open to anyone who can reach the port, and the default key is public. Do not put it on the internet.

To see it work without a device: `npm run sample` acts like a device and sends a reading every 5 s.

## The device API

Every request carries `Authorization: Bearer <device key>` and `Content-Type: application/json`. The base URL is whatever was entered during pairing.

**`POST {url}/hello`** with `{"id":"REC-A1B2","fw":"0.1.0"}`. Answer `200` with `{"time": 1764200000}` (the current Unix time, used to set the device clock) if the key is good, or `401`/`403` if not. The device shows the "server said no" screen on a refusal.

**`POST {url}/readings`** with one reading or an array of up to 40:

```json
{"id":"REC-A1B2","ts":1764200000,"v":229.8,"i":5.431,"p":1203.4,"e_wh":142600,"f":50.0,"pf":0.97,"fw":"0.1.0","rssi":-58}
```

| Field | Unit | Notes |
|---|---|---|
| `ts` | Unix seconds | when the reading was taken |
| `v`, `i`, `p` | V, A, W | voltage, current, active power |
| `e_wh` | Wh | the meter's cumulative energy counter. Can exceed 32 bits |
| `f`, `pf` | Hz, 0 to 1 | frequency, power factor |
| `rssi` | dBm | Wi-Fi signal, `0` for readings stored while offline |

Rules your own server must follow:

1. **Answer `2xx` only when the readings are safely stored.** The device deletes them once you do.
2. **Ignore a reading you already have** (same `id` and `ts`). After a power cut or a lost answer the device can send a batch again.
3. **Answer `400`, `413` or `422` only for readings you will never accept.** The device **drops** such a batch so it cannot block the queue. For anything temporary answer `5xx`, or nothing, and the device will try again.
4. A `401`/`403` keeps all stored data and retries: fix the key and nothing is lost.

The test server checks the key, validates every reading (a bad one rejects the whole batch), stores each `id`+`ts` once, and limits bodies to 256 KB.

## HTTPS

- The **release** firmware only talks to `https://` addresses, and only to servers whose certificate comes from a public authority (the firmware carries the Mozilla certificate list). **Self-signed certificates are refused.**
- The test server can serve HTTPS with a self-signed certificate (`npm run cert`, then `HTTPS=1 npm start`), but that is for opening the **pairing page** from a phone over Wi-Fi, not for the device. See [Pairing](13-pairing.md#opening-the-pairing-page).

Next: [Pair the device](13-pairing.md).
