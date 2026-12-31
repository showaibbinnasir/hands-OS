// The store's side of handsDeveloper, run by GitHub:  node store.mjs check [id...]   plays and checks apps
//                                                      node store.mjs build          packs them into store/dist, which the boards read
import fs from 'fs'; import path from 'path'; import { fileURLToPath } from 'url'; import { PNG } from 'pngjs'
import { Engine } from '../core/engine-run.js'; import { checkAll } from '../core/check.js'; import { buildPackage, newer, readIndex, readInfo, sha256, text, unpack } from '../core/pack.js'
const here = path.dirname(fileURLToPath(import.meta.url)), store = process.env.STORE || path.join(here, '../../store'), dist = path.join(store, 'dist'), kit = fs.readFileSync(path.join(here, '../core/kit.lua')), [cmd, ...args] = process.argv.slice(2)
const ids = () => fs.readdirSync(path.join(store, 'apps')).filter(d => fs.existsSync(path.join(store, 'apps', d, 'app.txt'))).sort()
const load = id => { const d = path.join(store, 'apps', id), files = {}; for (const f of fs.readdirSync(d)) if (fs.statSync(path.join(d, f)).isFile()) files[f] = new Uint8Array(fs.readFileSync(path.join(d, f))); return { files, info: readInfo(files['app.txt']) } }
const index = () => { try { return readIndex(fs.readFileSync(path.join(dist, 'index.tsv'), 'utf8')) } catch { return [] } }
const sameCode = (f, files) => text(unpack(new Uint8Array(fs.readFileSync(f)))['main.lua']).endsWith(text(files['main.lua']))
const say = s => { console.log(s); if (process.env.GITHUB_STEP_SUMMARY) fs.appendFileSync(process.env.GITHUB_STEP_SUMMARY, s + '\n') }
if (cmd === 'check') {
  const now = index(), login = process.env.LOGIN || '', owner = !login || login === process.env.OWNER; let bad = 0; const eng = await Engine.make(), list = args.length ? args : ids()
  for (const id of list) {
    if (!/^[a-z0-9]{2,13}$/.test(id) || !fs.existsSync(path.join(store, 'apps', id, 'app.txt'))) { say(`### ${id}\nNot an app folder.`); bad++; continue }
    const { files, info } = load(id), there = now.find(c => c.id === id && c.version === info.version), catalog = there ? now.filter(c => c.id !== id) : now       // the version that is already out may be checked again
    const r = await checkAll(files, info, kit, eng, { catalog, login, owner }); if (info.id !== id) { r.pass = false; r.results.push({ level: 'fail', title: 'Store ID', note: 'The folder must have the same name as the ID.' }) }
    const out = path.join(dist, 'packages', `${id}-${info.version}.hap`); if (fs.existsSync(out) && files['main.lua'] && !sameCode(out, files)) { r.pass = false; r.results.push({ level: 'fail', title: 'Version', note: `The code changed. The version must be higher than ${info.version}.` }) }
    if (!owner && (info.by || '').toLowerCase() !== login.toLowerCase()) { r.pass = false; r.results.push({ level: 'fail', title: 'Owner', note: `by= must be ${login}.` }) }
    say(`### ${r.pass ? 'Pass' : 'Fail'}: ${info.name || id} ${info.version || ''}`); for (const x of r.results) if (x.level !== 'ok' || !process.env.GITHUB_ACTIONS) say(`- ${{ ok: 'ok  ', warn: 'WARN', fail: 'FAIL' }[x.level]} ${x.title}: ${x.note}`); if (!r.pass) bad++
  }
  process.exit(bad ? 1 : 0)
} else if (cmd === 'build') {
  const P = path.join(dist, 'packages'), S = path.join(dist, 'shots'); fs.mkdirSync(P, { recursive: true }); fs.mkdirSync(S, { recursive: true }); const old = fs.existsSync(path.join(dist, 'index.tsv')) ? index() : [], rank = id => { const i = old.findIndex(c => c.id === id); return i < 0 ? 999 : i }, all = ids().map(id => ({ id, ...load(id) })), rows = [], keep = new Set()
  all.sort((a, b) => (b.info.date || '').localeCompare(a.info.date || '') || rank(a.id) - rank(b.id))                 // the newest first
  const sheet = new PNG({ width: 96 * all.length, height: 96 })
  for (const [i, { id, files, info }] of all.entries()) {
    const name = `${id}-${info.version}.hap`, f = path.join(P, name); let pkg = buildPackage(files, info, kit)
    if (fs.existsSync(f)) { if (!sameCode(f, files)) throw Error(`${id}: the code changed, so the version must be higher than ${info.version}`); pkg = new Uint8Array(fs.readFileSync(f)) } else fs.writeFileSync(f, pkg)      // a published version never changes
    keep.add(name); let n = 0; for (const k of [1, 2]) if (files[`shot${k}.jpg`]) { n++; fs.writeFileSync(path.join(S, `${id}-${n}.jpg`), files[`shot${k}.jpg`]); keep.add(`${id}-${n}.jpg`) }
    PNG.bitblt(PNG.sync.read(Buffer.from(files['icon.png'])), sheet, 0, 0, 96, 96, 96 * i, 0); rows.push([id, info.name, info.line, info.version, info.kind, info.api, pkg.length, await sha256(pkg), info.c1, info.c2, info.maker, n, info.about, info.by || '', info.date || ''].map(x => String(x).replace(/[\t\n\r]/g, ' ')).join('\t'))
  }
  /* The version before this one stays too: a board may still have the list from before the update, and asks for the old file */
  for (const { id, info } of all) { const older = fs.readdirSync(P).map(f => f.match(/^([a-z0-9]+)-(\d[\d.]*)\.hap$/)).filter(m => m && m[1] === id && newer(info.version, m[2])).sort((x, y) => newer(x[2], y[2]) ? -1 : 1); if (older[0]) keep.add(older[0][0]) }
  for (const d of [P, S]) for (const f of fs.readdirSync(d)) if (!keep.has(f)) fs.rmSync(path.join(d, f))
  const png = PNG.sync.write(sheet, { deflateLevel: 9 }); fs.writeFileSync(path.join(dist, 'icons.png'), png); fs.writeFileSync(path.join(dist, 'index.tsv'), `HSTORE\t1\t${rows.length}\t${await sha256(new Uint8Array(png))}\n${rows.join('\n')}\n`); say(`${rows.length} apps in the store, icons ${Math.ceil(png.length / 1024)} KB`)
} else { console.log('check or build'); process.exit(2) }
