/* state_log.c: live Evergrace telemetry for --log, F8 Debug overlay, and crash dumps. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "port/host.h"
#include "port/overlay.h"
#include "port/platform.h"

extern void mich_recomp_get_pc_ra(uint32_t *pc, uint32_t *ra);
extern uint32_t mich_game_frame_counter(void);
extern int mich_is_in_gameplay_c(void);

#define MICH_MENU_GP_STATE_ADDR 0x002572B8u
#define MICH_SCENE_GRID_ADDR    0x00297C00u

static uint32_t read_ee_u32(uint32_t addr) {
    uint32_t v = 0;
    uint32_t off = addr & 0x01FFFFFFu;
    if (ee_ram != NULL && off + 4u <= 0x02000000u) {
        memcpy(&v, ee_ram + off, sizeof(v));
    }
    return v;
}

static uint8_t read_ee_u8(uint32_t addr) {
    uint32_t off = addr & 0x01FFFFFFu;
    if (ee_ram != NULL && off < 0x02000000u) {
        return ee_ram[off];
    }
    return 0;
}

static float read_ee_f32(uint32_t addr) {
    uint32_t bits = read_ee_u32(addr);
    float f = 0.0f;
    memcpy(&f, &bits, sizeof(f));
    return f;
}

void er_game_state(char *line, size_t size) {
    uint32_t pc = 0, ra = 0;
    float px, py, pz, yaw;
    uint8_t move_mode;

    if (line == NULL || size == 0) {
        return;
    }
    mich_recomp_get_pc_ra(&pc, &ra);
    px = read_ee_f32(MICH_SCENE_GRID_ADDR + 0x00u);
    py = read_ee_f32(MICH_SCENE_GRID_ADDR + 0x04u);
    pz = read_ee_f32(MICH_SCENE_GRID_ADDR + 0x08u);
    yaw = 0.0f;
    move_mode = read_ee_u8(MICH_MENU_GP_STATE_ADDR);
    snprintf(line, size,
             "recomp pc=0x%08X ra=0x%08X vb=%llu gp_play=%d mode=%u pos=%.2f,%.2f,%.2f yaw=%.3f",
             pc, ra, (unsigned long long)port_vblank_count(),
             mich_is_in_gameplay_c(), (unsigned)move_mode, px, py, pz, yaw);
}

void er_game_readout(PortGameReadout *out) {
    uint32_t rig_ptr;
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    rig_ptr = read_ee_u32(MICH_MENU_GP_STATE_ADDR);
    out->frame = mich_game_frame_counter();
    out->menu = mich_is_in_gameplay_c() ? 0 : 1;
    out->status = (unsigned)read_ee_u8(MICH_MENU_GP_STATE_ADDR);
    out->map_loaded = (rig_ptr != 0u) ? 1 : 0;
    out->x = read_ee_f32(MICH_SCENE_GRID_ADDR + 0x00u);
    out->y = read_ee_f32(MICH_SCENE_GRID_ADDR + 0x04u);
    out->z = read_ee_f32(MICH_SCENE_GRID_ADDR + 0x08u);
    out->heading = 0.0f;
}

void er_game_dump(FILE *file) {
    uint32_t pc = 0, ra = 0;
    if (file == NULL) {
        return;
    }
    mich_recomp_get_pc_ra(&pc, &ra);
    fprintf(file,
            "  \"game\": {\"stage\":\"recomp_live\",\"pc\":\"0x%08X\",\"ra\":\"0x%08X\",\"vblank\":%llu,\"in_gameplay\":%d}\n",
            pc, ra, (unsigned long long)port_vblank_count(), mich_is_in_gameplay_c());
}
