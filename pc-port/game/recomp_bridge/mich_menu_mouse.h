#ifndef MICH_MENU_MOUSE_H
#define MICH_MENU_MOUSE_H

#include <cstdint>
#include "ps2_runtime.h"

namespace mich_menu_mouse
{
    void installHooks(void (*installer)(uint32_t addr, PS2Runtime::RecompiledFunction fn));
    void onFrameEnd(uint8_t *rdram);
    void applyPadOverlay(uint8_t *rdram, uint8_t *padBuf, bool inGameplay);
} // namespace mich_menu_mouse

#endif /* MICH_MENU_MOUSE_H */
