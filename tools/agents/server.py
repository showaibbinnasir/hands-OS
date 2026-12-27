"""Listens on this PC only, for the hooks of Claude Code and GitHub Copilot."""
import hmac, json, os, select, socket, threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import words
from brain import WORKING, WAITING, DONE
from cable import YES, NO
PORT = 47811
NAMES = {'claude': 'Claude Code', 'copilot': 'Copilot'}
REFUSED = 'The user refused this on their hands OS board. Do not try it another way; ask them what they want instead.'
def handle(brain, agent, e, alive):
    """One event from an agent -> what to answer, {} for no opinion."""
    ev = str(e.get('hook_event_name') or ''); sid = agent + ':' + str(e.get('session_id') or 'x'); cwd = str(e.get('cwd') or ''); project = os.path.basename(cwd.replace('\\', '/').rstrip('/')) or 'project'; name = NAMES[agent]
    if ev == 'UserPromptSubmit': brain.note(sid, name, project, WORKING, e.get('prompt') or 'Working')
    elif ev in ('Stop', 'AgentStop'): brain.note(sid, name, project, DONE, e.get('last_assistant_message') or 'Finished')
    elif ev == 'SessionEnd': brain.forget(sid)
    elif ev == 'Notification' and e.get('notification_type') in ('idle_prompt', 'agent_needs_input'): brain.note(sid, name, project, WAITING, e.get('message') or 'Waiting for you')
    elif ev in ('PermissionRequest', 'PreToolUse'):
        d = words.describe(e.get('tool_name'), e.get('tool_input'), cwd)
        if d['kind'] == 'ask': brain.note(sid, name, project, WAITING, 'Has a question for you on the PC'); return {}
        # PreToolUse comes for everything, also for what the agent may do anyway. Only commands that change something are asked here.
        if ev == 'PreToolUse' and (d['kind'] != 'shell' or d['risk'] == words.LOOK): brain.note(sid, name, project, WORKING, d['title'] if d['kind'] in ('shell', 'file', 'web') else 'Working'); return {}
        how = brain.ask(sid, name, project, d, alive)
        if how not in (YES, NO): return {}
        if ev == 'PermissionRequest': return {'hookSpecificOutput': {'hookEventName': ev, 'decision': {'behavior': 'allow'} if how == YES else {'behavior': 'deny', 'message': REFUSED}}}
        o = {'permissionDecision': 'allow' if how == YES else 'deny', 'permissionDecisionReason': 'Approved on the hands OS board' if how == YES else REFUSED}
        return {**o, 'hookSpecificOutput': {'hookEventName': ev, **o}}
    return {}
def serve(brain, token, port=PORT):
    class H(BaseHTTPRequestHandler):
        protocol_version = 'HTTP/1.1'
        def log_message(self, *a): pass
        def reply(self, code, b=b''): self.send_response(code); self.send_header('Content-Type', 'application/json'); self.send_header('Content-Length', str(len(b))); self.send_header('Connection', 'close'); self.end_headers(); self.wfile.write(b); self.close_connection = True
        def alive(self):
            try: r, _, _ = select.select([self.connection], [], [], 0); return not r or self.connection.recv(1, socket.MSG_PEEK) != b''
            except OSError: return False
        def do_POST(self):
            try:
                n = int(self.headers.get('Content-Length') or 0)
                if self.headers.get('Host') not in ('127.0.0.1:%d' % port, 'localhost:%d' % port) or self.headers.get('Origin') or not hmac.compare_digest(self.headers.get('X-Hands-Token') or '', token): return self.reply(403)
                agent = self.path.strip('/')
                if agent not in NAMES or not 0 < n < 20_000_000: return self.reply(404)
                e = json.loads(self.rfile.read(n).decode('utf-8-sig')); o = handle(brain, agent, e, self.alive) if isinstance(e, dict) else {}
                self.reply(200, json.dumps(o).encode() if o else b'')
            except (ConnectionError, OSError): pass
            except Exception as x:
                try: self.reply(200)                   # no opinion: the agent asks on the PC
                except OSError: pass
                print('event ignored:', repr(x))
    class S(ThreadingHTTPServer): daemon_threads = True; allow_reuse_address = os.name != 'nt'
    s = S(('127.0.0.1', port), H); threading.Thread(target=s.serve_forever, daemon=True).start(); return s
