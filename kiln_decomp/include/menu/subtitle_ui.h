#ifndef MENU_SUBTITLE_UI_H
#define MENU_SUBTITLE_UI_H

#include "common.h"

#define MENU_PAD_BTN_UP   0x1000U
#define MENU_PAD_BTN_DOWN 0x4000U

typedef struct MenuPadStateView {
    u8 reserved_00[0x132];
    u16 btn_down_a;
    u16 btn_held_a;
    u8 reserved_136[0x0C];
    u16 btn_down_b;
    u16 btn_held_b;
} MenuPadStateView;

typedef struct MenuCostumeEntry {
    char label[24];
    s16 unlocked;
} MenuCostumeEntry;

#endif /* MENU_SUBTITLE_UI_H */
