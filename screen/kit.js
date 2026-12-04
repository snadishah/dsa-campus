// A small box of building blocks. Every model on the campus is made here in code from simple
// solids, then joined into one mesh per material so that it draws fast. (First written for PAKNET.)
import * as THREE from 'three';
import { mergeGeometries } from 'three/examples/jsm/utils/BufferGeometryUtils.js';

// real materials, quietly coloured: the only strong colours on screen belong to packets
const M = (color, o = {}) => new THREE.MeshStandardMaterial({ color, roughness: 0.82, metalness: 0, envMapIntensity: 0.5, ...o });
export const MAT = {
  white: M('#f4f5f3'), cream: M('#efe4d0'), sand: M('#d9b88f'), sand2: M('#c9a275'), plaster: M('#e6e2da'), concrete: M('#b9bfc4'), dark: M('#4a5562'), black: M('#262d36', { roughness: 0.6 }),
  wood: M('#b98a5b'), wood2: M('#8f6640'), blue: M('#1c5fae'), navy: M('#0a3d7c'), dome: M('#7f95a8', { roughness: 0.5 }), steel: M('#b4bcc4', { roughness: 0.35, metalness: 0.55, envMapIntensity: 0.9 }),
  glass: M('#8fb4cf', { roughness: 0.12, metalness: 0.3, envMapIntensity: 1 }), leaf: M('#6d9a55', { roughness: 1 }), leaf2: M('#557f48', { roughness: 1 }), trunk: M('#7a5c40', { roughness: 1 }), grass: M('#a8c686', { roughness: 1 }), water: M('#7db4d0', { roughness: 0.12 }),
  road: M('#8b929a', { roughness: 1 }), line: M('#f2f3f1', { roughness: 1 }), skin: M('#c98f66'), hair: M('#2b211b'), yellow: M('#ffc93c'), orange: M('#f28c38'), red: M('#d0483c'), green: M('#3f9a63'), gown: M('#1d2f4d'), gold: M('#e0b040'), tile: M('#f7f4ee'), terracotta: M('#d79a77'), rubber: M('#39506b'), carpet: M('#c9d5e2'), teal: M('#bfe0da'), paper: M('#ffffff', { roughness: 0.9 }),
};

const V = (x, y, z) => new THREE.Vector3(x, y, z);
export class Kit {
  constructor() { this.parts = new Map(); this.stack = [new THREE.Matrix4()]; }
  // place everything made inside fn at (x, y, z), turned by ry, scaled by s
  at(x, y, z, fn, ry = 0, s = 1) { const m = new THREE.Matrix4().compose(V(x, y, z), new THREE.Quaternion().setFromAxisAngle(V(0, 1, 0), ry), V(s, s, s)); this.stack.push(this.top.clone().multiply(m)); fn(this); this.stack.pop(); return this; }
  get top() { return this.stack[this.stack.length - 1]; }
  add(mat, geo, x = 0, y = 0, z = 0, { rx = 0, ry = 0, rz = 0 } = {}) {
    let g = geo.index ? geo.toNonIndexed() : geo; for (const k of Object.keys(g.attributes)) if (k !== 'position' && k !== 'normal') g.deleteAttribute(k);
    const m = new THREE.Matrix4().compose(V(x, y, z), new THREE.Quaternion().setFromEuler(new THREE.Euler(rx, ry, rz, 'YXZ')), V(1, 1, 1)); g.applyMatrix4(this.top.clone().multiply(m));
    if (!this.parts.has(mat)) this.parts.set(mat, []); this.parts.get(mat).push(g); return this;
  }
  // a box that stands on y
  box(mat, w, h, d, x = 0, y = 0, z = 0, r) { return this.add(mat, new THREE.BoxGeometry(w, h, d), x, y + h / 2, z, r); }
  cyl(mat, r0, r1, h, x = 0, y = 0, z = 0, sides = 28, r) { return this.add(mat, new THREE.CylinderGeometry(r1, r0, h, sides), x, y + h / 2, z, r); }
  // a square block that gets narrower towards the top
  taper(mat, w0, w1, h, x = 0, y = 0, z = 0, sides = 4) { const k = Math.cos(Math.PI / sides) * 2, g = new THREE.CylinderGeometry(w1 / k, w0 / k, h, sides, 1).toNonIndexed(); g.rotateY(Math.PI / sides); g.computeVertexNormals(); return this.add(mat, g, x, y + h / 2, z); }
  // turn a list of [radius, height] round the middle: domes, pots, pillars
  lathe(mat, pts, x = 0, y = 0, z = 0, sides = 40) { return this.add(mat, new THREE.LatheGeometry(pts.map(p => new THREE.Vector2(Math.max(0, p[0]), p[1])), sides), x, y, z); }
  dome(mat, r, h, x = 0, y = 0, z = 0, { bulge = 0, tip = 0, sides = 40 } = {}) { const p = []; for (let i = 0; i <= 18; i++) { const a = i / 18 * Math.PI / 2; p.push([r * (Math.cos(a) + bulge * Math.sin(a * 2) * 0.5), h * Math.sin(a)]); } if (tip) p.push([0.004, h * 1.001], [0.004, h + tip]); return this.lathe(mat, p, x, y, z, sides); }
  ball(mat, r, x = 0, y = 0, z = 0, d = 2) { return this.add(mat, new THREE.IcosahedronGeometry(r, d), x, y, z); }
  // a flat shape with thickness; the shape is drawn in x (right) and y (up), thickness goes to +z
  slab(mat, shape, depth, x = 0, y = 0, z = 0, r) { return this.add(mat, new THREE.ExtrudeGeometry(shape, { depth, bevelEnabled: false, curveSegments: 14 }), x, y, z, r); }
  // a rod from a to b
  rod(mat, a, b, r = 0.01, sides = 8) { const A = V(...a), B = V(...b), d = B.clone().sub(A), g = new THREE.CylinderGeometry(r, r, d.length(), sides); g.applyQuaternion(new THREE.Quaternion().setFromUnitVectors(V(0, 1, 0), d.normalize())); const m = A.add(B).multiplyScalar(0.5); return this.add(mat, g, m.x, m.y, m.z); }
  tube(mat, pts, r = 0.01, sides = 8, seg = 48) { return this.add(mat, new THREE.TubeGeometry(new THREE.CatmullRomCurve3(pts.map(p => V(...p))), seg, r, sides), 0, 0, 0); }
  // flat faces from corner points
  faces(mat, list) { const p = []; for (const f of list) for (let i = 1; i < f.length - 1; i++) p.push(...f[0], ...f[i], ...f[i + 1]); const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(p, 3)); g.computeVertexNormals(); return this.add(mat, g); }
  tree(x, z, s = 1, mat = MAT.leaf, y = 0) { const r = ((x * 12.9 + z * 78.2) % 1 + 1) % 1; this.cyl(MAT.trunk, 0.012 * s, 0.009 * s, 0.1 * s, x, y, z, 6); this.ball(mat, 0.075 * s * (0.85 + r * 0.3), x, y + 0.15 * s, z, 1); return this.ball(mat, 0.05 * s, x + 0.035 * s * (r - 0.5) * 2, y + 0.205 * s, z + 0.02 * s, 1); }
  cypress(x, z, s = 1, mat = MAT.juniper, y = 0) { return this.lathe(mat, [[0, 0.27], [0.02, 0.2], [0.034, 0.12], [0.03, 0.05], [0.01, 0.03], [0.008, 0]].reverse().map(([a, b]) => [a * s, b * s]), x, y, z, 10); }

  build({ cast = true, receive = true } = {}) {
    const group = new THREE.Group();
    for (const [mat, list] of this.parts) { const m = new THREE.Mesh(mergeGeometries(list), mat); m.castShadow = cast; m.receiveShadow = receive; group.add(m); }
    this.parts.clear(); return group;
  }
}

// a doorway with a pointed (Mughal) arch, as a hole to cut out of a wall
export function archPath(w, h, x = 0, y = 0) { const p = new THREE.Path(), s = h - w * 0.62; p.moveTo(x - w / 2, y); p.lineTo(x + w / 2, y); p.lineTo(x + w / 2, y + s); p.quadraticCurveTo(x + w / 2, y + s + w * 0.36, x, y + h); p.quadraticCurveTo(x - w / 2, y + s + w * 0.36, x - w / 2, y + s); p.lineTo(x - w / 2, y); return p; }
export function polygon(pts) { const s = new THREE.Shape(); pts.forEach(([x, y], i) => (i ? s.lineTo(x, y) : s.moveTo(x, y))); s.closePath(); return s; }
export function wallShape(w0, w1, h, holes = []) { const s = polygon([[-w0 / 2, 0], [w0 / 2, 0], [w1 / 2, h], [-w1 / 2, h]]); s.holes.push(...holes); return s; }
export function roundRect(w, h, r) { const s = new THREE.Shape(), x = -w / 2, y = -h / 2; s.moveTo(x + r, y); s.lineTo(x + w - r, y); s.quadraticCurveTo(x + w, y, x + w, y + r); s.lineTo(x + w, y + h - r); s.quadraticCurveTo(x + w, y + h, x + w - r, y + h); s.lineTo(x + r, y + h); s.quadraticCurveTo(x, y + h, x, y + h - r); s.lineTo(x, y + r); s.quadraticCurveTo(x, y, x + r, y); return s; }
