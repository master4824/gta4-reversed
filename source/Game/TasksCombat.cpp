#include "StdInc.h"
#include "Game/TasksCombat.h"
#include "Game/Entity.h"

namespace
{

int32_t GetEventType(const CEvent* pEvent) {
    auto* pVtbl = *reinterpret_cast<void***>(const_cast<CEvent*>(pEvent));
    return reinterpret_cast<int32_t(__thiscall*)(const CEvent*)>(pVtbl[1])(pEvent);
}

int32_t GetEventPriority(const CEvent* pEvent) {
    auto* pVtbl = *reinterpret_cast<void***>(const_cast<CEvent*>(pEvent));
    return reinterpret_cast<int32_t(__thiscall*)(const CEvent*)>(pVtbl[2])(pEvent);
}

// 0x009A9CF0: CPedWeapons::GetActiveWeaponData (pure memory check on CPed + 0x2B0)
void* GetPedActiveWeaponData(CPed* pPed) {
    auto* pedWeapons = reinterpret_cast<uint8_t*>(pPed) + 0x2B0;
    auto* weaponObj  = *reinterpret_cast<uint8_t* const*>(pedWeapons + 0x2C);
    const int32_t activeSlot = *reinterpret_cast<const int32_t*>(pedWeapons + 0x18);
    if (weaponObj != nullptr) {
        auto* weaponData = *reinterpret_cast<uint8_t* const*>(weaponObj + 0x25C);
        if (weaponData == nullptr)
            return nullptr;
        const int32_t weaponType = *reinterpret_cast<const int32_t*>(weaponData + 0x18);
        const int32_t slotType   = *reinterpret_cast<const int32_t*>(pedWeapons + (activeSlot + 5) * 12);
        return (weaponType == slotType) ? weaponData : nullptr;
    }

    if (activeSlot == 0 || activeSlot == 10)
        return *reinterpret_cast<void* const*>(pedWeapons + 0x38);
    return nullptr;
}

void CleanupEntityRef(CEntity*& ref) {
    if (ref != nullptr) {
        ref->CleanUpOldReference(&ref);
        ref = nullptr;
    }
}

// 0x00CAB2F0: Consume thrown projectile ammo / switch out of empty thrown slot
void OnProjectileThrown(CPed* pPed) {
    auto* pedBytes = reinterpret_cast<uint8_t*>(pPed);
    const int32_t activeSlot = *reinterpret_cast<const int32_t*>(pedBytes + 0x2C8);
    if (activeSlot != 8) {
        if (activeSlot != 9)
            return;
        const int32_t slotWeaponType = *reinterpret_cast<const int32_t*>(
            pedBytes + 0x2B0 + (activeSlot + 5) * 12);
        if (slotWeaponType != 0x2E)
            return;
    }

    void* pedWeapons = pedBytes + 0x2B0;
    const int32_t ammo = Core::Hook::CallMethod<int32_t>(0x009A9FB0, pedWeapons, activeSlot);
    if (ammo > 0) {
        Core::Hook::CallMethod<void>(
            0x009AA330,
            pedWeapons,
            0,
            *reinterpret_cast<const int32_t*>(pedBytes + 0x2C8),
            1,
            0);
    } else {
        Core::Hook::CallMethod<void>(0x009AA330, pedWeapons, 10, 0, 1, 0);
    }
}

} // namespace

// ============================================================================
// CTaskComplexCombat & Combat Subtasks
// ============================================================================
eTaskType CTaskComplexCombat::GetTaskType_Impl() const {
    return TASK_COMPLEX_COMBAT;
}

CTask* CTaskComplexCombat::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexCombat>();
    if (!pClone)
        return nullptr;

    auto* pResult = Core::Hook::CallMethod<CTaskComplexCombat*>(
        0x00A74C30, pClone, m_pTargetPed, m_fMaxDuration);
    if (pResult) {
        constexpr uint32_t kCopyMask = 0x000640F8u;
        pResult->m_nCombatFlags = (pResult->m_nCombatFlags & ~kCopyMask) | (m_nCombatFlags & kCopyMask);
        pResult->m_nUnk64       = m_nUnk64;
    }
    return pResult;
}

CTaskComplexCombat* CTaskComplexCombat::ScalarDtor_Impl(uint8_t flags) {
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00D8E00C);
    m_timer30.m_bStarted = false;
    if (m_pTargetPed != nullptr) {
        reinterpret_cast<CEntity*>(m_pTargetPed)->CleanUpOldReference(
            reinterpret_cast<CEntity**>(&m_pTargetPed));
        m_pTargetPed = nullptr;
    }
    if (m_pPrimaryTargetPed != nullptr) {
        reinterpret_cast<CEntity*>(m_pPrimaryTargetPed)->CleanUpOldReference(
            reinterpret_cast<CEntity**>(&m_pPrimaryTargetPed));
        m_pPrimaryTargetPed = nullptr;
    }
    CleanupEntityRef(m_pSecondaryEntity1);
    CleanupEntityRef(m_pSecondaryEntity2);
    CTaskComplex::Destructor();
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCombatFireSubtask::GetTaskType_Impl() const { return TASK_COMPLEX_COMBAT_FIRE_SUBTASK; }
CTask* CTaskComplexCombatFireSubtask::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexCombatFireSubtask>();
    if (!pClone) return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00A75440, pClone, m_pTargetPed, &m_vecTargetPos,
        (m_nFireFlags & 1u) != 0, (m_nFireFlags & 2u) != 0, m_fFireTimer);
}
CTaskComplexCombatFireSubtask* CTaskComplexCombatFireSubtask::ScalarDtor_Impl(uint8_t flags) {
    // 0x00A754E0 sets subclass vtable (address not in header) and jumps to unhooked sub_A753E0
    Core::Hook::CallMethod<void>(0x00A754E0, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCombatAdvanceSubtask::GetTaskType_Impl() const { return TASK_COMPLEX_COMBAT_ADVANCE_SUBTASK; }
CTask* CTaskComplexCombatAdvanceSubtask::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexCombatAdvanceSubtask>();
    if (!pClone) return nullptr;
    // 0x00A75BF0 calls unhooked sub_A75380, sub_8D9E20, sub_8D9EF0 and sets unprovided vtable
    return Core::Hook::CallMethod<CTask*>(0x00A75BF0, pClone, m_pTargetPed);
}
CTaskComplexCombatAdvanceSubtask* CTaskComplexCombatAdvanceSubtask::ScalarDtor_Impl(uint8_t flags) {
    // 0x00A75C80 calls unhooked sub_8DA250, sub_8DA050, sub_A753E0 and sets unprovided vtable
    Core::Hook::CallMethod<void>(0x00A75C80, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCombatSeekCoverSubtask::GetTaskType_Impl() const { return TASK_COMPLEX_COMBAT_SEEK_COVER_SUBTASK; }
CTask* CTaskComplexCombatSeekCoverSubtask::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexCombatSeekCoverSubtask>();
    if (!pClone) return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00A75DC0, pClone, m_pTargetPed, &m_vecTargetPos,
        (m_nCoverFlags & 1u) != 0, (m_nCoverFlags & 2u) != 0);
}
bool CTaskComplexCombatSeekCoverSubtask::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (!AbortSubTaskIfActive(m_pSubTask, pPed, priority, pEvent))
        return false;
    m_bAbortRequested = true;
    return true;
}
CTaskComplexCombatSeekCoverSubtask* CTaskComplexCombatSeekCoverSubtask::ScalarDtor_Impl(uint8_t flags) {
    // 0x00A75E20 sets unprovided vtable and jumps to unhooked sub_A753E0
    Core::Hook::CallMethod<void>(0x00A75E20, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCombatChargeSubtask::GetTaskType_Impl() const { return TASK_COMPLEX_COMBAT_CHARGE_SUBTASK; }
CTask* CTaskComplexCombatChargeSubtask::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexCombatChargeSubtask>();
    if (!pClone) return nullptr;
    // 0x00A76060 calls unhooked sub_A75380 and sets unprovided vtable
    return Core::Hook::CallMethod<CTask*>(0x00A76060, pClone, m_pTargetPed);
}
CTaskComplexCombatChargeSubtask* CTaskComplexCombatChargeSubtask::ScalarDtor_Impl(uint8_t flags) {
    // 0x00A76090 sets unprovided vtable and jumps to unhooked sub_A753E0
    Core::Hook::CallMethod<void>(0x00A76090, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCombatBustPed::GetTaskType_Impl() const { return TASK_COMPLEX_COMBAT_BUST_PED; }
CTask* CTaskComplexCombatBustPed::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexCombatBustPed>();
    if (!pClone) return nullptr;
    // 0x00A76750 calls unhooked sub_A75380 and sets unprovided vtable
    return Core::Hook::CallMethod<CTask*>(0x00A76750, pClone, m_pTargetPed);
}
CTaskComplexCombatBustPed* CTaskComplexCombatBustPed::ScalarDtor_Impl(uint8_t flags) {
    // 0x00A76780 sets unprovided vtable and jumps to unhooked sub_A753E0
    Core::Hook::CallMethod<void>(0x00A76780, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

// ============================================================================
// CTaskComplexGun
// ============================================================================
eTaskType CTaskComplexGun::GetTaskType_Impl() const {
    return TASK_COMPLEX_GUN;
}

bool CTaskComplexGun::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (priority == 1 && pEvent != nullptr) {
        const int32_t eventPrio = GetEventPriority(pEvent);
        const int32_t eventType = GetEventType(pEvent);
        if (eventPrio < 25 || (eventType >= 1 && eventType <= 6))
            return false;
    }

    if (!AbortSubTaskIfActive(m_pSubTask, pPed, priority, pEvent))
        return false;

    m_nOverrideFlags &= ~1u;
    m_nFinishReason   = 1;
    return true;
}

CTaskComplexGun* CTaskComplexGun::ScalarDtor_Impl(uint8_t flags) {
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00D8C484);
    if (m_pTargetEntity != nullptr)
        m_pTargetEntity->CleanUpOldReference(&m_pTargetEntity);
    CTaskComplex::Destructor();
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

// ============================================================================
// CTaskComplexMelee
// ============================================================================
eTaskType CTaskComplexMelee::GetTaskType_Impl() const {
    return TASK_COMPLEX_MELEE;
}

// 0x0088F840
void CTaskComplexMelee::FreeAnimHelpers_Impl() {
    if (m_pUnkE8 != nullptr) {
        Core::Hook::Call<void>(0x00BCA130, m_pUnkE8);
        m_pUnkE8 = nullptr;
    }
    if (m_pUnkEC != nullptr) {
        Core::Hook::Call<void>(0x00BCA130, m_pUnkEC);
        m_pUnkEC = nullptr;
    }
}

// 0x0088F910
void CTaskComplexMelee::RequestMeleeAnims_Impl(CPed* pPed) {
    const int16_t modelIndex = *reinterpret_cast<const int16_t*>(
        reinterpret_cast<const uint8_t*>(pPed) + 0x2E);
    const auto* modelInfoPtrs = reinterpret_cast<const uint8_t* const*>(Core::Rebase(0x015F73B0));
    const uint8_t* modelInfo = modelInfoPtrs[modelIndex];

    void* animMgr = reinterpret_cast<void*>(Core::Rebase(0x0121DED0));
    const int32_t animGroup = *reinterpret_cast<const int32_t*>(modelInfo + 0x11C);
    if (animGroup > -1 && Core::Hook::CallMethod<bool>(0x00C50B90, animMgr, animGroup)) {
        Core::Hook::CallMethod<void>(0x008DA340, &m_animSlots[0x00], animGroup);
    }

    for (int32_t i = 0; i < 7; ++i) {
        const int32_t animId = *reinterpret_cast<const int32_t*>(modelInfo + 0x100 + i * 4);
        if (animId > -1 && Core::Hook::CallMethod<bool>(0x00C50B90, animMgr, animId)) {
            Core::Hook::CallMethod<void>(0x008DA340, &m_animSlots[(i + 1) * 0x0C], animId);
        }
    }

    const auto* weaponObj = *reinterpret_cast<const uint8_t* const*>(
        reinterpret_cast<const uint8_t*>(pPed) + 0x2DC);
    const auto* weaponData = weaponObj
        ? *reinterpret_cast<const uint8_t* const*>(weaponObj + 0x25C)
        : nullptr;
    if (weaponData != nullptr) {
        const int32_t weaponType = *reinterpret_cast<const int32_t*>(weaponData + 0x18);
        const auto* weaponInfo1 = Core::Hook::Call<const uint8_t*>(0x00924E80, weaponType);
        const int32_t meleeAnim1 = *reinterpret_cast<const int32_t*>(weaponInfo1 + 0xDC);
        const auto* weaponInfo2 = Core::Hook::Call<const uint8_t*>(0x00924E80, weaponType);
        const int32_t meleeAnim2 = *reinterpret_cast<const int32_t*>(weaponInfo2 + 0xE0);

        if (meleeAnim1 > -1 && Core::Hook::CallMethod<bool>(0x00C50B90, animMgr, meleeAnim1)) {
            Core::Hook::CallMethod<void>(0x008DA340, &m_animSlots[8 * 0x0C], meleeAnim1);
        }
        if (meleeAnim2 > -1 && Core::Hook::CallMethod<bool>(0x00C50B90, animMgr, meleeAnim2)) {
            Core::Hook::CallMethod<void>(0x008DA340, &m_animSlots[9 * 0x0C], meleeAnim2);
        }
    }
}

// 0x0088FA10
void CTaskComplexMelee::ReleaseMeleeAnims_Impl() {
    if ((m_animSlots[0x0A] & 1u) != 0)
        Core::Hook::CallMethod<void>(0x008DA340, &m_animSlots[0x00], -1);

    for (int32_t i = 1; i <= 4; ++i) {
        uint8_t* slot = &m_animSlots[i * 0x0C];
        if ((slot[0x0A] & 1u) != 0)
            Core::Hook::CallMethod<void>(0x008DA340, slot, -1);
    }

    if ((m_animSlots[8 * 0x0C + 0x0A] & 1u) != 0)
        Core::Hook::CallMethod<void>(0x008DA340, &m_animSlots[8 * 0x0C], -1);

    if ((m_animSlots[9 * 0x0C + 0x0A] & 1u) != 0)
        Core::Hook::CallMethod<void>(0x008DA340, &m_animSlots[9 * 0x0C], -1);
}

// 0x00891150
void CTaskComplexMelee::Destructor_Impl() {
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00D68474);
    CleanupEntityRef(m_pTargetPed);
    CleanupEntityRef(m_pSecondaryTarget);
    FreeAnimHelpers_Impl();
    for (int32_t i = 9; i >= 0; --i) {
        Core::Hook::CallMethod<void>(0x008DA320, &m_animSlots[i * 0x0C]);
    }
    CTaskComplex::Destructor();
}

// 0x008911D0
bool CTaskComplexMelee::CanAbortMeleeSubTask_Impl(uint8_t checkSecondary) {
    if (!m_pSubTask || m_pSubTask->GetTaskType() != TASK_SIMPLE_MELEE_ACTION_RESULT)
        return false;

    const uint32_t subFlags = *reinterpret_cast<const uint32_t*>(
        reinterpret_cast<const uint8_t*>(m_pSubTask) + 0x0C);
    if ((subFlags & 3u) != 0)
        return false;

    if (Core::Hook::CallMethod<bool>(0x008903B0, m_pSubTask))
        return true;

    if (checkSecondary != 0 && Core::Hook::CallMethod<bool>(0x008903C0, m_pSubTask))
        return true;

    return false;
}

bool CTaskComplexMelee::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (priority != 2 && pEvent != nullptr) {
        const int32_t eventType = GetEventType(pEvent);
        const int32_t eventPrio = GetEventPriority(pEvent);

        if (eventType == 125 || eventType == 126
            || (eventType == 31 && CanAbortMeleeSubTask_Impl(1))) {
            return false;
        }
        if (eventPrio <= 40 || eventPrio == 83)
            return false;
    }

    if (!AbortSubTaskIfActive(m_pSubTask, pPed, priority, pEvent))
        return false;

    ReleaseMeleeAnims_Impl();
    m_nMeleeFlags |= 0x20u;
    return true;
}

CTask* CTaskComplexMelee::CreateFirstSubTask_Impl(CPed* pPed) {
    const uint32_t meleeDurationMs = Core::StaticRef<uint32_t>(0x00F21B7C);
    m_meleeTimer.Start(meleeDurationMs);
    RequestMeleeAnims_Impl(pPed);
    return Core::Hook::CallMethod<CTask*>(0x00895630, this, pPed, TASK_SIMPLE_MELEE_ACTION_RESULT, 1);
}

CTask* CTaskComplexMelee::CreateNextSubTask_Impl(CPed* pPed) {
    FreeAnimHelpers_Impl();
    if ((m_nMeleeFlags & 0x20u) == 0 && m_pSubTask != nullptr) {
        const int32_t subType = m_pSubTask->GetTaskType();
        if (subType == TASK_COMPLEX_CONTROL_MOVEMENT || subType == TASK_SIMPLE_MELEE_ACTION_RESULT)
            return Core::Hook::CallMethod<CTask*>(0x00895630, this, pPed, TASK_SIMPLE_MELEE_ACTION_RESULT, 0);
    }
    return nullptr;
}

CTaskComplexMelee* CTaskComplexMelee::ScalarDtor_Impl(uint8_t flags) {
    Destructor_Impl();
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

// ============================================================================
// CTaskComplexAimAndThrowProjectile / CTaskComplexThrowProjectile
// ============================================================================
eTaskType CTaskComplexAimAndThrowProjectile::GetTaskType_Impl() const {
    return TASK_COMPLEX_AIM_AND_THROW_PROJECTILE;
}

CTask* CTaskComplexAimAndThrowProjectile::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexAimAndThrowProjectile>();
    if (!pClone)
        return nullptr;
    // 0x00CAB440 / 0x00CABAA0 call unhooked CTaskComplex ctor (sub_A28AF0) and set unprovided vtable
    if (m_bHasCoord)
        return Core::Hook::CallMethod<CTask*>(0x00CAB440, pClone, &m_vecTargetPos);
    return Core::Hook::CallMethod<CTask*>(0x00CABAA0, pClone, m_pTargetEntity);
}

CTaskComplexAimAndThrowProjectile* CTaskComplexAimAndThrowProjectile::ScalarDtor_Impl(uint8_t flags) {
    // 0x00CAB490 sets unprovided vtable
    Core::Hook::CallMethod<void>(0x00CAB490, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexThrowProjectile::GetTaskType_Impl() const {
    return TASK_COMPLEX_THROW_PROJECTILE;
}

CTask* CTaskComplexThrowProjectile::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexThrowProjectile>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00CAB4C0, pClone, &m_vecVelocity, &m_vecTargetPos, m_nThrowType,
        m_bFaceTarget, m_nAnimGroupId, m_nAnimId);
}

CTask* CTaskComplexThrowProjectile::CreateFirstSubTask_Impl(CPed* pPed) {
    if (GetPedActiveWeaponData(pPed) != nullptr) {
        auto* pThrowTask = TaskPoolAllocRaw();
        if (!pThrowTask)
            return nullptr;
        return Core::Hook::CallMethod<CTask*>(
            0x00CAB730, pThrowTask, &m_vecVelocity, &m_vecTargetPos,
            m_nThrowType, m_bFaceTarget, m_nAnimGroupId, m_nAnimId);
    }

    auto* pSwapTask = TaskPoolAllocRaw();
    if (!pSwapTask)
        return nullptr;
    // 0x00AA6780 calls unhooked sub_A28AD0 and sets CTaskSimpleSwapWeapon vtable
    return Core::Hook::CallMethod<CTask*>(0x00AA6780, pSwapTask, 1792);
}

CTask* CTaskComplexThrowProjectile::CreateNextSubTask_Impl(CPed* pPed) {
    const int32_t subType = m_pSubTask->GetTaskType();
    if (subType == TASK_SIMPLE_SWAP_WEAPON) {
        if (m_bThrown)
            return nullptr;
        if (GetPedActiveWeaponData(pPed) != nullptr)
            return CreateFirstSubTask(pPed);
        return nullptr;
    }

    if (subType == TASK_SIMPLE_THROW_PROJECTILE) {
        m_bThrown = true;
        OnProjectileThrown(pPed);
    }
    return nullptr;
}

CTask* CTaskComplexThrowProjectile::ControlSubTask_Impl(CPed* pPed) {
    if (GetPedActiveWeaponData(pPed) != nullptr) {
        auto* pPedBytes = reinterpret_cast<uint8_t*>(pPed);
        *reinterpret_cast<uint32_t*>(pPedBytes + 0x2A0) |= 0x10u;
    }
    return m_pSubTask;
}

CTaskComplexThrowProjectile* CTaskComplexThrowProjectile::ScalarDtor_Impl(uint8_t flags) {
    // 0x00CAB530 sets unprovided CTaskComplexThrowProjectile vtable
    Core::Hook::CallMethod<void>(0x00CAB530, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

void InstallTasksCombatHooks() {
    Core::Hook::Install(0x00A74D50, &CTaskComplexCombat::GetTaskType_Impl);
    Core::Hook::Install(0x00A80A70, &CTaskComplexCombat::Clone_Impl);
    Core::Hook::Install(0x00A8E270, &CTaskComplexCombat::ScalarDtor_Impl);

    Core::Hook::Install(0x00A754D0, &CTaskComplexCombatFireSubtask::GetTaskType_Impl);
    Core::Hook::Install(0x00A804F0, &CTaskComplexCombatFireSubtask::Clone_Impl);
    Core::Hook::Install(0x00A8F2C0, &CTaskComplexCombatFireSubtask::ScalarDtor_Impl);

    Core::Hook::Install(0x00A75C70, &CTaskComplexCombatAdvanceSubtask::GetTaskType_Impl);
    Core::Hook::Install(0x00A80540, &CTaskComplexCombatAdvanceSubtask::Clone_Impl);
    Core::Hook::Install(0x00A8F970, &CTaskComplexCombatAdvanceSubtask::ScalarDtor_Impl);

    Core::Hook::Install(0x00A75E10, &CTaskComplexCombatSeekCoverSubtask::GetTaskType_Impl);
    Core::Hook::Install(0x00A805A0, &CTaskComplexCombatSeekCoverSubtask::Clone_Impl);
    Core::Hook::Install(0x00A7B380, &CTaskComplexCombatSeekCoverSubtask::MakeAbortable_Impl);
    Core::Hook::Install(0x00A8F9C0, &CTaskComplexCombatSeekCoverSubtask::ScalarDtor_Impl);

    Core::Hook::Install(0x00A76080, &CTaskComplexCombatChargeSubtask::GetTaskType_Impl);
    Core::Hook::Install(0x00A805E0, &CTaskComplexCombatChargeSubtask::Clone_Impl);
    Core::Hook::Install(0x00A8FB30, &CTaskComplexCombatChargeSubtask::ScalarDtor_Impl);

    Core::Hook::Install(0x00A76770, &CTaskComplexCombatBustPed::GetTaskType_Impl);
    Core::Hook::Install(0x00A806D0, &CTaskComplexCombatBustPed::Clone_Impl);
    Core::Hook::Install(0x00A8FBF0, &CTaskComplexCombatBustPed::ScalarDtor_Impl);

    Core::Hook::Install(0x004F2FF0, &CTaskComplexGun::GetTaskType_Impl);
    Core::Hook::Install(0x00A5FFF0, &CTaskComplexGun::MakeAbortable_Impl);
    Core::Hook::Install(0x00A62280, &CTaskComplexGun::ScalarDtor_Impl);

    Core::Hook::Install(0x00891140, &CTaskComplexMelee::GetTaskType_Impl);
    Core::Hook::Install(0x00893FB0, &CTaskComplexMelee::MakeAbortable_Impl);
    Core::Hook::Install(0x008966A0, &CTaskComplexMelee::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x008966F0, &CTaskComplexMelee::CreateNextSubTask_Impl);
    Core::Hook::Install(0x00895600, &CTaskComplexMelee::ScalarDtor_Impl);
    Core::Hook::Install(0x0088F840, &CTaskComplexMelee::FreeAnimHelpers_Impl);
    Core::Hook::Install(0x0088F910, &CTaskComplexMelee::RequestMeleeAnims_Impl);
    Core::Hook::Install(0x0088FA10, &CTaskComplexMelee::ReleaseMeleeAnims_Impl);
    Core::Hook::Install(0x00891150, &CTaskComplexMelee::Destructor_Impl);
    Core::Hook::Install(0x008911D0, &CTaskComplexMelee::CanAbortMeleeSubTask_Impl);

    Core::Hook::Install(0x00CAB480, &CTaskComplexAimAndThrowProjectile::GetTaskType_Impl);
    Core::Hook::Install(0x00CAC1E0, &CTaskComplexAimAndThrowProjectile::Clone_Impl);
    Core::Hook::Install(0x00CAD860, &CTaskComplexAimAndThrowProjectile::ScalarDtor_Impl);

    Core::Hook::Install(0x00CAB520, &CTaskComplexThrowProjectile::GetTaskType_Impl);
    Core::Hook::Install(0x00CABE70, &CTaskComplexThrowProjectile::Clone_Impl);
    Core::Hook::Install(0x00CAC4A0, &CTaskComplexThrowProjectile::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x00CAB540, &CTaskComplexThrowProjectile::CreateNextSubTask_Impl);
    Core::Hook::Install(0x00CAB5B0, &CTaskComplexThrowProjectile::ControlSubTask_Impl);
    Core::Hook::Install(0x00CAD890, &CTaskComplexThrowProjectile::ScalarDtor_Impl);
}
