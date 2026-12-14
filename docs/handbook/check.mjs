// Loads the handbook chapters and checks them.
import fs from 'node:fs';
import path from 'node:path';
import { marked } from 'marked';

export const toPosix = (p) => p.split(path.sep).join('/');
export const isExternal = (h) => /^[a-z][a-z0-9+.-]*:/i.test(h);

// GitHub-style heading ids, so the same #anchor works on GitHub and on the site.
export function slugger() {
  const seen = new Map();
  return (text) => {
    const s = text.toLowerCase().replace(/<[^>]+>/g, '').replace(/[^\p{L}\p{N}\- _]/gu, '').trim().replace(/ /g, '-');
    const n = seen.get(s) ?? 0;
    seen.set(s, n + 1);
    return n ? `${s}-${n}` : s;
  };
}

export const plain = (tokens) => tokens.map((t) => ('tokens' in t && t.tokens ? plain(t.tokens) : t.text ?? t.raw ?? '')).join('');

export function walk(tokens, fn) {
  for (const t of tokens) {
    fn(t);
    if (t.tokens) walk(t.tokens, fn);
    if (t.items) for (const it of t.items) walk(it.tokens ?? [], fn);
    if (t.type === 'table') { for (const c of t.header) walk(c.tokens, fn); for (const r of t.rows) for (const c of r) walk(c.tokens, fn); }
  }
}

/** Every chapter of `entries` that exists, in every language. Keys are paths relative to `root`. */
export function load(root, entries, langs) {
  const docs = new Map();
  for (const lang of langs) {
    for (const ch of entries) {
      const file = toPosix(path.join(lang.dir, ch.file));
      const p = path.join(root, file);
      if (!fs.existsSync(p)) continue;
      const md = fs.readFileSync(p, 'utf8');
      const tokens = marked.lexer(md);
      const slug = slugger();
      const headings = [];
      walk(tokens, (t) => { if (t.type === 'heading') headings.push({ depth: t.depth, text: plain(t.tokens), id: slug(plain(t.tokens)) }); });
      const title = headings.find((h) => h.depth === 1)?.text ?? ch.file;
      docs.set(file, { file, lang: lang.code, part: ch.part, md, tokens, headings, title });
    }
  }
  return docs;
}

/** Picture addresses in a chapter: Markdown pictures and raw <img> tags. */
export function imageRefs(doc) {
  const refs = [];
  walk(doc.tokens, (t) => {
    if (t.type === 'image') refs.push(t.href);
    if (t.type === 'html') for (const m of t.raw.matchAll(/<img\b[^>]*?\bsrc="([^"]*)"/g)) refs.push(m[1]);
  });
  return refs;
}

/** Chapters of the languages that are not published yet: links to them may point at nothing for now. */
export const unwritten = (entries, langs) => langs.filter((l) => !l.ready).flatMap((l) => entries.map((c) => toPosix(path.join(l.dir, c.file))));

/** Broken links, pictures and #anchors. A link to a `planned` chapter that is not written yet is allowed. */
export function checkLinks(docs, root, planned = []) {
  const problems = [];
  for (const d of docs.values()) {
    const resolve = (rel) => path.resolve(root, path.dirname(d.file), decodeURI(rel));
    for (const src of imageRefs(d)) {
      if (!isExternal(src) && !fs.existsSync(resolve(src))) problems.push(`${d.file}: broken picture "${src}"`);
    }
    walk(d.tokens, (t) => {
      if (t.type !== 'link' || !t.href || isExternal(t.href)) return;
      const [rel, anchor] = t.href.split('#');
      const target = rel ? resolve(rel) : path.join(root, d.file);
      const inBook = toPosix(path.relative(root, target));
      if (!fs.existsSync(target)) {
        if (!planned.includes(inBook) && !planned.includes(inBook.replace(/^[a-z]{2}\//, ''))) problems.push(`${d.file}: broken link "${t.href}"`);
        return;
      }
      const td = docs.get(inBook);
      if (anchor && td && !td.headings.some((h) => h.id === anchor)) problems.push(`${d.file}: no heading "#${anchor}" in ${inBook}`);
    });
    if (!d.headings.some((h) => h.depth === 1)) problems.push(`${d.file}: no # title`);
  }
  return problems;
}

/** Every chapter of `entries` must exist in every ready language. */
export function checkMissing(docs, entries, langs) {
  const problems = [];
  for (const lang of langs.filter((l) => l.ready)) {
    for (const c of entries) {
      const file = toPosix(path.join(lang.dir, c.file));
      if (!docs.has(file)) problems.push(lang.dir ? `${file}: missing translation` : `${file}: listed in book.mjs but missing`);
    }
  }
  return problems;
}

const unprefixed = (src) => path.posix.basename(src).replace(/^(en|id)-/, '');

/** The code words and numbers of one table cell or list item. */
function marks(text) {
  const words = [...text.matchAll(/`([^`]+)`/g)].map((m) => m[1]);
  const numbers = text.replace(/`[^`]+`/g, ' ').replace(/\]\([^)]*\)/g, ']').replace(/<[^>]+>/g, ' ').match(/\d+(\.\d+)?/g) ?? [];
  return [...words, ...numbers].sort().join(' ');
}

/** What must be the same in a chapter and its translation. */
function facts(doc) {
  const commands = [], output = [], words = new Set(), addresses = new Set(), links = [], tables = [], items = [];
  let warnings = 0, rows = 0;
  walk(doc.tokens, (t) => {
    if (t.type === 'code' && t.lang === 'bash') {
      for (const line of t.text.split('\n')) {
        const command = line.replace(/(^|\s+)#.*$/, '').trim();
        if (command) commands.push(command);
      }
    }
    if (t.type === 'code' && t.lang === 'output') output.push(t.text.trim());
    if (t.type === 'codespan') words.add(t.text);
    if (t.type === 'blockquote') warnings++;
    if (t.type === 'table') {
      rows += t.rows.length;
      tables.push([t.header, ...t.rows].map((row) => row.map((c) => marks(c.text)).join(' | ')));
    }
    if (t.type === 'list') items.push(...t.items.map((i) => marks(i.text)));
    if (t.type === 'link') { links.push(t.href); if (isExternal(t.href)) addresses.add(t.href); }
  });
  // Numbers in what the reader sees: link targets and HTML tags are left out.
  const seen = doc.md.replace(/\]\([^)]*\)/g, ']').replace(/<[^>]+>/g, ' ');
  return {
    links,
    tables,
    items,
    headings: doc.headings.map((h) => h.depth).join(' '),
    commands: commands.join('\n'),
    output: output.join('\n'),
    words,
    numbers: new Set(seen.match(/\d+(\.\d+)?/g) ?? []),
    addresses,
    warnings,
    rows,
    pictures: imageRefs(doc).map(unprefixed).sort().join(' '),
  };
}

function setDifference(en, other) {
  const missing = [...en].filter((x) => !other.has(x));
  const extra = [...other].filter((x) => !en.has(x));
  return missing.length || extra.length ? `missing: ${missing.join(', ') || '-'}; extra: ${extra.join(', ') || '-'}` : '';
}

// A word list is sorted by its own language, so only its rows are compared, not their order.
const SORTED_BY_WORD = ['ref-words.md'];

/** The first position where two lists differ, or -1. */
const firstDifference = (a, b) => Array.from({ length: Math.max(a.length, b.length) }, (_, i) => i).find((i) => a[i] !== b[i]) ?? -1;

/** Differences between each translated chapter and its English original. */
export function checkParity(docs, root) {
  const problems = [];
  const screens = path.join(root, '..', 'screens');
  for (const d of docs.values()) {
    if (d.lang === 'en') continue;
    const original = docs.get(path.posix.basename(d.file));
    if (!original) continue;
    const en = facts(original), own = facts(d);
    const report = (what) => problems.push(`${d.file}: ${what}`);
    for (const [key, name] of [['headings', 'headings'], ['commands', 'commands'], ['output', 'output blocks'], ['pictures', 'pictures']]) {
      if (en[key] !== own[key]) report(`${name} differ from English`);
    }
    for (const [key, name] of [['words', 'code words'], ['numbers', 'numbers'], ['addresses', 'web addresses']]) {
      const diff = setDifference(en[key], own[key]);
      if (diff) report(`${name} differ from English (${diff})`);
    }
    if (en.warnings !== own.warnings) report(`warnings differ: ${en.warnings} in English, ${own.warnings} here`);
    if (en.rows !== own.rows) report(`table rows differ: ${en.rows} in English, ${own.rows} here`);
    // Values must also stay in their place: two swapped pins keep every number and still wire the board wrong.
    const sorted = SORTED_BY_WORD.includes(path.posix.basename(d.file));
    en.tables.forEach((table, t) => {
      const a = sorted ? [...table].sort() : table;
      const b = sorted ? [...(own.tables[t] ?? [])].sort() : own.tables[t] ?? [];
      const i = firstDifference(a, b);
      if (i >= 0) report(`table ${t + 1}, row ${i}: numbers or code words moved (English "${a[i]}", here "${b[i] ?? ''}")`);
    });
    const item = firstDifference(en.items, own.items);
    if (item >= 0) report(`list item ${item + 1}: numbers or code words moved (English "${en.items[item] ?? ''}", here "${own.items[item] ?? ''}")`);
    for (const src of imageRefs(d)) {
      const name = path.posix.basename(src);
      if (name.startsWith('en-') && fs.existsSync(path.join(screens, `id-${name.slice(3)}`))) report(`use the Indonesian picture id-${name.slice(3)}, not ${name}`);
    }
    for (const href of own.links) {
      const rel = isExternal(href) ? '' : href.split('#')[0];
      if (!rel.endsWith('.md')) continue;
      const target = path.resolve(root, path.dirname(d.file), decodeURI(rel));
      if (path.dirname(target) === path.resolve(root)) report(`links to an English chapter "${href}"`);
    }
  }
  return problems;
}
