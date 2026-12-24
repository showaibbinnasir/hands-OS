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
    for (int i = 0; i < n; i++) {
        float m = 0;
        if (!(i & 1)) { rng = rng * 1664525u + 1013904223u; held = ((int32_t)rng >> 16) * (1.f / 32768); }       // the games were tuned for noise at half this rate
        for (int k = 0; k < 8; k++) {
            voice_t *s = &v[k]; if (s->left <= 0) continue;
            s->ph += s->f; if (s->ph >= 1) s->ph -= 1;
            m += ((s->ph < .5f ? 1 : -1) * (1 - s->nz) + held * s->nz) * s->v; s->f += s->df; s->v -= s->dv; s->left--;
        }
        m *= .6f; m = m / (1 + fabsf(m) * .35f);
        float x = m * 30000 + out[i * 2]; int y = x > 32767 ? 32767 : x < -32768 ? -32768 : (int)x;
        out[i * 2] = out[i * 2 + 1] = y;
    }
}
