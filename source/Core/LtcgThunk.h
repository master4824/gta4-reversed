#pragma once

#include <bit>
#include <cstdint>

namespace Core::Bisect
{
    struct Entry
    {
        const char* name;
        uint32_t addr;
        volatile uint8_t* pEnabled;
    };

    void Register(const char* name, uint32_t addr, volatile uint8_t* pEnabled);
    int Count();
    const Entry& Get(int index);
    void SetRange(int lo, int hi, bool enabled);
    void EnableAll();
    void DisableAll();
}

// Internal argument push helpers for __declspec(naked) LTCG-safe thunks
#define LTCG_PUSH_ARGS_0()
#define LTCG_PUSH_ARGS_1() __asm { push dword ptr [ebp+8] }
#define LTCG_PUSH_ARGS_2() __asm { push dword ptr [ebp+12] } __asm { push dword ptr [ebp+8] }
#define LTCG_PUSH_ARGS_3() __asm { push dword ptr [ebp+16] } __asm { push dword ptr [ebp+12] } __asm { push dword ptr [ebp+8] }
#define LTCG_PUSH_ARGS_4() __asm { push dword ptr [ebp+20] } __asm { push dword ptr [ebp+16] } __asm { push dword ptr [ebp+12] } __asm { push dword ptr [ebp+8] }
#define LTCG_PUSH_ARGS_5() __asm { push dword ptr [ebp+24] } __asm { push dword ptr [ebp+20] } __asm { push dword ptr [ebp+16] } __asm { push dword ptr [ebp+12] } __asm { push dword ptr [ebp+8] }
#define LTCG_PUSH_ARGS_6() __asm { push dword ptr [ebp+28] } __asm { push dword ptr [ebp+24] } __asm { push dword ptr [ebp+20] } __asm { push dword ptr [ebp+16] } __asm { push dword ptr [ebp+12] } __asm { push dword ptr [ebp+8] }

// Return handling helpers
#define LTCG_RET_VOID_POST()
#define LTCG_RET_INT_POST()
#define LTCG_RET_FLOAT_POST()
#define LTCG_RET_BOOL_POST()  __asm { movzx eax, al }

#define LTCG_RET_VOID_EAX()   __asm { pop eax }
#define LTCG_RET_FLOAT_EAX()  __asm { pop eax }
#define LTCG_RET_INT_EAX()    __asm { add esp, 4 }
#define LTCG_RET_BOOL_EAX()   __asm { add esp, 4 }

#define LTCG_RET_INSN_0() __asm { ret }
#define LTCG_RET_INSN_1() __asm { ret 4 }
#define LTCG_RET_INSN_2() __asm { ret 8 }
#define LTCG_RET_INSN_3() __asm { ret 12 }
#define LTCG_RET_INSN_4() __asm { ret 16 }
#define LTCG_RET_INSN_5() __asm { ret 20 }
#define LTCG_RET_INSN_6() __asm { ret 24 }

// Universal LTCG-safe full-volatile thunk + live bisection gate:
// - Saves/restores ECX, EDX, XMM0..XMM7 (via movups, safe on unaligned ESP)
// - Saves/restores EAX for VOID and FLOAT (ST(0)) returns
// - Zero-extends AL->EAX for BOOL returns
// - Branches to s_orig_<Name> if s_enabled_<Name> == 0 (zero-restart live bisection)
#define DEFINE_LTCG_FULL_THUNK(Name, ArgCount, RetKind)                  \
    static void* s_target_##Name = nullptr;                              \
    static void* s_orig_##Name = nullptr;                                \
    static volatile uint8_t s_enabled_##Name = 1;                        \
    static __declspec(naked) void Thunk_##Name()                         \
    {                                                                    \
        __asm { cmp byte ptr [s_enabled_##Name], 0 }                     \
        __asm { jne do_hook_##Name }                                     \
        __asm { jmp dword ptr [s_orig_##Name] }                          \
    do_hook_##Name:                                                      \
        __asm { push ebp }                                               \
        __asm { mov ebp, esp }                                           \
        __asm { push eax }                                               \
        __asm { push ecx }                                               \
        __asm { push edx }                                               \
        __asm { sub esp, 0x80 }                                          \
        __asm { movups [esp+0x00], xmm0 }                                \
        __asm { movups [esp+0x10], xmm1 }                                \
        __asm { movups [esp+0x20], xmm2 }                                \
        __asm { movups [esp+0x30], xmm3 }                                \
        __asm { movups [esp+0x40], xmm4 }                                \
        __asm { movups [esp+0x50], xmm5 }                                \
        __asm { movups [esp+0x60], xmm6 }                                \
        __asm { movups [esp+0x70], xmm7 }                                \
        LTCG_PUSH_ARGS_##ArgCount()                                      \
        __asm { mov ecx, dword ptr [ebp-8] }                             \
        __asm { call dword ptr [s_target_##Name] }                       \
        LTCG_RET_##RetKind##_POST()                                      \
        __asm { movups xmm0, [esp+0x00] }                                \
        __asm { movups xmm1, [esp+0x10] }                                \
        __asm { movups xmm2, [esp+0x20] }                                \
        __asm { movups xmm3, [esp+0x30] }                                \
        __asm { movups xmm4, [esp+0x40] }                                \
        __asm { movups xmm5, [esp+0x50] }                                \
        __asm { movups xmm6, [esp+0x60] }                                \
        __asm { movups xmm7, [esp+0x70] }                                \
        __asm { add esp, 0x80 }                                          \
        __asm { pop edx }                                                \
        __asm { pop ecx }                                                \
        LTCG_RET_##RetKind##_EAX()                                       \
        __asm { pop ebp }                                                \
        LTCG_RET_INSN_##ArgCount()                                       \
    }

#define DEFINE_BISECT_GATE(Name)                                         \
    static void* s_target_##Name = nullptr;                              \
    static void* s_orig_##Name = nullptr;                                \
    static volatile uint8_t s_enabled_##Name = 1;                        \
    static __declspec(naked) void Thunk_##Name()                         \
    {                                                                    \
        __asm { cmp byte ptr [s_enabled_##Name], 0 }                     \
        __asm { jne do_hook_##Name }                                     \
        __asm { jmp dword ptr [s_orig_##Name] }                          \
    do_hook_##Name:                                                      \
        __asm { jmp dword ptr [s_target_##Name] }                        \
    }

#define INSTALL_LTCG_HOOK(Addr, Name, MethodPtr, DisplayName)            \
    do {                                                                 \
        s_target_##Name = std::bit_cast<void*>(MethodPtr);               \
        Core::Hook::InstallTrampoline((Addr), reinterpret_cast<void*>(&Thunk_##Name), &s_orig_##Name); \
        Core::Bisect::Register((DisplayName), (Addr), &s_enabled_##Name); \
    } while (0)

#define INSTALL_LTCG_VTABLE_HOOK(VtblAddr, Slot, OrigAddr, Name, MethodPtr, DisplayName) \
    do {                                                                 \
        s_target_##Name = std::bit_cast<void*>(MethodPtr);               \
        s_orig_##Name = reinterpret_cast<void*>(Core::Rebase(OrigAddr)); \
        PatchVtableSlot((VtblAddr), (Slot), &Thunk_##Name);              \
        Core::Bisect::Register((DisplayName), (OrigAddr), &s_enabled_##Name); \
    } while (0)
