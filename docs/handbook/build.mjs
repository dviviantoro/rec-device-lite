// Builds the handbook (Markdown chapters in this folder) into static HTML, and checks every link.
//   node build.mjs [dir]       build into dir (default ./dist) and check links. The pictures from ../screens go to <dir>/../screens
//   node build.mjs --check     only check links and anchors
// Links between chapters work both on GitHub (Markdown) and on the site (.md becomes .html). Links that leave this
// folder (source files, other docs) become links to the repository on GitHub.
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { marked } from 'marked';

const here = path.dirname(fileURLToPath(import.meta.url));
const repoRoot = path.resolve(here, '..', '..');
const REPO = 'https://github.com/dviviantoro/rec-device-lite/blob/main/';

// Order of the book. `part` starts a new section in the menu.
export const CHAPTERS = [
  { file: 'index.md' },
  { file: '10-before-you-start.md', part: 'Part 1: Installing and running it' },
  { file: '11-flash.md' },
  { file: '12-server.md' },
  { file: '13-pairing.md' },
  { file: '14-meters.md' },
  { file: '15-daily-use.md' },
  { file: '16-offline.md' },
  { file: '17-troubleshooting.md' },
  { file: '20-architecture.md', part: 'Part 2: How it is built' },
  { file: '21-build-and-test.md' },
  { file: '22-firmware.md' },
  { file: '23-pairing-protocol.md' },
  { file: '24-add-a-meter.md' },
  { file: '25-server-and-app.md' },
  { file: '26-release.md' },
  { file: '27-known-gaps.md' },
  { file: '30-glossary.md', part: 'Reference' },
];

// GitHub-style heading ids, so the same #anchor works on GitHub and here.
function slugger() {
  const seen = new Map();
  return (text) => {
    let s = text.toLowerCase().replace(/<[^>]+>/g, '').replace(/[^\p{L}\p{N}\- _]/gu, '').trim().replace(/ /g, '-');
    const n = seen.get(s) ?? 0;
    seen.set(s, n + 1);
    return n ? `${s}-${n}` : s;
  };
}

const plain = (tokens) => tokens.map((t) => ('tokens' in t && t.tokens ? plain(t.tokens) : t.text ?? t.raw ?? '')).join('');

function walk(tokens, fn) {
  for (const t of tokens) {
    fn(t);
    if (t.tokens) walk(t.tokens, fn);
    if (t.items) for (const it of t.items) walk(it.tokens ?? [], fn);
    if (t.type === 'table') { for (const c of t.header) walk(c.tokens, fn); for (const r of t.rows) for (const c of r) walk(c.tokens, fn); }
  }
}

function load() {
  const docs = new Map();
  for (const ch of CHAPTERS) {
    const p = path.join(here, ch.file);
    if (!fs.existsSync(p)) throw new Error(`chapter listed in build.mjs but missing: ${ch.file}`);
    const md = fs.readFileSync(p, 'utf8');
    const tokens = marked.lexer(md);
    const slug = slugger();
    const headings = [];
    walk(tokens, (t) => { if (t.type === 'heading') headings.push({ depth: t.depth, text: plain(t.tokens), id: slug(plain(t.tokens)) }); });
    const title = headings.find((h) => h.depth === 1)?.text ?? ch.file;
    docs.set(ch.file, { ...ch, md, tokens, headings, title });
  }
  return docs;
}

const isExternal = (h) => /^[a-z][a-z0-9+.-]*:/i.test(h);

/** Returns a list of problems. */
export function check(docs) {
  const problems = [];
  for (const d of docs.values()) {
    walk(d.tokens, (t) => {
      if (t.type !== 'link' && t.type !== 'image') return;
      const href = t.href;
      if (!href || isExternal(href)) return;
      const [rel, anchor] = href.split('#');
      const target = rel ? path.resolve(here, path.dirname(d.file), decodeURI(rel)) : path.join(here, d.file);
      if (!fs.existsSync(target)) { problems.push(`${d.file}: broken ${t.type} "${href}"`); return; }
      if (anchor) {
        const rf = path.relative(here, target);
        const td = docs.get(rf);
        if (td && !td.headings.some((h) => h.id === anchor)) problems.push(`${d.file}: no heading "#${anchor}" in ${rf}`);
      }
    });
    if (!d.headings.some((h) => h.depth === 1)) problems.push(`${d.file}: no # title`);
  }
  return problems;
}

const esc = (s) => String(s).replace(/[&<>"]/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
const outName = (file) => file.replace(/\.md$/, '.html');

function render(d, docs) {
  const slug = slugger();
  const r = new marked.Renderer();
  r.heading = function ({ tokens, depth }) {
    const text = this.parser.parseInline(tokens);
    const id = slug(plain(tokens));
    return `<h${depth} id="${id}">${text}${depth > 1 ? `<a class="anchor" href="#${id}" aria-label="link to this section">#</a>` : ''}</h${depth}>\n`;
  };
  r.link = function ({ href, title, tokens }) {
    let url = href;
    if (href && !isExternal(href)) {
      const [rel, anchor] = href.split('#');
      if (!rel) url = `#${anchor}`;
      else {
        const target = path.resolve(here, path.dirname(d.file), decodeURI(rel));
        const inBook = path.relative(here, target);
        if (docs.has(inBook)) url = outName(inBook) + (anchor ? `#${anchor}` : '');
        else url = REPO + path.relative(repoRoot, target).split(path.sep).join('/') + (anchor ? `#${anchor}` : '');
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
  const body = marked.parser(marked.lexer(d.md), { renderer: r });

  const order = [...docs.values()];
  const i = order.findIndex((x) => x.file === d.file);
  const prev = order[i - 1], next = order[i + 1];
  let nav = '';
  for (const c of order) {
    if (c.part) nav += `<div class="part">${esc(c.part)}</div>`;
    nav += `<a href="${outName(c.file)}"${c.file === d.file ? ' class="here" aria-current="page"' : ''}>${esc(c.title)}</a>`;
  }
  const toc = d.headings.filter((h) => h.depth === 2).map((h) => `<a href="#${h.id}">${esc(h.text)}</a>`).join('');
  return `<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>${esc(d.title)} - REC handbook</title><link rel="stylesheet" href="handbook.css"></head>
<body>
<header class="top"><a class="brand" href="index.html">REC handbook</a><a href="../">Pairing app and flasher</a><a href="https://github.com/dviviantoro/rec-device-lite">GitHub</a></header>
<div class="layout">
<nav class="side" aria-label="Chapters">${nav}</nav>
<main>
<article>${body}</article>
${toc ? `<aside class="toc"><b>On this page</b>${toc}</aside>` : ''}
<footer class="pager">${prev ? `<a href="${outName(prev.file)}">&larr; ${esc(prev.title)}</a>` : '<span></span>'}${next ? `<a href="${outName(next.file)}">${esc(next.title)} &rarr;</a>` : '<span></span>'}</footer>
</main></div></body></html>
`;
}

const CSS = `:root{--bg:#fff;--fg:#1f2328;--mute:#59636e;--line:#d1d9e0;--acc:#0969da;--code:#f6f8fa;--warn:#9a6700;--warnbg:#fff8c5}
@media (prefers-color-scheme:dark){:root{--bg:#0f1419;--fg:#e6edf3;--mute:#8b98a5;--line:#2a3542;--acc:#58a6ff;--code:#161b22;--warn:#e3b341;--warnbg:#2a2200}}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--fg);font:16px/1.6 system-ui,-apple-system,'Segoe UI',sans-serif}
a{color:var(--acc)}header.top{display:flex;gap:18px;align-items:center;padding:10px 18px;border-bottom:1px solid var(--line);font-size:14px;position:sticky;top:0;background:var(--bg);z-index:2}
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
img{max-width:100%;height:auto;border-radius:8px;border:1px solid var(--line)}img[width]{max-width:none}
.pager{display:flex;justify-content:space-between;gap:12px;max-width:780px;margin-top:40px;padding-top:14px;border-top:1px solid var(--line);font-size:15px}
@media (max-width:820px){.layout{flex-direction:column}.side{width:auto;position:static;max-height:none;border-bottom:1px solid var(--line)}main{padding:14px}}
`;

const arg = process.argv[2] ?? 'dist';
if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  const docs = load();
  const problems = check(docs);
  if (problems.length) { console.error(problems.join('\n')); console.error(`\n${problems.length} problem(s)`); process.exit(1); }
  console.log(`${docs.size} chapters, all links and anchors resolve`);
  if (arg && arg !== '--check') {
    const out = path.resolve(here, arg);
    fs.rmSync(out, { recursive: true, force: true });
    fs.mkdirSync(out, { recursive: true });
    for (const d of docs.values()) fs.writeFileSync(path.join(out, outName(d.file)), render(d, docs));
    fs.writeFileSync(path.join(out, 'handbook.css'), CSS);
    // chapters refer to ../screens/... : on the site that is <site root>/screens/..., so put the pictures next to the handbook folder
    const shots = path.join(repoRoot, 'docs', 'screens');
    const dest = path.join(out, '..', 'screens');
    fs.mkdirSync(dest, { recursive: true });
    for (const f of fs.readdirSync(shots)) fs.copyFileSync(path.join(shots, f), path.join(dest, f));
    console.log(`built into ${out}`);
  }
}
