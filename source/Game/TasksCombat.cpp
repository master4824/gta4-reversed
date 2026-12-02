#include "StdInc.h"
#include "Core/Log.h"
#include "Game/TasksCombat.h"

// ============================================================================
// CTaskComplexCombat & Combat Subtasks
// ============================================================================
eTaskType CTaskComplexCombat::GetTaskType_Impl() const {
    Core::Log::InfoOnce("CTaskComplexCombat::GetTaskType_Impl", "[TASK] CTaskComplexCombat::GetTaskType_Impl");
    return TASK_COMPLEX_COMBAT;
}

CTask* CTaskComplexCombat::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexCombat::Clone_Impl", "[TASK] CTaskComplexCombat::Clone_Impl");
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
    Core::Log::InfoOnce("CTaskComplexCombat::ScalarDtor_Impl", "[TASK] CTaskComplexCombat::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00A74D60, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCombatFireSubtask::GetTaskType_Impl() const { return TASK_COMPLEX_COMBAT_FIRE_SUBTASK; }
CTask* CTaskComplexCombatFireSubtask::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexCombatFireSubtask::Clone_Impl", "[TASK] CTaskComplexCombatFireSubtask::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexCombatFireSubtask>();
    if (!pClone) return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00A75440, pClone, m_pTargetPed, &m_vecTargetPos,
        (m_nFireFlags & 1u) != 0, (m_nFireFlags & 2u) != 0, m_fFireTimer);
}
CTaskComplexCombatFireSubtask* CTaskComplexCombatFireSubtask::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexCombatFireSubtask::ScalarDtor_Impl", "[TASK] CTaskComplexCombatFireSubtask::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00A754E0, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCombatAdvanceSubtask::GetTaskType_Impl() const { return TASK_COMPLEX_COMBAT_ADVANCE_SUBTASK; }
CTask* CTaskComplexCombatAdvanceSubtask::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexCombatAdvanceSubtask::Clone_Impl", "[TASK] CTaskComplexCombatAdvanceSubtask::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexCombatAdvanceSubtask>();
    if (!pClone) return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A75BF0, pClone, m_pTargetPed);
}
CTaskComplexCombatAdvanceSubtask* CTaskComplexCombatAdvanceSubtask::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexCombatAdvanceSubtask::ScalarDtor_Impl", "[TASK] CTaskComplexCombatAdvanceSubtask::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00A75C80, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCombatSeekCoverSubtask::GetTaskType_Impl() const { return TASK_COMPLEX_COMBAT_SEEK_COVER_SUBTASK; }
CTask* CTaskComplexCombatSeekCoverSubtask::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexCombatSeekCoverSubtask::Clone_Impl", "[TASK] CTaskComplexCombatSeekCoverSubtask::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexCombatSeekCoverSubtask>();
    if (!pClone) return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00A75DC0, pClone, m_pTargetPed, &m_vecTargetPos,
        (m_nCoverFlags & 1u) != 0, (m_nCoverFlags & 2u) != 0);
}
bool CTaskComplexCombatSeekCoverSubtask::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    Core::Log::InfoOnce("CTaskComplexCombatSeekCoverSubtask::MakeAbortable_Impl", "[TASK] CTaskComplexCombatSeekCoverSubtask::MakeAbortable_Impl");
    if (!AbortSubTaskIfActive(m_pSubTask, pPed, priority, pEvent))
        return false;
    m_bAbortRequested = true;
    return true;
}
CTaskComplexCombatSeekCoverSubtask* CTaskComplexCombatSeekCoverSubtask::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexCombatSeekCoverSubtask::ScalarDtor_Impl", "[TASK] CTaskComplexCombatSeekCoverSubtask::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00A75E20, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCombatChargeSubtask::GetTaskType_Impl() const { return TASK_COMPLEX_COMBAT_CHARGE_SUBTASK; }
CTask* CTaskComplexCombatChargeSubtask::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexCombatChargeSubtask::Clone_Impl", "[TASK] CTaskComplexCombatChargeSubtask::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexCombatChargeSubtask>();
    if (!pClone) return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A76060, pClone, m_pTargetPed);
}
CTaskComplexCombatChargeSubtask* CTaskComplexCombatChargeSubtask::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexCombatChargeSubtask::ScalarDtor_Impl", "[TASK] CTaskComplexCombatChargeSubtask::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00A76090, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCombatBustPed::GetTaskType_Impl() const { return TASK_COMPLEX_COMBAT_BUST_PED; }
CTask* CTaskComplexCombatBustPed::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexCombatBustPed::Clone_Impl", "[TASK] CTaskComplexCombatBustPed::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexCombatBustPed>();
    if (!pClone) return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A76750, pClone, m_pTargetPed);
}
CTaskComplexCombatBustPed* CTaskComplexCombatBustPed::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexCombatBustPed::ScalarDtor_Impl", "[TASK] CTaskComplexCombatBustPed::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00A76780, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

// ============================================================================
// CTaskComplexGun
// ============================================================================
eTaskType CTaskComplexGun::GetTaskType_Impl() const {
    Core::Log::InfoOnce("CTaskComplexGun::GetTaskType_Impl", "[TASK] CTaskComplexGun::GetTaskType_Impl");
    return TASK_COMPLEX_GUN;
}

bool CTaskComplexGun::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    Core::Log::InfoOnce("CTaskComplexGun::MakeAbortable_Impl", "[TASK] CTaskComplexGun::MakeAbortable_Impl");
    if (priority == 1 && pEvent != nullptr) {
        auto* pVtbl = *reinterpret_cast<void***>(const_cast<CEvent*>(pEvent));
        const int32_t eventPrio = reinterpret_cast<int32_t(__thiscall*)(const CEvent*)>(pVtbl[2])(pEvent);
        const int32_t eventType = reinterpret_cast<int32_t(__thiscall*)(const CEvent*)>(pVtbl[1])(pEvent);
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
    Core::Log::InfoOnce("CTaskComplexGun::ScalarDtor_Impl", "[TASK] CTaskComplexGun::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00A5FB10, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

// ============================================================================
// CTaskComplexMelee
// ============================================================================
eTaskType CTaskComplexMelee::GetTaskType_Impl() const {
    Core::Log::InfoOnce("CTaskComplexMelee::GetTaskType_Impl", "[TASK] CTaskComplexMelee::GetTaskType_Impl");
    return TASK_COMPLEX_MELEE;
}

bool CTaskComplexMelee::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    Core::Log::InfoOnce("CTaskComplexMelee::MakeAbortable_Impl", "[TASK] CTaskComplexMelee::MakeAbortable_Impl");
    if (priority != 2 && pEvent != nullptr) {
        auto* pVtbl = *reinterpret_cast<void***>(const_cast<CEvent*>(pEvent));
        const int32_t eventType = reinterpret_cast<int32_t(__thiscall*)(const CEvent*)>(pVtbl[1])(pEvent);
        const int32_t eventPrio = reinterpret_cast<int32_t(__thiscall*)(const CEvent*)>(pVtbl[2])(pEvent);

        if (eventType == 125 || eventType == 126
            || (eventType == 31 && Core::Hook::CallMethod<bool>(0x008911D0, this, 1))) {
            return false;
        }
        if (eventPrio <= 40 || eventPrio == 83)
            return false;
    }

    if (!AbortSubTaskIfActive(m_pSubTask, pPed, priority, pEvent))
        return false;

    Core::Hook::CallMethod<void>(0x0088FA10, this);
    m_nMeleeFlags |= 0x20u;
    return true;
}

CTask* CTaskComplexMelee::CreateFirstSubTask_Impl(CPed* pPed) {
    Core::Log::InfoOnce("CTaskComplexMelee::CreateFirstSubTask_Impl", "[TASK] CTaskComplexMelee::CreateFirstSubTask_Impl");
    const uint32_t meleeDurationMs = Core::StaticRef<uint32_t>(0x00F21B7C);
    m_meleeTimer.Start(meleeDurationMs);
    Core::Hook::CallMethod<void>(0x0088F910, this, pPed);
    return Core::Hook::CallMethod<CTask*>(0x00895630, this, pPed, TASK_SIMPLE_MELEE_ACTION_RESULT, 1);
}

CTask* CTaskComplexMelee::CreateNextSubTask_Impl(CPed* pPed) {
    Core::Log::InfoOnce("CTaskComplexMelee::CreateNextSubTask_Impl", "[TASK] CTaskComplexMelee::CreateNextSubTask_Impl");
    Core::Hook::CallMethod<void>(0x0088F840, this);
    if ((m_nMeleeFlags & 0x20u) == 0 && m_pSubTask != nullptr) {
        const int32_t subType = m_pSubTask->GetTaskType();
        if (subType == TASK_COMPLEX_CONTROL_MOVEMENT || subType == TASK_SIMPLE_MELEE_ACTION_RESULT)
            return Core::Hook::CallMethod<CTask*>(0x00895630, this, pPed, TASK_SIMPLE_MELEE_ACTION_RESULT, 0);
    }
    return nullptr;
}

CTaskComplexMelee* CTaskComplexMelee::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexMelee::ScalarDtor_Impl", "[TASK] CTaskComplexMelee::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00891150, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

// ============================================================================
// CTaskComplexAimAndThrowProjectile / CTaskComplexThrowProjectile
// ============================================================================
eTaskType CTaskComplexAimAndThrowProjectile::GetTaskType_Impl() const {
    Core::Log::InfoOnce("CTaskComplexAimAndThrowProjectile::GetTaskType_Impl", "[TASK] CTaskComplexAimAndThrowProjectile::GetTaskType_Impl");
    return TASK_COMPLEX_AIM_AND_THROW_PROJECTILE;
}

CTask* CTaskComplexAimAndThrowProjectile::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexAimAndThrowProjectile::Clone_Impl", "[TASK] CTaskComplexAimAndThrowProjectile::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexAimAndThrowProjectile>();
    if (!pClone)
        return nullptr;
    if (m_bHasCoord)
        return Core::Hook::CallMethod<CTask*>(0x00CAB440, pClone, &m_vecTargetPos);
    return Core::Hook::CallMethod<CTask*>(0x00CABAA0, pClone, m_pTargetEntity);
}

CTaskComplexAimAndThrowProjectile* CTaskComplexAimAndThrowProjectile::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexAimAndThrowProjectile::ScalarDtor_Impl", "[TASK] CTaskComplexAimAndThrowProjectile::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00CAB490, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexThrowProjectile::GetTaskType_Impl() const {
    Core::Log::InfoOnce("CTaskComplexThrowProjectile::GetTaskType_Impl", "[TASK] CTaskComplexThrowProjectile::GetTaskType_Impl");
    return TASK_COMPLEX_THROW_PROJECTILE;
}

CTask* CTaskComplexThrowProjectile::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexThrowProjectile::Clone_Impl", "[TASK] CTaskComplexThrowProjectile::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexThrowProjectile>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00CAB4C0, pClone, &m_vecVelocity, &m_vecTargetPos, m_nThrowType,
        m_bFaceTarget, m_nAnimGroupId, m_nAnimId);
}

CTask* CTaskComplexThrowProjectile::CreateFirstSubTask_Impl(CPed* pPed) {
    Core::Log::InfoOnce("CTaskComplexThrowProjectile::CreateFirstSubTask_Impl", "[TASK] CTaskComplexThrowProjectile::CreateFirstSubTask_Impl");
    auto* pPedBytes = reinterpret_cast<uint8_t*>(pPed);
    if (Core::Hook::CallMethod<void*>(0x009A9CF0, pPedBytes + 0x2B0)) {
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
    return Core::Hook::CallMethod<CTask*>(0x00AA6780, pSwapTask, 1792);
}

CTask* CTaskComplexThrowProjectile::CreateNextSubTask_Impl(CPed* pPed) {
    Core::Log::InfoOnce("CTaskComplexThrowProjectile::CreateNextSubTask_Impl", "[TASK] CTaskComplexThrowProjectile::CreateNextSubTask_Impl");
    const int32_t subType = m_pSubTask->GetTaskType();
    if (subType == TASK_SIMPLE_SWAP_WEAPON) {
        if (m_bThrown)
            return nullptr;
        auto* pPedBytes = reinterpret_cast<uint8_t*>(pPed);
        if (Core::Hook::CallMethod<void*>(0x009A9CF0, pPedBytes + 0x2B0))
            return CreateFirstSubTask(pPed);
        return nullptr;
    }

    if (subType == TASK_SIMPLE_THROW_PROJECTILE) {
        m_bThrown = true;
        Core::Hook::Call<void>(0x00CAB2F0, pPed);
    }
    return nullptr;
}

CTask* CTaskComplexThrowProjectile::ControlSubTask_Impl(CPed* pPed) {
    Core::Log::InfoOnce("CTaskComplexThrowProjectile::ControlSubTask_Impl", "[TASK] CTaskComplexThrowProjectile::ControlSubTask_Impl");
    auto* pPedBytes = reinterpret_cast<uint8_t*>(pPed);
    if (Core::Hook::CallMethod<void*>(0x009A9CF0, pPedBytes + 0x2B0)) {
        *reinterpret_cast<uint32_t*>(pPedBytes + 0x2A0) |= 0x10u;
    }
    return m_pSubTask;
}

CTaskComplexThrowProjectile* CTaskComplexThrowProjectile::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexThrowProjectile::ScalarDtor_Impl", "[TASK] CTaskComplexThrowProjectile::ScalarDtor_Impl");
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
