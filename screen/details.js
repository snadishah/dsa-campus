// Everything that makes the campus look lived in: walls, roofs, entrances, lamps, cars, students, the
// boundary wall with its gates, the lake and the Margalla Hills. Shapes after photos of NUST H-12.
import * as THREE from 'three';
import { mergeGeometries } from 'three/examples/jsm/utils/BufferGeometryUtils.js';
import { Kit, MAT } from './kit.js';
import { engine } from './engine.js';

const U = 0.1, // 1 unit = 10 metres
  FLOOR = 0.62;
export const inside = (x, z, p) => {
  let hit = false;
  for (let i = 0, j = p.length - 2; i < p.length; j = i, i += 2)
    if (p[i + 1] > z !== p[j + 1] > z && x < ((p[j] - p[i]) * (z - p[i + 1])) / (p[j + 1] - p[i + 1]) + p[i])
      hit = !hit;
  return hit;
};
export const centre = p => {
  let x = 0,
    z = 0;
  for (let i = 0; i < p.length; i += 2) {
    x += p[i];
    z += p[i + 1];
  }
  return [(x * 2) / p.length, (z * 2) / p.length];
};
export const areaOf = p => {
  let a = 0;
  for (let i = 0, j = p.length - 2; i < p.length; j = i, i += 2) a += p[j] * p[i + 1] - p[i] * p[j + 1];
  return a / 2;
};
const boxOf = p => {
  const b = [1e9, 1e9, -1e9, -1e9];
  for (let i = 0; i < p.length; i += 2) {
    b[0] = Math.min(b[0], p[i]);
    b[1] = Math.min(b[1], p[i + 1]);
    b[2] = Math.max(b[2], p[i]);
    b[3] = Math.max(b[3], p[i + 1]);
  }
  return b;
};
// the same "random" numbers on every visit
const dice = s => () => (s = (s * 16807) % 2147483647) / 2147483647;
const tint = (geo, color) => {
  const g = geo.index ? geo.toNonIndexed() : geo,
    c = new THREE.Color(color),
    a = new Float32Array(g.attributes.position.count * 3);
  for (let i = 0; i < a.length; i += 3) c.toArray(a, i);
  g.setAttribute('color', new THREE.BufferAttribute(a, 3));
  g.deleteAttribute('uv');
  return g;
};
const block = (color, w, h, d, x = 0, y = 0, z = 0) =>
  tint(new THREE.BoxGeometry(w, h, d).translate(x, y + h / 2, z), color);
const O = new THREE.Object3D(),
  C = new THREE.Color();
// many copies of one thing; list: [x, y, z, turn, size, colour]
function crowd(scene, geo, list, { cast = true, rough = 0.9 } = {}) {
  const m = new THREE.InstancedMesh(
    geo,
    new THREE.MeshStandardMaterial({ vertexColors: true, roughness: rough, envMapIntensity: 0.5 }),
    Math.max(1, list.length),
  );
  m.count = list.length;
  list.forEach(([x, y, z, turn = 0, size = 1, color = '#fff'], i) => {
    O.position.set(x, y, z);
    O.rotation.set(0, turn, 0);
    O.scale.setScalar(size);
    O.updateMatrix();
    m.setMatrixAt(i, O.matrix);
    m.setColorAt(i, C.set(color));
  });
  m.castShadow = cast;
  m.receiveShadow = true;
  scene.add(m);
  return m;
}

/* ---------- buildings ---------- */
// sandstone with columns, white with window bands, buff brick for the hostels, glass for the new ones
const STYLE = [
  [/mechanical|chemical|SMME|USPCAS|SINES|IAEC|health|CIE|IGIS|school of m|workshop|exam/i, 'white'],
  [/CEMTECH|NBS|business|NSTP|SADA|RIMMS|concordia|C3|gym|swimming/i, 'glass'],
  [/hostel|mess|villa|appartment|fatima|rumi|salon|cafe/i, 'brick'],
];
const styleOf = b => {
  const s = STYLE.find(([r]) => r.test(b.name || ''));
  return s ? s[1] : b.name || Math.abs(areaOf(b.xz)) > 700 ? 'stone' : 'brick';
};
function wallPaper(style, ground) {
  const c = document.createElement('canvas'),
    g = c.getContext('2d'),
    S = (c.width = c.height = 128),
    r = (color, x, y, w, h) => {
      g.fillStyle = color;
      g.fillRect(x, y, w, h);
    },
    glass = (x, y, w, h, dark = '#3c5064', light = '#7d9bb3') => {
      const q = g.createLinearGradient(0, y, 0, y + h);
      q.addColorStop(0, light);
      q.addColorStop(0.55, dark);
      g.fillStyle = q;
      g.fillRect(x, y, w, h);
    };
  if (style === 'stone') {
    r('#d3ab7f', 0, 0, S, S);
    for (let i = 0; i < 8; i++) r(i % 2 ? '#cda377' : '#d8b188', 0, i * 16, S, 15);
    if (ground) {
      // an arcade: round arches between columns
      g.fillStyle = '#4b4038';
      g.beginPath();
      g.arc(64, 60, 40, Math.PI, 0);
      g.lineTo(104, 128);
      g.lineTo(24, 128);
      g.fill();
      r('#f0e2c8', 0, 34, 13, 94);
      r('#f0e2c8', 115, 34, 13, 94);
      r('#f0e2c8', 0, 0, S, 9);
    } else {
      r('#f0e2c8', 30, 24, 68, 84);
      glass(37, 31, 54, 70);
      r('#f0e2c8', 61, 31, 6, 70);
      r('#f0e2c8', 0, 0, S, 8);
      r('#b98f64', 0, 8, S, 4);
    }
  } else if (style === 'white') {
    r('#f0efea', 0, 0, S, S);
    r('#9ba2a8', 0, 0, S, 20);
    if (ground) {
      glass(8, 36, 112, 92, '#37434e', '#68808f');
      r('#f0efea', 58, 36, 12, 92);
    } else {
      glass(0, 40, S, 56, '#33404c', '#647c8d');
      r('#dcdcd7', 0, 96, S, 5);
      r('#f0efea', 0, 40, 10, 56);
    }
  } else if (style === 'glass') {
    r('#e9edf0', 0, 0, S, S);
    glass(6, 12, 116, 112, '#4d86ac', '#a6cde2');
    r('#e9edf0', 62, 12, 4, 112);
    if (!ground) r('#dfe5ea', 6, 64, 116, 4);
  } else {
    r('#c8916c', 0, 0, S, S);
    for (let i = 0; i < 16; i++) r(i % 2 ? '#c18a66' : '#cf9a76', 0, i * 8, S, 7);
    r('#f3ece0', 26, 30, 34, 62);
    glass(30, 34, 26, 54);
    r('#f3ece0', 78, 30, 34, ground ? 98 : 62);
    if (ground) r('#6d4b35', 82, 34, 26, 94);
    else glass(82, 34, 26, 54);
    r('#e9d9c3', 0, 0, S, 8);
  }
  const t = new THREE.CanvasTexture(c);
  t.wrapS = t.wrapT = THREE.RepeatWrapping;
  t.colorSpace = THREE.SRGBColorSpace;
  t.anisotropy = 8;
  return t;
}
export function buildings(view) {
  const { map, scene } = view,
    side = {},
    roofs = { plain: [], learn: [] },
    caps = [],
    rnd = dice(7),
    things = { ac: [], tank: [], house: [] },
    doors = [];
  const put = (key, quad, uv, n) => {
    const s = (side[key] ||= { pos: [], nor: [], uv: [] });
    for (const k of [0, 1, 2, 0, 2, 3]) {
      s.pos.push(...quad[k]);
      s.nor.push(n[0], 0, n[1]);
      s.uv.push(...uv[k]);
    }
  };
  for (const b of map.buildings) {
    const xz = b.xz,
      big = Math.abs(areaOf(xz)),
      n = xz.length / 2,
      floors = b.size > 6 ? 4 : b.size || (big > 900 ? 3 : big > 250 ? 2 : 1),
      top = floors * FLOOR,
      rim = top + (big > 150 ? 0.15 : 0.06),
      flip = areaOf(xz) > 0,
      style = styleOf(b);
    b.h = rim;
    let best = null;
    for (let k = 0; k < n; k++) {
      const a = flip ? k : (k + 1) % n,
        q = flip ? (k + 1) % n : k,
        ax = xz[a * 2] * U,
        az = xz[a * 2 + 1] * U,
        bx = xz[q * 2] * U,
        bz = xz[q * 2 + 1] * U,
        L = Math.hypot(bx - ax, bz - az),
        nor = [(bz - az) / L, -(bx - ax) / L],
        w = Math.max(1, Math.round(L / FLOOR));
      if (L < 0.05) continue;
      const wall = (y0, y1, key, v) =>
        put(
          key,
          [
            [ax, y0, az],
            [ax, y1, az],
            [bx, y1, bz],
            [bx, y0, bz],
          ],
          [
            [0, 0],
            [0, v],
            [w, v],
            [w, 0],
          ],
          nor,
        );
      wall(0, FLOOR, style + 0, 1);
      if (floors > 1) wall(FLOOR, top, style + 1, floors - 1);
      wall(top, rim, 'cap', 1);
      if (L > 0.9) {
        const mx = (ax + bx) / 2,
          mz = (az + bz) / 2,
          far = view.roadNear((mx + nor[0] * 0.8) / U, (mz + nor[1] * 0.8) / U),
          score = Math.min(L, 4) * 9 - far;
        if (!best || score > best.score)
          best = { score, x: mx, z: mz, turn: Math.atan2(nor[0], nor[1]), w: Math.min(L * 0.55, 1.9) };
      }
    }
    const s = new THREE.Shape();
    for (let k = 0; k < n; k++)
      k ? s.lineTo(xz[k * 2] * U, -xz[k * 2 + 1] * U) : s.moveTo(xz[k * 2] * U, -xz[k * 2 + 1] * U);
    const r = new THREE.ShapeGeometry(s);
    r.rotateX(-Math.PI / 2);
    r.translate(0, top + 0.02, 0);
    (b.place ? roofs.learn : roofs.plain).push(r);
    if (big > 420 && best) doors.push({ ...best, floors, learn: !!b.place, style });
    // what stands on a roof: stairs, water tanks, air conditioning
    const [x0, z0, x1, z1] = boxOf(xz);
    for (let i = Math.min(18, big / 130); i > 0; i--) {
      const x = x0 + rnd() * (x1 - x0),
        z = z0 + rnd() * (z1 - z0);
      if (
        ![
          [4, 0],
          [-4, 0],
          [0, 4],
          [0, -4],
        ].every(([a, c]) => inside(x + a, z + c, xz))
      )
        continue;
      const kind = big > 500 && i > 1 && rnd() < 0.2 ? 'house' : rnd() < 0.55 ? 'ac' : 'tank';
      things[kind].push([x * U, top + 0.02, z * U, best ? best.turn : 0, 1.25 + rnd() * 0.5]);
    }
  }
  for (const key in side) {
    const g = new THREE.BufferGeometry(),
      s = side[key];
    g.setAttribute('position', new THREE.Float32BufferAttribute(s.pos, 3));
    g.setAttribute('normal', new THREE.Float32BufferAttribute(s.nor, 3));
    g.setAttribute('uv', new THREE.Float32BufferAttribute(s.uv, 2));
    const glass = key.startsWith('glass'),
      m = new THREE.Mesh(
        g,
        new THREE.MeshStandardMaterial({
          ...(key === 'cap' ? { color: '#efe3cc' } : { map: wallPaper(key.slice(0, -1), key.endsWith('0')) }),
          roughness: glass ? 0.45 : 0.92,
          envMapIntensity: glass ? 0.75 : 0.5,
          side: THREE.DoubleSide,
        }),
      );
    m.castShadow = m.receiveShadow = true;
    scene.add(m);
  }
  for (const [kind, color] of [
    ['plain', '#d9cdb9'],
    ['learn', '#2a6fba'],
  ]) {
    const m = new THREE.Mesh(
      mergeGeometries(roofs[kind]),
      new THREE.MeshStandardMaterial({ color, roughness: 0.95, envMapIntensity: 0.5, side: THREE.DoubleSide }),
    );
    m.castShadow = m.receiveShadow = true;
    scene.add(m);
  }
  void caps;
  crowd(
    scene,
    mergeGeometries([block('#e4e7e9', 0.2, 0.12, 0.16), block('#7d8790', 0.12, 0.015, 0.12, 0, 0.12)]),
    things.ac,
  );
  crowd(scene, tint(new THREE.CylinderGeometry(0.085, 0.085, 0.17, 10).translate(0, 0.1, 0), '#3f7fb5'), things.tank);
  crowd(
    scene,
    mergeGeometries([block('#e6d5b8', 0.44, 0.3, 0.36), block('#cbb592', 0.5, 0.04, 0.42, 0, 0.3)]),
    things.house,
  );

  // a porch with columns and steps on the side of the road
  const k = new Kit();
  for (const d of doors) {
    const w = Math.max(0.8, d.w),
      h = d.floors > 1 ? 0.62 : 0.5,
      stone = d.style === 'white' || d.style === 'glass' ? MAT.white : MAT.cream;
    k.at(
      d.x,
      0,
      d.z,
      q => {
        q.box(MAT.dark, w * 0.5, h * 0.8, 0.03, 0, 0, 0.01);
        q.box(stone, w, 0.08, 0.5, 0, h, 0.25);
        q.box(d.learn ? MAT.blue : stone, w, 0.1, 0.04, 0, h + 0.02, 0.5);
        q.box(MAT.concrete, w * 1.05, 0.05, 0.56, 0, 0, 0.28).box(MAT.concrete, w * 1.05, 0.025, 0.72, 0, 0, 0.34);
        const many = w > 1.3 ? 4 : 2;
        for (let i = 0; i < many; i++)
          q.cyl(stone, 0.04, 0.035, h, -w / 2 + 0.06 + (i * (w - 0.12)) / (many - 1), 0, 0.44, 8);
      },
      d.turn,
    );
  }
  scene.add(k.build());
}
// the buildings that everybody knows
export function landmarks(view) {
  const k = new Kit(),
    of = name => view.map.buildings.find(b => b.name === name),
    mid = b => centre(b.xz).map(v => v * U),
    dome = (b, r) => {
      if (!b) return;
      const [x, z] = mid(b),
        h = b.h - 0.1;
      k.cyl(MAT.sand2, r * 1.22, r * 1.22, 0.16, x, h, z, 8).cyl(MAT.cream, r, r, 0.5, x, h + 0.16, z, 32);
      for (let i = 0; i < 14; i++) {
        const a = (i / 14) * Math.PI * 2;
        k.box(MAT.dark, 0.12 * r, 0.3, 0.12 * r, x + Math.cos(a) * r * 0.97, h + 0.26, z + Math.sin(a) * r * 0.97, {
          ry: -a,
        });
      }
      k.cyl(MAT.sand2, r * 1.1, r * 1.1, 0.08, x, h + 0.66, z, 32).dome(MAT.dome, r, r * 0.86, x, h + 0.74, z, {
        tip: 0.35,
      });
    };
  dome(of('NUST Main Office'), 1.35);
  dome(of('NUST Central Library'), 1.1);
  dome(of('NUST Auditorium'), 1.15);
  const mosque = of('Masjid-e-Rehmat');
  if (mosque) {
    const [x, z] = mid(mosque),
      h = mosque.h;
    k.cyl(MAT.white, 1.5, 1.5, 0.4, x, h, z, 32).dome(MAT.white, 1.5, 1.4, x, h + 0.4, z, { bulge: 0.14, tip: 0.5 });
    for (const [a, b] of [
      [-3.4, -1.4],
      [3.4, -1.4],
      [-3.4, 1.4],
      [3.4, 1.4],
    ])
      k.cyl(MAT.white, 0.2, 0.15, 4.6, x + a, 0, z + b, 12)
        .cyl(MAT.white, 0.28, 0.28, 0.12, x + a, 3.5, z + b, 12)
        .dome(MAT.white, 0.2, 0.36, x + a, 4.6, z + b, { bulge: 0.14, tip: 0.2 });
  }
  view.scene.add(k.build());
}

/* ---------- along the roads ---------- */
export function lamps(view) {
  const list = [],
    pole = mergeGeometries([
      tint(new THREE.CylinderGeometry(0.016, 0.026, 0.86, 5).translate(0, 0.43, 0), '#59636d'),
      block('#59636d', 0.3, 0.02, 0.025, 0.13, 0.85),
      block('#fff3cf', 0.13, 0.03, 0.06, 0.25, 0.82),
    ]);
  let side = 1;
  for (const r of view.map.roads) {
    if (r.size < 7) continue;
    let left = 14;
    for (let i = 2; i < r.xz.length; i += 2) {
      const [ax, az, bx, bz] = r.xz.slice(i - 2, i + 2),
        L = Math.hypot(bx - ax, bz - az);
      for (; left < L; left += 36) {
        const nx = -(bz - az) / L,
          nz = (bx - ax) / L,
          far = r.size * 0.575 + 1.6,
          x = ax + ((bx - ax) * left) / L + nx * side * far,
          z = az + ((bz - az) * left) / L + nz * side * far;
        if (inside(x, z, view.map.border)) list.push([x * U, 0, z * U, Math.atan2(nz * side, -nx * side)]);
        side = -side;
      }
      left -= L;
    }
  }
  crowd(view.scene, pole, list);
}
const CAR = () =>
  mergeGeometries([
    block('#ffffff', 0.44, 0.09, 0.19, 0, 0.045),
    block('#2c3844', 0.25, 0.075, 0.165, -0.015, 0.135),
    block('#ffffff', 0.2, 0.012, 0.15, -0.015, 0.21),
    ...[-0.14, 0.14].map(x => block('#22282f', 0.085, 0.08, 0.2, x, 0)),
  ]);
const PAINT = ['#f2f3f2', '#f2f3f2', '#c3c9ce', '#8d969e', '#2f353c', '#9c2f2a', '#274f86', '#d8d2c2'];
export function parking(view) {
  const { g, X, Z, k } = view.paper,
    rnd = dice(91),
    list = [];
  g.strokeStyle = 'rgb(255 255 255 / .85)';
  g.lineWidth = Math.max(1, 0.28 * k);
  for (const a of view.map.areas) {
    if (a.kind !== 'parking') continue;
    const p = a.xz;
    let ux = 1,
      uz = 0,
      most = 0;
    for (let i = 0, j = p.length - 2; i < p.length; j = i, i += 2) {
      const dx = p[i] - p[j],
        dz = p[i + 1] - p[j + 1],
        L = Math.hypot(dx, dz);
      if (L > most) {
        most = L;
        ux = dx / L;
        uz = dz / L;
      }
    }
    const at = (u, v) => [u * ux - v * uz, u * uz + v * ux];
    let u0 = 1e9,
      u1 = -1e9,
      v0 = 1e9,
      v1 = -1e9;
    for (let i = 0; i < p.length; i += 2) {
      const u = p[i] * ux + p[i + 1] * uz,
        v = -p[i] * uz + p[i + 1] * ux;
      u0 = Math.min(u0, u);
      u1 = Math.max(u1, u);
      v0 = Math.min(v0, v);
      v1 = Math.max(v1, v);
    }
    // two rows back to back, then a lane to drive
    for (let v = v0 + 1, row = 0; v + 5 < v1; v += row++ % 2 ? 11.5 : 5.2)
      for (let u = u0 + 1; u + 3 < u1; u += 3) {
        const corners = [at(u, v), at(u + 3, v), at(u + 3, v + 5), at(u, v + 5)];
        if (!corners.every(([x, z]) => inside(x, z, p))) continue;
        g.beginPath();
        corners.forEach(([x, z], i) => (i ? g.lineTo(X(x), Z(z)) : g.moveTo(X(x), Z(z))));
        g.stroke();
        if (rnd() < 0.42) continue;
        const [x, z] = at(u + 1.5, v + 2.5);
        list.push([
          x * U,
          0.01,
          z * U,
          Math.atan2(-ux, -uz) + (rnd() < 0.5 ? Math.PI : 0),
          1.08,
          PAINT[Math.floor(rnd() * PAINT.length)],
        ]);
      }
  }
  crowd(view.scene, CAR(), list, { rough: 0.4 });
}
// lines on the sports grounds
export function pitches(view) {
  const { g, X, Z, k } = view.paper;
  g.strokeStyle = 'rgb(255 255 255 / .75)';
  g.lineWidth = 0.7 * k;
  for (const a of view.map.areas) {
    if (a.kind !== 'pitch' || a.xz.length < 8 || a.xz.length > 12) continue;
    const p = a.xz,
      m = i => [(p[i] + p[(i + 2) % p.length]) / 2, (p[i + 1] + p[(i + 3) % p.length]) / 2],
      long = Math.hypot(p[2] - p[0], p[3] - p[1]) > Math.hypot(p[4] - p[2], p[5] - p[3]),
      [a0, b0] = long ? [m(0), m(4)] : [m(2), m(6 % p.length)],
      [x, z] = centre(p);
    g.beginPath();
    g.moveTo(X(a0[0]), Z(a0[1]));
    g.lineTo(X(b0[0]), Z(b0[1]));
    g.stroke();
    g.beginPath();
    g.arc(X(x), Z(z), Math.hypot(a0[0] - b0[0], a0[1] - b0[1]) * 0.14 * k, 0, 7);
    g.stroke();
  }
}

/* ---------- things that move ---------- */
// cars and shuttles drive on routes that our own Dijkstra found, on the left side as in Pakistan
export class Traffic {
  constructor(view) {
    const { app, map } = view,
      P = i => [map.corners[i * 2] * U, map.corners[i * 2 + 1] * U],
      stops = [
        'Gate 1',
        'SEECS',
        'Central Library',
        'Zakariya Hostel',
        'Admin Block',
        'New Gym',
        'Medical Centre',
        'C1 Cafe',
        'S3H',
        'Exam Centre',
        'RIMMS',
        'Gate 10',
      ].map(n => app.target(n)),
      rnd = dice(5);
    this.cars = [];
    for (let i = 0; i < 34; i++) {
      const a = stops[i % stops.length],
        b = stops[(i * 5 + 3) % stops.length];
      if (a === b) continue;
      const way = engine.route(a, b, 0).path.map(P);
      if (way.length < 3) continue;
      const loop = [...way, ...way.slice(1, -1).reverse()],
        far = [0];
      loop.forEach((q, n) => {
        const r = loop[(n + 1) % loop.length];
        far.push(far[n] + Math.hypot(r[0] - q[0], r[1] - q[1]));
      });
      this.cars.push({ loop, far, at: rnd() * far.at(-1), n: 0, v: i < 3 ? 1.5 : 1.8 + rnd() * 1.3, turn: null });
    }
    const list = this.cars.map((_, i) => [0, 0, 0, 0, 1, i < 3 ? '#fff' : PAINT[i % PAINT.length]]);
    this.mesh = crowd(view.scene, CAR(), list.slice(3), { cast: false, rough: 0.4 });
    this.bus = crowd(
      view.scene,
      mergeGeometries([
        block('#0a3d7c', 0.95, 0.24, 0.27, 0, 0.06),
        block('#a9cbe2', 0.9, 0.1, 0.275, 0, 0.2),
        block('#f4f5f3', 0.95, 0.03, 0.27, 0, 0.3),
        ...[-0.28, 0.28].map(x => block('#22282f', 0.13, 0.11, 0.28, x, 0)),
      ]),
      list.slice(0, 3),
      { cast: false, rough: 0.5 },
    );
    this.mesh.frustumCulled = this.bus.frustumCulled = false;
  }
  update(dt) {
    this.cars.forEach((c, i) => {
      const all = c.far.at(-1);
      c.at = (c.at + c.v * dt) % all;
      if (c.far[c.n] > c.at) c.n = 0;
      while (c.far[c.n + 1] <= c.at) c.n++;
      const a = c.loop[c.n],
        b = c.loop[(c.n + 1) % c.loop.length],
        L = c.far[c.n + 1] - c.far[c.n] || 1,
        k = (c.at - c.far[c.n]) / L,
        dx = (b[0] - a[0]) / L,
        dz = (b[1] - a[1]) / L,
        want = Math.atan2(-dz, dx);
      if (c.turn == null) c.turn = want;
      let d = ((want - c.turn + Math.PI * 3) % (Math.PI * 2)) - Math.PI;
      c.turn += d * Math.min(1, dt * 5);
      const side = i < 3 ? 0.2 : 0.18;
      O.position.set(
        a[0] + (b[0] - a[0]) * k + Math.sin(-c.turn) * side,
        0.015,
        a[1] + (b[1] - a[1]) * k - Math.cos(c.turn) * side,
      );
      O.rotation.set(0, c.turn, 0);
      O.scale.setScalar(i < 3 ? 1 : 0.95);
      O.updateMatrix();
      (i < 3 ? this.bus : this.mesh).setMatrixAt(i < 3 ? i : i - 3, O.matrix);
    });
    this.mesh.instanceMatrix.needsUpdate = this.bus.instanceMatrix.needsUpdate = true;
  }
}
// students on the footpaths
export class Walkers {
  constructor(view) {
    const ways = [],
      rnd = dice(77);
    for (const r of view.map.roads) {
      if (r.size >= 6) continue;
      let L = 0;
      for (let i = 2; i < r.xz.length; i += 2) L += Math.hypot(r.xz[i] - r.xz[i - 2], r.xz[i + 1] - r.xz[i - 1]);
      const [x, z] = r.xz;
      if (L > 25 && inside(x, z, view.map.border) && Math.hypot(x, z + 100) < 620)
        ways.push({ p: r.xz.map(v => v * U), L: L * U });
    }
    const total = ways.reduce((a, w) => a + w.L, 0);
    this.all = [];
    for (const w of ways)
      for (let n = (w.L / total) * 230 + rnd(); n >= 1; n--)
        this.all.push({
          w,
          at: rnd() * w.L,
          v: (rnd() < 0.5 ? -1 : 1) * (0.2 + rnd() * 0.12),
          off: (rnd() - 0.5) * 0.16,
        });
    const shirts = ['#2f6db5', '#f4f4f2', '#c24a3f', '#3d9a66', '#e0a53a', '#3a4653', '#8f5aa5', '#e9e3d6'],
      list = this.all.map((_, i) => [0, 0, 0, 0, 1, shirts[i % shirts.length]]);
    this.body = crowd(
      view.scene,
      tint(new THREE.CylinderGeometry(0.035, 0.05, 0.15, 7).translate(0, 0.17, 0), '#fff'),
      list,
      { cast: false },
    );
    this.rest = crowd(
      view.scene,
      mergeGeometries([
        tint(new THREE.IcosahedronGeometry(0.037, 1).translate(0, 0.285, 0), '#8d5f42'),
        tint(new THREE.CylinderGeometry(0.032, 0.026, 0.1, 6).translate(0, 0.05, 0), '#2b3440'),
      ]),
      this.all.map(() => [0, 0, 0]),
      { cast: false },
    );
    this.body.frustumCulled = this.rest.frustumCulled = false;
  }
  update(dt) {
    this.all.forEach((w, i) => {
      w.at += w.v * dt;
      if (w.at < 0 || w.at > w.w.L) {
        w.v = -w.v;
        w.at = Math.max(0, Math.min(w.w.L, w.at));
      }
      const p = w.w.p;
      let d = w.at,
        k = 2;
      for (; k < p.length - 2; k += 2) {
        const L = Math.hypot(p[k] - p[k - 2], p[k + 1] - p[k - 1]);
        if (d <= L) break;
        d -= L;
      }
      const dx = p[k] - p[k - 2],
        dz = p[k + 1] - p[k - 1],
        L = Math.hypot(dx, dz) || 1,
        t = Math.min(1, d / L);
      O.position.set(p[k - 2] + dx * t - (dz / L) * w.off, 0.01, p[k - 1] + dz * t + (dx / L) * w.off);
      O.rotation.set(0, 0, 0);
      O.scale.setScalar(1.15);
      O.updateMatrix();
      this.body.setMatrixAt(i, O.matrix);
      this.rest.setMatrixAt(i, O.matrix);
    });
    this.body.instanceMatrix.needsUpdate = this.rest.instanceMatrix.needsUpdate = true;
  }
}

/* ---------- around the campus ---------- */
// a white wall along the border; where a road goes through it there is a gap, and at the gates an arch
export function wall(view) {
  const { map, scene } = view,
    b = map.border,
    list = [],
    posts = [],
    // two gates that stand together share one arch
    gates = map.targets
      .filter(t => /^gate/i.test(t.name))
      .filter((t, i, all) => !all.slice(0, i).some(q => Math.hypot(q.x - t.x, q.z - t.z) < 80)),
    k = new Kit();
  const road = (x, z) => view.roadNear(x, z, 4) < 9;
  for (let i = 0; i < b.length; i += 2) {
    const j = (i + 2) % b.length,
      dx = b[j] - b[i],
      dz = b[j + 1] - b[i + 1],
      L = Math.hypot(dx, dz),
      n = Math.max(1, Math.round(L / 10));
    for (let q = 0; q < n; q++) {
      const x = b[i] + (dx * (q + 0.5)) / n,
        z = b[i + 1] + (dz * (q + 0.5)) / n;
      if (road(x, z)) continue;
      O.position.set(x * U, 0, z * U);
      O.rotation.set(0, Math.atan2(-dz, dx), 0);
      O.scale.set(L / n / 10, 1, 1);
      O.updateMatrix();
      list.push(O.matrix.clone());
      posts.push([(x - dx / n / 2) * U, 0, (z - dz / n / 2) * U, Math.atan2(-dz, dx)]);
    }
  }
  const m = new THREE.InstancedMesh(
    mergeGeometries([block('#efe9dc', 1, 0.24, 0.05), block('#c9a275', 1, 0.03, 0.08, 0, 0.24)]),
    new THREE.MeshStandardMaterial({ vertexColors: true, roughness: 0.95, envMapIntensity: 0.5 }),
    list.length,
  );
  list.forEach((q, i) => m.setMatrixAt(i, q));
  m.castShadow = m.receiveShadow = true;
  scene.add(m);
  crowd(scene, block('#c9a275', 0.1, 0.32, 0.1), posts);
  for (const t of gates) {
    // the road at the gate says how the arch is turned
    const r = view.roadAt(t.x, t.z);
    if (!r) continue;
    k.at(
      r.x * U,
      0,
      r.z * U,
      q => {
        for (const s of [-1, 1])
          q.box(MAT.sand, 0.34, 1.35, 0.34, 0, 0, s * 1.05)
            .box(MAT.cream, 0.42, 0.08, 0.42, 0, 1.35, s * 1.05)
            .box(MAT.cream, 0.5, 0.5, 0.6, 0, 0, s * 1.6);
        q.box(MAT.cream, 0.26, 0.3, 2.5, 0, 1.43, 0)
          .box(MAT.navy, 0.3, 0.2, 1.5, 0, 1.48, 0)
          .box(MAT.sand2, 0.34, 0.06, 2.7, 0, 1.73, 0);
      },
      Math.atan2(-r.dz, r.dx),
    );
  }
  scene.add(k.build());
}
export function lake(view) {
  const c = document.createElement('canvas'),
    S = (c.width = c.height = 256),
    g = c.getContext('2d'),
    d = g.createImageData(S, S),
    w = (Math.PI * 2) / S,
    high = (x, y) =>
      Math.sin(x * w * 3 + y * w * 2) +
      Math.sin(y * w * 5 - x * w) * 0.7 +
      Math.sin(x * w * 7 + y * w * 4) * 0.4 +
      Math.sin(y * w * 11 - x * w * 6) * 0.25;
  for (let y = 0; y < S; y++)
    for (let x = 0; x < S; x++) {
      const i = (y * S + x) * 4;
      d.data[i] = 128 + (high(x + 1, y) - high(x - 1, y)) * 190;
      d.data[i + 1] = 128 + (high(x, y + 1) - high(x, y - 1)) * 190;
      d.data[i + 2] = d.data[i + 3] = 255;
    }
  g.putImageData(d, 0, 0);
  const t = new THREE.CanvasTexture(c);
  t.wrapS = t.wrapT = THREE.RepeatWrapping;
  t.repeat.set(0.07, 0.07);
  const mat = new THREE.MeshStandardMaterial({
    color: '#4f9cc0',
    roughness: 0.34,
    metalness: 0.1,
    envMapIntensity: 0.8,
    normalMap: t,
    normalScale: new THREE.Vector2(0.16, 0.16),
  });
  for (const a of view.map.areas) {
    if (a.kind !== 'water') continue;
    const s = new THREE.Shape();
    for (let i = 0; i < a.xz.length; i += 2)
      i ? s.lineTo(a.xz[i] * U, -a.xz[i + 1] * U) : s.moveTo(a.xz[i] * U, -a.xz[i + 1] * U);
    const m = new THREE.Mesh(new THREE.ShapeGeometry(s).rotateX(-Math.PI / 2), mat);
    m.position.y = 0.02;
    m.receiveShadow = true;
    view.scene.add(m);
  }
  return dt => {
    t.offset.x += dt * 0.004;
    t.offset.y += dt * 0.0025;
  };
}
// the Margalla Hills, north of the campus; they fade into the paper at their edges
export function hills(view) {
  const b = view.map.border.map(v => v * U),
    [x0, z0, x1, z1] = boxOf(b),
    soft = v => {
      const t = Math.max(0, Math.min(1, v));
      return t * t * (3 - 2 * t);
    },
    // how far north the campus goes at this x, a little smoothed
    edge = x => {
      let z = z1;
      for (let i = 0, j = b.length - 2; i < b.length; j = i, i += 2)
        if (b[i] > x !== b[j] > x) z = Math.min(z, b[i + 1] + ((b[j + 1] - b[i + 1]) * (x - b[i])) / (b[j] - b[i]));
      return z;
    },
    north = x => {
      let sum = 0;
      for (let k = -6; k <= 6; k++) sum += edge(Math.max(x0 + 1, Math.min(x1 - 1, x + k * 4)));
      return sum / 13;
    },
    side = 75,
    back = 105,
    nx = 190,
    nz = 80,
    geo = new THREE.PlaneGeometry(x1 - x0 + side * 2, z1 - z0 + back, nx, nz).rotateX(-Math.PI / 2),
    p = geo.attributes.position,
    col = new Float32Array(p.count * 4),
    ridge = (x, o) =>
      1 -
      Math.abs(Math.sin(x * 0.043 + o)) * 0.42 -
      Math.abs(Math.sin(x * 0.101 + o * 2.3)) * 0.24 -
      Math.abs(Math.sin(x * 0.23 + o * 4)) * 0.12,
    low = new THREE.Color('#a9c389'),
    mid = new THREE.Color('#6f9763'),
    top = new THREE.Color('#93a79c');
  geo.translate((x0 + x1) / 2, 0, (z0 + z1) / 2 - back / 2);
  for (let i = 0; i < p.count; i++) {
    const x = p.getX(i),
      z = p.getZ(i),
      d = north(x) - z, // how far behind the campus
      fold =
        Math.sin(x * 0.42 + d * 0.19) * 0.55 + Math.sin(x * 0.27 - d * 0.31) * 0.6 + Math.sin(x * 0.9 + d * 0.5) * 0.22,
      a = ridge(x + d * 0.5, 0.6) * Math.exp(-(((d - 27) / 11) ** 2)) * 9,
      c = ridge(x - d * 0.3, 2.1) * Math.exp(-(((d - 58) / 17) ** 2)) * 19,
      h = (Math.max(a, c) + fold * soft(d / 25) * 1.1) * soft((d - 3) / 12);
    p.setY(i, Math.max(0, h));
    C.copy(low)
      .lerp(mid, soft(h / 5))
      .lerp(top, soft((h - 8) / 11));
    C.toArray(col, i * 4);
    const beside = Math.max(x0 - x, x - x1, 0);
    col[i * 4 + 3] = soft(1.15 - beside / (side * 0.85)) * soft((d + 5) / 16) * (1 - soft((d - 60) / 20));
  }
  geo.setAttribute('color', new THREE.BufferAttribute(col, 4));
  geo.computeVertexNormals();
  const m = new THREE.Mesh(
    geo,
    new THREE.MeshStandardMaterial({ vertexColors: true, transparent: true, roughness: 1, envMapIntensity: 0.55 }),
  );
  m.position.y = -2.15;
  m.renderOrder = -1;
  view.scene.add(m);
}
