"""Adds our hooks to Claude Code and GitHub Copilot, and takes them out again. Everything else in their settings stays as it is."""
import json, os, secrets, shutil, sys
from server import PORT
HOME = os.path.expanduser('~')
DIR = os.path.join(os.environ.get('LOCALAPPDATA') or os.path.join(HOME, '.local', 'share'), 'hands-agents')
CLAUDE = os.path.join(os.environ.get('CLAUDE_CONFIG_DIR') or os.path.join(HOME, '.claude'), 'settings.json')
COPILOT = os.path.join(os.environ.get('COPILOT_HOME') or os.path.join(HOME, '.copilot'), 'hooks', 'hands-agents.json')
ON = os.path.join(DIR, 'running')
WAIT = 90                                # longer than the board waits, so the helper always ends it first
def token():
    os.makedirs(DIR, exist_ok=True); p = os.path.join(DIR, 'token')
    try: t = open(p).read().strip()
    except OSError: t = ''
    if len(t) < 32:
        t = secrets.token_hex(24); fd = os.open(p, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
        with os.fdopen(fd, 'w') as f: f.write(t)
    return t
def _write(p, o):
    os.makedirs(os.path.dirname(p), exist_ok=True); t = p + '.new'
    with open(t, 'w', encoding='utf-8') as f: json.dump(o, f, indent=2, ensure_ascii=False); f.write('\n')
    os.replace(t, p)
def _claude():
    if not os.path.exists(CLAUDE): return {}
    with open(CLAUDE, encoding='utf-8-sig') as f: s = f.read()
    o = json.loads(s) if s.strip() else {}
    if not isinstance(o, dict) or not isinstance(o.get('hooks', {}), dict): raise ValueError('unexpected settings')
    return o
URL = 'http://127.0.0.1:%d/claude' % PORT
def _ours(h): return isinstance(h, dict) and h.get('url') == URL
def _without(o):
    h = o.get('hooks', {})
    for ev in list(h):
        if not isinstance(h[ev], list): continue
        g = []
        for m in h[ev]:
            if isinstance(m, dict) and isinstance(m.get('hooks'), list) and any(map(_ours, m['hooks'])):
                m = {**m, 'hooks': [x for x in m['hooks'] if not _ours(x)]}
                if not m['hooks']: continue
            g.append(m)
        if g: h[ev] = g
        else: del h[ev]
    if 'hooks' in o and not h: del o['hooks']
    return o
def claude_on(): 
    try: return any(_ours(x) for ev in _claude().get('hooks', {}).values() for m in ev for x in m.get('hooks', []))
    except Exception: return False
def claude(on):
    o = _without(_claude())
    if on:
        for ev in ('UserPromptSubmit', 'PermissionRequest', 'Notification', 'Stop', 'SessionEnd'):
            o.setdefault('hooks', {}).setdefault(ev, []).append({'hooks': [{'type': 'http', 'url': URL, 'timeout': WAIT if ev == 'PermissionRequest' else 5, 'headers': {'X-Hands-Token': token()}}]})
    if os.path.exists(CLAUDE): shutil.copy2(CLAUDE, CLAUDE + '.before-hands')
    _write(CLAUDE, o)
# Copilot blocks a tool when its hook fails, so this must always end well and say nothing when the helper is off.
PS = ("try { $d = Join-Path $env:LOCALAPPDATA 'hands-agents'; if (Test-Path (Join-Path $d 'running')) { "
      "$i = [Console]::OpenStandardInput(); $m = New-Object IO.MemoryStream; $i.CopyTo($m); $b = $m.ToArray(); "
      "$r = [Net.HttpWebRequest]::Create('http://127.0.0.1:%d/copilot'); $r.Method = 'POST'; $r.Proxy = $null; $r.Timeout = %d; $r.ReadWriteTimeout = %d; $r.ContentType = 'application/json'; "
      "$r.Headers.Add('X-Hands-Token', [IO.File]::ReadAllText((Join-Path $d 'token')).Trim()); $r.ContentLength = $b.Length; "
      "$s = $r.GetRequestStream(); $s.Write($b, 0, $b.Length); $s.Close(); $q = $r.GetResponse(); $t = (New-Object IO.StreamReader($q.GetResponseStream())).ReadToEnd(); $q.Close(); if ($t) { [Console]::Out.Write($t) } } } catch { }; exit 0") % (PORT, (WAIT - 10) * 1000, (WAIT - 10) * 1000)
SH = 'd="$HOME/.local/share/hands-agents"; [ -f "$d/running" ] && curl -s -m %d -H "X-Hands-Token: $(cat "$d/token")" -H "Content-Type: application/json" --data-binary @- http://127.0.0.1:%d/copilot 2>/dev/null; exit 0' % (WAIT - 10, PORT)
def copilot_on(): return os.path.exists(COPILOT)
def copilot(on):
    if on: _write(COPILOT, {'version': 1, 'hooks': {ev: [{'type': 'command', 'powershell': PS, 'bash': SH, 'timeoutSec': WAIT if ev == 'PreToolUse' else 10}] for ev in ('UserPromptSubmit', 'PreToolUse', 'Stop', 'SessionEnd')}})
    elif os.path.exists(COPILOT): os.remove(COPILOT)
def running(on):
    if on: token(); open(ON, 'w').write(str(os.getpid()))
    else:
        try: os.remove(ON)
        except OSError: pass
