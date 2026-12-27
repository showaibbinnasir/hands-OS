#!/usr/bin/env python3
"""Puts together what the website writes to a board:  python3 site/files.py <hands-os.bin> <version> <notes> <build folder> <folder to write>
The build folder is made by idf.py from the source of the same release (start-up part and layout). Needs IDF_PATH for the empty storage."""
import csv, hashlib, json, os, pathlib, struct, subprocess, sys, tempfile
app, version, notes, build, out = sys.argv[1:]; out = pathlib.Path(out); build = pathlib.Path(build); out.mkdir(parents=True, exist_ok=True)
A = {'nvs': 0x9000, 'otadata': 0x49000, 'phy_init': 0x4B000, 'ota_0': 0x50000, 'ota_1': 0xA50000, 'storage': 0x1450000}          # src/board.js counts on these
table = (build / 'partition_table/partition-table.bin').read_bytes(); got = {}
for i in range(0, len(table), 32):
    if table[i:i + 2] == b'\xaa\x50': _, _, _, at, size, name, _ = struct.unpack('<2sBBII16sI', table[i:i + 32]); got[name.rstrip(b'\0').decode()] = (at, size)
if {k: v[0] for k, v in got.items()} != A: sys.exit(f'The layout changed: {got}. Change site/src/board.js and this file too.')
boot = (build / 'bootloader/bootloader.bin').read_bytes(); data = pathlib.Path(app).read_bytes()
if boot[0] != 0xE9 or struct.unpack('<H', boot[12:14])[0] != 18 or 0x2000 + len(boot) > 0x8000: sys.exit('That is not a start-up part for the ESP32-P4.')
if data[0] != 0xE9 or struct.unpack('<H', data[12:14])[0] != 18 or data[48:80].split(b'\0')[0].decode() != version or data[80:112].split(b'\0')[0] != b'hands_os' or len(data) > got['ota_0'][1]: sys.exit('That is not hands OS ' + version)
with tempfile.TemporaryDirectory() as t:
    os.mkdir(t + '/empty'); subprocess.run([sys.executable, os.environ['IDF_PATH'] + '/components/fatfs/fatfsgen.py', t + '/empty', '--output_file', t + '/s.bin', '--partition_size', str(got['storage'][1]), '--sector_size', '4096', '--long_name_support', '--use_default_datetime'], check=True); s = pathlib.Path(t + '/s.bin').read_bytes()
if len(s) != got['storage'][1] or s[510:512] != b'\x55\xaa' or s[11:13] != b'\x00\x10': sys.exit('The empty storage came out wrong.')
sec = lambda a: s[a] | s[a + 1] << 8
head = (sec(14) + s[16] * sec(22)) * 4096 + sec(17) * 32; storage = s[:(head + 4095) // 4096 * 4096]              # the list of files is all that matters, the rest is free space
parts = [('settings', 'nvs', None, False), ('radio', 'phy_init', None, False), ('storage', 'storage', storage, False), ('layout', 0x8000, table, True), ('slot', 'otadata', None, True), ('app', 'ota_0', data, True), ('start', 0x2000, boot, True)]      # the start-up part last
o = []
for name, at, b, keep in parts:
    p = {'name': name, 'at': at if isinstance(at, int) else got[at][0], 'keep': keep}
    if b is None: p['blank'] = got[at][1]
    else: f = f'{name}-{version}.bin'; (out / f).write_bytes(b); p |= {'file': 'files/' + f, 'size': len(b), 'sha256': hashlib.sha256(b).hexdigest()}
    o.append(p)
(out / 'install.json').write_text(json.dumps({'version': version, 'notes': notes, 'parts': o}, indent=1)); print(f'hands OS {version}:', ', '.join(f"{p['name']} {p.get('size', p.get('blank'))}" for p in o))
