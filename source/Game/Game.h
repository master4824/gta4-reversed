#pragma once
#include "Core/Hook.h"

#include <cstdint>

class CGame {
public:
    static int __cdecl InitCore();                                                              // 0x0041FD90
    static int __cdecl ShutdownCore();                                                          // 0x0041FE30
    static int __cdecl ShutdownRenderWare();                                                    // 0x00420580
    static bool __cdecl SwitchEpisode(int episodeId, uint8_t isSaveLoad, uint8_t skipShutdown, uint8_t forceReload); // 0x004205B0 (via naked thunk)
    static int __cdecl ProcessInitialLoadScreen();                                              // 0x004207F0
    static int __cdecl ProcessStartupFlow();                                                    // 0x00420980
    static uint32_t __cdecl ProcessLoadingTick();                                               // 0x00420C80
    static void* __cdecl ShutdownViewport();                                                    // 0x00420E10
    static uint8_t __cdecl LoadRequestedEpisode();                                              // 0x00420E80
    static uint8_t __cdecl ReloadEpisode(uint8_t skipShutdown);                                 // 0x00420F60
    static uint8_t __cdecl RestartEpisode();                                                    // 0x00420FB0
    static void __cdecl ProcessEpisodeTransition();                                             // 0x00420FF0
    static void __cdecl ProcessSaveLoadTransition();                                            // 0x00421160
    static uint32_t __cdecl ProcessTimeStep();                                                  // 0x004217D0
    static int __cdecl InitCamera();                                                            // 0x00421850
    static void __cdecl PreloadImgArchives(const char* const* archiveNames);                    // 0x004219B0
    static int __cdecl UpdateLoadingProgress();                                                 // 0x00421E10
    static void* __cdecl CreateEpisodeManager();                                                // 0x00421E30

        static inline int32_t&  ms_nCurrentEpisode = Core::StaticRef<int32_t>(0x10F8044);
    static inline int32_t&  ms_nLastEpisode    = Core::StaticRef<int32_t>(0x10F8048);
    static inline int32_t&  ms_nActiveEpisode  = Core::StaticRef<int32_t>(0x10F8064);
    static inline int32_t&  ms_nTargetEpisode  = Core::StaticRef<int32_t>(0x10F8078);
    static inline uint8_t&  ms_bEpisodeFlag    = Core::StaticRef<uint8_t>(0xF1D128);
    static inline bool&     ms_bGamePaused     = Core::StaticRef<bool>(0x18A81AF);
    static inline uint64_t& ms_qwShutdownTime  = Core::StaticRef<uint64_t>(0x18A8240);

    static int32_t __cdecl OnEpisodeChanged();
    static void InjectHooks();
};

namespace CGameAux {
    void* __cdecl FreeStruct10(void* ptr);                                                      // 0x00421EA0 (via naked thunk)
    uint32_t __cdecl FreeEpisodeManagerArrays(void* mgr);                                       // 0x00421EF0 (via naked thunk)
    uint32_t __stdcall DestroyEpisodeEntries(void* base, int count);                            // 0x00421F40
    void* __cdecl CleanupAnimStorePool(uint8_t forceAll);                                       // 0x00421F90

    void InstallHooks();
}
