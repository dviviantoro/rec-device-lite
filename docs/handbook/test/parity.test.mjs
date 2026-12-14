// Tests for the checks that keep the Indonesian book in step with the English one.
import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { LANGS } from '../book.mjs';
import { load, checkLinks, checkParity, checkMissing, unwritten } from '../check.mjs';

const EN = `# Title

Text with \`IO35\` and 24 V. See [site](https://example.com) and [next](b.md).

> Warning.

| A | B |
|---|---|
| 1 | 2 |

## Part

\`\`\`bash
pio run   # build it
\`\`\`

\`\`\`output
REC test server
\`\`\`

![s](../screens/en-x.png)
`;

const ID = `# Judul

Teks dengan \`IO35\` dan 24 V. Lihat [situs](https://example.com) dan [lanjut](b.md).

> Peringatan.

| A | B |
|---|---|
| 1 | 2 |

## Bagian

\`\`\`bash
pio run   # bangun
\`\`\`

\`\`\`output
REC test server
\`\`\`

![s](../../screens/en-x.png)
`;

/** A one-chapter book in both languages, in a temporary folder. */
function pair(id = ID, extra = []) {
  const repo = fs.mkdtempSync(path.join(os.tmpdir(), 'hb-'));
  const root = path.join(repo, 'book');
  for (const [name, text] of [['book/a.md', EN], ['book/id/a.md', id], ['screens/en-x.png', 'p'], ...extra]) {
    fs.mkdirSync(path.dirname(path.join(repo, name)), { recursive: true });
    fs.writeFileSync(path.join(repo, name), text);
  }
  return { root, docs: load(root, [{ file: 'a.md' }], LANGS) };
}

const problems = (id, extra) => {
  const p = pair(id, extra);
  return checkParity(p.docs, p.root).join('\n');
};

/** The Indonesian chapter with one thing changed. */
function changed(from, to) {
  assert.ok(ID.includes(from), `the fixture has no "${from}"`);
  return ID.replace(from, to);
}

test('a matching pair has no problems', () => {
  assert.equal(problems(ID), '');
});

const cases = [
  ['a different command', 'pio run   # bangun', 'pio run -e sim   # bangun', /id\/a\.md: commands/],
  ['different program output', 'REC test server', 'Server uji REC', /id\/a\.md: output/],
  ['a missing code word', '`IO35`', 'IO35', /id\/a\.md: code words/],
  ['a different number', '24 V', '12 V', /id\/a\.md: numbers/],
  ['a missing warning', '> Peringatan.', 'Peringatan.', /id\/a\.md: warnings/],
  ['a missing table row', '| 1 | 2 |\n', '', /id\/a\.md: table rows/],
  ['a different heading level', '## Bagian', '### Bagian', /id\/a\.md: headings/],
  ['a different web address', 'https://example.com', 'https://example.org', /id\/a\.md: web addresses/],
  ['a missing picture', '![s](../../screens/en-x.png)', '', /id\/a\.md: pictures/],
  ['a link into the English book', '(b.md)', '(../b.md)', /id\/a\.md: links to an English chapter/],
];
for (const [name, from, to, message] of cases) {
  test(`${name} is reported`, () => assert.match(problems(changed(from, to)), message));
}

test('an English screen is reported when the Indonesian one exists', () => {
  const extra = [['screens/id-x.png', 'p']];
  assert.match(problems(ID, extra), /Indonesian picture/);
  assert.equal(problems(changed('en-x.png', 'id-x.png'), extra), '');
});

test('the pairing screens need the Indonesian pictures too: the language can be chosen on them', () => {
  for (const name of ['en-p1-pair.png', 'en-p2-connected.png']) {
    const extra = [[`screens/${name}`, 'p'], [`screens/id-${name.slice(3)}`, 'p']];
    assert.match(problems(ID.replace('en-x.png', name), extra), /use the Indonesian picture/);
  }
});

test('a ready language with a missing chapter fails', () => {
  const { docs } = pair();
  const entries = [{ file: 'a.md' }, { file: 'b.md' }];
  const ready = (idReady) => LANGS.map((l) => (l.code === 'id' ? { ...l, ready: idReady } : l));
  assert.match(checkMissing(docs, entries, ready(true)).join('\n'), /id\/b\.md: missing translation/);
  assert.doesNotMatch(checkMissing(docs, entries, ready(false)).join('\n'), /id\//);
  assert.match(checkMissing(docs, entries, ready(false)).join('\n'), /^b\.md: listed in book\.mjs but missing/);
});

test('a link to a chapter still to be translated is allowed only while the language is unpublished', () => {
  const { root } = pair(ID, [['book/b.md', '# B\n']]);
  const entries = [{ file: 'a.md' }, { file: 'b.md' }];
  const published = (codes) => LANGS.map((l) => ({ ...l, ready: codes.includes(l.code) }));
  const docs = load(root, entries, published(['en', 'id']));
  assert.deepEqual(checkLinks(docs, root, unwritten(entries, published(['en']))), []);
  assert.deepEqual(checkLinks(docs, root, unwritten(entries, published(['en', 'id']))), ['id/a.md: broken link "b.md"']);
});

/** A one-chapter book in both languages, with the given file name and texts. */
function chapter(file, en, id) {
  const repo = fs.mkdtempSync(path.join(os.tmpdir(), 'hb-'));
  const root = path.join(repo, 'book');
  fs.mkdirSync(path.join(root, 'id'), { recursive: true });
  fs.writeFileSync(path.join(root, file), en);
  fs.writeFileSync(path.join(root, 'id', file), id);
  return checkParity(load(root, [{ file }], LANGS), root).join('\n');
}

const table = (...rows) => `# T\n\n| A | B |\n|---|---|\n${rows.map((r) => `| ${r[0]} | ${r[1]} |`).join('\n')}\n`;

test('pins swapped between two cells of a row are reported', () => {
  const en = table(['`IO22` sends', '`IO35` receives']);
  assert.match(chapter('a.md', en, table(['`IO35` kirim', '`IO22` terima'])), /id\/a\.md: table 1/);
  assert.equal(chapter('a.md', en, table(['`IO22` kirim', '`IO35` terima'])), '');
});

test('limits swapped between two rows are reported', () => {
  const en = table(['5V', '4.8 to 5.1 V'], ['3V3', '3.2 to 3.4 V']);
  assert.match(chapter('a.md', en, table(['5V', '3.2 sampai 3.4 V'], ['3V3', '4.8 sampai 5.1 V'])), /id\/a\.md: table 1/);
});

test('values swapped between two list items are reported', () => {
  const en = '# T\n\n1. Put `A` on 5 V.\n2. Put `B` on 3 V.\n';
  assert.match(chapter('a.md', en, '# T\n\n1. Pasang `B` ke 5 V.\n2. Pasang `A` ke 3 V.\n'), /id\/a\.md: list item 1/);
  assert.equal(chapter('a.md', en, '# T\n\n1. Ke 5 V, pasang `A`.\n2. Ke 3 V, pasang `B`.\n'), '');
});

test('the word list may be sorted in its own language, but its rows must still match', () => {
  const en = table(['`A`', '9600'], ['`B`', '230']);
  assert.equal(chapter('ref-words.md', en, table(['`B`', '230'], ['`A`', '9600'])), '');
  assert.match(chapter('ref-words.md', en, table(['`B`', '9600'], ['`A`', '230'])), /id\/ref-words\.md: table 1/);
});
