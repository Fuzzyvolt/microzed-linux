/* Checks for the main page and the links between lessons. Needs Node and Playwright (with Chromium).

     node index.js <folder for screenshots>

   - the list in kit.js has every lesson page once, with the page's own title, in the order of the short path
   - nothing is wider than the screen at 360, 390, 760 and 1200 px, and every link opens a page
   - back to the list and on to the next lesson, for every lesson
   - the page remembers the last lesson and its part, and the marks, and still works when it can't save */
const { chromium } = require('playwright');
const fs = require('fs'), path = require('path');
const dir = path.resolve(__dirname, '..'), url = f => 'file://' + path.join(dir, f), shots = process.argv[2];
fs.mkdirSync(shots, { recursive: true });
let failures = 0; const is = (what, got, want) => { if (JSON.stringify(got) !== JSON.stringify(want)) { failures++; console.log('FAIL', what, 'got', JSON.stringify(got), 'want', JSON.stringify(want)); } };

(async () => {
  const browser = await chromium.launch();
  const open = async (f, w = 390, before) => { const c = await browser.newContext({ viewport: { width: w, height: 844 }, reducedMotion: 'reduce' }), p = await c.newPage(); p.setDefaultTimeout(5000); p.on('pageerror', e => is('script error ' + f, e.message, '')); if (before) await p.addInitScript(before); await p.goto(url(f)); return p; };
  const file = p => p.url().split('/').pop(), head = p => p.$eval('#go-on', e => e.innerText.split('\n').filter(Boolean));

  const p0 = await open('index.html'), list = await p0.evaluate(() => Kit.lessons);
  is('pages', list.map(l => l.id + '.html').sort(), fs.readdirSync(dir).filter(f => f.endsWith('.html') && !['index.html', 'design.html'].includes(f)).sort());
  for (const l of list) is('title of ' + l.id, fs.readFileSync(path.join(dir, l.id + '.html'), 'utf8').match(/<h1>(.*?)<\/h1>/)[1], l.name);
  /* The short path: "First, **C kata 00**", then "**C katas 01, 05, 13**", "**STM32 01**", "**FreeRTOS 01–04**" */
  const order = fs.readFileSync(path.join(dir, '../README.md'), 'utf8').split('## Short path')[1].split('\n## ')[0].split('\n').filter(l => /^(\d\.|First,) /.test(l)).flatMap(l => {
    const [, part, nums] = l.match(/\*\*(C kata|STM32|FreeRTOS|Linux)s? ([^*]+)\*\*/);
    return nums.split(', ').flatMap(n => { const [a, b = a] = n.split('–').map(Number); return Array.from({ length: b - a + 1 }, (_, i) => `${part} ${String(a + i).padStart(2, '0')}`); });
  });
  is('order', list.map(l => l.goes), order);
  is('drawings', await p0.$$eval('.path li a svg', e => e.filter(s => s.childElementCount > 0).length), list.length);
  is('numbers', await p0.$$eval('.path button', e => e.map(b => +b.textContent)), list.map((_, i) => i));
  is('links', await p0.$$eval('.path a', e => e.map(a => a.getAttribute('href'))), list.map(l => l.id + '.html'));

  const look = async w => {
    const p = await open('index.html', w); for (const i of [0, 1]) await p.click(`.path button >> nth=${i}`);
    is('too wide ' + w, await p.evaluate(() => [document.documentElement.scrollWidth - innerWidth, ...[...document.querySelectorAll('.path *,.go-on *')].filter(e => !e.closest('svg') && e.clientWidth && e.scrollWidth > e.clientWidth + 1).map(e => e.textContent)]), [0]);
    await p.screenshot({ path: path.join(shots, `index-${w}.png`), fullPage: true });
  };
  const memory = async () => {
    const p = await open('index.html'); is('first visit', await head(p), ['Start here', 'C warm-up', 'C kata 00', 'Start']);
    await p.click('#go-on a'); is('start opens', file(p), 'c-warm-up.html#in-short');
    await p.click('nav a >> nth=3'); await p.click('.home a');
    is('after a visit', await head(p), ['You stopped at', 'C warm-up', 'Break it, C kata 00', 'Continue']);
    await p.click('#go-on a'); is('continue opens', file(p), 'c-warm-up.html#break-it'); is('and shows', await p.$eval('nav a[aria-current]', e => e.textContent), 'Break it');
    await p.goBack(); await p.click('.path button >> nth=0'); is('done, so next', await head(p), ['Up next', 'Ring buffer', 'C kata 01', 'Open']);
    await p.reload(); is('marks stay', await p.$$eval('.path button', e => e.map(b => b.getAttribute('aria-pressed'))), list.map((_, i) => String(i === 0)));
    await p.click('.path button >> nth=0'); is('unmarked', await head(p), ['You stopped at', 'C warm-up', 'Break it, C kata 00', 'Continue']);
    for (let i = 0; i < list.length; i++) await p.click(`.path button >> nth=${i}`); is('all done', (await head(p)).slice(0, 2), ['Everything is done', 'Do one again']);
    await p.screenshot({ path: path.join(shots, 'index-done.png'), fullPage: true });
  };
  const noSave = async () => {
    const p = await open('index.html', 390, () => Object.defineProperty(window, 'localStorage', { get() { throw new Error('blocked'); } }));
    await p.click('.path button >> nth=3'); await p.click('.path button >> nth=4'); is('marks without saving', await p.$$eval('.path button[aria-pressed=true]', e => e.length), 2);
    is('says so', /doesn’t save/.test(await p.$eval('#note', e => e.textContent)), true); await p.click('.path a >> nth=5'); is('a lesson still works', await p.$eval('nav a[aria-current]', e => e.textContent), 'In short');
  };
  const walk = async () => {
    const p = await open(list[0].id + '.html');
    for (let i = 0; i < list.length; i++) {
      is('lesson ' + (i + 1), [file(p).split('#')[0], await p.$eval('.home span', e => e.textContent)], [list[i].id + '.html', i ? `${i} of ${list.length - 1}` : 'Before lesson 1']);
      if (i === 8) await p.screenshot({ path: path.join(shots, 'lesson-390.png'), fullPage: true });
      await p.click('footer a');
    }
    is('after the last one', file(p), 'index.html'); is('remembers it', (await head(p))[1], list.at(-1).name);
  };
  await Promise.all([look(360), look(390), look(760), look(1200), memory(), noSave(), walk()]);
  console.log(failures ? `${failures} failures` : 'main page: all checks passed'); await browser.close(); process.exit(failures ? 1 : 0);
})().catch(e => { console.error('STOPPED', e.message); process.exit(2); });
