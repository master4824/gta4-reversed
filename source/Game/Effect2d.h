#pragma once

#include "Core/Vector.h"

class CLightAttr;
class CLightShaftAttr;
class CParticleAttr;
class CEscalatorAttr;
class CProcObjAttr;
class CWorldPointAttr;

enum e2dEffectType : uint8
{
    EFFECT_LIGHT          = 0,
    EFFECT_PARTICLE       = 1,
    EFFECT_ESCALATOR      = 10,
    EFFECT_PROC_OBJ       = 12,
    EFFECT_WORLD_POINT    = 13,
    EFFECT_LADDER         = 14,
    EFFECT_AUDIO          = 15,
    EFFECT_SPAWN_POINT    = 17,
    EFFECT_LIGHT_SHAFT    = 18,
    EFFECT_SWAYABLE       = 21,
    EFFECT_WALK_DONT_WALK = 23,
};

// ============================================================================
// C2dEffect (VTable: 0x00D745B4, Size: 0x10, 15 vtable slots)
// ============================================================================
class C2dEffect
{
public:
    CVector m_vPos; // +0x04

public:
    // --- VTable Slots (0x00D745B4) ---
    virtual ~C2dEffect();                                       // slot[0]  (+0x00) -> 0x0092C610
    virtual uint8 GetType() const;                              // slot[1]  (+0x04) -> 0x00401210 (__purecall)
    virtual CLightAttr* GetLight();                             // slot[2]  (+0x08) -> 0x007BDC00
    virtual const CLightAttr* GetLightConst() const;            // slot[3]  (+0x0C) -> 0x007BDC00
    virtual CLightShaftAttr* GetLightShaft();                   // slot[4]  (+0x10) -> 0x007BDC00
    virtual const CLightShaftAttr* GetLightShaftConst() const;  // slot[5]  (+0x14) -> 0x007BDC00
    virtual CParticleAttr* GetParticle();                       // slot[6]  (+0x18) -> 0x007BDC00
    virtual const CParticleAttr* GetParticleConst() const;      // slot[7]  (+0x1C) -> 0x007BDC00
    virtual void* VFunc08();                                    // slot[8]  (+0x20) -> 0x007BDC00
    virtual const void* VFunc09() const;                        // slot[9]  (+0x24) -> 0x007BDC00
    virtual CEscalatorAttr* GetEscalator();                     // slot[10] (+0x28) -> 0x007BDC00
    virtual const CEscalatorAttr* GetEscalatorConst() const;    // slot[11] (+0x2C) -> 0x007BDC00
    virtual CProcObjAttr* GetProcObj();                         // slot[12] (+0x30) -> 0x007BDC00
    virtual const CProcObjAttr* GetProcObjConst() const;        // slot[13] (+0x34) -> 0x007BDC00
    virtual CWorldPointAttr* GetWorldPoint();                   // slot[14] (+0x38) -> 0x007BDC00

public:
    // --- Non-virtual Hook Implementations ---
    C2dEffect* ScalarDeletingDestructor(uint8 flags);         // 0x0092C610
    C2dEffect* ScalarDeletingDestructor_0x10(uint8 flags);    // 0x0098A620
    C2dEffect* ScalarDeletingDestructor_0xA8(uint8 flags);    // 0x0098A5B0

    static void __stdcall ProcessBulletImpactEffect(void* pImpactData); // 0x0092C870
    static void InjectHooks();
};

VALIDATE_SIZE(C2dEffect, 0x10);
VALIDATE_OFFSET(C2dEffect, m_vPos, 0x04);

// ============================================================================
// CLightAttr (VTable: 0x00DAECA4, Size: 0x6C)
// ============================================================================
class CLightAttr : public C2dEffect
{
public:
    uint8 m_pad10[0x5C]; // +0x10

public:
    ~CLightAttr() override;                                     // slot[0] (+0x00) -> 0x0098A360
    uint8 GetType() const override;                             // slot[1] (+0x04) -> 0x004D7030 (0)
    CLightAttr* GetLight() override;                            // slot[2] (+0x08) -> 0x00988AC0
    const CLightAttr* GetLightConst() const override;           // slot[3] (+0x0C) -> 0x00988AC0

    CLightAttr* Constructor();                                  // 0x00BBDDF0
    CLightAttr* ConstructorWithArg(int32 arg);                  // 0x00BBDE00
    CLightAttr* ScalarDeletingDestructor(uint8 flags);        // 0x0098A360
};

VALIDATE_SIZE(CLightAttr, 0x6C);

// ============================================================================
// CParticleAttr (VTable: 0x00D74634, Size: 0x3C)
// ============================================================================
class CParticleAttr : public C2dEffect
{
public:
    float  m_qRot[4];            // +0x10
    uint32 m_nEffectHash;        // +0x20
    int32  m_nTriggerType;       // +0x24
    int32  m_nBoneTag;           // +0x28
    float  m_fScale;             // +0x2C
    int32  m_nProbability;       // +0x30
    uint8  m_bIgnoreDamageModel; // +0x34
    uint8  m_nRed;               // +0x35
    uint8  m_nGreen;             // +0x36
    uint8  m_nBlue;              // +0x37
    uint8  m_nFlags;             // +0x38
    uint8  m_nUnk39;             // +0x39
    uint8  m_pad3A[2];           // +0x3A

public:
    ~CParticleAttr() override;                                  // slot[0] (+0x00) -> 0x0098A3C0
    uint8 GetType() const override;                             // slot[1] (+0x04) -> 0x00CFAEE0 (1)
    CParticleAttr* GetParticle() override;                      // slot[6] (+0x18) -> 0x00988AC0
    const CParticleAttr* GetParticleConst() const override;     // slot[7] (+0x1C) -> 0x00988AC0

    CParticleAttr* ScalarDeletingDestructor(uint8 flags);     // 0x0098A3C0
};

VALIDATE_SIZE(CParticleAttr, 0x3C);
VALIDATE_OFFSET(CParticleAttr, m_qRot, 0x10);
VALIDATE_OFFSET(CParticleAttr, m_nEffectHash, 0x20);
VALIDATE_OFFSET(CParticleAttr, m_nTriggerType, 0x24);
VALIDATE_OFFSET(CParticleAttr, m_nBoneTag, 0x28);
VALIDATE_OFFSET(CParticleAttr, m_fScale, 0x2C);
VALIDATE_OFFSET(CParticleAttr, m_nProbability, 0x30);
VALIDATE_OFFSET(CParticleAttr, m_bIgnoreDamageModel, 0x34);
VALIDATE_OFFSET(CParticleAttr, m_nRed, 0x35);
VALIDATE_OFFSET(CParticleAttr, m_nGreen, 0x36);
VALIDATE_OFFSET(CParticleAttr, m_nBlue, 0x37);
VALIDATE_OFFSET(CParticleAttr, m_nFlags, 0x38);

// ============================================================================
// CEscalatorAttr (VTable: 0x00D7CDC4, Size: 0x38)
// ============================================================================
class CEscalatorAttr : public C2dEffect
{
public:
    uint8 m_pad10[0x28]; // +0x10

public:
    ~CEscalatorAttr() override;                                 // slot[0]  (+0x00) -> 0x0098A480
    uint8 GetType() const override;                             // slot[1]  (+0x04) -> 0x00988A50 (10)
    CEscalatorAttr* GetEscalator() override;                    // slot[10] (+0x28) -> 0x00988AC0
    const CEscalatorAttr* GetEscalatorConst() const override;   // slot[11] (+0x2C) -> 0x00988AC0

    CEscalatorAttr* Constructor();                              // 0x00988A40
    CEscalatorAttr* ScalarDeletingDestructor(uint8 flags);    // 0x0098A480
};

VALIDATE_SIZE(CEscalatorAttr, 0x38);

// ============================================================================
// CProcObjAttr (VTable: 0x00D7CE44, Size: 0x3C)
// ============================================================================
class CProcObjAttr : public C2dEffect
{
public:
    uint8 m_pad10[0x2C]; // +0x10

public:
    ~CProcObjAttr() override;                                   // slot[0]  (+0x00) -> 0x0098A3C0
    uint8 GetType() const override;                             // slot[1]  (+0x04) -> 0x00988A70 (12)
    CProcObjAttr* GetProcObj() override;                        // slot[12] (+0x30) -> 0x00988AC0
    const CProcObjAttr* GetProcObjConst() const override;       // slot[13] (+0x34) -> 0x00988AC0

    CProcObjAttr* Constructor();                                // 0x00988A60
    CProcObjAttr* ScalarDeletingDestructor(uint8 flags);      // 0x0098A3C0
};

VALIDATE_SIZE(CProcObjAttr, 0x3C);

// ============================================================================
// CWorldPointAttr (VTable: 0x00D7D244, Size: 0x78)
// ============================================================================
class CWorldPointAttr : public C2dEffect
{
public:
    uint8 m_pad10[0x68]; // +0x10

public:
    ~CWorldPointAttr() override;                                // slot[0]  (+0x00) -> 0x0098A6E0
    uint8 GetType() const override;                             // slot[1]  (+0x04) -> 0x00988B80 (13)
    CWorldPointAttr* GetWorldPoint() override;                  // slot[14] (+0x38) -> 0x00988AC0

    CWorldPointAttr* Constructor();                             // 0x00988B70
    CWorldPointAttr* ScalarDeletingDestructor(uint8 flags);   // 0x0098A6E0
};

VALIDATE_SIZE(CWorldPointAttr, 0x78);

// ============================================================================
// CLadderInfo (VTable: 0x00D7CEC4, Size: 0x38)
// ============================================================================
class CLadderInfo : public C2dEffect
{
public:
    uint8 m_pad10[0x28]; // +0x10

public:
    ~CLadderInfo() override;                                    // slot[0] (+0x00) -> 0x0098A480
    uint8 GetType() const override;                             // slot[1] (+0x04) -> 0x00988A90 (14)

    CLadderInfo* Constructor();                                 // 0x00988A80
    CLadderInfo* ScalarDeletingDestructor(uint8 flags);       // 0x0098A480
};

VALIDATE_SIZE(CLadderInfo, 0x38);

// ============================================================================
// CAudioAttr (VTable: 0x00D7D1C4, Size: 0x24)
// ============================================================================
class CAudioAttr : public C2dEffect
{
public:
    uint8 m_pad10[0x14]; // +0x10

public:
    ~CAudioAttr() override;                                     // slot[0] (+0x00) -> 0x0098A680
    uint8 GetType() const override;                             // slot[1] (+0x04) -> 0x00988B60 (15)

    CAudioAttr* Constructor();                                  // 0x00988B50
    CAudioAttr* ScalarDeletingDestructor(uint8 flags);        // 0x0098A680
};

VALIDATE_SIZE(CAudioAttr, 0x24);

// ============================================================================
// CSpawnPoint (VTable: 0x00D7CF44, Size: 0x20)
// ============================================================================
class CSpawnPoint : public C2dEffect
{
public:
    uint8 m_pad10[0x10]; // +0x10

public:
    ~CSpawnPoint() override;                                    // slot[0] (+0x00) -> 0x0098A4F0
    uint8 GetType() const override;                             // slot[1] (+0x04) -> 0x00988AB0 (17)

    CSpawnPoint* Constructor();                                 // 0x00988AA0
    CSpawnPoint* ScalarDeletingDestructor(uint8 flags);       // 0x0098A4F0
};

VALIDATE_SIZE(CSpawnPoint, 0x20);

// ============================================================================
// CLightShaftAttr (VTable: 0x00D7CFC4, Size: 0x4C)
// ============================================================================
class CLightShaftAttr : public C2dEffect
{
public:
    uint8 m_pad10[0x3C]; // +0x10

public:
    ~CLightShaftAttr() override;                                // slot[0] (+0x00) -> 0x0098A550
    uint8 GetType() const override;                             // slot[1] (+0x04) -> 0x00988AE0 (18)
    CLightShaftAttr* GetLightShaft() override;                  // slot[4] (+0x10) -> 0x00988AC0
    const CLightShaftAttr* GetLightShaftConst() const override; // slot[5] (+0x14) -> 0x00988AC0

    CLightShaftAttr* Constructor();                             // 0x00988AD0
    CLightShaftAttr* ScalarDeletingDestructor(uint8 flags);   // 0x0098A550
};

VALIDATE_SIZE(CLightShaftAttr, 0x4C);

// ============================================================================
// CSwayableAttr (VTable: 0x00D7D0C4, Size: 0x24)
// ============================================================================
class CSwayableAttr : public C2dEffect
{
public:
    uint8 m_pad10[0x14]; // +0x10

public:
    ~CSwayableAttr() override;                                  // slot[0] (+0x00) -> 0x0098A680
    uint8 GetType() const override;                             // slot[1] (+0x04) -> 0x00988B20 (21)

    CSwayableAttr* Constructor();                               // 0x00988B10
    CSwayableAttr* ScalarDeletingDestructor(uint8 flags);     // 0x0098A680
};

VALIDATE_SIZE(CSwayableAttr, 0x24);

// ============================================================================
// CWalkDontWalkAttr (VTable: 0x00D7D2C4, Size: 0x1C)
// ============================================================================
class CWalkDontWalkAttr : public C2dEffect
{
public:
    uint8 m_pad10[0x0C]; // +0x10

public:
    ~CWalkDontWalkAttr() override;                              // slot[0] (+0x00) -> 0x00988B90
    uint8 GetType() const override;                             // slot[1] (+0x04) -> 0x00988E20 (23)

    CWalkDontWalkAttr* Constructor();                           // 0x00988E10
    CWalkDontWalkAttr* ScalarDeletingDestructor(uint8 flags); // 0x00988B90
};

VALIDATE_SIZE(CWalkDontWalkAttr, 0x1C);
