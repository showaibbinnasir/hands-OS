#include "video.h"
#include "../media/media.h"
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#define WIN 65536
#define BLOCK 4096
#define CHUNK_MAX (3u << 20)
#define LE32(p) ((uint32_t)(p)[3] << 24 | (p)[2] << 16 | (p)[1] << 8 | (p)[0])
#define LE16(p) ((p)[0] | (p)[1] << 8)
struct avi_s {
    int fd; uint32_t size, from, have; uint8_t *win;                    // a window onto the file. It always starts at a whole block: the card is several times faster that way
    uint8_t *b; size_t room; uint32_t pos, first, end; int sp, sa; uint32_t frame; avi_info_t i;
    uint32_t *ix, nix; bool looked; uint32_t idx1, idx1n, movi; struct { uint32_t at, n; } sup[64]; int nsup;
};
static size_t rd(avi_t *a, uint32_t at, void *o, size_t n)
{
    size_t got = 0; uint8_t *d = o;
    while (got < n && at < a->size) {
        if (at < a->from || at >= a->from + a->have) {
            uint32_t s = at / BLOCK * BLOCK; if (lseek(a->fd, s, SEEK_SET) < 0) break;
            int k = read(a->fd, a->win, WIN); a->from = s; a->have = k > 0 ? k : 0; if (at >= s + a->have) break;
        }
        size_t k = a->from + a->have - at; if (k > n - got) k = n - got; memcpy(d + got, a->win + (at - a->from), k); got += k; at += k;
    }
    return got;
}
static bool is(const uint8_t *p, const char *s) { return !memcmp(p, s, 4); }
static void header(avi_t *a, uint32_t at, uint32_t end, int depth, int *ns, uint8_t *kind, bool *mj, char *four)
{
    uint8_t h[12], d[56];
    while (at + 8 <= end && rd(a, at, h, 12) == 12) {
        uint32_t l = LE32(h + 4), q = at + 8; if (l > end - q) l = end - q;
        if (is(h, "LIST") && depth < 3) { if (is(h + 8, "strl")) { (*ns)++; *kind = 0; } header(a, q + 4, q + l, depth + 1, ns, kind, mj, four); }
        else if (is(h, "avih") && l >= 40 && rd(a, q, d, 40) == 40) { a->i.us = LE32(d); a->i.frames = LE32(d + 16); a->i.w = LE32(d + 32); a->i.h = LE32(d + 36); }
        else if (is(h, "strh") && l >= 48 && rd(a, q, d, 48) == 48) {
            if (is(d, "vids") && a->sp < 0) { *kind = 1; a->sp = *ns; uint32_t sc = LE32(d + 20), rt = LE32(d + 24), len = LE32(d + 32); if (sc && rt && rt / sc < 1000) a->i.us = (uint64_t)sc * 1000000 / rt; if (len) a->i.frames = len; }
            else if (is(d, "auds") && a->sa < 0) { *kind = 2; a->sa = *ns; } else *kind = 0;
        }
        else if (is(h, "strf") && *kind == 1 && l >= 40 && rd(a, q, d, 40) == 40) { a->i.w = LE32(d + 4); a->i.h = abs((int)LE32(d + 8)); memcpy(four, d + 16, 4); *mj = is(d + 16, "MJPG") || is(d + 16, "mjpg") || is(d + 16, "AVRn") || is(d + 16, "JPEG") || is(d + 16, "jpeg"); }
        else if (is(h, "strf") && *kind == 2 && l >= 16 && rd(a, q, d, 16) == 16) { int f = LE16(d); if (f == 1 || f == 0xFFFE) { a->i.ch = LE16(d + 2); a->i.hz = LE32(d + 4); a->i.bits = LE16(d + 14); } }
        else if (is(h, "indx") && *kind == 1 && l >= 24 && rd(a, q, d, 24) == 24 && d[3] == 0 && LE16(d) == 4) {
            uint32_t n = LE32(d + 4); for (uint32_t k = 0; k < n && k < 64 && 24 + (k + 1) * 16 <= l; k++) { uint8_t e[16]; if (rd(a, q + 24 + k * 16, e, 16) != 16) break; if (!LE32(e + 4) && LE32(e)) { a->sup[a->nsup].at = LE32(e); a->sup[a->nsup++].n = LE32(e + 8); } }
        }
        at = q + l + (l & 1);
    }
}
static void look(avi_t *a);
avi_t *avi_open(const char *path, avi_info_t *o, const char **why)
{
    static const char *no = "This video can't be opened. It may be damaged.", *kind_ = "The board can't play this kind of video. Send it with Share in handsDeveloper: it turns videos into the right kind."; *why = no;
    avi_t *a = BIG_ALLOC(sizeof *a); if (!a) { *why = "There isn't enough memory right now."; return NULL; }
    a->sp = a->sa = -1; a->fd = open(path, O_RDONLY); a->win = BIG_ALLOC(WIN); struct stat st; uint8_t h[12], kind = 0; bool mj = false, fine = false; int ns = -1; char four[4] = { 0 };
    if (a->fd < 0 || !a->win || fstat(a->fd, &st)) goto end;
    if (st.st_size < 0 || st.st_size > 0x7FFFFFFF) { *why = "This file is larger than 2 GB, more than the board can read. Send the film with Share in handsDeveloper: it cuts long ones into parts."; goto end; }
    if (st.st_size < 200) goto end;
    a->size = st.st_size; if (rd(a, 0, h, 12) != 12) goto end;
    if (!is(h, "RIFF") || !is(h + 8, "AVI ")) { *why = kind_; goto end; }
    uint32_t end = LE32(h + 4) + 8; if (end > a->size || end < 12) end = a->size;
    for (uint32_t at = 12; at + 12 <= end && rd(a, at, h, 12) == 12;) {
        uint32_t l = LE32(h + 4), q = at + 8; if (l > a->size - q) l = a->size - q;
        if (is(h, "LIST") && is(h + 8, "hdrl")) header(a, q + 4, q + l, 0, &ns, &kind, &mj, four);
        else if (is(h, "LIST") && is(h + 8, "movi") && !a->first) { a->movi = q; a->first = a->pos = q + 4; }
        else if (is(h, "idx1")) { a->idx1 = q; a->idx1n = l / 16; }
        at = q + l + (l & 1); if (at < q) break;
    }
    a->end = a->size;
    if (a->sp < 0 || !a->first) goto end;
    if (!mj) { *why = kind_; goto end; }
    if (a->i.w < 16 || a->i.h < 16 || a->i.us < 5000 || a->i.us > 2000000) goto end;
    if (a->i.w > 800 || a->i.h > 480) { *why = "This video is larger than the board's screen. Send it with Share in handsDeveloper: it makes videos fit."; goto end; }
    if (a->sa < 0 || a->i.hz < 4000 || a->i.hz > 96000 || a->i.ch < 1 || a->i.ch > 8 || !(a->i.bits == 16 || a->i.bits == 8)) { a->sa = -1; a->i.hz = 0; }
    if (!a->i.frames) { look(a); a->i.frames = a->nix; }                                 // the camera stopped before it wrote the number down
    a->i.ms = (uint64_t)a->i.frames * a->i.us / 1000; fine = true;
end:
    if (!fine) { avi_close(a); return NULL; }
    *o = a->i; return a;
}
void avi_close(avi_t *a) { if (!a) return; if (a->fd >= 0) close(a->fd); if (a->win) BIG_FREE(a->win); if (a->b) BIG_FREE(a->b); if (a->ix) BIG_FREE(a->ix); BIG_FREE(a); }
uint32_t avi_at(avi_t *a) { return a->frame; }
int avi_next(avi_t *a, uint8_t **b, size_t *n)
{
    uint8_t h[12]; int bad = 0;
    while (a->pos + 8 <= a->end && rd(a, a->pos, h, 8) == 8) {
        uint32_t l = LE32(h + 4), q = a->pos + 8; int s = h[0] >= '0' && h[0] <= '9' && h[1] >= '0' && h[1] <= '9' ? (h[0] - '0') * 10 + h[1] - '0' : -1;
        if (is(h, "LIST") || is(h, "RIFF")) { a->pos = q + 4; continue; }                // step inside: long videos come in several parts
        bool known = s >= 0 || is(h, "idx1") || is(h, "JUNK") || (h[0] == 'i' && h[1] == 'x');
        if (!known || l > a->size - q) { if (++bad > 100000) return AVI_END; a->pos += 2; continue; }        // damaged: look for the next piece
        a->pos = q + l + (l & 1);
        if (s < 0 || (s != a->sp && s != a->sa) || h[2] == 'p') continue;
        if (s == a->sp) { if (h[2] != 'd') continue; a->frame++; }
        if (!l && s == a->sp) { *n = 0; *b = NULL; return AVI_PIC; }                     // same picture as before
        if (l > CHUNK_MAX || !l) continue;
        if (l > a->room) { if (a->b) BIG_FREE(a->b); a->room = 0; a->b = BIG_ALLOC(l + 32768); if (!a->b) return AVI_END; a->room = l + 32768; }
        if (rd(a, q, a->b, l) != l) return AVI_END;
        *b = a->b; *n = l; return s == a->sp ? AVI_PIC : AVI_SND;
    }
    return AVI_END;
}
/* where every picture starts */
static void look(avi_t *a)
{
    a->looked = true; uint32_t max = 0; for (int i = 0; i < a->nsup; i++) max += a->sup[i].n / 8; if (!max) max = a->idx1n;
    if (!max || max > 2000000) return;
    a->ix = BIG_ALLOC(max * 4); uint8_t *t = BIG_ALLOC(4096); if (!a->ix || !t) { if (t) BIG_FREE(t); return; }
    if (a->nsup) for (int i = 0; i < a->nsup; i++) {
        uint8_t h[32]; if (rd(a, a->sup[i].at, h, 32) != 32 || h[0] != 'i' || LE16(h + 8) != 2 || LE32(h + 24)) break;
        uint32_t n = LE32(h + 12), base = LE32(h + 20), at = a->sup[i].at + 32;
        for (uint32_t k = 0; k < n; k += 512) { uint32_t m = n - k < 512 ? n - k : 512; if (rd(a, at + k * 8, t, m * 8) != m * 8) break; for (uint32_t j = 0; j < m && a->nix < max; j++) a->ix[a->nix++] = base + LE32(t + j * 8) - 8; }
    }
    else {
        uint32_t base = 0xFFFFFFFF;
        for (uint32_t k = 0; k < a->idx1n; k += 256) {
            uint32_t m = a->idx1n - k < 256 ? a->idx1n - k : 256; if (rd(a, a->idx1 + k * 16, t, m * 16) != m * 16) break;
            for (uint32_t j = 0; j < m; j++) { uint8_t *e = t + j * 16; if (base == 0xFFFFFFFF) base = LE32(e + 8) >= a->first ? 0 : a->movi; if ((e[0] - '0') * 10 + e[1] - '0' == a->sp && e[2] == 'd') a->ix[a->nix++] = base + LE32(e + 8); }
        }
    }
    BIG_FREE(t);
}
bool avi_seek(avi_t *a, uint32_t f)
{
    if (!f) { a->pos = a->first; a->frame = 0; return true; }
    if (!a->looked) look(a);
    if (f < a->nix && a->ix[f] >= a->first && a->ix[f] < a->end) { a->pos = a->ix[f]; a->frame = f; return true; }
    if (a->nix) { if (f >= a->nix && a->nix > 1) return avi_seek(a, a->nix - 1); }
    if (f < a->frame) { a->pos = a->first; a->frame = 0; }                               // no list inside: walk there
    uint8_t h[8]; while (a->frame < f && rd(a, a->pos, h, 8) == 8) {
        uint32_t l = LE32(h + 4); if (is(h, "LIST") || is(h, "RIFF")) { a->pos += 12; continue; }
        if (l > a->size - a->pos - 8) break;
        if ((h[0] - '0') * 10 + h[1] - '0' == a->sp && h[2] == 'd') a->frame++;
        a->pos += 8 + l + (l & 1);
    }
    return true;
}
/* the usual Huffman tables, for pictures that come without any */
static const uint8_t DHT[] = { 0xFF, 0xC4, 0x01, 0xA2,
    0,0,1,5,1,1,1,1,1,1,0,0,0,0,0,0,0,0,1,2,3,4,5,6,7,8,9,10,11,
    1,0,3,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,1,2,3,4,5,6,7,8,9,10,11,
    0x10,0,2,1,3,3,2,4,3,5,5,4,4,0,0,1,0x7D,1,2,3,0,4,0x11,5,0x12,0x21,0x31,0x41,6,0x13,0x51,0x61,7,0x22,0x71,0x14,0x32,0x81,0x91,0xA1,8,0x23,0x42,0xB1,0xC1,0x15,0x52,0xD1,0xF0,0x24,0x33,0x62,0x72,0x82,9,0x0A,0x16,0x17,0x18,0x19,0x1A,0x25,0x26,0x27,0x28,0x29,0x2A,0x34,0x35,0x36,0x37,0x38,0x39,0x3A,0x43,0x44,0x45,0x46,0x47,0x48,0x49,0x4A,0x53,0x54,0x55,0x56,0x57,0x58,0x59,0x5A,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6A,0x73,0x74,0x75,0x76,0x77,0x78,0x79,0x7A,0x83,0x84,0x85,0x86,0x87,0x88,0x89,0x8A,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,0x9A,0xA2,0xA3,0xA4,0xA5,0xA6,0xA7,0xA8,0xA9,0xAA,0xB2,0xB3,0xB4,0xB5,0xB6,0xB7,0xB8,0xB9,0xBA,0xC2,0xC3,0xC4,0xC5,0xC6,0xC7,0xC8,0xC9,0xCA,0xD2,0xD3,0xD4,0xD5,0xD6,0xD7,0xD8,0xD9,0xDA,0xE1,0xE2,0xE3,0xE4,0xE5,0xE6,0xE7,0xE8,0xE9,0xEA,0xF1,0xF2,0xF3,0xF4,0xF5,0xF6,0xF7,0xF8,0xF9,0xFA,
    0x11,0,2,1,2,4,4,3,4,7,5,4,4,0,1,2,0x77,0,1,2,3,0x11,4,5,0x21,0x31,6,0x12,0x41,0x51,7,0x61,0x71,0x13,0x22,0x32,0x81,8,0x14,0x42,0x91,0xA1,0xB1,0xC1,9,0x23,0x33,0x52,0xF0,0x15,0x62,0x72,0xD1,0x0A,0x16,0x24,0x34,0xE1,0x25,0xF1,0x17,0x18,0x19,0x1A,0x26,0x27,0x28,0x29,0x2A,0x35,0x36,0x37,0x38,0x39,0x3A,0x43,0x44,0x45,0x46,0x47,0x48,0x49,0x4A,0x53,0x54,0x55,0x56,0x57,0x58,0x59,0x5A,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6A,0x73,0x74,0x75,0x76,0x77,0x78,0x79,0x7A,0x82,0x83,0x84,0x85,0x86,0x87,0x88,0x89,0x8A,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,0x9A,0xA2,0xA3,0xA4,0xA5,0xA6,0xA7,0xA8,0xA9,0xAA,0xB2,0xB3,0xB4,0xB5,0xB6,0xB7,0xB8,0xB9,0xBA,0xC2,0xC3,0xC4,0xC5,0xC6,0xC7,0xC8,0xC9,0xCA,0xD2,0xD3,0xD4,0xD5,0xD6,0xD7,0xD8,0xD9,0xDA,0xE2,0xE3,0xE4,0xE5,0xE6,0xE7,0xE8,0xE9,0xEA,0xF2,0xF3,0xF4,0xF5,0xF6,0xF7,0xF8,0xF9,0xFA };
const uint8_t *avi_tables(const uint8_t *p, size_t n, uint8_t *room, size_t max, size_t *m)
{
    *m = n; if (n < 4 || p[0] != 0xFF || p[1] != 0xD8 || n + sizeof DHT > max) return p;
    for (size_t i = 2; i + 4 < n && p[i] == 0xFF && p[i + 1] != 0xDA; i += 2 + (p[i + 2] << 8 | p[i + 3])) if (p[i + 1] == 0xC4) return p;
    memcpy(room, p, 2); memcpy(room + 2, DHT, sizeof DHT); memcpy(room + 2 + sizeof DHT, p + 2, n - 2); *m = n + sizeof DHT; return room;
}
