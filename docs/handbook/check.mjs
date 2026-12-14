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
        if (!planned.includes(inBook.replace(/^[a-z]{2}\//, ''))) problems.push(`${d.file}: broken link "${t.href}"`);
        return;
      }
      const td = docs.get(inBook);
      if (anchor && td && !td.headings.some((h) => h.id === anchor)) problems.push(`${d.file}: no heading "#${anchor}" in ${inBook}`);
    });
    if (!d.headings.some((h) => h.depth === 1)) problems.push(`${d.file}: no # title`);
  }
  return problems;
}
