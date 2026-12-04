// The campus as a model on a table: the real outlines of NUST from OpenStreetMap, 1 unit = 10 metres.
// The ground (grass, roads, water, sports grounds) is painted once, everything else stands on it.
import * as THREE from 'three';
import { mergeGeometries } from 'three/examples/jsm/utils/BufferGeometryUtils.js';
import { Kit, MAT } from './kit.js';
import { daylight } from './stage.js';
import { button, el } from './dom.js';

const U = 0.1,
  HOME = { az: 0, el: 46 };
const inside = (x, z, p) => {
  let hit = false;
  for (let i = 0, j = p.length - 2; i < p.length; j = i, i += 2)
    if (p[i + 1] > z !== p[j + 1] > z && x < ((p[j] - p[i]) * (z - p[i + 1])) / (p[j + 1] - p[i + 1]) + p[i])
      hit = !hit;
  return hit;
};
const centre = p => {
  let x = 0,
    z = 0;
  for (let i = 0; i < p.length; i += 2) {
    x += p[i];
    z += p[i + 1];
  }
  return [(x * 2) / p.length, (z * 2) / p.length];
};
const areaOf = p => {
  let a = 0;
  for (let i = 0, j = p.length - 2; i < p.length; j = i, i += 2) a += p[j] * p[i + 1] - p[i] * p[j + 1];
  return a / 2;
};

export class CampusView {
  constructor(app, map) {
    this.app = app;
    this.map = map;
    this.scene = new THREE.Scene();
    this.picks = [];
    this.signs = [];
    this.from = 1.12;
    this.ground();
    this.buildings();
    this.trees();
    this.lines();
    daylight(this.scene, app.stage.renderer, 125, [8, 0, -16], 4096);
    for (const p of map.places) this.sign(p);
  }

  /* ---------- the ground, painted on a canvas ---------- */
  ground() {
    const b = this.map.border;
    let x0 = 1e9,
      z0 = 1e9,
      x1 = -1e9,
      z1 = -1e9;
    for (let i = 0; i < b.length; i += 2) {
      x0 = Math.min(x0, b[i]);
      x1 = Math.max(x1, b[i]);
      z0 = Math.min(z0, b[i + 1]);
      z1 = Math.max(z1, b[i + 1]);
    }
    const size = Math.max(x1 - x0, z1 - z0) + 20,
      S = 4096,
      k = S / size,
      c = document.createElement('canvas');
    c.width = c.height = S;
    const g = c.getContext('2d');
    this.box = { x0: x0 - 10, z0: z0 - 10, size };
    const X = x => (x - this.box.x0) * k,
      Z = z => (z - this.box.z0) * k,
      path = (p, close = true) => {
        g.beginPath();
        for (let i = 0; i < p.length; i += 2) i ? g.lineTo(X(p[i]), Z(p[i + 1])) : g.moveTo(X(p[i]), Z(p[i + 1]));
        if (close) g.closePath();
      };
    g.fillStyle = '#b4cf92';
    g.fillRect(0, 0, S, S);
    for (let i = 0; i < 2600; i++) {
      g.fillStyle = i % 2 ? 'rgb(150 182 112 / .10)' : 'rgb(214 218 160 / .10)';
      g.beginPath();
      g.arc(Math.random() * S, Math.random() * S, 20 + Math.random() * 90, 0, 7);
      g.fill();
    }
    const paint = { trees: '#8db36f', lawn: '#9cc777', water: '#74b3d4', pitch: '#8cbf6b', parking: '#b5bcc3' };
    for (const kind of ['trees', 'lawn', 'water', 'pitch', 'parking'])
      for (const a of this.map.areas)
        if (a.kind === kind) {
          path(a.xz);
          g.fillStyle = paint[kind];
          g.fill();
          if (kind === 'water') {
            g.strokeStyle = '#e6dcb8';
            g.lineWidth = 5 * k;
            g.stroke();
            g.fill();
          }
          if (kind === 'pitch') {
            g.strokeStyle = 'rgb(255 255 255 / .75)';
            g.lineWidth = 0.9 * k;
            g.stroke();
          }
          if (kind === 'parking') {
            g.strokeStyle = '#e9ecee';
            g.lineWidth = 0.8 * k;
            g.stroke();
          }
        }
    g.lineCap = g.lineJoin = 'round';
    for (const [color, more] of [
      ['#e8e3d6', 2.6],
      ['#7f8790', 0],
    ])
      for (const r of this.map.roads) {
        if (r.size < 4 && !more) continue;
        path(r.xz, false);
        g.strokeStyle = r.size < 4 ? '#e0d2b4' : color;
        g.lineWidth = (r.size < 4 ? 2.2 : r.size * 1.15 + more) * k;
        g.stroke();
      }
    g.setLineDash([4 * k, 5 * k]);
    g.strokeStyle = 'rgb(255 255 255 / .8)';
    g.lineWidth = 0.5 * k;
    for (const r of this.map.roads)
      if (r.size >= 7) {
        path(r.xz, false);
        g.stroke();
      }
    g.setLineDash([]);
    const t = new THREE.CanvasTexture(c);
    t.colorSpace = THREE.SRGBColorSpace;
    t.anisotropy = 8;
    this.paper = { g, X, Z, k };
    const shape = new THREE.Shape();
    for (let i = 0; i < b.length; i += 2)
      i ? shape.lineTo(b[i] * U, -b[i + 1] * U) : shape.moveTo(b[i] * U, -b[i + 1] * U);
    const geo = new THREE.ExtrudeGeometry(shape, { depth: 2.2, bevelEnabled: false }),
      p = geo.attributes.position,
      uv = geo.attributes.uv;
    for (let i = 0; i < p.count; i++)
      uv.setXY(i, (p.getX(i) / U - this.box.x0) / size, 1 - (-p.getY(i) / U - this.box.z0) / size);
    geo.rotateX(-Math.PI / 2);
    geo.translate(0, -2.2, 0);
    const land = new THREE.Mesh(geo, [
      new THREE.MeshStandardMaterial({ map: t, roughness: 1, envMapIntensity: 0.45 }),
      new THREE.MeshStandardMaterial({ color: '#b99a73', roughness: 1 }),
    ]);
    land.receiveShadow = true;
    this.scene.add(land);
    const table = new THREE.Mesh(new THREE.PlaneGeometry(900, 900), new THREE.ShadowMaterial({ opacity: 0.16 }));
    table.rotation.x = -Math.PI / 2;
    table.position.y = -2.2;
    table.receiveShadow = true;
    this.scene.add(table);
  }

  /* ---------- buildings: sandstone walls with rows of windows ---------- */
  walls() {
    const c = document.createElement('canvas');
    c.width = 96;
    c.height = 96;
    const g = c.getContext('2d');
    g.fillStyle = '#ddbd94';
    g.fillRect(0, 0, 96, 96);
    g.fillStyle = '#ecd9bb';
    g.fillRect(0, 0, 96, 13);
    g.fillStyle = '#cfa97c';
    g.fillRect(0, 13, 96, 3);
    g.fillStyle = '#f0e3cd';
    g.fillRect(24, 28, 48, 50);
    g.fillStyle = '#54708a';
    g.fillRect(29, 32, 38, 42);
    g.fillStyle = '#7fa0ba';
    g.fillRect(29, 32, 38, 13);
    g.fillStyle = '#f0e3cd';
    g.fillRect(46, 32, 4, 42);
    const t = new THREE.CanvasTexture(c);
    t.wrapS = t.wrapT = THREE.RepeatWrapping;
    t.colorSpace = THREE.SRGBColorSpace;
    t.anisotropy = 4;
    return t;
  }
  buildings() {
    const side = [],
      roofs = { plain: [], learn: [] },
      taken = new Set();
    for (const p of this.map.places) {
      if (['ground', 'trail', 'shuttle', 'parking'].includes(p.id)) continue;
      let best = -1,
        d = 75;
      this.map.buildings.forEach((b, i) => {
        const [x, z] = centre(b.xz),
          e = Math.hypot(x - p.x, z - p.z);
        if (e < d) {
          d = e;
          best = i;
        }
      });
      if (best >= 0) {
        taken.add(best);
        this.map.buildings[best].place = p;
      }
    }
    this.map.buildings.forEach((b, i) => {
      const xz = b.xz,
        big = Math.abs(areaOf(xz)),
        n = xz.length / 2,
        floors = b.size > 6 ? 4 : b.size || (big > 900 ? 3 : big > 250 ? 2 : 1),
        h = floors * 0.62 + 0.12,
        flip = areaOf(xz) > 0;
      b.h = h;
      const pos = [],
        nor = [],
        uv = [];
      for (let k = 0; k < n; k++) {
        const a = flip ? k : (k + 1) % n,
          q = flip ? (k + 1) % n : k,
          ax = xz[a * 2] * U,
          az = xz[a * 2 + 1] * U,
          bx = xz[q * 2] * U,
          bz = xz[q * 2 + 1] * U,
          L = Math.hypot(bx - ax, bz - az),
          nx = (bz - az) / L,
          nz = -(bx - ax) / L,
          w = Math.max(1, Math.round(L / 0.62));
        if (L < 0.05) continue;
        for (const [x, y, z, u, v] of [
          [ax, 0, az, 0, 0],
          [ax, h, az, 0, floors],
          [bx, h, bz, w, floors],
          [ax, 0, az, 0, 0],
          [bx, h, bz, w, floors],
          [bx, 0, bz, w, 0],
        ]) {
          pos.push(x, y, z);
          nor.push(nx, 0, nz);
          uv.push(u, v);
        }
      }
      const g = new THREE.BufferGeometry();
      g.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3));
      g.setAttribute('normal', new THREE.Float32BufferAttribute(nor, 3));
      g.setAttribute('uv', new THREE.Float32BufferAttribute(uv, 2));
      side.push(g);
      const s = new THREE.Shape();
      for (let k = 0; k < n; k++)
        k ? s.lineTo(xz[k * 2] * U, -xz[k * 2 + 1] * U) : s.moveTo(xz[k * 2] * U, -xz[k * 2 + 1] * U);
      const r = new THREE.ExtrudeGeometry(s, { depth: 0.1, bevelEnabled: false });
      r.rotateX(-Math.PI / 2);
      r.translate(0, h, 0);
      (taken.has(i) ? roofs.learn : roofs.plain).push(r);
      if (b.place) {
        const m = new THREE.Mesh(new THREE.BoxGeometry(1, 1, 1), new THREE.MeshBasicMaterial({ visible: false })),
          [x, z] = centre(xz);
        m.scale.set(Math.max(4, Math.sqrt(big) * U * 1.2), h * 2 + 1, Math.max(4, Math.sqrt(big) * U * 1.2));
        m.position.set(x * U, h / 2, z * U);
        m.userData = { click: () => this.app.enter(b.place.id), place: b.place };
        this.scene.add(m);
        this.picks.push(m);
        b.place.x = x;
        b.place.z = z;
        b.place.h = h;
      }
    });
    const add = (g, m) => {
      const q = new THREE.Mesh(mergeGeometries(g), m);
      q.castShadow = q.receiveShadow = true;
      this.scene.add(q);
    };
    const wall = new THREE.MeshStandardMaterial({
      map: this.walls(),
      roughness: 0.9,
      envMapIntensity: 0.5,
      side: THREE.DoubleSide,
    });
    add(side, wall);
    add(roofs.plain, new THREE.MeshStandardMaterial({ color: '#e7d3b4', roughness: 0.95, envMapIntensity: 0.5 }));
    add(roofs.learn, new THREE.MeshStandardMaterial({ color: '#2a6fba', roughness: 0.75, envMapIntensity: 0.6 }));
    // the buildings that everybody knows
    const k = new Kit(),
      of = name => this.map.buildings.find(b => b.name === name),
      mid = b => centre(b.xz).map(v => v * U);
    const office = of('NUST Main Office');
    if (office) {
      const [x, z] = mid(office),
        h = office.h;
      k.cyl(MAT.cream, 1.55, 1.55, 0.55, x, h, z, 32)
        .cyl(MAT.sand2, 1.65, 1.65, 0.1, x, h + 0.55, z, 32)
        .dome(MAT.dome, 1.5, 1.35, x, h + 0.65, z, { tip: 0.4 });
    }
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
    const hall = of('NUST Auditorium');
    if (hall) {
      const [x, z] = mid(hall);
      k.cyl(MAT.cream, 1.5, 1.2, 0.5, x, hall.h, z, 32);
    }
    const bus = k.build();
    this.scene.add(bus);
  }

  /* ---------- trees, where the map has no road, house or sports ground ---------- */
  trees() {
    const { g, X, Z, k } = this.paper,
      S = 4096,
      data = g.getImageData(0, 0, S, S).data,
      green = (x, z) => {
        const i = (Math.round(Z(z)) * S + Math.round(X(x))) * 4,
          r = data[i],
          q = data[i + 1],
          b = data[i + 2];
        return q > r + 14 && q > b + 40;
      };
    void k;
    const houses = this.map.buildings.map(b => ({ c: centre(b.xz), r: Math.sqrt(Math.abs(areaOf(b.xz))) * 0.85 + 3 })),
      ok = (x, z) =>
        inside(x, z, this.map.border) &&
        green(x, z) &&
        green(x + 4, z) &&
        green(x - 4, z) &&
        green(x, z + 4) &&
        green(x, z - 4) &&
        !houses.some(h => Math.hypot(h.c[0] - x, h.c[1] - z) < h.r) &&
        !this.map.areas.some(a => a.kind === 'pitch' && inside(x, z, a.xz));
    const spots = [],
      rnd = (
        s => () =>
          (s = (s * 16807) % 2147483647) / 2147483647
      )(42);
    for (const a of this.map.areas)
      if (a.kind === 'trees') {
        let x0 = 1e9,
          z0 = 1e9,
          x1 = -1e9,
          z1 = -1e9;
        for (let i = 0; i < a.xz.length; i += 2) {
          x0 = Math.min(x0, a.xz[i]);
          x1 = Math.max(x1, a.xz[i]);
          z0 = Math.min(z0, a.xz[i + 1]);
          z1 = Math.max(z1, a.xz[i + 1]);
        }
        for (let n = Math.min(900, ((x1 - x0) * (z1 - z0)) / 620); n > 0; n--) {
          const x = x0 + rnd() * (x1 - x0),
            z = z0 + rnd() * (z1 - z0);
          if (inside(x, z, a.xz) && ok(x, z)) spots.push([x, z, 0.75 + rnd() * 0.6]);
        }
      }
    for (const r of this.map.roads)
      if (r.size >= 7)
        for (let i = 2; i < r.xz.length; i += 2) {
          const ax = r.xz[i - 2],
            az = r.xz[i - 1],
            bx = r.xz[i],
            bz = r.xz[i + 1],
            L = Math.hypot(bx - ax, bz - az);
          for (let d = 8; d < L; d += 24)
            for (const s of [-1, 1]) {
              const x = ax + ((bx - ax) * d) / L - ((bz - az) / L) * s * 11,
                z = az + ((bz - az) * d) / L + ((bx - ax) / L) * s * 11;
              if (ok(x, z)) spots.push([x, z, 0.65 + rnd() * 0.35]);
            }
        }
    for (let i = 0; i < 1500; i++) {
      const x = -900 + rnd() * 2100,
        z = -600 + rnd() * 1500;
      if (ok(x, z)) spots.push([x, z, 0.5 + rnd() * 0.6]);
    }
    const trunk = new THREE.CylinderGeometry(0.07, 0.1, 0.6, 5).toNonIndexed(),
      crown = new THREE.IcosahedronGeometry(0.5, 1);
    trunk.translate(0, 0.3, 0);
    crown.scale(1, 1.1, 1);
    crown.translate(0, 0.95, 0);
    const tint = (g2, c) => {
      const q = new THREE.Color(c),
        a = new Float32Array(g2.attributes.position.count * 3);
      for (let i = 0; i < a.length; i += 3) q.toArray(a, i);
      g2.setAttribute('color', new THREE.BufferAttribute(a, 3));
      g2.deleteAttribute('uv');
      return g2;
    };
    const m = new THREE.InstancedMesh(
        mergeGeometries([tint(trunk, '#7a5c40'), tint(crown, '#ffffff')]),
        new THREE.MeshStandardMaterial({ vertexColors: true, roughness: 1, envMapIntensity: 0.4 }),
        spots.length,
      ),
      o = new THREE.Object3D(),
      col = new THREE.Color();
    m.castShadow = true;
    spots.forEach(([x, z, s], i) => {
      o.position.set(x * U, 0, z * U);
      o.rotation.y = i;
      o.scale.setScalar(s * 1.15);
      o.updateMatrix();
      m.setMatrixAt(i, o.matrix);
      m.setColorAt(i, col.set(['#7aa65a', '#6b9950', '#88b266', '#5f8d4b'][i % 4]));
    });
    this.scene.add(m);
  }

  /* ---------- the way that the engine finds ---------- */
  lines() {
    const mat = (color, o) =>
      new THREE.MeshBasicMaterial({
        color,
        transparent: true,
        opacity: o,
        depthWrite: false,
        side: THREE.DoubleSide,
        toneMapped: false,
      });
    const mk = (color, o, order) => {
      const m = new THREE.Mesh(new THREE.BufferGeometry(), mat(color, o));
      m.renderOrder = order;
      m.frustumCulled = false;
      m.visible = false;
      this.scene.add(m);
      return m;
    };
    this.seen = mk('#3b8be0', 0.75, 2);
    this.edge = mk('#0a2f61', 1, 3);
    this.way = mk('#ffc93c', 1, 4);
    this.seen.position.y = 0.05;
    this.edge.position.y = 0.07;
    this.way.position.y = 0.09;
    const k = new Kit();
    k.box(MAT.navy, 1.5, 0.75, 0.7, 0, 0.18, 0)
      .box(MAT.glass, 1.36, 0.28, 0.74, 0, 0.5, 0)
      .box(MAT.white, 1.5, 0.08, 0.7, 0, 0.93, 0);
    for (const x of [-0.45, 0.45])
      for (const z of [-0.3, 0.3]) k.cyl(MAT.black, 0.16, 0.16, 0.1, x, 0.1, z, 12, { rx: Math.PI / 2 });
    this.bus = k.build();
    this.bus.scale.setScalar(1.5);
    this.bus.visible = false;
    this.scene.add(this.bus);
  }
  ribbon(mesh, pieces, w) {
    const p = [];
    for (const [ax, az, bx, bz] of pieces) {
      const L = Math.hypot(bx - ax, bz - az) || 1,
        nx = ((-(bz - az) / L) * w) / 2,
        nz = (((bx - ax) / L) * w) / 2,
        ex = ((bx - ax) / L) * w * 0.28,
        ez = ((bz - az) / L) * w * 0.28;
      p.push(
        ax + nx - ex,
        0,
        az + nz - ez,
        bx + nx + ex,
        0,
        bz + nz + ez,
        bx - nx + ex,
        0,
        bz - nz + ez,
        ax + nx - ex,
        0,
        az + nz - ez,
        bx - nx + ex,
        0,
        bz - nz + ez,
        ax - nx - ex,
        0,
        az - nz - ez,
      );
    }
    mesh.geometry.dispose();
    mesh.geometry = new THREE.BufferGeometry();
    mesh.geometry.setAttribute('position', new THREE.Float32BufferAttribute(p, 3));
    mesh.geometry.setDrawRange(0, 0);
    mesh.visible = true;
  }
  // first the crossings that were looked at, then the way itself with a bus on it
  travel(route, done) {
    const c = this.map.corners,
      P = i => [c[i * 2] * U, c[i * 2 + 1] * U],
      looked = [];
    for (let i = 0; i < route.seen.length; i += 2)
      if (route.seen[i] >= 0) looked.push([...P(route.seen[i]), ...P(route.seen[i + 1])]);
    const steps = [];
    let total = 0;
    for (let i = 1; i < route.path.length; i++) {
      const s = [...P(route.path[i - 1]), ...P(route.path[i])];
      steps.push(s);
      total += Math.hypot(s[2] - s[0], s[3] - s[1]);
    }
    this.ribbon(this.seen, looked, 0.7);
    this.ribbon(this.edge, steps, 1.5);
    this.ribbon(this.way, steps, 0.9);
    this.bus.visible = false;
    this.trip = {
      t: 0,
      looked: looked.length,
      steps,
      total,
      done,
      scan: Math.min(3.2, 0.5 + looked.length / 260),
      drive: Math.min(4.5, 1.4 + total / 45),
    };
  }
  clear() {
    this.trip = null;
    for (const m of [this.seen, this.edge, this.way, this.bus]) m.visible = false;
  }
  drive(dt) {
    const t = this.trip;
    if (!t) return;
    t.t += dt;
    const a = Math.min(1, t.t / t.scan),
      b = Math.max(0, Math.min(1, (t.t - t.scan) / t.drive));
    this.seen.geometry.setDrawRange(0, Math.floor(a * t.looked) * 6);
    if (a < 1) return;
    const far = t.total * (b < 0.5 ? 2 * b * b : 1 - (-2 * b + 2) ** 2 / 2);
    let d = 0,
      n = 0;
    for (const s of t.steps) {
      const L = Math.hypot(s[2] - s[0], s[3] - s[1]);
      if (d + L >= far || n === t.steps.length - 1) {
        const k = Math.min(1, (far - d) / (L || 1));
        this.bus.position.set(s[0] + (s[2] - s[0]) * k, 0.1, s[1] + (s[3] - s[1]) * k);
        this.bus.rotation.y = Math.atan2(-(s[3] - s[1]), s[2] - s[0]);
        break;
      }
      d += L;
      n++;
    }
    this.bus.visible = true;
    this.edge.geometry.setDrawRange(0, t.steps.length * 6);
    this.way.geometry.setDrawRange(0, t.steps.length * 6);
    if (b >= 1 && t.done) {
      const f = t.done;
      t.done = null;
      f();
    }
  }

  /* ---------- signs ---------- */
  sign(p) {
    const e = button('sign', [el('b', '', p.name), el('small', '', p.learn)], () => this.app.enter(p.id));
    this.signs.push({ p, e, w: 0, h: 0 });
  }
  enter(stage) {
    this.stage = stage;
    for (const s of this.signs) {
      stage.tags.append(s.e);
      s.w = 0;
      s.on = null;
    }
  }
  pose(stage) {
    const V = (x, z, y = 0) => new THREE.Vector3(x, y, z),
      start = document.body.classList.contains('starting');
    return stage.fit(
      start
        ? [V(-88, -55), V(88, -70), V(-70, 60), V(75, 45)]
        : [V(-75, -62, 3), V(79, -62, 3), V(-66, 38), V(79, 24), V(82, -20, 2), V(-76, 10, 2)],
      HOME.az,
      HOME.el,
      start ? 1.02 : 0.97,
    );
  }
  hover(h) {
    this.hot = h?.userData.place || null;
  }
  update(dt, S) {
    this.turning = document.body.classList.contains('starting');
    this.drive(dt);
    const taken = this.app.furniture(),
      hits = r =>
        taken.some(t => r.x < t.x + t.w + 3 && t.x < r.x + r.w + 3 && r.y < t.y + t.h + 3 && t.y < r.y + r.h + 3);
    for (const s of this.signs) {
      if (!s.w) {
        s.w = s.e.offsetWidth;
        s.h = s.e.offsetHeight;
      }
      const q = S.project(s.p.x * U, (s.p.h || 0) + 0.6, s.p.z * U),
        g = 8;
      let put = null;
      const sides = [
          [-s.w / 2, -s.h - g],
          [g + 6, -s.h / 2],
          [-s.w - g - 6, -s.h / 2],
          [-s.w / 2, g + 10],
          [g, -s.h - g],
          [-s.w - g, -s.h - g],
          [g, g],
          [-s.w - g, g],
          [-s.w / 2, -s.h - 34],
          [-s.w / 2, 34],
          [30, -s.h - 24],
          [-s.w - 30, -s.h - 24],
        ],
        order = s.k != null ? [s.k, ...sides.keys()] : [...sides.keys()];
      for (const k of order) {
        const r = { x: q.x + sides[k][0], y: q.y + sides[k][1], w: s.w, h: s.h };
        if (r.x < 6 || r.y < 6 || r.x + r.w > S.W - 6 || r.y + r.h > S.H - 6 || hits(r)) continue;
        put = r;
        s.k = k;
        break;
      }
      const on = !!put;
      if (on) {
        taken.push(put);
        s.e.style.transform = `translate(${Math.round(put.x)}px,${Math.round(put.y)}px)`;
      }
      if (on !== s.on) {
        s.on = on;
        s.e.style.visibility = on ? 'visible' : 'hidden';
      }
      s.e.classList.toggle('hot', this.hot === s.p);
    }
  }
}
