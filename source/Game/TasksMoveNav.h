#pragma once

#include <cstdint>

namespace Game
{
    struct TaskVec3;
    struct TaskVec4;

    class CTaskComplexClimbLadder
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexClimbLadderFully
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
    };

    class CTaskComplexEvasiveStep
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexFollowLeaderAnyMeans
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexFollowLeaderInFormation
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexFollowPatrolRoute
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexFollowPedFootsteps
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
        void* __thiscall CreateSubTask(int32_t taskType, void* pPed);
    };

    class CTaskComplexGoToAttractor
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
    };

    class CTaskComplexGoToPointAnyMeans
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexJump
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexMedicWandering
    {
    public:
        int32_t __thiscall GetTaskType();
    };

    class CTaskComplexMoveAboutInjured
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexMoveAvoidOtherPedWhileWandering
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexMoveBeInFormation
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexMoveBetweenPointsScenario
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
        float __thiscall GetMoveBlendRatio(void* pPed);
        void* __thiscall CreateTaskInfo(void* pPed);
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexMoveCrossRoadAtTrafficLights
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexMoveCrowdAroundLocation
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexMoveFollowPointRoute
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
        void __thiscall GetRoutePoint(TaskVec3* outPoint, int32_t index);
    };

    class CTaskComplexMoveSequence
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
    };

    class CTaskComplexMoveWander
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexShockingEventGoto
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexTurnToFaceEntityOrCoord
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexUseClimbOnRoute
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexUseDropDownOnRoute
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexUseLadderOnRoute
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexWander
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        int32_t __thiscall GetTaskType();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
        float __thiscall GetSlot6(void* pPed);
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
    };

    class CTaskComplexWanderCop : public CTaskComplexWander
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall CreateNextSubTask(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
        void* __thiscall ScanForStuff(void* pPed);
    };

    class CTaskComplexWanderCriminal : public CTaskComplexWander
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        int32_t __thiscall GetWanderType();
        void* __thiscall ScanForStuff(void* pPed);
    };

    class CTaskComplexWanderMedic : public CTaskComplexWander
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetWanderType();
    };

    class CTaskComplexWanderStandard : public CTaskComplexWander
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
    };

    class CTaskComplexWanderingScenario
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        void* __thiscall CreateTaskInfo(void* pPed);
        void* __thiscall CreateFirstSubTask(void* pPed);
        void* __thiscall ControlSubTask(void* pPed);
        void* __thiscall GetScenarioProp();
        void* __thiscall GetScenarioAnimData();
    };

    class CTaskSimpleJumpInAir
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
        bool __thiscall ProcessPhysics(void* pPed, float fTimeStep);
        bool __thiscall ProcessPed(void* pPed);
        bool __thiscall CanAbortForMovement(void* pPed);
    };

    class CTaskSimpleJumpLand
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
        bool __thiscall ProcessPed(void* pPed);
        bool __thiscall CanAbortForMovement(void* pPed);
    };

    class CTaskSimpleMoveBase
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        bool __thiscall ProcessPed(void* pPed);
    };

    class CTaskSimpleMoveGoToPoint : public CTaskSimpleMoveBase
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
        bool __thiscall ProcessMove(void* pPed);
        TaskVec4* __thiscall GetTargetPtr();
        void __thiscall UpdateMoveBlendRatio(void* pPed, TaskVec4* pTarget);
        void __thiscall UpdateTargetHeading(void* pPed, TaskVec4* pTarget);
    };

    class CTaskSimpleMoveGoToPointOnRoute : public CTaskSimpleMoveGoToPoint
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        void __thiscall UpdateMoveBlendRatio(void* pPed, TaskVec4* pTarget);
        void __thiscall UpdateTargetHeading(void* pPed, TaskVec4* pTarget);
    };

    class CTaskSimpleMoveInAir
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
    };

    class CTaskSimpleMoveNone
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
    };

    class CTaskSimpleMovePathfindProblem
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
    };

    class CTaskSimpleMovePlayer
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
        bool __thiscall ProcessPed(void* pPed);
    };

    class CTaskSimpleMoveSlideToCoord
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
        bool __thiscall ProcessPhysics(void* pPed, float fTimeStep);
        bool __thiscall ProcessPed(void* pPed);
    };

    class CTaskSimpleMoveStandStill
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
        bool __thiscall ProcessPed(void* pPed);
    };

    class CTaskSimpleMoveSwim
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        bool __thiscall ProcessPhysics(void* pPed, float fTimeStep);
        bool __thiscall ProcessPed(void* pPed);
        void __thiscall GetTarget(TaskVec3* outTarget);
    };

    class CTaskSimpleMoveTrackingEntity
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
        bool __thiscall ProcessMove(void* pPed);
        TaskVec4* __thiscall GetTargetPtr();
    };

    class CTaskSimpleMoveWaitForNavMeshSpecialActionEvent
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
    };

    class CTaskSimplePathfindProblem
    {
    public:
        void* __thiscall ScalarDeletingDtor(uint8_t flags);
        void* __thiscall Clone();
        int32_t __thiscall GetTaskType();
        bool __thiscall MakeAbortable(void* pPed, int32_t priority, void* pEvent);
        float __thiscall GetSlot6(void* pPed);
        bool __thiscall ProcessPed(void* pPed);
    };

    void InstallTasksMoveNavHooks();
}
