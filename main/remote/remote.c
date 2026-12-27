#include "remote.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const struct { uint8_t n, acts; uint8_t s[3][2]; } K[W_N] = {
    [W_PAD] = { 2, 5, { { 3, 3 }, { 4, 4 } } }, [W_BTN] = { 3, 1, { { 1, 1 }, { 2, 1 }, { 2, 2 } } }, [W_NUM] = { 1, 10, { { 3, 4 } } }, [W_SWITCH] = { 1, 2, { { 2, 1 } } },
    [W_STICK] = { 2, 0, { { 3, 3 }, { 4, 4 } } }, [W_SLIDE] = { 3, 0, { { 4, 1 }, { 6, 1 }, { 1, 4 } } }, [W_VALUE] = { 2, 0, { { 2, 1 }, { 3, 2 } } } };
int rm_sizes(int t) { return K[t].n; }
int rm_acts(int t) { return K[t].acts; }
void rm_size(const rm_part_t *p, int *w, int *h) { int s = p->size < K[p->type].n ? p->size : 0; *w = K[p->type].s[s][0]; *h = K[p->type].s[s][1]; }
const char *rm_act(const rm_part_t *p, int i)
{
    static const char *const PAD[] = { "Up", "Down", "Left", "Right", "OK" }, *const SW[] = { "On", "Off" }, *const D[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "0" };
    return p->type == W_PAD ? PAD[i] : p->type == W_SWITCH ? SW[i] : p->type == W_NUM ? D[i] : p->name[0] ? p->name : "Button";
}
bool rm_works(int link, int t) { return link != L_IR || K[t].acts; }
bool rm_fits(const rm_t *c, int skip, const rm_part_t *p)
{
    int w, h; rm_size(p, &w, &h); if (p->x + w > GW || p->y + h > GH) return false;
    for (int i = 0; i < c->n; i++) if (i != skip) { int a, b; const rm_part_t *q = c->p + i; rm_size(q, &a, &b); if (p->x < q->x + a && q->x < p->x + w && p->y < q->y + b && q->y < p->y + h) return false; }
    return true;
}
bool rm_place(const rm_t *c, int skip, rm_part_t *p)
{
    int best = 1 << 20, bx = 0, by = 0; rm_part_t q = *p;
    for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) { q.x = x; q.y = y; int d = (x - p->x) * (x - p->x) + (y - p->y) * (y - p->y); if (d < best && rm_fits(c, skip, &q)) { best = d; bx = x; by = y; } }
    if (best == 1 << 20) return false;
    p->x = bx; p->y = by; return true;
}
bool rm_sound(const rm_t *c)
{
    if (c->used != 1 || c->link >= L_N || c->n > RM_PARTS || memchr(c->name, 0, sizeof c->name) == NULL) return false;
    for (int i = 0; i < c->n; i++) { const rm_part_t *p = c->p + i; int w, h; if (p->type >= W_N || !memchr(p->name, 0, sizeof p->name)) return false; rm_size(p, &w, &h); if (p->x + w > GW || p->y + h > GH || p->col > 4) return false; for (int k = 0; k < ACTS; k++) if (p->code[k] > RM_CODES) return false; }
    return true;
}
void rm_tidy(rm_t *c, ir_t *codes, int *n)
{
    int to = 0; uint8_t map[RM_CODES + 1] = { 0 };
    for (int k = 1; k <= *n; k++) { bool used = false; for (int i = 0; i < c->n && !used; i++) for (int a = 0; a < ACTS; a++) used |= c->p[i].code[a] == k; if (used) { if (to != k - 1) codes[to] = codes[k - 1]; map[k] = ++to; } }
    for (int i = 0; i < c->n; i++) for (int a = 0; a < ACTS; a++) c->p[i].code[a] = map[c->p[i].code[a]];
    *n = to;
}
/* ---- ready-made ones: type, x, y, size, color, icon, name ---- */
typedef struct { uint8_t t, x, y, s, c, i; const char *n; } tp_t;
static const struct { const char *name; uint8_t icon; tp_t p[12]; } TP[L_N][3] = {
    [L_IR] = { { "Empty", 0, { { W_N } } },
        { "TV", 1, { { W_BTN, 0, 0, 2, 4, 1, "Power" }, { W_BTN, 0, 3, 1, 2, 2, "Source" }, { W_BTN, 0, 5, 1, 2, 5, "Mute" }, { W_PAD, 2, 0, 1, 0, 0, "" }, { W_BTN, 2, 5, 1, 2, 7, "Back" }, { W_BTN, 4, 5, 1, 2, 6, "Home" }, { W_BTN, 7, 0, 1, 3, 3, "Volume +" }, { W_BTN, 7, 1, 1, 3, 4, "Volume -" }, { W_BTN, 7, 3, 1, 3, 9, "Channel +" }, { W_BTN, 7, 4, 1, 3, 10, "Channel -" }, { W_NUM, 9, 0, 0, 1, 0, "" }, { W_N } } },
        { "Lights", 2, { { W_SWITCH, 1, 1, 0, 0, 0, "" }, { W_BTN, 1, 3, 2, 0, 11, "Brighter" }, { W_BTN, 4, 3, 2, 2, 12, "Darker" }, { W_BTN, 7, 0, 2, 4, 0, "Red" }, { W_BTN, 9, 0, 2, 3, 0, "Blue" }, { W_BTN, 7, 2, 2, 1, 0, "White" }, { W_BTN, 9, 2, 2, 0, 0, "Yellow" }, { W_BTN, 7, 4, 1, 2, 0, "Fade" }, { W_BTN, 9, 4, 1, 2, 0, "Flash" }, { W_N } } } },
    [L_RF] = { { "Empty", 0, { { W_N } } },
        { "RC car", 3, { { W_STICK, 0, 1, 1, 0, 0, "Steer" }, { W_STICK, 8, 1, 1, 3, 0, "Speed" }, { W_BTN, 5, 4, 2, 4, 13, "Horn" }, { W_SWITCH, 5, 2, 0, 0, 0, "Lights" }, { W_VALUE, 5, 0, 0, 2, 0, "Battery" }, { W_N } } },
        { "Robot arm", 4, { { W_SLIDE, 0, 0, 1, 0, 0, "Turn" }, { W_SLIDE, 0, 2, 1, 3, 0, "Reach" }, { W_SLIDE, 0, 4, 1, 4, 0, "Lift" }, { W_BTN, 8, 1, 2, 1, 0, "Grab" }, { W_BTN, 8, 3, 2, 2, 0, "Let go" }, { W_N } } } } };
static const char *const KIND[3] = { "Empty", "", "" };
const char *rm_template_name(int l, int k) { l = l == L_IR ? L_IR : L_RF; return TP[l][k].name ? TP[l][k].name : KIND[k]; }
void rm_template(rm_t *c, int link, int k)
{
    int l = link == L_IR ? L_IR : L_RF; memset(c, 0, sizeof *c); c->used = 1; c->link = link; c->icon = TP[l][k].icon; snprintf(c->name, sizeof c->name, "%s", k ? TP[l][k].name : "My controller");
    for (const tp_t *t = TP[l][k].p; t->t != W_N && c->n < RM_PARTS; t++) { rm_part_t *p = c->p + c->n++; p->type = t->t; p->x = t->x; p->y = t->y; p->size = t->s; p->col = t->c; p->icon = t->i; snprintf(p->name, sizeof p->name, "%s", t->n); }
}

/* ================================================================ infrared */
static bool near(int a, int b, int pct) { return abs(a - b) * 100 <= b * pct; }
bool ir_pack(const uint16_t *us, int n, ir_t *o)
{
    if (n % 2 == 0) n--;                                    // a signal ends with "on"; the silence after it isn't part of it
    if (n < 11 || n > IR_MAX) return false;
    uint32_t sum[IR_TAB] = { 0 }; int cnt[IR_TAB] = { 0 }; memset(o, 0, sizeof *o);
    // receivers stretch "on" and shorten "off" a little, so the two are kept apart
    int side[IR_TAB];
    for (int i = 0; i < n; i++) {
        int best = -1, bd = 1 << 20; for (int k = 0; k < o->ntab; k++) { int m = sum[k] / cnt[k], d = abs(m - us[i]), lim = m / 5 > 130 ? m / 5 : 130; if (side[k] == (i & 1) && d <= lim && d < bd) { bd = d; best = k; } }
        if (us[i] < 60) return false;
        if (best < 0) { if (o->ntab == IR_TAB) return false; best = o->ntab++; side[best] = i & 1; }
        sum[best] += us[i]; cnt[best]++; o->nib[i / 2] |= best << (i & 1 ? 4 : 0);
    }
    for (int k = 0; k < o->ntab; k++) o->tab[k] = sum[k] / cnt[k];
    o->n = n;
    int a = us[0], b = us[1];
    if (near(a, 9000, 15) && near(b, 4500, 15) && n == 67) o->kind = IR_NEC;
    else if (near(a, 4500, 15) && near(b, 4500, 15) && n == 67) o->kind = IR_SAMSUNG;
    else if (near(a, 2400, 15) && near(b, 600, 30) && n >= 25 && n <= 41) o->kind = IR_SONY;
    else if (near(a, 2666, 12) && near(b, 889, 20)) o->kind = IR_RC6;
    else if (near(a, 3450, 12) && near(b, 1720, 15) && n == 99) o->kind = IR_PANASONIC;
    else if (n < 30) { bool all = true; for (int i = 0; i < n; i++) all &= near(us[i], 889, 25) || near(us[i], 1778, 20); if (all) o->kind = IR_RC5; }
    return true;
}
int ir_unpack(const ir_t *c, uint16_t *us) { int n = c->n > IR_MAX ? 0 : c->n; for (int i = 0; i < n; i++) { int k = c->nib[i / 2] >> (i & 1 ? 4 : 0) & 15; us[i] = k < IR_TAB ? c->tab[k] : 0; } return n; }
const char *ir_name(const ir_t *c) { static const char *const N[] = { "Learned", "NEC", "Samsung", "Sony", "Philips RC5", "Philips RC6", "Panasonic" }; return N[c->kind <= IR_PANASONIC ? c->kind : 0]; }
int ir_again(const ir_t *c, uint16_t *us) { if (c->kind != IR_NEC) return ir_unpack(c, us); us[0] = 9000; us[1] = 2250; us[2] = 560; return 3; }
int ir_hz(const ir_t *c) { return c->kind == IR_SONY ? 40000 : c->kind == IR_RC5 || c->kind == IR_RC6 ? 36000 : 38000; }
int ir_times(const ir_t *c) { return c->kind == IR_SONY ? 3 : 1; }
int ir_period(const ir_t *c) { uint32_t t = 0; uint16_t us[IR_MAX]; int n = ir_unpack(c, us); for (int i = 0; i < n; i++) t += us[i]; int ms = t / 1000 + 20; return c->kind == IR_SONY ? 45 : ms > 108 ? ms : 108; }
