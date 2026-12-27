// Small things that every page uses.
import { ICONS } from './icons.js'
export const $ = s => document.querySelector(s), h = (t, p, ...c) => { const [n, ...k] = t.split('.'), e = document.createElement(n || 'div'); e.className = k.join(' '); for (const a in p || {}) a.startsWith('on') ? e.addEventListener(a.slice(2), p[a]) : a in e ? e[a] = p[a] : e.setAttribute(a, p[a]); e.append(...c.flat().filter(x => x || x === 0)); return e }, ic = n => h('i', { ariaHidden: 'true' }, ICONS[n]), btn = (i, s, c, f) => h('button.btn.' + c, { onclick: f }, i && ic(i), s)
export const mb = n => n < 1e6 ? `${Math.ceil(n / 1e3)} KB` : `${Math.round(n / 1e6)} MB`
export const icons = () => document.querySelectorAll('[data-i]').forEach(e => { if (!e.dataset.done) { e.dataset.done = 1; e.prepend(ic(e.dataset.i)) } })
/* the clock and date of the status bar, like on the board */
export const clock = () => { const t = new Date(), c = $('#clock'), d = $('#date'); if (c) c.textContent = t.toLocaleTimeString('en-GB', { hour: '2-digit', minute: '2-digit' }); if (d) d.textContent = t.toLocaleDateString('en-GB', { weekday: 'short', day: 'numeric', month: 'short' }).replace(',', ''); setTimeout(clock, 60000 - Date.now() % 60000) }
export const downloads = async () => { try { const r = await fetch('files/apps.json'); return r.ok ? await r.json() : null } catch { return null } }
