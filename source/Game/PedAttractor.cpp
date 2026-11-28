#include "StdInc.h"
#include "Game/PedAttractor.h"
#include "Game/Entity.h"
#include "Game/Effect2d.h"
#include "Game/Task.h"
#include "Core/Hook.h"
#include "Core/Log.h"

namespace
{

constexpr uintptr_t kVTable_CPedAttractor              = 0x00DCCB80;
constexpr uintptr_t kVTable_CPedAtmAttractor           = 0x00DCCBB8;
constexpr uintptr_t kVTable_CPedLookAtAttractor        = 0x00DCCC48;
constexpr uintptr_t kVTable_CPedParkAttractor          = 0x00DCCC64;
constexpr uintptr_t kVTable_CPedPizzaAttractor         = 0x00DCCC0C;
constexpr uintptr_t kVTable_CPedSeatAttractor          = 0x00DCCBD4;
constexpr uintptr_t kVTable_CPedShelterAttractor       = 0x00DCCC2C;
constexpr uintptr_t kVTable_CPedStepAttractor          = 0x00DCCC80;
constexpr uintptr_t kVTable_CPedStopAttractor          = 0x00DCCBF0;
constexpr uintptr_t kVTable_CPedTriggerScriptAttractor = 0x00DCCB9C;

constexpr uintptr_t kAddr_PedAttractorPool             = 0x017168BC;
constexpr uintptr_t kAddr_PoolDelete                   = 0x00C79660;
constexpr uintptr_t kAddr_OperatorDelete               = 0x005B1C10;
constexpr uintptr_t kAddr_Rand                         = 0x00D0D21A;
constexpr uintptr_t kAddr_Atan2_Heading                = 0x00A4E320;

inline void SetVTable(void* obj, uintptr_t gameVTableAddr)
{
    *reinterpret_cast<uintptr_t*>(obj) = Core::Rebase(gameVTableAddr);
}

template <typename Ret, typename... Args>
inline Ret CallVTable(void* obj, size_t slotIdx, Args... args)
{
    auto* vtable = *reinterpret_cast<uintptr_t**>(obj);
    using Fn = Ret(__thiscall*)(void*, Args...);
    return reinterpret_cast<Fn>(vtable[slotIdx])(obj, args...);
}

double __fastcall CPedPizzaAttractor_GetPizzaUnk_Dispatch(CPedPizzaAttractor* self)
{
    return self->GetPizzaUnk_Impl();
}

__declspec(naked) void CPedPizzaAttractor_GetPizzaUnk_Hook()
{
    __asm
    {
        push ecx
        push edx
        call CPedPizzaAttractor_GetPizzaUnk_Dispatch
        pop  edx
        pop  ecx
        ret
    }
}

} // namespace

// ============================================================================
// CPedAttractor
// ============================================================================

CPedAttractor::~CPedAttractor() = default;

bool CPedAttractor::IsPedAtHeadOfQueue(CPed* pPed)
{
    return IsPedAtHeadOfQueue_Impl(pPed);
}

void CPedAttractor::ComputeAttractPos(int32 queueIdx, float* outPos)
{
    ComputeAttractPos_Impl(queueIdx, outPos);
}

float* CPedAttractor::ComputeAttractHeading(int32 queueIdx, float* outHeading)
{
    return ComputeAttractHeading_Impl(queueIdx, outHeading);
}

bool CPedAttractor::BroadcastDeparture(CPed* pPed)
{
    return BroadcastDeparture_Impl(pPed);
}

// 0x00CC2980
CPedAttractor* __thiscall CPedAttractor::Constructor(
    C2dEffect* pEffect,
    CEntity* pEntity,
    int32 unk90,
    int32 maxPeds,
    float queueDirSpacing,
    float time1,
    float time2,
    float queueOffset,
    float unk50,
    float unk54,
    float unk58)
{
    SetVTable(this, kVTable_CPedAttractor);

    m_pEffect = pEffect;
    m_pEntity = pEntity;
    m_pUnk18 = nullptr;
    m_nUnk1C = 0;
    m_nUnk20 = 0;
    m_pQueueBegin = nullptr;
    m_pQueueEnd = nullptr;
    m_pQueueCap = nullptr;
    m_pUnk30 = nullptr;
    m_nUnk34 = 0;
    m_nUnk38 = 0;
    m_nMaxPeds = maxPeds;
    m_fQueueDirSpacing = queueDirSpacing;
    m_fTime1 = time1;
    m_fTime2 = time2;
    m_fQueueOffset = queueOffset;
    m_fUnk50 = unk50;
    m_fUnk54 = unk54;
    m_fUnk58 = unk58;
    m_nUnk90 = unk90;

    if (m_pEntity != nullptr)
    {
        m_pEntity->RegisterReference(&m_pEntity);
    }

    CMatrix mat{};
    if (m_pEntity != nullptr)
    {
        if (m_pEntity->m_pMatrix == nullptr)
        {
            m_pEntity->AllocateStaticMatrix();
            Core::Hook::CallMethod<void>(0x009E9440, &m_pEntity->m_vecPos, m_pEntity->m_pMatrix);
        }
        mat.right = m_pEntity->m_pMatrix->right;
        mat.up    = m_pEntity->m_pMatrix->up;
        mat.at    = m_pEntity->m_pMatrix->at;
        mat.pos   = m_pEntity->m_pMatrix->pos;
    }

    Core::Hook::Call<void>(0x00CC1B90, pEffect, &mat, m_vPos);
    Core::Hook::Call<void>(0x00CC1C90, pEffect, &mat, m_vQueueDir);
    Core::Hook::Call<void>(0x00CC1BE0, pEffect, &mat, m_vLookDir);

    return this;
}

// 0x00CC2EE0
CPedAttractor* __thiscall CPedAttractor::ScalarDeletingDestructor_Impl(uint8 flags)
{
    SetVTable(this, kVTable_CPedAttractor);

    if (m_pEntity != nullptr)
    {
        m_pEntity->CleanUpOldReference(&m_pEntity);
    }
    if (m_pUnk30 != nullptr)
    {
        Core::Hook::Call<void>(kAddr_OperatorDelete, m_pUnk30);
    }
    if (m_pQueueBegin != nullptr)
    {
        Core::Hook::Call<void>(kAddr_OperatorDelete, m_pQueueBegin);
    }
    if (m_pUnk18 != nullptr)
    {
        Core::Hook::Call<void>(kAddr_OperatorDelete, m_pUnk18);
    }
    if ((flags & 1u) != 0)
    {
        Core::Hook::CallMethod<void>(kAddr_PoolDelete, Core::StaticRef<void*>(kAddr_PedAttractorPool), this);
    }
    return this;
}

// 0x00CC2040
bool __thiscall CPedAttractor::IsPedAtHeadOfQueue_Impl(CPed* pPed)
{
    return *m_pQueueBegin == pPed;
}

// 0x00CC18C0
void __thiscall CPedAttractor::ComputeAttractPos_Impl(int32 queueIdx, float* outPos)
{
    if (m_pEffect == nullptr)
        return;

    const float scale = static_cast<float>(queueIdx) * m_fQueueDirSpacing;
    outPos[0] = m_vPos[0] + (m_vQueueDir[0] * scale) * -1.0f;
    outPos[1] = m_vPos[1] + (m_vQueueDir[1] * scale) * -1.0f;
    outPos[2] = m_vPos[2] + (m_vQueueDir[2] * scale) * -1.0f;
    outPos[3] = m_vQueueDir[3];

    if (queueIdx != 0)
    {
        outPos[0] += Core::Hook::CallMethod<float>(0x00CC1780, this);
        outPos[1] += Core::Hook::CallMethod<float>(0x00CC1780, this);
    }
}

// 0x00CC1980
float* __thiscall CPedAttractor::ComputeAttractHeading_Impl(int32 queueIdx, float* outHeading)
{
    if (m_pEffect != nullptr)
    {
        const float dx = (queueIdx != 0) ? m_vQueueDir[0] : m_vLookDir[0];
        const float dy = (queueIdx != 0) ? m_vQueueDir[1] : m_vLookDir[1];
        *outHeading = Core::Hook::Call<float>(kAddr_Atan2_Heading, dx, dy, 0.0f, 0.0f);
        if (queueIdx != 0)
        {
            *outHeading += Core::Hook::CallMethod<float>(0x00CC17D0, this);
        }
    }
    return outHeading;
}

// 0x00CC34B0
bool __thiscall CPedAttractor::BroadcastDeparture_Impl(CPed* pPed)
{
    const int32 idx = Core::Hook::CallMethod<int32>(0x00CC2060, this, pPed);
    if (idx < 0)
        return false;

    int32 nextIdx = idx + 1;
    const int32 count = static_cast<int32>(m_pQueueEnd - m_pQueueBegin);
    if (nextIdx < count)
    {
        int32 waitTimeMs = 2000 * nextIdx;
        int32 slotIdx = idx;
        do
        {
            CPed* pQueuedPed = m_pQueueBegin[nextIdx];
            float attractPos[4]{};
            float attractHeading = 0.0f;
            float attractUnk = 0.0f;

            CallVTable<void>(this, 3, slotIdx, attractPos);
            CallVTable<float*>(this, 4, slotIdx, &attractHeading);
            Core::Hook::CallMethod<void>(0x00CC1760, this, slotIdx, 1, &attractUnk);

            void* taskPool = CTask::ms_pTaskPool();
            void* pSeqMem = Core::Hook::CallMethod<void*>(0x00439CB0, taskPool);
            void* pSeqTask = pSeqMem ? Core::Hook::CallMethod<void*>(0x00A20E80, pSeqMem) : nullptr;

            void* pPauseMem = Core::Hook::CallMethod<void*>(0x00439CB0, taskPool);
            void* pPauseTask = pPauseMem
                ? Core::Hook::CallMethod<void*>(0x00A1D730, pPauseMem, waitTimeMs, 0, 0, 8.0f)
                : nullptr;
            Core::Hook::CallMethod<void>(0x00A1E770, pSeqTask, pPauseTask);

            void* pAttrMem = Core::Hook::CallMethod<void*>(0x00439CB0, taskPool);
            void* pAttrTask = pAttrMem
                ? Core::Hook::CallMethod<void*>(0x00A0AE00, pAttrMem, this, attractPos, attractHeading, attractUnk, slotIdx, 2)
                : nullptr;
            Core::Hook::CallMethod<void>(0x00A1E770, pSeqTask, pAttrTask);

            Core::Hook::CallMethod<void>(0x00CC3160, this, pQueuedPed, pSeqTask);

            waitTimeMs += 2000;
            ++nextIdx;
            ++slotIdx;
        }
        while (nextIdx < count);
    }

    Core::Hook::CallMethod<void>(0x00CC2590, this, pPed);
    Core::Hook::CallMethod<void>(0x00CC2550, this, pPed);
    Core::Hook::CallMethod<void>(0x00CC33A0, this);
    return true;
}

// ============================================================================
// CPedAtmAttractor
// ============================================================================

int32 CPedAtmAttractor::GetType() const { return PED_ATTRACTOR_ATM; }

// 0x00CC2C10
CPedAtmAttractor* __thiscall CPedAtmAttractor::Constructor(C2dEffect* pEffect, CEntity* pEntity, int32 unk90)
{
    CPedAttractor::Constructor(pEffect, pEntity, unk90, 5, 1.0f, 30000.0f, 3000.0f, 0.2f, 0.15f, 0.1f, 0.1f);
    SetVTable(this, kVTable_CPedAtmAttractor);
    return this;
}

// ============================================================================
// CPedLookAtAttractor
// ============================================================================

int32 CPedLookAtAttractor::GetType() const { return PED_ATTRACTOR_LOOK_AT; }

// 0x00CC2E20
CPedLookAtAttractor* __thiscall CPedLookAtAttractor::Constructor(C2dEffect* pEffect, CEntity* pEntity, int32 unk90)
{
    CPedAttractor::Constructor(pEffect, pEntity, unk90, 1, 1.0f, 30000.0f, 3000.0f, 0.125f, 0.1f, 0.1f, 0.1f);
    SetVTable(this, kVTable_CPedLookAtAttractor);
    return this;
}

// ============================================================================
// CPedParkAttractor
// ============================================================================

int32 CPedParkAttractor::GetType() const { return PED_ATTRACTOR_PARK; }

// 0x00CC2E80
CPedParkAttractor* __thiscall CPedParkAttractor::Constructor(C2dEffect* pEffect, CEntity* pEntity, int32 unk90)
{
    CPedAttractor::Constructor(pEffect, pEntity, unk90, 1, 1.0f, 30000.0f, 3000.0f, 0.125f, 0.1f, 0.1f, 0.1f);
    SetVTable(this, kVTable_CPedParkAttractor);
    return this;
}

// ============================================================================
// CPedPizzaAttractor
// ============================================================================

int32 CPedPizzaAttractor::GetType() const { return PED_ATTRACTOR_PIZZA; }
double CPedPizzaAttractor::GetPizzaUnk() { return GetPizzaUnk_Impl(); }

// 0x00CC2D40
CPedPizzaAttractor* __thiscall CPedPizzaAttractor::Constructor(C2dEffect* pEffect, CEntity* pEntity, int32 unk90)
{
    CPedAttractor::Constructor(pEffect, pEntity, unk90, 5, 1.0f, 30000.0f, 3000.0f, 0.2f, 0.1f, 0.1f, 0.1f);
    SetVTable(this, kVTable_CPedPizzaAttractor);
    return this;
}

// 0x00CC2DA0
double __thiscall CPedPizzaAttractor::GetPizzaUnk_Impl()
{
    return 2000.0;
}

// ============================================================================
// CPedSeatAttractor
// ============================================================================

int32 CPedSeatAttractor::GetType() const { return PED_ATTRACTOR_SEAT; }

// 0x00CC2C80
CPedSeatAttractor* __thiscall CPedSeatAttractor::Constructor(C2dEffect* pEffect, CEntity* pEntity, int32 unk90)
{
    CPedAttractor::Constructor(pEffect, pEntity, unk90, 1, 1.0f, 30000.0f, 3000.0f, 0.125f, 0.1f, 0.1f, 0.1f);
    SetVTable(this, kVTable_CPedSeatAttractor);
    return this;
}

// ============================================================================
// CPedShelterAttractor
// ============================================================================

int32 CPedShelterAttractor::GetType() const { return PED_ATTRACTOR_SHELTER; }
bool CPedShelterAttractor::IsPedAtHeadOfQueue(CPed* /*pPed*/) { return true; }
void CPedShelterAttractor::ComputeAttractPos(int32 queueIdx, float* outPos) { ComputeAttractPos_Impl(queueIdx, outPos); }
float* CPedShelterAttractor::ComputeAttractHeading(int32 queueIdx, float* outHeading) { return ComputeAttractHeading_Impl(queueIdx, outHeading); }
bool CPedShelterAttractor::BroadcastDeparture(CPed* pPed) { return BroadcastDeparture_Impl(pPed); }

// 0x00CC2DB0
CPedShelterAttractor* __thiscall CPedShelterAttractor::Constructor(C2dEffect* pEffect, CEntity* pEntity, int32 unk90)
{
    CPedAttractor::Constructor(pEffect, pEntity, unk90, 5, 1.0f, 30000.0f, 3000.0f, 0.5f, 6.28f, 0.1f, 0.1f);
    SetVTable(this, kVTable_CPedShelterAttractor);
    return this;
}

// 0x00CC20C0
void __thiscall CPedShelterAttractor::ComputeAttractPos_Impl(int32 queueIdx, float* outPos)
{
    if (m_pEffect == nullptr)
        return;

    const float* pOffset = Core::Hook::Call<const float*>(0x00CC1A10, queueIdx);
    outPos[0] = pOffset[0] + m_vPos[0];
    outPos[1] = pOffset[1] + m_vPos[1];
    outPos[2] = pOffset[2] + m_vPos[2];
    outPos[3] = 0.0f;
}

// 0x00CC1820
float* __thiscall CPedShelterAttractor::ComputeAttractHeading_Impl(int32 /*queueIdx*/, float* outHeading)
{
    const float r = static_cast<float>(Core::Hook::Call<int32>(kAddr_Rand)) * 0.000030518509f;
    *outHeading = r * 6.2831855f;
    return outHeading;
}

// 0x00CC3620
bool __thiscall CPedShelterAttractor::BroadcastDeparture_Impl(CPed* pPed)
{
    if (Core::Hook::CallMethod<int32>(0x00CC2060, this, pPed) < 0)
        return false;

    Core::Hook::CallMethod<void>(0x00CC2590, this, pPed);
    Core::Hook::CallMethod<void>(0x00CC2550, this, pPed);
    Core::Hook::CallMethod<void>(0x00CC33A0, this);
    return true;
}

// ============================================================================
// CPedStepAttractor
// ============================================================================

int32 CPedStepAttractor::GetType() const { return PED_ATTRACTOR_STEP; }

// 0x00CC2F50
CPedStepAttractor* __thiscall CPedStepAttractor::Constructor(C2dEffect* pEffect, CEntity* pEntity, int32 unk90)
{
    CPedAttractor::Constructor(pEffect, pEntity, unk90, 1, 1.0f, 30000.0f, 3000.0f, 0.125f, 0.1f, 0.1f, 0.1f);
    SetVTable(this, kVTable_CPedStepAttractor);
    return this;
}

// ============================================================================
// CPedStopAttractor
// ============================================================================

int32 CPedStopAttractor::GetType() const { return PED_ATTRACTOR_STOP; }

// 0x00CC2CE0
CPedStopAttractor* __thiscall CPedStopAttractor::Constructor(C2dEffect* pEffect, CEntity* pEntity, int32 unk90)
{
    CPedAttractor::Constructor(pEffect, pEntity, unk90, 5, 1.0f, 30000.0f, 3000.0f, 0.2f, 0.1f, 0.1f, 0.1f);
    SetVTable(this, kVTable_CPedStopAttractor);
    return this;
}

// ============================================================================
// CPedTriggerScriptAttractor
// ============================================================================

int32 CPedTriggerScriptAttractor::GetType() const { return PED_ATTRACTOR_TRIGGER_SCRIPT; }

// 0x00CC2B60
CPedTriggerScriptAttractor* __thiscall CPedTriggerScriptAttractor::Constructor(C2dEffect* pEffect, CEntity* pEntity, int32 unk90)
{
    CPedAttractor::Constructor(pEffect, pEntity, unk90, 0, 1.0f, 30000.0f, 3000.0f, 0.125f, 0.1f, 0.1f, 0.1f);
    SetVTable(this, kVTable_CPedTriggerScriptAttractor);

    const auto* raw = reinterpret_cast<const uint8*>(pEffect);
    m_nMaxPeds  = raw[0x38];
    m_vUnkA0[0] = *reinterpret_cast<const float*>(raw + 0x3C);
    m_vUnkA0[1] = *reinterpret_cast<const float*>(raw + 0x40);
    m_vUnkA0[2] = *reinterpret_cast<const float*>(raw + 0x44);
    m_vUnkA0[3] = 0.0f;
    m_fUnkB0    = *reinterpret_cast<const float*>(raw + 0x48);
    return this;
}

// ============================================================================
// Hook Registration
// ============================================================================

void CPedAttractor::InjectHooks()
{
    // --- CPedAttractor ---
    Core::Hook::Install(0x00CC2980, &CPedAttractor::Constructor);
    Core::Hook::Install(0x00CC2EE0, &CPedAttractor::ScalarDeletingDestructor_Impl);
    Core::Hook::Install(0x00CC2040, &CPedAttractor::IsPedAtHeadOfQueue_Impl);
    Core::Hook::Install(0x00CC18C0, &CPedAttractor::ComputeAttractPos_Impl);
    Core::Hook::Install(0x00CC1980, &CPedAttractor::ComputeAttractHeading_Impl);
    Core::Hook::Install(0x00CC34B0, &CPedAttractor::BroadcastDeparture_Impl);

    // --- Subclass Constructors ---
    Core::Hook::Install(0x00CC2B60, &CPedTriggerScriptAttractor::Constructor);
    Core::Hook::Install(0x00CC2C10, &CPedAtmAttractor::Constructor);
    Core::Hook::Install(0x00CC2C80, &CPedSeatAttractor::Constructor);
    Core::Hook::Install(0x00CC2CE0, &CPedStopAttractor::Constructor);
    Core::Hook::Install(0x00CC2D40, &CPedPizzaAttractor::Constructor);
    Core::Hook::Install(0x00CC2DB0, &CPedShelterAttractor::Constructor);
    Core::Hook::Install(0x00CC2E20, &CPedLookAtAttractor::Constructor);
    Core::Hook::Install(0x00CC2E80, &CPedParkAttractor::Constructor);
    Core::Hook::Install(0x00CC2F50, &CPedStepAttractor::Constructor);

    // --- Subclass Overrides ---
    Core::Hook::Install(0x00CC2DA0, &CPedPizzaAttractor_GetPizzaUnk_Hook);
    Core::Hook::Install(0x00CC20C0, &CPedShelterAttractor::ComputeAttractPos_Impl);
    Core::Hook::Install(0x00CC1820, &CPedShelterAttractor::ComputeAttractHeading_Impl);
    Core::Hook::Install(0x00CC3620, &CPedShelterAttractor::BroadcastDeparture_Impl);

    Core::Log::Info("[PedAttractor] CPedAttractor and 9 subclass hooks installed.");
}
