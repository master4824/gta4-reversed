#pragma once

#include <cstdint>

struct HudVec2
{
    float x;
    float y;
};
VALIDATE_SIZE(HudVec2, 0x08);

struct HudVec4
{
    float x;
    float y;
    float z;
    float w;
};
VALIDATE_SIZE(HudVec4, 0x10);

struct HudMatrix34
{
    HudVec4 a; // +0x00
    HudVec4 b; // +0x10
    HudVec4 c; // +0x20
    HudVec4 d; // +0x30
};
VALIDATE_SIZE(HudMatrix34, 0x40);

struct HudRect
{
    float left;   // +0x00
    float bottom; // +0x04
    float right;  // +0x08
    float top;    // +0x0C
};
VALIDATE_SIZE(HudRect, 0x10);

// ============================================================================
// Base Draw Command + HUD / Render Draw Commands (0x007C0940..0x007C1413)
// ============================================================================
struct CBaseDC
{
    void*    vftable;   // +0x00
    uint32_t m_nHeader; // +0x04 (bits 0..13 = command sequence ID from dword_F1023C)
};
VALIDATE_SIZE(CBaseDC, 0x08);
VALIDATE_OFFSET(CBaseDC, m_nHeader, 0x04);

struct CSetupDefLight : CBaseDC
{
    uint8_t pad08[0x08]; // +0x08
    HudVec4 m_vVec0;     // +0x10
    HudVec4 m_vVec1;     // +0x20
    HudVec4 m_vVec2;     // +0x30
    HudVec4 m_vVec3;     // +0x40
    int32_t m_nType;     // +0x50
    float   m_fUnk54;    // +0x54
    float   m_fUnk58;    // +0x58
    float   m_fUnk5C;    // +0x5C
    int32_t m_nFlags;    // +0x60

    // 0x007C0940
    CSetupDefLight* Construct(
        int32_t        type,
        const HudVec4* pVec0,
        float          fUnk54,
        const HudVec4* pVec1,
        const HudVec4* pVec2,
        float          fUnk58,
        float          fUnk5C,
        const HudVec4* pVec3,
        int32_t        flags);
};
VALIDATE_SIZE(CSetupDefLight, 0x64);
VALIDATE_OFFSET(CSetupDefLight, m_vVec0, 0x10);
VALIDATE_OFFSET(CSetupDefLight, m_nType, 0x50);
VALIDATE_OFFSET(CSetupDefLight, m_nFlags, 0x60);

struct CClearRenderTargetDC : CBaseDC
{
    uint32_t m_nColor;       // +0x08
    float    m_fDepth;       // +0x0C
    uint32_t m_nStencil;     // +0x10
    uint8_t  m_bClearColor;  // +0x14
    uint8_t  m_bClearDepth;  // +0x15
    uint8_t  m_bClearStencil;// +0x16
    uint8_t  pad17;          // +0x17

    // 0x007C0A20
    CClearRenderTargetDC* Construct(
        bool     bClearColor,
        uint32_t nColor,
        bool     bClearDepth,
        float    fDepth,
        bool     bClearStencil,
        uint32_t nStencil);
};
VALIDATE_SIZE(CClearRenderTargetDC, 0x18);
VALIDATE_OFFSET(CClearRenderTargetDC, m_nColor, 0x08);
VALIDATE_OFFSET(CClearRenderTargetDC, m_bClearColor, 0x14);

struct CRenderFontBufferDC : CBaseDC
{
    int32_t m_nByteSize; // +0x08

    // 0x007C0A80
    CRenderFontBufferDC* Construct(const void* pStart, const void* pEnd);
};
VALIDATE_SIZE(CRenderFontBufferDC, 0x0C);
VALIDATE_OFFSET(CRenderFontBufferDC, m_nByteSize, 0x08);

struct CHud_RenderBarDC : CBaseDC
{
    HudVec2  m_vPos;      // +0x08
    HudVec2  m_vSize;     // +0x10
    float    m_fProgress; // +0x18
    uint8_t  m_bUnk1C;    // +0x1C
    uint8_t  pad1D[3];    // +0x1D
    uint32_t m_nColor;    // +0x20

    // 0x007C0B00
    CHud_RenderBarDC* Construct(const HudVec2* pPos, const HudVec2* pSize, float fProgress, bool bUnk, uint32_t nColor);
};
VALIDATE_SIZE(CHud_RenderBarDC, 0x24);
VALIDATE_OFFSET(CHud_RenderBarDC, m_vPos, 0x08);
VALIDATE_OFFSET(CHud_RenderBarDC, m_fProgress, 0x18);
VALIDATE_OFFSET(CHud_RenderBarDC, m_nColor, 0x20);

struct CHud_RenderSpriteDC : CBaseDC
{
    HudVec2  m_vPos;       // +0x08
    HudVec2  m_vSize;      // +0x10
    int32_t  m_nSpriteIdx; // +0x18
    uint32_t m_nColor;     // +0x1C
    int32_t  m_nUnk20;     // +0x20
    int32_t  m_nUnk24;     // +0x24
    int32_t  m_nUnk28;     // +0x28

    // 0x007C0B80
    CHud_RenderSpriteDC* Construct(
        const HudVec2* pPos,
        const HudVec2* pSize,
        int32_t        spriteIdx,
        uint32_t       nColor,
        int32_t        unk20,
        int32_t        unk24,
        int32_t        unk28);
};
VALIDATE_SIZE(CHud_RenderSpriteDC, 0x2C);
VALIDATE_OFFSET(CHud_RenderSpriteDC, m_nSpriteIdx, 0x18);
VALIDATE_OFFSET(CHud_RenderSpriteDC, m_nColor, 0x1C);
VALIDATE_OFFSET(CHud_RenderSpriteDC, m_nUnk28, 0x28);

struct CHud_RenderWindowDC : CBaseDC
{
    HudVec2  m_vPos;   // +0x08
    HudVec2  m_vSize;  // +0x10
    uint32_t m_nColor; // +0x18

    // 0x007C0C00
    CHud_RenderWindowDC* Construct(const HudVec2* pPos, const HudVec2* pSize, uint32_t nColor);
};
VALIDATE_SIZE(CHud_RenderWindowDC, 0x1C);
VALIDATE_OFFSET(CHud_RenderWindowDC, m_nColor, 0x18);

struct CDrawRadarMapSectionDC : CBaseDC
{
    uint8_t  pad08[0x08]; // +0x08
    HudVec4  m_aVerts[4]; // +0x10
    HudVec2  m_aUVs[4];   // +0x50
    void*    m_pTexture;  // +0x70
    uint32_t m_nColor;    // +0x74

    // 0x007C0C60
    CDrawRadarMapSectionDC* Construct(const HudVec4* pVerts, const HudVec2* pUVs, void* pTexture, uint32_t nColor);
};
VALIDATE_SIZE(CDrawRadarMapSectionDC, 0x78);
VALIDATE_OFFSET(CDrawRadarMapSectionDC, m_aVerts, 0x10);
VALIDATE_OFFSET(CDrawRadarMapSectionDC, m_aUVs, 0x50);
VALIDATE_OFFSET(CDrawRadarMapSectionDC, m_pTexture, 0x70);
VALIDATE_OFFSET(CDrawRadarMapSectionDC, m_nColor, 0x74);

struct CDrawRadioHudTextDC : CBaseDC
{
    HudVec2  m_aVerts[4]; // +0x08
    void*    m_pTexture;  // +0x28
    uint32_t m_nColor;    // +0x2C

    // 0x007C0D70
    CDrawRadioHudTextDC* Construct(const HudVec2* pVerts, void* pTexture, uint32_t nColor);
};
VALIDATE_SIZE(CDrawRadioHudTextDC, 0x30);
VALIDATE_OFFSET(CDrawRadioHudTextDC, m_pTexture, 0x28);
VALIDATE_OFFSET(CDrawRadioHudTextDC, m_nColor, 0x2C);

struct CDrawRadarCircleDC : CBaseDC
{
    HudVec2  m_vPos;   // +0x08
    HudVec2  m_vSize;  // +0x10
    uint32_t m_nColor; // +0x18

    // 0x007C0E00
    CDrawRadarCircleDC* Construct(const HudVec2* pPos, const HudVec2* pSize, uint32_t nColor);
};
VALIDATE_SIZE(CDrawRadarCircleDC, 0x1C);
VALIDATE_OFFSET(CDrawRadarCircleDC, m_nColor, 0x18);

struct CDrawTriShapeDC : CBaseDC
{
    HudVec2  m_aVerts[6];  // +0x08
    HudVec2  m_aUVs[6];    // +0x38
    void*    m_pTexture;   // +0x68
    uint32_t m_nColor;     // +0x6C
    uint32_t m_nNumVerts;  // +0x70
    int32_t  m_nDrawMode;  // +0x74

    // 0x007C0E60
    CDrawTriShapeDC* Construct(
        const HudVec2* pVerts,
        const HudVec2* pUVs,
        void*          pTexture,
        uint32_t       nColor,
        int32_t        drawMode,
        uint32_t       numVerts);
};
VALIDATE_SIZE(CDrawTriShapeDC, 0x78);
VALIDATE_OFFSET(CDrawTriShapeDC, m_aUVs, 0x38);
VALIDATE_OFFSET(CDrawTriShapeDC, m_pTexture, 0x68);
VALIDATE_OFFSET(CDrawTriShapeDC, m_nNumVerts, 0x70);
VALIDATE_OFFSET(CDrawTriShapeDC, m_nDrawMode, 0x74);

struct CDrawSpriteDC : CBaseDC
{
    HudVec2  m_aVerts[4]; // +0x08
    void*    m_pTexture;  // +0x28
    uint32_t m_nColor;    // +0x2C

    // 0x007C0F00
    CDrawSpriteDC* Construct(
        const HudVec2* pV0,
        const HudVec2* pV1,
        const HudVec2* pV2,
        const HudVec2* pV3,
        uint32_t       nColor,
        void*          pTexture);
};
VALIDATE_SIZE(CDrawSpriteDC, 0x30);
VALIDATE_OFFSET(CDrawSpriteDC, m_pTexture, 0x28);
VALIDATE_OFFSET(CDrawSpriteDC, m_nColor, 0x2C);

struct CDrawSpriteInPerspectiveDC : CBaseDC
{
    uint8_t  pad08[0x08]; // +0x08
    HudVec4  m_aVerts[4]; // +0x10
    void*    m_pTexture;  // +0x50
    uint32_t m_nColor;    // +0x54

    // 0x007C0F80
    CDrawSpriteInPerspectiveDC* Construct(
        const HudVec4* pV0,
        const HudVec4* pV1,
        const HudVec4* pV2,
        const HudVec4* pV3,
        uint32_t       nColor,
        void*          pTexture);
};
VALIDATE_SIZE(CDrawSpriteInPerspectiveDC, 0x58);
VALIDATE_OFFSET(CDrawSpriteInPerspectiveDC, m_aVerts, 0x10);
VALIDATE_OFFSET(CDrawSpriteInPerspectiveDC, m_pTexture, 0x50);
VALIDATE_OFFSET(CDrawSpriteInPerspectiveDC, m_nColor, 0x54);

struct CDrawSpriteUVDC : CBaseDC
{
    HudVec2  m_aVerts[4]; // +0x08
    HudVec2  m_aUVs[4];   // +0x28
    void*    m_pTexture;  // +0x48
    uint32_t m_nColor;    // +0x4C

    // 0x007C1050
    CDrawSpriteUVDC* Construct(
        const HudVec2* pV0,
        const HudVec2* pV1,
        const HudVec2* pV2,
        const HudVec2* pV3,
        const HudVec2* pUV0,
        const HudVec2* pUV1,
        const HudVec2* pUV2,
        const HudVec2* pUV3,
        uint32_t       nColor,
        void*          pTexture);
};
VALIDATE_SIZE(CDrawSpriteUVDC, 0x50);
VALIDATE_OFFSET(CDrawSpriteUVDC, m_aUVs, 0x28);
VALIDATE_OFFSET(CDrawSpriteUVDC, m_pTexture, 0x48);
VALIDATE_OFFSET(CDrawSpriteUVDC, m_nColor, 0x4C);

struct CDrawRectDC : CBaseDC
{
    HudRect  m_Rect;   // +0x08
    uint32_t m_nColor; // +0x18

    // 0x007C1110
    CDrawRectDC* Construct(const HudRect* pRect, uint32_t nColor);
};
VALIDATE_SIZE(CDrawRectDC, 0x1C);
VALIDATE_OFFSET(CDrawRectDC, m_Rect, 0x08);
VALIDATE_OFFSET(CDrawRectDC, m_nColor, 0x18);

struct CDrawCurvedWindowDC : CBaseDC
{
    HudVec2  m_vPos;    // +0x08
    float    m_fWidth;  // +0x10
    float    m_fHeight; // +0x14
    uint32_t m_nColor;  // +0x18

    // 0x007C1190
    CDrawCurvedWindowDC* Construct(const HudVec2* pPos, float fWidth, float fHeight, uint32_t nColor);
};
VALIDATE_SIZE(CDrawCurvedWindowDC, 0x1C);
VALIDATE_OFFSET(CDrawCurvedWindowDC, m_fWidth, 0x10);
VALIDATE_OFFSET(CDrawCurvedWindowDC, m_nColor, 0x18);

struct CDrawPolyLoadingClockDC : CBaseDC
{
    HudVec2  m_aVerts[5]; // +0x08
    void*    m_pTexture;  // +0x30
    uint32_t m_nColor;    // +0x34
    int32_t  m_nNumVerts; // +0x38

    // 0x007C11F0
    CDrawPolyLoadingClockDC* Construct(
        const HudVec2* pV0,
        const HudVec2* pV1,
        const HudVec2* pV2,
        const HudVec2* pV3,
        const HudVec2* pV4,
        void*          pTexture,
        uint32_t       nColor,
        int32_t        numVerts);
};
VALIDATE_SIZE(CDrawPolyLoadingClockDC, 0x3C);
VALIDATE_OFFSET(CDrawPolyLoadingClockDC, m_pTexture, 0x30);
VALIDATE_OFFSET(CDrawPolyLoadingClockDC, m_nNumVerts, 0x38);

struct CDrawSpritePerspDC : CBaseDC
{
    uint8_t  pad08[0x08]; // +0x08
    HudVec4  m_aVerts[4]; // +0x10
    void*    m_pTexture;  // +0x50
    uint32_t m_nColor;    // +0x54

    // 0x007C12A0
    CDrawSpritePerspDC* Construct(
        const HudVec4* pV0,
        const HudVec4* pV1,
        const HudVec4* pV2,
        const HudVec4* pV3,
        uint32_t       nColor,
        void*          pTexture);
};
VALIDATE_SIZE(CDrawSpritePerspDC, 0x58);
VALIDATE_OFFSET(CDrawSpritePerspDC, m_aVerts, 0x10);
VALIDATE_OFFSET(CDrawSpritePerspDC, m_pTexture, 0x50);
VALIDATE_OFFSET(CDrawSpritePerspDC, m_nColor, 0x54);

struct CCreateRenderListGroupDC : CBaseDC
{
    uint32_t m_nGroup0; // +0x08
    uint32_t m_nGroup1; // +0x0C
    uint32_t m_nGroup2; // +0x10
    uint32_t m_nGroup3; // +0x14

    // 0x007C1390
    CCreateRenderListGroupDC* Construct();
};
VALIDATE_SIZE(CCreateRenderListGroupDC, 0x18);
VALIDATE_OFFSET(CCreateRenderListGroupDC, m_nGroup0, 0x08);
VALIDATE_OFFSET(CCreateRenderListGroupDC, m_nGroup3, 0x14);

// ============================================================================
// CDrawListMap (atMap<uint32_t, uint32_t>) & CDrawListMgr (0x010FAF88)
// ============================================================================
struct CDrawListMapEntry
{
    uint32_t           key;   // +0x00
    uint32_t           value; // +0x04
    CDrawListMapEntry* next;  // +0x08
};
VALIDATE_SIZE(CDrawListMapEntry, 0x0C);

struct CDrawListMap
{
    CDrawListMapEntry** m_ppBuckets;   // +0x00
    uint16_t            m_nNumBuckets; // +0x04
    uint16_t            m_nNumEntries; // +0x06
    uint8_t             pad08[4];      // +0x08

    // 0x007C14E0
    void Kill();
    // 0x007C1540
    uint32_t* Access(const uint32_t* pKey);
};
VALIDATE_SIZE(CDrawListMap, 0x0C);
VALIDATE_OFFSET(CDrawListMap, m_nNumBuckets, 0x04);
VALIDATE_OFFSET(CDrawListMap, m_nNumEntries, 0x06);

struct CDrawListMgr
{
    void*        m_pBuffer0;           // +0x00
    void*        m_pBuffer1;           // +0x04
    uint8_t      m_bBufferReady[2];    // +0x08
    uint8_t      pad0A[2];             // +0x0A
    void*        m_pAuxBuffer;         // +0x0C
    int32_t      m_nRenderBufferIdx;   // +0x10
    int32_t      m_nUpdateBufferIdx;   // +0x14 (0x010FAF9C)
    uint32_t     m_nUnk18;             // +0x18
    uint32_t     m_nUnk1C;             // +0x1C
    uint8_t      pad20[0x10];          // +0x20
    CDrawListMap m_Map1;               // +0x30
    CDrawListMap m_Map2;               // +0x3C
    uint8_t      m_aSlotData[2][1024]; // +0x48 (0x010FAFD0)
    uint8_t      m_aSlotReady[2];      // +0x848
    uint8_t      pad84A[2];            // +0x84A

    static CDrawListMgr& Get();

    // 0x007C1590
    static void* __stdcall AllocStatic(uint32_t nSize, int32_t unused1, int32_t unused2);
    // 0x007C15B0
    void Shutdown();
    // 0x007C1600
    void Reset();
    // 0x007C1630
    void FlipBuffers();
    // 0x007C16A0
    int32_t FindInMap1(uint32_t key);
    // 0x007C16F0
    int32_t FindInMap2(uint32_t key);
};
VALIDATE_SIZE(CDrawListMgr, 0x84C);
VALIDATE_OFFSET(CDrawListMgr, m_pAuxBuffer, 0x0C);
VALIDATE_OFFSET(CDrawListMgr, m_nRenderBufferIdx, 0x10);
VALIDATE_OFFSET(CDrawListMgr, m_nUpdateBufferIdx, 0x14);
VALIDATE_OFFSET(CDrawListMgr, m_Map1, 0x30);
VALIDATE_OFFSET(CDrawListMgr, m_Map2, 0x3C);
VALIDATE_OFFSET(CDrawListMgr, m_aSlotData, 0x48);
VALIDATE_OFFSET(CDrawListMgr, m_aSlotReady, 0x848);

// ============================================================================
// Entity / Frag / Ped Skeleton & Viewport Render Helpers
// ============================================================================
struct CDrawEntityHelper
{
    uint8_t pad00[0x08]; // +0x00
    void*   m_pTarget;   // +0x08

    // 0x007C1420
    void Draw();
};
VALIDATE_SIZE(CDrawEntityHelper, 0x0C);
VALIDATE_OFFSET(CDrawEntityHelper, m_pTarget, 0x08);

struct SPedDrawParams
{
    void*    m_pDrawable;    // +0x00
    void*    m_pSkeleton;    // +0x04
    uint32_t m_nPackedFlags; // +0x08
};
VALIDATE_SIZE(SPedDrawParams, 0x0C);

struct CViewportOrthoBlock
{
    uint32_t m_aHeader[6];  // +0x00
    uint8_t  pad18[0x08];   // +0x18
    HudVec4  m_vVec;        // +0x20
    uint32_t m_aTail[4];    // +0x30
};
VALIDATE_SIZE(CViewportOrthoBlock, 0x40);
VALIDATE_OFFSET(CViewportOrthoBlock, m_vVec, 0x20);
VALIDATE_OFFSET(CViewportOrthoBlock, m_aTail, 0x30);

struct CViewportOrthoParams
{
    CViewportOrthoBlock m_Block0; // +0x00
    CViewportOrthoBlock m_Block1; // +0x40
    uint8_t             m_nFlags; // +0x80
    uint8_t             pad81[3]; // +0x81

    // 0x007C2490
    CViewportOrthoParams* CopyFrom(const CViewportOrthoParams* pSrc);
};
VALIDATE_SIZE(CViewportOrthoParams, 0x84);
VALIDATE_OFFSET(CViewportOrthoParams, m_Block0, 0x00);
VALIDATE_OFFSET(CViewportOrthoParams, m_Block1, 0x40);
VALIDATE_OFFSET(CViewportOrthoParams, m_nFlags, 0x80);

namespace CHud
{
    // 0x007C0430
    void __cdecl DrawFragChildPart(
        int32_t  childIdx,
        void*    pFragDrawable,
        void*    pSkeleton,
        uint64_t skipMask,
        int32_t  drawFlags,
        bool     bUseSecondLod);

    // 0x007C05D0
    void __cdecl BuildFragDamageMasks(void* pFragInst, uint64_t* pOutDamagedMask, uint64_t* pOutBrokenMask);

    // 0x007C06D0
    void __cdecl DrawFragDrawable(
        void*              pFragInfo,
        void*              pSkeleton,
        const HudMatrix34* pMat,
        uint64_t           damagedMask,
        uint64_t           brokenMask,
        float*             pOutDist,
        uint8_t            flags);

    // 6-byte leaf DrawCommand ID/size getters (naked to preserve ECX/EDX)
    // 0x007C0B70 -> 0x37 (55)
    int32_t GetCommandId_37_Impl();
    // 0x007C0D60 -> 0x3B (59)
    int32_t GetCommandId_3B_Impl();
    // 0x007C0DF0 -> 0x74 (116)
    int32_t GetCommandId_74_Impl();
    // 0x007C1290 -> 0x70 (112)
    int32_t GetCommandId_70_Impl();
    // 0x007C1370 -> 0x60 (96)
    int32_t GetCommandId_60_Impl();
    // 0x007C1380 -> 0x42 (66)
    int32_t GetCommandId_42_Impl();

    // 0x007C1740
    void __cdecl RenderPedSkeletonWithScales(
        void*    pDrawable,
        void*    pSkeleton,
        uint16_t modelIndex,
        int32_t  drawFlags,
        float    fScaleFactor);

    // 0x007C2400
    void __cdecl RenderPedSkeletonCallback(const SPedDrawParams* pParams);

    void InstallHooks();
}
