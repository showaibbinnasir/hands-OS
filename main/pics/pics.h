// Opens pictures of every common kind. Large ones are made smaller while they are read, so they fit into the board's memory.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
/* f: the whole file, n bytes and a zero after them. sw, sh: the screen; the result is never smaller than it has to be for that.
   Returns w * h * 4 bytes, red green blue alpha (free with BIG_FREE), or NULL. rw, rh: the size of the picture itself */
uint8_t *pics_open(uint8_t *f, size_t n, int sw, int sh, int *w, int *h, int *rw, int *rh);
uint8_t *pics_stb(const uint8_t *f, size_t n, int *w, int *h);         // cover.c: BMP, GIF, TGA, PSD, HDR and more
bool pics_room(size_t n);                                             // is there that much memory, and some left for everything else?
void pics_flat(uint8_t *px, int count);                              // see-through parts get a background that the picture stands out from
