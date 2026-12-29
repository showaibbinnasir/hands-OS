// The first screen: the home screen of hands OS. Same row of apps, same movement, same backgrounds.
import { $, h, ic } from './ui.js'
const pic = (n, alt) => ({ n, alt }), R = 'https://github.com/showaibbinnasir/hands-OS'
const APPS = [
  { name: 'Install', title: 'hands OS', line: 'Turns a 4.3 inch touch board into a small computer. Free, and installed right from this page.', icon: 'download-simple', c: ['#3F6BFF', '#1B2F9E'], bg: 'blue', open: 'Install', to: '#install', cards: [['shield-check', 'Version', 'ver'], ['cpu', 'Board', 'Waveshare 4.3'], ['usb', 'Cable', 'USB TO UART']] },
  { name: 'Make a game', line: 'Take a file that already runs, change it, and send it to every board.', icon: 'code', c: ['#2FCFB0', '#0D6E7A'], bg: 'teal', open: 'Open the guide', to: 'make.html', cards: [['file-zip', 'Starter file', 'Download', 'files/hands-OS-starter-game.zip'], ['play', 'Try it', 'In the browser', 'make.html#try'], ['desktop', 'PC app', 'handsDeveloper', '#pc']] },
  { name: 'App Store', line: 'Get more games and tools', icon: 'storefront', c: ['#1C9AD6', '#1577A8'], bg: 'store', to: '#app-store', art: 1 },
  { name: 'Games', line: 'Seven games, all made by Haider', icon: 'game-controller', c: ['#F2505A', '#7E1F6E'], bg: 'games', to: '#games', games: 1 },
  { name: 'RoboStart', line: 'Plug in a part and see it work. No code needed.', icon: 'robot', c: ['#FFAE00', '#F08A00'], bg: 'robo', to: '#app-robo', art: 1 },
  { name: 'Remote', line: 'Design your own controller. Drag, teach, play.', icon: 'joystick', c: ['#F2604D', '#C93E2C'], bg: 'remote', to: '#app-remote', art: 1 },
  { name: 'Music', line: 'Plays MP3 files', icon: 'music-notes', c: ['#F0508E', '#7A2BC4'], bg: 'music', to: '#app-music', pics: [pic('player', 'The player with cover and controls'), pic('music_home', 'Music on the home screen')] },
  { name: 'Videos', line: 'Films and clips, in full screen', icon: 'film-strip', c: ['#2FCFB0', '#0D6E7A'], bg: 'teal', to: '#app-videos', pics: [pic('videos', 'All videos with a small picture of each'), pic('video', 'The player with its controls')] },
  { name: 'Weather', line: 'Forecast for anywhere', icon: 'cloud-sun', c: ['#FFA85C', '#C4553F'], bg: 'weather', to: '#app-weather', pics: [pic('weather_sun', 'A sunny day'), pic('weather_rain', 'Rain running down the glass')] },
  { name: 'Agents', line: 'Answer your AI agents from the desk', icon: 'terminal-window', c: ['#8BD450', '#2B8A50'], bg: 'agents', to: '#app-agents', pics: [pic('agents', 'The board asks whether a command may run')] },
  { name: 'Files', line: 'Board storage and memory card', icon: 'folder', c: ['#FFC247', '#B5651D'], bg: 'files', to: '#app-files', pics: [pic('files', 'Free space on the board and the card'), pic('files_select', 'Choosing several files')] },
  { name: 'Share', line: 'Files from your PC, without a cable', icon: 'share-network', c: ['#EDE6DB', '#C4BAB3'], ink: 1, bg: 'share', to: '#app-share', art: 1 }
], GAMES = [['tower', 'Iron Bastion'], ['cricket', 'Touch Cricket'], ['brawlers', "Brawlers '87"], ['starfall', 'Starfall'], ['hollowroot', 'Hollowroot']]
const home = $('#home'), track = $('#track'), stage = $('#stage'), name = $('#appname'), bgs = [...home.querySelectorAll('.wall')]; let at = -1, top = 0, moved = false
const tiles = APPS.map((a, i) => h(a.ink ? 'button.app-tile.dk' : 'button.app-tile', { type: 'button', ariaLabel: a.name, style: `--a:${a.c[0]};--b:${a.c[1]}`, onclick: () => { if (moved) return; if (i === at) location.href = a.to; else focus(i) } }, ic(a.icon))); track.replaceChildren(...tiles)
function focus(i, quiet) {
  i = Math.max(0, Math.min(APPS.length - 1, i)); track.style.setProperty('--i', i); if (i === at) return; const a = APPS[at = i]
  tiles.forEach((t, k) => { t.classList.toggle('on', k === i); t.tabIndex = k === i ? 0 : -1 }); name.textContent = a.name; if (!quiet) tiles[i].focus({ preventScroll: true })
  const next = bgs[top = quiet ? 0 : 1 - top], old = bgs[1 - top]; next.style.backgroundImage = `url(bg/${a.bg}.webp)`; next.classList.toggle('art', !!a.art); next.classList.add('on'); old.classList.remove('on')
  const card = ([ico, t, v, to]) => h(to ? 'a.glass' : 'div.glass', to ? { href: to, ...(to.endsWith('.zip') ? { download: '' } : {}) } : {}, ic(ico), h('b', {}, t), v === 'ver' ? h('span.ver', {}, document.querySelector('#known')?.textContent || '...') : h('span', {}, v))
  stage.replaceChildren(h('div.say', {}, h('h1', {}, a.title || a.name), h('p', {}, a.line), h('a.pill', { href: a.to }, a.open || 'Open')), a.cards ? h('div.cards', {}, ...a.cards.map(card)) : a.pics ? h('div.cards.pics', {}, ...a.pics.map(p => h('a', { href: a.to }, h('img', { src: `pics/${p.n}.webp`, alt: p.alt, width: 800, height: 480 })))) : a.games ? h('div.cards.row-of-games', {}, ...GAMES.map(([g, n]) => h('a', { href: a.to }, h('img', { src: `pics/g_${g}.webp`, alt: '' }), n))) : '')
}
focus(0, true)
/* arrow keys, and one finger or the mouse along the row, like on the board */
home.addEventListener('keydown', e => { const d = { ArrowRight: 1, ArrowLeft: -1 }[e.key]; if (d) { e.preventDefault(); focus(at + d) } })
let x0 = null, i0 = 0; const step = () => tiles.find((_, k) => k !== at).offsetWidth * 1.18
home.addEventListener('pointerdown', e => { if (e.button) return; x0 = e.clientX; i0 = at; moved = false })
addEventListener('pointermove', e => { if (x0 === null) return; const d = e.clientX - x0; if (Math.abs(d) > 8) moved = true; if (moved) { const p = Math.max(-.3, Math.min(APPS.length - .7, i0 - d / step())); track.classList.add('drag'); focus(Math.round(p)); track.style.setProperty('--i', p) } })
for (const n of ['pointerup', 'pointercancel']) addEventListener(n, () => { if (x0 === null) return; x0 = null; track.classList.remove('drag'); track.style.setProperty('--i', at); setTimeout(() => moved = false) })
home.addEventListener('dragstart', e => e.preventDefault()); home.addEventListener('click', e => { if (moved) { e.preventDefault(); e.stopPropagation() } }, true)
/* an app's page lies over everything, as on the board. The address says which one is open */
const page = () => { const p = location.hash.startsWith('#app-') && document.querySelector(location.hash); document.body.classList.toggle('open', !!p); if (p) { p.scrollTop = 0; p.querySelector('.back').focus({ preventScroll: true }) } }
const close = () => { history.replaceState(null, '', location.pathname); location.hash = '#home'; tiles[at].focus({ preventScroll: true }) }
addEventListener('hashchange', page); addEventListener('keydown', e => { if (e.key === 'Escape' && document.body.classList.contains('open')) close() }); page()
