// The board's own app engine (the same code, compiled for the browser) in a worker, so that a slow game can't stop the page.
import { Engine } from '../../developer/core/engine-run.js'
let eng, ready = Engine.make().then(e => eng = e), alive = false
onmessage = async ({ data: d }) => {
  await ready
  try {
    if (d.t === 'open') { eng.open(d.pkg, d); alive = true; return }
    if (!alive) return postMessage({ n: d.n, over: true }); eng.touch(d.touch); alive = eng.step(d.ms); const px = new Uint8ClampedArray(eng.picture()), snd = d.sound ? eng.sound(Math.min(2048, Math.round(44.1 * d.ms))) : null, log = eng.log; if (log) eng.clearLog()
    postMessage({ n: d.n, px, snd, cost: eng.cost, problem: eng.problem, log, over: !alive, saved: eng.saves ? eng.saved : null }, snd ? [px.buffer, snd.buffer] : [px.buffer])
  } catch (e) { postMessage({ n: d.n, problem: String(e.message || e), over: true }) }
}
