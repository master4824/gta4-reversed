#include "StdInc.h"
#include "Game/Automobile.h"
#include "Game/ModelInfo.h"
#include "Core/Hook.h"
#include "Core/LtcgThunk.h"
#include "Core/Log.h"
#include <cmath>

namespace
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

    inline void* GlobalAddr(uintptr_t addr)
    {
        return reinterpret_cast<void*>(Core::Rebase(addr));
    }

    inline const float* CallGetVelocity(CAutomobile* pAuto, float* outVec16)
    {
        auto** vtbl = *reinterpret_cast<void***>(pAuto);
        return reinterpret_cast<const float*(__thiscall*)(CAutomobile*, float*)>(vtbl[0xEC / 4])(pAuto, outVec16);
    }

    inline bool CallIsDummy(void* pEntity)
    {
        auto** vtbl = *reinterpret_cast<void***>(pEntity);
        return reinterpret_cast<bool(__thiscall*)(void*)>(vtbl[0x128 / 4])(pEntity);
    }

    inline void InitPhIntersectionArray(uint8* base, int32 count)
    {
        const float bx = Core::StaticRef<float>(0x18A8C50);
        const float by = Core::StaticRef<float>(0x18A8C54);
        const float bz = Core::StaticRef<float>(0x18A8C58);

        for (int32 i = 0; i < count; ++i)
        {
            uint8* p = base + i * 0x60;
            FieldAt<uint32>(p, 0x00) = 0;
            FieldAt<float>(p, 0x10) = bx;
            FieldAt<float>(p, 0x14) = by;
            FieldAt<float>(p, 0x18) = bz;
            FieldAt<float>(p, 0x20) = bx;
            FieldAt<float>(p, 0x24) = by;
            FieldAt<float>(p, 0x28) = bz;
            FieldAt<float>(p, 0x30) = bx;
            FieldAt<float>(p, 0x34) = by;
            FieldAt<float>(p, 0x38) = bz;
            FieldAt<float>(p, 0x40) = 0.0f;
            FieldAt<float>(p, 0x44) = 0.0f;
            FieldAt<uint32>(p, 0x48) = 0;
            FieldAt<uint16>(p, 0x4C) = 0xFFFFu;
            FieldAt<uint16>(p, 0x4E) = 0;
            FieldAt<uint8>(p, 0x50) = 0;
            FieldAt<uint16>(p, 0x52) = 0;
        }
    }

    // 0xD123AC (__libm_sse2_atan2): custom register ABI taking (xmm0: double y, xmm1: double x) -> xmm0: double
    __declspec(noinline) float Call_D123AC_Xmm2(double y, double x)
    {
        const uintptr_t fn = Core::Rebase(0xD123AC);
        double res = 0.0;
        __asm
        {
            movsd xmm0, y
            movsd xmm1, x
            call fn
            movsd res, xmm0
        }
        return static_cast<float>(res);
    }
}

namespace {
    DEFINE_BISECT_GATE(BFDBA0)
    DEFINE_BISECT_GATE(BFE2E0)
    DEFINE_BISECT_GATE(BFE2F0)
    DEFINE_BISECT_GATE(BFE300)
    DEFINE_BISECT_GATE(BFD930)
    DEFINE_BISECT_GATE(BFD8F0)
    DEFINE_BISECT_GATE(BFE050)
    DEFINE_BISECT_GATE(C00B50)
    DEFINE_BISECT_GATE(BFDBC0)
    DEFINE_BISECT_GATE(BFF9A0)
    DEFINE_BISECT_GATE(BFE330)
    DEFINE_BISECT_GATE(C012B0)
    DEFINE_BISECT_GATE(BFCF50)
    DEFINE_BISECT_GATE(C03630)
    DEFINE_BISECT_GATE(C03560)
    DEFINE_BISECT_GATE(C00450)
    DEFINE_BISECT_GATE(C00580)
    DEFINE_BISECT_GATE(BFEB00)
    DEFINE_BISECT_GATE(BFEA30)
    DEFINE_BISECT_GATE(BFF890)
    DEFINE_BISECT_GATE(BFED30)
    DEFINE_BISECT_GATE(C03240)
    DEFINE_BISECT_GATE(BFC020)
    DEFINE_BISECT_GATE(BFCDB0)
    DEFINE_BISECT_GATE(BFD000)
    DEFINE_BISECT_GATE(BFD450)
    DEFINE_BISECT_GATE(BFD970)
    DEFINE_BISECT_GATE(BFDC40)
    DEFINE_BISECT_GATE(BFDEB0)
    DEFINE_BISECT_GATE(BFE0A0)
    DEFINE_BISECT_GATE(BFE480)
    DEFINE_BISECT_GATE(BFE870)
    DEFINE_BISECT_GATE(BFEBB0)
    DEFINE_BISECT_GATE(BFEE70)
    DEFINE_BISECT_GATE(BFF470)
    DEFINE_BISECT_GATE(BFF9D0)
    DEFINE_BISECT_GATE(BFFE10)
    DEFINE_BISECT_GATE(C00680)
    DEFINE_BISECT_GATE(C00BA0)
    DEFINE_BISECT_GATE(C00D00)
    DEFINE_BISECT_GATE(C012E0)
    DEFINE_BISECT_GATE(C01FE0)
    DEFINE_BISECT_GATE(8B8720)
    DEFINE_BISECT_GATE(8B4D70)
    DEFINE_BISECT_GATE(8B8710)
    DEFINE_BISECT_GATE(AAAF20)
}

void CAutomobile::InjectHooks()
{
    // Slice 1
    INSTALL_LTCG_HOOK(0xBFDBA0, BFDBA0, &CAutomobile::SetTaxiLight, "CAutomobile::SetTaxiLight");
    INSTALL_LTCG_HOOK(0xBFE2E0, BFE2E0, &CAutomobile::SaveStateSnapshot, "CAutomobile::SaveStateSnapshot");
    INSTALL_LTCG_HOOK(0xBFE2F0, BFE2F0, &CAutomobile::LoadStateSnapshot, "CAutomobile::LoadStateSnapshot");
    INSTALL_LTCG_HOOK(0xBFE300, BFE300, &CAutomobile::IsSubmergingInWater, "CAutomobile::IsSubmergingInWater");
    INSTALL_LTCG_HOOK(0xBFD930, BFD930, &CAutomobile::GetSeatLayoutType, "CAutomobile::GetSeatLayoutType");
    INSTALL_LTCG_HOOK(0xBFD8F0, BFD8F0, &CAutomobile::UpdatePhysicsInsts, "CAutomobile::UpdatePhysicsInsts");
    INSTALL_LTCG_HOOK(0xBFE050, BFE050, &CAutomobile::ResetWheels, "CAutomobile::ResetWheels");
    INSTALL_LTCG_HOOK(0xC00B50, C00B50, &CAutomobile::CreateNetworkObject, "CAutomobile::CreateNetworkObject");
    INSTALL_LTCG_HOOK(0xBFDBC0, BFDBC0, &CAutomobile::TriggerHorn, "CAutomobile::TriggerHorn");
    INSTALL_LTCG_HOOK(0xBFF9A0, BFF9A0, &CAutomobile::TryConvertFromDummy, "CAutomobile::TryConvertFromDummy");

    // Slice 2
    INSTALL_LTCG_HOOK(0xBFE330, BFE330, &CAutomobile::Ctor, "CAutomobile::Ctor");
    INSTALL_LTCG_HOOK(0xC012B0, C012B0, &CAutomobile::ScalarDeletingDtor, "CAutomobile::ScalarDeletingDtor");
    INSTALL_LTCG_HOOK(0xBFCF50, BFCF50, &CAutomobile::SetModelIndex, "CAutomobile::SetModelIndex");
    INSTALL_LTCG_HOOK(0xC03630, C03630, &CAutomobile::ProcessLightsWrapper, "CAutomobile::ProcessLightsWrapper");
    INSTALL_LTCG_HOOK(0xC03560, C03560, &CAutomobile::IsMovingAndEligibleForCleanup, "CAutomobile::IsMovingAndEligibleForCleanup");
    INSTALL_LTCG_HOOK(0xC00450, C00450, &CAutomobile::UpdateWheelBoneOffsets, "CAutomobile::UpdateWheelBoneOffsets");
    INSTALL_LTCG_HOOK(0xC00580, C00580, &CAutomobile::ProcessPlayerProximityAlarm, "CAutomobile::ProcessPlayerProximityAlarm");
    INSTALL_LTCG_HOOK(0xBFEB00, BFEB00, &CAutomobile::DetachFromDummyInst, "CAutomobile::DetachFromDummyInst");
    INSTALL_LTCG_HOOK(0xBFEA30, BFEA30, &CAutomobile::SyncDummyPhysicsInst, "CAutomobile::SyncDummyPhysicsInst");
    INSTALL_LTCG_HOOK(0xBFF890, BFF890, &CAutomobile::CanConvertToReal, "CAutomobile::CanConvertToReal");
    INSTALL_LTCG_HOOK(0xBFED30, BFED30, &CAutomobile::FinalizeConvertFromDummy, "CAutomobile::FinalizeConvertFromDummy");
    INSTALL_LTCG_HOOK(0xC03240, C03240, &CAutomobile::TryConvertToReal, "CAutomobile::TryConvertToReal");

    // Slice 3 (Remaining 20 functions)
    INSTALL_LTCG_HOOK(0xBFC020, BFC020, &CAutomobile::UpdateCarAI, "CAutomobile::UpdateCarAI");
    INSTALL_LTCG_HOOK(0xBFCDB0, BFCDB0, &CAutomobile::Dtor, "CAutomobile::Dtor");
    INSTALL_LTCG_HOOK(0xBFD000, BFD000, &CAutomobile::InitWheels, "CAutomobile::InitWheels");
    INSTALL_LTCG_HOOK(0xBFD450, BFD450, &CAutomobile::ProcessAirControlAndRollover, "CAutomobile::ProcessAirControlAndRollover");
    INSTALL_LTCG_HOOK(0xBFD970, BFD970, &CAutomobile::BlowUpCarCutSceneNoExtras, "CAutomobile::BlowUpCarCutSceneNoExtras");
    INSTALL_LTCG_HOOK(0xBFDC40, BFDC40, &CAutomobile::ProcessBlockedCarDialogue, "CAutomobile::ProcessBlockedCarDialogue");
    INSTALL_LTCG_HOOK(0xBFDEB0, BFDEB0, &CAutomobile::ProcessAutoCloseDoors, "CAutomobile::ProcessAutoCloseDoors");
    INSTALL_LTCG_HOOK(0xBFE0A0, BFE0A0, &CAutomobile::InitDoors, "CAutomobile::InitDoors");
    INSTALL_LTCG_HOOK(0xBFE480, BFE480, &CAutomobile::UpdateWheelBounds, "CAutomobile::UpdateWheelBounds");
    INSTALL_LTCG_HOOK(0xBFE870, BFE870, &CAutomobile::ProcessControl, "CAutomobile::ProcessControl");
    INSTALL_LTCG_HOOK(0xBFEBB0, BFEBB0, &CAutomobile::ConvertToDummy, "CAutomobile::ConvertToDummy");
    INSTALL_LTCG_HOOK(0xBFEE70, BFEE70, &CAutomobile::ProcessSpecialSystems, "CAutomobile::ProcessSpecialSystems");
    INSTALL_LTCG_HOOK(0xBFF470, BFF470, &CAutomobile::PreRender, "CAutomobile::PreRender");
    INSTALL_LTCG_HOOK(0xBFF9D0, BFF9D0, &CAutomobile::ProcessPlayerControlInputs, "CAutomobile::ProcessPlayerControlInputs");
    INSTALL_LTCG_HOOK(0xBFFE10, BFFE10, &CAutomobile::BlowUpCar, "CAutomobile::BlowUpCar");
    INSTALL_LTCG_HOOK(0xC00680, C00680, &CAutomobile::ProcessWheelProbes, "CAutomobile::ProcessWheelProbes");
    INSTALL_LTCG_HOOK(0xC00BA0, C00BA0, &CAutomobile::InitPhysics, "CAutomobile::InitPhysics");
    INSTALL_LTCG_HOOK(0xC00D00, C00D00, &CAutomobile::ProcessVehicleControl, "CAutomobile::ProcessVehicleControl");
    INSTALL_LTCG_HOOK(0xC012E0, C012E0, &CAutomobile::ProcessPhysics, "CAutomobile::ProcessPhysics");
    INSTALL_LTCG_HOOK(0xC01FE0, C01FE0, &CAutomobile::PlaceOnRoadProperly, "CAutomobile::PlaceOnRoadProperly");

    // Extra vtable (0xDB3C3C) slots
    INSTALL_LTCG_HOOK(0x8B8720, 8B8720, &CAutomobile::GetDummyCollider, "CAutomobile::GetDummyCollider");
    INSTALL_LTCG_HOOK(0x8B4D70, 8B4D70, &CAutomobile::GetNetworkObjectType, "CAutomobile::GetNetworkObjectType");
    INSTALL_LTCG_HOOK(0x8B8710, 8B8710, &CAutomobile::GetGroundZOffset, "CAutomobile::GetGroundZOffset");
    INSTALL_LTCG_HOOK(0xAAAF20, AAAF20, &CAutomobile::VtblStub_AAAF20, "CAutomobile::VtblStub_AAAF20");

    Core::Log::Info("CAutomobile hooks installed (46 functions)");
}

// 0xBFDBA0
void __thiscall CAutomobile::SetTaxiLight(bool bEnable)
{
    if (bEnable)
        m_nAutoFlags14C4 |= 1u;
    else
        m_nAutoFlags14C4 &= ~1u;
}

// 0xBFE2E0
bool __thiscall CAutomobile::SaveStateSnapshot()
{
    CVehicle::SaveStateSnapshot();
    return true;
}

// 0xBFE2F0
bool __thiscall CAutomobile::LoadStateSnapshot()
{
    CVehicle::LoadStateSnapshot();
    return true;
}

// 0xBFE300
bool __thiscall CAutomobile::IsSubmergingInWater()
{
    if ((m_nPhysFlags118 & 1u) == 0)
        return false;

    return m_fWaterSubmergeDepth > 0.0f && m_fWaterSubmergeDepth < 5.0f;
}

// 0xBFD930
int32 __thiscall CAutomobile::GetSeatLayoutType()
{
    const uint8* pModelInfo = reinterpret_cast<const uint8*>(CModelInfo::ms_modelInfoPtrs[m_nModelIndex]);
    const uint32 val = *reinterpret_cast<const uint32*>(pModelInfo + 0xC4);
    if (val == 0x55) // 'U'
        return 0;
    if (val == 0x54) // 'T'
        return 2;
    return (val == 0x56) ? 3 : 1; // 'V' -> 3, else 1
}

// 0xBFD8F0
void __thiscall CAutomobile::UpdatePhysicsInsts(void* pArg)
{
    using UpdateFn = void(__thiscall*)(void*, void*);

    if (m_pFragInstE14)
    {
        auto** vtbl = *reinterpret_cast<void***>(m_pFragInstE14);
        reinterpret_cast<UpdateFn>(vtbl[2])(m_pFragInstE14, pArg);
    }

    if (m_pDummyPhInst)
    {
        auto** vtbl = *reinterpret_cast<void***>(m_pDummyPhInst);
        reinterpret_cast<UpdateFn>(vtbl[2])(m_pDummyPhInst, pArg);
    }
}

// 0xBFE050
void __thiscall CAutomobile::ResetWheels()
{
    const int32 count = static_cast<int32>(m_nVehUnkFD4);
    for (int32 i = 0; i < count; ++i)
    {
        uint8* pWheel = (i < count)
            ? (reinterpret_cast<uint8*>(m_nVehUnkFD0) + i * 0x170)
            : nullptr;
        Core::Hook::CallMethod<void>(0xB42C90, pWheel, 0);
    }
}

// 0xC00B50
void* __thiscall CAutomobile::CreateNetworkObject(int32 a2, int32 a3, int32 a4, int32 a5, int32 a6)
{
    void* pMgr = Core::StaticRef<void*>(0x18A83A8);
    void* pObj = Core::Hook::CallMethod<void*>(0x47E4A0, pMgr);
    void* pNetObj = pObj
        ? Core::Hook::CallMethod<void*>(0x4FC620, pObj, this, 3, a2, a3, a4, a5)
        : nullptr;

    m_nUnk6C = reinterpret_cast<uint32>(pNetObj);
    Core::Hook::CallMethod<void>(0x49F330, pNetObj, a6);
    return reinterpret_cast<void*>(m_nUnk6C);
}

// 0xBFDBC0
void __thiscall CAutomobile::TriggerHorn(bool bForce)
{
    const uint16 unkF98 = static_cast<uint16>(m_nVehUnkF98);
    if (unkF98 != 0 && unkF98 != 0xFFFFu)
    {
        if ((m_nFlags2 & 0x7C00u) != 0xC00u)
            return;
    }

    if (m_nVehUnk133C != 0)
        return;

    if (m_nVehUnk1341 > 0 && !bForce)
    {
        --m_nVehUnk1341;
        return;
    }

    const uint8 r = Core::Hook::Call<uint8>(0xD0D21A);
    const uint8 newCd = static_cast<uint8>((r & 0x7Fu) - 0x6Au);
    m_nVehUnk1341 = newCd;
    if ((newCd & 7u) < 4u)
        m_nVehUnk133C = 0x22;
}

// 0xBFF9A0
bool __thiscall CAutomobile::TryConvertFromDummy(bool a2, bool a3, int32 a4)
{
    if (!TrySpawnInWorld(a2, a3, a4))
        return false;

    FinalizeConvertFromDummy();
    return true;
}

// 0xBFE330
CAutomobile* __thiscall CAutomobile::Ctor(int32 createdBy)
{
    Core::Hook::CallMethod<void>(0x9C7C40, this, createdBy);
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0xDB3C3C);

    for (int32 i = 0; i < 6; ++i)
        Core::Hook::CallMethod<void>(0xB43080, &m_aWheels[i * 0x170]);

    for (int32 i = 0; i < 6; ++i)
        Core::Hook::CallMethod<void>(0xA5DC70, &m_aDoors[i * 0x34]);

    const float fOne = Core::StaticRef<float>(0xD50398);
    m_nVehicleType = 0;
    m_nAutoUnk1350 = 0;
    m_fHydraulicPhase = 0.0f;
    m_nAutoFlags14C4 = 0x90;
    m_fAutoUnk1510 = fOne;
    m_fAutoUnk151C = 0.0f;
    m_fAutoUnk1514 = 0.0f;
    m_fAutoUnk1518 = 0.0f;
    m_nVehFlagsF65 &= 0xC3u;
    m_nVehFlagsF70 |= 2u;
    m_fAutoUnk14D4 = fOne;
    m_fAutoUnk14D8 = fOne;
    m_pTurretWeapon = nullptr;
    m_nDoorAutoCloseTimeMs = 0;
    m_nDoorAutoCloseActive = 0;
    m_nVehUnkFD4 = 0;
    m_pDummyPhInst = nullptr;
    m_pDummyCollider = nullptr;
    m_pDummyConstraint = nullptr;
    m_nAutoUnk14F8 = 0;
    m_nVehUnkFDC = 0;
    m_fAutoUnk14C0 = Core::StaticRef<float>(0xDB3B40);
    m_fAutoUnk14DC = 0.0f;
    m_fGroundZOffset = 0.0f;
    m_fAutoUnk14E8 = 0.0f;
    m_fAutoUnk14EC = Core::StaticRef<float>(0xDCE034);
    m_fAutoUnk14F0 = 0.0f;
    m_fWaterSubmergeDepth = 0.0f;
    return this;
}

// 0xC012B0
CAutomobile* __thiscall CAutomobile::ScalarDeletingDtor(uint8 flags)
{
    Core::Hook::CallMethod<void>(0xBFCDB0, this);
    if (flags & 1u)
        Core::Hook::CallMethod<void>(0x8BE6D0, Core::StaticRef<void*>(0x1619240), this);
    return this;
}

// 0xBFCF50
void __thiscall CAutomobile::SetModelIndex(int32 modelIndex)
{
    Core::Hook::CallMethod<void>(0x9D45E0, this, modelIndex);

    const bool isTaxi = Core::Hook::Call<bool>(0x905A80, static_cast<int32>(m_nModelIndex), 0x18);
    if (isTaxi && (static_cast<float>(Core::Hook::Call<int32>(0xD0D21A)) * Core::StaticRef<float>(0xEBE17C)) < Core::StaticRef<float>(0xEBDFB8))
        m_nAutoFlags14C4 |= 1u;
    else
        m_nAutoFlags14C4 &= ~1u;

    if (m_nVehDoorLockState1320 == 1 && (m_nVehFlagsF6F & 0x20u) != 0)
        m_nVehDoorLockState1320 = 5;

    const uint8* pSubObjE18 = *reinterpret_cast<const uint8* const*>(reinterpret_cast<const uint8*>(this) + 0xE18);
    m_fPhysUnk120 = *reinterpret_cast<const float*>(pSubObjE18 + 0x34);

    uint8* pBuoyancy = reinterpret_cast<uint8*>(this) + 0x124;
    Core::Hook::CallMethod<void>(0xC6E8E0, pBuoyancy, m_aBuoyancyPoints, 9, 9, this, 0);
    m_fAutoUnk1500 = *reinterpret_cast<const float*>(pBuoyancy);
}

// 0xC03630
void __thiscall CAutomobile::ProcessLightsWrapper()
{
    Core::Hook::CallMethod<void>(0x9E15B0, this);
    Core::Hook::CallMethod<void>(0x9D0D60, this, m_pMatrix, 0);
}

// 0xC03560
bool __thiscall CAutomobile::IsMovingAndEligibleForCleanup()
{
    if ((m_nFlags & 0x1Cu) != 0)
        return false;
    if ((m_nPhysFlags118 & 1u) != 0)
        return false;
    if (Core::Hook::CallMethod<int32>(0x9C5570, this) > 0)
        return false;

    alignas(16) float vec[4]{};
    auto** vtbl = *reinterpret_cast<void***>(this);
    const float* pVec = reinterpret_cast<const float*(__thiscall*)(CAutomobile*, float*)>(vtbl[0xEC / 4])(this, vec);
    return pVec[0] != 0.0f || pVec[1] != 0.0f || pVec[2] != 0.0f;
}

// 0xC00450
void __thiscall CAutomobile::UpdateWheelBoneOffsets(void* pArg)
{
    const uint8* pModelInfo = reinterpret_cast<const uint8*>(CModelInfo::ms_modelInfoPtrs[m_nModelIndex]);
    if (!pArg)
        return;

    const int32* pBoneIndices = *reinterpret_cast<const int32* const*>(pModelInfo + 0xCC);
    const int32* slots = Core::StaticRef<int32[4]>(0xF3F19C);

    for (int32 i = 0; i < 4; ++i)
    {
        const int32 boneIdx = pBoneIndices[slots[i]];
        if (boneIdx == -1)
            continue;

        uint8* pBoneMat = Core::Hook::CallMethod<uint8*>(0x4D9100, this, boneIdx);
        auto** vtbl = *reinterpret_cast<void***>(this);
        void* pDrawObj = reinterpret_cast<void*(__thiscall*)(CAutomobile*)>(vtbl[0xA0 / 4])(this);
        uint8* pSkelData = pDrawObj
            ? reinterpret_cast<uint8*(__thiscall*)(void*)>((*reinterpret_cast<void***>(pDrawObj))[0xE0 / 4])(pDrawObj)
            : *reinterpret_cast<uint8**>(reinterpret_cast<uint8*>(this) + 0x100);

        const uint8* pSkelBase = *reinterpret_cast<const uint8* const*>(*reinterpret_cast<const uint8* const*>(pSkelData + 4));
        const float* pBasePos = reinterpret_cast<const float*>(pSkelBase + boneIdx * 0xE0 + 0x20);

        alignas(16) float inVec[4] = { pBasePos[0], pBasePos[1], pBasePos[2], 0.0f };
        alignas(16) float outVec[4]{};
        Core::Hook::CallMethod<void>(0x8AF6A0, reinterpret_cast<uint8*>(this) + 0x1130, outVec, pArg, inVec, 1);

        *reinterpret_cast<float*>(pBoneMat + 0x30) = outVec[0] + inVec[0];
        *reinterpret_cast<float*>(pBoneMat + 0x34) = outVec[1] + inVec[1];
        *reinterpret_cast<float*>(pBoneMat + 0x38) = outVec[2] + inVec[2];
        *reinterpret_cast<float*>(pBoneMat + 0x3C) = outVec[3];
    }
}

// 0xC00580
void __thiscall CAutomobile::ProcessPlayerProximityAlarm()
{
    uint8* pPlayerVeh = Core::Hook::Call<uint8*>(0x817F80, 0);
    if (!pPlayerVeh)
        return;
    if (*reinterpret_cast<const int32*>(pPlayerVeh + 0x1350) != 0)
        return;

    const uint16 unkF98 = *reinterpret_cast<const uint16*>(pPlayerVeh + 0xF98);
    if (unkF98 == 0 || unkF98 == 0xFFFFu)
        return;

    if ((*reinterpret_cast<const uint32*>(pPlayerVeh + 0x28) & 0x7C00u) == 0xC00u)
        return;

    const float* pSelfPos = reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(m_pMatrix) + 0x30);
    const float* pVehPos = reinterpret_cast<const float*>(*reinterpret_cast<const uint8* const*>(pPlayerVeh + 0x20) + 0x30);
    const float dx = pVehPos[0] - pSelfPos[0];
    const float dy = pVehPos[1] - pSelfPos[1];
    const float dz = pVehPos[2] - pSelfPos[2];
    if (dx * dx + dy * dy + dz * dz >= Core::StaticRef<float>(0xD5D694))
        return;

    uint8* pPlayerPed = Core::Hook::Call<uint8*>(0x817F40);
    uint8* pSub228 = *reinterpret_cast<uint8**>(pPlayerPed + 0x228);
    if (!pSub228)
        return;

    if (*reinterpret_cast<const float*>(pSub228 + 0x7C) <= 0.0f)
        return;

    Core::Hook::CallMethod<void>(0x9BEF70, Core::Hook::Call<void*>(0x817F40));
}

// 0xBFEB00
void __thiscall CAutomobile::DetachFromDummyInst(bool bUpdateMatrix)
{
    Core::Hook::CallMethod<void>(0xA48770, this, bUpdateMatrix);

    uint8* pPhysInst = reinterpret_cast<uint8*>(m_pPhysicsInst);
    if (!pPhysInst || pPhysInst != reinterpret_cast<uint8*>(m_pDummyPhInst))
        return;

    uint8* pFragInst = reinterpret_cast<uint8*>(m_pFragInstE14);
    Core::Hook::CallMethod<void>(0x5171A0, pFragInst, pPhysInst + 0x10);

    if (bUpdateMatrix)
    {
        auto** vtbl = *reinterpret_cast<void***>(pFragInst);
        reinterpret_cast<void(__thiscall*)(void*, void*)>(vtbl[0x10 / 4])(pFragInst, pFragInst + 0x10);
    }

    uint8* pSub64 = *reinterpret_cast<uint8**>(pFragInst + 0x64);
    if (pSub64 && (pSub64 + 0x100) != nullptr)
    {
        void* pSub17C = *reinterpret_cast<void**>(pSub64 + 0x17C);
        if (pSub17C)
        {
            auto** vtbl = *reinterpret_cast<void***>(pSub17C);
            reinterpret_cast<void(__thiscall*)(void*)>(vtbl[0x28 / 4])(pSub17C);
            if (bUpdateMatrix)
                Core::Hook::CallMethod<void>(0x5D35A0, pSub17C, reinterpret_cast<uint8*>(pSub17C) + 0xD0);
        }
    }

    const uint16 instIdx = *reinterpret_cast<const uint16*>(pFragInst + 8);
    if (instIdx != 0xFFFFu)
        Core::Hook::CallMethod<void>(0x6A3960, Core::StaticRef<void*>(0x1666880), static_cast<uint32>(instIdx), 0);
}

// 0xBFEA30
void __thiscall CAutomobile::SyncDummyPhysicsInst(void* pInst, void* a3)
{
    Core::Hook::CallMethod<void>(0xA48A40, this, pInst, a3);

    if (pInst != m_pDummyPhInst)
        return;

    uint8* pFragInst = reinterpret_cast<uint8*>(m_pFragInstE14);
    auto** vtbl = *reinterpret_cast<void***>(pFragInst);
    reinterpret_cast<void(__thiscall*)(void*, void*)>(vtbl[0x10 / 4])(pFragInst, pFragInst + 0x10);

    const float* pSrc = reinterpret_cast<const float*>(pInst);
    float* pDst = reinterpret_cast<float*>(m_pFragInstE14);
    // Copy 3x4 matrix (rows 0..3, xyz each) at +0x10..+0x48
    for (int32 row = 0; row < 4; ++row)
    {
        const int32 off = 4 + row * 4;
        pDst[off + 0] = pSrc[off + 0];
        pDst[off + 1] = pSrc[off + 1];
        pDst[off + 2] = pSrc[off + 2];
    }

    uint8* pSub64 = *reinterpret_cast<uint8**>(pFragInst + 0x64);
    if (pSub64 && (pSub64 + 0x100) != nullptr)
    {
        void* pSub17C = *reinterpret_cast<void**>(pSub64 + 0x17C);
        if (pSub17C)
        {
            auto** subVtbl = *reinterpret_cast<void***>(pSub17C);
            reinterpret_cast<void(__thiscall*)(void*)>(subVtbl[0x28 / 4])(pSub17C);
        }
    }

    const uint16 instIdx = *reinterpret_cast<const uint16*>(pFragInst + 8);
    Core::Hook::CallMethod<void>(0x6A3960, Core::StaticRef<void*>(0x1666880), static_cast<uint32>(instIdx), 0);
}

// 0xBFF890
bool __thiscall CAutomobile::CanConvertToReal(void* a2)
{
    const uint8 unkEBE = *(reinterpret_cast<const uint8*>(this) + 0xEBE);
    const bool bFlag = Core::Hook::Call<bool>(0xA337D0, static_cast<uint32>(unkEBE));
    if (Core::Hook::CallMethod<bool>(0x9C61A0, this) || !bFlag)
        Core::Hook::Call<void>(0xA279A0, this);

    alignas(16) float outPos[4]{};
    float outRadius = 0.0f;
    float outUnk = 0.0f;
    if (!Core::Hook::Call<bool>(0xCC4130, this, outPos, &outRadius, &outUnk, 1))
        return false;

    if (Core::StaticRef<uint8>(0x11DC82C) != 0 || Core::StaticRef<uint8>(0xF1D989) != 0)
    {
        const float* pPos = reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(m_pMatrix) + 0x30);
        const float dz = pPos[2] - outPos[2];
        const float dx = pPos[0] - outPos[0];
        const float scaleZ = (dz > 0.0f)
            ? Core::StaticRef<float>(0xF1D97C)
            : Core::StaticRef<float>(0xF1D980);
        const float scaledDz = scaleZ * dz;
        const float maxR = Core::StaticRef<float>(0xF1D978) * outRadius;
        if (scaledDz * scaledDz + dz * dz + dx * dx > maxR * maxR)
            return false;
    }

    if (!Core::Hook::CallMethod<bool>(0x9C5370, this, a2))
        return false;

    Core::Hook::CallMethod<void>(0xBFEBB0, this);
    return true;
}

// 0xBFED30
void __thiscall CAutomobile::FinalizeConvertFromDummy()
{
    if (!m_pDummyPhInst)
    {
        uint8* pFragInst = reinterpret_cast<uint8*>(m_pFragInstE14);
        uint8* pSub4 = *reinterpret_cast<uint8**>(pFragInst + 4);
        *reinterpret_cast<uint32*>(pSub4 + 0x14) = 0x3FE;
        return;
    }

    alignas(16) float vel[4]{};
    alignas(16) float angVel[4]{};
    auto** vtbl = *reinterpret_cast<void***>(this);
    reinterpret_cast<float*(__thiscall*)(CAutomobile*, float*)>(vtbl[0xEC / 4])(this, vel);
    Core::Hook::CallMethod<void>(0xA478E0, this, angVel);

    void* pPhysInst = m_pPhysicsInst;
    if (pPhysInst == m_pFragInstE14 || pPhysInst != m_pDummyPhInst)
        return;

    if (m_pDummyConstraint)
    {
        uint8* pSim = Core::StaticRef<uint8*>(0x1666884);
        Core::Hook::CallMethod<void>(0x6B66F0, *reinterpret_cast<void**>(pSim + 8), m_pDummyConstraint);
        m_pDummyConstraint = nullptr;
    }

    if (m_pDummyPhInst)
    {
        uint8* pDummy = reinterpret_cast<uint8*>(m_pDummyPhInst);
        if (*reinterpret_cast<const uint16*>(pDummy + 8) != 0xFFFFu)
        {
            if ((*reinterpret_cast<const uint16*>(pDummy + 0x0A) & 0x2000u) != 0)
                Core::Hook::CallMethod<void>(0xA47600, this, pDummy);

            const uint16 idx = *reinterpret_cast<const uint16*>(pDummy + 8);
            Core::Hook::CallMethod<void>(0x69A470, Core::StaticRef<void*>(0x1666884), static_cast<uint32>(idx), 0);
        }
    }

    Core::Hook::CallMethod<void>(0x686AD0, m_pDummyPhInst, 0x100, 1);

    const float speedSq = vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2];
    m_pPhysicsInst = m_pFragInstE14;
    if (speedSq < Core::StaticRef<float>(0xEBE080))
        vel[2] -= Core::StaticRef<float>(0xDCB2A8);

    Core::Hook::CallMethod<void>(0xA47750, this, vel);
    Core::Hook::CallMethod<void>(0xA47840, this, angVel);
}

// 0xC03240
bool __thiscall CAutomobile::TryConvertToReal(void* a2, float a3, float a4)
{
    alignas(16) float mat[16]{};
    const float* src = reinterpret_cast<const float*>(m_pMatrix);
    for (int32 row = 0; row < 4; ++row)
    {
        const int32 off = row * 4;
        mat[off + 0] = src[off + 0];
        mat[off + 1] = src[off + 1];
        mat[off + 2] = src[off + 2];
    }

    const bool ok = Core::Hook::Call<bool>(0xC01FE0, this, mat, static_cast<int32>(m_nModelIndex), m_pPhysicsInst, 0, 0, 0, a3, a4, a2);
    if (ok)
    {
        auto** vtbl = *reinterpret_cast<void***>(this);
        reinterpret_cast<void(__thiscall*)(CAutomobile*, float*, int32, int32)>(vtbl[1])(this, mat, 0, 0);
        Core::Hook::CallMethod<void>(0x9E1F70, this);
    }
    return ok;
}


// 0xBFC020
void __cdecl CAutomobile::UpdateCarAI(CAutomobile* pAuto)
{
    pAuto->m_nVehFlagsF6F &= 0xEFu;

    float fSteer = 0.0f;
    float fGas = 0.0f;
    float fBrake = 0.0f;
    uint8 bHandBrake = 0;

    Core::StaticRef<CAutomobile*>(0x16D6968) = pAuto;
    Core::Hook::CallMethod<void>(0x90A9B0, pAuto);

    pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
    {
        alignas(16) float vel[4]{};
        const float* pVel = CallGetVelocity(pAuto, vel);
        pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);

        const float velXYsq = pVel[0] * pVel[0] + pVel[1] * pVel[1];
        if (velXYsq >= Core::StaticRef<float>(0xDCB7C0))
        {
            FieldAt<uint32>(pAuto, 0xF34) = 0;
        }
        else
        {
            const float deltaMs = Core::StaticRef<float>(0x11DDE7C) * Core::StaticRef<float>(0xDAF864);
            FieldAt<uint32>(pAuto, 0xF34) += static_cast<uint32>(static_cast<int64>(deltaMs));
        }
    }

    if (void* pDriver = FieldAt<void*>(pAuto, 0xFA0))
    {
        const bool bFlag210 = FieldAt<uint8>(pDriver, 0x210) != 0;
        const int32 stateA84 = FieldAt<int32>(pDriver, 0xA84);
        if ((bFlag210 && (stateA84 == 1 || stateA84 == 2)) || FieldAt<void*>(pDriver, 0x224) == nullptr)
        {
            Core::Hook::Call<void>(0xBF1720, pAuto);
            return;
        }
    }

    uint8* pAI = Core::Hook::Call<uint8*>(0xA26FC0, pAuto);
    pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);

    auto applyStoppedFallback = [&]()
    {
        FieldAt<uint8>(pAuto, 0xF64) &= 0x7Fu;
        FieldAt<float>(pAuto, 0x10D8) = 0.0f;
        FieldAt<float>(pAuto, 0x10C8) = 0.0f;
        FieldAt<float>(pAuto, 0x10CC) = Core::StaticRef<float>(0xD5AFD8);
        FieldAt<uint32>(pAuto, 0xE8C) = 0;
        FieldAt<uint32>(pAuto, 0xE88) = Core::StaticRef<uint32>(0x11DDE74);
        FieldAt<uint32>(pAuto, 0xF30) = 0;
    };

    if (!pAI)
    {
        applyStoppedFallback();
        return;
    }

    if ((pAI[0x2B] & 0x80u) != 0)
        FieldAt<uint8>(pAuto, 0xF6C) |= 8u;

    if ((FieldAt<uint8>(pAuto, 0xF64) & 8u) == 0)
    {
        applyStoppedFallback();
        return;
    }

    const int8 idxF60 = FieldAt<int8>(pAuto, 0xF60);
    if (idxF60 >= 0 && Core::StaticRef<uint8[256]>(0x15E3380)[idxF60] == 0)
    {
        FieldAt<uint32>(pAuto, 0xE8C) = 0;
        return;
    }

    void** ppBlocking = reinterpret_cast<void**>(reinterpret_cast<uint8*>(pAuto) + 0xF5C);
    if (*ppBlocking != nullptr)
    {
        Core::Hook::CallMethod<void>(0x9E6580, *ppBlocking, ppBlocking);
        pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
    }
    FieldAt<void*>(pAuto, 0xF5C) = nullptr;

    if ((FieldAt<uint8>(pAuto, 0xF48) & 0x80u) != 0)
    {
        fGas = 0.0f;
        fSteer = 0.0f;
        fBrake = Core::StaticRef<float>(0xDCB2A8);
        bHandBrake = 0;

        const float radius = Core::StaticRef<float>(0xD644BC);
        const float* pMat = reinterpret_cast<const float*>(pAuto->m_pMatrix);
        const float posX = pMat[0x30 / 4];
        const float posY = pMat[0x34 / 4];
        if (Core::Hook::CallMethod<bool>(0xA01E10, GlobalAddr(0x1640360), posX - radius, posX + radius, posY - radius, posY + radius))
        {
            pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
            FieldAt<uint8>(pAuto, 0xF48) &= 0x7Fu;
            Core::Hook::Call<void>(0xA28570, pAuto, reinterpret_cast<uint8*>(pAuto) + 0xE98);
        }
        pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
    }
    else
    {
        if ((FieldAt<uint8>(pAuto, 0xF49) & 1u) != 0)
        {
            const uint8 valEBE = FieldAt<uint8>(pAuto, 0xEBE);
            if (valEBE != 5 && valEBE != 0)
            {
                pAI[0x2A] = 0x16;
                FieldAt<uint32>(pAI, 0x10) = Core::StaticRef<uint32>(0x11DDE74) + 0x7D0u;

                const uint32 oldE30 = FieldAt<uint32>(pAuto, 0xE30);
                FieldAt<uint8>(pAuto, 0xF49) &= 0xFEu;
                const uint32 oldE34 = FieldAt<uint32>(pAuto, 0xE34);

                Core::Hook::CallMethod<void>(0xA33360, reinterpret_cast<uint8*>(pAuto) + 0xE24);
                pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
                Core::Hook::CallMethod<void>(0xA33390, reinterpret_cast<uint8*>(pAuto) + 0xE24);
                pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);

                FieldAt<uint32>(pAuto, 0xE34) = oldE30;
                FieldAt<uint32>(pAuto, 0xE30) = oldE34;

                const uint32 areaA = oldE34 & 0xFFFFu;
                const uint32 areaB = oldE30 & 0xFFFFu;
                auto** pAreas = &Core::StaticRef<void*>(0x1640B64);
                if (areaA != 0xFFFFu && areaB != 0xFFFFu && pAreas[areaA] != nullptr && pAreas[areaB] != nullptr)
                {
                    const uint16 link = Core::Hook::CallMethod<uint16>(0xA011A0, GlobalAddr(0x1640360), oldE34, oldE30);
                    pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
                    FieldAt<uint16>(pAuto, 0xE62) = link;
                }
                else
                {
                    Core::Hook::CallMethod<void>(0xA33360, reinterpret_cast<uint8*>(pAuto) + 0xE24);
                    pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
                }
            }
        }

        const int8 mode = static_cast<int8>(pAI[0x2A]);
        switch (mode)
        {
        case 1:
            fGas = 0.0f;
            fSteer = 0.0f;
            bHandBrake = 0;
            fBrake = Core::StaticRef<float>(0xDCB2A8);
            if (Core::StaticRef<uint32>(0x11DDE74) > FieldAt<uint32>(pAI, 0x10))
            {
                pAI[0x2A] = 0;
                FieldAt<uint32>(pAuto, 0xE88) = Core::StaticRef<uint32>(0x11DDE74);
            }
            break;

        case 24:
            fGas = 0.0f;
            fSteer = 0.0f;
            bHandBrake = 0;
            fBrake = Core::StaticRef<float>(0xD50398);
            if (Core::StaticRef<uint32>(0x11DDE74) > FieldAt<uint32>(pAI, 0x10))
            {
                pAI[0x2A] = 0;
                FieldAt<uint32>(pAuto, 0xE88) = Core::StaticRef<uint32>(0x11DDE74);
            }
            break;

        case 3:
        {
            Core::Hook::Call<void>(0xBFB6A0, pAuto, &fSteer, &fGas, &fBrake, &bHandBrake, pAI);
            fSteer = Core::StaticRef<float>(0xEBDED0) - fSteer;
            pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
            bHandBrake = 0;

            alignas(16) float fwdBuf[4]{};
            const float* pFwd = Core::Hook::CallMethod<const float*>(0x873A10, pAuto, fwdBuf);
            float dir[3];
            if ((FieldAt<uint8>(pAuto, 0xEC3) & 1u) != 0)
            {
                const float z0 = Core::StaticRef<float>(0xEBDED0);
                dir[0] = z0 - pFwd[0];
                dir[1] = z0 - pFwd[1];
                dir[2] = z0 - pFwd[2];
            }
            else
            {
                dir[0] = pFwd[0];
                dir[1] = pFwd[1];
                dir[2] = pFwd[2];
            }

            alignas(16) float velBuf[4]{};
            const float* pVel = CallGetVelocity(pAuto, velBuf);
            pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);

            const float dot = pVel[1] * dir[1] + pVel[2] * dir[2] + dir[0] * pVel[0];
            if (dot > Core::StaticRef<float>(0xDCB2A4))
            {
                fGas = 0.0f;
                fBrake = Core::StaticRef<float>(0xDCC5F4);
            }
            else
            {
                fGas = Core::StaticRef<float>(0xD6D8DC);
                fBrake = 0.0f;
                if ((FieldAt<uint8>(pAuto, 0xEC3) & 1u) != 0)
                    fGas = Core::StaticRef<float>(0xDCC5F4);
            }

            if (Core::StaticRef<uint32>(0x11DDE74) > FieldAt<uint32>(pAI, 0x10))
            {
                pAI[0x2A] = 0;
                FieldAt<uint32>(pAuto, 0xE88) = Core::StaticRef<uint32>(0x11DDE74);
            }
            break;
        }

        case 13:
            fGas = Core::StaticRef<float>(0xD6D8DC);
            fBrake = 0.0f;
            bHandBrake = 0;
            fSteer = Core::Hook::Call<float>(0xBEC0E0, pAuto);
            if (Core::StaticRef<uint32>(0x11DDE74) > FieldAt<uint32>(pAI, 0x10))
            {
                pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
                pAI[0x2A] = 0;
                FieldAt<uint32>(pAuto, 0xE88) = Core::StaticRef<uint32>(0x11DDE74);
            }
            else
            {
                pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
            }
            break;

        case 14:
            fGas = Core::StaticRef<float>(0xD6D8DC);
            fBrake = 0.0f;
            bHandBrake = 0;
            fSteer = -Core::Hook::Call<float>(0xBEC0E0, pAuto);
            if (Core::StaticRef<uint32>(0x11DDE74) > FieldAt<uint32>(pAI, 0x10))
            {
                pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
                pAI[0x2A] = 0;
                FieldAt<uint32>(pAuto, 0xE88) = Core::StaticRef<uint32>(0x11DDE74);
            }
            else
            {
                pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
            }
            break;

        case 4:
            bHandBrake = 1;
            fSteer = Core::Hook::Call<float>(0xBEC0E0, pAuto);
            fGas = 0.0f;
            fBrake = 0.0f;
            if (Core::StaticRef<uint32>(0x11DDE74) > FieldAt<uint32>(pAI, 0x10))
                pAI[0x2A] = 0;
            pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
            break;

        case 5:
            bHandBrake = 1;
            fSteer = -Core::Hook::Call<float>(0xBEC0E0, pAuto);
            fGas = 0.0f;
            fBrake = 0.0f;
            if (Core::StaticRef<uint32>(0x11DDE74) > FieldAt<uint32>(pAI, 0x10))
                pAI[0x2A] = 0;
            pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
            break;

        case 6:
            bHandBrake = 1;
            fSteer = 0.0f;
            fGas = 0.0f;
            fBrake = 0.0f;
            if (Core::StaticRef<uint32>(0x11DDE74) > FieldAt<uint32>(pAI, 0x10))
                pAI[0x2A] = 0;
            break;

        case 25:
        {
            alignas(16) float velBuf[4]{};
            const float* pVel = CallGetVelocity(pAuto, velBuf);
            const float spdXY = std::sqrt(pVel[0] * pVel[0] + pVel[1] * pVel[1]);
            if (spdXY > Core::StaticRef<float>(0xD50960))
            {
                fSteer = 0.0f;
                fGas = 0.0f;
                fBrake = Core::StaticRef<float>(0xD50398);
                bHandBrake = 0;
            }
            else
            {
                pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
                bHandBrake = 1;
                fSteer = Core::Hook::Call<float>(0xBEC0E0, pAuto);
                fGas = 0.0f;
                fBrake = 0.0f;
                if (Core::StaticRef<float>(0xDCE03C) > spdXY)
                    pAI[0x2A] = 0;
            }
            if (Core::StaticRef<uint32>(0x11DDE74) > FieldAt<uint32>(pAI, 0x10))
                pAI[0x2A] = 0;
            pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
            break;
        }

        case 26:
        {
            alignas(16) float velBuf[4]{};
            const float* pVel = CallGetVelocity(pAuto, velBuf);
            const float spdXY = std::sqrt(pVel[0] * pVel[0] + pVel[1] * pVel[1]);
            if (spdXY > Core::StaticRef<float>(0xD50960))
            {
                fSteer = 0.0f;
                fGas = 0.0f;
                fBrake = Core::StaticRef<float>(0xD50398);
                bHandBrake = 0;
            }
            else
            {
                pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
                bHandBrake = 1;
                fSteer = -Core::Hook::Call<float>(0xBEC0E0, pAuto);
                fGas = 0.0f;
                fBrake = 0.0f;
                if (Core::StaticRef<float>(0xDCE03C) > spdXY)
                    pAI[0x2A] = 0;
            }
            if (Core::StaticRef<uint32>(0x11DDE74) > FieldAt<uint32>(pAI, 0x10))
                pAI[0x2A] = 0;
            pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
            break;
        }

        case 27:
        {
            alignas(16) float velBuf[4]{};
            const float* pVel = CallGetVelocity(pAuto, velBuf);
            const float spdXY = std::sqrt(pVel[0] * pVel[0] + pVel[1] * pVel[1]);
            if (spdXY > Core::StaticRef<float>(0xD50960))
            {
                fSteer = 0.0f;
                fGas = 0.0f;
                fBrake = Core::StaticRef<float>(0xD50398);
                bHandBrake = 0;
            }
            else
            {
                fSteer = 0.0f;
                fGas = 0.0f;
                fBrake = 0.0f;
                bHandBrake = 1;
                if (Core::StaticRef<float>(0xDCE03C) > spdXY)
                    pAI[0x2A] = 0;
            }
            if (Core::StaticRef<uint32>(0x11DDE74) > FieldAt<uint32>(pAI, 0x10))
                pAI[0x2A] = 0;
            pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
            break;
        }

        case 7:
            bHandBrake = 0;
            fSteer = Core::Hook::Call<float>(0xBEC0E0, pAuto);
            fGas = Core::StaticRef<float>(0xD50398);
            fBrake = 0.0f;
            if (Core::StaticRef<uint32>(0x11DDE74) > FieldAt<uint32>(pAI, 0x10))
                pAI[0x2A] = 0;
            pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
            break;

        case 8:
            bHandBrake = 0;
            fSteer = -Core::Hook::Call<float>(0xBEC0E0, pAuto);
            fGas = Core::StaticRef<float>(0xD50398);
            fBrake = 0.0f;
            if (Core::StaticRef<uint32>(0x11DDE74) > FieldAt<uint32>(pAI, 0x10))
                pAI[0x2A] = 0;
            pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
            break;

        case 9:
            bHandBrake = 0;
            fSteer = 0.0f;
            fGas = Core::StaticRef<float>(0xDCE03C);
            fBrake = 0.0f;
            if (Core::StaticRef<uint32>(0x11DDE74) > FieldAt<uint32>(pAI, 0x10))
                pAI[0x2A] = 0;
            break;

        case 10:
        case 11:
        case 20:
        case 21:
        {
            bHandBrake = 0;
            float steerVal = Core::StaticRef<float>(0xEBDFC4);
            if (pAI[0x2A] == 0x0B || pAI[0x2A] == 0x15)
                steerVal = Core::StaticRef<float>(0xD50964);
            fSteer = steerVal;
            fGas = 0.0f;
            fBrake = Core::StaticRef<float>(0xDCB2AC);

            const uint32 now = Core::StaticRef<uint32>(0x11DDE74);
            if (now > FieldAt<uint32>(pAI, 0x10) - 0x4E2u)
                fSteer = Core::StaticRef<float>(0xEBDED0) - steerVal;

            if (pAI[0x2A] == 0x15 || pAI[0x2A] == 0x14)
                fBrake = Core::StaticRef<float>(0xD796E4);

            if (now > FieldAt<uint32>(pAI, 0x10))
            {
                if (pAI[0x2A] == 0x14 || pAI[0x2A] == 0x15)
                {
                    pAI[0x2A] = 1;
                    FieldAt<uint32>(pAI, 0x10) = Core::StaticRef<uint32>(0x11DDE74) + 0xFA0u;
                }
                else
                {
                    pAI[0x2A] = 0;
                }
            }
            break;
        }

        case 19:
        {
            bHandBrake = 0;
            fGas = 0.0f;
            const uint32 now = Core::StaticRef<uint32>(0x11DDE74);
            fBrake = (now > FieldAt<uint32>(pAI, 0x10)) ? Core::StaticRef<float>(0xD50398) : 0.0f;

            const float curSteer = FieldAt<float>(pAuto, 0x10D8);
            const float step = Core::StaticRef<float>(0x11DDE7C) * Core::StaticRef<float>(0xEBDFB4);
            if (curSteer > 0.0f)
            {
                const float next = curSteer + step;
                const float maxS = Core::StaticRef<float>(0xDCE03C);
                fSteer = (next > maxS) ? maxS : next;
            }
            else
            {
                const float next = curSteer - step;
                const float minS = Core::StaticRef<float>(0xDCC5DC);
                fSteer = (minS > next) ? minS : next;
            }

            if (now > FieldAt<uint32>(pAI, 0x10))
                pAI[0x2A] = 0;
            break;
        }

        case 22:
        case 28:
        {
            bHandBrake = 0;
            fSteer = 0.0f;

            const float* pFwd = reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(pAuto->m_pMatrix) + 0x10);
            alignas(16) float velBuf[4]{};
            const float* pVel = CallGetVelocity(pAuto, velBuf);
            const float dot = Core::Hook::Call<float>(0x458850, pVel, pFwd);
            if (dot > Core::StaticRef<float>(0xDC9290))
            {
                fGas = 0.0f;
                fBrake = Core::StaticRef<float>(0xDCE03C);
            }
            else
            {
                fGas = (pAI[0x2A] == 0x1C) ? Core::StaticRef<float>(0xEBDED4) : Core::StaticRef<float>(0xDCC5DC);
                fBrake = 0.0f;
            }

            if (Core::StaticRef<uint32>(0x11DDE74) > FieldAt<uint32>(pAI, 0x10))
                pAI[0x2A] = 0;
            pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
            break;
        }

        case 23:
        {
            bHandBrake = 0;
            fSteer = FieldAt<float>(pAuto, 0x10D8);
            fGas = Core::StaticRef<float>(0xD50398);
            fBrake = 0.0f;

            const float scale = Core::StaticRef<float>(0x11DDE7C) * Core::StaticRef<float>(0xDCC5F8);
            alignas(16) float fwdBuf[4]{};
            const float* pFwd = Core::Hook::CallMethod<const float*>(0x873A10, pAuto, fwdBuf);
            const float dv0 = pFwd[0] * scale;
            const float dv1 = pFwd[1] * scale;
            const float dv2 = pFwd[2] * scale;

            alignas(16) float velBuf[4]{};
            const float* pVel = CallGetVelocity(pAuto, velBuf);
            alignas(16) float newVel[4] = { pVel[0] + dv0, pVel[1] + dv1, pVel[2] + dv2, 0.0f };
            pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
            Core::Hook::CallMethod<void>(0xA47750, pAuto, newVel);

            if (Core::StaticRef<uint32>(0x11DDE74) > FieldAt<uint32>(pAI, 0x10))
                pAI[0x2A] = 0;
            pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
            break;
        }

        case 15:
        case 16:
        case 17:
        case 18:
            if (Core::StaticRef<uint32>(0x11DDE74) > FieldAt<uint32>(pAI, 0x10))
                pAI[0x2A] = 0;
            [[fallthrough]];

        case 2:
        case 12:
        default:
            Core::Hook::Call<void>(0xBFB6A0, pAuto, &fSteer, &fGas, &fBrake, &bHandBrake, pAI);
            pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
            break;
        }
    }

    if (pAuto->m_nVehicleType == 1)
    {
        uint8* pWheel0 = (static_cast<int32>(pAuto->m_nVehUnkFD4) > 0)
            ? reinterpret_cast<uint8*>(pAuto->m_nVehUnkFD0)
            : nullptr;
        if ((FieldAt<uint8>(pWheel0, 0x164) & 1u) != 0)
        {
            uint8* pWheel1 = Core::Hook::CallMethod<uint8*>(0x4D9200, pAuto, 1);
            if ((FieldAt<uint8>(pWheel1, 0x164) & 1u) == 0)
            {
                fGas = 0.0f;
                const float minBrake = Core::StaticRef<float>(0xDCE034);
                if (minBrake > fBrake)
                    fBrake = minBrake;
            }
        }
    }

    alignas(16) float velBuf[4]{};
    const float* pVel = CallGetVelocity(pAuto, velBuf);
    const float speedSq = pVel[1] * pVel[1] + pVel[2] * pVel[2] + pVel[0] * pVel[0];
    const bool bSlow = Core::StaticRef<float>(0xD5A154) > speedSq;

    pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
    const uint8 valEBE = FieldAt<uint8>(pAuto, 0xEBE);
    const bool bSpecialMode = (valEBE == 1)
        || (pAuto->m_nVehicleType == 1 && (valEBE == 10 || valEBE == 11 || valEBE == 12));

    Core::Hook::CallMethod<void>(0x9D3480, pAuto, &fSteer, &bHandBrake, &fGas, &fBrake, static_cast<uint32>(bSpecialMode), static_cast<uint32>(bSlow));

    pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
    FieldAt<float>(pAuto, 0x10D8) = fSteer;
    FieldAt<uint8>(pAuto, 0xF64) = static_cast<uint8>((FieldAt<uint8>(pAuto, 0xF64) & 0x7Fu) | (bHandBrake << 7));
    FieldAt<float>(pAuto, 0x10C8) = fGas;
    FieldAt<float>(pAuto, 0x10CC) = fBrake;

    const float* pFwd = reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(pAuto->m_pMatrix) + 0x10);
    alignas(16) float velBuf2[4]{};
    const float* pVel2 = CallGetVelocity(pAuto, velBuf2);
    pAuto = Core::StaticRef<CAutomobile*>(0x16D6968);
    FieldAt<float>(pAuto, 0xF50) = pFwd[2] * pVel2[2] + pFwd[1] * pVel2[1] + pFwd[0] * pVel2[0];
}

// 0xBFCDB0
void __thiscall CAutomobile::Dtor()
{
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0xDB3C3C);

    if (m_pPhysicsInst)
        m_pPhysicsInst = nullptr;

    if (m_pDummyPhInst)
    {
        if (m_pDummyConstraint)
        {
            uint8* pSim = Core::StaticRef<uint8*>(0x1666884);
            Core::Hook::CallMethod<void>(0x6B66F0, FieldAt<void*>(pSim, 8), m_pDummyConstraint);
            m_pDummyConstraint = nullptr;
        }

        uint8* pDummy = reinterpret_cast<uint8*>(m_pDummyPhInst);
        if ((FieldAt<uint16>(pDummy, 0x0A) & 0x2000u) != 0)
            Core::Hook::CallMethod<void>(0xA47600, this, pDummy);

        const uint16 instIdx = FieldAt<uint16>(m_pDummyPhInst, 8);
        if (instIdx != 0xFFFFu)
            Core::Hook::CallMethod<void>(0x69A470, Core::StaticRef<void*>(0x1666884), static_cast<uint32>(instIdx), 0);

        if (m_pDummyPhInst)
        {
            auto** vtbl = *reinterpret_cast<void***>(m_pDummyPhInst);
            reinterpret_cast<void(__thiscall*)(void*, int32)>(vtbl[0])(m_pDummyPhInst, 1);
        }
        m_pDummyPhInst = nullptr;
    }

    if (m_pDummyCollider)
    {
        void* pSub18 = FieldAt<void*>(m_pDummyCollider, 0x18);
        if (pSub18)
        {
            auto** vtbl = *reinterpret_cast<void***>(pSub18);
            reinterpret_cast<void(__thiscall*)(void*, int32)>(vtbl[0])(pSub18, 1);
        }
        if (m_pDummyCollider)
        {
            auto** vtbl = *reinterpret_cast<void***>(m_pDummyCollider);
            reinterpret_cast<void(__thiscall*)(void*, int32)>(vtbl[0])(m_pDummyCollider, 1);
        }
        m_pDummyCollider = nullptr;
    }

    if (m_pFragInstE14)
    {
        uint8* pFrag = reinterpret_cast<uint8*>(m_pFragInstE14);
        if ((FieldAt<uint16>(pFrag, 0x0A) & 0x2000u) != 0)
            Core::Hook::CallMethod<void>(0xA47600, this, pFrag);

        Core::Hook::CallMethod<void>(0x686AD0, m_pFragInstE14, 0x800, 1);

        if ((FieldAt<uint8>(m_pFragInstE14, 0x60) & 1u) != 0 && Core::StaticRef<void*>(0x1666888) != nullptr)
        {
            auto** vtbl = *reinterpret_cast<void***>(m_pFragInstE14);
            reinterpret_cast<void(__thiscall*)(void*)>(vtbl[0xA4 / 4])(m_pFragInstE14);
        }

        if (m_pFragInstE14)
        {
            auto** vtbl = *reinterpret_cast<void***>(m_pFragInstE14);
            reinterpret_cast<void(__thiscall*)(void*, int32)>(vtbl[0])(m_pFragInstE14, 1);
        }
        m_pFragInstE14 = nullptr;

        void* pModelInfo = CModelInfo::ms_modelInfoPtrs[m_nModelIndex];
        Core::Hook::CallMethod<void>(0x98E470, pModelInfo);
    }

    if (m_pTurretWeapon)
    {
        Core::Hook::CallMethod<void>(0x976270, m_pTurretWeapon);
        Core::Hook::Call<void>(0x5B1C10, m_pTurretWeapon);
        m_pTurretWeapon = nullptr;
    }

    // m_aDoors[5..0] destructors are nullsub_9 (no-op)

    for (int32 i = 5; i >= 0; --i)
        Core::Hook::CallMethod<void>(0xB42A30, &m_aWheels[i * 0x170]);

    Core::Hook::CallMethod<void>(0x9D43E0, this);
}

// 0xBFD000
void __thiscall CAutomobile::InitWheels()
{
    FieldAt<void*>(this, 0xFD0) = m_aWheels;
    const uint8* pHandling = FieldAt<const uint8*>(this, 0xE18);
    const uint8* pModelInfo = reinterpret_cast<const uint8*>(CModelInfo::ms_modelInfoPtrs[m_nModelIndex]);

    const bool bRearSteer = (FieldAt<uint8>(pHandling, 0xF0) & 0x20u) != 0;
    const bool bFrontSteer = !bRearSteer;
    m_nVehUnkFD4 = 0;

    auto initFrontWheel = [&](int32 boneMapOff, int32 wheelId, uint32 baseFlag)
    {
        const uint8* pMI = reinterpret_cast<const uint8*>(CModelInfo::ms_modelInfoPtrs[m_nModelIndex]);
        const int32* pBoneMap = FieldAt<const int32*>(pMI, 0xCC);
        if (pBoneMap[boneMapOff / 4] <= -1)
            return;

        const uint8* pH = FieldAt<const uint8*>(this, 0xE18);
        uint32 flags = (FieldAt<float>(pH, 0x38) > 0.0f) ? (baseFlag | 0x8000u) : baseFlag;
        if (bFrontSteer)
            flags |= 0x2000u;

        const uint32 hFlags = FieldAt<uint32>(pH, 0xEC);
        if ((hFlags & 0x20000u) != 0)
            flags |= 0x20000u;
        else if ((hFlags & 0x40000u) != 0)
            flags |= 0x10000u;

        const float radius = FieldAt<float>(pModelInfo, 0x7C);
        const float massMult = FieldAt<float>(pH, 0xCC) * Core::StaticRef<float>(0xD50964);
        uint8* pWheel = reinterpret_cast<uint8*>(m_nVehUnkFD0) + static_cast<int32>(m_nVehUnkFD4) * 0x170;
        Core::Hook::CallMethod<void>(0xB43260, pWheel, this, wheelId, radius, massMult, flags);
        ++m_nVehUnkFD4;
    };

    auto initRearWheel = [&](int32 boneMapOff, int32 wheelId, uint32 baseFlag, bool useNotEqual)
    {
        const uint8* pMI = useNotEqual
            ? pModelInfo
            : reinterpret_cast<const uint8*>(CModelInfo::ms_modelInfoPtrs[m_nModelIndex]);
        const int32* pBoneMap = FieldAt<const int32*>(pMI, 0xCC);
        const int32 boneVal = pBoneMap[boneMapOff / 4];
        if (useNotEqual ? (boneVal == -1) : (boneVal <= -1))
            return;

        const uint8* pH = FieldAt<const uint8*>(this, 0xE18);
        uint32 flags = (FieldAt<float>(pH, 0x3C) > 0.0f) ? (baseFlag | 0x8000u) : baseFlag;
        if (bRearSteer)
            flags |= 0x4000u;

        const uint32 hFlags = FieldAt<uint32>(pH, 0xEC);
        if ((hFlags & 0x200000u) != 0)
            flags |= 0x20000u;
        else if ((hFlags & 0x400000u) != 0)
            flags |= 0x10000u;

        const float radius = FieldAt<float>(pModelInfo, 0x80);
        const float massMult = FieldAt<float>(pH, 0xD0) * Core::StaticRef<float>(0xD50964);
        uint8* pWheel = reinterpret_cast<uint8*>(m_nVehUnkFD0) + static_cast<int32>(m_nVehUnkFD4) * 0x170;
        Core::Hook::CallMethod<void>(0xB43260, pWheel, this, wheelId, radius, massMult, flags);
        ++m_nVehUnkFD4;
    };

    initFrontWheel(0x24, 9,    0x0800u);
    initRearWheel (0x34, 0x0D, 0x1800u, false);
    initFrontWheel(0x28, 0x0A, 0x0000u);
    initRearWheel (0x38, 0x0E, 0x1000u, false);
    initRearWheel (0x2C, 0x0B, 0x1800u, true);
    initRearWheel (0x30, 0x0C, 0x1000u, true);

    auto** vtbl = *reinterpret_cast<void***>(this);
    reinterpret_cast<void(__thiscall*)(CAutomobile*, void*)>(vtbl[0x160 / 4])(this, nullptr);

    float fRearGroundZ = 0.0f;
    const bool bFlag1108 = (FieldAt<uint8>(this, 0x1108) & 7u) != 0;
    Core::Hook::Call<void>(0x9C5630, static_cast<int32>(m_nModelIndex), &m_fGroundZOffset, &fRearGroundZ, static_cast<int32>(bFlag1108));
}

// 0xBFD450
void __thiscall CAutomobile::ProcessAirControlAndRollover(float /*fTimeStep*/)
{
    uint8* pDriver = FieldAt<uint8*>(this, 0xFA0);
    if (!pDriver || FieldAt<uint8>(pDriver, 0x219) == 0)
        return;

    uint8* pPad = Core::Hook::CallMethod<uint8*>(0x9BE5D0, pDriver);
    if (!pPad)
        return;

    const int32 numWheelsOnGround = Core::Hook::CallMethod<int32>(0x9C5570, this);
    bool bLowSpeedAirOrRoll = false;
    if (numWheelsOnGround < 3)
    {
        alignas(16) float vel[4]{};
        const float* pVel = CallGetVelocity(this, vel);
        const float speedSq = pVel[0] * pVel[0] + pVel[1] * pVel[1] + pVel[2] * pVel[2];
        if (Core::StaticRef<float>(0xDB3B6C) > speedSq)
            bLowSpeedAirOrRoll = true;
    }

    const float fSteerInput = Core::Hook::CallMethod<float>(0x839110, pPad);
    void* pPitchCtrl = Core::Hook::CallMethod<void*>(0x839330, pPad);
    const float fPitchInput = Core::Hook::Call<float>(0x8347C0, pPitchCtrl);
    const float fAxis2918 = Core::Hook::Call<float>(0x8348B0, pPad + 0x2918);

    if (fAxis2918 == 0.0f && (bLowSpeedAirOrRoll || numWheelsOnGround == 0))
    {
        const float* pRight = reinterpret_cast<const float*>(m_pMatrix);
        alignas(16) float angVel[4]{};
        const float* pAngVel = Core::Hook::CallMethod<const float*>(0xA478E0, this, angVel);
        const float dotRight = pRight[2] * pAngVel[2] + pRight[1] * pAngVel[1] + pRight[0] * pAngVel[0];
        const float fOne = Core::StaticRef<float>(0xD50398);
        const float fScale = bLowSpeedAirOrRoll ? Core::StaticRef<float>(0xDB3B5C) : fOne;

        if ((fOne > dotRight && 0.0f > fPitchInput)
            || (dotRight > Core::StaticRef<float>(0xEBDED4) && fPitchInput > 0.0f))
        {
            const float* pRight2 = reinterpret_cast<const float*>(m_pMatrix);
            alignas(16) float inertia[4]{};
            const float* pInertia = Core::Hook::CallMethod<const float*>(0x8B83C0, this, inertia);
            const float mag = pInertia[0] * fScale * fPitchInput;
            alignas(16) float torque[4] = { pRight2[0] * mag, pRight2[1] * mag, pRight2[2] * mag, 0.0f };
            Core::Hook::CallMethod<void>(0x9C71C0, this, torque);
        }
    }

    if (bLowSpeedAirOrRoll || (fAxis2918 == 0.0f && numWheelsOnGround == 0))
    {
        const float* pFwd = reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(m_pMatrix) + 0x10);
        alignas(16) float angVel[4]{};
        const float* pAngVel = Core::Hook::CallMethod<const float*>(0xA478E0, this, angVel);
        const float dotFwd = pFwd[2] * pAngVel[2] + pFwd[1] * pAngVel[1] + pFwd[0] * pAngVel[0];
        const float fOne = Core::StaticRef<float>(0xD50398);
        const float fScale = bLowSpeedAirOrRoll ? Core::StaticRef<float>(0xDB3B60) : fOne;

        if ((fOne > dotFwd && 0.0f > fSteerInput)
            || (dotFwd > Core::StaticRef<float>(0xEBDED4) && fSteerInput > 0.0f))
        {
            const float* pFwd2 = reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(m_pMatrix) + 0x10);
            alignas(16) float inertia[4]{};
            const float* pInertia = Core::Hook::CallMethod<const float*>(0x8B83C0, this, inertia);
            const float mag = pInertia[1] * fScale * fSteerInput;
            alignas(16) float torque[4] = { pFwd2[0] * mag, pFwd2[1] * mag, pFwd2[2] * mag, 0.0f };
            Core::Hook::CallMethod<void>(0x9C71C0, this, torque);
        }
    }

    if (Core::Hook::CallMethod<bool>(0x9C56E0, this, pPad)
        && numWheelsOnGround == 0
        && reinterpret_cast<const float*>(m_pMatrix)[0x28 / 4] > 0.0f)
    {
        const float* pUp = reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(m_pMatrix) + 0x20);
        alignas(16) float angVel[4]{};
        const float* pAngVel = Core::Hook::CallMethod<const float*>(0xA478E0, this, angVel);
        const float dotUp = Core::Hook::Call<float>(0x458850, pAngVel, pUp);

        if ((1.0f > dotUp && 0.0f > fSteerInput)
            || (dotUp > Core::StaticRef<float>(0xEBDED4) && fSteerInput > 0.0f))
        {
            const float* pUp2 = reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(m_pMatrix) + 0x20);
            alignas(16) float inertia[4]{};
            const float* pInertia = Core::Hook::CallMethod<const float*>(0x8B83C0, this, inertia);
            const float mag = pInertia[2] * fSteerInput * Core::StaticRef<float>(0xDB3B58);
            alignas(16) float torque[4] = { pUp2[0] * mag, pUp2[1] * mag, pUp2[2] * mag, 0.0f };
            Core::Hook::CallMethod<void>(0x9C71C0, this, torque);
        }
        return;
    }

    const float fThresh = Core::StaticRef<float>(0xD85DB0);
    const uint8 flagsF64 = FieldAt<uint8>(this, 0xF64);
    if (FieldAt<float>(this, 0x10C8) > fThresh
        && FieldAt<float>(this, 0x10CC) > fThresh
        && (flagsF64 & 0x80u) == 0
        && reinterpret_cast<const float*>(m_pMatrix)[0x28 / 4] > 0.0f
        && (flagsF64 & 8u) != 0)
    {
        const float* pUp = reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(m_pMatrix) + 0x20);
        alignas(16) float angVel[4]{};
        const float* pAngVel = Core::Hook::CallMethod<const float*>(0xA478E0, this, angVel);
        const float dotUp = Core::Hook::Call<float>(0x458850, pAngVel, pUp);

        if ((Core::StaticRef<float>(0xDB3B6C) > dotUp && 0.0f > fSteerInput)
            || (dotUp > Core::StaticRef<float>(0xDCC5DC) && fSteerInput > 0.0f))
        {
            const float* pUp2 = reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(m_pMatrix) + 0x20);
            alignas(16) float inertia[4]{};
            const float* pInertia = Core::Hook::CallMethod<const float*>(0x8B83C0, this, inertia);
            const uint8* pHandling = FieldAt<const uint8*>(this, 0xE18);
            const float mag = pInertia[2] * FieldAt<float>(pHandling, 0x8C) * fSteerInput * Core::StaticRef<float>(0xDB3B68);
            alignas(16) float torque[4] = { pUp2[0] * mag, pUp2[1] * mag, pUp2[2] * mag, 0.0f };
            Core::Hook::CallMethod<void>(0x9C71C0, this, torque);
        }
    }
}

// 0xBFD970
void __thiscall CAutomobile::BlowUpCarCutSceneNoExtras(int32 bNoCamShake, int32 /*a3*/, bool bNoExtras, bool bAddExplosionFlag)
{
    if ((m_nPhysFlags118 & 0x400u) != 0)
        return;

    if (!bNoExtras)
    {
        alignas(16) float impulse[4] = { 0.0f, 0.0f, Core::StaticRef<float>(0xDB3E0C), 0.0f };
        Core::Hook::CallMethod<void>(0xA47E40, this, impulse);
    }

    m_nPhysFlags118 |= 0x10000u;
    m_nFlags2 = (m_nFlags2 & 0xFFFF8FFFu) | 0xC00u;
    FieldAt<uint32>(this, 0x1308) = Core::StaticRef<uint32>(0x11DDE74);

    auto** vtbl = *reinterpret_cast<void***>(this);
    reinterpret_cast<void(__thiscall*)(CAutomobile*, float, int32)>(vtbl[0xF4 / 4])(this, 0.0f, 0);

    FieldAt<uint16>(this, 0x130E) = 0;

    if (bNoCamShake == 0)
    {
        const float* pPos = reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(m_pMatrix) + 0x30);
        Core::Hook::CallMethod<void>(
            0x833EE0,
            GlobalAddr(0x11DC4B0),
            Core::StaticRef<float>(0xD79274),
            pPos[0], pPos[1], pPos[2]);
    }

    Core::Hook::CallMethod<void>(0x9CA440, this, 0, 0x33);
    Core::Hook::CallMethod<void>(0x9C6710, this);

    FieldAt<uint8>(this, 0x1112) &= 0xFCu;
    m_nVehFlagsF65 &= 0xFEu;
    FieldAt<uint8>(this, 0xF69) &= 0x8Fu;
    m_nAutoFlags14C4 &= 0xFEu;

    uint8& flagsF64 = FieldAt<uint8>(this, 0xF64);
    if ((flagsF64 & 1u) != 0)
    {
        flagsF64 &= 0xFEu;
        Core::StaticRef<int32>(0x11DC81C) -= 1;
    }
    if ((flagsF64 & 2u) != 0)
    {
        flagsF64 &= 0xFDu;
        Core::StaticRef<int32>(0x11DC820) -= 1;
    }

    if (bNoExtras)
        return;

    Core::Hook::Call<void>(0xC80240, this, 0);

    const float* pPos = reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(m_pMatrix) + 0x30);
    alignas(16) float expPos[4] = { pPos[0], pPos[1], pPos[2], 0.0f };
    Core::Hook::CallMethod<void>(0x8B25A0, reinterpret_cast<uint8*>(this) + 0x1120, expPos);
    const bool bFlag = Core::Hook::CallMethod<bool>(0x9D4120, this, expPos);

    Core::Hook::Call<void>(
        0x9609F0,
        this,
        0,
        1,
        1.0f,
        expPos,
        static_cast<uint32>(bFlag),
        0,
        static_cast<uint32>(bAddExplosionFlag),
        Core::StaticRef<float>(0xEBDED4),
        1,
        0,
        0,
        this,
        0,
        0,
        0,
        0,
        0,
        -1);

    Core::Hook::CallMethod<void>(0x910470, GlobalAddr(0x13DD760), this, 0);

    alignas(16) float upVec[4] = { 0.0f, 0.0f, Core::StaticRef<float>(0xD50398), 0.0f };
    Core::Hook::CallMethod<void>(
        0xA2A640,
        GlobalAddr(0x164B030),
        this,
        reinterpret_cast<const uint8*>(m_pMatrix) + 0x30,
        upVec,
        0,
        0,
        3,
        0,
        0,
        Core::StaticRef<float>(0xEBE294),
        1.0f,
        0);
}

// 0xBFDC40
void __thiscall CAutomobile::ProcessBlockedCarDialogue()
{
    if ((FieldAt<uint8>(this, 0xF48) & 5u) == 0)
        return;

    if (Core::Hook::CallMethod<bool>(0xA016B0, this, 1))
        return;

    if (uint8* pDriver = FieldAt<uint8*>(this, 0xFA0))
    {
        const uint8* pPedModel = reinterpret_cast<const uint8*>(CModelInfo::ms_modelInfoPtrs[FieldAt<int16>(pDriver, 0x2E)]);
        if (FieldAt<uint8>(pPedModel, 0xEE) > 2u && (FieldAt<uint8>(pDriver, 0x2C) & 4u) == 0)
        {
            const float fChance = (Core::StaticRef<uint8>(0x168EA22) != 0)
                ? Core::StaticRef<float>(0xDCA2A8)
                : Core::StaticRef<float>(0xDCB2A8);
            const float fRand = Core::Hook::Call<float>(0x438960, 0.0f, 1.0f);
            if (fChance > fRand)
            {
                auto** vtbl = *reinterpret_cast<void***>(this);
                reinterpret_cast<void(__thiscall*)(CAutomobile*, int32)>(vtbl[0x1A8 / 4])(this, 0);
            }
        }
    }

    uint8* pDriver = FieldAt<uint8*>(this, 0xFA0);
    if (!pDriver)
        return;

    const uint8 flagsF48 = FieldAt<uint8>(this, 0xF48);
    if ((flagsF48 & 4u) != 0)
    {
        const float fRand = static_cast<float>(Core::Hook::Call<int32>(0xD0D21A)) * Core::StaticRef<float>(0xEBE17C);
        uint8* pBlocker = FieldAt<uint8*>(this, 0xF5C);
        bool bSpoke = false;

        if (pBlocker != nullptr
            && (FieldAt<uint32>(pBlocker, 0x28) & 0x3C0u) == 0xC0u
            && m_nVehUnk133C > 0u
            && Core::StaticRef<float>(0xDB3B6C) >= fRand)
        {
            if (CallIsDummy(pBlocker))
            {
                const float* myFwd = reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(m_pMatrix) + 0x10);
                const float* blFwd = reinterpret_cast<const float*>(FieldAt<const uint8*>(pBlocker, 0x20) + 0x10);
                const float dot = myFwd[2] * blFwd[2] + myFwd[1] * blFwd[1] + myFwd[0] * blFwd[0];
                if (Core::StaticRef<float>(0xD5095C) > dot)
                    bSpoke = Core::Hook::CallMethod<bool>(0x4483E0, pBlocker, "GENERIC_INSULT", 0, 0, 0, 0x1F4, 0, 0, 1.0f, 0);
            }
            else
            {
                bSpoke = Core::Hook::CallMethod<bool>(0x4483E0, pBlocker, "SHUT_UP_HORN", 0, 0, 0, 0x1F4, 0, 0, 1.0f, 0);
            }
        }

        if (fRand > Core::StaticRef<float>(0xDB3B6C) || !bSpoke)
        {
            uint8* pDrv = FieldAt<uint8*>(this, 0xFA0);
            const uint8* pSub21C = FieldAt<const uint8*>(pDrv, 0x21C);
            if (FieldAt<int32>(pSub21C, 0x12C) == 2
                && Core::Hook::CallMethod<bool>(0x4D91E0, reinterpret_cast<uint8*>(this) + 0xF64))
            {
                Core::Hook::CallMethod<void>(0x89E010, pDrv, "BLOCKED_IN_PURSUIT", Core::StaticRef<float>(0xDC9290), 0, 0);
            }
            else
            {
                Core::Hook::CallMethod<void>(0x89E010, pDrv, "BLOCKED_PED", Core::StaticRef<float>(0xDC9290), 0, 0);
            }
        }
        return;
    }

    if ((flagsF48 & 1u) != 0)
    {
        const uint8* pSub21C = FieldAt<const uint8*>(pDriver, 0x21C);
        if (FieldAt<int32>(pSub21C, 0x12C) == 2
            && Core::Hook::CallMethod<bool>(0x4D91E0, reinterpret_cast<uint8*>(this) + 0xF64))
        {
            Core::Hook::CallMethod<void>(0x89E010, pDriver, "BLOCKED_IN_PURSUIT", Core::StaticRef<float>(0xDC9290), 0, 0);
        }
        else
        {
            Core::Hook::CallMethod<void>(0x89E010, pDriver, "BLOCKED_VEHICLE", Core::StaticRef<float>(0xDC9290), 0, 0);
        }
    }
}

// 0xBFDEB0
void __thiscall CAutomobile::ProcessAutoCloseDoors()
{
    const uint32 closeTime = m_nDoorAutoCloseTimeMs;
    const uint32 now = Core::StaticRef<uint32>(0x11DDE74);

    if (closeTime <= now)
    {
        if (m_nDoorAutoCloseActive == 0)
            return;

        if (Core::Hook::CallMethod<void*>(0x9C55E0, this, 5) != nullptr)
        {
            void* pDoor5 = Core::Hook::CallMethod<void*>(0x9C55E0, this, 5);
            Core::Hook::CallMethod<void>(0xA5F320, pDoor5, this);
        }

        if (Core::Hook::CallMethod<void*>(0x9C55E0, this, 7) != nullptr)
        {
            void* pDoor7 = Core::Hook::CallMethod<void*>(0x9C55E0, this, 7);
            Core::Hook::CallMethod<void>(0xA5F320, pDoor7, this);
        }

        m_nDoorAutoCloseActive = 0;
        m_nDoorAutoCloseTimeMs = 0;
        return;
    }

    if (closeTime == 0 || now <= closeTime - 500u)
        return;

    auto updateDoor = [&](int32 doorId)
    {
        uint8* pDoor = Core::Hook::CallMethod<uint8*>(0x9C55E0, this, doorId);
        if (!pDoor)
            return;

        float fRatio = 0.0f;
        if (Core::StaticRef<float>(0xDAFA18) > FieldAt<float>(pDoor, 0x1C)
            && Core::Hook::CallMethod<bool>(0xA5E400, pDoor, 0))
        {
            fRatio = 0.0f;
            m_nDoorAutoCloseTimeMs = Core::StaticRef<uint32>(0x11DDE74);
        }
        else
        {
            const uint32 diff = Core::StaticRef<uint32>(0x11DDE74) - m_nDoorAutoCloseTimeMs + 500u;
            fRatio = 1.0f - static_cast<float>(diff) * Core::StaticRef<float>(0xEBE4AC);
        }

        Core::Hook::CallMethod<void>(0xA5DCC0, pDoor, fRatio, 0);
    };

    updateDoor(5);
    updateDoor(7);
}

// 0xBFE0A0
void __thiscall CAutomobile::InitDoors()
{
    FieldAt<void*>(this, 0xFD8) = m_aDoors;
    m_nVehUnkFDC = 0;

    float fOpenAngle = Core::StaticRef<float>(0xD6B3A0);
    if (static_cast<int32>(m_nModelIndex) == Core::StaticRef<int32>(0x1230ACC))
        fOpenAngle = Core::StaticRef<float>(0xDB3E18);

    auto addDoor = [&](int32 boneMapOff, int32 doorId, float fAngle, uint32 flags)
    {
        const uint8* pMI = reinterpret_cast<const uint8*>(CModelInfo::ms_modelInfoPtrs[m_nModelIndex]);
        const int32* pBoneMap = FieldAt<const int32*>(pMI, 0xCC);
        if (pBoneMap[boneMapOff / 4] <= -1)
            return;

        uint8* pDoor = FieldAt<uint8*>(this, 0xFD8) + static_cast<int32>(m_nVehUnkFDC) * 0x34;
        Core::Hook::CallMethod<void>(0xA5DE20, pDoor, this, doorId, fAngle, 0.0f, flags);
        ++m_nVehUnkFDC;
    };

    addDoor(0x14, 5, Core::StaticRef<float>(0xEBDED0) - fOpenAngle, 0x10002u);
    addDoor(0x1C, 7, fOpenAngle, 0x10002u);

    fOpenAngle = ((m_nVehFlagsF65 & 4u) != 0)
        ? Core::StaticRef<float>(0xD85DA8)
        : Core::StaticRef<float>(0xD6B3A0);

    addDoor(0x18, 6, Core::StaticRef<float>(0xEBDED0) - fOpenAngle, 0x10002u);
    addDoor(0x20, 8, fOpenAngle, 0x10002u);
    addDoor(0x9C, 0x27, Core::StaticRef<float>(0xDB3E14), 0x200000u);
    addDoor(0xA0, 0x28, Core::StaticRef<float>(0xDB3E10), 0x400000u);
}

// 0xBFE480
void __thiscall CAutomobile::UpdateWheelBounds(void* pArg)
{
    float maxX = 0.0f, maxY = 0.0f, maxZ = 0.0f;
    float minX = 0.0f, minY = 0.0f, minZ = 0.0f;

    for (int32 i = 0; i < static_cast<int32>(m_nVehUnkFD4); ++i)
    {
        uint8* pWheel = reinterpret_cast<uint8*>(m_nVehUnkFD0) + i * 0x170;
        Core::Hook::CallMethod<void>(0xB433E0, pWheel, this, pArg, 1);

        const float x0 = FieldAt<float>(pWheel, 0x50);
        const float y0 = FieldAt<float>(pWheel, 0x54);
        const float z0 = FieldAt<float>(pWheel, 0x58);
        if (x0 > maxX) maxX = x0;
        if (y0 > maxY) maxY = y0;
        if (z0 > maxZ) maxZ = z0;
        if (minX > x0) minX = x0;
        if (minY > y0) minY = y0;
        if (minZ > z0) minZ = z0;

        const float x1 = FieldAt<float>(pWheel, 0x60);
        const float y1 = FieldAt<float>(pWheel, 0x64);
        const float z1 = FieldAt<float>(pWheel, 0x68);
        if (x1 > maxX) maxX = x1;
        if (y1 > maxY) maxY = y1;
        if (z1 > maxZ) maxZ = z1;
        if (minX > x1) minX = x1;
        if (minY > y1) minY = y1;
        if (minZ > z1) minZ = z1;
    }

    const float half = Core::StaticRef<float>(0xDB3B6C);
    m_vWheelBoxCenter[0] = (minX + maxX) * half;
    m_vWheelBoxCenter[1] = (minY + maxY) * half;
    m_vWheelBoxCenter[2] = (minZ + maxZ) * half;
    m_vWheelBoxCenter[3] = 0.0f;

    const float scale = Core::StaticRef<float>(0xF3F1AC);
    const float hx = (maxX - m_vWheelBoxCenter[0]) * scale;
    const float hy = (maxY - m_vWheelBoxCenter[1]) * scale;
    const float hz = (maxZ - m_vWheelBoxCenter[2]) * scale;

    m_vWheelBoxHalfExtents[0] = hx;
    m_vWheelBoxHalfExtents[1] = hy;
    m_vWheelBoxHalfExtents[2] = hz;
    m_vWheelBoxHalfExtents[3] = 0.0f;
    m_fWheelBoxRadius = std::sqrt(hz * hz + hx * hx + hy * hy);
}

// 0xBFE870
bool __thiscall CAutomobile::ProcessControl()
{
    m_nVehFlagsF65 &= 0x7Fu;
    FieldAt<uint8>(this, 0xF67) &= 0xBFu;
    FieldAt<uint8>(this, 0xF6C) &= 0xF7u;
    m_nAutoFlags14C4 &= 0xDFu;

    if ((FieldAt<uint8>(this, 0xF69) & 0x20u) != 0)
    {
        const float r = static_cast<float>(Core::Hook::Call<int32>(0xD0D21A)) * Core::StaticRef<float>(0xEBE17C);
        if (Core::StaticRef<float>(0xDC9290) > r)
            FieldAt<uint8>(this, 0xF69) &= 0xDFu;
    }

    Core::Hook::Call<void>(0xBEC750, this);

    if (FieldAt<uint8>(this, 0x1108) == 3 && FieldAt<void*>(this, 0xFA0) != nullptr)
        Core::Hook::CallMethod<void>(0x9C66B0, this, 1);

    if (m_nVehUnk133C > 0u)
    {
        const uint8* pPos = reinterpret_cast<const uint8*>(m_pMatrix) + 0x30;
        Core::Hook::Call<void>(0x987730, 0x0C, pPos, this, 0, 0, 0.0f);
    }

    if ((m_nVehFlagsF65 & 8u) != 0)
        ProcessAutoCloseDoors();

    Core::Hook::CallMethod<void>(0x9C5DA0, this);
    Core::Hook::CallMethod<void>(0x94E140, this);
    Core::Hook::CallMethod<void>(0x9D62C0, this);
    Core::Hook::CallMethod<void>(0x4466D0, this);
    Core::Hook::CallMethod<void>(0x9D3B90, this);

    auto** vtbl = *reinterpret_cast<void***>(this);
    reinterpret_cast<void(__thiscall*)(CAutomobile*)>(vtbl[0x1C0 / 4])(this);
    vtbl = *reinterpret_cast<void***>(this);
    reinterpret_cast<void(__thiscall*)(CAutomobile*)>(vtbl[0x1BC / 4])(this);

    Core::Hook::CallMethod<void>(0x8B45B0, reinterpret_cast<uint8*>(this) + 0x1120);

    if ((m_nPhysFlags118 & 2u) == 0 && (m_nPhysFlags118 & 1u) != 0)
    {
        uint8* pDriver = FieldAt<uint8*>(this, 0xFA0);
        if (pDriver != nullptr && FieldAt<uint8>(pDriver, 0x219) != 0)
        {
            Core::Hook::CallMethod<void>(0x9BF310, pDriver);
        }
        else
        {
            uint8** pPassengers = reinterpret_cast<uint8**>(reinterpret_cast<uint8*>(this) + 0xFA4);
            for (int32 i = 0; i < static_cast<int32>(FieldAt<uint8>(this, 0x10C0)); ++i)
            {
                if (pPassengers[i] != nullptr && FieldAt<uint8>(pPassengers[i], 0x219) != 0)
                    Core::Hook::CallMethod<void>(0x9BF310, pPassengers[i]);
            }
        }
    }

    Core::Hook::CallMethod<void>(0xCFAEE0, this);
    Core::Hook::CallMethod<void>(0x9C9BA0, this);

    const uint32 status = (m_nFlags2 >> 10) & 0x1Fu;
    if (status == 0)
    {
        const uint32 bFlag = ((FieldAt<uint32>(this, 0xE1C) >> 17) & 1u) == 0 ? 1u : 0u;
        Core::Hook::CallMethod<void>(0x9CCA40, this, bFlag);
        Core::Hook::CallMethod<void>(0x9D3E90, this);
        Core::Hook::CallMethod<void>(0x9C72D0, this);
        return true;
    }

    const uint16 unkF98 = static_cast<uint16>(m_nVehUnkF98);
    if (unkF98 == 0 || unkF98 == 0xFFFFu || status == 3)
        Core::Hook::CallMethod<void>(0x9C63B0, this);

    Core::Hook::CallMethod<void>(0x9C72D0, this);
    return true;
}

// 0xBFEBB0
void __thiscall CAutomobile::ConvertToDummy()
{
    if (!m_pDummyPhInst)
    {
        uint8* pFragInst = reinterpret_cast<uint8*>(m_pFragInstE14);
        uint8* pSub4 = FieldAt<uint8*>(pFragInst, 4);
        FieldAt<uint32>(pSub4, 0x14) = 0x2F8;
        return;
    }

    if (m_pPhysicsInst == m_pDummyPhInst || m_pPhysicsInst != m_pFragInstE14)
        return;

    alignas(16) float vel[4]{};
    alignas(16) float angVel[4]{};
    CallGetVelocity(this, vel);
    Core::Hook::CallMethod<void>(0xA478E0, this, angVel);

    m_pPhysicsInst = m_pDummyPhInst;
    Core::Hook::CallMethod<void>(0x686AD0, m_pDummyPhInst, 0x100, 0);

    if (FieldAt<uint16>(m_pDummyPhInst, 8) == 0xFFFFu)
    {
        Core::Hook::CallMethod<void>(0x5171A0, m_pDummyPhInst, m_pMatrix);
        Core::Hook::CallMethod<void>(0x69A240, Core::StaticRef<void*>(0x1666884), m_pDummyPhInst, 0);
    }

    if (Core::StaticRef<uint8>(0x11DC82C) != 0 && m_pDummyConstraint == nullptr)
    {
        alignas(16) float outPos[4]{};
        float outRadius = 0.0f;
        float outUnk = 0.0f;
        if (Core::Hook::Call<bool>(0xCC4130, this, outPos, &outRadius, &outUnk, 1))
        {
            uint8* pSim = Core::StaticRef<uint8*>(0x1666884);
            uint8* pConstraint = Core::Hook::CallMethod<uint8*>(
                0x6B6800,
                FieldAt<void*>(pSim, 8),
                outPos,
                m_pDummyPhInst,
                0,
                0.0f,
                1,
                0);
            m_pDummyConstraint = pConstraint;
            FieldAt<float>(pConstraint, 0x90) = outRadius;
            Core::Hook::CallMethod<void>(0x686AD0, m_pDummyPhInst, 0x2000, 1);
        }
    }

    Core::Hook::CallMethod<void>(0xA47750, this, vel);
    Core::Hook::CallMethod<void>(0xA47840, this, angVel);

    uint8* pFrag = reinterpret_cast<uint8*>(m_pFragInstE14);
    if (!pFrag)
        return;

    const uint16 instIdx = FieldAt<uint16>(pFrag, 8);
    if (instIdx == 0xFFFFu)
        return;

    const int32 idx = static_cast<int32>(instIdx);
    uint8* pLevel = Core::StaticRef<uint8*>(0x1666880);
    const int32 maxInsts = static_cast<int32>(FieldAt<uint16>(pLevel, 0x26));
    if (idx >= 0 && idx < maxInsts)
    {
        const uint8* pStates = FieldAt<const uint8*>(pLevel, 0x70);
        if ((pStates[idx * 8 + 4] & 3u) == 0)
            Core::Hook::CallMethod<void>(0x69A690, Core::StaticRef<void*>(0x1666884), idx);
    }
}

// 0xBFEE70
void __thiscall CAutomobile::ProcessSpecialSystems()
{
    if ((m_nFlags2 & 0x7C00u) == 0 && static_cast<int32>(m_nModelIndex) == Core::StaticRef<int32>(0x12308EC))
        Core::Hook::CallMethod<void>(0xA501A0, this, 0);

    if (Core::StaticRef<int32>(0x10F8044) >= 2)
    {
        const int32 mi = static_cast<int32>(m_nModelIndex);
        if (mi == Core::StaticRef<int32>(0x1230478) || mi == Core::StaticRef<int32>(0x12306B8))
        {
            if ((m_nFlags2 & 0x7C00u) != 0 || (FieldAt<uint8>(this, 0xF64) & 8u) == 0)
            {
                m_fAutoUnk14F0 = 0.0f;
            }
            else
            {
                float fAngularSpeed = 0.0f;
                const float fMinPitch = Core::StaticRef<float>(0xDB3E1C);
                const float fMaxPitch = Core::StaticRef<float>(0xEBE478);

                if (Core::Hook::CallMethod<bool>(0x8332A0, GlobalAddr(0x11DC4B0), 2, 5, 0, 0))
                {
                    float fAimRate = Core::StaticRef<float>(0xDB3E24);
                    alignas(16) float aimTarget[4] = { 0.0f, Core::StaticRef<float>(0xEB4E38), 0.0f, 0.0f };
                    const float fOne = Core::StaticRef<float>(0xD50398);
                    alignas(16) float camMat[16] = {
                        fOne, 0.0f, 0.0f, 0.0f,
                        0.0f, fOne, 0.0f, 0.0f,
                        0.0f, 0.0f, fOne, 0.0f,
                        0.0f, 0.0f, 0.0f, 0.0f
                    };

                    const void* pSrcMat = GlobalAddr(0x11DC4B0);
                    if (Core::Hook::CallMethod<void*>(0xC4E4C0, GlobalAddr(0xF21A6C)) != nullptr)
                    {
                        void* pCamMgr = Core::Hook::CallMethod<void*>(0xC4E4C0, GlobalAddr(0xF21A6C));
                        uint8* pCam = Core::Hook::CallMethod<uint8*>(0x9ACD00, pCamMgr, 2, 0);
                        if (pCam != nullptr)
                        {
                            const int8 camMode = static_cast<int8>(FieldAt<uint8>(pCam, 0x22C));
                            if (camMode == 1)
                                fAimRate = Core::StaticRef<float>(0xDB3E24);
                            else if (camMode == 2 || camMode == 3)
                                fAimRate = Core::StaticRef<float>(0xDB3E20);

                            if (pCam + 0x10 != nullptr)
                                pSrcMat = pCam + 0x10;
                        }
                    }

                    Core::Hook::CallMethod<void>(0x441ED0, camMat, pSrcMat);

                    alignas(16) float euler[4]{};
                    Core::Hook::CallMethod<void>(0x94ED40, camMat, euler);

                    const float fLimit = Core::StaticRef<float>(0xD79248);
                    if (Core::Hook::Call<float>(0x424C00, euler[0]) > fLimit)
                    {
                        const float fSign = Core::Hook::Call<float>(0x6001C0, euler[0]);
                        Core::Hook::CallMethod<void>(0x6ABEF0, camMat, fSign * fLimit - euler[0]);
                    }

                    const float tx = aimTarget[1] * camMat[4] + aimTarget[2] * camMat[8] + aimTarget[0] * camMat[0] + camMat[12];
                    const float ty = aimTarget[1] * camMat[5] + aimTarget[2] * camMat[9] + aimTarget[0] * camMat[1] + camMat[13];
                    const float tz = aimTarget[1] * camMat[6] + aimTarget[2] * camMat[10] + aimTarget[0] * camMat[2] + camMat[14];
                    aimTarget[0] = tx;
                    aimTarget[1] = ty;
                    aimTarget[2] = tz;
                    aimTarget[3] = euler[3];

                    const float prevYaw = m_fAutoUnk14E8;
                    const float prevPitch = m_fAutoUnk14EC;

                    alignas(16) float boneMat[16]{};
                    if (Core::Hook::CallMethod<bool>(0x9D4A10, this, 0x51, boneMat))
                    {
                        const float* m = reinterpret_cast<const float*>(m_pMatrix);
                        const float dx = aimTarget[0] - m[12];
                        const float dy = aimTarget[1] - m[13];
                        const float dz = aimTarget[2] - m[14];
                        aimTarget[0] = m[2] * dz + m[1] * dy + m[0] * dx;
                        aimTarget[1] = m[6] * dz + m[5] * dy + m[4] * dx;
                        aimTarget[2] = m[10] * dz + m[9] * dy + m[8] * dx;

                        Core::Hook::CallMethod<void>(0xA4F460, this, aimTarget, Core::StaticRef<float>(0xDCB2A4));
                        Core::Hook::CallMethod<void>(0xA4E940, this, aimTarget, 1.0f, fAimRate);
                    }

                    float curPitch = m_fAutoUnk14EC;
                    if (fMinPitch > curPitch)
                        curPitch = fMinPitch;
                    else if (curPitch > fMaxPitch)
                        curPitch = fMaxPitch;
                    m_fAutoUnk14EC = curPitch;

                    const float dt = Core::StaticRef<float>(0x11DDE7C);
                    const float yawRate = Core::Hook::Call<float>(0x424C00, prevYaw - m_fAutoUnk14E8) / (dt + dt);
                    const float pitchRate = Core::Hook::Call<float>(0x424C00, prevPitch - curPitch) / dt;
                    fAngularSpeed = (yawRate > pitchRate) ? yawRate : pitchRate;
                    if (fAngularSpeed > fOne)
                        fAngularSpeed = fOne;
                }
                else
                {
                    float curPitch = m_fAutoUnk14EC;
                    if (fMinPitch > curPitch)
                        curPitch = fMinPitch;
                    else if (curPitch > fMaxPitch)
                        curPitch = fMaxPitch;
                    m_fAutoUnk14EC = curPitch;
                    fAngularSpeed = 0.0f;
                }

                m_fAutoUnk14F0 = fAngularSpeed;

                if (!m_pTurretWeapon)
                {
                    void* pMem = Core::Hook::Call<void*>(0x4011D0, 0x70);
                    void* pWep = pMem ? Core::Hook::CallMethod<void*>(0x976BE0, pMem) : nullptr;
                    m_pTurretWeapon = pWep;
                    if (pWep)
                        Core::Hook::CallMethod<void>(0x976C20, pWep, 0x28, 0x61A8, 0);
                }
                else
                {
                    Core::Hook::CallMethod<void>(0x9763E0, m_pTurretWeapon, this);
                }

                Core::Hook::CallMethod<void>(0x9CC2A0, this, 0x51, 2, m_fAutoUnk14E8, true, 0, 0);
                Core::Hook::CallMethod<void>(0x9CC2A0, this, 0x52, 0, m_fAutoUnk14EC, true, 0, 0);

                void* pDriver = FieldAt<void*>(this, 0xFA0);
                if (pDriver != nullptr
                    && Core::Hook::CallMethod<bool>(0x454450, pDriver)
                    && m_pTurretWeapon != nullptr)
                {
                    uint8* pPad = Core::Hook::CallMethod<uint8*>(0x9BE5D0, pDriver);
                    if (pPad != nullptr && static_cast<uint8>(pPad[0x28FE] ^ pPad[0x28FC]) > 0x7Fu)
                    {
                        alignas(16) float muzzleMat[16]{};
                        if (Core::Hook::CallMethod<bool>(0x9D4A10, this, 0x53, muzzleMat))
                        {
                            Core::Hook::CallMethod<void>(
                                0x97D7C0,
                                m_pTurretWeapon,
                                this,
                                muzzleMat,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                Core::StaticRef<float>(0xEBDED4));
                        }
                    }
                }
            }
        }
    }

    if ((FieldAt<uint8>(this, 0xF6E) & 0x20u) != 0)
    {
        const uint8 flagsF69 = FieldAt<uint8>(this, 0xF69);
        if ((flagsF69 & 0x10u) != 0
            && (flagsF69 & 0x20u) == 0
            && (Core::StaticRef<uint32>(0x11DDF38) & 7u) == 5u
            && static_cast<int32>(m_nModelIndex) != Core::StaticRef<int32>(0x1230370)
            && Core::Hook::Call<void*>(0x878890, 0, 0) == this)
        {
            Core::Hook::Call<void>(0xBEC990, this);
        }
    }

    if ((m_nVehFlagsF65 & 0x80u) == 0)
    {
        alignas(16) float vel[4]{};
        const float* pVel = CallGetVelocity(this, vel);
        const float speedSq = pVel[0] * pVel[0] + pVel[1] * pVel[1] + pVel[2] * pVel[2];
        if (speedSq > Core::StaticRef<float>(0xD50398))
        {
            void* pAI = Core::Hook::Call<void*>(0xA26FC0, this);
            Core::Hook::Call<void>(0xBF5EA0, this, pAI);
        }
    }
}

// 0xBFF470
int32 __thiscall CAutomobile::PreRender()
{
    if (!CallIsDummy(this)
        && Core::StaticRef<int32>(0x10D0170) != 1
        && Core::StaticRef<int32>(0x10E1984) == Core::StaticRef<int32>(0xE3447C)
        && Core::StaticRef<int32>(0xF0E4A0) != 0x12)
    {
        alignas(16) float vel[4]{};
        const float* pVel = CallGetVelocity(this, vel);
        const float* pFwd = reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(m_pMatrix) + 0x10);
        const float fwdSpeed = pVel[2] * pFwd[2] + pVel[1] * pFwd[1] + pVel[0] * pFwd[0];

        void* pVfx = GlobalAddr(0x1706EB0);
        const bool bSpecialExhaust = Core::Hook::CallMethod<bool>(0xC79E70, pVfx, this);
        const float fSpeedThresh = bSpecialExhaust
            ? Core::StaticRef<float>(0xDB3E28)
            : Core::StaticRef<float>(0xDB3B40);

        if ((m_nFlags & 0x40000u) == 0
            && (FieldAt<uint8>(this, 0xF64) & 8u) != 0
            && (FieldAt<uint32>(FieldAt<const uint8*>(this, 0xE18), 0xEC) & 0x1000u) == 0
            && (FieldAt<uint8>(this, 0xF67) & 8u) == 0
            && (FieldAt<uint8>(this, 0xF6B) & 2u) == 0)
        {
            if (m_nVehicleType == 4)
            {
                if (Core::StaticRef<int32>(0x10F8044) >= 2)
                {
                    const int32 mi = static_cast<int32>(m_nModelIndex);
                    if (mi == Core::StaticRef<int32>(0x1230364)
                        || mi == Core::StaticRef<int32>(0x1230AF0)
                        || mi == Core::StaticRef<int32>(0x123058C)
                        || mi == Core::StaticRef<int32>(0x1230AD8))
                    {
                        Core::Hook::CallMethod<void>(0xC7A7B0, pVfx, this);
                    }
                }
            }
            else if (fSpeedThresh > fwdSpeed)
            {
                if (bSpecialExhaust)
                    Core::Hook::CallMethod<void>(0xC7A510, pVfx, this);
                else if (Core::Hook::CallMethod<bool>(0xC79EB0, pVfx, this))
                    Core::Hook::CallMethod<void>(0xC7A1F0, pVfx, this);
                else
                    Core::Hook::CallMethod<void>(0xC79ED0, pVfx, this);
            }
        }

        uint8& flagsF71 = FieldAt<uint8>(this, 0xF71);
        if ((flagsF71 & 4u) != 0)
        {
            Core::Hook::CallMethod<void>(0xC7A9F0, pVfx, this, 0.0f);
            flagsF71 &= 0xFBu;
        }
        else if ((flagsF71 & 8u) != 0)
        {
            Core::Hook::CallMethod<void>(0xC7A9F0, pVfx, this, 1.0f);
            flagsF71 &= 0xF7u;
        }

        Core::Hook::CallMethod<void>(0x8B0EE0, reinterpret_cast<uint8*>(this) + 0x1120);
    }

    bool bUpdateBones = true;
    if (void* pSub78 = FieldAt<void*>(this, 0x78))
    {
        if (Core::Hook::CallMethod<int32>(0x9ED570, pSub78) > 0)
            bUpdateBones = false;
    }

    if (!CallIsDummy(this) && bUpdateBones)
    {
        for (int32 i = 0; i < static_cast<int32>(m_nVehUnkFD4); ++i)
        {
            uint8* pWheel = reinterpret_cast<uint8*>(m_nVehUnkFD0) + i * 0x170;
            Core::Hook::CallMethod<void>(0xB4A700, pWheel, this);
        }

        const uint32 frontFlag = FieldAt<uint8>(FieldAt<const uint8*>(this, 0xE18), 0xEE) & 2u;
        Core::Hook::CallMethod<void>(0x9CC920, this, 0x0F, 9, frontFlag);
        Core::Hook::CallMethod<void>(0x9CC920, this, 0x10, 0x0A, frontFlag);

        const uint32 rearFlag = (FieldAt<uint32>(FieldAt<const uint8*>(this, 0xE18), 0xEC) >> 20) & 2u;
        Core::Hook::CallMethod<void>(0x9CC920, this, 0x11, 0x0B, rearFlag);
        Core::Hook::CallMethod<void>(0x9CC920, this, 0x12, 0x0C, rearFlag);
        Core::Hook::CallMethod<void>(0x9CC920, this, 0x13, 0x0D, rearFlag);
        Core::Hook::CallMethod<void>(0x9CC920, this, 0x14, 0x0E, rearFlag);

        Core::Hook::CallMethod<void>(0x9CC8B0, this, 0x15, 9, 0x0A);
        Core::Hook::CallMethod<void>(0x9CC8B0, this, 0x16, 0x0B, 0x0C);
        Core::Hook::CallMethod<void>(0x9CC8B0, this, 0x17, 0x0D, 0x0E);

        for (int32 i = 0; i < static_cast<int32>(m_nVehUnkFDC); ++i)
        {
            uint8* pDoor = FieldAt<uint8*>(this, 0xFD8) + i * 0x34;
            Core::Hook::CallMethod<void>(0xA5E1A0, pDoor, this);
        }
    }

    if (!CallIsDummy(this)
        && Core::StaticRef<int32>(0x10D0170) != 1
        && Core::StaticRef<int32>(0x10E1984) == Core::StaticRef<int32>(0xE3447C)
        && Core::StaticRef<int32>(0xF0E4A0) != 0x12)
    {
        for (int32 i = 0; i < static_cast<int32>(m_nVehUnkFD4); ++i)
        {
            uint8* pWheel = reinterpret_cast<uint8*>(m_nVehUnkFD0) + i * 0x170;
            Core::Hook::CallMethod<void>(0xB4B9C0, pWheel, this, i);
        }
    }

    if (static_cast<int32>(m_nModelIndex) == Core::StaticRef<int32>(0x12308EC))
    {
        Core::Hook::CallMethod<void>(0x9CC2A0, this, 0x51, 0, m_fAutoUnk14EC, true, 0, 0);
        Core::Hook::CallMethod<void>(0x9CC2A0, this, 0x51, 2, m_fAutoUnk14E8, false, 0, 0);
    }

    if (static_cast<int32>(m_nModelIndex) == Core::StaticRef<int32>(0x1230400))
    {
        const uint32 now = Core::StaticRef<uint32>(0x11DDE74);
        bool bPopUp = (now < FieldAt<uint32>(this, 0xF7C) && (now & 0x100u) != 0);
        bPopUp = bPopUp || (((FieldAt<uint8>(this, 0xF69) >> 1) & 1u) != 0);
        if ((m_nVehFlagsF65 & 1u) != 0)
            bPopUp = true;

        const float fAngle = ((FieldAt<uint8>(this, 0x1112) & 3u) == 2u || bPopUp)
            ? Core::StaticRef<float>(0xD85DA8)
            : 0.0f;
        Core::Hook::CallMethod<void>(0x9CC2A0, this, 0x51, 0, fAngle, true, 0, 0);
    }

    return Core::Hook::CallMethod<int32>(0x9C80D0, this);
}

// 0xBFF9D0
void __thiscall CAutomobile::ProcessPlayerControlInputs(void* pDriver)
{
    uint8* pPad = Core::Hook::CallMethod<uint8*>(0x9BE5D0, pDriver);
    if (!pPad)
        return;

    bool bSlowFlag = false;
    if ((pPad[0x294E] ^ pPad[0x294C]) != 0)
    {
        FieldAt<uint8>(this, 0xF64) |= 0x80u;
        auto** vtbl = *reinterpret_cast<void***>(this);
        if (!reinterpret_cast<bool(__thiscall*)(CAutomobile*, void*)>(vtbl[0x1B4 / 4])(this, pDriver))
        {
            bSlowFlag = true;
            alignas(16) float vel[4]{};
            const float* pVel = CallGetVelocity(this, vel);
            const float speedSq = pVel[0] * pVel[0] + pVel[1] * pVel[1] + pVel[2] * pVel[2];
            if (Core::StaticRef<float>(0xD675BC) > speedSq)
                FieldAt<uint8>(this, 0xF6C) |= 8u;
        }
    }
    else
    {
        const uint8 hb = Core::Hook::CallMethod<uint8>(0x9C56E0, this, pPad);
        uint8& f64 = FieldAt<uint8>(this, 0xF64);
        f64 = static_cast<uint8>((f64 & 0x7Fu) | (hb << 7));
    }

    if ((FieldAt<uint8>(this, 0xF64) & 8u) == 0 && FieldAt<float>(this, 0x10FC) > 0.0f)
    {
        alignas(16) float vel[4]{};
        const float* pVel = CallGetVelocity(this, vel);
        const float speedSq = pVel[0] * pVel[0] + pVel[1] * pVel[1] + pVel[2] * pVel[2];
        if (Core::StaticRef<float>(0xD8523C) > speedSq)
            bSlowFlag = true;
    }

    float fSteerRate = Core::StaticRef<float>(0xDB3B9C);
    {
        alignas(16) float vel[4]{};
        const float* pVel = CallGetVelocity(this, vel);
        const float* pFwd = reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(m_pMatrix) + 0x10);
        const float fwdSpeed = pVel[2] * pFwd[2] + pVel[1] * pFwd[1] + pFwd[0] * pVel[0];
        const float t = fwdSpeed * Core::StaticRef<float>(0xEBE04C);
        const float fOne = Core::StaticRef<float>(0xD50398);
        if (t > fOne)
            fSteerRate = Core::StaticRef<float>(0xDB3B44);
        else if (t > 0.0f)
            fSteerRate = (fOne - t) * Core::StaticRef<float>(0xDB3B9C) + t * Core::StaticRef<float>(0xDB3B44);
    }

    const float fRawSteer = -Core::Hook::CallMethod<float>(0x839110, pPad);
    uint8* pDrvSub224 = FieldAt<uint8*>(pDriver, 0x224);
    void* pTask = Core::Hook::CallMethod<void*>(0x426850, pDrvSub224 + 0x44, 0x2C5);
    const bool bTaskActive = (pTask != nullptr && Core::Hook::CallMethod<bool>(0x9B7690, pTask));
    const bool bZeroSteer = (bTaskActive || (FieldAt<uint8>(this, 0xF66) & 4u) != 0)
        && (FieldAt<uint8>(this, 0xF64) & 8u) == 0;
    const float fTargetSteer = bZeroSteer ? 0.0f : fRawSteer;

    const float curSteer = FieldAt<float>(this, 0x10D0);
    float newSteer = (fTargetSteer - curSteer) * Core::StaticRef<float>(0x11DDE7C) * fSteerRate
        + FieldAt<float>(this, 0x10D4)
        + curSteer;

    const float fOne = Core::StaticRef<float>(0xD50398);
    const float fNegOne = Core::StaticRef<float>(0xEBDED4);
    if (newSteer > fOne)
        newSteer = fOne;
    else if (fNegOne > newSteer)
        newSteer = fNegOne;

    FieldAt<float>(this, 0x10D0) = newSteer;
    Core::Hook::CallMethod<void>(0x9C9E60, this, pPad, static_cast<uint32>(bSlowFlag));

    const uint8* pHandling = FieldAt<const uint8*>(this, 0xE18);
    const float fSteerAngle = FieldAt<float>(pHandling, 0x84) * FieldAt<float>(this, 0x10D0);
    FieldAt<float>(this, 0x10D8) = fSteerAngle;

    if ((FieldAt<uint8>(pHandling, 0xF0) & 0x40u) != 0)
    {
        if ((FieldAt<uint8>(this, 0xF64) & 0x80u) != 0)
        {
            const float k = Core::StaticRef<float>(0xF3F1B4);
            const float prevRear = FieldAt<float>(this, 0x10DC);
            FieldAt<float>(this, 0x10DC) = prevRear * k - (fOne - k) * fSteerAngle;
        }
        else
        {
            FieldAt<float>(this, 0x10DC) *= Core::StaticRef<float>(0xF3F1B0);
        }
    }

    if (Core::StaticRef<uint8>(0x10C7F6F) != 0 && Core::Hook::Call<bool>(0x462F90))
        return;

    uint8* pCurDriver = FieldAt<uint8*>(this, 0xFA0);
    const bool bNotMainPad = (pPad != GlobalAddr(0x1102D20));
    if (FieldAt<uint8>(pCurDriver, 0x219) != 0)
    {
        void* pPlayerInfo = FieldAt<void*>(pCurDriver, 0x228);
        if (pPlayerInfo != nullptr && !Core::Hook::CallMethod<bool>(0x8789B0, pPlayerInfo))
            return;
    }

    if (bNotMainPad)
        return;

    if (Core::Hook::CallMethod<int32>(0x9C5570, this) == 0
        && 0.0f <= reinterpret_cast<const float*>(m_pMatrix)[0x28 / 4])
    {
        return;
    }

    FieldAt<uint8>(this, 0xF64) |= 0x80u;
    FieldAt<float>(this, 0x10CC) = fOne;
    FieldAt<float>(this, 0x10C8) = 0.0f;
    Core::Hook::CallMethod<void>(0x9BFAF0, FieldAt<void*>(this, 0xFA0));

    alignas(16) float vel[4]{};
    const float* pVel = CallGetVelocity(this, vel);
    const float speed = std::sqrt(pVel[0] * pVel[0] + pVel[1] * pVel[1] + pVel[2] * pVel[2]);
    const float minSpeed = Core::StaticRef<float>(0xDCB2A0);
    if (speed > minSpeed)
    {
        float targetSpeed = speed - Core::StaticRef<float>(0xEBDF80);
        if (minSpeed > targetSpeed)
            targetSpeed = minSpeed;

        const float scale = targetSpeed / speed;
        alignas(16) float vel2[4]{};
        const float* pVel2 = CallGetVelocity(this, vel2);
        alignas(16) float newVel[4] = { pVel2[0] * scale, pVel2[1] * scale, pVel2[2] * scale, 0.0f };
        Core::Hook::CallMethod<void>(0xA47750, this, newVel);
    }
}

// 0xBFFE10
void __thiscall CAutomobile::BlowUpCar(void* pCulprit, int32 bAddExplosionFlag, int32 bDoExplosion, int32 /*a5*/, int32 nWeaponHashOrReason)
{
    if ((m_nFlags2 & 0x7C00u) == 0xC00u)
        return;

    const uint8* pNetObj = reinterpret_cast<const uint8*>(m_nUnk6C);
    if (pNetObj != nullptr && FieldAt<uint8>(pNetObj, 0x0E) != 0)
    {
        Core::Hook::CallMethod<void>(0x9CA440, this, pCulprit, nWeaponHashOrReason);
        Core::Hook::CallMethod<void>(0x9D4AA0, this, pCulprit);

        uint8* pDmg = reinterpret_cast<uint8*>(this) + 0x1120;
        Core::Hook::CallMethod<void>(0x8AE6E0, pDmg, pCulprit);
        Core::Hook::CallMethod<void>(0x8AECA0, pDmg, pCulprit);

        m_nPhysFlags118 |= 0x10000u;
        FieldAt<uint32>(this, 0x1308) = Core::StaticRef<uint32>(0x11DDE74);

        auto** vtbl = *reinterpret_cast<void***>(this);
        reinterpret_cast<void(__thiscall*)(CAutomobile*, float, int32)>(vtbl[0xF4 / 4])(this, 0.0f, 1);

        m_nFlags2 = (m_nFlags2 & 0xFFFF8FFFu) | 0xC00u;
        Core::Hook::CallMethod<void>(0x9C6710, this);

        FieldAt<uint8>(this, 0x1112) &= 0xFCu;
        m_nVehFlagsF65 &= 0xFEu;
        FieldAt<uint8>(this, 0xF69) &= 0x8Fu;
        FieldAt<uint8>(this, 0xF6A) &= 0xFCu;
        m_nAutoFlags14C4 &= 0xFEu;
        FieldAt<float>(this, 0xF84) = Core::StaticRef<float>(0xEBE004);

        uint8& f64 = FieldAt<uint8>(this, 0xF64);
        if ((f64 & 1u) != 0)
        {
            f64 &= 0xFEu;
            Core::StaticRef<int32>(0x11DC81C) -= 1;
        }
        if ((f64 & 2u) != 0)
        {
            f64 &= 0xFDu;
            Core::StaticRef<int32>(0x11DC820) -= 1;
        }

        Core::Hook::CallMethod<void>(0x910470, GlobalAddr(0x13DD760), this, 0);
        return;
    }

    if ((m_nPhysFlags118 & 0x400u) != 0)
        return;

    if (pCulprit != nullptr)
    {
        const bool isPlayerCulprit =
            ((FieldAt<uint32>(pCulprit, 0x28) & 0x3C0u) == 0xC0u && Core::Hook::CallMethod<bool>(0x454450, pCulprit))
            || (pCulprit == Core::Hook::Call<void*>(0x817F80, 0));
        if (isPlayerCulprit)
        {
            uint8* pPlayerPed = Core::Hook::Call<uint8*>(0x817F40);
            uint8* pPlayerInfo = FieldAt<uint8*>(pPlayerPed, 0x228);
            FieldAt<int32>(pPlayerInfo, 0x540) += 0x14;
        }
    }

    m_nFlags2 = (m_nFlags2 & 0xFFFF8FFFu) | 0xC00u;
    Core::Hook::CallMethod<void>(0xA47990, this, pCulprit);

    m_nPhysFlags118 |= 0x10000u;
    FieldAt<uint32>(this, 0x1308) = Core::StaticRef<uint32>(0x11DDE74);

    auto** vtbl = *reinterpret_cast<void***>(this);
    reinterpret_cast<void(__thiscall*)(CAutomobile*, float, int32)>(vtbl[0xF4 / 4])(this, 0.0f, 0);

    FieldAt<uint16>(this, 0x130E) = 0;

    {
        const float* pPos = reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(m_pMatrix) + 0x30);
        Core::Hook::CallMethod<void>(
            0x833EE0,
            GlobalAddr(0x11DC4B0),
            Core::StaticRef<float>(0xD79274),
            pPos[0], pPos[1], pPos[2]);
    }

    Core::Hook::CallMethod<void>(0x9CA440, this, pCulprit, nWeaponHashOrReason);
    Core::Hook::CallMethod<void>(0x9D4AA0, this, pCulprit);

    uint8* pDmg = reinterpret_cast<uint8*>(this) + 0x1120;
    Core::Hook::CallMethod<void>(0x8AE6E0, pDmg, pCulprit);
    Core::Hook::CallMethod<void>(0x8AECA0, pDmg, pCulprit);
    Core::Hook::CallMethod<void>(0x9C6710, this);

    FieldAt<uint8>(this, 0x1112) &= 0xFCu;
    m_nVehFlagsF65 &= 0xFEu;
    FieldAt<uint8>(this, 0xF69) &= 0x8Fu;
    FieldAt<uint8>(this, 0xF6A) &= 0xFCu;
    m_nAutoFlags14C4 &= 0xFEu;
    FieldAt<float>(this, 0xF84) = Core::StaticRef<float>(0xEBE004);

    uint8& f64 = FieldAt<uint8>(this, 0xF64);
    if ((f64 & 1u) != 0)
    {
        f64 &= 0xFEu;
        Core::StaticRef<int32>(0x11DC81C) -= 1;
    }
    if ((f64 & 2u) != 0)
    {
        f64 &= 0xFDu;
        Core::StaticRef<int32>(0x11DC820) -= 1;
    }

    Core::Hook::Call<void>(0xC80240, this, 0);

    if (bDoExplosion != 0)
    {
        const float* pos30 = reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(m_pMatrix) + 0x30);
        alignas(16) float expPos[4] = { pos30[0], pos30[1], pos30[2], 0.0f };
        Core::Hook::CallMethod<void>(0x8B25A0, pDmg, expPos);

        if (m_pFragInstE14)
        {
            const float* m = reinterpret_cast<const float*>(m_pMatrix);
            uint8* pFragType = Core::Hook::CallMethod<uint8*>(0x51DDD0, m_pFragInstE14);
            uint8* pSubEC = FieldAt<uint8*>(pFragType, 0xEC);
            uint8* pSub80 = FieldAt<uint8*>(pSubEC, 0x80);
            const float* pBound = *reinterpret_cast<const float* const*>(pSub80);
            expPos[2] = pBound[0x28 / 4] * m[0x28 / 4] + m[0x38 / 4] + Core::StaticRef<float>(0xDC9290);
        }

        const float* m = reinterpret_cast<const float*>(m_pMatrix);
        const float dotRight = m[2] * (expPos[2] - m[14]) + m[1] * (expPos[1] - m[13]) + m[0] * (expPos[0] - m[12]);
        const float scale = dotRight * Core::StaticRef<float>(0xDCB2A8);
        expPos[0] -= m[0] * scale;
        expPos[1] -= m[1] * scale;
        expPos[2] -= m[2] * scale;

        const int32 expTag = Core::Hook::CallMethod<bool>(0xC79E90, GlobalAddr(0x1706EB0), this) ? 0x0E : 4;
        const bool bFlag = Core::Hook::CallMethod<bool>(0x9D4120, this, expPos);

        Core::Hook::Call<void>(
            0x9609F0,
            this,
            pCulprit,
            expTag,
            1.0f,
            expPos,
            static_cast<uint32>(bFlag),
            0,
            1u,
            Core::StaticRef<float>(0xEBDED4),
            bAddExplosionFlag,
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

    if (static_cast<int32>(m_nModelIndex) == Core::StaticRef<int32>(0x12307FC)
        && !Core::Hook::Call<bool>(0x462F90))
    {
        for (int32 i = 0; i < 10; ++i)
        {
            const float r1 = static_cast<float>(Core::Hook::Call<int32>(0xD0D21A)) * Core::StaticRef<float>(0xEBE17C);
            const float r2 = static_cast<float>(Core::Hook::Call<int32>(0xD0D21A)) * Core::StaticRef<float>(0xEBE17C);
            const float span = Core::StaticRef<float>(0xEBDF80);
            const float halfSpan = Core::StaticRef<float>(0xD54D94);
            const float* pos30 = reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(m_pMatrix) + 0x30);

            alignas(16) float dropPos[4] = {
                pos30[0] + (r2 * span - halfSpan),
                pos30[1] + (r1 * span - halfSpan),
                pos30[2],
                0.0f
            };

            alignas(16) uint8 isect[0x60]{};
            Core::Hook::CallMethod<void>(0x425360, isect);

            uint32& guard = Core::StaticRef<uint32>(0x16D6990);
            if ((guard & 1u) == 0)
                guard |= 1u;

            const float zOff = Core::StaticRef<float>(0xDB3B60);
            float* pSeg = &Core::StaticRef<float>(0x16D6970);
            pSeg[0] = dropPos[0];
            pSeg[1] = dropPos[1];
            pSeg[2] = dropPos[2] + zOff;
            pSeg[3] = dropPos[3];
            pSeg[4] = dropPos[0];
            pSeg[5] = dropPos[1];
            pSeg[6] = dropPos[2] - zOff;
            pSeg[7] = dropPos[3];

            if (Core::Hook::CallMethod<int32>(0x6A6FC0, Core::StaticRef<void*>(0x1666880), pSeg, isect, 0, 6, -1, 7, 1, 0) != 0)
            {
                dropPos[2] = FieldAt<float>(isect, 0x18);
                const int32 r3 = Core::Hook::Call<int32>(0xD0D21A) & 0xFFFF;
                const int32 delta = static_cast<int32>(
                    static_cast<float>(r3)
                    * Core::StaticRef<float>(0xEBE1D8)
                    * Core::StaticRef<float>(0xDB3E2C));
                Core::Hook::Call<void>(0x937CA0, dropPos, 10 - delta);
            }
        }

        if (pCulprit != nullptr
            && (FieldAt<uint32>(pCulprit, 0x28) & 0x3C0u) == 0xC0u
            && Core::Hook::CallMethod<bool>(0x454450, pCulprit))
        {
            void* pWanted = Core::Hook::CallMethod<void*>(0x4389D0, pCulprit);
            Core::Hook::CallMethod<void>(0x922020, pWanted, reinterpret_cast<const uint8*>(m_pMatrix) + 0x30, 2, 0, 1);
        }
    }

    Core::Hook::CallMethod<void>(0x910470, GlobalAddr(0x13DD760), this, 0);

    alignas(16) float upVec[4] = { 0.0f, 0.0f, Core::StaticRef<float>(0xD50398), 0.0f };
    Core::Hook::CallMethod<void>(
        0xA2A640,
        GlobalAddr(0x164B030),
        this,
        reinterpret_cast<const uint8*>(m_pMatrix) + 0x30,
        upVec,
        0,
        pCulprit,
        3,
        0,
        0,
        Core::StaticRef<float>(0xEBE294),
        1.0f,
        0);
}

// 0xC00680
void __thiscall CAutomobile::ProcessWheelProbes(const void* pMatrix)
{
    if (Core::StaticRef<uint8>(0xF3C2BC) != 0 && !CallIsDummy(this))
    {
        const int32 numWheels = static_cast<int32>(m_nVehUnkFD4);
        uint8* pWheel0 = (numWheels > 0) ? reinterpret_cast<uint8*>(m_nVehUnkFD0) : nullptr;
        if (FieldAt<int16>(pWheel0, 4) > 0)
        {
            for (int32 i = 0; i < static_cast<int32>(m_nVehUnkFD4); ++i)
            {
                uint8* pWheel = reinterpret_cast<uint8*>(m_nVehUnkFD0) + i * 0x170;
                Core::Hook::CallMethod<void>(0xB44120, pWheel, this);
            }
            return;
        }
    }

    uint32& initGuard = Core::StaticRef<uint32>(0x16D6CD0);
    if ((initGuard & 1u) == 0)
        initGuard |= 1u;

    uint8* pIsectBase = &Core::StaticRef<uint8>(0x16D6A90);
    uint8* pSegBase = &Core::StaticRef<uint8>(0x16D69D0);
    void** ppSegs = &Core::StaticRef<void*>(0x16D69AC);
    void** ppIsects = &Core::StaticRef<void*>(0x16D6994);

    if ((initGuard & 2u) == 0)
    {
        initGuard |= 2u;
        InitPhIntersectionArray(pIsectBase, 6);
    }

    for (int32 i = 0; i < static_cast<int32>(m_nVehUnkFD4); ++i)
    {
        ppSegs[i] = pSegBase + i * 0x20;
        ppIsects[i] = pIsectBase + i * 0x60;
        FieldAt<uint32>(pIsectBase + i * 0x60, 0) = 0;
    }

    for (int32 i = 0; i < static_cast<int32>(m_nVehUnkFD4); ++i)
    {
        uint8* pWheel = reinterpret_cast<uint8*>(m_nVehUnkFD0) + i * 0x170;
        Core::Hook::CallMethod<void>(0xB43A60, pWheel, pMatrix, pSegBase + i * 0x20);
    }

    if (CallIsDummy(this) && FieldAt<uint16>(this, 0xE34) == 0xFFFFu)
    {
        auto** vtbl = *reinterpret_cast<void***>(this);
        if (!reinterpret_cast<bool(__thiscall*)(CAutomobile*, int32, int32, int32)>(vtbl[0x134 / 4])(this, 1, 0, 0))
        {
            vtbl = *reinterpret_cast<void***>(this);
            reinterpret_cast<void(__thiscall*)(CAutomobile*)>(vtbl[0xDC / 4])(this);
        }
    }

    if (CallIsDummy(this))
    {
        const uint8* mat = reinterpret_cast<const uint8*>(m_pMatrix);
        const float upZ = FieldAt<float>(mat, 0x28);
        Core::Hook::Call<void>(
            0xCC4460,
            mat + 0x30,
            reinterpret_cast<uint8*>(this) + 0xE24,
            0x0E,
            pIsectBase,
            pSegBase,
            static_cast<int32>(m_nVehUnkFD4),
            upZ);
    }
    else if (Core::StaticRef<uint8>(0xF3F1B8) != 0)
    {
        const float* pm = reinterpret_cast<const float*>(pMatrix);
        alignas(16) float boxCenterWorld[4] = {
            pm[0] * m_vWheelBoxCenter[0] + pm[4] * m_vWheelBoxCenter[1] + pm[8]  * m_vWheelBoxCenter[2] + pm[12],
            pm[1] * m_vWheelBoxCenter[0] + pm[5] * m_vWheelBoxCenter[1] + pm[9]  * m_vWheelBoxCenter[2] + pm[13],
            pm[2] * m_vWheelBoxCenter[0] + pm[6] * m_vWheelBoxCenter[1] + pm[10] * m_vWheelBoxCenter[2] + pm[14],
            0.0f
        };

        alignas(16) float boxMat[16] = {
            pm[0], pm[1], pm[2], 0.0f,
            pm[4], pm[5], pm[6], 0.0f,
            pm[8], pm[9], pm[10], 0.0f,
            m_vWheelBoxHalfExtents[0], m_vWheelBoxHalfExtents[1], m_vWheelBoxHalfExtents[2], m_vWheelBoxHalfExtents[3]
        };

        Core::Hook::CallMethod<void>(
            0x6A70E0,
            Core::StaticRef<void*>(0x1666880),
            static_cast<int32>(m_nVehUnkFD4),
            ppSegs,
            boxCenterWorld,
            m_fWheelBoxRadius,
            boxMat,
            ppIsects,
            m_pFragInstE14,
            0x8E,
            0x4000,
            7,
            0);
    }
    else
    {
        void* pExclude = m_pFragInstE14;
        for (int32 i = 0; i < static_cast<int32>(m_nVehUnkFD4); ++i)
        {
            Core::Hook::CallMethod<int32>(
                0x6A6FC0,
                Core::StaticRef<void*>(0x1666880),
                pSegBase + i * 0x20,
                pIsectBase + i * 0x60,
                pExclude,
                0x8E,
                0x4000,
                7,
                1,
                0);
        }
    }

    for (int32 i = 0; i < static_cast<int32>(m_nVehUnkFD4); ++i)
    {
        uint8* pWheel = reinterpret_cast<uint8*>(m_nVehUnkFD0) + i * 0x170;
        Core::Hook::CallMethod<void>(0xB43BB0, pWheel, this, pMatrix, pIsectBase + i * 0x60);
    }

    if (Core::StaticRef<uint8>(0x11DC82B) != 0 && CallIsDummy(this))
    {
        auto** vtbl = *reinterpret_cast<void***>(this);
        reinterpret_cast<void(__thiscall*)(CAutomobile*, void*)>(vtbl[0x150 / 4])(this, pIsectBase);
    }

    FieldAt<uint8>(this, 0xF66) |= 0x40u;
}

// 0xC00BA0
void __thiscall CAutomobile::InitPhysics()
{
    Core::Hook::CallMethod<void>(0x9D5F00, this);

    void* pSavedMat = m_pMatrix;
    void* pPoolObj = Core::Hook::CallMethod<void*>(0x96D520, Core::StaticRef<void*>(0x1706658));
    uint8* pDummyInst = pPoolObj
        ? Core::Hook::CallMethod<uint8*>(0xC70E60, pPoolObj, 7)
        : nullptr;

    const uint8* pModelInfo = reinterpret_cast<const uint8*>(CModelInfo::ms_modelInfoPtrs[m_nModelIndex]);
    void* pArchetype = FieldAt<void*>(pModelInfo, 4);
    Core::Hook::CallMethod<void>(0x686A20, pDummyInst, pArchetype, pSavedMat);

    m_pDummyPhInst = pDummyInst;
    FieldAt<void*>(pDummyInst, 0x0C) = this;
    Core::Hook::CallMethod<void>(0x686AD0, m_pDummyPhInst, 0x40, 1);
    Core::Hook::CallMethod<void>(0x686AD0, m_pDummyPhInst, 0x100, 1);

    if (Core::StaticRef<uint8>(0xF1D988) != 0)
    {
        void* pColMem = Core::Hook::Call<void*>(0x4011D0, 0x380);
        void* pCollider = pColMem ? Core::Hook::CallMethod<void*>(0x6AC130, pColMem) : nullptr;
        m_pDummyCollider = pCollider;

        void* pDataMem = Core::Hook::Call<void*>(0x4011D0, 0x2C);
        void* pData = pDataMem ? Core::Hook::CallMethod<void*>(0x69AD80, pDataMem, 0) : nullptr;

        auto** vtbl = *reinterpret_cast<void***>(m_pDummyCollider);
        reinterpret_cast<void(__thiscall*)(void*, void*, void*)>(vtbl[1])(m_pDummyCollider, m_pDummyPhInst, pData);

        alignas(16) float vec[4] = { 0.0f, 0.0f, Core::StaticRef<float>(0xD50398), 0.0f };
        Core::Hook::CallMethod<void>(0x6AC4E0, m_pDummyCollider, 3, vec);

        const float fVal = Core::StaticRef<float>(0xF3F1BC);
        vec[0] = fVal;
        vec[1] = fVal;
        vec[2] = Core::StaticRef<float>(0xEBDED4);
        Core::Hook::CallMethod<void>(0x6AC670, m_pDummyCollider, vec);

        Core::Hook::CallMethod<void>(0x69ADF0, pData, m_pDummyCollider);
    }
}

// 0xC00D00
void __thiscall CAutomobile::ProcessVehicleControl()
{
    const uint8* pNetObj = reinterpret_cast<const uint8*>(m_nUnk6C);
    if (pNetObj != nullptr && FieldAt<uint8>(pNetObj, 0x0E) != 0)
        return;

    Core::Hook::Call<void>(0xA27B30, this, 0);
    FieldAt<uint8>(this, 0xF48) &= 0xFAu;

    const int8 idxF60 = FieldAt<int8>(this, 0xF60);
    if (idxF60 >= 0 && Core::StaticRef<uint8[256]>(0x15E3380)[idxF60] == 0)
    {
        Core::Hook::CallMethod<void>(0xA343F0, reinterpret_cast<uint8*>(this) + 0xE24);
        return;
    }

    const uint32 status0 = (m_nFlags2 >> 10) & 0x1Fu;
    if (status0 != 2 && status0 != 3 && status0 != 0 && status0 != 4 && (m_nVehFlagsF6F & 0x20u) != 0)
        ProcessPlayerProximityAlarm();

    {
        alignas(16) float vel[4]{};
        const float* pVel = CallGetVelocity(this, vel);
        const float spdXY = std::sqrt(pVel[0] * pVel[0] + pVel[1] * pVel[1]);
        if (spdXY > Core::StaticRef<float>(0xDC9290))
            FieldAt<uint32>(this, 0xE88) = Core::StaticRef<uint32>(0x11DDE74);
    }

    auto resetHeliControls = [&](bool bDriverDead)
    {
        if (m_nVehicleType != 4)
            return;

        if (bDriverDead && Core::Hook::CallMethod<int32>(0x9C5570, this) == 0)
        {
            FieldAt<float>(this, 0x1F10) = Core::StaticRef<float>(0xDB3B8C);
            const float fVal = Core::StaticRef<float>(0xD79274);
            FieldAt<float>(this, 0x1F08) = fVal;
            FieldAt<float>(this, 0x1F04) = fVal;
            FieldAt<float>(this, 0x1F0C) = fVal;
        }
        else
        {
            FieldAt<float>(this, 0x1F10) = 0.0f;
            FieldAt<float>(this, 0x1F08) = 0.0f;
            FieldAt<float>(this, 0x1F04) = 0.0f;
            FieldAt<float>(this, 0x1F0C) = 0.0f;
        }
    };

    const uint32 status = (m_nFlags2 >> 10) & 0x1Fu;
    switch (status)
    {
    case 0:
    {
        Core::Hook::Call<void>(0xBF37F0, this);
        Core::Hook::Call<void>(0xBEC750, this);
        if (Core::Hook::Call<void*>(0xA26FC0, this) != nullptr)
        {
            UpdateCarAI(this);
            break;
        }

        uint8* pDriver = FieldAt<uint8*>(this, 0xFA0);
        const bool bHasDriver = (pDriver != nullptr);
        const bool bDriverState1 = (pDriver != nullptr && FieldAt<int32>(pDriver, 0xA80) == 1);
        const bool bDriverFlag211 = (pDriver != nullptr && FieldAt<uint8>(pDriver, 0x211) != 0);
        bool bHasTask32E = false;
        if (pDriver != nullptr)
        {
            uint8* pTaskMgr = FieldAt<uint8*>(pDriver, 0x224);
            bHasTask32E = Core::Hook::CallMethod<bool>(0x426910, pTaskMgr + 0x2E0, 0x32E, 0);
        }

        if (!bHasDriver || bDriverState1 || bDriverFlag211)
        {
            FieldAt<float>(this, 0x10C8) = 0.0f;
            resetHeliControls(bDriverFlag211);
        }
        else if (bHasTask32E)
        {
            if (pDriver != nullptr)
            {
                uint8* pTaskMgr = FieldAt<uint8*>(pDriver, 0x224);
                uint8* pTask = Core::Hook::CallMethod<uint8*>(0x9C2FD0, pTaskMgr, 0x32E);
                if (pTask != nullptr && FieldAt<int32>(pTask, 0x24) == 0x1C)
                {
                    FieldAt<float>(this, 0x10D8) = 0.0f;
                    FieldAt<float>(this, 0x10C8) = 0.0f;
                }
            }
            FieldAt<uint8>(this, 0xF64) &= 0x7Fu;
            FieldAt<float>(this, 0x10CC) = 0.0f;
        }
        else
        {
            if (pDriver != nullptr)
                Core::Hook::CallMethod<void*>(0x9BE5D0, pDriver);
            Core::Hook::CallMethod<void>(0x9E6630, this);
            uint8* pDrv2 = FieldAt<uint8*>(this, 0xFA0);
            if (Core::Hook::CallMethod<bool>(0x454450, pDrv2))
            {
                auto** vtbl = *reinterpret_cast<void***>(this);
                reinterpret_cast<void(__thiscall*)(CAutomobile*, void*)>(vtbl[0x158 / 4])(this, pDrv2);
            }
        }
        break;
    }

    case 5:
    {
        UpdateCarAI(this);
        uint8* pDriver = FieldAt<uint8*>(this, 0xFA0);
        const bool bHasDriver = (pDriver != nullptr);
        const bool bDriverState1 = (pDriver != nullptr && FieldAt<int32>(pDriver, 0xA80) == 1);
        const bool bDriverFlag211 = (pDriver != nullptr && FieldAt<uint8>(pDriver, 0x211) != 0);
        if (!bHasDriver || bDriverState1 || bDriverFlag211)
        {
            FieldAt<float>(this, 0x10C8) = 0.0f;
            resetHeliControls(bDriverFlag211);
        }
        break;
    }

    case 1:
    {
        UpdateCarAI(this);
        Core::Hook::Call<void>(0xBF4C10, this);
        Core::Hook::Call<void>(0xBF3440, this);
        Core::Hook::Call<void>(0xBF37F0, this);
        ProcessBlockedCarDialogue();

        if ((FieldAt<uint8>(this, 0xF66) & 8u) != 0)
        {
            FieldAt<uint8>(this, 0xF64) |= 0x80u;
            FieldAt<float>(this, 0x10C8) = 0.0f;
            FieldAt<float>(this, 0x10CC) = Core::StaticRef<float>(0xD5AFD8);
        }
        break;
    }

    case 2:
    {
        FieldAt<uint8>(this, 0xF6C) |= 8u;
        if (m_nVehicleType == 4)
        {
            FieldAt<float>(this, 0x10CC) = Core::StaticRef<float>(0xD50398);
        }
        else if (m_nVehicleType == 5)
        {
            alignas(16) float vel[4]{};
            const float* pVel = CallGetVelocity(this, vel);
            const float speedSq = pVel[0] * pVel[0] + pVel[1] * pVel[1] + pVel[2] * pVel[2];
            if (Core::StaticRef<float>(0xDC9290) > speedSq)
                FieldAt<float>(this, 0x10CC) = Core::StaticRef<float>(0xD50398);
        }

        float fBrake = 0.0f;
        if ((FieldAt<uint8>(this, 0xF67) & 0x40u) != 0)
        {
            fBrake = Core::StaticRef<float>(0xDB3B6C);
        }
        else
        {
            alignas(16) float vel[4]{};
            const float* pVel = CallGetVelocity(this, vel);
            const float speedSq = pVel[0] * pVel[0] + pVel[1] * pVel[1] + pVel[2] * pVel[2];
            if (Core::StaticRef<float>(0xDB3B6C) > speedSq)
                fBrake = Core::StaticRef<float>(0xDCB2A8);
        }

        FieldAt<uint8>(this, 0xF64) &= 0x7Fu;
        uint8 f64 = FieldAt<uint8>(this, 0xF64);
        FieldAt<float>(this, 0x10CC) = fBrake;
        FieldAt<float>(this, 0x10D8) = 0.0f;
        FieldAt<float>(this, 0x10C8) = 0.0f;

        if (!Core::Hook::CallMethod<bool>(0x4D9220, this))
            m_nVehUnk133C = 0;

        if ((FieldAt<uint8>(this, 0xF66) & 8u) != 0)
        {
            FieldAt<float>(this, 0x10C8) = 0.0f;
            FieldAt<uint8>(this, 0xF64) = f64 | 0x80u;
            FieldAt<float>(this, 0x10CC) = Core::StaticRef<float>(0xD50398);
        }
        break;
    }

    case 4:
    {
        alignas(16) float vel[4]{};
        const float* pVel = CallGetVelocity(this, vel);
        const float speedSq = pVel[0] * pVel[0] + pVel[1] * pVel[1] + pVel[2] * pVel[2];
        bool bApplyHandBrake = false;
        if (Core::StaticRef<float>(0xDAFA18) > speedSq)
        {
            bApplyHandBrake = true;
        }
        else if (uint8* pDriver = FieldAt<uint8*>(this, 0xFA0))
        {
            if (FieldAt<uint8>(pDriver, 0x219) != 0)
            {
                if (FieldAt<int32>(pDriver, 0xA80) == 1)
                {
                    bApplyHandBrake = true;
                }
                else
                {
                    uint8* pTaskList = FieldAt<uint8*>(pDriver, 0x224) + 0x2E0;
                    if (Core::Hook::CallMethod<bool>(0x426910, pTaskList, 0x337, 0)
                        || Core::Hook::CallMethod<bool>(0x426910, pTaskList, 0x339, 0)
                        || Core::Hook::CallMethod<bool>(0x426910, pTaskList, 0x329, 0))
                    {
                        bApplyHandBrake = true;
                    }
                }
            }
        }

        if (bApplyHandBrake)
        {
            FieldAt<float>(this, 0x10CC) = Core::StaticRef<float>(0xD50398);
            FieldAt<float>(this, 0x10C8) = 0.0f;
            FieldAt<uint8>(this, 0xF64) |= 0x80u;
        }
        else
        {
            FieldAt<uint8>(this, 0xF64) &= 0x7Fu;
            FieldAt<float>(this, 0x10CC) = 0.0f;
        }

        FieldAt<float>(this, 0x10D8) = 0.0f;
        FieldAt<float>(this, 0x10C8) = 0.0f;
        if (!Core::Hook::CallMethod<bool>(0x4D9220, this))
            m_nVehUnk133C = 0;
        break;
    }

    case 3:
    {
        FieldAt<float>(this, 0x10CC) = Core::StaticRef<float>(0xDCE034);
        FieldAt<uint8>(this, 0xF64) |= 0x80u;
        FieldAt<float>(this, 0x10D8) = 0.0f;
        FieldAt<float>(this, 0x10C8) = 0.0f;
        if (!Core::Hook::CallMethod<bool>(0x4D9220, this))
            m_nVehUnk133C = 0;
        break;
    }

    default:
        break;
    }

    Core::Hook::CallMethod<void>(0x90A9B0, this);
    Core::Hook::CallMethod<void>(0xA343F0, reinterpret_cast<uint8*>(this) + 0xE24);
}

// 0xC012E0
int32 __thiscall CAutomobile::ProcessPhysics(float fTimeStep, bool bCheckWheelCollision, int32 nTimeSlice)
{
    if (!m_pPhysicsInst || FieldAt<uint16>(m_pPhysicsInst, 8) == 0xFFFFu)
        return 1;

    for (int32 i = 0; i < static_cast<int32>(m_nVehUnkFD4); ++i)
    {
        uint8* pWheel = reinterpret_cast<uint8*>(m_nVehUnkFD0) + i * 0x170;
        if ((FieldAt<uint8>(pWheel, 0x164) & 1u) != 0
            && FieldAt<uint32>(pWheel, 0xD0) != 0
            && bCheckWheelCollision)
        {
            return 0;
        }
    }

    Core::Hook::CallMethod<void>(0x9D3A10, this, fTimeStep);

    const uint8 unkGlobal = Core::StaticRef<uint8>(0x16D6CD4);
    if (unkGlobal > 0u)
        FieldAt<uint8>(this, 0x63) = unkGlobal;

    float fDriveForce = 0.0f;
    if ((FieldAt<uint8>(this, 0xF64) & 8u) != 0
        && (FieldAt<uint32>(FieldAt<const uint8*>(this, 0xE18), 0xEC) & 0x6000000u) == 0)
    {
        float wheelSpeeds[10]{};
        int32 numDriven = 0;
        int32 numDrivenOnGround = 0;
        const float z0 = Core::StaticRef<float>(0xEBDED0);

        for (int32 i = 0; i < static_cast<int32>(m_nVehUnkFD4); ++i)
        {
            uint8* pWheel = reinterpret_cast<uint8*>(m_nVehUnkFD0) + i * 0x170;
            if (((FieldAt<uint32>(pWheel, 0x164) >> 15) & 1u) != 0)
            {
                wheelSpeeds[numDriven++] = z0 - (FieldAt<float>(pWheel, 0x80) * FieldAt<float>(pWheel, 8));
                if ((FieldAt<uint8>(pWheel, 0x164) & 1u) != 0)
                    ++numDrivenOnGround;
            }
        }

        fDriveForce = Core::Hook::CallMethod<float>(
            0xC7F9D0,
            reinterpret_cast<uint8*>(this) + 0x10E0,
            this,
            wheelSpeeds,
            numDriven,
            numDrivenOnGround,
            fTimeStep);
    }

    for (int32 i = 0; i < static_cast<int32>(m_nVehUnkFDC); ++i)
    {
        uint8* pDoor = FieldAt<uint8*>(this, 0xFD8) + i * 0x34;
        Core::Hook::CallMethod<void>(0xA5F390, pDoor, this, fTimeStep, nTimeSlice);
    }

    if (Core::Hook::CallMethod<bool>(0x9C9BA0, this))
    {
        for (int32 i = 0; i < static_cast<int32>(m_nVehUnkFD4); ++i)
        {
            uint8* pWheel = reinterpret_cast<uint8*>(m_nVehUnkFD0) + i * 0x170;
            Core::Hook::CallMethod<void>(0xB42A70, pWheel, FieldAt<float>(this, 0x10D8));

            const float fBrake = FieldAt<float>(this, 0x10CC) * FieldAt<float>(FieldAt<const uint8*>(this, 0xE18), 0x74);
            Core::Hook::CallMethod<void>(0xB42B20, pWheel, fBrake, FieldAt<float>(this, 0x10C8), 0.0f);
            Core::Hook::CallMethod<void>(0xB42BE0, pWheel, fDriveForce);

            if ((FieldAt<uint8>(this, 0xF64) & 0x80u) != 0)
                Core::Hook::CallMethod<void>(0xB42C50, pWheel, FieldAt<float>(FieldAt<const uint8*>(this, 0xE18), 0x80));

            Core::Hook::CallMethod<void>(0xB44DD0, pWheel, this, fTimeStep);

            FieldAt<float>(this, 0x10A8) = 0.0f;
            FieldAt<float>(this, 0x10A4) = 0.0f;
            FieldAt<float>(this, 0x10A0) = 0.0f;
            FieldAt<float>(this, 0x10B8) = 0.0f;
            FieldAt<float>(this, 0x10B4) = 0.0f;
            FieldAt<float>(this, 0x10B0) = 0.0f;
        }
        return 1;
    }

    if ((m_nPhysFlags118 & 0x80000u) != 0)
    {
        auto isRemoteSyncedFlag8 = [&]() -> bool
        {
            void* pNetObj = reinterpret_cast<void*>(m_nUnk6C);
            return pNetObj != nullptr
                && FieldAt<uint8>(pNetObj, 0x0E) != 0
                && Core::Hook::CallMethod<bool>(0x49F430, pNetObj, 8);
        };

        uint8* pBuoyancy = reinterpret_cast<uint8*>(this) + 0x124;
        if ((m_nFlags & 0x20000000u) == 0)
        {
            if (!isRemoteSyncedFlag8())
            {
                m_nPhysFlags118 &= 0xFFFFFFFEu;
                FieldAt<uint8>(this, 0xF67) &= 0xF7u;
            }
            Core::Hook::CallMethod<void>(0xC6D7C0, pBuoyancy);
            FieldAt<float>(pBuoyancy, 0) = m_fAutoUnk1500;
            m_fWaterSubmergeDepth = 0.0f;
        }
        else
        {
            float fOutSubmerge = 0.0f;
            const bool bLastSlice = (nTimeSlice == Core::StaticRef<int32>(0xF36DFC) - 1);
            const uint32 bInWater = Core::Hook::CallMethod<uint32>(
                0xC6F480,
                pBuoyancy,
                this,
                fTimeStep,
                0,
                static_cast<uint32>(bLastSlice),
                &fOutSubmerge,
                0);

            m_nPhysFlags118 ^= (bInWater ^ m_nPhysFlags118) & 1u;

            if (!isRemoteSyncedFlag8())
                FieldAt<uint8>(this, 0xF67) &= 0xF7u;

            const bool bOverThresh =
                (fOutSubmerge > Core::StaticRef<float>(0xD69834)
                    && Core::Hook::CallMethod<int32>(0x9C5570, this) < static_cast<int32>(m_nVehUnkFD4)
                    && (m_nAutoFlags14C4 & 0x80u) != 0)
                || (m_fWaterSubmergeDepth > Core::StaticRef<float>(0xDB3B44));

            if (bOverThresh)
            {
                m_fWaterSubmergeDepth += fTimeStep;
                if (m_fWaterSubmergeDepth > Core::StaticRef<float>(0xDB3B44))
                {
                    if (!isRemoteSyncedFlag8())
                        FieldAt<uint8>(this, 0xF67) |= 8u;

                    float newBuoy = FieldAt<float>(pBuoyancy, 0) - Core::StaticRef<float>(0xEBE4AC);
                    const float minBuoy = m_fAutoUnk1500 * Core::StaticRef<float>(0xDB3B6C);
                    FieldAt<float>(pBuoyancy, 0) = (minBuoy > newBuoy) ? minBuoy : newBuoy;

                    if ((FieldAt<uint8>(this, 0xF64) & 8u) != 0)
                        Core::Hook::CallMethod<void>(0x9C6710, this);

                    if ((FieldAt<uint8>(this, 0xF6E) & 0x20u) != 0)
                    {
                        uint8& f69 = FieldAt<uint8>(this, 0xF69);
                        if ((f69 & 0x10u) != 0 && (f69 & 0x20u) == 0)
                            f69 = (f69 & 0x9Fu) | 0x10u;
                    }

                    if (Core::StaticRef<float>(0xD81E78) > reinterpret_cast<const float*>(m_pMatrix)[0x38 / 4])
                    {
                        auto** vtbl = *reinterpret_cast<void***>(this);
                        reinterpret_cast<void(__thiscall*)(CAutomobile*)>(vtbl[0xDC / 4])(this);
                    }
                }
            }

            if ((m_nPhysFlags118 & 1u) == 0)
            {
                FieldAt<float>(pBuoyancy, 0) = m_fAutoUnk1500;
                m_fWaterSubmergeDepth = 0.0f;
            }
        }

        m_nPhysFlags118 ^= ((m_nPhysFlags118 << 2) ^ m_nPhysFlags118) & 4u;
    }

    if (m_nVehicleType == 0)
    {
        float baseMass = FieldAt<float>(FieldAt<const uint8*>(this, 0xE18), 0x14);
        float effMass = baseMass;
        if ((m_nVehFlagsF70 & 0x20u) != 0)
        {
            if (Core::Hook::Call<bool>(0x462F90))
            {
                baseMass = FieldAt<float>(FieldAt<const uint8*>(this, 0xE18), 0x14);
                effMass = baseMass * Core::StaticRef<float>(0xDB3B78);
            }
            else
            {
                baseMass = FieldAt<float>(FieldAt<const uint8*>(this, 0xE18), 0x14);
                effMass = baseMass * Core::StaticRef<float>(0xDB3B5C);
            }
        }

        if (uint8* pDriver = FieldAt<uint8*>(this, 0xFA0))
        {
            if (FieldAt<uint8>(pDriver, 0x219) != 0)
            {
                if (uint8* pPlayerInfo = FieldAt<uint8*>(pDriver, 0x228))
                {
                    const float mult = FieldAt<float>(pPlayerInfo, 0x4CC);
                    if (mult > 0.0f)
                    {
                        const float scaled = mult * baseMass;
                        if (scaled > effMass)
                            effMass = scaled;
                    }
                }
            }
        }

        uint8* pFragSub4 = FieldAt<uint8*>(m_pFragInstE14, 4);
        FieldAt<float>(pFragSub4, 0x70) = effMass;
        FieldAt<float>(pFragSub4, 0x74) = effMass;
        FieldAt<float>(pFragSub4, 0x78) = effMass;
        FieldAt<uint8>(pFragSub4, 0xB2) = 1;

        if (m_pDummyPhInst)
        {
            uint8* pDummySub4 = FieldAt<uint8*>(m_pDummyPhInst, 4);
            FieldAt<float>(pDummySub4, 0x70) = effMass;
            FieldAt<float>(pDummySub4, 0x74) = effMass;
            FieldAt<float>(pDummySub4, 0x78) = effMass;
            FieldAt<uint8>(pDummySub4, 0xB2) = 1;
        }
    }

    {
        auto** vtbl = *reinterpret_cast<void***>(this);
        reinterpret_cast<void(__thiscall*)(CAutomobile*, float)>(vtbl[0x1C4 / 4])(this, fTimeStep);
    }

    if ((m_nFlags2 & 0x7C00u) == 0 && m_nVehicleType == 0)
        ProcessAirControlAndRollover(fTimeStep);

    float fWheelSteer = FieldAt<float>(this, 0x10D8);
    {
        alignas(16) float vel1[4]{};
        const float* pVel1 = CallGetVelocity(this, vel1);
        const float* m1 = reinterpret_cast<const float*>(m_pMatrix);
        const float fwdSpeed = pVel1[2] * m1[6] + pVel1[1] * m1[5] + m1[4] * pVel1[0];

        alignas(16) float vel2[4]{};
        const float* pVel2 = CallGetVelocity(this, vel2);
        const float* m2 = reinterpret_cast<const float*>(m_pMatrix);
        const float rightSpeed = m2[2] * pVel2[2] + m2[1] * pVel2[1] + m2[0] * pVel2[0];

        if (void* pDriver = FieldAt<void*>(this, 0xFA0))
        {
            if (CallIsDummy(pDriver))
            {
                const float fThresh3 = Core::StaticRef<float>(0xDB3B44);
                const float fOne = Core::StaticRef<float>(0xD50398);
                if (fwdSpeed > fThresh3)
                {
                    const float absFwd = (0.0f > fwdSpeed)
                        ? (Core::StaticRef<float>(0xEBDED0) - fwdSpeed)
                        : fwdSpeed;
                    if (!(absFwd * Core::StaticRef<float>(0xDB3B8C) > rightSpeed * fWheelSteer))
                    {
                        const float denom = (fwdSpeed - fThresh3) * Core::StaticRef<float>(0xDC9290) + fOne;
                        fWheelSteer /= denom;
                    }
                }

                if (fwdSpeed > fOne)
                {
                    const float negRight = Core::StaticRef<float>(0xEBDED0) - rightSpeed;
                    float fSlipAngle = Call_D123AC_Xmm2(static_cast<double>(negRight), static_cast<double>(fwdSpeed));
                    const float minSlip = Core::StaticRef<float>(0xDB3E30);
                    const float maxSlip = Core::StaticRef<float>(0xDB3B88);
                    if (minSlip > fSlipAngle)
                        fSlipAngle = minSlip;
                    else if (fSlipAngle > maxSlip)
                        fSlipAngle = maxSlip;

                    const float maxLock = FieldAt<float>(FieldAt<const uint8*>(this, 0xE18), 0x84);
                    const float minLock = Core::StaticRef<float>(0xEBDED0) - maxLock;
                    const float combined = fSlipAngle + fWheelSteer;
                    if (minLock > combined)
                        fWheelSteer = minLock;
                    else if (combined > maxLock)
                        fWheelSteer = maxLock;
                    else
                        fWheelSteer = combined;
                }
            }
        }
    }

    const uint32 clearMask = (nTimeSlice == 0) ? 0x201003C0u : 0x001003C0u;
    const uint32 vehFlagsFE0 = FieldAt<uint32>(this, 0xFE0);
    uint32 setMask = 0;
    if ((vehFlagsFE0 & 0x10001u) != 0)
    {
        setMask = 0x100000u;
    }
    else if (((vehFlagsFE0 >> 17) & 1u) != 0)
    {
        setMask = 0x200000u;
    }
    else if ((m_nFlags2 & 0x7C00u) == 0x400u)
    {
        setMask = 0x100000u;
    }

    if ((vehFlagsFE0 & 0x40002u) != 0)  setMask |= 0x40u;
    if ((vehFlagsFE0 & 0x80004u) != 0)  setMask |= 0x80u;
    if ((vehFlagsFE0 & 0x100008u) != 0) setMask |= 0x100u;
    if ((vehFlagsFE0 & 0x200010u) != 0) setMask |= 0x200u;

    float speedSq = 0.0f;
    {
        alignas(16) float vel[4]{};
        const float* pVel = CallGetVelocity(this, vel);
        speedSq = pVel[0] * pVel[0] + pVel[1] * pVel[1] + pVel[2] * pVel[2];
    }

    for (int32 i = 0; i < static_cast<int32>(m_nVehUnkFD4); ++i)
    {
        uint8* pWheel = reinterpret_cast<uint8*>(m_nVehUnkFD0) + i * 0x170;
        Core::Hook::CallMethod<void>(0xB42A70, pWheel, fWheelSteer);

        const float fBrake = FieldAt<float>(this, 0x10CC) * FieldAt<float>(FieldAt<const uint8*>(this, 0xE18), 0x74);
        Core::Hook::CallMethod<void>(0xB42B20, pWheel, fBrake, FieldAt<float>(this, 0x10C8), speedSq);
        Core::Hook::CallMethod<void>(0xB42BE0, pWheel, fDriveForce);

        FieldAt<uint32>(pWheel, 0x164) = (FieldAt<uint32>(pWheel, 0x164) & ~clearMask) | setMask;
        Core::Hook::CallMethod<void>(0xB42D40, pWheel);

        if ((FieldAt<uint8>(this, 0xF64) & 0x80u) != 0)
            Core::Hook::CallMethod<void>(0xB42C50, pWheel, FieldAt<float>(FieldAt<const uint8*>(this, 0xE18), 0x80));
    }

    if ((FieldAt<uint8>(this, 0xF66) & 0x40u) == 0)
    {
        auto** vtbl = *reinterpret_cast<void***>(this);
        reinterpret_cast<void(__thiscall*)(CAutomobile*, void*)>(vtbl[0xE8 / 4])(this, m_pMatrix);
    }

    if (uint8* pCollider = Core::Hook::CallMethod<uint8*>(0x9E7080, this))
    {
        const int32 colType = FieldAt<int32>(pCollider, 0x14);
        const uint32 flagBit = (colType == 1 || colType == 3) ? 0x20u : 0x10u;
        Core::Hook::CallMethod<void>(0x686AD0, FieldAt<void*>(pCollider, 0x10), flagBit, 1);

        uint8* pTrans = reinterpret_cast<uint8*>(this) + 0x10E0;
        const float fTorque = Core::Hook::CallMethod<float>(0xC7E5A0, pTrans, this);

        alignas(16) uint8 scratchBuf[0x100]{};
        const int32 numWheels1 = static_cast<int32>(m_nVehUnkFD4);
        void* pWheels1 = (numWheels1 > 0) ? reinterpret_cast<void*>(m_nVehUnkFD0) : nullptr;
        const int32 nGear1 = static_cast<int32>(FieldAt<int16>(pTrans, 0));

        Core::Hook::Call<void>(
            0xB4C7A0,
            pCollider,
            reinterpret_cast<uint8*>(this) + 0x10A0,
            reinterpret_cast<uint8*>(this) + 0x10B0,
            scratchBuf,
            pWheels1,
            numWheels1,
            fTorque,
            nGear1,
            fTimeStep);

        const int32 numWheels2 = static_cast<int32>(m_nVehUnkFD4);
        void* pWheels2 = (numWheels2 > 0) ? reinterpret_cast<void*>(m_nVehUnkFD0) : nullptr;
        const int32 nGear2 = static_cast<int32>(FieldAt<int16>(pTrans, 0));
        void* pCollider2 = Core::Hook::CallMethod<void*>(0x9E7080, this);

        Core::Hook::Call<void>(
            0xB497D0,
            pCollider2,
            scratchBuf,
            pWheels2,
            numWheels2,
            fTorque,
            nGear2,
            fTimeStep,
            0);
    }

    for (int32 i = 0; i < static_cast<int32>(m_nVehUnkFD4); ++i)
    {
        uint8* pWheel = reinterpret_cast<uint8*>(m_nVehUnkFD0) + i * 0x170;
        if (FieldAt<int16>(pWheel, 4) > -1 && !CallIsDummy(this))
            Core::Hook::CallMethod<void>(0xB44880, pWheel, this, fTimeStep);
    }

    if (uint8* pSub64 = FieldAt<uint8*>(m_pFragInstE14, 0x64))
    {
        if (FieldAt<uint32>(pSub64, 0x174) == 0)
        {
            uint8* pBound = FieldAt<uint8*>(pSub64, 0xE4);
            const float oldRadius = FieldAt<float>(pBound, 8);
            Core::Hook::CallMethod<void>(0x688F70, pBound, 1);

            const uint32 instIdx = static_cast<uint32>(FieldAt<uint16>(m_pFragInstE14, 8));
            if (oldRadius == FieldAt<float>(pBound, 8))
                Core::Hook::CallMethod<void>(0x6A3960, Core::StaticRef<void*>(0x1666880), instIdx, 0);
            else
                Core::Hook::CallMethod<void>(0x6A4470, Core::StaticRef<void*>(0x1666880), instIdx, oldRadius, 0);
        }
    }

    if (Core::StaticRef<uint8>(0x11DC82C) != 0 && CallIsDummy(this))
    {
        alignas(16) float outPos[4]{};
        float outRadius = 0.0f;
        float outUnk = 0.0f;
        if (Core::Hook::Call<bool>(0xCC4130, this, outPos, &outRadius, &outUnk, 1))
        {
            if (m_pDummyConstraint)
            {
                Core::Hook::CallMethod<void>(0x6F9FC0, m_pDummyConstraint, outPos);
                FieldAt<float>(m_pDummyConstraint, 0x90) = outRadius;
            }
            else
            {
                uint8* pSim = Core::StaticRef<uint8*>(0x1666884);
                uint8* pConstraint = Core::Hook::CallMethod<uint8*>(
                    0x6B6800,
                    FieldAt<void*>(pSim, 8),
                    outPos,
                    m_pDummyPhInst,
                    0,
                    0.0f,
                    1,
                    0);
                m_pDummyConstraint = pConstraint;
                FieldAt<float>(pConstraint, 0x90) = outRadius;
                Core::Hook::CallMethod<void>(0x686AD0, m_pDummyPhInst, 0x2000, 1);
            }
        }
        else
        {
            const uint8* pNet = reinterpret_cast<const uint8*>(m_nUnk6C);
            const bool bRemoteClone = (pNet != nullptr && FieldAt<uint8>(pNet, 0x0E) != 0);
            if (!bRemoteClone && !Core::Hook::Call<bool>(0x4E33C0, reinterpret_cast<const uint8*>(m_pMatrix) + 0x30))
                m_nFlags |= 8u;
        }
    }
    else if (m_pDummyConstraint)
    {
        uint8* pSim = Core::StaticRef<uint8*>(0x1666884);
        Core::Hook::CallMethod<void>(0x6B66F0, FieldAt<void*>(pSim, 8), m_pDummyConstraint);
        m_pDummyConstraint = nullptr;
    }

    FieldAt<uint8>(this, 0xF66) &= 0xBFu;
    FieldAt<uint8>(this, 0xF67) &= 0xBFu;
    FieldAt<float>(this, 0x10A8) = 0.0f;
    FieldAt<float>(this, 0x10A4) = 0.0f;
    FieldAt<float>(this, 0x10A0) = 0.0f;
    FieldAt<float>(this, 0x10B8) = 0.0f;
    FieldAt<float>(this, 0x10B4) = 0.0f;
    FieldAt<float>(this, 0x10B0) = 0.0f;
    return 1;
}

// 0xC01FE0
bool __cdecl CAutomobile::PlaceOnRoadProperly(
    CAutomobile* pAuto,
    float* pMat,
    int32 modelIndex,
    void* pExcludeInst,
    bool bUseRoadNodes,
    const uint32* pNodeAddresses,
    int32 numNodes,
    float fProbeUp,
    float fProbeDown,
    bool bFlag24)
{
    const uint8* pModelInfo = reinterpret_cast<const uint8*>(CModelInfo::ms_modelInfoPtrs[modelIndex]);
    const uint8* pDrawable = FieldAt<const uint8*>(pModelInfo, 8);
    const uint8* pSkelData = FieldAt<const uint8*>(pDrawable, 0xB4);

    if (0.0f > pMat[10])
    {
        const float z0 = Core::StaticRef<float>(0xEBDED0);
        pMat[0] = z0 - pMat[0];
        pMat[1] = z0 - pMat[1];
        pMat[2] = z0 - pMat[2];
        pMat[3] = 0.0f;
        pMat[8] = z0 - pMat[8];
        pMat[9] = z0 - pMat[9];
        pMat[10] = z0 - pMat[10];
        pMat[11] = 0.0f;
    }

    if (bUseRoadNodes && numNodes > 0)
    {
        auto** pAreas = &Core::StaticRef<void*>(0x1640B64);
        for (int32 i = 0; i < numNodes; ++i)
        {
            const uint32 nodeAddr = pNodeAddresses[i];
            const uint8* pArea = reinterpret_cast<const uint8*>(pAreas[nodeAddr & 0xFFFFu]);
            const uint32 nodeOff = (nodeAddr >> 16) << 5;
            if ((pArea[nodeOff + 0x1D] & 0x80u) != 0)
            {
                bUseRoadNodes = false;
                if (!Core::Hook::Call<bool>(0x4E33C0, &pMat[12]))
                    return false;
                break;
            }
        }
    }

    float fFrontZOff = 0.0f;
    float fRearZOff = 0.0f;
    Core::Hook::Call<void>(0x9C5630, modelIndex, &fFrontZOff, &fRearZOff, static_cast<uint32>(bFlag24));

    const float gx = Core::StaticRef<float>(0x108A330);
    const float gy = Core::StaticRef<float>(0x108A334);
    const float gz = Core::StaticRef<float>(0x108A338);

    if (!bUseRoadNodes)
    {
        alignas(16) uint8 roadIsects[8 * 0x60]{};
        InitPhIntersectionArray(roadIsects, 8);

        alignas(16) float startPos[4] = {
            pMat[12] + gx * fProbeUp,
            pMat[13] + gy * fProbeUp,
            pMat[14] + gz * fProbeUp,
            0.0f
        };
        alignas(16) float endPos[4] = {
            pMat[12] - gx * fProbeDown,
            pMat[13] - gy * fProbeDown,
            pMat[14] - gz * fProbeDown,
            0.0f
        };

        Core::Hook::Call<void>(0x991D00, startPos, endPos, 0, roadIsects, 6, 8, 4);

        float bestDist = Core::StaticRef<float>(0xEBE080);
        const float z0 = Core::StaticRef<float>(0xEBDED0);
        int32 bestIdx = -1;
        for (int32 i = 0; i < 8; ++i)
        {
            const uint8* pIs = roadIsects + i * 0x60;
            if (FieldAt<uint32>(pIs, 0) == 0)
                continue;
            const float dz = FieldAt<float>(pIs, 0x18) - pMat[14];
            const float absDz = (0.0f > dz) ? (z0 - dz) : dz;
            if (bestDist > absDz)
            {
                bestDist = absDz;
                bestIdx = i;
            }
        }

        if (bestIdx > -1)
        {
            pMat[14] = (fFrontZOff + fRearZOff) * Core::StaticRef<float>(0xDB3B6C)
                + FieldAt<float>(roadIsects + bestIdx * 0x60, 0x18);
        }
    }

    const uint8* pBonesBase = *reinterpret_cast<const uint8* const*>(FieldAt<const uint8*>(pSkelData, 0x0C));
    const int32* pBoneMap = FieldAt<const int32*>(pModelInfo, 0xCC);

    const int32 wheelIds[4] = { 9, 0x0D, 0x0A, 0x0E };
    alignas(16) float wheelLocal[4][4]{};

    {
        const int32 b0 = pBoneMap[0x24 / 4];
        const float* p0 = reinterpret_cast<const float*>(pBonesBase + b0 * 0xE0 + 0x20);
        wheelLocal[0][0] = p0[0];
        wheelLocal[0][1] = p0[1];
        wheelLocal[0][2] = p0[2];
        wheelLocal[0][3] = p0[3];
    }

    auto loadWheelPos = [&](int32 dstIdx, int32 mapOff)
    {
        const int32 bIdx = pBoneMap[mapOff / 4];
        if (bIdx > -1)
        {
            const float* p = reinterpret_cast<const float*>(pBonesBase + bIdx * 0xE0 + 0x20);
            wheelLocal[dstIdx][0] = p[0];
            wheelLocal[dstIdx][1] = p[1];
            wheelLocal[dstIdx][2] = p[2];
            wheelLocal[dstIdx][3] = p[3];
        }
        else
        {
            wheelLocal[dstIdx][0] = wheelLocal[0][0];
            wheelLocal[dstIdx][1] = wheelLocal[0][1];
            wheelLocal[dstIdx][2] = wheelLocal[0][2];
            wheelLocal[dstIdx][3] = wheelLocal[0][3];
        }
    };

    loadWheelPos(1, 0x34);
    loadWheelPos(2, 0x28);
    loadWheelPos(3, 0x38);

    const float avgWheelY = (wheelLocal[3][1] + wheelLocal[2][1] + wheelLocal[1][1] + wheelLocal[0][1])
        * Core::StaticRef<float>(0xD50964);

    alignas(16) uint8 wheelIsects[4 * 0x60]{};
    InitPhIntersectionArray(wheelIsects, 4);

    if (bUseRoadNodes)
    {
        alignas(16) float segments[4][8]{};
        const float upX = gx * fProbeUp,   upY = gy * fProbeUp,   upZ = gz * fProbeUp;
        const float dnX = gx * fProbeDown, dnY = gy * fProbeDown, dnZ = gz * fProbeDown;

        for (int32 i = 0; i < 4; ++i)
        {
            const float lx = wheelLocal[i][0];
            const float ly = wheelLocal[i][1];
            const float lz = wheelLocal[i][2];

            const float wx = ly * pMat[4] + lz * pMat[8]  + lx * pMat[0] + pMat[12];
            const float wy = ly * pMat[5] + lz * pMat[9]  + lx * pMat[1] + pMat[13];
            const float wz = ly * pMat[6] + lz * pMat[10] + lx * pMat[2] + pMat[14];

            segments[i][0] = wx + upX;
            segments[i][1] = wy + upY;
            segments[i][2] = wz + upZ;
            segments[i][3] = 0.0f;
            segments[i][4] = wx - dnX;
            segments[i][5] = wy - dnY;
            segments[i][6] = wz - dnZ;
            segments[i][7] = 0.0f;
        }

        Core::Hook::Call<void>(0xCC4460, &pMat[12], pNodeAddresses, numNodes, wheelIsects, segments, 4, 1.0f);
    }
    else
    {
        const float z0 = Core::StaticRef<float>(0xEBDED0);
        float maxAbsY = 0.0f;
        for (int32 i = 0; i < 4; ++i)
        {
            const float ay = (0.0f > wheelLocal[i][1]) ? (z0 - wheelLocal[i][1]) : wheelLocal[i][1];
            if (ay >= maxAbsY)
                maxAbsY = ay;
        }

        const float dx = gx * maxAbsY;
        const float dy = gy * maxAbsY;
        const float dz = gz * maxAbsY;

        for (int32 i = 0; i < 4; ++i)
        {
            const float sx = wheelLocal[i][0] + dx;
            const float sy = wheelLocal[i][1] + dy;
            const float sz = wheelLocal[i][2] + dz;

            const float ex = wheelLocal[i][0] - dx;
            const float ey = wheelLocal[i][1] - dy;
            const float ez = wheelLocal[i][2] - dz;

            alignas(16) float seg[8] = {
                sx * pMat[0] + sy * pMat[4] + sz * pMat[8]  + pMat[12],
                sx * pMat[1] + sy * pMat[5] + sz * pMat[9]  + pMat[13],
                sx * pMat[2] + sy * pMat[6] + sz * pMat[10] + pMat[14],
                0.0f,
                ex * pMat[0] + ey * pMat[4] + ez * pMat[8]  + pMat[12],
                ex * pMat[1] + ey * pMat[5] + ez * pMat[9]  + pMat[13],
                ex * pMat[2] + ey * pMat[6] + ez * pMat[10] + pMat[14],
                0.0f
            };

            Core::Hook::CallMethod<int32>(
                0x6A6FC0,
                Core::StaticRef<void*>(0x1666880),
                seg,
                wheelIsects + i * 0x60,
                pExcludeInst,
                6,
                -1,
                7,
                1,
                0);
        }
    }

    alignas(16) float pts[4][4]{};
    for (int32 i = 0; i < 4; ++i)
    {
        const bool isFront = (i == 0 || i == 2);
        const uint8* pIs = wheelIsects + i * 0x60;
        if (FieldAt<uint32>(pIs, 0) != 0)
        {
            pts[i][0] = FieldAt<float>(pIs, 0x10);
            pts[i][1] = FieldAt<float>(pIs, 0x14);
            pts[i][2] = FieldAt<float>(pIs, 0x18);
        }
        else
        {
            const float lx = wheelLocal[i][0];
            const float ly = wheelLocal[i][1];
            const float lz = wheelLocal[i][2] - (isFront ? FieldAt<float>(pModelInfo, 0x74) : FieldAt<float>(pModelInfo, 0x78));
            pts[i][0] = ly * pMat[4] + lz * pMat[8]  + lx * pMat[0] + pMat[12];
            pts[i][1] = ly * pMat[5] + lz * pMat[9]  + lx * pMat[1] + pMat[13];
            pts[i][2] = ly * pMat[6] + lz * pMat[10] + lx * pMat[2] + pMat[14];
            pts[i][3] = 0.0f;
        }

        const float zOff = isFront ? fFrontZOff : fRearZOff;
        pts[i][0] += gx * zOff;
        pts[i][1] += gy * zOff;
        pts[i][2] += gz * zOff;
    }

    // Reconstruct orthonormal basis from the 4 contact points
    {
        // Forward = (pts[0] + pts[2]) - (pts[1] + pts[3])
        float fx = (pts[2][0] + pts[0][0]) - (pts[1][0] + pts[3][0]);
        float fy = (pts[0][1] + pts[2][1]) - (pts[1][1] + pts[3][1]);
        float fz = (pts[0][2] + pts[2][2]) - (pts[1][2] + pts[3][2]);
        const float fLenSq = fx * fx + fy * fy + fz * fz;
        const float fInvLen = (fLenSq != 0.0f) ? (Core::StaticRef<float>(0xD50398) / std::sqrt(fLenSq)) : 0.0f;
        pMat[4] = fx * fInvLen;
        pMat[5] = fy * fInvLen;
        pMat[6] = fz * fInvLen;
        pMat[7] = 0.0f;

        // Provisional Right = (pts[2] + pts[3]) - (pts[0] + pts[1])
        const float rx = (pts[2][0] + pts[3][0]) - (pts[2][0] * 0.0f + pts[0][0] + pts[1][0]); // exact: (pts[2] + pts[3]) - (pts[2]... wait: check below)
        // Note: ASM 0xC02F1B..0xC02F7C computes:
        //   rx = (pts[2].x + pts[3].x) - (pts[2].x + pts[1].x)? No: var_4F0=pts[2].x, var_4E0=pts[3].x, xmm3=pts[1].x!
        //   rx = (pts[2].x + pts[3].x) - (pts[2].x + pts[1].x) -> Wait:
        //   0xC02F09: xmm0 = pts[2].x; xmm4 = pts[2].x; xmm0 += pts[3].x; xmm4 += pts[1].x; xmm0 -= xmm4;
        //   0xC02EFB: xmm1 = pts[2].y; xmm5 = pts[2].y; xmm1 += pts[3].y; xmm5 += pts[1].y; xmm1 -= xmm5;
        //   0xC02F5C: xmm6 = pts[2].z + pts[1].z; xmm2 = pts[2].z + pts[3].z; xmm2 -= xmm6;
        // Exact ASM reproduction:
        const float rTmpX = (pts[2][0] + pts[3][0]) - (pts[2][0] + pts[1][0]);
        const float rTmpY = (pts[2][1] + pts[3][1]) - (pts[2][1] + pts[1][1]);
        const float rTmpZ = (pts[2][2] + pts[3][2]) - (pts[2][2] + pts[1][2]);
        (void)rx;
        pMat[0] = rTmpX;
        pMat[1] = rTmpY;
        pMat[2] = rTmpZ;
        pMat[3] = 0.0f;

        // Up = normalize(Right x Forward)
        float ux = pMat[1] * pMat[6] - pMat[2] * pMat[5];
        float uy = pMat[2] * pMat[4] - pMat[6] * pMat[0];
        float uz = pMat[5] * pMat[0] - pMat[1] * pMat[4];
        const float uLenSq = ux * ux + uy * uy + uz * uz;
        const float uInvLen = (uLenSq != 0.0f) ? (Core::StaticRef<float>(0xD50398) / std::sqrt(uLenSq)) : 0.0f;
        pMat[8]  = ux * uInvLen;
        pMat[9]  = uy * uInvLen;
        pMat[10] = uz * uInvLen;

        // Orthogonal Right = Forward x Up
        pMat[0] = pMat[5] * pMat[10] - pMat[6] * pMat[9];
        pMat[1] = pMat[8] * pMat[6]  - pMat[10] * pMat[4];
        pMat[2] = pMat[9] * pMat[4]  - pMat[8]  * pMat[5];

        // Position = 0.25 * (pts[0] + pts[1] + pts[2] + pts[3]) - avgWheelY * Forward
        const float quarter = Core::StaticRef<float>(0xD50964);
        const float cx = (pts[1][0] + pts[0][0] + pts[2][0] + pts[3][0]) * quarter;
        const float cy = (pts[0][1] + pts[1][1] + pts[2][1] + pts[3][1]) * quarter;
        const float cz = (pts[0][2] + pts[1][2] + pts[2][2] + pts[3][2]) * quarter;
        pMat[12] = cx - avgWheelY * pMat[4];
        pMat[13] = cy - avgWheelY * pMat[5];
        pMat[14] = cz - avgWheelY * pMat[6];
        pMat[15] = 0.0f;
    }

    if (pAuto != nullptr)
    {
        for (int32 i = 0; i < 4; ++i)
        {
            if (void* pWheel = Core::Hook::CallMethod<void*>(0x9C5510, pAuto, wheelIds[i]))
            {
                uint8* pIs = wheelIsects + i * 0x60;
                const bool bHit = (FieldAt<uint32>(pIs, 0) != 0);
                Core::Hook::CallMethod<void>(0xB43F10, pWheel, pMat, pIs + 0x10, static_cast<uint32>(bHit));
            }
        }
    }

    Core::StaticRef<void*>(0x11DC840) = nullptr;
    Core::StaticRef<int32>(0xF1D9A4) = -1;

    if (!bUseRoadNodes)
    {
        for (int32 i = 0; i < 4; ++i)
        {
            const uint8* pIs = wheelIsects + i * 0x60;
            if (FieldAt<uint32>(pIs, 0) != 0)
            {
                const int32 matPart = static_cast<int32>(FieldAt<uint16>(pIs, 0x4A) & 0x1Fu);
                if (matPart > 0)
                {
                    void* pInst = FieldAt<void*>(pIs, 0);
                    if (void* pEnt = FieldAt<void*>(pInst, 0x0C))
                    {
                        Core::StaticRef<void*>(0x11DC840) = pEnt;
                        Core::StaticRef<int32>(0xF1D9A4) = matPart;
                    }
                }
                break;
            }
        }
    }

    return FieldAt<uint32>(wheelIsects, 0) != 0;
}

// ============================================================================
// Extra vtable (0xDB3C3C) slots
// ============================================================================

// 0x8B8720
void* __thiscall CAutomobile::GetDummyCollider()
{
    if (m_pPhysicsInst == m_pDummyPhInst)
        return m_pDummyCollider;
    return nullptr;
}

// 0x8B4D70
int32 __thiscall CAutomobile::GetNetworkObjectType()
{
    return 3;
}

// 0x8B8710
float __thiscall CAutomobile::GetGroundZOffset()
{
    return m_fGroundZOffset;
}

// 0xAAAF20
void __thiscall CAutomobile::VtblStub_AAAF20(int32 /*a2*/)
{
}
