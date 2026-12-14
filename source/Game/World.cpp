#include "StdInc.h"
#include "Game/World.h"
#include "Game/General.h"
#include "Core/Vector.h"
#include "Core/Hook.h"
#include "Core/LtcgThunk.h"
#include "Core/Log.h"
#include "Core/DiffTest.h"
#include <cmath>
#include <cstddef>
#include <malloc.h>

namespace
{
    using GetCompHealthFn = float(__thiscall*)(CPhysicsWorld*, int32);
    DEFINE_LTCG_FULL_THUNK(51A0E0, 1, FLOAT)
    DEFINE_LTCG_FULL_THUNK(518A50, 4, VOID)
    DEFINE_LTCG_FULL_THUNK(518A70, 4, VOID)
    DEFINE_LTCG_FULL_THUNK(518C10, 4, INT)
}

// 0x536140 (__thiscall, retn 4)
bool FragType::HasMultipleIntactChildrenOrLowState(const FragCacheEntry* cacheEntry) const
{
    uint8 active = 0;
    int32 intactCount = 0;
    const uint32* brokenBits = *cacheEntry->m_pBrokenGroupBits;

    for (int32 i = 0; i < static_cast<int32>(m_nNumChildren); ++i)
    {
        const uint32 bit = 1u << (i & 31);
        if ((brokenBits[i >> 5] & bit) == 0)
        {
            if (intactCount > 0)
            {
                active = 1;
                break;
            }
            ++intactCount;
        }
    }

    if (cacheEntry->m_pHierInst && cacheEntry->m_pHierInst->m_nState < 3)
        active = 1;

    return active != 0;
}

void CPhysicsWorld::InjectHooks()
{
    INSTALL_LTCG_HOOK(0x518A50, 518A50, &CPhysicsWorld::UpdateCacheEntryContext, "CPhysicsWorld::UpdateCacheEntryContext");
    INSTALL_LTCG_HOOK(0x518A70, 518A70, &CPhysicsWorld::ApplyImpulse,            "CPhysicsWorld::ApplyImpulse");
    INSTALL_LTCG_HOOK(0x518C10, 518C10, &CPhysicsWorld::ApplyScaledImpulse,      "CPhysicsWorld::ApplyScaledImpulse");
    Core::Hook::Install(0x51A090, &CPhysicsWorld::IsActive);
    INSTALL_LTCG_HOOK(0x51A0E0, 51A0E0, &CPhysicsWorld::GetComponentHealth,      "CPhysicsWorld::GetComponentHealth");

    Core::Log::Info("CPhysicsWorld hooks installed (5 functions; 4 skipped)");
}

void CWorld::InjectHooks()
{
    CPhysicsWorld::InjectHooks();
}

const FragType* CPhysicsWorld::GetFragType() const
{
    if (m_pFragTypeSlot)
    {
        if ((m_pFragTypeSlot->m_nFlags & 0x30000000u) == 0x30000000u)
            return m_pFragTypeSlot->m_pFragType;
        return nullptr;
    }
    return m_pFragType;
}

// 0x518A50 (retn 10h)
void __thiscall CPhysicsWorld::UpdateCacheEntryContext(int32, int32, int32, int32)
{
    if (!m_pCacheEntry)
        return;

    m_pCacheEntry->m_nContextFrameId = CWorld::ms_pFragManager->m_pContext->m_nFrameId;
}

// 0x518A70 (retn 10h)
void __thiscall CPhysicsWorld::ApplyImpulse(const float* impulse, const float* pos, int32 arg4, float scale)
{
    if (m_nLevelIndex == 0xFFFFu)
        return;

    struct alignas(16) FragImpulseEvent
    {
        CVector pos;          // +0x00 (var_50)
        uint32  pad0C;        // +0x0C (var_44)
        CVector normal;       // +0x10 (var_40)
        float   normalW;      // +0x1C
        float   dir[4];       // +0x20 (var_30)
        float   magnitude;    // +0x30 (var_20)
        float   scaledForce;  // +0x34 (var_1C)
        int32   arg4;         // +0x38 (var_18)
        int32   unk3C;        // +0x3C (var_14)
        int32   unk40;        // +0x40 (var_10)
        int32   unk44;        // +0x44 (var_C)
        int32   unk48;        // +0x48 (var_8)
        uint32  flags;        // +0x4C (var_4)
    } ev{};
    static_assert(offsetof(FragImpulseEvent, flags) == 0x4C);

    ev.flags = 1u;
    ev.pos = CVector(pos[0], pos[1], pos[2]);

    const float ix = impulse[0];
    const float iy = impulse[1];
    const float iz = impulse[2];
    const float iw = impulse[3];

    ev.normal  = CVector(ix, iy, iz);
    ev.normalW = iw;
    ev.arg4    = arg4;
    ev.normal.Normalise();

    ev.dir[0] = ix;
    ev.dir[1] = iy;
    ev.dir[2] = iz;
    ev.dir[3] = iw;

    const float lenSq = ix * ix + iy * iy + iz * iz;
    ev.magnitude = CGeneral::Sqrt(lenSq);

    const FragImpulseScaleData* pScaleData = CWorld::ms_pImpulseScaleData;
    float multiplier = 1.0f;
    float minThresh  = 1.0f;
    float maxThresh  = 16.0f;
    if (pScaleData)
    {
        multiplier = pScaleData->m_fMultiplier;
        minThresh  = pScaleData->m_fMinThreshold;
        maxThresh  = pScaleData->m_fMaxThreshold;
    }

    if (ev.magnitude <= minThresh)
        return;

    float clamped = ev.magnitude * scale;
    if (clamped < minThresh)
        clamped = minThresh;
    else if (clamped > maxThresh)
        clamped = maxThresh;

    ev.scaledForce = ((clamped - minThresh) / (maxThresh - minThresh)) * multiplier;
    ev.unk44 = 0;
    ev.unk40 = 0;

    using DispatchFn = void(__thiscall*)(CPhysicsWorld*, FragImpulseEvent*, int32);
    reinterpret_cast<DispatchFn>(m_vftable[0xF0 / 4])(this, &ev, 0);
}

// 0x518C10 (retn 10h)
int32 __thiscall CPhysicsWorld::ApplyScaledImpulse(const float* impulse, int32 a3, int32 a4, float a5)
{
    constexpr float kInvFrameRate = 1.0f / 30.0f;
    alignas(16) float scaled[4]{
        impulse[0] * kInvFrameRate,
        impulse[1] * kInvFrameRate,
        impulse[2] * kInvFrameRate,
        0.0f
    };

    using Fn = int32(__thiscall*)(CPhysicsWorld*, float*, int32, int32, float);
    return reinterpret_cast<Fn>(m_vftable[0x44 / 4])(this, scaled, a3, a4, a5);
}

// 0x51A0E0 (retn 4)
float __thiscall CPhysicsWorld::GetComponentHealth(int32 componentIdx)
{
    auto computeOurs = [this, componentIdx]() -> float
    {
        const FragType* pFragType = GetFragType();

        if (m_pCacheEntry)
            return m_pCacheEntry->m_pComponentHealths[componentIdx];

        if (pFragType->m_pComponentHealths)
            return pFragType->m_pComponentHealths[componentIdx];

        float* pTempHealths = static_cast<float*>(_alloca(static_cast<size_t>(pFragType->m_nNumGroups) * sizeof(float)));
        // 0x521920 disassembly is truncated (923 bytes remaining) and relies on internal fragType group/child relaxation & dword_EBDECC
        Core::Hook::CallStdcall<void>(0x521920, pFragType, pTempHealths, nullptr);
        return pTempHealths[componentIdx];
    };

    const float ours = computeOurs();
    static DWORD s_lastTick = 0;
    static int32 s_budget = 16;
    if (s_orig_51A0E0 && s_budget > 0 && Core::Diff::ShouldRunThrottled(s_lastTick, 1000))
    {
        const float orig = reinterpret_cast<GetCompHealthFn>(s_orig_51A0E0)(this, componentIdx);
        if (std::fabs(orig - ours) > 1e-3f)
        {
            --s_budget;
            Core::Log::Error("[DIFF] CPhysicsWorld::GetComponentHealth (0x51A0E0) idx=%d: orig=%.5f | ours=%.5f",
                componentIdx, orig, ours);
        }
    }
    return ours;
}

// 0x51A090 (retn)
uint8 __thiscall CPhysicsWorld::IsActive()
{
    if ((m_nFragFlags & 2u) == 0)
        return 1;
    if (!m_pCacheEntry)
        return 0;

    const FragType* fragType = GetFragType();
    return fragType->HasMultipleIntactChildrenOrLowState(m_pCacheEntry) ? 1 : 0;
}
