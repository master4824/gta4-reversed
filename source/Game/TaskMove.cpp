#include "StdInc.h"
#include "Game/TaskMove.h"

#include "Core/Hook.h"
#include "Core/Log.h"

namespace
{
    // Original binary vtable addresses (pre-rebase)
    constexpr uintptr_t kVTable_CTaskMoveInterface          = 0x00D871E8;
    constexpr uintptr_t kVTable_CTaskSimpleMove_Interface   = 0x00D8731C; // +0x14
    constexpr uintptr_t kVTable_CTaskSimpleMove             = 0x00D87354; // +0x00
    constexpr uintptr_t kVTable_CTaskComplexMove_Interface  = 0x00D873A8; // +0x14
    constexpr uintptr_t kVTable_CTaskComplexMove            = 0x00D873E4; // +0x00

    // External routines & globals directly referenced in TaskMove_pack.md ASM (IDA addresses)
    constexpr uintptr_t kAddr_OperatorDelete                = 0x005B1C10; // __cdecl void(void*)
    constexpr uintptr_t kAddr_TaskPool_Delete               = 0x00448300; // __thiscall void(void* pPool, void* pTask)
    constexpr uintptr_t kAddr_g_pTaskPool                   = 0x0164B01C; // void* (CTask::ms_pTaskPool)
    constexpr uintptr_t kAddr_CTaskSimple_Ctor              = 0x00A28AD0; // __thiscall CTaskSimple*(CTaskSimple*)
    constexpr uintptr_t kAddr_CTaskSimple_Dtor              = 0x00A28AE0; // __thiscall void(CTaskSimple*)
    constexpr uintptr_t kAddr_CTaskComplex_Ctor             = 0x00A28AF0; // __thiscall CTaskComplex*(CTaskComplex*)
    constexpr uintptr_t kAddr_CTaskComplex_Dtor             = 0x00A28B00; // __thiscall void(CTaskComplex*)

    constexpr uintptr_t kCTaskMoveInterfaceOffset           = 0x14;

    template <typename Ret, typename... Args>
    inline Ret CallVTable(void* obj, size_t slotIdx, Args... args)
    {
        auto* vtable = *reinterpret_cast<uintptr_t**>(obj);
        using Fn = Ret(__thiscall*)(void*, Args...);
        return reinterpret_cast<Fn>(vtable[slotIdx])(obj, args...);
    }

    // ------------------------------------------------------------------------
    // Free helper forwarders for MSVC inline ASM and 4-byte hook installation
    // ------------------------------------------------------------------------
    float __cdecl Helper_GetMoveBlendRatioFromMoveState(int32_t nMoveState)
    {
        return CTaskMoveInterface::GetMoveBlendRatioFromMoveState(nMoveState);
    }

    int32_t __cdecl Helper_GetMoveStateFromMoveBlendRatio(float fMoveBlendRatio)
    {
        return CTaskMoveInterface::GetMoveStateFromMoveBlendRatio(fMoveBlendRatio);
    }

    void __fastcall Helper_CTaskMoveInterface_SetMoveBlendRatio(
        CTaskMoveInterface* pThis, void* /*edx*/, float fMoveBlendRatio, uint8_t nFlag)
    {
        pThis->SetMoveBlendRatio_Impl(fMoveBlendRatio, nFlag);
    }

    int32_t __fastcall Helper_CTaskSimpleMove_IsMoving(const CTaskSimpleMove* pThis)
    {
        return pThis->IsMoving_Impl();
    }

    int32_t __fastcall Helper_CTaskComplexMove_IsMoving(const CTaskComplexMove* pThis)
    {
        return pThis->IsMoving_Impl();
    }

    CTaskSimpleMove* __fastcall Helper_CTaskSimpleMove_CtorFromMoveState(
        CTaskSimpleMove* pThis, void* /*edx*/, int32_t nMoveState)
    {
        return pThis->CtorFromMoveState_Impl(nMoveState);
    }

    CTaskSimpleMove* __fastcall Helper_CTaskSimpleMove_CtorFromBlendRatio(
        CTaskSimpleMove* pThis, void* /*edx*/, float fMoveBlendRatio)
    {
        return pThis->CtorFromBlendRatio_Impl(fMoveBlendRatio);
    }

    void __fastcall Helper_CTaskSimpleMove_Dtor(CTaskSimpleMove* pThis)
    {
        pThis->Dtor_Impl();
    }

    CTaskSimpleMove* __fastcall Helper_CTaskSimpleMove_ScalarDeletingDestructor(
        CTaskSimpleMove* pThis, void* /*edx*/, uint8_t nFlags)
    {
        return pThis->ScalarDeletingDestructor_Impl(nFlags);
    }

    CTaskComplexMove* __fastcall Helper_CTaskComplexMove_CtorFromBlendRatio(
        CTaskComplexMove* pThis, void* /*edx*/, float fMoveBlendRatio)
    {
        return pThis->CtorFromBlendRatio_Impl(fMoveBlendRatio);
    }

    void __fastcall Helper_CTaskComplexMove_Dtor(CTaskComplexMove* pThis)
    {
        pThis->Dtor_Impl();
    }

    CTaskComplexMove* __fastcall Helper_CTaskComplexMove_ScalarDeletingDestructor(
        CTaskComplexMove* pThis, void* /*edx*/, uint8_t nFlags)
    {
        return pThis->ScalarDeletingDestructor_Impl(nFlags);
    }

    CTaskMoveInterface* __fastcall Helper_CTaskComplexMove_SetMoveBlendRatioForAllSubTasks(
        CTaskComplexMove* pThis, void* /*edx*/, float fMoveBlendRatio)
    {
        return pThis->SetMoveBlendRatioForAllSubTasks_Impl(fMoveBlendRatio);
    }

    // ------------------------------------------------------------------------
    // __declspec(naked) thunks preserving ECX/EDX for leaf/LTCG routines
    // ------------------------------------------------------------------------

    // 0x00A28620 (sub_A28620): __cdecl leaf, preserves ECX & EDX
    __declspec(naked) void Hook_GetMoveBlendRatioFromMoveState()
    {
        __asm
        {
            push ecx
            push edx
            push dword ptr [esp + 12]
            call Helper_GetMoveBlendRatioFromMoveState
            add  esp, 4
            pop  edx
            pop  ecx
            ret
        }
    }

    // 0x00A28660 (sub_A28660): __cdecl leaf, preserves ECX & EDX
    __declspec(naked) void Hook_GetMoveStateFromMoveBlendRatio()
    {
        __asm
        {
            push ecx
            push edx
            push dword ptr [esp + 12]
            call Helper_GetMoveStateFromMoveBlendRatio
            add  esp, 4
            pop  edx
            pop  ecx
            ret
        }
    }

    // 0x00A28850 (sub_A28850): __thiscall leaf, preserves ECX & EDX
    __declspec(naked) void Hook_CTaskSimpleMove_IsMoving()
    {
        __asm
        {
            push ecx
            push edx
            call Helper_CTaskSimpleMove_IsMoving
            pop  edx
            pop  ecx
            ret
        }
    }

    // 0x00A28870 (sub_A28870): __thiscall leaf, preserves ECX & EDX
    __declspec(naked) void Hook_CTaskComplexMove_IsMoving()
    {
        __asm
        {
            push ecx
            push edx
            call Helper_CTaskComplexMove_IsMoving
            pop  edx
            pop  ecx
            ret
        }
    }

    // 0x00A28890 (sub_A28890): __thiscall leaf (retn 8), preserves ECX & EDX
    __declspec(naked) void Hook_CTaskMoveInterface_SetMoveBlendRatio()
    {
        __asm
        {
            push ecx
            push edx
            push dword ptr [esp + 16] // arg1: uint8_t nFlag
            push dword ptr [esp + 16] // arg0: float fMoveBlendRatio
            call Helper_CTaskMoveInterface_SetMoveBlendRatio
            pop  edx
            pop  ecx
            ret  8
        }
    }

    // ------------------------------------------------------------------------
    // __declspec(naked) multiple-inheritance vtable adjustor{20} thunks
    // ------------------------------------------------------------------------

    // 0x00A28B70 (sub_A28B70): VTable 0x00D8731C slot[0] -> sub ecx, 0x14; jmp 0x00A28D20
    __declspec(naked) void Hook_CTaskSimpleMove_ScalarDeletingDestructor_Adjustor20()
    {
        __asm
        {
            sub ecx, 0x14
            jmp Helper_CTaskSimpleMove_ScalarDeletingDestructor
        }
    }

    // 0x00A28C20 (sub_A28C20): VTable 0x00D873A8 slot[0] -> sub ecx, 0x14; jmp 0x00A28D50
    __declspec(naked) void Hook_CTaskComplexMove_ScalarDeletingDestructor_Adjustor20()
    {
        __asm
        {
            sub ecx, 0x14
            jmp Helper_CTaskComplexMove_ScalarDeletingDestructor
        }
    }
} // namespace

// ============================================================================
// CTaskMoveInterface
// ============================================================================

CTaskMoveInterface::~CTaskMoveInterface() = default;

void CTaskMoveInterface::SetMoveBlendRatio(float fMoveBlendRatio, uint8_t nFlag)
{
    SetMoveBlendRatio_Impl(fMoveBlendRatio, nFlag);
}

void CTaskMoveInterface::VFunc02_0x00435650() {}
void CTaskMoveInterface::VFunc03_0x004542F0() {}
void CTaskMoveInterface::VFunc04_0x00454320() {}
void CTaskMoveInterface::VFunc05_0x00454340() {}
void CTaskMoveInterface::VFunc06_0x00401210() {}
void CTaskMoveInterface::VFunc07_0x00401210() {}
void CTaskMoveInterface::VFunc08_0x00401210() {}
void CTaskMoveInterface::VFunc09_0x00491800() {}
void CTaskMoveInterface::VFunc10_0x00AAAF20() {}
void CTaskMoveInterface::VFunc11_0x00AAAF20() {}
void CTaskMoveInterface::VFunc12_0x00550FF0() {}

// 0x00A28600 — sub_A28600 (CTaskMoveInterface::`scalar deleting destructor')
CTaskMoveInterface* CTaskMoveInterface::ScalarDeletingDestructor_Impl(uint8_t nFlags)
{
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(kVTable_CTaskMoveInterface);
    if ((nFlags & 1u) != 0)
    {
        // External __cdecl operator delete (sub_5B1C10)
        Core::Hook::Call<void>(kAddr_OperatorDelete, this);
    }
    return this;
}

// 0x00A28620 — sub_A28620
float __cdecl CTaskMoveInterface::GetMoveBlendRatioFromMoveState(int32_t nMoveState)
{
    switch (nMoveState)
    {
    case PEDMOVE_WALK:
        return MOVEBLENDRATIO_WALK;   // 1.0f
    case PEDMOVE_RUN:
        return MOVEBLENDRATIO_RUN;    // 2.0f
    case PEDMOVE_SPRINT:
        return MOVEBLENDRATIO_SPRINT; // 3.0f
    default:
        return MOVEBLENDRATIO_STILL;  // 0.0f
    }
}

// 0x00A28660 — sub_A28660
int32_t __cdecl CTaskMoveInterface::GetMoveStateFromMoveBlendRatio(float fMoveBlendRatio)
{
    if (fMoveBlendRatio >= 3.0f)
        return PEDMOVE_SPRINT; // 4
    if (fMoveBlendRatio >= 1.5f)
        return PEDMOVE_RUN;    // 3
    if (fMoveBlendRatio > 0.0f)
        return PEDMOVE_WALK;   // 2
    return PEDMOVE_STILL;      // 1
}

// 0x00A28890 — sub_A28890 (VTable 0x00D871E8 slot[1] +0x04)
void CTaskMoveInterface::SetMoveBlendRatio_Impl(float fMoveBlendRatio, uint8_t nFlag)
{
    float fClamped = fMoveBlendRatio;
    if (fClamped < MOVEBLENDRATIO_STILL)
        fClamped = MOVEBLENDRATIO_STILL;
    else if (fClamped > MOVEBLENDRATIO_SPRINT)
        fClamped = MOVEBLENDRATIO_SPRINT;

    m_fMoveBlendRatio = fClamped;
    m_nFlags = (m_nFlags & ~1u) | (static_cast<uint32_t>(nFlag) & 1u);
}

void CTaskMoveInterface::InstallHooks()
{
    Core::Hook::Install(0x00A28600, &CTaskMoveInterface::ScalarDeletingDestructor_Impl);
    Core::Hook::Install(0x00A28620, &Hook_GetMoveBlendRatioFromMoveState);
    Core::Hook::Install(0x00A28660, &Hook_GetMoveStateFromMoveBlendRatio);
    Core::Hook::Install(0x00A28890, &Hook_CTaskMoveInterface_SetMoveBlendRatio);
}

// ============================================================================
// CTaskSimpleMove
// ============================================================================

CTaskSimpleMove::CTaskSimpleMove(int32_t nMoveState)
    : CTaskSimple()
    , CTaskMoveInterface(GetMoveBlendRatioFromMoveState(nMoveState))
{
    CTaskMoveInterface::m_nFlags &= ~1u;
}

CTaskSimpleMove::CTaskSimpleMove(float fMoveBlendRatio)
    : CTaskSimple()
    , CTaskMoveInterface(fMoveBlendRatio)
{
    CTaskMoveInterface::m_nFlags &= ~1u;
}

CTaskSimpleMove::~CTaskSimpleMove() = default;

// 0x00A28B30 — sub_A28B30 (CTaskSimpleMove::CTaskSimpleMove(int32_t))
CTaskSimpleMove* CTaskSimpleMove::CtorFromMoveState_Impl(int32_t nMoveState)
{
    Core::Hook::CallMethod<CTaskSimple*>(kAddr_CTaskSimple_Ctor, static_cast<CTaskSimple*>(this));

    auto* pInterface = static_cast<CTaskMoveInterface*>(this);
    *reinterpret_cast<uintptr_t*>(pInterface) = Core::Rebase(kVTable_CTaskMoveInterface);
    m_fMoveBlendRatio = CTaskMoveInterface::GetMoveBlendRatioFromMoveState(nMoveState);
    CTaskMoveInterface::m_nFlags &= ~1u;

    *reinterpret_cast<uintptr_t*>(this)       = Core::Rebase(kVTable_CTaskSimpleMove);
    *reinterpret_cast<uintptr_t*>(pInterface) = Core::Rebase(kVTable_CTaskSimpleMove_Interface);
    return this;
}

// 0x00A28B80 — sub_A28B80 (CTaskSimpleMove::CTaskSimpleMove(float))
CTaskSimpleMove* CTaskSimpleMove::CtorFromBlendRatio_Impl(float fMoveBlendRatio)
{
    Core::Hook::CallMethod<CTaskSimple*>(kAddr_CTaskSimple_Ctor, static_cast<CTaskSimple*>(this));

    auto* pInterface = static_cast<CTaskMoveInterface*>(this);
    CTaskMoveInterface::m_nFlags &= ~1u;
    *reinterpret_cast<uintptr_t*>(pInterface) = Core::Rebase(kVTable_CTaskMoveInterface);
    m_fMoveBlendRatio = fMoveBlendRatio;

    *reinterpret_cast<uintptr_t*>(this)       = Core::Rebase(kVTable_CTaskSimpleMove);
    *reinterpret_cast<uintptr_t*>(pInterface) = Core::Rebase(kVTable_CTaskSimpleMove_Interface);
    return this;
}

// 0x00A28BC0 — sub_A28BC0 (CTaskSimpleMove::~CTaskSimpleMove())
void CTaskSimpleMove::Dtor_Impl()
{
    auto* pInterface = static_cast<CTaskMoveInterface*>(this);
    *reinterpret_cast<uintptr_t*>(this)       = Core::Rebase(kVTable_CTaskSimpleMove);
    *reinterpret_cast<uintptr_t*>(pInterface) = Core::Rebase(kVTable_CTaskSimpleMove_Interface);
    *reinterpret_cast<uintptr_t*>(pInterface) = Core::Rebase(kVTable_CTaskMoveInterface);

    Core::Hook::CallMethod<void>(kAddr_CTaskSimple_Dtor, static_cast<CTaskSimple*>(this));
}

// 0x00A28D20 — sub_A28D20 (CTaskSimpleMove::`scalar deleting destructor')
CTaskSimpleMove* CTaskSimpleMove::ScalarDeletingDestructor_Impl(uint8_t nFlags)
{
    Dtor_Impl();
    if ((nFlags & 1u) != 0)
    {
        void* pTaskPool = Core::StaticRef<void*>(kAddr_g_pTaskPool);
        Core::Hook::CallMethod<void>(kAddr_TaskPool_Delete, pTaskPool, this);
    }
    return this;
}

// 0x00A28850 — sub_A28850 (VTable 0x00D87354 slot[10] +0x28)
int32_t CTaskSimpleMove::IsMoving_Impl() const
{
    return (m_fMoveBlendRatio > 0.0f) ? 1 : 0;
}

void CTaskSimpleMove::InstallHooks()
{
    Core::Hook::Install(0x00A28850, &Hook_CTaskSimpleMove_IsMoving);
    Core::Hook::Install(0x00A28B30, &Helper_CTaskSimpleMove_CtorFromMoveState);
    Core::Hook::Install(0x00A28B70, &Hook_CTaskSimpleMove_ScalarDeletingDestructor_Adjustor20);
    Core::Hook::Install(0x00A28B80, &Helper_CTaskSimpleMove_CtorFromBlendRatio);
    Core::Hook::Install(0x00A28BC0, &Helper_CTaskSimpleMove_Dtor);
    Core::Hook::Install(0x00A28D20, &Helper_CTaskSimpleMove_ScalarDeletingDestructor);
}

// ============================================================================
// CTaskComplexMove
// ============================================================================

CTaskComplexMove::CTaskComplexMove(float fMoveBlendRatio)
    : CTaskComplex()
    , CTaskMoveInterface(fMoveBlendRatio)
{
    CTaskMoveInterface::m_nFlags &= ~1u;
}

CTaskComplexMove::~CTaskComplexMove() = default;

void CTaskComplexMove::SetMoveBlendRatioForAllSubTasks(float fMoveBlendRatio)
{
    SetMoveBlendRatioForAllSubTasks_Impl(fMoveBlendRatio);
}

// 0x00A28BE0 — sub_A28BE0 (CTaskComplexMove::CTaskComplexMove(float))
CTaskComplexMove* CTaskComplexMove::CtorFromBlendRatio_Impl(float fMoveBlendRatio)
{
    Core::Hook::CallMethod<CTaskComplex*>(kAddr_CTaskComplex_Ctor, static_cast<CTaskComplex*>(this));

    auto* pInterface = static_cast<CTaskMoveInterface*>(this);
    CTaskMoveInterface::m_nFlags &= ~1u;
    *reinterpret_cast<uintptr_t*>(pInterface) = Core::Rebase(kVTable_CTaskMoveInterface);
    m_fMoveBlendRatio = fMoveBlendRatio;

    *reinterpret_cast<uintptr_t*>(this)       = Core::Rebase(kVTable_CTaskComplexMove);
    *reinterpret_cast<uintptr_t*>(pInterface) = Core::Rebase(kVTable_CTaskComplexMove_Interface);
    return this;
}

// 0x00A28C30 — sub_A28C30 (CTaskComplexMove::~CTaskComplexMove())
void CTaskComplexMove::Dtor_Impl()
{
    auto* pInterface = static_cast<CTaskMoveInterface*>(this);
    *reinterpret_cast<uintptr_t*>(this)       = Core::Rebase(kVTable_CTaskComplexMove);
    *reinterpret_cast<uintptr_t*>(pInterface) = Core::Rebase(kVTable_CTaskComplexMove_Interface);
    *reinterpret_cast<uintptr_t*>(pInterface) = Core::Rebase(kVTable_CTaskMoveInterface);

    Core::Hook::CallMethod<void>(kAddr_CTaskComplex_Dtor, static_cast<CTaskComplex*>(this));
}

// 0x00A28D50 — sub_A28D50 (CTaskComplexMove::`scalar deleting destructor')
CTaskComplexMove* CTaskComplexMove::ScalarDeletingDestructor_Impl(uint8_t nFlags)
{
    Dtor_Impl();
    if ((nFlags & 1u) != 0)
    {
        void* pTaskPool = Core::StaticRef<void*>(kAddr_g_pTaskPool);
        Core::Hook::CallMethod<void>(kAddr_TaskPool_Delete, pTaskPool, this);
    }
    return this;
}

// 0x00A28810 — sub_A28810
CTaskMoveInterface* CTaskComplexMove::SetMoveBlendRatioForAllSubTasks_Impl(float fMoveBlendRatio)
{
    auto* pTask = reinterpret_cast<uint8_t*>(this);
    CTaskMoveInterface* pResolvedInterface = nullptr;

    do
    {
        // slot[2] (+0x08): CTask::IsSimple()
        const bool bIsSimple = CallVTable<bool>(pTask, 2);

        // Both CTaskSimpleMove and CTaskComplexMove place CTaskMoveInterface at +0x14
        CTaskMoveInterface* pMoveInterface = bIsSimple
            ? static_cast<CTaskMoveInterface*>(reinterpret_cast<CTaskSimpleMove*>(pTask))
            : static_cast<CTaskMoveInterface*>(reinterpret_cast<CTaskComplexMove*>(pTask));
        static_assert(kCTaskMoveInterfaceOffset == 0x14, "CTaskMoveInterface offset mismatch");

        // CTaskMoveInterface slot[1] (+0x04): __thiscall SetMoveBlendRatio(fMoveBlendRatio, 0)
        pMoveInterface->SetMoveBlendRatio(fMoveBlendRatio, 0);

        // slot[12] (+0x30): CTask::GetMoveInterface()
        pResolvedInterface = CallVTable<CTaskMoveInterface*>(pTask, 12);
        pResolvedInterface->m_nFlags &= ~1u;

        // CTask + 0x08: next linked task (subtask/chain pointer)
        pTask = *reinterpret_cast<uint8_t**>(pTask + 0x08);
    }
    while (pTask != nullptr);

    return pResolvedInterface;
}

// 0x00A28870 — sub_A28870 (VTable 0x00D873E4 slot[10] +0x28)
int32_t CTaskComplexMove::IsMoving_Impl() const
{
    return (m_fMoveBlendRatio >= 1.0f) ? 1 : 0;
}

void CTaskComplexMove::InstallHooks()
{
    Core::Hook::Install(0x00A28810, &Helper_CTaskComplexMove_SetMoveBlendRatioForAllSubTasks);
    Core::Hook::Install(0x00A28870, &Hook_CTaskComplexMove_IsMoving);
    Core::Hook::Install(0x00A28BE0, &Helper_CTaskComplexMove_CtorFromBlendRatio);
    Core::Hook::Install(0x00A28C20, &Hook_CTaskComplexMove_ScalarDeletingDestructor_Adjustor20);
    Core::Hook::Install(0x00A28C30, &Helper_CTaskComplexMove_Dtor);
    Core::Hook::Install(0x00A28D50, &Helper_CTaskComplexMove_ScalarDeletingDestructor);

    Core::Log::Info("[TaskMove] CTaskMoveInterface / CTaskSimpleMove / CTaskComplexMove hooks installed.");
}
