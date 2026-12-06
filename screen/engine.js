// The door to the C++ engine. Every call goes to a function in engine/api.cpp and
// comes back as text, which is read here.
import create from '../dist/engine.js';

let M = null;
export const ready = create().then(m => {
  M = m;
});
const call = (name, types, args, back = 'string') => M.ccall('api_' + name, back, types, args);
const json = (name, types = [], args = []) => JSON.parse(call(name, types, args) || 'null');
const N = 'number',
  S = 'string';

export const engine = {
  campus: () => json('campus'),
  search: t => json('search', [S], [t]),
  route: (a, b, how) => json('route', [N, N, N, N, N], [a.x, a.z, b.x, b.z, how]),
  lessons: () => json('lessons'),
  lesson: (id, source = '') => json('lesson', [S, S], [id, source]),
  check: (id, source) => json('check', [S, S], [id, source]),
  exercises: () => json('exercises'),
  tokens: s => json('tokens', [S], [s]),
  run: c => json('run', [S], [c]),
  back: i => call('back', [N], [i]),
  look: i => json('look', [N], [i]),
  source: n => call('source', [S], [n]),
  play: (level, seed) => json('play', [N, N], [level, seed]),
  act: a => json('act', [N], [a]),
  proceed: () => json('proceed'),
  help: () => json('help'),
  viva: (seed, saved) => json('viva', [N, S], [seed, saved]),
  question: t => json('question', [N], [t]),
  answer: i => !!call('answer', [N], [i], N),
  race: (n, order, seed, lanes) => json('race', [N, N, N, N], [n, order, seed, lanes]),
  hunt: (n, spread, missing, seed) => json('hunt', [N, N, N, N], [n, spread, missing, seed]),
  tests: () => json('tests'),
  measure: (t, l, n) => call('measure', [N, N, N], [t, l, n], N),
};
