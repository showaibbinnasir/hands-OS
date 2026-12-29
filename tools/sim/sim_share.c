// Share on a PC: the same network code in a thread. With SHARE=1 other programs can find the simulator and send it files.
#include "../../main/share/share.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
static pthread_t ui_; static pthread_t ui_thread(void) { return ui_; } __attribute__((constructor)) static void c0(void) { ui_ = pthread_self(); }
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER; static void (*go)(void); static void *th(void *u) { go(); return u; }
bool plat_share_task(void (*fn)(void)) { if (!getenv("SHARE")) return true; go = fn; pthread_t p; return !pthread_create(&p, NULL, th, NULL); }
#include <unistd.h>
void plat_share_lock(void) { static int slow = -1; if (slow < 0) slow = getenv("SLOW") ? atoi(getenv("SLOW")) : 0; if (slow && !pthread_equal(pthread_self(), ui_thread())) usleep(slow); pthread_mutex_lock(&m); } void plat_share_unlock(void) { pthread_mutex_unlock(&m); }
void plat_share_fast(bool on) { printf("FAST %d\n", on); } void plat_share_name(char *o, int n) { snprintf(o, n, "hands OS 4F2A"); }
