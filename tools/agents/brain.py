"""Knows every agent session and every open question. The one rule: without a clear answer from the board, the agent gets no answer and asks on the PC as always."""
import os, platform, secrets, socket, threading, time
import words
from cable import Cable, YES, NO, PC, TIME, GONE
WORKING, WAITING, DONE = range(3)
CHUNK = 380
class Ask:
    def __init__(self, sid, agent, project, d, seconds): self.id = secrets.token_hex(5); self.sid, self.agent, self.project, self.d = sid, agent, project, d; self.end = time.monotonic() + seconds; self.how = None; self.shown = False; self.ev = threading.Event()
class Brain:
    def __init__(self, port=None, seconds=60): self.mx = threading.RLock(); self.ses, self.asks, self.past = {}, [], {}; self.now = None; self.seconds = seconds; self.pc = words.short(platform.node() or 'your PC', 30); self.cable = Cable(self, port)
    # ---- what the cable asks
    def hello(self): return self.pc, max(0, len(self.asks) - 1)
    def _s(self, k): v = self.ses[k]; return 'S', v['id'], v['agent'], v['project'], v['state'], v['line'], int(time.monotonic() - v['at'])
    def everything(self):
        with self.mx: return [(self._s(k), None) for k in self.ses]
    def lost(self):
        with self.mx:
            for a in self.asks[:]: self._end(a, None)
    def answer(self, i, letter):
        with self.mx:
            a = self.now
            if a and a.id == i and a.how is None and a.shown and time.monotonic() < a.end and letter in 'ynp' and not (letter == 'y' and a.d['cut']): self._end(a, {'y': YES, 'n': NO, 'p': PC}[letter])
            elif i in self.past: self.cable.send('C', i, self.past[i])
    # ---- questions, one at a time on the board
    def _end(self, a, how):
        if a not in self.asks: return
        a.how = how; self.asks.remove(a); h = GONE if how is None else how; self.past[a.id] = h
        while len(self.past) > 20: self.past.pop(next(iter(self.past)))
        if self.now is a: self.now = None; self.cable.send('C', a.id, h)
        a.ev.set(); self._next()
    def _next(self):
        if self.now or not self.asks: return
        a = self.now = self.asks[0]; d = a.d; b = d['body']; import zlib
        self.cable.send('R', a.id, a.agent, a.project, d['title'], d['why'], d['risk'], int(max(1, a.end - time.monotonic())), ('c' if d['cut'] else '') + ('d' if d['diff'] else '') or '-', len(b), '%08x' % zlib.crc32(b.encode()))
        for i in range(0, len(b), CHUNK): self.cable.send('B', a.id, i, b[i:i + CHUNK], then=(lambda: setattr(a, 'shown', True)) if i + CHUNK >= len(b) else None)
    def ask(self, sid, agent, project, d, alive=lambda: True):
        """Waits for the person. YES or NO only when it was tapped on the board; anything else means: ask on the PC."""
        if not self.cable.linked: return None
        a = Ask(sid, agent, project, d, self.seconds)
        with self.mx: self.asks.append(a); self._next()
        self.note(sid, agent, project, WAITING, d['title'])
        while not a.ev.wait(.2):
            with self.mx:
                if a.how is None and a in self.asks and (time.monotonic() > a.end or not alive() or not self.cable.linked): self._end(a, TIME if time.monotonic() > a.end else None)
        if a.how == YES: self.note(sid, agent, project, WORKING, d['title'])
        elif a.how == NO: self.note(sid, agent, project, WORKING, 'You refused: ' + d['title'])
        else: self.note(sid, agent, project, WAITING, 'Waits on the PC: ' + d['title'])
        return a.how
    # ---- what each agent is doing
    def note(self, sid, agent, project, state, line):
        with self.mx:
            v = self.ses.get(sid) or {'id': secrets.token_hex(5)}; new = v.get('state') != state
            v.update(agent=words.short(agent, 18), project=words.short(project or 'project', 38), state=state, line=words.short(line, 94)); v['at'] = time.monotonic() if new or 'at' not in v else v['at']; v['seen'] = time.monotonic(); self.ses[sid] = v
            for k in sorted(self.ses, key=lambda k: self.ses[k]['seen'])[:-8]: self.forget(k)
            if sid in self.ses: self.cable.send(*self._s(sid))
    def forget(self, sid):
        with self.mx:
            v = self.ses.pop(sid, None)
            if v: self.cable.send('X', v['id'])
