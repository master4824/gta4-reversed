#include "StdInc.h"
#include "Rage/phBoundBVH.h"
#include "Core/Hook.h"
#include "Core/Log.h"
#include <cstddef>
#include <cstring>
#include <intrin.h>

namespace
{
    struct datResourceChunk
    {
        uintptr_t m_nSrcAddr;  // +0x00
        uintptr_t m_nDestAddr; // +0x04
        uint32    m_nSize;     // +0x08
    };
    static_assert(sizeof(datResourceChunk) == 0x0C);

    struct datResourceMap
    {
        uint16           m_nVirtualCount;  // +0x00
        uint16           m_nPhysicalCount; // +0x02
        datResourceChunk m_aChunks[1];     // +0x04

        // 0x43B4C0 (__thiscall, retn 4)
        int32 FindDestChunkIndex(const void* addr) const
        {
            const int32 totalChunks = static_cast<int32>(m_nVirtualCount) + static_cast<int32>(m_nPhysicalCount);
            const uintptr_t target = reinterpret_cast<uintptr_t>(addr);
            for (int32 i = 0; i < totalChunks; ++i)
            {
                const uintptr_t start = m_aChunks[i].m_nDestAddr;
                if (target >= start && target < start + m_aChunks[i].m_nSize)
                    return i;
            }
            return -1;
        }
    };
    static_assert(offsetof(datResourceMap, m_aChunks) == 0x04);

    struct datResource
    {
        datResourceMap* m_pMap; // +0x00

        int32 GetFixupDelta(const void* ptr)
        {
            // 0x43B540 calls un-dumped datResourceMap::FindSrcChunkIndex (0x43B470)
            // and fatal error handler 0x5A8CB0 ("RC20") when a chunk lookup fails.
            return Core::Hook::CallMethod<int32>(0x43B540, this, reinterpret_cast<int32>(ptr));
        }
    };

    void RageFree(void* ptr)
    {
        if (!ptr)
            return;

        auto* tlsArray = reinterpret_cast<uintptr_t*>(__readfsdword(0x2C));
        auto* tlsBlock = reinterpret_cast<void**>(tlsArray[0]);
        void* allocator = tlsBlock[2];
        void** vtable = *reinterpret_cast<void***>(allocator);
        using FreeFn = void(__thiscall*)(void*, void*);
        reinterpret_cast<FreeFn>(vtable[3])(allocator, ptr);
    }

    datResource* GetRageFixupTable()
    {
        auto* tlsArray = reinterpret_cast<uintptr_t*>(__readfsdword(0x2C));
        auto* tlsBlock = reinterpret_cast<void**>(tlsArray[0]);
        return static_cast<datResource*>(tlsBlock[1]);
    }

    template <typename T>
    void FixupPtr(datResource* fixupTable, T*& ptr)
    {
        if (ptr)
        {
            const int32 delta = fixupTable->GetFixupDelta(ptr);
            ptr = reinterpret_cast<T*>(reinterpret_cast<uintptr_t>(ptr) + delta);
        }
    }

    // 0x6C20B0: int __usercall@<eax>(int a1@<eax>)
    __declspec(noinline) void CallBoundPolyhedronInit(void* self)
    {
        const uintptr_t fn = Core::Rebase(0x6C20B0);
        __asm {
            mov eax, self
            call fn
        }
    }

    // 0x6C2110: phBoundPolyhedron::Fixup
    void FixupPolyhedron(rage::phBoundGeometry* self, datResource* fixupTable)
    {
        self->m_vftable = reinterpret_cast<void**>(Core::Rebase(0x00EBC3A4));
        self->m_nUnkBC = 0xFFFF;
        self->m_nUnkBE = 0xFFFF;
        self->m_nUnkC0 = 0;
        self->m_nUnkC4 = 0;

        FixupPtr(fixupTable, self->m_pUnk88);
        FixupPtr(fixupTable, self->m_pUnk8C);
        FixupPtr(fixupTable, self->m_pUnkB4);
        FixupPtr(fixupTable, self->m_pUnk84);
        FixupPtr(fixupTable, self->m_pUnkB0);

        if (self->m_nType == static_cast<uint8>(rage::eBoundType::BOUND_GEOMETRY))
        {
            const float margin = self->m_vecUnk70.x;
            if (margin < 0.025f)
            {
                const float delta = 0.025f - margin;
                const uint32 refCount = Core::StaticRef<uint8>(0x18A87F6) ? self->m_nRefCount : 1;

                self->m_vecUnk70 = { 0.025f, 0.025f, 0.025f };
                self->m_vecBoundingBoxMax.x += delta;
                self->m_vecBoundingBoxMax.y += delta;
                self->m_vecBoundingBoxMax.z += delta;
                self->m_vecBoundingBoxMin.x -= delta;
                self->m_vecBoundingBoxMin.y -= delta;
                self->m_vecBoundingBoxMin.z -= delta;
                self->m_nRefCount = refCount;
                self->m_fRadiusAroundCentroid += delta;
            }
        }
    }

    // 0x6B8C70: phBoundGeometry::Init
    void InitBoundGeometry(rage::phBoundGeometry* self)
    {
        CallBoundPolyhedronInit(self);
        self->m_vftable = reinterpret_cast<void**>(Core::Rebase(0x00EBC09C));
        self->m_nType = static_cast<uint8>(rage::eBoundType::BOUND_GEOMETRY);
        self->m_nUnkD8 = 0;
        self->m_nNumVertices = 0;
        self->m_nNumPolygons = 0;
        self->m_pUnk8C = nullptr;
        self->m_pUnkB0 = nullptr;
        self->m_pUnkD0 = nullptr;
        self->m_nUnkD4 = 0;
        self->m_pUnkB4 = nullptr;
        self->m_pUnk88 = nullptr;
        std::memset(self->m_padD9, 0, sizeof(self->m_padD9));
    }

    // 0x6C1720: datOwner<phBVH> fixup
    void FixupBVHData(rage::phBVH** bvhSlot)
    {
        datResource* fixupTable = GetRageFixupTable();
        if (fixupTable && *bvhSlot != nullptr &&
            fixupTable->m_pMap->FindDestChunkIndex(bvhSlot) != -1)
        {
            const int32 delta = fixupTable->GetFixupDelta(*bvhSlot);
            auto* bvh = reinterpret_cast<rage::phBVH*>(reinterpret_cast<uintptr_t>(*bvhSlot) + delta);
            *bvhSlot = bvh;
            if (bvh)
            {
                datResource* fixupTable2 = GetRageFixupTable();
                FixupPtr(fixupTable2, bvh->m_pNodes);
                FixupPtr(fixupTable2, bvh->m_pTrees);
            }
        }
        else
        {
            *bvhSlot = nullptr;
        }
    }

    // 0x748EE0: phBVH::Dtor
    void DestroyBVHData(rage::phBVH* bvh)
    {
        if (bvh->m_pTrees)
        {
            RageFree(bvh->m_pTrees);
            bvh->m_pTrees = nullptr;
            bvh->m_nTreeCount = 0;
        }
        if (bvh->m_pNodes)
        {
            RageFree(bvh->m_pNodes);
        }
    }

    rage::phBoundGeometry* __fastcall PhBoundGeometryFixupImpl(rage::phBoundGeometry* self, datResource* fixupTable)
    {
        FixupPolyhedron(self, fixupTable);
        self->m_vftable = reinterpret_cast<void**>(Core::Rebase(0x00EBC09C));
        FixupPtr(fixupTable, self->m_pUnkD0);
        return self;
    }

    // 0x6B8FB0: phBoundGeometry* __usercall@<eax>(phBoundGeometry* this@<ecx>, void* rscMap@<eax>)
    __declspec(naked) void Hook_PhBoundGeometryFixup()
    {
        __asm {
            mov edx, eax
            jmp PhBoundGeometryFixupImpl
        }
    }
}

namespace rage
{
    void phBoundGeometry::InjectHooks()
    {
        Core::Hook::Install(0x6B8D00, &phBoundGeometry::Dtor);
        Core::Hook::Install(0x6B8CD0, &phBoundGeometry::DeletingDtor);
        Core::Hook::Install(0x6B8FB0, &Hook_PhBoundGeometryFixup);
        Core::Hook::Install(0x6B8C50, &phBoundGeometry::GetUnkD8);
        Core::Hook::Install(0x6BA400, &phBoundGeometry::ShiftCentroidOffset);

        Core::Log::Info("rage::phBoundGeometry hooks installed (5 functions)");
    }

    // 0x6B8D00 (__thiscall, retn)
    void __thiscall phBoundGeometry::Dtor()
    {
        m_vftable = reinterpret_cast<void**>(Core::Rebase(0x00EBC09C));

        RageFree(m_pUnk8C);
        RageFree(m_pUnkB0);
        RageFree(m_pUnkD0);
        RageFree(m_pUnk88);
        RageFree(m_pUnkB4);
        RageFree(m_pUnk84);

        m_vftable = reinterpret_cast<void**>(Core::Rebase(0x00EBB998));
    }

    // 0x6B8CD0 (__thiscall, retn 4)
    phBoundGeometry* __thiscall phBoundGeometry::DeletingDtor(uint8 flags)
    {
        Dtor();
        if ((flags & 1) != 0 && this)
        {
            RageFree(this);
        }
        return this;
    }

    // 0x6B8FB0 (__usercall, retn)
    phBoundGeometry* __thiscall phBoundGeometry::Fixup()
    {
        return PhBoundGeometryFixupImpl(this, GetRageFixupTable());
    }

    // 0x6B8C50 (__thiscall, retn)
    int32 __thiscall phBoundGeometry::GetUnkD8() const
    {
        return m_nUnkD8;
    }

    // 0x6BA400 (__thiscall, retn 4)
    int32 __thiscall phBoundGeometry::ShiftCentroidOffset(const CVector* offset)
    {
        m_vecUnkA0.x += offset->x;
        m_vecUnkA0.y += offset->y;
        m_vecUnkA0.z += offset->z;

        m_vecBoundingBoxMin.x += offset->x;
        m_vecBoundingBoxMin.y += offset->y;
        m_vecBoundingBoxMin.z += offset->z;

        m_vecBoundingBoxMin.x += offset->x;
        m_vecBoundingBoxMin.y += offset->y;
        m_vecBoundingBoxMin.z += offset->z;

        m_vecCentroidOffset.x += offset->x;
        m_vecCentroidOffset.y += offset->y;
        m_vecCentroidOffset.z += offset->z;

        if (m_vecCentroidOffset.x == 0.0f && m_vecCentroidOffset.y == 0.0f && m_vecCentroidOffset.z == 0.0f)
            m_nFlags = 0;
        else
            m_nFlags = 1;

        using VFunc51Fn = int32(__thiscall*)(phBoundGeometry*);
        return reinterpret_cast<VFunc51Fn>(m_vftable[51])(this);
    }

    void phBoundBVH::InjectHooks()
    {
        Core::Hook::Install(0x6C04F0, &phBoundBVH::Ctor);
        Core::Hook::Install(0x6C05B0, &phBoundBVH::Dtor);
        Core::Hook::Install(0x6C0580, &phBoundBVH::DeletingDtor);

        Core::Log::Info("rage::phBoundBVH hooks installed (3 functions)");
    }

    // 0x6C04F0 (__thiscall, retn)
    phBoundBVH* __thiscall phBoundBVH::Ctor()
    {
        InitBoundGeometry(this);
        m_nUnkB8 = 1;
        m_vftable = reinterpret_cast<void**>(Core::Rebase(0x00EBC2A4));
        FixupBVHData(&m_pBVH);
        m_nType = 10;
        m_pBVH = nullptr;
        m_nRefCount = Core::StaticRef<uint8>(0x18A87F6) ? m_nRefCount : 1;
        m_vecUnk70 = { 0.005f, 0.005f, 0.005f };
        m_nUnkE4[0] = 0;
        m_nUnkE4[1] = 0;
        m_nUnkEC = 0;
        return this;
    }

    // 0x6C05B0 (__thiscall, jmp sub_6B8D00)
    void __thiscall phBoundBVH::Dtor()
    {
        m_vftable = reinterpret_cast<void**>(Core::Rebase(0x00EBC2A4));
        if (m_pBVH)
        {
            DestroyBVHData(m_pBVH);
            RageFree(m_pBVH);
            m_pBVH = nullptr;
        }
        m_vftable = reinterpret_cast<void**>(Core::Rebase(0x00EBD054));
        phBoundGeometry::Dtor();
    }

    // 0x6C0580 (__thiscall, retn 4)
    phBoundBVH* __thiscall phBoundBVH::DeletingDtor(uint8 flags)
    {
        Dtor();
        if ((flags & 1) != 0 && this)
        {
            RageFree(this);
        }
        return this;
    }
}
