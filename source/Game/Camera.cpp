#include "Game/Camera.h"

#include <cmath>
#include <cstring>

#include "Core/Hook.h"

#include "Core/Vector.h"
#include "Game/Cam.h"
#include "Game/Entity.h"
#include "Game/Ped.h"
#include "Game/PedIntelligence.h"
#include "Game/PlayerInfo.h"
#include "Game/Vehicle.h"

namespace {

template <typename Ret, typename... Args>
inline Ret CallVTable(void* obj, std::size_t index, Args... args) {
    auto** vt = *reinterpret_cast<void***>(obj);
    using Fn = Ret(__thiscall*)(void*, Args...);
    return reinterpret_cast<Fn>(vt[index])(obj, args...);
}

struct CGenericPool {
    uint8_t* m_pObjects;
    int8_t* m_pFlags;
    int32_t m_nSize;
    int32_t m_nElemSize;
};

struct SpatialQueryBox {
    float centerX;
    float centerY;
    float centerZ;
    float pad0C;
    float extX;
    float extY;
    float extZ;
    float pad1C;
    uint8_t pad20[0x30];
    int32_t unk50;
    int32_t unk54;
    int32_t unk58;
    int32_t unk5C;
    int32_t typeMask;
    uint8_t flag64;
    uint8_t pad65[3];
    uint8_t pad68[0x40]; // phIterator internal traversal state (0xAC - 0x08 = 0xA4 bytes)
};
static_assert(sizeof(SpatialQueryBox) == 0xA8, "SpatialQueryBox size mismatch");

#pragma pack(push, 1)
struct CCullZoneEntry {
    int16_t baseX;
    int16_t baseY;
    int16_t vec1X;
    int16_t vec1Y;
    int16_t vec2X;
    int16_t vec2Y;
    int16_t minZ;
    int16_t maxZ;
    int16_t flags;
    uint8_t pad[10];
};
static_assert(sizeof(CCullZoneEntry) == 0x1C, "CCullZoneEntry size mismatch");

struct CMirrorTunnelZoneEntry {
    int16_t baseX;
    int16_t baseY;
    int16_t vec1X;
    int16_t vec1Y;
    int16_t vec2X;
    int16_t vec2Y;
    int16_t minZ;
    int16_t maxZ;
    float unk10;
    uint8_t mirrorX;
    uint8_t mirrorY;
    uint8_t mirrorZ;
    uint8_t flags;
};
static_assert(sizeof(CMirrorTunnelZoneEntry) == 0x18, "CMirrorTunnelZoneEntry size mismatch");
#pragma pack(pop)

inline void* GetCamPool() {
    return *reinterpret_cast<void**>(Core::Rebase(0x01618020));
}

inline uint32_t GetTimeInMs() {
    return *reinterpret_cast<uint32_t*>(Core::Rebase(0x011DDE74));
}

inline int32_t GetEpisodeId() {
    return *reinterpret_cast<int32_t*>(Core::Rebase(0x010F8044));
}

inline bool IsNetworkGame() {
    return Core::Hook::Call<uint8_t>(0x00462F90) != 0;
}

inline int32_t ReadEncryptedInt(const void* enc) {
    return Core::Hook::CallMethod<int32_t>(0x00447370, const_cast<void*>(enc));
}

inline void WriteEncryptedInt(void* enc, int32_t val) {
    Core::Hook::CallMethod<void>(0x00447350, enc, val);
}

inline int32_t& MaxWantedLevelRef() {
    return *reinterpret_cast<int32_t*>(Core::Rebase(0x00F27A14));
}

inline int32_t& MaxChaosLevelRef() {
    return *reinterpret_cast<int32_t*>(Core::Rebase(0x00F27A18));
}

inline int32_t& HighestWantedLevelRef() {
    return *reinterpret_cast<int32_t*>(Core::Rebase(0x0153FA54));
}

inline CEntity*& HighestWantedPedRef() {
    return *reinterpret_cast<CEntity**>(Core::Rebase(0x0153FA58));
}

bool __fastcall Hook_Reset(CCamera* self, void* /*edx*/) {
    return self->Reset();
}

CCam* __fastcall Hook_GetTopActiveCam(const CCamera* self, void* /*edx*/) {
    return self->GetTopActiveCam();
}

bool __fastcall Hook_DestroyCam(CCamera* self, void* /*edx*/, CCam* cam) {
    return self->DestroyCam(cam);
}

CCam* __fastcall Hook_GetScriptCam(const CCamera* self, void* /*edx*/) {
    return self->GetScriptCam();
}

CCam* __fastcall Hook_GetCutsceneCam(const CCamera* self, void* /*edx*/) {
    return self->GetCutsceneCam();
}

CCam* __fastcall Hook_GetAimWeaponCam(const CCamera* self, void* /*edx*/) {
    return self->GetAimWeaponCam();
}

CCam* __fastcall Hook_GetViewportsCam(const CCamera* self, void* /*edx*/) {
    return self->GetViewportsCam();
}

CCam* __fastcall Hook_GetFpsWeaponCam(const CCamera* self, void* /*edx*/) {
    return self->GetFpsWeaponCam();
}

CCam* __fastcall Hook_GetIntermezzoCam(const CCamera* self, void* /*edx*/) {
    return self->GetIntermezzoCam();
}

CCam* __fastcall Hook_GetCinematicCam(const CCamera* self, void* /*edx*/) {
    return self->GetCinematicCam();
}

CCam* __fastcall Hook_GetReplayCam(const CCamera* self, void* /*edx*/) {
    return self->GetReplayCam();
}

CCam* __fastcall Hook_GetDebugCam(const CCamera* self, void* /*edx*/) {
    return self->GetDebugCam();
}

CCam* __fastcall Hook_GetFreeCam(const CCamera* self, void* /*edx*/) {
    return self->GetFreeCam();
}

bool __fastcall Hook_DestroyUnusedCams(CCamera* self, void* /*edx*/, bool onlyUnmarked) {
    return self->DestroyUnusedCams(onlyUnmarked);
}

CCam* __fastcall Hook_CreateCam(
    CCamera* self,
    void* /*edx*/,
    int32_t type,
    uint32_t* outPoolIndex,
    CCam* copyFromCam) {
    return self->CreateCam(type, outPoolIndex, copyFromCam);
}

bool __fastcall Hook_Shutdown(CCamera* self, void* /*edx*/) {
    return self->Shutdown();
}

} // namespace

// ============================================================================
// CCamera
// ============================================================================

// 0x0091F140
bool CCamera::Reset() {
    auto*& viewport = *reinterpret_cast<void**>(Core::Rebase(0x01544BB8));
    if (viewport != nullptr) {
        if (*reinterpret_cast<uint8_t*>(Core::Rebase(0x018A87F6)) != 0) {
            Core::Hook::CallMethod<void>(0x00684C50, viewport, 1);
            viewport = nullptr;
        } else {
            Core::Hook::Call<void>(0x006E1CA0, 0);
            if (viewport != nullptr) {
                CallVTable<void>(viewport, 0, 1);
            }
            viewport = nullptr;
            Core::Hook::Call<void>(0x006E1CA0, 0);
        }
    }

    if (m_pFinalCam != nullptr) {
        CCam* camArray[60]{};
        const int32_t count = Core::Hook::CallMethod<int32_t>(0x009ACB70, m_pFinalCam, camArray);
        auto& flagF2F054 = *reinterpret_cast<uint8_t*>(Core::Rebase(0x00F2F054));
        const uint8_t prevFlag = flagF2F054;
        flagF2F054 = 0u;
        for (int32_t i = count - 1; i >= 0; --i) {
            if (camArray[i] != nullptr) {
                CallVTable<void>(camArray[i], 0, 1);
            }
        }
        flagF2F054 = prevFlag;
        m_pFinalCam = nullptr;
        m_nActiveCamCount = 0;
    }

    return true;
}

// 0x0091F200
CCam* CCamera::GetTopActiveCam() const {
    CCam* camArray[60]{};
    const int32_t count = Core::Hook::CallMethod<int32_t>(0x009ACB70, m_pFinalCam, camArray);
    for (int32_t i = count - 1; i >= 0; --i) {
        if (Core::Hook::CallMethod<uint8_t>(0x009ACB20, camArray[i]) != 0) {
            return camArray[i];
        }
    }
    return nullptr;
}

// 0x0091F250
bool CCamera::DestroyCam(CCam* cam) {
    --m_nActiveCamCount;
    if (cam == m_pGameCam) {
        m_pGameCam = nullptr;
    }
    if (cam != nullptr) {
        CallVTable<void>(cam, 0, 1);
    }
    return true;
}

// 0x0091F280
CCam* CCamera::GetScriptCam() const {
    return (m_pFinalCam != nullptr) ? m_pFinalCam->GetCamOfType(6, 0) : nullptr;
}
// 0x0091F2A0
CCam* CCamera::GetCutsceneCam() const {
    return (m_pFinalCam != nullptr) ? m_pFinalCam->GetCamOfType(15, 0) : nullptr;
}

// 0x0091F2C0
CCam* CCamera::GetAimWeaponCam() const {
    return (m_pFinalCam != nullptr) ? m_pFinalCam->GetCamOfType(9, 0) : nullptr;
}

// 0x0091F2E0
CCam* CCamera::GetViewportsCam() const {
    return (m_pFinalCam != nullptr) ? m_pFinalCam->GetCamOfType(20, 0) : nullptr;
}

// 0x0091F300
CCam* CCamera::GetFpsWeaponCam() const {
    return (m_pFinalCam != nullptr) ? m_pFinalCam->GetCamOfType(27, 0) : nullptr;
}

// 0x0091F320
CCam* CCamera::GetIntermezzoCam() const {
    return (m_pFinalCam != nullptr) ? m_pFinalCam->GetCamOfType(32, 0) : nullptr;
}

// 0x0091F340
CCam* CCamera::GetCinematicCam() const {
    return (m_pFinalCam != nullptr) ? m_pFinalCam->GetCamOfType(22, 0) : nullptr;
}

// 0x0091F360
CCam* CCamera::GetReplayCam() const {
    return (m_pFinalCam != nullptr) ? m_pFinalCam->GetCamOfType(37, 0) : nullptr;
}

// 0x0091F380
CCam* CCamera::GetDebugCam() const {
    return (m_pFinalCam != nullptr) ? m_pFinalCam->GetCamOfType(39, 0) : nullptr;
}

// 0x0091F3A0
CCam* CCamera::GetFreeCam() const {
    CCam* debugCam = GetDebugCam();
    return (debugCam != nullptr) ? debugCam->GetCamOfType(38, 0) : nullptr;
}

// 0x0091F3C0
bool CCamera::DestroyUnusedCams(bool onlyUnmarked) {
    CCam* camArray[60]{};
    if (onlyUnmarked) {
        for (int32_t pass = 0; pass < 2; ++pass) {
            const int32_t count = Core::Hook::CallMethod<int32_t>(0x009ACB70, m_pFinalCam, camArray);
            for (int32_t i = count - 1; i >= 0; --i) {
                auto* camBytes = reinterpret_cast<uint8_t*>(camArray[i]);
                if ((camBytes[0x13C] & 2u) != 0 && camBytes[0x13B] == 0u) {
                    DestroyCam(camArray[i]);
                }
            }
        }
    } else {
        const int32_t count = Core::Hook::CallMethod<int32_t>(0x009ACB70, m_pFinalCam, camArray);
        for (int32_t i = count - 1; i >= 0; --i) {
            auto* camBytes = reinterpret_cast<uint8_t*>(camArray[i]);
            if ((camBytes[0x13C] & 2u) != 0) {
                DestroyCam(camArray[i]);
            }
        }
    }
    return true;
}

// 0x0091F470
void __fastcall CCamera::DestroyAllPooledCams(void* pool) {
    auto* p = static_cast<CGenericPool*>(pool);
    int32_t idx = p->m_nSize;
    while (idx != 0) {
        --idx;
        if (p->m_pFlags[idx] >= 0) {
            void* obj = p->m_pObjects + idx * p->m_nElemSize;
            if (obj != nullptr) {
                CallVTable<void>(obj, 0, 1);
            }
        }
    }
}

// 0x0091F510
CCam* CCamera::CreateCam(int32_t type, uint32_t* outPoolIndex, CCam* copyFromCam) {
    if (m_nActiveCamCount >= 60) {
        DestroyUnusedCams(true);
        if (m_nActiveCamCount >= 60) {
            return nullptr;
        }
    }

    static constexpr uintptr_t kCamCtors[42] = {
        0x00C94040, 0x00BDC9A0, 0x009DD0B0, 0x00C3EF20, 0x00C93FD0, 0x0092C030,
        0x00C93E70, 0x008746B0, 0x0091F100, 0x00BD8F20, 0x00C93940, 0x00C93350,
        0x00C401A0, 0x00C932E0, 0x00C926B0, 0x00C280D0, 0x00C92290, 0x00C919C0,
        0x00C91940, 0x00C918D0, 0x00C91860, 0x00C917F0, 0x00C3D790, 0x00C91750,
        0x00C4B5C0, 0x00C8FE70, 0x00C8F050, 0x00C3C350, 0x00C8EF80, 0x00C8EDB0,
        0x00C8ECA0, 0x00C8E050, 0x00BE5FF0, 0x00C8DEF0, 0x00C8DB00, 0x009E5550,
        0x00C8CB60, 0x00B31750, 0x00C8BBA0, 0x00C8B370, 0x00C8B4F0, 0x00C8B1B0,
    };

    void* camPool = GetCamPool();
    CCam* cam = nullptr;
    if (type >= 0 && type <= 41) {
        void* mem = Core::Hook::CallMethod<void*>(0x0096D520, camPool);
        if (mem != nullptr) {
            cam = Core::Hook::CallMethod<CCam*>(kCamCtors[type], mem);
        } else if (type != 7) {
            return nullptr;
        }
        if (type == 7) {
            m_pGameCam = cam;
        }
    }

    if (cam != nullptr) {
        if (outPoolIndex != nullptr) {
            *outPoolIndex = Core::Hook::CallMethod<uint32_t>(0x0088F5D0, camPool, cam);
        }
        if (copyFromCam != nullptr) {
            Core::Hook::CallMethod<void>(0x009AD6B0, copyFromCam, cam);
            *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(cam) + 0x114) =
                *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(copyFromCam) + 0x114);
        }
        ++m_nActiveCamCount;
    }

    return cam;
}

// 0x0091FB40
bool CCamera::Shutdown() {
    CCam* camArray[60]{};
    const int32_t count = Core::Hook::CallMethod<int32_t>(0x009ACB70, m_pFinalCam, camArray);
    for (int32_t i = count - 1; i >= 0; --i) {
        Core::Hook::CallMethod<void>(0x009AC930, camArray[i]);
    }
    DestroyUnusedCams(false);
    DestroyAllPooledCams(GetCamPool());
    m_nActiveCamCount = 0;
    m_pFinalCam = nullptr;
    return true;
}

// ============================================================================
// CCameraAux (neighbor TU functions in 0x0091EDB0..0x0092201C)
// ============================================================================

namespace CCameraAux {

// 0x0091EDB0
void __fastcall Sub_91EDB0(uint8_t* self, void* /*edx*/) {
    auto* node = *reinterpret_cast<uint32_t**>(self + 0x3018);
    while (node != nullptr) {
        auto* next = reinterpret_cast<uint32_t*>(node[0]);
        if (node[4] == 0u) {
            Core::Hook::CallMethod<void>(0x0091D240, self, node, self + 0x3014);
        }
        node = next;
    }

    auto& scanSeq = *reinterpret_cast<uint16_t*>(Core::Rebase(0x011A7110));
    if (scanSeq == 0xFFFFu) {
        Core::Hook::Call<void>(0x008177D0);
        scanSeq = 1u;
    } else {
        ++scanSeq;
    }

    void* critSec = reinterpret_cast<void*>(Core::Rebase(0x019AA06C));
    Core::Hook::CallMethod<void>(0x005BC260, critSec);

    alignas(16) SpatialQueryBox queryBox{};
    queryBox.unk50 = 0;
    queryBox.unk54 = -1;
    queryBox.unk58 = 0;
    queryBox.unk5C = -1;
    queryBox.typeMask = 7;
    queryBox.flag64 = 0u;
    queryBox.centerX = *reinterpret_cast<float*>(Core::Rebase(0x011DC4E0));
    queryBox.centerY = *reinterpret_cast<float*>(Core::Rebase(0x011DC4E4));
    queryBox.centerZ = *reinterpret_cast<float*>(Core::Rebase(0x011DC4E8));
    const float radius = *reinterpret_cast<float*>(Core::Rebase(0x00D50978));
    queryBox.extX = radius;
    queryBox.extY = radius;
    queryBox.extZ = radius;

    uint8_t* phWorld = *reinterpret_cast<uint8_t**>(Core::Rebase(0x01666880));
    uint8_t* foundEntities[128]{};
    int32_t foundCount = 0;

    for (uint16_t idx = Core::Hook::CallMethod<uint16_t>(0x006A60C0, phWorld, &queryBox);
         idx != 0xFFFFu && foundCount < 128;
         idx = Core::Hook::CallMethod<uint16_t>(0x006A6120, phWorld, &queryBox)) {
        auto* instTable = *reinterpret_cast<uint32_t**>(phWorld + 0x70);
        const uint32_t inst = instTable[2u * idx + 1u] & 0xFFFFFFF0u;
        auto* entity = Core::Hook::Call<uint8_t*>(0x00A72220, inst);
        if (entity == nullptr) {
            continue;
        }
        const int16_t modelIdx = *reinterpret_cast<int16_t*>(entity + 0x2E);
        if (modelIdx <= -1) {
            continue;
        }

        void** modelInfoPtrs = reinterpret_cast<void**>(Core::Rebase(0x015F73B0));
        void* mi = modelInfoPtrs[modelIdx];
        const int32_t numEffects = Core::Hook::CallMethod<int32_t>(0x0098EA60, mi);
        for (int32_t k = 0; k < numEffects; ++k) {
            void* effect = Core::Hook::CallMethod<void*>(0x0098EAA0, mi, k);
            if (CallVTable<uint8_t>(effect, 1) == 12u) {
                *reinterpret_cast<uint32_t*>(entity + 0x3C) = scanSeq;
                bool isType18 = false;
                if ((*reinterpret_cast<uint32_t*>(entity + 0x28) & 0x3C0u) == 0x100u) {
                    void* instObj = *reinterpret_cast<void**>(entity + 0x38);
                    if (instObj != nullptr) {
                        isType18 = (CallVTable<int32_t>(instObj, 1) == 18);
                    }
                }
                if ((*reinterpret_cast<uint32_t*>(entity + 0x24) & 0x10000000u) == 0u && !isType18) {
                    foundEntities[foundCount++] = entity;
                }
                break;
            }
        }
    }

    for (int32_t i = 0; i < foundCount; ++i) {
        Core::Hook::CallMethod<void>(0x0091DF70, self, foundEntities[i]);
    }

    node = *reinterpret_cast<uint32_t**>(self + 0x3018);
    while (node != nullptr) {
        auto* next = reinterpret_cast<uint32_t*>(node[0]);
        if (*reinterpret_cast<uint32_t*>(node[4] + 0x3C) != scanSeq) {
            Core::Hook::CallMethod<void>(0x0091D240, self, node, self + 0x3014);
        }
        node = next;
    }

    Core::Hook::CallMethod<void>(0x0091DD40, self);
    Core::Hook::CallMethod<void>(0x005BC290, critSec);
}

// 0x0091F080
int32_t __fastcall Sub_91F080(void* self, void* /*edx*/, uint8_t* a1) {
    if (IsNetworkGame()) {
        return 0;
    }

    const int32_t key = a1[0x4D];
    const auto* indexTable = reinterpret_cast<const int32_t*>(Core::Rebase(0x013D9240));
    const int32_t* entryTable = reinterpret_cast<const int32_t*>(Core::Rebase(0x013D3638));
    const int32_t maxEntries = *reinterpret_cast<const int32_t*>(Core::Rebase(0x013D3634));

    int32_t idx = indexTable[2 * key];
    int32_t sum = 0;
    const int32_t* entry = &entryTable[17 * idx];
    while (*entry == key && idx < maxEntries) {
        ++idx;
        sum += Core::Hook::CallMethod<int32_t>(0x0091E730, self, entry, a1);
        entry = &entryTable[17 * idx];
    }
    return sum;
}

// 0x0091FBD0
void __fastcall RenderPhase_ReleaseTargets(uint8_t* self, void* /*edx*/) {
    uint8_t* slot = self + 0x890;
    for (int32_t i = 0; i < 4; ++i) {
        auto* obj0 = *reinterpret_cast<uint8_t**>(slot);
        if (obj0 != nullptr && slot[4] != 0u) {
            const uint16_t refs = *reinterpret_cast<uint16_t*>(obj0 + 0x0A);
            if (refs != 0u) {
                const uint16_t newRefs = static_cast<uint16_t>(refs - 1u);
                const uint8_t type = obj0[8];
                *reinterpret_cast<uint16_t*>(obj0 + 0x0A) = newRefs;
                if (newRefs == 0u && (type == 2u || type == 4u)) {
                    CallVTable<void>(obj0, 0, 1);
                }
            }
            *reinterpret_cast<uint32_t*>(slot) = 0u;
            slot[4] = 0u;
        }

        auto* obj1 = *reinterpret_cast<uint8_t**>(slot + 8);
        if (obj1 != nullptr && slot[12] != 0u) {
            const uint16_t refs = *reinterpret_cast<uint16_t*>(obj1 + 0x0A);
            if (refs != 0u) {
                const uint16_t newRefs = static_cast<uint16_t>(refs - 1u);
                const uint8_t type = obj1[8];
                *reinterpret_cast<uint16_t*>(obj1 + 0x0A) = newRefs;
                if (newRefs == 0u && (type == 2u || type == 4u)) {
                    CallVTable<void>(obj1, 0, 1);
                }
            }
            *reinterpret_cast<uint32_t*>(slot + 8) = 0u;
            slot[12] = 0u;
        }
        slot += 0x10;
    }
}

// 0x0091FC80
int32_t __fastcall RenderPhase_SetTargetA(uint8_t* self, void* /*edx*/, int32_t index, uint32_t target) {
    const int32_t offset = 16 * (index + 137);
    *reinterpret_cast<uint32_t*>(self + offset) = target;
    return offset;
}

// 0x0091FCA0
int32_t __fastcall RenderPhase_SetTargetB(uint8_t* self, void* /*edx*/, int32_t index, uint32_t target) {
    const int32_t offset = 16 * index;
    *reinterpret_cast<uint32_t*>(self + 0x898 + offset) = target;
    return offset;
}

// 0x0091FCC0
void __fastcall RenderPhase_SetupViewport(uint8_t* self, void* /*edx*/, uint8_t* viewport) {
    *reinterpret_cast<uint32_t*>(self + 0x10) = *reinterpret_cast<uint32_t*>(viewport + 0x538);
    Core::Hook::CallMethod<void>(0x00443250, self + 0xB0, viewport + 0x10);
    Core::Hook::CallMethod<void>(0x00443250, self + 0x4A0, viewport + 0x10);

    const bool hasTargets = (*reinterpret_cast<uint32_t*>(self + 0x890) != 0u) ||
                            (*reinterpret_cast<uint32_t*>(self + 0x8A0) != 0u) ||
                            (*reinterpret_cast<uint32_t*>(self + 0x8B0) != 0u) ||
                            (*reinterpret_cast<uint32_t*>(self + 0x8C0) != 0u);

    if (CallVTable<uint8_t>(self, 6) != 0u && hasTargets) {
        Core::Hook::CallMethod<void>(0x0062E270, self + 0xB0, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f);
    }

    self[0x1D] = static_cast<uint8_t>((viewport[0x558] >> 2) & 1u);
    if (CallVTable<uint8_t>(self, 12) != 0u) {
        auto* mat = CallVTable<uint32_t*>(self, 11);
        *reinterpret_cast<uint32_t*>(viewport + 0x550) = mat[12];
        *reinterpret_cast<uint32_t*>(viewport + 0x548) = mat[14];
        Core::Hook::Call<void>(0x00B288D0, mat[12], mat[14]);
    }
}

// 0x0091FDB0
int32_t __fastcall RenderPhase_Execute(uint8_t* self, void* /*edx*/) {
    auto*& curPhase = *reinterpret_cast<uint8_t**>(Core::Rebase(0x015349DC));
    curPhase = self;
    const int32_t res = CallVTable<int32_t>(self, 3);
    curPhase = nullptr;
    return res;
}

// 0x0091FDD0
void __fastcall RenderPhase_ResetUnk8DC(uint8_t* self, void* /*edx*/) {
    Core::Hook::CallMethod<void>(0x00B367C0, self + 0x8DC);
    *reinterpret_cast<int32_t*>(self + 0x8DC) = -1;
}

// 0x0091FDF0
int32_t __fastcall RenderPhase_GetState(const uint8_t* self, void* /*edx*/) {
    const int32_t bit = ((*reinterpret_cast<const uint32_t*>(self + 0x8E8) >> 9) & 1u) != 0u ? 1 : 0;
    return (self[0x1D] != 0u) ? (bit + 1) : (2 - bit);
}

// 0x0091FF40
void __fastcall RenderPhase_ClearTargets(uint8_t* self, void* /*edx*/) {
    for (int32_t i = 0; i < 4; ++i) {
        RenderPhase_SetTargetA(self, nullptr, i, 0u);
        RenderPhase_SetTargetB(self, nullptr, i, 0u);
    }
}

// 0x0091FF60
int32_t __fastcall RenderPhase_ReflectPlane(uint8_t* self, void* /*edx*/, const float* plane) {
    const auto* f = reinterpret_cast<const float*>(self);
    const float px = plane[0];
    const float py = plane[1];
    const float pz = plane[2];
    const float pw = plane[3];

    const float u0 = f[64];
    const float u1 = f[65];
    const float u2 = f[66];
    const float f0 = f[68];
    const float f1 = f[69];
    const float f2 = f[70];
    const float p0 = f[72];
    const float p1 = f[73];
    const float p2 = f[74];

    const float dist = ((p1 * py + p2 * pz) + p0 * px - pw) * 2.0f;
    const float rp0 = p0 - px * dist;
    const float rp1 = p1 - py * dist;
    const float rp2 = p2 - pz * dist;

    const float dotU = ((u1 * py + u2 * pz) + u0 * px) * 2.0f;
    const float ru0 = u0 - px * dotU;
    const float ru1 = u1 - py * dotU;
    const float ru2 = u2 - pz * dotU;

    const float dotF = ((f1 * py + f2 * pz) + f0 * px) * 2.0f;
    const float rf0 = f0 - px * dotF;
    const float rf1 = f1 - py * dotF;
    const float rf2 = f2 - pz * dotF;

    alignas(16) float outMat[16]{};
    outMat[0] = -(rf1 * ru2 - rf2 * ru1);
    outMat[1] = -(rf2 * ru0 - rf0 * ru2);
    outMat[2] = -(ru1 * rf0 - rf1 * ru0);
    outMat[4] = ru0;
    outMat[5] = ru1;
    outMat[6] = ru2;
    outMat[8] = rf0;
    outMat[9] = rf1;
    outMat[10] = rf2;
    outMat[12] = rp0;
    outMat[13] = rp1;
    outMat[14] = rp2;

    return Core::Hook::CallMethod<int32_t>(0x0062EAB0, self + 0xB0, outMat);
}

// 0x00920550
uint8_t* __fastcall RenderPhase_ScalarDtor(uint8_t* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00920510, self);
    if ((flags & 1u) != 0u) {
        Core::Hook::Call<void>(0x005B1C10, self);
    }
    return self;
}

// 0x00920570
int32_t CullZones_Init() {
    *reinterpret_cast<int32_t*>(Core::Rebase(0x015349E0)) = 0;
    *reinterpret_cast<int32_t*>(Core::Rebase(0x015349E8)) = 0;
    *reinterpret_cast<int32_t*>(Core::Rebase(0x015350B0)) = 0;
    return 0;
}

// 0x00920590
int32_t __fastcall CullZone_GetBounds(const int16_t* zone, void* /*edx*/, float* outMin, float* outMax) {
    const int32_t min1x = (zone[2] < 0) ? zone[2] : 0;
    const int32_t min2x = (zone[4] < 0) ? zone[4] : 0;
    outMin[0] = static_cast<float>(min1x + min2x + zone[0]);

    const int32_t max1x = (zone[2] > 0) ? zone[2] : 0;
    const int32_t max2x = (zone[4] > 0) ? zone[4] : 0;
    outMax[0] = static_cast<float>(max1x + max2x + zone[0]);

    const int32_t min1y = (zone[3] < 0) ? zone[3] : 0;
    const int32_t min2y = (zone[5] < 0) ? zone[5] : 0;
    outMin[1] = static_cast<float>(min1y + min2y + zone[1]);

    const int32_t max1y = (zone[3] > 0) ? zone[3] : 0;
    const int32_t max2y = (zone[5] > 0) ? zone[5] : 0;
    outMax[1] = static_cast<float>(max1y + max2y + zone[1]);

    outMin[2] = static_cast<float>(zone[6]);
    outMax[2] = static_cast<float>(zone[7]);
    return zone[6];
}

// 0x00920680
bool __fastcall CullZone_IsPointInside(const int16_t* zone, void* /*edx*/, const float* point) {
    const float z = point[2];
    if (z <= static_cast<float>(zone[6]) || static_cast<float>(zone[7]) <= z) {
        return false;
    }

    const float dx = point[0] - static_cast<float>(zone[0]);
    const float dy = point[1] - static_cast<float>(zone[1]);

    const float p1 = static_cast<float>(zone[3]) * dy + static_cast<float>(zone[2]) * dx;
    if (p1 < 0.0f || static_cast<float>(zone[3] * zone[3] + zone[2] * zone[2]) < p1) {
        return false;
    }

    const float p2 = static_cast<float>(zone[4]) * dx + static_cast<float>(zone[5]) * dy;
    return p2 >= 0.0f && static_cast<float>(zone[5] * zone[5] + zone[4] * zone[4]) >= p2;
}

// 0x00920760
int32_t CullZones_FindAttributesForCoors(const float* pos) {
    auto* node = *reinterpret_cast<uint8_t**>(Core::Rebase(0x015350BC));
    int32_t attrs = 0;
    while (node != nullptr) {
        if (CullZone_IsPointInside(reinterpret_cast<const int16_t*>(node + 8), nullptr, pos)) {
            attrs |= *reinterpret_cast<const int16_t*>(node + 0x18);
        }
        node = *reinterpret_cast<uint8_t**>(node);
    }
    return attrs;
}

// 0x009207A0
int32_t CullZones_AddCullZone(
    const float* pos,
    float x1,
    float y1,
    float z1,
    float x2,
    float y2,
    float z2,
    int16_t flags) {
    const uint16_t masked = static_cast<uint16_t>(flags) & 0xF77Fu;
    int32_t byteOffset = 0;
    if (masked != 0u) {
        auto& count = *reinterpret_cast<int32_t*>(Core::Rebase(0x015349E0));
        auto* entries = reinterpret_cast<CCullZoneEntry*>(Core::Rebase(0x015350D0));
        CCullZoneEntry& e = entries[count];
        e.baseX = static_cast<int16_t>(static_cast<int32_t>((pos[0] - x1) - x2));
        e.baseY = static_cast<int16_t>(static_cast<int32_t>((pos[1] - y1) - y2));
        e.vec1X = static_cast<int16_t>(static_cast<int32_t>(x1 * 2.0f));
        e.vec1Y = static_cast<int16_t>(static_cast<int32_t>(y1 * 2.0f));
        e.minZ = static_cast<int16_t>(static_cast<int32_t>(z1));
        e.vec2X = static_cast<int16_t>(static_cast<int32_t>(x2 * 2.0f));
        e.vec2Y = static_cast<int16_t>(static_cast<int32_t>(y2 * 2.0f));
        e.maxZ = static_cast<int16_t>(static_cast<int32_t>(z2));
        e.flags = static_cast<int16_t>(masked);
        byteOffset = count * static_cast<int32_t>(sizeof(CCullZoneEntry));
        ++count;
    }
    return byteOffset;
}

// 0x00920890
uint32_t CullZones_AddMirrorOrTunnelZone(
    const float* pos,
    float x1,
    float y1,
    float z1,
    float x2,
    float y2,
    float z2,
    uint8_t flags,
    float unkFloat,
    float mx,
    float my,
    float mz) {
    auto& count = *reinterpret_cast<int32_t*>(Core::Rebase(0x015349E4));
    auto* entries = reinterpret_cast<CMirrorTunnelZoneEntry*>(Core::Rebase(0x015349F0));
    CMirrorTunnelZoneEntry& e = entries[count];
    e.baseX = static_cast<int16_t>(static_cast<int32_t>((pos[0] - x1) - x2));
    e.baseY = static_cast<int16_t>(static_cast<int32_t>((pos[1] - y1) - y2));
    e.vec1X = static_cast<int16_t>(static_cast<int32_t>(x1 * 2.0f));
    e.vec1Y = static_cast<int16_t>(static_cast<int32_t>(y1 * 2.0f));
    e.minZ = static_cast<int16_t>(static_cast<int32_t>(z1));
    e.vec2X = static_cast<int16_t>(static_cast<int32_t>(x2 * 2.0f));
    e.vec2Y = static_cast<int16_t>(static_cast<int32_t>(y2 * 2.0f));
    e.maxZ = static_cast<int16_t>(static_cast<int32_t>(z2));
    e.flags = flags;
    e.unk10 = unkFloat;
    e.mirrorX = static_cast<uint8_t>(static_cast<int32_t>(mx * 100.0f));
    e.mirrorY = static_cast<uint8_t>(static_cast<int32_t>(my * 100.0f));
    e.mirrorZ = static_cast<uint8_t>(static_cast<int32_t>(mz * 100.0f));
    const uint32_t byteOffset = static_cast<uint32_t>(count) * sizeof(CMirrorTunnelZoneEntry);
    ++count;
    return byteOffset;
}

// 0x009209B0
bool CullZones_CamNoRain() {
    return (*reinterpret_cast<uint32_t*>(Core::Rebase(0x015349E8)) & 0x10u) != 0u;
}

// 0x009209C0
bool CullZones_PlayerNoRain() {
    return (*reinterpret_cast<uint32_t*>(Core::Rebase(0x015349E8)) & 8u) != 0u;
}

// 0x00920CA0
int32_t __fastcall Wanted_Dtor(uint8_t* self, void* /*edx*/) {
    *reinterpret_cast<uint32_t*>(self + 0x390) = 0u;
    Core::Hook::CallMethod<void>(0x004475F0, self + 0x388);
    return Core::Hook::CallMethod<int32_t>(0x004475F0, self + 0x384);
}

// 0x00920CD0
CPed* __fastcall Wanted_SetPed(uint8_t* self, void* /*edx*/, CPed* ped) {
    *reinterpret_cast<CPed**>(self + 0x390) = ped;
    return ped;
}

// 0x00920CE0
bool __fastcall Wanted_IsTimeSinceLastSeenOver1s(const uint8_t* self, void* /*edx*/) {
    return *reinterpret_cast<const uint32_t*>(self + 0x50) > 0x3E8u;
}

// 0x00920CF0
int32_t __fastcall Wanted_ResetSearchTimers(uint8_t* self, void* /*edx*/) {
    self[0x5B] &= static_cast<uint8_t>(~2u);
    *reinterpret_cast<uint32_t*>(self + 0x18) = 0u;
    *reinterpret_cast<uint32_t*>(self + 0x04) = 0u;
    *reinterpret_cast<uint32_t*>(self + 0x6C) = 0u;
    return 0;
}

// 0x00920D00
int32_t Wanted_SetMaximumWantedLevel(int32_t level) {
    static constexpr int32_t kChaosByMaxLevel[7] = {0, 115, 365, 875, 1800, 3500, 6900};
    if (level >= 0 && level <= 6) {
        MaxWantedLevelRef() = level;
        MaxChaosLevelRef() = kChaosByMaxLevel[level];
    }
    return level;
}

// 0x00920DC0
int32_t __fastcall Wanted_Sub_920DC0(const uint8_t* self, void* /*edx*/, int32_t a2) {
    if ((self[0x5A] & 7u) != 0u) {
        return 0;
    }
    if (IsNetworkGame()) {
        return (a2 >= 4) ? 1 : 0;
    }
    if (a2 >= 5) {
        return 2;
    }
    return (a2 >= 3) ? 1 : 0;
}

// 0x00920E00
int32_t Wanted_CountCopsInSphere(const void* pos, float radius) {
    uint8_t scanner[0x30]{};
    Core::Hook::CallMethod<void>(0x009E9090, scanner, 67, 0, pos, radius);
    uint8_t* ent = Core::Hook::CallMethod<uint8_t*>(0x009E9340, scanner);
    int32_t count = 0;

    while (ent != nullptr) {
        const uint32_t type = *reinterpret_cast<uint32_t*>(ent + 0x28) & 0x3C0u;
        if (type == 0x80u) {
            if ((ent[0xF6F] & 0x20u) != 0u && CallVTable<uint8_t>(ent, 81) != 0u) {
                ++count;
            }
        } else {
            void* pedTypePtr = CallVTable<void*>(ent, 52);
            bool counted = false;
            if (*reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(pedTypePtr) + 0x12C) == 2) {
                if (type != 0xC0u) {
                    ++count;
                    counted = true;
                } else {
                    const uint32_t deathState = *reinterpret_cast<uint32_t*>(ent + 0xA84);
                    if ((ent[0x210] == 0u || (deathState != 1u && deathState != 2u)) &&
                        *reinterpret_cast<uint32_t*>(ent + 0x224) != 0u) {
                        ++count;
                        counted = true;
                    }
                }
            }
            if (!counted &&
                IsNetworkGame() &&
                type == 0xC0u &&
                CallVTable<uint8_t>(ent, 74) != 0u &&
                ent[0x211] == 0u &&
                ent[0xEA7] != 0u) {
                ++count;
            }
        }
        ent = Core::Hook::CallMethod<uint8_t*>(0x009E9340, scanner);
    }
    return count;
}

// 0x00920F20
void __fastcall Wanted_ClearCrimes(uint8_t* self, void* /*edx*/) {
    uint8_t* entry = self + 0x80;
    for (int32_t i = 0; i < 16; ++i) {
        *reinterpret_cast<uint32_t*>(entry + 0) = 0u;
        *reinterpret_cast<uint32_t*>(entry + 4) = 0u;
        entry += 0x30;
    }
}

// 0x00920F40
int32_t __fastcall Wanted_TriggerPoliceSpotSpeech(uint8_t* self, void* /*edx*/) {
    CPed* ped = *reinterpret_cast<CPed**>(self + 0x390);
    int32_t res = CallVTable<uint8_t>(ped, 74);
    if (res == 0) {
        return res;
    }

    CPed* curPed = *reinterpret_cast<CPed**>(self + 0x390);
    if ((curPed->m_nPedFlags2 & 4u) == 0u || curPed->m_pMyVehicle == nullptr) {
        return reinterpret_cast<int32_t>(curPed);
    }

    CVehicle* veh = curPed->m_pMyVehicle;
    for (int32_t seat = 0; seat <= 3; ++seat) {
        CPed* passenger = veh->GetPassenger(seat);
        if (passenger != nullptr && passenger != *reinterpret_cast<CPed**>(self + 0x390)) {
            auto* passBytes = reinterpret_cast<uint8_t*>(passenger);
            if (*reinterpret_cast<uint32_t*>(passBytes + 0x644) + 10000u <= GetTimeInMs()) {
                res = Core::Hook::CallMethod<uint8_t>(
                    0x00A5AA70,
                    passBytes + 0x580,
                    "CAR_SPOT_POLICE",
                    0,
                    0,
                    0,
                    -1,
                    0,
                    0,
                    1.0f,
                    0,
                    0);
                if (res != 0) {
                    break;
                }
            }
        }
    }
    return res;
}

// 0x00920FF0
int32_t __fastcall Wanted_GetWantedLevel(const uint8_t* self, void* /*edx*/) {
    return ReadEncryptedInt(self + 0x384);
}

// 0x00921000
void __fastcall Wanted_SetWantedLevelRaw(uint8_t* self, void* /*edx*/, int32_t level) {
    WriteEncryptedInt(self + 0x384, level);
}

// 0x00921010
uint8_t* __fastcall Wanted_Ctor(uint8_t* self, void* /*edx*/) {
    Core::Hook::CallMethod<void>(0x00447290, self + 0x384);
    Core::Hook::CallMethod<void>(0x00447290, self + 0x388);
    self[0x5B] &= static_cast<uint8_t>(~1u);
    *reinterpret_cast<uint32_t*>(self + 0x390) = 0u;
    *reinterpret_cast<float*>(self + 0x48) = 0.0f;
    *reinterpret_cast<float*>(self + 0x44) = 0.0f;
    *reinterpret_cast<float*>(self + 0x40) = 0.0f;
    return self;
}

// 0x00921170
int32_t __fastcall Wanted_CheckHeliOrSwat(uint8_t* self, void* /*edx*/, uint8_t* veh) {
    int32_t level = ReadEncryptedInt(self + 0x384);
    if (level == 0) {
        return 0;
    }

    if (*reinterpret_cast<uint32_t*>(self + 0x50) < 0x7D0u) {
        veh[0xF6C] |= 0x20u;
    }
    if ((veh[0xF6C] & 0x20u) != 0u && level > 2) {
        level = Core::Hook::Call<uint8_t>(0x00803E00);
        if (level == 0) {
            return Core::Hook::CallMethod<int32_t>(0x00A46890, reinterpret_cast<void*>(Core::Rebase(0x0165D340)), veh);
        }
    }
    return level;
}

// 0x009211C0
void Wanted_UpdateHighestWantedPed() {
    if (HighestWantedPedRef() != nullptr) {
        HighestWantedPedRef()->CleanUpOldReference(&HighestWantedPedRef());
    }

    auto* playerWanted = Core::Hook::Call<uint8_t*>(0x00817FD0);
    HighestWantedLevelRef() = ReadEncryptedInt(playerWanted + 0x384);
    CPed* playerPed = CPlayerInfo::FindPlayerPed(0);
    HighestWantedPedRef() = playerPed;

    const auto* playerMat = CPlayerInfo::FindPlayerPed(0)->m_pMatrix;
    const float px = playerMat->pos.x;
    const float py = playerMat->pos.y;
    const float pz = playerMat->pos.z;

    CGenericPool* pedPool = *reinterpret_cast<CGenericPool**>(Core::Rebase(0x018A82AC));
    int32_t idx = pedPool->m_nSize;
    while (idx != 0) {
        --idx;
        if (pedPool->m_pFlags[idx] < 0) {
            continue;
        }
        uint8_t* ped = pedPool->m_pObjects + idx * pedPool->m_nElemSize;
        if (ped == nullptr || ped[0x219] == 0u || ped[0x211] != 0u) {
            continue;
        }

        const auto* mat = *reinterpret_cast<const float* const*>(ped + 0x20);
        const float dx = mat[12] - px;
        const float dy = mat[13] - py;
        const float dz = mat[14] - pz;
        if ((dz * dz + dy * dy) + dx * dx < 1600.0f) {
            uint8_t* pInfo = *reinterpret_cast<uint8_t**>(ped + 0x228);
            uint8_t* wanted = (pInfo != nullptr) ? (pInfo + 0x60) : nullptr;
            const int32_t wLevel = ReadEncryptedInt(wanted + 0x384);
            if (wLevel > HighestWantedLevelRef()) {
                HighestWantedLevelRef() = wLevel;
                HighestWantedPedRef() = reinterpret_cast<CEntity*>(ped);
            }
        }
    }

    HighestWantedPedRef()->RegisterReference(&HighestWantedPedRef());
}

// 0x00921320
uint32_t* __fastcall Wanted_ActivateMinimumWanted(uint8_t* self, void* /*edx*/) {
    auto* level = reinterpret_cast<uint32_t*>(ReadEncryptedInt(self + 0x384));
    if (level == nullptr && *reinterpret_cast<uint32_t*>(self + 0x6C) == 0u) {
        *reinterpret_cast<uint32_t*>(self + 0x6C) = 1u;
        *reinterpret_cast<uint32_t*>(self + 0x04) = 115u;
        const uint32_t now = GetTimeInMs();
        *reinterpret_cast<uint32_t*>(self + 0x18) = now;
        level = reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(now));
    }
    return level;
}

// 0x00921350
bool __fastcall Wanted_ReportCrimeNow(
    uint8_t* self,
    void* /*edx*/,
    int32_t crimeType,
    int32_t crimeEntity,
    const float* coors4,
    uint8_t bFlagA0,
    uint8_t bFlagA1) {
    for (int32_t i = 0; i < 16; ++i) {
        uint8_t* entry = self + 0x80 + i * 0x30;
        if (*reinterpret_cast<int32_t*>(entry + 0) == crimeType &&
            *reinterpret_cast<int32_t*>(entry + 4) == crimeEntity) {
            if (entry[0x20] != 0u) {
                return true;
            }
            if (bFlagA0 != 0u) {
                entry[0x20] = bFlagA0;
            }
            return false;
        }
    }

    int32_t freeIdx = 0;
    while (freeIdx < 16) {
        if (*reinterpret_cast<int32_t*>(self + 0x80 + freeIdx * 0x30) == 0) {
            break;
        }
        if (*reinterpret_cast<int32_t*>(self + 0xB0 + freeIdx * 0x30) == 0) {
            ++freeIdx;
            break;
        }
        if (*reinterpret_cast<int32_t*>(self + 0xE0 + freeIdx * 0x30) == 0) {
            freeIdx += 2;
            break;
        }
        if (*reinterpret_cast<int32_t*>(self + 0x110 + freeIdx * 0x30) == 0) {
            freeIdx += 3;
            break;
        }
        freeIdx += 4;
    }

    if (freeIdx < 16) {
        uint8_t* entry = self + 0x80 + freeIdx * 0x30;
        *reinterpret_cast<int32_t*>(entry + 0x00) = crimeType;
        *reinterpret_cast<int32_t*>(entry + 0x04) = crimeEntity;
        auto* posDst = reinterpret_cast<float*>(entry + 0x10);
        posDst[0] = coors4[0];
        posDst[1] = coors4[1];
        posDst[2] = coors4[2];
        posDst[3] = coors4[3];
        *reinterpret_cast<uint32_t*>(entry + 0x08) = GetTimeInMs();
        entry[0x20] = bFlagA0;
        entry[0x21] = bFlagA1;
    }
    return false;
}

// 0x00921460
int32_t __fastcall Wanted_UpdateCops(uint8_t* self, void* /*edx*/) {
    CGenericPool* pedPool = *reinterpret_cast<CGenericPool**>(Core::Rebase(0x018A82AC));
    const int32_t poolSize = pedPool->m_nSize;
    int32_t onFootCopCount = 0;

    for (int32_t i = poolSize - 1; i >= 0; --i) {
        if (pedPool->m_pFlags[i] < 0) {
            continue;
        }
        uint8_t* ped = pedPool->m_pObjects + i * pedPool->m_nElemSize;
        if (ped == nullptr || ped[0xA70] == 2u) {
            continue;
        }
        uint8_t* pedTypePtr = *reinterpret_cast<uint8_t**>(ped + 0x21C);
        if (*reinterpret_cast<int32_t*>(pedTypePtr + 0x12C) != 2) {
            continue;
        }
        if ((ped[0x26C] & 4u) == 0u || *reinterpret_cast<void**>(ped + 0xB40) == nullptr) {
            if (ped[0x211] == 0u) {
                ++onFootCopCount;
            }
        }
    }

    int32_t idx = poolSize;
    while (idx != 0) {
        --idx;
        if (pedPool->m_pFlags[idx] < 0) {
            continue;
        }
        uint8_t* pedBytes = pedPool->m_pObjects + idx * pedPool->m_nElemSize;
        if (pedBytes == nullptr || pedBytes[0xA70] == 2u) {
            continue;
        }
        uint8_t* pedTypePtr = *reinterpret_cast<uint8_t**>(pedBytes + 0x21C);
        if (*reinterpret_cast<int32_t*>(pedTypePtr + 0x12C) != 2) {
            continue;
        }

        auto* ped = reinterpret_cast<CPed*>(pedBytes);
        const int32_t wantedLevel = ReadEncryptedInt(self + 0x384);

        bool inHeli = false;
        bool heliPassenger = false;
        if ((ped->m_nPedFlags2 & 4u) != 0u && ped->m_pMyVehicle != nullptr) {
            void** modelInfoPtrs = reinterpret_cast<void**>(Core::Rebase(0x015F73B0));
            auto* mi = reinterpret_cast<uint8_t*>(modelInfoPtrs[ped->m_pMyVehicle->m_nModelIndex]);
            if (*reinterpret_cast<int32_t*>(mi + 0xC4) == 89) {
                inHeli = true;
                heliPassenger = !ped->m_pMyVehicle->IsPedDriver(ped);
            }
        }

        bool bikePassenger = false;
        if ((ped->m_nPedFlags2 & 4u) != 0u && ped->m_pMyVehicle != nullptr) {
            if (*reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(ped->m_pMyVehicle) + 0x1354) == 2 &&
                !ped->m_pMyVehicle->IsPedDriver(ped)) {
                bikePassenger = true;
            }
        }

        const int32_t threshold = (GetEpisodeId() != 2) ? 5 : 4;
        const bool highLevel = ReadEncryptedInt(self + 0x384) >= threshold;
        if (heliPassenger || bikePassenger || highLevel) {
            *reinterpret_cast<uint32_t*>(pedBytes + 0x26C) |= 0x4000000u;
        } else {
            *reinterpret_cast<uint32_t*>(pedBytes + 0x26C) &= ~0x4000000u;
        }

        auto* intel = static_cast<CPedIntelligence*>(ped->m_pPedIntelligence);
        if (wantedLevel < 1) {
            Core::Hook::CallMethod<void>(0x008AAD60, ped, 4, 0);
            intel->SetDecisionMakerType(14);
            intel->SetUnkDC(14u);
            if (IsNetworkGame()) {
                intel->SetDecisionMakerType(17);
                intel->SetUnkDC(17u);
            }
        } else {
            Core::Hook::CallMethod<void>(0x008AAD00, ped, 4, 0);
            if (wantedLevel == 1) {
                intel->SetDecisionMakerType(15);
                intel->SetUnkDC(15u);
            } else if (wantedLevel == 2) {
                intel->SetDecisionMakerType(16);
                intel->SetUnkDC(16u);
            } else {
                intel->SetDecisionMakerType(17);
                intel->SetUnkDC(17u);
            }
        }

        if (inHeli) {
            const bool ep2 = (GetEpisodeId() == 2);
            if (wantedLevel <= 3) {
                pedBytes[0x389] = 20u;
                pedBytes[0x388] = ep2 ? 40u : 20u;
            } else if (wantedLevel == 4) {
                pedBytes[0x389] = 40u;
                pedBytes[0x388] = ep2 ? 60u : 40u;
            } else {
                pedBytes[0x389] = 60u;
                pedBytes[0x388] = ep2 ? 80u : 60u;
            }
            intel->SetUnkE4(150.0f);
            intel->SetUnkE0(150.0f);
        } else if ((ped->m_nPedFlags2 & 4u) != 0u &&
                   ped->m_pMyVehicle != nullptr &&
                   *reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(ped->m_pMyVehicle) + 0x1354) == 0) {
            const bool sp = !IsNetworkGame();
            *reinterpret_cast<uint32_t*>(pedBytes + 0x26C) |= 0x8000000u;
            if (sp && wantedLevel >= 1) {
                auto* vehMatPos = reinterpret_cast<uint8_t*>(ped->m_pMyVehicle->m_pMatrix) + 0x30;
                if (Core::Hook::Call<uint8_t>(0x00C0A190, vehMatPos) == 0) {
                    *reinterpret_cast<uint32_t*>(pedBytes + 0x26C) &= ~0x8000000u;
                } else {
                    CPed* fastPlayer = CPlayerInfo::FindPlayerPedFast();
                    if (fastPlayer != nullptr &&
                        (CPlayerInfo::FindPlayerPedFast()->m_nFlags & 0x8000000u) != 0u &&
                        onFootCopCount > 10) {
                        *reinterpret_cast<uint32_t*>(pedBytes + 0x26C) &= ~0x8000000u;
                    }
                }
            }
        } else {
            const auto* accuracyTable = reinterpret_cast<const uint8_t*>(Core::Rebase(0x00D72530));
            pedBytes[0x388] = accuracyTable[wantedLevel * 4];
        }
    }
    return idx;
}

// 0x009217D0
CEntity* Wanted_GetHighestWantedPed() {
    if (HighestWantedPedRef() == nullptr) {
        Wanted_UpdateHighestWantedPed();
    }
    return HighestWantedPedRef();
}

// 0x009217F0
int32_t Wanted_GetPlayerWantedAndCoors(float* outCoors4) {
    CPed* ped = CPlayerInfo::FindPlayerPed(0);
    if (ped == nullptr) {
        return 0;
    }

    auto* pInfo = reinterpret_cast<uint8_t*>(ped->m_pPlayerInfo);
    uint8_t* wanted = (pInfo != nullptr) ? (pInfo + 0x60) : nullptr;
    const int32_t level = ReadEncryptedInt(wanted + 0x384);
    if (outCoors4 != nullptr) {
        const auto* src = reinterpret_cast<const float*>(wanted + 0x30);
        outCoors4[0] = src[0];
        outCoors4[1] = src[1];
        outCoors4[2] = src[2];
        outCoors4[3] = src[3];
    }
    return level;
}

// 0x00921A30
bool __fastcall Wanted_ReportCrime(
    uint8_t* self,
    void* /*edx*/,
    int32_t crimeType,
    const float* coors4,
    int32_t crimeEntity,
    uint8_t bFlagA1) {
    return Wanted_ReportCrimeNow(self, nullptr, crimeType, crimeEntity, coors4, 0u, bFlagA1);
}

// 0x00921A50
uint8_t __fastcall Wanted_UpdateLastSeenPos(
    uint8_t* self,
    void* /*edx*/,
    const float* pos4,
    int32_t oldWanted,
    int32_t a4) {
    const int32_t level = ReadEncryptedInt(self + 0x384);
    if (level == 0) {
        return 0u;
    }

    if (level >= 1) {
        bool teleported = false;
        if (oldWanted >= 1) {
            const float dx = pos4[0] - *reinterpret_cast<float*>(self + 0x30);
            const float dy = pos4[1] - *reinterpret_cast<float*>(self + 0x34);
            if (std::sqrt(dy * dy + dx * dx) > 60.0f) {
                teleported = true;
            }
        }
        Core::Hook::CallMethod<void>(
            0x00A45C30,
            reinterpret_cast<void*>(Core::Rebase(0x0165D340)),
            pos4,
            oldWanted,
            a4,
            teleported ? 1 : 0,
            0);
    }

    if (*reinterpret_cast<uint32_t*>(self + 0x50) > 0x7D0u) {
        Wanted_TriggerPoliceSpotSpeech(self, nullptr);
    }

    auto* dst30 = reinterpret_cast<float*>(self + 0x30);
    auto* dst40 = reinterpret_cast<float*>(self + 0x40);
    dst30[0] = pos4[0];
    dst30[1] = pos4[1];
    dst30[2] = pos4[2];
    dst30[3] = pos4[3];
    dst40[0] = dst30[0];
    dst40[1] = dst30[1];
    dst40[2] = dst30[2];
    dst40[3] = dst30[3];
    *reinterpret_cast<uint32_t*>(self + 0x50) = 0u;

    const uint8_t res = Core::Hook::CallMethod<uint8_t>(0x00921860, self);
    if (static_cast<uint8_t>(a4) != 0u) {
        CPed* ped = *reinterpret_cast<CPed**>(self + 0x390);
        if ((ped->m_nPedFlags2 & 4u) != 0u && ped->m_pMyVehicle != nullptr) {
            *reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(ped->m_pMyVehicle) + 0xF6C) |= 0x20u;
        }
    }
    return res;
}

// 0x00921B50
int32_t __fastcall Wanted_UpdateWantedLevel(
    uint8_t* self,
    void* /*edx*/,
    const float* pos4,
    int32_t a3,
    uint8_t notifyPolice) {
    const int32_t oldWanted = ReadEncryptedInt(self + 0x384);
    int32_t chaos = ReadEncryptedInt(self + 0x388);
    int32_t curOld = oldWanted;

    if (chaos > MaxChaosLevelRef()) {
        WriteEncryptedInt(self + 0x388, MaxChaosLevelRef());
        chaos = MaxChaosLevelRef();
        curOld = ReadEncryptedInt(self + 0x384);
    }

    if (chaos >= 4600) {
        if (curOld < 6) {
            Core::Hook::Call<void>(0x00962B90, 278, static_cast<float>(6 - curOld));
        }
        WriteEncryptedInt(self + 0x384, 6);
        self[0x20] = 3u;
        self[0x380] = 10u;
        *reinterpret_cast<uint16_t*>(self + 0x58) = 30u;
    } else if (chaos >= 2400) {
        if (curOld < 5) {
            Core::Hook::Call<void>(0x00962B90, 278, static_cast<float>(5 - curOld));
        }
        WriteEncryptedInt(self + 0x384, 5);
        self[0x20] = 3u;
        self[0x380] = 8u;
        *reinterpret_cast<uint16_t*>(self + 0x58) = 24u;
    } else if (chaos >= 1200) {
        if (curOld < 4) {
            Core::Hook::Call<void>(0x00962B90, 278, static_cast<float>(4 - curOld));
        }
        Core::Hook::Call<void>(0x004410D0);
        WriteEncryptedInt(self + 0x384, 4);
        self[0x20] = 2u;
        self[0x380] = 6u;
        *reinterpret_cast<uint16_t*>(self + 0x58) = 18u;
    } else if (chaos >= 550) {
        if (curOld >= 3) {
            Core::Hook::Call<void>(0x00962B90, 278, static_cast<float>(3 - curOld));
        }
        WriteEncryptedInt(self + 0x384, 3);
        self[0x20] = 2u;
        self[0x380] = 4u;
        *reinterpret_cast<uint16_t*>(self + 0x58) = 12u;
    } else if (chaos >= 180) {
        if (curOld < 2) {
            Core::Hook::Call<void>(0x00962B90, 278, static_cast<float>(2 - curOld));
        }
        WriteEncryptedInt(self + 0x384, 2);
        self[0x20] = 2u;
        self[0x380] = 3u;
        *reinterpret_cast<uint16_t*>(self + 0x58) = 0u;
    } else if (chaos >= 50) {
        if (curOld < 1) {
            Core::Hook::Call<void>(0x00962B90, 278, static_cast<float>(1 - curOld));
        }
        WriteEncryptedInt(self + 0x384, 1);
        self[0x20] = 1u;
        self[0x380] = 1u;
        *reinterpret_cast<uint16_t*>(self + 0x58) = 0u;
    } else {
        if (curOld >= 1) {
            Core::Hook::Call<void>(0x00962B90, 279, static_cast<float>(curOld));
            if (curOld >= 4) {
                Core::Hook::Call<void>(0x004411C0);
            }
        }
        WriteEncryptedInt(self + 0x384, 0);
        self[0x20] = 0u;
        self[0x380] = 0u;
        *reinterpret_cast<uint16_t*>(self + 0x58) = 0u;
    }

    const int32_t newWanted = ReadEncryptedInt(self + 0x384);
    int32_t res = newWanted;
    if (oldWanted == 0 && newWanted >= 1) {
        res = Wanted_TriggerPoliceSpotSpeech(self, nullptr);
    }
    if (oldWanted != newWanted) {
        if (*reinterpret_cast<int32_t*>(Core::Rebase(0x0118F0DC)) == 0) {
            *reinterpret_cast<uint32_t*>(self + 0x08) = GetTimeInMs();
        }
        Wanted_UpdateHighestWantedPed();
        res = 0;
    }
    if (notifyPolice != 0u) {
        res = Wanted_UpdateLastSeenPos(self, nullptr, pos4, oldWanted, a3);
    }
    if ((self[0x5A] & 7u) != 0u) {
        self[0x20] = 0u;
        self[0x380] = 0u;
        *reinterpret_cast<uint16_t*>(self + 0x58) = 0u;
    }
    return res;
}

// 0x00921E00
int32_t __fastcall Wanted_SetWantedLevelNoDrop(
    uint8_t* self,
    void* /*edx*/,
    const float* pos4,
    int32_t level,
    int32_t delayMs,
    uint8_t propagateToOccupants) {
    if (level != 0) {
        Core::Hook::CallMethod<void>(0x00922060, self, pos4);
    }

    int32_t clampedLevel = level;
    if (clampedLevel > MaxWantedLevelRef()) {
        clampedLevel = MaxWantedLevelRef();
    }

    static constexpr int32_t kChaosByLevel[7] = {0, 70, 200, 570, 1220, 2420, 4620};
    if (clampedLevel >= 0 && clampedLevel <= 6) {
        *reinterpret_cast<int32_t*>(self + 0x70) = kChaosByLevel[clampedLevel];
    }

    int32_t res = clampedLevel;
    bool runLocalUpdate = true;
    if (propagateToOccupants != 0u && IsNetworkGame()) {
        CPed* selfPed = *reinterpret_cast<CPed**>(self + 0x390);
        auto* selfPedBytes = reinterpret_cast<uint8_t*>(selfPed);
        void* netObj = *reinterpret_cast<void**>(selfPedBytes + 0x6C);
        void* netMgr = reinterpret_cast<void*>(Core::Rebase(0x018CF5C8));
        if (netObj != nullptr && *reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(netObj) + 0x0E) != 0u) {
            Core::Hook::CallMethod<void>(0x00471000, netMgr, selfPed->m_pPlayerInfo, clampedLevel);
            runLocalUpdate = false;
        }

        selfPed = *reinterpret_cast<CPed**>(self + 0x390);
        selfPedBytes = reinterpret_cast<uint8_t*>(selfPed);
        res = static_cast<int32_t>(reinterpret_cast<uintptr_t>(selfPed));
        if (selfPedBytes[0x219] != 0u &&
            (selfPed->m_nPedFlags2 & 4u) != 0u &&
            selfPed->m_pMyVehicle != nullptr) {
            CVehicle* veh = selfPed->m_pMyVehicle;
            const int32_t totalSeats = static_cast<int32_t>(veh->m_nMaxPassengers) + 1;
            for (int32_t seat = 0; seat < totalSeats; ++seat) {
                CPed* occ = (seat == 0) ? veh->m_pDriver : veh->m_pPassengers[seat - 1];
                if (occ == nullptr) {
                    continue;
                }
                auto* occBytes = reinterpret_cast<uint8_t*>(occ);
                if (occBytes[0x219] != 0u && occ != *reinterpret_cast<CPed**>(self + 0x390)) {
                    if (Core::Hook::CallMethod<uint8_t>(0x004443C0, occ) != 0u) {
                        res = Core::Hook::CallMethod<int32_t>(0x00471000, netMgr, occ->m_pPlayerInfo, clampedLevel);
                    } else {
                        res = Wanted_SetWantedLevelNoDrop(self, nullptr, pos4, clampedLevel, delayMs, 0u);
                    }
                }
            }
        }
    }

    if (runLocalUpdate) {
        Wanted_ClearCrimes(self, nullptr);
        res = delayMs;
        *reinterpret_cast<uint32_t*>(self + 0x10) = static_cast<uint32_t>(delayMs) + GetTimeInMs();
        if (delayMs == 0) {
            return Wanted_UpdateWantedLevel(self, nullptr, pos4, 1, 1u);
        }
    }
    return res;
}

// 0x00921FC0
void __fastcall Wanted_SetWantedLevel(uint8_t* self, void* /*edx*/, int32_t level) {
    if (level > 6) {
        return;
    }
    if (level > MaxWantedLevelRef()) {
        Wanted_SetMaximumWantedLevel(level);
    }

    CVector pos{};
    CPlayerInfo::FindPlayerCoors(&pos);
    Wanted_SetWantedLevelNoDrop(self, nullptr, &pos.x, level, 0, 1u);
    CPlayerInfo::FindPlayerCoors(&pos);
    Wanted_UpdateWantedLevel(self, nullptr, &pos.x, 1, 1u);
}

} // namespace CCameraAux

void CCamera::InjectHooks() {
    Core::Hook::Install(0x0091EDB0, &CCameraAux::Sub_91EDB0);
    Core::Hook::Install(0x0091F080, &CCameraAux::Sub_91F080);
    // 0x0091F100 CCamTrans::CCamTrans: orijinal (eksik ??_7CCamTrans@@6B@ adresi - Kural 5)
    Core::Hook::Install(0x0091F140, &Hook_Reset);
    Core::Hook::Install(0x0091F200, &Hook_GetTopActiveCam);
    Core::Hook::Install(0x0091F250, &Hook_DestroyCam);
    Core::Hook::Install(0x0091F280, &Hook_GetScriptCam);
    Core::Hook::Install(0x0091F2A0, &Hook_GetCutsceneCam);
    Core::Hook::Install(0x0091F2C0, &Hook_GetAimWeaponCam);
    Core::Hook::Install(0x0091F2E0, &Hook_GetViewportsCam);
    Core::Hook::Install(0x0091F300, &Hook_GetFpsWeaponCam);
    Core::Hook::Install(0x0091F320, &Hook_GetIntermezzoCam);
    Core::Hook::Install(0x0091F340, &Hook_GetCinematicCam);
    Core::Hook::Install(0x0091F360, &Hook_GetReplayCam);
    Core::Hook::Install(0x0091F380, &Hook_GetDebugCam);
    Core::Hook::Install(0x0091F3A0, &Hook_GetFreeCam);
    Core::Hook::Install(0x0091F3C0, &Hook_DestroyUnusedCams);
    Core::Hook::Install(0x0091F470, &CCamera::DestroyAllPooledCams);
    Core::Hook::Install(0x0091F510, &Hook_CreateCam);
    Core::Hook::Install(0x0091FB40, &Hook_Shutdown);
    // 0x0091FBA0 CCamTrans::Dtor: orijinal (eksik ??_7CCamTrans@@6B@ adresi - Kural 5)

    Core::Hook::Install(0x0091FBD0, &CCameraAux::RenderPhase_ReleaseTargets);
    Core::Hook::Install(0x0091FC80, &CCameraAux::RenderPhase_SetTargetA);
    Core::Hook::Install(0x0091FCA0, &CCameraAux::RenderPhase_SetTargetB);
    Core::Hook::Install(0x0091FCC0, &CCameraAux::RenderPhase_SetupViewport);
    Core::Hook::Install(0x0091FDB0, &CCameraAux::RenderPhase_Execute);
    Core::Hook::Install(0x0091FDD0, &CCameraAux::RenderPhase_ResetUnk8DC);
    Core::Hook::Install(0x0091FDF0, &CCameraAux::RenderPhase_GetState);
    // 0x0091FE20 CRenderPhase::Ctor: orijinal (eksik ??_7CRenderPhase@@6B@ adresi - Kural 5)
    Core::Hook::Install(0x0091FF40, &CCameraAux::RenderPhase_ClearTargets);
    Core::Hook::Install(0x0091FF60, &CCameraAux::RenderPhase_ReflectPlane);
    // 0x00920200 CRenderPhase::BuildDrawList: orijinal (eksik CBaseDC/CSetCurrentViewportToNULL vtable - Kural 5)
    // 0x00920510 CRenderPhase::Dtor: orijinal (eksik ??_7CRenderPhase@@6B@ adresi - Kural 5)
    Core::Hook::Install(0x00920550, &CCameraAux::RenderPhase_ScalarDtor);

    Core::Hook::Install(0x00920570, &CCameraAux::CullZones_Init);
    Core::Hook::Install(0x00920590, &CCameraAux::CullZone_GetBounds);
    Core::Hook::Install(0x00920680, &CCameraAux::CullZone_IsPointInside);
    Core::Hook::Install(0x00920760, &CCameraAux::CullZones_FindAttributesForCoors);
    Core::Hook::Install(0x009207A0, &CCameraAux::CullZones_AddCullZone);
    Core::Hook::Install(0x00920890, &CCameraAux::CullZones_AddMirrorOrTunnelZone);
    Core::Hook::Install(0x009209B0, &CCameraAux::CullZones_CamNoRain);
    Core::Hook::Install(0x009209C0, &CCameraAux::CullZones_PlayerNoRain);
    // 0x009209D0 CCullZones::Update: orijinal (eksik CViewport/CViewport3DScene RTTI - Kural 5)

    Core::Hook::Install(0x00920CA0, &CCameraAux::Wanted_Dtor);
    Core::Hook::Install(0x00920CD0, &CCameraAux::Wanted_SetPed);
    Core::Hook::Install(0x00920CE0, &CCameraAux::Wanted_IsTimeSinceLastSeenOver1s);
    Core::Hook::Install(0x00920CF0, &CCameraAux::Wanted_ResetSearchTimers);
    Core::Hook::Install(0x00920D00, &CCameraAux::Wanted_SetMaximumWantedLevel);
    Core::Hook::Install(0x00920DC0, &CCameraAux::Wanted_Sub_920DC0);
    Core::Hook::Install(0x00920E00, &CCameraAux::Wanted_CountCopsInSphere);
    Core::Hook::Install(0x00920F20, &CCameraAux::Wanted_ClearCrimes);
    Core::Hook::Install(0x00920F40, &CCameraAux::Wanted_TriggerPoliceSpotSpeech);
    Core::Hook::Install(0x00920FF0, &CCameraAux::Wanted_GetWantedLevel);
    Core::Hook::Install(0x00921000, &CCameraAux::Wanted_SetWantedLevelRaw);
    Core::Hook::Install(0x00921010, &CCameraAux::Wanted_Ctor);
    // 0x00921050 CWanted::Initialise: orijinal (eksik `index` global adresi - Kural 5)
    // 0x00921130 CWanted::ClearAll: orijinal (eksik `index` global adresi - Kural 5)
    Core::Hook::Install(0x00921170, &CCameraAux::Wanted_CheckHeliOrSwat);
    Core::Hook::Install(0x009211C0, &CCameraAux::Wanted_UpdateHighestWantedPed);
    Core::Hook::Install(0x00921320, &CCameraAux::Wanted_ActivateMinimumWanted);
    Core::Hook::Install(0x00921350, &CCameraAux::Wanted_ReportCrimeNow);
    Core::Hook::Install(0x00921460, &CCameraAux::Wanted_UpdateCops);
    Core::Hook::Install(0x009217D0, &CCameraAux::Wanted_GetHighestWantedPed);
    Core::Hook::Install(0x009217F0, &CCameraAux::Wanted_GetPlayerWantedAndCoors);
    // 0x00921860 CWanted::UpdateWantedBlip: orijinal (eksik `index` global adresi - Kural 5)
    Core::Hook::Install(0x00921A30, &CCameraAux::Wanted_ReportCrime);
    Core::Hook::Install(0x00921A50, &CCameraAux::Wanted_UpdateLastSeenPos);
    Core::Hook::Install(0x00921B50, &CCameraAux::Wanted_UpdateWantedLevel);
    Core::Hook::Install(0x00921E00, &CCameraAux::Wanted_SetWantedLevelNoDrop);
    Core::Hook::Install(0x00921FC0, &CCameraAux::Wanted_SetWantedLevel);
}
