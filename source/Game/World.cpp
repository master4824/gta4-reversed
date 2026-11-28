#include "StdInc.h"
#include "Game/World.h"
#include "Core/Hook.h"
#include "Core/LtcgThunk.h"
#include "Core/Log.h"
#include "Core/DiffTest.h"
#include <bit>

namespace
{
    using GetCompHealthFn = float(__thiscall*)(CPhysicsWorld*, int32);
    DEFINE_LTCG_FULL_THUNK(51A0E0, 1, FLOAT)
    DEFINE_LTCG_FULL_THUNK(518A50, 4, VOID)
    DEFINE_LTCG_FULL_THUNK(518A70, 4, VOID)
    DEFINE_LTCG_FULL_THUNK(518C10, 4, INT)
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

// 0x518A50 (retn 10h)
void __thiscall CPhysicsWorld::UpdateCacheEntryContext(int32, int32, int32, int32)
{
    auto* pCacheEntry = static_cast<uint8*>(m_pCacheEntry);
    if (!pCacheEntry)
        return;

    const auto* pFragMgr = static_cast<const uint8*>(CWorld::ms_pFragManager);
    const auto* pMgrObj = *reinterpret_cast<const uint8* const*>(pFragMgr + 0x2F0);
    *reinterpret_cast<uint32*>(pCacheEntry + 0x0C) = *reinterpret_cast<const uint32*>(pMgrObj + 0x08);
}

// 0x518A70 (retn 10h)
void __thiscall CPhysicsWorld::ApplyImpulse(const float* impulse, const float* pos, int32 arg4, float scale)
{
    if (m_nLevelIndex == 0xFFFFu)
        return;

    struct alignas(16) FragImpulseEvent
    {
        float  pos[3];        // +0x00 (var_50)
        uint32 pad0C;         // +0x0C (var_44)
        float  quat[4];       // +0x10 (var_40)
        float  dir[4];        // +0x20 (var_30)
        float  magnitude;     // +0x30 (var_20)
        float  scaledForce;   // +0x34 (var_1C)
        int32  arg4;          // +0x38 (var_18)
        int32  unk3C;         // +0x3C (var_14)
        int32  unk40;         // +0x40 (var_10)
        int32  unk44;         // +0x44 (var_C)
        int32  unk48;         // +0x48 (var_8)
        uint32 flags;         // +0x4C (var_4)
    } ev{};

    ev.flags = 1u;
    ev.pos[0] = pos[0];
    ev.pos[1] = pos[1];
    ev.pos[2] = pos[2];

    const float ix = impulse[0];
    const float iy = impulse[1];
    const float iz = impulse[2];
    const float iw = impulse[3];

    ev.quat[0] = ix;
    ev.quat[1] = iy;
    ev.quat[2] = iz;
    ev.quat[3] = iw;
    ev.arg4 = arg4;

    Core::Hook::CallMethod<void>(0x42F5D0, ev.quat);

    ev.dir[0] = ix;
    ev.dir[1] = iy;
    ev.dir[2] = iz;
    ev.dir[3] = iw;

    const float lenSq = ix * ix + iy * iy + iz * iz;
    ev.magnitude = Core::Hook::Call<float>(0x404B80, lenSq);

    const auto* pScaleData = static_cast<const uint8*>(CWorld::ms_pImpulseScaleData);
    float multiplier = Core::StaticRef<float>(0xE93650);
    float minThresh = Core::StaticRef<float>(0xE93650);
    float maxThresh = Core::StaticRef<float>(0xE7DE20);
    if (pScaleData)
    {
        multiplier = *reinterpret_cast<const float*>(pScaleData + 0x28);
        minThresh = *reinterpret_cast<const float*>(pScaleData + 0x2C);
        maxThresh = *reinterpret_cast<const float*>(pScaleData + 0x30);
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
    const float fScale = Core::StaticRef<float>(0xEBE04C);
    alignas(16) float scaled[4]{
        impulse[0] * fScale,
        impulse[1] * fScale,
        impulse[2] * fScale,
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
        const uint8* pFragType = nullptr;
        if (m_pUnk5C)
        {
            if ((m_pUnk5C[2] & 0x30000000) == 0x30000000)
                pFragType = reinterpret_cast<const uint8*>(m_pUnk5C[0]);
        }
        else
        {
            pFragType = static_cast<const uint8*>(m_pFragType);
        }

        if (m_pCacheEntry)
        {
            const auto* pHealths = *reinterpret_cast<const float* const*>(static_cast<const uint8*>(m_pCacheEntry) + 0x1BC);
            return pHealths[componentIdx];
        }

        if (const auto* pHealths = *reinterpret_cast<const float* const*>(pFragType + 0x204))
            return pHealths[componentIdx];

        const uint8 numGroups = *(pFragType + 0x1F3);
        float* pTempHealths = static_cast<float*>(_alloca(static_cast<size_t>(numGroups) * sizeof(float)));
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

    void* fragType = nullptr;
    if (m_pUnk5C)
    {
        if ((m_pUnk5C[2] & 0x30000000) == 0x30000000)
            fragType = reinterpret_cast<void*>(m_pUnk5C[0]);
    }
    else
    {
        fragType = m_pFragType;
    }

    return Core::Hook::CallMethod<uint8>(0x536140, fragType, m_pCacheEntry);
}
