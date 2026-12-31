// Talking to GitHub: who is signed in, sending an app to the store, and following it until the boards can see it.
const API = 'https://api.github.com', OWNER = 'showaibbinnasir', REPO = 'hands-OS', ROOT = `/repos/${OWNER}/${REPO}`, RAW = `https://raw.githubusercontent.com/${OWNER}/${REPO}/main/store/dist/`
async function api(token, path, body, method) {
  let r; try { r = await fetch(path.startsWith('http') ? path : API + path, { method: method || (body ? 'POST' : 'GET'), headers: { accept: 'application/vnd.github+json', 'user-agent': 'handsDeveloper', 'x-github-api-version': '2022-11-28', ...(body ? { 'content-type': 'application/json' } : {}), ...(token ? { authorization: 'Bearer ' + token } : {}) }, body: body ? JSON.stringify(body) : undefined, signal: AbortSignal.timeout(40000), cache: 'no-store' }) } catch { throw Error('GitHub can\'t be reached. Check the internet connection.') }
  const j = r.status === 204 ? {} : await r.json().catch(() => ({})); if (!r.ok) { const e = Error(r.status === 401 ? 'GitHub doesn\'t accept this key any more. Sign in again.' : r.status === 403 && /rate limit/i.test(j.message || '') ? 'GitHub asks to wait a little. Try again in some minutes.' : `GitHub says: ${j.message || r.status}`); e.status = r.status; throw e } return j
}
const me = async token => { const u = await api(token, '/user'), r = await api(token, `/repos/${OWNER}/${REPO}`); return { login: u.login, name: u.name || u.login, avatar: u.avatar_url, owner: u.login.toLowerCase() === OWNER.toLowerCase(), push: !!r.permissions?.push } }
async function catalog(token) {                                 // through the API, because the plain address can be five minutes old
  const get = async f => { if (token) { const j = await api(token, `/repos/${OWNER}/${REPO}/contents/store/dist/${f}?ref=main`); if (j.content) return Buffer.from(j.content, 'base64') } let r; try { r = await fetch(RAW + f + '?t=' + Date.now(), { signal: AbortSignal.timeout(20000), cache: 'no-store' }) } catch { throw Error('GitHub can\'t be reached. Check the internet connection.') } if (!r.ok) throw Error('The store can\'t be reached right now.'); return Buffer.from(await r.arrayBuffer()) }
  const [i, p] = await Promise.all([get('index.tsv'), get('icons.png')]); return { index: i.toString('utf8'), icons: p }
}
/* Sends one app as one commit. With write access it goes straight to the store, otherwise as a request that the owner accepts. */
async function publish(token, id, files, message, say) {
  if (!/^[a-z0-9]{2,13}$/.test(id)) throw Error('The store ID is not valid.')
  const u = await me(token); let repo = `/repos/${OWNER}/${REPO}`, branch = 'main', open = null; const main = await api(token, `/repos/${OWNER}/${REPO}/git/ref/heads/main`), dir = `store/apps/${id}`
  if (!u.push) { say('Making your own copy of the store'); const f = await api(token, `/repos/${OWNER}/${REPO}/forks`, { default_branch_only: true }); repo = `/repos/${f.full_name || `${u.login}/${REPO}`}`; open = (await mine(token, u.login)).find(p => p.state === 'open' && p.id === id && p.from.toLowerCase() === repo.slice(7).toLowerCase()) || null; branch = open ? open.branch : `store-${id}-${Date.now().toString(36)}`       // a request that still waits gets the new version, instead of a second request
    for (let i = 0; ; i++) { try { await api(token, repo + '/merge-upstream', { branch: 'main' }); break } catch (e) { if (i > 12) throw e; await new Promise(r => setTimeout(r, 2500)) } } }
  for (let tryNo = 0; ; tryNo++) {
    const at = (await api(token, `${u.push ? repo : `/repos/${OWNER}/${REPO}`}/git/ref/heads/main`)).object.sha, base = await api(token, `/repos/${OWNER}/${REPO}/git/commits/${at}`); let old = []; try { old = (await api(token, `/repos/${OWNER}/${REPO}/contents/${dir}?ref=${at}`)).filter(f => f.type === 'file').map(f => f.name) } catch (e) { if (e.status !== 404) throw e }
    const tree = []; let n = 0, names = Object.keys(files); for (const f of names) { say(`Sending ${f}`, ++n / (names.length + 2)); const b = await api(token, repo + '/git/blobs', { content: Buffer.from(files[f]).toString('base64'), encoding: 'base64' }); tree.push({ path: `${dir}/${f}`, mode: '100644', type: 'blob', sha: b.sha }) }
    for (const f of old) if (!files[f]) tree.push({ path: `${dir}/${f}`, mode: '100644', type: 'blob', sha: null })
    say('Saving it as one step', .95); const t = await api(token, repo + '/git/trees', { base_tree: base.tree.sha, tree }), c = await api(token, repo + '/git/commits', { message, tree: t.sha, parents: [at] })
    try {
      if (u.push) { await api(token, `${repo}/git/refs/heads/main`, { sha: c.sha }, 'PATCH'); return { sha: c.sha, direct: true, url: `https://github.com/${OWNER}/${REPO}/commit/${c.sha}` } }
      if (open) { await api(token, `${repo}/git/refs/heads/${branch}`, { sha: c.sha, force: true }, 'PATCH'); await api(token, `${ROOT}/pulls/${open.number}`, { title: message }, 'PATCH'); return { sha: c.sha, direct: false, url: open.url, number: open.number } }
      await api(token, repo + '/git/refs', { ref: `refs/heads/${branch}`, sha: c.sha }); const p = await api(token, `/repos/${OWNER}/${REPO}/pulls`, { title: message, head: `${u.login}:${branch}`, base: 'main', body: 'Sent with handsDeveloper. All checks passed on the maker\'s computer. The owner plays it and accepts it in handsDeveloper, on the Requests page.' }); return { sha: c.sha, direct: false, url: p.html_url, number: p.number }
    } catch (e) { if (!u.push || e.status !== 422 || tryNo > 3) throw e }           // someone else was quicker: do it again on top of that
  }
}
/* ---- requests: apps from people without write access. The owner looks at them here, nobody has to open GitHub ---- */
const brief = p => { const m = /^store-([a-z0-9]{2,13})-[a-z0-9]+$/.exec(p.head?.ref || ''), t = /^(.{1,60}?) (\d+(?:\.\d+)+), (an update|a new)/.exec(p.title || ''); return m && { number: p.number, id: m[1], name: t ? t[1] : m[1], version: t ? t[2] : '', login: p.user?.login || '', avatar: p.user?.avatar_url || '', created: p.created_at, updated: p.updated_at, sha: p.head.sha, branch: p.head.ref, from: p.head.repo?.full_name || '', url: p.html_url, state: p.merged_at ? 'merged' : p.state } }
const waiting = async token => (await api(token, `${ROOT}/pulls?state=open&base=main&sort=created&direction=desc&per_page=100`)).map(brief).filter(Boolean)
const mine = async (token, login) => (await api(token, `${ROOT}/pulls?state=all&base=main&sort=updated&direction=desc&per_page=100`)).filter(p => p.user?.login?.toLowerCase() === login.toLowerCase()).map(brief).filter(Boolean)
/* What the owner wrote when the request was closed */
const reason = async (token, n) => { const l = await api(token, `${ROOT}/issues/${n}/comments?per_page=100`); return l.filter(c => c.user?.login?.toLowerCase() === OWNER.toLowerCase()).pop()?.body?.slice(0, 600) || '' }
/* A request may only touch the folder of its own app. Anything else can't be accepted from here. */
async function touched(token, p, id) {
  if (p.changed_files > 90) return `It changes ${p.changed_files} files. An app has far fewer.`; const l = p.changed_files ? await api(token, `${ROOT}/pulls/${p.number}/files?per_page=100`) : [], own = `store/apps/${id}/`
  const bad = l.flatMap(f => [f.filename, f.previous_filename]).filter(Boolean).find(f => !f.startsWith(own) || f.slice(own.length).includes('/')); return bad ? `It also changes ${bad}, which isn't part of the app.` : null
}
async function request(token, n) {
  const p = await api(token, `${ROOT}/pulls/${n}`), b = brief(p); if (!b) throw Error('This request wasn\'t sent with handsDeveloper.'); if (b.state !== 'open') return { ...b, files: {} }
  const strange = await touched(token, p, b.id), files = {}; let list = [], sum = 0; try { list = await api(token, `${ROOT}/contents/store/apps/${b.id}?ref=${b.sha}`) } catch (e) { if (e.status !== 404) throw e }
  for (const f of Array.isArray(list) ? list.slice(0, 90) : []) { if (f.type !== 'file' || !/^[\w. -]+$/.test(f.name)) return { ...b, files: {}, strange: `It has something odd in its folder: ${f.name}` }; if ((sum += f.size) > 16 << 20) return { ...b, files: {}, strange: 'Its files are far too big.' } }
  const todo = [...list]; await Promise.all([1, 2, 3, 4].map(async () => { for (let f; f = todo.shift();) files[f.name] = new Uint8Array(Buffer.from((await api(token, `${ROOT}/git/blobs/${f.sha}`)).content, 'base64')) })); return { ...b, files, strange, empty: !p.changed_files }
}
async function owner(token) { const u = await me(token); if (!u.owner) throw Error('Only the owner of the store can do this.') }
/* sha: exactly what the owner has looked at. If something newer came in meanwhile, GitHub refuses. */
async function accept(token, n, sha) {
  await owner(token); const p = await api(token, `${ROOT}/pulls/${n}`), b = brief(p), newer = 'Something new was sent since you opened it. Look at it again first.'; if (!b || b.state !== 'open') throw Error('This request is closed already.'); if (b.sha !== sha) throw Error(newer); const odd = await touched(token, p, b.id); if (odd) throw Error(odd); if (!p.changed_files) throw Error('There is nothing new in this request.')
  for (let i = 0; ; i++) { try { return await api(token, `${ROOT}/pulls/${n}/merge`, { sha, merge_method: 'merge' }, 'PUT') } catch (e) { if (e.status === 409) throw Error(newer); if (e.status !== 405) throw e; if (i > 2) throw Error('It clashes with a newer version in the store. Decline it and ask for it to be sent again.'); await new Promise(r => setTimeout(r, 2500)) } }       // GitHub needs a moment to see if it fits
}
async function decline(token, n, why) { await owner(token); if (why) await api(token, `${ROOT}/issues/${n}/comments`, { body: why }); await api(token, `${ROOT}/pulls/${n}`, { state: 'closed' }, 'PATCH') }
async function takeBack(token, n) { const u = await me(token), p = await api(token, `${ROOT}/pulls/${n}`); if (p.user.login.toLowerCase() !== u.login.toLowerCase()) throw Error('This request isn\'t yours.'); if (p.state === 'open') await api(token, `${ROOT}/pulls/${n}`, { state: 'closed' }, 'PATCH') }
/* GitHub holds back the check for people it doesn't know yet ("action_required"), and calls it failed once it is clear that it never ran. Neither says anything about the app. */
async function status(token, sha, number) {
  const r = await api(token, `${ROOT}/actions/runs?head_sha=${sha}&per_page=20`), w = (r.workflow_runs || []).find(x => /store\.yml/.test(x.path)); let run = null
  if (w && w.conclusion !== 'action_required') { run = { status: w.status, ok: w.conclusion === 'success', done: w.status === 'completed', url: w.html_url }; if (number && run.done && !run.ok && !(await api(token, `${ROOT}/actions/runs/${w.id}/jobs`)).jobs?.length) run = null }
  if (!number) return { run }; const p = await api(token, `${ROOT}/pulls/${number}`), o = { run, merged: !!p.merged, closed: p.state === 'closed' && !p.merged }; if (o.closed) o.why = await reason(token, number).catch(() => ''); return o
}
module.exports = { api, me, catalog, publish, status, waiting, mine, request, accept, decline, takeBack, reason, OWNER, REPO, RAW }
