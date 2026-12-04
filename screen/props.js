// The things that stand in the places: students, plates, cars, books ... Each kind is built once
// and then shared. "flat" things carry their number on top, the others carry it on a small card.
import * as THREE from 'three';
import { Kit, MAT } from './kit.js';

const M = (color, o = {}) => new THREE.MeshStandardMaterial({ color, roughness: 0.75, envMapIntensity: 0.5, ...o });
export const LOOK = {
  '': M('#ffffff'),
  now: M('#ffc93c'),
  set: M('#ff9d45'),
  done: M('#b7e4ca'),
  bad: M('#e2685b'),
  off: M('#dfe4ea'),
  aside: M('#dbe6f4'),
  dark: M('#c3cfdd'),
};
export const RING = Object.fromEntries(
  Object.entries({ now: '#ffb400', set: '#ff8420', done: '#2f9e64', bad: '#d0392b', aside: '#5c7796' }).map(
    ([k, c]) => [k, new THREE.MeshBasicMaterial({ color: c, transparent: true, opacity: 0.9, toneMapped: false })],
  ),
);
const SHIRTS = ['#3b78b8', '#c65b4b', '#4d9a74', '#d7963b', '#7b67b0', '#3d9aa5', '#b7577f', '#6d7f94'].map(c => M(c)),
  PAINT = ['#d9534a', '#3c79b8', '#f1f1ee', '#e0a63a', '#4f8f6c', '#59636f', '#a9c4d8'].map(c =>
    M(c, { roughness: 0.35, envMapIntensity: 0.9 }),
  ),
  COVERS = ['#2d62a3', '#a8453a', '#2f7d5a', '#b07a2b', '#6b54a0', '#2d7f8a'].map(c => M(c));
export const hash = s => {
  let h = 7;
  for (const c of String(s)) h = (h * 31 + c.charCodeAt(0)) >>> 0;
  return h;
};

const cache = new Map();
const once = (key, make) => {
  if (!cache.has(key)) {
    const k = new Kit();
    make(k);
    cache.set(key, k.build());
  }
  return cache.get(key).clone();
};
const rounded = (w, d, h, r) => {
  const s = new THREE.Shape(),
    x = w / 2 - r,
    y = d / 2 - r;
  s.absarc(x, y, r, 0, Math.PI / 2)
    .absarc(-x, y, r, Math.PI / 2, Math.PI)
    .absarc(-x, -y, r, Math.PI, Math.PI * 1.5)
    .absarc(x, -y, r, Math.PI * 1.5, Math.PI * 2);
  const g = new THREE.ExtrudeGeometry(s, {
    depth: h,
    bevelEnabled: true,
    bevelSize: 0.02,
    bevelThickness: 0.02,
    bevelSegments: 2,
    curveSegments: 6,
  });
  g.rotateX(-Math.PI / 2);
  return g;
};

function student(k, shirt, x = 0, y = 0, z = 0) {
  k.cyl(MAT.dark, 0.1, 0.11, 0.34, x - 0.09, y, z, 10).cyl(MAT.dark, 0.1, 0.11, 0.34, x + 0.09, y, z, 10);
  k.lathe(
    shirt,
    [
      [0.2, 0.3],
      [0.23, 0.4],
      [0.22, 0.62],
      [0.15, 0.74],
      [0, 0.77],
    ],
    x,
    y,
    z,
    18,
  );
  k.cyl(shirt, 0.06, 0.06, 0.34, x - 0.25, y + 0.36, z, 8, { rz: -0.16 }).cyl(
    shirt,
    0.06,
    0.06,
    0.34,
    x + 0.25,
    y + 0.36,
    z,
    8,
    { rz: 0.16 },
  );
  k.ball(MAT.skin, 0.155, x, y + 0.92, z, 2);
  k.add(MAT.hair, new THREE.SphereGeometry(0.168, 16, 8, 0, 7, 0, 1.45), x, y + 0.93, z - 0.012);
}

// name: { make(item) -> group, top: height of the number, flat: number lies on it, click area }
export const KIND = {
  person: { top: 1.28, make: i => once('person' + (hash(i.id) % 8), k => student(k, SHIRTS[hash(i.id) % 8])) },
  grad: {
    top: 1.34,
    tall: true,
    make: i =>
      once('grad', k => {
        k.lathe(
          MAT.gown,
          [
            [0.3, 0],
            [0.27, 0.3],
            [0.2, 0.62],
            [0.13, 0.76],
            [0, 0.79],
          ],
          0,
          0,
          0,
          20,
        )
          .cyl(MAT.gown, 0.09, 0.06, 0.4, -0.23, 0.34, 0, 8, { rz: -0.3 })
          .cyl(MAT.gown, 0.09, 0.06, 0.4, 0.23, 0.34, 0, 8, { rz: 0.3 })
          .ball(MAT.skin, 0.15, 0, 0.9, 0, 2)
          .box(MAT.navy, 0.4, 0.04, 0.4, 0, 1.03, 0, { ry: Math.PI / 4 })
          .cyl(MAT.navy, 0.15, 0.15, 0.1, 0, 0.95, 0, 14)
          .rod(MAT.gold, [0.2, 1.07, 0.02], [0.24, 0.86, 0.05], 0.014);
        k.add(MAT.gold, new THREE.TorusGeometry(0.15, 0.028, 6, 18, Math.PI), 0, 0.72, 0.1, { rx: -0.5, rz: Math.PI });
      }),
  },
  patient: {
    top: 0.98,
    make: i =>
      once('patient' + (hash(i.id) % 8), k => {
        k.box(MAT.white, 0.86, 0.1, 1.3, 0, 0.42, 0)
          .box(MAT.steel, 0.92, 0.07, 1.36, 0, 0.36, 0)
          .box(MAT.steel, 0.9, 0.5, 0.06, 0, 0.34, -0.68)
          .box(SHIRTS[hash(i.id) % 8], 0.8, 0.12, 0.82, 0, 0.5, 0.2)
          .box(MAT.white, 0.6, 0.09, 0.3, 0, 0.52, -0.46)
          .ball(MAT.skin, 0.14, 0, 0.68, -0.42, 2);
        k.add(MAT.hair, new THREE.SphereGeometry(0.15, 14, 8, 0, 7, 0, 1.3), 0, 0.69, -0.44, { rx: -0.9 });
        for (const x of [-0.38, 0.38]) for (const z of [-0.6, 0.6]) k.cyl(MAT.dark, 0.05, 0.05, 0.36, x, 0, z, 8);
      }),
  },
  plate: {
    side: 0.98,
    make: () =>
      once('plate', k =>
        k
          .lathe(
            MAT.white,
            [
              [0, 0.03],
              [0.44, 0.03],
              [0.5, 0.05],
              [0.74, 0.17],
              [0.76, 0.2],
              [0.72, 0.2],
              [0.48, 0.09],
              [0, 0.075],
            ],
            0,
            0,
            0,
            44,
          )
          .add(MAT.blue, new THREE.TorusGeometry(0.69, 0.016, 6, 44), 0, 0.186, 0, { rx: Math.PI / 2 }),
      ),
  },
  car: {
    top: 0.86,
    make: i =>
      once('car' + (hash(i.id) % 7), k => {
        const p = PAINT[hash(i.id) % 7];
        k.add(p, rounded(0.78, 1.5, 0.26, 0.16), 0, 0.16, 0)
          .add(MAT.glass, rounded(0.66, 0.8, 0.2, 0.14), 0, 0.46, -0.06)
          .add(p, rounded(0.6, 0.68, 0.05, 0.12), 0, 0.68, -0.06);
        for (const x of [-0.37, 0.37])
          for (const z of [-0.46, 0.46])
            k.add(MAT.black, new THREE.CylinderGeometry(0.16, 0.16, 0.12, 16), x, 0.16, z, { rz: Math.PI / 2 });
        k.box(MAT.yellow, 0.16, 0.07, 0.03, -0.25, 0.28, 0.76).box(MAT.yellow, 0.16, 0.07, 0.03, 0.25, 0.28, 0.76);
      }),
  },
  book: {
    top: 1.14,
    make: i =>
      once('book' + (hash(i.text) % 6), k => {
        const c = COVERS[hash(i.text) % 6];
        k.box(MAT.wood, 0.95, 0.12, 0.6, 0, 0, 0)
          .box(c, 0.66, 0.82, 0.05, 0, 0.12, 0.11)
          .box(c, 0.66, 0.82, 0.05, 0, 0.12, -0.11)
          .box(c, 0.05, 0.82, 0.27, -0.33, 0.12, 0)
          .box(MAT.paper, 0.58, 0.76, 0.17, 0.01, 0.15, 0);
      }),
  },
  post: {
    top: 1.42,
    make: () =>
      once('post', k =>
        k
          .cyl(MAT.wood2, 0.07, 0.06, 1.1, 0, 0, 0, 10)
          .cyl(MAT.concrete, 0.24, 0.2, 0.08, 0, 0, 0, 18)
          .box(MAT.wood, 0.74, 0.36, 0.06, 0, 0.78, 0.05),
      ),
  },
  stop: {
    top: 1.26,
    make: () =>
      once('stop', k =>
        k
          .cyl(MAT.concrete, 0.5, 0.48, 0.06, 0, 0, 0, 28)
          .box(MAT.navy, 0.9, 0.06, 0.5, 0, 1, -0.08)
          .box(MAT.glass, 0.84, 0.62, 0.04, 0, 0.34, -0.28)
          .cyl(MAT.steel, 0.03, 0.03, 0.96, -0.4, 0.04, 0.12, 8)
          .cyl(MAT.steel, 0.03, 0.03, 0.96, 0.4, 0.04, 0.12, 8)
          .box(MAT.wood, 0.7, 0.05, 0.2, 0, 0.3, -0.12),
      ),
  },
  house: {
    top: 1.28,
    make: () =>
      once('house', k => {
        k.box(MAT.sand, 1.1, 0.95, 0.8, 0, 0, 0)
          .box(MAT.cream, 1.18, 0.08, 0.88, 0, 0.95, 0)
          .box(MAT.cream, 1.14, 0.06, 0.84, 0, 0.45, 0);
        for (const y of [0.14, 0.6])
          for (const x of [-0.34, 0, 0.34]) if (x || y > 0.3) k.box(MAT.glass, 0.18, 0.24, 0.02, x, y, 0.4);
        k.box(MAT.wood2, 0.2, 0.36, 0.02, 0, 0, 0.405);
      }),
  },
  disk: {
    side: true,
    make: ({ size = 1 }) =>
      once('disk' + size, k => {
        const r = 0.55 + size * 0.26,
          c = [MAT.red, MAT.blue, MAT.yellow, MAT.green, MAT.dark, MAT.orange][(size - 1) % 6];
        k.lathe(
          c,
          [
            [0.14, 0],
            [r - 0.06, 0],
            [r, 0.06],
            [r, 0.31],
            [r - 0.06, 0.37],
            [0.14, 0.37],
          ],
          0,
          0,
          0,
          48,
        ).lathe(
          MAT.steel,
          [
            [0.13, 0.36],
            [0.3, 0.375],
            [0.3, 0.39],
            [0.13, 0.39],
          ],
          0,
          0,
          0,
          30,
        );
      }),
  },
  queen: {
    top: 0,
    make: () =>
      once('queen', k =>
        k
          .lathe(
            MAT.navy,
            [
              [0.34, 0],
              [0.34, 0.08],
              [0.24, 0.16],
              [0.13, 0.4],
              [0.12, 0.62],
              [0.22, 0.7],
              [0.14, 0.74],
              [0.24, 0.96],
              [0.12, 0.93],
              [0, 0.95],
            ],
            0,
            0,
            0,
            26,
          )
          .ball(MAT.gold, 0.08, 0, 1.01, 0),
      ),
  },
  cone: {
    top: 0.72,
    make: () =>
      once('cone', k =>
        k
          .box(MAT.orange, 0.5, 0.05, 0.5)
          .cyl(MAT.orange, 0.18, 0.04, 0.58, 0, 0.05, 0, 18)
          .cyl(MAT.white, 0.135, 0.1, 0.13, 0, 0.24, 0, 18),
      ),
  },
  // places where something can stand; their number is written in front of them
  room: {
    number: 0.98,
    make: () =>
      once('room', k =>
        k
          .add(MAT.tile, rounded(1.34, 1.5, 0.05, 0.06))
          .box(MAT.sand, 0.08, 1.5, 0.12, -0.63, 0, -0.68)
          .box(MAT.sand, 0.08, 1.5, 0.12, 0.63, 0, -0.68)
          .box(MAT.sand, 1.34, 0.12, 0.12, 0, 1.5, -0.68)
          .box(MAT.wood, 1.2, 1.5, 0.05, 0, 0, -0.72),
      ),
    tint: true,
  },
  desk: {
    number: 0.84,
    make: () =>
      once('desk', k => {
        k.box(MAT.wood, 1.24, 0.07, 0.9, 0, 0.5, 0);
        for (const x of [-0.54, 0.54]) for (const z of [-0.36, 0.36]) k.box(MAT.steel, 0.05, 0.5, 0.05, x, 0, z);
      }),
  },
  spot: { number: 0.78, make: () => once('spot', k => k.cyl(MAT.white, 0.62, 0.62, 0.03, 0, 0, 0, 40)), plate: 0.62 },
  bay: {
    number: 1.22,
    make: () =>
      once('bay', k =>
        k
          .box(MAT.line, 0.06, 0.02, 2.1, -0.72, 0, 0)
          .box(MAT.line, 0.06, 0.02, 2.1, 0.72, 0, 0)
          .box(MAT.line, 1.5, 0.02, 0.06, 0, 0, -1.02),
      ),
    light: true,
  },
  lane: {
    number: 0,
    make: () =>
      once('lane', k => {
        k.box(MAT.line, 0.05, 0.02, 7.2, -0.95, 0, 3)
          .box(MAT.line, 0.05, 0.02, 7.2, 0.95, 0, 3)
          .cyl(MAT.steel, 0.04, 0.04, 1, 0, 0, -0.2, 8)
          .box(MAT.navy, 0.8, 0.5, 0.06, 0, 0.82, -0.2);
      }),
    board: 1.07,
  },
  // things that are cards themselves
  cell: { flat: 0.16, box: [1.14, 0.95, 0.14] },
  card: { flat: 0.16, box: [1.1, 0.95, 0.14] },
  square: { flat: 0.07, box: [1.04, 1.04, 0.05], r: 0.04 },
  tab: { flat: 0.12, box: [0.84, 0.84, 0.1] },
  letter: { flat: 0.2, box: [0.92, 0.86, 0.18] },
  course: { flat: 0.2, box: [2.5, 1.02, 0.18] },
  call: { flat: 0.18, box: [1.74, 1, 0.16] },
  paper: { flat: 0.62, box: [0.72, 0.8, 0.03], lift: 0.57, r: 0.03 },
  sheet: { flat: 0.09, box: [0.9, 1.25, 0.05], r: 0.04 },
  // furniture
  counter: {
    make: () =>
      once('counter', k => {
        k.cyl(MAT.terracotta, 1.15, 1.15, 0.5, 0, 0, 0, 40).cyl(MAT.white, 1.28, 1.28, 0.08, 0, 0.5, 0, 40);
        for (let i = 0; i < 4; i++) {
          const a = i * 1.57 + 0.6;
          k.cyl(MAT.steel, 0.2, 0.24, 0.14, Math.cos(a) * 0.82, 0.58, Math.sin(a) * 0.82, 20).cyl(
            [MAT.orange, MAT.green, MAT.yellow, MAT.red][i],
            0.2,
            0.2,
            0.03,
            Math.cos(a) * 0.82,
            0.7,
            Math.sin(a) * 0.82,
            20,
          );
        }
        k.cyl(MAT.dark, 0.16, 0.18, 0.06, 0, 0.58, 0, 16);
        k.at(0, 0.12, 0, q => {
          student(q, MAT.white);
          q.cyl(MAT.white, 0.15, 0.19, 0.2, 0, 1.07, 0, 16);
        });
      }),
  },
  table: {
    number: 1.35,
    make: () =>
      once('table', k => {
        k.box(MAT.wood, 2.3, 0.1, 1.9, 0, 0.82, 0);
        for (const x of [-0.98, 0.98]) for (const z of [-0.78, 0.78]) k.box(MAT.steel, 0.08, 0.82, 0.08, x, 0, z);
      }),
  },
  pole: {
    number: 2.1,
    make: () =>
      once('pole', k =>
        k
          .add(MAT.rubber, rounded(3.9, 3.4, 0.12, 0.2))
          .cyl(MAT.steel, 0.11, 0.11, 2.9, 0, 0.1, 0, 18)
          .ball(MAT.steel, 0.15, 0, 3, 0),
      ),
  },
  pointer: {
    side: -1.35,
    arrow: true,
    make: () => once('pointer', k => k.box(MAT.blue, 0.34, 0.05, 0.05, -1.02, 0.12, 0)),
  },
};
const CARDS = new Map();
export function model(i) {
  const d = KIND[i.kind];
  if (!d.box) return d.make(i);
  if (!CARDS.has(i.kind)) CARDS.set(i.kind, rounded(d.box[0], d.box[1], d.box[2], d.r ?? 0.12));
  const m = new THREE.Mesh(CARDS.get(i.kind), LOOK['']);
  m.position.y = d.lift || 0;
  m.castShadow = m.receiveShadow = true;
  const g = new THREE.Group();
  g.add(m);
  g.card = m;
  return g;
}

/* ---------- the rooms around them ---------- */
const bush = (k, x, z, s = 1) =>
    k.ball(MAT.leaf2, 0.34 * s, x, 0.22 * s, z, 1).ball(MAT.leaf, 0.26 * s, x + 0.26 * s, 0.18 * s, z + 0.1, 1),
  tree = (k, x, z, s = 1) =>
    k
      .cyl(MAT.trunk, 0.14 * s, 0.1 * s, 1.1 * s, x, 0, z, 7)
      .ball(MAT.leaf, 0.8 * s, x, 1.75 * s, z, 1)
      .ball(MAT.leaf2, 0.55 * s, x + 0.5 * s, 1.45 * s, z + 0.2 * s, 1),
  wall = (k, m, W, h = 1.5) => k.box(m, W, h, 0.25, 0, 0, 0);
const shelf = (k, x, z) => {
  k.box(MAT.wood, 2.3, 2.1, 0.5, x, 0, z - 0.1);
  for (let r = 0; r < 3; r++) {
    k.box(MAT.wood2, 2.1, 0.52, 0.1, x, 0.14 + r * 0.64, z + 0.12);
    let p = x - 1;
    for (let i = 0; p < x + 0.98; i++) {
      const w = 0.07 + (hash(`${x}${r}${i}`) % 5) * 0.018;
      k.box(
        COVERS[hash(`${i}${r}${x}`) % 6],
        w,
        0.34 + (hash(`${r}${i}`) % 4) * 0.035,
        0.16,
        p + w / 2,
        0.15 + r * 0.64,
        z + 0.22,
      );
      p += w + 0.008;
    }
  }
};
// floor colour, and what stands along the far edge; W is the width of the floor
export const PLACE = {
  c2: {
    board: ['C2 Cafe', 0.68, 4.4, 0.8, 0.14],
    floor: '#e9c7ae',
    back(k, W) {
      wall(k, MAT.cream, W, 1.3);
      for (const x of [-W / 2 + 2, W / 2 - 2]) {
        k.cyl(MAT.wood, 0.7, 0.7, 0.07, x, 0.7, 2, 28).cyl(MAT.steel, 0.06, 0.06, 0.7, x, 0, 2, 10);
        for (const a of [0, 2.1, 4.2])
          k.cyl(MAT.red, 0.24, 0.24, 0.42, x + Math.cos(a) * 1.1, 0, 2 + Math.sin(a) * 1.1, 18);
      }
    },
  },
  c1: {
    narrow: 9,
    floor: '#dfe6e3',
    back(k, W) {
      wall(k, MAT.white, W, 1.4);
      k.box(MAT.steel, W - 3, 0.85, 0.8, 0, 0, 0.6).box(MAT.white, W - 3, 0.06, 0.9, 0, 0.85, 0.6);
      for (let i = -3; i < 4; i++) k.cyl(MAT.steel, 0.26, 0.3, 0.3, i * 1.6, 0.91, 0.6, 20);
    },
  },
  hostel: {
    tall: 2,
    board: ['Zakariya Hostel', 1.72, 4.4, 0.42, 0.14],
    floor: '#e8dcc8',
    back(k, W) {
      wall(k, MAT.sand, W, 2);
      for (let x = -W / 2 + 1.6; x < W / 2 - 1; x += 2.6)
        k.box(MAT.glass, 1.1, 0.8, 0.05, x, 0.8, 0.14).box(MAT.white, 1.24, 0.08, 0.1, x, 0.72, 0.16);
    },
  },
  trail: {
    tall: 2.4,
    floor: '#b5cf93',
    back(k, W) {
      for (let x = -W / 2 + 0.9; x < W / 2; x += 1.9) tree(k, x, (hash(x) % 10) / 14, 0.9 + (hash(x * 3) % 10) / 22);
      for (let x = -W / 2 + 2; x < W / 2; x += 3.1) bush(k, x, 1.6, 1.1);
    },
  },
  exam: {
    board: ['Exam in progress', 0.9, 4.6, 0.86, 0.21, '#ffffff', '#0a3d7c'],
    floor: '#d9dee4',
    back(k, W) {
      wall(k, MAT.plaster, W, 1.6);
      k.box(MAT.white, 5.4, 1.1, 0.06, 0, 0.35, 0.16)
        .box(MAT.steel, 5.6, 0.08, 0.1, 0, 0.27, 0.18)
        .cyl(MAT.navy, 0.42, 0.42, 0.06, W / 2 - 2, 1, 0.2, 28, { rx: Math.PI / 2 });
    },
  },
  ground: {
    tall: 3.6,
    floor: '#a9cb85',
    back(k, W) {
      k.box(MAT.navy, 11, 0.35, 2, 0, 0, 0.4)
        .box(MAT.sand, 12, 2, 0.6, 0, 0.35, -0.8)
        .box(MAT.cream, 12.3, 0.14, 0.8, 0, 2.35, -0.8)
        .cyl(MAT.cream, 1.2, 1.2, 0.5, 0, 2.45, -0.8, 30)
        .dome(MAT.dome, 1.15, 1, 0, 2.95, -0.8, { tip: 0.3 });
      for (let i = -5; i <= 5; i++) k.cyl(MAT.white, 0.14, 0.12, 2, i * 1.08, 0.35, -0.3, 14);
      for (const s of [-1, 1]) for (let i = 0; i < 3; i++) tree(k, s * (7.6 + i * 1.8), i % 2, 0.95);
      void W;
    },
  },
  library: {
    tall: 2.5,
    floor: '#d8bd99',
    back(k, W) {
      wall(k, MAT.cream, W, 2.5);
      const n = Math.floor((W - 0.6) / 2.5);
      for (let i = 0; i < n; i++) shelf(k, (i - (n - 1) / 2) * 2.5, 0.5);
    },
  },
  medical: {
    tall: 1.7,
    board: ['Emergency', 1.36, 2.6, 0.44, 0.14, '#c0392b'],
    floor: '#d3e8e4',
    back(k, W) {
      wall(k, MAT.white, W, 1.7);
      k.box(MAT.red, 0.26, 0.9, 0.06, 0, 0.45, 0.16).box(MAT.red, 0.9, 0.26, 0.07, 0, 0.77, 0.16);
      for (let x = -W / 2 + 2; x < W / 2 - 1; x += 3.4)
        if (Math.abs(x) > 1.4)
          k.box(MAT.teal, 1.5, 1.3, 0.08, x, 0.1, 0.5).box(MAT.steel, 1.6, 0.05, 0.05, x, 1.42, 0.5);
    },
  },
  parking: {
    tall: 1.7,
    floor: '#66707b',
    back(k, W) {
      k.box(MAT.grass, W, 0.12, 1.6, 0, 0, 0.2).box(MAT.cream, W, 0.16, 0.14, 0, 0, 1.05);
      for (let x = -W / 2 + 1; x < W / 2; x += 2.4) tree(k, x, 0.1, 0.75);
    },
  },
  s3h: {
    board: ['Library of words', 0.9, 3.4, 0.9, 0.21, '#ffffff', '#0a3d7c'],
    floor: '#e4dccf',
    back(k, W) {
      wall(k, MAT.sand, W, 1.7);
      for (const x of [-5, 0, 5]) k.box(MAT.white, 3.6, 1.1, 0.07, x, 0.35, 0.16);
    },
  },
  shuttle: {
    tall: 1.9,
    floor: '#c4d8a6',
    back(k, W) {
      for (let x = -W / 2 + 1; x < W / 2; x += 2.2) tree(k, x, (hash(x) % 7) / 12, 0.8);
    },
  },
  energy: {
    tall: 2.6,
    floor: '#cbd9b0',
    back(k, W) {
      for (const x of [-W / 2 + 2.5, W / 2 - 2.5]) {
        k.taper(MAT.steel, 0.8, 0.2, 3, x, 0, 0);
        for (const y of [2.1, 2.7]) k.box(MAT.steel, 2, 0.08, 0.08, x, y, 0);
      }
      for (let i = -2; i <= 2; i++)
        k.box(MAT.navy, 1.6, 0.06, 1, i * 2, 0.4, 0.3, { rx: 0.5 }).box(MAT.steel, 0.08, 0.5, 0.08, i * 2, 0, 0.3);
    },
  },
  admin: {
    board: ['Course registration', 1.85, 5, 0.6, 0.14],
    tall: 2.2,
    floor: '#e5dccb',
    back(k, W) {
      wall(k, MAT.sand, W, 2.25);
      for (const x of [-6, -2, 2, 6])
        k.box(MAT.wood, 2.8, 0.9, 0.6, x, 0, 0.6).box(MAT.glass, 2.8, 0.5, 0.05, x, 0.95, 0.6);
    },
  },
  gym: {
    narrow: 13.4,
    tall: 1.9,
    board: ['New Gym', 1.62, 3, 0.4, 0.14],
    floor: '#aab9c9',
    back(k, W) {
      wall(k, MAT.dark, W, 1.9);
      for (let i = -3; i <= 3; i++)
        k.cyl([MAT.red, MAT.blue, MAT.yellow, MAT.green][(i + 4) % 4], 0.42, 0.42, 0.14, i * 1.9, 1, 0.26, 28, {
          rx: Math.PI / 2,
        });
      k.box(MAT.steel, W - 3, 0.08, 0.5, 0, 0.4, 0.5);
    },
  },
  rimms: {
    board: ['Radio room', 0.8, 4.2, 0.8, 0.14],
    floor: '#d7dde6',
    back(k, W) {
      wall(k, MAT.plaster, W, 1.4);
      for (const x of [-W / 2 + 2.4, W / 2 - 2.4])
        k.cyl(MAT.steel, 0.08, 0.08, 1.4, x, 0, 1.3, 10).lathe(
          MAT.white,
          [
            [0, 0],
            [0.5, 0.08],
            [0.95, 0.36],
            [1, 0.42],
            [0.93, 0.4],
            [0.48, 0.14],
            [0, 0.07],
          ],
          x,
          1.4,
          1.3,
          32,
        );
    },
  },
  seecs: {
    board: ['SEECS', 1.32, 2.4, 0.42, 0.14],
    floor: '#cfd9e6',
    back(k, W) {
      wall(k, MAT.cream, W, 1.6);
      for (let x = -W / 2 + 2; x < W / 2 - 1; x += 2.7)
        k.box(MAT.wood, 2.1, 0.07, 0.9, x, 0.7, 0.7)
          .box(MAT.steel, 0.08, 0.7, 0.7, x - 0.9, 0, 0.7)
          .box(MAT.steel, 0.08, 0.7, 0.7, x + 0.9, 0, 0.7)
          .box(MAT.black, 0.9, 0.56, 0.05, x, 0.95, 0.55)
          .box(MAT.glass, 0.82, 0.48, 0.02, x, 0.99, 0.585)
          .box(MAT.black, 0.1, 0.2, 0.1, x, 0.77, 0.52);
    },
  },
};
