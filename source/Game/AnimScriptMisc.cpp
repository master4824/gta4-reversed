#include "StdInc.h"
#include "Game/AnimScriptMisc.h"
#include "Core/Hook.h"
#include "Core/Log.h"

#include <intrin.h>

namespace Game
{

namespace
{

constexpr uintptr_t VTABLE_CAnimAssociations   = 0x00D77B24;
constexpr uintptr_t VTABLE_CAnimAssociationsNY = 0x00E9ED28;
constexpr uintptr_t VTABLE_CScriptCommands     = 0x00E9ED38;
constexpr uintptr_t VTABLE_CScriptCommandsNY   = 0x00E9ED44;

inline void RageTlsFree(void* ptr)
{
    if (!ptr)
        return;
    // fs:[0x2C] -> TLS pointer array -> [0] -> +0x08 sysMemAllocator -> vtable[3] (+0x0C) Free
    const uintptr_t tlsArray = __readfsdword(0x2C);
    const uintptr_t tlsBlock = *reinterpret_cast<const uintptr_t*>(tlsArray);
    void* allocator = *reinterpret_cast<void**>(tlsBlock + 8);
    using FreeFn = void(__thiscall*)(void*, void*);
    (*reinterpret_cast<FreeFn**>(allocator))[3](allocator, ptr);
}

inline uint8_t RegisterNative(uint32_t hash, uintptr_t idaFnAddr)
{
    const uint8_t ok = Core::Hook::CallStdcall<uint8_t>(0x005A7720, hash, reinterpret_cast<void*>(Core::Rebase(idaFnAddr)));
    if (!ok)
        Core::Hook::Call<int>(0x005A8CB0, "SCRT50", hash, 0);
    return ok;
}

} // namespace

// ============================================================================
// CAnimAssociations / CAnimAssociationsNY
// ============================================================================

// 0x0092EE50
CAnimAssociations* CAnimAssociations::Ctor_Impl()
{
    m_vftable = reinterpret_cast<void*>(Core::Rebase(VTABLE_CAnimAssociations));
    return this;
}

// 0x0092EE60
void CAnimAssociations::Dtor_Impl()
{
    m_vftable = reinterpret_cast<void*>(Core::Rebase(VTABLE_CAnimAssociations));
}

// 0x0092F320
CAnimAssociations* CAnimAssociations::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Dtor_Impl();
    if ((flags & 1) != 0)
        Core::Hook::Call<void>(0x005B1C10, this);
    return this;
}

// 0x0092FB30
int CAnimAssociations::Shutdown_Impl()
{
    const int32_t count = Core::StaticRef<int32_t>(0x01548F84);
    for (int32_t i = 0; i < count; ++i)
    {
        const uintptr_t base = Core::StaticRef<uintptr_t>(0x01548F90);
        void** ppEntry = reinterpret_cast<void**>(base + static_cast<uintptr_t>(i) * 0x58u + 0x40u);
        if (*ppEntry)
        {
            Core::Hook::Call<void>(0x005B1C10, *ppEntry);
            const uintptr_t base2 = Core::StaticRef<uintptr_t>(0x01548F90);
            *reinterpret_cast<void**>(base2 + static_cast<uintptr_t>(i) * 0x58u + 0x40u) = nullptr;
        }
    }

    const int res = Core::Hook::Call<int>(0x005B1C10, Core::StaticRef<void*>(0x01548F90));
    Core::StaticRef<void*>(0x01548F90)     = nullptr;
    Core::StaticRef<uint16_t>(0x01548F94)  = 0;
    Core::StaticRef<uint16_t>(0x01548F96)  = 0;
    Core::StaticRef<int32_t>(0x01548F84)   = 0;
    return res;
}

// 0x00443C20
CAnimAssociationsNY* CAnimAssociationsNY::ScalarDeletingDtor_Impl(uint8_t flags)
{
    CAnimAssociations::Dtor_Impl();
    if ((flags & 1) != 0)
        RageTlsFree(this);
    return this;
}

// 0x00443C50
int CAnimAssociationsNY::Init_Impl()
{
    Core::Hook::CallMethod<void>(0x00931120, this);

    void* animNames = &Core::StaticRef<void*>(0x00F29BF8);
    void* animFlags = &Core::StaticRef<uint8_t>(0x00F298E8);

    Core::Hook::CallMethod<int>(0x00930F70, this, 0x8C, "move_cop_search", "move_cop_search", Core::StaticRef<uint32_t>(0x00F29BF4), animNames, animFlags, 1, 2, 4, static_cast<uint8_t>(0));
    Core::Hook::CallMethod<int>(0x00930F70, this, 0x8D, "move_f@cower",    "move_f@cower",    Core::StaticRef<uint32_t>(0x00F29BF4), animNames, animFlags, 1, 2, 4, static_cast<uint8_t>(0));
    return Core::Hook::CallMethod<int>(0x00930F70, this, 0x8E, "move_m@cower", "move_m@cower", Core::StaticRef<uint32_t>(0x00F29BF4), animNames, animFlags, 1, 2, 4, static_cast<uint8_t>(0));
}

// ============================================================================
// CScriptCommands / CScriptCommandsNY
// ============================================================================

// 0x00443CF0
CScriptCommands* CScriptCommands::ScalarDeletingDtor_Impl(uint8_t flags)
{
    m_vftable = reinterpret_cast<void*>(Core::Rebase(VTABLE_CScriptCommands));
    if ((flags & 1) != 0)
        RageTlsFree(this);
    return this;
}

// 0x00443D20
int CScriptCommandsNY::RegisterCommands_Impl()
{
    Core::Hook::Call<int>(0x004521C0);

    RegisterNative(799951982u,  0x00453760);
    RegisterNative(2025945457u, 0x00453780);
    RegisterNative(1448807486u, 0x004537C0);
    RegisterNative(501244669u,  0x00453800);
    RegisterNative(167585011u,  0x00453850);
    RegisterNative(1440628974u, 0x00453890);
    RegisterNative(413280996u,  0x004538B0);
    RegisterNative(1963728087u, 0x004538F0);
    RegisterNative(1903910651u, 0x00453910);
    RegisterNative(203184923u,  0x00453940);
    RegisterNative(1600028473u, 0x00453970);
    RegisterNative(1789277045u, 0x004539D0);
    RegisterNative(1397057328u, 0x004539F0);
    RegisterNative(833059184u,  0x00453A10);
    RegisterNative(1053556870u, 0x00453A20);
    RegisterNative(1979462895u, 0x00453A40);
    RegisterNative(2125923193u, 0x00453A60);
    return RegisterNative(1928071846u, 0x00453A80);
}

// ============================================================================
// Hook Installation
// ============================================================================

void AnimScriptMisc::InstallHooks()
{
    // 0x0041F480: harici ??_7CPedFactoryNY@@6B@, ??_7CVehicleFactoryNY@@6B@, ??_7CEventFactoryNY@@6B@
    // vtable adresleri pakette bulunmadigi icin orijinale delege edildi.

    Core::Hook::Install(0x00443C20, &CAnimAssociationsNY::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00443C50, &CAnimAssociationsNY::Init_Impl);
    Core::Hook::Install(0x0092EE50, &CAnimAssociations::Ctor_Impl);
    Core::Hook::Install(0x0092EE60, &CAnimAssociations::Dtor_Impl);
    Core::Hook::Install(0x0092F320, &CAnimAssociations::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x0092FB30, &CAnimAssociations::Shutdown_Impl);

    Core::Hook::Install(0x00443CF0, &CScriptCommands::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00443D20, &CScriptCommandsNY::RegisterCommands_Impl);

    Core::Log::Info("AnimScriptMisc: Hooks installed.");
}

} // namespace Game
