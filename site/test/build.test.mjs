import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { assemble } from '../build.mjs';
import { checkSite } from '../check-site.mjs';

const repoRoot = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..', '..');
const tmp = () => fs.mkdtempSync(path.join(os.tmpdir(), 'site-'));
const write = (dir, name, text) => { const p = path.join(dir, name); fs.mkdirSync(path.dirname(p), { recursive: true }); fs.writeFileSync(p, text); };

test('checkSite reports a dead link, a dead picture and accepts folders and anchors', () => {
  const d = tmp();
  write(d, 'index.html', '<a href="a/">a</a><a href="b.html#x">b</a><a href="https://x.org">x</a><img src="gone.png"><a href="#top">t</a><a href="missing.html">m</a>');
  write(d, 'a/index.html', '<a href="../b.html">ok</a>');
  write(d, 'b.html', '');
  const problems = checkSite(d);
  assert.equal(problems.length, 2, problems.join('\n'));
  assert.match(problems.join('\n'), /gone\.png/);
  assert.match(problems.join('\n'), /missing\.html/);
});

// One real assembly, used by the tests below. The pairing build is faked: a page with the placeholder.
const appDist = tmp();
write(appDist, 'index.html', '<!doctype html><body><!--site-header--><div id="app"></div><script src="./assets/app.js"></script></body>');
write(appDist, 'assets/app.js', '//');
write(appDist, 'firmware/manifest.json', '{}');
const out = tmp();
assemble({ appDist, out, repoRoot });

test('the site has a home page in each language, the pairing tool and the handbook', () => {
  for (const f of ['index.html', 'id/index.html', 'home.css', 'favicon.svg', 'pair/index.html', 'pair/assets/app.js', 'pair/firmware/manifest.json',
    'handbook/index.html', 'handbook/id/index.html', 'assets/screens/en-m1-live.png', 'assets/screens/id-m1-live.png']) {
    assert.ok(fs.existsSync(path.join(out, f)), f);
  }
});

test('the pairing tool gets the shared top bar in place of the placeholder', () => {
  const html = fs.readFileSync(path.join(out, 'pair/index.html'), 'utf8');
  assert.doesNotMatch(html, /<!--site-header-->/);
  assert.match(html, /class="site-header"/);
  assert.match(html, /href="\.\.\/handbook\/"/);
  assert.match(html, /href="\.\.\/pair\/"[^>]*aria-current="page"/);
});

test('every handbook page carries the shared top bar', () => {
  for (const f of ['handbook/index.html', 'handbook/s7-connect-meter.html', 'handbook/id/s7-connect-meter.html']) {
    const html = fs.readFileSync(path.join(out, f), 'utf8');
    assert.match(html, /class="site-header"/, f);
    assert.match(html, /href="\.\.\/pair\/"|href="\.\.\/\.\.\/pair\/"/, f);
  }
});

test('the assembled site has no dead local link or picture', () => assert.deepEqual(checkSite(out), []));

test('the pairing page is not at the root any more: the root is the home page', () => {
  assert.match(fs.readFileSync(path.join(out, 'index.html'), 'utf8'), /A wall display for your electricity meter/);
});

test('a pairing build without the placeholder is refused', () => {
  const bad = tmp();
  write(bad, 'index.html', '<body></body>');
  assert.throws(() => assemble({ appDist: bad, out: tmp(), repoRoot }), /site-header/);
});
