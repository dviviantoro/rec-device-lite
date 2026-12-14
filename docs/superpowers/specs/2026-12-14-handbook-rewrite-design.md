# Handbook rewrite: design

Date: 2026-12-14. Status: approved on 2026-12-14.

## What this is for

Someone who has never built this project should be able to follow one book from no parts to a meter reading on the screen. The current handbook reads as a reference: the build steps are spread over several chapters, and ordering and checking the circuit board is only in the board's README.

Decided by the owner: **rewrite the whole handbook**, in **English and Indonesian**.

Assumed reader (correct this if wrong): a person who can use a phone, a computer, a screwdriver and a multimeter, but has never used PlatformIO, KiCad or Modbus.

## Goals

1. One path, read top to bottom, that ends with a working meter.
2. Every build step has the same shape: what you need, do this, you should see, if you don't.
3. Plain words, short sentences, one action per line. A technical word is explained the first time.
4. Nothing from the old handbook is lost. Detail moves, it is not cut.
5. Indonesian has the same chapters, steps, commands and warnings as English.

## Not included

- No change to firmware, web page, server or circuit board.
- No photos of real hardware, because nothing has been built.
- The web page and server dashboard stay in English. The README files and research notes are not translated.
- No printable PDF.

## It has failed if

- It reads as if the project were proven. Untested steps must say so.
- Making it simple drops a safety warning or a "this is a guess" note.
- The two languages say different things.
- It gives prices or times that nobody checked.

## The new book

| Part | Chapters |
|---|---|
| Start here | what you will build, which path to take |
| 1. Build it | 1 choose meter, parts, tools, safety · 2 order the circuit board · 3 load the software · 4 start the server · 5 pair with your phone · 6 check the board · 7 connect the meter · 8 mount and final check |
| 2. Use it | daily use · when the network is down · fix problems |
| 3. How it works | big picture · build and test · firmware · pairing protocol · add a meter · server and web page · publish a release |
| Reference | meter list · server interface · what is not tested · word list |

The main path is an industrial Modbus meter with the new board. The PZEM sensor, which needs no board, is a side path in steps 1 and 7, and skips steps 2 and 6.

Loading the software, the server and pairing work with a simulated meter, so the reader can do steps 3 to 5 while the board is in the post.

A build step looks like this:

```
Step 4: Start the server
You need: a computer with Node.js, the same Wi-Fi as the device.

Do this
  1. ...
You should see
  REC test server on http://localhost:8787
If you don't
  ...
Next: Step 5
```

No enclosure has been designed for this project, so step 8 gives rules for choosing and wiring one, not a specific box.

## Pictures

- Device screens in both languages, drawn by the screen simulator.
- Web page screens (English) and circuit board drawings from KiCad.
- New simple wiring drawings for display, board, meter and PZEM.

## Two languages

| Way considered | Trade-off |
|---|---|
| **Two sets of pages, same file names, a language link on each page** (chosen) | Both must be kept in step. A build check helps |
| Both languages on each page | Pages twice as long, hard to follow while building |
| Translate automatically when publishing | Needs an outside service, and nobody reviews the text |

- Indonesian device screen words are the ones the device really shows.
- English button names from the web page are kept, with the meaning in Indonesian.
- The translation is written by Claude. A native speaker should read it before others rely on it.

## Other ways considered for the whole handbook

| Way | Trade-off |
|---|---|
| Add a build part in front, keep the rest | Least work. The old chapters stay hard to read |
| **Rewrite all of it** (chosen) | One consistent book. Much more work: about 13,000 words now, roughly twice that in two languages |
| Guide for the circuit board only | Short, but does not get the reader to a working meter |

## One thing the guide must explain

The device's pairing screen says to tap "Add device" and scan the code. The web page has no such button: you type the 6-digit code and tap "Find my device". The guide says so at that step. Fixing the screen text is a separate firmware change.

## Done means

- The site builds, and every link and heading link works in both languages.
- A build check fails if the two languages differ in chapters, commands or pictures.
- Every command, value, pin name and warning in the old handbook is found in the new English one.
- Steps that name a screen, button or command are checked against the code. Commands that can run on this computer are run.
- Links from the README files still work.

## Order of work

1. Two-language support and checks in the site build.
2. English, then Indonesian.

Changes are committed and pushed as they are made. The live site switches to the new book only when the English version is complete, so readers never see a half-written one. Old chapter page addresses change. The front page address stays.

## Left to the builder

Wording, file names, where pictures are stored, how the wiring drawings look, and how the build checks are written.
