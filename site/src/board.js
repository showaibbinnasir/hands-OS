// Looking at a board and installing on it. Knows nothing about the page, so it can be tested without a board.
export const CHIP = 'ESP32-P4', FLASH = 32 << 20, TABLE_AT = 0x8000, OTA_AT = 0x49000, SLOTS = [0x50000, 0xA50000], STORAGE_AT = 0x1450000
const same = (a, b, n = b.length) => { for (let i = 0; i < n; i++) if (a[i] !== b[i]) return false; return true }, txt = (b, a, n) => new TextDecoder().decode(b.slice(a, a + n)).replace(/\0.*$/s, ''), u32 = (b, a) => (b[a] | b[a + 1] << 8 | b[a + 2] << 16 | b[a + 3] << 24) >>> 0
export class Stop extends Error { constructor(kind, m) { super(m); this.kind = kind } }
/* the app's description near its beginning: project and version */
export function appInfo(b) { return b[0] === 0xE9 && u32(b, 32) === 0xABCD5432 ? { version: txt(b, 48, 32), project: txt(b, 80, 32) } : null }
/* which of the two slots starts */
export function slotOf(ota) { const seq = [0, 0x1000].map(a => { const s = u32(ota, a), st = u32(ota, a + 24); return s === 0xFFFFFFFF || s === 0 || st === 3 || st === 4 ? 0 : s }); const m = Math.max(...seq); return m ? (m - 1) % 2 : 0 }
/* What is on it? Reading only. */
export async function look(loader, table) {
  let name; try { name = await loader.main() } catch (e) { name = loader.chip?.CHIP_NAME; if (!name || name === CHIP) throw e }        // another chip: its helper program isn't on this page
  if (!String(name).startsWith(CHIP)) throw new Stop('chip', `This is a ${name}. hands OS is made for the Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3.`)
  const rev = await loader.chip.getChipRevision(loader); if (rev < 300) throw new Stop('chip', `This board has chip version ${Math.floor(rev / 100)}.${rev % 100}. hands OS needs 3.0 or newer.`)
  const size = await loader.detectFlashSize(); if (size !== '32MB') throw new Stop('chip', `This board has ${size || 'an unknown amount'} of storage. hands OS needs the board with 32 MB.`)
  const got = await loader.readFlash(TABLE_AT, 4096); if (!same(got, table)) return { known: false }        // someone else's program, or nothing
  const slot = slotOf(await loader.readFlash(OTA_AT, 0x2000)), a = appInfo(await loader.readFlash(SLOTS[slot], 4096)); return a && a.project === 'hands_os' ? { known: true, version: a.version } : { known: false, ours: true }
}
/* What has to be written. keep: songs, apps, settings and Wi-Fi stay */
export const plan = (parts, keep) => parts.filter(p => !keep || p.keep)
export async function install(loader, parts, keep, progress) {
  const list = plan(parts, keep), total = list.reduce((a, p) => a + p.data.length, 0); let before = 0
  for (const p of list) { await loader.writeFlash({ fileArray: [{ data: p.data, address: p.at }], flashMode: 'keep', flashFreq: 'keep', flashSize: 'keep', eraseAll: false, compress: true, reportProgress: (_, w, t) => progress((before + p.data.length * w / Math.max(1, t)) / total, p) }); before += p.data.length }
  if (!keep) { const s = list.find(p => p.at === STORAGE_AT), b = s && await loader.readFlash(STORAGE_AT, 512); if (s && !same(b, s.data, 512)) throw new Stop('storage', 'The storage area could not be prepared.') }       // the only part past 16 MB: look at it once more, after everything else
  progress(1)
}
export async function fetchParts(list, get, progress) {
  const out = [], total = list.reduce((a, p) => a + (p.file ? p.size : 0), 0); let done = 0
  for (const p of list) { let data; if (p.file) { data = await get(p.file, n => progress((done + n) / total)); done += p.size; const h = [...new Uint8Array(await crypto.subtle.digest('SHA-256', data))].map(x => x.toString(16).padStart(2, '0')).join(''); if (data.length !== p.size || h !== p.sha256) throw new Stop('download', 'The download arrived damaged. Try again.') } else data = new Uint8Array(p.blank).fill(0xFF); out.push({ name: p.name, at: p.at, keep: p.keep, data }) } return out
}
