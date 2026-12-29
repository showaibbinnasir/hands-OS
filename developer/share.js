// Share: finds boards on the same Wi-Fi and sends files to them. The conversation is written down in SHARE.md.
const dgram = require('dgram'), net = require('net'), os = require('os'), fs = require('fs'), path = require('path'), { crc32 } = require('zlib')
const PORT = 45210, MOST = 200
const quads = a => a.split('.').map(Number)
/* where a question reaches every device: the last address of each network this computer is in */
const everyone = () => { const o = new Set(['255.255.255.255']); for (const l of Object.values(os.networkInterfaces())) for (const i of l) if (i.family === 'IPv4' && !i.internal) { const a = quads(i.address), m = quads(i.netmask); o.add(a.map((x, k) => x & m[k] | ~m[k] & 255).join('.')) } return [...o] }
function finder(tell, port = PORT) {
  const found = new Map(); let sock, timer, was = ''
  const list = () => [...found].map(([address, b]) => ({ address, name: b.name, version: b.version, busy: b.busy })), news = () => { const l = list(), s = JSON.stringify(l); if (s !== was) { was = s; tell(l) } }
  const ask = () => { for (const [a, b] of found) if (Date.now() - b.at > 6500) found.delete(a); news(); for (const a of [...everyone(), ...found.keys()]) sock.send('HANDS?1', port, a, () => { }) }
  return {
    start() { if (sock) return; was = ''; sock = dgram.createSocket('udp4'); sock.on('error', () => { }); sock.on('message', (m, r) => { const p = m.toString().split('\t'); if (p[0] !== 'HANDS!1' || p.length < 5) return; found.set(r.address, { name: p[1].slice(0, 32) || 'hands OS', version: p[3].slice(0, 12), busy: p[4] === 'busy', at: Date.now() }); news() }); sock.bind(0, () => { sock.setBroadcast(true); ask(); timer = setInterval(ask, 1500) }) },
    stop() { clearInterval(timer); sock?.close(); sock = null; found.clear() },
    at: async a => { if (net.isIP(a) !== 4) throw Error('An address looks like 192.168.1.23. The board shows it in its Share app.'); return new Promise((ok, no) => { const s = dgram.createSocket('udp4'), end = f => { clearInterval(t); clearTimeout(z); s.close(); f() }, go = () => s.send('HANDS?1', port, a, () => { }), t = setInterval(go, 500), z = setTimeout(() => end(() => no(Error('There is no board at this address. Is Share open on it, and is it on the same Wi-Fi?'))), 3000); s.on('error', () => { }); s.on('message', (m, r) => { const p = m.toString().split('\t'); if (r.address === a && p[0] === 'HANDS!1') end(() => { found.set(a, { name: p[1], version: p[3], busy: p[4] === 'busy', at: Date.now() }); news(); ok({ address: a, name: p[1] }) }) }); go() }) }
  }
}
/* files, and everything inside folders */
function gather(paths) {
  const out = [], seen = new Set(); let more = false; const add = (p, deep) => {
    if (out.length >= MOST) { more = true; return } let s; try { s = fs.statSync(p) } catch { return } const n = path.basename(p); if (deep && /^(\.|desktop\.ini$|thumbs\.db$)/i.test(n)) return
    if (s.isDirectory()) { if (deep < 6) for (const f of fs.readdirSync(p).sort((a, b) => a.localeCompare(b, undefined, { numeric: true }))) add(path.join(p, f), deep + 1); return } if (!s.isFile() || seen.has(p)) return; seen.add(p); out.push({ path: p, name: n, size: s.size, big: s.size > 0xFFFFFFFE })
  }; for (const p of paths) add(p, 0); return { files: out, more }
}
const NO = { declined: 'The board said no.', nobody: 'Nobody answered on the board.', busy: 'The board is busy with other files. Try again in a moment.', closed: 'Share was closed on the board.', many: `That's too many files at once. Up to ${MOST} work.`, big: 'One of the files is too big. Up to 4 GB work.', bad: 'The board didn\'t understand this. Update hands OS and this app.' }
/* tell({ state: 'connecting' | 'asking' | 'sending' | 'done', ... }). Resolves with { saved, bad, place }, or throws in plain words */
function sender(address, files, tell, { port = PORT, from = os.hostname(), quiet = 25000 } = {}) {
  let sock, over = false, cancelled = false
  const run = new Promise((ok, no) => {
    const total = files.reduce((a, f) => a + f.size, 0); let state = 'connecting', place, saved = 0, bad = [], buf = '', idle, reading, all = false
    const end = (f, v) => { if (over) return; over = true; clearTimeout(idle); reading?.destroy(); sock.destroy(); f(v) }, fail = m => { const e = Error(m); e.saved = saved; end(no, e) }
    const calm = (ms, m) => { clearTimeout(idle); idle = setTimeout(() => fail(m), ms) }
    tell({ state, total, count: files.length }); sock = net.connect({ host: address, port }); sock.setNoDelay(true); calm(6000, 'The board doesn\'t answer. Is Share still open on it?')
    sock.on('connect', () => { calm(40000, 'The board doesn\'t answer.'); const clean = s => s.replace(/[\t\r\n]/g, ' '); sock.write(`HANDS1\nfrom\t${clean(from).slice(0, 60)}\n${files.map(f => `file\t${f.size}\t${clean(f.name)}\n`).join('')}\n`) })
    const push = async () => {
      for (const [i, f] of files.entries()) {
        let c = 0, left = f.size; tell({ state: 'sending', file: f.name, at: i }); const put = b => over ? false : sock.write(b) || new Promise(r => { const g = () => { sock.off('drain', g); sock.off('close', g); r() }; sock.on('drain', g); sock.on('close', g) })
        if (left) { reading = fs.createReadStream(f.path, { end: f.size - 1, highWaterMark: 65536 }); for await (const b of reading) { if (over) return; c = crc32(b, c); left -= b.length; await put(b) } }
        if (over) return; if (left) throw Error(`"${f.name}" changed while it was being sent.`); const e = Buffer.alloc(4); e.writeUInt32LE(c >>> 0); await put(e)
      } all = true
    }
    const line = l => {
      const p = l.split('\t'); if (state === 'sending') calm(quiet, 'The connection to the board was lost.')
      if (p[0] === 'ask') { state = 'asking'; tell({ state }); calm(135000, NO.nobody) }
      else if (p[0] === 'no') fail(NO[p[1]] || NO.bad)
      else if (p[0] === 'yes') { state = 'sending'; place = p[1]; tell({ state, place, got: 0 }); calm(quiet, 'The connection to the board was lost.'); push().catch(e => fail(e.code ? `"${path.basename(e.path || '')}" can't be read.` : e.message)) }
      else if (p[0] === 'got') tell({ got: Number(p[1]) }); else if (p[0] === 'ok') { saved++; tell({ saved }) } else if (p[0] === 'bad') { bad.push(files[p[1]]?.name); tell({ bad: bad.length }) }
      else if (p[0] === 'stop') fail('It was stopped on the board.'); else if (p[0] === 'done') { tell({ state: 'done', got: total, saved, place }); end(ok, { saved, bad, place }) }
    }
    sock.on('data', d => { buf += d.toString('latin1'); let i; while ((i = buf.indexOf('\n')) >= 0 && !over) { const l = buf.slice(0, i); buf = buf.slice(i + 1); line(l) } if (buf.length > 4096) fail(NO.bad) })
    sock.on('error', e => fail(e.code === 'ECONNREFUSED' ? 'Share isn\'t open on the board any more.' : state === 'connecting' ? 'The board can\'t be reached. Is it on the same Wi-Fi?' : 'The connection to the board was lost.')); sock.on('close', () => fail(cancelled ? 'You stopped it.' : state === 'sending' ? 'The connection to the board was lost.' : 'The board closed the connection.'))
  })
  return { run, stop() { cancelled = true; sock.destroy() } }
}
module.exports = { finder, gather, sender, PORT, MOST }
