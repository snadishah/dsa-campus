// the 8 slides, two for each speaker: writes project/deck.json, project/deck.css and project/slides/*.html
import { readFileSync, writeFileSync, mkdirSync, rmSync } from 'node:fs'; import { dirname, join } from 'node:path'; import { fileURLToPath } from 'node:url';
import { NAMES, INSTRUCTOR, BUBBLE } from './script.mjs';
const D = dirname(fileURLToPath(import.meta.url)), P = join(D, 'project'); rmSync(join(P, 'slides'), { recursive: true, force: true }); mkdirSync(join(P, 'slides'), { recursive: true });
const NAME = 'DSA Campus', URL = 'snadishah.github.io/dsa-campus';
const M = JSON.parse(readFileSync(join(D, 'media.json'), 'utf8')), blob = f => `/_blob/${M[f]}`;
const clip = (n, alt, cls = 'clip') => `<img class="${cls}" src="${blob(n + '.jpg')}" data-video="${blob(n + '.mp4')}" alt="${alt}">`;
const badge = n => `<div class="badge"><p class="badge-text">f(${n})</p></div>`;
const NOTES = JSON.parse(readFileSync(join(D, 'notes.json'), 'utf8'));
const slides = {}; const add = (id, cls, html) => { slides[id] = `<section id="${id}" class="${cls}" data-transition="fade">\n${html.trim()}\n<aside>${NOTES[id].replace(/&/g, '&amp;').replace(/</g, '&lt;')}</aside>\n</section>\n`; };
const count = (k, n, unit) => `<div class="count a${k}"><p class="big">${n}</p><p class="unit">${unit}</p></div>`;

/* 1: Nadey */
const cell = (ch, i) => `<div class="slot a${i + 1}"><div class="cell"><p class="letter">${ch}</p></div><p class="idx">${i}</p></div>`;
add('title', 'day', `
${clip('title', 'The NUST H-12 campus in 3D, as DSA Campus draws it', 'bleed')}
<div class="cover">
<div class="word">${[...'DSA'].map(cell).join('')}</div>
<div class="word">${[...'CAMPUS'].map((c, i) => cell(c, i + 3)).join('')}</div>
<h1 class="promise">Watch every data structure<br>work, step by step</h1>
<div class="people">
<p class="who">${NAMES.join('<br>')}</p>
<p class="course">Data Structures and Algorithms, CS-250<br>Instructor: ${INSTRUCTOR}, SEECS, NUST</p>
</div>
</div>
${badge(7)}`);

/* 2: Nadey */
let seed = 7; const rnd = () => (seed = (seed * 16807) % 2147483647) / 2147483647;
const H = Array.from({ length: 30 }, () => 90 + Math.round(rnd() * 470)), pair = 13;
const art = `<svg class="art a2" aria-label="Thirty bars of different heights. Two neighbours are yellow: bubble sort compares them and swaps them if they are in the wrong order" width="720" height="600" viewBox="0 0 720 600">${H.map((h, i) => `<rect x="${i * 24}" y="${600 - h}" width="18" height="${h}" rx="4" fill="${i === pair || i === pair + 1 ? '#ffc93c' : '#33507a'}"/>`).join('')}</svg>`;
add('story', 'night', `
<div class="left wide">
<p class="million">1,000,000</p>
<p class="date">2007, at Google</p>
<h2>How do you sort<br>a million numbers?</h2>
<div class="quote a3"><p class="quote-text">“I think the bubble sort would be the wrong way to go.”</p><p class="quote-who">Barack Obama</p></div>
</div>
${art}
<p class="source">Source: “Candidates at Google”, November 2007</p>
${badge(6)}`);

/* 3: Maarij */
add('lesson', 'day', `
<h2>So we built ${NAME},<br>to watch every algorithm work</h2>
<div class="side">
${count(1, 36, 'lessons')}
<div class="parts">
<div class="part a2"><p class="part-text">Explanation</p></div>
<div class="part a3"><p class="part-text">Picture</p></div>
<div class="part a4"><p class="part-text">C++ code</p></div>
</div>
<p class="side-text a5">All on one screen, step by step</p>
</div>
<div class="frame">${clip('lesson', 'Bubble sort runs in DSA Campus: the yellow line moves through the C++ code, and the bars swap at the same time')}</div>
${badge(5)}`);

/* 4: Maarij */
const stop = (n, t, d, last) => `<div class="stop a${n}"><div class="track"><x-shape kind="ellipse" class="dot"></x-shape>${last ? '' : '<div class="rail"></div>'}</div><div class="stop-text"><h3>${t}</h3><p class="where">${d}</p></div></div>`;
add('campus', 'day', `
<h2>One click puts the same data<br>on the NUST campus</h2>
<div class="side stops">
${stop(1, 'Queue', 'C2 Cafe')}
${stop(2, 'Stack', 'C1 Cafe')}
${stop(3, 'Search tree', 'Central Library')}
${stop(4, 'Hash table', 'SEECS Parking', true)}
</div>
<div class="frame">${clip('campus', 'The circular queue as a diagram, then one click on 3D: the same queue stands in the C2 Cafe, and student 80 joins at the back')}</div>
${badge(4)}`);

/* 5: Abdullah */
const boxes = (vals, bad) => `<div class="boxes">${vals.map((v, i) => `<div class="box${i === bad ? ' wrong' : ''}"><p class="box-v">${v}</p></div>`).join('')}</div>`;
add('exercise', 'day', `
<h2>The checker shows the exact case<br>where your code goes wrong</h2>
<div class="side">
${count(1, 12, 'exercises')}
<div class="call-card a2"><p class="code dark">add(20);<br>add(30);<br>insertAt(0, 10);</p></div>
<div class="result a3"><p class="res-name">Right</p>${boxes([10, 20, 30], -1)}</div>
<div class="result a4"><p class="res-name">Yours</p>${boxes([10, 20, 20], 2)}</div>
</div>
<div class="frame"><img class="shot" src="${blob('exercise.jpg')}" alt="The exercise Insert into an array after Check my code: This goes wrong, add(20), add(30), insertAt(0, 10). Right result 10, 20, 30. Your result 10, 20, 20."></div>
${badge(3)}`);

/* 6: Abdullah */
add('game', 'day', `
<h2>In the game, you are the algorithm</h2>
<div class="side">
${count(1, 12, 'levels')}
<p class="side-text a2">Drive the NUST shuttle.<br>Always go to the nearest stop first.</p>
</div>
<div class="frame">${clip('game', 'Drive the shuttle: the stops of NUST are finished one by one, always the nearest first, and the green roads show the best way to each')}</div>
${badge(2)}`);

/* 7: Shayyan */
const runner = (cls, name, time, w) => `<div class="runner ${cls}"><h3 class="r-name">${name}</h3><p class="r-time">${time}</p><div class="r-track"><div class="r-bar" style="width:${w}px"></div></div></div>`;
add('answer', 'night', `
<h2>A million numbers: Obama was right</h2>
<div class="runners">
<div class="a1">${runner('slow', 'Bubble sort', `${BUBBLE} min`, 760)}</div>
<div class="a2">${runner('best', 'Merge sort', '0.13 s', 4)}</div>
</div>
<p class="scale a3">Drawn to scale: next to bubble sort, merge sort is too short to see.</p>
<p class="source">Timed in ${NAME} on a MacBook, with one million random numbers</p>
${badge(1)}`);

/* 8: Shayyan */
const qr = readFileSync(join(D, 'qr.txt'), 'utf8').trim().split('\n'), N = qr.length; let q = ''; qr.forEach((l, y) => { for (const m of l.matchAll(/#+/g)) q += `M${m.index} ${y}h${m[0].length}v1h-${m[0].length}z`; });
add('end', 'board', `
<div class="edge"></div>
<div class="end">
<div class="end-text">
<h2 class="end-title">Try it yourself</h2>
<p class="end-what">Run the code. Break it. Play it.</p>
<p class="url">${URL}</p>
<div class="plate"><p class="plate-text">f(0): the base case. Thank you!</p></div>
</div>
<div class="qr"><svg aria-label="QR code for ${URL}" width="520" height="520" viewBox="0 0 ${N} ${N}" shape-rendering="crispEdges"><path d="${q}" fill="#0a3d7c"/></svg></div>
</div>`);

const css = `:root{--page:#e9eef3;--ink:#12233a;--soft:#4d5d72;--line:#cfd8e3;--card:#fbfcfd;--navy:#0a3d7c;--blue:#11559f;--pale:#e2ecf8;--yellow:#ffc93c;--orange:#ff9d45;--green:#1d7d4c;--red:#c0392b;--night:#0b1a30;--light:#e8eef7;--mist:#a9bcd6}
body{font-family:'Atkinson Hyperlegible Next',Arial,sans-serif;font-size:32px;line-height:1.3;color:var(--ink)}
section{padding:128px;background:var(--page);color:var(--ink)}
.night{background:var(--night);color:var(--light)}
.board{background:var(--navy);color:var(--light)}
h1{font-size:60px;font-weight:700;line-height:1.1}
h2{font-size:60px;font-weight:700;line-height:1.1;letter-spacing:-0.5px}
h3{font-size:40px;font-weight:700;line-height:1.15}
p{font-size:32px;font-weight:400;line-height:1.3}
.code,.idx,.badge-text,.url,.box-v{font-family:'Atkinson Hyperlegible Mono','Courier New',monospace}
.bleed{position:absolute;left:0px;top:0px;width:1920px;height:1080px;object-fit:cover}
.badge{position:absolute;right:64px;bottom:56px;background:var(--navy);padding:5px;border-radius:11px}
.badge-text{border:2px solid #f4f7fb;border-radius:7px;padding:9px 16px 7px;font-size:28px;font-weight:700;line-height:1.1;color:#f4f7fb;white-space:nowrap}
.cover{position:absolute;left:96px;top:64px;width:860px;height:952px;box-sizing:border-box;background:var(--card);border-radius:28px;padding:64px 64px 56px;display:flex;flex-direction:column}
.word{display:flex;gap:12px;margin-bottom:22px}
.slot{width:100px;display:flex;flex-direction:column;align-items:center}
.cell{width:100px;height:112px;box-sizing:border-box;background:var(--navy);border-radius:14px;padding-top:12px}
.letter{font-size:80px;font-weight:700;line-height:1.15;color:#f4f7fb;text-align:center}
.idx{font-size:24px;line-height:1.3;color:var(--soft);text-align:center;margin-top:6px}
.promise{font-size:52px;line-height:1.15;margin-top:34px}
.people{margin-top:auto;padding-top:40px;display:flex;flex-direction:column;gap:18px}
.who{font-size:32px;font-weight:700;line-height:1.3}
.course{font-size:27px;color:var(--soft);line-height:1.35}
.left{width:440px}
.wide{width:860px;display:flex;flex-direction:column}
.million{font-size:160px;font-weight:700;line-height:1;color:var(--yellow);letter-spacing:-3px;white-space:nowrap}
.date{font-size:40px;font-weight:700;color:var(--mist);margin-top:28px;margin-bottom:52px}
.quote{margin-top:56px;background:#14284a;border-radius:18px;padding:30px 36px 28px}
.quote-text{font-size:40px;font-weight:700;line-height:1.25;color:var(--yellow)}
.quote-who{font-size:28px;color:var(--mist);margin-top:12px}
.art{position:absolute;left:1072px;top:280px;width:720px;height:600px}
.source{position:absolute;left:128px;bottom:64px;width:1400px;font-size:24px;line-height:1.2;color:var(--mist)}
.side{position:absolute;left:128px;top:330px;width:500px;display:flex;flex-direction:column}
.count{display:flex;align-items:baseline;gap:18px;margin-bottom:24px}
.big{font-size:84px;font-weight:700;line-height:1;color:var(--navy)}
.unit{font-size:34px;font-weight:700}
.side-text{font-size:30px;line-height:1.3;color:var(--soft);margin-top:26px}
.frame{position:absolute;left:692px;top:300px;width:1100px;height:653px;box-sizing:border-box;border:3px solid var(--line);border-radius:20px;overflow:hidden;background:var(--card)}
.clip,.shot{position:absolute;left:0px;top:0px;width:1094px;height:647px;object-fit:cover;border-radius:17px}
.code{font-size:24px;line-height:1.4;margin-top:auto;color:var(--ink);background:var(--pale);border-radius:10px;padding:12px 12px 10px}
.stops{top:320px}
.stop{display:flex;gap:24px}
.track{width:30px;height:96px;position:relative}
.dot{position:absolute;left:0px;top:6px;width:30px;height:30px;background:var(--yellow);border:6px solid var(--navy)}
.rail{position:absolute;left:11px;top:42px;width:8px;height:58px;background:var(--navy)}
.stop-text{width:420px}
.stop-text h3{font-size:34px;line-height:1.15}
.where{font-size:28px;line-height:1.2;color:var(--soft)}
.call-card{margin-top:20px;width:420px}
.dark{background:var(--navy);color:#f4f7fb;font-size:30px;padding:18px 22px 14px;margin-top:0px}
.parts{display:flex;flex-direction:column;gap:14px;margin-top:12px}
.part{background:var(--card);border-radius:12px;padding:16px 24px 14px}
.part-text{font-size:34px;font-weight:700;line-height:1.2}
.result{display:flex;align-items:center;gap:20px;margin-top:26px}
.res-name{width:110px;font-size:30px;font-weight:700}
.boxes{display:flex}
.box{width:84px;height:72px;box-sizing:border-box;border:3px solid var(--navy);background:var(--pale);margin-left:-3px;padding-top:12px}
.box.wrong{background:var(--orange)}
.box-v{font-size:34px;font-weight:700;line-height:1.2;text-align:center}
.runners{display:flex;flex-direction:column;gap:48px;margin-top:120px}
.runner{display:flex;align-items:center;gap:40px;height:120px}
.r-name{width:380px;font-size:52px}
.r-time{width:320px;font-size:80px;font-weight:700;line-height:1;color:var(--light);white-space:nowrap}
.slow .r-time{color:#ff8a7a}
.best .r-time,.best h3{color:var(--yellow)}
.r-track{width:760px;height:34px}
.r-bar{height:34px;border-radius:6px;background:#8fb2e3}
.slow .r-bar{background:#ff8a7a}
.best .r-bar{background:var(--yellow)}
.scale{font-size:30px;color:var(--mist);margin-top:72px}
.edge{position:absolute;left:40px;top:40px;width:1828px;height:988px;border:6px solid #f4f7fb;border-radius:36px}
.end{display:flex;justify-content:space-between;align-items:center;height:824px}
.end-text{width:1040px;display:flex;flex-direction:column}
.end-title{font-size:120px;line-height:1.05;letter-spacing:-2px}
.end-what{font-size:44px;line-height:1.35;margin-top:28px}
.url{font-size:50px;font-weight:700;line-height:1.2;margin-top:56px;color:var(--yellow);white-space:nowrap}
.plate{margin-top:72px;background:var(--yellow);border-radius:12px;padding:18px 30px 12px;align-self:flex-start}
.plate-text{font-size:44px;font-weight:700;line-height:1.15;color:var(--ink);white-space:nowrap}
.qr{background:var(--card);border-radius:24px;padding:24px}
@keyframes rise{from{opacity:0;transform:translateY(22px)}to{opacity:1;transform:translateY(0px)}}
.a1{animation:rise .5s .1s both}
.a2{animation:rise .5s .25s both}
.a3{animation:rise .5s .4s both}
.a4{animation:rise .5s .55s both}
.a5{animation:rise .5s .7s both}
.a6{animation:rise .5s .85s both}
.a7{animation:rise .5s 1s both}
.a8{animation:rise .5s 1.15s both}
.a9{animation:rise .5s 1.3s both}
`;
const order = Object.keys(slides), deck = { v: 5, createdOnFiles: { v: 1, at: '2026-12-06T16:33:31Z' }, lists: 'css', format: { v: 1, shared: ['project/deck.css'] }, title: `${NAME}, CS-250 project`, order, cover: 'title',
  sections: Object.fromEntries(NAMES.map((n, i) => [`s${i + 1}`, { description: `${n}: ${['the question', 'the lessons and the campus', 'the exercises and the game', 'the answer'][i]}`, start: ['title', 'lesson', 'exercise', 'answer'][i] }])),
  faces: { 'atkinson-hyperlegible-next': { family: 'Atkinson Hyperlegible Next', href: 'https://fonts.googleapis.com/css2?family=Atkinson+Hyperlegible+Next:wght@400;700&display=swap' }, 'atkinson-hyperlegible-mono': { family: 'Atkinson Hyperlegible Mono', href: 'https://fonts.googleapis.com/css2?family=Atkinson+Hyperlegible+Mono:wght@400;700&display=swap' } }, designSystems: [] };
writeFileSync(join(P, 'deck.json'), JSON.stringify(deck)); writeFileSync(join(P, 'deck.css'), css); for (const id of order) writeFileSync(join(P, 'slides', id + '.html'), slides[id]);
console.log(order.map(id => `${id} ${slides[id].length}`).join('  '));
