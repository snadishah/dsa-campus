// who speaks, in this order, as on the first slide
export const NAMES = ['Syed Muhammad Nadey Ali', 'Maarij Moeen', 'Abdullah Farhan', 'Shayyan Ahmad Siddique'];
// the teacher, as on the first slide
export const INSTRUCTOR = 'Dr. Qaiser Riaz';
import { readFileSync, existsSync } from 'node:fs';
// bubble sort on a real million numbers, measured once by tools/bench.mjs (it takes about an hour): 3,066,796 ms on 6 December 2026
const B = new URL('./bubble.json', import.meta.url), bubble = existsSync(B) ? JSON.parse(readFileSync(B, 'utf8')) : { minutes: 51.1 };
const TENS = ['', '', 'twenty', 'thirty', 'forty', 'fifty', 'sixty', 'seventy', 'eighty', 'ninety'], ONES = ['', 'one', 'two', 'three', 'four', 'five', 'six', 'seven', 'eight', 'nine'];
export const BUBBLE = Math.round(bubble.minutes), SPOKEN = BUBBLE >= 20 && BUBBLE < 100 ? TENS[Math.floor(BUBBLE / 10)] + (BUBBLE % 10 ? '-' + ONES[BUBBLE % 10] : '') : String(BUBBLE);

// [slide, speaker (1 to 4, as in NAMES), what to say]; two slides each, about 30 seconds each
export const SAY = [
  ['title', 1, 'Assalam-o-alaikum. We are Nadey, Maarij, Abdullah and Shayyan, and this is DSA Campus.'],
  ['story', 1, 'In 2007, Barack Obama visited Google and was asked how to sort a million numbers. He said: “I think the bubble sort would be the wrong way to go.” Was he right? Keep that in mind.'],
  ['lesson', 2, 'DSA Campus has thirty-six lessons, from arrays to graphs. Each one shows a short explanation, a picture and the C++ code, and you watch them move together, step by step.'],
  ['campus', 2, 'With one click, the same data moves onto our own NUST campus in 3D. Here the queue is a line of students at the C2 Cafe.'],
  ['exercise', 3, 'Watching is not enough, so we added twelve exercises. You write the code yourself, and the checker shows you the exact case where it goes wrong.'],
  ['game', 3, 'And there is a game with twelve levels, where you are the algorithm. Here you drive the NUST shuttle, and you must always pick the nearest stop first.'],
  ['answer', 4, `So, was Obama right? We sorted a million numbers in DSA Campus. Bubble sort took ${SPOKEN} minutes. Merge sort took about a tenth of a second. So yes, he was right.`],
  ['end', 4, 'Scan the code to try DSA Campus yourself. And the f in the corner? It counted down like recursion, and f of zero is the base case. Thank you!'],
];
export const words = t => t.replace(/\(click\)/g, '').trim().split(/\s+/).length;
