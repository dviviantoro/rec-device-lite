# One site: home, pairing tool and handbook

## Intent
Today the pairing tool is the root of the GitHub Pages site and the handbook hangs under `/handbook/`, each with its own look. The user wants **one site** a reader moves through easily, with a **modern, elegant, professional** design.

## Decisions (asked of the user, 2026-12-18)
- Structure: a **home page** at the root, the pairing tool at `/pair/`, the handbook at `/handbook/` (English) and `/handbook/id/`. One shared top bar on every page.
- Look: **light and dark**, following the device setting.

## Goals
- A home page in English (`/`) and Indonesian (`/id/`): what the project is, the main ways in (read the handbook, pair a device, how it works), the eight build steps, and the honest warning that nothing has run on real hardware.
- One design source (`site/theme.css`) used by the home page, the handbook and the pairing tool: colours, type, buttons, cards, callouts.
- One top bar (`site/shell.mjs`) with Home, Handbook, Pair device, language and GitHub.
- The published site has no dead local link or picture (checked by a test and in CI).

## Non-goals
- No change to the pairing protocol, firmware, server or handbook wording, except the changed address of the pairing tool.
- No web fonts or external requests: system fonts only.
- The pairing tool stays English only.

## Anti-goals
- A redesign that breaks pairing: the tool's text, element structure and the test server's `/app/` stay as they are; only styling and one header placeholder change.

## Approach
- `site/build.mjs <app dist> <out dir>` assembles the site: home pages, a copy of the pairing build in `pair/` with the top bar inserted at a placeholder, and the handbook built into `handbook/`.
- Approaches considered: (1) keep the tool at the root and only share a top bar: nothing breaks but a new reader lands on a tool; (2) home + `/pair/` + `/handbook/` (chosen, user's pick); (3) one single-page app: too big a rewrite.
- The old root link of the pairing tool stops working. Every mention in the handbook, README and release chapter is updated.

## Calls I made (the user may correct)
- Accent is a deep green in light mode and a bright mint in dark mode, echoing the device's green status light.
- Home page pictures: the device's Live screen screenshots already in `docs/screens/`.
- Indonesian home page at `/id/`; the pairing tool's top bar links to the English handbook.

## Left to the builder
Exact spacing, sizes and wording of the home page.
