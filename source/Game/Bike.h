#pragma once

#include "Game/Vehicle.h"

#include <cstddef>
#include <cstdint>

class CPed;
struct Matrix34;
class CVector;

struct CBikeVec4
{
    float x;
    float y;
    float z;
    float w;
};

static_assert(sizeof(CBikeVec4) == 0x10, "CBikeVec4 size mismatch");
static_assert(sizeof(CVehicle) == 0x1350, "CVehicle base size must be 0x1350");

class CBike : public CVehicle
{
public:
    static constexpr uintptr_t kVTableAddr  = 0x00DB4064;
    static constexpr size_t    kVTableSlots = 112;
    static constexpr size_t    kWheelStride = 0x170;
    static constexpr size_t    kNumWheels   = 2;
    static constexpr size_t    kDoorSize    = 0x34;

    // ------------------------------------------------------------------------
    // CBike-specific members verified from constructor (0x00C03830),
    // destructor (0x00C03330), and all member accesses in CBike_ultimate_pack.
    // ------------------------------------------------------------------------
    uint32_t  m_nBikeUnk1350;                       // 0x1350 (init 1)
    uint32_t  m_nBikeDampingMode;                   // 0x1354 (init 1; checked == 1 in ProcessControl)
    uint8_t   m_pad1358[0x08];                      // 0x1358
    uint8_t   m_nBikeFlags;                         // 0x1360 (bit 0x08: stand/lean override, 0x10: on kickstand, 0x20/0x80: state)
    uint8_t   m_pad1361[0x0F];                      // 0x1361
    uint8_t   m_aBuoyancyPoints[0x80];              // 0x1370 (passed to CBuoyancy::Init at 0x00C6E8E0 with 4x4)
    CBikeVec4 m_vWheelBoundsCenter;                 // 0x13F0
    float     m_fWheelBoundsRadius;                 // 0x1400
    uint8_t   m_pad1404[0x0C];                      // 0x1404
    CBikeVec4 m_vWheelBoundsExtents;                // 0x1410
    uint8_t   m_subObj1420[0x10];                   // 0x1420 (CVehicleSubObj5180)
    float     m_fPitchLeanInput;                    // 0x1430 (smoothed forward/back stick input [-1, 1])
    float     m_fRiderLean;                         // 0x1434 (smoothed lateral rider lean [-1, 1])
    uint8_t   m_pad1438[0x08];                      // 0x1438
    CBikeVec4 m_vUnk1440;                           // 0x1440 (zeroed in Ctor)
    float     m_fGroundSlopeAngle;                  // 0x1450 (smoothed ground slope roll angle)
    float     m_fLeanAngle;                         // 0x1454 (bike lean angle in rad; -0.2618 on stand)
    float     m_fUnk1458;                           // 0x1458 (zeroed in Ctor)
    uint8_t   m_pad145C[0x04];                      // 0x145C
    CBikeVec4 m_vPrevForward;                       // 0x1460 (smoothed heading/forward vector)
    float     m_fForwardBlend;                      // 0x1470 ([0, 1] blend weight for m_vPrevForward)
    float     m_fRideHeight;                        // 0x1474 (outA from CVehicle::GetModelBounds; returned by slot 105)
    float     m_fUnk1478;                           // 0x1478 (init 1.0f)
    float     m_fUnk147C;                           // 0x147C (init 0.0f)
    float     m_fUnk1480;                           // 0x1480 (init 0.0f)
    float     m_fUnk1484;                           // 0x1484 (init 0.0f)
    float     m_fForkRakeValue;                     // 0x1488 (sub_D119F8(modelInfo->0xB4 * dword_EBE128))
    float     m_fUnk148C;                           // 0x148C (init 0.0f)
    int8_t    m_nRiderBoundIdx;                     // 0x1490 (init -1; composite bound child idx for rider)
    uint8_t   m_pad1491[0x03];                      // 0x1491
    float     m_fSubmergedTimer;                    // 0x1494 (water submersion timer for engine cut-off at 5.0s)
    uint8_t   m_pad1498[0x08];                      // 0x1498
    uint8_t   m_aWheels[kNumWheels][kWheelStride];  // 0x14A0 (2x CWheel: [0]=rear bone 13, [1]=front bone 9)
    uint8_t   m_aDoors[1][kDoorSize];               // 0x1780 (1x CVehicleDoor / kickstand bone 5, ends at 0x17B4)

    // ------------------------------------------------------------------------
    // CBike methods (0x00C03330 .. 0x00C09290, 34 functions)
    // ------------------------------------------------------------------------
    void     Dtor();                                                                     // 0x00C03330
    void*    GetSubObj1420();                                                            // 0x00C03390
    float    GetRideHeight();                                                            // 0x00C033A0
    int      SetModelIndex(int modelIndex);                                              // 0x00C033B0
    void     SetupWheels();                                                              // 0x00C03420
    int      InitFragAndPhysics();                                                       // 0x00C03510
    bool     IsMovingAndEligibleForCleanup();                                            // 0x00C03560
    int      SetupDoors();                                                               // 0x00C035E0
    void     ProcessPostPhysicsUpdate();                                                 // 0x00C03630
    uint8_t  TriggerHorn(bool bForce);                                                   // 0x00C03650
    void     ProcessAIHorn();                                                            // 0x00C036E0
    uint8_t  SetOnStand(bool bOnStand, bool bImmediate);                                 // 0x00C03730
    bool     IsBikeActiveOrLeaning();                                                    // 0x00C037D0
    CBike*   Ctor(uint8_t createdBy);                                                    // 0x00C03830
    int      UpdateDamageBoneTable();                                                    // 0x00C03990
    void     UpdateWheelBounds(void* pArg);                                              // 0x00C039E0
    int      ProcessWheelCollisions(float* pMat);                                        // 0x00C03DD0
    void     UpdatePrevForward(const Matrix34* pMat, float fTimeStep);                   // 0x00C042A0
    void     ProcessPitchAndWheeliePhysics(float fTimeStep, float* pOutLeanY);           // 0x00C04440
    void     UpdateRiderLean();                                                          // 0x00C04D70
    int      PreRender();                                                                // 0x00C04E30
    void     ProcessDriverInputs(CPed* pDriver);                                         // 0x00C05530
    void     BlowUpCar(CPed* pCulprit, int arg4, bool bCreateExplosion, int argC, int a3);// 0x00C05890
    uint32_t UpdateHornTimer();                                                          // 0x00C05B10
    void     SetHeading(void* a2, float angle, int a3);                                  // 0x00C05B70
    void*    CreateNetObject(int a2, int a3, char a4, char a5, int a6);                  // 0x00C05BE0
    bool     ProcessControl();                                                           // 0x00C05C30
    void     SyncPhysicsMatrix(bool forceColliderUpdate);                                // 0x00C05FA0
    void     ApplyBikeOrientationAndColliderConstraints(
                 bool bUpright, float fLeanAngle, const CVector* pGroundNormal, float fTimeStep); // 0x00C06030
    uint32_t ProcessControlInputs();                                                     // 0x00C06930
    CBike*   ScalarDeletingDestructor(uint8_t flags);                                    // 0x00C06D00
    int      ProcessPhysics(float fTimeStep, bool bUnk, int nTimeSlice);                 // 0x00C06D30
    static bool __cdecl PlaceOnRoadProperlyStatic(
                 CBike* pBike, Matrix34* pMat, int modelIdx, void* pPhysInst,
                 uint8_t bUseNetworkProbe, void* pNetData, int nNetCount,
                 float fUpOffset, float fDownOffset, uint8_t bCheckOnly, uint8_t a4);    // 0x00C08800
    bool     PlaceOnRoadProperly(uint8_t a2, float fUpOffset, float fDownOffset);        // 0x00C09290

    static void InjectHooks();

private:
    template <typename T>
    T& BaseField(uintptr_t offset) noexcept
    {
        return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(this) + offset);
    }

    template <typename T>
    const T& BaseField(uintptr_t offset) const noexcept
    {
        return *reinterpret_cast<const T*>(reinterpret_cast<const uint8_t*>(this) + offset);
    }

    uint8_t* BasePtr(uintptr_t offset) noexcept
    {
        return reinterpret_cast<uint8_t*>(this) + offset;
    }

    uint8_t* GetWheelPtr(int32_t idx) noexcept
    {
        const int32_t count = BaseField<int32_t>(0x0FD4);
        if (idx < 0 || idx >= count)
            return nullptr;
        return BaseField<uint8_t*>(0x0FD0) + static_cast<size_t>(idx) * kWheelStride;
    }
};

// ----------------------------------------------------------------------------
// Layout static assertions (every offset verified against CBike_ultimate_pack)
// ----------------------------------------------------------------------------
static_assert(offsetof(CBike, m_nBikeUnk1350)        == 0x1350, "CBike::m_nBikeUnk1350 offset mismatch");
static_assert(offsetof(CBike, m_nBikeDampingMode)    == 0x1354, "CBike::m_nBikeDampingMode offset mismatch");
static_assert(offsetof(CBike, m_nBikeFlags)          == 0x1360, "CBike::m_nBikeFlags offset mismatch");
static_assert(offsetof(CBike, m_aBuoyancyPoints)     == 0x1370, "CBike::m_aBuoyancyPoints offset mismatch");
static_assert(offsetof(CBike, m_vWheelBoundsCenter)  == 0x13F0, "CBike::m_vWheelBoundsCenter offset mismatch");
static_assert(offsetof(CBike, m_fWheelBoundsRadius)  == 0x1400, "CBike::m_fWheelBoundsRadius offset mismatch");
static_assert(offsetof(CBike, m_vWheelBoundsExtents) == 0x1410, "CBike::m_vWheelBoundsExtents offset mismatch");
static_assert(offsetof(CBike, m_subObj1420)          == 0x1420, "CBike::m_subObj1420 offset mismatch");
static_assert(offsetof(CBike, m_fPitchLeanInput)     == 0x1430, "CBike::m_fPitchLeanInput offset mismatch");
static_assert(offsetof(CBike, m_fRiderLean)          == 0x1434, "CBike::m_fRiderLean offset mismatch");
static_assert(offsetof(CBike, m_vUnk1440)            == 0x1440, "CBike::m_vUnk1440 offset mismatch");
static_assert(offsetof(CBike, m_fGroundSlopeAngle)   == 0x1450, "CBike::m_fGroundSlopeAngle offset mismatch");
static_assert(offsetof(CBike, m_fLeanAngle)          == 0x1454, "CBike::m_fLeanAngle offset mismatch");
static_assert(offsetof(CBike, m_fUnk1458)            == 0x1458, "CBike::m_fUnk1458 offset mismatch");
static_assert(offsetof(CBike, m_vPrevForward)        == 0x1460, "CBike::m_vPrevForward offset mismatch");
static_assert(offsetof(CBike, m_fForwardBlend)       == 0x1470, "CBike::m_fForwardBlend offset mismatch");
static_assert(offsetof(CBike, m_fRideHeight)         == 0x1474, "CBike::m_fRideHeight offset mismatch");
static_assert(offsetof(CBike, m_fUnk1478)            == 0x1478, "CBike::m_fUnk1478 offset mismatch");
static_assert(offsetof(CBike, m_fUnk147C)            == 0x147C, "CBike::m_fUnk147C offset mismatch");
static_assert(offsetof(CBike, m_fUnk1480)            == 0x1480, "CBike::m_fUnk1480 offset mismatch");
static_assert(offsetof(CBike, m_fUnk1484)            == 0x1484, "CBike::m_fUnk1484 offset mismatch");
static_assert(offsetof(CBike, m_fForkRakeValue)      == 0x1488, "CBike::m_fForkRakeValue offset mismatch");
static_assert(offsetof(CBike, m_fUnk148C)            == 0x148C, "CBike::m_fUnk148C offset mismatch");
static_assert(offsetof(CBike, m_nRiderBoundIdx)      == 0x1490, "CBike::m_nRiderBoundIdx offset mismatch");
static_assert(offsetof(CBike, m_fSubmergedTimer)     == 0x1494, "CBike::m_fSubmergedTimer offset mismatch");
static_assert(offsetof(CBike, m_aWheels)             == 0x14A0, "CBike::m_aWheels offset mismatch");
static_assert(offsetof(CBike, m_aDoors)              == 0x1780, "CBike::m_aDoors offset mismatch");
static_assert(offsetof(CBike, m_aDoors) + sizeof(CBike::m_aDoors) == 0x17B4, "CBike tail offset mismatch");
static_assert(sizeof(CBike) == 0x17B4 || sizeof(CBike) == 0x17C0, "CBike sizeof mismatch");

// ----------------------------------------------------------------------------
// TU-adjacent CStaticBoundsStore functions (0x00C09390 .. 0x00C09FB0, 20 funcs)
// Included in the 0x00C03330..0x00C0A000 TU scan window.
// ----------------------------------------------------------------------------
namespace CStaticBoundsStore
{
    int   __cdecl DestroyPhInst(void* pPhInst);                                                      // 0x00C09390
    bool  __cdecl SetBoundAndNotify(int slotIdx, void* pBoundContainer, int arg3, uint8_t* pOutFlag); // 0x00C093E0
    void  __cdecl DestroySlotInstances(int slotIdx);                                                 // 0x00C09470
    void  __cdecl SaveAllBounds();                                                                   // 0x00C09500
    void* __cdecl GetSlotBound(int slotIdx);                                                         // 0x00C095A0
    int   __cdecl FindSlotByHash(uint32_t hash);                                                     // 0x00C095D0
    void* __cdecl GetSlotBoundsPtr(int slotIdx);                                                     // 0x00C09620
    int   __cdecl FindSlotByName(const char* name);                                                  // 0x00C09650
    bool  __cdecl MarkIfPointInsideCallback(const float* pPos, void* pSlot);                         // 0x00C09670
    void  __cdecl UnloadSlot(int slotIdx);                                                           // 0x00C096A0
    void* __cdecl CreateBuildingPhInst(void* pBound, int16_t slotIdx);                               // 0x00C09720
    void* __cdecl InitSlotBoundsAndInstances(int slotIdx);                                           // 0x00C09880
    bool  __cdecl LoadBoundBoxFromCache(const void* pDesc);                                          // 0x00C09BA0
    void  __cdecl MarkBoundsAtPos(const void* pPos);                                                 // 0x00C09D40
    bool  __cdecl MarkIfPointNearCallback(const float* pPos, void* pSlot);                           // 0x00C09D60
    void* __cdecl InitPool(int count, const char* name);                                             // 0x00C09DA0
    void  __cdecl RemoveSlot(int slotIdx);                                                           // 0x00C09DE0
    void  __cdecl RebuildAllBounds();                                                                // 0x00C09E90
    bool  __cdecl SetSlotBound(int slotIdx, void* pBound);                                           // 0x00C09F70
    void  __cdecl UpdateStreaming(const float* pFocusPos, bool bKeepSecondary);                      // 0x00C09FB0

    void InjectHooks();
} // namespace CStaticBoundsStore
