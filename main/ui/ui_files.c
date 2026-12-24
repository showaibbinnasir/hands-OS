// Files: the storage overview, the folder browser and the picture and text viewers. Everything slow happens in a worker, never while drawing.
#include "ui.h"
#include "src/misc/cache/instance/lv_image_cache.h"
#include "../games.h"
#include "../music.h"
#include "../files/files.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#define CW 720
#define PATH_MAX_ 420
#define DEEP 12

static const struct { const char *icon, *word; uint32_t a, b; } KIND[] = {
    [K_FOLDER] = { IC_FOLDER, "Folder", 0xFFC247, 0xD9822B }, [K_SONG] = { IC_MUSIC_NOTE, "Song", 0xF0508E, 0x7A2BC4 }, [K_PICTURE] = { IC_IMAGE, "Picture", 0x2FCFB0, 0x0D6E7A },
    [K_TEXT] = { IC_FILE_TEXT, "Text", 0x4F8DFF, 0x2A4BC0 }, [K_VIDEO] = { IC_FILM_STRIP, "Video", 0xB06BFF, 0x5B2FB8 }, [K_ARCHIVE] = { IC_FILE_ZIP, "Archive", 0xF2675A, 0x8E2560 }, [K_OTHER] = { IC_FILE, "File", 0x8A97B1, 0x525E78 } };

/* ================================================================== words */
static void size_word(char *b, size_t n, uint64_t v)
{
    if (v < 1024) snprintf(b, n, "%d B", (int)v);
    else if (v < 1000ull << 10) snprintf(b, n, "%d KB", (int)((v + 512) >> 10));
    else if (v < 1000ull << 20) { float m = v / 1048576.f; snprintf(b, n, m < 10 ? "%.1f MB" : "%.0f MB", m); }
    else { float g = v / 1073741824.f; snprintf(b, n, g < 100 ? "%.1f GB" : "%.0f GB", g); }
}
static bool when_word(char *b, size_t n, uint32_t t, bool clock)
{
    static const char *const M[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    time_t x = t; struct tm v; b[0] = 0;
    if (!t || !localtime_r(&x, &v)) return false;
    int k = snprintf(b, n, "%d %s %d", v.tm_mday, M[v.tm_mon], v.tm_year + 1900);
    if (clock) snprintf(b + k, n - k, ", %d:%02d", cfg.h24 ? v.tm_hour : (v.tm_hour + 11) % 12 + 1, v.tm_min);
    if (clock && !cfg.h24) strncat(b, v.tm_hour < 12 ? " am" : " pm", n - strlen(b) - 1);
    return true;
}
static bool show_name(char *o, size_t n, const char *s)       // letters the fonts don't have become a single ?; false when that happened
{
    size_t k = 0; bool gap = false, all = true;
    while (*s && k + 4 < n) {
        uint8_t c = *s; int l = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2; uint32_t u = c;
        for (int i = 1; i < l; i++) if (!s[i]) l = i;
        if (l == 2) u = (c & 31) << 6 | (s[1] & 63); else if (l == 3) u = (c & 15) << 12 | (s[1] & 63) << 6 | (s[2] & 63); else if (l > 3) u = 0x10000;
        if ((u >= 32 && u < 127) || (u >= 0xA0 && u < 0x100) || u == 0x2013 || u == 0x2014 || u == 0x2018 || u == 0x2019 || u == 0x201C || u == 0x201D || u == 0x2022 || u == 0x2026) { memcpy(o + k, s, l); k += l; gap = false; }
        else { if (!gap) o[k++] = '?'; gap = true; all = false; }
        s += l;
    }
    o[k] = 0; return all;
}
static void one_line(lv_obj_t *l, int w, const lv_font_t *f) { lv_obj_set_width(l, w); lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_height(l, lv_font_get_line_height(f)); }
static lv_obj_t *icon_tile(lv_obj_t *p, int kind, int s, const lv_font_t *f)
{
    lv_obj_t *q = box(p, 0, 0, s, s); bg(q, KIND[kind].a, s * 27 / 100);
    lv_obj_set_style_bg_grad_color(q, COL(KIND[kind].b), 0); lv_obj_set_style_bg_grad_dir(q, LV_GRAD_DIR_VER, 0);
    lv_obj_t *i = txt(q, KIND[kind].icon, f, 0xFFFFFF); lv_obj_center(i);
    return q;
}

/* ================================================================= worker */
enum { DO_LIST, DO_MEASURE, DO_PICTURE, DO_TEXT, DO_RENAME, DO_DELETE, DO_MKDIR };
typedef struct work { struct work *next; void (*then)(struct work *); uint8_t op, vol, kind; int gen, tag; volatile bool done; bool ok, cut, gone; int err, n, total, w, h; file_t *f; void *p; char a[PATH_MAX_ + 90], b[PATH_MAX_ + 90]; } work_t;
static work_t *pending;
static void run(void *u)
{
    work_t *w = u;
    if (!plat_vol_hold(w->vol)) w->gone = true;
    else {
        errno = 0;
        switch (w->op) {
        case DO_LIST: w->n = files_list(w->a, &w->f, &w->total); w->ok = w->n >= 0; break;
        case DO_MEASURE: plat_vol_measure(w->vol); w->ok = true; break;
        case DO_PICTURE: w->p = BIG_ALLOC(SW * SH * 2); w->ok = w->p && pic_file(w->a, w->p, &w->w, &w->h); break;
        case DO_TEXT: w->p = files_text(w->a, &w->cut); w->ok = w->p != NULL; break;
        case DO_RENAME: w->ok = files_rename(w->a, w->b); break;
        case DO_DELETE: w->ok = files_delete(w->a, w->kind == K_FOLDER); break;
        case DO_MKDIR: w->ok = files_mkdir(w->a); break;
        }
        w->err = errno;
        if (w->op >= DO_RENAME && w->ok) { plat_vol_measure(w->vol); if (w->op != DO_MKDIR && (w->kind == K_FOLDER || w->kind == K_SONG)) plat_vol_changed(); }
        plat_vol_let(w->vol);
    }
    __sync_synchronize(); w->done = true;
}
static work_t *ask(int op, int vol, void (*then)(work_t *))
{
    work_t *w = calloc(1, sizeof *w); if (!w) return NULL;
    w->op = op; w->vol = vol; w->then = then; w->next = pending; pending = w;
    return w;
}
static void collect(void)
{
    for (work_t **p = &pending; *p;) {
        work_t *w = *p;
        if (!w->done) { p = &w->next; continue; }
        *p = w->next;
        w->then(w);
        files_free(w->f); files_free(w->p); free(w);          // then() takes what it wants to keep and clears it here
        p = &pending;
    }
}

/* =============================================================== overview */
static bool asked[NVOL], reading[NVOL];
static void measured(work_t *w) { reading[w->vol] = false; }
static void measure(void)
{
    for (int i = 0; i < NVOL; i++) {
        vol_t v; plat_vol_get(i, &v);
        if (!v.ready) asked[i] = false;
        else if (!v.measured && !asked[i] && !reading[i]) { work_t *w = ask(DO_MEASURE, i, measured); if (w) { asked[i] = reading[i] = true; plat_work(run, w); } }
    }
}
static uint32_t looks(void) { uint32_t h = 7; for (int i = 0; i < NVOL; i++) { vol_t v; plat_vol_get(i, &v); h = h * 31 + (v.ready | v.measured << 1 | v.problem << 2) + (uint32_t)(v.free >> 10) * 8; } return h; }
static uint32_t seen;
static void folder_open(int vol);
static void vol_cb(lv_event_t *e) { folder_open((intptr_t)lv_event_get_user_data(e)); }
static void a_w(void *o, int32_t v) { lv_obj_set_width(o, v); }
static bool fresh = true;                       // the page was just opened: bars fill up
static void b_files(lv_obj_t *b)
{
    seen = looks();
    lv_obj_t *r = box(b, 0, 0, CW, 236);
    const lv_font_t *fb = fnt(F_BODY, false), *fc = fnt(F_CAP, false), *fh = fnt(F_HEAD, true);
    for (int i = 0; i < NVOL; i++) {
        vol_t v; plat_vol_get(i, &v); char s[64], t[24];
        lv_obj_t *c = box(r, i * 368, 0, 352, 236);
        bg(c, T.row, 24); lv_obj_set_style_bg_color(c, COL(T.row_press), LV_STATE_PRESSED);
        lv_obj_t *q = box(c, 22, 22, 60, 60); uint32_t ca = i ? 0x2FCFB0 : 0x5C8DFF, cb = i ? 0x0D6E7A : 0x2A3FB8; if (!v.ready) ca = cb = T.night ? 0x3A435A : 0xB4BDCD;
        bg(q, ca, 17); lv_obj_set_style_bg_grad_color(q, COL(cb), 0); lv_obj_set_style_bg_grad_dir(q, LV_GRAD_DIR_VER, 0);
        lv_obj_t *ic = txt(q, i ? IC_SIM_CARD : IC_HARD_DRIVES, &ic32, 0xFFFFFF); lv_obj_center(ic);
        lv_obj_t *l = txt(c, v.name, fnt(F_SUB, true), v.ready ? T.text : T.text2); lv_obj_align(l, LV_ALIGN_TOP_LEFT, 98, 52 - lv_font_get_line_height(fnt(F_SUB, true)) / 2);
        if (!v.ready) {
            l = txt(c, v.problem ? "This card can't be read. Cards need to be formatted as FAT32." : i ? "No card in the slot. Put in a FAT32 card and it shows up here by itself." : "Nothing has been stored here yet.", fb, v.problem ? T.danger : T.text2);
            lv_obj_set_width(l, 308); lv_obj_set_pos(l, 22, 106); continue;
        }
        l = txt(c, IC_CARET_RIGHT, &ic24, T.text2); lv_obj_align(l, LV_ALIGN_TOP_RIGHT, -20, 40);
        int y = 100;
        if (v.measured && v.total) {
            size_word(t, sizeof t, v.free); snprintf(s, sizeof s, "%s", t);
            l = txt(c, s, fh, T.text); lv_obj_set_pos(l, 22, y); lv_obj_t *f = txt(c, "free", fb, T.text2); lv_obj_align_to(f, l, LV_ALIGN_OUT_RIGHT_BOTTOM, 8, -3);
            uint64_t used = v.total - v.free; int w = LV_MAX(10, (int)(308 * used / v.total));
            lv_obj_t *g = box(c, 22, 166, 308, 10); bg(g, T.line, 5);
            lv_obj_t *k = box(g, 0, 0, w, 10); bg(k, ca, 5); if (used * 10 > v.total * 9) bg(k, T.danger, 5);
            if (fresh) anim(k, a_w, 10, w, 900, 160 + i * 90, NULL);
            size_word(s, sizeof s, used); size_word(t, sizeof t, v.total); strcat(s, " of "); strcat(s, t); strcat(s, " used");
            l = txt(c, s, fc, T.text2); lv_obj_set_pos(l, 22, 190);
        } else { l = txt(c, reading[i] || !asked[i] ? "Checking the space" : "Ready", fb, T.text2); lv_obj_set_pos(l, 22, y + 6); }
        tap(c, vol_cb, (void *)(intptr_t)i);
    }
    lv_obj_t *l = txt(b, "Board storage is filled from a computer over USB, so here you can open those files but not change them. On a memory card you can also rename, delete and make folders.", fc, T.text2);
    lv_obj_set_width(l, CW - 40); lv_obj_set_style_pad_top(l, 8, 0);
    fresh = false;
}
static void t_files(void) { measure(); if (looks() != seen) { page_swap(0, false); } }
static void c_files(void) { fresh = true; }
void files_home(char *b, size_t n)
{
    vol_t v; plat_vol_get(VOL_CARD, &v); char s[24];
    if (v.ready) { measure(); if (v.measured) { size_word(s, sizeof s, v.free); snprintf(b, n, "Memory card, %s free", s); } else snprintf(b, n, "Memory card is in"); }
    else snprintf(b, n, v.problem ? "This memory card isn't FAT32" : "Board storage, no memory card");
}

/* ================================================================= folder */
static struct { int vol, depth, gen, n, total; char path[PATH_MAX_]; file_t *f; bool loaded, bad, wait, redraw, anim; int y[DEEP + 1], to_y; } L;       // path: below the root, "" at the top
static lv_obj_t *rows, *sheet; static int built;
static void full(char *o, size_t n, const char *rel, const char *name) { vol_t v; plat_vol_get(L.vol, &v); snprintf(o, n, "%s%s%s%s%s", v.root, *rel ? "/" : "", rel, name ? "/" : "", name ? name : ""); }
static char want_path[PATH_MAX_]; static int want_depth;
static void soften(char *n)              // the tool that fills the board's storage forgets capitals; a capital first letter reads better, and opening works either way
{
    if (*n >= 'a' && *n <= 'z') *n -= 32;
    if (*n) for (n++; *n; n++) if (*n >= 'A' && *n <= 'Z') *n += 32;
}
static void listed(work_t *w)
{
    if (w->gen != L.gen) return;
    L.wait = false;
    if (w->gone) return;                 // the card check in files_tick closes the page
    files_free(L.f); L.f = w->f; w->f = NULL; L.n = LV_MAX(w->n, 0); L.total = w->total; L.bad = !w->ok; L.loaded = true;
    if (L.vol == VOL_BOARD) for (int i = 0; i < L.n; i++) soften(L.f[i].name);
    strcpy(L.path, want_path); L.depth = want_depth;
    L.redraw = true;
}
static bool load(const char *rel, int depth, int y, bool animate)
{
    work_t *w = ask(DO_LIST, L.vol, listed); if (!w) return false;
    if (rel != want_path) lv_strlcpy(want_path, rel, sizeof want_path);
    want_depth = depth; L.to_y = y; L.anim = animate; L.wait = true; w->gen = ++L.gen;
    full(w->a, sizeof w->a, want_path, NULL);
    plat_work(run, w);
    return true;
}
static void folder_open(int vol)
{
    files_free(L.f); L.f = NULL; L.n = L.total = 0; L.loaded = L.bad = L.redraw = false; L.vol = vol; L.path[0] = 0; L.depth = 0;
    if (load("", 0, 0, true)) page_open(&PG_FOLDER);
}
static const char *n_folder(void) { static char b[NAME_MAX_ + 8]; vol_t v; plat_vol_get(L.vol, &v); if (!L.depth) return v.name; const char *s = strrchr(L.path, '/'); show_name(b, sizeof b, s ? s + 1 : L.path); return b; }
static const char *n_up(void)
{
    static char b[NAME_MAX_ + 8], p[PATH_MAX_]; vol_t v; plat_vol_get(L.vol, &v);
    if (!L.depth) return "Files";
    if (L.depth == 1) return v.name;
    strcpy(p, L.path); *strrchr(p, '/') = 0; const char *s = strrchr(p, '/'); show_name(b, sizeof b, s ? s + 1 : p); return b;
}
static bool u_folder(void)
{
    if (!L.depth) return false;
    vol_t v; plat_vol_get(L.vol, &v); if (!v.ready) return false;
    if (L.wait) return true;
    char p[PATH_MAX_]; strcpy(p, L.path); char *s = strrchr(p, '/'); *(s ? s : p) = 0;
    load(p, L.depth - 1, L.y[L.depth - 1], true);
    return true;
}
static void c_folder(void) { L.gen++; L.wait = L.redraw = false; }

/* ---- the sheet with everything about one file ---- */
static void sheet_del(lv_anim_t *a) { lv_obj_delete(a->var); }
static void sheet_end(void) { if (!sheet) return; lv_obj_t *s = sheet; sheet = NULL; kbd_close(); lv_obj_remove_flag(s, LV_OBJ_FLAG_CLICKABLE); anim(s, a_opa, 255, 0, 180, 0, sheet_del); }
static void sheet_x(lv_event_t *e) { if (lv_event_get_target_obj(e) == lv_event_get_current_target_obj(e)) sheet_end(); }
static lv_obj_t *sheet_card(int y, int w, int h)
{
    if (sheet) { lv_anim_delete(sheet, NULL); lv_obj_delete(sheet); }
    lv_obj_t *s = sheet = box(lv_layer_top(), 0, 0, SW, SH);
    lv_obj_set_style_bg_color(s, lv_color_black(), 0); lv_obj_set_style_bg_opa(s, 160, 0);
    tap(s, sheet_x, NULL);
    lv_obj_t *c = box(s, (SW - w) / 2, y, w, h); bg(c, T.night ? 0x1B2133 : 0xFFFFFF, 26); lv_obj_add_flag(c, LV_OBJ_FLAG_CLICKABLE);
    anim(s, a_opa, 0, 255, 180, 0, NULL); anim(c, a_ty, y < 60 ? -34 : 34, 0, 360, 0, NULL);
    return c;
}
static file_t pick;                      // the file the sheet is about; a copy, because the list can change underneath
static void open_file(void);
static bool can_open(int k) { return k <= K_TEXT; }
static void changed(work_t *w)
{
    static const char *const WHAT[] = { "Renamed", "Deleted", "Folder made" };
    if (w->ok) toast(IC_CHECK_CIRCLE, T.ok, WHAT[w->op - DO_RENAME]);
    else if (!w->gone) toast(IC_WARNING_CIRCLE, T.danger, w->err == EEXIST ? "That name is already used here" : w->op == DO_DELETE && w->kind == K_FOLDER ? "Only empty folders can be deleted" : w->err == ENOSPC ? "The memory card is full" : "That didn't work. The card may be locked or damaged.");
    if (w->gone || w->gen != L.gen || !page_top(&PG_FOLDER)) return;
    lv_obj_t *b = rows ? lv_obj_get_parent(rows) : NULL;
    load(L.path, L.depth, b ? lv_obj_get_scroll_y(b) : 0, false);
}
static void change(int op, const char *to)
{
    if (L.wait) return;
    work_t *w = ask(op, L.vol, changed); if (!w) return;
    w->kind = pick.kind; w->gen = L.gen;
    full(w->a, sizeof w->a, L.path, op == DO_MKDIR ? to : pick.name);
    if (op == DO_RENAME) full(w->b, sizeof w->b, L.path, to);
    plat_work(run, w);
}
static void really(bool ok, void *u) { (void)u; if (ok) change(DO_DELETE, NULL); }
static void s_delete(lv_event_t *e)
{
    (void)e; char n[NAME_MAX_ + 8], q[NAME_MAX_ + 24]; show_name(n, sizeof n, pick.name); if (strlen(n) > 60) strcpy(n + 57, "...");
    snprintf(q, sizeof q, "Delete %s?", n);
    sheet_end();
    dialog(IC_TRASH, T.danger, q, pick.kind == K_FOLDER ? "The folder has to be empty. This can't be undone." : "It is removed from the memory card. This can't be undone.", "Delete", "Cancel", really, NULL);
}
static void s_open(lv_event_t *e) { (void)e; sheet_end(); open_file(); }
static lv_obj_t *field; static bool making;
static void named(lv_event_t *e)
{
    (void)e; if (!field || !sheet) return;
    char n[NAME_MAX_ + 40]; lv_strlcpy(n, lv_textarea_get_text(field), sizeof n - 20);
    const char *why = files_name_problem(n);
    if (why) { toast(IC_WARNING_CIRCLE, T.danger, why); return; }
    const char *x = making || pick.kind == K_FOLDER ? NULL : strrchr(pick.name, '.');
    if (x && strlen(x) < 12) strcat(n, x);
    vol_t v; plat_vol_get(L.vol, &v);
    if (strlen(v.root) + strlen(L.path) + strlen(n) + 3 > PATH_MAX_) { toast(IC_WARNING_CIRCLE, T.danger, "That name is too long"); return; }
    field = NULL; sheet_end();
    if (making || strcmp(n, pick.name)) change(making ? DO_MKDIR : DO_RENAME, n);
}
static void s_cancel(lv_event_t *e) { (void)e; field = NULL; sheet_end(); }
static void f_focus(lv_event_t *e) { kbd_open(lv_event_get_target_obj(e), making ? "Make" : "Save", named); }
static void name_sheet(bool folder)
{
    making = folder;
    lv_obj_t *c = sheet_card(44, 620, 156); const lv_font_t *f = fnt(LV_MIN(F_BODY, 4 - cfg.text_size), true);
    lv_obj_t *n = box(c, 14, 10, 110, 48), *l = txt(n, "Cancel", fnt(LV_MIN(F_BODY, 4 - cfg.text_size), false), T.accent); lv_obj_align(l, LV_ALIGN_LEFT_MID, 10, 0); tap(n, s_cancel, NULL);
    l = txt(c, folder ? "New folder" : "Rename", f, T.text); lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 20);
    lv_obj_t *g = pill(c, folder ? "Make" : "Save", true, named, NULL); lv_obj_set_height(g, 42); lv_obj_set_style_min_width(g, 96, 0); lv_obj_set_style_pad_hor(g, 18, 0); lv_obj_align(g, LV_ALIGN_TOP_RIGHT, -16, 13);
    field = kbd_field(c, folder ? "Folder name" : "New name", false, 80); lv_obj_set_pos(field, 20, 76); lv_obj_set_width(field, 580); lv_obj_add_event_cb(field, f_focus, LV_EVENT_CLICKED, NULL);
    char b[NAME_MAX_ + 8];
    if (!folder && show_name(b, sizeof b, pick.name)) { char *x = pick.kind == K_FOLDER ? NULL : strrchr(b, '.'); if (x && x != b && strlen(x) < 12) *x = 0; lv_textarea_set_text(field, b); }
    kbd_open(field, folder ? "Make" : "Save", named);
}
static void s_rename(lv_event_t *e) { (void)e; name_sheet(false); }
static void s_folder(lv_event_t *e) { (void)e; if (!L.wait) name_sheet(true); }
static void s_about(lv_event_t *e)
{
    int i = (intptr_t)lv_event_get_user_data(e); if (i >= L.n || L.wait) return;
    pick = L.f[i]; vol_t v; plat_vol_get(L.vol, &v);
    bool op = can_open(pick.kind); char n[PATH_MAX_ + 40], s[48];
    lv_obj_t *c = sheet_card(0, 560, LV_SIZE_CONTENT); lv_obj_set_y(c, 0); lv_obj_center(c); lv_obj_set_style_pad_all(c, 24, 0);
    lv_obj_t *q = icon_tile(c, pick.kind, 64, &ic32); lv_obj_set_pos(q, 0, 0);
    const lv_font_t *ft = fnt(F_SUB, true), *fb = fnt(F_BODY, false); int lh = lv_font_get_line_height(ft);
    show_name(n, sizeof n, pick.name);
    lv_obj_t *l = txt(c, n, ft, T.text); lv_obj_set_pos(l, 82, 0); lv_obj_set_width(l, 372); lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS); lv_obj_set_style_max_height(l, lh * 2, 0); lv_obj_update_layout(l);
    int y = LV_MAX(74, lv_obj_get_height(l) + 12);
    lv_obj_t *x = box(c, 468, -10, 50, 50); lv_obj_set_style_radius(x, 25, 0); lv_obj_set_style_bg_color(x, COL(T.row_press), LV_STATE_PRESSED); lv_obj_set_style_bg_opa(x, 255, LV_STATE_PRESSED);
    l = txt(x, IC_X, &ic24, T.text2); lv_obj_center(l); tap(x, s_cancel, NULL);
    for (int k = 0; k < 3; k++) {
        static const char *const H[] = { "Kind", "Changed", "Where" };
        if (k == 0) { if (pick.kind == K_FOLDER) strcpy(n, "Folder"); else { size_word(s, sizeof s, pick.size); snprintf(n, sizeof n, "%s, %s", KIND[pick.kind].word, s); } }
        else if (k == 1) { if (!when_word(n, sizeof n, pick.when, true)) continue; }
        else { int z = snprintf(n, sizeof n, "%s%s", v.name, *L.path ? " / " : ""); show_name(n + z, sizeof n - z, L.path); }
        l = txt(c, H[k], fb, T.text2); lv_obj_set_pos(l, 0, y); l = txt(c, n, fb, T.text); lv_obj_set_pos(l, 110, y); one_line(l, 402, fb);
        y += lv_font_get_line_height(fb) + 8;
    }
    if (!op) { l = txt(c, pick.kind == K_VIDEO ? "Videos can't be played on the board yet." : "The board has no way to open this kind of file.", fnt(F_CAP, false), T.text2); lv_obj_set_pos(l, 0, y); lv_obj_set_width(l, 512); lv_obj_update_layout(l); y += lv_obj_get_height(l) + 8; }
    if (!op && !v.writable) return;
    lv_obj_t *r = box(c, 0, y + 10, 512, 50); lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW); lv_obj_set_style_pad_column(r, 12, 0);
    lv_obj_t *p[3]; int m = 0;
    if (v.writable) { p[m++] = pill(r, "Delete", false, s_delete, NULL); lv_obj_set_style_text_color(lv_obj_get_child(p[0], 0), COL(T.danger), 0); p[m++] = pill(r, "Rename", false, s_rename, NULL); }
    if (op) p[m++] = pill(r, pick.kind == K_SONG ? "Play" : "Open", true, s_open, NULL);
    for (int k = 0; k < m; k++) { lv_obj_set_flex_grow(p[k], 1); lv_obj_set_style_pad_hor(p[k], 8, 0); }
}

/* ---- the list ---- */
static void row_cb(lv_event_t *e)
{
    int i = (intptr_t)lv_event_get_user_data(e); if (i >= L.n || L.wait) return;
    if (!can_open(L.f[i].kind)) { s_about(e); return; }
    pick = L.f[i]; open_file();
}
static void add_rows(int upto)
{
    const lv_font_t *fb = fnt(F_BODY, true), *fc = fnt(F_CAP, false); int h1 = lv_font_get_line_height(fb), h2 = lv_font_get_line_height(fc), h = LV_MAX(66, h1 + h2 + 20); char s[NAME_MAX_ + 8], t[32];
    for (; built < upto && built < L.n; built++) {
        const file_t *f = &L.f[built]; void *u = (void *)(intptr_t)built;
        lv_obj_t *r = box(rows, 0, 0, CW, h);
        lv_obj_set_style_bg_color(r, COL(T.row_press), LV_STATE_PRESSED); lv_obj_set_style_bg_opa(r, 255, LV_STATE_PRESSED); lv_obj_set_style_radius(r, 14, 0);
        lv_obj_t *q = icon_tile(r, f->kind, 46, &ic24); lv_obj_align(q, LV_ALIGN_LEFT_MID, 14, 0);
        show_name(s, sizeof s, f->name);
        bool when = when_word(t, sizeof t, f->when, false), two = f->kind != K_FOLDER || when;
        lv_obj_t *l = txt(r, s, fb, T.text); lv_obj_set_pos(l, 76, two ? (h - h1 - h2 - 2) / 2 : (h - h1) / 2); one_line(l, 560, fb);
        if (f->kind == K_FOLDER) strcpy(s, t); else { size_word(s, 32, f->size); if (when) { strcat(s, ", "); strcat(s, t); } }
        if (two) { l = txt(r, s, fc, T.text2); lv_obj_set_pos(l, 76, (h - h1 - h2 - 2) / 2 + h1 + 2); }
        lv_obj_t *m = box(r, CW - 66, 0, 60, h); l = txt(m, IC_DOTS_THREE_VERTICAL, &ic24, T.text2); lv_obj_center(l);
        lv_obj_set_style_radius(m, 14, 0); lv_obj_set_style_bg_color(m, COL(T.line), LV_STATE_PRESSED); lv_obj_set_style_bg_opa(m, 255, LV_STATE_PRESSED);
        tap(m, s_about, u); tap(r, row_cb, u);
    }
}
static void more(lv_event_t *e) { if (rows && built < L.n && lv_obj_get_scroll_bottom(lv_event_get_target_obj(e)) < 700) add_rows(built + 20); }
static void rows_gone(lv_event_t *e) { if (rows == lv_event_get_target_obj(e)) rows = NULL; }
static void b_folder(lv_obj_t *b)
{
    rows = NULL; built = 0; L.redraw = false;
    lv_obj_remove_event_cb(b, more);
    vol_t v; plat_vol_get(L.vol, &v); char s[80];
    if (!L.loaded) { lv_obj_t *p = box(b, 0, 0, CW, 260), *a = spinner(p, 44); lv_obj_center(a); return; }
    lv_obj_t *h = box(b, 0, 0, CW, v.writable ? 48 : 26);
    if (L.total > L.n && !L.bad) snprintf(s, sizeof s, "The first %d of %d items", L.n, L.total); else snprintf(s, sizeof s, L.n == 1 ? "1 item" : "%d items", L.n);
    lv_obj_t *l = txt(h, L.bad ? "" : s, fnt(F_CAP, true), T.text2); lv_obj_align(l, LV_ALIGN_LEFT_MID, 18, 0);
    if (v.writable && !L.bad) {
        lv_obj_t *k = box(h, 0, 0, LV_SIZE_CONTENT, 44); lv_obj_align(k, LV_ALIGN_RIGHT_MID, 0, 0); bg(k, T.row, 22); lv_obj_set_style_bg_color(k, COL(T.row_press), LV_STATE_PRESSED);
        lv_obj_set_style_pad_hor(k, 18, 0); lv_obj_set_style_pad_column(k, 8, 0); lv_obj_set_flex_flow(k, LV_FLEX_FLOW_ROW); lv_obj_set_flex_align(k, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        txt(k, IC_FOLDER_PLUS, &ic24, T.accent); txt(k, "New folder", fnt(F_CAP, true), T.accent); tap(k, s_folder, NULL);
    }
    if (!L.n) {
        lv_obj_t *p = box(b, 0, 0, CW, 220); l = txt(p, L.bad ? IC_WARNING_CIRCLE : IC_FOLDER_OPEN, &ic56, L.bad ? T.danger : T.text2); lv_obj_align(l, LV_ALIGN_CENTER, 0, -36);
        l = txt(p, L.bad ? "This folder can't be opened" : "This folder is empty", fnt(F_BODY, false), T.text2); lv_obj_align(l, LV_ALIGN_CENTER, 0, 24); return;
    }
    rows = box(b, 0, 0, CW, LV_SIZE_CONTENT); lv_obj_add_event_cb(rows, rows_gone, LV_EVENT_DELETE, NULL);
    bg(rows, T.row, 18); lv_obj_set_flex_flow(rows, LV_FLEX_FLOW_COLUMN); lv_obj_set_style_pad_ver(rows, 6, 0);
    add_rows(24 + L.to_y / 66);
    lv_obj_add_event_cb(b, more, LV_EVENT_SCROLL, NULL);
}
static void t_folder(void) { if (L.redraw) page_swap(L.to_y, L.anim); else if (rows) L.to_y = lv_obj_get_scroll_y(lv_obj_get_parent(rows)); }

/* =============================================================== pictures */
static struct { int gen, at, w, h; lv_image_dsc_t d[2]; int on; bool wait, bad; lv_obj_t *root, *im[2], *name, *info, *spin, *msg; } P;
static void a_iopa(void *o, int32_t v) { lv_obj_set_style_image_opa(o, v, 0); }
static void p_words(void)
{
    if (!P.root) return;
    char n[NAME_MAX_ + 8], s[80], z[24]; const file_t *f = &L.f[P.at]; show_name(n, sizeof n, f->name); lv_label_set_text(P.name, n);
    size_word(z, sizeof z, f->size); if (P.w) snprintf(s, sizeof s, "%d x %d, %s", P.w, P.h, z); else strcpy(s, z);
    lv_label_set_text(P.info, s);
    lv_obj_set_flag(P.spin, LV_OBJ_FLAG_HIDDEN, !P.wait); lv_obj_set_flag(P.msg, LV_OBJ_FLAG_HIDDEN, !P.bad);
}
static void faded(lv_anim_t *a) { (void)a; if (P.root) lv_obj_add_flag(P.im[!P.on], LV_OBJ_FLAG_HIDDEN); }
static void pictured(work_t *w)
{
    if (w->gen != P.gen) return;
    P.wait = false; P.bad = !w->ok && !w->gone; P.w = w->ok ? w->w : 0; P.h = w->h;
    int k = !P.on; lv_image_dsc_t *d = &P.d[k];
    if (P.root) { lv_anim_delete(P.im[0], NULL); lv_anim_delete(P.im[1], NULL); lv_obj_add_flag(P.im[k], LV_OBJ_FLAG_HIDDEN); lv_image_set_src(P.im[k], NULL); }
    lv_image_cache_drop(d); files_free((void *)d->data);
    *d = (lv_image_dsc_t){ .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565, .w = SW, .h = SH, .stride = SW * 2 }, .data_size = SW * SH * 2 };
    if (w->ok) { d->data = w->p; w->p = NULL; }
    P.on = k;
    if (P.root) {
        if (w->ok) { lv_image_set_src(P.im[k], d); lv_obj_remove_flag(P.im[k], LV_OBJ_FLAG_HIDDEN); lv_obj_move_to_index(P.im[k], 1); anim(P.im[k], a_iopa, 0, 255, 320, 0, faded); }
        else faded(NULL);
    }
    p_words();
}
static bool p_load(int i)
{
    work_t *w = ask(DO_PICTURE, L.vol, pictured); if (!w) return false;
    P.at = i; P.wait = true; P.bad = false; P.w = 0; w->gen = ++P.gen; full(w->a, sizeof w->a, L.path, L.f[i].name); plat_work(run, w); return true;
}
static void p_step(int dir)
{
    if (P.wait || !L.n) return;
    for (int k = 1; k < L.n; k++) { int i = ((P.at + dir * k) % L.n + L.n) % L.n; if (L.f[i].kind == K_PICTURE) { if (p_load(i)) p_words(); return; } }
}
static void p_btn(lv_event_t *e) { p_step((intptr_t)lv_event_get_user_data(e)); }
static void p_swipe(lv_event_t *e)
{
    static lv_point_t a; lv_point_t p; lv_indev_get_point(lv_indev_active(), &p);
    if (lv_event_get_code(e) == LV_EVENT_PRESSED) a = p; else if (LV_ABS(p.x - a.x) > 60 && LV_ABS(p.x - a.x) > LV_ABS(p.y - a.y)) p_step(p.x < a.x ? 1 : -1);
}
static void p_gone(lv_event_t *e) { if (P.root == lv_event_get_target_obj(e)) P.root = NULL; }
static void b_picture(lv_obj_t *b)
{
    P.root = b; lv_obj_add_event_cb(b, p_gone, LV_EVENT_DELETE, NULL);
    bg(b, 0x000000, 0); lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE); lv_obj_remove_flag(b, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_add_event_cb(b, p_swipe, LV_EVENT_PRESSED, NULL); lv_obj_add_event_cb(b, p_swipe, LV_EVENT_RELEASED, NULL);
    for (int i = 0; i < 2; i++) { P.im[i] = lv_image_create(b); if (i != P.on || !P.d[i].data) lv_obj_add_flag(P.im[i], LV_OBJ_FLAG_HIDDEN); else lv_image_set_src(P.im[i], &P.d[i]); }
    const lv_font_t *f = fnt(F_BODY, true); int lh = lv_font_get_line_height(f);
    P.name = txt(b, "", f, 0xFFFFFF); one_line(P.name, 420, f); lv_obj_set_style_text_align(P.name, LV_TEXT_ALIGN_RIGHT, 0); lv_obj_set_pos(P.name, SW - 24 - 420, 44);
    P.info = txt(b, "", fnt(F_CAP, false), 0xE4E9F4); lv_obj_align(P.info, LV_ALIGN_TOP_RIGHT, -24, 46 + lh);
    P.spin = spinner(b, 44); lv_obj_center(P.spin);
    P.msg = txt(b, "This picture can't be shown. It may be damaged or too large.", fnt(F_BODY, false), 0xC3CDE2); lv_obj_center(P.msg);
    int n = 0; for (int i = 0; i < L.n; i++) n += L.f[i].kind == K_PICTURE;
    if (n > 1) for (int i = 0; i < 2; i++) {
        lv_obj_t *q = box(b, i ? SW - 76 : 20, SH / 2 - 28, 56, 56); bg(q, 0x000000, 28); lv_obj_set_style_bg_opa(q, 110, 0); lv_obj_set_style_bg_color(q, COL(0x5A6480), LV_STATE_PRESSED);
        lv_obj_t *l = txt(q, i ? IC_CARET_RIGHT : IC_CARET_LEFT, &ic24, 0xFFFFFF); lv_obj_center(l); tap(q, p_btn, (void *)(intptr_t)(i ? 1 : -1)); lv_obj_set_ext_click_area(q, 14);
    }
    p_words();
}
static void p_free(void) { for (int i = 0; i < 2; i++) { lv_image_cache_drop(&P.d[i]); files_free((void *)P.d[i].data); P.d[i].data = NULL; } }
static bool p_closed; static void c_picture(void) { P.gen++; P.wait = false; p_closed = true; }        // the page still slides away: its pixels go once it has

/* =================================================================== text */
static struct { int gen; char *s; bool loaded, cut, redraw; char name[NAME_MAX_ + 8]; } X;
static void texted(work_t *w) { if (w->gen != X.gen) return; files_free(X.s); X.s = w->p; w->p = NULL; X.cut = w->cut; X.loaded = X.redraw = true; }
static const char *n_text(void) { return X.name; }
static void b_text(lv_obj_t *b)
{
    X.redraw = false;
    if (!X.loaded) { lv_obj_t *p = box(b, 0, 0, CW, 260), *a = spinner(p, 44); lv_obj_center(a); return; }
    if (!X.s || !*X.s) { lv_obj_t *l = txt(b, X.s ? "This file is empty" : "This file can't be opened", fnt(F_BODY, false), T.text2); lv_obj_set_style_pad_top(l, 110, 0); return; }
    lv_obj_t *c = box(b, 0, 0, CW, LV_SIZE_CONTENT); bg(c, T.row, 18); lv_obj_set_style_pad_all(c, 22, 0); lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
    for (char *s = X.s; *s;) {                   // several labels, so only the visible part has to be laid out while scrolling
        size_t n = strlen(s); char *e = s + n;
        if (n > 1200) { e = s + 1200; while (e > s + 200 && *e != '\n') e--; if (*e != '\n') { e = s + 1200; while (e > s + 200 && *e != ' ') e--; if (*e != ' ') { e = s + 1200; while ((*e & 0xC0) == 0x80) e--; } } }
        char k = *e; *e = 0; lv_obj_t *l = txt(c, *s ? s : " ", fnt(F_BODY, false), T.text); lv_obj_set_width(l, CW - 44); *e = k;
        s = k == '\n' || k == ' ' ? e + 1 : e;
    }
    if (X.cut) { lv_obj_t *l = txt(b, "Only the first part of this file is shown.", fnt(F_CAP, false), T.text2); (void)l; }
}
static void t_text(void) { if (X.redraw) page_swap(0, true); }
static void c_text(void) { X.gen++; files_free(X.s); X.s = NULL; X.loaded = false; }

/* ================================================================ opening */
static void open_file(void)
{
    char p[PATH_MAX_ + 90];
    if (L.wait || !page_top(&PG_FOLDER)) return;
    if (pick.kind == K_FOLDER) {
        full(p, sizeof p, L.path, pick.name);
        if (L.depth >= DEEP || strlen(p) + 100 > PATH_MAX_) { toast(IC_WARNING_CIRCLE, T.danger, "These folders go too deep to open here"); return; }
        L.y[L.depth] = rows ? lv_obj_get_scroll_y(lv_obj_get_parent(rows)) : 0;
        snprintf(p, sizeof p, "%s%s%s", L.path, *L.path ? "/" : "", pick.name); load(p, L.depth + 1, 0, true);
    } else if (pick.kind == K_SONG) {
        full(p, sizeof p, L.path, pick.name); static track_t t; music_t m; plat_music_get(&m);
        for (int i = 0; plat_music_track(i, &t); i++) if (!strcasecmp(t.path, p)) { plat_music_play(i); page_open(&PG_MUSIC); return; }
        toast(IC_INFO, T.accent, m.scanning ? "Still reading the songs. Try again in a moment." : "This song can't be played");
    } else if (pick.kind == K_PICTURE) {
        for (int i = 0; i < L.n; i++) if (!strcmp(L.f[i].name, pick.name)) { p_closed = false; p_free(); if (p_load(i)) page_open(&PG_PICTURE); return; }
    } else if (pick.kind == K_TEXT) {
        work_t *w = ask(DO_TEXT, L.vol, texted); if (!w) return;
        c_text(); w->gen = X.gen; show_name(X.name, sizeof X.name, pick.name); full(w->a, sizeof w->a, L.path, pick.name); plat_work(run, w); page_open(&PG_TEXT);
    }
}
void files_tick(void)
{
    collect();
    static bool told; bool pic = page_top(&PG_PICTURE), any = pic || page_top(&PG_TEXT) || page_top(&PG_FOLDER);
    if (p_closed && page_top(&PG_FOLDER)) { p_closed = false; p_free(); }
    if (!any) { if (page_top(&PG_FILES)) told = false; return; }
    vol_t v; plat_vol_get(L.vol, &v);
    if (v.ready) return;
    if (!told) { told = true; toast(IC_SIM_CARD, T.danger, "The memory card was removed"); }
    field = NULL; sheet_end(); page_back();                  // one page at a time until the overview is in front
}
const page_t PG_FILES = { .title = "Files", .build = b_files, .tick = t_files, .closed = c_files },
    PG_FOLDER = { .title = "Folder", .build = b_folder, .tick = t_folder, .closed = c_folder, .up = u_folder, .name = n_folder, .up_name = n_up },
    PG_PICTURE = { .title = "Picture", .build = b_picture, .closed = c_picture, .full = true },
    PG_TEXT = { .title = "Text", .build = b_text, .tick = t_text, .closed = c_text, .name = n_text };
