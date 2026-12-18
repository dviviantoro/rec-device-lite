# Publish a release

For people who own the project and want their changes to appear online.

## What is published

GitHub Pages serves one site from the `main` branch:

| Address | Content |
|---|---|
| `/rec-device-lite/` | the home page (`site/`); `/rec-device-lite/id/` is the Indonesian one |
| `/rec-device-lite/pair/` | the pairing page and firmware loader (`app/`) |
| `/rec-device-lite/pair/firmware/` | the four flash files and `manifest.json` |
| `/rec-device-lite/handbook/` | this handbook |
| `/rec-device-lite/handbook/assets/` | the pictures the handbook uses |

The workflow `.github/workflows/pages.yml` has three jobs:

1. **firmware**: installs PlatformIO, runs `make -C tools test`, builds the standard firmware, and collects the flash files and the list of them.
2. **build**: downloads those files, builds and tests the pairing page, tests the handbook, then assembles the home page, the pairing page and the handbook into one site and checks every link.
3. **deploy**: publishes the result.

It runs on a push to `main` that changes `app/`, `src/`, `data/`, `docs/`, `site/`, the board pictures, `platformio.ini` or the workflow itself. You can also start it by hand from the **Actions** tab.

One-time setting on GitHub: **Settings**, **Pages**, **Source = GitHub Actions**.

## The published firmware

Only the **standard** kind (`http://` allowed). That lets the page load a device that can be tried with a laptop. For a product that talks to the internet, build `release` yourself (`pio run -e release`) and load it over USB, or add a second file list.

## Version number

`FW_VERSION` (set in `platformio.ini`) is shown on the **Device info** screen, sent in `hello` and in every reading, and shown by the pairing page. Raise it when you change something the server can see.

## Releasing a change

1. Run `make -C tools test`, `make -C sim run`, and the tests of the parts you touched.
2. If you changed `src/`, run `pio run` for all three kinds. Watch the flash percentage.
3. Update the chapter that describes your change, and [What is not tested](ref-not-tested.md).
4. Commit and push to `main`. The workflow publishes in about 10 minutes, mostly the firmware build.
5. Open the published page, check the version, and load a device from it if you changed the firmware.

## A copy of the whole site on your computer

```bash
npm --prefix app ci && npm --prefix app run build
npm --prefix docs/handbook ci
node site/build.mjs app/dist site-out
```

Open `site-out` through any simple web server (`npx serve site-out`). The home page is at the top, the pairing page in `site-out/pair/`, the handbook in `site-out/handbook/` with its pictures in `site-out/handbook/assets/`. The build stops with a list if any link on any page points at nothing.

## Good to know

- A push that only changes the server or the main README publishes nothing: they are not part of the site.
- The firmware job downloads a lot (the ESP32 tools). A cache keeps them until `platformio.ini` changes.
- Firmware files are not released on GitHub Releases. The site always holds the newest `main`.
