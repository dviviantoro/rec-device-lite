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
