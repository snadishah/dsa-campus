// Small helpers for the page.
export const $ = q => document.querySelector(q);
export function el(tag, cls = '', inside = null) {
  const e = document.createElement(tag);
  if (cls) e.className = cls;
  if (inside != null) add(e, inside);
  return e;
}
export function add(e, inside) {
  for (const x of [inside].flat(9)) if (x != null && x !== false) e.append(x);
  return e;
}
export function button(cls, inside, click, label = '') {
  const b = el('button', cls, inside);
  b.type = 'button';
  b.onclick = click;
  if (label) {
    b.setAttribute('aria-label', label);
    b.title = label;
  }
  return b;
}
// **bold** and `code` in the short texts
export function rich(text, e = el('span')) {
  e.textContent = '';
  for (const part of String(text).split(/(\*\*[^*]+\*\*|`[^`]+`)/)) {
    if (part.startsWith('**')) e.append(el('b', '', part.slice(2, -2)));
    else if (part.startsWith('`')) e.append(el('code', '', part.slice(1, -1)));
    else if (part) e.append(part);
  }
  return e;
}
const ICON = {
  play: '<path d="M7 4.5v15l12-7.5z" fill="currentColor"/>',
  pause: '<path d="M8 5v14M16 5v14" stroke-width="3.2"/>',
  next: '<path d="M9 5l7 7-7 7"/>',
  prev: '<path d="M15 5l-7 7 7 7"/>',
  first: '<path d="M18 5l-7 7 7 7M6 5v14"/>',
  last: '<path d="M6 5l7 7-7 7M18 5v14"/>',
  close: '<path d="M6 6l12 12M18 6L6 18"/>',
  plus: '<path d="M12 5v14M5 12h14"/>',
  minus: '<path d="M5 12h14"/>',
  down: '<path d="M5 9l7 7 7-7"/>',
  check: '<path d="M4.5 12.5l5 5 10-11"/>',
  find: '<circle cx="10.5" cy="10.5" r="6.5"/><path d="M15.5 15.5L21 21"/>',
  heart:
    '<path d="M12 20S3.5 14.6 3.5 8.9A4.6 4.6 0 0112 6.6a4.6 4.6 0 018.500 2.300C20.500 14.600 12 20 12 20z" fill="currentColor"/>',
  star: '<path d="M12 3l2.800 5.900 6.400.800-4.700 4.500 1.200 6.400L12 17.500l-5.700 3.100 1.200-6.400L2.800 9.700l6.400-.800z" fill="currentColor"/>',
  code: '<path d="M8 6l-6 6 6 6M16 6l6 6-6 6"/>',
  again: '<path d="M5 12a7 7 0 107-7H7M10 2L7 5l3 3"/>',
  sound: '<path d="M4 9.500v5h4l5 4v-13l-5 4zM17 9a4.500 4.500 0 010 6"/>',
};
export function icon(name) {
  const s = el('span', 'i');
  s.innerHTML = `<svg viewBox="0 0 24 24" aria-hidden="true">${ICON[name]}</svg>`;
  return s;
}

// what is remembered between visits
const KEY = 'dsa-campus';
let memory = {};
try {
  memory = JSON.parse(localStorage.getItem(KEY)) || {};
} catch {
  /* private window: nothing is remembered */
}
export const saved = { tours: {}, stars: {}, viva: '', ...memory };
export function save() {
  try {
    localStorage.setItem(KEY, JSON.stringify(saved));
  } catch {
    /* see above */
  }
}
