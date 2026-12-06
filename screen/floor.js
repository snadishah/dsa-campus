// Inside a place. The engine (engine/picture) says which things stand where; this file shows them.
// A thing with the same id walks to its new place, a new thing appears, a missing thing goes away.
import * as THREE from 'three';
import { Kit, MAT } from './kit.js';
import { daylight } from './stage.js';
import { el } from './dom.js';
import { KIND, LOOK, RING, PLACE, model } from './props.js';

const ease = t => (t < 0.5 ? 2 * t * t : 1 - (-2 * t + 2) ** 2 / 2),
  mix = (a, b, t) => a + (b - a) * t;
const still = matchMedia('(prefers-reduced-motion: reduce)');
// how much of a box (middle x, y and size w, h on the screen) lies on the boxes of a list
const cover = (p, w, h, list) =>
  list.reduce(
    (s, r) =>
      s +
      Math.max(0, Math.min(p.x + w / 2, r.x + r.w / 2) - Math.max(p.x - w / 2, r.x - r.w / 2)) *
        Math.max(0, Math.min(p.y + h / 2, r.y + r.h / 2) - Math.max(p.y - h / 2, r.y - r.h / 2)),
    0,
  );
// how much room each kind needs on the floor: half width, half depth, height
const ROOM = {
  counter: [1.7, 1.7, 1.8],
  table: [1.5, 1.4, 0.9],
  pole: [2, 1.9, 3],
  lane: [1, 0.8, 1.4],
  person: [0.6, 0.6, 1.4],
  grad: [0.6, 0.6, 1.8],
  plate: [0.9, 0.9, 0.3],
  stop: [0.9, 0.7, 1.5],
  house: [0.9, 0.7, 1.5],
  post: [0.8, 0.7, 1.6],
  course: [1.3, 0.6, 0.2],
  patient: [0.7, 0.9, 1.2],
  car: [0.7, 1, 1],
  bay: [0.8, 1.3, 0.1],
  room: [0.7, 1, 1.7],
  desk: [0.7, 1, 0.9],
  book: [0.6, 0.6, 1.3],
  disk: [2, 1, 0.4],
  pointer: [2, 0.5, 0.3],
};
const VIEW = {
  stack: [0, 15],
  plates: [0, 17],
  hanoi: [0, 20],
  sorting: [0, 33],
  sorting2: [0, 33],
  search2: [0, 40],
  tricks: [0, 36],
  deque: [0, 40],
  infix: [0, 15],
  postfix: [0, 15],
  ground: [0, 30],
  queue: [0, 40],
  array: [0, 36],
  search: [0, 40],
  exam: [0, 50],
  squares: [0, 62],
  gamesquares: [0, 62],
};
const ROADS = {
  '': '#5b6f88',
  now: '#ffb400',
  set: '#ff8420',
  done: '#2f9e64',
  bad: '#d0392b',
  off: '#aab5c1',
  ghost: '#8fa0b3',
};
const paint = {},
  road = look =>
    (paint[look] ||= new THREE.MeshBasicMaterial({
      color: ROADS[look] || ROADS[''],
      side: THREE.DoubleSide,
      transparent: true,
      opacity: look === 'ghost' ? 0.45 : 1,
      toneMapped: false,
    }));
const DISC = new THREE.CircleGeometry(0.62, 40).rotateX(-Math.PI / 2),
  SQUARE = new THREE.PlaneGeometry(1, 1).rotateX(-Math.PI / 2),
  HIT = new THREE.BoxGeometry(1, 1, 1),
  NOTHING = new THREE.MeshBasicMaterial({ visible: false });
const UNDER = {
  car: [1.16, 1.86],
  patient: [1.2, 1.62],
  bay: [1.36, 2],
  room: [1.18, 1.3],
  house: [1.5, 1.2],
  desk: [1.3, 1.1],
  lane: [1.7, 1.2],
  course: [2.7, 1.22],
};

// the sign on the wall: [text, height of its middle, width, height, in front of the wall, colour, ink]
function nameBoard(text, y, w, h, z, color = '#0a3d7c', ink = '#ffffff') {
  const c = document.createElement('canvas'),
    k = 160;
  c.width = w * k;
  c.height = h * k;
  const g = c.getContext('2d');
  g.fillStyle = color;
  g.fillRect(0, 0, c.width, c.height);
  g.fillStyle = ink;
  let size = h * k * 0.62;
  g.font = `800 ${size}px Atkinson`;
  const wide = g.measureText(text).width;
  if (wide > c.width * 0.9) {
    size *= (c.width * 0.9) / wide;
    g.font = `800 ${size}px Atkinson`;
  }
  g.textAlign = 'center';
  g.textBaseline = 'middle';
  g.fillText(text, c.width / 2, c.height * 0.54);
  const t = new THREE.CanvasTexture(c);
  t.colorSpace = THREE.SRGBColorSpace;
  t.anisotropy = 8;
  const face = new THREE.MeshStandardMaterial({ map: t, roughness: 0.8, envMapIntensity: 0.6 }),
    m = new THREE.Mesh(
      new THREE.BoxGeometry(w, h, 0.06),
      [4, 4, 4, 4, 0, 4].map(i => (i ? new THREE.MeshStandardMaterial({ color }) : face)),
    );
  m.position.set(0, y, z + 0.03);
  return m;
}

export class FloorView {
  constructor(app, place, scene3d = place) {
    this.app = app;
    this.place = place;
    this.look3d = scene3d;
    this.scene = new THREE.Scene();
    this.picks = [];
    this.things = new Map();
    this.links = new Map();
    this.signs = new Map();
    this.from = 1.1;
    this.tall = 1;
    this.light = daylight(this.scene, app.stage.renderer, 14, [0, 0, 0], 2048);
    this.min = null;
  }

  /* ---------- the floor and what stands round it ---------- */
  floor(w, d, z) {
    if (this.base) this.scene.remove(this.base);
    const P = PLACE[this.place],
      k = new Kit(),
      g = (this.base = new THREE.Group());
    const s = new THREE.Shape(),
      r = 0.5,
      x = w / 2 - r,
      y = d / 2 - r;
    s.absarc(x, y, r, 0, Math.PI / 2)
      .absarc(-x, y, r, Math.PI / 2, Math.PI)
      .absarc(-x, -y, r, Math.PI, Math.PI * 1.5)
      .absarc(x, -y, r, Math.PI * 1.5, Math.PI * 2);
    const top = new THREE.Mesh(
      new THREE.ExtrudeGeometry(s, { depth: 0.5, bevelEnabled: false, curveSegments: 10 }).rotateX(-Math.PI / 2),
      [
        new THREE.MeshStandardMaterial({ color: P.floor, roughness: 0.95, envMapIntensity: 0.5 }),
        new THREE.MeshStandardMaterial({ color: '#b79f80', roughness: 1, envMapIntensity: 0.5 }),
      ],
    );
    top.position.set(0, -0.5, z);
    top.receiveShadow = true;
    g.add(top);
    const under = new THREE.Mesh(new THREE.PlaneGeometry(200, 200), new THREE.ShadowMaterial({ opacity: 0.14 }));
    under.rotation.x = -Math.PI / 2;
    under.position.y = -0.5;
    under.receiveShadow = true;
    g.add(under);
    P.back(k, w - 0.6);
    const b = k.build();
    b.position.z = z - d / 2 + 0.45;
    g.add(b);
    if (P.board) {
      const n = nameBoard(...P.board);
      n.position.z += b.position.z;
      g.add(n);
    }
    this.scene.add(g);
    const c = this.light.shadow.camera,
      q = Math.max(w, d) / 2 + 3;
    c.left = c.bottom = -q;
    c.right = c.top = q;
    c.far = 90;
    c.near = 1;
    c.updateProjectionMatrix();
    this.light.position.set(-0.6 * 30, 1.1 * 30, z + 0.5 * 30);
    this.light.target.position.set(0, 0, z);
  }
  // everything must fit on the floor; the floor only ever grows, so that the picture stays calm
  measure(p) {
    const P = PLACE[this.place],
      narrow = P.narrow || 13;
    let least = this.place === 'c1' ? 3.1 : 1.2,
      x = narrow / 2 - 1.5,
      z0 = 1e9,
      z1 = -1e9,
      y = least;
    for (const i of p.items) {
      const r = ROOM[i.kind] || [0.65, 0.65, 0.6];
      x = Math.max(x, Math.abs(i.x) + r[0]);
      z0 = Math.min(z0, i.z - r[1]);
      z1 = Math.max(z1, i.z + r[1]);
      y = Math.max(y, i.y + r[2] * (i.kind === 'grad' ? 1 : 1));
      if (i.kind === 'lane') z1 = Math.max(z1, i.z + 6.6);
      if (i.kind === 'paper') y = Math.max(y, 1);
    }
    if (!p.items.length) {
      z0 = -2;
      z1 = 2;
    }
    for (const s of p.signs) {
      x = Math.max(x, Math.abs(s.x) + 0.6);
      z1 = Math.max(z1, s.z + 0.6 + s.slot * 0.5);
      z0 = Math.min(z0, s.z - 0.3);
    }
    const m = this.min,
      want = {
        x: Math.max(m?.x || 0, x),
        z0: Math.min(m?.z0 ?? 1e9, z0),
        z1: Math.max(m?.z1 ?? -1e9, z1),
        y: Math.max(m?.y || 0, y),
      };
    const same = m && want.x === m.x && want.z0 === m.z0 && want.z1 === m.z1 && want.y === m.y;
    if (same) return;
    this.min = want;
    const w = Math.max(narrow, want.x * 2 + 2),
      a = want.z0 - 2.6,
      b = want.z1 + 0.8,
      old = this.slab;
    this.slab = { w, d: Math.max(6, b - a), z: (a + b) / 2 };
    if (!old || old.w !== this.slab.w || old.d !== this.slab.d || old.z !== this.slab.z)
      this.floor(this.slab.w, this.slab.d, this.slab.z);
    if (this.stage?.view === this) this.stage.look(this.pose(this.stage), 0.7);
  }
  forget() {
    this.min = null;
    this.slab = null;
    this.tall = 1;
  } // another lesson: start with a new floor

  pose(stage) {
    const V = (x, y, z) => new THREE.Vector3(x, y, z),
      s = this.slab || { w: 13, d: 7, z: 0 },
      m = this.min || { y: 1.2 },
      x = s.w / 2,
      a = s.z - s.d / 2,
      b = s.z + s.d / 2,
      [az, up] = VIEW[this.angle] || [0, 47],
      top = PLACE[this.place].tall || 1.4;
    return stage.fit(
      [V(-x, 0, b), V(x, 0, b), V(-x, top, a + 0.5), V(x, top, a + 0.5), V(0, m.y + 0.35, (a + b) / 2)],
      az,
      up,
      0.98,
    );
  }
  // where a thing is on the screen when the camera has arrived
  spot(id) {
    const t = this.things.get(id),
      S = this.stage;
    if (!t || !S) return null;
    const was = S.at,
      shown = S.shown;
    S.at = { ...this.pose(S) };
    S.shown = { ...S.inset };
    S.aim();
    const p = S.at,
      c = S.dir(p.az, p.el).multiplyScalar(p.dist);
    S.cam.position.set(c.x + p.x, c.y + p.y, c.z + p.z);
    S.cam.lookAt(p.x, p.y, p.z);
    S.cam.updateMatrixWorld();
    const q = S.project(t.g.position.x, t.g.position.y + 0.5, t.g.position.z);
    S.at = was;
    S.shown = shown;
    S.aim();
    return q;
  }
  enter(stage) {
    this.stage = stage;
    for (const l of [this.things, this.links, this.signs])
      for (const t of l.values()) {
        if (t.tag) stage.tags.append(t.tag);
        if (t.num) stage.tags.append(t.num);
      }
  }

  /* ---------- a new picture ---------- */
  show(p, secs = 0.5) {
    if (still.matches) secs = 0.01;
    for (const i of p.items) if (i.kind === 'grad') this.tall = Math.max(this.tall, i.size || 1);
    this.measure(p);
    const now = new Set(),
      first = !this.things.size;
    for (const i of p.items) {
      now.add(i.id);
      const t = this.things.get(i.id);
      if (t && t.i.kind === i.kind && !t.gone) this.change(t, i, secs);
      else {
        if (t) this.drop(t, this.things, i.id);
        this.things.set(i.id, this.make(i, first ? 0 : secs));
      }
    }
    for (const [id, t] of this.things)
      if (!now.has(id) && !t.gone) {
        t.gone = true;
        t.t = 0;
        t.secs = secs;
      }
    const lines = new Set();
    for (const l of p.links) {
      lines.add(l.id);
      let q = this.links.get(l.id);
      if (!q) {
        q = {
          l,
          now: [l.ax, l.az, l.bx, l.bz],
          from: [l.ax, l.az, l.bx, l.bz],
          to: [l.ax, l.az, l.bx, l.bz],
          t: 1,
          secs,
          mesh: new THREE.Mesh(new THREE.BufferGeometry(), road(l.look)),
          grow: first ? 1 : 0,
        };
        q.mesh.renderOrder = 1;
        this.scene.add(q.mesh);
        this.links.set(l.id, q);
        q.fresh = true;
      } else {
        const to = [l.ax, l.az, l.bx, l.bz];
        if (to.some((v, k) => Math.abs(v - q.to[k]) > 0.001)) {
          q.from = [...q.now];
          q.to = to;
          q.t = 0;
          q.secs = secs;
        }
        if (l.bend !== q.l.bend || l.arrow !== q.l.arrow) q.fresh = true;
        q.l = l;
      }
      q.mesh.material = road(l.look || '');
      q.mesh.position.y = l.look ? 0.05 : 0.035;
      this.weight(q);
    }
    for (const [id, q] of this.links)
      if (!lines.has(id)) {
        this.scene.remove(q.mesh);
        q.mesh.geometry.dispose();
        q.tag?.remove();
        this.unpick(q);
        this.links.delete(id);
      }
    const names = new Set();
    for (const s of p.signs) {
      names.add(s.id);
      let q = this.signs.get(s.id);
      if (!q) {
        q = { x: s.x, z: s.z, tag: el('div', 'var', s.text) };
        this.signs.set(s.id, q);
        this.stage?.tags.append(q.tag);
      }
      if (q.tag.textContent !== s.text) q.tag.textContent = s.text;
      q.s = s;
      q.tag.classList.toggle('under', s.slot > 0);
    }
    for (const [id, q] of this.signs)
      if (!names.has(id)) {
        q.tag.remove();
        this.signs.delete(id);
      }
  }

  make(i, secs) {
    const d = KIND[i.kind] || KIND.card,
      g = new THREE.Group(),
      body = model(i);
    g.add(body);
    const t = {
      i,
      d,
      g,
      body,
      pos: [i.x, i.y, i.z],
      from: [i.x, i.y, i.z],
      to: [i.x, i.y, i.z],
      t: 1,
      secs: secs || 0.3,
      born: secs ? 0 : 1,
      tag: null,
      num: null,
    };
    if (i.kind === 'grad') {
      body.scale.set(1, this.height(i), 1);
      t.k = this.height(i);
    }
    g.position.set(i.x, i.y, i.z);
    this.scene.add(g);
    this.dress(t);
    return t;
  }
  height(i) {
    return 0.62 + (0.8 * (i.size || 1)) / this.tall;
  }
  change(t, i, secs) {
    const to = [i.x, i.y, i.z];
    if (to.some((v, k) => Math.abs(v - t.to[k]) > 0.001)) {
      t.from = [...t.pos];
      t.to = to;
      t.t = 0;
      t.secs = secs;
    }
    t.i = i;
    this.dress(t);
  }
  // colour, number and clicks of one thing
  dress(t) {
    const { i, d } = t,
      look = i.look || '',
      flat = d.flat != null,
      key = [i.text, i.sub, look, i.act, t.d.arrow].join('|');
    if (key === t.key) return;
    t.key = key;
    if (t.body.card) t.body.card.material = LOOK[look] || LOOK[''];
    if (!flat) {
      const on = RING[look] && !d.side;
      if (on) {
        if (!t.ring) {
          const u = UNDER[i.kind];
          t.ring = new THREE.Mesh(u ? SQUARE : DISC, RING[look]);
          if (u) t.ring.scale.set(u[0], 1, u[1]);
          t.ring.position.y = i.kind === 'spot' || i.kind === 'room' || i.kind === 'bay' ? 0.062 : 0.07;
          t.g.add(t.ring);
        }
        t.ring.material = RING[look];
      }
      if (t.ring) t.ring.visible = !!on;
    }
    const words = i.text || (d.number == null && d.board == null && i.sub),
      up = d.number != null || d.board != null;
    if (words) {
      const c = `v k-${i.kind}${flat ? ' flat' : d.arrow ? '' : ' chip'}${look ? ' ' + look : ''}`;
      if (!t.tag) {
        t.tag = el('div');
        this.stage?.tags.append(t.tag);
      }
      t.tag.className = d.arrow ? 'var under' : c;
      t.tag.textContent = '';
      if (i.text) t.tag.append(el('b', '', i.text));
      if (i.sub && !up) t.tag.append(el('small', '', i.sub));
      t.w = 0;
    } else if (t.tag) {
      t.tag.remove();
      t.tag = null;
    }
    if (up && i.sub) {
      if (!t.num) {
        t.num = el('div', 'v num' + (d.board || d.light ? ' light' : ''));
        this.stage?.tags.append(t.num);
      }
      t.num.textContent = i.sub;
      t.n = 0;
    } else if (t.num) {
      t.num.remove();
      t.num = null;
    }
    this.unpick(t);
    if (i.act != null && i.act >= 0) {
      const r = ROOM[i.kind] || [0.6, 0.55, 0.4];
      t.box = new THREE.Mesh(HIT, NOTHING);
      t.box.scale.set(r[0] * 1.9, r[2], r[1] * 1.9);
      t.box.position.y = r[2] / 2 + (d.lift || 0);
      t.box.userData = { click: () => this.app.act(i.act), thing: t };
      t.g.add(t.box);
      this.picks.push(t.box);
    }
    if (t.tag && i.act >= 0 && i.act != null) {
      t.tag.classList.add('click');
      t.tag.onclick = () => this.app.act(i.act);
    }
  }
  unpick(t) {
    if (!t.box) return;
    this.picks.splice(this.picks.indexOf(t.box), 1);
    t.box.removeFromParent();
    t.box = null;
  }
  drop(t, map, id) {
    this.scene.remove(t.g);
    t.tag?.remove();
    t.num?.remove();
    this.unpick(t);
    if (map.get(id) === t) map.delete(id);
  }
  weight(q) {
    const l = q.l;
    if (l.text) {
      const c = 'v weight' + (l.look && l.look !== 'ghost' ? ' ' + l.look : '');
      if (!q.tag) {
        q.tag = el('div');
        this.stage?.tags.append(q.tag);
        q.w = 0;
      }
      q.tag.className = c;
      if (q.tag.textContent !== l.text) {
        q.tag.textContent = l.text;
        q.w = 0;
      }
    } else if (q.tag) {
      q.tag.remove();
      q.tag = null;
    }
    if (l.act != null && l.act >= 0) {
      if (!q.box) {
        const L = Math.hypot(l.bx - l.ax, l.bz - l.az);
        q.box = new THREE.Mesh(HIT, NOTHING);
        q.box.scale.set(Math.max(0.5, L - 1.4), 0.3, 0.6);
        q.box.position.set((l.ax + l.bx) / 2, 0.1, (l.az + l.bz) / 2);
        q.box.rotation.y = -Math.atan2(l.bz - l.az, l.bx - l.ax);
        q.box.userData = { link: q };
        this.scene.add(q.box);
        this.picks.push(q.box);
      }
      q.box.userData.click = () => this.app.act(l.act);
      q.tag?.classList.add('click');
      if (q.tag) q.tag.onclick = () => this.app.act(l.act);
    }
  }

  /* ---------- a ribbon on the floor, with a point where it ends ---------- */
  ribbon(q) {
    const [ax, az, bx, bz] = q.now,
      l = q.l,
      L = Math.hypot(bx - ax, bz - az) || 1,
      dx = (bx - ax) / L,
      dz = (bz - az) / L,
      w = l.look === 'ghost' ? 0.05 : l.arrow ? 0.055 : 0.07,
      bend = (l.bend || 0) * 1.1,
      n = bend ? 16 : 1,
      gap = Math.min(0.5, L * 0.22),
      end = l.arrow ? Math.min(0.66, L * 0.3) : 0,
      pts = [];
    for (let k = 0; k <= n; k++) {
      const s = mix(l.arrow ? gap : 0, (L - end) * q.grow, k / n),
        o = bend * Math.sin((Math.PI * s) / L);
      pts.push([ax + dx * s - dz * o, az + dz * s + dx * o]);
    }
    const p = [],
      quad = (a, b, w0, w1) => {
        const M = Math.hypot(b[0] - a[0], b[1] - a[1]) || 1,
          nx = -(b[1] - a[1]) / M,
          nz = (b[0] - a[0]) / M;
        p.push(
          a[0] + nx * w0,
          0,
          a[1] + nz * w0,
          b[0] + nx * w1,
          0,
          b[1] + nz * w1,
          b[0] - nx * w1,
          0,
          b[1] - nz * w1,
          a[0] + nx * w0,
          0,
          a[1] + nz * w0,
          b[0] - nx * w1,
          0,
          b[1] - nz * w1,
          a[0] - nx * w0,
          0,
          a[1] - nz * w0,
        );
      };
    const tip = pts[n],
      was = pts[n - 1],
      M = Math.hypot(tip[0] - was[0], tip[1] - was[1]) || 1,
      neck = l.arrow ? [tip[0] - ((tip[0] - was[0]) / M) * 0.3, tip[1] - ((tip[1] - was[1]) / M) * 0.3] : tip;
    for (let k = 0; k < n; k++) quad(pts[k], k === n - 1 ? neck : pts[k + 1], w, w);
    if (l.arrow) quad(neck, tip, 0.19, 0);
    q.mesh.geometry.dispose();
    q.mesh.geometry = new THREE.BufferGeometry();
    q.mesh.geometry.setAttribute('position', new THREE.Float32BufferAttribute(p, 3));
    q.mesh.geometry.computeBoundingSphere();
    q.mid = pts[n >> 1];
    if (n === 1) q.mid = [(ax + bx) / 2, (az + bz) / 2];
  }

  hover(h) {
    const t = h?.userData.thing || h?.userData.link || null;
    if (t === this.hot) return;
    this.hot?.tag?.classList.remove('hot');
    this.hot = t;
    t?.tag?.classList.add('hot');
  }

  /* ---------- every frame ---------- */
  path(t) {
    // where a thing is on its way
    const k = ease(t.t),
      [a, b, c] = t.from,
      [x, y, z] = t.to,
      far = Math.hypot(x - a, z - c);
    if (t.i.kind === 'plate' || t.i.kind === 'disk') {
      if (far > 0.1) {
        const top = Math.max(b, y, t.i.kind === 'disk' ? 3.2 : 0) + 0.5,
          q = t.t;
        return q < 0.3
          ? [a, mix(b, top, ease(q / 0.3)), c]
          : q < 0.7
            ? [mix(a, x, ease((q - 0.3) / 0.4)), top, mix(c, z, ease((q - 0.3) / 0.4))]
            : [x, mix(top, y, ease((q - 0.7) / 0.3)), z];
      }
      return [x, mix(b, y, k), z];
    }
    const side =
        far > 0.4 && Math.abs(z - c) < 0.2
          ? Math.sin(Math.PI * k) * Math.min(1, far * 0.4) * (x > a ? 0.85 : -0.85)
          : 0,
      hop = far > 0.4 && t.d.flat != null ? Math.sin(Math.PI * k) * 0.5 : 0;
    return [mix(a, x, k), mix(b, y, k) + hop, mix(c, z, k) + side];
  }
  update(dt, S) {
    const boxes = [],
      put = (e, q, w, h, dx, dy) => {
        e.style.transform = `translate(${(q.x - w / 2 + dx).toFixed(1)}px,${(q.y - h / 2 + dy).toFixed(1)}px)`;
      };
    for (const [id, t] of this.things) {
      if (t.gone) {
        t.born -= dt / Math.min(0.35, t.secs);
        if (t.born <= 0) {
          this.drop(t, this.things, id);
          continue;
        }
      } else if (t.born < 1) t.born = Math.min(1, t.born + dt / Math.min(0.35, t.secs));
      if (t.t < 1) {
        t.t = Math.min(1, t.t + dt / t.secs);
        t.pos = this.path(t);
      }
      const s = 0.2 + 0.8 * ease(Math.max(0, t.born));
      t.g.position.set(t.pos[0], t.pos[1] + (1 - s) * 0.6, t.pos[2]);
      t.g.scale.setScalar(s * (this.hot === t ? 1.05 : 1));
      if (t.ring) t.ring.position.y = t.ring.position.y;
      if (t.i.kind === 'grad') {
        t.k += (this.height(t.i) - t.k) * Math.min(1, dt * 8);
        t.body.scale.y = t.k;
      }
      if (t.tag) {
        if (!t.w) {
          t.w = t.tag.offsetWidth;
          t.h = t.tag.offsetHeight;
        }
        const d = t.d,
          [x, y, z] = t.pos;
        let q,
          dx = 0,
          dy = 0;
        if (d.flat != null) q = S.project(x, y + d.flat, z);
        else if (d.side) {
          const r = d.side === true ? 0.55 + (t.i.size || 1) * 0.26 : d.side;
          q = S.project(x + r, y + 0.2, z);
          dx = r < 0 ? -t.w / 2 : t.w / 2 + 6;
          if (d.side === true) {
            q = S.project(x, y + 0.2, z + r);
            dx = 0;
          }
        } else {
          q = S.project(x, y + (t.i.kind === 'grad' ? d.top * t.k : d.top), z);
          dy = -t.h / 2 + 2;
        }
        put(t.tag, q, t.w, t.h, dx, dy);
        boxes.push({ x: q.x + dx, y: q.y + dy, w: t.w, h: t.h, t });
        t.tag.style.opacity = t.born < 1 ? Math.max(0, t.born) : '';
      }
      if (t.num) {
        if (!t.n) {
          t.n = t.num.offsetWidth;
          t.m = t.num.offsetHeight;
        }
        const d = t.d;
        put(
          t.num,
          d.board ? S.project(t.pos[0], d.board, t.pos[2]) : S.project(t.pos[0], 0.03, t.pos[2] + d.number),
          t.n,
          t.m,
          0,
          d.board ? 0 : 4,
        );
      }
    }
    // names never cover each other: the one under the mouse wins, then the step that runs now,
    // then the ones drawn first; a name that has no room waits until you point at its thing
    const kept = [],
      rank = b => (b.t === this.hot ? 2 : b.t.i.look === 'now' ? 1 : 0);
    for (const b of [...boxes].sort((a, b) => rank(b) - rank(a))) {
      const hit = kept.some(
        r => Math.abs(b.x - r.x) < (b.w + r.w) / 2 - 1 && Math.abs(b.y - r.y) < (b.h + r.h) / 2 - 1,
      );
      b.t.tag.classList.toggle('hush', hit);
      if (!hit) kept.push(b);
    }
    const said = []; // numbers on the links do not cover each other either
    for (const q of this.links.values()) {
      const busy = q.t < 1 || q.grow < 1 || q.fresh;
      if (q.t < 1) {
        q.t = Math.min(1, q.t + dt / q.secs);
        const k = ease(q.t);
        q.now = q.to.map((v, j) => mix(q.from[j], v, k));
      }
      if (q.grow < 1) q.grow = Math.min(1, q.grow + dt / 0.35);
      if (busy) {
        q.fresh = false;
        this.ribbon(q);
      }
      if (q.tag) {
        if (!q.w) {
          q.w = q.tag.offsetWidth;
          q.h = q.tag.offsetHeight;
        }
        const [ax, az, bx, bz] = q.now,
          at = t => S.project(mix(ax, bx, t), 0.05, mix(az, bz, t)),
          over = p => cover(p, q.w + 4, q.h + 4, [...kept, ...said]); // not on a name or on another number
        let p = at(q.spot ?? 0.5),
          least = over(p);
        // somewhere else along the link, where it covers nothing or else the least
        if (least > 0)
          for (const t of [0.5, 0.42, 0.58, 0.35, 0.65, 0.28, 0.72, 0.21, 0.79, 0.15, 0.85]) {
            const n = at(t),
              o = over(n);
            if (o < least) {
              least = o;
              q.spot = t;
              p = n;
              if (!o) break;
            }
          }
        put(q.tag, p, q.w, q.h, 0, 0);
        said.push({ x: p.x, y: p.y, w: q.w, h: q.h });
      }
    }
    for (const q of this.signs.values()) {
      const k = Math.min(1, dt * 11);
      q.x += (q.s.x - q.x) * k;
      q.z += (q.s.z - q.z) * k;
      if (!q.w) {
        q.w = q.tag.offsetWidth;
        q.h = q.tag.offsetHeight;
      }
      // under the thing, or beside it when a name is in the way, or wherever it covers the least
      const under = S.project(q.x, 0.03, q.z),
        mid = S.project(q.x, 0.25, q.z - 0.95),
        around = [...kept, ...said],
        ways = [
          { x: under.x, y: under.y + 12 + q.s.slot * 28 },
          { x: mid.x + 34 + q.w / 2, y: mid.y },
          { x: mid.x - 34 - q.w / 2, y: mid.y },
          { x: under.x, y: under.y + 40 + q.s.slot * 28 },
          { x: under.x + 30 + q.w / 2, y: under.y + 14 },
          { x: under.x - 30 - q.w / 2, y: under.y + 14 },
          { x: under.x, y: under.y + 68 + q.s.slot * 28 },
        ],
        costs = ways.map(p => cover(p, q.w, q.h, around)),
        n = costs.indexOf(Math.min(...costs)),
        p = ways[n];
      q.tag.classList.toggle('under', n > 0 || q.s.slot > 0);
      put(q.tag, p, q.w, q.h, 0, 0);
      // a pointer has no room anywhere: the name it covers hides until you point at its thing
      const me = { x: p.x, y: p.y, w: q.w, h: q.h };
      if (costs[n] > 0) for (const b of kept) if (b.t && cover(b, b.w, b.h, [me]) > 0) b.t.tag.classList.add('hush');
      kept.push(me);
    }
  }
}
