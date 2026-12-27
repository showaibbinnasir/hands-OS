#!/usr/bin/env python3
"""Packs the apps in apps/ for the App Store of hands OS.   python3 make.py
Every folder in apps/ is one app: app.txt (name and so on), main.lua, and any pictures it uses.
Written to dist/: index.tsv (the list the board reads), icons.png, packages/*.hap, shots/*.jpg.
Icons are from Phosphor (MIT): npm install @phosphor-icons/web, or set PHOSPHOR to its src/fill folder."""
import hashlib, io, os, re, shutil, struct, sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter
D = os.path.dirname(os.path.abspath(__file__)); PH = os.environ.get('PHOSPHOR', os.path.join(D, 'node_modules/@phosphor-icons/web/src/fill'))
CODE = {m[0]: int(m[1], 16) for m in re.findall(r'\.ph-fill\.ph-([a-z0-9-]+):before \{\s*content: "\\([0-9a-f]+)"', open(PH + '/style.css').read())}
ORDER = ['noodle', 'doubleup', 'bricks', 'quiet', 'twins', 'piano', 'sketch', 'timer', 'calc']
INK = (23, 19, 11)
def rgb(h): return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))
def mix(a, b, t): return tuple(round(x + (y - x) * t) for x, y in zip(a, b))
def glyph(name, size, S=4):
    f = ImageFont.truetype(PH + '/Phosphor-Fill.ttf', size * S); im = Image.new('L', (size * S * 2,) * 2); ImageDraw.Draw(im).text((size * S, size * S), chr(CODE[name]), font=f, fill=255, anchor='mm')
    im = im.crop(im.getbbox()); return im.resize((max(1, im.width // S), max(1, im.height // S)), Image.LANCZOS)
def stamp(im, g, cx, cy, c): im.paste(Image.new('RGB', g.size, c), (int(cx - g.width / 2), int(cy - g.height / 2)), g)
def disc(im, cx, cy, r, c, a=1.0, S=4):
    n = int(r * 2 + 4); m = Image.new('L', (n * S, n * S)); ImageDraw.Draw(m).ellipse((2 * S, 2 * S, (n - 2) * S, (n - 2) * S), fill=int(255 * a)); m = m.resize((n, n), Image.LANCZOS); im.paste(Image.new('RGB', (n, n), c), (int(cx - n / 2), int(cy - n / 2)), m)
def icon(a, n=96):
    S = 4; c = rgb(a['c1']); im = Image.new('RGB', (n, n), c); disc(im, n / 2, n / 2, n * .37, mix(c, (255, 255, 255), .3)); g = glyph(a['icon'], int(n * .54)); stamp(im, g, n / 2, n / 2, INK)
    m = Image.new('L', (n * S, n * S)); ImageDraw.Draw(m).rounded_rectangle((0, 0, n * S - 1, n * S - 1), radius=n * S * .25, fill=255); im.putalpha(m.resize((n, n), Image.LANCZOS)); return im
def cover(a):
    c, d = rgb(a['c1']), rgb(a['c2']); im = Image.new('RGB', (800, 480)); px = Image.new('L', (80, 48)); px.putdata([int(255 * min(1, max(0, x / 95 + (y / 160)))) for y in range(48) for x in range(80)])
    im = Image.composite(Image.new('RGB', im.size, mix(d, c, .35)), Image.new('RGB', im.size, mix(d, (6, 8, 16), .62)), px.resize((800, 480), Image.BICUBIC))
    disc(im, 640, 170, 300, c, .10); disc(im, 640, 170, 232, c, .16); disc(im, 640, 170, 168, c); disc(im, 640, 170, 124, mix(c, (255, 255, 255), .3)); disc(im, 450, 62, 22, c, .7); disc(im, 772, 372, 34, c, .5); disc(im, 414, 262, 11, (255, 255, 255), .5)
    stamp(im, glyph(a['icon'], 168), 640, 170, INK); return im
def jpg(im, q=88): b = io.BytesIO(); im.save(b, 'JPEG', quality=q, progressive=False, optimize=False, subsampling='4:2:0'); return b.getvalue()
def png(im): b = io.BytesIO(); im.save(b, 'PNG'); return b.getvalue()
def pack(files):
    head = b'HAP1' + struct.pack('<I', len(files)); off = 8 + 32 * len(files); body = b''
    for n, d in files: assert len(n) < 24; head += n.encode().ljust(24, b'\0') + struct.pack('<II', off + len(body), len(d)); body += d
    return head + body
def twins():        # the pictures on the tiles of Twin Tiles
    N = 'cat dog bird fish butterfly flower-lotus tree cactus car airplane rocket sailboat anchor umbrella guitar crown lightning cake'.split(); s = Image.new('RGBA', (64 * len(N), 64), (255, 255, 255, 0))
    for i, n in enumerate(N): g = glyph(n, 60); s.paste(Image.new('RGBA', g.size, (255, 255, 255, 255)), (64 * i + 32 - g.width // 2, 32 - g.height // 2), g)
    return png(s)
def main():
    out = os.path.join(D, 'dist'); os.makedirs(out + '/packages', exist_ok=True); os.makedirs(out + '/shots', exist_ok=True)
    ids = sorted(os.listdir(D + '/apps'), key=lambda x: (ORDER.index(x) if x in ORDER else 99, x)); rows = []; icons = Image.new('RGBA', (96 * len(ids), 96)); kit = open(D + '/lib/kit.lua').read()
    for i, k in enumerate(ids):
        p = f'{D}/apps/{k}/'; a = dict(l.split('=', 1) for l in open(p + 'app.txt').read().splitlines() if '=' in l); assert a['id'] == k and re.fullmatch('[a-z0-9]{2,13}', k)
        src = open(p + 'main.lua').read(); src = kit + src if a.get('kit') == 'yes' else src
        info = ''.join(f'{x}={a[x]}\n' for x in 'id name line version kind api maker c1 c2'.split()); ic = icon(a); icons.paste(ic, (96 * i, 0))
        files = [('info', info.encode()), ('icon.png', png(ic)), ('cover.jpg', jpg(cover(a))), ('main.lua', src.encode())]
        if k == 'twins': files.append(('icons.png', twins()))
        files += [(f, open(p + f, 'rb').read()) for f in sorted(os.listdir(p)) if f not in ('app.txt', 'main.lua')]
        b = pack(files); name = f"{k}-{a['version']}.hap"
        for f in os.listdir(out + '/packages'):
            if f.startswith(k + '-') and f != name: os.remove(f'{out}/packages/{f}')
        open(f'{out}/packages/{name}', 'wb').write(b); n = 0
        while os.path.exists(f'{out}/shots/{k}-{n + 1}.jpg'): n += 1
        rows.append('\t'.join([k, a['name'], a['line'], a['version'], a['kind'], a['api'], str(len(b)), hashlib.sha256(b).hexdigest(), a['c1'], a['c2'], a['maker'], str(n), a['about']])); print(k, len(b) // 1024, 'KB', n, 'shots')
    ip = png(icons); open(out + '/icons.png', 'wb').write(ip); open(out + '/index.tsv', 'w').write(f'HSTORE\t1\t{len(rows)}\t{hashlib.sha256(ip).hexdigest()}\n' + '\n'.join(rows) + '\n')
if __name__ == '__main__': main()
