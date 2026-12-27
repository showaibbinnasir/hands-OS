#!/usr/bin/env python3
"""The downloads on the website:  python3 site/apps.py <releases.json> <tools/agents> <developer/templates> <folder to write>
handsDeveloper is linked to its newest release. hands Agents and the two starters are packed here, straight from their folders."""
import json, pathlib, sys, zipfile
rel, src, tpl, out = json.load(open(sys.argv[1])), *map(pathlib.Path, sys.argv[2:5]); out.mkdir(parents=True, exist_ok=True)
rel = [r for r in rel if r['tag_name'].startswith('developer-v') and not r['draft'] and not r['prerelease']]
r = max(rel, key=lambda r: [int(x) for x in r['tag_name'][11:].split('.')]); a = next(a for a in r['assets'] if a['name'].endswith('.exe'))
READ = """hands Agents: answer Claude Code and GitHub Copilot from your hands OS board.

1. Install Python 3 from python.org if you don't have it.
2. Unpack the whole folder, then double-click "hands Agents".
3. Connect the board with the port marked USB TO UART.
4. Turn on Claude Code or GitHub Copilot in the window, then restart that agent.
5. Press "Try it". The board shows a pretend request, nothing is run.

To remove it, turn both off in the window first, then delete this folder.
https://github.com/showaibbinnasir/hands-OS
"""
START = """This is a complete %s for hands OS. It already runs.

1. Get handsDeveloper: https://showaibbinnasir.github.io/hands-OS/make.html
2. Drag this folder (or the zip file) into it. You see the %s running at once.
3. Open main.lua in any editor, change something and save. It starts again by itself.
4. When you like it: fill in Store page, run Checks, press Publish.

main.lua      the program. Its first lines are the easiest to change
README.md     name, short line and description for the store
GUIDE.md      everything a program can use, on one page. Give it to an AI too
logo.png      add your own if you have one. Any square picture
screenshot1.png, screenshot2.png      add them, or let handsDeveloper take them
"""
def pack(name, folder, files):          # the same files always give the same zip
    with zipfile.ZipFile(out / name, 'w', zipfile.ZIP_DEFLATED) as f:
        for n, data in files: i = zipfile.ZipInfo(folder + '/' + n, (2026, 1, 1, 0, 0, 0)); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16; f.writestr(i, data)
    return {'file': name, 'size': (out / name).stat().st_size}
crlf = lambda b: (b if isinstance(b, bytes) else b.encode()).replace(b'\r\n', b'\n').replace(b'\n', b'\r\n')
files = [('Read me.txt', crlf(READ))]
for p in sorted(src.rglob('*')):
    n = p.relative_to(src).as_posix()
    if p.is_file() and p.suffix in ('.py', '.bat', '.txt') and not n.startswith('test_') and '__pycache__' not in n: files.append((n, crlf(p.read_bytes()) if p.suffix == '.bat' else p.read_bytes()))
for n in ('hands Agents.bat', 'hands_agents.py', 'server.py', 'lib/serial/serialwin32.py'): assert n in dict(files), n
agents = pack('hands-Agents.zip', 'hands Agents', files)
kit = {k: pack(f'hands-OS-starter-{k}.zip', 'My ' + k.title(), [('START HERE.txt', crlf(START % (k, k))), *((f, (tpl / k / f).read_bytes()) for f in ('main.lua', 'README.md')), ('GUIDE.md', (tpl / 'GUIDE.md').read_bytes())]) for k in ('game', 'tool')}
(out / 'apps.json').write_text(json.dumps({'developer': {'version': r['tag_name'][11:], 'url': a['browser_download_url'], 'size': a['size']}, 'agents': agents, 'starter': kit}, indent=1)); print((out / 'apps.json').read_text())
