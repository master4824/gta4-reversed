#pragma once

#include <cstdint>
#include "Game/Task.h"
#include "Game/TaskTypes.h"

class CPed;
class CVehicle;
class CEvent;

struct CTaskTimerLayout
{
    uint32_t m_nStartTime;
    int32_t  m_nDuration;
    uint8_t  m_bActive;
    uint8_t  m_bNeedsReset;
    uint8_t  m_pad[2];
};

struct CAnimRequestHelperLayout
{
    uint8_t  m_data[8];
    int16_t  m_nAnimGroupIndex;
    uint8_t  m_nFlags;
    uint8_t  m_pad;
};

struct CTaskVec3
{
    float x;
    float y;
    float z;
};

using CTaskVec4 = TaskVec4;

class CTaskComplexCarDriveBasic : public CTaskComplex
{
public:
    CVehicle*        m_pVehicle;           // 0x14
    uint32_t         m_nUnk18;             // 0x18
    CTaskTimerLayout m_timer;              // 0x1C
    uint8_t          m_nDriveFlags;        // 0x28
    uint8_t          m_pad29[3];           // 0x29
    float            m_fDoorCloseTimer;    // 0x2C
    CTaskVec4        m_vecPrevVelocity;    // 0x30
    int32_t          m_nDriveState;        // 0x40
    void*            m_pBlendAnim;         // 0x44
    int32_t          m_nAccelPressCount;   // 0x48
    float            m_fAirborneTime;      // 0x4C
    float            m_fImpactSpeed;       // 0x50
    uint8_t          m_pad54[0x0C];        // 0x54
    uint8_t          m_driveScratch[0x10]; // 0x60

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    CTask* __thiscall CreateNextSubTask_Impl(CPed* pPed);
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
    bool __thiscall ValidateVehicleState_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexCarDriveBasic, m_pVehicle, 0x14);
VALIDATE_OFFSET(CTaskComplexCarDriveBasic, m_timer, 0x1C);
VALIDATE_OFFSET(CTaskComplexCarDriveBasic, m_nDriveFlags, 0x28);
VALIDATE_OFFSET(CTaskComplexCarDriveBasic, m_nDriveState, 0x40);
VALIDATE_OFFSET(CTaskComplexCarDriveBasic, m_pBlendAnim, 0x44);
VALIDATE_OFFSET(CTaskComplexCarDriveBasic, m_fImpactSpeed, 0x50);
VALIDATE_SIZE(CTaskComplexCarDriveBasic, 0x70);

class CTaskComplexCarSetTempAction : public CTaskComplex
{
public:
    uint8_t   m_pad14[0x2C];   // 0x14
    CVehicle* m_pVehicle;      // 0x40
    int32_t   m_nTempAction;   // 0x44
    int32_t   m_nDurationMs;   // 0x48

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
    CTask* __thiscall ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexCarSetTempAction, m_pVehicle, 0x40);
VALIDATE_OFFSET(CTaskComplexCarSetTempAction, m_nTempAction, 0x44);
VALIDATE_OFFSET(CTaskComplexCarSetTempAction, m_nDurationMs, 0x48);
VALIDATE_SIZE(CTaskComplexCarSetTempAction, 0x4C);

class CTaskComplexDriveFireTruck : public CTaskComplex
{
public:
    CVehicle* m_pVehicle;         // 0x14
    uint8_t   m_bUseWaterCannon;  // 0x18
    uint8_t   m_pad19[3];         // 0x19
    void*     m_pPartnerPed;      // 0x1C
    void*     m_pTargetFire;      // 0x20

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    eTaskType __thiscall GetTaskType_Impl();
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
    CTask* __thiscall ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexDriveFireTruck, m_pVehicle, 0x14);
VALIDATE_OFFSET(CTaskComplexDriveFireTruck, m_bUseWaterCannon, 0x18);
VALIDATE_OFFSET(CTaskComplexDriveFireTruck, m_pPartnerPed, 0x1C);
VALIDATE_OFFSET(CTaskComplexDriveFireTruck, m_pTargetFire, 0x20);
VALIDATE_SIZE(CTaskComplexDriveFireTruck, 0x24);

class CTaskComplexDrivePointRoute : public CTaskComplex
{
public:
    uint8_t   m_pad14[0x27];      // 0x14
    uint8_t   m_nCruiseSpeed;     // 0x3B
    int8_t    m_nDrivingStyle;    // 0x3C
    uint8_t   m_pad3D[3];         // 0x3D
    CVehicle* m_pVehicle;         // 0x40
    void*     m_pPointRoute;      // 0x44
    int32_t   m_nDrivingMode;     // 0x48
    int32_t   m_nModelIndex;      // 0x4C
    float     m_fTargetRadius;    // 0x50
    int32_t   m_nCurrentPointIdx; // 0x54

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    CTask* __thiscall CreateNextSubTask_Impl(CPed* pPed);
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexDrivePointRoute, m_nCruiseSpeed, 0x3B);
VALIDATE_OFFSET(CTaskComplexDrivePointRoute, m_nDrivingStyle, 0x3C);
VALIDATE_OFFSET(CTaskComplexDrivePointRoute, m_pVehicle, 0x40);
VALIDATE_OFFSET(CTaskComplexDrivePointRoute, m_pPointRoute, 0x44);
VALIDATE_OFFSET(CTaskComplexDrivePointRoute, m_fTargetRadius, 0x50);
VALIDATE_OFFSET(CTaskComplexDrivePointRoute, m_nCurrentPointIdx, 0x54);
VALIDATE_SIZE(CTaskComplexDrivePointRoute, 0x58);

class CTaskComplexDriveToPoint : public CTaskComplex
{
public:
    uint32_t  m_nUnk14;             // 0x14
    CTaskVec3 m_vecTarget;          // 0x18
    uint8_t   m_pad24[0x14];        // 0x24
    uint16_t  m_nTargetZHint;       // 0x38
    uint8_t   m_nUnk3A;             // 0x3A
    uint8_t   m_nCruiseSpeed;       // 0x3B
    int8_t    m_nDrivingStyle;      // 0x3C
    uint8_t   m_pad3D[2];           // 0x3D
    uint8_t   m_nArrivalFlags;      // 0x3F
    CVehicle* m_pVehicle;           // 0x40
    int32_t   m_nCarModelIndex;     // 0x44
    uint8_t   m_bCanStealAnyCar;    // 0x48
    uint8_t   m_pad49[3];           // 0x49
    int32_t   m_nDrivingMode;       // 0x4C
    float     m_fTargetRadius;      // 0x50
    uint8_t   m_bArrived;           // 0x54
    uint8_t   m_pad55[3];           // 0x55

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    CTask* __thiscall CreateNextSubTask_Impl(CPed* pPed);
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
    CTask* __thiscall ControlSubTask_Impl(CPed* pPed);
    void __thiscall SetUpCarMission_Impl();
    CTask* __thiscall CreateWalkToPointSubTask_Impl(CPed* pPed);
    CTask* __thiscall CheckArrival_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_vecTarget, 0x18);
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_nTargetZHint, 0x38);
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_nCruiseSpeed, 0x3B);
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_nDrivingStyle, 0x3C);
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_nArrivalFlags, 0x3F);
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_pVehicle, 0x40);
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_fTargetRadius, 0x50);
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_bArrived, 0x54);
VALIDATE_SIZE(CTaskComplexDriveToPoint, 0x58);

class CTaskComplexEnterAnyCarAsDriver : public CTaskComplex
{
public:
    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
};
VALIDATE_SIZE(CTaskComplexEnterAnyCarAsDriver, 0x14);

class CTaskComplexGangDriveby : public CTaskComplex
{
public:
    void*     m_pTargetEntity;  // 0x14
    uint8_t   m_pad18[0x08];    // 0x18
    CTaskVec3 m_vecTargetPos;   // 0x20
    uint32_t  m_nPad2C;         // 0x2C
    uint8_t   m_bHasTargetPos;  // 0x30
    uint8_t   m_pad31[3];       // 0x31
    float     m_fAbortRange;    // 0x34
    int32_t   m_nFrequency;     // 0x38
    int32_t   m_nDrivebyStyle;  // 0x3C
    uint8_t   m_bFlag40;        // 0x40
    uint8_t   m_pad41[3];       // 0x41

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    CTask* __thiscall CreateNextSubTask_Impl(CPed* pPed);
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
    CTask* __thiscall ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexGangDriveby, m_pTargetEntity, 0x14);
VALIDATE_OFFSET(CTaskComplexGangDriveby, m_vecTargetPos, 0x20);
VALIDATE_OFFSET(CTaskComplexGangDriveby, m_bHasTargetPos, 0x30);
VALIDATE_OFFSET(CTaskComplexGangDriveby, m_fAbortRange, 0x34);
VALIDATE_OFFSET(CTaskComplexGangDriveby, m_nFrequency, 0x38);
VALIDATE_OFFSET(CTaskComplexGangDriveby, m_bFlag40, 0x40);
VALIDATE_SIZE(CTaskComplexGangDriveby, 0x44);

class CTaskComplexGetInCarScenario : public CTaskComplex
{
public:
    int32_t   m_nScenarioType;  // 0x14
    uint8_t   m_pad18[0x0C];    // 0x18
    CVehicle* m_pVehicle;       // 0x24

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
    CTask* __thiscall ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexGetInCarScenario, m_nScenarioType, 0x14);
VALIDATE_OFFSET(CTaskComplexGetInCarScenario, m_pVehicle, 0x24);
VALIDATE_SIZE(CTaskComplexGetInCarScenario, 0x28);

class CTaskComplexGetOffBoat : public CTaskComplex
{
public:
    CVehicle*        m_pBoat;           // 0x14
    uint8_t          m_pad18[0x08];     // 0x18
    CTaskVec4        m_vecExitLocal;    // 0x20
    float            m_fExitHeading;    // 0x30
    int32_t          m_nRetriesLeft;    // 0x34
    CTaskTimerLayout m_timer;           // 0x38

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    CTask* __thiscall CreateNextSubTask_Impl(CPed* pPed);
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
    CTask* __thiscall ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexGetOffBoat, m_pBoat, 0x14);
VALIDATE_OFFSET(CTaskComplexGetOffBoat, m_vecExitLocal, 0x20);
VALIDATE_OFFSET(CTaskComplexGetOffBoat, m_fExitHeading, 0x30);
VALIDATE_OFFSET(CTaskComplexGetOffBoat, m_nRetriesLeft, 0x34);
VALIDATE_OFFSET(CTaskComplexGetOffBoat, m_timer, 0x38);
VALIDATE_SIZE(CTaskComplexGetOffBoat, 0x44);

class CTaskComplexGoToCarDoorAndStandStill : public CTaskComplex
{
public:
    CVehicle*        m_pVehicle;            // 0x14
    int32_t          m_nMoveBlendRatio;     // 0x18
    uint8_t          m_bFlag1C;             // 0x1C
    uint8_t          m_pad1D[3];            // 0x1D
    float            m_fTargetRadius;       // 0x20
    float            m_fSlowDownDistance;   // 0x24
    float            m_fMaxSeekTime;        // 0x28
    int32_t          m_nMaxTimeMs;          // 0x2C
    int32_t          m_nSeatEntryIndex;     // 0x30
    CTaskTimerLayout m_overallTimer;        // 0x34
    CTaskTimerLayout m_recalcTimer;         // 0x40
    uint8_t          m_pad4C[0x0C];         // 0x4C
    float            m_fVehicleHeading;     // 0x58
    uint32_t         m_nPad5C;              // 0x5C
    CTaskVec4        m_vecDoorTarget;       // 0x60
    int32_t          m_nDoorEntrySide;      // 0x70
    uint8_t          m_bStandStillOnly;     // 0x74
    uint8_t          m_bReachedDoor;        // 0x75
    uint8_t          m_bAllowFallbackRoute; // 0x76
    uint8_t          m_bFallbackTried;      // 0x77
    uint8_t          m_bImmediateSuccess;   // 0x78
    uint8_t          m_pad79[3];            // 0x79

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    CTask* __thiscall CreateNextSubTask_Impl(CPed* pPed);
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
    CTask* __thiscall ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill, m_pVehicle, 0x14);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill, m_fTargetRadius, 0x20);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill, m_nSeatEntryIndex, 0x30);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill, m_overallTimer, 0x34);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill, m_recalcTimer, 0x40);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill, m_fVehicleHeading, 0x58);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill, m_vecDoorTarget, 0x60);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill, m_bStandStillOnly, 0x74);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill, m_bImmediateSuccess, 0x78);
VALIDATE_SIZE(CTaskComplexGoToCarDoorAndStandStill, 0x7C);

class CTaskComplexHelicopterStrafe : public CTaskComplex
{
public:
    void*     m_pTargetEntity;   // 0x14
    uint8_t   m_pad18[0x18];     // 0x18
    CTaskVec3 m_vecOffset;       // 0x30
    uint32_t  m_nPad3C;          // 0x3C
    float     m_fStrafeTimer;    // 0x40
    uint8_t   m_pad44[0x0C];     // 0x44
    CTaskVec3 m_vecRandomOffset; // 0x50

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    CTask* __thiscall CreateNextSubTask_Impl(CPed* pPed);
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
    CTask* __thiscall ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexHelicopterStrafe, m_pTargetEntity, 0x14);
VALIDATE_OFFSET(CTaskComplexHelicopterStrafe, m_vecOffset, 0x30);
VALIDATE_OFFSET(CTaskComplexHelicopterStrafe, m_fStrafeTimer, 0x40);
VALIDATE_OFFSET(CTaskComplexHelicopterStrafe, m_vecRandomOffset, 0x50);
VALIDATE_SIZE(CTaskComplexHelicopterStrafe, 0x5C);

class CTaskComplexLeaveCarAndWander : public CTaskComplex
{
public:
    CVehicle* m_pVehicle;        // 0x14
    int32_t   m_nDoorIdx;        // 0x18
    int32_t   m_nDelayMs;        // 0x1C
    uint8_t   m_bSensibleLeave;  // 0x20
    uint8_t   m_pad21[3];        // 0x21

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    CTask* __thiscall CreateNextSubTask_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexLeaveCarAndWander, m_pVehicle, 0x14);
VALIDATE_OFFSET(CTaskComplexLeaveCarAndWander, m_bSensibleLeave, 0x20);
VALIDATE_SIZE(CTaskComplexLeaveCarAndWander, 0x24);

class CTaskComplexMedicDriver : public CTaskComplex
{
public:
    CVehicle*        m_pVehicle;      // 0x14
    CPed*            m_pPartnerPed;   // 0x18
    CPed*            m_pInjuredPed;   // 0x1C
    CTaskVec3        m_vecTargetPos;  // 0x20
    uint8_t          m_pad2C[5];      // 0x2C
    uint8_t          m_bArrivedNear;  // 0x31
    uint8_t          m_bHasValidPos;  // 0x32
    uint8_t          m_pad33;         // 0x33
    CTaskTimerLayout m_waitTimer;     // 0x34

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    eTaskType __thiscall GetTaskType_Impl();
    CTask* __thiscall CreateNextSubTask_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexMedicDriver, m_pVehicle, 0x14);
VALIDATE_OFFSET(CTaskComplexMedicDriver, m_pPartnerPed, 0x18);
VALIDATE_OFFSET(CTaskComplexMedicDriver, m_pInjuredPed, 0x1C);
VALIDATE_OFFSET(CTaskComplexMedicDriver, m_vecTargetPos, 0x20);
VALIDATE_OFFSET(CTaskComplexMedicDriver, m_waitTimer, 0x34);
VALIDATE_SIZE(CTaskComplexMedicDriver, 0x40);

class CTaskComplexPickUpAndCarryObject : public CTaskComplex
{
public:
    void*     m_pObject;       // 0x14
    int32_t   m_nFlags;        // 0x18
    uint32_t  m_nPad1C;        // 0x1C
    CTaskVec4 m_vecAttachPos;  // 0x20
    CTaskVec3 m_vecCarryPos;   // 0x30
    uint8_t   m_bFlag3C;       // 0x3C
    uint8_t   m_pad3D[3];      // 0x3D

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    CTask* __thiscall CreateNextSubTask_Impl(CPed* pPed);
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexPickUpAndCarryObject, m_pObject, 0x14);
VALIDATE_OFFSET(CTaskComplexPickUpAndCarryObject, m_nFlags, 0x18);
VALIDATE_OFFSET(CTaskComplexPickUpAndCarryObject, m_vecAttachPos, 0x20);
VALIDATE_OFFSET(CTaskComplexPickUpAndCarryObject, m_bFlag3C, 0x3C);
VALIDATE_SIZE(CTaskComplexPickUpAndCarryObject, 0x40);

class CTaskComplexPlayerDrive : public CTaskComplex
{
public:
    CAnimRequestHelperLayout m_animHelperA;     // 0x14
    int32_t                  m_nAnimStateA;     // 0x20
    uint8_t                  m_bAnimActiveA;    // 0x24
    uint8_t                  m_pad25[3];        // 0x25
    CVehicle*                m_pVehicle;        // 0x28
    uint8_t                  m_bExitKeyHeld;    // 0x2C
    uint8_t                  m_pad2D[7];        // 0x2D
    CAnimRequestHelperLayout m_animHelperB;     // 0x34
    int32_t                  m_nAnimStateB;     // 0x40
    uint8_t                  m_bAnimActiveB;    // 0x44
    uint8_t                  m_pad45[3];        // 0x45

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    CTask* __thiscall CreateNextSubTask_Impl(CPed* pPed);
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
    CTask* __thiscall ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexPlayerDrive, m_animHelperA, 0x14);
VALIDATE_OFFSET(CTaskComplexPlayerDrive, m_nAnimStateA, 0x20);
VALIDATE_OFFSET(CTaskComplexPlayerDrive, m_pVehicle, 0x28);
VALIDATE_OFFSET(CTaskComplexPlayerDrive, m_bExitKeyHeld, 0x2C);
VALIDATE_OFFSET(CTaskComplexPlayerDrive, m_animHelperB, 0x34);
VALIDATE_OFFSET(CTaskComplexPlayerDrive, m_nAnimStateB, 0x40);
VALIDATE_OFFSET(CTaskComplexPlayerDrive, m_bAnimActiveB, 0x44);
VALIDATE_SIZE(CTaskComplexPlayerDrive, 0x48);

class CTaskComplexPlayerPlaceCarBomb : public CTaskComplex
{
public:
    CVehicle*                m_pVehicle;       // 0x14
    uint8_t                  m_bAborted;       // 0x18
    uint8_t                  m_bFinished;      // 0x19
    uint8_t                  m_pad1A[2];       // 0x1A
    CAnimRequestHelperLayout m_animHelper;     // 0x1C (flag byte at 0x26)
    uint8_t                  m_pad28[8];       // 0x28
    CTaskVec4                m_vecBombPos;     // 0x30
    int32_t                  m_nApproachTries; // 0x40

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    CTask* __thiscall CreateNextSubTask_Impl(CPed* pPed);
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
    CTask* __thiscall ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexPlayerPlaceCarBomb, m_pVehicle, 0x14);
VALIDATE_OFFSET(CTaskComplexPlayerPlaceCarBomb, m_bAborted, 0x18);
VALIDATE_OFFSET(CTaskComplexPlayerPlaceCarBomb, m_bFinished, 0x19);
VALIDATE_OFFSET(CTaskComplexPlayerPlaceCarBomb, m_animHelper, 0x1C);
VALIDATE_OFFSET(CTaskComplexPlayerPlaceCarBomb, m_vecBombPos, 0x30);
VALIDATE_OFFSET(CTaskComplexPlayerPlaceCarBomb, m_nApproachTries, 0x40);
VALIDATE_SIZE(CTaskComplexPlayerPlaceCarBomb, 0x44);

class CTaskComplexScreamInCarThenLeave : public CTaskComplex
{
public:
    CVehicle*        m_pVehicle;   // 0x14
    int32_t          m_nLeaveFlag; // 0x18
    CTaskTimerLayout m_screamTimer;// 0x1C

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    CTask* __thiscall CreateNextSubTask_Impl(CPed* pPed);
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
    CTask* __thiscall ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexScreamInCarThenLeave, m_pVehicle, 0x14);
VALIDATE_OFFSET(CTaskComplexScreamInCarThenLeave, m_nLeaveFlag, 0x18);
VALIDATE_OFFSET(CTaskComplexScreamInCarThenLeave, m_screamTimer, 0x1C);
VALIDATE_SIZE(CTaskComplexScreamInCarThenLeave, 0x28);

class CTaskComplexSearchForPedInCar : public CTaskComplex
{
public:
    uint8_t   m_pad14[0x0C];     // 0x14
    CTaskVec3 m_vecSearchOrigin; // 0x20
    uint32_t  m_nPad2C;          // 0x2C
    float     m_fSearchRadius;   // 0x30
    uint8_t   m_bSearchingArea;  // 0x34
    uint8_t   m_pad35[3];        // 0x35
    float     m_fStateTimer;     // 0x38

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    CTask* __thiscall CreateNextSubTask_Impl(CPed* pPed);
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
    CTask* __thiscall ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexSearchForPedInCar, m_vecSearchOrigin, 0x20);
VALIDATE_OFFSET(CTaskComplexSearchForPedInCar, m_fSearchRadius, 0x30);
VALIDATE_OFFSET(CTaskComplexSearchForPedInCar, m_bSearchingArea, 0x34);
VALIDATE_OFFSET(CTaskComplexSearchForPedInCar, m_fStateTimer, 0x38);
VALIDATE_SIZE(CTaskComplexSearchForPedInCar, 0x3C);

class CTaskComplexSeatedScenario : public CTaskComplex
{
public:
    int32_t  m_nScenarioIndex;   // 0x14
    void*    m_pSeatEntity;      // 0x18
    void*    m_pPropObject;      // 0x1C
    uint8_t  m_bHasSeatProp;     // 0x20
    uint8_t  m_pad21[3];         // 0x21
    uint8_t  m_bRequireProp;     // 0x24
    uint8_t  m_bSkipEnterAnim;   // 0x25
    uint8_t  m_bGotAbortEvent;   // 0x26
    uint8_t  m_bForceClipUpdate; // 0x27
    uint8_t  m_bWantsExit;       // 0x28
    uint8_t  m_pad29[3];         // 0x29
    float    m_fClipCheckTimer;  // 0x2C
    float    m_fStuckTimer;      // 0x30

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    float __thiscall GetMoveBlendRatio_Impl(CPed* pPed);
    void* __thiscall CreateTaskInfo_Impl(CPed* pPed);
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
    CTask* __thiscall ControlSubTask_Impl(CPed* pPed);
    void* __thiscall GetScenarioAnim_Impl();
    void* __thiscall GetScenarioProp_Impl();
    bool __thiscall IsPlayingScenarioAnim_Impl();
};
VALIDATE_OFFSET(CTaskComplexSeatedScenario, m_nScenarioIndex, 0x14);
VALIDATE_OFFSET(CTaskComplexSeatedScenario, m_pSeatEntity, 0x18);
VALIDATE_OFFSET(CTaskComplexSeatedScenario, m_pPropObject, 0x1C);
VALIDATE_OFFSET(CTaskComplexSeatedScenario, m_bHasSeatProp, 0x20);
VALIDATE_OFFSET(CTaskComplexSeatedScenario, m_bGotAbortEvent, 0x26);
VALIDATE_OFFSET(CTaskComplexSeatedScenario, m_fClipCheckTimer, 0x2C);
VALIDATE_OFFSET(CTaskComplexSeatedScenario, m_fStuckTimer, 0x30);
VALIDATE_SIZE(CTaskComplexSeatedScenario, 0x34);

class CTaskComplexShuffleBetweenSeats : public CTaskComplex
{
public:
    CVehicle* m_pVehicle; // 0x14

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexShuffleBetweenSeats, m_pVehicle, 0x14);
VALIDATE_SIZE(CTaskComplexShuffleBetweenSeats, 0x18);

class CTaskComplexStealCar : public CTaskComplex
{
public:
    CVehicle*        m_pVehicle; // 0x14
    CTaskTimerLayout m_timer;    // 0x18

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    CTask* __thiscall CreateNextSubTask_Impl(CPed* pPed);
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
    CTask* __thiscall ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexStealCar, m_pVehicle, 0x14);
VALIDATE_OFFSET(CTaskComplexStealCar, m_timer, 0x18);
VALIDATE_SIZE(CTaskComplexStealCar, 0x24);

class CTaskComplexUseAttractor : public CTaskComplex
{
public:
    void* m_pAttractor; // 0x14

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    CTask* __thiscall CreateNextSubTask_Impl(CPed* pPed);
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
    CTask* __thiscall ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexUseAttractor, m_pAttractor, 0x14);
VALIDATE_SIZE(CTaskComplexUseAttractor, 0x18);

class CTaskComplexWaitForSeatToBeFree : public CTaskComplex
{
public:
    int32_t   m_nSeatIndex; // 0x14
    CVehicle* m_pVehicle;   // 0x18

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
    CTask* __thiscall ControlSubTask_Impl(CPed* pPed);
    bool __thiscall IsSeatFree_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexWaitForSeatToBeFree, m_nSeatIndex, 0x14);
VALIDATE_OFFSET(CTaskComplexWaitForSeatToBeFree, m_pVehicle, 0x18);
VALIDATE_SIZE(CTaskComplexWaitForSeatToBeFree, 0x1C);

class CTaskComplexWalkRoundCarWhileWandering : public CTaskComplex
{
public:
    uint32_t  m_nWanderHeader; // 0x14
    float     m_fMoveSpeed;    // 0x18
    uint8_t   m_pad1C[0x14];   // 0x1C
    CTaskVec4 m_vecTargetPos;  // 0x30
    CVehicle* m_pVehicle;      // 0x40

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall IsWanderTask_Impl();
    void* __thiscall GetWanderData_Impl();
    CTask* __thiscall CreateNextSubTask_Impl(CPed* pPed);
    CTask* __thiscall CreateFirstSubTask_Impl(CPed* pPed);
    CTask* __thiscall ControlSubTask_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskComplexWalkRoundCarWhileWandering, m_nWanderHeader, 0x14);
VALIDATE_OFFSET(CTaskComplexWalkRoundCarWhileWandering, m_fMoveSpeed, 0x18);
VALIDATE_OFFSET(CTaskComplexWalkRoundCarWhileWandering, m_vecTargetPos, 0x30);
VALIDATE_OFFSET(CTaskComplexWalkRoundCarWhileWandering, m_pVehicle, 0x40);
VALIDATE_SIZE(CTaskComplexWalkRoundCarWhileWandering, 0x44);

class CTaskSimpleCarAlign : public CTaskSimple
{
public:
    uint8_t   m_bFinished;        // 0x14
    uint8_t   m_pad15[3];         // 0x15
    void*     m_pAnimBlend;       // 0x18
    CVehicle* m_pVehicle;         // 0x1C
    CTaskVec4 m_vecTargetOffset;  // 0x20
    uint32_t  m_nUnk30;           // 0x30
    int32_t   m_nDoorIdx;         // 0x34
    uint8_t   m_pad38[8];         // 0x38
    CTaskVec4 m_vecStartLocalPos; // 0x40
    float     m_fStartHeading;    // 0x50

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    bool __thiscall ProcessPed_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskSimpleCarAlign, m_bFinished, 0x14);
VALIDATE_OFFSET(CTaskSimpleCarAlign, m_pAnimBlend, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarAlign, m_pVehicle, 0x1C);
VALIDATE_OFFSET(CTaskSimpleCarAlign, m_nDoorIdx, 0x34);
VALIDATE_OFFSET(CTaskSimpleCarAlign, m_vecStartLocalPos, 0x40);
VALIDATE_OFFSET(CTaskSimpleCarAlign, m_fStartHeading, 0x50);
VALIDATE_SIZE(CTaskSimpleCarAlign, 0x54);

class CTaskSimpleCarCloseDoorFromInside : public CTaskSimple
{
public:
    uint8_t   m_bFinished;    // 0x14
    uint8_t   m_pad15[3];     // 0x15
    void*     m_pAnimBlend;   // 0x18
    uint8_t   m_pad1C[8];     // 0x1C
    CVehicle* m_pVehicle;     // 0x24
    int32_t   m_nDoorIdx;     // 0x28

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    bool __thiscall ProcessPed_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromInside, m_bFinished, 0x14);
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromInside, m_pAnimBlend, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromInside, m_pVehicle, 0x24);
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromInside, m_nDoorIdx, 0x28);
VALIDATE_SIZE(CTaskSimpleCarCloseDoorFromInside, 0x2C);

class CTaskSimpleCarCloseDoorFromOutside : public CTaskSimple
{
public:
    uint8_t   m_bFinished;       // 0x14
    uint8_t   m_pad15[3];        // 0x15
    void*     m_pAnimBlend;      // 0x18
    uint8_t   m_pad1C[8];        // 0x1C
    uint8_t   m_bCanInterrupt;   // 0x24
    uint8_t   m_pad25[3];        // 0x25
    CVehicle* m_pVehicle;        // 0x28
    int32_t   m_nDoorIdx;        // 0x2C
    uint8_t   m_bFlag30;         // 0x30
    uint8_t   m_pad31[3];        // 0x31

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    bool __thiscall ProcessPed_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromOutside, m_bFinished, 0x14);
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromOutside, m_pAnimBlend, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromOutside, m_bCanInterrupt, 0x24);
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromOutside, m_pVehicle, 0x28);
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromOutside, m_nDoorIdx, 0x2C);
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromOutside, m_bFlag30, 0x30);
VALIDATE_SIZE(CTaskSimpleCarCloseDoorFromOutside, 0x34);

class CTaskSimpleCarGetIn : public CTaskSimple
{
public:
    uint8_t   m_bFinished;        // 0x14
    uint8_t   m_pad15[3];         // 0x15
    void*     m_pAnimBlend;       // 0x18
    uint32_t  m_nPad1C;           // 0x1C
    CVehicle* m_pVehicle;         // 0x20
    int32_t   m_nDoorIdx;         // 0x24
    int32_t   m_nTargetSeat;      // 0x28
    uint8_t   m_bFlag2C;          // 0x2C
    uint8_t   m_bFlag2D;          // 0x2D
    uint8_t   m_bIgnoreOccupant;  // 0x2E
    uint8_t   m_pad2F;            // 0x2F

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    bool __thiscall ProcessPed_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskSimpleCarGetIn, m_bFinished, 0x14);
VALIDATE_OFFSET(CTaskSimpleCarGetIn, m_pAnimBlend, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarGetIn, m_pVehicle, 0x20);
VALIDATE_OFFSET(CTaskSimpleCarGetIn, m_nDoorIdx, 0x24);
VALIDATE_OFFSET(CTaskSimpleCarGetIn, m_nTargetSeat, 0x28);
VALIDATE_OFFSET(CTaskSimpleCarGetIn, m_bIgnoreOccupant, 0x2E);
VALIDATE_SIZE(CTaskSimpleCarGetIn, 0x30);

class CTaskSimpleCarGetOut : public CTaskSimple
{
public:
    uint8_t   m_bFinished;        // 0x14
    uint8_t   m_bDoorWasClosed;   // 0x15
    uint8_t   m_pad16[2];         // 0x16
    void*     m_pAnimBlend;       // 0x18
    uint8_t   m_nPad1C;           // 0x1C
    uint8_t   m_bFlag1D;          // 0x1D
    uint8_t   m_bKeepDoorOpen;    // 0x1E
    uint8_t   m_bForceBlendOut;   // 0x1F
    CVehicle* m_pVehicle;         // 0x20
    int32_t   m_nDoorIdx;         // 0x24

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    bool __thiscall ProcessPed_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskSimpleCarGetOut, m_bFinished, 0x14);
VALIDATE_OFFSET(CTaskSimpleCarGetOut, m_bDoorWasClosed, 0x15);
VALIDATE_OFFSET(CTaskSimpleCarGetOut, m_pAnimBlend, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarGetOut, m_bKeepDoorOpen, 0x1E);
VALIDATE_OFFSET(CTaskSimpleCarGetOut, m_pVehicle, 0x20);
VALIDATE_OFFSET(CTaskSimpleCarGetOut, m_nDoorIdx, 0x24);
VALIDATE_SIZE(CTaskSimpleCarGetOut, 0x28);

class CTaskSimpleCarJumpOut : public CTaskSimple
{
public:
    uint8_t   m_bFinished;        // 0x14
    uint8_t   m_pad15[3];         // 0x15
    void*     m_pAnimBlend;       // 0x18
    CVehicle* m_pVehicle;         // 0x1C
    float     m_fJumpSpeed;       // 0x20
    int32_t   m_nDoorIdx;         // 0x24
    uint8_t   m_pad28[8];         // 0x28
    CTaskVec4 m_vecJumpImpulse;   // 0x30

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    bool __thiscall SetPedPosition_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskSimpleCarJumpOut, m_bFinished, 0x14);
VALIDATE_OFFSET(CTaskSimpleCarJumpOut, m_pAnimBlend, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarJumpOut, m_pVehicle, 0x1C);
VALIDATE_OFFSET(CTaskSimpleCarJumpOut, m_nDoorIdx, 0x24);
VALIDATE_OFFSET(CTaskSimpleCarJumpOut, m_vecJumpImpulse, 0x30);
VALIDATE_SIZE(CTaskSimpleCarJumpOut, 0x40);

class CTaskSimpleCarOpenDoorFromOutside : public CTaskSimple
{
public:
    uint8_t   m_bFinished;         // 0x14
    uint8_t   m_pad15[3];          // 0x15
    void*     m_pAnimBlend;        // 0x18
    uint8_t   m_pad1C[8];          // 0x1C
    CVehicle* m_pVehicle;          // 0x24
    int32_t   m_nDoorIdx;          // 0x28
    uint8_t   m_bIsBustingPlayer;  // 0x2C
    uint8_t   m_bLockedPlayerFlag; // 0x2D
    uint8_t   m_pad2E[2];          // 0x2E
    float     m_fInitialOpenRatio; // 0x30
    int32_t   m_nEnterFlags;       // 0x34

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    bool __thiscall ProcessPed_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskSimpleCarOpenDoorFromOutside, m_bFinished, 0x14);
VALIDATE_OFFSET(CTaskSimpleCarOpenDoorFromOutside, m_pAnimBlend, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarOpenDoorFromOutside, m_pVehicle, 0x24);
VALIDATE_OFFSET(CTaskSimpleCarOpenDoorFromOutside, m_nDoorIdx, 0x28);
VALIDATE_OFFSET(CTaskSimpleCarOpenDoorFromOutside, m_bLockedPlayerFlag, 0x2D);
VALIDATE_OFFSET(CTaskSimpleCarOpenDoorFromOutside, m_nEnterFlags, 0x34);
VALIDATE_SIZE(CTaskSimpleCarOpenDoorFromOutside, 0x38);

class CTaskSimpleCarOpenLockedDoorFromOutside : public CTaskSimple
{
public:
    uint8_t   m_bFinished;    // 0x14
    uint8_t   m_pad15[3];     // 0x15
    void*     m_pAnimBlend;   // 0x18
    CVehicle* m_pVehicle;     // 0x1C
    int32_t   m_nDoorIdx;     // 0x20

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall ProcessPed_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskSimpleCarOpenLockedDoorFromOutside, m_bFinished, 0x14);
VALIDATE_OFFSET(CTaskSimpleCarOpenLockedDoorFromOutside, m_pAnimBlend, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarOpenLockedDoorFromOutside, m_pVehicle, 0x1C);
VALIDATE_OFFSET(CTaskSimpleCarOpenLockedDoorFromOutside, m_nDoorIdx, 0x20);
VALIDATE_SIZE(CTaskSimpleCarOpenLockedDoorFromOutside, 0x24);

class CTaskSimpleCarShuffle : public CTaskSimple
{
public:
    uint8_t   m_bFinished;    // 0x14
    uint8_t   m_pad15[3];     // 0x15
    void*     m_pAnimBlend;   // 0x18
    CVehicle* m_pVehicle;     // 0x1C
    int32_t   m_nDoorIdx;     // 0x20

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    bool __thiscall ProcessPed_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskSimpleCarShuffle, m_bFinished, 0x14);
VALIDATE_OFFSET(CTaskSimpleCarShuffle, m_pAnimBlend, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarShuffle, m_pVehicle, 0x1C);
VALIDATE_OFFSET(CTaskSimpleCarShuffle, m_nDoorIdx, 0x20);
VALIDATE_SIZE(CTaskSimpleCarShuffle, 0x24);

class CTaskSimpleCarSlowBeDraggedOut : public CTaskSimple
{
public:
    uint8_t   m_bFinished;    // 0x14
    uint8_t   m_pad15[3];     // 0x15
    void*     m_pAnimBlend;   // 0x18
    int32_t   m_nAnimId;      // 0x1C
    int32_t   m_nAnimGroupId; // 0x20
    CVehicle* m_pVehicle;     // 0x24
    int32_t   m_nDoorIdx;     // 0x28
    int32_t   m_nDragType;    // 0x2C

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    bool __thiscall ProcessPed_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskSimpleCarSlowBeDraggedOut, m_bFinished, 0x14);
VALIDATE_OFFSET(CTaskSimpleCarSlowBeDraggedOut, m_pAnimBlend, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarSlowBeDraggedOut, m_nAnimId, 0x1C);
VALIDATE_OFFSET(CTaskSimpleCarSlowBeDraggedOut, m_nAnimGroupId, 0x20);
VALIDATE_OFFSET(CTaskSimpleCarSlowBeDraggedOut, m_pVehicle, 0x24);
VALIDATE_OFFSET(CTaskSimpleCarSlowBeDraggedOut, m_nDoorIdx, 0x28);
VALIDATE_OFFSET(CTaskSimpleCarSlowBeDraggedOut, m_nDragType, 0x2C);
VALIDATE_SIZE(CTaskSimpleCarSlowBeDraggedOut, 0x30);

class CTaskSimpleCarSlowDragPedOut : public CTaskSimple
{
public:
    uint8_t   m_bFinished;     // 0x14
    uint8_t   m_pad15[3];      // 0x15
    void*     m_pAnimBlend;    // 0x18
    uint32_t  m_nPad1C;        // 0x1C
    int32_t   m_nTargetSeat;   // 0x20
    CVehicle* m_pVehicle;      // 0x24
    int32_t   m_nDoorIdx;      // 0x28
    uint8_t   m_bFlag2C;       // 0x2C
    uint8_t   m_pad2D[3];      // 0x2D

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    bool __thiscall ProcessPed_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskSimpleCarSlowDragPedOut, m_bFinished, 0x14);
VALIDATE_OFFSET(CTaskSimpleCarSlowDragPedOut, m_pAnimBlend, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarSlowDragPedOut, m_pVehicle, 0x24);
VALIDATE_OFFSET(CTaskSimpleCarSlowDragPedOut, m_nDoorIdx, 0x28);
VALIDATE_OFFSET(CTaskSimpleCarSlowDragPedOut, m_bFlag2C, 0x2C);
VALIDATE_SIZE(CTaskSimpleCarSlowDragPedOut, 0x30);

class CTaskSimpleCreateCarAndGetIn : public CTaskSimple
{
public:
    uint8_t          m_pad14[0x0C];     // 0x14
    CTaskVec4        m_vecSearchPos;    // 0x20
    int32_t          m_nModelIndex;     // 0x30
    uint8_t          m_bWarpAsDriver;   // 0x34
    uint8_t          m_pad35[3];        // 0x35
    CVehicle*        m_pCreatedVehicle; // 0x38
    uint32_t         m_nPad3C;          // 0x3C
    CTaskVec4        m_vecSpawnPos;     // 0x40
    CTaskTimerLayout m_retryTimer;      // 0x50

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall ProcessPed_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskSimpleCreateCarAndGetIn, m_vecSearchPos, 0x20);
VALIDATE_OFFSET(CTaskSimpleCreateCarAndGetIn, m_nModelIndex, 0x30);
VALIDATE_OFFSET(CTaskSimpleCreateCarAndGetIn, m_bWarpAsDriver, 0x34);
VALIDATE_OFFSET(CTaskSimpleCreateCarAndGetIn, m_pCreatedVehicle, 0x38);
VALIDATE_OFFSET(CTaskSimpleCreateCarAndGetIn, m_vecSpawnPos, 0x40);
VALIDATE_OFFSET(CTaskSimpleCreateCarAndGetIn, m_retryTimer, 0x50);
VALIDATE_SIZE(CTaskSimpleCreateCarAndGetIn, 0x5C);

class CTaskSimpleNMJumpRollFromRoadVehicle : public CTaskSimple
{
public:
    uint8_t   m_nNMFlags;       // 0x14
    uint8_t   m_pad15[0x0B];    // 0x15
    uint16_t  m_nMinTimeMs;     // 0x20
    uint16_t  m_nMaxTimeMs;     // 0x22
    int32_t   m_nBehaviourInit; // 0x24
    uint8_t   m_pad28[8];       // 0x28
    CTaskVec3 m_vecExtraVel;    // 0x30
    uint32_t  m_nPad3C;         // 0x3C
    uint8_t   m_bZeroVertical;  // 0x40
    uint8_t   m_pad41[3];       // 0x41

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall ProcessPed_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskSimpleNMJumpRollFromRoadVehicle, m_nNMFlags, 0x14);
VALIDATE_OFFSET(CTaskSimpleNMJumpRollFromRoadVehicle, m_nMinTimeMs, 0x20);
VALIDATE_OFFSET(CTaskSimpleNMJumpRollFromRoadVehicle, m_nMaxTimeMs, 0x22);
VALIDATE_OFFSET(CTaskSimpleNMJumpRollFromRoadVehicle, m_nBehaviourInit, 0x24);
VALIDATE_OFFSET(CTaskSimpleNMJumpRollFromRoadVehicle, m_vecExtraVel, 0x30);
VALIDATE_OFFSET(CTaskSimpleNMJumpRollFromRoadVehicle, m_bZeroVertical, 0x40);
VALIDATE_SIZE(CTaskSimpleNMJumpRollFromRoadVehicle, 0x44);

class CTaskSimpleNewGangDriveBy : public CTaskSimple
{
public:
    CAnimRequestHelperLayout m_animHelper;      // 0x14 (group at 0x1C, flag at 0x1E)
    void*                    m_pTargetEntity;   // 0x20
    uint8_t                  m_pad24[0x0C];     // 0x24
    CTaskVec4                m_vecTargetPos;    // 0x30
    float                    m_fAbortRange;     // 0x40
    int32_t                  m_nState;          // 0x44
    uint8_t                  m_bAbortRequested; // 0x48
    uint8_t                  m_bCanFire;        // 0x49
    uint8_t                  m_pad4A[2];        // 0x4A
    int32_t                  m_nFrequency;      // 0x4C
    void*                    m_pSecondaryAnim;  // 0x50
    uint8_t                  m_pad54[8];        // 0x54
    int32_t                  m_nSavedFireFlag;  // 0x5C

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    bool __thiscall ProcessPed_Impl(CPed* pPed);
    bool __thiscall SetPedPosition_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskSimpleNewGangDriveBy, m_animHelper, 0x14);
VALIDATE_OFFSET(CTaskSimpleNewGangDriveBy, m_pTargetEntity, 0x20);
VALIDATE_OFFSET(CTaskSimpleNewGangDriveBy, m_vecTargetPos, 0x30);
VALIDATE_OFFSET(CTaskSimpleNewGangDriveBy, m_fAbortRange, 0x40);
VALIDATE_OFFSET(CTaskSimpleNewGangDriveBy, m_nState, 0x44);
VALIDATE_OFFSET(CTaskSimpleNewGangDriveBy, m_bAbortRequested, 0x48);
VALIDATE_OFFSET(CTaskSimpleNewGangDriveBy, m_pSecondaryAnim, 0x50);
VALIDATE_OFFSET(CTaskSimpleNewGangDriveBy, m_nSavedFireFlag, 0x5C);
VALIDATE_SIZE(CTaskSimpleNewGangDriveBy, 0x60);

class CTaskSimpleOpenDoor : public CTaskSimple
{
public:
    void*   m_pDoorObject; // 0x14
    void*   m_pAnimBlend;  // 0x18
    int32_t m_nDoorAnimId; // 0x1C
    int32_t m_nOpenMode;   // 0x20
    uint8_t m_bFinished;   // 0x24
    uint8_t m_pad25[3];    // 0x25

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    void* __thiscall GetAnimBlend_Impl();
    bool __thiscall ProcessPed_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskSimpleOpenDoor, m_pDoorObject, 0x14);
VALIDATE_OFFSET(CTaskSimpleOpenDoor, m_pAnimBlend, 0x18);
VALIDATE_OFFSET(CTaskSimpleOpenDoor, m_nDoorAnimId, 0x1C);
VALIDATE_OFFSET(CTaskSimpleOpenDoor, m_nOpenMode, 0x20);
VALIDATE_OFFSET(CTaskSimpleOpenDoor, m_bFinished, 0x24);
VALIDATE_SIZE(CTaskSimpleOpenDoor, 0x28);

class CTaskSimpleSetPedAsAutoDriver : public CTaskSimple
{
public:
    CVehicle* m_pVehicle; // 0x14

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    bool __thiscall ProcessPed_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskSimpleSetPedAsAutoDriver, m_pVehicle, 0x14);
VALIDATE_SIZE(CTaskSimpleSetPedAsAutoDriver, 0x18);

class CTaskSimpleSmashCarWindow : public CTaskSimple
{
public:
    uint8_t m_bWindowSideFlag; // 0x14
    uint8_t m_pad15[3];        // 0x15
    int32_t m_nWindowBoneSlot; // 0x18

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    bool __thiscall ProcessPed_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskSimpleSmashCarWindow, m_bWindowSideFlag, 0x14);
VALIDATE_OFFSET(CTaskSimpleSmashCarWindow, m_nWindowBoneSlot, 0x18);
VALIDATE_SIZE(CTaskSimpleSmashCarWindow, 0x1C);

class CTaskSimpleStartCar : public CTaskSimple
{
public:
    void*     m_pAnimBlend;    // 0x14
    uint8_t   m_nStartFlags;   // 0x18
    uint8_t   m_pad19[3];      // 0x19
    int16_t   m_nAnimGroupId;  // 0x1C
    int16_t   m_nAnimId;       // 0x1E
    uint8_t   m_pad20[0x14];   // 0x20
    CVehicle* m_pVehicle;      // 0x34

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
    float __thiscall GetMoveBlendRatio_Impl(CPed* pPed);
    void* __thiscall GetAnimBlend_Impl();
    bool __thiscall ProcessPed_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskSimpleStartCar, m_pAnimBlend, 0x14);
VALIDATE_OFFSET(CTaskSimpleStartCar, m_nStartFlags, 0x18);
VALIDATE_OFFSET(CTaskSimpleStartCar, m_nAnimGroupId, 0x1C);
VALIDATE_OFFSET(CTaskSimpleStartCar, m_nAnimId, 0x1E);
VALIDATE_OFFSET(CTaskSimpleStartCar, m_pVehicle, 0x34);
VALIDATE_SIZE(CTaskSimpleStartCar, 0x38);

class CTaskSimpleThrowGrenadeFromVehicle : public CTaskSimple
{
public:
    CAnimRequestHelperLayout m_animHelper;   // 0x14
    float                    m_fHoldTimer;   // 0x20
    uint8_t                  m_bPinPulled;   // 0x24
    uint8_t                  m_pad25[3];     // 0x25
    int32_t                  m_nState;       // 0x28
    int32_t                  m_nAnimGroupId; // 0x2C
    int32_t                  m_nAnimId;      // 0x30
    uint8_t                  m_bThrown;      // 0x34
    uint8_t                  m_bReleaseFlag; // 0x35
    uint8_t                  m_pad36[2];     // 0x36

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent);
};
VALIDATE_OFFSET(CTaskSimpleThrowGrenadeFromVehicle, m_animHelper, 0x14);
VALIDATE_OFFSET(CTaskSimpleThrowGrenadeFromVehicle, m_nAnimGroupId, 0x2C);
VALIDATE_OFFSET(CTaskSimpleThrowGrenadeFromVehicle, m_nAnimId, 0x30);
VALIDATE_SIZE(CTaskSimpleThrowGrenadeFromVehicle, 0x38);

class CTaskSimpleWaitUntilPedIsOutCar : public CTaskSimple
{
public:
    CPed*     m_pTargetPed;  // 0x14
    uint8_t   m_bNeedTurn;   // 0x18
    uint8_t   m_pad19[7];    // 0x19
    CTaskVec4 m_vecFaceDir;  // 0x20
    int32_t   m_nWaitFlags;  // 0x30

    CTask* __thiscall ScalarDeletingDtor_Impl(uint8_t flags);
    CTask* __thiscall Clone_Impl();
    eTaskType __thiscall GetTaskType_Impl();
    bool __thiscall ProcessPed_Impl(CPed* pPed);
};
VALIDATE_OFFSET(CTaskSimpleWaitUntilPedIsOutCar, m_pTargetPed, 0x14);
VALIDATE_OFFSET(CTaskSimpleWaitUntilPedIsOutCar, m_bNeedTurn, 0x18);
VALIDATE_OFFSET(CTaskSimpleWaitUntilPedIsOutCar, m_vecFaceDir, 0x20);
VALIDATE_OFFSET(CTaskSimpleWaitUntilPedIsOutCar, m_nWaitFlags, 0x30);
VALIDATE_SIZE(CTaskSimpleWaitUntilPedIsOutCar, 0x34);

void InstallTasksVehicleDriveHooks();
