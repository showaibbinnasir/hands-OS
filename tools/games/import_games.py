"""Brings the games from https://github.com/Haider-Ontor/ESP32-P4-4.3-Touch-Gaming into main/games.
Usage: python3 import_games.py <clone of that repository> <main/games>
The files stay as they are, apart from two kinds of lines:
 - big pictures a game keeps after it ends are registered, so hands OS can take the memory back
 - a round table of names in names.h keeps the games' short function names (tap, text, line...) out of our way"""
import re, sys, shutil, subprocess, os
src, dst = sys.argv[1], sys.argv[2]
FILES = 'gfx.c gfx.h platform.h td.c td_data.h ttt.c fighter.c cricket.c cricket_roster.h chess.c chess_pieces.h shooter.c jungle.c'.split()
os.makedirs(dst, exist_ok=True); names = set(); kept = 0
for f in FILES:
    s = open(f'{src}/main/{f}').read()
    s, n = re.subn(r'if \(!(\w+)\) \1 = malloc\(', r'if (!\1) game_keep((void **)&\1), \1 = malloc(', s); kept += n
    s, n = re.subn(r'\(\((s_title) = malloc\(|\(!(s_title) && \(s_title = malloc\(', r'(!s_title && (game_keep((void **)&s_title), s_title = malloc(', s); kept += n
    s = s.replace('game_keep((void **)&menu_bg), ', 'game_keep((void **)&menu_bg), menu_region = -1, ')      # draw the map again after a visit elsewhere
    open(f'{dst}/{f}', 'w').write(s)
h = open(f'{src}/main/gfx.h').read() + open(f'{src}/main/platform.h').read()
for m in re.finditer(r'^\s*(?:static inline\s+)?(?:const\s+)?(?:void|bool|int|uint16_t|uint32_t)\s+(\w+)\(', h, re.M): names.add(m[1])
names |= {'g_gs', 'g_gw', 'g_gh', 'g_clip0', 'g_clip1', 'g_scr'}
rev = subprocess.run(['git', '-C', src, 'log', '-1', '--format=%H %ad', '--date=short'], capture_output=True, text=True).stdout.strip()
with open(f'{dst}/names.h', 'w') as o:
    o.write(f'// Made by import_games.py from commit {rev}. Included before every game file.\n#pragma once\n#include <stddef.h>\n#include <stdlib.h>\n#include <string.h>\n#include <stdio.h>\n#include <math.h>\n'
            'void game_keep(void **p);                     // a picture the game never frees: taken back when it ends\nvoid *game_fast(size_t n, unsigned caps);     // fast memory, but only while enough is left for Wi-Fi\n#ifdef ESP_PLATFORM\n#include "esp_heap_caps.h"\n#define heap_caps_malloc(n, c) game_fast(n, c)\n#endif\n')
    for n in sorted(names): o.write(f'#define {n} gm_{n}\n')
print('kept', kept, 'names', len(names), rev)
