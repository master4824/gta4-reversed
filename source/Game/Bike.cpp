#include "StdInc.h"

#include "Game/Bike.h"
#include "Game/Automobile.h"
#include "Game/PlayerInfo.h"
#include "Game/Streaming.h"

#include "Core/Hook.h"
#include "Core/LtcgThunk.h"
#include "Core/Log.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace
{
    template <typename Ret, typename... Args>
    Ret CallVTable(void* obj, size_t byteOffset, Args... args)
    {
        auto** vtable = *reinterpret_cast<void***>(obj);
        using Fn = Ret(__thiscall*)(void*, Args...);
        auto fn = reinterpret_cast<Fn>(vtable[byteOffset / sizeof(void*)]);
        return fn(obj, args...);
    }

    template <typename MethodPtr>
    void* MethodToVoidPtr(MethodPtr m) noexcept
    {
        void* p = nullptr;
        static_assert(sizeof(MethodPtr) == sizeof(void*), "Single-inheritance member pointer expected");
        std::memcpy(&p, &m, sizeof(void*));
        return p;
    }

    bool PatchBikeVTableEntry(uintptr_t origGameAddr, void* replacement)
    {
        auto** vtable = reinterpret_cast<void**>(Core::Rebase(CBike::kVTableAddr));
        void* const target = reinterpret_cast<void*>(Core::Rebase(origGameAddr));
        bool patched = false;

        for (size_t slot = 0; slot < CBike::kVTableSlots; ++slot)
        {
            if (vtable[slot] == target)
            {
                DWORD oldProtect = 0;
                if (VirtualProtect(&vtable[slot], sizeof(void*), PAGE_READWRITE, &oldProtect) != 0)
                {
                    vtable[slot] = replacement;
                    VirtualProtect(&vtable[slot], sizeof(void*), oldProtect, &oldProtect);
                    patched = true;
                }
            }
        }
        return patched;
    }

    double CallGameSseUnary(uintptr_t addr, double x)
    {
        using Fn = double(__vectorcall*)(double);
        return reinterpret_cast<Fn>(Core::Rebase(addr))(x);
    }

    struct StaticBoundsPoolHeader
    {
        uint8_t* items;
        int8_t*  flags;
        int32_t  size;
        int32_t  stride;
    };

    uint8_t* GetPoolSlot(const StaticBoundsPoolHeader* pPool, int32_t idx) noexcept
    {
        if (pPool->flags[idx] < 0)
            return nullptr;
        return pPool->items + static_cast<size_t>(idx) * static_cast<size_t>(pPool->stride);
    }

    void __stdcall UpdatePrevForwardDispatch(CBike* self, const Matrix34* pMat, float fTimeStep)
    {
        self->UpdatePrevForward(pMat, fTimeStep);
    }

    __declspec(naked) void UpdatePrevForward_PreserveEcxThunk()
    {
        __asm
        {
            push ecx
            mov  eax, [esp + 12]
            push eax
            mov  eax, [esp + 12]
            push eax
            push ecx
            call UpdatePrevForwardDispatch
            pop  ecx
            ret  8
        }
    }

    void InitPhIntersection(uint8_t* pInter) noexcept
    {
        const uint32_t defX = Core::StaticRef<uint32_t>(0x018A8C50);
        const uint32_t defY = Core::StaticRef<uint32_t>(0x018A8C54);
        const uint32_t defZ = Core::StaticRef<uint32_t>(0x018A8C58);

        *reinterpret_cast<uint32_t*>(pInter + 0x00) = 0;
        *reinterpret_cast<uint32_t*>(pInter + 0x10) = defX;
        *reinterpret_cast<uint32_t*>(pInter + 0x14) = defY;
        *reinterpret_cast<uint32_t*>(pInter + 0x18) = defZ;
        *reinterpret_cast<uint32_t*>(pInter + 0x20) = defX;
        *reinterpret_cast<uint32_t*>(pInter + 0x24) = defY;
        *reinterpret_cast<uint32_t*>(pInter + 0x28) = defZ;
        *reinterpret_cast<uint32_t*>(pInter + 0x30) = defX;
        *reinterpret_cast<uint32_t*>(pInter + 0x34) = defY;
        *reinterpret_cast<uint32_t*>(pInter + 0x38) = defZ;
        *reinterpret_cast<float*>(pInter + 0x40)    = 0.0f;
        *reinterpret_cast<float*>(pInter + 0x44)    = 0.0f;
        *reinterpret_cast<uint32_t*>(pInter + 0x48) = 0;
        *reinterpret_cast<uint16_t*>(pInter + 0x4C) = 0xFFFFu;
        *reinterpret_cast<uint16_t*>(pInter + 0x4E) = 0;
        *reinterpret_cast<uint8_t*>(pInter + 0x50)  = 0;
        *reinterpret_cast<uint16_t*>(pInter + 0x52) = 0;
    }

    void FillEjectionIntersection(uint8_t* pInter, const uint8_t* pPed, const float* pBikeMat) noexcept
    {
        const auto* pedMat = *reinterpret_cast<const float* const*>(pPed + 0x20);
        *reinterpret_cast<uint32_t*>(pInter + 0x00) = *reinterpret_cast<const uint32_t*>(pPed + 0x7C4);
        *reinterpret_cast<float*>(pInter + 0x10)    = pedMat[12];
        *reinterpret_cast<float*>(pInter + 0x14)    = pedMat[13];
        *reinterpret_cast<float*>(pInter + 0x18)    = pedMat[14];
        *reinterpret_cast<float*>(pInter + 0x20)    = pBikeMat[8];
        *reinterpret_cast<float*>(pInter + 0x24)    = pBikeMat[9];
        *reinterpret_cast<float*>(pInter + 0x28)    = pBikeMat[10];
        *reinterpret_cast<float*>(pInter + 0x30)    = pBikeMat[8];
        *reinterpret_cast<float*>(pInter + 0x34)    = pBikeMat[9];
        *reinterpret_cast<float*>(pInter + 0x38)    = pBikeMat[10];
        *reinterpret_cast<float*>(pInter + 0x40)    = 0.0f;
        *reinterpret_cast<float*>(pInter + 0x44)    = 1.0f;
        *reinterpret_cast<uint32_t*>(pInter + 0x48) = 0;
        *reinterpret_cast<uint32_t*>(pInter + 0x4C) = 0;
        *reinterpret_cast<uint8_t*>(pInter + 0x50)  = 1;
        *reinterpret_cast<uint16_t*>(pInter + 0x52) = 0;
    }
} // namespace

// 1. 0x00C03330 — CBike::Dtor
void CBike::Dtor()
{
    BaseField<void*>(0x00) = reinterpret_cast<void*>(Core::Rebase(kVTableAddr));
    for (int32_t i = static_cast<int32_t>(kNumWheels) - 1; i >= 0; --i)
        Core::Hook::CallMethod<void>(0x00B42A30, m_aWheels[i]);
    CVehicle::Dtor();
}

// 2. 0x00C03390 — CBike::GetSubObj1420
void* CBike::GetSubObj1420()
{
    return m_subObj1420;
}

// 3. 0x00C033A0 — CBike::GetRideHeight (vtable slot 105, +0x1A4)
float CBike::GetRideHeight()
{
    return m_fRideHeight;
}

// 4. 0x00C033B0 — CBike::SetModelIndex
int CBike::SetModelIndex(int modelIndex)
{
    CVehicle::SetModelIndex(modelIndex);

    const auto* const* modelInfoPtrs = reinterpret_cast<const uint8_t* const*>(Core::Rebase(0x015F73B0));
    const float rawForkAngle = *reinterpret_cast<const float*>(modelInfoPtrs[modelIndex] + 0xB4);
    const double rad = static_cast<double>(rawForkAngle * Core::StaticRef<float>(0x00EBE128));
    m_fForkRakeValue = static_cast<float>(CallGameSseUnary(0x00D119F8, rad));

    const auto* handling = BaseField<const uint8_t*>(0x0E18);
    BaseField<float>(0x0120) = *reinterpret_cast<const float*>(handling + 0x34);

    return Core::Hook::CallMethod<int>(
        0x00C6E8E0, BasePtr(0x0124), m_aBuoyancyPoints, 4, 4, static_cast<CEntity*>(this), 0);
}

// 5. 0x00C03420 — CBike::SetupWheels
void CBike::SetupWheels()
{
    const int16_t modelIdx = BaseField<int16_t>(0x002E);
    const auto* handling = BaseField<const uint8_t*>(0x0E18);
    const auto* const* modelInfoPtrs = reinterpret_cast<const uint8_t* const*>(Core::Rebase(0x015F73B0));
    const uint8_t* modelInfo = modelInfoPtrs[modelIdx];

    BaseField<void*>(0x0FD0) = m_aWheels;

    const float frontRadius = *reinterpret_cast<const float*>(modelInfo + 0x7C);
    const float frontHalfWidth = *reinterpret_cast<const float*>(handling + 0xCC) * 0.5f;
    Core::Hook::CallMethod<void>(0x00B43260, m_aWheels[1], this, 9, frontRadius, frontHalfWidth, 0x2400u);
    Core::Hook::CallMethod<void>(0x00B42A70, m_aWheels[1], BaseField<float>(0x10D8));

    const auto* handlingRear = BaseField<const uint8_t*>(0x0E18);
    const float rearRadius = *reinterpret_cast<const float*>(modelInfo + 0x80);
    const float rearHalfWidth = *reinterpret_cast<const float*>(handlingRear + 0xD0) * 0.5f;
    Core::Hook::CallMethod<void>(0x00B43260, m_aWheels[0], this, 13, rearRadius, rearHalfWidth, 0x9400u);

    BaseField<int32_t>(0x0FD4) = 2;
    CallVTable<void>(this, 0x160, static_cast<void*>(nullptr));

    float outB = 0.0f;
    CVehicle::GetModelBounds(modelIdx, &m_fRideHeight, &outB, (BaseField<uint8_t>(0x1108) & 7u) != 0u);
}

// 6. 0x00C03510 — CBike::InitFragAndPhysics
int CBike::InitFragAndPhysics()
{
    CVehicle::InitFragAndPhysics();

    const int16_t modelIdx = BaseField<int16_t>(0x002E);
    const auto* const* modelInfoPtrs = reinterpret_cast<const uint8_t* const*>(Core::Rebase(0x015F73B0));
    const auto* boneTable = *reinterpret_cast<const int32_t* const*>(modelInfoPtrs[modelIdx] + 0xCC);
    const int32_t riderBoneId = boneTable[0xA0 / sizeof(int32_t)];

    int result = riderBoneId;
    if (riderBoneId > -1)
    {
        void* fragType = Core::Hook::CallMethod<void*>(0x0051DDD0, BaseField<void*>(0x0E14));
        const int16_t childIdx = Core::Hook::Call<int16_t>(0x00A4B480, fragType, riderBoneId);
        result = static_cast<uint16_t>(childIdx);
        if (childIdx > -1)
            m_nRiderBoundIdx = static_cast<int8_t>(childIdx);
    }
    return result;
}

// 7. 0x00C03560 — CBike::IsMovingAndEligibleForCleanup (ICF-shared with CAutomobile)
bool CBike::IsMovingAndEligibleForCleanup()
{
    if ((BaseField<uint8_t>(0x0024) & 0x1Cu) == 0u
        && (BaseField<uint8_t>(0x0118) & 1u) == 0u
        && CVehicle::CountActiveSubObjFD0() <= 0)
    {
        float velBuf[4] = {};
        const auto* vel = CallVTable<const float*>(this, 0xEC, velBuf);
        if (vel[0] != 0.0f || vel[1] != 0.0f || vel[2] != 0.0f)
            return true;
    }
    return false;
}

// 8. 0x00C035E0 — CBike::SetupDoors
int CBike::SetupDoors()
{
    BaseField<void*>(0x0FD8) = m_aDoors[0];
    Core::Hook::CallMethod<void>(0x00A5DE20, m_aDoors[0], this, 5, 0.0f, -1.5707964f, 0x00100001u);
    const int result = Core::Hook::CallMethod<int>(0x00A5DDD0, BaseField<void*>(0x0FD8));
    BaseField<int32_t>(0x0FDC) = 1;
    return result;
}

// 9. 0x00C03630 — CBike::ProcessPostPhysicsUpdate (ICF-shared with CAutomobile)
void CBike::ProcessPostPhysicsUpdate()
{
    CDynamicEntity::ProcessPostPhysicsUpdate();
    CVehicle::ProcessLightsAndEffects(BaseField<float*>(0x0020), 0);
}

// 10. 0x00C03650 — CBike::TriggerHorn (vtable slot 106, +0x1A8)
uint8_t CBike::TriggerHorn(bool bForce)
{
    const uint16_t alarmTime = BaseField<uint16_t>(0x0F98);
    uint8_t ret = static_cast<uint8_t>(alarmTime);

    if (alarmTime == 0u || alarmTime == 0xFFFFu || (BaseField<uint32_t>(0x0028) & 0x7C00u) == 0x0C00u)
    {
        if (BaseField<uint32_t>(0x133C) == 0u)
        {
            uint8_t& delayCounter = BaseField<uint8_t>(0x1341);
            if (delayCounter == 0u || bForce)
            {
                const int rnd = Core::Hook::Call<int>(0x00D0D21A);
                const uint8_t nextDelay = static_cast<uint8_t>((static_cast<uint8_t>(rnd) & 0x7Fu) - 0x6Au);
                delayCounter = nextDelay;
                if ((nextDelay & 7u) < 4u)
                    BaseField<uint32_t>(0x133C) = 34u;
                auto* pos = BaseField<uint8_t*>(0x0020) + 0x30;
                ret = Core::Hook::Call<uint8_t>(0x00987730, 12, pos, this, 0, 0, 0.0f);
            }
            else
            {
                delayCounter = static_cast<uint8_t>(delayCounter - 1u);
                ret = delayCounter;
            }
        }
    }
    return ret;
}

// 11. 0x00C036E0 — CBike::ProcessAIHorn
void CBike::ProcessAIHorn()
{
    if ((BaseField<uint8_t>(0x0F48) & 5u) != 0u
        && !Core::Hook::CallMethod<bool>(0x00A016B0, this, 1))
    {
        const int rnd = Core::Hook::Call<int>(0x00D0D21A);
        const float prob = static_cast<float>(rnd) * Core::StaticRef<float>(0x00EBE17C);
        if (prob > Core::StaticRef<float>(0x00DCA2A8))
            CallVTable<void>(this, 0x1A8, 0);
    }
}

// 12. 0x00C03730 — CBike::SetOnStand
uint8_t CBike::SetOnStand(bool bOnStand, bool bImmediate)
{
    uint8_t ret = bOnStand ? 1u : 0u;
    m_nBikeFlags ^= static_cast<uint8_t>((m_nBikeFlags ^ (ret << 4)) & 0x10u);

    if (bImmediate)
    {
        if (bOnStand)
        {
            BaseField<float>(0x10D8) = Core::StaticRef<float>(0x00DB3F88);
            m_fLeanAngle             = Core::StaticRef<float>(0x00DB3F80);
            if (BaseField<int32_t>(0x0FDC) > 0)
            {
                void* pDoors = BaseField<void*>(0x0FD8);
                if (pDoors != nullptr)
                    Core::Hook::CallMethod<void>(0x00A5DDD0, pDoors);
            }
        }
        else
        {
            BaseField<float>(0x10D8) = 0.0f;
            m_fLeanAngle             = 0.0f;
        }

        if (CVehicle::FindSubObjFD0(9) != nullptr)
        {
            const float steer = BaseField<float>(0x10D8);
            void* pFrontWheel = CVehicle::FindSubObjFD0(9);
            ret = Core::Hook::CallMethod<uint8_t>(0x00B42A70, pFrontWheel, steer);
        }
    }
    return ret;
}

// 13. 0x00C037D0 — CBike::IsBikeActiveOrLeaning
bool CBike::IsBikeActiveOrLeaning()
{
    bool result = ((m_nBikeFlags & 0x08u) != 0u) || (BaseField<float>(0x10C8) != 0.0f);
    if (BaseField<void*>(0x0FA0) != nullptr)
    {
        const auto* mat = BaseField<const float*>(0x0020);
        if (mat[10] < -0.5f)
            result = true;
    }
    if ((m_nBikeFlags & 0x10u) != 0u && m_fLeanAngle > Core::StaticRef<float>(0x00DB3F80))
        return true;
    return result;
}

// 14. 0x00C03830 — CBike::Ctor
CBike* CBike::Ctor(uint8_t createdBy)
{
    CVehicle::Ctor(createdBy);
    BaseField<void*>(0x00) = reinterpret_cast<void*>(Core::Rebase(kVTableAddr));

    Core::Hook::CallMethod<void>(0x009C5180, m_subObj1420);

    for (size_t i = 0; i < kNumWheels; ++i)
        Core::Hook::CallMethod<void>(0x00B43080, m_aWheels[i]);
    Core::Hook::CallMethod<void>(0x00A5DC70, m_aDoors[0]);

    m_nBikeFlags       &= 0x10u;
    m_nBikeDampingMode  = 1u;
    m_nBikeUnk1350      = 1u;
    m_fUnk148C          = 0.0f;

    SetOnStand(true, true);

    m_fUnk147C       = 0.0f;
    m_fUnk1480       = 0.0f;
    m_fUnk1484       = 0.0f;
    m_fForkRakeValue = 0.0f;
    m_nRiderBoundIdx = -1;
    m_fRideHeight    = 0.0f;
    m_fUnk1478       = 1.0f;

    BaseField<uint8_t>(0x0F65)  &= 0xC3u;
    BaseField<uint8_t>(0x0F70)  &= static_cast<uint8_t>(~0x02u);
    BaseField<uint32_t>(0x0E88)  = Core::StaticRef<uint32_t>(0x011DDE74);

    m_vUnk1440.x        = 0.0f;
    m_vUnk1440.y        = 0.0f;
    m_vUnk1440.z        = 0.0f;
    m_fGroundSlopeAngle = 0.0f;
    m_fLeanAngle        = 0.0f;
    m_fUnk1458          = 0.0f;

    const auto* defaultFwd = reinterpret_cast<const float*>(Core::Rebase(0x0108A320));
    m_vPrevForward.x = defaultFwd[0];
    m_vPrevForward.y = defaultFwd[1];
    m_vPrevForward.z = defaultFwd[2];

    m_fForwardBlend   = 0.0f;
    m_fSubmergedTimer = 0.0f;
    return this;
}

// 15. 0x00C03990 — CBike::UpdateDamageBoneTable
int CBike::UpdateDamageBoneTable()
{
    CVehicle::UpdateDamageBoneTable();

    auto* fragInst  = BaseField<uint8_t*>(0x0E14);
    auto* archetype = *reinterpret_cast<uint8_t**>(fragInst + 0x04);
    auto* bound     = *reinterpret_cast<uint8_t**>(archetype + 0x0C);

    if (m_nRiderBoundIdx > -1)
    {
        auto* typeAndIncFlags = *reinterpret_cast<uint32_t**>(bound + 0x94);
        if (typeAndIncFlags != nullptr)
            typeAndIncFlags[static_cast<size_t>(m_nRiderBoundIdx) * 2u + 1u] = 0u;
    }

    auto* comVec = BaseField<uint8_t*>(0x0E18) + 0x20;
    return Core::Hook::CallMethod<int>(0x00684FC0, bound, comVec);
}

// 16. 0x00C039E0 — CBike::UpdateWheelBounds (vtable slot 88, +0x160)
void CBike::UpdateWheelBounds(void* pArg)
{
    float minX = 0.0f, minY = 0.0f, minZ = 0.0f;
    float maxX = 0.0f, maxY = 0.0f, maxZ = 0.0f;

    const int32_t numWheelsInit = BaseField<int32_t>(0x0FD4);
    for (int32_t i = 0; i < numWheelsInit; ++i)
    {
        uint8_t* pWheel = GetWheelPtr(i);
        Core::Hook::CallMethod<void>(0x00B433E0, pWheel, static_cast<CVehicle*>(this), pArg, 1);

        pWheel = GetWheelPtr(i);
        const float ax = *reinterpret_cast<const float*>(pWheel + 0x50);
        const float ay = *reinterpret_cast<const float*>(pWheel + 0x54);
        const float az = *reinterpret_cast<const float*>(pWheel + 0x58);
        const float bx = *reinterpret_cast<const float*>(pWheel + 0x60);
        const float by = *reinterpret_cast<const float*>(pWheel + 0x64);
        const float bz = *reinterpret_cast<const float*>(pWheel + 0x68);

        if (ax > maxX) maxX = ax;
        if (ay > maxY) maxY = ay;
        if (az > maxZ) maxZ = az;
        if (ax < minX) minX = ax;
        if (ay < minY) minY = ay;
        if (az < minZ) minZ = az;
        if (bx > maxX) maxX = bx;
        if (by > maxY) maxY = by;
        if (bz > maxZ) maxZ = bz;
        if (bx < minX) minX = bx;
        if (by < minY) minY = by;
        if (bz < minZ) minZ = bz;

        if (i + 1 >= BaseField<int32_t>(0x0FD4))
            break;
    }

    m_vWheelBoundsCenter.x = (minX + maxX) * 0.5f;
    m_vWheelBoundsCenter.y = (minY + maxY) * 0.5f;
    m_vWheelBoundsCenter.z = (minZ + maxZ) * 0.5f;
    m_vWheelBoundsCenter.w = 0.0f;

    const float scale = Core::StaticRef<float>(0x00F3F214);
    const float extX = (maxX - m_vWheelBoundsCenter.x) * scale;
    const float extY = (maxY - m_vWheelBoundsCenter.y) * scale;
    const float extZ = (maxZ - m_vWheelBoundsCenter.z) * scale;

    m_vWheelBoundsExtents.x = extX;
    m_vWheelBoundsExtents.y = extY;
    m_vWheelBoundsExtents.z = extZ;
    m_vWheelBoundsExtents.w = 0.0f;

    m_fWheelBoundsRadius = std::sqrt(extZ * extZ + extX * extX + extY * extY);
}

// 17. 0x00C03DD0 — CBike::ProcessWheelCollisions (vtable slot 58, +0xE8)
int CBike::ProcessWheelCollisions(float* pMat)
{
    const bool isClone = CallVTable<bool>(this, 0x128);
    int result = 0;

    if (Core::StaticRef<uint8_t>(0x00F3C2BC) != 0u && !isClone)
    {
        uint8_t* pWheel0 = GetWheelPtr(0);
        if (*reinterpret_cast<const int16_t*>(pWheel0 + 0x04) > 0)
        {
            const int32_t numWheels = BaseField<int32_t>(0x0FD4);
            for (int32_t i = 0; i < numWheels; ++i)
                result = Core::Hook::CallMethod<int>(0x00B44120, GetWheelPtr(i), this);
            return result;
        }
    }

    uint32_t& initGuard = Core::StaticRef<uint32_t>(0x016D6DF0);
    if ((initGuard & 1u) == 0u)
        initGuard |= 1u;
    if ((initGuard & 2u) == 0u)
    {
        initGuard |= 2u;
        auto* inters = reinterpret_cast<uint8_t*>(Core::Rebase(0x016D6D30));
        for (int i = 0; i < 2; ++i)
            InitPhIntersection(inters + static_cast<size_t>(i) * 0x60u);
    }

    auto** segPtrs   = reinterpret_cast<uint8_t**>(Core::Rebase(0x016D6CE8));
    auto** interPtrs = reinterpret_cast<uint8_t**>(Core::Rebase(0x016D6CE0));
    auto*  segs      = reinterpret_cast<uint8_t*>(Core::Rebase(0x016D6CF0));
    auto*  inters    = reinterpret_cast<uint8_t*>(Core::Rebase(0x016D6D30));

    const int32_t numWheels = BaseField<int32_t>(0x0FD4);
    for (int32_t i = 0; i < numWheels; ++i)
    {
        segPtrs[i]   = segs + static_cast<size_t>(i) * 0x20u;
        interPtrs[i] = inters + static_cast<size_t>(i) * 0x60u;
        *reinterpret_cast<uint32_t*>(interPtrs[i]) = 0u;
    }

    for (int32_t i = 0; i < numWheels; ++i)
        Core::Hook::CallMethod<void>(0x00B43A60, GetWheelPtr(i), pMat, segs + static_cast<size_t>(i) * 0x20u);

    if (CallVTable<bool>(this, 0x128)
        && BaseField<uint16_t>(0x0E34) == 0xFFFFu
        && !CallVTable<bool>(this, 0x134, 1, 0, 0))
    {
        CallVTable<void>(this, 0xDC);
    }

    if (CallVTable<bool>(this, 0x128))
    {
        const auto* matPtr = BaseField<const float*>(0x0020);
        result = Core::Hook::Call<int>(
            0x00CC4460, matPtr + 12, BasePtr(0x0E24), 14, inters, segs, BaseField<int32_t>(0x0FD4), matPtr[10]);
    }
    else if (Core::StaticRef<uint8_t>(0x016D6CDC) != 0u)
    {
        const float cx = m_vWheelBoundsCenter.x;
        const float cy = m_vWheelBoundsCenter.y;
        const float cz = m_vWheelBoundsCenter.z;

        float worldCenter[4] = {};
        worldCenter[0] = pMat[4] * cy + pMat[8] * cz + pMat[0] * cx + pMat[12];
        worldCenter[1] = pMat[5] * cy + pMat[9] * cz + pMat[1] * cx + pMat[13];
        worldCenter[2] = pMat[6] * cy + pMat[10] * cz + pMat[2] * cx + pMat[14];

        float boxMat[16] = {};
        boxMat[0]  = pMat[0];  boxMat[1]  = pMat[1];  boxMat[2]  = pMat[2];
        boxMat[4]  = pMat[4];  boxMat[5]  = pMat[5];  boxMat[6]  = pMat[6];
        boxMat[8]  = pMat[8];  boxMat[9]  = pMat[9];  boxMat[10] = pMat[10];
        boxMat[12] = m_vWheelBoundsExtents.x;
        boxMat[13] = m_vWheelBoundsExtents.y;
        boxMat[14] = m_vWheelBoundsExtents.z;
        boxMat[15] = m_vWheelBoundsExtents.w;

        void* phSim = Core::StaticRef<void*>(0x01666880);
        result = Core::Hook::CallMethod<int>(
            0x006A70E0, phSim, BaseField<int32_t>(0x0FD4), segPtrs, worldCenter,
            m_fWheelBoundsRadius, boxMat, interPtrs, BaseField<void*>(0x0038), 142, -1, 7, 0);
    }
    else
    {
        void* phSim = Core::StaticRef<void*>(0x01666880);
        const int32_t n = BaseField<int32_t>(0x0FD4);
        for (int32_t i = 0; i < n; ++i)
        {
            Core::Hook::CallMethod<void>(
                0x006A6FC0, phSim, segs + static_cast<size_t>(i) * 0x20u,
                inters + static_cast<size_t>(i) * 0x60u, BaseField<void*>(0x0038), 142, -1, 7, 1, 0);
            result = i + 1;
        }
    }

    const int32_t nAfter = BaseField<int32_t>(0x0FD4);
    for (int32_t i = 0; i < nAfter; ++i)
        result = Core::Hook::CallMethod<int>(0x00B43BB0, GetWheelPtr(i), this, pMat, inters + static_cast<size_t>(i) * 0x60u);

    if (Core::StaticRef<uint8_t>(0x011DC82B) != 0u && CallVTable<bool>(this, 0x128))
        result = CallVTable<int>(this, 0x150, inters);

    BaseField<uint8_t>(0x0F66) |= 0x40u;
    return result;
}

// 18. 0x00C042A0 — CBike::UpdatePrevForward
void CBike::UpdatePrevForward(const Matrix34* pMat, float fTimeStep)
{
    const auto* m = reinterpret_cast<const float*>(pMat);
    if (std::fabs(m[6]) >= Core::StaticRef<float>(0x00DB3FFC))
    {
        m_fForwardBlend = 1.0f;
        return;
    }

    if (fTimeStep < 0.0f)
        m_fForwardBlend = 0.0f;
    else
        m_fForwardBlend = std::clamp(m_fForwardBlend - fTimeStep * Core::StaticRef<float>(0x00DB3FF8), 0.0f, 1.0f);

    const auto* driver = BaseField<const uint8_t*>(0x0FA0);
    const bool driverSpecial = (driver != nullptr) && ((*reinterpret_cast<const uint32_t*>(driver + 0x264) & 6u) == 2u);

    const auto* entityMat = BaseField<const float*>(0x0020);
    float fwdX = entityMat[4];
    float fwdY = entityMat[5];
    float fwdZ = entityMat[6];

    if (m[10] < 0.0f && !driverSpecial && (m_nBikeFlags & 0x18u) == 0u)
    {
        fwdX = -fwdX; fwdY = -fwdY; fwdZ = -fwdZ;
    }

    const float blend = m_fForwardBlend;
    const float invBlend = 1.0f - blend;
    m_vPrevForward.x = m_vPrevForward.x * blend + fwdX * invBlend;
    m_vPrevForward.y = m_vPrevForward.y * blend + fwdY * invBlend;
    m_vPrevForward.z = m_vPrevForward.z * blend + fwdZ * invBlend;
}

// 19. 0x00C04440 — CBike::ProcessPitchAndWheeliePhysics
void CBike::ProcessPitchAndWheeliePhysics(float fTimeStep, float* pOutLeanY)
{
    (void)fTimeStep;
    const auto* worldUp = reinterpret_cast<const float*>(Core::Rebase(0x0108A330));
    bool bMoving = false;
    float speedScale = 0.0f;

    float velBuf[4] = {};
    const auto* vel = CallVTable<const float*>(this, 0xEC, velBuf);
    if (vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2] > 1.0f)
    {
        bMoving = true;
        const auto* vel2 = CallVTable<const float*>(this, 0xEC, velBuf);
        const float speedSq = vel2[0] * vel2[0] + vel2[1] * vel2[1] + vel2[2] * vel2[2];
        if (speedSq > 100.0f)
            speedScale = 1.0f;
        else
        {
            const auto* vel3 = CallVTable<const float*>(this, 0xEC, velBuf);
            speedScale = std::sqrt(vel3[0] * vel3[0] + vel3[1] * vel3[1] + vel3[2] * vel3[2]) * 0.1f;
        }

        const auto* mat = BaseField<const float*>(0x0020);
        float leanInput = m_fPitchLeanInput;
        CVector turnSpeed{};
        CPhysical::GetTurnSpeed(&turnSpeed);
        const auto* ts = reinterpret_cast<const float*>(&turnSpeed);
        const float pitchRate = (ts[2] * mat[2] + ts[1] * mat[1] + ts[0] * mat[0]) * 0.2f;

        if (leanInput < 0.0f)
        {
            if (pitchRate < 0.0f)
                leanInput = (leanInput - pitchRate <= 0.0f) ? (leanInput - pitchRate) : 0.0f;
            void* phArch = CEntity::GetPhArchetype();
            const auto* angInertia = CallVTable<const float*>(phArch, 0x2C);
            const auto* bikeHandling = *reinterpret_cast<const float* const*>(BaseField<const uint8_t*>(0x0E18) + 0xF8);

            const float torqueMag = (bikeHandling[1] * angInertia[0]) * leanInput * speedScale;
            const auto* m = BaseField<const float*>(0x0020);
            const float torque[3] = { m[0] * torqueMag, m[1] * torqueMag, m[2] * torqueMag };
            CVehicle::AddVehUnk10B0(torque);

            if ((GetWheelPtr(1)[0x164] & 1u) != 0u)
            {
                const float lift = torqueMag * -0.5f;
                const float force[3] = { lift * worldUp[0], lift * worldUp[1], lift * worldUp[2] };
                CVehicle::AddVehUnk10A0(force);
            }
        }
        else
        {
            if (pitchRate > 0.0f)
                leanInput = (leanInput - pitchRate >= 0.0f) ? (leanInput - pitchRate) : 0.0f;
            void* phArch = CEntity::GetPhArchetype();
            const auto* angInertia = CallVTable<const float*>(phArch, 0x2C);
            const auto* bikeHandling = *reinterpret_cast<const float* const*>(BaseField<const uint8_t*>(0x0E18) + 0xF8);

            const float torqueMag = (bikeHandling[3] * angInertia[0]) * leanInput * speedScale;
            const auto* m = BaseField<const float*>(0x0020);
            const float torque[3] = { m[0] * torqueMag, m[1] * torqueMag, m[2] * torqueMag };
            CVehicle::AddVehUnk10B0(torque);

            if ((GetWheelPtr(0)[0x164] & 1u) != 0u)
            {
                const float lift = torqueMag * 0.5f;
                const float force[3] = { lift * worldUp[0], lift * worldUp[1], lift * worldUp[2] };
                CVehicle::AddVehUnk10A0(force);
            }
        }
    }

    auto* driver = BaseField<uint8_t*>(0x0FA0);
    if (driver == nullptr || driver[0x218] != 0u || driver[0x219] == 0u)
        return;

    void* pad = Core::Hook::CallMethod<void*>(0x009BE5D0, driver);
    const float steerInput = Core::Hook::CallMethod<float>(0x00839110, pad);
    void* leanCtrl = Core::Hook::CallMethod<void*>(0x00839330, pad);
    *pOutLeanY = -Core::Hook::Call<float>(0x008347C0, leanCtrl);

    const float clampedSteer = std::clamp(steerInput, -0.4f, 0.4f);
    leanCtrl = Core::Hook::CallMethod<void*>(0x00839330, pad);
    *pOutLeanY = -Core::Hook::Call<float>(0x008347C0, leanCtrl);
    if (!bMoving)
        *pOutLeanY = 0.0f;

    const auto* bikeHandling = *reinterpret_cast<const float* const*>(BaseField<const uint8_t*>(0x0E18) + 0xF8);
    const bool rearTouch  = (GetWheelPtr(0)[0x164] & 1u) != 0u;
    const bool frontTouch = (GetWheelPtr(1)[0x164] & 1u) != 0u;
    float inertiaBuf[4] = {};

    if (rearTouch && !frontTouch && bMoving)
    {
        const auto* inertia = Core::Hook::CallMethod<const float*>(0x008B83C0, this, inertiaBuf);
        const float yawMag = inertia[2] * bikeHandling[13] * clampedSteer;
        const float yawTorque[3] = { yawMag * worldUp[0], yawMag * worldUp[1], yawMag * worldUp[2] };
        CVehicle::AddVehUnk10B0(yawTorque);

        const auto* m = BaseField<const float*>(0x0020);
        const float pitchErr = static_cast<float>(std::asin(static_cast<double>(m[6]))) - bikeHandling[11];
        float balance = (pitchErr > 0.05f) ? -std::clamp((pitchErr - 0.05f) * 2.2222223f, 0.0f, 1.0f) : 0.0f;

        const auto* inertia2 = Core::Hook::CallMethod<const float*>(0x008B83C0, this, inertiaBuf);
        const auto* m2 = BaseField<const float*>(0x0020);
        const float pitchMag = bikeHandling[14] * inertia2[0] * balance * speedScale;
        const float pitchTorque[3] = { m2[0] * pitchMag, m2[1] * pitchMag, m2[2] * pitchMag };
        CVehicle::AddVehUnk10B0(pitchTorque);
        return;
    }

    if (frontTouch && !rearTouch && bMoving)
    {
        const auto* inertia = Core::Hook::CallMethod<const float*>(0x008B83C0, this, inertiaBuf);
        const float yawMag = inertia[2] * bikeHandling[13] * clampedSteer * 0.5f;
        const float yawTorque[3] = { yawMag * worldUp[0], yawMag * worldUp[1], yawMag * worldUp[2] };
        CVehicle::AddVehUnk10B0(yawTorque);

        const auto* m = BaseField<const float*>(0x0020);
        const auto* curVel = CallVTable<const float*>(this, 0xEC, inertiaBuf);
        const float latVel = curVel[2] * m[2] + curVel[1] * m[1] + curVel[0] * m[0];
        const float absLatVel = Core::Hook::Call<float>(0x00424C00, latVel);

        if (absLatVel > 0.001f && BaseField<float>(0x10CC) > 0.0f)
        {
            const float signedSqrt = (latVel > 0.0f) ? std::sqrt(latVel) : -std::sqrt(absLatVel);
            const auto* inertia2 = Core::Hook::CallMethod<const float*>(0x008B83C0, this, inertiaBuf);
            const float stabMag = inertia2[2] * signedSqrt * -5.0f;
            const float stabTorque[3] = { stabMag * worldUp[0], stabMag * worldUp[1], stabMag * worldUp[2] };
            CVehicle::AddVehUnk10B0(stabTorque);
        }

        const auto* m2 = BaseField<const float*>(0x0020);
        const float pitchErr = static_cast<float>(std::asin(static_cast<double>(m2[6]))) - bikeHandling[12];
        float balance = (pitchErr < -0.05f) ? std::clamp((-pitchErr - 0.05f) * 2.2222223f, 0.0f, 1.0f) : 0.0f;

        const auto* inertia3 = Core::Hook::CallMethod<const float*>(0x008B83C0, this, inertiaBuf);
        const auto* m3 = BaseField<const float*>(0x0020);
        const float pitchMag = bikeHandling[15] * inertia3[0] * balance * speedScale;
        const float pitchTorque[3] = { m3[0] * pitchMag, m3[1] * pitchMag, m3[2] * pitchMag };
        CVehicle::AddVehUnk10B0(pitchTorque);
        return;
    }

    if (!rearTouch && !frontTouch)
    {
        const auto* upAxis = BaseField<const float*>(0x0020) + 8;
        const auto* inertia = Core::Hook::CallMethod<const float*>(0x008B83C0, this, inertiaBuf);
        const float airMag = inertia[2] * bikeHandling[10] * steerInput;
        const float airTorque[3] = { upAxis[0] * airMag, upAxis[1] * airMag, upAxis[2] * airMag };
        CVehicle::AddVehUnk10B0(airTorque);
        return;
    }

    if (BaseField<float>(0x10C8) > 0.89999998f && BaseField<float>(0x10CC) > 0.89999998f)
    {
        const int8_t flagsF64 = BaseField<int8_t>(0x0F64);
        if (flagsF64 >= 0 && (flagsF64 & 8) != 0)
        {
            const auto* upAxis = BaseField<const float*>(0x0020) + 8;
            CVector turnSpd{};
            CVector* pTurnSpd = CPhysical::GetTurnSpeed(&turnSpd);
            const float yawRate = Core::Hook::Call<float>(0x00458850, pTurnSpd, upAxis);

            if ((yawRate < 1.0f && steerInput < 0.0f) || (yawRate > -1.0f && steerInput > 0.0f))
            {
                const auto* upAxis2 = BaseField<const float*>(0x0020) + 8;
                const auto* inertia = Core::Hook::CallMethod<const float*>(0x008B83C0, this, inertiaBuf);
                const float burnoutMult = *reinterpret_cast<const float*>(BaseField<const uint8_t*>(0x0E18) + 0x8C);
                const float spinMag = inertia[2] * burnoutMult * steerInput * -2.5f;
                const float spinTorque[3] = { upAxis2[0] * spinMag, upAxis2[1] * spinMag, upAxis2[2] * spinMag };
                CVehicle::AddVehUnk10B0(spinTorque);
            }
        }
    }
}

// 20. 0x00C04D70 — CBike::UpdateRiderLean
void CBike::UpdateRiderLean()
{
    if (BaseField<void*>(0x0FA0) == nullptr)
    {
        m_fRiderLean = 0.0f;
        return;
    }

    const float dt = Core::StaticRef<float>(0x011DDE7C);
    const float alpha = static_cast<float>(std::pow(Core::StaticRef<double>(0x00DB4228), static_cast<double>(dt)));
    const auto* handling = BaseField<const uint8_t*>(0x0E18);
    const float steerMult = *reinterpret_cast<const float*>(handling + 0x88);
    const auto* bikeHandling = *reinterpret_cast<const float* const*>(handling + 0xF8);

    const float target = std::clamp(
        steerMult * BaseField<float>(0x10D8) * 0.75f - bikeHandling[6] * m_fLeanAngle * 0.75f, -1.0f, 1.0f);
    m_fRiderLean = (1.0f - alpha) * target + m_fRiderLean * alpha;
}

// 21. 0x00C04E30 — CBike::PreRender
int CBike::PreRender()
{
    if (!CallVTable<bool>(this, 0x128)
        && Core::StaticRef<int32_t>(0x010D0170) != 1
        && Core::StaticRef<intptr_t>(0x010E1984) == -1
        && Core::StaticRef<int32_t>(0x00F0E4A0) != 18)
    {
        const auto* fwdAxis = BaseField<const float*>(0x0020) + 4;
        float velBuf[4] = {};
        const auto* vel = CallVTable<const float*>(this, 0xEC, velBuf);

        if ((BaseField<uint32_t>(0x0024) & 0x40000u) == 0u
            && (BaseField<uint8_t>(0x0F64) & 0x08u) != 0u
            && (*reinterpret_cast<const uint32_t*>(BaseField<const uint8_t*>(0x0E18) + 0xEC) & 0x1000u) == 0u
            && (vel[2] * fwdAxis[2] + vel[1] * fwdAxis[1] + vel[0] * fwdAxis[0]) < 130.0f
            && (BaseField<uint8_t>(0x0F67) & 0x08u) == 0u
            && (BaseField<uint8_t>(0x0F6B) & 0x02u) == 0u)
        {
            Core::Hook::CallMethod<void>(0x00C79ED0, reinterpret_cast<void*>(Core::Rebase(0x01706EB0)), this);
        }

        Core::Hook::CallMethod<void>(0x008B0EE0, BasePtr(0x1120));

        const int32_t numWheels = BaseField<int32_t>(0x0FD4);
        for (int32_t i = 0; i < numWheels; ++i)
            Core::Hook::CallMethod<void>(0x00B4B9C0, GetWheelPtr(i), this, i);
    }

    const int32_t numWheelsRender = BaseField<int32_t>(0x0FD4);
    for (int32_t i = 0; i < numWheelsRender; ++i)
        Core::Hook::CallMethod<void>(0x00B4A700, GetWheelPtr(i), this);

    auto getSkeleton = [this]() -> uint8_t* {
        void* pObj = CallVTable<void*>(this, 0xA0);
        if (pObj != nullptr)
            return CallVTable<uint8_t*>(pObj, 0xE0);
        return BaseField<uint8_t*>(0x0100);
    };

    uint8_t* pSkel = getSkeleton();
    if (pSkel != nullptr)
    {
        pSkel = getSkeleton();
        auto* pFrontWheel = reinterpret_cast<uint8_t*>(CVehicle::FindSubObjFD0(9));
        const int16_t modelIdx = BaseField<int16_t>(0x002E);
        const auto* const* modelInfoPtrs = reinterpret_cast<const uint8_t* const*>(Core::Rebase(0x015F73B0));
        const auto* boneIds = *reinterpret_cast<const int32_t* const*>(modelInfoPtrs[modelIdx] + 0xCC);
        auto* boneArray = **reinterpret_cast<uint8_t***>(pSkel + 0x04);
        auto* localMats = *reinterpret_cast<uint8_t**>(pSkel + 0x0C);

        uint8_t* forkBone = *reinterpret_cast<uint8_t**>(boneArray + static_cast<size_t>(boneIds[9]) * 0xE0u + 0x10u);
        const float frontDisp = Core::Hook::CallMethod<float>(0x00B48F60, pFrontWheel)
                              - *reinterpret_cast<const float*>(pFrontWheel + 0x20);

        float forkSlide = frontDisp;
        const int32_t handleBoneId = boneIds[15];
        if (handleBoneId != -1)
        {
            uint8_t* handleBone = boneArray + static_cast<size_t>(handleBoneId) * 0xE0u;
            if (handleBone != nullptr && handleBone != forkBone)
            {
                const uint16_t handleIdx = *reinterpret_cast<const uint16_t*>(handleBone + 0x14);
                auto* handleMat = reinterpret_cast<float*>(localMats + static_cast<size_t>(handleIdx) * 80u);
                Core::Hook::CallMethod<void>(0x005BE050, handleMat, handleBone + 0x40);
                if (handleMat[10] > 0.0f)
                    forkSlide = frontDisp / handleMat[10];
            }
        }

        const uint16_t forkIdx = *reinterpret_cast<const uint16_t*>(forkBone + 0x14);
        auto* forkMat = reinterpret_cast<float*>(localMats + static_cast<size_t>(forkIdx) * 80u);
        forkMat[12] = *reinterpret_cast<const float*>(forkBone + 0x20) + forkMat[8]  * forkSlide;
        forkMat[13] = *reinterpret_cast<const float*>(forkBone + 0x24) + forkMat[9]  * forkSlide;
        forkMat[14] = *reinterpret_cast<const float*>(forkBone + 0x28) + forkMat[10] * forkSlide;
        forkMat[15] = *reinterpret_cast<const float*>(forkBone + 0x2C);

        auto* pRearWheel = reinterpret_cast<uint8_t*>(CVehicle::FindSubObjFD0(13));
        uint8_t* rearWheelBone = boneArray + static_cast<size_t>(boneIds[13]) * 0xE0u;
        uint8_t* swingarmBone  = *reinterpret_cast<uint8_t**>(rearWheelBone + 0x10);
        const uint16_t swingarmIdx = *reinterpret_cast<const uint16_t*>(swingarmBone + 0x14);
        auto* swingMat = reinterpret_cast<float*>(localMats + static_cast<size_t>(swingarmIdx) * 80u);

        if (swingarmIdx == 0u)
        {
            const float frontProbeY = *reinterpret_cast<const float*>(pFrontWheel + 0x64);
            (void)Core::Hook::CallMethod<float>(0x00B48F60, pFrontWheel);
            const float rearDisp = Core::Hook::CallMethod<float>(0x00B48F60, pRearWheel)
                                 - *reinterpret_cast<const float*>(pRearWheel + 0x20);
            const float dx = frontProbeY - *reinterpret_cast<const float*>(rearWheelBone + 0x24);
            const float angle = static_cast<float>(std::atan2(static_cast<double>(rearDisp), static_cast<double>(dx)));

            swingMat[12] = *reinterpret_cast<const float*>(swingarmBone + 0x20);
            swingMat[13] = *reinterpret_cast<const float*>(swingarmBone + 0x24);
            swingMat[14] = *reinterpret_cast<const float*>(swingarmBone + 0x28);
            swingMat[15] = *reinterpret_cast<const float*>(swingarmBone + 0x2C);

            swingMat[0] = 1.0f; swingMat[1] = 0.0f; swingMat[2]  = 0.0f;
            swingMat[4] = 0.0f; swingMat[5] = 1.0f; swingMat[6]  = 0.0f;
            swingMat[8] = 0.0f; swingMat[9] = 0.0f; swingMat[10] = 1.0f;

            const float negAngle = -angle;
            const float c = static_cast<float>(std::cos(static_cast<double>(negAngle)));
            const float s = static_cast<float>(std::sin(static_cast<double>(negAngle)));
            const float b0 = swingMat[4], b1 = swingMat[5], b2 = swingMat[6];
            const float c0 = swingMat[8], c1 = swingMat[9], c2 = swingMat[10];

            swingMat[4]  = b0 * c + c0 * s;
            swingMat[5]  = b1 * c + c1 * s;
            swingMat[6]  = b2 * c + c2 * s;
            swingMat[8]  = c0 * c - b0 * s;
            swingMat[9]  = c1 * c - b1 * s;
            swingMat[10] = c2 * c - b2 * s;
            swingMat[14] += static_cast<float>(std::sin(static_cast<double>(angle))) * frontProbeY;
        }
        else
        {
            const float rearDisp = Core::Hook::CallMethod<float>(0x00B48F60, pRearWheel)
                                 - *reinterpret_cast<const float*>(pRearWheel + 0x20);
            const float bx = *reinterpret_cast<const float*>(rearWheelBone + 0x20);
            const float by = *reinterpret_cast<const float*>(rearWheelBone + 0x24);
            const float bz = *reinterpret_cast<const float*>(rearWheelBone + 0x28);
            const float armLen = std::sqrt(bx * bx + by * by + bz * bz);
            const float ratio = std::clamp(rearDisp / armLen, -1.0f, 1.0f);

            Core::Hook::CallMethod<void>(0x005BE050, swingMat, swingarmBone + 0x40);
            const float negAngle = -static_cast<float>(std::asin(static_cast<double>(ratio)));
            const float c = static_cast<float>(std::cos(static_cast<double>(negAngle)));
            const float s = static_cast<float>(std::sin(static_cast<double>(negAngle)));
            const float b0 = swingMat[4], b1 = swingMat[5], b2 = swingMat[6];
            const float c0 = swingMat[8], c1 = swingMat[9], c2 = swingMat[10];

            swingMat[4]  = b0 * c + c0 * s;
            swingMat[5]  = b1 * c + c1 * s;
            swingMat[6]  = b2 * c + c2 * s;
            swingMat[8]  = c0 * c - b0 * s;
            swingMat[9]  = c1 * c - b1 * s;
            swingMat[10] = c2 * c - b2 * s;
        }
    }

    const auto* frontWheel = reinterpret_cast<const float*>(CVehicle::FindSubObjFD0(9));
    Core::Hook::CallMethod<void>(0x009CC2A0, this, 15, 5, frontWheel[79], 1, 0, 0);
    const auto* frontWheel2 = reinterpret_cast<const float*>(CVehicle::FindSubObjFD0(9));
    Core::Hook::CallMethod<void>(0x009CC2A0, this, 35, 5, frontWheel2[79] * 0.60000002f, 1, 0, 0);

    return CVehicle::PreRender();
}

// 22. 0x00C05530 — CBike::ProcessDriverInputs (vtable slot 86, +0x158)
void CBike::ProcessDriverInputs(CPed* pDriver)
{
    const auto* pedBytes = reinterpret_cast<const uint8_t*>(pDriver);
    if (pedBytes[0x218] != 0u || pedBytes[0x219] == 0u)
        return;

    auto* pPad = Core::Hook::CallMethod<uint8_t*>(0x009BE5D0, pDriver);
    if (pPad == nullptr)
        return;

    if (pPad[0x294E] != pPad[0x294C])
        BaseField<uint8_t>(0x0F64) |= 0x80u;
    else
    {
        const uint8_t flagBit = static_cast<uint8_t>(CVehicle::IsObjectFlagSet(pPad) ? 1u : 0u);
        BaseField<uint8_t>(0x0F64) = static_cast<uint8_t>((flagBit << 7) | (BaseField<uint8_t>(0x0F64) & 0x7Fu));
    }

    void* leanCtrl = Core::Hook::CallMethod<void*>(0x00839330, pPad);
    const float rawPitch = Core::Hook::Call<float>(0x008347C0, leanCtrl);
    const float rawSteer = -Core::Hook::CallMethod<float>(0x00839110, pPad);

    const float dt = Core::StaticRef<float>(0x011DDE7C);
    const float steerAlpha = std::min(dt * 10.0f, 1.0f);
    BaseField<float>(0x10D0) = std::clamp((rawSteer - BaseField<float>(0x10D0)) * steerAlpha + BaseField<float>(0x10D0), -1.0f, 1.0f);

    const float clampedPitch = std::clamp(rawPitch, -1.0f, 1.0f);
    const float pitchAlpha = std::min(dt * 15.0f, 1.0f);
    m_fPitchLeanInput = std::clamp((clampedPitch - m_fPitchLeanInput) * pitchAlpha + m_fPitchLeanInput, -1.0f, 1.0f);

    CVehicle::UpdateWheelSteerOrLean(pPad, false);

    float combinedSteer = std::clamp(BaseField<float>(0x10D4) * 0.5f + BaseField<float>(0x10D0), -1.0f, 1.0f);
    BaseField<float>(0x10D0) = combinedSteer;

    const float curvedSteer = (combinedSteer < 0.0f) ? -(combinedSteer * combinedSteer) : (combinedSteer * combinedSteer);
    Core::StaticRef<float>(0x016D6DF4) = curvedSteer;

    const int8_t slotF60 = BaseField<int8_t>(0x0F60);
    const auto* table15E3380 = reinterpret_cast<const uint8_t*>(Core::Rebase(0x015E3380));
    if (slotF60 < 0 || table15E3380[slotF60] != 0u)
    {
        const float steerLock = *reinterpret_cast<const float*>(BaseField<const uint8_t*>(0x0E18) + 0x84);
        BaseField<float>(0x10D8) = steerLock * curvedSteer;
    }

    if (Core::StaticRef<uint8_t>(0x010C7F6F) != 0u && Core::Hook::Call<bool>(0x00462F90))
        return;

    const auto* driver = BaseField<const uint8_t*>(0x0FA0);
    const bool isDefaultPad = (pPad == reinterpret_cast<uint8_t*>(Core::Rebase(0x01102D20)));
    bool allowAutoStop = true;
    if (driver[0x219] != 0u)
    {
        auto* pPlayerInfo = *reinterpret_cast<CPlayerInfo* const*>(driver + 0x228);
        if (pPlayerInfo != nullptr)
            allowAutoStop = pPlayerInfo->HasFlagsCFFE();
    }

    if (allowAutoStop && isDefaultPad && CVehicle::CountActiveSubObjFD0() != 0)
    {
        BaseField<uint8_t>(0x0F64) |= 0x80u;
        BaseField<float>(0x10CC)    = 1.0f;
        BaseField<float>(0x10C8)    = 0.0f;

        CPed* pPlayerPed = CPlayerInfo::FindPlayerPed(0);
        Core::Hook::CallMethod<void>(0x009BFAF0, pPlayerPed);

        CVector speed{};
        const auto* vel = CallVTable<const float*>(this, 0xEC, &speed);
        const float mag = std::sqrt(vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2]);
        if (mag > 4.0f)
        {
            const float targetMag = std::max(mag - 12.0f, 4.0f);
            const float ratio = targetMag / mag;
            float tmpVel[4] = {};
            const auto* vel2 = CallVTable<const float*>(this, 0xEC, tmpVel);
            auto* outSpd = reinterpret_cast<float*>(&speed);
            outSpd[0] = vel2[0] * ratio;
            outSpd[1] = vel2[1] * ratio;
            outSpd[2] = vel2[2] * ratio;
            CPhysical::SetMoveSpeed(&speed);
        }
    }
}

// 23. 0x00C05890 — CBike::BlowUpCar
void CBike::BlowUpCar(CPed* pCulprit, int arg4, bool bCreateExplosion, int argC, int a3)
{
    (void)argC;
    if ((BaseField<uint32_t>(0x0028) & 0x7C00u) == 0x0C00u || (BaseField<uint32_t>(0x0118) & 0x400u) != 0u)
        return;

    const auto* netObj = BaseField<const uint8_t*>(0x006C);
    if (netObj != nullptr && netObj[0x0E] != 0u)
    {
        CVehicle::ProcessBurningOccupants(pCulprit, a3);
        CVehicle::RegisterInUnk18A82AC(reinterpret_cast<int>(pCulprit));
        BaseField<uint32_t>(0x0118) |= 0x10000u;
        BaseField<uint32_t>(0x1308)  = Core::StaticRef<uint32_t>(0x011DDE74);
        BaseField<uint32_t>(0x0028)  = (BaseField<uint32_t>(0x0028) & 0xFFFF83FFu) | 0x0C00u;
        Core::Hook::CallMethod<void>(0x008AECA0, BasePtr(0x1120), pCulprit);
        CVehicle::ClearUnkFlagsF64_1344();
        BaseField<uint8_t>(0x1112) &= 0xFCu;
        BaseField<uint8_t>(0x0F65) &= static_cast<uint8_t>(~1u);
        return;
    }

    CVector impulse{};
    auto* imp = reinterpret_cast<float*>(&impulse);
    imp[0] = 0.0f; imp[1] = 0.0f; imp[2] = 6.5f;
    CPhysical::ApplyImpulseCenter(&impulse);
    CPhysical::SetPhysUnk1E4(reinterpret_cast<CPhysical*>(pCulprit));

    BaseField<uint32_t>(0x0118) |= 0x10000u;
    BaseField<uint32_t>(0x0028)  = (BaseField<uint32_t>(0x0028) & 0xFFFF83FFu) | 0x0C00u;
    BaseField<uint32_t>(0x1308)  = Core::StaticRef<uint32_t>(0x011DDE74);

    CallVTable<void>(this, 0xF4, 0.0f, 0);

    BaseField<uint16_t>(0x130E) = 0u;
    const auto* mat = BaseField<const float*>(0x0020);
    Core::Hook::CallMethod<void>(
        0x00833EE0, reinterpret_cast<void*>(Core::Rebase(0x011DC4B0)), 0.40000001f, mat[12], mat[13], mat[14]);

    CVehicle::ProcessBurningOccupants(pCulprit, a3);
    Core::Hook::CallMethod<void>(0x008AECA0, BasePtr(0x1120), pCulprit);
    CVehicle::ClearUnkFlagsF64_1344();
    BaseField<uint8_t>(0x1112) &= 0xFCu;
    BaseField<uint8_t>(0x0F65) &= static_cast<uint8_t>(~1u);

    if (bCreateExplosion)
    {
        const auto* curPos = BaseField<const float*>(0x0020) + 12;
        imp[0] = curPos[0]; imp[1] = curPos[1]; imp[2] = curPos[2];
        Core::Hook::CallMethod<void>(0x008B25A0, BasePtr(0x1120), &impulse);
        const uint8_t isClearAbove = CVehicle::IsClearAbove(imp) ? 1u : 0u;
        Core::Hook::Call<void>(
            0x009609F0, this, pCulprit, 7, 1.0f, &impulse, static_cast<int>(isClearAbove),
            0, 1, -1.0f, arg4, 0, 0, this, 0, 0, 0, 0, 0, -1);
    }

    Core::Hook::Call<void>(0x00C80240, this, 0);
    Core::Hook::CallMethod<void>(0x00910470, reinterpret_cast<void*>(Core::Rebase(0x013DD760)), this, 0);

    const auto* posPtr = BaseField<const float*>(0x0020) + 12;
    imp[0] = 0.0f; imp[1] = 0.0f; imp[2] = 1.0f;
    Core::Hook::CallMethod<void>(
        0x00A2A640, reinterpret_cast<void*>(Core::Rebase(0x0164B030)),
        static_cast<CEntity*>(this), posPtr, &impulse, 0, pCulprit, 3, 0, 0, 999.0f, 1.0f, 0);
}

// 24. 0x00C05B10 — CBike::UpdateHornTimer
uint32_t CBike::UpdateHornTimer()
{
    const float dt = Core::StaticRef<float>(0x011DDE7C);
    const float rate = Core::StaticRef<float>(0x00DB4230);
    uint32_t dec = static_cast<uint32_t>(static_cast<int64_t>(dt * rate));
    if (dec < 1u) dec = 1u;

    uint32_t& timer = BaseField<uint32_t>(0x133C);
    timer = (timer <= dec) ? 0u : (timer - dec);
    return timer;
}

// 25. 0x00C05B70 — CBike::SetHeading
void CBike::SetHeading(void* a2, float angle, int a3)
{
    CVehicle::SetHeading(a2, angle, a3);
    UpdatePrevForward(BaseField<const Matrix34*>(0x0020), -1.0f);

    if (BaseField<void*>(0x0FA0) == nullptr
        && angle >= Core::StaticRef<float>(0x00EBDFFC)
        && angle <= Core::StaticRef<float>(0x00EBDEE4))
    {
        SetOnStand(true, true);
    }
}

// 26. 0x00C05BE0 — CBike::CreateNetObject
void* CBike::CreateNetObject(int a2, int a3, char a4, char a5, int a6)
{
    void* netMgr = Core::StaticRef<void*>(0x018A83A8);
    void* factory = Core::Hook::CallMethod<void*>(0x0047E4A0, netMgr);
    void* netObj = nullptr;
    if (factory != nullptr)
        netObj = Core::Hook::CallMethod<void*>(0x004FD4E0, factory, this, 5, a2, a3, static_cast<int>(a4), static_cast<int>(a5));
    BaseField<void*>(0x006C) = netObj;
    Core::Hook::CallMethod<void>(0x0049F330, netObj, a6);
    return BaseField<void*>(0x006C);
}

// 27. 0x00C05C30 — CBike::ProcessControl
bool CBike::ProcessControl()
{
    BaseField<uint8_t>(0x0F65) &= static_cast<uint8_t>(~0x80u);
    BaseField<uint8_t>(0x0F67) &= static_cast<uint8_t>(~0x40u);
    m_nBikeFlags               &= static_cast<uint8_t>(~0x20u);
    BaseField<uint8_t>(0x0F6C) &= static_cast<uint8_t>(~0x08u);

    const float dt = Core::StaticRef<float>(0x011DDE7C);
    {
        const float target = BaseField<float>(0x1324), cur = BaseField<float>(0x1304);
        const float diff = target - cur, absDiff = std::fabs(diff);
        BaseField<float>(0x1304) = (dt > absDiff) ? target : (cur + (diff / absDiff) * dt);
    }
    {
        const float target = BaseField<float>(0x1328), cur = BaseField<float>(0x131C);
        const float diff = target - cur, absDiff = std::fabs(diff);
        BaseField<float>(0x131C) = (dt > absDiff) ? target : (cur + (diff / absDiff) * dt);
    }

    if (BaseField<uint8_t>(0x1108) == 3u && BaseField<void*>(0x0FA0) != nullptr)
        CVehicle::SetCreatedBy(1u);

    if (BaseField<uint32_t>(0x133C) > 0u)
    {
        auto* pos = BaseField<uint8_t*>(0x0020) + 0x30;
        Core::Hook::Call<void>(0x00987730, 12, pos, this, 0, 0, 0.0f);
    }

    CVehicle::ProcessAlarm();
    Core::Hook::CallMethod<void>(0x0094E140, this);
    CVehicle::ProcessControl();

    const uint32_t status = (BaseField<uint32_t>(0x0028) >> 10) & 0x1Fu;
    if (status == 0u)
    {
        Core::Hook::CallMethod<void>(0x009CCA40, this, 1);
        CVehicle::UpdateDirtLevel();
    }
    else
    {
        const uint16_t alarm = BaseField<uint16_t>(0x0F98);
        if (alarm == 0u || alarm == 0xFFFFu || status == 3u)
            UpdateHornTimer();
    }

    Core::Hook::CallMethod<void>(0x004466D0, this);
    CVehicle::ProcessLinks();

    if (BaseField<int8_t>(0x0F65) >= 0)
    {
        void* pRec = Core::Hook::Call<void*>(0x00A26FC0, this);
        Core::Hook::Call<void>(0x00BF5EA0, this, pRec);
    }

    CallVTable<void>(this, 0x1BC);

    if ((m_nBikeFlags & 0x10u) != 0u)
    {
        const auto* mat = BaseField<const float*>(0x0020);
        if (std::fabs(mat[2]) > 0.34999999f || std::fabs(mat[6]) > 0.5f)
            SetOnStand(false, false);
    }

    Core::Hook::CallMethod<void>(0x008B45B0, BasePtr(0x1120));

    const uint32_t physFlags = BaseField<uint32_t>(0x0118);
    if ((physFlags & 2u) == 0u && (physFlags & 1u) != 0u)
    {
        auto* driver = BaseField<uint8_t*>(0x0FA0);
        if (driver != nullptr && driver[0x219] != 0u)
            Core::Hook::CallMethod<void>(0x009BF310, driver);
        else
        {
            const uint8_t maxPass = BaseField<uint8_t>(0x10C0);
            auto** passArr = reinterpret_cast<uint8_t**>(BasePtr(0x0FA4));
            for (uint8_t i = 0; i < maxPass; ++i)
            {
                if (passArr[i] != nullptr && passArr[i][0x219] != 0u)
                    Core::Hook::CallMethod<void>(0x009BF310, passArr[i]);
            }
        }
    }

    if (m_nBikeDampingMode == 1u)
    {
        float baseDrag = *reinterpret_cast<const float*>(BaseField<const uint8_t*>(0x0E18) + 0x14);
        float drag = baseDrag;

        if ((BaseField<uint8_t>(0x0F70) & 0x20u) != 0u)
        {
            const bool isNet = Core::Hook::Call<bool>(0x00462F90);
            baseDrag = *reinterpret_cast<const float*>(BaseField<const uint8_t*>(0x0E18) + 0x14);
            drag = isNet ? baseDrag : (baseDrag * Core::StaticRef<float>(0x00DB3F90));
        }

        auto* driver = BaseField<uint8_t*>(0x0FA0);
        if (driver != nullptr && driver[0x219] != 0u)
        {
            const auto* playerInfo = *reinterpret_cast<const uint8_t* const*>(driver + 0x228);
            if (playerInfo != nullptr)
            {
                const float playerMult = *reinterpret_cast<const float*>(playerInfo + 0x4CC);
                if (playerMult > 0.0f && playerMult * baseDrag > drag)
                    drag = playerMult * baseDrag;
            }
        }

        if (driver != nullptr)
        {
            const float slipstream = BaseField<float>(0x1318);
            if (slipstream > 0.0f)
            {
                const float slipDrag = slipstream * Core::StaticRef<float>(0x00DB4234);
                if (drag <= slipDrag) drag = slipDrag;
            }
        }

        BaseField<float>(0x1318) = 0.0f;
        auto* physInst = BaseField<uint8_t*>(0x0038);
        auto* arch = *reinterpret_cast<uint8_t**>(physInst + 0x04);
        *reinterpret_cast<float*>(arch + 0x70) = drag;
        *reinterpret_cast<float*>(arch + 0x74) = drag;
        *reinterpret_cast<float*>(arch + 0x78) = drag;
        arch[0xB2] = 1u;
    }

    Core::Hook::CallMethod<void>(0x00CFAEE0, this);
    CVehicle::CheckVehicleUprightAndState();
    CVehicle::ProcessMovingAudio1348();
    return true;
}

// 28. 0x00C05FA0 — CBike::SyncPhysicsMatrix
void CBike::SyncPhysicsMatrix(bool forceColliderUpdate)
{
    CPhysical::SyncPhysicsMatrix(forceColliderUpdate);

    auto* fragInst = BaseField<uint8_t*>(0x0E14);
    if (fragInst != nullptr)
    {
        auto* cacheEntry = *reinterpret_cast<uint8_t**>(fragInst + 0x64);
        if (cacheEntry != nullptr && *reinterpret_cast<void**>(cacheEntry + 0x180) != nullptr)
        {
            const void* defaultVec = reinterpret_cast<const void*>(Core::Rebase(0x0108A320));
            void* pCollider = *reinterpret_cast<void**>(cacheEntry + 0x180);
            Core::Hook::CallMethod<void>(0x006AC3E0, pCollider, 3, defaultVec);
            pCollider = *reinterpret_cast<void**>(*reinterpret_cast<uint8_t**>(BaseField<uint8_t*>(0x0E14) + 0x64) + 0x180);
            Core::Hook::CallMethod<void>(0x006ACBF0, pCollider);
            pCollider = *reinterpret_cast<void**>(*reinterpret_cast<uint8_t**>(BaseField<uint8_t*>(0x0E14) + 0x64) + 0x180);
            Core::Hook::CallMethod<void>(0x006AC410, pCollider, 3, defaultVec);
            pCollider = *reinterpret_cast<void**>(*reinterpret_cast<uint8_t**>(BaseField<uint8_t*>(0x0E14) + 0x64) + 0x180);
            Core::Hook::CallMethod<void>(0x006ACC00, pCollider);
        }
    }

    UpdatePrevForward(BaseField<const Matrix34*>(0x0020), -1.0f);
}

// 29. 0x00C06030 — CBike::ApplyBikeOrientationAndColliderConstraints
void CBike::ApplyBikeOrientationAndColliderConstraints(
    bool bUpright, float fLeanAngle, const CVector* pGroundNormal, float fTimeStep)
{
    Core::Hook::CallMethod<void>(
        0x00C06030, this, static_cast<int>(bUpright ? 1 : 0), fLeanAngle, pGroundNormal, fTimeStep);
}

// 30. 0x00C06930 — CBike::ProcessControlInputs (vtable slot 111, +0x1BC)
uint32_t CBike::ProcessControlInputs()
{
    const auto* netObj = BaseField<const uint8_t*>(0x006C);
    if (netObj != nullptr && netObj[0x0E] != 0u)
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(netObj));

    const int8_t slotF60 = BaseField<int8_t>(0x0F60);
    BaseField<uint8_t>(0x0F48) &= 0xFAu;

    const auto* table15E3380 = reinterpret_cast<const uint8_t*>(Core::Rebase(0x015E3380));
    if (slotF60 < 0 || table15E3380[slotF60] != 0u)
    {
        if (BaseField<void*>(0x0FA0) != nullptr)
        {
            SetOnStand(false, false);
            m_nBikeFlags &= static_cast<uint8_t>(~0x08u);
        }
        else if (CVehicle::GetPassengerCount() > 0)
        {
            SetOnStand(true, false);
        }

        float velBuf[4] = {};
        const auto* vel = CallVTable<const float*>(this, 0xEC, velBuf);
        if (std::sqrt(vel[0] * vel[0] + vel[1] * vel[1]) > 0.1f)
            BaseField<uint32_t>(0x0E88) = Core::StaticRef<uint32_t>(0x011DDE74);

        auto* driver = BaseField<uint8_t*>(0x0FA0);
        const bool driverState1 = (driver != nullptr) && (*reinterpret_cast<const uint32_t*>(driver + 0xA80) == 1u);

        switch ((BaseField<uint32_t>(0x0028) >> 10) & 0x1Fu)
        {
        case 0u:
            if (Core::Hook::Call<void*>(0x00A26FC0, this) != nullptr)
                CAutomobile::UpdateCarAI(reinterpret_cast<CAutomobile*>(this));
            else
            {
                auto* pDrv = BaseField<uint8_t*>(0x0FA0);
                const bool isInjured = (pDrv != nullptr) && (pDrv[0x211] != 0u);
                bool hasTask814 = false;
                if (pDrv != nullptr)
                {
                    auto* pIntel = *reinterpret_cast<uint8_t**>(pDrv + 0x224);
                    hasTask814 = Core::Hook::CallMethod<bool>(0x00426910, pIntel + 0x2E0, 814, 0);
                }
                if (pDrv != nullptr && !driverState1 && !isInjured && !hasTask814)
                    CallVTable<void>(this, 0x158, reinterpret_cast<CPed*>(pDrv));
                CEntity::PruneReferences();
            }
            break;
        case 1u:
            CAutomobile::UpdateCarAI(reinterpret_cast<CAutomobile*>(this));
            ProcessAIHorn();
            m_nBikeFlags &= static_cast<uint8_t>(~0x80u);
            if ((BaseField<uint8_t>(0x0F66) & 0x08u) != 0u)
            {
                BaseField<uint8_t>(0x0F64) |= 0x80u;
                BaseField<float>(0x10C8)    = 0.0f;
                BaseField<float>(0x10CC)    = 1.0f;
            }
            break;
        case 2u:
        {
            BaseField<uint8_t>(0x0F64) &= static_cast<uint8_t>(~0x80u);
            BaseField<float>(0x10CC) = 0.0f; BaseField<float>(0x10D8) = 0.0f; BaseField<float>(0x10C8) = 0.0f;
            const auto* v = CallVTable<const float*>(this, 0xEC, velBuf);
            if ((v[0] * v[0] + v[1] * v[1] + v[2] * v[2]) < 5.0f || (m_nBikeFlags & 0x10u) != 0u)
            {
                BaseField<uint8_t>(0x0F64) |= 0x80u;
                BaseField<float>(0x10CC)    = 0.2f;
                if ((m_nBikeFlags & 0x10u) != 0u)
                {
                    const float standRatio = std::clamp(m_fLeanAngle * Core::StaticRef<float>(0x00DB3F84), 0.0f, 1.0f);
                    BaseField<float>(0x10D8) = standRatio * Core::StaticRef<float>(0x00DB3F88);
                }
            }
            BaseField<uint32_t>(0x133C) = 0u;
            m_nBikeFlags &= static_cast<uint8_t>(~0x80u);
            if ((BaseField<uint8_t>(0x0F66) & 0x08u) != 0u)
            {
                BaseField<uint8_t>(0x0F64) |= 0x80u;
                BaseField<float>(0x10C8) = 0.0f; BaseField<float>(0x10CC) = 1.0f;
            }
            break;
        }
        case 3u:
            BaseField<uint8_t>(0x0F64) |= 0x80u;
            m_nBikeFlags &= static_cast<uint8_t>(~0x80u);
            BaseField<float>(0x10CC) = 0.050000001f; BaseField<uint32_t>(0x133C) = 0u;
            BaseField<float>(0x10C8) = 0.0f; BaseField<float>(0x10D8) = 0.0f;
            break;
        case 4u:
        {
            float v4Buf[4] = {};
            const auto* v4 = CallVTable<const float*>(this, 0xEC, v4Buf);
            if ((v4[0] * v4[0] + v4[1] * v4[1] + v4[2] * v4[2]) < 0.0099999998f || driverState1)
            {
                BaseField<uint8_t>(0x0F64) |= 0x80u;
                BaseField<float>(0x10CC) = 1.0f;
            }
            else
            {
                BaseField<uint8_t>(0x0F64) &= static_cast<uint8_t>(~0x80u);
                BaseField<float>(0x10CC) = 0.0f;
            }
            m_nBikeFlags &= static_cast<uint8_t>(~0x80u);
            BaseField<uint32_t>(0x133C) = 0u; BaseField<float>(0x10C8) = 0.0f; BaseField<float>(0x10D8) = 0.0f;
            break;
        }
        default: break;
        }

        UpdateRiderLean();
        Core::Hook::CallMethod<void>(0x0090A9B0, this);
    }

    return Core::Hook::CallMethod<uint32_t>(0x00A343F0, BasePtr(0x0E24));
}

// 31. 0x00C06D00 — CBike::ScalarDeletingDestructor (vtable slot 0)
CBike* CBike::ScalarDeletingDestructor(uint8_t flags)
{
    Dtor();
    if ((flags & 1u) != 0u)
        Core::Hook::CallMethod<void>(0x008BE6D0, Core::StaticRef<void*>(0x01619240), this);
    return this;
}

// 32. 0x00C06D30 — CBike::ProcessPhysics
int CBike::ProcessPhysics(float fTimeStep, bool bUnk, int nTimeSlice)
{
    const auto* physInst = BaseField<const uint8_t*>(0x0038);
    if (physInst == nullptr || *reinterpret_cast<const uint16_t*>(physInst + 0x08) == 0xFFFFu)
        return 1;

    const int32_t numWheels0 = BaseField<int32_t>(0x0FD4);
    for (int32_t i = 0; i < numWheels0; ++i)
    {
        const uint8_t* pWheel = GetWheelPtr(i);
        if ((pWheel[0x164] & 1u) != 0u && *reinterpret_cast<const void* const*>(pWheel + 0xD0) != nullptr && bUnk)
            return 0;
    }

    CVehicle::ProcessInteriorLightOrUnk1114(fTimeStep);

    if (m_nRiderBoundIdx > -1)
    {
        auto* fragInst = BaseField<uint8_t*>(0x0E14);
        if (fragInst != nullptr)
        {
            auto* arch  = *reinterpret_cast<uint8_t**>(fragInst + 0x04);
            auto* bound = *reinterpret_cast<uint8_t**>(arch + 0x0C);
            auto* typeAndIncFlags = *reinterpret_cast<uint32_t**>(bound + 0x94);
            if (typeAndIncFlags != nullptr)
            {
                const auto riderIdx = static_cast<size_t>(m_nRiderBoundIdx);
                auto* driver = BaseField<uint8_t*>(0x0FA0);
                if (driver == nullptr)
                    typeAndIncFlags[riderIdx * 2u + 1u] = 0u;
                else if (typeAndIncFlags[riderIdx * 2u + 1u] == 0u)
                {
                    uint8_t childMat[0x60] = {};
                    auto* childMats = *reinterpret_cast<uint8_t**>(bound + 0x84);
                    Core::Hook::CallMethod<void>(0x00441ED0, childMat, childMats + (riderIdx << 6));
                    Core::Hook::CallMethod<void>(0x00513430, childMat, fragInst + 0x10);

                    void* excludeList[3] = { this, driver, *reinterpret_cast<void**>(driver + 0x2DC) };
                    alignas(16) uint8_t probeHits[4 * 0x60] = {};
                    for (int k = 0; k < 4; ++k)
                        Core::Hook::CallMethod<void>(0x00425360, probeHits + static_cast<size_t>(k) * 0x60u);

                    auto** childBounds = *reinterpret_cast<void***>(bound + 0x80);
                    const int hitCount = Core::Hook::Call<int>(
                        0x0099BD70, childBounds[riderIdx], childMat, excludeList, 3, probeHits, 4, 142, -1, 7);

                    bool blocked = false;
                    if (hitCount > 0)
                    {
                        for (int k = 0; k < 4; ++k)
                        {
                            void* hitInst = *reinterpret_cast<void**>(probeHits + static_cast<size_t>(k) * 0x60u);
                            if (hitInst != nullptr)
                            {
                                const auto* hitEntity = Core::Hook::Call<const uint8_t*>(0x00A72220, hitInst);
                                if (hitEntity != nullptr && (hitEntity[0x24] & 1u) != 0u)
                                {
                                    blocked = true;
                                    break;
                                }
                            }
                        }
                    }
                    if (!blocked)
                        typeAndIncFlags[static_cast<size_t>(m_nRiderBoundIdx) * 2u + 1u] = 0x3FEu;
                }
            }
        }
    }

    bool bUpright = (BaseField<void*>(0x0FA0) != nullptr) || ((m_nBikeFlags & 0x18u) != 0u);
    if (BaseField<void*>(0x01BC) != nullptr) bUpright = false;

    float wheelSpeeds[2] = {};
    int32_t numDriven = 0, numDrivenTouching = 0;

    for (int32_t i = 0; i < BaseField<int32_t>(0x0FD4); ++i)
    {
        uint8_t* pWheel = GetWheelPtr(i);
        auto& wFlags = *reinterpret_cast<uint32_t*>(pWheel + 0x164);
        if ((wFlags & 0x8000u) != 0u)
        {
            wheelSpeeds[numDriven++] = -(*reinterpret_cast<const float*>(pWheel + 0x80) * *reinterpret_cast<const float*>(pWheel + 0x08));
            if ((wFlags & 1u) != 0u) ++numDrivenTouching;
        }
        if (bUpright) { wFlags |= 0x40000u; wFlags &= ~0x80000u; }
        else          { wFlags &= ~0x40000u; wFlags |= 0x80000u; }
    }

    float driveForce = 0.0f;
    if ((BaseField<uint8_t>(0x0F64) & 0x08u) != 0u)
    {
        driveForce = Core::Hook::CallMethod<float>(
            0x00C7F9D0, BasePtr(0x10E0), this, wheelSpeeds, numDriven, numDrivenTouching, fTimeStep);
    }

    {
        auto* passenger0 = BaseField<uint8_t*>(0x0FA4);
        if (passenger0 != nullptr && passenger0[0x211] == 0u)
        {
            auto* driver = BaseField<uint8_t*>(0x0FA0);
            if (driver != nullptr)
            {
                auto* intel = *reinterpret_cast<uint8_t**>(driver + 0x224);
                auto* node  = *reinterpret_cast<uint32_t**>(intel + 0x2E0);
                uint32_t prevPrio = node ? ((node[2] >> 1) & 7u) : 0u;
                while (node != nullptr)
                {
                    const uint32_t curPrio = (node[2] >> 1) & 7u;
                    if (prevPrio < curPrio && prevPrio >= 2u) break;
                    prevPrio = curPrio;
                    if (node[1] == 738u)
                    {
                        void* animComp = *reinterpret_cast<void**>(driver + 0x78);
                        if (Core::Hook::CallMethod<int>(0x009EBF50, animComp, 365) != 0
                            || Core::Hook::CallMethod<int>(0x009EBF50, *reinterpret_cast<void**>(BaseField<uint8_t*>(0x0FA0) + 0x78), 367) != 0)
                        {
                            uint8_t hitInfo[0x60] = {};
                            Core::Hook::CallMethod<void>(0x00425360, hitInfo);
                            auto* pass = BaseField<uint8_t*>(0x0FA4);
                            const auto* bikeMat = BaseField<const float*>(0x0020);
                            FillEjectionIntersection(hitInfo, pass, bikeMat);
                            (void)Core::Hook::Call<float>(0x0097B0E0, this, pass, 51, 0.0f, bikeMat + 12, hitInfo, 0, 9999.0f, 0);
                        }
                        break;
                    }
                    node = reinterpret_cast<uint32_t*>(node[3]);
                }
            }
        }
    }

    if (CVehicle::CheckVehicleUprightAndState())
    {
        for (int32_t i = 0; i < BaseField<int32_t>(0x0FD4); ++i)
        {
            Core::Hook::CallMethod<void>(0x00B42A70, GetWheelPtr(i), BaseField<float>(0x10D8));
            const float brakeForce = *reinterpret_cast<const float*>(BaseField<const uint8_t*>(0x0E18) + 0x74) * BaseField<float>(0x10CC);
            Core::Hook::CallMethod<void>(0x00B42B20, GetWheelPtr(i), brakeForce, BaseField<float>(0x10C8), 0.0f);
            Core::Hook::CallMethod<void>(0x00B42BE0, GetWheelPtr(i), driveForce);
            if (BaseField<int8_t>(0x0F64) < 0)
                Core::Hook::CallMethod<void>(0x00B42C50, GetWheelPtr(i), *reinterpret_cast<const float*>(BaseField<const uint8_t*>(0x0E18) + 0x80));
            Core::Hook::CallMethod<void>(0x00B44DD0, GetWheelPtr(i), static_cast<CEntity*>(this), fTimeStep);
        }
        UpdatePrevForward(BaseField<const Matrix34*>(0x0020), -1.0f);
        BaseField<float>(0x10A0) = 0.0f; BaseField<float>(0x10A4) = 0.0f; BaseField<float>(0x10A8) = 0.0f;
        BaseField<float>(0x10B0) = 0.0f; BaseField<float>(0x10B4) = 0.0f; BaseField<float>(0x10B8) = 0.0f;
        return 1;
    }

    if ((BaseField<uint32_t>(0x0118) & 0x80000u) != 0u)
    {
        if ((BaseField<uint32_t>(0x0024) & 0x20000000u) != 0u)
        {
            const uint8_t isLastSlice = (nTimeSlice == Core::StaticRef<int32_t>(0x00F36DFC) - 1) ? 1u : 0u;
            float submergedDepth = 0.0f;
            const int inWater = Core::Hook::CallMethod<int>(
                0x00C6F480, BasePtr(0x0124), static_cast<CEntity*>(this), fTimeStep, 0, isLastSlice, &submergedDepth, 0);
            BaseField<uint32_t>(0x0118) ^= (BaseField<uint32_t>(0x0118) ^ static_cast<uint32_t>(inWater)) & 1u;

            auto canModifyWaterFlag = [this]() -> bool {
                auto* net = BaseField<uint8_t*>(0x006C);
                return (net == nullptr || net[0x0E] == 0u || !Core::Hook::CallMethod<bool>(0x0049F430, net, 8));
            };
            if (canModifyWaterFlag())
                BaseField<uint8_t>(0x0F67) &= static_cast<uint8_t>(~0x08u);

            if (submergedDepth > 7.3500004f && CVehicle::CountActiveSubObjFD0() == 0)
            {
                if (canModifyWaterFlag())
                    BaseField<uint8_t>(0x0F67) |= 0x08u;

                auto ejectSubmergedPed = [this](uint8_t* pPed) {
                    if (pPed == nullptr || pPed[0x211] != 0u) return;
                    Core::Hook::CallMethod<void>(0x004483E0, pPed, "OVER_HANDLEBARS", 0, 0, 0, -1, 0, 0, 1.0f, 0);
                    uint8_t hitInfo[0x60] = {};
                    Core::Hook::CallMethod<void>(0x00425360, hitInfo);
                    const auto* pedPos  = *reinterpret_cast<const uint8_t* const*>(pPed + 0x20) + 0x30;
                    const auto* bikeMat = BaseField<const uint8_t*>(0x0020);
                    Core::Hook::CallMethod<void>(
                        0x006E1D50, hitInfo, *reinterpret_cast<const uint32_t*>(pPed + 0x7C4),
                        pedPos, bikeMat + 0x20, 0.0f, 1.0f, 0, 1, 0, 0, 0);
                    (void)Core::Hook::Call<float>(0x0097B0E0, this, pPed, 51, 0.0f, bikeMat + 0x30, hitInfo, 0, 999.0f, 0);
                };
                ejectSubmergedPed(BaseField<uint8_t*>(0x0FA0));
                ejectSubmergedPed(BaseField<uint8_t*>(0x0FA4));

                if (m_fSubmergedTimer >= 5.0f)
                {
                    if ((BaseField<uint8_t>(0x0F64) & 0x08u) != 0u)
                        CVehicle::ClearUnkFlagsF64_1344();
                }
                else
                    m_fSubmergedTimer += fTimeStep;
            }
        }
        else
        {
            auto* net = BaseField<uint8_t*>(0x006C);
            if (net == nullptr || net[0x0E] == 0u || !Core::Hook::CallMethod<bool>(0x0049F430, net, 8))
            {
                BaseField<uint32_t>(0x0118) &= ~1u;
                BaseField<uint8_t>(0x0F67)  &= static_cast<uint8_t>(~0x08u);
            }
            Core::Hook::CallMethod<void>(0x00C6D7C0, BasePtr(0x0124));
            m_fSubmergedTimer = 0.0f;
        }
    }

    if (BaseField<const float*>(0x0020)[10] < 0.0f)
    {
        auto* driver = BaseField<uint8_t*>(0x0FA0);
        if (driver != nullptr && driver[0x219] == 0u && driver[0x211] == 0u
            && (*reinterpret_cast<const uint32_t*>(driver + 0x264) & 6u) != 2u)
        {
            Core::Hook::CallMethod<void>(0x00A5AA70, driver + 0x580, "OVER_HANDLEBARS", 0, 0, 0, -1, 0, 0, 1.0f, 0, 0);
            uint8_t hitInfo[0x60] = {};
            Core::Hook::CallMethod<void>(0x00425360, hitInfo);
            auto* drv = BaseField<uint8_t*>(0x0FA0);
            const auto* bikeMat = BaseField<const float*>(0x0020);
            FillEjectionIntersection(hitInfo, drv, bikeMat);
            (void)Core::Hook::Call<float>(0x0097B0E0, this, drv, 51, 0.0f, bikeMat + 12, hitInfo, 0, 999.0f, 0);
        }
    }

    {
        auto* driver = BaseField<uint8_t*>(0x0FA0);
        if (driver == nullptr || driver[0x211] != 0u)
        {
            auto* pass = BaseField<uint8_t*>(0x0FA4);
            if (pass != nullptr && pass[0x211] == 0u)
            {
                float tmpVel[4] = {};
                const auto* bikeMat = BaseField<const float*>(0x0020);
                bool shouldEject = (bikeMat[10] < 0.70700002f);
                if (!shouldEject)
                {
                    const auto* vel = CallVTable<const float*>(this, 0xEC, tmpVel);
                    shouldEject = (vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2]) > 9.0f;
                }
                if (shouldEject)
                {
                    auto* drvNow = BaseField<uint8_t*>(0x0FA0);
                    if (drvNow != nullptr)
                        Core::Hook::CallMethod<void>(0x00A5AA70, drvNow + 0x580, "OVER_HANDLEBARS", 0, 0, 0, -1, 0, 0, 1.0f, 0, 0);
                    uint8_t hitInfo[0x60] = {};
                    InitPhIntersection(hitInfo);
                    auto* pPass = BaseField<uint8_t*>(0x0FA4);
                    const auto* mNow = BaseField<const float*>(0x0020);
                    FillEjectionIntersection(hitInfo, pPass, mNow);
                    (void)Core::Hook::Call<float>(0x0097B0E0, this, pPass, 51, 0.0f, mNow + 12, hitInfo, 0, 999.0f, 0);
                }
            }
        }
    }

    {
        uint32_t& physFlags = BaseField<uint32_t>(0x0118);
        physFlags ^= ((physFlags ^ (physFlags << 2)) & 4u);
    }

    float leanComY = 0.0f;
    if ((BaseField<uint32_t>(0x0028) & 0x7C00u) == 0u)
        ProcessPitchAndWheeliePhysics(fTimeStep, &leanComY);

    {
        auto* fragInst = BaseField<uint8_t*>(0x0E14);
        auto* cacheEntry = *reinterpret_cast<uint8_t**>(fragInst + 0x64);
        if (cacheEntry != nullptr && *reinterpret_cast<void**>(cacheEntry + 0x180) != nullptr)
        {
            const auto* handling = BaseField<const uint8_t*>(0x0E18);
            const auto* bikeHandling = *reinterpret_cast<const float* const*>(handling + 0xF8);
            const float comScale = (leanComY < 0.0f) ? bikeHandling[2] : bikeHandling[0];

            float comVec[4] = {};
            comVec[0] = *reinterpret_cast<const float*>(handling + 0x20);
            comVec[1] = *reinterpret_cast<const float*>(handling + 0x24) + comScale * leanComY;
            comVec[2] = *reinterpret_cast<const float*>(handling + 0x28);

            auto* bound = *reinterpret_cast<void**>(*reinterpret_cast<uint8_t**>(fragInst + 0x04) + 0x0C);
            Core::Hook::CallMethod<void>(0x00684FC0, bound, comVec);
            void* pCollider = *reinterpret_cast<void**>(*reinterpret_cast<uint8_t**>(BaseField<uint8_t*>(0x0E14) + 0x64) + 0x180);
            CallVTable<void>(pCollider, 0x28);
        }
    }

    if (BaseField<float>(0x10CC) > 0.0f)
    {
        float velBuf[4] = {};
        const auto* vel = CallVTable<const float*>(this, 0xEC, velBuf);
        if (vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2] > 1.0f)
        {
            const auto* m = BaseField<const float*>(0x0020);
            float velBuf2[4] = {};
            const auto* v2 = CallVTable<const float*>(this, 0xEC, velBuf2);
            const float latSpeed = v2[2] * m[2] + v2[1] * m[1] + v2[0] * m[0];
            const auto* upAxis = BaseField<const float*>(0x0020) + 8;
            const auto* bikeHandling = *reinterpret_cast<const float* const*>(BaseField<const uint8_t*>(0x0E18) + 0xF8);
            const auto* angInertia = CallVTable<const float*>(CEntity::GetPhArchetype(), 0x2C);
            const float mag = bikeHandling[9] * angInertia[2] * latSpeed * BaseField<float>(0x10CC);
            const float torque[3] = { upAxis[0] * mag, upAxis[1] * mag, upAxis[2] * mag };
            CVehicle::AddVehUnk10B0(torque);
        }
    }

    float effSteer = BaseField<float>(0x10D8);
    {
        float velBuf[4] = {};
        const auto* m1 = BaseField<const float*>(0x0020);
        const auto* v1 = CallVTable<const float*>(this, 0xEC, velBuf);
        const float fwdSpeed = v1[2] * m1[6] + v1[1] * m1[5] + v1[0] * m1[4];
        const auto* m2 = BaseField<const float*>(0x0020);
        const auto* v2 = CallVTable<const float*>(this, 0xEC, velBuf);
        const float latSpeed = v2[2] * m2[2] + v2[1] * m2[1] + v2[0] * m2[0];

        void* driver = BaseField<void*>(0x0FA0);
        if (driver != nullptr && CallVTable<bool>(driver, 0x128))
        {
            if (fwdSpeed > 5.0f && std::fabs(fwdSpeed) * -0.1f <= effSteer * latSpeed)
                effSteer /= ((fwdSpeed - 5.0f) * 0.1f + 1.0f);
            if (fwdSpeed > 1.0f)
            {
                float slip = std::clamp(static_cast<float>(std::atan2(static_cast<double>(-latSpeed), static_cast<double>(fwdSpeed))), -0.17453294f, 0.17453294f);
                const float steerLock = *reinterpret_cast<const float*>(BaseField<const uint8_t*>(0x0E18) + 0x84);
                effSteer = std::clamp(effSteer + slip, -steerLock, steerLock);
            }
        }
    }

    {
        float velBuf[4] = {};
        const auto* vel = CallVTable<const float*>(this, 0xEC, velBuf);
        const float speedSq = vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2];
        for (int32_t i = 0; i < BaseField<int32_t>(0x0FD4); ++i)
        {
            Core::Hook::CallMethod<void>(0x00B42A70, GetWheelPtr(i), effSteer);
            const float brakeForce = *reinterpret_cast<const float*>(BaseField<const uint8_t*>(0x0E18) + 0x74) * BaseField<float>(0x10CC);
            Core::Hook::CallMethod<void>(0x00B42B20, GetWheelPtr(i), brakeForce, BaseField<float>(0x10C8), speedSq);
            Core::Hook::CallMethod<void>(0x00B42BE0, GetWheelPtr(i), driveForce);
            uint8_t* pWheel = GetWheelPtr(i);
            *reinterpret_cast<uint32_t*>(pWheel + 0x164) &= ~0x100000u;
            Core::Hook::CallMethod<void>(0x00B42D40, pWheel);
            if (BaseField<int8_t>(0x0F64) < 0)
                Core::Hook::CallMethod<void>(0x00B42C50, GetWheelPtr(i), *reinterpret_cast<const float*>(BaseField<const uint8_t*>(0x0E18) + 0x80));
        }
    }

    if ((BaseField<uint8_t>(0x0F66) & 0x40u) == 0u)
        CallVTable<void>(this, 0xE8, BaseField<void*>(0x0020));

    uint32_t solverState[64] = {};
    if (void* pCollider = CEntity::GetPhysicsCollider())
    {
        const auto* col = reinterpret_cast<const uint32_t*>(pCollider);
        const int colFlag = (col[5] == 1u || col[5] == 3u) ? 32 : 16;
        Core::Hook::CallMethod<void>(0x00686AD0, reinterpret_cast<void*>(col[4]), colFlag, 1);

        const float transVal = Core::Hook::CallMethod<float>(0x00C7E5A0, BasePtr(0x10E0), this);
        void* pWheels = (BaseField<int32_t>(0x0FD4) > 0) ? BaseField<void*>(0x0FD0) : nullptr;
        const int gear = static_cast<int>(BaseField<int16_t>(0x10E0));
        Core::Hook::Call<void>(0x00B4C7A0, CEntity::GetPhysicsCollider(), BasePtr(0x10A0), BasePtr(0x10B0), solverState, pWheels, BaseField<int32_t>(0x0FD4), transVal, gear, fTimeStep);
    }

    float wheelForce[4] = {};
    if (CEntity::GetPhysicsCollider() != nullptr)
    {
        const float transVal = Core::Hook::CallMethod<float>(0x00C7E5A0, BasePtr(0x10E0), this);
        void* pWheels = (BaseField<int32_t>(0x0FD4) > 0) ? BaseField<void*>(0x0FD0) : nullptr;
        const int gear = static_cast<int>(BaseField<int16_t>(0x10E0));
        Core::Hook::Call<void>(0x00B497D0, CEntity::GetPhysicsCollider(), solverState, pWheels, BaseField<int32_t>(0x0FD4), transVal, gear, fTimeStep, wheelForce);
    }

    for (int32_t i = 0; i < BaseField<int32_t>(0x0FD4); ++i)
    {
        uint8_t* pWheel = GetWheelPtr(i);
        if (*reinterpret_cast<const int16_t*>(pWheel + 0x04) > -1 && !CallVTable<bool>(this, 0x128))
            Core::Hook::CallMethod<void>(0x00B44880, pWheel, this, fTimeStep);
    }

    {
        auto* fragInst = BaseField<uint8_t*>(0x0E14);
        auto* cacheEntry = *reinterpret_cast<uint8_t**>(fragInst + 0x64);
        if (cacheEntry != nullptr && *reinterpret_cast<uint32_t*>(cacheEntry + 0x174) == 0u)
        {
            auto* matSet = *reinterpret_cast<uint8_t**>(cacheEntry + 0xE4);
            const float prevRadius = *reinterpret_cast<const float*>(matSet + 0x08);
            Core::Hook::CallMethod<void>(0x00688F70, matSet, 1);

            const uint16_t levelIdx = *reinterpret_cast<const uint16_t*>(BaseField<const uint8_t*>(0x0E14) + 0x08);
            void* phSim = Core::StaticRef<void*>(0x01666880);
            if (prevRadius == *reinterpret_cast<const float*>(matSet + 0x08))
                Core::Hook::CallMethod<void>(0x006A3960, phSim, static_cast<uint32_t>(levelIdx), 0);
            else
                Core::Hook::CallMethod<void>(0x006A4470, phSim, static_cast<uint32_t>(levelIdx), prevRadius, 0);
        }
    }

    float normX = 0.0f, normY = 0.0f, normZ = 0.0f;
    int32_t nGroundContacts = 0;
    for (int32_t i = 0; i < BaseField<int32_t>(0x0FD4); ++i)
    {
        const uint8_t* pWheel = GetWheelPtr(i);
        if ((*reinterpret_cast<const uint32_t*>(pWheel + 0x164) & 2u) != 0u)
        {
            ++nGroundContacts;
            normX += *reinterpret_cast<const float*>(pWheel + 0xC0);
            normY += *reinterpret_cast<const float*>(pWheel + 0xC4);
            normZ += *reinterpret_cast<const float*>(pWheel + 0xC8);
        }
    }

    CVector groundNormal{};
    auto* gn = reinterpret_cast<float*>(&groundNormal);
    if (normX == 0.0f && normY == 0.0f && normZ == 0.0f)
    {
        gn[0] = 0.0f; gn[1] = 0.0f; gn[2] = 1.0f;
    }
    else
    {
        const float lenSq = normX * normX + normY * normY + normZ * normZ;
        const float invLen = (lenSq != 0.0f) ? (1.0f / std::sqrt(lenSq)) : 0.0f;
        gn[0] = normX * invLen; gn[1] = normY * invLen; gn[2] = normZ * invLen;
    }

    float totalLeanAngle = 0.0f;
    if (!bUpright)
    {
        const auto* m = BaseField<const float*>(0x0020);
        float horiz = std::sqrt(m[0] * m[0] + m[1] * m[1]);
        if (m[10] <= 0.0f) horiz = -horiz;
        m_fLeanAngle = static_cast<float>(std::atan2(static_cast<double>(-m[2]), static_cast<double>(horiz)));
        m_fGroundSlopeAngle = 0.0f;
        totalLeanAngle = m_fLeanAngle;

        void* pDoor = (BaseField<int32_t>(0x0FDC) > 0) ? BaseField<void*>(0x0FD8) : nullptr;
        Core::Hook::CallMethod<void>(0x00A5DDA0, pDoor, m_fLeanAngle);
        UpdatePrevForward(BaseField<const Matrix34*>(0x0020), -1.0f);
        m_fPitchLeanInput = 0.0f;
    }
    else
    {
        const auto* m = BaseField<const float*>(0x0020);
        float rx = m[5] * gn[2] - m[6] * gn[1];
        float ry = m[6] * gn[0] - m[4] * gn[2];
        float rz = m[4] * gn[1] - m[5] * gn[0];
        const float rLenSq = rx * rx + ry * ry + rz * rz;
        const float rInv = (rLenSq != 0.0f) ? (1.0f / std::sqrt(rLenSq)) : 0.0f;
        rx *= rInv; ry *= rInv; rz *= rInv;

        const float dt = Core::StaticRef<float>(0x011DDE7C);
        const float slopeAlpha = static_cast<float>(std::pow(Core::StaticRef<double>(0x00DB4238), static_cast<double>(dt)));
        const float slopeAngle = static_cast<float>(std::atan2(static_cast<double>(rz), static_cast<double>(std::sqrt(rx * rx + ry * ry))));
        m_fGroundSlopeAngle = (-slopeAngle) * (1.0f - slopeAlpha) + m_fGroundSlopeAngle * slopeAlpha;

        float targetLean = 0.0f;
        if ((m_nBikeFlags & 0x08u) != 0u)
        {
            const auto* pDoor = (BaseField<int32_t>(0x0FDC) > 0) ? BaseField<const float*>(0x0FD8) : nullptr;
            targetLean = (1.0f - pDoor[7]) * pDoor[3] + pDoor[2] * pDoor[7];
            m_fGroundSlopeAngle = 0.0f;
        }
        else if ((m_nBikeFlags & 0x10u) != 0u)
        {
            targetLean = Core::StaticRef<float>(0x00DB3F80);
            void* pDoor = (BaseField<int32_t>(0x0FDC) > 0) ? BaseField<void*>(0x0FD8) : nullptr;
            Core::Hook::CallMethod<void>(0x00A5DDD0, pDoor);
        }
        else
        {
            const float weight = CallVTable<float>(CEntity::GetPhArchetype(), 0x24) * 9.8000002f;
            float latForce = 0.0f;
            if (nGroundContacts == 0)
            {
                const float steerLock = *reinterpret_cast<const float*>(BaseField<const uint8_t*>(0x0E18) + 0x84);
                latForce = (BaseField<float>(0x10D8) / steerLock) * weight * -0.5f;
            }
            else
            {
                const auto* mCur = BaseField<const float*>(0x0020);
                float gx = mCur[5] * gn[2] - mCur[6] * gn[1];
                float gy = mCur[6] * gn[0] - mCur[4] * gn[2];
                float gz = mCur[4] * gn[1] - mCur[5] * gn[0];
                const float gLenSq = gx * gx + gy * gy + gz * gz;
                const float gInv = (gLenSq != 0.0f) ? (1.0f / std::sqrt(gLenSq)) : 0.0f;
                const float cosS = static_cast<float>(std::cos(static_cast<double>(m_fGroundSlopeAngle)));
                const float sinS = static_cast<float>(std::sin(static_cast<double>(m_fGroundSlopeAngle)));
                const float lx = gx * gInv * cosS, ly = gy * gInv * cosS, lz = -sinS;
                const float lLenSq = lx * lx + ly * ly + lz * lz;
                const float lInv = (lLenSq != 0.0f) ? (1.0f / std::sqrt(lLenSq)) : 0.0f;
                const float projForce = (ly * lInv) * wheelForce[1] + (lx * lInv) * wheelForce[0] + (lz * lInv) * wheelForce[2];
                const float steerRatio = BaseField<float>(0x10D8) / *reinterpret_cast<const float*>(BaseField<const uint8_t*>(0x0E18) + 0x84);

                float vBuf[4] = {};
                const auto* curVel = CallVTable<const float*>(this, 0xEC, vBuf);
                if (curVel[0] * curVel[0] + curVel[1] * curVel[1] + curVel[2] * curVel[2] > 1.0f)
                {
                    const auto* bikeHandling = *reinterpret_cast<const float* const*>(BaseField<const uint8_t*>(0x0E18) + 0xF8);
                    latForce = projForce - bikeHandling[8] * steerRatio * weight;
                }
                else
                    latForce = projForce;
            }

            targetLean = static_cast<float>(std::atan2(static_cast<double>(latForce), static_cast<double>(weight)));
            void* pDoor = (BaseField<int32_t>(0x0FDC) > 0) ? BaseField<void*>(0x0FD8) : nullptr;
            Core::Hook::CallMethod<void>(0x00A5DDD0, pDoor);
        }

        const auto* bikeHandling = *reinterpret_cast<const float* const*>(BaseField<const uint8_t*>(0x0E18) + 0xF8);
        const float leanAlpha = static_cast<float>(
            std::pow(static_cast<double>(bikeHandling[7]), static_cast<double>(Core::StaticRef<float>(0x011DDE7C))));
        m_fLeanAngle = (1.0f - leanAlpha) * targetLean + leanAlpha * m_fLeanAngle;

        if ((m_nBikeFlags & 0x08u) == 0u)
            m_fLeanAngle = std::clamp(m_fLeanAngle, -bikeHandling[4], bikeHandling[4]);

        totalLeanAngle = m_fLeanAngle + m_fGroundSlopeAngle;
        const float pi = Core::StaticRef<float>(0x00EBDFF0);
        if (totalLeanAngle > pi) totalLeanAngle -= pi;
        else if (totalLeanAngle < Core::StaticRef<float>(0x00EBDFFC)) totalLeanAngle += pi;
    }

    ApplyBikeOrientationAndColliderConstraints(bUpright, totalLeanAngle, &groundNormal, fTimeStep);

    BaseField<uint8_t>(0x0F66) &= static_cast<uint8_t>(~0x40u);
    BaseField<uint8_t>(0x0F67) &= static_cast<uint8_t>(~0x40u);
    BaseField<float>(0x10A0) = 0.0f; BaseField<float>(0x10A4) = 0.0f; BaseField<float>(0x10A8) = 0.0f;
    BaseField<float>(0x10B0) = 0.0f; BaseField<float>(0x10B4) = 0.0f; BaseField<float>(0x10B8) = 0.0f;
    return 1;
}

// 33. 0x00C08800 — CBike::PlaceOnRoadProperlyStatic
bool __cdecl CBike::PlaceOnRoadProperlyStatic(
    CBike* pBike, Matrix34* pMat, int modelIdx, void* pPhysInst,
    uint8_t bUseNetworkProbe, void* pNetData, int nNetCount,
    float fUpOffset, float fDownOffset, uint8_t bCheckOnly, uint8_t a4)
{
    return Core::Hook::Call<bool>(
        0x00C08800, pBike, pMat, modelIdx, pPhysInst,
        static_cast<int>(bUseNetworkProbe), pNetData, nNetCount,
        fUpOffset, fDownOffset, static_cast<int>(bCheckOnly), static_cast<int>(a4));
}

// 34. 0x00C09290 — CBike::PlaceOnRoadProperly
bool CBike::PlaceOnRoadProperly(uint8_t a2, float fUpOffset, float fDownOffset)
{
    alignas(16) float matCopy[16] = {};
    const auto* src = BaseField<const float*>(0x0020);
    matCopy[0]  = src[0];  matCopy[1]  = src[1];  matCopy[2]  = src[2];
    matCopy[4]  = src[4];  matCopy[5]  = src[5];  matCopy[6]  = src[6];
    matCopy[8]  = src[8];  matCopy[9]  = src[9];  matCopy[10] = src[10];
    matCopy[12] = src[12]; matCopy[13] = src[13]; matCopy[14] = src[14];

    const bool placed = PlaceOnRoadProperlyStatic(
        nullptr, reinterpret_cast<Matrix34*>(matCopy), BaseField<int16_t>(0x002E),
        BaseField<void*>(0x0038), 0u, nullptr, 0, fUpOffset, fDownOffset, 0u, a2);

    if (placed)
    {
        CallVTable<void>(this, 0x04, matCopy, 0, 0);
        if (BaseField<void*>(0x0FA0) == nullptr)
            SetOnStand(true, true);
    }
    return placed;
}

// ============================================================================
// TU-adjacent CStaticBoundsStore (0x00C09390 .. 0x00C09FB0, 20 functions)
// ============================================================================
namespace CStaticBoundsStore
{
    int __cdecl DestroyPhInst(void* pPhInst)
    {
        auto* instBytes = reinterpret_cast<uint8_t*>(pPhInst);
        const uint16_t levelIdx = *reinterpret_cast<const uint16_t*>(instBytes + 0x08);
        Core::Hook::CallMethod<void>(0x0069A470, Core::StaticRef<void*>(0x01666884), static_cast<uint32_t>(levelIdx), 0);

        auto* entity = *reinterpret_cast<uint8_t**>(instBytes + 0x0C);
        if (entity != nullptr)
        {
            *reinterpret_cast<void**>(entity + 0x38) = nullptr;
            auto* entityNow = *reinterpret_cast<void**>(instBytes + 0x0C);
            if (entityNow != nullptr) CallVTable<void>(entityNow, 0x00, 1);
        }
        return CallVTable<int>(pPhInst, 0x00, 1);
    }

    bool __cdecl SetBoundAndNotify(int slotIdx, void* pBoundContainer, int arg3, uint8_t* pOutFlag)
    {
        *pOutFlag = 0u;
        const auto* pool = Core::StaticRef<StaticBoundsPoolHeader*>(0x016D7028);
        auto* slot = reinterpret_cast<uint32_t*>(GetPoolSlot(pool, slotIdx));
        auto* boundRes = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(pBoundContainer) + 0x08);
        slot[0] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(boundRes));

        const auto* boundObj = *reinterpret_cast<const uint8_t* const*>(boundRes + 0x08);
        if (boundObj[0x04] == 12u)
        {
            const uint16_t count = *reinterpret_cast<const uint16_t*>(boundObj + 0x92);
            auto** instArr = reinterpret_cast<uint8_t**>(static_cast<uintptr_t>(slot[12]));
            for (uint16_t i = 0; i < count; ++i)
                if (instArr[i] != nullptr)
                    CallVTable<void>(*reinterpret_cast<void**>(instArr[i] + 0x04), 0x20, arg3);
        }
        else
        {
            auto* inst = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(slot[12]));
            CallVTable<void>(*reinterpret_cast<void**>(inst + 0x04), 0x20, arg3);
        }
        return true;
    }

    void __cdecl DestroySlotInstances(int slotIdx)
    {
        const auto* pool = Core::StaticRef<StaticBoundsPoolHeader*>(0x016D7028);
        auto* slot = reinterpret_cast<uint32_t*>(GetPoolSlot(pool, slotIdx));
        const auto* boundRes = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(slot[0]));
        const auto* boundObj = *reinterpret_cast<const uint8_t* const*>(boundRes + 0x08);
        if (boundObj[0x04] == 12u)
        {
            const uint16_t count = *reinterpret_cast<const uint16_t*>(boundObj + 0x92);
            auto** instArr = reinterpret_cast<void**>(static_cast<uintptr_t>(slot[12]));
            for (uint16_t i = 0; i < count; ++i)
                if (instArr[i] != nullptr) DestroyPhInst(instArr[i]);
            Core::Hook::Call<void>(0x005B1C10, instArr);
        }
        else
        {
            DestroyPhInst(reinterpret_cast<void*>(static_cast<uintptr_t>(slot[12])));
            slot[12] = 0u;
        }
    }

    void __cdecl SaveAllBounds()
    {
        for (int32_t i = 0; i < 500; ++i)
        {
            const auto* pool = Core::StaticRef<StaticBoundsPoolHeader*>(0x016D7028);
            const uint8_t* slot = GetPoolSlot(pool, i);
            if (slot != nullptr)
            {
                const auto* words = reinterpret_cast<const uint32_t*>(slot);
                uint32_t record[7] = { words[2], words[4], words[5], words[6], words[8], words[9], words[10] };
                Core::Hook::Call<void>(0x00C80CB0, record, 28);
            }
        }
    }

    void* __cdecl GetSlotBound(int slotIdx)
    {
        const auto* pool = Core::StaticRef<StaticBoundsPoolHeader*>(0x016D7028);
        const uint8_t* slot = GetPoolSlot(pool, slotIdx);
        return (slot != nullptr) ? *reinterpret_cast<void* const*>(slot) : nullptr;
    }

    int __cdecl FindSlotByHash(uint32_t hash)
    {
        const auto* pool = Core::StaticRef<StaticBoundsPoolHeader*>(0x016D7028);
        for (int32_t i = 0; i < pool->size; ++i)
        {
            const uint8_t* slot = GetPoolSlot(pool, i);
            if (slot != nullptr && *reinterpret_cast<const uint32_t*>(slot + 0x08) == hash)
                return i;
        }
        return -1;
    }

    void* __cdecl GetSlotBoundsPtr(int slotIdx)
    {
        const auto* pool = Core::StaticRef<StaticBoundsPoolHeader*>(0x016D7028);
        uint8_t* slot = GetPoolSlot(pool, slotIdx);
        return (slot != nullptr) ? (slot + 0x10) : reinterpret_cast<void*>(static_cast<uintptr_t>(0x10u));
    }

    int __cdecl FindSlotByName(const char* name)
    {
        return FindSlotByHash(Core::Hook::Call<uint32_t>(0x007BDBF0, name));
    }

    bool __cdecl MarkIfPointInsideCallback(const float* pPos, void* pSlot)
    {
        return Core::Hook::Call<bool>(0x00C09670, pPos, pSlot);
    }

    void __cdecl UnloadSlot(int slotIdx)
    {
        Core::Hook::Call<void>(0x00C096A0, slotIdx);
    }

    void* __cdecl CreateBuildingPhInst(void* pBound, int16_t slotIdx)
    {
        return Core::Hook::Call<void*>(0x00C09720, pBound, static_cast<int>(slotIdx));
    }

    void* __cdecl InitSlotBoundsAndInstances(int slotIdx)
    {
        const auto* pool = Core::StaticRef<StaticBoundsPoolHeader*>(0x016D7028);
        uint8_t* slot = GetPoolSlot(pool, slotIdx);

        auto expandAabb = [](float* dstMin, float* dstMax, const float* srcBound) {
            const float bMax[3] = { srcBound[8], srcBound[9], srcBound[10] };
            const float bMin[3] = { srcBound[4], srcBound[5], srcBound[6] };
            for (int axis = 0; axis < 3; ++axis)
            {
                if (bMax[axis] <= dstMin[axis]) dstMin[axis] = bMax[axis];
                if (dstMax[axis] <= bMax[axis]) dstMax[axis] = bMax[axis];
            }
            for (int axis = 0; axis < 3; ++axis)
            {
                if (bMin[axis] <= dstMin[axis]) dstMin[axis] = bMin[axis];
                if (dstMax[axis] <= bMin[axis]) dstMax[axis] = bMin[axis];
            }
        };

        auto* slotMin = reinterpret_cast<float*>(slot + 0x10);
        auto* slotMax = reinterpret_cast<float*>(slot + 0x20);
        if (slotMin[0] > slotMax[0] || slotMin[1] > slotMax[1] || slotMin[2] > slotMax[2])
        {
            const auto* boundRes = *reinterpret_cast<const uint8_t* const*>(slot);
            const auto* boundObj = *reinterpret_cast<const uint8_t* const*>(boundRes + 0x08);
            if (boundObj[0x04] == 12u)
            {
                const uint16_t count = *reinterpret_cast<const uint16_t*>(boundObj + 0x92);
                const auto* const* children = *reinterpret_cast<const float* const* const*>(boundObj + 0x80);
                for (uint16_t i = 0; i < count; ++i)
                    if (children[i] != nullptr) expandAabb(slotMin, slotMax, children[i]);
            }
            else
                expandAabb(slotMin, slotMax, reinterpret_cast<const float*>(boundObj));
        }

        const auto* boundRes2 = *reinterpret_cast<const uint8_t* const*>(slot);
        auto* boundObj2 = *reinterpret_cast<uint8_t**>(const_cast<uint8_t*>(boundRes2) + 0x08);
        void* result = nullptr;
        if (boundObj2[0x04] == 12u)
        {
            const uint16_t count = *reinterpret_cast<const uint16_t*>(boundObj2 + 0x92);
            const size_t allocBytes = (static_cast<size_t>(count) > (SIZE_MAX / sizeof(void*)))
                ? static_cast<size_t>(-1) : static_cast<size_t>(count) * sizeof(void*);
            auto** arr = Core::Hook::Call<void**>(0x004011D0, allocBytes);
            *reinterpret_cast<void***>(slot + 0x30) = arr;
            result = arr;

            auto** children = *reinterpret_cast<void***>(boundObj2 + 0x80);
            for (uint16_t i = 0; i < count; ++i)
            {
                auto** outArr = *reinterpret_cast<void***>(slot + 0x30);
                if (children[i] != nullptr)
                {
                    result = CreateBuildingPhInst(children[i], static_cast<int16_t>(slotIdx));
                    outArr[i] = result;
                }
                else
                {
                    outArr[i] = nullptr;
                    result = outArr;
                }
            }
        }
        else
        {
            result = CreateBuildingPhInst(boundObj2, static_cast<int16_t>(slotIdx));
            *reinterpret_cast<void**>(slot + 0x30) = result;
        }
        return result;
    }

    bool __cdecl LoadBoundBoxFromCache(const void* pDesc)
    {
        const auto* words = reinterpret_cast<const uint32_t*>(pDesc);
        const int slotIdx = FindSlotByHash(words[0]);
        if (slotIdx != -1)
        {
            const auto* f = reinterpret_cast<const float*>(pDesc);
            const float ptA[3] = { f[1], f[2], f[3] };
            const float ptB[3] = { f[4], f[5], f[6] };

            const int archIdx = CStreaming::GetModelArchiveIndex(slotIdx, Core::StaticRef<int32_t>(0x00F3F224));
            const auto* archTable = reinterpret_cast<const uint8_t*>(Core::Rebase(0x0121E076));
            if (archIdx == -1 || archTable[static_cast<size_t>(archIdx) * 160u] == 0u)
            {
                auto expandPt = [slotIdx](const float pt[3]) {
                    auto* aabb = reinterpret_cast<float*>(GetSlotBoundsPtr(slotIdx));
                    for (int axis = 0; axis < 3; ++axis)
                    {
                        if (pt[axis] <= aabb[axis])     aabb[axis]     = pt[axis];
                        if (aabb[axis + 4] <= pt[axis]) aabb[axis + 4] = pt[axis];
                    }
                };
                expandPt(ptA);
                expandPt(ptB);
            }
        }
        return true;
    }

    void __cdecl MarkBoundsAtPos(const void* pPos)
    {
        Core::Hook::CallMethod<void>(0x008DE130, Core::StaticRef<void*>(0x016D702C), pPos, reinterpret_cast<void*>(Core::Rebase(0x00C09670)));
    }

    bool __cdecl MarkIfPointNearCallback(const float* pPos, void* pSlot)
    {
        return Core::Hook::Call<bool>(0x00C09D60, pPos, pSlot);
    }

    void* __cdecl InitPool(int count, const char* name)
    {
        void* mem = Core::Hook::Call<void*>(0x004011D0, 28);
        void* poolObj = (mem != nullptr) ? Core::Hook::CallMethod<void*>(0x00C72F10, mem, count, name, 64) : nullptr;
        Core::StaticRef<void*>(0x016D7028) = poolObj;
        return poolObj;
    }

    void __cdecl RemoveSlot(int slotIdx)
    {
        auto* pool = Core::StaticRef<StaticBoundsPoolHeader*>(0x016D7028);
        uint8_t* slot = GetPoolSlot(pool, slotIdx);
        if (*reinterpret_cast<void**>(slot) != nullptr)
        {
            UnloadSlot(slotIdx);
            pool = Core::StaticRef<StaticBoundsPoolHeader*>(0x016D7028);
        }
        Core::Hook::CallMethod<void>(0x00C79660, pool, GetPoolSlot(pool, slotIdx));
    }

    void __cdecl RebuildAllBounds()
    {
        auto* pool = Core::StaticRef<StaticBoundsPoolHeader*>(0x016D7028);
        for (int32_t i = 0; i < pool->size; ++i)
        {
            if (GetPoolSlot(pool, i) != nullptr)
            {
                if (CStreaming::IsModelArchiveMounted(i, Core::StaticRef<int32_t>(0x00F3F224)))
                {
                    pool = Core::StaticRef<StaticBoundsPoolHeader*>(0x016D7028);
                    auto* slot = reinterpret_cast<float*>(GetPoolSlot(pool, i));
                    const float posMax = Core::StaticRef<float>(0x00EBDECC);
                    const float negMax = Core::StaticRef<float>(0x00EBDED8);
                    slot[4] = posMax; slot[5] = posMax; slot[6]  = posMax; slot[7]  = 0.0f;
                    slot[8] = negMax; slot[9] = negMax; slot[10] = negMax; slot[11] = 0.0f;
                    Core::Hook::Call<void>(0x00A722F0, i, 0);
                    CStreaming::LoadAllRequestedModels(false);
                    Core::Hook::Call<void>(0x008D50A0, i);
                }
                pool = Core::StaticRef<StaticBoundsPoolHeader*>(0x016D7028);
            }
        }
    }

    bool __cdecl SetSlotBound(int slotIdx, void* pBound)
    {
        const auto* pool = Core::StaticRef<StaticBoundsPoolHeader*>(0x016D7028);
        auto** slot = reinterpret_cast<void**>(GetPoolSlot(pool, slotIdx));
        *slot = pBound;
        if (pBound != nullptr) InitSlotBoundsAndInstances(slotIdx);
        return *slot != nullptr;
    }

    void __cdecl UpdateStreaming(const float* pFocusPos, bool bKeepSecondary)
    {
        Core::StaticRef<float>(0x016D7040) = pFocusPos[0];
        Core::StaticRef<float>(0x016D7044) = pFocusPos[1];
        Core::StaticRef<float>(0x016D7048) = pFocusPos[2];
        Core::StaticRef<float>(0x016D704C) = pFocusPos[3];

        MarkBoundsAtPos(pFocusPos);
        if (Core::StaticRef<uint8_t>(0x016D7030) != 0u)
            MarkBoundsAtPos(reinterpret_cast<const void*>(Core::Rebase(0x00F3F280)));

        Core::StaticRef<float>(0x016D7034) = 40.0f - Core::StaticRef<float>(0x00F3F228);

        const auto* entry = Core::StaticRef<const uint8_t*>(0x01544AD0) + 4;
        for (int i = 0; i < 256; ++i, entry += 0x2C)
        {
            uint8_t* ent = nullptr;
            const uint8_t type = entry[0];
            if (type == 1u)
            {
                ent = Core::Hook::CallMethod<uint8_t*>(0x00426700, Core::StaticRef<void*>(0x01619240), *reinterpret_cast<const uint32_t*>(entry + 4));
                if (ent == nullptr || (*reinterpret_cast<const uint32_t*>(ent + 0x28) & 0x7C00u) == 0x0C00u) continue;
            }
            else if (type == 2u)
            {
                ent = Core::Hook::CallMethod<uint8_t*>(0x00426700, Core::StaticRef<void*>(0x018A82AC), *reinterpret_cast<const uint32_t*>(entry + 4));
                if (ent != nullptr)
                {
                    const uint32_t pedState = *reinterpret_cast<const uint32_t*>(ent + 0xA84);
                    if (pedState == 1u || pedState == 2u) continue;
                }
            }
            else continue;

            if (ent != nullptr && CallVTable<bool>(ent, 0xE0))
            {
                const uint32_t flags = *reinterpret_cast<const uint32_t*>(ent + 0x24);
                if ((flags & 4u) == 0u && (flags & 0x10u) == 0u)
                {
                    auto* mat = *reinterpret_cast<uint8_t**>(ent + 0x20);
                    const void* posPtr = (mat != nullptr) ? (mat + 0x30) : (ent + 0x10);
                    Core::Hook::CallMethod<void>(0x008DE130, Core::StaticRef<void*>(0x016D702C), posPtr, reinterpret_cast<void*>(Core::Rebase(0x00C09D60)));
                }
            }
        }

        auto* pool = Core::StaticRef<StaticBoundsPoolHeader*>(0x016D7028);
        for (int32_t i = 0; i < pool->size; ++i)
        {
            if (GetPoolSlot(pool, i) == nullptr) continue;
            auto* slotFlags = Core::StaticRef<uint8_t*>(0x016D703C);
            const uint8_t f = slotFlags[i];
            if ((f & 3u) != 0u)
            {
                Core::Hook::Call<void>(0x00A722F0, i, 24);
                slotFlags = Core::StaticRef<uint8_t*>(0x016D703C);
                slotFlags[i] = static_cast<uint8_t>((slotFlags[i] & 0xFCu) | 4u);
                pool = Core::StaticRef<StaticBoundsPoolHeader*>(0x016D7028);
            }
            else if ((f & 4u) != 0u)
            {
                Core::Hook::Call<void>(0x008D50A0, i);
                slotFlags = Core::StaticRef<uint8_t*>(0x016D703C);
                slotFlags[i] &= static_cast<uint8_t>(~4u);
                pool = Core::StaticRef<StaticBoundsPoolHeader*>(0x016D7028);
            }
        }

        if (!bKeepSecondary) Core::StaticRef<uint8_t>(0x016D7030) = 0u;
    }

    void InjectHooks()
    {
        Core::Hook::Install(0x00C09390, &DestroyPhInst);
        Core::Hook::Install(0x00C093E0, &SetBoundAndNotify);
        Core::Hook::Install(0x00C09470, &DestroySlotInstances);
        Core::Hook::Install(0x00C09500, &SaveAllBounds);
        Core::Hook::Install(0x00C095A0, &GetSlotBound);
        Core::Hook::Install(0x00C095D0, &FindSlotByHash);
        Core::Hook::Install(0x00C09620, &GetSlotBoundsPtr);
        Core::Hook::Install(0x00C09650, &FindSlotByName);
        Core::Hook::Install(0x00C09880, &InitSlotBoundsAndInstances);
        Core::Hook::Install(0x00C09BA0, &LoadBoundBoxFromCache);
        Core::Hook::Install(0x00C09D40, &MarkBoundsAtPos);
        Core::Hook::Install(0x00C09DA0, &InitPool);
        Core::Hook::Install(0x00C09DE0, &RemoveSlot);
        Core::Hook::Install(0x00C09E90, &RebuildAllBounds);
        Core::Hook::Install(0x00C09F70, &SetSlotBound);
        Core::Hook::Install(0x00C09FB0, &UpdateStreaming);
    }
} // namespace CStaticBoundsStore

void CBike::InjectHooks()
{
    Core::Log::Info("[CBike] Installing CBike & TU-adjacent CStaticBoundsStore hooks...");

    if (!PatchBikeVTableEntry(0x00C03390, MethodToVoidPtr(&CBike::GetSubObj1420)))
        Core::Hook::Install(0x00C03390, &CBike::GetSubObj1420);

    PatchBikeVTableEntry(0x00C033A0, MethodToVoidPtr(&CBike::GetRideHeight));
    PatchBikeVTableEntry(0x00C03560, MethodToVoidPtr(&CBike::IsMovingAndEligibleForCleanup));
    PatchBikeVTableEntry(0x00C03630, MethodToVoidPtr(&CBike::ProcessPostPhysicsUpdate));

    Core::Hook::Install(0x00C042A0, &UpdatePrevForward_PreserveEcxThunk);

    Core::Hook::Install(0x00C03330, &CBike::Dtor);
    Core::Hook::Install(0x00C033B0, &CBike::SetModelIndex);
    Core::Hook::Install(0x00C03420, &CBike::SetupWheels);
    Core::Hook::Install(0x00C03510, &CBike::InitFragAndPhysics);
    Core::Hook::Install(0x00C035E0, &CBike::SetupDoors);
    Core::Hook::Install(0x00C03650, &CBike::TriggerHorn);
    Core::Hook::Install(0x00C036E0, &CBike::ProcessAIHorn);
    Core::Hook::Install(0x00C03730, &CBike::SetOnStand);
    Core::Hook::Install(0x00C037D0, &CBike::IsBikeActiveOrLeaning);
    Core::Hook::Install(0x00C03830, &CBike::Ctor);
    Core::Hook::Install(0x00C03990, &CBike::UpdateDamageBoneTable);
    Core::Hook::Install(0x00C039E0, &CBike::UpdateWheelBounds);
    Core::Hook::Install(0x00C03DD0, &CBike::ProcessWheelCollisions);
    Core::Hook::Install(0x00C04440, &CBike::ProcessPitchAndWheeliePhysics);
    Core::Hook::Install(0x00C04D70, &CBike::UpdateRiderLean);
    Core::Hook::Install(0x00C04E30, &CBike::PreRender);
    Core::Hook::Install(0x00C05530, &CBike::ProcessDriverInputs);
    Core::Hook::Install(0x00C05890, &CBike::BlowUpCar);
    Core::Hook::Install(0x00C05B10, &CBike::UpdateHornTimer);
    Core::Hook::Install(0x00C05B70, &CBike::SetHeading);
    Core::Hook::Install(0x00C05BE0, &CBike::CreateNetObject);
    Core::Hook::Install(0x00C05C30, &CBike::ProcessControl);
    Core::Hook::Install(0x00C05FA0, &CBike::SyncPhysicsMatrix);
    Core::Hook::Install(0x00C06930, &CBike::ProcessControlInputs);
    Core::Hook::Install(0x00C06D00, &CBike::ScalarDeletingDestructor);
    Core::Hook::Install(0x00C06D30, &CBike::ProcessPhysics);
    Core::Hook::Install(0x00C09290, &CBike::PlaceOnRoadProperly);

    CStaticBoundsStore::InjectHooks();

    Core::Log::Info("[CBike] Hooks installed (32/34 CBike + 16/20 CStaticBoundsStore active; 6 safely on original).");
}
