// node docs/presentation/source/film.mjs <out dir> [name …]   films the app frame by frame (no dropped frames), one mp4 and one still per shot
// The page gets a fake clock: time moves only when a frame is taken, for requestAnimationFrame, performance.now and setTimeout alike.
import { chromium } from 'playwright'; import { pathToFileURL } from 'node:url'; import { mkdirSync, rmSync } from 'node:fs'; import { join } from 'node:path'; import { execFileSync } from 'node:child_process';
import { SHOTS } from './shots.mjs';
const [,, out, ...only] = process.argv; mkdirSync(out, { recursive: true });
const clock = () => {
  const now = performance.now.bind(performance), raf = window.requestAnimationFrame.bind(window), st = window.setTimeout.bind(window), ct = window.clearTimeout.bind(window), si = window.setInterval.bind(window), ci = window.clearInterval.bind(window);
  let film = false, t = 0, q = [], timers = new Map(), id = 1e7;
  performance.now = () => film ? t : now();
  window.requestAnimationFrame = f => film ? (q.push(f), 1) : raf(() => film ? q.push(f) : f(performance.now()));
  window.setTimeout = (f, d = 0, ...a) => { if (!film) return st(f, d, ...a); const k = ++id; timers.set(k, { at: t + (+d || 0), f: () => f(...a) }); return k; };
  window.clearTimeout = k => timers.has(k) ? timers.delete(k) : ct(k);
  window.setInterval = (f, d = 0, ...a) => { if (!film) return si(f, d, ...a); const k = ++id, run = () => { timers.set(k, { at: t + Math.max(1, +d || 0), f: () => { run(); f(...a); } }); }; run(); return k; };
  window.clearInterval = k => timers.has(k) ? timers.delete(k) : ci(k);
  window.film = {
    on() { t = now(); film = true; },
    step(ms) {
      const end = t + ms;
      for (;;) { let k = null, e = null; for (const [i, v] of timers) if (v.at <= end && (!e || v.at < e.at)) { k = i; e = v; } if (!e) break; timers.delete(k); t = Math.max(t, e.at); e.f(); }
      t = end; const a = q; q = []; for (const f of a) f(t);
    },
    css(s) { const e = document.createElement('style'); e.textContent = s; document.head.append(e); },
  };
};
const br = await chromium.launch({ channel: 'chrome', args: ['--use-angle=metal', '--enable-gpu', '--ignore-gpu-blocklist', '--hide-scrollbars'] });
for (const s of SHOTS.filter(s => !only.length || only.includes(s.name))) {
  const { name, w = 1280, h = 720, dpr = 1.5, fps = 30, secs = 0, css = '', before = '', warm = 1500, start = '', at = {}, each = '', loop = 0, crf = 20, still = null } = s, t0 = Date.now();
  const c = await br.newContext({ viewport: { width: w, height: h }, deviceScaleFactor: dpr }), p = await c.newPage(); p.on('pageerror', e => console.log(name, 'ERR', e.message));
  await p.addInitScript(clock); await p.goto(pathToFileURL('dist/index.html').href); await p.waitForFunction(() => window.app && app.lessons?.length, null, { timeout: 60000 }); await p.waitForTimeout(900);
  await p.evaluate(s => film.css('*{cursor:none!important}' + s), css);
  if (before) await p.evaluate(`(async()=>{const w=ms=>new Promise(r=>setTimeout(r,ms));${before}})()`); await p.waitForTimeout(warm);
  await p.evaluate(() => film.on()); await p.waitForTimeout(60); if (start) await p.evaluate(start);
  const dir = join(out, name); rmSync(dir, { recursive: true, force: true }); mkdirSync(dir); const n = Math.max(1, Math.round(secs * fps)), todo = { ...at };
  for (let i = 0; i < n; i++) {
    const t = i / fps;
    for (const k of Object.keys(todo).sort((a, b) => a - b)) if (t >= +k) { const r = await p.evaluate(todo[k]); delete todo[k]; if (r !== undefined && r !== null) console.log(name, k, r); }
    await p.evaluate(([ms, js, t, i]) => { if (js) (0, eval)(`(${js})`)(t, i); film.step(ms); }, [1000 / fps, each, t, i]);
    await p.screenshot({ path: join(dir, `${String(i).padStart(4, '0')}.jpg`), type: 'jpeg', quality: 96 });
  }
  if (s.after) console.log(name, JSON.stringify(await p.evaluate(s.after)).slice(0, 900));
  await c.close(); const pick = still == null ? n - 1 : Math.min(n - 1, Math.round(still * fps)); execFileSync('cp', [join(dir, `${String(pick).padStart(4, '0')}.jpg`), join(out, `${name}.jpg`)]);
  if (n > 1) {
    const L = Math.round(loop * fps), f = ['-y', '-loglevel', 'error', '-framerate', fps, '-i', join(dir, '%04d.jpg')].map(String), toTv = 'scale=in_range=pc:out_range=tv:out_color_matrix=bt709,format=yuv420p';
    const enc = ['-c:v', 'libx264', '-preset', 'slow', '-crf', crf, '-pix_fmt', 'yuv420p', '-color_primaries', 'bt709', '-color_trc', 'bt709', '-colorspace', 'bt709', '-movflags', '+faststart', '-an', join(out, `${name}.mp4`)].map(String);
    if (L) { const d = (n - L) / fps; execFileSync('ffmpeg', [...f, '-filter_complex', `[0]split[a][b];[a]trim=start_frame=${L},setpts=PTS-STARTPTS[x];[b]trim=end_frame=${L},setpts=PTS-STARTPTS[y];[x][y]xfade=transition=fade:duration=${loop}:offset=${(d - loop).toFixed(4)},${toTv}`, ...enc]); }
    else execFileSync('ffmpeg', [...f, '-vf', toTv, ...enc]);
  }
  console.log(name, n, 'frames', ((Date.now() - t0) / 1000).toFixed(0), 's');
}
await br.close();
