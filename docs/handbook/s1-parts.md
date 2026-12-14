# Step 1: Choose your meter and get the parts

You are going to build a small screen for the wall. It reads an electricity meter, shows the numbers, and sends them over Wi-Fi to a computer (the **server**) that keeps them.

<img src="../screens/en-m1-live.png" width="190" alt="The Live screen with power, voltage and energy">

> **Mains electricity can kill.** Mains is the electric power from the wall socket or the grid. Work on mains wiring only with the power off. If you are not trained for it, ask a qualified electrician.

> This is not a certified measuring instrument. Do not use its numbers for billing.

> **Nothing in this project has run on real hardware yet.** The software builds and passes its tests on a computer. Expect to fix small things on your first real build. See [What is not tested](ref-not-tested.md).

## What you need

Only this page, and the manual of your meter if you already have a meter.

## Do this

### Choose your meter

The screen can read one meter. There are two ways.

| | **Path A: your existing meter** | **Path B: PZEM sensor** |
|---|---|---|
| What it is | an energy meter that is already installed and has an **RS-485** connection | a small, cheap sensor module called **PZEM-004T v3** |
| Good for | a factory, a building, a panel with a proper meter | one circuit at home or on a bench |
| Extra circuit board | yes, you order it in step 2 | no |
| Mains wiring by you | none: the meter is already wired. Its data terminals may sit inside a live panel: see [step 7](s7-connect-meter.md) | yes, the sensor measures mains directly |
| Steps to follow | all eight | skip steps 2 and 6 |

**RS-485** is a pair of wires that industrial devices use to talk. Over those wires the meter speaks **Modbus RTU**: the screen asks a question, the meter answers with numbers.

1. Look for terminals marked `A` and `B` (or `D+` and `D-`, or `RS485`) on your meter.
2. Check that your meter model is on the [meter list](ref-meters.md).
3. If both are true, take path A. If you have no such meter, take path B.

### Write down your meter's settings (path A)

Find these in the meter's menu or manual. You need them in step 5.

| Setting | What it is | Example |
|---|---|---|
| Modbus address | the meter's number on the wires | 1 |
| Baud rate | how fast it talks | 9600 |
| Parity and stop bits | how each character is checked | 8N1 |

### Get the parts

| Part | Path | Notes |
|---|---|---|
| **ESP32-3248S035 board** | A and B | the screen: ESP32-WROOM, 3.5" 320x480 ST7796 display, GT911 touch, RGB light, 4 MB flash |
| USB cable that carries data | A and B | some cables only charge and will not work |
| Computer with Chrome or Edge | A and B | to load the software and run the server |
| Android phone with Chrome | A and B | to set the screen up. An iPhone cannot do it |
| 2.4 GHz Wi-Fi network | A and B | the screen cannot join a 5 GHz network |
| [Interface board](s2-order-board.md) | A | you order it in step 2 |
| 24 V DC power supply | A | **DC** means direct current, like a battery. The board accepts 9 to 36 V DC. A plug-in adapter saves you from wiring mains |
| Twisted-pair cable | A | for the two meter wires `A` and `B`. A network cable works |
| Four short wires | A | from the interface board to the screen |
| **PZEM-004T v3** | B | with its current transformer (the ring around the live wire) |
| Two resistors, 10 k and 20 k | B | or a ready-made **level shifter**. They lower a 5 V signal to 3.3 V |
| Terminal block, or a soldering iron | B | to join the two resistors and the wires |
| A phone charger with a USB output | B | powers the screen, and the screen powers the PZEM |
| Cables with small 4-pin plugs for the screen's connectors **P1** and **P3** | A and B | check which plug your board has, and whether cables came with it |

Instead of the interface board you can use a ready-made RS-485 module. Buy one that is **isolated** (no direct wire between the meter side and the screen side), **auto-direction** (needs no extra control pin) and uses **3.3 V** logic.

### Get the tools

| Tool | Path | Used for |
|---|---|---|
| Multimeter | A and B | measuring voltage before you connect things |
| Small flat screwdriver | A and B | the screw terminals |
| Wire stripper | A and B | preparing wires |
| Bench power supply with a current limit | A | checking the new board safely in step 6 |

Meter wiring that touches mains needs insulated tools and an enclosure.

## You should see

- All parts for your path on the table.
- A note with your meter's model, address, baud rate, parity and stop bits (path A).

## If you don't

| Problem | What to do |
|---|---|
| Your meter is not on the list | Use path B, or [add your meter](how-add-meter.md) if you can program and have its official register table |
| You have no Android phone | A computer with Bluetooth and Chrome or Edge can set the screen up too |
| You are not sure about mains wiring | Do not do it. Ask a qualified electrician |

## Next

Path A: [Step 2: Order the circuit board](s2-order-board.md).

Path B: [Step 3: Put the software on the screen](s3-load-software.md).
