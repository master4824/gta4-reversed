#pragma once

#include "Game/Automobile.h"

#include <cstddef>
#include <cstdint>

class CEntity;
class CPed;
class CPhysical;
class CVector;
struct Matrix34;

struct CHeliVec4
{
    float x;
    float y;
    float z;
    float w;
};

static_assert(sizeof(CHeliVec4) == 0x10, "CHeliVec4 size mismatch");
static_assert(sizeof(CAutomobile) == 0x1F00, "CAutomobile base size must be 0x1F00");

class CHeli : public CAutomobile
{
public:
    static constexpr uintptr_t kVTableAddr  = 0x00D6B1CC;
    static constexpr size_t    kVTableSlots = 117;

    // ------------------------------------------------------------------------
    // CHeli-specific members verified from constructor (0x008B8460),
    // destructor (0x008B9020), and all member accesses in CHeli_ultimate_pack.
    // ------------------------------------------------------------------------
    uint8_t   m_nHeliFlags;                         // 0x1F00 (bit 0x02: mission light, 0x04: missile model ref, 0x08: keep rotor on)
    uint8_t   m_pad1F01[0x03];                      // 0x1F01
    float     m_fYawControl;                        // 0x1F04
    float     m_fPitchControl;                      // 0x1F08
    float     m_fRollControl;                       // 0x1F0C
    float     m_fThrottleControl;                   // 0x1F10
    float     m_fKbPitchAccum;                      // 0x1F14 (keyboard/mouse pitch accumulator)
    float     m_fKbRollAccum;                       // 0x1F18 (keyboard/mouse roll accumulator)
    uint32_t  m_nLastKbPitchTimeMs;                 // 0x1F1C
    uint32_t  m_nLastKbRollTimeMs;                  // 0x1F20
    float     m_fMainRotorSpeed;                    // 0x1F24 ([0..1])
    float     m_fMainRotorAngle;                    // 0x1F28
    float     m_fTailRotorAngle;                    // 0x1F2C
    CHeliVec4 m_vTailRotorOffset;                   // 0x1F30
    int8_t    m_nMainRotorChildIdx;                 // 0x1F40 (frag child index, init -1)
    int8_t    m_nTailRotorChildIdx;                 // 0x1F41 (frag child index, init -1)
    int8_t    m_nTailBoomGroupIdx;                  // 0x1F42 (frag group index, init -1)
    uint8_t   m_pad1F43;                            // 0x1F43
    float     m_fMainRotorHealth;                   // 0x1F44 (init 1000.0f)
    float     m_fTailRotorHealth;                   // 0x1F48 (init 1000.0f)
    float     m_fTailBoomHealth;                    // 0x1F4C (init 1000.0f)
    float     m_fUnk1F50;                           // 0x1F50 (init 10.0f)
    uint8_t   m_nUnk1F54;                           // 0x1F54 (init 0)
    uint8_t   m_nNumRappelPeds;                     // 0x1F55 (init 4)
    uint8_t   m_nUnk1F56[4];                        // 0x1F56 (zeroed as 32-bit dword in Ctor)
    int8_t    m_nTargetPlayerIndex;                 // 0x1F5A (init -1; police heli assigned player slot)
    int8_t    m_nPoliceHeliSlot;                    // 0x1F5B (init 0; height tier / orbit direction)
    float     m_afSearchlightHistoryX[6];           // 0x1F5C
    float     m_afSearchlightHistoryY[6];           // 0x1F74
    float     m_afSearchlightHistoryZ[6];           // 0x1F8C
    uint32_t  m_nSearchlightLastSampleMs;           // 0x1FA4 (init qword_11DDE74)
    float     m_fSearchlightTargetX;                // 0x1FA8
    float     m_fSearchlightTargetY;                // 0x1FAC
    float     m_fSearchlightTargetZ;                // 0x1FB0
    float     m_fSearchlightIntensity;              // 0x1FB4 ([0..1])
    float     m_fWeaponSpinUp;                      // 0x1FB8 ([0..1] minigun spin-up)
    uint8_t   m_bSearchlightOn;                     // 0x1FBC
    uint8_t   m_bTailBoomBreakEffectTriggered;      // 0x1FBD
    uint8_t   m_pad1FBE[0x02];                      // 0x1FBE
    float     m_fUnk1FC0;                           // 0x1FC0 (init rand [2..8])
    float     m_fCurrentHeading;                    // 0x1FC4
    float     m_fCurrentPitch;                      // 0x1FC8
    uint8_t   m_pad1FCC[0x04];                      // 0x1FCC
    uint8_t   m_searchlightNoise[0xA0];             // 0x1FD0 (oscillator/noise sub-object initialized by 0x0098DD80)
    CEntity*  m_pLeaderHeli;                        // 0x2070 (entity ref to paired police heli)
    void*     m_pPrimaryWeapon;                     // 0x2074 (CWeapon*, 112 bytes)
    uint8_t   m_nWeaponBarrelIndex;                 // 0x2078
    uint8_t   m_pad2079[0x03];                      // 0x2079
    uint32_t  m_nSearchlightProbeHandle;            // 0x207C (async LOS probe handle)
    uint8_t   m_bSearchlightBlocked;                // 0x2080
    uint8_t   m_pad2081[0x0F];                      // 0x2081
    CHeliVec4 m_vSearchlightHitPos;                 // 0x2090
    CEntity*  m_pSearchlightTarget;                 // 0x20A0 (entity ref)
    uint8_t   m_pad20A4[0x0C];                      // 0x20A4
    CHeliVec4 m_vWeaponAimPoint;                    // 0x20B0
    uint8_t   m_bMouseControlActive;                // 0x20C0
    uint8_t   m_pad20C1[0x0F];                      // 0x20C1 (16-byte aligned total 0x20D0)

    // ------------------------------------------------------------------------
    // CHeli methods (0x008B8460 .. 0x008BE700, 52 functions)
    // ------------------------------------------------------------------------
    CHeli*   Ctor(int createdBy);                                                        // 0x008B8460
    void*    GetFragInst();                                                              // 0x008B86C0
    uint8_t  CanBeConvertedToDummy();                                                    // 0x008B86D0
    int      CanUseHeliPhysics();                                                        // 0x008B86F0
    float    GetGroundZOffset();                                                         // 0x008B8710
    void*    GetDummyCollider();                                                         // 0x008B8720
    uint8_t  ReturnFalse1Arg(int unusedArg);                                             // 0x008B8740
    void     SetupDoors();                                                               // 0x008B8750
    bool     IsHeliActive();                                                             // 0x008B8890
    void     BreakMainRotor();                                                           // 0x008B8900
    void     BreakTailRotor();                                                           // 0x008B8970
    void     BreakTailBoom();                                                            // 0x008B89D0
    int      IsTailBoomBroken();                                                         // 0x008B8A40
    int      IsMainRotorBroken();                                                        // 0x008B8A70
    int      IsTailRotorBroken();                                                        // 0x008B8AA0
    void     SetSearchlightTarget(CEntity* pTarget);                                     // 0x008B8AD0
    static void __cdecl InitRotorDamageQueue();                                          // 0x008B8B00
    static void __cdecl ClearRotorDamageQueue();                                         // 0x008B8B30
    bool     CheckMissionTargetAndReturnFalse();                                         // 0x008B8B80
    static uint8_t __cdecl SetPoliceHelisEnabled(uint8_t bEnable);                       // 0x008B8BA0
    void     ProcessRotorSpeed();                                                        // 0x008B8BB0
    bool     IsPrimaryWeaponFiring(CPed* pDriver);                                       // 0x008B8D50
    bool     IsSecondaryWeaponFiring(CPed* pDriver);                                     // 0x008B8DD0
    float    CalcMinFlightHeight(float fTargetZ);                                        // 0x008B8E70
    float    GetOrbitDirection();                                                        // 0x008B8FC0
    float*   GetEntityPosition(float* pOutVec4);                                         // 0x008B8FE0
    void     Dtor();                                                                     // 0x008B9020
    int      InitPhysics();                                                              // 0x008B90F0
    bool     ProcessControl();                                                           // 0x008B9290
    void     UpdateSearchlight();                                                        // 0x008B9610
    void     ProcessVehicleControl();                                                    // 0x008B9C10
    void     ProcessHeliPhysics(float fTimeStep);                                        // 0x008B9DF0
    int      RenderWhiteNavLight(int boneSlot, bool bOn, bool bTopLight, float fDistFactor); // 0x008BA6E0
    int      RenderSideNavLight(int boneSlot, bool bOn, bool bGreenRight, bool bIsAnnihilator, float fDistFactor); // 0x008BA9C0
    int      ProcessLights();                                                            // 0x008BAD50
    void     CleanupPhysicsAndAudio();                                                   // 0x008BB2F0
    void     UpdateWheelBoneOffsets(void* pArg);                                         // 0x008BB3B0
    static void __cdecl RemoveAllPoliceHelis();                                          // 0x008BB440
    static CHeli* __cdecl SpawnPoliceHeli(CEntity* pTarget, int modelIndex);             // 0x008BB4B0
    void     BlowUpCar(CPed* pCulprit, int arg4, bool bCreateExplosion, int argC, int a3);// 0x008BB8B0
    void     ProcessRotorCollisionDamage(
                 CPhysical* pOther, const float* pImpulseOverride, const CVector* pDir,
                 const CVector* pPos, const float* pOtherPos, int nMyComponent,
                 int nOtherComponent, int nMaterialId, int nTimeSlice);                  // 0x008BBD10
    static float* __cdecl QueueRotorCollision(
                 CEntity* pHeli, void* pOtherPhInst, const float* pNormal,
                 const float* pWorldPos, int nMyComponent, int nOtherComponent,
                 int nMaterialId, const float* pImpulse);                                // 0x008BCAF0
    static void __cdecl ProcessQueuedRotorCollisions(int nTimeSlice);                    // 0x008BCD40
    void     ProcessWeapons(bool bFirePrimary, bool bFireSecondary);                     // 0x008BCF60
    static int __fastcall PoolGetIndexThunk(void* pPool, void* /*edx*/, void* pItem);    // 0x008BD5E0
    void*    CreateNetObject(int a2, int a3, char a4, char a5, int a6);                  // 0x008BD5F0
    void     ProcessDriverInputs(CPed* pDriver);                                         // 0x008BD640
    void     ProcessCollisions(void** ppContacts, void* pThisPhInst, int nUnused, int nCount); // 0x008BDEE0
    int      PreRender();                                                                // 0x008BE090
    static int __cdecl UpdatePoliceHelis();                                              // 0x008BE200
    static int __fastcall VehiclePoolFree(void* pPool, void* /*edx*/, void* pItem);      // 0x008BE6D0
    CHeli*   ScalarDeletingDestructor(uint8_t flags);                                    // 0x008BE700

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
};

static_assert(offsetof(CHeli, m_nHeliFlags)                    == 0x1F00, "CHeli::m_nHeliFlags offset mismatch");
static_assert(offsetof(CHeli, m_fYawControl)                   == 0x1F04, "CHeli::m_fYawControl offset mismatch");
static_assert(offsetof(CHeli, m_fPitchControl)                 == 0x1F08, "CHeli::m_fPitchControl offset mismatch");
static_assert(offsetof(CHeli, m_fRollControl)                  == 0x1F0C, "CHeli::m_fRollControl offset mismatch");
static_assert(offsetof(CHeli, m_fThrottleControl)              == 0x1F10, "CHeli::m_fThrottleControl offset mismatch");
static_assert(offsetof(CHeli, m_fKbPitchAccum)                 == 0x1F14, "CHeli::m_fKbPitchAccum offset mismatch");
static_assert(offsetof(CHeli, m_fKbRollAccum)                  == 0x1F18, "CHeli::m_fKbRollAccum offset mismatch");
static_assert(offsetof(CHeli, m_nLastKbPitchTimeMs)            == 0x1F1C, "CHeli::m_nLastKbPitchTimeMs offset mismatch");
static_assert(offsetof(CHeli, m_nLastKbRollTimeMs)             == 0x1F20, "CHeli::m_nLastKbRollTimeMs offset mismatch");
static_assert(offsetof(CHeli, m_fMainRotorSpeed)               == 0x1F24, "CHeli::m_fMainRotorSpeed offset mismatch");
static_assert(offsetof(CHeli, m_fMainRotorAngle)               == 0x1F28, "CHeli::m_fMainRotorAngle offset mismatch");
static_assert(offsetof(CHeli, m_fTailRotorAngle)               == 0x1F2C, "CHeli::m_fTailRotorAngle offset mismatch");
static_assert(offsetof(CHeli, m_vTailRotorOffset)              == 0x1F30, "CHeli::m_vTailRotorOffset offset mismatch");
static_assert(offsetof(CHeli, m_nMainRotorChildIdx)            == 0x1F40, "CHeli::m_nMainRotorChildIdx offset mismatch");
static_assert(offsetof(CHeli, m_nTailRotorChildIdx)            == 0x1F41, "CHeli::m_nTailRotorChildIdx offset mismatch");
static_assert(offsetof(CHeli, m_nTailBoomGroupIdx)             == 0x1F42, "CHeli::m_nTailBoomGroupIdx offset mismatch");
static_assert(offsetof(CHeli, m_fMainRotorHealth)              == 0x1F44, "CHeli::m_fMainRotorHealth offset mismatch");
static_assert(offsetof(CHeli, m_fTailRotorHealth)              == 0x1F48, "CHeli::m_fTailRotorHealth offset mismatch");
static_assert(offsetof(CHeli, m_fTailBoomHealth)               == 0x1F4C, "CHeli::m_fTailBoomHealth offset mismatch");
static_assert(offsetof(CHeli, m_fUnk1F50)                      == 0x1F50, "CHeli::m_fUnk1F50 offset mismatch");
static_assert(offsetof(CHeli, m_nUnk1F54)                      == 0x1F54, "CHeli::m_nUnk1F54 offset mismatch");
static_assert(offsetof(CHeli, m_nNumRappelPeds)                == 0x1F55, "CHeli::m_nNumRappelPeds offset mismatch");
static_assert(offsetof(CHeli, m_nUnk1F56)                      == 0x1F56, "CHeli::m_nUnk1F56 offset mismatch");
static_assert(offsetof(CHeli, m_nTargetPlayerIndex)            == 0x1F5A, "CHeli::m_nTargetPlayerIndex offset mismatch");
static_assert(offsetof(CHeli, m_nPoliceHeliSlot)               == 0x1F5B, "CHeli::m_nPoliceHeliSlot offset mismatch");
static_assert(offsetof(CHeli, m_afSearchlightHistoryX)         == 0x1F5C, "CHeli::m_afSearchlightHistoryX offset mismatch");
static_assert(offsetof(CHeli, m_afSearchlightHistoryY)         == 0x1F74, "CHeli::m_afSearchlightHistoryY offset mismatch");
static_assert(offsetof(CHeli, m_afSearchlightHistoryZ)         == 0x1F8C, "CHeli::m_afSearchlightHistoryZ offset mismatch");
static_assert(offsetof(CHeli, m_nSearchlightLastSampleMs)      == 0x1FA4, "CHeli::m_nSearchlightLastSampleMs offset mismatch");
static_assert(offsetof(CHeli, m_fSearchlightTargetX)           == 0x1FA8, "CHeli::m_fSearchlightTargetX offset mismatch");
static_assert(offsetof(CHeli, m_fSearchlightTargetY)           == 0x1FAC, "CHeli::m_fSearchlightTargetY offset mismatch");
static_assert(offsetof(CHeli, m_fSearchlightTargetZ)           == 0x1FB0, "CHeli::m_fSearchlightTargetZ offset mismatch");
static_assert(offsetof(CHeli, m_fSearchlightIntensity)         == 0x1FB4, "CHeli::m_fSearchlightIntensity offset mismatch");
static_assert(offsetof(CHeli, m_fWeaponSpinUp)                 == 0x1FB8, "CHeli::m_fWeaponSpinUp offset mismatch");
static_assert(offsetof(CHeli, m_bSearchlightOn)                == 0x1FBC, "CHeli::m_bSearchlightOn offset mismatch");
static_assert(offsetof(CHeli, m_bTailBoomBreakEffectTriggered) == 0x1FBD, "CHeli::m_bTailBoomBreakEffectTriggered offset mismatch");
static_assert(offsetof(CHeli, m_fUnk1FC0)                      == 0x1FC0, "CHeli::m_fUnk1FC0 offset mismatch");
static_assert(offsetof(CHeli, m_fCurrentHeading)               == 0x1FC4, "CHeli::m_fCurrentHeading offset mismatch");
static_assert(offsetof(CHeli, m_fCurrentPitch)                 == 0x1FC8, "CHeli::m_fCurrentPitch offset mismatch");
static_assert(offsetof(CHeli, m_searchlightNoise)              == 0x1FD0, "CHeli::m_searchlightNoise offset mismatch");
static_assert(offsetof(CHeli, m_pLeaderHeli)                   == 0x2070, "CHeli::m_pLeaderHeli offset mismatch");
static_assert(offsetof(CHeli, m_pPrimaryWeapon)                == 0x2074, "CHeli::m_pPrimaryWeapon offset mismatch");
static_assert(offsetof(CHeli, m_nWeaponBarrelIndex)            == 0x2078, "CHeli::m_nWeaponBarrelIndex offset mismatch");
static_assert(offsetof(CHeli, m_nSearchlightProbeHandle)       == 0x207C, "CHeli::m_nSearchlightProbeHandle offset mismatch");
static_assert(offsetof(CHeli, m_bSearchlightBlocked)           == 0x2080, "CHeli::m_bSearchlightBlocked offset mismatch");
static_assert(offsetof(CHeli, m_vSearchlightHitPos)            == 0x2090, "CHeli::m_vSearchlightHitPos offset mismatch");
static_assert(offsetof(CHeli, m_pSearchlightTarget)            == 0x20A0, "CHeli::m_pSearchlightTarget offset mismatch");
static_assert(offsetof(CHeli, m_vWeaponAimPoint)               == 0x20B0, "CHeli::m_vWeaponAimPoint offset mismatch");
static_assert(offsetof(CHeli, m_bMouseControlActive)           == 0x20C0, "CHeli::m_bMouseControlActive offset mismatch");
static_assert(sizeof(CHeli)                                    == 0x20D0, "CHeli sizeof mismatch");

namespace CHeliAux
{
    float* __fastcall InitConeArea(float* pSelf, void* /*edx*/, float cosAngle, const float* pVecA, const float* pVecB); // 0x008BE730
    float* __stdcall  CopyVec3WithW(float* pDst, const float* pSrc, float w);                                             // 0x008BE7A0
    int    __cdecl    UseLightsInAreaDC_GetSize();                                                                        // 0x008BE7C0
    int    __cdecl    UseLightsInAreaDC_GetType();                                                                        // 0x008BE7D0
    float* __fastcall UseLightsInAreaDC_Ctor(float* pSelf, void* /*edx*/, const float* pArea, int a3, int a4, char a5);   // 0x008BE7E0

    void InjectHooks();
} // namespace CHeliAux
