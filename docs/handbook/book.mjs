// The chapter list, and the words the page template needs in each language.
// BOOK is published. DRAFT is checked but not published: a new book being written.
// `part` starts a new section in the menu. A language is published once `ready` is true.

export const LANGS = [
  {
    code: 'en', dir: '', ready: true,
    t: { name: 'English', brand: 'REC handbook', app: 'Pairing app and flasher', toc: 'On this page', anchor: 'link to this section', chapters: 'Chapters' },
  },
  {
    code: 'id', dir: 'id', ready: false,
    t: { name: 'Bahasa Indonesia', brand: 'Buku panduan REC', app: 'App pairing dan flasher', toc: 'Di halaman ini', anchor: 'tautan ke bagian ini', chapters: 'Daftar bab' },
  },
];

export const BOOK = [
  { file: 'index.md' },
  { file: '10-before-you-start.md', part: { en: 'Part 1: Installing and running it' } },
  { file: '11-flash.md' },
  { file: '12-server.md' },
  { file: '13-pairing.md' },
  { file: '14-meters.md' },
  { file: '15-daily-use.md' },
  { file: '16-offline.md' },
  { file: '17-troubleshooting.md' },
  { file: '20-architecture.md', part: { en: 'Part 2: How it is built' } },
  { file: '21-build-and-test.md' },
  { file: '22-firmware.md' },
  { file: '23-pairing-protocol.md' },
  { file: '24-add-a-meter.md' },
  { file: '25-server-and-app.md' },
  { file: '26-release.md' },
  { file: '27-known-gaps.md' },
  { file: '30-glossary.md', part: { en: 'Reference' } },
];

// The new book, being written. index.md is rewritten when the books are swapped.
const part = (en, id, first, ...rest) => [{ file: first, part: { en, id } }, ...rest.map((file) => ({ file }))];
export const DRAFT = [
  ...part('Build it', 'Rakit', 's1-parts.md', 's2-order-board.md', 's3-load-software.md', 's4-server.md', 's5-pair.md', 's6-check-board.md', 's7-connect-meter.md', 's8-mount.md'),
  ...part('Use it', 'Pakai', 'use-daily.md', 'use-offline.md', 'use-problems.md'),
  ...part('How it works', 'Cara kerjanya', 'how-overview.md', 'how-build-test.md', 'how-firmware.md', 'how-pairing.md', 'how-add-meter.md', 'how-server-web.md', 'how-release.md'),
  ...part('Reference', 'Referensi', 'ref-meters.md', 'ref-server-api.md', 'ref-not-tested.md', 'ref-words.md'),
];
