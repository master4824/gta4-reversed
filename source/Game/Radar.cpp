#include "StdInc.h"
#include "Game/Radar.h"
#include "Core/Hook.h"
#include "Core/Log.h"
#include <cstdio>
#include <intrin.h>

namespace
{

// 0x005B1C10: RAGE TLS allocator Free
void RageFree(void* ptr)
{
    if (!ptr)
        return;
    auto** tls0 = *reinterpret_cast<void***>(__readfsdword(0x2C));
    void* allocator = tls0[2];
    auto* vtbl = *reinterpret_cast<void***>(allocator);
    using FreeFn = void(__thiscall*)(void*, void*);
    reinterpret_cast<FreeFn>(vtbl[3])(allocator, ptr);
}

sRadarTrace* GetTraceOrSimple(int32 idx)
{
    sRadarTrace* trace = CRadar::ms_RadarTrace[idx];
    return trace->m_bNotSimple ? trace : CRadar::ms_RadarTrace[CRadar::ms_iSimpleBlip];
}

// 0x00441F60
bool IsTraceFlagSet(int32 idx, uint32 flagMask)
{
    const sRadarTrace* trace = GetTraceOrSimple(idx);
    return (static_cast<uint16>(trace->m_nFlags) & flagMask) != 0;
}

// 0x00441FC0
const int32* GetTraceProperties(int32 idx)
{
    const sRadarTrace* trace = GetTraceOrSimple(idx);
    return static_cast<const int32*>(trace->m_pProperties);
}

// 0x00441FF0
void GetTracePosition(float* outPos, int32 idx)
{
    const sRadarTrace* trace = CRadar::ms_RadarTrace[idx];
    if (trace->m_bNotSimple)
    {
        outPos[0] = trace->m_vPos.x;
        outPos[1] = trace->m_vPos.y;
        outPos[2] = trace->m_vPos.z;
    }
    else
    {
        trace->GetSimplePos(outPos[0], outPos[1]);
        outPos[2] = 0.0f;
    }
}

// 0x00442030
int32 GetTraceBlipType(int32 idx)
{
    return GetTraceOrSimple(idx)->m_nBlipType;
}

// 0x004420E0
void SetTraceProperties(int32 idx, void* props)
{
    sRadarTrace* trace = CRadar::ms_RadarTrace[idx];
    if (trace->m_bNotSimple)
        trace->m_pProperties = props;
}

// 0x00442100
int32 SetTracePosition(int32 idx, const CVector* vec)
{
    sRadarTrace* trace = CRadar::ms_RadarTrace[idx];
    if (trace->m_bNotSimple)
    {
        trace->m_vPos = *vec;
    }
    else
    {
        trace->SetSimplePos(vec->x, vec->y);
    }
    return reinterpret_cast<int32>(trace);
}

// 0x0080A150
uint8 SetTraceFlags(int32 idx, uint16 flagMask)
{
    sRadarTrace* trace = GetTraceOrSimple(idx);
    trace->m_nFlags |= flagMask;
    return static_cast<uint8>(reinterpret_cast<uintptr_t>(trace));
}

// 0x0080B9D0
uint8 ClearTraceFlags(int32 idx, uint16 flagMask)
{
    sRadarTrace* trace = GetTraceOrSimple(idx);
    if ((static_cast<uint16>(trace->m_nFlags) & flagMask) != 0)
        trace->m_nFlags &= ~static_cast<uint32>(flagMask);
    return static_cast<uint8>(reinterpret_cast<uintptr_t>(trace));
}

// 0x0080A180
int32 GetTraceColour(int32 idx)
{
    return static_cast<int32>(GetTraceOrSimple(idx)->m_nColour);
}

// 0x0080A1E0
uint8 SetTraceColour(int32 idx, uint32 colour)
{
    sRadarTrace* trace = CRadar::ms_RadarTrace[idx];
    if (trace->m_bNotSimple)
        trace->m_nColour = colour;
    return static_cast<uint8>(reinterpret_cast<uintptr_t>(trace));
}

// 0x0080A200
uint8 SetTraceDisplayMode(int32 idx, int32 mode)
{
    sRadarTrace* trace = CRadar::ms_RadarTrace[idx];
    if (trace->m_bNotSimple)
        trace->m_nDisplayMode = mode;
    return static_cast<uint8>(reinterpret_cast<uintptr_t>(trace));
}

// 0x0080A220
uint8 SetTraceCategory(int32 idx, int32 category)
{
    sRadarTrace* trace = CRadar::ms_RadarTrace[idx];
    if (trace->m_bNotSimple)
        trace->m_nBlipCategory = category;
    return static_cast<uint8>(reinterpret_cast<uintptr_t>(trace));
}

// 0x0080A240
uint8 SetTraceAlpha(int32 idx, uint8 alpha)
{
    sRadarTrace* trace = CRadar::ms_RadarTrace[idx];
    if (trace->m_bNotSimple)
        trace->m_nAlpha = alpha;
    return static_cast<uint8>(reinterpret_cast<uintptr_t>(trace));
}

// 0x0086EE20
void ClearGpsBlipIfMatches(int32 actualIndex)
{
    int32& gpsState = Core::StaticRef<int32>(0x11E6DC4);
    if (gpsState == 0 || gpsState == 5 || gpsState == 4)
        return;

    if (Core::StaticRef<int32>(0x11E6DCC) == actualIndex)
        gpsState = 0;
}

// 0x0086EE50
uint8 SetGpsBlipColourIfMatches(int32 actualIndex, int32 colour)
{
    if (Core::StaticRef<int32>(0x11E6DCC) == actualIndex)
        Core::StaticRef<int32>(0x11E6DD4) = colour;
    return static_cast<uint8>(colour);
}

// 0x0086F600
uint8 StartGpsRoute(const float* pos, int32 entityPtr, int32 blipIdx, int32 colour)
{
    return Core::Hook::CallMethod<uint8>(
        0x0086EFC0,
        reinterpret_cast<void*>(Core::Rebase(0x011E6060)),
        pos,
        entityPtr,
        blipIdx,
        0,
        1,
        colour);
}

} // namespace

void CRadar::InjectHooks()
{
    Core::Hook::Install(0x80AA30, &CRadar::AssignBlipHandle);
    Core::Hook::Install(0x80AA80, &CRadar::ConvertUniqueBlipToActualBlip);
    Core::Hook::Install(0x80E600, &CRadar::IsBlipIdInUse);
    Core::Hook::Install(0x80E620, &CRadar::RemoveBlip);
    Core::Hook::Install(0x80E720, &CRadar::SetBlipParameterFloat);
    Core::Hook::Install(0x80E770, &CRadar::SetBlipVectorParam);
    Core::Hook::Install(0x80EAF0, &CRadar::GetBlipEntity);
    Core::Hook::Install(0x80F980, &CRadar::SetBlipNameFromGxt);
    Core::Hook::Install(0x810DC0, &CRadar::SetBlipParameter);

    Core::Hook::Install(0xBB1DB0, &CRadar::GetSimpleBlipHandle);
    Core::Hook::Install(0xBB1EF0, &CRadar::GetBlipCategory);
    Core::Hook::Install(0xBB1F30, &CRadar::GetBlipType);
    Core::Hook::Install(0xBB1F70, &CRadar::GetBlipSprite);
    Core::Hook::Install(0xBB20C0, &CRadar::SetBlipCoordinates);
    Core::Hook::Install(0xBB2420, &CRadar::SetBlipColour);
    Core::Hook::Install(0xBB2440, &CRadar::SetBlipDisplay);
    Core::Hook::Install(0xBB2540, &CRadar::IsBlipFlag8Set);
    Core::Hook::Install(0xBB2580, &CRadar::SetBlipFlashes);
    Core::Hook::Install(0xBB25C0, &CRadar::SetBlipShortRange);
    Core::Hook::Install(0xBB25E0, &CRadar::SetBlipFriendly);
    Core::Hook::Install(0xBB2620, &CRadar::SetBlipScale);
    Core::Hook::Install(0xBB2640, &CRadar::SetBlipPriority);
    Core::Hook::Install(0xBB2660, &CRadar::SetBlipDisplayMode);
    Core::Hook::Install(0xBB2680, &CRadar::SetBlipSprite);
    Core::Hook::Install(0xBB2710, &CRadar::SetBlipRoute);
    Core::Hook::Install(0xBB2750, &CRadar::SetBlipMinimalClean);
    Core::Hook::Install(0xBB2770, &CRadar::DoesBlipExist);

    Core::Log::Info("CRadar hooks installed (27 functions)");
}

// 0x80AA30
int32 __cdecl CRadar::AssignBlipHandle(int32 actualIndex)
{
    sRadarTrace* trace = ms_RadarTrace[actualIndex];
    if (!trace)
        return -1;

    const uint16 nextRef = (ms_nNextBlipRef >= 0xFFFEu) ? 1u : static_cast<uint16>(ms_nNextBlipRef + 1u);
    ms_nNextBlipRef = nextRef;
    trace->m_nReferenceIndex = nextRef;
    return actualIndex | (static_cast<int32>(trace->m_nReferenceIndex) << 16);
}

// 0x80AA80
int32 __cdecl CRadar::ConvertUniqueBlipToActualBlip(int32 blipHandle)
{
    if (blipHandle == -1)
        return -1;

    const uint16 actualIndex = static_cast<uint16>(blipHandle & 0xFFFF);
    if (actualIndex > 0x5DBu)
        return -1;

    sRadarTrace* trace = ms_RadarTrace[actualIndex];
    if (!trace || static_cast<uint16>(static_cast<uint32>(blipHandle) >> 16) != trace->m_nReferenceIndex)
        return -1;

    return actualIndex;
}

// 0x80E600
bool __cdecl CRadar::IsBlipIdInUse(int32 blipHandle)
{
    const int32 actualIndex = ConvertUniqueBlipToActualBlip(blipHandle);
    return actualIndex >= 0 && ms_RadarTrace[actualIndex] != nullptr;
}

// 0x80E620
uint8 __cdecl CRadar::RemoveBlip(int32 index, uint8 isScriptHandle)
{
    const int32 actualIndex = isScriptHandle ? ConvertUniqueBlipToActualBlip(index) : index;
    if (actualIndex < 0)
        return 0;

    sRadarTrace* trace = ms_RadarTrace[actualIndex];
    if (!trace)
        return 0;

    trace->m_nDisplay = 0;
    ClearGpsBlipIfMatches(actualIndex);

    const uint32 tlsIdx = Core::StaticRef<uint32>(0x17237B0);
    auto** tlsArray = reinterpret_cast<void***>(__readfsdword(0x2C));
    if (tlsArray[tlsIdx][2])
        RageFree(ms_RadarTrace[actualIndex]);

    ms_RadarTrace[actualIndex] = nullptr;
    return 1;
}

// 0x80E720
int32 __cdecl CRadar::SetBlipParameterFloat(int32 paramId, int32 blipHandle, float value)
{
    const int32 actualIndex = ConvertUniqueBlipToActualBlip(blipHandle);
    if (actualIndex < 0)
        return actualIndex;

    sRadarTrace* trace = ms_RadarTrace[actualIndex];
    if (!trace)
        return 0;

    if (paramId == 0)
    {
        if (trace->m_bNotSimple)
            trace->m_fScale = value;
    }
    else if (paramId == 16)
    {
        if (trace->m_bNotSimple)
            trace->m_fRotation = value;
    }

    return reinterpret_cast<int32>(trace);
}

// 0x80E770
int32 __cdecl CRadar::SetBlipVectorParam(int32 paramId, int32 blipHandle, const CVector* vec)
{
    const int32 actualIndex = ConvertUniqueBlipToActualBlip(blipHandle);
    if (actualIndex >= 0 && ms_RadarTrace[actualIndex] && paramId == 2)
        return SetTracePosition(actualIndex, vec);

    return actualIndex;
}

// 0x80EAF0
int32 __cdecl CRadar::GetBlipEntity(int32 actualIndex)
{
    sRadarTrace* trace = ms_RadarTrace[actualIndex];
    if (!trace)
        return 0;

    const int32 blipType = trace->m_bNotSimple
        ? trace->m_nBlipType
        : ms_RadarTrace[ms_iSimpleBlip]->m_nBlipType;

    void* pool = nullptr;
    switch (blipType)
    {
    case 1:
        pool = Core::StaticRef<void*>(0x1619240);
        break;
    case 2:
        pool = Core::StaticRef<void*>(0x18A82AC);
        break;
    case 3:
        pool = Core::StaticRef<void*>(0x1350CE0);
        break;
    default:
        return 0;
    }

    const int32 handle = trace->m_bNotSimple ? trace->m_nSprite : -1;
    return Core::Hook::CallMethod<int32>(0x00426700, pool, handle);
}

// 0x80F980
sRadarTrace* __cdecl CRadar::SetBlipNameFromGxt(int32 actualIndex, const char* textKey)
{
    sRadarTrace* trace = ms_RadarTrace[actualIndex];
    if (!trace->m_bNotSimple)
        return trace;

    const uint32 tlsIdx = Core::StaticRef<uint32>(0x17237B0);
    auto** tlsArray = reinterpret_cast<uint8***>(__readfsdword(0x2C));
    char* tlsBuf = reinterpret_cast<char*>(tlsArray[tlsIdx]) + 0x78;

    Core::Hook::Call<void>(0x007E6DF0, textKey, tlsBuf);
    Core::Hook::Call<void>(0x0080F920, actualIndex, tlsBuf);

    sRadarTrace* target = GetTraceOrSimple(actualIndex);
    target->m_nFlags |= 0x40u;
    return target;
}

// 0x810DC0
uint8 __cdecl CRadar::SetBlipParameter(int32 paramId, int32 blipHandle, int32 value)
{
    const int32 idx = ConvertUniqueBlipToActualBlip(blipHandle);
    if (idx < 0 || !ms_RadarTrace[idx])
        return static_cast<uint8>(idx);

    uint8 result = static_cast<uint8>(paramId - 1);
    switch (paramId)
    {
    case 1:
        return SetTraceCategory(idx, value);

    case 3:
    {
        SetTraceProperties(idx, ms_RadarBlipSprites[value]);
        if (value < ms_nEpisodeBlipStart || value > ms_nEpisodeBlipStart + 11)
            ClearTraceFlags(idx, 128);
        else
            SetTraceFlags(idx, 128);

        SetTraceDisplayMode(idx, (value == ms_nActiveLevel) ? 2 : 1);

        const uint32 tlsIdx = Core::StaticRef<uint32>(0x17237B0);
        auto** tlsArray = reinterpret_cast<uint8***>(__readfsdword(0x2C));
        char* scratch = reinterpret_cast<char*>(tlsArray[tlsIdx]) + 1232;
        std::sprintf(scratch, "BLIP_%d", value);
        SetBlipNameFromGxt(idx, scratch);

        const int32* info = GetTraceProperties(idx);
        if (info[1] > ms_nActiveLevel + 4)
        {
            result = IsTraceFlagSet(idx, 16) ? 1 : 0;
            if (!result)
                return SetTraceColour(idx, 0);
        }
        return result;
    }

    case 4:
        return RemoveBlip(idx, 0);

    case 5:
    {
        SetTraceColour(idx, static_cast<uint32>(value));
        if (IsTraceFlagSet(idx, 16))
        {
            const int32 f2 = IsTraceFlagSet(idx, 2) ? 1 : 0;
            const int32 c = GetTraceColour(idx);
            int32 colOut = 0;
            // 0x80E7B0 disassembly is truncated in dump
            Core::Hook::Call<void>(0x80E7B0, &colOut, c, f2, 0);
            SetGpsBlipColourIfMatches(idx, colOut);
        }
        const int32 t = GetTraceBlipType(idx);
        result = static_cast<uint8>(t);
        if (t == 2 && value == 3)
            result = static_cast<uint8>(reinterpret_cast<uintptr_t>(SetBlipNameFromGxt(idx, "BLIP_FRIEND")));
        return result;
    }

    case 6:
        return SetTraceAlpha(idx, static_cast<uint8>(value));

    case 7:
    {
        SetTraceColour(idx, 42);
        if (value)
        {
            SetTraceFlags(idx, 2);
            if (GetTraceBlipType(idx) == 2)
                SetBlipNameFromGxt(idx, "BLIP_FRIEND");
        }
        else
        {
            ClearTraceFlags(idx, 2);
            if (GetTraceBlipType(idx) == 2)
                SetBlipNameFromGxt(idx, "BLIP_ENEMY");
        }
        result = IsTraceFlagSet(idx, 16) ? 1 : 0;
        if (result)
        {
            const int32 f2 = IsTraceFlagSet(idx, 2) ? 1 : 0;
            const int32 c = GetTraceColour(idx);
            int32 colOut = 0;
            Core::Hook::Call<void>(0x80E7B0, &colOut, c, f2, 0);
            result = SetGpsBlipColourIfMatches(idx, colOut);
        }
        return result;
    }

    case 8:
    {
        if (value)
        {
            for (int32 i = 0; i < 1500; ++i)
            {
                if (i != ms_iSimpleBlip && ms_RadarTrace[i])
                    ClearTraceFlags(i, 16);
            }
            SetTraceFlags(idx, 16);
        }
        else
        {
            ClearTraceFlags(idx, 16);
        }

        if (IsTraceFlagSet(idx, 16))
        {
            const int32 f2 = IsTraceFlagSet(idx, 2) ? 1 : 0;
            const int32 c = GetTraceColour(idx);
            int32 colOut = 0;
            Core::Hook::Call<void>(0x80E7B0, &colOut, c, f2, 0);
            float posBuf[4]{};
            GetTracePosition(posBuf, idx);
            const int32 entityPtr = GetBlipEntity(idx);
            return StartGpsRoute(posBuf, entityPtr, idx, colOut);
        }

        ClearGpsBlipIfMatches(idx);
        const int32* info = GetTraceProperties(idx);
        if (info[1] > ms_nActiveLevel + 4)
            return SetTraceColour(idx, 0);
        return static_cast<uint8>(reinterpret_cast<uintptr_t>(info));
    }

    case 9:
        return value ? SetTraceFlags(idx, 2) : ClearTraceFlags(idx, 2);

    case 11:
        if (!value)
            ClearTraceFlags(idx, 4);
        else
            SetTraceFlags(idx, 4);
        return ClearTraceFlags(idx, 256);

    case 12:
        if (value)
        {
            SetTraceFlags(idx, 256);
            return ClearTraceFlags(idx, 4);
        }
        ClearTraceFlags(idx, 4);
        return ClearTraceFlags(idx, 256);

    case 13:
        return value ? SetTraceFlags(idx, 8) : ClearTraceFlags(idx, 8);

    case 14:
        return value ? SetTraceFlags(idx, 512) : ClearTraceFlags(idx, 512);

    case 15:
        return SetTraceDisplayMode(idx, value);

    case 19:
        return value ? SetTraceFlags(idx, 1024) : ClearTraceFlags(idx, 1024);

    default:
        return result;
    }
}

// 0xBB1DB0
int32 __cdecl CRadar::GetSimpleBlipHandle()
{
    return AssignBlipHandle(ms_iSimpleBlip);
}

// 0xBB1EF0
int32 __cdecl CRadar::GetBlipCategory(int32 blipHandle)
{
    const int32 actualIndex = ConvertUniqueBlipToActualBlip(blipHandle);
    if (actualIndex == -1)
        return 0;

    return GetTraceOrSimple(actualIndex)->m_nBlipCategory;
}

// 0xBB1F30
int32 __cdecl CRadar::GetBlipType(int32 blipHandle)
{
    const int32 actualIndex = ConvertUniqueBlipToActualBlip(blipHandle);
    if (actualIndex == -1)
        return 0;

    return GetTraceOrSimple(actualIndex)->m_nBlipType;
}

// 0xBB1F70
int32 __cdecl CRadar::GetBlipSprite(int32 blipHandle)
{
    const int32 actualIndex = ConvertUniqueBlipToActualBlip(blipHandle);
    if (actualIndex == -1)
        return -1;

    sRadarTrace* trace = ms_RadarTrace[actualIndex];
    if (!trace->m_bNotSimple)
        return -1;

    return trace->m_nSprite;
}

// 0xBB20C0
int32 __cdecl CRadar::SetBlipCoordinates(int32 blipHandle, float x, float y, float z)
{
    const int32 actualIndex = ConvertUniqueBlipToActualBlip(blipHandle);
    if (actualIndex < 0)
        return actualIndex;

    const int32 blipType = GetBlipType(blipHandle);
    if (blipType == 4 || blipType == 5 || blipType == 7)
    {
        CVector pos{ x, y, z };
        return SetBlipVectorParam(2, blipHandle, &pos);
    }
    return blipType;
}

// 0xBB2420
int32 __cdecl CRadar::SetBlipColour(int32 blipHandle, int32 colour)
{
    return SetBlipParameter(5, blipHandle, colour);
}

// 0xBB2440
int32 __cdecl CRadar::SetBlipDisplay(int32 blipHandle, int32 display)
{
    return SetBlipParameter(6, blipHandle, display);
}

// 0xBB2540
bool __cdecl CRadar::IsBlipFlag8Set(int32 blipHandle)
{
    const int32 actualIndex = ConvertUniqueBlipToActualBlip(blipHandle);
    if (actualIndex < 0)
        return false;

    return (GetTraceOrSimple(actualIndex)->m_nFlags & 8u) != 0;
}

// 0xBB2580
int32 __cdecl CRadar::SetBlipFlashes(int32 blipHandle, uint8 on)
{
    return SetBlipParameter(11, blipHandle, on);
}

// 0xBB25C0
int32 __cdecl CRadar::SetBlipShortRange(int32 blipHandle, uint8 on)
{
    return SetBlipParameter(12, blipHandle, on);
}

// 0xBB25E0
int32 __cdecl CRadar::SetBlipFriendly(int32 blipHandle, uint8 on)
{
    return SetBlipParameter(13, blipHandle, on);
}

// 0xBB2620
int32 __cdecl CRadar::SetBlipScale(int32 blipHandle, float scale)
{
    ConvertUniqueBlipToActualBlip(blipHandle);
    return SetBlipParameterFloat(0, blipHandle, scale);
}

// 0xBB2640
int32 __cdecl CRadar::SetBlipPriority(int32 blipHandle, int32 priority)
{
    return SetBlipParameter(1, blipHandle, priority);
}

// 0xBB2660
int32 __cdecl CRadar::SetBlipDisplayMode(int32 blipHandle, int32 mode)
{
    return SetBlipParameter(15, blipHandle, (mode == 3) ? 2 : mode);
}

// 0xBB2680
int32 __cdecl CRadar::SetBlipSprite(int32 blipHandle, int32 sprite)
{
    return SetBlipParameter(3, blipHandle, sprite);
}

// 0xBB2710
int32 __cdecl CRadar::SetBlipRoute(int32 blipHandle, uint8 on)
{
    return SetBlipParameter(7, blipHandle, on);
}

// 0xBB2750
int32 __cdecl CRadar::SetBlipMinimalClean(int32 blipHandle, int32 value)
{
    return SetBlipParameter(10, blipHandle, value);
}

// 0xBB2770
int32 __cdecl CRadar::DoesBlipExist(int32 blipHandle)
{
    return IsBlipIdInUse(blipHandle) ? 1 : 0;
}
