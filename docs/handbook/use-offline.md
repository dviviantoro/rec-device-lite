# When the network is down

If the Wi-Fi or the server cannot be reached, the device keeps measuring and stores every reading in its own memory, with the time it was taken. When the connection is back, it sends the stored readings, oldest first, and then carries on as normal.

<img src="../screens/en-m4-offline.png" width="190" alt="Offline banner on the Live screen">

## What you see

| Where | While offline |
|---|---|
| Light | amber, steady |
| Live screen | an offline banner, and the Wi-Fi or server mark shows as down |
| **Device info** | the number of readings waiting goes up |
| Dashboard | no new readings. The device card goes quiet |

When the connection returns, the light turns green, the number goes down, and the missing readings appear on the server with their original times.

## How much it keeps

| | |
|---|---|
| Room | 21000 readings, about 500 KB of the device's 896 KB data area |
| Detail | every reading for the first hour offline (720 at the standard 5 seconds), then one reading every 30 seconds. That adds up to about 7 days |
| Totals | the energy counter keeps adding up, so totals stay exact. Only the power graph gets less detailed |
| When full | the oldest readings are deleted to make room |

Sending the backlog is quick: up to 160 readings at each interval, so a full store takes about 11 minutes. New readings keep arriving while it catches up.

## What can still be lost

> A power cut loses the last few readings. They are written to memory in groups of 10, or after 2 minutes. A power cut usually stops the meter too.

> Readings taken before the device knows the time are kept back, never sent with a wrong time. When the device gets the time, they are given their real time and sent. If power is lost again before that, they are lost. The serial log says how many.

- An outage longer than about a week loses the oldest part.
- If the server answers `400`, `413` or `422`, the device throws that group of readings away, so it cannot block the rest. A good server never does this to good data.

## What the server must do

After a power cut or a lost answer, the device may send a group a second time. The server must treat a reading with the same `id` and `ts` (its time) as the same reading and ignore it. The test server does. For your own server, see [the server interface](ref-server-api.md).

## Try it yourself

1. Start with the server running and the device online.
2. Stop the server, or switch off the Wi-Fi router.
3. Wait a few minutes. The light turns amber. The number on **Device info** grows by about 12 a minute at the standard interval.
4. Start the server again.
5. Within about a minute the light is green, the number is 0, and the dashboard graph has no gap.

> The device's real memory has not been tested. The computer tests cover the order of readings, restarts, power cuts during writing, a full store, low space and a late clock. After your first hours offline, look at the numbers on **Device info**.

For how it works inside, see [the firmware chapter](how-firmware.md#the-offline-queue).
