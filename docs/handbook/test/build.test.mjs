// Tests for the handbook build: pictures, two languages, links.
import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { LANGS } from '../book.mjs';
import { load, checkLinks } from '../check.mjs';
import { buildSite } from '../build.mjs';

/** Writes files into a fresh temporary repository. The book is in <repo>/book. */
function fixture(files) {
  const repoRoot = fs.mkdtempSync(path.join(os.tmpdir(), 'hb-'));
  for (const [name, text] of Object.entries(files)) {
    const p = path.join(repoRoot, name);
    fs.mkdirSync(path.dirname(p), { recursive: true });
    fs.writeFileSync(p, text);
  }
  return { repoRoot, root: path.join(repoRoot, 'book'), out: path.join(repoRoot, 'out') };
}
const langs = (idReady) => LANGS.map((l) => (l.code === 'id' ? { ...l, ready: idReady } : l));
const BOOK = [{ file: 'a.md' }];
const build = (f, idReady) => buildSite(f.out, { root: f.root, repoRoot: f.repoRoot, book: BOOK, langs: langs(idReady) });
const html = (f, name) => fs.readFileSync(path.join(f.out, name), 'utf8');

test('missing raw html picture is reported', () => {
  const f = fixture({ 'book/a.md': '# A\n\n<img src="../nope.png" width="10" alt="x">\n' });
  assert.match(checkLinks(load(f.root, BOOK, LANGS), f.root).join('\n'), /nope\.png/);
});

test('pictures are copied into the site', () => {
  const f = fixture({
    'hw/a.png': 'png',
    'book/a.md': '# A\n\n![a](../hw/a.png)\n',
    'book/id/a.md': '# A\n\n<img src="../../hw/a.png" alt="a">\n',
  });
  build(f, true);
  assert.ok(fs.existsSync(path.join(f.out, 'assets/hw/a.png')));
  assert.match(html(f, 'a.html'), /src="assets\/hw\/a\.png"/);
  assert.match(html(f, 'id/a.html'), /src="\.\.\/assets\/hw\/a\.png"/);
});

test('a language that is not ready is not published', () => {
  const f = fixture({ 'book/a.md': '# A\n', 'book/id/a.md': '# A\n' });
  build(f, false);
  assert.equal(fs.existsSync(path.join(f.out, 'id')), false);
  assert.doesNotMatch(html(f, 'a.html'), /href="id\//);
});

test('link to a planned chapter is allowed', () => {
  const f = fixture({ 'book/a.md': '# A\n\n[b](b.md)\n', 'book/id/a.md': '# A\n\n[b](b.md)\n' });
  const docs = load(f.root, BOOK, LANGS);
  assert.deepEqual(checkLinks(docs, f.root, ['b.md']), []);
  assert.match(checkLinks(docs, f.root).join('\n'), /b\.md/);
});

test('ready languages link to each other', () => {
  const f = fixture({ 'book/a.md': '# A\n', 'book/id/a.md': '# A\n' });
  build(f, true);
  assert.match(html(f, 'a.html'), /href="id\/a\.html"/);
  assert.match(html(f, 'id/a.html'), /href="\.\.\/a\.html"/);
  assert.match(html(f, 'id/a.html'), /<html lang="id">/);
});

test('a published chapter that is missing stops the build', () => {
  const f = fixture({ 'book/other.md': '# O\n' });
  assert.throws(() => build(f, false), /a\.md/);
});

test('a wide picture keeps its size in its own scrolling box and opens on its own; a small one is left alone', () => {
  const f = fixture({
    'hw/d.svg': '<svg/>',
    'book/a.md': '# A\n\n<img src="../hw/d.svg" width="700" alt="wide">\n\n<img src="../hw/d.svg" width="170" alt="small">\n\n<img src="../hw/d.svg" width="520" alt="render">\n',
  });
  build(f, false);
  const page = html(f, 'a.html');
  assert.match(page, /<span class="wide"><a href="assets\/hw\/d\.svg"><img src="assets\/hw\/d\.svg" width="700" alt="wide"><\/a><\/span>/);
  assert.equal(page.match(/class="wide"/g).length, 1);
});

test('the header links to the chapter list, which phones show below the chapter', () => {
  const f = fixture({ 'book/a.md': '# A\n', 'book/id/a.md': '# A\n' });
  build(f, true);
  for (const [page, name] of [['a.html', 'Chapters'], ['id/a.html', 'Daftar bab']]) {
    assert.match(html(f, page), new RegExp(`<a class="menu" href="#chapters">${name}</a>`));
    assert.match(html(f, page), /<nav class="side" id="chapters"/);
  }
});

test('every page has the shared site top bar, one level up from the handbook', () => {
  const f = fixture({ 'book/a.md': '# A\n', 'book/id/a.md': '# A\n' });
  build(f, true);
  const en = html(f, 'a.html'), id = html(f, 'id/a.html');
  assert.match(en, /<header class="site-header">/);
  assert.match(en, /href="\.\.\/pair\/"/);
  assert.match(en, /href="\.\.\/handbook\/"[^>]*aria-current="page"/);
  assert.match(id, /href="\.\.\/\.\.\/pair\/"/);
  assert.match(id, /href="\.\.\/\.\.\/handbook\/id\/"[^>]*aria-current="page">Buku panduan/);
  assert.match(en, /<main id="main">/);
  assert.match(en, /<a class="lang"[^>]*hreflang="id"/);
});

test('safety boxes are marked as danger, other quotes are plain notes', () => {
  const f = fixture({
    'book/a.md': '# A\n\n> **Mains electricity can kill.** Switch off.\n\n> A plain note.\n',
    'book/id/a.md': '# A\n\n> **Listrik PLN bisa membunuh.** Matikan.\n',
  });
  build(f, true);
  const en = html(f, 'a.html');
  assert.equal((en.match(/<blockquote class="callout danger">/g) ?? []).length, 1);
  assert.equal((en.match(/<blockquote class="callout">/g) ?? []).length, 1);
  assert.match(html(f, 'id/a.html'), /<blockquote class="callout danger">/);
});

test('the handbook style sheet carries the shared theme', () => {
  const f = fixture({ 'book/a.md': '# A\n' });
  build(f, false);
  const css = fs.readFileSync(path.join(f.out, 'handbook.css'), 'utf8');
  assert.match(css, /--accent:/);
  assert.match(css, /prefers-color-scheme: dark/);
});
