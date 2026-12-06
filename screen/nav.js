// Where things are. The bar at the top is on every screen, every screen belongs to one of its
// sections, and Back goes to the screen you came from (or, if there is none, to that section).
import { $, button, el, icon, saved } from './dom.js';
import { openPage } from './pages.js';

// small line drawings of each structure, 64 x 40, in the colour of the text
const G = {
  array:
    '<rect x="3" y="12" width="58" height="16" rx="2"/><path d="M14.6 12v16M26.2 12v16M37.8 12v16M49.4 12v16"/><rect class="hot" x="26.2" y="12" width="11.6" height="16"/>',
  stack:
    '<rect x="16" y="28" width="32" height="8" rx="2"/><rect x="16" y="18" width="32" height="8" rx="2"/><rect class="hot" x="16" y="8" width="32" height="8" rx="2"/><path d="M54 2v10M50 8l4 4 4-4"/>',
  queue:
    '<rect x="12" y="13" width="40" height="14" rx="2"/><path d="M22 13v14M32 13v14M42 13v14M2 20h7M56 20h7M5 17l-3 3 3 3"/><rect class="hot" x="12" y="13" width="10" height="14"/>',
  deque:
    '<rect x="12" y="13" width="40" height="14" rx="2"/><path d="M22 13v14M32 13v14M42 13v14M1 20h8M55 20h8M4 17l-3 3 3 3M60 17l3 3-3 3"/>',
  list: '<rect x="2" y="13" width="14" height="14" rx="2"/><rect x="25" y="13" width="14" height="14" rx="2"/><rect class="hot" x="48" y="13" width="14" height="14" rx="2"/><path d="M16 20h7M39 20h7M20 17l3 3-3 3M43 17l3 3-3 3"/>',
  dlist:
    '<rect x="2" y="13" width="14" height="14" rx="2"/><rect x="25" y="13" width="14" height="14" rx="2"/><rect x="48" y="13" width="14" height="14" rx="2"/><path d="M16 17h8M24 23h-8M39 17h8M47 23h-8"/>',
  clist:
    '<rect x="2" y="20" width="14" height="13" rx="2"/><rect x="25" y="20" width="14" height="13" rx="2"/><rect x="48" y="20" width="14" height="13" rx="2"/><path d="M16 26.5h8M39 26.5h8M55 20V10H9v9M6 16l3 3 3-3"/>',
  tree: '<circle cx="32" cy="8" r="5"/><circle cx="17" cy="21" r="5"/><circle class="hot" cx="47" cy="21" r="5"/><circle cx="9" cy="34" r="4"/><circle cx="25" cy="34" r="4"/><path d="M28 11l-7 7M36 11l7 7M14 25l-3 5M20 25l3 5"/>',
  avl: '<circle cx="32" cy="8" r="5"/><circle cx="18" cy="22" r="5"/><circle cx="46" cy="22" r="5"/><circle cx="56" cy="35" r="4"/><path d="M28 11l-6 7M36 11l6 7M49 26l4 5M5 30a12 12 0 0 1 4-14M6 13l3 3 3-3"/>',
  heap: '<circle class="hot" cx="32" cy="8" r="6"/><circle cx="17" cy="22" r="5"/><circle cx="47" cy="22" r="5"/><circle cx="9" cy="35" r="4"/><circle cx="25" cy="35" r="4"/><circle cx="39" cy="35" r="4"/><path d="M27 12l-6 6M37 12l6 6M14 26l-3 5M20 26l3 5M44 26l-3 5"/>',
  trie: '<circle cx="32" cy="5" r="3"/><circle cx="20" cy="18" r="4"/><circle cx="44" cy="18" r="4"/><circle cx="12" cy="33" r="4"/><circle class="hot" cx="28" cy="33" r="4"/><circle cx="44" cy="33" r="4"/><path d="M30 8l-7 7M34 8l7 7M17 21l-3 8M23 21l3 8M44 22v7"/>',
  segment:
    '<rect x="4" y="3" width="56" height="9" rx="2"/><rect x="4" y="16" width="27" height="9" rx="2"/><rect class="hot" x="33" y="16" width="27" height="9" rx="2"/><rect x="4" y="29" width="12" height="9" rx="2"/><rect x="19" y="29" width="12" height="9" rx="2"/><rect x="33" y="29" width="12" height="9" rx="2"/><rect x="48" y="29" width="12" height="9" rx="2"/>',
  hash: '<rect x="4" y="3" width="13" height="34" rx="2"/><path d="M4 14.3h13M4 25.6h13M17 8.6h8M17 31h8"/><rect x="26" y="3" width="12" height="11" rx="2"/><rect class="hot" x="44" y="3" width="12" height="11" rx="2"/><rect x="26" y="25" width="12" height="11" rx="2"/><path d="M38 8.5h5"/>',
  probe:
    '<rect x="3" y="20" width="58" height="14" rx="2"/><path d="M14.6 20v14M26.2 20v14M37.8 20v14M49.4 20v14M9 18c4-12 18-12 22 0M28 15l3 3 3-3"/><rect class="hot" x="26.2" y="20" width="11.6" height="14"/>',
  graph:
    '<circle cx="8" cy="10" r="4.5"/><circle cx="32" cy="6" r="4.5"/><circle class="hot" cx="56" cy="14" r="4.5"/><circle cx="18" cy="32" r="4.5"/><circle cx="46" cy="33" r="4.5"/><path d="M12.5 9l15-2.5M36 7.5l15.5 5M10 14l6 14M22.5 32.5h19M52.5 18l-4 11M34 10l9.5 19"/>',
  sets: '<circle cx="15" cy="8" r="5"/><circle cx="7" cy="30" r="4.5"/><circle cx="23" cy="30" r="4.5"/><circle class="hot" cx="47" cy="10" r="5"/><circle cx="47" cy="31" r="4.5"/><path d="M13 13l-4 13M17 13l4 13M47 15v11"/>',
  search:
    '<rect x="3" y="7" width="44" height="13" rx="2"/><path d="M14 7v13M25 7v13M36 7v13"/><circle class="hot" cx="44" cy="27" r="8"/><path d="M50 33l8 6"/>',
  sort: '<rect x="4" y="30" width="8" height="8" rx="1.5"/><rect x="16" y="24" width="8" height="14" rx="1.5"/><rect x="28" y="17" width="8" height="21" rx="1.5"/><rect x="40" y="10" width="8" height="28" rx="1.5"/><rect class="hot" x="52" y="3" width="8" height="35" rx="1.5"/>',
  tricks:
    '<rect x="3" y="14" width="58" height="14" rx="2"/><path d="M14.6 14v14M26.2 14v14M37.8 14v14M49.4 14v14M9 3v8M55 3v8M6 8l3 3 3-3M52 8l3 3 3-3"/>',
  stackuse:
    '<path d="M10 6c-5 4-5 24 0 28M54 6c5 4 5 24 0 28"/><rect x="20" y="26" width="24" height="8" rx="2"/><rect class="hot" x="20" y="16" width="24" height="8" rx="2"/><path d="M32 2v10M28 8l4 4 4-4"/>',
  recursion:
    '<rect x="3" y="3" width="58" height="34" rx="4"/><rect x="11" y="9" width="42" height="22" rx="3"/><rect class="hot" x="19" y="15" width="26" height="10" rx="2"/>',
  race: '<rect x="4" y="4" width="34" height="8" rx="2"/><rect class="hot" x="4" y="16" width="50" height="8" rx="2"/><rect x="4" y="28" width="22" height="8" rx="2"/><path d="M59 1v38"/>',
  hunt: '<rect x="3" y="4" width="58" height="12" rx="2"/><path d="M14.6 4v12M26.2 4v12M37.8 4v12M49.4 4v12"/><rect class="hot" x="26.2" y="4" width="11.6" height="12"/><rect x="3" y="24" width="58" height="12" rx="2"/><path d="M14.6 24v12M26.2 24v12M37.8 24v12M49.4 24v12"/><rect class="hot" x="49.4" y="24" width="11.6" height="12"/>',
  clock:
    '<circle cx="32" cy="23" r="14"/><path d="M27 3h10M32 3v6M32 23l6-7M46 9l4-4"/><circle class="hot" cx="32" cy="23" r="3"/>',
  sheet:
    '<rect x="4" y="4" width="56" height="32" rx="2"/><path d="M4 14h56M4 25h56M24 4v32M42 4v32"/><rect class="hot" x="42" y="14" width="18" height="11"/>',
  dp: '<rect x="8" y="3" width="48" height="34" rx="2"/><path d="M24 3v34M40 3v34M8 14.3h48M8 25.6h48"/><rect class="hot" x="40" y="25.6" width="16" height="11.4"/>',
};
export const art = name => {
  const s = el('span', 'glyph');
  s.innerHTML = `<svg viewBox="0 0 64 40" aria-hidden="true">${G[name] || G.array}</svg>`;
  return s;
};

/* ---------- the two sections ---------- */
// [id of the lesson, name in the list (empty: its own name), drawing]
export const STRUCTURES = [
  [
    'In a line',
    'Values one after the other',
    [
      ['array', '', 'array'],
      ['stack', '', 'stack'],
      ['queue', 'Queue (circular)', 'queue'],
      ['deque', '', 'deque'],
      ['singly', 'Singly linked list', 'list'],
      ['doubly', 'Doubly linked list', 'dlist'],
      ['circular', 'Circular linked list', 'clist'],
    ],
  ],
  [
    'Trees',
    'Values that branch out from a root',
    [
      ['bst', '', 'tree'],
      ['avl', '', 'avl'],
      ['heap', '', 'heap'],
      ['trie', '', 'trie'],
      ['segment', '', 'segment'],
    ],
  ],
  [
    'Hash tables',
    'The key itself says where the value is',
    [
      ['chaining', 'Hash table with chaining', 'hash'],
      ['probing', 'Hash table with probing', 'probe'],
    ],
  ],
  [
    'Graphs and sets',
    'Things and the connections between them',
    [
      ['traverse', 'Graph (adjacency matrix)', 'graph'],
      ['dsu', '', 'sets'],
    ],
  ],
];
// [group, drawing, [name, lesson, function, cost]]
export const ALGORITHMS = [
  [
    'Searching',
    'search',
    [
      ['Linear search', 'search', 'linearSearch', 'O(n)'],
      ['Binary search', 'search', 'binarySearch', 'O(log n)'],
      ['Lower bound', 'search', 'lowerBound', 'O(log n)'],
      ['Jump search', 'search2', 'jumpSearch', 'O(√n)'],
      ['Interpolation search', 'search2', 'interpolationSearch', 'O(log log n)'],
      ['Exponential search', 'search2', 'exponentialSearch', 'O(log n)'],
      ['Ternary search', 'search2', 'ternarySearch', 'O(log n)'],
    ],
  ],
  [
    'Sorting',
    'sort',
    [
      ['Bubble sort', 'sorting', 'bubbleSort', 'O(n²)'],
      ['Selection sort', 'sorting', 'selectionSort', 'O(n²)'],
      ['Insertion sort', 'sorting', 'insertionSort', 'O(n²)'],
      ['Merge sort', 'sorting', 'mergeSort', 'O(n log n)'],
      ['Quick sort', 'sorting', 'quickSort', 'O(n log n)'],
      ['Counting sort', 'sorting', 'countingSort', 'O(n + k)'],
      ['Shell sort', 'sorting2', 'shellSort', 'O(n^1.5)'],
      ['Comb sort', 'sorting2', 'combSort', 'O(n²)'],
      ['Cocktail shaker sort', 'sorting2', 'cocktailSort', 'O(n²)'],
      ['Gnome sort', 'sorting2', 'gnomeSort', 'O(n²)'],
      ['Odd-even sort', 'sorting2', 'oddEvenSort', 'O(n²)'],
      ['Heap sort', 'sorting2', 'heapSort', 'O(n log n)'],
      ['Radix sort', 'sorting2', 'radixSort', 'O(d · n)'],
    ],
  ],
  [
    'Array techniques',
    'tricks',
    [
      ['Insert at a position', 'array', 'insertAt', 'O(n)'],
      ['Delete at a position', 'array', 'deleteAt', 'O(n)'],
      ['Reverse an array', 'array', 'reverse', 'O(n)'],
      ['Find the biggest', 'array', 'largest', 'O(n)'],
      ['Pair with a given sum', 'tricks', 'pairSum', 'O(n)'],
      ['Biggest sum of a part (Kadane)', 'tricks', 'kadane', 'O(n)'],
      ['Sliding window', 'tricks', 'bestWindow', 'O(n)'],
      ['Running totals (prefix sums)', 'tricks', 'prefixSums', 'O(n)'],
      ['Rotate by k places', 'tricks', 'rotate', 'O(n)'],
      ['Remove duplicates', 'tricks', 'removeDuplicates', 'O(n)'],
      ['Dutch national flag', 'tricks', 'dutchFlag', 'O(n)'],
      ['Majority vote', 'tricks', 'majority', 'O(n)'],
    ],
  ],
  [
    'Stacks and queues at work',
    'stackuse',
    [
      ['Balanced brackets', 'stack', 'balanced', 'O(n)'],
      ['Infix to postfix', 'infix', 'toPostfix', 'O(n)'],
      ['Reverse a word', 'infix', 'reverseWord', 'O(n)'],
      ['Evaluate postfix', 'postfix', 'evaluate', 'O(n)'],
      ['Decimal to binary', 'postfix', 'toBinary', 'O(log n)'],
      ['Josephus problem', 'circular', 'josephus', 'O(n k)'],
    ],
  ],
  [
    'Linked lists',
    'list',
    [
      ['Reverse a list', 'singly', 'reverse', 'O(n)'],
      ['Find the middle', 'singly', 'middle', 'O(n)'],
      ['Find a loop (Floyd)', 'lists2', 'hasLoop', 'O(n)'],
      ['Merge two sorted lists', 'lists2', 'mergeLists', 'O(n + m)'],
      ['Remove duplicates', 'lists2', 'removeDuplicates', 'O(n)'],
      ['N-th node from the end', 'lists2', 'fromEnd', 'O(n)'],
    ],
  ],
  [
    'Trees',
    'tree',
    [
      ['In-order walk', 'bst', 'inOrder', 'O(n)'],
      ['Pre-order walk', 'bst', 'preOrder', 'O(n)'],
      ['Post-order walk', 'tree2', 'postOrder', 'O(n)'],
      ['Level-order walk', 'bst', 'levelOrder', 'O(n)'],
      ['Height of a tree', 'bst', 'height', 'O(n)'],
      ['Count the leaves', 'tree2', 'countLeaves', 'O(n)'],
      ['Mirror a tree', 'tree2', 'mirror', 'O(n)'],
      ['Smallest and largest', 'tree2', 'smallest', 'O(height)'],
      ['Lowest common ancestor', 'tree2', 'lca', 'O(height)'],
      ['Is it a search tree?', 'tree2', 'isBst', 'O(n)'],
      ['AVL rotations', 'avl', 'insert', 'O(log n)'],
      ['Build a heap', 'heap', 'buildHeap', 'O(n)'],
      ['Huffman coding', 'huffman', 'build', 'O(n log n)'],
      ['Prefix search in a trie', 'trie', 'startsWith', 'O(length)'],
      ['Range sum (segment tree)', 'segment', 'rangeSum', 'O(log n)'],
    ],
  ],
  [
    'Graphs',
    'graph',
    [
      ['Breadth-first search', 'traverse', 'bfs', 'O(V²)'],
      ['Depth-first search', 'traverse', 'dfs', 'O(V²)'],
      ['Connected parts', 'graphs2', 'components', 'O(V²)'],
      ['Find a cycle', 'graphs2', 'hasCycle', 'O(V²)'],
      ['Two colours (bipartite)', 'graphs2', 'twoColours', 'O(V²)'],
      ['Dijkstra', 'dijkstra', 'dijkstra', 'O(V²)'],
      ['Prim', 'spanning', 'prim', 'O(V²)'],
      ['Kruskal', 'spanning', 'kruskal', 'O(E log E)'],
      ['Topological sort', 'topo', 'topologicalSort', 'O(V²)'],
      ['Union-find', 'dsu', 'join', 'O(1) almost'],
    ],
  ],
  [
    'Recursion and backtracking',
    'recursion',
    [
      ['Factorial', 'recursion', 'factorial', 'O(n)'],
      ['Fibonacci', 'recursion', 'fib', 'O(2ⁿ)'],
      ['Fibonacci with memory', 'recursion', 'fastFib', 'O(n)'],
      ['Greatest common divisor', 'recursion', 'gcd', 'O(log n)'],
      ['Fast power', 'recursion', 'power', 'O(log n)'],
      ['Tower of Hanoi', 'hanoi', 'solve', 'O(2ⁿ)'],
      ['N queens', 'queens', 'solve', 'O(n!)'],
      ['All subsets', 'backtrack', 'subsets', 'O(2ⁿ)'],
      ['All orders (permutations)', 'backtrack', 'permutations', 'O(n!)'],
    ],
  ],
  [
    'Dynamic programming',
    'dp',
    [
      ['Edit distance', 'dp', 'editDistance', 'O(n m)'],
      ['Longest common part', 'dp', 'lcs', 'O(n m)'],
      ['Paths in a grid', 'dp', 'gridPaths', 'O(n m)'],
      ['0/1 knapsack', 'dp2', 'knapsack', 'O(n W)'],
      ['Fewest coins', 'dp2', 'fewestCoins', 'O(n · amount)'],
      ['Ways to pay an amount', 'dp2', 'waysToPay', 'O(n · amount)'],
    ],
  ],
];
const STRUCTURE_IDS = new Set(STRUCTURES.flatMap(g => g[2].map(s => s[0])));
const lessonOf = (app, id) => app.lessons.find(l => l.id === id);

function sections(app, on) {
  return el('div', 'seg big', [
    button(on === 'structures' ? 'on' : '', 'Data structures', () => app.swap('structures')),
    button(on === 'algorithms' ? 'on' : '', 'Algorithms', () => app.swap('algorithms')),
  ]);
}
const seen = id => saved.read?.[id] || saved.tours[id];

export function structuresPage(app) {
  const all = STRUCTURES.flatMap(g => g[2]).filter(s => lessonOf(app, s[0])),
    n = all.filter(s => seen(s[0])).length,
    box = openPage(
      app,
      'Data structures',
      `A data structure is a way to keep values in memory. Each one is quick at some jobs and slow at others. Open one: you get an easy explanation, a diagram, and C++ that runs line by line. ${n ? `You have opened ${n} of ${all.length}.` : ''}`,
      [sections(app, 'structures')],
    );
  for (const [name, about, list] of STRUCTURES) {
    const items = list.filter(s => lessonOf(app, s[0]));
    if (!items.length) continue;
    box.append(
      el('div', 'shelf', [
        el('h3', '', [name, el('small', '', about)]),
        el(
          'div',
          'dscards',
          items.map(([id, name, glyph]) => {
            const l = lessonOf(app, id);
            return button(
              'dscard',
              [
                art(glyph),
                el('b', '', [name || l.name, seen(id) ? icon('check') : null]),
                el('small', '', l.about.split('. ')[0].replace(/\.$/, '') + '.'),
              ],
              () => app.go(`learn/${id}`),
            );
          }),
        ),
      ]),
    );
  }
}

export function algorithmsPage(app) {
  const groups = ALGORITHMS.map(([g, glyph, list]) => [g, glyph, list.filter(a => lessonOf(app, a[1]))]),
    count = groups.reduce((s, g) => s + g[2].length, 0),
    box = openPage(
      app,
      'Algorithms',
      `An algorithm is a list of steps that solves a problem. Here are ${count} of them. Press one: it opens with its C++ and starts running, step by step, so you can watch every decision.`,
      [sections(app, 'algorithms')],
    ),
    find = el('input', 'find'),
    none = el('p', 'none', 'No algorithm has this name.'),
    grid = el('div', 'algos');
  find.type = 'search';
  find.placeholder = 'Find an algorithm, for example "sort" or "tree"';
  find.setAttribute('aria-label', 'Find an algorithm');
  none.hidden = true;
  for (const [g, glyph, list] of groups) {
    if (!list.length) continue;
    grid.append(
      el('section', '', [
        el('h3', '', [art(glyph), g]),
        ...list.map(([name, lesson, func, cost]) => {
          const b = button('', [el('span', '', name), el('small', '', cost)], () => app.go(`learn/${lesson}/~${func}`));
          b.dataset.words = `${name} ${g} ${lessonOf(app, lesson).name}`.toLowerCase();
          return b;
        }),
      ]),
    );
  }
  find.oninput = () => {
    const q = find.value.trim().toLowerCase();
    let any = false;
    for (const s of grid.children) {
      let here = false;
      for (const b of s.querySelectorAll('button')) {
        b.hidden = q && !b.dataset.words.includes(q);
        here ||= !b.hidden;
      }
      s.hidden = !here;
      any ||= here;
    }
    none.hidden = any;
  };
  find.onkeydown = e => {
    e.stopPropagation();
    if (e.key === 'Enter') grid.querySelector('button:not([hidden])')?.click();
  };
  box.append(find, none, grid);
}

/* ---------- the bar at the top ---------- */
const TOP = [
  ['', 'Home'],
  ['structures', 'Data structures'],
  ['algorithms', 'Algorithms'],
  ['exercises', 'Exercises'],
  ['compare', 'Compare'],
  ['game', 'Game'],
  ['campus', 'Campus map'],
  ['viva', 'Viva'],
];
export function header(app) {
  const top = $('#top'),
    logo = button(
      'logo',
      [el('span', 'mark', [el('i'), el('i'), el('i')]), el('b', '', 'DSA Campus')],
      () => app.go(''),
      'Home',
    ),
    links = el(
      'nav',
      'links',
      TOP.slice(1).map(([to, name]) => {
        const b = button('', name, () => app.go(to));
        b.dataset.to = to;
        return b;
      }),
    ),
    lab = button('lab', [icon('code'), 'Write C++'], () => app.go('lab'));
  lab.dataset.to = 'lab';
  links.setAttribute('aria-label', 'Sections');
  top.replaceChildren(logo, links, lab);
}
export function markHeader(app, hash) {
  const on = sectionOf(app, hash);
  for (const b of $('#top').querySelectorAll('[data-to]')) {
    b.classList.toggle('on', b.dataset.to === on);
    if (b.dataset.to === on) b.setAttribute('aria-current', 'page');
    else b.removeAttribute('aria-current');
  }
}

// which section a screen belongs to
export function sectionOf(app, h) {
  const [a, b] = h.split('/');
  if (a === 'learn') return b === 'lab' ? 'lab' : STRUCTURE_IDS.has(b) ? 'structures' : 'algorithms';
  if (a === 'lab') return 'lab';
  if (a === 'topics') return 'structures';
  if (a === 'exercise') return 'exercises';
  if (a === 'play') return 'game';
  if (['race', 'speed', 'searchrace', 'compare', 'bigo'].includes(a)) return 'compare';
  if (app.place(a)) return 'campus';
  return a;
}
// the screen above this one, for Back when you came from outside
export function parentOf(app, h) {
  const [a, b] = h.split('/');
  if (a === 'learn' || a === 'lab') return sectionOf(app, h) === 'lab' ? 'algorithms' : sectionOf(app, h);
  if (a === 'exercise') return 'exercises';
  if (a === 'play') return 'game';
  if (['race', 'speed', 'searchrace', 'bigo'].includes(a)) return 'compare';
  if (app.place(a)) return 'campus';
  return '';
}
// the name of a screen, for the Back button
export function nameOf(app, h) {
  const [a, b] = h.split('/'),
    names = Object.fromEntries(TOP),
    other = {
      topics: 'Data structures',
      race: 'Sorting race',
      searchrace: 'Search race',
      speed: 'Speed test',
      bigo: 'Cheat sheet',
      built: 'How it is built',
      lab: 'Write C++',
    };
  if (a === 'learn') return b === 'lab' ? 'Write C++' : lessonOf(app, b)?.name || 'Topic';
  if (a === 'exercise') return app.exercises.find(e => e.id === b)?.name || 'Exercise';
  if (a === 'play') return app.levels[b]?.name || 'Game';
  if (app.place(a)) return app.place(a).name;
  return names[a] ?? other[a] ?? 'Back';
}
