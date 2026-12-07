import { describe, expect, it } from 'vitest';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
// @ts-expect-error plain .mjs script without types
import { collect, makeManifest, PARTS } from '../scripts/collect-firmware.mjs';

const mk = () => fs.mkdtempSync(path.join(os.tmpdir(), 'fw-'));

describe('firmware manifest for the browser flasher', () => {
  it('uses the huge_app flash layout offsets', () => {
    const m = makeManifest('1.2.3');
    expect(m.version).toBe('1.2.3');
    expect(m.builds[0].chipFamily).toBe('ESP32');
    expect(m.builds[0].parts).toEqual([
      { path: 'bootloader.bin', offset: 0x1000 }, { path: 'partitions.bin', offset: 0x8000 },
      { path: 'boot_app0.bin', offset: 0xe000 }, { path: 'firmware.bin', offset: 0x10000 },
    ]);
    expect(m.new_install_prompt_erase).toBe(true);
  });

  it('matches the partition table of the board (otadata at 0xe000, app at 0x10000)', () => {
    const csv = path.join(process.env.HOME ?? '', '.platformio/packages/framework-arduinoespressif32/tools/partitions/huge_app.csv');
    if (!fs.existsSync(csv)) return;   // PlatformIO not installed here (CI builds the firmware, so the csv exists there)
    const text = fs.readFileSync(csv, 'utf8');
    expect(text).toMatch(/otadata.*0xe000/i);
    expect(text).toMatch(/app0.*0x10000/i);
    expect(PARTS.find((p: { file: string }) => p.file === 'firmware.bin').offset).toBe(0x10000);
  });

  it('collects the four files and the manifest, and refuses a missing or empty file', () => {
    const build = mk(), out = path.join(mk(), 'firmware'), boot = path.join(mk(), 'boot_app0.bin');
    for (const f of ['bootloader.bin', 'partitions.bin', 'firmware.bin']) fs.writeFileSync(path.join(build, f), Buffer.from([1, 2, 3]));
    fs.writeFileSync(boot, Buffer.from([9]));
    collect(build, boot, out, '0.1.0');
    expect(fs.readdirSync(out).sort()).toEqual(['boot_app0.bin', 'bootloader.bin', 'firmware.bin', 'manifest.json', 'partitions.bin']);
    expect(JSON.parse(fs.readFileSync(path.join(out, 'manifest.json'), 'utf8')).version).toBe('0.1.0');
    fs.writeFileSync(path.join(build, 'firmware.bin'), Buffer.alloc(0));
    expect(() => collect(build, boot, out, '0.1.0')).toThrow(/empty/);
    fs.rmSync(path.join(build, 'firmware.bin'));
    expect(() => collect(build, boot, out, '0.1.0')).toThrow(/missing firmware.bin/);
  });
});
