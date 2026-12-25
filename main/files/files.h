// Looking into folders and files. Plain C on top of the usual file calls, shared by the board and the simulator.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#define NVOL 2
enum { VOL_BOARD, VOL_CARD };
enum { K_FOLDER, K_SONG, K_PICTURE, K_TEXT, K_VIDEO, K_ARCHIVE, K_OTHER };
#define FILES_MAX 500
#define NAME_MAX_ 160
typedef struct { char name[NAME_MAX_]; uint32_t size, when; uint8_t kind; } file_t;         // when: seconds since 1970, 0 if not known
typedef struct { bool ready, writable, measured, problem; const char *name, *root; uint64_t total, free; } vol_t;

int  files_list(const char *dir, file_t **out, int *total);        // folders first, then by name; -1 when the folder can't be read. *out: free with files_free
void files_free(void *p);
int  files_kind(const char *name);
char *files_text(const char *path, bool *cut);                     // the first part of a text file, cleaned up for the screen; free with files_free
const char *files_name_problem(const char *name);                  // why a name can't be used, or NULL
bool files_rename(const char *from, const char *to);               // false: errno says why
bool files_delete(const char *path, bool folder);                  // a folder goes with everything in it
bool files_mkdir(const char *path);
bool pic_file(const char *path, uint16_t *out, int *w, int *h);    // media/cover.c: fits a picture into 800x480 RGB565, black around it; w, h: its real size

/* implemented by plat_music.c on the board and by sim/ on a PC */
void plat_vol_get(int v, vol_t *o);
bool plat_vol_hold(int v);                                         // while held, the card won't be let go. false: it isn't there
void plat_vol_let(int v);
void plat_vol_measure(int v);                                      // slow; hold it first
void plat_vol_changed(void);                                       // files were changed: look for songs again
