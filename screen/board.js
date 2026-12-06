// The plain view: the same step as a drawing from a textbook, with boxes, circles and arrows.
// The C++ says what there is and where it stands. Things that keep their id move to their new place.
import { $, button, el, icon } from './dom.js';

const NS = 'http://www.w3.org/2000/svg',
  U = 50, // one step of the C++ picture in drawing units
  still = matchMedia('(prefers-reduced-motion: reduce)');
const svg = (tag, at = {}, inside = []) => {
  const e = document.createElementNS(NS, tag);
  for (const k in at) e.setAttribute(k, at[k]);
  for (const x of [inside].flat()) e.append(x);
  return e;
};
const write = (text, x, y, cls, size, anchor = 'middle') =>
  svg('text', { x, y: y + size * 0.35, class: cls, 'font-size': size, 'text-anchor': anchor }, text);
const box = (w, h, r = 5, x = 0, y = 0) => svg('rect', { x: x - w / 2, y: y - h / 2, width: w, height: h, rx: r });
// longer texts get smaller letters, so that they stay inside
const fit = (text, wide, most = 20) => Math.min(most, (wide / Math.max(1, String(text).length)) * 1.62);

// half the width and height of every kind of thing, and where its small text goes
const SIZE = {
  cell: [26.5, 26.5],
  slot: [26.5, 26.5],
  value: [21.5, 21.5],
  bar: [21.5, 21.5],
  node: [21, 21],
  box: [41, 21],
  box2: [50, 21],
  null: [22, 11],
  name: [4, 12],
  small: [26.5, 16.5],
  letter: [21, 21],
  peg: [88, 5],
  disk: [40, 13],
  call: [50, 25],
};
const DRAW = {
  cell: (i, g) => {
    g.append(box(53, 53, 2));
    if (i.text) g.append(write(i.text, 0, 0, 't', fit(i.text, 46)));
    if (i.sub) g.append(write(i.sub, 0, 39, 'sub', 14));
  },
  slot: (i, g) => {
    g.append(box(53, 53, 2));
    if (i.text) g.append(write(i.text, 0, 0, 't', 20));
    if (i.sub) g.append(write(i.sub, -35, 0, 'sub', 14, 'end'));
  },
  value: (i, g) => g.append(box(43, 43, 7), write(i.text || '', 0, 0, 't', fit(i.text, 38))),
  bar: (i, g, v) => {
    const h = (Math.max(0, i.size || 1) / v.most) * 165 + 6;
    g.append(
      svg('rect', { class: 'col' + (v.growing ? ' grow' : ''), x: -21.5, y: -32 - h, width: 43, height: h, rx: 4 }),
      box(43, 43, 7),
      write(i.text || '', 0, 0, 't', fit(i.text, 38)),
    );
  },
  node: (i, g) => {
    g.append(svg('circle', { r: 21 }), write(i.text || '', 0, 0, 't', fit(i.text, 34, 18)));
    if (i.sub)
      g.append(
        i.leaf
          ? write(i.sub, 0, 32, 'sub', 13)
          : i.cramped
            ? write(i.sub, 7, 52, 'sub', 13, 'start') // the next node leaves no room on the right: beside the line down
            : write(i.sub, 27, 5, 'sub', 13, 'start'),
      );
  },
  box: (i, g) => {
    g.append(
      box(82, 42, 5),
      svg('path', { class: 'in', d: 'M13 -21V21' }),
      svg('circle', { class: 'dot', cx: 27, r: 4 }),
    );
    g.append(write(i.text || '', -14, 0, 't', fit(i.text, 46)));
    if (i.sub) g.append(write(i.sub, 0, 33, 'sub', 13));
  },
  box2: (i, g) => {
    g.append(box(100, 42, 5), svg('path', { class: 'in', d: 'M-26 -21V21M26 -21V21' }));
    g.append(
      svg('circle', { class: 'dot', cx: 38, cy: -8, r: 4 }),
      svg('circle', { class: 'dot', cx: -38, cy: 8, r: 4 }),
    );
    g.append(write(i.text || '', 0, 0, 't', fit(i.text, 46)));
    if (i.sub) g.append(write(i.sub, 0, 33, 'sub', 13));
  },
  null: (i, g) => g.append(write(i.text, 0, 0, 'nil', 17)),
  name: (i, g) => g.append(write(i.text, 0, 0, 'name', 17, 'end')),
  small: (i, g) => g.append(box(53, 33, 0), write(i.text || '', 0, 0, 't', fit(i.text, 44, 16))),
  letter: (i, g) => g.append(box(42, 42, 7), write(i.text || '', 0, 0, 't', 20)),
  peg: (i, g) => {
    const h = (i.size || 4) * 28 + 26;
    g.append(svg('path', { d: `M0 0V${-h}M-88 2H88` }));
    if (i.sub) g.append(write(i.sub, 0, 22, 'sub', 15));
  },
  disk: (i, g) => g.append(box(44 + (i.size || 1) * 24, 26, 6), write(i.text, 0, 0, 't', 16)),
  call: (i, g) => {
    g.append(box(100, 50, 7), write(i.text || '', 0, i.sub ? -8 : 0, 't', fit(i.text, 92, 16)));
    if (i.sub) g.append(write(i.sub, 0, 13, 'sub', 13));
  },
};

export class Board {
  constructor() {
    this.root = $('#board');
    this.vars = el('div', 'vars');
    this.svg = svg('svg', { role: 'img', 'aria-label': 'Diagram of this step' });
    this.svg.append(
      svg(
        'defs',
        {},
        ['', 'now', 'set', 'done', 'bad', 'off'].map(c =>
          svg(
            'marker',
            {
              id: 'arrow-' + c,
              class: c,
              viewBox: '0 0 10 10',
              refX: 8.5,
              refY: 5,
              markerWidth: 11,
              markerHeight: 11,
              markerUnits: 'userSpaceOnUse',
              orient: 'auto-start-reverse',
            },
            svg('path', { d: 'M0 .8L9.500 5L0 9.200z' }),
          ),
        ),
      ),
    );
    this.lines = svg('g');
    this.items = svg('g');
    this.tags = svg('g');
    this.svg.append(this.lines, this.items, this.tags);
    this.root.append(this.vars, this.svg, this.tools());
    this.user = { k: 1, x: 0, y: 0 }; // your own zoom and position, on top of the one that fits
    this.hand();
    this.things = new Map();
    this.links = new Map();
    new ResizeObserver(() => this.frame(0)).observe(this.root);
    this.forget();
  }
  forget() {
    this.room = null;
    this.most = 1;
    if (this.user) this.user = { k: 1, x: 0, y: 0 };
  }

  /* ---------- zoom in, zoom out, drag ---------- */
  tools() {
    const z = (k, name, tip) => button('icon', icon(name), () => this.zoom(k), tip);
    this.shape = el('div', 'seg', [
      button('', 'Boxes', () => this.turn('boxes'), 'Values in boxes'),
      button('', 'Bars', () => this.turn('bars'), 'Values as bars: the taller, the bigger'),
    ]);
    this.kit = el('div', 'zoom', [
      this.shape,
      z(1 / 1.3, 'minus', 'Zoom out (-)'),
      z(1.3, 'plus', 'Zoom in (+)'),
      button('fit', 'Fit', () => this.zoom(0), 'Show all of it again (0)'),
    ]);
    return this.kit;
  }
  // which shape the row of values has; the lesson decides first, you can switch
  setShape(native, can, lesson) {
    if (lesson !== this.lesson) this.mode = ''; // every topic starts in its own shape
    this.lesson = lesson;
    this.native = native;
    this.can = can;
    this.mode = can ? this.mode || native : native;
    this.shape.hidden = !can;
    for (const b of this.shape.children) b.classList.toggle('on', b.textContent.toLowerCase() === this.mode);
  }
  turn(mode) {
    if (mode === this.mode) return;
    this.mode = mode;
    this.setShape(this.native, this.can, this.lesson);
    this.growing = mode === 'bars';
    this.room = null;
    this.onTurn?.();
    this.growing = false;
  }
  zoom(k, at = null) {
    const u = this.user,
      v = this.vb;
    if (!k || !v) {
      this.user = { k: 1, x: 0, y: 0 };
      return this.apply();
    }
    const nk = Math.max(0.4, Math.min(6, u.k * k));
    if (nk === u.k) return;
    const p = at || { x: v.x + v.w / 2, y: v.y + v.h / 2 },
      fx = (p.x - v.x) / v.w,
      fy = (p.y - v.y) / v.h,
      w = (v.w * u.k) / nk,
      h = (v.h * u.k) / nk,
      e = this.eye;
    u.x = p.x - fx * w + w / 2 - (e.x + e.w / 2);
    u.y = p.y - fy * h + h / 2 - (e.y + e.h / 2);
    u.k = nk;
    this.apply();
  }
  hand() {
    const s = this.svg;
    let down = null;
    s.addEventListener(
      'wheel',
      e => {
        e.preventDefault();
        const p = new DOMPoint(e.clientX, e.clientY).matrixTransform(s.getScreenCTM().inverse());
        this.zoom(Math.exp(-e.deltaY * (e.ctrlKey ? 0.01 : 0.0022)), p);
      },
      { passive: false },
    );
    s.addEventListener('pointerdown', e => {
      if (e.button !== 0) return;
      down = { x: e.clientX, y: e.clientY, ux: this.user.x, uy: this.user.y, k: this.vb.w / s.clientWidth };
      s.setPointerCapture(e.pointerId);
      s.classList.add('moving');
    });
    s.addEventListener('pointermove', e => {
      if (!down) return;
      const m = Math.max(this.vb.w / s.clientWidth, this.vb.h / s.clientHeight);
      this.user.x = down.ux - (e.clientX - down.x) * m;
      this.user.y = down.uy - (e.clientY - down.y) * m;
      this.apply();
    });
    const up = () => {
      down = null;
      s.classList.remove('moving');
    };
    s.addEventListener('pointerup', up);
    s.addEventListener('pointercancel', up);
    s.addEventListener('dblclick', () => this.zoom(0));
  }
  // the part of the drawing that is shown: the one that fits, then your zoom and drag
  apply() {
    const e = this.eye;
    if (!e) return;
    const u = this.user,
      w = e.w / u.k,
      h = e.h / u.k,
      x = e.x + e.w / 2 + u.x - w / 2,
      y = e.y + e.h / 2 + u.y - h / 2;
    this.vb = { x, y, w, h };
    this.svg.setAttribute('viewBox', [x, y, w, h].map(n => n.toFixed(1)).join(' '));
    this.kit.querySelector('.fit').disabled = u.k === 1 && !u.x && !u.y;
  }
  // boxes become bars and bars become boxes, in the row of the main array
  reshape(p) {
    if (!this.can || this.mode === this.native) return p;
    const row = i => Math.abs(i.z) < 0.01 && /^-?\d+$/.test(i.text || '');
    return {
      ...p,
      items: p.items.map(i =>
        this.mode === 'bars' && i.kind === 'value' && row(i)
          ? { ...i, kind: 'bar', size: +i.text }
          : this.mode === 'boxes' && i.kind === 'bar'
            ? { ...i, kind: 'value', size: 0 }
            : i,
      ),
    };
  }

  // secs: how long things take to their new place
  show(p, secs = 0.4) {
    if (still.matches) secs = 0;
    p = this.reshape(p);
    for (const i of p.items) if (i.kind === 'bar') this.most = Math.max(this.most, i.size || 1);
    const things = new Map(),
      at = new Map();
    // below the end of a tree is room for a small text, next to it often not
    const upper = new Set(p.links.map(l => (l.az < l.bz ? [l.ax, l.az] : [l.bx, l.bz]).map(v => v.toFixed(2)).join()));
    // the small word next to a node goes under it when the next node in the row leaves no room
    const nodes = p.items.filter(i => i.kind === 'node');
    for (const i of nodes)
      i.cramped =
        !!i.sub &&
        nodes.some(
          o => o !== i && Math.abs(o.z - i.z) < 0.05 && o.x > i.x && (o.x - i.x) * U < 42 + i.sub.length * 8 + 13,
        );
    for (const i of p.items) {
      i.leaf = i.kind === 'node' && i.sub && !upper.has([i.x, i.z].map(v => v.toFixed(2)).join());
      const id = i.id,
        x = i.x * U,
        y = i.z * U,
        key = [i.kind, i.text, i.sub, i.look, i.size, i.leaf, i.cramped, this.most].join('|');
      let t = this.things.get(id);
      if (!t || t.kind !== i.kind) {
        if (t) t.g.remove();
        t = { g: svg('g'), x, y, o: 0, kind: i.kind, id };
        // what moves is drawn over what stays
        if (['cell', 'slot', 'peg', 'small'].includes(i.kind)) this.items.prepend(t.g);
        else this.items.append(t.g);
      }
      if (t.key !== key) {
        t.key = key;
        t.g.setAttribute('class', `${i.kind} ${i.look || ''}`);
        t.g.textContent = '';
        (DRAW[i.kind] || DRAW.cell)(i, t.g, this);
      }
      t.to = { x, y, o: i.look === 'off' ? 0.42 : 1 };
      t.half = i.kind === 'disk' ? [22 + (i.size || 1) * 12, 13] : SIZE[i.kind] || SIZE.cell;
      t.low = i.cramped ? 36 : i.sub && (i.leaf || ['cell', 'box', 'box2', 'peg'].includes(i.kind)) ? 20 : 0;
      t.high = i.kind === 'bar' ? 177 : i.kind === 'peg' ? (i.size || 4) * 28 + 22 : 0;
      t.wide = i.kind === 'name' ? i.text.length * 9.6 : i.kind === 'slot' ? 18 : 0;
      t.after = i.kind === 'node' && i.sub && !i.leaf && !i.cramped ? i.sub.length * 8 + 13 : 0;
      t.flip = false;
      things.set(id, t);
      const spot = `${x.toFixed(0)},${y.toFixed(0)}`;
      if (!at.has(spot) || i.kind === 'cell' || i.kind === 'slot') at.set(spot, t);
    }
    const links = new Map(),
      near = (x, z) => at.get(`${(x * U).toFixed(0)},${(z * U).toFixed(0)}`);
    for (const l of p.links) {
      const a = near(l.ax, l.az),
        b = near(l.bx, l.bz);
      if (!a || !b) continue;
      let q = this.links.get(l.id);
      if (!q) {
        q = { path: svg('path'), o: 0 };
        this.lines.append(q.path);
      }
      Object.assign(q, { a, b, l, to: { o: l.look === 'off' ? 0.75 : 1 } });
      q.path.setAttribute('class', l.look || '');
      if (l.arrow) q.path.setAttribute('marker-end', `url(#arrow-${l.look || ''})`);
      else q.path.removeAttribute('marker-end');
      if ((l.text || '') !== (q.text || '')) {
        q.text = l.text;
        q.tag?.remove();
        q.tag = null;
        if (l.text) {
          const long = l.text.length > 4;
          q.tag = svg('g', { class: 'weight' + (long ? ' long' : '') }, [
            long ? '' : box(l.text.length * 9 + 10, 21, 10),
            write(l.text, 0, 0, '', long ? 14 : 15),
          ]);
          this.tags.prepend(q.tag);
        }
      }
      if (q.tag) q.tag.setAttribute('class', `weight${l.text.length > 4 ? ' long' : ''} ${l.look || ''}`);
      if (a.kind === 'box' && b.to.x < a.to.x - 5 && Math.abs(a.to.y - b.to.y) < 5 && a.to.x - b.to.x < 130)
        a.flip = true;
      links.set(l.id, q);
    }
    for (const [id, q] of this.links)
      if (!links.has(id)) {
        q.path.remove();
        q.tag?.remove();
      }
    this.links = links;
    this.places(p, things, at, links);
    for (const [id, t] of this.things) if (!things.has(id)) this.leave(t.g, t.o);
    this.things = things;
    this.measure(things);
    this.start(secs);
  }
  leave(g, o) {
    if (!o || still.matches) return g.remove();
    g.animate([{ opacity: o }, { opacity: 0 }], { duration: 220, fill: 'forwards' }).onfinish = () => g.remove();
  }

  // the names of variables: next to their thing, where nothing else is
  places(p, things, at, links) {
    const full = [...things.values()].map(t => [
        t.to.x - t.half[0] - t.wide,
        t.to.y - t.half[1] - (t.kind === 'bar' ? t.high : 0),
        t.to.x + t.half[0] + t.after,
        t.to.y + t.half[1] + t.low,
      ]),
      lines = [];
    for (const q of links.values()) {
      if (q.l.id === 'wrap') continue;
      for (let k = 1; k < 12; k++)
        lines.push([q.a.to.x + ((q.b.to.x - q.a.to.x) * k) / 12, q.a.to.y + ((q.b.to.y - q.a.to.y) * k) / 12]);
    }
    const cost = r => {
      let c = 0;
      for (const f of full) {
        const w = Math.min(r[2], f[2]) - Math.max(r[0], f[0]),
          h = Math.min(r[3], f[3]) - Math.max(r[1], f[1]);
        if (w > 1 && h > 1) c += 40 + w * h;
      }
      for (const [x, y] of lines) if (x > r[0] && x < r[2] && y > r[1] && y < r[3]) c += 9;
      return c;
    };
    for (const s of p.signs) {
      const x = s.x * U,
        y = s.z * U,
        a = at.get(`${x.toFixed(0)},${y.toFixed(0)}`),
        half = a ? a.half : [26, 26],
        w = s.text.length * 9.2 + 16,
        h = 24,
        up = [x, y - half[1] - 9 - h / 2 - (a?.kind === 'bar' ? a.high : 0), 'down'],
        down = [x, y + half[1] + (a?.low || 0) + 9 + h / 2, 'up'],
        right = [x + half[0] + (a?.after || 0) + 9 + w / 2, y, 'left'],
        left = [x - half[0] - (a?.kind === 'slot' ? 22 : 0) - 9 - w / 2, y, 'right'],
        corner = (dx, dy) => [x + dx * (half[0] * 0.8 + w / 2 + 3), y + dy * (half[1] + h / 2 + 3), ''],
        round = a?.kind === 'node',
        list =
          a?.kind === 'slot'
            ? [right, left]
            : round
              ? [left, right, corner(-1, -1), corner(1, -1), up, down, corner(-1, 1), corner(1, 1)]
              : [down, up];
      for (let k = 1; k < 5; k++) list.push([down[0], down[1] + k * (h + 3), k ? 'more' : 'up']);
      if (a?.kind === 'slot') for (let k = 1; k < 4; k++) list.splice(k, 0, [right[0] + k * (w + 6), y, 'more']);
      let best = null,
        least = Infinity;
      list.forEach(([cx, cy, d], k) => {
        const r = [cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2],
          c = cost(r) + k * 0.6;
        if (c < least) {
          least = c;
          best = [cx, cy, d, r];
        }
      });
      const id = 'sign ' + s.id,
        key = s.text + best[2];
      let t = this.things.get(id);
      if (!t) {
        t = { g: svg('g'), x: best[0], y: best[1], o: 0, id, kind: 'sign' };
        this.tags.append(t.g);
      }
      if (t.key !== key) {
        t.key = key;
        t.g.setAttribute('class', 'pin');
        const tri = {
          up: `M-6 -11L0 -19L6 -11z`,
          down: `M-6 11L0 19L6 11z`,
          left: `M${2 - w / 2} -6L${-w / 2 - 7} 0L${2 - w / 2} 6z`,
          right: `M${w / 2 - 2} -6L${w / 2 + 7} 0L${w / 2 - 2} 6z`,
        }[best[2]];
        t.g.replaceChildren(box(w, h, 6), write(s.text, 0, 0, 't', 15.5));
        if (tri) t.g.append(svg('path', { d: tri }));
      }
      t.to = { x: best[0], y: best[1], o: 1 };
      t.half = [w / 2, h / 2];
      t.low = t.high = t.wide = t.after = 0;
      things.set(id, t);
      full.push(best[3]);
    }
  }

  // how much room the drawing needs; it only grows, so that the picture stays calm
  measure(things) {
    let r = this.room && [...this.room];
    for (const t of things.values()) {
      const q = [
        t.to.x - t.half[0] - t.wide,
        t.to.y - t.half[1] - t.high,
        t.to.x + t.half[0] + t.after,
        t.to.y + t.half[1] + t.low,
      ];
      r = r ? [Math.min(r[0], q[0]), Math.min(r[1], q[1]), Math.max(r[2], q[2]), Math.max(r[3], q[3])] : q;
    }
    for (const q of this.links.values()) if (this.over(q)) r[1] = Math.min(r[1], q.a.to.y - 26 - this.over(q) - 22);
    this.room = r || [-100, -50, 100, 50];
  }
  over(q) {
    const d = Math.abs(q.a.to.x - q.b.to.x);
    return Math.abs(q.a.to.y - q.b.to.y) < 5 && d > 150 && q.l.bend ? 34 + Math.min(40, d * 0.07) : 0;
  }
  view() {
    const w = this.root.clientWidth || 600,
      h = Math.max(80, (this.root.clientHeight || 400) - 46),
      r = this.room || [-100, -50, 100, 50],
      rw = r[2] - r[0] + 36,
      rh = r[3] - r[1] + 30,
      pad = 50, // the zoom buttons at the bottom
      scale = Math.min(w / rw, (h - pad) / rh, document.body.classList.contains('class') ? 1.9 : 1.35);
    return {
      x: (r[0] + r[2]) / 2 - w / scale / 2,
      y: (r[1] + r[3]) / 2 - (h - pad) / scale / 2,
      w: w / scale,
      h: h / scale,
    };
  }

  /* ---------- moving ---------- */
  start(secs) {
    for (const t of this.things.values()) t.from = { x: t.x, y: t.y, o: t.o };
    for (const q of this.links.values()) q.from = { o: q.o };
    this.eye0 = this.eye || this.view();
    this.began = performance.now();
    this.secs = secs;
    cancelAnimationFrame(this.next);
    this.frame(secs ? 0 : 1);
  }
  frame(t) {
    if (!this.things.size) return;
    const k = this.secs && t !== 1 ? Math.min(1, (performance.now() - this.began) / 1000 / this.secs) : 1,
      e = 1 - (1 - k) ** 3,
      mix = (a, b) => a + (b - a) * e;
    for (const t of this.things.values()) {
      const f = t.from || t.to;
      t.x = mix(f.x, t.to.x);
      t.y = mix(f.y, t.to.y);
      t.o = mix(f.o, t.to.o);
      t.g.setAttribute('transform', `translate(${t.x.toFixed(1)} ${t.y.toFixed(1)})${t.flip ? ' scale(-1 1)' : ''}`);
      t.g.style.opacity = t.o;
      if (t.flip !== t.was) {
        t.was = t.flip;
        for (const w of t.g.querySelectorAll('text')) w.style.transform = t.flip ? 'scale(-1, 1)' : '';
      }
    }
    for (const q of this.links.values()) {
      q.o = mix(q.from?.o ?? 1, q.to.o);
      this.line(q);
    }
    const to = this.view(),
      f = this.eye0 || to;
    this.eye = { x: mix(f.x, to.x), y: mix(f.y, to.y), w: mix(f.w, to.w), h: mix(f.h, to.h) };
    this.apply();
    if (k < 1) this.next = requestAnimationFrame(() => this.frame(0));
  }
  // an arrow from the edge of one thing to the edge of the other
  line(q) {
    const { a, b, l } = q,
      dx = b.x - a.x,
      dy = b.y - a.y,
      d = Math.hypot(dx, dy) || 1,
      edge = (t, sx, sy, gap) => {
        const [hw, hh] = t.half;
        if (t.kind === 'node') return [t.x + (sx * (hw + gap)) / d, t.y + (sy * (hh + gap)) / d];
        const k = Math.min(hw / Math.abs(sx || 1e-6), hh / Math.abs(sy || 1e-6)) + gap / d;
        return [t.x + sx * k, t.y + sy * k];
      },
      high = this.over(q);
    let s, e, path, mid;
    if (high) {
      // over the others, for example from the last node back to the first
      const top = t => t.y - t.half[1] - 2;
      s = [a.x, top(a)];
      e = [b.x, top(b)];
      const y = Math.min(s[1], e[1]) - high * 1.3;
      path = `M${s}C${a.x} ${y} ${b.x} ${y} ${e}`;
      mid = [(a.x + b.x) / 2, Math.min(s[1], e[1]) - high - 10];
    } else {
      s = edge(a, dx, dy, 1);
      e = edge(b, -dx, -dy, 3);
      if (a.kind === 'box2' && b.kind === 'box2' && Math.abs(dy) < 5) {
        const on = dx > 0;
        s = [a.x + (on ? 38 : -38), a.y + (on ? -8 : 8)];
        e = [b.x + (on ? -53 : 53), b.y + (on ? -8 : 8)];
      } else if (a.kind === 'box2') s = [a.x + (dx >= 0 ? 38 : -38), a.y + (dx >= 0 ? -8 : 8)];
      else if (a.kind === 'box') s = [a.x + (a.flip ? -27 : 27), a.y];
      else if (a.kind === 'slot') s = [a.x, a.y];
      if (b.kind === 'null') e = [b.x - Math.sign(dx) * 25, b.y];
      path = `M${s[0].toFixed(1)} ${s[1].toFixed(1)}L${e[0].toFixed(1)} ${e[1].toFixed(1)}`;
      const t = q.l.text ? 0.5 : 0.5;
      mid = [s[0] + (e[0] - s[0]) * t, s[1] + (e[1] - s[1]) * t];
    }
    q.path.setAttribute('d', path);
    q.path.style.opacity = q.o;
    if (q.tag) {
      q.tag.setAttribute('transform', `translate(${mid[0].toFixed(1)} ${mid[1].toFixed(1)})`);
      q.tag.style.opacity = q.o;
    }
  }

  // the values of the plain variables, above the drawing
  values(step) {
    const frame = step.frames?.[0],
      plain = v => !/[*&[]/.test(v.type) && v.value !== '' && !/^(\{|\[)/.test(v.value) && v.value.length < 14,
      all = [...(frame ? frame.vars.filter(plain).reverse() : []), ...step.globals.filter(plain)],
      list = all.filter(v => all.length < 6 || !/^[A-Z_]+$/.test(v.name)); // the fixed ones go first when there are many
    this.vars.replaceChildren(...list.map(v => el('span', v.look || '', [el('i', '', `${v.name} =`), ` ${v.value}`])));
    while (this.vars.scrollWidth > this.vars.clientWidth + 1 && this.vars.childElementCount > 1)
      this.vars.lastChild.remove();
  }
  // where a thing is on the screen
  where(id) {
    const t = this.things.get(id);
    if (!t) return null;
    const r = t.g.getBoundingClientRect();
    return {
      x: r.left + r.width / 2,
      y: r.top + r.height / 2,
      w: r.width,
      h: r.height,
      text: t.g.querySelector('.t')?.textContent || '',
    };
  }
}
