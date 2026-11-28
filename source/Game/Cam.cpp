#include "StdInc.h"
#include "Game/Cam.h"
#include "Game/Timer.h"
#include "Core/Hook.h"
#include "Core/Log.h"
#include "Core/Pool.h"
#include <cmath>
#include <cstring>
#include <xmmintrin.h>

namespace
{
    inline uint8&  IncludeDeleting() { return Core::StaticRef<uint8>(0x1618024); }
    inline uint32  CamTimeMs()       { return Core::StaticRef<uint32>(0x11DDEE4); }

    template <typename Ret, typename... Args>
    inline Ret CallVTable(void* obj, size_t idx, Args... args)
    {
        void** vtable = *reinterpret_cast<void***>(obj);
        using Fn = Ret(__thiscall*)(void*, Args...);
        return reinterpret_cast<Fn>(vtable[idx])(obj, args...);
    }

    // LTCG EDX-preserving naked thunk (sub_9AD1F0 call holds `this` in EDX)
    __declspec(naked) CCam* __stdcall GetLastChild_Naked()
    {
        __asm {
            mov eax, [ecx + 124h]
            test eax, eax
            jz done
        loop_next:
            mov ecx, [eax + 11Ch]
            test ecx, ecx
            jz done
            mov eax, ecx
            jmp loop_next
        done:
            retn
        }
    }
} // namespace

void CCam::InjectHooks()
{
    Core::Hook::Install(0x9AC800, &CCam::StartBlend);
    Core::Hook::Install(0x9AC880, &CCam::InitFields);
    Core::Hook::Install(0x9AC900, &CCam::ProcessChildren);
    Core::Hook::Install(0x9AC930, &CCam::ActivateAndDestroy);
    Core::Hook::Install(0x9AC950, &CCam::CreateUnk12C);
    Core::Hook::Install(0x9AC990, &CCam::CreateUnk110);
    Core::Hook::Install(0x9AC9D0, &GetLastChild_Naked);
    Core::Hook::Install(0x9ACA00, &CCam::GetNumChildren);
    Core::Hook::Install(0x9ACA80, &CCam::InsertAfter);
    Core::Hook::Install(0x9ACAC0, &CCam::Unlink);
    Core::Hook::Install(0x9ACB20, &CCam::IsActiveChain);
    Core::Hook::Install(0x9ACB40, &CCam::IsActiveDescendantOf);
    Core::Hook::Install(0x9ACB70, &CCam::CollectHierarchy);
    Core::Hook::Install(0x9ACBB0, &CCam::GetDeepestActiveChild);
    Core::Hook::Install(0x9ACC00, &CCam::ActivateChain);
    Core::Hook::Install(0x9ACC20, &CCam::FindCamOfType);
    Core::Hook::Install(0x9ACC90, &CCam::FindCamOfTypeReverse);
    Core::Hook::Install(0x9ACD00, &CCam::GetCamOfTypeReverse);
    Core::Hook::Install(0x9ACD80, &CCam::FindSiblingOfType);
    Core::Hook::Install(0x9ACE30, &CCam::GetRoot);
    Core::Hook::Install(0x9ACE40, &CCam::GetOrCreateCamOfTypeReverse);
    Core::Hook::Install(0x9ACE70, &CCam::CopyFrom);
    Core::Hook::Install(0x9ACEC0, &CCam::CopyFrameFrom);
    Core::Hook::Install(0x9ACEE0, &CCam::GetLastActiveChild);
    Core::Hook::Install(0x9ACF10, &CCam::ClearUnk128);
    Core::Hook::Install(0x9ACF50, &CCam::SyncBlend);
    Core::Hook::Install(0x9ACF80, &CCam::SetActiveState);
    Core::Hook::Install(0x9ACFE0, &CCam::GetActiveState);
    Core::Hook::Install(0x9AD000, &CCam::Ctor);
    Core::Hook::Install(0x9AD030, &CCam::Dtor);
    Core::Hook::Install(0x9AD060, &CCam::ProcessBlend);
    Core::Hook::Install(0x9AD190, &CCam::CleanupUnk12C);
    Core::Hook::Install(0x9AD1C0, &CCam::CleanupUnk110);
    Core::Hook::Install(0x9AD1F0, &CCam::AttachChildBack);
    Core::Hook::Install(0x9AD220, &CCam::AttachChild);
    Core::Hook::Install(0x9AD250, &CCam::DestroyHierarchy);
    Core::Hook::Install(0x9AD290, &CCam::DestroyChildren);
    Core::Hook::Install(0x9AD2D0, &CCam::GetCamOfType);
    Core::Hook::Install(0x9AD350, &CCam::GetOrCreateCamOfType);
    Core::Hook::Install(0x9AD380, &CCam::UpdateChildren);
    Core::Hook::Install(0x9AD3B0, &CCam::UpdateNearFarClip);
    Core::Hook::Install(0x9AD480, &CCam::InitPool);
    Core::Hook::Install(0x9AD4C0, &CCam::Process);
    Core::Hook::Install(0x9AD670, &CCam::Shutdown);
    Core::Hook::Install(0x9AD6B0, &CCam::AttachChildBack);
    Core::Hook::Install(0x9AD6C0, &CCam::UpdateActiveChildFrame);
    Core::Hook::Install(0x9AD740, &CCam::ScalarDeletingDtor);

    Core::Log::Info("CCam hooks installed (47 hooks)");
}

// 0x9AD480
void* __cdecl CCam::InitPool()
{
    auto* pool = Core::Hook::Call<CPoolBase*>(0x4011D0, 28);
    if (pool)
    {
        pool->Init(60, reinterpret_cast<const char*>(Core::Rebase(0xD80410)), 1280);
        Core::StaticRef<CPoolBase*>(0x1618020) = pool;
    }
    else
    {
        Core::StaticRef<CPoolBase*>(0x1618020) = nullptr;
    }
    return Core::StaticRef<CPoolBase*>(0x1618020);
}

CCam* __thiscall CCam::Ctor()
{
    Core::Log::InfoOnce("cam_ctor", "CCam::Ctor executed");
    m_vftable = reinterpret_cast<void**>(Core::Rebase(0xD80464));
    Core::Hook::CallMethod<void*>(0x9EFFE0, m_pad10);
    Core::Hook::CallMethod<void*>(0x9EFFE0, m_pad90);
    InitFields();
    return this;
}

// 0x9AC880
int32 __thiscall CCam::InitFields()
{
    uint8* flagsBytes = reinterpret_cast<uint8*>(&m_nFlags);
    const uint8 lowFlag = flagsBytes[0];
    flagsBytes[1] |= 3u;

    m_pChild = nullptr;
    m_pPrev = nullptr;
    m_pNext = nullptr;
    m_pParent = nullptr;
    m_pUnk128 = nullptr;
    m_pUnk110 = nullptr;
    m_pUnk12C = nullptr;
    m_nUnk130 = 0;
    m_nUnk13A = 0;
    m_pCamFactory = nullptr;
    m_nUnk13B = 0;
    m_nUnk138 = 250;
    m_nUnk134 = -1;
    flagsBytes[0] = (lowFlag & 0x40u) | 0x94u;
    return 1;
}

// 0x9AD030
int32 __thiscall CCam::Dtor()
{
    Core::Log::InfoOnce("cam_dtor", "CCam::Dtor executed");
    m_vftable = reinterpret_cast<void**>(Core::Rebase(0xD80464));
    if (Core::StaticRef<uint8>(0xF2F054))
    {
        ClearUnk128();
    }
    return 0;
}

// 0x9AD740
CCam* __thiscall CCam::ScalarDeletingDtor(uint8 flags)
{
    Dtor();
    if ((flags & 1) != 0)
    {
        Core::StaticRef<CPoolBase*>(0x1618020)->Delete(this);
    }
    return this;
}

// 0x9ACF10
void __thiscall CCam::ClearUnk128()
{
    if (!m_pUnk128)
        return;

    void** vtable = *reinterpret_cast<void***>(m_pUnk128);
    using GetTypeFn = int32(__thiscall*)(void*);
    if (reinterpret_cast<GetTypeFn>(vtable[10])(m_pUnk128) == 5)
    {
        Core::Hook::CallMethod<void>(0x9AC7E0, m_pUnk128, 0);
        reinterpret_cast<uint8*>(&m_nFlags)[0] &= static_cast<uint8>(~0x20u);
        m_pUnk128 = nullptr;
    }
}

// 0x9ACF50
void __thiscall CCam::SyncBlend()
{
    if (m_nUnk130 && (reinterpret_cast<uint8*>(&m_nFlags)[0] & 1u) != 0 && m_pUnk110)
    {
        const uint32 val = *reinterpret_cast<const uint32*>(reinterpret_cast<const uint8*>(m_pUnk110) + 0x274);
        Core::Hook::CallMethod<void>(0x9F03A0, m_pad10, val);
    }
}

int32 __thiscall CCam::CleanupUnk12C()
{
    int32 result = 0;
    if (m_pUnk12C)
    {
        Core::Hook::CallMethod<int32>(0xC4D1E0, m_pUnk12C);
        result = Core::Hook::Call<int32>(0x5B1C10, m_pUnk12C);
    }
    m_pUnk12C = nullptr;
    return result;
}

int32 __thiscall CCam::CleanupUnk110()
{
    int32 result = 0;
    if (m_pUnk110)
    {
        Core::Hook::CallMethod<int32>(0xBDFD50, m_pUnk110);
        result = Core::Hook::Call<int32>(0x5B1C10, m_pUnk110);
    }
    m_pUnk110 = nullptr;
    return result;
}

CCam* __thiscall CCam::AttachChild(CCam* child)
{
    CCam* currentChild = m_pChild;
    if (currentChild)
    {
        CCam* prev = currentChild->m_pPrev;
        CCam* parent = currentChild->m_pParent;
        if (prev)
            prev->m_pNext = child;
        currentChild->m_pPrev = child;
        child->m_pPrev = prev;
        child->m_pNext = currentChild;
        child->m_pParent = parent;
        if (parent->m_pChild == currentChild)
            parent->m_pChild = child;
        return child;
    }

    child->m_pParent = this;
    m_pChild = child;
    return this;
}

// 0x9ACC20
CCam* __thiscall CCam::FindCamOfType(int32 type, int32* indexPtr)
{
    using GetTypeFn = int32(__thiscall*)(CCam*);
    if (reinterpret_cast<GetTypeFn>(m_vftable[10])(this) == type && (*indexPtr)-- <= 0)
        return this;

    CCam* cur = m_pChild;
    if (!cur)
        return nullptr;

    const uint8 allowFlag2 = Core::StaticRef<uint8>(0x1618024);
    while (cur)
    {
        CCam* next = cur->m_pNext;
        _mm_prefetch(reinterpret_cast<const char*>(next), _MM_HINT_T0);
        CCam* found = cur->FindCamOfType(type, indexPtr);
        if (found && ((found->m_nFlags & 2u) == 0 || allowFlag2))
            return found;
        cur = next;
    }
    return nullptr;
}

// 0x9AD2D0
CCam* __thiscall CCam::GetCamOfType(int32 type, int32 index)
{
    using GetTypeFn = int32(__thiscall*)(CCam*);
    if (reinterpret_cast<GetTypeFn>(m_vftable[10])(this) == type && index-- <= 0)
        return this;

    CCam* cur = m_pChild;
    if (!cur)
        return nullptr;

    const uint8 allowFlag2 = Core::StaticRef<uint8>(0x1618024);
    while (cur)
    {
        CCam* next = cur->m_pNext;
        _mm_prefetch(reinterpret_cast<const char*>(next), _MM_HINT_T0);
        CCam* found = cur->FindCamOfType(type, &index);
        if (found && ((found->m_nFlags & 2u) == 0 || allowFlag2))
            return found;
        cur = next;
    }
    return nullptr;
}

int32 __thiscall CCam::UpdateChildren()
{
    int32 result = 0;
    for (CCam* child = m_pChild; child; child = child->m_pNext)
    {
        if ((static_cast<uint8>(child->m_nFlags) & 4) != 0)
        {
            child->SyncBlend();
            result = 1;
        }
    }
    return result;
}

void __thiscall CCam::UpdateNearFarClip()
{
    const float fovDelta = m_fFov - 45.0f;
    float nearClip = 0.1f;
    float farClip = 150.0f;

    if (m_nUnk80)
    {
        m_fNearClip = nearClip;
        m_fFarClip = farClip;
        return;
    }

    if (fovDelta <= 0.0f)
    {
        float t = fovDelta * 0.018518519f;
        if (t <= -1.0f)
            t = -1.0f;
        nearClip = 0.1f - (t * 20.0f);
        farClip = 150.0f - (t * 150.0f);
        m_fNearClip = nearClip;
        m_fFarClip = farClip;
        return;
    }

    float t = fovDelta * 0.014285714f;
    if (t >= 1.0f)
        t = 1.0f;
    m_fNearClip = 0.1f;
    m_fFarClip = 150.0f - (t * 75.0f);
}

// 0x9AC800
void __thiscall CCam::StartBlend(const void* srcFrame, int16 durationMs, bool bKeepPos, bool bKeepRot)
{
    if (durationMs <= 0)
    {
        m_nUnk134 = -1;
        return;
    }
    m_nUnk138 = durationMs;
    m_nUnk134 = static_cast<int32>(CamTimeMs());
    const void* src = srcFrame ? srcFrame : m_pad10;
    Core::Hook::CallMethod<void>(0x9F03A0, m_pad90, src);
    auto* f = reinterpret_cast<uint8*>(&m_nFlags);
    f[0] = static_cast<uint8>((f[0] & 0x7Fu) | (static_cast<uint8>(bKeepPos) << 7));
    f[1] ^= (static_cast<uint8>(bKeepRot) ^ f[1]) & 1u;
}

// 0x9AC900
bool __thiscall CCam::ProcessChildren()
{
    for (CCam* c = m_pChild; c; c = c->m_pNext)
        c->Process();
    return true;
}

// 0x9AC930
bool __thiscall CCam::ActivateAndDestroy()
{
    if (!CallVTable<bool>(this, 2))
        return false;
    Core::Hook::CallMethod<void>(0x9AC7E0, this, 0);
    return true;
}

// 0x9AC950
bool __thiscall CCam::CreateUnk12C()
{
    void* mem = Core::Hook::Call<void*>(0x4011D0, 5264);
    m_pUnk12C = mem ? Core::Hook::CallMethod<void*>(0xC4E210, mem) : nullptr;
    return m_pUnk12C != nullptr;
}

// 0x9AC990
bool __thiscall CCam::CreateUnk110()
{
    void* mem = Core::Hook::Call<void*>(0x4011D0, 644);
    m_pUnk110 = mem ? Core::Hook::CallMethod<void*>(0xBE02C0, mem) : nullptr;
    return m_pUnk110 != nullptr;
}

// 0x9AC9D0 (C++ helper)
CCam* __thiscall CCam::GetLastChild()
{
    CCam* c = m_pChild;
    while (c && c->m_pNext)
        c = c->m_pNext;
    return c;
}

// 0x9ACA00
int32 __thiscall CCam::GetNumChildren(bool includeMarkedForDelete)
{
    int32 count = 0;
    for (CCam* c = m_pChild; c; c = c->m_pNext)
    {
        if (((c->m_nFlags & 2u) == 0) || includeMarkedForDelete)
            ++count;
    }
    return count;
}

// 0x9ACA80
CCam* __thiscall CCam::InsertAfter(CCam* node)
{
    CCam* next = m_pNext;
    if (next)
        next->m_pPrev = node;
    m_pNext = node;
    node->m_pParent = m_pParent;
    node->m_pPrev = this;
    node->m_pNext = next;
    return node;
}

// 0x9ACAC0
void __thiscall CCam::Unlink()
{
    CCam* next = m_pNext;
    CCam* prev = m_pPrev;
    CCam* parent = m_pParent;
    if (next)
        next->m_pPrev = prev;
    if (prev)
        prev->m_pNext = next;
    if (parent && parent->m_pChild == this)
        parent->m_pChild = next;
    m_pNext = nullptr;
    m_pPrev = nullptr;
    m_pParent = nullptr;
}

// 0x9ACB20
bool __thiscall CCam::IsActiveChain() const
{
    for (const CCam* c = this; c; c = c->m_pParent)
    {
        if ((c->m_nFlags & 0x0Cu) != 0x0Cu)
            return false;
    }
    return true;
}

// 0x9ACB40
bool __thiscall CCam::IsActiveDescendantOf(const CCam* ancestor) const
{
    const CCam* c = this;
    while (c)
    {
        if ((c->m_nFlags & 0x0Cu) != 0x0Cu)
            return false;
        c = c->m_pParent;
        if (c == ancestor)
            return true;
    }
    return false;
}

// 0x9ACB70
int32 __thiscall CCam::CollectHierarchy(CCam** outList)
{
    outList[0] = this;
    int32 count = 1;
    for (CCam* c = m_pChild; c; c = c->m_pNext)
        count += c->CollectHierarchy(&outList[count]);
    return count;
}

// 0x9ACBB0
CCam* __thiscall CCam::GetDeepestActiveChild()
{
    CCam* list[60];
    for (int32 i = CollectHierarchy(list) - 1; i >= 0; --i)
    {
        if (list[i]->IsActiveDescendantOf(this))
            return list[i];
    }
    return nullptr;
}

// 0x9ACC00
void __thiscall CCam::ActivateChain()
{
    for (CCam* c = this; c; c = c->m_pParent)
        c->m_nFlags |= 0x0Cu;
}

// 0x9ACC90
CCam* __thiscall CCam::FindCamOfTypeReverse(int32 type, int32* indexPtr)
{
    if (CallVTable<int32>(this, 10) == type && (*indexPtr)-- <= 0)
        return this;
    for (CCam* c = GetLastChild(); c;)
    {
        CCam* prev = c->m_pPrev;
        _mm_prefetch(reinterpret_cast<const char*>(prev), _MM_HINT_T0);
        CCam* found = c->FindCamOfTypeReverse(type, indexPtr);
        if (found && ((found->m_nFlags & 2u) == 0 || IncludeDeleting()))
            return found;
        c = prev;
    }
    return nullptr;
}

// 0x9ACD00
CCam* __thiscall CCam::GetCamOfTypeReverse(int32 type, int32 index)
{
    return FindCamOfTypeReverse(type, &index);
}

// 0x9ACD80
CCam* __thiscall CCam::FindSiblingOfType(int32 type, int32 index, int32 dir)
{
    if (dir <= 0)
    {
        for (CCam* c = m_pPrev; c; c = c->m_pPrev)
        {
            if (CallVTable<int32>(c, 10) == type && (c->m_nFlags & 2u) == 0)
            {
                if (index-- <= 0)
                    return c;
            }
        }
    }
    if (dir >= 0)
    {
        for (CCam* c = m_pNext; c; c = c->m_pNext)
        {
            if (CallVTable<int32>(c, 10) == type && (c->m_nFlags & 2u) == 0)
            {
                if (index-- <= 0)
                    return c;
            }
        }
    }
    return nullptr;
}

// 0x9ACE30
CCam* __thiscall CCam::GetRoot()
{
    CCam* c = this;
    while (c->m_pParent)
        c = c->m_pParent;
    return c;
}

// 0x9ACE40
CCam* __thiscall CCam::GetOrCreateCamOfTypeReverse(int32 type, int32 index)
{
    CCam* cam = GetCamOfTypeReverse(type, index);
    return cam ? cam : Core::Hook::CallMethod<CCam*>(0x91F510, m_pCamFactory, type, 0, this);
}

// 0x9ACE70
void __thiscall CCam::CopyFrom(const CCam* other)
{
    if (CallVTable<int32>(this, 10) == 14)
        Core::Hook::CallMethod<void>(0xC92790, this, other);
    Core::Hook::CallMethod<void>(0x9F03A0, m_pad10, other->m_pad10);
}

// 0x9ACEC0
void __thiscall CCam::CopyFrameFrom(const CCam* other)
{
    Core::Hook::CallMethod<void>(0x9F03A0, m_pad10, other->m_pad10);
}

// 0x9ACEE0
CCam* __thiscall CCam::GetLastActiveChild()
{
    for (CCam* c = GetLastChild(); c; c = c->m_pPrev)
    {
        if ((c->m_nFlags & 0x0Eu) == 0x0Cu)
            return c;
    }
    return nullptr;
}

// 0x9ACF80
void __thiscall CCam::SetActiveState(int32 state)
{
    auto& f0 = *reinterpret_cast<uint8*>(&m_nFlags);
    switch (state)
    {
    case 0: f0 |= 0x0Cu; break;
    case 1: f0 = (f0 & 0xF3u) | 0x04u; break;
    case 2: f0 = (f0 & 0xF3u) | 0x08u; break;
    case 3: f0 &= 0xF3u; break;
    default: break;
    }
}

// 0x9ACFE0
uint32 __thiscall CCam::GetActiveState() const
{
    const uint8 f0 = *reinterpret_cast<const uint8*>(&m_nFlags);
    const uint32 inv = static_cast<uint8>(~f0);
    return (f0 & 4) ? ((inv >> 3) & 1u) : (((inv & 8u) | 0x10u) >> 3);
}

// 0x9AD060
void __thiscall CCam::ProcessBlend()
{
    if (m_nUnk134 <= 0)
        return;
    const int32 elapsed = static_cast<int32>(CamTimeMs()) - m_nUnk134;
    if (elapsed >= m_nUnk138)
    {
        m_nUnk134 = -1;
        return;
    }
    const float t = static_cast<float>(elapsed) / static_cast<float>(m_nUnk138);
    const float kA = Core::StaticRef<float>(0xD5A160);
    const float kB = Core::StaticRef<float>(0xD644BC);
    const float kDeg2Rad = Core::StaticRef<float>(0xEBE128);
    float w = (static_cast<float>(std::sin(static_cast<double>((kB - t * kA) * kDeg2Rad))) + 1.0f) * 0.5f;
    if (w >= 1.0f)
        w = 1.0f;
    else if (w <= 0.0f)
        w = 0.0f;

    alignas(16) uint8 tmpFrame[0x80];
    Core::Hook::CallMethod<void>(0x9EFFE0, tmpFrame);
    Core::Hook::CallMethod<void>(0x9F03A0, tmpFrame, m_pad10);
    Core::Hook::CallMethod<void>(0x9F0710, m_pad10, m_pad90, w);

    auto* f = reinterpret_cast<uint8*>(&m_nFlags);
    if ((f[0] & 0x80u) == 0)
    {
        std::memcpy(m_pad10 + 0x30, tmpFrame + 0x30, 16);
    }
    if ((f[1] & 1u) == 0)
    {
        Core::Hook::CallMethod<void>(0x439D10, m_pad10, tmpFrame);
    }
}

// 0x9AD1F0 / 0x9AD6B0
CCam* __thiscall CCam::AttachChildBack(CCam* child)
{
    if (CCam* last = GetLastChild())
        return last->InsertAfter(child);
    child->m_pParent = this;
    m_pChild = child;
    return child;
}

// 0x9AD250
void __thiscall CCam::DestroyHierarchy(bool flag)
{
    CCam* list[60];
    for (int32 i = CollectHierarchy(list) - 1; i >= 0; --i)
        Core::Hook::CallMethod<void>(0x9AC7E0, list[i], flag);
}

// 0x9AD290
void __thiscall CCam::DestroyChildren(bool flag)
{
    CCam* list[60];
    for (int32 i = CollectHierarchy(list) - 1; i > 0; --i)
        Core::Hook::CallMethod<void>(0x9AC7E0, list[i], flag);
}

// 0x9AD350
CCam* __thiscall CCam::GetOrCreateCamOfType(int32 type, int32 index)
{
    CCam* cam = GetCamOfType(type, index);
    return cam ? cam : Core::Hook::CallMethod<CCam*>(0x91F510, m_pCamFactory, type, 0, this);
}

// 0x9AD4C0
bool __thiscall CCam::Process()
{
    bool userPaused = false;
    if (!Core::Hook::Call<bool>(0x462F90) && CTimer::GetIsUserPaused())
        userPaused = (Core::StaticRef<uint8>(0x10C7CD0) == 0);

    const bool paused = (CTimer::GetIsPaused()
        && !Core::StaticRef<uint8>(0x168FE50)
        && !Core::StaticRef<uint8>(0x10C7CD0)) || userPaused;

    if (paused)
    {
        if (CallVTable<int32>(this, 10) == 7 && !ProcessChildren())
            return false;
        if (CallVTable<bool>(this, 9))
            return true;
    }

    if ((m_nFlags & 4u) == 0 || !ProcessChildren())
        return false;

    const bool replayActive = (Core::StaticRef<int32>(0x10D0170) == 1)
        || (Core::StaticRef<int32>(0x10E1984) != Core::StaticRef<int32>(0xE3447C))
        || (Core::StaticRef<int32>(0xF0E4A0) == 18);
    if (replayActive)
    {
        const int32 t = CallVTable<int32>(this, 10);
        if (t != 37 && t != 5)
            return false;
    }

    const float prev74 = m_fUnk74;
    if (!CallVTable<bool>(this, 4))
        return false;

    if ((m_nFlags & 0x200u) && prev74 > m_fUnk74)
        Core::Hook::CallMethod<void>(0x874640, m_pad10, (prev74 - m_fUnk74) * 0.5f + m_fUnk74);

    CallVTable<void>(this, 8);
    Core::Hook::CallMethod<void>(0x9F0630, m_pad10);
    UpdateActiveChildFrame();

    if (m_pUnk110 && (m_nFlags & 1u))
    {
        void* dst = *reinterpret_cast<void**>(static_cast<uint8*>(m_pUnk110) + 0x274);
        Core::Hook::CallMethod<void>(0x9F03A0, dst, m_pad10);
    }
    if (m_pUnk110)
        Core::Hook::CallMethod<void>(0xBE0440, m_pUnk110);
    if ((m_nFlags & 0x20u) && m_pUnk128)
        Core::Hook::CallMethod<void>(0x9F03A0, static_cast<uint8*>(m_pUnk128) + 0x10, m_pad10);

    ++m_nUnk130;
    UpdateChildren();
    if (!CallVTable<bool>(this, 5))
        return false;

    ProcessBlend();
    return true;
}

// 0x9AD670
bool __thiscall CCam::Shutdown()
{
    Unlink();
    if (!CallVTable<bool>(this, 7))
        return false;
    if (m_pUnk110)
    {
        auto* p = static_cast<uint8*>(m_pUnk110);
        p[0x27C] = 0;
        *reinterpret_cast<uint32*>(p + 0x270) = 0;
    }
    CleanupUnk110();
    CleanupUnk12C();
    return true;
}

// 0x9AD6C0
bool __thiscall CCam::UpdateActiveChildFrame()
{
    CCam* c = GetLastChild();
    if (!c)
        return false;
    int32 updated = 0;
    CCam* active = nullptr;
    do
    {
        if (c->m_nFlags & 4u)
        {
            if (c->m_nUnk130 == 0)
            {
                ++updated;
                c->Process();
            }
            if (!active && (c->m_nFlags & 0x0Eu) == 0x0Cu)
                active = c;
        }
        c = c->m_pPrev;
    } while (c);

    if (active)
    {
        Core::Hook::CallMethod<void>(0x9F03A0, active->m_pParent->m_pad10, active->m_pad10);
        active->m_pParent->m_fUnk78 = 0.0f;
    }
    return updated != 0;
}
