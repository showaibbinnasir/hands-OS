#!/usr/bin/env python3
"""The two PC apps on the website:  python3 site/apps.py <releases.json> <tools/agents> <folder to write>
handsDeveloper is linked to its newest release. hands Agents is packed here, straight from its folder."""
import json, pathlib, sys, zipfile
rel, src, out = json.load(open(sys.argv[1])), pathlib.Path(sys.argv[2]), pathlib.Path(sys.argv[3]); out.mkdir(parents=True, exist_ok=True)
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
z = out / 'hands-Agents.zip'
with zipfile.ZipFile(z, 'w', zipfile.ZIP_DEFLATED) as f:
    def put(name, data): i = zipfile.ZipInfo('hands Agents/' + name, (2026, 1, 1, 0, 0, 0)); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16; f.writestr(i, data)
    put('Read me.txt', READ.replace('\n', '\r\n'))
    for p in sorted(src.rglob('*')):
        n = p.relative_to(src).as_posix()
        if p.is_file() and p.suffix in ('.py', '.bat', '.txt') and not n.startswith('test_') and '__pycache__' not in n: put(n, p.read_bytes().replace(b'\r\n', b'\n').replace(b'\n', b'\r\n') if p.suffix == '.bat' else p.read_bytes())
    names = f.namelist()
for n in ('hands Agents.bat', 'hands_agents.py', 'server.py', 'lib/serial/serialwin32.py'): assert 'hands Agents/' + n in names, n
(out / 'apps.json').write_text(json.dumps({'developer': {'version': r['tag_name'][11:], 'url': a['browser_download_url'], 'size': a['size']}, 'agents': {'file': z.name, 'size': z.stat().st_size}}, indent=1)); print((out / 'apps.json').read_text(), len(names), 'files')
