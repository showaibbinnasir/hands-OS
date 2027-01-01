// Everything the UI needs from the hardware. Implemented by plat_*.c on the board and by sim/ on a PC.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#define OS_NAME    "hands OS"
#define OS_VERSION "1.10.1"          // the only place the version is written; the build reads it from here
// The newest release always answers at this address
#define OS_UPDATE_URL "https://github.com/showaibbinnasir/hands-OS/releases/latest/download/update.json"

enum { MODE_DAY, MODE_NIGHT, MODE_AUTO };
typedef struct {
    uint8_t ver, brightness, mode, text_size, contrast, bold, reduce_motion, h24, flip, timeout, accent, wifi_on, bt_on;
    uint8_t volume, shuffle, repeat, wx_quiet, wx_f;      // new settings go at the end, so saved ones survive an update
} cfg_t;
extern cfg_t cfg;
void plat_cfg_save(void);               // cheap to call often: writes are delayed and merged

void plat_brightness(int pct);          // 0 turns the backlight off
bool plat_time(struct tm *out);         // false until the clock is set
void plat_restart(void);
void plat_tidy(void);                   // an app was closed: free what it left behind

/* ---- Wi-Fi ---- */
enum { NET_OFF, NET_STARTING, NET_ON, NET_CONNECTING, NET_CONNECTED, NET_UNAVAILABLE };
#define AP_MAX 24
typedef struct { char ssid[33]; int8_t rssi; uint8_t secure, saved; } ap_t;
typedef struct {
    uint32_t rev; uint8_t state, scanning, n; ap_t ap[AP_MAX];
    char ssid[33], ip[16]; int8_t rssi;
} wifi_info_t;
void plat_wifi_get(wifi_info_t *o);
void plat_wifi_enable(bool on);
void plat_wifi_scan(void);
void plat_wifi_connect(const char *ssid, const char *pass);   // pass NULL = use the saved one
void plat_wifi_disconnect(void);
void plat_wifi_forget(const char *ssid);

/* ---- Bluetooth LE ---- */
#define BT_MAX 24
enum { BTK_OTHER, BTK_AUDIO, BTK_KEYBOARD, BTK_MOUSE, BTK_GAMEPAD, BTK_WATCH, BTK_PHONE, BTK_COMPUTER, BTK_SENSOR };
typedef struct { char name[32]; uint8_t addr[6], atype, kind, paired, connected, busy; int8_t rssi; } bt_dev_t;
typedef struct { uint32_t rev; uint8_t state, scanning, n; bt_dev_t dev[BT_MAX]; } bt_info_t;
void plat_bt_get(bt_info_t *o);
void plat_bt_enable(bool on);
void plat_bt_scan(void);
void plat_bt_connect(const bt_dev_t *d);
void plat_bt_disconnect(const bt_dev_t *d);
void plat_bt_forget(const bt_dev_t *d);
void plat_bt_confirm(bool ok);
void plat_bt_passkey(uint32_t key);

/* ---- System and updates ---- */
typedef struct { char idf[24], chip[32], built[32], radio[24]; uint32_t free_kb, flash_mb, uptime_s; } sys_info_t;
void plat_sys_get(sys_info_t *o);
enum { UPD_IDLE, UPD_CHECKING, UPD_CURRENT, UPD_AVAILABLE, UPD_DOWNLOADING, UPD_READY, UPD_ERROR };
typedef struct { uint8_t state, pct; char ver[16], msg[96]; } upd_info_t;    // msg: what went wrong, or what is new
void plat_upd_get(upd_info_t *o);
void plat_upd_check(void);
void plat_upd_install(void);

/* ---- Things that happen on their own and need the user's attention ---- */
enum { EV_WIFI_OK, EV_WIFI_FAIL, EV_BT_OK, EV_BT_FAIL, EV_BT_SHOWKEY, EV_BT_CONFIRM, EV_BT_ENTERKEY, EV_UPDATE };
typedef struct { uint8_t type; uint32_t num; char who[33]; char msg[96]; } plat_ev_t;
bool plat_poll(plat_ev_t *e);
