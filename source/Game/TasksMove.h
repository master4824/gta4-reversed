#pragma once

#include "Game/TaskMove.h"
#include "Game/TaskTypes.h"

#include <cstdint>

// ============================================================================
// CTaskSimpleMove* Extensions (Multiple Inheritance: CTaskSimple + CTaskMoveInterface)
// ============================================================================
class CTaskSimpleMoveDoNothing : public CTaskSimpleMove {
public:
    int32_t m_nUnk20; // +0x20
};
VALIDATE_SIZE(CTaskSimpleMoveDoNothing, 0x24);
VALIDATE_OFFSET(CTaskSimpleMoveDoNothing, m_nUnk20, 0x20);

class CTaskSimpleMoveAchieveHeading : public CTaskSimpleMove {
public:
    float   m_fDesiredHeading; // +0x20
    float   m_fChangeRateMult; // +0x24
    float   m_fHeadingTol;     // +0x28
    uint8_t m_nHeadingFlags;   // +0x2C
    uint8_t m_pad2D[3];        // +0x2D
};
VALIDATE_SIZE(CTaskSimpleMoveAchieveHeading, 0x30);
VALIDATE_OFFSET(CTaskSimpleMoveAchieveHeading, m_fDesiredHeading, 0x20);
VALIDATE_OFFSET(CTaskSimpleMoveAchieveHeading, m_fHeadingTol,     0x28);

class CTaskSimpleMoveMeleeMovement : public CTaskSimpleMove {
public:
    CEntity* m_pTargetPed;      // +0x20
    float    m_fRange1;         // +0x24
    float    m_fRange2;         // +0x28
    float    m_fRange3;         // +0x2C
    uint8_t  m_nTargetFlags;    // +0x30
    uint8_t  m_pad31[3];        // +0x31
    CEntity* m_pSecondaryPed;   // +0x34
    float    m_fSecRange1;      // +0x38
    float    m_fSecRange2;      // +0x3C
    float    m_fSecRange3;      // +0x40
    uint8_t  m_pad44[0x1C];     // +0x44
    float    m_fUnk60;          // +0x60
    float    m_fUnk64;          // +0x64
    uint8_t  m_nMeleeMoveFlags; // +0x68
    uint8_t  m_pad69[3];        // +0x69
};
VALIDATE_SIZE(CTaskSimpleMoveMeleeMovement, 0x6C);
VALIDATE_OFFSET(CTaskSimpleMoveMeleeMovement, m_pTargetPed,      0x20);
VALIDATE_OFFSET(CTaskSimpleMoveMeleeMovement, m_pSecondaryPed,   0x34);
VALIDATE_OFFSET(CTaskSimpleMoveMeleeMovement, m_nMeleeMoveFlags, 0x68);

// ============================================================================
// CTaskComplexMove* Extensions (Multiple Inheritance: CTaskComplex + CTaskMoveInterface)
// ============================================================================
class CTaskComplexMoveGoToPointAndStandStill : public CTaskComplexMove {
public:
    TaskVec4 m_vecTarget;          // +0x20
    float    m_fTargetRadius;      // +0x30
    float    m_fTargetHeight;      // +0x34
    float    m_fSlowDownDistance;  // +0x38
    uint32_t m_nMoveFlags;         // +0x3C
};
VALIDATE_SIZE(CTaskComplexMoveGoToPointAndStandStill, 0x40);
VALIDATE_OFFSET(CTaskComplexMoveGoToPointAndStandStill, m_vecTarget,         0x20);
VALIDATE_OFFSET(CTaskComplexMoveGoToPointAndStandStill, m_fTargetRadius,     0x30);
VALIDATE_OFFSET(CTaskComplexMoveGoToPointAndStandStill, m_fSlowDownDistance, 0x38);
VALIDATE_OFFSET(CTaskComplexMoveGoToPointAndStandStill, m_nMoveFlags,        0x3C);

class CTaskComplexGoToPointAndStandStillTimed : public CTaskComplexMoveGoToPointAndStandStill {
public:
    int32_t    m_nTimeLimitMs; // +0x40
    CTaskTimer m_timer;        // +0x44
};
VALIDATE_SIZE(CTaskComplexGoToPointAndStandStillTimed, 0x50);
VALIDATE_OFFSET(CTaskComplexGoToPointAndStandStillTimed, m_nTimeLimitMs, 0x40);
VALIDATE_OFFSET(CTaskComplexGoToPointAndStandStillTimed, m_timer,        0x44);

class CTaskComplexMoveGoToPointRelativeToEntityAndStandStill : public CTaskComplexMove {
public:
    TaskVec4   m_vecLocalOffset; // +0x20
    TaskVec4   m_vecWorldTarget; // +0x30
    CEntity*   m_pEntity;        // +0x40
    float      m_fTargetRadius;  // +0x44
    int32_t    m_nTimeLimitMs;   // +0x48
    CTaskTimer m_timer;          // +0x4C
};
VALIDATE_SIZE(CTaskComplexMoveGoToPointRelativeToEntityAndStandStill, 0x58);
VALIDATE_OFFSET(CTaskComplexMoveGoToPointRelativeToEntityAndStandStill, m_pEntity,      0x40);
VALIDATE_OFFSET(CTaskComplexMoveGoToPointRelativeToEntityAndStandStill, m_nTimeLimitMs, 0x48);
VALIDATE_OFFSET(CTaskComplexMoveGoToPointRelativeToEntityAndStandStill, m_timer,        0x4C);

class CTaskComplexMoveGoToPointStandStillAchieveHeading : public CTaskComplexMove {
public:
    TaskVec4 m_vecTarget;        // +0x20
    float    m_fTargetRadius;    // +0x30
    float    m_fDesiredHeading;  // +0x34
    bool     m_bUnk38;           // +0x38
    bool     m_bUnk39;           // +0x39
    uint8_t  m_pad3A[2];         // +0x3A
};
VALIDATE_SIZE(CTaskComplexMoveGoToPointStandStillAchieveHeading, 0x3C);
VALIDATE_OFFSET(CTaskComplexMoveGoToPointStandStillAchieveHeading, m_fDesiredHeading, 0x34);

class CTaskComplexMoveReturnToRoute : public CTaskComplexMove {
public:
    TaskVec4 m_vecRoutePos; // +0x20
    float    m_fTolerance;  // +0x30
};
VALIDATE_SIZE(CTaskComplexMoveReturnToRoute, 0x34);
VALIDATE_OFFSET(CTaskComplexMoveReturnToRoute, m_vecRoutePos, 0x20);
VALIDATE_OFFSET(CTaskComplexMoveReturnToRoute, m_fTolerance,  0x30);

class CTaskComplexMoveGetOntoMainNavMesh : public CTaskComplexMove {
public:
    TaskVec4   m_vecStartPos;       // +0x20
    TaskVec4   m_vecTargetPos;      // +0x30
    int32_t    m_nTimeLimitMs;      // +0x40
    CTaskTimer m_timer;             // +0x44
    void*      m_pPathHandle;       // +0x50
    void*      m_pSearchHandle;     // +0x54
    int32_t    m_nSearchState;      // +0x58
    bool       m_bFoundPoint;       // +0x5C
    uint8_t    m_pad5D[3];          // +0x5D
};
VALIDATE_SIZE(CTaskComplexMoveGetOntoMainNavMesh, 0x60);
VALIDATE_OFFSET(CTaskComplexMoveGetOntoMainNavMesh, m_pPathHandle,  0x50);
VALIDATE_OFFSET(CTaskComplexMoveGetOntoMainNavMesh, m_nSearchState, 0x58);

class CTaskComplexMoveGetToPointContinuous : public CTaskComplexMove {
public:
    float    m_fRestartRadius; // +0x20
    float    m_fTargetRadius;  // +0x24
    float    m_fSlowDownDist;  // +0x28
    uint8_t  m_pad2C[4];       // +0x2C
    TaskVec4 m_vecTarget;      // +0x30
};
VALIDATE_SIZE(CTaskComplexMoveGetToPointContinuous, 0x40);
VALIDATE_OFFSET(CTaskComplexMoveGetToPointContinuous, m_vecTarget, 0x30);

class CTaskComplexMoveFollowNavMeshRoute : public CTaskComplexMove {
public:
    TaskVec4   m_vecTarget;              // +0x20
    TaskVec4   m_vecSubTarget;           // +0x30
    TaskVec4   m_vecPartialTarget;       // +0x40
    float      m_fTargetRadius;          // +0x50
    float      m_fSlowDownDistance;      // +0x54
    float      m_fStopRadius;            // +0x58
    float      m_fMaxSlope;              // +0x5C
    float      m_fKeepMovingDist;        // +0x60
    float      m_fKeepMovingHeading;     // +0x64
    float      m_fUnk68;                 // +0x68
    void*      m_pPathHandle;            // +0x6C
    void*      m_pRoutePoints;           // +0x70
    void*      m_pDynamicEntityRoute;    // +0x74
    uint32_t   m_aWaypointFlags[8];      // +0x78
    int8_t     m_nCurrentWaypoint;       // +0x98
    uint8_t    m_nFailedSearchCount;     // +0x99
    int8_t     m_nStuckCount;            // +0x9A
    uint8_t    m_pad9B;                  // +0x9B
    int32_t    m_nTimeLimitMs;           // +0x9C
    CTaskTimer m_mainTimer;              // +0xA0
    CTaskTimer m_retryTimer;             // +0xAC
    CTaskTimer m_waitPathTimer;          // +0xB8
    CTaskTimer m_repathTimer;            // +0xC4
    uint16_t   m_nBlockedTimeMs;         // +0xD0
    uint16_t   m_nMaxBlockedTimeMs;      // +0xD2
    int16_t    m_nUnkD4;                 // +0xD4
    uint8_t    m_padD6[2];               // +0xD6
    uint32_t   m_nNavFlags;              // +0xD8
    uint32_t   m_nNavFlags2;             // +0xDC
    void*      m_pCustomCallback;        // +0xE0
};
VALIDATE_SIZE(CTaskComplexMoveFollowNavMeshRoute, 0xE4);
VALIDATE_OFFSET(CTaskComplexMoveFollowNavMeshRoute, m_pPathHandle, 0x6C);
VALIDATE_OFFSET(CTaskComplexMoveFollowNavMeshRoute, m_mainTimer,   0xA0);
VALIDATE_OFFSET(CTaskComplexMoveFollowNavMeshRoute, m_nNavFlags,   0xD8);

class CTaskComplexMoveWaitForTraffic : public CTaskComplexMove {
public:
    CTaskTimer m_timeoutTimer;  // +0x20
    CTaskTimer m_recheckTimer;  // +0x2C
    uint8_t    m_pad38[8];      // +0x38
    TaskVec4   m_vecRoadStart;  // +0x40
    TaskVec4   m_vecRoadEnd;    // +0x50
    bool       m_bRoadClear;    // +0x60
    uint8_t    m_pad61[3];      // +0x61
};
VALIDATE_SIZE(CTaskComplexMoveWaitForTraffic, 0x64);
VALIDATE_OFFSET(CTaskComplexMoveWaitForTraffic, m_timeoutTimer, 0x20);
VALIDATE_OFFSET(CTaskComplexMoveWaitForTraffic, m_bRoadClear,   0x60);

class CTaskComplexMoveGoToShelterAndWait : public CTaskComplexMove {
public:
    float      m_fMoveBlend;      // +0x20
    float      m_fSearchRadius;   // +0x24
    int32_t    m_nWaitTimeMs;     // +0x28
    int32_t    m_nState;          // +0x2C
    void*      m_pShelterHandle;  // +0x30
    CTaskTimer m_waitTimer;       // +0x34
    TaskVec4   m_vecShelterPos;   // +0x40
    uint32_t   m_nShelterFlags;   // +0x50
};
VALIDATE_SIZE(CTaskComplexMoveGoToShelterAndWait, 0x54);
VALIDATE_OFFSET(CTaskComplexMoveGoToShelterAndWait, m_pShelterHandle, 0x30);
VALIDATE_OFFSET(CTaskComplexMoveGoToShelterAndWait, m_nShelterFlags,  0x50);

class CTaskComplexMove_StepAwayFromCollisionObjects : public CTaskComplexMove {
public:
    TaskVec4   m_vecTargetPos; // +0x20
    CTaskTimer m_timer;        // +0x30
};
VALIDATE_SIZE(CTaskComplexMove_StepAwayFromCollisionObjects, 0x3C);
VALIDATE_OFFSET(CTaskComplexMove_StepAwayFromCollisionObjects, m_vecTargetPos, 0x20);
VALIDATE_OFFSET(CTaskComplexMove_StepAwayFromCollisionObjects, m_timer,        0x30);

void InstallTasksMoveHooks();

