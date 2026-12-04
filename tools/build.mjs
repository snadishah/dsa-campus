// Joins the screen, the fonts and the engine into dist/: index.html, app.js and app.css.
// Nothing else is needed, so the app also opens with a double click and without internet.
import * as esbuild from 'esbuild';
import { copyFileSync, statSync } from 'node:fs';

await esbuild.build({
  entryPoints: { app: 'screen/main.js' },
  outdir: 'dist',
  bundle: true,
  format: 'iife',
  target: 'es2022',
  minify: true,
  loader: { '.woff2': 'dataurl' },
  logLevel: 'error',
  external: ['fs', 'path', 'url'],
});
copyFileSync('screen/index.html', 'dist/index.html');
console.log(
  `dist/ is ready (${(['app.js', 'app.css'].reduce((n, f) => n + statSync('dist/' + f).size, 0) / 1e6).toFixed(1)} MB)`,
);
