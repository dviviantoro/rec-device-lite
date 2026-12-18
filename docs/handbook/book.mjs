// The chapter list, and the words the page template needs in each language.
// BOOK is published. DRAFT is checked but not published: a new book being written.
// `part` starts a new section in the menu. A language is published once `ready` is true.

export const LANGS = [
  {
    code: 'en', dir: '', ready: true,
    t: { name: 'English', brand: 'REC handbook', app: 'Pairing app and flasher', shot: 'Show picture', anchor: 'link to this section', chapters: 'Chapters' },
  },
  {
    code: 'id', dir: 'id', ready: true,
    t: { name: 'Bahasa Indonesia', brand: 'Buku panduan REC', app: 'App pairing dan flasher', shot: 'Tampilkan gambar', anchor: 'tautan ke bagian ini', chapters: 'Daftar bab' },
  },
];

const part = (en, id, first, ...rest) => [{ file: first, part: { en, id } }, ...rest.map((file) => ({ file }))];

export const BOOK = [
  { file: 'index.md' },
  ...part('Build it', 'Rakit', 's1-parts.md', 's2-order-board.md', 's3-load-software.md', 's4-server.md', 's5-pair.md', 's6-check-board.md', 's7-connect-meter.md', 's8-mount.md'),
  ...part('Use it', 'Pakai', 'use-daily.md', 'use-offline.md', 'use-problems.md'),
  ...part('How it works', 'Cara kerjanya', 'how-overview.md', 'how-build-test.md', 'how-firmware.md', 'how-pairing.md', 'how-add-meter.md', 'how-server-web.md', 'how-release.md'),
  ...part('Reference', 'Referensi', 'ref-meters.md', 'ref-server-api.md', 'ref-not-tested.md', 'ref-words.md'),
];

// A new book being written goes here: it is checked, not published.
export const DRAFT = [];
