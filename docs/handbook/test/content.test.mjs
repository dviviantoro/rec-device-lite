// What the book itself must say: the shape of each build step, the safety sentences,
// and screen and button names that really exist in the code.
import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { marked } from 'marked';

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
  ['s5-pair.md', "You're connected", 'src/i18n.cpp'],
  ['s5-pair.md', 'The server said no', 'src/i18n.cpp'],
  ['s7-connect-meter.md', 'Meter not responding', 'src/i18n.cpp'],
  ['use-daily.md', 'Re-pair device', 'src/i18n.cpp'],
  ['use-daily.md', 'Reset energy counter', 'src/i18n.cpp'],
  ['use-daily.md', 'Device info', 'src/i18n.cpp'],
  ['use-offline.md', 'Device info', 'src/i18n.cpp'],
  ['use-problems.md', 'Meter not responding', 'src/i18n.cpp'],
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
