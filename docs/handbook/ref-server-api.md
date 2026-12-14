# The server interface

For people who write their own server. The device uses only two addresses.

Every request carries `Authorization: Bearer <device key>` and `Content-Type: application/json`. The base address is what was entered during pairing.

## Hello

**`POST {url}/hello`** with `{"id":"REC-A1B2","fw":"0.1.0"}`.

- If the key is good, answer `200` with `{"time": 1764200000}`: the current Unix time in seconds. The device sets its clock from it.
- If not, answer `401` or `403`. The device then shows the "server said no" screen.

## Readings

**`POST {url}/readings`** with one reading, or a list of up to 40:

```json
{"id":"REC-A1B2","ts":1764200000,"v":229.8,"i":5.431,"p":1203.4,"e_wh":142600,"f":50.0,"pf":0.97,"fw":"0.1.0","rssi":-58}
```

| Field | Unit | Notes |
|---|---|---|
| `ts` | Unix seconds | when the reading was taken |
| `v`, `i`, `p` | V, A, W | voltage, current, active power |
| `e_wh` | Wh | the meter's total energy counter. Can be larger than 32 bits |
| `f`, `pf` | Hz, 0 to 1 | frequency, power factor |
| `rssi` | dBm | Wi-Fi signal. `0` for readings stored while offline |

## Rules your server must follow

1. Answer `2xx` only when the readings are safely stored. The device deletes them once you do.
2. Ignore a reading you already have (same `id` and `ts`). After a power cut or a lost answer the device can send a group again.
3. Answer `400`, `413` or `422` only for readings you will never accept. The device **drops** such a group, so that it cannot block the queue. For anything temporary answer `5xx`, or nothing, and the device will try again.
4. With `401` or `403` the device keeps all stored data and tries again. Fix the key and nothing is lost.

The test server checks the key, checks every reading (one bad reading rejects the whole group), stores each `id` and `ts` once, and limits a request to 256 KB.

## HTTPS

- The **release** firmware only talks to `https://` addresses, and only to servers whose certificate comes from a public authority (the firmware carries the Mozilla certificate list). **Certificates you made yourself are refused.**
- The test server can serve HTTPS with a certificate you made yourself (`npm run cert`, then `HTTPS=1 npm start`). That is for opening the **pairing page** from a phone over Wi-Fi, not for the device. See [the other ways to open the page](s5-pair.md#other-ways-to-open-the-page).
