// the two typefaces of the app, from node_modules/@fontsource, for the local tools
import { readFileSync } from 'node:fs';
const DIR = { 'Atkinson Hyperlegible Next': 'atkinson-hyperlegible-next', 'Atkinson Hyperlegible Mono': 'atkinson-hyperlegible-mono' };
export const fontFile = (family, w) => `node_modules/@fontsource/${DIR[family]}/files/${DIR[family]}-latin-${w}-normal.woff2`;
// url(x) for the browser tools, or a data: URI for the offline file
export const faces = (how = f => '/font/' + f) => Object.keys(DIR).flatMap(f => [400, 700].map(w => `@font-face{font-family:'${f}';font-weight:${w};src:url(${how(fontFile(f, w))})}`)).join('');
export const inline = f => `data:font/woff2;base64,${readFileSync(f).toString('base64')}`;
