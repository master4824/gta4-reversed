#include "StdInc.h"
#include "Game/DummyObject.h"
#include "Game/Object.h"
#include "Game/Pools.h"
#include "Core/Pool.h"
#include "Core/Hook.h"
#include "Core/Log.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <intrin.h>

namespace
{
    struct SectorNode
    {
        CEntity*    m_pEntity; // +0x00
        SectorNode* m_pNext;   // +0x04
        SectorNode* m_pPrev;   // +0x08
    };
    static_assert(offsetof(SectorNode, m_pNext) == 0x04);
    static_assert(offsetof(SectorNode, m_pPrev) == 0x08);

    struct SectorEntry
    {
        uint32      m_nUnk00;  // +0x00
        SectorNode* m_pHead;   // +0x04
        uint32      m_nUnk08;  // +0x08
    };
    static_assert(sizeof(SectorEntry) == 12);
    static_assert(offsetof(SectorEntry, m_pHead) == 0x04);

    struct EntitySectorLink
    {
        SectorNode**      m_ppHead;  // +0x00
        SectorNode*       m_pNode;   // +0x04
        SectorEntry*      m_pSector; // +0x08
        EntitySectorLink* m_pPrev;   // +0x0C
        EntitySectorLink* m_pNext;   // +0x10
    };
    static_assert(offsetof(EntitySectorLink, m_pPrev) == 0x0C);
    static_assert(offsetof(EntitySectorLink, m_pNext) == 0x10);

    struct IplDefEntry
    {
        uint8 m_pad00[0x54];   // +0x00..+0x53
        uint8 m_bFlag54;       // +0x54
    };
    static_assert(offsetof(IplDefEntry, m_bFlag54) == 0x54);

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
    void* obj = CObject::CreateFromDummy(this);
    m_nFlags &= ~0x800u;
    if (!obj)
        return nullptr;

    // Interior/portal object registration (calls un-dumped 0xA00370 / 0xA00A60 on 0x118D820)
    Core::Hook::CallMethod<void>(0x00A00E00, reinterpret_cast<void*>(Core::Rebase(0x0118D820)), obj, 1);

    auto* lod = m_pLod;
    m_nFlags &= ~0x21u;

    // Implements 0x8033A0 (CEntity::SetLod)
    auto* createdEntity = reinterpret_cast<CEntity*>(obj);
    createdEntity->m_pLod = lod;
    if (lod)
        createdEntity->m_nFlags |= 0x40000000u;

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
        auto* iplPool = Core::StaticRef<CPoolBase*>(0x0168FF98);
        const auto* def = static_cast<const IplDefEntry*>(iplPool->GetAtRaw(iplIdx));
        if (def && def->m_bFlag54)
        {
            m_nFlags ^= (m_nFlags ^ obj->m_nFlags) & 0x100u;
            m_nFlags ^= (m_nFlags ^ obj->m_nFlags) & 0x20u;
            m_nFlags ^= (m_nFlags ^ obj->m_nFlags) & 0x01u;
        }
    }

    m_nUnk50 = obj->m_nUnk50;
    m_pLod = obj->m_pLod;
    const uint32 hasLod = m_pLod ? 1u : ((m_nFlags >> 30) & 1u);
    m_nFlags ^= (m_nFlags ^ (hasLod << 30)) & 0x40000000u;
    obj->m_pLod = nullptr;
}

// 0xB25790
int32 __fastcall CDummyObject::PoolGetIndex(void* pool, void* /*edx*/, void* elem)
{
    return static_cast<CPoolBase*>(pool)->GetIndex(elem);
}

// 0xB257E0
void __thiscall CDummyObject::AddToSectors(const float* rect)
{
    const int32 minX = static_cast<int32>(std::floor(rect[0] * 0.02f + 60.0f));
    const int32 minY = static_cast<int32>(std::floor(rect[3] * 0.02f + 60.0f));
    const int32 maxX = static_cast<int32>(std::floor(rect[2] * 0.02f + 60.0f));
    const int32 maxY = static_cast<int32>(std::floor(rect[1] * 0.02f + 60.0f));

    // CEntity packed sector coordinates at +0x04
    *reinterpret_cast<uint32*>(reinterpret_cast<uint8*>(this) + 4) =
        (static_cast<uint32>(minX - 1024) & 0x7FFu)
        | (((static_cast<uint32>(minY) << 11) - 0x1FF801u) & 0x3FF800u)
        | ((static_cast<uint32>(maxX - minX) << 22) & 0x7C00000u)
        | (static_cast<uint32>(maxY - minY) << 27);

    auto* sectors  = reinterpret_cast<SectorEntry*>(Core::Rebase(0x011A8568));
    auto* linkPool = Core::StaticRef<CPoolBase*>(0x01706E98);
    auto* nodePool = Core::StaticRef<CPoolBase*>(0x016B775C);

    for (int32 y = minY; y <= maxY; ++y)
    {
        const int32 cy = std::clamp(y, 0, 119);
        for (int32 x = minX; x <= maxX; ++x)
        {
            const int32 cx = std::clamp(x, 0, 119);
            SectorEntry* sector = &sectors[cy * 120 + cx];

            auto* link = static_cast<EntitySectorLink*>(linkPool->New());
            if (link)
            {
                auto* node = static_cast<SectorNode*>(nodePool->New());
                if (node)
                    node->m_pEntity = this;

                node->m_pPrev = nullptr;
                node->m_pNext = sector->m_pHead;
                if (sector->m_pHead)
                    sector->m_pHead->m_pPrev = node;
                sector->m_pHead = node;

                link->m_ppHead  = &sector->m_pHead;
                link->m_pNode   = node;
                link->m_pSector = sector;
            }
            link->m_pPrev = nullptr;
            link->m_pNext = static_cast<EntitySectorLink*>(m_pFragLink);
            if (m_pFragLink)
                static_cast<EntitySectorLink*>(m_pFragLink)->m_pPrev = link;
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
void __thiscall CDummyObject::Dtor()
{
    m_vftable = reinterpret_cast<void**>(Core::Rebase(0xDA5994));
    CleanupLinks();
    CEntity::Dtor();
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
    auto*& nodePool = Core::StaticRef<CPoolBase*>(0x16B775C);
    auto*& linkPool = Core::StaticRef<CPoolBase*>(0x1706E98);

    auto* link = static_cast<EntitySectorLink*>(m_pFragLink);
    while (link)
    {
        SectorNode* node = link->m_pNode;
        if (*link->m_ppHead == node)
            *link->m_ppHead = node->m_pNext;

        if (node->m_pPrev)
            node->m_pPrev->m_pNext = node->m_pNext;
        if (node->m_pNext)
            node->m_pNext->m_pPrev = node->m_pPrev;

        nodePool->Delete(node);

        EntitySectorLink* curLink  = link;
        EntitySectorLink* nextLink = curLink->m_pNext;
        link = nextLink;

        if (m_pFragLink == curLink)
            m_pFragLink = nextLink;

        if (curLink->m_pPrev)
            curLink->m_pPrev->m_pNext = nextLink;
        if (nextLink)
            nextLink->m_pPrev = curLink->m_pPrev;

        linkPool->Delete(curLink);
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
