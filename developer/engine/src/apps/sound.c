// Recordings for apps: MP3 or WAV from the package, unpacked once into plain sound that the speaker mixes in (games/games.c).
// The music player decodes in another task at the same time and keeps its scratch memory in one shared place, so this is a decoder of its own.
#include "apps.h"
#include <stdlib.h>
#include <string.h>
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#define S_ALLOC(n) heap_caps_malloc(n, MALLOC_CAP_SPIRAM)
#define S_REALLOC(p, n) heap_caps_realloc(p, n, MALLOC_CAP_SPIRAM)
#else
#define S_ALLOC(n) malloc(n)
#define S_REALLOC(p, n) realloc(p, n)
#endif
#define mp3_scr app_mp3_scr
#define mp3dec_init app_mp3_init
#define mp3dec_decode_frame app_mp3_frame
#define mp3dec_f32_to_s16 app_mp3_f32
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#include "../media/minimp3.h"
static uint32_t le(const uint8_t *p, int n) { uint32_t v = 0; for (int i = 0; i < n; i++) v |= (uint32_t)p[i] << (8 * i); return v; }
static int16_t *wav(const uint8_t *f, size_t len, size_t max, int *n, int *hz)
{
    int ch = 0, bits = 0, fmt = 0; *hz = 0;
    for (size_t at = 12; at + 8 <= len;) {
        size_t l = le(f + at + 4, 4); const uint8_t *d = f + at + 8; if (l > len - at - 8) l = len - at - 8;
        if (!memcmp(f + at, "fmt ", 4) && l >= 16) { fmt = le(d, 2); ch = le(d + 2, 2); *hz = le(d + 4, 4); bits = le(d + 14, 2); }
        if (!memcmp(f + at, "data", 4)) {
            if ((fmt != 1 && fmt != 0xFFFE) || (bits != 8 && bits != 16) || ch < 1 || ch > 2) return NULL;
            size_t k = l / (ch * bits / 8); if (!k || k * 2 > max) return NULL;
            int16_t *o = S_ALLOC(k * 2); if (!o) return NULL;
            for (size_t i = 0; i < k; i++) { int s = 0; for (int c = 0; c < ch; c++) s += bits == 16 ? (int16_t)le(d + (i * ch + c) * 2, 2) : (d[i * ch + c] - 128) * 256; o[i] = s / ch; }
            *n = k; return o;
        }
        at += 8 + l + (l & 1);
    }
    return NULL;
}
int16_t *app_sound_open(const uint8_t *f, size_t len, size_t max, int *n, int *hz)      // one channel, 16 bits. max: bytes. NULL: not a sound, or too long
{
    if (len > 44 && !memcmp(f, "RIFF", 4) && !memcmp(f + 8, "WAVE", 4)) { int16_t *o = wav(f, len, max, n, hz); if (o && (*hz < 8000 || *hz > 48000)) { free(o); return NULL; } return o; }
    if (len > 10 && !memcmp(f, "ID3", 3)) { size_t t = 10 + ((f[6] & 127) << 21 | (f[7] & 127) << 14 | (f[8] & 127) << 7 | (f[9] & 127)); if (t >= len) return NULL; f += t; len -= t; }
    mp3dec_t *d = S_ALLOC(sizeof *d); mp3d_sample_t *pcm = S_ALLOC(MINIMP3_MAX_SAMPLES_PER_FRAME * sizeof *pcm); app_mp3_scr = S_ALLOC(sizeof *app_mp3_scr);
    int16_t *o = NULL; size_t at = 0, room = 0, k = 0; bool bad = !d || !pcm || !app_mp3_scr; *hz = 0; if (!bad) mp3dec_init(d);
    while (!bad && at < len) {
        mp3dec_frame_info_t in; int c = mp3dec_decode_frame(d, f + at, len - at > 0x7FFFFFF ? 0x7FFFFFF : (int)(len - at), pcm, &in);
        if (!in.frame_bytes) break;
        at += in.frame_bytes; if (!c) continue;
        if (!*hz) *hz = in.hz; else if (*hz != in.hz) continue;
        if (k + c > room) { room = room ? room * 2 : 32768; if (room * 2 > max) room = max / 2; int16_t *q = k + c > room ? NULL : S_REALLOC(o, room * 2); if (!q) { bad = true; break; } o = q; }
        for (int i = 0; i < c; i++) o[k + i] = in.channels == 2 ? (pcm[2 * i] + pcm[2 * i + 1]) / 2 : pcm[i];
        k += c;
    }
    free(d); free(pcm); free(app_mp3_scr); app_mp3_scr = NULL;
    if (bad || !k) { free(o); return NULL; }
    int16_t *q = S_REALLOC(o, k * 2); *n = k; return q ? q : o;
}
