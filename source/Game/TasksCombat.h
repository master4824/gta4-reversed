#pragma once

#include "Game/Task.h"
#include "Game/TaskTypes.h"

#include <cstdint>

// ============================================================================
// CTaskComplexCombat (VTable: 0x00D8E00C, Size: 0x98)
// ============================================================================
class CTaskComplexCombat : public CTaskComplex {
public:
    uint8_t    m_pad14[0x0C];         // +0x14
    TaskVec4   m_vecStartPos;         // +0x20
    CTaskTimer m_timer30;             // +0x30
    CPed*      m_pTargetPed;          // +0x3C
    CPed*      m_pPrimaryTargetPed;   // +0x40
    eTaskType  m_eSubtaskType;        // +0x44
    CEntity*   m_pSecondaryEntity1;   // +0x48
    CEntity*   m_pSecondaryEntity2;   // +0x4C
    int32_t    m_nUnk50;              // +0x50
    float      m_fUnk54;              // +0x54
    float      m_fReevalTimer;        // +0x58
    float      m_fMaxDuration;        // +0x5C
    uint32_t   m_nCombatFlags;        // +0x60
    int8_t     m_nUnk64;              // +0x64
    uint8_t    m_pad65[3];            // +0x65
    float      m_fUnk68;              // +0x68
    float      m_fFireDuration;       // +0x6C
    float      m_fFlankCooldown;      // +0x70
    float      m_fDecisionCooldown;   // +0x74
    uint8_t    m_pad78[8];            // +0x78
    TaskVec4   m_vecLastKnownTarget;  // +0x80
    float      m_fUnk90;              // +0x90
    float      m_fTimeoutRemaining;   // +0x94

    eTaskType           GetTaskType_Impl() const;       // 0x00A74D50
    CTask*              Clone_Impl() const;             // 0x00A80A70
    CTaskComplexCombat* ScalarDtor_Impl(uint8_t flags); // 0x00A8E270
};
VALIDATE_SIZE(CTaskComplexCombat, 0x98);
VALIDATE_OFFSET(CTaskComplexCombat, m_timer30,           0x30);
VALIDATE_OFFSET(CTaskComplexCombat, m_pTargetPed,        0x3C);
VALIDATE_OFFSET(CTaskComplexCombat, m_pPrimaryTargetPed, 0x40);
VALIDATE_OFFSET(CTaskComplexCombat, m_pSecondaryEntity1, 0x48);
VALIDATE_OFFSET(CTaskComplexCombat, m_pSecondaryEntity2, 0x4C);
VALIDATE_OFFSET(CTaskComplexCombat, m_nCombatFlags,      0x60);

// ============================================================================
// CTaskComplexCombatSubtask Base & Derived Subtasks (Size: 0x40)
// ============================================================================
class CTaskComplexCombatSubtask : public CTaskComplex {
public:
    int32_t   m_nSubtaskResult;     // +0x14
    CPed*     m_pTargetPed;         // +0x18
    bool      m_bAbortRequested;    // +0x1C
    uint8_t   m_nSubtaskFlags;      // +0x1D
    uint8_t   m_pad1E[2];           // +0x1E
    eTaskType m_eNextCombatSubtask; // +0x20
    uint8_t   m_pad24[0x1C];        // +0x24
};
VALIDATE_SIZE(CTaskComplexCombatSubtask, 0x40);
VALIDATE_OFFSET(CTaskComplexCombatSubtask, m_nSubtaskResult,     0x14);
VALIDATE_OFFSET(CTaskComplexCombatSubtask, m_pTargetPed,         0x18);
VALIDATE_OFFSET(CTaskComplexCombatSubtask, m_eNextCombatSubtask, 0x20);

class CTaskComplexCombatFireSubtask : public CTaskComplexCombatSubtask {
public:
    float    m_fFireTimer;      // +0x40
    bool     m_bTimedFire;      // +0x44
    uint8_t  m_pad45[3];        // +0x45
    int32_t  m_nUnk48;          // +0x48
    uint8_t  m_pad4C[4];        // +0x4C
    TaskVec4 m_vecTargetPos;    // +0x50
    uint8_t  m_nFireFlags;      // +0x60
    uint8_t  m_pad61[3];        // +0x61
    int32_t  m_nUnk64;          // +0x64
    CEntity* m_pAlternatePed;   // +0x68
    float    m_fAltScanTimer;   // +0x6C
    bool     m_bUnk70;          // +0x70
    uint8_t  m_pad71[3];        // +0x71

    eTaskType                      GetTaskType_Impl() const;       // 0x00A754D0
    CTask*                         Clone_Impl() const;             // 0x00A804F0
    CTaskComplexCombatFireSubtask* ScalarDtor_Impl(uint8_t flags); // 0x00A8F2C0
};
VALIDATE_SIZE(CTaskComplexCombatFireSubtask, 0x74);
VALIDATE_OFFSET(CTaskComplexCombatFireSubtask, m_vecTargetPos, 0x50);
VALIDATE_OFFSET(CTaskComplexCombatFireSubtask, m_nFireFlags,   0x60);

class CTaskComplexCombatAdvanceSubtask : public CTaskComplexCombatSubtask {
public:
    uint8_t  m_nAdvanceFlags;    // +0x40
    uint8_t  m_pad41[3];         // +0x41
    float    m_fTimer;           // +0x44
    float    m_fMinDist;         // +0x48
    uint8_t  m_navHandle[0x0C];  // +0x4C
    uint8_t  m_losHandle[0x08];  // +0x58
    float    m_fPrevDist;        // +0x60
    uint8_t  m_pad64[0x0C];      // +0x64
    TaskVec4 m_vecCoverPos;      // +0x70
    TaskVec4 m_vecCoverTarget;   // +0x80
    float    m_fCoverCheckTimer; // +0x90

    eTaskType                         GetTaskType_Impl() const;       // 0x00A75C70
    CTask*                            Clone_Impl() const;             // 0x00A80540
    CTaskComplexCombatAdvanceSubtask* ScalarDtor_Impl(uint8_t flags); // 0x00A8F970
};
VALIDATE_SIZE(CTaskComplexCombatAdvanceSubtask, 0x94);
VALIDATE_OFFSET(CTaskComplexCombatAdvanceSubtask, m_nAdvanceFlags, 0x40);

class CTaskComplexCombatSeekCoverSubtask : public CTaskComplexCombatSubtask {
public:
    uint8_t  m_nCoverFlags;  // +0x40
    uint8_t  m_pad41[0x0F];  // +0x41
    TaskVec4 m_vecTargetPos; // +0x50
    bool     m_bCloseRange;  // +0x60
    uint8_t  m_pad61[3];     // +0x61

    eTaskType                           GetTaskType_Impl() const;                                              // 0x00A75E10
    CTask*                              Clone_Impl() const;                                                    // 0x00A805A0
    bool                                MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);// 0x00A7B380
    CTaskComplexCombatSeekCoverSubtask* ScalarDtor_Impl(uint8_t flags);                                        // 0x00A8F9C0
};
VALIDATE_SIZE(CTaskComplexCombatSeekCoverSubtask, 0x64);
VALIDATE_OFFSET(CTaskComplexCombatSeekCoverSubtask, m_vecTargetPos, 0x50);

class CTaskComplexCombatChargeSubtask : public CTaskComplexCombatSubtask {
public:
    eTaskType                        GetTaskType_Impl() const;       // 0x00A76080
    CTask*                           Clone_Impl() const;             // 0x00A805E0
    CTaskComplexCombatChargeSubtask* ScalarDtor_Impl(uint8_t flags); // 0x00A8FB30
};
VALIDATE_SIZE(CTaskComplexCombatChargeSubtask, 0x40);

class CTaskComplexCombatBustPed : public CTaskComplexCombatSubtask {
public:
    eTaskType                  GetTaskType_Impl() const;       // 0x00A76770
    CTask*                     Clone_Impl() const;             // 0x00A806D0
    CTaskComplexCombatBustPed* ScalarDtor_Impl(uint8_t flags); // 0x00A8FBF0
};
VALIDATE_SIZE(CTaskComplexCombatBustPed, 0x40);

// ============================================================================
// CTaskComplexGun (VTable: 0x00D8C484, Size: 0xAC)
// ============================================================================
class CTaskComplexGun : public CTaskComplex {
public:
    CEntity* m_pTargetEntity;  // +0x14
    uint8_t  m_pad18[0x08];    // +0x18
    TaskVec4 m_vecTargetPos;   // +0x20
    float    m_fDuration;      // +0x30
    int16_t  m_nBurstCount;    // +0x34
    int16_t  m_nMinBurst;      // +0x36
    int16_t  m_nMaxBurst;      // +0x38
    int16_t  m_nNumShots;      // +0x3A
    uint8_t  m_pad3C[4];       // +0x3C
    float    m_fAimTime;       // +0x40
    uint8_t  m_pad44[0x24];    // +0x44
    void*    m_pWeaponInfo;    // +0x68
    uint8_t  m_aStateNext[6];  // +0x6C
    uint8_t  m_nGunStyle;      // +0x72
    int8_t   m_nGunCommand;    // +0x73
    uint32_t m_nGunFlags;      // +0x74
    int32_t  m_nFinishReason;  // +0x78
    bool     m_bWasCrouched;   // +0x7C
    bool     m_bForceFinish;   // +0x7D
    uint8_t  m_pad7E[0x1E];    // +0x7E
    uint32_t m_nOverrideFlags; // +0x9C
    int32_t  m_nOverrideAnim;  // +0xA0
    float    m_fMeleeCooldown; // +0xA4
    float    m_fElapsedTime;   // +0xA8

    eTaskType        GetTaskType_Impl() const;                                              // 0x004F2FF0
    bool             MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);// 0x00A5FFF0
    CTaskComplexGun* ScalarDtor_Impl(uint8_t flags);                                        // 0x00A62280
};
VALIDATE_SIZE(CTaskComplexGun, 0xAC);
VALIDATE_OFFSET(CTaskComplexGun, m_pTargetEntity, 0x14);
VALIDATE_OFFSET(CTaskComplexGun, m_nGunFlags,     0x74);
VALIDATE_OFFSET(CTaskComplexGun, m_fElapsedTime,  0xA8);

// ============================================================================
// CTaskComplexMelee (VTable: 0x00D68474, Size: 0xF4)
// ============================================================================
class CTaskComplexMelee : public CTaskComplex {
public:
    uint8_t    m_pad14[0x1C];       // +0x14
    int32_t    m_nActionCode;       // +0x30
    uint8_t    m_pad34[0x1C];       // +0x34
    CEntity*   m_pTargetPed;        // +0x50
    uint8_t    m_animSlots[0x78];   // +0x54..+0xCB (10 x 0x0C anim request helpers)
    CEntity*   m_pSecondaryTarget;  // +0xCC
    int32_t    m_nUnkD0;            // +0xD0
    int32_t    m_nUnkD4;            // +0xD4
    int32_t    m_nUnkD8;            // +0xD8
    CTaskTimer m_meleeTimer;        // +0xDC
    void*      m_pUnkE8;            // +0xE8
    void*      m_pUnkEC;            // +0xEC
    uint8_t    m_nMeleeFlags;       // +0xF0
    uint8_t    m_nMeleeFlags2;      // +0xF1
    uint8_t    m_padF2[2];          // +0xF2

    eTaskType          GetTaskType_Impl() const;                                              // 0x00891140
    bool               MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);// 0x00893FB0
    CTask*             CreateFirstSubTask_Impl(CPed* pPed);                                   // 0x008966A0
    CTask*             CreateNextSubTask_Impl(CPed* pPed);                                    // 0x008966F0
    CTaskComplexMelee* ScalarDtor_Impl(uint8_t flags);                                        // 0x00895600
    void               FreeAnimHelpers_Impl();                                                // 0x0088F840
    void               RequestMeleeAnims_Impl(CPed* pPed);                                    // 0x0088F910
    void               ReleaseMeleeAnims_Impl();                                              // 0x0088FA10
    void               Destructor_Impl();                                                     // 0x00891150
    bool               CanAbortMeleeSubTask_Impl(uint8_t checkSecondary);                     // 0x008911D0
};
VALIDATE_SIZE(CTaskComplexMelee, 0xF4);
VALIDATE_OFFSET(CTaskComplexMelee, m_pTargetPed,       0x50);
VALIDATE_OFFSET(CTaskComplexMelee, m_pSecondaryTarget, 0xCC);
VALIDATE_OFFSET(CTaskComplexMelee, m_meleeTimer,       0xDC);
VALIDATE_OFFSET(CTaskComplexMelee, m_pUnkE8,           0xE8);
VALIDATE_OFFSET(CTaskComplexMelee, m_pUnkEC,           0xEC);
VALIDATE_OFFSET(CTaskComplexMelee, m_nMeleeFlags,      0xF0);

// ============================================================================
// CTaskComplexAimAndThrowProjectile / CTaskComplexThrowProjectile
// ============================================================================
class CTaskComplexAimAndThrowProjectile : public CTaskComplex {
public:
    CEntity* m_pTargetEntity; // +0x14
    uint8_t  m_pad18[8];      // +0x18
    TaskVec4 m_vecTargetPos;  // +0x20
    bool     m_bHasCoord;     // +0x30
    uint8_t  m_pad31[3];      // +0x31
    float    m_fCookTimer;    // +0x34

    eTaskType                          GetTaskType_Impl() const;       // 0x00CAB480
    CTask*                             Clone_Impl() const;             // 0x00CAC1E0
    CTaskComplexAimAndThrowProjectile* ScalarDtor_Impl(uint8_t flags); // 0x00CAD860
};
VALIDATE_SIZE(CTaskComplexAimAndThrowProjectile, 0x38);
VALIDATE_OFFSET(CTaskComplexAimAndThrowProjectile, m_vecTargetPos, 0x20);
VALIDATE_OFFSET(CTaskComplexAimAndThrowProjectile, m_fCookTimer,   0x34);

class CTaskComplexThrowProjectile : public CTaskComplex {
public:
    uint8_t  m_pad14[0x0C];    // +0x14
    TaskVec4 m_vecVelocity;    // +0x20
    TaskVec4 m_vecTargetPos;   // +0x30
    int32_t  m_nAnimGroupId;   // +0x40
    int32_t  m_nAnimId;        // +0x44
    bool     m_bFaceTarget;    // +0x48
    bool     m_bThrown;        // +0x49
    uint8_t  m_pad4A[2];       // +0x4A
    int32_t  m_nThrowType;     // +0x4C

    eTaskType                    GetTaskType_Impl() const;          // 0x00CAB520
    CTask*                       Clone_Impl() const;                // 0x00CABE70
    CTask*                       CreateFirstSubTask_Impl(CPed* pPed);// 0x00CAC4A0
    CTask*                       CreateNextSubTask_Impl(CPed* pPed); // 0x00CAB540
    CTask*                       ControlSubTask_Impl(CPed* pPed);   // 0x00CAB5B0
    CTaskComplexThrowProjectile* ScalarDtor_Impl(uint8_t flags);    // 0x00CAD890
};
VALIDATE_SIZE(CTaskComplexThrowProjectile, 0x50);
VALIDATE_OFFSET(CTaskComplexThrowProjectile, m_vecVelocity, 0x20);
VALIDATE_OFFSET(CTaskComplexThrowProjectile, m_nThrowType,  0x4C);

void InstallTasksCombatHooks();
