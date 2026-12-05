#include "StdInc.h"
#include "Game/Streaming.h"
#include "Game/ModelInfo.h"
#include "Core/Hook.h"
#include "Core/Log.h"
#include <cmath>

namespace
{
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

    Core::Log::Info("CStreaming hooks installed (19 functions)");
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
    return Core::Hook::CallMethod<int32>(0xBCBEB0, &ms_pStreamingInfo, globalIndex, flags);
}

// 0x832C70
int32 __cdecl CStreaming::RemoveModel(int32 localIndex, int32 moduleId)
{
    const int32 globalIndex = GetGlobalIndex(localIndex, moduleId);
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
    int32 depCount = Core::Hook::CallMethod<int32>(0xBCD6E0, GetModuleManager(), globalIndex, deps);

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
    return Core::Hook::CallMethod<int32>(0xBCC530, &ms_pStreamingInfo, unk, static_cast<int32>(localIndex), moduleId);
}

// 0x832EC0
void __cdecl CStreaming::ClearAllStreamingFlags(uint16 flagMask)
{
    Core::Hook::CallMethod<void>(0xBCC830, &ms_pStreamingInfo, static_cast<int32>(flagMask));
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
        Core::Hook::Call<int32>(0x5A4CA0);

    int32 result = 0;
    if (info && info->GetModelType() == 2)
    {
        result = Core::Hook::CallMethod<int32>(0xC81370, info, "limbo", ms_nScriptModelFlags | 0xC);
    }
    else
    {
        result = RequestModel(modelIndex, CModelInfo::ms_nStreamingModuleId, ms_nScriptModelFlags | 0xC);
    }

    ms_nScriptModelFlags = 0;
    return result;
}

// --- Merged from part1devam2.txt ---
namespace {

template <typename T>
T& SRef(uintptr_t addr) {
    return *reinterpret_cast<T*>(Core::Rebase(addr));
}

template <typename Ret, typename... Args>
Ret CallVTable(void* obj, size_t slotIndex, Args... args) {
    auto** vtable = *reinterpret_cast<void***>(obj);
    using Fn = Ret(__thiscall*)(void*, Args...);
    return reinterpret_cast<Fn>(vtable[slotIndex])(obj, args...);
}

int ToGlobalIndex(int localIndex, int moduleId) {
    const auto* moduleOffsets = reinterpret_cast<const int*>(Core::Rebase(0x01227F98));
    return localIndex + moduleOffsets[25 * moduleId];
}

void* GetStreamingMgr() {
    return reinterpret_cast<void*>(Core::Rebase(0x00F21C60));
}

uint8_t* GetStreamingEntry(int globalIndex) {
    return SRef<uint8_t*>(0x00F21C60) + 24 * globalIndex;
}

} // namespace


int __cdecl CStreaming::SetFlag2(int localIndex, int moduleId) {
    return Core::Hook::CallMethod<int>(0x00BCCD10, GetStreamingMgr(), ToGlobalIndex(localIndex, moduleId), 2);
}

int __cdecl CStreaming::CancelRequest(int localIndex, int moduleId) {
    return Core::Hook::CallMethod<int>(0x00BCC170, GetStreamingMgr(), ToGlobalIndex(localIndex, moduleId));
}

int __cdecl CStreaming::ClearFlagsC6(int localIndex, int moduleId) {
    return Core::Hook::CallMethod<int>(0x00BCC0F0, GetStreamingMgr(), ToGlobalIndex(localIndex, moduleId), 0xC6);
}

int __cdecl CStreaming::SetFlag4(int localIndex, int moduleId) {
    return Core::Hook::CallMethod<int>(0x00BCCD10, GetStreamingMgr(), ToGlobalIndex(localIndex, moduleId), 4);
}

int __cdecl CStreaming::SetFlag80(int localIndex, int moduleId) {
    return Core::Hook::CallMethod<int>(0x00BCCD10, GetStreamingMgr(), ToGlobalIndex(localIndex, moduleId), 0x80);
}

int __cdecl CStreaming::SetFlag40(int localIndex, int moduleId) {
    return Core::Hook::CallMethod<int>(0x00BCCD10, GetStreamingMgr(), ToGlobalIndex(localIndex, moduleId), 0x40);
}

int __cdecl CStreaming::SetModelNoLongerNeeded(int localIndex, int moduleId) {
    return Core::Hook::CallMethod<int>(0x00BCC860, GetStreamingMgr(), ToGlobalIndex(localIndex, moduleId));
}


int __cdecl CStreaming::Init() {
    Core::Hook::Call<void>(0x00897DE0, reinterpret_cast<void*>(Core::Rebase(0x00832AA0)));

    void* rawAlloc = Core::Hook::Call<void*>(0x004011D0, 0x10);
    if (rawAlloc != nullptr) {
        SRef<void*>(0x011DC440) = Core::Hook::CallMethod<void*>(0x00BDF920, rawAlloc, 0x100);
    } else {
        SRef<void*>(0x011DC440) = nullptr;
    }

    Core::Hook::CallMethod<void>(0x00AC20A0, reinterpret_cast<void*>(Core::Rebase(0x011DC448)));
    Core::Hook::Call<void>(0x00832900);

    const int totalMem = Core::Hook::Call<int>(0x0061C810);
    float ratio = 0.69999999f;
    float overrideRatio = 0.0f;
    if (Core::Hook::CallMethod<int>(0x005AF990, reinterpret_cast<void*>(Core::Rebase(0x011DC498)), &overrideRatio, 1) != 0) {
        ratio = overrideRatio;
    }

    const int budget = static_cast<int>(static_cast<int64_t>(static_cast<double>(totalMem) * static_cast<double>(ratio))) - 0x01000000;
    return Core::Hook::CallMethod<int>(0x00BCBD20, GetStreamingMgr(), budget);
}

int __cdecl CStreaming::Shutdown() {
    Core::Hook::CallMethod<void>(0x00AC1D80, reinterpret_cast<void*>(Core::Rebase(0x011DC448)));
    void* obj = SRef<void*>(0x011DC440);
    if (obj != nullptr) {
        Core::Hook::CallMethod<void>(0x00BDF960, obj);
        Core::Hook::Call<void>(0x005B1C10, obj);
    }
    return Core::Hook::Call<int>(0x008975E0);
}

uint8_t __cdecl CStreaming::GetModelSize(
    int localIndex,
    int moduleId,
    uint32_t* outMainSize,
    uint32_t* outVramSize,
    const int* visitedIndices,
    int numVisited) {
    *outMainSize = 0;
    *outVramSize = 0;
    return GetModelAndDependenciesSize(ToGlobalIndex(localIndex, moduleId), outMainSize, outVramSize, visitedIndices, numVisited);
}


namespace CStreamingAux {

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
    void* camera = reinterpret_cast<void*>(Core::Rebase(0x00F21A6C));
    if (checkFirst != 0) {
        auto* cam1 = Core::Hook::CallMethod<int8_t*>(0x004A10F0, camera);
        if (cam1 != nullptr && static_cast<int>(cam1[0x38F]) == mode) {
            return true;
        }
    }
    if (checkSecond != 0) {
        auto* cam2 = Core::Hook::CallMethod<int8_t*>(0x00C4E4D0, camera);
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
    Core::Hook::CallMethod<void>(0x0088EDE0, reinterpret_cast<void*>(Core::Rebase(0x00F21A68)));
    auto* vp = SRef<uint8_t*>(0x010F47F0);
    Core::Hook::CallMethod<void>(
        0x00AFF0D0,
        reinterpret_cast<void*>(Core::Rebase(0x0168F910)),
        *reinterpret_cast<uint32_t*>(vp + 0x53C));
    auto* cam = Core::Hook::CallMethod<uint8_t*>(0x00C4E4C0, reinterpret_cast<void*>(Core::Rebase(0x00F21A6C)));
    cam[0x1C4] |= 4u;
    return Core::Hook::CallMethod<int>(0x00876F20, cam);
}

int __fastcall FadeOut(void* /*self*/, void* /*edx*/, int duration, uint8_t a2, uint8_t a3) {
    uint32_t color = 0xFF000000u;
    auto* vp = SRef<uint8_t*>(0x010F47F4);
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
    auto* vp = SRef<uint8_t*>(0x010F47F4);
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
    auto* vp = SRef<uint8_t*>(0x010F47F4);
    if (Core::Hook::CallMethod<uint8_t>(0x00973CC0, vp + 0x424) != 0) {
        return 1;
    }
    if (Core::Hook::CallMethod<uint8_t>(0x00973CC0, vp + 0x448) != 0) {
        return 1;
    }
    return 0;
}

bool __cdecl IsFadingWithGrace() {
    if (IsFading() != 0) {
        SRef<int>(0x00F1D8D8) = 15;
        return true;
    }
    int& grace = SRef<int>(0x00F1D8D8);
    if (grace > 0) {
        --grace;
    }
    return grace != 0;
}

float __stdcall CalcDistanceAttenuation(const float* pos, float scale) {
    const auto* cam = Core::Hook::CallMethod<const float*>(
        0x00C4E4C0,
        reinterpret_cast<void*>(Core::Rebase(0x00F21A6C)));

    const float dx = cam[16] - pos[0];
    const float dy = cam[17] - pos[1];
    const float dz = cam[18] - pos[2];
    float dist = std::sqrt(dx * dx + dz * dz + dy * dy);
    if (dist > 50.0f) {
        return 0.0f;
    }

    bool veryClose = false;
    if (dist < 5.0f) {
        dist = 5.0f;
        veryClose = true;
    }

    float atten = (1.0f - (dist - 5.0f) * 0.022222223f) * 0.89999998f;
    if (veryClose) {
        atten *= 0.5f;
    }
    if (scale == -1.0f) {
        scale = 0.5f;
    }
    return atten * scale;
}

void* __cdecl ClearCamByte27C() {
    auto* cam = Core::Hook::CallMethod<uint8_t*>(0x00C4E4C0, reinterpret_cast<void*>(Core::Rebase(0x00F21A6C)));
    auto* inner = *reinterpret_cast<uint8_t**>(cam + 0x110);
    inner[0x27C] = 0;
    return inner;
}

bool __cdecl IsCamFlag1C4Bit1Set() {
    auto* cam = Core::Hook::CallMethod<uint8_t*>(0x00C4E4C0, reinterpret_cast<void*>(Core::Rebase(0x00F21A6C)));
    return (cam[0x1C4] & 2u) != 0u;
}

void InstallHooks() {
    // 0x008331E0, 0x00833280, 0x008332A0: Kural 5 - CCam/CCamera adresleri eksik
    Core::Hook::Install(0x008332F0, &ResetCamHelper);
    Core::Hook::Install(0x00833390, &ClearIntermezzoFlag);
    Core::Hook::Install(0x008333A0, &IsCamModeActive);
    Core::Hook::Install(0x00833400, &IsMode3Active);
    Core::Hook::Install(0x00833420, &TriggerCamUpdate);
    Core::Hook::Install(0x00833460, &FadeOut);
    Core::Hook::Install(0x008334B0, &FadeIn);
    Core::Hook::Install(0x00833500, &IsFading);
    Core::Hook::Install(0x00833540, &IsFadingWithGrace);
    // 0x00833570, 0x008335B0, 0x008335F0: Kural 5 - CCam__GetCamOfType adresi eksik
    Core::Hook::Install(0x00833630, &CalcDistanceAttenuation);
    Core::Hook::Install(0x00833720, &ClearCamByte27C);
    // 0x00833740, 0x00833770, 0x008337A0: Kural 5 - CCamera__GetScriptCam/CutsceneCam/IntermezzoCam adresleri eksik
    Core::Hook::Install(0x008337E0, &IsCamFlag1C4Bit1Set);
}

} // namespace CStreamingAux
