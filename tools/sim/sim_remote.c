// Remote without a board: controllers live in memory, "ir n" in a script presses button n of a pretend remote, "two x y" and "one" put a second finger down and take it away.
#include "../../main/remote/remote.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
uint32_t sim_now(void); extern int sim_tx, sim_ty, sim_td; static rm_t c_[RM_MAX]; static struct { int n; ir_t c[RM_CODES]; } k_[RM_MAX]; static bool op, lis, fin, two_; static int tx2, ty2, state; static ir_t last; static uint32_t sent;
bool rm_load(int s, rm_t *c) { *c = c_[s]; return rm_sound(c); } void rm_save(int s, const rm_t *c) { c_[s] = *c; } int rm_load_codes(int s, ir_t *c) { memcpy(c, k_[s].c, k_[s].n * sizeof *c); return k_[s].n; }
void rm_save_codes(int s, const ir_t *c, int n) { if (n) memcpy(k_[s].c, c, n * sizeof *c); k_[s].n = n; } void rm_flush(void) {}
bool plat_ir_open(void) { op = !getenv("NOIR"); printf("ir open %d\n", op); return op; } void plat_ir_close(void) { op = false; puts("ir close"); } const char *plat_ir_problem(void) { return op ? NULL : "Infrared couldn't be started"; }
void plat_ir_listen(bool on) { lis = on; state = 0; } int plat_ir_heard(ir_t *o) { int s = state; if (s == 1) *o = last; state = 0; return s; }
void plat_ir_press(const ir_t *c) { uint16_t us[IR_MAX]; int n = ir_unpack(c, us); unsigned v = 0; for (int i = 0; i < 8; i++) v = v << 1 | (us[3 + 32 + i * 2] > 1000); printf("send %s #%u (%d)\n", ir_name(c), v, n); sent++; } void plat_ir_release(void) {} uint32_t plat_ir_sent(void) { return sent; }
void sim_ir(int num) { if (!op || !lis) { printf("ir %d: nobody listens\n", num); return; } uint16_t us[80]; int n = 0; us[n++] = 9000; us[n++] = 4500; for (int i = 0; i < 32; i++) { us[n++] = 560 + rand() % 60; us[n++] = (i >= 16 && i < 24 ? num >> (23 - i) & 1 : i & 1) ? 1690 : 560; } us[n++] = 560; if (num < 0) n = 40; ir_t c; if (num >= 0 && ir_pack(us, n, &c)) { last = c; state = 1; } else state = -1; }
void sim_two(bool on, int x, int y) { two_ = on; tx2 = x; ty2 = y; }
void plat_fingers(bool on) { fin = on; } int plat_fingers_get(finger_t *o, int max) { int n = 0; if (!fin) return 0; if (sim_td && n < max) o[n++] = (finger_t){ 1, sim_tx, sim_ty }; if (two_ && n < max) o[n++] = (finger_t){ 2, tx2, ty2 }; return n; }
