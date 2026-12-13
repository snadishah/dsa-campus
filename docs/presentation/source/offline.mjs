// makes one HTML file of the deck that needs no internet: node offline.mjs <clips dir> <out.html>
import { readFileSync, writeFileSync } from 'node:fs'; import { dirname, join } from 'node:path'; import { fileURLToPath } from 'node:url'; import { faces, inline } from './fonts.mjs';
const [,, M, OUT] = process.argv, D = dirname(fileURLToPath(import.meta.url)), P = join(D, 'project'), deck = JSON.parse(readFileSync(join(P, 'deck.json')));
const type = f => f.endsWith('mp4') ? 'video/mp4' : f.endsWith('png') ? 'image/png' : 'image/jpeg', blob = {};
for (const [f, id] of Object.entries(JSON.parse(readFileSync(join(D, 'media.json'))))) blob['/_blob/' + id] = `data:${type(f)};base64,${readFileSync(join(M, f)).toString('base64')}`;
const TICK = '<svg class="tick-icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="10"/><path d="M7.5 12.5l3 3 6-6.5"/></svg>';
const slides = deck.order.map(id => readFileSync(join(P, 'slides', id + '.html'), 'utf8').replace(/<aside>[\s\S]*?<\/aside>/, '').replace(/<x-icon[^>]*><\/x-icon>/g, TICK)
  .replace(/<img class="(bleed|clip)" src="([^"]+)" data-video="([^"]+)"( data-video-loop="off")? alt="([^"]*)">/g, (m, cls, s, v, off, alt) => `<video class="${cls}" muted playsinline preload="auto"${off ? '' : ' loop'} poster="${blob[s]}" src="${blob[v]}" aria-label="${alt}"></video>`).replace(/src="(\/_blob\/[^"]+)"/g, (m, s) => `src="${blob[s]}"`)).join('\n');
const css = `*{margin:0}html,body{height:100%;background:#0b1a30;overflow:hidden}h1,h2,h3,p{overflow-wrap:break-word;text-wrap:pretty}x-shape{display:block;border-radius:50%;box-sizing:border-box}
#deck{position:absolute;left:50%;top:50%;width:1920px;height:1080px;margin:-540px 0 0 -960px;overflow:hidden;cursor:none}
#deck>section{position:absolute;inset:0;width:1920px;height:1080px;box-sizing:border-box;overflow:hidden;isolation:isolate;display:none}#deck>section.on{display:block;animation:arrive .3s both}#deck>section.off{display:block}.bleed{z-index:-1}@keyframes arrive{from{opacity:0}to{opacity:1}}
#hint{position:fixed;left:50%;bottom:26px;transform:translateX(-50%);background:#0a3d7c;color:#f4f7fb;font:700 17px 'Atkinson Hyperlegible Next',sans-serif;padding:12px 20px;border-radius:9px;border:2px solid #f4f7fb;transition:opacity .4s;white-space:nowrap}#hint.gone{opacity:0}
@media print{@page{size:1920px 1080px;margin:0}html,body{overflow:visible;height:auto}#hint{display:none}#deck{position:static;margin:0;transform:none!important;height:auto;overflow:visible}#deck>section{display:block!important;position:relative;break-after:page;animation:none!important}}`;
const js = `const S=[...document.querySelectorAll('#deck>section')],D=document.getElementById('deck'),H=document.getElementById('hint');let i=0,k=0;
const steps=n=>[...S[n].querySelectorAll('.fragment')];
const fit=()=>D.style.transform='scale('+Math.min(innerWidth/1920,innerHeight/1080)+')';addEventListener('resize',fit);fit();
function show(n,end){if(n<0||n>=S.length)return;const old=S[i],same=n===i&&old.classList.contains('on');S.forEach(s=>s.classList.remove('off'));if(!same){old.classList.remove('on');old.classList.add('off');old.querySelectorAll('video').forEach(v=>v.pause());setTimeout(()=>old.classList.remove('off'),320)}
i=n;const s=S[i];s.classList.remove('off');D.append(s);k=end?steps(i).length:0;steps(i).forEach((f,j)=>f.classList.toggle('visible',j<k));s.classList.add('on');s.querySelectorAll('video').forEach(v=>{v.currentTime=0;v.play().catch(()=>{})});document.body.style.background=getComputedStyle(s).backgroundColor;history.replaceState(null,'','#'+(i+1))}
const next=()=>{const f=steps(i);if(k<f.length)f[k++].classList.add('visible');else show(i+1)},back=()=>{const f=steps(i);if(k>0)f[--k].classList.remove('visible');else show(i-1,true)};
const full=()=>document.fullscreenElement?document.exitFullscreen():document.documentElement.requestFullscreen();
addEventListener('keydown',e=>{if(e.metaKey||e.ctrlKey||e.altKey)return;H.classList.add('gone');const key=e.key;if(['ArrowRight','ArrowDown','PageDown',' ','Enter'].includes(key)){e.preventDefault();next()}else if(['ArrowLeft','ArrowUp','PageUp','Backspace'].includes(key)){e.preventDefault();back()}else if(key==='Home')show(0);else if(key==='End')show(S.length-1);else if(key==='f'||key==='F')full();else if(key==='r'||key==='R')show(i)});
addEventListener('click',()=>{H.classList.add('gone');next()});show(Math.max(0,Math.min(S.length-1,(parseInt(location.hash.slice(1))||1)-1)));setTimeout(()=>H.classList.add('gone'),7000);`;
writeFileSync(OUT, `<!doctype html>
<html lang="en"><head><meta charset="utf-8"><title>${deck.title}</title><style>${faces(inline)}${css}
${readFileSync(join(P, 'deck.css'), 'utf8')}</style></head><body><div id="deck">
${slides}
</div><div id="hint">F: full screen. Right arrow or a click: next. Left arrow: back.</div><script>${js}</script></body></html>`); console.log(OUT, (readFileSync(OUT).length / 1e6).toFixed(1), 'MB');
