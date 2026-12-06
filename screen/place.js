// The bar at the bottom of a place: what happens now, the buttons that run the C++, and the
// controls to go through it step by step, also backwards.
import { add, button, el, icon, rich, saved, save } from './dom.js';
import { engine } from './engine.js';

const SPEEDS = [0.25, 0.5, 1, 2, 4];
// 60 -> 60, word -> "word", letter -> 'x'
const literal = (p, v) =>
  p.word
    ? JSON.stringify(v)
    : p.letter
      ? `'${(v || 'x')[0] === "'" ? "\\'" : (v || 'x')[0]}'`
      : String(Math.round(Number(v)) || 0);

export class Player {
  constructor(app) {
    this.app = app;
    this.speed = saved.speed || 1;
    this.quiz = false;
  }

  load(lesson) {
    this.lesson = lesson;
    this.fresh = /\/\/@ fresh\b/.test(lesson.source || ''); // sorting: new numbers before every run
    const shape = (lesson.source || '').match(/\/\/@ view (boxes|bars) \w+ \w+\s*$/m);
    this.app.board.setShape(shape ? shape[1] : '', !!shape && lesson.id !== 'probing', lesson.id);
    this.from = this.to = this.at = lesson.at;
    this.busy = this.auto = false;
    this.tour = null;
    this.call = '';
    this.asked = null;
    this.done = null;
    this.values = Object.fromEntries(lesson.ops.map(o => [o.func, o.params.map(p => p.value)]));
    this.last = null;
    this.calls = [];
    this.peek = null;
    this.seek(lesson.at, 0.01);
    const n = this.step.picture.items.filter(i => /^n\d+$/.test(i.id) && /[a-z]{2}/i.test(i.text || ''));
    this.named = n.length ? Object.fromEntries(n.map(i => [i.id.slice(1), i.text])) : null;
  }
  get pace() {
    const n = this.to - this.from;
    return (n > 60 ? Math.max(660, 108000 / n) : 1800) / this.speed;
  } // long runs go faster

  /* ---------- running ---------- */
  run(call, op) {
    this.stop();
    this.call = call;
    this.app.code.price(op);
    const r = engine.run(call);
    if (r.problem && !r.ok && r.to === r.from) {
      this.say = r.problem.text;
      this.bad = true;
      this.draw();
      return;
    }
    this.bad = false;
    this.calls.push(call);
    if (this.app.flat && !this.app.task && !saved.read?.[this.lesson.id]) {
      saved.read = { ...saved.read, [this.lesson.id]: 1 };
      save();
    }
    this.app.explain.mark(op?.func || call.split('(')[0]);
    this.from = r.from;
    this.to = r.to;
    this.problem = r.problem || null;
    this.busy = true;
    this.auto = !this.app.teaching;
    this.at = r.from;
    if (this.auto) this.next();
    else this.seek(r.from);
    this.draw();
    if (!this.auto) this.ask();
    this.tick();
  }
  tick() {
    clearTimeout(this.timer);
    if (!this.auto) return;
    this.timer = setTimeout(
      () => {
        if (!this.auto) return;
        if (this.asked) return;
        if (this.at >= this.to) return this.finish();
        this.next();
        this.tick();
      },
      this.at === this.to ? this.pace * 0.8 : this.pace * (this.quick ? 0.5 : 1),
    );
  }
  stop() {
    clearTimeout(this.timer);
    this.auto = false;
    this.asked = null;
  }
  next() {
    if (this.at < this.to) {
      this.seek(this.at + 1);
      if (this.quiz && this.step.truth != null && this.auto) {
        this.asked = this.step;
        this.words();
        this.controls();
      }
    }
  }
  finish() {
    this.stop();
    if (this.at < this.to) this.seek(this.to);
    this.busy = false;
    this.draw();
    const d = this.done;
    this.done = null;
    d?.();
  }
  answer(yes) {
    const s = this.asked;
    this.asked = null;
    this.reply = yes === !!s.truth ? 'Right. ' : 'Not this time. ';
    this.words();
    this.controls();
    this.reply = '';
    this.tick();
  }
  seek(i, secs = Math.min(0.9, this.pace / 1600)) {
    const s = engine.look(i);
    this.at = s.at;
    this.step = s;
    this.peek = null;
    this.app.picture(s, secs);
    this.app.code.step(s);
    this.words();
    if (this.time) {
      this.time.value = s.at;
      this.time.setAttribute('aria-valuetext', `Step ${s.at - this.from} of ${this.to - this.from}`);
    }
    this.numbers();
  }
  play() {
    if (this.auto) {
      this.stop();
      this.controls();
      return;
    }
    if (this.at >= this.to) this.seek(this.from);
    this.busy = true;
    this.auto = true;
    this.next();
    this.controls();
    this.tick();
  }
  // class mode: first the question, then the answer
  ask() {
    if (this.at >= this.to) return;
    const s = engine.look(this.at + 1);
    engine.look(this.at);
    this.peek = s;
    this.app.code.step({ ...this.step, line: s.line || this.step.line });
    this.words();
    this.controls();
  }
  jump(i) {
    this.stop();
    if (this.app.teaching && i === this.at + 1 && !this.peek && i <= this.to) return this.ask();
    this.seek(Math.max(this.from, Math.min(this.to, i)));
    this.controls();
  }

  // runs one function at once with its usual inputs, for the list of algorithms
  start(func) {
    const o = this.lesson.ops.find(x => x.func === func);
    if (!o) return;
    const v = this.values[o.func];
    this.before = engine.look(this.at).output;
    this.run(`${o.func}(${o.params.map((p, i) => literal(p, v[i])).join(', ')})`, o);
  }
  // new random numbers in the array, written into the C++ itself, so that the code shows them too
  deal(then) {
    const src = this.app.current || this.lesson.source,
      m = src.match(/int (\w+)\[(\w+)\] = \{([^}]*)\};/);
    if (!m) return then?.();
    const k = m[3].split(',').length,
      pool = [];
    for (let v = 3; v < 50; v++) pool.push(v);
    for (let i = pool.length - 1; i > 0; i--) {
      const j = Math.floor(Math.random() * (i + 1));
      [pool[i], pool[j]] = [pool[j], pool[i]];
    }
    const out = src.replace(m[0], `int ${m[1]}[${m[2]}] = {${pool.slice(0, k).join(', ')}};`);
    this.app.lesson(this.lesson.id, out, true);
    this.app.board.forget();
    this.draw();
    then?.();
  }

  /* ---------- the guided tour ---------- */
  guide() {
    const t = this.app.tours[this.lesson.id];
    if (!t) return;
    this.app.lesson(this.lesson.id, '', true);
    this.tour = { t, i: -1 };
    this.forward();
  }
  forward() {
    const T = this.tour;
    if (!T) return;
    if (this.busy) {
      this.finish();
      return;
    }
    T.i++;
    if (T.i >= T.t.length) {
      saved.tours[this.lesson.id] = 1;
      save();
      this.tour = null;
      this.say = 'That was the tour. Now try the buttons yourself, with your own numbers.';
      this.draw();
      return;
    }
    const l = T.t[T.i];
    this.draw();
    if (l.call) {
      const op = this.lesson.ops.find(o => l.call.startsWith(o.func + '('));
      this.run(l.call, op);
    }
    if (T.i === T.t.length - 1) {
      saved.tours[this.lesson.id] = 1;
      save();
    }
  }

  /* ---------- drawing the bar ---------- */
  draw() {
    const bar = this.app.bar;
    bar.className = 'place';
    bar.textContent = '';
    this.text = el('p');
    this.text.setAttribute('aria-live', 'polite');
    this.count = el('span', 'count');
    this.line = el('div', 'words', [this.text, this.count]);
    this.row = el('div', 'row');
    bar.append(this.line, this.row);
    this.words();
    this.controls();
  }
  words() {
    if (!this.text) return;
    const s = this.step,
      T = this.tour?.t[this.tour.i],
      wrong = this.app.task?.wrong(s.at);
    let t = '';
    if (wrong) t = wrong;
    else if (this.peek)
      t =
        this.peek.truth != null
          ? `Line ${this.peek.line}: is \`${this.peek.ask}\` **true** or **false**?`
          : this.peek.line
            ? `What does line ${this.peek.line} do now?`
            : 'The function is at its end. What happens now?';
    else if (this.asked) t = `What do you think? Is \`${this.asked.ask}\` **true** or **false** now?`;
    else if (T) t = T.text;
    else if (this.busy) t = (this.reply || '') + (s.note || `Run \`${this.call}\`.`);
    else if (this.say) t = this.say;
    else if (this.problem) t = this.problem.text;
    else if (this.app.task && !this.call)
      t = 'Write the missing function on the right. With these buttons you can try it on your own numbers.';
    else if (this.call)
      t =
        this.step.output && this.wrote()
          ? `\`${this.call}\` is finished. It printed: **${this.wrote()}**`
          : `\`${this.call}\` is finished. Press a button to run more.`;
    else
      t =
        this.lesson.id === 'lab'
          ? 'Write your own C++ on the right and press **Run my code**. Everything that you make with pointers is drawn here.'
          : this.lesson.about;
    const lost =
      this.lesson.id === 'lab' && this.at === this.to && this.call && !this.problem && !this.asked
        ? this.step.heap.filter(h => h.lost).length
        : 0;
    if (lost)
      t += ` **${lost}** ${lost > 1 ? 'things' : 'thing'} made with \`new\` ${lost > 1 ? 'were' : 'was'} never deleted. That is a **memory leak**.`;
    if (this.app.task) t = this.app.task.lines(t);
    else if (!T) t = t.replace(/\b(line )(\d+)/gi, (_, w, n) => w + this.app.code.shown(+n));
    rich(t, this.text);
    this.line.classList.toggle('bad', !!(wrong || this.bad || (this.problem && !this.busy && !T)));
    this.numbers();
  }
  wrote() {
    const before = this.before || '';
    const o = this.step.output.startsWith(before) ? this.step.output.slice(before.length) : this.step.output;
    return o
      .trim()
      .replace(/\s*\n\s*/g, ', ')
      .slice(0, 120);
  }
  numbers() {
    if (this.count)
      this.count.textContent =
        this.busy && this.to > this.from ? `step ${this.at - this.from} of ${this.to - this.from}` : '';
  }
  controls() {
    const r = this.row;
    if (!r) return;
    r.textContent = '';
    this.time = null;
    if (this.asked) {
      add(r, [
        button('main', 'True', () => this.answer(true)),
        button('main', 'False', () => this.answer(false)),
        el('span', 'push'),
        button('plain', 'Stop asking', () => {
          this.quiz = false;
          this.asked = null;
          this.words();
          this.controls();
          this.tick();
        }),
      ]);
      return;
    }
    if (this.tour) {
      const { t, i } = this.tour;
      add(r, [
        button('plain', 'Stop the tour', () => {
          this.stop();
          this.finish();
          this.tour = null;
          this.draw();
        }),
        el('span', 'push'),
        el(
          'span',
          'dots',
          t.map((_, k) => el('i', k <= i ? 'on' : '')),
        ),
        el('span', 'push'),
        button('main', i === t.length - 1 ? 'Finish' : 'Next', () => this.forward()),
      ]);
      r.lastChild.focus({ preventScroll: true });
      return;
    }
    if (this.busy) {
      const time = (this.time = el('input'));
      time.id = 'time';
      time.type = 'range';
      time.min = this.from;
      time.max = this.to;
      time.value = this.at;
      time.setAttribute('aria-label', 'Go to any step');
      time.oninput = () => {
        this.stop();
        this.seek(+time.value, 0.2);
      };
      const end = this.at >= this.to;
      add(r, [
        button('icon', icon('prev'), () => this.jump(this.at - 1), 'One step back (left arrow)'),
        button(
          'icon main',
          icon(this.auto ? 'pause' : end ? 'again' : 'play'),
          () => this.play(),
          this.auto ? 'Stop (space)' : 'Play (space)',
        ),
        button('icon', icon('next'), () => this.jump(this.at + 1), 'One step on (right arrow)'),
        time,
        button(
          'speed',
          `${this.speed}×`,
          e => {
            this.speed = SPEEDS[(SPEEDS.indexOf(this.speed) + 1) % SPEEDS.length];
            saved.speed = this.speed;
            save();
            e.currentTarget.textContent = `${this.speed}×`;
          },
          'Speed',
        ),
        button('plain', 'Done', () => this.finish()),
      ]);
      return;
    }
    const left = [],
      right = [],
      tour = this.app.tours[this.lesson.id],
      level = this.app.levelOf(this.lesson.id);
    if (this.to > this.from)
      left.push(
        button(
          'icon',
          icon('again'),
          () => {
            this.seek(this.from);
            this.busy = true;
            this.jump(this.from);
          },
          'See it again, step by step',
        ),
      );
    if (tour && !this.app.flat)
      right.push(button('plain' + (saved.tours[this.lesson.id] ? '' : ' on'), 'Guide me', () => this.guide()));
    if (level != null && !this.app.flat)
      right.push(button('plain', 'Play the game', () => this.app.go(`play/${level}`)));
    const ops = this.lesson.ops.map(o => this.op(o)),
      more = button('plain', ['More', icon('down')], e => this.more(e.currentTarget, hidden)),
      hidden = [];
    if (this.app.task) return void add(r, [...left, ...ops]);
    add(r, [...left, ...ops, more, el('span', 'push'), right.length ? el('span', 'gap') : null, ...right]);
    const over = () => r.lastElementChild.getBoundingClientRect().right > r.getBoundingClientRect().right - 11;
    for (let k = ops.length - 1; k > 0 && over(); k--) {
      ops[k].remove();
      hidden.unshift(ops[k]);
    }
  }
  more(from, hidden) {
    this.app.pop(from, [
      el('div', 'stack', hidden),
      ...(hidden.length ? [el('div', 'stack')] : []),
      this.lesson.id !== 'lab'
        ? button('opt', ['Start again', el('small', '', 'Put everything back as it was')], () => {
            this.app.closePop();
            this.app.lesson(this.lesson.id);
          })
        : null,
      button(
        'opt',
        [
          this.quiz ? 'Stop asking me' : 'Ask me while it runs',
          el('small', '', 'Guess every decision before the code makes it'),
        ],
        () => {
          this.app.closePop();
          this.quiz = !this.quiz;
          this.say = this.quiz ? 'Good. Run something, and I will stop at every decision and ask you first.' : '';
          this.words();
        },
      ),
      this.app.flat && this.app.levelOf(this.lesson.id) != null
        ? button('opt', ['Play the game', el('small', '', 'Do by hand what this code does')], () =>
            this.app.go(`play/${this.app.levelOf(this.lesson.id)}`),
          )
        : null,
      this.lesson.used ? el('div', 'used', [el('b', '', 'Where it is used'), el('span', '', this.lesson.used)]) : null,
    ]);
  }
  // one button: its name, the real call under it and its inputs
  op(o) {
    const small = el('small'),
      v = this.values[o.func],
      box = el('div', 'op'),
      call = () => `${o.func}(${o.params.map((p, i) => literal(p, v[i])).join(', ')})`,
      show = () => {
        small.textContent = call();
      };
    show();
    const go = () => {
      this.app.closePop();
      if (this.busy) this.finish();
      if (this.app.task && !this.app.task.load()) return;
      if (this.fresh && this.calls.length) return this.deal(() => this.run(call(), o));
      this.say = '';
      this.problem = null;
      this.before = engine.look(this.at).output;
      this.run(call(), o);
    };
    if (this.app.flat) {
      const name = el('b', 'mono', o.func);
      box.append(button('', [name, o.cost ? el('small', 'price', o.cost) : null], go));
    } else box.append(button('', [el('b', '', o.label), small], go));
    if (o.hint) box.firstChild.title = o.hint;
    o.params.forEach((p, i) => {
      let e;
      if (this.named && this.named[p.value] && !p.word && !this.app.flat) {
        e = el('select');
        for (const k in this.named) {
          const q = el('option', '', this.named[k]);
          q.value = k;
          e.append(q);
        }
        e.value = v[i];
        e.onchange = () => {
          v[i] = e.value;
          show();
        };
      } else {
        e = el('input', p.word ? 'word' : '');
        e.value = v[i];
        e.inputMode = p.word || p.letter ? 'text' : 'numeric';
        e.maxLength = p.word ? 14 : p.letter ? 1 : 4;
        e.oninput = () => {
          v[i] = e.value;
          show();
        };
        e.onfocus = () => e.select();
        e.onkeydown = k => {
          k.stopPropagation();
          if (k.key === 'Enter') go();
          if (k.key === 'Escape') e.blur();
        };
      }
      e.setAttribute('aria-label', p.name);
      box.append(el('label', '', [o.params.length > 1 ? p.name : null, e]));
    });
    return box;
  }
  // what a link needs to show exactly this moment again
  moment() {
    const o = { r: this.calls, s: this.at };
    if (this.app.current) o.c = this.app.current;
    return btoa(unescape(encodeURIComponent(JSON.stringify(o))))
      .replace(/\+/g, '-')
      .replace(/\//g, '_')
      .replace(/=+$/, '');
  }
  restore(o) {
    o.r.slice(0, -1).forEach(c => {
      engine.look(engine.run(c).to);
      this.calls.push(c);
    });
    const last = o.r.at(-1);
    if (!last) return;
    this.run(
      last,
      this.lesson.ops.find(x => last.startsWith(x.func + '(')),
    );
    this.stop();
    this.peek = null;
    this.seek(Math.max(this.from, Math.min(this.to, o.s)));
    this.draw();
  }
  key(k) {
    if (this.tour) {
      if (k === 'ArrowRight') this.forward();
      return;
    }
    if (!this.busy) return;
    if (k === ' ') this.play();
    if (k === 'ArrowLeft') this.jump(this.at - 1);
    if (k === 'ArrowRight') this.jump(this.at + 1);
  }
}
