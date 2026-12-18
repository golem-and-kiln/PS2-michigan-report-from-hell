#ifndef FIELD_STAGE_LOADER_H
#define FIELD_STAGE_LOADER_H

#include "common.h"
#include "types/core.h"

typedef struct MichStageUiSlot {
    u8 reserved_00[0x0C];
    u32 entry_offset;
    s32 entry_handle;
    u8 reserved_14[0x290];
    f32 bar_width_top;
    u8 reserved_2a8[0x0C];
    f32 bar_width_bottom;
    u8 reserved_2b8[0x3E8];
} MichStageUiSlot;

typedef struct MichStageMenuSubpanel {
    s32 alloc_primary_addr;
    s32 reserved_04;
    s32 mode;
    s32 prev_mode;
    s32 ui_slots_addr;
    s32 reserved_14;
    MichRectConfig sound_rects[2];
} MichStageMenuSubpanel;

typedef struct MichStagePromptPanel {
    s32 reserved_00;
    MichArchiveHeader *yoshi_archive;
    u8 load_request[0x110];
    s32 phase;
    s32 cursor_choice;
    s32 wait_timer;
    s32 display_timer;
    s32 load_handle;
    MichRectConfig sound_rect;
    u8 reserved_140[0x20];
    u8 actor_primary[0xF0];
    u8 actor_secondary[0xF0];
    u8 actor_tertiary[0xF0];
} MichStagePromptPanel;

typedef struct MichInvSlot {
    s8 item_id;
    s8 count;
    s8 category;
} MichInvSlot;

typedef struct MichInventoryMenu {
    MichArchiveHeader *archive;
    s32 frame_counter;
    s32 state_08;
    s32 menu_state;
    s32 item_count;
    s32 scroll_offset;
    s32 cursor_row;
    s32 visible_count;
    s32 selected_idx;
    s32 sub_choice;
    s32 sub_flag;
    s32 sub_timer;
    s32 health;
    s32 result;
    f32 pos_x;
    f32 pos_y;
    f32 target_x;
    f32 target_y;
    s32 source_slots_addr;
    u8 reserved_4c[0x180];
    MichInvSlot slots[64];
    s32 ui_slots_addr;
    s32 actor_ctx_addr;
    MichRectConfig sound_rects[2];
    s32 displayed_hp_pct;
    s32 max_hp;
    f32 hp_interp_rem;
} MichInventoryMenu;

typedef struct MichStageActorBridge {
    u8 reserved_00[0x5A0];
    s32 child_actor_addr;
} MichStageActorBridge;

typedef struct MichStageActorTint {
    u8 reserved_00[0x80];
    u8 red;
    u8 green;
    u8 blue;
    u8 alpha;
} MichStageActorTint;

typedef struct MichActorEventHeader {
    u8 reserved_00[0x28D];
    s8 event_flag;
} MichActorEventHeader;

typedef struct MichPadButtonView {
    u8 reserved_00[0x132];
    u16 curr_buttons;
    u16 trig_buttons;
    u8 reserved_136[0x0C];
    u16 sub_curr_buttons;
    u16 sub_trig_buttons;
} MichPadButtonView;

typedef struct MichGlyphTextPair {
    u16 *line1;
    u16 *line2;
} MichGlyphTextPair;

#endif /* FIELD_STAGE_LOADER_H */
