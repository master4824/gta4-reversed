#include "StdInc.h"
#include "Game/Wanted.h"
#include "Game/PlayerInfo.h"
#include "Core/Vector.h"
#include "Core/Hook.h"
#include "Core/LtcgThunk.h"
#include "Core/Log.h"

#include <cmath>

namespace detail
{
    template <typename T>
    inline T& FieldAt(void* base, uintptr_t offset)
    {
        return *reinterpret_cast<T*>(reinterpret_cast<uint8*>(base) + offset);
    }

    template <typename T>
    inline const T& FieldAt(const void* base, uintptr_t offset)
    {
        return *reinterpret_cast<const T*>(reinterpret_cast<const uint8*>(base) + offset);
    }

    template <typename Ret, typename... Args>
    inline Ret CallVtbl(void* obj, uintptr_t vtblOffset, Args... args)
    {
        auto* vtbl = *reinterpret_cast<uintptr_t**>(obj);
        auto fn = reinterpret_cast<Ret(__thiscall*)(void*, Args...)>(vtbl[vtblOffset / sizeof(uintptr_t)]);
        return fn(obj, args...);
    }

    inline int32& WantedCircleBlip()
    {
        return *CWanted::ms_pWantedCircleBlip;
    }

    inline float GetWantedCircleRadius(int32 level)
    {
        return (&Core::StaticRef<float>(0xF27A20))[level];
    }
}

// ============================================================================
// LTCG Thunks (__thiscall)
// ============================================================================
DEFINE_LTCG_FULL_THUNK(CWanted_Dtor,                              0, INT)
DEFINE_LTCG_FULL_THUNK(CWanted_SetPed,                            1, INT)
DEFINE_LTCG_FULL_THUNK(CWanted_IsTimeSinceLastSeenOver1s,         0, BOOL)
DEFINE_LTCG_FULL_THUNK(CWanted_ResetSearchTimers,                 0, INT)
DEFINE_LTCG_FULL_THUNK(CWanted_GetNumHelisRequired,               1, INT)
DEFINE_LTCG_FULL_THUNK(CWanted_ClearCrimes,                       0, VOID)
DEFINE_LTCG_FULL_THUNK(CWanted_TriggerPassengerPoliceSpottedSpeech, 0, VOID)
DEFINE_LTCG_FULL_THUNK(CWanted_GetWantedLevel,                    0, INT)
DEFINE_LTCG_FULL_THUNK(CWanted_SetWantedLevelRaw,                 1, VOID)
DEFINE_LTCG_FULL_THUNK(CWanted_Ctor,                              0, INT)
DEFINE_LTCG_FULL_THUNK(CWanted_Initialise,                        0, BOOL)
DEFINE_LTCG_FULL_THUNK(CWanted_Clear,                             0, BOOL)
DEFINE_LTCG_FULL_THUNK(CWanted_MarkVehicleSpotted,                1, VOID)
DEFINE_LTCG_FULL_THUNK(CWanted_ReportPendingCrime,                0, VOID)
DEFINE_LTCG_FULL_THUNK(CWanted_AddCrimeToQ,                       5, BOOL)
DEFINE_LTCG_FULL_THUNK(CWanted_UpdateCopBehavior,                 0, VOID)
DEFINE_LTCG_FULL_THUNK(CWanted_UpdateWantedCircleBlip,            0, BOOL)
DEFINE_LTCG_FULL_THUNK(CWanted_RegisterCrime,                     4, BOOL)
DEFINE_LTCG_FULL_THUNK(CWanted_ReportPlayerLocation,              3, BOOL)
DEFINE_LTCG_FULL_THUNK(CWanted_UpdateWantedLevel,                 3, VOID)
DEFINE_LTCG_FULL_THUNK(CWanted_SetWantedLevelWithDelay,           4, VOID)
DEFINE_LTCG_FULL_THUNK(CWanted_SetWantedLevel,                    1, VOID)
DEFINE_LTCG_FULL_THUNK(CWanted_SetWantedLevelNoDrop,              4, VOID)
DEFINE_LTCG_FULL_THUNK(CWanted_FlushPendingWantedLevel,           1, VOID)
DEFINE_LTCG_FULL_THUNK(CWanted_ReportCrimeNow,                    4, VOID)
DEFINE_LTCG_FULL_THUNK(CWanted_RegisterCrimeImmediately,          4, VOID)
DEFINE_LTCG_FULL_THUNK(CWanted_ReportCrimes,                      0, VOID)
DEFINE_LTCG_FULL_THUNK(CWanted_Update,                            2, BOOL)

// ============================================================================
// Register-preserving __cdecl wrappers for LTCG callers
// ============================================================================
static int32 __cdecl CWanted_SetMaximumWantedLevel_Bridge(int32 level)
{
    return CWanted::SetMaximumWantedLevel(level);
}

static __declspec(naked) void CWanted_SetMaximumWantedLevel_Thunk()
{
    __asm
    {
        push ecx
        push edx
        push dword ptr [esp + 12]
        call CWanted_SetMaximumWantedLevel_Bridge
        add  esp, 4
        pop  edx
        pop  ecx
        ret
    }
}

static CPed* __cdecl CWanted_GetHighestWantedPed_Bridge()
{
    return CWanted::GetHighestWantedPed();
}

static __declspec(naked) void CWanted_GetHighestWantedPed_Thunk()
{
    __asm
    {
        push ecx
        push edx
        call CWanted_GetHighestWantedPed_Bridge
        pop  edx
        pop  ecx
        ret
    }
}

void CWanted::InjectHooks()
{
    // Resolve IDA-renamed global `index` directly from unpatched `mov eax, ds:[index]` (0xA1 <imm32>) at 0x9210F3
    ms_pWantedCircleBlip = Core::StaticRef<int32*>(0x9210F4);

    INSTALL_LTCG_HOOK(0x920CA0, CWanted_Dtor,                                &CWanted::Dtor,                                "CWanted::Dtor");
    INSTALL_LTCG_HOOK(0x920CD0, CWanted_SetPed,                              &CWanted::SetPed,                              "CWanted::SetPed");
    INSTALL_LTCG_HOOK(0x920CE0, CWanted_IsTimeSinceLastSeenOver1s,           &CWanted::IsTimeSinceLastSeenOver1s,           "CWanted::IsTimeSinceLastSeenOver1s");
    INSTALL_LTCG_HOOK(0x920CF0, CWanted_ResetSearchTimers,                   &CWanted::ResetSearchTimers,                   "CWanted::ResetSearchTimers");
    Core::Hook::Install(0x920D00, &CWanted_SetMaximumWantedLevel_Thunk);
    INSTALL_LTCG_HOOK(0x920DC0, CWanted_GetNumHelisRequired,                 &CWanted::GetNumHelisRequired,                 "CWanted::GetNumHelisRequired");
    Core::Hook::Install(0x920E00, &CWanted::CountCopsInArea);
    INSTALL_LTCG_HOOK(0x920F20, CWanted_ClearCrimes,                         &CWanted::ClearCrimes,                         "CWanted::ClearCrimes");
    INSTALL_LTCG_HOOK(0x920F40, CWanted_TriggerPassengerPoliceSpottedSpeech, &CWanted::TriggerPassengerPoliceSpottedSpeech, "CWanted::TriggerPassengerPoliceSpottedSpeech");
    INSTALL_LTCG_HOOK(0x920FF0, CWanted_GetWantedLevel,                      &CWanted::GetWantedLevel,                      "CWanted::GetWantedLevel");
    INSTALL_LTCG_HOOK(0x921000, CWanted_SetWantedLevelRaw,                   &CWanted::SetWantedLevelRaw,                   "CWanted::SetWantedLevelRaw");
    INSTALL_LTCG_HOOK(0x921010, CWanted_Ctor,                                &CWanted::Ctor,                                "CWanted::Ctor");
    INSTALL_LTCG_HOOK(0x921050, CWanted_Initialise,                          &CWanted::Initialise,                          "CWanted::Initialise");
    INSTALL_LTCG_HOOK(0x921130, CWanted_Clear,                               &CWanted::Clear,                               "CWanted::Clear");
    INSTALL_LTCG_HOOK(0x921170, CWanted_MarkVehicleSpotted,                  &CWanted::MarkVehicleSpotted,                  "CWanted::MarkVehicleSpotted");
    Core::Hook::Install(0x9211C0, &CWanted::UpdateHighestWantedPlayer);
    INSTALL_LTCG_HOOK(0x921320, CWanted_ReportPendingCrime,                  &CWanted::ReportPendingCrime,                  "CWanted::ReportPendingCrime");
    INSTALL_LTCG_HOOK(0x921350, CWanted_AddCrimeToQ,                         &CWanted::AddCrimeToQ,                         "CWanted::AddCrimeToQ");
    INSTALL_LTCG_HOOK(0x921460, CWanted_UpdateCopBehavior,                   &CWanted::UpdateCopBehavior,                   "CWanted::UpdateCopBehavior");
    Core::Hook::Install(0x9217D0, &CWanted_GetHighestWantedPed_Thunk);
    Core::Hook::Install(0x9217F0, &CWanted::GetLocalPlayerWantedLevelAndPos);
    INSTALL_LTCG_HOOK(0x921860, CWanted_UpdateWantedCircleBlip,              &CWanted::UpdateWantedCircleBlip,              "CWanted::UpdateWantedCircleBlip");
    INSTALL_LTCG_HOOK(0x921A30, CWanted_RegisterCrime,                       &CWanted::RegisterCrime,                       "CWanted::RegisterCrime");
    INSTALL_LTCG_HOOK(0x921A50, CWanted_ReportPlayerLocation,                &CWanted::ReportPlayerLocation,                "CWanted::ReportPlayerLocation");
    INSTALL_LTCG_HOOK(0x921B50, CWanted_UpdateWantedLevel,                   &CWanted::UpdateWantedLevel,                   "CWanted::UpdateWantedLevel");
    INSTALL_LTCG_HOOK(0x921E00, CWanted_SetWantedLevelWithDelay,             &CWanted::SetWantedLevelWithDelay,             "CWanted::SetWantedLevelWithDelay");
    INSTALL_LTCG_HOOK(0x921FC0, CWanted_SetWantedLevel,                      &CWanted::SetWantedLevel,                      "CWanted::SetWantedLevel");
    INSTALL_LTCG_HOOK(0x922020, CWanted_SetWantedLevelNoDrop,                &CWanted::SetWantedLevelNoDrop,                "CWanted::SetWantedLevelNoDrop");
    INSTALL_LTCG_HOOK(0x922060, CWanted_FlushPendingWantedLevel,             &CWanted::FlushPendingWantedLevel,             "CWanted::FlushPendingWantedLevel");
    INSTALL_LTCG_HOOK(0x922080, CWanted_ReportCrimeNow,                      &CWanted::ReportCrimeNow,                      "CWanted::ReportCrimeNow");
    INSTALL_LTCG_HOOK(0x9227A0, CWanted_RegisterCrimeImmediately,            &CWanted::RegisterCrimeImmediately,            "CWanted::RegisterCrimeImmediately");
    INSTALL_LTCG_HOOK(0x9227E0, CWanted_ReportCrimes,                        &CWanted::ReportCrimes,                        "CWanted::ReportCrimes");
    INSTALL_LTCG_HOOK(0x922850, CWanted_Update,                              &CWanted::Update,                              "CWanted::Update");

    Core::Log::Info("CWanted hooks installed (33 functions)");
}

// 0x920CA0
int32 __thiscall CWanted::Dtor()
{
    m_pPed = nullptr;
    Core::Hook::CallMethod<void>(0x4475F0, &m_nChaosEncrypted);
    return Core::Hook::CallMethod<int32>(0x4475F0, &m_nWantedLevelEncrypted);
}

// 0x920CD0
CPed* __thiscall CWanted::SetPed(CPed* ped)
{
    m_pPed = ped;
    return ped;
}

// 0x920CE0
bool __thiscall CWanted::IsTimeSinceLastSeenOver1s() const
{
    return m_nLastTimeSeen > 0x3E8u;
}

// 0x920CF0
int32 __thiscall CWanted::ResetSearchTimers()
{
    m_nFlags2 &= ~2u;
    m_nWantedUnk18 = 0;
    m_nWantedUnk04 = 0;
    m_nWantedUnk6C = 0;
    return 0;
}

// 0x920D00
int32 __cdecl CWanted::SetMaximumWantedLevel(int32 level)
{
    switch (level)
    {
    case 0:
        ms_nMaximumWantedLevel = 0;
        ms_nMaximumChaos = 0;
        return 0;
    case 1:
        ms_nMaximumWantedLevel = 1;
        ms_nMaximumChaos = 115;
        break;
    case 2:
        ms_nMaximumWantedLevel = 2;
        ms_nMaximumChaos = 365;
        break;
    case 3:
        ms_nMaximumWantedLevel = 3;
        ms_nMaximumChaos = 875;
        break;
    case 4:
        ms_nMaximumWantedLevel = 4;
        ms_nMaximumChaos = 1800;
        break;
    case 5:
        ms_nMaximumWantedLevel = 5;
        ms_nMaximumChaos = 3500;
        break;
    case 6:
        ms_nMaximumWantedLevel = 6;
        ms_nMaximumChaos = 6900;
        break;
    default:
        break;
    }
    return level;
}

// 0x920DC0
int32 __thiscall CWanted::GetNumHelisRequired(int32 wantedLevel)
{
    if ((m_nFlags & 7u) != 0)
        return 0;
    if (Core::Hook::Call<bool>(0x462F90))
        return wantedLevel >= 4 ? 1 : 0;
    if (wantedLevel >= 5)
        return 2;
    return wantedLevel >= 3 ? 1 : 0;
}

// 0x920E00
int32 __cdecl CWanted::CountCopsInArea(const CVector* pos, float radius)
{
    alignas(16) uint8 iter[48]{};
    Core::Hook::CallMethod<void>(0x9E9090, iter, 67, 0, pos, radius);

    int32 count = 0;
    for (void* ent = Core::Hook::CallMethod<void*>(0x9E9340, iter);
         ent != nullptr;
         ent = Core::Hook::CallMethod<void*>(0x9E9340, iter))
    {
        const uint32 entityType = detail::FieldAt<uint32>(ent, 0x28) & 0x3C0u;
        if (entityType == 0x80u)
        {
            if ((detail::FieldAt<uint8>(ent, 0xF6F) & 0x20u) == 0)
                continue;
            if (detail::CallVtbl<bool>(ent, 0x144))
                ++count;
        }
        else
        {
            void* info = detail::CallVtbl<void*>(ent, 0xD0);
            if (detail::FieldAt<int32>(info, 0x12C) == 2)
            {
                if (entityType != 0xC0u)
                {
                    ++count;
                    continue;
                }

                const bool bBlocked = detail::FieldAt<uint8>(ent, 0x210) != 0 &&
                    (detail::FieldAt<int32>(ent, 0xA84) == 1 || detail::FieldAt<int32>(ent, 0xA84) == 2);
                if (!bBlocked && detail::FieldAt<uint32>(ent, 0x224) != 0)
                {
                    ++count;
                    continue;
                }
            }

            if (Core::Hook::Call<bool>(0x462F90) &&
                entityType == 0xC0u &&
                detail::CallVtbl<bool>(ent, 0x128) &&
                detail::FieldAt<uint8>(ent, 0x211) == 0 &&
                detail::FieldAt<uint8>(ent, 0xEA7) != 0)
            {
                ++count;
            }
        }
    }

    Core::Hook::CallMethod<void>(0xC28820, iter);
    return count;
}

// 0x920F20
void __thiscall CWanted::ClearCrimes()
{
    for (int32 i = 0; i < 16; ++i)
    {
        m_crimeEntries[i].m_nCrimeType = 0;
        m_crimeEntries[i].m_nCrimeId = 0;
    }
}

// 0x920F40
void __thiscall CWanted::TriggerPassengerPoliceSpottedSpeech()
{
    if (!detail::CallVtbl<bool>(m_pPed, 0x128))
        return;

    if ((detail::FieldAt<uint8>(m_pPed, 0x26C) & 4u) == 0)
        return;

    void* vehicle = detail::FieldAt<void*>(m_pPed, 0xB40);
    if (!vehicle)
        return;

    const uint32 gameTime = Core::StaticRef<uint32>(0x11DDE74);
    for (int32 seat = 0; seat <= 3; ++seat)
    {
        CPed* passenger = Core::Hook::CallMethod<CPed*>(0x9C6D20, vehicle, seat);
        if (passenger && passenger != m_pPed)
        {
            if (detail::FieldAt<uint32>(passenger, 0x644) + 10000u <= gameTime)
            {
                void* speechEntity = reinterpret_cast<uint8*>(passenger) + 0x580;
                if (Core::Hook::CallMethod<bool>(0xA5AA70, speechEntity, "CAR_SPOT_POLICE", 0, 0, 0, -1, 0, 0, 1.0f, 0, 0))
                    break;
            }
        }
    }
}

// 0x920FF0
int32 __thiscall CWanted::GetWantedLevel()
{
    return Core::Hook::CallMethod<int32>(0x447370, &m_nWantedLevelEncrypted);
}

// 0x921000
void __thiscall CWanted::SetWantedLevelRaw(int32 level)
{
    Core::Hook::CallMethod<void>(0x447350, &m_nWantedLevelEncrypted, level);
}

// 0x921010
CWanted* __thiscall CWanted::Ctor()
{
    Core::Hook::CallMethod<void>(0x447290, &m_nWantedLevelEncrypted);
    Core::Hook::CallMethod<void>(0x447290, &m_nChaosEncrypted);
    m_nFlags2 &= ~1u;
    m_pPed = nullptr;
    m_nWantedUnk48 = 0;
    m_nWantedUnk44 = 0;
    m_nWantedUnk40 = 0;
    return this;
}

// 0x921050
bool __thiscall CWanted::Initialise()
{
    Core::Hook::CallMethod<void>(0x447350, &m_nChaosEncrypted, 0);
    m_nFlags2 &= ~2u;
    m_fMultiplier = 1.0f;
    m_nWantedUnk00 = 0;
    m_nWantedUnk04 = 0;
    m_nLastWantedLevelChangeTime = 0;
    m_nWantedUnk10 = -1;
    m_nWantedUnk0C = 0;
    m_nWantedUnk18 = 0;
    m_nMaxCops = 0;
    m_nMaxCopCars = 0;
    m_nMaxCopHelis = 0;
    m_nFlags = 0;
    m_bTrackingWanted2Plus = 0;
    m_nWantedUnk38C = 0;
    m_vecSearchCentre[0] = 0.0f;
    m_vecSearchCentre[1] = 0.0f;
    m_vecSearchCentre[2] = 0.0f;
    m_vecSearchCentre[3] = 0.0f;
    m_nLastTimeSeen = 0;
    m_nWantedUnk54 = 0;
    m_nWantedUnk14 = 0;
    m_fTimeAtWanted2Plus = 0.0f;
    m_fTimeAtWanted6 = 0.0f;
    m_bTrackingWanted6 = 0;
    SetWantedLevelRaw(0);
    m_nWantedUnk6C = 0;
    ClearCrimes();

    int32& blipIdx = detail::WantedCircleBlip();
    bool result = Core::Hook::Call<bool>(0x80E600, blipIdx);
    if (result)
        result = Core::Hook::Call<bool>(0x80E620, blipIdx, 1u);
    blipIdx = -1;
    return result;
}

// 0x921130
bool __thiscall CWanted::Clear()
{
    int32& blipIdx = detail::WantedCircleBlip();
    if (Core::Hook::Call<bool>(0x80E600, blipIdx))
        Core::Hook::Call<bool>(0x80E620, blipIdx, 1u);
    blipIdx = -1;
    return Initialise();
}

// 0x921170
void __thiscall CWanted::MarkVehicleSpotted(void* vehicle)
{
    const int32 wantedLevel = GetWantedLevel();
    if (wantedLevel == 0)
        return;

    if (m_nLastTimeSeen < 2000u)
        detail::FieldAt<uint8>(vehicle, 0xF6C) |= 0x20u;

    if ((detail::FieldAt<uint8>(vehicle, 0xF6C) & 0x20u) != 0 && wantedLevel > 2)
    {
        if (!Core::Hook::Call<bool>(0x803E00))
            Core::Hook::CallMethod<void>(0xA46890, reinterpret_cast<void*>(Core::Rebase(0x165D340)), vehicle);
    }
}

// 0x9211C0
void __cdecl CWanted::UpdateHighestWantedPlayer()
{
    if (ms_pHighestWantedPed)
        Core::Hook::CallMethod<void>(0x9E6580, ms_pHighestWantedPed, &ms_pHighestWantedPed);

    CWanted* localWanted = Core::Hook::Call<CWanted*>(0x817FD0);
    ms_nHighestWantedLevel = localWanted->GetWantedLevel();
    ms_pHighestWantedPed = Core::Hook::Call<CPed*>(0x8788D0, 0);

    CPed* localPed = Core::Hook::Call<CPed*>(0x8788D0, 0);
    uint8* localMatrix = detail::FieldAt<uint8*>(localPed, 0x20);
    const float localX = detail::FieldAt<float>(localMatrix, 0x30);
    const float localY = detail::FieldAt<float>(localMatrix, 0x34);
    const float localZ = detail::FieldAt<float>(localMatrix, 0x38);

    void* pedPool = Core::StaticRef<void*>(0x18A82AC);
    uint8* elements = detail::FieldAt<uint8*>(pedPool, 0x00);
    int8* flags = detail::FieldAt<int8*>(pedPool, 0x04);
    int32 idx = detail::FieldAt<int32>(pedPool, 0x08);
    const int32 elemSize = detail::FieldAt<int32>(pedPool, 0x0C);

    while (idx > 0)
    {
        --idx;
        if (flags[idx] < 0)
            continue;

        uint8* ped = elements + idx * elemSize;
        if (!ped)
            continue;

        if (detail::FieldAt<uint8>(ped, 0x219) == 0 || detail::FieldAt<uint8>(ped, 0x211) != 0)
            continue;

        uint8* mat = detail::FieldAt<uint8*>(ped, 0x20);
        const float dx = detail::FieldAt<float>(mat, 0x30) - localX;
        const float dy = detail::FieldAt<float>(mat, 0x34) - localY;
        const float dz = detail::FieldAt<float>(mat, 0x38) - localZ;
        if ((dz * dz + dy * dy + dx * dx) < 1600.0f)
        {
            uint8* playerInfo = detail::FieldAt<uint8*>(ped, 0x228);
            CWanted* pedWanted = playerInfo ? reinterpret_cast<CWanted*>(playerInfo + 0x60) : nullptr;
            const int32 level = pedWanted->GetWantedLevel();
            if (level > ms_nHighestWantedLevel)
            {
                ms_nHighestWantedLevel = level;
                ms_pHighestWantedPed = reinterpret_cast<CPed*>(ped);
            }
        }
    }

    Core::Hook::CallMethod<void>(0x9E6550, ms_pHighestWantedPed, &ms_pHighestWantedPed);
}

// 0x921320
void __thiscall CWanted::ReportPendingCrime()
{
    if (GetWantedLevel() == 0 && m_nWantedUnk6C == 0)
    {
        m_nWantedUnk6C = 1;
        m_nWantedUnk04 = 115;
        m_nWantedUnk18 = Core::StaticRef<uint32>(0x11DDE74);
    }
}

// 0x921350
bool __thiscall CWanted::AddCrimeToQ(int32 crimeType, int32 crimeId, const float* pos4, uint8 bAlreadyReported, uint8 bPoliceDontReallyCare)
{
    for (int32 i = 0; i < 16; ++i)
    {
        if (m_crimeEntries[i].m_nCrimeType == crimeType && m_crimeEntries[i].m_nCrimeId == crimeId)
        {
            if (m_crimeEntries[i].m_bAlreadyReported != 0)
                return true;

            if (bAlreadyReported != 0)
                m_crimeEntries[i].m_bAlreadyReported = bAlreadyReported;
            return false;
        }
    }

    int32 freeSlot = 0;
    for (; freeSlot < 16; ++freeSlot)
    {
        if (m_crimeEntries[freeSlot].m_nCrimeType == 0)
            break;
    }

    if (freeSlot < 16)
    {
        CCrimeBeingQd& entry = m_crimeEntries[freeSlot];
        entry.m_nCrimeType = crimeType;
        entry.m_nCrimeId = crimeId;
        entry.m_vecCoors[0] = pos4[0];
        entry.m_vecCoors[1] = pos4[1];
        entry.m_vecCoors[2] = pos4[2];
        entry.m_vecCoors[3] = pos4[3];
        entry.m_nTimeOfQing = Core::StaticRef<uint32>(0x11DDE74);
        entry.m_bAlreadyReported = bAlreadyReported;
        entry.m_bPoliceDontReallyCare = bPoliceDontReallyCare;
    }

    return false;
}

// 0x921460
void __thiscall CWanted::UpdateCopBehavior()
{
    void* pedPool = Core::StaticRef<void*>(0x18A82AC);
    uint8* elements = detail::FieldAt<uint8*>(pedPool, 0x00);
    int8* flags = detail::FieldAt<int8*>(pedPool, 0x04);
    const int32 poolSize = detail::FieldAt<int32>(pedPool, 0x08);
    const int32 elemSize = detail::FieldAt<int32>(pedPool, 0x0C);

    int32 copsOnFoot = 0;
    for (int32 i = poolSize; i > 0; )
    {
        --i;
        if (flags[i] < 0)
            continue;

        uint8* ped = elements + i * elemSize;
        if (!ped)
            continue;

        if (detail::FieldAt<uint8>(ped, 0xA70) != 2 &&
            detail::FieldAt<int32>(detail::FieldAt<void*>(ped, 0x21C), 0x12C) == 2 &&
            ((detail::FieldAt<uint8>(ped, 0x26C) & 4u) == 0 || detail::FieldAt<void*>(ped, 0xB40) == nullptr) &&
            detail::FieldAt<uint8>(ped, 0x211) == 0)
        {
            ++copsOnFoot;
        }
    }

    for (int32 i = poolSize; i > 0; )
    {
        --i;
        if (flags[i] < 0)
            continue;

        uint8* ped = elements + i * elemSize;
        if (!ped)
            continue;

        if (detail::FieldAt<uint8>(ped, 0xA70) == 2 ||
            detail::FieldAt<int32>(detail::FieldAt<void*>(ped, 0x21C), 0x12C) != 2)
        {
            continue;
        }

        const int32 wantedLevel = GetWantedLevel();
        bool bInSpecialVehicle = false;
        bool bSpecialPassenger = false;

        if ((detail::FieldAt<uint8>(ped, 0x26C) & 4u) != 0)
        {
            void* veh = detail::FieldAt<void*>(ped, 0xB40);
            if (veh)
            {
                const int16 modelIdx = detail::FieldAt<int16>(veh, 0x2E);
                void* modelInfo = (&Core::StaticRef<void*>(0x15F73B0))[modelIdx];
                if (detail::FieldAt<int32>(modelInfo, 0xC4) == 0x59)
                {
                    bInSpecialVehicle = true;
                    if (!Core::Hook::CallMethod<bool>(0x9C5D60, veh, ped))
                        bSpecialPassenger = true;
                }
            }
        }

        bool bHeliPassenger = false;
        if ((detail::FieldAt<uint8>(ped, 0x26C) & 4u) != 0)
        {
            void* veh = detail::FieldAt<void*>(ped, 0xB40);
            if (veh && detail::FieldAt<int32>(veh, 0x1354) == 2 && !Core::Hook::CallMethod<bool>(0x9C5D60, veh, ped))
                bHeliPassenger = true;
        }

        const int32 lethalThreshold = (Core::StaticRef<int32>(0x10F8044) != 2) ? 5 : 4;
        const bool bHighWanted = GetWantedLevel() >= lethalThreshold;

        if (bSpecialPassenger || bHeliPassenger || bHighWanted)
            detail::FieldAt<uint32>(ped, 0x26C) |= 0x4000000u;
        else
            detail::FieldAt<uint32>(ped, 0x26C) &= ~0x4000000u;

        void* intel = detail::FieldAt<void*>(ped, 0x224);
        if (wantedLevel < 1)
        {
            Core::Hook::CallMethod<void>(0x8AAD60, ped, 4, 0);
            Core::Hook::CallMethod<void>(0x9C41F0, intel, 14);
            Core::Hook::CallMethod<void>(0x9C22E0, intel, 14u);
            if (Core::Hook::Call<bool>(0x462F90))
            {
                intel = detail::FieldAt<void*>(ped, 0x224);
                Core::Hook::CallMethod<void>(0x9C41F0, intel, 17);
                Core::Hook::CallMethod<void>(0x9C22E0, detail::FieldAt<void*>(ped, 0x224), 17u);
            }
        }
        else
        {
            Core::Hook::CallMethod<void>(0x8AAD00, ped, 4, 0);
            if (wantedLevel == 1)
            {
                Core::Hook::CallMethod<void>(0x9C41F0, intel, 15);
                Core::Hook::CallMethod<void>(0x9C22E0, detail::FieldAt<void*>(ped, 0x224), 15u);
            }
            else if (wantedLevel == 2)
            {
                Core::Hook::CallMethod<void>(0x9C41F0, intel, 16);
                Core::Hook::CallMethod<void>(0x9C22E0, detail::FieldAt<void*>(ped, 0x224), 16u);
            }
            else
            {
                Core::Hook::CallMethod<void>(0x9C41F0, intel, 17);
                Core::Hook::CallMethod<void>(0x9C22E0, detail::FieldAt<void*>(ped, 0x224), 17u);
            }
        }

        if (bInSpecialVehicle)
        {
            const bool bHardMode = Core::StaticRef<int32>(0x10F8044) == 2;
            if (wantedLevel > 3)
            {
                if (wantedLevel == 4)
                {
                    detail::FieldAt<uint8>(ped, 0x389) = 40;
                    detail::FieldAt<uint8>(ped, 0x388) = bHardMode ? 60 : 40;
                }
                else
                {
                    detail::FieldAt<uint8>(ped, 0x389) = 60;
                    detail::FieldAt<uint8>(ped, 0x388) = bHardMode ? 80 : 60;
                }
            }
            else
            {
                detail::FieldAt<uint8>(ped, 0x389) = 20;
                detail::FieldAt<uint8>(ped, 0x388) = bHardMode ? 40 : 20;
            }
            Core::Hook::CallMethod<void>(0x9C2310, detail::FieldAt<void*>(ped, 0x224), 150.0f);
            Core::Hook::CallMethod<void>(0x9C22F0, detail::FieldAt<void*>(ped, 0x224), 150.0f);
        }
        else if ((detail::FieldAt<uint8>(ped, 0x26C) & 4u) != 0 &&
                 detail::FieldAt<void*>(ped, 0xB40) != nullptr &&
                 detail::FieldAt<int32>(detail::FieldAt<void*>(ped, 0xB40), 0x1354) == 0)
        {
            const bool bSinglePlayer = !Core::Hook::Call<bool>(0x462F90);
            detail::FieldAt<uint32>(ped, 0x26C) |= 0x8000000u;
            if (bSinglePlayer && wantedLevel >= 1)
            {
                void* veh = detail::FieldAt<void*>(ped, 0xB40);
                uint8* vehMatrix = detail::FieldAt<uint8*>(veh, 0x20);
                if (Core::Hook::Call<bool>(0xC0A190, vehMatrix + 0x30))
                {
                    CPed* playerPed = Core::Hook::Call<CPed*>(0x817F40);
                    if (playerPed &&
                        (detail::FieldAt<uint32>(playerPed, 0x28) & 0x8000000u) != 0 &&
                        copsOnFoot > 10)
                    {
                        detail::FieldAt<uint32>(ped, 0x26C) &= ~0x8000000u;
                    }
                }
                else
                {
                    detail::FieldAt<uint32>(ped, 0x26C) &= ~0x8000000u;
                }
            }
        }
        else
        {
            detail::FieldAt<uint8>(ped, 0x388) = (&Core::StaticRef<uint8>(0xD72530))[4 * wantedLevel];
        }
    }
}

// 0x9217D0
CPed* __cdecl CWanted::GetHighestWantedPed()
{
    if (!ms_pHighestWantedPed)
        UpdateHighestWantedPlayer();
    return ms_pHighestWantedPed;
}

// 0x9217F0
int32 __cdecl CWanted::GetLocalPlayerWantedLevelAndPos(float* outPos4)
{
    CPed* playerPed = Core::Hook::Call<CPed*>(0x8788D0, 0);
    if (!playerPed)
        return 0;

    uint8* playerInfo = detail::FieldAt<uint8*>(playerPed, 0x228);
    CWanted* wanted = playerInfo ? reinterpret_cast<CWanted*>(playerInfo + 0x60) : nullptr;
    const int32 level = wanted->GetWantedLevel();

    if (outPos4)
    {
        outPos4[0] = wanted->m_vecSearchCentre[0];
        outPos4[1] = wanted->m_vecSearchCentre[1];
        outPos4[2] = wanted->m_vecSearchCentre[2];
        outPos4[3] = wanted->m_vecSearchCentre[3];
    }

    return level;
}

// 0x921860
bool __thiscall CWanted::UpdateWantedCircleBlip()
{
    if (!Core::Hook::Call<CWanted*>(0x817FD0))
        return false;

    const int32 wantedLevel = Core::Hook::Call<CWanted*>(0x817FD0)->GetWantedLevel();
    const int32 fakeWantedLevel = Core::StaticRef<int32>(0x118F0DC);
    if (wantedLevel <= 0 && fakeWantedLevel <= 0)
        return false;

    float radius = 0.0f;
    alignas(16) float tmpPos[4]{};
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    if (wantedLevel > 0)
    {
        const int32 lv = GetLocalPlayerWantedLevelAndPos(tmpPos);
        radius = detail::GetWantedCircleRadius(lv);
        x = tmpPos[0];
        y = tmpPos[1];
        z = tmpPos[2];
    }
    else if (fakeWantedLevel > 0)
    {
        const float* p = Core::Hook::Call<const float*>(0x818100, tmpPos);
        radius = detail::GetWantedCircleRadius(fakeWantedLevel);
        x = p[0];
        y = p[1];
        z = p[2];

        if (Core::StaticRef<uint8>(0x118F0E2) != 0)
        {
            x = Core::StaticRef<float>(0x118BAE8);
            y = Core::StaticRef<float>(0x118D818);
            z = 0.0f;
            radius = Core::StaticRef<float>(0x118D81C);
        }
    }

    CVector vec{};
    vec.x = x;
    vec.y = y;
    vec.z = z;

    int32& blipIdx = detail::WantedCircleBlip();
    if (Core::Hook::Call<bool>(0x80E600, blipIdx))
        Core::Hook::Call<void>(0x80E770, 2, blipIdx, &vec);
    else
        blipIdx = Core::Hook::Call<int32>(0x812750, 1, 7, m_vecSearchCentre, 2, "Wanted circle");

    Core::Hook::Call<void>(0x80E720, 0, blipIdx, radius);

    if ((Core::StaticRef<uint32>(0x153FA68) & 1u) == 0)
    {
        Core::StaticRef<uint32>(0x153FA68) |= 1u;
        Core::StaticRef<uint32>(0x153FA64) = Core::StaticRef<uint32>(0x11DDE74);
    }

    uint32 flashPeriod = 500u; // 0x1F4 (recovered from 0x9219C3)
    if (IsTimeSinceLastSeenOver1s())
        flashPeriod = 250u;    // 0xFA

    const uint32 now = Core::StaticRef<uint32>(0x11DDE84);
    uint8 flashState;
    if (now - Core::StaticRef<uint32>(0x153FA64) > flashPeriod)
    {
        Core::StaticRef<uint32>(0x153FA64) = now;
        flashState = (Core::StaticRef<uint8>(0x153FA60) == 0) ? 1u : 0u;
        Core::StaticRef<uint8>(0x153FA60) = flashState;
    }
    else
    {
        flashState = Core::StaticRef<uint8>(0x153FA60);
    }

    return Core::Hook::Call<bool>(0x810DC0, 5, blipIdx, 53 - (flashState != 0 ? 1 : 0));
}

// 0x921A30
bool __thiscall CWanted::RegisterCrime(int32 crimeType, const float* pos4, int32 crimeId, uint8 bPoliceDontReallyCare)
{
    return AddCrimeToQ(crimeType, crimeId, pos4, 0, bPoliceDontReallyCare);
}

// 0x921A50
bool __thiscall CWanted::ReportPlayerLocation(const float* pos4, int32 prevWantedLevel, int32 bMarkVehicle)
{
    const int32 wantedLevel = GetWantedLevel();
    if (wantedLevel == 0)
        return false;

    if (wantedLevel >= 1)
    {
        int32 bFar = 0;
        if (prevWantedLevel >= 1)
        {
            const float dx = pos4[0] - m_vecSearchCentre[0];
            const float dy = pos4[1] - m_vecSearchCentre[1];
            if (std::sqrt(dx * dx + dy * dy) > 60.0f)
                bFar = 1;
        }
        Core::Hook::CallMethod<void>(0xA45C30, reinterpret_cast<void*>(Core::Rebase(0x165D340)), pos4, prevWantedLevel, bMarkVehicle, bFar, 0);
    }

    if (m_nLastTimeSeen > 2000u)
        TriggerPassengerPoliceSpottedSpeech();

    m_vecSearchCentre[0] = pos4[0];
    m_vecSearchCentre[1] = pos4[1];
    m_vecSearchCentre[2] = pos4[2];
    m_vecSearchCentre[3] = pos4[3];

    detail::FieldAt<float>(this, 0x40) = m_vecSearchCentre[0];
    detail::FieldAt<float>(this, 0x44) = m_vecSearchCentre[1];
    detail::FieldAt<float>(this, 0x48) = m_vecSearchCentre[2];
    detail::FieldAt<float>(this, 0x4C) = m_vecSearchCentre[3];

    m_nLastTimeSeen = 0;
    const bool result = UpdateWantedCircleBlip();

    if (static_cast<uint8>(bMarkVehicle) != 0)
    {
        if ((detail::FieldAt<uint8>(m_pPed, 0x26C) & 4u) != 0)
        {
            void* veh = detail::FieldAt<void*>(m_pPed, 0xB40);
            if (veh)
                detail::FieldAt<uint8>(veh, 0xF6C) |= 0x20u;
        }
    }

    return result;
}

// 0x921B50
void __thiscall CWanted::UpdateWantedLevel(const float* pos4, int32 bMarkVehicle, uint8 bReportLocation)
{
    const int32 oldWantedLevel = GetWantedLevel();
    int32 prevLevel = oldWantedLevel;
    int32 chaos = Core::Hook::CallMethod<int32>(0x447370, &m_nChaosEncrypted);

    if (chaos > ms_nMaximumChaos)
    {
        Core::Hook::CallMethod<void>(0x447350, &m_nChaosEncrypted, ms_nMaximumChaos);
        chaos = ms_nMaximumChaos;
        prevLevel = GetWantedLevel();
    }

    if (chaos >= 4600)
    {
        if (prevLevel < 6)
            Core::Hook::Call<void>(0x962B90, 278, static_cast<float>(6 - prevLevel));
        SetWantedLevelRaw(6);
        m_nMaxCopCars = 3;
        m_nMaxCops = 10;
        m_nMaxCopHelis = 30;
    }
    else if (chaos >= 2400)
    {
        if (prevLevel < 5)
            Core::Hook::Call<void>(0x962B90, 278, static_cast<float>(5 - prevLevel));
        SetWantedLevelRaw(5);
        m_nMaxCopCars = 3;
        m_nMaxCops = 8;
        m_nMaxCopHelis = 24;
    }
    else if (chaos >= 1200)
    {
        if (prevLevel < 4)
            Core::Hook::Call<void>(0x962B90, 278, static_cast<float>(4 - prevLevel));
        Core::Hook::Call<void>(0x4410D0);
        SetWantedLevelRaw(4);
        m_nMaxCopCars = 2;
        m_nMaxCops = 6;
        m_nMaxCopHelis = 18;
    }
    else if (chaos >= 550)
    {
        if (prevLevel >= 3)
            Core::Hook::Call<void>(0x962B90, 278, static_cast<float>(3 - prevLevel));
        SetWantedLevelRaw(3);
        m_nMaxCopCars = 2;
        m_nMaxCops = 4;
        m_nMaxCopHelis = 12;
    }
    else if (chaos >= 180)
    {
        if (prevLevel < 2)
            Core::Hook::Call<void>(0x962B90, 278, static_cast<float>(2 - prevLevel));
        SetWantedLevelRaw(2);
        m_nMaxCopCars = 2;
        m_nMaxCops = 3;
        m_nMaxCopHelis = 0;
    }
    else if (chaos >= 50)
    {
        if (prevLevel < 1)
            Core::Hook::Call<void>(0x962B90, 278, static_cast<float>(1 - prevLevel));
        SetWantedLevelRaw(1);
        m_nMaxCopCars = 1;
        m_nMaxCops = 1;
        m_nMaxCopHelis = 0;
    }
    else
    {
        if (prevLevel >= 1)
        {
            Core::Hook::Call<void>(0x962B90, 279, static_cast<float>(prevLevel));
            if (prevLevel >= 4)
                Core::Hook::Call<void>(0x4411C0);
        }
        SetWantedLevelRaw(0);
        m_nMaxCopCars = 0;
        m_nMaxCops = 0;
        m_nMaxCopHelis = 0;
    }

    const int32 newWantedLevel = GetWantedLevel();
    if (oldWantedLevel == 0 && newWantedLevel >= 1)
        TriggerPassengerPoliceSpottedSpeech();

    if (oldWantedLevel != newWantedLevel)
    {
        if (Core::StaticRef<int32>(0x118F0DC) == 0)
            m_nLastWantedLevelChangeTime = Core::StaticRef<uint32>(0x11DDE74);
        UpdateHighestWantedPlayer();
    }

    if (bReportLocation != 0)
        ReportPlayerLocation(pos4, oldWantedLevel, bMarkVehicle);

    if ((m_nFlags & 7u) != 0)
    {
        m_nMaxCopCars = 0;
        m_nMaxCops = 0;
        m_nMaxCopHelis = 0;
    }
}

// 0x921E00
void __thiscall CWanted::SetWantedLevelWithDelay(const float* pos4, int32 level, int32 delayMs, uint8 bSyncNetwork)
{
    if (level != 0)
        FlushPendingWantedLevel(pos4);

    if (level > ms_nMaximumWantedLevel)
        level = ms_nMaximumWantedLevel;

    switch (level)
    {
    case 0: m_nChaosLevelThreshold = 0;    break;
    case 1: m_nChaosLevelThreshold = 70;   break;
    case 2: m_nChaosLevelThreshold = 200;  break;
    case 3: m_nChaosLevelThreshold = 570;  break;
    case 4: m_nChaosLevelThreshold = 1220; break;
    case 5: m_nChaosLevelThreshold = 2420; break;
    case 6: m_nChaosLevelThreshold = 4620; break;
    default: break;
    }

    bool bApplyLocally = true;
    if (bSyncNetwork != 0 && Core::Hook::Call<bool>(0x462F90))
    {
        uint8* netObj = detail::FieldAt<uint8*>(m_pPed, 0x6C);
        if (netObj && detail::FieldAt<uint8>(netObj, 0x0E) != 0)
        {
            Core::Hook::CallMethod<void>(0x471000, reinterpret_cast<void*>(Core::Rebase(0x18CF5C8)), detail::FieldAt<void*>(m_pPed, 0x228), level);
            bApplyLocally = false;
        }

        if (detail::FieldAt<uint8>(m_pPed, 0x219) != 0 && (detail::FieldAt<uint8>(m_pPed, 0x26C) & 4u) != 0)
        {
            uint8* veh = detail::FieldAt<uint8*>(m_pPed, 0xB40);
            if (veh)
            {
                for (int32 seat = 0; seat < static_cast<int32>(detail::FieldAt<uint8>(veh, 0x10C0)) + 1; ++seat)
                {
                    CPed* occupant = detail::FieldAt<CPed*>(veh, 0xFA0 + seat * 4);
                    if (occupant && detail::FieldAt<uint8>(occupant, 0x219) != 0 && occupant != m_pPed)
                    {
                        if (Core::Hook::CallMethod<bool>(0x4443C0, occupant))
                            Core::Hook::CallMethod<void>(0x471000, reinterpret_cast<void*>(Core::Rebase(0x18CF5C8)), detail::FieldAt<void*>(occupant, 0x228), level);
                        else
                            SetWantedLevelWithDelay(pos4, level, delayMs, 0);
                    }
                }
            }
        }
    }

    if (bApplyLocally)
    {
        ClearCrimes();
        m_nWantedUnk10 = delayMs + static_cast<int32>(Core::StaticRef<uint32>(0x11DDE74));
        if (delayMs == 0)
            UpdateWantedLevel(pos4, 1, 1);
    }
}

// 0x921FC0
void __thiscall CWanted::SetWantedLevel(int32 level)
{
    if (level <= 6)
    {
        if (level > ms_nMaximumWantedLevel)
            SetMaximumWantedLevel(level);

        alignas(16) struct
        {
            CVector v{};
            float   w = 0.0f;
        } outPos{};

        CPlayerInfo::FindPlayerCoors(&outPos.v);
        SetWantedLevelWithDelay(reinterpret_cast<const float*>(&outPos), level, 0, 1);

        CPlayerInfo::FindPlayerCoors(&outPos.v);
        UpdateWantedLevel(reinterpret_cast<const float*>(&outPos), 1, 1);
    }
}

// 0x922020
void __thiscall CWanted::SetWantedLevelNoDrop(const float* pos4, int32 level, int32 delayMs, uint8 bSyncNetwork)
{
    if (m_nWantedUnk6C != 0)
        FlushPendingWantedLevel(pos4);

    if (level > GetWantedLevel())
        SetWantedLevelWithDelay(pos4, level, delayMs, bSyncNetwork);
}

// 0x922060
void __thiscall CWanted::FlushPendingWantedLevel(const float* pos4)
{
    const uint32 pendingLevel = m_nWantedUnk6C;
    if (pendingLevel != 0)
    {
        ResetSearchTimers();
        SetWantedLevelNoDrop(pos4, static_cast<int32>(pendingLevel), 0, 1);
    }
}

// 0x922080
void __thiscall CWanted::ReportCrimeNow(int32 crimeType, const float* pos4, int32 bPoliceDontReallyCare, uint8 bSyncNetwork)
{
    float mult = m_fMultiplier;
    if (mult < 0.0f)
        mult = 0.0f;

    if (static_cast<uint8>(bPoliceDontReallyCare) != 0)
        mult *= 0.333f;

    uint32 chaosAdd = 0;
    switch (crimeType)
    {
    case 2:
    case 3:
    case 4:
    case 11:
        chaosAdd = static_cast<uint32>(static_cast<int64>(mult * 5.0f));
        break;
    case 7:
    case 8:
        chaosAdd = static_cast<uint32>(static_cast<int64>(mult * 15.0f));
        break;
    case 9:
    case 10:
        chaosAdd = static_cast<uint32>(static_cast<int64>(mult * 3.0f));
        break;
    case 12:
    case 18:
    case 20:
        chaosAdd = static_cast<uint32>(static_cast<int64>(mult * 20.0f));
        break;
    case 13:
        chaosAdd = static_cast<uint32>(static_cast<int64>(mult * 30.0f));
        break;
    case 14:
    case 16:
    case 19:
        chaosAdd = static_cast<uint32>(static_cast<int64>(mult * 80.0f));
        break;
    case 15:
        chaosAdd = static_cast<uint32>(static_cast<int64>(mult * 18.0f));
        break;
    case 17:
    case 21:
        chaosAdd = static_cast<uint32>(static_cast<int64>(mult * 400.0f));
        break;
    case 22:
        chaosAdd = static_cast<uint32>(static_cast<int64>(mult * 25.0f));
        break;
    case 23:
        chaosAdd = static_cast<uint32>(static_cast<int64>(mult * 35.0f));
        break;
    case 24:
        chaosAdd = static_cast<uint32>(static_cast<int64>(mult * 100.0f));
        break;
    case 25:
        chaosAdd = static_cast<uint32>(static_cast<int64>(mult * 70.0f));
        break;
    case 26:
        chaosAdd = static_cast<uint32>(static_cast<int64>(mult + mult));
        break;
    case 27:
        chaosAdd = static_cast<uint32>(static_cast<int64>(mult * 0.0f));
        break;
    default:
        return;
    }

    if (chaosAdd == 0)
        return;

    if (m_nWantedUnk54 != 0 && (Core::StaticRef<uint32>(0x11DDE74) - m_nWantedUnk54) < 5000u)
        return;

    bool bApplyLocally = true;
    if (bSyncNetwork != 0 && Core::Hook::Call<bool>(0x462F90))
    {
        uint8* netObj = detail::FieldAt<uint8*>(m_pPed, 0x6C);
        if (netObj && detail::FieldAt<uint8>(netObj, 0x0E) != 0)
        {
            Core::Hook::CallMethod<void>(0x471150, reinterpret_cast<void*>(Core::Rebase(0x18CF5C8)), detail::FieldAt<void*>(m_pPed, 0x228), crimeType, bPoliceDontReallyCare);
            bApplyLocally = false;
        }

        if (detail::FieldAt<uint8>(m_pPed, 0x219) != 0 && (detail::FieldAt<uint8>(m_pPed, 0x26C) & 4u) != 0)
        {
            uint8* veh = detail::FieldAt<uint8*>(m_pPed, 0xB40);
            if (veh)
            {
                for (int32 seat = 0; seat < static_cast<int32>(detail::FieldAt<uint8>(veh, 0x10C0)) + 1; ++seat)
                {
                    CPed* occupant = detail::FieldAt<CPed*>(veh, 0xFA0 + seat * 4);
                    if (occupant && detail::FieldAt<uint8>(occupant, 0x219) != 0 && occupant != m_pPed)
                    {
                        if (Core::Hook::CallMethod<bool>(0x4443C0, occupant))
                            Core::Hook::CallMethod<void>(0x471150, reinterpret_cast<void*>(Core::Rebase(0x18CF5C8)), detail::FieldAt<void*>(occupant, 0x228), crimeType, bPoliceDontReallyCare);
                        else
                            ReportCrimeNow(crimeType, pos4, bPoliceDontReallyCare, 0);
                    }
                }
            }
        }
    }

    if (bApplyLocally)
    {
        const int32 oldWantedLevel = GetWantedLevel();
        const int32 curChaos = Core::Hook::CallMethod<int32>(0x447370, &m_nChaosEncrypted);
        Core::Hook::CallMethod<void>(0x447350, &m_nChaosEncrypted, curChaos + static_cast<int32>(chaosAdd));
        m_nWantedUnk0C += chaosAdd;

        if (crimeType > 6 && static_cast<int32>(m_nWantedUnk6C) > 0)
        {
            const int32 newChaos = Core::Hook::CallMethod<int32>(0x447370, &m_nChaosEncrypted);
            const int32 targetChaos = (newChaos <= static_cast<int32>(m_nWantedUnk04)) ? static_cast<int32>(m_nWantedUnk04) : newChaos;
            Core::Hook::CallMethod<void>(0x447350, &m_nChaosEncrypted, targetChaos);
            ResetSearchTimers();
        }

        const uint8 bReportLocation = (crimeType > 8 || oldWantedLevel == 0) ? 1u : 0u;
        const int32 bMarkVehicle = (crimeType != 8 && crimeType != 7) ? 1 : 0;
        UpdateWantedLevel(pos4, bMarkVehicle, bReportLocation);

        if (detail::FieldAt<uint8>(m_pPed, 0x218) == 0 && detail::FieldAt<uint8>(m_pPed, 0x219) != 0)
        {
            if (GetWantedLevel() > oldWantedLevel)
            {
                Core::Hook::CallMethod<void>(0xA46740, reinterpret_cast<void*>(Core::Rebase(0x165D340)), crimeType, pos4, 0);
            }
        }
    }
}

// 0x9227A0
void __thiscall CWanted::RegisterCrimeImmediately(int32 crimeType, const float* pos4, int32 crimeId, int32 bPoliceDontReallyCare)
{
    if (!AddCrimeToQ(crimeType, crimeId, pos4, 1, static_cast<uint8>(bPoliceDontReallyCare)))
        ReportCrimeNow(crimeType, pos4, bPoliceDontReallyCare, 1);
}

// 0x9227E0
void __thiscall CWanted::ReportCrimes()
{
    for (int32 i = 0; i < 16; ++i)
    {
        CCrimeBeingQd& entry = m_crimeEntries[i];
        if (entry.m_nCrimeType == 0)
            continue;

        const uint32 now = Core::StaticRef<uint32>(0x11DDE74);
        if (now > entry.m_nTimeOfQing + 10000u && entry.m_bAlreadyReported == 0)
        {
            ReportCrimeNow(entry.m_nCrimeType, entry.m_vecCoors, entry.m_bPoliceDontReallyCare, 1);
            entry.m_bAlreadyReported = 1;
        }

        if (Core::StaticRef<uint32>(0x11DDE74) > entry.m_nTimeOfQing + 15000u)
            entry.m_nCrimeType = 0;
    }
}

// 0x922850
bool __thiscall CWanted::Update(const float* playerPos4, void* playerVehicle)
{
    int32 wantedLevel = GetWantedLevel();

    if (Core::StaticRef<uint32>(0x11DDE74) >= static_cast<uint32>(m_nWantedUnk10))
    {
        Core::Hook::CallMethod<void>(0x447350, &m_nChaosEncrypted, m_nChaosLevelThreshold);
        UpdateWantedLevel(playerPos4, 1, wantedLevel == 0 ? 1u : 0u);
        wantedLevel = GetWantedLevel();
        m_nWantedUnk10 = -1;
    }

    if (wantedLevel < 1)
    {
        m_nLastTimeSeen = 0;
    }
    else
    {
        const int32 negDtMs = static_cast<int32>(Core::StaticRef<float>(0x11DDE7C) * -1000.0f);
        uint32 newTime = m_nLastTimeSeen - static_cast<uint32>(negDtMs);
        if (newTime >= 3600000u)
            newTime = 3600000u;
        m_nLastTimeSeen = newTime;
    }

    if (wantedLevel >= 1)
    {
        if (playerVehicle &&
            (detail::FieldAt<uint8>(playerVehicle, 0xF6E) & 0x40u) != 0 &&
            (detail::FieldAt<int32>(playerVehicle, 0x1354) != 4 || wantedLevel > 2))
        {
            m_vecSearchCentre[0] = playerPos4[0];
            m_vecSearchCentre[1] = playerPos4[1];
            m_vecSearchCentre[2] = playerPos4[2];
            m_vecSearchCentre[3] = playerPos4[3];

            detail::FieldAt<float>(this, 0x40) = playerPos4[0];
            detail::FieldAt<float>(this, 0x44) = playerPos4[1];
            detail::FieldAt<float>(this, 0x48) = playerPos4[2];
            detail::FieldAt<float>(this, 0x4C) = playerPos4[3];

            m_nLastTimeSeen = 0;
        }

        const float dx = m_vecSearchCentre[0] - playerPos4[0];
        const float dy = m_vecSearchCentre[1] - playerPos4[1];
        if (std::sqrt(dx * dx + dy * dy) <= detail::GetWantedCircleRadius(wantedLevel))
        {
            m_nWantedUnk14 = 0;
        }
        else
        {
            m_nWantedUnk14 += static_cast<uint32>(static_cast<int32>(Core::StaticRef<float>(0x11DDE7C) * 1000.0f));
            if (static_cast<int32>(m_nWantedUnk14) >= ms_nTimeToEscape)
            {
                Core::Hook::CallMethod<void>(0x447350, &m_nChaosEncrypted, 0);
                UpdateWantedLevel(playerPos4, 1, 1);
                wantedLevel = GetWantedLevel();
                m_nWantedUnk14 = 0;
            }
        }
    }

    if (wantedLevel < 2)
    {
        m_fTimeAtWanted2Plus = 0.0f;
        m_fTimeAtWanted6 = 0.0f;
        m_bTrackingWanted2Plus = 0;
        m_bTrackingWanted6 = 0;
    }
    else
    {
        if (m_bTrackingWanted2Plus == 0)
        {
            m_fTimeAtWanted2Plus = 0.0f;
            m_bTrackingWanted2Plus = 1;
        }

        if (wantedLevel < 6)
        {
            if (m_bTrackingWanted6 != 0)
                m_bTrackingWanted6 = 0;
        }
        else if (m_bTrackingWanted6 == 0)
        {
            m_bTrackingWanted6 = 1;
            m_fTimeAtWanted6 = 0.0f;
        }

        const int32 playerIdx = Core::StaticRef<int32>(0xF1CC68);
        void* playerInfo = (playerIdx == -1) ? nullptr : (&Core::StaticRef<void*>(0x11A7008))[playerIdx];
        void* playerPed = detail::FieldAt<void*>(playerInfo, 0x58C);

        if (detail::FieldAt<uint32>(playerInfo, 0x4BC) == 0 && playerPed != nullptr)
        {
            void* pedVeh = detail::FieldAt<void*>(playerPed, 0xB40);
            if ((detail::FieldAt<uint8>(playerPed, 0x26C) & 4u) == 0 ||
                pedVeh == nullptr ||
                detail::FieldAt<int32>(pedVeh, 0x1354) != 3)
            {
                const float dtMs = static_cast<float>(Core::Hook::Call<uint32>(0x448330));
                if (m_bTrackingWanted2Plus != 0)
                {
                    m_fTimeAtWanted2Plus += dtMs;
                    if (m_fTimeAtWanted2Plus > 0.0f)
                    {
                        Core::Hook::Call<void>(0x9655C0, 45, m_fTimeAtWanted2Plus);
                        Core::Hook::Call<void>(0x963D00, 47, m_fTimeAtWanted2Plus);
                    }
                }

                if (m_bTrackingWanted6 != 0)
                {
                    if (!Core::Hook::Call<bool>(0x462F90) &&
                        !Core::Hook::Call<bool>(0x96DBB0, 4,  0x927C0u) &&
                        !Core::Hook::Call<bool>(0x96DBB0, 7,  0x927C0u) &&
                        !Core::Hook::Call<bool>(0x96DBB0, 2,  0x927C0u) &&
                        !Core::Hook::Call<bool>(0x96DBB0, 23, 0x927C0u) &&
                        !Core::Hook::Call<bool>(0x96DBB0, 27, 0x927C0u) &&
                        !Core::Hook::Call<bool>(0x96DBB0, 26, 0x927C0u) &&
                        !Core::Hook::Call<bool>(0x96DBB0, 28, 0x927C0u))
                    {
                        m_fTimeAtWanted6 += dtMs;
                        Core::Hook::Call<void>(0x962B90, 46, dtMs);
                        if (m_fTimeAtWanted6 > 0.0f)
                            Core::Hook::Call<void>(0x441300, m_fTimeAtWanted6);
                    }
                }
            }
        }
    }

    if (Core::StaticRef<uint32>(0x11DDE74) > static_cast<uint32>(ms_nTimeToEscape) + m_nWantedUnk18 &&
        (m_nFlags2 & 2u) == 0)
    {
        ResetSearchTimers();
    }

    UpdateCopBehavior();
    ReportCrimes();

    const uint8 bIgnored = ((m_nFlags & 7u) != 0) ? 1u : 0u;
    if (m_nWantedUnk38C != bIgnored)
    {
        UpdateWantedLevel(playerPos4, 0, 0);
        m_nWantedUnk38C = bIgnored;
    }

    UpdateHighestWantedPlayer();

    if (GetLocalPlayerWantedLevelAndPos(nullptr) >= 1 || Core::StaticRef<int32>(0x118F0DC) > 0)
        return UpdateWantedCircleBlip();

    int32& blipIdx = detail::WantedCircleBlip();
    bool result = Core::Hook::Call<bool>(0x80E600, blipIdx);
    if (result)
        result = Core::Hook::Call<bool>(0x80E620, blipIdx, 1u);
    blipIdx = -1;
    return result;
}
