// Talking to GitHub: who is signed in, sending an app to the store, and following it until the boards can see it.
const API = 'https://api.github.com', OWNER = 'showaibbinnasir', REPO = 'hands-OS', RAW = `https://raw.githubusercontent.com/${OWNER}/${REPO}/main/store/dist/`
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
  const u = await me(token); let repo = `/repos/${OWNER}/${REPO}`, branch = 'main'; const main = await api(token, `/repos/${OWNER}/${REPO}/git/ref/heads/main`), dir = `store/apps/${id}`
  if (!u.push) { say('Making your own copy of the store'); await api(token, `/repos/${OWNER}/${REPO}/forks`, { default_branch_only: true }); repo = `/repos/${u.login}/${REPO}`; branch = `store-${id}-${Date.now().toString(36)}`; for (let i = 0; ; i++) { try { await api(token, repo + '/merge-upstream', { branch: 'main' }); break } catch (e) { if (i > 12) throw e; await new Promise(r => setTimeout(r, 2500)) } } }
  for (let tryNo = 0; ; tryNo++) {
    const at = (await api(token, `${u.push ? repo : `/repos/${OWNER}/${REPO}`}/git/ref/heads/main`)).object.sha, base = await api(token, `/repos/${OWNER}/${REPO}/git/commits/${at}`); let old = []; try { old = (await api(token, `/repos/${OWNER}/${REPO}/contents/${dir}?ref=${at}`)).filter(f => f.type === 'file').map(f => f.name) } catch (e) { if (e.status !== 404) throw e }
    const tree = []; let n = 0, names = Object.keys(files); for (const f of names) { say(`Sending ${f}`, ++n / (names.length + 2)); const b = await api(token, repo + '/git/blobs', { content: Buffer.from(files[f]).toString('base64'), encoding: 'base64' }); tree.push({ path: `${dir}/${f}`, mode: '100644', type: 'blob', sha: b.sha }) }
    for (const f of old) if (!files[f]) tree.push({ path: `${dir}/${f}`, mode: '100644', type: 'blob', sha: null })
    say('Saving it as one step', .95); const t = await api(token, repo + '/git/trees', { base_tree: base.tree.sha, tree }), c = await api(token, repo + '/git/commits', { message, tree: t.sha, parents: [at] })
    try {
      if (u.push) { await api(token, `${repo}/git/refs/heads/main`, { sha: c.sha }, 'PATCH'); return { sha: c.sha, direct: true, url: `https://github.com/${OWNER}/${REPO}/commit/${c.sha}` } }
      await api(token, repo + '/git/refs', { ref: `refs/heads/${branch}`, sha: c.sha }); const p = await api(token, `/repos/${OWNER}/${REPO}/pulls`, { title: message, head: `${u.login}:${branch}`, base: 'main', body: 'Sent with handsDeveloper. All checks passed on the maker\'s computer; GitHub runs them again below.' }); return { sha: c.sha, direct: false, url: p.html_url, number: p.number }
    } catch (e) { if (!u.push || e.status !== 422 || tryNo > 3) throw e }           // someone else was quicker: do it again on top of that
  }
}
async function status(token, sha, number) {
  const r = await api(token, `/repos/${OWNER}/${REPO}/actions/runs?head_sha=${sha}&per_page=20`), w = (r.workflow_runs || []).find(x => /store\.yml/.test(x.path)); const o = { run: w ? { status: w.status, ok: w.conclusion === 'success', done: w.status === 'completed', url: w.html_url } : null }
  if (number) { const p = await api(token, `/repos/${OWNER}/${REPO}/pulls/${number}`); o.merged = p.merged; o.closed = p.state === 'closed' && !p.merged } return o
}
module.exports = { api, me, catalog, publish, status, OWNER, REPO, RAW }
