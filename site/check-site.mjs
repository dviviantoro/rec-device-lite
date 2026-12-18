// Finds local links and pictures in a built site that point at nothing.
import fs from 'node:fs';
import path from 'node:path';

const walk = (dir) => fs.readdirSync(dir, { withFileTypes: true }).flatMap((e) => (e.isDirectory() ? walk(path.join(dir, e.name)) : [path.join(dir, e.name)]));
const EXTERNAL = /^(?:[a-z][a-z0-9+.-]*:|\/\/)/i;

/** Returns one line per problem: "<page>: <target> does not exist". Anchors are not checked here. */
export function checkSite(dir) {
  const problems = [];
  for (const file of walk(dir).filter((f) => f.endsWith('.html'))) {
    const text = fs.readFileSync(file, 'utf8');
    for (const m of text.matchAll(/\b(?:href|src)="([^"]*)"/g)) {
      const raw = m[1].replace(/&amp;/g, '&');
      if (!raw || raw.startsWith('#') || EXTERNAL.test(raw)) continue;
      const rel = decodeURI(raw.split('#')[0].split('?')[0]);
      let target = path.resolve(path.dirname(file), rel);
      if (rel.endsWith('/') || (fs.existsSync(target) && fs.statSync(target).isDirectory())) target = path.join(target, 'index.html');
      if (!fs.existsSync(target)) problems.push(`${path.relative(dir, file)}: ${raw} does not exist`);
    }
  }
  return problems;
}
