"""Pictures of the games for the home screen, from the screenshots in the games' repository (Chess comes from gsim).
Usage: python3 gen_games.py <clone of the games repository> <chess picture> <main/art>"""
import sys, numpy as np
from PIL import Image
D, chess, A = sys.argv[1] + '/docs/', sys.argv[2], sys.argv[3] + '/'
L = [('tower', D + 'tower_upgrades.png'), ('cricket', D + 'cricket_batting.png'), ('brawlers', D + 'brawlers.png'), ('starfall', D + 'starfall.png'), ('hollowroot', D + 'hollowroot_day.png'), ('chess', chess), ('ttt', D + 'tictactoe.png')]
y, x = np.mgrid[0:480, 0:800].astype(np.float32); s = lambda v: np.clip(v, 0, 1) ** 2 * (3 - 2 * np.clip(v, 0, 1))
# darker where the words, the apps and the row of games are
dark = 1 - np.clip(.80 * s(1.06 - x / 560) * s(1.5 - abs(y - 262) / 170) + .62 * s(1.25 - y / 190) + .30 * s(1.6 - y / 44) + .82 * s((y - 285) / 130), 0, .90)
W, H = 168, 96; at = Image.new('RGB', (W * len(L), H))
for i, (n, f) in enumerate(L):
    im = Image.open(f).convert('RGB').resize((800, 480), Image.NEAREST); a = np.asarray(im).astype(np.float32)
    Image.fromarray((a * (dark * .92)[..., None]).astype(np.uint8)).save(A + f'g_{n}.jpg', quality=80)
    at.paste(im.crop((0, 11, 800, 468)).resize((W, H), Image.LANCZOS), (i * W, 0))
at.convert('RGB').save(A + 'g_cards.jpg', quality=90, subsampling=0, optimize=True)
