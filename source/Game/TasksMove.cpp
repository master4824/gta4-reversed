#include "StdInc.h"
#include "Core/Log.h"
#include "Game/TasksMove.h"

namespace {

// --- Multiple-Inheritance Safe Detours (__fastcall / __cdecl) ---
eTaskType __cdecl Hook_MoveMeleeMovement_GetTaskType() {
    Core::Log::InfoOnce("Hook_MoveMeleeMovement_GetTaskType", "[TASK] Hook_MoveMeleeMovement_GetTaskType");
    return TASK_SIMPLE_MOVE_MELEE_MOVEMENT;
}

CTask* __fastcall Hook_MoveMeleeMovement_Clone(CTaskSimpleMoveMeleeMovement* pSelf, void* /*edx*/) {
    Core::Log::InfoOnce("Hook_MoveMeleeMovement_Clone", "[TASK] Hook_MoveMeleeMovement_Clone");
    auto* pClone = TaskPoolAlloc<CTaskSimpleMoveMeleeMovement>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00891D70, pClone, pSelf->m_pTargetPed, (pSelf->m_nTargetFlags & 1u) != 0);
}

CTaskSimpleMoveMeleeMovement* __fastcall Hook_MoveMeleeMovement_ScalarDtor(
    CTaskSimpleMoveMeleeMovement* pSelf, void* /*edx*/, uint8_t flags)
{
    Core::Log::InfoOnce("Hook_MoveMeleeMovement_ScalarDtor", "[TASK] Hook_MoveMeleeMovement_ScalarDtor");
    Core::Hook::CallMethod<void>(0x0088FE70, pSelf);
    if ((flags & 1u) != 0)
        TaskPoolFree(pSelf);
    return pSelf;
}

void __fastcall Hook_GoToPointTimed_StopTimer(
    CTaskComplexGoToPointAndStandStillTimed* pSelf, void* /*edx*/, const CEvent* pEvent)
{
    Core::Log::InfoOnce("Hook_GoToPointTimed_StopTimer", "[TASK] Hook_GoToPointTimed_StopTimer");
    if (!pEvent)
        return;
    auto* pVtbl = *reinterpret_cast<void***>(const_cast<CEvent*>(pEvent));
    auto  fn76  = reinterpret_cast<bool(__thiscall*)(const CEvent*)>(pVtbl[19]);
    if (!fn76(pEvent))
        pSelf->m_timer.Stop();
}

bool __fastcall Hook_GoToPointTimed_MakeAbortable(
    CTaskComplexGoToPointAndStandStillTimed* pSelf, void* /*edx*/,
    CPed* pPed, int32_t priority, const CEvent* pEvent)
{
    Core::Log::InfoOnce("Hook_GoToPointTimed_MakeAbortable", "[TASK] Hook_GoToPointTimed_MakeAbortable");
    if (!AbortSubTaskIfActive(pSelf->m_pSubTask, pPed, priority, pEvent))
        return false;

    if (priority == 1) {
        bool shouldStop = (pEvent == nullptr);
        if (!shouldStop) {
            auto* pVtbl = *reinterpret_cast<void***>(const_cast<CEvent*>(pEvent));
            auto  fn76  = reinterpret_cast<bool(__thiscall*)(const CEvent*)>(pVtbl[19]);
            shouldStop  = !fn76(pEvent);
        }
        if (shouldStop)
            pSelf->m_timer.Stop();
    }
    return true;
}

eTaskType __cdecl Hook_MoveRelToEntity_GetTaskType() {
    Core::Log::InfoOnce("Hook_MoveRelToEntity_GetTaskType", "[TASK] Hook_MoveRelToEntity_GetTaskType");
    return TASK_COMPLEX_MOVE_GO_TO_POINT_RELATIVE_TO_ENTITY_STAND_STILL;
}

eTaskType __cdecl Hook_MoveStandStillHeading_GetTaskType() {
    Core::Log::InfoOnce("Hook_MoveStandStillHeading_GetTaskType", "[TASK] Hook_MoveStandStillHeading_GetTaskType");
    return TASK_COMPLEX_MOVE_GO_TO_POINT_STAND_STILL_ACHIEVE_HEADING;
}

bool __fastcall Hook_MoveStandStillHeading_MakeAbortable(
    CTaskComplexMoveGoToPointStandStillAchieveHeading* pSelf, void* /*edx*/,
    CPed* pPed, int32_t priority, const CEvent* pEvent)
{
    Core::Log::InfoOnce("Hook_MoveStandStillHeading_MakeAbortable", "[TASK] Hook_MoveStandStillHeading_MakeAbortable");
    if (pEvent) {
        auto* pVtbl = *reinterpret_cast<void***>(const_cast<CEvent*>(pEvent));
        auto  getType = reinterpret_cast<int32_t(__thiscall*)(const CEvent*)>(pVtbl[1]);
        if (getType(pEvent) == 128)
            return false;
    }
    return AbortSubTaskIfActive(pSelf->m_pSubTask, pPed, priority, pEvent);
}

eTaskType __cdecl Hook_MoveReturnToRoute_GetTaskType() {
    Core::Log::InfoOnce("Hook_MoveReturnToRoute_GetTaskType", "[TASK] Hook_MoveReturnToRoute_GetTaskType");
    return TASK_COMPLEX_MOVE_RETURN_TO_ROUTE;
}

eTaskType __cdecl Hook_MoveGetOntoMainNavMesh_GetTaskType() {
    Core::Log::InfoOnce("Hook_MoveGetOntoMainNavMesh_GetTaskType", "[TASK] Hook_MoveGetOntoMainNavMesh_GetTaskType");
    return TASK_COMPLEX_MOVE_GET_ONTO_MAIN_NAVMESH;
}

bool __fastcall Hook_MoveGetOntoMainNavMesh_MakeAbortable(
    CTaskComplexMoveGetOntoMainNavMesh* pSelf, void* /*edx*/,
    CPed* pPed, int32_t priority, const CEvent* pEvent)
{
    Core::Log::InfoOnce("Hook_MoveGetOntoMainNavMesh_MakeAbortable", "[TASK] Hook_MoveGetOntoMainNavMesh_MakeAbortable");
    if (!AbortSubTaskIfActive(pSelf->m_pSubTask, pPed, priority, pEvent))
        return false;

    if (pSelf->m_pPathHandle) {
        Core::Hook::Call<void>(0x0093C280, pSelf->m_pPathHandle);
        pSelf->m_pPathHandle = nullptr;
    }
    if (pSelf->m_pSearchHandle) {
        Core::Hook::Call<void>(0x0093C280, pSelf->m_pSearchHandle);
        pSelf->m_pSearchHandle = nullptr;
    }
    return true;
}

eTaskType __cdecl Hook_MoveFollowNavMesh_GetTaskType() {
    Core::Log::InfoOnce("Hook_MoveFollowNavMesh_GetTaskType", "[TASK] Hook_MoveFollowNavMesh_GetTaskType");
    return TASK_COMPLEX_MOVE_FOLLOW_NAVMESH_ROUTE;
}

void __fastcall Hook_MoveFollowNavMesh_StopTimer(
    CTaskComplexMoveFollowNavMeshRoute* pSelf, void* /*edx*/, const CEvent* pEvent)
{
    Core::Log::InfoOnce("Hook_MoveFollowNavMesh_StopTimer", "[TASK] Hook_MoveFollowNavMesh_StopTimer");
    if (!pEvent)
        return;
    auto* pVtbl = *reinterpret_cast<void***>(const_cast<CEvent*>(pEvent));
    auto  fn76  = reinterpret_cast<bool(__thiscall*)(const CEvent*)>(pVtbl[19]);
    if (!fn76(pEvent))
        pSelf->m_mainTimer.Stop();
}

eTaskType __cdecl Hook_MoveGetToPointContinuous_GetTaskType() {
    Core::Log::InfoOnce("Hook_MoveGetToPointContinuous_GetTaskType", "[TASK] Hook_MoveGetToPointContinuous_GetTaskType");
    return TASK_COMPLEX_MOVE_GET_TO_POINT_CONTINUOUS;
}

eTaskType __cdecl Hook_MoveWaitForTraffic_GetTaskType() {
    Core::Log::InfoOnce("Hook_MoveWaitForTraffic_GetTaskType", "[TASK] Hook_MoveWaitForTraffic_GetTaskType");
    return TASK_COMPLEX_MOVE_WAIT_FOR_TRAFFIC;
}

CTask* __fastcall Hook_MoveWaitForTraffic_ControlSubTask(
    CTaskComplexMoveWaitForTraffic* pSelf, void* /*edx*/, CPed* pPed)
{
    Core::Log::InfoOnce("Hook_MoveWaitForTraffic_ControlSubTask", "[TASK] Hook_MoveWaitForTraffic_ControlSubTask");
    if (pSelf->m_timeoutTimer.IsOutOfTime()) {
        if (AbortSubTaskIfActive(pSelf->m_pSubTask, pPed, 1, nullptr))
            return nullptr;
    }

    if (!pSelf->m_recheckTimer.m_bStarted || pSelf->m_recheckTimer.IsOutOfTime()) {
        if (Core::Hook::CallMethod<bool>(0x00A0FD80, pSelf, pPed)) {
            if (AbortSubTaskIfActive(pSelf->m_pSubTask, pPed, 1, nullptr)) {
                pSelf->m_bRoadClear = true;
                return nullptr;
            }
        }
    }
    return pSelf->m_pSubTask;
}

eTaskType __cdecl Hook_MoveGoToShelter_GetTaskType() {
    Core::Log::InfoOnce("Hook_MoveGoToShelter_GetTaskType", "[TASK] Hook_MoveGoToShelter_GetTaskType");
    return TASK_COMPLEX_MOVE_GO_TO_SHELTER_AND_WAIT;
}

bool __fastcall Hook_MoveGoToShelter_MakeAbortable(
    CTaskComplexMoveGoToShelterAndWait* pSelf, void* /*edx*/,
    CPed* pPed, int32_t priority, const CEvent* pEvent)
{
    Core::Log::InfoOnce("Hook_MoveGoToShelter_MakeAbortable", "[TASK] Hook_MoveGoToShelter_MakeAbortable");
    if (!pSelf->m_pSubTask)
        return false;
    if (!AbortSubTaskIfActive(pSelf->m_pSubTask, pPed, priority, pEvent))
        return false;
    if (pSelf->m_pShelterHandle)
        Core::Hook::Call<void>(0x0093C280, pSelf->m_pShelterHandle);
    return true;
}

eTaskType __cdecl Hook_StepAwayFromCollision_GetTaskType() {
    Core::Log::InfoOnce("Hook_StepAwayFromCollision_GetTaskType", "[TASK] Hook_StepAwayFromCollision_GetTaskType");
    return TASK_COMPLEX_MOVE_STEP_AWAY_FROM_COLLISION_OBJECTS;
}

bool __fastcall Hook_StepAwayFromCollision_MakeAbortable(
    CTaskComplexMove_StepAwayFromCollisionObjects* pSelf, void* /*edx*/,
    CPed* pPed, int32_t priority, const CEvent* pEvent)
{
    Core::Log::InfoOnce("Hook_StepAwayFromCollision_MakeAbortable", "[TASK] Hook_StepAwayFromCollision_MakeAbortable");
    if (pEvent) {
        auto* pVtbl = *reinterpret_cast<void***>(const_cast<CEvent*>(pEvent));
        auto  getType = reinterpret_cast<int32_t(__thiscall*)(const CEvent*)>(pVtbl[1]);
        const int32_t evtType = getType(pEvent);
        if (evtType == 5 || evtType == 1)
            return false;
    }
    return AbortSubTaskIfActive(pSelf->m_pSubTask, pPed, priority, pEvent);
}

CTask* __fastcall Hook_StepAwayFromCollision_ControlSubTask(
    CTaskComplexMove_StepAwayFromCollisionObjects* pSelf, void* /*edx*/, CPed* pPed)
{
    Core::Log::InfoOnce("Hook_StepAwayFromCollision_ControlSubTask", "[TASK] Hook_StepAwayFromCollision_ControlSubTask");
    if (pSelf->m_timer.IsOutOfTime()) {
        if (AbortSubTaskIfActive(pSelf->m_pSubTask, pPed, 1, nullptr))
            return nullptr;
    }
    return pSelf->m_pSubTask;
}

} // namespace

void InstallTasksMoveHooks() {
    Core::Hook::Install(0x004D6CF0, &Hook_MoveMeleeMovement_GetTaskType);
    Core::Hook::Install(0x00894320, &Hook_MoveMeleeMovement_Clone);
    Core::Hook::Install(0x00895E10, &Hook_MoveMeleeMovement_ScalarDtor);

    Core::Hook::Install(0x00A0A520, &Hook_GoToPointTimed_StopTimer);
    Core::Hook::Install(0x00A0E3D0, &Hook_GoToPointTimed_MakeAbortable);

    Core::Hook::Install(0x00A0A580, &Hook_MoveRelToEntity_GetTaskType);
    Core::Hook::Install(0x00A0A620, &Hook_MoveStandStillHeading_GetTaskType);
    Core::Hook::Install(0x00A0E5D0, &Hook_MoveStandStillHeading_MakeAbortable);

    Core::Hook::Install(0x009F13C0, &Hook_MoveReturnToRoute_GetTaskType);
    Core::Hook::Install(0x009F1460, &Hook_MoveGetOntoMainNavMesh_GetTaskType);
    Core::Hook::Install(0x009F3600, &Hook_MoveGetOntoMainNavMesh_MakeAbortable);

    Core::Hook::Install(0x009F5C60, &Hook_MoveFollowNavMesh_GetTaskType);
    Core::Hook::Install(0x009F0A70, &Hook_MoveFollowNavMesh_StopTimer);

    Core::Hook::Install(0x00A0B460, &Hook_MoveGetToPointContinuous_GetTaskType);
    Core::Hook::Install(0x00A0ADD0, &Hook_MoveWaitForTraffic_GetTaskType);
    Core::Hook::Install(0x00A16130, &Hook_MoveWaitForTraffic_ControlSubTask);

    Core::Hook::Install(0x00A0BA10, &Hook_MoveGoToShelter_GetTaskType);
    Core::Hook::Install(0x00A12C80, &Hook_MoveGoToShelter_MakeAbortable);

    Core::Hook::Install(0x00CC0490, &Hook_StepAwayFromCollision_GetTaskType);
    Core::Hook::Install(0x00CC0A60, &Hook_StepAwayFromCollision_MakeAbortable);
    Core::Hook::Install(0x00CC0AC0, &Hook_StepAwayFromCollision_ControlSubTask);
}
