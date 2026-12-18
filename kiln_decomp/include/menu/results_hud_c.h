#ifndef MENU_RESULTS_HUD_C_H
#define MENU_RESULTS_HUD_C_H

#include "common.h"

#define MENU_HUD_BADGE_RGBA      0x80808080U
#define MENU_HUD_BADGE_Z_HI      0xFFFFFFF0ULL
#define MENU_INV_FLAG_BIT0       0x00000001U
#define MENU_INV_FLAG_BIT1       0x00000002U
#define MENU_INV_FLAG_BIT2       0x00000004U
#define MENU_INV_FLAG_BIT5       0x00000020U
#define MENU_INV_FLAG_BIT6       0x00000040U
#define MENU_INV_FLAG_BIT10      0x00000400U
#define MENU_INV_FLAG_BIT14      0x00004000U
#define MENU_INV_FLAG_BIT16      0x00010000U
#define MENU_INV_FLAG_BIT31      0x80000000U
#define MENU_INV_INTERACT_SFX_ID 0x3B3

typedef struct MenuHudDimPair {
    s16 w;
    s16 h;
} MenuHudDimPair;

typedef struct MenuHudQuadPacket {
    u8 reserved_00[0x38];
    u32 rgba;
    f32 q;
    u16 x0;
    u16 y0;
    u32 z0;
    f32 s1;
    f32 t1;
    u16 x1;
    u16 y1;
    u32 z1;
} MenuHudQuadPacket;

typedef struct MenuInvCell {
    s16 flag;
    s8 type;
    s8 pad_03;
} MenuInvCell;

typedef struct MenuInvAttrPair {
    s8 row;
    s8 col;
} MenuInvAttrPair;

typedef struct MenuInvItemMap {
    s16 key;
    s16 value;
} MenuInvItemMap;

typedef struct MenuInvTargetNode {
    u8 reserved_00[0x70];
    f32 pos[3];
} MenuInvTargetNode;

typedef struct MenuInvStageRef {
    u8 reserved_00[0x2524];
    s32 target_2524;
    u8 reserved_2528[0x58];
    u8 grid_dim_x;
    u8 reserved_2581[0x03];
    u8 grid_dim_y;
    u8 reserved_2585[0x03];
    s32 viewport_2588;
} MenuInvStageRef;

typedef void (*MenuInvActionCallback)(void);

typedef struct MenuInventoryObj {
    s32 stage_addr;
    s32 actor_addr;
    u8 reserved_08[0x08];
    f32 vec_10[3];
    u8 reserved_1c[0x04];
    f32 pos[3];
    u8 reserved_2c[0x04];
    s32 target_node_addr;
    s32 callbacks_addr;
    s32 cur_row;
    s32 cur_col;
    u8 reserved_40[0x04];
    s32 selected_action_id;
    u8 rows;
    u8 cols;
    u8 map_count;
    u8 reserved_4b[0x05];
    s32 default_cells_addr;
    s32 active_cells_addr;
    s32 cell_attrs_addr;
    s32 item_map_addr;
    f32 move_speed;
    s16 step_timer;
    u16 grid_dims_packed;
    s32 stage_val_2588;
    u8 reserved_6c[0x01];
    s8 anim_state;
    s8 prev_anim_state;
    s8 saved_anim_state;
    u8 reserved_70[0x06];
    s16 repeat_timer;
    s16 repeat_limit;
    u8 reserved_7a[0x36];
    s32 launch_speed_b0;
    s16 anim_timer_b4;
    s8 sub_mode_b6;
    s8 phase_state_b7;
    u8 reserved_b8[0x04];
    u32 flags;
} MenuInventoryObj;

#endif /* MENU_RESULTS_HUD_C_H */
