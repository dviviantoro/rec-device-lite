# Offline behaviour

When the Wi-Fi or the server is not reachable, the device **keeps measuring and stores every reading in its flash memory**, with its timestamp and all electrical values. When the connection is back it **sends the stored readings to the server, oldest first**, and then carries on live.

<img src="../screens/en-m4-offline.png" width="190" alt="Offline banner on the Live screen">

## What you see

| Where | Offline |
|---|---|
| LED | amber, solid |
| Live screen | an "offline" banner, and the chips show Wi-Fi or server as down |
| Device info | the number of readings waiting in the queue rises |
| Server | no new readings. The device card goes quiet |

When the connection returns the LED turns green, the queue number falls, and the missing readings appear on the server with their original timestamps.

## How much it keeps

| | |
|---|---|
| Capacity | 21,000 readings, about 500 KB of the device's 896 KB data partition |
| Detail | **every reading for the first hour** offline (720 at the default 5 s), then **one reading every 30 s**. That adds up to **about 7 days** |
| Totals | the energy counter is cumulative, so totals stay exact even in the 30 s steps. Only the power curve gets coarser |
| When it is full | the **oldest** data is deleted to make room, so the newest is always kept |

Catching up is fast: up to 160 readings per upload interval, so a full queue of 21,000 takes about 11 minutes. Live readings keep flowing while it catches up.

## What can still be lost

- **A power cut loses the last few readings.** Readings are written to flash in groups of 10, or after 2 minutes, whichever comes first. Note that a power cut usually takes the meter's supply with it as well.
- **Readings taken before the device knows the time.** After a power cut with no Wi-Fi the device has no clock (it has no battery clock). It keeps those readings with their uptime and holds them back: **they are never sent with a wrong time**. As soon as the clock is set (from the internet, or from the server's `hello` answer) they receive their real timestamps and join the queue. If the device loses power **again** before the clock was ever set, those readings are lost. The serial log says how many.
- **A week-long outage** loses the oldest part.
- **A batch the server rejects** with `400`, `413` or `422` is thrown away so it cannot block the rest. A good server never does that to good data.

## What the server must do

After a power cut or a lost answer the device can send a batch **a second time**. The server must treat a reading with the same `id` and `ts` as the same reading and ignore it. The test server does. If you write your own, see [The server](12-server.md#the-device-api).

## Checking it

1. With the server running and the device online, stop the server (or switch off the Wi-Fi router).
2. Wait a few minutes. The LED goes amber and the queue number on *Device info* grows by about 12 per minute at the default interval.
3. Start the server again. Within about a minute the LED returns to green, the queue number falls to 0, and the dashboard graph has no gap.

The host tests for the queue cover order, restarts, power cuts mid-write, a full queue, low flash and a late clock. What has **not** been tested is the real flash file system on the board: after your first hours offline, look at the queue numbers on *Device info*. The design is meant to keep less history rather than fail if the flash behaves worse than expected.

For how it works inside see [Firmware](22-firmware.md#the-offline-queue).

Next: [Troubleshooting](17-troubleshooting.md).
