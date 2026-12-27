"""Turns what an agent wants to do into something a person can judge: a title, a plain warning, how careful to be, and the full text."""
import json, os, re
LOOK, ACT, RISKY = 0, 1, 2
BODY = 5900
SHELL = {'bash', 'powershell', 'shell', 'run_in_terminal', 'runinterminal', 'execute', 'local_shell', 'exec_command'}
WRITE = {'write', 'create', 'create_file', 'createfile'}
EDIT = {'edit', 'multiedit', 'str_replace_editor', 'str_replace', 'replace_string_in_file', 'insert_edit_into_file', 'notebookedit'}
PATCH = {'apply_patch', 'applypatch'}
WEB = {'webfetch', 'web_fetch', 'fetch', 'fetch_webpage'}
ASKING = {'askuserquestion', 'ask_user', 'exitplanmode'}

DANGER = [
    ('Delete files', "This deletes things. It usually can't be undone.", r'(^|[\s;&|(\'"/\\])(rm|del|erase|rd|rmdir|unlink|shred|remove-item|ri)(\.exe)?([\s;&|]|$)|clear-content|clear-recyclebin|\bfind\b.*\s-(delete|exec)|rmtree|unlinksync|rimraf|\brmsync\b|::delete\(|os\.(remove|unlink)'),
    ('Throw away changes', "Work that isn't saved in Git would be lost.", r'\bgit\b[^|;&\n]*\b(reset\b[^|;&\n]*--hard|clean\b|checkout\b[^|;&\n]*(--|\s\.)|restore\b|stash\s+(drop|clear)|branch\s+-d\b|filter-branch|update-ref|reflog\s+expire)'),
    ('Push code', 'This sends your code to a server, where others may see it.', r'\bgit\b[^|;&\n]*\bpush\b|\b(npm|pnpm|yarn|cargo|gem)\s+publish\b|\btwine\s+upload|\bgh\s+(release|pr\s+merge|repo\s+delete)|\bvercel\b|\bdocker\s+push'),
    ('Wipe a disk', 'This can erase a whole disk.', r'\bmkfs|\bdiskpart\b|\bformat(\.com)?\s+[a-z]:|\bformat-volume|\bclear-disk|\bdd\b[^|;&\n]*\bof='),
    ('Run hidden code', "This runs code you can't read here.", r'\s-(e|en|enc|enco|encod|encode|encoded|encodedcommand)\s+[A-Za-z0-9+/=]{16,}|frombase64|base64\s+(-d|--decode)|\b(iex|invoke-expression)\b|\beval\b|(curl|wget|iwr|invoke-webrequest)[^;\n]*\|\s*(ba|z)?sh\b|(curl|wget|iwr|irm|invoke-restmethod|invoke-webrequest)[^;\n]*\|\s*(python|node|powershell|pwsh|perl|ruby)'),
    ('Change the system', 'This changes how your PC works or who may use it.', r'\bsudo\b|\brunas\b|-verb\s+runas|\breg(\.exe)?\s+(add|delete|import)|\bhk(lm|cu):|set-executionpolicy|\bsetx\b|\bnetsh\b|\bsc(\.exe)?\s+(config|create|delete|stop)|\bschtasks\b|register-scheduledtask|\bbcdedit\b|\bicacls\b|\btakeown\b|\bchmod\s+-r|\bchown\b|\bnet\s+(user|localgroup)|set-mppreference|\bcrontab\b|\bsystemctl\b|\bshutdown\b|restart-computer|stop-computer'),
    ('Use private keys', 'This touches passwords, keys or tokens.', r'\.ssh\b|id_rsa|id_ed25519|\.aws\b|\.env\b|\.npmrc|\.netrc|credential|passw(or)?d|secret|\btoken\b|api[_-]?key|get-clipboard|private[_-]?key'),
    ('Delete data', 'This deletes data from a database or a service.', r'\bdrop\s+(table|database|schema)|\btruncate\s+table|\bdelete\s+from\b|\b(kubectl|terraform|docker|aws|az|gcloud)\b[^|;&\n]*\b(delete|destroy|rm|prune|terminate)'),
    ('Stop programs', 'This closes programs that are running.', r'\btaskkill\b|\bstop-process\b|\bkillall\b|\bpkill\b|\bkill\s+-?\d'),
]
MILD = [
    ('Install software', 'This downloads and installs code from the internet.', r'\b(npm|pnpm|yarn|bun)\s+(i|install|add|ci)\b|\b(pip3?|pipx|uv)\s+(install|add|sync)|\b(apt|apt-get|dnf|brew|choco|scoop|winget|cargo|gem|go)\s+(install|add|get)\b|\bnpx\b|\buvx\b|install-module'),
    ('Go online', 'This talks to a server on the internet.', r'\b(curl|wget|iwr|irm|invoke-webrequest|invoke-restmethod|ssh|scp|sftp|ftp|rsync|nc|ncat|telnet)\b|https?://'),
    ('Save to Git', 'This records your changes in Git on this PC.', r'\bgit\b[^|;&\n]*\b(commit|add|merge|rebase|tag|cherry-pick|pull|fetch|clone)\b'),
    ('Run tests', 'This runs code from the project.', r'\b(npm|pnpm|yarn|bun)\s+(run\s+)?test|\bpytest\b|\bcargo\s+test|\bgo\s+test|\bvitest\b|\bjest\b|\bctest\b'),
    ('Build the project', 'This runs code from the project.', r'\b(npm|pnpm|yarn|bun)\s+run\b|\bmake\b|\bninja\b|\bcmake\b|\bidf\.py\b|\bcargo\s+(build|run)|\bgradle|\bmsbuild\b|\bdotnet\s+(build|run)|\btsc\b'),
]
SAFE = {'ls', 'dir', 'cat', 'type', 'head', 'tail', 'pwd', 'echo', 'cd', 'wc', 'whoami', 'hostname', 'date', 'where', 'which', 'tree', 'rg', 'grep', 'findstr', 'get-childitem', 'gci', 'get-content', 'gc', 'get-location', 'set-location', 'select-string', 'select-object', 'sort-object', 'measure-object', 'test-path', 'get-item', 'get-command', 'get-date', 'write-output', 'format-table', 'format-list'}
SAFE_GIT = {'status', 'log', 'diff', 'show', 'rev-parse', 'ls-files', 'blame', 'describe'}

def plain(s):
    """Only letters the board can draw. Everything else is spelled out, so nothing can hide or change the order of the text."""
    o = []
    for c in str(s).replace('\r\n', '\n').replace('\t', '    '):
        o.append(c if c == '\n' or ' ' <= c <= '~' else '\\u{%x}' % ord(c))
    return ''.join(o)
def short(s, n):
    s = ' '.join(plain(s).split()); return s if len(s) <= n else s[:n - 3] + '...'
def only_looks(cmd):
    if re.search(r'[`<>{}]|\$\(|(?<!&)&(?!&)', cmd): return False
    for part in re.split(r'&&|\|\||[;|\n]', cmd):
        w = part.split()
        if not w: continue
        n = os.path.basename(w[0].strip('"\'').replace('\\', '/')).lower().removesuffix('.exe')
        if n == 'git' and len(w) > 1 and w[1] in SAFE_GIT and not any(x.startswith('--output') for x in w): continue
        if n not in SAFE: return False
    return True
def command(cmd):
    low = cmd.lower(); hits = [(t, y) for t, y, r in DANGER if re.search(r, low, re.S)]
    if hits: return hits[0][0], hits[0][1] if len(hits) == 1 else hits[0][1].split('.')[0] + '. It also does other risky things.', RISKY
    if only_looks(cmd): return 'Look around', 'This only reads. Nothing changes.', LOOK
    for t, y, r in MILD:
        if re.search(r, low, re.S): return t, y, ACT
    return 'Run a command', 'This runs a program on your PC.', ACT
def _lines(sign, s): return ['%s %s' % (sign, x) for x in str(s).splitlines() or ['']]
def _get(d, *k):
    for x in k:
        if d.get(x) not in (None, ''): return d[x]
    return ''
def outside(path, cwd):
    if not path or not cwd: return False
    p = path.replace('\\', '/'); c = cwd.replace('\\', '/').rstrip('/')
    full = p if re.match(r'^([a-zA-Z]:)?/', p) else c + '/' + p
    out = []
    for x in full.split('/'):
        if x == '..': out = out[:-1]
        elif x not in ('.', ''): out.append(x.lower())
    base = [x.lower() for x in c.split('/') if x]
    return out[:len(base)] != base
def describe(tool, inp, cwd=''):
    """-> dict(kind, title, why, risk, body, cut, diff). kind: shell, file, web, ask or other"""
    if isinstance(inp, str):
        try: inp = json.loads(inp)
        except ValueError: inp = {'input': inp}
    if not isinstance(inp, dict): inp = {'input': inp}
    t = str(tool or '').lower(); diff = False
    if t in ASKING: kind, title, why, risk, body = 'ask', 'Asks a question', 'The answer has to be given on the PC.', LOOK, 'question'
    elif t in SHELL:
        kind = 'shell'; body = str(_get(inp, 'command', 'cmd', 'script', 'input')) if not isinstance(inp.get('command'), list) else ' '.join(map(str, inp['command'])); title, why, risk = command(body)
    elif t in WRITE | EDIT | PATCH:
        kind, diff = 'file', True; path = str(_get(inp, 'file_path', 'path', 'filePath', 'notebook_path')); new = t in WRITE or inp.get('command') == 'create'
        if t in PATCH: body = str(_get(inp, 'patch', 'input', 'diff')); title = 'Change files'
        elif new: body = '\n'.join([path] + _lines('+', _get(inp, 'content', 'file_text', 'contents'))); title = 'Write a file'
        else:
            e = inp.get('edits') or [inp]; b = [path]
            for x in e:
                if not isinstance(x, dict): continue
                b += _lines('-', _get(x, 'old_string', 'old_str', 'oldString')) if _get(x, 'old_string', 'old_str', 'oldString') else []
                b += _lines('+', _get(x, 'new_string', 'new_str', 'newString', 'new_source')); b.append('')
            body = '\n'.join(b).rstrip('\n'); title = 'Change a file'
            if inp.get('replace_all'): body = 'Everywhere in the file:\n' + body
        risk = ACT; why = 'This changes a file in the project.'
        if re.search(r'(^|[/\\])(\.env|\.ssh|\.git|\.claude|\.copilot|\.github|\.vscode)([/\\.]|$)', path.lower()): risk, why = RISKY, 'This file holds secrets or controls how tools behave.'
        elif outside(path, cwd): risk, why = RISKY, 'This file is outside the project.'
    elif t in WEB: kind, title, why, risk, body = 'web', 'Open a web page', 'This reads a page from the internet.', ACT, str(_get(inp, 'url', 'urls', 'input'))
    else:
        kind = 'other'; m = re.match(r'mcp__(.+?)__(.+)', str(tool)); title = 'Use ' + short((m.group(2) if m else tool) or 'a tool', 40); why = 'From %s. Read what it sends.' % short(m.group(1), 40) if m else 'Read what it sends before you answer.'
        risk = RISKY if re.search(r'delete|remove|drop|send|pay|publish|deploy|destroy', str(tool).lower()) else ACT; body = json.dumps(inp, indent=2, ensure_ascii=False)
    body = plain(body).strip('\n') or '(empty)'; cut = len(body) > BODY
    return dict(kind=kind, title=short(title, 46), why=short(why, 92), risk=risk, body=body[:BODY], cut=cut, diff=diff)
