// handsDeveloper: the window, the files on this computer, GitHub, and updating itself.
const { app, BrowserWindow, dialog, ipcMain, Menu, Notification, Tray, protocol, net, powerSaveBlocker, safeStorage, shell } = require('electron')
const fs = require('fs'), path = require('path'), { pathToFileURL } = require('url'), { spawn } = require('child_process'), gh = require('./github.js'), sh = require('./share.js'), cv = require('./convert.js')
const { unzipSync } = require('fflate'); let win, state, watcher, tray, leaving = false
const TEST = process.env.HANDS_TEST, HOME = () => TEST ? path.join(TEST, 'projects') : path.join(app.getPath('documents'), 'handsDeveloper'), STATE = () => path.join(app.getPath('userData'), 'state.json')
if (TEST) app.setPath('userData', path.join(TEST, 'data'))
protocol.registerSchemesAsPrivileged([{ scheme: 'app', privileges: { standard: true, secure: true, supportFetchAPI: true } }])
if (!app.requestSingleInstanceLock()) app.quit(); else app.on('second-instance', () => front())
const front = () => { if (!win || win.isDestroyed()) return; if (win.isMinimized()) win.restore(); win.show(); win.focus() }
const load = () => { try { state = JSON.parse(fs.readFileSync(STATE(), 'utf8')) } catch { state = {} } state.projects ||= [] }, save = () => { fs.mkdirSync(path.dirname(STATE()), { recursive: true }); fs.writeFileSync(STATE() + '.new', JSON.stringify(state)); fs.renameSync(STATE() + '.new', STATE()) }
const token = () => { try { return state.token ? safeStorage.decryptString(Buffer.from(state.token, 'base64')) : null } catch { return null } }
const send = (c, ...a) => { if (win && !win.isDestroyed()) win.webContents.send(c, ...a) }

/* ---- projects: ordinary folders ---- */
const known = p => { if (!state.projects.some(x => x.path === p)) throw Error('This project isn\'t open.'); return p }
const inside = (p, rel) => { const f = path.resolve(known(p), rel); if (f !== p && !f.startsWith(p + path.sep)) throw Error('That file is outside the project.'); return f }
const MAX = 12 << 20
function readFolder(p) { const files = {}; let total = 0; for (const f of fs.readdirSync(p, { withFileTypes: true })) { if (!f.isFile() || f.name.startsWith('.') || !/\.(lua|txt|md|png|jpe?g|webp|mp3|wav)$/i.test(f.name)) continue; const s = fs.statSync(path.join(p, f.name)); if (s.size > MAX || (total += s.size) > 40 << 20) continue; files[f.name] = new Uint8Array(fs.readFileSync(path.join(p, f.name))) } return files }
function freeFolder(name) { const base = path.join(HOME(), name.replace(/[^\w .-]/g, '').trim() || 'My app'); let p = base; for (let i = 2; fs.existsSync(p); i++) p = `${base} ${i}`; fs.mkdirSync(p, { recursive: true }); return p }
function remember(p) { state.projects = [{ path: p, at: Date.now() }, ...state.projects.filter(x => x.path !== p)]; save(); return p }
function findMain(p, depth = 0) { if (fs.existsSync(path.join(p, 'main.lua'))) return p; if (depth > 2) return null; for (const d of fs.readdirSync(p, { withFileTypes: true })) if (d.isDirectory() && !/^(\.|node_modules|__MACOSX)/.test(d.name)) { const f = findMain(path.join(p, d.name), depth + 1); if (f) return f } return null }
async function importOne(p) {
  const s = fs.statSync(p), ext = path.extname(p).toLowerCase(), name = path.basename(p, ext)
  if (s.isDirectory()) { let d = findMain(p); if (!d) { const lua = fs.readdirSync(p).filter(f => /\.lua$/i.test(f)); if (lua.length !== 1) throw Error(`There is no main.lua in "${path.basename(p)}". The app has to start in a file with that name.`); d = freeFolder(path.basename(p)); for (const [n, b] of Object.entries(readFolder(p))) fs.writeFileSync(path.join(d, n === lua[0] ? 'main.lua' : n), b) } return remember(d) }
  if (ext === '.lua') { const d = freeFolder(name === 'main' ? path.basename(path.dirname(p)) : name); fs.copyFileSync(p, path.join(d, 'main.lua')); return remember(d) }
  if (s.size > 60 << 20) throw Error('This file is too big for an app.')
  if (ext === '.zip') {
    const z = unzipSync(new Uint8Array(fs.readFileSync(p)), { filter: f => f.originalSize < MAX && !/(^|\/)(\.|__MACOSX)/.test(f.name) && /\.(lua|txt|md|png|jpe?g|webp|mp3|wav)$/i.test(f.name) }), names = Object.keys(z); let main = names.filter(n => /(^|\/)main\.lua$/i.test(n)).sort((a, b) => a.length - b.length)[0]; const lua = names.filter(n => /\.lua$/i.test(n)); if (!main && lua.length === 1) main = lua[0]
    if (!main) throw Error('There is no main.lua in this zip. The app has to start in a file with that name.'); const root = main.slice(0, main.lastIndexOf('/') + 1), d = freeFolder(name)
    for (const n of names) if (n.startsWith(root)) { const rel = n === main ? 'main.lua' : n.slice(root.length), f = path.resolve(d, rel); if (!f.startsWith(d + path.sep)) continue; fs.mkdirSync(path.dirname(f), { recursive: true }); fs.writeFileSync(f, z[n]) } return remember(d)
  }
  if (ext === '.hap') { const { unpack, text } = await import('./core/pack.js'), u = unpack(new Uint8Array(fs.readFileSync(p))), d = freeFolder(name.replace(/-\d.*$/, '')); for (const n in u) if (/^[\w.-]+$/.test(n)) fs.writeFileSync(path.join(d, n === 'info' ? 'app.txt' : n), n === 'main.lua' ? text(u[n]) : u[n]); return remember(d) }
  throw Error('Drop a folder, a .zip, a .lua or a .hap file.')
}
function watch(p) { watcher?.close(); watcher = null; if (!p) return; let t; try { watcher = fs.watch(p, (_, f) => { if (f && /\.new$|~$/.test(f)) return; clearTimeout(t); t = setTimeout(() => send('changed', p), 250) }); watcher.on('error', () => { }) } catch { } }

/* ---- updating itself: the newest release of this app, never the board's ---- */
let up = { state: 'idle', version: app.getVersion() }, updater
const setUp = o => { up = { ...up, ...o }; send('update', up) }
const VER = () => TEST && process.env.HANDS_AS || app.getVersion()             // the start test on GitHub pretends to be an old version, to see the update arrive
async function checkUpdate(by) {
  if (['checking', 'loading', 'ready'].includes(up.state)) return up; setUp({ state: 'checking', error: null })
  try {
    const list = await gh.api(token(), `/repos/${gh.OWNER}/${gh.REPO}/releases?per_page=60`), { newer } = await import('./core/pack.js'); state.checked = Date.now(); save()
    const r = list.filter(x => !x.draft && !x.prerelease && /^developer-v\d+\.\d+\.\d+$/.test(x.tag_name) && x.assets.some(a => a.name === 'latest.yml')).map(x => ({ v: x.tag_name.slice(11), notes: x.body || '', tag: x.tag_name })).sort((a, b) => newer(a.v, b.v) ? -1 : 1)[0]
    if (!r || !newer(r.v, VER())) { setUp({ state: 'latest', next: null }); return up }
    setUp({ state: 'found', next: r.v, notes: r.notes }); if (!app.isPackaged || process.platform !== 'win32') return up
    if (!updater) { updater = require('electron-updater').autoUpdater; updater.autoDownload = false; updater.autoInstallOnAppQuit = true; updater.on('download-progress', p => setUp({ state: 'loading', pct: Math.round(p.percent) })); updater.on('update-downloaded', () => setUp({ state: 'ready' })); updater.on('error', e => setUp({ state: 'error', error: String(e.message || e).split('\n')[0].slice(0, 160) })) }
    if (VER() !== app.getVersion()) updater.currentVersion = new updater.currentVersion.constructor(VER()); updater.setFeedURL({ provider: 'generic', url: `https://github.com/${gh.OWNER}/${gh.REPO}/releases/download/${r.tag}` }); await updater.checkForUpdates(); setUp({ state: 'loading', pct: 0 }); await updater.downloadUpdate()
  } catch (e) { setUp({ state: by === 'user' ? 'error' : 'idle', error: String(e.message || e).slice(0, 160) }) } return up
}

/* ---- Share: files to a board on the same Wi-Fi ---- */
let toSend = [], job = null; const boards = sh.finder(l => send('boards', l)), shown = () => toSend.map(f => ({ name: f.name, size: f.size, big: f.big && !f.make, make: f.make }))
function shareAdd(paths) { const g = sh.gather([...toSend.map(f => f.path), ...paths]); toSend = g.files; for (const f of toSend) f.make = cv.needs(f); return { files: shown(), more: g.more } }
async function shareSend(address) {
  if (job) throw Error('Something is being sent already.'); if (!toSend.length) throw Error('Choose files first.'); if (toSend.some(f => f.big && !f.make)) throw Error('One of the files is too big. Up to 4 GB work.')
  let now = {}, told = 0, late; const tell = o => { const calm = 'got' in o && !('state' in o); Object.assign(now, o); clearTimeout(late); if (calm && Date.now() - told < 100) { late = setTimeout(() => { told = Date.now(); send('sharing', now) }, 100); return } told = Date.now(); send('sharing', now) }, awake = powerSaveBlocker.start('prevent-app-suspension')
  const dir = path.join(app.getPath('temp'), 'handsDeveloper-share'), left = []; let stopped = false, child
  try {
    fs.rmSync(dir, { recursive: true, force: true }); job = { stop() { stopped = true; child?.kill() } }; const list = [], work = toSend.filter(f => f.make)
    for (const f of toSend) {                              // first everything gets its right kind, then it is sent in one go
      if (stopped) throw Error('You stopped it.'); if (!f.make) { list.push(f); continue }
      fs.mkdirSync(dir, { recursive: true }); tell({ state: 'preparing', file: f.name, at: work.indexOf(f), of: work.length, pct: 0 })
      try { list.push(...await cv.convert(f, dir, pct => send('sharing', Object.assign(now, { pct })), c => { child = c })) } catch (e) { if (stopped) throw Error('You stopped it.'); left.push(`${f.name}: ${e.message}`) }
    }
    if (stopped) throw Error('You stopped it.'); if (!list.length) throw Error(`Nothing could be converted. ${left[0]}.`)
    job = sh.sender(address, list, tell); const r = await job.run; toSend = []; return { ...r, left }
  } catch (e) { return { error: e.message, saved: e.saved || 0 } } finally { clearTimeout(late); job = null; powerSaveBlocker.stop(awake); fs.rm(dir, { recursive: true, force: true, maxRetries: 5 }, () => { }) }
}

/* ---- requests: new ones are told to the owner, and the answer to the one who asked ---- */
let req = { owner: false, list: [], mine: [] }, looking = null, looked = 0
const isOwner = () => !!token() && state.user?.login?.toLowerCase() === gh.OWNER.toLowerCase()
function tell(title, body, ...to) { if (!Notification.isSupported()) return; const n = new Notification({ title, body, icon: path.join(__dirname, 'build/icon.png') }); n.on('click', () => { front(); send('goto', ...to) }); n.show(); tell.kept = [n, ...(tell.kept || [])].slice(0, 8); if (win && !win.isFocused()) win.flashFrame(true) }
async function lookNow() {
  const t = token(), login = state.user?.login; if (!t || !login) { req = { owner: false, list: [], mine: [] }; return req }
  if (isOwner()) {
    const list = await gh.waiting(t), seen = state.seen || {}, fresh = list.filter(r => seen[r.number] !== r.sha); if (token() !== t) return req; req = { owner: true, list, mine: [] }; state.seen = Object.fromEntries(list.map(r => [r.number, r.sha])); if (fresh.length) save()
    if (fresh.length === 1) { const r = fresh[0]; tell(seen[r.number] ? `${r.name} was sent again` : `${r.name} wants to be in the App Store`, `${r.login} is waiting for your answer. Click to look at it.`, 'requests', r.number) } else if (fresh.length) tell(`${fresh.length} apps want to be in the App Store`, 'They are waiting for your answer.', 'requests')
  } else {
    const list = await gh.mine(t, login), was = state.asked || {}, now = {}; if (token() !== t) return req
    for (const r of list) { const old = was[r.number]; now[r.number] = { state: r.state, why: old?.why }; if (r.state === 'closed' && old?.why === undefined) now[r.number].why = r.why = await gh.reason(t, r.number).catch(() => ''); r.why = now[r.number].why; if (old?.state !== 'open' || r.state === 'open') continue; if (r.state === 'merged') tell(`${r.name} was accepted`, 'It is on its way to the App Store. Boards see it in a few minutes.', 'make'); else if (!old.back) tell(`${r.name} was not accepted`, r.why || 'Open handsDeveloper to change it and send it again.', 'make') }
    const same = JSON.stringify(was) === JSON.stringify(now); state.asked = now; if (!same) save(); req = { owner: false, list: [], mine: list }
  } looked = Date.now(); return req
}
const look = () => looking ||= lookNow().then(r => { send('requests', r); return r }).finally(() => { looking = null })
/* Only if the owner wants it: closing the window leaves a small icon next to the clock, so requests are still told */
function setTray() {
  const on = !!state.tray && isOwner(); if (!on) { tray?.destroy(); tray = null; return } if (tray) return
  tray = new Tray(require('electron').nativeImage.createFromPath(path.join(__dirname, 'build/icon.png')).resize({ width: 32, height: 32 })); tray.setToolTip('handsDeveloper'); tray.on('click', front); tray.setContextMenu(Menu.buildFromTemplate([{ label: 'Open handsDeveloper', click: front }, { label: 'Quit', click: () => { leaving = true; app.quit() } }]))
}
app.on('before-quit', () => { leaving = true })

/* ---- what the window may ask for ---- */
const DO = {
  boot: () => ({ version: app.getVersion(), signedIn: !!token(), user: state.user || null, maker: state.maker || '', home: HOME(), update: up, req, tray: !!state.tray }),
  projects: () => state.projects.filter(p => fs.existsSync(path.join(p.path, 'main.lua'))).slice(0, 60).map(p => { const r = f => { try { return new Uint8Array(fs.readFileSync(path.join(p.path, f))) } catch { return null } }; return { path: p.path, at: p.at, folder: path.basename(p.path), info: r('app.txt'), icon: r('icon.png'), published: p.published || null } }),
  open: p => { known(p); if (!fs.existsSync(path.join(p, 'main.lua'))) throw Error('The project\'s folder is gone.'); state.projects.find(x => x.path === p).at = Date.now(); save(); watch(p); return readFolder(p) },
  read: p => readFolder(known(p)), close: () => watch(null),
  file: (p, rel) => { const f = inside(p, rel); return fs.existsSync(f) && fs.statSync(f).size < MAX ? new Uint8Array(fs.readFileSync(f)) : null },
  write: (p, name, b) => { if (!/^[\w. -]+$/.test(name)) throw Error('That file name can\'t be used.'); const f = inside(p, name); fs.writeFileSync(f, b) },
  create: (kind, name) => { if (!['game', 'tool'].includes(kind)) throw Error('?'); const d = freeFolder(name), t = path.join(__dirname, 'templates'); for (const f of ['main.lua', 'README.md']) fs.writeFileSync(path.join(d, f), fs.readFileSync(path.join(t, kind, f), 'utf8').replaceAll(kind === 'game' ? 'My Game' : 'My Tool', name.replace(/["\\]/g, ''))); fs.copyFileSync(path.join(t, 'GUIDE.md'), path.join(d, 'GUIDE.md')); return remember(d) },
  import: async list => { const o = []; for (const p of list) o.push(await importOne(p)); return o },
  pick: async folder => { const r = await dialog.showOpenDialog(win, folder ? { properties: ['openDirectory'], title: 'Choose the app\'s folder' } : { properties: ['openFile'], filters: [{ name: 'hands OS apps', extensions: ['zip', 'lua', 'hap'] }], title: 'Choose the app' }); return r.canceled ? null : importOne(r.filePaths[0]) },
  forget: p => { state.projects = state.projects.filter(x => x.path !== p); save() },
  folder: p => shell.openPath(known(p)), code: p => { known(p); const c = spawn('code', ['.'], { cwd: p, shell: true, detached: true, stdio: 'ignore', windowsHide: true }); return new Promise(r => { c.on('error', () => r(false)); c.on('exit', x => { if (x) shell.openPath(path.join(p, 'main.lua')); r(!x) }); setTimeout(() => r(true), 4000) }) },
  guide: () => fs.readFileSync(path.join(__dirname, 'templates/GUIDE.md'), 'utf8'), maker: m => { state.maker = String(m).slice(0, 40); save() },
  link: u => { if (/^https:\/\/(github\.com|phosphoricons\.com|showaibbinnasir\.github\.io)\//.test(u)) shell.openExternal(u) },
  signin: async t => { t = String(t).trim(); if (!/^(gh[pousr]_|github_pat_)\w{20,}$/.test(t)) throw Error('That doesn\'t look like a GitHub key. It starts with ghp_'); const u = await gh.me(t); if (!safeStorage.isEncryptionAvailable()) throw Error('Windows can\'t keep the key safe on this account.'); state.token = safeStorage.encryptString(t).toString('base64'); state.user = u; delete state.seen; delete state.asked; save(); setTray(); look().catch(() => { }); return u },
  signout: () => { delete state.token; delete state.user; delete state.seen; delete state.asked; save(); setTray(); req = { owner: false, list: [], mine: [] }; send('requests', req) },
  requests: () => look(), request: n => gh.request(token(), +n), accept: async (n, sha) => { await gh.accept(token(), +n, String(sha)); look().catch(() => { }) }, decline: async (n, why) => { await gh.decline(token(), +n, String(why || '').trim().slice(0, 600)); look().catch(() => { }) },
  takeBack: async n => { await gh.takeBack(token(), +n); if (state.asked?.[n]) state.asked[n].back = true; await look().catch(() => { }) }, tray: on => { state.tray = !!on; save(); setTray() },
  catalog: async () => { try { const c = await gh.catalog(token()); state.catalog = { index: c.index, icons: c.icons.toString('base64') }; save(); return { index: c.index, icons: new Uint8Array(c.icons) } } catch (e) { if (state.catalog) return { index: state.catalog.index, icons: new Uint8Array(Buffer.from(state.catalog.icons, 'base64')), old: e.message }; throw e } },
  shot: async f => { if (!/^[a-z0-9]+-\d\.jpg$/.test(f)) return null; const r = await fetch(gh.RAW + 'shots/' + f, { signal: AbortSignal.timeout(20000) }); return r.ok ? new Uint8Array(await r.arrayBuffer()) : null },
  publish: async (p, id, files, message) => { const t = token(); if (!t) throw Error('Sign in with GitHub first.'); const r = await gh.publish(t, id, files, message, (s, k) => send('publishing', s, k)); state.projects.find(x => x.path === known(p)).published = { ...r, at: Date.now(), message }; save(); look().catch(() => { }); return r },
  shareLook: on => on ? boards.start() : boards.stop(), shareAt: a => boards.at(String(a).trim()), shareAdd, shareSend, shareStop: () => job?.stop(),
  shareDrop: i => { i < 0 ? toSend = [] : toSend.splice(i, 1); return shown() },
  sharePick: async folder => { const r = await dialog.showOpenDialog(win, { properties: [folder ? 'openDirectory' : 'openFile', 'multiSelections'], title: folder ? 'Choose folders to send' : 'Choose files to send' }); return r.canceled ? null : shareAdd(r.filePaths) },
  status: (sha, n) => gh.status(token(), sha, n), update: () => checkUpdate('user'), restart: () => { leaving = true; updater?.quitAndInstall(false, true) }
}
for (const c in DO) ipcMain.handle(c, async (e, ...a) => { if (!e.senderFrame?.url.startsWith('app://hands/')) return { __error: 'no' }; try { return await DO[c](...a) } catch (x) { return { __error: x.message || String(x) } } })

app.setAppUserModelId('com.handsos.developer')         // so Windows shows notifications under our name
app.whenReady().then(() => {
  load(); protocol.handle('app', q => { const f = path.join(__dirname, decodeURIComponent(new URL(q.url).pathname)); if (![path.join(__dirname, 'ui'), path.join(__dirname, 'core')].some(d => f.startsWith(d + path.sep))) return new Response('', { status: 404 }); return net.fetch(pathToFileURL(f).toString()) })
  win = new BrowserWindow({ width: 1320, height: 860, minWidth: 1100, minHeight: 720, backgroundColor: '#090D18', autoHideMenuBar: true, title: 'handsDeveloper', icon: path.join(__dirname, 'build/icon.png'), webPreferences: { preload: path.join(__dirname, 'preload.cjs'), contextIsolation: true, sandbox: true, backgroundThrottling: false } })
  win.removeMenu(); win.webContents.setWindowOpenHandler(({ url }) => { DO.link(url); return { action: 'deny' } }); win.webContents.on('will-navigate', e => e.preventDefault()); win.loadURL('app://hands/ui/index.html')
  win.on('close', e => { if (leaving || !tray) return; e.preventDefault(); win.hide(); if (!state.trayTold) { state.trayTold = true; save(); tell('Still watching for requests', 'handsDeveloper stays next to the clock. Right-click it there to quit.', 'requests') } }); setTray()
  win.on('focus', () => { win.flashFrame(false); if (looked && Date.now() - looked > 15000) look().catch(() => { }) })
  if (!TEST || process.env.HANDS_LOOK) { setTimeout(() => look().catch(() => { }), 2500); setInterval(() => look().catch(() => { }), +process.env.HANDS_LOOK || 60e3) }
  if (!TEST) { setTimeout(checkUpdate, 4000); setInterval(checkUpdate, 3 * 3600e3) }
})
/* GitHub starts the finished program once with this set, before it may be released: it has to open the store, make an app and pass its checks */
if (process.env.HANDS_SMOKE) app.whenReady().then(() => win.webContents.once('did-finish-load', async () => {
  let ok = false, why = ''; const wait = s => win.webContents.executeJavaScript(`new Promise((r, n) => { const t = Date.now(), f = () => document.querySelector(${JSON.stringify(s)}) ? r(1) : Date.now() - t > 90000 ? n('no ' + ${JSON.stringify(s)}) : setTimeout(f, 200); f() })`), js = s => win.webContents.executeJavaScript(s), pic = async n => fs.writeFileSync(path.join(process.env.HANDS_SMOKE, n), (await win.webContents.capturePage()).toPNG())
  try { await wait('.hero'); await new Promise(r => setTimeout(r, 1200)); await pic('store.png'); await js(`document.querySelectorAll('#rail button')[1].click()`); await wait('.drop'); await js(`document.querySelector('#page .btn.amb').click(); document.querySelector('.box input').value = 'Smoke Test'; document.querySelector('.box .btn.amb').click()`); await wait('.board canvas'); await js(`document.querySelectorAll('.steps button')[1].click()`); await wait('.chk'); await pic('check.png'); if (process.env.HANDS_AS) { await checkUpdate('user'); for (let i = 0; i < 90 && up.state === 'loading'; i++) await new Promise(r => setTimeout(r, 1000)); if (up.state !== 'ready') throw Error('update: ' + JSON.stringify(up)) } if (require('child_process').spawnSync(cv.FF(), ['-version'], { windowsHide: true }).status !== 0) throw Error('the converter does not start: ' + cv.FF()); ok = await js(`!document.querySelector('.card .chk.fail')?.closest('.card')?.textContent.startsWith('The app')`); why = 'update: ' + up.state + ' ' + (up.next || '') + '\n' + await js(`document.querySelector('.work').innerText`) } catch (e) { why = String(e) }
  fs.writeFileSync(path.join(process.env.HANDS_SMOKE, 'result.txt'), (ok ? 'PASS\n' : 'FAIL\n') + why); app.exit(ok ? 0 : 1)
}))
app.on('window-all-closed', () => app.quit())
