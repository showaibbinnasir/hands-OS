"""hands Agents: lets the board answer Claude Code and GitHub Copilot. Start it with "hands Agents.bat"."""
import argparse, atexit, os, sys, threading, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hooks, server, words
from brain import Brain
from cable import NO, PC, TIME, YES
def window(brain):
    import tkinter as tk
    from tkinter import messagebox
    BG, FG, SUB, ROW = '#10141f', '#eef2fa', '#93a0b8', '#1b2133'
    try: import ctypes; ctypes.windll.shcore.SetProcessDpiAwareness(1)          # sharp letters on Windows
    except Exception: pass
    w = tk.Tk(); w.title('hands Agents'); w.configure(bg=BG, padx=22, pady=18); w.resizable(False, False)
    tk.Label(w, text='hands Agents', font=('Segoe UI Semibold', 18), bg=BG, fg=FG).grid(row=0, column=0, columnspan=2, sticky='w')
    st = tk.Label(w, font=('Segoe UI', 11), bg=BG, fg=SUB, wraplength=int(w.winfo_fpixels('6i') * .8), justify='left', anchor='w'); st.grid(row=1, column=0, columnspan=2, sticky='w', pady=(2, 14))
    fresh = []
    def line(r, name, sub, is_on, change, on_word='On', off_word='Turn on'):
        f = tk.Frame(w, bg=ROW, padx=14, pady=10); f.grid(row=r, column=0, columnspan=2, sticky='ew', pady=4); f.columnconfigure(0, weight=1)
        tk.Label(f, text=name, font=('Segoe UI Semibold', 12), bg=ROW, fg=FG).grid(row=0, column=0, sticky='w'); tk.Label(f, text=sub, font=('Segoe UI', 9), bg=ROW, fg=SUB).grid(row=1, column=0, sticky='w')
        b = tk.Button(f, font=('Segoe UI Semibold', 10), width=9, relief='flat', cursor='hand2'); b.grid(row=0, column=1, rowspan=2)
        def show(): on = is_on(); b.config(text=on_word if on else off_word, bg='#2fa866' if on else '#3b82f6', fg='white', activebackground='#2a3350', activeforeground='white')
        def tap():
            try: change(not is_on())
            except Exception as e: messagebox.showerror('hands Agents', "%s settings couldn't be changed, so nothing was touched.\n\n%s" % (name, e))
            show()
        b.config(command=tap); show(); fresh.append(show)
    line(2, 'GitHub Copilot', 'Commands that change something are asked on the board', hooks.copilot_on, hooks.copilot)
    line(3, 'Claude Code', 'Its permission questions are asked on the board', hooks.claude_on, hooks.claude)
    line(4, 'Let go of the cable', 'Do this before you flash the board or read its log', lambda: brain.cable.paused, brain.cable.pause, 'Take back', 'Let go')
    f = tk.Frame(w, bg=ROW, padx=14, pady=10); f.grid(row=5, column=0, columnspan=2, sticky='ew', pady=4); f.columnconfigure(0, weight=1)
    tk.Label(f, text='Try the board', font=('Segoe UI Semibold', 12), bg=ROW, fg=FG).grid(row=0, column=0, sticky='w'); res = tk.Label(f, text='Sends a pretend request. Nothing is run, whatever you answer', font=('Segoe UI', 9), bg=ROW, fg=SUB); res.grid(row=1, column=0, sticky='w')
    say, n = [], [0]
    def ask(k):
        if brain.cable.paused: brain.cable.pause(False)
        for _ in range(40):                    # the cable may just have been taken back
            if brain.cable.linked: break
            time.sleep(.2)
        c, cwd = (('npm run build', '/work/pretend-project'), ('rm -rf build && git push --force origin main', '/work/pretend-project'))[k % 2]
        how = brain.ask('try', 'Try it', 'pretend-project', words.describe('bash', {'command': c}, cwd)); brain.forget('try')
        say.append({YES: 'You approved it. Nothing was run', NO: 'You refused it', PC: 'You chose to answer on the PC', TIME: 'No answer in time, so the PC would ask'}.get(how, 'The board is not connected yet'))
    def go():
        if tb['state'] == 'disabled': return
        tb.config(state='disabled'); res.config(text='Look at the board now'); threading.Thread(target=ask, args=(n[0],), daemon=True).start(); n[0] += 1
    tb = tk.Button(f, text='Try it', command=go, font=('Segoe UI Semibold', 10), width=9, relief='flat', cursor='hand2', bg='#3b82f6', fg='white', activebackground='#2a3350', activeforeground='white'); tb.grid(row=0, column=1, rowspan=2)
    tk.Label(w, text="Restart an agent after turning it on. No answer on the board never means yes:\nthe agent then asks on this PC. Close this window to stop.", font=('Segoe UI', 9), bg=BG, fg=SUB, justify='left').grid(row=6, column=0, columnspan=2, sticky='w', pady=(12, 0))
    def tick():
        for f_ in fresh: f_()
        if say: res.config(text=say.pop()); tb.config(state='normal')
        st.config(text=('\u25cf  ' if brain.cable.linked else '\u25cb  ') + brain.cable.state, fg='#6fdc9a' if brain.cable.linked else SUB); w.after(400, tick)
    tick(); w.mainloop()
def main():
    p = argparse.ArgumentParser(); p.add_argument('--port', help='for example COM4'); p.add_argument('--seconds', type=int, default=60, help='how long the board waits for you'); p.add_argument('--no-window', action='store_true'); a = p.parse_args()
    a.seconds = max(10, min(a.seconds, hooks.WAIT - 20)); b = Brain(a.port, a.seconds)
    try: server.serve(b, hooks.token())
    except OSError:
        if a.no_window: sys.exit('hands Agents is already running')
        import tkinter as tk; from tkinter import messagebox; tk.Tk().withdraw(); messagebox.showinfo('hands Agents', 'hands Agents is already running.'); return
    b.cable.start(); hooks.running(True); atexit.register(hooks.running, False)
    try:
        if a.no_window:
            last = ''
            while True:
                if b.cable.state != last: last = b.cable.state; print(last, flush=True)
                time.sleep(.3)
        else: window(b)
    except KeyboardInterrupt: pass
    b.cable.stop = True; b.cable.join(2)
if __name__ == '__main__': main()
