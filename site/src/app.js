import { ICONS } from './icons.js'; import { fetchParts, install, look, Stop } from './board.js'
const $ = s => document.querySelector(s), h = (t, p, ...c) => { const [n, ...k] = t.split('.'), e = document.createElement(n || 'div'); e.className = k.join(' '); for (const a in p || {}) a.startsWith('on') ? e.addEventListener(a.slice(2), p[a]) : a in e ? e[a] = p[a] : e.setAttribute(a, p[a]); e.append(...c.flat().filter(x => x || x === 0)); return e }, ic = n => h('i', { ariaHidden: 'true' }, ICONS[n]), btn = (i, s, c, f) => h('button.btn.' + c, { onclick: f }, i && ic(i), s)
const box = $('#box'), log = $('#log'), say = s => { if (/^MAC/.test(s)) return; log.textContent = (log.textContent + s + '\n').slice(-60000) }; let info, port, transport, loader, busy = false, wake
const show = (...c) => box.replaceChildren(...c.flat().filter(Boolean)), page = (icon, color, title, text, ...more) => show(h('div.top', {}, h('div.round.' + color, {}, ic(icon)), h('div', {}, h('h2', {}, title), h('p', { ariaLive: 'polite' }, text))), ...more), row = (...b) => h('div.row', {}, ...b)
const spin = (t, s) => page('circle-notch', 'spin', t, s)
async function release() { try { await transport?.disconnect() } catch { } transport = loader = null; try { await wake?.release() } catch { } wake = null; busy = false }
addEventListener('beforeunload', e => { if (busy === 'writing') e.preventDefault() })

/* ---- the steps ---- */
function start() {
  const v = info ? `Version ${info.version}, the newest one.` : 'Looking for the newest version.'
  if (!navigator.serial) return page('browser', 'cor', /Android|iPhone|iPad/i.test(navigator.userAgent) ? 'Open this page on a computer' : 'This browser can\'t reach the board', 'Use Chrome, Edge or Firefox (151 or newer) on a Windows, Mac or Linux computer.', row(btn('desktop', 'Copy the address', 'amb', e => { navigator.clipboard.writeText(location.href); e.currentTarget.lastChild.textContent = 'Copied' })))
  page('plugs-connected', 'amb', 'Install hands OS', v, h('ol', {}, h('li', {}, 'Plug the USB cable into the port marked ', h('b', {}, 'USB TO UART'), ', and into your computer.'), h('li', {}, 'Close other programs that use the board, like VS Code or hands Agents.'), h('li', {}, 'Press ', h('b', {}, 'Connect'), ', click your board in the list, and press Connect there.')), row(btn('usb', 'Connect', 'amb', () => connect(true)), h('button.link', { onclick: () => connect(false) }, 'My board isn\'t in the list')))
}
async function connect(filter) {
  try { port = await navigator.serial.requestPort(filter ? { filters: [{ usbVendorId: 0x1A86 }, { usbVendorId: 0x303A }] } : {}) } catch (e) { say(String(e)); if (e.name !== 'NotFoundError') return fail(e); return none(filter) }
  await check()
}
function none(filter) { page('warning-circle', 'amb', 'No board was picked', filter ? 'If the list was empty, go through these:' : 'Pick the port that appears when you plug the board in.', h('ul', {}, h('li', {}, 'Use the port marked USB TO UART, not the one marked USB.'), h('li', {}, 'Try another cable. Some only charge.'), h('li', {}, 'On Windows the board may need the CH343 driver from the maker of its USB chip, WCH.')), row(btn('usb', 'Try again', 'amb', () => connect(true)), h('button.link', { onclick: () => connect(false) }, 'Show every port'))) }
async function open(baud) { const { ESPLoader, Transport } = await import('esptool-js'); transport = new Transport(port, false); loader = new ESPLoader({ transport, baudrate: baud, romBaudrate: 115200, terminal: { clean() { }, writeLine: say, write: say } }) }
async function check() {
  if (busy) return; busy = true; spin('Looking at your board', 'This takes a few seconds. Nothing is changed yet.')
  try {
    info ||= await load(); const table = await get(info.parts.find(p => p.name === 'layout').file, () => { }); let r
    for (const b of [921600, 460800, 115200]) { try { await open(b); r = await look(loader, table); break } catch (e) { if (e instanceof Stop || b === 115200) throw e; say(`${b}: ${e.message}`); try { await transport.disconnect() } catch { } await new Promise(x => setTimeout(x, 600)) } }
    busy = false; found(r)
  } catch (e) { fail(e, true) }
}
let last
function found(r) {
  last = r
  if (r.known) return page('check-circle', 'grn', `hands OS ${r.version} is on this board`, r.version === info.version ? 'That is the newest version. If it doesn\'t start or behaves strangely, repair it.' : `Version ${info.version} is newer.`, h('p.note', {}, 'Songs, apps, settings and Wi-Fi stay on the board.'), row(btn('arrows-clockwise', r.version === info.version ? 'Repair' : `Install ${info.version}`, 'amb', () => write(true)), btn('x', 'Not now', 'dim', leave)), h('details', {}, h('summary', {}, 'Start completely fresh instead'), h('p', {}, 'Erases everything stored on the board: songs, apps, settings and Wi-Fi. A memory card is not touched.'), btn('broom', 'Erase and install', 'cor', sure)))
  page('lightning', 'amb', r.ours ? 'hands OS isn\'t complete on this board' : 'Ready for hands OS', 'This is the right board.', h('p.note', {}, 'Installing replaces the program that is on the board now, and everything stored on it. A memory card is not touched.'), row(btn('download-simple', `Install hands OS ${info.version}`, 'amb', () => write(false)), btn('x', 'Not now', 'dim', leave)))
}
const sure = () => page('warning-circle', 'cor', 'Erase everything?', 'Songs, apps, settings, saved games and Wi-Fi on the board will be gone. This can\'t be undone.', row(btn('broom', 'Yes, erase and install', 'cor', () => write(false)), btn('x', 'Go back', 'dim', () => found(last))))
async function leave() { busy = true; try { await loader?.after('hard_reset') } catch { } await release(); start() }
const LABEL = { app: 'Writing hands OS', start: 'Writing the start-up part', storage: 'Preparing the storage' }
async function write(keep) {
  if (busy) return; busy = true; const bar = h('b'), pct = h('span.pct', {}, '0%'), what = h('span', {}, 'Downloading'), set = (k, s) => { bar.style.width = k * 100 + '%'; pct.textContent = Math.floor(k * 100) + '%'; if (s) what.textContent = s }
  page('circle-notch', 'spin', 'Installing hands OS', 'Leave the cable in and this page open. It takes about two minutes.', h('div.bar', { role: 'progressbar' }, bar), h('div.under', {}, what, pct)); const t = Date.now()
  try { try { wake = await navigator.wakeLock?.request('screen') } catch { } const parts = await fetchParts(info.parts.filter(p => !keep || p.keep), get, k => set(k * .1)); busy = 'writing'; await install(loader, parts, keep, (k, p) => set(.1 + k * .9, k === 1 ? 'Checked' : LABEL[p?.name] || 'Writing')); await loader.after('hard_reset'); await release(); say(`Done in ${Math.round((Date.now() - t) / 1000)} s`); done(keep) } catch (e) { fail(e, false, keep) }
}
function done(keep) { page('check', 'grn', 'hands OS is on your board', keep ? 'It restarts now, with everything you had.' : 'It restarts now. You can unplug the cable, or leave it in for power.', h('ol', {}, ...(keep ? [] : [h('li', {}, 'On the board, open ', h('b', {}, 'Settings > Network'), ' and connect to Wi-Fi.')]), h('li', {}, 'Open the ', h('b', {}, 'App Store'), ' on the board and install a game.'), h('li', {}, 'New versions come by themselves: ', h('b', {}, 'Settings > Version'), '.')), h('p.note', {}, 'Screen still dark? Press RESET on the board, or unplug it and plug it in again.'), row(btn('plugs-connected', 'Set up another board', 'amb', start))) }
async function fail(e, early, keep) {
  say('! ' + (e.stack || e)); const wrote = busy === 'writing'; await release(); const m = String(e.message || e), used = /open|in use|access|lost/i.test(m) && early
  if (e.kind === 'chip') return page('warning-circle', 'cor', 'This board won\'t work', m + ' Nothing was changed.', row(btn('usb', 'Try another board', 'amb', start)))
  if (e.kind === 'storage') return page('warning-circle', 'amb', 'Installed, but without board storage', 'hands OS starts, but songs and apps can only be kept on a memory card. Please try once more.', row(btn('arrows-clockwise', 'Try again', 'amb', check)))
  if (e.kind === 'download' || /fetch|network|HTTP/i.test(m)) return page('warning-circle', 'cor', 'The download didn\'t work', `${e.kind ? m : 'Check the internet connection.'} ${wrote ? '' : 'Nothing was changed on the board.'}`, row(btn('arrows-clockwise', 'Try again', 'amb', port ? check : start)))
  page('warning-circle', 'cor', used ? 'The board is busy' : wrote ? 'It stopped before it was finished' : 'The board doesn\'t answer', used ? 'Another program is using it. Close VS Code, hands Agents or other programs that use the board.' : wrote ? 'Nothing is broken for good. Plug the cable in firmly and install again.' : 'Bring it into install mode by hand:', !used && h('ol', {}, h('li', {}, 'Hold down ', h('b', {}, 'BOOT'), ' on the back of the board.'), h('li', {}, 'Press and let go of ', h('b', {}, 'RESET'), '.'), h('li', {}, 'Let go of BOOT, then try again.')), row(btn('arrows-clockwise', 'Try again', 'amb', check), btn('usb', 'Pick the board again', 'dim', start)))
}

/* ---- files ---- */
async function get(f, on) { const r = await fetch(f, { cache: 'no-cache' }); if (!r.ok) throw Error(`HTTP ${r.status} ${f}`); const rd = r.body.getReader(), c = []; let n = 0; for (;;) { const { done, value } = await rd.read(); if (done) break; c.push(value); n += value.length; on(n) } const o = new Uint8Array(n); let a = 0; for (const x of c) { o.set(x, a); a += x.length } return o }
const load = async () => { const r = await fetch('files/install.json', { cache: 'no-cache' }); if (!r.ok) throw Error('HTTP ' + r.status); return r.json() }
start(); load().then(i => { info = i; $('#ver').textContent = `Newest version: ${i.version}`; $('#news').textContent = i.notes; if (!busy && !port) start() }).catch(e => say(String(e)))
document.querySelectorAll('[data-i]').forEach(e => e.prepend(ic(e.dataset.i))); $('#copylog').onclick = e => { navigator.clipboard.writeText(log.textContent); e.currentTarget.textContent = 'Copied' }
fetch('files/apps.json').then(r => r.ok ? r.json() : 0).then(a => { if (!a) return; const mb = n => n < 1e6 ? `${Math.ceil(n / 1e3)} KB` : `${Math.round(n / 1e6)} MB`; $('#dev').href = a.developer.url; $('#devinfo').textContent = `Version ${a.developer.version}, ${mb(a.developer.size)}, Windows`; $('#agentsinfo').textContent = `${mb(a.agents.size)}, Windows, needs Python 3` }).catch(() => { })
