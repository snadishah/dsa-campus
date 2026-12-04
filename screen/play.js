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

export class Game {
  constructor(app) {
    this.app = app;
  }
  start(level) {
    this.level = level;
    this.info = this.app.levels[level];
    this.fresh = true;
    this.close();
    this.state = engine.play(level, 1 + Math.floor(Math.random() * 9999));
    this.app.view.forget();
    this.show();
    this.wait();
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
  }

  draw() {
    const s = this.state,
      bar = this.app.bar;
    bar.className = 'place game';
    bar.textContent = '';
    const text = el('p');
    text.setAttribute('aria-live', 'polite');
    rich(this.fresh ? `${this.info.goal} ${s.say}` : s.say, text);
    const line = el('div', 'words' + (s.good ? '' : ' bad'), [text]),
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
    if (this.level === 3) moves.push(B('Left line', 0), B('Right line', 1));
    if (this.level === 4) moves.push(B('Go left', 0, 'smaller'), B('Go right', 1, 'bigger'));
    if (this.level === 5) {
      const l = B('Rotate left', 1000),
        r = B('Rotate right', 1001);
      l.disabled = r.disabled = s.chosen < 0 || s.waiting;
      moves.push(l, r);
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
      button('plain', 'Show me one move', () => this.help()),
      button('icon', icon('again'), () => this.start(this.level), 'Start again'),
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
          button('plain', 'Play again', () => this.start(this.level)),
        ]),
      ]);
    } else {
      const t = el('p');
      rich(`${s.say} You have no lives left. Use "Show me one move" whenever you are stuck.`, t);
      add(b, [
        el('h3', '', 'So close'),
        t,
        el('div', 'row', [
          button('main', 'Try again', () => this.start(this.level)),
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
