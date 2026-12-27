// Builds the website into dist/. Only the parts of the install library for the ESP32-P4 are kept.
import { createHash } from 'crypto'; import { build } from 'esbuild'; import fs from 'fs'; import { color, E } from './src/color.js'
fs.rmSync('dist', { recursive: true, force: true }); fs.cpSync('public', 'dist', { recursive: true })
const others = { name: 'only-p4', setup(b) { b.onResolve({ filter: /esp-flasher-stub\/.+\.json$/ }, a => a.path.includes('esp32p4') ? undefined : { path: a.path, namespace: 'none' }); b.onLoad({ filter: /.*/, namespace: 'none' }, () => ({ contents: 'throw Error("not for this board")', loader: 'js' })) } }
await build({ entryPoints: { app: 'src/app.js', make: 'src/make.js', play: 'src/play.js' }, bundle: true, minify: true, format: 'esm', splitting: true, outdir: 'dist/js', target: 'es2022', plugins: [others], loader: { '.json': 'json', '.lua': 'text', '.md': 'text' }, external: ['module', 'fs', 'path', 'url', 'crypto', 'node:*'], legalComments: 'linked', logLevel: 'warning' })
/* GUIDE.md becomes a part of the page */
function md(s) {
  const e = x => E(x).replace(/`([^`]+)`/g, '<code>$1</code>').replace(/\*\*(.+?)\*\*/g, '<b>$1</b>'), o = []; let code = null, tab = null, ul = null; const end = () => { if (tab) o.push(`<div class="tab"><table>${tab.join('')}</table></div>`); if (ul) o.push(`<ul>${ul.join('')}</ul>`); tab = ul = null }
  for (const l of s.split(/\r?\n/)) {
    if (l.startsWith('```')) { if (code) { o.push(`<pre class="lua">${color(code.join('\n'))}</pre>`); code = null } else { end(); code = [] } continue } if (code) { code.push(l); continue }
    if (l.startsWith('|')) { if (!/^\|[-| ]+\|$/.test(l)) { const t = tab ? 'td' : 'th'; tab ||= []; tab.push(`<tr>${l.slice(1, -1).split('|').map(c => `<${t}>${e(c.trim())}</${t}>`).join('')}</tr>`) } continue }
    if (l.startsWith('- ')) { if (tab) end(); (ul ||= []).push(`<li>${e(l.slice(2))}</li>`); continue } end(); if (l.startsWith('## ')) o.push(`<h3>${e(l.slice(3))}</h3>`); else if (l.trim() && !l.startsWith('# ')) o.push(`<p>${e(l)}</p>`)
  } end(); return o.join('\n')
}
const guide = fs.readFileSync('../developer/templates/GUIDE.md', 'utf8').split(/\n## What the store asks for/)[0], pg = fs.readFileSync('dist/make.html', 'utf8'); if (!pg.includes('<!--guide-->')) throw Error('no place for the guide'); fs.writeFileSync('dist/make.html', pg.replace('<!--guide-->', () => md(guide)))
/* the worker's address is inside make.js */
const stampJs = () => { const v = createHash('sha256').update(fs.readFileSync('dist/js/play.js')).digest('hex').slice(0, 10), f = 'dist/js/make.js', t = fs.readFileSync(f, 'utf8'); if (!t.includes('js/play.js')) throw Error('no worker in make.js'); fs.writeFileSync(f, t.replace('js/play.js', 'js/play.js?v=' + v)) }; stampJs()
/* browsers keep files for a while. A stamp in the address makes sure that a new page never meets an old style or script */
const stamp = f => createHash('sha256').update(fs.readFileSync('dist/' + f)).digest('hex').slice(0, 10)
fs.writeFileSync('dist/style.css', fs.readFileSync('dist/style.css', 'utf8').replace(/url\((fonts\/[\w-]+\.woff2)\)/g, (_, n) => `url(${n}?v=${stamp(n)})`))
for (const f of ['index.html', 'make.html']) fs.writeFileSync('dist/' + f, fs.readFileSync('dist/' + f, 'utf8').replace(/(href|src)="(style\.css|js\/\w+\.js)"/g, (_, a, n) => `${a}="${n}?v=${stamp(n)}"`))
for (const f of fs.readdirSync('dist/js')) console.log(f, fs.statSync('dist/js/' + f).size)
