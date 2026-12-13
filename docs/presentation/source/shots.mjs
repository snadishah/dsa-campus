// what film.mjs films: one clip or still per entry. before = JS (await w(ms) works) run before the fake clock starts,
// at = {second: JS} run at that time of the clip, each = a function (t, i) run before every frame.
const HIDE = '#top,#bar,#start,#tabs,#crumbs,.tags,#opencode,#tip,#toast,#pop{display:none!important}';
const click = (q, text) => `[...document.querySelectorAll('${q}')].find(b => b.textContent.trim().startsWith('${text}'))?.click()`;
export const SHOTS = [
  // the cover: the whole campus, the camera turns slowly to and fro
  { name: 'title', w: 1280, h: 720, secs: 16, still: 0, css: HIDE, before: `location.hash = ''; await w(2500); app.stage.drag.tel = app.stage.drag.el = -15; app.stage.drag.taz = app.stage.drag.az = 0; await w(1500)`, each: `(t) => { app.stage.drag.taz = 9 * Math.sin(2 * Math.PI * t / 16); app.stage.drag.tel = -15 }` },
  // a lesson: bubble sort runs, the yellow line walks through the code
  { name: 'lesson', w: 1280, h: 760, secs: 12, still: 6, before: `location.hash = 'learn/sorting'; await w(1500); app.explain.toggle(false); await w(1200)`, at: { 0.4: `document.querySelector('#bar .op > button').click()`, 0.9: `${click('#bar button', '1×')}` } },
  // one click: the queue goes from the diagram to the C2 Cafe in 3D
  { name: 'campus', w: 1280, h: 760, secs: 15, still: 14, before: `location.hash = 'learn/queue'; await w(1500); app.code.toggle(false); await w(1200)`, at: { 2.6: `${click('#crumbs button, button', '3D')}`, 6.2: `${click('#bar button', 'Student joins')}`, 6.7: `${click('#bar button', '1×')}` } },
  // the game: Dijkstra with the shuttle, one right move after the other
  { name: 'game', w: 1280, h: 760, secs: 12, still: 11, before: `location.hash = 'play/10'; await w(3000); document.querySelector('#how button')?.click(); await w(1500)`, at: Object.fromEntries([0.8, 2.2, 3.6, 5.0, 6.4, 7.8, 9.2].map(t => [t, click('button', 'Show me one move')])) },
  // an exercise: the student moved the values from the front, and the checker shows the smallest example that breaks it
  { name: 'exercise', w: 1280, h: 760, dpr: 2, secs: 0, before: `location.hash = 'exercise/01-insert-at'; await w(1200);
    app.task.draft = app.task.draft.replace('    // Write your code here.\\n', '    for (int i = index; i < n; i++) {\\n        a[i + 1] = a[i];\\n    }\\n    a[index] = value;\\n    n++;\\n');
    app.task.show(); await w(300); app.task.check(); await w(1500)` },
];
