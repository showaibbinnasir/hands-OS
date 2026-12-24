"""Artwork for the Weather app: clouds (cloud.c), a moon map, the sun's surface and the small icons."""
import io, subprocess, sys
import numpy as np, cairosvg
from PIL import Image
from scipy.ndimage import gaussian_filter, map_coordinates, zoom
A = '../../main/art/'
subprocess.run('gcc -O3 -march=native -ffast-math -fopenmp cloud.c -lm -o /tmp/cloud', shell=True, check=True)
def cloud(name, w, h, seed, band):
    subprocess.run(['/tmp/cloud', str(w), str(h), str(seed), str(band), '/tmp/c.pgm'], check=True)
    a = np.array(Image.open('/tmp/c.pgm')).astype(float); l, al = a[:h], a[h:]
    # colour carries on underneath the transparent parts, so JPEG doesn't leave a rim
    for _ in range(12):
        m = al > 12; b = gaussian_filter(l * m, 3) / np.maximum(gaussian_filter(m.astype(float), 3), 1e-3); l = np.where(m, l, np.where(gaussian_filter(m.astype(float), 3) > .002, b, 190))
    Image.fromarray(np.vstack([l, al]).clip(0, 255).astype(np.uint8)).save(A + name, quality=86)
cloud('w_cloud_a.jpg', 272, 144, 9.2, 0); cloud('w_cloud_b.jpg', 208, 112, 12.6, 0); cloud('w_band.jpg', 512, 128, 3.3, 1)

r = np.random.default_rng(7)
def noise(h, w, base, octs, wrapy=False, fall=.55):
    out = np.zeros((h, w)); a = 1; t = 0
    for o in range(octs):
        gx, gy = base * 2 ** (o + 1), base * 2 ** o
        g = r.random((gy + 1, gx)); g = np.hstack([g, g[:, :1]])
        if wrapy: g[-1] = g[0]
        y, x = np.mgrid[0:h, 0:w]; out += a * map_coordinates(g, [y / h * gy, x / w * gx], order=1 if o > 5 else 3, mode='nearest'); t += a; a *= fall
    return out / t
# ---- the Moon: seas and the best known craters where they really are ----
W, H = 720, 360
lat = (90 - (np.arange(H) + .5) * 180 / H)[:, None] * np.ones((1, W)); lon = ((np.arange(W) + .5) * 360 / W - 180)[None] * np.ones((H, 1))
P = np.stack([np.cos(np.radians(lat)) * np.sin(np.radians(lon)), np.sin(np.radians(lat)), np.cos(np.radians(lat)) * np.cos(np.radians(lon))], -1)
def vec(a, o): a, o = np.radians(a), np.radians(o); return np.array([np.cos(a) * np.sin(o), np.sin(a), np.cos(a) * np.cos(o)])
def ang(a, o): return np.degrees(np.arccos((P @ vec(a, o)).clip(-1, 1)))
wob = (noise(H, W, 4, 6) - .5)
alb = .73 + (noise(H, W, 5, 7) - .5) * .34
sea = np.zeros((H, W))
for a, o, rad in [(34,-17,15.5),(27,18,10.5),(9,30,12.5),(1,36,9),(17,59,8),(-7,51,11),(-2,47,8),(-15,35,6.5),(20,-55,17),(4,-50,15),(38,-55,13),(-9,-42,11),(-21,-16,11),(-12,-24,9),(-24,-39,7.5),(13,4,5.5),(7,-30,10),(57,-25,7),(58,-8,7),(57,10,7),(56,28,6)]:
    sea = np.maximum(sea, 1 / (1 + np.exp((ang(a, o) + wob * 26 - rad) * .75)))
alb = alb * (1 - .47 * sea) + sea * (noise(H, W, 8, 5) - .5) * .10
relief = np.zeros((H, W))
def crater(a, o, rad, depth, bright=0):
    d = ang(a, o); m = d < rad * 2.4
    # lit a little from the west, like most photographs
    dx = ((lon - o + 180) % 360 - 180) * np.cos(np.radians(lat)) / rad; q = d / rad
    f = np.where(q < 1, -dx * depth * q ** 2, dx * depth * np.exp(-(q - 1) * 5)); relief[m] += f[m]
    rim = np.exp(-((q - 1) / .16) ** 2) * depth * .20; relief[m] += rim[m]
    if bright: relief[:] += bright * np.exp(-(d / (rad * 2.2)) ** 2)
for i in range(1500):
    a = np.degrees(np.arcsin(r.uniform(-1, 1))); o = r.uniform(-180, 180); s = .55 * r.pareto(1.7) + .55
    if s > 3.4: continue
    iy, ix = int((90 - a) * H / 180) % H, int((o + 180) * W / 360) % W
    if sea[iy, ix] > .5 and r.random() < .8: continue
    crater(a, o, s, r.uniform(.05, .13))
for a, o, s, rays in [(-43.3,-11.2,2.2,60),(9.6,-20,2.1,17),(8.1,-38,1.2,11),(23.7,-47.4,1.2,7),(-8.9,61,2.4,7),(16,46.8,1.0,9),(-58,-14,4.5,0),(51.6,-9.4,1.9,0),(-9.2,-1.8,2.8,0),(-13.5,-2.8,2.0,0),(-21,25,1.9,0)]:
    crater(a, o, s, .14, .16 if rays else 0)
    if rays:
        d = ang(a, o); v = vec(a, o); n = np.cross([0, 1, 0], v); n /= np.linalg.norm(n); th = np.arctan2(P @ np.cross(v, n), P @ n); ray = np.zeros_like(d)
        for k in range(13): c = r.uniform(-np.pi, np.pi); wd = r.uniform(.018, .05); ray += np.exp(-(((th - c + np.pi) % (2 * np.pi) - np.pi) / wd) ** 2) * r.uniform(.4, 1)
        relief += .17 * ray.clip(0, 1) * np.exp(-d / rays * 1.5) * (d > s) * (.6 + .8 * noise(H, W, 16, 3))
Image.fromarray(((alb + relief) * 255 * 1.02).clip(0, 255).astype(np.uint8)).save(A + 'w_moon.jpg', quality=88)
# ---- the Sun: tileable granules ----
n = noise(256, 256, 4, 6, True, .62); g = 1 - np.abs(noise(256, 256, 7, 5, True, .6) - .5) * 5
s = .55 * (n - n.min()) / np.ptp(n) + .45 * g.clip(0, 1) ** 2; s = (s - s.min()) / np.ptp(s)
Image.fromarray((s * 255).astype(np.uint8)).save(A + 'w_sun.jpg', quality=88)
# ---- icons: Meteocons by Bas Milius (MIT) ----
I = ['clear-day', 'clear-night', 'partly-cloudy-day', 'partly-cloudy-night', 'overcast', 'fog', 'drizzle', 'rain', 'extreme-rain', 'sleet', 'snow', 'thunderstorms-rain']
S = 52; at = Image.new('RGBA', (S * len(I), S))
for i, k in enumerate(I):
    im = Image.open(io.BytesIO(cairosvg.svg2png(url=f'node_modules/@meteocons/svg-static/fill/{k}.svg', output_width=S * 4, output_height=S * 4))); im = im.crop((22, 40, 186, 184) if i != 0 else (18, 18, 190, 190)); q = Image.new('RGBA', (172, 172)); q.paste(im, ((172 - im.width) // 2, (172 - im.height) // 2))
    at.paste(q.resize((S, S), Image.LANCZOS), (i * S, 0))
at.save(A + 'w_icons.png', optimize=True)
