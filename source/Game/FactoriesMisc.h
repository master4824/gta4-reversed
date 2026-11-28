#pragma once

#include <cstdint>

class CEntity;
class CPed;
class CVehicle;

// ============================================================================
// CPedDamageResponse (VTable: 0x00D92E88, 1 slot)
// ============================================================================
class CPedDamageResponse
{
public:
    virtual ~CPedDamageResponse(); // slot[0] (+0x00) -> 0x00AB9450

    CPedDamageResponse* ScalarDeletingDestructor_Impl(uint8 flags); // 0x00AB9450

    static void InjectHooks();
};
VALIDATE_SIZE(CPedDamageResponse, 0x04);

// ============================================================================
// CTargettingEntry (+0x20..+0x21F in CTargetting, 8 x 0x40 bytes)
// ============================================================================
struct CTargettingEntry
{
    float   m_vecPos[4];      // +0x00
    uint8   m_pad10[0x04];    // +0x10
    void*   m_pTargetPed;     // +0x14
    uint8   m_pad18[0x0C];    // +0x18
    float   m_fUnk24;         // +0x24
    uint32  m_nStateFlags;    // +0x28 (bits 0..2: targetting state)
    uint8   m_nFlags2C;       // +0x2C (bit 0: close range / flag)
    uint8   m_bNeedsUpdate;   // +0x2D
    uint8   m_pad2E[0x02];    // +0x2E
    float   m_fTimer;         // +0x30
    uint8   m_pad34[0x0C];    // +0x34
};
VALIDATE_SIZE(CTargettingEntry, 0x40);
VALIDATE_OFFSET(CTargettingEntry, m_pTargetPed,   0x14);
VALIDATE_OFFSET(CTargettingEntry, m_fUnk24,       0x24);
VALIDATE_OFFSET(CTargettingEntry, m_nStateFlags,  0x28);
VALIDATE_OFFSET(CTargettingEntry, m_nFlags2C,     0x2C);
VALIDATE_OFFSET(CTargettingEntry, m_bNeedsUpdate, 0x2D);
VALIDATE_OFFSET(CTargettingEntry, m_fTimer,       0x30);

// ============================================================================
// CTargetting (VTable: 0x00DC57E4, Size: 0x240, 14 slots)
// ============================================================================
class CTargetting
{
public:
    uint8            m_pad04[0x0C];        // +0x04
    uint8            m_gridEntry[0x10];    // +0x10
    CTargettingEntry m_entries[8];         // +0x20..+0x21F
    uint8            m_nUnk220;            // +0x220
    uint8            m_pad221[0x03];       // +0x221
    float            m_fUnk224;            // +0x224
    int16            m_nUnk228;            // +0x228
    uint8            m_pad22A[0x02];       // +0x22A
    float            m_fUnk22C;            // +0x22C
    float            m_fUnk230;            // +0x230
    int16            m_nCurrentSlot;       // +0x234
    uint8            m_pad236[0x02];       // +0x236
    void*            m_pUnkEntity238;      // +0x238
    uint8            m_bGridUnregistered;  // +0x23C
    uint8            m_pad23D[0x03];       // +0x23D

public:
    // --- VTable Slots (0x00DC57E4) ---
    virtual ~CTargetting();                                  // slot[ 0] (+0x00) -> 0x00C89FB0
    virtual int32 VFunc01(void* a2, uint8 a3);               // slot[ 1] (+0x04) -> 0x00C89950
    virtual float VFunc02();                                 // slot[ 2] (+0x08) -> 0x00C87A50
    virtual void  VFunc03();                                 // slot[ 3] (+0x0C) -> 0x00401210 (__purecall)
    virtual void  VFunc04();                                 // slot[ 4] (+0x10) -> 0x00401210 (__purecall)
    virtual void  VFunc05(int32 a1);                         // slot[ 5] (+0x14) -> 0x00AAAF20 (nullsub_8)
    virtual void  VFunc06(int32 a1);                         // slot[ 6] (+0x18) -> 0x00AAAF20 (nullsub_8)
    virtual void  VFunc07();                                 // slot[ 7] (+0x1C) -> 0x00401210 (__purecall)
    virtual void  VFunc08();                                 // slot[ 8] (+0x20) -> 0x00401210 (__purecall)
    virtual void  VFunc09();                                 // slot[ 9] (+0x24) -> 0x00401210 (__purecall)
    virtual bool  VFunc10(void* a1);                         // slot[10] (+0x28) -> 0x008B8740
    virtual bool  VFunc11(void* a1, void* a2);               // slot[11] (+0x2C) -> 0x00A6DD80
    virtual float VFunc12(int32 a1, int32 a2);               // slot[12] (+0x30) -> 0x00C87A60
    virtual void  VFunc13();                                 // slot[13] (+0x34) -> 0x00C28820 (nullsub_9)

    // --- Non-virtual Hook Implementations ---
    CTargetting* Constructor();                              // 0x00C879D0
    void         Destructor();                               // 0x00C87A70
    CTargetting* ScalarDeletingDestructor_Impl(uint8 flags); // 0x00C89FB0
    int32        VFunc01_Impl(void* a2, uint8 a3);           // 0x00C89950
    float        VFunc02_Impl();                             // 0x00C87A50
    float        VFunc12_Impl(int32 a1, int32 a2);           // 0x00C87A60

    static void InjectHooks();
};
VALIDATE_SIZE(CTargetting, 0x240);
VALIDATE_OFFSET(CTargetting, m_gridEntry,         0x10);
VALIDATE_OFFSET(CTargetting, m_entries,           0x20);
VALIDATE_OFFSET(CTargetting, m_nCurrentSlot,      0x234);
VALIDATE_OFFSET(CTargetting, m_pUnkEntity238,     0x238);
VALIDATE_OFFSET(CTargetting, m_bGridUnregistered, 0x23C);

// ============================================================================
// CPedTargetting (VTable: 0x00DC5820, Size: 0x270, 14 slots)
// ============================================================================
class CPedTargetting : public CTargetting
{
public:
    void* m_pCallback;          // +0x240
    float m_fUnk244;            // +0x244
    void* m_pUnkEntity248;      // +0x248
    void* m_pOwnerPed;          // +0x24C
    void* m_apTargetVehs[8];    // +0x250..+0x26F

public:
    // --- VTable Overrides (0x00DC5820) ---
    ~CPedTargetting() override;                              // slot[ 0] (+0x00) -> 0x00C8A030
    int32  VFunc01(void* otherPed, uint8 a3) override;       // slot[ 1] (+0x04) -> 0x00C89F20
    float  VFunc02() override;                               // slot[ 2] (+0x08) -> 0x00C888B0
    uint8  VFunc03_Ped(int32 slotIdx, uint8 a3);             // slot[ 3] (+0x0C) -> 0x00C89070
    int32  VFunc04_Ped();                                    // slot[ 4] (+0x10) -> 0x00C88090
    void** VFunc05_Ped(const int32* a2);                     // slot[ 5] (+0x14) -> 0x00C89B50
    void   VFunc06_Ped(int32 slotIdx);                       // slot[ 6] (+0x18) -> 0x00C88630
    bool   VFunc07_Ped(void* otherPed);                      // slot[ 7] (+0x1C) -> 0x00C88100
    bool   VFunc08_Ped(void* otherPed);                      // slot[ 8] (+0x20) -> 0x00C88210
    int32  VFunc09_Ped(int32 a2);                            // slot[ 9] (+0x24) -> 0x00C88560
    bool   VFunc10(void* otherPed) override;                 // slot[10] (+0x28) -> 0x00C88580
    bool   VFunc11(void* ped, void* targetPed) override;     // slot[11] (+0x2C) -> 0x00C885E0
    float  VFunc12(int32 a1, int32 a2) override;             // slot[12] (+0x30) -> 0x00C89AE0
    void   VFunc13() override;                               // slot[13] (+0x34) -> 0x00C87EF0

    // --- Non-virtual Hook Implementations ---
    CPedTargetting* Constructor(void* pOwnerPed);            // 0x00C89000
    void            Destructor();                            // 0x00C87E70
    CPedTargetting* ScalarDeletingDestructor_Impl(uint8 flags); // 0x00C8A030
    void            VFunc01_Ped_Impl(void* otherPed, uint8 a3); // 0x00C89F20
    float           VFunc02_Ped_Impl();                      // 0x00C888B0
    uint8           VFunc03_Impl(int32 slotIdx, uint8 a3);   // 0x00C89070
    int32           VFunc04_Impl();                          // 0x00C88090
    void**          VFunc05_Impl(const int32* a2);           // 0x00C89B50
    void            VFunc06_Impl(int32 slotIdx);             // 0x00C88630
    bool            VFunc07_Impl(void* otherPed);            // 0x00C88100
    bool            VFunc08_Impl(void* otherPed);            // 0x00C88210
    int32           VFunc09_Impl(int32 a2);                  // 0x00C88560
    bool            VFunc10_Ped_Impl(void* otherPed);        // 0x00C88580
    bool            VFunc11_Ped_Impl(void* ped, void* targetPed); // 0x00C885E0
    float           VFunc12_Ped_Impl(int32 a1, int32 a2);    // 0x00C89AE0
    void            VFunc13_Impl();                          // 0x00C87EF0

    static void InjectHooks();
};
VALIDATE_SIZE(CPedTargetting, 0x270);
VALIDATE_OFFSET(CPedTargetting, m_pCallback,     0x240);
VALIDATE_OFFSET(CPedTargetting, m_pUnkEntity248, 0x248);
VALIDATE_OFFSET(CPedTargetting, m_pOwnerPed,     0x24C);
VALIDATE_OFFSET(CPedTargetting, m_apTargetVehs,  0x250);

// ============================================================================
// CWeaponHolsterInfo (VTable: 0x00D7F4EC, 17 slots)
// ============================================================================
class CWeaponHolsterInfo
{
public:
    virtual ~CWeaponHolsterInfo();                           // slot[ 0] (+0x00) -> 0x009A9B90
    virtual int32 VFunc01();                                 // slot[ 1] (+0x04) -> 0x00C8CAC0
    virtual int32 VFunc02(int32 a1);                         // slot[ 2] (+0x08) -> 0x00A1E350
    virtual void  VFunc03(int32 a1);                         // slot[ 3] (+0x0C) -> 0x00AAAF20
    virtual void  VFunc04(int32 a1);                         // slot[ 4] (+0x10) -> 0x00AAAF20
    virtual void  VFunc05(int32 a1);                         // slot[ 5] (+0x14) -> 0x00AAAF20
    virtual bool  VFunc06(void* a1);                         // slot[ 6] (+0x18) -> 0x008B8740
    virtual void  VFunc07(int32 a1);                         // slot[ 7] (+0x1C) -> 0x00AAAF20
    virtual int32 VFunc08();                                 // slot[ 8] (+0x20) -> 0x007BDC00
    virtual int32 VFunc09();                                 // slot[ 9] (+0x24) -> 0x007BDC00
    virtual int32 VFunc10();                                 // slot[10] (+0x28) -> 0x007BDC00
    virtual bool  VFunc11();                                 // slot[11] (+0x2C) -> 0x004D7030
    virtual int32 VFunc12();                                 // slot[12] (+0x30) -> 0x007BDC00
    virtual void  VFunc13(int32 a1);                         // slot[13] (+0x34) -> 0x00AAAF20
    virtual bool  VFunc14();                                 // slot[14] (+0x38) -> 0x004D7030
    virtual int32 VFunc15();                                 // slot[15] (+0x3C) -> 0x004EE420
    virtual int32 VFunc16();                                 // slot[16] (+0x40) -> 0x004EE420

    CWeaponHolsterInfo* Constructor();                       // 0x009A37D0
    void                Destructor();                        // 0x009A37E0
    CWeaponHolsterInfo* ScalarDeletingDestructor_Impl(uint8 flags); // 0x009A9B90
    int32               VFunc01_Impl();                      // 0x00C8CAC0

    static void InjectHooks();
};
VALIDATE_SIZE(CWeaponHolsterInfo, 0x04);

// ============================================================================
// CMissionCleanup (VTable: 0x00D735D8, 2 slots)
// ============================================================================
class CMissionCleanup
{
public:
    virtual ~CMissionCleanup();                              // slot[0] (+0x00) -> 0x00441E30
    virtual int32 VFunc01(void* a1);                         // slot[1] (+0x04) -> 0x009274C0

    CMissionCleanup* Constructor();                          // 0x00926B80
    CMissionCleanup* ScalarDeletingDestructor_Impl(uint8 flags); // 0x00441E30

    static void InjectHooks();
};
VALIDATE_SIZE(CMissionCleanup, 0x04);

// ============================================================================
// CMissionCleanupNY (VTable: 0x00E9ED10, Size: 0x4E64, 2 slots)
// ============================================================================
class CMissionCleanupNY : public CMissionCleanup
{
public:
    ~CMissionCleanupNY() override;                           // slot[0] (+0x00) -> 0x00441E30
    int32 VFunc01(void* a1) override;                        // slot[1] (+0x04) -> 0x00441EB0

    int32 VFunc01_Impl(void* a1);                            // 0x00441EB0

    static void* __cdecl CreateInstance();                   // 0x00441E60
    static void InjectHooks();
};

// ============================================================================
// CPedIntelligenceFactory (VTable: 0x00D72834, 2 slots)
// ============================================================================
class CPedIntelligenceFactory
{
public:
    virtual ~CPedIntelligenceFactory();                      // slot[0] (+0x00) -> 0x00924DC0
    virtual void* Create(void* a1);                          // slot[1] (+0x04) -> 0x00401210 (__purecall)

    CPedIntelligenceFactory* Constructor();                  // 0x00924DA0
    void                     Destructor();                   // 0x00924DB0
    CPedIntelligenceFactory* ScalarDeletingDestructor_Impl(uint8 flags); // 0x00924DC0

    static void InjectHooks();
};
VALIDATE_SIZE(CPedIntelligenceFactory, 0x04);

// ============================================================================
// CPedIntelligenceFactoryNY (VTable: 0x00E9ED1C, 2 slots)
// ============================================================================
class CPedIntelligenceFactoryNY : public CPedIntelligenceFactory
{
public:
    ~CPedIntelligenceFactoryNY() override;                   // slot[0] (+0x00) -> 0x00443B00
    void* Create(void* a1) override;                         // slot[1] (+0x04) -> 0x00443B80

    CPedIntelligenceFactoryNY* Constructor();                // 0x00443AB0
    void                       Destructor();                 // 0x00443B30
    CPedIntelligenceFactoryNY* ScalarDeletingDestructor_Impl(uint8 flags); // 0x00443B00
    void*                      Create_Impl(void* a1);        // 0x00443B80

    static void InjectHooks();
};
VALIDATE_SIZE(CPedIntelligenceFactoryNY, 0x04);

// ============================================================================
// CPedFactory (VTable: 0x00D7A3B4, 10 slots)
// ============================================================================
class CPedFactory
{
public:
    virtual ~CPedFactory();                                  // slot[0] (+0x00) -> 0x0096D960
    virtual void  VFunc01();                                 // slot[1] (+0x04) -> 0x00401210 (__purecall)
    virtual void  VFunc02();                                 // slot[2] (+0x08) -> 0x00401210 (__purecall)
    virtual int32 VFunc03(void* entity);                     // slot[3] (+0x0C) -> 0x0096D440
    virtual void  VFunc04();                                 // slot[4] (+0x10) -> 0x00401210 (__purecall)
    virtual void  VFunc05();                                 // slot[5] (+0x14) -> 0x00401210 (__purecall)
    virtual int32 VFunc06(void* ped);                        // slot[6] (+0x18) -> 0x0096D480
    virtual void  VFunc07();                                 // slot[7] (+0x1C) -> 0x00401210 (__purecall)
    virtual int32 VFunc08(void* ped);                        // slot[8] (+0x20) -> 0x0096D5A0
    virtual void  VFunc09(int32 a1, int32 a2, int32 a3, int32 a4); // slot[9] (+0x24) -> 0x00C71460 (nullsub_21)

    CPedFactory* Constructor();                              // 0x0096D400
    void         Destructor();                               // 0x0096D890
    CPedFactory* ScalarDeletingDestructor_Impl(uint8 flags); // 0x0096D960
    int32        VFunc03_Impl(void* entity);                 // 0x0096D440
    int32        VFunc06_Impl(void* ped);                    // 0x0096D480
    int32        VFunc08_Impl(void* ped);                    // 0x0096D5A0

    static void InjectHooks();
};
VALIDATE_SIZE(CPedFactory, 0x04);

// ============================================================================
// CPedFactoryNY (VTable: 0x00E9EC04, 10 slots)
// ============================================================================
class CPedFactoryNY : public CPedFactory
{
public:
    ~CPedFactoryNY() override;                               // slot[0] (+0x00) -> 0x00439F20
    int32  VFunc01_NY(int32 a1, uint8 a2);                   // slot[1] (+0x04) -> 0x00439FF0
    void*  VFunc02_NY(int32 a1, int32 a2, uint8 a3);         // slot[2] (+0x08) -> 0x00439F50
    void*  VFunc04_NY(int32 a1, int32 a2);                   // slot[4] (+0x10) -> 0x0043A170
    void*  VFunc05_NY(void* a1, int32 a2, int32 a3, int32 a4, uint8 a5); // slot[5] (+0x14) -> 0x0043A000
    void*  VFunc07_NY(uint8* a1, int32 a2, int32 a3, int32 a4, uint8 a5); // slot[7] (+0x1C) -> 0x0043A340
    int32  VFunc09_NY(void* ped, void* a2, int32 a3, uint8 a4); // slot[9] (+0x24) -> 0x0043A720

    CPedFactoryNY* ScalarDeletingDestructor_Impl(uint8 flags); // 0x00439F20
    int32          VFunc01_Impl(int32 a1, uint8 a2);         // 0x00439FF0
    void*          VFunc02_Impl(int32 a1, int32 a2, uint8 a3); // 0x00439F50
    void*          VFunc04_Impl(int32 a1, int32 a2);         // 0x0043A170 (delegates to orig)
    void*          VFunc05_Impl(void* a1, int32 a2, int32 a3, int32 a4, uint8 a5); // 0x0043A000
    void*          VFunc07_Impl(uint8* a1, int32 a2, int32 a3, int32 a4, uint8 a5); // 0x0043A340
    int32          VFunc09_Impl(void* ped, void* a2, int32 a3, uint8 a4); // 0x0043A720

    static void InjectHooks();
};
VALIDATE_SIZE(CPedFactoryNY, 0x04);

// ============================================================================
// CVehicleFactory (VTable: 0x00D7B708, 6 slots)
// ============================================================================
class CVehicleFactory
{
public:
    virtual ~CVehicleFactory();                              // slot[0] (+0x00) -> 0x00973C10
    virtual void  VFunc01();                                 // slot[1] (+0x04) -> 0x00401210 (__purecall)
    virtual int32 VFunc02(void* veh);                        // slot[2] (+0x08) -> 0x00973AA0
    virtual void  VFunc03();                                 // slot[3] (+0x0C) -> 0x00401210 (__purecall)
    virtual void  VFunc04();                                 // slot[4] (+0x10) -> 0x00401210 (__purecall)
    virtual uint8 VFunc05(const char* name, int32* outType, int32* outSubType); // slot[5] (+0x14) -> 0x00973990

    CVehicleFactory* Constructor();                          // 0x00973950
    void             Destructor();                           // 0x00973BE0
    CVehicleFactory* ScalarDeletingDestructor_Impl(uint8 flags); // 0x00973C10
    int32            VFunc02_Impl(void* veh);                // 0x00973AA0
    uint8            VFunc05_Impl(const char* name, int32* outType, int32* outSubType); // 0x00973990

    static void InjectHooks();
};
VALIDATE_SIZE(CVehicleFactory, 0x04);

// ============================================================================
// CVehicleFactoryNY (VTable: 0x00E9ED50, 6 slots)
// ============================================================================
class CVehicleFactoryNY : public CVehicleFactory
{
public:
    ~CVehicleFactoryNY() override;                           // slot[0] (+0x00) -> 0x00443D30
    void* VFunc01_NY(int32 modelIdx, int32 createdBy, const void* matrix, uint8 bNetwork); // slot[1] (+0x04) -> 0x00443D60
    int32 VFunc03_NY(int32 a1);                              // slot[3] (+0x0C) -> 0x00443F50
    int32 VFunc04_NY(int32 idx);                             // slot[4] (+0x10) -> 0x00443F60
    uint8 VFunc05(const char* name, int32* outType, int32* outSubType) override; // slot[5] (+0x14) -> 0x00443F70

    CVehicleFactoryNY* ScalarDeletingDestructor_Impl(uint8 flags); // 0x00443D30
    void*              VFunc01_Impl(int32 modelIdx, int32 createdBy, const void* matrix, uint8 bNetwork); // 0x00443D60
    int32              VFunc03_Impl(int32 a1);               // 0x00443F50
    int32              VFunc04_Impl(int32 idx);              // 0x00443F60
    uint8              VFunc05_NY_Impl(const char* name, int32* outType, int32* outSubType); // 0x00443F70

    static void InjectHooks();
};
VALIDATE_SIZE(CVehicleFactoryNY, 0x04);

// ============================================================================
// Module-level registration
// ============================================================================
namespace FactoriesMisc
{
    void InjectHooks();
}
