// The game: you are the algorithm. The rules live in engine/game, here are only the buttons.
import { add, button, el, icon, rich, saved, save } from './dom.js';
import { engine } from './engine.js';

export function stars(n) {
  return el(
    'span',
    'stars',
    [1, 2, 3].map(k => {
      const s = icon('star');
      if (k > n) s.classList.add('no');
      return s;
    }),
  );
}

// How to play each level, in the order of the levels in engine/game/rules.h
const HOW = [
  [
    'The papers lie face down, sorted by roll number: the smallest on the left, the biggest on the right. The small numbers 0, 1, 2 … only count the places.',
    '**Click a paper** to turn it over and read its roll number.',
    'Too small? The paper you need lies further right. Too big? It lies further left. Papers that can no longer be the one turn grey.',
    'You win when you find the roll number. Use as few looks as the best player for 3 stars. Tip: always click the middle of what is left.',
  ],
  [
    'On the left are the clean plates; the top one comes next. On the right are the guests: they must get plate 1 first, then 2, then 3 …',
    'In the middle is **your pile**. You can only put a plate on its top, and only take its top plate away.',
    '**Put it on the pile** moves the next clean plate onto your pile. **Serve the top plate** gives the top plate of your pile to the guests.',
    'You win when all 9 plates are served in order. Never put a plate on top of a smaller one: the smaller one must go out first and would be stuck.',
  ],
  [
    'Each sign points to the next one. **head** is the first sign. You hold signs with three names: **prev** (behind you), **cur** (where you are) and **next** (to remember the sign ahead).',
    'Press the four code buttons in this order: **next = cur->next** (remember the sign ahead), **cur->next = prev** (turn the arrow back), **prev = cur**, **cur = next** (both move one sign on).',
    'Do those four again and again. After two rounds a **do it again** button appears and repeats them for you.',
    'When cur has gone past the last sign, press **head = prev**. You win when the trail runs backwards. Turning an arrow before you saved next loses the rest of the trail.',
  ],
  [
    'Two lines of students stand in front of the stage. Each line is already sorted from short to tall. The number is the height.',
    'Look at the two students at the front of the lines (yellow). Press the button of the line whose front student is **shorter**, or click that student.',
    'That student walks to the **new line**. When one line is empty, the rest walk over by themselves. Then the next two waiting lines are merged.',
    'You win when everyone stands in one sorted line. Choosing the taller one costs a life.',
  ],
  [
    'The books form a search tree. The **new** book on the right must find its place. It starts at the top book (yellow).',
    'Compare its number with the yellow book. Smaller: press **Go left**. Bigger: press **Go right**. The ← and → keys work too.',
    'When there is no book in that direction, the new book stays there, and the next new book comes.',
    'You win when every book is in its place. A wrong direction costs a life.',
  ],
  [
    'Each book shows how it leans. **left +2** means its left side is two floors taller than its right side. Books that lean too much are **red**.',
    '**Click a red book**, then press **Rotate right** or **Rotate left**. Rotate right lifts its left child up; Rotate left lifts its right child up.',
    'Leans left (+2)? Rotate right. Leans right (−2)? Rotate left. If the child below leans the other way, click that child and rotate it first.',
    'You win when all the books are in and nothing is red. Fewer rotations give more stars.',
  ],
  [
    'The patient with the **biggest number** is the most serious and must lie at the top. Nobody may lie under a less serious patient. Red lines show a problem.',
    'A new patient arrives at the bottom. If their number is bigger than the one above them, **click them**: they swap places and move up.',
    'When the doctor takes the top patient, the last patient is put on top. Then click the **bigger** of the two patients below to swap them up, until everything is in order.',
    'You win when everyone is seen in the right order. Fewer swaps give more stars.',
  ],
  [
    'There are 11 bays, 0 to 10. A car goes to bay **number plate % 11**: the remainder when you divide by 11. Example: 90 = 8 × 11 + 2, so car 90 goes to bay 2.',
    '**Click that bay**, or press its number in the row of bay buttons.',
    'If the bay is taken, try the next bay to the right. After bay 10 comes bay 0 again.',
    'Later the owners come back: find every car the same way. You win when every car is parked and found. A wrong bay costs a life.',
  ],
  [
    'Every box is a course. A line joins a course to a course that needs it: the one on the left must be finished first. Courses marked **ready** can be taken now.',
    '**Click up to 2 ready courses** for this semester. Click one again to take it off.',
    'Press **End the semester**. Those courses are finished, and the courses that needed them may become ready.',
    'You win when all 10 courses are finished. Take first the courses that many others wait for, and you graduate sooner.',
  ],
  [
    'The numbers on the roads are cable costs. Every building needs power, and power flows through the cables.',
    '**Click a cost** to lay that cable. Click it again to take it away.',
    'A cable between two buildings that are already joined closes a loop and wastes money. When every building is joined, press **Switch on**.',
    'You win when everyone has power. The lowest total cost gives 3 stars. Tip: start with the cheapest cables.',
  ],
  [
    'The shuttle starts at Gate 2. Each stop shows the **best time known so far** to get there. **no way yet** means no road to it is known yet.',
    '**Click the stop with the smallest time** that is not finished yet. It is finished, and its neighbours may get better times.',
    'Repeat until every stop is finished. The green roads show the best way to each stop.',
    'You win when every stop is finished in the right order. A stop that is not the nearest costs a life.',
  ],
  [
    'Each card is a letter of the message with its **weight**: how often the letter appears.',
    '**Click two piles** to join them. The new pile weighs both together.',
    'Keep joining until one tree is left. Every join makes all the letters under it one bit longer, so heavy letters should be joined late.',
    'You win when one tree is left. Fewest bits gives 3 stars. Tip: always join the two lightest piles.',
  ],
];

export class Game {
  constructor(app) {
    this.app = app;
  }
  start(level, intro = true) {
    this.level = level;
    this.info = this.app.levels[level];
    this.fresh = true;
    this.close();
    this.state = engine.play(level, 1 + Math.floor(Math.random() * 9999));
    this.app.view.forget();
    this.show();
    this.wait();
    if (intro) this.how();
  }
  // the card that says what to do, at the start of a level and from its button
  how() {
    this.close();
    const L = this.info,
      b = el('div');
    b.id = 'how';
    b.setAttribute('role', 'dialog');
    b.setAttribute('aria-label', `How to play ${L.name}`);
    const steps = el(
      'ol',
      '',
      HOW[this.level].map(s => el('li', '', rich(s, el('span')))),
    );
    add(b, [
      el('small', '', `${L.structure} · How to play`),
      el('h3', '', L.name),
      steps,
      el('div', 'row', [
        button('main', 'Start playing', () => this.close()),
        button('plain', 'Show me one move', () => {
          this.close();
          this.help();
        }),
        button('plain', 'See its C++ first', () => this.app.go(this.home())),
      ]),
    ]);
    document.body.append(b);
    b.querySelector('.main').focus();
  }
  show() {
    this.app.view.show(this.state.picture, 0.45);
    this.draw();
    if (this.state.won || this.state.lost) this.timer = setTimeout(() => this.over(), 1100);
  }
  act(a) {
    const s = this.state;
    if (s.won || s.lost || s.waiting) return;
    this.fresh = false;
    this.state = engine.act(a);
    this.show();
    this.wait();
  }
  wait() {
    clearTimeout(this.waiting);
    if (this.state.waiting)
      this.waiting = setTimeout(
        () => {
          this.state = engine.proceed();
          this.show();
          this.wait();
        },
        this.fresh ? 1300 : 1500,
      );
  }
  help() {
    clearTimeout(this.waiting);
    this.fresh = false;
    this.state = engine.help();
    this.show();
    this.wait();
  }
  stop() {
    clearTimeout(this.waiting);
    clearTimeout(this.timer);
    this.close();
  }
  close() {
    document.querySelector('#won')?.remove();
    document.querySelector('#how')?.remove();
  }

  draw() {
    const s = this.state,
      bar = this.app.bar;
    bar.className = 'place game';
    bar.textContent = '';
    const text = el('p');
    text.setAttribute('aria-live', 'polite');
    rich(s.say, text);
    const line = el('div', 'words' + (s.good ? '' : ' bad'), [el('p', 'goal', this.info.goal), text]),
      row = el('div', 'row');
    bar.append(line, row);
    const B = (label, a, code = '') => {
        const b = button('op act', '', () => this.act(a));
        b.append(el('span', '', [el(code ? 'code' : 'b', '', label), code ? el('small', '', code) : null]));
        b.disabled = s.waiting || s.won || s.lost;
        return b;
      },
      moves = [];
    if (this.level === 1) moves.push(B('Put it on the pile', 0), B('Serve the top plate', 1));
    if (this.level === 2) {
      [
        ['next = cur->next', 'save the next sign'],
        ['cur->next = prev', 'turn the arrow'],
        ['prev = cur', 'left hand moves on'],
        ['cur = next', 'right hand moves on'],
        ['head = prev', 'finish'],
      ].forEach(([c, w], i) => moves.push(B(c, i, w)));
      if (s.loop) moves.push(B('do it again', 5, 'the loop'));
    }
    if (this.level === 3)
      moves.push(
        B(s.left != null ? `Left line: ${s.left}` : 'Left line', 0),
        B(s.right != null ? `Right line: ${s.right}` : 'Right line', 1),
      );
    if (this.level === 4) moves.push(B('Go left', 0, 'smaller'), B('Go right', 1, 'bigger'));
    if (this.level === 5) {
      const l = B('Rotate left', 1000),
        r = B('Rotate right', 1001);
      l.disabled = r.disabled = s.chosen < 0 || s.waiting;
      moves.push(l, r);
    }
    if (this.level === 7) {
      const bays = el('span', 'bays', [el('small', '', 'Bay')]);
      for (let k = 0; k < 11; k++) bays.append(B(String(k), k));
      moves.push(bays);
    }
    if (this.level === 8) moves.push(B('End the semester', 1000));
    if (this.level === 9) moves.push(B('Switch on', 1000));
    const lives = el(
      'span',
      'lives',
      [1, 2, 3].map(k => {
        const h = icon('heart');
        if (k > s.lives - s.mistakes) h.classList.add('gone');
        return h;
      }),
    );
    lives.title = lives.ariaLabel = `${Math.max(0, s.lives - s.mistakes)} of ${s.lives} lives left`;
    lives.setAttribute('role', 'img');
    add(row, [
      lives,
      this.info.counts
        ? el('span', 'score', [
            `${this.info.counts[0].toUpperCase()}${this.info.counts.slice(1)}: `,
            el('b', '', String(s.yours)),
            ', best: ',
            el('b', '', String(s.par)),
          ])
        : null,
      s.message && this.level !== 11 ? el('span', 'score', s.message) : null,
      el('span', 'push'),
      ...moves,
      el('span', 'push'),
      button('plain', 'How to play', () => this.how()),
      button('plain', 'Show me one move', () => this.help()),
      button('icon', icon('again'), () => this.start(this.level, false), 'Start again'),
    ]);
  }
  over() {
    this.close();
    const s = this.state,
      L = this.info,
      won = s.won,
      order = this.app.order,
      next =
        order.find(l => l !== this.level && !saved.stars[l]) ?? order[(order.indexOf(this.level) + 1) % order.length];
    if (won && (saved.stars[this.level] || 0) < s.stars) {
      saved.stars[this.level] = s.stars;
      save();
    }
    const b = el('div');
    b.id = 'won';
    b.setAttribute('role', 'dialog');
    b.setAttribute('aria-label', won ? 'Level finished' : 'Try again');
    if (won) {
      const text = el('p');
      rich(L.learned, text);
      add(b, [
        el('h3', '', s.stars === 3 ? 'Perfect!' : 'You did it!'),
        stars(s.stars),
        text,
        el('div', 'row', [
          button('main', 'Next level', () => this.app.go(`play/${next}`)),
          button('plain', 'See its C++', () => this.app.go(this.home())),
          button('plain', 'Play again', () => this.start(this.level, false)),
        ]),
      ]);
    } else {
      const t = el('p');
      rich(`${s.say} You have no lives left. Use "Show me one move" whenever you are stuck.`, t);
      add(b, [
        el('h3', '', 'So close'),
        t,
        el('div', 'row', [
          button('main', 'Try again', () => this.start(this.level, false)),
          button('plain', 'See how the C++ does it', () => this.app.go(this.home())),
        ]),
      ]);
    }
    document.body.append(b);
    b.querySelector('.main').focus();
  }
  home() {
    return `${this.info.place}/${this.info.lesson}`;
  }
  key(k) {
    if (this.level === 4 || this.level === 3) {
      if (k === 'ArrowLeft') this.act(0);
      if (k === 'ArrowRight') this.act(1);
    }
  }
}
