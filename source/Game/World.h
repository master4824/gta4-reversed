#pragma once
#include "Rage/phInst.h"

struct FragManagerContext
{
    uint8  m_pad00[0x08]; // +0x00..+0x07
    uint32 m_nFrameId;    // +0x08
};
VALIDATE_OFFSET(FragManagerContext, m_nFrameId, 0x08);

struct FragManager
{
    uint8               m_pad00[0x2F0]; // +0x00..+0x2EF
    FragManagerContext* m_pContext;     // +0x2F0
};
VALIDATE_OFFSET(FragManager, m_pContext, 0x2F0);

struct FragHierInst
{
    uint8 m_pad00[0x2C0]; // +0x00..+0x2BF
    int32 m_nState;       // +0x2C0
};
VALIDATE_OFFSET(FragHierInst, m_nState, 0x2C0);

struct FragCacheEntry
{
    uint8                 m_pad00[0x0C];        // +0x00..+0x0B
    uint32                m_nContextFrameId;    // +0x0C
    uint8                 m_pad10[0xFC];        // +0x10..+0x10B
    const uint32* const*  m_pBrokenGroupBits;   // +0x10C
    uint8                 m_pad110[0x70];       // +0x110..+0x17F
    const FragHierInst*   m_pHierInst;          // +0x180
    uint8                 m_pad184[0x38];       // +0x184..+0x1BB
    const float*          m_pComponentHealths;  // +0x1BC
};
VALIDATE_OFFSET(FragCacheEntry, m_nContextFrameId, 0x0C);
VALIDATE_OFFSET(FragCacheEntry, m_pBrokenGroupBits, 0x10C);
VALIDATE_OFFSET(FragCacheEntry, m_pHierInst, 0x180);
VALIDATE_OFFSET(FragCacheEntry, m_pComponentHealths, 0x1BC);

struct FragType
{
    uint8        m_pad00[0x1F2];       // +0x00..+0x1F1
    uint8        m_nNumChildren;       // +0x1F2
    uint8        m_nNumGroups;         // +0x1F3
    uint8        m_pad1F4[0x10];       // +0x1F4..+0x203
    const float* m_pComponentHealths;  // +0x204

    // 0x536140 (__thiscall, retn 4)
    bool HasMultipleIntactChildrenOrLowState(const FragCacheEntry* cacheEntry) const;
};
VALIDATE_OFFSET(FragType, m_nNumChildren, 0x1F2);
VALIDATE_OFFSET(FragType, m_nNumGroups, 0x1F3);
VALIDATE_OFFSET(FragType, m_pComponentHealths, 0x204);

struct FragTypeSlot
{
    FragType* m_pFragType = nullptr; // +0x00
    uint32    m_nUnk04    = 0;       // +0x04
    uint32    m_nFlags    = 0;       // +0x08
};
VALIDATE_OFFSET(FragTypeSlot, m_pFragType, 0x00);
VALIDATE_OFFSET(FragTypeSlot, m_nFlags, 0x08);

struct FragImpulseScaleData
{
    uint8 m_pad00[0x28];   // +0x00..+0x27
    float m_fMultiplier;   // +0x28
    float m_fMinThreshold; // +0x2C
    float m_fMaxThreshold; // +0x30
};
VALIDATE_OFFSET(FragImpulseScaleData, m_fMultiplier, 0x28);
VALIDATE_OFFSET(FragImpulseScaleData, m_fMinThreshold, 0x2C);
VALIDATE_OFFSET(FragImpulseScaleData, m_fMaxThreshold, 0x30);

class CPhysicsWorld : public phInstGta
{
public:
    uint8           m_pad54[0x08]{};            // +0x54..+0x5B
    FragTypeSlot*   m_pFragTypeSlot = nullptr;  // +0x5C (this[23])
    uint32          m_nFragFlags = 0;           // +0x60 (this[24])
    FragCacheEntry* m_pCacheEntry = nullptr;    // +0x64 (this[25])
    uint32          m_nUnk68 = 0;               // +0x68 (this[26])
    FragType*       m_pFragType = nullptr;      // +0x6C (this[27])

    static void InjectHooks();

    const FragType* GetFragType() const;

    // 0x518A50 (__thiscall, retn 10h)
    void  __thiscall UpdateCacheEntryContext(int32 a2, int32 a3, int32 a4, int32 a5);

    // 0x518A70 (__thiscall, retn 10h)
    void  __thiscall ApplyImpulse(const float* impulse, const float* pos, int32 arg4, float scale);

    // 0x518C10 (__thiscall, retn 10h)
    int32 __thiscall ApplyScaledImpulse(const float* impulse, int32 a3, int32 a4, float a5);

    // 0x51A090 (__thiscall, retn)
    uint8 __thiscall IsActive();

    // 0x51A0E0 (__thiscall, retn 4)
    float __thiscall GetComponentHealth(int32 componentIdx);

    // Skipped __thiscall functions (unsafe / ambiguous callee signatures):
    // - 0x518180: implicit ECX (this) unknown in 0x6A4470 (__thiscall, retn 0Ch) call
    // - 0x51A390: calls 0x53B2C0 (__userpurge)
    // - 0x51A700: calls 0x51A720 (__usercall)
    // - 0x51A960: ECX (this) unknown in 0x63DD40 (__thiscall, retn 8) and 0x51B0B0 (__thiscall, retn 0Ch) calls
};

VALIDATE_SIZE(CPhysicsWorld, 0x70);
VALIDATE_OFFSET(CPhysicsWorld, m_pFragTypeSlot, 0x5C);
VALIDATE_OFFSET(CPhysicsWorld, m_nFragFlags, 0x60);
VALIDATE_OFFSET(CPhysicsWorld, m_pCacheEntry, 0x64);
VALIDATE_OFFSET(CPhysicsWorld, m_nUnk68, 0x68);
VALIDATE_OFFSET(CPhysicsWorld, m_pFragType, 0x6C);

class CWorld
{
public:
    static inline FragManager*&          ms_pFragManager       = Core::StaticRef<FragManager*>(0x18A8408);
    static inline FragImpulseScaleData*& ms_pImpulseScaleData = Core::StaticRef<FragImpulseScaleData*>(0x19AC950);

    static void InjectHooks();
};
