#pragma once
#include "StdInc.h"
#include "Core/Hook.h"
#include "Core/Log.h"

class CEntity;
class CPed;
class CVehicle;
struct C2dEffect;

struct ScanVec3
{
    float x, y, z;
};

struct ScanVec4
{
    float x, y, z, w;
};

struct ScanMat34
{
    ScanVec4 right;
    ScanVec4 up;
    ScanVec4 at;
    ScanVec4 pos;
};

// ============================================================================
// Temel Tarama Zamanlayıcıları (PedGridEntry / ScanTimer)
// ============================================================================
struct CScanTimer
{
    int32_t m_nSlot;   // +0x00 (-1 veya frame % period hedefi)
    int32_t m_nType;   // +0x04 (dword_12300E0 indeks tipi)
    uint8_t m_bActive; // +0x08
    uint8_t _pad09[3]; // +0x09

    void DestructThunk(); // 0x00A50EF0
};
VALIDATE_SIZE(CScanTimer, 0x0C);
VALIDATE_OFFSET(CScanTimer, m_nSlot, 0x00);
VALIDATE_OFFSET(CScanTimer, m_nType, 0x04);
VALIDATE_OFFSET(CScanTimer, m_bActive, 0x08);

struct CScanTimerEx : public CScanTimer
{
    uint32_t m_nStartTime;    // +0x0C
    int32_t  m_nDuration;     // +0x10
    uint8_t  m_bTimerRunning; // +0x14
    uint8_t  m_bTimerReset;   // +0x15
    uint8_t  _pad16[2];       // +0x16
};
VALIDATE_SIZE(CScanTimerEx, 0x18);
VALIDATE_OFFSET(CScanTimerEx, m_nStartTime, 0x0C);
VALIDATE_OFFSET(CScanTimerEx, m_nDuration, 0x10);
VALIDATE_OFFSET(CScanTimerEx, m_bTimerRunning, 0x14);
VALIDATE_OFFSET(CScanTimerEx, m_bTimerReset, 0x15);

// ============================================================================
// CEntityScanner / CVehicleScanner / CPedScanner
// VTable:
//   CEntityScanner  0x00D8B794: [0]=0x00A54500, [1]=0x00A56DD0
//   CVehicleScanner 0x00D8B7A0: [0]=0x00A54520, [1]=0x00A56DD0
//   CPedScanner     0x00D8B7AC: [0]=0x00A54540, [1]=0x00A56DD0
// ============================================================================
class CEntityScanner
{
public:
    uintptr_t  m_vftable;        // +0x00
    CScanTimer m_timer;          // +0x04
    uint32_t   m_nUnk10;         // +0x10
    int32_t    m_nScanLimit;     // +0x14 (type==5 ? 48 : 16)
    CEntity*   m_apEntities[16]; // +0x18
    CEntity*   m_pClosestEntity; // +0x58

    CEntityScanner* Ctor(int32_t scanType); // 0x00A50CA0
    void            Dtor();                 // 0x00A52900
    void            Clear();                // 0x00A50D10
    CEntity*        GetClosestEntity();     // 0x00A50EE0
};
VALIDATE_SIZE(CEntityScanner, 0x5C);
VALIDATE_OFFSET(CEntityScanner, m_timer, 0x04);
VALIDATE_OFFSET(CEntityScanner, m_nUnk10, 0x10);
VALIDATE_OFFSET(CEntityScanner, m_nScanLimit, 0x14);
VALIDATE_OFFSET(CEntityScanner, m_apEntities, 0x18);
VALIDATE_OFFSET(CEntityScanner, m_pClosestEntity, 0x58);

class CVehicleScanner : public CEntityScanner
{
public:
    CVehicleScanner* Ctor(); // 0x00A52920
    void             Dtor(); // 0x00A52940
};
VALIDATE_SIZE(CVehicleScanner, 0x5C);

class CPedScanner : public CEntityScanner
{
public:
    CPedScanner* Ctor(); // 0x00A52960
    void         Dtor(); // 0x00A52980
};
VALIDATE_SIZE(CPedScanner, 0x5C);

// Tarama Callback Bağlamı (0x00A52090 & 0x00A50D50)
struct CEntityScanContext
{
    CEntityScanner* m_pScanner;       // +0x00
    CEntity*        m_pIgnoreEntity;  // +0x04
    float           m_afDistSq[16];   // +0x08
    int32_t         m_nCount;         // +0x48
    uint8_t         m_bSkipDeadPeds;  // +0x4C
    uint8_t         _pad4D[3];        // +0x4D
    float           m_vecOrigin[3];   // +0x50
    float           _pad5C;           // +0x5C
    float           m_fMaxDistSq;     // +0x60

    CEntityScanContext* Ctor(CEntityScanner* scanner, const float* origin, CEntity* ignoreEnt, uint8_t skipDeadPeds, float maxDistSq); // 0x00A52090
    static uint8_t __cdecl ScanCallback(CEntity* entity, CEntityScanContext* ctx); // 0x00A50D50
};
VALIDATE_SIZE(CEntityScanContext, 0x64);
VALIDATE_OFFSET(CEntityScanContext, m_afDistSq, 0x08);
VALIDATE_OFFSET(CEntityScanContext, m_nCount, 0x48);
VALIDATE_OFFSET(CEntityScanContext, m_bSkipDeadPeds, 0x4C);
VALIDATE_OFFSET(CEntityScanContext, m_vecOrigin, 0x50);
VALIDATE_OFFSET(CEntityScanContext, m_fMaxDistSq, 0x60);

// ============================================================================
// Alt Tarayıcılar (CEventScanner bileşenleri)
// ============================================================================
class CAttractorScanner : public CScanTimer
{
public:
    uint8_t    m_bUnk0C;          // +0x0C
    uint8_t    _pad0D[3];         // +0x0D
    uint32_t   m_nUnk10;          // +0x10
    uint32_t   m_nUnk14;          // +0x14
    uint8_t    m_bUnk18;          // +0x18
    uint8_t    m_bUnk19;          // +0x19
    uint8_t    _pad1A[2];         // +0x1A
    uint32_t   m_nUnk1C;          // +0x1C
    uint32_t   m_nUnk20;          // +0x20
    CEntity*   m_apEntities[9];   // +0x24
    C2dEffect* m_apAttractors[9]; // +0x48
    float      m_afDistSq[9];     // +0x6C

    CAttractorScanner* Ctor();                                                           // 0x00A529A0
    void               Clear();                                                          // 0x00A50F00
    void               GetClosestAttractor(C2dEffect** outEffect, CEntity** outEntity);  // 0x00A50F50
    void               ConsiderAttractor(C2dEffect* effect, CEntity* entity, CPed* ped); // 0x00A529D0
    static CPed* __cdecl FindClosestPedForAttractor(const float* effectPos);             // 0x00A52BA0
};
VALIDATE_SIZE(CAttractorScanner, 0x90);
VALIDATE_OFFSET(CAttractorScanner, m_apEntities, 0x24);
VALIDATE_OFFSET(CAttractorScanner, m_apAttractors, 0x48);
VALIDATE_OFFSET(CAttractorScanner, m_afDistSq, 0x6C);

class CAcquaintancePedScanner : public CScanTimerEx
{
public:
    uint8_t m_bScanAlways;  // +0x18
    uint8_t m_bScanInCar;   // +0x19
    uint8_t m_bScanSpecial; // +0x1A
    uint8_t _pad1B;         // +0x1B

    bool CanPedScan(CPed* ped); // 0x00A51080
    static bool __stdcall CreateAcquaintanceEvent(CPed* ped, int32_t relType, CEntity* target); // 0x00A53460
};
VALIDATE_SIZE(CAcquaintancePedScanner, 0x1C);
VALIDATE_OFFSET(CAcquaintancePedScanner, m_bScanAlways, 0x18);

class CVehiclePotentialCollisionScanner : public CScanTimerEx
{
public:
    void Scan(CPed* ped, CEntity** vehicles, int32_t maxCount); // 0x00A53010
};
VALIDATE_SIZE(CVehiclePotentialCollisionScanner, 0x18);

class CPedPotentialCollisionScanner : public CScanTimerEx
{
public:
    void Scan(CPed* ped, int32_t enabled); // 0x00A52D40
};
VALIDATE_SIZE(CPedPotentialCollisionScanner, 0x18);

class CNearbyFireScanner : public CScanTimerEx
{
public:
    void Scan(CPed* ped); // 0x00A53690
};
VALIDATE_SIZE(CNearbyFireScanner, 0x18);

class CPedGroupLeaderScanner : public CScanTimerEx
{
public:
    void Scan(CPed* ped); // 0x00A51380
};
VALIDATE_SIZE(CPedGroupLeaderScanner, 0x18);

class CPlayerProximityScanner : public CScanTimer
{
public:
    void Scan(CPed* ped); // 0x00A51D50
};
VALIDATE_SIZE(CPlayerProximityScanner, 0x0C);

class CGangTerritoryScanner
{
public:
    float    m_fTimeInRange; // +0x00
    CEntity* m_pTargetPed;   // +0x04

    CGangTerritoryScanner* Ctor();                                     // 0x00A51EF0
    void                   Dtor();                                     // 0x00A51F10
    void                   FindTarget(CPed* ped, uint8_t* outAlerted); // 0x00A51F30
    void                   Scan(CPed* ped);                            // 0x00A53BC0
};
VALIDATE_SIZE(CGangTerritoryScanner, 0x08);
VALIDATE_OFFSET(CGangTerritoryScanner, m_fTimeInRange, 0x00);
VALIDATE_OFFSET(CGangTerritoryScanner, m_pTargetPed, 0x04);

// ============================================================================
// CEventScanner
// VTable 0x00D8B7B8:
//   [0]=0x00A558D0, [1]=0x00AAAF20 (nullsub_8), [2]=0x00AAAF20, [3]=0x00A6DD80
// ============================================================================
class CEventScanner
{
public:
    uintptr_t                         m_vftable;                 // +0x00
    uint32_t                          m_nLastScanTime;           // +0x04
    uint32_t                          m_nUnk08;                  // +0x08
    CVehiclePotentialCollisionScanner m_vehicleCollisionScanner; // +0x0C
    CPedPotentialCollisionScanner     m_pedCollisionScanner;     // +0x24
    CAttractorScanner                 m_attractorScanner;        // +0x3C
    CAcquaintancePedScanner           m_acquaintanceScanner;     // +0xCC
    CNearbyFireScanner                m_fireScanner;             // +0xE8
    CPedGroupLeaderScanner            m_groupLeaderScanner;      // +0x100
    CPlayerProximityScanner           m_proximityScanner;        // +0x118
    CGangTerritoryScanner             m_gangTerritoryScanner;    // +0x124

    CEventScanner* Ctor();                                         // 0x00A53980
    void           Dtor();                                         // 0x00A53AD0
    uint8_t        ScanVehiclePotentialCollision(CPed* ped, int32_t skipFlag); // 0x00A53B70
};
VALIDATE_SIZE(CEventScanner, 0x12C);
VALIDATE_OFFSET(CEventScanner, m_nLastScanTime, 0x04);
VALIDATE_OFFSET(CEventScanner, m_vehicleCollisionScanner, 0x0C);
VALIDATE_OFFSET(CEventScanner, m_pedCollisionScanner, 0x24);
VALIDATE_OFFSET(CEventScanner, m_attractorScanner, 0x3C);
VALIDATE_OFFSET(CEventScanner, m_acquaintanceScanner, 0xCC);
VALIDATE_OFFSET(CEventScanner, m_fireScanner, 0xE8);
VALIDATE_OFFSET(CEventScanner, m_groupLeaderScanner, 0x100);
VALIDATE_OFFSET(CEventScanner, m_proximityScanner, 0x118);
VALIDATE_OFFSET(CEventScanner, m_gangTerritoryScanner, 0x124);

// ============================================================================
// Yardımcı Tarayıcı Sınıfları (Aynı .text bloğunda yer alanlar)
// ============================================================================
struct CPedHealthMonitor
{
    uint8_t  m_nCurFlag00;        // +0x00
    uint8_t  m_nPrevFlag00;       // +0x01
    uint8_t  _pad02[14];          // +0x02
    uint8_t  m_nCurHealth;        // +0x10
    uint8_t  m_nPrevHealth;       // +0x11
    uint16_t m_nCurVehHealth;     // +0x12
    uint16_t m_nPrevVehHealth;    // +0x14

    void Scan(CPed* ped); // 0x00A51160
};
VALIDATE_OFFSET(CPedHealthMonitor, m_nCurHealth, 0x10);
VALIDATE_OFFSET(CPedHealthMonitor, m_nCurVehHealth, 0x12);
VALIDATE_OFFSET(CPedHealthMonitor, m_nPrevVehHealth, 0x14);

struct CPedStuckInAirScanner
{
    ScanVec4 m_vecLastPos;  // +0x00
    float    m_fStuckTimer; // +0x10
    uint16_t m_bIsStuck;    // +0x14
    uint8_t  m_nSkipFrames; // +0x16
    uint8_t  _pad17;        // +0x17

    uint8_t Scan(CPed* ped, void* eventGroup); // 0x00A52620
};
VALIDATE_SIZE(CPedStuckInAirScanner, 0x18);
VALIDATE_OFFSET(CPedStuckInAirScanner, m_fStuckTimer, 0x10);
VALIDATE_OFFSET(CPedStuckInAirScanner, m_bIsStuck, 0x14);
VALIDATE_OFFSET(CPedStuckInAirScanner, m_nSkipFrames, 0x16);

struct CInterestingEntitySlot
{
    uint32_t m_nType;      // +0x00
    uint32_t m_nTimestamp; // +0x04
    CEntity* m_pEntity;    // +0x08
    uint8_t  m_bInView;    // +0x0C
    uint8_t  _pad0D[3];    // +0x0D
};
VALIDATE_SIZE(CInterestingEntitySlot, 0x10);

class CInterestingEntities
{
public:
    CInterestingEntitySlot m_aSlots[16];          // +0x000
    uint8_t                m_anPriorities[31];    // +0x100
    uint8_t                _pad11F;               // +0x11F
    uint16_t               m_anDurations[31];     // +0x120
    uint16_t               _pad15E;               // +0x15E
    uint32_t               m_anCooldownEnd[31];   // +0x160
    uint8_t                m_nFlags;              // +0x1DC
    uint8_t                _pad1DD[3];            // +0x1DD
    uint32_t               m_nLastFrameUpdated;   // +0x1E0
    uint32_t               m_nUnk1E4;             // +0x1E4
    float                  m_fRadius;             // +0x1E8
    uint32_t               _pad1EC;               // +0x1EC
    ScanVec4               m_vecCenter;           // +0x1F0
    ScanVec4               m_vecForward;          // +0x200
    int8_t                 m_nCurrentSlot;        // +0x210
    uint8_t                _pad211[3];            // +0x211

    CInterestingEntities*   Init();                                      // 0x00A52110
    CInterestingEntitySlot* GetBestSlot(uint8_t bRequireVisible);        // 0x00A52390
    void                    ClearSlot(CInterestingEntitySlot* slot);     // 0x00A52480
    void                    UpdateVisibility();                          // 0x00A524E0
    void                    AddEntity(int32_t type, CEntity* entity);    // 0x00A53E40
};
VALIDATE_SIZE(CInterestingEntities, 0x214);
VALIDATE_OFFSET(CInterestingEntities, m_anPriorities, 0x100);
VALIDATE_OFFSET(CInterestingEntities, m_anDurations, 0x120);
VALIDATE_OFFSET(CInterestingEntities, m_anCooldownEnd, 0x160);
VALIDATE_OFFSET(CInterestingEntities, m_nFlags, 0x1DC);
VALIDATE_OFFSET(CInterestingEntities, m_nLastFrameUpdated, 0x1E0);
VALIDATE_OFFSET(CInterestingEntities, m_fRadius, 0x1E8);
VALIDATE_OFFSET(CInterestingEntities, m_vecCenter, 0x1F0);
VALIDATE_OFFSET(CInterestingEntities, m_vecForward, 0x200);
VALIDATE_OFFSET(CInterestingEntities, m_nCurrentSlot, 0x210);

struct CEventAcquaintancePedHateBadlyLit
{
    uint8_t  m_base[0x1C]; // +0x00
    int32_t  m_nTime;      // +0x1C
    ScanVec4 m_vecPos;     // +0x20

    CEventAcquaintancePedHateBadlyLit* Ctor(CEntity* target, int32_t time, const float* pos); // 0x00A525B0
};
VALIDATE_SIZE(CEventAcquaintancePedHateBadlyLit, 0x30);
VALIDATE_OFFSET(CEventAcquaintancePedHateBadlyLit, m_nTime, 0x1C);
VALIDATE_OFFSET(CEventAcquaintancePedHateBadlyLit, m_vecPos, 0x20);

namespace Scanners
{
    uint8_t __cdecl IsEntityPedFlag219Set(CEntity* entity);                               // 0x00A512C0
    int32_t __cdecl CheckBoundFloatThreshold1(bool* outFlag, void* obj);                  // 0x00A51300
    int32_t __cdecl CheckBoundFloatThreshold2(bool* outFlag, void* obj, uint8_t flag);    // 0x00A51330
    uint8_t __fastcall HasAnyBitmaskAtB44(void* self, void* /*edx*/, int32_t index);                     // 0x00A52560

    void InstallHooks();
}
