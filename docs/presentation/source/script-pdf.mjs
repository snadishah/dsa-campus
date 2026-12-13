// node script-pdf.mjs <slide pictures dir> <out.pdf>   the script as an A4 PDF: who says what, with a small picture of each slide
import { chromium } from 'playwright'; import { readFileSync } from 'node:fs'; import { join } from 'node:path';
import { faces, inline } from './fonts.mjs'; import { NAMES, INSTRUCTOR, BUBBLE } from './script.mjs'; import { rows } from './notes.mjs';
const [,, SHOTS, OUT] = process.argv, esc = t => t.replace(/&/g, '&amp;').replace(/</g, '&lt;');
const pic = r => `data:image/png;base64,${readFileSync(join(SHOTS, `${String(r.n).padStart(2, '0')}-${r.id}.png`)).toString('base64')}`;
const part = w => rows.filter(r => r.who === w);
const end = w => { const p = part(w); return [p[0].from, p.at(-1).to]; };
// short, plain answers for the questions sir is most likely to ask
const QA = [
  ['Why is bubble sort so slow?', 'It only swaps two neighbours at a time, so it has to go over the list again and again: about n × n steps. Merge sort keeps cutting the list in half, so it needs about n × log n steps, far fewer.'],
  ['How did you time it?', `With the speed test inside DSA Campus, on a MacBook, with the same million random numbers for both. Bubble sort took ${BUBBLE} minutes, merge sort 0.13 seconds.`],
  ['How does C++ run in the browser?', 'We wrote our own small C++ runner, in C++, and turned it into WebAssembly, which every browser can run. That is how it can stop after each line and show the picture.'],
  ['Is it the same as real C++?', 'Yes. We checked it: all 37 lesson programs print exactly the same with the g++ compiler and in our app.'],
  ['Where is the map from?', 'OpenStreetMap, a free map of the world. We took the NUST buildings and roads from it.'],
];
const html = `<!doctype html><meta charset=utf-8><title>DSA Campus: the 2-minute talk</title><style>${faces(inline)}
@page{size:A4;margin:16mm 16mm 16mm}*{margin:0;box-sizing:border-box}
body{font:11pt/1.4 'Atkinson Hyperlegible Next',Arial,sans-serif;color:#12233a}
h1{font-size:24pt;line-height:1.1;color:#0a3d7c}h2{font-size:14pt;line-height:1.2}
.sub{color:#4d5d72;margin-top:4pt}
table{width:100%;border-collapse:collapse;margin-top:12pt}td,th{text-align:left;padding:6pt 8pt;border-bottom:1px solid #cfd8e3}th{font-size:9.5pt;color:#4d5d72;font-weight:700}
.n{display:inline-block;width:18pt;height:18pt;border-radius:5pt;background:#0a3d7c;color:#fff;text-align:center;font-weight:700;line-height:18pt}
.who{display:flex;align-items:center;gap:8pt;margin-top:16pt;padding-bottom:5pt;border-bottom:2px solid #0a3d7c;break-after:avoid}.who .t{margin-left:auto;color:#4d5d72;font-weight:700}
.row{display:flex;gap:12pt;margin-top:9pt;break-inside:avoid}.row img{width:58mm;height:auto;border-radius:3pt;border:1px solid #cfd8e3;flex:none}
.say{font-size:13pt;line-height:1.45}.when{font-size:9.5pt;font-weight:700;color:#4d5d72;margin-bottom:2pt}
.box{background:#e9eef3;border-radius:6pt;padding:10pt 12pt;margin-top:12pt;break-inside:avoid}.box h2{margin-bottom:5pt}
ul{padding-left:14pt}li{margin-top:3pt}.q{font-weight:700;margin-top:7pt}.q:first-of-type{margin-top:0}
.qa{break-before:page}</style>
<h1>DSA Campus: the 2-minute talk</h1>
<p class="sub">Data Structures and Algorithms, CS-250 · Instructor: ${INSTRUCTOR} · SEECS, NUST</p>
<table><tr><th></th><th>Who</th><th>Slides</th><th>Time</th></tr>
${NAMES.map((n, i) => { const p = part(i + 1), [a, b] = end(i + 1); return `<tr><td><span class="n">${i + 1}</span></td><td><b>${n}</b></td><td>${p.map(r => r.n).join(' and ')}</td><td>${a} to ${b}</td></tr>`; }).join('')}</table>
${NAMES.map((n, i) => { const [a, b] = end(i + 1); return `<div class="who"><span class="n">${i + 1}</span><h2>${n}</h2><span class="t">${a} to ${b}</span></div>
${part(i + 1).map(r => `<div class="row"><img src="${pic(r)}" alt="Slide ${r.n}"><div><p class="when">Slide ${r.n} · ${r.from}</p><p class="say">${esc(r.text)}</p></div></div>`).join('')}`; }).join('')}
<div class="box"><h2>Before you start</h2><ul>
<li>Each of you says only your own two slides, about 30 seconds. When your last line ends, the next person starts.</li>
<li>Right arrow: next slide. The clips start by themselves.</li>
<li>Speak slowly. Practise once together with a timer: the whole talk should end at about 2:00.</li>
</ul></div>
<div class="box qa"><h2>If sir asks</h2>${QA.map(([q, a]) => `<p class="q">${q}</p><p>${a}</p>`).join('')}</div>`;
const br = await chromium.launch({ channel: 'chrome' }), p = await br.newPage();
await p.setContent(html); await p.evaluate(() => document.fonts.ready);
// the slide pictures as small JPEGs, so the PDF stays small
await p.evaluate(async () => { for (const im of document.images) { await im.decode(); const c = document.createElement('canvas'); c.width = 880; c.height = 495; c.getContext('2d').drawImage(im, 0, 0, 880, 495); im.src = c.toDataURL('image/jpeg', 0.82); await im.decode(); } });
await p.pdf({ path: OUT, format: 'A4', printBackground: true, preferCSSPageSize: true }); await br.close(); console.log(OUT);
