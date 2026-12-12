#include "mich_menu_mouse.h"
#include "ps2_recomp_pc_hooks.h"

#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

extern "C" {
#include "port/controls.h"
#include "port/host.h"
#include "port/platform.h"
}

namespace
{
    // Active-low DualShock button bits matching port/sdk/controls.c layout:
    // padBuf[2]: bit3 = START (0x08), bit4 = UP (0x10), bit5 = RIGHT (0x20),
    //            bit6 = DOWN (0x40), bit7 = LEFT (0x80)
    // padBuf[3]: bit4 = TRIANGLE (0x10), bit5 = CIRCLE (0x20), bit6 = CROSS (0x40), bit7 = SQUARE (0x80)
    constexpr uint8_t kPad2Start = 0x08u;
    constexpr uint8_t kPad2Up = 0x10u;
    constexpr uint8_t kPad2Down = 0x40u;
    constexpr uint8_t kPad3Circle = 0x20u;
    constexpr uint8_t kPad3Cross = 0x40u;

    constexpr uint32_t kMenuGpState002Addr = 0x0025722Cu;
    constexpr uint32_t kMenuGpState003Addr = 0x002572B8u;
    constexpr uint64_t kIntroSkipCooldownTicks = 6u;
    constexpr Uint32 kCursorIdleHideMs = 1000u;

    bool g_pending_title_intro_skip = false;
    bool menu_cursor_visible = false;
    SDL_Cursor *g_retroCursor = nullptr;
    Uint32 g_lastCursorMoveMs = 0u;
    uint64_t g_lastIntroSkipTick = 0u;
    uint32_t g_frameTick = 0u;
    int g_prevCursorX = -1;
    int g_prevCursorY = -1;
    uint8_t g_pulseCrossFrames = 0u;
    uint8_t g_pulseStartFrames = 0u;
    uint8_t g_pulseCircleFrames = 0u;
    uint8_t g_pulseUpFrames = 0u;
    uint8_t g_pulseDownFrames = 0u;

    void Cursor_Init(void)
    {
        if (g_retroCursor)
            return;
        static const uint32_t pixels[16 * 16] = {
            0xFFFFFFFFu, 0xFF000000u, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0xFFFFFFFFu, 0xFFFFFFFFu, 0xFF000000u, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFF000000u, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFF000000u, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFF000000u, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFF000000u, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFF000000u, 0, 0, 0, 0, 0, 0, 0, 0,
            0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFF000000u, 0xFF000000u, 0xFF000000u, 0, 0, 0, 0, 0, 0, 0, 0,
            0xFFFFFFFFu, 0xFFFFFFFFu, 0xFF000000u, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFF000000u, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0xFF000000u, 0xFF000000u, 0, 0xFF000000u, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFF000000u, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0, 0, 0, 0, 0xFF000000u, 0xFF000000u, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        };
        SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormatFrom(
            const_cast<uint32_t *>(pixels), 16, 16, 32, 16 * 4, SDL_PIXELFORMAT_ARGB8888);
        if (surf)
        {
            g_retroCursor = SDL_CreateColorCursor(surf, 0, 0);
            SDL_FreeSurface(surf);
        }
    }

    void Cursor_Update(bool inGameplay, bool valid, int mx, int my)
    {
        if (inGameplay)
        {
            menu_cursor_visible = false;
            return;
        }
        Cursor_Init();
        const Uint32 now = SDL_GetTicks();
        if (valid && (mx != g_prevCursorX || my != g_prevCursorY))
        {
            g_prevCursorX = mx;
            g_prevCursorY = my;
            g_lastCursorMoveMs = now;
        }
        const bool wantVisible = valid && (now - g_lastCursorMoveMs < kCursorIdleHideMs);
        menu_cursor_visible = wantVisible;
        if (!SDL_GetRelativeMouseMode())
            SDL_ShowCursor(menu_cursor_visible ? SDL_ENABLE : SDL_DISABLE);
        if (menu_cursor_visible && g_retroCursor && SDL_GetCursor() != g_retroCursor)
            SDL_SetCursor(g_retroCursor);
    }

    void WindowToVirtualUI(float px, float py, int winW, int winH, float *outVx, float *outVy)
    {
        if (winW <= 0)
            winW = 640;
        if (winH <= 0)
            winH = 480;
        const float aspect = port_widescreen() ? (16.0f / 9.0f) : (4.0f / 3.0f);
        float viewW = static_cast<float>(winW);
        float viewH = viewW / aspect;
        if (viewH > static_cast<float>(winH))
        {
            viewH = static_cast<float>(winH);
            viewW = viewH * aspect;
        }
        const float offX = (static_cast<float>(winW) - viewW) * 0.5f;
        const float offY = (static_cast<float>(winH) - viewH) * 0.5f;
        const float nx = (px - offX) / std::max(1.0f, viewW);
        const float ny = (py - offY) / std::max(1.0f, viewH);
        if (outVx)
            *outVx = std::clamp(nx, 0.0f, 1.0f) * 640.0f;
        if (outVy)
            *outVy = std::clamp(ny, 0.0f, 1.0f) * 448.0f;
    }

    bool isFilteredIntroScancode(SDL_Scancode sc)
    {
        switch (sc)
        {
        case SDL_SCANCODE_LCTRL:
        case SDL_SCANCODE_RCTRL:
        case SDL_SCANCODE_LSHIFT:
        case SDL_SCANCODE_RSHIFT:
        case SDL_SCANCODE_LALT:
        case SDL_SCANCODE_RALT:
        case SDL_SCANCODE_LGUI:
        case SDL_SCANCODE_RGUI:
        case SDL_SCANCODE_CAPSLOCK:
        case SDL_SCANCODE_NUMLOCKCLEAR:
        case SDL_SCANCODE_SCROLLLOCK:
        case SDL_SCANCODE_ESCAPE:
        case SDL_SCANCODE_UP:
        case SDL_SCANCODE_DOWN:
        case SDL_SCANCODE_LEFT:
        case SDL_SCANCODE_RIGHT:
        case SDL_SCANCODE_W:
        case SDL_SCANCODE_A:
        case SDL_SCANCODE_S:
        case SDL_SCANCODE_D:
            return true;
        default:
            break;
        }
        if (sc >= SDL_SCANCODE_F1 && sc <= SDL_SCANCODE_F12)
            return true;
        if (sc >= SDL_SCANCODE_F13 && sc <= SDL_SCANCODE_F24)
            return true;
        return false;
    }

    bool FeedIntroKey(uint8_t *rdram)
    {
        (void)rdram;
        if (g_frameTick - g_lastIntroSkipTick < kIntroSkipCooldownTicks)
            return false;

        int numKeys = 0;
        const Uint8 *keys = SDL_GetKeyboardState(&numKeys);
        if (!keys)
            return false;

        for (int sc = 4; sc < numKeys; ++sc)
        {
            if (keys[sc] && !isFilteredIntroScancode(static_cast<SDL_Scancode>(sc)))
            {
                g_lastIntroSkipTick = g_frameTick;
                return true;
            }
        }
        return false;
    }

    void updateBootVideoModeHover(uint8_t *rdram, float vx, float vy)
    {
        if (!rdram)
            return;
        // Boot Language (4 items: English/Francais/Italiano/Espanol) & 50/60Hz selector
        const uint8_t inBootMenu = rdram[kMenuGpState003Addr & PS2_RAM_MASK];
        if (inBootMenu == 0u)
            return;

        if (vx >= 160.0f && vx <= 480.0f)
        {
            if (vy >= 75.0f && vy < 145.0f)
                rdram[kMenuGpState002Addr & PS2_RAM_MASK] = 0u;
            else if (vy >= 145.0f && vy < 215.0f)
                rdram[kMenuGpState002Addr & PS2_RAM_MASK] = 1u;
            else if (vy >= 215.0f && vy < 285.0f)
                rdram[kMenuGpState002Addr & PS2_RAM_MASK] = 2u;
            else if (vy >= 285.0f && vy <= 360.0f)
                rdram[kMenuGpState002Addr & PS2_RAM_MASK] = 3u;
        }
    }
} // namespace

namespace mich_menu_mouse
{
    void installHooks(void (*installer)(uint32_t addr, PS2Runtime::RecompiledFunction fn))
    {
        (void)installer;
        Cursor_Init();
    }

    void onFrameEnd(uint8_t *rdram)
    {
        ++g_frameTick;
        if (g_pending_title_intro_skip && rdram)
        {
            g_pending_title_intro_skip = false;
            port_controls_suppress_menu_cross();
        }
        port_controls_menu_mouse_end_frame();
    }

    void applyPadOverlay(uint8_t *rdram, uint8_t *padBuf, bool inGameplay)
    {
        if (!padBuf)
            return;

        PortMenuMouse mm{};
        const int valid = port_controls_menu_mouse_state(&mm);
        int rawX = static_cast<int>(mm.x);
        int rawY = static_cast<int>(mm.y);
        SDL_Window *win = SDL_GetMouseFocus();
        if (win)
            SDL_GetMouseState(&rawX, &rawY);
        Cursor_Update(inGameplay, valid != 0, rawX, rawY);

        if (inGameplay)
        {
            g_pending_title_intro_skip = false;
            return;
        }

        if (valid)
        {
            float vx = mm.x;
            float vy = mm.y;
            if (win)
            {
                int w = 640, h = 480;
                SDL_GetWindowSize(win, &w, &h);
                WindowToVirtualUI(static_cast<float>(rawX), static_cast<float>(rawY), w, h, &vx, &vy);
            }
            if (mm.moved)
                updateBootVideoModeHover(rdram, vx, vy);

            if (mm.left_pressed)
            {
                g_pulseCrossFrames = 2u;
                g_pulseStartFrames = 2u;
                g_pending_title_intro_skip = true;
            }
            if (mm.right_pressed)
                g_pulseCircleFrames = 2u;
        }

        const bool inBootMenu = (rdram != nullptr) && (rdram[kMenuGpState003Addr & PS2_RAM_MASK] != 0u);
        if (!inBootMenu && g_frameTick < 2400u && FeedIntroKey(rdram))
        {
            g_pulseStartFrames = 2u;
            g_pending_title_intro_skip = true;
            port_controls_suppress_menu_cross();
        }

        if (g_pulseStartFrames > 0u)
        {
            padBuf[2] &= static_cast<uint8_t>(~kPad2Start);
            --g_pulseStartFrames;
        }
        if (g_pulseCrossFrames > 0u)
        {
            padBuf[3] &= static_cast<uint8_t>(~kPad3Cross);
            --g_pulseCrossFrames;
        }
        if (g_pulseCircleFrames > 0u)
        {
            padBuf[3] &= static_cast<uint8_t>(~kPad3Circle);
            --g_pulseCircleFrames;
        }
        if (g_pulseUpFrames > 0u)
        {
            padBuf[2] &= static_cast<uint8_t>(~kPad2Up);
            --g_pulseUpFrames;
        }
        if (g_pulseDownFrames > 0u)
        {
            padBuf[2] &= static_cast<uint8_t>(~kPad2Down);
            --g_pulseDownFrames;
        }
    }
} // namespace mich_menu_mouse
