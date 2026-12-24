#!/bin/sh
# Builds ./gsim, which plays the games on a Linux PC. Example: ./gsim 5 script.txt (see the top of gsim.c)
cd "$(dirname "$0")" && mkdir -p out
(cd ../../main/art && ld -r -b binary -o ../../tools/games/out/art.o g_*.jpg)
gcc -O1 -g -w -fsanitize=address,undefined -fno-sanitize=shift -Istub -include ../../main/games/names.h gsim.c ../../main/games/*.c out/art.o -lm -o gsim
