// The home page, in English (site root) and Indonesian (id/). One template, the words are in COPY.
import fs from 'node:fs';
import { header, GITHUB } from './shell.mjs';

const esc = (s) => String(s).replace(/[&<>"]/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));

const COPY = {
  en: {
    title: 'REC energy monitor: a wall display for your electricity meter',
    h1: 'A wall display for your electricity meter',
    lead: 'REC shows power, voltage and energy on a 3.5-inch touch screen. It reads a PZEM sensor or an industrial Modbus meter and sends the readings to your own server over Wi-Fi.',
    read: 'Read the handbook', pair: 'Pair a device',
    notice: 'Early build. Nothing in this project has run on real hardware yet. Expect to fix small things on your first build.', notTested: 'What is not tested',
    screenAlt: 'The Live screen of the device, showing power, voltage, current and energy',
    stepsH: 'Build it, step by step',
    stepsP: 'Eight steps take you from choosing a meter to a mounted display. Each one lists what you need, what to do, what you should see, and what to try when it does not match.',
    waysH: 'Other ways in',
    ways: [
      ['pair', 'Pair a device', 'Send Wi-Fi, server and meter settings from your phone over Bluetooth, or load the firmware from the browser.'],
      ['how-overview.html', 'How it works', 'The firmware, the pairing protocol, the server, and how to add a meter.'],
      ['use-problems.html', 'Fix a problem', 'Tables by symptom, and how to read the serial log.'],
      ['ref-meters.html', 'Meter list', 'Which meters are supported, and how far each can be trusted.'],
    ],
    factsH: 'What it does',
    facts: [
      ['Two ways to measure', 'A PZEM-004T sensor on one circuit, or an industrial meter over RS-485 Modbus, with 11 meter families supported.'],
      ['Works offline', 'Stores about a week of readings and sends them when the network comes back.'],
      ['Your data stays yours', 'Readings go to a server you run. A small test server is included.'],
      ['Two languages', 'English and Bahasa Indonesia, on the screen, in the pairing tool and in the handbook.'],
    ],
    foot: 'This is not a certified measuring instrument. Do not use its numbers for billing.', lang: 'Bahasa Indonesia',
  },
  id: {
    title: 'REC energy monitor: layar dinding untuk meter listrik Anda',
    h1: 'Layar dinding untuk meter listrik Anda',
    lead: 'REC menampilkan daya, tegangan, dan energi di layar sentuh 3,5 inci. Alat ini membaca sensor PZEM atau meter industri Modbus, lalu mengirim datanya ke server Anda sendiri lewat Wi-Fi.',
    read: 'Baca buku panduan', pair: 'Pasangkan perangkat',
    notice: 'Versi awal. Belum ada bagian proyek ini yang dijalankan pada perangkat keras asli. Siapkan diri memperbaiki hal kecil pada rakitan pertama.', notTested: 'Apa yang belum diuji',
    screenAlt: 'Layar Langsung pada perangkat, menampilkan daya, tegangan, arus, dan energi',
    stepsH: 'Rakit langkah demi langkah',
    stepsP: 'Delapan langkah membawa Anda dari memilih meter sampai layar terpasang. Setiap langkah memuat apa yang diperlukan, apa yang dilakukan, apa yang akan terlihat, dan apa yang dicoba kalau hasilnya berbeda.',
    waysH: 'Jalan masuk lain',
    ways: [
      ['pair', 'Pasangkan perangkat', 'Kirim pengaturan Wi-Fi, server, dan meter dari ponsel lewat Bluetooth, atau pasang firmware dari browser.'],
      ['how-overview.html', 'Cara kerjanya', 'Firmware, protokol pairing, server, dan cara menambah meter.'],
      ['use-problems.html', 'Mengatasi masalah', 'Tabel menurut gejala, dan cara membaca log serial.'],
      ['ref-meters.html', 'Daftar meter', 'Meter apa saja yang didukung, dan seberapa bisa dipercaya.'],
    ],
    factsH: 'Apa yang dilakukannya',
    facts: [
      ['Dua cara mengukur', 'Sensor PZEM-004T pada satu jalur listrik, atau meter industri lewat RS-485 Modbus, dengan 11 keluarga meter didukung.'],
      ['Tetap jalan saat offline', 'Menyimpan data sekitar seminggu dan mengirimnya saat jaringan kembali.'],
      ['Data tetap milik Anda', 'Data dikirim ke server yang Anda jalankan. Server uji kecil sudah disertakan.'],
      ['Dua bahasa', 'Bahasa Inggris dan Bahasa Indonesia, di layar, di alat pairing, dan di buku panduan.'],
    ],
    foot: 'Alat ini bukan alat ukur bersertifikat. Jangan gunakan angkanya untuk tagihan.', lang: 'English',
  },
};

/** steps: [{ title, file }] the eight build chapters (file is the .html name inside the handbook). */
export function homePage(lang, { steps }) {
  const c = COPY[lang];
  const id = lang === 'id';
  const root = id ? '../' : '';
  const book = `${root}handbook/${id ? 'id/' : ''}`;
  const way = (target) => (/^(pair)$/.test(target) ? `${root}pair/` : `${book}${target}`);
  const other = `<a class="lang" href="${id ? '../' : 'id/'}" hreflang="${id ? 'en' : 'id'}" lang="${id ? 'en' : 'id'}">${COPY[id ? 'en' : 'id'].lang}</a>`;
  const list = steps.map((s) => `<li><a href="${book}${s.file}">${esc(s.title.replace(/^[^:]+\d+:\s*/, ''))}</a></li>`).join('');
  return `<!doctype html>
<html lang="${lang}"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="color-scheme" content="light dark"><title>${esc(c.title)}</title>
<link rel="icon" href="${root}favicon.svg" type="image/svg+xml"><link rel="stylesheet" href="${root}home.css"></head>
<body>
${header({ root, lang, current: 'home', extra: other })}
<main id="main">
<section class="hero wrap">
<div class="hero-text"><h1>${esc(c.h1)}</h1><p class="lead">${esc(c.lead)}</p>
<div class="actions"><a class="btn primary" href="${book}">${esc(c.read)}</a><a class="btn" href="${root}pair/">${esc(c.pair)}</a></div></div>
<figure class="device"><img src="${root}assets/screens/${lang}-m1-live.png" width="320" height="480" alt="${esc(c.screenAlt)}"></figure>
</section>
<div class="wrap"><p class="callout">${esc(c.notice)} <a href="${book}ref-not-tested.html">${esc(c.notTested)}</a></p></div>
<section class="wrap build"><div><h2>${esc(c.stepsH)}</h2><p>${esc(c.stepsP)}</p></div><ol class="steps">${list}</ol></section>
<section class="wrap ways"><h2>${esc(c.waysH)}</h2><ul>${c.ways.map(([to, name, text]) => `<li><a href="${way(to)}">${esc(name)}</a><span>${esc(text)}</span></li>`).join('')}</ul></section>
<section class="wrap facts"><h2>${esc(c.factsH)}</h2><dl>${c.facts.map(([k, v]) => `<div><dt>${esc(k)}</dt><dd>${esc(v)}</dd></div>`).join('')}</dl></section>
</main>
<footer class="wrap foot"><p>${esc(c.foot)}</p><p><a href="${GITHUB}">GitHub</a></p></footer>
</body></html>
`;
}

const HOME_CSS = `
.wrap { max-width: 1120px; margin: 0 auto; padding-inline: 24px; }
.hero { display: grid; grid-template-columns: minmax(0, 1.15fr) minmax(0, 0.85fr); gap: 48px; align-items: center; padding-top: 72px; padding-bottom: 56px; }
.hero h1 { font-size: clamp(2.3rem, 5.2vw, 3.7rem); line-height: 1.06; letter-spacing: -0.035em; margin: 0 0 20px; font-weight: 720; max-width: 14ch; }
.lead { font-size: 1.15rem; line-height: 1.6; color: var(--muted); max-width: 54ch; margin: 0 0 30px; }
.actions { display: flex; flex-wrap: wrap; gap: 12px; }
.device { margin: 0; justify-self: center; padding: 12px; border-radius: 34px; background: linear-gradient(160deg, #2b323b, #0f1317); box-shadow: var(--shadow), 0 30px 60px rgb(0 0 0 / 18%); }
.device img { display: block; width: min(100%, 270px); height: auto; border-radius: 24px; }
.wrap > .callout { margin: 0 auto 64px; }
.build { display: grid; grid-template-columns: minmax(0, 0.9fr) minmax(0, 1.1fr); gap: 48px; padding-top: 24px; padding-bottom: 72px; }
h2 { font-size: 1.7rem; margin: 0 0 12px; }
.build p { color: var(--muted); max-width: 46ch; margin: 0; }
.steps { margin: 0; padding: 0; list-style: none; counter-reset: s; border-top: 1px solid var(--line); }
.steps li { counter-increment: s; border-bottom: 1px solid var(--line); }
.steps a { display: flex; gap: 18px; align-items: baseline; padding: 14px 4px; color: var(--ink); text-decoration: none; font-weight: 550; }
.steps a::before { content: counter(s); flex: none; width: 1.6em; font: 600 1.05rem var(--mono); color: var(--accent); }
.steps a:hover { background: var(--surface-2); }
.ways { padding-bottom: 72px; }
.ways ul { list-style: none; margin: 20px 0 0; padding: 0; display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 0 48px; }
.ways li { display: flex; flex-direction: column; gap: 4px; padding: 18px 0; border-top: 1px solid var(--line); }
.ways li a { font: 650 1.1rem var(--font-display); }
.ways li span { color: var(--muted); max-width: 52ch; }
.facts { padding-bottom: 80px; }
.facts dl { margin: 20px 0 0; display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 28px 48px; }
.facts dt { font: 650 1.05rem var(--font-display); margin-bottom: 4px; }
.facts dd { margin: 0; color: var(--muted); max-width: 52ch; }
.foot { display: flex; justify-content: space-between; gap: 16px; flex-wrap: wrap; padding-top: 24px; padding-bottom: 40px; border-top: 1px solid var(--line); color: var(--muted); font-size: 14px; }
.foot p { margin: 0; }
@media (max-width: 820px) {
  .hero, .build { grid-template-columns: 1fr; gap: 32px; }
  .hero { padding-top: 40px; }
  .device { justify-self: start; }
  .device img { width: 220px; }
  .hero { padding-bottom: 36px; }
  .wrap > .callout { margin-bottom: 48px; }
  .build, .ways { padding-bottom: 56px; }
  .ways ul, .facts dl { grid-template-columns: 1fr; }
  .wrap { padding-inline: 18px; }
}
`;

/** home.css: the shared theme, then the page styles. */
export const homeCss = () => fs.readFileSync(new URL('./theme.css', import.meta.url), 'utf8') + HOME_CSS;
