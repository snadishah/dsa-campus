// The front page. The title is an array of letters in the wrong order, and selection sort puts them right.
// That is not a film: the C++ below runs in the engine, and every step of it moves the boxes.
import { $, button, el } from './dom.js';
import { engine } from './engine.js';

const TITLE = 'DSACAMPUS',
  still = matchMedia('(prefers-reduced-motion: reduce)'),
  SOURCE = letters => `//@ view bars a n
#include <iostream>
using namespace std;
int n = ${TITLE.length};
int a[${TITLE.length}] = {${letters.join(', ')}};
//@ op sort
void sort() {
    for (int i = 0; i < n - 1; i++) {
        int smallest = i;
        for (int j = i + 1; j < n; j++) {
            if (a[j] < a[smallest]) smallest = j;
        }
        int temp = a[i];
        a[i] = a[smallest];
        a[smallest] = temp;
    }
}
int main() { return 0; }
`;

// small pictures for the sign, white lines like the symbols on a road sign
const DRAWN = {
  learn:
    '<rect x="2" y="13" width="30" height="20" rx="3"/><path d="M22 13v20M28 23h12"/><path d="M36 18l5 5-5 5"/><rect x="44" y="13" width="30" height="20" rx="3"/><path d="M64 13v20"/>',
  write:
    '<path d="M4 8h30M12 18h44M12 28h24M4 38h16"/><path class="hot" d="M42 28h26"/><path class="hot" d="M62 35l8 8M70 35l-8 8"/>',
  algo: '<path d="M6 40V30M18 40V24M30 40V18M42 40V12M54 40V6"/><path class="hot" d="M4 8h22M20 2l6 6-6 6"/>',
  walk: '<path d="M2 40h72M14 40V26h48v14M24 26c0-9 6-15 14-15s14 6 14 15M38 11V5M22 40v-8M30 40v-8M38 40v-8M46 40v-8M54 40v-8"/>',
  play: '<circle cx="38" cy="10" r="6"/><circle cx="20" cy="34" r="6"/><circle class="hot" cx="56" cy="34" r="6"/><path d="M34 15l-10 14M42 15l10 14"/>',
};

export class Start {
  constructor(app) {
    this.app = app;
    this.row = $('#title');
    this.line = $('#sorted');
    this.boxes = [...TITLE].map((c, i) => {
      const e = el('b', '', c);
      const n = el('i', '', String(i)); // the index below the box
      n.style.setProperty('--at', i + (i > 2 ? 0.45 : 0));
      this.row.append(e, n);
      return e;
    });
    const choice = (to, art, name, text) => {
      const pic = el('span', 'art');
      pic.innerHTML = `<svg viewBox="0 0 76 46" aria-hidden="true">${art}</svg>`;
      return button(to === 'structures' ? 'first' : '', [pic, el('b', '', name), el('small', '', text)], () =>
        app.go(to),
      );
    };
    $('#ways').replaceChildren(
      choice('structures', DRAWN.learn, 'Data structures', 'Arrays, lists, stacks, trees, hash tables and graphs'),
      choice('algorithms', DRAWN.algo, 'Algorithms', 'Searching, sorting, graphs, recursion and more'),
      choice(
        'exercises',
        DRAWN.write,
        'Write it yourself',
        `${app.exercises.length} exercises that show the exact step where your code breaks`,
      ),
      choice('campus', DRAWN.walk, 'Walk the campus', 'The same topics in 3D, at the places of NUST'),
      choice('game', DRAWN.play, 'Play the game', `${app.levels.length} levels in which you are the algorithm`),
    );
  }
  place(order, secs) {
    // order[slot] = which letter lies there; there is a gap between the two words
    this.row.style.setProperty('--secs', secs + 's');
    order.forEach((letter, slot) => this.boxes[letter].style.setProperty('--at', slot + (slot > 2 ? 0.45 : 0)));
  }
  look(of) {
    this.boxes.forEach((b, i) => (b.className = of(i)));
  }
  begin() {
    this.end();
    const right = [...TITLE].map((_, i) => i);
    if (still.matches) {
      this.place(right, 0);
      this.look(() => 'done');
      this.line.textContent = '';
      return;
    }
    const order = [5, 2, 8, 0, 6, 1, 7, 4, 3];
    this.place(order, 0);
    this.look(() => '');
    engine.lesson('sorting', SOURCE(order));
    const r = engine.run('sort()'),
      steps = [];
    let last = '';
    for (let i = r.from; i <= r.to; i++) {
      const p = engine.look(i).diagram,
        bars = p.items.filter(q => q.kind === 'bar').sort((a, b) => a.x - b.x),
        at = bars.map(q => +q.text),
        sign = n => p.signs.find(q => q.text === n)?.x,
        near = x => (x == null ? -1 : bars.findIndex(q => Math.abs(q.x - x) < 0.1)),
        s = { at, i: near(sign('i')), j: near(sign('j')), small: near(sign('smallest')) },
        key = JSON.stringify(s);
      if (key === last || new Set(at).size < at.length) continue; // in the middle of a swap one letter is there twice
      last = key;
      steps.push(s);
    }
    let n = 0,
      swaps = 0;
    const next = () => {
      const s = steps[n++];
      if (!s) {
        this.place(right, 0.4);
        this.look(() => 'done');
        this.line.replaceChildren(
          `Sorted by selection sort in ${swaps} swaps, running in our own C++. `,
          button('', 'Again', () => this.begin()),
        );
        return;
      }
      const moved = n > 1 && s.at.join() !== steps[n - 2].at.join();
      if (moved) swaps++;
      this.place(s.at, moved ? 0.42 : 0);
      this.look(letter => {
        const slot = s.at.indexOf(letter);
        return moved && steps[n - 2].at[slot] !== letter
          ? 'set'
          : slot < s.i
            ? 'done'
            : slot === s.j || slot === s.small
              ? 'now'
              : '';
      });
      this.line.textContent = 'Selection sort is putting the title in order …';
      this.timer = setTimeout(next, moved ? 500 : 62);
    };
    this.timer = setTimeout(next, 900);
  }
  end() {
    clearTimeout(this.timer);
  }
}
