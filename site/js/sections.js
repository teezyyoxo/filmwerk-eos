// Compare film stocks using the camera’s own samples.
import { T, currentLang as lang } from './i18n.js';

const REPO = 'https://github.com/teezyyoxo/filmwerk-eos';
const esc = (s) => String(s).replace(/[&<>"']/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' })[c]);

// ---------------------------------------------------------------- films
// One large frame and the shelf beside it: picking a film develops the frame again with it, as a print
// comes up in the developer. The frame opens larger in the lightbox, which steps through the shelf.

const tabs = document.getElementById('shelves');
const grid = document.getElementById('films-grid');
const view = document.getElementById('film-view');
const frame = view.querySelector('.view-frame');
const big = frame.querySelector('img');
const lb = document.getElementById('lightbox');
const still = matchMedia('(prefers-reduced-motion: reduce)');
let shelves = [], current = 0, shown = [], at = 0, seen = false;

function drawTabs() {
  tabs.innerHTML = shelves.map((s, i) =>
    `<button role="tab" aria-selected="${i === current}" class="${i === current ? 'on' : ''}" data-i="${i}">` +
    `${esc(T('shelf.' + s.shelf))}<span>${s.films.length}</span></button>`).join('');
}
// how many film stocks are measured against the real film, from each one's state (ml-dev/films/states.py)
function drawState() {
  const all = shelves.flatMap((s) => s.films);
  const names = (kind) => all.filter((f) => f.state === kind).map((f) => f.name);
  document.getElementById('films-state').innerHTML =
    T('films.state', all.length, names('measured'), names('style').length, names('impression').length, names('own'));
}
function drawShelf() {
  shown = shelves[current].films;
  grid.innerHTML = shown.map((f, i) => `
    <li><button class="film${i === at ? ' on' : ''}" data-i="${i}" aria-pressed="${i === at}">
      <img src="fos/films/${f.key}.jpg" alt="" loading="lazy" decoding="async">
      <b>${esc(f.name)}</b>
      <span>ISO ${esc(f.iso)} · ${esc(f.process)}</span>
    </button></li>`).join('');
}
function caption() {
  const f = shown[at];
  const c = view.querySelector('figcaption');
  c.querySelector('b').textContent = f.name;
  c.querySelector('.spec').textContent = `ISO ${f.iso} · ${f.process}`;
  c.querySelector('p').innerHTML = `${esc(f.desc)}<br><span class="state">${esc(lang() === 'th' ? f.state_th : f.state_en)}</span>`;
  frame.setAttribute('aria-label', T('films.open') + ': ' + f.name);
}
// full: from bare paper, the first time the frame is seen; otherwise the short, light re-develop
function develop(full) {
  big.classList.remove('developing', 'redeveloping');
  if (still.matches) return;
  void big.offsetWidth;
  big.classList.add(full ? 'developing' : 'redeveloping');
}
// show film i of the shelf in the large frame; once the frame has been seen, each change develops it again
function pick(i) {
  at = i;
  const f = shown[at];
  for (const b of grid.querySelectorAll('.film')) {
    const on = Number(b.dataset.i) === at;
    b.classList.toggle('on', on);
    b.setAttribute('aria-pressed', on);
  }
  caption();
  big.alt = f.name;
  big.onload = () => { if (seen) develop(false); };
  big.src = `fos/films/${f.key}.jpg`;
}
tabs.addEventListener('click', (e) => {
  const b = e.target.closest('button');
  if (!b) return;
  current = Number(b.dataset.i);
  at = 0;
  drawTabs(); drawShelf(); pick(0);
  grid.scrollTop = 0;
});
grid.addEventListener('click', (e) => { const b = e.target.closest('.film'); if (b) pick(Number(b.dataset.i)); });

// the first time the frame comes into view it develops as it rises into the page; the image is
// there all along, so nothing waits on this
if (!still.matches && 'IntersectionObserver' in window) {
  new IntersectionObserver((list, obs) => {
    if (!list.some((x) => x.isIntersecting)) return;
    seen = true; obs.disconnect(); develop(true);
  }, { threshold: 0.02 }).observe(frame);
} else {
  seen = true;
}

function openFilm(i) {
  at = (i + shown.length) % shown.length;
  const f = shown[at];
  lb.querySelector('img').src = `fos/films/${f.key}.jpg`;
  lb.querySelector('img').alt = f.name;
  lb.querySelector('figcaption').innerHTML = `<b>${esc(f.name)}</b> ISO ${esc(f.iso)} · ${esc(f.process)}<br><span>${esc(f.desc)}</span>` +
    `<br><span>${esc(lang() === 'th' ? f.state_th : f.state_en)}</span>`;
  lb.hidden = false;
  document.body.classList.add('noscroll');
}
function closeFilm() { lb.hidden = true; document.body.classList.remove('noscroll'); pick(at); }
frame.addEventListener('click', () => openFilm(at));
lb.querySelector('.lb-x').addEventListener('click', closeFilm);
lb.querySelector('.prev').addEventListener('click', () => openFilm(at - 1));
lb.querySelector('.next').addEventListener('click', () => openFilm(at + 1));
lb.addEventListener('click', (e) => { if (e.target === lb) closeFilm(); });
addEventListener('keydown', (e) => {
  if (lb.hidden) return;
  if (e.key === 'Escape') closeFilm();
  if (e.key === 'ArrowLeft') openFilm(at - 1);
  if (e.key === 'ArrowRight') openFilm(at + 1);
  e.stopImmediatePropagation();
}, true);

fetch('fos/films.json').then((r) => r.json()).then((films) => {
  shelves = films;
  drawTabs(); drawShelf(); pick(0); drawState();
}).catch((e) => {
  console.warn('films:', e);
  grid.innerHTML = `<li class="muted"><a class="link" href="${REPO}/blob/main/FILMS.md">${esc(T('films.none'))} →</a></li>`;
});
document.addEventListener('mfilm:lang', () => {
  if (shelves.length) { drawTabs(); drawState(); caption(); }
});
