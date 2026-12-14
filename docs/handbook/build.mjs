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
import { BOOK, DRAFT, LANGS } from './book.mjs';
import { load, checkLinks, checkMissing, checkParity, isExternal, plain, slugger, toPosix, unwritten } from './check.mjs';

const REPO = 'https://github.com/dviviantoro/rec-device-lite/blob/main/';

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
    const ext = isExternal(url) ? ' rel="noopener"' : '';
    return `<a href="${esc(url)}"${title ? ` title="${esc(title)}"` : ''}${ext}>${this.parser.parseInline(tokens)}</a>`;
  };
  r.image = function ({ href, title, text }) {
    return `<img src="${esc(href)}" alt="${esc(text)}"${title ? ` title="${esc(title)}"` : ''} loading="lazy">`;
  };
  r.table = function (token) {
    const head = token.header.map((c, i) => `<th${token.align[i] ? ` style="text-align:${token.align[i]}"` : ''}>${this.parser.parseInline(c.tokens)}</th>`).join('');
    const rows = token.rows.map((row) => `<tr>${row.map((c, i) => `<td${token.align[i] ? ` style="text-align:${token.align[i]}"` : ''}>${this.parser.parseInline(c.tokens)}</td>`).join('')}</tr>`).join('\n');
    return `<div class="tablewrap"><table><thead><tr>${head}</tr></thead><tbody>\n${rows}\n</tbody></table></div>\n`;
  };
  // Markdown pictures and raw <img> tags alike: copy the file into the site and point at the copy.
  // A wide picture (a drawing, the circuit board) cannot be read shrunk to a phone, so it keeps its size in a box
  // that scrolls, and a tap opens it on its own.
  const body = marked.parser(marked.lexer(d.md), { renderer: r }).replace(/<img\b[^>]*>/g, (tag) => {
    const src = tag.match(/\bsrc="([^"]*)"/)?.[1];
    if (!src || isExternal(src)) return tag;
    const file = path.resolve(root, dir, decodeURI(src));
    if (!fs.existsSync(file)) return tag;
    assets.add(file);
    const url = `${up}assets/${encodeURI(toPosix(path.relative(repoRoot, file)))}`;
    const copy = tag.replace(/(\bsrc=")[^"]*"/, (all, a) => `${a}${url}"`);
    return Number(tag.match(/\bwidth="(\d+)"/)?.[1]) >= WIDE ? `<span class="wide"><a href="${url}">${copy}</a></span>` : copy;
  });

  const order = book.map((c) => docs.get(toPosix(path.join(lang.dir, c.file))));
  const i = order.indexOf(d);
  const prev = order[i - 1], next = order[i + 1];
  let nav = '';
  for (const c of order) {
    if (c.part) nav += `<div class="part">${esc(c.part[lang.code] ?? c.part.en)}</div>`;
    nav += `<a href="${from(dir, outName(c.file))}"${c === d ? ' class="here" aria-current="page"' : ''}>${esc(c.title)}</a>`;
  }
  const others = langs.filter((l) => l !== lang).map((l) => {
    const twin = toPosix(path.join(l.dir, path.posix.basename(d.file)));
    return docs.has(twin) ? `<a class="lang" href="${from(dir, outName(twin))}" hreflang="${l.code}" lang="${l.code}">${esc(l.t.name)}</a>` : '';
  }).join('');
  const toc = d.headings.filter((h) => h.depth === 2).map((h) => `<a href="#${h.id}">${esc(h.text)}</a>`).join('');
  return `<!doctype html>
<html lang="${lang.code}"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>${esc(d.title)} - ${esc(lang.t.brand)}</title><link rel="stylesheet" href="${up}handbook.css"></head>
<body>
<header class="top"><a class="brand" href="index.html">${esc(lang.t.brand)}</a><a class="menu" href="#chapters">${esc(lang.t.chapters)}</a>${others}<a href="${up}../">${esc(lang.t.app)}</a><a href="https://github.com/dviviantoro/rec-device-lite">GitHub</a></header>
<div class="layout">
<nav class="side" id="chapters" aria-label="${esc(lang.t.chapters)}">${nav}</nav>
<main>
<article>${body}</article>
${toc ? `<aside class="toc"><b>${esc(lang.t.toc)}</b>${toc}</aside>` : ''}
<footer class="pager">${prev ? `<a href="${from(dir, outName(prev.file))}">&larr; ${esc(prev.title)}</a>` : '<span></span>'}${next ? `<a href="${from(dir, outName(next.file))}">${esc(next.title)} &rarr;</a>` : '<span></span>'}</footer>
</main></div></body></html>
`;
}

const CSS = `:root{--bg:#fff;--fg:#1f2328;--mute:#59636e;--line:#d1d9e0;--acc:#0969da;--code:#f6f8fa;--warn:#9a6700;--warnbg:#fff8c5}
@media (prefers-color-scheme:dark){:root{--bg:#0f1419;--fg:#e6edf3;--mute:#8b98a5;--line:#2a3542;--acc:#58a6ff;--code:#161b22;--warn:#e3b341;--warnbg:#2a2200}}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--fg);font:16px/1.6 system-ui,-apple-system,'Segoe UI',sans-serif}
a{color:var(--acc)}header.top{display:flex;flex-wrap:wrap;row-gap:4px;column-gap:18px;align-items:center;padding:10px 18px;border-bottom:1px solid var(--line);font-size:14px;position:sticky;top:0;background:var(--bg);z-index:2}
header.top .brand{font-weight:700;font-size:16px;color:var(--fg);text-decoration:none;margin-right:auto}
.layout{display:flex;max-width:1180px;margin:0 auto}.side{width:260px;flex:none;padding:18px 12px;font-size:14px;position:sticky;top:46px;align-self:flex-start;max-height:calc(100vh - 46px);overflow:auto}
.side a{display:block;padding:4px 10px;border-radius:6px;color:var(--fg);text-decoration:none}.side a:hover{background:var(--code)}.side a.here{background:var(--code);font-weight:600;color:var(--acc)}
.side .part{margin:14px 10px 4px;font-size:12px;text-transform:uppercase;letter-spacing:.05em;color:var(--mute)}
main{flex:1;min-width:0;padding:18px 28px 60px}article{max-width:780px}.toc{max-width:780px;margin:22px 0;padding:12px 16px;border:1px solid var(--line);border-radius:8px;font-size:14px;display:flex;flex-direction:column;gap:2px}
.toc b{color:var(--mute);font-size:12px;text-transform:uppercase;letter-spacing:.05em}
h1{font-size:30px;margin:8px 0 14px}h2{font-size:23px;margin:34px 0 10px;padding-bottom:6px;border-bottom:1px solid var(--line)}h3{font-size:18px;margin:26px 0 8px}
.anchor{margin-left:8px;font-weight:400;text-decoration:none;opacity:0;font-size:.8em}h2:hover .anchor,h3:hover .anchor{opacity:.6}
code{background:var(--code);padding:1px 5px;border-radius:4px;font:13.5px ui-monospace,SFMono-Regular,Menlo,monospace}pre{background:var(--code);padding:12px 14px;border-radius:8px;overflow:auto;line-height:1.45}pre code{background:none;padding:0}
.tablewrap{overflow-x:auto;margin:12px 0}table{border-collapse:collapse;font-size:14.5px}th,td{border:1px solid var(--line);padding:6px 10px;text-align:left;vertical-align:top}th{background:var(--code)}
blockquote{margin:14px 0;padding:8px 14px;border-left:4px solid var(--warn);background:var(--warnbg);border-radius:0 8px 8px 0}blockquote p{margin:6px 0}
header.top .lang{font-weight:600}
img{max-width:100%;height:auto;border-radius:8px;border:1px solid var(--line)}.wide{display:block;overflow-x:auto}.wide img{max-width:none}
article>table,article>table tbody{display:block}article>table tr{display:flex;flex-wrap:wrap;align-items:flex-start}article>table td{border:0;padding:4px 8px 4px 0}
h2,h3{scroll-margin-top:64px}header.top .menu{display:none}
.pager{display:flex;justify-content:space-between;gap:12px;max-width:780px;margin-top:40px;padding-top:14px;border-top:1px solid var(--line);font-size:15px}
@media (max-width:820px){.layout{flex-direction:column}.side{order:2;width:auto;position:static;max-height:none;border-top:1px solid var(--line);scroll-margin-top:64px}header.top .menu{display:inline}main{padding:14px}}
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
