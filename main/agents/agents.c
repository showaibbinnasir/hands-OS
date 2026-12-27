// The cable's language: "@HX1 <number> <command> <fields> *<crc32>\n". Fields are percent-encoded, so a line never contains a space or a line break of its own.
// The board's own log shares the cable. Anything that isn't a complete line with the right check number is ignored, and the other side repeats itself.
#include "agents.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define LINE 1500
#define SILENT 7000
static ag_t A; static char body[AG_BODY + 1]; static uint32_t boot_, heard, again, want_crc; static char ln[LINE]; static int nl; static bool skip;
static ag_log_t L[AG_LOG]; static int nlog; static struct { bool on; char title[48]; int how; } fin;
static uint32_t crc32(const void *v, int n) { const uint8_t *p = v; uint32_t c = ~0u; while (n--) { c ^= *p++; for (int i = 0; i < 8; i++) c = c >> 1 ^ (0xEDB88320u & -(c & 1)); } return ~c; }
static void say(const char *s) { char b[120]; uint32_t c = crc32(s, strlen(s)); int n = snprintf(b, sizeof b, "\n@%s *%08x\n", s, (unsigned)c); ag_send(b, n); }       // the first line break ends whatever the log was writing
static int hexv(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
static void undo(char *s) { char *o = s; for (; *s; s++) { if (*s == '%' && hexv(s[1]) >= 0 && hexv(s[2]) >= 0) { char c = hexv(s[1]) << 4 | hexv(s[2]); if (c) *o++ = c; s += 2; } else *o++ = *s; } *o = 0; }
static void put(char *d, size_t n, const char *s) { snprintf(d, n, "%s", s); }
static void over(int how)                     // the request is finished; it goes to the history
{
    ag_req_t *r = &A.req; if (!r->id[0]) return;
    if (r->ready) {
        memmove(L + 1, L, sizeof L - sizeof *L); if (nlog < AG_LOG) nlog++;
        ag_log_t *g = L; put(g->agent, sizeof g->agent, r->agent); put(g->project, sizeof g->project, r->project); put(g->title, sizeof g->title, r->title); g->risk = r->risk; g->how = how; g->at = ag_ms();
        int k = 0; while (k < (int)sizeof g->head - 1 && body[k]) { g->head[k] = body[k] < ' ' ? ' ' : body[k]; k++; } g->head[k] = 0;
        fin.on = true; fin.how = how; put(fin.title, sizeof fin.title, r->title);
    }
    memset(r, 0, sizeof *r); memset(body, 0, sizeof body); A.rev++;
}
static void line(char *s, int n)
{
    char *star = n > 10 ? s + n - 10 : s; if (n < 16 || memcmp(s, "HX1 ", 4) || memcmp(star, " *", 2)) return;
    if (crc32(s, star - s) != strtoul(star + 2, NULL, 16)) return;
    *star = 0;
    char *f[14] = { 0 }; int nf = 0; for (char *p = s + 4; nf < 14; ) { f[nf++] = p; p = strchr(p, ' '); if (!p) break; *p++ = 0; }
    if (nf < 2) return;
    for (int i = 0; i < nf; i++) undo(f[i]);
    char *num = f[0], c = f[1][0], b[64]; char **a = f + 2; int na = nf - 2; bool fresh = !A.linked;
    heard = ag_ms(); if (fresh) { A.linked = true; A.rev++; }
    if (c == 'H' && na >= 2) { int q = atoi(a[1]); if (strcmp(A.pc, a[0]) || A.queued != q) { put(A.pc, sizeof A.pc, a[0]); A.queued = q; A.rev++; } }
    else if (c == 'Z') { over(AE_GONE); A.nses = 0; A.rev++; }
    else if (c == 'S' && na >= 6) {
        int i = 0; while (i < A.nses && strcmp(A.ses[i].id, a[0])) i++;
        if (i == A.nses) { if (A.nses == AG_SES) { int old = 0; for (int k = 1; k < AG_SES; k++) if ((int32_t)(A.ses[k].since - A.ses[old].since) < 0) old = k; memmove(A.ses + old, A.ses + old + 1, (AG_SES - 1 - old) * sizeof *A.ses); A.nses--; } i = A.nses++; }
        ag_ses_t *q = A.ses + i; put(q->id, sizeof q->id, a[0]); put(q->agent, sizeof q->agent, a[1]); put(q->project, sizeof q->project, a[2]); q->state = atoi(a[3]) > AS_DONE ? AS_DONE : atoi(a[3]); put(q->line, sizeof q->line, a[4]); q->since = heard - 1000u * (uint32_t)atoi(a[5]); A.rev++;
    } else if (c == 'X' && na >= 1) { for (int i = 0; i < A.nses; i++) if (!strcmp(A.ses[i].id, a[0])) { memmove(A.ses + i, A.ses + i + 1, (A.nses - 1 - i) * sizeof *A.ses); A.nses--; A.rev++; break; } }
    else if (c == 'R' && na >= 10) {
        if (strcmp(A.req.id, a[0])) {
            over(AE_GONE); ag_req_t *r = &A.req; put(r->id, sizeof r->id, a[0]); put(r->agent, sizeof r->agent, a[1]); put(r->project, sizeof r->project, a[2]); put(r->title, sizeof r->title, a[3]); put(r->why, sizeof r->why, a[4]);
            int k = atoi(a[5]); r->risk = k < 0 || k > AR_RISKY ? AR_RISKY : k; r->until = heard + 1000u * (uint32_t)atoi(a[6]); r->cut = strchr(a[7], 'c') != NULL; r->diff = strchr(a[7], 'd') != NULL; r->total = atoi(a[8]); want_crc = strtoul(a[9], NULL, 16);
            if (r->total < 1 || r->total > AG_BODY) memset(r, 0, sizeof *r);
        }
    } else if (c == 'B' && na >= 3) {
        ag_req_t *r = &A.req; int at = atoi(a[1]), k = strlen(a[2]);
        if (!strcmp(r->id, a[0]) && !r->ready && at == r->len && at + k <= r->total) { memcpy(body + at, a[2], k); r->len += k; body[r->len] = 0; if (r->len == r->total) { if (crc32(body, r->len) == want_crc) { r->ready = true; A.rev++; } else r->len = 0; } }
    } else if (c == 'C' && na >= 2) { if (A.req.id[0] && !strcmp(A.req.id, a[0])) { int h = atoi(a[1]); over(h < 0 || h > AE_GONE ? AE_GONE : h); } }
    snprintf(b, sizeof b, "HX1 %.10s k %08x", num, (unsigned)boot_); say(b);       // got it
}
void ag_init(uint32_t boot) { boot_ = boot; }
void ag_feed(const char *p, int n)
{
    ag_lock();
    while (n--) { char c = *p++; if (c == '@') { nl = 0; skip = false; } else if (c == '\n' || c == '\r') { if (nl && !skip) { ln[nl] = 0; line(ln, nl); } nl = 0; skip = true; } else if (!skip) { if (nl < LINE - 1) ln[nl++] = c; else skip = true; } }
    ag_unlock();
}
static void repeat(void) { char b[48]; snprintf(b, sizeof b, "HX1 0 a %.11s %c", A.req.id, A.req.answer); say(b); again = ag_ms(); }
void ag_step(void)
{
    ag_lock(); uint32_t t = ag_ms();
    if (A.linked && t - heard > SILENT) { over(AE_GONE); A.linked = false; A.nses = A.queued = 0; A.rev++; }
    if (A.req.answer && t - again > 400) repeat();
    if (A.req.id[0] && !A.req.answer && (int32_t)(t - A.req.until) > 3000) over(AE_TIME);        // the PC normally says so itself
    ag_unlock();
}
void ag_get(ag_t *o) { ag_lock(); *o = A; ag_unlock(); }
uint32_t ag_rev(void) { return A.rev; }
int ag_body(const char *id, char *o, size_t n) { ag_lock(); int k = -1; if (A.req.ready && !strcmp(id, A.req.id)) { k = A.req.len < (int)n - 1 ? A.req.len : (int)n - 1; memcpy(o, body, k); o[k] = 0; } ag_unlock(); return k; }
bool ag_answer(const char *id, char a)
{
    ag_lock(); ag_req_t *r = &A.req; bool ok = r->ready && !r->answer && !strcmp(id, r->id) && (int32_t)(ag_ms() - r->until) < 0 && (a == 'n' || a == 'p' || (a == 'y' && !r->cut));
    if (ok) { r->answer = a; A.rev++; repeat(); }
    ag_unlock(); return ok;
}
int ag_log(ag_log_t *o, int max) { ag_lock(); int n = nlog < max ? nlog : max; memcpy(o, L, n * sizeof *o); ag_unlock(); return n; }
bool ag_ended(char *title, int *how) { ag_lock(); bool on = fin.on; if (on) { strcpy(title, fin.title); *how = fin.how; fin.on = false; } ag_unlock(); return on; }

/* ---- the bell: a few soft tones, made on the spot ---- */
static volatile int ring_ = -1; static int cur_ = -1; static float t_;
static const struct { float at, hz; } N[3][3] = { { { 0, 784 }, { .13f, 1047 }, { 9, 0 } }, { { 0, 659 }, { .17f, 523 }, { .34f, 659 } }, { { 0, 1047 }, { 9, 0 }, { 9, 0 } } };
void chime_ring(int k) { ring_ = k < 0 ? 0 : k > 2 ? 2 : k; }
bool chime_on(void) { return ring_ >= 0 || cur_ >= 0; }
void chime_mix(int16_t *s, int n, int hz)
{
    int r = ring_; if (r >= 0) { ring_ = -1; cur_ = r; t_ = 0; } if (cur_ < 0) return;
    for (int i = 0; i < n; i++, t_ += 1.f / hz) {
        float v = 0; for (int k = 0; k < 3; k++) { float u = t_ - N[cur_][k].at; if (u < 0 || u > .8f) continue; float e = (u < .006f ? u / .006f : 1) * expf(-u * 6.5f), w = 6.2831853f * N[cur_][k].hz * u; v += e * (sinf(w) + .25f * sinf(2 * w)); }
        int q = (int)(v * 6500); for (int k = 0; k < 2; k++) { int x = s[i * 2 + k] + q; s[i * 2 + k] = x > 32767 ? 32767 : x < -32768 ? -32768 : x; }
    }
    if (t_ > 1.2f) cur_ = -1;
}
