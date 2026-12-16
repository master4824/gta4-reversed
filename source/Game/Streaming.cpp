#include "StdInc.h"
#include "Game/Streaming.h"
#include "Game/ModelInfo.h"
#include "Game/FileMgr.h"
#include "Core/Hook.h"
#include "Core/Log.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <intrin.h>

namespace
{
    struct SStreamingAllocCache
    {
        void*    m_pBuffer = nullptr; // +0x00
        uint32_t m_nCapacity = 0;     // +0x04
        uint32_t m_nCount = 0;        // +0x08
        uint8_t  m_bOwned = 0;        // +0x0C
        uint8_t  m_pad0D[3]{};        // +0x0D..+0x0F
    };
    VALIDATE_SIZE(SStreamingAllocCache, 0x10);

    struct SStreamingCallback16
    {
        uint32_t m_data[4]{};
    };
    static_assert(sizeof(SStreamingCallback16) == 0x10);

    // 0x004011D0: RAGE TLS allocator Allocate(size, align=16, heap=0)
    void* RageAlloc(size_t size)
    {
        auto** tls0 = *reinterpret_cast<void***>(__readfsdword(0x2C));
        void* allocator = tls0[2];
        auto* vtbl = *reinterpret_cast<void***>(allocator);
        using AllocFn = void*(__thiscall*)(void*, size_t, uint32_t, uint32_t);
        return reinterpret_cast<AllocFn>(vtbl[2])(allocator, size, 16u, 0u);
    }

    // 0x005B1C10: RAGE TLS allocator Free
    void RageFree(void* ptr)
    {
        if (!ptr)
            return;
        auto** tls0 = *reinterpret_cast<void***>(__readfsdword(0x2C));
        void* allocator = tls0[2];
        auto* vtbl = *reinterpret_cast<void***>(allocator);
        using FreeFn = void(__thiscall*)(void*, void*);
        reinterpret_cast<FreeFn>(vtbl[3])(allocator, ptr);
    }

    __declspec(naked) uint8_t __cdecl CallSub4833D0_Raw(uintptr_t /*argEax*/, uintptr_t /*fn*/)
    {
        __asm
        {
            mov eax, [esp + 4]
            call dword ptr [esp + 8]
            ret
        }
    }

    __declspec(naked) int32_t __cdecl CallSub61BDC0_Raw(
        void* /*mon*/, uint32_t* /*outVar10*/, uint32_t* /*outVarC*/, uintptr_t /*fn*/)
    {
        __asm
        {
            push esi
            push edi
            mov esi, [esp + 16]
            mov edi, [esp + 20]
            mov eax, [esp + 24]
            push dword ptr [esp + 12]
            call eax
            add esp, 4
            pop edi
            pop esi
            ret
        }
    }

    // 0x00462F90: Check if network game/session is active
    bool IsNetworkGameActive()
    {
        if (Core::StaticRef<uint8_t>(0x018A82DE) == 0)
            return false;

        const int32_t idx = Core::StaticRef<int32_t>(0x00F1CC68);
        if (idx == -1)
            return false;

        const auto* arr = reinterpret_cast<const uint32_t*>(Core::Rebase(0x011A7008));
        if (arr[idx] == 0)
            return false;

        const int32_t state = Core::StaticRef<int32_t>(0x017E49B8);
        if (state < 8 || state > 15)
            return false;

        if (state == 15)
        {
            if (CallSub4833D0_Raw(Core::Rebase(0x01968F40), Core::Rebase(0x004833D0)) == 0)
                return false;
        }
        return true;
    }

    // 0x005AF990: Parse comma-separated float list from rage::sysParam
    int32_t GetSysParamFloatArray(const void* param, float* outValues, int32_t maxCount)
    {
        const char* str = *reinterpret_cast<const char* const*>(
            static_cast<const uint8_t*>(param) + 0x08);
        int32_t count = 0;
        if (str == nullptr || str[0] == '\0')
            return 0;

        const char* cursor = str - 1;
        if (cursor == nullptr)
            return 0;

        while (count < maxCount)
        {
            const char* tok = cursor + 1;
            outValues[count] = static_cast<float>(std::atof(tok));
            ++count;
            cursor = std::strchr(tok, ',');
            if (cursor == nullptr)
                break;
        }
        return count;
    }

    // 0x0061C810: Query scaled available video memory
    int32_t GetAvailableVideoMemory()
    {
        void* mgr = Core::StaticRef<void*>(0x0188AB48);
        auto* mgrVtbl = *reinterpret_cast<void***>(mgr);
        void* adapter = nullptr;
        using GetAdapterFn = int32_t(__stdcall*)(void*, void**);
        if (reinterpret_cast<GetAdapterFn>(mgrVtbl[6])(mgr, &adapter) < 0)
            Core::Hook::Call<void>(0x005A8CB0, "DWIN10", 0, 0);

        auto* adpVtbl = *reinterpret_cast<void***>(adapter);
        using GetMonitorFn = void*(__stdcall*)(void*, uint32_t);
        void* mon = reinterpret_cast<GetMonitorFn>(adpVtbl[15])(adapter, Core::StaticRef<uint32_t>(0x018A8664));

        uint32_t memBytes = 0;
        uint32_t dummy = 0;
        if (CallSub61BDC0_Raw(mon, &memBytes, &dummy, Core::Rebase(0x0061BDC0)) < 0)
            Core::Hook::Call<void>(0x005A8CB0, "DWIN20", 0, 0);

        float scale = Core::StaticRef<float>(0x00E93650);
        float overrideScale = 0.0f;
        if (GetSysParamFloatArray(reinterpret_cast<const void*>(Core::Rebase(0x0108BD74)), &overrideScale, 1) != 0)
            scale = overrideScale;

        return static_cast<int32_t>(static_cast<double>(memBytes) * static_cast<double>(scale));
    }

    // 0x00AC20A0: Register streaming callback pair
    void InitStreamingCallbacks(void* obj)
    {
        *reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(obj) + 0x48) = 0;
        Core::Hook::CallMethod<void>(0x00AC1730, obj);

        SStreamingCallback16 cb1{};
        Core::Hook::CallMethod<void>(
            0x005AF9F0, &cb1, 0, Core::Rebase(0x00AC15C0), 0, 0);
        cb1.m_data[3] = static_cast<uint32_t>(Core::Rebase(0x0041F120));

        SStreamingCallback16 cb2{};
        Core::Hook::CallMethod<void>(
            0x005AF9F0, &cb2, 0, Core::Rebase(0x00C28820), 0, 0);
        cb2.m_data[3] = static_cast<uint32_t>(Core::Rebase(0x0041F120));

        Core::Hook::Call<void>(0x006202E0, cb1, cb2);
    }

    // 0x00C81370: Request ped limbo animation dependencies
    int32_t RequestPedLimboAnims(CBaseModelInfo* modelInfo, const char* animName, int32_t flags)
    {
        auto* infoBytes = reinterpret_cast<uint8_t*>(modelInfo);
        const int32_t animGroup = *reinterpret_cast<const int32_t*>(infoBytes + 0x68);
        const int32_t animModuleId = Core::StaticRef<int32_t>(0x015F73A0);
        int32_t result = 0;

        if (animGroup != 0)
        {
            auto* mgr = Core::Hook::Call<uint8_t*>(0x009886C0);
            auto* entry = *reinterpret_cast<uint8_t* const*>(mgr + 0x08) + (animGroup << 5);
            if (entry != nullptr)
            {
                const int32_t localIdx = (*reinterpret_cast<const int32_t*>(entry + 0x0C)) >> 12;
                if (!CStreaming::HasModelLoaded(localIdx, animModuleId))
                    result = CStreaming::RequestModel(localIdx, animModuleId, 0x18);
            }
        }

        void* animDict = *reinterpret_cast<void* const*>(infoBytes + 0x70);
        if (animDict != nullptr)
        {
            const uint32_t hash = Core::Hook::Call<uint32_t>(0x007BDBF0, animName);
            const int32_t subIdx = Core::Hook::CallMethod<int32_t>(0x00B57800, animDict, hash);
            const auto* arr = Core::Hook::CallMethod<const int32_t*>(0x00B577E0, animDict, subIdx);
            const int32_t count = arr[0];
            const auto* indexTable = reinterpret_cast<const int16_t*>(Core::Rebase(0x016B9700));
            const int32_t baseOffset = *reinterpret_cast<const int32_t*>(infoBytes + 0x60);

            for (int32_t i = 0; i < count; ++i)
            {
                const int32_t idx = static_cast<int32_t>(indexTable[arr[2] + i]) + baseOffset;
                auto* mgr = Core::Hook::Call<uint8_t*>(0x009886C0);
                auto* entry = *reinterpret_cast<uint8_t* const*>(mgr + 0x08) + (idx << 5);
                if (entry != nullptr)
                {
                    const int32_t localIdx = (*reinterpret_cast<const int32_t*>(entry + 0x0C)) >> 12;
                    result = CStreaming::RequestModel(localIdx, animModuleId, flags);
                }
            }
        }
        return result;
    }

    // 0x00876F20: Finalize camera reset when cam flag bit 2 (0x04) is set
    int32_t FinalizeCamReset(uint8_t* cam)
    {
        if ((cam[0x1C4] & 4u) == 0)
            return 0;

        const float val = Core::StaticRef<float>(0x00D50398);
        Core::StaticRef<int32_t>(0x00F39D20) = -1;
        Core::StaticRef<float>(0x00F1D9E0) = val;
        Core::StaticRef<float>(0x00F1D9D8) = val;

        auto* vtbl = *reinterpret_cast<void***>(cam);
        using CamSlot6Fn = void(__thiscall*)(void*);
        reinterpret_cast<CamSlot6Fn>(vtbl[6])(cam);

        Core::Hook::CallMethod<void>(0x00874200, cam);
        Core::Hook::CallMethod<void>(0x009AD290, cam, 0);

        void* sub114 = *reinterpret_cast<void**>(cam + 0x114);
        void* edi = Core::Hook::CallMethod<void*>(0x0091F510, sub114, 1, 0, cam);
        Core::Hook::CallMethod<void>(0x009ACC00, edi);
        Core::Hook::CallMethod<void>(0x00BD9370, edi);

        Core::StaticRef<int32_t>(0x011E6F28) = 0;
        Core::StaticRef<uint8_t>(0x011E6F22) = 0;
        Core::StaticRef<uint8_t>(0x011E6F23) = 0;
        Core::StaticRef<float>(0x011E6F24) = 0.0f;
        Core::StaticRef<float>(0x011E6F2C) = 0.0f;
        *reinterpret_cast<float*>(cam + 0x74) = 0.0f;
        Core::StaticRef<uint8_t>(0x016D0C51) = 0;

        return Core::Hook::CallMethod<int32_t>(
            0x0088F5F0, reinterpret_cast<void*>(Core::Rebase(0x00F21A68)));
    }

    // 0x00BDF920
    SStreamingAllocCache* InitStreamingAllocCache(void* mem, uint32_t count)
    {
        auto* cache = static_cast<SStreamingAllocCache*>(mem);
        cache->m_nCapacity = count;
        cache->m_nCount = 0;
        const uint64_t bytes64 = static_cast<uint64_t>(count) * 32u;
        const size_t allocBytes = (bytes64 > 0xFFFFFFFFull) ? 0xFFFFFFFFu : static_cast<size_t>(bytes64);
        cache->m_pBuffer = RageAlloc(allocBytes);
        cache->m_bOwned = 1;
        return cache;
    }

    // 0x00BDF960
    void DestroyStreamingAllocCache(SStreamingAllocCache* cache)
    {
        if (cache->m_pBuffer != nullptr && cache->m_bOwned != 0)
            RageFree(cache->m_pBuffer);
    }

    // 0x00832900: Read platform:/stream.ini memory budgets
    void ReadStreamIni()
    {
        rage::fiStream* file = CFileMgr::OpenFile("platform:/stream.ini", "r");
        int32 virtualMem = 0;
        int32 physicalMem = 0;
        int32 virtualOpt = 0;
        int32 physicalOpt = 0;

        for (char* line = CFileMgr::LoadLine(file, 1); line != nullptr; line = CFileMgr::LoadLine(file, 1))
        {
            if (line[0] == '#' || line[0] == '\0')
                continue;

            const char* key = std::strtok(line, " ,\t");
            const char* val = std::strtok(nullptr, " ,\t");
            if (key == nullptr || val == nullptr)
                continue;

            if (_stricmp(key, "virtual") == 0)
                virtualMem = std::atoi(val) << 10;
            else if (_stricmp(key, "physical") == 0)
                physicalMem = std::atoi(val) << 10;
            else if (_stricmp(key, "virtual_optimised") == 0)
                virtualOpt = std::atoi(val) << 10;
            else if (_stricmp(key, "physical_optimised") == 0)
                physicalOpt = std::atoi(val) << 10;
        }

        CStreamingAux::SetVirtualMemoryBudget(
            &CStreaming::ms_pStreamingInfo,
            nullptr,
            static_cast<uint32>(virtualOpt ? virtualOpt : virtualMem));
        CStreaming::ms_nMemoryBudget = physicalOpt ? physicalOpt : physicalMem;
        CFileMgr::CloseFile(file);
    }

    void  (__cdecl* const kSetArchiveMounted)(int32) = &CStreaming::SetArchiveMounted;
    void  (__cdecl* const kDisableStreaming)()       = &CStreaming::DisableStreaming;
    void  (__cdecl* const kEnableStreaming)()        = &CStreaming::EnableStreaming;
    uint8 (__cdecl* const kIsStreamingDisabled)()    = &CStreaming::IsStreamingDisabled;
    void* (__cdecl* const kGetModuleManager)()       = &CStreaming::GetModuleManager;

    // LTCG leaf wrappers preserving caller-expected registers
    void __declspec(naked) HookedSetArchiveMounted()
    {
        __asm {
            push ecx
            push edx
            push dword ptr [esp + 12]
            mov eax, kSetArchiveMounted
            call eax
            add esp, 4
            pop edx
            pop ecx
            ret
        }
    }

    void __declspec(naked) HookedDisableStreaming()
    {
        __asm {
            push eax
            push ecx
            push edx
            mov eax, kDisableStreaming
            call eax
            pop edx
            pop ecx
            pop eax
            ret
        }
    }

    void __declspec(naked) HookedEnableStreaming()
    {
        __asm {
            push eax
            push ecx
            push edx
            mov eax, kEnableStreaming
            call eax
            pop edx
            pop ecx
            pop eax
            ret
        }
    }

    void __declspec(naked) HookedIsStreamingDisabled()
    {
        __asm {
            push ecx
            push edx
            mov eax, kIsStreamingDisabled
            call eax
            pop edx
            pop ecx
            ret
        }
    }

    void __declspec(naked) HookedGetModuleManager()
    {
        __asm {
            push ecx
            push edx
            mov eax, kGetModuleManager
            call eax
            pop edx
            pop ecx
            ret
        }
    }
}

void CStreaming::InjectHooks()
{
    Core::Hook::Install(0x832C00, &HookedSetArchiveMounted);
    Core::Hook::Install(0x832C20, &CStreaming::LoadAllRequestedModels);
    Core::Hook::Install(0x832C40, &CStreaming::RequestModel);
    Core::Hook::Install(0x832C70, &CStreaming::RemoveModel);
    Core::Hook::Install(0x832C90, &CStreaming::GetModelFlags);
    Core::Hook::Install(0x832CB0, &CStreaming::GetModelArchiveIndex);
    Core::Hook::Install(0x832CD0, &CStreaming::GetModelAndDependenciesSize);
    Core::Hook::Install(0x832DD0, &CStreaming::HasModelLoaded);
    Core::Hook::Install(0x832E00, &CStreaming::IsModelRequested);
    Core::Hook::Install(0x832E30, &CStreaming::IsModelLoading);
    Core::Hook::Install(0x832E60, &CStreaming::IsObjectInStreaming);
    Core::Hook::Install(0x832E80, &CStreaming::IsModelArchiveMounted);
    Core::Hook::Install(0x832EA0, &CStreaming::RegisterStreamingEntry);
    Core::Hook::Install(0x832EC0, &CStreaming::ClearAllStreamingFlags);
    Core::Hook::Install(0x832ED0, &HookedDisableStreaming);
    Core::Hook::Install(0x832EE0, &HookedEnableStreaming);
    Core::Hook::Install(0x832EF0, &HookedIsStreamingDisabled);
    Core::Hook::Install(0x832F00, &HookedGetModuleManager);
    Core::Hook::Install(0xB6C3D0, &CStreaming::ScriptRequestModel);
    Core::Hook::Install(0x00832AF0, &CStreaming::SetFlag2);
    Core::Hook::Install(0x00832B10, &CStreaming::CancelRequest);
    Core::Hook::Install(0x00832B30, &CStreaming::ClearFlagsC6);
    Core::Hook::Install(0x00832B60, &CStreaming::SetFlag4);
    Core::Hook::Install(0x00832B80, &CStreaming::SetFlag80);
    Core::Hook::Install(0x00832BB0, &CStreaming::SetFlag40);
    Core::Hook::Install(0x00832BD0, &CStreaming::SetModelNoLongerNeeded);
    Core::Hook::Install(0x00832F40, &CStreaming::Init);
    Core::Hook::Install(0x00833000, &CStreaming::Shutdown);
    Core::Hook::Install(0x008331A0, &CStreaming::GetModelSize);
    CStreamingAux::InstallHooks();

    Core::Log::Info("CStreaming hooks installed (29 functions + aux)");
}

// 0x832C00
void __cdecl CStreaming::SetArchiveMounted(int32 archiveIndex)
{
    auto* archiveMounted = reinterpret_cast<uint8*>(Core::Rebase(0x121E077));
    archiveMounted[160 * archiveIndex] = 1;
}

// 0x832C20
int32 __cdecl CStreaming::LoadAllRequestedModels(int32 priorityOnly)
{
    void* mgr = ms_pStreamingMgr;
    void** vtbl = *reinterpret_cast<void***>(mgr);
    using LoadFn = int32(__thiscall*)(void*, int32);
    return reinterpret_cast<LoadFn>(vtbl[6])(mgr, priorityOnly);
}

// 0x832C40
int32 __cdecl CStreaming::RequestModel(int32 localIndex, int32 moduleId, int32 flags)
{
    const int32 globalIndex = GetGlobalIndex(localIndex, moduleId);
    // 0xBCBEB0 is truncated in dump and calls unhooked sub_BCB970/sub_BCB990/sub_BCBB00
    return Core::Hook::CallMethod<int32>(0xBCBEB0, &ms_pStreamingInfo, globalIndex, flags);
}

// 0x832C70
int32 __cdecl CStreaming::RemoveModel(int32 localIndex, int32 moduleId)
{
    const int32 globalIndex = GetGlobalIndex(localIndex, moduleId);
    // 0xBCCB20 calls unhooked sub_BCC200, sub_BCC7C0, sub_BCC750, sub_BCBB70, sub_BCBA00
    return Core::Hook::CallMethod<int32>(0xBCCB20, &ms_pStreamingInfo, globalIndex);
}

// 0x832C90
uint16 __cdecl CStreaming::GetModelFlags(int32 localIndex, int32 moduleId)
{
    const int32 globalIndex = GetGlobalIndex(localIndex, moduleId);
    return ms_pStreamingInfo[globalIndex].m_nFlags;
}

// 0x832CB0
uint32 __cdecl CStreaming::GetModelArchiveIndex(int32 localIndex, int32 moduleId)
{
    const int32 globalIndex = GetGlobalIndex(localIndex, moduleId);
    return static_cast<uint32>(ms_pStreamingInfo[globalIndex].m_nArchiveIndex);
}

// 0x832CD0
uint8 __cdecl CStreaming::GetModelAndDependenciesSize(int32 globalIndex, uint32* outMainSize, uint32* outVramSize, const int32* visitedIndices, int32 numVisited)
{
    for (int32 i = 0; i < numVisited; ++i)
    {
        if (visitedIndices[i] == globalIndex)
            return 0;
    }

    if (!IsEntryActive(globalIndex))
        return 0;

    int32 deps[6]{};
    int32 depCount = CStreamingAux::GetModuleDependencies(GetModuleManager(), nullptr, globalIndex, deps);

    const CStreamingInfo& entry = ms_pStreamingInfo[globalIndex];
    const bool packed = (entry.m_nFlags & 0x2000u) != 0;

    const uint32 mainSize = packed
        ? ((entry.m_nBlockInfo & 0x7FFu) << (((entry.m_nBlockInfo >> 11) & 0xFu) + 8u))
        : entry.m_nBlockInfo;
    *outMainSize += mainSize;

    const uint32 vramSize = packed
        ? (((entry.m_nBlockInfo >> 15) & 0x7FFu) << (((entry.m_nBlockInfo >> 26) & 0xFu) + 8u))
        : 0u;
    *outVramSize += vramSize;

    uint8 result = 0;
    while (depCount > 0)
    {
        --depCount;
        result = GetModelAndDependenciesSize(deps[depCount], outMainSize, outVramSize, visitedIndices, numVisited);
    }
    return result;
}

// 0x832DD0
int32 __cdecl CStreaming::HasModelLoaded(int32 localIndex, int32 moduleId)
{
    const int32 globalIndex = GetGlobalIndex(localIndex, moduleId);
    return ((ms_pStreamingInfo[globalIndex].m_nStatusFlags & 3u) == 1u) ? 1 : 0;
}

// 0x832E00
bool __cdecl CStreaming::IsModelRequested(int32 localIndex, int32 moduleId)
{
    const int32 globalIndex = GetGlobalIndex(localIndex, moduleId);
    return (ms_pStreamingInfo[globalIndex].m_nStatusFlags & 3u) == 2u;
}

// 0x832E30
bool __cdecl CStreaming::IsModelLoading(int32 localIndex, int32 moduleId)
{
    const int32 globalIndex = GetGlobalIndex(localIndex, moduleId);
    return (ms_pStreamingInfo[globalIndex].m_nStatusFlags & 3u) == 3u;
}

// 0x832E60
bool __cdecl CStreaming::IsObjectInStreaming(int32 localIndex, int32 moduleId)
{
    return IsEntryActive(GetGlobalIndex(localIndex, moduleId));
}

// 0x832E80
uint8 __cdecl CStreaming::IsModelArchiveMounted(int32 localIndex, int32 moduleId)
{
    const int32 globalIndex = GetGlobalIndex(localIndex, moduleId);
    const auto* archiveMounted = reinterpret_cast<const uint8*>(Core::Rebase(0x121E077));
    return archiveMounted[160 * ms_pStreamingInfo[globalIndex].m_nArchiveIndex];
}

// 0x832EA0
int32 __cdecl CStreaming::RegisterStreamingEntry(int32 unk, int16 localIndex, int32 moduleId)
{
    return CStreamingAux::RegisterStreamingEntryInternal(
        &ms_pStreamingInfo, nullptr, unk, static_cast<int32>(localIndex), moduleId);
}

// 0x832EC0
void __cdecl CStreaming::ClearAllStreamingFlags(uint16 flagMask)
{
    const uint16 clearMask = static_cast<uint16>(~flagMask);
    for (int32 i = 0; i < ms_nNumStreamingEntries; ++i)
        ms_pStreamingInfo[i].m_nFlags &= clearMask;
}

// 0x832ED0
void __cdecl CStreaming::DisableStreaming()
{
    ms_bDisableStreaming = 1;
}

// 0x832EE0
void __cdecl CStreaming::EnableStreaming()
{
    ms_bDisableStreaming = 0;
}

// 0x832EF0
uint8 __cdecl CStreaming::IsStreamingDisabled()
{
    return ms_bDisableStreaming;
}

// 0x832F00
void* __cdecl CStreaming::GetModuleManager()
{
    return reinterpret_cast<void*>(Core::Rebase(0x1227F40));
}

// 0xB6C3D0
int32 __cdecl CStreaming::ScriptRequestModel(uint32 hash, int32 checkFlag)
{
    int32 modelIndex = -1;
    CBaseModelInfo* info = CModelInfo::GetModelInfo(hash, &modelIndex);
    if (checkFlag)
        (void)Core::StaticRef<int32>(0x1849AE0);

    int32 result = 0;
    if (info && info->GetModelType() == 2)
    {
        result = RequestPedLimboAnims(info, "limbo", ms_nScriptModelFlags | 0xC);
    }
    else
    {
        result = RequestModel(modelIndex, CModelInfo::ms_nStreamingModuleId, ms_nScriptModelFlags | 0xC);
    }

    ms_nScriptModelFlags = 0;
    return result;
}

// 0x00832AF0
int __cdecl CStreaming::SetFlag2(int localIndex, int moduleId) {
    return CStreamingAux::ClearStreamingFlagsInternal(
        &ms_pStreamingInfo, nullptr, GetGlobalIndex(localIndex, moduleId), 2u);
}

// 0x00832B10
int __cdecl CStreaming::CancelRequest(int localIndex, int moduleId) {
    return CStreamingAux::CancelRequestInternal(
        &ms_pStreamingInfo, nullptr, GetGlobalIndex(localIndex, moduleId));
}

// 0x00832B30
int __cdecl CStreaming::ClearFlagsC6(int localIndex, int moduleId) {
    const int32 globalIndex = GetGlobalIndex(localIndex, moduleId);
    return ((ms_pStreamingInfo[globalIndex].m_nFlags & 0xC6u) == 0u) ? 1 : 0;
}

// 0x00832B60
int __cdecl CStreaming::SetFlag4(int localIndex, int moduleId) {
    return CStreamingAux::ClearStreamingFlagsInternal(
        &ms_pStreamingInfo, nullptr, GetGlobalIndex(localIndex, moduleId), 4u);
}

// 0x00832B80
int __cdecl CStreaming::SetFlag80(int localIndex, int moduleId) {
    return CStreamingAux::ClearStreamingFlagsInternal(
        &ms_pStreamingInfo, nullptr, GetGlobalIndex(localIndex, moduleId), 0x80u);
}

// 0x00832BB0
int __cdecl CStreaming::SetFlag40(int localIndex, int moduleId) {
    return CStreamingAux::ClearStreamingFlagsInternal(
        &ms_pStreamingInfo, nullptr, GetGlobalIndex(localIndex, moduleId), 0x40u);
}

// 0x00832BD0
int __cdecl CStreaming::SetModelNoLongerNeeded(int localIndex, int moduleId) {
    CStreamingInfo* entry = &ms_pStreamingInfo[GetGlobalIndex(localIndex, moduleId)];
    entry->m_nFlags |= 0x8000u;
    return static_cast<int>(reinterpret_cast<uintptr_t>(entry));
}

// 0x00832F40
int __cdecl CStreaming::Init() {
    // 0x00897DE0 initializes CLoaderDirect (sets unprovided vtable) and calls sub_BCCB00 / sub_897CE0 / sub_5FDCD0
    Core::Hook::Call<void>(0x00897DE0, reinterpret_cast<void*>(Core::Rebase(0x00832AA0)));

    void* rawAlloc = RageAlloc(sizeof(SStreamingAllocCache));
    Core::StaticRef<SStreamingAllocCache*>(0x011DC440) =
        rawAlloc ? InitStreamingAllocCache(rawAlloc, 0x100) : nullptr;

    InitStreamingCallbacks(reinterpret_cast<void*>(Core::Rebase(0x011DC448)));
    ReadStreamIni();

    const int totalMem = GetAvailableVideoMemory();
    float ratio = 0.7f;
    float overrideRatio = 0.0f;
    if (GetSysParamFloatArray(reinterpret_cast<const void*>(Core::Rebase(0x011DC498)), &overrideRatio, 1) != 0) {
        ratio = overrideRatio;
    }

    const int budget = static_cast<int>(static_cast<int64_t>(static_cast<double>(totalMem) * static_cast<double>(ratio))) - 0x01000000;
    ms_nMemoryBudget = budget;
    return budget;
}

// 0x00833000
int __cdecl CStreaming::Shutdown() {
    // 0x00AC1D80 forwards directly to unhooked 0x00AC1740; 0x008975E0 disassembly not provided
    Core::Hook::CallMethod<void>(0x00AC1740, reinterpret_cast<void*>(Core::Rebase(0x011DC448)));
    auto* cache = Core::StaticRef<SStreamingAllocCache*>(0x011DC440);
    if (cache != nullptr) {
        DestroyStreamingAllocCache(cache);
        RageFree(cache);
    }
    return Core::Hook::Call<int>(0x008975E0);
}

// 0x008331A0
uint8_t __cdecl CStreaming::GetModelSize(
    int localIndex,
    int moduleId,
    uint32_t* outMainSize,
    uint32_t* outVramSize,
    const int* visitedIndices,
    int numVisited) {
    *outMainSize = 0;
    *outVramSize = 0;
    return GetModelAndDependenciesSize(GetGlobalIndex(localIndex, moduleId), outMainSize, outVramSize, visitedIndices, numVisited);
}

namespace CStreamingAux {

// 0x00BCBCC0
void __fastcall SetVirtualMemoryBudget(void* self, void* /*edx*/, uint32 requestedBudget) {
    const uint32 tlsIdx = Core::StaticRef<uint32>(0x17237B0);
    auto** tlsArray = reinterpret_cast<void***>(__readfsdword(0x2C));
    void* allocator = tlsArray[tlsIdx][2];
    auto* allocVtbl = *reinterpret_cast<void***>(allocator);
    using GetSubAllocFn = void*(__thiscall*)(void*, int32);
    void* subAlloc = reinterpret_cast<GetSubAllocFn>(allocVtbl[4])(allocator, 1);

    auto* subVtbl = *reinterpret_cast<void***>(subAlloc);
    using GetMemFn1 = uint32(__thiscall*)(void*, int32);
    using GetMemFn2 = uint32(__thiscall*)(void*);
    const uint32 avail1 = reinterpret_cast<GetMemFn1>(subVtbl[7])(subAlloc, -1);
    const uint32 avail2 = reinterpret_cast<GetMemFn2>(subVtbl[8])(subAlloc);
    const uint32 totalAvail = avail1 + avail2;

    *reinterpret_cast<uint32*>(static_cast<uint8*>(self) + 0x20) =
        (totalAvail < requestedBudget) ? totalAvail : requestedBudget;
}

// 0x00BCC170
int32 __fastcall CancelRequestInternal(void* self, void* /*edx*/, int32 globalIndex) {
    auto* selfBytes = static_cast<uint8*>(self);
    auto* entries = *reinterpret_cast<CStreamingInfo**>(selfBytes);
    CStreamingInfo& entry = entries[globalIndex];
    entry.m_nFlags |= 2u;
    if ((entry.m_nStatusFlags & 3u) == 1u) {
        Core::Hook::CallMethod<void>(0x00BCBB70, &entry);
        void* param = *reinterpret_cast<void**>(selfBytes + 0x18);
        return Core::Hook::CallMethod<int32>(0x00BCBB00, &entry, param);
    }
    return static_cast<int32>(reinterpret_cast<uintptr_t>(entries));
}

// 0x00BCC530
int32 __fastcall RegisterStreamingEntryInternal(
    void* self, void* /*edx*/, int32 /*unk*/, int32 localIndex, int32 moduleId) {
    const uint16 base = static_cast<uint16>(CStreaming::GetModuleManagerArray()[moduleId].m_nBaseIndex);
    const uint16 globalIdx = static_cast<uint16>(base + static_cast<uint16>(localIndex));
    auto* entries = *reinterpret_cast<CStreamingInfo**>(self);
    CStreamingInfo& entry = entries[globalIdx];

    if ((entry.m_nFlags & 0x800u) == 0u) {
        if ((entry.m_nStatusFlags & 0xFFFFFFFCu) != 0u || (entry.m_nFlags & 0x800u) != 0u)
            return 0xFFFF;

        entry.m_nFlags = 0x800u;
        Core::Hook::CallMethod<void>(0x00BCBC60, &entry, 0, 0);
        entry.m_nModuleId     = static_cast<uint8>(moduleId);
        entry.m_nModuleIdCopy = static_cast<uint8>(moduleId);
        entry.m_nArchiveIndex = 0xFFu;
        entry.m_nUnk14        = 0xFFFFu;
    }
    return static_cast<int32>(globalIdx);
}

// 0x00BCCD10
int32 __fastcall ClearStreamingFlagsInternal(
    void* self, void* /*edx*/, int32 globalIndex, uint32 flagMask) {
    auto* selfBytes = static_cast<uint8*>(self);
    auto* entries = *reinterpret_cast<CStreamingInfo**>(selfBytes);
    if (!entries)
        return 0;

    CStreamingInfo& entry = entries[globalIndex];
    if ((entry.m_nFlags & flagMask) == 0u)
        return 0;

    entry.m_nFlags &= static_cast<uint16>(~flagMask);
    if ((entry.m_nFlags & 0xC6u) != 0u)
        return 0;

    if ((entry.m_nStatusFlags & 3u) == 1u) {
        Core::Hook::CallMethod<void>(0x00BCBB70, &entry);
        void* param = *reinterpret_cast<void**>(selfBytes + 0x08);
        return Core::Hook::CallMethod<int32>(0x00BCBB00, &entry, param);
    }

    if ((entry.m_nFlags & 0x08u) == 0u)
        return Core::Hook::CallMethod<int32>(0x00BCCB20, self, globalIndex);

    return 0;
}

// 0x00BCD6E0
int32 __fastcall GetModuleDependencies(
    void* moduleMgr, void* /*edx*/, int32 globalIndex, int32* outDeps) {
    const uint8 moduleId = CStreaming::ms_pStreamingInfo[globalIndex].m_nModuleId;
    if (moduleId == 0xFFu)
        return 0;

    auto* modules = static_cast<CStreamingModule*>(moduleMgr);
    CStreamingModule& mod = modules[moduleId];
    const int32 localIndex = globalIndex - mod.m_nBaseIndex;
    using GetDepsFn = int32(__cdecl*)(int32, int32*);
    auto* fn = *reinterpret_cast<GetDepsFn*>(reinterpret_cast<uint8*>(&mod) + 0x28);
    return fn(localIndex, outDeps);
}

uint8_t __fastcall ResetCamHelper(void* self, void* /*edx*/) {
    auto* p = static_cast<uint8_t*>(self);
    p[0xD1] &= 0x7Fu;
    p[0xD2] &= 0xFEu;
    *reinterpret_cast<float*>(p + 0xA8) = 0.0f;
    *reinterpret_cast<float*>(p + 0xA4) = 0.0f;
    *reinterpret_cast<float*>(p + 0xA0) = 0.0f;
    *reinterpret_cast<float*>(p + 0xB8) = 0.0f;
    *reinterpret_cast<float*>(p + 0xB4) = 0.0f;
    *reinterpret_cast<float*>(p + 0xB0) = 0.0f;
    *reinterpret_cast<float*>(p + 0x88) = 0.0f;
    *reinterpret_cast<float*>(p + 0x84) = 0.0f;
    *reinterpret_cast<float*>(p + 0x80) = 0.0f;
    p[0xD1] &= 0x83u;
    *reinterpret_cast<float*>(p + 0xC0) = 0.1f;
    *reinterpret_cast<float*>(p + 0xC4) = 0.1f;
    p[0x94] = 1;
    p[0xD0] = 2;
    *reinterpret_cast<float*>(p + 0xC8) = 0.5f;
    *reinterpret_cast<float*>(p + 0xCC) = 0.5f;
    return 1;
}

uint8_t __fastcall ClearIntermezzoFlag(void* self, void* /*edx*/) {
    static_cast<uint8_t*>(self)[0x95] = 0;
    return 1;
}

bool __stdcall IsCamModeActive(int mode, uint8_t checkSecond, uint8_t checkFirst) {
    auto* camera = reinterpret_cast<uint8_t*>(Core::Rebase(0x00F21A6C));
    if (checkFirst != 0) {
        auto* cam1 = *reinterpret_cast<int8_t* const*>(camera + 0x14);
        if (cam1 != nullptr && static_cast<int>(cam1[0x38F]) == mode) {
            return true;
        }
    }
    if (checkSecond != 0) {
        auto* cam2 = *reinterpret_cast<int8_t* const*>(camera + 0x10);
        if (cam2 != nullptr && static_cast<int>(cam2[0x22E]) == mode) {
            return true;
        }
    }
    return false;
}

bool __cdecl IsMode3Active() {
    return IsCamModeActive(3, 1, 1);
}

int __cdecl TriggerCamUpdate() {
    if (IsNetworkGameActive() &&
        Core::StaticRef<uint8_t>(0x18A82FA) == 0 &&
        Core::StaticRef<uint8_t>(0x00F33AFD) == 5)
    {
        Core::StaticRef<uint8_t>(0x00F33AFD) = 2;
    }

    auto* vp = Core::StaticRef<uint8_t*>(0x010F47F0);
    // 0x00AFF0D0 calls deep unhooked render/camera helpers
    Core::Hook::CallMethod<void>(
        0x00AFF0D0,
        reinterpret_cast<void*>(Core::Rebase(0x0168F910)),
        *reinterpret_cast<uint32_t*>(vp + 0x53C));

    auto* camera = reinterpret_cast<uint8_t*>(Core::Rebase(0x00F21A6C));
    auto* cam = *reinterpret_cast<uint8_t* const*>(camera + 0x0C);
    cam[0x1C4] |= 4u;
    return FinalizeCamReset(cam);
}

int __fastcall FadeOut(void* /*self*/, void* /*edx*/, int duration, uint8_t a2, uint8_t a3) {
    uint32_t color = 0xFF000000u;
    auto* vp = Core::StaticRef<uint8_t*>(0x010F47F4);
    return Core::Hook::CallMethod<int>(
        0x00974290,
        vp + 0x424,
        0,
        duration,
        0,
        0,
        &color,
        1.0f,
        1.0f,
        static_cast<int>(a3),
        static_cast<int>(a2));
}

int __fastcall FadeIn(void* /*self*/, void* /*edx*/, int duration, uint8_t a2, uint8_t a3) {
    uint32_t color = 0xFF000000u;
    auto* vp = Core::StaticRef<uint8_t*>(0x010F47F4);
    return Core::Hook::CallMethod<int>(
        0x00974290,
        vp + 0x424,
        0,
        duration,
        1,
        0,
        &color,
        1.0f,
        1.0f,
        static_cast<int>(a3),
        static_cast<int>(a2));
}

int __cdecl IsFading() {
    auto* vp = Core::StaticRef<uint8_t*>(0x010F47F4);
    if ((vp[0x424 + 0x20] & 2u) != 0)
        return 1;
    if ((vp[0x448 + 0x20] & 2u) != 0)
        return 1;
    return 0;
}

bool __cdecl IsFadingWithGrace() {
    if (IsFading() != 0) {
        Core::StaticRef<int>(0x00F1D8D8) = 15;
        return true;
    }
    int& grace = Core::StaticRef<int>(0x00F1D8D8);
    if (grace > 0) {
        --grace;
    }
    return grace != 0;
}

float __stdcall CalcDistanceAttenuation(const float* pos, float scale) {
    const auto* camera = reinterpret_cast<const uint8_t*>(Core::Rebase(0x00F21A6C));
    const auto* cam = *reinterpret_cast<const float* const*>(camera + 0x0C);

    const float dx = cam[16] - pos[0];
    const float dy = cam[17] - pos[1];
    const float dz = cam[18] - pos[2];
    float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (dist > 50.0f) {
        return 0.0f;
    }

    bool veryClose = false;
    if (dist < 5.0f) {
        dist = 5.0f;
        veryClose = true;
    }

    float atten = (1.0f - (dist - 5.0f) * (1.0f / 45.0f)) * 0.9f;
    if (veryClose) {
        atten *= 0.5f;
    }
    if (scale == -1.0f) {
        scale = 0.5f;
    }
    return atten * scale;
}

void* __cdecl ClearCamByte27C() {
    auto* camera = reinterpret_cast<uint8_t*>(Core::Rebase(0x00F21A6C));
    auto* cam = *reinterpret_cast<uint8_t* const*>(camera + 0x0C);
    auto* inner = *reinterpret_cast<uint8_t**>(cam + 0x110);
    inner[0x27C] = 0;
    return inner;
}

bool __cdecl IsCamFlag1C4Bit1Set() {
    auto* camera = reinterpret_cast<uint8_t*>(Core::Rebase(0x00F21A6C));
    auto* cam = *reinterpret_cast<uint8_t* const*>(camera + 0x0C);
    return (cam[0x1C4] & 2u) != 0u;
}

void InstallHooks() {
    Core::Hook::Install(0x00BCBCC0, &SetVirtualMemoryBudget);
    Core::Hook::Install(0x00BCC170, &CancelRequestInternal);
    Core::Hook::Install(0x00BCC530, &RegisterStreamingEntryInternal);
    Core::Hook::Install(0x00BCCD10, &ClearStreamingFlagsInternal);
    Core::Hook::Install(0x00BCD6E0, &GetModuleDependencies);

    // 0x008331E0, 0x00833280, 0x008332A0: CCam/CCamera addresses missing
    Core::Hook::Install(0x008332F0, &ResetCamHelper);
    Core::Hook::Install(0x00833390, &ClearIntermezzoFlag);
    Core::Hook::Install(0x008333A0, &IsCamModeActive);
    Core::Hook::Install(0x00833400, &IsMode3Active);
    Core::Hook::Install(0x00833420, &TriggerCamUpdate);
    Core::Hook::Install(0x00833460, &FadeOut);
    Core::Hook::Install(0x008334B0, &FadeIn);
    Core::Hook::Install(0x00833500, &IsFading);
    Core::Hook::Install(0x00833540, &IsFadingWithGrace);
    // 0x00833570, 0x008335B0, 0x008335F0: CCam__GetCamOfType addresses missing
    Core::Hook::Install(0x00833630, &CalcDistanceAttenuation);
    Core::Hook::Install(0x00833720, &ClearCamByte27C);
    // 0x00833740, 0x00833770, 0x008337A0: CCamera__GetScriptCam/CutsceneCam/IntermezzoCam addresses missing
    Core::Hook::Install(0x008337E0, &IsCamFlag1C4Bit1Set);
}

} // namespace CStreamingAux
