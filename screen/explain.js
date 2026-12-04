// The column on the left of the plain view: what it is, how it works, what it costs, when to use it.
// The words come from lessons/explain.txt.
import { $, add, button, el, icon, rich, saved, save } from './dom.js';

// "@queue" starts a topic, then every line is "key: text"
export function readTopics(text) {
  const all = {};
  let t = null;
  for (const line of text.split('\n')) {
    const s = line.trim();
    if (!s || s[0] === '#') continue;
    if (s[0] === '@') t = all[s.slice(1)] = { ops: {} };
    else {
      const k = s.indexOf(':'),
        key = s.slice(0, k).trim(),
        v = s.slice(k + 1).trim();
      if (['what', 'how', 'when', 'care'].includes(key)) t[key] = v;
      else t.ops[key] = v.split(' / ').map(x => x.trim());
    }
  }
  return all;
}

export class Explain {
  constructor(app) {
    this.app = app;
    this.box = $('#explain');
    this.open = saved.explain !== false;
  }
  width() {
    return this.box.hidden ? 0 : this.box.offsetWidth + 14;
  }
  toggle(on) {
    this.open = on;
    saved.explain = on;
    save();
    this.app.layout();
  }
  // lesson: from the engine
  draw(lesson) {
    const t = this.app.topics[lesson.id] || { ops: {} },
      b = this.box;
    this.ops = {};
    b.textContent = '';
    b.scrollTop = 0;
    const part = (name, inside) => (inside ? el('section', '', [el('h3', '', name), inside]) : null),
      steps = lesson.ops
        .filter(o => t.ops[o.func])
        .map(o => {
          const e = (this.ops[o.func] = el('div', 'way', [
            el('h4', '', [el('code', '', `${o.func}()`), o.cost ? el('span', 'cost', o.cost) : null]),
            el(
              'ol',
              '',
              t.ops[o.func].map(s => rich(s, el('li'))),
            ),
          ]));
          return e;
        }),
      mine = this.app.exercises.filter(e => e.lesson === lesson.id);
    add(b, [
      part('What it is', rich(t.what || lesson.about, el('p'))),
      part('How it works', [t.how ? rich(t.how, el('p')) : null, ...steps]),
      part('When to use it', t.when ? rich(t.when, el('p')) : null),
      part('Take care', t.care ? rich(t.care, el('p')) : null),
      mine.length
        ? part(
            'Exercises',
            mine.map(e =>
              button('opt', [e.name, saved.solved?.[e.id] ? icon('check') : el('small', '', 'Write it yourself')], () =>
                this.app.go(`exercise/${e.id}`),
              ),
            ),
          )
        : null,
    ]);
  }
  // the operation that runs now
  mark(func) {
    for (const f in this.ops) this.ops[f].classList.toggle('on', f === func);
    const e = this.ops?.[func];
    if (!e) return;
    const top = e.offsetTop - 14,
      b = this.box;
    if (top < b.scrollTop || top + e.offsetHeight > b.scrollTop + b.clientHeight)
      b.scrollTo({ top, behavior: 'smooth' });
  }
}
