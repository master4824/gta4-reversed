#include "StdInc.h"
#include "Game/ModelInfo.h"
#include "Game/Streaming.h"
#include "Game/TxdStore.h"
#include "Core/Hook.h"
#include "Core/Log.h"
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace
{
    int16           (__cdecl* const kSortModelHashTable)()          = &CModelInfo::SortModelHashTable;
    CBaseModelInfo* (__cdecl* const kGetModelInfo)(uint32, int32*)  = &CModelInfo::GetModelInfo;
    int32           (__cdecl* const kGetModelIndex)(uint32)         = &CModelInfo::GetModelIndex;
    int32           (__cdecl* const kGetModelIndexFromName)(const char*) = &CModelInfo::GetModelIndexFromName;
    int32           (__cdecl* const kGetModelRefCount)(int32)       = &CModelInfo::GetModelRefCount;
    void*           (__cdecl* const kGetModelDrawData)(int32)       = &CModelInfo::GetModelDrawData;
    void*           (__cdecl* const kGetModelFragType)(int32)       = &CModelInfo::GetModelFragType;

    // Preserve ECX and EDX across short __cdecl leaf hooks for LTCG callers in GTAIV.exe
    void __declspec(naked) HookedSortModelHashTable()
    {
        __asm {
            push ecx
            push edx
            mov eax, kSortModelHashTable
            call eax
            pop edx
            pop ecx
            ret
        }
    }

    void __declspec(naked) HookedGetModelInfo()
    {
        __asm {
            push ecx
            push edx
            push dword ptr [esp + 16]
            push dword ptr [esp + 16]
            mov eax, kGetModelInfo
            call eax
            add esp, 8
            pop edx
            pop ecx
            ret
        }
    }

    void __declspec(naked) HookedGetModelIndex()
    {
        __asm {
            push ecx
            push edx
            push dword ptr [esp + 12]
            mov eax, kGetModelIndex
            call eax
            add esp, 4
            pop edx
            pop ecx
            ret
        }
    }

    void __declspec(naked) HookedGetModelIndexFromName()
    {
        __asm {
            push ecx
            push edx
            push dword ptr [esp + 12]
            mov eax, kGetModelIndexFromName
            call eax
            add esp, 4
            pop edx
            pop ecx
            ret
        }
    }

    void __declspec(naked) HookedGetModelRefCount()
    {
        __asm {
            push ecx
            push edx
            push dword ptr [esp + 12]
            mov eax, kGetModelRefCount
            call eax
            add esp, 4
            pop edx
            pop ecx
            ret
        }
    }

    void __declspec(naked) HookedGetModelDrawData()
    {
        __asm {
            push ecx
            push edx
            push dword ptr [esp + 12]
            mov eax, kGetModelDrawData
            call eax
            add esp, 4
            pop edx
            pop ecx
            ret
        }
    }

    void __declspec(naked) HookedGetModelFragType()
    {
        __asm {
            push ecx
            push edx
            push dword ptr [esp + 12]
            mov eax, kGetModelFragType
            call eax
            add esp, 4
            pop edx
            pop ecx
            ret
        }
    }

    template <typename Ret, typename... Args>
    inline Ret CallVTable(void* obj, size_t idx, Args... args)
    {
        void** vtable = *reinterpret_cast<void***>(obj);
        using Fn = Ret(__thiscall*)(void*, Args...);
        return reinterpret_cast<Fn>(vtable[idx])(obj, args...);
    }

    template <uint32 ElemSize, uint32 CookieBytes, uintptr_t CtorAddr>
    void* __fastcall AllocateStoreArray(CModelInfoStore* store)
    {
        const uint32 count = store->m_nCapacity;
        store->m_nCount = 0;
        const uint64 bytes = static_cast<uint64>(count) * ElemSize;
        uint32 total = (bytes >> 32) ? 0xFFFFFFFFu : static_cast<uint32>(bytes);
        if (total > 0xFFFFFFFFu - CookieBytes)
            total = 0xFFFFFFFFu;
        else
            total += CookieBytes;

        auto* raw = static_cast<uint32*>(Core::Hook::Call<void*>(0x4011D0, total));
        if (!raw)
        {
            store->m_pData = nullptr;
            return nullptr;
        }
        *raw = count;
        void* elems = reinterpret_cast<uint8*>(raw) + CookieBytes;
        Core::Hook::CallStdcall<void>(0x401020, elems, ElemSize, count, reinterpret_cast<void*>(Core::Rebase(CtorAddr)));
        store->m_pData = elems;
        return elems;
    }

    template <uint32 Stride>
    void __fastcall ForEachStore(CModelInfoStore* store, void*, void(__thiscall* fn)(void*))
    {
        auto* base = static_cast<uint8*>(store->m_pData);
        for (int32 i = 0; i < static_cast<int32>(store->m_nCount); ++i)
        {
            fn(base + static_cast<size_t>(i) * Stride);
        }
    }

    template <uintptr_t StoreAddr, uint32 Stride>
    CBaseModelInfo* AddModelToStore(const char* name)
    {
        auto* store = reinterpret_cast<CModelInfoStore*>(Core::Rebase(StoreAddr));
        auto* mi = reinterpret_cast<CBaseModelInfo*>(
            static_cast<uint8*>(store->m_pData) + static_cast<size_t>(store->m_nCount++) * Stride);
        CallVTable<void>(mi, 1); // Init
        mi->m_nHash = Core::Hook::Call<uint32>(0x7BDBF0, name);
        CModelInfo::ms_modelInfoPtrs[CModelInfo::ms_nModelInfoCount] = mi;
        CModelInfo::ms_bHashTableSorted = 0;
        auto* entry = Core::Hook::CallMethod<ModelHashEntry*>(0x91D2C0, reinterpret_cast<void*>(Core::Rebase(0xF2C240)), 16);
        entry->hash = mi->m_nHash;
        entry->index = CModelInfo::ms_nModelInfoCount++;
        return mi;
    }

    template <uint32 CookieBytes>
    void FreeStoreArray(uintptr_t ptrGlobalAddr)
    {
        auto*& ptr = Core::StaticRef<uint8*>(ptrGlobalAddr);
        if (ptr)
        {
            uint8* header = ptr - CookieBytes;
            if (*reinterpret_cast<uint32*>(header) != 0)
                CallVTable<void>(ptr, 0, 3);
            else
                Core::Hook::Call<void>(0x5B1C10, header);
            ptr = nullptr;
        }
    }

    void DefragEntityPool(uintptr_t poolPtrAddr, int32 modelIndex, void* defragMap)
    {
        auto* pool = Core::StaticRef<uint32*>(poolPtrAddr);
        auto* data = reinterpret_cast<uint8*>(pool[0]);
        auto* flags = reinterpret_cast<int8*>(pool[1]);
        int32 idx = static_cast<int32>(pool[2]);
        const uint32 stride = pool[3];
        while (idx > 0)
        {
            --idx;
            if (flags[idx] >= 0)
            {
                uint8* ent = data + static_cast<size_t>(idx) * stride;
                if (ent && *reinterpret_cast<int16*>(ent + 0x2E) == modelIndex)
                    CallVTable<void>(ent, 18, defragMap); // +0x48
            }
        }
    }
}

void CModelInfo::InjectHooks()
{
    Core::Hook::Install(0x988410, &InitSeatSubStruct);
    Core::Hook::Install(0x988440, &RemoveDrawable);
    Core::Hook::Install(0x988470, &RemoveFragType);
    Core::Hook::Install(0x9884A0, &AddModelRef);
    Core::Hook::Install(0x9884B0, &RemoveModelRef);
    Core::Hook::Install(0x9884C0, &HookedGetModelRefCount);
    Core::Hook::Install(0x9884D0, &Init);
    Core::Hook::Install(0x988500, &HookedGetModelDrawData);
    Core::Hook::Install(0x9885B0, &HookedGetModelFragType);
    Core::Hook::Install(0x9885C0, &PlaceFragType);

    Core::Hook::Install(0x988670, &GetPedModelStore);
    Core::Hook::Install(0x988680, &GetVehicleModelStore);
    Core::Hook::Install(0x988690, &Get2dEffectPtrStore);
    Core::Hook::Install(0x9886A0, &GetStore_F2C1A0);
    Core::Hook::Install(0x9886B0, &GetStore_F2C17C);
    Core::Hook::Install(0x9886C0, &GetStore_F2C170);
    Core::Hook::Install(0x9886D0, &GetStore_F2C188);
    Core::Hook::Install(0x9886E0, &GetStore_F2C1AC);
    Core::Hook::Install(0x9886F0, &GetStore_F2C1B8);
    Core::Hook::Install(0x988700, &GetStore_1615810);
    Core::Hook::Install(0x988710, &GetStore_F2C1C4);
    Core::Hook::Install(0x988720, &GetStore_F2C1D0);
    Core::Hook::Install(0x988730, &GetStore_F2C1DC);
    Core::Hook::Install(0x988740, &GetStore_F2C1E8);
    Core::Hook::Install(0x988750, &GetStore_F2C1F4);
    Core::Hook::Install(0x988760, &GetStore_F2C200);
    Core::Hook::Install(0x988770, &GetStore_F2C20C);
    Core::Hook::Install(0x988780, &GetStore_F2C218);
    Core::Hook::Install(0x988790, &GetStore_F2C224);
    Core::Hook::Install(0x9887A0, &GetStore_F2C230);

    Core::Hook::Install(0x9887B0, &AllocateStoreArray<0x6C, 4, 0xBBDDF0>);
    Core::Hook::Install(0x988C00, &CModelInfo::CompareHashEntries);
    Core::Hook::Install(0x988C20, &ForEachStore<0x60>);
    Core::Hook::Install(0x988C50, &ForEachStore<0x70>);
    Core::Hook::Install(0x988C80, &ForEachStore<0x80>);
    Core::Hook::Install(0x988CB0, &ForEachStore<0x3D0>);
    Core::Hook::Install(0x988E00, &CBaseModelInfo::CallVirtualShutdown);
    Core::Hook::Install(0x988E50, &CBaseModelInfo::GetPedModelType);
    Core::Hook::Install(0x988E60, &CBaseModelInfo::GetPedField70);
    Core::Hook::Install(0x988E70, &CBaseModelInfo::GetPedField78);
    Core::Hook::Install(0x988E80, &CBaseModelInfo::GetPedByte134);
    Core::Hook::Install(0x9890B0, &CBaseModelInfo::GetVehicleModelType);
    Core::Hook::Install(0x9890D0, &CBaseModelInfo::InitInstanceModelInfo);
    Core::Hook::Install(0x989120, &CBaseModelInfo::GetTimeModelType);
    Core::Hook::Install(0x989130, &CBaseModelInfo::GetTimeInfoPtr);
    Core::Hook::Install(0x989150, &CBaseModelInfo::GetWeaponModelType);

    Core::Hook::Install(0x9892D0, &Shutdown);
    Core::Hook::Install(0x9896D0, &AllocStoreEntry_F2C170);
    Core::Hook::Install(0x989760, &LoadDrawable);
    Core::Hook::Install(0x9897D0, &PlaceDrawable);
    Core::Hook::Install(0x989820, &DefragCompleteDrawable);
    Core::Hook::Install(0x989940, &LoadFragType);
    Core::Hook::Install(0x9899B0, &DefragCompleteFragType);
    Core::Hook::Install(0x989BD0, &ResetPedModels);

    Core::Hook::Install(0x989BE0, &AllocateStoreArray<0x60, 16, 0x988E30>);
    Core::Hook::Install(0x989C40, &AllocateStoreArray<0x70, 16, 0x9890C0>);
    Core::Hook::Install(0x989CA0, &AllocateStoreArray<0x70, 16, 0x989100>);
    Core::Hook::Install(0x989D00, &AllocateStoreArray<0x80, 16, 0x989140>);
    Core::Hook::Install(0x989D60, &AllocateStoreArray<0x3D0, 16, 0x988E90>);
    Core::Hook::Install(0x989DC0, &AllocateStoreArray<0x160, 16, 0x988E40>);
    Core::Hook::Install(0x989E20, &AllocateStoreArray<0x80, 16, 0x9890F0>);
    Core::Hook::Install(0x989E80, &AllocateStoreArray<0x3C, 4, 0x92C6F0>);
    Core::Hook::Install(0x989EE0, &AllocateStoreArray<0x30, 4, 0x988A20>);
    Core::Hook::Install(0x989F40, &AllocateStoreArray<0x38, 4, 0x988A40>);
    Core::Hook::Install(0x989FA0, &AllocateStoreArray<0x3C, 4, 0x988A60>);
    Core::Hook::Install(0x98A000, &AllocateStoreArray<0x38, 4, 0x988A80>);
    Core::Hook::Install(0x98A060, &AllocateStoreArray<0x20, 4, 0x988AA0>);
    Core::Hook::Install(0x98A0C0, &AllocateStoreArray<0x4C, 4, 0x988AD0>);
    Core::Hook::Install(0x98A120, &AllocateStoreArray<0xA8, 4, 0x988AF0>);
    Core::Hook::Install(0x98A180, &AllocateStoreArray<0x24, 4, 0x988B10>);
    Core::Hook::Install(0x98A1E0, &AllocateStoreArray<0x10, 4, 0x988B30>);
    Core::Hook::Install(0x98A240, &AllocateStoreArray<0x24, 4, 0x988B50>);
    Core::Hook::Install(0x98A2A0, &AllocateStoreArray<0x78, 4, 0x988B70>);
    Core::Hook::Install(0x98A300, &AllocateStoreArray<0x1C, 4, 0x988E10>);

    Core::Hook::Install(0x98A8E0, &PlaceLodDrawable);
    Core::Hook::Install(0x98A920, &ShutdownModelInfoData);
    Core::Hook::Install(0x98AA80, &GetModelInfoFromName);
    Core::Hook::Install(0x98AAE0, &HookedGetModelInfo);
    Core::Hook::Install(0x98AB40, &HookedGetModelIndex);
    Core::Hook::Install(0x98AB90, &HookedSortModelHashTable);
    Core::Hook::Install(0x98ABD0, &LoadFragTypeFromFile);
    Core::Hook::Install(0x98AC40, &HookedGetModelIndexFromName);
    Core::Hook::Install(0x98AC60, &AddBaseModel);
    Core::Hook::Install(0x98ACD0, &AddInstanceModel);
    Core::Hook::Install(0x98AD40, &AddTimeModel);
    Core::Hook::Install(0x98ADB0, &AddWeaponModel);
    Core::Hook::Install(0x98AE20, &AddVehicleModel);
    Core::Hook::Install(0x98AE90, &AddPedModel);
    Core::Hook::Install(0x98AF00, &AddMloModel);
    Core::Hook::Install(0x98AF70, &FindOrAddModelIndex);

    Core::Hook::Install(0x98E360, &CBaseModelInfo::Shutdown);
    Core::Hook::Install(0x98E3A0, &CBaseModelInfo::InitShaderEffect);
    Core::Hook::Install(0x98E430, &CBaseModelInfo::ShutdownShaderEffect);
    Core::Hook::Install(0x98E460, &CBaseModelInfo::AddRef);
    Core::Hook::Install(0x98E470, &CBaseModelInfo::RemoveRef);
    Core::Hook::Install(0x98E4F0, &CBaseModelInfo::GetNumSubEntries4C);
    Core::Hook::Install(0x98E500, &CTimeInfo::FindOtherTimeModel);
    Core::Hook::Install(0x98E610, &CBaseModelInfo::Init);
    Core::Hook::Install(0x98E6B0, &CBaseModelInfo::DeleteDrawable);
    Core::Hook::Install(0x98E700, &CBaseModelInfo::UpdateBoundMaterialFlags);
    Core::Hook::Install(0x98E850, &CBaseModelInfo::ExtendBounds);
    Core::Hook::Install(0x98EA00, &CBaseModelInfo::Defrag);
    Core::Hook::Install(0x98EA30, &CBaseModelInfo::GetNumEmbedded2dEffects);
    Core::Hook::Install(0x98EA60, &CBaseModelInfo::GetTotalNum2dEffects);
    Core::Hook::Install(0x98EAA0, &CBaseModelInfo::Get2dEffect);
    Core::Hook::Install(0x98EB30, &CBaseModelInfo::Add2dEffect);
    Core::Hook::Install(0x98EBC0, &CBaseModelInfo::GetSubEntry4E);
    Core::Hook::Install(0x98EBE0, &CBaseModelInfo::AddSubEntry4E);
    Core::Hook::Install(0x98EC10, &RemoveColPoolRef);
    Core::Hook::Install(0x98EC40, &FindBlendShapeSlotByHash);
    Core::Hook::Install(0x98EC90, &CBaseModelInfo::SetDrawable);
    Core::Hook::Install(0x98ED50, &CBaseModelInfo::AddColRef);
    Core::Hook::Install(0x98ED60, &CBaseModelInfo::RemoveColRef);
    Core::Hook::Install(0x98ED70, &CBaseModelInfo::Count2dEffectsOfType);
    Core::Hook::Install(0x98EDD0, &AddBlendShapeSlot);
    Core::Hook::Install(0x98EE10, &FindBlendShapeSlot);
    Core::Hook::Install(0x98EE30, &CBaseModelInfo::SetTexDictionary);
    Core::Hook::Install(0x98EE80, &CBaseModelInfo::SetDrawableDictionary);
    Core::Hook::Install(0x98EED0, &CBaseModelInfo::SetPhysics);
    Core::Hook::Install(0x98F170, &CBaseModelInfo::SetFragType);
    Core::Hook::Install(0x98F3D0, &FindOrAddBlendShapeSlot);
    Core::Hook::Install(0x98F3F0, &CBaseModelInfo::SetAnimGroup);
    Core::Hook::Install(0x98F430, &CBaseModelInfo::SetBlendShapeDict);
    Core::Hook::Install(0xBE6A60, &CVehicleModelInfo::GetNumberOfSeats);

    Core::Log::Info("CModelInfo hooks installed (128 functions)");
}

// 0x5B1C30 (atStringHash)
uint32 CModelInfo::HashString(const char* str, uint32 seed)
{
    const char* p = str;
    if (*str == '"')
        p = str + 1;

    uint32 hash = seed;
    for (char ch = *p; ch != '\0'; ch = *p)
    {
        if (*str == '"' && ch == '"')
            break;
        ++p;

        if (static_cast<uint8>(ch - 'A') <= 25u)
            ch += 32;
        else if (ch == '\\')
            ch = '/';

        const uint32 acc = 1025u * (hash + static_cast<uint32>(ch));
        hash = (acc >> 6) ^ acc;
    }

    return 32769u * ((9u * hash) ^ ((9u * hash) >> 11));
}

// 0x988C00
int32 __cdecl CModelInfo::CompareHashEntries(const void* a, const void* b)
{
    const uint32 ha = *static_cast<const uint32*>(a);
    const uint32 hb = *static_cast<const uint32*>(b);
    if (ha < hb)
        return -1;
    return (hb < ha) ? 1 : 0;
}

// 0x98AB90
int16 __cdecl CModelInfo::SortModelHashTable()
{
    int16 result = 0;
    if (!ms_bHashTableSorted)
    {
        result = static_cast<int16>(ms_nHashTableCount);
        if (ms_nHashTableCount)
            std::qsort(ms_pHashTable, ms_nHashTableCount, sizeof(ModelHashEntry), &CompareHashEntries);
        ms_bHashTableSorted = 1;
    }
    return result;
}

// 0x98AAE0
CBaseModelInfo* __cdecl CModelInfo::GetModelInfo(uint32 hash, int32* outIndex)
{
    if (!ms_nHashTableCount)
        return nullptr;

    ModelHashEntry key{ hash, 0 };
    const auto* found = static_cast<const ModelHashEntry*>(
        std::bsearch(&key, ms_pHashTable, ms_nHashTableCount, sizeof(ModelHashEntry), &CompareHashEntries));
    if (!found)
        return nullptr;

    if (outIndex)
        *outIndex = found->index;

    return ms_modelInfoPtrs[found->index];
}

// 0x98AB40
int32 __cdecl CModelInfo::GetModelIndex(uint32 hash)
{
    if (!ms_nHashTableCount)
        return -1;

    ModelHashEntry key{ hash, 0 };
    const auto* found = static_cast<const ModelHashEntry*>(
        std::bsearch(&key, ms_pHashTable, ms_nHashTableCount, sizeof(ModelHashEntry), &CompareHashEntries));
    if (!found)
        return -1;

    return found->index;
}

// 0x98AC40
int32 __cdecl CModelInfo::GetModelIndexFromName(const char* name)
{
    return GetModelIndex(HashString(name, 0));
}

// 0x9884C0
int32 __cdecl CModelInfo::GetModelRefCount(int32 modelIndex)
{
    return ms_modelInfoPtrs[modelIndex]->m_nRefCount;
}

// 0x988500
void* __cdecl CModelInfo::GetModelDrawData(int32 modelIndex)
{
    CBaseModelInfo* info = ms_modelInfoPtrs[modelIndex];
    if (info->m_pFragType)
        return *reinterpret_cast<void**>(static_cast<uint8*>(info->m_pFragType) + 180);

    void** drawable = static_cast<void**>(info->m_pDrawableStruct);
    return drawable ? *drawable : nullptr;
}

// 0x9885B0
void* __cdecl CModelInfo::GetModelFragType(int32 modelIndex)
{
    return ms_modelInfoPtrs[modelIndex]->m_pFragType;
}

// 0x98EE30
int32 __thiscall CBaseModelInfo::SetTexDictionary(const char* txdName)
{
    const int32 cmp = _stricmp(txdName, "NULL");
    if (!cmp)
    {
        m_nTexDictionary = -1;
        return 0;
    }

    int32 txdSlot = CTxdStore::FindTxdSlot(txdName);
    m_nTexDictionary = static_cast<int16>(txdSlot);
    if (static_cast<uint16>(txdSlot) == 0xFFFFu)
    {
        txdSlot = CTxdStore::AddTxdSlot(txdName);
        m_nTexDictionary = static_cast<int16>(txdSlot);
    }
    return txdSlot;
}

// 0x98F3F0
int32 __thiscall CBaseModelInfo::SetAnimGroup(const char* animGroup)
{
    const int32 cmp = _stricmp(animGroup, "null");
    if (!cmp)
    {
        m_nAnimIndex = -1;
        return 0;
    }

    const int32 animIdx = Core::Hook::Call<int32>(0x909520, animGroup);
    m_nAnimIndex = static_cast<int16>(animIdx);
    return animIdx;
}

// 0xBE6A60
int32 __cdecl CVehicleModelInfo::GetNumberOfSeats(int32 modelIndex)
{
    auto* vehModel = static_cast<CVehicleModelInfo*>(CModelInfo::ms_modelInfoPtrs[modelIndex]);
    const uint32* bones = vehModel->m_pVehicleStruct->m_nBones;

    int32 seats = (bones[3] != 0xFFFFFFFFu) ? 1 : 0;
    if (bones[4] != 0xFFFFFFFFu)
        ++seats;
    if (bones[2] != 0xFFFFFFFFu)
        ++seats;
    return seats;
}

// --- CModelInfo (Part 3 additions) ---

// 0x988410
void* __fastcall CModelInfo::InitSeatSubStruct(uint32* self)
{
    self[0] = 0; self[1] = 0; self[2] = 0;
    reinterpret_cast<uint8*>(self)[0x10] = 0;
    self[5] = 0; self[6] = 0; self[7] = 0;
    return self;
}

// 0x988440
void __cdecl CModelInfo::RemoveDrawable(int32 modelIndex)
{
    CBaseModelInfo* mi = ms_modelInfoPtrs[modelIndex];
    Core::Hook::CallMethod<void>(0x8F34E0, reinterpret_cast<void*>(Core::Rebase(0x1354040)), modelIndex);
    CallVTable<void>(mi, 8); // +0x20
}

// 0x988470
void __cdecl CModelInfo::RemoveFragType(int32 modelIndex)
{
    CBaseModelInfo* mi = ms_modelInfoPtrs[modelIndex];
    Core::Hook::CallMethod<void>(0x8F34E0, reinterpret_cast<void*>(Core::Rebase(0x1354040)), modelIndex);
    CallVTable<void>(mi, 11); // +0x2C
}

// 0x9884A0
void __cdecl CModelInfo::AddModelRef(int32 modelIndex)
{
    ms_modelInfoPtrs[modelIndex]->AddRef();
}

// 0x9884B0
void __cdecl CModelInfo::RemoveModelRef(int32 modelIndex)
{
    ms_modelInfoPtrs[modelIndex]->RemoveRef();
}

// 0x9884D0
void __cdecl CModelInfo::Init()
{
    std::memset(ms_modelInfoPtrs, 0, 31000 * sizeof(CBaseModelInfo*));
    ms_nModelInfoCount = 0;
    Core::Hook::Call<void>(0xB59730);
}

// 0x9885C0
bool __cdecl CModelInfo::PlaceFragType(int32 modelIndex, void* fragType)
{
    if (!fragType)
        return false;
    CBaseModelInfo* mi = ms_modelInfoPtrs[modelIndex];
    CallVTable<void>(mi, 9, fragType); // +0x24
    Core::Hook::CallMethod<void>(0x8F3850, reinterpret_cast<void*>(Core::Rebase(0x1354040)), modelIndex);
    return true;
}

void* __cdecl CModelInfo::GetPedModelStore()           { return reinterpret_cast<void*>(Core::Rebase(0xF2C158)); }
void* __cdecl CModelInfo::GetVehicleModelStore()       { return reinterpret_cast<void*>(Core::Rebase(0xF2C14C)); }
CModelInfoStore* __cdecl CModelInfo::Get2dEffectPtrStore() { return reinterpret_cast<CModelInfoStore*>(Core::Rebase(0xF2C194)); }
CModelInfoStore* __cdecl CModelInfo::GetStore_F2C1A0() { return reinterpret_cast<CModelInfoStore*>(Core::Rebase(0xF2C1A0)); }
CModelInfoStore* __cdecl CModelInfo::GetStore_F2C17C() { return reinterpret_cast<CModelInfoStore*>(Core::Rebase(0xF2C17C)); }
CModelInfoStore* __cdecl CModelInfo::GetStore_F2C170() { return reinterpret_cast<CModelInfoStore*>(Core::Rebase(0xF2C170)); }
CModelInfoStore* __cdecl CModelInfo::GetStore_F2C188() { return reinterpret_cast<CModelInfoStore*>(Core::Rebase(0xF2C188)); }
void* __cdecl CModelInfo::GetStore_F2C1AC()            { return reinterpret_cast<void*>(Core::Rebase(0xF2C1AC)); }
void* __cdecl CModelInfo::GetStore_F2C1B8()            { return reinterpret_cast<void*>(Core::Rebase(0xF2C1B8)); }
void* __cdecl CModelInfo::GetStore_1615810()           { return reinterpret_cast<void*>(Core::Rebase(0x1615810)); }
void* __cdecl CModelInfo::GetStore_F2C1C4()            { return reinterpret_cast<void*>(Core::Rebase(0xF2C1C4)); }
void* __cdecl CModelInfo::GetStore_F2C1D0()            { return reinterpret_cast<void*>(Core::Rebase(0xF2C1D0)); }
void* __cdecl CModelInfo::GetStore_F2C1DC()            { return reinterpret_cast<void*>(Core::Rebase(0xF2C1DC)); }
void* __cdecl CModelInfo::GetStore_F2C1E8()            { return reinterpret_cast<void*>(Core::Rebase(0xF2C1E8)); }
void* __cdecl CModelInfo::GetStore_F2C1F4()            { return reinterpret_cast<void*>(Core::Rebase(0xF2C1F4)); }
void* __cdecl CModelInfo::GetStore_F2C200()            { return reinterpret_cast<void*>(Core::Rebase(0xF2C200)); }
void* __cdecl CModelInfo::GetStore_F2C20C()            { return reinterpret_cast<void*>(Core::Rebase(0xF2C20C)); }
void* __cdecl CModelInfo::GetStore_F2C218()            { return reinterpret_cast<void*>(Core::Rebase(0xF2C218)); }
void* __cdecl CModelInfo::GetStore_F2C224()            { return reinterpret_cast<void*>(Core::Rebase(0xF2C224)); }
void* __cdecl CModelInfo::GetStore_F2C230()            { return reinterpret_cast<void*>(Core::Rebase(0xF2C230)); }

// 0x9892D0
void __cdecl CModelInfo::Shutdown()
{
    FreeStoreArray<16>(0xF2C124);
    FreeStoreArray<16>(0xF2C130);
    FreeStoreArray<16>(0xF2C13C);
    FreeStoreArray<16>(0xF2C148);
    FreeStoreArray<16>(0xF2C154);
    Core::Hook::Call<void>(0xBE6F00);
    FreeStoreArray<16>(0xF2C160);

    auto freeRaw = [](uintptr_t addr) {
        auto*& p = Core::StaticRef<void*>(addr);
        Core::Hook::Call<void>(0x5B1C10, p);
        p = nullptr;
    };
    freeRaw(0xF2C184);
    freeRaw(0xF2C19C);
    freeRaw(0xF2C1A8);
    FreeStoreArray<16>(0xF2C16C);
    freeRaw(0xF2C178);
    freeRaw(0xF2C190);

    FreeStoreArray<4>(0x1615824);
    FreeStoreArray<4>(0xF2C1B4);
    FreeStoreArray<4>(0xF2C1C0);
    FreeStoreArray<4>(0x1615818);
    FreeStoreArray<4>(0xF2C1CC);
    FreeStoreArray<4>(0xF2C1D8);
    FreeStoreArray<4>(0xF2C1E4);
    FreeStoreArray<4>(0xF2C1F0);
    FreeStoreArray<4>(0xF2C1FC);
    FreeStoreArray<4>(0xF2C208);
    FreeStoreArray<4>(0xF2C214);
    FreeStoreArray<4>(0xF2C220);
    FreeStoreArray<4>(0xF2C22C);
    FreeStoreArray<4>(0xF2C238);
}

// 0x9896D0
void* __cdecl CModelInfo::AllocStoreEntry_F2C170()
{
    auto* store = GetStore_F2C170();
    return static_cast<uint8*>(store->m_pData) + static_cast<size_t>(store->m_nCount++) * 32;
}

// 0x989760
bool __cdecl CModelInfo::LoadDrawable(int32 modelIndex, void* rscMap, int32 arg3)
{
    CBaseModelInfo* mi = ms_modelInfoPtrs[modelIndex];
    CTxdStore::PushCurrentTxd();
    CTxdStore::SetCurrentTxd(mi->m_nTexDictionary);
    auto& flag = Core::StaticRef<uint8>(0x188ABA6);
    flag = 0;
    void* outPtr = nullptr;
    Core::Hook::Call<void>(0x988CE0, &outPtr, arg3, rscMap, "<unknown>", 0);
    if (flag)
        Core::Hook::Call<void>(0x832BD0, modelIndex, ms_nStreamingModuleId);
    CTxdStore::PopCurrentTxd();
    return true;
}

// 0x9897D0
bool __cdecl CModelInfo::PlaceDrawable(int32 modelIndex, void* drawable)
{
    if (!drawable)
        return false;
    CBaseModelInfo* mi = ms_modelInfoPtrs[modelIndex];
    if (*reinterpret_cast<uint32*>(static_cast<uint8*>(drawable) + 0x0C) != 0)
        Core::Hook::Call<void>(0x832BD0, modelIndex, ms_nStreamingModuleId);
    CallVTable<void>(mi, 6, drawable); // +0x18
    Core::Hook::CallMethod<void>(0x8F3850, reinterpret_cast<void*>(Core::Rebase(0x1354040)), modelIndex);
    return true;
}

// 0x989820
bool __cdecl CModelInfo::DefragCompleteDrawable(int32 modelIndex, void* /*oldPtr*/, void* defragMap)
{
    CBaseModelInfo* mi = ms_modelInfoPtrs[modelIndex];
    CallVTable<void>(mi, 10, defragMap); // +0x28

    const uint32 flags = mi->m_nIDEFlags;
    if (flags & 4u)
    {
        auto* map = static_cast<uint8*>(defragMap);
        auto* starts = reinterpret_cast<uint32*>(map);
        auto* ends = reinterpret_cast<uint32*>(map + 0x200);
        auto* deltas = reinterpret_cast<uint32*>(map + 0x400);
        auto* node = reinterpret_cast<uint32*>(Core::Rebase(0x1660CB8));
        do
        {
            const int32 count = *reinterpret_cast<int32*>(map + 0x600);
            const uint32 ptrVal = node[0];
            for (int32 i = 0; i < count; ++i)
            {
                if (ptrVal >= starts[i] && ptrVal < ends[i])
                {
                    node[0] = ptrVal + deltas[i];
                    break;
                }
            }
            node = reinterpret_cast<uint32*>(node[4]);
        } while (node);
        return true;
    }

    if (flags & 0x100000u)
    {
        alignas(16) uint8 iter[48];
        Core::Hook::CallMethod<void>(0x9E9090, iter, 32, 0, 0, 999.0f);
        while (auto* ent = Core::Hook::CallMethod<uint8*>(0x9E9340, iter))
        {
            if (*reinterpret_cast<int16*>(ent + 0x2E) == modelIndex)
                CallVTable<void>(ent, 18, defragMap); // +0x48
        }
        return true;
    }

    auto* node = reinterpret_cast<uint32*>(Core::Rebase(0x1660CB8));
    if (flags & 0x200000u)
    {
        do
        {
            Core::Hook::CallMethod<void>(0xA4BEA0, node, defragMap);
            node = reinterpret_cast<uint32*>(node[4]);
        } while (node);
    }
    else
    {
        do
        {
            Core::Hook::CallMethod<void>(0xCBA1F0, defragMap, node);
            node = reinterpret_cast<uint32*>(node[4]);
        } while (node);
    }
    return true;
}

// 0x989940
bool __cdecl CModelInfo::LoadFragType(int32 modelIndex, void* rscMap, int32 arg3)
{
    CBaseModelInfo* mi = ms_modelInfoPtrs[modelIndex];
    CTxdStore::PushCurrentTxd();
    CTxdStore::SetCurrentTxd(mi->m_nTexDictionary);
    auto& flag = Core::StaticRef<uint8>(0x188ABA6);
    flag = 0;
    void* outPtr = nullptr;
    Core::Hook::Call<void>(0x988D70, &outPtr, arg3, rscMap, "<unknown>", 0);
    if (flag)
        Core::Hook::Call<void>(0x832BD0, modelIndex, ms_nStreamingModuleId);
    CTxdStore::PopCurrentTxd();
    return outPtr != nullptr;
}

// 0x9899B0
bool __cdecl CModelInfo::DefragCompleteFragType(int32 modelIndex, void* rscInfo, void* defragMap)
{
    CBaseModelInfo* mi = ms_modelInfoPtrs[modelIndex];
    void* objPtr = *reinterpret_cast<void**>(static_cast<uint8*>(rscInfo) + 8);
    CallVTable<void>(mi, 10, defragMap); // +0x28

    const uint8 type = CallVTable<uint8>(mi, 3); // +0x0C
    if (type == 5)
    {
        DefragEntityPool(0x1619240, modelIndex, defragMap);
        DefragEntityPool(0x1350CE0, modelIndex, defragMap);
    }
    else if (type == 6)
    {
        DefragEntityPool(0x18A82AC, modelIndex, defragMap);
        DefragEntityPool(0x18A82BC, modelIndex, defragMap);
        auto** cur = reinterpret_cast<uint8**>(Core::Rebase(0x11E3D30));
        auto** end = reinterpret_cast<uint8**>(Core::Rebase(0x11E45C8));
        for (; cur != end; ++cur)
        {
            uint8* ent = *cur;
            if (ent && ent[0x2AC] && *reinterpret_cast<int16*>(ent + 0x2E) == modelIndex)
                CallVTable<void>(ent, 18, defragMap);
        }
    }
    else if (mi->m_nIDEFlags & 4u)
    {
        DefragEntityPool(0x1350CE0, modelIndex, defragMap);
        DefragEntityPool(0x168FF90, modelIndex, defragMap);
    }
    return objPtr != nullptr;
}

// 0x989BD0
void __cdecl CModelInfo::ResetPedModels()
{
    Core::Hook::CallMethod<void>(0x975220, reinterpret_cast<void*>(Core::Rebase(0xF2C158)), reinterpret_cast<void*>(Core::Rebase(0x9750E0)));
}

// 0x98A8E0
bool __cdecl CModelInfo::PlaceLodDrawable(int32 modelIndex)
{
    CBaseModelInfo* mi = ms_modelInfoPtrs[modelIndex];
    void* dwd = Core::Hook::Call<void*>(0x422070, mi->m_nDwdSlot);
    void* drawable = Core::Hook::CallMethod<void*>(0x908F80, dwd, mi->m_nHash);
    if (!drawable)
        return false;
    CallVTable<void>(mi, 6, drawable); // +0x18
    return true;
}

// 0x98A920
void __cdecl CModelInfo::ShutdownModelInfoData()
{
    Core::Hook::Call<void>(0xB597C0);
    for (int32 i = 0; i < 31000; ++i)
    {
        if (CStreaming::IsObjectInStreaming(i, ms_nStreamingModuleId))
            CStreaming::RemoveModel(i, ms_nStreamingModuleId);
    }
    auto shutdownFn = reinterpret_cast<void(__thiscall*)(void*)>(Core::Rebase(0x988E00));
    ForEachStore<0x60>(reinterpret_cast<CModelInfoStore*>(Core::Rebase(0xF2C11C)), nullptr, shutdownFn);
    ForEachStore<0x70>(reinterpret_cast<CModelInfoStore*>(Core::Rebase(0xF2C128)), nullptr, shutdownFn);
    ForEachStore<0x70>(reinterpret_cast<CModelInfoStore*>(Core::Rebase(0xF2C134)), nullptr, shutdownFn);
    ForEachStore<0x80>(reinterpret_cast<CModelInfoStore*>(Core::Rebase(0xF2C140)), nullptr, shutdownFn);
    ForEachStore<0x3D0>(reinterpret_cast<CModelInfoStore*>(Core::Rebase(0xF2C14C)), nullptr, shutdownFn);
    Core::Hook::CallMethod<void>(0x975220, reinterpret_cast<void*>(Core::Rebase(0xF2C158)), reinterpret_cast<void*>(shutdownFn));
    ForEachStore<0x80>(reinterpret_cast<CModelInfoStore*>(Core::Rebase(0xF2C164)), nullptr, shutdownFn);

    constexpr uintptr_t kZeroCounters[] = {
        0xF2C120, 0xF2C12C, 0xF2C138, 0xF2C144, 0xF2C150, 0xF2C15C,
        0xF2C180, 0xF2C198, 0xF2C1A4, 0xF2C168, 0xF2C174, 0xF2C18C,
        0x1615820, 0xF2C1B0, 0xF2C1BC, 0x1615814, 0xF2C1C8, 0xF2C1D4,
        0xF2C1E0, 0xF2C1EC, 0xF2C1F8, 0xF2C204, 0xF2C210, 0xF2C21C,
        0xF2C228, 0xF2C234
    };
    for (uintptr_t addr : kZeroCounters)
        Core::StaticRef<uint32>(addr) = 0;
    ms_nHashTableCount = 0;
    ms_bHashTableSorted = 1;
}

// 0x98AA80
CBaseModelInfo* __cdecl CModelInfo::GetModelInfoFromName(const char* name, int32* outIndex)
{
    uint32 hash = Core::Hook::Call<uint32>(0x7BDBF0, name);
    return GetModelInfo(hash, outIndex);
}

// 0x98ABD0
bool __cdecl CModelInfo::LoadFragTypeFromFile(int32 modelIndex, const char* path)
{
    CBaseModelInfo* mi = ms_modelInfoPtrs[modelIndex];
    CTxdStore::PushCurrentTxd();
    CTxdStore::SetCurrentTxd(mi->m_nTexDictionary);
    void* fragType = nullptr;
    Core::Hook::Call<void>(0x98A810, &fragType, path, "#ft", 112, 0);
    if (fragType)
    {
        CallVTable<void>(mi, 9, fragType); // +0x24
        Core::Hook::CallMethod<void>(0x8F3850, reinterpret_cast<void*>(Core::Rebase(0x1354040)), modelIndex);
        CTxdStore::PopCurrentTxd();
        return true;
    }
    CTxdStore::PopCurrentTxd();
    return false;
}

CBaseModelInfo* __cdecl CModelInfo::AddBaseModel(const char* name)     { return AddModelToStore<0xF2C11C, 0x60>(name); }
CBaseModelInfo* __cdecl CModelInfo::AddInstanceModel(const char* name) { return AddModelToStore<0xF2C128, 0x70>(name); }
CBaseModelInfo* __cdecl CModelInfo::AddTimeModel(const char* name)     { return AddModelToStore<0xF2C134, 0x70>(name); }
CBaseModelInfo* __cdecl CModelInfo::AddWeaponModel(const char* name)   { return AddModelToStore<0xF2C140, 0x80>(name); }
CBaseModelInfo* __cdecl CModelInfo::AddVehicleModel(const char* name)  { return AddModelToStore<0xF2C14C, 0x3D0>(name); }
CBaseModelInfo* __cdecl CModelInfo::AddPedModel(const char* name)      { return AddModelToStore<0xF2C158, 0x160>(name); }
CBaseModelInfo* __cdecl CModelInfo::AddMloModel(const char* name)      { return AddModelToStore<0xF2C164, 0x80>(name); }

// 0x98AF70
int32 __cdecl CModelInfo::FindOrAddModelIndex(const char* name)
{
    int32 idx = -1;
    if (GetModelInfoFromName(name, &idx))
        return idx;
    CBaseModelInfo* mi = AddBaseModel(name);
    SortModelHashTable();
    mi->m_nIDEFlags |= 0x00800000u;
    return ms_nModelInfoCount - 1;
}

// 0x98EC10
void __cdecl CModelInfo::RemoveColPoolRef(int32 slot)
{
    auto* pool = Core::StaticRef<uint32*>(0x15E3698);
    auto* flags = reinterpret_cast<int8*>(pool[1]);
    uint8* elem = (flags[slot] >= 0) ? (reinterpret_cast<uint8*>(pool[0]) + slot * pool[3]) : nullptr;
    --(*reinterpret_cast<int32*>(elem + 4));
}

// 0x98EC40
int32 __cdecl CModelInfo::FindBlendShapeSlotByHash(uint32 hash)
{
    auto* pool = Core::StaticRef<uint32*>(0x1711150);
    const int32 size = static_cast<int32>(pool[2]);
    auto* flags = reinterpret_cast<int8*>(pool[1]);
    auto* data = reinterpret_cast<uint8*>(pool[0]);
    const uint32 stride = pool[3];
    for (int32 i = 0; i < size; ++i)
    {
        if (flags[i] >= 0)
        {
            uint8* elem = data + static_cast<size_t>(i) * stride;
            if (elem && *reinterpret_cast<uint32*>(elem + 8) == hash)
                return i;
        }
    }
    return -1;
}

// 0x98EDD0
int32 __cdecl CModelInfo::AddBlendShapeSlot(const char* name)
{
    void* pool = Core::StaticRef<void*>(0x1711150);
    auto* slot = Core::Hook::CallMethod<uint32*>(0x96D520, pool);
    slot[0] = 0;
    slot[1] = 0;
    slot[2] = Core::Hook::Call<uint32>(0x7BDBF0, name);
    return Core::Hook::CallMethod<int32>(0xB25790, pool, slot);
}

// 0x98EE10
int32 __cdecl CModelInfo::FindBlendShapeSlot(const char* name)
{
    return FindBlendShapeSlotByHash(Core::Hook::Call<uint32>(0x7BDBF0, name));
}

// 0x98F3D0
int32 __cdecl CModelInfo::FindOrAddBlendShapeSlot(const char* name)
{
    int32 slot = FindBlendShapeSlot(name);
    return (slot == -1) ? AddBlendShapeSlot(name) : slot;
}

// --- CBaseModelInfo & CTimeInfo ---

void __thiscall CBaseModelInfo::CallVirtualShutdown() { CallVTable<void>(this, 2); }
uint8 __fastcall CBaseModelInfo::GetPedModelType(void*) { return 6; }
int32 __fastcall CBaseModelInfo::GetPedField70(const uint32* self) { return static_cast<int32>(self[28]); }
int32 __fastcall CBaseModelInfo::GetPedField78(const uint32* self) { return static_cast<int32>(self[30]); }
int32 __fastcall CBaseModelInfo::GetPedByte134(const uint8* self, void*, int32 idx) { return self[idx + 0x134]; }
uint8 __fastcall CBaseModelInfo::GetVehicleModelType(void*) { return 5; }
uint8 __fastcall CBaseModelInfo::GetTimeModelType(void*) { return 3; }
void* __fastcall CBaseModelInfo::GetTimeInfoPtr(uint8* self) { return self + 0x60; }
uint8 __fastcall CBaseModelInfo::GetWeaponModelType(void*) { return 4; }

// 0x9890D0
void __thiscall CBaseModelInfo::InitInstanceModelInfo()
{
    Init();
    m_nIDEFlags |= 0x100u;
    *reinterpret_cast<int32*>(reinterpret_cast<uint8*>(this) + 0x60) = -1;
}

// 0x98E360
void __thiscall CBaseModelInfo::Shutdown()
{
    if (m_pArchetype)
    {
        Core::Hook::CallMethod<void>(0x6BF770, m_pArchetype, 1);
        m_pArchetype = nullptr;
    }
    CallVTable<void>(this, 11); // DeleteFragType
    CallVTable<void>(this, 8);  // DeleteDrawable
    m_n2dEffectIndex = -1;
    m_nNum2dEffects = 0;
    m_nTexDictionary = -1;
    m_nColIndex = -1;
}

// 0x98E3A0
bool __thiscall CBaseModelInfo::InitShaderEffect()
{
    auto** drwStruct = static_cast<void**>(m_pDrawableStruct);
    drwStruct[1] = nullptr;
    void* drawable = drwStruct[0];
    if (!drawable)
    {
        drawable = *reinterpret_cast<void**>(static_cast<uint8*>(m_pFragType) + 0xB4);
        if (!drawable)
            return false;
    }
    uint32 hashArg = 0;
    int32 animArg = -1;
    if (m_nIDEFlags & 0x200000u)
    {
        hashArg = m_nHash;
        animArg = m_nAnimIndex;
    }
    uint8 flagOut = 0;
    drwStruct[1] = Core::Hook::Call<void*>(0xCAACA0, drawable, &flagOut, hashArg, animArg, 0);
    if (flagOut)
    {
        int32 idx = CModelInfo::GetModelIndex(m_nHash);
        Core::Hook::Call<void>(0x832BD0, idx, CModelInfo::ms_nStreamingModuleId);
    }
    return true;
}

// 0x98E430
void __thiscall CBaseModelInfo::ShutdownShaderEffect()
{
    auto** drwStruct = static_cast<void**>(m_pDrawableStruct);
    void* fx = drwStruct[1];
    if (fx)
    {
        CallVTable<void>(fx, 2);
        CallVTable<void>(fx, 0, 1);
        drwStruct[1] = nullptr;
    }
}

void __thiscall CBaseModelInfo::AddRef()    { ++m_nRefCount; }
void __thiscall CBaseModelInfo::RemoveRef() { --m_nRefCount; }
int32 __thiscall CBaseModelInfo::GetNumSubEntries4C() const { return m_nNumSubEntries; }

// 0x98E500
void* __thiscall CTimeInfo::FindOtherTimeModel(const char* modelName)
{
    char buf[24];
    std::strcpy(buf, modelName);
    if (char* p = Core::Hook::Call<char*>(0xD0E9E0, buf, "_nt"))
    {
        Core::Hook::Call<void>(0xD0ECA0, p, "_dy", 4);
    }
    else if (char* q = Core::Hook::Call<char*>(0xD0E9E0, buf, "_dy"))
    {
        Core::Hook::Call<void>(0xD0ECA0, q, "_nt", 4);
    }
    else
    {
        return nullptr;
    }

    const uint32 hash = Core::Hook::Call<uint32>(0x7BDBF0, buf);
    for (int32 i = 0; i < 31000; ++i)
    {
        CBaseModelInfo* mi = CModelInfo::ms_modelInfoPtrs[i];
        if (!mi)
            continue;
        void* timeInfo = CallVTable<void*>(mi, 5); // +0x14
        if (timeInfo && mi->m_nHash == hash)
        {
            m_nOtherTimeModel = i;
            return timeInfo;
        }
    }
    return nullptr;
}

// 0x98E610
void __thiscall CBaseModelInfo::Init()
{
    m_nRefCount = 0;
    m_nUnk50 = -2;
    m_nNum2dEffects = 0;
    m_nFlags2 = 0;
    m_nIDEFlags = 0;
    m_pDrawableStruct = nullptr;
    m_pArchetype = nullptr;
    m_pFragType = nullptr;
    m_nNumSubEntries = 0;
    m_nTexDictionary = -1;
    m_nColIndex = -1;
    m_nDwdSlot = -1;
    m_nAnimIndex = -1;
    m_nBlendShapeSlot = -1;
    m_n2dEffectIndex = -1;
    m_nFirstSubEntry = -1;
    auto* vBoundCenter = reinterpret_cast<float*>(m_pad10);
    vBoundCenter[0] = vBoundCenter[1] = vBoundCenter[2] = 0.0f;
    m_vBoundCentre = { 0.0f, 0.0f, 0.0f };
    m_fDrawDistance = 0.0f;
    m_vMaxBounds = { 0.0f, 0.0f, 0.0f };
    m_fBoundRadius = 0.0f;
}

// 0x98E6B0
void __thiscall CBaseModelInfo::DeleteDrawable()
{
    auto** drwStruct = static_cast<void**>(m_pDrawableStruct);
    if (drwStruct && drwStruct[0])
    {
        ShutdownShaderEffect();
        if (m_nDwdSlot == -1)
            CallVTable<void>(drwStruct[0], 3); // +0x0C
        m_nIDEFlags &= ~8u;
    }
    if (m_pDrawableStruct)
    {
        Core::Hook::CallMethod<void>(0xA4C0B0, reinterpret_cast<void*>(Core::Rebase(0x1660CB8)), m_pDrawableStruct);
        m_pDrawableStruct = nullptr;
    }
}

// 0x98E700
void __thiscall CBaseModelInfo::UpdateBoundMaterialFlags(void* phBound)
{
    auto applyToSingle = [](void* bound) {
        void* matMgr = Core::StaticRef<void*>(0x18A87B8);
        const int32 n = CallVTable<int32>(bound, 21); // +0x54
        for (int32 i = 0; i < n; ++i)
        {
            uint32 matId = CallVTable<uint32>(bound, 23, i); // +0x5C
            auto* matA = CallVTable<uint8*>(matMgr, 5, matId); // +0x14
            if (matA[0x38] & 1)
                matId |= 0x04000000u;
            auto* matB = CallVTable<uint8*>(matMgr, 5, matId);
            if (matB[0x38] & 2)
                matId |= 0x08000000u;
            CallVTable<void>(bound, 24, matId, i); // +0x60
        }
    };

    auto* b = static_cast<uint8*>(phBound);
    if (b[4] == 12)
    {
        const int32 count = Core::Hook::CallMethod<int32>(0x688E50, phBound);
        for (int32 i = 0; i < count; ++i)
        {
            void* child = (*reinterpret_cast<void***>(b + 0x80))[i];
            if (child)
                applyToSingle(child);
        }
    }
    else
    {
        applyToSingle(phBound);
    }
}

// 0x98E850
void* __thiscall CBaseModelInfo::ExtendBounds(const float* phBound)
{
    auto* vBoundCenter = reinterpret_cast<float*>(m_pad10);
    auto* vBoundMin = &m_vBoundCentre.x;
    auto* vBoundMax = &m_vMaxBounds.x;

    if (phBound[8]  <= vBoundMin[0]) vBoundMin[0] = phBound[8];
    if (phBound[9]  <= vBoundMin[1]) vBoundMin[1] = phBound[9];
    if (phBound[10] <= vBoundMin[2]) vBoundMin[2] = phBound[10];
    if (vBoundMax[0] <= phBound[4])  vBoundMax[0] = phBound[4];
    if (vBoundMax[1] <= phBound[5])  vBoundMax[1] = phBound[5];
    if (vBoundMax[2] <= phBound[6])  vBoundMax[2] = phBound[6];

    const float r0 = m_fBoundRadius;
    const float r1 = phBound[2];
    const float dx = phBound[12] - vBoundCenter[0];
    const float dy = phBound[13] - vBoundCenter[1];
    const float dz = phBound[14] - vBoundCenter[2];
    float dist = std::sqrt(dx * dx + dy * dy + dz * dz);

    const float lo = ((dist - r1) <= -r0) ? (dist - r1) : -r0;
    const float hi = (r0 > (r1 + dist)) ? r0 : (r1 + dist);
    const float mid = (hi + lo) * 0.5f;
    if (dist < 0.001f)
        dist = 0.001f;
    const float invDist = 1.0f / dist;
    vBoundCenter[0] += (dx * mid) * invDist;
    vBoundCenter[1] += (dy * mid) * invDist;
    vBoundCenter[2] += (dz * mid) * invDist;
    m_fBoundRadius = (hi - lo) * 0.5f;
    return const_cast<float*>(phBound);
}

// 0x98EA00
void __thiscall CBaseModelInfo::Defrag(void* defragMap)
{
    Core::Hook::CallMethod<void>(0xCBA1F0, defragMap, &m_pFragType);
    if (m_pDrawableStruct)
        Core::Hook::CallMethod<void>(0xA4BEA0, m_pDrawableStruct, defragMap);
}

// 0x98EA30
int32 __thiscall CBaseModelInfo::GetNumEmbedded2dEffects() const
{
    if (m_pFragType)
        return *reinterpret_cast<const uint16*>(static_cast<const uint8*>(m_pFragType) + 0x214);
    auto** drwStruct = static_cast<void**>(m_pDrawableStruct);
    const uint8* drw = drwStruct ? static_cast<const uint8*>(drwStruct[0]) : nullptr;
    return drw ? *reinterpret_cast<const uint16*>(drw + 0x84) : 0;
}

// 0x98EA60
int32 __thiscall CBaseModelInfo::GetTotalNum2dEffects() const
{
    return m_nNum2dEffects + GetNumEmbedded2dEffects();
}

// 0x98EAA0
void* __thiscall CBaseModelInfo::Get2dEffect(int32 index)
{
    if (m_pFragType && index >= m_nNum2dEffects)
    {
        const int32 rel = index - m_nNum2dEffects;
        auto* ft = static_cast<uint8*>(m_pFragType);
        if (rel < *reinterpret_cast<uint16*>(ft + 0x214))
            return *reinterpret_cast<uint8**>(ft + 0x210) + static_cast<size_t>(rel) * 0x6C;
        return nullptr;
    }
    auto** drwStruct = static_cast<void**>(m_pDrawableStruct);
    uint8* drw = drwStruct ? static_cast<uint8*>(drwStruct[0]) : nullptr;
    if (drw && index >= m_nNum2dEffects)
    {
        const int32 rel = index - m_nNum2dEffects;
        if (rel >= 0 && rel < *reinterpret_cast<uint16*>(drw + 0x84))
            return *reinterpret_cast<uint8**>(drw + 0x80) + static_cast<size_t>(rel) * 0x6C;
        return nullptr;
    }
    if (m_n2dEffectIndex >= 0)
    {
        auto** ptrs = static_cast<void**>(CModelInfo::Get2dEffectPtrStore()->m_pData);
        return ptrs[m_n2dEffectIndex + index];
    }
    return nullptr;
}

// 0x98EB30
uint8 __thiscall CBaseModelInfo::Add2dEffect(void** effectSlotPtr)
{
    void* eff = *effectSlotPtr;
    if (CallVTable<uint8>(eff, 1) == 17)
        m_nIDEFlags |= 0x2000u;
    if (CallVTable<uint8>(eff, 1) == 15)
    {
        uint32 val = CallVTable<uint32>(eff, 19); // +0x4C
        if (Core::Hook::CallMethod<bool>(0x8B52A0, reinterpret_cast<void*>(Core::Rebase(0x1230EC0)), val))
            m_nIDEFlags |= 0x200u;
    }
    if (CallVTable<uint8>(eff, 1) == 18)
        m_nFlags2 |= 0x40u;

    if (m_nNum2dEffects < 0xFF)
    {
        if (m_n2dEffectIndex >= 0)
        {
            ++m_nNum2dEffects;
        }
        else
        {
            auto* base = static_cast<uint8*>(CModelInfo::Get2dEffectPtrStore()->m_pData);
            m_nNum2dEffects = 1;
            m_n2dEffectIndex = static_cast<int16>((reinterpret_cast<uint8*>(effectSlotPtr) - base) >> 2);
        }
    }
    return m_nNum2dEffects;
}

// 0x98EBC0
void* __thiscall CBaseModelInfo::GetSubEntry4E(int32 index)
{
    auto* base = static_cast<uint8*>(CModelInfo::GetStore_F2C188()->m_pData);
    return base + static_cast<size_t>(m_nFirstSubEntry + index) * 8;
}

// 0x98EBE0
void __thiscall CBaseModelInfo::AddSubEntry4E(void* entryPtr)
{
    if (m_nFirstSubEntry < 0)
    {
        auto* base = static_cast<uint8*>(CModelInfo::GetStore_F2C188()->m_pData);
        m_nFirstSubEntry = static_cast<int16>((static_cast<uint8*>(entryPtr) - base) >> 3);
    }
    ++m_nNumSubEntries;
}

// 0x98EC90
uint8 __thiscall CBaseModelInfo::SetDrawable(void* drawable)
{
    m_nIDEFlags |= 8u;
    m_pDrawableStruct = Core::Hook::CallMethod<void*>(0xA4C020, reinterpret_cast<void*>(Core::Rebase(0x1660CB8)), 0, drawable);
    auto** drwStruct = static_cast<void**>(m_pDrawableStruct);
    auto* b = static_cast<uint8*>(drwStruct[0]) + 0x10;
    if (m_fBoundRadius == 0.0f)
    {
        auto* bf = reinterpret_cast<float*>(b);
        auto* vBoundCenter = reinterpret_cast<float*>(m_pad10);
        auto* vBoundMin = &m_vBoundCentre.x;
        auto* vBoundMax = &m_vMaxBounds.x;
        vBoundCenter[0] = bf[0];
        vBoundCenter[1] = bf[1];
        vBoundCenter[2] = bf[2];
        m_fBoundRadius = *reinterpret_cast<float*>(b + 0x60);
        vBoundMin[0] = bf[4]; vBoundMin[1] = bf[5]; vBoundMin[2] = bf[6];
        vBoundMax[0] = bf[8]; vBoundMax[1] = bf[9]; vBoundMax[2] = bf[10];
    }
    InitShaderEffect();
    auto* d = static_cast<uint8*>(drawable);
    Core::Hook::CallMethod<void>(0x641940, d + 0x10, *reinterpret_cast<uint32*>(d + 8));
    m_nFlags2 &= ~0x80u;
    auto* lod = *reinterpret_cast<uint8***>(b + 0x30);
    if (lod && ((*lod)[0x15] & 1))
        m_nFlags2 |= 0x80u;
    return m_nFlags2;
}

void __thiscall CBaseModelInfo::AddColRef()    { Core::Hook::Call<void>(0x925E90, m_nColIndex); }
void __thiscall CBaseModelInfo::RemoveColRef() { CModelInfo::RemoveColPoolRef(m_nColIndex); }

// 0x98ED70
int32 __thiscall CBaseModelInfo::Count2dEffectsOfType(int32 type)
{
    int32 count = 0;
    for (int32 i = 0; i < m_nNum2dEffects; ++i)
    {
        void* eff = Get2dEffect(i);
        if (CallVTable<uint8>(eff, 1) == type)
            ++count;
    }
    return count;
}

// 0x98EE80
int32 __thiscall CBaseModelInfo::SetDrawableDictionary(const char* dwdName)
{
    if (_stricmp(dwdName, "NULL") == 0)
    {
        m_nDwdSlot = -1;
        return 0;
    }
    int32 slot = Core::Hook::Call<int32>(0x907A00, dwdName);
    m_nDwdSlot = static_cast<int16>(slot);
    if (static_cast<uint16>(slot) == 0xFFFFu)
    {
        slot = Core::Hook::Call<int32>(0x907BC0, dwdName);
        m_nDwdSlot = static_cast<int16>(slot);
    }
    return slot;
}

// 0x98EED0
void __thiscall CBaseModelInfo::SetPhysics(void* phArchetype, int16 colIndex)
{
    m_pArchetype = phArchetype;
    if (!phArchetype)
        return;
    m_nColIndex = colIndex;

    auto* phys = static_cast<uint8*>(phArchetype);
    if (auto* bound = *reinterpret_cast<float**>(phys + 0x0C))
        ExtendBounds(bound);

    if (m_nIDEFlags & 4u)
    {
        float density = 1.0f;
        void* bound = *reinterpret_cast<void**>(phys + 0x0C);
        if (CallVTable<int32>(bound, 21) > 0) // +0x54
        {
            auto* mat = CallVTable<uint8*>(bound, 22, 0); // +0x58
            density = *reinterpret_cast<float*>(mat + 0x14);
        }
        if ((m_nIDEFlags & 0x8000u) == 0)
        {
            float mass = std::fabs(CallVTable<float>(bound, 19)) * density; // +0x4C
            if (m_nIDEFlags & 0x40000u)
            {
                auto* bf = static_cast<float*>(bound);
                const float height = bf[4] - bf[8];
                float scaled, minMass;
                if (height > 2.0f) { scaled = mass * 0.30000001f; minMass = 50.0f; }
                else               { scaled = mass * 0.1f;        minMass = 35.0f; }
                mass = (minMass <= scaled) ? scaled : minMass;
                alignas(16) float zeroVec[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
                Core::Hook::CallMethod<void>(0x684FC0, bound, zeroVec);
            }
            CallVTable<void>(m_pArchetype, 15, mass); // +0x3C SetMass
            alignas(16) float inertiaBuf[4];
            void* inertia = CallVTable<void*>(*reinterpret_cast<void**>(static_cast<uint8*>(m_pArchetype) + 0x0C), 20, inertiaBuf, mass); // +0x50
            CallVTable<void>(m_pArchetype, 16, inertia); // +0x40 SetAngularInertia

            auto* p = static_cast<uint8*>(m_pArchetype);
            *reinterpret_cast<float*>(p + 0x70) = 0.05f;
            *reinterpret_cast<float*>(p + 0x74) = 0.05f;
            *reinterpret_cast<float*>(p + 0x78) = 0.05f;
            p[0xB2] = 1;
            if (m_nIDEFlags & 0x40000u)
            {
                *reinterpret_cast<float*>(p + 0x90) = 0.01f;
                *reinterpret_cast<float*>(p + 0x94) = 0.01f;
                *reinterpret_cast<float*>(p + 0x98) = 0.01f;
                p[0xB4] = 1;
            }
        }
        *reinterpret_cast<uint32*>(static_cast<uint8*>(m_pArchetype) + 0x10) = 0x80;
        *reinterpret_cast<uint32*>(static_cast<uint8*>(m_pArchetype) + 0x14) = (m_nIDEFlags & 0x40000u) ? 0x7BE8 : 0x7BEE;
    }
    else
    {
        const uint8 t = CallVTable<uint8>(this, 3);
        if (t == 1 || t == 7 || t == 2)
        {
            *reinterpret_cast<uint32*>(static_cast<uint8*>(m_pArchetype) + 0x10) = 4;
            *reinterpret_cast<uint32*>(static_cast<uint8*>(m_pArchetype) + 0x14) = 0x7BE8;
        }
    }

    if (void* bound = *reinterpret_cast<void**>(static_cast<uint8*>(m_pArchetype) + 0x0C))
        UpdateBoundMaterialFlags(bound);

    if ((m_nIDEFlags & 4u) && !(m_nIDEFlags & 0x40u) && !(m_nIDEFlags & 0x40000u))
    {
        const uint32 hi = m_nIDEFlags & 0xFF000000u;
        if (hi != 0x03000000u && hi != 0x20000000u)
        {
            if (Count2dEffectsOfType(2) > 0)
                m_nIDEFlags |= 0x40u;
            if (!(m_nIDEFlags & 0x40u) && CallVTable<float>(m_pArchetype, 9) > 200.0f) // +0x24
            {
                if (auto* bf = *reinterpret_cast<float**>(static_cast<uint8*>(m_pArchetype) + 0x0C))
                {
                    if ((bf[4] - bf[8]) > 1.25f)
                        m_nIDEFlags |= 0x40u;
                }
            }
        }
    }
}

// 0x98F170
void __thiscall CBaseModelInfo::SetFragType(void* fragType)
{
    m_nIDEFlags |= 8u;
    m_nUnk5C = Core::Hook::Call<uint32>(0x5AFB10);
    m_pFragType = fragType;
    const int32 modelIndex = CModelInfo::GetModelIndex(m_nHash);
    auto* ft = static_cast<uint8*>(fragType);
    *reinterpret_cast<int32*>(ft + 0x104) = modelIndex;
    m_pDrawableStruct = Core::Hook::CallMethod<void*>(0xA4C020, reinterpret_cast<void*>(Core::Rebase(0x1660CB8)), 0, *reinterpret_cast<void**>(ft + 0xB4));
    InitShaderEffect();
    m_nIDEFlags &= ~0x8000u;

    if (auto* phys = *reinterpret_cast<uint8**>(ft + 0xE4))
    {
        if (auto* bound = *reinterpret_cast<float**>(phys + 0x0C))
            ExtendBounds(bound);
        if (m_nIDEFlags & 4u)
        {
            *reinterpret_cast<uint32*>(phys + 0x10) = 0x80;
            const int32 specialIdx = Core::StaticRef<int32>(0x12309F4);
            *reinterpret_cast<uint32*>(phys + 0x14) = (modelIndex > -1 && modelIndex == specialIdx) ? 0x7BE8 : 0x7BEE;
            *reinterpret_cast<float*>(phys + 0x70) = 0.05f;
            *reinterpret_cast<float*>(phys + 0x74) = 0.05f;
            *reinterpret_cast<float*>(phys + 0x78) = 0.05f;
            phys[0xB2] = 1;
        }
        else
        {
            const uint8 t = CallVTable<uint8>(this, 3);
            if (t == 1 || t == 7)
            {
                *reinterpret_cast<uint32*>(phys + 0x10) = 4;
                *reinterpret_cast<uint32*>(phys + 0x14) = 0x7BE8;
            }
        }
        if (void* bound = *reinterpret_cast<void**>(phys + 0x0C))
            UpdateBoundMaterialFlags(bound);
    }

    if (ft[0x1F2] == 1)
    {
        auto** children = *reinterpret_cast<uint8***>(ft + 0xD0);
        if (children[0][0x113] & 1)
            Core::Hook::CallMethod<void>(0x5224A0, fragType);
    }

    auto* drw = *reinterpret_cast<uint8**>(ft + 0xB4);
    Core::Hook::CallMethod<void>(0x641940, drw + 0x10, *reinterpret_cast<uint32*>(drw + 8));
    m_nFlags2 &= ~0x80u;
    if (auto* lod = *reinterpret_cast<uint8***>(drw + 0x40))
    {
        if ((*lod)[0x15] & 1)
            m_nFlags2 |= 0x80u;
    }

    if ((m_nIDEFlags & 4u) && !(m_nIDEFlags & 0x40u) && !(m_nIDEFlags & 0x40000u))
    {
        const uint32 hi = m_nIDEFlags & 0xFF000000u;
        if (hi != 0x03000000u && hi != 0x20000000u)
        {
            if (Count2dEffectsOfType(2) > 0)
                m_nIDEFlags |= 0x40u;
            if (!(m_nIDEFlags & 0x40u) && ft[0x1F2] > 0)
            {
                float maxMass = 0.0f;
                auto** children = *reinterpret_cast<uint8***>(ft + 0xD0);
                for (uint8 i = 0; i < ft[0x1F2]; ++i)
                {
                    const float m = *reinterpret_cast<float*>(children[i] + 0x104);
                    if (m > maxMass)
                        maxMass = m;
                }
                if (maxMass > 200.0f)
                {
                    auto* comp = *reinterpret_cast<uint8**>(*reinterpret_cast<uint8**>(ft + 0xE4) + 0x0C);
                    const uint16 numBounds = *reinterpret_cast<uint16*>(comp + 0x92);
                    auto** subBounds = *reinterpret_cast<float***>(comp + 0x80);
                    for (uint16 i = 0; i < numBounds; ++i)
                    {
                        if (subBounds[i] && (subBounds[i][4] - subBounds[i][8]) > 1.25f)
                        {
                            m_nIDEFlags |= 0x40u;
                            break;
                        }
                    }
                }
            }
        }
    }
}

// 0x98F430
int32 __thiscall CBaseModelInfo::SetBlendShapeDict(const char* name)
{
    if (_stricmp(name, "null") == 0)
    {
        m_nBlendShapeSlot = -1;
        return 0;
    }
    int32 slot = CModelInfo::FindOrAddBlendShapeSlot(name);
    m_nBlendShapeSlot = static_cast<int16>(slot);
    return slot;
}
