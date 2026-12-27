// The guide for making games: the starter can be played and changed right on the page.
import { $, h, ic, icons, clock, downloads, mb } from './ui.js'; import { buildPackage } from '../../developer/core/pack.js'
import { color } from './color.js'; import KIT from '../../developer/core/kit.lua'; import GAME from '../../developer/templates/game/main.lua'; import TOOL from '../../developer/templates/tool/main.lua'; import GUIDE from '../../developer/templates/GUIDE.md'
icons(); clock()
downloads().then(a => { if (!a) return; document.querySelectorAll('.dev').forEach(e => e.href = a.developer.url); $('#devinfo').textContent = `Version ${a.developer.version}, ${mb(a.developer.size)}, for Windows` })
const copy = (b, s) => { navigator.clipboard.writeText(s); const l = b.lastChild, t = l.textContent; l.textContent = 'Copied'; setTimeout(() => l.textContent = t, 1800) }
$('#ai').onclick = e => copy(e.currentTarget, `${GUIDE}\n\nThis is a complete example:\n\n\`\`\`lua\n${GAME}\n\`\`\`\n\nWrite one complete main.lua for this game, and nothing else:\n${$('#idea').value.trim()}\n`)

/* ---- code with colors: the text lies over a colored copy of itself ---- */
const area = $('#code'), paint = $('#paint')
const tint = () => { paint.innerHTML = color(area.value) + '\n' }, sync = () => { paint.style.transform = `translate(${-area.scrollLeft}px,${-area.scrollTop}px)` }
area.oninput = () => { tint(); clearTimeout(area.t); area.t = setTimeout(run, 700) }; area.onscroll = sync
area.onkeydown = e => { if (e.key === 'Tab' && !e.shiftKey && area.selectionStart !== undefined && !e.altKey && !area.esc) { e.preventDefault(); area.setRangeText('  ', area.selectionStart, area.selectionEnd, 'end'); area.oninput() } area.esc = e.key === 'Escape' }          // Escape, then Tab leaves the box

/* ---- the board ---- */
const canvas = $('#board'), ctx = canvas.getContext('2d'), said = $('#said'), touch = new Map(); let live, n = 0, busy = false, over = true, last = 0, debt = 0, quick = null, saved = null, night = true, sound = true, audio, when = 0, seen = false, shown = false
const at = e => { const r = canvas.getBoundingClientRect(); return [(e.clientX - r.left) * 800 / r.width, (e.clientY - r.top) * 480 / r.height] }
canvas.onpointerdown = e => { canvas.setPointerCapture(e.pointerId); touch.set(e.pointerId, at(e)); audio ||= new AudioContext({ sampleRate: 44100 }); audio.resume() }; canvas.onpointermove = e => { if (touch.has(e.pointerId)) touch.set(e.pointerId, at(e)) }; canvas.onpointerup = canvas.onpointercancel = e => { const p = touch.get(e.pointerId); touch.delete(e.pointerId); if (p) quick = p }
function run() {
  if (!live) { live = new Worker('js/play.js', { type: 'module' }); live.onmessage = picture; live.onerror = () => { said.textContent = 'This browser can\'t run the preview.' } }
  n++; debt = when = 0; over = busy = false; said.textContent = ''; said.className = ''; $('#go').hidden = true
  live.postMessage({ t: 'open', n, pkg: buildPackage({ 'main.lua': new TextEncoder().encode(area.value) }, { id: 'test', name: 'App', line: '', about: '', version: '1.0', kind: 'game', api: '1', maker: '', c1: 'FFAE00', c2: 'B25C00', kit: 'yes' }, KIT), night, saved, dice: Math.random() * 1e9 | 0 }); loop()
}
function picture({ data: d }) {
  if (d.n !== n) return; busy = false; if (d.log) said.textContent = (said.textContent + d.log).slice(-600)
  if (d.px) ctx.putImageData(new ImageData(d.px, 800, 480), 0, 0); if (d.saved) saved = d.saved; debt = Math.max(0, (d.cost || 0) - 16)
  if (d.over) { over = true; if (d.problem) { said.textContent = d.problem; said.className = 'bad' } else { ctx.fillStyle = '#0B1020'; ctx.fillRect(0, 0, 800, 480); ctx.fillStyle = '#9AA5BC'; ctx.textAlign = 'center'; ctx.font = '600 26px F'; ctx.fillText('The app is closed. Press Restart to open it again.', 400, 246) } }
  if (d.snd && sound && audio) { const k = d.snd.length / 2, b = audio.createBuffer(1, k, 44100), f = b.getChannelData(0); for (let i = 0; i < k; i++) f[i] = d.snd[i * 2] / 32768; const s = audio.createBufferSource(); s.buffer = b; s.connect(audio.destination); if (when < audio.currentTime || when > audio.currentTime + .3) when = audio.currentTime + .03; s.start(when); when += k / 44100 }
}
let chain = 0, asked = 0
function loop() {
  const me = ++chain; last = performance.now(); busy = false
  const go = () => {
    if (me !== chain || over) return; requestAnimationFrame(go); const t = performance.now(); if (busy && t - asked > 5000) { over = true; said.className = 'bad'; said.textContent = 'The game does too much work and stopped answering. Press Restart.'; live.terminate(); live = null; return }
    if (busy || document.hidden || !shown) { if (!busy) last = t; return } const ms = Math.min(100, Math.round(t - last)); if (ms < 15 + debt) return
    last = asked = t; busy = true; const f = [...touch.values()]; if (!f.length && quick) f.push(quick); quick = null; live.postMessage({ t: 'step', n, ms, touch: f, sound: sound && !!audio })
  }; requestAnimationFrame(go)
}
new IntersectionObserver(l => { shown = l[0].isIntersecting }).observe(canvas)
$('#go').onclick = $('#again').onclick = run; $('#night').onclick = e => { night = !night; e.currentTarget.replaceChildren(ic(night ? 'moon' : 'sun'), night ? 'Dark' : 'Light'); run() }; $('#sound').onclick = e => { sound = !sound; e.currentTarget.replaceChildren(ic(sound ? 'speaker-high' : 'speaker-x'), sound ? 'Sound' : 'Silent') }
const pick = (k, first) => { area.value = k === 'tool' ? TOOL : GAME; area.scrollTop = 0; saved = null; tint(); sync(); for (const b of document.querySelectorAll('[data-pick]')) b.setAttribute('aria-pressed', b.dataset.pick === k); if (!first) run() }
document.querySelectorAll('[data-pick]').forEach(b => b.onclick = () => pick(b.dataset.pick)); $('#back').onclick = () => pick($('[data-pick][aria-pressed=true]').dataset.pick); pick('game', true)
$('#keep').onclick = () => { const a = h('a', { href: URL.createObjectURL(new Blob([area.value])), download: 'main.lua' }); a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 5000) }
