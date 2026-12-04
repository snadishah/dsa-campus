// The full pages: all lessons, all levels, viva practice, the race, the speed test, how it is built.
import { add, button, el, icon, rich, saved, save } from './dom.js';
import { engine } from './engine.js';
import { paintCode } from './code.js';
import { stars } from './play.js';
import { HOW_HARD } from './task.js';

const page = document.querySelector('#page'),
  still = matchMedia('(prefers-reduced-motion: reduce)');
let token = 0; // stops what an older page was still doing
export function closePage() {
  token++;
  page.hidden = true;
  page.textContent = '';
  speechSynthesis?.cancel?.();
}
function open(app, title, lead, extra = []) {
  token++;
  page.textContent = '';
  page.hidden = false;
  page.scrollTop = 0;
  const box = el('div', 'in'),
    l = lead ? rich(lead, el('p', 'lead')) : null;
  add(box, [
    el('div', 'top', [
      el('h2', '', title),
      el('div', 'row', [...extra, button('plain', [icon('close'), ' Close'], () => app.back())]),
    ]),
    l,
  ]);
  page.append(box);
  page.tabIndex = -1;
  page.focus({ preventScroll: true });
  return box;
}

/* ---------- lessons and levels ---------- */
const GROUPS = [
  ['In a line', ['array', 'search', 'queue', 'stack', 'singly', 'doubly', 'circular']],
  ['Sorting', ['sorting']],
  ['Trees', ['bst', 'avl', 'heap', 'trie', 'segment', 'huffman']],
  ['Hash tables', ['chaining', 'probing']],
  ['Graphs', ['traverse', 'dijkstra', 'spanning', 'dsu', 'topo']],
  ['Solving problems', ['recursion', 'hanoi', 'queens', 'dp']],
];
const line = (app, name, small, to, tick) =>
  button('', [el('b', '', name), tick ? icon('check') : el('small', '', small)], () => app.go(to));
export function lessonsPage(app) {
  const done = id => saved.read?.[id] || saved.tours[id],
    n = app.lessons.filter(l => done(l.id)).length,
    box = open(
      app,
      'Topics',
      `Every topic has a short explanation, a diagram, and C++ that runs line by line. From there you can switch to 3D. ${n ? `You have tried ${n} of ${app.lessons.length - 1}.` : ''}`,
    ),
    grid = el('div', 'lessons');
  for (const [name, ids] of GROUPS)
    grid.append(
      el('section', '', [
        el('h3', '', name),
        ...ids.map(id => line(app, app.lessons.find(x => x.id === id).name, '', `learn/${id}`, done(id))),
      ]),
    );
  grid.append(
    el('section', '', [
      el('h3', '', 'Try it yourself'),
      line(app, 'Exercises', `${app.exercises.length} functions to write`, 'exercises'),
      line(app, 'Write your own C++', 'it is drawn for you', 'lab'),
      line(app, 'Sorting race', 'six methods', 'race'),
      line(app, 'Speed test', 'on your computer', 'speed'),
    ]),
  );
  box.append(grid);
}
export function exercisesPage(app) {
  const n = app.exercises.filter(e => saved.solved?.[e.id]).length,
    box = open(
      app,
      'Exercises',
      `Write the missing function. The app tests it on hundreds of examples. If something is wrong, you see the smallest example that breaks it, step by step. ${n ? `You have solved ${n} of ${app.exercises.length}.` : ''}`,
    ),
    grid = el('div', 'lessons');
  for (const level of [1, 2, 3])
    grid.append(
      el('section', '', [
        el('h3', '', HOW_HARD[level]),
        ...app.exercises
          .filter(e => e.level === level)
          .map(e =>
            line(app, e.name, app.lessons.find(l => l.id === e.lesson).name, `exercise/${e.id}`, saved.solved?.[e.id]),
          ),
      ]),
    );
  box.append(
    grid,
    rich(
      '**For teachers:** an exercise is one normal C++ file with the right solution in it. Put it into the folder `exercises`, write `//@ write` above the function that the students have to write, and run `make`. The app makes the empty version and the tests by itself.',
      el('p', 'teachers'),
    ),
  );
}
export function levelsPage(app) {
  const n = Object.values(saved.stars).reduce((a, b) => a + b, 0),
    box = open(
      app,
      'You are the algorithm',
      `In every level you do by hand what the C++ does. You have three lives. ${n ? `You have ${n} of ${app.levels.length * 3} stars.` : ''}`,
    );
  box.append(
    el(
      'div',
      'cards wide',
      app.order.map((l, i) => {
        const L = app.levels[l];
        return button(
          'card',
          [
            el('b', '', [`${i + 1}. ${L.name}`, stars(saved.stars[l] || 0)]),
            el('small', '', `${L.structure}, at ${app.place(L.place).name}`),
            el('small', 'goal', L.goal),
          ],
          () => app.go(`play/${l}`),
        );
      }),
    ),
  );
}

/* ---------- viva practice ---------- */
export function vivaPage(app) {
  const box = open(
      app,
      'Viva practice',
      'Questions that you miss come back sooner. Questions that you know come back later.',
    ),
    topics = el('div', 'topics'),
    ask = el('div', 'ask');
  box.append(el('div', 'viva', [topics, ask]));
  let topic = -1,
    right = 0,
    asked = 0;
  const list = () => {
    const v = engine.viva(Date.now() % 100000, saved.viva || '');
    saved.viva = v.save;
    save();
    topics.textContent = '';
    const all = {
      name: 'All topics',
      all: v.topics.reduce((a, t) => a + t.all, 0),
      known: v.topics.reduce((a, t) => a + t.known, 0),
    };
    [all, ...v.topics].forEach((t, i) => {
      const bar = el('i');
      bar.style.width = `${(t.known / t.all) * 100}%`;
      topics.append(
        button(
          topic === i - 1 ? 'on' : '',
          [t.name, el('span', 'bar', bar)],
          () => {
            topic = i - 1;
            list();
            next();
          },
          `${t.name}: you know ${t.known} of ${t.all}`,
        ),
      );
    });
  };
  const next = () => {
    speechSynthesis?.cancel?.();
    const q = engine.question(topic);
    ask.textContent = '';
    const head = rich(q.prompt, el('h3'));
    ask.append(head);
    if (q.code) ask.append(el('div', 'code', paintCode(q.code).box));
    const choices = q.options.map((o, i) => button('choice', [el('b', '', 'ABCD'[i]), rich(o)], () => pick(i))),
      why = el('p', 'why'),
      row = el('div', 'row'),
      speak = button('plain', [icon('sound'), ' Read it to me'], () => {
        const u = new SpeechSynthesisUtterance(
          [q.prompt, ...q.options.map((o, i) => `${'ABCD'[i]}. ${o}`)].join('. ').replace(/[`*]/g, ''),
        );
        u.lang = 'en-GB';
        u.rate = 0.95;
        speechSynthesis.cancel();
        speechSynthesis.speak(u);
      });
    ask.append(...choices, why, row);
    if ('speechSynthesis' in window) row.append(speak);
    const pick = i => {
      if (choices[0].disabled) return;
      asked++;
      if (engine.answer(i)) right++;
      choices.forEach((c, k) => {
        c.disabled = true;
        if (k === q.right) c.classList.add('right');
        else if (k === i) c.classList.add('wrong');
      });
      why.append(el('b', '', i === q.right ? 'Right. ' : 'Not quite. '), rich(q.explain));
      row.textContent = '';
      const p = q.lesson && q.lesson !== 'lab' ? app.placeOf(q.lesson) : null;
      add(row, [
        button('main', 'Next question', next),
        p ? button('plain', 'See it in 3D', () => app.go(`${p.id}/${q.lesson}`)) : null,
        el('span', 'score', `${right} of ${asked} right today`),
      ]);
      row.firstChild.focus();
      list();
    };
    vivaPage.key = k => {
      const i = 'abcd'.indexOf(k.toLowerCase());
      const n = '1234'.indexOf(k);
      if (i >= 0 && k.length === 1) pick(i);
      else if (n >= 0 && k.length === 1) pick(n);
    };
  };
  list();
  next();
}

/* ---------- six ways to sort, at the same time ---------- */
export function racePage(app) {
  const box = open(
      app,
      'Sorting race',
      'Six methods sort the same 40 people. Every compare and every move takes the same time. **Yellow** is compared, **orange** is moved, **green** is finished.',
      [button('plain', 'Speed test', () => app.go('speed'))],
    ),
    me = token,
    grid = el('div', 'race'),
    bar = el('div', 'row');
  let order = 0,
    lanes = [],
    going = false;
  const ORDERS = ['Mixed up', 'Nearly sorted', 'Backwards', 'Few different'],
    seg = el(
      'div',
      'seg',
      ORDERS.map((o, i) =>
        button(i ? '' : 'on', o, e => {
          order = i;
          for (const b of seg.children) b.classList.toggle('on', b === e.currentTarget);
          deal();
        }),
      ),
    ),
    go = button('main', 'Start the race', () => {
      if (going) deal();
      else {
        if (lanes[0].at) deal();
        going = true;
        go.textContent = 'Stop';
      }
    });
  add(bar, [seg, el('span', 'push'), go]);
  box.append(bar, grid);
  const deal = () => {
    going = false;
    go.textContent = 'Start the race';
    const r = engine.race(40, order, 1 + (Date.now() % 9999)),
      most = Math.max(...r.start);
    grid.textContent = '';
    lanes = r.lanes.map(l => {
      const c = el('canvas'),
        info = el('span', 'score'),
        place = el('b');
      grid.append(el('section', '', [el('h3', '', [el('span', '', l.name), place]), c, info]));
      return { ...l, a: [...r.start], most, at: 0, c, info, place, hot: [], sum: 0, n: l.ops.length / 3 };
    });
    lanes.forEach(draw);
  };
  const draw = l => {
    const d = Math.min(2, devicePixelRatio),
      w = l.c.clientWidth,
      h = l.c.clientHeight;
    if (l.c.width !== Math.round(w * d)) {
      l.c.width = Math.round(w * d);
      l.c.height = Math.round(h * d);
    }
    const g = l.c.getContext('2d');
    g.setTransform(d, 0, 0, d, 0, 0);
    g.clearRect(0, 0, w, h);
    const s = w / l.a.length,
      done = l.at >= l.n;
    l.a.forEach((v, i) => {
      const k = 8 + ((h - 10) * v) / l.most,
        hot = l.hot.includes(i) && !done;
      g.fillStyle = hot ? (l.kind ? '#f28c38' : '#ffc93c') : done ? '#3f9a63' : '#9db4cc';
      g.beginPath();
      g.roundRect(i * s + 1, h - k, s - 2, k + 4, 3);
      g.fill();
    });
    l.info.textContent = `${l.at.toLocaleString('en')} steps${done ? '' : ''}`;
  };
  let last = performance.now(),
    carry = 0,
    finished = 0;
  const longest = () => Math.max(...lanes.map(l => l.n));
  const frame = now => {
    if (me !== token) return;
    const dt = Math.min(0.05, (now - last) / 1000);
    last = now;
    if (going) {
      if (!lanes.some(l => l.at)) finished = 0;
      carry += (dt * longest()) / (still.matches ? 2 : 16);
      const k = Math.floor(carry);
      carry -= k;
      for (const l of lanes) {
        if (l.at >= l.n) continue;
        for (let i = 0; i < k && l.at < l.n; i++, l.at++) {
          const [t, a, b] = l.ops.slice(l.at * 3, l.at * 3 + 3);
          if (t === 1) [l.a[a], l.a[b]] = [l.a[b], l.a[a]];
          if (t === 2) l.a[a] = b;
          l.hot = t === 2 ? [a] : [a, b];
          l.kind = t;
        }
        if (l.at >= l.n) l.place.textContent = ['1st', '2nd', '3rd', '4th', '5th', '6th'][finished++];
        draw(l);
      }
      if (lanes.every(l => l.at >= l.n)) {
        going = false;
        go.textContent = 'Race again';
      }
    }
    requestAnimationFrame(frame);
  };
  deal();
  requestAnimationFrame(frame);
  racePage.lanes = () => lanes;
  racePage.frame = frame;
}

/* ---------- real times, measured now on this computer ---------- */
const COLOR = ['#d02c42', '#0a93a3', '#c97c00', '#3a52d6', '#0f8f57', '#b0388f'],
  time = ms =>
    ms >= 1000
      ? `${(ms / 1000).toFixed(ms < 10000 ? 1 : 0)} s`
      : ms >= 1
        ? `${ms.toFixed(ms < 10 ? 1 : 0)} ms`
        : `${(ms * 1000).toFixed(ms < 0.01 ? 1 : 0)} µs`,
  far = ms =>
    ms < 60000
      ? time(ms)
      : ms < 3.6e6
        ? `${Math.round(ms / 60000)} minutes`
        : ms < 8.64e7
          ? `${Math.round(ms / 3.6e6)} hours`
          : `${Math.round(ms / 8.64e7)} days`;
const GROW = { 'n²': n => n * n, 'n log n': n => n * Math.log2(n), n: n => n, 'log n': n => Math.log2(n), 1: () => 1 };
export function speedPage(app, which = 0) {
  const tests = engine.tests(),
    box = open(
      app,
      'Speed test',
      'These are not drawings. Our own C++ runs now, on your computer, and the clock measures it.',
      [button('plain', 'Sorting race', () => app.go('race'))],
    ),
    me = token,
    T = tests[which],
    data = T.lines.map(() => []),
    plot = el('div', 'plot'),
    side = el('div'),
    note = el('p', 'lead');
  box.append(
    el(
      'div',
      'row',
      el(
        'div',
        'seg',
        tests.map((t, i) => button(i === which ? 'on' : '', t.name, () => speedPage(app, i))),
      ),
    ),
    el('div', 'chart', [plot, side]),
    note,
  );
  const S = (n, a = {}, ...k) => {
      const e = document.createElementNS('http://www.w3.org/2000/svg', n);
      for (const q in a) e.setAttribute(q, a[q]);
      e.append(...k);
      return e;
    },
    W = 760,
    H = 450,
    L = 62,
    R = 138,
    Tp = 16,
    B = 46,
    Ns = [1000, 2000, 4000, 8000, 16000, 32000, 64000, 128000, 256000];
  const x = n => L + ((W - L - R) * Math.log(n / 1000)) / Math.log(256);
  let hover = -1;
  const draw = () => {
    const all = data
        .flat()
        .map(p => p[1])
        .filter(v => v > 0),
      lo = Math.floor(Math.log10(Math.min(...all, 0.01))),
      hi = Math.ceil(Math.log10(Math.max(...all, 0.1))),
      y = v => Tp + ((H - Tp - B) * (hi - Math.log10(Math.max(v, 10 ** lo)))) / (hi - lo),
      svg = S('svg', { viewBox: `0 0 ${W} ${H}`, role: 'img', 'aria-label': `${T.name}: time against n` });
    for (let p = lo; p <= hi; p++)
      svg.append(
        S('line', { x1: L, x2: W - R, y1: y(10 ** p), y2: y(10 ** p), stroke: '#e1e7ee' }),
        S(
          'text',
          { x: L - 8, y: y(10 ** p) + 5, 'text-anchor': 'end', 'font-size': 14, fill: '#4d5d72' },
          time(10 ** p).replace('.0', ''),
        ),
      );
    for (const n of [1000, 4000, 16000, 64000, 256000])
      svg.append(
        S(
          'text',
          { x: x(n), y: H - B + 22, 'text-anchor': 'middle', 'font-size': 14, fill: '#4d5d72' },
          n.toLocaleString('en'),
        ),
      );
    svg.append(
      S(
        'text',
        { x: (L + W - R) / 2, y: H - 3, 'text-anchor': 'middle', 'font-size': 14, fill: '#4d5d72' },
        'n, the number of things',
      ),
    );
    if (hover >= 0) svg.append(S('line', { x1: x(Ns[hover]), x2: x(Ns[hover]), y1: Tp, y2: H - B, stroke: '#9fb0c4' }));
    const ends = [];
    data.forEach((d, i) => {
      if (!d.length) return;
      svg.append(
        S('polyline', {
          points: d.map(([n, v]) => `${x(n).toFixed(1)},${y(v).toFixed(1)}`).join(' '),
          fill: 'none',
          stroke: COLOR[i],
          'stroke-width': 2.5,
          'stroke-linejoin': 'round',
        }),
      );
      for (const [n, v] of d)
        if (hover < 0 || Ns[hover] === n)
          svg.append(
            S('circle', {
              cx: x(n),
              cy: y(v),
              r: hover < 0 ? 3.5 : 5.5,
              fill: COLOR[i],
              stroke: '#fff',
              'stroke-width': 1.5,
            }),
          );
      const e = d[d.length - 1];
      ends.push({ i, x: x(e[0]), y: y(e[1]) });
    });
    ends.sort((a, b) => a.y - b.y);
    ends.forEach((e, k) => {
      for (const q of ends.slice(0, k)) if (Math.abs(q.x - e.x) < 110 && e.y < q.y + 18) e.y = q.y + 18;
      svg.append(
        S(
          'text',
          {
            x: e.x + 10,
            y: e.y + 5,
            'font-size': 15,
            'font-weight': 600,
            fill: '#12233a',
            stroke: '#fff',
            'stroke-width': 4,
            'paint-order': 'stroke',
          },
          T.lines[e.i].name,
        ),
      );
    });
    svg.onpointermove = e => {
      const r = svg.getBoundingClientRect(),
        px = ((e.clientX - r.left) / r.width) * W;
      let b = 0;
      Ns.forEach((n, k) => {
        if (Math.abs(x(n) - px) < Math.abs(x(Ns[b]) - px)) b = k;
      });
      if (b !== hover) {
        hover = b;
        draw();
      }
    };
    svg.onpointerleave = () => {
      hover = -1;
      draw();
    };
    plot.replaceChildren(svg);
    const n = hover >= 0 ? Ns[hover] : 0,
      rows = T.lines.map((l, i) => {
        const p = n ? data[i].find(q => q[0] === n) : null,
          e = data[i][data[i].length - 1],
          g = GROW[l.grows],
          guess = e ? (e[1] * g(1e6)) / g(e[0]) : 0,
          dot = el('span', 'dot');
        dot.style.background = COLOR[i];
        return el('tr', '', [
          el('td', '', [dot, l.name]),
          el('td', '', l.grows),
          el(
            'td',
            '',
            n
              ? p
                ? time(p[1])
                : e && n > e[0]
                  ? `about ${far((e[1] * g(n)) / g(e[0]))}`
                  : ''
              : e
                ? `about ${far(guess)}`
                : '',
          ),
        ]);
      });
    side.replaceChildren(
      el('table', '', [
        el(
          'thead',
          '',
          el('tr', '', [
            el('th', '', 'Method'),
            el('th', '', 'Grows like'),
            el('th', '', n ? `n = ${n.toLocaleString('en')}` : 'n = 1 million'),
          ]),
        ),
        el('tbody', '', rows),
      ]),
    );
  };
  const run = (i, k) => {
    if (me !== token) return;
    if (i >= T.lines.length) {
      note.textContent = `${T.about} Move the mouse over the chart to read the times. "About" means worked out from the curve, not measured.`;
      return;
    }
    const l = T.lines[i];
    if (k >= Ns.length || Ns[k] > l.most) return run(i + 1, 0);
    note.textContent = `Measuring ${l.name} with n = ${Ns[k].toLocaleString('en')} ...`;
    setTimeout(() => {
      if (me !== token) return;
      const ms = engine.measure(which, i, Ns[k]);
      data[i].push([Ns[k], Math.max(ms, 1e-5)]);
      draw();
      run(i, ms > 900 ? 99 : k + 1);
    }, 12);
  };
  draw();
  run(0, 0);
}

/* ---------- how it is built ---------- */
const BUILT = [
  [
    'You type in the search box',
    'Trie',
    'trie',
    'Each letter goes one step down. If you spell it wrong, a table of edit distances finds the closest name: "libary" still finds the library.',
  ],
  [
    'You ask for the way',
    'Graph and min-heap',
    'graph',
    'The real roads of NUST are a graph. Dijkstra takes the nearest crossing from a heap. A* also looks at the direction.',
  ],
  [
    'Roads of the map are joined',
    'Disjoint sets',
    'graph',
    'Roads that are not joined to the rest are left out, so there is always a way.',
  ],
  [
    'You go back one step in the code',
    'Array as an undo list',
    'vec',
    'Every change of the memory is written down with its old value. Going back undoes them one by one.',
  ],
  [
    'Your C++ is read',
    'Hash table',
    'hashmap',
    'Every name in the code gets a number, so the machine compares numbers and not words.',
  ],
  [
    'new and delete run',
    'AVL tree',
    'avl',
    'All blocks in use are kept in order of address, so a pointer to deleted memory is noticed at once.',
  ],
  [
    'A lost block is found',
    'Queue',
    'queue',
    'Starting from your variables, a breadth-first walk visits everything that can be reached. The rest is leaked.',
  ],
  ['A viva question is chosen', 'Min-heap', 'heap', 'The question that is due first lies on top.'],
  [
    'The levels are put in order',
    'Topological sort',
    'graph',
    'Some levels need others. The list is sorted so that you always know what you need.',
  ],
  [
    'You pile up plates in the game',
    'Stack',
    'stack',
    'Your pile is a real linked stack. The engine plays the level backwards first, so that it can always be won.',
  ],
  [
    'Methods race and are timed',
    'Six sorting methods',
    'sorts',
    'The race and the speed test run exactly these functions.',
  ],
];
export function builtPage(app) {
  const c = app.map,
    box = open(
      app,
      'How it is built',
      `The thinking is C++17, without any ready-made container: no \`vector\`, no \`map\`, no \`queue\`. Even the C++ that you write here is read and run by our own small machine. It is compiled to WebAssembly, and the 3D picture is drawn with three.js. Press a file to read it.`,
    );
  box.append(
    el('table', 'built', [
      el(
        'thead',
        '',
        el('tr', '', [
          el('th', '', 'What you do'),
          el('th', '', 'What works behind it'),
          el('th', '', 'How'),
          el('th', '', 'Our C++'),
        ]),
      ),
      el(
        'tbody',
        '',
        BUILT.map(([a, b, f, w]) =>
          el('tr', '', [
            el('td', '', a),
            el('td', '', b),
            el('td', '', w),
            el(
              'td',
              '',
              button('', `${f}.h`, () => source(app, f)),
            ),
          ]),
        ),
      ),
    ]),
    rich(
      `The campus has ${c.buildings.length} buildings, ${(c.corners.length / 2).toLocaleString('en')} crossings and ${c.streets.toLocaleString('en')} pieces of road. Outlines and roads are from OpenStreetMap (© OpenStreetMap contributors, ODbL), checked with the NUST orientation map.`,
      el('p', 'lead credit'),
    ),
  );
}
function source(app, f) {
  const box = open(app, `${f}.h`, '', [button('plain', [icon('prev'), ' All files'], () => builtPage(app))]);
  box.append(el('div', 'source', el('div', 'code', paintCode(engine.source(f)).box)));
}
