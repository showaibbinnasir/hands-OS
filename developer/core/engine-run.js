// One app running on the board's engine. Works in a browser worker and in Node.
import HandsEngine from './engine.js'
export class Engine {
  static async make() { const e = new Engine(); if (typeof window === 'undefined' && typeof self === 'undefined') globalThis.window = globalThis.self = globalThis; e.m = await HandsEngine({ print() {}, printErr() {} }); return e }
  open(pkg, { dice = 4321, night = true, saved = null, at = 60000 } = {}) {
    const m = this.m; if (this.p) m._hd_free(this.p)
    this.p = m._hd_alloc(pkg.length); m.HEAPU8.set(pkg, this.p); const s = saved || new Uint8Array(0); m.HEAPU8.set(s, m._hd_save_buf()); m._hd_set_saved(s.length); m._hd_open(this.p, pkg.length, dice >>> 0, night ? 1 : 0, at)
  }
  touch(points) { this.m._hd_touch(-1, 0, 0); points.slice(0, 5).forEach((p, i) => this.m._hd_touch(i, Math.max(0, Math.min(799, p[0] | 0)), Math.max(0, Math.min(479, p[1] | 0)))) }
  step(ms) { return !!this.m._hd_step(ms) }
  get problem() { const p = this.m._hd_problem(); return p ? this.m.UTF8ToString(p) : null }
  get log() { return this.m.UTF8ToString(this.m._hd_log()) }
  clearLog() { this.m._hd_log_clear() }
  get memory() { return this.m._hd_memory() }
  get saves() { return this.m._hd_saves() }
  get saved() { const n = this.m._hd_saved(), b = this.m._hd_save_buf(); return this.m.HEAPU8.slice(b, b + n) }
  /* How long this picture would take on the board, in ms. Measured there: a pixel is about 28 ns to fill, more to mix; about 5 million Lua steps a second. */
  get cost() { const m = this.m; return 1 + m._hd_cost(0) * 28e-6 + m._hd_cost(1) * 60e-6 + m._hd_cost(2) * 25e-6 + m._hd_steps() / 5000 }
  picture() { const p = this.m._hd_picture(); return new Uint8ClampedArray(this.m.HEAPU8.buffer, p, 800 * 480 * 4) }
  print() { const p = this.m._hd_raw() >> 1, h = this.m.HEAPU16; let x = 2166136261, colors = new Set(); for (let i = 0; i < 384000; i += 37) { if (i < 67200 && i % 800 < 84) continue; const c = h[p + i]; x = Math.imul(x ^ c, 16777619); if (colors.size < 9) colors.add(c) } return { hash: x >>> 0, colors: colors.size } }
  sound(n) { const p = this.m._hd_sound(n) >> 1; return this.m.HEAP16.slice(p, p + n * 2) }
}
