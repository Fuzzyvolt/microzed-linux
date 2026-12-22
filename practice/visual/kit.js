/* Shared code for every visual lesson. How to use it: README.md in this folder.
   A lesson only describes its parts; the kit draws the page and handles the taps. */
const Kit = (() => {
  const $ = id => document.getElementById(id);
  const esc = t => String(t).replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
  const hex = (v, digits = 2) => '0x' + v.toString(16).toUpperCase().padStart(digits, '0');
  const bin = (v, width) => v.toString(2).padStart(width, '0');
  const rnd = n => Math.floor(Math.random() * n);

  /* Colours one or more lines of C. Returns HTML. The classes are in kit.css. */
  const TOKENS = [
    ['c', /\/\/.*|\/\*.*?\*\//], ['s', /"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|<\w+\.h>/], ['k', /#\s*\w+/],
    ['k', /\b(?:if|else|for|while|do|switch|case|default|break|continue|return|goto|sizeof|typedef|struct|enum|union|static|const|volatile|extern|inline)\b/],
    ['t', /\b(?:void|int|char|bool|float|double|long|short|signed|unsigned|\w+_t)\b/],
    ['n', /\b(?:0[xX][\da-fA-F]+|\d+(?:\.\d+)?)[uUlLfF]*\b|\b(?:true|false|NULL)\b/], ['f', /\b[A-Za-z_]\w*(?=\()/], ['', /\w+/]
  ];
  const ANY = new RegExp(TOKENS.map(t => `(${t[1].source})`).join('|'), 'g');
  function colour(text) {
    let out = '', end = 0;
    for (const m of text.matchAll(ANY)) {
      const cls = TOKENS[m.slice(1).findIndex(g => g !== undefined)][0];
      out += esc(text.slice(end, m.index)) + (cls ? `<i class="${cls}">${esc(m[0])}</i>` : esc(m[0]));
      end = m.index + m[0].length;
    }
    return out + esc(text.slice(end));
  }

  /* ---------- pictures: each returns HTML ---------- */

  const point = (r, a) => [r * Math.sin(a * Math.PI / 180), -r * Math.cos(a * Math.PI / 180)];

  /* cells: text per slot, '' = empty. marks: [{name, kind: 'write'|'read', at}].
     hit: {slot: 'write'|'read'} colours a slot. broken: true stripes the full slots. */
  function ring({ cells, marks = [], mid = '', sub = '', tap = false, hit = {}, broken = false }) {
    const n = cells.length, w = 360 / n, p = (r, a) => point(r, a).map(v => v.toFixed(1)).join(' ');
    const slots = cells.map((c, i) => {
      const a = i * w, b = a + w, [x, y] = point(n > 8 ? 85 : n > 4 ? 82 : 87, a + w / 2), [ix, iy] = point(n > 4 ? 60 : 58, a + w / 2);
      const full = c !== '', bad = broken && full;
      const fill = hit[i] ? `var(--${hit[i]})` : bad ? 'url(#stripes)' : full ? 'var(--ink)' : 'var(--cell)';
      const ink = hit[i] ? 'var(--onmark)' : full && !bad ? 'var(--bg)' : 'var(--ink)';
      return `<g ${tap ? `data-tap="${i}" role="button" tabindex="0" aria-label="Slot ${i}"` : ''}><path d="M${p(104, a)}A104 104 0 0 1 ${p(104, b)}L${p(48, b)}A48 48 0 0 0 ${p(48, a)}Z" fill="${fill}" stroke="var(--stage)" stroke-width="4"/>`
        + `<text x="${x}" y="${y}" font-size="${n > 8 ? 15 : 20}" font-weight="700" fill="${ink}">${esc(c)}</text>`
        + `<text x="${ix}" y="${iy}" font-size="${n > 8 ? 9.5 : 12}" fill="${ink}" opacity=".75">${i}</text></g>`;
    }).join('');
    const same = marks.length > 1 && marks[0].at === marks[1].at, off = Math.min(13, w / 3);
    const tags = marks.filter(m => m.at < n).map((m, j) =>
      `<g data-mark="${m.name}" data-angle="${(m.at + .5) * w + (same ? (j ? off : -off) : 0)}"><path d="M0-105L8-120H-8Z" fill="var(--${m.kind})"/><g><rect x="-24" y="-12" width="48" height="24" rx="6" fill="var(--${m.kind})"/><text font-size="15" font-weight="700" fill="var(--onmark)">${m.name}</text></g></g>`).join('');
    return `<svg viewBox="-178 -148 356 296" text-anchor="middle" dominant-baseline="central" role="group" aria-label="Ring of ${n} slots"><defs><pattern id="stripes" width="9" height="9" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><rect width="9" height="9" fill="var(--cell)"/><rect width="3" height="9" fill="var(--rule)"/></pattern></defs>${slots}`
      + `<text y="${sub ? -7 : 0}" font-size="${mid.length > 5 ? 15 : 21}" font-weight="700" fill="var(--ink)">${esc(mid)}</text>${sub ? `<text y="13" font-size="12" fill="var(--ink)">${esc(sub)}</text>` : ''}${tags}</svg>`;
  }

  /* The same slots as a straight row. extra: {text, name, broken} is what sits behind the array.
     hit: {slot: 'write'|'read'} outlines a slot. */
  function cells({ cells, marks = [], extra, broken = false, hit = {} }) {
    const n = cells.length;
    const under = i => marks.filter(m => m.at === i);
    return `<div class="cells" style="grid-template-columns:repeat(${n},minmax(0,1fr))${extra ? ' 6px minmax(0,1.35fr)' : ''}">`
      + cells.map((c, i) => `<div class="${c === '' || c === '?' ? 'off' : broken ? 'broken' : 'on'} ${hit[i] ? 'hit-' + hit[i] : ''}">${esc(c)}</div>`).join('')
      + (extra ? `<i></i><div class="${extra.broken ? 'broken' : extra.text === '' || extra.text === '?' ? 'off' : 'on'}">${esc(extra.text)}</div>` : '')
      + cells.map((c, i) => `<span ${n > 8 && under(i).length ? `style="color:var(--${under(i)[0].kind});font-weight:700"` : ''}>${i}${n > 8 ? '' : under(i).map(m => `<b style="background:var(--${m.kind})">${m.name}</b>`).join('')}</span>`).join('')
      + (extra ? `<i></i><span>${esc(extra.name)}</span>` : '') + '</div>';
  }

  /* rows: [{name, v, tap, changed, broken}] (changed and broken are bit masks).
     fields: [[name, width, quiet]] from the top bit down. */
  function bits({ rows, fields = [], width = 8 }) {
    const at = [...Array(width).keys()].map(i => width - 1 - i);
    return `<div class="bits" style="grid-template-columns:repeat(${width},minmax(0,1fr))">`
      + fields.map(([t, w, quiet]) => `<span class="f ${quiet ? 'q' : ''}" style="grid-column:span ${w}">${esc(t)}</span>`).join('')
      + at.map(b => `<span class="n">${b}</span>`).join('')
      + rows.map(r => `<span class="t"><span>${esc(r.name)}</span><i>${hex(r.v)}</i></span>` + at.map(b => {
        const one = r.v >> b & 1, cls = `b ${r.broken >> b & 1 ? 'broken' : one ? 'on' : 'off'} ${r.changed >> b & 1 ? 'new' : ''}`;
        return r.tap ? `<button class="${cls}" data-tap="${b}" aria-label="Bit ${b} of ${esc(r.name)}, now ${one}">${one}</button>` : `<span class="${cls}">${one}</span>`;
      }).join('')).join('') + '</div>';
  }

  /* What the main loop does, in order, and the gap in which the interrupt hits. */
  function time({ main, at, tick }) {
    const gap = i => i === at ? `<div class="i">${esc(tick)}</div>` : '<div class="g"></div>';
    return `<div class="time" style="grid-template-columns:repeat(${main.length * 2 + 1},minmax(0,1fr))">` + gap(0) + main.map((m, i) => `<div class="m">${esc(m)}</div>` + gap(i + 1)).join('') + '</div>';
  }

  /* A listing. now: the line that just ran. gone: lines that were deleted. */
  const prog = (lines, now = -1, gone = []) => `<pre class="prog">${lines.map((l, i) => `<span class="${i === now ? 'now' : gone.includes(i) ? 'gone' : ''}">${gone.includes(i) ? l.match(/^ */)[0] + `<i class="cut">${colour(l.trimStart())}</i>` : colour(l) || ' '}</span>`).join('')}</pre>`;

  /* Variables and their values. list: [[name, value, changed]] */
  const vars = (title, list) => `<div class="vars"><b>${esc(title)}</b>${list.map(([n, v, c]) => `<span class="${c ? 'new' : ''}"><span>${esc(n)}</span><span>${esc(v)}</span></span>`).join('')}</div>`;

  /* Boxes with arrows between them. nodes: [[text, x, y]] (centre of the box). view: the SVG viewBox. w, bh: the size of a box.
     edges: [{d: SVG path, x, y: place of the label, t: label, ev: true (an event, coral text), down: true (coral label)}].
     st: the active node. hot: the edge just taken. bad: a striped node. mid, sub: text at midAt. */
  function chart({ nodes, edges, view, h = 280, w = 104, bh = 48, st = -1, hot = -1, bad = -1, mid = '', sub = '', midAt = [0, 0], tap = false, name = 'State diagram' }) {
    const head = (id, c) => `<marker id="${id}" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="13" markerHeight="13" markerUnits="userSpaceOnUse" orient="auto"><path d="M0 0L10 5L0 10Z" fill="var(--${c})"/></marker>`;
    return `<svg viewBox="${view}" style="height:${h}px;min-height:0" text-anchor="middle" dominant-baseline="central" role="group" aria-label="${name}${st >= 0 && nodes[st] ? ', ' + nodes[st][0] + ' is active' : ''}"><defs>${head('tip', 'mute')}${head('tiphot', 'read')}<pattern id="stripes" width="9" height="9" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><rect width="9" height="9" fill="var(--cell)"/><rect width="3" height="9" fill="var(--rule)"/></pattern></defs>`
      + edges.map((e, i) => {
        const size = e.t.length * 8.2 + 12, on = i === hot;
        return `<path d="${e.d}" stroke="var(--${on ? 'read' : 'mute'})" stroke-width="${on ? 5 : 2.5}" fill="none" marker-end="url(#${on ? 'tiphot' : 'tip'})"/>`
          + (e.down ? `<rect x="${e.x - size / 2}" y="${e.y - 11}" width="${size}" height="22" rx="6" fill="var(--write)"/>` : '')
          + `<text x="${e.x}" y="${e.y}" font-size="13.5" font-weight="700" fill="var(--${e.down ? 'onmark' : e.ev ? 'write' : 'ink'})">${esc(e.t)}</text>`;
      }).join('')
      + nodes.map(([t, x, y], i) => {
        const on = i === st, no = i === bad;
        return `<g ${tap ? `data-tap="${i}" role="button" tabindex="0" aria-label="${t}"` : ''}><path d="M${x - w / 2 + 16} ${y - bh / 2}h${w - 32}a16 16 0 0 1 16 16v${bh - 32}a16 16 0 0 1 -16 16h${32 - w}a16 16 0 0 1 -16 -16v${32 - bh}a16 16 0 0 1 16 -16Z" fill="${no ? 'url(#stripes)' : on ? 'var(--ink)' : 'var(--cell)'}" stroke="var(--${on || no ? 'ink' : 'rule'})" stroke-width="2.5"/>`
          + `<text x="${x}" y="${y}" font-size="14.5" font-weight="700" fill="var(--${on && !no ? 'bg' : 'ink'})">${t}</text></g>`;
      }).join('')
      + `<text x="${midAt[0]}" y="${midAt[1]}" font-size="25" font-weight="700" fill="var(--ink)">${esc(mid)}</text><text x="${midAt[0]}" y="${midAt[1] + 24}" font-size="12.5" fill="var(--mute)">${esc(sub)}</text></svg>`;
  }

  /* A terminal. out: lines of text. A line that starts with (gdb), $ or # is something you typed.
     mark: text to highlight. top: true starts at the first line, not the newest. h: height in px. */
  const term = (out, { mark = [], top = false, h } = {}) => `<div class="term ${top ? 'top' : ''}" ${h ? `style="height:${h}px"` : ''}><pre>${out.map(l => {
    const m = l.match(/^(\d+\t)(.*)$/), hit = mark.some(t => l.includes(t));
    return `<span class="${/^(\(gdb\)|[$#]) /.test(l) ? 'cmd' : ''} ${hit ? 'now' : ''}">${m ? m[1] + colour(m[2]) : esc(l)}</span>`;
  }).join('')}</pre></div>`;

  /* Who has the CPU, over time. One row per task or interrupt, the most urgent on top.
     rows: [{name, kind, run: [[from, to, text]], ready: [[from, to]], blocked: [[from, to, text]], broken: [[from, to, text]]}]
       kind: 'write' (an interrupt or the hardware), 'read' or nothing (white). run: has the CPU, solid.
       ready: wants the CPU but doesn't have it, dashed. blocked: sleeps or waits, a thin line. broken: lost or too late, stripes.
     from, to: the times at the edges. now: a line at this time. ticks: [[time, label]] under the rows.
     marks: [{row, at, text, kind}]: a short event above a row. h: height of a row in px. */
  function lanes({ rows, from = 0, to, now, ticks = [], marks = [], h = 44 }) {
    const x = t => ((Math.min(to, Math.max(from, t)) - from) / (to - from) * 100).toFixed(2);
    const bar = (cls, kind) => ([a, b, text = '']) => b <= from || a >= to ? '' : `<i class="${cls} ${kind ? 'k-' + kind : ''}" style="left:${x(a)}%;width:max(3px,${(x(b) - x(a)).toFixed(2)}%)">${text === '' ? '' : `<s>${esc(text)}</s>`}</i>`;
    return `<div class="lanes" style="--h:${h}px">` + rows.map((r, i) => `<b>${esc(r.name)}</b><div class="lane-row">`
      + (r.blocked || []).map(bar('sleep')).join('') + (r.ready || []).map(bar('ready')).join('') + (r.run || []).map(bar('run', r.kind)).join('') + (r.broken || []).map(bar('broken')).join('')
      + marks.filter(m => m.row === i).map(m => `<em class="k-${m.kind || 'ink'}" style="left:${x(m.at)}%">${esc(m.text || '')}</em>`).join('')
      + (now === undefined ? '' : `<u style="left:${x(now)}%"></u>`) + '</div>').join('')
      + (ticks.length ? `<b></b><div class="lane-ticks">${ticks.map(([t, l]) => `<span class="${x(t) > 90 ? 'end' : x(t) < 5 ? 'start' : ''}" style="left:${x(t)}%">${esc(l)}</span>`).join('')}</div>` : '') + '</div>';
  }

  /* Signals on wires. rows: [{name, v: [0|1|null...], kind: 'write'|'read', bad: [index...]}], one value per step; null is unknown.
     now: the step that is happening. labels: text under each step. */
  function wave({ rows, now = -1, labels = [] }) {
    const n = Math.max(...rows.map(r => r.v.length)), W = 320, w = W / n, H = 58;
    return `<svg class="wave" viewBox="0 0 ${W} ${rows.length * H + 20}" style="height:auto;min-height:0" role="img" aria-label="${esc(rows.map(r => r.name).join(', '))}">`
      + (now >= 0 ? `<rect x="${now * w}" y="0" width="${w}" height="${rows.length * H}" fill="var(--rule)" opacity=".45"/>` : '')
      + rows.map((r, i) => {
        const y = v => i * H + (v ? 24 : 50); let d = '', last = null;
        r.v.forEach((v, j) => { if (v === null) { last = null; return; } d += last === null ? `M${j * w} ${y(v)}` : last !== v ? `V${y(v)}` : ''; d += `H${(j + 1) * w}`; last = v; });
        return `<text x="0" y="${i * H + 14}" font-size="13" font-weight="700" fill="var(--mute)">${esc(r.name)}</text>`
          + (r.bad || []).map(j => `<rect x="${j * w}" y="${i * H + 22}" width="${w}" height="30" fill="none" stroke="var(--ink)" stroke-width="1.5" stroke-dasharray="3 3"/>`).join('')
          + `<path d="${d}" fill="none" stroke="var(--${r.kind || 'ink'})" stroke-width="3"/>`;
      }).join('')
      + labels.map((l, j) => `<text x="${(j + .5) * w}" y="${rows.length * H + 14}" font-size="12" text-anchor="middle" fill="var(--${j === now ? 'ink' : 'mute'})">${esc(l)}</text>`).join('') + '</svg>';
  }

  /* ---------- controls: each returns HTML ---------- */

  const btn = (id, text, kind = '', o = {}) => `<button data-do="${id}" ${o.v === undefined ? '' : `data-v="${o.v}"`} class="${kind}" ${o.pressed === undefined ? '' : `aria-pressed="${o.pressed}"`} ${o.off ? 'disabled' : ''}>${esc(text)}</button>`;
  const row = (...b) => `<div class="row">${b.join('')}</div>`;
  const nums = (id, label, from, to, now) => `<span class="lab">${esc(label)}</span><div class="nums" role="group" aria-label="${esc(label)}">${[...Array(to - from + 1).keys()].map(i => btn(id, i + from, '', { v: i + from, pressed: i + from === now })).join('')}</div>`;
  /* The value and the label are set after drawing, so the slider survives being dragged. */
  const slider = (id, min, max) => `<label class="lab" for="in-${id}" id="lab-${id}"></label><input type="range" id="in-${id}" data-in="${id}" min="${min}" max="${max}">`;

  /* ---------- the Predict part ---------- */

  /* ask() returns plain data: {text, line, ans} and one of
       tap: true          tap something in the picture
       choices: [[v, label]]   buttons
       start: number      tap bits to build the answer, then Check
     pic(q, z) draws it (z.done, z.guess, z.pick). why(q) explains the answer. */
  function quiz({ ask, pic, why, ready }) {
    const next = z => Object.assign(z, { q: ask(), done: false, ok: false, pick: null }, { guess: null });
    const answer = (z, v) => {
      if (z.done) return;
      Object.assign(z, { done: true, pick: v, ok: v === z.q.ans });
      z.streak = z.ok ? z.streak + 1 : 0; z.best = Math.max(z.best, z.streak);
    };
    return {
      id: 'predict', name: 'Predict',
      init: () => next({ streak: 0, best: 0 }),
      view(z) {
        const q = z.q; if (q.start !== undefined && z.guess === null) z.guess = q.start;
        const small = q.choices?.every(c => String(c[1]).length < 3);
        const c = (q.choices || []).map(([v, t]) => btn('pick', t, z.done ? v === q.ans ? 'go' : v === z.pick ? 'broken' : '' : '', { v, off: z.done }));
        return {
          pic: pic(q, z), line: q.line,
          say: z.done ? (z.ok ? 'Yes: ' : 'Not quite: ') + why(q) : q.text,
          ctl: (c.length ? small ? `<div class="nums">${c.join('')}</div>` : row(...c) : '')
            + row(...(q.start === undefined ? [] : [btn('check', 'Check', z.done ? '' : 'go', { off: z.done })]), btn('next', 'Next question', z.done ? 'go' : '', { off: !z.done }))
            + `<div class="streak">${[0, 1, 2, 3, 4].map(i => `<i class="${i < z.streak ? 'on' : ''}"></i>`).join('')}<span>${z.streak} in a row</span></div>`,
          low: `<section><h2>${z.best >= 5 ? 'You’re ready to write it' : 'Get five in a row'}</h2>${ready}</section>`
        };
      },
      tap(z, v) { if (z.done) return; if (z.q.start !== undefined) z.guess ^= 1 << v; else if (z.q.tap) answer(z, v); },
      on: { pick: (z, v) => answer(z, v), check: z => answer(z, z.guess), next }
    };
  }

  /* ---------- the Code part ---------- */

  /* Walks through a whole program beside its picture.
     lines: the program. steps: [{ln, say, main, ...what pic needs}], every line in the order it runs;
     main: true when that line is in main(), or where the second button should stop. big: the text
     of that button. means(i): what line i means, or '' if it can't be tapped. */
  function code({ lines, steps, means, pic, intro, low, big = 'Whole call' }) {
    const end = steps.length - 1;
    return {
      id: 'code', name: 'Code',
      init: () => ({ at: -1, ask: -1 }),
      view: s => ({
        pic: pic(steps[Math.max(0, s.at)], s.at < 0),
        say: s.ask >= 0 ? means(s.ask) : s.at < 0 ? intro : steps[s.at].say,
        code: { lines, means, now: s.at < 0 ? -1 : steps[s.at].ln, ask: s.ask },
        ctl: row(s.at === end ? btn('reset', 'Start again', 'go') : btn('line', 'Next line', 'go'), btn('call', big, '', { off: s.at === end }), btn('back', 'Back', '', { off: s.at < 0 })), low
      }),
      ask(s, i) { s.ask = s.ask === i ? -1 : i; },
      on: {
        line(s) { s.ask = -1; s.at = Math.min(end, s.at + 1); },
        call(s) { s.ask = -1; do s.at++; while (s.at < end && !steps[s.at].main); },
        back(s) { s.ask = -1; s.at--; }
      }
    };
  }

  /* ---------- the Write it step ---------- */

  /* What to write on the laptop, with hints that open one at a time.
     tasks: [{name, sig (its C line), what, pic (HTML), nudge, steps: [text]}].
     folder: the kata's folder. For an exercise outside c-katas, use run instead: [[where, [commands]]], where is 'On the laptop' or 'On the board'.
     after: the last paragraph (HTML). low: extra sections. */
  function write({ tasks, folder, run = [['On the laptop', ['cd ~/microzed-linux/practice', 'cd c-katas/' + folder, 'make']]], name = 'Write it', label = 'Write them in this order', low = '',
    intro = 'Open this folder, write your code in <code>exercise.c</code>, and run <code>make</code> after each function. More checks pass each time.', first = 'Try each function on your own first. The steps are nearly the answer.',
    after = 'When all checks pass, <code>make diff</code> compares your code with the model solution.' }) {
    const sh = lines => `<pre class="prog">${lines.map(l => `<span>${esc(l)}</span>`).join('')}</pre>`;
    return {
      id: 'write', name,
      init: () => ({ f: 0, open: tasks.map(() => 0) }),
      view(s) {
        const t = tasks[s.f], n = s.open[s.f];
        return {
          pic: t.pic, say: t.what, line: t.sig,
          ctl: `<span class="lab">${esc(label)}</span>` + row(...tasks.map((x, i) => btn('f', x.name, '', { v: i, pressed: i === s.f })))
            + (n > 0 ? `<div class="hint">${esc(t.nudge)}</div>` : '') + (n > 1 ? `<div class="hint"><ol>${t.steps.map(x => `<li>${esc(x)}</li>`).join('')}</ol></div>` : '')
            + (n < 2 ? row(btn('hint', n ? 'Still stuck: show the steps' : 'Give me a hint')) : ''),
          low: `<section>${run.map(([where, lines], i) => `<h2>${esc(where)}</h2>${i ? '' : `<p>${intro}</p>`}${sh(lines)}`).join('')}<p>${first}</p><p>${after}</p></section>${low}`
        };
      },
      on: { f(s, i) { s.f = i; }, hint(s) { s.open[s.f]++; } }
    };
  }

  /* ---------- the page ---------- */

  let L, S = { part: '', step: {}, st: {} }, timer = 0, was = {}, angles = {};
  const part = () => L.parts.find(p => p.id === S.part) || L.parts[0];
  const node = () => { const p = part(); return p.steps ? p.steps.find(s => s.id === S.step[p.id]) || p.steps[0] : p; };
  const key = () => part().id + '/' + node().id;
  const state = () => S.st[key()] ??= node().init();
  /* Only touch the page where the HTML changed: keeps focus, scroll and a dragged slider. */
  const fill = (id, html) => { if (was[id] !== html) { was[id] = html; $(id).innerHTML = html; } };

  function draw() {
    const p = part(), n = node(), s = state(), v = n.view(s), f = document.activeElement?.dataset || {};
    const again = f.do ? `[data-do="${f.do}"]${f.v === undefined ? '' : `[data-v="${f.v}"]`}` : f.tap ? `[data-tap="${f.tap}"]` : '';
    fill('steps', p.steps ? p.steps.map(q => `<button data-step="${q.id}" aria-pressed="${q === n}">${esc(q.name)}</button>`).join('') : '');
    fill('pic', v.pic); fill('say', esc(v.say)); fill('line', colour(v.line || '')); $('line').hidden = !v.line;
    listing(v.code); fill('ctl', v.ctl); fill('low', v.low || '');
    for (const [id, o] of Object.entries(v.sliders || {})) { $('in-' + id).value = o.value; $('lab-' + id).textContent = o.label; }
    if (again && !document.activeElement?.matches(again)) document.querySelector(again + ':not(:disabled)')?.focus({ preventScroll: true });
    marks();
  }

  /* Drawn once, then only the classes change, so the scroll position stays. */
  function listing(c) {
    const box = $('listing'); box.hidden = !c; box.closest('.stage').classList.toggle('coding', !!c); if (!c) return;
    fill('listing', c.lines.map((l, i) => `<span ${c.means(i) ? `data-ln="${i}" role="button" tabindex="0"` : ''}>${colour(l) || ' '}</span>`).join(''));
    [...box.children].forEach((e, i) => { e.className = (i === c.now ? 'now ' : '') + (i === c.ask ? 'ask' : ''); });
    const id = key() + c.now; if (box.dataset.at === id) return; box.dataset.at = id;
    const e = box.children[Math.max(0, c.now)]; box.scrollTop = c.now < 0 ? 0 : e.offsetTop - box.clientHeight / 2;
  }

  function marks() {
    const list = [...document.querySelectorAll('[data-mark]')].map(g => {
      const to = +g.dataset.angle, id = key() + g.dataset.mark, from = angles[id] ?? to;
      let d = ((to - from) % 360 + 360) % 360; if (d > 300) d -= 360;
      return { g, id, from, d };
    });
    const place = k => list.forEach(({ g, id, from, d }) => {
      const a = angles[id] = from + d * k;
      g.firstChild.setAttribute('transform', `rotate(${a})`);
      g.lastChild.setAttribute('transform', `translate(${150 * Math.sin(a * Math.PI / 180)} ${-133 * Math.cos(a * Math.PI / 180)})`);
    });
    if (matchMedia('(prefers-reduced-motion:reduce)').matches || list.every(m => Math.abs(m.d) < .1)) return place(1);
    const t0 = performance.now(), run = t => {
      const k = Math.min(1, Math.max(0, (t - t0) / 280)); if (!list.every(m => m.g.isConnected)) return;
      place(1 - (1 - k) ** 3); if (k < 1) requestAnimationFrame(run);
    };
    place(0); requestAnimationFrame(run);
  }

  /* A part with tick(s) can play: it runs while s.run is true. tick returns the next delay in ms. */
  function play() {
    clearTimeout(timer); const n = node(), s = state();
    if (n.tick && s.run) timer = setTimeout(() => { const d = n.tick(s); draw(); timer = setTimeout(play, d - 100); }, 100);
  }
  function go() {
    const old = S.st[key()]; if (old?.run) old.run = false;
    const h = location.hash.slice(1); S.part = L.parts.some(p => p.id === h) ? h : L.parts[0].id;
    document.querySelectorAll('nav a').forEach(a => a.hash === '#' + S.part ? a.setAttribute('aria-current', 'page') : a.removeAttribute('aria-current'));
    clearTimeout(timer); draw();
    const i = here(); if (i >= 0) save({ ...load(), last: { id: lessons[i].id, part: S.part } });
  }

  /* All lessons, in the order of the short path in practice/README.md. The main page and the links between lessons use this list.
     id: the file name without .html. name: the page's own title. */
  const lessons = [
    ['ring-buffer', 'Ring buffer', 'C kata 01', 'A few slots of memory, used again and again'],
    ['register-field', 'Register bits', 'C kata 05', 'Change some bits and leave the others alone'],
    ['bug-hunt', 'Bug hunt', 'C kata 13', 'Let gdb and other tools show you the bug'],
    ['tick-timers', 'Tick timers', 'C kata 06', 'Do several things, each at its own pace'],
    ['state-machine', 'State machine', 'C kata 07', 'Remember where you are, and never wait'],
    ['gpio-tick', 'Pins and the tick', 'STM32 01', 'Switch a pin, and count milliseconds'],
    ['isr-shared-data', 'Sharing data with an interrupt', 'C kata 12', 'Safe, even when it comes at a bad moment'],
    ['uart-rx', 'Receiving on the UART', 'STM32 03', 'Catch every byte while the main loop is busy'],
    ['hardfault', 'HardFault', 'STM32 05', 'Find the line that crashed the chip'],
    ['tasks', 'Tasks and priorities', 'FreeRTOS 01', 'Several loops, and who gets the CPU'],
    ['queue-from-isr', 'Queue from an interrupt', 'FreeRTOS 02', 'Hand data from an interrupt to a task'],
    ['mutex', 'Mutex', 'FreeRTOS 03', 'Two tasks share something, one at a time'],
    ['task-notify', 'Task notifications', 'FreeRTOS 04', 'Wake one task without a queue'],
    ['char-driver', 'Character driver', 'Linux 04', 'A kernel module you can read like a file'],
    ['device-tree', 'Device tree and drivers', 'Linux 05', 'How a driver finds its hardware'],
    ['driver-irq', 'Interrupts in a driver', 'Linux 06', 'Let a program sleep until something happens'],
    ['adc-dma', 'ADC and DMA', 'STM32 07', 'Collect samples without using the CPU'],
    ['i2c', 'I²C', 'STM32 08', 'Talk to other chips over two wires']
  ].map(([id, name, goes, text]) => ({ id, name, goes, text }));

  /* What this browser remembers: { last: {id, part}, done: {id: 1} }. It can fail (private window), and then nothing is kept. */
  const KEY = 'microzed-lessons';
  const load = () => { try { const d = JSON.parse(localStorage.getItem(KEY)); return { last: d?.last, done: d?.done || {} }; } catch { return { done: {} }; } };
  const save = d => { try { localStorage.setItem(KEY, JSON.stringify(d)); return true; } catch { return false; } };

  /* "All lessons" above the title, and the next lesson at the end. */
  const here = () => lessons.findIndex(l => l.name === document.querySelector('header h1')?.textContent);
  function links() {
    const i = here(), next = lessons[i + 1]; if (i < 0) return;
    document.querySelector('header').insertAdjacentHTML('beforebegin', `<div class="in home"><a href="index.html">All lessons</a><span>${i + 1} of ${lessons.length}</span></div>`);
    $('main').insertAdjacentHTML('afterend', `<footer class="in"><a href="${next ? next.id : 'index'}.html"><span>${next ? 'Next lesson' : 'This was the last one'}</span><b>${esc(next ? next.name : 'All lessons')}</b></a></footer>`);
  }

  function lesson(def) {
    L = def;
    links();
    $('nav').innerHTML = L.parts.map(p => `<a href="#${p.id}">${esc(p.name)}</a>`).join('');
    $('main').innerHTML = '<div class="stage"><div class="steps" id="steps"></div><div class="pic" id="pic"></div><div class="side"><p class="say" id="say" aria-live="polite"></p><pre class="line" id="line"></pre><pre class="code" id="listing" hidden aria-label="The program. Tap a line to see what it means."></pre><div id="ctl"></div></div></div><div class="low" id="low"></div>';
    const act = t => {
      const n = node(), s = state(), num = v => v === undefined || v === '' || isNaN(v) ? v : +v;
      if (t.dataset.ln) n.ask(s, +t.dataset.ln);
      else if (t.dataset.step) { if (s.run) s.run = false; S.step[part().id] = t.dataset.step; }
      else if (t.dataset.tap !== undefined) n.tap?.(s, +t.dataset.tap);
      else if (t.dataset.do === 'reset' && !n.on?.reset) S.st[key()] = n.init();
      else n.on[t.dataset.do](s, num(t.dataset.v));
      draw(); play();
    };
    $('main').addEventListener('click', e => { const t = e.target.closest('[data-do],[data-tap],[data-step],[data-ln]'); if (t && !t.disabled) act(t); });
    $('main').addEventListener('keydown', e => { const t = e.target.closest('g[data-tap],[data-ln]'); if (t && (e.key === 'Enter' || e.key === ' ')) { e.preventDefault(); act(t); } });
    $('main').addEventListener('input', e => { const id = e.target.dataset.in; if (id) { node().on[id](state(), +e.target.value); draw(); } });
    addEventListener('hashchange', go);
    const start = d => { if (d?.st) { S = d; for (const s of Object.values(S.st)) if (s.run) s.run = false; if (!location.hash && S.part && S.part !== L.parts[0].id) history.replaceState(null, '', '#' + S.part); } go(); };
    const hot = window.claude?.hot;
    hot?.snapshot?.(() => S);
    if (hot?.ready) hot.ready(start); else start(hot?.data);
  }

  return { lesson, lessons, load, save, quiz, code, write, ring, cells, bits, time, chart, term, lanes, wave, prog, vars, btn, row, nums, slider, esc, colour, hex, bin, rnd };
})();
