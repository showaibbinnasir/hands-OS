// Bluetooth Low Energy: find devices, pair with them, reconnect to known ones.
#include "internal.h"
#include <string.h>
#include "esp_hosted.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "services/gap/ble_svc_gap.h"
#include "store/config/ble_store_config.h"
void ble_store_config_init(void);

static const char *TAG = "bt";
typedef struct { char name[32]; uint8_t addr[6], atype, kind; } known_t;
#define NK 8
static known_t known[NK];
static bt_info_t B = { .rev = 1 };
static SemaphoreHandle_t mx;
static QueueHandle_t q;
static uint8_t own;
static volatile bool synced, on;
static struct { uint16_t h; ble_addr_t a; bool used; } conn[4];
static uint16_t cur_h = BLE_HS_CONN_HANDLE_NONE;
static ble_addr_t cur_a; static char cur_n[32]; static uint8_t cur_k; static bool quiet;
enum { B_ON, B_OFF, B_SCAN, B_CONN, B_DISC, B_FORGET, B_CONFIRM, B_KEY };
typedef struct { uint8_t c; uint32_t v; bt_dev_t d; } bcmd_t;
#define LOCK xSemaphoreTake(mx, portMAX_DELAY)
#define UNLOCK xSemaphoreGive(mx)
static int gap(struct ble_gap_event *e, void *a);

static int kfind(const uint8_t *a) { for (int i = 0; i < NK; i++) if (known[i].name[0] && !memcmp(known[i].addr, a, 6)) return i; return -1; }
static bt_dev_t *dev(const uint8_t *a) { for (int i = 0; i < B.n; i++) if (!memcmp(B.dev[i].addr, a, 6)) return &B.dev[i]; return NULL; }     // call locked
static void state(int s) { LOCK; B.state = s; B.rev++; UNLOCK; }
static void seed(void)                        // paired devices are listed even when out of range
{
    LOCK;
    B.n = 0;
    for (int i = 0; i < NK; i++) if (known[i].name[0]) {
        bt_dev_t *d = &B.dev[B.n++]; memset(d, 0, sizeof *d);
        strcpy(d->name, known[i].name); memcpy(d->addr, known[i].addr, 6); d->atype = known[i].atype; d->kind = known[i].kind; d->paired = 1;
        for (int k = 0; k < 4; k++) if (conn[k].used && !memcmp(conn[k].a.val, d->addr, 6)) d->connected = 1;
    }
    B.rev++;
    UNLOCK;
}
static int kind_of(const struct ble_hs_adv_fields *f)
{
    if (f->appearance_is_present) {
        int c = f->appearance >> 6;
        if (f->appearance == 0x03C1) return BTK_KEYBOARD;
        if (f->appearance == 0x03C2) return BTK_MOUSE;
        if (f->appearance == 0x03C3 || f->appearance == 0x03C4) return BTK_GAMEPAD;
        if (c == 1) return BTK_PHONE;
        if (c == 2) return BTK_COMPUTER;
        if (c == 3) return BTK_WATCH;
        if (c == 0x21 || c == 0x22 || c == 0x25) return BTK_AUDIO;
        if (c == 13 || c == 12 || c == 17 || c == 21) return BTK_SENSOR;
    }
    for (int i = 0; i < f->num_uuids16; i++) {
        uint16_t u = ble_uuid_u16(&f->uuids16[i].u);
        if (u == 0x1812) return BTK_KEYBOARD;
        if (u == 0x180D || u == 0x1816 || u == 0x1809 || u == 0x181A) return BTK_SENSOR;
        if (u == 0x184E || u == 0x1844) return BTK_AUDIO;
    }
    return BTK_OTHER;
}
static void seen(const struct ble_gap_disc_desc *d)
{
    struct ble_hs_adv_fields f;
    if (ble_hs_adv_parse_fields(&f, d->data, d->length_data)) return;
    LOCK;
    bt_dev_t *x = dev(d->addr.val);
    if (!x && f.name && f.name_len && B.n < BT_MAX) {
        x = &B.dev[B.n++]; memset(x, 0, sizeof *x);
        memcpy(x->addr, d->addr.val, 6); x->atype = d->addr.type;
        int n = f.name_len > 31 ? 31 : f.name_len;
        memcpy(x->name, f.name, n); x->kind = kind_of(&f);
        B.rev++;
    } else if (x && !x->kind) { int k = kind_of(&f); if (k) { x->kind = k; B.rev++; } }
    if (x) x->rssi = d->rssi;
    UNLOCK;
}
static void scan(void)
{
    if (!synced || !on) return;
    ble_gap_disc_cancel();
    struct ble_gap_disc_params p = { .itvl = 0x60, .window = 0x40, .filter_duplicates = 0 };
    int r = ble_gap_disc(own, 10000, &p, gap, NULL);
    LOCK; B.scanning = r == 0; B.rev++; UNLOCK;
    if (r) ESP_LOGW(TAG, "scan %d", r);
}
static void busy(const uint8_t *a, bool b) { LOCK; bt_dev_t *d = dev(a); if (d) d->busy = b; B.rev++; UNLOCK; }
static void done(bool ok, bool paired, const char *msg)
{
    if (cur_h != BLE_HS_CONN_HANDLE_NONE && ok) {
        struct ble_gap_conn_desc c; uint8_t was[6]; memcpy(was, cur_a.val, 6);
        if (ble_gap_conn_find(cur_h, &c) == 0 && paired) cur_a = c.peer_id_addr;     // the lasting address, not the rotating one
        for (int k = 0; k < 4; k++) if (conn[k].used && conn[k].h == cur_h) conn[k].a = cur_a;
        if (paired) {
            int i = kfind(cur_a.val); if (i < 0) i = NK - 1;
            memmove(&known[1], &known[0], i * sizeof(known_t));
            memset(&known[0], 0, sizeof(known_t)); strcpy(known[0].name, cur_n); memcpy(known[0].addr, cur_a.val, 6); known[0].atype = cur_a.type; known[0].kind = cur_k;
            nv_set("btk", known, sizeof known);
        }
        LOCK; bt_dev_t *d = dev(was); if (d) { memcpy(d->addr, cur_a.val, 6); d->atype = cur_a.type; d->busy = 0; d->connected = 1; d->paired = paired; } B.rev++; UNLOCK;
        if (!quiet) ev_push(EV_BT_OK, 0, cur_n, NULL);
    } else {
        busy(cur_a.val, false);
        if (!quiet && msg) ev_push(EV_BT_FAIL, 0, cur_n, msg);
    }
    quiet = true;
}
static int gap(struct ble_gap_event *e, void *a)
{
    struct ble_gap_conn_desc c;
    switch (e->type) {
    case BLE_GAP_EVENT_DISC: seen(&e->disc); break;
    case BLE_GAP_EVENT_DISC_COMPLETE: ESP_LOGI(TAG, "%d devices found", B.n); LOCK; B.scanning = 0; B.rev++; UNLOCK; break;
    case BLE_GAP_EVENT_CONNECT:
        if (e->connect.status) { cur_h = BLE_HS_CONN_HANDLE_NONE; done(false, false, "The device didn't answer. Check that it's nearby and in pairing mode."); break; }
        cur_h = e->connect.conn_handle;
        for (int k = 0; k < 4; k++) if (!conn[k].used) { conn[k].used = true; conn[k].h = cur_h; conn[k].a = cur_a; break; }
        if (ble_gap_security_initiate(cur_h)) done(true, false, NULL);
        break;
    case BLE_GAP_EVENT_ENC_CHANGE:
        ESP_LOGI(TAG, "pairing result %d", e->enc_change.status);
        if (e->enc_change.status == 0) done(true, true, NULL);
        else if (e->enc_change.status == BLE_HS_ERR_SM_PEER_BASE + BLE_SM_ERR_PAIR_NOT_SUPP) done(true, false, NULL);       // works without pairing
        else { ble_gap_terminate(e->enc_change.conn_handle, BLE_ERR_REM_USER_CONN_TERM); done(false, false, "Pairing was cancelled or the code didn't match. Try again."); }
        break;
    case BLE_GAP_EVENT_DISCONNECT:
        for (int k = 0; k < 4; k++) if (conn[k].used && conn[k].h == e->disconnect.conn.conn_handle) { conn[k].used = false; LOCK; bt_dev_t *d = dev(conn[k].a.val); if (d) d->connected = d->busy = 0; B.rev++; UNLOCK; }
        if (e->disconnect.conn.conn_handle == cur_h) { cur_h = BLE_HS_CONN_HANDLE_NONE; if (!quiet) done(false, false, "The device ended the connection. Try again."); }
        break;
    case BLE_GAP_EVENT_REPEAT_PAIRING:         // the other side forgot us: start fresh
        if (ble_gap_conn_find(e->repeat_pairing.conn_handle, &c) == 0) ble_store_util_delete_peer(&c.peer_id_addr);
        return BLE_GAP_REPEAT_PAIRING_RETRY;
    case BLE_GAP_EVENT_PASSKEY_ACTION: {
        struct ble_sm_io io = { .action = e->passkey.params.action };
        if (io.action == BLE_SM_IOACT_DISP) { io.passkey = esp_random() % 1000000; ble_sm_inject_io(e->passkey.conn_handle, &io); ev_push(EV_BT_SHOWKEY, io.passkey, cur_n, NULL); }
        else if (io.action == BLE_SM_IOACT_NUMCMP) ev_push(EV_BT_CONFIRM, e->passkey.params.numcmp, cur_n, NULL);
        else if (io.action == BLE_SM_IOACT_INPUT) ev_push(EV_BT_ENTERKEY, 0, cur_n, NULL);
        break; }
    }
    return 0;
}
static void sync(void) { ble_hs_util_ensure_addr(0); ble_hs_id_infer_auto(0, &own); synced = true; }
static void reset(int r) { ESP_LOGW(TAG, "host reset %d", r); synced = false; }
static void host_task(void *a) { nimble_port_run(); nimble_port_freertos_deinit(); }
static bool start(void)
{
    static bool inited;
    if (!inited) {
        if (!radio_link()) return false;
        // Older firmware on the wireless chip starts Bluetooth by itself and doesn't know these commands.
        if (strcmp(radio_ver, "Factory") && (esp_hosted_bt_controller_init() || esp_hosted_bt_controller_enable())) ESP_LOGW(TAG, "controller start was refused");
        if (nimble_port_init()) return false;
        ble_hs_cfg.sync_cb = sync; ble_hs_cfg.reset_cb = reset; ble_hs_cfg.store_status_cb = ble_store_util_status_rr;
        ble_hs_cfg.sm_io_cap = BLE_HS_IO_KEYBOARD_DISPLAY; ble_hs_cfg.sm_bonding = 1; ble_hs_cfg.sm_mitm = 1; ble_hs_cfg.sm_sc = 1;
        ble_hs_cfg.sm_our_key_dist = ble_hs_cfg.sm_their_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
        ble_svc_gap_init();
        ble_svc_gap_device_name_set(OS_NAME);
        ble_store_config_init();
        nimble_port_freertos_init(host_task);
        inited = true;
    }
    for (int i = 0; i < 80 && !synced; i++) vTaskDelay(pdMS_TO_TICKS(100));
    ESP_LOGI(TAG, "%s", synced ? "ready" : "no answer from the controller");
    return synced;
}
static void worker(void *a)
{
    bcmd_t c;
    for (;;) {
        xQueueReceive(q, &c, portMAX_DELAY);
        ble_addr_t ad = { .type = c.d.atype }; memcpy(ad.val, c.d.addr, 6);
        struct ble_sm_io io = {0};
        switch (c.c) {
        case B_ON:
            if (on) break;
            state(NET_STARTING);
            on = start();
            if (on) seed();
            state(on ? NET_ON : NET_UNAVAILABLE);
            scan();
            break;
        case B_OFF:
            on = false; quiet = true;
            if (synced) { ble_gap_disc_cancel(); ble_gap_conn_cancel(); for (int k = 0; k < 4; k++) if (conn[k].used) ble_gap_terminate(conn[k].h, BLE_ERR_REM_USER_CONN_TERM); }
            LOCK; B.n = 0; B.scanning = 0; B.state = NET_OFF; B.rev++; UNLOCK;
            break;
        case B_SCAN: if (on && !ble_gap_conn_active()) scan(); else { LOCK; B.scanning = 0; B.rev++; UNLOCK; } break;
        case B_CONN: {
            if (!on) break;
            ble_gap_disc_cancel(); ble_gap_conn_cancel();
            LOCK; B.scanning = 0; for (int i = 0; i < B.n; i++) B.dev[i].busy = 0; UNLOCK;
            cur_a = ad; strcpy(cur_n, c.d.name); cur_k = c.d.kind; quiet = false; cur_h = BLE_HS_CONN_HANDLE_NONE;
            busy(ad.val, true);
            int r = ble_gap_connect(own, &ad, 12000, NULL, gap, NULL);
            if (r) { ESP_LOGW(TAG, "connect %d", r); done(false, false, "Couldn't start the connection. Try again."); }
            break; }
        case B_DISC: for (int k = 0; k < 4; k++) if (conn[k].used && !memcmp(conn[k].a.val, ad.val, 6)) ble_gap_terminate(conn[k].h, BLE_ERR_REM_USER_CONN_TERM); break;
        case B_FORGET: {
            for (int k = 0; k < 4; k++) if (conn[k].used && !memcmp(conn[k].a.val, ad.val, 6)) ble_gap_terminate(conn[k].h, BLE_ERR_REM_USER_CONN_TERM);
            ble_store_util_delete_peer(&ad);
            int i = kfind(ad.val);
            if (i >= 0) { memmove(&known[i], &known[i + 1], (NK - 1 - i) * sizeof(known_t)); memset(&known[NK - 1], 0, sizeof(known_t)); nv_set("btk", known, sizeof known); }
            LOCK; bt_dev_t *d = dev(ad.val); if (d) d->paired = d->connected = 0; B.rev++; UNLOCK;
            break; }
        case B_CONFIRM:
            if (cur_h == BLE_HS_CONN_HANDLE_NONE) break;
            if (!c.v) { ble_gap_terminate(cur_h, BLE_ERR_REM_USER_CONN_TERM); quiet = true; busy(cur_a.val, false); break; }
            io.action = BLE_SM_IOACT_NUMCMP; io.numcmp_accept = 1; ble_sm_inject_io(cur_h, &io); break;
        case B_KEY: io.action = BLE_SM_IOACT_INPUT; io.passkey = c.v; if (cur_h != BLE_HS_CONN_HANDLE_NONE) ble_sm_inject_io(cur_h, &io); break;
        }
    }
}
void bt_begin(void)
{
    mx = xSemaphoreCreateMutex();
    q = xQueueCreate(8, sizeof(bcmd_t));
    nv_get("btk", known, sizeof known);
    xTaskCreate(worker, "bt", 5120, NULL, 4, NULL);
    if (cfg.bt_on) plat_bt_enable(true);
}
static void send(uint8_t k, uint32_t v, const bt_dev_t *d) { bcmd_t c = { .c = k, .v = v }; if (d) c.d = *d; xQueueSend(q, &c, 0); }
void plat_bt_get(bt_info_t *o) { if (!mx) { memset(o, 0, sizeof *o); return; } LOCK; *o = B; UNLOCK; }
void plat_bt_enable(bool e)
{
    if (cfg.bt_on != e) { cfg.bt_on = e; plat_cfg_save(); }
    LOCK; B.state = e ? (B.state == NET_ON ? NET_ON : NET_STARTING) : NET_OFF; B.rev++; UNLOCK;
    send(e ? B_ON : B_OFF, 0, NULL);
}
void plat_bt_scan(void) { LOCK; B.scanning = 1; B.rev++; UNLOCK; send(B_SCAN, 0, NULL); }
void plat_bt_connect(const bt_dev_t *d) { send(B_CONN, 0, d); }
void plat_bt_disconnect(const bt_dev_t *d) { send(B_DISC, 0, d); }
void plat_bt_forget(const bt_dev_t *d) { send(B_FORGET, 0, d); }
void plat_bt_confirm(bool ok) { send(B_CONFIRM, ok, NULL); }
void plat_bt_passkey(uint32_t k) { send(B_KEY, k, NULL); }
