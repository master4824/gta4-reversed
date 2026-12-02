#pragma once

#include "Game/Task.h"
#include "Game/TaskTypes.h"

#include <cstdint>

// ============================================================================
// CTaskSimpleNone (VTable: 0x00D810AC, Size: 0x14)
// ============================================================================
class CTaskSimpleNone : public CTaskSimple {
public:
    CTaskSimpleNone* Ctor_Impl();                       // 0x004484D0
    CTask*           Clone_Impl() const;                // 0x004484F0
    eTaskType        GetTaskType_Impl() const;          // 0x00448520
    CTaskSimpleNone* ScalarDtor_Impl(uint8_t flags);    // 0x00448530
};
VALIDATE_SIZE(CTaskSimpleNone, 0x14);

// ============================================================================
// CTaskSimpleDoNothing (VTable: 0x00D6F104, Size: 0x20)
// ============================================================================
class CTaskSimpleDoNothing : public CTaskSimple {
public:
    int32_t m_nDurationMs; // +0x14
    bool    m_bFinished;   // +0x18
    uint8_t m_pad19[3];    // +0x19
    int32_t m_nSubState;   // +0x1C

    CTaskSimpleDoNothing* Ctor_Impl(int32_t durationMs, int32_t subState); // 0x00448570
};
VALIDATE_SIZE(CTaskSimpleDoNothing, 0x20);
VALIDATE_OFFSET(CTaskSimpleDoNothing, m_nDurationMs, 0x14);
VALIDATE_OFFSET(CTaskSimpleDoNothing, m_bFinished,   0x18);
VALIDATE_OFFSET(CTaskSimpleDoNothing, m_nSubState,   0x1C);

// ============================================================================
// CTaskSimplePause (VTable: 0x00D808DC, Size: 0x24)
// ============================================================================
class CTaskSimplePause : public CTaskSimple {
public:
    CTaskTimer m_timer;       // +0x14
    int32_t    m_nDurationMs; // +0x20

    CTaskSimplePause* Ctor_Impl(int32_t durationMs); // 0x00438B20
};
VALIDATE_SIZE(CTaskSimplePause, 0x24);
VALIDATE_OFFSET(CTaskSimplePause, m_timer,       0x14);
VALIDATE_OFFSET(CTaskSimplePause, m_nDurationMs, 0x20);

// ============================================================================
// CTaskSimplePauseSystemTimer (VTable: 0x00D80934, Size: 0x24)
// ============================================================================
class CTaskSimplePauseSystemTimer : public CTaskSimple {
public:
    CTaskTimer m_timer;       // +0x14
    int32_t    m_nDurationMs; // +0x20

    CTaskSimplePauseSystemTimer* Ctor_Impl(int32_t durationMs); // 0x009AD8B0
};
VALIDATE_SIZE(CTaskSimplePauseSystemTimer, 0x24);
VALIDATE_OFFSET(CTaskSimplePauseSystemTimer, m_nDurationMs, 0x20);

// ============================================================================
// CTaskSimpleStandStill (VTable: 0x00D8659C, Size: 0x48)
// ============================================================================
class CTaskSimpleStandStill : public CTaskSimple {
public:
    uint8_t    m_pad14[0x1C]; // +0x14
    int32_t    m_nDurationMs; // +0x30
    float      m_fBlendDelta; // +0x34
    CTaskTimer m_timer;       // +0x38
    bool       m_bLooped;     // +0x44
    bool       m_bUseAnim;    // +0x45
    uint8_t    m_pad46[2];    // +0x46
};
VALIDATE_SIZE(CTaskSimpleStandStill, 0x48);
VALIDATE_OFFSET(CTaskSimpleStandStill, m_nDurationMs, 0x30);
VALIDATE_OFFSET(CTaskSimpleStandStill, m_fBlendDelta, 0x34);
VALIDATE_OFFSET(CTaskSimpleStandStill, m_timer,       0x38);
VALIDATE_OFFSET(CTaskSimpleStandStill, m_bLooped,     0x44);

// ============================================================================
// CTaskSimpleAnim Hierarchy (VTable: 0x00D8C64C, Size: 0x1C)
// ============================================================================
class CTaskSimpleAnim : public CTaskSimple {
public:
    void*   m_pAnimBlend;  // +0x14
    uint8_t m_nAnimFlags;  // +0x18 (bit 0: finished, bit 1: holdLastFrame, bit 2: interruptible, bit 3: hasBlend, bit 4: fastBlendOut)
    uint8_t m_nAnimFlags2; // +0x19
    uint8_t m_pad1A[2];    // +0x1A
};
VALIDATE_SIZE(CTaskSimpleAnim, 0x1C);
VALIDATE_OFFSET(CTaskSimpleAnim, m_pAnimBlend,  0x14);
VALIDATE_OFFSET(CTaskSimpleAnim, m_nAnimFlags,  0x18);

class CTaskSimpleRunAnim : public CTaskSimpleAnim {
public:
    int16_t   m_nAnimGroupId;    // +0x1C
    int16_t   m_nAnimId;         // +0x1E
    float     m_fBlendDelta;     // +0x20
    float     m_fRate;           // +0x24
    float     m_fStartPhase;     // +0x28
    uint32_t  m_nInterruptFlags; // +0x2C
    eTaskType m_eTaskType;       // +0x30
};
VALIDATE_SIZE(CTaskSimpleRunAnim, 0x34);
VALIDATE_OFFSET(CTaskSimpleRunAnim, m_nAnimGroupId,    0x1C);
VALIDATE_OFFSET(CTaskSimpleRunAnim, m_nAnimId,         0x1E);
VALIDATE_OFFSET(CTaskSimpleRunAnim, m_nInterruptFlags, 0x2C);
VALIDATE_OFFSET(CTaskSimpleRunAnim, m_eTaskType,       0x30);

class CTaskSimpleRunTimedAnim : public CTaskSimpleAnim {
public:
    int32_t    m_nAnimGroupId;    // +0x1C
    int32_t    m_nAnimId;         // +0x20
    float      m_fBlendInDelta;   // +0x24
    float      m_fBlendOutDelta;  // +0x28
    int32_t    m_nDurationMs;     // +0x2C
    CTaskTimer m_timer;           // +0x30
    eTaskType  m_eTaskType;       // +0x3C
};
VALIDATE_SIZE(CTaskSimpleRunTimedAnim, 0x40);
VALIDATE_OFFSET(CTaskSimpleRunTimedAnim, m_nDurationMs, 0x2C);
VALIDATE_OFFSET(CTaskSimpleRunTimedAnim, m_timer,       0x30);
VALIDATE_OFFSET(CTaskSimpleRunTimedAnim, m_eTaskType,   0x3C);

// ============================================================================
// CTaskSimpleTriggerLookAt (VTable: 0x00D86A2C, Size: 0x50)
// ============================================================================
class CTaskSimpleTriggerLookAt : public CTaskSimple {
public:
    uint8_t  m_pad14[0x0C];   // +0x14
    TaskVec4 m_vecOffset;     // +0x20
    CEntity* m_pTargetEntity; // +0x30
    int32_t  m_nDurationMs;   // +0x34
    int32_t  m_nBoneTag;      // +0x38
    int8_t   m_nPriority;     // +0x3C
    uint8_t  m_pad3D[3];      // +0x3D
    int32_t  m_nBlendTimeMs;  // +0x40
    float    m_fSpeed;        // +0x44
    int32_t  m_nLookFlags;    // +0x48
    bool     m_bHasEntity;    // +0x4C
    uint8_t  m_pad4D[3];      // +0x4D

    CTask*   Clone_Impl() const;         // 0x00A239A0
    bool     ProcessPed_Impl(CPed* pPed);// 0x00A1EA50
};
VALIDATE_SIZE(CTaskSimpleTriggerLookAt, 0x50);
VALIDATE_OFFSET(CTaskSimpleTriggerLookAt, m_vecOffset,     0x20);
VALIDATE_OFFSET(CTaskSimpleTriggerLookAt, m_pTargetEntity, 0x30);
VALIDATE_OFFSET(CTaskSimpleTriggerLookAt, m_bHasEntity,    0x4C);

// ============================================================================
// CTaskSimpleSwapWeapon (VTable: 0x00D8FD0C, Size: 0x28)
// ============================================================================
class CTaskSimpleSwapWeapon : public CTaskSimple {
public:
    uint32_t m_nSwapFlags;     // +0x14
    uint32_t m_nWaitElapsedMs; // +0x18
    int32_t  m_nNewWeaponType; // +0x1C
    int32_t  m_nOldWeaponType; // +0x20
    float    m_fHidePhase;     // +0x24

    eTaskType GetTaskType_Impl() const;                                              // 0x004D41A0
    CTask*    Clone_Impl() const;                                                    // 0x00AA6E00
    bool      MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);// 0x00AA6870
    CTaskSimpleSwapWeapon* ScalarDtor_Impl(uint8_t flags);                           // 0x00AA6E30
};
VALIDATE_SIZE(CTaskSimpleSwapWeapon, 0x28);
VALIDATE_OFFSET(CTaskSimpleSwapWeapon, m_nSwapFlags,     0x14);
VALIDATE_OFFSET(CTaskSimpleSwapWeapon, m_nNewWeaponType, 0x1C);
VALIDATE_OFFSET(CTaskSimpleSwapWeapon, m_fHidePhase,     0x24);

// ============================================================================
// CTaskSimpleFall (VTable: 0x00DC27A4, Size: 0x2C)
// ============================================================================
class CTaskSimpleFall : public CTaskSimple {
public:
    int32_t  m_nState;            // +0x14
    int32_t  m_nAnimGroupId;      // +0x18
    int32_t  m_nAnimId;           // +0x1C
    void*    m_pAnimBlend;        // +0x20
    uint32_t m_nInitialGroundMs;  // +0x24
    uint32_t m_nRemainGroundMs;   // +0x28

    eTaskType        GetTaskType_Impl() const;                                              // 0x004D0D50
    CTask*           Clone_Impl() const;                                                    // 0x00C73CC0
    bool             MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);// 0x00C73B10
    CTaskSimpleFall* ScalarDtor_Impl(uint8_t flags);                                        // 0x00C741C0
};
VALIDATE_SIZE(CTaskSimpleFall, 0x2C);
VALIDATE_OFFSET(CTaskSimpleFall, m_nState,           0x14);
VALIDATE_OFFSET(CTaskSimpleFall, m_pAnimBlend,       0x20);
VALIDATE_OFFSET(CTaskSimpleFall, m_nRemainGroundMs,  0x28);

// ============================================================================
// CTaskSimpleGetUp (VTable: 0x00DC27FC, Size: 0x28)
// ============================================================================
class CTaskSimpleGetUp : public CTaskSimple {
public:
    int32_t m_nState;              // +0x14
    int32_t m_nAnimGroupId;        // +0x18
    int32_t m_nAnimId;             // +0x1C
    bool    m_bCheckRagdollBlend;  // +0x20
    bool    m_bUsedGroup4;         // +0x21
    bool    m_bEarlyBlendOut;      // +0x22
    uint8_t m_pad23;               // +0x23
    float   m_fEarlyBlendOutPhase; // +0x24

    eTaskType         GetTaskType_Impl() const;                                              // 0x00C73810
    CTask*            Clone_Impl() const;                                                    // 0x00C73CF0
    bool              MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);// 0x00C73830
    CTaskSimpleGetUp* ScalarDtor_Impl(uint8_t flags);                                        // 0x00C741F0
};
VALIDATE_SIZE(CTaskSimpleGetUp, 0x28);
VALIDATE_OFFSET(CTaskSimpleGetUp, m_nState,              0x14);
VALIDATE_OFFSET(CTaskSimpleGetUp, m_bCheckRagdollBlend,  0x20);
VALIDATE_OFFSET(CTaskSimpleGetUp, m_fEarlyBlendOutPhase, 0x24);

// ============================================================================
// CTaskSimpleJumpLaunch (VTable: 0x00D9265C, Size: 0x94)
// ============================================================================
class CTaskSimpleJumpLaunch : public CTaskSimple {
public:
    int32_t  m_nState;             // +0x14
    uint8_t  m_pad18[0x08];        // +0x18
    TaskVec4 m_vecClimbPos;        // +0x20
    float    m_fClimbHeading;      // +0x30
    CEntity* m_pClimbEntity;       // +0x34
    int32_t  m_nClimbMaterial;     // +0x38
    uint8_t  m_pad3C[0x44];        // +0x3C
    TaskVec4 m_vecTargetPos;       // +0x80
    int16_t  m_nJumpFlags;         // +0x90
    uint8_t  m_nLaunchFlags;       // +0x92
    uint8_t  m_pad93;              // +0x93

    eTaskType              GetTaskType_Impl() const;                                              // 0x00AB42B0
    CTask*                 Clone_Impl() const;                                                    // 0x00AB6060
    bool                   MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);// 0x00AB42C0
    CTaskSimpleJumpLaunch* ScalarDtor_Impl(uint8_t flags);                                        // 0x00AB7960
};
VALIDATE_SIZE(CTaskSimpleJumpLaunch, 0x94);
VALIDATE_OFFSET(CTaskSimpleJumpLaunch, m_vecClimbPos,  0x20);
VALIDATE_OFFSET(CTaskSimpleJumpLaunch, m_pClimbEntity, 0x34);
VALIDATE_OFFSET(CTaskSimpleJumpLaunch, m_nJumpFlags,   0x90);
VALIDATE_OFFSET(CTaskSimpleJumpLaunch, m_nLaunchFlags, 0x92);

// ============================================================================
// CTaskSimpleClimb (VTable: 0x00DCB45C, Size: 0x90)
// ============================================================================
class CTaskSimpleClimb : public CTaskSimple {
public:
    int32_t  m_nState;        // +0x14
    uint8_t  m_pad18[0x08];   // +0x18
    TaskVec4 m_vecTargetPos;  // +0x20
    float    m_fHeading;      // +0x30
    uint8_t  m_pad34[0x0C];   // +0x34
    TaskVec4 m_vecOffset;     // +0x40
    TaskVec4 m_vecNormal;     // +0x50
    float    m_fZOffset;      // +0x60
    CEntity* m_pClimbEntity;  // +0x64
    int32_t  m_nClimbType;    // +0x68
    uint8_t  m_pad6C[0x0C];   // +0x6C
    int32_t  m_nAnimGroupId;  // +0x78
    int32_t  m_nAnimId;       // +0x7C
    float    m_fPrevPhase;    // +0x80
    uint8_t  m_pad84[0x04];   // +0x84
    int8_t   m_nSurfaceId;    // +0x88
    uint8_t  m_nClimbFlags;   // +0x89
    uint8_t  m_pad8A[0x06];   // +0x8A

    eTaskType         GetTaskType_Impl() const;         // 0x004D2650
    CTask*            Clone_Impl() const;               // 0x00CB3890
    CTaskSimpleClimb* ScalarDtor_Impl(uint8_t flags);   // 0x00CB4AF0
};
VALIDATE_SIZE(CTaskSimpleClimb, 0x90);
VALIDATE_OFFSET(CTaskSimpleClimb, m_vecTargetPos, 0x20);
VALIDATE_OFFSET(CTaskSimpleClimb, m_pClimbEntity, 0x64);
VALIDATE_OFFSET(CTaskSimpleClimb, m_nClimbFlags,  0x89);

// ============================================================================
// CTaskSimpleClimbLadder (VTable: 0x00DCB244, Size: 0xD0)
// ============================================================================
class CTaskSimpleClimbLadder : public CTaskSimple {
public:
    int32_t  m_nLadderFlags;      // +0x14
    int32_t  m_nState;            // +0x18
    int32_t  m_nExitState;        // +0x1C
    int32_t  m_nRequestedDir;     // +0x20
    uint32_t m_nStartTimeMs;      // +0x24
    int32_t  m_nStepDelayMs;      // +0x28
    uint8_t  m_pad2C[0x04];       // +0x2C
    TaskVec4 m_vecTop;            // +0x30
    TaskVec4 m_vecBottom;         // +0x40
    float    m_fHeading;          // +0x50
    float    m_fDeltaZ;           // +0x54
    int32_t  m_nStepCounter;      // +0x58
    float    m_fSlideStartZ;      // +0x5C
    void*    m_pLadderAnimBlend;  // +0x60
    uint8_t  m_pad64[0x0C];       // +0x64
    TaskVec4 m_vecStartPos;       // +0x70
    TaskVec4 m_vecDesiredPos;     // +0x80
    TaskVec4 m_vecExitTopPos;     // +0x90
    int32_t  m_nIdleCycles;       // +0xA0
    float    m_fStepBaseZ;        // +0xA4
    float    m_fStepHeight;       // +0xA8
    uint8_t  m_padAC[0x04];       // +0xAC
    TaskVec4 m_vecAnchorPos;      // +0xB0
    float    m_fSprintTimer;      // +0xC0
    int32_t  m_nMountWaitFrames;  // +0xC4
    bool     m_bNeedsInit;        // +0xC8
    bool     m_bUnkC9;            // +0xC9
    bool     m_bApplyPhysics;     // +0xCA
    bool     m_bCanGetOffTop;     // +0xCB
    bool     m_bTopExitReady;     // +0xCC
    bool     m_bSnapPosition;     // +0xCD
    bool     m_bPlayingSlideSfx;  // +0xCE
    uint8_t  m_padCF;             // +0xCF

    eTaskType               GetTaskType_Impl() const;         // 0x00CADCE0
    CTask*                  Clone_Impl() const;               // 0x00CAFAD0
    CTaskSimpleClimbLadder* ScalarDtor_Impl(uint8_t flags);   // 0x00CB0F60
};
VALIDATE_SIZE(CTaskSimpleClimbLadder, 0xD0);
VALIDATE_OFFSET(CTaskSimpleClimbLadder, m_vecTop,        0x30);
VALIDATE_OFFSET(CTaskSimpleClimbLadder, m_vecDesiredPos, 0x80);
VALIDATE_OFFSET(CTaskSimpleClimbLadder, m_bNeedsInit,    0xC8);

// ============================================================================
// CTaskSimpleSlideToCoord (VTable: 0x00D8598C, Size: 0xF0)
// ============================================================================
class CTaskSimpleSlideToCoord : public CTaskSimpleAnim {
public:
    uint8_t  m_pad1C[0x44];      // +0x1C (CTaskSimpleRunNamedAnim fields)
    char     m_szAnimName[32];   // +0x60
    char     m_szDictName[24];   // +0x80
    float    m_fBlendDelta;      // +0x98
    int32_t  m_nAnimFlags;       // +0x9C
    uint8_t  m_padA0[0x10];      // +0xA0
    int32_t  m_nBlendGroupFlags; // +0xB0
    uint8_t  m_padB4[0x0C];      // +0xB4
    TaskVec4 m_vecTargetPos;     // +0xC0
    float    m_fDeltaX;          // +0xD0
    float    m_fDeltaY;          // +0xD4
    float    m_fTargetHeading;   // +0xD8
    float    m_fHeadingSpeed;    // +0xDC
    float    m_fSlideSpeed;      // +0xE0
    float    m_fTargetRadius;    // +0xE4
    int32_t  m_nTimeoutMs;       // +0xE8
    uint8_t  m_nSlideFlags;      // +0xEC (bit 0: firstFrame, bit 1: hasAnim)
    uint8_t  m_padED[3];         // +0xED

    eTaskType                GetTaskType_Impl() const;                                              // 0x00A0B1E0
    bool                     MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);// 0x00A0B2D0
    CTask*                   Clone_Impl() const;                                                    // 0x00A132C0
    CTaskSimpleSlideToCoord* ScalarDtor_Impl(uint8_t flags);                                        // 0x00A19940
};
VALIDATE_SIZE(CTaskSimpleSlideToCoord, 0xF0);
VALIDATE_OFFSET(CTaskSimpleSlideToCoord, m_vecTargetPos,  0xC0);
VALIDATE_OFFSET(CTaskSimpleSlideToCoord, m_fTargetHeading,0xD8);
VALIDATE_OFFSET(CTaskSimpleSlideToCoord, m_nSlideFlags,   0xEC);

// ============================================================================
// CTaskSimplePlayRandomAmbients (VTable: 0x00D7C5FC, Size: 0x90)
// ============================================================================
class CTaskSimplePlayRandomAmbients : public CTaskSimple {
public:
    int32_t  m_nCurClipIndex;   // +0x14
    int32_t  m_nUnk18;          // +0x18
    int32_t  m_nActiveEvent;    // +0x1C
    void*    m_pAmbientObj;     // +0x20
    void*    m_pUpperBlend;     // +0x24
    void*    m_pLowerBlend;     // +0x28
    int32_t  m_nUnk2C;          // +0x2C
    float    m_fNextPlayTimer;  // +0x30
    float    m_fBlendWeight;    // +0x34
    uint8_t  m_pad38[0x08];     // +0x38
    TaskVec4 m_vecLookAtTarget; // +0x40
    float    m_fIdleTimer;      // +0x50
    int32_t  m_nUnk54;          // +0x54
    int32_t  m_nContextFlags;   // +0x58
    uint8_t  m_nAmbientFlags;   // +0x5C
    uint8_t  m_nAmbientFlags2;  // +0x5D
    uint8_t  m_pad5E[0x1A];     // +0x5E
    int32_t  m_nAmbientState;   // +0x78
    uint8_t  m_pad7C[0x10];     // +0x7C
    bool     m_bStopSoundFlag;  // +0x8C
    uint8_t  m_pad8D[3];        // +0x8D

    eTaskType                      GetTaskType_Impl() const;         // 0x004D3620
    CTask*                         Clone_Impl() const;               // 0x00980640
    CTaskSimplePlayRandomAmbients* ScalarDtor_Impl(uint8_t flags);   // 0x00984220
};
VALIDATE_SIZE(CTaskSimplePlayRandomAmbients, 0x90);
VALIDATE_OFFSET(CTaskSimplePlayRandomAmbients, m_vecLookAtTarget, 0x40);
VALIDATE_OFFSET(CTaskSimplePlayRandomAmbients, m_nAmbientFlags,   0x5C);
VALIDATE_OFFSET(CTaskSimplePlayRandomAmbients, m_nAmbientState,   0x78);

void InstallTasksSimpleHooks();

