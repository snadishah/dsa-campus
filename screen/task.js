// One exercise. The student writes the missing function; the C++ runs it on many examples, finds the
// smallest one that breaks it (engine/learn/exercise.cpp), and the diagram shows the step where it goes wrong.
import { $, add, button, el, icon, rich, saved, save } from './dom.js';
import { engine } from './engine.js';
import { editor, paintCode, strip, unite } from './code.js';

export const HOW_HARD = ['', 'Easy', 'Medium', 'Hard'];

export class Task {
  constructor(app, exercise) {
    this.app = app;
    this.e = exercise;
    this.empty = strip(exercise.starter);
    this.draft = saved.work?.[exercise.id] ?? this.empty;
  }
  start() {
    this.load();
    this.app.player.draw();
    this.words();
  }
  leave() {
    this.keep();
    this.app.code.lesson = null;
  }
  keep() {
    saved.work = { ...saved.work, [this.e.id]: this.draft };
    save();
  }

  // gives the student's code to the engine; false when it does not compile
  load() {
    if (this.loaded === this.draft) return true;
    const u = unite(this.e.starter, this.draft),
      l = engine.lesson(this.e.lesson, u.text);
    this.lineOf = u.line;
    this.verdict = null;
    if (l.problem) {
      this.verdict = { problem: l.problem, calls: [] };
      if (!this.app.code.lesson) this.use(engine.lesson(this.e.lesson, this.e.starter)); // a picture to look at
      this.loaded = null;
      this.show();
      return false;
    }
    this.use(l);
    this.loaded = this.draft;
    this.show();
    return true;
  }
  use(l) {
    const p = this.app.player;
    this.app.code.lesson = l;
    this.app.board.forget();
    p.say = '';
    p.bad = false;
    p.problem = null;
    p.load(l);
  }
  show() {
    this.app.code.draw();
    this.words();
  }
  check() {
    this.keep();
    this.loaded = null;
    if (!this.load()) return;
    const v = (this.verdict = engine.check(this.e.id, unite(this.e.starter, this.draft).text));
    this.look = false;
    if (v.right) {
      saved.solved = { ...saved.solved, [this.e.id]: 1 };
      save();
      this.show();
      this.app.player.say = `Right. Your code did the same as the solution in all ${v.tests} tests.`;
      this.app.player.draw();
      return;
    }
    this.failed = true;
    this.show();
    if (!v.calls.length) return;
    // play the example up to the step where it goes wrong
    const p = this.app.player,
      last = v.calls.at(-1);
    for (const c of v.calls.slice(0, -1)) {
      engine.look(engine.run(c).to);
      p.calls.push(c);
    }
    p.run(
      last,
      p.lesson.ops.find(o => last.startsWith(o.func + '(')),
    );
    p.stop();
    this.wrongAt = Math.max(p.from, Math.min(p.to, p.from + v.step));
    p.seek(this.wrongAt);
    p.draw();
  }
  // the engine counts the hidden lines too
  why() {
    return this.verdict.why.replace(/(line )(\d+)/gi, (_, w, n) => w + this.lineOf(+n));
  }
  // what the bar says at the step of the mistake
  wrong(at) {
    return this.verdict?.why && at === this.wrongAt && this.app.player.busy
      ? this.verdict.why.replace(/ in line \d+/, '')
      : '';
  }
  step(s) {
    if (!this.editor) return;
    const bad = this.wrong(s.at);
    if (this.app.player.busy && s.line) this.editor.mark(this.lineOf(s.line), bad ? '' : 'now');
  }

  /* ---------- the column on the left ---------- */
  words() {
    const b = $('#explain'),
      { app, e, verdict: v } = this,
      topic = app.lessons.find(l => l.id === e.lesson),
      part = (name, inside, cls = '') => el('section', cls, [el('h3', '', name), inside]);
    b.textContent = '';
    b.scrollTop = 0;
    add(b, [
      part('Your task', [
        rich(e.task, el('p')),
        el('p', 'about', [
          `${HOW_HARD[e.level]}. Topic: `,
          button('link', topic.name, () => app.go(`learn/${e.lesson}`)),
        ]),
      ]),
      v && this.result(v),
      e.hint &&
        (this.hint
          ? part('Hint', rich(e.hint, el('p')))
          : button('plain', 'Show a hint', () => {
              this.hint = true;
              this.words();
            })),
      (this.failed || saved.solved?.[e.id]) &&
        button('plain', this.look ? 'Back to my code' : 'Show a solution', () => {
          this.look = !this.look;
          this.show();
        }),
      !v &&
        part(
          'How the check works',
          rich(
            'Your function runs on hundreds of examples and is compared with the right one. If something is different, you get the **smallest example** that goes wrong, and the step where it happens.',
            el('p'),
          ),
        ),
    ]);
  }
  result(v) {
    const part = (cls, name, inside) => el('section', 'result ' + cls, [el('h3', '', name), inside]);
    if (v.right) {
      const all = this.app.exercises,
        next = [...all.slice(all.indexOf(this.e) + 1), ...all].find(x => !saved.solved?.[x.id]);
      return part(
        'right',
        [icon('check'), ' Right'],
        [
          el('p', '', `All ${v.tests} tests gave the right result.`),
          next
            ? button('main', 'Next exercise', () => this.app.go(`exercise/${next.id}`))
            : el('p', '', 'You have solved all exercises.'),
        ],
      );
    }
    if (v.problem && !v.calls.length)
      return part(
        'wrong',
        'It does not compile yet',
        rich(`Line ${this.lineOf(v.problem.line)}: ${v.problem.text}`, el('p')),
      );
    const row = (name, value) => (value ? [el('dt', '', name), el('dd', '', value)] : []);
    return part('wrong', 'This example goes wrong', [
      el('pre', '', v.calls.map(c => c + ';').join('\n')),
      el('dl', '', [
        ...row('Before the last line', v.before),
        ...row('Right result', v.should),
        ...row('Your result', v.is),
      ]),
      rich(this.why(), el('p')),
      el('p', 'about', 'The diagram stands at this step. Use the arrows to go back and see how it came to this.'),
    ]);
  }

  /* ---------- the code on the right ---------- */
  panel(b) {
    b.hidden = false;
    b.textContent = '';
    const v = this.verdict;
    b.append(el('header', '', el('b', 'title', this.look ? 'A solution' : 'Your code')));
    if (this.look) {
      this.editor = null;
      b.append(el('div', 'code', paintCode(strip(this.e.solution)).box));
      b.append(
        el('div', 'foot', [
          button('main', 'Back to my code', () => {
            this.look = false;
            this.show();
          }),
        ]),
      );
      return;
    }
    this.editor = editor(this.draft, { change: t => (this.draft = t), run: () => this.check() });
    b.append(this.editor.wrap);
    if (v?.problem && !v.calls.length) {
      const n = this.lineOf(v.problem.line);
      b.append(el('div', 'problem', [el('b', '', `Line ${n}`), rich(v.problem.text)]));
      setTimeout(() => this.editor?.mark(n));
    } else if (!v) {
      const n = this.draft.split('\n').findIndex(l => l.includes('Write your code here'));
      if (n > 0) setTimeout(() => this.editor?.mark(n + 1, 'here'));
    }
    b.append(
      el('div', 'foot', [
        button('main', 'Check my code', () => this.check()),
        el('span', 'push'),
        button('plain', 'Start over', () => {
          this.draft = this.empty;
          this.keep();
          this.loaded = this.verdict = null;
          this.load();
          this.app.player.draw();
        }),
      ]),
    );
  }
}
