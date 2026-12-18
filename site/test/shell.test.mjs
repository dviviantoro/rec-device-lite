import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { header, words } from '../shell.mjs';

test('the top bar links home, handbook and the pairing tool from any depth', () => {
  const html = header({ root: '../../', lang: 'en', current: 'handbook' });
  assert.match(html, /href="\.\.\/\.\.\/handbook\/"[^>]*aria-current="page"/);
  assert.match(html, /href="\.\.\/\.\.\/pair\/"/);
  assert.match(html, /nav aria-label="Site"><a href="\.\.\/\.\.\/">Home/);
});

test('the Indonesian bar goes to the Indonesian home page and handbook', () => {
  const html = header({ root: '../', lang: 'id', current: 'home' });
  assert.match(html, /href="\.\.\/id\/"[^>]*aria-current="page">Beranda/);
  assert.match(html, /href="\.\.\/handbook\/id\/">Buku panduan/);
  assert.match(html, /href="\.\.\/pair\/">Pasangkan</);
});

test('only the current page is marked, and extra links are shown', () => {
  const html = header({ lang: 'en', current: 'pair', extra: '<a class="lang" href="x">Bahasa</a>' });
  assert.equal((html.match(/aria-current/g) ?? []).length, 1);
  assert.match(html, /class="lang"/);
});

test('both languages name every item', () => {
  for (const lang of ['en', 'id']) for (const k of ['brand', 'home', 'handbook', 'pair', 'skip']) assert.ok(words(lang)[k], `${lang}.${k}`);
});

test('the theme keeps light and dark palettes and hazard callouts', () => {
  const css = fs.readFileSync(new URL('../theme.css', import.meta.url), 'utf8');
  assert.match(css, /prefers-color-scheme: dark/);
  assert.match(css, /\.callout\.danger/);
});

test('the bar has a light/dark button that remembers the choice', () => {
  const en = header({ lang: 'en', current: 'home' });
  assert.match(en, /<button[^>]*class="theme"[^>]*aria-label="Switch between light and dark"/);
  assert.match(en, /localStorage/);
  assert.match(en, /data-theme/);
  assert.match(header({ lang: 'id', current: 'home' }), /aria-label="Ganti terang atau gelap"/);
});

test('the theme has an explicit dark and light, and still follows the device when nothing is chosen', () => {
  const css = fs.readFileSync(new URL('../theme.css', import.meta.url), 'utf8');
  assert.match(css, /:root\[data-theme="dark"\]/);
  assert.match(css, /:root:not\(\[data-theme\]\)/);
  assert.match(css, /prefers-color-scheme: dark/);
});
