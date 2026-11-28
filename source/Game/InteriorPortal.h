#pragma once

#include <cstdint>
#include <cstddef>

#ifndef VALIDATE_SIZE
#define VALIDATE_SIZE(type, size) static_assert(sizeof(type) == (size), #type " size mismatch")
#endif
#ifndef VALIDATE_OFFSET
#define VALIDATE_OFFSET(type, member, offset) static_assert(offsetof(type, member) == (offset), #type "::" #member " offset mismatch")
#endif

namespace Game
{

struct IntVec3
{
    float x;
    float y;
    float z;
};

struct alignas(16) IntVec4
{
    float x;
    float y;
    float z;
    float w;
};

struct alignas(16) IntMat34
{
    IntVec4 right;
    IntVec4 up;
    IntVec4 at;
    IntVec4 pos;
};

struct IntAtArray
{
    void*    elements;
    uint16_t count;
    uint16_t capacity;
};
VALIDATE_SIZE(IntAtArray, 0x08);

// Base CEntity / CBuilding layout verified from ASM (0x70 bytes)
class CBuildingBase
{
public:
    void*     m_vftable;        // +0x00
    uint32_t  m_nGridInfo;      // +0x04
    uint32_t  m_nUnk08;         // +0x08
    uint32_t  m_nUnk0C;         // +0x0C
    IntVec3   m_vecPos;         // +0x10
    float     m_fHeading;       // +0x1C
    IntMat34* m_pMatrix;        // +0x20
    uint32_t  m_nFlags;         // +0x24
    uint32_t  m_nFlags2;        // +0x28
    uint16_t  m_nRandomSeed;    // +0x2C
    int16_t   m_nModelIndex;    // +0x2E
    void*     m_pReferences;    // +0x30
    void*     m_pDrawHandler;   // +0x34
    void*     m_pPhysicsInst;   // +0x38
    uint32_t  m_nUnk3C;         // +0x3C
    int8_t    m_nInteriorIndex; // +0x40
    uint8_t   m_nUnk41;         // +0x41
    int16_t   m_nUnk42;         // +0x42
    int16_t   m_nUnk44;         // +0x44
    uint16_t  m_nPad46;         // +0x46
    int32_t   m_nInteriorHash;  // +0x48
    void*     m_pLod;           // +0x4C
    uint32_t  m_nUnk50;         // +0x50
    uint32_t  m_nUnk54;         // +0x54
    uint8_t   m_nUnk58[3];      // +0x58
    uint8_t   m_nLightAlpha;    // +0x5B
    uint16_t  m_nUnk5C;         // +0x5C
    uint16_t  m_nUnk5E;         // +0x5E
    uint8_t   m_nUnk60[3];      // +0x60
    uint8_t   m_nAlpha;         // +0x63
    uint32_t  m_nUnk64;         // +0x64
    int32_t   m_nUnk68;         // +0x68
    void*     m_pNetworkObj;    // +0x6C
};

VALIDATE_OFFSET(CBuildingBase, m_vecPos, 0x10);
VALIDATE_OFFSET(CBuildingBase, m_pMatrix, 0x20);
VALIDATE_OFFSET(CBuildingBase, m_nFlags, 0x24);
VALIDATE_OFFSET(CBuildingBase, m_nFlags2, 0x28);
VALIDATE_OFFSET(CBuildingBase, m_nModelIndex, 0x2E);
VALIDATE_OFFSET(CBuildingBase, m_pDrawHandler, 0x34);
VALIDATE_OFFSET(CBuildingBase, m_pPhysicsInst, 0x38);
VALIDATE_OFFSET(CBuildingBase, m_nInteriorIndex, 0x40);
VALIDATE_OFFSET(CBuildingBase, m_nInteriorHash, 0x48);
VALIDATE_OFFSET(CBuildingBase, m_nLightAlpha, 0x5B);
VALIDATE_OFFSET(CBuildingBase, m_nAlpha, 0x63);
VALIDATE_SIZE(CBuildingBase, 0x70);

// VTable 0x00D88DB4 (??_7CInteriorInst@@6B@)
class CInteriorInst : public CBuildingBase
{
public:
    uint8_t    m_bUnk70;          // +0x70
    uint8_t    m_bUnk71;          // +0x71
    uint8_t    m_bUnk72;          // +0x72
    uint8_t    m_bUnk73;          // +0x73
    uint8_t    m_bUnk74;          // +0x74
    uint8_t    m_bUnk75;          // +0x75
    uint8_t    m_bUnk76;          // +0x76
    uint8_t    m_bUnk77;          // +0x77
    uint8_t    m_bUnk78;          // +0x78
    uint8_t    m_bUnk79;          // +0x79
    uint8_t    m_bUnk7A;          // +0x7A
    uint8_t    m_bUnk7B;          // +0x7B
    uint16_t   m_nUnk7C;          // +0x7C
    uint16_t   m_pad7E;           // +0x7E
    IntAtArray m_portalObjects;   // +0x80
    float      m_fBoundRadius;    // +0x88
    uint32_t   m_pad8C;           // +0x8C
    IntVec4    m_vecBoundCentre;  // +0x90
    IntVec4    m_vecUnkA0;        // +0xA0
    IntVec4    m_vecUnkB0;        // +0xB0
    IntVec4    m_vecBoxMin;       // +0xC0
    IntVec4    m_vecBoxMax;       // +0xD0
    uint8_t    m_bUnkE0;          // +0xE0
    uint8_t    m_padE1[3];        // +0xE1
    IntAtArray m_rooms;           // +0xE4
    IntAtArray m_portals;         // +0xEC
    void*      m_pUnkF4;          // +0xF4
    void*      m_pUnkF8;          // +0xF8
    uint32_t   m_nUnkFC;          // +0xFC
    int32_t    m_nUnk100;         // +0x100
    int32_t    m_nUnk104;         // +0x104
    uint8_t    m_nUnk108;         // +0x108
    uint8_t    m_pad109[3];       // +0x109
    float      m_fFadeAlpha;      // +0x10C
    float      m_fUnk110;         // +0x110
    float      m_fUnk114;         // +0x114
    float      m_fUnk118;         // +0x118
    uint32_t   m_nUnk11C;         // +0x11C
    uint8_t    m_pad120[0x30];    // +0x120
    IntAtArray m_unkArray150;     // +0x150
    uint8_t    m_bUnk158;         // +0x158
    uint8_t    m_bUnk159;         // +0x159
    uint8_t    m_pad15A[6];       // +0x15A

    CInteriorInst* Ctor_Impl();
    void           Dtor_Impl();
    CInteriorInst* ScalarDeletingDtor_Impl(uint8_t flags);
    float*         GetBoundCentre3_Impl(float* out);
    void*          GetUnkB0Ptr_Impl();
    void*          GetBoundCentre4_Impl(IntVec4* out);
    double         GetBoundSphere_Impl(IntVec4* out);
    float*         GetWorldBoundRect_Impl(float* outRect);
    void*          GetBoundBox_Impl(IntVec4* outBox);
    double         GetBoundRadius_Impl();
};

VALIDATE_OFFSET(CInteriorInst, m_portalObjects, 0x80);
VALIDATE_OFFSET(CInteriorInst, m_fBoundRadius, 0x88);
VALIDATE_OFFSET(CInteriorInst, m_vecBoundCentre, 0x90);
VALIDATE_OFFSET(CInteriorInst, m_vecBoxMin, 0xC0);
VALIDATE_OFFSET(CInteriorInst, m_vecBoxMax, 0xD0);
VALIDATE_OFFSET(CInteriorInst, m_rooms, 0xE4);
VALIDATE_OFFSET(CInteriorInst, m_portals, 0xEC);
VALIDATE_OFFSET(CInteriorInst, m_fFadeAlpha, 0x10C);
VALIDATE_OFFSET(CInteriorInst, m_unkArray150, 0x150);
VALIDATE_SIZE(CInteriorInst, 0x160);

// VTable 0x00DAADDC (??_7CPortalInst@@6B@)
class CPortalInst : public CBuildingBase
{
public:
    uint32_t m_nUnk70;       // +0x70
    float    m_fUnk74;       // +0x74
    float    m_fBoundRadius; // +0x78
    uint32_t m_pad7C;        // +0x7C
    IntVec4  m_vecCentre;    // +0x80
    IntVec4  m_vecBoxMin;    // +0x90
    IntVec4  m_vecBoxMax;    // +0xA0
    uint8_t  m_bUnkB0;       // +0xB0
    uint8_t  m_bUnkB1;       // +0xB1
    uint16_t m_padB2;        // +0xB2
    void*    m_pInteriorA;   // +0xB4
    int32_t  m_nPortalIdxA;  // +0xB8
    void*    m_pInteriorB;   // +0xBC
    int32_t  m_nPortalIdxB;  // +0xC0
    float    m_fUnkC4;       // +0xC4
    uint8_t  m_padC8[8];     // +0xC8

    CPortalInst* Ctor_Impl(const float* corners, void* interiorA, int32_t portalIdxA);
    void         Dtor_Impl();
    CPortalInst* ScalarDeletingDtor_Impl(uint8_t flags);
    float*       GetBoundCentre3_Impl(float* out);
    void*        GetBoundCentre4_Impl(IntVec4* out);
    double       GetBoundSphere_Impl(IntVec4* out);
    float*       GetWorldBoundRect_Impl(float* outRect);
    void*        GetBoundBox_Impl(IntVec4* outBox);
    void*        GetBoxMinPtr_Impl();
    void*        GetBoxMaxPtr_Impl();
};

VALIDATE_OFFSET(CPortalInst, m_fBoundRadius, 0x78);
VALIDATE_OFFSET(CPortalInst, m_vecCentre, 0x80);
VALIDATE_OFFSET(CPortalInst, m_vecBoxMin, 0x90);
VALIDATE_OFFSET(CPortalInst, m_vecBoxMax, 0xA0);
VALIDATE_OFFSET(CPortalInst, m_pInteriorA, 0xB4);
VALIDATE_OFFSET(CPortalInst, m_pInteriorB, 0xBC);
VALIDATE_OFFSET(CPortalInst, m_fUnkC4, 0xC4);
VALIDATE_SIZE(CPortalInst, 0xD0);

namespace InteriorPortal
{
    void InstallHooks();
}

} // namespace Game
