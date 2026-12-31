// The list of games, their sound, and tidying up after them. Shared by the board and the simulator.
#include "../games.h"
#include "names.h"
#include "platform.h"
void td_run(void); void ttt_run(void); void fighter_run(void); void cricket_run(void); void chess_run(void); void shooter_run(void); void jungle_run(void);
#define P(n) extern const uint8_t _binary_##n##_jpg_start[], _binary_##n##_jpg_end[];
P(g_tower) P(g_cricket) P(g_brawlers) P(g_starfall) P(g_hollowroot) P(g_chess) P(g_ttt)
#define A(n) _binary_##n##_jpg_start, _binary_##n##_jpg_end
const game_t GAME[NGAME] = {
    { "Iron Bastion", "Tower defence, 62 levels", td_run, true, A(g_tower) },
    { "Touch Cricket", "Bat, bowl and set your field", cricket_run, true, A(g_cricket) },
    { "Brawlers '87", "One-on-one fighting, 14 rivals", fighter_run, false, A(g_brawlers) },
    { "Starfall", "Space shooter, five sectors", shooter_run, true, A(g_starfall) },
    { "Hollowroot", "Survive the jungle at night", jungle_run, true, A(g_hollowroot) },
    { "Chess", "Six levels, from easy to master", chess_run, true, A(g_chess) },
    { "Tic-Tac-Toe", "Against the board or a friend", ttt_run, false, A(g_ttt) },
};
static void **keep[24]; static int nkeep;
void game_keep(void **p) { for (int i = 0; i < nkeep; i++) if (keep[i] == p) return; if (nkeep < 24) keep[nkeep++] = p; }
void game_take_back(void) { for (int i = 0; i < nkeep; i++) { free(*keep[i]); *keep[i] = NULL; } nkeep = 0; }

/* ---- eight voices, each a sliding tone with some noise mixed in ---- */
typedef struct { float f0, f1, noise, vol; int ms; } req_t;
static req_t q[32]; static volatile uint32_t qh, qt; static volatile bool on;      // written by the game, read by the speaker
typedef struct { float ph, f, df, nz, v, dv; int left; } voice_t;
void snd_play(float f0, float f1, int ms, float noise, float vol)
{
    if (ms <= 0 || qh - qt >= 32) return;
    q[qh & 31] = (req_t){ f0, f1, noise, vol, ms }; __sync_synchronize(); qh++;
}
/* ---- recordings, beside the eight tones. They belong to the app; the speaker only reads them ---- */
typedef struct { const int16_t *p; int n, i; float at, step, vol; int hz;       // at: between sample i and the next. One number for both would drift in long recordings
    bool loop; volatile bool on; } clip_t;
static clip_t clip[4]; static volatile bool mixing;
#ifdef ESP_PLATFORM
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#define NAP() vTaskDelay(1)
#else
#define NAP() ((void)0)
#endif
static void clip_off(clip_t *c) { c->on = false; __sync_synchronize(); while (mixing) NAP(); }       // the speaker works in another task: it must have let go before the memory is
void snd_clip_stop(const int16_t *p) { for (int i = 0; i < 4; i++) if (clip[i].on && (!p || clip[i].p == p)) clip_off(&clip[i]); }
void snd_clip(const int16_t *p, int n, int hz, float vol, bool loop)
{
    snd_clip_stop(p); int b = 0; float most = -1;
    for (int i = 0; i < 4; i++) { if (!clip[i].on) { b = i; break; } float d = clip[i].loop ? 0 : clip[i].i / (float)clip[i].n; if (d > most) { most = d; b = i; } }       // all four busy: the one closest to its end makes room
    clip_off(&clip[b]); clip[b] = (clip_t){ p, n, 0, 0, 0, vol, hz, loop, false }; __sync_synchronize(); clip[b].on = true;
}
float snd_clip_at(const int16_t *p) { for (int i = 0; i < 4; i++) if (clip[i].on && clip[i].p == p) return clip[i].i / (float)clip[i].hz; return -1; }
void game_snd_run(bool r) { if (r) qt = qh; on = r; }
bool game_snd_on(void) { return on; }
void game_snd_mix(int16_t *out, int n, int hz)
{
    static voice_t v[8]; static uint32_t rng = 12345; static float held;
    while (qt != qh) {
        req_t r = q[qt & 31]; __sync_synchronize(); qt++;
        int b = 0, c = (int)((int64_t)hz * r.ms / 1000); for (int i = 1; i < 8; i++) if (v[i].left < v[b].left) b = i;
        if (c > 0) v[b] = (voice_t){ 0, r.f0 / hz, (r.f1 - r.f0) / hz / c, r.noise, r.vol, r.vol / c, c };
    }
    mixing = true; __sync_synchronize();
    for (int k = 0; k < 4; k++) clip[k].step = clip[k].hz / (float)hz;
    for (int i = 0; i < n; i++) {
        float m = 0, c = 0;
        if (!(i & 1)) { rng = rng * 1664525u + 1013904223u; held = ((int32_t)rng >> 16) * (1.f / 32768); }       // the games were tuned for noise at half this rate
        for (int k = 0; k < 8; k++) {
            voice_t *s = &v[k]; if (s->left <= 0) continue;
            s->ph += s->f; if (s->ph >= 1) s->ph -= 1;
            m += ((s->ph < .5f ? 1 : -1) * (1 - s->nz) + held * s->nz) * s->v; s->f += s->df; s->v -= s->dv; s->left--;
        }
        for (int k = 0; k < 4; k++) {
            clip_t *s = &clip[k]; if (!s->on) continue;
            int a = s->i, b = a + 1 < s->n ? a + 1 : s->loop ? 0 : a; c += (s->p[a] + (s->p[b] - s->p[a]) * s->at) * s->vol;
            s->at += s->step; int go = (int)s->at; s->at -= go; s->i += go; if (s->i >= s->n) { if (s->loop) s->i %= s->n; else s->on = false; }
        }
        m *= .6f; m = m / (1 + fabsf(m) * .35f);
        float x = m * 30000 + c + out[i * 2]; int y = x > 32767 ? 32767 : x < -32768 ? -32768 : (int)x;
        out[i * 2] = out[i * 2 + 1] = y;
    }
    __sync_synchronize(); mixing = false;
}
