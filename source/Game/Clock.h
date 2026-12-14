#pragma once

class CClock {
public:
    static inline int32&  ms_nForcedGameClockMinutes    = Core::StaticRef<int32>(0x11D52F0);
    static inline int32&  ms_nStoredGameClockHours      = Core::StaticRef<int32>(0x11D52F4);
    static inline int32&  ms_nGameClockMonths           = Core::StaticRef<int32>(0x11D52F8);
    static inline int32&  ms_nGameClockMinutes          = Core::StaticRef<int32>(0x11D52FC);
    static inline int32&  ms_nGameClockHours            = Core::StaticRef<int32>(0x11D5300);
    static inline int32&  ms_nMillisecondsPerGameMinute = Core::StaticRef<int32>(0x11D5304);
    static inline int32&  ms_nForcedGameClockHours      = Core::StaticRef<int32>(0x11D5308);
    static inline int32&  ms_nGameClockSeconds          = Core::StaticRef<int32>(0x11D530C);
    static inline int32&  CurrentDay                    = Core::StaticRef<int32>(0x11D5310);
    static inline int32&  ms_nGameClockDays             = Core::StaticRef<int32>(0x11D5314);
    static inline uint32& ms_nLastClockTick             = Core::StaticRef<uint32>(0x11D5318);

    static void InjectHooks();

    static void        __cdecl StepDay(bool forward);
    static void        __cdecl Initialise(int32 millisecondsPerGameMinute);
    static int32       __cdecl GetGameClockHours();
    static int32       __cdecl GetGameClockMinutes();
    static bool        __cdecl GetIsTimeInRange(int32 hourA, int32 hourB);
    static uint32      __cdecl GetGameClockMinutesUntil(int32 hours, int32 minutes);
    static void        __cdecl SetGameClockExact(int32 day, int32 hours, int32 minutes, int32 seconds);
    static void        __cdecl SetGameClock(int32 hours, int32 minutes, int32 seconds, int32 day);
    static void        __cdecl OffsetClockByADayOrAdvance(int32 hours, int32 minutes);
    static void        __cdecl Update();
    static int32       __cdecl ApplyCurrentTimeFactor();                                    // 0x00821090
    static int32       __cdecl GetDayOfYear(int32 month, int32 day);                        // 0x00821190
    static const char* __cdecl GetDayOfWeekGxtKey(int32 dayIndex);                         // 0x008211D0
};

namespace CClockAux {
    struct Struct10A {
        uint32_t m_nUnk00;        // +0x000
        uint8_t  m_nUnk04;        // +0x004
        uint8_t  m_pad05[0xFF];   // +0x005..+0x103
        uint32_t m_nUnk104;       // +0x104
        uint8_t  m_nUnk108;       // +0x108
        uint8_t  m_nUnk109;       // +0x109
    };
    VALIDATE_OFFSET(Struct10A, m_nUnk04, 0x004);
    VALIDATE_OFFSET(Struct10A, m_nUnk104, 0x104);
    VALIDATE_OFFSET(Struct10A, m_nUnk108, 0x108);
    VALIDATE_OFFSET(Struct10A, m_nUnk109, 0x109);

    struct Struct314 {
        uint32_t m_nUnk00;        // +0x000
        uint32_t m_nUnk04;        // +0x004
        uint32_t m_nUnk08;        // +0x008
        uint32_t m_nUnk0C;        // +0x00C
        uint8_t  m_nUnk10;        // +0x010
        uint8_t  m_pad11[0xFE];   // +0x011..+0x10E
        uint8_t  m_nUnk10F;       // +0x10F
        uint8_t  m_pad110[0x1FD]; // +0x110..+0x30C
        uint8_t  m_nUnk30D;       // +0x30D
        uint8_t  m_pad30E[2];     // +0x30E..+0x30F
        float    m_fUnk310;       // +0x310
    };
    VALIDATE_OFFSET(Struct314, m_nUnk10, 0x010);
    VALIDATE_OFFSET(Struct314, m_nUnk10F, 0x10F);
    VALIDATE_OFFSET(Struct314, m_nUnk30D, 0x30D);
    VALIDATE_OFFSET(Struct314, m_fUnk310, 0x310);

#pragma pack(push, 1)
    struct SubFieldObj {
        uint8_t  m_pad00[0x0A];   // +0x00..+0x09
        uint32_t m_nField0A;      // +0x0A
    };
#pragma pack(pop)
    VALIDATE_OFFSET(SubFieldObj, m_nField0A, 0x0A);

    struct SubFieldOwner {
        uint8_t      m_pad00[0x17D0]; // +0x00..+0x17CF
        SubFieldObj* m_pSubObj;       // +0x17D0
    };
    VALIDATE_OFFSET(SubFieldOwner, m_pSubObj, 0x17D0);

    struct StateTwoObj {
        uint32_t m_pad00[27];     // +0x00..+0x6B
        uint32_t m_nStateA;       // +0x6C (dword[27])
        uint32_t m_nStateB;       // +0x70 (dword[28])
    };
    VALIDATE_OFFSET(StateTwoObj, m_nStateA, 0x6C);
    VALIDATE_OFFSET(StateTwoObj, m_nStateB, 0x70);

    struct ForwardRefPair {
        uint32_t m_nUnk00;        // +0x00
        void*    m_pRefA;         // +0x04
        void*    m_pRefB;         // +0x08
    };
    VALIDATE_OFFSET(ForwardRefPair, m_pRefA, 0x04);
    VALIDATE_OFFSET(ForwardRefPair, m_pRefB, 0x08);

    void*    __fastcall ResetStruct10A(void* self, void* edx);                                // 0x00821460
    void*    __fastcall ResetStruct314(void* self, void* edx);                                // 0x00821480
    uint32_t __fastcall GetSubField0A(void* self, void* edx);                                 // 0x008214B0
    bool     __fastcall IsStateTwo(void* self, void* edx);                                    // 0x008214C0
    int      __fastcall ForwardOffset4(void* self, void* edx);                                // 0x008214E0
    int      __fastcall ForwardOffset8(void* self, void* edx);                                // 0x008214F0
    void InstallHooks();
}
