#include "StdInc.h"
#include "Game/TasksVehicle.h"
#include "Game/TasksSimple.h"
#include "Game/Entity.h"

namespace
{

int32_t GetEventType(const CEvent* pEvent) {
    auto* pVtbl = *reinterpret_cast<void***>(const_cast<CEvent*>(pEvent));
    return reinterpret_cast<int32_t(__thiscall*)(const CEvent*)>(pVtbl[1])(pEvent);
}

bool IsEventUrgent(const CEvent* pEvent) {
    auto* pVtbl = *reinterpret_cast<void***>(const_cast<CEvent*>(pEvent));
    return reinterpret_cast<bool(__thiscall*)(const CEvent*)>(pVtbl[6])(pEvent);
}

void AbortPedExitFlag69(CPed* pPed) {
    auto* pPedVtbl = *reinterpret_cast<void***>(pPed);
    reinterpret_cast<void(__thiscall*)(CPed*, int32_t)>(pPedVtbl[69])(pPed, 1);
}

} // namespace

// ============================================================================
// CTaskComplexNewGetInVehicle
// ============================================================================
eTaskType CTaskComplexNewGetInVehicle::GetTaskType_Impl() const {
    return TASK_COMPLEX_NEW_GET_IN_VEHICLE;
}

CTask* CTaskComplexNewGetInVehicle::Clone_Impl() const {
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
    if (pEvent != nullptr) {
        const void* pEvtVehicle = *reinterpret_cast<void* const*>(
            reinterpret_cast<const uint8_t*>(pEvent) + 0x0C);
        if (GetEventType(pEvent) == 54 && pEvtVehicle == m_pVehicle) {
            ++(*reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(const_cast<CEvent*>(pEvent)) + 0x04));
            return false;
        }
    }

    if (!AbortSubTaskIfActive(m_pSubTask, pPed, priority, pEvent))
        return false;

    auto* pPedBytes = reinterpret_cast<uint8_t*>(pPed);
    if ((pPedBytes[0x26C] & 4u) == 0) {
        if ((pPedBytes[0x1E2] & 0x0Fu) != 0)
            AbortPedExitFlag69(pPed);
        if (m_pVehicle != nullptr) {
            auto* pVehBytes = reinterpret_cast<uint8_t*>(m_pVehicle);
            if (*reinterpret_cast<int32_t*>(pVehBytes + 0x1354) == 1)
                pVehBytes[0x1360] &= ~8u;
        }
    }
    return true;
}

CTaskComplexNewGetInVehicle* CTaskComplexNewGetInVehicle::ScalarDtor_Impl(uint8_t flags) {
    // 0x00A2BD70 sets unprovided subclass vtable and jumps to unhooked sub_A2BC40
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
    auto* pClone = TaskPoolAlloc<CTaskComplexOpenVehicleDoor>();
    if (!pClone) return nullptr;
    auto* pRes = Core::Hook::CallMethod<CTaskComplexOpenVehicleDoor*>(
        0x00A2C460, pClone, m_pVehicle, m_nTargetSeat, m_nDoorIndex, m_nVehicleFlags);
    if (pRes) pRes->m_nMoveBlendState = m_nMoveBlendState;
    return pRes;
}
CTaskComplexOpenVehicleDoor* CTaskComplexOpenVehicleDoor::ScalarDtor_Impl(uint8_t flags) {
    // 0x00A2C4B0 sets unprovided vtable and jumps to unhooked sub_A2BC40
    Core::Hook::CallMethod<void>(0x00A2C4B0, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCloseVehicleDoor::GetTaskType_Impl() const { return TASK_COMPLEX_CLOSE_VEHICLE_DOOR; }
CTask* CTaskComplexCloseVehicleDoor::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexCloseVehicleDoor>();
    if (!pClone) return nullptr;
    auto* pRes = Core::Hook::CallMethod<CTaskComplexCloseVehicleDoor*>(
        0x00A2C550, pClone, m_pRefVehicle, m_nTargetSeat, m_nCloseMode);
    if (pRes) pRes->m_nMoveBlendState = m_nMoveBlendState;
    return pRes;
}
CTaskComplexCloseVehicleDoor* CTaskComplexCloseVehicleDoor::ScalarDtor_Impl(uint8_t flags) {
    // 0x00A2C5C0 sets unprovided vtable and jumps to unhooked sub_A2BC40
    Core::Hook::CallMethod<void>(0x00A2C5C0, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexClearVehicleSeat::GetTaskType_Impl() const { return TASK_COMPLEX_CLEAR_VEHICLE_SEAT; }
CTask* CTaskComplexClearVehicleSeat::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexClearVehicleSeat>();
    if (!pClone) return nullptr;
    auto* pRes = Core::Hook::CallMethod<CTaskComplexClearVehicleSeat*>(
        0x00A2C600, pClone, m_pVehicle, m_nTargetSeat, m_nDoorIndex, m_nClearMode, m_nVehicleFlags);
    if (pRes) pRes->m_nMoveBlendState = m_nMoveBlendState;
    return pRes;
}
CTaskComplexClearVehicleSeat* CTaskComplexClearVehicleSeat::ScalarDtor_Impl(uint8_t flags) {
    // 0x00A2C650 sets unprovided vtable and jumps to unhooked sub_A2BC40
    Core::Hook::CallMethod<void>(0x00A2C650, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexClimbIntoVehicle::GetTaskType_Impl() const { return TASK_COMPLEX_CLIMB_INTO_VEHICLE; }
CTask* CTaskComplexClimbIntoVehicle::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexClimbIntoVehicle>();
    if (!pClone) return nullptr;
    auto* pRes = Core::Hook::CallMethod<CTaskComplexClimbIntoVehicle*>(
        0x00A2C6C0, pClone, m_pVehicle, m_nTargetSeat, m_nDoorIndex, m_nVehicleFlags);
    if (pRes) pRes->m_nMoveBlendState = m_nMoveBlendState;
    return pRes;
}
CTaskComplexClimbIntoVehicle* CTaskComplexClimbIntoVehicle::ScalarDtor_Impl(uint8_t flags) {
    // 0x00A2C710 sets unprovided vtable and jumps to unhooked sub_A2BC40
    Core::Hook::CallMethod<void>(0x00A2C710, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexNewExitVehicle::GetTaskType_Impl() const { return TASK_COMPLEX_NEW_EXIT_VEHICLE; }
CTask* CTaskComplexNewExitVehicle::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexNewExitVehicle>();
    if (!pClone) return nullptr;
    // 0x00A2C920 calls unhooked sub_A2BBE0, sub_A34470, sub_A2BC90 and sets unprovided vtable
    auto* pRes = Core::Hook::CallMethod<CTaskComplexNewExitVehicle*>(
        0x00A2C920, pClone, m_pVehicle, m_nVehicleFlags, m_fDelaySeconds, m_pThreatEntity);
    if (pRes) {
        pRes->m_nMoveBlendState = m_nMoveBlendState;
        pRes->m_vecExitOffset   = m_vecExitOffset;
    }
    return pRes;
}
bool CTaskComplexNewExitVehicle::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (priority != 2 && m_nState == 24) {
        const bool isUrgent = (pEvent != nullptr) && IsEventUrgent(pEvent);
        if (!isUrgent)
            return false;
    }

    if (!AbortSubTaskIfActive(m_pSubTask, pPed, priority, pEvent))
        return false;

    const auto* pPedBytes = reinterpret_cast<const uint8_t*>(pPed);
    if ((pPedBytes[0x26C] & 4u) == 0 && (pPedBytes[0x1E2] & 0x0Fu) != 0)
        AbortPedExitFlag69(pPed);
    return true;
}
CTaskComplexNewExitVehicle* CTaskComplexNewExitVehicle::ScalarDtor_Impl(uint8_t flags) {
    // 0x00A2C9E0 calls unhooked sub_A33820 and sub_A2BC40 and sets unprovided vtable
    Core::Hook::CallMethod<void>(0x00A2C9E0, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

// ============================================================================
// CTaskComplexLeaveAnyCar
// ============================================================================
// 0x00454360
CTaskComplexLeaveAnyCar* CTaskComplexLeaveAnyCar::Ctor_Impl(
    int32_t delayMs, bool closeDoor, bool flag19, bool jumpOut) {
    Core::Hook::CallMethod<void>(0x00A28AF0, this);
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00D59DD4);
    m_nDelayMs   = delayMs;
    m_bCloseDoor = closeDoor;
    m_bFlag19    = flag19;
    m_bJumpOut   = jumpOut;
    return this;
}

eTaskType CTaskComplexLeaveAnyCar::GetTaskType_Impl() const {
    return TASK_COMPLEX_LEAVE_ANY_CAR;
}

CTask* CTaskComplexLeaveAnyCar::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexLeaveAnyCar>();
    if (!pClone)
        return nullptr;
    return pClone->Ctor_Impl(m_nDelayMs, m_bCloseDoor, m_bFlag19, m_bJumpOut);
}

CTask* CTaskComplexLeaveAnyCar::CreateFirstSubTask_Impl(CPed* pPed) {
    const auto* pPedBytes = reinterpret_cast<const uint8_t*>(pPed);
    CVehicle* pVehicle    = *reinterpret_cast<CVehicle* const*>(pPedBytes + 0xB40);
    if (pVehicle != nullptr && (pPedBytes[0x26C] & 4u) != 0) {
        uint32_t exitFlags = m_bJumpOut ? 128u : 384u;
        if (!m_bCloseDoor)
            exitFlags |= 0x40u;

        auto* pExitTask = TaskPoolAlloc<CTaskComplexNewExitVehicle>();
        if (!pExitTask)
            return nullptr;
        const float delaySec = static_cast<float>(m_nDelayMs) * 0.001f;
        // 0x00A2C920 calls unhooked sub_A2BBE0, sub_A34470, sub_A2BC90 and sets unprovided vtable
        return Core::Hook::CallMethod<CTask*>(0x00A2C920, pExitTask, pVehicle, exitFlags, delaySec, nullptr);
    }

    auto* pNone = TaskPoolAlloc<CTaskSimpleNone>();
    if (!pNone)
        return nullptr;
    // 0x004484D0 calls unhooked CTaskSimple ctor (sub_A28AD0) and sets unprovided CTaskSimpleNone vtable
    return Core::Hook::CallMethod<CTask*>(0x004484D0, pNone);
}

CTaskComplexLeaveAnyCar* CTaskComplexLeaveAnyCar::ScalarDtor_Impl(uint8_t flags) {
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00D59DD4);
    CTaskComplex::Destructor();
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

// ============================================================================
// CTaskComplexCarDriveTimed & CarDrive Family
// ============================================================================
// 0x009B78A0
CTaskComplexCarDriveTimed* CTaskComplexCarDriveTimed::Ctor_Impl(CVehicle* pVehicle, int32_t durationMs) {
    Core::Hook::CallMethod<void>(0x00A28AF0, this);
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00D812C4);
    m_nDurationMs = durationMs;
    m_timer       = {};
    m_pVehicle    = pVehicle;
    if (m_pVehicle != nullptr) {
        reinterpret_cast<CEntity*>(m_pVehicle)->RegisterReference(
            reinterpret_cast<CEntity**>(&m_pVehicle));
    }
    return this;
}

eTaskType CTaskComplexCarDriveTimed::GetTaskType_Impl() const { return TASK_COMPLEX_CAR_DRIVE_TIMED; }
CTask* CTaskComplexCarDriveTimed::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexCarDriveTimed>();
    if (!pClone) return nullptr;
    return pClone->Ctor_Impl(m_pVehicle, m_nDurationMs);
}
CTask* CTaskComplexCarDriveTimed::CreateFirstSubTask_Impl(CPed* /*pPed*/) {
    auto* pDriveBasic = TaskPoolAllocRaw();
    if (!pDriveBasic) return nullptr;
    // 0x009B74F0 calls unhooked sub_A28AF0 and sets unprovided CTaskComplexCarDriveBasic vtable
    return Core::Hook::CallMethod<CTask*>(0x009B74F0, pDriveBasic, m_pVehicle, false);
}
CTask* CTaskComplexCarDriveTimed::ControlSubTask_Impl(CPed* pPed) {
    if (!m_timer.m_bStarted)
        m_timer.Start(static_cast<uint32_t>(m_nDurationMs));
    if (m_timer.IsOutOfTime()) {
        if (AbortSubTaskIfActive(m_pSubTask, pPed, 1, nullptr))
            return nullptr;
    }
    return m_pSubTask;
}
CTaskComplexCarDriveTimed* CTaskComplexCarDriveTimed::ScalarDtor_Impl(uint8_t flags) {
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00D812C4);
    if (m_pVehicle != nullptr) {
        reinterpret_cast<CEntity*>(m_pVehicle)->CleanUpOldReference(
            reinterpret_cast<CEntity**>(&m_pVehicle));
    }
    CTaskComplex::Destructor();
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCarDrive::GetTaskType_Impl() const { return TASK_COMPLEX_CAR_DRIVE; }
CTask* CTaskComplexCarDrive::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexCarDrive>();
    if (!pClone) return nullptr;
    auto* pRes = Core::Hook::CallMethod<CTaskComplexCarDrive*>(
        0x009B7920, pClone, m_pVehicle,
        m_driveMission.m_nUnk27, m_nModelIndex, m_driveMission.m_nUnk28, m_bDrivingStyleFlag);
    if (pRes) pRes->m_bCanEnterAnyCar = m_bCanEnterAnyCar;
    return pRes;
}
CTaskComplexCarDrive* CTaskComplexCarDrive::ScalarDtor_Impl(uint8_t flags) {
    // 0x009B7A00 calls unhooked sub_A33820 and sets unprovided vtable
    Core::Hook::CallMethod<void>(0x009B7A00, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCarDriveWander::GetTaskType_Impl() const { return TASK_COMPLEX_CAR_DRIVE_WANDER; }
CTask* CTaskComplexCarDriveWander::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexCarDriveWander>();
    if (!pClone) return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x009B7AE0, pClone, m_pVehicle,
        static_cast<int8_t>(m_driveMission.m_nUnk28), m_driveMission.m_nUnk27, m_bDrivingStyleFlag);
}
CTaskComplexCarDriveWander* CTaskComplexCarDriveWander::ScalarDtor_Impl(uint8_t flags) {
    // 0x009B7B20 sets unprovided CTaskComplexCarDriveWander vtable and jumps to 0x009B7A00
    Core::Hook::CallMethod<void>(0x009B7B20, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskComplexCarDriveMission::GetTaskType_Impl() const { return TASK_COMPLEX_CAR_DRIVE_MISSION; }
CTaskComplexCarDriveMission* CTaskComplexCarDriveMission::ScalarDtor_Impl(uint8_t flags) {
    // 0x009B7C50 sets unprovided CTaskComplexCarDriveMission vtable and jumps to 0x009B7A00
    Core::Hook::CallMethod<void>(0x009B7C50, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

// 0x0045A760
CTaskComplexCarDriveMissionFleeScene* CTaskComplexCarDriveMissionFleeScene::Ctor_Impl(
    CVehicle* pVehicle, CEntity* pTargetEntity) {
    Core::Hook::CallMethod<void>(
        0x009B7B80,
        this,
        pVehicle,
        pTargetEntity,
        1,
        2,
        0x28,
        0.0f,
        0.0f,
        0.0f,
        0,
        4,
        0x14,
        Core::StaticRef<float>(0x00EBDED4),
        0x1E,
        0x14,
        1);
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00D816CC);
    return this;
}

eTaskType CTaskComplexCarDriveMissionFleeScene::GetTaskType_Impl() const { return TASK_COMPLEX_CAR_DRIVE_MISSION_FLEE_SCENE; }
CTask* CTaskComplexCarDriveMissionFleeScene::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexCarDriveMissionFleeScene>();
    if (!pClone) return nullptr;
    return pClone->Ctor_Impl(m_pVehicle, m_driveMission.m_pTargetEntity);
}
CTaskComplexCarDriveMissionFleeScene* CTaskComplexCarDriveMissionFleeScene::ScalarDtor_Impl(uint8_t flags) {
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00D816CC);
    Core::Hook::CallMethod<void>(0x009B7C50, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

// 0x0045A840
CTaskComplexCarDriveMissionKillPed* CTaskComplexCarDriveMissionKillPed::Ctor_Impl(
    CVehicle* pVehicle, CEntity* pTargetEntity) {
    Core::Hook::CallMethod<void>(
        0x009B7B80,
        this,
        pVehicle,
        pTargetEntity,
        6,
        3,
        0x28,
        0.0f,
        0.0f,
        0.0f,
        0,
        4,
        0x14,
        Core::StaticRef<float>(0x00EBDED4),
        0x1E,
        0x14,
        1);
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00D81734);
    return this;
}

eTaskType CTaskComplexCarDriveMissionKillPed::GetTaskType_Impl() const { return TASK_COMPLEX_CAR_DRIVE_MISSION_KILL_PED; }
CTask* CTaskComplexCarDriveMissionKillPed::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskComplexCarDriveMissionKillPed>();
    if (!pClone) return nullptr;
    return pClone->Ctor_Impl(m_pVehicle, m_driveMission.m_pTargetEntity);
}
CTaskComplexCarDriveMissionKillPed* CTaskComplexCarDriveMissionKillPed::ScalarDtor_Impl(uint8_t flags) {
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
    auto* pClone = TaskPoolAlloc<CTaskSimpleCarSetPedInVehicle>();
    if (!pClone) return nullptr;
    // 0x00A9CB60 calls unhooked CTaskSimple ctor (sub_A28AD0) and sets unprovided vtable
    return Core::Hook::CallMethod<CTask*>(0x00A9CB60, pClone, m_pVehicle, m_nTargetDoor, m_bWarp, m_bDriverFlag);
}
CTaskSimpleCarSetPedInVehicle* CTaskSimpleCarSetPedInVehicle::ScalarDtor_Impl(uint8_t flags) {
    // 0x00A9CBB0 sets unprovided vtable and jumps to unhooked sub_A28AE0
    Core::Hook::CallMethod<void>(0x00A9CBB0, this);
    if ((flags & 1u) != 0) TaskPoolFree(this);
    return this;
}

eTaskType CTaskSimpleCarSetPedOut::GetTaskType_Impl() const { return TASK_SIMPLE_CAR_SET_PED_OUT; }
CTask* CTaskSimpleCarSetPedOut::Clone_Impl() const {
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
    // 0x00A9D020 sets unprovided vtable and jumps to unhooked sub_A28AE0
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

    Core::Hook::Install(0x00454360, &CTaskComplexLeaveAnyCar::Ctor_Impl);
    Core::Hook::Install(0x00454400, &CTaskComplexLeaveAnyCar::GetTaskType_Impl);
    Core::Hook::Install(0x00454390, &CTaskComplexLeaveAnyCar::Clone_Impl);
    Core::Hook::Install(0x009BAC60, &CTaskComplexLeaveAnyCar::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x00454410, &CTaskComplexLeaveAnyCar::ScalarDtor_Impl);

    Core::Hook::Install(0x009B78A0, &CTaskComplexCarDriveTimed::Ctor_Impl);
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

    Core::Hook::Install(0x0045A760, &CTaskComplexCarDriveMissionFleeScene::Ctor_Impl);
    Core::Hook::Install(0x0045A7F0, &CTaskComplexCarDriveMissionFleeScene::GetTaskType_Impl);
    Core::Hook::Install(0x0045A7B0, &CTaskComplexCarDriveMissionFleeScene::Clone_Impl);
    Core::Hook::Install(0x0045A800, &CTaskComplexCarDriveMissionFleeScene::ScalarDtor_Impl);

    Core::Hook::Install(0x0045A840, &CTaskComplexCarDriveMissionKillPed::Ctor_Impl);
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
