#include "StdInc.h"
#include "Game/TasksComplex.h"
#include "Game/TasksSimple.h"
#include "Game/Timer.h"

namespace
{
    inline CTaskComplexSequence* GetSequenceTable()
    {
        return reinterpret_cast<CTaskComplexSequence*>(Core::Rebase(0x01647870));
    }

    inline void DeleteTaskViaVTable(CTask*& pTask)
    {
        if (pTask)
        {
            using ScalarDtorFn = void(__thiscall*)(CTask*, uint8_t);
            auto** vtbl = *reinterpret_cast<ScalarDtorFn**>(pTask);
            vtbl[0](pTask, 1);
            pTask = nullptr;
        }
    }

    // 0x00A1E6D0 (sub_A1E6D0) saf C++ karşılığı
    CTask* SequenceCreateNextSubTask(const CTaskComplexSequence* seq, int32_t* pCurrentIdx, int32_t* pRepeatCounter)
    {
        ++(*pCurrentIdx);
        const int32_t idx = *pCurrentIdx;

        if (seq->m_nRepeatMode == 0)
        {
            if (idx == 16 || seq->m_taskList.m_apTasks[idx] == nullptr)
                return nullptr;
            return seq->m_taskList.m_apTasks[idx]->Clone();
        }

        if (idx == 16 || seq->m_taskList.m_apTasks[idx] == nullptr)
        {
            *pCurrentIdx = 0;
            ++(*pRepeatCounter);
        }

        if (seq->m_nRepeatMode == 1)
            return seq->m_taskList.m_apTasks[*pCurrentIdx]->Clone();

        if (*pRepeatCounter == seq->m_nRepeatMode)
            return nullptr;

        return seq->m_taskList.m_apTasks[*pCurrentIdx]->Clone();
    }

    // 0x00A1E750 (sub_A1E750) saf C++ karşılığı
    CTask* SequenceCreateFirstSubTask(const CTaskComplexSequence* seq, const int32_t* pCurrentIdx)
    {
        CTask* pTask = seq->m_taskList.m_apTasks[*pCurrentIdx];
        return pTask ? pTask->Clone() : nullptr;
    }
}

eTaskType CTaskComplexSequence::GetTaskType_Impl() const {
    return TASK_COMPLEX_SEQUENCE;
}

CTask* CTaskComplexSequence::Clone_Impl() const {
    auto* pRaw = TaskPoolAlloc<CTaskComplexSequence>();
    // 0x00A20E80: CTaskComplexSequence::Ctor (CTaskList ctor sub_A1E5B0 pakette açılmamış)
    auto* pClone = pRaw ? Core::Hook::CallMethod<CTaskComplexSequence*>(0x00A20E80, pRaw) : nullptr;
    if (!pClone)
        return nullptr;

    // 0x00A1E630: CTaskList::Copy
    for (int32_t i = 0; i < 16; ++i)
        pClone->m_taskList.m_apTasks[i] = m_taskList.m_apTasks[i] ? m_taskList.m_apTasks[i]->Clone() : nullptr;

    pClone->m_nRepeatMode       = m_nRepeatMode;
    pClone->m_nCurrentTaskIndex = m_nCurrentTaskIndex;
    return pClone;
}

CTask* CTaskComplexSequence::CreateNextSubTask_Impl(CPed* /*pPed*/) {
    return SequenceCreateNextSubTask(this, &m_nCurrentTaskIndex, &m_nRepeatCounter);
}

CTask* CTaskComplexSequence::CreateFirstSubTask_Impl(CPed* /*pPed*/) {
    return SequenceCreateFirstSubTask(this, &m_nCurrentTaskIndex);
}

CTaskComplexSequence* CTaskComplexSequence::ScalarDtor_Impl(uint8_t flags) {
    // 0x00A20EB0: alt yordamlar sub_A1E6A0 / sub_A20E70 pakette açılmadığı için korundu
    Core::Hook::CallMethod<void>(0x00A20EB0, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexUseSequence::GetTaskType_Impl() const {
    return TASK_COMPLEX_USE_SEQUENCE;
}

CTask* CTaskComplexUseSequence::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexUseSequence>();
    if (!pClone)
        return nullptr;

    // 0x00A1F020 (sub_A1F020): CTaskComplexUseSequence::Ctor
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00D86B94);
    pClone->m_nSequenceId       = m_nSequenceId;
    pClone->m_nCurrentTaskIndex = 0;
    pClone->m_nSubSequenceIndex = -1;
    pClone->m_nRepeatCounter    = 0;
    pClone->m_bActive           = true;
    ++GetSequenceTable()[m_nSequenceId].m_nRefCount;

    pClone->m_nCurrentTaskIndex = m_nCurrentTaskIndex;
    pClone->m_nSubSequenceIndex = m_nSubSequenceIndex;
    pClone->m_bActive           = m_bActive;
    return pClone;
}

CTask* CTaskComplexUseSequence::CreateNextSubTask_Impl(CPed* /*pPed*/) {
    if (m_nSequenceId == -1)
        return nullptr;
    CTaskComplexSequence* pSeq = &GetSequenceTable()[m_nSequenceId];
    return SequenceCreateNextSubTask(pSeq, &m_nCurrentTaskIndex, &m_nRepeatCounter);
}

CTask* CTaskComplexUseSequence::CreateFirstSubTask_Impl(CPed* /*pPed*/) {
    if (m_nSequenceId == -1)
        return nullptr;
    CTaskComplexSequence* pSeq = &GetSequenceTable()[m_nSequenceId];
    CTask* pSub = SequenceCreateFirstSubTask(pSeq, &m_nCurrentTaskIndex);
    if (m_nSubSequenceIndex != -1 && pSub && pSub->GetTaskType() == TASK_COMPLEX_USE_SEQUENCE) {
        auto* pChildSeq = static_cast<CTaskComplexUseSequence*>(pSub);
        pChildSeq->m_nCurrentTaskIndex = m_nSubSequenceIndex;
        pChildSeq->m_nSubSequenceIndex = -1;
    }
    return pSub;
}

CTaskComplexUseSequence* CTaskComplexUseSequence::ScalarDtor_Impl(uint8_t flags) {
    // 0x00A21180: refCount sıfırlandığında sub_A1E6A0 çağrısı içerir (sub_A1E6A0 pakette açılmamış)
    Core::Hook::CallMethod<void>(0x00A21180, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexControlMovement::GetTaskType_Impl() const {
    return TASK_COMPLEX_CONTROL_MOVEMENT;
}

CTask* CTaskComplexControlMovement::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexControlMovement>();
    if (!pClone)
        return nullptr;
    CTask* pMainClone = m_pMainSubTask ? m_pMainSubTask->Clone() : nullptr;
    CTask* pMoveClone = m_pMoveTask    ? m_pMoveTask->Clone()    : nullptr;
    // 0x00A1D830: CTaskComplexControlMovement::Ctor (pakette açılmamış)
    return Core::Hook::CallMethod<CTask*>(
        0x00A1D830, pClone, pMoveClone, pMainClone, m_nTerminateMode, m_fMaxDuration);
}

CTaskComplexControlMovement* CTaskComplexControlMovement::ScalarDtor_Impl(uint8_t flags) {
    // 0x00A1D880 (sub_A1D880): m_pMoveTask ve m_pMainSubTask'i silip CTaskComplex::Destructor çağırır
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00D8664C);
    DeleteTaskViaVTable(m_pMoveTask);
    DeleteTaskViaVTable(m_pMainSubTask);
    CTaskComplex::Destructor();
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexSearchWander::GetTaskType_Impl() const {
    return (m_fElapsedTime <= 20.0f) ? TASK_COMPLEX_SEARCH_WANDER_ACTIVE : TASK_COMPLEX_SEARCH_WANDER_EXPIRED;
}

CTask* CTaskComplexSearchWander::Clone_Impl() const {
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
    m_fElapsedTime += CTimer::ms_fFrameTimeStep;
    return m_pSubTask;
}

CTaskComplexSearchWander* CTaskComplexSearchWander::ScalarDtor_Impl(uint8_t flags) {
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00E9F594);
    CTaskComplex::Destructor();
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCop::GetTaskType_Impl() const { return TASK_COMPLEX_COP; }
CTask* CTaskComplexCop::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexCop>();
    if (!pClone) return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00E9F4E4);
    pClone->m_bFlag14      = false;
    pClone->m_bStoppingCar = false;
    return pClone;
}
double CTaskComplexCop::GetScore_Impl(CPed* /*pPed*/) {
    if (!m_pSubTask || m_pSubTask->GetTaskType() == TASK_COMPLEX_WANDER)
        return 25.0;
    return -1.0;
}
CTaskComplexCop* CTaskComplexCop::ScalarDtor_Impl(uint8_t flags) {
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00E9F4E4);
    CTaskComplex::Destructor();
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCopHelicopter::GetTaskType_Impl() const { return TASK_COMPLEX_COP_HELICOPTER; }
CTask* CTaskComplexCopHelicopter::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexCopHelicopter>();
    if (!pClone) return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00E9F134);
    pClone->m_fHoverTimer     = 0.0f;
    pClone->m_nCooldownFrames = 0;
    return pClone;
}
CTaskComplexCopHelicopter* CTaskComplexCopHelicopter::ScalarDtor_Impl(uint8_t flags) {
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00E9F134);
    CTaskComplex::Destructor();
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexFallAndGetUp::GetTaskType_Impl() const { return TASK_COMPLEX_FALL_AND_GET_UP; }
CTask* CTaskComplexFallAndGetUp::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexFallAndGetUp>();
    if (!pClone) return nullptr;
    // 0x00C73A00: CTaskComplexFallAndGetUp::Ctor (vtable sayısal adresi pakette verilmediği için korundu)
    return Core::Hook::CallMethod<CTask*>(0x00C73A00, pClone, m_nAnimGroupId, m_nAnimId, m_nOnGroundMs);
}
CTask* CTaskComplexFallAndGetUp::CreateFirstSubTask_Impl(CPed* /*pPed*/) {
    auto* pFall = TaskPoolAllocRaw();
    if (!pFall) return nullptr;
    // 0x00C73720: CTaskSimpleFall::Ctor (CTaskSimple::Ctor 0x00A28AD0 bağımlılığı nedeniyle korundu)
    return Core::Hook::CallMethod<CTask*>(0x00C73720, pFall, m_nAnimGroupId, m_nAnimId, m_nOnGroundMs);
}
CTask* CTaskComplexFallAndGetUp::CreateNextSubTask_Impl(CPed* /*pPed*/) {
    const int32_t subType = m_pSubTask->GetTaskType();
    // 0x00C740E0: havuz ayırıcısı sub_439CB0 açılmadığı için korundu
    if (subType == TASK_SIMPLE_GET_UP)
        return Core::Hook::CallMethod<CTask*>(0x00C740E0, this, TASK_FINISHED);
    if (subType == TASK_SIMPLE_FALL)
        return Core::Hook::CallMethod<CTask*>(0x00C740E0, this, TASK_SIMPLE_GET_UP);
    return nullptr;
}
CTaskComplexFallAndGetUp* CTaskComplexFallAndGetUp::ScalarDtor_Impl(uint8_t flags) {
    // 0x00C73A30: vtable adresi pakette sayısal olarak yer almadığı için korundu
    Core::Hook::CallMethod<void>(0x00C73A30, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexGetUpAndStandStill::GetTaskType_Impl() const { return TASK_COMPLEX_GET_UP_AND_STAND_STILL; }
CTask* CTaskComplexGetUpAndStandStill::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexGetUpAndStandStill>();
    if (!pClone) return nullptr;
    // 0x00C73AB0: vtable adresi pakette sayısal olarak yer almadığı için korundu
    return Core::Hook::CallMethod<CTask*>(0x00C73AB0, pClone);
}
CTask* CTaskComplexGetUpAndStandStill::CreateNextSubTask_Impl(CPed* /*pPed*/) {
    const int32_t subType = m_pSubTask->GetTaskType();
    // 0x00C74150: sub_439CB0 ve sub_A1D730 açılmadığı için korundu
    if (subType == TASK_SIMPLE_STAND_STILL)
        return Core::Hook::CallMethod<CTask*>(0x00C74150, this, TASK_FINISHED);
    if (subType == TASK_SIMPLE_GET_UP) {
        const int32_t getUpState = static_cast<CTaskSimpleGetUp*>(m_pSubTask)->m_nState;
        if (getUpState == 3)
            return Core::Hook::CallMethod<CTask*>(0x00C74150, this, TASK_SIMPLE_STAND_STILL);
        return Core::Hook::CallMethod<CTask*>(0x00C74150, this, TASK_FINISHED);
    }
    return nullptr;
}
CTaskComplexGetUpAndStandStill* CTaskComplexGetUpAndStandStill::ScalarDtor_Impl(uint8_t flags) {
    // 0x00C73AE0: vtable adresi pakette sayısal olarak yer almadığı için korundu
    Core::Hook::CallMethod<void>(0x00C73AE0, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexWaitForMyCarToStop::GetTaskType_Impl() const { return TASK_COMPLEX_WAIT_FOR_MY_CAR_TO_STOP; }
CTask* CTaskComplexWaitForMyCarToStop::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexWaitForMyCarToStop>();
    if (!pClone) return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00D6EF24);
    return pClone;
}

eTaskType CTaskComplexWaitForDoorToBeOpen::GetTaskType_Impl() const { return TASK_COMPLEX_WAIT_FOR_DOOR_TO_BE_OPEN; }
CTask* CTaskComplexWaitForDoorToBeOpen::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexWaitForDoorToBeOpen>();
    if (!pClone) return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00D6EF84);
    pClone->m_nDoorIndex = m_nDoorIndex;
    return pClone;
}

eTaskType CTaskComplexDriveWanderForTime::GetTaskType_Impl() const { return TASK_COMPLEX_DRIVE_WANDER_FOR_TIME; }
CTask* CTaskComplexDriveWanderForTime::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexDriveWanderForTime>();
    if (!pClone) return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00D6EFE4);
    pClone->m_fDuration = m_fDuration;
    return pClone;
}

CTask* CTaskComplexWaitForTime::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexWaitForTime>();
    if (!pClone) return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00D6F044);
    pClone->m_fDuration = m_fDuration;
    return pClone;
}

CTask* CTaskComplexWaitTillItsOkToStop::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexWaitTillItsOkToStop>();
    if (!pClone) return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00D6F0A4);
    return pClone;
}

eTaskType CTaskComplexWaitForSteppingOut::GetTaskType_Impl() const { return TASK_COMPLEX_WAIT_FOR_STEPPING_OUT; }
CTask* CTaskComplexWaitForSteppingOut::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexWaitForSteppingOut>();
    if (!pClone) return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00D87FE4);
    pClone->m_nTimeoutMs = m_nTimeoutMs;
    return pClone;
}

eTaskType CTaskComplexUseMobilePhoneAndMovement::GetTaskType_Impl() const { return TASK_COMPLEX_USE_MOBILE_PHONE_AND_MOVEMENT; }
CTask* CTaskComplexUseMobilePhoneAndMovement::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexUseMobilePhoneAndMovement>();
    if (!pClone) return nullptr;
    pClone->CTaskComplex::Constructor();
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00DAD804);
    pClone->m_nDurationMs = m_nDurationMs;
    return pClone;
}
CTaskComplexUseMobilePhoneAndMovement* CTaskComplexUseMobilePhoneAndMovement::ScalarDtor_Impl(uint8_t flags) {
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00DAD804);
    CTaskComplex::Destructor();
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexPlayerSettingsTask::GetTaskType_Impl() const { return TASK_COMPLEX_PLAYER_SETTINGS_TASK; }
CTask* CTaskComplexPlayerSettingsTask::Clone_Impl() const {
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
    // 0x009AE610: CStreaming::HasModelLoaded / CModelInfo::GetModelInfo bağımlılığı nedeniyle korundu
    Core::Hook::CallMethod<void>(0x009AE610, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexStuckInAir::GetTaskType_Impl() const { return TASK_COMPLEX_STUCK_IN_AIR; }
CTask* CTaskComplexStuckInAir::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexStuckInAir>();
    if (!pClone) return nullptr;
    // 0x00CBC230: vtable adresi pakette sayısal olarak yer almadığı için korundu
    return Core::Hook::CallMethod<CTask*>(0x00CBC230, pClone);
}
CTaskComplexStuckInAir* CTaskComplexStuckInAir::ScalarDtor_Impl(uint8_t flags) {
    // 0x00CBC260: vtable adresi pakette sayısal olarak yer almadığı için korundu
    Core::Hook::CallMethod<void>(0x00CBC260, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexNM::GetTaskType_Impl() const { return TASK_COMPLEX_NM; }
CTask* CTaskComplexNM::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexNM>();
    if (!pClone) return nullptr;
    CTask* pSubClone = m_pPendingNMTask ? m_pPendingNMTask->Clone() : nullptr;
    // 0x00C5DBE0: CTaskComplexNM::Ctor (pakette açılmamış)
    return Core::Hook::CallMethod<CTask*>(
        0x00C5DBE0, pClone, m_nMinTimeMs, m_nMaxTimeMs, pSubClone, m_fBlendOutRate);
}
CTaskComplexNM* CTaskComplexNM::ScalarDtor_Impl(uint8_t flags) {
    // 0x00C5DC30: vtable adresi pakette sayısal olarak yer almadığı için korundu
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
