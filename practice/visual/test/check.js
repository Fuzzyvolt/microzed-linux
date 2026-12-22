/* General checks for one lesson page. Needs Node and Playwright (with Chromium).

     node check.js <page.html> <kata folder> <folder for screenshots>
     node check.js ring-buffer.html 01-ring-buffer /tmp/shots
     node check.js tasks.html freertos/01-tasks /tmp/shots      (an exercise outside c-katas)

   - no JavaScript errors, no sideways scrolling and no cut-off text at 360, 390 and 760 px
   - the page shows exactly example.c or example.sh (everything after its first comment), 36 characters a line at most
   - every line of code that isn't just a brace can be tapped and has an explanation
   - Next line, Whole call and Back work to the end and back; the buttons don't jump by more than 4 px
   - every hint opens
   - In short links only to earlier lessons, and every line of the Recap is in example.c (a command: elsewhere on the page)
   - screenshots of every part and step at 390 and 760 px

   It can't know whether the lesson is right: compute the results a second time in a test of your own. */
const { chromium } = require('playwright');
const fs = require('fs'), path = require('path');
const [page, kata, shots] = process.argv.slice(2);
const url = 'file://' + path.resolve(__dirname, '..', page);
const folder = path.resolve(__dirname, '../..', kata.includes('/') ? kata : 'c-katas/' + kata);
const example = [path.join(folder, 'example.c'), path.join(folder, 'example/example.c'), path.join(folder, 'example.sh')].find(f => fs.existsSync(f));
if (!example) { console.log('no example.c in', folder); process.exit(2); }
fs.mkdirSync(shots, { recursive: true });
let failures = 0;
const fail = (...a) => { failures++; console.log('FAIL', ...a); };

(async () => {
  const browser = await chromium.launch();
  const open = async (w, hash = '') => {
    const p = await browser.newPage({ viewport: { width: w, height: 844 }, reducedMotion: 'reduce' });
    p.setDefaultTimeout(5000); p.on('pageerror', e => fail('script error', hash, e.message));
    await p.goto(url + hash); return p;
  };
  const wide = p => p.evaluate(() => {
    const cut = [...document.querySelectorAll('.pic *,.nums *,.row button,nav a,.line,.say')].filter(e => !e.closest('svg') && e.clientWidth && e.scrollWidth > e.clientWidth + 1).map(e => e.textContent.slice(0, 40));
    const c = document.querySelector('#listing');
    return { page: document.documentElement.scrollWidth - innerWidth, cut, code: c.hidden ? 0 : c.scrollWidth - c.clientWidth };
  });
  const top = p => p.$eval('#ctl', e => Math.round(e.getBoundingClientRect().top + scrollY));

  const parts = await (async () => { const p = await open(390), r = await p.$$eval('nav a', a => a.map(e => e.getAttribute('href'))); await p.close(); return r; })();
  if (parts.join() !== '#in-short,#see-it,#code,#break-it,#at-work,#your-turn') fail('parts', parts.join());

  const look = async w => {
    for (const h of parts) {
      const p = await open(w, h), n = Math.max(1, await p.$$eval('[data-step]', e => e.length));
      for (let i = 0; i < n; i++) {
        if (i) await p.click(`[data-step] >> nth=${i}`);
        if (h === '#code') for (let k = 0; k < 12; k++) if (await p.$('[data-do=line]')) await p.click('[data-do=line]');
        const o = await wide(p);
        if (o.page > 0 || o.cut.length || o.code > 0) fail('too wide', w, h, i, JSON.stringify(o));
        if (w !== 360) await p.screenshot({ path: path.join(shots, `${w}${h.replace('#', '-')}-${i}.png`), fullPage: true });
      }
      await p.close();
    }
  };

  const code = async () => {
    const p = await open(390, '#code');
    const shown = (await p.$$eval('#listing > span', e => e.map(x => x.textContent === ' ' ? '' : x.textContent))).join('\n');
    const file = fs.readFileSync(example, 'utf8'), real = file.slice(example.endsWith('.sh') ? file.indexOf('\n\n') + 2 : file.indexOf('*/\n') + 3).trimEnd();
    if (shown !== real) fail('the page and example.c differ');
    for (const l of real.split('\n')) if (l.length > 36) fail('longer than 36 characters:', l);
    for (const l of await p.$$eval('#listing > span:not([data-ln])', e => e.map(x => x.textContent.trim()))) if (/\w/.test(l)) fail('no explanation for:', l);
    const y0 = await top(p); let steps = 0, calls = 0; const jumps = new Set();
    while (await p.$('[data-do=line]')) {
      await p.click('[data-do=line]'); steps++;
      const s = await p.evaluate(() => { const n = document.querySelector('#listing .now')?.getBoundingClientRect(), b = document.querySelector('#listing').getBoundingClientRect(); return { seen: n && n.top >= b.top - 1 && n.bottom <= b.bottom + 1, say: document.querySelector('#say').textContent }; });
      if (!s.seen) fail('running line not visible at step', steps); if (!s.say) fail('no sentence at step', steps);
      const y = await top(p); if (Math.abs(y - y0) > 4) jumps.add(`${y - y0}px: ${s.say}`);
      const o = await wide(p); if (o.page > 0 || o.cut.length) fail('too wide at step', steps, JSON.stringify(o));
      if (steps > 500) { fail('more than 500 steps'); break; }
    }
    for (const j of jumps) fail('buttons jump', j);
    for (let i = 0; i < steps; i++) await p.click('[data-do=back]');
    while (await p.$('[data-do=line]')) { await p.click('[data-do=call]'); calls++; }
    console.log(`code: ${steps} steps, ${calls} whole calls`); await p.close();
  };

  const hints = async () => {
    const p = await open(390, '#your-turn'); await p.click('[data-step=write]');
    const n = await p.$$eval('[data-do=f]', e => e.length);
    for (let i = 0; i < n; i++) {
      await p.click(`[data-do=f][data-v="${i}"]`); await p.click('[data-do=hint]'); await p.click('[data-do=hint]');
      if ((await p.$$('.hint')).length !== 2) fail('hints', i);
      for (const w of [360, 390]) {
        await p.setViewportSize({ width: w, height: 844 });
        if (await p.$$eval('.hint, .hint ol', e => e.some(x => x.scrollWidth > x.clientWidth + 1))) fail('hint text runs out of its box at', w, 'task', i);
      }
      const o = await wide(p); if (o.page > 0 || o.cut.length) fail('too wide', 'task', i, JSON.stringify(o));
      await p.screenshot({ path: path.join(shots, `390-task-${i}.png`), fullPage: true });
    }
    console.log(`write it: ${n} tasks`); await p.close();
  };

  const ends = async () => {
    const p = await open(390), flat = t => t.replace(/\s+/g, ' ').trim(), html = fs.readFileSync(path.resolve(__dirname, '..', page), 'utf8');
    const s = await p.evaluate(() => ({ n: document.querySelectorAll('.low section').length, say: document.querySelector('#say').textContent, links: [...document.querySelectorAll('.low a')].map(a => a.getAttribute('href')), order: Kit.lessons.map(l => l.id + '.html') }));
    if (s.n !== 4) fail('In short has', s.n, 'sections'); if (s.say.length > 190) fail('In short is long:', s.say.length);
    for (const l of s.links) if (!(s.order.indexOf(l) >= 0 && s.order.indexOf(l) < s.order.indexOf(page))) fail('not an earlier lesson:', l);
    await p.click('a.next'); if (!(await p.waitForSelector('nav a[href="#see-it"][aria-current]').catch(() => null))) fail('the button of In short');
    await p.click('nav a >> nth=5'); await p.click('[data-step=recap]');
    const lines = await p.$$eval('.recap pre', e => e.map(x => x.textContent)), code = flat(fs.readFileSync(example, 'utf8')), rules = await p.$$eval('.low section:first-child li', e => e.length);
    if (lines.length < 3 || lines.length > 4) fail('Recap has', lines.length, 'lines'); if (rules < 3 || rules > 5) fail('Recap has', rules, 'rules');
    for (const l of lines) {
      const cmd = l.match(/^(?:\$|\(gdb\)) (\w+)/);
      if (cmd ? html.split(cmd[1]).length < 3 : !code.includes(flat(l))) fail('Recap: not in the example:', l);
      for (const x of l.split('\n')) if (x.length > 34) fail('Recap: longer than 34 characters:', x);
    }
    const y = await top(p); await p.click('[data-do=hide]'); if (await p.isVisible('.recap p')) fail('Recap: the meanings stay'); if (await top(p) !== y) fail('Recap: the button jumps');
    await p.close();
  };

  await Promise.all([ends(), look(360), look(390), look(760), code(), hints()]);
  console.log(failures ? `${failures} failures` : 'all general checks passed');
  await browser.close(); process.exit(failures ? 1 : 0);
})().catch(e => { console.error('STOPPED', e.message); process.exit(2); });
