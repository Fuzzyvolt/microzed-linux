/* Packs the main page and all lessons into ONE html file, to download and open without internet.
     node practice/visual/pack.js embedded-lessons.html
   The pages themselves don't change. Run it again after a change to a lesson, the kit or the main page.
   The fonts are fetched with curl and put inside. Without a connection the file uses the device's own fonts. */
const fs = require('fs'), path = require('path'), { execFileSync } = require('child_process');
const out = process.argv[2]; if (!out) { console.log('usage: node pack.js OUTPUT.html'); process.exit(1); }
const read = f => fs.readFileSync(path.join(__dirname, f), 'utf8');
const kit = read('kit.js'), ids = ['index', ...[...kit.split('const lessons = [')[1].split('].map(')[0].matchAll(/^\s*\['([^']+)'/gm)].map(m => m[1])];
const one = (s, re, what) => { const m = [...s.matchAll(re)]; if (m.length !== 1) throw Error(`${what}: found ${m.length}, expected 1`); return m[0][1]; };
const safe = (js, what) => { if (/<\/script|<!--/i.test(js)) throw Error(what + ' has text that would end the script'); return js; };

let fontUrl = '';
const pages = ids.map(id => {
  const h = read(id + '.html'), body = h.split('<body>')[1].split('<script src="kit.js">')[0];
  fontUrl = one(h, /<link rel="stylesheet" href="(https:\/\/fonts[^"]+)">/g, id + ' fonts');
  const css = h.includes('<style>') ? one(h, /<style>([\s\S]*?)<\/style>/g, id + ' style') : '';
  const js = safe(one(h, /<script>\n([\s\S]*?)<\/script>/g, id + ' script'), id);
  const text = s => JSON.stringify(s).replace(/</g, '\\u003c');
  return `${JSON.stringify(id)}: { title: ${text(one(h, /<title>(.*?)<\/title>/g, id + ' title'))}, css: ${text(css)}, body: ${text(body)}, run(Kit, addEventListener) {\n${js}} }`;
});

/* Only the "latin" part of each font: the others are for languages the lessons don't use. */
function fonts() {
  const get = (url, enc) => execFileSync('curl', ['-sSfL', '--max-time', '30', '-A', 'Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/130.0 Safari/537.36', url], { encoding: enc, maxBuffer: 1e8 });
  try {
    const faces = [...get(fontUrl.replace(/&amp;/g, '&'), 'utf8').matchAll(/\/\* latin \*\/\s*(@font-face \{[^}]*\})/g)].map(m => m[1]), data = {};
    if (!faces.length) throw Error('no fonts in the answer');
    /* The weights of one family can share a file, so put each file in once and give it the whole range of weights. */
    for (const f of faces) {
      const url = f.match(/url\((https:[^)]+)\)/)[1], w = +f.match(/font-weight: (\d+)/)[1], d = data[url] ??= { f, url, w: [] }; d.w.push(w);
    }
    return Object.values(data).map(({ f, url, w }) => f.replace(/font-weight: \d+/, 'font-weight: ' + (w.length > 1 ? `${Math.min(...w)} ${Math.max(...w)}` : w[0])).replace(url, 'data:font/woff2;base64,' + get(url).toString('base64'))).join('\n');
  } catch (e) { console.log('No fonts inside: ' + String(e.message).split('\n')[0]); return ''; }
}

const html = `<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Embedded lessons</title>
<!-- Made by practice/visual/pack.js. Change the pages there, not this file.
     Red Hat Display, Red Hat Mono and Red Hat Text: SIL Open Font License 1.1, https://github.com/RedHatOfficial/RedHatFont -->
<style>
${fonts()}
${read('kit.css')}</style>
<style id="page-css"></style>
</head>
<body>
<header class="in"><h1>Embedded lessons</h1></header>
<main class="in"><p style="max-width:34em;padding-top:12px">If you keep seeing this text, this app only shows a preview and doesn’t run the lessons. Open the file in a web browser instead, or use the online version.</p></main>
<script>
{
/* The address is #lesson/part, so the Back button works. Each lesson still thinks it's a page of its own:
   it gets a location with only its part in it, and its own list of listeners. */
let part = '', listeners = [], now = '', homeScroll = 0;
const makeKit = (location, history, addEventListener) => {
${safe(kit, 'kit.js')}
return Kit;
};
const PAGES = {
${pages.join(',\n')}
};
const fakeLocation = { get hash() { return part ? '#' + part : ''; } }, fakeHistory = { replaceState() {} };
const tell = () => listeners.forEach(([type, f]) => { if (type === 'hashchange') f(); });
function show() {
  const [a, b = ''] = location.hash.slice(1).split('/'), id = PAGES[a] ? a : 'index';
  if (id === now) { part = b; tell(); return; }
  if (now === 'index') homeScroll = scrollY;
  tell();                                  /* stops an animation that is still running in the old lesson */
  listeners = []; now = id; part = b;
  const p = PAGES[id]; document.title = p.title; document.getElementById('page-css').textContent = p.css;
  document.querySelectorAll('body > :not(script)').forEach(e => e.remove());
  document.body.insertAdjacentHTML('afterbegin', p.body);
  const listen = (type, f) => listeners.push([type, f]); p.run(makeKit(fakeLocation, fakeHistory, listen), listen);
  scrollTo(0, id === 'index' ? homeScroll : 0);
}
addEventListener('click', e => {
  const h = e.target.closest?.('a[href]')?.getAttribute('href'), m = h?.match(/^(?:([\\w-]+)\\.html)?(?:#([\\w-]*))?$/); if (!m) return;
  e.preventDefault(); const id = m[1] || now, to = '#' + id + (m[2] ? '/' + m[2] : '');
  if (location.hash !== to) location.hash = to;
});
addEventListener('hashchange', show);
if ('scrollRestoration' in history) history.scrollRestoration = 'manual';
show();
}
</script>
</body>
</html>
`;
fs.writeFileSync(out, html);
console.log(`${out}: ${ids.length} pages, ${(html.length / 1e6).toFixed(1)} MB`);
