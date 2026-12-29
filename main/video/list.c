#include "video.h"
#include "../files/files.h"
#include "../media/media.h"
#include "../pics/pics.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
bool pic_small(const uint8_t *f, size_t n, uint16_t *out, int w, int h);         // media/cover.c
#define THUMBS 48
vid_t *vids; volatile int vid_n; volatile uint32_t vid_rev; volatile bool vid_busy; static volatile bool halt; static vid_t *A, *B;
static int add(const char *dir, int vol, vid_t *o, int n, int deep)
{
    DIR *d = opendir(dir); if (!d) return n;
    struct dirent *e; char *p = malloc(256);
    while (p && !halt && n < VID_MAX && (e = readdir(d))) {
        if (e->d_name[0] == '.' || !strcasecmp(e->d_name, "System Volume Information") || !strcasecmp(e->d_name, "hands")) continue;
        if ((size_t)snprintf(p, 200, "%s/%s", dir, e->d_name) >= 200) continue;
        struct stat s; if (stat(p, &s)) continue;
        if (S_ISDIR(s.st_mode)) { if (deep < 4) n = add(p, vol, o, n, deep + 1); continue; }
        if (files_kind(e->d_name) != K_VIDEO) continue;
        vid_t *v = &o[n++]; memset(v, 0, sizeof *v); strcpy(v->path, p); snprintf(v->name, sizeof v->name, "%s", e->d_name); char *x = strrchr(v->name, '.'); if (x && x != v->name) *x = 0;
        for (int k = strlen(v->name); k > 0 && (v->name[k - 1] & 0xC0) == 0x80 && k == sizeof v->name - 1;) v->name[--k] = 0;          // never half a letter at the end
        v->size = s.st_size; v->when = s.st_mtime; v->vol = vol;
    }
    free(p); closedir(d); return n;
}
static int by_name(const void *a, const void *b) { const vid_t *x = a, *y = b; return x->ok != y->ok ? y->ok - x->ok : strcasecmp(x->name, y->name); }
int vid_find(const char *p) { for (int i = 0; i < vid_n; i++) if (!strcasecmp(vids[i].path, p)) return i; return -1; }
void vid_look_stop(void) { halt = true; }
void vid_look(void)
{
    halt = false; vid_busy = true; if (!A) A = BIG_ALLOC(VID_MAX * sizeof *A);
    if (!B) B = BIG_ALLOC(VID_MAX * sizeof *B);
    if (!A || !B) { vid_busy = false; return; }
    vid_t *o = vids == A ? B : A; int n = 0; vol_t v; for (int i = 0; i < VID_MAX; i++) o[i].thumb = NULL;
    for (int k = NVOL - 1; k >= 0; k--) { plat_vol_get(k, &v); if (v.ready && plat_vol_hold(k)) { n = add(v.root, k, o, n, 0); plat_vol_let(k); } }
    for (int i = 0; i < n && !halt; i++) {
        int j = vid_find(o[i].path); if (j >= 0 && vids[j].size == o[i].size && vids[j].when == o[i].when) { o[i] = vids[j]; continue; }       // known already, with its small picture
        if (!plat_vol_hold(o[i].vol)) continue;
        avi_info_t a; const char *why; avi_t *f = avi_open(o[i].path, &a, &why); if (f) { o[i].ok = true; o[i].ms = a.ms; o[i].w = a.w; o[i].h = a.h; avi_close(f); }
        plat_vol_let(o[i].vol);
    }
    if (halt) { vid_busy = false; return; }
    qsort(o, n, sizeof *o, by_name); vid_t *old = vids; int on = vid_n; vid_n = 0; vids = o; __sync_synchronize(); vid_n = n; vid_rev++;
    static uint16_t *junk[VID_MAX]; static int nj; while (nj) BIG_FREE(junk[--nj]);                       // small pictures nobody has needed since the last look
    if (old) for (int i = 0; i < on; i++) if (old[i].thumb) { bool used = false; for (int k = 0; k < n; k++) used |= o[k].thumb == old[i].thumb; if (!used) junk[nj++] = old[i].thumb; }
    uint8_t *room = NULL;
    for (int i = 0; i < n && i < THUMBS && !halt; i++) {
        if (!o[i].ok || o[i].thumb || !pics_room(1u << 20) || !plat_vol_hold(o[i].vol)) continue;
        avi_info_t a; const char *why; avi_t *f = avi_open(o[i].path, &a, &why);
        if (f) {
            uint32_t at = a.frames / 10; if ((uint64_t)at * a.us > 20000000) at = 20000000 / a.us;       // not the very first one: that is often black
            uint8_t *b; size_t m; int k; avi_seek(f, at); while ((k = avi_next(f, &b, &m)) != AVI_END && (k != AVI_PIC || !m)) ;
            if (k == AVI_PIC) {
                if (!room) room = BIG_ALLOC(300000);
                uint16_t *t = BIG_ALLOC(VT_W * VT_H * 2); const uint8_t *p = room ? avi_tables(b, m, room, 300000, &m) : b;
                if (t && pic_small(p, m, t, VT_W, VT_H)) { __sync_synchronize(); o[i].thumb = t; } else if (t) BIG_FREE(t);
            }
            avi_close(f);
        }
        plat_vol_let(o[i].vol);
    }
    if (room) BIG_FREE(room);
    vid_busy = false;
}
