# Pairing protocol

The device uses Espressif's **protocomm** over BLE with **security 1** (`protocomm_security1`) and one custom endpoint named `rec-cfg`. The pairing page (`app/src/protocomm/`) implements the client side in TypeScript.

## Discovery

| | |
|---|---|
| Advertised name | `REC-XXXX` (last two MAC bytes in hex) |
| Service UUID | `e1c0ffee-5e1f-4b0a-9c3d-7a1b2c3d4e5f` |
| Endpoints | each has a GATT characteristic with a **User Description** descriptor (`0x2901`) holding its name: `prov-session`, `rec-cfg`, ... The client finds them by that name, not by UUID |
| QR code content | `{"ver":"v1","name":"REC-A1B2","pop":"482913","transport":"ble","svc":"e1c0ffee-..."}` |
| Pairing code ("pop") | 6 random digits, new at each start of setup mode and every 5 minutes (`PAIR_WINDOW_S`) |

## Security 1, as the page performs it

1. **Session request.** The client sends an X25519 public key to the endpoint `prov-session` in a protobuf `SessionData` (`sec_ver = 1`, a `Session_Command0` message).
2. **Session response.** The device answers with its public key and a 16-byte random value.
3. **Shared key.** `shared = X25519(client_private, device_public)`. If the pairing code is **not empty**, `shared = shared XOR SHA256(pop)`. (With an empty code Espressif does not mix anything in.)
4. **Verification.** The client sends `AES-256-CTR(shared, counter = device random)` applied to the device's public key, the device checks it and answers with the same applied to the client's public key. A wrong pairing code fails here.
5. **Encrypted traffic.** Every later payload on any endpoint is encrypted with AES-256-CTR using **one running keystream shared by both directions**: the counter never restarts and never goes back. A lost or repeated message breaks the session for good, which is why the page serializes every call and treats a failed exchange as the end of the session.

Details that are easy to get wrong (they were): protobuf field numbers `SessionData sec_ver = 2, sec1 = 11` and `Sec1Payload msg = 1, sc0 = 20, sr0 = 21, sc1 = 22, sr1 = 23`; the counter block starts as the device's 16 random bytes and increments as a big-endian 128-bit number; a block of keystream is partly used across messages.

## The `rec-cfg` endpoint

Requests and replies are JSON, encrypted by the session above. One request, one reply.

| `cmd` | Request fields | Reply |
|---|---|---|
| `hello` | `phone` (a label for the screen) | `{"ok":true,"name":"REC-A1B2","fw":"0.1.0","v":1}` |
| `scan` | | `{"ok":true}`, starts a Wi-Fi scan |
| `scan_result` | | `{"done":bool,"nets":[{"ssid","rssi","enc"}]}` (poll until `done`) |
| `meters` | | `{"meters":[{"key","name","addr","baud","par"}]}`: the profiles from `meter_profiles.cpp` with their defaults |
| `set` | `ssid psk key url site limit_w tz_s interval_s lang pin ts meter maddr mbaud mpar` | `{"ok":true}` or `{"ok":false,"err":"..."}`. Stages the configuration, **does not apply it** |
| `commit` | | `{"ok":true}`, starts joining Wi-Fi and checking the server |
| `status` | | `{"state","step","err","code","http","ip","rssi"}` for the page to poll |
| `retry` | | `{"ok":true}`, joins again with the staged config |

`state` is `idle`, `joining` (with `step` 0 to 3: Wi-Fi, address, server, key), `online` (step 4), `wifi_fail` (`code` is the Wi-Fi reason) or `key_fail` (`http` is the status the server returned, `0` if it did not answer).

`set` refuses, with an `err` text: missing SSID, key or URL; an unknown meter key; a meter address outside 1 to 248, a baud rate outside the standard list (1200 to 115200) or a parity code outside 0 to 3; a PIN that is not 6 digits. `ts` is the phone's clock in Unix seconds: if it is plausible the device sets its time from it, so the clock is right even before the server answers.

On `done` the device saves to NVS, turns Bluetooth off and restarts into RUN mode. The page therefore sees a lost connection right after `done`, which is expected.

## Server check during pairing

After Wi-Fi connects, the device runs the same `POST {url}/hello` the uploader uses. `401`/`403` becomes the "server said no" state with the HTTP code. No answer becomes the same state without a code.

## Changing the protocol

Keep both ends in step: `src/prov.cpp` and `app/src/rec/client.ts` plus `app/src/rec/validate.ts` (which mirrors the firmware limits). `app/test/sec1.interop.test.ts` and `app/test/flow.test.ts` will fail if they drift apart, but **neither runs against the real firmware**. The first real pairing is the real test.

Next: [Add a meter](24-add-a-meter.md).
