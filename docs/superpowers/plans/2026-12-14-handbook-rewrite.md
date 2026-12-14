# Handbook Rewrite Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A plain-language handbook, in English and Indonesian, that takes a beginner from no parts to a working energy meter display.

**Architecture:** The handbook stays Markdown in `docs/handbook/`, with Indonesian copies in `docs/handbook/id/`. The new chapters are written beside the old ones as a `DRAFT` list, checked but not published, then swapped in. Tests keep the two languages and the code-facing words in step.

**Tech Stack:** Markdown, Node (22 in CI), `node:test`, `marked` ^16. No new dependencies.

**Spec:** [docs/superpowers/specs/2026-12-14-handbook-rewrite-design.md](../specs/2026-12-14-handbook-rewrite-design.md)

## Global Constraints

- No change to firmware (`src/`), web page (`app/`), server (`server/`) or circuit board (`hardware/`), except the board README's handbook link.
- "Nothing from the old handbook is lost. Detail moves, it is not cut." The old book is the one at commit `c859039`.
- Short sentences. One action per numbered line. A technical word is explained the first time and listed in `ref-words.md`.
- Untested things say so. No price or time unless it was checked, with its date.
- Commands go in ` ```bash ` blocks, program output in ` ```output ` blocks. Screen and button names are **bold**, spelled as in the source code.
- Numbers use a decimal point and no thousands separator, in both languages (`21000`).
- Indonesian addresses the reader as "Anda". Technical names (Wi-Fi, Modbus, server, pairing) stay.
- After each task: commit and push to `main`. Commit messages end with `Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>`.
- The live site keeps the old book until Task 9. Indonesian is published only at Task 11.

## Review Focus

1. An Indonesian page links to an English chapter: the reader stays in Indonesian (Task 2).
2. A picture written as raw `<img>`, or stored outside `docs/screens/`, shows on the live site, not only on GitHub (Task 1).
3. A command or number differs between the languages: the build fails (Task 2).
4. The guide names a button or screen that does not exist: a test fails (Task 4).
5. A safety warning gets lost in the rewrite: a test fails (Tasks 3, 5 and 10).

## File Structure

All in `docs/handbook/` unless shown.

| File | Holds |
|---|---|
| `book.mjs` | `LANGS`, `BOOK` (published), `DRAFT` (being written) |
| `check.mjs` | loading, link checks, language parity checks |
| `build.mjs` | HTML output and the command line |
| `test/build.test.mjs`, `test/parity.test.mjs` | tooling tests on small temporary books |
| `test/content.test.mjs` | tables of safety sentences, screen and button names, step headings |
| `img/wiring-board.svg`, `img/wiring-pzem.svg` | drawings with printed names only, so both languages share them |
| `*.md`, `id/*.md` | chapters |

Chapters, in book order:

| Part (en / id) | Files |
|---|---|
| none | `index.md` |
| Build it / Rakit | `s1-parts` `s2-order-board` `s3-load-software` `s4-server` `s5-pair` `s6-check-board` `s7-connect-meter` `s8-mount` |
| Use it / Pakai | `use-daily` `use-offline` `use-problems` |
| How it works / Cara kerjanya | `how-overview` `how-build-test` `how-firmware` `how-pairing` `how-add-meter` `how-server-web` `how-release` |
| Reference / Referensi | `ref-meters` `ref-server-api` `ref-not-tested` `ref-words` |

Every `s*` chapter has exactly these `##` headings, in this order (sub-steps use `###` under the second):

- en: `What you need`, `Do this`, `You should see`, `If you don't`, `Next`
- id: `Yang Anda perlukan`, `Lakukan ini`, `Yang akan Anda lihat`, `Kalau tidak sesuai`, `Selanjutnya`

---

### Task 1: Build two languages and carry the pictures

**Files:** Create `book.mjs`, `check.mjs`, `test/build.test.mjs`. Modify `build.mjs`, `package.json`, `.github/workflows/pages.yml`.

**Interfaces:**
- Produces: `LANGS = [{code, dir, ready, t}]` with `en` (`dir: ''`, ready) and `id` (`dir: 'id'`, `ready: false`); `BOOK`, `DRAFT` = `[{file, part?: {en, id}}]`
- Produces: `load(root, entries, langs) -> Map<relPath, {file, lang, part, md, tokens, headings, title}>` (loads the files that exist), `imageRefs(doc) -> string[]`, `checkLinks(docs, root, planned = []) -> string[]` (a link to a `planned` chapter that is not written yet is allowed, in either language)
- Produces: `buildSite(outDir, {root, repoRoot, book, langs}) -> void`

- [ ] **Step 1: Write the failing tests** in `test/build.test.mjs`, each on a temporary folder:
  - `missing raw html picture is reported`: chapter with `<img src="../nope.png">`, `checkLinks` output matches `/nope\.png/`
  - `pictures are copied into the site`: `![a](../hw/a.png)` gives the file `out/assets/hw/a.png`, `src="assets/hw/a.png"` in the English page and `src="../assets/hw/a.png"` in the Indonesian page
  - `a language that is not ready is not published`: no `out/id/`
  - `link to a planned chapter is allowed`: `[b](b.md)` with `b.md` planned and absent gives `[]`; not planned, it is reported
  - `ready languages link to each other`: English page has `href="id/a.html"`; Indonesian page has `href="../a.html"` and `<html lang="id">`
- [ ] **Step 2:** `npm --prefix docs/handbook test` (script: `node --test test/*.test.mjs`). Expected: FAIL, modules not found.
- [ ] **Step 3:** Move the chapter list and page wording into `book.mjs` (`BOOK` = today's 18 files), loading and checks into `check.mjs`, output into `buildSite`. Every relative picture is copied to `out/assets/<path from repo root>` and its `src` rewritten. This replaces the special copy of `docs/screens`.
- [ ] **Step 4:** `npm --prefix docs/handbook test` passes. `npm --prefix docs/handbook run check` prints `18 chapters, all links and anchors resolve`.
- [ ] **Step 5:** In `pages.yml` run `npm test` before the handbook build, and add `hardware/**/img/**` to the trigger paths.
- [ ] **Step 6:** Commit and push. Confirm the Pages run succeeds and a live handbook page still shows its pictures.

### Task 2: Keep the two languages in step

**Files:** Modify `check.mjs`, `build.mjs`. Create `test/parity.test.mjs`.

**Interfaces:**
- Produces: `checkParity(docs, root) -> string[]`, messages `id/<file>: <what differs>`
- `npm run check` checks `BOOK` and `DRAFT` (with `DRAFT` as `planned`): links, then parity for every chapter that exists in both languages. A `ready` language must have every `BOOK` chapter.

- [ ] **Step 1: Write the failing tests**, each starting from a matching pair that gives `[]`, then changing one thing:

| Change in the Indonesian chapter | Message matches |
|---|---|
| a `bash` command line differs (text after ` #` is ignored) | `/commands/` |
| an `output` block differs | `/output/` |
| an inline code span is missing | `/code words/` |
| a number differs | `/numbers/` |
| one quoted warning (`>`) is missing | `/warnings/` |
| a table row is missing | `/table rows/` |
| a heading level differs | `/headings/` |
| an outside web address differs | `/web addresses/` |
| a picture is missing (`en-` and `id-` prefixes count as the same picture) | `/pictures/` |
| shows `en-x.png` although `docs/screens/id-x.png` exists | `/Indonesian picture/` |
| links to `../a.md` (an English chapter) | `/English chapter/` |

  Plus `a ready language with a missing chapter fails`: matches `/missing translation/`.
- [ ] **Step 2:** `npm --prefix docs/handbook test`. Expected: the new tests FAIL.
- [ ] **Step 3:** Implement `checkParity` on the `marked` tokens. Compare sorted sets for code words, numbers and addresses; sequences for commands, output and headings; counts for warnings and rows.
- [ ] **Step 4:** Tests pass and `run check` still passes.
- [ ] **Step 5:** Commit and push.

### Tasks 3 to 8: the English chapters

Each of these tasks runs the same cycle:

- [ ] **Step 1:** Add the task's rows to `test/content.test.mjs`.
- [ ] **Step 2:** `npm --prefix docs/handbook test`. Expected: FAIL (chapter missing).
- [ ] **Step 3:** Write the chapters from the sources named below. Check each command, screen name and button against the code.
- [ ] **Step 4:** `npm --prefix docs/handbook test && npm --prefix docs/handbook run check`. Both pass.
- [ ] **Step 5:** Commit and push.

"Old 13" means `13-pairing.md` in the old book. "Board README" is `hardware/rec-modbus/README.md`.

### Task 3: Steps 1 and 2

| File | From | Must have |
|---|---|---|
| `s1-parts` | old 10, old 14, board README | how to choose: industrial Modbus meter with the board (main path) or PZEM (skips steps 2 and 6); parts table; tools table, with multimeter and 24 V bench supply; safety |
| `s2-order-board` | board README "Order from JLCPCB" | the five ordering steps; parts to check in the preview (C1, D2 to D7, U1 to U4); stock and the price of U4 dated 9 December 2026; order now, do steps 3 to 5 while it ships |

Before writing, put the whole new chapter list (all files in the book-order table except `index.md`) in `DRAFT`.

Content rows: a test for the five step headings, applied to each `s*` file as its task adds it; safety sentences `Mains electricity can kill.` and `Do not use its numbers for billing.` in `s1-parts`, `has never been built or tested` in `s2-order-board`.

### Task 4: Steps 3, 4 and 5

| File | From | Must have |
|---|---|---|
| `s3-load-software` | old 11 | how to get the project files (download ZIP or `git clone`); PlatformIO install; the `sim` build for a desk trial; that **the web page installs only the real-meter build**, which shows **Meter not responding** until a meter is connected |
| `s4-server` | old 12 | Node install, start, dashboard, `npm run sample`, firewall and LAN address; "test tool" warning |
| `s5-pair` | old 13 | hosted page first, other ways in a `###` section; the "Add device" wording on the device screen versus **Find my device** on the page; failure table; the simulated device |

Content rows: safety sentence `Do not put it on the internet.` in `s4-server`. Add the screen-and-button test: each row `[chapter, label, source file]` asserts the label is in both. Rows: `Install firmware` (`app/src/ui/flasher.ts`); `Find my device`, `Scan for networks`, `Send to the device`, `Change Wi-Fi settings`, `Save and finish` (`app/src/ui/main.ts`); `You're connected`, `The server said no`, `Meter not responding` (`src/i18n.cpp`).

- [ ] **Extra step:** run `pio run -e sim`, `npm --prefix server start` and `npm --prefix server run sample`, and copy the real output into the `output` blocks (example IP `192.168.1.20`). Say in the commit message what was not run.

### Task 5: Steps 6, 7 and 8, with wiring drawings

| File | From | Must have |
|---|---|---|
| `s6-check-board` | board README "First power-up" | every check with its expected value; current limit 200 mA, then 1 A; stop if a check fails |
| `s7-connect-meter` | old 10 wiring, old 14 setup, board README wiring | J1 to J4 and display P1/P3 tables; `SW1`; do not remove R13 and R14; swap A and B; unverified pins and `PZEM_RX`/`PZEM_TX` in `src/meter.cpp`; compare with the meter; PZEM side path |
| `s8-mount` | board README, old 15 routine check | no enclosure is designed; board 96 x 64 mm, M3 holes 4 mm from the corners; keep mains wiring apart from low voltage; final check list |

Drawings: `wiring-board.svg` (supply, board J1 to J4, display, meter). `wiring-pzem.svg`: PZEM `5V`, `GND`; PZEM `RX` to `IO22`; PZEM `TX` through 10 k to `IO35`, and 20 k from `IO35` to `GND`.

Content rows (safety): `Never power the display from USB and from J2 at the same time.`, `It is not a mains safety barrier.`, `Do not open or touch the meter's mains terminals.` in `s7-connect-meter`.

### Task 6: Use it

`use-daily` from old 15, `use-offline` from old 16, `use-problems` from old 17. Keep every symptom row. Label rows: `Re-pair device`, `Reset energy counter`, `Device info` (`src/i18n.cpp`).

### Task 7: How it works

| File | From |
|---|---|
| `how-overview`, `how-build-test`, `how-firmware`, `how-pairing` | old 20, 21, 22, 23 |
| `how-add-meter` | old 24, keeping "Only add a meter whose official register table you have read." (safety row) |
| `how-server-web` | old 25 |
| `how-release` | old 26, with pictures now under `/handbook/assets/` |

Each starts with three or four plain sentences: what this chapter is for and who needs it.

- [ ] **Extra step:** run `make -C tools test`, `make -C sim run`, `npm --prefix server test`, `npm --prefix app test` and write the counts they print into `how-build-test`.

### Task 8: Reference

`ref-meters` (old 14: list, how trustworthy, what is read, meter fault), `ref-server-api` (old 12: API and HTTPS), `ref-not-tested` (old 27 and the tables in old `index`), `ref-words` (old 30 plus every new term used in the steps).

### Task 9: Switch to the new book

**Files:** Rewrite `index.md`. Modify `book.mjs`, `README.md`, `hardware/rec-modbus/README.md`. Delete the 17 old numbered chapters. Create then delete `test/facts-kept.mjs`.

- [ ] **Step 1:** Write `test/facts-kept.mjs`: `node test/facts-kept.mjs c859039` reads the old book with `git show`, and lists every code word, `bash` command line, outside web address and number that is in none of the new English chapters (thousands separators removed first). Deliberate drops go in an `ALLOWED` list, each with a reason.
- [ ] **Step 2:** Write the new `index.md`: what you will build, a picture, which path to take, "Nothing in this project has run on real hardware yet."
- [ ] **Step 3:** Run the facts check until it lists nothing. Then read the old book's quoted warnings and confirm each has a new home.
- [ ] **Step 4:** Set `BOOK` to the new list, empty `DRAFT`, delete the old chapters and the script, and fix the links in both READMEs.
- [ ] **Step 5:** `test` and `run check` pass. Commit and push.
- [ ] **Step 6:** Confirm the Pages run succeeds and the live front page shows the new book.

### Task 10: Indonesian, start and build steps

**Files:** Create `id/index.md`, `id/s1-parts.md` to `id/s8-mount.md`, `docs/screens/id-*.png`.

- [ ] **Step 1:** `make -C sim run`, then copy `sim/out/id-*.png` to `docs/screens/`.
- [ ] **Step 2:** Extend `test/content.test.mjs` to the `id/` files: the Indonesian step headings; screen names taken from the pairs in `src/i18n.cpp`; web page button names stay English with the meaning in brackets; safety sentences:
  - `Listrik PLN bisa membunuh.`
  - `Jangan gunakan angkanya untuk tagihan.`
  - `belum pernah dibuat atau diuji`
  - `Jangan pasang di internet.`
  - `Jangan pernah memberi daya layar dari USB dan dari J2 secara bersamaan.`
  - `Ini bukan pelindung keselamatan terhadap listrik PLN.`
  - `Jangan membuka atau menyentuh terminal listrik PLN pada meter.`
- [ ] **Step 3:** Run tests. Expected: FAIL.
- [ ] **Step 4:** Translate. `test` and `run check` pass.
- [ ] **Step 5:** Commit and push.

### Task 11: Indonesian, the rest, and publish

- [ ] **Step 1:** Translate the other 14 chapters. `run check` passes.
- [ ] **Step 2:** Set `ready: true` for `id` in `book.mjs`. `test` and `run check` pass (no missing translation).
- [ ] **Step 3:** Commit and push.

### Task 12: Look at it

- [ ] **Step 1:** Build into a temporary folder and take headless-browser screenshots of the front page, `s2-order-board`, `s7-connect-meter` and `ref-words`, in both languages, at desktop and phone width.
- [ ] **Step 2:** Fix what reads or looks wrong: cut-off tables, oversized pictures, drawings unreadable on a phone.
- [ ] **Step 3:** Commit and push. Open one English and one Indonesian page on the live site and follow the language link both ways.
