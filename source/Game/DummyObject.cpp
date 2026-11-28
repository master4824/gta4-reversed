#include "StdInc.h"
#include "Game/DummyObject.h"
#include "Game/Pools.h"
#include "Core/Hook.h"
#include "Core/Log.h"
#include <intrin.h>
#include <algorithm>
#include <cmath>

namespace
{
    void* RageAlloc(size_t size)
    {
        auto* tlsArray = reinterpret_cast<uintptr_t*>(__readfsdword(0x2C));
        auto* tlsBlock = reinterpret_cast<void**>(tlsArray[0]);
        void* allocator = tlsBlock[2];
        void** vtable = *reinterpret_cast<void***>(allocator);
        using AllocFn = void*(__thiscall*)(void*, size_t, size_t, uint32);
        return reinterpret_cast<AllocFn>(vtable[2])(allocator, size, 16, 0);
    }

    bool __cdecl DoSaveVisibleFlag(CDummyObject* obj) { return obj->SaveVisibleFlag(); }
    bool (__cdecl* const kDoSaveVisibleFlag)(CDummyObject*) = &DoSaveVisibleFlag;

    // Preserve ECX and EDX for LTCG callers (e.g. 0xB25740)
    void __declspec(naked) HookedSaveVisibleFlag()
    {
        __asm {
            push edx
            push ecx
            push ecx
            mov eax, kDoSaveVisibleFlag
            call eax
            add esp, 4
            pop ecx
            pop edx
            ret
        }
    }
}

void CDummyObject::InjectHooks()
{
    Core::Hook::Install(0xB25590, &CDummyObject::Ctor);
    Core::Hook::Install(0xB255C0, &CDummyObject::Dtor);
    Core::Hook::Install(0xB255E0, &CDummyObject::CreateObject);
    Core::Hook::Install(0xB25660, &CDummyObject::UpdateFromObject);
    Core::Hook::Install(0xB25790, &CDummyObject::PoolGetIndex);
    Core::Hook::Install(0xB257E0, &CDummyObject::AddToSectors);
    Core::Hook::Install(0xB25A60, &CDummyObject::DeletingDtor);
    Core::Hook::Install(0xB25A90, &CDummyObject::AddToWorldSectors);
    Core::Hook::Install(0xB25AC0, &CDummyObject::CleanupLinks);
    Core::Hook::Install(0xB25640, &HookedSaveVisibleFlag);
    Core::Hook::Install(0xB25650, &CDummyObject::RestoreVisibleFlag);
    Core::Hook::Install(0xB25740, &CDummyObject::UpdateAllDummyVisibility);
    Core::Hook::Install(0xB257A0, &CDummyObject::InitPool);

    Core::Log::Info("CDummyObject hooks installed (13 functions)");
}

// 0xB255E0
void* __thiscall CDummyObject::CreateObject()
{
    m_nFlags |= 0x800u;
    void* obj = Core::Hook::Call<void*>(0x008E5AB0, this);
    m_nFlags &= ~0x800u;
    if (!obj) return nullptr;
    Core::Hook::CallMethod<void>(0x00A00E00, reinterpret_cast<void*>(Core::Rebase(0x0118D820)), obj, 1);
    void* lod = m_pLod;
    m_nFlags &= ~0x21u;
    Core::Hook::CallMethod<void>(0x008033A0, obj, lod);
    m_pLod = nullptr;
    return obj;
}

// 0xB25660
void __thiscall CDummyObject::UpdateFromObject(CEntity* obj)
{
    m_nFlags |= 0x21u;
    obj->m_nFlags |= 0x800u;
    InitModelEffects();
    using VtVoidFn = void(__thiscall*)(void*);
    reinterpret_cast<VtVoidFn>(m_vftable[16])(this);
    obj->m_nFlags &= ~0x800u;
    reinterpret_cast<VtVoidFn>(obj->m_vftable[17])(obj);
    obj->GetNum2dEffects();

    const uint16 iplIdx = obj->m_nUnk5C & 0x1FFFu;
    if (iplIdx != 0)
    {
        auto* iplPool = Core::StaticRef<uint32*>(0x0168FF98);
        auto* flags   = reinterpret_cast<int8*>(iplPool[1]);
        uint8* def    = (flags[iplIdx] >= 0) ? (reinterpret_cast<uint8*>(iplPool[0]) + iplIdx * iplPool[3]) : nullptr;
        if (def && def[0x54])
        {
            m_nFlags ^= (m_nFlags ^ obj->m_nFlags) & 0x100u;
            m_nFlags ^= (m_nFlags ^ obj->m_nFlags) & 0x20u;
            m_nFlags ^= (m_nFlags ^ obj->m_nFlags) & 0x01u;
        }
    }

    *reinterpret_cast<float*>(&m_nUnk50) = *reinterpret_cast<float*>(&obj->m_nUnk50);
    m_pLod = obj->m_pLod;
    const uint32 hasLod = m_pLod ? 1u : ((m_nFlags >> 30) & 1u);
    m_nFlags ^= (m_nFlags ^ (hasLod << 30)) & 0x40000000u;
    obj->m_pLod = nullptr;
}

// 0xB25790
int32 __fastcall CDummyObject::PoolGetIndex(void* pool, void* /*edx*/, void* elem)
{
    return Core::Hook::CallMethod<int32>(0x0096C730, pool, elem);
}

// 0xB257E0
void __thiscall CDummyObject::AddToSectors(const float* rect)
{
    const int32 minX = static_cast<int32>(std::floor(rect[0] * 0.02f + 60.0f));
    const int32 minY = static_cast<int32>(std::floor(rect[3] * 0.02f + 60.0f));
    const int32 maxX = static_cast<int32>(std::floor(rect[2] * 0.02f + 60.0f));
    const int32 maxY = static_cast<int32>(std::floor(rect[1] * 0.02f + 60.0f));

    *reinterpret_cast<uint32*>(reinterpret_cast<uint8*>(this) + 4) =
        (static_cast<uint32>(minX - 1024) & 0x7FFu)
        | (((static_cast<uint32>(minY) << 11) - 0x1FF801u) & 0x3FF800u)
        | ((static_cast<uint32>(maxX - minX) << 22) & 0x7C00000u)
        | (static_cast<uint32>(maxY - minY) << 27);

    auto* gridBase = reinterpret_cast<uint8*>(Core::Rebase(0x011A8568));
    void* linkPool = Core::StaticRef<void*>(0x01706E98);
    void* nodePool = Core::StaticRef<void*>(0x016B775C);

    for (int32 y = minY; y <= maxY; ++y)
    {
        const int32 cy = std::clamp(y, 0, 119);
        for (int32 x = minX; x <= maxX; ++x)
        {
            const int32 cx = std::clamp(x, 0, 119);
            uint8* sector  = gridBase + static_cast<size_t>(cy) * 1440 + static_cast<size_t>(cx) * 12;
            auto** headPtr = reinterpret_cast<void**>(sector + 4);

            auto** link = Core::Hook::CallMethod<void**>(0x0096D520, linkPool);
            if (link)
            {
                auto** node = Core::Hook::CallMethod<void**>(0x0096D520, nodePool);
                if (node) node[0] = this;
                node[2] = nullptr;
                node[1] = *headPtr;
                if (*headPtr)
                    reinterpret_cast<void**>(*headPtr)[2] = node;
                *headPtr = node;
                link[0] = headPtr;
                link[1] = node;
                link[2] = sector;
            }
            link[3] = nullptr;
            link[4] = m_pFragLink;
            if (m_pFragLink)
                reinterpret_cast<void**>(m_pFragLink)[3] = link;
            m_pFragLink = link;
        }
    }
}

// 0xB25A90
void __thiscall CDummyObject::AddToWorldSectors()
{
    float rect[4]{};
    using VtRectFn = const float*(__thiscall*)(void*, float*);
    const float* r = reinterpret_cast<VtRectFn>(m_vftable[26])(this, rect);
    AddToSectors(r);
}

// 0xB25590
CDummyObject* __thiscall CDummyObject::Ctor()
{
    CEntity::Ctor();
    m_vftable = reinterpret_cast<void**>(Core::Rebase(0xDA5994));
    m_pFragLink = nullptr;
    m_bSavedVisibleFlag = 0;
    m_nFlags2 = (m_nFlags2 & 0xFFFFFC3Fu) | 0x140u;
    return this;
}

// 0xB255C0
int32 __thiscall CDummyObject::Dtor()
{
    m_vftable = reinterpret_cast<void**>(Core::Rebase(0xDA5994));
    CleanupLinks();
    return Core::Hook::CallMethod<int32>(0x9EA4E0, this);
}

// 0xB25A60
CDummyObject* __thiscall CDummyObject::DeletingDtor(uint8 flags)
{
    Dtor();
    if ((flags & 1) != 0)
        CPools::ms_pDummyObjectPool->Delete(this);
    return this;
}

// 0xB25AC0
void __thiscall CDummyObject::CleanupLinks()
{
    auto*& poolA = Core::StaticRef<CPoolBase*>(0x16B775C);
    auto*& poolB = Core::StaticRef<CPoolBase*>(0x1706E98);

    uint32* node = static_cast<uint32*>(m_pFragLink);
    while (node)
    {
        uint32* inner = reinterpret_cast<uint32*>(node[1]);
        uint32** headPtr = reinterpret_cast<uint32**>(node[0]);
        if (*headPtr == inner)
            *headPtr = reinterpret_cast<uint32*>(inner[1]);

        uint32* prevInner = reinterpret_cast<uint32*>(inner[2]);
        if (prevInner)
            prevInner[1] = inner[1];

        uint32* nextInner = reinterpret_cast<uint32*>(inner[1]);
        if (nextInner)
            nextInner[2] = inner[2];

        poolA->Delete(inner);

        uint32* curNode = node;
        const bool isHead = (m_pFragLink == curNode);
        uint32* nextNode = reinterpret_cast<uint32*>(curNode[4]);
        node = nextNode;
        if (isHead)
            m_pFragLink = nextNode;

        uint32* prevNode = reinterpret_cast<uint32*>(curNode[3]);
        if (prevNode)
            prevNode[4] = reinterpret_cast<uint32>(nextNode);
        if (nextNode)
            nextNode[3] = curNode[3];

        poolB->Delete(curNode);
    }
}

// 0xB25640
bool __thiscall CDummyObject::SaveVisibleFlag()
{
    const bool visible = (m_nFlags & 0x20u) != 0;
    m_bSavedVisibleFlag = visible ? 1 : 0;
    return visible;
}

// 0xB25650
int32 __thiscall CDummyObject::RestoreVisibleFlag()
{
    using SetVisibleFn = int32(__thiscall*)(CDummyObject*, uint32);
    return reinterpret_cast<SetVisibleFn>(m_vftable[12])(this, m_bSavedVisibleFlag);
}

// 0xB25740
int32 __cdecl CDummyObject::UpdateAllDummyVisibility(uint8 restore)
{
    CPool<CDummyObject>* pool = CPools::ms_pDummyObjectPool;
    int32 result = 0;
    for (int32 i = 0; i < pool->m_nSize; ++i)
    {
        CDummyObject* dummy = pool->GetAt(i);
        if (!dummy)
            continue;

        if (restore)
        {
            result = dummy->RestoreVisibleFlag();
        }
        else
        {
            dummy->SaveVisibleFlag();
            using SetVisibleFn = int32(__thiscall*)(CDummyObject*, uint32);
            result = reinterpret_cast<SetVisibleFn>(dummy->m_vftable[12])(dummy, 0);
        }
    }
    return result;
}

// 0xB257A0
void* __cdecl CDummyObject::InitPool()
{
    auto* pool = static_cast<CPoolBase*>(RageAlloc(sizeof(CPoolBase)));
    if (pool)
    {
        pool->Init(14000, "Dummy Object", sizeof(CDummyObject));
        CPools::ms_pDummyObjectPool = reinterpret_cast<CPool<CDummyObject>*>(pool);
    }
    else
    {
        CPools::ms_pDummyObjectPool = nullptr;
    }
    return CPools::ms_pDummyObjectPool;
}
