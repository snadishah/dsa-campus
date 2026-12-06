// The stage: one picture on the whole window. It shows a view (the campus, or the floor of one
// place), moves the camera, puts the labels in their places and finds out what you point at.
import * as THREE from 'three';

const both = t => (t < 0.5 ? 4 * t ** 3 : 1 - (-2 * t + 2) ** 3 / 2);
const calm = matchMedia('(prefers-reduced-motion: reduce)');
const rad = d => (d * Math.PI) / 180;

export class Stage {
  constructor(box) {
    this.box = box;
    const r = (this.renderer = new THREE.WebGLRenderer({
      antialias: true,
      alpha: true,
      powerPreference: 'high-performance',
    }));
    r.toneMapping = THREE.LinearToneMapping;
    r.toneMappingExposure = 0.74;
    r.shadowMap.enabled = true;
    r.shadowMap.type = THREE.PCFSoftShadowMap;
    this.sharp = Math.min(devicePixelRatio, 2);
    r.setPixelRatio(this.sharp);
    this.old = document.createElement('canvas');
    this.old.className = 'old';
    this.tags = document.createElement('div');
    this.tags.className = 'tags';
    box.append(r.domElement, this.old, this.tags);
    this.cam = new THREE.PerspectiveCamera(26, 1, 1, 900);
    this.ray = new THREE.Raycaster();
    this.inset = { left: 0, right: 0, top: 70, bottom: 110 };
    this.shown = { ...this.inset };
    this.drag = { az: 0, el: 0, taz: 0, tel: 0 };
    this.pan = { x: 0, z: 0 }; // where you moved the map to, on the ground
    this.tpan = { x: 0, z: 0 };
    this.ground = new THREE.Plane(new THREE.Vector3(0, 1, 0), 0);
    this.slow = { t: 0, n: 0 };
    this.last = performance.now();
    addEventListener('resize', () => this.size());
    this.size();
    this.mouse();
    const loop = now => {
      requestAnimationFrame(loop);
      this.frame(now);
    };
    requestAnimationFrame(loop);
  }
  size() {
    this.W = innerWidth;
    this.H = innerHeight;
    this.renderer.setSize(this.W, this.H);
    this.aim();
    if (this.view) this.look(this.view.pose(this), 0, true);
  }
  // the free part of the window, where nothing lies over the picture
  get free() {
    const i = this.inset;
    return { w: this.W - i.left - i.right, h: this.H - i.top - i.bottom };
  }
  setInset(i, secs = 0.5) {
    const to = { ...this.inset, ...i };
    if (Object.keys(to).every(k => to[k] === this.inset[k])) return;
    this.inset = to;
    this.insetMove = { from: { ...this.shown }, t: 0, secs: calm.matches ? 0.01 : secs };
    if (this.view) this.look(this.view.pose(this), secs, true);
  }
  aim() {
    const i = this.shown;
    this.cam.aspect = this.W / this.H;
    this.cam.setViewOffset(this.W, this.H, (i.right - i.left) / 2, (i.bottom - i.top) / 2, this.W, this.H);
  }

  // a new view fades in over a photo of the old one
  show(view) {
    if (this.view) {
      this.render();
      const c = this.old,
        g = this.renderer.domElement;
      c.width = g.width;
      c.height = g.height;
      c.getContext('2d').drawImage(g, 0, 0);
      c.style.transition = 'none';
      c.style.opacity = 1;
      void c.offsetWidth;
      c.style.transition = 'opacity .45s ease-out';
      c.style.opacity = 0;
      this.view.leave?.();
    }
    this.view = view;
    this.tags.textContent = '';
    this.drag = { az: 0, el: 0, taz: 0, tel: 0 };
    this.pan = { x: 0, z: 0 };
    this.tpan = { x: 0, z: 0 };
    this.zoom = this.zoomed = 1;
    view.enter(this);
    this.renderer.shadowMap.needsUpdate = true;
    const end = view.pose(this);
    this.at = { ...end, dist: end.dist * (view.from || 1.2) };
    this.look(end, 0.9);
  }
  // keep: the window changed size, so your own zoom and position stay
  look(to, secs = 0.9, keep = false) {
    if (!keep && this.at && (this.pan.x || this.pan.z || this.zoomed !== 1)) {
      // what you moved becomes part of the start of the flight, so nothing jumps
      this.at = { ...this.at, x: this.at.x + this.pan.x, z: this.at.z + this.pan.z, dist: this.at.dist * this.zoomed };
      this.pan = { x: 0, z: 0 };
      this.tpan = { x: 0, z: 0 };
      this.zoom = this.zoomed = 1;
    }
    if (!secs || !this.at || calm.matches) {
      this.at = { ...to };
      this.move = null;
      return Promise.resolve();
    }
    return new Promise(done => {
      this.move?.done();
      this.move = { from: { ...this.at }, to: { ...to }, t: 0, secs, done };
    });
  }

  // the camera distance at which all points fit into the free part of the window
  fit(points, az, el, margin = 0.94) {
    const c = new THREE.Vector3(),
      box = new THREE.Box3().setFromPoints(points),
      mid = box.getCenter(new THREE.Vector3()),
      f = this.free,
      tan = Math.tan(rad(this.cam.fov / 2)),
      dir = this.dir(az, el);
    const right = new THREE.Vector3(Math.cos(rad(az)), 0, -Math.sin(rad(az))),
      up = new THREE.Vector3().crossVectors(dir, right);
    let dist = 4;
    const sx = (f.w / this.H) * tan * margin,
      sy = (f.h / this.H) * tan * margin;
    for (let round = 0; round < 8; round++) {
      let need = 0,
        x0 = 1e9,
        x1 = -1e9,
        y0 = 1e9,
        y1 = -1e9;
      for (const p of points) {
        c.copy(p).sub(mid);
        need = Math.max(need, c.dot(dir) + Math.abs(c.dot(right)) / sx, c.dot(dir) + Math.abs(c.dot(up)) / sy);
      }
      dist = need;
      for (const p of points) {
        c.copy(p).sub(mid);
        const k = 1 / (dist - c.dot(dir));
        x0 = Math.min(x0, c.dot(right) * k);
        x1 = Math.max(x1, c.dot(right) * k);
        y0 = Math.min(y0, c.dot(up) * k);
        y1 = Math.max(y1, c.dot(up) * k);
      }
      mid.addScaledVector(right, ((x0 + x1) / 2) * dist * 0.8).addScaledVector(up, ((y0 + y1) / 2) * dist * 0.8);
    }
    return { x: mid.x, y: mid.y, z: mid.z, dist, az, el };
  }
  dir(az, el) {
    return new THREE.Vector3(
      Math.sin(rad(az)) * Math.cos(rad(el)),
      Math.sin(rad(el)),
      Math.cos(rad(az)) * Math.cos(rad(el)),
    );
  }
  project(x, y, z) {
    const v = (this.v ||= new THREE.Vector3());
    v.set(x, y, z).project(this.cam);
    return { x: ((v.x + 1) / 2) * this.W, y: ((1 - v.y) / 2) * this.H, z: v.z };
  }

  // on the map: drag moves it, the right button (or Shift) turns it, the wheel zooms where you point.
  // inside a place: drag turns it, the wheel zooms.
  mouse() {
    const c = this.renderer.domElement;
    let down = null;
    c.addEventListener('contextmenu', e => e.preventDefault());
    c.addEventListener('pointermove', e => {
      this.ptr = { x: e.clientX, y: e.clientY };
      if (!down) return;
      const dx = e.clientX - down.x,
        dy = e.clientY - down.y;
      if (Math.hypot(dx, dy) > 5) down.moved = true;
      if (!down.moved) return;
      if (down.pan) {
        this.slide(e.clientX - down.lx, e.clientY - down.ly);
        down.lx = e.clientX;
        down.ly = e.clientY;
      } else {
        const wide = this.view?.roam ? 180 : 50;
        this.drag.taz = Math.max(-wide, Math.min(wide, down.az - dx * 0.16));
        this.drag.tel = Math.max(-22, Math.min(26, down.el + dy * 0.11));
      }
    });
    c.addEventListener('pointerdown', e => {
      down = {
        x: e.clientX,
        y: e.clientY,
        lx: e.clientX,
        ly: e.clientY,
        az: this.drag.taz,
        el: this.drag.tel,
        pan: !!this.view?.roam && e.button === 0 && !e.shiftKey && !document.body.classList.contains('starting'),
      };
      c.setPointerCapture(e.pointerId);
      if (down.pan) c.style.cursor = 'grabbing';
    });
    c.addEventListener('pointerup', e => {
      const d = down;
      down = null;
      c.style.cursor = 'grab';
      if (d && !d.moved && e.button === 0) {
        const h = this.hit(e.clientX, e.clientY);
        if (h) h.userData.click();
        else this.onNothing?.();
      }
    });
    c.addEventListener('pointerleave', () => {
      this.ptr = null;
    });
    c.addEventListener(
      'wheel',
      e => {
        e.preventDefault();
        if (document.body.classList.contains('starting')) return;
        this.zoomBy(Math.exp(e.deltaY * (e.ctrlKey ? 0.01 : 0.0014)), e.clientX, e.clientY);
      },
      { passive: false },
    );
  }
  // k > 1 goes further away. On the map the point under the mouse stays where it is.
  zoomBy(k, x = this.W / 2, y = this.H / 2) {
    const roam = this.view?.roam,
      z = Math.max(roam ? 0.1 : 0.45, Math.min(roam ? 1.35 : 1.25, (this.zoom || 1) * k));
    if (!roam || !this.at) {
      this.zoom = z;
      return;
    }
    const before = this.under(x, y);
    this.zoom = this.zoomed = z;
    this.pan = { ...this.tpan };
    this.place();
    const after = this.under(x, y);
    if (before && after) {
      this.tpan.x += before.x - after.x;
      this.tpan.z += before.z - after.z;
      this.keepIn();
      this.pan = { ...this.tpan };
    }
  }
  // moves the map with the mouse: one pixel is this much ground at the middle of the picture
  slide(dx, dy) {
    const p = this.at,
      az = rad(p.az + this.drag.az),
      el = rad(Math.max(12, Math.min(86, p.el + this.drag.el))),
      k = (2 * p.dist * this.zoomed * Math.tan(rad(this.cam.fov / 2))) / this.H;
    this.tpan.x += (-Math.cos(az) * dx - (Math.sin(az) * dy) / Math.sin(el)) * k;
    this.tpan.z += (Math.sin(az) * dx - (Math.cos(az) * dy) / Math.sin(el)) * k;
    this.keepIn();
  }
  keepIn() {
    const m = this.view?.roam || 0;
    this.tpan.x = Math.max(-m, Math.min(m, this.tpan.x));
    this.tpan.z = Math.max(-m, Math.min(m, this.tpan.z));
  }
  // the point of the ground under the mouse
  under(x, y) {
    this.ray.setFromCamera(new THREE.Vector2((x / this.W) * 2 - 1, 1 - (y / this.H) * 2), this.cam);
    return this.ray.ray.intersectPlane(this.ground, new THREE.Vector3());
  }
  // back to where the view started
  reset() {
    this.drag.taz = this.drag.tel = 0;
    this.tpan = { x: 0, z: 0 };
    this.zoom = 1;
  }
  hit(x, y) {
    if (!this.view?.picks?.length) return null;
    this.ray.setFromCamera(new THREE.Vector2((x / this.W) * 2 - 1, 1 - (y / this.H) * 2), this.cam);
    return this.ray.intersectObjects(this.view.picks, false)[0]?.object || null;
  }

  frame(now) {
    const dt = Math.min(0.05, (now - this.last) / 1000);
    this.last = now;
    if (!this.view) return;
    if (this.rest) return; // the plain view covers it
    const s = this.slow;
    s.t += dt;
    if (++s.n >= 60) {
      if (s.t / s.n > 0.027 && this.sharp > 1 && !document.hidden) {
        this.sharp = Math.max(1, this.sharp - 0.35);
        this.renderer.setPixelRatio(this.sharp);
      }
      s.t = s.n = 0;
    } // slow laptop: a little less sharp
    this.step(dt);
  }
  step(dt) {
    const m = this.move;
    if (m) {
      m.t = Math.min(1, m.t + dt / m.secs);
      const k = both(m.t);
      for (const q in m.to) this.at[q] = m.from[q] + (m.to[q] - m.from[q]) * k;
      if (m.t >= 1) {
        this.move = null;
        m.done();
      }
    }
    const i = this.insetMove;
    if (i) {
      i.t = Math.min(1, i.t + dt / i.secs);
      for (const q in this.inset) this.shown[q] = i.from[q] + (this.inset[q] - i.from[q]) * both(i.t);
      if (i.t >= 1) this.insetMove = null;
    }
    const d = this.drag;
    d.az += (d.taz - d.az) * Math.min(1, dt * 9);
    d.el += (d.tel - d.el) * Math.min(1, dt * 9);
    this.zoomed = (this.zoomed || 1) + ((this.zoom || 1) - (this.zoomed || 1)) * Math.min(1, dt * 9);
    this.pan.x += (this.tpan.x - this.pan.x) * Math.min(1, dt * 12);
    this.pan.z += (this.tpan.z - this.pan.z) * Math.min(1, dt * 12);
    if (this.view.turning && !calm.matches) d.taz = d.az = Math.sin((this.sway = (this.sway || 0) + dt * 0.07)) * 13;
    this.place();
    const h = this.ptr && !this.move ? this.hit(this.ptr.x, this.ptr.y) : null;
    if (this.renderer.domElement.style.cursor !== 'grabbing' || !this.ptr)
      this.renderer.domElement.style.cursor = h ? 'pointer' : 'grab';
    this.view.hover?.(h);
    this.view.update(dt, this);
    this.render();
  }
  // the camera, from where it looks, your turning, your zoom and where you moved the map
  place() {
    const p = this.at,
      d = this.drag,
      el = Math.max(this.view.turning ? 7 : 12, Math.min(86, p.el + d.el)),
      az = p.az + d.az,
      x = p.x + this.pan.x,
      z = p.z + this.pan.z;
    this.cam.position.copy(this.dir(az, el)).multiplyScalar(p.dist * this.zoomed);
    this.cam.position.x += x;
    this.cam.position.y += p.y;
    this.cam.position.z += z;
    this.cam.lookAt(x, p.y, z);
    this.aim();
    this.cam.updateMatrixWorld();
  }
  render() {
    this.renderer.render(this.view.scene, this.cam);
  }
}

// soft light from the whole sky and one sun from the north-west, the same in every view
let sky = null;
export function daylight(scene, renderer, size, middle = [0, 0, 0], map = 2048) {
  if (!sky) {
    const s = new THREE.Scene(),
      panel = (color, power, w, h, x, y, z) => {
        const m = new THREE.Mesh(
          new THREE.PlaneGeometry(w, h),
          new THREE.MeshBasicMaterial({ color: new THREE.Color(color).multiplyScalar(power), side: THREE.DoubleSide }),
        );
        m.position.set(x, y, z);
        m.lookAt(0, 0, 0);
        s.add(m);
      };
    s.background = new THREE.Color('#cbd5de');
    panel('#ffffff', 5.5, 12, 12, -7, 12, -2);
    panel('#eaf3ff', 2.2, 16, 8, 10, 6, 8);
    panel('#ffffff', 2, 10, 6, 0, 4, -14);
    panel('#c4c2b6', 0.7, 40, 40, 0, -8, 0);
    const g = new THREE.PMREMGenerator(renderer);
    sky = g.fromScene(s, 0.03).texture;
    g.dispose();
  }
  scene.environment = sky;
  const sun = new THREE.DirectionalLight('#fff0d8', 3.2),
    t = new THREE.Vector3(...middle);
  sun.position
    .set(-0.6, 1.1, 0.5)
    .multiplyScalar(size * 2)
    .add(t);
  sun.target.position.copy(t);
  sun.castShadow = true;
  Object.assign(sun.shadow, { radius: 3, bias: -0.0005, normalBias: (0.02 * size) / 12 });
  sun.shadow.mapSize.set(map, map);
  const c = sun.shadow.camera;
  c.left = c.bottom = -size;
  c.right = c.top = size;
  c.near = size * 0.2;
  c.far = size * 5;
  scene.add(sun, sun.target);
  return sun;
}
