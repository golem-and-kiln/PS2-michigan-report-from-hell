#include "mich_port_hooks.h"
#include "mich_menu_mouse.h"
#include "ps2_recomp_pc_hooks.h"
#include "ps2_runtime_macros.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>

extern "C" {
#include "mich_quicksave.h"
#include "port/controls.h"
#include "port/host.h"
#include "port/platform.h"
}

extern PS2Runtime::RecompiledFunction g_ps2RecompiledFunctionTable[];
extern const uint32_t g_ps2RecompiledFunctionTableBase;
extern const uint32_t g_ps2RecompiledFunctionTableSlotCount;

namespace
{
    constexpr uint32_t kBootGsDisplaySetupAddr = 0x001A5500u;
    constexpr uint32_t kMenuGpState003Addr = 0x002572B8u;
    constexpr uint32_t kSceneGridAddr = 0x00297C00u;

    std::atomic<uint32_t> g_michFrameCounter{0u};
    PS2Runtime::RecompiledFunction g_origBootGsDisplaySetup = nullptr;

    uint32_t readU32(const uint8_t *rdram, uint32_t addr)
    {
        if (!rdram)
            return 0u;
        const uint32_t off = addr & PS2_RAM_MASK;
        if (off + 4u > PS2_RAM_SIZE)
            return 0u;
        uint32_t v = 0u;
        std::memcpy(&v, rdram + off, sizeof(v));
        return v;
    }

    uint8_t readU8(const uint8_t *rdram, uint32_t addr)
    {
        if (!rdram)
            return 0u;
        return rdram[addr & PS2_RAM_MASK];
    }

    void hookBootGsDisplaySetup(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
    {
        if (g_origBootGsDisplaySetup)
            g_origBootGsDisplaySetup(rdram, ctx, runtime);

        g_michFrameCounter.fetch_add(1u, std::memory_order_relaxed);
        ps2_port_hooks::refreshViewScreenMatricesIfChanged(rdram);
        mich_menu_mouse::onFrameEnd(rdram);
        mich_quicksave_poll(mich_port_hooks::isInGameplay(rdram) ? 1 : 0);
    }
} // namespace

namespace mich_port_hooks
{
    void installHooks(void (*installer)(uint32_t addr, PS2Runtime::RecompiledFunction fn))
    {
        if (!installer)
            return;
        if (kBootGsDisplaySetupAddr >= g_ps2RecompiledFunctionTableBase)
        {
            const uint32_t idx = (kBootGsDisplaySetupAddr - g_ps2RecompiledFunctionTableBase) >> 2;
            if (idx < g_ps2RecompiledFunctionTableSlotCount && !g_origBootGsDisplaySetup)
                g_origBootGsDisplaySetup = g_ps2RecompiledFunctionTable[idx];
        }
        installer(kBootGsDisplaySetupAddr, hookBootGsDisplaySetup);
    }

    bool isInGameplay(const uint8_t *rdram)
    {
        if (!rdram)
            return false;
        const uint32_t frame = g_michFrameCounter.load(std::memory_order_relaxed);
        if (frame < 30u)
            return false;
        const uint8_t menuFlag = readU8(rdram, kMenuGpState003Addr);
        const uint32_t scenePtr = readU32(rdram, kSceneGridAddr);
        return (menuFlag == 0u) && (scenePtr != 0u);
    }

    void applyModernPadHooks(uint8_t *rdram, uint8_t *padBuf)
    {
        if (!padBuf)
            return;

        const bool inGameplay = isInGameplay(rdram);
        mich_menu_mouse::applyPadOverlay(rdram, padBuf, inGameplay);

        if (inGameplay)
        {
            if (!port_controls_is_classic())
            {
                if (port_controls_invert_x())
                    padBuf[4] = static_cast<uint8_t>(std::clamp(256 - static_cast<int>(padBuf[4]), 0, 255));
                if (port_controls_mouse_invert())
                    padBuf[5] = static_cast<uint8_t>(std::clamp(256 - static_cast<int>(padBuf[5]), 0, 255));
            }
            float yaw = 0.0f;
            float pitch = 0.0f;
            if (port_mouse_look(1, &yaw, &pitch))
            {
                const int dx = std::clamp(static_cast<int>(std::lround(yaw * 1600.0f)), -127, 127);
                const int dy = std::clamp(static_cast<int>(std::lround(pitch * 1600.0f)), -127, 127);
                const int rx = std::clamp(static_cast<int>(padBuf[4]) + dx, 0, 255);
                const int ry = std::clamp(static_cast<int>(padBuf[5]) + dy, 0, 255);
                padBuf[4] = static_cast<uint8_t>(rx);
                padBuf[5] = static_cast<uint8_t>(ry);
            }
        }
    }
} // namespace mich_port_hooks

extern "C" uint32_t mich_game_frame_counter(void)
{
    return g_michFrameCounter.load(std::memory_order_relaxed);
}

extern "C" int mich_is_in_gameplay_c(void)
{
    return mich_port_hooks::isInGameplay(ee_ram) ? 1 : 0;
}
