#include "StdInc.h"

#include "Game/Heli.h"
#include "Game/Clock.h"
#include "Game/General.h"
#include "Game/Ped.h"
#include "Game/PedIntelligence.h"
#include "Game/PlayerInfo.h"
#include "Game/Streaming.h"
#include "Game/Timer.h"
#include "Game/Wanted.h"
#include "Game/WeaponInfo.h"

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

    bool PatchHeliVTableEntry(uintptr_t origGameAddr, void* replacement)
    {
        auto** vtable = reinterpret_cast<void**>(Core::Rebase(CHeli::kVTableAddr));
        void* const target = reinterpret_cast<void*>(Core::Rebase(origGameAddr));
        bool patched = false;

        for (size_t slot = 0; slot < CHeli::kVTableSlots; ++slot)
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

    struct RotorCollisionEntry
    {
        CEntity* pHeli;
        CEntity* pOther;
        uint8_t  pad08[0x08];
        float    normal[4];
        float    worldPos[4];
        float    localOffset[4];
        float    impulse[4];
        int32_t  myComponent;
        int32_t  otherComponent;
        int32_t  materialId;
        uint32_t pad5C;
    };
    static_assert(sizeof(RotorCollisionEntry) == 0x60, "RotorCollisionEntry size mismatch");

    struct VehiclePoolHeader
    {
        uint8_t* items;
        int8_t*  flags;
        int32_t  size;
        int32_t  stride;
        int32_t  firstFree;
        int32_t  usedCount;
    };

    __declspec(naked) void CopyVec3WithW_LtcgThunk()
    {
        __asm
        {
            push ecx
            push edx
            sub  esp, 4
            movss [esp], xmm0
            push ecx
            push eax
            call CHeliAux::CopyVec3WithW
            pop  edx
            pop  ecx
            ret
        }
    }
} // namespace

// 1. 0x008B8460 — CHeli::Ctor
CHeli* CHeli::Ctor(int createdBy)
{
    CAutomobile::Ctor(createdBy);
    BaseField<void*>(0x00) = reinterpret_cast<void*>(Core::Rebase(kVTableAddr));

    Core::Hook::CallMethod<void>(0x0098DD80, m_searchlightNoise);

    BaseField<uint8_t>(0x0F6D) &= static_cast<uint8_t>(~0x10u);

    m_fYawControl        = 0.0f;
    m_fPitchControl      = 0.0f;
    m_fRollControl       = 0.0f;
    m_fThrottleControl   = 0.0f;
    m_fKbPitchAccum      = 0.0f;
    m_fKbRollAccum       = 0.0f;
    m_fMainRotorSpeed    = 0.0f;
    m_fMainRotorAngle    = 0.0f;
    m_fTailRotorAngle    = 0.0f;
    m_nLastKbPitchTimeMs = 0u;
    m_nLastKbRollTimeMs  = 0u;
    m_bMouseControlActive = 0u;

    BaseField<uint32_t>(0x1354) = 4u;

    m_vTailRotorOffset.x = 0.0f;
    m_vTailRotorOffset.y = 0.0f;
    m_vTailRotorOffset.z = 0.0f;

    m_nHeliFlags &= 0xF0u;
    BaseField<uint32_t>(0x0118) |= 0x8000u;

    m_fMainRotorHealth = 1000.0f;
    m_fTailRotorHealth = 1000.0f;
    m_fTailBoomHealth  = 1000.0f;
    m_fUnk1F50         = 10.0f;

    m_nPoliceHeliSlot       = 0;
    m_fSearchlightIntensity = 0.0f;
    m_fWeaponSpinUp         = 0.0f;
    m_nNumRappelPeds        = 4u;
    m_nMainRotorChildIdx    = -1;
    m_nTailRotorChildIdx    = -1;
    m_nTailBoomGroupIdx     = -1;
    std::memset(m_nUnk1F56, 0, sizeof(m_nUnk1F56));
    m_nTargetPlayerIndex    = -1;

    m_nSearchlightLastSampleMs = Core::StaticRef<uint32_t>(0x011DDE74);
    for (int i = 0; i < 6; ++i)
    {
        m_afSearchlightHistoryX[i] = 0.0f;
        m_afSearchlightHistoryY[i] = 0.0f;
        m_afSearchlightHistoryZ[i] = 0.0f;
    }

    BaseField<uint8_t>(0x0F68) |= 0x08u;
    m_nUnk1F54       = 0u;
    m_bSearchlightOn = 0u;

    const int rnd = Core::Hook::Call<int>(0x00D0D21A);
    BaseField<uint8_t>(0x0F6D) &= static_cast<uint8_t>(~0x20u);
    m_fUnk1FC0 = static_cast<float>(rnd) * Core::StaticRef<float>(0x00EBE17C) * 6.0f + 2.0f;

    m_fCurrentHeading = 0.0f;
    m_fCurrentPitch   = 0.0f;
    m_bTailBoomBreakEffectTriggered = 0u;

    m_pPrimaryWeapon          = nullptr;
    m_nWeaponBarrelIndex      = 0u;
    m_nSearchlightProbeHandle = 0u;
    m_bSearchlightBlocked     = 0u;
    m_pLeaderHeli             = nullptr;
    m_pSearchlightTarget      = nullptr;

    m_vWeaponAimPoint.x = 0.0f;
    m_vWeaponAimPoint.y = 0.0f;
    m_vWeaponAimPoint.z = 0.0f;
    return this;
}

// 2. 0x008B86C0 — CHeli::GetFragInst
void* CHeli::GetFragInst() { return BaseField<void*>(0x0E14); }

// 3. 0x008B86D0 — CHeli::CanBeConvertedToDummy
uint8_t CHeli::CanBeConvertedToDummy() { return CVehicle::CanBeConvertedToDummy(1u, 1u, 1, 1, 1u, 0, 0); }

// 4. 0x008B86F0 — CHeli::CanUseHeliPhysics
int CHeli::CanUseHeliPhysics()
{
    return ((BaseField<uint8_t>(0x0118) & 0x08u) == 0u && (BaseField<uint8_t>(0x0F6D) & 0x10u) == 0u) ? 1 : 0;
}

// 5. 0x008B8710 — CHeli::GetGroundZOffset
float CHeli::GetGroundZOffset() { return BaseField<float>(0x14D0); }

// 6. 0x008B8720 — CHeli::GetDummyCollider
void* CHeli::GetDummyCollider()
{
    if (BaseField<void*>(0x0038) == BaseField<void*>(0x1480))
        return BaseField<void*>(0x1484);
    return nullptr;
}

// 7. 0x008B8740 — CHeli::ReturnFalse1Arg
uint8_t CHeli::ReturnFalse1Arg(int unusedArg) { (void)unusedArg; return 0u; }

// 8. 0x008B8750 — CHeli::SetupDoors
void CHeli::SetupDoors()
{
    BaseField<uint8_t*>(0x0FD8) = BasePtr(0x1DC0);
    BaseField<int32_t>(0x0FDC)  = 0;

    auto getBoneTable = [this]() -> const int32_t* {
        const int16_t modelIdx = BaseField<int16_t>(0x002E);
        const auto* const* modelInfoPtrs = reinterpret_cast<const uint8_t* const*>(Core::Rebase(0x015F73B0));
        return *reinterpret_cast<const int32_t* const*>(modelInfoPtrs[modelIdx] + 0xCC);
    };

    auto addDoor = [this](int boneSlot, float minAngle, float maxAngle, uint32_t flags) {
        uint8_t* pDoor = BaseField<uint8_t*>(0x0FD8) + static_cast<size_t>(BaseField<int32_t>(0x0FDC)) * 0x34u;
        Core::Hook::CallMethod<void>(0x00A5DE20, pDoor, this, boneSlot, minAngle, maxAngle, flags);
        ++BaseField<int32_t>(0x0FDC);
    };

    if (getBoneTable()[5] > -1) addDoor(5, Core::StaticRef<float>(0x00D6B3A4), 0.0f, 0x10002u);
    if (getBoneTable()[7] > -1) addDoor(7, Core::StaticRef<float>(0x00D6B3A0), 0.0f, 0x10002u);
    if (getBoneTable()[6] > -1) addDoor(6, -1.0f, 0.0f, 4u);
    if (getBoneTable()[8] > -1) addDoor(8, -1.0f, 0.0f, 4u);
}

// 9. 0x008B8890 — CHeli::IsHeliActive
bool CHeli::IsHeliActive()
{
    if ((BaseField<uint32_t>(0x0028) & 0x7C00u) == 0x0C00u)
        return false;
    if (m_fThrottleControl == 0.0f && m_fYawControl == 0.0f && m_fPitchControl == 0.0f && m_fRollControl == 0.0f)
        return CVehicle::CountActiveSubObjFD0() == 0;
    return true;
}

// 10. 0x008B8900 — CHeli::BreakMainRotor
void CHeli::BreakMainRotor()
{
    void* fragInst = BaseField<void*>(0x0E14);
    if (fragInst != nullptr && m_nMainRotorChildIdx > -1)
    {
        if (!Core::Hook::CallMethod<bool>(0x00517AA0, fragInst, static_cast<int>(m_nMainRotorChildIdx)))
        {
            Core::Hook::CallMethod<void>(0x00C7E350, reinterpret_cast<void*>(Core::Rebase(0x01706EB0)), this, 0);
            Core::Hook::CallMethod<void>(0x00518180, BaseField<void*>(0x0E14), static_cast<int>(m_nMainRotorChildIdx));
            m_fMainRotorHealth = 0.0f;
            Core::Hook::CallMethod<void>(0x00AED650, BasePtr(0x0260));
            BaseField<uint8_t>(0x0F64) &= static_cast<uint8_t>(~0x08u);
            m_fMainRotorSpeed = 0.0f;
        }
    }
}

// 11. 0x008B8970 — CHeli::BreakTailRotor
void CHeli::BreakTailRotor()
{
    void* fragInst = BaseField<void*>(0x0E14);
    if (fragInst != nullptr && m_nTailRotorChildIdx > -1)
    {
        if (!Core::Hook::CallMethod<bool>(0x00517AA0, fragInst, static_cast<int>(m_nTailRotorChildIdx)))
        {
            Core::Hook::CallMethod<void>(0x00C7E350, reinterpret_cast<void*>(Core::Rebase(0x01706EB0)), this, 1);
            Core::Hook::CallMethod<void>(0x00AED780, BasePtr(0x0260));
            Core::Hook::CallMethod<void>(0x00518180, BaseField<void*>(0x0E14), static_cast<int>(m_nTailRotorChildIdx));
            m_fTailRotorHealth = 0.0f;
        }
    }
}

// 12. 0x008B89D0 — CHeli::BreakTailBoom
void CHeli::BreakTailBoom()
{
    void* fragInst = BaseField<void*>(0x0E14);
    if (fragInst != nullptr && m_nTailBoomGroupIdx > -1)
    {
        if (!Core::Hook::CallMethod<bool>(0x00517A60, fragInst, static_cast<int>(m_nTailBoomGroupIdx)))
        {
            void* brokenInst = Core::Hook::CallMethod<void*>(
                0x00517E00, BaseField<void*>(0x0E14), static_cast<int>(m_nTailBoomGroupIdx));
            if (brokenInst != nullptr)
            {
                auto* brokenEntity = Core::Hook::Call<CEntity*>(0x00A72220, brokenInst);
                if (brokenEntity != nullptr)
                {
                    Core::Hook::CallMethod<void>(
                        0x00C7C690, reinterpret_cast<void*>(Core::Rebase(0x01706EB0)), brokenEntity);
                    Core::Hook::CallMethod<void>(0x00AED520, BasePtr(0x0260));
                }
            }
            m_fTailBoomHealth = 0.0f;
        }
    }
}

// 13-15
int CHeli::IsTailBoomBroken()
{
    void* fragInst = BaseField<void*>(0x0E14);
    return (fragInst != nullptr && m_nTailBoomGroupIdx > -1
            && Core::Hook::CallMethod<bool>(0x00517A60, fragInst, static_cast<int>(m_nTailBoomGroupIdx))) ? 1 : 0;
}

int CHeli::IsMainRotorBroken()
{
    void* fragInst = BaseField<void*>(0x0E14);
    return (fragInst != nullptr && m_nMainRotorChildIdx > -1
            && Core::Hook::CallMethod<bool>(0x00517AA0, fragInst, static_cast<int>(m_nMainRotorChildIdx))) ? 1 : 0;
}

int CHeli::IsTailRotorBroken()
{
    void* fragInst = BaseField<void*>(0x0E14);
    return (fragInst != nullptr && m_nTailRotorChildIdx > -1
            && Core::Hook::CallMethod<bool>(0x00517AA0, fragInst, static_cast<int>(m_nTailRotorChildIdx))) ? 1 : 0;
}

// 16. 0x008B8AD0 — CHeli::SetSearchlightTarget
void CHeli::SetSearchlightTarget(CEntity* pTarget)
{
    if (m_pSearchlightTarget != pTarget)
    {
        if (m_pSearchlightTarget != nullptr)
            m_pSearchlightTarget->CleanUpOldReference(&m_pSearchlightTarget);
        m_pSearchlightTarget = pTarget;
        if (pTarget != nullptr)
            pTarget->RegisterReference(&m_pSearchlightTarget);
    }
}

// 17. 0x008B8B00 — CHeli::InitRotorDamageQueue
void __cdecl CHeli::InitRotorDamageQueue()
{
    Core::StaticRef<int32_t>(0x0127FCC4) = 0;
    auto* entries = reinterpret_cast<RotorCollisionEntry*>(Core::Rebase(0x0127FCD0));
    for (int i = 0; i < 20; ++i)
    {
        entries[i].pHeli  = nullptr;
        entries[i].pOther = nullptr;
    }
    Core::StaticRef<uint8_t>(0x00F221EC) = 1u;
}

// 18. 0x008B8B30 — CHeli::ClearRotorDamageQueue
void __cdecl CHeli::ClearRotorDamageQueue()
{
    Core::StaticRef<int32_t>(0x0127FCC4) = 0;
    auto* entries = reinterpret_cast<RotorCollisionEntry*>(Core::Rebase(0x0127FCD0));
    for (int i = 0; i < 20; ++i)
    {
        if (entries[i].pHeli != nullptr) entries[i].pHeli->CleanUpOldReference(&entries[i].pHeli);
        if (entries[i].pOther != nullptr) entries[i].pOther->CleanUpOldReference(&entries[i].pOther);
        entries[i].pHeli  = nullptr;
        entries[i].pOther = nullptr;
    }
}

// 19. 0x008B8B80 — CHeli::CheckMissionTargetAndReturnFalse
bool CHeli::CheckMissionTargetAndReturnFalse()
{
    Core::Hook::CallMethod<void*>(0x00A33550, BasePtr(0x0E98));
    return false;
}

// 20. 0x008B8BA0 — CHeli::SetPoliceHelisEnabled
uint8_t __cdecl CHeli::SetPoliceHelisEnabled(uint8_t bEnable)
{
    Core::StaticRef<uint8_t>(0x00F221EC) = bEnable;
    return bEnable;
}

// 21. 0x008B8BB0 — CHeli::ProcessRotorSpeed
void CHeli::ProcessRotorSpeed()
{
    const uint8_t flagsF64 = BaseField<uint8_t>(0x0F64);
    const uint32_t status = (BaseField<uint32_t>(0x0028) >> 10) & 0x1Fu;
    const float dt = Core::StaticRef<float>(0x011DDE7C);

    if ((flagsF64 & 0x08u) != 0u && (status < 2u || (m_nHeliFlags & 0x08u) != 0u))
    {
        m_fMainRotorSpeed = std::min(m_fMainRotorSpeed + dt * 0.2f, 1.0f);
    }
    else
    {
        if ((flagsF64 & 0x10u) == 0u)
        {
            const auto* link = reinterpret_cast<const uint32_t*>(CVehicle::FindOrAllocateLink(1, 0));
            if (*link == 0u) CVehicle::ClearUnkFlagsF64_1344();
        }
        if ((BaseField<uint8_t>(0x0118) & 1u) != 0u && BaseField<float>(0x14FC) > 0.0f)
            m_fMainRotorSpeed = 0.0f;

        m_fMainRotorSpeed = std::max(m_fMainRotorSpeed - dt * 0.1f, 0.0f);

        const auto* mat = BaseField<const float*>(0x0020);
        float velBuf[4] = {};
        const auto* vel = CallVTable<const float*>(this, 0xEC, velBuf);
        if ((vel[2] * mat[10] + vel[1] * mat[9] + vel[0] * mat[8]) < -2.0f
            && m_fMainRotorSpeed > 0.0f && m_fMainRotorSpeed < 0.5f)
        {
            m_fMainRotorSpeed = std::min(m_fMainRotorSpeed + dt * 2.0f, 0.5f);
        }
    }

    if (m_fMainRotorSpeed > 0.30000001f && m_fMainRotorHealth > 0.0f)
        Core::Hook::CallMethod<void>(0x00C7BAB0, reinterpret_cast<void*>(Core::Rebase(0x01706EB0)), this);
}

// 22. 0x008B8D50 — CHeli::IsPrimaryWeaponFiring
bool CHeli::IsPrimaryWeaponFiring(CPed* pDriver)
{
    const int32_t modelIdx = BaseField<int16_t>(0x002E);
    if ((modelIdx != Core::StaticRef<int32_t>(0x012304E4)
         && modelIdx != Core::StaticRef<int32_t>(0x01230610)
         && modelIdx != Core::StaticRef<int32_t>(0x01230364)
         && modelIdx != Core::StaticRef<int32_t>(0x01230AD8))
        || (BaseField<uint32_t>(0x0028) & 0x7C00u) != 0u || pDriver == nullptr)
        return false;

    const auto* pad = Core::Hook::CallMethod<const uint8_t*>(0x009BE5D0, pDriver);
    if (pad == nullptr) return false;
    const auto* playerInfo = *reinterpret_cast<const uint8_t* const*>(reinterpret_cast<const uint8_t*>(pDriver) + 0x228);
    if (playerInfo[0x550] == 0u) return false;
    return pad[0x290E] != pad[0x290C];
}

// 23. 0x008B8DD0 — CHeli::IsSecondaryWeaponFiring
bool CHeli::IsSecondaryWeaponFiring(CPed* pDriver)
{
    const int32_t modelIdx = BaseField<int16_t>(0x002E);
    if ((modelIdx != Core::StaticRef<int32_t>(0x01230364) && modelIdx != Core::StaticRef<int32_t>(0x01230AD8))
        || (BaseField<uint32_t>(0x0028) & 0x7C00u) != 0u || pDriver == nullptr)
        return false;

    const auto* pad = Core::Hook::CallMethod<const uint8_t*>(0x009BE5D0, pDriver);
    if (pad == nullptr) return false;
    const auto* pedBytes = reinterpret_cast<const uint8_t*>(pDriver);
    const auto* playerInfo = *reinterpret_cast<const uint8_t* const*>(pedBytes + 0x228);
    if (playerInfo[0x550] == 0u || Core::StaticRef<uint8_t>(0x01724286) != 0u) return false;
    if (Core::StaticRef<int32_t>(0x010F8044) == 2 && *reinterpret_cast<const int32_t*>(pedBytes + 0xEF4) > 0)
        return false;
    return pad[0x296E] != pad[0x296C] || static_cast<uint8_t>(pad[0x320E] ^ pad[0x320C]) > 0x7Fu;
}

// 24. 0x008B8E70 — CHeli::CalcMinFlightHeight
float CHeli::CalcMinFlightHeight(float fTargetZ)
{
    const auto* mat = BaseField<const float*>(0x0020);
    const int32_t gridX = static_cast<int32_t>(std::floor(mat[12] * 0.02f + 60.0f));
    const int32_t gridY = static_cast<int32_t>(std::floor(mat[13] * 0.02f + 60.0f));
    const float mapZ = std::min(Core::Hook::Call<float>(0x00818150, gridX, gridY, 0) + 5.0f, 110.0f);
    return static_cast<float>(m_nPoliceHeliSlot) * 12.0f + std::max(fTargetZ, mapZ);
}

// 25. 0x008B8FC0 — CHeli::GetOrbitDirection
float CHeli::GetOrbitDirection() { return (m_nPoliceHeliSlot != 0) ? -1.0f : 1.0f; }

// 26. 0x008B8FE0 — CHeli::GetEntityPosition
float* CHeli::GetEntityPosition(float* pOutVec4)
{
    auto* mat = BaseField<float*>(0x0020);
    float* src = (mat != nullptr) ? (mat + 12) : reinterpret_cast<float*>(BasePtr(0x0010));
    pOutVec4[0] = src[0]; pOutVec4[1] = src[1]; pOutVec4[2] = src[2]; pOutVec4[3] = src[3];
    return src;
}

// 27. 0x008B9020 — CHeli::Dtor
void CHeli::Dtor()
{
    BaseField<void*>(0x00) = reinterpret_cast<void*>(Core::Rebase(kVTableAddr));

    if (m_pPrimaryWeapon != nullptr)
    {
        if (Core::StaticRef<int32_t>(0x010F8044) >= 2)
        {
            const int32_t modelIdx = BaseField<int16_t>(0x002E);
            if ((modelIdx == Core::StaticRef<int32_t>(0x01230364) || modelIdx == Core::StaticRef<int32_t>(0x01230AD8))
                && (m_nHeliFlags & 0x04u) != 0u)
            {
                const uint32_t weaponType = *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(m_pPrimaryWeapon) + 0x18);
                const auto* info1 = Core::Hook::Call<const uint8_t*>(0x00924E80, weaponType);
                void* info2 = Core::Hook::Call<void*>(0x00924E80, *reinterpret_cast<const uint32_t*>(info1 + 0xA8));
                if (info2 != nullptr)
                {
                    const int projModelIdx = Core::Hook::CallMethod<int>(0x00925120, info2);
                    if (projModelIdx > -1)
                    {
                        auto** modelInfoPtrs = reinterpret_cast<void**>(Core::Rebase(0x015F73B0));
                        Core::Hook::CallMethod<void>(0x0098E470, modelInfoPtrs[projModelIdx]);
                        m_nHeliFlags &= static_cast<uint8_t>(~0x04u);
                    }
                }
            }
        }
        void* pWeapon = m_pPrimaryWeapon;
        if (pWeapon != nullptr)
        {
            Core::Hook::CallMethod<void>(0x00976270, pWeapon);
            Core::Hook::Call<void>(0x005B1C10, pWeapon);
        }
        m_pPrimaryWeapon = nullptr;
    }

    if (m_pLeaderHeli != nullptr)
    {
        m_pLeaderHeli->CleanUpOldReference(&m_pLeaderHeli);
        m_pLeaderHeli = nullptr;
    }

    SetSearchlightTarget(nullptr);
    CAutomobile::Dtor();
}

// 28. 0x008B90F0 — CHeli::InitPhysics
int CHeli::InitPhysics()
{
    CAutomobile::InitPhysics();

    auto* fragInst = BaseField<uint8_t*>(0x0E14);
    auto getBoneTable = [this]() -> const int32_t* {
        const int16_t modelIdx = BaseField<int16_t>(0x002E);
        const auto* const* modelInfoPtrs = reinterpret_cast<const uint8_t* const*>(Core::Rebase(0x015F73B0));
        return *reinterpret_cast<const int32_t* const*>(modelInfoPtrs[modelIdx] + 0xCC);
    };

    auto lookupChild = [fragInst](int32_t boneId, int8_t& outIdx) {
        if (boneId > -1)
        {
            void* fragType = Core::Hook::CallMethod<void*>(0x0051DDD0, fragInst);
            const int16_t child = Core::Hook::Call<int16_t>(0x00A4B480, fragType, boneId);
            if (child > -1) outIdx = static_cast<int8_t>(child);
        }
    };

    lookupChild(getBoneTable()[89], m_nMainRotorChildIdx);
    if (m_nMainRotorChildIdx == -1) lookupChild(getBoneTable()[90], m_nMainRotorChildIdx);
    lookupChild(getBoneTable()[91], m_nTailRotorChildIdx);
    if (m_nTailRotorChildIdx == -1) lookupChild(getBoneTable()[92], m_nTailRotorChildIdx);

    const int32_t tailBoneId = getBoneTable()[40];
    int result = tailBoneId;
    if (tailBoneId > -1)
    {
        void* fragType = Core::Hook::CallMethod<void*>(0x0051DDD0, fragInst);
        const int16_t groupIdx = Core::Hook::Call<int16_t>(0x00A4B4C0, fragType, tailBoneId);
        result = static_cast<uint16_t>(groupIdx);
        if (groupIdx > -1)
        {
            m_nTailBoomGroupIdx = static_cast<int8_t>(groupIdx);
            const auto* fragType2 = Core::Hook::CallMethod<const uint8_t*>(0x0051DDD0, fragInst);
            const auto* const* groups = *reinterpret_cast<const uint8_t* const* const*>(fragType2 + 0xD0);
            const uint8_t* grp = groups[groupIdx];
            const int startChild = static_cast<int>(grp[0x10E]);
            const int endChild   = startChild + static_cast<int>(grp[0x10F]);
            result = startChild;
            if (startChild < endChild)
            {
                uint32_t mask = *reinterpret_cast<uint32_t*>(fragInst + 0xA4);
                for (int c = startChild; c < endChild; ++c) mask |= (1u << c);
                *reinterpret_cast<uint32_t*>(fragInst + 0xA4) = mask;
                result = static_cast<int>(mask);
            }
        }
    }
    return result;
}

// 29. 0x008B9290 — CHeli::ProcessControl
bool CHeli::ProcessControl()
{
    CAutomobile::ProcessControl();
    ProcessRotorSpeed();

    bool bSearchlightOn = false;
    bool bTrackingPlayer = false;

    if ((BaseField<uint32_t>(0x0028) & 0x7C00u) != 0x0C00u
        && (BaseField<uint8_t>(0x0F64) & 0x08u) != 0u
        && !Core::Hook::Call<bool>(0x009209C0)
        && (BaseField<void*>(0x0FA0) != nullptr || CallVTable<bool>(this, 0x144)))
    {
        auto* pWanted = Core::Hook::Call<CWanted*>(0x00817FD0);
        const bool wantedLow = pWanted->GetWantedLevel() < 3;
        bool playerInAircraft = false;
        if (!wantedLow)
        {
            const auto* playerVeh = Core::Hook::Call<const uint8_t*>(0x00817F80, 0);
            if (playerVeh != nullptr)
            {
                const uint32_t vehType = *reinterpret_cast<const uint32_t*>(
                    Core::Hook::Call<const uint8_t*>(0x00817F80, 0) + 0x1354);
                playerInAircraft = (vehType == 4u || vehType == 5u);
            }
        }

        const int32_t modelIdx = BaseField<int16_t>(0x002E);
        const bool isPoliceLightModel =
            modelIdx == Core::StaticRef<int32_t>(0x01230898)
            || modelIdx == Core::StaticRef<int32_t>(0x012309DC)
            || modelIdx == Core::StaticRef<int32_t>(0x012307E4)
            || modelIdx == Core::StaticRef<int32_t>(0x012303A0);

        if (!wantedLow && !playerInAircraft && (BaseField<uint8_t>(0x0F6F) & 4u) == 0u && isPoliceLightModel)
        {
            bSearchlightOn = true; bTrackingPlayer = true;
            SetSearchlightTarget(reinterpret_cast<CEntity*>(CPlayerInfo::FindPlayerPedFast()));
        }
        else if (BaseField<uint8_t>(0x0EBE) == 7u
                 && Core::Hook::CallMethod<CEntity*>(0x00A33550, BasePtr(0x0E98)) != nullptr
                 && (m_nHeliFlags & 0x02u) != 0u)
        {
            bSearchlightOn = true; bTrackingPlayer = false;
            SetSearchlightTarget(Core::Hook::CallMethod<CEntity*>(0x00A33550, BasePtr(0x0E98)));
        }
        else SetSearchlightTarget(nullptr);

        const int hour = CClock::GetGameClockHours();
        if ((BaseField<uint8_t>(0x0118) & 1u) != 0u || m_pSearchlightTarget == nullptr
            || (hour < 19 && hour >= 7) || Core::StaticRef<uint8_t>(0x01690C11) != 0u)
        {
            bSearchlightOn = false; bTrackingPlayer = false;
        }

        if (m_pSearchlightTarget != nullptr)
        {
            const auto* tgtBytes = reinterpret_cast<const uint8_t*>(m_pSearchlightTarget);
            const auto* tgtMat = *reinterpret_cast<const float* const*>(tgtBytes + 0x20);
            const float tgtZ = (tgtMat != nullptr) ? tgtMat[14] : *reinterpret_cast<const float*>(tgtBytes + 0x18);
            if (tgtZ > BaseField<const float*>(0x0020)[14]) { bSearchlightOn = false; bTrackingPlayer = false; }
        }
        m_bSearchlightOn = bSearchlightOn ? 1u : 0u;
    }
    else m_bSearchlightOn = 0u;

    CallVTable<void>(this, 0x1D0);

    if (BaseField<uint8_t>(0x0EBE) == 16u && m_nNumRappelPeds > 0u)
    {
        CheckMissionTargetAndReturnFalse();
        Core::Hook::CallMethod<void>(0x00A53E40, reinterpret_cast<void*>(Core::Rebase(0x01661CE0)), 28, static_cast<CEntity*>(this));
    }

    if ((Core::StaticRef<uint8_t>(0x01661EBC) & 1u) != 0u)
    {
        float chance = Core::StaticRef<float>(0x011DDE7C) * 0.1f;
        if (bTrackingPlayer) chance *= 2.0f;
        if (chance > static_cast<float>(Core::Hook::Call<int>(0x00D0D21A)) * Core::StaticRef<float>(0x00EBE17C))
            Core::Hook::CallMethod<void>(0x00A53E40, reinterpret_cast<void*>(Core::Rebase(0x01661CE0)), 21, static_cast<CEntity*>(this));
    }

    const auto* mat = BaseField<const float*>(0x0020);
    m_fCurrentHeading = Core::Hook::Call<float>(0x00A4E5D0, mat[4], mat[5]);
    const auto* mat2 = BaseField<const float*>(0x0020);
    m_fCurrentPitch = static_cast<float>(std::atan2(static_cast<double>(mat2[6]), static_cast<double>(std::sqrt(mat2[4] * mat2[4] + mat2[5] * mat2[5]))));

    if (m_fMainRotorSpeed > 0.1f)
        Core::Hook::Call<void>(0x00987730, 16, mat2 + 12, this, 0, 0, 0.0f);

    const int32_t modelIdx = BaseField<int16_t>(0x002E);
    if ((modelIdx == Core::StaticRef<int32_t>(0x012304E4) || modelIdx == Core::StaticRef<int32_t>(0x01230610))
        && m_nTailBoomGroupIdx > -1
        && Core::Hook::CallMethod<bool>(0x00517A60, BaseField<void*>(0x0E14), static_cast<int>(m_nTailBoomGroupIdx)))
    {
        const int32_t numWheels = BaseField<int32_t>(0x0FD4);
        auto* wheelsBase = BaseField<uint8_t*>(0x0FD0);
        for (int32_t i = 0; i < numWheels; ++i)
        {
            uint8_t* pWheel = wheelsBase + static_cast<size_t>(i) * 0x170u;
            if (pWheel != nullptr && (*reinterpret_cast<const uint32_t*>(pWheel + 0x164) & 0x1000u) != 0u)
            {
                const int16_t child = *reinterpret_cast<const int16_t*>(pWheel + 0x04);
                if (child > 0 && !Core::Hook::CallMethod<bool>(0x00517AA0, BaseField<void*>(0x0E14), static_cast<int>(child)))
                    Core::Hook::CallMethod<void>(0x00518180, BaseField<void*>(0x0E14), static_cast<int>(child));
            }
        }
    }
    return true;
}

// 30. 0x008B9610 — CHeli::UpdateSearchlight
void CHeli::UpdateSearchlight()
{
    if (m_bSearchlightOn == 0u || m_pSearchlightTarget == nullptr) return;

    const auto* tgtBytes = reinterpret_cast<const uint8_t*>(m_pSearchlightTarget);
    const auto* tgtMat = *reinterpret_cast<const float* const*>(tgtBytes + 0x20);
    const float* tgtPos = (tgtMat != nullptr) ? (tgtMat + 12) : reinterpret_cast<const float*>(tgtBytes + 0x10);
    float posX = tgtPos[0], posY = tgtPos[1], posZ = tgtPos[2];

    float velBuf[4] = {};
    const auto* vel = CallVTable<const float*>(m_pSearchlightTarget, 0xEC, velBuf);
    float velX = vel[0], velY = vel[1], velZ = vel[2];

    if (m_nSearchlightProbeHandle != 0u)
    {
        float probeHit[4] = {};
        const int probeStatus = Core::Hook::Call<int>(0x00BCA600, m_nSearchlightProbeHandle, probeHit);
        if (probeStatus == 0)
        {
            m_fSearchlightTargetX = probeHit[0]; m_fSearchlightTargetY = probeHit[1]; m_fSearchlightTargetZ = probeHit[2];
            m_bSearchlightBlocked = 1u;
            m_vSearchlightHitPos.x = probeHit[0]; m_vSearchlightHitPos.y = probeHit[1];
            m_vSearchlightHitPos.z = probeHit[2]; m_vSearchlightHitPos.w = probeHit[3];
            velX = velY = velZ = 0.0f;
            m_nSearchlightProbeHandle = 0u;
        }
        else if (probeStatus == 1 || probeStatus == 3)
        {
            m_nSearchlightProbeHandle = 0u; m_bSearchlightBlocked = 0u;
        }
    }

    float sampleX = posX, sampleY = posY, sampleZ = posZ;
    if (m_bSearchlightBlocked == 1u)
    {
        sampleX = m_vSearchlightHitPos.x; sampleY = m_vSearchlightHitPos.y; sampleZ = m_vSearchlightHitPos.z;
        velX = velY = velZ = 0.0f;
    }

    int32_t elapsedMs = static_cast<int32_t>(Core::StaticRef<uint32_t>(0x011DDE74) - m_nSearchlightLastSampleMs);
    bool bShifted = false;
    if (elapsedMs > 1000)
    {
        uint32_t steps = static_cast<uint32_t>(elapsedMs - 1001) / 1000u + 1u;
        const float predX = sampleX + velX * 2.0f, predY = sampleY + velY * 2.0f, predZ = sampleZ + velZ * 2.0f;
        bShifted = true;
        elapsedMs -= static_cast<int32_t>(steps * 1000u);
        while (steps-- > 0u)
        {
            for (int k = 5; k >= 1; --k)
            {
                m_afSearchlightHistoryX[k] = m_afSearchlightHistoryX[k - 1];
                m_afSearchlightHistoryY[k] = m_afSearchlightHistoryY[k - 1];
                m_afSearchlightHistoryZ[k] = m_afSearchlightHistoryZ[k - 1];
            }
            m_nSearchlightLastSampleMs += 1000u;
            m_afSearchlightHistoryX[0] = predX; m_afSearchlightHistoryY[0] = predY; m_afSearchlightHistoryZ[0] = predZ;
        }
    }

    const float t = static_cast<float>(elapsedMs) * 0.001f, invT = 1.0f - t;
    const float interpX = m_afSearchlightHistoryX[2] * invT + m_afSearchlightHistoryX[1] * t;
    const float interpY = m_afSearchlightHistoryY[2] * invT + m_afSearchlightHistoryY[1] * t;
    const float interpZ = m_afSearchlightHistoryZ[2] * invT + m_afSearchlightHistoryZ[1] * t;
    m_fSearchlightTargetX = interpX; m_fSearchlightTargetY = interpY; m_fSearchlightTargetZ = interpZ;

    if (bShifted)
    {
        const auto* mat = BaseField<const float*>(0x0020);
        const float startPt[3] = { mat[12], mat[13], mat[14] }, endPt[3] = { interpX, interpY, interpZ };
        m_nSearchlightProbeHandle = Core::Hook::Call<uint32_t>(0x00BCAD40, startPt, endPt, 1, 9, this, 6, 0);
    }

    auto* noiseF = reinterpret_cast<float*>(m_searchlightNoise);
    noiseF[0x50 / 4] = Core::StaticRef<float>(0x00D529C4);
    noiseF[0x54 / 4] = Core::StaticRef<float>(0x00D529C4);
    noiseF[0x58 / 4] = Core::StaticRef<float>(0x00DAFA18);
    noiseF[0x60 / 4] = Core::StaticRef<float>(0x00D7D630);
    noiseF[0x64 / 4] = Core::StaticRef<float>(0x00D7D630);
    noiseF[0x68 / 4] = Core::StaticRef<float>(0x00D58488);
    noiseF[0x80 / 4] = 1.0f; noiseF[0x84 / 4] = 1.0f; noiseF[0x88 / 4] = 1.0f;
    noiseF[0x90 / 4] = Core::StaticRef<float>(0x00D796E4);
    noiseF[0x94 / 4] = 1.0f;
    noiseF[0x98 / 4] = Core::StaticRef<float>(0x00D50410);
    noiseF[0x9C / 4] = Core::StaticRef<float>(0x00DCB2AC);
    Core::Hook::CallMethod<void>(0x0098D4F0, m_searchlightNoise, 75.0f);

    const float rInv = Core::StaticRef<float>(0x00EBE17C);
    const float j1 = static_cast<float>(Core::Hook::Call<int>(0x00D0D21A)) * rInv * 0.19999999f + 0.80000001f;
    const float j2 = static_cast<float>(Core::Hook::Call<int>(0x00D0D21A)) * rInv * 0.19999999f + 0.80000001f;
    const float j3 = static_cast<float>(Core::Hook::Call<int>(0x00D0D21A)) * rInv * 0.19999999f + 0.80000001f;

    const float finalX = m_fSearchlightTargetX + (noiseF[8] * j1 + noiseF[4] * j2 + noiseF[0] * j3);
    const float finalY = m_fSearchlightTargetY + (noiseF[9] * j1 + noiseF[5] * j2 + noiseF[1] * j3);
    const float finalZ = m_fSearchlightTargetZ + (noiseF[10] * j1 + noiseF[6] * j2 + noiseF[2] * j3);
    m_fSearchlightTargetX = finalX; m_fSearchlightTargetY = finalY; m_fSearchlightTargetZ = finalZ;

    const auto* mat = BaseField<const float*>(0x0020);
    const float dx = finalX - mat[12], dy = finalY - mat[13];
    const float dist = std::sqrt(dx * dx + dy * dy);
    if (dist > 60.0f) m_fSearchlightIntensity = 0.0f;
    else if (dist < 40.0f) m_fSearchlightIntensity = 1.0f;
    else m_fSearchlightIntensity = 1.0f - (dist - 40.0f) * 0.050000001f;
}

// 31. 0x008B9C10 — CHeli::ProcessVehicleControl
void CHeli::ProcessVehicleControl()
{
    CAutomobile::ProcessVehicleControl();
    if ((BaseField<uint32_t>(0x0028) & 0x7C00u) == 0x0800u)
    {
        if (CVehicle::CountActiveSubObjFD0() > 0)
        {
            m_fThrottleControl = 0.0f; m_fYawControl = 0.0f; m_fPitchControl = 0.0f;
            m_fRollControl = 0.0f; m_fKbPitchAccum = 0.0f; m_fKbRollAccum = 0.0f;
        }
        else
        {
            const float dt = Core::StaticRef<float>(0x011DDE7C), rInv = Core::StaticRef<float>(0x00EBE17C);
            m_fThrottleControl = 0.75f;
            const float signYaw = (m_fYawControl > 0.0f) ? 1.0f : -1.0f;
            m_fYawControl   = std::clamp(m_fYawControl   + ((static_cast<float>(Core::Hook::Call<int>(0x00D0D21A)) * rInv * 1.5f - 0.5f) * signYaw) * dt * 2.0f, -10.0f, 10.0f);
            m_fPitchControl = std::clamp(m_fPitchControl + (static_cast<float>(Core::Hook::Call<int>(0x00D0D21A)) * rInv * 2.0f - 1.0f) * dt * 5.0f, -10.0f, 10.0f);
            m_fRollControl  = std::clamp(m_fRollControl  + (static_cast<float>(Core::Hook::Call<int>(0x00D0D21A)) * rInv * 2.0f - 1.0f) * dt * 5.0f, -10.0f, 10.0f);
        }
    }
}

// 32. 0x008B9DF0 — CHeli::ProcessHeliPhysics
void CHeli::ProcessHeliPhysics(float fTimeStep)
{
    if (m_fMainRotorSpeed <= 0.1f || m_fMainRotorHealth <= 0.0f) return;

    const uint32_t physFlags = BaseField<uint32_t>(0x0118);
    if ((physFlags & 0x80000u) != 0u && (BaseField<uint32_t>(0x0024) & 0x20000000u) != 0u)
    {
        const auto* mat = BaseField<const float*>(0x0020);
        if (mat[14] < 10.0f || (physFlags & 1u) != 0u)
        {
            float waterZ = 0.0f;
            if (Core::Hook::Call<bool>(0x00946870, mat[12], mat[13], mat[14], &waterZ, 1, 0, 0, 6.0f, 20.0f, 0))
            {
                const auto* boundMin = CallVTable<const float*>(this, 0x60);
                const float bottomZ = boundMin[2] + BaseField<const float*>(0x0020)[14];
                if (waterZ > bottomZ)
                {
                    const float depth = waterZ - bottomZ;
                    const auto* boundMin3 = CallVTable<const float*>(this, 0x60);
                    const float ratio = std::min(depth / Core::Hook::Call<float>(0x00424C00, boundMin3[2]), 1.5f);
                    const float drag = CallVTable<float>(CEntity::GetPhArchetype(), 0x24) * ratio * -10.0f;
                    const auto* up = reinterpret_cast<const float*>(Core::Rebase(0x0108A330));
                    const float force[3] = { up[0] * drag, up[1] * drag, up[2] * drag };
                    CVehicle::AddVehUnk10A0(force);
                }
            }

            if (m_nMainRotorChildIdx > -1)
            {
                const auto* fragInst = BaseField<const uint8_t*>(0x0E14);
                const auto* compBound = *reinterpret_cast<const uint8_t* const*>(*reinterpret_cast<const uint8_t* const*>(fragInst + 0x04) + 0x0C);
                const auto* const* children = *reinterpret_cast<const uint8_t* const* const*>(compBound + 0x80);
                const uint8_t* bladeBound = children[m_nMainRotorChildIdx];

                if (bladeBound != nullptr)
                {
                    alignas(16) float bladeMat[16] = {};
                    const auto* childMats = *reinterpret_cast<const uint8_t* const*>(compBound + 0x84);
                    Core::Hook::CallMethod<void>(0x00441ED0, bladeMat, childMats + (static_cast<size_t>(m_nMainRotorChildIdx) << 6));
                    Core::Hook::CallMethod<void>(0x005E4760, bladeMat, static_cast<float>(CGeneral::GetRandomNumberInRange(0.0f, 1.5707964f)));
                    Core::Hook::CallMethod<void>(0x00513430, bladeMat, BaseField<void*>(0x0020));

                    const float rx = *reinterpret_cast<const float*>(bladeBound + 0x10), ry = *reinterpret_cast<const float*>(bladeBound + 0x14);
                    const float localPts[4][3] = { {0.0f, ry, 0.0f}, {-rx, 0.0f, 0.0f}, {0.0f, -ry, 0.0f}, {rx, 0.0f, 0.0f} };
                    const auto* curMat = BaseField<const float*>(0x0020);
                    const auto* up = reinterpret_cast<const float*>(Core::Rebase(0x0108A330));
                    const float splashDirs[4][3] = {
                        { up[0] - curMat[0], up[1] - curMat[1], up[2] - curMat[2] },
                        { up[0] - curMat[4], up[1] - curMat[5], up[2] - curMat[6] },
                        { up[0] + curMat[0], up[1] + curMat[1], up[2] + curMat[2] },
                        { up[0] + curMat[4], up[1] + curMat[5], up[2] + curMat[6] }
                    };

                    for (int b = 0; b < 4; ++b)
                    {
                        const float lx = localPts[b][0], ly = localPts[b][1], lz = localPts[b][2];
                        float worldPt[4] = {
                            bladeMat[0] * lx + bladeMat[4] * ly + bladeMat[8]  * lz + bladeMat[12],
                            bladeMat[1] * lx + bladeMat[5] * ly + bladeMat[9]  * lz + bladeMat[13],
                            bladeMat[2] * lx + bladeMat[6] * ly + bladeMat[10] * lz + bladeMat[14],
                            0.0f
                        };
                        if (Core::Hook::Call<bool>(0x00946870, worldPt[0], worldPt[1], worldPt[2], &waterZ, 1, 0, 0, 6.0f, 20.0f, 0) && waterZ > worldPt[2])
                        {
                            worldPt[2] = waterZ;
                            if ((Core::StaticRef<uint32_t>(0x011DDF38) & 3u) == 0u)
                                Core::Hook::CallMethod<void>(0x0089AAD0, reinterpret_cast<void*>(Core::Rebase(0x01228910)), static_cast<CEntity*>(this), worldPt);

                            float dirA[4] = { splashDirs[b][0], splashDirs[b][1], splashDirs[b][2], 0.0f };
                            float dirB[4] = { splashDirs[b][0], splashDirs[b][1], splashDirs[b][2], 0.0f };
                            Core::Hook::CallMethod<void>(0x00AF01D0, BasePtr(0x0260), worldPt, dirA, dirB, 0.5f);

                            if (m_fMainRotorHealth > 0.0f && (BaseField<uint8_t>(0x0F70) & 4u) != 0u)
                            {
                                if (!Core::Hook::CallMethod<bool>(0x004443C0, this))
                                {
                                    m_fMainRotorHealth -= Core::StaticRef<float>(0x011DDE7C) * 300.0f;
                                    if (m_fMainRotorHealth <= 0.0f) BreakMainRotor();
                                }
                                if (m_fMainRotorHealth > 0.0f && m_fMainRotorSpeed > 0.61000001f) m_fMainRotorSpeed = 0.61000001f;
                            }
                        }
                    }
                }
            }

            if (m_nTailRotorChildIdx > -1 && m_fTailRotorHealth > 0.0f)
            {
                const auto* fragInst = BaseField<const uint8_t*>(0x0E14);
                const auto* compBound = *reinterpret_cast<const uint8_t* const*>(*reinterpret_cast<const uint8_t* const*>(fragInst + 0x04) + 0x0C);
                const auto* childMats = *reinterpret_cast<const uint8_t* const*>(compBound + 0x84);
                alignas(16) float tailMat[16] = {};
                Core::Hook::CallMethod<void>(0x00441ED0, tailMat, childMats + (static_cast<size_t>(m_nTailRotorChildIdx) << 6));
                if (Core::Hook::CallMethod<bool>(0x004D9080, tailMat))
                {
                    float tailPos[4] = { tailMat[12], tailMat[13], tailMat[14], tailMat[15] };
                    Core::Hook::CallMethod<void>(0x0048A330, BaseField<void*>(0x0020), tailPos);
                    if (Core::Hook::Call<bool>(0x00946870, tailPos[0], tailPos[1], tailPos[2], &waterZ, 1, 0, 0, 6.0f, 20.0f, 0) && waterZ > tailPos[2])
                    {
                        m_fTailRotorHealth -= Core::StaticRef<float>(0x011DDE7C) * 300.0f;
                        if (m_fTailRotorHealth <= 0.0f)
                        {
                            Core::Hook::CallMethod<void>(0x00C7E350, reinterpret_cast<void*>(Core::Rebase(0x01706EB0)), this, 1);
                            Core::Hook::CallMethod<void>(0x00518180, BaseField<void*>(0x0E14), static_cast<int>(m_nTailRotorChildIdx));
                            m_fTailRotorHealth = 0.0f;
                        }
                    }
                }
            }
        }
    }

    bool bRunFlight = (CVehicle::CountActiveSubObjFD0() < 4 || m_fThrottleControl > 0.0f);
    if (!bRunFlight)
    {
        float velBuf[4] = {};
        if (std::fabs(CallVTable<const float*>(this, 0xEC, velBuf)[0]) > 1.0f
            || Core::Hook::Call<float>(0x00424C00, CallVTable<const float*>(this, 0xEC, velBuf)[1]) > 1.0f
            || Core::Hook::Call<float>(0x00424C00, CallVTable<const float*>(this, 0xEC, velBuf)[2]) > 1.0f)
        {
            bRunFlight = true;
        }
    }

    if (bRunFlight)
    {
        if (m_nTailBoomGroupIdx > -1
            && Core::Hook::CallMethod<bool>(0x00517A60, BaseField<void*>(0x0E14), static_cast<int>(m_nTailBoomGroupIdx)))
        {
            m_fYawControl = m_fMainRotorSpeed * 10.0f;
            if (m_fRollControl < 2.0f) m_fRollControl += m_fMainRotorSpeed * 0.30000001f;
            if (m_bTailBoomBreakEffectTriggered == 0u)
            {
                Core::Hook::CallMethod<void>(0x00C7C350, reinterpret_cast<void*>(Core::Rebase(0x01706EB0)), this);
                m_bTailBoomBreakEffectTriggered = 1u;
            }
            m_fTailRotorHealth = 0.0f;
        }
        else if (m_fTailRotorHealth <= 0.0f)
        {
            m_fYawControl = m_fMainRotorSpeed * 3.0f;
        }

        CVehicle::ProcessFlyingPhysics(5, fTimeStep, m_fYawControl, m_fPitchControl, m_fRollControl, m_fThrottleControl, m_fMainRotorSpeed);
    }
}

// 33. 0x008BA6E0 — CHeli::RenderWhiteNavLight
int CHeli::RenderWhiteNavLight(int boneSlot, bool bOn, bool bTopLight, float fDistFactor)
{
    const int16_t modelIdx = BaseField<int16_t>(0x002E);
    const auto* const* modelInfoPtrs = reinterpret_cast<const uint8_t* const*>(Core::Rebase(0x015F73B0));
    const int32_t boneId = (*reinterpret_cast<const int32_t* const*>(modelInfoPtrs[modelIdx] + 0xCC))[boneSlot];
    if (boneId <= -1) return boneSlot;

    const auto* boneMat = Core::Hook::CallMethod<const float*>(0x00447A60, this, boneId);
    if (!bOn) return 0;

    const size_t weatherOff = static_cast<size_t>(Core::StaticRef<int32_t>(0x010F9AC0)) * 0x210u;
    const float coronaSizeScale = *reinterpret_cast<const float*>(Core::Rebase(0x011F5C94) + weatherOff);
    const float coronaIntScale  = *reinterpret_cast<const float*>(Core::Rebase(0x011F5C98) + weatherOff);
    const float* bonePos = boneMat + 12;

    Core::Hook::Call<void>(
        0x007E1970, reinterpret_cast<uintptr_t>(this) + 0x12Cu + static_cast<uintptr_t>(boneId),
        255, 255, 200, (fDistFactor * 45.0f + 15.0f) * coronaSizeScale * 0.1f, bonePos,
        (fDistFactor * 1100.0f + 400.0f) * coronaIntScale, 500.0f, 0.2f, 1, 10.0f,
        static_cast<int>(bTopLight ? 1 : 0), 1, 0, 0);

    const float upOffset = bTopLight ? 0.75f : 0.0f;
    const auto* m = BaseField<const float*>(0x0020);
    const float dirDown[4] = { -m[8], -m[9], -m[10], 0.0f }, dirFwd[4] = { m[4], m[5], m[6], 0.0f };
    const float color[4]   = { 1.0f, 1.0f, Core::StaticRef<float>(0x00D6B3B4), 0.0f };
    const float lightPos[3] = { bonePos[0] + m[8] * upOffset, bonePos[1] + m[9] * upOffset, bonePos[2] + m[10] * upOffset };

    return Core::Hook::Call<int>(
        0x008C60E0, 0, 2, 0x110, dirDown, dirFwd, lightPos, color, (0.5f - fDistFactor) * 2.0f * 30.0f,
        0, Core::StaticRef<uint32_t>(0x00F22284), 4.0f, 0.0f, 90.0f,
        BaseField<uint32_t>(0x0048), static_cast<int32_t>(BaseField<int8_t>(0x0040)), 0);
}

// 34. 0x008BA9C0 — CHeli::RenderSideNavLight
int CHeli::RenderSideNavLight(int boneSlot, bool bOn, bool bGreenRight, bool bIsAnnihilator, float fDistFactor)
{
    const int16_t modelIdx = BaseField<int16_t>(0x002E);
    const auto* const* modelInfoPtrs = reinterpret_cast<const uint8_t* const*>(Core::Rebase(0x015F73B0));
    const int32_t boneId = (*reinterpret_cast<const int32_t* const*>(modelInfoPtrs[modelIdx] + 0xCC))[boneSlot];
    if (boneId <= -1) return boneSlot;

    const auto* boneMat = Core::Hook::CallMethod<const float*>(0x00447A60, this, boneId);
    if (!bOn) return 0;

    const float sideSign = bGreenRight ? 1.0f : -1.0f;
    const uint32_t red = bGreenRight ? 0u : 255u, green = bGreenRight ? 255u : 0u;
    const float color[4] = { static_cast<float>(red) * 0.0039215689f, static_cast<float>(green) * 0.0039215689f, 0.0f, 0.0f };
    const float* bonePos = boneMat + 12;
    const size_t weatherOff = static_cast<size_t>(Core::StaticRef<int32_t>(0x010F9AC0)) * 0x210u;

    Core::Hook::Call<void>(
        0x007E1970, reinterpret_cast<uintptr_t>(this) + 0x12Cu + static_cast<uintptr_t>(boneId),
        red, green, 0, (fDistFactor * 45.0f + 15.0f) * (*reinterpret_cast<const float*>(Core::Rebase(0x011F5C94) + weatherOff)) * 0.1f,
        bonePos, (fDistFactor * 1000.0f + 500.0f) * (*reinterpret_cast<const float*>(Core::Rebase(0x011F5C98) + weatherOff)),
        500.0f, 0.2f, 1, 10.0f, 0, 1, 0, 0);

    const float intensityBase = (0.5f - fDistFactor) * 2.0f * (bIsAnnihilator ? 150.0f : 30.0f);
    const float offsetScale   = bIsAnnihilator ? 0.0f : 0.5f;
    const auto* m = BaseField<const float*>(0x0020);
    const float dirDown[4] = { -m[8], -m[9], -m[10], 0.0f }, dirFwd[4] = { m[4], m[5], m[6], 0.0f };
    const float sideOff = offsetScale * sideSign;
    const float lightPos[3] = {
        bonePos[0] + m[0] * sideOff + m[8]  * offsetScale,
        bonePos[1] + m[1] * sideOff + m[9]  * offsetScale,
        bonePos[2] + m[2] * sideOff + m[10] * offsetScale
    };

    return Core::Hook::Call<int>(
        0x008C60E0, 0, 2, 0x110, dirDown, dirFwd, lightPos, color, (1.0f - fDistFactor) * intensityBase,
        0, Core::StaticRef<uint32_t>(0x00F22284), 2.0f, 0.0f, 90.0f,
        BaseField<uint32_t>(0x0048), static_cast<int32_t>(BaseField<int8_t>(0x0040)), 0);
}

// 35. 0x008BAD50 — CHeli::ProcessLights
int CHeli::ProcessLights()
{
    CAutomobile::ProcessLightsWrapper();

    const uint32_t statusMask = BaseField<uint32_t>(0x0028) & 0x7C00u;
    if (statusMask == 0x0C00u || (BaseField<uint8_t>(0x0F64) & 0x08u) == 0u)
        return static_cast<int>(statusMask);

    const uint32_t phase = static_cast<uint32_t>(BaseField<uint16_t>(0x002C)) + Core::StaticRef<uint32_t>(0x011DDF38);
    const auto* mat = BaseField<const float*>(0x0020);
    const float camDx = Core::StaticRef<float>(0x011DC4E0) - mat[12];
    const float camDy = Core::StaticRef<float>(0x011DC4E4) - mat[13];
    const float camDz = Core::StaticRef<float>(0x011DC4E8) - mat[14];
    const float distFactor = std::min(std::sqrt(camDx * camDx + camDy * camDy + camDz * camDz) * 0.0040000002f, 1.0f);

    const int32_t modelIdx = BaseField<int16_t>(0x002E);
    const bool bIsAnnihilator = (modelIdx == Core::StaticRef<int32_t>(0x012304E4) || modelIdx == Core::StaticRef<int32_t>(0x01230610));

    RenderSideNavLight(65, (phase & 0x1Fu) == 0u, true,  bIsAnnihilator, distFactor);
    RenderSideNavLight(66, ((phase + 12u) & 0x1Fu) == 0u, false, bIsAnnihilator, distFactor);
    if (m_nTailBoomGroupIdx == -1 || !Core::Hook::CallMethod<bool>(0x00517A60, BaseField<void*>(0x0E14), static_cast<int>(m_nTailBoomGroupIdx)))
        RenderWhiteNavLight(67, ((phase + 15u) & 0x1Fu) == 0u, false, distFactor);
    int result = RenderWhiteNavLight(68, ((phase - 8u) & 0x1Fu) == 0u, true, distFactor);

    if (m_bSearchlightOn != 0u && m_fSearchlightIntensity > 0.0f && m_bSearchlightBlocked == 0u
        && Core::StaticRef<uint32_t>(0x01280454) != Core::StaticRef<uint32_t>(0x011DDF38))
    {
        if (!Core::Hook::Call<bool>(0x00462F90))
            Core::StaticRef<uint32_t>(0x01280454) = Core::StaticRef<uint32_t>(0x011DDF38);

        const auto* m = BaseField<const float*>(0x0020);
        float origX = m[12], origY = m[13], origZ = m[14];
        const auto* const* modelInfoPtrs = reinterpret_cast<const uint8_t* const*>(Core::Rebase(0x015F73B0));
        const int32_t lightBone = (*reinterpret_cast<const int32_t* const*>(modelInfoPtrs[modelIdx] + 0xCC))[69];
        if (lightBone > -1)
        {
            const auto* boneMat = Core::Hook::CallMethod<const float*>(0x00447A60, this, lightBone);
            origX = boneMat[12]; origY = boneMat[13]; origZ = boneMat[14];
        }

        const float tgtX = m_fSearchlightTargetX, tgtY = m_fSearchlightTargetY, tgtZ = m_fSearchlightTargetZ;
        float dir[4] = { tgtX - origX, tgtY - origY, tgtZ - origZ, 0.0f };
        const float distSq = dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2];
        float side[4] = { 0.0f, dir[2], -dir[1], 0.0f };
        Core::Hook::CallMethod<void>(0x0042F5D0, dir);
        Core::Hook::CallMethod<void>(0x0042F5D0, side);

        const float beamStart[4] = { origX + dir[0], origY + dir[1], origZ + dir[2], 0.0f };
        const size_t weatherOff = static_cast<size_t>(Core::StaticRef<int32_t>(0x010F9AC0)) * 0x210u;
        const float coronaSizeScale = *reinterpret_cast<const float*>(Core::Rebase(0x011F5C94) + weatherOff);
        const float coronaIntScale  = *reinterpret_cast<const float*>(Core::Rebase(0x011F5C98) + weatherOff);

        Core::Hook::Call<void>(
            0x007E1970, reinterpret_cast<uintptr_t>(this) + 1u, 255, 255, 255,
            coronaSizeScale * 0.60000002f, beamStart, coronaIntScale * 7000.0f,
            200.0f, 0.30000001f, 1, 20.0f, 0, 0, 0, 0);

        const float white[4] = { 1.0f, 1.0f, 1.0f, 0.0f };
        Core::Hook::Call<int>(
            0x008C59F0, 0, 2, 0x108, dir, side, beamStart, white, 0.0f, 0,
            Core::StaticRef<uint32_t>(0x00F22284), std::sqrt(distSq) * 2.0f, 1.0f, 4.0f, 80.0f, 1.0f,
            -1, -1, reinterpret_cast<uintptr_t>(this) + 2u);

        const float backDist = Core::StaticRef<float>(0x00F22268), backScale = Core::StaticRef<float>(0x00F22264);
        const float spotPos[4] = {
            tgtX - dir[0] * backDist * backScale, tgtY - dir[1] * backDist * backScale, tgtZ - dir[2] * backDist * backScale, 0.0f
        };
        const float angleFactor = std::clamp(Core::StaticRef<float>(0x00F22260) * dir[2], 0.0f, 1.0f);

        result = Core::Hook::Call<int>(
            0x008C59F0, 0, 2, 0x114, dir, side, spotPos, white, angleFactor * Core::StaticRef<float>(0x00F2225C),
            0, Core::StaticRef<uint32_t>(0x00F22284), backDist, Core::StaticRef<float>(0x01280450),
            Core::StaticRef<float>(0x00F22258), 0.0f, 0.0f, -1, -1, reinterpret_cast<uintptr_t>(this) + 3u);
    }
    return result;
}

// 36. 0x008BB2F0 — CHeli::CleanupPhysicsAndAudio
void CHeli::CleanupPhysicsAndAudio()
{
    CVehicle::CleanupPhysicsAndAudio();
    m_vTailRotorOffset.x = 0.0f; m_vTailRotorOffset.y = 0.0f; m_vTailRotorOffset.z = 0.0f;
    m_fMainRotorHealth = 1000.0f; m_fTailRotorHealth = 1000.0f; m_fTailBoomHealth = 1000.0f;

    auto* fragInst = BaseField<uint8_t*>(0x0E14);
    if (m_nTailBoomGroupIdx > -1 && fragInst != nullptr)
    {
        const auto* fragType = Core::Hook::CallMethod<const uint8_t*>(0x0051DDD0, fragInst);
        const auto* const* groups = *reinterpret_cast<const uint8_t* const* const*>(fragType + 0xD0);
        const uint8_t* grp = groups[m_nTailBoomGroupIdx];
        const int startChild = static_cast<int>(grp[0x10E]), endChild = startChild + static_cast<int>(grp[0x10F]);
        if (startChild < endChild)
        {
            uint32_t mask = *reinterpret_cast<uint32_t*>(fragInst + 0xA4);
            for (int c = startChild; c < endChild; ++c) mask |= (1u << c);
            *reinterpret_cast<uint32_t*>(fragInst + 0xA4) = mask;
        }
    }
    m_bTailBoomBreakEffectTriggered = 0u;
}

// 37. 0x008BB3B0 — CHeli::UpdateWheelBoneOffsets
void CHeli::UpdateWheelBoneOffsets(void* pArg)
{
    CAutomobile::UpdateWheelBoneOffsets(pArg);
    if (pArg != nullptr)
    {
        const int16_t modelIdx = BaseField<int16_t>(0x002E);
        const auto* const* modelInfoPtrs = reinterpret_cast<const uint8_t* const*>(Core::Rebase(0x015F73B0));
        if ((*reinterpret_cast<const int32_t* const*>(modelInfoPtrs[modelIdx] + 0xCC))[91] != -1)
        {
            float bonePos[4] = {}, outTmp[4] = {};
            CVehicle::GetBoneWorldPos(91, bonePos);
            const auto* res = Core::Hook::CallMethod<const float*>(0x008AF6A0, BasePtr(0x1130), outTmp, pArg, bonePos, 1);
            m_vTailRotorOffset.x = res[0]; m_vTailRotorOffset.y = res[1];
            m_vTailRotorOffset.z = res[2]; m_vTailRotorOffset.w = res[3];
        }
    }
}

// 38. 0x008BB440 — CHeli::RemoveAllPoliceHelis
void __cdecl CHeli::RemoveAllPoliceHelis()
{
    const auto* pool = Core::StaticRef<VehiclePoolHeader*>(0x01619240);
    for (int32_t idx = pool->size - 1; idx >= 0; --idx)
    {
        if (pool->flags[idx] < 0) continue;
        uint8_t* pVeh = pool->items + static_cast<size_t>(idx) * static_cast<size_t>(pool->stride);
        if (pVeh == nullptr) continue;
        const int32_t modelIdx = *reinterpret_cast<const int16_t*>(pVeh + 0x2E);
        if ((modelIdx == Core::StaticRef<int32_t>(0x01230898) || modelIdx == Core::StaticRef<int32_t>(0x012309DC))
            && pVeh[0x1108] != 2u)
        {
            Core::Hook::Call<void>(0x008173C0, pVeh, 0);
            CallVTable<void>(Core::StaticRef<void*>(0x015F5514), 0x08, pVeh);
        }
    }
}

// 39. 0x008BB4B0 — CHeli::SpawnPoliceHeli
CHeli* __cdecl CHeli::SpawnPoliceHeli(CEntity* pTarget, int modelIndex)
{
    const auto* tgtMat = *reinterpret_cast<const float* const*>(reinterpret_cast<const uint8_t*>(pTarget) + 0x20);
    const float baseX = tgtMat[12], baseY = tgtMat[13];
    float baseZ = tgtMat[14];

    const uint32_t rByte = static_cast<uint32_t>(Core::Hook::Call<int>(0x00D0D21A)) & 0xFFu;
    float angle = static_cast<float>(rByte) * Core::StaticRef<float>(0x00D6B3C4);
    float spawnX = static_cast<float>(std::cos(static_cast<double>(angle))) * 250.0f + baseX;
    float spawnY = static_cast<float>(std::sin(static_cast<double>(angle))) * 250.0f + baseY;

    if (spawnX < -3000.0f || spawnX > 3000.0f || spawnY < -3000.0f || spawnY > 3000.0f)
    {
        const auto* tgtMat2 = *reinterpret_cast<const float* const*>(reinterpret_cast<const uint8_t*>(pTarget) + 0x20);
        angle += Core::StaticRef<float>(0x00EBDFF0);
        baseZ = tgtMat2[14];
        spawnX = static_cast<float>(std::cos(static_cast<double>(angle))) * 250.0f + tgtMat2[12];
        spawnY = static_cast<float>(std::sin(static_cast<double>(angle))) * 250.0f + tgtMat2[13];
    }

    float spawnZ = baseZ + 50.0f;
    const float groundZ = Core::Hook::Call<float>(0x009943A0, spawnX, spawnY, 4) + 20.0f;
    if (spawnZ <= groundZ) spawnZ = groundZ;

    const auto* tgtMat3 = *reinterpret_cast<const float* const*>(reinterpret_cast<const uint8_t*>(pTarget) + 0x20);
    const float dx = tgtMat3[12] - spawnX, dy = tgtMat3[13] - spawnY;
    const float lenSq = dx * dx + dy * dy;
    const float invLen = (lenSq != 0.0f) ? (1.0f / std::sqrt(lenSq)) : 0.0f;
    const float rx = dx * invLen, ry = dy * invLen;

    alignas(16) float spawnMat[16] = {};
    spawnMat[0] = rx; spawnMat[1] = ry; spawnMat[4] = -ry; spawnMat[5] = rx; spawnMat[10] = 1.0f;
    spawnMat[12] = spawnX; spawnMat[13] = spawnY; spawnMat[14] = spawnZ;

    if (Core::Hook::Call<bool>(0x00462F90)
        && !Core::Hook::CallMethod<bool>(0x004751E0, reinterpret_cast<void*>(Core::Rebase(0x018EDB70)), 4, 1, 0, 0))
        return nullptr;

    auto* pHeli = CallVTable<CHeli*>(Core::StaticRef<void*>(0x015F5514), 0x04, modelIndex, 1, spawnMat, 1);
    if (pHeli != nullptr)
    {
        auto* heliBytes = reinterpret_cast<uint8_t*>(pHeli);
        heliBytes[0x41] = 2u;
        Core::Hook::Call<void>(0x00817350, pHeli, 0);
        pHeli->TryAddRandomDriver(0);

        auto* driver = *reinterpret_cast<uint8_t**>(heliBytes + 0xFA0);
        if (driver != nullptr) *reinterpret_cast<uint32_t*>(driver + 0x26C) &= ~0x8000000u;

        pHeli->TryAddRandomPassenger(1);
        pHeli->TryAddRandomPassenger(2);

        for (int seat = 1; seat <= 3; ++seat)
        {
            CPed* pPass = pHeli->GetPassenger(seat);
            if (pPass != nullptr)
            {
                auto* passBytes = reinterpret_cast<uint8_t*>(pPass);
                *reinterpret_cast<uint32_t*>(passBytes + 0x26C) &= ~0x8000000u;
                auto* pIntel = *reinterpret_cast<CPedIntelligence**>(passBytes + 0x224);
                pIntel->SetUnkE4(100.0f);
                *reinterpret_cast<uint32_t*>(passBytes + 0x26C) |= 0x4000000u;

                void* pWeapons = passBytes + 0x2B0;
                Core::Hook::CallMethod<void>(0x009ABFD0, pWeapons, pPass, 10, 0);
                const int weaponId = (Core::StaticRef<int32_t>(0x010F8044) == 2) ? 34 : 15;
                Core::Hook::CallMethod<void>(0x009AB750, pWeapons, weaponId, 25000, 1, 0, 0);
            }
        }

        Core::Hook::CallMethod<void>(0x00AEA890, heliBytes + 0x260, 1);
        pHeli->SetEngineOrBurnoutState(true);
        pHeli->m_fMainRotorSpeed = Core::StaticRef<float>(0x00EBE140);
        *reinterpret_cast<uint16_t*>(heliBytes + 0x1110) = 10000u;
        *reinterpret_cast<int32_t*>(heliBytes + 0x12EC)  = -1;
    }
    return pHeli;
}

// 40. 0x008BB8B0 — CHeli::BlowUpCar
void CHeli::BlowUpCar(CPed* pCulprit, int arg4, bool bCreateExplosion, int argC, int a3)
{
    (void)argC;
    if ((BaseField<uint32_t>(0x0118) & 0x400u) != 0u || (BaseField<uint32_t>(0x0028) & 0x7C00u) == 0x0C00u)
        return;

    auto breakRotorsIfNeeded = [this]() {
        void* fragInst = BaseField<void*>(0x0E14);
        if (fragInst != nullptr)
        {
            if (m_nTailBoomGroupIdx > -1 && !Core::Hook::CallMethod<bool>(0x00517A60, fragInst, static_cast<int>(m_nTailBoomGroupIdx)))
                BreakTailBoom();
            if (m_nMainRotorChildIdx > -1 && m_fMainRotorHealth > 0.0f)
                BreakMainRotor();
        }
    };

    const auto* netObj = BaseField<const uint8_t*>(0x006C);
    if (netObj != nullptr && netObj[0x0E] != 0u)
    {
        CVehicle::ProcessBurningOccupants(pCulprit, a3);
        CVehicle::RegisterInUnk18A82AC(reinterpret_cast<int>(pCulprit));
        breakRotorsIfNeeded();
        BaseField<uint32_t>(0x0118) |= 0x10000u;
        BaseField<uint32_t>(0x0028)  = (BaseField<uint32_t>(0x0028) & 0xFFFF83FFu) | 0x0C00u;
        BaseField<uint32_t>(0x1308)  = Core::StaticRef<uint32_t>(0x011DDE74);
        Core::Hook::CallMethod<void>(0x008AE6E0, BasePtr(0x1120), pCulprit);
        Core::Hook::CallMethod<void>(0x008AECA0, BasePtr(0x1120), pCulprit);
        CVehicle::ClearUnkFlagsF64_1344();
        BaseField<uint8_t>(0x1112) &= 0xFCu;
        BaseField<uint8_t>(0x0F65) &= static_cast<uint8_t>(~1u);
        BaseField<uint8_t>(0x0F69) &= 0x8Fu;
        BaseField<uint8_t>(0x14C4) &= static_cast<uint8_t>(~1u);
        Core::Hook::CallMethod<void>(0x00910470, reinterpret_cast<void*>(Core::Rebase(0x013DD760)), this, 0);
        return;
    }

    if (m_nTargetPlayerIndex >= 0)
    {
        if (CPlayerInfo::GetPlayerInfo(m_nTargetPlayerIndex) != nullptr)
            *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(CPlayerInfo::GetPlayerInfo(m_nTargetPlayerIndex)) + 0x4C8) = Core::StaticRef<uint32_t>(0x011DDE74);
        m_nTargetPlayerIndex = -1;
    }

    const uint32_t status = (BaseField<uint32_t>(0x0028) >> 10) & 0x1Fu;
    if (status == 2u) BaseField<uint8_t>(0x0EBE) = 20u;
    else if (status != 0u && CVehicle::CountActiveSubObjFD0() == 0
             && static_cast<float>(CGeneral::GetRandomNumberInRange(0.0f, 100.0f)) < 50.0f
             && BaseField<uint8_t>(0x0EBE) != 20u)
    {
        auto* pAi = Core::Hook::Call<uint8_t*>(0x00A26FC0, this);
        if (pAi != nullptr)
        {
            pAi[0x26] = 20u;
            CallVTable<void>(this, 0xF4, 0.0f, 0);
            CVehicle::ProcessBurningOccupants(pCulprit, a3);
            CVehicle::RegisterInUnk18A82AC(reinterpret_cast<int>(pCulprit));
            return;
        }
    }

    const auto* culpritBytes = reinterpret_cast<const uint8_t*>(pCulprit);
    const bool culpritIsPlayerPed =
        (pCulprit != nullptr && (*reinterpret_cast<const uint32_t*>(culpritBytes + 0x28) & 0x3C0u) == 0xC0u
         && Core::Hook::CallMethod<bool>(0x00454450, pCulprit));

    if (culpritIsPlayerPed || reinterpret_cast<void*>(pCulprit) == reinterpret_cast<void*>(CPlayerInfo::FindPlayerVehicle(0)))
    {
        auto* playerPed = reinterpret_cast<uint8_t*>(CPlayerInfo::FindPlayerPedFast());
        (*reinterpret_cast<uint32_t**>(playerPed + 0x228))[336] += 20u;
    }

    BaseField<uint32_t>(0x0028) = (BaseField<uint32_t>(0x0028) & 0xFFFF83FFu) | 0x0C00u;
    CPhysical::SetPhysUnk1E4(reinterpret_cast<CPhysical*>(pCulprit));
    BaseField<uint32_t>(0x0118) |= 0x10000u;
    BaseField<uint32_t>(0x1308)  = Core::StaticRef<uint32_t>(0x011DDE74);
    CallVTable<void>(this, 0xF4, 0.0f, 0);

    BaseField<uint16_t>(0x130E) = 0u;
    const auto* mat = BaseField<const float*>(0x0020);
    Core::Hook::CallMethod<void>(0x00833EE0, reinterpret_cast<void*>(Core::Rebase(0x011DC4B0)), 0.40000001f, mat[12], mat[13], mat[14]);

    CVehicle::ProcessBurningOccupants(pCulprit, a3);
    CVehicle::RegisterInUnk18A82AC(reinterpret_cast<int>(pCulprit));
    breakRotorsIfNeeded();

    Core::Hook::CallMethod<void>(0x008AE6E0, BasePtr(0x1120), pCulprit);
    Core::Hook::CallMethod<void>(0x008AECA0, BasePtr(0x1120), pCulprit);
    CVehicle::ClearUnkFlagsF64_1344();
    BaseField<uint8_t>(0x1112) &= 0xFCu;
    BaseField<uint8_t>(0x0F65) &= static_cast<uint8_t>(~1u);
    BaseField<uint8_t>(0x0F69) &= 0x8Fu;
    BaseField<uint8_t>(0x14C4) &= static_cast<uint8_t>(~1u);
    Core::Hook::Call<void>(0x00C80240, this, 0);

    if (bCreateExplosion)
    {
        const auto* curPos = BaseField<const float*>(0x0020) + 12;
        float expPos[3] = { curPos[0], curPos[1], curPos[2] };
        Core::Hook::CallMethod<void>(0x008B25A0, BasePtr(0x1120), expPos);
        const uint8_t isClearAbove = CVehicle::IsClearAbove(expPos) ? 1u : 0u;
        Core::Hook::Call<void>(
            0x009609F0, this, pCulprit, 5, 1.0f, expPos, static_cast<int>(isClearAbove),
            0, 1, -1.0f, arg4, 0, 0, this, 0, 0, 0, 0, 0, -1);
    }

    Core::Hook::CallMethod<void>(0x00910470, reinterpret_cast<void*>(Core::Rebase(0x013DD760)), this, 0);
    const auto* posPtr = BaseField<const float*>(0x0020) + 12;
    const float upNorm[3] = { 0.0f, 0.0f, 1.0f };
    Core::Hook::CallMethod<void>(
        0x00A2A640, reinterpret_cast<void*>(Core::Rebase(0x0164B030)),
        static_cast<CEntity*>(this), posPtr, upNorm, 0, pCulprit, 3, 0, 0, 999.0f, 1.0f, 0);
}

// 41. 0x008BBD10 — CHeli::ProcessRotorCollisionDamage
void CHeli::ProcessRotorCollisionDamage(
    CPhysical* pOther, const float* pImpulseOverride, const CVector* pDir,
    const CVector* pPos, const float* pOtherPos, int nMyComponent,
    int nOtherComponent, int nMaterialId, int nTimeSlice)
{
    auto* fragInst = BaseField<uint8_t*>(0x0E14);
    if (fragInst == nullptr || pOther == nullptr) return;
    auto* otherBytes = reinterpret_cast<uint8_t*>(pOther);
    if (*reinterpret_cast<void**>(otherBytes + 0x38) == nullptr) return;

    auto tryBreakFragObject = [this, pOther, otherBytes, pDir]() -> bool {
        if ((*reinterpret_cast<const uint32_t*>(otherBytes + 0x28) & 0x3C0u) == 0x100u)
        {
            void* subObj = *reinterpret_cast<void**>(otherBytes + 0x25C);
            if (subObj != nullptr && Core::Hook::CallMethod<bool>(0x004269D0, subObj))
            {
                void* pObj = Core::Hook::Call<void*>(0x0099C2B0, pOther);
                if (pObj != nullptr) { Core::Hook::Call<void>(0x0099E4F0, pObj, 1, pDir, this); return true; }
            }
        }
        return false;
    };

    if (Core::StaticRef<int32_t>(0x010F8044) < 2 && tryBreakFragObject()) return;

    const auto* netObj = BaseField<const uint8_t*>(0x006C);
    const bool isClone = (netObj != nullptr && netObj[0x0E] != 0u);
    float impulseVec[3] = { 0.0f, 0.0f, 0.0f };
    const auto* dirF = reinterpret_cast<const float*>(pDir);
    const auto* posF = reinterpret_cast<const float*>(pPos);

    if (pImpulseOverride != nullptr)
    {
        impulseVec[0] = pImpulseOverride[0]; impulseVec[1] = pImpulseOverride[1]; impulseVec[2] = pImpulseOverride[2];
    }
    else
    {
        if (nMyComponent != static_cast<int>(m_nMainRotorChildIdx) && nMyComponent != static_cast<int>(m_nTailRotorChildIdx))
            return;
        if (Core::StaticRef<int32_t>(0x010F8044) >= 2 && tryBreakFragObject()) return;

        const uint32_t entityType = (*reinterpret_cast<const uint32_t*>(otherBytes + 0x28) >> 6) & 0x0Fu;
        if (entityType == 3u)
        {
            const float hitPos[3] = { posF[0], posF[1], posF[2] };
            (void)Core::Hook::Call<float>(0x0097B0E0, this, pOther, 51, 1000.0f, hitPos, 0, 0, 0.0f, 0);
        }
        else if (entityType == 2u && *reinterpret_cast<const uint32_t*>(otherBytes + 0x1350) == 1u)
        {
            const float hitPos[3] = { posF[0], posF[1], posF[2] };
            if (void* pDrv = *reinterpret_cast<void**>(otherBytes + 0xFA0))
                (void)Core::Hook::Call<float>(0x0097B0E0, this, pDrv, 51, 1000.0f, hitPos, 0, 0, 0.0f, 0);
            if (void* pPass = *reinterpret_cast<void**>(otherBytes + 0xFA4))
                (void)Core::Hook::Call<float>(0x0097B0E0, this, pPass, 51, 1000.0f, hitPos, 0, 0, 0.0f, 0);
        }

        const auto* mat = BaseField<const float*>(0x0020);
        CVector relOffset{};
        auto* offF = reinterpret_cast<float*>(&relOffset);
        offF[0] = posF[0] - mat[12]; offF[1] = posF[1] - mat[13]; offF[2] = posF[2] - mat[14];
        const float offLenSq = offF[0] * offF[0] + offF[1] * offF[1] + offF[2] * offF[2];
        const float boundRad = CallVTable<float>(this, 0x58);
        if (offLenSq > boundRad * boundRad)
        {
            const float scale = boundRad / std::sqrt(offLenSq);
            offF[0] *= scale; offF[1] *= scale; offF[2] *= scale;
        }

        CVector velAtPt{};
        CPhysical::GetVelocityAtPoint(&velAtPt, &relOffset, 0, 0);
        const auto* vPt = reinterpret_cast<const float*>(&velAtPt);
        const float closingVel = (vPt[2] * dirF[2] + vPt[1] * dirF[1] + vPt[0] * dirF[0]) - 3.0f;

        if (closingVel < 0.0f)
        {
            const float negClose = -closingVel;
            impulseVec[0] = negClose * dirF[0]; impulseVec[1] = negClose * dirF[1]; impulseVec[2] = negClose * dirF[2];
            const float massScaled = CallVTable<float>(CEntity::GetPhArchetype(), 0x24) * 1.5f;
            float forceVec[3] = { impulseVec[0] * massScaled, impulseVec[1] * massScaled, impulseVec[2] * massScaled };
            CVehicle::AddVehUnk10A0(forceVec);

            const float effMass = static_cast<float>(CPhysical::CalcEffectiveMass(pDir, pPos)) * 0.30000001f;
            const float sImpX = impulseVec[0] * effMass, sImpY = impulseVec[1] * effMass, sImpZ = impulseVec[2] * effMass;
            const float torqueVec[3] = {
                sImpY * offF[2] - sImpZ * offF[1], sImpZ * offF[0] - sImpX * offF[2], sImpX * offF[1] - sImpY * offF[0]
            };
            CVehicle::AddVehUnk10B0(torqueVec);

            if (nMyComponent == static_cast<int>(m_nMainRotorChildIdx))
            {
                const auto* upAxis = BaseField<const float*>(0x0020) + 8;
                float inertiaBuf[4] = {};
                const auto* inertia = Core::Hook::CallMethod<const float*>(0x008B83C0, this, inertiaBuf);
                const float rotScale = inertia[2] * m_fMainRotorSpeed * 0.69999999f;
                const float rotTorque[3] = { upAxis[0] * rotScale, upAxis[1] * rotScale, upAxis[2] * rotScale };
                CVehicle::AddVehUnk10B0(rotTorque);

                const auto* mCur = BaseField<const float*>(0x0020);
                const float rx = posF[0] - mCur[12], ry = posF[1] - mCur[13], rz = posF[2] - mCur[14];
                forceVec[0] += (rz * rotTorque[1] - ry * rotTorque[2]);
                forceVec[1] += (rx * rotTorque[2] - rz * rotTorque[0]);
                forceVec[2] += (ry * rotTorque[0] - rx * rotTorque[1]);
            }

            if (Core::Hook::CallMethod<bool>(0x004E0460, pOther))
            {
                void* otherFrag = CallVTable<void*>(pOther, 0xA0);
                if (otherFrag == nullptr || !Core::Hook::CallMethod<bool>(0x00517AA0, otherFrag, nOtherComponent))
                {
                    const float maxImp = std::min(CallVTable<float>(pOther->GetPhArchetype(), 0x24), 200.0f) * 10.0f;
                    forceVec[0] *= 0.5f; forceVec[1] *= 0.5f; forceVec[2] *= 0.5f;
                    const float fLenSq = forceVec[0] * forceVec[0] + forceVec[1] * forceVec[1] + forceVec[2] * forceVec[2];
                    if (fLenSq > maxImp * maxImp)
                    {
                        const float clampScale = maxImp / std::sqrt(fLenSq);
                        forceVec[0] *= clampScale; forceVec[1] *= clampScale; forceVec[2] *= clampScale;
                    }

                    const auto* otherMat = *reinterpret_cast<const float* const*>(otherBytes + 0x20);
                    const float* otherOrigin = (otherMat != nullptr) ? (otherMat + 12) : reinterpret_cast<const float*>(otherBytes + 0x10);
                    CVector otherOff{};
                    auto* oOff = reinterpret_cast<float*>(&otherOff);
                    oOff[0] = pOtherPos[0] - otherOrigin[0]; oOff[1] = pOtherPos[1] - otherOrigin[1]; oOff[2] = pOtherPos[2] - otherOrigin[2];
                    const float oLenSq = oOff[0] * oOff[0] + oOff[1] * oOff[1] + oOff[2] * oOff[2];
                    const float otherRad = CallVTable<float>(pOther, 0x58);
                    if (oLenSq > otherRad * otherRad)
                    {
                        const float s = otherRad / std::sqrt(oLenSq);
                        oOff[0] *= s; oOff[1] *= s; oOff[2] *= s;
                    }

                    CVector negImp{};
                    auto* ni = reinterpret_cast<float*>(&negImp);
                    ni[0] = -forceVec[0]; ni[1] = -forceVec[1]; ni[2] = -forceVec[2];

                    if ((*reinterpret_cast<const uint32_t*>(otherBytes + 0x28) & 0x3C0u) == 0xC0u)
                    {
                        if (!Core::Hook::CallMethod<bool>(0x00426A90, pOther)) return;
                        pOther->ApplyImpulse(&negImp, &otherOff, nOtherComponent);
                    }
                    else
                        pOther->ApplyImpulseToLevelScaled(&negImp, &otherOff, nOtherComponent, 0, 500.0f);
                }
            }

            const float selfMass = CallVTable<float>(CEntity::GetPhArchetype(), 0x24);
            impulseVec[0] *= selfMass; impulseVec[1] *= selfMass; impulseVec[2] *= selfMass;
        }
    }

    float dmgMult = 1.0f;
    if (m_fMainRotorHealth <= 0.0f || m_fTailRotorHealth <= 0.0f
        || (m_nTailBoomGroupIdx > -1 && Core::Hook::CallMethod<bool>(0x00517A60, fragInst, static_cast<int>(m_nTailBoomGroupIdx))))
        dmgMult = 10.0f;
    else if ((BaseField<uint8_t>(0x0F66) & 1u) != 0u) dmgMult = 0.40000001f;
    else if (BaseField<void*>(0x0FA0) == nullptr) dmgMult = 3.0f;

    bool bTailRotorHit = false, bDealtDamage = false;
    const float impMag = std::sqrt(impulseVec[0] * impulseVec[0] + impulseVec[1] * impulseVec[1] + impulseVec[2] * impulseVec[2]);

    if (nMyComponent == static_cast<int>(m_nMainRotorChildIdx) && m_fMainRotorSpeed > 0.0f
        && !Core::Hook::CallMethod<bool>(0x00517AA0, fragInst, static_cast<int>(m_nMainRotorChildIdx)))
    {
        const auto* matTable = Core::StaticRef<const uint32_t*>(0x018A87B8);
        if (static_cast<uint32_t>(static_cast<uint8_t>(nMaterialId)) == matTable[8])
            nMaterialId = static_cast<int>(matTable[9]);

        if (nTimeSlice == Core::StaticRef<int32_t>(0x00F36DFC) - 1 && (Core::StaticRef<uint32_t>(0x011DDF38) & 3u) == 0u)
        {
            const auto* m = BaseField<const float*>(0x0020);
            float sparkPos[4] = { posF[0], posF[1], posF[2], 0.0f }, sparkDir[4] = { dirF[0], dirF[1], dirF[2], 0.0f }, zeroVel[4] = {};
            float toCenter[4] = { m[12] - posF[0], m[13] - posF[1], m[14] - posF[2], 0.0f };
            Core::Hook::CallMethod<void>(0x0042F5D0, toCenter);
            float tangent[4] = {};
            Core::Hook::Call<void>(0x008B83F0, tangent, toCenter, m + 8);
            Core::Hook::CallMethod<void>(0x0042F5D0, tangent);
            Core::Hook::CallMethod<void>(0x00C49E60, reinterpret_cast<void*>(Core::Rebase(0x016D8DF0)),
                this, sparkPos, sparkDir, tangent, Core::StaticRef<const uint32_t*>(0x018A87B8)[14], nMaterialId, zeroVel, 0, 100000.0f, 100000.0f);
            pOther->TriggerModelEffectsType1(reinterpret_cast<int>(sparkPos), reinterpret_cast<int>(sparkDir), 0, 100000.0f);
        }

        if ((BaseField<uint8_t>(0x0F70) & 4u) != 0u && !isClone)
        {
            const float invMass = CallVTable<float>(CEntity::GetPhArchetype(), 0x28);
            bDealtDamage = true;
            m_fMainRotorHealth -= (invMass * impMag * 0.5f + Core::StaticRef<float>(0x011DDE7C) * 5.0f) * dmgMult;
            if (m_fMainRotorHealth <= 0.0f) BreakMainRotor();
        }

        uint8_t inter[0x60] = {};
        Core::Hook::CallMethod<void>(0x00425360, inter);
        *reinterpret_cast<void**>(inter + 0x00)   = *reinterpret_cast<void**>(otherBytes + 0x38);
        *reinterpret_cast<float*>(inter + 0x10)   = posF[0]; *reinterpret_cast<float*>(inter + 0x14) = posF[1]; *reinterpret_cast<float*>(inter + 0x18) = posF[2];
        *reinterpret_cast<int32_t*>(inter + 0x48) = nMaterialId;
        *reinterpret_cast<int16_t*>(inter + 0x52) = static_cast<int16_t>(nOtherComponent);
        Core::Hook::CallMethod<void>(0x00AD9150, reinterpret_cast<void*>(Core::Rebase(0x01674D30)), inter);
    }
    else if (nMyComponent == static_cast<int>(m_nTailRotorChildIdx) && m_fMainRotorSpeed > 0.0f
             && !Core::Hook::CallMethod<bool>(0x00517AA0, fragInst, static_cast<int>(m_nTailRotorChildIdx)))
    {
        bTailRotorHit = true;
        if ((BaseField<uint8_t>(0x0F70) & 4u) != 0u && !isClone)
        {
            const float invMass = CallVTable<float>(CEntity::GetPhArchetype(), 0x28);
            bDealtDamage = true;
            m_fTailRotorHealth -= (invMass * impMag + Core::StaticRef<float>(0x011DDE7C) * 10.0f) * dmgMult;
            if (m_fTailRotorHealth <= 0.0f) BreakTailRotor();
        }
    }

    const auto* fragType = Core::Hook::CallMethod<const uint8_t*>(0x0051DDD0, fragInst);
    const auto* const* children = *reinterpret_cast<const uint8_t* const* const*>(fragType + 0xD4);
    const int childGroup = static_cast<int>(children[nMyComponent][0x0C]);

    if ((childGroup == static_cast<int>(m_nTailBoomGroupIdx) || bTailRotorHit)
        && m_nTailBoomGroupIdx > -1
        && !Core::Hook::CallMethod<bool>(0x00517A60, fragInst, static_cast<int>(m_nTailBoomGroupIdx))
        && (BaseField<uint8_t>(0x0F70) & 4u) != 0u && !isClone)
    {
        const float invMass = CallVTable<float>(CEntity::GetPhArchetype(), 0x28);
        m_fTailBoomHealth -= invMass * impMag * 6.0f * dmgMult;
        if (m_fTailBoomHealth <= 0.0f)
        {
            const auto* fragType2 = Core::Hook::CallMethod<const uint8_t*>(0x0051DDD0, fragInst);
            const auto* const* groups = *reinterpret_cast<const uint8_t* const* const*>(fragType2 + 0xD0);
            const uint8_t* grp = groups[m_nTailBoomGroupIdx];
            const int startChild = static_cast<int>(grp[0x10E]), endChild = startChild + static_cast<int>(grp[0x10F]);
            if (startChild < endChild)
            {
                uint32_t mask = *reinterpret_cast<uint32_t*>(fragInst + 0xA4);
                for (int c = startChild; c < endChild; ++c) mask &= ~(1u << c);
                *reinterpret_cast<uint32_t*>(fragInst + 0xA4) = mask;
            }
        }
    }
    else if (!bDealtDamage) return;

    if (CallVTable<float>(this, 0xFC) >= 1000.0f && !Core::Hook::CallMethod<bool>(0x004443C0, this))
        CallVTable<void>(this, 0xF8, -1.0f);
}

// 42. 0x008BCAF0 — CHeli::QueueRotorCollision
float* __cdecl CHeli::QueueRotorCollision(
    CEntity* pHeli, void* pOtherPhInst, const float* pNormal,
    const float* pWorldPos, int nMyComponent, int nOtherComponent,
    int nMaterialId, const float* pImpulse)
{
    auto* pOther = Core::Hook::Call<CEntity*>(0x00A72220, pOtherPhInst);
    int32_t& count = Core::StaticRef<int32_t>(0x0127FCC4);
    if (count >= 20 || pOther == nullptr) return reinterpret_cast<float*>(static_cast<uintptr_t>(count));

    const auto* otherBytes = reinterpret_cast<const uint8_t*>(pOther);
    if (*reinterpret_cast<void* const*>(otherBytes + 0x38) == nullptr)
        return reinterpret_cast<float*>(static_cast<uintptr_t>(count));

    auto* entries = reinterpret_cast<RotorCollisionEntry*>(Core::Rebase(0x0127FCD0));
    for (int32_t i = 0; i < count; ++i)
        if (entries[i].pHeli == pHeli && entries[i].pOther == pOther)
            return reinterpret_cast<float*>(static_cast<uintptr_t>(count));

    RotorCollisionEntry& e = entries[count];
    e.pHeli = pHeli; pHeli->RegisterReference(&e.pHeli);
    e.pOther = pOther; pOther->RegisterReference(&e.pOther);
    e.normal[0] = pNormal[0]; e.normal[1] = pNormal[1]; e.normal[2] = pNormal[2];
    e.worldPos[0] = pWorldPos[0]; e.worldPos[1] = pWorldPos[1]; e.worldPos[2] = pWorldPos[2];
    e.myComponent = nMyComponent; e.otherComponent = nOtherComponent; e.materialId = nMaterialId;
    if (pImpulse != nullptr) { e.impulse[0] = pImpulse[0]; e.impulse[1] = pImpulse[1]; e.impulse[2] = pImpulse[2]; }
    else                     { e.impulse[0] = 0.0f; e.impulse[1] = 0.0f; e.impulse[2] = 0.0f; }

    float lx = 0.0f, ly = 0.0f, lz = 0.0f;
    if ((*reinterpret_cast<const uint32_t*>(otherBytes + 0x28) & 0x3C0u) == 0xC0u)
    {
        alignas(16) float pedMat[16] = {};
        float bx = 0.0f, by = 0.0f, bz = 0.0f;
        if (Core::Hook::CallMethod<bool>(0x008A4F50, pOther, pedMat, 0)) { bx = pedMat[12]; by = pedMat[13]; bz = pedMat[14]; }
        else { const auto* inst = *reinterpret_cast<const float* const*>(otherBytes + 0x38); bx = inst[16]; by = inst[17]; bz = inst[18]; }
        lx = pWorldPos[0] - bx; ly = pWorldPos[1] - by; lz = pWorldPos[2] - bz;
    }
    else
    {
        const auto* inst = *reinterpret_cast<const float* const*>(otherBytes + 0x38);
        const float dx = pWorldPos[0] - inst[16], dy = pWorldPos[1] - inst[17], dz = pWorldPos[2] - inst[18];
        const float* m = inst + 4;
        lx = m[2] * dz + m[1] * dy + m[0] * dx;
        ly = m[6] * dz + m[5] * dy + m[4] * dx;
        lz = m[10] * dz + m[9] * dy + m[8] * dx;
    }

    e.localOffset[0] = lx; e.localOffset[1] = ly; e.localOffset[2] = lz;
    ++count;
    return e.localOffset;
}

// 43. 0x008BCD40 — CHeli::ProcessQueuedRotorCollisions
void __cdecl CHeli::ProcessQueuedRotorCollisions(int nTimeSlice)
{
    int32_t& count = Core::StaticRef<int32_t>(0x0127FCC4);
    auto* entries = reinterpret_cast<RotorCollisionEntry*>(Core::Rebase(0x0127FCD0));

    for (int32_t i = 0; i < count; ++i)
    {
        RotorCollisionEntry& e = entries[i];
        if (e.pHeli != nullptr && e.pOther != nullptr)
        {
            const auto* otherBytes = reinterpret_cast<const uint8_t*>(e.pOther);
            float otherWorldPos[4] = {};
            if ((*reinterpret_cast<const uint32_t*>(otherBytes + 0x28) & 0x3C0u) == 0xC0u)
            {
                alignas(16) float pedMat[16] = {};
                float bx = 0.0f, by = 0.0f, bz = 0.0f;
                if (Core::Hook::CallMethod<bool>(0x008A4F50, e.pOther, pedMat, 0)) { bx = pedMat[12]; by = pedMat[13]; bz = pedMat[14]; }
                else { const auto* inst = *reinterpret_cast<const float* const*>(otherBytes + 0x38); bx = inst[16]; by = inst[17]; bz = inst[18]; }
                otherWorldPos[0] = e.localOffset[0] + bx; otherWorldPos[1] = e.localOffset[1] + by; otherWorldPos[2] = e.localOffset[2] + bz;
            }
            else
            {
                const auto* inst = *reinterpret_cast<const float* const*>(otherBytes + 0x38);
                const float* m = inst + 4;
                const float lx = e.localOffset[0], ly = e.localOffset[1], lz = e.localOffset[2];
                otherWorldPos[0] = m[8] * lz + m[4] * ly + m[0] * lx + m[12];
                otherWorldPos[1] = m[9] * lz + m[5] * ly + m[1] * lx + m[13];
                otherWorldPos[2] = m[10] * lz + m[6] * ly + m[2] * lx + m[14];
            }

            const float* impOverride = (e.impulse[0] == 0.0f && e.impulse[1] == 0.0f && e.impulse[2] == 0.0f) ? nullptr : e.impulse;
            reinterpret_cast<CHeli*>(e.pHeli)->ProcessRotorCollisionDamage(
                reinterpret_cast<CPhysical*>(e.pOther), impOverride, reinterpret_cast<const CVector*>(e.normal),
                reinterpret_cast<const CVector*>(e.worldPos), otherWorldPos, e.myComponent, e.otherComponent, e.materialId, nTimeSlice);
        }
        if (e.pHeli != nullptr)  { e.pHeli->CleanUpOldReference(&e.pHeli);   e.pHeli = nullptr; }
        if (e.pOther != nullptr) { e.pOther->CleanUpOldReference(&e.pOther); e.pOther = nullptr; }
    }
    count = 0;
}

// 44. 0x008BCF60 — CHeli::ProcessWeapons
void CHeli::ProcessWeapons(bool bFirePrimary, bool bFireSecondary)
{
    if ((BaseField<uint32_t>(0x0028) & 0x7C00u) != 0u) return;

    auto ensureWeapon = [this](void*& slot, int weaponType) {
        if (slot != nullptr) Core::Hook::CallMethod<void>(0x009763E0, slot, this);
        else
        {
            void* mem = Core::Hook::Call<void*>(0x004011D0, 112);
            void* wep = (mem != nullptr) ? Core::Hook::CallMethod<void*>(0x00976BE0, mem) : nullptr;
            slot = wep;
            Core::Hook::CallMethod<void>(0x00976C20, wep, weaponType, 25000, 0);
        }
    };

    const int32_t modelIdx = BaseField<int16_t>(0x002E);
    const auto* const* modelInfoPtrs = reinterpret_cast<const uint8_t* const*>(Core::Rebase(0x015F73B0));
    const float dt = Core::StaticRef<float>(0x011DDE7C);

    if (modelIdx == Core::StaticRef<int32_t>(0x012304E4) || modelIdx == Core::StaticRef<int32_t>(0x01230610))
    {
        ensureWeapon(m_pPrimaryWeapon, 20);
        const auto* m = BaseField<const float*>(0x0020);
        m_vWeaponAimPoint.x = m[12] + m[4] * 80.0f; m_vWeaponAimPoint.y = m[13] + m[5] * 80.0f;
        m_vWeaponAimPoint.z = m[14] + m[6] * 80.0f; m_vWeaponAimPoint.w = 0.0f;

        if (!bFirePrimary) { m_fWeaponSpinUp = std::max(m_fWeaponSpinUp - dt * 25.0f, 0.0f); return; }
        m_fWeaponSpinUp = std::min(m_fWeaponSpinUp + dt * 25.0f, 1.0f);
        if (m_fWeaponSpinUp > 0.89999998f)
        {
            static constexpr int kBarrels[4] = { 81, 83, 82, 84 };
            const int32_t boneId = (*reinterpret_cast<const int32_t* const*>(modelInfoPtrs[modelIdx] + 0xCC))[kBarrels[m_nWeaponBarrelIndex]];
            if (boneId <= -1) ++m_nWeaponBarrelIndex;
            else
            {
                alignas(16) float muzzleMat[16] = {};
                Core::Hook::CallMethod<void>(0x00441ED0, muzzleMat, Core::Hook::CallMethod<void*>(0x004D9100, this, boneId));
                Core::Hook::CallMethod<void>(0x00513430, muzzleMat, BaseField<void*>(0x0020));
                const auto* curM = BaseField<const float*>(0x0020);
                const float startPt[3] = { muzzleMat[12], muzzleMat[13], muzzleMat[14] };
                const float endPt[3]   = { curM[12] + curM[4] * 80.0f, curM[13] + curM[5] * 80.0f, curM[14] + curM[6] * 80.0f };
                if (Core::Hook::CallMethod<bool>(0x0097D7C0, m_pPrimaryWeapon, this, muzzleMat, startPt, endPt, 0, 0, 0, 0, -1.0f))
                {
                    ++m_nWeaponBarrelIndex;
                    Core::Hook::Call<void>(0x00933960, startPt, endPt);
                }
            }
            if (m_nWeaponBarrelIndex > 3u) m_nWeaponBarrelIndex = 0u;
        }
        return;
    }

    if ((modelIdx != Core::StaticRef<int32_t>(0x01230364) && modelIdx != Core::StaticRef<int32_t>(0x01230AD8))
        || (BaseField<uint8_t>(0x0118) & 1u) != 0u) return;

    ensureWeapon(m_pPrimaryWeapon, 37);
    if (m_pPrimaryWeapon != nullptr && (m_nHeliFlags & 0x04u) == 0u)
    {
        const uint32_t wepType = *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(m_pPrimaryWeapon) + 0x18);
        const auto* info1 = Core::Hook::Call<const uint8_t*>(0x00924E80, wepType);
        void* info2 = Core::Hook::Call<void*>(0x00924E80, *reinterpret_cast<const uint32_t*>(info1 + 0xA8));
        if (info2 != nullptr)
        {
            const int projModelIdx = Core::Hook::CallMethod<int>(0x00925120, info2);
            if (projModelIdx > -1)
            {
                const int streamMod = Core::StaticRef<int32_t>(0x015F73A0);
                CStreaming::RequestModel(projModelIdx, streamMod, 8);
                if (CStreaming::HasModelLoaded(projModelIdx, streamMod))
                {
                    auto** nonConstModels = reinterpret_cast<void**>(Core::Rebase(0x015F73B0));
                    Core::Hook::CallMethod<void>(0x0098E460, nonConstModels[projModelIdx]);
                    m_nHeliFlags |= 0x04u;
                }
            }
        }
    }

    if (bFirePrimary)
    {
        static constexpr int kRocketBones[2] = { 81, 84 };
        const int32_t boneId = (*reinterpret_cast<const int32_t* const*>(modelInfoPtrs[modelIdx] + 0xCC))[kRocketBones[m_nWeaponBarrelIndex]];
        if (boneId <= -1) ++m_nWeaponBarrelIndex;
        else
        {
            alignas(16) float muzzleMat[16] = {};
            Core::Hook::CallMethod<void>(0x00441ED0, muzzleMat, Core::Hook::CallMethod<void*>(0x004D9100, this, boneId));
            Core::Hook::CallMethod<void>(0x00513430, muzzleMat, BaseField<void*>(0x0020));
            const auto* curM = BaseField<const float*>(0x0020);
            const float startPt[3] = { muzzleMat[12], muzzleMat[13], muzzleMat[14] };
            const float endPt[3]   = { curM[12] + curM[4] * 80.0f, curM[13] + curM[5] * 80.0f, curM[14] + curM[6] * 80.0f };
            if (Core::Hook::CallMethod<bool>(0x0097D7C0, m_pPrimaryWeapon, this, muzzleMat, startPt, endPt, 0, 0, 0, 0, -1.0f))
                ++m_nWeaponBarrelIndex;
        }
        if (m_nWeaponBarrelIndex > 1u) m_nWeaponBarrelIndex = 0u;
    }

    ensureWeapon(BaseField<void*>(0x14E0), 39);
    if (bFireSecondary)
    {
        m_fWeaponSpinUp = std::min(m_fWeaponSpinUp + dt * 25.0f, 1.0f);
        if (m_fWeaponSpinUp > 0.89999998f)
        {
            static constexpr int kGunBones[2] = { 82, 83 };
            for (int i = 0; i < 2; ++i)
            {
                const int32_t boneId = (*reinterpret_cast<const int32_t* const*>(modelInfoPtrs[modelIdx] + 0xCC))[kGunBones[i]];
                if (boneId > -1)
                {
                    alignas(16) float muzzleMat[16] = {};
                    Core::Hook::CallMethod<void>(0x00441ED0, muzzleMat, Core::Hook::CallMethod<void*>(0x004D9100, this, boneId));
                    Core::Hook::CallMethod<void>(0x00513430, muzzleMat, BaseField<void*>(0x0020));
                    const auto* curM = BaseField<const float*>(0x0020);
                    const float startPt[3] = { muzzleMat[12], muzzleMat[13], muzzleMat[14] };
                    const float endPt[3]   = { curM[12] + curM[4] * 80.0f, curM[13] + curM[5] * 80.0f, curM[14] + curM[6] * 80.0f };
                    Core::Hook::CallMethod<void>(0x00976360, BaseField<void*>(0x14E0), this);
                    if (Core::Hook::CallMethod<bool>(0x0097D7C0, BaseField<void*>(0x14E0), this, muzzleMat, startPt, endPt, 0, 0, 0, 0, -1.0f))
                        Core::Hook::Call<void>(0x00933960, startPt, endPt);
                }
            }
        }
    }
    else m_fWeaponSpinUp = std::max(m_fWeaponSpinUp - dt * 25.0f, 0.0f);
}

// 45. 0x008BD5E0 — CHeli::PoolGetIndexThunk
int __fastcall CHeli::PoolGetIndexThunk(void* pPool, void* /*edx*/, void* pItem)
{
    return Core::Hook::CallMethod<int>(0x00447280, pPool, pItem);
}

// 46. 0x008BD5F0 — CHeli::CreateNetObject
void* CHeli::CreateNetObject(int a2, int a3, char a4, char a5, int a6)
{
    void* factory = Core::Hook::CallMethod<void*>(0x0047E4A0, Core::StaticRef<void*>(0x018A83A8));
    void* netObj = (factory != nullptr)
        ? Core::Hook::CallMethod<void*>(0x004E3560, factory, this, 8, a2, a3, static_cast<int>(a4), static_cast<int>(a5))
        : nullptr;
    BaseField<void*>(0x006C) = netObj;
    Core::Hook::CallMethod<void>(0x0049F330, netObj, a6);
    return BaseField<void*>(0x006C);
}

// 47. 0x008BD640 — CHeli::ProcessDriverInputs
void CHeli::ProcessDriverInputs(CPed* pDriver)
{
    auto* pPad = Core::Hook::CallMethod<uint8_t*>(0x009BE5D0, pDriver);
    const bool bMouseFlightEnabled = (Core::StaticRef<int32_t>(0x010C7C78) == 1);

    const float throttleUp   = Core::Hook::Call<float>(0x008348B0, pPad + 0x2A08);
    const float throttleDown = Core::Hook::Call<float>(0x008348B0, pPad + 0x2A18);
    const float throttleDiff = throttleUp - throttleDown;

    float hoverThrottle = 0.0f;
    if (CVehicle::CountActiveSubObjFD0() == 0)
    {
        float velBuf[4] = {};
        const float vz = CallVTable<const float*>(this, 0xEC, velBuf)[2];
        hoverThrottle = std::clamp(1.0f - vz * 0.2f, 0.0f, 1.0f) * Core::StaticRef<float>(0x00EBE688);
    }

    float targetThrottle = hoverThrottle;
    if (throttleDiff > 0.0099999998f)       targetThrottle = throttleDiff + 1.0f;
    else if (throttleDiff < -0.0099999998f) targetThrottle = std::max(throttleDiff + 0.5f, -0.1f);

    const float rawDt = Core::StaticRef<float>(0x011DDE7C);
    const float thrAlpha = static_cast<float>(std::pow(Core::StaticRef<double>(0x00D6B3D8), static_cast<double>(rawDt)));
    m_fThrottleControl = (1.0f - thrAlpha) * targetThrottle + m_fThrottleControl * thrAlpha;
    Core::StaticRef<uint32_t>(0x0161924C) = 0u;

    void* stickCtrl = Core::Hook::CallMethod<void*>(0x00839330, pPad);
    m_fPitchControl = Core::Hook::Call<float>(0x008347C0, stickCtrl);
    m_fRollControl  = -Core::Hook::CallMethod<float>(0x00839110, pPad);

    if (pPad != nullptr && pPad[0x328D] != 0u) { m_fPitchControl = 0.0f; m_fRollControl = 0.0f; }

    const float dt = (rawDt > 0.0f) ? rawDt : 0.0f;
    const uint32_t nowMs = Core::StaticRef<uint32_t>(0x011DDE74);

    if (m_fPitchControl == 0.0f && pPad[0x328D] != 0u)
    {
        bool bFromMouse = false;
        float pitchDelta = 0.0f;
        if (bMouseFlightEnabled && (Core::StaticRef<uint32_t>(0x0188ABA0) & 2u) == 0u && Core::StaticRef<uint32_t>(0x010FB7F8) != 0u)
        {
            void* mouseAxis = Core::Hook::CallMethod<void*>(0x008390D0, pPad);
            pitchDelta = std::clamp(Core::Hook::Call<float>(0x00839570, mouseAxis, 1) * 2.0f, -1.0f, 1.0f);
            bFromMouse = true;
        }
        if (bFromMouse && pitchDelta != 0.0f) m_bMouseControlActive = 1u;
        else
        {
            pitchDelta = Core::Hook::Call<float>(0x008348B0, pPad + 0x2F78) - Core::Hook::Call<float>(0x008348B0, pPad + 0x2F68);
            if (pitchDelta == 0.0f) { if (m_bMouseControlActive == 0u) m_fKbPitchAccum = 0.0f; }
            else m_bMouseControlActive = 0u;
        }
        if (pitchDelta != 0.0f)
        {
            m_nLastKbPitchTimeMs = nowMs;
            float rate = 180.0f;
            if (std::fabs(m_fKbPitchAccum) > 0.5f && bFromMouse)
                rate = 540.0f - (2.0f * (1.0f - Core::Hook::Call<float>(0x00424C00, m_fKbPitchAccum))) * 360.0f + 180.0f;
            m_fKbPitchAccum = std::clamp(m_fKbPitchAccum + (rate * 0.011111111f) * pitchDelta * dt, -0.77777779f, 0.77777779f);
        }
        const bool recenterBtn = static_cast<uint8_t>(pPad[0x293E] ^ pPad[0x293C]) > 0x7Fu;
        if ((m_fKbPitchAccum != 0.0f && std::fabs(m_fKbPitchAccum) < 0.1f && (nowMs - m_nLastKbPitchTimeMs) > 500u) || recenterBtn)
        {
            m_fKbPitchAccum *= 0.69999999f;
            if (std::fabs(m_fKbPitchAccum) < 0.0099999998f) m_fKbPitchAccum = 0.0f;
        }
        m_fPitchControl = m_fKbPitchAccum;
    }
    else { m_fKbPitchAccum = 0.0f; m_nLastKbPitchTimeMs = nowMs; }

    if (m_fRollControl == 0.0f && pPad[0x328D] != 0u)
    {
        const float rollDelta = Core::Hook::Call<float>(0x008348B0, pPad + 0x2F88) - Core::Hook::Call<float>(0x008348B0, pPad + 0x2F98);
        if (rollDelta == 0.0f) { if (m_bMouseControlActive == 0u) m_fKbRollAccum = 0.0f; }
        else m_bMouseControlActive = 0u;
        if (rollDelta != 0.0f)
        {
            m_nLastKbRollTimeMs = nowMs;
            m_fKbRollAccum = std::clamp(m_fKbRollAccum + rollDelta * dt * 2.0f, -0.77777779f, 0.77777779f);
        }
        const bool recenterBtn = static_cast<uint8_t>(pPad[0x293E] ^ pPad[0x293C]) > 0x7Fu;
        if ((m_fKbRollAccum != 0.0f && std::fabs(m_fKbRollAccum) < 0.15000001f && (nowMs - m_nLastKbRollTimeMs) > 500u) || recenterBtn)
        {
            m_fKbRollAccum *= 0.69999999f;
            if (std::fabs(m_fKbRollAccum) < 0.0099999998f) m_fKbRollAccum = 0.0f;
        }
        m_fRollControl = m_fKbRollAccum;
    }
    else { m_fKbRollAccum = 0.0f; m_nLastKbRollTimeMs = nowMs; }

    m_fPitchControl = std::clamp(m_fPitchControl, -1.0f, 1.0f);
    m_fRollControl  = std::clamp(m_fRollControl,  -1.0f, 1.0f);

    const int32_t yawR = static_cast<int32_t>(static_cast<uint8_t>(pPad[0x2A3E] ^ pPad[0x2A3C]));
    const int32_t yawL = static_cast<int32_t>(static_cast<uint8_t>(pPad[0x2A2E] ^ pPad[0x2A2C]));
    m_fYawControl = static_cast<float>(yawR - yawL) * 0.0039215689f;

    if (pPad[0x328D] != 0u && bMouseFlightEnabled && m_fYawControl == 0.0f && (Core::StaticRef<uint32_t>(0x0188ABA0) & 2u) == 0u)
    {
        void* mouseX = Core::Hook::CallMethod<void*>(0x00839090, pPad);
        m_fYawControl = Core::Hook::Call<float>(0x00839480, mouseX, 0) * 3.0f;
    }

    const auto* fwdAxis = BaseField<const float*>(0x0020) + 4;
    float velBuf[4] = {};
    const auto* vel = CallVTable<const float*>(this, 0xEC, velBuf);
    const float fwdSpeed = fwdAxis[2] * vel[2] + fwdAxis[1] * vel[1] + fwdAxis[0] * vel[0];
    if (fwdSpeed > 5.0f) m_fYawControl -= m_fRollControl * std::min((fwdSpeed - 5.0f) * 0.1f, 1.0f);

    BaseField<uint8_t>(0x0F64) &= static_cast<uint8_t>(~0x80u);
    BaseField<float>(0x10D8) = 0.0f; BaseField<float>(0x10CC) = 1.0f; BaseField<float>(0x10C8) = 0.0f;

    if ((Core::StaticRef<uint8_t>(0x010C7F6F) == 0u || !Core::Hook::Call<bool>(0x00462F90))
        && pPad == reinterpret_cast<uint8_t*>(Core::Rebase(0x01102D20)))
    {
        Core::Hook::CallMethod<void>(0x009BFAF0, CPlayerInfo::FindPlayerPedFast());
        bool bAutoHover = true;
        if (CVehicle::CountActiveSubObjFD0() > 0)
        {
            const auto* v = CallVTable<const float*>(this, 0xEC, velBuf);
            if (v[0] * v[0] + v[1] * v[1] + v[2] * v[2] < 16.0f) bAutoHover = false;
        }
        if (bAutoHover)
        {
            const auto* m = BaseField<const float*>(0x0020);
            Core::Hook::Call<void>(0x00BF2740, this, Core::Hook::Call<float>(0x00A4E5D0, m[4], m[5]), m + 12, 1, 1, 0);
        }
        else { m_fThrottleControl = 0.0f; m_fYawControl = 0.0f; m_fPitchControl = 0.0f; m_fRollControl = 0.0f; }
    }

    ProcessWeapons(IsPrimaryWeaponFiring(pDriver), IsSecondaryWeaponFiring(pDriver));
}

// 48. 0x008BDEE0 — CHeli::ProcessCollisions
void CHeli::ProcessCollisions(void** ppContacts, void* pThisPhInst, int nUnused, int nCount)
{
    (void)nUnused;
    int i = 0;
    for (; i < nCount; ++i)
    {
        auto* pManifold = reinterpret_cast<uint8_t*>(ppContacts[i]);
        const auto* pair = *reinterpret_cast<const uint32_t* const*>(pManifold + 0xA0);
        void* instA = reinterpret_cast<void*>(static_cast<uintptr_t>(pair[13]));
        const bool isA = (pThisPhInst == instA);
        const int myComp = static_cast<int>(isA ? pair[26] : pair[28]);
        if (myComp != static_cast<int>(m_nMainRotorChildIdx) && myComp != static_cast<int>(m_nTailRotorChildIdx)) continue;

        if (m_fMainRotorSpeed > 0.0f)
        {
            const auto* contactPos = reinterpret_cast<const float*>(pManifold + (isA ? 0x40 : 0x30));
            const auto* rawNorm    = reinterpret_cast<const float*>(pManifold + 0x50);
            const float normal[3]  = { isA ? rawNorm[0] : -rawNorm[0], isA ? rawNorm[1] : -rawNorm[1], isA ? rawNorm[2] : -rawNorm[2] };
            const uint8_t matId = Core::Hook::CallMethod<uint8_t>(0x00694E10, pManifold, isA ? 0 : 1);

            const auto* pair2 = *reinterpret_cast<const uint32_t* const*>(reinterpret_cast<const uint8_t*>(ppContacts[i]) + 0xA0);
            const bool isA2 = (pThisPhInst == reinterpret_cast<void*>(static_cast<uintptr_t>(pair2[13])));
            QueueRotorCollision(
                static_cast<CEntity*>(this),
                reinterpret_cast<void*>(static_cast<uintptr_t>(isA2 ? pair2[14] : pair2[13])),
                normal, contactPos, static_cast<int>(isA2 ? pair2[26] : pair2[28]),
                static_cast<int>(isA2 ? pair2[28] : pair2[26]), static_cast<int>(matId), nullptr);
        }
        reinterpret_cast<uint8_t*>(ppContacts[i])[0xA5] &= static_cast<uint8_t>(~1u);
    }
    CVehicle::ProcessCollisions(ppContacts, pThisPhInst, i, nCount);
}

// 49. 0x008BE090 — CHeli::PreRender
int CHeli::PreRender()
{
    if (!CTimer::GetIsPaused()
        && !Core::Hook::Call<bool>(0x007955D0)
        && Core::StaticRef<int32_t>(0x010D0170) != 1
        && Core::StaticRef<intptr_t>(0x010E1984) == -1
        && Core::StaticRef<int32_t>(0x00F0E4A0) != 18)
    {
        const float twoPi = Core::StaticRef<float>(0x00EBDEE4), negTwoPi = Core::StaticRef<float>(0x00EBE3A8);
        m_fMainRotorAngle -= m_fMainRotorSpeed * Core::StaticRef<float>(0x00F22270) * 0.029999999f;
        while (m_fMainRotorAngle < negTwoPi) m_fMainRotorAngle += twoPi;
        m_fTailRotorAngle -= m_fMainRotorSpeed * Core::StaticRef<float>(0x00F2226C) * 0.029999999f;
        while (m_fTailRotorAngle > twoPi) m_fTailRotorAngle -= twoPi;
    }

    Core::Hook::CallMethod<void>(0x009CC2A0, this, 89, 2, m_fMainRotorAngle, 1, 0, nullptr);
    Core::Hook::CallMethod<void>(0x009CC2A0, this, 90, 2, m_fMainRotorAngle, 1, 0, nullptr);
    Core::Hook::CallMethod<void>(0x009CC2A0, this, 91, 0, m_fTailRotorAngle, 1, 0, &m_vTailRotorOffset);
    Core::Hook::CallMethod<void>(0x009CC2A0, this, 92, 0, m_fTailRotorAngle, 1, 0, &m_vTailRotorOffset);
    return CAutomobile::PreRender();
}

// 50. 0x008BE200 — CHeli::UpdatePoliceHelis
int __cdecl CHeli::UpdatePoliceHelis()
{
    const uint32_t frameMod = Core::StaticRef<uint32_t>(0x011DDF38) & 0x0Fu;
    if (frameMod != 5u) return static_cast<int>(frameMod);

    auto* pWanted = Core::Hook::Call<CWanted*>(0x00817FD0);
    int32_t desiredHelis = Core::Hook::CallMethod<int32_t>(0x00920DC0, pWanted, pWanted->GetWantedLevel());
    const auto* pool = Core::StaticRef<VehiclePoolHeader*>(0x01619240);
    const int32_t localPlayerSlot = Core::StaticRef<int32_t>(0x00F1CC68);

    CHeli* assignedHelis[10] = {}, *slotOwners[3] = {};
    int32_t assignedCount = 0, totalActiveHelis = 0;

    for (int32_t idx = pool->size - 1; idx >= 0; --idx)
    {
        if (pool->flags[idx] < 0) continue;
        auto* pVeh = pool->items + static_cast<size_t>(idx) * static_cast<size_t>(pool->stride);
        if (pVeh == nullptr || *reinterpret_cast<const uint32_t*>(pVeh + 0x1354) != 4u) continue;
        auto* pHeli = reinterpret_cast<CHeli*>(pVeh);
        if ((*reinterpret_cast<const uint32_t*>(pVeh + 0x28) & 0x7C00u) != 0x0C00u)
        {
            const auto* drv = *reinterpret_cast<const uint8_t* const*>(pVeh + 0xFA0);
            if (CallVTable<bool>(pHeli, 0x144) || (drv != nullptr && drv[0x219] == 0u)) ++totalActiveHelis;
        }
        if (static_cast<int32_t>(pHeli->m_nTargetPlayerIndex) != localPlayerSlot) continue;

        if (Core::Hook::Call<bool>(0x00462F90))
        {
            if (pHeli->m_nTargetPlayerIndex >= 0)
            {
                const int slot = static_cast<int>(pHeli->m_nPoliceHeliSlot);
                if (slotOwners[slot] == nullptr) slotOwners[slot] = pHeli;
                else
                {
                    CHeli* pFollower = slotOwners[slot], *pLeader = pHeli;
                    if (pFollower->m_nTargetPlayerIndex < pHeli->m_nTargetPlayerIndex) { pLeader = pFollower; pFollower = pHeli; }
                    if (pFollower->m_pLeaderHeli != nullptr) pFollower->m_pLeaderHeli->CleanUpOldReference(&pFollower->m_pLeaderHeli);
                    pFollower->m_pLeaderHeli = static_cast<CEntity*>(pLeader);
                    static_cast<CEntity*>(pLeader)->RegisterReference(&pFollower->m_pLeaderHeli);
                }
            }
        }
        else if (assignedCount >= 1 && pHeli->m_pLeaderHeli != static_cast<CEntity*>(assignedHelis[0]))
        {
            if (pHeli->m_pLeaderHeli != nullptr) pHeli->m_pLeaderHeli->CleanUpOldReference(&pHeli->m_pLeaderHeli);
            pHeli->m_pLeaderHeli = static_cast<CEntity*>(assignedHelis[0]);
            static_cast<CEntity*>(assignedHelis[0])->RegisterReference(&pHeli->m_pLeaderHeli);
        }
        if (assignedCount < 10) assignedHelis[assignedCount++] = pHeli;
    }

    if (Core::StaticRef<uint8_t>(0x00F221EC) == 0u) desiredHelis = 0;
    if ((Core::Hook::Call<const uint8_t*>(0x00817FD0)[0x5B] & 1u) != 0u) desiredHelis = 0;

    auto cooldownElapsed = [localPlayerSlot]() -> bool {
        if (localPlayerSlot == -1) return true;
        const auto* const* players = reinterpret_cast<const uint8_t* const*>(Core::Rebase(0x011A7008));
        const uint8_t* pInfo = players[localPlayerSlot];
        if (pInfo == nullptr || *reinterpret_cast<const uint32_t*>(pInfo + 0x4C8) == 0u) return true;
        const auto* localInfo = Core::Hook::Call<const uint8_t*>(0x00404EE0);
        return Core::StaticRef<uint32_t>(0x011DDE74) > (*reinterpret_cast<const uint32_t*>(localInfo + 0x4C8) + 30000u);
    };

    if (desiredHelis > assignedCount
        && Core::Hook::CallMethod<int>(0x0089E690, Core::StaticRef<void*>(0x01619240)) > 4
        && Core::Hook::CallMethod<int>(0x00447270, Core::StaticRef<void*>(0x018A82AC)) > 4
        && Core::Hook::CallMethod<int>(0x008EF9A0, reinterpret_cast<void*>(Core::Rebase(0x01354040))) != 0
        && (!Core::Hook::Call<bool>(0x00462F90) || totalActiveHelis < 3)
        && cooldownElapsed())
    {
        const bool wantAnnihilator = Core::Hook::Call<CWanted*>(0x00817FD0)->GetWantedLevel() >= 5 || Core::Hook::Call<bool>(0x00462F90);
        const int32_t spawnModel = wantAnnihilator ? Core::StaticRef<int32_t>(0x012309DC) : Core::StaticRef<int32_t>(0x01230898);

        if (CStreaming::HasModelLoaded(spawnModel, Core::StaticRef<int32_t>(0x015F73A0)))
        {
            CHeli* pSpawned = SpawnPoliceHeli(reinterpret_cast<CEntity*>(CPlayerInfo::FindPlayerPed(0)), spawnModel);
            if (pSpawned != nullptr)
            {
                pSpawned->m_nTargetPlayerIndex = static_cast<int8_t>(localPlayerSlot);
                if (Core::Hook::Call<bool>(0x00462F90))
                    pSpawned->m_nPoliceHeliSlot = static_cast<int8_t>(localPlayerSlot % 3);
                else
                {
                    if (assignedCount >= 1 && assignedHelis[0]->m_nPoliceHeliSlot == 0) pSpawned->m_nPoliceHeliSlot = 1;
                    const int32_t spawnedModel = pSpawned->BaseField<int16_t>(0x002E);
                    CVector playerPos{};
                    if (spawnedModel == Core::StaticRef<int32_t>(0x01230898))
                    {
                        CVector* pPos = CPlayerInfo::FindPlayerCoors(&playerPos);
                        CWeaponInfo::RecordEvent40(reinterpret_cast<const char**>(Core::Rebase(0x01230894)), reinterpret_cast<float*>(pPos));
                    }
                    else if (spawnedModel == Core::StaticRef<int32_t>(0x012309DC))
                    {
                        CVector* pPos = CPlayerInfo::FindPlayerCoors(&playerPos);
                        CWeaponInfo::RecordEvent40(reinterpret_cast<const char**>(Core::Rebase(0x012309D8)), reinterpret_cast<float*>(pPos));
                    }
                }
                if (assignedCount < 10) assignedHelis[assignedCount++] = pSpawned;
                Core::Hook::CallMethod<void>(0x00A45920, reinterpret_cast<void*>(Core::Rebase(0x0165D340)),
                    1, 2, pSpawned->BaseField<const float*>(0x0020) + 12);
            }
        }
    }

    int32_t remainingNeeded = desiredHelis, result = 0;
    for (int32_t i = 0; i < assignedCount; ++i)
    {
        CHeli* pHeli = assignedHelis[i];
        if (pHeli != nullptr)
        {
            bool hasHealthyGunner = false;
            for (int seat = 1; seat <= 3; ++seat)
            {
                CPed* pPass = pHeli->GetPassenger(seat);
                if (pPass != nullptr && reinterpret_cast<const uint8_t*>(pPass)[0x211] == 0u) hasHealthyGunner = true;
            }
            if (remainingNeeded > 0 && hasHealthyGunner) --remainingNeeded;
            else
            {
                auto* pAi = Core::Hook::Call<uint8_t*>(0x00A26FC0, pHeli);
                const auto* m = pHeli->BaseField<const float*>(0x0020);
                const float fleeX = (m[12] > 0.0f) ? -3000.0f : 3000.0f, fleeY = (m[13] > 0.0f) ? -3000.0f : 3000.0f;
                if (pAi != nullptr)
                {
                    pAi[0x26] = 4u;
                    *reinterpret_cast<float*>(pAi + 0x04) = fleeX; *reinterpret_cast<float*>(pAi + 0x08) = fleeY; *reinterpret_cast<float*>(pAi + 0x0C) = 400.0f;
                    *reinterpret_cast<uint16_t*>(pAi + 0x22) = 400u; *reinterpret_cast<uint16_t*>(pAi + 0x20) = 400u;
                }
                pHeli->BaseField<uint8_t>(0x0EBE) = 8u; pHeli->BaseField<uint16_t>(0x0EBA) = 400u; pHeli->BaseField<uint16_t>(0x0EB8) = 400u;
                pHeli->BaseField<float>(0x0E9C) = fleeX; pHeli->BaseField<float>(0x0EA0) = fleeY; pHeli->BaseField<float>(0x0EA4) = 400.0f;
                pHeli->BaseField<uint8_t>(0x0F6F) |= 4u; pHeli->SetCreatedBy(1u);
                pHeli->BaseField<uint32_t>(0x12EC) = 0u; pHeli->BaseField<uint16_t>(0x1110) = 0u;
                auto* localInfo = Core::Hook::Call<uint8_t*>(0x00404EE0);
                *reinterpret_cast<uint32_t*>(localInfo + 0x4C8) = Core::StaticRef<uint32_t>(0x011DDE74);
            }
        }
        result = i + 1;
    }
    return result;
}

// 51. 0x008BE6D0 — CHeli::VehiclePoolFree
int __fastcall CHeli::VehiclePoolFree(void* pPool, void* /*edx*/, void* pItem)
{
    auto* pool = reinterpret_cast<VehiclePoolHeader*>(pPool);
    const int idx = Core::Hook::CallMethod<int>(0x008BD5E0, pPool, pItem);
    pool->flags[idx] |= static_cast<int8_t>(0x80u);
    --pool->usedCount;
    if (idx < pool->firstFree) pool->firstFree = idx;
    return idx;
}

// 52. 0x008BE700 — CHeli::ScalarDeletingDestructor
CHeli* CHeli::ScalarDeletingDestructor(uint8_t flags)
{
    Dtor();
    if ((flags & 1u) != 0u) Core::Hook::CallMethod<void>(0x008BE6D0, Core::StaticRef<void*>(0x01619240), this);
    return this;
}

namespace CHeliAux
{
    float* __fastcall InitConeArea(float* pSelf, void* /*edx*/, float cosAngle, const float* pVecA, const float* pVecB)
    {
        pSelf[0] = pVecA[0]; pSelf[1] = pVecA[1]; pSelf[2] = pVecA[2];
        const float cosSq = cosAngle * cosAngle, sinSq = 1.0f - cosSq;
        pSelf[4] = pVecB[0]; pSelf[5] = pVecB[1]; pSelf[6] = pVecB[2];
        pSelf[8] = cosSq; pSelf[10] = sinSq;
        pSelf[9] = (sinSq != 0.0f) ? (1.0f / std::sqrt(sinSq)) : 0.0f;
        return pSelf;
    }

    float* __stdcall CopyVec3WithW(float* pDst, const float* pSrc, float w)
    {
        pDst[0] = pSrc[0]; pDst[1] = pSrc[1]; pDst[2] = pSrc[2]; pDst[3] = w;
        return pDst;
    }

    int __cdecl UseLightsInAreaDC_GetSize() { return 16; }
    int __cdecl UseLightsInAreaDC_GetType() { return 75; }

    float* __fastcall UseLightsInAreaDC_Ctor(float* pSelf, void* /*edx*/, const float* pArea, int a3, int a4, char a5)
    {
        return Core::Hook::CallMethod<float*>(0x008BE7E0, pSelf, pArea, a3, a4, static_cast<int>(a5));
    }

    void InjectHooks()
    {
        Core::Hook::Install(0x008BE730, &InitConeArea);
        Core::Hook::Install(0x008BE7A0, &CopyVec3WithW_LtcgThunk);
        Core::Hook::Install(0x008BE7C0, &UseLightsInAreaDC_GetSize);
        Core::Hook::Install(0x008BE7D0, &UseLightsInAreaDC_GetType);
    }
} // namespace CHeliAux

void CHeli::InjectHooks()
{
    Core::Log::Info("[CHeli] Installing CHeli & TU-adjacent hooks...");

    if (!PatchHeliVTableEntry(0x008B86C0, MethodToVoidPtr(&CHeli::GetFragInst)))
        Core::Hook::Install(0x008B86C0, &CHeli::GetFragInst);

    PatchHeliVTableEntry(0x008B8710, MethodToVoidPtr(&CHeli::GetGroundZOffset));
    PatchHeliVTableEntry(0x008B8720, MethodToVoidPtr(&CHeli::GetDummyCollider));
    PatchHeliVTableEntry(0x008B8740, MethodToVoidPtr(&CHeli::ReturnFalse1Arg));

    Core::Hook::Install(0x008B8460, &CHeli::Ctor);
    Core::Hook::Install(0x008B86D0, &CHeli::CanBeConvertedToDummy);
    Core::Hook::Install(0x008B86F0, &CHeli::CanUseHeliPhysics);
    Core::Hook::Install(0x008B8750, &CHeli::SetupDoors);
    Core::Hook::Install(0x008B8890, &CHeli::IsHeliActive);
    Core::Hook::Install(0x008B8900, &CHeli::BreakMainRotor);
    Core::Hook::Install(0x008B8970, &CHeli::BreakTailRotor);
    Core::Hook::Install(0x008B89D0, &CHeli::BreakTailBoom);
    Core::Hook::Install(0x008B8A40, &CHeli::IsTailBoomBroken);
    Core::Hook::Install(0x008B8A70, &CHeli::IsMainRotorBroken);
    Core::Hook::Install(0x008B8AA0, &CHeli::IsTailRotorBroken);
    Core::Hook::Install(0x008B8AD0, &CHeli::SetSearchlightTarget);
    Core::Hook::Install(0x008B8B00, &CHeli::InitRotorDamageQueue);
    Core::Hook::Install(0x008B8B30, &CHeli::ClearRotorDamageQueue);
    Core::Hook::Install(0x008B8B80, &CHeli::CheckMissionTargetAndReturnFalse);
    Core::Hook::Install(0x008B8BA0, &CHeli::SetPoliceHelisEnabled);
    Core::Hook::Install(0x008B8BB0, &CHeli::ProcessRotorSpeed);
    Core::Hook::Install(0x008B8D50, &CHeli::IsPrimaryWeaponFiring);
    Core::Hook::Install(0x008B8DD0, &CHeli::IsSecondaryWeaponFiring);
    Core::Hook::Install(0x008B8E70, &CHeli::CalcMinFlightHeight);
    Core::Hook::Install(0x008B8FC0, &CHeli::GetOrbitDirection);
    Core::Hook::Install(0x008B8FE0, &CHeli::GetEntityPosition);
    Core::Hook::Install(0x008B9020, &CHeli::Dtor);
    Core::Hook::Install(0x008B90F0, &CHeli::InitPhysics);
    Core::Hook::Install(0x008B9290, &CHeli::ProcessControl);
    Core::Hook::Install(0x008B9610, &CHeli::UpdateSearchlight);
    Core::Hook::Install(0x008B9C10, &CHeli::ProcessVehicleControl);
    Core::Hook::Install(0x008B9DF0, &CHeli::ProcessHeliPhysics);
    Core::Hook::Install(0x008BA6E0, &CHeli::RenderWhiteNavLight);
    Core::Hook::Install(0x008BA9C0, &CHeli::RenderSideNavLight);
    Core::Hook::Install(0x008BAD50, &CHeli::ProcessLights);
    Core::Hook::Install(0x008BB2F0, &CHeli::CleanupPhysicsAndAudio);
    Core::Hook::Install(0x008BB3B0, &CHeli::UpdateWheelBoneOffsets);
    Core::Hook::Install(0x008BB440, &CHeli::RemoveAllPoliceHelis);
    Core::Hook::Install(0x008BB4B0, &CHeli::SpawnPoliceHeli);
    Core::Hook::Install(0x008BB8B0, &CHeli::BlowUpCar);
    Core::Hook::Install(0x008BBD10, &CHeli::ProcessRotorCollisionDamage);
    Core::Hook::Install(0x008BCAF0, &CHeli::QueueRotorCollision);
    Core::Hook::Install(0x008BCD40, &CHeli::ProcessQueuedRotorCollisions);
    Core::Hook::Install(0x008BCF60, &CHeli::ProcessWeapons);
    Core::Hook::Install(0x008BD5F0, &CHeli::CreateNetObject);
    Core::Hook::Install(0x008BD640, &CHeli::ProcessDriverInputs);
    Core::Hook::Install(0x008BDEE0, &CHeli::ProcessCollisions);
    Core::Hook::Install(0x008BE090, &CHeli::PreRender);
    Core::Hook::Install(0x008BE200, &CHeli::UpdatePoliceHelis);
    Core::Hook::Install(0x008BE6D0, &CHeli::VehiclePoolFree);
    Core::Hook::Install(0x008BE700, &CHeli::ScalarDeletingDestructor);

    CHeliAux::InjectHooks();

    Core::Log::Info("[CHeli] Hooks installed (51/52 CHeli + 4/5 CHeliAux active; 2 safely on original).");
}
