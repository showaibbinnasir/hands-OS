// The minimum requirements for the App Store. handsDeveloper runs these before publishing, and GitHub runs the very same ones again.
import { picture, assets, buildPackage, bytes, newer, readInfo } from './pack.js'
export const LIMIT = { name: 24, line: 44, about: 340, maker: 30, pack: 2 * 1024 * 1024, icon: 40 * 1024, cover: 300 * 1024, shot: 150 * 1024, heap: 5 * 1024 * 1024, api: 1, apps: 100 }
const LETTERS = /^[\x20-\x7E\xA0-\xFF\u2013\u2014\u2018\u2019\u201C\u201D\u2022\u2026]*$/, kb = n => n < 1024 * 1024 ? Math.ceil(n / 1024) + ' KB' : (n / 1048576).toFixed(1) + ' MB'
function rng(s) { return () => { s = s + 0x6D2B79F5 | 0; let t = Math.imul(s ^ s >>> 15, 1 | s); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296 } }
export function checkDetails(info, { catalog = [], login = '', owner = false } = {}) {
  const r = [], add = (id, level, title, note) => r.push({ id, group: 'details', level, title, note }), t = (k, label, min, max) => { const v = info[k] || '', n = bytes(v).length; if (v.length < min) add(k, 'fail', label, v ? `Too short. At least ${min} letters.` : 'Still empty.'); else if (n > max) add(k, 'fail', label, `Too long: ${n} of ${max}.`); else if (!LETTERS.test(v)) add(k, 'fail', label, 'Has letters or emoji that the board cannot show.'); else add(k, 'ok', label, v.length > 60 ? `${n} of ${max} letters` : v) }
  t('name', 'Name', 2, LIMIT.name); t('line', 'Short line', 6, LIMIT.line); t('about', 'Description', 20, LIMIT.about); t('maker', 'Made by', 2, LIMIT.maker)
  const twin = catalog.find(c => c.id === info.id), same = catalog.find(c => c.id !== info.id && c.name.toLowerCase() === (info.name || '').toLowerCase())
  if (!/^[a-z0-9]{2,13}$/.test(info.id || '')) add('id', 'fail', 'Store ID', '2 to 13 small letters or digits, like "noodle".'); else if (twin && !owner && twin.by && twin.by.toLowerCase() !== login.toLowerCase()) add('id', 'fail', 'Store ID', `"${info.id}" belongs to someone else's app. Pick another one.`); else if (same) add('id', 'fail', 'Store ID', `There is already an app called ${same.name}. ${login && (same.by || '').toLowerCase() === login.toLowerCase() ? 'It is yours: choose "Update of an app" on the Store page.' : 'Pick another name.'}`); else add('id', 'ok', 'Store ID', twin ? `${info.id} (update of ${twin.name} ${twin.version})` : `${info.id} is free`)
  if (!twin && catalog.length >= LIMIT.apps) add('full', 'fail', 'Room in the store', 'The store is full.')
  if (!/^\d{1,3}\.\d{1,3}(\.\d{1,3})?$/.test(info.version || '')) add('version', 'fail', 'Version', 'Two or three numbers, like 1.0'); else if (twin && !newer(info.version, twin.version)) add('version', 'fail', 'Version', `Must be higher than ${twin.version}, which is in the store now.`); else add('version', 'ok', 'Version', info.version)
  if (!['game', 'tool'].includes(info.kind)) add('kind', 'fail', 'Kind', 'Choose Game or Tool.'); else add('kind', 'ok', 'Kind', info.kind === 'game' ? 'Game. It also shows in Games on the board' : 'Tool')
  if (!/^[0-9A-F]{6}$/i.test(info.c1 || '') || !/^[0-9A-F]{6}$/i.test(info.c2 || '')) add('color', 'fail', 'Color', 'Pick a color.'); else { const c = parseInt(info.c1, 16), l = (.3 * (c >> 16) + .59 * (c >> 8 & 255) + .11 * (c & 255)) / 255; add('color', l < .3 ? 'fail' : 'ok', 'Color', l < .3 ? 'Too dark: the black text on it can\'t be read.' : '#' + info.c1) }
  if (+info.api > LIMIT.api || !(+info.api >= 1)) add('api', 'fail', 'Board version', 'This app asks for functions that don\'t exist yet.')
  return r
}
export function checkPictures(files) {
  const r = [], one = (id, file, label, w, h, kinds, max) => { const b = files[file]; if (!b) return r.push({ id, group: 'pictures', level: 'fail', title: label, note: 'Missing.' }); const p = picture(b); const bad = !p ? 'This picture can\'t be read.' : !kinds.includes(p.kind) ? 'Wrong kind of picture.' : p.w !== w || p.h !== h ? `Must be ${w} x ${h}, this one is ${p.w} x ${p.h}.` : p.kind === 'jpg' && !p.baseline ? 'Must be a normal (not progressive) color JPG.' : b.length > max ? `Too big: ${kb(b.length)} of ${kb(max)}.` : null; r.push({ id, group: 'pictures', level: bad ? 'fail' : 'ok', title: label, note: bad || `${w} x ${h}, ${kb(b.length)}` }) }
  one('icon', 'icon.png', 'Logo', 96, 96, ['png'], LIMIT.icon); one('cover', 'cover.jpg', 'Cover', 800, 480, ['jpg'], LIMIT.cover); one('shot1', 'shot1.jpg', 'Screenshot 1', 480, 288, ['jpg'], LIMIT.shot); one('shot2', 'shot2.jpg', 'Screenshot 2', 480, 288, ['jpg'], LIMIT.shot)
  let px = 0; for (const n of assets(files)) { const p = picture(files[n]); if (!p) r.push({ id: 'asset', group: 'pictures', level: 'fail', title: n, note: 'This picture can\'t be read.' }); else { px += p.w * p.h * 4; if (p.kind === 'jpg' && !p.baseline) r.push({ id: 'asset', group: 'pictures', level: 'fail', title: n, note: 'Progressive JPG. Save it as a PNG or a normal JPG.' }) } if (n.length > 23 || !/^[\w.-]+$/.test(n)) r.push({ id: 'asset', group: 'pictures', level: 'fail', title: n, note: 'File names: up to 23 letters, digits, dots and dashes.' }) }
  if (assets(files).length) r.push({ id: 'assets', group: 'pictures', level: px > 3 << 20 ? 'fail' : 'ok', title: 'Pictures in the app', note: `${assets(files).length} files, ${kb(px)} of 3 MB when open` }); return r
}
/* Plays the app like four impatient people would: random taps and swipes, day and night, slow and fast, with all fingers, starting from what was saved before. Time is simulated, so a minute takes a second. */
export async function playTest(eng, pkg, progress = () => {}) {
  const R = [], add = (id, level, title, note) => R.push({ id, group: 'play', level, title, note }), runs = [{ n: 'first start', s: 50, dt: 25, night: true }, { n: 'day mode, with saved data', s: 50, dt: 33, night: false }, { n: 'five fingers', s: 30, dt: 25, night: true, multi: true }, { n: 'slow', s: 20, dt: 100, night: true }]
  let saved = null, cost = [], mem = 0, bad = null, left = true, shades = 0, looks = new Set(), touched = false, log = '', grow = 0, hang = false
  for (let k = 0; k < runs.length && !bad; k++) {
    const run = runs[k], rnd = rng(77 + k * 1009); eng.open(pkg, { dice: 1234567 * (k + 1), night: run.night, saved }); let until = 0, next = 1200, a = [0, 0], z = [0, 0], from = 0, all = [], t = 0, m0 = 0, last = 0, over = false
    for (let i = 0; t < run.s * 1000; i++) {
      t += run.dt; if (t >= next && t >= until) { const kind = rnd(); a = [rnd() * 800, rnd() * 480]; if (a[0] < 90 && a[1] < 90) a[0] += 90; z = kind < .55 ? a : [a[0] + (rnd() - .5) * 500, a[1] + (rnd() - .5) * 400]; from = t; until = t + (kind < .55 ? 90 : 130 + rnd() * 500); next = until + 60 + rnd() * 450; all = Array.from({ length: 4 }, () => [rnd() * 700 + 95, rnd() * 380 + 95]) }
      const f = Math.min(1, (t - from) / Math.max(1, until - from)); eng.touch(t < until ? [[a[0] + (z[0] - a[0]) * f, a[1] + (z[1] - a[1]) * f], ...(run.multi ? all : [])] : [])
      const alive = eng.step(run.dt); if (eng.problem) { bad = { why: eng.problem, when: run.n, at: t }; break } if (!alive) { over = true; break }       // it may close itself with quit()
      if (i > 4) cost.push(eng.cost); mem = Math.max(mem, eng.memory); if (t > run.s * 500 && !m0) m0 = eng.memory; last = eng.memory
      if (i % 12 === 5) { const p = eng.print(); shades = Math.max(shades, p.colors); looks.add(p.hash); if (t < until || t - until < 400) touched = true }
      if (i % 200 === 0) { progress((k + t / run.s / 1000) / runs.length); await new Promise(r => setTimeout(r)) }
    }
    log += eng.log; if (bad) break; if (m0 && last - m0 > 1 << 20 && last > m0 * 1.5) grow = last - m0; saved = eng.saved
    if (!over) { let out = false; eng.touch([]); eng.step(25); for (let n = 0; n < 6 && !out; n++) { for (let i = 0; i < 4 && !out; i++) { eng.touch([[42, 42]]); out = !eng.step(25) } eng.touch([]); for (let i = 0; i < 12 && !out; i++) out = !eng.step(25); if (eng.problem) { bad = { why: eng.problem, when: 'leaving with Back', at: t }; break } } if (!out && !bad) left = false }
  }
  progress(1)
  add('runs', bad ? 'fail' : 'ok', 'Runs without breaking', bad ? `${bad.why}. It happened ${bad.when === 'leaving with Back' ? 'when leaving with Back' : `after ${Math.round(bad.at / 1000)} seconds (${bad.when})`}.` : 'Two and a half minutes of random play, day and night'); if (bad) return { results: R, log, bad }
  add('back', left ? 'ok' : 'fail', 'Back leaves the app', left ? 'Works' : 'back() keeps returning true, so nobody can leave.')
  add('draws', shades < 2 ? 'fail' : 'ok', 'Shows something', shades < 2 ? 'The screen stays one color. frame() has to draw every picture.' : 'Yes'); if (shades >= 2) add('reacts', looks.size < 3 ? 'fail' : 'ok', 'Reacts to fingers', looks.size < 3 ? 'Nothing on the screen changed during the whole test.' : 'Yes')
  cost.sort((x, y) => x - y); const avg = cost.reduce((x, y) => x + y, 0) / Math.max(1, cost.length), slow = cost[Math.floor(cost.length * .95)] || 0, fps = Math.min(50, Math.round(1000 / Math.max(20, avg + 1))); add('speed', avg > 66 ? 'fail' : avg > 42 || slow > 100 ? 'warn' : 'ok', 'Speed on the board', avg > 66 ? `About ${fps} pictures a second. It needs at least 15. Draw less, or draw the background once with grab() and paste().` : `About ${fps} pictures a second (estimate)`)
  add('memory', grow ? 'warn' : 'ok', 'Memory', grow ? `It keeps growing (${kb(mem)} so far). Does a list never get shorter?` : `${kb(mem)} of ${kb(LIMIT.heap)}`); return { results: R, log, fps }
}
export async function checkAll(files, info, kit, eng, opt = {}) {
  const res = []; if (!files['main.lua']) return { results: [{ id: 'main', group: 'play', level: 'fail', title: 'main.lua', note: 'The app needs a file called main.lua.' }], pass: false }
  const pkg = buildPackage(files, { ...info, id: /^[a-z0-9]{2,13}$/.test(info.id || '') ? info.id : 'test', name: info.name || 'Untitled', api: '1' }, kit), play = await playTest(eng, pkg, opt.progress); res.push(...play.results, { id: 'size', group: 'play', level: pkg.length > LIMIT.pack ? 'fail' : 'ok', title: 'Size', note: `${kb(pkg.length)} of ${kb(LIMIT.pack)}` }, ...checkPictures(files), ...checkDetails(info, opt))
  return { results: res, pass: !res.some(r => r.level === 'fail'), log: play.log, fps: play.fps, size: pkg.length, pkg }
}
