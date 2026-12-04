// The panel on the right: the C++ of this lesson, with the line that is running, and the memory.
import { button, el, icon, rich, saved, save } from './dom.js';
import { engine } from './engine.js';

const KIND = ['', '', 'k', 't', 'n', 'n', 's', 's', '', 'c', 'k'];

// source text -> one element per line, coloured with the lexer of the engine
export function paintCode(source, hidden = () => false) {
  const tokens = engine.tokens(source.replace(/[^\x00-\x7f]/g, '?')),
    box = document.createDocumentFragment(),
    lines = source.split('\n'),
    rows = [];
  let start = 0,
    t = 0,
    shown = 0;
  lines.forEach((line, n) => {
    const end = start + line.length;
    while (t < tokens.length && tokens[t + 1] <= start) t += 3;
    if (!hidden(line)) {
      const row = el('div', 'l', el('i', '', String(++shown))),
        text = el('span');
      let at = start;
      for (let k = t; k < tokens.length && tokens[k] < end; k += 3) {
        const a = Math.max(tokens[k], start),
          b = Math.min(tokens[k + 1], end),
          c = KIND[tokens[k + 2]];
        if (a > at) text.append(source.slice(at, a));
        text.append(c ? el('span', c, source.slice(a, b)) : source.slice(a, b));
        at = b;
      }
      if (at < end) text.append(source.slice(at, end));
      row.append(text);
      box.append(row);
      rows[n + 1] = row;
    }
    start = end + 1;
  });
  return { box, rows };
}

export const secret = line => /^\s*\/\/@/.test(line);
// the //@ lines tell the app which buttons to show; they are hidden, and put back after editing
export const strip = source =>
  source
    .split('\n')
    .filter(l => !secret(l))
    .join('\n');
export function unite(source, edited) {
  const out = edited.split('\n'),
    old = source.split('\n'),
    top = [];
  let i = 0;
  while (i < old.length && secret(old[i])) top.push(old[i++]);
  const from = [];
  out.forEach((_, n) => from.push(n + 1));
  let after = 0;
  for (; i < old.length; i++) {
    if (!secret(old[i])) continue;
    const notes = [old[i]];
    while (secret(old[i + 1] || '')) notes.push(old[++i]);
    const anchor = old[i + 1] || '',
      name = anchor.match(/(\w+)\s*\(/)?.[1];
    let k = out.findIndex((l, n) => n >= after && l === anchor && anchor.trim());
    if (k < 0 && name)
      k = out.findIndex(l => new RegExp(`^[\\w<>*&\\s]+\\b${name}\\s*\\(`).test(l) && !l.includes(';'));
    if (k >= 0) {
      out.splice(k, 0, ...notes);
      from.splice(k, 0, ...notes.map(() => 0));
      after = k + notes.length;
    }
  }
  return {
    text: [...top, ...out].join('\n'),
    line: n => {
      const k = n - top.length - 1;
      return from[k] || 1;
    },
  }; // line: where a line of the joined text is in the editor
}

// a text box with coloured C++ in it; mark(line) paints one line
export function editor(text, { change, run }) {
  const area = el('textarea'),
    pre = el('pre'),
    nums = el('div', 'nums'),
    band = el('div', 'band'),
    wrap = el('div', 'edit', el('div', '', [band, nums, pre, area]));
  area.value = text;
  area.spellcheck = false;
  area.setAttribute('aria-label', 'Your C++ code');
  area.autocapitalize = 'off';
  band.hidden = true;
  const paint = () => {
    pre.textContent = '';
    const { rows } = paintCode(area.value);
    for (const r of rows.slice(1)) pre.append(...r.lastChild.childNodes, '\n');
    nums.textContent = rows
      .slice(1)
      .map((_, i) => i + 1)
      .join('\n');
  };
  area.oninput = () => {
    paint();
    band.hidden = true;
    change(area.value);
  };
  area.onkeydown = e => {
    e.stopPropagation();
    if (e.key === 'Tab') {
      e.preventDefault();
      document.execCommand('insertText', false, '    ');
    }
    if (e.key === 'Enter' && (e.metaKey || e.ctrlKey)) {
      e.preventDefault();
      run();
    }
    if (e.key === 'Enter' && !e.metaKey && !e.ctrlKey) {
      const line = area.value.slice(0, area.selectionStart).split('\n').pop(),
        pad = line.match(/^\s*/)[0] + (/\{\s*$/.test(line) ? '    ' : '');
      if (pad) {
        e.preventDefault();
        document.execCommand('insertText', false, '\n' + pad);
      }
    }
    if (e.key === 'Escape') area.blur();
  };
  paint();
  const mark = (n, look = '') => {
    band.hidden = !n;
    if (!n) return;
    band.className = 'band ' + look;
    const y = 4 + (n - 1) * 22;
    band.style.top = y + 'px';
    if (y < wrap.scrollTop + 30 || y > wrap.scrollTop + wrap.clientHeight - 60)
      wrap.scrollTop = Math.max(0, y - wrap.clientHeight * 0.4);
  };
  return { wrap, area, mark };
}

export class CodePanel {
  constructor(app) {
    this.app = app;
    this.box = document.querySelector('#panel');
    this.tab = 'code';
    this.open = saved.panel !== false;
  }
  width() {
    return this.box.hidden ? 0 : this.box.offsetWidth + 14;
  }
  // the engine counts the hidden lines too, the panel does not
  shown(n) {
    return this.lesson ? n - this.lesson.source.split('\n').slice(0, n).filter(secret).length : n;
  }
  // a lesson was loaded
  load(lesson, editing = false) {
    this.lesson = lesson;
    this.editing = editing || (lesson.id === 'lab' && !!lesson.problem);
    this.problem = lesson.problem || null;
    this.draft = null;
    this.draw();
  }
  toggle(on) {
    this.open = on;
    saved.panel = on;
    save();
    this.draw();
    this.app.layout();
  }
  draw() {
    const b = this.box;
    if (this.app.task) return this.app.task.panel(b);
    b.hidden = !this.open || !this.lesson || !!this.app.playing;
    b.textContent = '';
    if (b.hidden) return;
    const tabs = [
      ['code', 'C++ code'],
      ['memory', 'Memory'],
    ].map(([id, name]) =>
      button(this.tab === id ? 'on' : '', name, () => {
        this.tab = id;
        this.draw();
        if (this.last) this.step(this.last);
      }),
    );
    b.append(
      el('header', '', [
        el('div', 'seg', tabs),
        button('icon', icon('close'), () => this.toggle(false), 'Close the code'),
      ]),
    );
    this.goal = null;
    this.rows = null;
    this.here = null;
    if (this.tab === 'memory') {
      this.memory = el('div', 'memory');
      b.append(this.memory);
      if (this.last) this.step(this.last);
      return;
    }
    if (this.editing) return this.drawEditor();
    const { box, rows } = paintCode(this.lesson.source, secret);
    this.goal = null;
    this.rows = rows;
    this.code = el('div', 'code', box);
    this.code.tabIndex = 0;
    this.code.setAttribute('aria-label', 'C++ code');
    this.printed = el('div', 'printed');
    b.append(this.code, this.printed);
    const mine = saved.mine?.[this.lesson.id];
    this.cost = el('span', 'cost');
    b.append(
      el('div', 'foot', [
        button('plain', 'Edit the code', () => {
          this.editing = true;
          this.draw();
          this.app.layout();
        }),
        mine ? button('plain', 'Use the original', () => this.original()) : null,
        el('span', 'push'),
        this.cost,
      ]),
    );
    if (this.last) this.step(this.last);
    this.price();
  }
  price(op = this.op) {
    this.op = op;
    if (!this.cost) return;
    this.cost.textContent = '';
    if (op?.cost) this.cost.append('Cost: ', el('b', '', op.cost));
  }
  original() {
    delete saved.mine[this.lesson.id];
    save();
    this.app.lesson(this.lesson.id);
  }

  drawEditor() {
    const text = this.draft ?? strip(this.lesson.source),
      e = editor(text, { change: v => (this.draft = v), run: () => this.run() });
    this.draft = text;
    this.box.append(e.wrap);
    if (this.problem) {
      const n = this.lineOf ? this.lineOf(this.problem.line) : unite(this.lesson.source, text).line(this.problem.line);
      this.box.append(el('div', 'problem', [el('b', '', `Line ${n}`), rich(this.problem.text)]));
      setTimeout(() => e.mark(n));
    }
    const starters =
      this.lesson.id === 'lab'
        ? button('plain', ['Examples', icon('down')], e =>
            this.app.pop(
              e.currentTarget,
              this.app.starters.map(s =>
                button('opt', [s.name, el('small', '', s.about)], () => {
                  this.app.closePop();
                  this.draft = s.code;
                  this.problem = null;
                  this.draw();
                }),
              ),
            ),
          )
        : button('plain', 'Cancel', () => {
            this.editing = false;
            this.problem = null;
            this.draft = null;
            if (this.lesson.problem) this.original();
            else this.draw();
          });
    this.box.append(el('div', 'foot', [button('main', 'Run my code', () => this.run()), starters, el('span', 'push')]));
  }
  run() {
    const u = unite(this.lesson.source, this.draft),
      draft = this.draft;
    this.lineOf = u.line;
    saved.mine = { ...saved.mine, [this.lesson.id]: u.text };
    const ok = this.app.lesson(this.lesson.id, u.text);
    if (!ok) {
      this.draft = draft;
      this.editing = true;
      this.problem = this.lesson.problem;
      this.draw();
      this.app.layout();
    } else save();
    this.lineOf = null;
  }

  // the line that runs now, or what is in the memory
  step(s) {
    this.last = s;
    if (this.app.task) return this.app.task.step(s);
    if (this.box.hidden) return;
    if (this.tab === 'memory') {
      const m = this.memory;
      m.textContent = '';
      const table = (title, small, list, row) => {
          if (!list.length) return;
          m.append(
            el('h3', '', [title, small ? el('small', '', '  ' + small) : null]),
            el('table', '', el('tbody', '', list.map(row))),
          );
        },
        variable = v =>
          el('tr', v.look || '', [
            el('td', '', [v.name, el('small', '', v.type)]),
            el('td', '', [v.value, el('small', '', v.address)]),
          ]);
      let calls = 0;
      for (const f of s.frames) {
        if (f.title || f.vars.length) {
          calls++;
          table(
            f.title || 'Local variables',
            calls === 1 ? 'running now' : 'waiting',
            f.vars.length ? f.vars : [{ name: 'no variables', type: '', value: '', address: '' }],
            variable,
          );
        }
      }
      table('Global variables', '', s.globals, variable);
      table('Heap', 'made with new', s.heap, h =>
        el('tr', h.lost ? 'lost' : h.look || '', [
          el('td', '', [h.address, h.lost ? el('small', '', 'lost: nobody points here') : null]),
          el('td', '', h.value),
        ]),
      );
      if (!m.childNodes.length) m.append(el('p', '', 'Nothing is in the memory yet.'));
      return;
    }
    if (!this.rows) return;
    const row = s.line ? this.rows[s.line] : null;
    if (row !== this.here) {
      this.here?.classList.remove('here');
      row?.classList.add('here');
      this.here = row;
    }
    if (row) {
      const c = this.code,
        y = row.offsetTop - c.offsetTop,
        top = this.goal ?? c.scrollTop; // while it is still scrolling, look at where it will stop
      if (y < top + 60 || y > top + c.clientHeight - 90) this.scroll(y - c.clientHeight * 0.4);
    }
    if (this.printed.textContent !== s.output) {
      this.printed.textContent = s.output;
      this.printed.scrollTop = 1e6;
    }
  }
  // show a function before anything runs
  point(func) {
    if (!this.rows) return;
    const i = this.lesson.source.split('\n').findIndex(l => new RegExp(`^[\\w<>*&\\s]+\\b${func}\\s*\\(`).test(l));
    const row = this.rows[i + 1];
    if (row) this.scroll(row.offsetTop - this.code.offsetTop - 60);
  }
  scroll(y) {
    const c = this.code;
    const top = (this.goal = Math.min(Math.max(0, y), c.scrollHeight - c.clientHeight));
    c.scrollTo({ top, behavior: 'smooth' });
    c.onscrollend = () => (this.goal = null); // from now on the reader may scroll too
    if (Math.abs(c.scrollTop - top) < 1) this.goal = null;
  }
}
