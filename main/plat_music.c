// Music on the board: finds songs in built-in storage and on the memory card, decodes them and feeds the speaker.
//   library task  scans, watches the card slot      cover task  prepares artwork for the chosen song
//   decode task   MP3 -> ring of samples            sound task  ring -> speaker, volume fades, spectrum
#include "agents/agents.h"
#include "internal.h"
#include "music.h"
#include "files/files.h"
#include "weather/wx.h"
#include "video/video.h"
#include "games.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bsp/esp-bsp.h"
#include "driver/sdmmc_host.h"
#include "esp_codec_dev.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "diskio_impl.h"
#include "diskio_rawflash.h"
#include "esp_partition.h"
#include "diskio_sdmmc.h"
#include "esp_vfs_fat.h"
#include "freertos/idf_additions.h"
#include "sd_pwr_ctrl_by_on_chip_ldo.h"
#include "sdmmc_cmd.h"

static const char *TAG = "music";
#define FLASH_DIR "/music"
#define CARD_DIR "/sdcard"

static SemaphoreHandle_t mx, wake_dec, wake_cov;
#define LOCK xSemaphoreTake(mx, portMAX_DELAY)
#define UNLOCK xSemaphoreGive(mx)
static track_t *lib, *lib2;                // the list in use, and room to build the next one
static music_t S = { .cur = -1, .scanning = true };

/* What the decode task should do next. A higher `job` number replaces whatever it was doing. */
static track_t want; static uint32_t want_ms; static volatile uint32_t job;

/* ---- ring of mono samples between decoder and speaker ---- */
#define RN 65536                          // about 1.5 s, so slow reads never reach the speaker
static int16_t *ring; static volatile uint32_t rh, rt;     // written, read
static volatile uint32_t r_job;           // which job the ring belongs to
static volatile int r_hz = 44100; static volatile bool r_end;
static volatile uint32_t base_ms, played;                  // position = base + samples heard
static uint8_t bands[BANDS];

static uint32_t pos_now(void) { return base_ms + (uint32_t)((uint64_t)played * 1000 / r_hz); }
static void start(int i, uint32_t ms, bool play)           // locked
{
    if (i < 0 || i >= S.n) return;
    bool other = S.cur != i || strcmp(want.path, lib[i].path);
    S.cur = i; S.playing = play; S.dur = lib[i].ms; S.on_card = lib[i].card; S.err[0] = 0;
    strcpy(S.title, lib[i].title); strcpy(S.artist, lib[i].artist);
    want = lib[i]; want_ms = ms; base_ms = ms; played = 0; job++;
    xSemaphoreGive(wake_dec);
    if (other) xSemaphoreGive(wake_cov);
}
static int step(int dir, bool by_itself)                   // locked; -1 = stop here
{
    if (!S.n) return -1;
    if (by_itself && cfg.repeat == REPEAT_ONE) return S.cur;
    if (cfg.shuffle && S.n > 1) { int r = esp_random() % (S.n - 1); return r >= S.cur ? r + 1 : r; }
    int i = S.cur + dir;
    if (i >= S.n) return by_itself && cfg.repeat == REPEAT_OFF ? -1 : 0;
    return i < 0 ? S.n - 1 : i;
}

/* ================================================================ decoder */
static void dec_task(void *a)
{
    static int16_t pcm[1152];
    for (;;) {
        xSemaphoreTake(wake_dec, portMAX_DELAY);
        for (;;) {
            LOCK; uint32_t me = job; track_t t = want; uint32_t ms = want_ms; UNLOCK;
            mp3_t *m = mp3_open(&t, ms);
            LOCK; rh = rt = 0; r_end = false; r_job = me; UNLOCK;
            if (!m) {
                LOCK; if (job == me && S.cur >= 0) { S.playing = false; snprintf(S.err, sizeof S.err, "This song can't be opened"); } UNLOCK;
                break;
            }
            int n, hz;
            while (job == me && (n = mp3_read(m, pcm, &hz)) > 0) {
                r_hz = hz;
                while (job == me && RN - (rh - rt) < (uint32_t)n) vTaskDelay(pdMS_TO_TICKS(15));
                if (job != me) break;
                for (int i = 0; i < n; i++) ring[(rh + i) & (RN - 1)] = pcm[i];
                __sync_synchronize();
                rh += n;
            }
            mp3_close(m);
            if (job == me) { r_end = true; break; }
        }
    }
}
/* ================================================================= speaker */
static void snd_task(void *a)
{
    static int16_t out[1024], mono[512]; static float gain; static int idle;
    esp_codec_dev_handle_t spk = NULL; bool open = false; int hz = 0, vol = -1;
    for (;;) {
        bool go = S.playing && r_job == job;
        uint32_t have = rh - rt;
        if (go && r_end && !have) {                         // the song is over
            LOCK;
            if (r_job == job) { int i = step(1, true); if (i >= 0) start(i, 0, true); else start(0, 0, false); }
            UNLOCK;
            continue;
        }
        bool quiet = (!go && gain <= 0) || (have < 512 && !r_end) || !have, amb = amb_on(), game = game_snd_on() || chime_on() || vp_snd_on();
        if (quiet) gain = 0;
        if (quiet && !amb && !game) {                                 // nothing to say: keep the line quiet, then switch the amplifier off
            if (open && ++idle < 250) { memset(out, 0, sizeof out); esp_codec_dev_write(spk, out, sizeof out); }
            else { if (open) { esp_codec_dev_close(spk); open = false; } vTaskDelay(pdMS_TO_TICKS(15)); }
            continue;
        }
        idle = 0;
        if (!spk) { spk = bsp_audio_codec_speaker_init(); if (!spk) { ESP_LOGE(TAG, "speaker chip not found"); LOCK; S.playing = false; if (!amb && !game) strcpy(S.err, "The speaker didn't start"); UNLOCK; vTaskDelay(pdMS_TO_TICKS(1000)); continue; } }
        if (!open || hz != r_hz) {
            if (open) esp_codec_dev_close(spk);
            hz = r_hz;
            esp_codec_dev_sample_info_t f = { .sample_rate = hz, .channel = 2, .bits_per_sample = 16 };
            int e = esp_codec_dev_open(spk, &f);
            ESP_LOGI(TAG, "speaker at %d Hz: %s", hz, esp_err_to_name(e));
            open = e == 0; vol = -1;
            if (!open) { LOCK; S.playing = false; if (!amb && !game) strcpy(S.err, "The speaker didn't start"); UNLOCK; vTaskDelay(pdMS_TO_TICKS(500)); continue; }
        }
        if (vol != cfg.volume) { vol = cfg.volume; esp_codec_dev_set_out_vol(spk, vol); esp_codec_dev_set_out_mute(spk, vol == 0); }
        int n = quiet ? 0 : have < 512 ? have : 512;
        for (int i = 0; i < n; i++) {                       // short fades: no clicks when pausing or skipping
            gain += go ? (gain < 1 ? .002f : 0) : -.004f;
            if (gain < 0) gain = 0;
            if (gain > 1) gain = 1;
            mono[i] = ring[(rt + i) & (RN - 1)]; out[i * 2] = out[i * 2 + 1] = mono[i] * gain;
        }
        if (n < 512) memset(out + n * 2, 0, (512 - n) * 4);
        if (game && !quiet) for (int i = 0; i < 1024; i++) out[i] = out[i] * 5 / 9;        // the song steps back a little
        if (amb) amb_mix(out, 512, hz, go && !quiet);
        if (game_snd_on()) game_snd_mix(out, 512, hz);
        vp_snd_mix(out, 512, hz);
        chime_mix(out, 512, hz);
        LOCK; if (n && r_job == job && rh - rt >= (uint32_t)n) { rt += n; played += n; } UNLOCK;
        if (n == 512) { uint8_t b[BANDS]; media_bands(mono, hz, b); memcpy(bands, b, sizeof b); }
        esp_codec_dev_write(spk, out, sizeof out);
    }
}
/* ================================================================== covers */
static cover_t cv[3]; static volatile int cv_new = -1, cv_on = -1, cv_old = -1;
static void cov_task(void *a)
{
    uint32_t rev = 0;
    for (;;) {
        xSemaphoreTake(wake_cov, portMAX_DELAY);
        LOCK; track_t t = want; UNLOCK;
        int k;
        for (;;) {                                          // a slot that isn't on the screen
            for (k = 0; k < 3 && (k == cv_on || k == cv_old || (k == cv_new && cv_new != cv_on)); k++) ;
            if (k == 3) { LOCK; if (cv_new != cv_on && cv_new >= 0) { k = cv_new; cv_new = cv_on; } UNLOCK; }
            if (k < 3) break;
            vTaskDelay(pdMS_TO_TICKS(40));
        }
        int64_t t0 = esp_timer_get_time();
        if (!cover_make(&t, &cv[k])) { ESP_LOGW(TAG, "no memory for the cover"); continue; }
        cv[k].rev = ++rev;
        LOCK; cv_new = k; UNLOCK;
        ESP_LOGI(TAG, "cover ready in %d ms", (int)((esp_timer_get_time() - t0) / 1000));
    }
}
const cover_t *plat_music_cover_take(uint32_t *rev)
{
    if (!mx) return NULL;
    LOCK; int k = cv_new; if (k >= 0 && k != cv_on) { cv_old = cv_on; cv_on = k; } UNLOCK;
    if (k < 0) return NULL;
    *rev = cv[k].rev;
    return &cv[k];
}
void plat_music_cover_release(void) { LOCK; cv_old = -1; UNLOCK; }

/* ================================================================= library */
static sdmmc_card_t *card;
static SemaphoreHandle_t card_use;               // taken while someone reads or writes files on the card, so it is never let go in the middle
static volatile bool card_bad, flash_ok, flash_rw, look_again; static struct { volatile bool ok; uint64_t total, free; } room[NVOL];
esp_err_t esp_vfs_fat_mount_initialized(sdmmc_card_t *card, const char *base_path, const esp_vfs_fat_mount_config_t *mount_config);      // in ESP-IDF, missing from its public header
static bool card_mount(void)
{
    // The slot shares its controller with the wireless chip. It is set up once; after that, looking for a card is just a short question on its own pins.
    static sd_pwr_ctrl_handle_t ldo; static bool ready; static sdmmc_card_t c;
    static sdmmc_host_t h;
    if (!ready) {
        sd_pwr_ctrl_ldo_config_t l = { .ldo_chan_id = 4 };
        if (!ldo && sd_pwr_ctrl_new_on_chip_ldo(&l, &ldo) != ESP_OK) return false;
        h = (sdmmc_host_t)SDMMC_HOST_DEFAULT();
        h.slot = SDMMC_HOST_SLOT_0; h.max_freq_khz = SDMMC_FREQ_HIGHSPEED; h.pwr_ctrl_handle = ldo;
        const sdmmc_slot_config_t s = { .cd = SDMMC_SLOT_NO_CD, .wp = SDMMC_SLOT_NO_WP, .width = 4, .flags = SDMMC_SLOT_FLAG_INTERNAL_PULLUP };
        if (sdmmc_host_init() != ESP_OK) return false;
        esp_err_t e = sdmmc_host_init_slot(h.slot, &s);
        ESP_LOGI(TAG, "card slot: %s", esp_err_to_name(e));
        if (e != ESP_OK) return false;
        ready = true;
    }
    if (sdmmc_card_init(&h, &c) != ESP_OK) { sdmmc_card_deinit(&c); card_bad = false; return false; }
    const esp_vfs_fat_mount_config_t m = { .format_if_mount_failed = false, .max_files = 6, .allocation_unit_size = 16 * 1024 };
    esp_err_t e = esp_vfs_fat_mount_initialized(&c, CARD_DIR, &m);
    if (e != ESP_OK) {
        static bool told;
        ESP_LOGW(TAG, "card can't be read: %s", esp_err_to_name(e));
        if (!told) { LOCK; strcpy(S.err, "This memory card isn't FAT32"); UNLOCK; }
        told = card_bad = true;
        sdmmc_card_deinit(&c);
        return false;
    }
    card_bad = false; room[VOL_CARD].ok = false;
    card = &c;
    return true;
}
static void card_drop(void)
{
    xSemaphoreTake(card_use, portMAX_DELAY);
    BYTE d = ff_diskio_get_pdrv_card(card);
    char drv[3] = { '0' + d, ':', 0 };
    if (d != 0xFF) { f_mount(0, drv, 0); ff_diskio_unregister(d); }
    esp_vfs_fat_unregister_path(CARD_DIR);
    sdmmc_card_deinit(card);
    card = NULL; room[VOL_CARD].ok = false;
    xSemaphoreGive(card_use);
}
/* The board's own storage. The system's driver for it can only read, so this one takes its place and also writes: one block of 4 KB is cleared and written
   again. Files here change rarely, so the flash doesn't wear out. Flash may only be written from a task whose stack is in the fast memory: flash_task. */
static const esp_partition_t *fp; static size_t f_sec, f_num; static SemaphoreHandle_t fl_mx, fl_go, fl_done; static struct { const uint8_t *p; uint32_t at; size_t n; esp_err_t e; } fl;
static void flash_task(void *a)
{
    for (;;) {
        xSemaphoreTake(fl_go, portMAX_DELAY); fl.e = ESP_OK;
        for (size_t o = 0; o < fl.n && fl.e == ESP_OK; o += f_sec) {
            fl.e = esp_partition_erase_range(fp, fl.at + o, f_sec);
            if (fl.e == ESP_OK) fl.e = esp_partition_write(fp, fl.at + o, fl.p + o, f_sec);
        }
        if (fl.e != ESP_OK) ESP_LOGE(TAG, "board storage, block %d: %s", (int)(fl.at / f_sec), esp_err_to_name(fl.e));
        xSemaphoreGive(fl_done);
    }
}
static DSTATUS fl_status(BYTE d) { return 0; }
static DRESULT fl_read(BYTE d, BYTE *b, DWORD s, UINT n) { return esp_partition_read(fp, s * f_sec, b, n * f_sec) == ESP_OK ? RES_OK : RES_ERROR; }
static DRESULT fl_write(BYTE d, const BYTE *b, DWORD s, UINT n)
{
    if (s + n > f_num) return RES_PARERR;
    xSemaphoreTake(fl_mx, portMAX_DELAY);
    fl.p = b; fl.at = s * f_sec; fl.n = n * f_sec; xSemaphoreGive(fl_go); xSemaphoreTake(fl_done, portMAX_DELAY); esp_err_t e = fl.e;
    xSemaphoreGive(fl_mx);
    return e == ESP_OK ? RES_OK : RES_ERROR;
}
static DRESULT fl_ioctl(BYTE d, BYTE c, void *b)
{
    if (c == CTRL_SYNC) return RES_OK;
    if (c == GET_SECTOR_COUNT) { *(DWORD *)b = f_num; return RES_OK; }
    if (c == GET_SECTOR_SIZE) { *(WORD *)b = f_sec; return RES_OK; }
    if (c == GET_BLOCK_SIZE) { *(DWORD *)b = 1; return RES_OK; }
    return RES_ERROR;
}
static bool flash_writable(void)              // after the ordinary, reading driver has mounted it
{
    fp = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_FAT, "storage"); if (!fp) return false;
    BYTE d = ff_diskio_get_pdrv_raw(fp); uint8_t h[36]; if (d == 0xFF || esp_partition_read(fp, 0, h, sizeof h) != ESP_OK) return false;
    f_sec = h[11] | h[12] << 8; f_num = h[19] | h[20] << 8; if (!f_num) f_num = h[32] | h[33] << 8 | h[34] << 16 | (size_t)h[35] << 24;
    if (f_sec != 4096 || !f_num || f_num * f_sec > fp->size) return false;      // only whole flash blocks can be written this way
    fl_mx = xSemaphoreCreateMutex(); fl_go = xSemaphoreCreateBinary(); fl_done = xSemaphoreCreateBinary();
    if (xTaskCreatePinnedToCore(flash_task, "flash", 3072, NULL, 5, NULL, 0) != pdPASS) return false;
    static const ff_diskio_impl_t I = { .init = fl_status, .status = fl_status, .read = fl_read, .write = fl_write, .ioctl = fl_ioctl };
    ff_diskio_register(d, &I);
    return true;
}
static int wifi_state(void) { static wifi_info_t w; plat_wifi_get(&w); return w.state; }
static void rescan(void)
{
    LOCK; S.scanning = true; UNLOCK;
    int64_t t0 = esp_timer_get_time();
    int n = media_scan(FLASH_DIR, 0, lib2, TRACK_MAX);
    if (card) n += media_scan(CARD_DIR, 1, lib2 + n, TRACK_MAX - n);
    media_sort(lib2, n);
    ESP_LOGI(TAG, "%d songs, card %s, %d ms", n, card ? "yes" : "no", (int)((esp_timer_get_time() - t0) / 1000));
    LOCK;
    track_t *x = lib; lib = lib2; lib2 = x;
    int cur = -1;
    for (int i = 0; i < n && S.cur >= 0; i++) if (!strcmp(lib[i].path, want.path)) cur = i;       // keep the current song through the change
    bool lost = S.cur >= 0 && cur < 0;
    S.n = n; S.cur = cur; S.card = card != NULL; S.scanning = false; S.lib++;
    if (cur < 0 && n) start(0, 0, false);
    if (!n) { S.playing = false; S.title[0] = S.artist[0] = 0; job++; }
    if (lost && S.on_card && !card) snprintf(S.err, sizeof S.err, "The memory card was removed");
    UNLOCK;
}
static void lib_task(void *a)
{
    const esp_vfs_fat_mount_config_t c = { .max_files = 6 };
    esp_err_t e = esp_vfs_fat_spiflash_mount_ro(FLASH_DIR, "storage", &c);
    if (e == ESP_OK) { flash_rw = flash_writable(); ESP_LOGI(TAG, "board storage %s", flash_rw ? "can be changed" : "is read-only"); }
    flash_ok = e == ESP_OK;
    ESP_LOGI(TAG, "built-in songs: %s", esp_err_to_name(e));
    esp_log_level_set("vfs_fat_sdmmc", ESP_LOG_NONE); esp_log_level_set("sdmmc_common", ESP_LOG_NONE);     // an empty slot isn't an error
    esp_log_level_set("sdmmc_sd", ESP_LOG_NONE); esp_log_level_set("sdmmc_cmd", ESP_LOG_NONE); esp_log_level_set("sdmmc_req", ESP_LOG_NONE); esp_log_level_set("SDMMC_HOST", ESP_LOG_NONE); esp_log_level_set("sdmmc_periph", ESP_LOG_NONE); esp_log_level_set("sdmmc_init", ESP_LOG_NONE); esp_log_level_set("SD_HOST", ESP_LOG_NONE);
    rescan();
    for (int i = 0; i < 60 && cfg.wifi_on && (wifi_state() == NET_OFF || wifi_state() == NET_STARTING); i++) vTaskDelay(pdMS_TO_TICKS(500));      // let the wireless chip start first
    for (int miss = 0;;) {
        if (!card) { if (wifi_state() != NET_CONNECTING && card_mount()) { ESP_LOGI(TAG, "memory card: %s, %llu MB", card->cid.name, (uint64_t)card->csd.capacity * card->csd.sector_size >> 20); miss = 0; rescan(); } }
        else if (sdmmc_get_status(card) != ESP_OK) {
            if (++miss >= 2) {
                LOCK; if (S.on_card && S.cur >= 0) { S.playing = false; job++; } UNLOCK;
                vp_t vd; vp_get(&vd); if (vd.on && vp_on_card(CARD_DIR)) vp_lost("The memory card was taken out.");
                vTaskDelay(pdMS_TO_TICKS(300));
                card_drop(); miss = 0;
                rescan();
            }
        } else miss = 0;
        for (int i = card ? 6 : 24; i > 0 && !look_again; i--) vTaskDelay(pdMS_TO_TICKS(250));
        if (look_again) { look_again = false; rescan(); }
    }
}
/* ================================================================== files */
void plat_vol_get(int v, vol_t *o)
{
    bool c = v == VOL_CARD;
    *o = (vol_t){ .ready = c ? card != NULL : flash_ok, .writable = c || flash_rw, .root = c ? CARD_DIR : FLASH_DIR, .name = c ? "Memory card" : "Board storage", .problem = c && card_bad };
    if (o->ready && room[v].ok) { o->measured = true; o->total = room[v].total; o->free = room[v].free; }
}
bool plat_vol_hold(int v)
{
    if (v == VOL_BOARD) return flash_ok;
    if (!card_use) return false;
    xSemaphoreTake(card_use, portMAX_DELAY);
    if (card) return true;
    xSemaphoreGive(card_use); return false;
}
void plat_vol_let(int v) { if (v == VOL_CARD) xSemaphoreGive(card_use); }
void plat_vol_measure(int v)                       // called while held
{
    uint64_t t, f; int64_t t0 = esp_timer_get_time();
    if (esp_vfs_fat_info(v == VOL_CARD ? CARD_DIR : FLASH_DIR, &t, &f) != ESP_OK) return;
    room[v].total = t; room[v].free = f; __sync_synchronize(); room[v].ok = true;
    ESP_LOGI(TAG, "%s: %llu of %llu KB free, %d ms", v == VOL_CARD ? "card" : "board", f >> 10, t >> 10, (int)((esp_timer_get_time() - t0) / 1000));
}
void plat_vol_changed(void) { LOCK; S.scanning = true; UNLOCK; look_again = true; }
/* ============================================================== for the UI */
void music_begin(void)
{
    lib = heap_caps_calloc(TRACK_MAX, sizeof(track_t), MALLOC_CAP_SPIRAM); lib2 = heap_caps_calloc(TRACK_MAX, sizeof(track_t), MALLOC_CAP_SPIRAM);
    ring = heap_caps_calloc(RN, 2, MALLOC_CAP_SPIRAM);
    wake_dec = xSemaphoreCreateBinary(); wake_cov = xSemaphoreCreateBinary();
    if (!lib || !lib2 || !ring) { ESP_LOGE(TAG, "no memory"); return; }
    card_use = xSemaphoreCreateMutex();
    mx = xSemaphoreCreateMutex();
    xTaskCreatePinnedToCore(snd_task, "sound", 5120, NULL, 15, NULL, 1);
    // These three only read files, which is safe with a stack in the big memory
    xTaskCreatePinnedToCoreWithCaps(dec_task, "mp3", 6144, NULL, 10, NULL, 0, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    xTaskCreatePinnedToCoreWithCaps(cov_task, "cover", 20480, NULL, 2, NULL, 0, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    xTaskCreatePinnedToCoreWithCaps(lib_task, "songs", 6144, NULL, 2, NULL, 0, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
}
void plat_music_get(music_t *o) { if (!mx) { memset(o, 0, sizeof *o); o->cur = -1; return; } LOCK; *o = S; o->pos = pos_now(); if (o->pos > o->dur) o->pos = o->dur; UNLOCK; }
bool plat_music_track(int i, track_t *o) { if (!mx) return false; LOCK; bool ok = i >= 0 && i < S.n; if (ok) *o = lib[i]; UNLOCK; return ok; }
void plat_music_play(int i) { if (!mx) return; LOCK; if (i == S.cur && r_job == job && !r_end) S.playing = true; else start(i, 0, true); UNLOCK; }
void plat_music_toggle(void) { if (!mx) return; LOCK; if (S.cur >= 0) S.playing = !S.playing; UNLOCK; }
void plat_music_next(void) { if (!mx) return; LOCK; int i = step(1, false); if (i >= 0) start(i, 0, S.playing); UNLOCK; }
void plat_music_prev(void) { if (!mx) return; LOCK; if (S.cur >= 0) { if (pos_now() > 3000) start(S.cur, 0, S.playing); else start(step(-1, false), 0, S.playing); } UNLOCK; }
void plat_music_seek(uint32_t ms) { if (!mx) return; LOCK; if (S.cur >= 0) start(S.cur, ms + 500 > S.dur ? (S.dur > 500 ? S.dur - 500 : 0) : ms, S.playing); UNLOCK; }
void plat_music_volume(int pct) { cfg.volume = pct; }      // the sound task picks it up
void plat_music_bands(uint8_t out[BANDS]) { memcpy(out, bands, BANDS); }
