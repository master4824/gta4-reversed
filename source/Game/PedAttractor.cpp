#include "StdInc.h"
#include "Game/PedAttractor.h"
#include "Game/Entity.h"
#include "Game/Effect2d.h"
#include "Game/Task.h"
#include "Core/Pool.h"
#include "Core/Hook.h"
#include "Core/Log.h"
#include <cmath>
#include <cstring>
#include <intrin.h>
#include <numbers>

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
constexpr uintptr_t kAddr_Atan2_Heading                = 0x00A4E320;

struct SAttractorPedSequence
{
    CPed*  m_pPed = nullptr;      // +0x00
    void*  m_pSeqTask = nullptr;  // +0x04
    int32  m_nUnk08 = -1;         // +0x08
    uint8  m_bActive = 0;         // +0x0C
    uint8  m_pad0D[3]{};          // +0x0D..+0x0F
};
VALIDATE_SIZE(SAttractorPedSequence, 0x10);

inline void SetVTable(void* obj, uintptr_t gameVTableAddr)
{
    *reinterpret_cast<uintptr_t*>(obj) = Core::Rebase(gameVTableAddr);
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

// 0x009E9440: Set entity matrix from 4-float { x, y, z, heading }
void InitMatrixFromPosHeading(const float* posHeading, CMatrix* outMat)
{
    auto* rawMat = reinterpret_cast<float*>(outMat);
    rawMat[12] = posHeading[0];
    rawMat[13] = posHeading[1];
    rawMat[14] = posHeading[2];
    rawMat[15] = posHeading[3];

    const float c = std::cos(posHeading[3]);
    const float s = std::sin(posHeading[3]);

    rawMat[0]  = c;
    rawMat[1]  = s;
    rawMat[2]  = 0.0f;
    rawMat[4]  = -s;
    rawMat[5]  = c;
    rawMat[6]  = 0.0f;
    rawMat[8]  = 0.0f;
    rawMat[9]  = 0.0f;
    rawMat[10] = 1.0f;
}

// 0x00CC1B90: Transform effect local position by matrix
void ComputeEffectWorldPos(C2dEffect* pEffect, CMatrix* pMat, float* outPos)
{
    float tmp[4]{};
    const float* res = Core::Hook::Call<const float*>(0x00C2FCC0, tmp, pMat, pEffect);
    outPos[0] = res[0];
    outPos[1] = res[1];
    outPos[2] = res[2];
    outPos[3] = res[3];
}

// 0x00CC1C90 / 0x00CC1BE0: Transform local direction vector by 3x3 matrix
void TransformDirection(const CMatrix& mat, const float* localDir, float* outDir)
{
    const float lx = localDir[0];
    const float ly = localDir[1];
    const float lz = localDir[2];

    outDir[0] = mat.right.x * lx + mat.up.x * ly + mat.at.x * lz;
    outDir[1] = mat.right.y * lx + mat.up.y * ly + mat.at.y * lz;
    outDir[2] = mat.right.z * lx + mat.up.z * ly + mat.at.z * lz;
    outDir[3] = 0.0f;
}

// 0x00CC1780 / 0x00CC17D0: Symmetric random jitter in [-range, +range]
float RandomSymmetricJitter(float range)
{
    const float t = static_cast<float>(Core::GameCRT::Rand()) * (1.0f / 32767.0f);
    return -range + t * (2.0f * range);
}

// 0x00CC1A10: Lazy-initialize and lookup shelter attract offset table
const float* GetShelterAttractOffset(int32 queueIdx)
{
    uint16& count = Core::StaticRef<uint16>(0x00F429F4);
    float* table = Core::StaticRef<float*>(0x00F429F0);

    if (count == 0)
    {
        const float randScale = Core::StaticRef<float>(0x00EBE17C);
        const float maxAngle  = Core::StaticRef<float>(0x00EBDEE4);
        const float maxRadius = Core::StaticRef<float>(0x00DCB2A4);
        const float minDistSq = Core::StaticRef<float>(0x00D50398);

        for (int32 i = 0; i < 5; ++i)
        {
            float x = 0.0f;
            float y = 0.0f;
            bool overlap = false;
            do
            {
                overlap = false;
                const float angle  = static_cast<float>(Core::GameCRT::Rand()) * randScale * maxAngle;
                const float radius = static_cast<float>(Core::GameCRT::Rand()) * randScale * maxRadius;
                x = std::sin(angle) * radius;
                y = std::cos(angle) * radius;

                const int32 curCount = static_cast<int32>(count);
                for (int32 j = 0; j < curCount; ++j)
                {
                    const float dx = table[j * 4 + 0] - x;
                    const float dy = table[j * 4 + 1] - y;
                    const float dz = table[j * 4 + 2];
                    const float distSq = dx * dx + dy * dy + dz * dz;
                    if (distSq < minDistSq)
                    {
                        overlap = true;
                        break;
                    }
                }
            }
            while (overlap);

            const uint16 slotIdx = count;
            ++count;
            float* slot = table + static_cast<size_t>(slotIdx) * 4u;
            slot[0] = x;
            slot[1] = y;
            slot[2] = 0.0f;
        }
    }

    return table + static_cast<size_t>(queueIdx) * 4u;
}

// 0x00A1E770: Add subtask to CTaskComplexSequence, deleting subtask on failure
bool SequenceAddTask(void* pSeqTask, void* pSubTask)
{
    if (Core::Hook::CallMethod<bool>(
            0x00A1E5F0, reinterpret_cast<uint8*>(pSeqTask) + 0x14, pSubTask))
    {
        return true;
    }

    if (pSubTask != nullptr)
    {
        auto* vtbl = *reinterpret_cast<void***>(pSubTask);
        using ScalarDtorFn = void(__thiscall*)(void*, uint8);
        reinterpret_cast<ScalarDtorFn>(vtbl[0])(pSubTask, 1);
    }
    return false;
}

// 0x00CC2060: Find ped index in queue
int32 FindQueuedPedIndex(CPed* const* begin, CPed* const* end, const CPed* pPed)
{
    const int32 count = static_cast<int32>(end - begin);
    for (int32 i = 0; i < count; ++i)
    {
        if (begin[i] == pPed)
            return i;
    }
    return -1;
}

// 0x00CC2550: Erase ped from queue vector
void RemovePedFromQueue(CPed** begin, CPed**& end, const CPed* pPed)
{
    for (CPed** it = begin; it != end; ++it)
    {
        if (*it == pPed)
        {
            CPed** next = it + 1;
            if (next != end)
            {
                std::memmove(it, next, static_cast<size_t>(reinterpret_cast<uint8*>(end) - reinterpret_cast<uint8*>(next)));
            }
            --end;
            return;
        }
    }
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
            InitMatrixFromPosHeading(reinterpret_cast<const float*>(&m_pEntity->m_vecPos), m_pEntity->m_pMatrix);
        }
        mat.right = m_pEntity->m_pMatrix->right;
        mat.up    = m_pEntity->m_pMatrix->up;
        mat.at    = m_pEntity->m_pMatrix->at;
        mat.pos   = m_pEntity->m_pMatrix->pos;
    }

    ComputeEffectWorldPos(pEffect, &mat, m_vPos);
    const auto* effectBytes = reinterpret_cast<const uint8*>(pEffect);
    TransformDirection(mat, reinterpret_cast<const float*>(effectBytes + 0x10), m_vQueueDir);
    TransformDirection(mat, reinterpret_cast<const float*>(effectBytes + 0x1C), m_vLookDir);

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
    RageFree(m_pUnk30);
    RageFree(m_pQueueBegin);
    RageFree(m_pUnk18);
    if ((flags & 1u) != 0)
    {
        // 0x00C79660 is unhooked CPool::Delete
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
    outPos[0] = m_vPos[0] - (m_vQueueDir[0] * scale);
    outPos[1] = m_vPos[1] - (m_vQueueDir[1] * scale);
    outPos[2] = m_vPos[2] - (m_vQueueDir[2] * scale);
    outPos[3] = m_vQueueDir[3];

    if (queueIdx != 0)
    {
        outPos[0] += RandomSymmetricJitter(m_fUnk54);
        outPos[1] += RandomSymmetricJitter(m_fUnk54);
    }
}

// 0x00CC1980
float* __thiscall CPedAttractor::ComputeAttractHeading_Impl(int32 queueIdx, float* outHeading)
{
    if (m_pEffect != nullptr)
    {
        const float dx = (queueIdx != 0) ? m_vQueueDir[0] : m_vLookDir[0];
        const float dy = (queueIdx != 0) ? m_vQueueDir[1] : m_vLookDir[1];
        // 0x00A4E320 is unhooked fwAngle::GetRadianAngleBetweenPoints
        *outHeading = Core::Hook::Call<float>(kAddr_Atan2_Heading, dx, dy, 0.0f, 0.0f);
        if (queueIdx != 0)
        {
            *outHeading += RandomSymmetricJitter(m_fUnk58);
        }
    }
    return outHeading;
}

// 0x00CC2590
void __thiscall CPedAttractor::RemovePedSequence(CPed* pPed)
{
    auto* begin = reinterpret_cast<SAttractorPedSequence*>(m_pUnk30);
    auto* end   = reinterpret_cast<SAttractorPedSequence*>(m_nUnk34);
    if (begin == end)
        return;

    for (SAttractorPedSequence* it = begin; it != end; ++it)
    {
        if (it->m_pPed == pPed)
        {
            SAttractorPedSequence* next = it + 1;
            if (next != end)
            {
                Core::Hook::Call<void>(0x00CC1850, next, end, it, &pPed, 0);
            }
            m_nUnk34 -= static_cast<uint32>(sizeof(SAttractorPedSequence));
            return;
        }
    }
}

// 0x00CC3160
void __thiscall CPedAttractor::AssignPedSequence(CPed* pPed, void* pSeqTask)
{
    auto* begin = reinterpret_cast<SAttractorPedSequence*>(m_pUnk30);
    auto* end   = reinterpret_cast<SAttractorPedSequence*>(m_nUnk34);
    auto* cap   = reinterpret_cast<SAttractorPedSequence*>(m_nUnk38);
    const int32 count = static_cast<int32>(end - begin);

    SAttractorPedSequence* found = nullptr;
    for (int32 i = 0; i < count; ++i)
    {
        if (begin[i].m_pPed == pPed)
        {
            found = &begin[i];
            break;
        }
    }

    auto pushGlobalSeq = [&](void** taskRef) {
        auto** gEnd = Core::StaticRef<void**>(0x017168C8);
        auto** gCap = Core::StaticRef<void**>(0x017168CC);
        if (gEnd != gCap)
        {
            if (gEnd != nullptr)
                *gEnd = *taskRef;
            Core::StaticRef<void**>(0x017168C8) = gEnd + 1;
        }
        else
        {
            Core::Hook::CallMethod<void>(
                0x00CC2380,
                reinterpret_cast<void*>(Core::Rebase(0x017168C4)),
                gEnd,
                taskRef,
                &pSeqTask,
                1,
                1);
        }
    };

    if (found != nullptr)
    {
        if (found->m_bActive == 0 && found->m_pSeqTask != nullptr)
        {
            Core::Hook::CallStdcall<void>(0x00CC2460, found->m_pSeqTask);
            if (found->m_pSeqTask != nullptr)
            {
                auto* vtbl = *reinterpret_cast<void***>(found->m_pSeqTask);
                using ScalarDtorFn = void(__thiscall*)(void*, uint8);
                reinterpret_cast<ScalarDtorFn>(vtbl[0])(found->m_pSeqTask, 1);
            }
        }
        found->m_pSeqTask = pSeqTask;
        found->m_bActive  = 0;
        pushGlobalSeq(&found->m_pSeqTask);
        return;
    }

    SAttractorPedSequence item{ pPed, pSeqTask, -1, 0 };
    if (end != cap)
    {
        if (end != nullptr)
            *end = item;
        m_nUnk34 += static_cast<uint32>(sizeof(SAttractorPedSequence));
    }
    else
    {
        Core::Hook::CallMethod<void>(0x00CC2870, &m_pUnk30, end, &item, &pSeqTask, 1, 1);
    }

    void* taskCopy = pSeqTask;
    pushGlobalSeq(&taskCopy);
}

// 0x00CC33A0
void __thiscall CPedAttractor::UpdateSub18Listeners()
{
    auto* it  = reinterpret_cast<void**>(m_pUnk18);
    auto* end = reinterpret_cast<void**>(m_nUnk1C);
    while (it != end)
    {
        const int32 status = Core::Hook::CallMethod<int32>(0x00CC1890, this);
        Core::Hook::Call<void>(0x00CC3290, *it, status);
        ++it;
    }
}

// 0x00CC34B0
bool __thiscall CPedAttractor::BroadcastDeparture_Impl(CPed* pPed)
{
    const int32 idx = FindQueuedPedIndex(m_pQueueBegin, m_pQueueEnd, pPed);
    if (idx < 0)
        return false;

    int32 nextIdx = idx + 1;
    const int32 count = static_cast<int32>(m_pQueueEnd - m_pQueueBegin);
    if (nextIdx < count)
    {
        int32 waitTimeMs = 2000 * nextIdx;
        int32 slotIdx = idx;
        auto* taskPool = static_cast<CPoolBase*>(CTask::ms_pTaskPool());
        do
        {
            CPed* pQueuedPed = m_pQueueBegin[nextIdx];
            float attractPos[4]{};
            float attractHeading = 0.0f;

            ComputeAttractPos(slotIdx, attractPos);
            ComputeAttractHeading(slotIdx, &attractHeading);
            const float attractUnk = m_fTime2;

            void* pSeqMem = taskPool->New();
            void* pSeqTask = pSeqMem ? Core::Hook::CallMethod<void*>(0x00A20E80, pSeqMem) : nullptr;

            void* pPauseMem = taskPool->New();
            void* pPauseTask = pPauseMem
                ? Core::Hook::CallMethod<void*>(0x00A1D730, pPauseMem, waitTimeMs, 0, 0, 8.0f)
                : nullptr;
            SequenceAddTask(pSeqTask, pPauseTask);

            void* pAttrMem = taskPool->New();
            void* pAttrTask = pAttrMem
                ? Core::Hook::CallMethod<void*>(0x00A0AE00, pAttrMem, this, attractPos, attractHeading, attractUnk, slotIdx, 2)
                : nullptr;
            SequenceAddTask(pSeqTask, pAttrTask);

            AssignPedSequence(pQueuedPed, pSeqTask);

            waitTimeMs += 2000;
            ++nextIdx;
            ++slotIdx;
        }
        while (nextIdx < count);
    }

    RemovePedSequence(pPed);
    RemovePedFromQueue(m_pQueueBegin, m_pQueueEnd, pPed);
    UpdateSub18Listeners();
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

    const float* pOffset = GetShelterAttractOffset(queueIdx);
    outPos[0] = pOffset[0] + m_vPos[0];
    outPos[1] = pOffset[1] + m_vPos[1];
    outPos[2] = pOffset[2] + m_vPos[2];
    outPos[3] = 0.0f;
}

// 0x00CC1820
float* __thiscall CPedShelterAttractor::ComputeAttractHeading_Impl(int32 /*queueIdx*/, float* outHeading)
{
    const float r = static_cast<float>(Core::GameCRT::Rand()) * (1.0f / 32767.0f);
    *outHeading = r * (2.0f * std::numbers::pi_v<float>);
    return outHeading;
}

// 0x00CC3620
bool __thiscall CPedShelterAttractor::BroadcastDeparture_Impl(CPed* pPed)
{
    if (FindQueuedPedIndex(m_pQueueBegin, m_pQueueEnd, pPed) < 0)
        return false;

    RemovePedSequence(pPed);
    RemovePedFromQueue(m_pQueueBegin, m_pQueueEnd, pPed);
    UpdateSub18Listeners();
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
    Core::Hook::Install(0x00CC2590, &CPedAttractor::RemovePedSequence);
    Core::Hook::Install(0x00CC3160, &CPedAttractor::AssignPedSequence);
    Core::Hook::Install(0x00CC33A0, &CPedAttractor::UpdateSub18Listeners);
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
