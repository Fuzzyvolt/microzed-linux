/* Checks the one-file version (pack.js) without internet: node test/pack.js embedded-lessons.html
   Every part and step must show the same as the page it was made from. Then links, Back, the marks and a lesson left while playing. */
const { chromium } = require('playwright'), path = require('path');
(async () => {
  const file = 'file://' + path.resolve(process.argv[2]), dir = 'file://' + path.join(__dirname, '..') + '/', b = await chromium.launch(); let bad = 0, same = 0;
  const is = (what, got, want) => { if (JSON.stringify(got) !== JSON.stringify(want)) { bad++; console.log('FAIL', what, 'got', JSON.stringify(got).slice(0, 300), 'want', JSON.stringify(want).slice(0, 300)); } };
  const open = async (url, seen) => { const c = await b.newContext({ viewport: { width: 390, height: 780 }, reducedMotion: 'reduce' }), p = await c.newPage(); p.on('pageerror', e => { bad++; console.log('ERROR', url.slice(-40), e.message); }); p.on('request', r => { if (/^http/.test(r.url())) seen?.push(r.url()); }); await c.route(/^https?:/, r => r.abort()); await p.addInitScript(() => { let k = 7; Math.random = () => (k = k * 16807 % 2147483647) / 2147483647; }); await p.goto(url); return p; };
  const text = p => p.evaluate(() => [...document.querySelectorAll('.home,header,nav,main,footer')].map(e => e.innerHTML).join('\n')), web = [];
  const one0 = await open(file, web), ids = await one0.$$eval('.path li', e => e.map(l => l.dataset.id));
  is('lessons', ids.length, 19); const orig0 = await open(dir + 'index.html'); is('main page', await text(one0), await text(orig0)); is('fonts inside', await one0.evaluate(async () => { await document.fonts.ready; return [...document.fonts].filter(f => f.status === 'loaded').length > 0; }), true);
  const PARTS = ['in-short', 'see-it', 'code', 'break-it', 'at-work', 'your-turn'];
  const lesson = async id => { for (const part of PARTS) {
    const x = await open(`${dir}${id}.html#${part}`), y = await open(`${file}#${id}/${part}`), n = await x.locator('#steps button').count(); is(`${id} ${part} steps`, await y.locator('#steps button').count(), n);
    for (let k = 0; k < Math.max(1, n); k++) { if (n) for (const p of [x, y]) await p.locator('#steps button').nth(k).click(); is(`${id} ${part} ${k}`, await text(y), await text(x)); is(`${id} ${part} ${k} height`, await y.evaluate(() => Math.abs(document.body.scrollHeight) > 300), true); same++; }
    await x.context().close(); await y.context().close(); } };
  for (let i = 0; i < ids.length; i += 5) await Promise.all(ids.slice(i, i + 5).map(lesson));
  /* a walk. The page changes just after the click, on hashchange, so wait a moment each time. */
  const p = one0, click = async s => { await p.click(s); await p.waitForTimeout(80); }, h1 = () => p.$eval('h1', e => e.textContent), at = () => p.evaluate(() => location.hash), cur = () => p.$eval('nav a[aria-current]', e => e.textContent);
  await click('.path button >> nth=0'); await p.evaluate(() => scrollTo(0, 900)); const y0 = await p.evaluate(() => scrollY); await click('.path a >> nth=8'); is('opens', [await h1(), await at(), await p.evaluate(() => scrollY)], ['Receiving on the UART', '#uart-rx', 0]);
  await click('nav a >> nth=4'); is('part', [await at(), await cur()], ['#uart-rx/at-work', 'At work']); await click('nav a >> nth=1'); await p.goBack(); await p.waitForTimeout(80); is('back', await cur(), 'At work');
  const play = p.locator('[data-do=play]').first(); if (await play.count()) await play.click(); await p.waitForTimeout(300);
  await click('.home a'); is('home', await h1(), 'Embedded lessons'); is('scrolled back', Math.abs(await p.evaluate(() => scrollY) - y0) < 40, true); is('stopped at', (await p.$eval('#go-on', e => e.innerText)).replace(/\n+/g, '|'), 'You stopped at|Receiving on the UART|At work, STM32 03|Continue');
  await p.waitForTimeout(1500); await click('#go-on a'); is('continue', [await h1(), await cur()], ['Receiving on the UART', 'At work']); await click('footer a'); is('next', await h1(), 'HardFault');
  await p.reload(); is('reload', await h1(), 'HardFault'); await p.goto(file); is('mark kept', await p.$eval('.path button', e => e.getAttribute('aria-pressed')), 'true'); is('no web requests', web, []);
  console.log(bad ? bad + ' failures' : `one file: all checks passed (${same} views the same as the pages)`); await b.close(); process.exitCode = bad ? 1 : 0;
})();
