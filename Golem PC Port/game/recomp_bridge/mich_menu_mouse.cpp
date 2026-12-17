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
    SDL_Cursor *g_blankCursor = nullptr;
    bool g_hasCursorActivity = false;
    Uint32 g_lastCursorMoveMs = 0u;
    uint64_t g_lastIntroSkipTick = 0u;
    uint32_t g_frameTick = 0u;
    int g_prevCursorX = -99999;
    int g_prevCursorY = -99999;
    uint8_t g_pulseCrossFrames = 0u;
    uint8_t g_pulseStartFrames = 0u;
    uint8_t g_pulseCircleFrames = 0u;
    uint8_t g_pulseUpFrames = 0u;
    uint8_t g_pulseDownFrames = 0u;

    void Cursor_Init(void)
    {
        if (!g_blankCursor)
        {
            SDL_Surface *bsurf = SDL_CreateRGBSurfaceWithFormat(0, 1, 1, 32, SDL_PIXELFORMAT_RGBA32);
            if (bsurf)
            {
                if (SDL_MUSTLOCK(bsurf))
                    SDL_LockSurface(bsurf);
                *static_cast<Uint32 *>(bsurf->pixels) = SDL_MapRGBA(bsurf->format, 0, 0, 0, 0);
                if (SDL_MUSTLOCK(bsurf))
                    SDL_UnlockSurface(bsurf);
                g_blankCursor = SDL_CreateColorCursor(bsurf, 0, 0);
                SDL_FreeSurface(bsurf);
            }
            if (!g_blankCursor)
            {
                static const Uint8 zeroData[1] = {0};
                static const Uint8 zeroMask[1] = {0};
                g_blankCursor = SDL_CreateCursor(zeroData, zeroMask, 8, 1, 0, 0);
            }
        }
        if (g_retroCursor)
            return;
        constexpr int kCursorGridW = 12;
        constexpr int kCursorGridH = 19;
        constexpr int kBlockPx = 2;
        constexpr int kSurfDim = 64;
        static const char *kCursorBitmap[kCursorGridH] = {
            "#           ",
            "##          ",
            "#.#         ",
            "#..#        ",
            "#...#       ",
            "#....#      ",
            "#.....#     ",
            "#......#    ",
            "#.......#   ",
            "#........#  ",
            "#.........# ",
            "#..........#",
            "#......#####",
            "#...#..#    ",
            "#..# #..#   ",
            "#.#  #..#   ",
            "##    #..#  ",
            "      #..#  ",
            "       ##   ",
        };
        SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormat(0, kSurfDim, kSurfDim, 32, SDL_PIXELFORMAT_RGBA32);
        if (surf)
        {
            const Uint32 black = SDL_MapRGBA(surf->format, 0, 0, 0, 255);
            const Uint32 white = SDL_MapRGBA(surf->format, 255, 255, 255, 255);
            const Uint32 clear = SDL_MapRGBA(surf->format, 0, 0, 0, 0);
            if (SDL_MUSTLOCK(surf))
                SDL_LockSurface(surf);
            auto *base = static_cast<uint8_t *>(surf->pixels);
            for (int py = 0; py < kSurfDim; ++py)
            {
                auto *rowDst = reinterpret_cast<Uint32 *>(base + py * surf->pitch);
                for (int px = 0; px < kSurfDim; ++px)
                    rowDst[px] = clear;
            }
            for (int gy = 0; gy < kCursorGridH; ++gy)
            {
                const char *row = kCursorBitmap[gy];
                for (int gx = 0; gx < kCursorGridW; ++gx)
                {
                    const char ch = row[gx];
                    const Uint32 color = (ch == '#') ? black : (ch == '.') ? white : clear;
                    for (int sy = 0; sy < kBlockPx; ++sy)
                    {
                        auto *dst = reinterpret_cast<Uint32 *>(base + (gy * kBlockPx + sy) * surf->pitch);
                        for (int sx = 0; sx < kBlockPx; ++sx)
                            dst[gx * kBlockPx + sx] = color;
                    }
                }
            }
            if (SDL_MUSTLOCK(surf))
                SDL_UnlockSurface(surf);
            g_retroCursor = SDL_CreateColorCursor(surf, 0, 0);
            SDL_FreeSurface(surf);
        }
    }

    void Cursor_HideNow(void)
    {
        menu_cursor_visible = false;
        g_hasCursorActivity = false;
        g_prevCursorX = -99999;
        g_prevCursorY = -99999;
        Cursor_Init();
        if (g_blankCursor)
            SDL_SetCursor(g_blankCursor);
        SDL_ShowCursor(SDL_DISABLE);
    }

    void Cursor_Update(bool inGameplay, bool valid, int mx, int my)
    {
        if (inGameplay)
        {
            Cursor_HideNow();
            return;
        }
        Cursor_Init();
        const Uint32 now = SDL_GetTicks();
        if (valid)
        {
            if (g_prevCursorX == -99999)
            {
                g_prevCursorX = mx;
                g_prevCursorY = my;
            }
            else if ((mx - g_prevCursorX) > 2 || (g_prevCursorX - mx) > 2 ||
                     (my - g_prevCursorY) > 2 || (g_prevCursorY - my) > 2)
            {
                g_prevCursorX = mx;
                g_prevCursorY = my;
                g_lastCursorMoveMs = now;
                g_hasCursorActivity = true;
            }
        }
        const bool wantVisible = valid && g_hasCursorActivity && (now - g_lastCursorMoveMs < kCursorIdleHideMs);
        menu_cursor_visible = wantVisible;
        if (!SDL_GetRelativeMouseMode())
        {
            if (menu_cursor_visible)
            {
                if (g_retroCursor && SDL_GetCursor() != g_retroCursor)
                    SDL_SetCursor(g_retroCursor);
                SDL_ShowCursor(SDL_ENABLE);
            }
            else
            {
                if (g_blankCursor && SDL_GetCursor() != g_blankCursor)
                    SDL_SetCursor(g_blankCursor);
                SDL_ShowCursor(SDL_DISABLE);
            }
        }
        else
        {
            if (g_blankCursor)
                SDL_SetCursor(g_blankCursor);
            SDL_ShowCursor(SDL_DISABLE);
        }
    }

    void WindowToVirtualUI(float px, float py, int winW, int winH, float *outVx, float *outVy)
    {
        if (winW <= 0)
            winW = 640;
        if (winH <= 0)
            winH = 480;
        const float aspect = port_widescreen() ? port_widescreen_aspect() : (4.0f / 3.0f);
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
