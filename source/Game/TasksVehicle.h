#pragma once

#include "Game/Task.h"
#include "Game/TaskTypes.h"

#include <cstdint>

// ============================================================================
// CTaskComplexVehicleSubtask Hierarchy (VTable: 0x00D88044, Size: 0x34)
// ============================================================================
class CTaskComplexVehicleSubtask : public CTaskComplex {
public:
    uint32_t  m_nVehicleFlags;   // +0x14
    CVehicle* m_pVehicle;        // +0x18
    bool      m_bTransitionFlag; // +0x1C
    uint8_t   m_pad1D[3];        // +0x1D
    int32_t   m_nDoorIndex;      // +0x20
    int32_t   m_nTargetSeat;     // +0x24
    int32_t   m_nNextState;      // +0x28
    int32_t   m_nMoveBlendState; // +0x2C
    bool      m_bIsJacking;      // +0x30
    bool      m_bFlag31;         // +0x31
    bool      m_bFlag32;         // +0x32
    bool      m_bFlag33;         // +0x33
};
VALIDATE_SIZE(CTaskComplexVehicleSubtask, 0x34);
VALIDATE_OFFSET(CTaskComplexVehicleSubtask, m_pVehicle,        0x18);
VALIDATE_OFFSET(CTaskComplexVehicleSubtask, m_nDoorIndex,      0x20);
VALIDATE_OFFSET(CTaskComplexVehicleSubtask, m_nTargetSeat,     0x24);
VALIDATE_OFFSET(CTaskComplexVehicleSubtask, m_nMoveBlendState, 0x2C);

class CTaskComplexNewGetInVehicle : public CTaskComplexVehicleSubtask {
public:
    int32_t m_nState;           // +0x34
    int32_t m_nTargetState;     // +0x38
    float   m_fTimer;           // +0x3C
    float   m_fElapsed;         // +0x40
    bool    m_bFlag44;          // +0x44
    uint8_t m_pad45[3];         // +0x45
    float   m_fJackTimer;       // +0x48
    float   m_fDoorCheckTimer;  // +0x4C
    int32_t m_nUnk50;           // +0x50
    int32_t m_nUnk54;           // +0x54
    float   m_fNetTimer;        // +0x58

    eTaskType                    GetTaskType_Impl() const;                                              // 0x004F0280
    CTask*                       Clone_Impl() const;                                                    // 0x00A2DB90
    bool                         MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);// 0x00A2CC00
    CTaskComplexNewGetInVehicle* ScalarDtor_Impl(uint8_t flags);                                        // 0x00A33240
};
VALIDATE_SIZE(CTaskComplexNewGetInVehicle, 0x5C);
VALIDATE_OFFSET(CTaskComplexNewGetInVehicle, m_nState,       0x34);
VALIDATE_OFFSET(CTaskComplexNewGetInVehicle, m_nTargetState, 0x38);
VALIDATE_OFFSET(CTaskComplexNewGetInVehicle, m_fNetTimer,    0x58);

class CTaskComplexOpenVehicleDoor : public CTaskComplexVehicleSubtask {
public:
    int32_t m_nState;   // +0x34
    bool    m_bUnk38;   // +0x38
    uint8_t m_pad39[3]; // +0x39

    eTaskType                    GetTaskType_Impl() const;       // 0x00A2C4A0
    CTask*                       Clone_Impl() const;             // 0x00A30680
    CTaskComplexOpenVehicleDoor* ScalarDtor_Impl(uint8_t flags); // 0x00A33270
};
VALIDATE_SIZE(CTaskComplexOpenVehicleDoor, 0x3C);

class CTaskComplexCloseVehicleDoor : public CTaskComplexVehicleSubtask {
public:
    int32_t   m_nCloseMode;  // +0x34
    int32_t   m_nState;      // +0x38
    CVehicle* m_pRefVehicle; // +0x3C

    eTaskType                     GetTaskType_Impl() const;       // 0x00A2C5A0
    CTask*                        Clone_Impl() const;             // 0x00A30B90
    CTaskComplexCloseVehicleDoor* ScalarDtor_Impl(uint8_t flags); // 0x00A332A0
};
VALIDATE_SIZE(CTaskComplexCloseVehicleDoor, 0x40);
VALIDATE_OFFSET(CTaskComplexCloseVehicleDoor, m_pRefVehicle, 0x3C);

class CTaskComplexClearVehicleSeat : public CTaskComplexVehicleSubtask {
public:
    int32_t m_nState;     // +0x34
    int32_t m_nClearMode; // +0x38

    eTaskType                     GetTaskType_Impl() const;       // 0x00A2C640
    CTask*                        Clone_Impl() const;             // 0x00A30D60
    CTaskComplexClearVehicleSeat* ScalarDtor_Impl(uint8_t flags); // 0x00A332D0
};
VALIDATE_SIZE(CTaskComplexClearVehicleSeat, 0x3C);

class CTaskComplexClimbIntoVehicle : public CTaskComplexVehicleSubtask {
public:
    int32_t m_nState;           // +0x34
    bool    m_bUnk38;           // +0x38
    bool    m_bReserveSecondary;// +0x39
    bool    m_bAccelerateHeld;  // +0x3A
    bool    m_bBrakeHeld;       // +0x3B

    eTaskType                     GetTaskType_Impl() const;       // 0x00A2C700
    CTask*                        Clone_Impl() const;             // 0x00A313C0
    CTaskComplexClimbIntoVehicle* ScalarDtor_Impl(uint8_t flags); // 0x00A33300
};
VALIDATE_SIZE(CTaskComplexClimbIntoVehicle, 0x3C);

class CTaskComplexNewExitVehicle : public CTaskComplexVehicleSubtask {
public:
    int32_t  m_nState;            // +0x34
    int32_t  m_nLinkFlag0;        // +0x38
    int32_t  m_nLinkFlag1;        // +0x3C
    int32_t  m_nLinkFlagSlot;     // +0x40
    float    m_fDelaySeconds;     // +0x44
    CEntity* m_pThreatEntity;     // +0x48
    uint8_t  m_pad4C[4];          // +0x4C
    TaskVec4 m_vecExitOffset;     // +0x50
    uint8_t  m_carMission[0x30];  // +0x60

    eTaskType                   GetTaskType_Impl() const;                                              // 0x00A2C9D0
    CTask*                      Clone_Impl() const;                                                    // 0x00A31A30
    bool                        MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent);// 0x00A2D960
    CTaskComplexNewExitVehicle* ScalarDtor_Impl(uint8_t flags);                                        // 0x00A33330
};
VALIDATE_SIZE(CTaskComplexNewExitVehicle, 0x90);
VALIDATE_OFFSET(CTaskComplexNewExitVehicle, m_fDelaySeconds, 0x44);
VALIDATE_OFFSET(CTaskComplexNewExitVehicle, m_pThreatEntity, 0x48);

// ============================================================================
// CTaskComplexLeaveAnyCar (VTable: 0x00D59DD4, Size: 0x1C)
// ============================================================================
class CTaskComplexLeaveAnyCar : public CTaskComplex {
public:
    int32_t m_nDelayMs;      // +0x14
    bool    m_bCloseDoor;    // +0x18
    bool    m_bFlag19;       // +0x19
    bool    m_bJumpOut;      // +0x1A
    uint8_t m_pad1B;         // +0x1B

    CTaskComplexLeaveAnyCar* Ctor_Impl(int32_t delayMs, bool closeDoor, bool flag19, bool jumpOut); // 0x00454360
    eTaskType                GetTaskType_Impl() const;          // 0x00454400
    CTask*                   Clone_Impl() const;                // 0x00454390
    CTask*                   CreateFirstSubTask_Impl(CPed* pPed);// 0x009BAC60
    CTaskComplexLeaveAnyCar* ScalarDtor_Impl(uint8_t flags);    // 0x00454410
};
VALIDATE_SIZE(CTaskComplexLeaveAnyCar, 0x1C);
VALIDATE_OFFSET(CTaskComplexLeaveAnyCar, m_nDelayMs,   0x14);
VALIDATE_OFFSET(CTaskComplexLeaveAnyCar, m_bCloseDoor, 0x18);
VALIDATE_OFFSET(CTaskComplexLeaveAnyCar, m_bJumpOut,   0x1A);

// ============================================================================
// CTaskComplexCarDriveTimed (VTable: 0x00D812C4, Size: 0x28)
// ============================================================================
class CTaskComplexCarDriveTimed : public CTaskComplex {
public:
    int32_t    m_nDurationMs; // +0x14
    CTaskTimer m_timer;       // +0x18
    CVehicle*  m_pVehicle;    // +0x24

    CTaskComplexCarDriveTimed* Ctor_Impl(CVehicle* pVehicle, int32_t durationMs); // 0x009B78A0
    eTaskType                  GetTaskType_Impl() const;          // 0x009B78E0
    CTask*                     Clone_Impl() const;                // 0x009BA8A0
    CTask*                     CreateFirstSubTask_Impl(CPed* pPed);// 0x009BA8D0
    CTask*                     ControlSubTask_Impl(CPed* pPed);   // 0x009B8880
    CTaskComplexCarDriveTimed* ScalarDtor_Impl(uint8_t flags);    // 0x009BD440
};
VALIDATE_SIZE(CTaskComplexCarDriveTimed, 0x28);
VALIDATE_OFFSET(CTaskComplexCarDriveTimed, m_timer,    0x18);
VALIDATE_OFFSET(CTaskComplexCarDriveTimed, m_pVehicle, 0x24);

// ============================================================================
// sCarDriveMission (Size: 0x2C) & CTaskComplexCarDrive Hierarchy (Size: 0x4C)
// ============================================================================
struct sCarDriveMission {
    CEntity* m_pTargetEntity; // +0x00
    uint8_t  m_pad04[0x23];   // +0x04
    uint8_t  m_nUnk27;        // +0x27
    uint8_t  m_nUnk28;        // +0x28
    uint8_t  m_pad29[3];      // +0x29
};
VALIDATE_SIZE(sCarDriveMission, 0x2C);
VALIDATE_OFFSET(sCarDriveMission, m_pTargetEntity, 0x00);
VALIDATE_OFFSET(sCarDriveMission, m_nUnk27,        0x27);
VALIDATE_OFFSET(sCarDriveMission, m_nUnk28,        0x28);

class CTaskComplexCarDrive : public CTaskComplex {
public:
    sCarDriveMission m_driveMission;      // +0x14 .. +0x3F
    CVehicle*        m_pVehicle;          // +0x40
    int32_t          m_nModelIndex;       // +0x44
    bool             m_bCanEnterAnyCar;   // +0x48
    bool             m_bDrivingStyleFlag; // +0x49
    uint8_t          m_pad4A[2];          // +0x4A

    eTaskType             GetTaskType_Impl() const;       // 0x009B7990
    CTask*                Clone_Impl() const;             // 0x009BA900
    CTaskComplexCarDrive* ScalarDtor_Impl(uint8_t flags); // 0x009BD470
};
VALIDATE_SIZE(CTaskComplexCarDrive, 0x4C);
VALIDATE_OFFSET(CTaskComplexCarDrive, m_driveMission,    0x14);
VALIDATE_OFFSET(CTaskComplexCarDrive, m_pVehicle,        0x40);
VALIDATE_OFFSET(CTaskComplexCarDrive, m_bCanEnterAnyCar, 0x48);

class CTaskComplexCarDriveWander : public CTaskComplexCarDrive {
public:
    eTaskType                   GetTaskType_Impl() const;       // 0x009B7B10
    CTask*                      Clone_Impl() const;             // 0x009BA950
    CTaskComplexCarDriveWander* ScalarDtor_Impl(uint8_t flags); // 0x009BD910
};
VALIDATE_SIZE(CTaskComplexCarDriveWander, 0x4C);

class CTaskComplexCarDriveMission : public CTaskComplexCarDrive {
public:
    eTaskType                    GetTaskType_Impl() const;       // 0x009B7C40
    CTaskComplexCarDriveMission* ScalarDtor_Impl(uint8_t flags); // 0x009BD9A0
};
VALIDATE_SIZE(CTaskComplexCarDriveMission, 0x4C);

class CTaskComplexCarDriveMissionFleeScene : public CTaskComplexCarDriveMission {
public:
    CTaskComplexCarDriveMissionFleeScene* Ctor_Impl(CVehicle* pVehicle, CEntity* pTargetEntity); // 0x0045A760
    eTaskType                             GetTaskType_Impl() const;       // 0x0045A7F0
    CTask*                                Clone_Impl() const;             // 0x0045A7B0
    CTaskComplexCarDriveMissionFleeScene* ScalarDtor_Impl(uint8_t flags); // 0x0045A800
};
VALIDATE_SIZE(CTaskComplexCarDriveMissionFleeScene, 0x4C);

class CTaskComplexCarDriveMissionKillPed : public CTaskComplexCarDriveMission {
public:
    CTaskComplexCarDriveMissionKillPed* Ctor_Impl(CVehicle* pVehicle, CEntity* pTargetEntity); // 0x0045A840
    eTaskType                           GetTaskType_Impl() const;       // 0x0045A8D0
    CTask*                              Clone_Impl() const;             // 0x0045A890
    CTaskComplexCarDriveMissionKillPed* ScalarDtor_Impl(uint8_t flags); // 0x0045A8E0
};
VALIDATE_SIZE(CTaskComplexCarDriveMissionKillPed, 0x4C);

// ============================================================================
// CTaskSimpleCarSetPedInVehicle / Out
// ============================================================================
class CTaskSimpleCarSetPedInVehicle : public CTaskSimple {
public:
    CVehicle* m_pVehicle;      // +0x14
    int32_t   m_nTargetDoor;   // +0x18
    bool      m_bWarp;         // +0x1C
    bool      m_bDriverFlag;   // +0x1D
    uint8_t   m_pad1E[2];      // +0x1E

    eTaskType                      GetTaskType_Impl() const;       // 0x00A9CBA0
    CTask*                         Clone_Impl() const;             // 0x00A9FA60
    CTaskSimpleCarSetPedInVehicle* ScalarDtor_Impl(uint8_t flags); // 0x00AA2D30
};
VALIDATE_SIZE(CTaskSimpleCarSetPedInVehicle, 0x20);
VALIDATE_OFFSET(CTaskSimpleCarSetPedInVehicle, m_pVehicle,    0x14);
VALIDATE_OFFSET(CTaskSimpleCarSetPedInVehicle, m_nTargetDoor, 0x18);

class CTaskSimpleCarSetPedOut : public CTaskSimple {
public:
    CVehicle* m_pVehicle;      // +0x14
    int32_t   m_nDoorIndex;    // +0x18
    bool      m_bWarp;         // +0x1C
    bool      m_bSwitchOffAnim;// +0x1D
    bool      m_bKeepVelocity; // +0x1E
    bool      m_bFallOut;      // +0x1F
    bool      m_bSkipCleanup;  // +0x20
    bool      m_bResetDefault; // +0x21
    uint8_t   m_pad22[2];      // +0x22

    eTaskType                GetTaskType_Impl() const;       // 0x00A9D000
    CTask*                   Clone_Impl() const;             // 0x00A9FB10
    CTaskSimpleCarSetPedOut* ScalarDtor_Impl(uint8_t flags); // 0x00AA2DC0
};
VALIDATE_SIZE(CTaskSimpleCarSetPedOut, 0x24);
VALIDATE_OFFSET(CTaskSimpleCarSetPedOut, m_pVehicle,      0x14);
VALIDATE_OFFSET(CTaskSimpleCarSetPedOut, m_bResetDefault, 0x21);

void InstallTasksVehicleHooks();
