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
  /* Shell scripts (Kit.lesson({ shell: true })): the words that C doesn't have, and # comments. */
  const SHELL = /^(?:then|fi|elif|done|esac|in)$/;
  let shell = false;
  function colour(text) {
    if (shell && text.includes('\n')) return text.split('\n').map(colour).join('\n');
    if (shell && /^\s*#/.test(text)) return `<i class="c">${esc(text)}</i>`;
    let out = '', end = 0;
    for (const m of text.matchAll(ANY)) {
      const cls = TOKENS[m.slice(1).findIndex(g => g !== undefined)][0] || (shell && SHELL.test(m[0]) ? 'k' : '');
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
     hit: {slot: 'write'|'read'} outlines a slot. from: the number of the first slot, for a second row. */
  function cells({ cells, marks = [], extra, broken = false, hit = {}, from = 0 }) {
    const n = cells.length;
    const under = i => marks.filter(m => m.at === i);
    return `<div class="cells" style="grid-template-columns:repeat(${n},minmax(0,1fr))${extra ? ' 6px minmax(0,1.35fr)' : ''}">`
      + cells.map((c, i) => `<div class="${c === '' || c === '?' ? 'off' : broken ? 'broken' : 'on'} ${hit[i] ? 'hit-' + hit[i] : ''}">${esc(c)}</div>`).join('')
      + (extra ? `<i></i><div class="${extra.broken ? 'broken' : extra.text === '' || extra.text === '?' ? 'off' : 'on'}">${esc(extra.text)}</div>` : '')
      + cells.map((c, i) => `<span ${n > 8 && under(i).length ? `style="color:var(--${under(i)[0].kind});font-weight:700"` : ''}>${i + from}${n > 8 ? '' : under(i).map(m => `<b style="background:var(--${m.kind})">${m.name}</b>`).join('')}</span>`).join('')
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
      + marks.filter(m => m.row === i).map(m => `<em class="k-${m.kind || 'ink'}${x(m.at) > 85 ? ' left' : ''}" style="left:${x(m.at)}%">${esc(m.text || '')}</em>`).join('')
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
          low: `<section>${run.map(([where, lines], i) => `<h2>${esc(where)}</h2>${i ? '' : `<p>${intro}</p>`}${sh(lines)}`).join('')}<p>${first}</p><p>${after}</p><p>Then read “Recap”, above.</p></section>${low}`
        };
      },
      on: { f(s, i) { s.f = i; }, hint(s) { s.open[s.f]++; } }
    };
  }

  /* ---------- the drawing of each lesson, on the main page and under "In short" ---------- */

  /* 56 by 56. Coral, blue, solid and outline mean the same as in the lessons. */
  const box = (x, y, w, h, c) => `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="3" class="${c}"/>`;
  const dot = (x, y, r, c) => `<circle cx="${x}" cy="${y}" r="${r}" class="${c}"/>`;
  const line = (d, c) => `<path d="${d}" class="${c}"/>`;
  const slot = k => { const p = (r, a) => `${(28 + r * Math.sin(a * Math.PI / 180)).toFixed(1)} ${(28 - r * Math.cos(a * Math.PI / 180)).toFixed(1)}`, a = k * 45 + 3, b = a + 39; return `M${p(24, a)}A24 24 0 0 1 ${p(24, b)}L${p(12, b)}A12 12 0 0 0 ${p(12, a)}Z`; };
  const ART = {
    'c-warm-up': box(5, 8, 20, 15, 'q') + line('M25 15.5H39V31M33.5 26L39 32L44.5 26', 'li') + box(28, 36, 22, 15, 'i'),
    'ring-buffer': [0, 1, 2, 3, 4, 5, 6, 7].map(k => line(slot(k), k === 5 ? 'w' : k === 1 ? 'r' : k > 1 && k < 5 ? 'i' : 'q')).join(''),
    'register-field': [0, 1, 2, 3].map(k => box(5 + 12 * k, 12, 9, 13, [1, 0, 1, 1][k] ? 'i' : 'q') + box(5 + 12 * k, 31, 9, 13, [1, 1, 0, 1][k] ? 'i' : 'q')).join('') + line('M17 50H38', 'lw'),
    'bug-hunt': line('M5 12H30M5 22H18M5 32H15M5 42H20', 'lq') + dot(34, 29, 13, 'li') + line('M43.5 39L52 48', 'li') + dot(34, 29, 5, 'w'),
    'tick-timers': [4, 14, 24, 34, 44].map(x => box(x, 7, 6, 11, 'i')).join('') + [4, 24, 44].map(x => box(x, 23, 6, 11, 'i')).join('') + [4, 34].map(x => box(x, 39, 6, 11, 'i')).join(''),
    'state-machine': dot(28, 12, 8, 'i') + dot(12, 42, 8, 'lq') + dot(44, 42, 8, 'lq') + line('M37 19L42 28M23 42H33M15 28L19 21', 'li'),
    'gpio-tick': box(14, 12, 28, 32, 'q') + [16, 25, 34].map(y => box(5, y, 7, 5, 'q')).join('') + [16, 34].map(y => box(44, y, 7, 5, 'q')).join('') + box(44, 25, 7, 5, 'w') + dot(22, 20, 3, 'i'),
    'isr-shared-data': box(3, 31, 17, 14, 'r') + box(36, 31, 17, 14, 'r') + box(22, 11, 12, 34, 'w'),
    'uart-rx': line('M3 16H11V40H19V16H27V40H40V16H53', 'lw'),
    'hardfault': [0, 1, 2, 3, 4, 5].map(k => box(11, 5 + 8 * k, 34, 6, k === 4 ? 'i' : 'w')).join(''),
    'tasks': box(3, 11, 11, 14, 'i') + box(26, 11, 9, 14, 'i') + box(46, 11, 7, 14, 'i') + box(15, 31, 10, 14, 'i') + box(36, 31, 9, 14, 'i') + line('M15 18H25M36 18H45M3 38H14M26 38H35M46 38H53', 'lq'),
    'queue-from-isr': line('M3 28H8', 'lw') + line('M48 28H53', 'lr') + box(12, 19, 9, 18, 'i') + box(23.5, 19, 9, 18, 'i') + box(35, 19, 9, 18, 'q'),
    'irq-priority': box(4, 34, 48, 12, 'r') + box(12, 21, 32, 12, 'q') + box(20, 8, 16, 12, 'w'),
    'mutex': line('M18 26V17A10 10 0 0 1 38 17V26', 'li') + box(12, 26, 32, 23, 'i'),
    'task-notify': line('M32 4L20 25H30L24 38', 'lw') + box(8, 42, 40, 9, 'r'),
    'sysfs': line('M10 8h22l12 12v28H10z', 'li') + box(17, 28, 20, 5, 'q') + box(17, 37, 12, 5, 'w'),
    'gpio-lines': box(5, 14, 20, 28, 'i') + line('M25 20h20M25 36h20', 'lq') + dot(47, 20, 6, 'w') + dot(47, 36, 6, 'r'),
    'boot-chain': box(4, 38, 9, 9, 'q') + box(17, 30, 9, 17, 'q') + box(30, 20, 9, 27, 'r') + box(43, 8, 9, 39, 'i'),
    'boot': box(8, 8, 26, 9, 'q') + box(8, 23, 34, 9, 'i') + box(8, 38, 26, 9, 'q') + line('M46 14V42M40 36L46 42L52 36', 'lw'),
    'char-driver': line('M13 6H34L43 15V50H13Z', 'li') + line('M20 25H36M20 33H36M20 41H29', 'lq'),
    'device-tree': line('M13 12V44H26M13 28H26', 'lq') + box(6, 5, 15, 11, 'i') + box(28, 22, 21, 11, 'q') + box(28, 39, 21, 11, 'i'),
    'tcp-server': box(4, 20, 16, 16, 'i') + line('M20 28H28M28 28V11H36M28 28V45H36', 'lw') + box(36, 3, 16, 16, 'r') + box(36, 37, 16, 16, 'r'),
    'driver-irq': line('M4 40H28', 'lq') + line('M30 8V48', 'lw') + box(34, 32, 19, 15, 'r'),
    'adc-dma': line('M4 30C10 8 18 8 25 28S42 50 52 24', 'lq') + [[7, 21], [15, 13], [23, 22.5], [31, 38], [40, 42], [49, 30]].map(([x, y]) => dot(x, y, 3.6, 'w')).join(''),
    'i2c': line('M4 34H52M4 43H52', 'li') + box(6, 10, 15, 14, 'i') + box(34, 10, 15, 14, 'q') + line('M11 24V34M16 24V43M39 24V34M44 24V43', 'li')
  };
  const art = id => `<svg class="art" viewBox="0 0 56 56" aria-hidden="true">${ART[id]}</svg>`;

  /* ---------- the first tab and the last step: every lesson has both ---------- */

  const list = l => `<ul>${l.map(t => `<li>${t}</li>`).join('')}</ul>`;

  /* "In short". is: what it is, one or two sentences (plain text). The rest is HTML: problem: [paragraph], where: [a real device],
     first: [[id of an earlier lesson, what you need from it] or just a text], then: [what you can do afterwards]. */
  function overview({ is, problem, where, first, then }) {
    const know = first.map(f => typeof f === 'string' ? f : `<a href="${f[0]}.html">${esc(lessons.find(l => l.id === f[0]).name)}</a>: ${f[1]}`);
    return {
      id: 'in-short', name: 'In short', init: () => ({}), on: {},
      view: () => ({
        pic: art(lessons[here()].id), say: is, ctl: '<a class="next" href="#see-it">See how it works</a>',
        low: `<section><h2>The problem</h2>${problem.map(t => `<p>${t}</p>`).join('')}</section><section><h2>Where you meet it</h2>${list(where)}</section>`
          + `<section><h2>Good to know first</h2>${list(know)}</section><section><h2>What you can do afterwards</h2>${list(then)}</section>`
      })
    };
  }

  /* "Recap". main: the one sentence to remember. lines: [[C from example.c, or a command after $ or (gdb), what it does]].
     rules: [HTML], three to five. file: the starter file. Lines are 34 characters at most. */
  const recap = ({ main, lines, rules, file = 'exercise.c' }) => ({
    id: 'recap', name: 'Recap', init: () => ({ hide: false }),
    view: s => ({
      pic: `<div class="recap ${s.hide ? 'hide' : ''}">${lines.map(([c, t]) => `<div><pre>${/^[$(]/.test(c) ? esc(c) : colour(c)}</pre><p>${esc(t)}</p></div>`).join('')}</div>`,
      say: main, ctl: row(btn('hide', s.hide ? 'Show the meanings' : 'Hide the meanings')),
      low: `<section><h2>The rules</h2>${list(rules)}</section><section><h2>In a week</h2><p>Come back here first. Hide the meanings, and say what each line does. Then write the exercise again, without looking at your old answer.</p><p>Commit your old answer on <code>my-answers</code>. Then this puts the empty starter back:</p><pre class="prog"><span>git restore --source=main \\</span><span>    ${file}</span></pre></section>`
    }),
    on: { hide(s) { s.hide = !s.hide; } }
  });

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

  /* The warm-up and then all lessons, in the order of the short path in practice/README.md. The main page and the links between lessons use this list.
     id: the file name without .html. name: the page's own title. */
  const lessons = [
    ['c-warm-up', 'C warm-up', 'C kata 00', 'Pointers, structs and volatile, from zero'],
    ['ring-buffer', 'Ring buffer', 'C kata 01', 'A few slots of memory, used again and again'],
    ['register-field', 'Register bits', 'C kata 05', 'Change some bits and leave the others alone'],
    ['bug-hunt', 'Bug hunt', 'C kata 13', 'Let gdb and other tools show you the bug'],
    ['tick-timers', 'Tick timers', 'C kata 06', 'Do several things, each at its own pace'],
    ['state-machine', 'State machine', 'C kata 07', 'Remember where you are, and never wait'],
    ['gpio-tick', 'Pins and the tick', 'STM32 01', 'Switch a pin, and count milliseconds'],
    ['isr-shared-data', 'Sharing data with an interrupt', 'C kata 12', 'Safe, even when it comes at a bad moment'],
    ['uart-rx', 'Receiving on the UART', 'STM32 03', 'Catch every byte while the main loop is busy'],
    ['hardfault', 'HardFault', 'STM32 05', 'Find the line that crashed the chip'],
    ['adc-dma', 'ADC and DMA', 'STM32 07', 'Collect samples without using the CPU'],
    ['i2c', 'I²C', 'STM32 08', 'Talk to other chips over two wires'],
    ['tasks', 'Tasks and priorities', 'FreeRTOS 01', 'Several loops, and who gets the CPU'],
    ['queue-from-isr', 'Queue from an interrupt', 'FreeRTOS 02', 'Hand data from an interrupt to a task'],
    ['irq-priority', 'Interrupt priorities', 'C kata 17', 'Which interrupt may cut in, and which may call FreeRTOS'],
    ['mutex', 'Mutex', 'FreeRTOS 03', 'Two tasks share something, one at a time'],
    ['task-notify', 'Task notifications', 'FreeRTOS 04', 'Wake one task without a queue'],
    ['sysfs', 'Hardware as files', 'Linux 01', 'Read a sensor from a normal program'],
    ['gpio-lines', 'Pins from a program', 'Linux 02', 'Switch an LED, and sleep until a button is pressed'],
    ['boot-chain', 'How Linux boots', 'Linux 08', 'From the power switch to the login, and where it can stop'],
    ['boot', 'Starting at boot', 'Linux 03', 'Let your program start by itself, and stop it cleanly'],
    ['char-driver', 'Character driver', 'Linux 04', 'A kernel module you can read like a file'],
    ['device-tree', 'Device tree and drivers', 'Linux 05', 'How a driver finds its hardware'],
    ['driver-irq', 'Interrupts in a driver', 'Linux 06', 'Let a program sleep until something happens'],
    ['tcp-server', 'Threads and sockets', 'Linux 07', 'Answer several computers at the same time']
  ].map(([id, name, goes, text]) => ({ id, name, goes, text }));

  /* What this browser remembers: { last: {id, part}, done: {id: 1} }. It can fail (private window), and then nothing is kept. */
  const KEY = 'microzed-lessons';
  const load = () => { try { const d = JSON.parse(localStorage.getItem(KEY)); return { last: d?.last, done: d?.done || {} }; } catch { return { done: {} }; } };
  const save = d => { try { localStorage.setItem(KEY, JSON.stringify(d)); return true; } catch { return false; } };

  /* "All lessons" above the title, and the next lesson at the end. */
  const here = () => lessons.findIndex(l => l.name === document.querySelector('header h1')?.textContent);
  function links() {
    const i = here(), next = lessons[i + 1]; if (i < 0) return;
    document.querySelector('header').insertAdjacentHTML('beforebegin', `<div class="in home"><a href="index.html">All lessons</a><span>${i ? `${i} of ${lessons.length - 1}` : 'Before lesson 1'}</span></div>`);
    $('main').insertAdjacentHTML('afterend', `<footer class="in"><a href="${next ? next.id : 'index'}.html"><span>${next ? 'Next lesson' : 'This was the last one'}</span><b>${esc(next ? next.name : 'All lessons')}</b></a></footer>`);
  }

  function lesson(def) {
    L = def; shell = !!def.shell;
    if (def.short) L.parts.unshift(overview(def.short));
    if (def.recap) L.parts.at(-1).steps.push(recap(def.recap));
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

  return { lesson, lessons, load, save, art, quiz, code, write, ring, cells, bits, time, chart, term, lanes, wave, prog, vars, btn, row, nums, slider, esc, colour, hex, bin, rnd };
})();
