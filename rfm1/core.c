// SPDX-License-Identifier: AGPL-3.0-only
#include "panel.h"
#include "version.h"
#include "sysex.h"
#include "bsp/chip/fm1_flash_policy.h"
#include "src/storage.c"
#include "../sim/entry.c"

static fm1panel_t panel;
static const int8_t matrix[6][FM1P_NCOL] = FM1P_KEYMAP_INIT;
static fm1p_edges_t keys, buttons;
static uint32_t now_ms, saved;
static fm1sx_in_t incoming;
static fm1sx_out_t outgoing;
#define FM1SX_OTA_C "bsp/chip/ota.c"
#define FM1SX_OTA_IN incoming
#define FM1SX_OTA_OUT outgoing
#define FM1SX_OTA_MS() now_ms
#include "sysex_ota.h"

// Use the same two-sector journal and saved takes as the device.
static uint8_t nor[0x100000];
static int staged, flash_ok = 1;
static uint32_t dirty;
#define fl_write st_prog
#define ls_erase_resume st_erase
#include "../firmware/resume.c"

static int st_read(uint32_t off, void *dst, uint32_t n) {
    if (!FL_IN(off, n, LS_JOURNAL, LS_JOURNAL + 2*LS_SECTOR)) return -1;
    memcpy(dst, nor + off, n);
    return 0;
}
static int st_erase(uint32_t off) {
    if (off != LS_JOURNAL && off != LS_JOURNAL + LS_SECTOR) return -1;
    memset(nor + off, 255, LS_SECTOR);
    dirty++;
    return 0;
}
static int st_prog(uint32_t off, const void *src, uint32_t n) {
    if (!FL_IN(off, n, LS_JOURNAL, LS_JOURNAL + 2*LS_SECTOR)) return -1;
    for (uint32_t i = 0; i < n; i++) if (nor[off+i] != 255) return -1;
    memcpy(nor + off, src, n);
    dirty++;
    return 0;
}
static int restore(const uint8_t *data, uint32_t n) {
    if (n != sizeof nor) return 0;
    memmove(nor, data, n);
    return staged = 1;
}
static uint8_t *flash_bytes(void) { return nor; }
static uint32_t flash_count(void) { return dirty; }

static void draw(void) {
    LS_View *v = &ls.v;
    uint32_t mode = ls_mode(v->now.id, v->now.palette, v->playback, v->english);
    if (saved != v->revision) {
        LS_Book book;
        ls_copy_book(&book);
        int ok = ls_append(mode, v->now.seed, &book);
        ls_tip(ok ? L_SAVED : L_TEMP, v->savedSlot);
        saved = v->revision;
    }
    ls_remember(mode, v->now.seed, !v->opening && !v->play && !v->whites && !ls.cascade && idle_frames > FS, now_ms);
    uint32_t b = ls_buttons(v), k = ls_lamps(v);
    for (int i = 0; i < FM1P_NB; i++)
        fm1p_led_id(&panel, matrix[0], panel.btn_id[i], i != L_PLAY && (b >> i & 1) ? FM1P_LED_LIT : 0);
    panel.led_play_green = v->play ? FM1P_LED_LIT : 0;
    for (int i = 0; i < FM1P_NKEY; i++)
        fm1p_led_id(&panel, matrix[0], FM1P_NB + i, k >> i & 1 ? FM1P_LED_LIT : 0);
    fm1p_lcd_out_native(&panel, display());
}
static void init_panel(int demo) {
    if (!staged) memset(nor, 255, sizeof nor);
    dirty = staged = saved = now_ms = 0;
    buttons.prev = keys.prev = 0;
    fm1p_panel_default(&panel);
    fm1sx_in_init(&incoming, fm1sx_is_mupg);
    fm1sx_out_reset(&outgoing);
    if (!panel.master) panel.master = 800;
    ls_scan();
    boot(ls_store.last.mode ? ls_store.last.seed : 1, ls_store.last.mode);
    if (!ls_restore_book(&ls_store.book)) ls_store.enabled = 0;
    ls_opening_start();
    draw();
}
static void tick(uint32_t ms) {
    now_ms = ms;
    ota_service();
    uint32_t down, up;
    fm1p_edges(&buttons, fm1p_labels(&panel, panel.buttons),
               fm1p_labels(&panel, fm1p_take_button_taps(&panel)), &down, &up);
    for (int i = 0; i < FM1P_NB; i++)
        if ((down | up) >> i & 1) input(1, i, down >> i & 1);
    for (int i = 0; i < FM1P_NENC; i++) {
        int d = fm1p_take_role(&panel, i);
        if (d) input(0, i, d);
    }
    fm1p_edges(&keys, panel.keys, fm1p_take_key_taps(&panel), &down, &up);
    for (int i = 0; i < FM1P_NKEY; i++)
        if ((down | up) >> i & 1) input(2, i, down >> i & 1);
}
static void audio_block(int16_t *dst, uint32_t n) {
    int gain = ls_bound(panel.master, 0, 1023);
    while (n >= FM1P_BLOCK) {
        int32_t *src = process_audio();
        for (int i = 0; i < 2*FM1P_BLOCK; i++)
            *dst++ = ls_bound(src[i] * gain / 1023, -32768, 32767);
        n -= FM1P_BLOCK;
    }
}
static int midi_receive(uint32_t pkt) { return fm1sx_in_pkt(&incoming, pkt); }
static int midi_take(uint32_t *pkt) { return fm1sx_take(&outgoing, pkt); }
static void readout(char *buf, uint32_t n) {
    snprintf(buf, n, "theme %u texture %u tempo %u play %u slots %u",
             ls.v.now.id + 1, ls.v.now.palette + 1, ls.v.now.bpm, ls.v.play, ls.v.slots);
}

uint32_t fm1core_labels_epoch(void) {
    return ls.v.page == L_MIX ? 1 : ls.v.page == L_PATCH ? 2 : 0;
}
const char *fm1core_label(int32_t which) {
    static const char *volume[] = {"LEVEL 1", "LEVEL 2", "LEVEL 3", "LEVEL 4"};
    static const char *patches[] = {"VOICE 1", "VOICE 2", "VOICE 3", "VOICE 4"};
    static const char *roles[] = {"TEMPO", "TEXTURE", "THEME"};
    if (which >= 0 && which < FM1P_E_K1) return roles[which];
    if (which < FM1P_E_K1 || which > FM1P_E_K4) return NULL;
    return (ls.v.page == L_MIX ? volume : patches)[which - FM1P_E_K1];
}

FM1CORE_EXPORT const fm1core_t *fm1core_get(uint32_t abi) {
    static const fm1core_t core = {
        .abi_version = FM1CORE_ABI, .id = FM1CORE_ID, .name = "LiuShang",
        .version = FM1CORE_VERSION, .license = FM1CORE_LICENSE, .family = FM1CORE_FAMILY,
        .source_url = FM1CORE_SOURCE_URL("https://github.com/du-song/liushang"),
        .button_names = {"FX","SCL","ENV","LFO","EDIT","GLO","HOME","SAVE","ARP","SEQ","PLAY","REC","OCT-","OCT+"},
        .panel = &panel, .keymap = matrix[0], .init = init_panel, .tick = tick,
        .frame = draw, .audio = audio_block, .ui_info = readout,
        .midi_in = midi_receive, .midi_out_take = midi_take,
        .flash_size = sizeof nor, .flash = flash_bytes, .flash_dirty = flash_count, .flash_stage = restore,
    };
    return abi == FM1CORE_ABI ? &core : NULL;
}

// WASI malloc uses the linker's initial heap. RemoteFM1 forbids memory.grow.
void *sbrk(intptr_t increment)
{
    return increment ? (void *)-1 : (void *)(__builtin_wasm_memory_size(0) * 65536u);
}
// WASI libc probes for entropy at startup. Report the unsupported call.
#include <wasi/api.h>
int32_t __imported_wasi_snapshot_preview1_random_get(int32_t buf, int32_t n)
{
    return __WASI_ERRNO_NOSYS;
}
