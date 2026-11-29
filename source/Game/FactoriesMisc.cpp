#include "StdInc.h"
#include "Game/FactoriesMisc.h"
#include "Core/Hook.h"
#include "Core/Log.h"

#include <cmath>
#include <cstring>

namespace
{
    // VTable addresses
    constexpr uintptr_t kVTable_CPedDamageResponse        = 0x00D92E88;
    constexpr uintptr_t kVTable_CPedTargetting            = 0x00DC5820;
    constexpr uintptr_t kVTable_CTargetting               = 0x00DC57E4;
    constexpr uintptr_t kVTable_CWeaponHolsterInfo        = 0x00D7F4EC;
    constexpr uintptr_t kVTable_CMissionCleanup           = 0x00D735D8;
    constexpr uintptr_t kVTable_CMissionCleanupNY         = 0x00E9ED10;
    constexpr uintptr_t kVTable_CPedIntelligenceFactory   = 0x00D72834;
    constexpr uintptr_t kVTable_CPedIntelligenceFactoryNY = 0x00E9ED1C;
    constexpr uintptr_t kVTable_CPedFactory               = 0x00D7A3B4;
    constexpr uintptr_t kVTable_CPedFactoryNY             = 0x00E9EC04;
    constexpr uintptr_t kVTable_CVehicleFactory           = 0x00D7B708;
    constexpr uintptr_t kVTable_CVehicleFactoryNY         = 0x00E9ED50;

    inline void SetVTable(void* obj, uintptr_t idaVTableAddr)
    {
        *reinterpret_cast<uintptr_t*>(obj) = Core::Rebase(idaVTableAddr);
    }

    template <typename Ret, typename... Args>
    inline Ret CallVTable(void* obj, size_t slotIdx, Args... args)
    {
        auto* vtable = *reinterpret_cast<uintptr_t**>(obj);
        using Fn = Ret(__thiscall*)(void*, Args...);
        return reinterpret_cast<Fn>(vtable[slotIdx])(obj, args...);
    }

    inline void* TlsAlloc(size_t size, size_t align = 16)
    {
        void* tls0 = *reinterpret_cast<void**>(__readfsdword(0x2C));
        void* allocator = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(tls0) + 8);
        return CallVTable<void*>(allocator, 2, size, align, 0);
    }

    inline void TlsFree(void* ptr)
    {
        void* tls0 = *reinterpret_cast<void**>(__readfsdword(0x2C));
        void* allocator = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(tls0) + 8);
        CallVTable<void>(allocator, 3, ptr);
    }

    // ------------------------------------------------------------------------
    // Custom-ABI CRT / LTCG Helpers
    // ------------------------------------------------------------------------

    inline float Call_D123AC(double y, double x)
    {
        return static_cast<float>(std::atan2(y, x));
    }

    inline float Call_D112E3(double a)
    {
        return static_cast<float>(std::sin(a));
    }

    inline float Call_D1112B(double a)
    {
        return static_cast<float>(std::cos(a));
    }

    // 0x00451A20: __usercall (esi: pool, stack: a1) -> void* (retn 4)
    __declspec(noinline) void* Call_451A20(void* pool, void* a1)
    {
        const uintptr_t fn = Core::Rebase(0x00451A20);
        void* res = nullptr;
        __asm
        {
            push esi
            mov  esi, pool
            push a1
            call fn
            pop  esi
            mov  res, eax
        }
        return res;
    }

    // 0x0043A6A0: __usercall (esi: peds, edi: arg_8, stack: factory, modelIdx) -> void* (retn 8)
    __declspec(noinline) void* Call_43A6A0(void* factory, int32 modelIdx, void* peds, int32 arg8)
    {
        const uintptr_t fn = Core::Rebase(0x0043A6A0);
        void* res = nullptr;
        __asm
        {
            push esi
            push edi
            mov  esi, peds
            mov  edi, arg8
            push modelIdx
            push factory
            call fn
            pop  edi
            pop  esi
            mov  res, eax
        }
        return res;
    }

    // 0x0043A490: __usercall (esi: peds, eax: arg_8, stack: factory, modelIdx) -> void* (retn 8)
    __declspec(noinline) void* Call_43A490(void* factory, int32 modelIdx, void* peds, int32 arg8)
    {
        const uintptr_t fn = Core::Rebase(0x0043A490);
        void* res = nullptr;
        __asm
        {
            push esi
            mov  esi, peds
            mov  eax, arg8
            push modelIdx
            push factory
            call fn
            pop  esi
            mov  res, eax
        }
        return res;
    }

    // 0x0043AC90: __usercall (esi: ped, edi: netObjMgr) -> void
    __declspec(noinline) void Call_43AC90(void* ped, void* netObjMgr)
    {
        const uintptr_t fn = Core::Rebase(0x0043AC90);
        __asm
        {
            push esi
            push edi
            mov  esi, ped
            mov  edi, netObjMgr
            call fn
            pop  edi
            pop  esi
        }
    }

    // 0x00449350 / 0x0044C020: __usercall (esi: taskPool, stack: a2, a3, a4) -> void* (retn 0Ch)
    __declspec(noinline) void* Call_TaskAlloc3(uintptr_t idaAddr, void* taskPool, void* a2, int32 a3, uint8 a4)
    {
        const uintptr_t fn = Core::Rebase(idaAddr);
        void* res = nullptr;
        const uint32 a4u = static_cast<uint32>(a4);
        __asm
        {
            push esi
            mov  esi, taskPool
            push a4u
            push a3
            push a2
            call fn
            pop  esi
            mov  res, eax
        }
        return res;
    }

    // ------------------------------------------------------------------------
    // LTCG Naked Thunks
    // ------------------------------------------------------------------------

    // 0x00443AB0: CPedIntelligenceFactoryNY::Constructor takes `this` in EDI
    CPedIntelligenceFactoryNY* __fastcall CPedIntelligenceFactoryNY_Constructor_Dispatch(CPedIntelligenceFactoryNY* self)
    {
        return self->Constructor();
    }

    __declspec(naked) void CPedIntelligenceFactoryNY_Constructor_Hook()
    {
        __asm
        {
            mov ecx, edi
            jmp CPedIntelligenceFactoryNY_Constructor_Dispatch
        }
    }

    // ------------------------------------------------------------------------
    // Trampolines for functions with missing external symbol addresses
    // ------------------------------------------------------------------------

    using FnInitFactories = int32(__cdecl*)();
    FnInitFactories Orig_41F480 = nullptr;

    int32 __cdecl Hook_41F480()
    {
        // Missing vtable symbols: CEventFactoryNY, CScriptCommandsNY, CAnimAssociationsNY
        return Orig_41F480();
    }

    using FnPedFactoryNY_VFunc04 = void*(__thiscall*)(CPedFactoryNY*, int32, int32);
    FnPedFactoryNY_VFunc04 Orig_43A170 = nullptr;

    void* __fastcall Hook_43A170(CPedFactoryNY* self, void* /*edx*/, int32 a1, int32 a2)
    {
        // Missing vtable symbol: CPedDataNY
        return Orig_43A170(self, a1, a2);
    }

    using FnEventDamageCtor = void*(__thiscall*)(void*, void*, uint32, uint32);
    FnEventDamageCtor Orig_AB9A00 = nullptr;

    void* __fastcall Hook_AB9A00(void* self, void* /*edx*/, void* a2, uint32 a3, uint32 a4)
    {
        // Missing vtable symbol: CEventDamage
        return Orig_AB9A00(self, a2, a3, a4);
    }

    using FnEventDamageDtor = int32(__thiscall*)(void*);
    FnEventDamageDtor Orig_AB9A80 = nullptr;

    int32 __fastcall Hook_AB9A80(void* self, void* /*edx*/)
    {
        // Missing vtable symbol: CEventDamage
        return Orig_AB9A80(self);
    }

    using FnEventDamageCtor2 = void*(__thiscall*)(void*, int32);
    FnEventDamageCtor2 Orig_ABB6B0 = nullptr;

    void* __fastcall Hook_ABB6B0(void* self, void* /*edx*/, int32 a2)
    {
        // Missing vtable symbol: CEventDamage
        return Orig_ABB6B0(self, a2);
    }

    // Helper: check if entity at ptr is a ped ((flags2 & 0x3C0) == 0xC0)
    inline bool IsEntityPed(const void* entity)
    {
        const uint32 flags2 = *reinterpret_cast<const uint32*>(reinterpret_cast<uintptr_t>(entity) + 0x28);
        return (flags2 & 0x3C0u) == 0xC0u;
    }

    // Helper: check if ped is dead with state 1 or 2
    inline bool IsPedDeadOrDying(const void* ped)
    {
        const auto base = reinterpret_cast<uintptr_t>(ped);
        if (*reinterpret_cast<const uint8*>(base + 0x210) == 0)
            return false;
        const int32 state = *reinterpret_cast<const int32*>(base + 0xA84);
        return state == 1 || state == 2;
    }

    inline void GetEntityPos(const void* entity, float outPos[3])
    {
        const auto base = reinterpret_cast<uintptr_t>(entity);
        const auto* mat = *reinterpret_cast<const float* const*>(base + 0x20);
        outPos[0] = mat[12];
        outPos[1] = mat[13];
        outPos[2] = mat[14];
    }
} // namespace

// ============================================================================
// CPedDamageResponse
// ============================================================================

CPedDamageResponse::~CPedDamageResponse()
{
    SetVTable(this, kVTable_CPedDamageResponse);
}

// 0x00AB9450
CPedDamageResponse* __thiscall CPedDamageResponse::ScalarDeletingDestructor_Impl(uint8 flags)
{
    SetVTable(this, kVTable_CPedDamageResponse);
    if ((flags & 1) != 0)
        Core::Hook::Call<void>(0x005B1C10, this);
    return this;
}

void CPedDamageResponse::InjectHooks()
{
    Core::Hook::Install(0x00AB9450, &CPedDamageResponse::ScalarDeletingDestructor_Impl);
    Core::Hook::InstallTrampoline(0x00AB9A00, reinterpret_cast<void*>(&Hook_AB9A00), reinterpret_cast<void**>(&Orig_AB9A00));
    Core::Hook::InstallTrampoline(0x00AB9A80, reinterpret_cast<void*>(&Hook_AB9A80), reinterpret_cast<void**>(&Orig_AB9A80));
    Core::Hook::InstallTrampoline(0x00ABB6B0, reinterpret_cast<void*>(&Hook_ABB6B0), reinterpret_cast<void**>(&Orig_ABB6B0));
}

// ============================================================================
// CTargetting
// ============================================================================

CTargetting::~CTargetting()
{
    Destructor();
}

// 0x00C879D0
CTargetting* __thiscall CTargetting::Constructor()
{
    Core::Hook::CallMethod<void>(0x0089DEB0, m_gridEntry, 9);
    SetVTable(this, kVTable_CTargetting);

    for (int32 i = 0; i < 8; ++i)
        Core::Hook::CallMethod<void>(0x00C877E0, &m_entries[i]);

    m_nUnk220 = 0;
    m_fUnk224 = 0.0f;
    m_nUnk228 = -1;
    m_fUnk22C = 0.0f;
    m_fUnk230 = 0.0f;
    m_nCurrentSlot = 0;
    m_pUnkEntity238 = nullptr;
    m_bGridUnregistered = 0;
    Core::Hook::Call<void>(0x0089DED0, m_gridEntry);
    return this;
}

// 0x00C87A70
void __thiscall CTargetting::Destructor()
{
    SetVTable(this, kVTable_CTargetting);
    if (m_bGridUnregistered == 0)
        Core::Hook::Call<void>(0x0089DF30, m_gridEntry);

    if (m_pUnkEntity238)
    {
        Core::Hook::CallMethod<void>(0x009E6580, m_pUnkEntity238, &m_pUnkEntity238);
        m_pUnkEntity238 = nullptr;
    }

    for (int32 i = 7; i >= 0; --i)
        Core::Hook::CallMethod<void>(0x00C87830, &m_entries[i]);

    Core::Hook::CallMethod<void>(0x008A5690, m_gridEntry);
}

// 0x00C89FB0
CTargetting* __thiscall CTargetting::ScalarDeletingDestructor_Impl(uint8 flags)
{
    Destructor();
    if ((flags & 1) != 0)
        Core::Hook::CallMethod<void>(0x00C79660, Core::StaticRef<void*>(0x01711134), this);
    return this;
}

// 0x00C89950
int32 __thiscall CTargetting::VFunc01_Impl(void* a2, uint8 a3)
{
    void* slot = Core::Hook::CallMethod<void*>(0x00C87C00, this, a2);
    if (!slot)
        return Core::Hook::CallMethod<int32>(0x00C88EF0, this, a2);

    Core::Hook::CallMethod<void>(0x00C87850, slot);
    void* entry = slot;
    if (a3)
    {
        const auto entryBase = reinterpret_cast<uintptr_t>(entry);
        *reinterpret_cast<float*>(entryBase + 0x24) = Core::StaticRef<float>(0x00F41230);

        const auto entBase = reinterpret_cast<uintptr_t>(a2);
        const auto* mat = *reinterpret_cast<const float* const*>(entBase + 0x20);
        const float* src = mat ? (mat + 12) : reinterpret_cast<const float*>(entBase + 0x10);

        auto* dst = reinterpret_cast<float*>(entryBase);
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
        dst[3] = src[3];
        return Core::Hook::CallMethod<int32>(0x00C87860, entry);
    }
    return reinterpret_cast<int32>(entry);
}

// 0x00C87A50
float __thiscall CTargetting::VFunc02_Impl()
{
    return 1.0f;
}

// 0x00C87A60
float __thiscall CTargetting::VFunc12_Impl(int32 /*a1*/, int32 /*a2*/)
{
    return 1.0f;
}

int32 CTargetting::VFunc01(void* a2, uint8 a3)            { return VFunc01_Impl(a2, a3); }
float CTargetting::VFunc02()                              { return VFunc02_Impl(); }
void  CTargetting::VFunc03()                              { Core::Hook::CallMethod<void>(0x00401210, this); }
void  CTargetting::VFunc04()                              { Core::Hook::CallMethod<void>(0x00401210, this); }
void  CTargetting::VFunc05(int32 a1)                      { Core::Hook::CallMethod<void>(0x00AAAF20, this, a1); }
void  CTargetting::VFunc06(int32 a1)                      { Core::Hook::CallMethod<void>(0x00AAAF20, this, a1); }
void  CTargetting::VFunc07()                              { Core::Hook::CallMethod<void>(0x00401210, this); }
void  CTargetting::VFunc08()                              { Core::Hook::CallMethod<void>(0x00401210, this); }
void  CTargetting::VFunc09()                              { Core::Hook::CallMethod<void>(0x00401210, this); }
bool  CTargetting::VFunc10(void* a1)                      { return Core::Hook::CallMethod<bool>(0x008B8740, this, a1); }
bool  CTargetting::VFunc11(void* a1, void* a2)            { return Core::Hook::CallMethod<bool>(0x00A6DD80, this, a1, a2); }
float CTargetting::VFunc12(int32 a1, int32 a2)            { return VFunc12_Impl(a1, a2); }
void  CTargetting::VFunc13()                              { Core::Hook::CallMethod<void>(0x00C28820, this); }

void CTargetting::InjectHooks()
{
    Core::Hook::Install(0x00C879D0, &CTargetting::Constructor);
    Core::Hook::Install(0x00C87A50, &CTargetting::VFunc02_Impl);
    Core::Hook::Install(0x00C87A60, &CTargetting::VFunc12_Impl);
    Core::Hook::Install(0x00C87A70, &CTargetting::Destructor);
    Core::Hook::Install(0x00C89950, &CTargetting::VFunc01_Impl);
    Core::Hook::Install(0x00C89FB0, &CTargetting::ScalarDeletingDestructor_Impl);
}

// ============================================================================
// CPedTargetting
// ============================================================================

CPedTargetting::~CPedTargetting()
{
    Destructor();
}

// 0x00C89000
CPedTargetting* __thiscall CPedTargetting::Constructor(void* pOwnerPed)
{
    CTargetting::Constructor();
    SetVTable(this, kVTable_CPedTargetting);
    m_pCallback = reinterpret_cast<void*>(Core::Rebase(0x00C88280));
    m_fUnk244 = 0.0f;
    m_pUnkEntity248 = nullptr;
    m_pOwnerPed = pOwnerPed;
    for (int32 i = 0; i < 8; ++i)
        m_apTargetVehs[i] = nullptr;
    return this;
}

// 0x00C87E70
void __thiscall CPedTargetting::Destructor()
{
    SetVTable(this, kVTable_CPedTargetting);
    if (m_pOwnerPed)
        m_pOwnerPed = nullptr;

    for (int32 i = 0; i < 8; ++i)
    {
        if (m_apTargetVehs[i])
        {
            Core::Hook::CallMethod<void>(0x009E6580, m_apTargetVehs[i], &m_apTargetVehs[i]);
            m_apTargetVehs[i] = nullptr;
        }
    }

    if (m_pUnkEntity248)
    {
        Core::Hook::CallMethod<void>(0x009E6580, m_pUnkEntity248, &m_pUnkEntity248);
        m_pUnkEntity248 = nullptr;
    }

    CTargetting::Destructor();
}

// 0x00C8A030
CPedTargetting* __thiscall CPedTargetting::ScalarDeletingDestructor_Impl(uint8 flags)
{
    Destructor();
    if ((flags & 1) != 0)
        Core::Hook::CallMethod<void>(0x00C79660, Core::StaticRef<void*>(0x01711134), this);
    return this;
}

// 0x00C89F20
void __thiscall CPedTargetting::VFunc01_Ped_Impl(void* otherPed, uint8 a3)
{
    const auto ownerIntel = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(m_pOwnerPed) + 0x224);
    if (Core::Hook::CallMethod<bool>(0x009C4EF0, ownerIntel, otherPed))
        return;

    CTargetting::VFunc01_Impl(otherPed, a3);
    if (!a3)
        return;

    const auto otherBase = reinterpret_cast<uintptr_t>(otherPed);
    for (int32 i = 0; i < 8; ++i)
    {
        if (m_entries[i].m_pTargetPed == otherPed)
        {
            if (m_apTargetVehs[i])
                Core::Hook::CallMethod<void>(0x009E6580, m_apTargetVehs[i], &m_apTargetVehs[i]);

            void* veh = *reinterpret_cast<void**>(otherBase + 0xB40);
            if (veh && (*reinterpret_cast<const uint8*>(otherBase + 0x26C) & 4) != 0)
            {
                m_apTargetVehs[i] = veh;
                Core::Hook::CallMethod<void>(0x009E6550, veh, &m_apTargetVehs[i]);
            }
            else
            {
                m_apTargetVehs[i] = nullptr;
            }
        }
    }
}

// 0x00C888B0
float __thiscall CPedTargetting::VFunc02_Ped_Impl()
{
    return Core::StaticRef<float>(0x00F41224);
}

// 0x00C89070
uint8 __thiscall CPedTargetting::VFunc03_Impl(int32 slotIdx, uint8 a3)
{
    CTargettingEntry& entry = m_entries[slotIdx];
    void* targetPed = entry.m_pTargetPed;
    const int32 state = static_cast<int32>(entry.m_nStateFlags << 29) >> 29;
    if (state == 0)
        a3 = 1;

    const auto ownerBase = reinterpret_cast<uintptr_t>(m_pOwnerPed);
    const auto targetBase = reinterpret_cast<uintptr_t>(targetPed);

    bool forceClear = false;
    if ((*reinterpret_cast<const uint8*>(ownerBase + 0x26C) & 4) != 0)
    {
        void* ownerVeh = *reinterpret_cast<void**>(ownerBase + 0xB40);
        if (ownerVeh)
        {
            if (*reinterpret_cast<const int32*>(reinterpret_cast<uintptr_t>(ownerVeh) + 0x1354) == 4 ||
                *reinterpret_cast<const uint8*>(ownerBase + 0xA70) == 2 ||
                (*reinterpret_cast<const uint8*>(targetBase + 0x26C) & 4) != 0)
            {
                forceClear = true;
            }
        }
    }

    if ((*reinterpret_cast<const uint8*>(targetBase + 0x26C) & 4) != 0)
    {
        float pTarget[3], pOwner[3];
        GetEntityPos(targetPed, pTarget);
        GetEntityPos(m_pOwnerPed, pOwner);
        const float dx = pTarget[0] - pOwner[0];
        const float dy = pTarget[1] - pOwner[1];
        const float dz = pTarget[2] - pOwner[2];
        if ((dx * dx + dy * dy + dz * dz) < Core::StaticRef<float>(0x00D8F340))
            forceClear = true;
    }

    if (entry.m_fUnk24 > Core::StaticRef<float>(0x00EBDFB4))
        forceClear = true;

    bool inFov = true;
    if (state == 2 && !forceClear)
    {
        auto getAngle = [&](void* ped) -> float {
            const auto* mat = *reinterpret_cast<const float* const*>(reinterpret_cast<uintptr_t>(ped) + 0x20);
            if (mat)
                return Call_D123AC(static_cast<double>(Core::StaticRef<float>(0x00EBDED0) - mat[4]), static_cast<double>(mat[5]));
            return *reinterpret_cast<const float*>(reinterpret_cast<uintptr_t>(ped) + 0x1C);
        };
        const float deg2rad = Core::StaticRef<float>(0x00D54638) * Core::StaticRef<float>(0x00EBE128);
        const float sinVal = Call_D112E3(static_cast<double>(getAngle(m_pOwnerPed) * deg2rad));
        const float cosVal = Call_D1112B(static_cast<double>(getAngle(m_pOwnerPed) * deg2rad));

        float pTarget[3], pOwner[3];
        GetEntityPos(targetPed, pTarget);
        GetEntityPos(m_pOwnerPed, pOwner);
        const float dx = pTarget[0] - pOwner[0];
        const float dy = pTarget[1] - pOwner[1];
        const float dz = pTarget[2] - pOwner[2];

        const float fx = Core::StaticRef<float>(0x00EBDED0) - cosVal;
        const float fy = sinVal;
        const float fLenSq = fx * fx + fy * fy;
        const float invFLen = (fLenSq == 0.0f) ? 0.0f : (Core::StaticRef<float>(0x00D50398) / std::sqrt(fLenSq));
        const float dLenSq = dx * dx + dy * dy + dz * dz;
        const float invDLen = (dLenSq == 0.0f) ? 0.0f : (Core::StaticRef<float>(0x00D50398) / std::sqrt(dLenSq));

        const float dot = (dx * invDLen) * (fx * invFLen) + (dy * invDLen) * (fy * invFLen);
        if (dot < Core::StaticRef<float>(0x00D796E4))
            inFov = false;
    }

    const auto ownerIntel = reinterpret_cast<uintptr_t>(*reinterpret_cast<void**>(ownerBase + 0x224));
    auto* taskNode = *reinterpret_cast<uint32**>(ownerIntel + 0x2E0);
    if (taskNode)
    {
        uint32 prevPrio = (taskNode[2] >> 1) & 7u;
        do
        {
            const uint32 curPrio = (taskNode[2] >> 1) & 7u;
            if (prevPrio < curPrio && prevPrio >= 2u)
                break;
            prevPrio = curPrio;
            if (taskNode[1] == 0x770u)
            {
                if (!m_bGridUnregistered)
                {
                    Core::Hook::Call<void>(0x0089DF30, m_gridEntry);
                    m_bGridUnregistered = 1;
                }
                entry.m_nStateFlags = (entry.m_nStateFlags & 0xFFFFFFF9u) | 1u;
                return static_cast<uint8>(curPrio);
            }
            taskNode = reinterpret_cast<uint32*>(taskNode[3]);
        } while (taskNode);
    }

    if (m_bGridUnregistered)
    {
        Core::Hook::Call<void>(0x0089DED0, m_gridEntry);
        m_bGridUnregistered = 0;
    }

    const bool bPlayerStealth = (*reinterpret_cast<const uint8*>(targetBase + 0x219) != 0) &&
                                (Core::StaticRef<uint8>(0x01618103) != 0);
    const int32 losMode = (entry.m_fUnk24 <= 0.0f) ? 2 : 0;

    if (!inFov || bPlayerStealth)
    {
        entry.m_nFlags2C &= ~1u;
        entry.m_nStateFlags = (entry.m_nStateFlags & 0xFFFFFFFAu) | 2u;
        return bPlayerStealth ? 1 : 0;
    }

    alignas(16) float ownerPos[4]{};
    alignas(16) float targetPos[4]{};
    GetEntityPos(m_pOwnerPed, ownerPos);
    GetEntityPos(targetPed, targetPos);

    bool hasHit = false;
    bool closeRange = false;

    if (!Core::StaticRef<uint8>(0x00F22B29) || a3)
    {
        hasHit = Core::Hook::Call<uint8>(0x008EA330, m_pOwnerPed, targetPed, losMode, 0, ownerPos, targetPos) != 0;
        const float dx = ownerPos[0] - targetPos[0];
        const float dy = ownerPos[1] - targetPos[1];
        const float dz = ownerPos[2] - targetPos[2];
        closeRange = (dx * dx + dy * dy + dz * dz) < Core::StaticRef<float>(0x00DCB2A0);
    }
    else
    {
        const float probeDist = Core::StaticRef<float>(0x00F22B2C);
        const int32 asyncRes = Core::Hook::Call<int32>(
            0x008EBC10, m_pOwnerPed, targetPed, losMode, 0,
            probeDist, 2000, ownerPos, targetPos);
        if (asyncRes == 1)
        {
            entry.m_bNeedsUpdate = 0;
            hasHit = true;
        }
        else if (asyncRes == 0)
        {
            entry.m_bNeedsUpdate = 0;
            const float distSq = Core::Hook::CallMethod<float>(0x00444270, ownerPos, targetPos);
            closeRange = distSq < Core::StaticRef<float>(0x00DCB2A0);
            hasHit = false;
        }
        else
        {
            entry.m_bNeedsUpdate = 1;
            return static_cast<uint8>(asyncRes);
        }
    }

    entry.m_nFlags2C &= ~1u;
    if (hasHit)
    {
        alignas(16) uint32 hitResults[24]{};
        const uint32 defX = Core::StaticRef<uint32>(0x018A8C50);
        const uint32 defY = Core::StaticRef<uint32>(0x018A8C54);
        const uint32 defZ = Core::StaticRef<uint32>(0x018A8C58);
        hitResults[4] = defX;  hitResults[5] = defY;  hitResults[6] = defZ;
        hitResults[8] = defX;  hitResults[9] = defY;  hitResults[10] = defZ;
        hitResults[12] = defX; hitResults[13] = defY; hitResults[14] = defZ;
        hitResults[19] = 0x0000FFFFu;

        const auto* ownerMat  = *reinterpret_cast<const float* const*>(ownerBase + 0x20);
        const auto* targetMat = *reinterpret_cast<const float* const*>(targetBase + 0x20);
        if (ownerMat && targetMat &&
            Core::Hook::Call<int32>(0x00991D00, ownerMat + 12, targetMat + 12, m_pOwnerPed, hitResults, 32, 1, 4))
        {
            void* hitEnt = Core::Hook::Call<void*>(0x00A72220, hitResults[0]);
            if (hitEnt && IsEntityPed(hitEnt) && hitEnt != targetPed &&
                CallVTable<bool>(this, 10, hitEnt) &&
                *reinterpret_cast<const uint8*>(reinterpret_cast<uintptr_t>(hitEnt) + 0x211) == 0)
            {
                entry.m_nStateFlags = (entry.m_nStateFlags & 0xFFFFFFF8u) | 3u;
                return 1;
            }
        }
        entry.m_nStateFlags = (entry.m_nStateFlags & 0xFFFFFFF8u) | 1u;
        return 1;
    }

    entry.m_nStateFlags = (entry.m_nStateFlags & 0xFFFFFFFAu) | 2u;
    if (closeRange)
        entry.m_nFlags2C |= 1u;
    return 0;
}

// 0x00C88090
int32 __thiscall CPedTargetting::VFunc04_Impl()
{
    int32 slot = m_nCurrentSlot + 1;
    for (int32 i = 1; i < 9; ++i, ++slot)
    {
        const int32 wrapped = (slot >= 8) ? (slot - 8) : slot;
        if (m_entries[wrapped].m_pTargetPed)
        {
            const int32 res = CallVTable<int32>(this, 3, wrapped, 0);
            m_nCurrentSlot = static_cast<int16>(wrapped);
            return res;
        }
    }
    m_nCurrentSlot = 0;
    return slot;
}

// 0x00C89B50
void** __thiscall CPedTargetting::VFunc05_Impl(const int32* a2)
{
    const auto ownerBase = reinterpret_cast<uintptr_t>(m_pOwnerPed);
    void** ppRef = m_apTargetVehs;

    for (int32 i = 0; i < 8; ++i, ++ppRef)
    {
        CTargettingEntry& entry = m_entries[i];
        void* targetPed = entry.m_pTargetPed;
        if (!targetPed)
        {
            if (*ppRef)
            {
                Core::Hook::CallMethod<void>(0x009E6580, *ppRef, ppRef);
                *ppRef = nullptr;
            }
            continue;
        }

        const auto targetBase = reinterpret_cast<uintptr_t>(targetPed);
        const auto ownerIntel = reinterpret_cast<uintptr_t>(*reinterpret_cast<void**>(ownerBase + 0x224));
        const uint32 unkD8 = *reinterpret_cast<const uint32*>(ownerIntel + 0xD8);

        void* mgr = Core::StaticRef<void*>(0x016C3454);
        if (!mgr)
        {
            void* mem = Core::Hook::Call<void*>(0x004011D0, 0x20020u);
            mgr = mem ? Core::Hook::CallMethod<void*>(0x00804720, mem) : nullptr;
            Core::StaticRef<void*>(0x016C3454) = mgr;
        }

        void* info = Core::Hook::CallMethod<void*>(0x00B5B580, mgr, unkD8);
        const uint32 infoFlags = *reinterpret_cast<const uint32*>(reinterpret_cast<uintptr_t>(info) + 0x8F4);

        if ((infoFlags & 0x600u) == 0)
        {
            entry.m_fUnk24 = Core::StaticRef<float>(0x00F41230);
            const auto* mat = *reinterpret_cast<const float* const*>(targetBase + 0x20);
            entry.m_vecPos[0] = mat[12];
            entry.m_vecPos[1] = mat[13];
            entry.m_vecPos[2] = mat[14];
            entry.m_vecPos[3] = mat[15];
            Core::Hook::CallMethod<void>(0x00C87860, &entry);
            continue;
        }

        if ((entry.m_nStateFlags & 7u) != 2u)
        {
            const auto ownerData = reinterpret_cast<uintptr_t>(*reinterpret_cast<void**>(ownerBase + 0x21C));
            if (*reinterpret_cast<const int32*>(ownerData + 0x12C) == 2 &&
                *reinterpret_cast<const uint8*>(ownerBase + 0xA70) != 2 &&
                a2[i] == 2 &&
                Core::Hook::Call<uint8>(0x008E7000, targetPed) &&
                !Core::Hook::Call<uint8>(0x008E7030, m_pOwnerPed, targetPed))
            {
                entry.m_nStateFlags = (entry.m_nStateFlags & 0xFFFFFFFAu) | 2u;
                entry.m_nFlags2C &= ~1u;
                entry.m_fUnk24 = 0.0f;
            }
            else
            {
                entry.m_fUnk24 = Core::StaticRef<float>(0x00F41230);
                const auto* mat = *reinterpret_cast<const float* const*>(targetBase + 0x20);
                entry.m_vecPos[0] = mat[12];
                entry.m_vecPos[1] = mat[13];
                entry.m_vecPos[2] = mat[14];
                entry.m_vecPos[3] = mat[15];
                Core::Hook::CallMethod<void>(0x00C87860, &entry);

                if (*reinterpret_cast<const int32*>(ownerData + 0x12C) == 2 &&
                    *reinterpret_cast<const uint8*>(targetBase + 0x218) == 0 &&
                    *reinterpret_cast<const uint8*>(targetBase + 0x219) != 0)
                {
                    float range = *reinterpret_cast<const float*>(ownerIntel + 0xE0);
                    const float rangeE4 = *reinterpret_cast<const float*>(ownerIntel + 0xE4);
                    if (rangeE4 > range)
                        range = rangeE4;

                    if ((*reinterpret_cast<const uint8*>(ownerBase + 0x26C) & 4) != 0 &&
                        *reinterpret_cast<void* const*>(ownerBase + 0xB40) &&
                        (*reinterpret_cast<const uint8*>(targetBase + 0x26C) & 4) != 0 &&
                        *reinterpret_cast<void* const*>(targetBase + 0xB40) &&
                        range <= Core::StaticRef<float>(0x00D50410))
                    {
                        range = Core::StaticRef<float>(0x00D50410);
                    }

                    const auto* ownerMat = *reinterpret_cast<const float* const*>(ownerBase + 0x20);
                    const float dx = ownerMat[12] - mat[12];
                    const float dy = ownerMat[13] - mat[13];
                    const float dz = ownerMat[14] - mat[14];
                    if ((range * range) > (dx * dx + dy * dy + dz * dz))
                    {
                        void* playerInfo = *reinterpret_cast<void**>(targetBase + 0x228);
                        if (playerInfo)
                        {
                            void* wanted = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(playerInfo) + 0x60);
                            const int32 wantedLevel = Core::Hook::CallMethod<int32>(0x00920FF0, wanted);
                            Core::Hook::CallMethod<void>(0x00921A50, wanted, mat + 12, wantedLevel, 1);
                        }
                    }
                }

                void* targetVeh = *reinterpret_cast<void**>(targetBase + 0xB40);
                if (*ppRef != targetVeh)
                {
                    if (*ppRef)
                        Core::Hook::CallMethod<void>(0x009E6580, *ppRef, ppRef);

                    if (targetVeh && (*reinterpret_cast<const uint8*>(targetBase + 0x26C) & 4) != 0)
                    {
                        *ppRef = targetVeh;
                        Core::Hook::CallMethod<void>(0x009E6550, targetVeh, ppRef);
                    }
                    else
                    {
                        *ppRef = nullptr;
                    }
                }
            }
        }

        const float dt = Core::StaticRef<float>(0x011DDE7C);
        const float maxTimer = Core::StaticRef<float>(0x00DC57B0);
        bool decTimer = ((entry.m_nStateFlags & 7u) == 2u);
        if (!decTimer)
        {
            const uint32 entType = (*reinterpret_cast<const uint32*>(targetBase + 0x28) >> 6) & 0xFu;
            if (entType > 1u && entType < 5u)
            {
                alignas(16) float velBuf[4]{};
                const float* vel = CallVTable<const float*>(targetPed, 59, velBuf);
                const float speedSq = vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2];
                if (speedSq > maxTimer)
                    decTimer = true;
            }
        }

        if (decTimer)
        {
            entry.m_fTimer -= dt;
            if (entry.m_fTimer < 0.0f)
                entry.m_fTimer = 0.0f;
        }
        else
        {
            entry.m_fTimer += dt;
            if (entry.m_fTimer > maxTimer)
                entry.m_fTimer = maxTimer;
        }
    }
    return ppRef;
}

// 0x00C88630
void __thiscall CPedTargetting::VFunc06_Impl(int32 slotIdx)
{
    if (m_apTargetVehs[slotIdx])
    {
        Core::Hook::CallMethod<void>(0x009E6580, m_apTargetVehs[slotIdx], &m_apTargetVehs[slotIdx]);
        m_apTargetVehs[slotIdx] = nullptr;
    }
}

// 0x00C88100
bool __thiscall CPedTargetting::VFunc07_Impl(void* otherPed)
{
    if (!IsEntityPed(otherPed) || IsPedDeadOrDying(otherPed))
        return false;

    const auto otherBase = reinterpret_cast<uintptr_t>(otherPed);
    void* otherIntel = *reinterpret_cast<void**>(otherBase + 0x224);
    if (!otherIntel || otherPed == m_pOwnerPed)
        return false;

    if (*reinterpret_cast<const uint8*>(otherBase + 0x211) != 0 &&
        !Core::Hook::CallMethod<bool>(0x008AA500, m_pOwnerPed))
        return false;

    void* ownerIntel = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(m_pOwnerPed) + 0x224);
    if (Core::Hook::CallMethod<bool>(0x009C4EF0, ownerIntel, otherPed))
        return false;

    const int32 pedData = Core::Hook::CallMethod<int32>(0x0089DD80, m_pOwnerPed);
    if (pedData && Core::Hook::CallMethod<bool>(0x00A66C70, reinterpret_cast<void*>(pedData + 8), otherPed))
        return false;

    if (Core::Hook::CallMethod<bool>(0x009C4FC0, ownerIntel, otherPed, 1))
        return true;

    void* targetEnt = Core::Hook::CallMethod<void*>(0x009A69E0, reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(otherIntel) + 0x2E0));
    if (targetEnt && IsEntityPed(targetEnt))
    {
        if (targetEnt == m_pOwnerPed || Core::Hook::CallMethod<bool>(0x009C4EF0, ownerIntel, targetEnt))
            return true;
    }
    return false;
}

// 0x00C88210
bool __thiscall CPedTargetting::VFunc08_Impl(void* otherPed)
{
    if (otherPed == m_pUnkEntity238 || !IsEntityPed(otherPed))
        return false;
    if (IsPedDeadOrDying(otherPed))
        return true;

    const auto otherBase = reinterpret_cast<uintptr_t>(otherPed);
    if (*reinterpret_cast<void* const*>(otherBase + 0x224) == nullptr)
        return true;
    if (*reinterpret_cast<const uint8*>(otherBase + 0x211) != 0 &&
        !Core::Hook::CallMethod<bool>(0x008AA500, m_pOwnerPed))
        return true;

    return false;
}

// 0x00C88560
int32 __thiscall CPedTargetting::VFunc09_Impl(int32 a2)
{
    using Fn = int32(__cdecl*)(void*, int32);
    return reinterpret_cast<Fn>(m_pCallback)(m_pOwnerPed, a2);
}

// 0x00C88580
bool __thiscall CPedTargetting::VFunc10_Ped_Impl(void* otherPed)
{
    if (!IsEntityPed(otherPed) || otherPed == m_pOwnerPed || IsPedDeadOrDying(otherPed))
        return false;

    if (*reinterpret_cast<void* const*>(reinterpret_cast<uintptr_t>(otherPed) + 0x224) == nullptr)
        return false;

    void* ownerIntel = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(m_pOwnerPed) + 0x224);
    return Core::Hook::CallMethod<bool>(0x009C4EF0, ownerIntel, otherPed);
}

// 0x00C885E0
bool __thiscall CPedTargetting::VFunc11_Ped_Impl(void* ped, void* targetPed)
{
    if (IsPedDeadOrDying(ped))
        return false;

    void* intel = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(ped) + 0x224);
    if (!intel)
        return false;

    return Core::Hook::CallMethod<void*>(0x009A69E0, reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(intel) + 0x2E0)) == targetPed;
}

// 0x00C89AE0
float __thiscall CPedTargetting::VFunc12_Ped_Impl(int32 /*a1*/, int32 /*a2*/)
{
    const auto ownerIntel = reinterpret_cast<uintptr_t>(*reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(m_pOwnerPed) + 0x224));
    const uint32 unkD8 = *reinterpret_cast<const uint32*>(ownerIntel + 0xD8);

    void* mgr = Core::StaticRef<void*>(0x016C3454);
    if (!mgr)
    {
        void* mem = Core::Hook::Call<void*>(0x004011D0, 0x20020u);
        mgr = mem ? Core::Hook::CallMethod<void*>(0x00804720, mem) : nullptr;
        Core::StaticRef<void*>(0x016C3454) = mgr;
    }

    void* info = Core::Hook::CallMethod<void*>(0x00B5B580, mgr, unkD8);
    const uint32 bits = (*reinterpret_cast<const uint32*>(reinterpret_cast<uintptr_t>(info) + 0x8F4) >> 13) & 3u;
    return (bits != 0u) ? Core::StaticRef<float>(0x00F4125C) : 1.0f;
}

// 0x00C87EF0
void __thiscall CPedTargetting::VFunc13_Impl()
{
    for (int32 i = 0; i < 8; ++i)
    {
        CTargettingEntry& entry = m_entries[i];
        if (!entry.m_bNeedsUpdate || !entry.m_pTargetPed || !IsEntityPed(entry.m_pTargetPed))
            continue;

        alignas(16) float ownerPos[4]{};
        alignas(16) float targetPos[4]{};
        GetEntityPos(m_pOwnerPed, ownerPos);
        GetEntityPos(entry.m_pTargetPed, targetPos);

        const float probeDist = Core::StaticRef<float>(0x00F22B2C);
        const int32 res = Core::Hook::Call<int32>(
            0x008EBC10, m_pOwnerPed, entry.m_pTargetPed, 0, 1,
            probeDist, 2000, ownerPos, targetPos);
        if (res == 1)
        {
            entry.m_nStateFlags = (entry.m_nStateFlags & 0xFFFFFFF8u) | 1u;
            entry.m_nFlags2C &= ~1u;
            entry.m_bNeedsUpdate = 0;
        }
        else if (res == 0)
        {
            const float dx = ownerPos[0] - targetPos[0];
            const float dy = ownerPos[1] - targetPos[1];
            const float dz = ownerPos[2] - targetPos[2];
            const bool closeRange = (dx * dx + dy * dy + dz * dz) < Core::StaticRef<float>(0x00DCB2A0);
            entry.m_nStateFlags = (entry.m_nStateFlags & 0xFFFFFFF8u) | 2u;
            entry.m_bNeedsUpdate = 0;
            if (closeRange)
                entry.m_nFlags2C |= 1u;
            else
                entry.m_nFlags2C &= ~1u;
        }
    }
}

int32  CPedTargetting::VFunc01(void* otherPed, uint8 a3) { VFunc01_Ped_Impl(otherPed, a3); return 0; }
float  CPedTargetting::VFunc02()                           { return VFunc02_Ped_Impl(); }
uint8  CPedTargetting::VFunc03_Ped(int32 slotIdx, uint8 a3){ return VFunc03_Impl(slotIdx, a3); }
int32  CPedTargetting::VFunc04_Ped()                       { return VFunc04_Impl(); }
void** CPedTargetting::VFunc05_Ped(const int32* a2)        { return VFunc05_Impl(a2); }
void   CPedTargetting::VFunc06_Ped(int32 slotIdx)          { VFunc06_Impl(slotIdx); }
bool   CPedTargetting::VFunc07_Ped(void* otherPed)         { return VFunc07_Impl(otherPed); }
bool   CPedTargetting::VFunc08_Ped(void* otherPed)         { return VFunc08_Impl(otherPed); }
int32  CPedTargetting::VFunc09_Ped(int32 a2)               { return VFunc09_Impl(a2); }
bool   CPedTargetting::VFunc10(void* otherPed)             { return VFunc10_Ped_Impl(otherPed); }
bool   CPedTargetting::VFunc11(void* ped, void* targetPed) { return VFunc11_Ped_Impl(ped, targetPed); }
float  CPedTargetting::VFunc12(int32 a1, int32 a2)         { return VFunc12_Ped_Impl(a1, a2); }
void   CPedTargetting::VFunc13()                           { VFunc13_Impl(); }

void CPedTargetting::InjectHooks()
{
    Core::Hook::Install(0x00C87E70, &CPedTargetting::Destructor);
    Core::Hook::Install(0x00C87EF0, &CPedTargetting::VFunc13_Impl);
    Core::Hook::Install(0x00C88090, &CPedTargetting::VFunc04_Impl);
    Core::Hook::Install(0x00C88100, &CPedTargetting::VFunc07_Impl);
    Core::Hook::Install(0x00C88210, &CPedTargetting::VFunc08_Impl);
    Core::Hook::Install(0x00C88560, &CPedTargetting::VFunc09_Impl);
    Core::Hook::Install(0x00C88580, &CPedTargetting::VFunc10_Ped_Impl);
    Core::Hook::Install(0x00C885E0, &CPedTargetting::VFunc11_Ped_Impl);
    Core::Hook::Install(0x00C88630, &CPedTargetting::VFunc06_Impl);
    Core::Hook::Install(0x00C888B0, &CPedTargetting::VFunc02_Ped_Impl);
    Core::Hook::Install(0x00C89000, &CPedTargetting::Constructor);
    Core::Hook::Install(0x00C89070, &CPedTargetting::VFunc03_Impl);
    Core::Hook::Install(0x00C89AE0, &CPedTargetting::VFunc12_Ped_Impl);
    Core::Hook::Install(0x00C89B50, &CPedTargetting::VFunc05_Impl);
    Core::Hook::Install(0x00C89F20, &CPedTargetting::VFunc01_Ped_Impl);
    Core::Hook::Install(0x00C8A030, &CPedTargetting::ScalarDeletingDestructor_Impl);
}

// ============================================================================
// CWeaponHolsterInfo
// ============================================================================

CWeaponHolsterInfo::~CWeaponHolsterInfo()
{
    Destructor();
}

// 0x009A37D0
CWeaponHolsterInfo* __thiscall CWeaponHolsterInfo::Constructor()
{
    Core::Hook::CallMethod<void>(0x009A02C0, this);
    SetVTable(this, kVTable_CWeaponHolsterInfo);
    return this;
}

// 0x009A37E0
void __thiscall CWeaponHolsterInfo::Destructor()
{
    SetVTable(this, kVTable_CWeaponHolsterInfo);
    Core::Hook::CallMethod<void>(0x009A0300, this);
}

// 0x009A9B90
CWeaponHolsterInfo* __thiscall CWeaponHolsterInfo::ScalarDeletingDestructor_Impl(uint8 flags)
{
    Destructor();
    if ((flags & 1) != 0)
        Core::Hook::CallMethod<void>(0x00C79660, Core::StaticRef<void*>(0x01618014), this);
    return this;
}

// 0x00C8CAC0
int32 __thiscall CWeaponHolsterInfo::VFunc01_Impl()
{
    return 36;
}

int32 CWeaponHolsterInfo::VFunc01()           { return VFunc01_Impl(); }
int32 CWeaponHolsterInfo::VFunc02(int32 a1)   { return Core::Hook::CallMethod<int32>(0x00A1E350, this, a1); }
void  CWeaponHolsterInfo::VFunc03(int32 a1)   { Core::Hook::CallMethod<void>(0x00AAAF20, this, a1); }
void  CWeaponHolsterInfo::VFunc04(int32 a1)   { Core::Hook::CallMethod<void>(0x00AAAF20, this, a1); }
void  CWeaponHolsterInfo::VFunc05(int32 a1)   { Core::Hook::CallMethod<void>(0x00AAAF20, this, a1); }
bool  CWeaponHolsterInfo::VFunc06(void* a1)   { return Core::Hook::CallMethod<bool>(0x008B8740, this, a1); }
void  CWeaponHolsterInfo::VFunc07(int32 a1)   { Core::Hook::CallMethod<void>(0x00AAAF20, this, a1); }
int32 CWeaponHolsterInfo::VFunc08()           { return Core::Hook::CallMethod<int32>(0x007BDC00, this); }
int32 CWeaponHolsterInfo::VFunc09()           { return Core::Hook::CallMethod<int32>(0x007BDC00, this); }
int32 CWeaponHolsterInfo::VFunc10()           { return Core::Hook::CallMethod<int32>(0x007BDC00, this); }
bool  CWeaponHolsterInfo::VFunc11()           { return Core::Hook::CallMethod<bool>(0x004D7030, this); }
int32 CWeaponHolsterInfo::VFunc12()           { return Core::Hook::CallMethod<int32>(0x007BDC00, this); }
void  CWeaponHolsterInfo::VFunc13(int32 a1)   { Core::Hook::CallMethod<void>(0x00AAAF20, this, a1); }
bool  CWeaponHolsterInfo::VFunc14()           { return Core::Hook::CallMethod<bool>(0x004D7030, this); }
int32 CWeaponHolsterInfo::VFunc15()           { return Core::Hook::CallMethod<int32>(0x004EE420, this); }
int32 CWeaponHolsterInfo::VFunc16()           { return Core::Hook::CallMethod<int32>(0x004EE420, this); }

void CWeaponHolsterInfo::InjectHooks()
{
    Core::Hook::Install(0x009A37D0, &CWeaponHolsterInfo::Constructor);
    Core::Hook::Install(0x009A37E0, &CWeaponHolsterInfo::Destructor);
    Core::Hook::Install(0x009A9B90, &CWeaponHolsterInfo::ScalarDeletingDestructor_Impl);
    Core::Hook::Install(0x00C8CAC0, &CWeaponHolsterInfo::VFunc01_Impl);
}

// ============================================================================
// CMissionCleanup / CMissionCleanupNY
// ============================================================================

CMissionCleanup::~CMissionCleanup()
{
    SetVTable(this, kVTable_CMissionCleanup);
}

// 0x00926B80
CMissionCleanup* __thiscall CMissionCleanup::Constructor()
{
    SetVTable(this, kVTable_CMissionCleanup);
    Core::Hook::CallMethod<void>(0x00926620, this);
    return this;
}

// 0x00441E30
CMissionCleanup* __thiscall CMissionCleanup::ScalarDeletingDestructor_Impl(uint8 flags)
{
    SetVTable(this, kVTable_CMissionCleanup);
    if ((flags & 1) != 0)
        TlsFree(this);
    return this;
}

int32 CMissionCleanup::VFunc01(void* a1)
{
    return Core::Hook::CallMethod<int32>(0x009274C0, this, a1);
}

void CMissionCleanup::InjectHooks()
{
    Core::Hook::Install(0x00441E30, &CMissionCleanup::ScalarDeletingDestructor_Impl);
    Core::Hook::Install(0x00926B80, &CMissionCleanup::Constructor);
}

CMissionCleanupNY::~CMissionCleanupNY() = default;

// 0x00441E60
void* __cdecl CMissionCleanupNY::CreateInstance()
{
    void* mem = TlsAlloc(0x4E64u, 16u);
    if (mem)
    {
        auto* obj = Core::Hook::CallMethod<CMissionCleanup*>(0x00926B80, mem);
        SetVTable(obj, kVTable_CMissionCleanupNY);
        Core::StaticRef<void*>(0x01544AD0) = obj;
        return obj;
    }
    Core::StaticRef<void*>(0x01544AD0) = nullptr;
    return nullptr;
}

// 0x00441EB0
int32 __thiscall CMissionCleanupNY::VFunc01_Impl(void* a1)
{
    if (*reinterpret_cast<const uint8*>(reinterpret_cast<uintptr_t>(a1) + 0x94) != 0)
        Core::StaticRef<uint8>(0x00FC7F7E) = 1;
    return Core::Hook::CallMethod<int32>(0x009274C0, this, a1);
}

int32 CMissionCleanupNY::VFunc01(void* a1)
{
    return VFunc01_Impl(a1);
}

void CMissionCleanupNY::InjectHooks()
{
    Core::Hook::Install(0x00441E60, &CMissionCleanupNY::CreateInstance);
    Core::Hook::Install(0x00441EB0, &CMissionCleanupNY::VFunc01_Impl);
}

// ============================================================================
// CPedIntelligenceFactory / CPedIntelligenceFactoryNY
// ============================================================================

CPedIntelligenceFactory::~CPedIntelligenceFactory()
{
    Destructor();
}

// 0x00924DA0
CPedIntelligenceFactory* __thiscall CPedIntelligenceFactory::Constructor()
{
    SetVTable(this, kVTable_CPedIntelligenceFactory);
    return this;
}

// 0x00924DB0
void __thiscall CPedIntelligenceFactory::Destructor()
{
    SetVTable(this, kVTable_CPedIntelligenceFactory);
}

// 0x00924DC0
CPedIntelligenceFactory* __thiscall CPedIntelligenceFactory::ScalarDeletingDestructor_Impl(uint8 flags)
{
    Destructor();
    if ((flags & 1) != 0)
        Core::Hook::Call<void>(0x005B1C10, this);
    return this;
}

void* CPedIntelligenceFactory::Create(void* a1)
{
    return Core::Hook::CallMethod<void*>(0x00401210, this, a1);
}

void CPedIntelligenceFactory::InjectHooks()
{
    Core::Hook::Install(0x00924DA0, &CPedIntelligenceFactory::Constructor);
    Core::Hook::Install(0x00924DB0, &CPedIntelligenceFactory::Destructor);
    Core::Hook::Install(0x00924DC0, &CPedIntelligenceFactory::ScalarDeletingDestructor_Impl);
}

CPedIntelligenceFactoryNY::~CPedIntelligenceFactoryNY()
{
    Destructor();
}

// 0x00443AB0 (takes `this` in EDI via naked thunk)
CPedIntelligenceFactoryNY* __thiscall CPedIntelligenceFactoryNY::Constructor()
{
    CPedIntelligenceFactory::Constructor();
    SetVTable(this, kVTable_CPedIntelligenceFactoryNY);
    void* mem = TlsAlloc(0x1Cu, 16u);
    Core::StaticRef<void*>(0x018A82B0) = mem ? Core::Hook::CallMethod<void*>(0x0043AB00, mem) : nullptr;
    return this;
}

// 0x00443B30
void __thiscall CPedIntelligenceFactoryNY::Destructor()
{
    SetVTable(this, kVTable_CPedIntelligenceFactoryNY);
    void* obj = Core::StaticRef<void*>(0x018A82B0);
    if (obj)
    {
        Core::Hook::CallMethod<void>(0x00422000, obj);
        TlsFree(obj);
    }
    Core::StaticRef<void*>(0x018A82B0) = nullptr;
    CPedIntelligenceFactory::Destructor();
}

// 0x00443B00
CPedIntelligenceFactoryNY* __thiscall CPedIntelligenceFactoryNY::ScalarDeletingDestructor_Impl(uint8 flags)
{
    Destructor();
    if ((flags & 1) != 0 && this)
        TlsFree(this);
    return this;
}

// 0x00443B80
void* __thiscall CPedIntelligenceFactoryNY::Create_Impl(void* a1)
{
    void* pool = Core::Hook::Call<void*>(0x00443BA0);
    return pool ? Call_451A20(pool, a1) : nullptr;
}

void* CPedIntelligenceFactoryNY::Create(void* a1)
{
    return Create_Impl(a1);
}

void CPedIntelligenceFactoryNY::InjectHooks()
{
    Core::Hook::Install(0x00443AB0, &CPedIntelligenceFactoryNY_Constructor_Hook);
    Core::Hook::Install(0x00443B00, &CPedIntelligenceFactoryNY::ScalarDeletingDestructor_Impl);
    Core::Hook::Install(0x00443B30, &CPedIntelligenceFactoryNY::Destructor);
    Core::Hook::Install(0x00443B80, &CPedIntelligenceFactoryNY::Create_Impl);
}

// ============================================================================
// CPedFactory / CPedFactoryNY
// ============================================================================

CPedFactory::~CPedFactory()
{
    Destructor();
}

// 0x0096D400
CPedFactory* __thiscall CPedFactory::Constructor()
{
    SetVTable(this, kVTable_CPedFactory);
    Core::Hook::Call<void>(0x00439DE0);
    Core::Hook::Call<void>(0x00439E20);
    Core::Hook::Call<void>(0x00439EA0);
    Core::Hook::Call<void>(0x00439EE0);
    Core::Hook::Call<void>(0x00C89750);
    Core::Hook::Call<void>(0x009A6E90);
    auto* unk = Core::StaticRef<uint8*>(0x01711134);
    unk[0x19] = 1;
    return this;
}

// 0x0096D890
void __thiscall CPedFactory::Destructor()
{
    SetVTable(this, kVTable_CPedFactory);
    static constexpr uintptr_t kPoolAddrs[] = {
        0x018A82AC, 0x018A82B8, 0x018A82BC, 0x018A82A8, 0x01711134, 0x01618014
    };
    for (uintptr_t addr : kPoolAddrs)
    {
        void*& pool = Core::StaticRef<void*>(addr);
        if (pool)
        {
            Core::Hook::CallMethod<void>(0x008ACFA0, pool);
            Core::Hook::Call<void>(0x005B1C10, pool);
            pool = nullptr;
        }
    }
}

// 0x0096D960
CPedFactory* __thiscall CPedFactory::ScalarDeletingDestructor_Impl(uint8 flags)
{
    Destructor();
    if ((flags & 1) != 0)
        Core::Hook::Call<void>(0x005B1C10, this);
    return this;
}

// 0x0096D440
int32 __thiscall CPedFactory::VFunc03_Impl(void* entity)
{
    void* netObj = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(entity) + 0x6C);
    if (netObj)
        Core::Hook::CallMethod<void>(0x00475AA0, &Core::StaticRef<uint8>(0x018EDB70), netObj, 0, 0);
    Core::Hook::Call<void>(0x008173C0, entity, 0);
    return CallVTable<int32>(entity, 0, 1);
}

// 0x0096D480
int32 __thiscall CPedFactory::VFunc06_Impl(void* ped)
{
    const auto pedBase = reinterpret_cast<uintptr_t>(ped);
    *reinterpret_cast<uint32*>(pedBase + 0x264) |= 0x08000000u;

    void* netObj = *reinterpret_cast<void**>(pedBase + 0x6C);
    if (netObj)
    {
        const auto netBase = reinterpret_cast<uintptr_t>(netObj);
        if (*reinterpret_cast<const uint8*>(netBase + 0x0E) != 0)
            Core::Hook::CallMethod<void>(0x0049F4D0, netObj, 0);

        if (*reinterpret_cast<const uint8*>(pedBase + 0x219) != 0 &&
            (*reinterpret_cast<const uint8*>(netBase + 0x820) & 1u) != 0)
        {
            *reinterpret_cast<void**>(pedBase + 0x6C) = nullptr;
        }
        else
        {
            Core::Hook::CallMethod<void>(0x00475AA0, &Core::StaticRef<uint8>(0x018EDB70), netObj, 0, 0);
        }
    }

    Core::Hook::CallMethod<void>(0x009ABE10, reinterpret_cast<void*>(pedBase + 0x2B0));
    void* intel = *reinterpret_cast<void**>(pedBase + 0x224);
    if (intel)
        Core::Hook::CallMethod<void>(0x009C4DF0, intel, 0);

    *reinterpret_cast<uint32*>(pedBase + 0x260) &= ~1u;
    Core::Hook::CallMethod<void>(0x0089E270, ped, 0);
    Core::Hook::Call<void>(0x008173C0, ped, 0);
    return CallVTable<int32>(ped, 0, 1);
}

// 0x0096D5A0
int32 __thiscall CPedFactory::VFunc08_Impl(void* ped)
{
    const auto pedBase = reinterpret_cast<uintptr_t>(ped);
    void* netObj = *reinterpret_cast<void**>(pedBase + 0x6C);
    if (netObj)
    {
        if (*reinterpret_cast<const uint8*>(pedBase + 0x219) != 0 &&
            (*reinterpret_cast<const uint8*>(reinterpret_cast<uintptr_t>(netObj) + 0x820) & 1u) != 0)
        {
            *reinterpret_cast<void**>(pedBase + 0x6C) = nullptr;
        }
        else
        {
            Core::Hook::CallMethod<void>(0x00475AA0, &Core::StaticRef<uint8>(0x018EDB70), netObj, 0, 0);
        }
    }

    void* intel = *reinterpret_cast<void**>(pedBase + 0x224);
    Core::Hook::CallMethod<void>(0x009C4DF0, intel, 0);
    *reinterpret_cast<uint32*>(pedBase + 0x260) &= ~1u;

    if (Core::StaticRef<int32>(0x010D0170) == 1 ||
        Core::StaticRef<int32>(0x010E1984) != Core::StaticRef<int32>(0x00E3447C) ||
        Core::StaticRef<int32>(0x00F0E4A0) == 18)
    {
        const int32 slot = Core::StaticRef<int32>(0x00F1CC68);
        auto** playerInfos = &Core::StaticRef<void*>(0x011A7008);
        void* pInfo = playerInfos[slot];

        Core::Hook::Call<void>(0x008173C0, ped, 0);
        CallVTable<void>(ped, 0, 1);
        int32 res = Core::Hook::CallMethod<int32>(0x008786F0, pInfo, nullptr);
        if (pInfo)
        {
            const auto pInfoBase = reinterpret_cast<uintptr_t>(pInfo);
            Core::Hook::CallMethod<void>(0x00878AF0, pInfo);
            Core::Hook::CallMethod<void>(0x004475F0, reinterpret_cast<void*>(pInfoBase + 0x5BC));
            Core::Hook::CallMethod<void>(0x004475F0, reinterpret_cast<void*>(pInfoBase + 0x5B8));
            Core::Hook::CallMethod<void>(0x00920CA0, reinterpret_cast<void*>(pInfoBase + 0x60));
            res = Core::Hook::Call<int32>(0x005B1C10, pInfo);
            playerInfos[Core::StaticRef<int32>(0x00F1CC68)] = nullptr;
        }
        return res;
    }

    Core::Hook::Call<void>(0x008173C0, ped, 0);
    return CallVTable<int32>(ped, 0, 1);
}

void  CPedFactory::VFunc01()                                        { Core::Hook::CallMethod<void>(0x00401210, this); }
void  CPedFactory::VFunc02()                                        { Core::Hook::CallMethod<void>(0x00401210, this); }
int32 CPedFactory::VFunc03(void* entity)                            { return VFunc03_Impl(entity); }
void  CPedFactory::VFunc04()                                        { Core::Hook::CallMethod<void>(0x00401210, this); }
void  CPedFactory::VFunc05()                                        { Core::Hook::CallMethod<void>(0x00401210, this); }
int32 CPedFactory::VFunc06(void* ped)                               { return VFunc06_Impl(ped); }
void  CPedFactory::VFunc07()                                        { Core::Hook::CallMethod<void>(0x00401210, this); }
int32 CPedFactory::VFunc08(void* ped)                               { return VFunc08_Impl(ped); }
void  CPedFactory::VFunc09(int32 a1, int32 a2, int32 a3, int32 a4)  { Core::Hook::CallMethod<void>(0x00C71460, this, a1, a2, a3, a4); }

void CPedFactory::InjectHooks()
{
    Core::Hook::Install(0x0096D400, &CPedFactory::Constructor);
    Core::Hook::Install(0x0096D440, &CPedFactory::VFunc03_Impl);
    Core::Hook::Install(0x0096D480, &CPedFactory::VFunc06_Impl);
    Core::Hook::Install(0x0096D5A0, &CPedFactory::VFunc08_Impl);
    Core::Hook::Install(0x0096D890, &CPedFactory::Destructor);
    Core::Hook::Install(0x0096D960, &CPedFactory::ScalarDeletingDestructor_Impl);
}

CPedFactoryNY::~CPedFactoryNY() = default;

// 0x00439F20
CPedFactoryNY* __thiscall CPedFactoryNY::ScalarDeletingDestructor_Impl(uint8 flags)
{
    SetVTable(this, kVTable_CPedFactoryNY);
    CPedFactory::Destructor();
    if ((flags & 1) != 0)
        TlsFree(this);
    return this;
}

// 0x00439FF0
int32 __thiscall CPedFactoryNY::VFunc01_Impl(int32 a1, uint8 a2)
{
    return Core::Hook::CallMethod<int32>(0x0096D770, this, a1, a2);
}

// 0x00439F50
void* __thiscall CPedFactoryNY::VFunc02_Impl(int32 a1, int32 a2, uint8 a3)
{
    void* ped = Core::Hook::CallMethod<void*>(0x0096D6A0, this, a1, a2, a3);
    if (ped && CallVTable<int32>(ped, 52) != 0)
    {
        const int32 v5 = CallVTable<int32>(ped, 52);
        const int32 v6 = CallVTable<int32>(ped, 52);
        Core::Hook::Call<void>(0x008DCE50, ped, v6 + 0x80, v5, 0, 0, 0);
    }

    if (Core::Hook::CallMethod<float>(0x00833900, &Core::StaticRef<uint8>(0x011DC4B0)) == 0.0f && ped)
    {
        if (Core::Hook::CallMethod<bool>(0x009E6BD0, ped, false))
            *reinterpret_cast<uint8*>(reinterpret_cast<uintptr_t>(ped) + 0x63) = 0;
    }
    return ped;
}

// 0x0043A170
void* __thiscall CPedFactoryNY::VFunc04_Impl(int32 a1, int32 a2)
{
    return Orig_43A170(this, a1, a2);
}

// 0x0043A000
void* __thiscall CPedFactoryNY::VFunc05_Impl(void* a1, int32 a2, int32 a3, int32 a4, uint8 a5)
{
    if (*reinterpret_cast<const uint8*>(reinterpret_cast<uintptr_t>(a1) + 1) != 0 || a2 < 0)
        return nullptr;

    auto** modelInfos = &Core::StaticRef<void*>(0x015F73B0);
    void* modelInfo = modelInfos[a2];
    if (!modelInfo)
        return nullptr;

    uint16 tmp = 0;
    const uint32 modelType = *reinterpret_cast<const uint32*>(reinterpret_cast<uintptr_t>(modelInfo) + 0x90);
    void* peds = Core::Hook::CallMethod<void*>(0x0096D810, this, &tmp, a2);
    if (!peds)
        return nullptr;

    void* ped = (modelType == 2u) ? Call_43A490(this, a2, peds, a3) : Call_43A6A0(this, a2, peds, a3);
    if (!ped)
        return nullptr;

    const auto pedBase = reinterpret_cast<uintptr_t>(ped);
    *reinterpret_cast<uint32*>(pedBase + 0x260) |= 1u;

    if (static_cast<uint8>(a4) != 0 && Core::Hook::Call<bool>(0x00462F90))
    {
        uint8 netFlags = 0;
        if (a5)
            netFlags = Core::StaticRef<uint8>(0x018A82FD) ? 10 : 8;

        const bool created = Core::Hook::CallMethod<bool>(
            0x0043AB90, &Core::StaticRef<uint8>(0x018EDB70), ped, 0, static_cast<uint32>(netFlags), 0);
        if (!created && !a5)
        {
            CallVTable<void>(this, 6, ped);
            ped = nullptr;
        }
    }

    if (ped)
    {
        const uint32 pedData = *reinterpret_cast<const uint32*>(pedBase + 0x21C);
        Core::Hook::Call<void>(0x008DCE50, ped, pedData + 0x80, pedData, 0, 0, 0);
    }

    if (Core::Hook::CallMethod<float>(0x00833900, &Core::StaticRef<uint8>(0x011DC4B0)) == 0.0f && ped)
    {
        if (Core::Hook::CallMethod<bool>(0x009E6BD0, ped, false))
            *reinterpret_cast<uint8*>(pedBase + 0x63) = 0;
    }
    return ped;
}

// 0x0043A340
void* __thiscall CPedFactoryNY::VFunc07_Impl(uint8* a1, int32 a2, int32 a3, int32 a4, uint8 a5)
{
    void* pInfo = nullptr;
    void* ped = nullptr;
    const bool isNetOrSingle = (Core::StaticRef<int32>(0x010D0170) == 1) ||
                               (Core::StaticRef<int32>(0x010E1984) != -1) ||
                               (Core::StaticRef<int32>(0x00F0E4A0) == 18);

    if (isNetOrSingle)
    {
        const int32 slot = Core::Hook::Call<int32>(0x0081D090);
        auto** playerInfos = &Core::StaticRef<void*>(0x011A7008);
        pInfo = playerInfos[slot];
        if (!pInfo)
        {
            void* mem = TlsAlloc(0x5C0u, 16u);
            pInfo = mem ? Core::Hook::CallMethod<void*>(0x0087AB70, mem) : nullptr;
            *reinterpret_cast<uint8*>(reinterpret_cast<uintptr_t>(pInfo) + 0x4DA) = static_cast<uint8>(slot);
            playerInfos[slot] = pInfo;
        }
        Core::StaticRef<int32>(0x00F1CC68) = slot;
        void* peds = Core::Hook::CallMethod<void*>(0x0096D870, this, a1, a2, slot);
        ped = peds ? Call_43A6A0(this, a2, peds, a4) : nullptr;
        Core::Hook::CallMethod<void>(0x008786F0, pInfo, ped);
        *reinterpret_cast<int32*>(reinterpret_cast<uintptr_t>(pInfo) + 0x4DC) = 2;
    }
    else
    {
        void* peds = Core::Hook::CallMethod<void*>(0x0096D870, this, a1, a2, a3);
        ped = peds ? Call_43A6A0(this, a2, peds, a4) : nullptr;
    }

    *reinterpret_cast<uint32*>(reinterpret_cast<uintptr_t>(ped) + 0x260) |= 1u;

    if (isNetOrSingle && a1[0] == 0 && a1[1] != 0)
    {
        const void* src = Core::Hook::Call<const void*>(0x004675A0);
        if (src)
            std::memcpy(pInfo, src, 0x60u);
    }

    if (a5 && Core::Hook::Call<bool>(0x00462F90))
        Call_43AC90(ped, &Core::StaticRef<uint8>(0x018EDB70));

    return ped;
}

// 0x0043A720
int32 __thiscall CPedFactoryNY::VFunc09_Impl(void* ped, void* a2, int32 a3, uint8 a4)
{
    const auto pedBase = reinterpret_cast<uintptr_t>(ped);
    const auto pedData = reinterpret_cast<uintptr_t>(*reinterpret_cast<void**>(pedBase + 0x21C));
    const int32 type = *reinterpret_cast<const int32*>(pedData + 0x12C);

    void* task = nullptr;
    if (type == 0x10)
    {
        void* taskPool = Core::Hook::CallMethod<void*>(0x00439CB0, Core::StaticRef<void*>(0x0164B01C));
        if (taskPool)
            task = Call_TaskAlloc3(0x00449350, taskPool, a2, a3, a4);
    }
    else if (type == 0x11)
    {
        void* taskPool = Core::Hook::CallMethod<void*>(0x00439CB0, Core::StaticRef<void*>(0x0164B01C));
        if (taskPool)
            task = Call_TaskAlloc3(0x0044C020, taskPool, a2, a3, a4);
    }
    else
    {
        return type;
    }

    const auto intelBase = reinterpret_cast<uintptr_t>(*reinterpret_cast<void**>(pedBase + 0x224));
    return Core::Hook::CallMethod<int32>(0x009E58B0, reinterpret_cast<void*>(intelBase + 0x44), task, 4, 0);
}

int32  CPedFactoryNY::VFunc01_NY(int32 a1, uint8 a2)                             { return VFunc01_Impl(a1, a2); }
void*  CPedFactoryNY::VFunc02_NY(int32 a1, int32 a2, uint8 a3)                   { return VFunc02_Impl(a1, a2, a3); }
void*  CPedFactoryNY::VFunc04_NY(int32 a1, int32 a2)                             { return VFunc04_Impl(a1, a2); }
void*  CPedFactoryNY::VFunc05_NY(void* a1, int32 a2, int32 a3, int32 a4, uint8 a5){ return VFunc05_Impl(a1, a2, a3, a4, a5); }
void*  CPedFactoryNY::VFunc07_NY(uint8* a1, int32 a2, int32 a3, int32 a4, uint8 a5){ return VFunc07_Impl(a1, a2, a3, a4, a5); }
int32  CPedFactoryNY::VFunc09_NY(void* ped, void* a2, int32 a3, uint8 a4)        { return VFunc09_Impl(ped, a2, a3, a4); }

void CPedFactoryNY::InjectHooks()
{
    Core::Hook::Install(0x00439F20, &CPedFactoryNY::ScalarDeletingDestructor_Impl);
    Core::Hook::Install(0x00439F50, &CPedFactoryNY::VFunc02_Impl);
    Core::Hook::Install(0x00439FF0, &CPedFactoryNY::VFunc01_Impl);
    Core::Hook::Install(0x0043A000, &CPedFactoryNY::VFunc05_Impl);
    Core::Hook::InstallTrampoline(0x0043A170, reinterpret_cast<void*>(&Hook_43A170), reinterpret_cast<void**>(&Orig_43A170));
    Core::Hook::Install(0x0043A340, &CPedFactoryNY::VFunc07_Impl);
    Core::Hook::Install(0x0043A720, &CPedFactoryNY::VFunc09_Impl);
}

// ============================================================================
// CVehicleFactory / CVehicleFactoryNY
// ============================================================================

CVehicleFactory::~CVehicleFactory()
{
    Destructor();
}

// 0x00973950
CVehicleFactory* __thiscall CVehicleFactory::Constructor()
{
    SetVTable(this, kVTable_CVehicleFactory);
    Core::Hook::Call<void>(0x009D43A0);
    return this;
}

// 0x00973BE0
void __thiscall CVehicleFactory::Destructor()
{
    SetVTable(this, kVTable_CVehicleFactory);
    void*& pool = Core::StaticRef<void*>(0x01619240);
    if (pool)
    {
        Core::Hook::CallMethod<void>(0x008ACFA0, pool);
        Core::Hook::Call<void>(0x005B1C10, pool);
        pool = nullptr;
    }
}

// 0x00973C10
CVehicleFactory* __thiscall CVehicleFactory::ScalarDeletingDestructor_Impl(uint8 flags)
{
    Destructor();
    if ((flags & 1) != 0)
        Core::Hook::Call<void>(0x005B1C10, this);
    return this;
}

// 0x00973AA0
int32 __thiscall CVehicleFactory::VFunc02_Impl(void* veh)
{
    const auto vehBase = reinterpret_cast<uintptr_t>(veh);
    void* netObj = *reinterpret_cast<void**>(vehBase + 0x6C);
    if (netObj)
    {
        if (*reinterpret_cast<const uint8*>(reinterpret_cast<uintptr_t>(netObj) + 0x0E) != 0)
            Core::Hook::CallMethod<void>(0x0049F4D0, netObj, 0);
        Core::Hook::CallMethod<void>(0x00475AA0, &Core::StaticRef<uint8>(0x018EDB70), netObj, 0, 0);
    }

    *reinterpret_cast<uint8*>(vehBase + 0xF6B) &= ~0x20u;
    Core::Hook::Call<void>(0x008173C0, veh, 0);
    return CallVTable<int32>(veh, 0, 1);
}

// 0x00973990
uint8 __thiscall CVehicleFactory::VFunc05_Impl(const char* name, int32* outType, int32* outSubType)
{
    if (std::strcmp(name, "car") == 0)   { *outType = 0; *outSubType = 0; return 1; }
    if (std::strcmp(name, "bike") == 0)  { *outType = 1; *outSubType = 1; return 1; }
    if (std::strcmp(name, "boat") == 0)  { *outType = 2; *outSubType = 2; return 1; }
    if (std::strcmp(name, "train") == 0) { *outType = 3; *outSubType = 3; return 1; }
    if (std::strcmp(name, "heli") == 0)  { *outType = 4; *outSubType = 0; return 1; }
    if (std::strcmp(name, "plane") == 0) { *outType = 5; *outSubType = 0; return 1; }
    return 0;
}

void  CVehicleFactory::VFunc01()                                                         { Core::Hook::CallMethod<void>(0x00401210, this); }
int32 CVehicleFactory::VFunc02(void* veh)                                                { return VFunc02_Impl(veh); }
void  CVehicleFactory::VFunc03()                                                         { Core::Hook::CallMethod<void>(0x00401210, this); }
void  CVehicleFactory::VFunc04()                                                         { Core::Hook::CallMethod<void>(0x00401210, this); }
uint8 CVehicleFactory::VFunc05(const char* name, int32* outType, int32* outSubType)      { return VFunc05_Impl(name, outType, outSubType); }

void CVehicleFactory::InjectHooks()
{
    Core::Hook::Install(0x00973950, &CVehicleFactory::Constructor);
    Core::Hook::Install(0x00973990, &CVehicleFactory::VFunc05_Impl);
    Core::Hook::Install(0x00973AA0, &CVehicleFactory::VFunc02_Impl);
    Core::Hook::Install(0x00973BE0, &CVehicleFactory::Destructor);
    Core::Hook::Install(0x00973C10, &CVehicleFactory::ScalarDeletingDestructor_Impl);
}

CVehicleFactoryNY::~CVehicleFactoryNY() = default;

// 0x00443D30
CVehicleFactoryNY* __thiscall CVehicleFactoryNY::ScalarDeletingDestructor_Impl(uint8 flags)
{
    SetVTable(this, kVTable_CVehicleFactoryNY);
    CVehicleFactory::Destructor();
    if ((flags & 1) != 0)
        TlsFree(this);
    return this;
}

// 0x00443D60
void* __thiscall CVehicleFactoryNY::VFunc01_Impl(int32 modelIdx, int32 createdBy, const void* matrix, uint8 bNetwork)
{
    auto** modelInfos = &Core::StaticRef<void*>(0x015F73B0);
    void* modelInfo = modelInfos[modelIdx];
    if (!modelInfo)
        return nullptr;

    const int32 vehType = *reinterpret_cast<const int32*>(reinterpret_cast<uintptr_t>(modelInfo) + 0x6C);
    void* veh = Core::Hook::CallMethod<void*>(0x00973AF0, this, vehType, createdBy);
    if (!veh)
        return nullptr;

    const auto vehBase = reinterpret_cast<uintptr_t>(veh);
    *reinterpret_cast<uint8*>(vehBase + 0xF6B) |= 0x20u;

    if (matrix)
    {
        CallVTable<void>(veh, 1, matrix, 0, 0);
    }
    else
    {
        auto* m = *reinterpret_cast<float**>(vehBase + 0x20);
        const float one = Core::StaticRef<float>(0x00E93650);
        m[0] = one;  m[1] = 0.0f; m[2] = 0.0f;
        m[4] = 0.0f; m[5] = one;  m[6] = 0.0f;
        m[8] = 0.0f; m[9] = 0.0f; m[10] = one;
        m[12] = 0.0f; m[13] = 0.0f; m[14] = 0.0f;
    }

    CallVTable<void>(veh, 14, modelIdx);
    CallVTable<void>(veh, 54);

    if (bNetwork && Core::Hook::Call<bool>(0x00462F90))
    {
        uint8 netFlags = 0;
        if (createdBy == 2)
            netFlags = Core::StaticRef<uint8>(0x018A82FD) ? 10 : 8;

        const uint32 vType = *reinterpret_cast<const uint32*>(vehBase + 0x1354);
        bool ok = false;
        if (vType <= 5u)
        {
            ok = Core::Hook::CallMethod<bool>(
                0x00443FB0, &Core::StaticRef<uint8>(0x018EDB70), veh, 0, static_cast<uint32>(netFlags), 0);
        }
        if (!ok && createdBy != 2)
        {
            CallVTable<void>(this, 2, veh);
            veh = nullptr;
        }
    }

    if (Core::Hook::CallMethod<float>(0x00833900, &Core::StaticRef<uint8>(0x011DC4B0)) == 0.0f && veh)
    {
        if (Core::Hook::CallMethod<bool>(0x009E6BD0, veh, false))
            *reinterpret_cast<uint8*>(reinterpret_cast<uintptr_t>(veh) + 0x63) = 0;
    }
    return veh;
}

// 0x00443F50
int32 __thiscall CVehicleFactoryNY::VFunc03_Impl(int32 /*a1*/)
{
    return Core::StaticRef<int32>(0x0108E010);
}

// 0x00443F60
int32 __thiscall CVehicleFactoryNY::VFunc04_Impl(int32 idx)
{
    return (&Core::StaticRef<int32>(0x0108E010))[idx];
}

// 0x00443F70
uint8 __thiscall CVehicleFactoryNY::VFunc05_NY_Impl(const char* name, int32* outType, int32* outSubType)
{
    if (std::strcmp(name, "bmx") == 0)
    {
        *outType = 6;
        *outSubType = 1;
    }
    return CVehicleFactory::VFunc05_Impl(name, outType, outSubType);
}

void* CVehicleFactoryNY::VFunc01_NY(int32 modelIdx, int32 createdBy, const void* matrix, uint8 bNetwork)
{
    return VFunc01_Impl(modelIdx, createdBy, matrix, bNetwork);
}
int32 CVehicleFactoryNY::VFunc03_NY(int32 a1)  { return VFunc03_Impl(a1); }
int32 CVehicleFactoryNY::VFunc04_NY(int32 idx) { return VFunc04_Impl(idx); }
uint8 CVehicleFactoryNY::VFunc05(const char* name, int32* outType, int32* outSubType)
{
    return VFunc05_NY_Impl(name, outType, outSubType);
}

void CVehicleFactoryNY::InjectHooks()
{
    Core::Hook::Install(0x00443D30, &CVehicleFactoryNY::ScalarDeletingDestructor_Impl);
    Core::Hook::Install(0x00443D60, &CVehicleFactoryNY::VFunc01_Impl);
    Core::Hook::Install(0x00443F50, &CVehicleFactoryNY::VFunc03_Impl);
    Core::Hook::Install(0x00443F60, &CVehicleFactoryNY::VFunc04_Impl);
    Core::Hook::Install(0x00443F70, &CVehicleFactoryNY::VFunc05_NY_Impl);
}

// ============================================================================
// Module Registration
// ============================================================================

namespace FactoriesMisc
{
    void InjectHooks()
    {
        Core::Hook::InstallWithOrig(0x0041F480, &Hook_41F480, &Orig_41F480);

        CPedDamageResponse::InjectHooks();
        CTargetting::InjectHooks();
        CPedTargetting::InjectHooks();
        CWeaponHolsterInfo::InjectHooks();
        CMissionCleanup::InjectHooks();
        CMissionCleanupNY::InjectHooks();
        CPedIntelligenceFactory::InjectHooks();
        CPedIntelligenceFactoryNY::InjectHooks();
        CPedFactory::InjectHooks();
        CPedFactoryNY::InjectHooks();
        CVehicleFactory::InjectHooks();
        CVehicleFactoryNY::InjectHooks();

        Core::Log::Info("[FactoriesMisc] Hooks installed.");
    }
}
