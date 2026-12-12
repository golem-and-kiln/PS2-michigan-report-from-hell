#include "ps2_runtime.h"
#include "ps2_runtime_macros.h"
#include "ps2_recomp_pc_hooks.h"
#include "ps2_stubs.h"
#include "ps2_syscalls.h"
#include "mich_port_hooks.h"
#include "mich_menu_mouse.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>

extern "C" {
#include "port/debug.h"
#include "port/host.h"
#include "port/overlay.h"
#include "port/platform.h"
#include "sifdev.h"
uint32_t mich_game_frame_counter(void);
void mich_register_extra_recomp_entries(void);
}

namespace
{
    constexpr uint32_t kGuestSceCdDiskReadyAddr = 0x00123728u;
    constexpr uint32_t kGuestSceVu0ViewScreenMatrixAddr = 0x00104F88u;

    float readGuestF32(const uint8_t *rdram, uint32_t addr)
    {
        const uint32_t off = addr & PS2_RAM_MASK;
        if (off + 4u > PS2_RAM_SIZE)
            return 65535.0f;
        uint32_t bits = 0u;
        std::memcpy(&bits, rdram + off, sizeof(bits));
        float f = 0.0f;
        std::memcpy(&f, &bits, sizeof(f));
        return f;
    }

    void guestSceVu0ViewScreenMatrixOverride(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
    {
        (void)runtime;
        const uint32_t destAddr = getRegU32(ctx, 4);
        const uint32_t sp = getRegU32(ctx, 29);
        const float farz = readGuestF32(rdram, sp);
        ps2_port_hooks::applyViewScreenMatrix(rdram,
                                              destAddr,
                                              ctx->f[12],
                                              ctx->f[13],
                                              ctx->f[14],
                                              ctx->f[15],
                                              ctx->f[16],
                                              ctx->f[17],
                                              ctx->f[18],
                                              ctx->f[19],
                                              farz);
        ctx->pc = getRegU32(ctx, 31);
    }

    template <void (*Fn)(uint8_t *, R5900Context *, PS2Runtime *)>
    void wrapSdkOverride(uint8_t *rdram, R5900Context *ctx, PS2Runtime *runtime)
    {
        const uint32_t retPc = getRegU32(ctx, 31);
        Fn(rdram, ctx, runtime);
        ctx->pc = retPc;
    }

    void installGuestFunctionOverride(uint32_t addr, PS2Runtime::RecompiledFunction fn)
    {
        if (addr < g_ps2RecompiledFunctionTableBase || (addr & 3u) != 0u)
            return;
        const uint32_t idx = (addr - g_ps2RecompiledFunctionTableBase) >> 2;
        if (idx < g_ps2RecompiledFunctionTableSlotCount)
            g_ps2RecompiledFunctionTable[idx] = fn;
    }

    void installQuarantinedSdkOverrides()
    {
        struct SdkOverrideEntry
        {
            uint32_t addr;
            PS2Runtime::RecompiledFunction fn;
        };
        static const SdkOverrideEntry kSdkOverrides[] = {
            // libgs / libdma / libgifpk / libvu0
            {0x00102300u, &wrapSdkOverride<ps2_stubs::sceGsResetGraph>},
            {0x001025B8u, &wrapSdkOverride<ps2_stubs::sceGsSetDefDispEnv>},
            {0x00103220u, &wrapSdkOverride<ps2_stubs::sceGsSyncPath>},
            {0x001040B8u, &wrapSdkOverride<ps2_stubs::sceDmaSend>},
            {0x00104120u, &wrapSdkOverride<ps2_stubs::sceDmaSendN>},
            {0x00104198u, &wrapSdkOverride<ps2_stubs::sceDmaSendI>},
            {0x00104210u, &wrapSdkOverride<ps2_stubs::sceDmaRecv>},
            {0x00104258u, &wrapSdkOverride<ps2_stubs::sceDmaRecvN>},
            {0x001042D8u, &wrapSdkOverride<ps2_stubs::sceDmaRecvI>},
            {0x00104358u, &wrapSdkOverride<ps2_stubs::sceDmaSync>},
            {0x00104390u, &wrapSdkOverride<ps2_stubs::sceDmaWatch>},
            {0x001043C8u, &wrapSdkOverride<ps2_stubs::sceDmaPause>},
            {0x001046A8u, &wrapSdkOverride<ps2_stubs::sceGifPkCloseGifTag>},
            {0x00104750u, &wrapSdkOverride<ps2_stubs::sceGifPkAddGsAD>},
            {0x00104838u, &wrapSdkOverride<ps2_stubs::sceVu0Normalize>},
            // libmpeg / libipu
            {0x0010A358u, &wrapSdkOverride<ps2_stubs::sceMpegCreate>},
            {0x0010AF00u, &wrapSdkOverride<ps2_stubs::sceMpegInit>},
            {0x0010AFB8u, &wrapSdkOverride<ps2_stubs::sceMpegAddBs>},
            {0x0010AFF8u, &wrapSdkOverride<ps2_stubs::sceMpegGetPicture>},
            {0x0010B040u, &wrapSdkOverride<ps2_stubs::sceMpegGetPictureRAW8>},
            {0x0010B098u, &wrapSdkOverride<ps2_stubs::sceMpegReset>},
            {0x0010B150u, &wrapSdkOverride<ps2_stubs::sceMpegGetDecodeMode>},
            {0x0010B170u, &wrapSdkOverride<ps2_stubs::sceMpegAddCallback>},
            {0x0010B328u, &wrapSdkOverride<ps2_stubs::sceMpegClearRefBuff>},
            {0x0010B380u, &wrapSdkOverride<ps2_stubs::sceMpegGetPictureRAW8xy>},
            {0x0010F1F0u, &wrapSdkOverride<ps2_stubs::sceMpegDemuxPssRing>},
            {0x0010F5F0u, &wrapSdkOverride<ps2_stubs::sceMpegAddStrCallback>},
            {0x0010FD68u, &wrapSdkOverride<ps2_stubs::sceIpuStopDMA>},
            // SIF / RPC / FileIO / SDR
            {0x001132C0u, &wrapSdkOverride<ps2_stubs::sceSifInitCmd>},
            {0x001135A8u, &wrapSdkOverride<ps2_stubs::sceSifAddCmdHandler>},
            {0x00113620u, &wrapSdkOverride<ps2_stubs::sceSifRemoveCmdHandler>},
            {0x00113970u, &wrapSdkOverride<ps2_stubs::sceSifWriteBackDCache>},
            {0x00113F00u, &wrapSdkOverride<ps2_stubs::sceSifGetOtherData>},
            {0x001141C8u, &wrapSdkOverride<ps2_stubs::sceSifBindRpc>},
            {0x001143A8u, &wrapSdkOverride<ps2_syscalls::sceSifCallRpc>},
            {0x001152E8u, &wrapSdkOverride<ps2_stubs::sceFsInit>},
            {0x001157E8u, &wrapSdkOverride<ps2_stubs::sceOpen>},
            {0x00115A78u, &wrapSdkOverride<ps2_stubs::sceClose>},
            {0x00115BF0u, &wrapSdkOverride<ps2_stubs::sceLseek>},
            {0x00115E30u, &wrapSdkOverride<ps2_stubs::sceRead>},
            {0x001160A0u, &wrapSdkOverride<ps2_stubs::sceWrite>},
            {0x00116360u, &wrapSdkOverride<ps2_stubs::sceIoctl>},
            {0x00118808u, &wrapSdkOverride<ps2_stubs::sceSifAllocSysMemory>},
            {0x001199C0u, &wrapSdkOverride<ps2_stubs::sceSifResetIop>},
            {0x00119B40u, &wrapSdkOverride<ps2_stubs::sceSifSyncIop>},
            {0x0011C750u, &wrapSdkOverride<ps2_stubs::sceSdRemoteInit>},
            {0x0011C800u, &wrapSdkOverride<ps2_stubs::sceSdTransToIOP>},
            {0x0011C8A8u, &wrapSdkOverride<ps2_stubs::sceSdRemote>},
            // libcdvd
            {0x00122610u, &wrapSdkOverride<ps2_stubs::sceCdCallback>},
            {0x001227E8u, &wrapSdkOverride<ps2_stubs::sceCdInitEeCB>},
            {0x00122C18u, &wrapSdkOverride<ps2_stubs::sceCdSearchFile>},
            {0x00122F18u, &wrapSdkOverride<ps2_stubs::sceCdSearchFile>},
            {0x00123128u, &wrapSdkOverride<ps2_stubs::sceCdSync>},
            {0x001231C8u, &wrapSdkOverride<ps2_stubs::sceCdSyncS>},
            {0x00123440u, &wrapSdkOverride<ps2_stubs::sceCdInit>},
            {0x00123728u, &wrapSdkOverride<ps2_stubs::sceCdDiskReady>},
            {0x00123940u, &wrapSdkOverride<ps2_stubs::sceCdDiskReady>},
            {0x00123B60u, &wrapSdkOverride<ps2_stubs::sceCdGetReadPos>},
            {0x00123F98u, &wrapSdkOverride<ps2_stubs::sceCdGetDiskType>},
            {0x00124030u, &wrapSdkOverride<ps2_stubs::sceCdGetDiskType>},
            {0x00124260u, &wrapSdkOverride<ps2_stubs::sceCdMmode>},
            {0x00124358u, &wrapSdkOverride<ps2_stubs::sceCdReadClock>},
            {0x00124518u, &wrapSdkOverride<ps2_stubs::sceCdStRead>},
            // libpad
            {0x00124A80u, &wrapSdkOverride<ps2_stubs::scePadInit2>},
            {0x00124B78u, &wrapSdkOverride<ps2_stubs::scePadEnd>},
            {0x00124D20u, &wrapSdkOverride<ps2_stubs::scePadPortOpen>},
            {0x00124FC0u, &wrapSdkOverride<ps2_stubs::scePadGetDmaStr>},
            {0x00125118u, &wrapSdkOverride<ps2_stubs::scePadGetFrameCount>},
            {0x00125170u, &wrapSdkOverride<ps2_stubs::scePadRead>},
            {0x001251E8u, &wrapSdkOverride<ps2_stubs::scePadGetState>},
            {0x00125298u, &wrapSdkOverride<ps2_stubs::scePadSetReqState>},
            {0x00125350u, &wrapSdkOverride<ps2_stubs::scePadGetReqState>},
            {0x001253E0u, &wrapSdkOverride<ps2_stubs::scePadInfoAct>},
            {0x001254F8u, &wrapSdkOverride<ps2_stubs::scePadInfoComb>},
            {0x00125610u, &wrapSdkOverride<ps2_stubs::scePadInfoMode>},
            {0x00125800u, &wrapSdkOverride<ps2_stubs::scePadSetActDirect>},
            {0x001259A0u, &wrapSdkOverride<ps2_stubs::scePadGetButtonMask>},
            // libmc
            {0x00125FB8u, &wrapSdkOverride<ps2_stubs::sceMcInit>},
            {0x001261E0u, &wrapSdkOverride<ps2_stubs::sceMcEnd>},
            {0x00126248u, &wrapSdkOverride<ps2_stubs::sceMcChangeThreadPriority>},
            {0x00126308u, &wrapSdkOverride<ps2_stubs::sceMcGetSlotMax>},
            {0x001263C8u, &wrapSdkOverride<ps2_stubs::sceMcOpen>},
            {0x00126528u, &wrapSdkOverride<ps2_stubs::sceMcClose>},
            {0x001265E8u, &wrapSdkOverride<ps2_stubs::sceMcSeek>},
            {0x001266C8u, &wrapSdkOverride<ps2_stubs::mceIntrReadFixAlign>},
            {0x00126778u, &wrapSdkOverride<ps2_stubs::sceMcRead>},
            {0x00126890u, &wrapSdkOverride<ps2_stubs::sceMcWrite>},
            {0x00126A08u, &wrapSdkOverride<ps2_stubs::sceMcSync>},
            {0x00126AD0u, &wrapSdkOverride<ps2_stubs::mceGetInfoApdx>},
            {0x00126B28u, &wrapSdkOverride<ps2_stubs::sceMcGetInfo>},
            {0x00126D18u, &wrapSdkOverride<ps2_stubs::sceMcGetDir>},
            {0x00126E68u, &wrapSdkOverride<ps2_stubs::mceStorePwd>},
            {0x00126EF8u, &wrapSdkOverride<ps2_stubs::sceMcChdir>},
            {0x00127038u, &wrapSdkOverride<ps2_stubs::sceMcFormat>},
            {0x00127108u, &wrapSdkOverride<ps2_stubs::sceMcDelete>},
            {0x00127228u, &wrapSdkOverride<ps2_stubs::sceMcFlush>},
            {0x001272E8u, &wrapSdkOverride<ps2_stubs::sceMcSetFileInfo>},
            {0x001274B8u, &wrapSdkOverride<ps2_stubs::sceMcRename>},
            {0x00127610u, &wrapSdkOverride<ps2_stubs::sceMcUnformat>},
            {0x001276E0u, &wrapSdkOverride<ps2_stubs::sceMcGetEntSpace>},
        };
        for (const auto &entry : kSdkOverrides)
            installGuestFunctionOverride(entry.addr, entry.fn);
    }

    uint32_t readLe32(const unsigned char *p)
    {
        return static_cast<uint32_t>(p[0]) |
               (static_cast<uint32_t>(p[1]) << 8) |
               (static_cast<uint32_t>(p[2]) << 16) |
               (static_cast<uint32_t>(p[3]) << 24);
    }

    uint16_t readLe16(const unsigned char *p)
    {
        return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
    }

    int verifyStep0Disc()
    {
        uint32_t cnfLsn = 0, cnfSize = 0;
        uint32_t elfLsn = 0, elfSize = 0;
        uint32_t iopLsn = 0, iopSize = 0;
        uint32_t hayaLsn = 0, hayaSize = 0;
        unsigned char sec[DISC_SECTOR_SIZE];

        if (!port_disc_find("\\SYSTEM.CNF", &cnfLsn, &cnfSize) || cnfSize == 0)
        {
            std::fprintf(stderr, "[mich-step0] FAIL: missing \\SYSTEM.CNF\n");
            return 1;
        }
        std::memset(sec, 0, sizeof(sec));
        if (!port_disc_read(cnfLsn, 1, sec))
        {
            std::fprintf(stderr, "[mich-step0] FAIL: cannot read \\SYSTEM.CNF\n");
            return 1;
        }
        sec[sizeof(sec) - 1] = '\0';
        if (std::strstr(reinterpret_cast<const char *>(sec), "SLES_530.73") == nullptr)
        {
            std::fprintf(stderr, "[mich-step0] FAIL: \\SYSTEM.CNF does not boot SLES_530.73\n");
            return 1;
        }

        if (!port_disc_find("\\SLES_530.73", &elfLsn, &elfSize) || elfSize < 52u)
        {
            std::fprintf(stderr, "[mich-step0] FAIL: missing or truncated \\SLES_530.73 (size=%u)\n", elfSize);
            return 1;
        }
        std::memset(sec, 0, sizeof(sec));
        if (!port_disc_read(elfLsn, 1, sec) || sec[0] != 0x7Fu || sec[1] != 'E' || sec[2] != 'L' || sec[3] != 'F')
        {
            std::fprintf(stderr, "[mich-step0] FAIL: \\SLES_530.73 does not begin with ELF magic\n");
            return 1;
        }

        if (!port_disc_find("\\IOPRP300.IMG", &iopLsn, &iopSize) || iopSize == 0)
        {
            std::fprintf(stderr, "[mich-step0] FAIL: missing \\IOPRP300.IMG\n");
            return 1;
        }

        if (!port_disc_find("\\DATA\\HAYA\\HAYA.BIN", &hayaLsn, &hayaSize) || hayaSize == 0)
        {
            std::fprintf(stderr, "[mich-step0] FAIL: missing \\DATA\\HAYA\\HAYA.BIN\n");
            return 1;
        }

        std::printf("[mich-step0] PASS SLES_530.73=%u (lsn=%u) IOPRP300.IMG=%u HAYA.BIN=%u (lsn=%u)\n",
                    elfSize, elfLsn, iopSize, hayaSize, hayaLsn);
        return 0;
    }

    uint32_t loadSles53073IntoEeRam()
    {
        uint32_t elfLsn = 0, elfSize = 0;
        if (!port_disc_find("\\SLES_530.73", &elfLsn, &elfSize) || elfSize < 52u)
            PORT_FATAL("missing \\SLES_530.73 on Michigan disc");

        const uint32_t sectors = (elfSize + DISC_SECTOR_SIZE - 1u) / DISC_SECTOR_SIZE;
        std::vector<unsigned char> buf(static_cast<size_t>(sectors) * DISC_SECTOR_SIZE);
        if (!port_disc_read(elfLsn, sectors, buf.data()))
            PORT_FATAL("failed reading \\SLES_530.73 (%u sectors) from disc", sectors);

        if (buf[0] != 0x7Fu || buf[1] != 'E' || buf[2] != 'L' || buf[3] != 'F')
            PORT_FATAL("\\SLES_530.73 is not a valid ELF");

        const uint32_t entry = readLe32(buf.data() + 0x18u);
        const uint32_t phoff = readLe32(buf.data() + 0x1Cu);
        const uint16_t phentsize = readLe16(buf.data() + 0x2Au);
        const uint16_t phnum = readLe16(buf.data() + 0x2Cu);

        for (uint16_t i = 0; i < phnum; ++i)
        {
            const uint32_t off = phoff + static_cast<uint32_t>(i) * phentsize;
            if (off + 32u > elfSize)
                continue;
            const unsigned char *ph = buf.data() + off;
            const uint32_t pType = readLe32(ph + 0x00u);
            if (pType != 1u)
                continue;

            const uint32_t pOffset = readLe32(ph + 0x04u);
            const uint32_t pVaddr = readLe32(ph + 0x08u) & 0x1FFFFFFFu;
            const uint32_t pFilesz = readLe32(ph + 0x10u);
            const uint32_t pMemsz = readLe32(ph + 0x14u);

            if (pVaddr >= PS2_RAM_SIZE || pMemsz > PS2_RAM_SIZE - pVaddr || pOffset + pFilesz > elfSize)
            {
                PORT_FATAL("ELF PT_LOAD segment %u out of range (vaddr=0x%08X memsz=0x%X)", i, pVaddr, pMemsz);
            }
            if (pFilesz > 0u)
                std::memcpy(ee_ram + pVaddr, buf.data() + pOffset, pFilesz);
            if (pMemsz > pFilesz)
                std::memset(ee_ram + pVaddr + pFilesz, 0, pMemsz - pFilesz);
        }

        return entry;
    }
} // namespace

extern "C" int er_game_main(void)
{
    if (port_options.step0_check)
        return verifyStep0Disc();

    if (verifyStep0Disc() != 0)
        return 1;

    PS2Runtime *runtime = PS2Runtime::instance();
    const uint32_t entry = loadSles53073IntoEeRam();
    if (!runtime->hasFunction(entry))
        PORT_FATAL("no recompiled entry function at 0x%08X", entry);

    mich_register_extra_recomp_entries();
    installQuarantinedSdkOverrides();
    installGuestFunctionOverride(kGuestSceVu0ViewScreenMatrixAddr, guestSceVu0ViewScreenMatrixOverride);
    mich_port_hooks::installHooks(installGuestFunctionOverride);
    mich_menu_mouse::installHooks(installGuestFunctionOverride);

    std::fprintf(stderr, "[mich-recomp] loaded SLES_530.73 into ee_ram, booting entry=0x%08X ($gp=0x%08X)\n",
                 entry, runtime->defaultGp());

    R5900Context mainCtx;
    mainCtx.pc = entry;
    SET_GPR_U32(&mainCtx, 28, runtime->defaultGp());
    SET_GPR_U32(&mainCtx, 29, PS2_MAIN_STACK_TOP);
    SET_GPR_U32(&mainCtx, 31, PS2_CALLBACK_RETURN_PC);

    bool stopWatch = false;
    std::thread watchThread;
    if (std::getenv("MICH_WATCH"))
    {
        watchThread = std::thread([runtime, &mainCtx, &stopWatch]() {
            while (!stopWatch)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(250));
                if (stopWatch)
                    break;
                const R5900Context *ac = runtime->activeContext();
                const uint32_t actPc = ac ? ac->pc : 0u;
                const uint32_t actRa = ac ? getRegU32(ac, 31) : 0u;
                const uint32_t curPc = mainCtx.pc;
                const uint32_t curRa = getRegU32(&mainCtx, 31);
                std::fprintf(stderr, "[mich-watch] act_pc=0x%08X act_ra=0x%08X main_pc=0x%08X main_ra=0x%08X vblank=%llu frames=%u\n",
                             actPc, actRa, curPc, curRa, (unsigned long long)port_vblank_count(),
                             (unsigned)mich_game_frame_counter());
                std::fflush(stderr);
            }
        });
    }

    runtime->runLoop(ee_ram, &mainCtx, PS2_CALLBACK_RETURN_PC);
    stopWatch = true;
    if (watchThread.joinable())
        watchThread.join();
    std::fprintf(stderr, "[mich-recomp] main guest thread exited (PC=0x%08X)\n", mainCtx.pc);
    return 0;
}

extern "C" void mich_recomp_get_pc_ra(uint32_t *pc, uint32_t *ra)
{
    PS2Runtime *rt = PS2Runtime::instance();
    const R5900Context *ctx = rt ? rt->activeContext() : nullptr;
    if (pc)
        *pc = ctx ? ctx->pc : 0u;
    if (ra)
        *ra = ctx ? getRegU32(ctx, 31) : 0u;
}
