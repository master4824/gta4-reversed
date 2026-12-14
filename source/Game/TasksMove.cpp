#include "StdInc.h"
#include "Game/TasksMove.h"

namespace {

int32_t GetEventType(const CEvent* pEvent) {
    auto* const* vftable = *reinterpret_cast<void* const* const*>(pEvent);
    using GetTypeFn = int32_t(__thiscall*)(const CEvent*);
    return reinterpret_cast<GetTypeFn>(vftable[1])(pEvent);
}

bool CanEventInterruptTask(const CEvent* pEvent) {
    auto* const* vftable = *reinterpret_cast<void* const* const*>(pEvent);
    using CanInterruptFn = bool(__thiscall*)(const CEvent*);
    return reinterpret_cast<CanInterruptFn>(vftable[19])(pEvent);
}

void CancelPathRequest(void* handle) {
    // 0x93C280 searches 5 CPathServer request pools under un-dumped sysCriticalSection (0x5BC2A0/0x5BC2D0/0x5BC310)
    Core::Hook::Call<bool>(0x0093C280, handle);
}

// --- Multiple-Inheritance Safe Detours (__fastcall / __cdecl) ---
eTaskType __cdecl Hook_MoveMeleeMovement_GetTaskType() {
    return TASK_SIMPLE_MOVE_MELEE_MOVEMENT;
}

CTask* __fastcall Hook_MoveMeleeMovement_Clone(CTaskSimpleMoveMeleeMovement* pSelf, void* /*edx*/) {
    auto* pClone = TaskPoolAlloc<CTaskSimpleMoveMeleeMovement>();
    if (!pClone)
        return nullptr;
    // CTaskSimpleMoveMeleeMovement::Ctor (0x891D70 not present in dump)
    return Core::Hook::CallMethod<CTask*>(
        0x00891D70, pClone, pSelf->m_pTargetPed, (pSelf->m_nTargetFlags & 1u) != 0);
}

CTaskSimpleMoveMeleeMovement* __fastcall Hook_MoveMeleeMovement_ScalarDtor(
    CTaskSimpleMoveMeleeMovement* pSelf, void* /*edx*/, uint8_t flags)
{
    // CTaskSimpleMoveMeleeMovement::Dtor (0x88FE70 references missing vtable addresses and tail-jumps to un-dumped 0xA28BC0)
    Core::Hook::CallMethod<void>(0x0088FE70, pSelf);
    if ((flags & 1u) != 0)
        TaskPoolFree(pSelf);
    return pSelf;
}

void __fastcall Hook_GoToPointTimed_StopTimer(
    CTaskComplexGoToPointAndStandStillTimed* pSelf, void* /*edx*/, const CEvent* pEvent)
{
    if (!pEvent)
        return;
    if (!CanEventInterruptTask(pEvent))
        pSelf->m_timer.Stop();
}

bool __fastcall Hook_GoToPointTimed_MakeAbortable(
    CTaskComplexGoToPointAndStandStillTimed* pSelf, void* /*edx*/,
    CPed* pPed, int32_t priority, const CEvent* pEvent)
{
    if (!AbortSubTaskIfActive(pSelf->m_pSubTask, pPed, priority, pEvent))
        return false;

    if (priority == 1) {
        const bool shouldStop = (!pEvent) || !CanEventInterruptTask(pEvent);
        if (shouldStop)
            pSelf->m_timer.Stop();
    }
    return true;
}

eTaskType __cdecl Hook_MoveRelToEntity_GetTaskType() {
    return TASK_COMPLEX_MOVE_GO_TO_POINT_RELATIVE_TO_ENTITY_STAND_STILL;
}

eTaskType __cdecl Hook_MoveStandStillHeading_GetTaskType() {
    return TASK_COMPLEX_MOVE_GO_TO_POINT_STAND_STILL_ACHIEVE_HEADING;
}

bool __fastcall Hook_MoveStandStillHeading_MakeAbortable(
    CTaskComplexMoveGoToPointStandStillAchieveHeading* pSelf, void* /*edx*/,
    CPed* pPed, int32_t priority, const CEvent* pEvent)
{
    if (pEvent && GetEventType(pEvent) == 128)
        return false;
    return AbortSubTaskIfActive(pSelf->m_pSubTask, pPed, priority, pEvent);
}

eTaskType __cdecl Hook_MoveReturnToRoute_GetTaskType() {
    return TASK_COMPLEX_MOVE_RETURN_TO_ROUTE;
}

eTaskType __cdecl Hook_MoveGetOntoMainNavMesh_GetTaskType() {
    return TASK_COMPLEX_MOVE_GET_ONTO_MAIN_NAVMESH;
}

bool __fastcall Hook_MoveGetOntoMainNavMesh_MakeAbortable(
    CTaskComplexMoveGetOntoMainNavMesh* pSelf, void* /*edx*/,
    CPed* pPed, int32_t priority, const CEvent* pEvent)
{
    if (!AbortSubTaskIfActive(pSelf->m_pSubTask, pPed, priority, pEvent))
        return false;

    if (pSelf->m_pPathHandle) {
        CancelPathRequest(pSelf->m_pPathHandle);
        pSelf->m_pPathHandle = nullptr;
    }
    if (pSelf->m_pSearchHandle) {
        CancelPathRequest(pSelf->m_pSearchHandle);
        pSelf->m_pSearchHandle = nullptr;
    }
    return true;
}

eTaskType __cdecl Hook_MoveFollowNavMesh_GetTaskType() {
    return TASK_COMPLEX_MOVE_FOLLOW_NAVMESH_ROUTE;
}

void __fastcall Hook_MoveFollowNavMesh_StopTimer(
    CTaskComplexMoveFollowNavMeshRoute* pSelf, void* /*edx*/, const CEvent* pEvent)
{
    if (!pEvent)
        return;
    if (!CanEventInterruptTask(pEvent))
        pSelf->m_mainTimer.Stop();
}

eTaskType __cdecl Hook_MoveGetToPointContinuous_GetTaskType() {
    return TASK_COMPLEX_MOVE_GET_TO_POINT_CONTINUOUS;
}

eTaskType __cdecl Hook_MoveWaitForTraffic_GetTaskType() {
    return TASK_COMPLEX_MOVE_WAIT_FOR_TRAFFIC;
}

CTask* __fastcall Hook_MoveWaitForTraffic_ControlSubTask(
    CTaskComplexMoveWaitForTraffic* pSelf, void* /*edx*/, CPed* pPed)
{
    if (pSelf->m_timeoutTimer.IsOutOfTime()) {
        if (AbortSubTaskIfActive(pSelf->m_pSubTask, pPed, 1, nullptr))
            return nullptr;
    }

    if (!pSelf->m_recheckTimer.m_bStarted || pSelf->m_recheckTimer.IsOutOfTime()) {
        // 0xA0FD80 (CheckRoadClear): submits async world probe via un-dumped 0x81B4A0 with callback 0xA0FBC0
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
    return TASK_COMPLEX_MOVE_GO_TO_SHELTER_AND_WAIT;
}

bool __fastcall Hook_MoveGoToShelter_MakeAbortable(
    CTaskComplexMoveGoToShelterAndWait* pSelf, void* /*edx*/,
    CPed* pPed, int32_t priority, const CEvent* pEvent)
{
    if (!pSelf->m_pSubTask)
        return false;
    if (!AbortSubTaskIfActive(pSelf->m_pSubTask, pPed, priority, pEvent))
        return false;
    if (pSelf->m_pShelterHandle)
        CancelPathRequest(pSelf->m_pShelterHandle);
    return true;
}

eTaskType __cdecl Hook_StepAwayFromCollision_GetTaskType() {
    return TASK_COMPLEX_MOVE_STEP_AWAY_FROM_COLLISION_OBJECTS;
}

bool __fastcall Hook_StepAwayFromCollision_MakeAbortable(
    CTaskComplexMove_StepAwayFromCollisionObjects* pSelf, void* /*edx*/,
    CPed* pPed, int32_t priority, const CEvent* pEvent)
{
    if (pEvent) {
        const int32_t evtType = GetEventType(pEvent);
        if (evtType == 5 || evtType == 1)
            return false;
    }
    return AbortSubTaskIfActive(pSelf->m_pSubTask, pPed, priority, pEvent);
}

CTask* __fastcall Hook_StepAwayFromCollision_ControlSubTask(
    CTaskComplexMove_StepAwayFromCollisionObjects* pSelf, void* /*edx*/, CPed* pPed)
{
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
