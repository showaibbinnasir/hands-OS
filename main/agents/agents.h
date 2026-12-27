// Agents: what the AI agents on the PC are doing, and the one request that waits for an answer. Plain C, shared by the board and the simulator.
// The PC helper talks over the USB cable in short lines; docs are in tools/agents/PROTOCOL.md. Nothing here ever answers "yes" by itself.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define AG_SES 8
#define AG_LOG 30
#define AG_BODY 6000
enum { AS_WORKING, AS_WAITING, AS_DONE };
enum { AR_LOOK, AR_ACT, AR_RISKY };                                   // only reads / changes something / could do harm: has to be held
enum { AE_YES, AE_NO, AE_PC, AE_TIME, AE_GONE };                      // how a request ended: approved, refused, passed to or answered on the PC, too late, the agent stopped asking
typedef struct { char id[12], agent[20], project[40], line[96]; uint8_t state; uint32_t since; } ag_ses_t;
typedef struct { char id[12], agent[20], project[40], title[48], why[96]; uint8_t risk, answer; bool cut, diff, ready; uint32_t until; int total, len; } ag_req_t;    // answer: 0, or 'y' 'n' 'p' on its way. ready: every letter arrived
typedef struct { char agent[20], project[40], title[48], head[88]; uint8_t risk, how; uint32_t at; } ag_log_t;     // at: ms
typedef struct { uint32_t rev; bool linked; char pc[32]; int nses, queued; ag_ses_t ses[AG_SES]; ag_req_t req; } ag_t;
void ag_init(uint32_t boot);
void ag_feed(const char *p, int n);           // bytes from the cable, in any pieces
void ag_step(void);                           // several times a second: repeats answers, notices a pulled cable
void ag_get(ag_t *o);
uint32_t ag_rev(void);                        // cheap look for changes
int  ag_body(const char *id, char *o, size_t n);     // the full text of the request; -1 when it's a different one now
bool ag_answer(const char *id, char a);       // 'y', 'n' or 'p' (let me do it on the PC). False when this request is over, or may not be approved here
int  ag_log(ag_log_t *o, int max);            // newest first
bool ag_ended(char *title, int *how);         // once for every request that ended
/* a small bell */
void chime_ring(int kind);                    // 0: please look, 1: careful, 2: done
bool chime_on(void);
void chime_mix(int16_t *stereo, int n, int hz);
/* from plat_agents.c or the simulator */
void ag_lock(void); void ag_unlock(void);
void ag_send(const char *line, int n);
uint32_t ag_ms(void);
