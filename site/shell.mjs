// The top bar shared by the home page, the handbook and the pairing tool.
// `root` is the path from the page to the site root ('', '../', '../../'). Links to folders end in '/'.
const T = {
  en: { brand: 'REC energy monitor', home: 'Home', handbook: 'Handbook', pair: 'Pair device', skip: 'Skip to the content', site: 'Site' },
  id: { brand: 'REC energy monitor', home: 'Beranda', handbook: 'Buku panduan', pair: 'Pasangkan', skip: 'Lompat ke isi', site: 'Situs' },
};
export const GITHUB = 'https://github.com/dviviantoro/rec-device-lite';

const MARK = '<svg class="mark" viewBox="0 0 32 32" aria-hidden="true"><rect width="32" height="32" rx="8" fill="var(--accent)"/><path d="M18.2 5 8.5 18h6.3l-1.5 9 9.7-13.2h-6.3z" fill="var(--accent-ink)"/></svg>';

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
<div class="tools">${extra}<a href="${GITHUB}">GitHub</a></div></header>`;
}
