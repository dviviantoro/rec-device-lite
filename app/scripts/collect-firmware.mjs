// Copies the PlatformIO build into public/firmware and writes the ESP Web Tools manifest next to it.
//   node scripts/collect-firmware.mjs <pio build dir> <boot_app0.bin> [out dir] [version]
// Offsets are those of the Arduino "huge_app" layout this project uses (platformio.ini: board_build.partitions).
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

export const PARTS = [
  { file: 'bootloader.bin', offset: 0x1000 },
  { file: 'partitions.bin', offset: 0x8000 },
  { file: 'boot_app0.bin', offset: 0xe000 },
  { file: 'firmware.bin', offset: 0x10000 },
];

export function makeManifest(version) {
  return {
    name: 'REC energy monitor',
    version,
    new_install_prompt_erase: true,        // a fresh device has nothing to keep, and old settings would confuse pairing
    builds: [{ chipFamily: 'ESP32', parts: PARTS.map((p) => ({ path: p.file, offset: p.offset })) }],
  };
}

export function collect(buildDir, bootApp0, outDir, version) {
  const src = { 'bootloader.bin': path.join(buildDir, 'bootloader.bin'), 'partitions.bin': path.join(buildDir, 'partitions.bin'),
    'boot_app0.bin': bootApp0, 'firmware.bin': path.join(buildDir, 'firmware.bin') };
  for (const [name, p] of Object.entries(src)) {
    if (!fs.existsSync(p)) throw new Error(`missing ${name}: ${p}`);
    if (fs.statSync(p).size === 0) throw new Error(`${name} is empty`);
  }
  fs.rmSync(outDir, { recursive: true, force: true });
  fs.mkdirSync(outDir, { recursive: true });
  for (const [name, p] of Object.entries(src)) fs.copyFileSync(p, path.join(outDir, name));
  fs.writeFileSync(path.join(outDir, 'manifest.json'), JSON.stringify(makeManifest(version), null, 2) + '\n');
}

function versionFromIni(iniPath) {
  const m = /-DFW_VERSION=\\"([^"\\]+)\\"/.exec(fs.readFileSync(iniPath, 'utf8'));
  if (!m) throw new Error('FW_VERSION not found in platformio.ini');
  return m[1];
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  const here = path.dirname(fileURLToPath(import.meta.url));
  const [buildDir, bootApp0, outArg, verArg] = process.argv.slice(2);
  if (!buildDir || !bootApp0) { console.error('usage: collect-firmware.mjs <pio build dir> <boot_app0.bin> [out dir] [version]'); process.exit(2); }
  const out = outArg ?? path.join(here, '..', 'public', 'firmware');
  const version = verArg ?? versionFromIni(path.join(here, '..', '..', 'platformio.ini'));
  collect(buildDir, bootApp0, out, version);
  console.log(`firmware ${version} collected into ${out}`);
}
