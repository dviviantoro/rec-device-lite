// Builds the handbook (Markdown chapters in this folder) into static HTML, and checks it.
//   node build.mjs [dir]       check, then build into dir (default ./dist)
//   node build.mjs --check     only check
// The chapter list is in book.mjs, the checks are in check.mjs. Links between chapters work both on GitHub
// (Markdown) and on the site (.md becomes .html). Links that leave this folder become links to the repository on
// GitHub. Pictures are copied into the site, under assets/, with their place in the repository.
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { marked } from 'marked';
import { header as siteHeader } from '../../site/shell.mjs';
import { BOOK, DRAFT, LANGS } from './book.mjs';
import { load, checkLinks, checkMissing, checkParity, isExternal, plain, slugger, toPosix, unwritten } from './check.mjs';

const REPO = 'https://github.com/dviviantoro/rec-device-lite/blob/main/';

const SHOWN = 2; // pictures shown open on a page; the rest are folded
const WIDE = 600; // pictures at least this many pixels wide are not shrunk (the 520 px board renders are)
const esc = (s) => String(s).replace(/[&<>"]/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
const outName = (file) => file.replace(/\.md$/, '.html');
const from = (dir, file) => path.posix.relative(dir, file);

function render(d, docs, { root, repoRoot, book, langs, assets }) {
  const lang = langs.find((l) => l.code === d.lang);
  const dir = path.posix.dirname(d.file);
  const up = dir === '.' ? '' : '../';
  const slug = slugger();
  const r = new marked.Renderer();
  r.heading = function ({ tokens, depth }) {
    const text = this.parser.parseInline(tokens);
    const id = slug(plain(tokens));
    return `<h${depth} id="${id}">${text}${depth > 1 ? `<a class="anchor" href="#${id}" aria-label="${esc(lang.t.anchor)}">#</a>` : ''}</h${depth}>\n`;
  };
  r.link = function ({ href, title, tokens }) {
    let url = href;
    if (href && !isExternal(href)) {
      const [rel, anchor] = href.split('#');
      if (!rel) url = `#${anchor}`;
      else {
        const target = path.resolve(root, dir, decodeURI(rel));
        const inBook = toPosix(path.relative(root, target));
        if (docs.has(inBook)) url = from(dir, outName(inBook)) + (anchor ? `#${anchor}` : '');
        else url = REPO + toPosix(path.relative(repoRoot, target)) + (anchor ? `#${anchor}` : '');
      }
    }
    // Addresses on the reader's own computer cannot open from a public page: show them to type, not to click.
    if (/^https?:\/\/(localhost|127\.0\.0\.1)\b/.test(url)) return `<code>${esc(plain(tokens))}</code>`;
    const ext = isExternal(url) ? ' rel="noopener"' : '';
    return `<a href="${esc(url)}"${title ? ` title="${esc(title)}"` : ''}${ext}>${this.parser.parseInline(tokens)}</a>`;
  };
  r.image = function ({ href, title, text }) {
    return `<img src="${esc(href)}" alt="${esc(text)}"${title ? ` title="${esc(title)}"` : ''} loading="lazy">`;
  };
  // A box that starts with a mains or power warning is a danger box; every other quote is a plain note.
  r.blockquote = function ({ tokens }) {
    const danger = /can kill|membunuh|never power the display|jangan pernah memberi daya/i.test(plain(tokens));
    return `<blockquote class="callout${danger ? ' danger' : ''}">${this.parser.parse(tokens)}</blockquote>\n`;
  };
  r.table = function (token) {
    const head = token.header.map((c, i) => `<th${token.align[i] ? ` style="text-align:${token.align[i]}"` : ''}>${this.parser.parseInline(c.tokens)}</th>`).join('');
    const rows = token.rows.map((row) => `<tr>${row.map((c, i) => `<td${token.align[i] ? ` style="text-align:${token.align[i]}"` : ''}>${this.parser.parseInline(c.tokens)}</td>`).join('')}</tr>`).join('\n');
    return `<div class="tablewrap"><table><thead><tr>${head}</tr></thead><tbody>\n${rows}\n</tbody></table></div>\n`;
  };
  // Markdown pictures and raw <img> tags alike: copy the file into the site and point at the copy.
  // A wide picture (a drawing, the circuit board) cannot be read shrunk to a phone, so it keeps its size in a box
  // that scrolls, and a tap opens it on its own.
  let shots = 0;
  const body = marked.parser(marked.lexer(d.md), { renderer: r }).replace(/<img\b[^>]*>/g, (tag) => {
    const src = tag.match(/\bsrc="([^"]*)"/)?.[1];
    if (!src || isExternal(src)) return tag;
    const file = path.resolve(root, dir, decodeURI(src));
    if (!fs.existsSync(file)) return tag;
    assets.add(file);
    const url = `${up}assets/${encodeURI(toPosix(path.relative(repoRoot, file)))}`;
    const copy = tag.replace(/(\bsrc=")[^"]*"/, (all, a) => `${a}${url}"`);
    const pic = Number(tag.match(/\bwidth="(\d+)"/)?.[1]) >= WIDE ? `<span class="wide"><a href="${url}">${copy}</a></span>` : copy;
    // The first two pictures of a page show. The others open from a line of text, so a page stays short.
    if (++shots <= SHOWN) return pic;
    const alt = tag.match(/\balt="([^"]*)"/)?.[1];
    return `<details class="shot"><summary>${esc(lang.t.shot)}${alt ? `: ${alt}` : ''}</summary>${pic}</details>`;
  }).replace(/<p>(<details class="shot">.*?<\/details>)<\/p>/gs, '$1');

  const order = book.map((c) => docs.get(toPosix(path.join(lang.dir, c.file))));
  const i = order.indexOf(d);
  const prev = order[i - 1], next = order[i + 1];
  // One folded group per part of the book. The group of the page you are reading is open.
  const groups = [];
  for (const c of order) {
    if (c.part || !groups.length) groups.push({ name: c.part ? (c.part[lang.code] ?? c.part.en) : '', items: [] });
    groups.at(-1).items.push(c);
  }
  const nav = groups.map((g) => {
    const links = g.items.map((c) => `<a href="${from(dir, outName(c.file))}"${c === d ? ' class="here" aria-current="page"' : ''}>${esc(c.title)}</a>`).join('');
    return g.name ? `<details class="part"${g.items.includes(d) ? ' open' : ''}><summary>${esc(g.name)}</summary>${links}</details>` : links;
  }).join('');
  const others = langs.filter((l) => l !== lang).map((l) => {
    const twin = toPosix(path.join(l.dir, path.posix.basename(d.file)));
    return docs.has(twin) ? `<a class="lang" href="${from(dir, outName(twin))}" hreflang="${l.code}" lang="${l.code}">${esc(l.t.name)}</a>` : '';
  }).join('');
  return `<!doctype html>
<html lang="${lang.code}"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>${esc(d.title)} - ${esc(lang.t.brand)}</title><link rel="stylesheet" href="${up}handbook.css"></head>
<body>
${siteHeader({ root: `${up}../`, lang: lang.code, current: 'handbook', extra: `<a class="menu" href="#chapters">${esc(lang.t.chapters)}</a>${others}` })}
<div class="layout">
<nav class="side" id="chapters" aria-label="${esc(lang.t.chapters)}">${nav}</nav>
<main id="main">
<article>${body}</article>
<footer class="pager">${prev ? `<a href="${from(dir, outName(prev.file))}">&larr; ${esc(prev.title)}</a>` : '<span></span>'}${next ? `<a href="${from(dir, outName(next.file))}">${esc(next.title)} &rarr;</a>` : '<span></span>'}</footer>
</main></div></body></html>
`;
}

const CSS = fs.readFileSync(new URL('../../site/theme.css', import.meta.url), 'utf8') + `
body { font-size: 16px; line-height: 1.7; }
.layout { display: flex; max-width: 1120px; margin: 0 auto; }
.side { width: 264px; flex: none; padding: 24px 12px 40px 20px; font-size: 14.5px; position: sticky; top: 56px; align-self: flex-start; max-height: calc(100vh - 56px); overflow: auto; }
.side a { display: block; padding: 5px 12px; border-left: 2px solid transparent; color: var(--muted); text-decoration: none; line-height: 1.4; }
.side a:hover { color: var(--ink); }
.side a.here { color: var(--ink); font-weight: 600; border-left-color: var(--accent); }
.side details.part { margin: 0 0 4px; }
.side summary { cursor: pointer; padding: 6px 12px; font-weight: 600; color: var(--ink); list-style: none; display: flex; justify-content: space-between; align-items: center; border-radius: 6px; }
.side summary::-webkit-details-marker { display: none; }
.side summary::after { content: ""; width: 7px; height: 7px; border-right: 1.5px solid var(--muted); border-bottom: 1.5px solid var(--muted); transform: rotate(45deg); transition: transform .15s; }
.side details[open] > summary::after { transform: rotate(-135deg); }
.side summary:hover { background: var(--surface-2); }
main { flex: 1; min-width: 0; padding: 28px 40px 80px; max-width: 840px; }
article { min-width: 0; }
h1 { font-size: clamp(1.8rem, 3.4vw, 2.2rem); margin: 4px 0 16px; }
h2 { font-size: 1.32rem; margin: 2.2em 0 0.5em; }
h3 { font-size: 1.08rem; margin: 1.7em 0 0.4em; }
h2, h3 { scroll-margin-top: 76px; }
.anchor { margin-left: 8px; font-weight: 400; text-decoration: none; opacity: 0; font-size: .8em; }
h2:hover .anchor, h3:hover .anchor, .anchor:focus { opacity: .7; }
article > p, article > ul, article > ol { max-width: 68ch; }
article > p:first-of-type { font-size: 1.08rem; color: var(--muted); }
li { margin: 0.25em 0; }
code { background: var(--surface-2); padding: 1px 6px; border-radius: 5px; font-size: .88em; }
pre { background: var(--surface); border: 1px solid var(--line); padding: 14px 16px; border-radius: var(--radius-sm); overflow: auto; line-height: 1.5; }
pre code { background: none; padding: 0; font-size: 13.5px; }
.tablewrap { overflow-x: auto; margin: 16px 0; border: 1px solid var(--line); border-radius: var(--radius-sm); }
table { border-collapse: collapse; font-size: 14.5px; width: 100%; }
th, td { padding: 9px 14px; text-align: left; vertical-align: top; border-bottom: 1px solid var(--line); }
th { background: var(--surface-2); font-weight: 600; white-space: nowrap; }
tr:last-child td { border-bottom: 0; }
img { max-width: min(100%, 300px); height: auto; border-radius: var(--radius-sm); border: 1px solid var(--line); }
.wide { display: block; overflow-x: auto; }
.wide img { max-width: none; }
details.shot { margin: 10px 0; }
details.shot summary { cursor: pointer; color: var(--link); font-size: 14.5px; width: fit-content; }
details.shot[open] summary { margin-bottom: 8px; }
article > table, article > table tbody { display: block; }
article > table tr { display: flex; flex-wrap: wrap; align-items: flex-start; gap: 0 14px; }
article > table td { border: 0; padding: 4px 0; }
.pager { display: flex; justify-content: space-between; gap: 12px; margin-top: 48px; padding-top: 20px; border-top: 1px solid var(--line); }
.pager a { flex: 1; max-width: 50%; padding: 6px 0; color: var(--link); text-decoration: none; font-weight: 600; line-height: 1.4; }
.pager a:last-child:not(:first-child) { text-align: right; }
.pager a:hover { text-decoration: underline; }
.site-header .menu { display: none; }
@media (max-width: 820px) {
  .layout { flex-direction: column; }
  .side { order: 2; width: auto; position: static; max-height: none; border-top: 1px solid var(--line); scroll-margin-top: 64px; padding: 20px 18px 40px; }
  .site-header .menu { display: inline; font-weight: 600; }
  main { padding: 18px 18px 40px; }
  .pager a { max-width: none; }
}
`;

/** Writes the published book, in every ready language, into outDir. */
export function buildSite(outDir, { root, repoRoot, book, langs }) {
  const ready = langs.filter((l) => l.ready);
  const docs = load(root, book, ready);
  const missing = checkMissing(docs, book, ready);
  if (missing.length) throw new Error(missing.join('\n'));
  fs.rmSync(outDir, { recursive: true, force: true });
  const assets = new Set();
  for (const d of docs.values()) {
    const out = path.join(outDir, outName(d.file));
    fs.mkdirSync(path.dirname(out), { recursive: true });
    fs.writeFileSync(out, render(d, docs, { root, repoRoot, book, langs: ready, assets }));
  }
  fs.writeFileSync(path.join(outDir, 'handbook.css'), CSS);
  for (const file of assets) {
    const to = path.join(outDir, 'assets', path.relative(repoRoot, file));
    fs.mkdirSync(path.dirname(to), { recursive: true });
    fs.copyFileSync(file, to);
  }
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  const root = path.dirname(fileURLToPath(import.meta.url));
  const arg = process.argv[2] ?? 'dist';
  const docs = load(root, [...BOOK, ...DRAFT], LANGS);
  const problems = [...checkLinks(docs, root, [...DRAFT.map((c) => c.file), ...unwritten(BOOK, LANGS)]), ...checkParity(docs, root), ...checkMissing(docs, BOOK, LANGS)];
  if (problems.length) { console.error(problems.join('\n')); console.error(`\n${problems.length} problem(s)`); process.exit(1); }
  console.log(`${docs.size} chapters, all links and anchors resolve`);
  if (arg !== '--check') {
    buildSite(path.resolve(root, arg), { root, repoRoot: path.resolve(root, '..', '..'), book: BOOK, langs: LANGS });
    console.log(`built into ${path.resolve(root, arg)}`);
  }
}
