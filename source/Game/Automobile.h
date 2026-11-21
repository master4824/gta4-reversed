#pragma once
#include "Game/Vehicle.h"

class CAutomobile : public CVehicle
{
public:
    int32  m_nAutoUnk1350;                  // +0x1350
    int32  m_nVehicleType;                  // +0x1354 (0 = Automobile)
    uint8  pad1358[8];                      // +0x1358..+0x135F
    alignas(16) uint8 m_aBuoyancyPoints[0x120]; // +0x1360..+0x147F (9x2 x 16B)
    void*  m_pDummyPhInst;                  // +0x1480
    void*  m_pDummyCollider;                // +0x1484
    void*  m_pDummyConstraint;              // +0x1488
    uint32 pad148C;                         // +0x148C
    alignas(16) float m_vWheelBoxCenter[4]; // +0x1490..+0x149F
    float  m_fWheelBoxRadius;               // +0x14A0
    uint8  pad14A4[12];                     // +0x14A4..+0x14AF
    alignas(16) float m_vWheelBoxHalfExtents[4]; // +0x14B0..+0x14BF
    float  m_fAutoUnk14C0;                  // +0x14C0
    uint8  m_nAutoFlags14C4;                // +0x14C4 (bit 0: taxi light, bit 5: frame flag, bit 7: water)
    uint8  pad14C5[3];                      // +0x14C5..+0x14C7
    uint32 m_nDoorAutoCloseTimeMs;          // +0x14C8
    int32  m_nDoorAutoCloseActive;          // +0x14CC
    float  m_fGroundZOffset;                // +0x14D0
    float  m_fAutoUnk14D4;                  // +0x14D4
    float  m_fAutoUnk14D8;                  // +0x14D8
    float  m_fAutoUnk14DC;                  // +0x14DC
    void*  m_pTurretWeapon;                 // +0x14E0
    float  m_fHydraulicPhase;               // +0x14E4
    float  m_fAutoUnk14E8;                  // +0x14E8
    float  m_fAutoUnk14EC;                  // +0x14EC
    float  m_fAutoUnk14F0;                  // +0x14F0
    uint32 pad14F4;                         // +0x14F4
    uint8  m_nAutoUnk14F8;                  // +0x14F8
    uint8  pad14F9[3];                      // +0x14F9..+0x14FB
    float  m_fWaterSubmergeDepth;           // +0x14FC
    float  m_fAutoUnk1500;                  // +0x1500
    uint8  pad1504[0x0C];                   // +0x1504..+0x150F
    float  m_fAutoUnk1510;                  // +0x1510
    float  m_fAutoUnk1514;                  // +0x1514
    float  m_fAutoUnk1518;                  // +0x1518
    float  m_fAutoUnk151C;                  // +0x151C
    alignas(16) uint8 m_aWheels[6 * 0x170]; // +0x1520..+0x1DBF (CWheel[6])
    uint8  m_aDoors[6 * 0x34];              // +0x1DC0..+0x1EF7 (CCarDoor[6])
    uint8  pad1EF8[8];                      // +0x1EF8..+0x1EFF

    static void InjectHooks();

    // Slice 1
    void   __thiscall SetTaxiLight(bool bEnable);
    bool   __thiscall SaveStateSnapshot();
    bool   __thiscall LoadStateSnapshot();
    bool   __thiscall IsSubmergingInWater();
    int32  __thiscall GetSeatLayoutType();
    void   __thiscall UpdatePhysicsInsts(void* pArg);
    void   __thiscall ResetWheels();
    void*  __thiscall CreateNetworkObject(int32 a2, int32 a3, int32 a4, int32 a5, int32 a6);
    void   __thiscall TriggerHorn(bool bForce);
    bool   __thiscall TryConvertFromDummy(bool a2, bool a3, int32 a4);

    // Slice 2
    CAutomobile* __thiscall Ctor(int32 createdBy);
    CAutomobile* __thiscall ScalarDeletingDtor(uint8 flags);
    void   __thiscall SetModelIndex(int32 modelIndex);
    void   __thiscall ProcessLightsWrapper();
    bool   __thiscall IsMovingAndEligibleForCleanup();
    void   __thiscall UpdateWheelBoneOffsets(void* pArg);
    void   __thiscall ProcessPlayerProximityAlarm();
    void   __thiscall DetachFromDummyInst(bool bUpdateMatrix);
    void   __thiscall SyncDummyPhysicsInst(void* pInst, void* a3);
    bool   __thiscall CanConvertToReal(void* a2);
    void   __thiscall FinalizeConvertFromDummy();
    bool   __thiscall TryConvertToReal(void* a2, float a3, float a4);

    // Slice 3 (Remaining 20 CAutomobile functions + 4 extra vtable slots)
    static void __cdecl UpdateCarAI(CAutomobile* pAuto);
    void   __thiscall Dtor();
    void   __thiscall InitWheels();
    void   __thiscall ProcessAirControlAndRollover(float fTimeStep);
    void   __thiscall BlowUpCarCutSceneNoExtras(int32 bNoCamShake, int32 a3, bool bNoExtras, bool bAddExplosionFlag);
    void   __thiscall ProcessBlockedCarDialogue();
    void   __thiscall ProcessAutoCloseDoors();
    void   __thiscall InitDoors();
    void   __thiscall UpdateWheelBounds(void* pArg);
    bool   __thiscall ProcessControl();
    void   __thiscall ConvertToDummy();
    void   __thiscall ProcessSpecialSystems();
    int32  __thiscall PreRender();
    void   __thiscall ProcessPlayerControlInputs(void* pDriver);
    void   __thiscall BlowUpCar(void* pCulprit, int32 bAddExplosionFlag, int32 bDoExplosion, int32 a5, int32 nWeaponHashOrReason);
    void   __thiscall ProcessWheelProbes(const void* pMatrix);
    void   __thiscall InitPhysics();
    void   __thiscall ProcessVehicleControl();
    int32  __thiscall ProcessPhysics(float fTimeStep, bool bCheckWheelCollision, int32 nTimeSlice);
    static bool __cdecl PlaceOnRoadProperly(
        CAutomobile* pAuto,
        float* pMat,
        int32 modelIndex,
        void* pExcludeInst,
        bool bUseRoadNodes,
        const uint32* pNodeAddresses,
        int32 numNodes,
        float fProbeUp,
        float fProbeDown,
        bool bFlag24);

    // Extra vtable (0xDB3C3C) slots
    void*  __thiscall GetDummyCollider();
    int32  __thiscall GetNetworkObjectType();
    float  __thiscall GetGroundZOffset();
    void   __thiscall VtblStub_AAAF20(int32 a2);
};

VALIDATE_SIZE(CAutomobile, 0x1F00);
VALIDATE_OFFSET(CAutomobile, m_nAutoUnk1350, 0x1350);
VALIDATE_OFFSET(CAutomobile, m_nVehicleType, 0x1354);
VALIDATE_OFFSET(CAutomobile, m_aBuoyancyPoints, 0x1360);
VALIDATE_OFFSET(CAutomobile, m_pDummyPhInst, 0x1480);
VALIDATE_OFFSET(CAutomobile, m_vWheelBoxCenter, 0x1490);
VALIDATE_OFFSET(CAutomobile, m_fWheelBoxRadius, 0x14A0);
VALIDATE_OFFSET(CAutomobile, m_vWheelBoxHalfExtents, 0x14B0);
VALIDATE_OFFSET(CAutomobile, m_nAutoFlags14C4, 0x14C4);
VALIDATE_OFFSET(CAutomobile, m_fWaterSubmergeDepth, 0x14FC);
VALIDATE_OFFSET(CAutomobile, m_aWheels, 0x1520);
VALIDATE_OFFSET(CAutomobile, m_aDoors, 0x1DC0);
