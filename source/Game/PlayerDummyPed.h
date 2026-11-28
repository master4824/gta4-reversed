#pragma once

#include <cstdint>
#include <cstddef>

#include "Game/InteriorPortal.h"
#include "Game/IkManager.h"

#ifndef VALIDATE_SIZE
#define VALIDATE_SIZE(type, size) static_assert(sizeof(type) == (size), #type " size mismatch")
#endif
#ifndef VALIDATE_OFFSET
#define VALIDATE_OFFSET(type, member, offset) static_assert(offsetof(type, member) == (offset), #type "::" #member " offset mismatch")
#endif

namespace Game
{

struct PedVec3
{
    float x;
    float y;
    float z;
};

struct alignas(16) PedVec4
{
    float x;
    float y;
    float z;
    float w;
};

struct alignas(16) PedMat34
{
    PedVec4 right;
    PedVec4 up;
    PedVec4 at;
    PedVec4 pos;
};

// CDynamicEntity layout (0x110 bytes)
class CDynamicEntityBase : public CBuildingBase
{
public:
    void*    m_pSectorList;        // +0x70
    void*    m_pDynListNode;       // +0x74
    void*    m_pAnimBlender;       // +0x78
    uint32_t m_pad7C;              // +0x7C
    uint8_t  m_portalTracker[0x50];// +0x80..+0xCF (+0xB0 interior, +0xB8 room, +0xBE dirty)
    void*    m_pCrAnimObj;         // +0xD0
    void*    m_pCrAnimRef;         // +0xD4
    uint8_t  m_padD8[8];           // +0xD8
    PedVec4  m_vecAnimDelta;       // +0xE0
    float    m_fAnimRotDelta;      // +0xF0
    uint8_t  m_nDynFlagsF4;        // +0xF4
    uint8_t  m_padF5[3];           // +0xF5
    float    m_fDynUnkF8;          // +0xF8
    float    m_fBoundRadiusOffset; // +0xFC
    void*    m_pSkeleton;          // +0x100
    uint32_t m_nDynUnk104;         // +0x104
    uint32_t m_nDynUnk108;         // +0x108
    uint32_t m_pad10C;             // +0x10C

    int            AddToInterior_Impl();
    int            RemoveFromInterior_Impl();
    double         GetBoundRadius_Impl();
    PedVec3*       GetWorldBoundCentre_Impl(PedVec3* out);
    PedVec3*       GetBoundCentreTransformed_Impl(PedVec3* out);
    double         GetBoundSphere_Impl(PedVec3* outCentre);
    const PedVec3* GetBoundCentre_Impl();
    const PedVec3* GetBoundBoxMin_Impl();
    float*         GetWorldBoundRect_Impl(float* outRect);
    float*         CalcWorldBoundBox_Impl(float* outBox);
    void           UpdateSkeletonOrUnk_Impl(void* arg);
    void           AddToWorldSectors_Impl();
    void           UpdateAnim_Impl();
    void           RemoveFromWorldSectors_Impl();
    void           CleanupDynamicData_Impl();
};

VALIDATE_OFFSET(CDynamicEntityBase, m_pSectorList, 0x70);
VALIDATE_OFFSET(CDynamicEntityBase, m_pAnimBlender, 0x78);
VALIDATE_OFFSET(CDynamicEntityBase, m_portalTracker, 0x80);
VALIDATE_OFFSET(CDynamicEntityBase, m_pCrAnimObj, 0xD0);
VALIDATE_OFFSET(CDynamicEntityBase, m_nDynFlagsF4, 0xF4);
VALIDATE_OFFSET(CDynamicEntityBase, m_fBoundRadiusOffset, 0xFC);
VALIDATE_OFFSET(CDynamicEntityBase, m_pSkeleton, 0x100);
VALIDATE_SIZE(CDynamicEntityBase, 0x110);

// CPhysical base methods (0x210 bytes)
class CPhysicalBase : public CDynamicEntityBase
{
public:
    uint8_t  m_pad110[8];     // +0x110
    uint32_t m_nPhysFlags118; // +0x118
    uint8_t  m_pad11C[0x50];  // +0x11C
    void*    m_pPhysUnk16C;   // +0x16C
    uint8_t  m_pad170[0xA0];  // +0x170

    void* SetPosition_Impl(const float* pos, uint8_t skipPhysics, int arg);
    void  SetMatrixAndWarp_Impl(const PedMat34* mat, uint8_t skipPhysics, int warpArg);
};

VALIDATE_OFFSET(CPhysicalBase, m_nPhysFlags118, 0x118);
VALIDATE_OFFSET(CPhysicalBase, m_pPhysUnk16C, 0x16C);
VALIDATE_SIZE(CPhysicalBase, 0x210);

// VTable 0x00D819C4 (??_7CPlayerPed@@6B@)
class CPlayerPed : public CPhysicalBase
{
public:
    uint8_t  m_pad210[0x08];      // +0x210
    uint8_t  m_bIsRemotePlayer;   // +0x218
    uint8_t  m_bIsLocalPlayer;    // +0x219
    uint16_t m_pad21A;            // +0x21A
    void*    m_pPedData;          // +0x21C
    uint8_t  m_bHasPedData;       // +0x220
    uint8_t  m_pad221[3];         // +0x221
    void*    m_pPedIntelligence;  // +0x224
    void*    m_pPlayerInfo;       // +0x228
    uint8_t  m_pad22C[0x0C];      // +0x22C
    uint8_t  m_dynRenderHelper[0x24]; // +0x238..+0x25B (+0x254 rtPtr)
    uint8_t  m_pad25C[0x10];      // +0x25C
    uint32_t m_nPedFlags2;        // +0x26C
    uint8_t  m_pad270[0x2C];      // +0x270
    uint32_t m_nRagdollAnimFlags; // +0x29C
    uint8_t  m_pad2A0[0x520];     // +0x2A0
    void*    m_pAnimBlendInst;    // +0x7C0
    void*    m_pRagdollInst;      // +0x7C4
    int32_t  m_nRagdollState;     // +0x7C8
    uint8_t  m_pad7CC[0x2C4];     // +0x7CC
    void*    m_pMoveBlend;        // +0xA90
    uint8_t  m_padA94[0x1C];      // +0xA94
    float    m_fCurrentHeading;   // +0xAB0
    uint8_t  m_padAB4[0x2C];      // +0xAB4
    PedVec4  m_vecPrevPos;        // +0xAE0
    PedVec4  m_vecUnkAF0;         // +0xAF0
    PedVec4  m_vecUnkB00;         // +0xB00
    uint8_t  m_padB10[0x30];      // +0xB10
    void*    m_pMyVehicle;        // +0xB40
    uint8_t  m_padB44[0x7C];      // +0xB44
    uint8_t  m_ikManager[0x1A8];  // +0xBC0..+0xD67 (+0xBF0 flags, +0xC08 lean)
    void*    m_apSubObjD68[4];    // +0xD68
    uint8_t  m_padD78[0xA4];      // +0xD78
    float    m_fPedUnkE1C;        // +0xE1C
    uint8_t  m_padE20[0x50];      // +0xE20
    uint8_t  m_bPlayerUnkE70;     // +0xE70
    uint8_t  m_bPlayerUnkE71;     // +0xE71
    uint16_t m_padE72;            // +0xE72
    void*    m_pPlayerUnkE74;     // +0xE74
    uint32_t m_nPlayerUnkE78;     // +0xE78
    void*    m_pSelfRefE7C;       // +0xE7C
    uint8_t  m_subObjE80[0x24];   // +0xE80
    uint8_t  m_bUnkEA4[4];        // +0xEA4
    void*    m_pPlayerDrawData;   // +0xEA8
    uint32_t m_encHealthEAC;      // +0xEAC
    uint32_t m_nUnkEB0[3];        // +0xEB0
    uint32_t m_nUnkEBC;           // +0xEBC
    PedVec4  m_vecUnkEC0;         // +0xEC0
    PedVec4  m_vecUnkED0;         // +0xED0
    float    m_fUnkEE0;           // +0xEE0
    float    m_fUnkEE4;           // +0xEE4
    float    m_fUnkEE8;           // +0xEE8
    float    m_fUnkEEC;           // +0xEEC
    int32_t  m_nUnkEF0;           // +0xEF0
    int32_t  m_nUnkEF4;           // +0xEF4
    uint8_t  m_padEF8[8];         // +0xEF8

    uint8_t CanConvertToDummyDefault_Impl();
    int8_t  ResetSubObj89C520_Impl();
    int     UpdateUnk7C0And7C4_Impl(int arg);
    void    DeleteDrawHandlerThunk_Impl();
    int     UpdateUnk137_Impl();
    int     SetUnkFlag20AndNotifyD68_Impl(uint8_t flag);
    void*   SetPedHeading_Impl(float heading);
    int     PreRenderPedInternal_Impl();
    int     RenderPed_Impl(int pass, int arg3, uint8_t alpha, int arg5);
    int     RemoveFromVehicleDefault_Impl();
    void*   GetHeadOrCenterPosition_Impl(void* outPos);
    int     TeleportPed_Impl(const float* pos, int arg1, uint8_t keepAlive);
    int     SetModelIndex_Impl(int modelIndex);
    int     Dtor_Impl();
    void*   ScalarDeletingDtor_Impl(uint8_t flags);
};

VALIDATE_OFFSET(CPlayerPed, m_pPedData, 0x21C);
VALIDATE_OFFSET(CPlayerPed, m_pPedIntelligence, 0x224);
VALIDATE_OFFSET(CPlayerPed, m_pPlayerInfo, 0x228);
VALIDATE_OFFSET(CPlayerPed, m_nPedFlags2, 0x26C);
VALIDATE_OFFSET(CPlayerPed, m_nRagdollAnimFlags, 0x29C);
VALIDATE_OFFSET(CPlayerPed, m_pAnimBlendInst, 0x7C0);
VALIDATE_OFFSET(CPlayerPed, m_pRagdollInst, 0x7C4);
VALIDATE_OFFSET(CPlayerPed, m_pMoveBlend, 0xA90);
VALIDATE_OFFSET(CPlayerPed, m_fCurrentHeading, 0xAB0);
VALIDATE_OFFSET(CPlayerPed, m_pMyVehicle, 0xB40);
VALIDATE_OFFSET(CPlayerPed, m_ikManager, 0xBC0);
VALIDATE_OFFSET(CPlayerPed, m_apSubObjD68, 0xD68);
VALIDATE_OFFSET(CPlayerPed, m_fPedUnkE1C, 0xE1C);
VALIDATE_OFFSET(CPlayerPed, m_pPlayerDrawData, 0xEA8);
VALIDATE_OFFSET(CPlayerPed, m_encHealthEAC, 0xEAC);
VALIDATE_OFFSET(CPlayerPed, m_nUnkEF4, 0xEF4);
VALIDATE_SIZE(CPlayerPed, 0xF00);

// VTable 0x00DAFA24 (??_7CDummyPed@@6B@)
class CDummyPed : public CDynamicEntityBase
{
public:
    void*            m_pPedData;           // +0x110
    uint8_t          m_bOwnsPedData;       // +0x114
    uint8_t          m_pad115[3];          // +0x115
    void*            m_pHeldObject;        // +0x118
    uint8_t          m_bInitProps;         // +0x11C
    uint8_t          m_pad11D[3];          // +0x11D
    int32_t          m_nFallbackAnimGroup; // +0x120
    int32_t          m_nAnimGroup;         // +0x124
    void*            m_pTask;              // +0x128
    void*            m_pPrevTask;          // +0x12C
    int32_t          m_nPendingPropModel;  // +0x130
    int32_t          m_nPendingWeaponType; // +0x134
    int32_t          m_nSavedWeaponType;   // +0x138
    uint32_t         m_pad13C;             // +0x13C
    uint8_t          m_subObj140[0x210];   // +0x140..+0x34F
    CSimpleIkManager m_ikManager;          // +0x350..+0x38F
    uint8_t          m_bUnk390;            // +0x390
    uint8_t          m_bUnk391;            // +0x391
    uint16_t         m_pad392;             // +0x392
    uint32_t         m_nTimerStart;        // +0x394
    int32_t          m_nTimerDuration;     // +0x398
    uint8_t          m_bTimerActive;       // +0x39C
    uint8_t          m_bTimerReset;        // +0x39D
    uint16_t         m_pad39E;             // +0x39E
    uint8_t          m_bUnk3A0;            // +0x3A0
    uint8_t          m_bUnk3A1;            // +0x3A1
    uint8_t          m_bSkipProcess;       // +0x3A2
    uint8_t          m_bDeletePedData;     // +0x3A3
    uint8_t          m_bUnk3A4;            // +0x3A4
    uint8_t          m_pad3A5[3];          // +0x3A5
    float            m_fMoveSpeed;         // +0x3A8
    float            m_fHealth;            // +0x3AC

    void       SetFlag400_Impl();
    int        SetModelIndex_Impl(int modelIndex);
    void*      PreRender_Impl();
    int        Render_Impl(int pass, int arg2, int arg3, int arg4);
    bool       CanConvert_Impl();
    void*      GetHeadOrCenterPosition_Impl(void* outPos);
    CDummyPed* CtorFromModel_Impl(int modelIndex, const PedMat34* mat);
    CDummyPed* CtorFromPed_Impl(CPlayerPed* ped);
    uint8_t    ProcessControl_Impl();
    int        Dtor_Impl();
    CDummyPed* ScalarDeletingDtor_Impl(uint8_t flags);
};

VALIDATE_OFFSET(CDummyPed, m_pPedData, 0x110);
VALIDATE_OFFSET(CDummyPed, m_pHeldObject, 0x118);
VALIDATE_OFFSET(CDummyPed, m_nFallbackAnimGroup, 0x120);
VALIDATE_OFFSET(CDummyPed, m_pTask, 0x128);
VALIDATE_OFFSET(CDummyPed, m_nPendingPropModel, 0x130);
VALIDATE_OFFSET(CDummyPed, m_ikManager, 0x350);
VALIDATE_OFFSET(CDummyPed, m_nTimerStart, 0x394);
VALIDATE_OFFSET(CDummyPed, m_bSkipProcess, 0x3A2);
VALIDATE_OFFSET(CDummyPed, m_fMoveSpeed, 0x3A8);
VALIDATE_OFFSET(CDummyPed, m_fHealth, 0x3AC);
VALIDATE_SIZE(CDummyPed, 0x3B0);

namespace PlayerDummyPed
{
    void InstallHooks();
}

} // namespace Game
