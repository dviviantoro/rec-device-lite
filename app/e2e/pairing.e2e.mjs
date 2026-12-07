// Drives the pairing page in headless Chromium against the simulated device (no Bluetooth needed).
// Not part of `npm test`, because it needs a browser:  npm i -D playwright && npx playwright install chromium
//   node e2e/pairing.e2e.mjs [outDir]      (builds are read from ./dist, the test server is started here)
import { chromium } from 'playwright';
import { createServer } from '../../server/src/server.mjs';
import path from 'node:path';
import fs from 'node:fs';
import { fileURLToPath } from 'node:url';

const here = path.dirname(fileURLToPath(import.meta.url));
const out = process.argv[2] ?? path.join(here, 'out');
fs.mkdirSync(out, { recursive: true });

const srv = createServer({ keys: ['demo-key'], appDir: path.join(here, '..', 'dist') });
const port = await srv.listen(0, '127.0.0.1');
const base = `http://localhost:${port}/app/`;
const browser = await chromium.launch();
const problems = [];
let failures = 0;
const check = (ok, what) => { console.log(`${ok ? 'PASS' : 'FAIL'}  ${what}`); if (!ok) failures++; };

async function newPage() {
  const ctx = await browser.newContext({ viewport: { width: 390, height: 844 }, deviceScaleFactor: 2 });
  const page = await ctx.newPage();
  page.on('pageerror', (e) => problems.push(`pageerror: ${e.message}`));
  page.on('console', (m) => { if (m.type() === 'error') problems.push(`console: ${m.text()}`); });
  return page;
}
const noOverflow = (page) => page.evaluate(() => document.documentElement.scrollWidth <= window.innerWidth + 1);
const shot = (page, name) => page.screenshot({ path: path.join(out, `${name}.png`) });

async function startMock(page, scenario = 'ok') {
  await page.goto(base);
  await page.locator('summary', { hasText: 'simulated' }).click();
  await page.selectOption('select >> nth=0', scenario);
  await page.fill('input.code', '123456');
  await page.getByRole('button', { name: 'Start with the simulated device' }).click();
  await page.getByRole('heading', { name: 'Wi-Fi' }).waitFor();
}

try {
  // ---- happy path
  {
    const page = await newPage();
    await page.goto(base);
    await page.getByRole('heading', { name: 'Connect to the device' }).waitFor();
    check(await noOverflow(page), 'connect screen fits the width');
    const hasBle = await page.evaluate(() => 'bluetooth' in navigator);
    check((await page.getByRole('button', { name: 'Find my device' }).isDisabled()) === !hasBle, `Find my device is ${hasBle ? 'enabled' : 'disabled'} to match this browser's Web Bluetooth`);
    await shot(page, '1-connect');
    await startMock(page);
    check((await page.locator('header .sub').innerText()) === 'REC-MOCK', 'device name shown after pairing');
    await page.locator('.net', { hasText: 'HomeWiFi' }).waitFor();
    check((await page.locator('.net').count()) === 4, 'four networks listed');
    await shot(page, '2-wifi');
    await page.locator('.net', { hasText: 'HomeWiFi' }).click();
    check((await page.inputValue('input[placeholder="Network name"]')) === 'HomeWiFi', 'tapping a network fills the name');
    await page.fill('input[type=password]', 'secret123');
    await page.getByRole('button', { name: 'Next' }).click();
    await page.getByRole('heading', { name: 'Server' }).waitFor();
    const url = await page.inputValue('input[placeholder^="http"]');
    check(url.startsWith('http://') && url.endsWith(':' + port + '/v1'), `server address suggested by the test server (${url})`);
    await page.fill('input[placeholder="Device key from your server"]', 'demo-key');
    await page.fill('input[placeholder^="Optional"]', 'Rumah');
    await shot(page, '3-server');
    await page.getByRole('button', { name: 'Next' }).click();
    await page.getByRole('heading', { name: 'Energy meter' }).waitFor();
    await page.selectOption('select', 'sdm630');
    check((await page.inputValue('input[type=number]')) === '1', 'meter defaults fill the address');
    check((await page.locator('.msg.warn').innerText()).includes('has not been checked on a real meter'), 'unverified-meter warning shown');
    await shot(page, '4-meter');
    await page.getByRole('button', { name: 'Next' }).click();
    await page.getByRole('heading', { name: 'Check and send' }).waitFor();
    await page.getByRole('button', { name: 'Send to the device' }).click();
    await page.getByRole('button', { name: 'Save and finish' }).waitFor({ timeout: 20000 });
    check((await page.locator('.prog li.ok').count()) === 4, 'all four checks ticked');
    await shot(page, '5-online');
    await page.getByRole('button', { name: 'Save and finish' }).click();
    await page.getByRole('heading', { name: 'The device is set up' }).waitFor();
    await shot(page, '6-done');
    check(await noOverflow(page), 'final screen fits the width');
  }

  // ---- flasher card (Web Serial may be missing in headless Chromium; then the card must say so)
  {
    const page = await newPage();
    await page.goto(base);
    await page.locator('summary', { hasText: 'Fresh ESP32' }).click();
    const hasSerial = await page.evaluate(() => 'serial' in navigator);
    if (hasSerial) {
      await page.locator('esp-web-install-button').waitFor({ timeout: 10000 });
      check((await page.locator('esp-web-install-button button[slot=activate]').innerText()).startsWith('Install firmware'), 'flasher button shown with the firmware version');
      check(await page.evaluate(() => !!customElements.get('esp-web-install-button')), 'flasher element registered');
    } else {
      await page.locator('.msg.warn', { hasText: 'Web Serial' }).waitFor({ timeout: 10000 });
      check(true, 'without Web Serial the card explains it');
    }
    const m = await page.evaluate(async () => (await fetch('./firmware/manifest.json')).json());
    check(m.builds[0].parts.length === 4 && m.builds[0].parts[3].offset === 0x10000, 'manifest served with the four flash parts');
    for (const part of m.builds[0].parts) {
      const size = await page.evaluate(async (f) => (await (await fetch('./firmware/' + f)).arrayBuffer()).byteLength, part.path);
      check(size > 1000, `${part.path} is served (${size} bytes)`);
    }
    check(await noOverflow(page), 'flasher card fits the width');
    await shot(page, '0-flasher');
  }

  // ---- input checks
  {
    const page = await newPage();
    await page.goto(base);
    await page.locator('summary', { hasText: 'simulated' }).click();
    await page.getByRole('button', { name: 'Start with the simulated device' }).click();
    await page.getByRole('heading', { name: 'Wi-Fi' }).waitFor();         // the code field was empty: the page filled 123456
    await page.locator('.net', { hasText: 'HomeWiFi' }).waitFor();
    await page.getByRole('button', { name: 'Next' }).click();
    check((await page.locator('.msg.bad').innerText()).includes('Choose or type'), 'Wi-Fi step refuses an empty network name');
    await page.fill('input[placeholder="Network name"]', 'Cafe');
    await page.fill('input[type=password]', 'short');
    await page.getByRole('button', { name: 'Next' }).click();
    check((await page.locator('.msg.bad').innerText()).includes('8 to 63'), 'short Wi-Fi password refused');
    await page.fill('input[type=password]', 'longenough1');
    await page.getByRole('button', { name: 'Next' }).click();
    await page.getByRole('button', { name: 'Next' }).click();
    check((await page.locator('.msg.bad li').count()) >= 1, 'server step lists what is missing');
    await page.fill('input[placeholder="Device key from your server"]', 'demo-key');
    await page.fill('input[placeholder^="http"]', 'ftp://nope');
    await page.getByRole('button', { name: 'Next' }).click();
    check((await page.locator('.msg.bad').innerText()).includes('http:// or https://'), 'non-http address refused');
    await page.fill('input[placeholder^="http"]', 'http://192.168.1.20:8787/v1');
    await page.locator('summary', { hasText: 'Admin PIN' }).click();
    await page.fill('input[placeholder="6 digits, or leave empty"]', '123456');
    await page.fill('input[placeholder="Type it again"]', '654321');
    await page.getByRole('button', { name: 'Next' }).click();
    check((await page.locator('.msg.bad').innerText()).includes('do not match'), 'mismatched PINs refused');
  }

  // ---- failure and recovery
  for (const [scenario, expect, backTo] of [['wrong-wifi-password', 'Wrong password', 'Change Wi-Fi settings'], ['key-rejected', 'does not accept this device key', 'Change server settings']]) {
    const page = await newPage();
    await startMock(page, scenario);
    await page.locator('.net', { hasText: 'HomeWiFi' }).click();
    await page.fill('input[type=password]', 'secret123');
    await page.getByRole('button', { name: 'Next' }).click();
    await page.fill('input[placeholder="Device key from your server"]', 'demo-key');
    await page.getByRole('button', { name: 'Next' }).click();
    await page.getByRole('button', { name: 'Next' }).click();
    await page.getByRole('button', { name: 'Send to the device' }).click();
    await page.getByRole('button', { name: backTo }).waitFor({ timeout: 20000 });
    check((await page.locator('.msg.bad').innerText()).includes(expect), `${scenario}: failure explained`);
    check((await page.locator('.prog li.fail').count()) === 1, `${scenario}: the failing check is marked`);
    await shot(page, `fail-${scenario}`);
    await page.getByRole('button', { name: 'Try again with the same settings' }).click();
    await page.getByRole('button', { name: 'Save and finish' }).waitFor({ timeout: 20000 });
    check(true, `${scenario}: retry reaches online`);
  }

  // ---- wrong pairing code
  {
    const page = await newPage();
    await page.goto(base);
    await page.locator('summary', { hasText: 'simulated' }).click();
    await page.fill('input.code', '000000');
    await page.getByRole('button', { name: 'Start with the simulated device' }).click();
    await page.locator('.msg.bad').waitFor({ timeout: 10000 });          // the simulated device expects 123456
    check((await page.locator('.msg.bad').innerText()).includes('pairing code is wrong'), 'wrong pairing code explained');
    check((await page.getByRole('heading', { name: 'Connect to the device' }).count()) === 1, 'stays on the connect screen');
    await page.fill('input.code', '123456');
    await page.getByRole('button', { name: 'Start with the simulated device' }).click();
    await page.getByRole('heading', { name: 'Wi-Fi' }).waitFor();
    check(true, 'the right code then works');
  }
} catch (e) {
  console.log('FAIL  ' + (e?.message ?? e).split('\n')[0]); failures++;
}

check(problems.length === 0, 'no console errors or page errors' + (problems.length ? ': ' + problems.join(' | ') : ''));
await browser.close();
await srv.close();
console.log(failures ? `\n${failures} check(s) failed` : '\nall checks passed');
process.exit(failures ? 1 : 0);
