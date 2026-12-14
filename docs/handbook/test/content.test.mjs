// What the book itself must say: the shape of each build step, the safety sentences,
// and screen and button names that really exist in the code.
import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { marked } from 'marked';
import { BOOK } from '../book.mjs';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const read = (file) => fs.readFileSync(path.join(root, file), 'utf8');
const sections = (file) => marked.lexer(read(file)).filter((t) => t.type === 'heading' && t.depth === 2).map((t) => t.text);

const STEP_HEADINGS = ['What you need', 'Do this', 'You should see', "If you don't", 'Next'];
const STEPS = ['s1-parts.md', 's2-order-board.md', 's3-load-software.md', 's4-server.md', 's5-pair.md', 's6-check-board.md', 's7-connect-meter.md', 's8-mount.md'];

// [chapter, sentence that must be in it]
const SAFETY = [
  ['s1-parts.md', 'Mains electricity can kill.'],
  ['s1-parts.md', 'Do not use its numbers for billing.'],
  ['s2-order-board.md', 'has never been built or tested'],
  ['s4-server.md', 'Do not put it on the internet.'],
  ['s7-connect-meter.md', 'Never power the display from USB and from J2 at the same time.'],
  ['s7-connect-meter.md', 'It is not a mains safety barrier.'],
  ['s7-connect-meter.md', "Do not open or touch the meter's mains terminals."],
  ['s7-connect-meter.md', 'Mains electricity can kill.'],
  ['how-add-meter.md', 'Only add a meter whose official register table you have read.'],
  ['ref-not-tested.md', 'Nothing in this project has run on real hardware yet.'],
  ['ref-server-api.md', 'Answer `2xx` only when the readings are safely stored.'],
  ['ref-meters.md', 'None has run on a real meter.'],
  ['index.md', 'Nothing in this project has run on real hardware yet.'],
];

// [chapter, name shown in bold, source file that must contain the same name]
const LABELS = [
  ['s3-load-software.md', 'Install firmware', 'app/src/ui/flasher.ts'],
  ['s3-load-software.md', 'Meter not responding', 'src/i18n.cpp'],
  ['s5-pair.md', 'Find my device', 'app/src/ui/main.ts'],
  ['s5-pair.md', 'Scan for networks', 'app/src/ui/main.ts'],
  ['s5-pair.md', 'Send to the device', 'app/src/ui/main.ts'],
  ['s5-pair.md', 'Change Wi-Fi settings', 'app/src/ui/main.ts'],
  ['s5-pair.md', 'Save and finish', 'app/src/ui/main.ts'],
  ['s5-pair.md', 'Display language', 'app/src/ui/main.ts'],
  ['s5-pair.md', "You're connected", 'src/i18n.cpp'],
  ['s5-pair.md', 'The server said no', 'src/i18n.cpp'],
  ['s7-connect-meter.md', 'Meter not responding', 'src/i18n.cpp'],
  ['use-daily.md', 'Re-pair device', 'src/i18n.cpp'],
  ['use-daily.md', 'Reset energy counter', 'src/i18n.cpp'],
  ['use-daily.md', 'Device info', 'src/i18n.cpp'],
  ['use-offline.md', 'Device info', 'src/i18n.cpp'],
  ['use-problems.md', 'Meter not responding', 'src/i18n.cpp'],
  ['s3-load-software.md', 'Continue offline', 'src/i18n.cpp'],
  ['s3-load-software.md', 'ID', 'src/ui/ui.cpp'],
];

// [chapter, name in the code that the reader is told to change, source file]
const CODE_NAMES = [
  ['s7-connect-meter.md', 'METER_RX', 'src/meter.cpp'],
  ['s7-connect-meter.md', 'METER_TX', 'src/meter.cpp'],
];

for (const [file, name, source] of CODE_NAMES) {
  test(`${file} names \`${name}\` as ${source} does`, () => {
    assert.ok(read(file).includes(`\`${name}\``), `${file} does not show ${name}`);
    assert.ok(fs.readFileSync(path.join(root, '..', '..', source), 'utf8').includes(name), `${source} has no ${name}`);
  });
}

for (const [file, label, source] of LABELS) {
  test(`${file} names "${label}" as ${source} does`, () => {
    assert.ok(read(file).includes(`**${label}**`), `${file} does not show **${label}**`);
    assert.ok(fs.readFileSync(path.join(root, '..', '..', source), 'utf8').includes(label), `${source} has no "${label}"`);
  });
}
for (const file of STEPS) {
  test(`${file} has the five step headings`, () => assert.deepEqual(sections(file), STEP_HEADINGS));
}
for (const [file, sentence] of SAFETY) {
  test(`${file} says "${sentence}"`, () => assert.ok(read(file).includes(sentence), `missing in ${file}`));
}

// Technical words used in the build steps: each must be explained in the word list.
const WORDS = ['Baud rate', 'BOM', 'CPL', 'Dashboard', 'DC', 'Device key', 'Firewall', 'Firmware', 'Flashing', 'Gerber', 'Isolated',
  'Level shifter', 'Mains', 'Modbus RTU', 'Node.js', 'Pairing', 'PCB', 'PlatformIO', 'RS-485', 'Serial log', 'Server',
  'Termination', 'Test point', 'Voltage divider'];
test('the word list explains the words used in the steps', () => {
  const words = read('ref-words.md');
  assert.deepEqual(WORDS.filter((w) => !words.includes(`| **${w}`)), []);
});

// ---------------------------------------------------------------------------------------------- Indonesian
const TRANSLATED = BOOK.map((c) => c.file);
const ID_STEP_HEADINGS = ['Yang Anda perlukan', 'Lakukan ini', 'Yang akan Anda lihat', 'Kalau tidak sesuai', 'Selanjutnya'];
// The Indonesian form of each safety sentence.
const ID_SENTENCES = {
  'Mains electricity can kill.': 'Listrik PLN bisa membunuh.',
  'Do not use its numbers for billing.': 'Jangan gunakan angkanya untuk tagihan.',
  'has never been built or tested': 'belum pernah dibuat atau diuji',
  'Do not put it on the internet.': 'Jangan pasang di internet.',
  'Never power the display from USB and from J2 at the same time.': 'Jangan pernah memberi daya layar dari USB dan dari J2 secara bersamaan.',
  'It is not a mains safety barrier.': 'Ini bukan pelindung keselamatan terhadap listrik PLN.',
  "Do not open or touch the meter's mains terminals.": 'Jangan membuka atau menyentuh terminal listrik PLN pada meter.',
  'Only add a meter whose official register table you have read.': 'Tambahkan hanya meter yang tabel register resminya sudah Anda baca.',
  'Nothing in this project has run on real hardware yet.': 'Belum ada bagian proyek ini yang dijalankan pada perangkat keras asli.',
  'Answer `2xx` only when the readings are safely stored.': 'Jawab `2xx` hanya bila data sudah tersimpan dengan aman.',
  'None has run on a real meter.': 'Belum satu pun dijalankan pada meter asli.',
};
// The word the device screen itself shows in Indonesian, from the pairs in src/i18n.cpp.
const i18n = fs.readFileSync(path.join(root, '..', '..', 'src', 'i18n.cpp'), 'utf8');
const onScreen = (english) => i18n.match(new RegExp(`\\{"${english.replace(/[.*+?^${}()|[\]\\]/g, '\\$&')}",\\s*"([^"]*)"\\}`))?.[1];

for (const file of STEPS) {
  test(`id/${file} has the five step headings`, () => assert.deepEqual(sections(`id/${file}`), ID_STEP_HEADINGS));
}
for (const [file, english] of SAFETY.filter(([file]) => TRANSLATED.includes(file))) {
  const sentence = ID_SENTENCES[english];
  test(`id/${file} says "${sentence}"`, () => assert.ok(sentence && read(`id/${file}`).includes(sentence), `missing in id/${file}`));
}
for (const [file, label, source] of LABELS.filter(([file]) => TRANSLATED.includes(file))) {
  // Device screen names are shown as the screen shows them. The web page is English only.
  const shown = source === 'src/i18n.cpp' ? onScreen(label) : label;
  test(`id/${file} names "${shown}"`, () => assert.ok(shown && read(`id/${file}`).includes(`**${shown}**`), `id/${file} does not show **${shown}**`));
}
for (const [file, name] of CODE_NAMES.filter(([file]) => TRANSLATED.includes(file))) {
  test(`id/${file} names \`${name}\``, () => assert.ok(read(`id/${file}`).includes(`\`${name}\``)));
}

const ID_WORDS = ['Baud rate', 'BOM', 'CPL', 'Dasbor', 'DC', 'Firewall', 'Firmware', 'Flashing', 'Gerber', 'Kunci perangkat',
  'Level shifter', 'Listrik PLN', 'Log serial', 'Modbus RTU', 'Node.js', 'Pairing', 'PCB', 'Pembagi tegangan', 'PlatformIO', 'RS-485',
  'Server', 'Terisolasi', 'Terminasi', 'Test point'];
test('the Indonesian word list explains the words used in the Indonesian steps', () => {
  const words = read('id/ref-words.md');
  assert.deepEqual(ID_WORDS.filter((w) => !words.includes(`| **${w}`)), []);
});

// ------------------------------------------------------------------------- what a first builder must not miss
// [chapter, English phrase, Indonesian phrase]
const MUST_SAY = [
  ['s1-parts.md', 'ask a qualified electrician', 'teknisi listrik yang berkompeten'],
  ['s1-parts.md', '**P1** and **P3**', '**P1** dan **P3**'],
  ['s1-parts.md', 'phone charger', 'engisi daya ponsel'],
  ['s2-order-board.md', '24 V from a power supply', '24 V dari catu daya'],
  ['s3-load-software.md', 'Neither way has been tried on a real board', 'Kedua cara ini belum pernah dicoba pada papan asli'],
  ['s3-load-software.md', 'Step 7 replaces the pretend meter', 'Langkah 7 mengganti meter tiruan'],
  ['s3-load-software.md', 'only happens when this box is ticked', 'hanya terjadi kalau kotak itu dicentang'],
  ['s3-load-software.md', 'settings stay unless you erase', 'tetap ada kecuali papan dihapus'],
  ['s3-load-software.md', 'switch the board off and on', 'matikan lalu nyalakan lagi papannya'],
  ['s4-server.md', 'Open a terminal in the project folder', 'Buka terminal di folder proyek'],
  ['s4-server.md', 'Unzip the download', 'Ekstrak unduhan'],
  ['s4-server.md', '`set PORT=9000`', '`set PORT=9000`'],
  ['s4-server.md', 'PORT=9000 npm start', 'PORT=9000 npm start'],
  ['s5-pair.md', 'paste the text the QR code contains', 'tempel teks isi kode QR'],
  ['s5-pair.md', 'You choose your real meter in', 'Anda memilih meter asli Anda di'],
  ['s5-pair.md', 'hello received, no readings yet', 'hello received, no readings yet'],
  ['s5-pair.md', 'saved by itself', 'menyimpan sendiri'],
  ['s5-pair.md', 'macOS or Linux only', 'Hanya macOS atau Linux'],
  ['s7-connect-meter.md', 'ask a qualified electrician', 'teknisi listrik yang berkompeten'],
  ['s7-connect-meter.md', 'Switch the panel off before you open it', 'Matikan panel sebelum membukanya'],
  ['s7-connect-meter.md', '`pio run -t upload`', '`pio run -t upload`'],
  ['s7-connect-meter.md', 'Unplug the USB cable from the screen', 'Cabut kabel USB dari layar'],
  ['s7-connect-meter.md', 'about 5 V', 'sekitar 5 V'],
  ['s7-connect-meter.md', 'still has the pretend-meter software', 'masih memakai perangkat lunak meter tiruan'],
  ['s7-connect-meter.md', 'load the real software again', 'pasang lagi perangkat lunak meter asli'],
  ['s8-mount.md', 'Put the PZEM and its mains terminals in an insulated box', 'Masukkan PZEM dan terminal listrik PLN-nya ke dalam kotak berisolasi'],
  ['use-daily.md', 'take the 5 V wire out of J2', 'lepas kabel 5 V dari J2'],
  ['use-daily.md', 'keeps the PIN', 'tidak menghapus PIN'],
  ['use-problems.md', 'take the 5 V wire out of J2', 'lepas kabel 5 V dari J2'],
  ['use-problems.md', 'load the real software again', 'pasang lagi perangkat lunak meter asli'],
  ['how-pairing.md', 'joins by itself', 'masuk sendiri'],
  ['ref-words.md', 'save the settings now', 'simpan pengaturan sekarang'],
  ['ref-meters.md', 'believable, wrong numbers', 'angka salah yang terlihat masuk akal'],
  ['ref-not-tested.md', 'believable, wrong numbers', 'angka salah yang terlihat masuk akal'],
  ['ref-not-tested.md', 'show as a meter fault', 'muncul sebagai gangguan meter'],
  ['ref-meters.md', 'and then shows **Meter not responding**', 'lalu menampilkan **Meter tidak merespons**'],
  ['s7-connect-meter.md', 'lights stay dark', 'tetap padam'],
  ['s4-server.md', 'Visual Studio Code on macOS or Linux', 'Visual Studio Code di macOS atau Linux'],
  ['s4-server.md', 'not PowerShell', 'bukan PowerShell'],
];
for (const [file, english, indonesian] of MUST_SAY) {
  test(`${file} says "${english}"`, () => assert.ok(read(file).includes(english), `missing in ${file}`));
  test(`id/${file} says "${indonesian}"`, () => assert.ok(read(`id/${file}`).includes(indonesian), `missing in id/${file}`));
}

// A sentence the device or the page shows is text on a screen, not a code word.
for (const [file, english] of [['s5-pair.md', 'Network not found'], ['s5-pair.md', 'Wrong password, or the network is out of range']]) {
  test(`${file} quotes "${english}" as a screen message`, () => {
    assert.ok(read(file).includes(english), `missing in ${file}`);
    assert.ok(!read(file).includes(`\`${english}\``), `shown as a code word in ${file}`);
  });
  test(`id/${file} quotes "${english}" the way the screen shows it`, () => {
    const shown = onScreen(english);
    assert.ok(shown && read(`id/${file}`).includes(shown), `id/${file} does not show ${shown}`);
    assert.ok(!read(`id/${file}`).includes(`\`${shown}\``), `shown as a code word in id/${file}`);
  });
}

// Every name the reader is told to press or open must exist: in this project's code, or in the other program named here.
const EXTERNAL = new Set([
  'Extensions', 'File', 'Open Folder', 'Terminal', 'New Terminal', 'Open in Terminal', // Visual Studio Code and file managers
  'Install REC energy monitor', 'Erase device', 'Next', 'Install', // the installer window of ESP Web Tools
]);
const walk = (dir) => fs.readdirSync(dir, { withFileTypes: true })
  .flatMap((e) => (e.isDirectory() ? walk(path.join(dir, e.name)) : [path.join(dir, e.name)]));
const repo = path.join(root, '..', '..');
const STRINGS = new Set([...walk(path.join(repo, 'app', 'src')), path.join(repo, 'src', 'i18n.cpp'), path.join(repo, 'src', 'ui', 'ui.cpp')]
  .flatMap((file) => [...fs.readFileSync(file, 'utf8').matchAll(/'((?:[^'\\\n]|\\.)*)'|"((?:[^"\\\n]|\\.)*)"|`((?:[^`\\]|\\.)*)`/g)])
  .map((m) => (m[1] ?? m[2] ?? m[3]).replace(/\$\{[^}]*\}/g, '').trim()));
const VERBS = { '': 'Tap|Press|Click|Open|Choose|Under|Tick|Toggle', 'id/': 'Ketuk|Tekan|Klik|Buka|Pilih|Pada|Centang' };
const AND_THEN = /^(?:\s*\([^)]*\))?\s*(?:,\s*(?:then|lalu)?|then|lalu|and|dan|or|atau)\s*\*\*([^*]+)\*\*/i;
const pressed = (text, lang) => [...text.matchAll(new RegExp(`\\b(?:${VERBS[lang]})\\s+(?:the\\s+)?\\*\\*([^*]+)\\*\\*`, 'gi'))].flatMap((m) => {
  const names = [m[1]];
  let rest = text.slice(m.index + m[0].length);
  for (let more = rest.match(AND_THEN); more; more = rest.match(AND_THEN)) { names.push(more[1]); rest = rest.slice(more[0].length); }
  return names;
});

test('the check for button names sees every name in a chain', () => {
  assert.deepEqual(pressed('Tap **Send it now**, then **Go** (run it) or **Stop**. The **Live** screen.', ''), ['Send it now', 'Go', 'Stop']);
  assert.deepEqual(pressed('Ketuk **Kirim**, lalu **Ulangi**.', 'id/'), ['Kirim', 'Ulangi']);
  assert.ok(!STRINGS.has('Send it now') && !EXTERNAL.has('Send it now'));
  assert.ok(STRINGS.has('Find my device') && STRINGS.has('Install firmware'));
});

for (const lang of ['', 'id/']) {
  test(`${lang || 'en/'}: every button and menu name the reader presses exists`, () => {
    const unknown = BOOK.flatMap((c) => pressed(read(lang + c.file), lang).map((name) => [c.file, name]))
      .filter(([, name]) => !STRINGS.has(name) && !EXTERNAL.has(name));
    assert.deepEqual(unknown, []);
  });
}

// "mencolok" means "conspicuous"; plugging a cable in is "mencolokkan".
test('the Indonesian book never says "mencolok" for plugging in', () => {
  assert.deepEqual(BOOK.filter((c) => /mencolok\b/i.test(read(`id/${c.file}`))).map((c) => c.file), []);
});
