# REC Energy Monitor handbook

This book takes you from no parts to a small screen on the wall that shows what your electricity meter measures.

<table><tr>
<td><img src="../screens/en-m1-live.png" width="200" alt="The Live screen"><br>The screen you will build</td>
<td><img src="../../hardware/rec-modbus/img/3d-angle.png" width="320" alt="The interface board"><br>The circuit board for industrial meters</td>
</tr></table>

## What you will build

An **ESP32-3248S035** board (a 3.5" touch screen) reads an electricity meter, shows the numbers, and sends them over Wi-Fi to a server. You set it up from a web page on your phone, over Bluetooth, so you never type on the screen.

```
  mains ── PZEM-004T v3 ──UART──►  ESP32-3248S035  ──Wi-Fi──►  your server
  (or an existing meter over RS-485 Modbus: Eastron, Carlo Gavazzi, Lovato,
   Siemens, ABB, Chint, Schneider)       ▲
                               Bluetooth │ setup only
                               phone: pairing web page
```

> Nothing in this project has run on real hardware yet. The software builds and is tested on a computer. The circuit board has never been made. Expect to fix small things on your first real build.

## Where to start

| You want to | Read |
|---|---|
| Build one, step by step | [Step 1: Choose your meter and get the parts](s1-parts.md), then follow "Next" |
| Use or look after one that is built | [Daily use](use-daily.md), [When the network is down](use-offline.md), [Fix problems](use-problems.md) |
| Change or extend the project | [The big picture](how-overview.md), then the other "How it works" chapters. You need to know C++ and TypeScript |
| Add your meter | [Add a meter](how-add-meter.md) |
| Know what can be trusted | [What is not tested](ref-not-tested.md) |
| Look up a word | [Word list](ref-words.md) |

Building needs no programming.

## The eight steps

| Step | What you do |
|---|---|
| [1](s1-parts.md) | choose your meter, get parts and tools |
| [2](s2-order-board.md) | order the circuit board (industrial meters only) |
| [3](s3-load-software.md) | put the software on the screen |
| [4](s4-server.md) | start the server on your computer |
| [5](s5-pair.md) | pair with your phone |
| [6](s6-check-board.md) | check the new board (industrial meters only) |
| [7](s7-connect-meter.md) | connect the meter |
| [8](s8-mount.md) | mount it and do a final check |

You can do steps 3, 4 and 5 with a pretend meter while the circuit board is on its way.

## Other documents

- The [main README](../../README.md) has the reference tables: pins, pairing protocol, server interface, settings.
- [Power meter research](../power-meter-research.md) has the register maps, the evidence for each meter profile, and every guess still to check.
- The [pairing page](../../app/README.md) and the [test server](../../server/README.md) have their own notes.

This book is Markdown in `docs/handbook/` and is published together with the pairing page. `npm --prefix docs/handbook run check` checks that every link in it works.
