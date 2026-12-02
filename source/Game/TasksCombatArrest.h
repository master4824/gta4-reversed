#pragma once

#include <cstdint>
#include "Game/Task.h"
#include "Game/TaskTypes.h"

class CEntity;
class CPed;
class CVehicle;
class CEvent;

struct CTaskVec4 {
    float x;
    float y;
    float z;
    float w;
};
VALIDATE_SIZE(CTaskVec4, 0x10);

// ============================================================================
// Arrest & Combat Complex Tasks
// ============================================================================

class CTaskComplexArrestPed : public CTaskComplex {
public:
    uint8_t   m_bRestartSubTask;  // 0x14
    uint8_t   m_pad15[3];         // 0x15
    CPed*     m_pTargetPed;       // 0x18
    uint8_t   m_pad1C[0x0C];      // 0x1C
    CVehicle* m_pLockedVehicle;   // 0x28

    CTaskComplexArrestPed* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    void CleanupPedState_Impl(CPed* pPed);
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexArrestPed, 0x2C);
VALIDATE_OFFSET(CTaskComplexArrestPed, m_pTargetPed, 0x18);
VALIDATE_OFFSET(CTaskComplexArrestPed, m_pLockedVehicle, 0x28);

class CTaskComplexArrestedAIPedAndDriveAway : public CTaskComplex {
public:
    CPed*   m_pArrestedPed;    // 0x14
    int32_t m_nState;          // 0x18
    int32_t m_nSpeechStage;    // 0x1C
    float   m_fElapsedTime;    // 0x20
    float   m_fNoTaskTimeout;  // 0x24

    CTaskComplexArrestedAIPedAndDriveAway* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexArrestedAIPedAndDriveAway, 0x28);
VALIDATE_OFFSET(CTaskComplexArrestedAIPedAndDriveAway, m_pArrestedPed, 0x14);
VALIDATE_OFFSET(CTaskComplexArrestedAIPedAndDriveAway, m_fElapsedTime, 0x20);

class CTaskComplexBeArrestedAndDrivenAway : public CTaskComplex {
public:
    CPed*   m_pArrestingCop;   // 0x14
    int32_t m_nState;          // 0x18
    float   m_fTimer;          // 0x1C

    CTaskComplexBeArrestedAndDrivenAway* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexBeArrestedAndDrivenAway, 0x20);
VALIDATE_OFFSET(CTaskComplexBeArrestedAndDrivenAway, m_pArrestingCop, 0x14);
VALIDATE_OFFSET(CTaskComplexBeArrestedAndDrivenAway, m_fTimer, 0x1C);

class CTaskComplexCarReactToVehicleCollision : public CTaskComplex {
public:
    int32_t   m_nReactionType;   // 0x14
    CVehicle* m_pOwnVehicle;     // 0x18
    CVehicle* m_pOtherVehicle;   // 0x1C
    CPed*     m_pOtherDriver;    // 0x20
    float     m_fDamage;         // 0x24
    uint8_t   m_pad28[8];        // 0x28
    CTaskVec4 m_vCollisionPos;   // 0x30

    CTaskComplexCarReactToVehicleCollision* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexCarReactToVehicleCollision, 0x40);
VALIDATE_OFFSET(CTaskComplexCarReactToVehicleCollision, m_pOwnVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexCarReactToVehicleCollision, m_vCollisionPos, 0x30);

class CTaskComplexCarReactToVehicleCollisionGetOut : public CTaskComplex {
public:
    int32_t   m_nState;          // 0x14
    CVehicle* m_pOwnVehicle;     // 0x18
    CVehicle* m_pOtherVehicle;   // 0x1C
    CPed*     m_pOtherDriver;    // 0x20
    uint8_t   m_pad24[0x0C];     // 0x24
    CTaskVec4 m_vCollisionPos;   // 0x30
    float     m_fDamage;         // 0x40
    uint8_t   m_nFlags;          // 0x44
    uint8_t   m_pad45[3];        // 0x45

    CTaskComplexCarReactToVehicleCollisionGetOut* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexCarReactToVehicleCollisionGetOut, 0x48);
VALIDATE_OFFSET(CTaskComplexCarReactToVehicleCollisionGetOut, m_vCollisionPos, 0x30);
VALIDATE_OFFSET(CTaskComplexCarReactToVehicleCollisionGetOut, m_nFlags, 0x44);

class CTaskComplexCombatAdditionalTask : public CTaskComplex {
public:
    uint32_t  m_nFlags;              // 0x14
    CEntity*  m_pTargetEntity;       // 0x18
    uint32_t  m_pad1C;               // 0x1C
    CTaskVec4 m_vTargetPos;          // 0x20
    int32_t   m_nCurrentSubTaskMode; // 0x30
    float     m_fDuration;           // 0x34
    float     m_fTimer;              // 0x38
    uint32_t  m_pad3C;               // 0x3C
    int32_t   m_nSubTaskParam;       // 0x40

    CTaskComplexCombatAdditionalTask* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexCombatAdditionalTask, 0x44);
VALIDATE_OFFSET(CTaskComplexCombatAdditionalTask, m_vTargetPos, 0x20);
VALIDATE_OFFSET(CTaskComplexCombatAdditionalTask, m_nSubTaskParam, 0x40);

class CTaskComplexCombatClosestTargetInArea : public CTaskComplex {
public:
    uint8_t   m_pad14[0x0C];         // 0x14
    CTaskVec4 m_vAreaCenter;         // 0x20
    float     m_fAreaRadius;         // 0x30
    uint8_t   m_bUsePedPosAsCenter;  // 0x34
    uint8_t   m_pad35[3];            // 0x35
    float     m_fCombatTimer;        // 0x38

    CTaskComplexCombatClosestTargetInArea* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexCombatClosestTargetInArea, 0x3C);
VALIDATE_OFFSET(CTaskComplexCombatClosestTargetInArea, m_vAreaCenter, 0x20);
VALIDATE_OFFSET(CTaskComplexCombatClosestTargetInArea, m_fCombatTimer, 0x38);

// Shared base layout for CTaskComplexCombat*Subtask classes
class CTaskComplexCombatSubtaskBase : public CTaskComplex {
public:
    int32_t m_nFinishReason;      // 0x14
    CPed*   m_pTargetPed;         // 0x18
    uint32_t m_pad1C;             // 0x1C
    int32_t m_nNextSubTaskType;   // 0x20

    CTask* CreateFirstSubTaskShared_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexCombatSubtaskBase, 0x24);
VALIDATE_OFFSET(CTaskComplexCombatSubtaskBase, m_pTargetPed, 0x18);

class CTaskComplexCombatExecutePedSubtask : public CTaskComplexCombatSubtaskBase {
public:
    CTaskComplexCombatExecutePedSubtask* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
    int32_t OnSubTaskAbortCheck_Impl(CPed* pTarget, CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexCombatExecutePedSubtask, 0x24);

class CTaskComplexCombatFlankSubtask : public CTaskComplexCombatSubtaskBase {
public:
    uint8_t   m_pad24[0x1C];               // 0x24
    uint8_t   m_aPathHelper[0x0C];         // 0x40 (flag byte at +0x48)
    uint8_t   m_aLosProbe[0x08];           // 0x4C
    int32_t   m_nState;                    // 0x54
    uint8_t   m_bSubTaskFinished;          // 0x58
    uint8_t   m_pad59[7];                  // 0x59
    CTaskVec4 m_vFlankPos;                 // 0x60
    CTaskVec4 m_vCoverPos;                 // 0x70
    float     m_fStateTimer;               // 0x80
    uint8_t   m_pad84[8];                  // 0x84
    void*     m_aExcludedCoverPoints[8];   // 0x8C
    int32_t   m_nNumExcludedCoverPoints;   // 0xAC
    int32_t   m_nFlankDirIndex;            // 0xB0

    CTaskComplexCombatFlankSubtask* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexCombatFlankSubtask, 0xB4);
VALIDATE_OFFSET(CTaskComplexCombatFlankSubtask, m_nState, 0x54);
VALIDATE_OFFSET(CTaskComplexCombatFlankSubtask, m_vFlankPos, 0x60);
VALIDATE_OFFSET(CTaskComplexCombatFlankSubtask, m_nFlankDirIndex, 0xB0);

class CTaskComplexCombatInvestigateSubtask : public CTaskComplexCombatSubtaskBase {
public:
    uint8_t   m_pad24[0x1C];          // 0x24
    int32_t   m_nInvestigateMode;     // 0x40
    float     m_fSearchTimer;         // 0x44
    uint8_t   m_nFlags;               // 0x48
    uint8_t   m_pad49[3];             // 0x49
    CEntity*  m_pInvestigateVehicle;  // 0x4C
    CTaskVec4 m_vInvestigatePos;      // 0x50
    int32_t   m_nCornerState;         // 0x60
    uint8_t   m_pad64[0x0C];          // 0x64
    CTaskVec4 m_vLastCornerPos;       // 0x70

    CTaskComplexCombatInvestigateSubtask* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
    int32_t SelectInitialSubTaskType_Impl(CPed* pPed, int32_t decisionResponse);
};
VALIDATE_SIZE(CTaskComplexCombatInvestigateSubtask, 0x80);
VALIDATE_OFFSET(CTaskComplexCombatInvestigateSubtask, m_nInvestigateMode, 0x40);
VALIDATE_OFFSET(CTaskComplexCombatInvestigateSubtask, m_vInvestigatePos, 0x50);
VALIDATE_OFFSET(CTaskComplexCombatInvestigateSubtask, m_vLastCornerPos, 0x70);

class CTaskComplexCombatPersueInCarSubtask : public CTaskComplexCombatSubtaskBase {
public:
    uint8_t   m_pad24[0x1C];      // 0x24
    CVehicle* m_pPursuitVehicle;  // 0x40
    uint32_t  m_pad44;            // 0x44
    float     m_fExitDelayTimer;  // 0x48
    uint8_t   m_bForceCloseRange; // 0x4C
    uint8_t   m_bWasCloseRange;   // 0x4D
    uint8_t   m_pad4E[2];         // 0x4E

    CTaskComplexCombatPersueInCarSubtask* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
    int32_t HandleCombatEvent_Impl(CPed* pTarget, CPed* pPed);
    int32_t SelectInitialSubTaskType_Impl(CPed* pPed, int32_t decisionResponse);
};
VALIDATE_SIZE(CTaskComplexCombatPersueInCarSubtask, 0x50);
VALIDATE_OFFSET(CTaskComplexCombatPersueInCarSubtask, m_pPursuitVehicle, 0x40);
VALIDATE_OFFSET(CTaskComplexCombatPersueInCarSubtask, m_bForceCloseRange, 0x4C);

class CTaskComplexCombatPullFromCarSubtask : public CTaskComplexCombatSubtaskBase {
public:
    uint8_t m_pad24[0x1C];     // 0x24
    float   m_fCooldownTimer;  // 0x40

    CTaskComplexCombatPullFromCarSubtask* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
    int32_t SelectInitialSubTaskType_Impl(CPed* pPed, int32_t decisionResponse);
};
VALIDATE_SIZE(CTaskComplexCombatPullFromCarSubtask, 0x44);
VALIDATE_OFFSET(CTaskComplexCombatPullFromCarSubtask, m_fCooldownTimer, 0x40);

class CTaskComplexCombatRetreatSubtask : public CTaskComplexCombatSubtaskBase {
public:
    uint8_t   m_pad24[0x1C];            // 0x24
    float     m_fReevalTimer;           // 0x40
    float     m_fStuckInCarTimer;       // 0x44
    uint8_t   m_pad48[8];               // 0x48
    CTaskVec4 m_vLastCheckPos;          // 0x50
    float     m_fProgressCheckTimer;    // 0x60
    float     m_fCowerTimer;            // 0x64
    uint8_t   m_bInitPos;               // 0x68
    uint8_t   m_bPlayPanicSpeech;       // 0x69
    uint8_t   m_pad6A[2];               // 0x6A
    uint8_t   m_aNavPathHelper[0x0C];   // 0x6C
    float     m_fCoverSearchCooldown;   // 0x78
    int32_t   m_nRetreatState;          // 0x7C

    CTaskComplexCombatRetreatSubtask* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
    int32_t SetTargetPed_Impl(CPed* pTarget, CPed* pPed);
    int32_t SelectInitialSubTaskType_Impl(CPed* pPed, int32_t decisionResponse);
};
VALIDATE_SIZE(CTaskComplexCombatRetreatSubtask, 0x80);
VALIDATE_OFFSET(CTaskComplexCombatRetreatSubtask, m_vLastCheckPos, 0x50);
VALIDATE_OFFSET(CTaskComplexCombatRetreatSubtask, m_nRetreatState, 0x7C);

class CTaskComplexDestroyCar : public CTaskComplex {
public:
    uint8_t   m_bRestartSubTask; // 0x14
    uint8_t   m_pad15[3];        // 0x15
    CVehicle* m_pVehicle;        // 0x18
    uint32_t  m_nParam1C;        // 0x1C
    uint32_t  m_nParam20;        // 0x20
    uint32_t  m_nParam24;        // 0x24

    CTaskComplexDestroyCar* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexDestroyCar, 0x28);
VALIDATE_OFFSET(CTaskComplexDestroyCar, m_pVehicle, 0x18);

class CTaskComplexDestroyCarArmed : public CTaskComplex {
public:
    uint8_t   m_bRestartSubTask; // 0x14
    uint8_t   m_pad15[3];        // 0x15
    CVehicle* m_pVehicle;        // 0x18
    uint32_t  m_pad1C;           // 0x1C
    CTaskVec4 m_vPedPos;         // 0x20
    CTaskVec4 m_vTargetPos;      // 0x30
    uint8_t   m_pad40[0x10];     // 0x40
    float     m_fMinRange;       // 0x50
    uint32_t  m_pad54;           // 0x54
    float     m_fDesiredRange;   // 0x58
    uint32_t  m_pad5C;           // 0x5C
    float     m_fCurrentDist;    // 0x60
    float     m_fMaxRange;       // 0x64
    uint8_t   m_bUseApproach;    // 0x68
    uint8_t   m_pad69[7];        // 0x69
    uint32_t  m_nParam70;        // 0x70
    uint32_t  m_nParam74;        // 0x74
    uint32_t  m_nParam78;        // 0x78

    CTaskComplexDestroyCarArmed* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexDestroyCarArmed, 0x7C);
VALIDATE_OFFSET(CTaskComplexDestroyCarArmed, m_fCurrentDist, 0x60);
VALIDATE_OFFSET(CTaskComplexDestroyCarArmed, m_nParam78, 0x78);

// ============================================================================
// Flee & Reaction Complex Tasks
// ============================================================================

class CTaskComplexFleeAndDive : public CTaskComplex {
public:
    uint8_t   m_pad14[0x0C];       // 0x14
    CTaskVec4 m_vOrigin;           // 0x20
    uint32_t  m_nDiveFlag;         // 0x30
    float     m_fSafeDist;         // 0x34
    float     m_fDiveDist;         // 0x38
    int32_t   m_nFleeTime;         // 0x3C
    uint32_t  m_nTimerStart;       // 0x40
    int32_t   m_nTimerDuration;    // 0x44
    uint8_t   m_bTimerStarted;     // 0x48
    uint8_t   m_bTimerNeedsInit;   // 0x49
    uint8_t   m_pad4A[2];          // 0x4A
    uint8_t   m_bSkipDiveIfNoFlag; // 0x4C
    uint8_t   m_pad4D[3];          // 0x4D

    CTaskComplexFleeAndDive* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    void* GetAvoidancePos_Impl(CPed* pPed);
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexFleeAndDive, 0x50);
VALIDATE_OFFSET(CTaskComplexFleeAndDive, m_vOrigin, 0x20);
VALIDATE_OFFSET(CTaskComplexFleeAndDive, m_bTimerStarted, 0x48);

class CTaskComplexFleeAnyMeans : public CTaskComplex {
public:
    CEntity*  m_pThreatEntity;      // 0x14
    uint8_t   m_pad18;              // 0x18
    uint8_t   m_bShootWhileFleeing; // 0x19
    uint8_t   m_pad1A[2];           // 0x1A
    int32_t   m_nFleeTime;          // 0x1C
    uint32_t  m_nParam20;           // 0x20
    float     m_fMinDistToStealCar; // 0x24
    float     m_fSafeDist;          // 0x28
    uint32_t  m_nParam2C;           // 0x2C
    uint32_t  m_nParam30;           // 0x30
    float     m_fParam34;           // 0x34
    CVehicle* m_pEscapeVehicle;     // 0x38

    CTaskComplexFleeAnyMeans* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexFleeAnyMeans, 0x3C);
VALIDATE_OFFSET(CTaskComplexFleeAnyMeans, m_pThreatEntity, 0x14);
VALIDATE_OFFSET(CTaskComplexFleeAnyMeans, m_pEscapeVehicle, 0x38);

class CTaskComplexSmartFleeEntity : public CTaskComplex {
public:
    CEntity*  m_pThreatEntity;        // 0x14
    uint8_t   m_pad18[8];             // 0x18
    CTaskVec4 m_vLastThreatPos;       // 0x20
    int32_t   m_nFleeTime;            // 0x30
    float     m_fSafeDist;            // 0x34
    uint8_t   m_bScream;              // 0x38
    uint8_t   m_bFlag39;              // 0x39
    uint8_t   m_pad3A[2];             // 0x3A
    int32_t   m_nUpdateInterval;      // 0x3C
    float     m_fUpdateDistThreshold; // 0x40
    int32_t   m_nFleeMode;            // 0x44
    uint32_t  m_nUpdateTimerStart;    // 0x48
    int32_t   m_nUpdateTimerDuration; // 0x4C
    uint8_t   m_bUpdateTimerStarted;  // 0x50
    uint8_t   m_pad51[3];             // 0x51

    CTaskComplexSmartFleeEntity* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    void* GetAvoidancePos_Impl(CPed* pPed);
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexSmartFleeEntity, 0x54);
VALIDATE_OFFSET(CTaskComplexSmartFleeEntity, m_pThreatEntity, 0x14);
VALIDATE_OFFSET(CTaskComplexSmartFleeEntity, m_bUpdateTimerStarted, 0x50);

class CTaskComplexFleeShooting : public CTaskComplexSmartFleeEntity {
public:
    uint8_t  m_pad54[0x0C];          // 0x54
    int32_t  m_nShootInterval;       // 0x60
    int32_t  m_nShootDuration;       // 0x64
    uint32_t m_nShootTimerStart;     // 0x68
    int32_t  m_nShootTimerDuration;  // 0x6C
    uint8_t  m_bShootTimerStarted;   // 0x70
    uint8_t  m_bShootTimerNeedsInit; // 0x71
    uint8_t  m_pad72[2];             // 0x72

    CTaskComplexFleeShooting* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexFleeShooting, 0x74);
VALIDATE_OFFSET(CTaskComplexFleeShooting, m_nShootInterval, 0x60);
VALIDATE_OFFSET(CTaskComplexFleeShooting, m_bShootTimerStarted, 0x70);

class CTaskComplexSmartFleePoint : public CTaskComplex {
public:
    uint8_t   m_pad14[0x0C];      // 0x14
    CTaskVec4 m_vStartPos;        // 0x20
    CTaskVec4 m_vOrigin;          // 0x30
    uint8_t   m_pad40[0x10];      // 0x40
    int32_t   m_nFleeTime;        // 0x50
    float     m_fSafeDist;        // 0x54
    int32_t   m_nFleeMode;        // 0x58
    uint32_t  m_nTimerStart;      // 0x5C
    int32_t   m_nTimerDuration;   // 0x60
    uint8_t   m_bTimerStarted;    // 0x64
    uint8_t   m_bTimerNeedsInit;  // 0x65
    uint8_t   m_pad66[2];         // 0x66
    uint8_t   m_bFlag68;          // 0x68
    uint8_t   m_pad69[3];         // 0x69
    uint32_t  m_nFlags;           // 0x6C

    CTaskComplexSmartFleePoint* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    void* GetAvoidancePos_Impl(CPed* pPed);
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexSmartFleePoint, 0x70);
VALIDATE_OFFSET(CTaskComplexSmartFleePoint, m_vOrigin, 0x30);
VALIDATE_OFFSET(CTaskComplexSmartFleePoint, m_nFlags, 0x6C);

class CTaskComplexWanderFlee : public CTaskComplex {
public:
    float     m_fMoveBlendRatio;  // 0x14
    float     m_fDir;             // 0x18
    uint32_t  m_pad1C;            // 0x1C
    float     m_fSpeed;           // 0x20
    uint8_t   m_pad24[0x1C];      // 0x24
    CTaskVec4 m_vNextNodePos;     // 0x40
    float     m_fTargetHeading;   // 0x50
    uint32_t  m_nFlags;           // 0x54
    uint32_t  m_nTimerStart;      // 0x58
    int32_t   m_nTimerDuration;   // 0x5C
    uint8_t   m_bTimerStarted;    // 0x60
    uint8_t   m_pad61[0x0F];      // 0x61
    void*     m_pRouteData;       // 0x70

    CTaskComplexWanderFlee* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    float GetMoveBlendRatio_Impl(CPed* pPed);
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    int32_t GetWanderType_Impl();
};
VALIDATE_SIZE(CTaskComplexWanderFlee, 0x74);
VALIDATE_OFFSET(CTaskComplexWanderFlee, m_vNextNodePos, 0x40);
VALIDATE_OFFSET(CTaskComplexWanderFlee, m_pRouteData, 0x70);

class CTaskComplexLeaveCarAndFlee : public CTaskComplex {
public:
    CVehicle* m_pVehicle;     // 0x14
    int32_t   m_nLeaveFlags;  // 0x18
    uint32_t  m_pad1C;        // 0x1C
    CTaskVec4 m_vFleeOrigin;  // 0x20
    int32_t   m_nFleeTime;    // 0x30

    CTaskComplexLeaveCarAndFlee* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexLeaveCarAndFlee, 0x34);
VALIDATE_OFFSET(CTaskComplexLeaveCarAndFlee, m_vFleeOrigin, 0x20);

class CTaskComplexReact : public CTaskComplex {
public:
    uint8_t   m_pad14[0x0C];       // 0x14
    CTaskVec4 m_vSourcePos;        // 0x20
    uint32_t  m_nParam30;          // 0x30
    int32_t   m_nReactType;        // 0x34
    void*     m_pAnimBlendData;    // 0x38
    CEntity*  m_pSourceEntity;     // 0x3C
    float     m_fLoopTimer;        // 0x40
    uint8_t   m_bCheckedLoopEvent; // 0x44
    uint8_t   m_bInCombat;         // 0x45
    uint8_t   m_bFlag46;           // 0x46
    uint8_t   m_pad47;             // 0x47
    uint8_t   m_bUseAnim;          // 0x48
    uint8_t   m_pad49[3];          // 0x49

    CTaskComplexReact* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    void* GetAnimBlendData_Impl();
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexReact, 0x4C);
VALIDATE_OFFSET(CTaskComplexReact, m_pAnimBlendData, 0x38);
VALIDATE_OFFSET(CTaskComplexReact, m_bUseAnim, 0x48);

class CTaskComplexReactToGunAimedAt : public CTaskComplex {
public:
    CPed*   m_pAimerPed;         // 0x14
    int32_t m_nReactionTimerMs;  // 0x18

    CTaskComplexReactToGunAimedAt* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexReactToGunAimedAt, 0x1C);
VALIDATE_OFFSET(CTaskComplexReactToGunAimedAt, m_pAimerPed, 0x14);

class CTaskComplexReactToRanPedOver : public CTaskComplex {
public:
    CVehicle* m_pVehicle;      // 0x14
    CPed*     m_pVictimPed;    // 0x18
    uint8_t   m_pad1C[0x14];   // 0x1C
    int32_t   m_nReactionType; // 0x30
    float     m_fImpactSpeed;  // 0x34

    CTaskComplexReactToRanPedOver* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexReactToRanPedOver, 0x38);
VALIDATE_OFFSET(CTaskComplexReactToRanPedOver, m_pVictimPed, 0x18);
VALIDATE_OFFSET(CTaskComplexReactToRanPedOver, m_nReactionType, 0x30);

class CTaskComplexShockingEventFlee : public CTaskComplex {
public:
    uint8_t   m_pad14[0x0C];     // 0x14
    int32_t   m_nEventType;      // 0x20 (shocking event copy starts here)
    uint8_t   m_pad24[0x0C];     // 0x24
    CTaskVec4 m_vEventPos;       // 0x30
    uint8_t   m_pad40[6];        // 0x40
    uint8_t   m_bHasSourceEntity;// 0x46
    uint8_t   m_pad47;           // 0x47
    CEntity*  m_pSourceEntity;   // 0x48
    uint8_t   m_pad4C[0x24];     // 0x4C
    uint8_t   m_bFlag70;         // 0x70
    uint8_t   m_pad71[3];        // 0x71

    CTaskComplexShockingEventFlee* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    void* GetAvoidancePos_Impl(CPed* pPed);
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
    int32_t GetShockingReactionType_Impl();
};
VALIDATE_SIZE(CTaskComplexShockingEventFlee, 0x74);
VALIDATE_OFFSET(CTaskComplexShockingEventFlee, m_vEventPos, 0x30);
VALIDATE_OFFSET(CTaskComplexShockingEventFlee, m_pSourceEntity, 0x48);

// ============================================================================
// Aiming, Cover & Player Gun Complex Tasks
// ============================================================================

class CTaskComplexGoIntoCover : public CTaskComplex {
public:
    uint8_t   m_pad14[0x0C];        // 0x14
    CTaskVec4 m_vCoverPos;          // 0x20
    CEntity*  m_pTargetEntity;      // 0x30
    float     m_fParam34;           // 0x34
    uint8_t   m_bFindDynamicCover;  // 0x38
    uint8_t   m_pad39[3];           // 0x39

    CTaskComplexGoIntoCover* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexGoIntoCover, 0x3C);
VALIDATE_OFFSET(CTaskComplexGoIntoCover, m_vCoverPos, 0x20);
VALIDATE_OFFSET(CTaskComplexGoIntoCover, m_bFindDynamicCover, 0x38);

class CTaskComplexGoToPointAiming : public CTaskComplex {
public:
    int32_t   m_nMoveState;     // 0x14
    CEntity*  m_pAimEntity;     // 0x18
    uint32_t  m_pad1C;          // 0x1C
    CTaskVec4 m_vAimPos;        // 0x20
    CTaskVec4 m_vTargetPos;     // 0x30
    float     m_fTargetRadius;  // 0x40
    float     m_fSlowDownDist;  // 0x44
    uint8_t   m_bUseNavMesh;    // 0x48
    uint8_t   m_pad49[3];       // 0x49

    CTaskComplexGoToPointAiming* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexGoToPointAiming, 0x4C);
VALIDATE_OFFSET(CTaskComplexGoToPointAiming, m_vTargetPos, 0x30);
VALIDATE_OFFSET(CTaskComplexGoToPointAiming, m_bUseNavMesh, 0x48);

class CTaskComplexGoToPointShooting : public CTaskComplexGoToPointAiming {
public:
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
};
VALIDATE_SIZE(CTaskComplexGoToPointShooting, 0x4C);

class CTaskComplexMoveAroundCoverPoints : public CTaskComplex {
public:
    uint32_t  m_vtableMoveInterface; // 0x14
    float     m_fMoveBlendRatio;     // 0x18
    uint32_t  m_pad1C;               // 0x1C
    CTaskVec4 m_vCurrentTarget;      // 0x20
    CTaskVec4 m_vCoverCenter;        // 0x30
    CTaskVec4 m_vDestPos;            // 0x40
    uint32_t  m_nParam50;            // 0x50
    uint8_t   m_bFlag54;             // 0x54
    uint8_t   m_bFlag55;             // 0x55
    uint8_t   m_pad56[2];            // 0x56
    int32_t   m_nCornerState;        // 0x58

    CTaskComplexMoveAroundCoverPoints* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    void* GetMoveInterface_Impl();
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexMoveAroundCoverPoints, 0x5C);
VALIDATE_OFFSET(CTaskComplexMoveAroundCoverPoints, m_vtableMoveInterface, 0x14);
VALIDATE_OFFSET(CTaskComplexMoveAroundCoverPoints, m_nCornerState, 0x58);

class CTaskComplexNewUseCover : public CTaskComplex {
public:
    uint8_t   m_pad14[0x0C];     // 0x14
    CTaskVec4 m_vThreatPos;      // 0x20
    CEntity*  m_pThreatEntity;   // 0x30
    uint8_t   m_bFlag34;         // 0x34
    uint8_t   m_nCoverFlags;     // 0x35
    uint8_t   m_pad36[2];        // 0x36
    int32_t   m_nCoverState;     // 0x38
    uint32_t  m_pad3C;           // 0x3C
    float     m_fTimeInCover;    // 0x40
    uint8_t   m_pad44[0x10];     // 0x44
    uint8_t   m_aLosHelper[8];   // 0x54

    CTaskComplexNewUseCover* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexNewUseCover, 0x5C);
VALIDATE_OFFSET(CTaskComplexNewUseCover, m_nCoverFlags, 0x35);
VALIDATE_OFFSET(CTaskComplexNewUseCover, m_aLosHelper, 0x54);

class CTaskComplexPlayerGun : public CTaskComplex {
public:
    uint8_t  m_aAnimRequest[0x10]; // 0x14
    int32_t  m_nAnimGroupId;       // 0x24
    uint8_t  m_bAnimLoaded;        // 0x28
    uint8_t  m_pad29[3];           // 0x29
    int32_t  m_nAnimFlags;         // 0x2C
    CEntity* m_pAimedAtEntity;     // 0x30
    CEntity* m_pSecondAimEntity;   // 0x34
    float    m_fAimTime;           // 0x38

    CTaskComplexPlayerGun* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexPlayerGun, 0x3C);
VALIDATE_OFFSET(CTaskComplexPlayerGun, m_nAnimGroupId, 0x24);
VALIDATE_OFFSET(CTaskComplexPlayerGun, m_pAimedAtEntity, 0x30);

class CTaskComplexPlayerInCover : public CTaskComplex {
public:
    uint32_t m_pad14;          // 0x14
    uint8_t  m_bFlag18;        // 0x18
    uint8_t  m_bWasCrouching;  // 0x19
    uint8_t  m_pad1A[2];       // 0x1A

    CTaskComplexPlayerInCover* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexPlayerInCover, 0x1C);
VALIDATE_OFFSET(CTaskComplexPlayerInCover, m_bFlag18, 0x18);

class CTaskComplexSeekCover : public CTaskComplex {
public:
    uint8_t   m_pad14[0x0C];     // 0x14
    CTaskVec4 m_vThreatPos;      // 0x20
    CEntity*  m_pThreatEntity;   // 0x30
    uint8_t   m_pad34[0x28];     // 0x34
    uint8_t   m_bFlag5C;         // 0x5C
    uint8_t   m_pad5D[3];        // 0x5D
    uint8_t   m_aNavPath[0x0C];  // 0x60
    uint8_t   m_aLosProbe[8];    // 0x6C
    void*     m_pCoverPoint;     // 0x74
    uint8_t   m_pad78[8];        // 0x78
    CTaskVec4 m_vCoverPos;       // 0x80
    uint32_t  m_nModeFlags;      // 0x90
    uint8_t   m_nSeekFlags;      // 0x94
    uint8_t   m_pad95[3];        // 0x95
    float     m_fMoveBlendRatio; // 0x98
    uint32_t  m_pad9C;           // 0x9C
    CTaskVec4 m_vFinalCoverPos;  // 0xA0
    CEntity*  m_pAimTarget;      // 0xB0
    int32_t   m_nSlideAnimId;    // 0xB4
    float     m_fSlideStartDist; // 0xB8

    CTaskComplexSeekCover* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
    CTask* CreateWaitSubTask_Impl(int32_t durationMs);
};
VALIDATE_SIZE(CTaskComplexSeekCover, 0xBC);
VALIDATE_OFFSET(CTaskComplexSeekCover, m_pCoverPoint, 0x74);
VALIDATE_OFFSET(CTaskComplexSeekCover, m_nModeFlags, 0x90);
VALIDATE_OFFSET(CTaskComplexSeekCover, m_pAimTarget, 0xB0);

class CTaskComplexSeekCoverShooting : public CTaskComplexSeekCover {
public:
    CTask* Clone_Impl();
    CTask* CreateWaitSubTask_Impl(int32_t durationMs);
    bool IsShootingAtTarget_Impl();
};
VALIDATE_SIZE(CTaskComplexSeekCoverShooting, 0xBC);

class CTaskComplexSeekEntityAiming : public CTaskComplex {
public:
    CEntity* m_pTargetEntity; // 0x14
    float    m_fSeekRadius;   // 0x18
    float    m_fAimRange;     // 0x1C

    CTaskComplexSeekEntityAiming* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexSeekEntityAiming, 0x20);
VALIDATE_OFFSET(CTaskComplexSeekEntityAiming, m_fAimRange, 0x1C);

class CTaskComplexSlideIntoCover : public CTaskComplex {
public:
    int32_t   m_nAnimGroupId;     // 0x14
    int32_t   m_nAnimId;          // 0x18
    uint32_t  m_pad1C;            // 0x1C
    CTaskVec4 m_vCoverPos;        // 0x20
    float     m_fTargetHeading;   // 0x30
    float     m_fSpeedScale;      // 0x34
    float     m_fAnimDist;        // 0x38
    uint8_t   m_bClearCoverOnFar; // 0x3C
    uint8_t   m_pad3D[3];         // 0x3D
    int32_t   m_nTurnDirection;   // 0x40

    CTaskComplexSlideIntoCover* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool ProcessMoveSignals_Impl(CPed* pPed, float fTimeStep);
    CTask* CreateNextSubTask_Impl(CPed* pPed);
    CTask* CreateFirstSubTask_Impl(CPed* pPed);
    CTask* ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskComplexSlideIntoCover, 0x44);
VALIDATE_OFFSET(CTaskComplexSlideIntoCover, m_vCoverPos, 0x20);
VALIDATE_OFFSET(CTaskComplexSlideIntoCover, m_nTurnDirection, 0x40);

// ============================================================================
// Simple Combat & Arrest Tasks (15 classes)
// ============================================================================

class CTaskSimpleAimGun : public CTaskSimple {
public:
    CEntity*  m_pTargetEntity;       // 0x14
    uint8_t   m_pad18[8];            // 0x18
    CTaskVec4 m_vTargetPos;          // 0x20
    uint8_t   m_pad30[0x10];         // 0x30
    float     m_fParam40;            // 0x40
    uint8_t   m_pad44[0x18];         // 0x44
    float     m_fParam5C;            // 0x5C
    float     m_fParam60;            // 0x60
    void*     m_pAimAnim;            // 0x64
    uint32_t  m_pad68;               // 0x68
    float     m_fAnimPhaseThreshold; // 0x6C
    uint8_t   m_pad70[0x0C];         // 0x70
    uint8_t   m_bStateChanged;       // 0x7C
    uint8_t   m_pad7D[3];            // 0x7D
    int32_t   m_nState;              // 0x80
    uint32_t  m_nUnk84;              // 0x84
    uint32_t  m_pad88;               // 0x88
    uint32_t  m_nFlags;              // 0x8C
    uint8_t   m_pad90[0x0C];         // 0x90
    int32_t   m_nAbortState;         // 0x9C
    uint8_t   m_padA0;               // 0xA0
    uint8_t   m_bUseIk;              // 0xA1
    uint8_t   m_padA2[2];            // 0xA2
    uint32_t  m_nIkFlags;            // 0xA4
    uint32_t  m_nUnkA8;              // 0xA8

    CTaskSimpleAimGun* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    bool ProcessPed_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskSimpleAimGun, 0xAC);
VALIDATE_OFFSET(CTaskSimpleAimGun, m_pAimAnim, 0x64);
VALIDATE_OFFSET(CTaskSimpleAimGun, m_nState, 0x80);
VALIDATE_OFFSET(CTaskSimpleAimGun, m_bUseIk, 0xA1);

class CTaskSimpleArrestPed : public CTaskSimple {
public:
    CPed*   m_pTargetPed;      // 0x14
    uint8_t m_bFinished;       // 0x18
    uint8_t m_pad19[3];        // 0x19
    void*   m_pAnimBlendData;  // 0x1C
    int32_t m_nAnimId;         // 0x20
    float   m_fTimer;          // 0x24

    CTaskSimpleArrestPed* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    void* GetAnimBlendData_Impl();
    bool ProcessPed_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskSimpleArrestPed, 0x28);
VALIDATE_OFFSET(CTaskSimpleArrestPed, m_pAnimBlendData, 0x1C);
VALIDATE_OFFSET(CTaskSimpleArrestPed, m_fTimer, 0x24);

class CTaskSimpleCombatRoll : public CTaskSimple {
public:
    int32_t m_nRollDirection; // 0x14

    CTaskSimpleCombatRoll* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    bool ProcessPed_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskSimpleCombatRoll, 0x18);
VALIDATE_OFFSET(CTaskSimpleCombatRoll, m_nRollDirection, 0x14);

class CTaskSimpleFireGun : public CTaskSimple {
public:
    CEntity*  m_pTargetEntity;       // 0x14
    uint8_t   m_pad18[8];            // 0x18
    CTaskVec4 m_vTargetPos;          // 0x20
    CTaskVec4 m_vAimDir;             // 0x30
    uint16_t  m_nRoundsToFire;       // 0x40
    uint8_t   m_pad42[0x1E];         // 0x42
    float     m_fParam60;            // 0x60
    float     m_fBlendOutDelta;      // 0x64
    void*     m_pMainAnim;           // 0x68
    void*     m_pSecondaryAnim;      // 0x6C
    float     m_fAnimPhaseThreshold; // 0x70
    uint8_t   m_pad74[0x0C];         // 0x74
    uint8_t   m_bStateChanged;       // 0x80
    uint8_t   m_pad81[3];            // 0x81
    int32_t   m_nState;              // 0x84
    uint32_t  m_pad88;               // 0x88
    uint32_t  m_nAnimEventFlags;     // 0x8C
    uint32_t  m_nFlags;              // 0x90
    uint8_t   m_pad94[0x0C];         // 0x94
    int32_t   m_nAbortState;         // 0xA0
    uint32_t  m_nIkFlags;            // 0xA4
    uint32_t  m_nUnkA8;              // 0xA8
    void*     m_pFireAnim;           // 0xAC
    uint8_t   m_bUseIk;              // 0xB0
    uint8_t   m_padB1[3];            // 0xB1
    uint32_t  m_nTimeFiringMs;       // 0xB4
    uint8_t   m_padB8[5];            // 0xB8
    uint8_t   m_bNeedsCleanup;       // 0xBD
    uint8_t   m_padBE[2];            // 0xBE

    CTaskSimpleFireGun* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    bool ProcessPed_Impl(CPed* pPed);
    bool ProcessPedPostPhysics_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskSimpleFireGun, 0xC0);
VALIDATE_OFFSET(CTaskSimpleFireGun, m_pMainAnim, 0x68);
VALIDATE_OFFSET(CTaskSimpleFireGun, m_nState, 0x84);
VALIDATE_OFFSET(CTaskSimpleFireGun, m_bNeedsCleanup, 0xBD);

class CTaskSimpleMeleeActionResult : public CTaskSimple {
public:
    void*    m_pActionData;    // 0x14
    void*    m_pUnk18;         // 0x18
    CEntity* m_pTargetEntity;  // 0x1C
    uint8_t  m_bFlag20;        // 0x20
    uint8_t  m_bHasAnim;       // 0x21
    uint8_t  m_pad22[2];       // 0x22
    void*    m_pAnimBlendData; // 0x24
    uint8_t  m_bAnimFinished;  // 0x28
    uint8_t  m_pad29[0x0B];    // 0x29
    int32_t  m_nAnimGroupId;   // 0x34
    uint8_t  m_pad38[0x18];    // 0x38
    float    m_fBlendOutDelta; // 0x50
    uint32_t m_pad54;          // 0x54
    uint32_t m_nParam58;       // 0x58
    uint8_t  m_nFlags5C;       // 0x5C
    uint8_t  m_nFlags5D;       // 0x5D
    uint8_t  m_pad5E[2];       // 0x5E

    CTaskSimpleMeleeActionResult* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    bool ProcessPed_Impl(CPed* pPed);
    bool ProcessPedPostPhysics_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskSimpleMeleeActionResult, 0x60);
VALIDATE_OFFSET(CTaskSimpleMeleeActionResult, m_pAnimBlendData, 0x24);
VALIDATE_OFFSET(CTaskSimpleMeleeActionResult, m_nFlags5D, 0x5D);

class CTaskSimplePlayAnimAndSlideIntoCover : public CTaskSimple {
public:
    int32_t   m_nAnimGroupId;      // 0x14
    int32_t   m_nAnimId;           // 0x18
    float     m_fBlendDelta;       // 0x1C
    CTaskVec4 m_vSlideTarget;      // 0x20
    CTaskVec4 m_vCoverPointPos;    // 0x30
    CTaskVec4 m_vInitialDelta;     // 0x40
    float     m_fMoveScale;        // 0x50
    uint8_t   m_bProcessedPhysics; // 0x54
    uint8_t   m_bHasInitialDelta;  // 0x55
    uint8_t   m_bStoppedVelocity;  // 0x56
    uint8_t   m_pad57;             // 0x57
    float     m_fHeadingOffset;    // 0x58

    CTaskSimplePlayAnimAndSlideIntoCover* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool ProcessMoveSignals_Impl(CPed* pPed, float fTimeStep);
    bool ProcessPed_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskSimplePlayAnimAndSlideIntoCover, 0x5C);
VALIDATE_OFFSET(CTaskSimplePlayAnimAndSlideIntoCover, m_vSlideTarget, 0x20);
VALIDATE_OFFSET(CTaskSimplePlayAnimAndSlideIntoCover, m_fHeadingOffset, 0x58);

class CTaskSimplePlayAnimAndSlideOutOfCover : public CTaskSimple {
public:
    int32_t   m_nAnimGroupId;      // 0x14
    int32_t   m_nAnimId;           // 0x18
    float     m_fBlendDelta;       // 0x1C
    CTaskVec4 m_vTargetPos;        // 0x20
    uint8_t   m_bProcessedPhysics; // 0x30
    uint8_t   m_pad31[0x1F];       // 0x31
    float     m_fHeadingOffset;    // 0x50
    uint8_t   m_bSubtractNormal;   // 0x54
    uint8_t   m_pad55[3];          // 0x55

    CTaskSimplePlayAnimAndSlideOutOfCover* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool ProcessMoveSignals_Impl(CPed* pPed, float fTimeStep);
    bool ProcessPed_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskSimplePlayAnimAndSlideOutOfCover, 0x58);
VALIDATE_OFFSET(CTaskSimplePlayAnimAndSlideOutOfCover, m_fHeadingOffset, 0x50);
VALIDATE_OFFSET(CTaskSimplePlayAnimAndSlideOutOfCover, m_bSubtractNormal, 0x54);

class CTaskSimplePlayUpperCombatAnim : public CTaskSimple {
public:
    int32_t m_nState;            // 0x14
    uint8_t m_aAnimRequest[0xC]; // 0x18
    int32_t m_nAnimGroupId;      // 0x24
    int32_t m_nAnimId;           // 0x28

    CTaskSimplePlayUpperCombatAnim* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    bool ProcessPed_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskSimplePlayUpperCombatAnim, 0x2C);
VALIDATE_OFFSET(CTaskSimplePlayUpperCombatAnim, m_nAnimGroupId, 0x24);

class CTaskSimplePlayerAimProjectile : public CTaskSimple {
public:
    int32_t   m_nState;       // 0x14
    float     m_fTotalTime;   // 0x18
    float     m_fStateTime;   // 0x1C
    CTaskVec4 m_vAimVelocity; // 0x20
    uint8_t   m_bAimPressed;  // 0x30
    uint8_t   m_pad31[3];     // 0x31
    int32_t   m_nThrowType;   // 0x34

    CTaskSimplePlayerAimProjectile* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    void* GetAnimBlendData_Impl();
    bool ProcessPed_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskSimplePlayerAimProjectile, 0x38);
VALIDATE_OFFSET(CTaskSimplePlayerAimProjectile, m_vAimVelocity, 0x20);
VALIDATE_OFFSET(CTaskSimplePlayerAimProjectile, m_nThrowType, 0x34);

class CTaskSimplePlayerBeArrested : public CTaskSimple {
public:
    CPed*   m_pArrestingCop;   // 0x14
    float   m_fTimer;          // 0x18
    uint8_t m_bPrevStickMoved; // 0x1C
    uint8_t m_pad1D[3];        // 0x1D

    CTaskSimplePlayerBeArrested* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    bool ProcessPed_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskSimplePlayerBeArrested, 0x20);
VALIDATE_OFFSET(CTaskSimplePlayerBeArrested, m_pArrestingCop, 0x14);
VALIDATE_OFFSET(CTaskSimplePlayerBeArrested, m_bPrevStickMoved, 0x1C);

class CTaskSimpleReloadGun : public CTaskSimple {
public:
    uint8_t  m_pad14[0x2C];       // 0x14
    float    m_fBlendIn;          // 0x40
    float    m_fBlendOut;         // 0x44
    void*    m_pReloadAnim;       // 0x48
    int32_t  m_nRoundsRemaining;  // 0x4C
    uint8_t  m_bStateChanged;     // 0x50
    uint8_t  m_pad51[3];          // 0x51
    int32_t  m_nState;            // 0x54
    uint32_t m_pad58;             // 0x58
    uint32_t m_nAnimEventFlags;   // 0x5C
    uint32_t m_nFlags;            // 0x60
    int32_t  m_nResult;           // 0x64

    CTaskSimpleReloadGun* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    bool ProcessPed_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskSimpleReloadGun, 0x68);
VALIDATE_OFFSET(CTaskSimpleReloadGun, m_pReloadAnim, 0x48);
VALIDATE_OFFSET(CTaskSimpleReloadGun, m_nResult, 0x64);

class CTaskSimpleSetCharCombatDecisionMaker : public CTaskSimple {
public:
    int32_t m_nDecisionMakerType; // 0x14

    CTaskSimpleSetCharCombatDecisionMaker* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    bool ProcessPed_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskSimpleSetCharCombatDecisionMaker, 0x18);
VALIDATE_OFFSET(CTaskSimpleSetCharCombatDecisionMaker, m_nDecisionMakerType, 0x14);

class CTaskSimpleSetCharIgnoreWeaponRangeFlag : public CTaskSimple {
public:
    uint8_t m_bIgnoreWeaponRange; // 0x14
    uint8_t m_pad15[3];           // 0x15

    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    bool ProcessPed_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskSimpleSetCharIgnoreWeaponRangeFlag, 0x18);
VALIDATE_OFFSET(CTaskSimpleSetCharIgnoreWeaponRangeFlag, m_bIgnoreWeaponRange, 0x14);

class CTaskSimpleThrowProjectile : public CTaskSimple {
public:
    int32_t   m_nState;         // 0x14
    uint8_t   m_pad18[8];       // 0x18
    CTaskVec4 m_vThrowVelocity; // 0x20
    CTaskVec4 m_vTargetPos;     // 0x30
    uint32_t  m_nParam40;       // 0x40
    uint32_t  m_nParam44;       // 0x44
    uint8_t   m_bFaceThrowDir;  // 0x48
    uint8_t   m_bTriedRelease;  // 0x49
    uint8_t   m_bReleased;      // 0x4A
    uint8_t   m_pad4B;          // 0x4B
    int32_t   m_nThrowType;     // 0x4C

    CTaskSimpleThrowProjectile* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    bool ProcessPed_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskSimpleThrowProjectile, 0x50);
VALIDATE_OFFSET(CTaskSimpleThrowProjectile, m_vThrowVelocity, 0x20);
VALIDATE_OFFSET(CTaskSimpleThrowProjectile, m_nThrowType, 0x4C);

class CTaskSimpleTogglePedThreatScanner : public CTaskSimple {
public:
    uint8_t m_bScanPedThreats;     // 0x14
    uint8_t m_bScanVehicleThreats; // 0x15
    uint8_t m_bScanObjectThreats;  // 0x16
    uint8_t m_pad17;               // 0x17

    CTaskSimpleTogglePedThreatScanner* ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* Clone_Impl();
    eTaskType GetTaskType_Impl();
    bool MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);
    bool ProcessPed_Impl(CPed* pPed);
};
VALIDATE_SIZE(CTaskSimpleTogglePedThreatScanner, 0x18);
VALIDATE_OFFSET(CTaskSimpleTogglePedThreatScanner, m_bScanObjectThreats, 0x16);

void InstallTasksCombatArrestHooks();
