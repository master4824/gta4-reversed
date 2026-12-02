#pragma once

#include "Game/Task.h"
#include "Game/TaskTypes.h"

#include <cstdint>

// ============================================================================
// CTaskList (VTable: 0x00D86A24, Size: 0x44)
// ============================================================================
class CTaskList {
public:
    virtual ~CTaskList(); // slot[0] -> 0x00A23980

    CTask* m_apTasks[16]; // +0x04 .. +0x43
};
VALIDATE_SIZE(CTaskList, 0x44);
VALIDATE_OFFSET(CTaskList, m_apTasks, 0x04);

// ============================================================================
// CTaskComplexSequence (VTable: 0x00D86E04, Size: 0x6C)
// ============================================================================
class CTaskComplexSequence : public CTaskComplex {
public:
    CTaskList m_taskList;          // +0x14 .. +0x57
    int32_t   m_nCurrentTaskIndex; // +0x58
    int32_t   m_nRepeatMode;       // +0x5C
    int32_t   m_nRepeatCounter;    // +0x60
    bool      m_bFlushOnFinish;    // +0x64
    uint8_t   m_pad65[3];          // +0x65
    int32_t   m_nRefCount;         // +0x68

    eTaskType             GetTaskType_Impl() const;          // 0x00A1E6C0
    CTask*                Clone_Impl() const;                // 0x00A21D60
    CTask*                CreateNextSubTask_Impl(CPed* pPed);// 0x00A20ED0
    CTask*                CreateFirstSubTask_Impl(CPed* pPed);// 0x00A20EF0
    CTaskComplexSequence* ScalarDtor_Impl(uint8_t flags);    // 0x00A26090
};
VALIDATE_SIZE(CTaskComplexSequence, 0x6C);
VALIDATE_OFFSET(CTaskComplexSequence, m_taskList,          0x14);
VALIDATE_OFFSET(CTaskComplexSequence, m_nCurrentTaskIndex, 0x58);
VALIDATE_OFFSET(CTaskComplexSequence, m_nRefCount,         0x68);

// ============================================================================
// CTaskComplexUseSequence (VTable: 0x00D86B94, Size: 0x28)
// ============================================================================
class CTaskComplexUseSequence : public CTaskComplex {
public:
    int32_t m_nSequenceId;       // +0x14
    int32_t m_nCurrentTaskIndex; // +0x18
    int32_t m_nSubSequenceIndex; // +0x1C
    int32_t m_nRepeatCounter;    // +0x20
    bool    m_bActive;           // +0x24
    uint8_t m_pad25[3];          // +0x25

    eTaskType                GetTaskType_Impl() const;          // 0x004D2EA0
    CTask*                   Clone_Impl() const;                // 0x00A21E30
    CTask*                   CreateNextSubTask_Impl(CPed* pPed);// 0x00A1F060
    CTask*                   CreateFirstSubTask_Impl(CPed* pPed);// 0x00A1F090
    CTaskComplexUseSequence* ScalarDtor_Impl(uint8_t flags);    // 0x00A264E0
};
VALIDATE_SIZE(CTaskComplexUseSequence, 0x28);
VALIDATE_OFFSET(CTaskComplexUseSequence, m_nSequenceId,       0x14);
VALIDATE_OFFSET(CTaskComplexUseSequence, m_nCurrentTaskIndex, 0x18);

// ============================================================================
// CTaskComplexControlMovement (VTable: 0x00D8664C, Size: 0x2C)
// ============================================================================
class CTaskComplexControlMovement : public CTaskComplex {
public:
    CTask*   m_pMoveTask;        // +0x14
    CTask*   m_pMainSubTask;     // +0x18
    int32_t  m_nTerminateMode;   // +0x1C
    float    m_fMaxDuration;     // +0x20
    float    m_fWalkRoundTimer;  // +0x24
    uint32_t m_nControlFlags;    // +0x28

    eTaskType                    GetTaskType_Impl() const;       // 0x00A1D870
    CTask*                       Clone_Impl() const;             // 0x00A21980
    CTaskComplexControlMovement* ScalarDtor_Impl(uint8_t flags); // 0x00A25080
};
VALIDATE_SIZE(CTaskComplexControlMovement, 0x2C);
VALIDATE_OFFSET(CTaskComplexControlMovement, m_pMoveTask,     0x14);
VALIDATE_OFFSET(CTaskComplexControlMovement, m_pMainSubTask,  0x18);
VALIDATE_OFFSET(CTaskComplexControlMovement, m_nControlFlags, 0x28);

// ============================================================================
// CTaskComplexSearchWander (VTable: 0x00E9F594, Size: 0x1C)
// ============================================================================
class CTaskComplexSearchWander : public CTaskComplex {
public:
    float m_fHeading;     // +0x14
    float m_fElapsedTime; // +0x18

    eTaskType                 GetTaskType_Impl() const;       // 0x00454630
    CTask*                    Clone_Impl() const;             // 0x004545C0
    CTask*                    ControlSubTask_Impl(CPed* pPed);// 0x00454610
    CTaskComplexSearchWander* ScalarDtor_Impl(uint8_t flags); // 0x00454650
};
VALIDATE_SIZE(CTaskComplexSearchWander, 0x1C);
VALIDATE_OFFSET(CTaskComplexSearchWander, m_fHeading,     0x14);
VALIDATE_OFFSET(CTaskComplexSearchWander, m_fElapsedTime, 0x18);

// ============================================================================
// CTaskComplexCop / CTaskComplexCopHelicopter
// ============================================================================
class CTaskComplexCop : public CTaskComplex {
public:
    bool    m_bFlag14;       // +0x14
    bool    m_bStoppingCar;  // +0x15
    uint8_t m_pad16[2];      // +0x16

    eTaskType        GetTaskType_Impl() const;       // 0x00454500
    CTask*           Clone_Impl() const;             // 0x004544D0
    double           GetScore_Impl(CPed* pPed);      // 0x00456100
    CTaskComplexCop* ScalarDtor_Impl(uint8_t flags); // 0x00455420
};
VALIDATE_SIZE(CTaskComplexCop, 0x18);

class CTaskComplexCopHelicopter : public CTaskComplex {
public:
    float   m_fHoverTimer;     // +0x14
    int32_t m_nCooldownFrames; // +0x18

    eTaskType                  GetTaskType_Impl() const;       // 0x0044C620
    CTask*                     Clone_Impl() const;             // 0x0044C5E0
    CTaskComplexCopHelicopter* ScalarDtor_Impl(uint8_t flags); // 0x0044C630
};
VALIDATE_SIZE(CTaskComplexCopHelicopter, 0x1C);

// ============================================================================
// CTaskComplexFallAndGetUp / CTaskComplexGetUpAndStandStill
// ============================================================================
class CTaskComplexFallAndGetUp : public CTaskComplex {
public:
    int32_t m_nFallType;      // +0x14
    int32_t m_nAnimGroupId;   // +0x18
    int32_t m_nAnimId;        // +0x1C
    int32_t m_nOnGroundMs;    // +0x20

    eTaskType                 GetTaskType_Impl() const;          // 0x004EE7C0
    CTask*                    Clone_Impl() const;                // 0x00C73D20
    CTask*                    CreateFirstSubTask_Impl(CPed* pPed);// 0x00C740B0
    CTask*                    CreateNextSubTask_Impl(CPed* pPed); // 0x00C743C0
    CTaskComplexFallAndGetUp* ScalarDtor_Impl(uint8_t flags);     // 0x00C74390
};
VALIDATE_SIZE(CTaskComplexFallAndGetUp, 0x24);

class CTaskComplexGetUpAndStandStill : public CTaskComplex {
public:
    eTaskType                       GetTaskType_Impl() const;          // 0x00C73AD0
    CTask*                          Clone_Impl() const;                // 0x00C73D50
    CTask*                          CreateNextSubTask_Impl(CPed* pPed);// 0x00C74440
    CTaskComplexGetUpAndStandStill* ScalarDtor_Impl(uint8_t flags);    // 0x00C74410
};
VALIDATE_SIZE(CTaskComplexGetUpAndStandStill, 0x14);

// ============================================================================
// CTaskComplexWaitForCondition / MyCarToStop / DoorToBeOpen / Time / SteppingOut
// ============================================================================
class CTaskComplexWaitForMyCarToStop : public CTaskComplex {
public:
    eTaskType GetTaskType_Impl() const; // 0x00438CF0
    CTask*    Clone_Impl() const;       // 0x00438CC0
};
VALIDATE_SIZE(CTaskComplexWaitForMyCarToStop, 0x14);

class CTaskComplexWaitForDoorToBeOpen : public CTaskComplex {
public:
    int32_t m_nDoorIndex; // +0x14

    eTaskType GetTaskType_Impl() const; // 0x004D4CF0
    CTask*    Clone_Impl() const;       // 0x008F7FF0
};
VALIDATE_SIZE(CTaskComplexWaitForDoorToBeOpen, 0x18);

class CTaskComplexDriveWanderForTime : public CTaskComplex {
public:
    float m_fDuration; // +0x14

    eTaskType GetTaskType_Impl() const; // 0x008F44D0
    CTask*    Clone_Impl() const;       // 0x008F8030
};
VALIDATE_SIZE(CTaskComplexDriveWanderForTime, 0x18);

class CTaskComplexWaitForTime : public CTaskComplex {
public:
    float m_fDuration; // +0x14

    CTask* Clone_Impl() const; // 0x008F8080
};
VALIDATE_SIZE(CTaskComplexWaitForTime, 0x18);

class CTaskComplexWaitTillItsOkToStop : public CTaskComplex {
public:
    CTask* Clone_Impl() const; // 0x008F80D0
};
VALIDATE_SIZE(CTaskComplexWaitTillItsOkToStop, 0x14);

class CTaskComplexWaitForSteppingOut : public CTaskComplex {
public:
    int32_t m_nTimeoutMs; // +0x14

    eTaskType GetTaskType_Impl() const; // 0x004D5090
    CTask*    Clone_Impl() const;       // 0x00A2D9F0
};
VALIDATE_SIZE(CTaskComplexWaitForSteppingOut, 0x18);

// ============================================================================
// CTaskComplexUseMobilePhoneAndMovement (VTable: 0x00DAD804, Size: 0x18)
// ============================================================================
class CTaskComplexUseMobilePhoneAndMovement : public CTaskComplex {
public:
    int32_t m_nDurationMs; // +0x14

    eTaskType                              GetTaskType_Impl() const;       // 0x00B83E60
    CTask*                                 Clone_Impl() const;             // 0x00B866B0
    CTaskComplexUseMobilePhoneAndMovement* ScalarDtor_Impl(uint8_t flags); // 0x00B8EAB0
};
VALIDATE_SIZE(CTaskComplexUseMobilePhoneAndMovement, 0x18);

// ============================================================================
// CTaskComplexPlayer* Leaf Accessors
// ============================================================================
class CTaskComplexPlayerSettingsTask : public CTaskComplex {
public:
    bool    m_bFinished;    // +0x14
    uint8_t m_pad15[3];     // +0x15
    int32_t m_nAnimGroupId; // +0x18
    int32_t m_nAnimId;      // +0x1C
    int32_t m_nWeaponType;  // +0x20

    eTaskType                       GetTaskType_Impl() const;       // 0x00447C90
    CTask*                          Clone_Impl() const;             // 0x00447C50
    CTaskComplexPlayerSettingsTask* ScalarDtor_Impl(uint8_t flags); // 0x00447CA0
};
VALIDATE_SIZE(CTaskComplexPlayerSettingsTask, 0x24);
VALIDATE_OFFSET(CTaskComplexPlayerSettingsTask, m_nWeaponType, 0x20);

class CTaskComplexStuckInAir : public CTaskComplex {
public:
    eTaskType               GetTaskType_Impl() const;       // 0x00CBC250
    CTask*                  Clone_Impl() const;             // 0x00CBD030
    CTaskComplexStuckInAir* ScalarDtor_Impl(uint8_t flags); // 0x00CBD650
};
VALIDATE_SIZE(CTaskComplexStuckInAir, 0x14);

class CTaskComplexNM : public CTaskComplex {
public:
    int32_t m_nMinTimeMs;      // +0x14
    int32_t m_nMaxTimeMs;      // +0x18
    int32_t m_nUnk1C;          // +0x1C
    float   m_fBlendOutRate;   // +0x20
    bool    m_bFinished;       // +0x24
    bool    m_bFlag25;         // +0x25
    uint8_t m_pad26[2];        // +0x26
    CTask*  m_pPendingNMTask;  // +0x28

    eTaskType       GetTaskType_Impl() const;       // 0x00C5DC20
    CTask*          Clone_Impl() const;             // 0x00C65780
    CTaskComplexNM* ScalarDtor_Impl(uint8_t flags); // 0x00C680A0
};
VALIDATE_SIZE(CTaskComplexNM, 0x2C);
VALIDATE_OFFSET(CTaskComplexNM, m_pPendingNMTask, 0x28);

void InstallTasksComplexHooks();

