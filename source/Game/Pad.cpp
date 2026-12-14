#include "StdInc.h"
#include "Game/Pad.h"
#include "Game/PlayerInfo.h"
#include "Game/Ped.h"
#include "Game/Timer.h"
#include "Core/Hook.h"
#include "Core/Log.h"

#include <intrin.h>

namespace
{
    constexpr size_t kJoystickStride = 188; // 0xBC

    // 0x004011D0 (sub_4011D0): RAGE TLS sysMemAllocator::Allocate(size, 16, 0) (vtable[2])
    void* RageAlloc(size_t size)
    {
        auto* tlsArray = reinterpret_cast<uintptr_t*>(__readfsdword(0x2C));
        auto* tlsBlock = reinterpret_cast<void**>(tlsArray[0]);
        void* allocator = tlsBlock[2];
        void** vtable = *reinterpret_cast<void***>(allocator);
        using AllocFn = void*(__thiscall*)(void*, size_t, size_t, uint32);
        return reinterpret_cast<AllocFn>(vtable[2])(allocator, size, 16, 0);
    }

    // 0x00637170 (sub_637170): simetrik ölü bölge (deadzone) ölçekleme
    inline float ApplyDeadzone(float val, float deadzone)
    {
        if (val > deadzone)
            return (val - deadzone) / (1.0f - deadzone);
        if (-deadzone > val)
            return (val + deadzone) / (1.0f - deadzone);
        return 0.0f;
    }

    // 0x008972C0 (sub_8972C0): Joystick cihaz tablosu kontrolü (stride 0x98, taban 0x0188B2F0)
    inline bool IsJoystickDeviceFlagged(const void* joy)
    {
        const int32* devIdxPtr = *reinterpret_cast<const int32* const*>(joy);
        if (!devIdxPtr)
            return false;
        const auto* flagsTable = reinterpret_cast<const uint8*>(Core::Rebase(0x0188B2F0));
        return flagsTable[*devIdxPtr * 0x98] != 0;
    }

    // 0x004D7030 (TasksComplexMiscA.cpp içinde Hook_CTaskComplexScenario_Slot23_False olarak hooklu)
    // ve 0x008972E0 (alt yordam sub_637D50 pakette açılmamış)
    inline bool IsJoystickXInputOrSpecial(void* joy)
    {
        return IsJoystickDeviceFlagged(joy)
            || Core::Hook::CallMethod<uint8>(0x004D7030, joy) != 0
            || Core::Hook::CallMethod<uint8>(0x008972E0, joy) != 0;
    }

    CPad*  (__cdecl* const kGetPad)()                   = &CPad::GetPad;
    CPad*  (__cdecl* const kGetPadChecked)(uint8)       = &CPad::GetPadChecked;
    CPad*  (__cdecl* const kGetPlayerPad)()             = &CPad::GetPlayerPad;
    CPad*  (__cdecl* const kGetDebugPad)()              = &CPad::GetDebugPad;

    int32  __cdecl DoSetPadNumber(CPad* pad, int32 idx) { return pad->SetPadNumber(idx); }
    uint32 __cdecl DoTouchLastUpdateTime(CPad* pad)     { return pad->TouchLastUpdateTime(); }
    uint32 __cdecl DoGetTimeSinceLastUpdate(CPad* pad)  { return pad->GetTimeSinceLastUpdate(); }
    void*  __cdecl DoGetJoystick(CPad* pad)             { return pad->GetJoystick(); }

    int32  (__cdecl* const kDoSetPadNumber)(CPad*, int32) = &DoSetPadNumber;
    uint32 (__cdecl* const kDoTouchLastUpdate)(CPad*)     = &DoTouchLastUpdateTime;
    uint32 (__cdecl* const kDoGetTimeSinceUpdate)(CPad*)  = &DoGetTimeSinceLastUpdate;
    void*  (__cdecl* const kDoGetJoystick)(CPad*)         = &DoGetJoystick;

    void __declspec(naked) HookedGetPad()
    {
        __asm {
            push ecx
            push edx
            mov eax, kGetPad
            call eax
            pop edx
            pop ecx
            ret
        }
    }

    void __declspec(naked) HookedGetPadChecked()
    {
        __asm {
            push ecx
            push edx
            push dword ptr [esp + 12]
            mov eax, kGetPadChecked
            call eax
            add esp, 4
            pop edx
            pop ecx
            ret
        }
    }

    void __declspec(naked) HookedGetPlayerPad()
    {
        __asm {
            push ecx
            push edx
            mov eax, kGetPlayerPad
            call eax
            pop edx
            pop ecx
            ret
        }
    }

    void __declspec(naked) HookedGetDebugPad()
    {
        __asm {
            push ecx
            push edx
            mov eax, kGetDebugPad
            call eax
            pop edx
            pop ecx
            ret
        }
    }

    void __declspec(naked) HookedSetPadNumber()
    {
        __asm {
            push edx
            push ecx
            push dword ptr [esp + 12]
            push ecx
            mov eax, kDoSetPadNumber
            call eax
            add esp, 8
            pop ecx
            pop edx
            ret 4
        }
    }

    void __declspec(naked) HookedTouchLastUpdateTime()
    {
        __asm {
            push edx
            push ecx
            push ecx
            mov eax, kDoTouchLastUpdate
            call eax
            add esp, 4
            pop ecx
            pop edx
            ret
        }
    }

    void __declspec(naked) HookedGetTimeSinceLastUpdate()
    {
        __asm {
            push edx
            push ecx
            push ecx
            mov eax, kDoGetTimeSinceUpdate
            call eax
            add esp, 4
            pop ecx
            pop edx
            ret
        }
    }

    void __declspec(naked) HookedGetJoystick()
    {
        __asm {
            push edx
            push ecx
            push ecx
            mov eax, kDoGetJoystick
            call eax
            add esp, 4
            pop ecx
            pop edx
            ret
        }
    }

    CPadMapper* GetMapperBySwitchIndex(CPad* pad, int mapperIndex)
    {
        switch (mapperIndex)
        {
        case 0: return &pad->m_mapper0;
        case 1: return &pad->m_mapper2;
        case 2: return &pad->m_mapper1;
        case 3: return &pad->m_mapper4;
        case 4: return &pad->m_mapper3;
        case 5: return &pad->m_mapper5;
        default: return nullptr;
        }
    }

    float ClampNormalizedAxis(const tPadValues* val)
    {
        const uint8_t raw = static_cast<uint8_t>(val->m_nUnknown4 ^ val->m_nCurrentValue);
        float f = (static_cast<float>(raw) - 127.5f) * (1.0f / 127.5f);
        if (f < -1.0f)
            return -1.0f;
        if (f > 1.0f)
            return 1.0f;
        return f;
    }

    enum MapperId : uint8_t
    {
        M0 = 0, // m_mapper0 (+0x0000)
        M1 = 1, // m_mapper1 (+0x07B8)
        M2 = 2, // m_mapper2 (+0x0F70)
        M3 = 3, // m_mapper3 (+0x1728)
        M4 = 4, // m_mapper4 (+0x1EE0)
        M5 = 5  // m_mapper5 (+0x32AC)
    };

    struct MapEntry
    {
        uint8_t mapper;
        uint8_t dev;
        uint16_t key;
        uint8_t valIdx;
    };

    CPadMapper* GetMapperDirect(CPad* pad, uint8_t id)
    {
        switch (id)
        {
        case M0: return &pad->m_mapper0;
        case M1: return &pad->m_mapper1;
        case M2: return &pad->m_mapper2;
        case M3: return &pad->m_mapper3;
        case M4: return &pad->m_mapper4;
        case M5: return &pad->m_mapper5;
        default: return &pad->m_mapper0;
        }
    }

    int MapOne(CPad* pad, uint8_t mapperId, int dev, int key, int valIdx, int padIdx)
    {
        // 0x0063A940: ioMapper::AddMapping (harici rage::ioMapper metodu)
        return Core::Hook::CallMethod<int>(
            0x0063A940,
            GetMapperDirect(pad, mapperId),
            dev,
            key,
            &pad->m_aValues[valIdx],
            padIdx);
    }

    template <size_t N>
    int MapTable(CPad* pad, const MapEntry (&entries)[N], int padIdx)
    {
        int last = 0;
        for (size_t i = 0; i < N; ++i)
            last = MapOne(pad, entries[i].mapper, entries[i].dev, entries[i].key, entries[i].valIdx, padIdx);
        return last;
    }

    void MapGamepadBase(CPad* pad, bool isXInput, bool isSecondary, int padIdx)
    {
        static constexpr MapEntry kHead[] = {
            { M0, 9, 0, 12 }, { M0, 9, 0, 13 }, { M0, 9, 1, 14 }, { M0, 9, 1, 15 },
            { M0, 9, 2, 16 }, { M0, 9, 2, 17 }, { M0, 9, 3, 18 }, { M0, 9, 3, 19 },
            { M0, 6, 0x0100, 0 }, { M0, 6, 0x0040, 1 }, { M0, 6, 0x0080, 2 }, { M0, 6, 0x0010, 3 },
            { M0, 6, 0x0200, 20 }, { M0, 6, 0x0400, 7 }, { M0, 6, 0x2000, 8 }, { M0, 6, 0x8000, 9 },
            { M0, 9, 1, 24 }, { M0, 9, 1, 25 }, { M0, 9, 3, 26 }, { M0, 9, 3, 27 },
            { M0, 6, 0x1000, 21 }, { M0, 6, 0x4000, 22 }, { M0, 6, 0x4000, 86 },
            { M1, 6, 0x0020, 59 }, { M1, 6, 0x0010, 60 }
        };
        MapTable(pad, kHead, padIdx);
        if (!isXInput)
            MapOne(pad, M1, 6, 2, 61, padIdx);
        MapOne(pad, M1, 6, 0x0080, 62, padIdx);
        MapOne(pad, M1, 6, 0x0040, 63, padIdx);
        MapOne(pad, M2, 9, 0, isSecondary ? 185 : 30, padIdx);
        MapOne(pad, M2, 9, 0, isSecondary ? 186 : 31, padIdx);

        static constexpr MapEntry kTail[] = {
            { M2, 9, 1, 32 }, { M2, 9, 1, 33 }, { M2, 9, 2, 34 }, { M2, 9, 2, 35 },
            { M2, 9, 3, 36 }, { M2, 9, 3, 37 }, { M2, 6, 0x0010, 43 }, { M2, 6, 0x0400, 50 },
            { M2, 6, 0x2000, 52 }, { M2, 6, 0x8000, 53 }, { M2, 6, 0x0200, 54 },
            { M5, 6, 0x2000, 134 }, { M5, 6, 0x8000, 135 }, { M2, 6, 0x4000, 114 }
        };
        MapTable(pad, kTail, padIdx);
    }

    void MapGamepadTriggers(CPad* pad, bool isXInput, bool isClassic, bool isSecondary, int padIdx)
    {
        if (isClassic)
        {
            static constexpr MapEntry kPre[] = {
                { M0, 6, 8, 6 }, { M0, 6, 4, 4 }, { M0, 6, 0x20, 5 }, { M0, 6, 1, 23 }, { M0, 6, 2, 28 },
                { M1, 6, 4, 61 }, { M1, 6, 0x20, 85 },
                { M2, 6, 0x40, 40 }, { M2, 6, 0x80, 41 }, { M2, 6, 8, 44 }, { M2, 6, 8, 45 },
                { M2, 6, 4, 38 }, { M2, 6, 4, 39 }, { M2, 6, 1, 42 }
            };
            MapTable(pad, kPre, padIdx);
            if (!isSecondary)
                MapOne(pad, M2, 6, 1, 136, padIdx);
            static constexpr MapEntry kPost[] = {
                { M2, 6, 0x20, 51 }, { M2, 6, 0x40, 46 }, { M2, 6, 0x80, 47 },
                { M2, 6, 0x40, 55 }, { M2, 6, 0x80, 56 }, { M2, 8, 10, 57 }, { M2, 8, 11, 58 }
            };
            MapTable(pad, kPost, padIdx);
            return;
        }

        if (isXInput)
        {
            static constexpr MapEntry kPre[] = {
                { M0, 8, 10, 6 }, { M0, 8, 11, 4 }, { M0, 8, 11, 5 }, { M0, 6, 4, 23 }, { M0, 6, 8, 28 }, { M0, 6, 0x20, 29 },
                { M1, 8, 11, 61 }, { M1, 8, 11, 85 },
                { M2, 8, 11, 40 }, { M2, 8, 10, 41 }, { M2, 6, 8, 44 }, { M2, 6, 0x40, 45 },
                { M2, 6, 4, 38 }, { M2, 6, 0x80, 39 }, { M2, 6, 0x80, 42 }
            };
            MapTable(pad, kPre, padIdx);
            if (!isSecondary)
                MapOne(pad, M2, 6, 0x80, 136, padIdx);
            static constexpr MapEntry kPost[] = {
                { M2, 6, 0x20, 51 }, { M2, 8, 10, 46 }, { M2, 8, 11, 47 },
                { M2, 8, 11, 55 }, { M2, 8, 10, 56 }, { M2, 6, 4, 57 }, { M2, 6, 8, 58 }
            };
            MapTable(pad, kPost, padIdx);
            return;
        }

        static constexpr MapEntry kPre[] = {
            { M0, 6, 1, 6 }, { M0, 6, 2, 4 }, { M0, 6, 2, 5 }, { M0, 6, 4, 23 }, { M0, 6, 8, 28 }, { M0, 6, 0x20, 29 },
            { M1, 6, 2, 61 }, { M1, 6, 2, 85 },
            { M2, 6, 2, 40 }, { M2, 6, 1, 41 }, { M2, 6, 8, 44 }, { M2, 6, 0x40, 45 },
            { M2, 6, 4, 38 }, { M2, 6, 0x80, 39 }, { M2, 6, 0x80, 42 }
        };
        MapTable(pad, kPre, padIdx);
        if (!isSecondary)
            MapOne(pad, M2, 6, 0x80, 136, padIdx);
        static constexpr MapEntry kPost[] = {
            { M2, 6, 0x20, 51 }, { M2, 6, 1, 46 }, { M2, 6, 2, 47 },
            { M2, 6, 2, 55 }, { M2, 6, 1, 56 }, { M2, 6, 4, 57 }, { M2, 6, 8, 58 }
        };
        MapTable(pad, kPost, padIdx);
    }

    void MapFrontendGamepad(CPad* pad, int padIdx)
    {
        static constexpr MapEntry kFrontendPad[] = {
            { M5, 6, 0x0800, 76 }, { M5, 6, 0x1000, 65 }, { M5, 6, 0x4000, 64 }, { M5, 6, 0x8000, 66 }, { M5, 6, 0x2000, 67 },
            { M5, 9, 0, 72 }, { M5, 9, 1, 73 }, { M5, 9, 2, 74 }, { M5, 9, 3, 75 },
            { M5, 6, 0x0040, 77 }, { M5, 6, 0x0020, 78 }, { M5, 6, 0x0080, 79 }, { M5, 6, 0x0010, 80 },
            { M5, 6, 0x0004, 81 }, { M5, 6, 0x0008, 82 }, { M5, 6, 0x0001, 83 }, { M5, 6, 0x0002, 84 }
        };
        MapTable(pad, kFrontendPad, padIdx);
    }
}

void CPad::InjectHooks()
{
    Core::Hook::Install(0x8340F0, &tPadValues::AllocHistory);
    Core::Hook::Install(0x834130, &tPadValues::GetAnalogValue);
    Core::Hook::Install(0x834300, &HookedSetPadNumber);
    Core::Hook::Install(0x834630, &CPad::CopySettings);
    Core::Hook::Install(0x834670, &HookedTouchLastUpdateTime);
    Core::Hook::Install(0x834680, &HookedGetTimeSinceLastUpdate);
    Core::Hook::Install(0x834690, &HookedGetJoystick);
    Core::Hook::Install(0x8346B0, &CPad::GetFrontendAxisLR);
    Core::Hook::Install(0x8346F0, &CPad::GetFrontendAxisUD);
    Core::Hook::Install(0x8348F0, &CPad::FindKeyMapping);
    Core::Hook::Install(0x00834480, &CPad::RemapKey);
    Core::Hook::Install(0x00834730, &CPad::GetAnalogAxisInt);
    Core::Hook::Install(0x008347A0, &CPad::GetAnalogAxisIntInverted);
    Core::Hook::Install(0x008347C0, &CPad::GetAnalogAxisFloat);
    Core::Hook::Install(0x00834830, &CPad::GetAnalogAxisFloatInverted);
    Core::Hook::Install(0x00834870, &CPad::GetAnalogTriggerInt);
    Core::Hook::Install(0x008348B0, &CPad::GetAnalogTriggerFloat);
    Core::Hook::Install(0x008349B0, &CPad::InitDefaultMappings);
    Core::Hook::Install(0x7C3900, &HookedGetPad);
    Core::Hook::Install(0x7C3950, &HookedGetPadChecked);
    Core::Hook::Install(0x7C3990, &HookedGetPlayerPad);
    Core::Hook::Install(0x7C39A0, &HookedGetDebugPad);

    Core::Log::Info("CPad hooks installed (14 functions)");
}

// 0x8340F0
void __thiscall tPadValues::AllocHistory()
{
    if (!m_pHistory)
    {
        m_pHistory = static_cast<tValueHistory*>(RageAlloc(sizeof(tValueHistory)));
        for (int32 i = 0; i < 64; ++i)
        {
            m_pHistory->m_aItems[i].m_nValue = 0;
            m_pHistory->m_aItems[i].m_nLastUpdateTime = 0;
        }
    }
}

// 0x834130
double __thiscall tPadValues::GetAnalogValue() const
{
    const uint8 raw = m_nUnknown4 ^ m_nCurrentValue;
    const float val = (static_cast<float>(raw) - 127.5f) * (1.0f / 127.5f);
    if (val < -1.0f)
        return -1.0f;
    if (val > 1.0f)
        return 1.0f;
    return val;
}

// 0x834300
int32 __thiscall CPad::SetPadNumber(int32 padIndex)
{
    m_nPadNumber = padIndex;
    m_mapper0.m_nPadIndex = padIndex;
    m_mapper1.m_nPadIndex = padIndex;
    m_mapper2.m_nPadIndex = padIndex;
    m_mapper3.m_nPadIndex = padIndex;
    m_mapper4.m_nPadIndex = padIndex;
    m_mapper5.m_nPadIndex = padIndex;
    return padIndex;
}

// 0x834630
uint8 __thiscall CPad::CopySettings(const CPad* src)
{
    m_bIsUsingKeyboardForAim = src->m_bIsUsingKeyboardForAim;
    m_bUnk328B = src->m_bUnk328B;
    m_bIsUsingKeyboardForHeli = src->m_bIsUsingKeyboardForHeli;
    m_bUnk328C = src->m_bUnk328C;
    return m_bUnk328C;
}

// 0x834670
uint32 __thiscall CPad::TouchLastUpdateTime()
{
    const uint32 now = CTimer::ms_nTimeMs;
    m_nLastUpdateTime = now;
    return now;
}

// 0x834680
uint32 __thiscall CPad::GetTimeSinceLastUpdate() const
{
    return CTimer::ms_nTimeMs - m_nLastUpdateTime;
}

// 0x834690
void* __thiscall CPad::GetJoystick() const
{
    return reinterpret_cast<uint8*>(Core::Rebase(0x110A590)) + kJoystickStride * m_nPadNumber;
}

// 0x8346B0
tPadValues* __thiscall CPad::GetFrontendAxisLR(uint8 allowMouse)
{
    if (allowMouse && Core::StaticRef<int32>(0x10FB7F4))
        return &m_aValues[INPUT_FE_MOUSE_LR];

    tPadValues& axis = m_aValues[INPUT_FRONTEND_AXIS_LR];
    if ((axis.m_nCurrentValue ^ axis.m_nUnknown4) == 0x80u)
        return &m_aValues[INPUT_FRONTEND_AXIS_X];

    return &axis;
}

// 0x8346F0
tPadValues* __thiscall CPad::GetFrontendAxisUD(uint8 allowMouse)
{
    if (allowMouse && Core::StaticRef<int32>(0x10FB7F8))
        return &m_aValues[INPUT_FE_MOUSE_UD];

    tPadValues& axis = m_aValues[INPUT_FRONTEND_AXIS_UD];
    if ((axis.m_nCurrentValue ^ axis.m_nUnknown4) == 0x80u)
        return &m_aValues[INPUT_FRONTEND_AXIS_Y];

    return &axis;
}

// 0x8348F0
int32 __thiscall CPad::FindKeyMapping(int32 mapperIndex, int32 controlIndex, uint32* outKey, uint32* outDevice, int32 startIndex)
{
    ioMapper* mapper = GetMapperBySwitchIndex(this, mapperIndex);
    if (!mapper)
        return -1;

    if (startIndex >= mapper->m_nCount)
        return -1;

    tPadValues* target = &m_aValues[controlIndex];
    int32 idx = startIndex;
    while (mapper->m_apValues[idx] != target)
    {
        if (++idx >= mapper->m_nCount)
            return -1;
    }

    if (idx == -1)
        return -1;

    *outKey = mapper->m_aKeys[idx] & 0x00FFFFFFu;
    *outDevice = mapper->m_aDevices[idx];
    return idx;
}

// 0x7C3900
CPad* __cdecl CPad::GetPad()
{
    CPad* pads = GetPadsArray();
    const int32 idx = CPlayerInfo::ms_nLocalPlayerIndex;
    if (idx == -1)
        return &pads[2];

    CPlayerInfo* info = CPlayerInfo::ms_apPlayers[idx];
    if (!info || info->m_nFlags != 0 || !info->m_pPed || info->m_pPed->m_nUnkA80 == 1)
        return &pads[2];

    return &pads[0];
}

// 0x7C3950
CPad* __cdecl CPad::GetPadChecked(uint8 checkDisabled)
{
    CPad* pads = GetPadsArray();
    const int32 idx = CPlayerInfo::ms_nLocalPlayerIndex;
    if (idx == -1)
        return &pads[2];

    CPlayerInfo* info = CPlayerInfo::ms_apPlayers[idx];
    if (!info || (checkDisabled && info->m_nFlags != 0))
        return &pads[2];

    return &pads[0];
}

// 0x7C3990
CPad* __cdecl CPad::GetPlayerPad()
{
    return &GetPadsArray()[0];
}

// 0x7C39A0
CPad* __cdecl CPad::GetDebugPad()
{
    return &GetPadsArray()[3];
}

int __fastcall CPad::RemapKey(
    CPad* self,
    void* /*edx*/,
    int mapperIndex,
    int device,
    int oldKey,
    int controlIndex,
    int newDevice,
    int newKey,
    uint8_t isCompound,
    uint8_t isLowByte,
    uint8_t matchOldKey)
{
    CPadMapper* mapper = GetMapperBySwitchIndex(self, mapperIndex);
    if (mapper == nullptr)
        return mapperIndex;

    if (isCompound != 0)
    {
        if (isLowByte != 0)
            oldKey &= 0xFF;
        else
            oldKey &= 0xFF00;
    }

    const int count = mapper->m_nCount;
    tPadValues* targetVal = &self->m_aValues[controlIndex];
    int slot = 0;

    for (int attempt = 0; attempt < 6; ++attempt)
    {
        int found = -1;
        for (int i = slot; i < count; ++i)
        {
            if (mapper->m_apValues[i] == targetVal)
            {
                found = i;
                break;
            }
        }

        if (found != -1)
        {
            const uint32_t rawKey = mapper->m_aKeys[found] & 0x00FFFFFFu;
            uint32_t compareKey = rawKey;
            if (isCompound != 0)
                compareKey = (isLowByte != 0) ? (rawKey & 0xFFu) : (rawKey & 0xFF00u);

            if (static_cast<uint32_t>(device) == mapper->m_aDevices[found] &&
                (matchOldKey == 0 || static_cast<uint32_t>(oldKey) == compareKey))
            {
                if (isCompound == 0)
                {
                    // 0x0063A980: ioMapper::SetMappingAt (harici rage::ioMapper metodu)
                    return Core::Hook::CallMethod<int>(
                        0x0063A980,
                        mapper,
                        found,
                        newDevice,
                        newKey,
                        mapper->m_apValues[found],
                        -1);
                }

                uint32_t combinedKey = 0;
                if (isLowByte != 0)
                    combinedKey = (static_cast<uint32_t>(newKey) & 0xFFu) | (rawKey & 0xFF00u);
                else
                    combinedKey = (rawKey & 0xFFu) | (static_cast<uint32_t>(newKey) & 0xFF00u);

                return Core::Hook::CallMethod<int>(
                    0x0063A980,
                    mapper,
                    found,
                    14,
                    combinedKey,
                    mapper->m_apValues[found],
                    -1);
            }
        }

        slot = found + 1;
    }

    return slot;
}

int __cdecl CPad::GetAnalogAxisInt(const tPadValues* val)
{
    const float deadzoned = ApplyDeadzone(ClampNormalizedAxis(val), 0.25f);
    return static_cast<int>(deadzoned * 127.5f);
}

int __cdecl CPad::GetAnalogAxisIntInverted(const tPadValues* val)
{
    const int v = GetAnalogAxisInt(val);
    return (Core::StaticRef<int>(0x010C7A04) != 0) ? -v : v;
}

float __cdecl CPad::GetAnalogAxisFloat(const tPadValues* val)
{
    return ApplyDeadzone(ClampNormalizedAxis(val), 0.25f);
}

float __cdecl CPad::GetAnalogAxisFloatInverted(const tPadValues* val)
{
    const float v = GetAnalogAxisFloat(val);
    return (Core::StaticRef<int>(0x010C7A04) != 0) ? -v : v;
}

int __cdecl CPad::GetAnalogTriggerInt(const tPadValues* val)
{
    const uint8_t raw = static_cast<uint8_t>(val->m_nUnknown4 ^ val->m_nCurrentValue);
    const float f = static_cast<float>(static_cast<double>(raw) * (1.0 / 255.0));
    const float deadzoned = ApplyDeadzone(f, 0.25f);
    return static_cast<int>(deadzoned * 255.0f);
}

float __cdecl CPad::GetAnalogTriggerFloat(const tPadValues* val)
{
    const uint8_t raw = static_cast<uint8_t>(val->m_nUnknown4 ^ val->m_nCurrentValue);
    const float f = static_cast<float>(static_cast<double>(raw) * (1.0 / 255.0));
    return ApplyDeadzone(f, 0.25f);
}

int __fastcall CPad::InitDefaultMappings(CPad* self, void* /*edx*/)
{
    // 0x0063A9C0: ioMapper::Clear (jpt_63A9E5 / jpt_63AA28 atlama tabloları dump'ta olmadığı için korundu)
    Core::Hook::CallMethod<void>(0x0063A9C0, &self->m_mapper0);
    self->m_mapper0.m_nCount = 0;
    Core::Hook::CallMethod<void>(0x0063A9C0, &self->m_mapper1);
    self->m_mapper1.m_nCount = 0;
    Core::Hook::CallMethod<void>(0x0063A9C0, &self->m_mapper2);
    self->m_mapper2.m_nCount = 0;
    Core::Hook::CallMethod<void>(0x0063A9C0, &self->m_mapper5);
    self->m_mapper5.m_nCount = 0;
    Core::Hook::CallMethod<void>(0x0063A9C0, &self->m_mapper4);
    self->m_mapper4.m_nCount = 0;
    Core::Hook::CallMethod<void>(0x0063A9C0, &self->m_mapper3);
    self->m_mapper3.m_nCount = 0;

    const int classicConfig = Core::StaticRef<int>(0x010C7A14);
    self->m_nSecondaryPadNumber = 1;

    void* joy0 = self->GetJoystick();
    const bool primaryIsXInput = IsJoystickXInputOrSpecial(joy0) || Core::StaticRef<int>(0x0188B26C) == 0;

    MapGamepadBase(self, primaryIsXInput, false, -1);
    bool primaryClassic = (classicConfig != 0);
    if (primaryIsXInput && primaryClassic)
        primaryClassic = (Core::Hook::CallMethod<uint8_t>(0x008972E0, joy0) == 0);
    MapGamepadTriggers(self, primaryIsXInput, primaryClassic, false, -1);

    if (self->m_nSecondaryPadNumber >= 0)
    {
        auto* joyTable = reinterpret_cast<uint8_t*>(Core::Rebase(0x0110A590));
        void* joySec = joyTable + kJoystickStride * self->m_nSecondaryPadNumber;
        const bool secIsXInput = IsJoystickXInputOrSpecial(joySec) || Core::StaticRef<int>(0x0188B26C) <= 1;

        MapGamepadBase(self, secIsXInput, true, self->m_nSecondaryPadNumber);
        bool secClassic = (classicConfig != 0);
        if (secIsXInput && secClassic)
            secClassic = (Core::Hook::CallMethod<uint8_t>(0x008972E0, joySec) == 0);
        MapGamepadTriggers(self, secIsXInput, secClassic, true, self->m_nSecondaryPadNumber);
    }

    static constexpr MapEntry kPrimaryKbMouse[] = {
        { M0, 0, 47, 0 }, { M0, 0, 42, 1 }, { M0, 0, 57, 2 }, { M0, 3, 1, 4 }, { M0, 0, 33, 3 }, { M0, 3, 2, 87 },
        { M0, 0, 18, 23 }, { M0, 5, 0, 8 }, { M0, 5, 1, 9 }, { M0, 5, 0, 24 }, { M0, 5, 1, 25 }, { M0, 5, 0, 26 },
        { M0, 5, 1, 27 }, { M0, 5, 0, 179 }, { M0, 5, 1, 180 }, { M0, 0, 29, 20 }, { M0, 0, 46, 7 }, { M0, 0, 16, 28 },
        { M0, 0, 19, 29 }, { M0, 0, 200, 21 }, { M0, 0, 70, 22 }, { M0, 5, 0, 93 }, { M0, 5, 1, 94 }, { M0, 0, 17, 14 },
        { M0, 0, 31, 15 }, { M0, 0, 30, 12 }, { M0, 0, 32, 13 }, { M0, 5, 0, 10 }, { M0, 5, 1, 11 }, { M0, 0, 20, 86 },
        { M0, 0, 2, 100 }, { M0, 0, 3, 101 }, { M0, 0, 4, 102 }, { M0, 0, 5, 103 }, { M0, 0, 6, 104 }, { M0, 0, 7, 105 },
        { M0, 0, 8, 106 }, { M0, 0, 9, 107 }, { M0, 0, 10, 108 }, { M0, 0, 11, 109 },
        { M1, 3, 1, 59 }, { M1, 0, 19, 60 }, { M1, 3, 1, 61 }, { M1, 0, 16, 62 }, { M1, 0, 57, 63 },
        { M2, 0, 42, 32 }, { M2, 0, 29, 33 }, { M2, 0, 30, 30 }, { M2, 0, 32, 31 }, { M2, 14, 0xCBCD, 92 },
        { M2, 3, 1, 38 }, { M2, 3, 1, 39 }, { M2, 0, 42, 183 }, { M2, 0, 33, 43 }, { M2, 0, 35, 42 }, { M2, 0, 57, 44 },
        { M2, 0, 17, 46 }, { M2, 0, 31, 47 }, { M2, 0, 46, 50 }, { M2, 5, 0, 52 }, { M2, 5, 1, 53 }, { M2, 0, 45, 114 },
        { M2, 0, 34, 54 }
    };
    MapTable(self, kPrimaryKbMouse, -1);

    const uint16_t hornKey = (Core::StaticRef<uint8_t>(0x010F4F48) == 'j' || Core::StaticRef<uint8_t>(0x010F4F4B) != 0) ? 56u : 58u;
    MapOne(self, M2, 0, hornKey, 51, -1);

    static constexpr MapEntry kVehKb[] = {
        { M2, 0, 17, 40 }, { M2, 0, 31, 41 }, { M2, 0, 17, 55 }, { M2, 0, 31, 56 },
        { M2, 0, 75, 57 }, { M2, 0, 77, 58 }, { M2, 0, 72, 141 }, { M2, 0, 80, 142 },
        { M2, 0, 30, 143 }, { M2, 0, 32, 144 }
    };
    MapTable(self, kVehKb, -1);

    MapOne(self, M2, 6, (classicConfig != 0) ? 1 : 0x80, 112, -1);

    static constexpr MapEntry kPhoneAndMisc[] = {
        { M2, 0, 16, 112 }, { M2, 0, 44, 113 }, { M2, 0, 19, 136 },
        { M0, 2, 0, 89 }, { M0, 2, 1, 88 },
        { M0, 6, 0x1000, 130 }, { M0, 6, 0x4000, 131 }, { M0, 6, 0x8000, 132 }, { M0, 6, 0x2000, 133 },
        { M0, 0, 200, 130 }, { M0, 0, 208, 131 }, { M0, 0, 203, 132 }, { M0, 0, 205, 133 },
        { M0, 6, 0x0040, 181 }, { M0, 6, 0x0020, 182 }, { M0, 0, 28, 181 }, { M0, 0, 14, 182 }, { M0, 0, 208, 184 },
        { M2, 2, 0, 89 }, { M2, 2, 1, 88 },
        { M4, 6, 0x0100, 146 }, { M4, 0, 59, 145 }, { M4, 0, 60, 146 }, { M4, 0, 61, 147 }, { M4, 0, 1, 148 },
        { M3, 0, 1, 124 }, { M3, 0, 22, 125 }, { M3, 0, 21, 126 }, { M3, 0, 46, 127 }, { M3, 0, 21, 128 },
        { M5, 0, 42, 129 }, { M5, 0, 54, 129 }, { M5, 0, 48, 135 }, { M5, 0, 49, 134 }, { M5, 3, 1, 137 }, { M5, 3, 2, 138 }
    };
    MapTable(self, kPhoneAndMisc, -1);

    if (self->m_nSecondaryPadNumber >= 0)
    {
        const int sec = self->m_nSecondaryPadNumber;
        MapOne(self, M2, 6, (classicConfig != 0) ? 1 : 0x80, 112, sec);
        static constexpr MapEntry kSecPhone[] = {
            { M0, 6, 0x1000, 130 }, { M0, 6, 0x4000, 131 }, { M0, 6, 0x8000, 132 }, { M0, 6, 0x2000, 133 },
            { M0, 6, 0x0040, 181 }, { M0, 6, 0x0020, 182 }, { M4, 6, 0x0100, 146 }
        };
        MapTable(self, kSecPhone, sec);
    }

    MapFrontendGamepad(self, -1);
    if (self->m_nSecondaryPadNumber >= 0)
        MapFrontendGamepad(self, self->m_nSecondaryPadNumber);

    self->m_nMenuAcceptMask = 64u;
    self->m_nMenuCancelMask = 32u;

    static constexpr MapEntry kFrontendKb[] = {
        { M5, 0, 1, 76 }, { M5, 0, 200, 65 }, { M5, 0, 208, 64 }, { M5, 0, 203, 66 }, { M5, 0, 205, 67 },
        { M5, 0, 28, 77 }, { M5, 0, 156, 77 }, { M5, 0, 14, 78 }, { M5, 0, 18, 81 },
        { M5, 5, 0, 93 }, { M5, 5, 1, 94 }, { M5, 5, 1, 83 }, { M5, 5, 0, 84 },
        { M5, 0, 209, 83 }, { M5, 0, 201, 84 }, { M5, 14, 0x201E, 96 }, { M5, 14, 0x1F11, 95 },
        { M5, 0, 17, 166 }, { M5, 0, 31, 167 }, { M5, 0, 30, 168 }, { M5, 0, 32, 169 },
        { M5, 2, 0, 140 }, { M5, 2, 1, 139 }, { M5, 0, 15, 97 }, { M5, 0, 57, 98 },
        { M5, 0, 57, 79 }, { M5, 0, 33, 80 }, { M5, 0, 16, 82 }, { M5, 0, 15, 99 },
        { M5, 0, 211, 149 }, { M5, 0, 57, 150 }, { M5, 0, 203, 151 }, { M5, 0, 205, 152 },
        { M5, 0, 50, 153 }, { M5, 0, 31, 154 }, { M5, 0, 22, 155 }, { M5, 0, 35, 156 },
        { M5, 0, 26, 157 }, { M5, 0, 27, 158 }, { M5, 0, 200, 159 }, { M5, 0, 208, 160 },
        { M5, 0, 20, 162 }, { M5, 0, 48, 163 }, { M5, 0, 37, 161 }, { M5, 0, 51, 164 }, { M5, 0, 52, 165 },
        { M5, 0, 2, 115 }, { M5, 0, 3, 116 }, { M5, 0, 4, 117 }, { M5, 0, 5, 118 },
        { M5, 0, 79, 115 }, { M5, 0, 80, 116 }, { M5, 0, 81, 117 }, { M5, 0, 75, 118 },
        { M5, 0, 50, 119 }, { M5, 0, 47, 120 }, { M5, 0, 211, 121 }, { M5, 0, 63, 122 }, { M5, 0, 25, 123 },
        { M0, 0, 25, 170 },
        { M5, 6, 0x0080, 174 }, { M5, 0, 57, 174 }, { M5, 6, 0x0010, 171 }, { M5, 0, 64, 171 },
        { M5, 0, 46, 172 }, { M5, 0, 47, 173 }, { M5, 0, 56, 178 }
    };
    MapTable(self, kFrontendKb, -1);

    if (self->m_nSecondaryPadNumber >= 0)
    {
        MapOne(self, M5, 6, 0x0080, 174, self->m_nSecondaryPadNumber);
        MapOne(self, M5, 6, 0x0010, 171, self->m_nSecondaryPadNumber);
    }

    static constexpr MapEntry kSecondarySlots[] = {
        { M0, 0, 0, 0 }, { M0, 0, 0, 1 }, { M0, 0, 0, 2 }, { M0, 0, 0, 4 }, { M0, 0, 0, 3 }, { M0, 0, 0, 87 },
        { M0, 0, 0, 23 }, { M0, 0, 0, 8 }, { M0, 0, 0, 9 }, { M0, 0, 0, 179 }, { M0, 0, 0, 180 }, { M0, 0, 0, 20 },
        { M0, 0, 0, 7 }, { M0, 0, 0, 28 }, { M0, 0, 0, 29 }, { M0, 0, 0, 21 }, { M0, 0, 0, 93 }, { M0, 0, 0, 94 },
        { M0, 0, 0, 14 }, { M0, 0, 0, 15 }, { M0, 0, 0, 12 }, { M0, 0, 0, 13 }, { M0, 0, 0, 10 }, { M0, 0, 0, 11 },
        { M0, 0, 0, 86 }, { M0, 0, 0, 100 }, { M0, 0, 0, 101 }, { M0, 0, 0, 102 }, { M0, 0, 0, 103 }, { M0, 0, 0, 104 },
        { M0, 0, 0, 105 }, { M0, 0, 0, 106 }, { M0, 0, 0, 107 }, { M0, 0, 0, 108 }, { M0, 0, 0, 109 }, { M0, 0, 0, 130 },
        { M0, 0, 0, 131 }, { M0, 0, 0, 132 }, { M0, 0, 0, 133 }, { M0, 0, 156, 181 }, { M0, 0, 0, 182 }, { M0, 0, 0, 184 },
        { M0, 0, 0, 170 },
        { M1, 0, 0, 59 }, { M1, 0, 0, 60 }, { M1, 0, 0, 61 }, { M1, 0, 0, 62 }, { M1, 0, 0, 63 },
        { M2, 0, 0, 32 }, { M2, 0, 0, 33 }, { M2, 0, 0, 30 }, { M2, 0, 0, 31 }, { M2, 0, 0, 38 }, { M2, 0, 0, 39 },
        { M2, 0, 0, 183 }, { M2, 0, 0, 43 }, { M2, 0, 0, 42 }, { M2, 0, 0, 44 }, { M2, 0, 0, 46 }, { M2, 0, 0, 47 },
        { M2, 0, 0, 50 }, { M2, 0, 0, 52 }, { M2, 0, 0, 53 }, { M2, 0, 0, 114 }, { M2, 0, 0, 54 }, { M2, 0, 0, 51 },
        { M2, 0, 0, 40 }, { M2, 0, 0, 41 }, { M2, 0, 0, 55 }, { M2, 0, 0, 56 }, { M2, 0, 0, 57 }, { M2, 0, 0, 58 },
        { M2, 0, 0, 141 }, { M2, 0, 0, 142 }, { M2, 0, 0, 143 }, { M2, 0, 0, 144 }, { M2, 0, 0, 112 }, { M2, 0, 0, 113 },
        { M2, 0, 0, 136 },
        { M5, 0, 0, 135 }, { M5, 0, 0, 134 },
        { M3, 0, 0, 125 }, { M3, 0, 0, 126 }
    };
    return MapTable(self, kSecondarySlots, -1);
}
