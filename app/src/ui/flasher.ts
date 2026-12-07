// "Install the firmware from this page": ESP Web Tools (esptool-js over Web Serial). Desktop Chrome or Edge only.
import { h } from './dom';

const MANIFEST = './firmware/manifest.json';

export function serialProblem(): string | null {
  if (typeof navigator === 'undefined' || !('serial' in navigator)) {
    return 'Flashing needs Web Serial: Chrome or Edge on a computer. Chrome on Android, Safari and Firefox cannot do it. You can still pair from your phone afterwards.';
  }
  if (!globalThis.isSecureContext) return 'Web Serial only works on https:// pages or on localhost.';
  return null;
}

/** The card shown on the first screen. The flasher library is only loaded when the card is opened. */
export function flasherCard(): HTMLElement {
  const body = h('div');
  const card = h('details', { class: 'card' }, h('summary', {}, 'Fresh ESP32? Install the firmware from this page'), body);
  let loaded = false;

  card.addEventListener('toggle', async () => {
    if (!card.open || loaded) return;
    loaded = true;
    const problem = serialProblem();
    if (problem) { body.replaceChildren(h('div', { class: 'msg warn' }, problem)); return; }

    let version = '';
    try {
      const r = await fetch(MANIFEST, { cache: 'no-store' });
      if (!r.ok) throw new Error(String(r.status));
      version = String(((await r.json()) as { version?: unknown }).version ?? '');
    } catch {
      body.replaceChildren(h('div', { class: 'msg warn' }, 'This copy of the page has no firmware files. The published page has them. To add them to a local build, see the app README.'));
      return;
    }

    await import('esp-web-tools/dist/web/install-button.js');
    const btn = document.createElement('esp-web-install-button');
    btn.setAttribute('manifest', MANIFEST);
    const activate = h('button', { class: 'primary', slot: 'activate' }, `Install firmware ${version}`);
    const unsupported = h('div', { class: 'msg warn', slot: 'unsupported' }, 'This browser cannot flash. Use Chrome or Edge on a computer.');
    const notAllowed = h('div', { class: 'msg warn', slot: 'not-allowed' }, 'Flashing needs https:// or localhost.');
    btn.append(activate, unsupported, notAllowed);
    body.replaceChildren(
      h('p', { class: 'lead' }, `Connect the board with a USB cable that carries data, then press the button and pick its serial port. This erases everything on the device, including saved settings. Firmware ${version}.`),
      btn,
      h('p', { class: 'hint' }, 'If it cannot connect, hold the BOOT button while it tries, and check the cable. When it finishes the device restarts into pairing mode: continue above with Find my device.'),
    );
  });
  return card;
}
