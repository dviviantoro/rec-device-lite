// Assembles the whole site: the home pages, the pairing tool in pair/, the handbook in handbook/.
//   node site/build.mjs <pairing build folder> <output folder>
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { BOOK, LANGS } from '../docs/handbook/book.mjs';
import { buildSite as buildBook } from '../docs/handbook/build.mjs';
import { load } from '../docs/handbook/check.mjs';
import { header } from './shell.mjs';
import { homePage, homeCss } from './home.mjs';
import { checkSite } from './check-site.mjs';

const here = path.dirname(fileURLToPath(import.meta.url));
const PLACEHOLDER = '<!--site-header-->';
const FAVICON = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 32"><rect width="32" height="32" rx="8" fill="#00775f"/><path d="M18.2 5 8.5 18h6.3l-1.5 9 9.7-13.2h-6.3z" fill="#fff"/></svg>\n';

export function assemble({ appDist, out, repoRoot = path.resolve(here, '..') }) {
  const pairHtml = fs.readFileSync(path.join(appDist, 'index.html'), 'utf8');
  if (!pairHtml.includes(PLACEHOLDER)) throw new Error(`${appDist}/index.html has no ${PLACEHOLDER} for the top bar`);

  fs.rmSync(out, { recursive: true, force: true });
  fs.cpSync(appDist, path.join(out, 'pair'), { recursive: true, filter: (src) => path.basename(src) !== 'handbook' });
  fs.writeFileSync(path.join(out, 'pair', 'index.html'), pairHtml.replace(PLACEHOLDER, header({ root: '../', lang: 'en', current: 'pair' })));

  const root = path.join(repoRoot, 'docs', 'handbook');
  const ready = LANGS.filter((l) => l.ready);
  buildBook(path.join(out, 'handbook'), { root, repoRoot, book: BOOK, langs: LANGS });

  const docs = load(root, BOOK, ready);
  for (const lang of ready) {
    const steps = BOOK.filter((c) => /^s\d-/.test(c.file)).map((c) => ({ title: docs.get(path.posix.join(lang.dir, c.file)).title, file: c.file.replace(/\.md$/, '.html') }));
    const target = path.join(out, lang.dir, 'index.html');
    fs.mkdirSync(path.dirname(target), { recursive: true });
    fs.writeFileSync(target, homePage(lang.code, { steps }));
    fs.mkdirSync(path.join(out, 'assets', 'screens'), { recursive: true });
    fs.copyFileSync(path.join(repoRoot, 'docs', 'screens', `${lang.code}-m1-live.png`), path.join(out, 'assets', 'screens', `${lang.code}-m1-live.png`));
  }
  fs.writeFileSync(path.join(out, 'home.css'), homeCss());
  fs.writeFileSync(path.join(out, 'favicon.svg'), FAVICON);

  const problems = checkSite(out);
  if (problems.length) throw new Error(`The site has dead links:\n${problems.join('\n')}`);
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  const [appDist, out] = process.argv.slice(2);
  if (!appDist || !out) { console.error('usage: node site/build.mjs <pairing build folder> <output folder>'); process.exit(2); }
  assemble({ appDist: path.resolve(appDist), out: path.resolve(out) });
  console.log(`site built into ${path.resolve(out)}`);
}
