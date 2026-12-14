# The pairing protocol

For people who change how the page and the device talk. A **protocol** is the agreed order and shape of the messages.

The device uses Espressif's **protocomm** over Bluetooth Low Energy (BLE) with **security 1** (`protocomm_security1`) and one extra **endpoint** (a named mailbox) called `rec-cfg`. The pairing page (`app/src/protocomm/`) does the phone's side in TypeScript.

## Finding the device

| | |
|---|---|
| Name it announces | `REC-XXXX` (the last two bytes of its hardware address) |
| Service UUID | `e1c0ffee-5e1f-4b0a-9c3d-7a1b2c3d4e5f` |
| Endpoints | each has a GATT characteristic with a **User Description** descriptor (`0x2901`) holding its name: `prov-session`, `rec-cfg`, and so on. The page finds them by name, not by UUID |
| QR code text | `{"ver":"v1","name":"REC-A1B2","pop":"482913","transport":"ble","svc":"e1c0ffee-..."}` |
| Pairing code ("pop") | 6 random digits, new at each start of setup mode and every 5 minutes (`PAIR_WINDOW_S`) |

## Security 1, as the page does it

1. **Session request.** The page sends an X25519 public key to the endpoint `prov-session`, inside a protobuf `SessionData` (`sec_ver = 1`, a `Session_Command0` message).
2. **Session answer.** The device sends its public key and 16 random bytes.
3. **Shared key.** `shared = X25519(client_private, device_public)`. If the pairing code is **not empty**, `shared = shared XOR SHA256(pop)`. With an empty code Espressif mixes nothing in.
4. **Check.** The page sends `AES-256-CTR(shared, counter = device random)` applied to the device's public key. The device checks it and answers with the same applied to the page's public key. A wrong pairing code fails here.
5. **Encrypted messages.** Every later message on any endpoint is encrypted with AES-256-CTR with **one running keystream used in both directions**: the counter never restarts and never goes back. A lost or repeated message breaks the session for good. That is why the page sends one call at a time and treats a failed exchange as the end of the session.

Details that are easy to get wrong (they were): protobuf field numbers `SessionData sec_ver = 2, sec1 = 11` and `Sec1Payload msg = 1, sc0 = 20, sr0 = 21, sc1 = 22, sr1 = 23`. The counter block starts as the device's 16 random bytes and counts up as a big-endian 128-bit number. A block of keystream is partly used across messages.

## The `rec-cfg` endpoint

Requests and answers are JSON text, encrypted as above. One request, one answer.

| `cmd` | Request fields | Answer |
|---|---|---|
| `hello` | `phone` (a label for the screen) | `{"ok":true,"name":"REC-A1B2","fw":"0.1.0","v":1}` |
| `scan` | | `{"ok":true}`, starts a Wi-Fi scan |
| `scan_result` | | `{"done":bool,"nets":[{"ssid","rssi","enc"}]}` (ask again until `done`) |
| `meters` | | `{"meters":[{"key","name","addr","baud","par"}]}`: the profiles from `meter_profiles.cpp` with their starting values |
| `set` | `ssid psk key url site limit_w tz_s interval_s lang pin ts meter maddr mbaud mpar` | `{"ok":true}` or `{"ok":false,"err":"..."}`. Keeps the settings; about 1.6 seconds later the device joins by itself |
| `commit` | | `{"ok":true}`. Counts only when the state is `online`: save the settings, then restart |
| `status` | | `{"state","step","err","code","http","ip","rssi"}` for the page to ask about |
| `retry` | | `{"ok":true}`, joins again with the kept settings |

`state` is `idle`, `joining` (with `step` 0 to 3: Wi-Fi, address, server, key), `online` (step 4), `wifi_fail` (`code` is the Wi-Fi reason) or `key_fail` (`http` is the status the server returned, `0` if it did not answer).

`set` refuses, with an `err` text: a missing Wi-Fi name, key or address; an unknown meter name; a meter address outside 1 to 248, a baud rate outside the standard list (1200 to 115200) or a parity code outside 0 to 3; a PIN that is not 6 digits. `ts` is the phone's clock in Unix seconds (seconds since 1970). If it is believable, the device sets its clock from it, so the time is right even before the server answers.

There is no `done` command. In state `online` the device saves to NVS when it receives `commit` (the page's **Save and finish**), or by itself after 10 seconds, and restarts into RUN mode 3 seconds later. Tapping **Open dashboard** on the screen does both at once. Bluetooth is off after the restart, so the page sees a lost connection. That is expected.

## The server check during pairing

After Wi-Fi connects, the device sends the same `POST {url}/hello` that the sender uses. `401` or `403` becomes the "server said no" state with that number. No answer becomes the same state without a number.

## Changing the protocol

Keep both ends the same: `src/prov.cpp`, `app/src/rec/client.ts` and `app/src/rec/validate.ts` (which copies the device's limits). `app/test/sec1.interop.test.ts` and `app/test/flow.test.ts` fail if the page changes in a way that breaks them.

> Neither test runs against the real firmware. The first real pairing is the real test.
