#include "files.h"
#include "../media/media.h"
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#define TEXT_MAX 24000
int files_kind(const char *n)
{
    static const struct { const char *e; uint8_t k; } X[] = { { "mp3", K_SONG }, { "jpg", K_PICTURE }, { "jpeg", K_PICTURE }, { "jpe", K_PICTURE }, { "jfif", K_PICTURE }, { "png", K_PICTURE }, { "apng", K_PICTURE }, { "bmp", K_PICTURE }, { "dib", K_PICTURE }, { "gif", K_PICTURE }, { "webp", K_PICTURE }, { "tif", K_PICTURE }, { "tiff", K_PICTURE }, { "svg", K_PICTURE }, { "ico", K_PICTURE }, { "cur", K_PICTURE }, { "tga", K_PICTURE }, { "psd", K_PICTURE }, { "qoi", K_PICTURE }, { "hdr", K_PICTURE }, { "pic", K_PICTURE }, { "pgm", K_PICTURE }, { "ppm", K_PICTURE }, { "pnm", K_PICTURE }, { "heic", K_PICTURE }, { "heif", K_PICTURE }, { "hif", K_PICTURE }, { "avif", K_PICTURE }, { "jxl", K_PICTURE }, { "jp2", K_PICTURE }, { "j2k", K_PICTURE }, { "jpx", K_PICTURE }, { "exr", K_PICTURE }, { "dds", K_PICTURE }, { "pcx", K_PICTURE }, { "xbm", K_PICTURE }, { "xpm", K_PICTURE }, { "pbm", K_PICTURE }, { "pam", K_PICTURE }, { "dng", K_PICTURE }, { "cr2", K_PICTURE }, { "cr3", K_PICTURE }, { "nef", K_PICTURE }, { "arw", K_PICTURE }, { "orf", K_PICTURE }, { "rw2", K_PICTURE }, { "raf", K_PICTURE },
        { "txt", K_TEXT }, { "log", K_TEXT }, { "md", K_TEXT }, { "csv", K_TEXT }, { "json", K_TEXT }, { "xml", K_TEXT }, { "html", K_TEXT }, { "htm", K_TEXT }, { "ini", K_TEXT }, { "cfg", K_TEXT }, { "yml", K_TEXT }, { "yaml", K_TEXT },
        { "c", K_TEXT }, { "h", K_TEXT }, { "cpp", K_TEXT }, { "py", K_TEXT }, { "js", K_TEXT }, { "css", K_TEXT }, { "srt", K_TEXT }, { "m3u", K_TEXT },
        { "avi", K_VIDEO }, { "mp4", K_VIDEO }, { "m4v", K_VIDEO }, { "mov", K_VIDEO }, { "mkv", K_VIDEO }, { "webm", K_VIDEO }, { "3gp", K_VIDEO }, { "3g2", K_VIDEO }, { "wmv", K_VIDEO }, { "flv", K_VIDEO }, { "mpg", K_VIDEO }, { "mpeg", K_VIDEO }, { "vob", K_VIDEO }, { "ogv", K_VIDEO }, { "mts", K_VIDEO }, { "m2ts", K_VIDEO }, { "asf", K_VIDEO }, { "divx", K_VIDEO },
        { "zip", K_ARCHIVE }, { "rar", K_ARCHIVE }, { "7z", K_ARCHIVE }, { "gz", K_ARCHIVE }, { "tar", K_ARCHIVE } };
    const char *d = strrchr(n, '.');
    if (d) for (size_t i = 0; i < sizeof X / sizeof *X; i++) if (!strcasecmp(d + 1, X[i].e)) return X[i].k;
    return K_OTHER;
}
static int natural(const char *a, const char *b)            // "Track 2" comes before "Track 10"
{
    while (*a && *b) {
        if (isdigit((uint8_t)*a) && isdigit((uint8_t)*b)) {
            while (*a == '0') a++; 
            while (*b == '0') b++;
            int n = 0, m = 0; while (isdigit((uint8_t)a[n])) n++; 
            while (isdigit((uint8_t)b[m])) m++;
            if (n != m) return n - m;
            int r = strncmp(a, b, n); if (r) return r;
            a += n; b += n;
        } else { int r = tolower((uint8_t)*a) - tolower((uint8_t)*b); if (r) return r; a++; b++; }
    }
    return (uint8_t)*a - (uint8_t)*b;
}
static int cmp(const void *a, const void *b)
{
    const file_t *x = a, *y = b;
    if ((x->kind == K_FOLDER) != (y->kind == K_FOLDER)) return x->kind == K_FOLDER ? -1 : 1;
    int r = natural(x->name, y->name); return r ? r : strcmp(x->name, y->name);
}
int files_list(const char *dir, file_t **out, int *total)
{
    *out = NULL; *total = 0;
    DIR *d = opendir(dir); if (!d) return -1;
    int n = 0, cap = 0; file_t *f = NULL; struct dirent *e; char p[512];
    while ((e = readdir(d))) {
        const char *s = e->d_name;
        if (s[0] == '.' || !strcasecmp(s, "System Volume Information") || !strcasecmp(s, "$RECYCLE.BIN")) continue;
        ++*total;
        if (n == FILES_MAX || strlen(s) >= NAME_MAX_) continue;
        if (n == cap) { int c = cap ? cap * 2 : 32; if (c > FILES_MAX) c = FILES_MAX; file_t *g = BIG_ALLOC(c * sizeof *g); if (!g) break; if (f) { memcpy(g, f, n * sizeof *f); BIG_FREE(f); } f = g; cap = c; }
        file_t *x = &f[n]; struct stat st;
        memset(x, 0, sizeof *x); strcpy(x->name, s);
        bool got = snprintf(p, sizeof p, "%s/%s", dir, s) < (int)sizeof p && !stat(p, &st);
        if (got) { x->size = st.st_size; x->when = st.st_mtime > 315619200 ? st.st_mtime : 0; }           // cards without a clock write 1980
        x->kind = (got ? S_ISDIR(st.st_mode) : e->d_type == DT_DIR) ? K_FOLDER : files_kind(s);
        n++;
    }
    closedir(d);
    if (f) qsort(f, n, sizeof *f, cmp);
    *out = f;
    return n;
}
void files_free(void *p) { if (p) BIG_FREE(p); }
char *files_text(const char *path, bool *cut)
{
    FILE *f = fopen(path, "rb"); if (!f) return NULL;
    uint8_t *b = BIG_ALLOC(TEXT_MAX + 1); char *o = BIG_ALLOC(TEXT_MAX * 2 + 1); int n = b ? fread(b, 1, TEXT_MAX, f) : 0, k = 0;
    *cut = n == TEXT_MAX && fgetc(f) != EOF;
    fclose(f);
    if (!b || !o) { files_free(b); files_free(o); return NULL; }
    bool wide = n > 1 && ((b[0] == 0xFF && b[1] == 0xFE) || (b[0] == 0xFE && b[1] == 0xFF)), big = wide && b[0] == 0xFE; int i = wide ? 2 : n > 2 && b[0] == 0xEF && b[1] == 0xBB && b[2] == 0xBF ? 3 : 0;
    #define OUT(u) do { uint32_t c_ = (u); if (c_ < 0x80) o[k++] = c_; else { o[k++] = 0xC0 | c_ >> 6; o[k++] = 0x80 | (c_ & 63); } } while (0)
    while (i < n) {
        uint32_t c;
        if (wide) { if (i + 1 >= n) break; c = big ? b[i] << 8 | b[i + 1] : b[i + 1] << 8 | b[i]; i += 2; }
        else {
            c = b[i++]; int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC2 ? 1 : 0;
            if (more) {
                int j = 0; uint32_t v = c & (0x3F >> more); while (j < more && i + j < n && (b[i + j] & 0xC0) == 0x80) v = v << 6 | (b[i + j++] & 63);
                if (j == more) { c = v; i += more; } else if (i + j >= n) break;                   // cut in the middle of a letter; otherwise it's old-style text and c is right as it is
            }
        }
        if (c == '\r') continue;
        if (c == '\t') { memcpy(o + k, "    ", 4); k += 4; }
        else if (c == '\n' || (c >= 32 && c < 0x7F) || (c >= 0xA0 && c < 0x100)) OUT(c);
        else if (c == 0x2018 || c == 0x2019) o[k++] = '\'';
        else if (c == 0x201C || c == 0x201D) o[k++] = '"';
        else if (c == 0x2013 || c == 0x2014) o[k++] = '-';
        else if (c == 0x2026) { memcpy(o + k, "...", 3); k += 3; }
        else if (c >= 32) o[k++] = '?';                                                           // letters the fonts don't have
        if (k > TEXT_MAX * 2 - 8) { *cut = true; break; }
    }
    o[k] = 0; files_free(b);
    return o;
}
const char *files_name_problem(const char *s)
{
    size_t n = strlen(s);
    if (!n || strspn(s, " .") == n) return "Type a name first";
    if (n > 80) return "That name is too long";
    if (s[0] == '.' ) return "A name can't start with a dot";
    if (s[0] == ' ' || s[n - 1] == ' ' || s[n - 1] == '.') return "A name can't start or end with a space, or end with a dot";
    if (strpbrk(s, "\\/:*?\"<>|")) return "A name can't have any of these: \\ / : * ? \" < > |";
    return NULL;
}
static bool there(const char *p) { struct stat s; return !stat(p, &s); }
bool files_rename(const char *a, const char *b) { if (strcasecmp(a, b) && there(b)) { errno = EEXIST; return false; } return !rename(a, b); }
static bool wipe(char *p, size_t cap, int depth)            // a few names at a time, so the folder is never being read while it changes
{
    size_t l = strlen(p);
    for (;;) {
        char *name[24]; int n = 0; bool any = false; struct dirent *e; DIR *d = opendir(p); if (!d) return false;
        while (n < 24 && (e = readdir(d))) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..") && (name[n] = strdup(e->d_name))) n++;
        closedir(d);
        if (!n) return !rmdir(p);
        for (int i = 0; i < n; i++) {
            struct stat st;
            if (l + strlen(name[i]) + 2 < cap) { p[l] = '/'; strcpy(p + l + 1, name[i]); if (!stat(p, &st)) any |= S_ISDIR(st.st_mode) ? depth < 16 && wipe(p, cap, depth + 1) : !unlink(p); p[l] = 0; }
            free(name[i]);
        }
        if (!any) return false;                             // what is left can't be removed
    }
}
bool files_delete(const char *p, bool folder)
{
    if (!folder) return !unlink(p);
    char *b = malloc(1024); if (!b) return false;
    strcpy(b, p); bool ok = wipe(b, 1024, 0); free(b); return ok;
}
bool files_mkdir(const char *p) { if (there(p)) { errno = EEXIST; return false; } return !mkdir(p, 0777); }
