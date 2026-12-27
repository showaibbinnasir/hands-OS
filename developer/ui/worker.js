import { Engine } from '../core/engine-run.js'
import { checkAll } from '../core/check.js'
let eng, ready = Engine.make().then(e => eng = e), alive = false
onmessage = async ({ data: d }) => {
  await ready
  try {
    if (d.t === 'open') { eng.open(d.pkg, d); alive = true; postMessage({ t: 'opened', n: d.n }) }
    else if (d.t === 'step') {
      if (!alive) return postMessage({ t: 'pic', n: d.n, over: true }); eng.touch(d.touch); alive = eng.step(d.ms); const px = new Uint8ClampedArray(eng.picture()), snd = d.sound ? eng.sound(Math.min(2048, Math.round(44.1 * d.ms))) : null, log = eng.log; if (log) eng.clearLog()
      postMessage({ t: 'pic', n: d.n, px, snd, cost: eng.cost, mem: eng.memory, problem: eng.problem, log, over: !alive, saved: eng.saves ? eng.saved : null }, snd ? [px.buffer, snd.buffer] : [px.buffer])
    } else if (d.t === 'check') { const r = await checkAll(d.files, d.info, d.kit, eng, { ...d.opt, progress: p => postMessage({ t: 'progress', p }) }); delete r.pkg; postMessage({ t: 'checked', r }) }
    else if (d.t === 'shots') {                         // plays a little and keeps the two pictures with the most to see
      eng.open(d.pkg, { dice: d.dice || 5, night: true }); const got = []; let on = 0, s = d.dice || 5; const rnd = () => (s = Math.imul(s, 1103515245) + 12345 >>> 0) / 4294967296
      for (let i = 0; i < 700; i++) { if (i > 50 && i % 23 === 0) { on = [100 + rnd() * 660, 100 + rnd() * 340]; } if (i % 23 === 5) on = 0; eng.touch(on ? [on] : []); if (!eng.step(25) || eng.problem) break; if (i % 14 === 13) { const p = eng.print(), px = new Uint8ClampedArray(eng.picture()); let v = 0, l = 0; for (let k = 0; k < px.length; k += 4 * 101) { const g = px[k] + px[k + 1] + px[k + 2]; v += Math.abs(g - l) > 60 ? 1 : 0; l = g } got.push({ i, h: p.hash, v, px }) } }
      const best = got.sort((a, b) => b.v - a.v), a = best[0], b = best.find(x => x.h !== a?.h && Math.abs(x.i - a.i) > 60) || best[1]; postMessage({ t: 'shots', list: [a, b].filter(Boolean).sort((x, y) => x.i - y.i).map(x => x.px) })
    }
  } catch (e) { postMessage({ t: 'broken', why: String(e.message || e) }) }
}
