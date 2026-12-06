// Compare: methods side by side. The sorting race and the search race replay what our C++
// really did, one compare or one look per tick. The cheat sheet puts the costs in one table.
import { add, button, el, icon, rich, saved, save } from './dom.js';
import { engine } from './engine.js';
import { art } from './nav.js';
import { alive, openPage } from './pages.js';

const SPEEDS = [0.25, 0.5, 1, 2, 4],
  still = matchMedia('(prefers-reduced-motion: reduce)'),
  PLACE = n =>
    n + (n % 10 === 1 && n !== 11 ? 'st' : n % 10 === 2 && n !== 12 ? 'nd' : n % 10 === 3 && n !== 13 ? 'rd' : 'th'),
  num = n => n.toLocaleString('en');

// the switch between the four compare screens, on top of each of them
export function compareTabs(app, on) {
  return el(
    'div',
    'seg big',
    [
      ['race', 'Sorting race'],
      ['searchrace', 'Search race'],
      ['speed', 'Speed test'],
      ['bigo', 'Cheat sheet'],
    ].map(([to, name]) => button(on === to ? 'on' : '', name, () => app.swap(to))),
  );
}

// 0.25x ... 4x, remembered for both races
function speedSeg(onPick) {
  const seg = el('div', 'seg', [
    ...SPEEDS.map(s =>
      button(s === (saved.raceSpeed || 1) ? 'on' : '', `${s}×`, e => {
        saved.raceSpeed = s;
        save();
        for (const b of seg.querySelectorAll('button')) b.classList.toggle('on', b === e.currentTarget);
        onPick?.(s);
      }),
    ),
  ]);
  seg.title = 'How fast the race runs';
  return seg;
}
function choice(names, start, onPick, label) {
  const seg = el('div', 'seg', [
    label ? el('span', 'label', label) : null,
    ...names.map((o, i) =>
      button(i === start ? 'on' : '', o, e => {
        for (const b of seg.querySelectorAll('button')) b.classList.toggle('on', b === e.currentTarget);
        onPick(i);
      }),
    ),
  ]);
  return seg;
}
function sizeCanvas(c) {
  const d = Math.min(2, devicePixelRatio),
    w = c.clientWidth,
    h = c.clientHeight;
  if (c.width !== Math.round(w * d)) {
    c.width = Math.round(w * d);
    c.height = Math.round(h * d);
  }
  const g = c.getContext('2d');
  g.setTransform(d, 0, 0, d, 0, 0);
  g.clearRect(0, 0, w, h);
  return [g, w, h];
}

/* ---------- the hub ---------- */
export function comparePage(app) {
  const box = openPage(
    app,
    'Compare',
    'Two methods can give the same answer and still take very different amounts of work. Here you can see the difference: race them, time them, or read the costs in one table.',
  );
  const card = (glyph, name, about, to) =>
    button('dscard', [art(glyph), el('b', '', name), el('small', '', about)], () => app.go(to));
  box.append(
    el('div', 'shelf', [
      el('h3', '', ['Races', el('small', '', 'Watch them work, one step at a time')]),
      el('div', 'dscards', [
        card(
          'race',
          'Sorting race',
          'Up to 12 sorting methods sort the same list at the same time. Pick the ones you want.',
          'race',
        ),
        card('hunt', 'Search race', 'Six ways to find one number in a sorted list, side by side.', 'searchrace'),
      ]),
    ]),
    el('div', 'shelf', [
      el('h3', '', ['Speed tests', el('small', '', 'Real C++, timed now on your computer')]),
      el(
        'div',
        'dscards',
        engine
          .tests()
          .map((t, i) => card('clock', t.name, `${t.about} ${t.lines.map(l => l.name).join(', ')}.`, `speed/${i}`)),
      ),
    ]),
    el('div', 'shelf', [
      el('h3', '', ['Cheat sheet', el('small', '', 'For the viva')]),
      el('div', 'dscards', [
        card(
          'sheet',
          'All the costs in one table',
          'Which structure is quick at what, and how every sort and search grows.',
          'bigo',
        ),
      ]),
    ]),
  );
}

/* ---------- the sorting race ---------- */
const ORDERS = ['Mixed up', 'Nearly sorted', 'Backwards', 'Few different'],
  SIZES = [20, 40, 80],
  FIRST_SIX = 0b111111;
export function racePage(app) {
  const box = openPage(
      app,
      'Sorting race',
      'The same list, sorted by different methods at the same time. Every compare and every move takes one tick, so the fastest method is the one that does the least work. **Yellow** is compared, **orange** is moved, **green** is finished.',
      [compareTabs(app, 'race')],
    ),
    me = alive(),
    names = [
      'Bubble',
      'Selection',
      'Insertion',
      'Merge',
      'Quick',
      'Heap',
      'Shell',
      'Comb',
      'Cocktail',
      'Gnome',
      'Odd-even',
      'Radix',
    ],
    grid = el('div', 'race'),
    result = el('p', 'lead result');
  let order = 0,
    size = saved.raceSize || 40,
    mask = saved.raceLanes || FIRST_SIX,
    lanes = [],
    going = false;
  const go = button('main', 'Start', () => {
      if (going) return stop();
      if (lanes.every(l => l.at >= l.n) || lanes.some(l => l.at)) deal();
      going = true;
      go.textContent = 'Pause';
    }),
    stop = () => {
      going = false;
      go.textContent = lanes.some(l => l.at) && lanes.some(l => l.at < l.n) ? 'Go on' : 'Start';
    },
    again = button('plain', [icon('again'), ' New list'], () => deal()),
    chips = el(
      'div',
      'chips',
      names.map((n, i) => {
        const b = button((mask >> i) & 1 ? 'chip on' : 'chip', n, () => {
          const next = mask ^ (1 << i);
          if (!(next & (next - 1))) return note('Pick at least two methods.'); // fewer than two bits
          mask = next;
          b.classList.toggle('on', !!((mask >> i) & 1));
          saved.raceLanes = mask;
          save();
          deal();
        });
        return b;
      }),
    ),
    tip = el('span', 'tip'),
    note = t => {
      tip.textContent = t;
      setTimeout(() => tip.textContent === t && (tip.textContent = ''), 2500);
    },
    all = button('plain small', '', () => pick(mask === (1 << 12) - 1 ? FIRST_SIX : (1 << 12) - 1)),
    pick = bits => {
      mask = bits;
      chips.querySelectorAll('button').forEach((b, i) => b.classList.toggle('on', !!((mask >> i) & 1)));
      saved.raceLanes = mask;
      save();
      deal();
    };
  box.append(
    el('div', 'row wrap', [
      choice(ORDERS, 0, i => ((order = i), deal()), 'List'),
      choice(
        SIZES.map(String),
        SIZES.indexOf(size),
        i => ((size = SIZES[i]), (saved.raceSize = size), save(), deal()),
        'Size',
      ),
    ]),
    el('div', 'row wrap lanes', [el('span', 'label', 'Methods'), chips, all, tip]),
    el('div', 'row wrap go', [go, again, speedSeg()]),
    grid,
    result,
  );
  const deal = () => {
    going = false;
    go.textContent = 'Start';
    result.textContent = '';
    const r = engine.race(size, order, 1 + (Date.now() % 9999), mask),
      most = Math.max(...r.start);
    grid.textContent = '';
    grid.classList.toggle('many', r.lanes.length > 6);
    all.textContent = mask === (1 << 12) - 1 ? 'Only the first six' : 'All twelve';
    lanes = r.lanes.map(l => {
      const c = el('canvas'),
        info = el('span', 'score'),
        place = el('b');
      c.setAttribute('role', 'img');
      c.setAttribute('aria-label', `${l.name} sort`);
      grid.append(el('section', '', [el('h3', '', [el('span', '', `${l.name}`), place]), c, info]));
      const count = t => l.ops.filter((v, i) => i % 3 === 0 && v === t).length;
      return {
        ...l,
        a: [...r.start],
        most,
        at: 0,
        c,
        info,
        place,
        hot: [],
        n: l.ops.length / 3,
        tally: [count(0), count(1), count(2)],
      };
    });
    for (const l of lanes) l.rank = 1 + lanes.filter(o => o.n < l.n).length; // the same work, the same place
    lanes.forEach(draw);
  };
  const draw = l => {
    const [g, w, h] = sizeCanvas(l.c),
      s = w / l.a.length,
      done = l.at >= l.n,
      gap = s > 6 ? 2 : 1;
    l.a.forEach((v, i) => {
      const k = 6 + ((h - 10) * v) / l.most,
        hot = l.hot.includes(i) && !done;
      g.fillStyle = hot ? (l.kind ? '#f28c38' : '#e8b400') : done ? '#3f9a63' : '#9db4cc';
      g.beginPath();
      g.roundRect(i * s + gap / 2, h - k, s - gap, k + 4, Math.min(3, s / 3));
      g.fill();
    });
    const [cs, sw, wr] = l.tally;
    l.info.replaceChildren(
      el('b', '', `${num(l.at)} of ${num(l.n)} steps`),
      el(
        'small',
        '',
        `${cs ? `${num(cs)} compares` : 'no compares at all'}${sw ? ` · ${num(sw)} swaps` : ''}${wr ? ` · ${num(wr)} writes` : ''}`,
      ),
    );
  };
  let last = performance.now(),
    carry = 0;
  const frame = now => {
    if (alive() !== me) return;
    const dt = Math.min(0.05, (now - last) / 1000);
    last = now;
    if (going) {
      // at 1x the longest usual race takes about half a minute, whatever the size
      carry += dt * 36 * (size / 40) ** 2 * (saved.raceSpeed || 1) * (still.matches ? 0.5 : 1);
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
        if (l.at >= l.n) l.place.textContent = PLACE(l.rank);
        draw(l);
      }
      if (lanes.every(l => l.at >= l.n)) {
        going = false;
        go.textContent = 'Start';
        const sorted = [...lanes].sort((a, b) => a.n - b.n),
          win = sorted[0],
          lose = sorted.at(-1);
        result.textContent = '';
        rich(
          `**${win.name}** won with ${num(win.n)} steps. **${lose.name}** needed ${num(lose.n)}${win.n ? `, ${Math.round(lose.n / win.n)} times as many` : ''}. Press **New list** to try again with other numbers.`,
          result,
        );
      }
    }
    requestAnimationFrame(frame);
  };
  deal();
  requestAnimationFrame(frame);
  racePage.lanes = () => lanes;
}

/* ---------- the search race ---------- */
export function searchRacePage(app) {
  const box = openPage(
      app,
      'Search race',
      'Six ways to find one number in a sorted list. Every look at a box takes one tick. **Yellow** is the box it looks at now, and a dot stays under every box it has looked at. Pale boxes can no longer hold the number. **Green** is found.',
      [compareTabs(app, 'searchrace')],
    ),
    me = alive(),
    grid = el('div', 'race'),
    wanted = el('p', 'wanted'),
    result = el('p', 'lead result');
  let spread = 0,
    missing = 0,
    size = 64,
    lanes = [],
    values = [],
    key = 0,
    going = false;
  const go = button('main', 'Start', () => {
      if (going) {
        going = false;
        go.textContent = 'Go on';
        return;
      }
      if (lanes.every(l => l.at >= l.n)) deal();
      going = true;
      go.textContent = 'Pause';
    }),
    again = button('plain', [icon('again'), ' New list'], () => deal());
  box.append(
    el('div', 'row wrap', [
      choice(['Evenly spread', 'Bunched up'], 0, i => ((spread = i), deal()), 'Numbers'),
      choice(['There', 'Not there'], 0, i => ((missing = i), deal()), 'The number is'),
      choice(['32', '64', '128'], 1, i => ((size = [32, 64, 128][i]), deal()), 'Size'),
    ]),
    el('div', 'row wrap go', [go, again, speedSeg()]),
    wanted,
    grid,
    result,
  );
  const deal = () => {
    going = false;
    go.textContent = 'Start';
    result.textContent = '';
    const r = engine.hunt(size, spread, missing, 1 + (Date.now() % 9999));
    values = r.values;
    key = r.key;
    wanted.textContent = '';
    rich(
      `Looking for **${key}** in ${size} sorted numbers. ${spread ? 'Most numbers are small and a few are huge, so the bars are not a straight slope.' : 'The numbers grow evenly, so the bars make a straight slope.'} The dashed line shows the height of ${key}.`,
      wanted,
    );
    grid.textContent = '';
    grid.classList.remove('many');
    lanes = r.lanes.map(l => {
      const c = el('canvas'),
        info = el('span', 'score'),
        place = el('b');
      c.setAttribute('role', 'img');
      c.setAttribute('aria-label', `${l.name} search`);
      grid.append(el('section', '', [el('h3', '', [el('span', '', l.name), place]), c, info]));
      return { ...l, at: 0, c, info, place, n: l.looks.length / 3, seen: new Set() };
    });
    for (const l of lanes) l.rank = 1 + lanes.filter(o => o.n < l.n).length;
    lanes.forEach(draw);
  };
  const draw = l => {
    const [g, w, h] = sizeCanvas(l.c),
      top = Math.max(...values),
      s = w / values.length,
      gap = s > 6 ? 2 : 1,
      done = l.at >= l.n,
      k = Math.max(0, l.at - 1),
      [now, lo, hi] = l.at ? l.looks.slice(k * 3, k * 3 + 3) : [-1, 0, values.length - 1],
      base = h - 12, // room for the dots under the boxes it looked at
      y = v => base - 4 - ((base - 12) * v) / top;
    values.forEach((v, i) => {
      const out = done ? !l.seen.has(i) : i < lo || i > hi,
        seen = l.seen.has(i);
      g.fillStyle =
        l.found === i && done
          ? '#3f9a63'
          : i === now && !done
            ? '#e8b400'
            : out
              ? '#e3e8ee'
              : seen
                ? '#5f7a99'
                : '#9db4cc';
      g.beginPath();
      g.roundRect(i * s + gap / 2, y(v), s - gap, base - y(v), Math.min(3, s / 3));
      g.fill();
      if (seen) {
        g.fillStyle = '#12233a';
        g.beginPath();
        g.arc(i * s + s / 2, base + 6, Math.min(3, s / 2.5), 0, 7);
        g.fill();
      }
    });
    g.strokeStyle = '#12233a';
    g.setLineDash([5, 4]);
    g.lineWidth = 1.2;
    g.beginPath();
    g.moveTo(0, y(key));
    g.lineTo(w, y(key));
    g.stroke();
    g.setLineDash([]);
    l.info.textContent = done
      ? l.found >= 0
        ? `Found at box ${l.found} after ${l.n} ${l.n === 1 ? 'look' : 'looks'}`
        : `Not there. It knew after ${l.n} ${l.n === 1 ? 'look' : 'looks'}`
      : `${l.at} ${l.at === 1 ? 'look' : 'looks'}${l.at ? `, now at box ${now}, which holds ${values[now]}` : ''}`;
  };
  let last = performance.now(),
    carry = 0;
  const frame = now => {
    if (alive() !== me) return;
    const dt = Math.min(0.05, (now - last) / 1000);
    last = now;
    if (going) {
      carry += dt * 2 * (size / 64) * (saved.raceSpeed || 1) * (still.matches ? 0.5 : 1);
      const k = Math.floor(carry);
      carry -= k;
      for (const l of lanes) {
        if (l.at >= l.n) continue;
        for (let i = 0; i < k && l.at < l.n; i++, l.at++) l.seen.add(l.looks[l.at * 3]);
        if (l.at >= l.n) l.place.textContent = PLACE(l.rank);
        draw(l);
      }
      if (lanes.every(l => l.at >= l.n)) {
        going = false;
        go.textContent = 'Start';
        const sorted = [...lanes].sort((a, b) => a.n - b.n),
          win = sorted.filter(l => l.n === sorted[0].n).map(l => `**${l.name}**`),
          lose = sorted.at(-1);
        result.textContent = '';
        rich(
          `${win.join(' and ')} ${missing ? 'knew the number is not there' : 'found it'} with ${sorted[0].n} ${sorted[0].n === 1 ? 'look' : 'looks'}. **${lose.name}** needed ${lose.n}. ${spread ? 'With bunched-up numbers, interpolation guesses badly.' : 'Try **Bunched up**: interpolation search then guesses badly.'}`,
          result,
        );
      }
    }
    requestAnimationFrame(frame);
  };
  deal();
  requestAnimationFrame(frame);
}

/* ---------- the cheat sheet ---------- */
const FAST = /^(1|log n|log log n|L|almost 1)$/,
  SLOW = /n²|n√n/;
const cost = c => el('td', '', el('span', `cost ${FAST.test(c) ? 'fast' : SLOW.test(c) ? 'slow' : 'mid'}`, c));
// kinds: one letter per column after the name, c for a cost and t for plain text
function sheet(head, kinds, rows, open) {
  return el('table', 'sheet', [
    el(
      'thead',
      '',
      el(
        'tr',
        '',
        head.map(h => el('th', '', h)),
      ),
    ),
    el(
      'tbody',
      '',
      rows.map(([name, to, ...cells]) =>
        el('tr', '', [
          el('th', '', to ? button('link', name, () => open(to)) : name),
          ...cells.map((c, i) => (kinds[i] === 'c' ? cost(c) : el('td', '', c))),
        ]),
      ),
    ),
  ]);
}
export function bigoPage(app) {
  const box = openPage(
      app,
      'Cheat sheet',
      'How the work grows when there are **n** values. **Green** stays quick even for a million values, **yellow** grows with n, **red** gets slow fast. Press a name to open it.',
      [compareTabs(app, 'bigo')],
    ),
    open = to => app.go(`learn/${to}`);
  box.append(
    el('h3', 'sheethead', 'Which structure is quick at what?'),
    sheet(
      ['Structure', 'Find a value', 'Add', 'Remove', 'Get the smallest'],
      'cccc',
      [
        ['Array, not sorted', 'array', 'n', '1', 'n', 'n'],
        ['Sorted array', 'search', 'log n', 'n', 'n', '1'],
        ['Stack', 'stack', 'n', '1', '1', 'n'],
        ['Queue', 'queue', 'n', '1', '1', 'n'],
        ['Deque', 'deque', 'n', '1', '1', 'n'],
        ['Linked list', 'singly', 'n', '1', '1', 'n'],
        ['Binary search tree', 'bst', 'log n', 'log n', 'log n', 'log n'],
        ['(the same, worst case)', '', 'n', 'n', 'n', 'n'],
        ['AVL tree', 'avl', 'log n', 'log n', 'log n', 'log n'],
        ['Min-heap', 'heap', 'n', 'log n', 'log n', '1'],
        ['Hash table', 'chaining', '1', '1', '1', 'n'],
        ['Trie (words of length L)', 'trie', 'L', 'L', 'L', 'L'],
      ],
      open,
    ),
    el(
      'p',
      'note',
      'Stack, queue and deque add and remove only at their ends. A linked list adds and removes at the head in one step, but finding the right node first takes n.',
    ),
    el('h3', 'sheethead', 'Sorting'),
    sheet(
      ['Method', 'Best', 'Usual', 'Worst', 'Extra memory', 'Keeps equal items in order?'],
      'cccct',
      [
        ['Bubble', 'sorting/~bubbleSort', 'n', 'n²', 'n²', '1', 'yes'],
        ['Selection', 'sorting/~selectionSort', 'n²', 'n²', 'n²', '1', 'no'],
        ['Insertion', 'sorting/~insertionSort', 'n', 'n²', 'n²', '1', 'yes'],
        ['Merge', 'sorting/~mergeSort', 'n log n', 'n log n', 'n log n', 'n', 'yes'],
        ['Quick', 'sorting/~quickSort', 'n log n', 'n log n', 'n²', 'log n', 'no'],
        ['Heap', 'sorting2/~heapSort', 'n log n', 'n log n', 'n log n', '1', 'no'],
        ['Shell', 'sorting2/~shellSort', 'n log n', 'n√n', 'n²', '1', 'no'],
        ['Comb', 'sorting2/~combSort', 'n log n', 'n log n', 'n²', '1', 'no'],
        ['Cocktail', 'sorting2/~cocktailSort', 'n', 'n²', 'n²', '1', 'yes'],
        ['Gnome', 'sorting2/~gnomeSort', 'n', 'n²', 'n²', '1', 'yes'],
        ['Odd-even', 'sorting2/~oddEvenSort', 'n', 'n²', 'n²', '1', 'yes'],
        ['Counting', 'sorting/~countingSort', 'n + k', 'n + k', 'n + k', 'k', 'yes'],
        ['Radix', 'sorting2/~radixSort', 'd · n', 'd · n', 'd · n', 'n', 'yes'],
      ],
      open,
    ),
    el(
      'p',
      'note',
      'k is the biggest value, d is the number of digits. Comb sort is usually close to n log n, but no one has proved a better worst case than n².',
    ),
    el('h3', 'sheethead', 'Searching'),
    sheet(
      ['Method', 'Needs', 'Usual', 'Worst'],
      'tcc',
      [
        ['One by one', 'search/~linearSearch', 'nothing', 'n', 'n'],
        ['Binary', 'search/~binarySearch', 'a sorted array', 'log n', 'log n'],
        ['Jump', 'search2/~jumpSearch', 'a sorted array', '√n', '√n'],
        ['Interpolation', 'search2/~interpolationSearch', 'sorted, evenly spread', 'log log n', 'n'],
        ['Exponential', 'search2/~exponentialSearch', 'a sorted array', 'log n', 'log n'],
        ['Ternary', 'search2/~ternarySearch', 'a sorted array', 'log n', 'log n'],
        ['Hash table', 'chaining', 'a hash table', '1', 'n'],
      ],
      open,
    ),
    el('h3', 'sheethead', 'Graphs'),
    sheet(
      ['Method', 'What it finds', 'Work'],
      'tc',
      [
        ['Breadth-first search', 'traverse', 'every place, nearest first', 'V + E'],
        ['Depth-first search', 'traverse', 'every place, one path deep first', 'V + E'],
        ['Dijkstra', 'dijkstra', 'the shortest way, with distances', 'E log V'],
        ['Kruskal', 'spanning', 'the cheapest roads that join all', 'E log E'],
        ['Topological order', 'topo', 'an order that keeps every arrow', 'V + E'],
        ['Disjoint sets', 'dsu', 'are two places joined?', 'almost 1'],
      ],
      open,
    ),
    el('p', 'note', 'V is the number of places (vertices), E the number of roads (edges).'),
  );
}
