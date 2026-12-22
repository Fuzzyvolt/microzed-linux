/* Makes one HTML file with the main page, all lessons and the fonts, to use without internet.

     node offline.js [output file]        (without a name: practice/embedded-lessons.html, which git ignores)

   It needs Node, tar and internet, because it fetches the fonts from npm. The result needs nothing.
   The pages and the kit go in unchanged. Each lesson gets its own copy of the kit, and a small router at the
   end shows one page at a time: the address is #<lesson>/<part>. */
const fs = require('fs'), os = require('os'), path = require('path'), { execFileSync } = require('child_process');
const out = path.resolve(process.argv[2] || path.join(__dirname, '../embedded-lessons.html'));
const read = f => fs.readFileSync(path.join(__dirname, f), 'utf8');

const FONTS = [['display', 'Red Hat Display', [800]], ['mono', 'Red Hat Mono', [500, 700]], ['text', 'Red Hat Text', [400, 600]]];
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'fonts-'));
const fonts = FONTS.flatMap(([id, family, weights]) => {
  const pkg = `red-hat-${id}`, dir = path.join(tmp, id); fs.mkdirSync(dir);
  execFileSync('npm', ['pack', '--silent', `@fontsource/${pkg}@5.3.1`], { cwd: dir });
  execFileSync('tar', ['xzf', path.join(dir, fs.readdirSync(dir).find(f => f.endsWith('.tgz'))), '-C', dir]);
  return weights.map(w => `@font-face{font-family:"${family}";font-weight:${w};src:url(data:font/woff2;base64,${fs.readFileSync(path.join(dir, `package/files/${pkg}-latin-${w}-normal.woff2`)).toString('base64')}) format("woff2")}`);
});
fs.rmSync(tmp, { recursive: true });

const one = (s, re, what) => { const m = s.match(re); if (!m) throw new Error('no ' + what); return m[1]; };
const pages = fs.readdirSync(__dirname).filter(f => f.endsWith('.html') && f !== 'design.html').map(f => {
  const s = read(f), [body, code] = one(s, /<body>([\s\S]*)<\/body>/, 'body in ' + f).split('<script src="kit.js"></script>');
  return `${JSON.stringify(f.slice(0, -5))}: { title: ${JSON.stringify(one(s, /<title>(.*?)<\/title>/, 'title in ' + f))}, css: ${JSON.stringify(s.match(/<style>([\s\S]*?)<\/style>/)?.[1] || '')}, body: ${JSON.stringify(body.trim())},
run(Kit, { location, history, addEventListener, localStorage, setTimeout, window }) {${one(code, /<script>([\s\S]*)<\/script>/, 'script in ' + f)}} }`;
});

/* What a page sees instead of the browser's own location, storage and so on. When the page is left, its timers stop. */
function router(PAGES, kit) {
  let now = null, memory = null, listTop = 0;
  const parse = () => { const [id, part = ''] = decodeURIComponent(location.hash.slice(1)).split('/'); return PAGES[id] ? { id, part } : { id: 'index', part: '' }; };
  /* Some phones don't let a local file save anything. Then the marks last until the page is closed. */
  const storage = {
    getItem(k) { try { return memory ?? localStorage.getItem(k); } catch { return memory; } },
    setItem(k, v) { try { localStorage.setItem(k, v); memory = null; } catch (e) { memory = v; throw e; } }
  };
  function show({ id, part }) {
    if (now?.id === id) { if (now.part !== part) { now.part = part; now.on.hashchange?.forEach(f => f()); } return; }
    if (now?.id === 'index') listTop = scrollY;
    if (now) now.gone = true;
    const me = now = { id, part, on: {} }, page = PAGES[id];
    document.title = page.title; document.getElementById('page-css').textContent = page.css; document.getElementById('page').innerHTML = page.body;
    const env = {
      location: { get hash() { return me.part ? '#' + me.part : ''; } }, history: { replaceState() {} }, localStorage: storage, window: {},
      addEventListener: (type, f) => { (me.on[type] ??= []).push(f); },
      setTimeout: (f, ms) => setTimeout(() => { if (!me.gone) f(); }, ms)
    };
    page.run(kit(env), env);
    scrollTo(0, id === 'index' ? listTop : 0);
  }
  document.addEventListener('click', e => {
    const a = e.target.closest?.('a[href]'), h = a?.getAttribute('href'), m = h?.match(/^(?:([\w-]+)\.html)?(?:#([\w-]*))?$/);
    if (!m || (m[1] && !PAGES[m[1]])) return;
    e.preventDefault();
    const to = { id: m[1] || now.id, part: m[2] || '' };
    try { location.hash = to.id + (to.part ? '/' + to.part : ''); } catch { /* shown anyway */ }
    show(to);
  });
  addEventListener('hashchange', () => show(parse()));
  history.scrollRestoration = 'manual';
  show(parse());
}

const html = `<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="${one(read('kit.css'), /--bg:\s*([^;}]+)/, '--bg')}">
<title>Embedded lessons</title>
<!-- Made by practice/visual/offline.js. Don't edit this file.
     Fonts: Red Hat Display, Mono and Text, Copyright 2024 The Red Hat Project Authors (https://github.com/RedHatOfficial/RedHatFont),
     SIL Open Font License 1.1, http://scripts.sil.org/OFL -->
<style>${fonts.join('\n')}</style>
<style>${read('kit.css')}</style>
<style id="page-css"></style>
</head>
<body>
<div id="page"><div class="in"><h1>Embedded lessons</h1><p>This app only shows the text of the file and doesn’t run it. Open the file in a browser.</p></div></div>
<script>
const kit = ({ location, history, addEventListener, localStorage, setTimeout, window }) => {
${read('kit.js')}
return Kit;
};
const PAGES = {
${pages.join(',\n')}
};
(${router})(PAGES, kit);
</script>
</body>
</html>
`;
if ((html.match(/<\/script/g) || []).length !== 1) throw new Error('a page has </script in its code');
fs.writeFileSync(out, html);
console.log(`${out}: ${pages.length} pages, ${Math.round(html.length / 1024)} KB`);
