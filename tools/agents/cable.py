"""The USB cable to the board. One line at a time, each with a check number, repeated until the board says it arrived. See PROTOCOL.md."""
import os, sys, threading, time, zlib
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'lib'))
import serial
from serial.tools import list_ports
CHIPS = {0x1A86, 0x303A}                 # the USB chips on this kind of board
YES, NO, PC, TIME, GONE = range(5)
def enc(s): return ''.join(c if '!' <= c <= '~' and c not in '%@*' else '%%%02X' % ord(c) if ord(c) < 256 else '?' for c in str(s)) or '%20'
def make(*f):
    s = 'HX1 ' + ' '.join(enc(x) for x in f); return ('@%s *%08x\n' % (s, zlib.crc32(s.encode()))).encode()
def read(raw):
    raw = raw.strip(); i = raw.rfind(b'@HX1 ')
    if i < 0 or len(raw) - i < 17 or raw[-10:-8] != b' *': return None
    body = raw[i + 1:-10]
    try: ok = zlib.crc32(body) == int(raw[-8:], 16)
    except ValueError: return None
    return body.decode('ascii', 'replace').split(' ')[1:] if ok else None

class Cable(threading.Thread):
    """brain: gives .hello() -> (pc name, queue length), .everything() -> lines that rebuild the board, .answer(id, letter), .lost()"""
    def __init__(self, brain, port=None):
        super().__init__(daemon=True); self.brain, self.want = brain, port; self.q, self.cv = [], threading.Condition(); self.linked = False; self.boot = None; self.state = 'Looking for the board'; self.paused = False; self.stop = False; self.s = None; self.n = 0; self.buf = b''
    def send(self, *f, then=None):
        with self.cv:
            if self.linked: self.q.append((f, then)); self.cv.notify()
    def drop(self):
        was, self.linked, self.boot = self.linked, False, None
        with self.cv: self.q.clear()
        try: self.s and self.s.close()
        except Exception: pass
        self.s = None; self.buf = b''
        if was: self.brain.lost()
    def pause(self, on): self.paused = on; self.state = 'Cable released' if on else 'Looking for the board'
    def ports(self):
        if self.want: return [self.want]
        return [p.device for p in list_ports.comports() if p.vid in CHIPS]
    def open(self, name):
        s = serial.serial_for_url(name, 115200, timeout=.05, write_timeout=2, do_not_open=True)
        try: s.dtr = False; s.rts = False              # these two wires restart the board
        except Exception: pass
        s.open(); return s
    def hear(self, seconds, num):
        """Reads until the board confirms line num. Answers that arrive on the way are passed on."""
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            self.buf += self.s.read(512)
            while b'\n' in self.buf:
                raw, self.buf = self.buf.split(b'\n', 1); f = read(raw)
                if not f: continue
                if f[1] == 'a' and len(f) >= 4 and self.linked: self.brain.answer(f[2], f[3])
                if f[1] == 'k' and len(f) >= 3 and f[0] == str(num): return f[2]
            self.buf = self.buf[-4096:]
        return None
    def put(self, f):
        self.n = self.n % 999999 + 1; b = make(self.n, *f)
        for _ in range(5):
            self.s.write(b); k = self.hear(.35 + len(b) / 9000, self.n)
            if k: return k
        return None
    def run(self):
        while not self.stop:
            if self.paused: self.drop(); time.sleep(.2); continue
            try:
                if not self.s:
                    ps = self.ports()
                    if not ps: self.state = 'Plug the board into this PC'; time.sleep(1); continue
                    for p in ps:
                        try: self.s = self.open(p)
                        except Exception as e:
                            busy = 'denied' in str(e).lower() or 'busy' in str(e).lower() or 'PermissionError' in str(e); self.state = '%s is used by another program. Close the log in VS Code.' % p if busy else "%s didn't open" % p; continue
                        if self.put(('H', *self.brain.hello())): self.port = p; break
                        self.state = "The board doesn't answer. It needs hands OS with the Agents app."; self.s.close(); self.s = None
                    if not self.s: time.sleep(1.5); continue
                with self.cv:
                    if not self.q and self.linked: self.cv.wait(.05)
                    job = self.q.pop(0) if self.q else None
                if job: ok = self.put(job[0])
                elif not self.linked or time.monotonic() - self.last > 1.5: ok = self.put(('H', *self.brain.hello()))
                else: self.hear(.02, -1); continue
                if not ok: self.state = "The board stopped answering"; self.drop(); continue
                self.last = time.monotonic()
                if job and job[1] and ok == self.boot: job[1]()
                if ok != self.boot:                    # first contact, or the board was restarted: tell it everything again
                    first = self.boot is None; self.boot = ok
                    if not first: self.brain.lost()
                    with self.cv: self.q[:] = [(('Z',), None)] + self.brain.everything()
                    self.linked = True; self.state = 'Connected to the board on %s' % self.port
            except Exception as e: self.state = 'The cable was pulled out' if self.linked else str(e)[:90]; self.drop(); time.sleep(.7)
        self.drop()
