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
const STEPS = ['s1-parts.md', 's2-order-board.md', 's3-load-software.md', 's4-server.md', 's5-pair.md'];

// [chapter, sentence that must be in it]
const SAFETY = [
  ['s1-parts.md', 'Mains electricity can kill.'],
  ['s1-parts.md', 'Do not use its numbers for billing.'],
  ['s2-order-board.md', 'has never been built or tested'],
  ['s4-server.md', 'Do not put it on the internet.'],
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
];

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
