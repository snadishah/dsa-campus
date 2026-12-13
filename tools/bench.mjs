// node tools/bench.mjs <test> <line> <n> [repeats]   times one speed-test line of the engine, e.g. 0 0 1000000 = bubble sort on a million numbers (about an hour)
import create from '../dist/engine.js';
const M = await create(), [t, l, n, reps = 1] = process.argv.slice(2).map(Number);
for (let r = 0; r < reps; r++) console.log(t, l, n, M.ccall('api_measure', 'number', ['number', 'number', 'number'], [t, l, n]).toFixed(2), 'ms');
