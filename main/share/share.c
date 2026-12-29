#include "share.h"
#include "../files/files.h"
#include "../plat.h"
#include "../media/media.h"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>
#define HEAD_MAX 49152
#define PIECE 32768
#define ASK_MS 120000
#define QUIET_MS 20000                                     // nothing arrived for that long: the connection is gone
static share_t S; static volatile bool open_, stop_, ready_; static volatile int answer_; static char me[32]; static volatile bool made;
#define SET(...) do { plat_share_lock(); __VA_ARGS__; S.rev++; plat_share_unlock(); } while (0)
static void state(int s) { SET(S.state = s; S.since = plat_ticks()); }
bool share_is_open(void) { return open_; }
uint32_t share_rev(void) { return S.rev; }
void share_get(share_t *o) { plat_share_lock(); *o = S; plat_share_unlock(); }
void share_answer(int v) { answer_ = v < 0 ? 1 : 2 + v; }
void share_stop(void) { stop_ = true; }
void share_ready(void) { ready_ = true; }
uint64_t share_need(int vol, uint64_t total, int n) { return total + (uint64_t)n * (vol == VOL_CARD ? 65536 : 4096) + 32768; }

static int letter(const uint8_t *s)                        // bytes of one correct UTF-8 letter, 0 if it isn't one
{
    int n = *s < 0x80 ? 1 : *s >= 0xC2 && *s < 0xE0 ? 2 : *s >= 0xE0 && *s < 0xF0 ? 3 : *s >= 0xF0 && *s < 0xF5 ? 4 : 0;
    for (int i = 1; i < n; i++) if ((s[i] & 0xC0) != 0x80) return 0;
    return n;
}
void share_clean_name(const char *in, char *out, int max)
{
    for (const char *p = in; *p; p++) if (*p == '/' || *p == '\\') in = p + 1;
    char b[400]; int k = 0;
    for (const uint8_t *s = (const uint8_t *)in; *s && k < (int)sizeof b - 5;) { int n = letter(s); if (n == 1 && (*s < 32 || *s == 127 || strchr(":*?\"<>|", *s))) n = 0; if (n) { memcpy(b + k, s, n); k += n; s += n; } else { b[k++] = '_'; s++; } }
    while (k && (b[k - 1] == ' ' || b[k - 1] == '.')) k--;
    b[k] = 0; char *a = b; while (*a == ' ' || *a == '.') a++;
    if (!*a) a = "File";
    int l = strlen(a); if (l < max) { memcpy(out, a, l + 1); return; }
    const char *x = strrchr(a, '.'); int e = x ? strlen(x) : 0; if (e > 12) e = 0;        // too long: the ending stays, the middle goes
    int c = max - 1 - e; while (c > 0 && ((uint8_t)a[c] & 0xC0) == 0x80) c--;
    while (c > 1 && a[c - 1] == ' ') c--;
    memcpy(out, a, c); memcpy(out + c, a + l - e, e); out[c + e] = 0;
}
static uint32_t crc(uint32_t c, const uint8_t *p, size_t n)
{
    static uint32_t t[256]; if (!t[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t v = i; for (int k = 0; k < 8; k++) v = v & 1 ? v >> 1 ^ 0xEDB88320 : v >> 1; t[i] = v; }
    for (c = ~c; n--;) c = c >> 8 ^ t[(c ^ *p++) & 255];
    return ~c;
}

/* ---- the network ---- */
static int door = -1, bell = -1;                           // door: where files come in. bell: answers "is there a board?"
static bool shut(void) { return !open_; }
static void hang(int *s) { if (*s >= 0) close(*s); *s = -1; }
static bool say(int fd, const char *s)
{
    size_t n = strlen(s); uint32_t t = plat_ticks();
    while (n) { int k = send(fd, s, n, MSG_NOSIGNAL); if (k > 0) { s += k; n -= k; continue; } if (k < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) return false; if (plat_ticks() - t > 5000) return false; fd_set w; FD_ZERO(&w); FD_SET(fd, &w); struct timeval v = { 0, 100000 }; select(fd + 1, NULL, &w, NULL, &v); }
    return true;
}
/* waits a moment for fd (or only looks after the bell and the door). true: something is there to read */
static bool wait_for(int fd, int ms, int *guest)
{
    fd_set r; FD_ZERO(&r); int m = -1; int all[] = { fd, bell, door }; for (int i = 0; i < 3; i++) if (all[i] >= 0) { FD_SET(all[i], &r); if (all[i] > m) m = all[i]; }
    struct timeval v = { ms / 1000, ms % 1000 * 1000 }; int k = select(m + 1, &r, NULL, NULL, &v); if (k <= 0) { if (k < 0 && errno != EINTR) usleep(20000); return false; }
    if (bell >= 0 && FD_ISSET(bell, &r)) {
        char b[24], o[96]; struct sockaddr_in a; socklen_t l = sizeof a; int n = recvfrom(bell, b, sizeof b, MSG_DONTWAIT, (struct sockaddr *)&a, &l);
        if (n >= 7 && !memcmp(b, "HANDS?1", 7)) { n = snprintf(o, sizeof o, "HANDS!1\t%s\t%d\t%s\t%s", me, SH_PORT, OS_VERSION, guest ? "ready" : "busy"); sendto(bell, o, n, 0, (struct sockaddr *)&a, l); }
    }
    if (door >= 0 && FD_ISSET(door, &r)) {
        int g = accept(door, NULL, NULL);
        if (g >= 0) { fcntl(g, F_SETFL, fcntl(g, F_GETFL, 0) | O_NONBLOCK); int on = 1; setsockopt(g, IPPROTO_TCP, TCP_NODELAY, &on, sizeof on); if (guest && *guest < 0) *guest = g; else { say(g, "no\tbusy\n"); close(g); } }
    }
    return fd >= 0 && FD_ISSET(fd, &r);
}
static int take(int fd, void *b, size_t n) { int k = recv(fd, b, n, 0); return k > 0 ? k : k < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) ? 0 : -1; }          // -1: gone
static bool knock(void)
{
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(SH_PORT), .sin_addr.s_addr = htonl(INADDR_ANY) }; int on = 1;
    door = socket(AF_INET, SOCK_STREAM, 0); bell = socket(AF_INET, SOCK_DGRAM, 0); if (door < 0 || bell < 0) return false;
    setsockopt(door, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on); setsockopt(bell, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on); fcntl(door, F_SETFL, fcntl(door, F_GETFL, 0) | O_NONBLOCK);
    return !bind(door, (struct sockaddr *)&a, sizeof a) && !bind(bell, (struct sockaddr *)&a, sizeof a) && !listen(door, 2);
}

/* ---- one visit: a list, a question, the files ---- */
typedef struct { uint32_t size; char *name; } in_t;
static void fail(const char *m) { SET(snprintf(S.msg, sizeof S.msg, "%s", m)); state(SH_FAIL); }
/* "HANDS1", "from <name>", "file <size> <name>" for each, and an empty line. Tabs between the parts */
static const char *read_list(char *h, in_t *f)
{
    char *p = strchr(h, '\n'); if (!p) return "bad"; *p++ = 0; if (strcmp(h, "HANDS1")) return "bad";
    char pc[40] = "A computer"; int n = 0; uint64_t sum = 0;
    while (*p && *p != '\n') {
        char *e = strchr(p, '\n'); if (!e) return "bad"; *e = 0;
        if (!strncmp(p, "from\t", 5)) share_clean_name(p + 5, pc, sizeof pc);
        else if (!strncmp(p, "file\t", 5)) { char *t; unsigned long long s = strtoull(p + 5, &t, 10); if (t == p + 5 || *t != '\t' || !t[1]) return "bad"; if (s > 0xFFFFFFFEull) return "big"; if (n == SH_FILES) return "many"; f[n].size = s; f[n++].name = t + 1; sum += s; }
        p = e + 1;
    }
    if (!n) return "bad";
    SET(memset(S.name, 0, sizeof S.name); strcpy(S.pc, pc); S.n = n; S.total = sum; S.got = 0; S.at = S.saved = S.songs = S.vids = 0; S.now[0] = S.msg[0] = 0; for (int i = 0; i < n && i < SH_SHOW; i++) share_clean_name(f[i].name, S.name[i], sizeof S.name[i]));
    return NULL;
}
static bool there(const char *p) { struct stat s; return !stat(p, &s); }
static void free_name(const char *dir, const char *name, char *o, int max)          // "Song.mp3", then "Song (2).mp3"
{
    snprintf(o, max, "%s/%s", dir, name); const char *x = strrchr(name, '.'); int l = x && x != name ? x - name : (int)strlen(name);
    for (int k = 2; k < 1000 && there(o); k++) snprintf(o, max, "%s/%.*s (%d)%s", dir, l, name, k, name + l);
}
/* 1: saved, 0: this one is spoiled but the others may go on, -1: over */
static int one_file(int fd, const in_t *f, int vol, const char *dir, uint8_t *b)
{
    char name[88], part[140], path[240], o[280]; share_clean_name(f->name, name, 81); SET(strcpy(S.now, name)); snprintf(part, sizeof part, "%s/receiving.part", dir);
    if (!plat_vol_hold(vol)) { fail(vol == VOL_CARD ? "The memory card was taken out." : "The board's storage can't be used."); return -1; }
    int w = open(part, O_WRONLY | O_CREAT | O_TRUNC, 0664), r = -1; if (w < 0) { fail("Nothing can be written there."); plat_vol_let(vol); return -1; }
    uint32_t left = f->size, c = 0, last = plat_ticks(), told = last; int k = 0; uint8_t end[4]; int m = 0; bool good = true;
    while (left || m < 4) {
        if (shut() || stop_) { say(fd, "stop\n"); goto out; }
        int q = 0;
        if (wait_for(fd, 200, NULL)) {
            q = left ? take(fd, b + k, left < (uint32_t)(PIECE - k) ? left : (uint32_t)(PIECE - k)) : take(fd, end + m, 4 - m);
            if (q < 0) { fail("The PC stopped sending."); goto out; }
        }
        uint32_t t = plat_ticks(); if (q > 0) last = t; else if (t - last > QUIET_MS) { fail("The connection was lost."); goto out; }
        if (!left) { m += q; continue; }
        k += q; left -= q;
        if (k == PIECE || (!left && k)) { c = crc(c, b, k); errno = 0; if (write(w, b, k) != k) { fail(errno == ENOSPC || !errno ? "There is no more room." : vol == VOL_CARD ? "The memory card can't be written." : "The board's storage can't be written."); say(fd, "stop\n"); goto out; } SET(S.got += k); k = 0; }
        if (t - told > 250) { told = t; share_t *s = &S; snprintf(o, sizeof o, "got\t%llu\n", (unsigned long long)s->got); if (!say(fd, o)) { fail("The connection was lost."); goto out; } }
    }
    good = c == ((uint32_t)end[0] | end[1] << 8 | end[2] << 16 | (uint32_t)end[3] << 24);
    if (close(w)) { w = -1; fail("There is no more room."); say(fd, "stop\n"); goto out; }
    w = -1;
    if (!good) { r = 0; goto out; }
    free_name(dir, name, path, sizeof path); if (rename(part, path)) { fail("It couldn't be saved."); say(fd, "stop\n"); goto out; }
    r = 1; SET(S.saved++; S.songs += files_kind(name) == K_SONG; S.vids += files_kind(name) == K_VIDEO);
out:
    if (w >= 0) close(w);
    if (r != 1) unlink(part);
    plat_vol_let(vol); return r;
}
static void visit(int fd)
{
    char *h = BIG_ALLOC(HEAD_MAX + 1); in_t *f = BIG_ALLOC(SH_FILES * sizeof *f); uint8_t *b = BIG_ALLOC(PIECE); int n = 0; const char *why = NULL; bool all = false; char s[64], dir[48]; vol_t v;
    if (!h || !f || !b) { why = "busy"; goto end; }
    for (uint32_t t = plat_ticks(); !all;) {
        if (shut() || plat_ticks() - t > 10000) goto end;
        if (!wait_for(fd, 200, NULL)) continue;
        int k = take(fd, h + n, 1); if (k < 0) goto end; n += k;                     // one letter at a time: what follows the list isn't ours yet
        while (n < HEAD_MAX && (k = take(fd, h + n, 1)) > 0) { n += k; if (h[n - 1] == '\n' && h[n - 2] == '\n') { all = true; break; } if (n == 7 && memcmp(h, "HANDS1\n", 7)) { why = "bad"; goto end; } }
        if (n >= HEAD_MAX) { why = "many"; goto end; }
    }
    h[n] = 0; if ((why = read_list(h, f))) goto end;
    for (int i = 0; i < NVOL; i++) if (plat_vol_hold(i)) { plat_vol_measure(i); plat_vol_let(i); }
    answer_ = 0; stop_ = false; if (!say(fd, "ask\n")) goto end;
    state(SH_ASK);
    for (uint32_t t = plat_ticks(); !answer_;) {
        if (shut()) { why = "closed"; goto back; }
        if (plat_ticks() - t > ASK_MS) { why = "nobody"; goto back; }
        if (wait_for(fd, 200, NULL)) { char c; int k = recv(fd, &c, 1, MSG_PEEK); if (k == 0 || (k < 0 && errno != EAGAIN && errno != EWOULDBLOCK)) goto back; usleep(50000); }        // the PC changed its mind
    }
    if (answer_ == 1) { why = "declined"; goto back; }
    int vol = answer_ - 2; plat_vol_get(vol, &v);
    if (!v.ready || !v.writable) { why = "stop"; fail(vol == VOL_CARD ? "There is no memory card." : "The board's storage can't be used."); goto end; }
    if (v.measured && v.free < share_need(vol, S.total, S.n)) { why = "stop"; fail("There isn't enough room."); goto end; }
    snprintf(dir, sizeof dir, "%s/" SH_DIR, v.root); if (plat_vol_hold(vol)) { mkdir(dir, 0775); plat_vol_let(vol); }
    snprintf(s, sizeof s, "yes\t%s\n", vol == VOL_CARD ? "card" : "board"); if (!say(fd, s)) goto back;
    SET(S.vol = vol); state(SH_GET); plat_share_fast(true);
    int total = S.n, i = 0, bad = 0;
    for (; i < total; i++) { SET(S.at = i); int r = one_file(fd, f + i, vol, dir, b); if (r < 0) break; bad += !r; snprintf(s, sizeof s, "%s\t%d\n", r ? "ok" : "bad", i); if (!say(fd, s) && i + 1 < total) { fail("The connection was lost."); break; } }
    plat_share_fast(false);
    if (plat_vol_hold(vol)) { plat_vol_measure(vol); plat_vol_let(vol); }
    if (S.songs) plat_vol_changed();
    if (i == total) { say(fd, "done\n"); if (bad) { snprintf(s, sizeof s, bad == 1 ? "1 file arrived damaged. Send it again." : "%d files arrived damaged. Send them again.", bad); SET(strcpy(S.msg, s)); } state(SH_DONE); }
    else if (stop_ && !shut()) { SET(strcpy(S.msg, "You stopped it.")); state(SH_FAIL); }
    else if (shut()) state(SH_READY);
    goto end;
back:
    state(SH_READY);
end:
    if (why && strcmp(why, "stop")) { snprintf(s, sizeof s, "no\t%s\n", why); say(fd, s); } else if (why) say(fd, "stop\n");
    shutdown(fd, SHUT_WR); for (uint32_t t = plat_ticks(); plat_ticks() - t < 1200;) { char j[512]; if (wait_for(fd, 50, NULL) && take(fd, b ? (char *)b : j, b ? PIECE : sizeof j) < 0) break; }     // reads what is still on its way, or the last words would get lost
    close(fd); if (h) BIG_FREE(h); if (f) BIG_FREE(f); if (b) BIG_FREE(b);
}
static void run(void)
{
    for (;;) {
        while (!open_) usleep(80000);
        if (!knock()) { hang(&door); hang(&bell); for (int i = 0; i < 10 && open_; i++) usleep(100000); continue; }          // the network isn't there yet
        state(SH_READY);
        while (open_) { int g = -1; wait_for(-1, 200, &g); if (ready_) { ready_ = false; if (S.state == SH_DONE || S.state == SH_FAIL) state(SH_READY); } if (g >= 0) visit(g); }
        hang(&door); hang(&bell); state(SH_OFF);
    }
}
void share_open(const char *name) { if (open_) return; share_clean_name(name, me, sizeof me); ready_ = stop_ = false; open_ = true; if (!made) made = plat_share_task(run); }
void share_close(void) { open_ = false; }
