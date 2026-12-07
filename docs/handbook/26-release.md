# Release and publishing

## What gets published

GitHub Pages serves one site from the `main` branch:

| Address | Content |
|---|---|
| `/rec-device-lite/` | the pairing page and flasher (`app/`) |
| `/rec-device-lite/firmware/` | the four flash files and `manifest.json` |
| `/rec-device-lite/handbook/` | this handbook |
| `/rec-device-lite/screens/` | the pictures the handbook uses |

The workflow `.github/workflows/pages.yml` has three jobs:

1. **firmware**: installs PlatformIO, runs `make -C tools test`, builds the default environment, and collects the flash files and the manifest.
2. **build**: downloads those files, then builds and tests the pairing page and builds the handbook (which also checks every link).
3. **deploy**: publishes the result.

It runs on a push to `main` that changes `app/`, `src/`, `data/`, `docs/`, `platformio.ini` or the workflow itself. It can also be started by hand from the *Actions* tab.

One-time setting: repository **Settings, Pages, Source = GitHub Actions**.

## The firmware that gets published

Only the **default** environment (`http://` allowed). That lets the page flash a device that can be tried against a laptop. For a product that talks to the internet, build `release` yourself (`pio run -e release`) and flash it over USB, or add a second manifest.

## Versioning

`FW_VERSION` (in `platformio.ini` as a build flag) is shown on the Device info screen, sent in `hello` and in every reading, and shown by the pairing page. Raise it when you change behaviour the server can see.

## Releasing a change

1. `make -C tools test`, `make -C sim run`, and the tests of whatever you touched.
2. `pio run` for the three environments if you touched `src/`. Watch the flash percentage.
3. Update the chapter that describes it, and [Known gaps](27-known-gaps.md).
4. Commit and push to `main`. The workflow publishes in about 10 minutes (the firmware build is most of it).
5. Open the published page, check the version, and flash a device from it if you changed the firmware.

## Local copy of the whole site

```bash
npm --prefix app ci && npm --prefix app run build
npm --prefix docs/handbook ci && npm --prefix docs/handbook run build -- ../../app/dist/handbook
```

Open `app/dist/index.html` through any static file server (`npx serve app/dist`). The handbook builds into `app/dist/handbook/` and its pictures go to `app/dist/screens/`.

## Things to know

- A push that only changes the server or the README does not publish anything (the server is not part of the site).
- The firmware job downloads a lot (the ESP32 toolchain). The cache keeps it warm until `platformio.ini` changes.
- There is no automatic release of firmware files to GitHub Releases. The site always holds the latest `main`.
