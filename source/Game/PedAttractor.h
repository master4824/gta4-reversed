#pragma once

#include "Core/Vector.h"
#include "Core/Matrix.h"

class C2dEffect;
class CEntity;
class CPed;

enum ePedAttractorType : int32
{
    PED_ATTRACTOR_SEAT           = 0,
    PED_ATTRACTOR_STOP           = 1,
    PED_ATTRACTOR_ATM            = 2,
    PED_ATTRACTOR_PIZZA          = 3,
    PED_ATTRACTOR_SHELTER        = 4,
    PED_ATTRACTOR_LOOK_AT        = 5,
    PED_ATTRACTOR_PARK           = 6,
    PED_ATTRACTOR_STEP           = 7,
    PED_ATTRACTOR_TRIGGER_SCRIPT = 8,
};

// ============================================================================
// CPedAttractor (VTable: 0x00DCCB80, Size: 0xA0, 6 vtable slots)
// ============================================================================
class CPedAttractor
{
public:
    uint8      m_pad04[0x0C]{};         // +0x04
    C2dEffect* m_pEffect = nullptr;     // +0x10
    CEntity*   m_pEntity = nullptr;     // +0x14
    void*      m_pUnk18 = nullptr;      // +0x18
    uint32     m_nUnk1C = 0;            // +0x1C
    uint32     m_nUnk20 = 0;            // +0x20
    CPed**     m_pQueueBegin = nullptr; // +0x24
    CPed**     m_pQueueEnd = nullptr;   // +0x28
    CPed**     m_pQueueCap = nullptr;   // +0x2C
    void*      m_pUnk30 = nullptr;      // +0x30
    uint32     m_nUnk34 = 0;            // +0x34
    uint32     m_nUnk38 = 0;            // +0x38
    int32      m_nMaxPeds = 0;          // +0x3C
    float      m_fQueueDirSpacing = 0.0f; // +0x40
    float      m_fTime1 = 0.0f;         // +0x44
    float      m_fTime2 = 0.0f;         // +0x48
    float      m_fQueueOffset = 0.0f;   // +0x4C
    float      m_fUnk50 = 0.0f;         // +0x50
    float      m_fUnk54 = 0.0f;         // +0x54
    float      m_fUnk58 = 0.0f;         // +0x58
    uint32     m_pad5C = 0;             // +0x5C
    float      m_vPos[4]{};             // +0x60
    float      m_vQueueDir[4]{};        // +0x70
    float      m_vLookDir[4]{};         // +0x80
    int32      m_nUnk90 = 0;            // +0x90
    uint8      m_pad94[0x0C]{};         // +0x94

public:
    // --- VTable Slots (0x00DCCB80) ---
    virtual int32 GetType() const = 0;                                          // slot[0] (+0x00) -> 0x00401210 (__purecall)
    virtual ~CPedAttractor();                                                   // slot[1] (+0x04) -> 0x00CC2EE0
    virtual bool IsPedAtHeadOfQueue(CPed* pPed);                                // slot[2] (+0x08) -> 0x00CC2040
    virtual void ComputeAttractPos(int32 queueIdx, float* outPos);              // slot[3] (+0x0C) -> 0x00CC18C0
    virtual float* ComputeAttractHeading(int32 queueIdx, float* outHeading);    // slot[4] (+0x10) -> 0x00CC1980
    virtual bool BroadcastDeparture(CPed* pPed);                                // slot[5] (+0x14) -> 0x00CC34B0

public:
    // --- Non-virtual Hook Implementations ---
    CPedAttractor* __thiscall Constructor(
        C2dEffect* pEffect,
        CEntity* pEntity,
        int32 unk90,
        int32 maxPeds,
        float queueDirSpacing,
        float time1,
        float time2,
        float queueOffset,
        float unk50,
        float unk54,
        float unk58);                                                           // 0x00CC2980

    CPedAttractor* __thiscall ScalarDeletingDestructor_Impl(uint8 flags);       // 0x00CC2EE0
    bool __thiscall IsPedAtHeadOfQueue_Impl(CPed* pPed);                        // 0x00CC2040
    void __thiscall ComputeAttractPos_Impl(int32 queueIdx, float* outPos);      // 0x00CC18C0
    float* __thiscall ComputeAttractHeading_Impl(int32 queueIdx, float* outHeading); // 0x00CC1980
    void __thiscall RemovePedSequence(CPed* pPed);                              // 0x00CC2590
    void __thiscall AssignPedSequence(CPed* pPed, void* pSeqTask);              // 0x00CC3160
    void __thiscall UpdateSub18Listeners();                                     // 0x00CC33A0
    bool __thiscall BroadcastDeparture_Impl(CPed* pPed);                        // 0x00CC34B0

    static void InjectHooks();
};

VALIDATE_SIZE(CPedAttractor, 0xA0);
VALIDATE_OFFSET(CPedAttractor, m_pEffect, 0x10);
VALIDATE_OFFSET(CPedAttractor, m_pEntity, 0x14);
VALIDATE_OFFSET(CPedAttractor, m_pUnk18, 0x18);
VALIDATE_OFFSET(CPedAttractor, m_pQueueBegin, 0x24);
VALIDATE_OFFSET(CPedAttractor, m_pQueueEnd, 0x28);
VALIDATE_OFFSET(CPedAttractor, m_pUnk30, 0x30);
VALIDATE_OFFSET(CPedAttractor, m_nMaxPeds, 0x3C);
VALIDATE_OFFSET(CPedAttractor, m_fQueueDirSpacing, 0x40);
VALIDATE_OFFSET(CPedAttractor, m_fTime1, 0x44);
VALIDATE_OFFSET(CPedAttractor, m_fTime2, 0x48);
VALIDATE_OFFSET(CPedAttractor, m_fQueueOffset, 0x4C);
VALIDATE_OFFSET(CPedAttractor, m_fUnk50, 0x50);
VALIDATE_OFFSET(CPedAttractor, m_fUnk54, 0x54);
VALIDATE_OFFSET(CPedAttractor, m_fUnk58, 0x58);
VALIDATE_OFFSET(CPedAttractor, m_vPos, 0x60);
VALIDATE_OFFSET(CPedAttractor, m_vQueueDir, 0x70);
VALIDATE_OFFSET(CPedAttractor, m_vLookDir, 0x80);
VALIDATE_OFFSET(CPedAttractor, m_nUnk90, 0x90);

// ============================================================================
// CPedAtmAttractor (VTable: 0x00DCCBB8, Type: 2)
// ============================================================================
class CPedAtmAttractor : public CPedAttractor
{
public:
    int32 GetType() const override;                                             // slot[0] (+0x00) -> 0x009D6A60

    CPedAtmAttractor* __thiscall Constructor(C2dEffect* pEffect, CEntity* pEntity, int32 unk90); // 0x00CC2C10
};

VALIDATE_SIZE(CPedAtmAttractor, 0xA0);

// ============================================================================
// CPedLookAtAttractor (VTable: 0x00DCCC48, Type: 5)
// ============================================================================
class CPedLookAtAttractor : public CPedAttractor
{
public:
    int32 GetType() const override;                                             // slot[0] (+0x00) -> 0x004C8500

    CPedLookAtAttractor* __thiscall Constructor(C2dEffect* pEffect, CEntity* pEntity, int32 unk90); // 0x00CC2E20
};

VALIDATE_SIZE(CPedLookAtAttractor, 0xA0);

// ============================================================================
// CPedParkAttractor (VTable: 0x00DCCC64, Type: 6)
// ============================================================================
class CPedParkAttractor : public CPedAttractor
{
public:
    int32 GetType() const override;                                             // slot[0] (+0x00) -> 0x004C78C0

    CPedParkAttractor* __thiscall Constructor(C2dEffect* pEffect, CEntity* pEntity, int32 unk90); // 0x00CC2E80
};

VALIDATE_SIZE(CPedParkAttractor, 0xA0);

// ============================================================================
// CPedPizzaAttractor (VTable: 0x00DCCC0C, Type: 3, 7 vtable slots)
// ============================================================================
class CPedPizzaAttractor : public CPedAttractor
{
public:
    int32 GetType() const override;                                             // slot[0] (+0x00) -> 0x008B4D70
    virtual double GetPizzaUnk();                                               // slot[6] (+0x18) -> 0x00CC2DA0

    CPedPizzaAttractor* __thiscall Constructor(C2dEffect* pEffect, CEntity* pEntity, int32 unk90); // 0x00CC2D40
    double __thiscall GetPizzaUnk_Impl();                                       // 0x00CC2DA0
};

VALIDATE_SIZE(CPedPizzaAttractor, 0xA0);

// ============================================================================
// CPedSeatAttractor (VTable: 0x00DCCBD4, Type: 0)
// ============================================================================
class CPedSeatAttractor : public CPedAttractor
{
public:
    int32 GetType() const override;                                             // slot[0] (+0x00) -> 0x007BDC00

    CPedSeatAttractor* __thiscall Constructor(C2dEffect* pEffect, CEntity* pEntity, int32 unk90); // 0x00CC2C80
};

VALIDATE_SIZE(CPedSeatAttractor, 0xA0);

// ============================================================================
// CPedShelterAttractor (VTable: 0x00DCCC2C, Type: 4)
// ============================================================================
class CPedShelterAttractor : public CPedAttractor
{
public:
    int32 GetType() const override;                                             // slot[0] (+0x00) -> 0x004C7A20
    bool IsPedAtHeadOfQueue(CPed* pPed) override;                               // slot[2] (+0x08) -> 0x00919B60
    void ComputeAttractPos(int32 queueIdx, float* outPos) override;             // slot[3] (+0x0C) -> 0x00CC20C0
    float* ComputeAttractHeading(int32 queueIdx, float* outHeading) override;   // slot[4] (+0x10) -> 0x00CC1820
    bool BroadcastDeparture(CPed* pPed) override;                               // slot[5] (+0x14) -> 0x00CC3620

    CPedShelterAttractor* __thiscall Constructor(C2dEffect* pEffect, CEntity* pEntity, int32 unk90); // 0x00CC2DB0
    void __thiscall ComputeAttractPos_Impl(int32 queueIdx, float* outPos);      // 0x00CC20C0
    float* __thiscall ComputeAttractHeading_Impl(int32 queueIdx, float* outHeading); // 0x00CC1820
    bool __thiscall BroadcastDeparture_Impl(CPed* pPed);                        // 0x00CC3620
};

VALIDATE_SIZE(CPedShelterAttractor, 0xA0);

// ============================================================================
// CPedStepAttractor (VTable: 0x00DCCC80, Type: 7)
// ============================================================================
class CPedStepAttractor : public CPedAttractor
{
public:
    int32 GetType() const override;                                             // slot[0] (+0x00) -> 0x004C9AA0

    CPedStepAttractor* __thiscall Constructor(C2dEffect* pEffect, CEntity* pEntity, int32 unk90); // 0x00CC2F50
};

VALIDATE_SIZE(CPedStepAttractor, 0xA0);

// ============================================================================
// CPedStopAttractor (VTable: 0x00DCCBF0, Type: 1)
// ============================================================================
class CPedStopAttractor : public CPedAttractor
{
public:
    int32 GetType() const override;                                             // slot[0] (+0x00) -> 0x00918420

    CPedStopAttractor* __thiscall Constructor(C2dEffect* pEffect, CEntity* pEntity, int32 unk90); // 0x00CC2CE0
};

VALIDATE_SIZE(CPedStopAttractor, 0xA0);

// ============================================================================
// CPedTriggerScriptAttractor (VTable: 0x00DCCB9C, Type: 8, Size: 0xB4)
// ============================================================================
class CPedTriggerScriptAttractor : public CPedAttractor
{
public:
    float m_vUnkA0[4]{};     // +0xA0
    float m_fUnkB0 = 0.0f;   // +0xB0

public:
    int32 GetType() const override;                                             // slot[0] (+0x00) -> 0x00826400

    CPedTriggerScriptAttractor* __thiscall Constructor(C2dEffect* pEffect, CEntity* pEntity, int32 unk90); // 0x00CC2B60
};

VALIDATE_SIZE(CPedTriggerScriptAttractor, 0xB4);
VALIDATE_OFFSET(CPedTriggerScriptAttractor, m_vUnkA0, 0xA0);
VALIDATE_OFFSET(CPedTriggerScriptAttractor, m_fUnkB0, 0xB0);
