#include "StdInc.h"
#include "Core/Log.h"
#include "Game/TasksComplex.h"

// ============================================================================
// CTaskComplexSequence / CTaskComplexUseSequence
// ============================================================================
eTaskType CTaskComplexSequence::GetTaskType_Impl() const {
    Core::Log::InfoOnce("CTaskComplexSequence::GetTaskType_Impl", "[TASK] CTaskComplexSequence::GetTaskType_Impl");
    return TASK_COMPLEX_SEQUENCE;
}

CTask* CTaskComplexSequence::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexSequence::Clone_Impl", "[TASK] CTaskComplexSequence::Clone_Impl");
    auto* pRaw = TaskPoolAlloc<CTaskComplexSequence>();
    auto* pClone = pRaw ? Core::Hook::CallMethod<CTaskComplexSequence*>(0x00A20E80, pRaw) : nullptr;
    if (!pClone)
        return nullptr;

    Core::Hook::CallMethod<void>(0x00A1E630, &pClone->m_taskList, &m_taskList);
    pClone->m_nRepeatMode       = m_nRepeatMode;
    pClone->m_nCurrentTaskIndex = m_nCurrentTaskIndex;
    return pClone;
}

CTask* CTaskComplexSequence::CreateNextSubTask_Impl(CPed* pPed) {
    Core::Log::InfoOnce("CTaskComplexSequence::CreateNextSubTask_Impl", "[TASK] CTaskComplexSequence::CreateNextSubTask_Impl");
    return Core::Hook::CallMethod<CTask*>(0x00A1E6D0, this, pPed, &m_nCurrentTaskIndex, &m_nRepeatCounter);
}

CTask* CTaskComplexSequence::CreateFirstSubTask_Impl(CPed* pPed) {
    Core::Log::InfoOnce("CTaskComplexSequence::CreateFirstSubTask_Impl", "[TASK] CTaskComplexSequence::CreateFirstSubTask_Impl");
    return Core::Hook::CallMethod<CTask*>(0x00A1E750, this, pPed, &m_nCurrentTaskIndex, &m_nRepeatCounter);
}

CTaskComplexSequence* CTaskComplexSequence::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexSequence::ScalarDtor_Impl", "[TASK] CTaskComplexSequence::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00A20EB0, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexUseSequence::GetTaskType_Impl() const {
    Core::Log::InfoOnce("CTaskComplexUseSequence::GetTaskType_Impl", "[TASK] CTaskComplexUseSequence::GetTaskType_Impl");
    return TASK_COMPLEX_USE_SEQUENCE;
}

CTask* CTaskComplexUseSequence::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexUseSequence::Clone_Impl", "[TASK] CTaskComplexUseSequence::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexUseSequence>();
    if (!pClone)
        return nullptr;
    auto* pRes = Core::Hook::CallMethod<CTaskComplexUseSequence*>(0x00A1F020, pClone, m_nSequenceId);
    if (pRes) {
        pRes->m_nCurrentTaskIndex = m_nCurrentTaskIndex;
        pRes->m_nSubSequenceIndex = m_nSubSequenceIndex;
        pRes->m_bActive           = m_bActive;
    }
    return pRes;
}

CTask* CTaskComplexUseSequence::CreateNextSubTask_Impl(CPed* pPed) {
    Core::Log::InfoOnce("CTaskComplexUseSequence::CreateNextSubTask_Impl", "[TASK] CTaskComplexUseSequence::CreateNextSubTask_Impl");
    if (m_nSequenceId == -1)
        return nullptr;
    auto* pSeqTable = reinterpret_cast<uint8_t*>(Core::Rebase(0x01647870));
    auto* pSeq      = reinterpret_cast<CTaskComplexSequence*>(pSeqTable + 108 * m_nSequenceId);
    return Core::Hook::CallMethod<CTask*>(0x00A1E6D0, pSeq, pPed, &m_nCurrentTaskIndex, &m_nRepeatCounter);
}

CTask* CTaskComplexUseSequence::CreateFirstSubTask_Impl(CPed* pPed) {
    Core::Log::InfoOnce("CTaskComplexUseSequence::CreateFirstSubTask_Impl", "[TASK] CTaskComplexUseSequence::CreateFirstSubTask_Impl");
    if (m_nSequenceId == -1)
        return nullptr;
    auto* pSeqTable = reinterpret_cast<uint8_t*>(Core::Rebase(0x01647870));
    auto* pSeq      = reinterpret_cast<CTaskComplexSequence*>(pSeqTable + 108 * m_nSequenceId);
    CTask* pSub     = Core::Hook::CallMethod<CTask*>(
        0x00A1E750, pSeq, pPed, &m_nCurrentTaskIndex, &m_nRepeatCounter);
    if (m_nSubSequenceIndex != -1 && pSub && pSub->GetTaskType() == TASK_COMPLEX_USE_SEQUENCE) {
        auto* pChildSeq = static_cast<CTaskComplexUseSequence*>(pSub);
        pChildSeq->m_nCurrentTaskIndex = m_nSubSequenceIndex;
        pChildSeq->m_nSubSequenceIndex = -1;
    }
    return pSub;
}

CTaskComplexUseSequence* CTaskComplexUseSequence::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexUseSequence::ScalarDtor_Impl", "[TASK] CTaskComplexUseSequence::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00A21180, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

// ============================================================================
// CTaskComplexControlMovement
// ============================================================================
eTaskType CTaskComplexControlMovement::GetTaskType_Impl() const {
    Core::Log::InfoOnce("CTaskComplexControlMovement::GetTaskType_Impl", "[TASK] CTaskComplexControlMovement::GetTaskType_Impl");
    return TASK_COMPLEX_CONTROL_MOVEMENT;
}

CTask* CTaskComplexControlMovement::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexControlMovement::Clone_Impl", "[TASK] CTaskComplexControlMovement::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexControlMovement>();
    if (!pClone)
        return nullptr;
    CTask* pMainClone = m_pMainSubTask ? m_pMainSubTask->Clone() : nullptr;
    CTask* pMoveClone = m_pMoveTask    ? m_pMoveTask->Clone()    : nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00A1D830, pClone, pMoveClone, pMainClone, m_nTerminateMode, m_fMaxDuration);
}

CTaskComplexControlMovement* CTaskComplexControlMovement::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexControlMovement::ScalarDtor_Impl", "[TASK] CTaskComplexControlMovement::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00A1D880, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

// ============================================================================
// CTaskComplexSearchWander
// ============================================================================
eTaskType CTaskComplexSearchWander::GetTaskType_Impl() const {
    Core::Log::InfoOnce("CTaskComplexSearchWander::GetTaskType_Impl", "[TASK] CTaskComplexSearchWander::GetTaskType_Impl");
    return (m_fElapsedTime <= 20.0f) ? TASK_COMPLEX_SEARCH_WANDER_ACTIVE : TASK_COMPLEX_SEARCH_WANDER_EXPIRED;
}

CTask* CTaskComplexSearchWander::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexSearchWander::Clone_Impl", "[TASK] CTaskComplexSearchWander::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexSearchWander>();
    if (!pClone)
        return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00E9F594);
    pClone->m_fHeading     = m_fHeading;
    pClone->m_fElapsedTime = 0.0f;
    return pClone;
}

CTask* CTaskComplexSearchWander::ControlSubTask_Impl(CPed* /*pPed*/) {
    Core::Log::InfoOnce("CTaskComplexSearchWander::ControlSubTask_Impl", "[TASK] CTaskComplexSearchWander::ControlSubTask_Impl");
    m_fElapsedTime += CTimer::ms_fFrameTimeStep;
    return m_pSubTask;
}

CTaskComplexSearchWander* CTaskComplexSearchWander::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexSearchWander::ScalarDtor_Impl", "[TASK] CTaskComplexSearchWander::ScalarDtor_Impl");
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00E9F594);
    CTaskComplex::Destructor();
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

// ============================================================================
// CTaskComplexCop / CTaskComplexCopHelicopter
// ============================================================================
eTaskType CTaskComplexCop::GetTaskType_Impl() const { return TASK_COMPLEX_COP; }
CTask* CTaskComplexCop::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexCop::Clone_Impl", "[TASK] CTaskComplexCop::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexCop>();
    if (!pClone) return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00E9F4E4);
    pClone->m_bFlag14      = false;
    pClone->m_bStoppingCar = false;
    return pClone;
}
double CTaskComplexCop::GetScore_Impl(CPed* /*pPed*/) {
    Core::Log::InfoOnce("CTaskComplexCop::GetScore_Impl", "[TASK] CTaskComplexCop::GetScore_Impl");
    if (!m_pSubTask || m_pSubTask->GetTaskType() == TASK_COMPLEX_WANDER)
        return 25.0;
    return -1.0;
}
CTaskComplexCop* CTaskComplexCop::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexCop::ScalarDtor_Impl", "[TASK] CTaskComplexCop::ScalarDtor_Impl");
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00E9F4E4);
    CTaskComplex::Destructor();
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCopHelicopter::GetTaskType_Impl() const { return TASK_COMPLEX_COP_HELICOPTER; }
CTask* CTaskComplexCopHelicopter::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexCopHelicopter::Clone_Impl", "[TASK] CTaskComplexCopHelicopter::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexCopHelicopter>();
    if (!pClone) return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00E9F134);
    pClone->m_fHoverTimer     = 0.0f;
    pClone->m_nCooldownFrames = 0;
    return pClone;
}
CTaskComplexCopHelicopter* CTaskComplexCopHelicopter::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexCopHelicopter::ScalarDtor_Impl", "[TASK] CTaskComplexCopHelicopter::ScalarDtor_Impl");
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00E9F134);
    CTaskComplex::Destructor();
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

// ============================================================================
// CTaskComplexFallAndGetUp / CTaskComplexGetUpAndStandStill
// ============================================================================
eTaskType CTaskComplexFallAndGetUp::GetTaskType_Impl() const { return TASK_COMPLEX_FALL_AND_GET_UP; }
CTask* CTaskComplexFallAndGetUp::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexFallAndGetUp::Clone_Impl", "[TASK] CTaskComplexFallAndGetUp::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexFallAndGetUp>();
    if (!pClone) return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00C73A00, pClone, m_nAnimGroupId, m_nAnimId, m_nOnGroundMs);
}
CTask* CTaskComplexFallAndGetUp::CreateFirstSubTask_Impl(CPed* /*pPed*/) {
    Core::Log::InfoOnce("CTaskComplexFallAndGetUp::CreateFirstSubTask_Impl", "[TASK] CTaskComplexFallAndGetUp::CreateFirstSubTask_Impl");
    auto* pFall = TaskPoolAllocRaw();
    if (!pFall) return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00C73720, pFall, m_nAnimGroupId, m_nAnimId, m_nOnGroundMs);
}
CTask* CTaskComplexFallAndGetUp::CreateNextSubTask_Impl(CPed* /*pPed*/) {
    Core::Log::InfoOnce("CTaskComplexFallAndGetUp::CreateNextSubTask_Impl", "[TASK] CTaskComplexFallAndGetUp::CreateNextSubTask_Impl");
    const int32_t subType = m_pSubTask->GetTaskType();
    if (subType == TASK_SIMPLE_GET_UP)
        return Core::Hook::CallMethod<CTask*>(0x00C740E0, this, TASK_FINISHED);
    if (subType == TASK_SIMPLE_FALL)
        return Core::Hook::CallMethod<CTask*>(0x00C740E0, this, TASK_SIMPLE_GET_UP);
    return nullptr;
}
CTaskComplexFallAndGetUp* CTaskComplexFallAndGetUp::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexFallAndGetUp::ScalarDtor_Impl", "[TASK] CTaskComplexFallAndGetUp::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00C73A30, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexGetUpAndStandStill::GetTaskType_Impl() const { return TASK_COMPLEX_GET_UP_AND_STAND_STILL; }
CTask* CTaskComplexGetUpAndStandStill::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexGetUpAndStandStill::Clone_Impl", "[TASK] CTaskComplexGetUpAndStandStill::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexGetUpAndStandStill>();
    if (!pClone) return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00C73AB0, pClone);
}
CTask* CTaskComplexGetUpAndStandStill::CreateNextSubTask_Impl(CPed* /*pPed*/) {
    Core::Log::InfoOnce("CTaskComplexGetUpAndStandStill::CreateNextSubTask_Impl", "[TASK] CTaskComplexGetUpAndStandStill::CreateNextSubTask_Impl");
    const int32_t subType = m_pSubTask->GetTaskType();
    if (subType == TASK_SIMPLE_STAND_STILL)
        return Core::Hook::CallMethod<CTask*>(0x00C74150, this, TASK_FINISHED);
    if (subType == TASK_SIMPLE_GET_UP) {
        const int32_t getUpState = *reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(m_pSubTask) + 0x14);
        if (getUpState == 3)
            return Core::Hook::CallMethod<CTask*>(0x00C74150, this, TASK_SIMPLE_STAND_STILL);
        return Core::Hook::CallMethod<CTask*>(0x00C74150, this, TASK_FINISHED);
    }
    return nullptr;
}
CTaskComplexGetUpAndStandStill* CTaskComplexGetUpAndStandStill::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexGetUpAndStandStill::ScalarDtor_Impl", "[TASK] CTaskComplexGetUpAndStandStill::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00C73AE0, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

// ============================================================================
// WaitFor* / UseMobilePhoneAndMovement / PlayerSettings / StuckInAir / NM
// ============================================================================
eTaskType CTaskComplexWaitForMyCarToStop::GetTaskType_Impl() const { return TASK_COMPLEX_WAIT_FOR_MY_CAR_TO_STOP; }
CTask* CTaskComplexWaitForMyCarToStop::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexWaitForMyCarToStop::Clone_Impl", "[TASK] CTaskComplexWaitForMyCarToStop::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexWaitForMyCarToStop>();
    if (!pClone) return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00D6EF24);
    return pClone;
}

eTaskType CTaskComplexWaitForDoorToBeOpen::GetTaskType_Impl() const { return TASK_COMPLEX_WAIT_FOR_DOOR_TO_BE_OPEN; }
CTask* CTaskComplexWaitForDoorToBeOpen::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexWaitForDoorToBeOpen::Clone_Impl", "[TASK] CTaskComplexWaitForDoorToBeOpen::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexWaitForDoorToBeOpen>();
    if (!pClone) return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00D6EF84);
    pClone->m_nDoorIndex = m_nDoorIndex;
    return pClone;
}

eTaskType CTaskComplexDriveWanderForTime::GetTaskType_Impl() const { return TASK_COMPLEX_DRIVE_WANDER_FOR_TIME; }
CTask* CTaskComplexDriveWanderForTime::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexDriveWanderForTime::Clone_Impl", "[TASK] CTaskComplexDriveWanderForTime::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexDriveWanderForTime>();
    if (!pClone) return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00D6EFE4);
    pClone->m_fDuration = m_fDuration;
    return pClone;
}

CTask* CTaskComplexWaitForTime::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexWaitForTime::Clone_Impl", "[TASK] CTaskComplexWaitForTime::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexWaitForTime>();
    if (!pClone) return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00D6F044);
    pClone->m_fDuration = m_fDuration;
    return pClone;
}

CTask* CTaskComplexWaitTillItsOkToStop::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexWaitTillItsOkToStop::Clone_Impl", "[TASK] CTaskComplexWaitTillItsOkToStop::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexWaitTillItsOkToStop>();
    if (!pClone) return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00D6F0A4);
    return pClone;
}

eTaskType CTaskComplexWaitForSteppingOut::GetTaskType_Impl() const { return TASK_COMPLEX_WAIT_FOR_STEPPING_OUT; }
CTask* CTaskComplexWaitForSteppingOut::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexWaitForSteppingOut::Clone_Impl", "[TASK] CTaskComplexWaitForSteppingOut::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexWaitForSteppingOut>();
    if (!pClone) return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00D87FE4);
    pClone->m_nTimeoutMs = m_nTimeoutMs;
    return pClone;
}

eTaskType CTaskComplexUseMobilePhoneAndMovement::GetTaskType_Impl() const { return TASK_COMPLEX_USE_MOBILE_PHONE_AND_MOVEMENT; }
CTask* CTaskComplexUseMobilePhoneAndMovement::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexUseMobilePhoneAndMovement::Clone_Impl", "[TASK] CTaskComplexUseMobilePhoneAndMovement::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexUseMobilePhoneAndMovement>();
    if (!pClone) return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00DAD804);
    pClone->m_nDurationMs = m_nDurationMs;
    return pClone;
}
CTaskComplexUseMobilePhoneAndMovement* CTaskComplexUseMobilePhoneAndMovement::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexUseMobilePhoneAndMovement::ScalarDtor_Impl", "[TASK] CTaskComplexUseMobilePhoneAndMovement::ScalarDtor_Impl");
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00DAD804);
    CTaskComplex::Destructor();
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexPlayerSettingsTask::GetTaskType_Impl() const { return TASK_COMPLEX_PLAYER_SETTINGS_TASK; }
CTask* CTaskComplexPlayerSettingsTask::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexPlayerSettingsTask::Clone_Impl", "[TASK] CTaskComplexPlayerSettingsTask::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexPlayerSettingsTask>();
    if (!pClone) return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00D80C3C);
    pClone->m_bFinished    = false;
    pClone->m_nAnimGroupId = -1;
    pClone->m_nAnimId      = -1;
    pClone->m_nWeaponType  = m_nWeaponType;
    return pClone;
}
CTaskComplexPlayerSettingsTask* CTaskComplexPlayerSettingsTask::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexPlayerSettingsTask::ScalarDtor_Impl", "[TASK] CTaskComplexPlayerSettingsTask::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x009AE610, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexStuckInAir::GetTaskType_Impl() const { return TASK_COMPLEX_STUCK_IN_AIR; }
CTask* CTaskComplexStuckInAir::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexStuckInAir::Clone_Impl", "[TASK] CTaskComplexStuckInAir::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexStuckInAir>();
    if (!pClone) return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00CBC230, pClone);
}
CTaskComplexStuckInAir* CTaskComplexStuckInAir::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexStuckInAir::ScalarDtor_Impl", "[TASK] CTaskComplexStuckInAir::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00CBC260, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexNM::GetTaskType_Impl() const { return TASK_COMPLEX_NM; }
CTask* CTaskComplexNM::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexNM::Clone_Impl", "[TASK] CTaskComplexNM::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexNM>();
    if (!pClone) return nullptr;
    CTask* pSubClone = m_pPendingNMTask ? m_pPendingNMTask->Clone() : nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00C5DBE0, pClone, m_nMinTimeMs, m_nMaxTimeMs, pSubClone, m_fBlendOutRate);
}
CTaskComplexNM* CTaskComplexNM::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexNM::ScalarDtor_Impl", "[TASK] CTaskComplexNM::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00C5DC30, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

void InstallTasksComplexHooks() {
    Core::Hook::Install(0x00A1E6C0, &CTaskComplexSequence::GetTaskType_Impl);
    Core::Hook::Install(0x00A21D60, &CTaskComplexSequence::Clone_Impl);
    Core::Hook::Install(0x00A20ED0, &CTaskComplexSequence::CreateNextSubTask_Impl);
    Core::Hook::Install(0x00A20EF0, &CTaskComplexSequence::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x00A26090, &CTaskComplexSequence::ScalarDtor_Impl);

    Core::Hook::Install(0x004D2EA0, &CTaskComplexUseSequence::GetTaskType_Impl);
    Core::Hook::Install(0x00A21E30, &CTaskComplexUseSequence::Clone_Impl);
    Core::Hook::Install(0x00A1F060, &CTaskComplexUseSequence::CreateNextSubTask_Impl);
    Core::Hook::Install(0x00A1F090, &CTaskComplexUseSequence::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x00A264E0, &CTaskComplexUseSequence::ScalarDtor_Impl);

    Core::Hook::Install(0x00A1D870, &CTaskComplexControlMovement::GetTaskType_Impl);
    Core::Hook::Install(0x00A21980, &CTaskComplexControlMovement::Clone_Impl);
    Core::Hook::Install(0x00A25080, &CTaskComplexControlMovement::ScalarDtor_Impl);

    Core::Hook::Install(0x00454630, &CTaskComplexSearchWander::GetTaskType_Impl);
    Core::Hook::Install(0x004545C0, &CTaskComplexSearchWander::Clone_Impl);
    Core::Hook::Install(0x00454610, &CTaskComplexSearchWander::ControlSubTask_Impl);
    Core::Hook::Install(0x00454650, &CTaskComplexSearchWander::ScalarDtor_Impl);

    Core::Hook::Install(0x00454500, &CTaskComplexCop::GetTaskType_Impl);
    Core::Hook::Install(0x004544D0, &CTaskComplexCop::Clone_Impl);
    Core::Hook::Install(0x00456100, &CTaskComplexCop::GetScore_Impl);
    Core::Hook::Install(0x00455420, &CTaskComplexCop::ScalarDtor_Impl);

    Core::Hook::Install(0x0044C620, &CTaskComplexCopHelicopter::GetTaskType_Impl);
    Core::Hook::Install(0x0044C5E0, &CTaskComplexCopHelicopter::Clone_Impl);
    Core::Hook::Install(0x0044C630, &CTaskComplexCopHelicopter::ScalarDtor_Impl);

    Core::Hook::Install(0x004EE7C0, &CTaskComplexFallAndGetUp::GetTaskType_Impl);
    Core::Hook::Install(0x00C73D20, &CTaskComplexFallAndGetUp::Clone_Impl);
    Core::Hook::Install(0x00C740B0, &CTaskComplexFallAndGetUp::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x00C743C0, &CTaskComplexFallAndGetUp::CreateNextSubTask_Impl);
    Core::Hook::Install(0x00C74390, &CTaskComplexFallAndGetUp::ScalarDtor_Impl);

    Core::Hook::Install(0x00C73AD0, &CTaskComplexGetUpAndStandStill::GetTaskType_Impl);
    Core::Hook::Install(0x00C73D50, &CTaskComplexGetUpAndStandStill::Clone_Impl);
    Core::Hook::Install(0x00C74440, &CTaskComplexGetUpAndStandStill::CreateNextSubTask_Impl);
    Core::Hook::Install(0x00C74410, &CTaskComplexGetUpAndStandStill::ScalarDtor_Impl);

    Core::Hook::Install(0x00438CF0, &CTaskComplexWaitForMyCarToStop::GetTaskType_Impl);
    Core::Hook::Install(0x00438CC0, &CTaskComplexWaitForMyCarToStop::Clone_Impl);

    Core::Hook::Install(0x004D4CF0, &CTaskComplexWaitForDoorToBeOpen::GetTaskType_Impl);
    Core::Hook::Install(0x008F7FF0, &CTaskComplexWaitForDoorToBeOpen::Clone_Impl);

    Core::Hook::Install(0x008F44D0, &CTaskComplexDriveWanderForTime::GetTaskType_Impl);
    Core::Hook::Install(0x008F8030, &CTaskComplexDriveWanderForTime::Clone_Impl);

    Core::Hook::Install(0x008F8080, &CTaskComplexWaitForTime::Clone_Impl);
    Core::Hook::Install(0x008F80D0, &CTaskComplexWaitTillItsOkToStop::Clone_Impl);

    Core::Hook::Install(0x004D5090, &CTaskComplexWaitForSteppingOut::GetTaskType_Impl);
    Core::Hook::Install(0x00A2D9F0, &CTaskComplexWaitForSteppingOut::Clone_Impl);

    Core::Hook::Install(0x00B83E60, &CTaskComplexUseMobilePhoneAndMovement::GetTaskType_Impl);
    Core::Hook::Install(0x00B866B0, &CTaskComplexUseMobilePhoneAndMovement::Clone_Impl);
    Core::Hook::Install(0x00B8EAB0, &CTaskComplexUseMobilePhoneAndMovement::ScalarDtor_Impl);

    Core::Hook::Install(0x00447C90, &CTaskComplexPlayerSettingsTask::GetTaskType_Impl);
    Core::Hook::Install(0x00447C50, &CTaskComplexPlayerSettingsTask::Clone_Impl);
    Core::Hook::Install(0x00447CA0, &CTaskComplexPlayerSettingsTask::ScalarDtor_Impl);

    Core::Hook::Install(0x00CBC250, &CTaskComplexStuckInAir::GetTaskType_Impl);
    Core::Hook::Install(0x00CBD030, &CTaskComplexStuckInAir::Clone_Impl);
    Core::Hook::Install(0x00CBD650, &CTaskComplexStuckInAir::ScalarDtor_Impl);

    Core::Hook::Install(0x00C5DC20, &CTaskComplexNM::GetTaskType_Impl);
    Core::Hook::Install(0x00C65780, &CTaskComplexNM::Clone_Impl);
    Core::Hook::Install(0x00C680A0, &CTaskComplexNM::ScalarDtor_Impl);
}
