#pragma once

#include "Core/Vector.h"

class CPedFormationSlot
{
public:
    CVector m_vPos;             // +0x00
    float   m_fHeading = 0.0f;  // +0x0C
    float   m_fUnk10   = 0.0f;  // +0x10
    uint32  m_nUnk14   = 0;     // +0x14
};

VALIDATE_SIZE(CPedFormationSlot, 0x18);
VALIDATE_OFFSET(CPedFormationSlot, m_vPos, 0x00);
VALIDATE_OFFSET(CPedFormationSlot, m_fHeading, 0x0C);
VALIDATE_OFFSET(CPedFormationSlot, m_fUnk10, 0x10);
VALIDATE_OFFSET(CPedFormationSlot, m_nUnk14, 0x14);

class CPedFormation
{
public:
    enum eFormationType : int32
    {
        FORMATION_LOOSE                   = 0,
        FORMATION_SURROUND_FACING_INWARDS = 1,
        FORMATION_SURROUND_FACING_AHEAD   = 2,
        FORMATION_LINE_ABREAST            = 3,
        FORMATION_ARROWHEAD               = 4,
        FORMATION_V                       = 5,
        FORMATION_FOLLOW_IN_LINE          = 6,
    };

    // +0x00: vtable
    int32             m_nType    = 0;     // +0x04
    float             m_fSpacing = 0.0f;  // +0x08
    float             m_fUnk0C   = 0.0f;  // +0x0C
    float             m_fUnk10   = 0.0f;  // +0x10
    uint32            m_nFlags   = 0;     // +0x14
    CPedFormationSlot m_slots[7]{};       // +0x18 .. +0xBF
    CPedFormationSlot m_leaderSlot{};     // +0xC0 .. +0xD7

    virtual ~CPedFormation() = default;                 // slot[0] (+0x00): 0x00CCB8C0
    virtual bool VFunc01(int32 a1);                     // slot[1] (+0x04): 0x00919B60
    virtual bool Calculate(void* pedGroup);             // slot[2] (+0x08): 0x00401210 (__purecall)

    CPedFormation* __thiscall ScalarDeletingDestructor_Impl(uint8 flags); // 0x00CCB8C0
    bool __thiscall VFunc01_Impl(int32 a1);                                 // 0x00919B60

    static CPedFormation* __cdecl Create(int32 type);                       // 0x00CCCF90
    static void InjectHooks();
};

VALIDATE_SIZE(CPedFormation, 0xD8);
VALIDATE_OFFSET(CPedFormation, m_nType, 0x04);
VALIDATE_OFFSET(CPedFormation, m_fSpacing, 0x08);
VALIDATE_OFFSET(CPedFormation, m_fUnk0C, 0x0C);
VALIDATE_OFFSET(CPedFormation, m_fUnk10, 0x10);
VALIDATE_OFFSET(CPedFormation, m_nFlags, 0x14);
VALIDATE_OFFSET(CPedFormation, m_slots, 0x18);
VALIDATE_OFFSET(CPedFormation, m_leaderSlot, 0xC0);

class CPedFormation_Loose : public CPedFormation
{
public:
    bool Calculate(void* pedGroup) override;            // slot[2] (+0x08): 0x00CCB4E0
    bool __thiscall Calculate_Impl(void* pedGroup);     // 0x00CCB4E0
};
VALIDATE_SIZE(CPedFormation_Loose, 0xD8);

class CPedFormation_SurroundFacingInwards : public CPedFormation
{
public:
    bool Calculate(void* pedGroup) override;            // slot[2] (+0x08): 0x00CCB620
    bool __thiscall Calculate_Impl(void* pedGroup);     // 0x00CCB620
};
VALIDATE_SIZE(CPedFormation_SurroundFacingInwards, 0xD8);

class CPedFormation_SurroundFacingAhead : public CPedFormation
{
public:
    bool Calculate(void* pedGroup) override;            // slot[2] (+0x08): 0x00CCB8E0
    bool __thiscall Calculate_Impl(void* pedGroup);     // 0x00CCB8E0
};
VALIDATE_SIZE(CPedFormation_SurroundFacingAhead, 0xD8);

class CPedFormation_LineAbreast : public CPedFormation
{
public:
    bool Calculate(void* pedGroup) override;            // slot[2] (+0x08): 0x00CCBB50
    bool __thiscall Calculate_Impl(void* pedGroup);     // 0x00CCBB50
};
VALIDATE_SIZE(CPedFormation_LineAbreast, 0xD8);

class CPedFormation_Arrowhead : public CPedFormation
{
public:
    bool Calculate(void* pedGroup) override;            // slot[2] (+0x08): 0x00CCBE20
    bool __thiscall Calculate_Impl(void* pedGroup);     // 0x00CCBE20
};
VALIDATE_SIZE(CPedFormation_Arrowhead, 0xD8);

class CPedFormation_V : public CPedFormation
{
public:
    bool Calculate(void* pedGroup) override;            // slot[2] (+0x08): 0x00CCC210
    bool __thiscall Calculate_Impl(void* pedGroup);     // 0x00CCC210
};
VALIDATE_SIZE(CPedFormation_V, 0xD8);

struct CPedFormationTrailPoint
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 0.0f;
};
VALIDATE_SIZE(CPedFormationTrailPoint, 0x10);

class CPedFormation_FollowInLine : public CPedFormation
{
public:
    int32                   m_nLastSlotCount = 0;       // +0xD8
    uint32                  m_nPadDC         = 0;       // +0xDC
    CPedFormationTrailPoint m_vLastLeaderPos{};         // +0xE0 .. +0xEF
    CPedFormationTrailPoint m_aTrailPos[8]{};           // +0xF0 .. +0x16F
    float                   m_aTrailHeadings[8]{};      // +0x170 .. +0x18F
    float                   m_aTrailUnk[8]{};           // +0x190 .. +0x1AF

    CPedFormation_FollowInLine* __thiscall Ctor();      // 0x00CCC590
    bool Calculate(void* pedGroup) override;            // slot[2] (+0x08): 0x00CCC640
    bool __thiscall Calculate_Impl(void* pedGroup);     // 0x00CCC640
};

VALIDATE_SIZE(CPedFormation_FollowInLine, 0x1B0);
VALIDATE_OFFSET(CPedFormation_FollowInLine, m_nLastSlotCount, 0xD8);
VALIDATE_OFFSET(CPedFormation_FollowInLine, m_vLastLeaderPos, 0xE0);
VALIDATE_OFFSET(CPedFormation_FollowInLine, m_aTrailPos, 0xF0);
VALIDATE_OFFSET(CPedFormation_FollowInLine, m_aTrailHeadings, 0x170);
VALIDATE_OFFSET(CPedFormation_FollowInLine, m_aTrailUnk, 0x190);
