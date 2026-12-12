/* quicksave.c: Evergrace PC quick-save slot persistence + F2/F4 hotkey bridge. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <sys/stat.h>
#endif

#include "mich_quicksave.h"
#include "port/controls.h"
#include "port/host.h"
#include "port/platform.h"
#include "port/savestate.h"
#include "port/settings.h"

#define MICH_QUICKSAVE_MAGIC 0x4D495153u /* "MIQS" */

typedef struct {
    uint32_t magic;
    uint32_t vblank;
    float pos[3];
    float heading;
    uint32_t in_gameplay;
} EgQuickMeta;

static void ensure_quicksave_dir(char *dir, size_t size) {
    snprintf(dir, size, "%s/quicksave", port_data_dir());
#ifdef _WIN32
    _mkdir(dir);
#else
    mkdir(dir, 0755);
#endif
}

static void quick_slot_path(int slot, char *out, size_t size) {
    char dir[1024];
    ensure_quicksave_dir(dir, sizeof(dir));
    snprintf(out, size, "%s/slot_%d.bin", dir, slot);
}

int port_quick_write(int slot, const void *data, size_t size) {
    char path[1152], tmp[1168];
    FILE *f;

    if (data == NULL || size == 0 || slot < 0 || slot >= 16) {
        return 0;
    }
    quick_slot_path(slot, path, sizeof(path));
    snprintf(tmp, sizeof(tmp), "%s.tmp", path);
    f = fopen(tmp, "wb");
    if (f == NULL) {
        return 0;
    }
    if (fwrite(data, 1, size, f) != size || fflush(f) != 0) {
        fclose(f);
        remove(tmp);
        return 0;
    }
    fclose(f);
#ifdef _WIN32
    MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
#else
    rename(tmp, path);
#endif
    return 1;
}

int port_quick_read(int slot, void *data, size_t max_size) {
    char path[1152];
    FILE *f;
    size_t got;

    if (data == NULL || max_size == 0 || slot < 0 || slot >= 16) {
        return 0;
    }
    quick_slot_path(slot, path, sizeof(path));
    f = fopen(path, "rb");
    if (f == NULL) {
        return 0;
    }
    got = fread(data, 1, max_size, f);
    fclose(f);
    return got > 0 ? 1 : 0;
}

void mich_quicksave_poll(int in_gameplay) {
    /* Snapshot lightweight player coordinates alongside savestate requests when playing. */
    if (in_gameplay && port_mpeg_state_busy() == NULL && port_state_wanted()) {
        EgQuickMeta meta;
        memset(&meta, 0, sizeof(meta));
        meta.magic = MICH_QUICKSAVE_MAGIC;
        meta.vblank = (uint32_t)port_vblank_count();
        meta.in_gameplay = 1u;
        if (ee_ram != NULL) {
            /* Zero-initialize position metadata; updated once Michigan's scene-grid/player coords settle. */
            memset(meta.pos, 0, sizeof(meta.pos));
            meta.heading = 0.0f;
            /* Read g_MenuGpState_003 (0x002572B8) into meta.pos[0] slot bits if non-zero for state diagnostics. */
            memcpy(&meta.pos[0], ee_ram + 0x002572B8u, sizeof(uint32_t));
        }
        port_quick_write(0, &meta, sizeof(meta));
    }
}
