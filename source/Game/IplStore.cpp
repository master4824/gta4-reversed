#include "StdInc.h"
#include "Game/IplStore.h"
#include "Game/Entity.h"
#include "Game/ModelInfo.h"
#include "Game/PlayerInfo.h"
#include "Game/Streaming.h"
#include "Game/Vehicle.h"
#include "Core/Hook.h"
#include "Core/Log.h"
#include <cfloat>
#include <cstring>
#include <intrin.h>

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

    void* (__cdecl* const kGetDefArray)(int32) = &CIplStore::GetDefArray;

    void __declspec(naked) HookedGetDefArray()
    {
        __asm {
            push ecx
            push edx
            push dword ptr [esp + 12]
            mov eax, kGetDefArray
            call eax
            add esp, 4
            pop edx
            pop ecx
            ret
        }
    }
}

void CIplStore::InjectHooks()
{
    Core::Hook::Install(0xB267E0, &CIplStore::CreatePool);
    Core::Hook::Install(0xB25B50, &CIplStore::AllocateDefArray);
    Core::Hook::Install(0xB25BB0, &HookedGetDefArray);
    Core::Hook::Install(0xB25BC0, &CIplStore::RequestIplIfInStreaming);
    Core::Hook::Install(0xB25BF0, &CIplStore::FindIplSlotByHash);
    Core::Hook::Install(0xB26500, &CIplStore::FindIplSlot);
    Core::Hook::Install(0xB25C40, &CIplStore::AllocateIplSlotData);
    Core::Hook::Install(0xB26120, &CIplStore::SetIplDisabled);
    Core::Hook::Install(0xB26310, &CIplStore::RemoveRelatedIpls);
    Core::Hook::Install(0xB26360, &CIplStore::RequestIplAndMark);
    Core::Hook::Install(0xB263A0, &CIplStore::RemoveIplAndMark);
    Core::Hook::Install(0xB26520, &CIplStore::SetIfIplIsRequired);
    Core::Hook::Install(0xB26560, &CIplStore::SetIfIplIsRequiredReducedBB);
    Core::Hook::Install(0xB25C80, &CIplStore::CheckIfIplLoadedAtPos);
    Core::Hook::Install(0xB265C0, &CIplStore::RequestIplAtPosImmediate);
    Core::Hook::Install(0xB25CE0, &CIplStore::LoadBinaryIplInitBounds);
    Core::Hook::Install(0xB26010, &CIplStore::RemoveIpl);
    Core::Hook::Install(0xB26160, &CIplStore::LoadRelatedIpls);
    Core::Hook::Install(0xB26410, &CIplStore::Save);
    Core::Hook::Install(0xB26480, &CIplStore::Load);
    Core::Hook::Install(0xB26610, &CIplStore::RemoveAllDynamicIpls);
    Core::Hook::Install(0xB266B0, &CIplStore::FindIplSlotFromPath);
    Core::Hook::Install(0xB26740, &CIplStore::LoadAllUnboundedIpls);
    Core::Hook::Install(0xB267C0, &CIplStore::EnsureIplsAroundPos);
    Core::Hook::Install(0xB26820, &CIplStore::PoolAllocAtIndex);
    Core::Hook::Install(0xB26850, &CIplStore::LoadTextIplInitBounds);
    Core::Hook::Install(0xB26BA0, &CIplStore::LoadBinaryIpl);
    Core::Hook::Install(0xB26FA0, &CIplStore::Update);
    Core::Hook::Install(0xB27250, &CIplStore::AddIplSlotAtIndex);
    Core::Hook::Install(0xB272F0, &CIplStore::Initialise);
    Core::Hook::Install(0xB27390, &CIplStore::AddIplSlot);
    Core::Hook::Install(0xB27420, &CIplStore::SetupGenericIpl);
    Core::Hook::Install(0xB27460, &CIplStore::LoadTextIpl);

    Core::Log::Info("CIplStore hooks installed (33 functions)");
}

// 0xB267E0
CPool<IplDef>* __cdecl CIplStore::CreatePool(int32 size, const char* name)
{
    auto* pool = static_cast<CPoolBase*>(RageAlloc(sizeof(CPoolBase)));
    if (pool)
    {
        pool->Init(size, name, sizeof(IplDef));
        ms_pPool = reinterpret_cast<CPool<IplDef>*>(pool);
    }
    else
    {
        ms_pPool = nullptr;
    }
    return ms_pPool;
}

// 0xB25B50
int32 __cdecl CIplStore::AllocateDefArray(uint32 count)
{
    void* mem = nullptr;
    if (count != 0)
    {
        const size_t bytes = ((static_cast<uint64>(count) >> 30) != 0) ? static_cast<size_t>(-1) : (4u * count);
        mem = RageAlloc(bytes);
    }

    const int32 index = ms_nDefArrayCount;
    GetDefArrays()[index] = mem;
    ms_nDefArrayCount = index + 1;
    return index;
}

// 0xB25BB0
void* __cdecl CIplStore::GetDefArray(int32 index)
{
    return GetDefArrays()[index];
}

// 0xB25BC0
int32 __cdecl CIplStore::RequestIplIfInStreaming(int32 slot, int32 flags)
{
    if (CStreaming::IsObjectInStreaming(slot, ms_nStreamingModuleId))
        return CStreaming::RequestModel(slot, ms_nStreamingModuleId, flags);
    return 0;
}

// 0xB25BF0
int32 __cdecl CIplStore::FindIplSlotByHash(uint32 hash)
{
    CPool<IplDef>* pool = ms_pPool;
    for (int32 i = 0; i < pool->m_nSize; ++i)
    {
        IplDef* def = pool->GetAt(i);
        if (def && def->m_nHash == hash)
            return i;
    }
    return -1;
}

// 0xB26500
int32 __cdecl CIplStore::FindIplSlot(const char* name)
{
    return FindIplSlotByHash(CModelInfo::HashString(name, 0));
}

// 0xB25C40
void* __cdecl CIplStore::AllocateIplSlotData(int32 slot)
{
    IplDef* def = ms_pPool->GetAt(slot);
    void* mem = RageAlloc(4);
    def->m_pData = mem;
    return mem;
}

// 0xB26120
int32 __cdecl CIplStore::SetIplDisabled(int32 slot, uint8 enabled)
{
    IplDef* def = ms_pPool->GetAt(slot);
    def->m_bDisableWhenFar = (enabled == 0) ? 1 : 0;
    return reinterpret_cast<int32>(def);
}

// 0xB26310
void __cdecl CIplStore::RemoveRelatedIpls(int32 parentIndex)
{
    CPool<IplDef>* pool = ms_pPool;
    for (int32 i = 0; i < pool->m_nSize; ++i)
    {
        IplDef* def = pool->GetAt(i);
        if (def && def->m_nParentIpl == parentIndex)
            CStreaming::RemoveModel(i, ms_nStreamingModuleId);
    }
}

// 0xB26360
int32 __cdecl CIplStore::RequestIplAndMark(int32 slot)
{
    IplDef* def = ms_pPool->GetAt(slot);
    const int32 res = CStreaming::RequestModel(slot, ms_nStreamingModuleId, 8);
    def->m_bDisableWhenFar = 1;
    def->m_bUnk55 = 0;
    return res;
}

// 0xB263A0
int32 __cdecl CIplStore::RemoveIplAndMark(int32 slot)
{
    IplDef* def = ms_pPool->GetAt(slot);
    const int32 res = CStreaming::RemoveModel(slot, ms_nStreamingModuleId);
    def->m_bDisableWhenFar = 1;
    def->m_bUnk55 = 0;
    return res;
}

namespace
{
    // 0x886F60
    bool IsPointInsideBounds(const float* bounds, const void* posPtr)
    {
        const auto* pos = static_cast<const float*>(posPtr);
        return pos[0] >= bounds[0] && pos[0] <= bounds[4]
            && pos[1] >= bounds[1] && pos[1] <= bounds[5]
            && pos[2] >= bounds[2] && pos[2] <= bounds[6];
    }

    // 0x4E0310
    bool IsPointNearBounds(const float* bounds, const void* posPtr, float radius)
    {
        const auto* pos = static_cast<const float*>(posPtr);
        return (pos[0] + radius) >= bounds[0] && (pos[0] - radius) <= bounds[4]
            && (pos[1] + radius) >= bounds[1] && (pos[1] - radius) <= bounds[5]
            && (pos[2] + radius) >= bounds[2] && (pos[2] - radius) <= bounds[6];
    }
}

// 0xB26520
int32 __cdecl CIplStore::SetIfIplIsRequired(const void* pos2D, IplDef* def)
{
    if (IsPointInsideBounds(def->m_fBounds, pos2D))
    {
        const int32 slot = ms_pPool->GetIndex(def);
        ms_pRequiredFlags[slot] |= 1u;
        return slot;
    }
    return 0;
}

// 0xB26560
int32 __cdecl CIplStore::SetIfIplIsRequiredReducedBB(const void* pos2D, IplDef* def)
{
    const float radius = def->m_bLargeBounds ? -230.0f : ms_fLoadRadius;
    if (IsPointNearBounds(def->m_fBounds, pos2D, radius))
    {
        const int32 slot = ms_pPool->GetIndex(def);
        ms_pRequiredFlags[slot] |= 1u;
        return slot;
    }
    return 0;
}

// 0xB25C80
void __cdecl CIplStore::CheckIfIplLoadedAtPos(const void* pos2D, IplDef* def)
{
    const float radius = def->m_bLargeBounds ? -290.0f : ms_fLoadRadius;
    if (!def->m_pData && IsPointNearBounds(def->m_fBounds, pos2D, radius) && !def->m_bDisableWhenFar)
        ms_bAllIplsLoaded = 0;
}

// 0xB265C0
void __cdecl CIplStore::RequestIplAtPosImmediate(const void* pos2D, IplDef* def)
{
    if (!def->m_pData && IsPointNearBounds(def->m_fBounds, pos2D, ms_fLoadRadius) && !def->m_bDisableWhenFar)
    {
        const int32 slot = ms_pPool->GetIndex(def);
        RequestIplIfInStreaming(slot, 24);
        CStreaming::LoadAllRequestedModels(1);
    }
}

namespace
{
    inline float* IplMin(IplDef* def) { return def->m_fBounds; }
    inline float* IplMax(IplDef* def) { return reinterpret_cast<float*>(def->m_pad40); }
    inline int32& IplNumBuildings(IplDef* def) { return *reinterpret_cast<int32*>(def->m_pad57 + 1); }
    inline char*  IplName(IplDef* def) { return reinterpret_cast<char*>(def->m_pad0C); }
    inline uint8& IplAutoDisable(IplDef* def) { return def->m_bUnk55; }

    inline IplDef* GetIplDefAt(int32 slot)
    {
        return CIplStore::ms_pPool->GetAt(slot);
    }

    inline void ExpandIplBounds(IplDef* def, const float* entBox)
    {
        float* bmin = IplMin(def);
        float* bmax = IplMax(def);
        for (int i = 0; i < 3; ++i)
        {
            if (entBox[i] <= bmin[i]) bmin[i] = entBox[i];
            if (bmax[i] <= entBox[i + 4]) bmax[i] = entBox[i + 4];
        }
    }

    inline void FinalizeIplBoundsAndRegister(IplDef* def)
    {
        float* bmin = IplMin(def);
        float* bmax = IplMax(def);
        const float pad = def->m_bLargeBounds ? 350.0f : 200.0f;
        for (int i = 0; i < 3; ++i)
        {
            bmin[i] -= pad;
            bmax[i] += pad;
        }
        float rect[4] = { bmin[0], bmax[1], bmax[0], bmin[1] };
        Core::Hook::CallMethod<void>(0x008DE330, CIplStore::ms_pQuadTree, def, rect);
    }

    struct TempPtrArray
    {
        CEntity** data = nullptr;
        uint16    count = 0;
        uint16    capacity = 0;
    };
}

// 0xB25CE0
bool __cdecl CIplStore::LoadBinaryIplInitBounds(int32 slot, const int32* data, int32 /*size*/)
{
    IplDef* def = GetIplDefAt(slot);
    const int32 version = data[0];
    const int32 numInst = data[1];
    IplNumBuildings(def) = numInst;
    const uint32 bytes = (static_cast<uint64>(static_cast<uint32>(numInst)) >> 30) ? 0xFFFFFFFFu : (static_cast<uint32>(numInst) * 4u);
    auto** buildings = static_cast<CEntity**>(Core::Hook::Call<void*>(0x004011D0, bytes));
    def->m_pData = buildings;

    void** defArray = (def->m_nParentIpl != -1) ? static_cast<void**>(GetDefArray(def->m_nParentIpl)) : nullptr;
    const auto* instData = data + 17;
    auto*& tempOut = Core::StaticRef<CEntity**>(0x0168FFB0);

    int32 placed = 0;
    for (int32 i = 0; i < numInst; ++i)
    {
        CEntity* ent = nullptr;
        if (version >= 3)
        {
            ent = Core::Hook::Call<CEntity*>(0x008D6390, instData + i * 12, Core::Rebase(0x00DA5BAB));
        }
        else
        {
            uint32 tmp[12]{};
            std::memcpy(tmp, instData + i * 11, 11 * sizeof(uint32));
            ent = Core::Hook::Call<CEntity*>(0x008D6390, tmp, Core::Rebase(0x00DA5BAA));
        }
        if (!ent) continue;

        ent->m_nUnk5C ^= (static_cast<uint16>(slot) ^ ent->m_nUnk5C) & 0x1FFFu;
        const int32 lodIdx = static_cast<int32>(reinterpret_cast<intptr_t>(ent->m_pLod));
        if (lodIdx == -1 || !defArray[lodIdx])
        {
            ent->m_pLod = nullptr;
        }
        else
        {
            auto* parentLod = static_cast<uint8*>(defArray[lodIdx]);
            ent->m_nFlags |= 0x40000000u;
            ent->m_pLod = parentLod;
            ++parentLod[0x61];
            if (tempOut)
                *tempOut++ = ent;
        }
        if (*reinterpret_cast<float*>(&ent->m_nUnk50) > 150.0f)
            def->m_bLargeBounds = 1;
        ent->m_nUnk41 = 1;
        Core::Hook::Call<void>(0x00817350, ent, 0);
        buildings[placed++] = ent;

        alignas(16) float box[8]{};
        using VtBoxFn = void(__thiscall*)(void*, float*);
        reinterpret_cast<VtBoxFn>(ent->m_vftable[27])(ent, box);
        ExpandIplBounds(def, box);
    }

    IplNumBuildings(def) = placed;
    FinalizeIplBoundsAndRegister(def);
    return true;
}

// 0xB26010
void __cdecl CIplStore::RemoveIpl(int32 slot)
{
    IplDef* def = GetIplDefAt(slot);
    auto* objPool = Core::StaticRef<uint32*>(0x01350CE0);
    auto* objData = reinterpret_cast<uint8*>(objPool[0]);
    auto* objFlags = reinterpret_cast<int8*>(objPool[1]);
    const int32 objCount = static_cast<int32>(objPool[2]);
    const uint32 objStride = objPool[3];

    for (int32 i = 0; i < objCount; ++i)
    {
        if (objFlags[i] >= 0)
        {
            uint8* obj = objData + static_cast<size_t>(i) * objStride;
            if (obj && (*reinterpret_cast<uint16*>(obj + 0x5C) & 0x1FFFu) == static_cast<uint16>(slot))
            {
                if (auto* dummy = *reinterpret_cast<uint8**>(obj + 0x27C))
                {
                    dummy[0x41] = 2;
                    Core::Hook::Call<void>(0x00817350, dummy, 0);
                    Core::Hook::CallMethod<void>(0x008DF7A0, obj);
                }
                Core::Hook::Call<void>(0x008E05C0, obj);
            }
        }
    }

    auto** buildings = static_cast<CEntity**>(def->m_pData);
    const int32 numBuildings = IplNumBuildings(def);
    for (int32 j = 0; j < numBuildings; ++j)
    {
        CEntity* ent = buildings[j];
        *reinterpret_cast<uint16*>(reinterpret_cast<uint8*>(ent) + 0x5E) |= 1u;
        if (!ent->HasIdentityMatrix())
        {
            Core::Hook::Call<void>(0x008173C0, ent, 0);
            if (ent)
            {
                using VtDtorFn = void(__thiscall*)(void*, uint8);
                reinterpret_cast<VtDtorFn>(ent->m_vftable[0])(ent, 1);
            }
        }
    }

    Core::Hook::Call<void>(0x005B1C10, def->m_pData);
    def->m_pData = nullptr;
    Core::Hook::Call<void>(0x00B3D5C0, slot);
    Core::Hook::Call<void>(0x00889E30, slot);
}

// 0xB26160
int32 __cdecl CIplStore::LoadRelatedIpls(const char* iplName, int32 defArrayIdx, void** outEntityBuf)
{
    char streamName[32]{}, strbigName[32]{};
    const char* base = Core::Hook::Call<const char*>(0x005B2820, iplName);
    Core::Hook::Call<void>(0x005B2890, streamName, 32, base);
    std::strcpy(strbigName, streamName);
    std::strcat(streamName, "_stream");
    std::strcat(strbigName, "_strbig");

    auto*& tempOut = Core::StaticRef<CEntity**>(0x0168FFB0);
    tempOut = reinterpret_cast<CEntity**>(outEntityBuf);
    const size_t lenStream = std::strlen(streamName);
    const size_t lenStrbig = std::strlen(strbigName);
    const int32 poolSize = ms_pPool->m_nSize;

    for (int32 i = 0; i < poolSize; ++i)
    {
        IplDef* def = GetIplDefAt(i);
        if (!def) continue;
        const bool isStream = (Core::Hook::Call<int32>(0x00D12A22, streamName, IplName(def), lenStream) == 0);
        const bool isStrbig = (Core::Hook::Call<int32>(0x00D12A22, strbigName, IplName(def), lenStrbig) == 0);
        if (isStream || isStrbig)
        {
            if (defArrayIdx == -1)
                defArrayIdx = AllocateDefArray(0);
            def->m_nParentIpl = defArrayIdx;
            def->m_bLargeBounds = isStrbig ? 1 : 0;
            SetIplDisabled(i, 1);
            CStreaming::RequestModel(i, ms_nStreamingModuleId, 8);
        }
    }

    CStreaming::LoadAllRequestedModels(false);
    const int32 written = static_cast<int32>(tempOut - reinterpret_cast<CEntity**>(outEntityBuf));
    tempOut = nullptr;
    return written;
}

// 0xB26410
bool __cdecl CIplStore::Save()
{
    int32 count = 500;
    Core::Hook::Call<void>(0x0082DEA0, &count, 4);
    for (int32 i = 1; i < 500; ++i)
    {
        IplDef* def = GetIplDefAt(i);
        uint8 flag = (def && def->m_pData && def->m_bDisableWhenFar) ? 1 : 0;
        Core::Hook::Call<void>(0x0082DEA0, &flag, 1);
    }
    return true;
}

// 0xB26480
bool __cdecl CIplStore::Load()
{
    int32 count = 0;
    Core::Hook::Call<void>(0x0082DEB0, &count, 4);
    const uint8 skip = Core::StaticRef<uint8>(0x011DC169);
    for (int32 i = 1; i < 500; ++i)
    {
        uint8 flag = 0;
        Core::Hook::Call<void>(0x0082DEB0, &flag, 1);
        if (!skip)
        {
            if (IplDef* def = GetIplDefAt(i))
            {
                if (flag) RequestIplAndMark(i);
                else if (def->m_pData && def->m_bDisableWhenFar) RemoveIplAndMark(i);
            }
        }
    }
    return true;
}

// 0xB26610
void __cdecl CIplStore::RemoveAllDynamicIpls()
{
    const int32 poolSize = ms_pPool->m_nSize;
    for (int32 i = 1; i < poolSize; ++i)
    {
        if (IplDef* def = GetIplDefAt(i))
        {
            if (def->m_nParentIpl == -1)
                RemoveIplAndMark(i);
        }
    }
    for (int32 j = 1; j < poolSize; ++j)
    {
        if (IplDef* def = GetIplDefAt(j))
        {
            if (!def->m_bDisableWhenFar)
            {
                CStreaming::RemoveModel(j, ms_nStreamingModuleId);
                if (IplAutoDisable(def))
                    def->m_bDisableWhenFar = 1;
            }
        }
    }
}

// 0xB266B0
int32 __cdecl CIplStore::FindIplSlotFromPath(const char* path)
{
    const char* slash = Core::Hook::Call<const char*>(0x00D13D20, path, '\\');
    if (!slash) return -1;
    const char* dot = Core::Hook::Call<const char*>(0x00D0FA00, slash, '.');
    if (!dot) return -1;

    char name[32]{};
    const size_t len = static_cast<size_t>(dot - (slash + 1));
    std::memcpy(name, slash + 1, len);
    std::memcpy(name + len, "_stream", 8);
    return FindIplSlot(name);
}

// 0xB26740
void __cdecl CIplStore::LoadAllUnboundedIpls()
{
    const int32 poolSize = ms_pPool->m_nSize;
    for (int32 i = 1; i < poolSize; ++i)
    {
        if (IplDef* def = GetIplDefAt(i))
        {
            const float* bmin = IplMin(def);
            const float* bmax = IplMax(def);
            if (bmin[0] > bmax[0] || bmin[1] > bmax[1] || bmin[2] > bmax[2])
            {
                CStreaming::RequestModel(i, ms_nStreamingModuleId, 24);
                CStreaming::LoadAllRequestedModels(true);
                CStreaming::RemoveModel(i, ms_nStreamingModuleId);
            }
        }
    }
}

// 0xB267C0
void __cdecl CIplStore::EnsureIplsAroundPos(const void* pos)
{
    Core::Hook::CallMethod<void>(0x008DE130, ms_pQuadTree, pos, reinterpret_cast<void*>(Core::Rebase(0x00B26520)));
}

// 0xB26820
void* __fastcall CIplStore::PoolAllocAtIndex(uint32* pool, void* /*edx*/, int32 handle)
{
    void* slot = reinterpret_cast<uint8*>(pool[0]) + static_cast<size_t>(handle >> 8) * pool[3];
    Core::Hook::CallMethod<void>(0x0096C6C0, pool, handle);
    ++pool[5];
    return slot;
}

// 0xB26850
bool __cdecl CIplStore::LoadTextIplInitBounds(int32 slot, const char* data, int32 size)
{
    IplDef* def = GetIplDefAt(slot);
    TempPtrArray tempArr{};
    const char* cursor = data;
    void** defArray = (def->m_nParentIpl != -1) ? static_cast<void**>(GetDefArray(def->m_nParentIpl)) : nullptr;
    auto*& tempOut = Core::StaticRef<CEntity**>(0x0168FFB0);

    bool inInst = false;
    while (char* line = Core::Hook::Call<char*>(0x008D09A0, &cursor, &size))
    {
        if (!line[0] || line[0] == '#') continue;
        if (!inInst)
        {
            if (line[0] == 'i' && line[1] == 'n' && line[2] == 's' && line[3] == 't')
                inInst = true;
        }
        else if (line[0] == 'e' && line[1] == 'n' && line[2] == 'd')
        {
            inInst = false;
        }
        else if (CEntity* ent = Core::Hook::Call<CEntity*>(0x008D77E0, line))
        {
            ent->m_nUnk5C ^= (static_cast<uint16>(slot) ^ ent->m_nUnk5C) & 0x1FFFu;
            const int32 lodIdx = static_cast<int32>(reinterpret_cast<intptr_t>(ent->m_pLod));
            if (lodIdx == -1)
            {
                ent->m_pLod = nullptr;
            }
            else
            {
                auto* parentLod = static_cast<uint8*>(defArray[lodIdx]);
                Core::Hook::CallMethod<void>(0x008033A0, ent, parentLod);
                ++parentLod[0x61];
                if (tempOut)
                    *tempOut++ = ent;
            }
            ent->m_nUnk41 = 1;
            Core::Hook::Call<void>(0x00817350, ent, 0);
            *Core::Hook::CallMethod<CEntity**>(0x00ABDDF0, &tempArr, 16) = ent;
            if (*reinterpret_cast<float*>(&ent->m_nUnk50) > 150.0f)
                def->m_bLargeBounds = 1;

            alignas(16) float box[8]{};
            using VtBoxFn = void(__thiscall*)(void*, float*);
            reinterpret_cast<VtBoxFn>(ent->m_vftable[27])(ent, box);
            ExpandIplBounds(def, box);
        }
    }

    IplNumBuildings(def) = tempArr.count;
    auto** buildings = static_cast<CEntity**>(Core::Hook::Call<void*>(0x004011D0, static_cast<uint32>(tempArr.count) * 4u));
    def->m_pData = buildings;
    for (int32 i = 0; i < tempArr.count; ++i)
        buildings[i] = tempArr.data[i];

    FinalizeIplBoundsAndRegister(def);
    if (tempArr.capacity)
        Core::Hook::Call<void>(0x005B1C10, tempArr.data);
    return true;
}

// 0xB26BA0
bool __cdecl CIplStore::LoadBinaryIpl(int32 slot, const int32* data, int32 size)
{
    IplDef* def = GetIplDefAt(slot);
    const float* bmin = IplMin(def);
    const float* bmax = IplMax(def);
    if (bmin[0] > bmax[0] || bmin[1] > bmax[1] || bmin[2] > bmax[2])
        return LoadBinaryIplInitBounds(slot, data, size);

    TempPtrArray mloArr{};
    auto*& globalArr = Core::StaticRef<void*>(0x0134F4F0);
    Core::Hook::Call<void>(0x005B1C10, globalArr);
    globalArr = nullptr;
    Core::StaticRef<uint16>(0x0134F4F4) = 0;
    Core::StaticRef<uint16>(0x0134F4F6) = 0;

    const int32 version = data[0];
    const int32 numInst = data[1];
    const auto* baseBytes = reinterpret_cast<const uint8*>(data + 17);
    const size_t instBytes = static_cast<size_t>(numInst) * (version >= 3 ? 48u : 44u);
    const uint8* carGenPtr = baseBytes + instBytes + static_cast<size_t>(data[2]) * 68u + static_cast<size_t>(data[3]) * 48u;
    const uint8* tcycPtr   = carGenPtr + static_cast<size_t>(data[4]) * 56u;
    const uint8* mloPtr    = tcycPtr + static_cast<size_t>(data[5] + data[6]) * 44u + static_cast<size_t>(data[7]) * 20u;

    IplNumBuildings(def) = numInst;
    const uint32 bytes = (static_cast<uint64>(static_cast<uint32>(numInst)) >> 30) ? 0xFFFFFFFFu : (static_cast<uint32>(numInst) * 4u);
    auto** buildings = static_cast<CEntity**>(Core::Hook::Call<void*>(0x004011D0, bytes));
    def->m_pData = buildings;

    void** defArray = (def->m_nParentIpl != -1) ? static_cast<void**>(GetDefArray(def->m_nParentIpl)) : nullptr;
    auto** modelPtrs = reinterpret_cast<CBaseModelInfo**>(Core::Rebase(0x015F73B0));

    int32 placed = 0;
    for (int32 i = 0; i < numInst; ++i)
    {
        CEntity* ent = nullptr;
        if (version >= 3)
        {
            ent = Core::Hook::Call<CEntity*>(0x008D6390, baseBytes + i * 48, Core::Rebase(0x00DA5BA9));
        }
        else
        {
            uint32 tmp[12]{};
            std::memcpy(tmp, baseBytes + i * 44, 44);
            *reinterpret_cast<float*>(&tmp[11]) = -1.0f;
            ent = Core::Hook::Call<CEntity*>(0x008D6390, tmp, Core::Rebase(0x00DA5A6F));
        }
        if (!ent) continue;

        ent->m_nUnk5C ^= (static_cast<uint16>(slot) ^ ent->m_nUnk5C) & 0x1FFFu;
        const int32 lodIdx = static_cast<int32>(reinterpret_cast<intptr_t>(ent->m_pLod));
        if (lodIdx == -1)
        {
            ent->m_pLod = nullptr;
        }
        else
        {
            auto* parentLod = static_cast<uint8*>(defArray[lodIdx]);
            ent->m_pLod = parentLod;
            const uint32 hasLod = parentLod ? 1u : ((ent->m_nFlags >> 30) & 1u);
            ent->m_nFlags ^= (ent->m_nFlags ^ (hasLod << 30)) & 0x40000000u;
            if (parentLod) ++parentLod[0x61];
        }
        if (modelPtrs[ent->m_nModelIndex]->GetModelType() == 2)
            *Core::Hook::CallMethod<CEntity**>(0x00ABDDF0, &mloArr, 16) = ent;

        ent->m_nUnk41 = 1;
        Core::Hook::Call<void>(0x00817350, ent, 0);
        buildings[placed++] = ent;
    }
    IplNumBuildings(def) = placed;

    for (int32 i = 0; i < data[4]; ++i)
        Core::Hook::Call<void>(0x008D1BE0, carGenPtr + i * 56, slot);

    for (int32 i = 0; i < data[5]; ++i)
    {
        const auto* e = reinterpret_cast<const float*>(tcycPtr + i * 44);
        const auto* ei = reinterpret_cast<const int32*>(tcycPtr + i * 44);
        alignas(16) float box[8] = { e[0], e[1], e[2], 0.0f, e[3], e[4], e[5], 0.0f };
        Core::Hook::Call<void>(0x00888610, box, ei[10], e[6], e[7], ei[8], ei[9], slot);
    }

    for (int32 i = 0; i < data[9]; ++i)
    {
        const uint8* mlo = mloPtr + i * 64;
        const int32 idx = *reinterpret_cast<const int32*>(mlo + 0x1C);
        Core::Hook::Call<void>(0x008D16F0, mlo, mloArr.data[idx]);
    }

    Core::Hook::Call<void>(0x005B1C10, mloArr.data);
    return true;
}

// 0xB26FA0
void __cdecl CIplStore::Update(const void* pos, bool ignorePlayerVelocity)
{
    const auto* posF = static_cast<const float*>(pos);
    float p[3] = { posF[0], posF[1], posF[2] };
    if (CStreaming::IsStreamingDisabled())
        return;

    if (!ignorePlayerVelocity)
    {
        const int32 playerIdx = Core::StaticRef<int32>(0x00F1CC68);
        if (playerIdx != -1 && reinterpret_cast<void**>(Core::Rebase(0x011A7008))[playerIdx])
        {
            if (CVehicle* veh = CPlayerInfo::FindPlayerVehicle(nullptr))
            {
                alignas(16) float vel[4]{};
                using VtVelFn = void(__thiscall*)(void*, float*);
                reinterpret_cast<VtVelFn>((*reinterpret_cast<void***>(veh))[59])(veh, vel);
                auto clamp50 = [](float v) { return (v > 50.0f) ? 50.0f : ((v < -50.0f) ? -50.0f : v); };
                p[0] += clamp50(vel[0] * 2.0f);
                p[1] += clamp50(vel[1] * 2.0f);
            }
        }
    }

    EnsureIplsAroundPos(p);
    if (ms_bIplsNeededAtPosn)
        EnsureIplsAroundPos(reinterpret_cast<const void*>(Core::Rebase(0x00F3BE50)));

    ms_fLoadRadius = 40.0f - Core::StaticRef<float>(0x00F3BE44);

    auto* entry = Core::StaticRef<uint8*>(0x01544AD0) + 4;
    void* vehPool = Core::StaticRef<void*>(0x01619240);
    void* pedPool = Core::StaticRef<void*>(0x018A82AC);

    for (int32 i = 0; i < 256; ++i, entry += 0x2C)
    {
        uint8* ent = nullptr;
        if (entry[0] == 1)
        {
            ent = Core::Hook::CallMethod<uint8*>(0x00426700, vehPool, *reinterpret_cast<int32*>(entry + 4));
            if (!ent || (*reinterpret_cast<uint32*>(ent + 0x28) & 0x7C00u) == 0x0C00u) continue;
        }
        else if (entry[0] == 2)
        {
            ent = Core::Hook::CallMethod<uint8*>(0x00426700, pedPool, *reinterpret_cast<int32*>(entry + 4));
            if (ent)
            {
                const int32 st = *reinterpret_cast<int32*>(ent + 0xA84);
                if (st == 1 || st == 2) continue;
            }
        }
        if (!ent) continue;
        using VtBoolFn = bool(__thiscall*)(void*);
        if (!reinterpret_cast<VtBoolFn>((*reinterpret_cast<void***>(ent))[56])(ent)) continue;
        const uint32 f = *reinterpret_cast<uint32*>(ent + 0x24);
        if ((f & 4u) || (f & 0x10u)) continue;

        auto* mat = *reinterpret_cast<uint8**>(ent + 0x20);
        const void* entPos = mat ? (mat + 0x30) : (ent + 0x10);
        Core::Hook::CallMethod<void>(0x008DE130, ms_pQuadTree, entPos, reinterpret_cast<void*>(Core::Rebase(0x00B26560)));
    }

    const int32 poolSize = ms_pPool->m_nSize;
    for (int32 i = 1; i < poolSize; ++i)
    {
        IplDef* def = GetIplDefAt(i);
        if (!def || def->m_bDisableWhenFar) continue;
        uint8& rf = ms_pRequiredFlags[i];
        if ((rf & 3u) || def->m_nUnk04 > 0)
        {
            CStreaming::RequestModel(i, ms_nStreamingModuleId, 24);
            rf = (rf & 0xFCu) | 4u;
        }
        else if (rf & 4u)
        {
            CStreaming::RemoveModel(i, ms_nStreamingModuleId);
            if (IplAutoDisable(def))
                def->m_bDisableWhenFar = 1;
            rf &= ~4u;
        }
    }

    if (!ignorePlayerVelocity)
        ms_bIplsNeededAtPosn = 0;
}

// 0xB27250
int32 __cdecl CIplStore::AddIplSlotAtIndex(int32 handle, const char* name)
{
    auto* def = static_cast<IplDef*>(PoolAllocAtIndex(reinterpret_cast<uint32*>(ms_pPool), nullptr, handle));
    Core::Hook::CallMethod<void>(0x00BBC520, def, name);
    float* bmin = IplMin(def);
    float* bmax = IplMax(def);
    bmin[0] = bmin[1] = bmin[2] = FLT_MAX;
    bmax[0] = bmax[1] = bmax[2] = -FLT_MAX;
    def->m_bDisableWhenFar = 1;
    IplAutoDisable(def) = 0;
    def->m_bLargeBounds = 0;
    IplNumBuildings(def) = 0;
    def->m_nParentIpl = -1;
    return ms_pPool->GetIndex(def);
}

// 0xB272F0
void* __cdecl CIplStore::Initialise(int32 size, const char* name, int32 maxDepth, float reducedDist)
{
    CreatePool(size, name);
    ms_pRequiredFlags = static_cast<uint8*>(Core::Hook::Call<void*>(0x004011D0, size));
    std::memset(ms_pRequiredFlags, 0, static_cast<size_t>(size));

    float worldRect[4] = { -3000.0f, 3000.0f, 3000.0f, -3000.0f };
    void* qtNode = Core::Hook::CallMethod<void*>(0x0096D520, Core::StaticRef<void*>(0x013504D0));
    ms_pQuadTree = qtNode ? Core::Hook::CallMethod<void*>(0x008DE0F0, qtNode, worldRect, maxDepth) : nullptr;
    Core::StaticRef<float>(0x00F3BE44) = reducedDist;
    ms_bIplsNeededAtPosn = 0;
    return ms_pQuadTree;
}

// 0xB27390
int32 __cdecl CIplStore::AddIplSlot(const char* name)
{
    auto* def = static_cast<IplDef*>(ms_pPool->New());
    Core::Hook::CallMethod<void>(0x00BBC520, def, name);
    float* bmin = IplMin(def);
    float* bmax = IplMax(def);
    bmin[0] = bmin[1] = bmin[2] = FLT_MAX;
    bmax[0] = bmax[1] = bmax[2] = -FLT_MAX;
    def->m_bDisableWhenFar = 1;
    IplAutoDisable(def) = 0;
    def->m_bLargeBounds = 0;
    IplNumBuildings(def) = 0;
    def->m_nParentIpl = -1;
    return ms_pPool->GetIndex(def);
}

// 0xB27420
void* __cdecl CIplStore::SetupGenericIpl()
{
    int32 slot = FindIplSlot("generic");
    if (slot == -1) slot = AddIplSlotAtIndex(0, "generic");
    void* res = AllocateIplSlotData(slot);
    ms_nDefArrayCount = 0;
    Core::StaticRef<CEntity**>(0x0168FFB0) = nullptr;
    return res;
}

// 0xB27460
bool __cdecl CIplStore::LoadTextIpl(int32 slot, const char* data, int32 size)
{
    IplDef* def = GetIplDefAt(slot);
    const float* bmin = IplMin(def);
    const float* bmax = IplMax(def);
    if (bmin[0] > bmax[0] || bmin[1] > bmax[1] || bmin[2] > bmax[2])
        return LoadTextIplInitBounds(slot, data, size);

    void** defArray = (def->m_nParentIpl != -1) ? static_cast<void**>(GetDefArray(def->m_nParentIpl)) : nullptr;
    const int32 numBuildings = IplNumBuildings(def);
    const uint32 bytes = (static_cast<uint64>(static_cast<uint32>(numBuildings)) >> 30)
        ? 0xFFFFFFFFu : (static_cast<uint32>(numBuildings) * 4u);
    auto** buildings = static_cast<CEntity**>(Core::Hook::Call<void*>(0x004011D0, bytes));
    def->m_pData = buildings;

    const char* cursor = data;
    bool inInst = false;
    int32 placed = 0;
    while (char* line = Core::Hook::Call<char*>(0x008D09A0, &cursor, &size))
    {
        if (!line[0] || line[0] == '#') continue;
        if (!inInst)
        {
            if (line[0] == 'i' && line[1] == 'n' && line[2] == 's' && line[3] == 't')
                inInst = true;
        }
        else if (line[0] == 'e' && line[1] == 'n' && line[2] == 'd')
        {
            inInst = false;
        }
        else if (CEntity* ent = Core::Hook::Call<CEntity*>(0x008D77E0, line))
        {
            ent->m_nUnk5C ^= (static_cast<uint16>(slot) ^ ent->m_nUnk5C) & 0x1FFFu;
            const int32 lodIdx = static_cast<int32>(reinterpret_cast<intptr_t>(ent->m_pLod));
            if (lodIdx == -1)
            {
                ent->m_pLod = nullptr;
            }
            else
            {
                auto* parentLod = static_cast<uint8*>(defArray[lodIdx]);
                Core::Hook::CallMethod<void>(0x008033A0, ent, parentLod);
                ++parentLod[0x61];
            }
            ent->m_nUnk41 = 1;
            Core::Hook::Call<void>(0x00817350, ent, 0);
            if (placed < numBuildings)
                buildings[placed++] = ent;
        }
    }
    return true;
}
