import test from 'node:test';
import assert from 'node:assert/strict';
import { homePage, homeCss } from '../home.mjs';

const steps = (n) => Array.from({ length: 8 }, (_, i) => ({ title: `${n} ${i + 1}: Title ${i + 1}`, file: `s${i + 1}-x.html` }));

test('English home page: the ways in, the eight steps and the honest warning', () => {
  const html = homePage('en', { steps: steps('Step') });
  assert.match(html, /<html lang="en">/);
  assert.match(html, /<h1[^>]*>[^<]*wall display/i);
  assert.match(html, /href="handbook\/"[^>]*class="btn primary"|class="btn primary"[^>]*href="handbook\/"/);
  assert.match(html, /href="pair\/"/);
  assert.equal((html.match(/href="handbook\/s\d-x\.html"/g) ?? []).length, 8);
  assert.match(html, />Title 3</, 'the "Step 3:" prefix is dropped, the list is numbered');
  assert.match(html, /Nothing in this project has run on real hardware yet/);
  assert.match(html, /href="handbook\/ref-not-tested\.html"/);
  assert.match(html, /src="assets\/screens\/en-m1-live\.png"/);
  assert.match(html, /href="id\/"[^>]*hreflang="id"/);
  assert.match(html, /href="home\.css"/);
});

test('Indonesian home page lives one folder down and links the Indonesian handbook', () => {
  const html = homePage('id', { steps: steps('Langkah') });
  assert.match(html, /<html lang="id">/);
  assert.match(html, /href="\.\.\/handbook\/id\/"/);
  assert.match(html, /href="\.\.\/handbook\/id\/s1-x\.html"/);
  assert.match(html, /src="\.\.\/assets\/screens\/id-m1-live\.png"/);
  assert.match(html, /Belum ada bagian proyek ini yang dijalankan pada perangkat keras asli/);
  assert.match(html, /href="\.\.\/"[^>]*hreflang="en"/);
  assert.match(html, /href="\.\.\/home\.css"/);
  assert.doesNotMatch(html, /Nothing in this project/);
});

test('the page has one main landmark, a skip link and no empty links', () => {
  for (const lang of ['en', 'id']) {
    const html = homePage(lang, { steps: steps('S') });
    assert.equal((html.match(/<main id="main"/g) ?? []).length, 1);
    assert.match(html, /class="skip"/);
    assert.doesNotMatch(html, /<a [^>]*>\s*<\/a>/);
  }
});

test('home.css carries the shared theme and the page styles', () => {
  const css = homeCss();
  assert.match(css, /--accent:/);
  assert.match(css, /\.hero/);
});

test('the language link names the other language, on both home pages', () => {
  const en = homePage('en', { steps: steps('Step') });
  const id = homePage('id', { steps: steps('Langkah') });
  assert.match(en, /<a class="lang" href="id\/"[^>]*>Bahasa Indonesia<\/a>/);
  assert.match(id, /<a class="lang" href="\.\.\/"[^>]*>English<\/a>/);
});
