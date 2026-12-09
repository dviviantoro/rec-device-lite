# REC Energy Monitor handbook

The REC Energy Monitor is a wall-mounted energy meter display. An **ESP32-3248S035** board (3.5" touch screen) reads an electricity meter, shows the numbers, and sends them over Wi-Fi to a server. You set it up from a web page on your phone, over Bluetooth, instead of typing on the device.

```
  mains ── PZEM-004T v3 ──UART──►  ESP32-3248S035  ──Wi-Fi──►  your server
  (or an existing meter over RS-485 Modbus: Eastron, Carlo Gavazzi, Lovato,
   Siemens, ABB, Chint, Schneider)       ▲
                               Bluetooth │ setup only
                               phone: pairing web page
```

## Where to start

| You are | Read |
|---|---|
| Installing a device for the first time | [Before you start](10-before-you-start.md), then [Flash](11-flash.md), [Server](12-server.md), [Pairing](13-pairing.md) |
| Connecting an existing industrial meter | [Meters](14-meters.md) |
| Using or looking after a running device | [Daily use](15-daily-use.md), [Offline behaviour](16-offline.md), [Troubleshooting](17-troubleshooting.md) |
| Changing or extending the project | [Architecture](20-architecture.md), [Build and test](21-build-and-test.md), then the other chapters of Part 2 |
| Adding support for another meter | [Add a meter](24-add-a-meter.md) |
| Wondering what can be trusted | [Known gaps](27-known-gaps.md) |

Part 1 needs no programming. Part 2 assumes you can build C++ and TypeScript projects.

## What has been tested, and what has not

> **Nothing in this project has run on real hardware yet.** The firmware builds and links. The logic that matters most is covered by tests that run on a computer. The first real run will probably need small fixes.

| Tested | How |
|---|---|
| Every screen fits the display, in English and Indonesian | a host simulator that renders each screen and checks the bounds |
| Meter register maps, decoding and read planning, for 11 meter families and the PZEM | 301 checks against the manufacturers' own example frames and a strict simulated meter |
| Offline storage: order, restarts, power cuts, full flash, clock arriving late | 45 checks against an in-memory file system with injected faults |
| The test server | 11 tests |
| The pairing web page, including the Bluetooth encryption against an independent implementation | 21 tests, plus 33 checks in a headless browser |
| All three firmware builds | `pio run` |

| **Not tested** | |
|---|---|
| Any meter on real hardware, the RS-485 pins, the PZEM after the driver rewrite | no meter was connected |
| Bluetooth pairing between the web page and the real firmware | no Bluetooth browser and no board were available |
| Flashing from the web page | no serial port was available |
| SPIFFS flash wear and speed of the offline queue | host tests use a model of the file system |
| Touch orientation, LED pins | copied from a sibling project |
| The RS-485 interface board | designed and rule-checked in KiCad, never manufactured |

Each chapter says again where it depends on something untested. The full list is in [Known gaps](27-known-gaps.md).

## Other documents

- The [README](../../README.md) has the reference tables: pins, pairing protocol, server API, configuration.
- [Power meter research](../power-meter-research.md) has the register maps, the evidence behind each meter profile, and every guess still to check.
- [Pairing app and flasher](../../app/README.md) and [test server](../../server/README.md) have their own READMEs.

This handbook is Markdown in `docs/handbook/` and is published together with the pairing page. `npm --prefix docs/handbook run check` checks that every link and anchor in it resolves.
