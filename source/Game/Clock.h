#pragma once

class CClock {
public:
    static inline int32&  ms_nForcedGameClockMinutes    = *reinterpret_cast<int32*>(Core::Rebase(0x11D52F0));
    static inline int32&  ms_nStoredGameClockHours      = *reinterpret_cast<int32*>(Core::Rebase(0x11D52F4));
    static inline int32&  ms_nGameClockMonths           = *reinterpret_cast<int32*>(Core::Rebase(0x11D52F8));
    static inline int32&  ms_nGameClockMinutes          = *reinterpret_cast<int32*>(Core::Rebase(0x11D52FC));
    static inline int32&  ms_nGameClockHours            = *reinterpret_cast<int32*>(Core::Rebase(0x11D5300));
    static inline int32&  ms_nMillisecondsPerGameMinute = *reinterpret_cast<int32*>(Core::Rebase(0x11D5304));
    static inline int32&  ms_nForcedGameClockHours      = *reinterpret_cast<int32*>(Core::Rebase(0x11D5308));
    static inline int32&  ms_nGameClockSeconds          = *reinterpret_cast<int32*>(Core::Rebase(0x11D530C));
    static inline int32&  CurrentDay                    = *reinterpret_cast<int32*>(Core::Rebase(0x11D5310));
    static inline int32&  ms_nGameClockDays             = *reinterpret_cast<int32*>(Core::Rebase(0x11D5314));
    static inline uint32& ms_nLastClockTick             = *reinterpret_cast<uint32*>(Core::Rebase(0x11D5318));

    static void InjectHooks();
    
    static void   __cdecl StepDay(bool forward);
    static void   __cdecl Initialise(int32 millisecondsPerGameMinute);
    static int32  __cdecl GetGameClockHours();
    static int32  __cdecl GetGameClockMinutes();
    static bool   __cdecl GetIsTimeInRange(int32 hourA, int32 hourB);
    static uint32 __cdecl GetGameClockMinutesUntil(int32 hours, int32 minutes);
    static void   __cdecl SetGameClockExact(int32 day, int32 hours, int32 minutes, int32 seconds);
    static void   __cdecl SetGameClock(int32 hours, int32 minutes, int32 seconds, int32 day);
    static void   __cdecl OffsetClockByADayOrAdvance(int32 hours, int32 minutes);
    static void   __cdecl Update();
    static int32       __cdecl ApplyCurrentTimeFactor();                                    // 0x00821090
    static int32       __cdecl GetDayOfYear(int32 month, int32 day);                        // 0x00821190
    static const char* __cdecl GetDayOfWeekGxtKey(int32 dayIndex);                         // 0x008211D0
};

namespace CClockAux {
    void*    __fastcall ResetStruct10A(void* self, void* edx);                                // 0x00821460
    void*    __fastcall ResetStruct314(void* self, void* edx);                                // 0x00821480
    uint32_t __fastcall GetSubField0A(void* self, void* edx);                                 // 0x008214B0
    bool     __fastcall IsStateTwo(void* self, void* edx);                                    // 0x008214C0
    int      __fastcall ForwardOffset4(void* self, void* edx);                                // 0x008214E0
    int      __fastcall ForwardOffset8(void* self, void* edx);                                // 0x008214F0
    void InstallHooks();
}
