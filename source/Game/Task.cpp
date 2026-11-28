#include "StdInc.h"
#include "Game/Task.h"
#include "Core/Hook.h"
#include "Core/Log.h"

#include <cmath>

namespace {

constexpr uintptr_t kVTable_CTask        = 0x00D87224;
constexpr uintptr_t kVTable_CTaskSimple  = 0x00D8726C;
constexpr uintptr_t kVTable_CTaskComplex = 0x00D872C4;

template <typename Ret, typename... Args>
inline Ret CallVTable(void* obj, size_t slotIdx, Args... args) {
    auto* vtable = *reinterpret_cast<uintptr_t**>(obj);
    using Fn = Ret(__thiscall*)(void*, Args...);
    return reinterpret_cast<Fn>(vtable[slotIdx])(obj, args...);
}

inline void SetVTable(void* obj, uintptr_t gameVTableAddr) {
    *reinterpret_cast<uintptr_t*>(obj) = Core::Rebase(gameVTableAddr);
}

// ----------------------------------------------------------------------------
// LTCG-Safe Naked Thunks
// ----------------------------------------------------------------------------

// 0x00A286A0: CTask::CTask
// LTCG callers (0x00A28AD0, 0x00A28AF0) rely on EDX being preserved across call.
CTask* __fastcall CTask_Constructor_Dispatch(CTask* self) {
    return self->Constructor();
}

__declspec(naked) void CTask_Constructor_Hook() {
    __asm {
        push edx
        call CTask_Constructor_Dispatch
        pop  edx
        ret
    }
}

// 0x00A286C0: CTask::MarkFinished
// Leaf function: preserves ECX and EDX in original ASM.
uint32_t __fastcall CTask_MarkFinished_Dispatch(CTask* self) {
    return self->MarkFinished();
}

__declspec(naked) void CTask_MarkFinished_Hook() {
    __asm {
        push ecx
        push edx
        call CTask_MarkFinished_Dispatch
        pop  edx
        pop  ecx
        ret
    }
}

// 0x00A286D0 / 0x00A28900: CTask::ResetStatics
// Leaf function: preserves ECX and EDX in original ASM.
__declspec(naked) void CTask_ResetStatics_Hook() {
    __asm {
        push ecx
        push edx
        call CTask::ResetStatics
        pop  edx
        pop  ecx
        ret
    }
}

// 0x00A28AD0: CTaskSimple::CTaskSimple
// Original ASM leaves both EAX and EDX holding `this`.
CTaskSimple* __fastcall CTaskSimple_Constructor_Dispatch(CTaskSimple* self) {
    return self->Constructor();
}

__declspec(naked) void CTaskSimple_Constructor_Hook() {
    __asm {
        call CTaskSimple_Constructor_Dispatch
        mov  edx, eax
        ret
    }
}

// 0x00A28AF0: CTaskComplex::CTaskComplex
// Original ASM leaves both EAX and EDX holding `this`.
CTaskComplex* __fastcall CTaskComplex_Constructor_Dispatch(CTaskComplex* self) {
    return self->Constructor();
}

__declspec(naked) void CTaskComplex_Constructor_Hook() {
    __asm {
        call CTaskComplex_Constructor_Dispatch
        mov  edx, eax
        ret
    }
}

} // namespace

// ============================================================================
// CTask — Static Data & Helpers
// ============================================================================

void*& CTask::ms_pTaskPool() {
    return Core::StaticRef<void*>(0x0164B01C);
}

// 0x00A286D0 (and thunk 0x00A28900)
int32_t __cdecl CTask::ResetStatics() {
    Core::StaticRef<int32_t>(0x01666924) = 0;
    Core::StaticRef<int32_t>(0x016180D4) = 0;
    Core::StaticRef<int32_t>(0x01618058) = 0;
    Core::StaticRef<int32_t>(0x0165D144) = 0;
    Core::StaticRef<int32_t>(0x017168D4) = 0;
    return 0;
}

// 0x00A28700
CTask* __cdecl CTask::FinishAnimCB(void* /*pAnimPlayer*/, CTask* pTask) {
    pTask->m_pAnimPlayer = nullptr;
    return pTask;
}

// 0x00A28C50
void* __cdecl CTask::InitPool() {
    // operator new(0x1C) -> __cdecl (add esp, 4)
    void* pPoolMem = Core::Hook::Call<void*>(0x004011D0, static_cast<size_t>(0x1C));
    if (pPoolMem) {
        // CPool::CPool(capacity = 1200, name = "Task", elementSize = 272) -> __thiscall
        void* pPool = Core::Hook::CallMethod<void*>(0x00C72F10, pPoolMem, 0x4B0, "Task", 0x110);
        ms_pTaskPool() = pPool;
        return pPool;
    }

    ms_pTaskPool() = nullptr;
    return nullptr;
}

// ============================================================================
// CTask — Lifecycle & Methods
// ============================================================================

// 0x00A286A0
CTask* CTask::Constructor() {
    SetVTable(this, kVTable_CTask);
    m_pParentTask = nullptr;
    m_pSubTask    = nullptr;
    m_nFlags     &= 0xFFFFFFF8u;
    m_pAnimPlayer = nullptr;
    return this;
}

// 0x00A288D0
void CTask::Destructor() {
    SetVTable(this, kVTable_CTask);

    // sub_BBDBF0 is __cdecl (add esp, 4); sub_BBDA70 is __thiscall (mov ecx, eax)
    if (void* pTracker = Core::Hook::Call<void*>(0x00BBDBF0, this)) {
        Core::Hook::CallMethod<void>(0x00BBDA70, pTracker);
    }

    StopAnimDefault();
}

// 0x00A28C90 (CTask vtable slot[0])
CTask* CTask::ScalarDeletingDestructor(uint8_t flags) {
    Destructor();
    if ((flags & 1u) != 0) {
        // CPool::Delete(ms_pTaskPool, this) -> __thiscall
        Core::Hook::CallMethod<void>(0x00448300, ms_pTaskPool(), this);
    }
    return this;
}

// 0x00A286C0
uint32_t CTask::MarkFinished() {
    uint32_t flags = (m_nFlags & 0xFFFFFFFDu) | 0x4u;
    m_nFlags = flags;
    return flags;
}

// 0x00A28710
void CTask::StopAnim(float fBlendDelta) {
    if (m_pAnimPlayer) {
        // sub_A4DBC0(m_pAnimPlayer, fBlendDelta) -> __thiscall
        Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimPlayer, fBlendDelta);
        // sub_A4C350(m_pAnimPlayer, this) -> __thiscall
        Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimPlayer, this);

        *reinterpret_cast<uint32_t*>(reinterpret_cast<uintptr_t>(m_pAnimPlayer) + 0x04) |= 0x4000u;
        m_pAnimPlayer = nullptr;
    }
}

// 0x00A28750
void CTask::StopAnimDefault() {
    // flt_EBE008 == -8.0f
    StopAnim(-8.0f);
}

// 0x00A287D0 (CTask / CTaskSimple / CTaskComplex vtable slot[16])
CTask* CTask::FindParentTaskByType_Impl(int32_t taskType) {
    if (!m_pParentTask) {
        return nullptr;
    }
    if (CallVTable<int32_t>(m_pParentTask, 3) == taskType) {
        return m_pParentTask;
    }
    return CallVTable<CTask*>(m_pParentTask, 16, taskType);
}

// 0x00A28910
bool CTask::StartAnim(CPed* pPed, int32_t animGroupId, int32_t animId, float fBlendDelta, int32_t callbackFlags) {
    StopAnimDefault();

    void* pAnimBlender = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(pPed) + 0x78);
    // sub_9EFEB0(pAnimBlender, animGroupId, animId, fBlendDelta, -1) -> __thiscall
    void* pAnimPlayer = Core::Hook::CallMethod<void*>(0x009EFEB0, pAnimBlender, animGroupId, animId, fBlendDelta, -1);
    m_pAnimPlayer = pAnimPlayer;
    if (!pAnimPlayer) {
        return false;
    }

    // Pass game address 0x00A28700 (hooked to FinishAnimCB) so callback pointer identity stays intact.
    // sub_A4C330(pAnimPlayer, callbackFlags, &FinishAnimCB, this) -> __thiscall
    Core::Hook::CallMethod<void>(
        0x00A4C330,
        pAnimPlayer,
        callbackFlags,
        reinterpret_cast<void*>(Core::Rebase(0x00A28700)),
        this
    );
    return true;
}

// 0x00A28960
bool CTask::StartAnimAtMatrix(CPed* pPed, int32_t animGroupId, int32_t animId, float fBlendDelta, const CMatrix* pMatrix, int32_t callbackFlags) {
    StopAnimDefault();

    auto pedAddr = reinterpret_cast<uintptr_t>(pPed);
    if ((*reinterpret_cast<uint8_t*>(pedAddr + 0xF4) & 0x20u) == 0) {
        // CDynamicEntity::UpdateFragState -> __thiscall
        Core::Hook::CallMethod<void>(0x009E1190, pPed);
    }

    // CEntity::SetMatrix(pMatrix, 1, 0) -> vtable slot[1] (+0x04)
    CallVTable<void>(pPed, 1, pMatrix, 1, 0);

    auto* pSrcMat = reinterpret_cast<const float*>(pMatrix);
    auto* pRagdollInst = *reinterpret_cast<uint8_t**>(pedAddr + 0x7C4);
    auto* pDstMat = reinterpret_cast<float*>(pRagdollInst + 0x10);
    pDstMat[0]  = pSrcMat[0];  pDstMat[1]  = pSrcMat[1];  pDstMat[2]  = pSrcMat[2];
    pDstMat[4]  = pSrcMat[4];  pDstMat[5]  = pSrcMat[5];  pDstMat[6]  = pSrcMat[6];
    pDstMat[8]  = pSrcMat[8];  pDstMat[9]  = pSrcMat[9];  pDstMat[10] = pSrcMat[10];
    pDstMat[12] = pSrcMat[12]; pDstMat[13] = pSrcMat[13]; pDstMat[14] = pSrcMat[14];

    uint16_t levelIdx = *reinterpret_cast<uint16_t*>(*reinterpret_cast<uint8_t**>(pedAddr + 0x7C4) + 0x08);
    void* pPhLevel = Core::StaticRef<void*>(0x01666880);
    // sub_6A3960(pPhLevel, levelIdx, 0) -> __thiscall
    Core::Hook::CallMethod<void>(0x006A3960, pPhLevel, static_cast<uint32_t>(levelIdx), 0);

    // sub_9DFC70(pPed) -> __thiscall
    Core::Hook::CallMethod<void>(0x009DFC70, pPed);

    float heading = std::atan2(-pSrcMat[4], pSrcMat[5]);
    // CPed::SetUnkAB0 / CPed::SetUnkAB4 -> __thiscall(CPed*, float)
    Core::Hook::CallMethod<void>(0x0089D0F0, pPed, heading);
    Core::Hook::CallMethod<void>(0x0089D110, pPed, heading);

    uint32_t animKey = 0;
    if (void* pObj = CallVTable<void*>(pPed, 40)) {
        // vtable slot[40] (+0xA0) -> vtable slot[56] (+0xE0)
        animKey = CallVTable<uint32_t>(pObj, 56);
    } else {
        animKey = *reinterpret_cast<uint32_t*>(pedAddr + 0x100);
    }

    void* pAnimBlender = *reinterpret_cast<void**>(pedAddr + 0x78);
    // dword_EBDED0 == -0.0f -> -0.0f - fBlendDelta
    Core::Hook::CallMethod<void>(0x009EB820, pAnimBlender, animKey, 1.0f, -0.0f - fBlendDelta);

    // dword_D8F340 == 100.0f
    void* pAnimPlayer = Core::Hook::CallMethod<void*>(0x009EFEB0, pAnimBlender, animGroupId, animId, 100.0f, -1);
    m_pAnimPlayer = pAnimPlayer;
    if (!pAnimPlayer) {
        return false;
    }

    Core::Hook::CallMethod<void>(
        0x00A4C330,
        pAnimPlayer,
        callbackFlags,
        reinterpret_cast<void*>(Core::Rebase(0x00A28700)),
        this
    );
    return true;
}

// ============================================================================
// CTask — VTable Method Wrappers (0x00D87224)
// ============================================================================

CTask::~CTask() {
    Destructor();
}

CTask* CTask::Clone() const {
    return Core::Hook::CallMethod<CTask*>(0x00401210, const_cast<CTask*>(this));
}

bool CTask::IsSimpleTask() const {
    return Core::Hook::CallMethod<bool>(0x004D7030, const_cast<CTask*>(this));
}

int32_t CTask::GetTaskType() const {
    return Core::Hook::CallMethod<int32_t>(0x00401210, const_cast<CTask*>(this));
}

void CTask::StopTimer(const CEvent* /*pEvent*/) {
    // 0x00550FF0 (nullsub_2)
}

bool CTask::MakeAbortable(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    return Core::Hook::CallMethod<bool>(0x00401210, this, pPed, priority, pEvent);
}

void CTask::VFunc06() {
    Core::Hook::CallMethod<void>(0x004388B0, this);
}

void CTask::VFunc07() {
    Core::Hook::CallMethod<void>(0x00A1E350, this);
}

void CTask::VFunc08() {
    Core::Hook::CallMethod<void>(0x00401210, this);
}

bool CTask::VFunc09() const {
    return Core::Hook::CallMethod<bool>(0x005FDCD0, const_cast<CTask*>(this));
}

bool CTask::VFunc10() const {
    return Core::Hook::CallMethod<bool>(0x005FDCD0, const_cast<CTask*>(this));
}

void* CTask::VFunc11() {
    return Core::Hook::CallMethod<void*>(0x0055A850, this);
}

CTaskMoveInterface* CTask::GetMoveInterface() {
    return Core::Hook::CallMethod<CTaskMoveInterface*>(0x0055A850, this);
}

void CTask::VFunc13() {
    Core::Hook::CallMethod<void>(0x00401210, this);
}

void* CTask::VFunc14() {
    return Core::Hook::CallMethod<void*>(0x0055A850, this);
}

CTask* CTask::FindSubTaskByType(int32_t taskType) {
    return Core::Hook::CallMethod<CTask*>(0x005765B0, this, taskType);
}

CTask* CTask::FindParentTaskByType(int32_t taskType) {
    return FindParentTaskByType_Impl(taskType);
}

// ============================================================================
// CTaskSimple — Lifecycle & VTable Method Wrappers (0x00D8726C)
// ============================================================================

// 0x00A28AD0
CTaskSimple* CTaskSimple::Constructor() {
    CTask::Constructor();
    SetVTable(this, kVTable_CTaskSimple);
    return this;
}

// 0x00A28AE0
void CTaskSimple::Destructor() {
    SetVTable(this, kVTable_CTaskSimple);
    CTask::Destructor();
}

// 0x00A28CC0 (CTaskSimple vtable slot[0])
CTaskSimple* CTaskSimple::ScalarDeletingDestructor(uint8_t flags) {
    Destructor();
    if ((flags & 1u) != 0) {
        Core::Hook::CallMethod<void>(0x00448300, CTask::ms_pTaskPool(), this);
    }
    return this;
}

CTaskSimple::~CTaskSimple() {
    Destructor();
}

bool CTaskSimple::IsSimpleTask() const {
    return Core::Hook::CallMethod<bool>(0x00707920, const_cast<CTaskSimple*>(this));
}

void CTaskSimple::VFunc08() {
    // 0x00550FF0 (nullsub_2)
}

void CTaskSimple::VFunc13() {
    Core::Hook::CallMethod<void>(0x00720F80, this);
}

bool CTaskSimple::ProcessPed(CPed* pPed) {
    return Core::Hook::CallMethod<bool>(0x00401210, this, pPed);
}

bool CTaskSimple::SetPedPosition(CPed* pPed) {
    return Core::Hook::CallMethod<bool>(0x006619B0, this, pPed);
}

bool CTaskSimple::VFunc19(CPed* pPed) {
    return Core::Hook::CallMethod<bool>(0x006619B0, this, pPed);
}

// ============================================================================
// CTaskComplex — Lifecycle & VTable Method Wrappers (0x00D872C4)
// ============================================================================

// 0x00A28AF0
CTaskComplex* CTaskComplex::Constructor() {
    CTask::Constructor();
    SetVTable(this, kVTable_CTaskComplex);
    return this;
}

// 0x00A28B00
void CTaskComplex::Destructor() {
    SetVTable(this, kVTable_CTaskComplex);

    if (m_pSubTask) {
        CallVTable<void*>(m_pSubTask, 0, uint8_t{1});
    }
    m_pSubTask = nullptr;

    CTask::Destructor();
}

// 0x00A28CF0 (CTaskComplex vtable slot[0])
CTaskComplex* CTaskComplex::ScalarDeletingDestructor(uint8_t flags) {
    Destructor();
    if ((flags & 1u) != 0) {
        Core::Hook::CallMethod<void>(0x00448300, CTask::ms_pTaskPool(), this);
    }
    return this;
}

// 0x00A28790 (CTaskComplex vtable slot[15])
CTask* CTaskComplex::FindSubTaskByType_Impl(int32_t taskType) {
    if (!m_pSubTask) {
        return nullptr;
    }
    if (CallVTable<int32_t>(m_pSubTask, 3) == taskType) {
        return m_pSubTask;
    }
    return CallVTable<CTask*>(m_pSubTask, 15, taskType);
}

// 0x00A28760 (CTaskComplex vtable slot[17])
void CTaskComplex::SetSubTask_Impl(CTask* pSubTask) {
    if (m_pSubTask != pSubTask) {
        if (m_pSubTask) {
            CallVTable<void*>(m_pSubTask, 0, uint8_t{1});
        }
        m_pSubTask = pSubTask;
        if (pSubTask) {
            pSubTask->m_pParentTask = this;
        }
    }
}

CTaskComplex::~CTaskComplex() {
    Destructor();
}

bool CTaskComplex::IsSimpleTask() const {
    return Core::Hook::CallMethod<bool>(0x005FDCD0, const_cast<CTaskComplex*>(this));
}

bool CTaskComplex::MakeAbortable(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    return Core::Hook::CallMethod<bool>(0x00448370, this, pPed, priority, pEvent);
}

void CTaskComplex::VFunc06() {
    Core::Hook::CallMethod<void>(0x004388C0, this);
}

void CTaskComplex::VFunc07() {
    Core::Hook::CallMethod<void>(0x00438910, this);
}

void CTaskComplex::VFunc08() {
    Core::Hook::CallMethod<void>(0x004388D0, this);
}

void CTaskComplex::VFunc13() {
    Core::Hook::CallMethod<void>(0x004388F0, this);
}

CTask* CTaskComplex::FindSubTaskByType(int32_t taskType) {
    return FindSubTaskByType_Impl(taskType);
}

void CTaskComplex::SetSubTask(CTask* pSubTask) {
    SetSubTask_Impl(pSubTask);
}

CTask* CTaskComplex::CreateNextSubTask(CPed* pPed) {
    return Core::Hook::CallMethod<CTask*>(0x00401210, this, pPed);
}

CTask* CTaskComplex::CreateFirstSubTask(CPed* pPed) {
    return Core::Hook::CallMethod<CTask*>(0x00401210, this, pPed);
}

CTask* CTaskComplex::ControlSubTask(CPed* pPed) {
    return Core::Hook::CallMethod<CTask*>(0x00401210, this, pPed);
}

// ============================================================================
// Hook Registration
// ============================================================================

void CTask::InjectHooks() {
    // --- CTask ---
    Core::Hook::Install(0x00A286A0, &CTask_Constructor_Hook);
    Core::Hook::Install(0x00A286C0, &CTask_MarkFinished_Hook);
    Core::Hook::Install(0x00A286D0, &CTask_ResetStatics_Hook);
    Core::Hook::Install(0x00A28700, &CTask::FinishAnimCB);
    Core::Hook::Install(0x00A28710, &CTask::StopAnim);
    Core::Hook::Install(0x00A28750, &CTask::StopAnimDefault);
    Core::Hook::Install(0x00A287D0, &CTask::FindParentTaskByType_Impl);
    Core::Hook::Install(0x00A288D0, &CTask::Destructor);
    Core::Hook::Install(0x00A28900, &CTask_ResetStatics_Hook);
    Core::Hook::Install(0x00A28910, &CTask::StartAnim);
    Core::Hook::Install(0x00A28960, &CTask::StartAnimAtMatrix);
    Core::Hook::Install(0x00A28C50, &CTask::InitPool);
    Core::Hook::Install(0x00A28C90, &CTask::ScalarDeletingDestructor);

    // --- CTaskSimple ---
    Core::Hook::Install(0x00A28AD0, &CTaskSimple_Constructor_Hook);
    Core::Hook::Install(0x00A28AE0, &CTaskSimple::Destructor);
    Core::Hook::Install(0x00A28CC0, &CTaskSimple::ScalarDeletingDestructor);

    // --- CTaskComplex ---
    Core::Hook::Install(0x00A28760, &CTaskComplex::SetSubTask_Impl);
    Core::Hook::Install(0x00A28790, &CTaskComplex::FindSubTaskByType_Impl);
    Core::Hook::Install(0x00A28AF0, &CTaskComplex_Constructor_Hook);
    Core::Hook::Install(0x00A28B00, &CTaskComplex::Destructor);
    Core::Hook::Install(0x00A28CF0, &CTaskComplex::ScalarDeletingDestructor);

    Core::Log::Info("[Task] CTask / CTaskSimple / CTaskComplex hooks installed.");
}
