#include "StdInc.h"
#include "Game/Boat.h"
#include "Rage/phInst.h"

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
    constexpr float kPi    = 3.1415927f;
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
        Vec3Pad up;    // +0x10
        Vec3Pad at;    // +0x20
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
    [[nodiscard]] inline FnPtr GetVtableSlot(const void* obj, std::size_t slot) noexcept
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

    [[nodiscard]] inline std::uintptr_t GetModelInfoPtr(std::int16_t modelIndex) noexcept
    {
        auto* table = &Core::StaticRef<std::uintptr_t>(0x015F73B0);
        return table[modelIndex];
    }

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

    inline double GetArchetypeMass(CEntity* entity)
    {
        void* archetype = entity->GetPhArchetype();
        using GetMassFn = double(__thiscall*)(void*);
        return GetVtableSlot<GetMassFn>(archetype, 9)(archetype);
    }
} // namespace

// 0x00CA7CE0 — CBoat::~CBoat()
void CBoat::Dtor()
{
    m_vftable = reinterpret_cast<void**>(Core::Rebase(VTABLE_ADDR));
    Core::Hook::Call<void>(0x00BC1A90, this);
    if (m_pWaterInst != nullptr)
    {
        const std::uint16_t levelIdx = FieldAt<std::uint16_t>(m_pWaterInst, 8);
        if (levelIdx != 0xFFFFu)
        {
            if ((FieldAt<std::uint16_t>(m_pWaterInst, 10) & 0x2000u) != 0)
                Core::Hook::CallMethod<void>(0x00A47600, this, m_pWaterInst);
            void* phSim = Core::StaticRef<void*>(0x01666884);
            Core::Hook::CallMethod<void>(0x0069A470, phSim, static_cast<std::uint32_t>(levelIdx), 0);
        }
        using DeletingDtorFn = void(__thiscall*)(void*, int);
        GetVtableSlot<DeletingDtorFn>(m_pWaterInst, 0)(m_pWaterInst, 1);
        m_pWaterInst = nullptr;
    }
    Core::Hook::CallMethod<void>(0x00CCF7E0, m_boatSubObj16D0);
    CVehicle::Dtor();
}

// 0x00CA7D60 — CBoat::IsInWaterOrMoving()
int CBoat::IsInWaterOrMoving() const
{
    return ((m_nBoatFlags & 1u) != 0 || FieldAt<float>(this, 0x10C8) != 0.0f) ? 1 : 0;
}

// 0x00CA7D90 — CBoat::SetModelIndex(int modelIndex)
int CBoat::SetModelIndex(int modelIndex)
{
    CVehicle::SetModelIndex(modelIndex);
    const std::uintptr_t handlingPtr = FieldAt<std::uintptr_t>(this, 0xE18);
    FieldAt<float>(this, 0x120) = *reinterpret_cast<const float*>(handlingPtr + 52);
    Core::Hook::CallMethod<void>(
        0x00C6E8E0,
        static_cast<std::uint8_t*>(static_cast<void*>(this)) + 0x124,
        m_buoyancyData,
        25,
        25,
        static_cast<CEntity*>(this),
        1);
    return Core::Hook::Call<int>(0x00BC1A20, this);
}

// 0x00CA7DE0 — CBoat::RemoveFromPhysicsWorld()
int CBoat::RemoveFromPhysicsWorld()
{
    CPhysical::RemoveFromPhysicsWorld();
    if (m_pWaterInst == nullptr)
        return 0;

    const std::uint16_t levelIdx = FieldAt<std::uint16_t>(m_pWaterInst, 8);
    if (levelIdx == 0xFFFFu)
        return reinterpret_cast<int>(m_pWaterInst);

    if ((FieldAt<std::uint16_t>(m_pWaterInst, 10) & 0x2000u) != 0)
        Core::Hook::CallMethod<void>(0x00A47600, this, m_pWaterInst);

    void* phSim = Core::StaticRef<void*>(0x01666884);
    return Core::Hook::CallMethod<int>(0x0069A470, phSim, static_cast<std::uint32_t>(levelIdx), 0);
}

// 0x00CA7E30 — CBoat::UpdateTransformFromPhysics(char* phInstPtr, uint8_t skipUnk)
void CBoat::UpdateTransformFromPhysics(char* phInstPtr, std::uint8_t skipUnk)
{
    CPhysical::UpdateTransformFromPhysics(phInstPtr, skipUnk != 0);
    if (phInstPtr == FieldAt<char*>(this, 0x38))
    {
        if (m_pWaterInst != nullptr)
        {
            using SetLastMatrixFn = void(__thiscall*)(void*, void*);
            GetVtableSlot<SetLastMatrixFn>(m_pWaterInst, 4)(
                m_pWaterInst,
                static_cast<std::uint8_t*>(m_pWaterInst) + 16);

            Core::Hook::CallMethod<void>(
                0x005171A0,
                m_pWaterInst,
                phInstPtr + 16);

            void* phLevel = Core::StaticRef<void*>(0x01666880);
            const std::uint16_t levelIdx = FieldAt<std::uint16_t>(m_pWaterInst, 8);
            Core::Hook::CallMethod<void>(0x006A3960, phLevel, static_cast<std::uint32_t>(levelIdx), 0);
        }
    }
}

// 0x00CA7E90 — CBoat::SetAnchor(char enable, char force)
void CBoat::SetAnchor(char enable, char force)
{
    Core::Hook::CallMethod<void>(0x00CA7E90, this, enable, force);
}

// 0x00CA8070 — CBoat::ProcessCollisionContacts
void CBoat::ProcessCollisionContacts(int contacts, int inst, int /*a4*/, int count)
{
    const auto* contactPtrs = reinterpret_cast<const std::uintptr_t*>(static_cast<std::uintptr_t>(contacts));
    const auto* matrix      = FieldAt<const Mat34*>(this, 0x20);

    for (int i = 0; i < count; ++i)
    {
        const std::uintptr_t contact = contactPtrs[i];
        const std::uintptr_t pair    = *reinterpret_cast<const std::uintptr_t*>(contact + 160);
        const std::uintptr_t instA   = *reinterpret_cast<const std::uintptr_t*>(pair + 52);
        const bool isInstA           = (static_cast<std::uintptr_t>(inst) == instA);

        float nx = *reinterpret_cast<const float*>(contact + 80);
        float ny = *reinterpret_cast<const float*>(contact + 84);
        float nz = *reinterpret_cast<const float*>(contact + 88);
        if (!isInstA)
        {
            nx = -nx;
            ny = -ny;
            nz = -nz;
        }

        const std::uintptr_t otherInst = isInstA
            ? *reinterpret_cast<const std::uintptr_t*>(pair + 56)
            : instA;

        const std::uintptr_t otherEntity = (otherInst != 0)
            ? *reinterpret_cast<const std::uintptr_t*>(otherInst + 12)
            : 0;

        if (otherEntity != 0 &&
            (*reinterpret_cast<const std::uint32_t*>(otherEntity + 40) & 0x3C0u) == 0x40u &&
            m_fTimeOutOfWater < 2.0f &&
            nz > 0.69999999f)
        {
            const float dotUp =
                ((matrix->at.y * ny) + (matrix->at.z * nz)) + (matrix->at.x * nx);
            if (dotUp > 0.69999999f)
            {
                auto& impulseMag = *reinterpret_cast<float*>(contact + 28);
                impulseMag *= 0.25f;
            }
        }
    }
}

// 0x00CA8180 — CBoat::CleanupPhysicsAndAudio()
void CBoat::CleanupPhysicsAndAudio()
{
    CVehicle::CleanupPhysicsAndAudio();
    m_vecProp1Offset[0] = 0.0f;
    m_vecProp1Offset[1] = 0.0f;
    m_vecProp1Offset[2] = 0.0f;
    m_vecProp2Offset[0] = 0.0f;
    m_vecProp2Offset[1] = 0.0f;
    m_vecProp2Offset[2] = 0.0f;
}

// 0x00CA81C0 — CBoat::IsOutOfWaterOrSubmerged()
bool CBoat::IsOutOfWaterOrSubmerged() const
{
    const auto* matrix = FieldAt<const Mat34*>(this, 0x20);
    const float posX   = matrix->pos.x;
    const float posY   = matrix->pos.y;
    const float posZ   = matrix->pos.z;

    float waterZ[3]{};
    const bool hasWater = Core::Hook::Call<std::uint8_t>(
        0x00946870, posX, posY, posZ, waterZ, 0, 0, 0, 6.0f, 20.0f, 0) != 0;

    return hasWater &&
           (posZ - waterZ[0]) > Core::StaticRef<float>(0x00F423F0) &&
           (FieldAt<std::uint32_t>(this, 0x16C) == 0 || FieldAt<float>(this, 0x170) > 0.0f);
}

// 0x00CA8260 — CBoat::CBoat(uint8_t createdBy)
CBoat* CBoat::Ctor(std::uint8_t createdBy)
{
    CVehicle::Ctor(createdBy);

    FieldAt<std::uintptr_t>(this, 0x00) = Core::Rebase(VTABLE_ADDR);
    Core::Hook::CallMethod<void>(0x00CCF370, m_boatSubObj16D0);

    m_nUnk1690        = 0;
    m_fPropAngle      = 0.0f;
    m_fPropWaterDepth = 0.0f;
    m_fRudderAngle    = 0.0f;

    m_nVehicleType = 2u;
    m_nUnk1350     = 2u;

    m_vecProp1Offset[0] = 0.0f;
    m_vecProp1Offset[1] = 0.0f;
    m_vecProp1Offset[2] = 0.0f;
    m_vecProp2Offset[0] = 0.0f;
    m_vecProp2Offset[1] = 0.0f;
    m_vecProp2Offset[2] = 0.0f;

    FieldAt<std::uint8_t>(this, 0xF70)  |= 0x02u;
    FieldAt<std::uint32_t>(this, 0x118) |= 0x05u;
    m_nBoatFlags = static_cast<std::uint8_t>((m_nBoatFlags & 0xF8u) | 0x03u);

    m_nUnk16C0         = 0;
    m_fTimeOutOfWater  = 0.0f;
    m_fUpsideDownTimer = 0.0f;
    FieldAt<std::uint32_t>(this, 0x1314) = 0;
    m_pWaterInst       = nullptr;

    Core::Hook::CallMethod<void>(0x00CCF460, m_boatSubObj16D0, this);

    FieldAt<std::uint8_t>(this, 0xF6D) &= ~0x20u;
    m_nBoatFlags &= 0xC7u;
    m_fSmoothThrottle = 0.0f;

    return this;
}

// 0x00CA8360 — CBoat::AddToPhysicsWorld()
void CBoat::AddToPhysicsWorld()
{
    CPhysical::AddToPhysicsWorld();
    if (m_pWaterInst != nullptr)
    {
        const auto* src = FieldAt<const float*>(this, 0x20);
        auto* dst = static_cast<float*>(m_pWaterInst) + 4;
        std::memcpy(dst, src, 64);
        void* phSim = Core::StaticRef<void*>(0x01666884);
        Core::Hook::CallMethod<void>(0x0069A240, phSim, m_pWaterInst, 0);
        const std::uint16_t levelIdx = FieldAt<std::uint16_t>(m_pWaterInst, 8);
        void* phLevel = Core::StaticRef<void*>(0x01666880);
        auto* states = FieldAt<std::uint8_t*>(phLevel, 0x34);
        if (states)
            states[levelIdx] |= 8u;
    }
    if ((m_nBoatFlags & 4u) != 0)
        SetAnchor(1, 1);
}

// 0x00CA8410 — CBoat::PreRenderBoatParts()
float* CBoat::PreRenderBoatParts()
{
    const float rpm = FieldAt<float>(this, 0x10E4);
    if (rpm > 0.2f)
    {
        const float dir = (FieldAt<std::uint16_t>(this, 0x10E0) != 0) ? 1.0f : -1.0f;
        const float dt  = Core::StaticRef<float>(0x011DDE7C);
        float angle     = (((rpm * dt) * dir) * 50.0f) + m_fPropAngle;
        m_fPropAngle    = angle;

        if (angle > kPi)
            m_fPropAngle = angle - kTwoPi;
        else if (angle < -kPi)
            m_fPropAngle = angle + kTwoPi;
    }

    Core::Hook::CallMethod<void>(0x009CC2A0, this, 13, 2, -m_fRudderAngle, 1, nullptr, 0);
    Core::Hook::CallMethod<void>(0x009CC2A0, this, 14, 2, -m_fRudderAngle, 1, nullptr, 0);
    Core::Hook::CallMethod<void>(0x009CC2A0, this,  9, 1,  m_fPropAngle,   1, m_vecProp1Offset, 0);
    Core::Hook::CallMethod<void>(0x009CC2A0, this, 10, 1, -m_fPropAngle,   1, m_vecProp1Offset, 0);
    Core::Hook::CallMethod<void>(0x009CC2A0, this, 11, 1, -m_fPropAngle,   1, m_vecProp2Offset, 0);
    Core::Hook::CallMethod<void>(0x009CC2A0, this, 12, 1,  m_fPropAngle,   1, m_vecProp2Offset, 0);

    const std::uint32_t statusBits = FieldAt<std::uint32_t>(this, 0x28) & 0x7C00u;
    if (statusBits == 0xC00u)
        return reinterpret_cast<float*>(static_cast<std::uintptr_t>(statusBits));

    const std::uintptr_t modelInfo = GetModelInfoPtr(FieldAt<std::int16_t>(this, 0x2E));
    const std::uintptr_t boneMap   = *reinterpret_cast<const std::uintptr_t*>(modelInfo + 204);

    float* propMatA = nullptr;
    const std::int32_t boneIdxA = *reinterpret_cast<const std::int32_t*>(boneMap + 36);
    if (boneIdxA > -1)
        propMatA = Core::Hook::CallMethod<float*>(0x00447A60, static_cast<CEntity*>(this), boneIdxA);

    float* propMatB = nullptr;
    const std::int32_t boneIdxB = *reinterpret_cast<const std::int32_t*>(boneMap + 44);
    if (boneIdxB > -1)
        propMatB = Core::Hook::CallMethod<float*>(0x00447A60, static_cast<CEntity*>(this), boneIdxB);

    if (propMatA == nullptr && propMatB == nullptr)
        return nullptr;

    int   count = 0;
    float avgX  = 0.0f;
    float avgY  = 0.0f;
    float avgZ  = 0.0f;

    if (propMatA != nullptr)
    {
        avgX = propMatA[12];
        avgY = propMatA[13];
        avgZ = propMatA[14];
        ++count;
    }
    if (propMatB != nullptr)
    {
        avgX += propMatB[12];
        avgY += propMatB[13];
        avgZ += propMatB[14];
        ++count;
    }

    const float invCount = 1.0f / static_cast<float>(count);
    avgX *= invCount;
    avgY *= invCount;
    avgZ *= invCount;

    m_fPropWaterDepth = 0.0f;
    float waterZ      = 0.0f;
    const auto hasWater = Core::Hook::Call<std::uint8_t>(
        0x00946870, avgX, avgY, avgZ, &waterZ, 0, 0, 0, 6.0f, 20.0f, 0);

    if (hasWater != 0 && waterZ > avgZ)
    {
        const auto* mat = reinterpret_cast<const float*>(FieldAt<const Mat34*>(this, 0x20));
        m_fPropWaterDepth = waterZ - avgZ;

        const float dx = avgX - mat[12];
        const float dy = avgY - mat[13];
        const float dz = avgZ - mat[14];

        float localPos[3]{
            (mat[1] * dy + mat[2] * dz) + (mat[0] * dx),
            (mat[5] * dy + mat[6] * dz) + (mat[4] * dx),
            (mat[9] * dy + mat[10] * dz) + (mat[8] * dx)
        };
        return Core::Hook::CallMethod<float*>(
            0x008984B0,
            reinterpret_cast<void*>(Core::Rebase(0x01228910)),
            this,
            localPos);
    }

    return reinterpret_cast<float*>(static_cast<std::uintptr_t>(hasWater));
}

// 0x00CA87B0 — CBoat::PreRender()
int CBoat::PreRender()
{
    using IsHiddenFn = std::uint8_t(__thiscall*)(CBoat*);
    if (GetVtableSlot<IsHiddenFn>(this, 74)(this) == 0)
    {
        PreRenderBoatParts();
        if (Core::StaticRef<int>(0x010D0170) != 1 &&
            Core::StaticRef<HANDLE>(0x010E1984) == INVALID_HANDLE_VALUE &&
            Core::StaticRef<int>(0x00F0E4A0) != 18)
        {
            Core::Hook::CallMethod<void>(0x008B0EE0, static_cast<std::uint8_t*>(static_cast<void*>(this)) + 0x1120);
        }
    }
    return CVehicle::PreRender();
}

// 0x00CA8800 — CBoat::AddBoatLight
int CBoat::AddBoatLight(int boneSlot, float intensity, std::uintptr_t modelInfo)
{
    const std::uintptr_t boneMap = *reinterpret_cast<const std::uintptr_t*>(modelInfo + 204);
    const std::int32_t   boneIdx = *reinterpret_cast<const std::int32_t*>(boneMap + static_cast<std::size_t>(boneSlot) * 4);
    if (boneIdx <= -1)
        return boneIdx;

    const std::uintptr_t boneMat = Core::Hook::CallMethod<std::uintptr_t>(0x00447A60, static_cast<CEntity*>(this), boneIdx);
    const auto* m = reinterpret_cast<const float*>(FieldAt<const Mat34*>(this, 0x20));

    float dir[4]{ -m[8], -m[9], -m[10], 0.0f };
    float tangent[4]{ m[4], m[5], m[6], 0.0f };
    float color[3]{ 1.0f, 1.0f, 0.70000005f };

    const std::uint32_t interiorHash  = FieldAt<std::uint32_t>(this, 0x60);
    const std::uint8_t  interiorIndex = FieldAt<std::uint8_t>(this, 0x40);
    const std::uint32_t lightParam    = Core::StaticRef<std::uint32_t>(0x00F22284);

    return Core::Hook::Call<int>(
        0x008C60E0,
        0,
        0,
        272,
        dir,
        tangent,
        boneMat + 48,
        color,
        intensity * 25.0f,
        0,
        lightParam,
        2.5f,
        0.0f,
        90.0f,
        interiorHash,
        static_cast<int>(interiorIndex),
        0);
}

// 0x00CA8990 — CBoat::ProcessPostPhysicsUpdate()
void CBoat::ProcessPostPhysicsUpdate()
{
    CDynamicEntity::ProcessPostPhysicsUpdate();

    if ((FieldAt<std::uint8_t>(this, 0xF64) & 0x08u) != 0 && CVehicle::ShouldSkipLodOrUpdate())
    {
        const std::uintptr_t modelInfo = GetModelInfoPtr(FieldAt<std::int16_t>(this, 0x2E));
        auto* matrix = FieldAt<Mat34*>(this, 0x20);
        const float distSq = Core::Hook::Call<float>(0x00B1E4C0, &matrix->pos);
        const float fade   = (100.0f - std::sqrt(distSq)) * Core::StaticRef<float>(0x00F423D8);

        if (fade > 0.0f)
        {
            const float clamped = (fade > 1.0f) ? 1.0f : fade;
            AddBoatLight(65, clamped, modelInfo);
            AddBoatLight(66, clamped, modelInfo);
            AddBoatLight(64, clamped, modelInfo);
        }
    }

    CVehicle::ProcessDriverDropWeapon();
}

// 0x00CA8A60 — CBoat::ProcessControlInputs(CPed* driver)
void CBoat::ProcessControlInputs(CPed* driver)
{
    auto* pad = Core::Hook::CallMethod<std::uint8_t*>(0x009BE5D0, driver);

    if (FieldAt<std::uint32_t>(driver, 2688) == 1u || FieldAt<std::uint8_t>(driver, 529) != 0)
    {
        FieldAt<float>(this, 0x10C8) = 0.0f;
        FieldAt<float>(this, 0x10CC) = 0.0f;
        return;
    }

    const float accel    = Core::Hook::Call<float>(0x008348B0, pad + 10520);
    const float brake    = Core::Hook::Call<float>(0x008348B0, pad + 10536);
    const float throttle = accel - brake;

    const bool canDrive =
        (FieldAt<std::uint8_t>(this, 0xF64) & 0x08u) != 0 ||
        (FieldAt<std::uint8_t>(this, 0xF67) & 0x08u) == 0;

    FieldAt<float>(this, 0x10C8) = canDrive ? throttle : 0.0f;
    FieldAt<float>(this, 0x10CC) = 0.0f;

    const float steerLimit = CVehicle::IsObjectFlagSet(pad) ? 1.3f : 1.0f;
    const float steerTarget =
        (static_cast<float>(-Core::Hook::CallMethod<int>(0x00839320, pad)) * steerLimit) * 0.0078125f;

    const int rollRaw = Core::Hook::CallMethod<int>(0x00839330, pad);
    Core::Hook::Call<void>(0x008347C0, rollRaw);

    const float dt = Core::StaticRef<float>(0x011DDE7C);
    const float throttleLerp = std::min(dt * 10.0f, 1.0f);
    m_fSmoothThrottle += (throttle - m_fSmoothThrottle) * throttleLerp;

    const float steerLerp = std::min(dt * 5.0f, 1.0f);
    auto& steerInput = FieldAt<float>(this, 0x10D0);
    steerInput += (steerTarget - steerInput) * steerLerp;

    Core::StaticRef<std::uint32_t>(0x0161924C) = 0;
    steerInput = std::clamp(steerInput, -steerLimit, steerLimit);

    const float steerSq = (steerInput < 0.0f) ? -(steerInput * steerInput) : (steerInput * steerInput);
    const std::uintptr_t handlingPtr = FieldAt<std::uintptr_t>(this, 0xE18);
    FieldAt<float>(this, 0x10D8) = (*reinterpret_cast<const float*>(handlingPtr + 132)) * steerSq;
}

// 0x00CA8C60 — CBoat::ProcessControl()
bool CBoat::ProcessControl()
{
    CVehicle::ProcessLinks();
    CVehicle::UpdateTimer130E();

    if ((FieldAt<std::uint8_t>(this, 0x11A) & 1u) != 0)
    {
        auto& buoyancyForce = FieldAt<float>(this, 0x120);
        if (static_cast<double>(buoyancyForce) > GetArchetypeMass(this) * 7.8400002)
        {
            buoyancyForce = static_cast<float>(
                static_cast<double>(buoyancyForce) - GetArchetypeMass(this) * 0.009800001);
        }
    }

    Core::Hook::CallMethod<void>(0x00CD03B0, m_boatSubObj16D0);
    Core::Hook::CallMethod<void>(0x004466D0, this);
    CVehicle::ProcessControl();

    using VCallVoidFn = void(__thiscall*)(CBoat*);
    GetVtableSlot<VCallVoidFn>(this, 111)(this); // +444
    Core::Hook::CallMethod<void>(0x008B45B0, static_cast<std::uint8_t*>(static_cast<void*>(this)) + 0x1120);
    GetVtableSlot<VCallVoidFn>(this, 107)(this); // +428
    Core::Hook::CallMethod<void>(0x00CFAEE0, this);

    if ((FieldAt<std::uint32_t>(this, 0x28) & 0x7C00u) != 0)
        CVehicle::DecrementUnk133C();
    else
        Core::Hook::CallMethod<void>(0x009CCA40, static_cast<CVehicle*>(this), 1);

    CVehicle::CheckVehicleUprightAndState();
    return true;
}

// 0x00CA8D30 — CBoat::ProcessPhysics(float fTimeStep, int a3, int substepIdx)
int CBoat::ProcessPhysics(float fTimeStep, int a3, int substepIdx)
{
    return Core::Hook::CallMethod<int>(0x00CA8D30, this, fTimeStep, a3, substepIdx);
}

// 0x00CA9540 — CBoat::SyncPhysicsMatrix(uint8_t forceColliderUpdate)
void CBoat::SyncPhysicsMatrix(std::uint8_t forceColliderUpdate)
{
    const bool wasAnchored = (m_nBoatFlags & 4u) != 0;
    if (wasAnchored)
        SetAnchor(0, 0);

    CPhysical::SyncPhysicsMatrix(forceColliderUpdate != 0);

    auto* physInst = FieldAt<char*>(this, 0x38);
    if (physInst != nullptr && m_pWaterInst != nullptr)
    {
        Core::Hook::CallMethod<void>(
            0x005171A0,
            m_pWaterInst,
            physInst + 16);

        if (forceColliderUpdate != 0)
        {
            using SetLastMatrixFn = void(__thiscall*)(void*, void*);
            GetVtableSlot<SetLastMatrixFn>(m_pWaterInst, 4)(
                m_pWaterInst,
                static_cast<std::uint8_t*>(m_pWaterInst) + 16);
        }

        const std::uint16_t levelIdx = FieldAt<std::uint16_t>(m_pWaterInst, 8);
        if (levelIdx != 0xFFFFu)
        {
            void* phLevel = Core::StaticRef<void*>(0x01666880);
            Core::Hook::CallMethod<void>(0x006A3960, phLevel, static_cast<std::uint32_t>(levelIdx), 0);
        }
    }

    if (wasAnchored)
        SetAnchor(1, 0);
}

// 0x00CA95D0 — CBoat::ProcessControlLogic()
void CBoat::ProcessControlLogic()
{
    Core::Hook::CallMethod<void>(0x00CA95D0, this);
}

// 0x00CA9840 — CBoat::BlowUpCar
std::uint32_t CBoat::BlowUpCar(CPed* culprit, int arg4, char createExplosion, int /*a5*/, int a3)
{
    auto& flags2 = FieldAt<std::uint32_t>(this, 0x28);
    const std::uint32_t statusBits = flags2 & 0x7C00u;
    if (statusBits == 0xC00u)
        return statusBits;

    void* netObj = FieldAt<void*>(this, 0x6C);
    if (netObj != nullptr && FieldAt<std::uint8_t>(netObj, 14) != 0)
    {
        CVehicle::ProcessBurningOccupants(culprit, a3);
        CVehicle::RegisterInUnk18A82AC(reinterpret_cast<int>(culprit));

        FieldAt<std::uint32_t>(this, 0x118) |= 0x10000u;
        FieldAt<std::uint32_t>(this, 0x1308) = Core::StaticRef<std::uint32_t>(0x011DDE74);
        flags2 = (flags2 & 0xFFFF83FFu) | 0xC00u;

        CVehicle::ClearUnkFlagsF64_1344();
        FieldAt<std::uint8_t>(this, 0x1112) &= 0xFCu;
        FieldAt<std::uint8_t>(this, 0xF65)  &= ~0x01u;

        return Core::Hook::CallMethod<std::uint32_t>(
            0x00910470, reinterpret_cast<void*>(Core::Rebase(0x013DD760)), this, 0);
    }

    CVector impulse{ 0.0f, 0.0f, 6.5f };
    CPhysical::ApplyImpulseCenter(&impulse);
    CPhysical::SetPhysUnk1E4(reinterpret_cast<CPhysical*>(culprit));

    FieldAt<std::uint32_t>(this, 0x118) |= 0x10000u;
    flags2 = (flags2 & 0xFFFF83FFu) | 0xC00u;
    FieldAt<std::uint32_t>(this, 0x1308) = Core::StaticRef<std::uint32_t>(0x011DDE74);

    using SetHealthFn = void(__thiscall*)(CBoat*, float, int);
    GetVtableSlot<SetHealthFn>(this, 61)(this, 0.0f, 0);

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

    if (createExplosion != 0)
    {
        auto* curMat = FieldAt<Mat34*>(this, 0x20);
        impulse = { curMat->pos.x, curMat->pos.y, curMat->pos.z };
        Core::Hook::CallMethod<void>(0x008B25A0, reinterpret_cast<std::uint8_t*>(this) + 0x1120, &impulse);
        const std::uint8_t isClearAbove = CVehicle::IsClearAbove(&impulse.x);

        Core::Hook::Call<void>(
            0x009609F0,
            this,
            culprit,
            12,
            1.0f,
            &impulse,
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

    Core::Hook::Call<void>(0x00C80240, this, 0);
    Core::Hook::CallMethod<void>(0x00910470, reinterpret_cast<void*>(Core::Rebase(0x013DD760)), this, 0);

    auto* finalMat = FieldAt<Mat34*>(this, 0x20);
    impulse = { 0.0f, 0.0f, 1.0f };
    return Core::Hook::CallMethod<std::uint32_t>(
        0x00A2A640,
        reinterpret_cast<void*>(Core::Rebase(0x0164B030)),
        static_cast<CEntity*>(this),
        &finalMat->pos,
        &impulse,
        0,
        culprit,
        3,
        0,
        0,
        999.0f,
        1.0f,
        0);
}

// 0x00CA9AA0 — CBoat::UpdatePropOffsets
void CBoat::UpdatePropOffsets(std::uintptr_t a2)
{
    if (a2 == 0)
        return;

    const std::uintptr_t modelInfo = GetModelInfoPtr(FieldAt<std::int16_t>(this, 0x2E));
    const auto* boneTable = *reinterpret_cast<const std::int32_t* const*>(modelInfo + 204);

    float outVec4[4]{};
    float tmpVec4[4]{};

    if (boneTable[9] != -1)
    {
        CVehicle::GetBoneWorldPos(9, outVec4);
        const auto* res = Core::Hook::CallMethod<const float*>(
            0x008AF6A0,
            static_cast<std::uint8_t*>(static_cast<void*>(this)) + 0x1130,
            tmpVec4,
            a2,
            outVec4,
            1);
        std::memcpy(m_vecProp1Offset, res, sizeof(m_vecProp1Offset));
    }

    if (boneTable[11] != -1)
    {
        CVehicle::GetBoneWorldPos(11, outVec4);
        const auto* res = Core::Hook::CallMethod<const float*>(
            0x008AF6A0,
            static_cast<std::uint8_t*>(static_cast<void*>(this)) + 0x1130,
            tmpVec4,
            a2,
            outVec4,
            1);
        std::memcpy(m_vecProp2Offset, res, sizeof(m_vecProp2Offset));
    }
}

// 0x00CA9B90 — CBoat::CreateNetObject
void* CBoat::CreateNetObject(int a2, int a3, char a4, char a5, int a6)
{
    void* netObj = nullptr;
    if (void* mgr = Core::Hook::CallMethod<void*>(0x0047E4A0, Core::StaticRef<void*>(0x018A83A8)))
        netObj = Core::Hook::CallMethod<void*>(0x004FD6A0, mgr, this, 7, a2, a3, a4, a5);

    FieldAt<void*>(this, 0x6C) = netObj;
    Core::Hook::CallMethod<void>(0x0049F330, netObj, a6);
    return FieldAt<void*>(this, 0x6C);
}

// 0x00CA9BE0 — CBoat::InitFragAndPhysics()
std::uint8_t CBoat::InitFragAndPhysics()
{
    CVehicle::InitFragAndPhysics();

    const std::uintptr_t modelInfo = GetModelInfoPtr(FieldAt<std::int16_t>(this, 0x2E));
    void* archetype = *reinterpret_cast<void**>(modelInfo + 4);

    if (archetype != nullptr)
    {
        auto* matrix = FieldAt<Mat34*>(this, 0x20);
        void* pool   = Core::StaticRef<void*>(0x01706658);
        auto* raw    = Core::Hook::CallMethod<phInstGta*>(0x0096D520, pool);
        phInstGta* inst = (raw != nullptr) ? raw->Ctor(7) : nullptr;

        Core::Hook::CallMethod<void>(0x00686A20, inst, archetype, matrix);
        m_pWaterInst = inst;
        FieldAt<void*>(inst, 12) = this; // base.m_pUserData
        Core::Hook::CallMethod<void>(0x00686AD0, inst, 64, 1);
        Core::Hook::CallMethod<void>(0x00686AD0, inst,  8, 1);
    }

    if ((m_nBoatFlags & 0x38u) != 0 ||
        (static_cast<float>(Core::Hook::Call<int>(0x00D0D21A)) * 0.000030518509f) > 0.5f)
    {
        m_nBoatFlags = static_cast<std::uint8_t>((m_nBoatFlags & 0xC7u) | 0x08u);
    }
    else
    {
        m_nBoatFlags = static_cast<std::uint8_t>((m_nBoatFlags & 0xC7u) | 0x10u);
    }

    return m_nBoatFlags;
}

// 0x00CA9CB0 — CBoat::FindClosestHandlingPoint
bool CBoat::FindClosestHandlingPoint(const float* worldPos, std::uint64_t* outPoint) const
{
    Mat34 invMat{};
    Core::Hook::CallMethod<void>(0x00513AA0, &invMat, FieldAt<const Mat34*>(this, 0x20));

    const float wx = worldPos[0];
    const float wy = worldPos[1];
    const float wz = worldPos[2];

    const float lx = ((invMat.up.x * wy) + (invMat.at.x * wz) + (invMat.right.x * wx)) + invMat.pos.x;
    const float ly = ((invMat.at.y * wz) + (invMat.right.y * wx) + (invMat.up.y * wy)) + invMat.pos.y;
    const float lz = ((invMat.at.z * wz) + (invMat.up.z * wy) + (invMat.right.z * wx)) + invMat.pos.z;

    const std::uintptr_t handling     = FieldAt<std::uintptr_t>(this, 0xE18);
    const std::uintptr_t boatHandling = *reinterpret_cast<const std::uintptr_t*>(handling + 256);
    const int            pointCount   = *reinterpret_cast<const int*>(boatHandling + 84);
    const auto*          points       = reinterpret_cast<const Vec3Pad*>(boatHandling + 88);

    float bestDistSq = 3.4028235e38f;
    int   bestIdx    = -1;

    for (int i = 0; i < pointCount; ++i)
    {
        const float dx = lx - points[i].x;
        const float dy = ly - points[i].y;
        const float dz = lz - points[i].z;
        const float distSq = ((dz * dz) + (dy * dy)) + (dx * dx);
        if (bestDistSq > distSq)
        {
            bestDistSq = distSq;
            bestIdx    = i;
        }
    }

    if (bestIdx == -1)
        return false;

    std::memcpy(outPoint, &points[bestIdx], sizeof(Vec3Pad));
    return true;
}

// 0x00CA9F60 — CBoat::ScalarDeletingDtor(uint8_t flags)
CBoat* CBoat::ScalarDeletingDtor(std::uint8_t flags)
{
    Dtor();
    if ((flags & 1u) != 0)
        Core::Hook::CallMethod<void>(0x008BE6D0, Core::StaticRef<void*>(0x01619240), this);
    return this;
}

// 0x00CA9FC0 — CBoat::AddWaterWakeEntry
bool CBoat::AddWaterWakeEntry(CEntity*     owner,
                              int          type,
                              const float* startPos,
                              const float* targetPos,
                              float        speed)
{
    auto& entries = Core::StaticRef<CBoatWakeEntry[MAX_WAKE_ENTRIES]>(0x01716550);

    std::size_t slot = 0;
    while (slot < MAX_WAKE_ENTRIES && entries[slot].m_bActive != 0)
        ++slot;

    if (slot == MAX_WAKE_ENTRIES)
        return false;

    CBoatWakeEntry& entry = entries[slot];
    entry.m_nType   = type;
    entry.m_bActive = 1;
    entry.m_bUnk01  = 0;

    std::memcpy(entry.m_vecStartPos, startPos, sizeof(entry.m_vecStartPos));
    std::memcpy(entry.m_vecCurPos,   startPos, sizeof(entry.m_vecCurPos));

    const float dx = targetPos[0] - startPos[0];
    const float dy = targetPos[1] - startPos[1];
    const float dz = targetPos[2] - startPos[2];
    const float lenSq   = ((dx * dx) + (dy * dy)) + (dz * dz);
    const float invLen  = static_cast<float>(Core::Hook::Call<double>(0x005BB1F0, lenSq));

    entry.m_vecVelocity[0] = (dx * invLen) * speed;
    entry.m_vecVelocity[1] = (dy * invLen) * speed;
    entry.m_vecVelocity[2] = (dz * invLen) * speed;

    entry.m_nExpireTimeMs = Core::StaticRef<std::uint32_t>(0x011DDE74) + 1500u;
    entry.m_pOwner        = owner;
    owner->RegisterReference(&entry.m_pOwner);

    return true;
}

void CBoat::InjectHooks()
{
    Core::Hook::Install(0x00CA7CE0, &CBoat::Dtor);
    Core::Hook::Install(0x00CA7D60, &CBoat::IsInWaterOrMoving);
    Core::Hook::Install(0x00CA7D90, &CBoat::SetModelIndex);
    Core::Hook::Install(0x00CA7DE0, &CBoat::RemoveFromPhysicsWorld);
    Core::Hook::Install(0x00CA7E30, &CBoat::UpdateTransformFromPhysics);
    Core::Hook::Install(0x00CA8070, &CBoat::ProcessCollisionContacts);
    Core::Hook::Install(0x00CA8180, &CBoat::CleanupPhysicsAndAudio);
    Core::Hook::Install(0x00CA81C0, &CBoat::IsOutOfWaterOrSubmerged);
    Core::Hook::Install(0x00CA8260, &CBoat::Ctor);
    Core::Hook::Install(0x00CA8360, &CBoat::AddToPhysicsWorld);
    Core::Hook::Install(0x00CA8410, &CBoat::PreRenderBoatParts);
    Core::Hook::Install(0x00CA87B0, &CBoat::PreRender);
    Core::Hook::Install(0x00CA8800, &CBoat::AddBoatLight);
    Core::Hook::Install(0x00CA8990, &CBoat::ProcessPostPhysicsUpdate);
    Core::Hook::Install(0x00CA8A60, &CBoat::ProcessControlInputs);
    Core::Hook::Install(0x00CA8C60, &CBoat::ProcessControl);
    Core::Hook::Install(0x00CA9540, &CBoat::SyncPhysicsMatrix);
    Core::Hook::Install(0x00CA9840, &CBoat::BlowUpCar);
    Core::Hook::Install(0x00CA9AA0, &CBoat::UpdatePropOffsets);
    Core::Hook::Install(0x00CA9B90, &CBoat::CreateNetObject);
    Core::Hook::Install(0x00CA9BE0, &CBoat::InitFragAndPhysics);
    Core::Hook::Install(0x00CA9CB0, &CBoat::FindClosestHandlingPoint);
    Core::Hook::Install(0x00CA9F60, &CBoat::ScalarDeletingDtor);
    Core::Hook::Install(0x00CA9FC0, &CBoat::AddWaterWakeEntry);

    PatchVtableMatches(VTABLE_ADDR, VTABLE_SLOT_COUNT, 0x00CA7CE0, MemberFuncToVoidPtr(&CBoat::Dtor));
    PatchVtableMatches(VTABLE_ADDR, VTABLE_SLOT_COUNT, 0x00CA7DE0, MemberFuncToVoidPtr(&CBoat::RemoveFromPhysicsWorld));
    PatchVtableMatches(VTABLE_ADDR, VTABLE_SLOT_COUNT, 0x00CA8360, MemberFuncToVoidPtr(&CBoat::AddToPhysicsWorld));
    PatchVtableMatches(VTABLE_ADDR, VTABLE_SLOT_COUNT, 0x00CA9F60, MemberFuncToVoidPtr(&CBoat::ScalarDeletingDtor));

    Core::Log::Info("CBoat::InjectHooks installed (vtable 0x00DCA0E4, 24/27 active hooks)");
}
