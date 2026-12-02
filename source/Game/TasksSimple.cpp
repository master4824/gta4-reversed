#include "StdInc.h"
#include "Core/Log.h"
#include "Game/TasksSimple.h"

// ============================================================================
// CTaskSimpleTriggerLookAt
// ============================================================================
CTask* CTaskSimpleTriggerLookAt::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskSimpleTriggerLookAt::Clone_Impl", "[TASK] CTaskSimpleTriggerLookAt::Clone_Impl");
    int32_t durationMs = m_nDurationMs;
    int32_t boneTag    = m_nBoneTag;
    if (boneTag > -1 && m_pTargetEntity == nullptr) {
        boneTag    = -1;
        durationMs = 100;
    }

    auto* pClone = TaskPoolAlloc<CTaskSimpleTriggerLookAt>();
    if (!pClone)
        return nullptr;

    // 0x00A20FF0 [r20] -> __thiscall CTaskSimpleTriggerLookAt::Ctor
    return Core::Hook::CallMethod<CTask*>(
        0x00A20FF0, pClone,
        m_pTargetEntity, durationMs, boneTag, &m_vecOffset,
        m_nLookFlags, m_fSpeed, m_nBlendTimeMs, m_nPriority);
}

bool CTaskSimpleTriggerLookAt::ProcessPed_Impl(CPed* pPed) {
    Core::Log::InfoOnce("CTaskSimpleTriggerLookAt::ProcessPed_Impl", "[TASK] CTaskSimpleTriggerLookAt::ProcessPed_Impl");
    if (!m_bHasEntity || m_pTargetEntity != nullptr) {
        // 0x00959CC0 [r28] -> __thiscall CPedIK::LookAt
        Core::Hook::CallMethod<void>(
            0x00959CC0, pPed,
            "TaskTriggerLookAt", 0, m_pTargetEntity, m_nDurationMs, m_nBoneTag,
            &m_vecOffset, m_nLookFlags, m_nBlendTimeMs, m_nBlendTimeMs, static_cast<int32_t>(m_nPriority));
    }
    return true;
}

// ============================================================================
// CTaskSimpleSwapWeapon
// ============================================================================
eTaskType CTaskSimpleSwapWeapon::GetTaskType_Impl() const {
    Core::Log::InfoOnce("CTaskSimpleSwapWeapon::GetTaskType_Impl", "[TASK] CTaskSimpleSwapWeapon::GetTaskType_Impl");
    return TASK_SIMPLE_SWAP_WEAPON;
}

CTask* CTaskSimpleSwapWeapon::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskSimpleSwapWeapon::Clone_Impl", "[TASK] CTaskSimpleSwapWeapon::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskSimpleSwapWeapon>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00AA6780, pClone, m_nSwapFlags);
}

bool CTaskSimpleSwapWeapon::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    Core::Log::InfoOnce("CTaskSimpleSwapWeapon::MakeAbortable_Impl", "[TASK] CTaskSimpleSwapWeapon::MakeAbortable_Impl");
    if (pEvent) {
        using GetEventTypeFn = int32_t(__thiscall*)(const CEvent*);
        auto* pVtbl = *reinterpret_cast<void***>(const_cast<CEvent*>(pEvent));
        if (reinterpret_cast<GetEventTypeFn>(pVtbl[1])(pEvent) == 78)
            return false;
    }

    if (priority != 2) {
        if (priority != 1)
            return false;
        if (pEvent) {
            using GetEventPriorityFn = int32_t(__thiscall*)(const CEvent*);
            auto* pVtbl = *reinterpret_cast<void***>(const_cast<CEvent*>(pEvent));
            if (reinterpret_cast<GetEventPriorityFn>(pVtbl[2])(pEvent) < 71)
                return false;
        }
    }

    if ((m_nSwapFlags & 0x200u) != 0 && ((m_nSwapFlags & 0x10000u) != 0 || priority == 2)) {
        Core::Hook::CallMethod<void>(0x00AA67D0, this, pPed);
    } else if (m_nNewWeaponType == 0) {
        auto* pPedBytes = reinterpret_cast<uint8_t*>(pPed);
        void* pHeldObj  = *reinterpret_cast<void**>(pPedBytes + 0x2DC);
        if (pHeldObj && !Core::Hook::CallMethod<void*>(0x009A9CF0, pPedBytes + 0x2B0)) {
            void* pWeaponData = *reinterpret_cast<void**>(static_cast<uint8_t*>(pHeldObj) + 0x25C);
            int32_t ammoCount = Core::Hook::CallMethod<int32_t>(0x00447370, static_cast<uint8_t*>(pWeaponData) + 0x60);
            if (ammoCount != 0 || priority != 1) {
                Core::Hook::CallStdcall<void>(0x009ABF00, pPed, 0, 0);
            } else {
                Core::Hook::CallStdcall<void>(0x009AB940, pPed, 1);
            }
        }
    }

    if (m_pAnimPlayer != nullptr) {
        StopAnim(priority == 2 ? 1000.0f : -8.0f);
    }
    return true;
}

CTaskSimpleSwapWeapon* CTaskSimpleSwapWeapon::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskSimpleSwapWeapon::ScalarDtor_Impl", "[TASK] CTaskSimpleSwapWeapon::ScalarDtor_Impl");
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00D8FD0C);
    CTaskSimple::Destructor();
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

// ============================================================================
// CTaskSimpleFall
// ============================================================================
eTaskType CTaskSimpleFall::GetTaskType_Impl() const {
    Core::Log::InfoOnce("CTaskSimpleFall::GetTaskType_Impl", "[TASK] CTaskSimpleFall::GetTaskType_Impl");
    return TASK_SIMPLE_FALL;
}

CTask* CTaskSimpleFall::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskSimpleFall::Clone_Impl", "[TASK] CTaskSimpleFall::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskSimpleFall>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00C73720, pClone, m_nAnimGroupId, m_nAnimId, m_nInitialGroundMs);
}

bool CTaskSimpleFall::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    Core::Log::InfoOnce("CTaskSimpleFall::MakeAbortable_Impl", "[TASK] CTaskSimpleFall::MakeAbortable_Impl");
    if (priority == 2) {
        Core::Hook::CallMethod<void>(0x00C73770, this, -1000.0f);
        m_nState          = 4;
        m_nRemainGroundMs = 0;
        return true;
    }

    if (priority == 1 && pEvent != nullptr) {
        auto* pEvtVtbl = *reinterpret_cast<void***>(const_cast<CEvent*>(pEvent));
        auto  getType  = reinterpret_cast<int32_t(__thiscall*)(const CEvent*)>(pEvtVtbl[1]);
        auto  getPrio  = reinterpret_cast<int32_t(__thiscall*)(const CEvent*)>(pEvtVtbl[2]);
        auto  isUrgent = reinterpret_cast<bool(__thiscall*)(const CEvent*)>(pEvtVtbl[6]);

        const int32_t eventType = getType(pEvent);
        auto* pPedVtbl = *reinterpret_cast<void***>(pPed);
        auto  getHealth = reinterpret_cast<float(__thiscall*)(CPed*)>(pPedVtbl[63]);

        const bool canAbort = isUrgent(pEvent)
            || (eventType == 9 && getHealth(pPed) < 1.0f)
            || eventType == 66
            || getPrio(pEvent) == 101
            || eventType == 93;

        if (canAbort) {
            const float blendDelta = (eventType == 66 || eventType == 93) ? -8.0f : -4.0f;
            Core::Hook::CallMethod<void>(0x00C73770, this, blendDelta);
            m_nState          = 4;
            m_nRemainGroundMs = 0;
            return true;
        }
    }
    return false;
}

CTaskSimpleFall* CTaskSimpleFall::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskSimpleFall::ScalarDtor_Impl", "[TASK] CTaskSimpleFall::ScalarDtor_Impl");
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00DC27A4);
    Core::Hook::CallMethod<void>(0x00C73770, this, -8.0f);
    CTaskSimple::Destructor();
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

// ============================================================================
// CTaskSimpleGetUp
// ============================================================================
eTaskType CTaskSimpleGetUp::GetTaskType_Impl() const {
    Core::Log::InfoOnce("CTaskSimpleGetUp::GetTaskType_Impl", "[TASK] CTaskSimpleGetUp::GetTaskType_Impl");
    return TASK_SIMPLE_GET_UP;
}

CTask* CTaskSimpleGetUp::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskSimpleGetUp::Clone_Impl", "[TASK] CTaskSimpleGetUp::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskSimpleGetUp>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00C737B0, pClone, m_nAnimGroupId, m_nAnimId, m_bCheckRagdollBlend);
}

bool CTaskSimpleGetUp::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    Core::Log::InfoOnce("CTaskSimpleGetUp::MakeAbortable_Impl", "[TASK] CTaskSimpleGetUp::MakeAbortable_Impl");
    auto* pPedFlags2 = reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(pPed) + 0x26C);

    if (priority == 2) {
        StopAnim(-1000.0f);
        m_nState = 3;
        *pPedFlags2 |= 1u;
        return true;
    }

    if (priority == 1) {
        bool allowAbort = (pEvent == nullptr);
        if (!allowAbort) {
            auto* pEvtVtbl = *reinterpret_cast<void***>(const_cast<CEvent*>(pEvent));
            auto  getType  = reinterpret_cast<int32_t(__thiscall*)(const CEvent*)>(pEvtVtbl[1]);
            auto  getPrio  = reinterpret_cast<int32_t(__thiscall*)(const CEvent*)>(pEvtVtbl[2]);
            auto  isUrgent = reinterpret_cast<bool(__thiscall*)(const CEvent*)>(pEvtVtbl[6]);

            const int32_t eventType = getType(pEvent);
            if (getPrio(pEvent) > 84 || eventType == 120 || isUrgent(pEvent)) {
                allowAbort = true;
            } else if (eventType == 9) {
                const uint32_t eventTimeMs = *reinterpret_cast<const uint32_t*>(
                    reinterpret_cast<const uint8_t*>(pEvent) + 0x1C);
                const float elapsedMs  = static_cast<float>(CTimer::ms_nTimeMs - eventTimeMs);
                const uint32_t stepMs  = Core::Hook::Call<uint32_t>(0x00448330);
                if (elapsedMs <= static_cast<float>(stepMs) * 3.0f)
                    allowAbort = true;
            }
        }

        if (allowAbort) {
            StopAnim(-8.0f);
            m_nState = 3;
            *pPedFlags2 |= 1u;
            return true;
        }
    }
    return false;
}

CTaskSimpleGetUp* CTaskSimpleGetUp::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskSimpleGetUp::ScalarDtor_Impl", "[TASK] CTaskSimpleGetUp::ScalarDtor_Impl");
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00DC27FC);
    CTaskSimple::Destructor();
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

// ============================================================================
// CTaskSimpleJumpLaunch / Climb / ClimbLadder / SlideToCoord / PlayRandomAmbients
// ============================================================================
eTaskType CTaskSimpleJumpLaunch::GetTaskType_Impl() const {
    Core::Log::InfoOnce("CTaskSimpleJumpLaunch::GetTaskType_Impl", "[TASK] CTaskSimpleJumpLaunch::GetTaskType_Impl");
    return TASK_SIMPLE_JUMP_LAUNCH;
}

CTask* CTaskSimpleJumpLaunch::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskSimpleJumpLaunch::Clone_Impl", "[TASK] CTaskSimpleJumpLaunch::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskSimpleJumpLaunch>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00AB5460, pClone, m_nJumpFlags, 0);
}

bool CTaskSimpleJumpLaunch::MakeAbortable_Impl(CPed* /*pPed*/, int32_t priority, const CEvent* /*pEvent*/) {
    Core::Log::InfoOnce("CTaskSimpleJumpLaunch::MakeAbortable_Impl", "[TASK] CTaskSimpleJumpLaunch::MakeAbortable_Impl");
    if (priority != 2)
        return false;
    StopAnim(-8.0f);
    m_nLaunchFlags &= ~8u;
    return true;
}

CTaskSimpleJumpLaunch* CTaskSimpleJumpLaunch::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskSimpleJumpLaunch::ScalarDtor_Impl", "[TASK] CTaskSimpleJumpLaunch::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00AB4280, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskSimpleClimb::GetTaskType_Impl() const {
    Core::Log::InfoOnce("CTaskSimpleClimb::GetTaskType_Impl", "[TASK] CTaskSimpleClimb::GetTaskType_Impl");
    return TASK_SIMPLE_CLIMB;
}

CTask* CTaskSimpleClimb::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskSimpleClimb::Clone_Impl", "[TASK] CTaskSimpleClimb::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskSimpleClimb>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00CB2730, pClone, m_pClimbEntity, &m_vecTargetPos, m_fHeading, (m_nClimbFlags & 1u) != 0, m_nClimbType);
}

CTaskSimpleClimb* CTaskSimpleClimb::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskSimpleClimb::ScalarDtor_Impl", "[TASK] CTaskSimpleClimb::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00CB20F0, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskSimpleClimbLadder::GetTaskType_Impl() const {
    Core::Log::InfoOnce("CTaskSimpleClimbLadder::GetTaskType_Impl", "[TASK] CTaskSimpleClimbLadder::GetTaskType_Impl");
    return TASK_SIMPLE_CLIMB_LADDER;
}

CTask* CTaskSimpleClimbLadder::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskSimpleClimbLadder::Clone_Impl", "[TASK] CTaskSimpleClimbLadder::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskSimpleClimbLadder>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00CADB70, pClone, m_nLadderFlags, &m_vecTop, &m_vecBottom, &m_vecStartPos,
        m_fHeading, m_bCanGetOffTop, m_nState);
}

CTaskSimpleClimbLadder* CTaskSimpleClimbLadder::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskSimpleClimbLadder::ScalarDtor_Impl", "[TASK] CTaskSimpleClimbLadder::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00CAF080, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskSimpleSlideToCoord::GetTaskType_Impl() const {
    Core::Log::InfoOnce("CTaskSimpleSlideToCoord::GetTaskType_Impl", "[TASK] CTaskSimpleSlideToCoord::GetTaskType_Impl");
    return TASK_SIMPLE_SLIDE_TO_COORD;
}

bool CTaskSimpleSlideToCoord::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    Core::Log::InfoOnce("CTaskSimpleSlideToCoord::MakeAbortable_Impl", "[TASK] CTaskSimpleSlideToCoord::MakeAbortable_Impl");
    if ((m_nSlideFlags & 2u) != 0)
        return Core::Hook::CallMethod<bool>(0x00A62750, this, pPed, priority, pEvent);
    return true;
}

CTask* CTaskSimpleSlideToCoord::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskSimpleSlideToCoord::Clone_Impl", "[TASK] CTaskSimpleSlideToCoord::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskSimpleSlideToCoord>();
    if (!pClone)
        return nullptr;

    CTaskSimpleSlideToCoord* pResult = nullptr;
    if ((m_nSlideFlags & 2u) == 0) {
        pResult = Core::Hook::CallMethod<CTaskSimpleSlideToCoord*>(
            0x00A0B120, pClone, &m_vecTargetPos, m_fTargetHeading, m_fSlideSpeed);
    } else {
        pResult = Core::Hook::CallMethod<CTaskSimpleSlideToCoord*>(
            0x00A0B1F0, pClone, &m_vecTargetPos, m_fTargetHeading, m_fSlideSpeed,
            m_szAnimName, m_szDictName, m_nBlendGroupFlags, m_fBlendDelta,
            (m_nAnimFlags & 0x40u) != 0, m_nAnimFlags);
    }

    if (pResult) {
        pResult->m_fHeadingSpeed = m_fHeadingSpeed;
        pResult->m_fTargetRadius = m_fTargetRadius;
    }
    return pResult;
}

CTaskSimpleSlideToCoord* CTaskSimpleSlideToCoord::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskSimpleSlideToCoord::ScalarDtor_Impl", "[TASK] CTaskSimpleSlideToCoord::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00A0B2C0, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskSimplePlayRandomAmbients::GetTaskType_Impl() const {
    Core::Log::InfoOnce("CTaskSimplePlayRandomAmbients::GetTaskType_Impl", "[TASK] CTaskSimplePlayRandomAmbients::GetTaskType_Impl");
    return TASK_SIMPLE_PLAY_RANDOM_AMBIENTS;
}

CTask* CTaskSimplePlayRandomAmbients::Clone_Impl() const {
    Core::Log::InfoOnce("CTaskSimplePlayRandomAmbients::Clone_Impl", "[TASK] CTaskSimplePlayRandomAmbients::Clone_Impl");
    auto* pClone = TaskPoolAlloc<CTaskSimplePlayRandomAmbients>();
    if (!pClone)
        return nullptr;
    const TaskVec4* pLookTarget = (m_nAmbientFlags & 2u) != 0 ? &m_vecLookAtTarget : nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x0097F590, pClone, pLookTarget, m_fNextPlayTimer,
        (m_nAmbientFlags & 1u) != 0, (m_nAmbientFlags2 & 2u) != 0,
        (m_nAmbientFlags2 & 4u) != 0, m_nContextFlags);
}

CTaskSimplePlayRandomAmbients* CTaskSimplePlayRandomAmbients::ScalarDtor_Impl(uint8_t flags) {
    Core::Log::InfoOnce("CTaskSimplePlayRandomAmbients::ScalarDtor_Impl", "[TASK] CTaskSimplePlayRandomAmbients::ScalarDtor_Impl");
    Core::Hook::CallMethod<void>(0x00982E10, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

// ============================================================================
// Hook Installation (Single-Inheritance Leaf Simple Tasks Only — Zero Shared Stubs)
// ============================================================================
void InstallTasksSimpleHooks() {
    // CTaskSimpleTriggerLookAt
    Core::Hook::Install(0x00A239A0, &CTaskSimpleTriggerLookAt::Clone_Impl);
    Core::Hook::Install(0x00A1EA50, &CTaskSimpleTriggerLookAt::ProcessPed_Impl);

    // CTaskSimpleSwapWeapon
    Core::Hook::Install(0x004D41A0, &CTaskSimpleSwapWeapon::GetTaskType_Impl);
    Core::Hook::Install(0x00AA6E00, &CTaskSimpleSwapWeapon::Clone_Impl);
    Core::Hook::Install(0x00AA6870, &CTaskSimpleSwapWeapon::MakeAbortable_Impl);
    Core::Hook::Install(0x00AA6E30, &CTaskSimpleSwapWeapon::ScalarDtor_Impl);

    // CTaskSimpleFall
    Core::Hook::Install(0x004D0D50, &CTaskSimpleFall::GetTaskType_Impl);
    Core::Hook::Install(0x00C73CC0, &CTaskSimpleFall::Clone_Impl);
    Core::Hook::Install(0x00C73B10, &CTaskSimpleFall::MakeAbortable_Impl);
    Core::Hook::Install(0x00C741C0, &CTaskSimpleFall::ScalarDtor_Impl);

    // CTaskSimpleGetUp
    Core::Hook::Install(0x00C73810, &CTaskSimpleGetUp::GetTaskType_Impl);
    Core::Hook::Install(0x00C73CF0, &CTaskSimpleGetUp::Clone_Impl);
    Core::Hook::Install(0x00C73830, &CTaskSimpleGetUp::MakeAbortable_Impl);
    Core::Hook::Install(0x00C741F0, &CTaskSimpleGetUp::ScalarDtor_Impl);

    // CTaskSimpleJumpLaunch
    Core::Hook::Install(0x00AB42B0, &CTaskSimpleJumpLaunch::GetTaskType_Impl);
    Core::Hook::Install(0x00AB6060, &CTaskSimpleJumpLaunch::Clone_Impl);
    Core::Hook::Install(0x00AB42C0, &CTaskSimpleJumpLaunch::MakeAbortable_Impl);
    Core::Hook::Install(0x00AB7960, &CTaskSimpleJumpLaunch::ScalarDtor_Impl);

    // CTaskSimpleClimb
    Core::Hook::Install(0x004D2650, &CTaskSimpleClimb::GetTaskType_Impl);
    Core::Hook::Install(0x00CB3890, &CTaskSimpleClimb::Clone_Impl);
    Core::Hook::Install(0x00CB4AF0, &CTaskSimpleClimb::ScalarDtor_Impl);

    // CTaskSimpleClimbLadder
    Core::Hook::Install(0x00CADCE0, &CTaskSimpleClimbLadder::GetTaskType_Impl);
    Core::Hook::Install(0x00CAFAD0, &CTaskSimpleClimbLadder::Clone_Impl);
    Core::Hook::Install(0x00CB0F60, &CTaskSimpleClimbLadder::ScalarDtor_Impl);

    // CTaskSimpleSlideToCoord
    Core::Hook::Install(0x00A0B1E0, &CTaskSimpleSlideToCoord::GetTaskType_Impl);
    Core::Hook::Install(0x00A0B2D0, &CTaskSimpleSlideToCoord::MakeAbortable_Impl);
    Core::Hook::Install(0x00A132C0, &CTaskSimpleSlideToCoord::Clone_Impl);
    Core::Hook::Install(0x00A19940, &CTaskSimpleSlideToCoord::ScalarDtor_Impl);

    // CTaskSimplePlayRandomAmbients
    Core::Hook::Install(0x004D3620, &CTaskSimplePlayRandomAmbients::GetTaskType_Impl);
    Core::Hook::Install(0x00980640, &CTaskSimplePlayRandomAmbients::Clone_Impl);
    Core::Hook::Install(0x00984220, &CTaskSimplePlayRandomAmbients::ScalarDtor_Impl);
}
