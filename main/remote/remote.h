// Remote: controllers people design themselves. A part (arrows, joystick, button...) only knows that it was used; the controller's connection decides what goes out.
// Plain C, shared by the board and the simulator.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define RM_MAX 7            // controllers
#define RM_PARTS 16         // parts on one controller
#define RM_CODES 48         // learned signals of one controller
#define GW 12               // the grid the parts sit on
#define GH 6
enum { L_IR, L_RF, L_BT, L_WIFI, L_N };
enum { W_PAD, W_BTN, W_NUM, W_SWITCH, W_STICK, W_SLIDE, W_VALUE, W_N };
#define ACTS 12
typedef struct { uint8_t type, x, y, size, col, icon; char name[14]; uint8_t code[ACTS]; } rm_part_t;       // code: number of the learned signal of each action, from 1. 0: none yet
typedef struct { uint8_t used, link, n, icon; char name[24]; rm_part_t p[RM_PARTS]; } rm_t;
#define IR_TAB 12
#define IR_MAX 400          // lengths in one signal
typedef struct { uint8_t kind, ntab; uint16_t n, tab[IR_TAB]; uint8_t nib[IR_MAX / 2]; } ir_t;      // on, off, on... in microseconds: every length is one of at most 12, so it takes half a byte
enum { IR_OTHER, IR_NEC, IR_SAMSUNG, IR_SONY, IR_RC5, IR_RC6, IR_PANASONIC };

void rm_size(const rm_part_t *p, int *w, int *h);
int  rm_sizes(int type);                                   // how many sizes it comes in
int  rm_acts(int type);                                    // how many things it can send
const char *rm_act(const rm_part_t *p, int i);
bool rm_fits(const rm_t *c, int skip, const rm_part_t *p); // free, and on the grid
bool rm_place(const rm_t *c, int skip, rm_part_t *p);      // moves it to the nearest free place. False: no room
bool rm_works(int link, int type);                         // can this connection use this part?
void rm_template(rm_t *c, int link, int k);                // k: 0 empty, 1, 2: ready-made ones
const char *rm_template_name(int link, int k);
void rm_tidy(rm_t *c, ir_t *codes, int *n);                // forgets signals that no part uses any more
bool rm_sound(const rm_t *c);                              // what came out of the storage makes sense

bool ir_pack(const uint16_t *us, int n, ir_t *o);          // false: too messy or too long to be a remote
int  ir_unpack(const ir_t *c, uint16_t *us);
const char *ir_name(const ir_t *c);
int  ir_again(const ir_t *c, uint16_t *us);                // what a real remote sends while the button stays down
int  ir_hz(const ir_t *c);                                 // carrier
int  ir_times(const ir_t *c);                              // how often one press is sent
int  ir_period(const ir_t *c);                             // from start to start, ms

/* hardware: plat_remote.c or the simulator */
bool rm_load(int slot, rm_t *c); void rm_save(int slot, const rm_t *c);
int  rm_load_codes(int slot, ir_t *c); void rm_save_codes(int slot, const ir_t *c, int n);
void rm_flush(void);                                       // writes at once what is still waiting to be saved
bool plat_ir_open(void); void plat_ir_close(void); const char *plat_ir_problem(void);
void plat_ir_listen(bool on); int plat_ir_heard(ir_t *o);  // 0 nothing yet, 1 a signal, -1 something that isn't clear
void plat_ir_press(const ir_t *c); void plat_ir_release(void); uint32_t plat_ir_sent(void);
typedef struct { int id, x, y; } finger_t;
void plat_fingers(bool on); int plat_fingers_get(finger_t *o, int max);    // every finger on the glass, while on
