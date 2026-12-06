// DSA Campus, the screen. One picture, one bar at the bottom, one panel at a time.
import './style.css';
import { $, add, button, el, icon, rich, saved, save } from './dom.js';
import { engine, ready } from './engine.js';
import { Stage } from './stage.js';
import { CampusView } from './campus.js';
import { FloorView } from './floor.js';
import { CodePanel } from './code.js';
import { Player } from './place.js';
import { Game } from './play.js';
import { builtPage, closePage, exercisesPage, levelsPage, speedPage, vivaPage } from './pages.js';
import { STARTERS } from './starters.js';
import { Board } from './board.js';
import { Explain, readTopics } from './explain.js';
import { Task } from './task.js';
import { Start } from './start.js';
import { algorithmsPage, header, markHeader, nameOf, parentOf, structuresPage } from './nav.js';
import { bigoPage, comparePage, racePage, searchRacePage } from './compare.js';

const HEAD = 56, // the bar at the top
  body = document.body,
  WAYS = [
    ['Dijkstra', 'looks in all directions, nearest first'],
    ['A*', 'the same, but it prefers crossings that lie towards the goal'],
    ['BFS', 'finds the way with the fewest crossings, which is not always the shortest'],
  ];

class App {
  constructor() {
    this.bar = $('#bar');
    // when the bar, a panel, the name or the tabs change size (longer text, class mode, a panel that
    // grows after the other one closed), everything is placed again so that nothing covers anything
    const watch = new ResizeObserver(() => this.code && this.explain && this.layout());
    for (const q of ['#bar', '#panel', '#explain', '#crumbs', '#tabs']) watch.observe($(q));
    this.starters = STARTERS;
    this.stage = new Stage($('#stage'));
    this.map = engine.campus();
    const L = engine.lessons();
    this.lessons = L.lessons;
    this.order = L.order;
    this.levels = L.levels;
    this.topics = readTopics(L.explain);
    this.exercises = engine.exercises();
    this.tours = {};
    let t = null;
    for (const line of L.tours.split('\n')) {
      const s = line.trim();
      if (!s || s[0] === '#') continue;
      if (s[0] === '@') t = this.tours[s.slice(1)] = [];
      else if (s[0] === '>') {
        const k = s.indexOf(' | ');
        t.push({ call: s.slice(1, k).trim(), text: s.slice(k + 3) });
      } else t.push({ text: s });
    }
    for (const p of this.map.places)
      p.levels.forEach(l => {
        this.levels[l].place = p.id;
        this.levels[l].lesson = LESSON_OF[l];
      });
    this.campus = new CampusView(this, this.map);
    this.explain = new Explain(this);
    this.board = new Board();
    this.board.onTurn = () => this.flat && this.player.step && this.picture(this.player.step, 0.6);
    this.code = new CodePanel(this);
    this.player = new Player(this);
    this.grips();
    this.game = new Game(this);
    this.way = { from: this.target('Gate 1'), to: this.target('SEECS'), how: 0 };
    this.search();
    this.trail = []; // the screens you came through, for Back
    header(this);
    const at = location.hash.slice(1).split('/')[0];
    if (at !== 'play' && !this.place(at)) this.stage.show(this.campus);
    this.start = new Start(this);
    this.stage.onNothing = () => {
      this.closePop();
      if (document.activeElement !== body) document.activeElement?.blur?.();
    };
    addEventListener('hashchange', () => this.route());
    addEventListener('keydown', e => this.key(e));
    addEventListener(
      'pointerdown',
      e => {
        if (!$('#pop').hidden && !$('#pop').contains(e.target) && !this.popFrom?.contains(e.target)) this.closePop();
      },
      true,
    );
    addEventListener('resize', () => {
      this.closePop();
      this.layout();
      if (this.playing == null && this.code.lesson && !this.task) this.player.controls();
    });
    this.route();
  }
  place(id) {
    return this.map.places.find(p => p.id === id);
  }
  placeOf(lesson) {
    return this.map.places.find(p => p.lessons.includes(lesson)) || this.place('seecs');
  }
  levelOf(lesson) {
    const i = LESSON_OF.indexOf(lesson);
    return i < 0 ? null : i;
  }
  target(name) {
    return this.map.targets.find(t => t.name === name) || this.map.targets[0];
  }
  get view() {
    return this.stage.view;
  }

  /* ---------- where we are: the address after # ---------- */
  go(to) {
    if (location.hash === '#' + to) this.route();
    else location.hash = to;
  }
  // Back: to the screen you came from, or to the section this screen belongs to
  back() {
    if (this.trail.length > 1) history.back();
    else this.go(parentOf(this, location.hash.slice(1)));
  }
  get previous() {
    const h = location.hash.slice(1);
    return this.trail.length > 1 ? this.trail.at(-2) : parentOf(this, h);
  }
  enter(id) {
    this.go(id);
  }
  // the same screen in another form (a tab, Diagram or 3D): Back does not stop there
  swap(to) {
    if (location.hash.slice(1) === to) return this.route();
    history.replaceState(null, '', '#' + to);
    this.trail[this.trail.length - 1] = to;
    this.route();
  }
  route() {
    const h = location.hash.slice(1),
      [a, b, c] = h.split('/');
    if (this.trail.length > 1 && this.trail.at(-2) === h) this.trail.pop();
    else if (this.trail.at(-1) !== h) this.trail.push(h);
    markHeader(this, h);
    this.closePop();
    this.player.stop();
    this.game.stop();
    this.start.end();
    closePage();
    this.tip();
    const pages = {
      topics: structuresPage,
      structures: structuresPage,
      algorithms: algorithmsPage,
      exercises: exercisesPage,
      game: levelsPage,
      viva: vivaPage,
      compare: comparePage,
      race: racePage,
      searchrace: searchRacePage,
      speed: speedPage,
      bigo: bigoPage,
      built: builtPage,
    };
    if (a && pages[a]) {
      if (!this.under) this.home();
      pages[a](this, b);
      return;
    }
    if (this.task) {
      this.task.leave();
      this.task = null;
    }
    if (a === 'play' && this.levels[b]) return this.level(+b);
    if (a === 'lab') return this.learn('lab');
    if (a === 'learn' && this.lessons.some(l => l.id === b)) return this.learn(b, c);
    if (a === 'exercise' && this.exercises.some(e => e.id === b)) return this.exercise(b);
    const p = this.place(a);
    if (p) return this.inside(p, p.lessons.includes(b) || b === 'lab' ? b : p.lessons[0]);
    this.home(!a);
  }

  /* ---------- the campus ---------- */
  home(start = false) {
    this.setFlat(false);
    body.classList.add('outside'); // the map is on the screen
    body.classList.toggle('starting', start);
    if (start) this.start.begin();
    else this.start.end();
    this.under = start ? '' : 'campus';
    this.playing = null;
    this.code.lesson = null;
    this.code.draw();
    $('#crumbs').textContent = '';
    $('#tabs').hidden = true;
    $('#search').hidden = false;
    this.mapKit();
    this.campusBar();
    this.layout();
    if (this.view !== this.campus) this.stage.show(this.campus);
    else this.stage.look(this.campus.pose(this.stage), 1.1);
    if (!start && !saved.seen) this.tip([rich('Click a blue sign to walk in.')], 'hello');
  }
  // zoom and move buttons for the map, and how to use the mouse
  mapKit() {
    if ($('#mapkit')) return;
    const s = this.stage,
      k = el('div', '', [
        el('span', 'how', 'Drag to move · Right-drag to turn · Wheel to zoom'),
        button('icon', icon('plus'), () => s.zoomBy(1 / 1.5), 'Zoom in'),
        button('icon', icon('minus'), () => s.zoomBy(1.5), 'Zoom out'),
        button('fit', 'Whole campus', () => s.reset(), 'Back to the whole campus'),
      ]);
    k.id = 'mapkit';
    body.append(k);
  }
  campusBar() {
    const b = this.bar;
    b.className = '';
    b.textContent = '';
    const pick = which => {
      const e = button('pick', [el('span', '', this.way[which].name), icon('down')], () => this.choose(e, which));
      e.setAttribute('aria-label', `${which}: ${this.way[which].name}`);
      return e;
    };
    b.append(
      el('div', 'row', [
        el('div', 'sentence', [
          el('span', 'w', 'From'),
          pick('from'),
          el('span', 'w', 'to'),
          pick('to'),
          button('main', 'Find the way', () => this.find(this.way.how)),
        ]),
      ]),
    );
  }
  choose(from, which) {
    const input = el('input'),
      list = el('div', 'cols'),
      fill = () => {
        list.textContent = '';
        const q = input.value.trim(),
          all = q
            ? engine
                .search(q)
                .slice(0, 12)
                .map(i => this.map.targets[i])
            : [this.target('Gate 1'), ...this.map.targets.filter(t => t.place)];
        for (const t of all)
          list.append(
            button('opt', [t.name, t.sub ? el('small', '', t.sub) : null], () => {
              this.way[which] = t;
              this.closePop();
              this.campusBar();
              this.campus.clear();
              this.tip();
            }),
          );
        if (!all.length) list.append(el('p', 'none', 'Nothing has this name.'));
      };
    input.placeholder = 'Any building at NUST';
    input.className = 'find';
    input.setAttribute('aria-label', 'Search a building');
    input.oninput = fill;
    input.onkeydown = e => {
      e.stopPropagation();
      if (e.key === 'Enter') list.querySelector('button')?.click();
      if (e.key === 'Escape') this.closePop();
    };
    fill();
    this.pop(from, [input, list]);
    input.focus();
  }
  find(how) {
    const w = this.way;
    w.how = how;
    if (w.from === w.to) {
      this.tip([rich('You are already there. Choose two different places.')]);
      return;
    }
    const r = engine.route(w.from, w.to, how),
      looked = new Set(r.seen.filter((_, i) => i % 2)).size,
      all = this.map.corners.length / 2;
    this.tip([rich(`**${WAYS[how][0]}** is looking at crossings ...`)]);
    const others = WAYS.map((_, k) => {
      const q = engine.route(w.from, w.to, k);
      return { m: q.metres, n: new Set(q.seen.filter((_, i) => i % 2)).size };
    });
    this.campus.travel(r, () => {
      const len = m => (m >= 1000 ? `${(m / 1000).toFixed(1)} km` : `${Math.round(m)} m`),
        best = Math.min(...others.map(o => o.m)),
        more = r.metres - best;
      this.tip([
        el('span', '', [
          rich(
            `**${len(r.metres)}** to ${w.to.name}. **${WAYS[how][0]}** looked at **${looked}** of ${all} crossings. `,
          ),
          el('span', 'dim', `It ${WAYS[how][1]}${more > 5 ? `: ${Math.round(more)} m longer here` : ''}.`),
        ]),
        el(
          'span',
          'ways',
          WAYS.map((_, k) => button(k === how ? 'on' : '', WAYS[k][0], () => this.find(k))),
        ),
        w.to.place ? button('', 'Walk in', () => this.enter(w.to.place)) : null,
      ]);
    });
  }
  search() {
    const box = $('#search'),
      input = el('input'),
      list = el('ul');
    input.type = 'text';
    input.placeholder = 'Search the campus';
    input.setAttribute('aria-label', 'Search the campus');
    list.hidden = true;
    box.append(el('label', '', [icon('find'), input]), list);
    const close = () => {
      list.hidden = true;
      input.value = '';
    };
    input.oninput = () => {
      const q = input.value.trim(),
        hits = q ? engine.search(q).slice(0, 7) : [];
      list.textContent = '';
      list.hidden = !q;
      for (const i of hits) {
        const t = this.map.targets[i];
        list.append(
          el(
            'li',
            '',
            button('opt', [t.name, el('small', '', t.sub || 'Show me the way')], () => {
              close();
              if (t.place) this.enter(t.place);
              else {
                this.way.to = t;
                if (this.way.from === t) this.way.from = this.target('Gate 1');
                this.campusBar();
                this.find(this.way.how);
              }
            }),
          ),
        );
      }
      if (q && !hits.length) list.append(el('li', 'none', 'Nothing has this name.'));
    };
    input.onkeydown = e => {
      e.stopPropagation();
      if (e.key === 'Enter') list.querySelector('button')?.click();
      if (e.key === 'Escape') {
        close();
        input.blur();
      }
    };
    input.onblur = () =>
      setTimeout(() => {
        if (!box.contains(document.activeElement)) close();
      }, 150);
  }

  /* ---------- inside a place ---------- */
  inside(p, lesson) {
    const keep = this.flat && this.code.lesson?.id === lesson && this.playing == null && !this.task,
      fly = keep ? this.spots() : null;
    this.under = `${p.id}/${lesson}`;
    if (!saved.seen) saved.seen = 1;
    this.setFlat(false);
    this.enterView(p, lesson);
    this.playing = null;
    const name = id => (id === 'lab' ? 'Write C++' : this.lessons.find(l => l.id === id).name);
    this.crumbs(p.name, p.lessons.length > 1 ? '' : p.learn, lesson); // the tabs on the right name the lesson
    const tabs = p.lessons.map(id => [`${p.id}/${id}`, SHORT[id] || name(id), id === lesson]);
    if (p.id === 'ground') tabs.push(['race', 'Race'], ['speed', 'Speed test']);
    if (p.id === 'exam') tabs.push(['searchrace', 'Race']);
    if (p.id === 'seecs') tabs.push(['lab', 'Write C++', lesson === 'lab']);
    const t = $('#tabs');
    t.textContent = '';
    t.hidden = tabs.length < 2;
    for (const [to, n, on] of tabs)
      t.append(button(on ? 'on' : '', n, () => (to.includes('/') ? this.swap(to) : this.go(to))));
    if (keep) {
      if (this.fresh) this.showFresh(this.player.step.picture);
      this.layout();
      this.player.draw();
      this.fly(fly);
      return;
    }
    this.lesson(lesson, saved.mine?.[lesson] || '');
    if (lesson === 'lab') {
      if (!saved.mine?.lab) this.code.editing = true;
      this.code.open = true;
      this.code.draw();
    }
    this.layout();
    this.player.draw();
  }
  // the plain view of a topic: explanation, diagram, code
  learn(lesson, moment = '') {
    const keep = !this.flat && this.code.lesson?.id === lesson && this.playing == null && !moment,
      fly = keep ? this.spots() : null,
      l = this.lessons.find(x => x.id === lesson);
    this.under = `learn/${lesson}`;
    this.playing = null;
    $('#search').hidden = true;
    this.setFlat(true);
    this.plainTop(lesson, lesson === 'lab' ? 'Write your own C++' : l.name);
    if (keep) {
      this.explain.draw(this.code.lesson);
      this.layout();
      this.board.forget();
      this.picture(this.player.step, 0);
      this.player.draw();
      this.fly(fly);
      return;
    }
    let o = null,
      first = '';
    if (moment?.startsWith('~')) {
      first = moment.slice(1);
      moment = '';
    }
    try {
      if (moment) o = JSON.parse(decodeURIComponent(escape(atob(moment.replace(/-/g, '+').replace(/_/g, '/')))));
    } catch {
      /* a broken link opens the topic from the start */
    }
    this.lesson(lesson, o ? o.c || '' : saved.mine?.[lesson] || '', !!o);
    this.explain.draw(this.code.lesson);
    if (lesson === 'lab') {
      if (!saved.mine?.lab && !o) this.code.editing = true;
      this.code.open = true;
      this.code.draw();
    }
    this.layout();
    this.player.draw();
    if (o) this.player.restore(o);
    else if (first) this.player.start(first);
  }
  // the line above the diagram: back, name, Diagram or 3D, and the two helpers for teachers
  plainTop(lesson, name) {
    this.crumbs(name, '', lesson);
    const t = $('#tabs');
    t.textContent = '';
    t.hidden = false;
    t.append(
      button(
        this.teaching ? 'on' : '',
        this.teaching ? 'End class mode' : 'Class mode',
        () => {
          this.teaching = !this.teaching;
          body.classList.toggle('class', this.teaching);
          this.player.peek = null;
          this.plainTop(lesson, name);
          this.layout();
          this.player.say = this.teaching
            ? 'Class mode: the text is bigger, and before every step you are asked what happens next. Press the right arrow key for the question, and again for the answer.'
            : '';
          this.player.draw();
        },
        'Big text, and a question before every step',
      ),
      button(
        '',
        'Copy link',
        e => {
          const b = e.currentTarget,
            url = `${location.href.split('#')[0]}#learn/${lesson}/${this.player.moment()}`;
          navigator.clipboard.writeText(url).then(
            () => (b.textContent = 'Copied'),
            () => (b.textContent = 'Not allowed here'),
          );
          setTimeout(() => (b.textContent = 'Copy link'), 1800);
        },
        'A link to exactly this step, with the same numbers',
      ),
    );
  }
  exercise(id) {
    this.under = `exercise/${id}`;
    this.playing = null;
    $('#search').hidden = true;
    this.setFlat(true);
    $('#tabs').hidden = true;
    const e = this.exercises.find(x => x.id === id);
    this.crumbs(e.name, '');
    this.task = new Task(this, e);
    this.code.lesson = null;
    this.task.start();
    this.layout();
    this.player.draw();
  }
  setFlat(on) {
    body.classList.remove('outside');
    this.flat = on;
    this.stage.rest = on;
    body.classList.toggle('flat', on);
    if (on) body.classList.remove('starting');
    $('#board').hidden = !on;
    if (!on) {
      this.teaching = false;
      body.classList.remove('class');
    }
  }
  // draws a step, in the view that is open
  picture(s, secs) {
    if (this.flat) {
      this.board.show(s.diagram, secs);
      this.board.values(s);
    } else this.view.show(s.picture, secs);
  }
  /* boxes turn into students and back: things with the same id fly from one view to the other */
  spots() {
    const all = new Map();
    for (const i of this.flat ? this.player.step.diagram.items : this.player.step.picture.items) {
      if (/^(tile|name|head|row|small|sq|pole|lane|counter|table|null)/.test(i.id) || !i.text) continue;
      const w = this.flat ? this.board.where(i.id) : this.view.spot?.(i.id);
      if (w) all.set(i.id, { ...w, text: i.text });
    }
    return all;
  }
  fly(from) {
    if (!from || matchMedia('(prefers-reduced-motion: reduce)').matches) return;
    const to = this.spots();
    for (const [id, a] of from) {
      const b = to.get(id);
      if (!b) continue;
      const e = el('div', 'fly', a.text);
      body.append(e);
      const at = q => `translate(${q.x}px, ${q.y}px) translate(-50%, -50%)`;
      e.animate(
        [
          { transform: at(a), opacity: 1 },
          { transform: at(b), opacity: 1, offset: 0.75 },
          { transform: at(b), opacity: 0 },
        ],
        { duration: 900, easing: 'cubic-bezier(.3, 0, .2, 1)' },
      ).onfinish = () => e.remove();
    }
  }
  enterView(p, lesson) {
    body.classList.remove('starting');
    $('#search').hidden = true;
    this.campus.clear();
    if (!(this.view instanceof FloorView) || this.view.place !== p.id || this.view.lesson !== lesson) {
      const v = new FloorView(this, p.id);
      v.lesson = lesson;
      v.angle = lesson;
      this.fresh = v;
    }
  }
  crumbs(title, small, lesson = this.code.lesson?.id) {
    const c = $('#crumbs');
    c.textContent = '';
    add(c, [
      button(
        'back',
        [icon('prev'), nameOf(this, this.previous)],
        () => this.back(),
        `Back to ${nameOf(this, this.previous)}`,
      ),
      el('h2', '', [title, small ? el('small', '', small) : null]),
    ]);
    if (this.under.startsWith('exercise') || this.playing != null || lesson === undefined) return;
    const p = this.placeOf(lesson);
    c.append(
      el('div', 'seg', [
        button(
          this.flat ? 'on' : '',
          'Diagram',
          () => this.swap(`learn/${lesson}`),
          'Boxes and arrows, as in a textbook',
        ),
        button(this.flat ? '' : 'on', '3D', () => this.swap(`${p.id}/${lesson}`), `The same step at ${p.name}`),
      ]),
    );
  }
  // loads the C++ of a lesson into the engine; false when it does not compile
  lesson(id, source = '', quiet = false) {
    let l = engine.lesson(id, source);
    if (l.problem && source) {
      const ok = saved.mine?.[id] === source && !this.code.draft;
      this.code.lesson = { ...(this.code.lesson || l), problem: l.problem };
      if (!ok) {
        engine.lesson(id, this.current || '');
        return false;
      }
      l = engine.lesson(id, '');
      source = '';
    }
    this.current = source;
    if (this.fresh) {
      this.fresh.forget();
      this.showFresh(engine.look(l.at).picture);
    } else if (this.flat) this.board.forget();
    else this.view.forget?.();
    this.code.last = null;
    this.code.load(l);
    this.code.op = null;
    this.player.call = '';
    this.player.say = '';
    this.player.bad = false;
    this.player.problem = null;
    this.player.load(l);
    if (!quiet) {
      this.player.draw();
      this.layout();
    }
    if (id === 'lab' && source) {
      const op = l.ops[0];
      if (op) this.player.run(`${op.func}()`, op);
    }
    return true;
  }
  showFresh(picture = engine.look(-1 >>> 1).picture) {
    const v = this.fresh;
    this.fresh = null;
    v.show(picture, 0.01);
    this.stage.show(v);
  }
  level(n) {
    const L = this.levels[n],
      p = this.place(L.place);
    this.under = `${p.id}/${L.lesson}`;
    this.setFlat(false);
    this.enterView(p, `level${n}`);
    this.playing = n;
    if (this.fresh) {
      const v = this.fresh;
      this.fresh = null;
      v.angle = ['exam', 'plates', '', 'ground', '', '', '', '', '', '', '', ''][n];
      v.show(engine.play(n, 1).picture, 0.01);
      v.things.forEach(t => v.drop(t, v.things, t.i.id));
      v.links.forEach((q, id) => {
        this.drop(v, q, id);
      });
      this.stage.show(v);
    }
    this.code.lesson = null;
    this.code.draw();
    $('#tabs').hidden = true;
    this.crumbs(L.name, `${L.structure}, at ${p.name}`);
    this.game.start(n);
    this.layout();
  }
  drop(v, q, id) {
    v.scene.remove(q.mesh);
    q.tag?.remove();
    v.unpick(q);
    v.links.delete(id);
  }
  act(a) {
    if (this.playing != null) this.game.act(a);
  }

  /* ---------- panels that you can make wider or narrower ---------- */
  grips() {
    const make = (name, panel, from) => {
      const g = el('div', 'grip');
      g.setAttribute('role', 'separator');
      g.setAttribute('aria-orientation', 'vertical');
      g.title = 'Drag to make it wider or narrower. Double-click: back to normal.';
      g.onpointerdown = e => {
        e.preventDefault();
        g.setPointerCapture(e.pointerId);
        g.classList.add('on');
        body.classList.add('sizing');
        const r = $(panel).getBoundingClientRect(),
          start = e.clientX,
          w0 = r.width;
        g.onpointermove = m => {
          const w = Math.round(w0 + (m.clientX - start) * from),
            most = innerWidth - (name === '--ew' ? this.code.width() : this.explain.width()) - 470; // the middle keeps room for its buttons
          body.style.setProperty(name, `${Math.max(name === '--ew' ? 220 : 300, Math.min(most, w))}px`);
          this.layout();
        };
        g.onpointerup = () => {
          g.onpointermove = null;
          g.classList.remove('on');
          body.classList.remove('sizing');
          saved.widths = { ...saved.widths, [name]: body.style.getPropertyValue(name) };
          save();
        };
      };
      g.ondblclick = () => {
        body.style.removeProperty(name);
        saved.widths = { ...saved.widths, [name]: '' };
        save();
        this.layout();
      };
      body.append(g);
      return g;
    };
    for (const [k, v] of Object.entries(saved.widths || {})) if (v) body.style.setProperty(k, v);
    this.grip = { left: make('--ew', '#explain', 1), right: make('--pw', '#panel', -1) };
  }
  placeGrips() {
    // offset sizes leave out the slide-in animation, so the grip lands where the panel ends up
    const put = (g, q, side) => {
      const e = $(q),
        on = e && !e.hidden && e.offsetWidth;
      g.hidden = !on;
      if (on)
        Object.assign(g.style, {
          left: `${e.offsetLeft + (side ? e.offsetWidth : 0) - 5}px`,
          top: `${e.offsetTop + 18}px`,
          height: `${e.offsetHeight - 36}px`,
        });
    };
    put(this.grip.left, '#explain', 1);
    put(this.grip.right, '#panel', 0);
  }

  /* ---------- small things ---------- */
  // a width dragged on a bigger window must still leave the middle its room
  fitWidths() {
    if (body.classList.contains('sizing')) return;
    for (const name of ['--pw', '--ew']) {
      const want = parseInt(saved.widths?.[name]);
      if (!want) {
        body.style.removeProperty(name); // a width squeezed for a smaller window comes back
        continue;
      }
      const other = name === '--ew' ? this.code.width() : this.explain.width();
      body.style.setProperty(
        name,
        `${Math.max(name === '--ew' ? 220 : 300, Math.min(want, innerWidth - other - 470))}px`,
      );
    }
  }
  // a small window: both panels give up some width, so that the middle keeps room for the picture and the buttons
  squeeze() {
    const E = $('#explain'),
      P = this.code.box;
    if (body.classList.contains('sizing') || E.hidden || P.hidden || !E.offsetWidth || !P.offsetWidth) return;
    const short = 470 - (innerWidth - E.offsetWidth - P.offsetWidth - 56);
    if (short <= 0) return;
    const e = Math.max(220, E.offsetWidth - Math.ceil(short / 2)),
      p = Math.max(320, P.offsetWidth - (short - (E.offsetWidth - e)));
    if (e < E.offsetWidth) body.style.setProperty('--ew', `${e}px`);
    if (p < P.offsetWidth) body.style.setProperty('--pw', `${p}px`);
  }
  layout() {
    this.fitWidths();
    const inPlace =
        (this.flat || this.view instanceof FloorView) &&
        !body.classList.contains('starting') &&
        this.under !== 'campus',
      E = $('#explain');
    E.hidden = !this.flat || !inPlace || this.teaching || (!this.explain.open && !this.task);
    this.squeeze();
    const right = inPlace ? this.code.width() : 0,
      css = document.documentElement.style;
    css.setProperty('--right', right + 'px');
    css.setProperty('--left', this.explain.width() + 'px');
    css.setProperty('--foot', (this.bar.offsetHeight || 64) + 30 + 'px');
    const b = this.bar.offsetHeight || 64,
      start = body.classList.contains('starting'),
      T = $('#tabs');
    // with the code panel closed, its button takes the top right corner
    let o = $('#opencode');
    if (inPlace && !this.code.open && this.playing == null && !this.task) {
      if (!o) {
        o = button('main', [icon('code'), ' C++ code'], () => this.code.toggle(true));
        o.id = 'opencode';
        body.append(o);
      }
    } else {
      o?.remove();
      o = null;
    }
    const corner = o ? o.offsetWidth + 10 : 0,
      // the tabs go under the name of the place when both do not fit on one line
      low =
        !T.hidden && $('#crumbs').getBoundingClientRect().right + 12 > innerWidth - right - 18 - corner - T.offsetWidth;
    T.classList.toggle('low', low);
    body.classList.toggle('tabs-low', low);
    css.setProperty('--tabs-right', right + 18 + (low ? 0 : corner) + 'px');
    this.stage.setInset(
      start
        ? { left: 0, right: 0, top: HEAD + innerHeight * 0.2, bottom: 0 }
        : { left: 14, right: right + 4, top: HEAD + (inPlace ? (T.hidden ? 74 : low ? 132 : 84) : 14), bottom: b + 30 },
    );
    requestAnimationFrame(() => this.placeGrips());
  }
  furniture() {
    return ['#top', '#search', '#bar', '#tip', '#crumbs']
      .map(q => $(q))
      .filter(e => e && !e.hidden && e.offsetWidth)
      .map(e => {
        const r = e.getBoundingClientRect();
        return { x: r.left, y: r.top, w: r.width, h: r.height };
      });
  }
  pop(from, inside) {
    const p = $('#pop');
    if (!p.hidden && this.popFrom === from) return this.closePop();
    this.popFrom = from;
    p.textContent = '';
    add(p, inside);
    p.hidden = false;
    const r = from.getBoundingClientRect(),
      w = p.offsetWidth,
      up = r.top > innerHeight / 2;
    p.style.left = `${Math.max(10, Math.min(innerWidth - w - 10, r.left + r.width / 2 - w / 2))}px`;
    p.style.top = up ? '' : `${r.bottom + 10}px`;
    p.style.bottom = up ? `${innerHeight - r.top + 14}px` : '';
    from.setAttribute('aria-expanded', 'true');
  }
  closePop() {
    $('#pop').hidden = true;
    this.popFrom?.setAttribute('aria-expanded', 'false');
    this.popFrom = null;
  }
  tip(inside = null, cls = '') {
    const t = $('#tip');
    t.hidden = !inside;
    t.className = cls;
    t.textContent = '';
    if (inside) add(t, inside);
  }
  key(e) {
    if (e.target.closest?.('input, textarea, select') && e.target.type !== 'range') return;
    if (e.metaKey || e.ctrlKey || e.altKey) return;
    const k = e.key;
    if (k === 'Escape') {
      if (!$('#pop').hidden) return this.closePop();
      if (location.hash.slice(1)) this.back();
      return;
    }
    if (!$('#page').hidden) {
      if (location.hash === '#viva') vivaPage.key?.(k);
      return;
    }
    if (k === ' ' && e.target.closest?.('button')) return;
    if ((this.flat || this.view instanceof FloorView) && [' ', 'ArrowLeft', 'ArrowRight'].includes(k)) {
      e.preventDefault();
      if (this.playing != null) this.game.key(k);
      else this.player.key(k);
    }
  }
}
// which lesson shows the C++ of a level
const SHORT = {
  array: 'Array',
  tricks: 'Techniques',
  queue: 'Queue',
  deque: 'Deque',
  stack: 'Stack',
  infix: 'To postfix',
  postfix: 'Calculator',
  search: 'Binary search',
  search2: 'More searching',
  sorting: 'Sorting',
  sorting2: 'More sorting',
  lists2: 'Tricks',
  tree2: 'Tree problems',
  graphs2: 'More graphs',
  hanoi: 'Hanoi',
  backtrack: 'Backtracking',
  recursion: 'Recursion',
  dp2: 'Knapsack',
  bst: 'Search tree',
  chaining: 'Chaining',
  probing: 'Probing',
  traverse: 'BFS and DFS',
  dp: 'DP table',
  queens: 'Queens',
  segment: 'Segment tree',
  singly: 'Single',
  doubly: 'Double',
  circular: 'Circular',
};
const LESSON_OF = [
  'search',
  'stack',
  'singly',
  'sorting',
  'bst',
  'avl',
  'heap',
  'probing',
  'topo',
  'spanning',
  'dijkstra',
  'huffman',
];

ready
  .then(() => document.fonts.ready)
  .then(() => {
    window.app = new App();
  })
  .catch(e => {
    $('#title').textContent = 'DSA Campus';
    $('#sorted').textContent =
      'DSA Campus needs WebGL and WebAssembly. Please try a new version of Chrome. (' + e.message + ')';
    console.error(e);
  });
