// A small GitHub in memory, just enough for sending, looking at, accepting and declining an app. Two people: the owner and a stranger.
const crypto = require('crypto'), OWNER = 'showaibbinnasir', R = `/repos/${OWNER}/hands-OS`
module.exports = function fake({ index = '', icons = Buffer.alloc(0), files = {} } = {}) {
  const g = { users: { ownerkey: OWNER, strangerkey: 'Sharif14', otherkey: 'someone' }, blobs: {}, commits: {}, trees: {}, main: '', refs: {}, pulls: [], comments: {}, runs: [], index, icons, log: [] }, id = x => crypto.createHash('sha1').update(x + Math.random()).digest('hex')
  const blob = b => { const s = crypto.createHash('sha1').update(b).digest('hex'); g.blobs[s] = Buffer.from(b); return s }, commit = (tree, parents = []) => { const t = id('t'); g.trees[t] = tree; const c = id('c'); g.commits[c] = { t, parents }; return c }, treeOf = c => g.trees[g.commits[c].t]
  g.main = commit(Object.fromEntries(Object.entries({ 'main/plat.h': 'x', ...files }).map(([k, v]) => [k, blob(v)])))
  const diff = p => { const a = treeOf(p.base), b = treeOf(p.sha); return [...new Set([...Object.keys(a), ...Object.keys(b)])].filter(f => a[f] !== b[f]).map(f => ({ filename: f, status: !a[f] ? 'added' : !b[f] ? 'removed' : 'modified' })) }
  const out = p => ({ number: p.n, title: p.title, state: p.state, merged: !!p.merged, merged_at: p.merged || null, created_at: p.at, updated_at: p.at, user: { login: p.login, avatar_url: '' }, html_url: `https://github.com${R}/pull/${p.n}`.replace('/repos', ''), changed_files: diff(p).length, head: { ref: p.ref, sha: p.sha, repo: { full_name: p.login + '/hands-OS' } }, base: { ref: 'main' } })
  g.pull = (login, ref, title, change) => { const t = { ...treeOf(g.main) }; for (const f in change) change[f] === null ? delete t[f] : t[f] = blob(change[f]); const p = { n: g.pulls.length + 1, title, state: 'open', login, ref, base: g.main, sha: commit(t, [g.main]), at: new Date().toISOString() }; g.pulls.push(p); g.refs[`${login}/${ref}`] = p.sha; return p }
  const no = (status, message) => ({ status, j: { message } }), ok = (j, status = 200) => ({ status, j })
  function answer(method, path, q, b, who) {
    let m; const own = who === OWNER; g.log.push(`${method} ${path}`)
    if (path === '/user') return who ? ok({ login: who, name: who, avatar_url: '' }) : no(401, 'Bad credentials'); if (path === R) return ok({ permissions: { push: own } })
    if (path === R + '/releases') return ok([]); if (path === R + '/forks') return ok({ full_name: who + '/hands-OS' }, 202); if (/\/merge-upstream$/.test(path)) return ok({})
    if (m = path.match(/^\/repos\/([^/]+)\/hands-OS\/git\/ref\/heads\/main$/)) return ok({ object: { sha: g.main } })
    if (m = path.match(/\/git\/commits\/(\w+)$/)) return ok({ tree: { sha: g.commits[m[1]].t } })
    if (m = path.match(/^\/repos\/([^/]+)\/hands-OS\/git\/(blobs|trees|commits|refs)$/)) { if (m[1] !== who) return no(403, 'no'); if (m[2] === 'blobs') return ok({ sha: blob(Buffer.from(b.content, 'base64')) }); if (m[2] === 'trees') { const t = { ...g.trees[b.base_tree] }; for (const e of b.tree) e.sha ? t[e.path] = e.sha : delete t[e.path]; const s = id('t'); g.trees[s] = t; return ok({ sha: s }) } if (m[2] === 'commits') { const c = id('c'); g.commits[c] = { t: b.tree, parents: b.parents }; return ok({ sha: c }) } g.refs[`${m[1]}/${b.ref.slice(11)}`] = b.sha; return ok({}) }
    if (m = path.match(/^\/repos\/([^/]+)\/hands-OS\/git\/refs\/heads\/(.+)$/)) { if (m[1] !== who) return no(403, 'no'); if (m[2] === 'main') { g.main = b.sha; return ok({}) } g.refs[`${m[1]}/${m[2]}`] = b.sha; const p = g.pulls.find(p => p.login === m[1] && p.ref === m[2] && p.state === 'open'); if (p) { p.sha = b.sha; p.base = g.main; p.at = new Date().toISOString() } return ok({}) }
    if (m = path.match(/\/git\/blobs\/(\w+)$/)) return g.blobs[m[1]] ? ok({ content: g.blobs[m[1]].toString('base64') }) : no(404, 'Not Found')
    if (m = path.match(/\/contents\/store\/dist\/(.+)$/)) return ok({ content: (m[1] === 'icons.png' ? g.icons : Buffer.from(g.index)).toString('base64') })
    if (m = path.match(/\/contents\/(store\/apps\/\w+)$/)) { const c = q.get('ref'), t = treeOf(c === 'main' ? g.main : c), l = Object.keys(t).filter(f => f.startsWith(m[1] + '/')).map(f => ({ type: 'file', name: f.slice(m[1].length + 1), sha: t[f], size: g.blobs[t[f]].length })); return l.length ? ok(l) : no(404, 'Not Found') }
    if (path === R + '/pulls' && method === 'POST') { const [l, ref] = b.head.split(':'), sha = g.refs[`${l}/${ref}`], p = { n: g.pulls.length + 1, title: b.title, state: 'open', login: who, ref, base: g.main, sha, at: new Date().toISOString() }; g.pulls.push(p); g.runs.push({ id: 100 + p.n, head_sha: sha, path: '.github/workflows/store.yml', status: 'completed', conclusion: 'action_required', html_url: 'https://github.com/x', jobs: [] }); return ok(out(p), 201) }
    if (path === R + '/pulls') return ok(g.pulls.filter(p => q.get('state') === 'all' || p.state === 'open').map(out).reverse())
    if (m = path.match(/\/pulls\/(\d+)(\/files|\/merge)?$/)) {
      const p = g.pulls[m[1] - 1]; if (!p) return no(404, 'Not Found'); if (m[2] === '/files') return ok(diff(p))
      if (m[2] === '/merge') { if (!own) return no(403, 'Must have write access'); if (b.sha !== p.sha) return no(409, 'Head branch was modified'); if (p.clash) return no(405, 'Pull Request is not mergeable'); for (const f of diff(p)) { const t = { ...treeOf(g.main) }; const s = treeOf(p.sha)[f.filename]; s ? t[f.filename] = s : delete t[f.filename]; g.main = commit(t, [g.main]) } p.state = 'closed'; p.merged = new Date().toISOString(); for (const r of g.runs) if (r.head_sha === p.sha && r.conclusion === 'action_required') r.conclusion = 'failure'; g.onmerge?.(p, Object.fromEntries(Object.entries(treeOf(g.main)).map(([k, s]) => [k, g.blobs[s]]))); return ok({ merged: true }) }
      if (method === 'PATCH') { if (!own && p.login !== who) return no(403, 'no'); Object.assign(p, b.title ? { title: b.title } : {}, b.state ? { state: b.state } : {}) } return ok(out(p))
    }
    if (m = path.match(/\/issues\/(\d+)\/comments$/)) { const l = g.comments[m[1]] ||= []; if (method === 'POST') l.push({ user: { login: who }, body: b.body }); return ok(l) }
    if (m = path.match(/\/actions\/runs\/(\d+)\/jobs$/)) return ok({ jobs: g.runs.find(r => r.id === +m[1]).jobs }); if (path === R + '/actions/runs') return ok({ workflow_runs: g.runs.filter(r => r.head_sha === q.get('head_sha')) })
    return no(404, 'Not Found: ' + path)
  }
  g.fetch = async (url, o = {}) => { const u = new URL(url), who = g.users[(o.headers?.authorization || '').slice(7)], a = answer(o.method || 'GET', u.pathname, u.searchParams, o.body ? JSON.parse(o.body) : null, who); return new Response(JSON.stringify(a.j), { status: a.status }) }
  return g
}
