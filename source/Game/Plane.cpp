#include "StdInc.h"
#include "Game/Plane.h"
#include "Game/Pad.h"
#include "Game/Ped.h"
#include "Game/PlayerInfo.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "Core/Hook.h"
#include "Core/Log.h"
#include "Core/LtcgThunk.h"

namespace
{
    constexpr float kTwoPi = 6.2831855f;

    struct Vec3Pad
    {
        float x;
        float y;
        float z;
        float pad;
    };
    static_assert(sizeof(Vec3Pad) == 0x10);

    struct Mat34
    {
        Vec3Pad right; // +0x00
        Vec3Pad up;    // +0x10 (forward in GTA IV)
        Vec3Pad at;    // +0x20 (world Z up)
        Vec3Pad pos;   // +0x30
    };
    static_assert(sizeof(Mat34) == 0x40);

    template <typename T>
    [[nodiscard]] inline T& FieldAt(void* obj, std::size_t offset) noexcept
    {
        return *reinterpret_cast<T*>(static_cast<std::uint8_t*>(obj) + offset);
    }

    template <typename T>
    [[nodiscard]] inline const T& FieldAt(const void* obj, std::size_t offset) noexcept
    {
        return *reinterpret_cast<const T*>(static_cast<const std::uint8_t*>(obj) + offset);
    }

    template <typename FnPtr>
    [[nodiscard]] inline FnPtr GetVtableSlot(void* obj, std::size_t slot) noexcept
    {
        auto** vtable = FieldAt<void**>(obj, 0x00);
        return reinterpret_cast<FnPtr>(vtable[slot]);
    }

    template <typename T>
    [[nodiscard]] inline void* MemberFuncToVoidPtr(T fn) noexcept
    {
        static_assert(sizeof(T) == sizeof(void*), "Expected single-inheritance member function pointer");
        return std::bit_cast<void*>(fn);
    }

    // Safely replaces matching slots in CPlane's 117-entry vtable (0x00D86104)
    // without overflowing tiny 3-byte stubs like nullsub_20 (0x00A1B140).
    std::size_t PatchVtableMatches(std::uintptr_t vtableAddr,
                                   std::size_t    slotCount,
                                   std::uintptr_t origFuncAddr,
                                   void*          replacement)
    {
        auto* vtable = reinterpret_cast<std::uintptr_t*>(Core::Rebase(vtableAddr));
        const std::uintptr_t target = Core::Rebase(origFuncAddr);
        const std::uintptr_t repl   = reinterpret_cast<std::uintptr_t>(replacement);

        std::size_t patched = 0;
        for (std::size_t i = 0; i < slotCount; ++i)
        {
            if (vtable[i] == target)
            {
                DWORD oldProtect = 0;
                if (VirtualProtect(&vtable[i], sizeof(std::uintptr_t), PAGE_READWRITE, &oldProtect))
                {
                    vtable[i] = repl;
                    VirtualProtect(&vtable[i], sizeof(std::uintptr_t), oldProtect, &oldProtect);
                    ++patched;
                }
            }
        }
        return patched;
    }

    inline void EnsureStaticMatrix(CEntity* entity)
    {
        if (FieldAt<Mat34*>(entity, 0x20) == nullptr)
        {
            entity->AllocateStaticMatrix();
            Core::Hook::CallMethod<void>(0x009E9440, FieldAt<Mat34*>(entity, 0x20));
        }
    }

    inline void DestroyEntityViaVtable(CEntity*& entity)
    {
        if (entity == nullptr)
            return;

        using RemoveFn = void(__thiscall*)(CEntity*);
        using DtorFn   = void(__thiscall*)(CEntity*, int);
        GetVtableSlot<RemoveFn>(entity, 6)(entity);
        if (entity != nullptr)
            GetVtableSlot<DtorFn>(entity, 0)(entity, 1);
        entity = nullptr;
    }

    // Ambient plane globals (all addresses directly from CPlane_ultimate_pack.md)
    inline float& g_fMinPropSpeed()        { return Core::StaticRef<float>(0x00F352B8); }
    inline float& g_fCruisePropSpeed()     { return Core::StaticRef<float>(0x00F352BC); }
    inline float& g_fMaxPropSpeed()        { return Core::StaticRef<float>(0x00F352C0); }
    inline float& g_fPropSpeedLerpRate()   { return Core::StaticRef<float>(0x00F352C4); }
    inline float& g_fAmbientSpeedScale()   { return Core::StaticRef<float>(0x00F352C8); }
    inline float& g_fHighLodDistThresh()   { return Core::StaticRef<float>(0x00F35308); }
    inline float& g_fTaxiRunwayZ()         { return Core::StaticRef<float>(0x00F3530C); }
    inline float& g_fFlyingBankScale()     { return Core::StaticRef<float>(0x00F35310); }

    inline auto&  g_afAmbientPathDist()    { return Core::StaticRef<float[6]>(0x01647370); }
    inline std::uint8_t& g_bAmbientOn()    { return Core::StaticRef<std::uint8_t>(0x01647388); }
    inline auto&  g_anAmbientNodeIdx()     { return Core::StaticRef<std::uint32_t[6]>(0x0164738C); }
    inline auto&  g_apAmbientMainEnt()     { return Core::StaticRef<CEntity*[6]>(0x016473A4); }
    inline auto&  g_apAmbientAuxEnt()      { return Core::StaticRef<CEntity*[6]>(0x016473BC); }
    inline auto&  g_apAmbientPhysEnt()     { return Core::StaticRef<CPhysical*[6]>(0x016473D4); }
    inline auto&  g_apAmbientSoundMain()   { return Core::StaticRef<void*[6]>(0x016473EC); }
    inline auto&  g_apAmbientSoundRear()   { return Core::StaticRef<void*[6]>(0x01647404); }
    inline auto&  g_apAmbientEnvGroup()    { return Core::StaticRef<void*[6]>(0x0164741C); }
    inline auto&  g_avAmbientPos()         { return Core::StaticRef<Vec3Pad[6]>(0x01647620); }
    inline std::uint8_t& g_bForceLowLod()  { return Core::StaticRef<std::uint8_t>(0x01647680); }
    inline std::uint8_t& g_bForceHighLod() { return Core::StaticRef<std::uint8_t>(0x01647681); }
} // namespace

// 0x00A1AEF0 — CPlane::CPlane(int createdBy)
CPlane* CPlane::Ctor(int createdBy)
{
    CAutomobile::Ctor(createdBy);

    FieldAt<std::uint8_t>(this, 0xF6D) &= ~0x10u;
    FieldAt<std::uint32_t>(this, 0x118) |= 0x8000u;

    m_fUnk1F10 = 1.0f;
    m_fUnk1F20 = 15.0f;
    m_fUnk1F24 = 25.0f;

    FieldAt<std::uintptr_t>(this, 0x00) = Core::Rebase(VTABLE_ADDR);
    FieldAt<std::uint32_t>(this, 0x1354) = 5u;

    m_fYawControl      = 0.0f;
    m_fRollControl     = 0.0f;
    m_fPitchControl    = 0.0f;
    m_fThrottleControl = 0.0f;
    m_fPropSpeed       = 0.0f;
    m_fPropAngle       = 0.0f;
    m_fUnk1F44         = 0.0f;

    m_nUnk1F18 = 0;
    m_nUnk1F1C = 0;
    m_nUnk1F2C = 0;
    m_nUnk1F30 = 0;
    m_fUnk1F28 = 20.0f;
    m_nUnk1F34 = 0;
    m_nUnk1F38 = 0;
    m_nUnk1F14 = 0;

    Core::Hook::Call<void>(0x0083B3A0);
    const std::int16_t randomSeed = Core::Hook::Call<std::int16_t>(0x00D11080);

    FieldAt<std::uint8_t>(this, 0xF68) |= 0x08u;
    FieldAt<std::uint8_t>(this, 0xF6D) &= ~0x20u;
    FieldAt<std::uint8_t>(this, 0xF65) |= 0x10u;
    FieldAt<std::int16_t>(this, 0x1110) = randomSeed;

    m_nUnk1F48 = 0;
    m_nUnk1F4C = 0;
    m_nUnk1F50 = 0;
    m_bUnk1F5C = 0;

    return this;
}

// 0x00A1B020 — CPlane::HasControlInput()
bool CPlane::HasControlInput() const
{
    return (((m_fThrottleControl + m_fPitchControl) + m_fRollControl) + m_fYawControl) != 0.0f;
}

// 0x00A1B060 — CPlane::~CPlane()
void CPlane::Dtor()
{
    FieldAt<std::uintptr_t>(this, 0x00) = Core::Rebase(VTABLE_ADDR);
    CAutomobile::Dtor();
}

// 0x00A1B070 — j_CAutomobile__SetModelIndex
void CPlane::SetModelIndex(int modelIndex)
{
    CAutomobile::SetModelIndex(modelIndex);
}

// 0x00A1B080 — CPlane::ProcessControl()
bool CPlane::ProcessControl()
{
    CAutomobile::ProcessControl();

    auto* matrix = FieldAt<Mat34*>(this, 0x20);
    Core::Hook::Call<void>(0x00987730, 13, &matrix->pos, this, 0, 0, 0.0f);

    if (m_nUnk1F18 != 0)
        m_nUnk1F18 = 0;

    return true;
}

// 0x00A1B0C0 — CPlane::PreRender()
int CPlane::PreRender()
{
    const float timeStep = Core::StaticRef<float>(0x011DDE7C);
    m_fPropAngle += (m_fPropSpeed * timeStep) * 50.0f;

    while (m_fPropAngle > kTwoPi)
        m_fPropAngle -= kTwoPi;

    return CAutomobile::PreRender();
}

// 0x00A1B140 — nullsub_20
void CPlane::Nullsub20(int /*a1*/, int /*a2*/, int /*a3*/, int /*a4*/, int /*a5*/, int /*a6*/)
{
}

// 0x00A1B180 — CPlane::IsAmbientPlaneNearPoint
bool CPlane::IsAmbientPlaneNearPoint(const float* planePos, const float* refPos)
{
    if (g_bForceHighLod() != 0)
        return true;
    if (g_bForceLowLod() != 0)
        return false;

    const float dx     = planePos[0] - refPos[0];
    const float dy     = planePos[1] - refPos[1];
    const float dz     = planePos[2] - refPos[2];
    const float radius = g_fHighLodDistThresh();

    return (radius * radius) > (((dz * dz) * 36.0f + (dy * dy)) + (dx * dx));
}

// 0x00A1B210 — sub_A1B210
// Not: Fonksiyon boyutu 0x4C bayt olup audSound* icin gizli ecx tasiyor olabilir;
// bu nedenle InjectHooks() icinde inline hook uygulanmaz.
int __stdcall CPlane::SetAmbientJetRearParam(float value)
{
    return Core::Hook::Call<int>(0x00CEF560, std::bit_cast<std::uint32_t>(value));
}

// 0x00A1B260 — CPlane::ProcessControlInputs(int padIndex)
void CPlane::ProcessControlInputs(int padIndex)
{
    using GetMoveSpeedFn = CVector*(__thiscall*)(CPlane*, CVector*);
    auto getMoveSpeed = GetVtableSlot<GetMoveSpeedFn>(this, 59);

    auto* matrix = FieldAt<Mat34*>(this, 0x20);
    const Vec3Pad& forward = matrix->up;

    CVector speed{};
    CVector* curSpeed = getMoveSpeed(this, &speed);
    const float forwardSpeed =
        (forward.z * curSpeed->z + forward.y * curSpeed->y) + (curSpeed->x * forward.x);

    auto* pad = Core::Hook::Call<CPad*>(0x009BE5D0, padIndex);
    Core::StaticRef<std::uint32_t>(0x0161924C) = 0;

    const float dt = Core::StaticRef<float>(0x011DDE7C);

    // Roll control (+0x1F04)
    const int rollRaw = Core::Hook::CallMethod<int>(0x00839330, pad);
    const float rollTarget = static_cast<float>(Core::Hook::Call<int>(0x00834730, rollRaw)) * 0.0078125f;
    m_fRollControl = std::clamp(
        m_fRollControl + ((rollTarget - m_fRollControl) * dt) * 10.0f,
        -1.0f,
        1.0f);

    // Pitch control (+0x1F08)
    const float pitchTarget = static_cast<float>(Core::Hook::CallMethod<int>(0x00839320, pad)) * 0.0078125f;
    m_fPitchControl = std::clamp(
        m_fPitchControl + ((pitchTarget - m_fPitchControl) * dt) * 10.0f,
        -1.0f,
        1.0f);

    // Yaw control (+0x1F00)
    float yawTarget = 0.0f;
    if (pad->m_aValues[49].m_nUnknown4 != pad->m_aValues[49].m_nCurrentValue)
        yawTarget = 1.0f;
    if (pad->m_aValues[48].m_nUnknown4 != pad->m_aValues[48].m_nCurrentValue)
        yawTarget -= 1.0f;

    m_fYawControl = std::clamp(
        m_fYawControl + ((yawTarget - m_fYawControl) * dt) * 10.0f,
        -1.0f,
        1.0f);

    // Ground steering angle (+0x10D8) using handling->m_fSteeringLock (+0xE18 -> +132)
    float steerScale = 50.0f - forwardSpeed;
    if (steerScale < 0.1f)
        steerScale = 0.1f;

    const std::uintptr_t handlingPtr = FieldAt<std::uintptr_t>(this, 0xE18);
    const float steeringLock = *reinterpret_cast<const float*>(handlingPtr + 132);
    FieldAt<float>(this, 0x10D8) = ((steeringLock * steerScale) * m_fYawControl) * -0.02f;

    // Throttle (+0x1F0C), handbrake (+0xF64 bit 7), gas (+0x10E0), brake (+0x10E4)
    const float accel1 = Core::Hook::CallMethod<float>(0x008348B0, &pad->m_aValues[40]);
    const float brake1 = Core::Hook::CallMethod<float>(0x008348B0, &pad->m_aValues[41]);
    const float throttle = accel1 - brake1;

    FieldAt<std::uint8_t>(this, 0xF64) &= ~0x80u;
    m_fThrottleControl = throttle;
    FieldAt<float>(this, 0x10E0) = 0.0f;

    const float accel2 = Core::Hook::CallMethod<float>(0x008348B0, &pad->m_aValues[40]);
    const float brake2 = Core::Hook::CallMethod<float>(0x008348B0, &pad->m_aValues[41]);

    if (forwardSpeed > 0.0f && brake2 > 0.0f)
    {
        FieldAt<float>(this, 0x10E4) = (forwardSpeed <= 20.0f) ? brake2 : (brake2 * 0.5f);
    }
    else
    {
        CVector* moveSpd = getMoveSpeed(this, &speed);
        const float speedMag = std::sqrt(
            (moveSpd->x * moveSpd->x) + (moveSpd->y * moveSpd->y) + (moveSpd->z * moveSpd->z));

        if (speedMag >= 5.0f || brake2 >= 0.0f || accel2 >= 0.0f)
            FieldAt<float>(this, 0x10E4) = 0.0f;
        else
            FieldAt<float>(this, 0x10E4) = 0.5f;
    }

    // Local pad network/lockdown speed clamp
    if ((Core::StaticRef<std::uint8_t>(0x010C7F6F) == 0 || !Core::Hook::Call<bool>(0x00462F90)) &&
        reinterpret_cast<std::uintptr_t>(pad) == Core::Rebase(0x01102D20))
    {
        FieldAt<std::uint8_t>(this, 0xF64) |= 0x80u;
        FieldAt<float>(this, 0x10E4) = 1.0f;
        FieldAt<float>(this, 0x10E0) = 0.0f;

        CPed* playerPed = CPlayerInfo::FindPlayerPedFast();
        Core::Hook::Call<void>(0x009BFAF0, playerPed);

        CVector* moveSpd = getMoveSpeed(this, &speed);
        const float speedMag = std::sqrt(
            (moveSpd->x * moveSpd->x) + (moveSpd->y * moveSpd->y) + (moveSpd->z * moveSpd->z));

        if (speedMag > 14.0f)
        {
            const float scale = 14.0f / speedMag;
            CVector tmpSpeed{};
            CVector* srcSpeed = getMoveSpeed(this, &tmpSpeed);

            speed.x = srcSpeed->x * scale;
            speed.y = srcSpeed->y * scale;
            speed.z = srcSpeed->z * scale;
            CPhysical::SetMoveSpeed(&speed);
        }
    }
}

// 0x00A1B690 — CPlane::ProcessFlyingCarStuff(float fTimeStep)
void CPlane::ProcessFlyingCarStuff(float fTimeStep)
{
    if (fTimeStep <= 0.0f)
        return;

    const float yaw   = m_fYawControl;
    const float roll  = m_fRollControl;
    const float pitch = m_fPitchControl;

    const std::uint32_t status = (FieldAt<std::uint32_t>(this, 0x28) >> 10) & 0x1Fu;

    const float minProp    = g_fMinPropSpeed();
    const float cruiseProp = g_fCruisePropSpeed();
    const float maxProp    = g_fMaxPropSpeed();
    const float propLerp   = g_fPropSpeedLerpRate();

    if (status >= 2u)
    {
        if (m_fPropSpeed <= fTimeStep * 0.050000001f)
        {
            m_fPropSpeed = 0.0f;
            CVehicle::ClearUnkFlagsF64_1344();
        }
        else if (m_fPropSpeed <= cruiseProp)
        {
            m_fPropSpeed -= fTimeStep * 0.050000001f;
        }
        else
        {
            m_fPropSpeed -= fTimeStep * 0.15000001f;
        }
        return;
    }

    float targetProp = cruiseProp;
    if (m_fThrottleControl > 0.0f)
        targetProp = ((maxProp - cruiseProp) * m_fThrottleControl) + cruiseProp;
    else if (m_fThrottleControl < 0.0f)
        targetProp = ((cruiseProp - minProp) * m_fThrottleControl) + cruiseProp;

    if (status == 0u)
    {
        const float posZ = FieldAt<Mat34*>(this, 0x20)->pos.z;
        if (CVehicle::GetExcessSpeedOrInvalid(posZ, 1) > 0.0)
        {
            const double scale = CVehicle::GetExcessSpeedOrInvalid(posZ, 1) * 0.02;
            targetProp *= (scale >= 0.0) ? static_cast<float>(scale) : 0.0f;

            const double nextThrottle =
                static_cast<double>(m_fThrottleControl) -
                CVehicle::GetExcessSpeedOrInvalid(posZ, 1) * 0.039999999;
            m_fThrottleControl = (nextThrottle >= -1.0) ? static_cast<float>(nextThrottle) : -1.0f;
        }
    }

    const bool flagF67Clear = (FieldAt<std::uint8_t>(this, 0xF67) & 0x08u) == 0;
    m_fPropSpeed = ((((targetProp - m_fPropSpeed) * propLerp) * fTimeStep) * 50.0f) + m_fPropSpeed;

    if (!flagF67Clear)
    {
        m_fPropSpeed       = 0.0f;
        m_fThrottleControl = 0.0f;
        CVehicle::ClearUnkFlagsF64_1344();
    }

    if ((FieldAt<std::uint8_t>(this, 0xF64) & 0x08u) != 0)
    {
        bool shouldFly = (m_fPropSpeed > minProp);
        if (!shouldFly)
        {
            using GetMoveSpeedFn = CVector*(__thiscall*)(CPlane*, CVector*);
            CVector tmp{};
            CVector* spd = GetVtableSlot<GetMoveSpeedFn>(this, 59)(this, &tmp);
            const float speedSq = (spd->x * spd->x) + (spd->y * spd->y) + (spd->z * spd->z);
            shouldFly = (speedSq > 0.05f);
        }

        if (shouldFly)
        {
            CVehicle::ProcessFlyingPhysics(1, fTimeStep, yaw, roll, pitch, m_fThrottleControl, 1.0f);
        }
    }
}

// 0x00A1B950 — CPlane::InitAmbientPlanes()
void CPlane::InitAmbientPlanes()
{
    g_bAmbientOn()         = 1;
    g_fAmbientSpeedScale() = 1.0f;

    auto& pathDist  = g_afAmbientPathDist();
    auto& positions = g_avAmbientPos();
    auto& mainEnts  = g_apAmbientMainEnt();
    auto& auxEnts   = g_apAmbientAuxEnt();
    auto& nodeIdx   = g_anAmbientNodeIdx();
    auto& sndMain   = g_apAmbientSoundMain();
    auto& sndRear   = g_apAmbientSoundRear();

    for (std::size_t i = 0; i < MAX_AMBIENT_PLANES; ++i)
    {
        pathDist[i]    = 0.0f;
        positions[i].x = 0.0f;
        positions[i].y = 0.0f;
        positions[i].z = 0.0f;
        mainEnts[i]    = nullptr;
        auxEnts[i]     = nullptr;
        nodeIdx[i]     = 0;

        if (!Core::Hook::Call<bool>(0x00405180))
        {
            if (sndMain[i] != nullptr)
                Core::Hook::CallMethod<void>(0x00CE1830, sndMain[i], 0);
            if (sndRear[i] != nullptr)
                Core::Hook::CallMethod<void>(0x00CE1830, sndRear[i], 0);
        }
    }
}

// 0x00A1BA00 — CPlane::ShutdownAmbientPlanes()
void CPlane::ShutdownAmbientPlanes()
{
    auto& mainEnts  = g_apAmbientMainEnt();
    auto& auxEnts   = g_apAmbientAuxEnt();
    auto& physEnts  = g_apAmbientPhysEnt();
    auto& sndMain   = g_apAmbientSoundMain();
    auto& sndRear   = g_apAmbientSoundRear();
    auto& envGroups = g_apAmbientEnvGroup();

    for (std::size_t i = 0; i < MAX_AMBIENT_PLANES; ++i)
    {
        DestroyEntityViaVtable(mainEnts[i]);
        DestroyEntityViaVtable(auxEnts[i]);

        if (physEnts[i] != nullptr)
        {
            Core::Hook::Call<void>(0x008173C0, physEnts[i], 0);
            Core::Hook::Call<void>(0x008E05C0, physEnts[i]);
            physEnts[i] = nullptr;
        }

        if (!Core::Hook::Call<bool>(0x00405180))
        {
            if (sndMain[i] != nullptr)
                Core::Hook::CallMethod<void>(0x00CE1830, sndMain[i], 0);
            if (sndRear[i] != nullptr)
                Core::Hook::CallMethod<void>(0x00CE1830, sndRear[i], 0);
        }

        if (envGroups[i] != nullptr)
        {
            Core::Hook::CallMethod<void>(0x00CEE0B0, envGroups[i]);
            envGroups[i] = nullptr;
        }
    }
}

// 0x00A1BAD0 — CPlane::BlowUpCar
void CPlane::BlowUpCar(CVehicle* culprit, int arg4, char a4, int /*a5*/, int a3)
{
    auto& flags2 = FieldAt<std::uint32_t>(this, 0x28);
    const std::uint32_t status = (flags2 >> 10) & 0x1Fu;

    if (status == 3u || (FieldAt<std::uint32_t>(this, 0x118) & 0x400u) != 0)
        return;

    void* netObj = FieldAt<void*>(this, 0x6C);
    if (netObj != nullptr && FieldAt<std::uint8_t>(netObj, 14) != 0)
    {
        CVehicle::ProcessBurningOccupants(culprit, a3);
        CVehicle::RegisterInUnk18A82AC(reinterpret_cast<int>(culprit));
        flags2 = (flags2 & 0xFFFF83FFu) | 0xC00u;
        return;
    }

    using SetHealthFn = void(__thiscall*)(CPlane*, float, int);
    auto setHealth = GetVtableSlot<SetHealthFn>(this, 61);

    if (status != 0u)
    {
        if (status == 2u)
        {
            FieldAt<std::uint8_t>(this, 0xEBE) = 20;
        }
        else if (FieldAt<std::uint8_t>(this, 0xEBE) != 20)
        {
            const std::uintptr_t subObj = Core::Hook::CallMethod<std::uintptr_t>(0x00A26FC0, this);
            *reinterpret_cast<std::uint8_t*>(subObj + 38) = 20;
            setHealth(this, 0.0f, 0);
            return;
        }
    }

    const bool culpritIsPlayerPed =
        culprit != nullptr &&
        (FieldAt<std::uint32_t>(culprit, 0x28) & 0x3C0u) == 0xC0u &&
        Core::Hook::Call<std::uint8_t>(0x00454450, culprit) != 0;

    if (culpritIsPlayerPed || culprit == CPlayerInfo::FindPlayerVehicle(nullptr))
    {
        CPed* playerPed = CPlayerInfo::FindPlayerPedFast();
        *(reinterpret_cast<std::int32_t*>(playerPed->m_pPlayerInfo) + 336) += 20;
    }

    if ((flags2 & 0x7C00u) == 0u)
    {
        // Driver (+0xFA0) and 8 passengers (+0xFA4..+0xFC0)
        for (std::size_t seat = 0; seat < 9; ++seat)
        {
            void* occupant = FieldAt<void*>(this, 0xFA0 + seat * sizeof(void*));
            if (occupant != nullptr)
                FieldAt<std::uint32_t>(occupant, 668) |= 2u;
        }

        FieldAt<std::uint32_t>(this, 0x24) &= 0xFFFFFFDEu;

        CVector zero{};
        CPhysical::SetMoveSpeed(&zero);
        CPhysical::SetTurnSpeed(&zero);
    }

    flags2 = (flags2 & 0xFFFF83FFu) | 0xC00u;
    CPhysical::SetPhysUnk1E4(static_cast<CPhysical*>(culprit));
    FieldAt<std::uint32_t>(this, 0x118) |= 0x10000u;
    FieldAt<std::uint32_t>(this, 0x1308) = Core::StaticRef<std::uint32_t>(0x011DDE74);

    setHealth(this, 0.0f, 0);

    auto* matrix = FieldAt<Mat34*>(this, 0x20);
    FieldAt<std::uint16_t>(this, 0x130E) = 0;

    Core::Hook::CallStdcall<void>(
        0x00833EE0,
        0.40000001f,
        matrix->pos.x,
        matrix->pos.y,
        matrix->pos.z);

    CVehicle::ProcessBurningOccupants(culprit, a3);
    CVehicle::ClearUnkFlagsF64_1344();

    FieldAt<std::uint8_t>(this, 0x1112) &= 0xFCu;
    FieldAt<std::uint8_t>(this, 0xF65)  &= ~0x01u;
    m_bUnk1F5C = 0;
    FieldAt<std::uint8_t>(this, 0xF69)  &= 0x8Fu;
    FieldAt<std::uint8_t>(this, 0x14C4) &= ~0x01u;

    auto& vehFlagsF64 = FieldAt<std::uint8_t>(this, 0xF64);
    if ((vehFlagsF64 & 0x01u) != 0)
    {
        vehFlagsF64 &= ~0x01u;
        --Core::StaticRef<std::int32_t>(0x011DC81C);
    }
    if ((vehFlagsF64 & 0x02u) != 0)
    {
        vehFlagsF64 &= ~0x02u;
        --Core::StaticRef<std::int32_t>(0x011DC820);
    }

    Core::Hook::Call<void>(0x00C80240, this, 0);

    if (a4 != 0)
    {
        auto* curMat = FieldAt<Mat34*>(this, 0x20);
        CVector expPos{ curMat->pos.x, curMat->pos.y, curMat->pos.z };
        Core::Hook::CallMethod<void>(0x008B25A0, reinterpret_cast<std::uint8_t*>(this) + 0x1120, &expPos);
        const std::uint8_t isClearAbove = CVehicle::IsClearAbove(&expPos.x);

        Core::Hook::Call<void>(
            0x009609F0,
            this,
            culprit,
            5,
            1.0f,
            &expPos,
            static_cast<int>(isClearAbove),
            0,
            1,
            -1.0f,
            arg4,
            0,
            0,
            this,
            0,
            0,
            0,
            0,
            0,
            -1);
    }

    Core::Hook::CallMethod<void>(0x00910470, reinterpret_cast<void*>(Core::Rebase(0x013DD760)), this, 0);

    auto* finalMat = FieldAt<Mat34*>(this, 0x20);
    CVector upDir{ 0.0f, 0.0f, 1.0f };
    Core::Hook::CallMethod<void>(
        0x00A2A640,
        reinterpret_cast<void*>(Core::Rebase(0x0164B030)),
        this,
        &finalMat->pos,
        &upDir,
        0,
        culprit,
        3,
        0,
        0,
        999.0f,
        1.0f,
        0);
}

// 0x00A1BE50 — CPlane::UpdateTaxiingAmbientPlaneMatrix
int CPlane::UpdateTaxiingAmbientPlaneMatrix(CEntity* self, const float* target)
{
    Vec3Pad localNose{ 0.0f, 20.0f, 0.0f, 0.0f };
    Vec3Pad worldNose{};
    EnsureStaticMatrix(self);
    Core::Hook::Call<void>(0x00C2FCC0, &worldNose, FieldAt<Mat34*>(self, 0x20), &localNose);

    Vec3Pad localTail{ 0.0f, -5.0f, 0.0f, 0.0f };
    Vec3Pad worldTail{};
    EnsureStaticMatrix(self);
    Core::Hook::Call<void>(0x00C2FCC0, &worldTail, FieldAt<Mat34*>(self, 0x20), &localTail);

    const float dx     = target[0] - worldTail.x;
    const float dy     = target[1] - worldTail.y;
    const float lenSq  = (dx * dx) + (dy * dy);
    const float invLen = (lenSq == 0.0f) ? 0.0f : (1.0f / std::sqrt(lenSq));

    const float nx = dx * invLen;
    const float ny = dy * invLen;

    Mat34 mat{};
    mat.up.x    = -nx;
    mat.up.y    = -ny;
    mat.up.z    = -0.0f;
    mat.up.pad  = worldNose.pad;

    mat.at.x    = 0.0f;
    mat.at.y    = 0.0f;
    mat.at.z    = 1.0f;
    mat.at.pad  = worldNose.pad;

    mat.right.x = -ny;
    mat.right.y = nx;
    mat.right.z = 0.0f;
    mat.right.pad = 0.0f;

    mat.pos.x   = target[0] - (nx * 20.0f);
    mat.pos.y   = target[1] - (ny * 20.0f);
    mat.pos.z   = g_fTaxiRunwayZ();
    mat.pos.pad = worldNose.pad;

    using SetMatrixFn = int(__thiscall*)(CEntity*, Mat34*, int, int);
    return GetVtableSlot<SetMatrixFn>(self, 1)(self, &mat, 0, 0);
}

// 0x00A1C050 — CPlane::UpdateFlyingAmbientPlaneMatrix
int CPlane::UpdateFlyingAmbientPlaneMatrix(CEntity*     plane,
                                           const float* curPos,
                                           const float* ahead5m,
                                           const float* ahead80m)
{
    const float cx = curPos[0];
    const float cy = curPos[1];
    const float cz = curPos[2];

    const float dx        = cx - ahead5m[0];
    const float dy        = cy - ahead5m[1];
    const float dirLenSq  = (dx * dx) + (dy * dy);
    const float dirInvLen = (dirLenSq == 0.0f) ? 0.0f : (1.0f / std::sqrt(dirLenSq));

    const float fx = dx * dirInvLen;
    const float fy = dy * dirInvLen;
    const float fz = 0.0f;

    const float lx         = ahead80m[0] - cx;
    const float ly         = ahead80m[1] - cy;
    const float lz         = ahead80m[2] - cz;
    const float lookLenSq  = (lx * lx) + (ly * ly) + (lz * lz);
    const float lookInvLen = (lookLenSq == 0.0f) ? 0.0f : (1.0f / std::sqrt(lookLenSq));

    const float bank =
        (((lx * lookInvLen) * fy) - ((ly * lookInvLen) * fx)) * g_fFlyingBankScale();

    const float ux       = fy * bank;
    const float uy       = -(fx * bank);
    const float upLenSq  = (ux * ux) + (uy * uy) + 1.0f;
    const float upInvLen = (upLenSq == 0.0f) ? 0.0f : (1.0f / std::sqrt(upLenSq));

    const float atX = ux * upInvLen;
    const float atY = uy * upInvLen;
    const float atZ = upInvLen;

    Mat34 mat{};
    mat.right.x = (atZ * fy) - (atY * fz);
    mat.right.y = (atX * fz) - (atZ * fx);
    mat.right.z = (atY * fx) - (atX * fy);

    mat.up.x    = fx;
    mat.up.y    = fy;
    mat.up.z    = fz;

    mat.at.x    = atX;
    mat.at.y    = atY;
    mat.at.z    = atZ;

    mat.pos.x   = cx;
    mat.pos.y   = cy;
    mat.pos.z   = cz;
    std::memcpy(&mat.pos.pad, curPos + 3, sizeof(float));

    using SetMatrixFn = int(__thiscall*)(CEntity*, Mat34*, int, int);
    return GetVtableSlot<SetMatrixFn>(plane, 1)(plane, &mat, 0, 0);
}

// 0x00A1C240 — CPlane::CreateNetObject
void* CPlane::CreateNetObject(int a2, int a3, char a4, char a5, int a6)
{
    void* netObj = nullptr;
    if (void* mgr = Core::Hook::CallMethod<void*>(0x0047E4A0, Core::StaticRef<void*>(0x018A83A8)))
        netObj = Core::Hook::CallMethod<void*>(0x004F72F0, mgr, this, 9, a2, a3, a4, a5);

    FieldAt<void*>(this, 0x6C) = netObj;
    Core::Hook::CallMethod<void>(0x0049F330, netObj, a6);
    return FieldAt<void*>(this, 0x6C);
}

// 0x00A1C290 — CPlane::UpdateAmbientPlanes()
void CPlane::UpdateAmbientPlanes()
{
    Core::Hook::Call<void>(0x00A1C290);
}

// 0x00A1D660 — CPlane::ScalarDeletingDtor(uint8_t flags)
CPlane* CPlane::ScalarDeletingDtor(std::uint8_t flags)
{
    Dtor();
    if ((flags & 1u) != 0)
        Core::Hook::CallMethod<void>(0x008BE6D0, Core::StaticRef<void*>(0x01619240), this);
    return this;
}

void CPlane::InjectHooks()
{
    Core::Hook::Install(0x00A1AEF0, &CPlane::Ctor);
    Core::Hook::Install(0x00A1B020, &CPlane::HasControlInput);
    Core::Hook::Install(0x00A1B060, &CPlane::Dtor);
    Core::Hook::Install(0x00A1B080, &CPlane::ProcessControl);
    Core::Hook::Install(0x00A1B0C0, &CPlane::PreRender);
    Core::Hook::Install(0x00A1B180, &CPlane::IsAmbientPlaneNearPoint);
    Core::Hook::Install(0x00A1B260, &CPlane::ProcessControlInputs);
    Core::Hook::Install(0x00A1B690, &CPlane::ProcessFlyingCarStuff);
    Core::Hook::Install(0x00A1B950, &CPlane::InitAmbientPlanes);
    Core::Hook::Install(0x00A1BA00, &CPlane::ShutdownAmbientPlanes);
    Core::Hook::Install(0x00A1BAD0, &CPlane::BlowUpCar);
    Core::Hook::Install(0x00A1BE50, &CPlane::UpdateTaxiingAmbientPlaneMatrix);
    Core::Hook::Install(0x00A1C050, &CPlane::UpdateFlyingAmbientPlaneMatrix);
    Core::Hook::Install(0x00A1C240, &CPlane::CreateNetObject);
    Core::Hook::Install(0x00A1D660, &CPlane::ScalarDeletingDtor);

    // Vtable-only hooks (0x00D86104, 117 slots):
    PatchVtableMatches(VTABLE_ADDR, VTABLE_SLOT_COUNT, 0x00A1B070, MemberFuncToVoidPtr(&CPlane::SetModelIndex));
    PatchVtableMatches(VTABLE_ADDR, VTABLE_SLOT_COUNT, 0x00A1B140, MemberFuncToVoidPtr(&CPlane::Nullsub20));

    Core::Log::Info("CPlane::InjectHooks installed (vtable 0x00D86104, 17/19 active hooks)");
}
