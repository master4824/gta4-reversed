#pragma once

#include <cstddef>
#include <cstdint>

#include "Game/Vehicle.h"

class CEntity;
class CPed;
class CPhysical;
class CVehicle;

struct CBoatWakeEntry
{
    std::uint8_t  m_bActive;        // +0x00 (0x01716550)
    std::uint8_t  m_bUnk01;         // +0x01 (0x01716551)
    std::uint8_t  m_nPad02[2];      // +0x02
    std::int32_t  m_nType;          // +0x04 (0x01716554)
    CEntity*      m_pOwner;         // +0x08 (0x01716558)
    std::uint32_t m_nPad0C;         // +0x0C
    float         m_vecStartPos[4]; // +0x10 (0x01716560)
    float         m_vecCurPos[4];   // +0x20 (0x01716570)
    float         m_vecVelocity[4]; // +0x30 (0x01716580)
    std::uint32_t m_nExpireTimeMs;  // +0x40 (0x01716590)
    std::uint32_t m_nPad44[3];      // +0x44..0x4F
};
static_assert(sizeof(CBoatWakeEntry) == 0x50, "CBoatWakeEntry size mismatch");

class CBoat : public CVehicle
{
public:
    static constexpr std::uintptr_t VTABLE_ADDR       = 0x00DCA0E4;
    static constexpr std::size_t    VTABLE_SLOT_COUNT = 112;
    static constexpr std::size_t    MAX_WAKE_ENTRIES  = 8;

    // CBoat-specific fields starting at +0x1350 (sizeof(CVehicle))
    std::uint32_t m_nUnk1350;              // +0x1350 (4944) - init 2
    std::uint32_t m_nVehicleType;          // +0x1354 (4948) - init 2 (boat)
    std::uint8_t  m_nPad1358[8];           // +0x1358 (4952..4959)
    std::uint8_t  m_nBoatFlags;            // +0x1360 (4960) - bit0:inWater, bit2:anchored, bits3..5:sinkMode
    std::uint8_t  m_nPad1361[15];          // +0x1361 (4961..4975)
    std::uint8_t  m_buoyancyData[0x320];   // +0x1370 (4976..5775) - CBuoyancy (sub_C6E8E0)
    std::uint32_t m_nUnk1690;              // +0x1690 (5776)
    float         m_fPropAngle;            // +0x1694 (5780) - [-pi, pi]
    float         m_fPropWaterDepth;       // +0x1698 (5784)
    float         m_fRudderAngle;          // +0x169C (5788)
    float         m_vecProp1Offset[4];     // +0x16A0 (5792..5807)
    float         m_vecProp2Offset[4];     // +0x16B0 (5808..5823)
    std::uint32_t m_nUnk16C0;              // +0x16C0 (5824)
    float         m_fTimeOutOfWater;       // +0x16C4 (5828)
    float         m_fUpsideDownTimer;      // +0x16C8 (5832)
    void*         m_pWaterInst;            // +0x16CC (5836) - phInstGta*
    std::uint8_t  m_boatSubObj16D0[0x288]; // +0x16D0 (5840..6487) - sub_CCF370/CCF460/CCF7E0/CD03B0
    float         m_fSmoothThrottle;       // +0x1958 (6488)
    std::uint8_t  m_nPad195C[4];           // +0x195C (6492..6495)

    // Lifecycle (0x00CA8260, 0x00CA7CE0, 0x00CA9F60)
    CBoat* Ctor(std::uint8_t createdBy);
    void   Dtor();
    CBoat* ScalarDeletingDtor(std::uint8_t flags);

    // Virtual / member methods (vtable 0x00DCA0E4)
    [[nodiscard]] int          IsInWaterOrMoving() const;                                     // 0x00CA7D60
    int                        SetModelIndex(int modelIndex);                                 // 0x00CA7D90
    int                        RemoveFromPhysicsWorld();                                      // 0x00CA7DE0
    void                       UpdateTransformFromPhysics(char* phInstPtr, std::uint8_t skip);// 0x00CA7E30
    void                       SetAnchor(char enable, char force);                            // 0x00CA7E90
    void                       ProcessCollisionContacts(int contacts, int inst, int a4,
                                                        int count);                           // 0x00CA8070
    void                       CleanupPhysicsAndAudio();                                      // 0x00CA8180
    [[nodiscard]] bool         IsOutOfWaterOrSubmerged() const;                               // 0x00CA81C0
    void                       AddToPhysicsWorld();                                           // 0x00CA8360
    float*                     PreRenderBoatParts();                                          // 0x00CA8410
    int                        PreRender();                                                   // 0x00CA87B0
    int                        AddBoatLight(int boneSlot, float intensity, std::uintptr_t mi);// 0x00CA8800
    void                       ProcessPostPhysicsUpdate();                                    // 0x00CA8990
    void                       ProcessControlInputs(CPed* driver);                            // 0x00CA8A60
    bool                       ProcessControl();                                              // 0x00CA8C60
    int                        ProcessPhysics(float fTimeStep, int a3, int substepIdx);       // 0x00CA8D30
    void                       SyncPhysicsMatrix(std::uint8_t forceColliderUpdate);           // 0x00CA9540
    void                       ProcessControlLogic();                                         // 0x00CA95D0
    std::uint32_t              BlowUpCar(CPed* culprit, int arg4, char createExplosion,
                                         int a5, int a3);                                     // 0x00CA9840
    void                       UpdatePropOffsets(std::uintptr_t a2);                          // 0x00CA9AA0
    void*                      CreateNetObject(int a2, int a3, char a4, char a5, int a6);     // 0x00CA9B90
    std::uint8_t               InitFragAndPhysics();                                          // 0x00CA9BE0
    bool                       FindClosestHandlingPoint(const float* worldPos,
                                                        std::uint64_t* outPoint) const;       // 0x00CA9CB0

    // Static TU helper (0x00CA9FC0)
    static bool                AddWaterWakeEntry(CEntity* owner, int type,
                                                 const float* startPos,
                                                 const float* targetPos, float speed);

    static void InjectHooks();
};

static_assert(sizeof(CVehicle) == 0x1350, "CVehicle size mismatch");
static_assert(offsetof(CBoat, m_nUnk1350) == 0x1350, "CBoat::m_nUnk1350 offset mismatch");
static_assert(offsetof(CBoat, m_nVehicleType) == 0x1354, "CBoat::m_nVehicleType offset mismatch");
static_assert(offsetof(CBoat, m_nBoatFlags) == 0x1360, "CBoat::m_nBoatFlags offset mismatch");
static_assert(offsetof(CBoat, m_buoyancyData) == 0x1370, "CBoat::m_buoyancyData offset mismatch");
static_assert(offsetof(CBoat, m_fPropAngle) == 0x1694, "CBoat::m_fPropAngle offset mismatch");
static_assert(offsetof(CBoat, m_fRudderAngle) == 0x169C, "CBoat::m_fRudderAngle offset mismatch");
static_assert(offsetof(CBoat, m_vecProp1Offset) == 0x16A0, "CBoat::m_vecProp1Offset offset mismatch");
static_assert(offsetof(CBoat, m_vecProp2Offset) == 0x16B0, "CBoat::m_vecProp2Offset offset mismatch");
static_assert(offsetof(CBoat, m_pWaterInst) == 0x16CC, "CBoat::m_pWaterInst offset mismatch");
static_assert(offsetof(CBoat, m_boatSubObj16D0) == 0x16D0, "CBoat::m_boatSubObj16D0 offset mismatch");
static_assert(offsetof(CBoat, m_fSmoothThrottle) == 0x1958, "CBoat::m_fSmoothThrottle offset mismatch");
static_assert(sizeof(CBoat) == 0x1960, "CBoat size mismatch");
