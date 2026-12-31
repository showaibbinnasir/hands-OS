// See store.h. The workers never touch what the screens are looking at: they leave the new version ready, and store_tick swaps it in.
#include "store.h"
#include "../files/files.h"
#include "../media/media.h"
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
uint32_t *pic_argb(const uint8_t *f, int len, int *w, int *h); void pic_free(void *p); bool pic_skin(const uint8_t *f, const uint8_t *end, uint16_t *out, int w, int h);
void plat_work(void (*fn)(void *), void *arg);
#define READY(x) do { __sync_synchronize(); x = true; } while (0)
cat_t *st_cat; int st_ncat, st_state; uint32_t *st_icons; int st_icons_w; inst_t *st_inst; int st_ninst; uint32_t st_rev; IN_BIG job_t_ st_job[JOBS]; uint16_t *st_shot[2]; bool st_scanned;
static cat_t *old_cat; static uint32_t *old_icons; static inst_t *old_inst; static int n_old;
static void dir_of(int v, const char *root, char *o, size_t n) { snprintf(o, n, "%s%s/apps", root, v == VOL_CARD ? "/hands" : ""); }

#define ICONS_MAX (1536 * 1024)
/* ---- the list ---- */
static struct { volatile bool busy, done; bool light, same, full; cat_t *c; int n, state; uint32_t *icons; int w; uint8_t sha[32], tsv[32]; } L; static uint8_t icons_sha[32], list_sha[32]; static uint32_t got_at; static volatile bool stale;
static int hexd(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; }
static bool hex32(const char *s, uint8_t o[32]) { for (int i = 0; i < 32; i++) { int a = hexd(s[i * 2]), b = a < 0 ? -1 : hexd(s[i * 2 + 1]); if (b < 0) return false; o[i] = a << 4 | b; } return true; }
static char *cell(char **p) { char *s = *p, *e = s; if (!s) return ""; while (*e && *e != '\t') e++; if (*e) { *e = 0; *p = e + 1; } else *p = NULL; return s; }
static bool parse(char *b, cat_t **out, int *num, uint8_t sha[32])          // *out: free it, also when it returns false
{
    *out = NULL; *num = 0;
    char *l = b, *e = strchr(b, '\n'); if (!e || strncmp(b, "HSTORE\t", 7)) return false;
    *e = 0; cell(&l); if (atoi(cell(&l)) != 1) return false;
    int want = atoi(cell(&l)); if (!hex32(cell(&l), sha) || want < 1) return false;
    cat_t *list = *out = BIG_ALLOC(CAT_MAX * sizeof *list); int n = 0; if (!list) return false;
    for (l = e + 1; *l && n < CAT_MAX; l = e + 1) {
        e = strchr(l, '\n'); if (!e) return false;             // cut off
        *e = 0; cat_t *c = list + n; char *p = l; app_info_t *i = &c->i;
#define S(f) snprintf(i->f, sizeof i->f, "%s", cell(&p))
        S(id); S(name); S(line); S(ver); i->game = !strcmp(cell(&p), "game"); i->api = atoi(cell(&p)); c->size = strtoul(cell(&p), NULL, 10); bool ok = hex32(cell(&p), c->sha);
        i->c1 = strtoul(cell(&p), NULL, 16); i->c2 = strtoul(cell(&p), NULL, 16); S(maker); c->shots = atoi(cell(&p)); snprintf(c->about, sizeof c->about, "%s", cell(&p));
        if (!ok || !app_id_ok(i->id) || !i->name[0] || c->size < 40 || c->size > APP_BIG || strpbrk(i->ver, "/\\")) return false;
        n++;
    }
    *num = n; return n == want;
}
static void list_job(void *u)
{
    (void)u; uint8_t *b = BIG_ALLOC(ICONS_MAX); size_t n = 0; L.c = NULL; L.n = 0; L.icons = NULL; L.same = false; L.state = ST_FAILED;
    if (!plat_online()) L.state = ST_OFFLINE;
    else if (b && plat_fetch("index.tsv", b, 64 * 1024 - 1, &n, 0, NULL, NULL)) {
        b[n] = 0; sha256(b, n, L.tsv);
        if (parse((char *)b, &L.c, &L.n, L.sha)) {
            L.state = ST_READY; L.same = !memcmp(L.tsv, list_sha, 32);
            if (!L.light && memcmp(L.sha, icons_sha, 32) && plat_fetch("icons.png", b, ICONS_MAX, &n, 0, NULL, NULL)) { uint8_t h[32]; int w, y; sha256(b, n, h); if (!memcmp(h, L.sha, 32) && (L.icons = pic_argb(b, n, &w, &y))) { L.w = w; if (y != 96) { pic_free(L.icons); L.icons = NULL; } } }
        }
    }
    if ((L.state != ST_READY || L.same) && L.c) { BIG_FREE(L.c); L.c = NULL; }
    if (b) BIG_FREE(b);
    READY(L.done);
}
static void look(bool light)
{
    if (L.busy) { L.full |= !light; return; }
    L.busy = true; L.done = false; L.light = light; if (!light) L.full = false; if (!st_ncat) { st_state = ST_LOADING; st_rev++; } plat_net_work(list_job, NULL);
}
void store_refresh(bool now) { if (now || st_state != ST_READY || (st_ncat && !st_icons) || plat_ticks() - got_at > 45000) look(false); }
void store_watch(void) { look(true); }
const cat_t *store_newer(const inst_t *i) { for (int k = 0; k < st_ncat; k++) if (!strcmp(st_cat[k].i.id, i->i.id)) return st_cat[k].i.api <= APP_API && ver_newer(st_cat[k].i.ver, i->i.ver) ? st_cat + k : NULL; return NULL; }

/* ---- what is installed ---- */
static struct { volatile bool busy, done, again; inst_t *a; int n; uint8_t vols; } I; static uint8_t have_vols = 0xFF; static bool shown;
static uint8_t vols(void) { uint8_t r = 0; vol_t v; for (int i = 0; i < NVOL; i++) { plat_vol_get(i, &v); if (v.ready) r |= 1 << i; } return r; }
static uint8_t *part_of(FILE *f, uint32_t at, uint32_t n) { uint8_t *b = n && n < 1024 * 1024 ? BIG_ALLOC(n) : NULL; if (b && (fseek(f, at, SEEK_SET) || fread(b, 1, n, f) != n)) { BIG_FREE(b); b = NULL; } return b; }
static uint32_t *card_of(const uint8_t *jpg, uint32_t n)         // the cover as a small picture with round corners
{
    uint16_t *b = BIG_ALLOC(800 * 480 * 2); uint32_t *o = BIG_ALLOC(CARD_W * CARD_H * 4); bool ok = b && o && pic_skin(jpg, jpg + n, b, 800, 480);
    if (ok) for (int y = 0; y < CARD_H; y++) for (int x = 0; x < CARD_W; x++) {
        int x0 = x * 800 / CARD_W, x1 = (x + 1) * 800 / CARD_W, r = 0, g = 0, l = 0, k = 0, a = 255;
        for (int j = y * 5; j < y * 5 + 5; j++) for (int i = x0; i < x1; i++) { uint16_t c = b[j * 800 + i]; r += c >> 11; g += c >> 5 & 63; l += c & 31; k++; }
        int cx = x < 16 ? 31 - 2 * x : x >= CARD_W - 16 ? 2 * (x - CARD_W + 16) + 1 : 0, cy = y < 16 ? 31 - 2 * y : y >= CARD_H - 16 ? 2 * (y - CARD_H + 16) + 1 : 0, d = cx * cx + cy * cy;       // in half pixels, radius 32
        if (cx && cy && d > 31 * 31) a = d >= 33 * 33 ? 0 : 255 * (33 * 33 - d) / (33 * 33 - 31 * 31);
        o[y * CARD_W + x] = (uint32_t)a << 24 | (r * 255 / 31 / k) << 16 | (g * 255 / 63 / k) << 8 | (l * 255 / 31 / k);
    }
    if (b) BIG_FREE(b);
    if (!ok && o) { BIG_FREE(o); o = NULL; }
    return o;
}
#define HEAD 4096                                  // the list of 60 files takes 1928 bytes, and "info" comes right after it
static void look_into(int v, const char *root)
{
    char d[40]; dir_of(v, root, d, sizeof d); DIR *D = opendir(d); struct dirent *e; uint8_t *h = BIG_ALLOC(HEAD);
    while (D && h && I.n < INST_MAX && (e = readdir(D))) {
        size_t n = strlen(e->d_name); if (n < 5 || n > 24 || strcmp(e->d_name + n - 4, ".hap")) continue;
        inst_t *t = I.a + I.n; memset(t, 0, sizeof *t); snprintf(t->path, sizeof t->path, "%s/%.24s", d, e->d_name); struct stat s; FILE *f = stat(t->path, &s) ? NULL : fopen(t->path, "rb"); if (!f) continue;
        n = fread(h, 1, HEAD, f); t->vol = v; t->size = s.st_size; bool ok = hap_info(h, n, s.st_size, &t->i); uint32_t at, len;
        for (int i = 0; ok && i < I.n; i++) if (!strcmp(I.a[i].i.id, t->i.id)) ok = false;                  // the same app twice: the board's own copy counts
        if (ok) {
            for (int i = 0; i < st_ninst; i++) if (!strcmp(st_inst[i].path, t->path) && !strcmp(st_inst[i].i.ver, t->i.ver) && st_inst[i].size == t->size) { t->icon = st_inst[i].icon; t->card = st_inst[i].card; }      // nothing new: keep its pictures
            if (hap_find(h, n, "cover.jpg", &at, &len)) { t->cover_at = at; t->cover_n = len; }
            uint8_t *b; if (!t->icon && hap_find(h, n, "icon.png", &at, &len) && (b = part_of(f, at, len))) { int w, y; t->icon = pic_argb(b, len, &w, &y); if (t->icon && (w != 96 || y != 96)) { pic_free(t->icon); t->icon = NULL; } BIG_FREE(b); }
            if (!t->card && t->i.game && (b = part_of(f, t->cover_at, t->cover_n))) { t->card = card_of(b, t->cover_n); BIG_FREE(b); }
            I.n++;
        }
        fclose(f);
    }
    if (D) closedir(D);
    if (h) BIG_FREE(h);
}
static void scan_job(void *u)
{
    (void)u; I.n = 0; I.vols = vols(); I.a = BIG_ALLOC(INST_MAX * sizeof *I.a);
    for (int v = 0; v < NVOL && I.a; v++) if (I.vols >> v & 1 && plat_vol_hold(v)) { vol_t o; plat_vol_get(v, &o); look_into(v, o.root); if (!o.measured) plat_vol_measure(v); plat_vol_let(v); }
    READY(I.done);
}
void store_scan(void) { if (I.busy || shown) { I.again = true; return; } I.again = false; I.busy = true; I.done = false; plat_work(scan_job, NULL); }
const inst_t *store_find(const char *id) { for (int i = 0; i < st_ninst; i++) if (!strcmp(st_inst[i].i.id, id)) return st_inst + i; return NULL; }

/* ---- installing ---- */
uint32_t store_need(const cat_t *c, int vol) { uint32_t u = vol == VOL_CARD ? 65536 : 4096; return (c->size + u - 1) / u * u + 2 * u; }
job_t_ *store_job(const char *id) { for (int i = 0; i < JOBS; i++) if (st_job[i].state != J_FREE && !strcmp(st_job[i].c.i.id, id)) return st_job + i; return NULL; }
/* The list on the screen may be older than the store: a newer version has taken the place of the one it names. 1: j has the newer one now, -1: the app is gone, 0: nothing new */
static int renew(job_t_ *j)
{
    uint8_t *b = BIG_ALLOC(64 * 1024), s[32]; size_t n; cat_t *l = NULL; int k = 0, r = 0;
    if (b && plat_fetch("index.tsv", b, 64 * 1024 - 1, &n, 0, NULL, &j->stop)) {
        b[n] = 0;
        if (parse((char *)b, &l, &k, s)) { r = -1; for (int i = 0; i < k; i++) if (!strcmp(l[i].i.id, j->c.i.id)) { r = 0; if (memcmp(l[i].sha, j->c.sha, 32) && l[i].i.api <= APP_API) { j->c = l[i]; r = 1; } } }
    }
    if (l) BIG_FREE(l);
    if (b) BIG_FREE(b);
    if (r) stale = true;
    return r;
}
static void install_job(void *u)
{
    job_t_ *j = u; const cat_t *c = &j->c; uint8_t *b = NULL, h[32]; size_t n = 0; char f[60], d[40], p[80], t[80]; vol_t v; app_info_t i; const char *why = NULL; bool held = false; int fresh = 0;
#define FAIL(s) do { why = s; goto end; } while (0)
    if (j->stop) goto end;
    j->state = J_GET;
get:
    j->pct = 0; b = BIG_ALLOC(c->size); if (!b) FAIL("There isn't enough memory right now. Restart the board and try again.");
    if (!plat_online()) FAIL("There is no internet connection.");
    snprintf(f, sizeof f, "packages/%s-%s.hap", c->i.id, c->i.ver);
    if (!plat_fetch(f, b, c->size, &n, c->size, &j->pct, &j->stop)) {
        if (j->stop) goto end;
        if (!fresh && (fresh = renew(j)) == 1) { BIG_FREE(b); b = NULL; goto get; }
        if (j->stop) goto end;
        if (fresh < 0) FAIL("This app isn't in the store any more.");
        FAIL("The download didn't finish. Check the internet connection and try again.");
    }
    sha256(b, n, h); if (n != c->size || memcmp(h, c->sha, 32) || !hap_info(b, n, n, &i) || strcmp(i.id, c->i.id)) {
        if (!fresh && (fresh = renew(j)) == 1) { BIG_FREE(b); b = NULL; goto get; }
        FAIL("The download arrived damaged. Try again in a few minutes.");
    }
    j->state = J_SAVE;
    if (!plat_vol_hold(j->vol)) FAIL(j->vol == VOL_CARD ? "The memory card was taken out." : "The board's storage can't be used.");
    held = true; plat_vol_measure(j->vol); plat_vol_get(j->vol, &v);
    if (v.measured && v.free < store_need(c, j->vol)) FAIL("There is not enough space.");
    dir_of(j->vol, v.root, d, sizeof d); if (j->vol == VOL_CARD) { snprintf(p, sizeof p, "%s/hands", v.root); mkdir(p, 0775); }
    if (mkdir(d, 0775) && errno != EEXIST) FAIL("The folder for apps couldn't be made.");
    snprintf(p, sizeof p, "%s/%s.hap", d, c->i.id); snprintf(t, sizeof t, "%s/%s.new", d, c->i.id);
    FILE *o = fopen(t, "wb"); bool ok = o; for (size_t k = 0; ok && k < n;) { size_t w = n - k < 16384 ? n - k : 16384; if (fwrite(b + k, 1, w, o) != w) ok = false; k += w; }
    if (o && fclose(o)) ok = false;
    if (ok) { remove(p); ok = !rename(t, p); }              // the old version stays until the new one is complete
    if (!ok) { remove(t); why = errno == ENOSPC ? "There is not enough space." : "It couldn't be saved."; }
    plat_vol_measure(j->vol);
end:
    if (held) plat_vol_let(j->vol);
    if (b) BIG_FREE(b);
    snprintf(j->msg, sizeof j->msg, "%s", why ? why : ""); __sync_synchronize(); j->state = why ? J_FAIL : j->stop && j->state != J_SAVE ? J_FAIL : J_DONE;
}
bool store_install(const cat_t *c, int vol, bool update)
{
    if (store_job(c->i.id)) return false;
    for (int i = 0; i < JOBS; i++) if (st_job[i].state == J_FREE) { job_t_ *j = st_job + i; j->pct = 0; j->stop = false; j->vol = vol; j->update = update; j->c = *c; j->state = J_WAIT; st_rev++; plat_net_work(install_job, j); return true; }
    return false;
}
static struct { char path[72]; uint8_t vol; } gone[4]; static volatile uint8_t gone_n, gone_k;
static void remove_job(void *u) { int k = (intptr_t)u; if (plat_vol_hold(gone[k].vol)) { files_delete(gone[k].path, false); plat_vol_measure(gone[k].vol); plat_vol_let(gone[k].vol); } __sync_synchronize(); gone_k++; }
void store_remove(const inst_t *i) { if ((uint8_t)(gone_n - gone_k) >= 4) return; int k = gone_n % 4; strcpy(gone[k].path, i->path); gone[k].vol = i->vol; gone_n++; plat_work(remove_job, (void *)(intptr_t)k); }

/* ---- pictures of an app ---- */
static struct { volatile bool busy, done; char id[APP_ID]; uint8_t n; uint16_t *p[2]; } H; static char want_id[APP_ID], have_id[APP_ID]; static uint8_t want_n; static volatile bool shots_stop;
static void shots_job(void *u)
{
    (void)u; uint8_t *b = BIG_ALLOC(200 * 1024);
    for (int i = 0; i < H.n && i < 2 && b && !shots_stop; i++) { char f[40]; size_t n; snprintf(f, sizeof f, "shots/%s-%d.jpg", H.id, i + 1); if (!plat_fetch(f, b, 200 * 1024, &n, 0, NULL, &shots_stop)) break; uint16_t *p = BIG_ALLOC(SHOT_W * SHOT_H * 2); if (p && !pic_skin(b, b + n, p, SHOT_W, SHOT_H)) { BIG_FREE(p); p = NULL; } H.p[i] = p; }
    if (b) BIG_FREE(b);
    READY(H.done);
}
void store_want_shots(const cat_t *c)          // call it after the pictures are off the screen
{
    if (!c || strcmp(c->i.id, have_id)) { for (int i = 0; i < 2; i++) if (st_shot[i]) { BIG_FREE(st_shot[i]); st_shot[i] = NULL; } have_id[0] = 0; }
    shots_stop = H.busy && (!c || strcmp(c->i.id, H.id)); snprintf(want_id, sizeof want_id, "%s", c ? c->i.id : ""); want_n = c ? c->shots : 0;
}

/* ---- the screens' side ---- */
void store_free_old(void)
{
    if (!shown) return;
    if (old_cat) BIG_FREE(old_cat);
    if (old_icons) pic_free(old_icons);
    for (int i = 0; i < n_old; i++) { bool a = false, b = false; for (int k = 0; k < st_ninst; k++) { a |= st_inst[k].icon == old_inst[i].icon; b |= st_inst[k].card == old_inst[i].card; } if (!a) pic_free(old_inst[i].icon); if (!b && old_inst[i].card) BIG_FREE(old_inst[i].card); }
    if (old_inst) BIG_FREE(old_inst);
    old_cat = NULL; old_icons = NULL; old_inst = NULL; n_old = 0; shown = false;
}
void store_tick(void)
{
    if (shown) return;                                           // the screens still have to follow the last change
    if (L.busy && L.done) {
        L.busy = false;
        if (L.state == ST_READY) got_at = plat_ticks();
        bool lost = L.c && !L.icons && st_icons && memcmp(L.sha, icons_sha, 32); uint8_t s0 = st_state;       // pictures in another order would sit on the wrong apps
        if (L.icons || lost) { old_icons = st_icons; st_icons = L.icons; st_icons_w = L.icons ? L.w : 0; memcpy(icons_sha, L.sha, 32); if (lost) memset(icons_sha, 0, 32); }
        if (L.c) { old_cat = st_cat; st_cat = L.c; st_ncat = L.n; memcpy(list_sha, L.tsv, 32); }
        if (L.state == ST_READY || !st_ncat) st_state = L.state;
        if (L.c || L.icons || s0 != st_state) { st_rev++; shown = true; }
        if (L.full) look(false);
        if (shown) return;
    }
    if (stale && !L.busy) { stale = false; look(false); }
    if (I.busy && I.done) { I.busy = false; if (I.a) { old_inst = st_inst; n_old = st_ninst; st_inst = I.a; st_ninst = I.n; have_vols = I.vols; } st_scanned = true; st_rev++; shown = true; }
    if (H.busy && H.done) { H.busy = false; for (int i = 0; i < 2; i++) { if (!strcmp(H.id, want_id)) st_shot[i] = H.p[i]; else if (H.p[i]) BIG_FREE(H.p[i]); } if (!strcmp(H.id, want_id)) { strcpy(have_id, H.id); st_rev++; } }
    if (!H.busy && want_n && strcmp(want_id, have_id)) { memset(&H, 0, sizeof H); strcpy(H.id, want_id); H.n = want_n; H.busy = true; shots_stop = false; plat_net_work(shots_job, NULL); }
    static uint8_t seen; if (seen != gone_k) { seen = gone_k; I.again = true; }
    if (!shown && !I.busy && (I.again || (st_scanned && vols() != have_vols))) store_scan();
}
