#include "StdInc.h"
#include "Game/TasksSimple.h"
#include "Game/Timer.h"

namespace
{
    // Harici Ped/Event iç alan yardımcıları (Ped.h / Event.h pakette yer almadığından offset doğrulamalı)
    inline void* GetPedIK(CPed* pPed)
    {
        return reinterpret_cast<uint8_t*>(pPed) + 0xBC0;
    }

    inline uint8_t* GetPedWeapons(CPed* pPed)
    {
        return reinterpret_cast<uint8_t*>(pPed) + 0x2B0;
    }

    inline void* GetPedHeldObject(CPed* pPed)
    {
        return *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(pPed) + 0x2DC);
    }

    inline uint32_t& GetPedFlags2(CPed* pPed)
    {
        return *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(pPed) + 0x26C);
    }

    inline uint32_t GetEventTimeMs(const CEvent* pEvent)
    {
        return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(pEvent) + 0x1C);
    }

    // 0x009A9CF0 (sub_9A9CF0): CPedWeapons::GetActiveWeaponData saf C++ implementasyonu
    inline void* GetActiveWeaponData(const uint8_t* pPedWeapons)
    {
        const auto* pObject = *reinterpret_cast<const uint8_t* const*>(pPedWeapons + 0x2C);
        const int32_t activeSlot = *reinterpret_cast<const int32_t*>(pPedWeapons + 0x18);
        if (pObject != nullptr)
        {
            void* pWeaponData = *reinterpret_cast<void* const*>(pObject + 0x25C);
            if (!pWeaponData)
                return nullptr;

            const int32_t weaponType = *reinterpret_cast<const int32_t*>(static_cast<const uint8_t*>(pWeaponData) + 0x18);
            const int32_t slotOffset = (activeSlot + 5) * 3;
            const int32_t slotWeaponType = *reinterpret_cast<const int32_t*>(pPedWeapons + slotOffset * 4);
            return (weaponType == slotWeaponType) ? pWeaponData : nullptr;
        }

        if (activeSlot == 0 || activeSlot == 10)
            return *reinterpret_cast<void* const*>(pPedWeapons + 0x38);

        return nullptr;
    }

    // 0x00448330 (sub_448330): kare adımını milisaniyeye çevirme
    inline uint32_t GetFrameStepMsTruncated()
    {
        return static_cast<uint32_t>(static_cast<int32_t>(CTimer::ms_fFrameTimeStep * 1000.0f));
    }
}

CTask* CTaskSimpleTriggerLookAt::Clone_Impl() const {
    int32_t durationMs = m_nDurationMs;
    int32_t boneTag    = m_nBoneTag;
    if (boneTag > -1 && m_pTargetEntity == nullptr) {
        boneTag    = -1;
        durationMs = 100;
    }

    auto* pClone = TaskPoolAlloc<CTaskSimpleTriggerLookAt>();
    if (!pClone)
        return nullptr;

    // 0x00A20FF0 -> __thiscall CTaskSimpleTriggerLookAt::Ctor (harici)
    return Core::Hook::CallMethod<CTask*>(
        0x00A20FF0, pClone,
        m_pTargetEntity, durationMs, boneTag, &m_vecOffset,
        m_nLookFlags, m_fSpeed, m_nBlendTimeMs, m_nPriority);
}

bool CTaskSimpleTriggerLookAt::ProcessPed_Impl(CPed* pPed) {
    if (!m_bHasEntity || m_pTargetEntity != nullptr) {
        // 0x00959CC0 -> __thiscall CPedIK::LookAt (harici)
        Core::Hook::CallMethod<void>(
            0x00959CC0, GetPedIK(pPed),
            "TaskTriggerLookAt", 0, m_pTargetEntity, m_nDurationMs, m_nBoneTag,
            &m_vecOffset, m_nLookFlags, m_nBlendTimeMs, m_nBlendTimeMs, static_cast<int32_t>(m_nPriority));
    }
    return true;
}

eTaskType CTaskSimpleSwapWeapon::GetTaskType_Impl() const {
    return TASK_SIMPLE_SWAP_WEAPON;
}

CTask* CTaskSimpleSwapWeapon::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskSimpleSwapWeapon>();
    if (!pClone)
        return nullptr;

    // 0x00AA6780 (sub_AA6780): CTaskSimpleSwapWeapon::Ctor (CTaskSimple::Ctor 0x00A28AD0 çağırır)
    Core::Hook::CallMethod<CTaskSimple*>(0x00A28AD0, static_cast<CTaskSimple*>(pClone));
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00D8FD0C);
    pClone->m_nSwapFlags     = m_nSwapFlags;
    pClone->m_nWaitElapsedMs = 0;
    pClone->m_nNewWeaponType = -1;
    pClone->m_nOldWeaponType = -1;
    pClone->m_fHidePhase     = 0.0f;
    return pClone;
}

bool CTaskSimpleSwapWeapon::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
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
        // 0x00AA67D0: alt yordamlar sub_9AC110 / sub_987730 açılmamış
        Core::Hook::CallMethod<void>(0x00AA67D0, this, pPed);
    } else if (m_nNewWeaponType == 0) {
        uint8_t* pPedWeapons = GetPedWeapons(pPed);
        void* pHeldObj = GetPedHeldObject(pPed);
        if (pHeldObj && !GetActiveWeaponData(pPedWeapons)) {
            void* pWeaponData = *reinterpret_cast<void**>(static_cast<uint8_t*>(pHeldObj) + 0x25C);
            // 0x00447370: xlive_5020 şifreli tamsayı okuyucusu (GfwL bağımlılığı)
            const int32_t ammoCount = Core::Hook::CallMethod<int32_t>(0x00447370, static_cast<uint8_t*>(pWeaponData) + 0x60);
            if (ammoCount != 0 || priority != 1) {
                // 0x009ABF00: alt yordam sub_9ABBB0 açılmamış
                Core::Hook::CallMethod<void>(0x009ABF00, pPedWeapons, pPed, 0, 0);
            } else {
                // 0x009AB940: alt yordamlar sub_9AB0A0 / sub_497330 açılmamış
                Core::Hook::CallMethod<void>(0x009AB940, pPedWeapons, pPed, 1);
            }
        }
    }

    if (m_pAnimPlayer != nullptr) {
        StopAnim(priority == 2 ? 1000.0f : -8.0f);
    }
    return true;
}

CTaskSimpleSwapWeapon* CTaskSimpleSwapWeapon::ScalarDtor_Impl(uint8_t flags) {
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00D8FD0C);
    CTaskSimple::Destructor();
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskSimpleFall::GetTaskType_Impl() const {
    return TASK_SIMPLE_FALL;
}

CTask* CTaskSimpleFall::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskSimpleFall>();
    if (!pClone)
        return nullptr;

    // 0x00C73720 (sub_C73720): CTaskSimpleFall::Ctor
    Core::Hook::CallMethod<CTaskSimple*>(0x00A28AD0, static_cast<CTaskSimple*>(pClone));
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00DC27A4);
    pClone->m_nState           = 0;
    pClone->m_pAnimBlend       = nullptr;
    pClone->m_nInitialGroundMs = m_nInitialGroundMs;
    pClone->m_nRemainGroundMs  = m_nInitialGroundMs;
    if (m_nAnimId == -1 || m_nAnimGroupId == -1) {
        pClone->m_nAnimGroupId = 0x2C;
        pClone->m_nAnimId      = 0xBA;
    } else {
        pClone->m_nAnimGroupId = m_nAnimGroupId;
        pClone->m_nAnimId      = m_nAnimId;
    }
    return pClone;
}

bool CTaskSimpleFall::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (priority == 2) {
        // 0x00C73770: anim blend serbest bırakma (sub_A4DBC0 / sub_A4C350 açılmamış)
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
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00DC27A4);
    Core::Hook::CallMethod<void>(0x00C73770, this, -8.0f);
    CTaskSimple::Destructor();
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskSimpleGetUp::GetTaskType_Impl() const {
    return TASK_SIMPLE_GET_UP;
}

CTask* CTaskSimpleGetUp::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskSimpleGetUp>();
    if (!pClone)
        return nullptr;

    // 0x00C737B0 (sub_C737B0): CTaskSimpleGetUp::Ctor
    Core::Hook::CallMethod<CTaskSimple*>(0x00A28AD0, static_cast<CTaskSimple*>(pClone));
    *reinterpret_cast<uintptr_t*>(pClone) = Core::Rebase(0x00DC27FC);
    pClone->m_nState              = 0;
    pClone->m_bCheckRagdollBlend  = m_bCheckRagdollBlend;
    pClone->m_bUsedGroup4         = false;
    pClone->m_bEarlyBlendOut      = false;
    pClone->m_fEarlyBlendOutPhase = 1.0f;
    if (m_nAnimId == -1 || m_nAnimGroupId == -1) {
        pClone->m_nAnimGroupId = 5;
        pClone->m_nAnimId      = 0x66;
    } else {
        pClone->m_nAnimGroupId = m_nAnimGroupId;
        pClone->m_nAnimId      = m_nAnimId;
    }
    return pClone;
}

bool CTaskSimpleGetUp::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    uint32_t& pedFlags2 = GetPedFlags2(pPed);

    if (priority == 2) {
        StopAnim(-1000.0f);
        m_nState = 3;
        pedFlags2 |= 1u;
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
                const uint32_t eventTimeMs = GetEventTimeMs(pEvent);
                const float elapsedMs = static_cast<float>(CTimer::ms_nTimeMs - eventTimeMs);
                const uint32_t stepMs = GetFrameStepMsTruncated();
                if (elapsedMs <= static_cast<float>(stepMs) * 3.0f)
                    allowAbort = true;
            }
        }

        if (allowAbort) {
            StopAnim(-8.0f);
            m_nState = 3;
            pedFlags2 |= 1u;
            return true;
        }
    }
    return false;
}

CTaskSimpleGetUp* CTaskSimpleGetUp::ScalarDtor_Impl(uint8_t flags) {
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(0x00DC27FC);
    CTaskSimple::Destructor();
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskSimpleJumpLaunch::GetTaskType_Impl() const {
    return TASK_SIMPLE_JUMP_LAUNCH;
}

CTask* CTaskSimpleJumpLaunch::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskSimpleJumpLaunch>();
    if (!pClone)
        return nullptr;

    // 0x00AB5460 (sub_AB5460): CTaskSimpleJumpLaunch::Ctor (CTaskSimple::Ctor 0x00A28AD0 çağırır)
    return Core::Hook::CallMethod<CTask*>(0x00AB5460, pClone, m_nJumpFlags, 0);
}

bool CTaskSimpleJumpLaunch::MakeAbortable_Impl(CPed* /*pPed*/, int32_t priority, const CEvent* /*pEvent*/) {
    if (priority != 2)
        return false;
    StopAnim(-8.0f);
    m_nLaunchFlags &= ~8u;
    return true;
}

CTaskSimpleJumpLaunch* CTaskSimpleJumpLaunch::ScalarDtor_Impl(uint8_t flags) {
    // 0x00AB4280: CEntity::CleanUpOldReference bağımlılığı nedeniyle korundu
    Core::Hook::CallMethod<void>(0x00AB4280, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskSimpleClimb::GetTaskType_Impl() const {
    return TASK_SIMPLE_CLIMB;
}

CTask* CTaskSimpleClimb::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskSimpleClimb>();
    if (!pClone)
        return nullptr;
    // 0x00CB2730: CTaskSimpleClimb::Ctor (harici)
    return Core::Hook::CallMethod<CTask*>(
        0x00CB2730, pClone, m_pClimbEntity, &m_vecTargetPos, m_fHeading, (m_nClimbFlags & 1u) != 0, m_nClimbType);
}

CTaskSimpleClimb* CTaskSimpleClimb::ScalarDtor_Impl(uint8_t flags) {
    // 0x00CB20F0: CEntity::CleanUpOldReference bağımlılığı nedeniyle korundu
    Core::Hook::CallMethod<void>(0x00CB20F0, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskSimpleClimbLadder::GetTaskType_Impl() const {
    return TASK_SIMPLE_CLIMB_LADDER;
}

CTask* CTaskSimpleClimbLadder::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskSimpleClimbLadder>();
    if (!pClone)
        return nullptr;
    // 0x00CADB70: CTaskSimpleClimbLadder::Ctor (harici)
    return Core::Hook::CallMethod<CTask*>(
        0x00CADB70, pClone, m_nLadderFlags, &m_vecTop, &m_vecBottom, &m_vecStartPos,
        m_fHeading, m_bCanGetOffTop, m_nState);
}

CTaskSimpleClimbLadder* CTaskSimpleClimbLadder::ScalarDtor_Impl(uint8_t flags) {
    // 0x00CAF080: alt yordam sub_CAE150 açılmadığı için korundu
    Core::Hook::CallMethod<void>(0x00CAF080, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskSimpleSlideToCoord::GetTaskType_Impl() const {
    return TASK_SIMPLE_SLIDE_TO_COORD;
}

bool CTaskSimpleSlideToCoord::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if ((m_nSlideFlags & 2u) != 0) {
        // 0x00A62750: CTaskSimpleRunNamedAnim::MakeAbortable (TasksSimpleMisc.cpp içinde hooklu, header pakette yok)
        return Core::Hook::CallMethod<bool>(0x00A62750, this, pPed, priority, pEvent);
    }
    return true;
}

CTask* CTaskSimpleSlideToCoord::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskSimpleSlideToCoord>();
    if (!pClone)
        return nullptr;

    CTaskSimpleSlideToCoord* pResult = nullptr;
    if ((m_nSlideFlags & 2u) == 0) {
        // 0x00A0B120 / 0x00A0B1F0: CTaskSimpleSlideToCoord::Ctor varyantları (harici)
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
    // 0x00A0B2C0: alt yordam sub_A622E0 açılmadığı için korundu
    Core::Hook::CallMethod<void>(0x00A0B2C0, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

eTaskType CTaskSimplePlayRandomAmbients::GetTaskType_Impl() const {
    return TASK_SIMPLE_PLAY_RANDOM_AMBIENTS;
}

CTask* CTaskSimplePlayRandomAmbients::Clone_Impl() const {
    auto* pClone = TaskPoolAlloc<CTaskSimplePlayRandomAmbients>();
    if (!pClone)
        return nullptr;
    const TaskVec4* pLookTarget = (m_nAmbientFlags & 2u) != 0 ? &m_vecLookAtTarget : nullptr;
    // 0x0097F590: CTaskSimplePlayRandomAmbients::Ctor (harici)
    return Core::Hook::CallMethod<CTask*>(
        0x0097F590, pClone, pLookTarget, m_fNextPlayTimer,
        (m_nAmbientFlags & 1u) != 0, (m_nAmbientFlags2 & 2u) != 0,
        (m_nAmbientFlags2 & 4u) != 0, m_nContextFlags);
}

CTaskSimplePlayRandomAmbients* CTaskSimplePlayRandomAmbients::ScalarDtor_Impl(uint8_t flags) {
    // 0x00982E10: alt yordamlar sub_982900 / sub_A4C350 / sub_A4DBC0 / sub_8DA450 açılmamış
    Core::Hook::CallMethod<void>(0x00982E10, this);
    if ((flags & 1u) != 0)
        TaskPoolFree(this);
    return this;
}

void InstallTasksSimpleHooks() {
    Core::Hook::Install(0x00A239A0, &CTaskSimpleTriggerLookAt::Clone_Impl);
    Core::Hook::Install(0x00A1EA50, &CTaskSimpleTriggerLookAt::ProcessPed_Impl);

    Core::Hook::Install(0x004D41A0, &CTaskSimpleSwapWeapon::GetTaskType_Impl);
    Core::Hook::Install(0x00AA6E00, &CTaskSimpleSwapWeapon::Clone_Impl);
    Core::Hook::Install(0x00AA6870, &CTaskSimpleSwapWeapon::MakeAbortable_Impl);
    Core::Hook::Install(0x00AA6E30, &CTaskSimpleSwapWeapon::ScalarDtor_Impl);

    Core::Hook::Install(0x004D0D50, &CTaskSimpleFall::GetTaskType_Impl);
    Core::Hook::Install(0x00C73CC0, &CTaskSimpleFall::Clone_Impl);
    Core::Hook::Install(0x00C73B10, &CTaskSimpleFall::MakeAbortable_Impl);
    Core::Hook::Install(0x00C741C0, &CTaskSimpleFall::ScalarDtor_Impl);

    Core::Hook::Install(0x00C73810, &CTaskSimpleGetUp::GetTaskType_Impl);
    Core::Hook::Install(0x00C73CF0, &CTaskSimpleGetUp::Clone_Impl);
    Core::Hook::Install(0x00C73830, &CTaskSimpleGetUp::MakeAbortable_Impl);
    Core::Hook::Install(0x00C741F0, &CTaskSimpleGetUp::ScalarDtor_Impl);

    Core::Hook::Install(0x00AB42B0, &CTaskSimpleJumpLaunch::GetTaskType_Impl);
    Core::Hook::Install(0x00AB6060, &CTaskSimpleJumpLaunch::Clone_Impl);
    Core::Hook::Install(0x00AB42C0, &CTaskSimpleJumpLaunch::MakeAbortable_Impl);
    Core::Hook::Install(0x00AB7960, &CTaskSimpleJumpLaunch::ScalarDtor_Impl);

    Core::Hook::Install(0x004D2650, &CTaskSimpleClimb::GetTaskType_Impl);
    Core::Hook::Install(0x00CB3890, &CTaskSimpleClimb::Clone_Impl);
    Core::Hook::Install(0x00CB4AF0, &CTaskSimpleClimb::ScalarDtor_Impl);

    Core::Hook::Install(0x00CADCE0, &CTaskSimpleClimbLadder::GetTaskType_Impl);
    Core::Hook::Install(0x00CAFAD0, &CTaskSimpleClimbLadder::Clone_Impl);
    Core::Hook::Install(0x00CB0F60, &CTaskSimpleClimbLadder::ScalarDtor_Impl);

    Core::Hook::Install(0x00A0B1E0, &CTaskSimpleSlideToCoord::GetTaskType_Impl);
    Core::Hook::Install(0x00A0B2D0, &CTaskSimpleSlideToCoord::MakeAbortable_Impl);
    Core::Hook::Install(0x00A132C0, &CTaskSimpleSlideToCoord::Clone_Impl);
    Core::Hook::Install(0x00A19940, &CTaskSimpleSlideToCoord::ScalarDtor_Impl);

    Core::Hook::Install(0x004D3620, &CTaskSimplePlayRandomAmbients::GetTaskType_Impl);
    Core::Hook::Install(0x00980640, &CTaskSimplePlayRandomAmbients::Clone_Impl);
    Core::Hook::Install(0x00984220, &CTaskSimplePlayRandomAmbients::ScalarDtor_Impl);
}
