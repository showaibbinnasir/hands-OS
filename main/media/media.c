#include "media.h"
#include <ctype.h>
#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#include "minimp3.h"
#pragma GCC diagnostic pop

static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static uint32_t syn(const uint8_t *p) { return (uint32_t)(p[0] & 127) << 21 | (p[1] & 127) << 14 | (p[2] & 127) << 7 | (p[3] & 127); }

/* ---------------------------------------------------------------- text --
   The display font has Latin letters. Anything else is left out, so a title in two scripts keeps its readable half. */
static int put(char *o, int n, int max, uint32_t c)
{
    static const char EXT[] = "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiIiJjKkkLlLlLlLlLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
    if (c >= 0x100 && c < 0x180) c = EXT[c - 0x100];
    if (c == '_' || c == '\t' || c == 0xA0) c = ' ';
    bool ok = (c >= 0x20 && c < 0x7F) || (c >= 0xA1 && c < 0x100) || c == 0x2013 || c == 0x2014 || c == 0x2018 || c == 0x2019 || c == 0x201C || c == 0x201D || c == 0x2026;
    if (!ok) return n;
    if (c == ' ' && (!n || o[n - 1] == ' ')) return n;
    int k = c < 0x80 ? 1 : c < 0x800 ? 2 : 3;
    if (n + k >= max) return n;
    if (k == 1) o[n] = c;
    else if (k == 2) { o[n] = 0xC0 | c >> 6; o[n + 1] = 0x80 | (c & 63); }
    else { o[n] = 0xE0 | c >> 12; o[n + 1] = 0x80 | (c >> 6 & 63); o[n + 2] = 0x80 | (c & 63); }
    return n + k;
}
static void from_utf8(const uint8_t *s, int len, char *o, int max)
{
    int n = 0;
    for (int i = 0; i < len && s[i];) {
        uint32_t c = s[i]; int k = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 0;
        if (!k || i + k > len) { i++; continue; }
        if (k > 1) { c &= 0xFF >> (k + 1); for (int j = 1; j < k; j++) c = c << 6 | (s[i + j] & 63); }
        i += k; n = put(o, n, max, c);
    }
    o[n] = 0;
}
static void from_tag(const uint8_t *s, int len, char *o, int max)       // first byte says how the text is written
{
    if (len < 1) { o[0] = 0; return; }
    int e = *s++; len--;
    if (e == 3) { from_utf8(s, len, o, max); return; }
    int n = 0;
    if (e == 0) for (int i = 0; i < len && s[i]; i++) n = put(o, n, max, s[i]);
    else {
        bool be = e == 2;
        for (int i = 0; i + 1 < len; i += 2) {
            uint32_t c = be ? s[i] << 8 | s[i + 1] : s[i + 1] << 8 | s[i];
            if (c == 0xFFFE) { be = !be; continue; }
            if (c == 0xFEFF) continue;
            if (!c) break;
            n = put(o, n, max, c);
        }
    }
    o[n] = 0;
}
static bool readable(const char *s) { int n = 0; for (; *s; s++) if (isalnum((uint8_t)*s) || (uint8_t)*s >= 0xC3) n++; return n >= 1; }
static void trim(char *s)
{
    char *p = s;
    while (*p && strchr(" -|.,_", *p)) p++;
    memmove(s, p, strlen(p) + 1);
    int n = strlen(s);
    while (n && strchr(" -|,_", s[n - 1])) s[--n] = 0;
}
static void part(const char *full, char *title, int max)       // "Name | Film | Singer": keep the first part that can be read
{
    char b[200]; snprintf(b, sizeof b, "%s", full);
    char *sv = NULL;
    for (char *p = strtok_r(b, "|", &sv); p; p = strtok_r(NULL, "|", &sv)) { trim(p); if (readable(p)) { snprintf(title, max, "%.*s", max - 1, p); return; } }
    title[0] = 0;
}

/* ---------------------------------------------------------------- tags -- */
static bool probe(const char *path, track_t *t)
{
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    uint8_t *b = malloc(4096);
    char full[200] = "", art[56] = "";
    bool ok = false;
    if (!b) { fclose(f); return false; }
    fseek(f, 0, SEEK_END); uint32_t size = ftell(f); fseek(f, 0, SEEK_SET);
    t->audio_end = size;
    if (fread(b, 1, 10, f) == 10 && !memcmp(b, "ID3", 3)) {
        int v = b[3], hl = v == 2 ? 6 : 10;
        uint32_t end = 10 + syn(b + 6), p = 10;
        if (b[5] & 0x40 && v > 2) { if (fread(b, 1, 4, f) != 4) b[0] = b[1] = b[2] = b[3] = 0; p += v == 4 ? syn(b) : be32(b) + 4; }
        t->audio_off = end;
        while (p + hl < end) {
            fseek(f, p, SEEK_SET);
            if (fread(b, 1, hl, f) != (size_t)hl || !b[0]) break;
            uint32_t n = v == 2 ? (uint32_t)b[3] << 16 | b[4] << 8 | b[5] : v == 4 ? syn(b + 4) : be32(b + 4);
            if (!n || p + hl + n > end) break;
            bool ti = !memcmp(b, v == 2 ? "TT2" : "TIT2", hl == 6 ? 3 : 4), ar = !memcmp(b, v == 2 ? "TP1" : "TPE1", hl == 6 ? 3 : 4), pic = !memcmp(b, v == 2 ? "PIC" : "APIC", hl == 6 ? 3 : 4);
            if (ti || ar || (pic && !t->cover_len)) {
                int k = fread(b, 1, n < 1024 ? n : 1024, f);
                if (ti) from_tag(b, k, full, sizeof full);
                if (ar) from_tag(b, k, art, sizeof art);
                if (pic) for (int i = 1; i + 8 < k; i++) if ((b[i] == 0xFF && b[i + 1] == 0xD8 && b[i + 2] == 0xFF) || !memcmp(b + i, "\x89PNG\r\n", 6)) { t->cover_off = p + hl + i; t->cover_len = n - i; break; }
            }
            p += hl + n;
        }
    }
    if (size > 128) {
        fseek(f, size - 128, SEEK_SET);
        if (fread(b, 1, 128, f) == 128 && !memcmp(b, "TAG", 3)) {
            t->audio_end = size - 128;
            uint8_t s[32] = {0};
            if (!full[0]) { memcpy(s + 1, b + 3, 30); from_tag(s, 31, full, sizeof full); }
            if (!art[0]) { memcpy(s + 1, b + 33, 30); from_tag(s, 31, art, sizeof art); }
        }
    }
    // length: from the encoder's own frame count if it left one, otherwise from the bit rate
    fseek(f, t->audio_off, SEEK_SET);
    int n = fread(b, 1, 4096, f);
    mp3dec_t *d = malloc(sizeof *d);
    mp3dec_frame_info_t in = {0};
    if (d) {
        mp3dec_init(d);
        int smp = mp3dec_decode_frame(d, b, n, NULL, &in);
        if (smp > 0 && in.hz && in.bitrate_kbps) {
            ok = true;
            const uint8_t *h = b + in.frame_offset;
            bool v1 = in.hz >= 32000; int x = 4 + (v1 ? (in.channels == 1 ? 17 : 32) : (in.channels == 1 ? 9 : 17));
            if (in.frame_offset + x + 12 < n && (!memcmp(h + x, "Xing", 4) || !memcmp(h + x, "Info", 4)) && (h[x + 7] & 1)) t->ms = (uint64_t)be32(h + x + 8) * smp * 1000 / in.hz;
            else t->ms = (uint64_t)(t->audio_end - t->audio_off) * 8 / in.bitrate_kbps;
        }
        free(d);
    }
    free(b); fclose(f);
    if (!ok) return false;
    snprintf(t->path, sizeof t->path, "%s", path);
    part(full, t->title, sizeof t->title);
    trim(art); if (readable(art)) snprintf(t->artist, sizeof t->artist, "%s", art);
    if (!t->title[0]) {                 // no usable tag: "Artist - Title.mp3"
        const char *q = strrchr(path, '/'); q = q ? q + 1 : path;
        from_utf8((const uint8_t *)q, strlen(q) - 4, full, sizeof full);
        char *dash = strstr(full, " - ");
        if (dash && !t->artist[0]) { *dash = 0; trim(full); if (readable(full)) snprintf(t->artist, sizeof t->artist, "%.*s", (int)sizeof t->artist - 1, full); part(dash + 3, t->title, sizeof t->title); }
        else part(full, t->title, sizeof t->title);
    }
    if (!t->title[0]) strcpy(t->title, "Untitled song");
    if (!t->artist[0]) strcpy(t->artist, "Unknown artist");
    return true;
}
static int walk(char *dir, uint8_t card, track_t *o, int n, int max, int depth)
{
    DIR *d = opendir(dir);
    if (!d) return n;
    int len = strlen(dir);
    struct dirent *e;
    while (n < max && (e = readdir(d))) {
        if (e->d_name[0] == '.' || !strcmp(e->d_name, "System Volume Information")) continue;
        if (len + 1 + strlen(e->d_name) >= 191) continue;
        snprintf(dir + len, 192 - len, "/%s", e->d_name);
        struct stat s;
        int k = strlen(e->d_name);
        if (e->d_type == DT_DIR || (e->d_type == DT_UNKNOWN && !stat(dir, &s) && S_ISDIR(s.st_mode))) { if (depth < 6) n = walk(dir, card, o, n, max, depth + 1); }
        else if (k > 4 && !strcasecmp(e->d_name + k - 4, ".mp3")) { memset(&o[n], 0, sizeof *o); o[n].card = card; if (probe(dir, &o[n])) n++; }
        dir[len] = 0;
    }
    closedir(d);
    return n;
}
int media_scan(const char *dir, uint8_t card, track_t *out, int max) { char p[192]; snprintf(p, sizeof p, "%s", dir); return walk(p, card, out, 0, max, 0); }
static int cmp(const void *a, const void *b) { int r = strcasecmp(((const track_t *)a)->title, ((const track_t *)b)->title); return r ? r : strcmp(((const track_t *)a)->path, ((const track_t *)b)->path); }
void media_sort(track_t *t, int n) { qsort(t, n, sizeof *t, cmp); }

/* ------------------------------------------------------------- decoding -- */
#define INB 16384
struct mp3_s { FILE *f; uint8_t *in; int len, pos; uint32_t left; bool eof; mp3dec_t d; mp3d_sample_t pcm[MINIMP3_MAX_SAMPLES_PER_FRAME]; };
mp3_t *mp3_open(const track_t *t, uint32_t start)
{
    if (!mp3_scr) mp3_scr = BIG_ALLOC(sizeof *mp3_scr);
    mp3_t *m = BIG_ALLOC(sizeof *m);
    if (!m || !mp3_scr || !(m->in = BIG_ALLOC(INB)) || !(m->f = fopen(t->path, "rb"))) { mp3_close(m); return NULL; }
    setvbuf(m->f, NULL, _IONBF, 0);
    uint32_t n = t->audio_end - t->audio_off, at = 0;
    if (start && t->ms) {
        at = (uint64_t)n * start / t->ms;
        uint8_t h[256];                 // variable bit rate files carry a small table for this
        fseek(m->f, t->audio_off, SEEK_SET);
        if (fread(h, 1, sizeof h, m->f) == sizeof h)
            for (int i = 0; i < 48; i++) if (!memcmp(h + i, "Xing", 4) && (h[i + 7] & 7) == 7) {
                float p = 100.f * start / t->ms; int k = p > 98 ? 98 : (int)p; const uint8_t *c = h + i + 16;
                at = (uint32_t)((c[k] + (c[k + 1] - c[k]) * (p - k)) / 256.f * n);
                break;
            }
    }
    fseek(m->f, t->audio_off + at, SEEK_SET);
    m->left = n - at;
    mp3dec_init(&m->d);
    return m;
}
int mp3_read(mp3_t *m, int16_t *o, int *hz)
{
    for (;;) {
        if (!m->eof && m->len - m->pos < 4096) {
            memmove(m->in, m->in + m->pos, m->len - m->pos); m->len -= m->pos; m->pos = 0;
            uint32_t want = INB - m->len; if (want > m->left) want = m->left;
            int k = want ? fread(m->in + m->len, 1, want, m->f) : 0;
            if (k <= 0) m->eof = true; else { m->len += k; m->left -= k; }
        }
        if (m->len <= m->pos) return 0;
        mp3dec_frame_info_t in;
        int n = mp3dec_decode_frame(&m->d, m->in + m->pos, m->len - m->pos, m->pcm, &in);
        if (!in.frame_bytes) { if (m->eof) return 0; m->pos = m->len; continue; }
        m->pos += in.frame_bytes;
        if (!n) continue;
        if (in.channels == 2) for (int i = 0; i < n; i++) o[i] = (m->pcm[2 * i] + m->pcm[2 * i + 1]) / 2;
        else memcpy(o, m->pcm, n * 2);
        *hz = in.hz;
        return n;
    }
}
void mp3_close(mp3_t *m) { if (!m) return; if (m->f) fclose(m->f); if (m->in) BIG_FREE(m->in); BIG_FREE(m); }

/* ------------------------------------------------------------- spectrum -- */
#define FN 512
void media_bands(const int16_t *pcm, int hz, uint8_t out[BANDS])
{
    static float *re, *im, *win, *cs, *sn;
    if (!re) {
        if (!(re = BIG_ALLOC(FN * 4 * sizeof(float)))) return;
        im = re + FN; win = im + FN; cs = win + FN; sn = cs + FN / 2;
        for (int i = 0; i < FN; i++) win[i] = .5f - .5f * cosf(6.2831853f * i / FN);
        for (int i = 0; i < FN / 2; i++) { cs[i] = cosf(6.2831853f * i / FN); sn[i] = -sinf(6.2831853f * i / FN); }
    }
    for (int i = 0, j = 0; i < FN; i++) {
        re[j] = pcm[i] * win[i] / 32768.f; im[j] = 0;
        int b = FN >> 1; while (j & b) { j ^= b; b >>= 1; } j |= b;
    }
    for (int s = 1; s < FN; s <<= 1)
        for (int k = 0, st = FN / 2 / s; k < s; k++)
            for (int i = k; i < FN; i += s * 2) {
                float c = cs[k * st], w = sn[k * st], x = re[i + s] * c - im[i + s] * w, y = re[i + s] * w + im[i + s] * c;
                re[i + s] = re[i] - x; im[i + s] = im[i] - y; re[i] += x; im[i] += y;
            }
    float lo = 50;
    for (int b = 0; b < BANDS; b++) {
        float hi = 50 * powf(240.f, (b + 1.f) / BANDS);
        int a = lo * FN / hz, z = hi * FN / hz; if (a < 1) a = 1; if (z <= a) z = a + 1; if (z > FN / 2) z = FN / 2;
        float e = 0;
        for (int i = a; i < z; i++) { float p = re[i] * re[i] + im[i] * im[i]; if (p > e) e = p; }
        float db = 10 * log10f(e + 1e-9f) + b * .55f;      // treble carries less energy
        float v = (db - 3) * 255 / 40;
        out[b] = v < 0 ? 0 : v > 255 ? 255 : v;
        lo = hi;
    }
}
