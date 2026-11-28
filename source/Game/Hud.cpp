#include "StdInc.h"
#include "Game/Hud.h"
#include "Core/Hook.h"
#include "Core/Log.h"

#include <cmath>
#include <cstring>

// ============================================================================
// CDrawListMgr singleton accessor
// ============================================================================
CDrawListMgr& CDrawListMgr::Get()
{
    return Core::StaticRef<CDrawListMgr>(0x010FAF88);
}

// ============================================================================
// 0x007C0430 — CHud::DrawFragChildPart
// ============================================================================
void __cdecl CHud::DrawFragChildPart(
    int32_t  childIdx,
    void*    pFragDrawable,
    void*    pSkeleton,
    uint64_t skipMask,
    int32_t  drawFlags,
    bool     bUseSecondLod)
{
    if (childIdx <= -1)
        return;

    const uint64_t childBit = 1ULL << static_cast<uint32_t>(childIdx);
    if ((skipMask & childBit) != 0)
        return;

    uint8_t* pFragType = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(pFragDrawable) + 0x08);
    uint8_t** ppChildren = *reinterpret_cast<uint8_t***>(pFragType + 0xD4);
    uint8_t* pChild = ppChildren[childIdx];
    uint8_t* pChildDrawable = *reinterpret_cast<uint8_t**>(pChild + 0x90);
    if (!pChildDrawable)
        return;

    if (*reinterpret_cast<float*>(pChildDrawable + 0x70) == 0.0f)
        return;

    const int32_t boneIdx = *reinterpret_cast<int16_t*>(pChild + 0x0E);

    alignas(16) HudMatrix34 mat;
    Core::Hook::CallMethod<void>(0x00636BE0, pSkeleton, &mat, boneIdx);

    uint8_t* pCommonDrawable = *reinterpret_cast<uint8_t**>(pFragType + 0xB4);
    uint8_t* pGroupArray = **reinterpret_cast<uint8_t***>(pCommonDrawable + 0x0C);
    const float* pOffset = reinterpret_cast<const float*>(pGroupArray + boneIdx * 0xE0 + 0x60);

    const float ox = pOffset[0];
    const float oy = pOffset[1];
    const float oz = pOffset[2];

    mat.d.x += mat.c.x * oz + mat.b.x * oy + mat.a.x * ox;
    mat.d.y += mat.c.y * oz + mat.a.y * ox + mat.b.y * oy;
    mat.d.z += mat.c.z * oz + mat.a.z * ox + mat.b.z * oy;

    alignas(16) HudMatrix34 tmpMat;
    Core::Hook::CallMethod<void>(0x00441ED0, &tmpMat, &mat);
    Core::Hook::CallMethod<void>(0x00441ED0, &tmpMat, &mat);

    void*** ppLodGroup = *reinterpret_cast<void****>(pChildDrawable + 0x40);
    if (!ppLodGroup)
        return;

    void** pLods = *ppLodGroup;
    void* pLod = pLods[bUseSecondLod ? 1 : 0];
    if (!pLod)
        return;

    void* pGrcState = Core::StaticRef<void*>(0x018A86BC);
    Core::Hook::CallMethod<void>(0x0062EA40, pGrcState, &mat);

    void* pShaderGroup = *reinterpret_cast<void**>(pChildDrawable + 0x08);
    Core::Hook::CallMethod<void>(0x00632B30, pLod, pShaderGroup, drawFlags, 0);
}

// ============================================================================
// 0x007C05D0 — CHud::BuildFragDamageMasks
// ============================================================================
void __cdecl CHud::BuildFragDamageMasks(void* pFragInst, uint64_t* pOutDamagedMask, uint64_t* pOutBrokenMask)
{
    uint8_t* pInstBytes = reinterpret_cast<uint8_t*>(pFragInst);
    uint8_t* pCacheEntry = *reinterpret_cast<uint8_t**>(pInstBytes + 0x64);
    uint8_t* pHierInst = pCacheEntry ? (pCacheEntry + 0x100) : nullptr;

    // ASM: mov ecx, [esp+0Ch+arg_0]; call sub_51DDD0
    uint8_t* pFragType = Core::Hook::CallMethod<uint8_t*>(0x0051DDD0, pFragInst);

    *pOutDamagedMask = 0;
    *pOutBrokenMask  = 0;

    const uint32_t numChildren = pFragType[0x1F3];
    for (uint32_t i = 0; i < numChildren; ++i)
    {
        uint8_t** ppChildren = *reinterpret_cast<uint8_t***>(pFragType + 0xD4);
        const uint32_t groupIdx = ppChildren[i][0x0C];

        if (pHierInst)
        {
            const uint32_t* pBrokenBits = **reinterpret_cast<const uint32_t* const**>(pHierInst + 0x0C);
            if ((pBrokenBits[groupIdx >> 5] & (1u << (groupIdx & 0x1Fu))) != 0)
            {
                *pOutBrokenMask |= (1ULL << i);
            }
            else
            {
                const float* pGroupHealths = *reinterpret_cast<const float* const*>(pHierInst + 0x04);
                if (pGroupHealths[groupIdx] < 0.0f)
                    *pOutDamagedMask |= (1ULL << i);
            }
        }
        else if (*reinterpret_cast<const float*>(pInstBytes + 0x68) < 0.0f)
        {
            *pOutDamagedMask |= (1ULL << i);
        }
    }
}

// ============================================================================
// 0x007C06D0 — CHud::DrawFragDrawable
// ============================================================================
void __cdecl CHud::DrawFragDrawable(
    void*              pFragInfo,
    void*              pSkeleton,
    const HudMatrix34* pMat,
    uint64_t           damagedMask,
    uint64_t           brokenMask,
    float*             pOutDist,
    uint8_t            flags)
{
    uint8_t* pFragType = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(pFragInfo) + 0x08);
    if (!pFragType)
        return;

    uint8_t* pCommonDrawable = *reinterpret_cast<uint8_t**>(pFragType + 0xB4);
    const int32_t bucketMask = *reinterpret_cast<int32_t*>(pFragType + 0x1E4);

    if (Core::Hook::CallMethod<bool>(0x00520D40, pFragType))
    {
        uint8_t* pDrawMgr = Core::StaticRef<uint8_t*>(0x018A8408);
        uint8_t* pLodDist = Core::StaticRef<uint8_t*>(0x019AC950);

        const float dx = pMat->d.x - *reinterpret_cast<float*>(pDrawMgr + 0x120);
        const float dy = pMat->d.y - *reinterpret_cast<float*>(pDrawMgr + 0x124);
        const float dz = pMat->d.z - *reinterpret_cast<float*>(pDrawMgr + 0x128);
        const float distSq = (dz * dz + dy * dy) + dx * dx;
        const float maxDist = *reinterpret_cast<float*>(pLodDist + 0x08) + *reinterpret_cast<float*>(pCommonDrawable + 0x70);

        if (maxDist * maxDist > distSq)
        {
            *pOutDist = ((flags & 8u) != 0) ? 0.0f : std::sqrt(distSq);
            if ((flags & 0x40u) != 0 && Core::StaticRef<uint8_t>(0x018A8635) != 0)
                Core::Hook::CallMethod<void>(0x007BF9F0, pDrawMgr, pCommonDrawable, pMat, pSkeleton, bucketMask, *pOutDist);
            else
                Core::Hook::CallMethod<void>(0x00520180, pDrawMgr, pCommonDrawable, pMat, pSkeleton, bucketMask, *pOutDist);
        }
        return;
    }

    uint8_t* pDrawMgr = Core::StaticRef<uint8_t*>(0x018A8408);
    const float dx = pMat->d.x - *reinterpret_cast<float*>(pDrawMgr + 0x120);
    const float dy = pMat->d.y - *reinterpret_cast<float*>(pDrawMgr + 0x124);
    const float dz = pMat->d.z - *reinterpret_cast<float*>(pDrawMgr + 0x128);
    float dist = std::sqrt((dz * dz + dy * dy) + dx * dx);

    uint8_t* pLodDist = Core::StaticRef<uint8_t*>(0x019AC950);
    if (pLodDist)
        dist += *reinterpret_cast<float*>(pLodDist + 0x04);
    *pOutDist = dist;

    const uint32_t numChildren = pFragType[0x1F3];
    for (uint32_t i = 0; i < numChildren; ++i)
    {
        uint8_t** ppChildren = *reinterpret_cast<uint8_t***>(pFragType + 0xD4);
        uint8_t* pChild = ppChildren[i];
        const uint64_t bit = 1ULL << i;

        if ((brokenMask & bit) != 0)
            continue;

        uint8_t* pChildDrawable = nullptr;
        if ((damagedMask & bit) != 0 && *reinterpret_cast<uint8_t**>(pChild + 0x94) != nullptr)
            pChildDrawable = *reinterpret_cast<uint8_t**>(pChild + 0x94);
        else
            pChildDrawable = *reinterpret_cast<uint8_t**>(pChild + 0x90);

        if (!pChildDrawable)
            continue;

        pLodDist = Core::StaticRef<uint8_t*>(0x019AC950);
        if (pLodDist && (*reinterpret_cast<float*>(pLodDist + 0x08) + *reinterpret_cast<float*>(pChildDrawable + 0x70)) <= *pOutDist)
            continue;

        if ((flags & 8u) != 0)
            *pOutDist = 0.0f;

        // Raw ASM 0x007C08E5..0x007C090B:
        // Calls *(Fn*)(pDrawMgr + 0x37C + 0x0C)(pDrawMgr + 0x37C, pChildDrawable, pMat, pSkeleton, bucketMask, *pOutDist)
        uint8_t* pSubMgr = Core::StaticRef<uint8_t*>(0x018A8408) + 0x37C;
        using DrawChildFn = void(__cdecl*)(void*, void*, const HudMatrix34*, void*, int32_t, float);
        DrawChildFn fn = *reinterpret_cast<DrawChildFn*>(pSubMgr + 0x0C);
        fn(pSubMgr, pChildDrawable, pMat, pSkeleton, bucketMask, *pOutDist);
    }
}

// ============================================================================
// Draw Command Constructors (0x007C0940..0x007C1413)
// NOTA: CBaseDC ve alt siniflarin vtable adresleri (??_7...@@6B@) ve TlsIndex
// adresi pakette verilmedigi icin tum constructor'lar orijinale delege edilir
// (hook kurulmaz). Tam tersine muhendislik govdeleri referans olarak eklenmistir.
// ============================================================================

// 0x007C0940 — CSetupDefLight::Construct
CSetupDefLight* CSetupDefLight::Construct(
    int32_t        type,
    const HudVec4* pVec0,
    float          fUnk54,
    const HudVec4* pVec1,
    const HudVec4* pVec2,
    float          fUnk58,
    float          fUnk5C,
    const HudVec4* pVec3,
    int32_t        flags)
{
    // Reversed layout (pending ??_7CSetupDefLight@@6B@ vtable address):
    // m_nHeader ^= (dword_F1023C++ ^ m_nHeader) & 0x3FFF;
    // m_nType = type; m_vVec0 = *pVec0; m_fUnk54 = fUnk54;
    // m_vVec1 = *pVec1; m_vVec2 = *pVec2; m_fUnk58 = fUnk58;
    // m_fUnk5C = fUnk5C; m_vVec3 = *pVec3; m_nFlags = flags;
    return Core::Hook::CallMethod<CSetupDefLight*>(
        0x007C0940, this, type, pVec0, fUnk54, pVec1, pVec2, fUnk58, fUnk5C, pVec3, flags);
}

// 0x007C0A20 — CClearRenderTargetDC::Construct
CClearRenderTargetDC* CClearRenderTargetDC::Construct(
    bool     bClearColor,
    uint32_t nColor,
    bool     bClearDepth,
    float    fDepth,
    bool     bClearStencil,
    uint32_t nStencil)
{
    // Reversed layout (pending ??_7CClearRenderTargetDC@@6B@ vtable address):
    // m_bClearColor = bClearColor; m_nColor = nColor; m_bClearDepth = bClearDepth;
    // m_fDepth = fDepth; m_bClearStencil = bClearStencil; m_nStencil = nStencil;
    return Core::Hook::CallMethod<CClearRenderTargetDC*>(
        0x007C0A20, this, bClearColor, nColor, bClearDepth, fDepth, bClearStencil, nStencil);
}

// 0x007C0A80 — CRenderFontBufferDC::Construct
CRenderFontBufferDC* CRenderFontBufferDC::Construct(const void* pStart, const void* pEnd)
{
    // Reversed layout (pending ??_7CRenderFontBufferDC@@6B@ & TlsIndex address):
    // Temporarily swaps TLS[TlsIndex]+8 to 0x00F10244, computes byteSize = 2 * ((pEnd - pStart) >> 1),
    // allocates/copies via CDrawListMgr::Alloc (0x007BFA20) if non-zero, restores TLS slot.
    return Core::Hook::CallMethod<CRenderFontBufferDC*>(0x007C0A80, this, pStart, pEnd);
}

// 0x007C0B00 — CHud_RenderBarDC::Construct
CHud_RenderBarDC* CHud_RenderBarDC::Construct(const HudVec2* pPos, const HudVec2* pSize, float fProgress, bool bUnk, uint32_t nColor)
{
    // Reversed layout (pending ??_7CHud_RenderBarDC@@6B@ vtable address):
    // m_vPos = *pPos; m_vSize = *pSize; m_fProgress = fProgress; m_bUnk1C = bUnk; m_nColor = nColor;
    return Core::Hook::CallMethod<CHud_RenderBarDC*>(0x007C0B00, this, pPos, pSize, fProgress, bUnk, nColor);
}

// 0x007C0B80 — CHud_RenderSpriteDC::Construct
CHud_RenderSpriteDC* CHud_RenderSpriteDC::Construct(
    const HudVec2* pPos,
    const HudVec2* pSize,
    int32_t        spriteIdx,
    uint32_t       nColor,
    int32_t        unk20,
    int32_t        unk24,
    int32_t        unk28)
{
    // Reversed layout (pending ??_7CHud_RenderSpriteDC@@6B@ vtable address):
    // m_vPos = *pPos; m_vSize = *pSize; m_nSpriteIdx = spriteIdx; m_nColor = nColor;
    // m_nUnk20 = unk20; m_nUnk24 = unk24; m_nUnk28 = unk28;
    return Core::Hook::CallMethod<CHud_RenderSpriteDC*>(
        0x007C0B80, this, pPos, pSize, spriteIdx, nColor, unk20, unk24, unk28);
}

// 0x007C0C00 — CHud_RenderWindowDC::Construct
CHud_RenderWindowDC* CHud_RenderWindowDC::Construct(const HudVec2* pPos, const HudVec2* pSize, uint32_t nColor)
{
    // Reversed layout (pending ??_7CHud_RenderWindowDC@@6B@ vtable address):
    // m_vPos = *pPos; m_vSize = *pSize; m_nColor = nColor;
    return Core::Hook::CallMethod<CHud_RenderWindowDC*>(0x007C0C00, this, pPos, pSize, nColor);
}

// 0x007C0C60 — CDrawRadarMapSectionDC::Construct
CDrawRadarMapSectionDC* CDrawRadarMapSectionDC::Construct(const HudVec4* pVerts, const HudVec2* pUVs, void* pTexture, uint32_t nColor)
{
    // Reversed layout (pending ??_7CDrawRadarMapSectionDC@@6B@ vtable address):
    // Copies 4 HudVec4 verts (+0x10), 4 HudVec2 UVs (+0x50), m_pTexture (+0x70), m_nColor (+0x74).
    return Core::Hook::CallMethod<CDrawRadarMapSectionDC*>(0x007C0C60, this, pVerts, pUVs, pTexture, nColor);
}

// 0x007C0D70 — CDrawRadioHudTextDC::Construct
CDrawRadioHudTextDC* CDrawRadioHudTextDC::Construct(const HudVec2* pVerts, void* pTexture, uint32_t nColor)
{
    // Reversed layout (pending ??_7CDrawRadioHudTextDC@@6B@ vtable address):
    // Copies 4 HudVec2 verts (+0x08), m_pTexture (+0x28), m_nColor (+0x2C).
    return Core::Hook::CallMethod<CDrawRadioHudTextDC*>(0x007C0D70, this, pVerts, pTexture, nColor);
}

// 0x007C0E00 — CDrawRadarCircleDC::Construct
CDrawRadarCircleDC* CDrawRadarCircleDC::Construct(const HudVec2* pPos, const HudVec2* pSize, uint32_t nColor)
{
    // Reversed layout (pending ??_7CDrawRadarCircleDC@@6B@ vtable address):
    // m_vPos = *pPos; m_vSize = *pSize; m_nColor = nColor;
    return Core::Hook::CallMethod<CDrawRadarCircleDC*>(0x007C0E00, this, pPos, pSize, nColor);
}

// 0x007C0E60 — CDrawTriShapeDC::Construct
CDrawTriShapeDC* CDrawTriShapeDC::Construct(
    const HudVec2* pVerts,
    const HudVec2* pUVs,
    void*          pTexture,
    uint32_t       nColor,
    int32_t        drawMode,
    uint32_t       numVerts)
{
    // Reversed layout (pending ??_7CDrawTriShapeDC@@6B@ vtable address):
    // Copies numVerts pairs of m_aVerts[i] and m_aUVs[i], m_pTexture, m_nColor, m_nNumVerts, m_nDrawMode.
    return Core::Hook::CallMethod<CDrawTriShapeDC*>(
        0x007C0E60, this, pVerts, pUVs, pTexture, nColor, drawMode, numVerts);
}

// 0x007C0F00 — CDrawSpriteDC::Construct
CDrawSpriteDC* CDrawSpriteDC::Construct(
    const HudVec2* pV0,
    const HudVec2* pV1,
    const HudVec2* pV2,
    const HudVec2* pV3,
    uint32_t       nColor,
    void*          pTexture)
{
    // Reversed layout (pending ??_7CDrawSpriteDC@@6B@ vtable address):
    // m_aVerts[0..3] = {*pV0..*pV3}; m_pTexture = pTexture; m_nColor = nColor;
    return Core::Hook::CallMethod<CDrawSpriteDC*>(0x007C0F00, this, pV0, pV1, pV2, pV3, nColor, pTexture);
}

// 0x007C0F80 — CDrawSpriteInPerspectiveDC::Construct
CDrawSpriteInPerspectiveDC* CDrawSpriteInPerspectiveDC::Construct(
    const HudVec4* pV0,
    const HudVec4* pV1,
    const HudVec4* pV2,
    const HudVec4* pV3,
    uint32_t       nColor,
    void*          pTexture)
{
    // Reversed layout (pending ??_7CDrawSpriteInPerspectiveDC@@6B@ vtable address):
    // m_aVerts[0..3] = {*pV0..*pV3}; m_pTexture = pTexture; m_nColor = nColor;
    return Core::Hook::CallMethod<CDrawSpriteInPerspectiveDC*>(0x007C0F80, this, pV0, pV1, pV2, pV3, nColor, pTexture);
}

// 0x007C1050 — CDrawSpriteUVDC::Construct
CDrawSpriteUVDC* CDrawSpriteUVDC::Construct(
    const HudVec2* pV0,
    const HudVec2* pV1,
    const HudVec2* pV2,
    const HudVec2* pV3,
    const HudVec2* pUV0,
    const HudVec2* pUV1,
    const HudVec2* pUV2,
    const HudVec2* pUV3,
    uint32_t       nColor,
    void*          pTexture)
{
    // Reversed layout (pending ??_7CDrawSpriteUVDC@@6B@ vtable address):
    // m_aVerts[0..3], m_aUVs[0..3], m_pTexture, m_nColor.
    return Core::Hook::CallMethod<CDrawSpriteUVDC*>(
        0x007C1050, this, pV0, pV1, pV2, pV3, pUV0, pUV1, pUV2, pUV3, nColor, pTexture);
}

// 0x007C1110 — CDrawRectDC::Construct
CDrawRectDC* CDrawRectDC::Construct(const HudRect* pRect, uint32_t nColor)
{
    // Reversed layout (pending ??_7CDrawRectDC@@6B@ vtable address):
    // m_Rect = *pRect; m_nColor = nColor;
    return Core::Hook::CallMethod<CDrawRectDC*>(0x007C1110, this, pRect, nColor);
}

// 0x007C1190 — CDrawCurvedWindowDC::Construct
CDrawCurvedWindowDC* CDrawCurvedWindowDC::Construct(const HudVec2* pPos, float fWidth, float fHeight, uint32_t nColor)
{
    // Reversed layout (pending ??_7CDrawCurvedWindowDC@@6B@ vtable address):
    // m_vPos = *pPos; m_fWidth = fWidth; m_fHeight = fHeight; m_nColor = nColor;
    return Core::Hook::CallMethod<CDrawCurvedWindowDC*>(0x007C1190, this, pPos, fWidth, fHeight, nColor);
}

// 0x007C11F0 — CDrawPolyLoadingClockDC::Construct
CDrawPolyLoadingClockDC* CDrawPolyLoadingClockDC::Construct(
    const HudVec2* pV0,
    const HudVec2* pV1,
    const HudVec2* pV2,
    const HudVec2* pV3,
    const HudVec2* pV4,
    void*          pTexture,
    uint32_t       nColor,
    int32_t        numVerts)
{
    // Reversed layout (pending ??_7CDrawPolyLoadingClockDC@@6B@ vtable address):
    // m_aVerts[0..4], m_pTexture, m_nColor, m_nNumVerts.
    return Core::Hook::CallMethod<CDrawPolyLoadingClockDC*>(
        0x007C11F0, this, pV0, pV1, pV2, pV3, pV4, pTexture, nColor, numVerts);
}

// 0x007C12A0 — CDrawSpritePerspDC::Construct
CDrawSpritePerspDC* CDrawSpritePerspDC::Construct(
    const HudVec4* pV0,
    const HudVec4* pV1,
    const HudVec4* pV2,
    const HudVec4* pV3,
    uint32_t       nColor,
    void*          pTexture)
{
    // Reversed layout (pending ??_7CDrawSpritePerspDC@@6B@ vtable address):
    // m_aVerts[0..3], m_pTexture, m_nColor.
    return Core::Hook::CallMethod<CDrawSpritePerspDC*>(0x007C12A0, this, pV0, pV1, pV2, pV3, nColor, pTexture);
}

// 0x007C1390 — CCreateRenderListGroupDC::Construct
CCreateRenderListGroupDC* CCreateRenderListGroupDC::Construct()
{
    // Reversed layout (pending ??_7CCreateRenderListGroupDC@@6B@ vtable address):
    // Captures dword_1135B98/9C/A0/A8, allocates 0xC0000 from CDrawListMgr (0x007BFA20),
    // registers slot with sub_959ED0 on 0x015BFF28.
    return Core::Hook::CallMethod<CCreateRenderListGroupDC*>(0x007C1390, this);
}

// ============================================================================
// 6-byte leaf DrawCommand ID/size getters (naked thunks preserve ECX/EDX)
// ============================================================================
#ifdef _MSC_VER
__declspec(naked) int32_t CHud::GetCommandId_37_Impl() { __asm { mov eax, 0x37 } __asm { ret } }
__declspec(naked) int32_t CHud::GetCommandId_3B_Impl() { __asm { mov eax, 0x3B } __asm { ret } }
__declspec(naked) int32_t CHud::GetCommandId_74_Impl() { __asm { mov eax, 0x74 } __asm { ret } }
__declspec(naked) int32_t CHud::GetCommandId_70_Impl() { __asm { mov eax, 0x70 } __asm { ret } }
__declspec(naked) int32_t CHud::GetCommandId_60_Impl() { __asm { mov eax, 0x60 } __asm { ret } }
__declspec(naked) int32_t CHud::GetCommandId_42_Impl() { __asm { mov eax, 0x42 } __asm { ret } }
#else
int32_t CHud::GetCommandId_37_Impl() { return 0x37; }
int32_t CHud::GetCommandId_3B_Impl() { return 0x3B; }
int32_t CHud::GetCommandId_74_Impl() { return 0x74; }
int32_t CHud::GetCommandId_70_Impl() { return 0x70; }
int32_t CHud::GetCommandId_60_Impl() { return 0x60; }
int32_t CHud::GetCommandId_42_Impl() { return 0x42; }
#endif

// ============================================================================
// 0x007C1420 — CDrawEntityHelper::Draw
// ============================================================================
void CDrawEntityHelper::Draw()
{
    uint8_t* pTarget = reinterpret_cast<uint8_t*>(m_pTarget);
    if (pTarget[0x1D1] != 0 && pTarget[0x1D0] == 0)
        return;

    bool bShouldDraw = false;
    if (Core::StaticRef<int32_t>(0x010D0170) != 1 &&
        Core::StaticRef<int32_t>(0x010E1984) == Core::StaticRef<int32_t>(0x00E3447C) &&
        Core::StaticRef<int32_t>(0x00F0E4A0) != 18)
    {
        bShouldDraw = true;
    }
    else
    {
        const uint32_t flags = *reinterpret_cast<uint32_t*>(pTarget + 0x254);
        if ((flags & 0x04u) != 0 && (flags & 0x20u) != 0)
            bShouldDraw = true;
    }

    if (!bShouldDraw)
        return;

    HudVec2 params = {
        Core::StaticRef<float>(0x01111D64),
        Core::StaticRef<float>(0x01111D68)
    };
    Core::Hook::Call<void>(0x0098F660, &params);

    const int32_t slotIdx = Core::StaticRef<int32_t>(0x010F9AC4);
    const float fScale = (&Core::StaticRef<float>(0x011F5CE4))[132 * slotIdx];
    Core::Hook::Call<void>(0x0098F4E0, fScale);

    void* pRenderMgr = Core::StaticRef<void*>(0x019AC964);
    Core::Hook::CallMethod<void>(0x00527300, pRenderMgr, m_pTarget);

    Core::Hook::Call<void>(0x0098F4E0, 1.0f);
}

// ============================================================================
// 0x007C14E0 — CDrawListMap::Kill
// ============================================================================
void CDrawListMap::Kill()
{
    for (uint32_t i = 0; i < m_nNumBuckets; ++i)
    {
        CDrawListMapEntry* pNode = m_ppBuckets[i];
        while (pNode)
        {
            CDrawListMapEntry* pCur = pNode;
            pNode = pNode->next;
            Core::Hook::Call<void>(0x005B1C10, pCur);
        }
    }
    Core::Hook::Call<void>(0x005B1C10, m_ppBuckets);
    m_ppBuckets   = nullptr;
    m_nNumEntries = 0;
    m_nNumBuckets = 0;
}

// ============================================================================
// 0x007C1540 — CDrawListMap::Access
// ============================================================================
uint32_t* CDrawListMap::Access(const uint32_t* pKey)
{
    if (m_nNumBuckets == 0)
        return nullptr;

    const uint32_t key = *pKey;
    CDrawListMapEntry* pNode = m_ppBuckets[key % static_cast<uint32_t>(m_nNumBuckets)];
    while (pNode)
    {
        if (pNode->key == key)
            return &pNode->value;
        pNode = pNode->next;
    }
    return nullptr;
}

// ============================================================================
// 0x007C1590 — CDrawListMgr::AllocStatic
// ============================================================================
void* __stdcall CDrawListMgr::AllocStatic(uint32_t nSize, int32_t /*unused1*/, int32_t /*unused2*/)
{
    return Core::Hook::CallMethod<void*>(0x007BFA20, &CDrawListMgr::Get(), 0, nSize);
}

// ============================================================================
// 0x007C15B0 — CDrawListMgr::Shutdown
// ============================================================================
void CDrawListMgr::Shutdown()
{
    Core::Hook::Call<void>(0x005B1C10, m_pBuffer0);
    m_pBuffer0 = nullptr;
    Core::Hook::Call<void>(0x005B1C10, m_pBuffer1);
    m_pBuffer1 = nullptr;

    if (m_pAuxBuffer)
    {
        Core::Hook::Call<void>(0x005B1C10, m_pAuxBuffer);
        m_pAuxBuffer = nullptr;
    }

    m_Map1.Kill();
    m_Map2.Kill();
}

// ============================================================================
// 0x007C1600 — CDrawListMgr::Reset
// ============================================================================
void CDrawListMgr::Reset()
{
    m_nUnk1C           = 0;
    m_nUnk18           = 0;
    m_nRenderBufferIdx = 1;
    m_nUpdateBufferIdx = 0;
    m_Map1.Kill();
    m_Map2.Kill();
    m_bBufferReady[0]  = 0;
    m_bBufferReady[1]  = 0;
}

// ============================================================================
// 0x007C1630 — CDrawListMgr::FlipBuffers
// ============================================================================
void CDrawListMgr::FlipBuffers()
{
    // ASM calls nullsub_9 on 0x010F8B00 at entry and exit (no-op lock/unlock in retail build)
    const int32_t nextRenderIdx = 1 - m_nRenderBufferIdx;
    const int32_t nextUpdateIdx = 1 - nextRenderIdx;

    m_nUpdateBufferIdx = nextUpdateIdx;
    m_nRenderBufferIdx = nextRenderIdx;
    m_nUnk18           = 0;
    m_nUnk1C           = 0;
    m_bBufferReady[nextUpdateIdx] = 0;

    m_Map1.Kill();
    m_Map2.Kill();

    std::memset(m_aSlotData[m_nUpdateBufferIdx], 0, 1024);
    m_aSlotReady[m_nUpdateBufferIdx] = 0;
}

// ============================================================================
// 0x007C16A0 — CDrawListMgr::FindInMap1
// ============================================================================
int32_t CDrawListMgr::FindInMap1(uint32_t key)
{
    uint32_t* pVal = m_Map1.Access(&key);
    return pVal ? static_cast<int32_t>(*pVal) : -1;
}

// ============================================================================
// 0x007C16F0 — CDrawListMgr::FindInMap2
// ============================================================================
int32_t CDrawListMgr::FindInMap2(uint32_t key)
{
    uint32_t* pVal = m_Map2.Access(&key);
    return pVal ? static_cast<int32_t>(*pVal) : -1;
}

// ============================================================================
// 0x007C1740 — CHud::RenderPedSkeletonWithScales
// NOTA: CClock__IsClockUpdateBlocked adresi pakette verilmedigi icin
// orijinale delege edilir (hook kurulmaz).
// ============================================================================
void __cdecl CHud::RenderPedSkeletonWithScales(
    void*    pDrawable,
    void*    pSkeleton,
    uint16_t modelIndex,
    int32_t  drawFlags,
    float    fScaleFactor)
{
#if 0
    // Reversed body (pending CClock__IsClockUpdateBlocked address):
    void* pModelInfo = (&Core::StaticRef<void*>(0x015F73B0))[modelIndex];
    if (!pModelInfo)
        return;

    using GetBoneIdxFn = int32_t(__thiscall*)(void*, int32_t);
    auto getBone = [&](int32_t tag) -> int32_t {
        void** vtbl = *reinterpret_cast<void***>(pModelInfo);
        return reinterpret_cast<GetBoneIdxFn>(vtbl[14])(pModelInfo, tag); // +0x38
    };

    static constexpr int32_t kBoneTags[8] = { 12, 8, 14, 10, 16, 20, 17, 21 };
    HudMatrix34* pBones = *reinterpret_cast<HudMatrix34**>(reinterpret_cast<uint8_t*>(pSkeleton) + 0x14);

    HudMatrix34* pTargets[8];
    HudMatrix34  saved[8];
    for (int32_t i = 0; i < 8; ++i)
    {
        pTargets[i] = &pBones[getBone(kBoneTags[i])];
        saved[i]    = *pTargets[i];
    }

    if (!CClock__IsClockUpdateBlocked() && Core::StaticRef<int32_t>(0x010CFDEC) == 0)
    {
        const bool bMode1 = (Core::StaticRef<int32_t>(0x010F8044) == 1);
        const float s0 = Core::StaticRef<float>(bMode1 ? 0x00F21DA8 : 0x00F21D90) * fScaleFactor;
        const float s1 = Core::StaticRef<float>(bMode1 ? 0x00F21DAC : 0x00F21D94) * fScaleFactor;
        const float s2 = Core::StaticRef<float>(0x00F21D98) * fScaleFactor;
        const float s3 = Core::StaticRef<float>(0x00F21D9C) * fScaleFactor;

        Core::Hook::Call<void>(0x007BDF00, pTargets[0], s0);
        Core::Hook::Call<void>(0x007BDF00, pTargets[1], s0);
        Core::Hook::Call<void>(0x007BDF00, pTargets[2], s1);
        Core::Hook::Call<void>(0x007BDF00, pTargets[3], s1);
        Core::Hook::Call<void>(0x007BDF00, pTargets[4], s2);
        Core::Hook::Call<void>(0x007BDF00, pTargets[5], s2);
        Core::Hook::Call<void>(0x007BDF00, pTargets[6], s3);
        Core::Hook::Call<void>(0x007BDF00, pTargets[7], s3);
    }

    // ASM: mov ecx, [ebp+arg_0]; push 1; push drawFlags; push pSkeleton; call sub_636870
    Core::Hook::CallMethod<void>(0x00636870, pDrawable, pSkeleton, drawFlags, 1);

    for (int32_t i = 0; i < 8; ++i)
        *pTargets[i] = saved[i];
#else
    Core::Hook::Call<void>(0x007C1740, pDrawable, pSkeleton, modelIndex, drawFlags, fScaleFactor);
#endif
}

// ============================================================================
// 0x007C2400 — CHud::RenderPedSkeletonCallback
// ============================================================================
void __cdecl CHud::RenderPedSkeletonCallback(const SPedDrawParams* pParams)
{
    const uint32_t packed = pParams->m_nPackedFlags;
    const uint32_t rawScale = (packed >> 1) & 0x7FFFu;

    if (rawScale != 0)
    {
        float fScale = static_cast<float>(rawScale) * 0.000030518509f;
        if (fScale < 0.0f)
            fScale = 0.0f;
        else if (fScale > 1.0f)
            fScale = 1.0f;

        const uint16_t modelIndex = static_cast<uint16_t>(packed >> 16);
        const int32_t  drawFlags  = static_cast<int32_t>(packed & 1u);
        RenderPedSkeletonWithScales(pParams->m_pDrawable, pParams->m_pSkeleton, modelIndex, drawFlags, fScale);
    }
    else
    {
        // ASM: mov ecx, [eax]; push 1; push (packed & 0xFFFFFF01); push pSkeleton; call sub_636870
        Core::Hook::CallMethod<void>(0x00636870, pParams->m_pDrawable, pParams->m_pSkeleton, packed & 0xFFFFFF01u, 1);
    }
}

// ============================================================================
// 0x007C2490 — CViewportOrthoParams::CopyFrom
// ============================================================================
CViewportOrthoParams* CViewportOrthoParams::CopyFrom(const CViewportOrthoParams* pSrc)
{
    for (int32_t i = 0; i < 6; ++i)
        m_Block0.m_aHeader[i] = pSrc->m_Block0.m_aHeader[i];
    m_Block0.m_vVec = pSrc->m_Block0.m_vVec;
    for (int32_t i = 0; i < 4; ++i)
        m_Block0.m_aTail[i] = pSrc->m_Block0.m_aTail[i];

    for (int32_t i = 0; i < 6; ++i)
        m_Block1.m_aHeader[i] = pSrc->m_Block1.m_aHeader[i];
    m_Block1.m_vVec = pSrc->m_Block1.m_vVec;
    for (int32_t i = 0; i < 4; ++i)
        m_Block1.m_aTail[i] = pSrc->m_Block1.m_aTail[i];

    // ASM copies bits 0, 1, 2, then bits 3..7 -> full byte copy
    m_nFlags = pSrc->m_nFlags;
    return this;
}

// ============================================================================
// Hook Installation
// ============================================================================
void CHud::InstallHooks()
{
    // Delegated (vtable / TlsIndex / CClock__IsClockUpdateBlocked adresleri pakette yok — hook kapali):
    // 0x007C0940..0x007C1390 (18 adet CBaseDC alt sinif constructor'i: vtable adresleri eksik)
    // 0x007C1740 — CHud::RenderPedSkeletonWithScales (eksik: CClock__IsClockUpdateBlocked)

    Core::Hook::Install(0x007C0430, &CHud::DrawFragChildPart);
    Core::Hook::Install(0x007C05D0, &CHud::BuildFragDamageMasks);
    Core::Hook::Install(0x007C06D0, &CHud::DrawFragDrawable);

    Core::Hook::Install(0x007C0B70, &CHud::GetCommandId_37_Impl);
    Core::Hook::Install(0x007C0D60, &CHud::GetCommandId_3B_Impl);
    Core::Hook::Install(0x007C0DF0, &CHud::GetCommandId_74_Impl);
    Core::Hook::Install(0x007C1290, &CHud::GetCommandId_70_Impl);
    Core::Hook::Install(0x007C1370, &CHud::GetCommandId_60_Impl);
    Core::Hook::Install(0x007C1380, &CHud::GetCommandId_42_Impl);

    Core::Hook::Install(0x007C1420, &CDrawEntityHelper::Draw);
    Core::Hook::Install(0x007C14E0, &CDrawListMap::Kill);
    Core::Hook::Install(0x007C1540, &CDrawListMap::Access);
    Core::Hook::Install(0x007C1590, &CDrawListMgr::AllocStatic);
    Core::Hook::Install(0x007C15B0, &CDrawListMgr::Shutdown);
    Core::Hook::Install(0x007C1600, &CDrawListMgr::Reset);
    Core::Hook::Install(0x007C1630, &CDrawListMgr::FlipBuffers);
    Core::Hook::Install(0x007C16A0, &CDrawListMgr::FindInMap1);
    Core::Hook::Install(0x007C16F0, &CDrawListMgr::FindInMap2);
    Core::Hook::Install(0x007C2400, &CHud::RenderPedSkeletonCallback);
    Core::Hook::Install(0x007C2490, &CViewportOrthoParams::CopyFrom);

    Core::Log::Info("CHud: 20/39 hooks installed (19 delegated due to vtable/external symbols not in pack).");
}
