#include "StdInc.h"
#include "Core/Log.h"
#include "Game/TasksVehicle.h"
#include "Game/TasksSimple.h"

// ============================================================================
// CTaskComplexNewGetInVehicle
// ============================================================================
eTaskType CTaskComplexNewGetInVehicle::GetTaskType_Impl() const {
    Core::Log::InfoOnce("CTaskComplexNewGetInVehicle::GetTaskType_Impl", "[TASK] CTaskComplexNewGetInVehicle::GetTaskType_Impl");
    return TASK_COMPLEX_NEW_GET_IN_VEHICLE;
}

CTask* CTaskComplexNewGetInVehicle::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexNewGetInVehicle::Clone_Impl", "[TASK] CTaskComplexNewGetInVehicle::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexNewGetInVehicle>();
    if (!pClone)
        return nullptr;

    auto* pResult = Core::Hook::CallMethod<CTaskComplexNewGetInVehicle*>(
        0x00A2BCF0, pClone, m_pVehicle, m_nTargetSeat, m_nTargetState, m_nVehicleFlags, m_fTimer);
    if (pResult) {
        pResult->m_nMoveBlendState = m_nMoveBlendState;
        pResult->m_nUnk50          = m_nUnk50;
        pResult->m_nUnk54          = m_nUnk54;
        pResult->m_bFlag32         = m_bFlag32;
        pResult->m_bFlag31         = m_bFlag31;
    }
    return pResult;
}

bool CTaskComplexNewGetInVehicle::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    Core::Log::InfoOnce("CTaskComplexNewGetInVehicle::MakeAbortable_Impl", "[TASK] CTaskComplexNewGetInVehicle::MakeAbortable_Impl");
    if (pEvent) {
        auto* pVtbl = *reinterpret_cast<void***>(const_cast<CEvent*>(pEvent));
        auto  getType = reinterpret_cast<int32_t(__thiscall*)(const CEvent*)>(pVtbl[1]);
        const void* pEvtVehicle = *reinterpret_cast<void* const*>(
            reinterpret_cast<const uint8_t*>(pEvent) + 0x0C);
        if (getType(pEvent) == 54 && pEvtVehicle == m_pVehicle) {
            ++(*reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(const_cast<CEvent*>(pEvent)) + 0x04));
            return false;
        }
    }

    if (!AbortSubTaskIfActive(m_pSubTask, pPed, priority, pEvent))
        return false;

    auto* pPedBytes = reinterpret_cast<uint8_t*>(pPed);
    if ((pPedBytes[0x26C] & 4u) == 0) {
        if ((pPedBytes[0x1E2] & 0x0Fu) != 0) {
            auto* pPedVtbl = *reinterpret_cast<void***>(pPed);
            reinterpret_cast<void(__thiscall*)(CPed*, int32_t)>(pPedVtbl[69])(pPed, 1);
        }
        if (m_pVehicle) {
            auto* pVehBytes = reinterpret_cast<uint8_t*>(m_pVehicle);
            if (*reinterpret_cast<int32_t*>(pVehBytes + 0x1354) == 1)
                pVehBytes[0x1360] &= ~8u;
        }
    }
    return true;
}

CTaskComplexNewGetInVehicle* CTaskComplexNewGetInVehicle::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexNewGetInVehicle::ScalarDtor_Impl", "[TASK] CTaskComplexNewGetInVehicle::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00A2BD70, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

// ============================================================================
// CTaskComplexOpen/Close/Clear/Climb/Exit Vehicle Subtasks
// ============================================================================
eTaskType CTaskComplexOpenVehicleDoor::GetTaskType_Impl() const { return TASK_COMPLEX_OPEN_VEHICLE_DOOR; }
CTask* CTaskComplexOpenVehicleDoor::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexOpenVehicleDoor::Clone_Impl", "[TASK] CTaskComplexOpenVehicleDoor::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexOpenVehicleDoor>();
    if (!pClone) return nullptr;
    auto* pRes = Core::Hook::CallMethod<CTaskComplexOpenVehicleDoor*>(
        0x00A2C460, pClone, m_pVehicle, m_nTargetSeat, m_nDoorIndex, m_nVehicleFlags);
    if (pRes) pRes->m_nMoveBlendState = m_nMoveBlendState;
    return pRes;
}
CTaskComplexOpenVehicleDoor* CTaskComplexOpenVehicleDoor::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexOpenVehicleDoor::ScalarDtor_Impl", "[TASK] CTaskComplexOpenVehicleDoor::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00A2C4B0, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCloseVehicleDoor::GetTaskType_Impl() const { return TASK_COMPLEX_CLOSE_VEHICLE_DOOR; }
CTask* CTaskComplexCloseVehicleDoor::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexCloseVehicleDoor::Clone_Impl", "[TASK] CTaskComplexCloseVehicleDoor::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexCloseVehicleDoor>();
    if (!pClone) return nullptr;
    auto* pRes = Core::Hook::CallMethod<CTaskComplexCloseVehicleDoor*>(
        0x00A2C550, pClone, m_pRefVehicle, m_nTargetSeat, m_nCloseMode);
    if (pRes) pRes->m_nMoveBlendState = m_nMoveBlendState;
    return pRes;
}
CTaskComplexCloseVehicleDoor* CTaskComplexCloseVehicleDoor::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexCloseVehicleDoor::ScalarDtor_Impl", "[TASK] CTaskComplexCloseVehicleDoor::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00A2C5C0, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexClearVehicleSeat::GetTaskType_Impl() const { return TASK_COMPLEX_CLEAR_VEHICLE_SEAT; }
CTask* CTaskComplexClearVehicleSeat::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexClearVehicleSeat::Clone_Impl", "[TASK] CTaskComplexClearVehicleSeat::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexClearVehicleSeat>();
    if (!pClone) return nullptr;
    auto* pRes = Core::Hook::CallMethod<CTaskComplexClearVehicleSeat*>(
        0x00A2C600, pClone, m_pVehicle, m_nTargetSeat, m_nDoorIndex, m_nClearMode, m_nVehicleFlags);
    if (pRes) pRes->m_nMoveBlendState = m_nMoveBlendState;
    return pRes;
}
CTaskComplexClearVehicleSeat* CTaskComplexClearVehicleSeat::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexClearVehicleSeat::ScalarDtor_Impl", "[TASK] CTaskComplexClearVehicleSeat::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00A2C650, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexClimbIntoVehicle::GetTaskType_Impl() const { return TASK_COMPLEX_CLIMB_INTO_VEHICLE; }
CTask* CTaskComplexClimbIntoVehicle::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexClimbIntoVehicle::Clone_Impl", "[TASK] CTaskComplexClimbIntoVehicle::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexClimbIntoVehicle>();
    if (!pClone) return nullptr;
    auto* pRes = Core::Hook::CallMethod<CTaskComplexClimbIntoVehicle*>(
        0x00A2C6C0, pClone, m_pVehicle, m_nTargetSeat, m_nDoorIndex, m_nVehicleFlags);
    if (pRes) pRes->m_nMoveBlendState = m_nMoveBlendState;
    return pRes;
}
CTaskComplexClimbIntoVehicle* CTaskComplexClimbIntoVehicle::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexClimbIntoVehicle::ScalarDtor_Impl", "[TASK] CTaskComplexClimbIntoVehicle::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00A2C710, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexNewExitVehicle::GetTaskType_Impl() const { return TASK_COMPLEX_NEW_EXIT_VEHICLE; }
CTask* CTaskComplexNewExitVehicle::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexNewExitVehicle::Clone_Impl", "[TASK] CTaskComplexNewExitVehicle::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexNewExitVehicle>();
    if (!pClone) return nullptr;
    auto* pRes = Core::Hook::CallMethod<CTaskComplexNewExitVehicle*>(
        0x00A2C920, pClone, m_pVehicle, m_nVehicleFlags, m_fDelaySeconds, m_pThreatEntity);
    if (pRes) {
        pRes->m_nMoveBlendState = m_nMoveBlendState;
        pRes->m_vecExitOffset   = m_vecExitOffset;
    }
    return pRes;
}
bool CTaskComplexNewExitVehicle::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    Core::Log::InfoOnce("CTaskComplexNewExitVehicle::MakeAbortable_Impl", "[TASK] CTaskComplexNewExitVehicle::MakeAbortable_Impl");
    if (priority != 2 && m_nState == 24) {
        bool isUrgent = false;
        if (pEvent) {
            auto* pVtbl = *reinterpret_cast<void***>(const_cast<CEvent*>(pEvent));
            isUrgent = reinterpret_cast<bool(__thiscall*)(const CEvent*)>(pVtbl[6])(pEvent);
        }
        if (!isUrgent)
            return false;
    }

    if (!AbortSubTaskIfActive(m_pSubTask, pPed, priority, pEvent))
        return false;

    auto* pPedBytes = reinterpret_cast<uint8_t*>(pPed);
    if ((pPedBytes[0x26C] & 4u) == 0 && (pPedBytes[0x1E2] & 0x0Fu) != 0) {
        auto* pPedVtbl = *reinterpret_cast<void***>(pPed);
        reinterpret_cast<void(__thiscall*)(CPed*, int32_t)>(pPedVtbl[69])(pPed, 1);
    }
    return true;
}
CTaskComplexNewExitVehicle* CTaskComplexNewExitVehicle::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexNewExitVehicle::ScalarDtor_Impl", "[TASK] CTaskComplexNewExitVehicle::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00A2C9E0, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

// ============================================================================
// CTaskComplexLeaveAnyCar
// ============================================================================
eTaskType CTaskComplexLeaveAnyCar::GetTaskType_Impl() const {
    Core::Log::InfoOnce("CTaskComplexLeaveAnyCar::GetTaskType_Impl", "[TASK] CTaskComplexLeaveAnyCar::GetTaskType_Impl");
    return TASK_COMPLEX_LEAVE_ANY_CAR;
}

CTask* CTaskComplexLeaveAnyCar::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexLeaveAnyCar::Clone_Impl", "[TASK] CTaskComplexLeaveAnyCar::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexLeaveAnyCar>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00454360, pClone, m_nDelayMs, m_bCloseDoor, m_bFlag19, m_bJumpOut);
}

CTask* CTaskComplexLeaveAnyCar::CreateFirstSubTask_Impl(CPed* pPed) {
    Core::Log::InfoOnce("CTaskComplexLeaveAnyCar::CreateFirstSubTask_Impl", "[TASK] CTaskComplexLeaveAnyCar::CreateFirstSubTask_Impl");
    auto*     pPedBytes = reinterpret_cast<uint8_t*>(pPed);
    CVehicle* pVehicle  = *reinterpret_cast<CVehicle**>(pPedBytes + 0xB40);
    if (pVehicle && (pPedBytes[0x26C] & 4u) != 0) {
        uint32_t exitFlags = m_bJumpOut ? 128u : 384u;
        if (!m_bCloseDoor)
            exitFlags |= 0x40u;

        auto* pExitTask = TaskPoolAlloc<CTaskComplexNewExitVehicle>();
        if (!pExitTask)
            return nullptr;
        const float delaySec = static_cast<float>(m_nDelayMs) * 0.001f;
        return Core::Hook::CallMethod<CTask*>(0x00A2C920, pExitTask, pVehicle, exitFlags, delaySec, nullptr);
    }

    auto* pNone = TaskPoolAlloc<CTaskSimpleNone>();
    if (!pNone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x004484D0, pNone);
}

CTaskComplexLeaveAnyCar* CTaskComplexLeaveAnyCar::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexLeaveAnyCar::ScalarDtor_Impl", "[TASK] CTaskComplexLeaveAnyCar::ScalarDtor_Impl");
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00D59DD4);
    CTaskComplex::Destructor();
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

// ============================================================================
// CTaskComplexCarDriveTimed & CarDrive Family
// ============================================================================
eTaskType CTaskComplexCarDriveTimed::GetTaskType_Impl() const { return TASK_COMPLEX_CAR_DRIVE_TIMED; }
CTask* CTaskComplexCarDriveTimed::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexCarDriveTimed::Clone_Impl", "[TASK] CTaskComplexCarDriveTimed::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexCarDriveTimed>();
    if (!pClone) return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x009B78A0, pClone, m_pVehicle, m_nDurationMs);
}
CTask* CTaskComplexCarDriveTimed::CreateFirstSubTask_Impl(CPed* /*pPed*/) {
    Core::Log::InfoOnce("CTaskComplexCarDriveTimed::CreateFirstSubTask_Impl", "[TASK] CTaskComplexCarDriveTimed::CreateFirstSubTask_Impl");
    auto* pDriveBasic = TaskPoolAllocRaw();
    if (!pDriveBasic) return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x009B74F0, pDriveBasic, m_pVehicle, false);
}
CTask* CTaskComplexCarDriveTimed::ControlSubTask_Impl(CPed* pPed) {
    Core::Log::InfoOnce("CTaskComplexCarDriveTimed::ControlSubTask_Impl", "[TASK] CTaskComplexCarDriveTimed::ControlSubTask_Impl");
    if (!m_timer.m_bStarted)
        m_timer.Start(static_cast<uint32_t>(m_nDurationMs));
    if (m_timer.IsOutOfTime()) {
        if (AbortSubTaskIfActive(m_pSubTask, pPed, 1, nullptr))
            return nullptr;
    }
    return m_pSubTask;
}
CTaskComplexCarDriveTimed* CTaskComplexCarDriveTimed::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexCarDriveTimed::ScalarDtor_Impl", "[TASK] CTaskComplexCarDriveTimed::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x009B78F0, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCarDrive::GetTaskType_Impl() const { return TASK_COMPLEX_CAR_DRIVE; }
CTask* CTaskComplexCarDrive::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexCarDrive::Clone_Impl", "[TASK] CTaskComplexCarDrive::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexCarDrive>();
    if (!pClone) return nullptr;
    auto* pRes = Core::Hook::CallMethod<CTaskComplexCarDrive*>(
        0x009B7920, pClone, m_pVehicle,
        m_driveMission[0x27], m_nModelIndex, m_driveMission[0x28], m_bDrivingStyleFlag);
    if (pRes) pRes->m_bCanEnterAnyCar = m_bCanEnterAnyCar;
    return pRes;
}
CTaskComplexCarDrive* CTaskComplexCarDrive::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexCarDrive::ScalarDtor_Impl", "[TASK] CTaskComplexCarDrive::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x009B7A00, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCarDriveWander::GetTaskType_Impl() const { return TASK_COMPLEX_CAR_DRIVE_WANDER; }
CTask* CTaskComplexCarDriveWander::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexCarDriveWander::Clone_Impl", "[TASK] CTaskComplexCarDriveWander::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexCarDriveWander>();
    if (!pClone) return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x009B7AE0, pClone, m_pVehicle,
        static_cast<int8_t>(m_driveMission[0x28]), m_driveMission[0x27], m_bDrivingStyleFlag);
}
CTaskComplexCarDriveWander* CTaskComplexCarDriveWander::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexCarDriveWander::ScalarDtor_Impl", "[TASK] CTaskComplexCarDriveWander::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x009B7B20, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCarDriveMission::GetTaskType_Impl() const { return TASK_COMPLEX_CAR_DRIVE_MISSION; }
CTaskComplexCarDriveMission* CTaskComplexCarDriveMission::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexCarDriveMission::ScalarDtor_Impl", "[TASK] CTaskComplexCarDriveMission::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x009B7C50, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCarDriveMissionFleeScene::GetTaskType_Impl() const { return TASK_COMPLEX_CAR_DRIVE_MISSION_FLEE_SCENE; }
CTask* CTaskComplexCarDriveMissionFleeScene::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexCarDriveMissionFleeScene::Clone_Impl", "[TASK] CTaskComplexCarDriveMissionFleeScene::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexCarDriveMissionFleeScene>();
    if (!pClone) return nullptr;
    CEntity* pTarget = Core::Hook::CallMethod<CEntity*>(0x00A33550, const_cast<uint8_t*>(m_driveMission));
    return Core::Hook::CallMethod<CTask*>(0x0045A760, pClone, m_pVehicle, pTarget);
}
CTaskComplexCarDriveMissionFleeScene* CTaskComplexCarDriveMissionFleeScene::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexCarDriveMissionFleeScene::ScalarDtor_Impl", "[TASK] CTaskComplexCarDriveMissionFleeScene::ScalarDtor_Impl");
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00D816CC);
    Core::Hook::CallMethod<void>(0x009B7C50, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCarDriveMissionKillPed::GetTaskType_Impl() const { return TASK_COMPLEX_CAR_DRIVE_MISSION_KILL_PED; }
CTask* CTaskComplexCarDriveMissionKillPed::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskComplexCarDriveMissionKillPed::Clone_Impl", "[TASK] CTaskComplexCarDriveMissionKillPed::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskComplexCarDriveMissionKillPed>();
    if (!pClone) return nullptr;
    CEntity* pTarget = Core::Hook::CallMethod<CEntity*>(0x00A33550, const_cast<uint8_t*>(m_driveMission));
    return Core::Hook::CallMethod<CTask*>(0x0045A840, pClone, m_pVehicle, pTarget);
}
CTaskComplexCarDriveMissionKillPed* CTaskComplexCarDriveMissionKillPed::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskComplexCarDriveMissionKillPed::ScalarDtor_Impl", "[TASK] CTaskComplexCarDriveMissionKillPed::ScalarDtor_Impl");
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00D81734);
    Core::Hook::CallMethod<void>(0x009B7C50, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

// ============================================================================
// CTaskSimpleCarSetPedInVehicle / Out
// ============================================================================
eTaskType CTaskSimpleCarSetPedInVehicle::GetTaskType_Impl() const { return TASK_SIMPLE_CAR_SET_PED_IN_VEHICLE; }
CTask* CTaskSimpleCarSetPedInVehicle::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskSimpleCarSetPedInVehicle::Clone_Impl", "[TASK] CTaskSimpleCarSetPedInVehicle::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskSimpleCarSetPedInVehicle>();
    if (!pClone) return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A9CB60, pClone, m_pVehicle, m_nTargetDoor, m_bWarp, m_bDriverFlag);
}
CTaskSimpleCarSetPedInVehicle* CTaskSimpleCarSetPedInVehicle::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskSimpleCarSetPedInVehicle::ScalarDtor_Impl", "[TASK] CTaskSimpleCarSetPedInVehicle::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00A9CBB0, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskSimpleCarSetPedOut::GetTaskType_Impl() const { return TASK_SIMPLE_CAR_SET_PED_OUT; }
CTask* CTaskSimpleCarSetPedOut::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskSimpleCarSetPedOut::Clone_Impl", "[TASK] CTaskSimpleCarSetPedOut::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskSimpleCarSetPedOut>();
    if (!pClone) return nullptr;
    auto* pRes = Core::Hook::CallMethod<CTaskSimpleCarSetPedOut*>(
        0x00A9CFB0, pClone, m_pVehicle, m_nDoorIndex, m_bWarp, m_bResetDefault);
    if (pRes) {
        pRes->m_bSwitchOffAnim = m_bSwitchOffAnim;
        pRes->m_bKeepVelocity  = m_bKeepVelocity;
        pRes->m_bFallOut       = m_bFallOut;
        pRes->m_bSkipCleanup   = m_bSkipCleanup;
    }
    return pRes;
}
CTaskSimpleCarSetPedOut* CTaskSimpleCarSetPedOut::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskSimpleCarSetPedOut::ScalarDtor_Impl", "[TASK] CTaskSimpleCarSetPedOut::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00A9D020, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

void InstallTasksVehicleHooks() {
    Core::Hook::Install(0x004F0280, &CTaskComplexNewGetInVehicle::GetTaskType_Impl);
    Core::Hook::Install(0x00A2DB90, &CTaskComplexNewGetInVehicle::Clone_Impl);
    Core::Hook::Install(0x00A2CC00, &CTaskComplexNewGetInVehicle::MakeAbortable_Impl);
    Core::Hook::Install(0x00A33240, &CTaskComplexNewGetInVehicle::ScalarDtor_Impl);

    Core::Hook::Install(0x00A2C4A0, &CTaskComplexOpenVehicleDoor::GetTaskType_Impl);
    Core::Hook::Install(0x00A30680, &CTaskComplexOpenVehicleDoor::Clone_Impl);
    Core::Hook::Install(0x00A33270, &CTaskComplexOpenVehicleDoor::ScalarDtor_Impl);

    Core::Hook::Install(0x00A2C5A0, &CTaskComplexCloseVehicleDoor::GetTaskType_Impl);
    Core::Hook::Install(0x00A30B90, &CTaskComplexCloseVehicleDoor::Clone_Impl);
    Core::Hook::Install(0x00A332A0, &CTaskComplexCloseVehicleDoor::ScalarDtor_Impl);

    Core::Hook::Install(0x00A2C640, &CTaskComplexClearVehicleSeat::GetTaskType_Impl);
    Core::Hook::Install(0x00A30D60, &CTaskComplexClearVehicleSeat::Clone_Impl);
    Core::Hook::Install(0x00A332D0, &CTaskComplexClearVehicleSeat::ScalarDtor_Impl);

    Core::Hook::Install(0x00A2C700, &CTaskComplexClimbIntoVehicle::GetTaskType_Impl);
    Core::Hook::Install(0x00A313C0, &CTaskComplexClimbIntoVehicle::Clone_Impl);
    Core::Hook::Install(0x00A33300, &CTaskComplexClimbIntoVehicle::ScalarDtor_Impl);

    Core::Hook::Install(0x00A2C9D0, &CTaskComplexNewExitVehicle::GetTaskType_Impl);
    Core::Hook::Install(0x00A31A30, &CTaskComplexNewExitVehicle::Clone_Impl);
    Core::Hook::Install(0x00A2D960, &CTaskComplexNewExitVehicle::MakeAbortable_Impl);
    Core::Hook::Install(0x00A33330, &CTaskComplexNewExitVehicle::ScalarDtor_Impl);

    Core::Hook::Install(0x00454400, &CTaskComplexLeaveAnyCar::GetTaskType_Impl);
    Core::Hook::Install(0x00454390, &CTaskComplexLeaveAnyCar::Clone_Impl);
    Core::Hook::Install(0x009BAC60, &CTaskComplexLeaveAnyCar::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x00454410, &CTaskComplexLeaveAnyCar::ScalarDtor_Impl);

    Core::Hook::Install(0x009B78E0, &CTaskComplexCarDriveTimed::GetTaskType_Impl);
    Core::Hook::Install(0x009BA8A0, &CTaskComplexCarDriveTimed::Clone_Impl);
    Core::Hook::Install(0x009BA8D0, &CTaskComplexCarDriveTimed::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x009B8880, &CTaskComplexCarDriveTimed::ControlSubTask_Impl);
    Core::Hook::Install(0x009BD440, &CTaskComplexCarDriveTimed::ScalarDtor_Impl);

    Core::Hook::Install(0x009B7990, &CTaskComplexCarDrive::GetTaskType_Impl);
    Core::Hook::Install(0x009BA900, &CTaskComplexCarDrive::Clone_Impl);
    Core::Hook::Install(0x009BD470, &CTaskComplexCarDrive::ScalarDtor_Impl);

    Core::Hook::Install(0x009B7B10, &CTaskComplexCarDriveWander::GetTaskType_Impl);
    Core::Hook::Install(0x009BA950, &CTaskComplexCarDriveWander::Clone_Impl);
    Core::Hook::Install(0x009BD910, &CTaskComplexCarDriveWander::ScalarDtor_Impl);

    Core::Hook::Install(0x009B7C40, &CTaskComplexCarDriveMission::GetTaskType_Impl);
    Core::Hook::Install(0x009BD9A0, &CTaskComplexCarDriveMission::ScalarDtor_Impl);

    Core::Hook::Install(0x0045A7F0, &CTaskComplexCarDriveMissionFleeScene::GetTaskType_Impl);
    Core::Hook::Install(0x0045A7B0, &CTaskComplexCarDriveMissionFleeScene::Clone_Impl);
    Core::Hook::Install(0x0045A800, &CTaskComplexCarDriveMissionFleeScene::ScalarDtor_Impl);

    Core::Hook::Install(0x0045A8D0, &CTaskComplexCarDriveMissionKillPed::GetTaskType_Impl);
    Core::Hook::Install(0x0045A890, &CTaskComplexCarDriveMissionKillPed::Clone_Impl);
    Core::Hook::Install(0x0045A8E0, &CTaskComplexCarDriveMissionKillPed::ScalarDtor_Impl);

    Core::Hook::Install(0x00A9CBA0, &CTaskSimpleCarSetPedInVehicle::GetTaskType_Impl);
    Core::Hook::Install(0x00A9FA60, &CTaskSimpleCarSetPedInVehicle::Clone_Impl);
    Core::Hook::Install(0x00AA2D30, &CTaskSimpleCarSetPedInVehicle::ScalarDtor_Impl);

    Core::Hook::Install(0x00A9D000, &CTaskSimpleCarSetPedOut::GetTaskType_Impl);
    Core::Hook::Install(0x00A9FB10, &CTaskSimpleCarSetPedOut::Clone_Impl);
    Core::Hook::Install(0x00AA2DC0, &CTaskSimpleCarSetPedOut::ScalarDtor_Impl);
}
