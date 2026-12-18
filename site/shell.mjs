// The top bar shared by the home page, the handbook and the pairing tool.
// `root` is the path from the page to the site root ('', '../', '../../'). Links to folders end in '/'.
const T = {
  en: { brand: 'REC energy monitor', home: 'Home', handbook: 'Handbook', pair: 'Pair device', skip: 'Skip to the content', site: 'Site', theme: 'Switch between light and dark' },
  id: { brand: 'REC energy monitor', home: 'Beranda', handbook: 'Buku panduan', pair: 'Pasangkan', skip: 'Lompat ke isi', site: 'Situs', theme: 'Ganti terang atau gelap' },
};
export const GITHUB = 'https://github.com/dviviantoro/rec-device-lite';

const MARK = '<svg class="mark" viewBox="0 0 32 32" aria-hidden="true"><rect width="32" height="32" rx="8" fill="var(--accent)"/><path d="M18.2 5 8.5 18h6.3l-1.5 9 9.7-13.2h-6.3z" fill="var(--accent-ink)"/></svg>';

const ICONS = '<svg class="moon" viewBox="0 0 24 24" aria-hidden="true"><path d="M20 14.5A8 8 0 0 1 9.5 4a8 8 0 1 0 10.5 10.5z"/></svg><svg class="sun" viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M4.9 4.9l1.4 1.4M17.7 17.7l1.4 1.4M2 12h2M20 12h2M4.9 19.1l1.4-1.4M17.7 6.3l1.4-1.4"/></svg>';
// Runs before the page is drawn: the saved choice wins, otherwise the device setting. Pages without scripts keep the CSS fallback.
const THEME_JS = `(function(){var d=document.documentElement,m=matchMedia('(prefers-color-scheme: dark)'),k='theme',s;
try{s=localStorage.getItem(k)}catch(e){}
function set(v){d.setAttribute('data-theme',v)}
set(s==='light'||s==='dark'?s:m.matches?'dark':'light');
m.addEventListener&&m.addEventListener('change',function(e){var c;try{c=localStorage.getItem(k)}catch(x){}if(c!=='light'&&c!=='dark')set(e.matches?'dark':'light')});
document.querySelector('.theme').addEventListener('click',function(){var n=d.getAttribute('data-theme')==='dark'?'light':'dark';set(n);try{localStorage.setItem(k,n)}catch(e){}})})()`;

/** The words the bar uses, for pages that need the same names. */
export const words = (lang) => T[lang] ?? T.en;

/** current: 'home' | 'handbook' | 'pair'. extra: HTML for the right side (for example a language link). */
export function header({ root = '', lang = 'en', current = '', extra = '' } = {}) {
  const t = words(lang);
  const sub = lang === 'id' ? 'id/' : '';
  const link = (name, href) => `<a href="${href}"${current === name ? ' aria-current="page"' : ''}>${t[name]}</a>`;
  return `<a class="skip" href="#main">${t.skip}</a>
<header class="site-header"><a class="brand" href="${root}${sub}">${MARK}<span>${t.brand}</span></a>
<nav aria-label="${t.site}">${link('home', `${root}${sub}`)}${link('handbook', `${root}handbook/${sub}`)}${link('pair', `${root}pair/`)}</nav>
<div class="tools">${extra}<a href="${GITHUB}">GitHub</a><button type="button" class="theme" aria-label="${t.theme}">${ICONS}</button></div></header>
<script>${THEME_JS}</script>`;
}
