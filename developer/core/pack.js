// Packages (.hap), pictures' sizes, app.txt and README.md. Works in a browser and in Node.
const te = new TextEncoder(), td = new TextDecoder()
export const bytes = s => typeof s === 'string' ? te.encode(s) : s
export const text = b => td.decode(b).replace(/^\uFEFF/, '').replace(/\r\n?/g, '\n')
export function pack(files) {                       // [[name, bytes]...], "info" first
  const f = files.map(([n, d]) => [bytes(n), bytes(d)]), head = 8 + 32 * f.length, out = new Uint8Array(head + f.reduce((a, x) => a + x[1].length, 0)), v = new DataView(out.buffer); out.set(bytes('HAP1')); v.setUint32(4, f.length, true); let at = head
  f.forEach(([n, d], i) => { const o = 8 + i * 32; out.set(n.slice(0, 23), o); v.setUint32(o + 24, at, true); v.setUint32(o + 28, d.length, true); out.set(d, at); at += d.length }); return out
}
export function unpack(b) {
  if (b.length < 8 || td.decode(b.slice(0, 4)) !== 'HAP1') throw Error('This is not a hands OS package.')
  const v = new DataView(b.buffer, b.byteOffset, b.length), n = v.getUint32(4, true), m = {}; if (n > 60 || 8 + n * 32 > b.length) throw Error('The package is damaged.')
  for (let i = 0; i < n; i++) { const o = 8 + i * 32, a = v.getUint32(o + 24, true), l = v.getUint32(o + 28, true); if (a + l > b.length) throw Error('The package is damaged.'); m[td.decode(b.slice(o, o + 24)).replace(/\0.*$/s, '')] = b.slice(a, a + l) } return m
}
export const sha256 = async b => [...new Uint8Array(await crypto.subtle.digest('SHA-256', b))].map(x => x.toString(16).padStart(2, '0')).join('')
export const kitLine = k => text(bytes(k)).split('\n').map(l => l.replace(/\s*--.*$/, '').trim()).filter(Boolean).join(' ') + ' '      // the kit goes on one line, so messages show the line numbers of the app's own file
export const KEYS = ['id', 'name', 'line', 'version', 'kind', 'api', 'maker', 'by', 'c1', 'c2', 'kit', 'date', 'about']
export function readInfo(s) { const o = {}; for (const l of text(bytes(s)).split('\n')) { const m = l.match(/^\s*([a-z0-9]+)\s*=(.*)$/); if (m) o[m[1]] = m[2].trim() } return o }
export const writeInfo = o => KEYS.filter(k => o[k] !== undefined && o[k] !== '').map(k => `${k}=${String(o[k]).replace(/[\r\n\t]+/g, ' ').trim()}\n`).join('')
export function buildPackage(files, info, kit) {     // files: {name: bytes} of the app's folder
  const main = (info.kit === 'yes' ? kitLine(kit) : '') + text(files['main.lua']), head = ['id', 'name', 'line', 'version', 'kind', 'api', 'maker', 'c1', 'c2'].map(k => `${k}=${info[k] ?? ''}\n`).join('')
  return pack([['info', head], ['icon.png', files['icon.png'] || new Uint8Array(0)], ['cover.jpg', files['cover.jpg'] || new Uint8Array(0)], ['main.lua', main], ...assets(files).map(n => [n, files[n]])])
}
const OWN = /^(app\.txt|main\.lua|readme\.md|guide\.md|kit\.lua|icon\.png|logo\.(png|jpe?g|webp)|cover\.(jpe?g|png)|(screenshot|shot)[-_ ]?\d*\.(png|jpe?g|webp))$/i
export const assets = files => Object.keys(files).filter(n => !OWN.test(n) && /\.(png|jpe?g|mp3|wav)$/i.test(n) && !n.includes('/')).sort()
export const isSound = n => /\.(mp3|wav)$/i.test(n)
export function picture(b) {                         // {kind, w, h, baseline} or null
  if (b.length > 24 && b[0] === 0x89 && b[1] === 0x50) { const v = new DataView(b.buffer, b.byteOffset); return { kind: 'png', w: v.getUint32(16), h: v.getUint32(20) } }
  if (b[0] === 0xFF && b[1] === 0xD8) for (let i = 2; i + 9 < b.length;) { if (b[i] !== 0xFF) return null; const m = b[i + 1], l = b[i + 2] << 8 | b[i + 3]; if (m >= 0xC0 && m <= 0xCF && ![0xC4, 0xC8, 0xCC].includes(m)) return { kind: 'jpg', h: b[i + 5] << 8 | b[i + 6], w: b[i + 7] << 8 | b[i + 8], baseline: m === 0xC0 && b[i + 9] === 3 }; if (m === 0xDA) return null; i += 2 + l }
  return null
}
const plain = s => s.replace(/!\[[^\]]*\]\([^)]*\)/g, '').replace(/\[([^\]]*)\]\([^)]*\)/g, '$1').replace(/<[^>]+>/g, '').replace(/[*_`~]+/g, '').replace(/\s+/g, ' ').trim()
export function fit(s, max) { if (bytes(s).length <= max) return s; let o = ''; for (const p of s.match(/[^.!?]+[.!?]+|[^.!?]+$/g) || []) { if (bytes(o + p).length > max) break; o += p } if (o.trim()) return o.trim(); while (bytes(s).length > max - 3) s = s.replace(/\s*\S*$/, '') || s.slice(0, -1); return s + '...' }
export const safe = s => s.normalize('NFC').replace(/[\u2192]/g, '->').replace(/\u00D7/g, 'x').replace(/[^\x20-\x7E\xA0-\xFF\u2013\u2014\u2018\u2019\u201C\u201D\u2022\u2026]/g, '').replace(/\s+/g, ' ').trim()       // only letters the board has
export function readReadme(md) {
  let s = text(bytes(md)); const o = {}; const front = s.match(/^---\n([\s\S]*?)\n---\n/); const put = (k, v) => { k = k.toLowerCase().trim(); v = safe(plain(v)); const K = { name: 'name', title: 'name', tagline: 'line', line: 'line', 'short description': 'line', subtitle: 'line', description: 'about', about: 'about', version: 'version', kind: 'kind', type: 'kind', category: 'kind', maker: 'maker', author: 'maker', 'made by': 'maker', developer: 'maker', id: 'id' }[k]; if (K && v && !o[K]) o[K] = v }
  if (front) { s = s.slice(front[0].length); for (const l of front[1].split('\n')) { const m = l.match(/^([\w ]+):\s*(.+)$/); if (m) put(m[1], m[2].replace(/^["']|["']$/g, '')) } }
  for (const m of s.matchAll(/^\s*(?:[-*]\s*)?\*\*([\w ]+?):?\*\*:?\s*(.+)$/gm)) put(m[1], m[2])
  const pics = [...s.matchAll(/!\[([^\]]*)\]\(([^)\s]+)[^)]*\)/g)].map(m => ({ alt: m[1], src: m[2].replace(/^\.\//, '') })); o.logo = pics.find(p => /logo|icon/i.test(p.alt + p.src))?.src; o.shots = pics.filter(p => p.src !== o.logo && !/badge|shields/i.test(p.src)).map(p => p.src)
  s = s.replace(/```[\s\S]*?```/g, ''); const h1 = s.match(/^#\s+(.+)$/m); if (h1) put('name', h1[1].split(/\s+[-\u2013\u2014:|]\s+/)[0])
  if (h1) { const t = h1[1].split(/\s+[-\u2013\u2014:|]\s+/)[1]; if (t) put('line', t) }
  const sec = s.match(/^##+\s*(?:about|description|what is it|overview)[^\n]*\n([\s\S]*?)(?=^#|$(?![\s\S]))/im), paras = (h1 ? s.slice(s.indexOf(h1[0]) + h1[0].length) : s).split(/\n\s*\n/).map(p => p.trim()).filter(p => p && !/^(#|>|!\[|\||[-*] |\d+\.|\*\*[\w ]+:?\*\*:?|<)/.test(p)).map(plain).filter(Boolean)
  const q = s.match(/^>\s*(.+)$/m); if (q) put('line', q[1]); if (sec) put('about', sec[1].split(/\n\s*\n/).filter(p => !/^!\[/.test(p.trim())).join(' ')); if (paras[0] && !o.line && paras[0].length <= 44) put('line', paras.shift()); if (paras.length) put('about', paras.slice(0, 3).join(' '))
  if (!o.line && o.about) put('line', o.about.match(/^[^.!?]+/)[0]); if (o.line) o.line = o.line[0].toUpperCase() + o.line.slice(1), o.line = fit(o.line.replace(/\.$/, ''), 44); if (o.about) o.about = fit(o.about, 340); if (o.name) o.name = fit(o.name, 24)
  if (o.kind) o.kind = /game|play|puzzle|arcade/i.test(o.kind) ? 'game' : 'tool'; else o.kind = /\b(game|play|score|level|player)\b/i.test(s) ? 'game' : undefined; if (o.version && !/^\d+\.\d+(\.\d+)?$/.test(o.version = o.version.replace(/^v/, ''))) delete o.version; for (const k in o) if (o[k] === undefined) delete o[k]; return o
}
export const makeId = n => n.toLowerCase().normalize('NFD').replace(/[^a-z0-9]/g, '').slice(0, 13)
export const newer = (a, b) => { const x = a.split('.').map(Number), y = b.split('.').map(Number); for (let i = 0; i < 3; i++) if ((x[i] || 0) !== (y[i] || 0)) return (x[i] || 0) > (y[i] || 0); return false }
/* Updates: which version comes next, which of my apps a new folder probably belongs to, and giving it that app's place in the store */
export const nextVersion = v => { const n = String(v).split('.').map(Number); return `${n[0] || 0}.${(n[1] || 0) + 1}` }
export function likely(info, catalog, login) {       // my apps, the most similar first. sure: it has the same name or the same ID
  const w = s => (s || '').toLowerCase().normalize('NFD').replace(/[^a-z0-9]/g, ''), n = w(info.name), l = catalog.filter(a => login && (a.by || '').toLowerCase() === login.toLowerCase())
  const rate = a => { const m = w(a.name); return m === n ? 3 : a.id === makeId(info.name || '') ? 2 : n.length > 3 && m.length > 3 && (m.startsWith(n) || n.startsWith(m)) ? 1 : 0 }; return l.map(a => ({ app: a, rate: rate(a) })).sort((a, b) => b.rate - a.rate)
}
export function adopt(info, app) {                   // the store's own words stay; only the version goes up
  const o = { ...info }; for (const k of ['id', 'name', 'line', 'about', 'kind', 'maker', 'c1', 'c2']) if (app[k]) o[k] = app[k]; if (!/^\d+\.\d+(\.\d+)?$/.test(o.version || '') || !newer(o.version, app.version)) o.version = nextVersion(app.version); return o
}
export function readIndex(t) { const l = t.split('\n').filter(Boolean); if (!l[0]?.startsWith('HSTORE\t')) throw Error('The store list could not be read.'); return l.slice(1).map(r => { const c = r.split('\t'); return { id: c[0], name: c[1], line: c[2], version: c[3], kind: c[4], api: +c[5], size: +c[6], sha: c[7], c1: c[8], c2: c[9], maker: c[10], shots: +c[11], about: c[12], by: c[13] || '', date: c[14] || '' } }) }
