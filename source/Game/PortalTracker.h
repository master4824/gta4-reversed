#pragma once
#include "StdInc.h"
#include "Core/Hook.h"
#include "Core/Log.h"
#include "Game/Scanners.h" // ScanVec4, ScanMat34

class CEntity;
class CInteriorInst;

// ============================================================================
// CPortalTracker
// VTable 0x00DA602C:
//   slot[0] (+0x00): 0x00B2A8D0 (ScalarDeletingDtor)
//   slot[1] (+0x04): 0x00B2A9D0 (Update)
//   slot[2] (+0x08): 0x00B29760 (ScanUntilProbeTrue)
//   slot[3] (+0x0C): 0x00B296D0 (SetOwner)
//   slot[4] (+0x10): 0x004D7030 (IsVisTracker -> returns false)
// ============================================================================
class CPortalTracker
{
public:
    uintptr_t      m_vftable;            // +0x00
    uint32_t       _pad04[3];            // +0x04
    ScanVec4       m_vecOldPos;          // +0x10
    ScanVec4       m_vecCurPos;          // +0x20
    CInteriorInst* m_pInteriorInst;      // +0x30
    CEntity*       m_pOwner;             // +0x34
    int32_t        m_nRoomIdx;           // +0x38
    uint8_t        m_bInitialized;       // +0x3C
    uint8_t        m_bSkipUpdate;        // +0x3D
    uint8_t        m_bForceRescan;       // +0x3E
    uint8_t        m_bUnk3F;             // +0x3F
    CInteriorInst* m_pSecondaryInterior; // +0x40
    uint8_t        m_bInActiveList;      // +0x44
    uint8_t        m_bLoadCollisions;    // +0x45
    uint8_t        m_bProbed;            // +0x46
    uint8_t        m_bForceRescan2;      // +0x47

    // Ctor / Dtor
    CPortalTracker* Ctor();                            // 0x00B29670
    void            Dtor();                            // 0x00B2A080

    // Non-virtual *_Impl (vtable slotları için)
    CPortalTracker* ScalarDeletingDtor_Impl(uint8_t flags);               // 0x00B2A8D0 (slot 0)
    void            Update_Impl(const ScanVec4* newPos, uint8_t bForce);  // 0x00B2A9D0 (slot 1)
    uint32_t        ScanUntilProbeTrue_Impl(float probeDist, int32_t hintRoom); // 0x00B29760 (slot 2)
    void            SetOwner_Impl(CEntity* owner);                        // 0x00B296D0 (slot 3)

    // Üye fonksiyonlar
    void    SetInteriorAndRoom(CInteriorInst* interior, int32_t roomIdx); // 0x00B29730
    uint8_t CheckRemoveFromWorld();                                       // 0x00B29DE0
    void    SetInteriorAndRegister(CInteriorInst* interior, int32_t roomIdx); // 0x00B29F70
    void    MoveToNewLocation(CInteriorInst* interior, int32_t roomIdx);  // 0x00B2A0E0
    uint8_t Teleport(int32_t interiorHash, int32_t roomIdx, const ScanVec4* pos); // 0x00B2A1B0
    void    DetermineInteriorAndRoom(int32_t filterInterior, uint8_t bUseFlag);   // 0x00B2A2E0
    void    TryEnterInterior(CInteriorInst* interior);                    // 0x00B2A840
    void    SetLoadCollisions(uint8_t enable);                            // 0x00B2A8F0
    void    FallbackToExterior();                                         // 0x00B2A980

    // Statik / global yardımcılar
    static void*   __cdecl AddToInteriorList(CInteriorInst* interior);    // 0x00B29620
    static uint8_t __cdecl ActivateInteriorCallback(CEntity* entity);     // 0x00B29DA0
    static uint8_t __cdecl AddToActiveList(CPortalTracker* tracker);      // 0x00B29E50
    static void    __cdecl ResetGlobalInteriorState();                    // 0x00B29FA0
    static void    __cdecl UpdateGlobalInteriorState();                   // 0x00B29FE0
    static void    __cdecl OnInteriorDestroyed(CInteriorInst* interior);  // 0x00B2A050
    static void    __cdecl ResetGlobalInteriorStateThunk();               // 0x00B2A0D0
    static void    __cdecl ActivateInteriorsNearPos(const float* pos);    // 0x00B2A270
    static void    __cdecl DetermineInteriorForEntity(CEntity* entity, int32_t param, CInteriorInst** outInterior); // 0x00B2A470
    static void    __cdecl RemoveFromActiveList(CPortalTracker* tracker); // 0x00B2A590
};
VALIDATE_SIZE(CPortalTracker, 0x48);
VALIDATE_OFFSET(CPortalTracker, m_vecOldPos, 0x10);
VALIDATE_OFFSET(CPortalTracker, m_vecCurPos, 0x20);
VALIDATE_OFFSET(CPortalTracker, m_pInteriorInst, 0x30);
VALIDATE_OFFSET(CPortalTracker, m_pOwner, 0x34);
VALIDATE_OFFSET(CPortalTracker, m_nRoomIdx, 0x38);
VALIDATE_OFFSET(CPortalTracker, m_bInitialized, 0x3C);
VALIDATE_OFFSET(CPortalTracker, m_pSecondaryInterior, 0x40);
VALIDATE_OFFSET(CPortalTracker, m_bInActiveList, 0x44);
VALIDATE_OFFSET(CPortalTracker, m_bLoadCollisions, 0x45);
VALIDATE_OFFSET(CPortalTracker, m_bProbed, 0x46);
VALIDATE_OFFSET(CPortalTracker, m_bForceRescan2, 0x47);

// ============================================================================
// CPortalVisTracker
// VTable 0x00DA6044:
//   slot[0] (+0x00): 0x00B2B1B0
//   slot[1] (+0x04): 0x00B2B1D0
//   slot[2] (+0x08): 0x00B29F00 (ScanUntilProbeTrue)
//   slot[3] (+0x0C): 0x00AAAF20 (nullsub_8)
//   slot[4] (+0x10): 0x00CFAEE0 (IsVisTracker -> returns true)
// ============================================================================
class CPortalVisTracker : public CPortalTracker
{
public:
    uint32_t _pad48[2];       // +0x48
    void*    m_pCamera;       // +0x50
    float    m_fFovAngleX1;   // +0x54
    float    m_fNegFovAngleX1;// +0x58
    float    m_fFovAngleY1;   // +0x5C
    float    m_fNegFovAngleY1;// +0x60
    float    m_fNegFovAngleX2;// +0x64
    float    m_fFovAngleX2;   // +0x68
    float    m_fNegFovAngleY2;// +0x6C
    float    m_fFovAngleY2;   // +0x70
    uint8_t  m_bUnk74;        // +0x74
    uint8_t  m_bUnk75;        // +0x75
    uint8_t  m_bSkipEntityCopy;// +0x76
    uint8_t  _pad77;          // +0x77
    uint32_t m_nUnk78;        // +0x78
    uint32_t m_nUnk7C;        // +0x7C
    ScanMat34 m_matCamera;     // +0x80
    uint32_t m_nUnkC0;        // +0xC0

    CPortalVisTracker* Ctor();                                                     // 0x00B2A5B0
    void               Dtor();                                                     // 0x00B2A5E0
    uint32_t           ScanUntilProbeTrue_Impl(float probeDist, int32_t hintRoom); // 0x00B29F00 (slot 2)
    void               UpdateFromCamera(const void* camera);                       // 0x00B2A5F0
    void               UpdateFromEntity(CEntity* entity, const ScanVec4* pos);     // 0x00B2A760
};
VALIDATE_SIZE(CPortalVisTracker, 0xC4);
VALIDATE_OFFSET(CPortalVisTracker, m_pCamera, 0x50);
VALIDATE_OFFSET(CPortalVisTracker, m_fFovAngleX1, 0x54);
VALIDATE_OFFSET(CPortalVisTracker, m_bUnk74, 0x74);
VALIDATE_OFFSET(CPortalVisTracker, m_bUnk75, 0x75);
VALIDATE_OFFSET(CPortalVisTracker, m_bSkipEntityCopy, 0x76);
VALIDATE_OFFSET(CPortalVisTracker, m_matCamera, 0x80);
VALIDATE_OFFSET(CPortalVisTracker, m_nUnkC0, 0xC0);

namespace PortalTracker
{
    void InstallHooks();
}
