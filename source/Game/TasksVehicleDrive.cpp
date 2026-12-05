#include "StdInc.h"
#include "Game/TasksVehicleDrive.h"
#include <cmath>

namespace
{
    inline uint8_t* AsBytes(void* p) { return reinterpret_cast<uint8_t*>(p); }

    template <typename T>
    inline T& FieldAt(void* obj, uintptr_t offset)
    {
        return *reinterpret_cast<T*>(AsBytes(obj) + offset);
    }

    inline CTask*& ParentTask(CTask* task) { return FieldAt<CTask*>(task, 0x04); }
    inline CTask*& SubTask(CTask* task) { return FieldAt<CTask*>(task, 0x08); }
    inline uint32_t& TaskFlags(CTask* task) { return FieldAt<uint32_t>(task, 0x0C); }
    inline void*& TaskAnim10(CTask* task) { return FieldAt<void*>(task, 0x10); }

    inline uint32_t GameTimeMs() { return Core::StaticRef<uint32_t>(0x011DDE74); }
    inline float GameTimeStep() { return Core::StaticRef<float>(0x011DDE7C); }

    inline void* GetModelInfoPtr(int16_t modelIndex)
    {
        return (&Core::StaticRef<void*>(0x015F73B0))[modelIndex];
    }

    inline int32_t VCallGetTaskType(CTask* task)
    {
        using Fn = int32_t(__thiscall*)(CTask*);
        return (*reinterpret_cast<Fn**>(task))[3](task);
    }

    inline bool VCallMakeAbortable(CTask* task, CPed* pPed, int priority, CEvent* pEvent)
    {
        using Fn = bool(__thiscall*)(CTask*, CPed*, int, CEvent*);
        return (*reinterpret_cast<Fn**>(task))[5](task, pPed, priority, pEvent);
    }

    inline int32_t VCallGetEventType(CEvent* pEvent)
    {
        using Fn = int32_t(__thiscall*)(CEvent*);
        return (*reinterpret_cast<Fn**>(pEvent))[1](pEvent);
    }

    inline CTask* VCallCreateNextSubTask(CTaskComplex* task, CPed* pPed)
    {
        using Fn = CTask*(__thiscall*)(CTaskComplex*, CPed*);
        return (*reinterpret_cast<Fn**>(task))[18](task, pPed);
    }

    inline CTask* VCallCreateFirstSubTask(CTaskComplex* task, CPed* pPed)
    {
        using Fn = CTask*(__thiscall*)(CTaskComplex*, CPed*);
        return (*reinterpret_cast<Fn**>(task))[19](task, pPed);
    }

    inline CTask* VCallGetSubTaskOfType(CTask* task, int32_t taskType)
    {
        using Fn = CTask*(__thiscall*)(CTask*, int32_t);
        return (*reinterpret_cast<Fn**>(task))[15](task, taskType);
    }

    inline void VCallDeleteTask(CTask* task, uint8_t flags)
    {
        using Fn = void(__thiscall*)(CTask*, uint8_t);
        (*reinterpret_cast<Fn**>(task))[0](task, flags);
    }

    inline bool VCallPedIsPlayer(CPed* pPed)
    {
        using Fn = bool(__thiscall*)(CPed*);
        return (*reinterpret_cast<Fn**>(pPed))[74](pPed); // 0x128 / 4
    }

    inline CTaskVec4* VCallGetMoveSpeed(void* pPhysical, CTaskVec4* outSpeed)
    {
        using Fn = CTaskVec4*(__thiscall*)(void*, CTaskVec4*);
        return (*reinterpret_cast<Fn**>(pPhysical))[59](pPhysical, outSpeed); // 0xEC / 4
    }

    inline bool IsPedInVehicle(CPed* pPed)
    {
        return (FieldAt<uint8_t>(pPed, 0x26C) & 4) != 0 && FieldAt<CVehicle*>(pPed, 0xB40) != nullptr;
    }

    inline CVehicle* GetPedVehicle(CPed* pPed)
    {
        return FieldAt<CVehicle*>(pPed, 0xB40);
    }

    inline float* GetEntityPosPtr(void* pEntity)
    {
        void* pMat = FieldAt<void*>(pEntity, 0x20);
        if (pMat)
            return reinterpret_cast<float*>(AsBytes(pMat) + 0x30);
        return reinterpret_cast<float*>(AsBytes(pEntity) + 0x10);
    }

    inline bool AbortTaskWithFlag(CTask* pTask, CPed* pPed, int priority, CEvent* pEvent)
    {
        if (TaskFlags(pTask) & 1)
            return true;
        if (VCallMakeAbortable(pTask, pPed, priority, pEvent))
        {
            TaskFlags(pTask) |= 2;
            return true;
        }
        return false;
    }

    inline bool IsTimerExpiredInline(CTaskTimerLayout& timer)
    {
        if (!timer.m_bActive)
            return false;
        if (timer.m_bNeedsReset)
        {
            timer.m_nStartTime = GameTimeMs();
            timer.m_bNeedsReset = 0;
        }
        return static_cast<int32_t>(timer.m_nStartTime + timer.m_nDuration) <= static_cast<int32_t>(GameTimeMs());
    }

    inline void SetVehicleSirenBits(CVehicle* pVehicle)
    {
        if (FieldAt<uint8_t>(pVehicle, 0xF6E) & 0x20)
        {
            uint8_t cur = FieldAt<uint8_t>(pVehicle, 0xF69);
            uint8_t flipped = static_cast<uint8_t>((~(cur >> 4) & 1) << 5);
            FieldAt<uint8_t>(pVehicle, 0xF69) = static_cast<uint8_t>(flipped | (cur & 0x9F) | 0x10);
        }
    }

    inline void CleanUpRef(void** ppRef)
    {
        if (*ppRef)
            Core::Hook::CallMethod<void>(0x009E6580, *ppRef, ppRef);
    }

    inline void RegisterRef(void** ppRef, void* pEntity)
    {
        *ppRef = pEntity;
        if (pEntity)
            Core::Hook::CallMethod<void>(0x009E6550, pEntity, ppRef);
    }

    inline float ComputeEntityHeading(void* pEntity)
    {
        void* pMat = FieldAt<void*>(pEntity, 0x20);
        if (pMat)
        {
            float fwdX = FieldAt<float>(pMat, 0x10);
            float fwdY = FieldAt<float>(pMat, 0x14);
            return static_cast<float>(std::atan2(static_cast<double>(-fwdX), static_cast<double>(fwdY)));
        }
        return FieldAt<float>(pEntity, 0x1C);
    }
}

// ============================================================================
// CTaskComplexCarDriveBasic (ID = 709)
// ============================================================================

CTask* __thiscall CTaskComplexCarDriveBasic::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x009B7590, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexCarDriveBasic::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexCarDriveBasic>();
    if (!pClone)
        return nullptr;
    Core::Hook::CallMethod<CTask*>(0x009B74F0, pClone, m_pVehicle, 0);
    pClone->m_nDriveFlags = static_cast<uint8_t>((pClone->m_nDriveFlags & ~1u) | (m_nDriveFlags & 1u));
    return pClone;
}

eTaskType __thiscall CTaskComplexCarDriveBasic::GetTaskType_Impl()
{
    return TASK_COMPLEX_CAR_DRIVE_BASIC;
}

bool __thiscall CTaskComplexCarDriveBasic::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    if (priority == 2 && (!pEvent || VCallGetEventType(pEvent) != 0x78))
    {
        if (AbortTaskWithFlag(SubTask(this), pPed, 2, pEvent))
        {
            if (IsPedInVehicle(pPed))
            {
                CVehicle* pVeh = GetPedVehicle(pPed);
                int32_t seat = Core::Hook::Call<int32_t>(0x00AA6F40, pVeh, pPed);
                uint8_t leaveHelper[0x24];
                Core::Hook::CallMethod<void>(0x00A9CFB0, leaveHelper, m_pVehicle, seat, 0, 0);
                if (FieldAt<int32_t>(pVeh, 0x1350) == 1 && pEvent)
                    leaveHelper[0x1E] = 1;
                Core::Hook::CallMethod<void>(0x00A9ED10, leaveHelper, pPed);
                Core::Hook::CallMethod<void>(0x00A9D020, leaveHelper);
            }
            Core::Hook::CallMethod<void>(0x009B75E0, this, pPed);
            if (m_pBlendAnim)
            {
                Core::Hook::CallMethod<void>(0x00A4C350, m_pBlendAnim, this);
                Core::Hook::CallMethod<void>(0x00A4DBC0, m_pBlendAnim, Core::StaticRef<float>(0x00D886BC));
                m_pBlendAnim = nullptr;
            }
            m_nDriveFlags &= 0xEF;
            return true;
        }
    }

    if (pEvent)
    {
        void* pIntel = FieldAt<void*>(pPed, 0x224);
        using GetTaskMgrFn = void*(__thiscall*)(void*);
        void* pMgr = (*reinterpret_cast<GetTaskMgrFn**>(pIntel))[8](pIntel); // 0x20 / 4
        CTask* pSlotTask = FieldAt<CTask*>(pMgr, 0x0C);
        if (pSlotTask && VCallGetTaskType(pSlotTask) == 0x147)
        {
            void* pMgr2 = (*reinterpret_cast<GetTaskMgrFn**>(pIntel))[8](pIntel);
            if (FieldAt<void*>(pMgr2, 0x08) == nullptr && m_nDriveState == 3)
                return false;
        }
    }

    m_nDriveFlags |= 2;
    if (!AbortTaskWithFlag(SubTask(this), pPed, priority, pEvent))
        return false;

    m_nDriveFlags &= 0xEF;
    if (m_pBlendAnim)
    {
        Core::Hook::CallMethod<void>(0x00A4C350, m_pBlendAnim, this);
        Core::Hook::CallMethod<void>(0x00A4DBC0, m_pBlendAnim, Core::StaticRef<float>(0x00D886BC));
        m_pBlendAnim = nullptr;
    }
    return true;
}

CTask* __thiscall CTaskComplexCarDriveBasic::CreateNextSubTask_Impl(CPed* pPed)
{
    if (m_nDriveState == 0)
    {
        if (!(FieldAt<uint8_t>(m_pVehicle, 0xF64) & 0x10))
        {
            float engineHealth = Core::Hook::CallMethod<float>(0x008AE610, AsBytes(m_pVehicle) + 0x1120);
            if (engineHealth > 0.0f)
                Core::Hook::CallMethod<void>(0x009D3600, m_pVehicle, 0);
        }
    }

    if (m_nDriveState == 3 || m_nDriveState == 6)
    {
        if ((FieldAt<uint32_t>(pPed, 0x264) & 0x100) &&
            !VCallPedIsPlayer(pPed) &&
            FieldAt<uint8_t>(pPed, 0xA70) != 2 &&
            FieldAt<int32_t>(FieldAt<void*>(pPed, 0x21C), 0x12C) != 2 &&
            m_fImpactSpeed > Core::StaticRef<float>(0x00D50978))
        {
            uint8_t damageCalc[0x14];
            uint8_t damageEvent[0x3C] = {};
            uint32_t* damageOut = reinterpret_cast<uint32_t*>(damageEvent + 0x24);
            Core::Hook::CallMethod<void>(0x00AB9470, damageCalc, m_pVehicle, m_fImpactSpeed, 0x31, 0, 0);
            Core::Hook::CallMethod<void>(0x00AB9A00, damageEvent, m_pVehicle, GameTimeMs(), 0x31);
            Core::Hook::CallMethod<void>(0x00ABB170, damageCalc, pPed, damageOut);
            if (damageOut[1] & 0x0C)
            {
                void* pEventGroup = AsBytes(FieldAt<void*>(pPed, 0x224)) + 0x84;
                Core::Hook::CallMethod<void*>(0x00AA80D0, pEventGroup, damageEvent, 0, 1);
            }
            Core::Hook::CallMethod<void>(0x00AB9A80, damageEvent);
        }
        m_fImpactSpeed = 0.0f;
    }

    if (m_nDriveState == 6)
        return nullptr;

    m_nDriveState = 1;
    return Core::Hook::CallMethod<CTask*>(0x009BAFF0, this, pPed);
}

CTask* __thiscall CTaskComplexCarDriveBasic::CreateFirstSubTask_Impl(CPed* pPed)
{
    m_nDriveState = 1;
    using ValidateFn = bool(__thiscall*)(CTaskComplexCarDriveBasic*, CPed*);
    if ((*reinterpret_cast<ValidateFn**>(this))[21](this, pPed))
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x009BAFF0, this, pPed);
}

bool __thiscall CTaskComplexCarDriveBasic::ValidateVehicleState_Impl(CPed* pPed)
{
    if ((m_nDriveFlags & 1) && IsPedInVehicle(pPed))
    {
        CVehicle* pPedVeh = GetPedVehicle(pPed);
        if (pPedVeh != m_pVehicle)
        {
            CleanUpRef(reinterpret_cast<void**>(&m_pVehicle));
            RegisterRef(reinterpret_cast<void**>(&m_pVehicle), pPedVeh);
        }
    }

    if (!m_pVehicle || !(FieldAt<uint8_t>(pPed, 0x26C) & 4))
    {
        FieldAt<uint32_t>(pPed, 0x26C) &= ~4u;
        Core::Hook::CallMethod<void>(0x009B75E0, this, pPed);
        return true;
    }

    Core::Hook::CallMethod<void>(0x009B76D0, this, pPed);

    if (FieldAt<uint8_t>(pPed, 0x219) != 0 &&
        (FieldAt<uint8_t>(m_pVehicle, 0xF6F) & 0x20) != 0)
    {
        void* pModelInfo = GetModelInfoPtr(FieldAt<int16_t>(pPed, 0x2E));
        if (FieldAt<int32_t>(pModelInfo, 0x90) != 2)
        {
            if (!m_timer.m_bActive || Core::Hook::CallMethod<bool>(0x00438930, &m_timer))
            {
                m_timer.m_nStartTime = GameTimeMs();
                m_timer.m_nDuration = 2000;
                m_timer.m_bActive = 1;

                uint8_t alarmEvent[0x14];
                Core::Hook::CallMethod<void>(0x00919620, alarmEvent, pPed, m_pVehicle);
                void* pGlobalEvents = Core::Hook::Call<void*>(0x00AA83F0);
                Core::Hook::CallMethod<void*>(0x00AA80D0, pGlobalEvents, alarmEvent, 0, 1);
                Core::Hook::CallMethod<void>(0x00919670, alarmEvent);
            }
        }
    }
    return false;
}

// ============================================================================
// CTaskComplexCarSetTempAction (ID = 723)
// ============================================================================

CTask* __thiscall CTaskComplexCarSetTempAction::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x009B7FB0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexCarSetTempAction::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexCarSetTempAction>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x009B7F60, pClone, m_pVehicle, m_nTempAction, m_nDurationMs);
}

eTaskType __thiscall CTaskComplexCarSetTempAction::GetTaskType_Impl()
{
    return TASK_COMPLEX_CAR_SET_TEMP_ACTION;
}

CTask* __thiscall CTaskComplexCarSetTempAction::CreateFirstSubTask_Impl(CPed* pPed)
{
    void* pRaw = TaskPoolAllocRaw();
    if (!pRaw)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x009B74F0, pRaw, GetPedVehicle(pPed), 0);
}

CTask* __thiscall CTaskComplexCarSetTempAction::ControlSubTask_Impl(CPed* pPed)
{
    if (Core::Hook::CallMethod<bool>(0x009B7FE0, this, pPed))
    {
        if (AbortTaskWithFlag(SubTask(this), pPed, 1, nullptr))
            return nullptr;
    }
    return SubTask(this);
}

// ============================================================================
// CTaskComplexDriveFireTruck (ID = 107)
// ============================================================================

CTask* __thiscall CTaskComplexDriveFireTruck::ScalarDeletingDtor_Impl(uint8_t flags)
{
    CleanUpRef(reinterpret_cast<void**>(&m_pVehicle));
    CleanUpRef(&m_pPartnerPed);
    Core::Hook::CallMethod<void>(0x00A28B00, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

eTaskType __thiscall CTaskComplexDriveFireTruck::GetTaskType_Impl()
{
    return TASK_COMPLEX_DRIVE_FIRE_TRUCK;
}

CTask* __thiscall CTaskComplexDriveFireTruck::CreateFirstSubTask_Impl(CPed* pPed)
{
    if (!IsPedInVehicle(pPed))
        return nullptr;

    if (m_bUseWaterCannon)
    {
        float* vehPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(m_pVehicle, 0x20)) + 0x30);
        m_pTargetFire = Core::Hook::CallMethod<void*>(0x00A29480, reinterpret_cast<void*>(Core::Rebase(0x0164B030)), vehPos, 1, 1, 0, 0);
        void* pRaw = TaskPoolAllocRaw();
        if (!pRaw)
            return nullptr;
        if (m_pTargetFire)
        {
            CTaskVec4 firePos;
            float* pPos = Core::Hook::CallMethod<float*>(0x00A28E00, m_pTargetFire, &firePos);
            return Core::Hook::CallMethod<CTask*>(
                0x009B7DB0, pRaw, m_pVehicle, pPos, 0x0F, 0, -1,
                Core::StaticRef<float>(0x00E862F0), 2, 0x14, 1);
        }
        return Core::Hook::CallMethod<CTask*>(0x009B7AE0, pRaw, m_pVehicle, 0, 0x0A, 0);
    }

    void* pRaw = TaskPoolAllocRaw();
    if (!pRaw)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x009B74F0, pRaw, m_pVehicle, 0);
}

CTask* __thiscall CTaskComplexDriveFireTruck::ControlSubTask_Impl(CPed* pPed)
{
    CTask* pSub = SubTask(this);
    if (!IsPedInVehicle(pPed))
        return VCallCreateFirstSubTask(this, pPed);

    if (VCallGetTaskType(pSub) == TASK_COMPLEX_DRIVE_TO_POINT)
        return pSub;

    if (VCallGetTaskType(SubTask(this)) == 0x2C7 && m_bUseWaterCannon)
    {
        float* vehPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(m_pVehicle, 0x20)) + 0x30);
        if (Core::Hook::CallMethod<void*>(0x00A29480, reinterpret_cast<void*>(Core::Rebase(0x0164B030)), vehPos, 1, 1, 0, 0))
            return VCallCreateFirstSubTask(this, pPed);
    }
    return pSub;
}

// ============================================================================
// CTaskComplexDrivePointRoute (ID = 721)
// ============================================================================

CTask* __thiscall CTaskComplexDrivePointRoute::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x009BDB90, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexDrivePointRoute::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexDrivePointRoute>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x009BB470, pClone, m_pVehicle, m_pPointRoute,
        static_cast<uint32_t>(m_nCruiseSpeed), m_nDrivingMode, m_nModelIndex,
        m_fTargetRadius, static_cast<int32_t>(m_nDrivingStyle));
}

eTaskType __thiscall CTaskComplexDrivePointRoute::GetTaskType_Impl()
{
    return TASK_COMPLEX_DRIVE_POINT_ROUTE;
}

CTask* __thiscall CTaskComplexDrivePointRoute::CreateNextSubTask_Impl(CPed* pPed)
{
    (void)pPed;
    ++m_nCurrentPointIdx;
    if (m_nCurrentPointIdx == *reinterpret_cast<int32_t*>(m_pPointRoute))
        return nullptr;

    void* pRaw = TaskPoolAllocRaw();
    if (!pRaw)
        return nullptr;

    void* pPoint = AsBytes(m_pPointRoute) + ((m_nCurrentPointIdx + 1) << 4);
    return Core::Hook::CallMethod<CTask*>(
        0x009B7DB0, pRaw, m_pVehicle, pPoint,
        static_cast<uint32_t>(m_nCruiseSpeed), m_nDrivingMode, m_nModelIndex,
        m_fTargetRadius, static_cast<int32_t>(m_nDrivingStyle), 0x14, 1);
}

CTask* __thiscall CTaskComplexDrivePointRoute::CreateFirstSubTask_Impl(CPed* pPed)
{
    (void)pPed;
    void* pRaw = TaskPoolAllocRaw();
    if (!pRaw)
        return nullptr;

    void* pPoint = AsBytes(m_pPointRoute) + ((m_nCurrentPointIdx + 1) << 4);
    return Core::Hook::CallMethod<CTask*>(
        0x009B7DB0, pRaw, m_pVehicle, pPoint,
        static_cast<uint32_t>(m_nCruiseSpeed), m_nDrivingMode, m_nModelIndex,
        m_fTargetRadius, static_cast<int32_t>(m_nDrivingStyle), 0x14, 1);
}

// ============================================================================
// CTaskComplexDriveToPoint (ID = 710)
// ============================================================================

CTask* __thiscall CTaskComplexDriveToPoint::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x009B7E80, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexDriveToPoint::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexDriveToPoint>();
    if (!pClone)
        return nullptr;
    CTaskVec3 targetCopy = m_vecTarget;
    return Core::Hook::CallMethod<CTask*>(
        0x009B7DB0, pClone, m_pVehicle, &targetCopy,
        static_cast<uint32_t>(m_nCruiseSpeed), m_nDrivingMode, m_nCarModelIndex,
        m_fTargetRadius, static_cast<int32_t>(m_nDrivingStyle),
        static_cast<uint32_t>(m_nTargetZHint), 1);
}

eTaskType __thiscall CTaskComplexDriveToPoint::GetTaskType_Impl()
{
    return TASK_COMPLEX_DRIVE_TO_POINT;
}

CTask* __thiscall CTaskComplexDriveToPoint::CreateNextSubTask_Impl(CPed* pPed)
{
    using WalkFn = CTask*(__thiscall*)(CTaskComplexDriveToPoint*, CPed*);
    switch (VCallGetTaskType(SubTask(this)))
    {
    case TASK_COMPLEX_CAR_DRIVE_BASIC:
        return VCallCreateFirstSubTask(this, pPed);

    case 734: // 0x2DE
        if (IsPedInVehicle(pPed))
            return Core::Hook::CallMethod<CTask*>(0x009BB180, this, TASK_COMPLEX_CAR_DRIVE_BASIC, pPed);
        return Core::Hook::CallMethod<CTask*>(0x009BB180, this, 0x516, pPed);

    case 714: // 0x2CA
        if (!m_pVehicle)
        {
            if (m_bCanStealAnyCar)
                return Core::Hook::CallMethod<CTask*>(0x009BB180, this, TASK_COMPLEX_ENTER_ANY_CAR_AS_DRIVER, pPed);
            return Core::Hook::CallMethod<CTask*>(0x009BB180, this, 0x516, pPed);
        }
        return Core::Hook::CallMethod<CTask*>(0x009BB180, this, 0x2DE, pPed);

    case TASK_COMPLEX_ENTER_ANY_CAR_AS_DRIVER:
        if (IsPedInVehicle(pPed))
        {
            CleanUpRef(reinterpret_cast<void**>(&m_pVehicle));
            RegisterRef(reinterpret_cast<void**>(&m_pVehicle), GetPedVehicle(pPed));
            return Core::Hook::CallMethod<CTask*>(0x009BB180, this, TASK_COMPLEX_CAR_DRIVE_BASIC, pPed);
        }
        if (m_nCarModelIndex >= 0)
            return Core::Hook::CallMethod<CTask*>(0x009BB180, this, TASK_SIMPLE_CREATE_CAR_AND_GET_IN, pPed);
        return (*reinterpret_cast<WalkFn**>(this))[22](this, pPed);

    case TASK_SIMPLE_CREATE_CAR_AND_GET_IN:
        if (IsPedInVehicle(pPed))
        {
            RegisterRef(reinterpret_cast<void**>(&m_pVehicle), GetPedVehicle(pPed));
            return Core::Hook::CallMethod<CTask*>(0x009BB180, this, TASK_COMPLEX_CAR_DRIVE_BASIC, pPed);
        }
        return (*reinterpret_cast<WalkFn**>(this))[22](this, pPed);

    case 918: // 0x396
        return Core::Hook::CallMethod<CTask*>(0x009BB180, this, 0x516, pPed);

    default:
        return nullptr;
    }
}

CTask* __thiscall CTaskComplexDriveToPoint::CreateFirstSubTask_Impl(CPed* pPed)
{
    if (!m_pVehicle)
    {
        if (IsPedInVehicle(pPed))
        {
            RegisterRef(reinterpret_cast<void**>(&m_pVehicle), GetPedVehicle(pPed));
            return Core::Hook::CallMethod<CTask*>(0x009BB180, this, TASK_COMPLEX_CAR_DRIVE_BASIC, pPed);
        }
        if (m_bCanStealAnyCar)
            return Core::Hook::CallMethod<CTask*>(0x009BB180, this, TASK_COMPLEX_ENTER_ANY_CAR_AS_DRIVER, pPed);
        return nullptr;
    }

    if (IsPedInVehicle(pPed))
    {
        if (GetPedVehicle(pPed) == m_pVehicle)
            return Core::Hook::CallMethod<CTask*>(0x009BB180, this, TASK_COMPLEX_CAR_DRIVE_BASIC, pPed);
        return Core::Hook::CallMethod<CTask*>(0x009BB180, this, 0x2CA, pPed);
    }

    if (FieldAt<int32_t>(m_pVehicle, 0x1350) != 1)
    {
        uint8_t checkBuf[0x30];
        if (Core::Hook::CallMethod<bool>(0x008036F0, checkBuf, m_pVehicle))
        {
            if (m_bCanStealAnyCar)
                return Core::Hook::CallMethod<CTask*>(0x009BB180, this, TASK_COMPLEX_ENTER_ANY_CAR_AS_DRIVER, pPed);
            return nullptr;
        }
    }
    return Core::Hook::CallMethod<CTask*>(0x009BB180, this, 0x2DE, pPed);
}

CTask* __thiscall CTaskComplexDriveToPoint::ControlSubTask_Impl(CPed* pPed)
{
    CTask* pResult = SubTask(this);
    if (IsPedInVehicle(pPed))
    {
        switch (VCallGetTaskType(pResult))
        {
        case TASK_COMPLEX_CAR_DRIVE_BASIC:
        {
            using CheckFn = CTask*(__thiscall*)(CTaskComplexDriveToPoint*, CPed*);
            pResult = (*reinterpret_cast<CheckFn**>(this))[23](this, pPed);
            break;
        }
        case 0x2DE:
            if (m_pVehicle && FieldAt<uint8_t>(pPed, 0xA70) == 1 &&
                Core::Hook::CallMethod<bool>(0x009C61A0, m_pVehicle))
            {
                if (AbortSubTaskIfActive(SubTask(this), pPed, 1, nullptr))
                    return nullptr;
            }
            break;
        case 0x396:
            if (IsPedInVehicle(pPed))
            {
                RegisterRef(reinterpret_cast<void**>(&m_pVehicle), GetPedVehicle(pPed));
                pResult = Core::Hook::CallMethod<CTask*>(0x009BB180, this, TASK_COMPLEX_CAR_DRIVE_BASIC, pPed);
            }
            break;
        default:
            break;
        }
    }

    if (m_pVehicle && FieldAt<int32_t>(m_pVehicle, 0x1354) == 2)
    {
        CPed* pDriver = FieldAt<CPed*>(m_pVehicle, 0xFA0);
        if (pDriver && FieldAt<uint8_t>(pDriver, 0x219) != 0)
            Core::Hook::Call<void>(0x009B7A30, m_pVehicle, pPed);
    }
    return pResult;
}

void __thiscall CTaskComplexDriveToPoint::SetUpCarMission_Impl()
{
    Core::Hook::CallMethod<void>(0x009B7AD0, this);
    FieldAt<uint32_t>(m_pVehicle, 0xE88) = GameTimeMs();
}

CTask* __thiscall CTaskComplexDriveToPoint::CreateWalkToPointSubTask_Impl(CPed* pPed)
{
    (void)pPed;
    void* pRaw = TaskPoolAllocRaw();
    if (!pRaw)
        return nullptr;
    CTaskVec3 targetCopy = m_vecTarget;
    return Core::Hook::CallMethod<CTask*>(
        0x00A0AEC0, pRaw, 3, &targetCopy, Core::StaticRef<float>(0x00F34D04), m_nCarModelIndex);
}

CTask* __thiscall CTaskComplexDriveToPoint::CheckArrival_Impl(CPed* pPed)
{
    float* vehPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(m_pVehicle, 0x20)) + 0x30);
    float dx = m_vecTarget.x - vehPos[0];
    float dy = m_vecTarget.y - vehPos[1];
    float dz = m_vecTarget.z - vehPos[2];
    float dist = std::sqrt(dx * dx + dy * dy + dz * dz);

    CTask* pSub = SubTask(this);
    if (dist < m_fTargetRadius)
    {
        m_bArrived = 1;
        if (AbortTaskWithFlag(pSub, pPed, 1, nullptr))
            return Core::Hook::CallMethod<CTask*>(0x009BB180, this, 0x516, pPed);
        return pSub;
    }

    if (m_nArrivalFlags & 4)
    {
        CTaskVec4 vel;
        CTaskVec4* pVel = VCallGetMoveSpeed(m_pVehicle, &vel);
        float speed = std::sqrt(pVel->x * pVel->x + pVel->y * pVel->y + pVel->z * pVel->z);
        if (speed < Core::StaticRef<float>(0x00D50398))
        {
            m_bArrived = 1;
            if (AbortSubTaskIfActive(SubTask(this), pPed, 1, nullptr))
                return Core::Hook::CallMethod<CTask*>(0x009BB180, this, 0x516, pPed);
            return pSub;
        }
    }

    if (Core::Hook::CallMethod<bool>(0x009BB3B0, this, pPed))
    {
        m_bArrived = 1;
        return Core::Hook::CallMethod<CTask*>(0x009BB180, this, 0x516, pPed);
    }
    return pSub;
}

// ============================================================================
// CTaskComplexEnterAnyCarAsDriver (ID = 717)
// ============================================================================

CTask* __thiscall CTaskComplexEnterAnyCarAsDriver::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x009B7EE0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexEnterAnyCarAsDriver::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexEnterAnyCarAsDriver>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x009B7EB0, pClone);
}

eTaskType __thiscall CTaskComplexEnterAnyCarAsDriver::GetTaskType_Impl()
{
    return TASK_COMPLEX_ENTER_ANY_CAR_AS_DRIVER;
}

// ============================================================================
// CTaskComplexGangDriveby (ID = 740)
// ============================================================================

CTask* __thiscall CTaskComplexGangDriveby::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A96ED0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexGangDriveby::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexGangDriveby>();
    if (!pClone)
        return nullptr;
    CTaskVec3* pPos = m_bHasTargetPos ? &m_vecTargetPos : nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00A98020, pClone, m_pTargetEntity, pPos, m_fAbortRange,
        m_nFrequency, m_nDrivebyStyle, static_cast<uint32_t>(m_bFlag40));
}

eTaskType __thiscall CTaskComplexGangDriveby::GetTaskType_Impl()
{
    return TASK_COMPLEX_GANG_DRIVEBY;
}

CTask* __thiscall CTaskComplexGangDriveby::CreateNextSubTask_Impl(CPed* pPed)
{
    if (!IsPedInVehicle(pPed))
        return nullptr;

    uint32_t drivebyInfo[9] = {};
    bool bValidWeapon = Core::Hook::Call<bool>(0x00A982E0, pPed, drivebyInfo, FieldAt<int32_t>(pPed, 0x2C8));

    if (FieldAt<uint8_t>(pPed, 0x218) == 0 && FieldAt<uint8_t>(pPed, 0x219) != 0)
    {
        if (!Core::Hook::Call<bool>(0x00A96FD0, pPed))
            return nullptr;
    }

    if (!bValidWeapon || VCallGetTaskType(SubTask(this)) != TASK_SIMPLE_SMASH_CAR_WINDOW)
        return nullptr;

    void* pRaw = TaskPoolAllocRaw();
    if (!pRaw)
        return nullptr;

    if (FieldAt<int32_t>(pPed, 0x2C8) == 8)
        return Core::Hook::CallMethod<CTask*>(0x00A97930, pRaw, drivebyInfo[0], drivebyInfo[2]);

    CTaskVec3* pPos = m_bHasTargetPos ? &m_vecTargetPos : nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A98240, pRaw, m_pTargetEntity, pPos, m_fAbortRange, m_nFrequency);
}

CTask* __thiscall CTaskComplexGangDriveby::CreateFirstSubTask_Impl(CPed* pPed)
{
    if (!IsPedInVehicle(pPed))
        return nullptr;

    int32_t windowAnim = -1;
    int32_t windowSlot = -1;
    bool bPlayerAllowed = true;

    if (FieldAt<uint8_t>(pPed, 0x218) == 0 && FieldAt<uint8_t>(pPed, 0x219) != 0)
    {
        if (!Core::Hook::Call<bool>(0x00A96FD0, pPed))
            bPlayerAllowed = false;
    }

    uint32_t drivebyInfo[9] = {};
    bool bHasInfo = Core::Hook::Call<bool>(0x00A982E0, pPed, drivebyInfo, FieldAt<int32_t>(pPed, 0x2C8));
    bool bCanDoDriveby = bPlayerAllowed && bHasInfo;

    bool bNeedWindowSmash = true;
    CVehicle* pVeh = GetPedVehicle(pPed);
    if (pVeh && Core::Hook::CallMethod<bool>(0x009C5D60, pVeh, pPed) &&
        FieldAt<int32_t>(pPed, 0x2C8) != 8)
    {
        CTaskVec4 aimPos;
        CTaskVec4 targetCopy = { m_vecTargetPos.x, m_vecTargetPos.y, m_vecTargetPos.z, 0.0f };
        Core::Hook::Call<void>(0x00A98720, &aimPos, pPed, m_pTargetEntity, &targetCopy);

        float yaw = 0.0f;
        float pitch = 0.0f;
        Core::Hook::Call<void>(0x00A97340, pPed, &aimPos, &yaw, &pitch);

        float clampedYaw = 0.0f;
        float minAngle = *reinterpret_cast<float*>(&drivebyInfo[5]);
        float maxAngle = *reinterpret_cast<float*>(&drivebyInfo[6]);
        Core::Hook::Call<void>(
            0x00A97460, pPed, yaw, drivebyInfo[0], drivebyInfo[2], &clampedYaw, minAngle, maxAngle);

        if (drivebyInfo[4] & 0x80000)
        {
            float lo = *reinterpret_cast<float*>(&drivebyInfo[7]);
            float hi = *reinterpret_cast<float*>(&drivebyInfo[8]);
            if (clampedYaw >= lo && clampedYaw <= hi)
                bNeedWindowSmash = false;
        }
    }

    if (!bCanDoDriveby)
    {
        void* pRaw = TaskPoolAllocRaw();
        if (!pRaw)
            return nullptr;
        return Core::Hook::CallMethod<CTask*>(0x009B74F0, pRaw, GetPedVehicle(pPed), 0);
    }

    if (bNeedWindowSmash && Core::Hook::Call<bool>(0x00A9F5E0, pPed, 0, &windowAnim, &windowSlot))
    {
        void* pRaw = TaskPoolAllocRaw();
        if (!pRaw)
            return nullptr;
        return Core::Hook::CallMethod<CTask*>(0x00A9DCB0, pRaw, 0);
    }

    void* pRaw = TaskPoolAllocRaw();
    if (!pRaw)
        return nullptr;

    if (FieldAt<int32_t>(pPed, 0x2C8) == 8)
        return Core::Hook::CallMethod<CTask*>(0x00A97930, pRaw, drivebyInfo[0], drivebyInfo[2]);

    CTaskVec3* pPos = m_bHasTargetPos ? &m_vecTargetPos : nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A98240, pRaw, m_pTargetEntity, pPos, m_fAbortRange, m_nFrequency);
}

CTask* __thiscall CTaskComplexGangDriveby::ControlSubTask_Impl(CPed* pPed)
{
    if (!IsPedInVehicle(pPed))
    {
        if (AbortTaskWithFlag(SubTask(this), pPed, 1, nullptr))
            return nullptr;
        if (AbortTaskWithFlag(SubTask(this), pPed, 2, nullptr))
            return nullptr;
    }

    if (VCallGetTaskType(SubTask(this)) == TASK_COMPLEX_CAR_DRIVE_BASIC &&
        FieldAt<uint8_t>(pPed, 0x218) == 0 &&
        FieldAt<uint8_t>(pPed, 0x219) != 0 &&
        Core::Hook::Call<bool>(0x00A96FD0, pPed))
    {
        if (AbortSubTaskIfActive(SubTask(this), pPed, 1, nullptr))
            return VCallCreateFirstSubTask(this, pPed);
    }
    return SubTask(this);
}

// ============================================================================
// CTaskComplexGetInCarScenario (ID = 361)
// ============================================================================

CTask* __thiscall CTaskComplexGetInCarScenario::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x008F7010, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexGetInCarScenario::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexGetInCarScenario>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x008FA0D0, pClone, m_nScenarioType, m_pVehicle);
}

eTaskType __thiscall CTaskComplexGetInCarScenario::GetTaskType_Impl()
{
    return TASK_COMPLEX_GET_IN_CAR_SCENARIO;
}

bool __thiscall CTaskComplexGetInCarScenario::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    if (priority != 2 && pEvent && VCallGetEventType(pEvent) == 0x83)
        return false;
    return AbortTaskWithFlag(SubTask(this), pPed, priority, pEvent);
}

CTask* __thiscall CTaskComplexGetInCarScenario::CreateFirstSubTask_Impl(CPed* pPed)
{
    FieldAt<uint32_t>(pPed, 0x29C) |= 0x40000000u;
    if (!m_pVehicle || m_nScenarioType != 0x59)
        return nullptr;

    void* pRaw = TaskPoolAllocRaw();
    if (!pRaw)
        return nullptr;
    CTask* pTask = Core::Hook::CallMethod<CTask*>(0x00A2BCF0, pRaw, m_pVehicle, -7, 0x1B, 0, 0.0f);
    FieldAt<int32_t>(pTask, 0x2C) = 3;
    return pTask;
}

CTask* __thiscall CTaskComplexGetInCarScenario::ControlSubTask_Impl(CPed* pPed)
{
    FieldAt<uint8_t>(FieldAt<void*>(pPed, 0x224), 0x2DC) = 1;
    FieldAt<uint32_t>(pPed, 0x29C) |= 0x40000000u;

    if (!m_pVehicle)
    {
        if (AbortTaskWithFlag(SubTask(this), pPed, 1, nullptr))
            return nullptr;
        return SubTask(this);
    }

    if (m_nScenarioType == 0x59 &&
        !Core::Hook::CallMethod<bool>(0x009C60C0, m_pVehicle) &&
        FieldAt<CPed*>(m_pVehicle, 0xFA0) != pPed)
    {
        if (AbortSubTaskIfActive(SubTask(this), pPed, 1, nullptr))
            return nullptr;
    }
    return SubTask(this);
}

// ============================================================================
// CTaskComplexGetOffBoat (ID = 716)
// ============================================================================

CTask* __thiscall CTaskComplexGetOffBoat::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x009B8700, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexGetOffBoat::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexGetOffBoat>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x009B86A0, pClone, -1);
}

eTaskType __thiscall CTaskComplexGetOffBoat::GetTaskType_Impl()
{
    return TASK_COMPLEX_GET_OFF_BOAT;
}

CTask* __thiscall CTaskComplexGetOffBoat::CreateNextSubTask_Impl(CPed* pPed)
{
    int32_t subType = VCallGetTaskType(SubTask(this));
    if (subType == 0xD3)
    {
        if (!Core::Hook::CallMethod<void*>(0x009BA470, this, pPed))
            return Core::Hook::CallMethod<CTask*>(0x009BC3D0, this, 0x516, pPed);

        --m_nRetriesLeft;
        int32_t nextType = (m_nRetriesLeft > 0) ? 0xD3 : 0x384;
        return Core::Hook::CallMethod<CTask*>(0x009BC3D0, this, nextType, pPed);
    }

    if (subType == 0x11D)
    {
        CTask* pInner = FieldAt<CTask*>(SubTask(this), 0x14);
        int32_t innerType = pInner ? VCallGetTaskType(pInner) : 0xC8;
        if (innerType == 0x384)
            return Core::Hook::CallMethod<CTask*>(0x009BC3D0, this, 0x516, pPed);
        if (innerType == 0x386)
        {
            int32_t nextType = Core::Hook::CallMethod<void*>(0x009BA470, this, pPed) ? 0xD3 : 0x516;
            return Core::Hook::CallMethod<CTask*>(0x009BC3D0, this, nextType, pPed);
        }
        if (innerType == 0x3AE)
        {
            int32_t nextType = Core::Hook::CallMethod<void*>(0x009BA470, this, pPed) ? 0x386 : 0x516;
            return Core::Hook::CallMethod<CTask*>(0x009BC3D0, this, nextType, pPed);
        }
    }
    return nullptr;
}

CTask* __thiscall CTaskComplexGetOffBoat::CreateFirstSubTask_Impl(CPed* pPed)
{
    CVehicle* pBoat = Core::Hook::CallMethod<CVehicle*>(0x009BA470, this, pPed);
    m_pBoat = pBoat;
    if (!pBoat)
        return nullptr;

    RegisterRef(reinterpret_cast<void**>(&m_pBoat), pBoat);

    CTaskVec4 localExit;
    float* pedPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pPed, 0x20)) + 0x30);
    if (!Core::Hook::CallMethod<bool>(0x00CA9CB0, m_pBoat, pedPos, &localExit))
        return nullptr;

    m_vecExitLocal = localExit;
    m_fExitHeading = Core::Hook::Call<float>(0x00A4E400, localExit.w);
    return Core::Hook::CallMethod<CTask*>(0x009BC3D0, this, 0x3AE, pPed);
}

CTask* __thiscall CTaskComplexGetOffBoat::ControlSubTask_Impl(CPed* pPed)
{
    if (!m_pBoat)
        return Core::Hook::CallMethod<CTask*>(0x009BC3D0, this, 0x516, pPed);

    if (IsTimerExpiredInline(m_timer))
    {
        Core::Hook::CallMethod<void>(0x009BA5C0, this, pPed);
        return Core::Hook::CallMethod<CTask*>(0x009BC3D0, this, 0x516, pPed);
    }

    if (VCallGetTaskType(SubTask(this)) == 0x11D)
    {
        CTask* pInner = Core::Hook::CallMethod<CTask*>(0x00A1D940, SubTask(this), pPed);
        if (pInner)
        {
            int32_t innerType = VCallGetTaskType(pInner);
            if (innerType == 0x3AE)
            {
                if (Core::Hook::CallMethod<int32_t>(0x009F0FD0, pInner) == 2 &&
                    AbortSubTaskIfActive(pInner, pPed, 2, nullptr))
                {
                    return VCallCreateNextSubTask(this, pPed);
                }
            }
            else if (innerType == 0x386)
            {
                float heading = Core::Hook::CallMethod<float>(0x00441F30, m_pBoat) + m_fExitHeading;
                float normHeading = Core::Hook::Call<float>(0x00A4E400, heading);
                float f1 = Core::StaticRef<float>(0x00D84E40);
                float f2 = Core::StaticRef<float>(0x00D84E44);
                if (FieldAt<float>(pInner, 0x20) != normHeading ||
                    FieldAt<float>(pInner, 0x24) != f1 ||
                    FieldAt<float>(pInner, 0x28) != f2)
                {
                    FieldAt<float>(pInner, 0x20) = normHeading;
                    FieldAt<float>(pInner, 0x24) = f1;
                    FieldAt<float>(pInner, 0x28) = f2;
                }
            }
            else if (innerType == 0x384)
            {
                CTaskVec4 worldPos;
                void* pBoatMat = FieldAt<void*>(m_pBoat, 0x20);
                Core::Hook::Call<void>(0x00C2FCC0, &worldPos, pBoatMat, &m_vecExitLocal);

                float heading = Core::Hook::CallMethod<float>(0x00441F30, m_pBoat) + m_fExitHeading;
                float normHeading = Core::Hook::Call<float>(0x00A4E400, heading);
                float dist = Core::StaticRef<float>(0x00D80EC0);
                worldPos.x -= std::sin(normHeading) * dist;
                worldPos.y += std::cos(normHeading) * dist;

                void* pMoveTarget = AsBytes(pInner) + 0x14;
                using SetTargetFn = void(__thiscall*)(void*, CPed*, CTaskVec4*, int);
                (*reinterpret_cast<SetTargetFn**>(pMoveTarget))[9](pMoveTarget, pPed, &worldPos, 1); // 0x24 / 4
            }
        }
    }
    return SubTask(this);
}

// ============================================================================
// CTaskComplexGoToCarDoorAndStandStill (ID = 800)
// ============================================================================

CTask* __thiscall CTaskComplexGoToCarDoorAndStandStill::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00AA18B0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexGoToCarDoorAndStandStill::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexGoToCarDoorAndStandStill>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00A9BAE0, pClone, m_pVehicle, m_nMoveBlendRatio,
        static_cast<uint32_t>(m_bFlag1C), m_nSeatEntryIndex,
        m_fTargetRadius, m_fSlowDownDistance, m_fMaxSeekTime,
        m_nMaxTimeMs, static_cast<uint32_t>(m_bAllowFallbackRoute));
}

eTaskType __thiscall CTaskComplexGoToCarDoorAndStandStill::GetTaskType_Impl()
{
    return TASK_COMPLEX_GO_TO_CAR_DOOR_AND_STAND_STILL;
}

bool __thiscall CTaskComplexGoToCarDoorAndStandStill::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    if (m_bStandStillOnly && SubTask(this) && VCallGetTaskType(SubTask(this)) == 0xCA && pEvent)
    {
        int32_t evtType = VCallGetEventType(pEvent);
        if (evtType == 0x42 || evtType == 0x21)
            return false;
    }

    if (!AbortTaskWithFlag(SubTask(this), pPed, priority, pEvent))
        return false;

    Core::Hook::CallMethod<void>(0x0089D8D0, pPed);
    return true;
}

CTask* __thiscall CTaskComplexGoToCarDoorAndStandStill::CreateNextSubTask_Impl(CPed* pPed)
{
    if (!m_pVehicle)
        return nullptr;

    float radius = m_fTargetRadius;
    int32_t vehType = FieldAt<int32_t>(m_pVehicle, 0x1354);
    if (vehType == 5 || vehType == 4)
        radius *= Core::StaticRef<float>(0x00DCB2A4);

    void* pSeatEntry = Core::Hook::CallMethod<void*>(0x009C6AF0, m_pVehicle, m_nSeatEntryIndex);
    m_nDoorEntrySide = Core::Hook::CallMethod<int32_t>(0x00BE6220, pSeatEntry, m_pVehicle);

    int32_t subType = VCallGetTaskType(SubTask(this));
    if (subType == 0xCA)
    {
        if (m_bStandStillOnly)
        {
            float* pedPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pPed, 0x20)) + 0x30);
            float dx = m_vecDoorTarget.x - pedPos[0];
            float dy = m_vecDoorTarget.y - pedPos[1];
            if (std::sqrt(dx * dx + dy * dy) < Core::StaticRef<float>(0x00DCE03C))
                m_bReachedDoor = 1;
        }
        return Core::Hook::CallMethod<CTask*>(0x00A9FCE0, this, 0x516, pPed);
    }
    if (subType == 0xCB)
        return Core::Hook::CallMethod<CTask*>(0x00A9FCE0, this, 0x516, pPed);

    if (subType != 0x11D)
        return nullptr;

    CTask* pInner = FieldAt<CTask*>(SubTask(this), 0x14);
    int32_t innerType = pInner ? VCallGetTaskType(pInner) : 0xC8;

    auto isNearDoor = [&](float maxDist2D) -> bool {
        Core::Hook::CallMethod<void>(0x00BE6F20, pSeatEntry, m_pVehicle, &m_vecDoorTarget);
        float* pedPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pPed, 0x20)) + 0x30);
        float dx = m_vecDoorTarget.x - pedPos[0];
        float dy = m_vecDoorTarget.y - pedPos[1];
        float dz = m_vecDoorTarget.z - pedPos[2];
        float zFlag = (dz < Core::StaticRef<float>(0x00DCD0EC)) ? 1.0f : 0.0f;
        if (Core::Hook::Call<float>(0x00424C00, zFlag) == 0.0f)
            return false;
        return std::sqrt(dx * dx + dy * dy) <= maxDist2D;
    };

    switch (innerType)
    {
    case 903: // 0x387
        return VCallCreateFirstSubTask(this, pPed);
    case 900: // 0x384
        if (isNearDoor(radius))
            m_bReachedDoor = 1;
        return Core::Hook::CallMethod<CTask*>(0x00A9FCE0, this, 0x516, pPed);
    case 942: // 0x3AE
    {
        if (m_bFallbackTried && m_bAllowFallbackRoute)
        {
            m_bReachedDoor = 0;
            return Core::Hook::CallMethod<CTask*>(0x00A9FCE0, this, 0x516, pPed);
        }
        float thresh = Core::StaticRef<float>(0x00DCE03C);
        float maxD = (radius > thresh ? radius : thresh) + thresh;
        if (isNearDoor(maxD))
        {
            m_bReachedDoor = 1;
            return Core::Hook::CallMethod<CTask*>(0x00A9FCE0, this, 0x516, pPed);
        }
        return VCallCreateFirstSubTask(this, pPed);
    }
    case 905: // 0x389
        if (isNearDoor(radius))
        {
            m_bReachedDoor = 1;
            return Core::Hook::CallMethod<CTask*>(0x00A9FCE0, this, 0x516, pPed);
        }
        return VCallCreateFirstSubTask(this, pPed);
    default:
        return nullptr;
    }
}

CTask* __thiscall CTaskComplexGoToCarDoorAndStandStill::CreateFirstSubTask_Impl(CPed* pPed)
{
    if (!Core::Hook::CallMethod<bool>(0x00A9DD90, this, pPed))
        return Core::Hook::CallMethod<CTask*>(0x00A9FCE0, this, 0xCB, pPed);

    if (m_bStandStillOnly)
        return Core::Hook::CallMethod<CTask*>(0x00A9FCE0, this, 0xCA, pPed);

    m_fVehicleHeading = ComputeEntityHeading(m_pVehicle);
    if (!m_pVehicle)
        return nullptr;

    void* pSeatEntry = Core::Hook::CallMethod<void*>(0x009C6AF0, m_pVehicle, m_nSeatEntryIndex);
    Core::Hook::CallMethod<void>(0x00BE6F20, pSeatEntry, m_pVehicle, &m_vecDoorTarget);
    m_nDoorEntrySide = Core::Hook::CallMethod<int32_t>(0x00BE6220, pSeatEntry, m_pVehicle);

    Core::Hook::CallMethod<void>(0x00A9BD40, this, &m_vecDoorTarget);
    Core::Hook::CallMethod<void>(0x00A9BBB0, this, pPed, &m_vecDoorTarget);
    int32_t nextType = Core::Hook::CallMethod<int32_t>(0x00AA1CC0, this, m_pVehicle, pPed, &m_vecDoorTarget);
    return Core::Hook::CallMethod<CTask*>(0x00A9FCE0, this, nextType, pPed);
}

CTask* __thiscall CTaskComplexGoToCarDoorAndStandStill::ControlSubTask_Impl(CPed* pPed)
{
    CTask* pResult = nullptr;
    if (!m_pVehicle)
        return nullptr;

    if (m_bImmediateSuccess)
    {
        m_bReachedDoor = 1;
        return Core::Hook::CallMethod<CTask*>(0x00A9FCE0, this, 0x516, pPed);
    }

    if (FieldAt<int32_t>(FieldAt<void*>(pPed, 0x21C), 0x12C) != 2)
    {
        CPed* pDriver = FieldAt<CPed*>(m_pVehicle, 0xFA0);
        if (pDriver && FieldAt<uint8_t>(pDriver, 0x219) != 0 && FieldAt<int32_t>(pDriver, 0xA80) == 1)
        {
            if (AbortSubTaskIfActive(SubTask(this), pPed, 1, nullptr))
                return Core::Hook::CallMethod<CTask*>(0x00A9FCE0, this, 0xCB, pPed);
            return SubTask(this);
        }
    }

    void* pIntel = FieldAt<void*>(pPed, 0x224);
    if (FieldAt<int32_t>(pIntel, 0x264) >= Core::StaticRef<int32_t>(0x00D81C68))
    {
        uint8_t evtBuf[0x20];
        Core::Hook::CallMethod<void>(0x0091A1A0, evtBuf, VCallGetTaskType(this));
        Core::Hook::CallMethod<void*>(0x00AA80D0, AsBytes(pIntel) + 0x84, evtBuf, 0, 1);
        CTask* pCur = SubTask(this);
        Core::Hook::CallMethod<void>(0x0091A1E0, evtBuf);
        return pCur;
    }

    if (VCallGetTaskType(SubTask(this)) == 0x11D)
    {
        CTask* pInnerTask = FieldAt<CTask*>(SubTask(this), 0x14);
        if (pInnerTask && VCallGetTaskType(pInnerTask) == 0x3AE &&
            Core::Hook::CallMethod<int32_t>(0x009C5300, m_pVehicle) != 4)
        {
            CTask* pNav = Core::Hook::CallMethod<CTask*>(0x00A1D940, SubTask(this), pPed);
            if (pNav)
            {
                float* pedPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pPed, 0x20)) + 0x30);
                float dx = m_vecDoorTarget.x - pedPos[0];
                float dy = m_vecDoorTarget.y - pedPos[1];
                float limit = Core::StaticRef<float>(0x00D7817C);
                if (FieldAt<float>(pNav, 0x5C) == limit && (dx * dx + dy * dy) <= limit)
                {
                    if (AbortSubTaskIfActive(SubTask(this), pPed, 1, nullptr))
                        return Core::Hook::CallMethod<CTask*>(0x00A9FCE0, this, 0x516, pPed);
                }
                else if (Core::Hook::CallMethod<bool>(0x009F1580, pNav))
                {
                    if (AbortSubTaskIfActive(SubTask(this), pPed, 1, nullptr))
                    {
                        if (m_bAllowFallbackRoute)
                        {
                            m_bFallbackTried = 1;
                            return Core::Hook::CallMethod<CTask*>(0x00A9FCE0, this, 0x3AE, pPed);
                        }
                        return Core::Hook::CallMethod<CTask*>(0x00A9FCE0, this, 0x387, pPed);
                    }
                }
            }
        }
    }

    if (FieldAt<uint8_t>(pPed, 0x219) != 0 &&
        VCallGetTaskType(SubTask(this)) == 0x11D &&
        Core::Hook::CallMethod<int32_t>(0x009C5300, m_pVehicle) != 4)
    {
        void* pPad = Core::Hook::CallMethod<void*>(0x009BE5D0, pPed);
        CTask* pNav = Core::Hook::CallMethod<CTask*>(0x00A1D940, SubTask(this), pPed);
        void* pWeapon = Core::Hook::CallMethod<void*>(0x009A9CF0, AsBytes(pPed) + 0x2B0);
        if (pNav)
        {
            bool bHeavyWeapon = false;
            if (pWeapon)
            {
                void* pWepInfo = Core::Hook::Call<void*>(0x00924E80, FieldAt<int32_t>(pWeapon, 0x18));
                bHeavyWeapon = ((FieldAt<uint32_t>(pWepInfo, 0x20) >> 7) & 1) != 0;
            }
            if (!bHeavyWeapon)
            {
                void* pPlayerInfo = Core::Hook::CallMethod<void*>(0x004389D0, pPed);
                bool bDoSprintCheck = false;
                if (FieldAt<uint8_t>(pPlayerInfo, 0x414) == 0)
                {
                    int32_t animGrp = FieldAt<int32_t>(pPed, 0xBA4);
                    void* a1 = Core::Hook::Call<void*>(0x00909120, animGrp, 0x28);
                    void* a2 = Core::Hook::Call<void*>(0x00909120, animGrp, 0x32);
                    if (a1 != a2)
                    {
                        float sprintVal = Core::Hook::CallMethod<float>(0x009BFED0, pPed, 0, 1);
                        if (sprintVal >= 1.0f)
                        {
                            m_nMoveBlendRatio = 4;
                            using GetMoveFn = void*(__thiscall*)(CTask*);
                            void* pMove = (*reinterpret_cast<GetMoveFn**>(pNav))[12](pNav); // 0x30 / 4
                            using SetMBRFn = void(__thiscall*)(void*, int32_t);
                            (*reinterpret_cast<SetMBRFn**>(pMove))[3](pMove, m_nMoveBlendRatio); // 0x0C / 4
                        }
                    }
                    else
                    {
                        bDoSprintCheck = true;
                    }
                }
                else
                {
                    bDoSprintCheck = true;
                }

                if (bDoSprintCheck)
                {
                    uint8_t* pBtn = Core::Hook::CallMethod<uint8_t*>(0x008393E0, pPad);
                    if (static_cast<uint8_t>(pBtn[6] ^ pBtn[4]) > 0x7F)
                    {
                        m_nMoveBlendRatio = 3;
                        using GetMoveFn = void*(__thiscall*)(CTask*);
                        void* pMove = (*reinterpret_cast<GetMoveFn**>(pNav))[12](pNav);
                        using SetMBRFn = void(__thiscall*)(void*, int32_t);
                        (*reinterpret_cast<SetMBRFn**>(pMove))[3](pMove, m_nMoveBlendRatio);
                    }
                }
            }
        }
    }

    void* pSeatEntry = Core::Hook::CallMethod<void*>(0x009C6AF0, m_pVehicle, m_nSeatEntryIndex);
    int32_t activeType = VCallGetTaskType(SubTask(this));
    if (activeType == 0x11D)
    {
        CTask* pInner = FieldAt<CTask*>(SubTask(this), 0x14);
        activeType = pInner ? VCallGetTaskType(pInner) : 0xC8;
    }

    bool bIsMovingToDoor = false;
    if (activeType == 0xCA || activeType == 0xCB)
    {
        Core::Hook::CallMethod<void>(0x00BE6F20, pSeatEntry, m_pVehicle, &m_vecDoorTarget);
        pResult = SubTask(this);
    }
    else if (activeType == 0x387)
    {
        bIsMovingToDoor = true;
        pResult = SubTask(this);
    }
    else if (activeType == 0x384 || activeType == 0x389 || activeType == 0x3AE)
    {
        FieldAt<float>(pPed, 0xAB8) = Core::StaticRef<float>(0x00DB0870) * Core::StaticRef<float>(0x00DCD0EC);
        bIsMovingToDoor = true;

        CTaskVec4 newTarget;
        Core::Hook::CallMethod<void>(0x00BE6F20, pSeatEntry, m_pVehicle, &newTarget);
        m_vecDoorTarget = newTarget;

        float* pedPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pPed, 0x20)) + 0x30);
        float dx = m_vecDoorTarget.x - pedPos[0];
        float dy = m_vecDoorTarget.y - pedPos[1];
        float dz = m_vecDoorTarget.z - pedPos[2];
        float zFlag = (dz < Core::StaticRef<float>(0x00DCD0EC)) ? 1.0f : 0.0f;

        if (Core::Hook::Call<float>(0x00424C00, zFlag) != 0.0f &&
            std::sqrt(dx * dx + dy * dy) <= m_fTargetRadius)
        {
            pResult = VCallCreateNextSubTask(this, pPed);
        }
        else if (!Core::Hook::CallMethod<bool>(0x00A9DD90, this, pPed))
        {
            m_vecDoorTarget = newTarget;
            pResult = Core::Hook::CallMethod<CTask*>(0x00A9FCE0, this, 0xCB, pPed);
        }
        else if (Core::Hook::CallMethod<bool>(0x00438930, &m_overallTimer))
        {
            pResult = Core::Hook::CallMethod<CTask*>(0x00A9FCE0, this, 0xCB, pPed);
        }
        else if (m_recalcTimer.m_bActive && !Core::Hook::CallMethod<bool>(0x00438930, &m_recalcTimer))
        {
            CTask* pMoveTask = Core::Hook::CallMethod<CTask*>(0x0088F6C0, pIntel);
            Core::Hook::CallMethod<void>(0x00A9BBB0, this, pPed, &m_vecDoorTarget);
            if (pMoveTask && VCallGetTaskType(pMoveTask) == 0x384)
            {
                void* pTargetIfc = AsBytes(pMoveTask) + 0x14;
                using UpdateFn = void(__thiscall*)(void*, CPed*, CTaskVec4*, int);
                (*reinterpret_cast<UpdateFn**>(pTargetIfc))[9](pTargetIfc, pPed, &m_vecDoorTarget, 0);
            }
            pResult = SubTask(this);
        }
        else
        {
            int32_t recalcInterval = Core::Hook::CallMethod<int32_t>(0x00A9BE70, this, pPed);
            if (Core::Hook::CallMethod<int32_t>(0x009C5300, m_pVehicle) != 4)
            {
                m_recalcTimer.m_nStartTime = GameTimeMs();
                m_recalcTimer.m_nDuration = recalcInterval;
                m_recalcTimer.m_bActive = 1;
            }
            m_fVehicleHeading = Core::Hook::CallMethod<float>(0x00441F30, m_pVehicle);
            int32_t desiredType = Core::Hook::CallMethod<int32_t>(0x00AA1CC0, this, m_pVehicle, pPed, &m_vecDoorTarget);
            CTask* pMoveTask = Core::Hook::CallMethod<CTask*>(0x0088F6C0, pIntel);
            int32_t curMoveType = pMoveTask ? VCallGetTaskType(pMoveTask) : 0xC8;

            float dtx = m_vecDoorTarget.x - newTarget.x;
            float dty = m_vecDoorTarget.y - newTarget.y;
            float dtz = m_vecDoorTarget.z - newTarget.z;
            float distSq = dtx * dtx + dty * dty + dtz * dtz;

            bool bShouldSwitch = false;
            if (desiredType != -1 && (distSq >= Core::StaticRef<float>(0x00D50398) || desiredType != curMoveType))
                bShouldSwitch = true;
            else if (curMoveType == 0x11B || curMoveType == 0x384)
                bShouldSwitch = true;

            pResult = SubTask(this);
            if (bShouldSwitch && Core::Hook::CallMethod<int32_t>(0x009C5300, m_pVehicle) != 4)
            {
                m_vecDoorTarget = newTarget;
                Core::Hook::CallMethod<void>(0x00A9BBB0, this, pPed, &m_vecDoorTarget);
                if (!Core::Hook::CallMethod<bool>(0x00A9BDB0, this, desiredType, pPed))
                {
                    CTask* pCreated = Core::Hook::CallMethod<CTask*>(0x00A9FCE0, this, desiredType, pPed);
                    if (pCreated)
                        pResult = pCreated;
                }
            }
            FieldAt<uint32_t>(pPed, 0x29C) |= 0x10u;
        }
    }

    if (pResult != SubTask(this))
    {
        if (AbortSubTaskIfActive(SubTask(this), pPed, 1, nullptr))
            return pResult;
        if (pResult)
            VCallDeleteTask(pResult, 1);
        return SubTask(this);
    }

    if (!(Core::StaticRef<uint32_t>(0x01666980) & 1))
    {
        Core::StaticRef<uint32_t>(0x01666980) |= 1;
        Core::StaticRef<float>(0x0166697C) = static_cast<float>(std::cos(Core::StaticRef<double>(0x00D85CB8)));
    }

    float* pedPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pPed, 0x20)) + 0x30);
    float ddx = m_vecDoorTarget.x - pedPos[0];
    float ddy = m_vecDoorTarget.y - pedPos[1];
    float ddz = m_vecDoorTarget.z - pedPos[2];
    float distSq3D = ddx * ddx + ddy * ddy + ddz * ddz;

    if (Core::Hook::CallMethod<int32_t>(0x009C5300, m_pVehicle) != 4 &&
        bIsMovingToDoor &&
        m_nMoveBlendRatio >= 3 &&
        distSq3D <= Core::StaticRef<float>(0x00D5A154))
    {
        CTask* pPrimaryMove = Core::Hook::CallMethod<CTask*>(0x009E5730, AsBytes(pIntel) + 0x44);
        bool bAllowTurn = true;
        if (pPrimaryMove)
        {
            using BoolFn = bool(__thiscall*)(void*);
            if ((*reinterpret_cast<BoolFn**>(pPrimaryMove))[9](pPrimaryMove)) // 0x24 / 4
            {
                void* pSubIfc = AsBytes(pPrimaryMove) + 0x14;
                if ((*reinterpret_cast<BoolFn**>(pSubIfc))[6](pSubIfc)) // 0x18 / 4
                {
                    using GetRouteFn = void*(__thiscall*)(void*);
                    void* pRoute = (*reinterpret_cast<GetRouteFn**>(pPrimaryMove))[12](pPrimaryMove); // 0x30 / 4
                    if (Core::Hook::CallMethod<int32_t>(0x0045A720, pRoute) > 1)
                    {
                        CTaskVec4 nextPt;
                        using GetPtFn = CTaskVec4*(__thiscall*)(void*, CTaskVec4*);
                        CTaskVec4* pPt = (*reinterpret_cast<GetPtFn**>(pRoute))[7](pRoute, &nextPt); // 0x1C / 4
                        CTaskVec3 dir = { pPt->x - pedPos[0], pPt->y - pedPos[1], 0.0f };
                        Core::Hook::CallMethod<void>(0x0042F5D0, &dir);
                        float* pedFwd = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pPed, 0x20)) + 0x10);
                        float dot = pedFwd[0] * dir.x + pedFwd[1] * dir.y + pedFwd[2] * dir.z;
                        if (dot > Core::StaticRef<float>(0x0166697C))
                            bAllowTurn = false;
                    }
                }
            }
        }

        if (bAllowTurn)
        {
            bool bOppositeSide = false;
            if (VCallGetTaskType(SubTask(this)) == 0x11D &&
                Core::Hook::CallMethod<int32_t>(0x004486A0, SubTask(this)) == 0x389)
            {
                uint8_t boxHelper[0x80];
                Core::Hook::CallMethod<void>(
                    0x008ECD30, boxHelper, m_pVehicle, pedPos[2],
                    Core::StaticRef<float>(0x00D6D870), 0, 0, 0, 0, 0, 0);
                int32_t doorSide = Core::Hook::CallMethod<int32_t>(0x008E7B20, boxHelper, &m_vecDoorTarget);
                int32_t pedSide = Core::Hook::CallMethod<int32_t>(0x008E7B20, boxHelper, pedPos);
                if (pedSide == ((doorSide + 2) % 4))
                    bOppositeSide = true;
            }

            if (!bOppositeSide)
            {
                Core::Hook::CallMethod<void>(0x0089D030, pPed, 1);
                float* curPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pPed, 0x20)) + 0x30);
                float tx = m_vecDoorTarget.x - curPos[0];
                float ty = m_vecDoorTarget.y - curPos[1];
                if (tx * tx + ty * ty > Core::StaticRef<float>(0x00DC9290))
                    Core::Hook::CallMethod<void>(0x0089D130, pPed, &m_vecDoorTarget);
            }
        }
    }

    return pResult;
}

// ============================================================================
// CTaskComplexHelicopterStrafe (ID = 964)
// ============================================================================

CTask* __thiscall CTaskComplexHelicopterStrafe::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A78360, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexHelicopterStrafe::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexHelicopterStrafe>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A7EC10, pClone, m_pTargetEntity);
}

eTaskType __thiscall CTaskComplexHelicopterStrafe::GetTaskType_Impl()
{
    return TASK_COMPLEX_HELICOPTER_STRAFE;
}

CTask* __thiscall CTaskComplexHelicopterStrafe::CreateNextSubTask_Impl(CPed* pPed)
{
    if (!m_pTargetEntity || !IsPedInVehicle(pPed))
        return nullptr;

    CVehicle* pHeli = GetPedVehicle(pPed);
    if (FieldAt<int32_t>(pHeli, 0x1354) != 4)
        return nullptr;

    float* targetPos = GetEntityPosPtr(m_pTargetEntity);
    CTaskVec3 goal = {
        targetPos[0] + m_vecOffset.x,
        targetPos[1] + m_vecOffset.y,
        targetPos[2] + m_vecOffset.z
    };

    float height = Core::Hook::CallMethod<float>(0x008B8E70, pHeli, 0.0f);
    float minAlt = static_cast<float>(FieldAt<int8_t>(pHeli, 0x1F5B)) * Core::StaticRef<float>(0x00D8D860) + targetPos[2];
    if (height <= minAlt)
        height = minAlt;

    CTask* pDriveTask = nullptr;
    void* pRaw = TaskPoolAllocRaw();
    if (pRaw)
    {
        int32_t zInt = static_cast<int32_t>(static_cast<int16_t>(static_cast<int32_t>(height)));
        pDriveTask = Core::Hook::CallMethod<CTask*>(
            0x009B7B80, pRaw, pHeli, 0, 4, 3, 0x23,
            goal.x, goal.y, height, 0, 4, 0x14,
            Core::StaticRef<float>(0x00EBDED4), zInt, 0x28, 1);
    }

    uint32_t bClearLos = 1;
    void* pSub25C = Core::Hook::CallMethod<void*>(0x009C4300, FieldAt<void*>(pPed, 0x224), 1);
    if (pSub25C && Core::Hook::CallMethod<int32_t>(0x00C88930, pSub25C, m_pTargetEntity) == 2)
    {
        if (!(Core::StaticRef<uint32_t>(0x01666938) & 1))
        {
            Core::StaticRef<uint32_t>(0x01666938) |= 1;
            Core::StaticRef<float>(0x01666934) =
                Core::Hook::CallMethod<float>(0x008B8FC0, pHeli) * Core::StaticRef<float>(0x00EBE478);
        }
        float ang = Core::StaticRef<float>(0x01666934);
        float s = static_cast<float>(std::sin(static_cast<double>(ang)));
        float c = static_cast<float>(std::cos(static_cast<double>(ang)));
        float ox = m_vecOffset.x;
        float oy = m_vecOffset.y;
        m_vecOffset.x = ox * c - oy * s;
        m_vecOffset.y = oy * c + ox * s;
        bClearLos = 0;
    }

    Core::Hook::CallMethod<void>(0x00A783A0, this, AsBytes(pDriveTask) + 0x14, &goal, height, pHeli, pPed, bClearLos);
    return pDriveTask;
}

CTask* __thiscall CTaskComplexHelicopterStrafe::CreateFirstSubTask_Impl(CPed* pPed)
{
    if (!m_pTargetEntity || !IsPedInVehicle(pPed))
        return nullptr;

    CVehicle* pHeli = GetPedVehicle(pPed);
    if (FieldAt<int32_t>(pHeli, 0x1354) != 4)
        return nullptr;

    Core::Hook::CallMethod<void>(0x00A7ECB0, this, pPed);

    float* targetPos = GetEntityPosPtr(m_pTargetEntity);
    float goalX = m_vecOffset.x + targetPos[0];
    float goalY = m_vecOffset.y + targetPos[1];

    float height = Core::Hook::CallMethod<float>(0x008B8E70, pHeli, 0.0f);
    float* targetPos2 = GetEntityPosPtr(m_pTargetEntity);
    float minAlt = static_cast<float>(FieldAt<int8_t>(pHeli, 0x1F5B)) * Core::StaticRef<float>(0x00D8D860) + targetPos2[2];
    if (height <= minAlt)
        height = minAlt;

    void* pRaw = TaskPoolAllocRaw();
    if (!pRaw)
        return nullptr;

    int32_t zInt = static_cast<int32_t>(static_cast<int16_t>(static_cast<int32_t>(height)));
    return Core::Hook::CallMethod<CTask*>(
        0x009B7B80, pRaw, pHeli, 0, 4, 3, 0x23,
        goalX, goalY, height, 0, 4, 0x14,
        Core::StaticRef<float>(0x00EBDED4), zInt, 0x28, 1);
}

CTask* __thiscall CTaskComplexHelicopterStrafe::ControlSubTask_Impl(CPed* pPed)
{
    if (!m_pTargetEntity || !IsPedInVehicle(pPed) || FieldAt<int32_t>(GetPedVehicle(pPed), 0x1354) != 4)
    {
        if (AbortTaskWithFlag(SubTask(this), pPed, 2, nullptr))
            return nullptr;
        return SubTask(this);
    }

    if ((FieldAt<uint32_t>(m_pTargetEntity, 0x28) & 0x3C0) == 0xC0 &&
        FieldAt<int32_t>(FieldAt<void*>(pPed, 0x21C), 0x12C) == 2)
    {
        uint32_t voiceHash = Core::Hook::Call<uint32_t>(0x005B1C30, "M_Y_HELI_COP", 0);
        if (Core::Hook::CallMethod<bool>(0x009AB640, AsBytes(m_pTargetEntity) + 0x2B0, 1) &&
            Core::GameCRT::Rand() < 0x3FFF)
        {
            Core::Hook::CallMethod<void>(0x004483E0, pPed, "COP_HELI_MEGAPHONE_WEAPON", voiceHash, 0, 0, -1, 0, 0, 1.0f, 0);
        }
        else
        {
            Core::Hook::CallMethod<void>(0x004483E0, pPed, "COP_HELI_MEGAPHONE", voiceHash, 0, 0, -1, 0, 0, 1.0f, 0);
        }
    }

    float* targetPos = GetEntityPosPtr(m_pTargetEntity);
    float* pedPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pPed, 0x20)) + 0x30);
    float dx = pedPos[0] - targetPos[0];
    float dy = pedPos[1] - targetPos[1];
    float lenSq = dx * dx + dy * dy;
    float invLen = (lenSq != 0.0f) ? (Core::StaticRef<float>(0x00D50398) / std::sqrt(lenSq)) : 0.0f;
    float dirX = dx * invLen;
    float dirY = dy * invLen;

    if (m_fStrafeTimer > 0.0f)
    {
        m_fStrafeTimer -= GameTimeStep();
    }
    else
    {
        m_vecRandomOffset = { 0.0f, 0.0f, 0.0f };
        if (FieldAt<int8_t>(FieldAt<void*>(pPed, 0x224), 0x2C8) > 0x4B)
        {
            float r1 = Core::Hook::Call<float>(
                0x00438960, Core::StaticRef<float>(0x00F37084), Core::StaticRef<float>(0x00F37088));
            m_vecRandomOffset.x = dirX * r1;
            m_vecRandomOffset.y = dirX * r1;
            m_vecRandomOffset.z = Core::Hook::Call<float>(
                0x00438960, Core::StaticRef<float>(0x00F36E9C), Core::StaticRef<float>(0x00F37080));
            m_fStrafeTimer = Core::StaticRef<float>(0x00F3708C);
        }
    }

    Core::Hook::CallMethod<void>(0x00A7ECB0, this, pPed);
    CVehicle* pHeli = (FieldAt<uint8_t>(pPed, 0x26C) & 4) ? GetPedVehicle(pPed) : nullptr;

    uint32_t bClearLos = 1;
    void* pSub25C = Core::Hook::CallMethod<void*>(0x009C4300, FieldAt<void*>(pPed, 0x224), 1);
    if (pSub25C && Core::Hook::CallMethod<int32_t>(0x00C88930, pSub25C, m_pTargetEntity) == 2)
    {
        if (!(Core::StaticRef<uint32_t>(0x01666940) & 1))
        {
            Core::StaticRef<uint32_t>(0x01666940) |= 1;
            Core::StaticRef<float>(0x0166693C) =
                Core::Hook::CallMethod<float>(0x008B8FC0, pHeli) * Core::StaticRef<float>(0x00EBE478);
        }
        float ang = Core::StaticRef<float>(0x0166693C);
        float s = static_cast<float>(std::sin(static_cast<double>(ang)));
        float c = static_cast<float>(std::cos(static_cast<double>(ang)));
        float ox = m_vecOffset.x;
        float oy = m_vecOffset.y;
        m_vecOffset.x = ox * c - oy * s;
        m_vecOffset.y = oy * c + ox * s;
        bClearLos = 0;
    }

    float height = Core::Hook::CallMethod<float>(0x008B8E70, pHeli, 0.0f);
    float* tPos = GetEntityPosPtr(m_pTargetEntity);
    float minAlt = static_cast<float>(FieldAt<int8_t>(pHeli, 0x1F5B)) * Core::StaticRef<float>(0x00D8D860) + tPos[2];
    if (height <= minAlt)
        height = minAlt;

    CTaskVec3 goal = { tPos[0] + m_vecOffset.x, tPos[1] + m_vecOffset.y, tPos[2] + m_vecOffset.z };
    uint8_t* pMissionData = AsBytes(SubTask(this)) + 0x14;
    Core::Hook::CallMethod<void>(0x00A783A0, this, pMissionData, &goal, height, pHeli, pPed, bClearLos);

    CVehicle* pCurHeli = GetPedVehicle(pPed);
    if (FieldAt<uint8_t>(pCurHeli, 0xF6F) & 4)
    {
        float* hPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pCurHeli, 0x20)) + 0x30);
        float scale = Core::StaticRef<float>(0x00D8F340);
        FieldAt<float>(pMissionData, 0x04) = dirX * scale + hPos[0];
        FieldAt<float>(pMissionData, 0x08) = dirY * scale + hPos[1];
        float fleeZ = Core::Hook::CallMethod<float>(0x008B8E70, pHeli, Core::StaticRef<float>(0x00DCEA38));
        FieldAt<float>(pMissionData, 0x0C) = fleeZ;
        FieldAt<int16_t>(pMissionData, 0x20) = static_cast<int16_t>(static_cast<int32_t>(fleeZ));
        FieldAt<int16_t>(pMissionData, 0x22) = 10;
        FieldAt<uint8_t>(pMissionData, 0x27) = 0x23;
    }

    return SubTask(this);
}

// ============================================================================
// CTaskComplexLeaveCarAndWander (ID = 707)
// ============================================================================

CTask* __thiscall CTaskComplexLeaveCarAndWander::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x009B7380, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexLeaveCarAndWander::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexLeaveCarAndWander>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x009B7330, pClone, m_pVehicle, m_nDoorIdx, m_nDelayMs, static_cast<uint32_t>(m_bSensibleLeave));
}

eTaskType __thiscall CTaskComplexLeaveCarAndWander::GetTaskType_Impl()
{
    return TASK_COMPLEX_LEAVE_CAR_AND_WANDER;
}

CTask* __thiscall CTaskComplexLeaveCarAndWander::CreateNextSubTask_Impl(CPed* pPed)
{
    int32_t subType = VCallGetTaskType(SubTask(this));
    if (subType != 0xC8 && subType != 0x2E2)
        return nullptr;

    CTask* pNext = Core::Hook::CallMethod<CTask*>(0x009BAD10, this, 0x516);
    void* pIntel = FieldAt<void*>(pPed, 0x224);
    CTask* pDefault = FieldAt<CTask*>(pIntel, 0x54);
    if (!pDefault || VCallGetTaskType(pDefault) != 0x390)
    {
        void* pDecisionMaker = FieldAt<void*>(pPed, 0x22C);
        using CreateWanderFn = CTask*(__thiscall*)(void*, CPed*);
        CTask* pWander = (*reinterpret_cast<CreateWanderFn**>(pDecisionMaker))[3](pDecisionMaker, pPed);
        Core::Hook::CallMethod<void>(0x009E58B0, AsBytes(FieldAt<void*>(pPed, 0x224)) + 0x44, pWander, 4, 0);
    }
    return pNext;
}

// ============================================================================
// CTaskComplexMedicDriver (ID = 112)
// ============================================================================

CTask* __thiscall CTaskComplexMedicDriver::ScalarDeletingDtor_Impl(uint8_t flags)
{
    *reinterpret_cast<void**>(this) = reinterpret_cast<void*>(Core::Rebase(0x00E9EF3C));
    for (uintptr_t off : { 0x14u, 0x18u, 0x44u, 0x1Cu })
    {
        void*& pRef = FieldAt<void*>(this, off);
        if (pRef)
        {
            Core::Hook::CallMethod<void>(0x009E6580, pRef, &pRef);
            pRef = nullptr;
        }
    }
    CTaskComplex::Destructor();
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

eTaskType __thiscall CTaskComplexMedicDriver::GetTaskType_Impl()
{
    return TASK_COMPLEX_MEDIC_DRIVER;
}

CTask* __thiscall CTaskComplexMedicDriver::CreateNextSubTask_Impl(CPed* pPed)
{
    (void)pPed;
    if (VCallGetTaskType(SubTask(this)) != TASK_COMPLEX_DRIVE_TO_POINT)
        return nullptr;

    if (m_pVehicle)
    {
        SetVehicleSirenBits(m_pVehicle);
        FieldAt<uint8_t>(m_pVehicle, 0xF69) |= 0x40;
    }

    m_waitTimer.m_nStartTime = GameTimeMs();
    m_waitTimer.m_nDuration = 10000;
    m_waitTimer.m_bActive = 1;

    void* pRaw = TaskPoolAllocRaw();
    if (!pRaw)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00448570, pRaw, 0, 0);
}

// ============================================================================
// CTaskComplexPickUpAndCarryObject (ID = 315)
// ============================================================================

CTask* __thiscall CTaskComplexPickUpAndCarryObject::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00CB8B00, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexPickUpAndCarryObject::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexPickUpAndCarryObject>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00CB9910, pClone, m_pObject, m_nFlags, &m_vecAttachPos, static_cast<uint32_t>(m_bFlag3C));
}

eTaskType __thiscall CTaskComplexPickUpAndCarryObject::GetTaskType_Impl()
{
    return TASK_COMPLEX_PICK_UP_AND_CARRY_OBJECT;
}

CTask* __thiscall CTaskComplexPickUpAndCarryObject::CreateNextSubTask_Impl(CPed* pPed)
{
    if (!m_pObject)
        return nullptr;

    int32_t subType = VCallGetTaskType(SubTask(this));
    if (subType == 0x11D)
        return Core::Hook::CallMethod<CTask*>(0x00CB99C0, this);
    if (subType == 0x139)
        return nullptr;
    if (subType == 0x13A)
    {
        if ((FieldAt<uint8_t>(m_pObject, 0x1E2) & 0x0F) >= 2 &&
            FieldAt<CPed*>(m_pObject, 0x1BC) == pPed)
        {
            return Core::Hook::CallMethod<CTask*>(0x00CB9CD0, this);
        }
    }
    return nullptr;
}

CTask* __thiscall CTaskComplexPickUpAndCarryObject::CreateFirstSubTask_Impl(CPed* pPed)
{
    if (!m_pObject)
        return nullptr;

    if ((FieldAt<uint8_t>(m_pObject, 0x1E2) & 0x0F) >= 2 &&
        FieldAt<CPed*>(m_pObject, 0x1BC) == pPed)
    {
        return Core::Hook::CallMethod<CTask*>(0x00CB9CD0, this);
    }

    void* pRaw = TaskPoolAllocRaw();
    if (!pRaw)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00CB9180, pRaw, m_pObject, m_nFlags);
}

// ============================================================================
// CTaskComplexPlayerDrive (ID = 732)
// ============================================================================

CTask* __thiscall CTaskComplexPlayerDrive::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x009B81A0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexPlayerDrive::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexPlayerDrive>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x009B8120, pClone, m_pVehicle);
}

eTaskType __thiscall CTaskComplexPlayerDrive::GetTaskType_Impl()
{
    return TASK_COMPLEX_PLAYER_DRIVE;
}

bool __thiscall CTaskComplexPlayerDrive::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    if (!AbortTaskWithFlag(SubTask(this), pPed, priority, pEvent))
        return false;

    Core::Hook::CallMethod<void>(0x008DA340, &m_animHelperA, -1);
    m_nAnimStateA = -1;
    m_bAnimActiveA = 0;
    Core::Hook::CallMethod<void>(0x008DA340, &m_animHelperB, -1);
    m_nAnimStateB = -1;
    m_bAnimActiveB = 0;
    return true;
}

CTask* __thiscall CTaskComplexPlayerDrive::CreateNextSubTask_Impl(CPed* pPed)
{
    if (VCallGetTaskType(SubTask(this)) != 0x2E2 && (FieldAt<uint8_t>(pPed, 0x26C) & 4))
    {
        void* pRaw = TaskPoolAllocRaw();
        if (!pRaw)
            return nullptr;
        return Core::Hook::CallMethod<CTask*>(0x009B74F0, pRaw, m_pVehicle, 0);
    }

    Core::Hook::CallMethod<void>(0x008DA340, &m_animHelperA, -1);
    m_nAnimStateA = -1;
    m_bAnimActiveA = 0;
    Core::Hook::CallMethod<void>(0x008DA340, &m_animHelperB, -1);
    m_nAnimStateB = -1;
    m_bAnimActiveB = 0;
    return nullptr;
}

CTask* __thiscall CTaskComplexPlayerDrive::CreateFirstSubTask_Impl(CPed* pPed)
{
    Core::StaticRef<uint32_t>(0x016180D4) = 0;
    Core::Hook::CallMethod<void>(0x008A70C0, pPed, 0, -1);
    void* pRaw = TaskPoolAllocRaw();
    if (!pRaw)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x009B74F0, pRaw, m_pVehicle, 0);
}

CTask* __thiscall CTaskComplexPlayerDrive::ControlSubTask_Impl(CPed* pPed)
{
    if (VCallGetTaskType(SubTask(this)) == 0x2E2)
        return SubTask(this);
    if (SubTask(SubTask(this)) && VCallGetTaskType(SubTask(SubTask(this))) == 0x2E2)
        return SubTask(this);

    if (!IsPedInVehicle(pPed))
    {
        if (AbortTaskWithFlag(this, pPed, 1, nullptr))
        {
            Core::Hook::CallMethod<void>(0x008DA340, &m_animHelperA, -1);
            m_nAnimStateA = -1;
            m_bAnimActiveA = 0;
            return nullptr;
        }
        return SubTask(this);
    }

    Core::Hook::CallMethod<void>(0x009B82B0, this, pPed);
    Core::Hook::CallMethod<void>(0x009B81E0, this, pPed);
    Core::Hook::CallMethod<void>(0x009B8250, this, pPed);

    uint8_t* pPad = Core::Hook::CallMethod<uint8_t*>(0x009BE5D0, pPed);
    int32_t camIdx = Core::StaticRef<int32_t>(0x00F1CC68);
    void* pCamMgr = (camIdx != -1) ? (&Core::StaticRef<void*>(0x011A7008))[camIdx] : nullptr;
    if (FieldAt<int32_t>(pCamMgr, 0x4BC) != 0)
    {
        m_bExitKeyHeld = 0;
    }
    else if (!m_bExitKeyHeld)
    {
        if (static_cast<uint8_t>(pPad[0x294E] ^ pPad[0x294C]) <= 0x7F)
        {
            m_bExitKeyHeld = 1;
            Core::StaticRef<uint32_t>(0x016180D4) = GameTimeMs();
        }
    }

    bool bThreatenedPassenger = false;
    if (!(FieldAt<uint8_t>(pPed, 0x274) & 2) && m_pVehicle &&
        !Core::Hook::CallMethod<bool>(0x009C5D60, m_pVehicle, pPed))
    {
        CPed* pDriver = FieldAt<CPed*>(m_pVehicle, 0xFA0);
        if (pDriver && VCallPedIsPlayer(pDriver) &&
            Core::Hook::CallMethod<bool>(0x009C4FC0, FieldAt<void*>(pPed, 0x224), pDriver, 1))
        {
            bThreatenedPassenger = true;
        }
    }

    if (m_bExitKeyHeld || bThreatenedPassenger)
    {
        uint32_t elapsed = GameTimeMs() - Core::StaticRef<uint32_t>(0x016180D4);
        uint32_t holdThresh = Core::StaticRef<uint32_t>(0x00F2F2C8);
        if (elapsed < holdThresh)
            holdThresh = elapsed;

        bool bTurnOffEngine = (FieldAt<int32_t>(GetPedVehicle(pPed), 0x1354) == 2);
        bool bLeavePressed = false;
        void* pExitCtrl = pPad + 0x2948;

        if (Core::Hook::CallMethod<bool>(0x0079A960, pExitCtrl, holdThresh, 0x80, 0xFF))
        {
            bTurnOffEngine = true;
            bLeavePressed = true;
        }
        else if (Core::Hook::CallMethod<bool>(0x009B8730, pExitCtrl, holdThresh, 0, 0x80, 0xFF))
        {
            bLeavePressed = true;
        }

        CVehicle* pVeh = GetPedVehicle(pPed);
        if (FieldAt<int32_t>(pPed, 0xA80) != 1 && FieldAt<int32_t>(pVeh, 0x1320) != 4)
        {
            uint32_t leaveFlags = 0;
            bool bWantLeave = false;
            bool bLongHold = Core::Hook::CallMethod<bool>(
                0x0079A960, pExitCtrl, Core::StaticRef<uint32_t>(0x00F2F2CC), 0x80, 0xFF);

            using CanLeaveFn = bool(__thiscall*)(CVehicle*, int);
            using CanBailFn = bool(__thiscall*)(CVehicle*, CPed*);

            bool bForcedSwitch = false;
            if (bLeavePressed)
            {
                if ((*reinterpret_cast<CanLeaveFn**>(pVeh))[108](pVeh, 0)) // 0x1B0 / 4
                    bWantLeave = true;
                if (bLongHold)
                {
                    leaveFlags = 0x40;
                    bWantLeave = true;
                    bForcedSwitch = true;
                }
            }

            if (!bForcedSwitch)
            {
                if (Core::Hook::CallMethod<bool>(0x00426780, pExitCtrl) &&
                    !(*reinterpret_cast<CanLeaveFn**>(pVeh))[108](pVeh, 0) &&
                    (*reinterpret_cast<CanBailFn**>(pVeh))[109](pVeh, pPed)) // 0x1B4 / 4
                {
                    leaveFlags = 0x1004;
                    bWantLeave = true;
                }
                else if (!Core::Hook::CallMethod<bool>(0x009C5D60, pVeh, pPed) &&
                         Core::Hook::CallMethod<bool>(0x00426780, pExitCtrl))
                {
                    leaveFlags = 0x40;
                    bWantLeave = true;
                }
            }

            if (FieldAt<int32_t>(pVeh, 0x1354) == 3)
            {
                if (!(FieldAt<uint8_t>(pVeh, 0x1534) & 2))
                {
                    CTaskVec4 vel;
                    CTaskVec4* pVel = VCallGetMoveSpeed(pVeh, &vel);
                    if (std::sqrt(pVel->x * pVel->x + pVel->y * pVel->y) > Core::StaticRef<float>(0x00D80ED4))
                    {
                        bWantLeave = false;
                    }
                    else
                    {
                        leaveFlags = (FieldAt<uint8_t>(pVeh, 0x1535) & 0x10) ? 0x40000 : 0x20000;
                    }
                }
                else
                {
                    leaveFlags = (FieldAt<uint8_t>(pVeh, 0x1535) & 0x10) ? 0x40000 : 0x20000;
                }
            }
            else if (bTurnOffEngine)
            {
                leaveFlags |= 0x8000;
            }

            if (bThreatenedPassenger)
            {
                leaveFlags |= 0x44;
                bWantLeave = true;
            }

            if (bWantLeave && AbortSubTaskIfActive(SubTask(this), pPed, 1, nullptr))
            {
                void* pRaw = TaskPoolAllocRaw();
                if (!pRaw)
                    return nullptr;
                return Core::Hook::CallMethod<CTask*>(0x00A2C920, pRaw, GetPedVehicle(pPed), leaveFlags, 0.0f, 0);
            }
        }
    }

    if (Core::Hook::CallMethod<bool>(0x009C5D60, GetPedVehicle(pPed), pPed))
    {
        CVehicle* pVeh = GetPedVehicle(pPed);
        if (FieldAt<int32_t>(pVeh, 0x1354) != 3)
        {
            int32_t maxPass = FieldAt<uint8_t>(pVeh, 0x10C0);
            CPed** pPassArr = reinterpret_cast<CPed**>(AsBytes(pVeh) + 0xFA4);
            for (int32_t i = 0; i < maxPass; ++i)
            {
                CPed* pPass = pPassArr[i];
                if (pPass && pPass != pPed &&
                    !(FieldAt<uint32_t>(pPass, 0x260) & 0x20000000) &&
                    FieldAt<uint8_t>(pPass, 0xA70) == 1)
                {
                    Core::Hook::Call<void>(0x00AA7010, pVeh, 0, pPed);
                    break;
                }
            }
        }
    }

    if (VCallGetTaskType(SubTask(this)) == TASK_COMPLEX_CAR_DRIVE_BASIC &&
        FieldAt<int32_t>(pPed, 0xA80) != 1)
    {
        int32_t wepSlot = FieldAt<int32_t>(pPed, 0x2C8);
        uint8_t* pWepMgr = AsBytes(pPed) + 0x2B0;
        int32_t wepType = *reinterpret_cast<int32_t*>(pWepMgr + (wepSlot + 5) * 12);
        void* pWepInfo = Core::Hook::Call<void*>(0x00924E80, wepType);
        int32_t ammo = Core::Hook::CallMethod<int32_t>(0x009A9FB0, pWepMgr, wepSlot);

        bool bStartDriveby = false;
        CVehicle* pVeh = GetPedVehicle(pPed);
        if ((FieldAt<CPed*>(pVeh, 0xFA0) != pPed || Core::StaticRef<uint8_t>(0x016180D8) != 0) &&
            pWepInfo &&
            Core::Hook::CallMethod<bool>(0x009252D0, pWepInfo, pPed) &&
            ammo > 0)
        {
            bStartDriveby = true;
        }
        else if (FieldAt<CPed*>(pVeh, 0xFA0) == pPed &&
                 static_cast<int32_t>(FieldAt<int16_t>(m_pVehicle, 0x2E)) != Core::StaticRef<int32_t>(0x012308EC))
        {
            uint8_t f64 = FieldAt<uint8_t>(pVeh, 0xF64);
            bool bEngineReady = ((f64 & 8) != 0 && (f64 & 0x10) == 0);
            if (!bEngineReady)
            {
                float health = Core::Hook::CallMethod<float>(0x008AE610, AsBytes(pVeh) + 0x1120);
                bEngineReady = (health <= 0.0f);
            }
            if (bEngineReady && Core::StaticRef<uint8_t>(0x00F37838) != 0 &&
                Core::Hook::Call<bool>(0x00A96FD0, pPed))
            {
                uint32_t dbInfo[9] = {};
                bool bDbOk = Core::Hook::Call<bool>(0x00A982E0, pPed, dbInfo, FieldAt<int32_t>(pPed, 0x2C8));
                if (FieldAt<int32_t>(pPed, 0x2C8) == 8)
                {
                    float upZ = FieldAt<float>(FieldAt<void*>(GetPedVehicle(pPed), 0x20), 0x28);
                    if (Core::StaticRef<float>(0x00EBE228) < upZ &&
                        Core::Hook::Call<bool>(0x00A979C0, pPed) && bDbOk)
                    {
                        bStartDriveby = true;
                    }
                }
                else if (bDbOk)
                {
                    bStartDriveby = true;
                }
            }
        }

        if (bStartDriveby && AbortSubTaskIfActive(SubTask(this), pPed, 1, nullptr))
        {
            CTaskVec3 zeroPos = { 0.0f, 0.0f, 0.0f };
            void* pRaw = TaskPoolAllocRaw();
            if (!pRaw)
                return nullptr;
            return Core::Hook::CallMethod<CTask*>(0x00A98020, pRaw, nullptr, &zeroPos, 0.0f, 100, 0, 0);
        }
    }

    if (m_pVehicle && FieldAt<int32_t>(m_pVehicle, 0x1354) == 2)
    {
        CPed* pDriver = FieldAt<CPed*>(m_pVehicle, 0xFA0);
        if (pDriver && FieldAt<uint8_t>(pDriver, 0x219) != 0)
            Core::Hook::Call<void>(0x009B7A30, m_pVehicle, pPed);
    }

    if (Core::StaticRef<int32_t>(0x010F8044) == 1 && IsPedInVehicle(pPed) &&
        FieldAt<int32_t>(GetPedVehicle(pPed), 0x1354) == 1)
    {
        void* pCam = Core::Hook::Call<void*>(0x00404EE0);
        bool bCamActive = FieldAt<int32_t>(pCam, 0x4BC) != 0;
        CVehicle** pVehScan = reinterpret_cast<CVehicle**>(AsBytes(FieldAt<void*>(pPed, 0x224)) + 0x10C);
        int32_t friendlyBikes = 0;
        bool bFormation = false;
        float maxDist = Core::StaticRef<float>(0x00F2F580);
        float maxDistSq = maxDist * maxDist;

        for (int32_t i = 0; i < 16; ++i)
        {
            CVehicle* pOther = pVehScan[i];
            if (!pOther)
                continue;
            if ((FieldAt<uint32_t>(pOther, 0x28) & 0x3C0) != 0x80 || FieldAt<int32_t>(pOther, 0x1354) != 1)
                continue;
            float* pedPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pPed, 0x20)) + 0x30);
            float* othPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pOther, 0x20)) + 0x30);
            if (Core::Hook::CallMethod<float>(0x00444270, othPos, pedPos) < maxDistSq)
            {
                CPed* pOtherDriver = FieldAt<CPed*>(pOther, 0xFA0);
                if (pOtherDriver && pOtherDriver != pPed &&
                    Core::Hook::CallMethod<bool>(0x009C4EF0, FieldAt<void*>(pOtherDriver, 0x224), pPed))
                {
                    ++friendlyBikes;
                    if (friendlyBikes >= Core::StaticRef<int32_t>(0x00F2F57C))
                        bFormation = true;
                }
            }
        }
        if (!bCamActive && bFormation)
        {
            float* pedPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pPed, 0x20)) + 0x30);
            Core::Hook::Call<void>(0x00987730, 0x0F, pedPos, pPed, m_pVehicle, 0, 0.0f);
        }
    }

    return SubTask(this);
}

// ============================================================================
// CTaskComplexPlayerPlaceCarBomb (ID = 7)
// ============================================================================

CTask* __thiscall CTaskComplexPlayerPlaceCarBomb::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x009AE5B0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexPlayerPlaceCarBomb::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexPlayerPlaceCarBomb>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x009AE570, pClone, m_pVehicle);
}

eTaskType __thiscall CTaskComplexPlayerPlaceCarBomb::GetTaskType_Impl()
{
    return TASK_COMPLEX_PLAYER_PLACE_CAR_BOMB;
}

bool __thiscall CTaskComplexPlayerPlaceCarBomb::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    (void)priority;
    if (m_animHelper.m_nFlags & 1)
        Core::Hook::CallMethod<void>(0x008DA340, &m_animHelper, -1);
    m_bAborted = 1;
    return AbortTaskWithFlag(SubTask(this), pPed, 2, pEvent);
}

CTask* __thiscall CTaskComplexPlayerPlaceCarBomb::CreateNextSubTask_Impl(CPed* pPed)
{
    CTask* pNext = nullptr;
    if (m_bFinished)
    {
        VCallGetTaskType(SubTask(this));
        AbortTaskWithFlag(SubTask(this), pPed, 1, nullptr);
    }
    else
    {
        int32_t subType = VCallGetTaskType(SubTask(this));
        switch (subType)
        {
        case 0x13F: // 319
        {
            void* pOuter = TaskPoolAllocRaw();
            if (pOuter)
            {
                void* pInner = TaskPoolAllocRaw();
                CTask* pNav = nullptr;
                if (pInner)
                {
                    float speed = Core::Hook::Call<float>(0x00A28620, 2);
                    pNav = Core::Hook::CallMethod<CTask*>(
                        0x009F5B30, pInner, speed, &m_vecBombPos,
                        Core::StaticRef<float>(0x00D80760), 1.0f, -1, 1, 0, 0, 0.0f, 1);
                }
                pNext = Core::Hook::CallMethod<CTask*>(0x00A1D830, pOuter, pNav, 0, 0, 0.0f);
            }
            break;
        }
        case 0x11D: // 285
        {
            float* pedPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pPed, 0x20)) + 0x30);
            float dist = Core::Hook::CallMethod<float>(0x00426730, pedPos, &m_vecBombPos);
            if (dist > Core::StaticRef<float>(0x00D8076C) && m_nApproachTries < 4)
            {
                void* pOuter = TaskPoolAllocRaw();
                if (pOuter)
                {
                    void* pInner = TaskPoolAllocRaw();
                    CTask* pGoTo = nullptr;
                    if (pInner)
                    {
                        float speed = Core::Hook::Call<float>(0x00A28620, 2);
                        pGoTo = Core::Hook::CallMethod<CTask*>(
                            0x00A13680, pInner, speed, &m_vecBombPos,
                            Core::StaticRef<float>(0x00D80760), 1, 0);
                    }
                    pNext = Core::Hook::CallMethod<CTask*>(0x00A1D830, pOuter, pGoTo, 0, 0, 0.0f);
                }
                ++m_nApproachTries;
            }
            else
            {
                float* vehPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(m_pVehicle, 0x20)) + 0x30);
                float rawAngle = Core::Hook::Call<float>(0x00A4E320, vehPos[0], vehPos[1], pedPos[0], pedPos[1]);
                float heading = Core::Hook::Call<float>(0x00A4E400, rawAngle);
                void* pRaw = TaskPoolAllocRaw();
                if (pRaw)
                {
                    pNext = Core::Hook::CallMethod<CTask*>(
                        0x00A0B120, pRaw, &m_vecBombPos, heading, Core::StaticRef<float>(0x00D5829C));
                    FieldAt<float>(pNext, 0xDC) = Core::StaticRef<float>(0x00EBDFF0);
                }
            }
            break;
        }
        case 0x190: // 400
            m_bFinished = 1;
            break;
        case 0xCA:
        case 0x398:
        case 0x3C1:
            if (m_animHelper.m_nFlags & 1)
            {
                void* pRaw = TaskPoolAllocRaw();
                if (pRaw)
                {
                    pNext = Core::Hook::CallMethod<CTask*>(
                        0x00A62360, pRaw, 0x18, 0x12C, Core::StaticRef<float>(0x00DAF864), 0, 1.0f, 0.0f);
                }
            }
            else
            {
                void* pRaw = TaskPoolAllocRaw();
                if (pRaw)
                    pNext = Core::Hook::CallMethod<CTask*>(0x00438B20, pRaw, 1000);
            }
            break;
        case 0x3A6:
        {
            void* pRaw = TaskPoolAllocRaw();
            if (pRaw)
            {
                float* vehPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(m_pVehicle, 0x20)) + 0x30);
                float angleTol = Core::StaticRef<float>(0x00D84E40) * Core::StaticRef<float>(0x00DCB2A4);
                pNext = Core::Hook::CallMethod<CTask*>(
                    0x00A0B040, pRaw, vehPos, angleTol, Core::StaticRef<float>(0x00D80760));
            }
            break;
        }
        default:
            break;
        }
    }

    if (m_bFinished && (m_animHelper.m_nFlags & 1))
        Core::Hook::CallMethod<void>(0x008DA340, &m_animHelper, -1);

    return pNext;
}

CTask* __thiscall CTaskComplexPlayerPlaceCarBomb::CreateFirstSubTask_Impl(CPed* pPed)
{
    if (!m_pVehicle || !Core::Hook::Call<bool>(0x009B1160, m_pVehicle, &m_vecBombPos))
        return nullptr;

    CTask* pTask = nullptr;
    if (pPed && Core::Hook::CallMethod<bool>(0x009AB640, AsBytes(pPed) + 0x2B0, 1))
    {
        Core::Hook::CallMethod<void>(0x009AA330, AsBytes(pPed) + 0x2B0, 0, 0, 1, 0);
        void* pRaw = TaskPoolAllocRaw();
        if (pRaw)
            pTask = Core::Hook::CallMethod<CTask*>(0x00AA6780, pRaw, 0x1300);
    }
    else
    {
        void* pOuter = TaskPoolAllocRaw();
        if (pOuter)
        {
            void* pInner = TaskPoolAllocRaw();
            CTask* pNav = nullptr;
            if (pInner)
            {
                float speed = Core::Hook::Call<float>(0x00A28620, 2);
                pNav = Core::Hook::CallMethod<CTask*>(
                    0x009F5B30, pInner, speed, &m_vecBombPos,
                    Core::StaticRef<float>(0x00D80760), 1.0f, -1, 1, 0, 0, 0.0f, 1);
            }
            pTask = Core::Hook::CallMethod<CTask*>(0x00A1D830, pOuter, pNav, 0, 0, 0.0f);
        }
    }

    if (!(m_animHelper.m_nFlags & 1))
        Core::Hook::CallMethod<void>(0x008DA340, &m_animHelper, 0x18);

    return pTask;
}

CTask* __thiscall CTaskComplexPlayerPlaceCarBomb::ControlSubTask_Impl(CPed* pPed)
{
    if (!m_bFinished)
    {
        if (!m_pVehicle)
        {
            m_bAborted = 1;
            m_bFinished = 1;
            if (AbortTaskWithFlag(SubTask(this), pPed, 1, nullptr))
                return nullptr;
        }
        else if (!(m_animHelper.m_nFlags & 1))
        {
            Core::Hook::CallMethod<void>(0x008DA340, &m_animHelper, 0x18);
        }
    }
    return SubTask(this);
}

// ============================================================================
// CTaskComplexScreamInCarThenLeave (ID = 708)
// ============================================================================

CTask* __thiscall CTaskComplexScreamInCarThenLeave::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x009B74C0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexScreamInCarThenLeave::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexScreamInCarThenLeave>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x009B7470, pClone, m_pVehicle, m_nLeaveFlag);
}

eTaskType __thiscall CTaskComplexScreamInCarThenLeave::GetTaskType_Impl()
{
    return TASK_COMPLEX_SCREAM_IN_CAR_THEN_LEAVE;
}

bool __thiscall CTaskComplexScreamInCarThenLeave::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    if (priority != 2)
        return false;
    return AbortTaskWithFlag(SubTask(this), pPed, 2, pEvent);
}

CTask* __thiscall CTaskComplexScreamInCarThenLeave::CreateNextSubTask_Impl(CPed* pPed)
{
    int32_t subType = VCallGetTaskType(SubTask(this));
    if (subType == 0x2C2)
        return Core::Hook::CallMethod<CTask*>(0x009BAEF0, this, 0x516, pPed);
    if (subType == TASK_COMPLEX_CAR_DRIVE_BASIC)
        return Core::Hook::CallMethod<CTask*>(0x009BAEF0, this, 0x2C2, pPed);
    return nullptr;
}

CTask* __thiscall CTaskComplexScreamInCarThenLeave::CreateFirstSubTask_Impl(CPed* pPed)
{
    if (Core::Hook::Call<bool>(0x00803E00))
        return Core::Hook::CallMethod<CTask*>(0x009BAEF0, this, 0x2C2, pPed);
    return Core::Hook::CallMethod<CTask*>(0x009BAEF0, this, TASK_COMPLEX_CAR_DRIVE_BASIC, pPed);
}

CTask* __thiscall CTaskComplexScreamInCarThenLeave::ControlSubTask_Impl(CPed* pPed)
{
    if (IsTimerExpiredInline(m_screamTimer) &&
        VCallGetTaskType(SubTask(this)) == TASK_COMPLEX_CAR_DRIVE_BASIC &&
        m_pVehicle)
    {
        if (!FieldAt<CPed*>(m_pVehicle, 0xFA0))
            return Core::Hook::CallMethod<CTask*>(0x009BAEF0, this, 0x2C2, pPed);

        using CanLeaveFn = bool(__thiscall*)(CVehicle*, int);
        using CanBailFn = bool(__thiscall*)(CVehicle*, CPed*);
        if ((*reinterpret_cast<CanLeaveFn**>(m_pVehicle))[108](m_pVehicle, 0) ||
            (*reinterpret_cast<CanBailFn**>(m_pVehicle))[109](m_pVehicle, pPed))
        {
            return Core::Hook::CallMethod<CTask*>(0x009BAEF0, this, 0x2C2, pPed);
        }
        return SubTask(this);
    }

    VCallGetTaskType(SubTask(this));
    return SubTask(this);
}

// ============================================================================
// CTaskComplexSearchForPedInCar (ID = 948)
// ============================================================================

CTask* __thiscall CTaskComplexSearchForPedInCar::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A28B00, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexSearchForPedInCar::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexSearchForPedInCar>();
    if (!pClone)
        return nullptr;
    Core::Hook::CallMethod<void>(0x00A28AF0, pClone);
    *reinterpret_cast<void**>(pClone) = reinterpret_cast<void*>(Core::Rebase(0x00E9F5EC));
    pClone->m_vecSearchOrigin = m_vecSearchOrigin;
    pClone->m_fSearchRadius = m_fSearchRadius;
    pClone->m_bSearchingArea = 0;
    pClone->m_fStateTimer = 0.0f;
    return pClone;
}

eTaskType __thiscall CTaskComplexSearchForPedInCar::GetTaskType_Impl()
{
    return TASK_COMPLEX_SEARCH_FOR_PED_IN_CAR;
}

CTask* __thiscall CTaskComplexSearchForPedInCar::CreateNextSubTask_Impl(CPed* pPed)
{
    if (VCallGetTaskType(SubTask(this)) == 0x2CA || !IsPedInVehicle(pPed))
        return nullptr;

    void* pDecision = FieldAt<void*>(pPed, 0x22C);
    bool bValidTarget = false;
    bool bTargetInLawVeh = false;
    void* pTargetPlayerData = nullptr;

    if (FieldAt<uint8_t>(pDecision, 0x50) != 0)
    {
        void* pPlayerInfo = Core::Hook::Call<void*>(0x00817F20, static_cast<int32_t>(FieldAt<int8_t>(pDecision, 0x51)));
        if (pPlayerInfo)
        {
            CPed* pTargetPed = FieldAt<CPed*>(pPlayerInfo, 0x58C);
            if (pTargetPed)
            {
                bValidTarget = true;
                if (IsPedInVehicle(pTargetPed) && (FieldAt<uint8_t>(GetPedVehicle(pTargetPed), 0xF6C) & 0x20))
                    bTargetInLawVeh = true;
                pTargetPlayerData = Core::Hook::CallMethod<void*>(0x004389D0, pTargetPed);
            }
        }
    }

    bool bShouldSearch = false;
    if (bValidTarget)
    {
        bool bNotFlag1B = (~(FieldAt<uint32_t>(pPed, 0x26C) >> 27) & 1) != 0;
        if (bNotFlag1B)
        {
            bShouldSearch = true;
        }
        else if (bTargetInLawVeh && pTargetPlayerData &&
                 (FieldAt<uint32_t>(pTargetPlayerData, 0x50) + 15000u) > GameTimeMs())
        {
            bShouldSearch = true;
        }
    }

    if (bShouldSearch)
    {
        m_fStateTimer = Core::StaticRef<float>(0x00E91A8C);
        m_bSearchingArea = 1;

        float* pedFwd = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pPed, 0x20)) + 0x10);
        CTaskVec3 dir = { pedFwd[0], pedFwd[1], 0.0f };
        Core::Hook::CallMethod<void>(0x004541F0, &dir);

        float dist = Core::StaticRef<float>(0x00E91DB8);
        float* pedPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pPed, 0x20)) + 0x30);
        CTaskVec3 dest = {
            pedPos[0] - dir.x * dist,
            pedPos[1] - dir.y * dist,
            pedPos[2] - dir.z * dist
        };

        void* pRaw = TaskPoolAllocRaw();
        if (!pRaw)
            return nullptr;
        int32_t speed = Core::Hook::Call<int32_t>(0x00401950, 15, 40);
        return Core::Hook::CallMethod<CTask*>(
            0x009B7B80, pRaw, GetPedVehicle(pPed), 0, 8, 2, speed,
            dest.x, dest.y, dest.z, 0, 4, 20,
            Core::StaticRef<float>(0x00EBDED4), 30, 20, 1);
    }

    void* pRaw = TaskPoolAllocRaw();
    if (!pRaw)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00454360, pRaw, 0, 1, 0, 0);
}

CTask* __thiscall CTaskComplexSearchForPedInCar::CreateFirstSubTask_Impl(CPed* pPed)
{
    CVehicle* pVeh = GetPedVehicle(pPed);
    if (FieldAt<CPed*>(pVeh, 0xFA0) != pPed)
    {
        void* pRaw = TaskPoolAllocRaw();
        if (!pRaw)
            return nullptr;
        return Core::Hook::CallMethod<CTask*>(0x009B74F0, pRaw, pVeh, 0);
    }

    uint32_t nodeAddr = 0xFFFFFFFF;
    Core::Hook::CallMethod<void>(
        0x00A06B20, reinterpret_cast<void*>(Core::Rebase(0x01640360)), &nodeAddr, &m_vecSearchOrigin,
        Core::StaticRef<float>(0x00EBE3C4), 0, 0, 0, 0, 0, 0,
        0.0f, 0.0f, Core::StaticRef<float>(0x00E91F34), -1, 0);

    uint32_t areaIdx = nodeAddr & 0xFFFFu;
    if (areaIdx == 0xFFFFu)
    {
        void* pDecision = FieldAt<void*>(pPed, 0x22C);
        void* pPlayerInfo = Core::Hook::Call<void*>(0x00817F20, static_cast<int32_t>(FieldAt<int8_t>(pDecision, 0x51)));
        CPed* pTargetPed = FieldAt<CPed*>(pPlayerInfo, 0x58C);
        uint8_t* pWanted = FieldAt<uint8_t*>(pTargetPed, 0x228);
        uint8_t* pWantedData = pWanted ? (pWanted + 0x60) : nullptr;
        float* tPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pTargetPed, 0x20)) + 0x30);

        CTaskVec3 dir = {
            tPos[0] - FieldAt<float>(pWantedData, 0x40),
            tPos[1] - FieldAt<float>(pWantedData, 0x44),
            0.0f
        };
        Core::Hook::CallMethod<void>(0x004541F0, &dir);

        float dist = Core::StaticRef<float>(0x00E91DB8);
        float* pedPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pPed, 0x20)) + 0x30);
        CTaskVec3 dest = {
            pedPos[0] - dir.x * dist,
            pedPos[1] - dir.y * dist,
            pedPos[2] - dir.z * dist
        };

        void* pRaw = TaskPoolAllocRaw();
        if (!pRaw)
            return nullptr;
        uint32_t rnd = static_cast<uint32_t>(Core::GameCRT::Rand()) & 0xFFFFu;
        int32_t randOff = static_cast<int32_t>(
            static_cast<float>(rnd) * Core::StaticRef<float>(0x00EBE1D8) * Core::StaticRef<float>(0x00D833C8));
        return Core::Hook::CallMethod<CTask*>(
            0x009B7B80, pRaw, GetPedVehicle(pPed), 0, 8, 2, 15 - randOff,
            dest.x, dest.y, dest.z, 0, 4, 20,
            Core::StaticRef<float>(0x00EBDED4), 30, 20, 1);
    }

    uint32_t nodeIdx = nodeAddr >> 16;
    uint8_t* pNode = (&Core::StaticRef<uint8_t*>(0x01640B64))[areaIdx] + (nodeIdx << 5);
    float xyScale = Core::StaticRef<float>(0x00DAFDD8);
    float nx = static_cast<float>(FieldAt<int16_t>(pNode, 0x14)) * xyScale;
    float ny = static_cast<float>(FieldAt<int16_t>(pNode, 0x16)) * xyScale;
    float nz = static_cast<float>(FieldAt<int16_t>(pNode, 0x18)) * Core::StaticRef<float>(0x00EBE038);

    void* pRaw = TaskPoolAllocRaw();
    if (!pRaw)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x009B7B80, pRaw, GetPedVehicle(pPed), 0, 4, 2, 25,
        nx, ny, nz, 0, 40, 20,
        Core::StaticRef<float>(0x00EBDED4), 30, 20, 1);
}

CTask* __thiscall CTaskComplexSearchForPedInCar::ControlSubTask_Impl(CPed* pPed)
{
    if (!IsPedInVehicle(pPed))
    {
        if (AbortTaskWithFlag(SubTask(this), pPed, 1, nullptr))
            return nullptr;
        return SubTask(this);
    }

    CVehicle* pVeh = GetPedVehicle(pPed);
    SetVehicleSirenBits(pVeh);

    bool bPassengerLeaving = false;
    if (Core::Hook::CallMethod<int32_t>(0x009C6CF0, pVeh) > 0)
    {
        int32_t maxPass = FieldAt<uint8_t>(pVeh, 0x10C0);
        CPed** pPassArr = reinterpret_cast<CPed**>(AsBytes(pVeh) + 0xFA4);
        for (int32_t i = 0; i < maxPass; ++i)
        {
            if (pPassArr[i] &&
                Core::Hook::CallMethod<bool>(0x00426910, AsBytes(FieldAt<void*>(pPassArr[i], 0x224)) + 0x2E0, 0x2E2, 0))
            {
                bPassengerLeaving = true;
            }
        }
    }

    if (bPassengerLeaving)
    {
        if (m_bSearchingArea && AbortTaskWithFlag(SubTask(this), pPed, 1, nullptr))
        {
            void* pRaw = TaskPoolAllocRaw();
            if (!pRaw)
                return nullptr;
            return Core::Hook::CallMethod<CTask*>(0x009B7920, pRaw, GetPedVehicle(pPed), 0, 0, 0, 0);
        }
    }
    else if (VCallGetTaskType(SubTask(this)) == 0x2D5 &&
             AbortSubTaskIfActive(SubTask(this), pPed, 1, nullptr))
    {
        void* pDecision = FieldAt<void*>(pPed, 0x22C);
        void* pPlayerInfo = Core::Hook::Call<void*>(0x00817F20, static_cast<int32_t>(FieldAt<int8_t>(pDecision, 0x51)));
        CPed* pTargetPed = FieldAt<CPed*>(pPlayerInfo, 0x58C);
        uint8_t* pWanted = FieldAt<uint8_t*>(pTargetPed, 0x228);
        uint8_t* pWantedData = pWanted ? (pWanted + 0x60) : nullptr;
        float* tPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pTargetPed, 0x20)) + 0x30);

        CTaskVec3 dir = {
            tPos[0] - FieldAt<float>(pWantedData, 0x40),
            tPos[1] - FieldAt<float>(pWantedData, 0x44),
            0.0f
        };
        Core::Hook::CallMethod<void>(0x004541F0, &dir);

        float dist = Core::StaticRef<float>(0x00E91DB8);
        float* pedPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pPed, 0x20)) + 0x30);
        CTaskVec3 dest = {
            pedPos[0] - dir.x * dist,
            pedPos[1] - dir.y * dist,
            pedPos[2] - dir.z * dist
        };

        void* pRaw = TaskPoolAllocRaw();
        if (!pRaw)
            return nullptr;
        int32_t speed = Core::Hook::Call<int32_t>(0x00401950, 15, 40);
        return Core::Hook::CallMethod<CTask*>(
            0x009B7B80, pRaw, GetPedVehicle(pPed), 0, 8, 2, speed,
            dest.x, dest.y, dest.z, 0, 4, 20,
            Core::StaticRef<float>(0x00EBDED4), 30, 20, 1);
    }

    bool bHasFlag1B = ((FieldAt<uint32_t>(pPed, 0x26C) >> 27) & 1) != 0;
    if (bHasFlag1B && !m_bSearchingArea && VCallGetTaskType(SubTask(this)) == 0x2D4 &&
        (FieldAt<uint8_t>(GetPedVehicle(pPed), 0xF6F) & 0x10))
    {
        float* pedPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pPed, 0x20)) + 0x30);
        if (Core::Hook::CallMethod<float>(0x00444270, &m_vecSearchOrigin, pedPos) < Core::StaticRef<float>(0x00EBE2B0) &&
            AbortSubTaskIfActive(SubTask(this), pPed, 1, nullptr))
        {
            void* pRaw = TaskPoolAllocRaw();
            if (!pRaw)
                return nullptr;
            return Core::Hook::CallMethod<CTask*>(0x00454360, pRaw, 0, 1, 0, 0);
        }
    }

    if (m_bSearchingArea)
    {
        m_fStateTimer -= GameTimeStep();
        if (m_fStateTimer <= 0.0f && AbortSubTaskIfActive(SubTask(this), pPed, 1, nullptr))
        {
            m_bSearchingArea = 0;
            m_fStateTimer = 0.0f;
            return VCallCreateFirstSubTask(this, pPed);
        }
    }

    return SubTask(this);
}

// ============================================================================
// CTaskComplexSeatedScenario (ID = 351)
// ============================================================================

CTask* __thiscall CTaskComplexSeatedScenario::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x008F6C00, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexSeatedScenario::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexSeatedScenario>();
    if (!pClone)
        return nullptr;
    Core::Hook::CallMethod<CTask*>(0x008F9BA0, pClone, m_nScenarioIndex, m_pSeatEntity, m_pPropObject);
    pClone->m_bSkipEnterAnim = m_bSkipEnterAnim;
    pClone->m_bWantsExit = m_bWantsExit;
    return pClone;
}

eTaskType __thiscall CTaskComplexSeatedScenario::GetTaskType_Impl()
{
    return TASK_COMPLEX_SEATED_SCENARIO;
}

bool __thiscall CTaskComplexSeatedScenario::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    if (pEvent && VCallGetEventType(pEvent) == 0x79)
        m_bGotAbortEvent = 1;
    return AbortTaskWithFlag(SubTask(this), pPed, priority, pEvent);
}

float __thiscall CTaskComplexSeatedScenario::GetMoveBlendRatio_Impl(CPed* pPed)
{
    if ((TaskFlags(this) >> 1) & 1)
        return Core::StaticRef<float>(0x00D5A154);

    if (m_bHasSeatProp && !m_pPropObject)
        return Core::StaticRef<float>(0x00EBDED4);

    if (Core::Hook::CallMethod<bool>(0x00426910, AsBytes(FieldAt<void*>(pPed, 0x224)) + 0x2E0, 0xDD, 0))
        return Core::StaticRef<float>(0x00D5A154);

    return Core::StaticRef<float>(0x00EBDED4);
}

void* __thiscall CTaskComplexSeatedScenario::CreateTaskInfo_Impl(CPed* pPed)
{
    if ((TaskFlags(this) >> 1) & 1)
        return nullptr;

    uint8_t pedData[0x28] = {};
    if (pPed)
        Core::Hook::CallMethod<void>(0x008A3680, pPed, pedData);

    void* pInfo = Core::Hook::CallMethod<void*>(0x0096D520, Core::StaticRef<void*>(0x01706E8C));
    if (pInfo)
    {
        void* pSeat = (!m_pPropObject && m_bHasSeatProp) ? nullptr : m_pSeatEntity;
        pInfo = Core::Hook::CallMethod<void*>(
            0x00C765F0, pInfo, 1, VCallGetTaskType(this), m_nScenarioIndex, pSeat, m_pPropObject, pedData);
    }

    if (SubTask(this) && VCallGetTaskType(SubTask(this)) == 0xDF &&
        FieldAt<uint8_t>(SubTask(this), 0x87) != 0)
    {
        FieldAt<uint8_t>(pInfo, 0x48) |= 4;
    }

    if (pPed)
    {
        void* pNetObj = FieldAt<void*>(pPed, 0x6C);
        if (pNetObj && FieldAt<uint8_t>(pNetObj, 0x0E) != 0 && FieldAt<void*>(pInfo, 0x1C) == nullptr)
        {
            uint16_t slotOut = 0;
            CTaskVec4 posOut = {};
            Core::Hook::CallMethod<void>(
                0x009A6CF0, AsBytes(FieldAt<void*>(pPed, 0x224)) + 0x2E0,
                VCallGetTaskType(this), &slotOut, &posOut, 5);
            FieldAt<uint16_t>(pInfo, 0x4A) = slotOut;
            FieldAt<CTaskVec4>(pInfo, 0x50) = posOut;
        }
    }
    return pInfo;
}

CTask* __thiscall CTaskComplexSeatedScenario::CreateFirstSubTask_Impl(CPed* pPed)
{
    if (!m_pPropObject && m_bRequireProp)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x008F9D90, this, pPed, static_cast<uint32_t>(m_bSkipEnterAnim == 0), -1);
}

CTask* __thiscall CTaskComplexSeatedScenario::ControlSubTask_Impl(CPed* pPed)
{
    int32_t subType = VCallGetTaskType(SubTask(this));
    if (((TaskFlags(this) >> 1) & 1) && subType == 0xDF)
    {
        CTask* pInner = SubTask(SubTask(this));
        if (pInner)
        {
            int32_t t = VCallGetTaskType(pInner);
            if ((t == 0xDE || t == 0xDD || t == 0xDC) &&
                AbortSubTaskIfActive(this, pPed, 2, nullptr))
            {
                return nullptr;
            }
        }
    }

    if (FieldAt<uint8_t>(pPed, 0xA70) != 2 && VCallGetSubTaskOfType(this, 0x11D))
    {
        m_fStuckTimer += GameTimeStep();
        if (m_fStuckTimer > Core::StaticRef<float>(0x00D7E2BC) &&
            AbortSubTaskIfActive(this, pPed, 1, nullptr))
        {
            return nullptr;
        }
    }
    else
    {
        m_fStuckTimer = 0.0f;
    }

    FieldAt<uint8_t>(FieldAt<void*>(pPed, 0x224), 0x2DC) = 1;

    if (m_bHasSeatProp && !m_pPropObject && FieldAt<uint8_t>(pPed, 0xA70) == 1)
    {
        using Fn98 = void(__thiscall*)(CPed*);
        (*reinterpret_cast<Fn98**>(pPed))[38](pPed); // 0x98 / 4
    }

    if (m_bGotAbortEvent)
    {
        if (AbortTaskWithFlag(this, pPed, 1, nullptr))
            return nullptr;
    }

    void* pScenarioInfo = Core::Hook::Call<void*>(0x008F4570, m_nScenarioIndex);
    if (FieldAt<uint8_t>(pPed, 0xA70) == 1)
    {
        using FnD0 = void*(__thiscall*)(CPed*);
        void* pAttr = (*reinterpret_cast<FnD0**>(pPed))[52](pPed); // 0xD0 / 4
        if (pAttr &&
            Core::StaticRef<float>(0x016394E4) >= Core::StaticRef<float>(0x00DCB2A8) &&
            pScenarioInfo && (FieldAt<uint8_t>(pScenarioInfo, 0x50) & 2) &&
            !((FieldAt<uint32_t>(pPed, 0x24) >> 27) & 1))
        {
            void* pAttr2 = (*reinterpret_cast<FnD0**>(pPed))[52](pPed);
            FieldAt<uint8_t>(pAttr2, 0x143) = 1;
        }
    }

    m_fClipCheckTimer += GameTimeStep();
    if (m_bForceClipUpdate ||
        (m_fClipCheckTimer > Core::StaticRef<float>(0x00D50960) && FieldAt<uint8_t>(pPed, 0xA70) == 1))
    {
        m_fClipCheckTimer = static_cast<float>(Core::GameCRT::Rand()) * Core::StaticRef<float>(0x00EBE17C);
        int32_t outAnimGroup = -1;
        int32_t outAnimId = 0;
        Core::Hook::CallMethod<void>(0x009C4910, FieldAt<void*>(pPed, 0x224));

        CTask* pTaskDD = Core::Hook::CallMethod<CTask*>(0x00426850, AsBytes(FieldAt<void*>(pPed, 0x224)) + 0x44, 0xDD);
        CTask* pTaskDF = Core::Hook::CallMethod<CTask*>(0x00426850, AsBytes(FieldAt<void*>(pPed, 0x224)) + 0x44, 0xDF);

        bool bHasFlag87 = (pTaskDF && FieldAt<uint8_t>(pTaskDF, 0x87) != 0);
        bool bOverTime = (bHasFlag87 && FieldAt<float>(pTaskDF, 0x78) > Core::StaticRef<float>(0x00D7E2BC));

        if (pTaskDD && (!bHasFlag87 || bOverTime))
        {
            if (bOverTime)
            {
                m_bWantsExit = 0;
                FieldAt<uint8_t>(pTaskDF, 0x87) = 0;
            }
            uint32_t dummyOut = 0;
            int32_t clipIdx = Core::Hook::Call<int32_t>(0x00981E90, pPed, &dummyOut, 1, 0x10);
            if (clipIdx != -1)
            {
                void* pCurAnim = FieldAt<void*>(pTaskDD, 0x1C);
                int32_t animHash = Core::Hook::CallMethod<int32_t>(0x0092F590, Core::StaticRef<void*>(0x01548F88), clipIdx);
                int32_t animPhase = 0;
                if (pCurAnim && FieldAt<int32_t>(pCurAnim, 0x14) == animHash)
                {
                    animPhase = FieldAt<int32_t>(pCurAnim, 0x18);
                }
                else
                {
                    void* pFound = Core::Hook::CallMethod<void*>(0x009ED180, FieldAt<void*>(pPed, 0x78), animHash);
                    if (pFound)
                        animPhase = FieldAt<int32_t>(pFound, 0x18);
                }
                Core::Hook::Call<void>(0x00982A00, pPed, clipIdx, &outAnimGroup, &outAnimId, animPhase);
                if (FieldAt<int32_t>(pTaskDD, 0x30) != outAnimId)
                    Core::Hook::CallMethod<void>(0x00A1DF30, pTaskDD, outAnimGroup, outAnimId, 1);
                m_bForceClipUpdate = 0;
            }
        }
        if (FieldAt<uint8_t>(pPed, 0xA70) == 2)
            m_bForceClipUpdate = 0;
    }

    if (SubTask(this) && VCallGetTaskType(SubTask(this)) == 0xDF &&
        m_bWantsExit && FieldAt<uint8_t>(SubTask(this), 0x87) == 0)
    {
        Core::Hook::CallMethod<void>(0x00A20C20, SubTask(this));
    }

    Core::Hook::CallMethod<void>(0x008F5400, this, pPed);
    return SubTask(this);
}

void* __thiscall CTaskComplexSeatedScenario::GetScenarioAnim_Impl()
{
    CTask* pSub = SubTask(this);
    if (!pSub)
        return nullptr;

    int32_t t = VCallGetTaskType(pSub);
    if (t == 0x15E)
    {
        using Fn = void*(__thiscall*)(CTask*);
        return (*reinterpret_cast<Fn**>(pSub))[21](pSub);
    }
    if (VCallGetTaskType(pSub) == 0x123)
        return FieldAt<void*>(pSub, 0x28);
    if (VCallGetTaskType(pSub) == 0xDF)
    {
        CTask* pInner = SubTask(pSub);
        if (pInner && VCallGetTaskType(pInner) == 0xDD)
            return FieldAt<void*>(pInner, 0x1C);
    }
    return nullptr;
}

void* __thiscall CTaskComplexSeatedScenario::GetScenarioProp_Impl()
{
    CTask* pSub = SubTask(this);
    if (!pSub)
        return nullptr;

    if (VCallGetTaskType(pSub) == 0x15E)
    {
        using Fn = void*(__thiscall*)(CTask*);
        return (*reinterpret_cast<Fn**>(pSub))[22](pSub);
    }
    if (VCallGetTaskType(pSub) == 0x123)
        return FieldAt<void*>(pSub, 0x24);
    return nullptr;
}

bool __thiscall CTaskComplexSeatedScenario::IsPlayingScenarioAnim_Impl()
{
    return VCallGetSubTaskOfType(this, 0xDD) != nullptr;
}

// ============================================================================
// CTaskComplexShuffleBetweenSeats (ID = 739)
// ============================================================================

CTask* __thiscall CTaskComplexShuffleBetweenSeats::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x009B7F30, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexShuffleBetweenSeats::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexShuffleBetweenSeats>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x009B7EF0, pClone, m_pVehicle);
}

eTaskType __thiscall CTaskComplexShuffleBetweenSeats::GetTaskType_Impl()
{
    return TASK_COMPLEX_SHUFFLE_BETWEEN_SEATS;
}

CTask* __thiscall CTaskComplexShuffleBetweenSeats::CreateFirstSubTask_Impl(CPed* pPed)
{
    if (!m_pVehicle)
        return nullptr;

    int32_t curSeat = Core::Hook::CallMethod<int32_t>(0x009C6E40, m_pVehicle, pPed);
    if (curSeat == -1)
        return nullptr;

    int32_t seatCount = Core::Hook::CallMethod<int32_t>(0x009C6B20, m_pVehicle);
    for (int32_t i = 0; i < seatCount; ++i)
    {
        void* pEntry = Core::Hook::CallMethod<void*>(0x009C6AF0, m_pVehicle, i);
        if (Core::Hook::CallMethod<int32_t>(0x008EFD40, pEntry, 0) == curSeat &&
            Core::Hook::CallMethod<int32_t>(0x008EFD40, pEntry, 1) != -1)
        {
            void* pRaw = TaskPoolAllocRaw();
            if (!pRaw)
                return nullptr;
            int32_t targetSeat = Core::Hook::CallMethod<int32_t>(0x008EFD40, pEntry, 1);
            return Core::Hook::CallMethod<CTask*>(0x00A2C6C0, pRaw, m_pVehicle, targetSeat, i, 0);
        }
    }
    return nullptr;
}

// ============================================================================
// CTaskComplexStealCar (ID = 702)
// ============================================================================

CTask* __thiscall CTaskComplexStealCar::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x009B72F0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexStealCar::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexStealCar>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x009B72A0, pClone, m_pVehicle);
}

eTaskType __thiscall CTaskComplexStealCar::GetTaskType_Impl()
{
    return TASK_COMPLEX_STEAL_CAR;
}

CTask* __thiscall CTaskComplexStealCar::CreateNextSubTask_Impl(CPed* pPed)
{
    if (!m_pVehicle)
        return Core::Hook::CallMethod<CTask*>(0x009BAB40, this, 0x516, nullptr);

    int32_t subType = VCallGetTaskType(SubTask(this));
    if (subType == 0xCA || subType == 0x2D6)
        return Core::Hook::CallMethod<CTask*>(0x009BAB40, this, 0x516, nullptr);

    if (subType == 0x2DE)
    {
        if (!IsPedInVehicle(pPed))
            return Core::Hook::CallMethod<CTask*>(0x009BAB40, this, 0x516, nullptr);
        return Core::Hook::CallMethod<CTask*>(0x009BAB40, this, TASK_SIMPLE_SET_PED_AS_AUTO_DRIVER, nullptr);
    }

    if (subType == TASK_SIMPLE_SET_PED_AS_AUTO_DRIVER)
    {
        CTask* pTask = Core::Hook::CallMethod<CTask*>(0x009BAB40, this, 0x2D6, nullptr);
        if (FieldAt<int32_t>(FieldAt<void*>(pPed, 0x21C), 0x12C) == 0x12)
        {
            FieldAt<uint8_t>(GetPedVehicle(pPed), 0xF6A) |= 0x20;
            FieldAt<uint32_t>(pPed, 0x264) |= 8;
        }
        return pTask;
    }
    return nullptr;
}

CTask* __thiscall CTaskComplexStealCar::CreateFirstSubTask_Impl(CPed* pPed)
{
    (void)pPed;
    if (!m_pVehicle)
        return Core::Hook::CallMethod<CTask*>(0x009BAB40, this, 0xCA, nullptr);

    m_timer.m_nStartTime = GameTimeMs();
    m_timer.m_nDuration = 10000;
    m_timer.m_bActive = 1;
    return Core::Hook::CallMethod<CTask*>(0x009BAB40, this, 0x2DE, nullptr);
}

CTask* __thiscall CTaskComplexStealCar::ControlSubTask_Impl(CPed* pPed)
{
    CTask* pSub = SubTask(this);
    if (VCallGetTaskType(pSub) == 0x2DE && IsTimerExpiredInline(m_timer))
    {
        if (AbortTaskWithFlag(SubTask(this), pPed, 1, nullptr))
            return Core::Hook::CallMethod<CTask*>(0x009BAB40, this, 0xCA, pPed);
    }
    return pSub;
}

// ============================================================================
// CTaskComplexUseAttractor (ID = 235)
// ============================================================================

CTask* __thiscall CTaskComplexUseAttractor::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A1E380, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexUseAttractor::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexUseAttractor>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A1E360, pClone, m_pAttractor);
}

eTaskType __thiscall CTaskComplexUseAttractor::GetTaskType_Impl()
{
    return TASK_COMPLEX_USE_ATTRACTOR;
}

CTask* __thiscall CTaskComplexUseAttractor::CreateNextSubTask_Impl(CPed* pPed)
{
    using GetAttrTypeFn = int32_t(__thiscall*)(void*);
    int32_t attrType = (*reinterpret_cast<GetAttrTypeFn**>(m_pAttractor))[0](m_pAttractor);

    if (attrType == 2)
    {
        uint32_t rnd = static_cast<uint32_t>(Core::GameCRT::Rand()) & 0xFFFFu;
        int32_t v = static_cast<int32_t>(
            static_cast<float>(rnd) * Core::StaticRef<float>(0x00EBE1D8) * Core::StaticRef<float>(0x00EBE65C));
        Core::Hook::CallMethod<void>(0x0089E620, pPed, (1 - v) * 20);
    }
    else if (attrType == 3)
    {
        int32_t cur = Core::Hook::CallMethod<int32_t>(0x00447370, AsBytes(pPed) + 0xB98);
        if (cur > 10)
            Core::Hook::CallMethod<void>(0x0089E620, pPed, -10);
        else
            Core::Hook::CallMethod<void>(0x0089E610, pPed, 0);
    }

    void* pMgr = Core::Hook::Call<void*>(0x00CC2610);
    Core::Hook::CallMethod<void>(0x00CC27E0, pMgr, pPed, m_pAttractor);
    return nullptr;
}

CTask* __thiscall CTaskComplexUseAttractor::CreateFirstSubTask_Impl(CPed* pPed)
{
    Core::Hook::CallMethod<void>(0x00A53E40, reinterpret_cast<void*>(Core::Rebase(0x01661CE0)), 3, pPed);
    using GetAttrTypeFn = int32_t(__thiscall*)(void*);
    int32_t attrType = (*reinterpret_cast<GetAttrTypeFn**>(m_pAttractor))[0](m_pAttractor);

    CTask* pTask = nullptr;
    switch (attrType)
    {
    case 0:
    case 7:
    {
        uint32_t r1 = static_cast<uint32_t>(Core::GameCRT::Rand()) & 0xFFFFu;
        int32_t pct = static_cast<int32_t>(
            static_cast<float>(r1) * Core::StaticRef<float>(0x00EBE1D8) * Core::StaticRef<float>(0x00D8F340));
        int32_t durationMs = 9999999; // 0x0098967F
        if (pct <= 40)
        {
            uint32_t r2 = static_cast<uint32_t>(Core::GameCRT::Rand()) & 0xFFFFu;
            int32_t sub = static_cast<int32_t>(
                static_cast<float>(r2) * Core::StaticRef<float>(0x00EBE1D8) * Core::StaticRef<float>(0x00D86EEC));
            durationMs = 15000 - sub;
        }
        void* pRaw = TaskPoolAllocRaw();
        if (pRaw)
        {
            uint32_t sitFlag = (FieldAt<uint32_t>(pPed, 0x26C) >> 6) & 1u;
            pTask = Core::Hook::CallMethod<CTask*>(
                0x00A202C0, pRaw, 0, 0, 0, 0, 0, 0, -1, durationMs, sitFlag, -1, 0, 0);
        }
        break;
    }
    case 1:
        if (void* pRaw = TaskPoolAllocRaw())
            pTask = Core::Hook::CallMethod<CTask*>(0x00A1E470, pRaw);
        break;
    case 2:
        if (void* pRaw = TaskPoolAllocRaw())
            pTask = Core::Hook::CallMethod<CTask*>(0x00448570, pRaw, 0, 0);
        break;
    case 3:
    {
        uint32_t r = static_cast<uint32_t>(Core::GameCRT::Rand()) & 0xFFFFu;
        float rf = static_cast<float>(r) * Core::StaticRef<float>(0x00EBE1D8);
        if (void* pRaw = TaskPoolAllocRaw())
        {
            int32_t timeMs = 6000 - static_cast<int32_t>(rf * Core::StaticRef<float>(0x00D86EE8));
            pTask = Core::Hook::CallMethod<CTask*>(
                0x00A1D730, pRaw, timeMs, 0, 0, Core::StaticRef<float>(0x00D5829C));
        }
        break;
    }
    case 4:
        if (void* pRaw = TaskPoolAllocRaw())
            pTask = Core::Hook::CallMethod<CTask*>(0x00A1E420, pRaw);
        break;
    case 5:
    {
        uint32_t r = static_cast<uint32_t>(Core::GameCRT::Rand()) & 0xFFFFu;
        float rf = static_cast<float>(r) * Core::StaticRef<float>(0x00EBE1D8);
        if (void* pRaw = TaskPoolAllocRaw())
        {
            int32_t timeMs = 3000 - static_cast<int32_t>(rf * Core::StaticRef<float>(0x00EBE168));
            pTask = Core::Hook::CallMethod<CTask*>(
                0x00A1D730, pRaw, timeMs, 0, 0, Core::StaticRef<float>(0x00D5829C));
        }
        break;
    }
    default:
        break;
    }

    if (!pTask)
    {
        void* pMgr = Core::Hook::Call<void*>(0x00CC2610);
        Core::Hook::CallMethod<void>(0x00CC27E0, pMgr, pPed, m_pAttractor);
    }

    FieldAt<uint32_t>(pPed, 0x26C) &= ~0x40u;
    return pTask;
}

CTask* __thiscall CTaskComplexUseAttractor::ControlSubTask_Impl(CPed* pPed)
{
    if (m_pAttractor)
    {
        void* pObj = FieldAt<void*>(m_pAttractor, 0x14);
        if (pObj &&
            (FieldAt<uint32_t>(pObj, 0x28) & 0x3C0) == 0x100 &&
            (FieldAt<uint32_t>(pObj, 0x210) & 0x100) != 0)
        {
            AbortSubTaskIfActive(SubTask(this), pPed, 0, nullptr);
        }
    }
    return SubTask(this);
}

// ============================================================================
// CTaskComplexWaitForSeatToBeFree (ID = 356)
// ============================================================================

CTask* __thiscall CTaskComplexWaitForSeatToBeFree::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x008F58E0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexWaitForSeatToBeFree::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexWaitForSeatToBeFree>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x008F58B0, pClone, m_nSeatIndex, m_pVehicle);
}

eTaskType __thiscall CTaskComplexWaitForSeatToBeFree::GetTaskType_Impl()
{
    return TASK_COMPLEX_WAIT_FOR_SEAT_TO_BE_FREE;
}

CTask* __thiscall CTaskComplexWaitForSeatToBeFree::CreateFirstSubTask_Impl(CPed* pPed)
{
    using IsFreeFn = bool(__thiscall*)(CTaskComplexWaitForSeatToBeFree*, CPed*);
    if ((*reinterpret_cast<IsFreeFn**>(this))[21](this, pPed))
        return nullptr;

    void* pRaw = TaskPoolAllocRaw();
    if (!pRaw)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x0097F590, pRaw, 0, Core::StaticRef<float>(0x00EBDED4), 0, 0, 0, 0x0C);
}

CTask* __thiscall CTaskComplexWaitForSeatToBeFree::ControlSubTask_Impl(CPed* pPed)
{
    using IsFreeFn = bool(__thiscall*)(CTaskComplexWaitForSeatToBeFree*, CPed*);
    if ((*reinterpret_cast<IsFreeFn**>(this))[21](this, pPed))
    {
        if (AbortTaskWithFlag(this, pPed, 1, nullptr))
            return nullptr;
    }
    return SubTask(this);
}

bool __thiscall CTaskComplexWaitForSeatToBeFree::IsSeatFree_Impl(CPed* pPed)
{
    (void)pPed;
    if (!m_pVehicle)
        return true;
    return Core::Hook::CallMethod<CPed*>(0x009C6D20, m_pVehicle, m_nSeatIndex) == nullptr;
}

// ============================================================================
// CTaskComplexWalkRoundCarWhileWandering (ID = 508)
// ============================================================================

CTask* __thiscall CTaskComplexWalkRoundCarWhileWandering::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00AAAB40, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskComplexWalkRoundCarWhileWandering::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskComplexWalkRoundCarWhileWandering>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00AAAAD0, pClone, m_fMoveSpeed, &m_vecTargetPos, m_pVehicle);
}

eTaskType __thiscall CTaskComplexWalkRoundCarWhileWandering::GetTaskType_Impl()
{
    return TASK_COMPLEX_WALK_ROUND_CAR_WHILE_WANDERING;
}

bool __thiscall CTaskComplexWalkRoundCarWhileWandering::IsWanderTask_Impl()
{
    return true;
}

void* __thiscall CTaskComplexWalkRoundCarWhileWandering::GetWanderData_Impl()
{
    return this ? &m_nWanderHeader : nullptr;
}

CTask* __thiscall CTaskComplexWalkRoundCarWhileWandering::CreateNextSubTask_Impl(CPed* pPed)
{
    return Core::Hook::CallMethod<CTask*>(0x00AAC1C0, this, 0x516, pPed);
}

CTask* __thiscall CTaskComplexWalkRoundCarWhileWandering::CreateFirstSubTask_Impl(CPed* pPed)
{
    Core::Hook::CallMethod<void>(0x00AAB410, this, pPed);
    int32_t nextType = Core::Hook::CallMethod<bool>(0x00AAAB70, this, pPed) ? 0x11A : 0x3AE;
    return Core::Hook::CallMethod<CTask*>(0x00AAC1C0, this, nextType, pPed);
}

CTask* __thiscall CTaskComplexWalkRoundCarWhileWandering::ControlSubTask_Impl(CPed* pPed)
{
    if (!m_pVehicle)
        return Core::Hook::CallMethod<CTask*>(0x00AAC1C0, this, 0x516, pPed);

    if (Core::Hook::CallMethod<bool>(0x00AAAB70, this, pPed))
    {
        if (AbortTaskWithFlag(SubTask(this), pPed, 1, nullptr))
            return Core::Hook::CallMethod<CTask*>(0x00AAC1C0, this, 0x516, pPed);
    }
    return SubTask(this);
}

// ============================================================================
// CTaskSimpleCarAlign (ID = 801)
// ============================================================================

CTask* __thiscall CTaskSimpleCarAlign::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A9BF80, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleCarAlign::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleCarAlign>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A9BF00, pClone, m_pVehicle, &m_vecTargetOffset, m_nDoorIdx);
}

eTaskType __thiscall CTaskSimpleCarAlign::GetTaskType_Impl()
{
    return TASK_SIMPLE_CAR_ALIGN;
}

bool __thiscall CTaskSimpleCarAlign::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    (void)pPed;
    (void)pEvent;
    if (priority != 2)
        return false;

    if (m_pAnimBlend)
    {
        Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, Core::StaticRef<float>(0x00EBE00C));
        FieldAt<uint32_t>(m_pAnimBlend, 0x04) |= 0x4000u;
        Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
        m_pAnimBlend = nullptr;
    }
    return true;
}

bool __thiscall CTaskSimpleCarAlign::ProcessPed_Impl(CPed* pPed)
{
    if (m_bFinished || !m_pVehicle)
        return true;

    if (!m_pAnimBlend)
    {
        float* pedPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pPed, 0x20)) + 0x30);
        m_vecStartLocalPos.x = pedPos[0];
        m_vecStartLocalPos.y = pedPos[1];
        m_vecStartLocalPos.z = pedPos[2];
        m_vecStartLocalPos.w = pedPos[3];

        float* vehMat = reinterpret_cast<float*>(FieldAt<void*>(m_pVehicle, 0x20));
        float dx = m_vecStartLocalPos.x - vehMat[12];
        float dy = m_vecStartLocalPos.y - vehMat[13];
        float dz = m_vecStartLocalPos.z - vehMat[14];

        m_vecStartLocalPos.x = vehMat[0] * dx + vehMat[1] * dy + vehMat[2] * dz;
        m_vecStartLocalPos.y = vehMat[4] * dx + vehMat[5] * dy + vehMat[6] * dz;
        m_vecStartLocalPos.z = vehMat[8] * dx + vehMat[9] * dy + vehMat[10] * dz;

        m_fStartHeading = ComputeEntityHeading(pPed);
        Core::Hook::CallMethod<void>(0x00A9DE10, this, pPed);
    }
    return false;
}

// ============================================================================
// CTaskSimpleCarCloseDoorFromInside (ID = 805)
// ============================================================================

CTask* __thiscall CTaskSimpleCarCloseDoorFromInside::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A9C3E0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleCarCloseDoorFromInside::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleCarCloseDoorFromInside>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A9C380, pClone, m_pVehicle, m_nDoorIdx);
}

eTaskType __thiscall CTaskSimpleCarCloseDoorFromInside::GetTaskType_Impl()
{
    return TASK_SIMPLE_CAR_CLOSE_DOOR_FROM_INSIDE;
}

bool __thiscall CTaskSimpleCarCloseDoorFromInside::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    (void)pEvent;
    if (priority != 2)
        return false;

    if (m_pAnimBlend)
    {
        Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, Core::StaticRef<float>(0x00EBE00C));
        FieldAt<uint32_t>(m_pAnimBlend, 0x04) |= 0x4000u;
        if (m_pVehicle)
            Core::Hook::CallMethod<void>(0x009D31A0, m_pVehicle, pPed, m_nDoorIdx, m_pAnimBlend, 0);
    }
    return true;
}

bool __thiscall CTaskSimpleCarCloseDoorFromInside::ProcessPed_Impl(CPed* pPed)
{
    if (!m_pVehicle)
    {
        AbortTaskWithFlag(this, pPed, 2, nullptr);
        return true;
    }

    if (m_bFinished)
    {
        void* pModel = GetModelInfoPtr(FieldAt<int16_t>(m_pVehicle, 0x2E));
        if (FieldAt<int32_t>(pModel, 0xC4) != 0x57)
        {
            void* pDoor = Core::Hook::CallMethod<void*>(0x009C55E0, m_pVehicle, m_nDoorIdx);
            if (pDoor)
                Core::Hook::CallMethod<void>(0x00A5F320, pDoor, m_pVehicle);
        }
        return true;
    }

    if (!m_pAnimBlend)
    {
        if (FieldAt<int32_t>(pPed, 0xA80) == 1 && VCallPedIsPlayer(pPed))
            return true;

        void* pDoor = Core::Hook::CallMethod<void*>(0x009C55E0, m_pVehicle, m_nDoorIdx);
        if (!pDoor || !Core::Hook::CallMethod<bool>(0x00A5E400, pDoor, m_pVehicle))
            return true;

        Core::Hook::CallMethod<void>(0x00A9E300, this, pPed);
    }

    void* pModel = GetModelInfoPtr(FieldAt<int16_t>(m_pVehicle, 0x2E));
    if (FieldAt<int32_t>(pModel, 0xC4) == 0x57)
    {
        Core::Hook::CallMethod<void>(0x009D3330, m_pVehicle, pPed, 5, m_pAnimBlend, 1);
        Core::Hook::CallMethod<void>(0x009D3330, m_pVehicle, pPed, 7, m_pAnimBlend, 1);
        return false;
    }

    Core::Hook::CallMethod<void>(0x009D3330, m_pVehicle, pPed, m_nDoorIdx, m_pAnimBlend, 0);
    return false;
}

// ============================================================================
// CTaskSimpleCarCloseDoorFromOutside (ID = 806)
// ============================================================================

CTask* __thiscall CTaskSimpleCarCloseDoorFromOutside::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A9C5C0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleCarCloseDoorFromOutside::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleCarCloseDoorFromOutside>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00A9C560, pClone, m_pVehicle, m_nDoorIdx, static_cast<uint32_t>(m_bFlag30));
}

eTaskType __thiscall CTaskSimpleCarCloseDoorFromOutside::GetTaskType_Impl()
{
    return TASK_SIMPLE_CAR_CLOSE_DOOR_FROM_OUTSIDE;
}

bool __thiscall CTaskSimpleCarCloseDoorFromOutside::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    (void)pEvent;
    if (priority != 2)
        return false;

    if (m_pAnimBlend)
    {
        Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, Core::StaticRef<float>(0x00EBE00C));
        Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
        if (m_pVehicle)
            Core::Hook::CallMethod<void>(0x009D31A0, m_pVehicle, pPed, m_nDoorIdx, m_pAnimBlend, 0);
        m_pAnimBlend = nullptr;
    }
    return true;
}

bool __thiscall CTaskSimpleCarCloseDoorFromOutside::ProcessPed_Impl(CPed* pPed)
{
    if (!m_pVehicle)
        return true;

    if (m_bFinished)
    {
        void* pDoor = Core::Hook::CallMethod<void*>(0x009C55E0, m_pVehicle, m_nDoorIdx);
        if (pDoor)
            Core::Hook::CallMethod<void>(0x00A5F320, pDoor, m_pVehicle);
        return true;
    }

    if (!m_pAnimBlend)
    {
        Core::Hook::CallMethod<void>(0x00A9E480, this, pPed);
        if (!m_pAnimBlend)
            return true;
    }
    else if (FieldAt<uint32_t>(m_pAnimBlend, 0x74) & 0x20000)
    {
        m_bCanInterrupt = 1;
    }

    if (m_bCanInterrupt &&
        Core::Hook::CallMethod<bool>(0x00A9C700, this, pPed) &&
        Core::Hook::CallMethod<bool>(0x009CA650, m_pVehicle, pPed))
    {
        if (m_pAnimBlend)
        {
            Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, Core::StaticRef<float>(0x00EBE008));
            Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
            m_pAnimBlend = nullptr;
        }
        return true;
    }

    Core::Hook::CallMethod<void>(0x009D3330, m_pVehicle, pPed, m_nDoorIdx, m_pAnimBlend, 0);
    return false;
}

// ============================================================================
// CTaskSimpleCarGetIn (ID = 807)
// ============================================================================

CTask* __thiscall CTaskSimpleCarGetIn::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A9C980, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleCarGetIn::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleCarGetIn>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00A9C910, pClone, m_pVehicle, m_nDoorIdx, m_nTargetSeat,
        static_cast<uint32_t>(m_bFlag2C), static_cast<uint32_t>(m_bFlag2D),
        static_cast<uint32_t>(m_bIgnoreOccupant));
}

eTaskType __thiscall CTaskSimpleCarGetIn::GetTaskType_Impl()
{
    return TASK_SIMPLE_CAR_GET_IN;
}

bool __thiscall CTaskSimpleCarGetIn::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    (void)pPed;
    (void)pEvent;
    if (priority != 2)
        return false;

    if (m_pAnimBlend)
    {
        Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, Core::StaticRef<float>(0x00EBE00C));
        FieldAt<uint32_t>(m_pAnimBlend, 0x04) |= 0x4000u;
        Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
        m_pAnimBlend = nullptr;
    }
    if (m_pVehicle && FieldAt<int32_t>(m_pVehicle, 0x1354) == 1)
        FieldAt<uint8_t>(m_pVehicle, 0x1360) &= 0xF7;
    return true;
}

bool __thiscall CTaskSimpleCarGetIn::ProcessPed_Impl(CPed* pPed)
{
    if (!m_pVehicle)
    {
        if (m_pAnimBlend)
        {
            Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, Core::StaticRef<float>(0x00EBE00C));
            FieldAt<uint32_t>(m_pAnimBlend, 0x04) |= 0x4000u;
            Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
            m_pAnimBlend = nullptr;
        }
        return true;
    }

    if (!((TaskFlags(this) >> 2) & 1))
    {
        FieldAt<uint8_t>(pPed, 0x386) = (FieldAt<void*>(pPed, 0x2DC) != nullptr) ? 1 : 0;
        Core::Hook::CallMethod<void>(0x009ABF00, AsBytes(pPed) + 0x2B0, pPed, 0, 0);
    }

    FieldAt<uint32_t>(pPed, 0x2A0) |= 0x10u;
    if (m_bFinished)
        return true;

    if (!m_pAnimBlend)
        Core::Hook::CallMethod<void>(0x00A9E550, this, pPed);

    if (FieldAt<int32_t>(m_pVehicle, 0x1354) == 1)
        FieldAt<uint8_t>(m_pVehicle, 0x1360) |= 8;

    if (m_pAnimBlend)
    {
        CPed* pOccupant = Core::Hook::CallMethod<CPed*>(0x009C6D20, m_pVehicle, m_nTargetSeat);
        if (pOccupant && !m_bIgnoreOccupant)
        {
            if ((FieldAt<uint32_t>(m_pAnimBlend, 0x04) >> 15) & 1)
                FieldAt<uint32_t>(m_pAnimBlend, 0x04) &= ~0x8000u;
            Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
            Core::Hook::CallMethod<void>(0x00A4C330, m_pAnimBlend, 2, Core::Rebase(0x00A9CA40), this);
        }
        else
        {
            FieldAt<uint32_t>(m_pAnimBlend, 0x04) |= 0x8010u;
            Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
            Core::Hook::CallMethod<void>(0x00A4C330, m_pAnimBlend, 1, Core::Rebase(0x00A9CA40), this);
        }
    }

    void* pModel = GetModelInfoPtr(FieldAt<int16_t>(m_pVehicle, 0x2E));
    int32_t vehType = FieldAt<int32_t>(m_pVehicle, 0x1354);
    if (FieldAt<int32_t>(pModel, 0xC4) == 0x57 || vehType == 3)
    {
        float detachPhase = (vehType == 3)
            ? Core::StaticRef<float>(0x00F37D24)
            : Core::StaticRef<float>(0x00F37D20);
        if (Core::Hook::CallMethod<float>(0x00A4C3E0, m_pAnimBlend) > detachPhase)
        {
            void** pLink = Core::Hook::CallMethod<void**>(0x009D3BF0, m_pVehicle, 0);
            if (*pLink == pPed)
                Core::Hook::CallMethod<void>(0x009C7AA0, pLink, pPed);
        }
    }
    return false;
}

// ============================================================================
// CTaskSimpleCarGetOut (ID = 813)
// ============================================================================

CTask* __thiscall CTaskSimpleCarGetOut::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A9CC40, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleCarGetOut::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleCarGetOut>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00A9CBE0, pClone, m_pVehicle, m_nDoorIdx,
        static_cast<uint32_t>(m_bFlag1D), static_cast<uint32_t>(m_bKeepDoorOpen));
}

eTaskType __thiscall CTaskSimpleCarGetOut::GetTaskType_Impl()
{
    return TASK_SIMPLE_CAR_GET_OUT;
}

bool __thiscall CTaskSimpleCarGetOut::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    (void)pEvent;
    if (priority != 2)
        return false;

    if (m_pAnimBlend)
    {
        Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
        Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, Core::StaticRef<float>(0x00EBE00C));
        FieldAt<uint32_t>(m_pAnimBlend, 0x04) |= 0x4000u;
        m_pAnimBlend = nullptr;
    }
    Core::Hook::CallMethod<void>(0x0089D1B0, pPed, 1);
    return true;
}

bool __thiscall CTaskSimpleCarGetOut::ProcessPed_Impl(CPed* pPed)
{
    if (!m_pVehicle || m_bFinished)
    {
        Core::Hook::CallMethod<void>(0x0089D1B0, pPed, 1);
        return true;
    }

    if (!m_pAnimBlend)
    {
        Core::Hook::CallMethod<void>(0x00A9E840, this, pPed);
        m_bDoorWasClosed = Core::Hook::Call<bool>(0x00AA6EF0, m_pVehicle, m_nDoorIdx) ? 1 : 0;
        return false;
    }

    Core::Hook::Call<void>(0x00A9B9E0, pPed);

    CTask* pParent = ParentTask(this);
    if (pParent && VCallGetTaskType(pParent) == 0x2E2 &&
        !Core::Hook::CallMethod<bool>(0x00A2CB50, pParent, pPed))
    {
        m_bKeepDoorOpen = 0;
    }

    bool bBlendOutEarly = false;
    if (!m_bKeepDoorOpen && m_pAnimBlend)
    {
        int32_t animId = FieldAt<int32_t>(m_pAnimBlend, 0x0C);
        if ((animId == 0x14C || animId == 0x14D || animId == 0x14E || animId == 0x14F) &&
            (FieldAt<uint32_t>(m_pAnimBlend, 0x74) & 0x4000))
        {
            bBlendOutEarly = true;
        }
    }
    if (bBlendOutEarly || m_bForceBlendOut)
    {
        Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
        Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, Core::StaticRef<float>(0x00EBE008));
        FieldAt<uint32_t>(m_pAnimBlend, 0x04) |= 0x4000u;
        m_pAnimBlend = nullptr;
        return true;
    }

    if (FieldAt<uint8_t>(pPed, 0x26C) & 4)
    {
        void* pModel = GetModelInfoPtr(FieldAt<int16_t>(m_pVehicle, 0x2E));
        if (FieldAt<int32_t>(pModel, 0xC4) == 0x57)
        {
            if (Core::Hook::Call<bool>(0x00AA6EF0, m_pVehicle, 5))
                Core::Hook::CallMethod<void>(0x009D31A0, m_pVehicle, pPed, 5, m_pAnimBlend, 1);
            if (Core::Hook::Call<bool>(0x00AA6EF0, m_pVehicle, 7))
                Core::Hook::CallMethod<void>(0x009D31A0, m_pVehicle, pPed, 7, m_pAnimBlend, 1);
        }
        if (m_bDoorWasClosed)
            Core::Hook::CallMethod<void>(0x009D31A0, m_pVehicle, pPed, m_nDoorIdx, m_pAnimBlend, 1);
    }

    void* pModel = GetModelInfoPtr(FieldAt<int16_t>(m_pVehicle, 0x2E));
    int32_t vehType = FieldAt<int32_t>(m_pVehicle, 0x1354);
    if (FieldAt<int32_t>(pModel, 0xC4) == 0x57 || vehType == 3)
    {
        float phase = (vehType == 3)
            ? Core::StaticRef<float>(0x00F37D2C)
            : Core::StaticRef<float>(0x00F37D28);
        if (Core::Hook::CallMethod<float>(0x00A4C3E0, m_pAnimBlend) > phase)
        {
            void** pLink = Core::Hook::CallMethod<void**>(0x009D3BF0, m_pVehicle, 0);
            if (*pLink == pPed)
                Core::Hook::CallMethod<void>(0x009C7AA0, pLink, pPed);
        }
    }

    if ((FieldAt<uint8_t>(m_pVehicle, 0xF6F) & 0x40) &&
        FieldAt<uint8_t>(m_pVehicle, 0x1108) != 2 &&
        FieldAt<uint8_t>(pPed, 0xA70) != 2 &&
        FieldAt<uint8_t>(pPed, 0x219) == 0)
    {
        if (Core::Hook::Call<int32_t>(0x00A9E750, m_pVehicle, Core::StaticRef<float>(0x00D50978)) > 1)
            FieldAt<uint8_t>(m_pVehicle, 0xF69) &= 0x8F;
    }
    return false;
}

// ============================================================================
// CTaskSimpleCarJumpOut (ID = 814)
// ============================================================================

CTask* __thiscall CTaskSimpleCarJumpOut::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A9CEA0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleCarJumpOut::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleCarJumpOut>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A9CDE0, pClone, m_pVehicle, m_nDoorIdx, &m_vecJumpImpulse);
}

eTaskType __thiscall CTaskSimpleCarJumpOut::GetTaskType_Impl()
{
    return TASK_SIMPLE_CAR_JUMP_OUT;
}

bool __thiscall CTaskSimpleCarJumpOut::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    if (priority == 2)
    {
        if (m_pAnimBlend)
        {
            Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, Core::StaticRef<float>(0x00EBE00C));
            Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
            m_pAnimBlend = nullptr;
        }
        return true;
    }

    if (priority == 1 && pEvent)
    {
        bool bAllowAbort = (FieldAt<uint8_t>(pPed, 0x211) != 0);
        if (!bAllowAbort)
        {
            int32_t evtType = VCallGetEventType(pEvent);
            if (evtType == 0x21 || evtType == 0x42 || evtType == 0x82)
                bAllowAbort = true;
        }
        if (bAllowAbort && !(FieldAt<uint8_t>(pPed, 0x26C) & 4))
        {
            if (m_pAnimBlend)
            {
                Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, Core::StaticRef<float>(0x00EBE0FC));
                Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
                m_pAnimBlend = nullptr;
            }
            m_bFinished = 1;
            return true;
        }
    }
    return false;
}

bool __thiscall CTaskSimpleCarJumpOut::SetPedPosition_Impl(CPed* pPed)
{
    (void)pPed;
    return true;
}

// ============================================================================
// CTaskSimpleCarOpenDoorFromOutside (ID = 802)
// ============================================================================

CTask* __thiscall CTaskSimpleCarOpenDoorFromOutside::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A9C0E0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleCarOpenDoorFromOutside::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleCarOpenDoorFromOutside>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00A9C070, pClone, m_pVehicle, m_nDoorIdx, static_cast<uint32_t>(m_bIsBustingPlayer), m_nEnterFlags);
}

eTaskType __thiscall CTaskSimpleCarOpenDoorFromOutside::GetTaskType_Impl()
{
    return TASK_SIMPLE_CAR_OPEN_DOOR_FROM_OUTSIDE;
}

bool __thiscall CTaskSimpleCarOpenDoorFromOutside::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    (void)pEvent;
    if (priority != 2 && priority != 1)
        return false;

    if (m_pAnimBlend)
    {
        float delta = (priority == 2)
            ? Core::StaticRef<float>(0x00EBE00C)
            : Core::StaticRef<float>(0x00EBE008);
        Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, delta);
        FieldAt<uint32_t>(m_pAnimBlend, 0x04) |= 0x4000u;
        if (m_pVehicle)
            Core::Hook::CallMethod<void>(0x009D31A0, m_pVehicle, pPed, m_nDoorIdx, m_pAnimBlend, 0);
    }

    if (m_bLockedPlayerFlag)
    {
        m_bLockedPlayerFlag = 0;
        CPed* pPlayer = Core::Hook::Call<CPed*>(0x00817F40);
        FieldAt<uint32_t>(pPlayer, 0x26C) |= 0x20000u;
    }

    if (m_pVehicle && FieldAt<int32_t>(m_pVehicle, 0x1354) == 1)
        FieldAt<uint8_t>(m_pVehicle, 0x1360) &= 0xF7;

    return true;
}

bool __thiscall CTaskSimpleCarOpenDoorFromOutside::ProcessPed_Impl(CPed* pPed)
{
    if (!m_pVehicle || m_bFinished)
        return true;

    if (!m_pAnimBlend)
    {
        void* pDoor = Core::Hook::CallMethod<void*>(0x009C55E0, m_pVehicle, m_nDoorIdx);
        m_fInitialOpenRatio = pDoor ? FieldAt<float>(pDoor, 0x1C) : 0.0f;
        Core::Hook::CallMethod<void>(0x00A9E160, this, pPed);

        if (m_pVehicle)
        {
            CPed* pDriver = FieldAt<CPed*>(m_pVehicle, 0xFA0);
            if (pDriver && FieldAt<uint8_t>(pDriver, 0x219) != 0 &&
                m_bIsBustingPlayer && pPed &&
                FieldAt<int32_t>(FieldAt<void*>(pPed, 0x21C), 0x12C) == 2)
            {
                FieldAt<uint32_t>(pDriver, 0x26C) &= ~0x20000u;
                m_bLockedPlayerFlag = 1;
            }
        }
    }

    void* pModel = GetModelInfoPtr(FieldAt<int16_t>(m_pVehicle, 0x2E));
    if (FieldAt<int32_t>(pModel, 0xC4) == 0x57)
    {
        Core::Hook::CallMethod<void>(0x009D31A0, m_pVehicle, pPed, 5, m_pAnimBlend, 0);
        Core::Hook::CallMethod<void>(0x009D31A0, m_pVehicle, pPed, 7, m_pAnimBlend, 0);
        return false;
    }
    if (FieldAt<int32_t>(m_pVehicle, 0x1354) == 1)
    {
        Core::Hook::CallMethod<void>(0x009D31A0, m_pVehicle, pPed, 5, m_pAnimBlend, 0);
        return false;
    }
    Core::Hook::CallMethod<void>(0x009D31A0, m_pVehicle, pPed, m_nDoorIdx, m_pAnimBlend, 0);
    return false;
}

// ============================================================================
// CTaskSimpleCarOpenLockedDoorFromOutside (ID = 803)
// ============================================================================

CTask* __thiscall CTaskSimpleCarOpenLockedDoorFromOutside::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A9C320, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleCarOpenLockedDoorFromOutside::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleCarOpenLockedDoorFromOutside>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A9C2D0, pClone, m_pVehicle, m_nDoorIdx);
}

eTaskType __thiscall CTaskSimpleCarOpenLockedDoorFromOutside::GetTaskType_Impl()
{
    return TASK_SIMPLE_CAR_OPEN_LOCKED_DOOR_FROM_OUTSIDE;
}

bool __thiscall CTaskSimpleCarOpenLockedDoorFromOutside::ProcessPed_Impl(CPed* pPed)
{
    if (!m_pVehicle || m_bFinished)
        return true;

    if (!m_pAnimBlend)
    {
        Core::Hook::CallMethod<void>(0x00A9E270, this, pPed);
        if (!m_pAnimBlend)
            return false;
    }

    if (!VCallPedIsPlayer(pPed) && (FieldAt<uint32_t>(m_pAnimBlend, 0x74) & 0x4000))
    {
        Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
        Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, Core::StaticRef<float>(0x00D886BC));
        FieldAt<uint32_t>(m_pAnimBlend, 0x04) |= 0x4000u;
        m_pAnimBlend = nullptr;
        return true;
    }
    return false;
}

// ============================================================================
// CTaskSimpleCarShuffle (ID = 808)
// ============================================================================

CTask* __thiscall CTaskSimpleCarShuffle::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A9CAA0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleCarShuffle::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleCarShuffle>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A9CA50, pClone, m_pVehicle, m_nDoorIdx);
}

eTaskType __thiscall CTaskSimpleCarShuffle::GetTaskType_Impl()
{
    return TASK_SIMPLE_CAR_SHUFFLE;
}

bool __thiscall CTaskSimpleCarShuffle::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    (void)pPed;
    (void)pEvent;
    if (priority != 2)
        return false;

    if (m_pAnimBlend)
    {
        Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, Core::StaticRef<float>(0x00EBE00C));
        FieldAt<uint32_t>(m_pAnimBlend, 0x04) |= 0x4000u;
    }
    return true;
}

bool __thiscall CTaskSimpleCarShuffle::ProcessPed_Impl(CPed* pPed)
{
    if (m_bFinished || !m_pVehicle || GetPedVehicle(pPed) != m_pVehicle)
        return true;

    int32_t curSeat = Core::Hook::CallMethod<int32_t>(0x009C6E40, GetPedVehicle(pPed), pPed);
    int32_t adjSeat = -1;
    if (curSeat == 0) adjSeat = 2;
    else if (curSeat == 2) adjSeat = 0;
    else if (curSeat == 1) adjSeat = 3;
    else if (curSeat == 3) adjSeat = 1;

    CPed* pOtherPed = Core::Hook::CallMethod<CPed*>(0x009C6D20, GetPedVehicle(pPed), adjSeat);
    bool bSeatOccupied = (pOtherPed != nullptr);

    if (!m_pAnimBlend)
    {
        Core::Hook::Call<void>(0x00A9D1F0, pPed, m_pVehicle, pOtherPed, -1);
        bool bFastShuffle = false;
        if (bSeatOccupied)
        {
            if (Core::Hook::CallMethod<bool>(0x0042FFC0, pOtherPed) || FieldAt<uint8_t>(pOtherPed, 0x219) != 0)
                bFastShuffle = true;
        }
        Core::Hook::CallMethod<void>(0x00A9E6B0, this, pPed, static_cast<uint32_t>(bFastShuffle));
    }

    bool bWaitForLeave = false;
    if (Core::Hook::Call<bool>(0x00462F90))
    {
        void* pNetObj = FieldAt<void*>(pPed, 0x6C);
        if (pNetObj && FieldAt<uint8_t>(pNetObj, 0x0E) != 0)
        {
            if ((FieldAt<uint32_t>(m_pAnimBlend, 0x04) >> 15) & 1)
                FieldAt<uint32_t>(m_pAnimBlend, 0x04) &= ~0x8000u;
            return false;
        }
        bWaitForLeave = true;
    }
    else if (pOtherPed &&
             Core::Hook::CallMethod<bool>(0x00426910, AsBytes(FieldAt<void*>(pOtherPed, 0x224)) + 0x2E0, 0x2E2, 0))
    {
        bWaitForLeave = true;
    }

    if (bSeatOccupied && bWaitForLeave)
    {
        if ((FieldAt<uint32_t>(m_pAnimBlend, 0x04) >> 15) & 1)
            FieldAt<uint32_t>(m_pAnimBlend, 0x04) &= ~0x8000u;
        Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
        Core::Hook::CallMethod<void>(0x00A4C330, m_pAnimBlend, 2, Core::Rebase(0x00A9CB40), this);
    }
    else
    {
        FieldAt<uint32_t>(m_pAnimBlend, 0x04) |= 0x8010u;
        Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
        Core::Hook::CallMethod<void>(0x00A4C330, m_pAnimBlend, 1, Core::Rebase(0x00A9CB40), this);
    }
    return false;
}

// ============================================================================
// CTaskSimpleCarSlowBeDraggedOut (ID = 821)
// ============================================================================

CTask* __thiscall CTaskSimpleCarSlowBeDraggedOut::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A9D5D0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleCarSlowBeDraggedOut::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleCarSlowBeDraggedOut>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A9D560, pClone, m_pVehicle, m_nDoorIdx, m_nDragType);
}

eTaskType __thiscall CTaskSimpleCarSlowBeDraggedOut::GetTaskType_Impl()
{
    return TASK_SIMPLE_CAR_SLOW_BE_DRAGGED_OUT;
}

bool __thiscall CTaskSimpleCarSlowBeDraggedOut::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    if (priority == 2)
    {
        if (m_pAnimBlend)
        {
            Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, Core::StaticRef<float>(0x00EBE00C));
            if (m_pVehicle)
                Core::Hook::CallMethod<void>(0x009D31A0, m_pVehicle, pPed, m_nDoorIdx, m_pAnimBlend, 0);
        }
        return true;
    }

    if (priority == 1 && pEvent && VCallGetEventType(pEvent) == 0x82)
    {
        if (m_pAnimBlend)
        {
            Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, Core::StaticRef<float>(0x00EBE00C));
            Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
            m_pAnimBlend = nullptr;
        }
        return true;
    }
    return false;
}

bool __thiscall CTaskSimpleCarSlowBeDraggedOut::ProcessPed_Impl(CPed* pPed)
{
    if (!m_pVehicle)
        return true;

    if (m_bFinished)
    {
        if (FieldAt<uint8_t>(pPed, 0x26C) & 4)
        {
            uint8_t leaveHelper[0x24];
            Core::Hook::CallMethod<void>(0x00A9CFB0, leaveHelper, m_pVehicle, m_nDoorIdx, 1, 1);
            Core::Hook::CallMethod<void>(0x00A9ED10, leaveHelper, pPed);
            Core::Hook::CallMethod<void>(0x00A9D020, leaveHelper);
        }
        if (m_pAnimBlend)
        {
            Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
            m_pAnimBlend = nullptr;
        }
        return true;
    }

    if (!m_pAnimBlend)
    {
        if (FieldAt<uint8_t>(pPed, 0x218) == 0 && FieldAt<uint8_t>(pPed, 0x219) != 0)
            Core::Hook::CallMethod<void>(0x007B7A60, FieldAt<void*>(pPed, 0x228), 0x3C);
        Core::Hook::CallMethod<void>(0x00A9F290, this, pPed);
        return false;
    }

    if (FieldAt<uint8_t>(pPed, 0x26C) & 4)
    {
        bool bReadyDetach = (FieldAt<uint32_t>(m_pAnimBlend, 0x74) & 0x80000) != 0;
        if (!bReadyDetach)
        {
            float curTime = FieldAt<float>(m_pAnimBlend, 0x4C);
            using GetStepFn = float(__thiscall*)(void*);
            float step = (*reinterpret_cast<GetStepFn**>(m_pAnimBlend))[2](m_pAnimBlend);
            if ((step * 2.0f + curTime) >= 1.0f)
                bReadyDetach = true;
        }
        if (bReadyDetach && Core::Hook::Call<void*>(0x00909430, m_nAnimGroupId, m_nAnimId + 1))
        {
            if (Core::Hook::CallMethod<bool>(0x004443C0, pPed))
            {
                Core::Hook::CallMethod<void>(0x00497220, FieldAt<void*>(pPed, 0x6C), 0);
            }
            else
            {
                uint8_t leaveHelper[0x24];
                Core::Hook::CallMethod<void>(0x00A9CFB0, leaveHelper, m_pVehicle, m_nDoorIdx, 1, 1);
                Core::Hook::CallMethod<void>(0x00A9ED10, leaveHelper, pPed);
                Core::Hook::CallMethod<void>(0x00A9D020, leaveHelper);
            }

            Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, Core::StaticRef<float>(0x00EBE00C));
            Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
            m_pAnimBlend = Core::Hook::CallMethod<void*>(
                0x009EFEB0, FieldAt<void*>(pPed, 0x78), m_nAnimGroupId, m_nAnimId + 1,
                Core::StaticRef<float>(0x00DAF864), -1);
            Core::Hook::CallMethod<void>(0x00A4C330, m_pAnimBlend, 1, Core::Rebase(0x00A9D7D0), this);
        }
    }

    if (!m_pVehicle)
        return true;

    if (m_nDragType == 0)
        Core::Hook::CallMethod<void>(0x009D31A0, m_pVehicle, pPed, m_nDoorIdx, m_pAnimBlend, 0);
    return false;
}

// ============================================================================
// CTaskSimpleCarSlowDragPedOut (ID = 820)
// ============================================================================

CTask* __thiscall CTaskSimpleCarSlowDragPedOut::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A9D0B0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleCarSlowDragPedOut::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleCarSlowDragPedOut>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00A9D050, pClone, m_pVehicle, m_nDoorIdx, static_cast<uint32_t>(m_bFlag2C));
}

eTaskType __thiscall CTaskSimpleCarSlowDragPedOut::GetTaskType_Impl()
{
    return TASK_SIMPLE_CAR_SLOW_DRAG_PED_OUT;
}

bool __thiscall CTaskSimpleCarSlowDragPedOut::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    (void)pEvent;
    if (priority != 2 && FieldAt<uint8_t>(pPed, 0x211) == 0)
        return false;

    if (m_pAnimBlend)
    {
        float delta = (priority == 2)
            ? Core::StaticRef<float>(0x00EBE00C)
            : Core::StaticRef<float>(0x00EBE008);
        Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, delta);
        FieldAt<uint32_t>(m_pAnimBlend, 0x04) |= 0x4000u;
        if (m_pVehicle)
            Core::Hook::CallMethod<void>(0x009D31A0, m_pVehicle, pPed, m_nDoorIdx, m_pAnimBlend, 0);
    }
    return true;
}

bool __thiscall CTaskSimpleCarSlowDragPedOut::ProcessPed_Impl(CPed* pPed)
{
    if (!m_pVehicle || m_bFinished)
        return true;

    if (!m_pAnimBlend)
    {
        Core::Hook::CallMethod<void>(0x00A9F230, this, pPed);
        if (m_pVehicle)
        {
            CPed* pTargetPed = Core::Hook::CallMethod<CPed*>(0x00A9D180, this);
            Core::Hook::Call<void>(0x00A9D1F0, pPed, m_pVehicle, pTargetPed, m_nTargetSeat);
        }
    }

    Core::Hook::CallMethod<void>(0x009D31A0, m_pVehicle, pPed, m_nDoorIdx, m_pAnimBlend, 0);
    return false;
}

// ============================================================================
// CTaskSimpleCreateCarAndGetIn (ID = 832)
// ============================================================================

CTask* __thiscall CTaskSimpleCreateCarAndGetIn::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00AA15F0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleCreateCarAndGetIn::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleCreateCarAndGetIn>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00A9D890, pClone, &m_vecSearchPos, m_nModelIndex, static_cast<uint32_t>(m_bWarpAsDriver));
}

eTaskType __thiscall CTaskSimpleCreateCarAndGetIn::GetTaskType_Impl()
{
    return TASK_SIMPLE_CREATE_CAR_AND_GET_IN;
}

bool __thiscall CTaskSimpleCreateCarAndGetIn::ProcessPed_Impl(CPed* pPed)
{
    uint32_t nodeAddr = 0;
    Core::Hook::CallMethod<void>(
        0x00A06B20, reinterpret_cast<void*>(Core::Rebase(0x01640360)), &nodeAddr, &m_vecSearchPos,
        Core::StaticRef<float>(0x00EBE290), 1, 0, 0, 0, 0, 0,
        0.0f, 0.0f, Core::StaticRef<float>(0x00DCD0EC), -1, 0);

    CTaskVec4 nodePos;
    uint8_t bFound = 0;
    Core::Hook::CallMethod<void>(0x00A04A30, reinterpret_cast<void*>(Core::Rebase(0x01640360)), &nodePos, nodeAddr, &bFound);

    if (!bFound)
    {
        if (!m_retryTimer.m_bActive)
        {
            m_retryTimer.m_nStartTime = GameTimeMs();
            m_retryTimer.m_nDuration = 2000;
            m_retryTimer.m_bActive = 1;
        }
        return IsTimerExpiredInline(m_retryTimer);
    }

    m_retryTimer.m_bActive = 0;
    m_vecSpawnPos = nodePos;

    if (!m_pCreatedVehicle)
    {
        if (Core::Hook::CallMethod<bool>(
                0x008033E0, reinterpret_cast<void*>(Core::Rebase(0x011DC4B0)), &m_vecSpawnPos, Core::StaticRef<float>(0x00DCD0EC)))
            return true;

        void* pPedModel = GetModelInfoPtr(FieldAt<int16_t>(pPed, 0x2E));
        float* pedPos = reinterpret_cast<float*>(AsBytes(FieldAt<void*>(pPed, 0x20)) + 0x30);
        if (Core::Hook::CallMethod<bool>(
                0x008033E0, reinterpret_cast<void*>(Core::Rebase(0x011DC4B0)), pedPos, FieldAt<float>(pPedModel, 0x1C)))
            return true;

        if (!Core::Hook::Call<bool>(
                0x00C8A0D0, pedPos, Core::StaticRef<float>(0x00DCD0EC), 1, -1, 0, 1, 1, 1))
            return true;
    }

    uint8_t standStillTask[0x50];
    Core::Hook::CallMethod<void>(0x00A1D730, standStillTask, 0, 0, 0, Core::StaticRef<float>(0x00D5829C));
    Core::Hook::CallMethod<void>(0x00A1FCC0, standStillTask, pPed);

    int32_t moduleId = Core::StaticRef<int32_t>(0x015F73A0);
    if (!Core::Hook::Call<bool>(0x00832DD0, m_nModelIndex, moduleId))
    {
        Core::Hook::Call<void>(0x00832C40, m_nModelIndex, moduleId, 0x0C);
        Core::Hook::CallMethod<void>(0x00A1D780, standStillTask);
        return false;
    }

    if (!m_pCreatedVehicle)
    {
        m_pCreatedVehicle = Core::Hook::Call<CVehicle*>(0x008415D0, m_nModelIndex, &m_vecSpawnPos, 0, 1);
        uint8_t setInCarTask[0x20];
        Core::Hook::CallMethod<void>(
            0x00A9CB60, setInCarTask, m_pCreatedVehicle, 0, 0, static_cast<uint32_t>(m_bWarpAsDriver));
        Core::Hook::CallMethod<void>(0x00AA07C0, setInCarTask, pPed);
        Core::Hook::CallMethod<void>(0x00A9CBB0, setInCarTask);
    }

    if (Core::Hook::CallMethod<bool>(0x009E70C0, m_pCreatedVehicle))
    {
        Core::Hook::CallMethod<void>(0x00A1D780, standStillTask);
        return false;
    }

    Core::Hook::Call<void>(0x00804070, m_pCreatedVehicle);
    int32_t vehHandle = Core::Hook::CallMethod<int32_t>(
        0x00447230, Core::StaticRef<void*>(0x01619240), m_pCreatedVehicle);
    Core::Hook::CallMethod<void>(
        0x009270C0, Core::StaticRef<void*>(0x01544AD0), vehHandle, 1, 0, 2);
    m_pCreatedVehicle = nullptr;
    Core::Hook::CallMethod<void>(0x00A1D780, standStillTask);
    return true;
}

// ============================================================================
// CTaskSimpleNMJumpRollFromRoadVehicle (ID = 2113)
// ============================================================================

CTask* __thiscall CTaskSimpleNMJumpRollFromRoadVehicle::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00C5CD00, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleNMJumpRollFromRoadVehicle::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleNMJumpRollFromRoadVehicle>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00C5CCB0, pClone, static_cast<uint32_t>(m_nMinTimeMs), static_cast<uint32_t>(m_nMaxTimeMs));
}

eTaskType __thiscall CTaskSimpleNMJumpRollFromRoadVehicle::GetTaskType_Impl()
{
    return TASK_SIMPLE_NM_JUMP_ROLL_FROM_ROAD_VEHICLE;
}

bool __thiscall CTaskSimpleNMJumpRollFromRoadVehicle::ProcessPed_Impl(CPed* pPed)
{
    void* pFragInst = FieldAt<void*>(pPed, 0x7C4);
    using GetAgentFn = int32_t(__thiscall*)(void*);
    if ((*reinterpret_cast<GetAgentFn**>(pFragInst))[20](pFragInst) == -1) // 0x50 / 4
        m_nNMFlags |= 2;

    if (m_nNMFlags & 7)
        return true;

    FieldAt<uint32_t>(pPed, 0x7CC) = GameTimeMs();

    if (m_nBehaviourInit == 0)
    {
        Core::Hook::CallMethod<void>(0x00C58DF0, this);
        if (VCallGetTaskType(this) != 0x840)
        {
            uint8_t msgBuf[0xCC4];
            Core::Hook::CallMethod<void>(0x005D3060, msgBuf);
            const char* msgName = Core::StaticRef<const char*>(0x00F40438);
            Core::Hook::CallMethod<void>(0x005D36C0, FieldAt<void*>(pPed, 0x7C4), msgName, msgBuf);
            Core::Hook::CallMethod<void>(0x005D3090, msgBuf);
        }
        using StartFn = void(__thiscall*)(CTaskSimpleNMJumpRollFromRoadVehicle*, CPed*);
        (*reinterpret_cast<StartFn**>(this))[26](this, pPed); // 0x68 / 4
        return false;
    }

    using ControlFn = void(__thiscall*)(CTaskSimpleNMJumpRollFromRoadVehicle*, CPed*);
    using FinishFn = bool(__thiscall*)(CTaskSimpleNMJumpRollFromRoadVehicle*, CPed*);
    (*reinterpret_cast<ControlFn**>(this))[27](this, pPed); // 0x6C / 4
    bool bDone = (*reinterpret_cast<FinishFn**>(this))[28](this, pPed); // 0x70 / 4
    if (!bDone)
        FieldAt<uint32_t>(pPed, 0x29C) |= 0x2000u;
    return bDone;
}

// ============================================================================
// CTaskSimpleNewGangDriveBy (ID = 1049)
// ============================================================================

CTask* __thiscall CTaskSimpleNewGangDriveBy::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A97150, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleNewGangDriveBy::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleNewGangDriveBy>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(
        0x00A98240, pClone, m_pTargetEntity, &m_vecTargetPos, m_fAbortRange, m_nFrequency);
}

eTaskType __thiscall CTaskSimpleNewGangDriveBy::GetTaskType_Impl()
{
    return TASK_SIMPLE_NEW_GANG_DRIVE_BY;
}

bool __thiscall CTaskSimpleNewGangDriveBy::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    (void)pEvent;
    if (priority == 0)
    {
        m_bAbortRequested = 1;
        return false;
    }

    if (m_pSecondaryAnim)
    {
        Core::Hook::CallMethod<void>(0x00A4DBC0, m_pSecondaryAnim, Core::StaticRef<float>(0x00D886BC));
        Core::Hook::CallMethod<void>(0x00A4C350, m_pSecondaryAnim, this);
        m_pSecondaryAnim = nullptr;
    }

    Core::Hook::CallMethod<void>(0x00A28750, this);
    if (m_animHelper.m_nFlags & 1)
        Core::Hook::CallMethod<void>(0x008DA340, &m_animHelper, -1);

    m_nState = 0;
    Core::Hook::CallMethod<void>(0x009ABF00, AsBytes(pPed) + 0x2B0, pPed, 0, 0);
    m_nSavedFireFlag = 0;
    return true;
}

bool __thiscall CTaskSimpleNewGangDriveBy::ProcessPed_Impl(CPed* pPed)
{
    int32_t prevFireFlag = m_nSavedFireFlag;
    m_nSavedFireFlag = 0;

    uint32_t dbInfo[9] = {};
    if (!IsPedInVehicle(pPed) ||
        !Core::Hook::Call<bool>(0x00A982E0, pPed, dbInfo, FieldAt<int32_t>(pPed, 0x2C8)))
    {
        Core::Hook::CallMethod<void>(0x00A28750, this);
        Core::Hook::CallMethod<void>(0x008DA340, &m_animHelper, -1);
        Core::Hook::CallMethod<void>(0x009ABF00, AsBytes(pPed) + 0x2B0, pPed, 0, 0);
        return true;
    }

    int32_t activeGroup = static_cast<int32_t>(m_animHelper.m_nAnimGroupIndex);
    int32_t desiredGroup = static_cast<int32_t>(dbInfo[0]);
    if (m_nState > 1 && activeGroup != desiredGroup)
        m_bAbortRequested = 1;

    if (FieldAt<int32_t>(pPed, 0x2C8) == 8 ||
        (m_nState > 1 && activeGroup == -1) ||
        (m_nState <= 1 && desiredGroup == -1))
    {
        if (AbortSubTaskIfActive(this, pPed, 2, nullptr))
            return true;
    }

    bool bVehCheck = Core::Hook::CallMethod<bool>(0x0089DFB0, pPed);
    int32_t losResult = 1;
    if (!VCallPedIsPlayer(pPed) && m_pTargetEntity &&
        (FieldAt<uint32_t>(m_pTargetEntity, 0x28) & 0x3C0) == 0xC0)
    {
        void* pIntel = FieldAt<void*>(pPed, 0x224);
        void* pSub25C = Core::Hook::CallMethod<void*>(0x009C4300, pIntel, 1);
        Core::Hook::CallMethod<void>(0x009C43A0, pIntel, m_pTargetEntity, 0);
        losResult = Core::Hook::CallMethod<int32_t>(0x00C88930, pSub25C, m_pTargetEntity);
    }

    FieldAt<uint32_t>(pPed, 0x2A0) |= 0x10u;

    CTaskVec4 aimPos;
    Core::Hook::Call<void>(0x00A98720, &aimPos, pPed, m_pTargetEntity, &m_vecTargetPos);
    float aimYaw = 0.0f;
    float aimPitch = 0.0f;
    Core::Hook::Call<void>(0x00A97340, pPed, &aimPos, &aimYaw, &aimPitch);

    bool bFlag2A0 = ((FieldAt<uint32_t>(pPed, 0x2A0) >> 1) & 1) != 0;
    float animBlendWeight = TaskAnim10(this) ? FieldAt<float>(TaskAnim10(this), 0x58) : 0.0f;

    if (CVehicle* pVeh = GetPedVehicle(pPed))
    {
        int32_t vehType = FieldAt<int32_t>(pVeh, 0x1354);
        int32_t ikMode = (vehType == 4 || vehType == 2) ? 8 : (bFlag2A0 ? 6 : 4);
        float pitchParam = (vehType == 4)
            ? Core::Hook::Call<float>(0x00404E50, aimPitch, Core::StaticRef<float>(0x00D6983C), Core::StaticRef<float>(0x00D8F018))
            : aimPitch;
        Core::Hook::CallMethod<void>(0x0094E4D0, AsBytes(pPed) + 0xBC0, animBlendWeight, pitchParam, ikMode);
    }

    int32_t animId = static_cast<int32_t>(dbInfo[2]);
    float minAng = *reinterpret_cast<float*>(&dbInfo[5]);
    float maxAng = *reinterpret_cast<float*>(&dbInfo[6]);
    bool bAimingReady = false;

    for (;;)
    {
        int32_t prevState = m_nState;
        switch (m_nState)
        {
        case 0:
            m_nState = 1;
            break;

        case 1:
            if (Core::Hook::CallMethod<bool>(0x008DA340, &m_animHelper, desiredGroup))
            {
                activeGroup = desiredGroup;
                m_nState = 2;
            }
            break;

        case 2:
            if (m_bAbortRequested)
            {
                m_nState = 6;
            }
            else if (Core::Hook::CallMethod<bool>(
                         0x00A98970, this, pPed, losResult, activeGroup, animId, aimYaw, minAng, maxAng, dbInfo[4], dbInfo))
            {
                if (!Core::Hook::CallMethod<void*>(0x009A9CF0, AsBytes(pPed) + 0x2B0))
                    Core::Hook::CallMethod<void>(0x009AC110, AsBytes(pPed) + 0x2B0, pPed, -1, nullptr);

                bool bSeat2 = ((dbInfo[4] & 0x20) != 0 &&
                               Core::Hook::CallMethod<int32_t>(0x009C6E40, GetPedVehicle(pPed), pPed) == 2);
                Core::Hook::CallMethod<void>(0x00A994C0, this, pPed, static_cast<uint32_t>(bSeat2));

                if (Core::Hook::Call<void*>(0x00909430, activeGroup, animId))
                {
                    bool bPlayIntro = bVehCheck ? ((dbInfo[4] & 0x4000) != 0) : ((dbInfo[4] & 0x8000) == 0);
                    if (bPlayIntro)
                    {
                        Core::Hook::CallMethod<void>(
                            0x00A28910, this, pPed, activeGroup, dbInfo[1], Core::StaticRef<float>(0x00DCB2A0), 1);
                        m_nState = 3;
                    }
                    else
                    {
                        Core::Hook::CallMethod<void>(
                            0x00A28910, this, pPed, activeGroup, animId, Core::StaticRef<float>(0x00DCB2A0), 1);
                        Core::Hook::CallMethod<bool>(
                            0x00A990A0, this, pPed, aimYaw, activeGroup, animId, minAng, maxAng, 0, 1);
                        if ((FieldAt<uint32_t>(TaskAnim10(this), 0x04) >> 4) & 1)
                            FieldAt<uint32_t>(TaskAnim10(this), 0x04) &= ~0x10u;
                        m_nState = 4;
                    }
                }
            }
            else if (m_bAbortRequested)
            {
                m_nState = 6;
            }
            break;

        case 3:
            Core::Hook::CallMethod<void>(0x00A975B0, this, animId, pPed);
            if (!TaskAnim10(this))
            {
                Core::Hook::CallMethod<void>(
                    0x00A28910, this, pPed, activeGroup, animId, Core::StaticRef<float>(0x00DCB2A0), 1);
                if ((FieldAt<uint32_t>(TaskAnim10(this), 0x04) >> 4) & 1)
                    FieldAt<uint32_t>(TaskAnim10(this), 0x04) &= ~0x10u;
                m_nState = 4;
            }
            break;

        case 4:
            FieldAt<uint32_t>(pPed, 0x2A0) |= 0x10u;
            Core::Hook::CallMethod<void>(0x00A975B0, this, animId, pPed);
            if (TaskAnim10(this) &&
                Core::Hook::CallMethod<void*>(0x009A9CF0, AsBytes(pPed) + 0x2B0) &&
                Core::Hook::CallMethod<bool>(
                    0x00A98970, this, pPed, losResult, activeGroup, animId, aimYaw, minAng, maxAng, dbInfo[4], dbInfo))
            {
                if (Core::Hook::CallMethod<bool>(0x004443C0, pPed))
                {
                    Core::Hook::CallMethod<bool>(
                        0x00A990A0, this, pPed, aimYaw, activeGroup, animId, minAng, maxAng, 0, 0);
                }
                else
                {
                    m_bCanFire = Core::Hook::CallMethod<bool>(
                        0x00A990A0, this, pPed, aimYaw, activeGroup, animId, minAng, maxAng, 0, 0) ? 1 : 0;

                    if (m_pTargetEntity &&
                        (FieldAt<uint32_t>(m_pTargetEntity, 0x28) & 0x3C0) == 0xC0 &&
                        FieldAt<int32_t>(GetPedVehicle(pPed), 0x1354) == 2)
                    {
                        Core::Hook::CallMethod<void>(
                            0x00959CC0, AsBytes(pPed) + 0xBC0, "Driveby Lookat", 0, m_pTargetEntity,
                            100, 0x4B5, 0, 0, 500, 500, 1);
                    }

                    if (m_bCanFire)
                    {
                        bAimingReady = true;
                        if (Core::Hook::CallMethod<bool>(0x00454450, pPed))
                        {
                            uint8_t* pPad = Core::Hook::CallMethod<uint8_t*>(0x009BE5D0, pPed);
                            bool bAltCtrl = (Core::StaticRef<int32_t>(0x010C7A14) == 0);
                            bool bTrigger = false;
                            if (pPad && static_cast<uint8_t>(pPad[0x28FE] ^ pPad[0x28FC]) > 0x7F)
                                bTrigger = true;
                            else if (!Core::Hook::CallMethod<bool>(0x0089DFB0, pPed) && pPad)
                            {
                                if (static_cast<uint8_t>(pPad[0x26DE] ^ pPad[0x26DC]) > 0x7F ||
                                    (bAltCtrl && static_cast<uint8_t>(pPad[0x26EE] ^ pPad[0x26EC]) > 0x7F))
                                    bTrigger = true;
                            }
                            m_bCanFire = bTrigger ? 1 : 0;
                        }
                    }
                }
            }
            else
            {
                m_bCanFire = 0;
                bool bPlayOutro = bVehCheck ? ((dbInfo[4] & 0x4000) != 0) : ((dbInfo[4] & 0x8000) == 0);
                if (bPlayOutro)
                {
                    if (!TaskAnim10(this) ||
                        Core::Hook::CallMethod<bool>(
                            0x00A990A0, this, pPed, 0.0f, activeGroup, animId, minAng, maxAng, 1, 0))
                    {
                        Core::Hook::CallMethod<void>(0x00A28750, this);
                        Core::Hook::CallMethod<void>(
                            0x00A28910, this, pPed, activeGroup, dbInfo[3], Core::StaticRef<float>(0x00DCB2A0), 1);
                        m_nState = 5;
                    }
                }
                else if (TaskAnim10(this))
                {
                    Core::Hook::CallMethod<void>(0x00A4DBC0, TaskAnim10(this), Core::StaticRef<float>(0x00D886BC));
                }
                else
                {
                    Core::Hook::CallMethod<void>(0x009ABF00, AsBytes(pPed) + 0x2B0, pPed, 0, 0);
                    m_nState = m_bAbortRequested ? 6 : 2;
                }
            }
            break;

        case 5:
            Core::Hook::CallMethod<void>(0x00A975B0, this, animId, pPed);
            if (!TaskAnim10(this))
            {
                Core::Hook::CallMethod<void>(0x009ABF00, AsBytes(pPed) + 0x2B0, pPed, 0, 0);
                m_nState = m_bAbortRequested ? 6 : 2;
            }
            break;

        case 6:
            Core::Hook::CallMethod<void>(0x009ABF00, AsBytes(pPed) + 0x2B0, pPed, 0, 0);
            Core::Hook::CallMethod<void>(0x00A28750, this);
            Core::Hook::CallMethod<void>(0x008DA340, &m_animHelper, -1);
            return true;

        default:
            break;
        }

        if (m_nState == prevState)
            break;
    }

    if (m_nState == 4 && !bAimingReady)
        FieldAt<uint32_t>(pPed, 0x2A0) |= 0x2000u;

    float phaseStart = 0.0f;
    float phaseEnd = Core::StaticRef<float>(0x00D50398);
    if (void* pAnim = TaskAnim10(this))
    {
        if (Core::Hook::CallMethod<bool>(0x00A4C8F0, pAnim, 0x10000000, &phaseStart, 0.0f, 1.0f) ||
            Core::Hook::CallMethod<bool>(0x00A4C8F0, TaskAnim10(this), 0x20000000, &phaseEnd, 0.0f, 1.0f))
        {
            if (phaseStart < Core::StaticRef<float>(0x00D529C4))
                phaseStart = 0.0f;
            float curPhase = FieldAt<float>(TaskAnim10(this), 0x4C);
            if (curPhase >= phaseStart && curPhase <= phaseEnd)
                FieldAt<uint32_t>(pPed, 0x2A0) |= 2u;
        }
    }

    Core::Hook::CallMethod<void>(0x00A97660, this, pPed, animId, dbInfo[4], prevFireFlag);
    return false;
}

bool __thiscall CTaskSimpleNewGangDriveBy::SetPedPosition_Impl(CPed* pPed)
{
    Core::Hook::CallMethod<void>(0x00A98BC0, this, pPed);
    return false;
}

// ============================================================================
// CTaskSimpleOpenDoor (ID = 317)
// ============================================================================

CTask* __thiscall CTaskSimpleOpenDoor::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A1F4D0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleOpenDoor::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleOpenDoor>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A1F470, pClone, m_pDoorObject);
}

eTaskType __thiscall CTaskSimpleOpenDoor::GetTaskType_Impl()
{
    return TASK_SIMPLE_OPEN_DOOR;
}

bool __thiscall CTaskSimpleOpenDoor::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    (void)pEvent;
    if (m_bFinished)
    {
        if (m_pAnimBlend)
        {
            Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
            Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, Core::StaticRef<float>(0x00EBE00C));
            m_pAnimBlend = nullptr;
        }
        return true;
    }

    if (priority == 2)
    {
        if (m_pAnimBlend)
        {
            Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
            Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, Core::StaticRef<float>(0x00EBE00C));
            m_pAnimBlend = nullptr;
        }
        Core::Hook::CallMethod<void>(0x008A07E0, pPed, 1);
        return true;
    }
    return false;
}

void* __thiscall CTaskSimpleOpenDoor::GetAnimBlend_Impl()
{
    return m_pAnimBlend;
}

bool __thiscall CTaskSimpleOpenDoor::ProcessPed_Impl(CPed* pPed)
{
    if ((FieldAt<uint32_t>(pPed, 0x26C) & 0x40000) || (FieldAt<uint32_t>(pPed, 0x29C) & 0x8000000))
        m_bFinished = 1;

    if (!m_pAnimBlend && !m_bFinished)
    {
        if (m_nDoorAnimId == -1)
            m_nDoorAnimId = Core::Hook::CallMethod<int32_t>(0x00A1F590, this, pPed);

        if (m_nOpenMode == 1 || m_nOpenMode == 4)
            Core::Hook::CallMethod<void>(0x00A218C0, this, pPed, m_nDoorAnimId);
        else
            m_bFinished = 1;
    }

    if (m_bFinished)
    {
        if (m_pAnimBlend)
        {
            Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
            Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, Core::StaticRef<float>(0x00EBE00C));
            m_pAnimBlend = nullptr;
        }
        return true;
    }
    return false;
}

// ============================================================================
// CTaskSimpleSetPedAsAutoDriver (ID = 827)
// ============================================================================

CTask* __thiscall CTaskSimpleSetPedAsAutoDriver::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A9D850, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleSetPedAsAutoDriver::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleSetPedAsAutoDriver>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A9D810, pClone, m_pVehicle);
}

eTaskType __thiscall CTaskSimpleSetPedAsAutoDriver::GetTaskType_Impl()
{
    return TASK_SIMPLE_SET_PED_AS_AUTO_DRIVER;
}

bool __thiscall CTaskSimpleSetPedAsAutoDriver::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    (void)pPed;
    (void)priority;
    (void)pEvent;
    return false;
}

bool __thiscall CTaskSimpleSetPedAsAutoDriver::ProcessPed_Impl(CPed* pPed)
{
    (void)pPed;
    Core::Hook::CallMethod<void>(0x009D3600, m_pVehicle, 0);
    return true;
}

// ============================================================================
// CTaskSimpleSmashCarWindow (ID = 838)
// ============================================================================

CTask* __thiscall CTaskSimpleSmashCarWindow::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A9DCF0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleSmashCarWindow::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleSmashCarWindow>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A9DCB0, pClone, static_cast<uint32_t>(m_bWindowSideFlag));
}

eTaskType __thiscall CTaskSimpleSmashCarWindow::GetTaskType_Impl()
{
    return TASK_SIMPLE_SMASH_CAR_WINDOW;
}

bool __thiscall CTaskSimpleSmashCarWindow::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    (void)pPed;
    (void)priority;
    (void)pEvent;
    Core::Hook::CallMethod<void>(0x00A28750, this);
    return true;
}

bool __thiscall CTaskSimpleSmashCarWindow::ProcessPed_Impl(CPed* pPed)
{
    CVehicle* pVeh = GetPedVehicle(pPed);
    if (!((TaskFlags(this) >> 2) & 1))
    {
        int32_t animId = 0;
        if (!Core::Hook::Call<bool>(0x00A9F5E0, pPed, static_cast<uint32_t>(m_bWindowSideFlag), &animId, &m_nWindowBoneSlot))
            return true;

        void* pModel = GetModelInfoPtr(FieldAt<int16_t>(pVeh, 0x2E));
        int32_t animGroup = Core::Hook::Call<int32_t>(
            0x008A6E40, FieldAt<int32_t>(pModel, 0xC4), &animId, pPed, pVeh, 0, 0, 0, 1);
        Core::Hook::CallMethod<void>(
            0x00A28910, this, pPed, animGroup, animId, Core::StaticRef<float>(0x00DCB2A0), 1);
    }

    void* pAnim = TaskAnim10(this);
    if (!pAnim)
        return true;

    if ((FieldAt<uint32_t>(pAnim, 0x74) & 0x40000) && pVeh)
        Core::Hook::CallMethod<void>(0x009D5DA0, pVeh, m_nWindowBoneSlot, Core::StaticRef<float>(0x00D6B9BC));

    return false;
}

// ============================================================================
// CTaskSimpleStartCar (ID = 835)
// ============================================================================

CTask* __thiscall CTaskSimpleStartCar::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A9DAB0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleStartCar::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleStartCar>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A9DA50, pClone, m_pVehicle);
}

eTaskType __thiscall CTaskSimpleStartCar::GetTaskType_Impl()
{
    return TASK_SIMPLE_START_CAR;
}

bool __thiscall CTaskSimpleStartCar::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    (void)pPed;
    if (priority != 2 && (m_nStartFlags & 2) && pEvent)
    {
        using IsUrgentFn = bool(__thiscall*)(CEvent*);
        if (!(*reinterpret_cast<IsUrgentFn**>(pEvent))[6](pEvent) && // 0x18 / 4
            VCallGetEventType(pEvent) != 0x20)
        {
            return false;
        }
    }

    if (priority != 1 && priority != 2 && !(m_nStartFlags & 4))
        return false;

    if (m_pAnimBlend)
    {
        float defDelta = Core::StaticRef<float>(0x00D886BC);
        float blendDelta = (m_nStartFlags & 0x10) ? Core::StaticRef<float>(0x00EBE678) : defDelta;
        if (priority == 2)
            blendDelta = Core::StaticRef<float>(0x00EBE00C);
        if (Core::StaticRef<int32_t>(0x010F8044) == 2 && FieldAt<float>(m_pAnimBlend, 0x3C) != defDelta)
            blendDelta = FieldAt<float>(m_pAnimBlend, 0x3C);

        if ((FieldAt<uint32_t>(m_pAnimBlend, 0x04) >> 15) & 1)
            FieldAt<uint32_t>(m_pAnimBlend, 0x04) &= ~0x8000u;

        FieldAt<uint32_t>(m_pAnimBlend, 0x04) |= 0x4000u;
        Core::Hook::CallMethod<void>(0x00A4DBC0, m_pAnimBlend, blendDelta);
        Core::Hook::CallMethod<void>(0x00A4C350, m_pAnimBlend, this);
        m_nStartFlags |= 1;
        m_pAnimBlend = nullptr;
    }
    return true;
}

float __thiscall CTaskSimpleStartCar::GetMoveBlendRatio_Impl(CPed* pPed)
{
    (void)pPed;
    return Core::StaticRef<float>(0x00EBE000);
}

void* __thiscall CTaskSimpleStartCar::GetAnimBlend_Impl()
{
    return (m_nStartFlags & 8) ? m_pAnimBlend : nullptr;
}

bool __thiscall CTaskSimpleStartCar::ProcessPed_Impl(CPed* pPed)
{
    if (!((TaskFlags(this) >> 2) & 1))
    {
        if (!m_pVehicle)
            return true;

        int32_t animId = 0x187;
        int32_t vehType = FieldAt<int32_t>(m_pVehicle, 0x1354);
        if (vehType == 1 || vehType == 4)
            FieldAt<uint8_t>(m_pVehicle, 0xF66) &= 0xFB;
        if (Core::Hook::Call<bool>(0x00462F90))
            FieldAt<uint8_t>(m_pVehicle, 0xF66) &= 0xFB;
        if (FieldAt<uint8_t>(m_pVehicle, 0xF66) & 4)
            animId = 0x188;

        void* pModel = GetModelInfoPtr(FieldAt<int16_t>(m_pVehicle, 0x2E));
        int32_t animGroup = Core::Hook::Call<int32_t>(
            0x008A6E40, FieldAt<int32_t>(pModel, 0xC4), &animId, pPed, m_pVehicle, 0, 0, 0, 1);

        if (animGroup == -1 || !Core::Hook::Call<void*>(0x00909430, animGroup, animId))
        {
            Core::Hook::CallMethod<void>(0x009D3600, m_pVehicle, 0);
            FieldAt<uint8_t>(m_pVehicle, 0xF66) &= 0xFB;
            return true;
        }

        m_nStartFlags &= 0xF7;
        m_nAnimGroupId = static_cast<int16_t>(animGroup);
        m_nAnimId = static_cast<int16_t>(animId);
    }

    if (Core::Hook::CallMethod<bool>(0x00A62850, this, pPed))
    {
        if (m_pVehicle)
            FieldAt<uint8_t>(m_pVehicle, 0xF66) &= 0xFB;
        return true;
    }

    if (!m_pAnimBlend || !m_pVehicle)
        return false;

    if (!(FieldAt<uint8_t>(m_pVehicle, 0xF64) & 0x10) &&
        (FieldAt<uint32_t>(m_pAnimBlend, 0x74) & 0x200))
    {
        FieldAt<uint8_t>(m_pVehicle, 0xF66) &= 0xFB;
        Core::Hook::CallMethod<void>(0x009D3600, m_pVehicle, 0);
    }

    if (!(FieldAt<uint8_t>(m_pVehicle, 0xF64) & 8) &&
        Core::Hook::CallMethod<float>(0x008AE610, AsBytes(m_pVehicle) + 0x1120) > 0.0f)
    {
        if ((FieldAt<uint8_t>(m_pVehicle, 0xF64) & 0x10) &&
            FieldAt<uint8_t>(m_pVehicle, 0x1344) >= 1 &&
            FieldAt<float>(m_pVehicle, 0xC84) > Core::StaticRef<float>(0x00D50398))
        {
            if (Core::Hook::Call<CPed*>(0x008788D0, 0))
            {
                CPed* pPlr = Core::Hook::Call<CPed*>(0x008788D0, 0);
                if (Core::Hook::CallMethod<int32_t>(0x004389F0, pPlr) > 1)
                    Core::Hook::CallMethod<void>(0x004483E0, pPed, "START_CAR_PANIC", 0, 0, 0, -1, 0, 0, 1.0f, 0);
            }
        }
        FieldAt<uint32_t>(m_pAnimBlend, 0x04) |= 0x40u;
    }
    else if ((FieldAt<uint32_t>(m_pAnimBlend, 0x04) >> 6) & 1)
    {
        FieldAt<uint32_t>(m_pAnimBlend, 0x04) &= ~0x40u;
    }

    if ((FieldAt<uint32_t>(m_pVehicle, 0x28) & 0x7C00) == 0xC00 ||
        FieldAt<float>(m_pVehicle, 0x10FC) <= 0.0f)
    {
        float panicProb = Core::StaticRef<float>(0x00D50964);
        CPed* pPlr = Core::Hook::Call<CPed*>(0x008788D0, 0);
        if (pPlr && Core::Hook::CallMethod<int32_t>(0x004389F0, Core::Hook::Call<CPed*>(0x008788D0, 0)) > 2)
            panicProb = Core::StaticRef<float>(0x00D50398);
        else if (Core::Hook::Call<CPed*>(0x008788D0, 0) &&
                 Core::Hook::CallMethod<int32_t>(0x004389F0, Core::Hook::Call<CPed*>(0x008788D0, 0)) == 2)
            panicProb = Core::StaticRef<float>(0x00EBE140);
        else if (Core::Hook::Call<CPed*>(0x008788D0, 0) &&
                 Core::Hook::CallMethod<int32_t>(0x004389F0, Core::Hook::Call<CPed*>(0x008788D0, 0)) == 1)
            panicProb = Core::StaticRef<float>(0x00EBE144);

        if (Core::Hook::Call<bool>(0x00CDBD10, panicProb))
            Core::Hook::CallMethod<void>(0x004483E0, pPed, "START_CAR_PANIC", 0, 0, 0, -1, 0, 0, 1.0f, 0);
    }
    return false;
}

// ============================================================================
// CTaskSimpleThrowGrenadeFromVehicle (ID = 839)
// ============================================================================

CTask* __thiscall CTaskSimpleThrowGrenadeFromVehicle::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x008DA320, &m_animHelper);
    Core::Hook::CallMethod<void>(0x00A28AE0, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleThrowGrenadeFromVehicle::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleThrowGrenadeFromVehicle>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A97930, pClone, m_nAnimGroupId, m_nAnimId);
}

eTaskType __thiscall CTaskSimpleThrowGrenadeFromVehicle::GetTaskType_Impl()
{
    return TASK_SIMPLE_THROW_GRENADE_FROM_VEHICLE;
}

bool __thiscall CTaskSimpleThrowGrenadeFromVehicle::MakeAbortable_Impl(CPed* pPed, int priority, CEvent* pEvent)
{
    (void)priority;
    (void)pEvent;
    Core::Hook::CallMethod<void>(0x008DA340, &m_animHelper, -1);
    Core::Hook::CallMethod<void>(0x009ABF00, AsBytes(pPed) + 0x2B0, pPed, 0, 0);
    Core::Hook::CallMethod<void>(0x00A28750, this);
    return true;
}

// ============================================================================
// CTaskSimpleWaitUntilPedIsOutCar (ID = 829)
// ============================================================================

CTask* __thiscall CTaskSimpleWaitUntilPedIsOutCar::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00A9D960, this);
    if (flags & 1)
        TaskPoolFree(this);
    return this;
}

CTask* __thiscall CTaskSimpleWaitUntilPedIsOutCar::Clone_Impl()
{
    auto* pClone = TaskPoolAlloc<CTaskSimpleWaitUntilPedIsOutCar>();
    if (!pClone)
        return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A9D8F0, pClone, m_pTargetPed, &m_vecFaceDir, m_nWaitFlags);
}

eTaskType __thiscall CTaskSimpleWaitUntilPedIsOutCar::GetTaskType_Impl()
{
    return TASK_SIMPLE_WAIT_UNTIL_PED_IS_OUT_CAR;
}

bool __thiscall CTaskSimpleWaitUntilPedIsOutCar::ProcessPed_Impl(CPed* pPed)
{
    if (!m_pTargetPed)
        return true;

    if (m_bNeedTurn)
    {
        m_bNeedTurn = 0;
        uint8_t standTask[0x50];
        Core::Hook::CallMethod<void>(0x00A1D730, standTask, 0, 0, 0, Core::StaticRef<float>(0x00D5829C));
        Core::Hook::CallMethod<void>(0x00A1FCC0, standTask, pPed);
        float rawAngle = Core::Hook::Call<float>(0x00A4E320, m_vecFaceDir.x, m_vecFaceDir.y, 0.0f, 0.0f);
        float normAngle = Core::Hook::Call<float>(0x00A4E400, rawAngle);
        Core::Hook::CallMethod<void>(0x0089D110, pPed, normAngle);
        Core::Hook::CallMethod<void>(0x00A1D780, standTask);
    }

    return !(FieldAt<uint8_t>(m_pTargetPed, 0x26C) & 4);
}

// ============================================================================
// Hook Registration
// ============================================================================

void InstallTasksVehicleDriveHooks()
{
    // CTaskComplexCarDriveBasic (slot[20] 0x009BCE30 skipped: unresolved ds:String2)
    Core::Hook::Install(0x009BCC70, &CTaskComplexCarDriveBasic::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x009BA860, &CTaskComplexCarDriveBasic::Clone_Impl);
    Core::Hook::Install(0x009B7580, &CTaskComplexCarDriveBasic::GetTaskType_Impl);
    Core::Hook::Install(0x009B8900, &CTaskComplexCarDriveBasic::MakeAbortable_Impl);
    Core::Hook::Install(0x009BCCA0, &CTaskComplexCarDriveBasic::CreateNextSubTask_Impl);
    Core::Hook::Install(0x009BCDF0, &CTaskComplexCarDriveBasic::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x009B8AB0, &CTaskComplexCarDriveBasic::ValidateVehicleState_Impl);

    // CTaskComplexCarSetTempAction
    Core::Hook::Install(0x009BDC20, &CTaskComplexCarSetTempAction::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x009BAB10, &CTaskComplexCarSetTempAction::Clone_Impl);
    Core::Hook::Install(0x009B7FA0, &CTaskComplexCarSetTempAction::GetTaskType_Impl);
    Core::Hook::Install(0x009BB7F0, &CTaskComplexCarSetTempAction::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x009BA200, &CTaskComplexCarSetTempAction::ControlSubTask_Impl);

    // CTaskComplexDriveFireTruck (slot[1] 0x00448870 LTCG esi; slot[18] 0x0044C0D0 missing vtable addr)
    Core::Hook::Install(0x0044C070, &CTaskComplexDriveFireTruck::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x004488A0, &CTaskComplexDriveFireTruck::GetTaskType_Impl);
    Core::Hook::Install(0x0044C180, &CTaskComplexDriveFireTruck::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x0044C270, &CTaskComplexDriveFireTruck::ControlSubTask_Impl);

    // CTaskComplexDrivePointRoute
    Core::Hook::Install(0x009BE470, &CTaskComplexDrivePointRoute::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x009BC630, &CTaskComplexDrivePointRoute::Clone_Impl);
    Core::Hook::Install(0x009BB4F0, &CTaskComplexDrivePointRoute::GetTaskType_Impl);
    Core::Hook::Install(0x009BB500, &CTaskComplexDrivePointRoute::CreateNextSubTask_Impl);
    Core::Hook::Install(0x009BB560, &CTaskComplexDrivePointRoute::CreateFirstSubTask_Impl);

    // CTaskComplexDriveToPoint
    Core::Hook::Install(0x009BDA00, &CTaskComplexDriveToPoint::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x009BAA40, &CTaskComplexDriveToPoint::Clone_Impl);
    Core::Hook::Install(0x009B7E70, &CTaskComplexDriveToPoint::GetTaskType_Impl);
    Core::Hook::Install(0x009BD4A0, &CTaskComplexDriveToPoint::CreateNextSubTask_Impl);
    Core::Hook::Install(0x009BD730, &CTaskComplexDriveToPoint::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x009BD820, &CTaskComplexDriveToPoint::ControlSubTask_Impl);
    Core::Hook::Install(0x009B7E90, &CTaskComplexDriveToPoint::SetUpCarMission_Impl);
    Core::Hook::Install(0x009BB340, &CTaskComplexDriveToPoint::CreateWalkToPointSubTask_Impl);
    Core::Hook::Install(0x009BDA30, &CTaskComplexDriveToPoint::CheckArrival_Impl);

    // CTaskComplexEnterAnyCarAsDriver (slot[19] 0x009BB5C0 missing CTaskSimpleNone vtable addr)
    Core::Hook::Install(0x009BDBC0, &CTaskComplexEnterAnyCarAsDriver::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x009BAAC0, &CTaskComplexEnterAnyCarAsDriver::Clone_Impl);
    Core::Hook::Install(0x009B7ED0, &CTaskComplexEnterAnyCarAsDriver::GetTaskType_Impl);

    // CTaskComplexGangDriveby
    Core::Hook::Install(0x00A9B820, &CTaskComplexGangDriveby::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A9A7C0, &CTaskComplexGangDriveby::Clone_Impl);
    Core::Hook::Install(0x00A96F00, &CTaskComplexGangDriveby::GetTaskType_Impl);
    Core::Hook::Install(0x00A9AAE0, &CTaskComplexGangDriveby::CreateNextSubTask_Impl);
    Core::Hook::Install(0x00A9A810, &CTaskComplexGangDriveby::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x00A98180, &CTaskComplexGangDriveby::ControlSubTask_Impl);

    // CTaskComplexGetInCarScenario (slots 21/22 shared with CTaskComplexSeatedScenario below)
    Core::Hook::Install(0x008FE460, &CTaskComplexGetInCarScenario::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x008FA100, &CTaskComplexGetInCarScenario::Clone_Impl);
    Core::Hook::Install(0x004D4E20, &CTaskComplexGetInCarScenario::GetTaskType_Impl);
    Core::Hook::Install(0x008F7040, &CTaskComplexGetInCarScenario::MakeAbortable_Impl);
    Core::Hook::Install(0x008FA130, &CTaskComplexGetInCarScenario::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x008F70A0, &CTaskComplexGetInCarScenario::ControlSubTask_Impl);

    // CTaskComplexGetOffBoat
    Core::Hook::Install(0x009BE0A0, &CTaskComplexGetOffBoat::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x009BC3B0, &CTaskComplexGetOffBoat::Clone_Impl);
    Core::Hook::Install(0x009B86F0, &CTaskComplexGetOffBoat::GetTaskType_Impl);
    Core::Hook::Install(0x009BE0D0, &CTaskComplexGetOffBoat::CreateNextSubTask_Impl);
    Core::Hook::Install(0x009BE1D0, &CTaskComplexGetOffBoat::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x009BE280, &CTaskComplexGetOffBoat::ControlSubTask_Impl);

    // CTaskComplexGoToCarDoorAndStandStill
    Core::Hook::Install(0x00AA2F70, &CTaskComplexGoToCarDoorAndStandStill::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A9F8B0, &CTaskComplexGoToCarDoorAndStandStill::Clone_Impl);
    Core::Hook::Install(0x00A9BBA0, &CTaskComplexGoToCarDoorAndStandStill::GetTaskType_Impl);
    Core::Hook::Install(0x00A9DD00, &CTaskComplexGoToCarDoorAndStandStill::MakeAbortable_Impl);
    Core::Hook::Install(0x00AA18F0, &CTaskComplexGoToCarDoorAndStandStill::CreateNextSubTask_Impl);
    Core::Hook::Install(0x00AA2180, &CTaskComplexGoToCarDoorAndStandStill::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x00AA2260, &CTaskComplexGoToCarDoorAndStandStill::ControlSubTask_Impl);

    // CTaskComplexHelicopterStrafe
    Core::Hook::Install(0x00A911F0, &CTaskComplexHelicopterStrafe::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A80670, &CTaskComplexHelicopterStrafe::Clone_Impl);
    Core::Hook::Install(0x00A78390, &CTaskComplexHelicopterStrafe::GetTaskType_Impl);
    Core::Hook::Install(0x00A8C660, &CTaskComplexHelicopterStrafe::CreateNextSubTask_Impl);
    Core::Hook::Install(0x00A8C510, &CTaskComplexHelicopterStrafe::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x00A8C890, &CTaskComplexHelicopterStrafe::ControlSubTask_Impl);

    // CTaskComplexLeaveCarAndWander (slot[19] 0x009BC8F0 skipped: retn ?)
    Core::Hook::Install(0x009BC840, &CTaskComplexLeaveCarAndWander::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x009BA7C0, &CTaskComplexLeaveCarAndWander::Clone_Impl);
    Core::Hook::Install(0x009B7370, &CTaskComplexLeaveCarAndWander::GetTaskType_Impl);
    Core::Hook::Install(0x009BC870, &CTaskComplexLeaveCarAndWander::CreateNextSubTask_Impl);

    // CTaskComplexMedicDriver (slots 1/19/20 skipped: LTCG custom-register callees)
    Core::Hook::Install(0x00449BF0, &CTaskComplexMedicDriver::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x004487F0, &CTaskComplexMedicDriver::GetTaskType_Impl);
    Core::Hook::Install(0x00449DA0, &CTaskComplexMedicDriver::CreateNextSubTask_Impl);

    // CTaskComplexPickUpAndCarryObject (slot[20] 0x00CB9B50 missing CEventNewTask vtable addr)
    Core::Hook::Install(0x00CB9B20, &CTaskComplexPickUpAndCarryObject::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00CB9A60, &CTaskComplexPickUpAndCarryObject::Clone_Impl);
    Core::Hook::Install(0x00CB8B30, &CTaskComplexPickUpAndCarryObject::GetTaskType_Impl);
    Core::Hook::Install(0x00CB9D80, &CTaskComplexPickUpAndCarryObject::CreateNextSubTask_Impl);
    Core::Hook::Install(0x00CB9D10, &CTaskComplexPickUpAndCarryObject::CreateFirstSubTask_Impl);

    // CTaskComplexPlayerDrive
    Core::Hook::Install(0x009BDC50, &CTaskComplexPlayerDrive::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x009BA990, &CTaskComplexPlayerDrive::Clone_Impl);
    Core::Hook::Install(0x009B8190, &CTaskComplexPlayerDrive::GetTaskType_Impl);
    Core::Hook::Install(0x009BA250, &CTaskComplexPlayerDrive::MakeAbortable_Impl);
    Core::Hook::Install(0x009BB820, &CTaskComplexPlayerDrive::CreateNextSubTask_Impl);
    Core::Hook::Install(0x009BB8A0, &CTaskComplexPlayerDrive::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x009BB8E0, &CTaskComplexPlayerDrive::ControlSubTask_Impl);

    // CTaskComplexPlayerPlaceCarBomb
    Core::Hook::Install(0x009B5980, &CTaskComplexPlayerPlaceCarBomb::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x009B14B0, &CTaskComplexPlayerPlaceCarBomb::Clone_Impl);
    Core::Hook::Install(0x004C9AA0, &CTaskComplexPlayerPlaceCarBomb::GetTaskType_Impl);
    Core::Hook::Install(0x009B10B0, &CTaskComplexPlayerPlaceCarBomb::MakeAbortable_Impl);
    Core::Hook::Install(0x009B3320, &CTaskComplexPlayerPlaceCarBomb::CreateNextSubTask_Impl);
    Core::Hook::Install(0x009B3210, &CTaskComplexPlayerPlaceCarBomb::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x009B1100, &CTaskComplexPlayerPlaceCarBomb::ControlSubTask_Impl);

    // CTaskComplexScreamInCarThenLeave (slot[5] 0x009BA1C0 also shared by ShuffleBetweenSeats)
    Core::Hook::Install(0x009BCAE0, &CTaskComplexScreamInCarThenLeave::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x009BA830, &CTaskComplexScreamInCarThenLeave::Clone_Impl);
    Core::Hook::Install(0x009B74B0, &CTaskComplexScreamInCarThenLeave::GetTaskType_Impl);
    Core::Hook::Install(0x009BA1C0, &CTaskComplexScreamInCarThenLeave::MakeAbortable_Impl);
    Core::Hook::Install(0x009BCB10, &CTaskComplexScreamInCarThenLeave::CreateNextSubTask_Impl);
    Core::Hook::Install(0x009BCB60, &CTaskComplexScreamInCarThenLeave::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x009BCBA0, &CTaskComplexScreamInCarThenLeave::ControlSubTask_Impl);

    // CTaskComplexSearchForPedInCar
    Core::Hook::Install(0x00456B90, &CTaskComplexSearchForPedInCar::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00454690, &CTaskComplexSearchForPedInCar::Clone_Impl);
    Core::Hook::Install(0x00454700, &CTaskComplexSearchForPedInCar::GetTaskType_Impl);
    Core::Hook::Install(0x00456E70, &CTaskComplexSearchForPedInCar::CreateNextSubTask_Impl);
    Core::Hook::Install(0x00456BD0, &CTaskComplexSearchForPedInCar::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x00457080, &CTaskComplexSearchForPedInCar::ControlSubTask_Impl);

    // CTaskComplexSeatedScenario
    Core::Hook::Install(0x008FE400, &CTaskComplexSeatedScenario::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x008F9BF0, &CTaskComplexSeatedScenario::Clone_Impl);
    Core::Hook::Install(0x004D49C0, &CTaskComplexSeatedScenario::GetTaskType_Impl);
    Core::Hook::Install(0x008F6C30, &CTaskComplexSeatedScenario::MakeAbortable_Impl);
    Core::Hook::Install(0x008F5750, &CTaskComplexSeatedScenario::GetMoveBlendRatio_Impl);
    Core::Hook::Install(0x008F9C40, &CTaskComplexSeatedScenario::CreateTaskInfo_Impl);
    Core::Hook::Install(0x008F9F90, &CTaskComplexSeatedScenario::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x008F6C90, &CTaskComplexSeatedScenario::ControlSubTask_Impl);
    Core::Hook::Install(0x008F52D0, &CTaskComplexSeatedScenario::GetScenarioAnim_Impl);
    Core::Hook::Install(0x008F5340, &CTaskComplexSeatedScenario::GetScenarioProp_Impl);
    Core::Hook::Install(0x008F6C10, &CTaskComplexSeatedScenario::IsPlayingScenarioAnim_Impl);

    // CTaskComplexShuffleBetweenSeats
    Core::Hook::Install(0x009BDBF0, &CTaskComplexShuffleBetweenSeats::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x009BAAE0, &CTaskComplexShuffleBetweenSeats::Clone_Impl);
    Core::Hook::Install(0x009B7F20, &CTaskComplexShuffleBetweenSeats::GetTaskType_Impl);
    Core::Hook::Install(0x009BB740, &CTaskComplexShuffleBetweenSeats::CreateFirstSubTask_Impl);

    // CTaskComplexStealCar
    Core::Hook::Install(0x009BC670, &CTaskComplexStealCar::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x009BA790, &CTaskComplexStealCar::Clone_Impl);
    Core::Hook::Install(0x009B72E0, &CTaskComplexStealCar::GetTaskType_Impl);
    Core::Hook::Install(0x009BC6A0, &CTaskComplexStealCar::CreateNextSubTask_Impl);
    Core::Hook::Install(0x009BC770, &CTaskComplexStealCar::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x009BC7B0, &CTaskComplexStealCar::ControlSubTask_Impl);

    // CTaskComplexUseAttractor
    Core::Hook::Install(0x00A25FD0, &CTaskComplexUseAttractor::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A21CD0, &CTaskComplexUseAttractor::Clone_Impl);
    Core::Hook::Install(0x004D1CD0, &CTaskComplexUseAttractor::GetTaskType_Impl);
    Core::Hook::Install(0x00A1E390, &CTaskComplexUseAttractor::CreateNextSubTask_Impl);
    Core::Hook::Install(0x00A23670, &CTaskComplexUseAttractor::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x00A20E20, &CTaskComplexUseAttractor::ControlSubTask_Impl);

    // CTaskComplexWaitForSeatToBeFree
    Core::Hook::Install(0x008FE550, &CTaskComplexWaitForSeatToBeFree::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x008F7FC0, &CTaskComplexWaitForSeatToBeFree::Clone_Impl);
    Core::Hook::Install(0x004D4C10, &CTaskComplexWaitForSeatToBeFree::GetTaskType_Impl);
    Core::Hook::Install(0x008FB4A0, &CTaskComplexWaitForSeatToBeFree::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x008F77D0, &CTaskComplexWaitForSeatToBeFree::ControlSubTask_Impl);
    Core::Hook::Install(0x008F5910, &CTaskComplexWaitForSeatToBeFree::IsSeatFree_Impl);

    // CTaskComplexWalkRoundCarWhileWandering
    Core::Hook::Install(0x00AAC6A0, &CTaskComplexWalkRoundCarWhileWandering::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00AAB7B0, &CTaskComplexWalkRoundCarWhileWandering::Clone_Impl);
    Core::Hook::Install(0x00AAAB30, &CTaskComplexWalkRoundCarWhileWandering::GetTaskType_Impl);
    Core::Hook::Install(0x00CFAEE0, &CTaskComplexWalkRoundCarWhileWandering::IsWanderTask_Impl);
    // 0x00454350 already installed in TasksCombatArrest.cpp
    Core::Hook::Install(0x00AAC710, &CTaskComplexWalkRoundCarWhileWandering::CreateNextSubTask_Impl);
    Core::Hook::Install(0x00AAC6D0, &CTaskComplexWalkRoundCarWhileWandering::CreateFirstSubTask_Impl);
    Core::Hook::Install(0x00AAC260, &CTaskComplexWalkRoundCarWhileWandering::ControlSubTask_Impl);

    // CTaskSimpleCarAlign (slot[5] 0x00A9BFE0 also shared by OpenLockedDoorFromOutside)
    Core::Hook::Install(0x00AA2BE0, &CTaskSimpleCarAlign::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A9F900, &CTaskSimpleCarAlign::Clone_Impl);
    Core::Hook::Install(0x00A9BF70, &CTaskSimpleCarAlign::GetTaskType_Impl);
    Core::Hook::Install(0x00A9BFE0, &CTaskSimpleCarAlign::MakeAbortable_Impl);
    Core::Hook::Install(0x00AA0000, &CTaskSimpleCarAlign::ProcessPed_Impl);

    // CTaskSimpleCarCloseDoorFromInside
    Core::Hook::Install(0x00AA2C70, &CTaskSimpleCarCloseDoorFromInside::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A9F990, &CTaskSimpleCarCloseDoorFromInside::Clone_Impl);
    Core::Hook::Install(0x00A9C3D0, &CTaskSimpleCarCloseDoorFromInside::GetTaskType_Impl);
    Core::Hook::Install(0x00A9C440, &CTaskSimpleCarCloseDoorFromInside::MakeAbortable_Impl);
    Core::Hook::Install(0x00AA02C0, &CTaskSimpleCarCloseDoorFromInside::ProcessPed_Impl);

    // CTaskSimpleCarCloseDoorFromOutside
    Core::Hook::Install(0x00AA2CA0, &CTaskSimpleCarCloseDoorFromOutside::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A9F9C0, &CTaskSimpleCarCloseDoorFromOutside::Clone_Impl);
    Core::Hook::Install(0x00A9C5B0, &CTaskSimpleCarCloseDoorFromOutside::GetTaskType_Impl);
    Core::Hook::Install(0x00A9C610, &CTaskSimpleCarCloseDoorFromOutside::MakeAbortable_Impl);
    Core::Hook::Install(0x00AA03D0, &CTaskSimpleCarCloseDoorFromOutside::ProcessPed_Impl);

    // CTaskSimpleCarGetIn
    Core::Hook::Install(0x00AA2CD0, &CTaskSimpleCarGetIn::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A9F9F0, &CTaskSimpleCarGetIn::Clone_Impl);
    Core::Hook::Install(0x00A9C970, &CTaskSimpleCarGetIn::GetTaskType_Impl);
    Core::Hook::Install(0x00A9C9E0, &CTaskSimpleCarGetIn::MakeAbortable_Impl);
    Core::Hook::Install(0x00AA04A0, &CTaskSimpleCarGetIn::ProcessPed_Impl);

    // CTaskSimpleCarGetOut
    Core::Hook::Install(0x00AA2D60, &CTaskSimpleCarGetOut::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A9FAA0, &CTaskSimpleCarGetOut::Clone_Impl);
    Core::Hook::Install(0x00A9CC30, &CTaskSimpleCarGetOut::GetTaskType_Impl);
    Core::Hook::Install(0x00A9CCA0, &CTaskSimpleCarGetOut::MakeAbortable_Impl);
    Core::Hook::Install(0x00AA0B70, &CTaskSimpleCarGetOut::ProcessPed_Impl);

    // CTaskSimpleCarJumpOut (slot[17] 0x00AA0DA0 skipped: unresolved offset symbol)
    Core::Hook::Install(0x00AA2D90, &CTaskSimpleCarJumpOut::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A9FAE0, &CTaskSimpleCarJumpOut::Clone_Impl);
    Core::Hook::Install(0x00A9CE90, &CTaskSimpleCarJumpOut::GetTaskType_Impl);
    Core::Hook::Install(0x00A9CEE0, &CTaskSimpleCarJumpOut::MakeAbortable_Impl);
    Core::Hook::Install(0x00919B60, &CTaskSimpleCarJumpOut::SetPedPosition_Impl);

    // CTaskSimpleCarOpenDoorFromOutside
    Core::Hook::Install(0x00AA2C10, &CTaskSimpleCarOpenDoorFromOutside::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A9F930, &CTaskSimpleCarOpenDoorFromOutside::Clone_Impl);
    Core::Hook::Install(0x00A9C0D0, &CTaskSimpleCarOpenDoorFromOutside::GetTaskType_Impl);
    Core::Hook::Install(0x00A9C150, &CTaskSimpleCarOpenDoorFromOutside::MakeAbortable_Impl);
    Core::Hook::Install(0x00AA0140, &CTaskSimpleCarOpenDoorFromOutside::ProcessPed_Impl);

    // CTaskSimpleCarOpenLockedDoorFromOutside
    Core::Hook::Install(0x00AA2C40, &CTaskSimpleCarOpenLockedDoorFromOutside::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A9F960, &CTaskSimpleCarOpenLockedDoorFromOutside::Clone_Impl);
    Core::Hook::Install(0x00A9C310, &CTaskSimpleCarOpenLockedDoorFromOutside::GetTaskType_Impl);
    Core::Hook::Install(0x00AA0240, &CTaskSimpleCarOpenLockedDoorFromOutside::ProcessPed_Impl);

    // CTaskSimpleCarShuffle
    Core::Hook::Install(0x00AA2D00, &CTaskSimpleCarShuffle::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A9FA30, &CTaskSimpleCarShuffle::Clone_Impl);
    Core::Hook::Install(0x00A9CA90, &CTaskSimpleCarShuffle::GetTaskType_Impl);
    Core::Hook::Install(0x00A9CB00, &CTaskSimpleCarShuffle::MakeAbortable_Impl);
    Core::Hook::Install(0x00AA0630, &CTaskSimpleCarShuffle::ProcessPed_Impl);

    // CTaskSimpleCarSlowBeDraggedOut
    Core::Hook::Install(0x00AA2E20, &CTaskSimpleCarSlowBeDraggedOut::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A9FB90, &CTaskSimpleCarSlowBeDraggedOut::Clone_Impl);
    Core::Hook::Install(0x00A9D5C0, &CTaskSimpleCarSlowBeDraggedOut::GetTaskType_Impl);
    Core::Hook::Install(0x00A9D620, &CTaskSimpleCarSlowBeDraggedOut::MakeAbortable_Impl);
    Core::Hook::Install(0x00AA1440, &CTaskSimpleCarSlowBeDraggedOut::ProcessPed_Impl);

    // CTaskSimpleCarSlowDragPedOut
    Core::Hook::Install(0x00AA2DF0, &CTaskSimpleCarSlowDragPedOut::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A9FB60, &CTaskSimpleCarSlowDragPedOut::Clone_Impl);
    Core::Hook::Install(0x00A9D0A0, &CTaskSimpleCarSlowDragPedOut::GetTaskType_Impl);
    Core::Hook::Install(0x00A9D110, &CTaskSimpleCarSlowDragPedOut::MakeAbortable_Impl);
    Core::Hook::Install(0x00AA13E0, &CTaskSimpleCarSlowDragPedOut::ProcessPed_Impl);

    // CTaskSimpleCreateCarAndGetIn
    Core::Hook::Install(0x00AA2E80, &CTaskSimpleCreateCarAndGetIn::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A9FBF0, &CTaskSimpleCreateCarAndGetIn::Clone_Impl);
    Core::Hook::Install(0x00A9D8E0, &CTaskSimpleCreateCarAndGetIn::GetTaskType_Impl);
    Core::Hook::Install(0x00AA1640, &CTaskSimpleCreateCarAndGetIn::ProcessPed_Impl);

    // CTaskSimpleNMJumpRollFromRoadVehicle (slot[5] retn ?; slot[13] missing RTTI/offset symbols)
    Core::Hook::Install(0x00C66AA0, &CTaskSimpleNMJumpRollFromRoadVehicle::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00C65620, &CTaskSimpleNMJumpRollFromRoadVehicle::Clone_Impl);
    Core::Hook::Install(0x00C5CCF0, &CTaskSimpleNMJumpRollFromRoadVehicle::GetTaskType_Impl);
    Core::Hook::Install(0x00C5E870, &CTaskSimpleNMJumpRollFromRoadVehicle::ProcessPed_Impl);

    // CTaskSimpleNewGangDriveBy
    Core::Hook::Install(0x00A9B850, &CTaskSimpleNewGangDriveBy::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A99EB0, &CTaskSimpleNewGangDriveBy::Clone_Impl);
    Core::Hook::Install(0x00A971A0, &CTaskSimpleNewGangDriveBy::GetTaskType_Impl);
    Core::Hook::Install(0x00A971B0, &CTaskSimpleNewGangDriveBy::MakeAbortable_Impl);
    Core::Hook::Install(0x00A9AC30, &CTaskSimpleNewGangDriveBy::ProcessPed_Impl);
    Core::Hook::Install(0x00A99460, &CTaskSimpleNewGangDriveBy::SetPedPosition_Impl);

    // CTaskSimpleOpenDoor
    Core::Hook::Install(0x00A26920, &CTaskSimpleOpenDoor::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A21EB0, &CTaskSimpleOpenDoor::Clone_Impl);
    Core::Hook::Install(0x00A1F4C0, &CTaskSimpleOpenDoor::GetTaskType_Impl);
    Core::Hook::Install(0x00A1F510, &CTaskSimpleOpenDoor::MakeAbortable_Impl);
    Core::Hook::Install(0x00CF7480, &CTaskSimpleOpenDoor::GetAnimBlend_Impl);
    Core::Hook::Install(0x00A24E20, &CTaskSimpleOpenDoor::ProcessPed_Impl);

    // CTaskSimpleSetPedAsAutoDriver
    Core::Hook::Install(0x00AA2E50, &CTaskSimpleSetPedAsAutoDriver::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A9FBC0, &CTaskSimpleSetPedAsAutoDriver::Clone_Impl);
    Core::Hook::Install(0x00A9D840, &CTaskSimpleSetPedAsAutoDriver::GetTaskType_Impl);
    // 0x00A6DD70 already installed in TasksCombatArrest.cpp
    Core::Hook::Install(0x00A9D880, &CTaskSimpleSetPedAsAutoDriver::ProcessPed_Impl);

    // CTaskSimpleSmashCarWindow
    Core::Hook::Install(0x00AA2F40, &CTaskSimpleSmashCarWindow::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A9FCB0, &CTaskSimpleSmashCarWindow::Clone_Impl);
    Core::Hook::Install(0x00A9DCE0, &CTaskSimpleSmashCarWindow::GetTaskType_Impl);
    // 0x00A787C0 already installed in TasksCombatArrest.cpp
    Core::Hook::Install(0x00A9F800, &CTaskSimpleSmashCarWindow::ProcessPed_Impl);

    // CTaskSimpleStartCar
    Core::Hook::Install(0x00AA2EE0, &CTaskSimpleStartCar::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A9FC50, &CTaskSimpleStartCar::Clone_Impl);
    Core::Hook::Install(0x00A9DAA0, &CTaskSimpleStartCar::GetTaskType_Impl);
    // 0x00A62750 called directly by TasksSimple.cpp (CTaskSimpleSlideToCoord::MakeAbortable_Impl)
    Core::Hook::Install(0x00448430, &CTaskSimpleStartCar::GetMoveBlendRatio_Impl);
    Core::Hook::Install(0x00448440, &CTaskSimpleStartCar::GetAnimBlend_Impl);
    Core::Hook::Install(0x00A9F300, &CTaskSimpleStartCar::ProcessPed_Impl);

    // CTaskSimpleThrowGrenadeFromVehicle (slot[17] 0x00A99670 skipped: unresolved ds:String2)
    Core::Hook::Install(0x00A9B440, &CTaskSimpleThrowGrenadeFromVehicle::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A99EF0, &CTaskSimpleThrowGrenadeFromVehicle::Clone_Impl);
    Core::Hook::Install(0x00A97980, &CTaskSimpleThrowGrenadeFromVehicle::GetTaskType_Impl);
    Core::Hook::Install(0x00A97990, &CTaskSimpleThrowGrenadeFromVehicle::MakeAbortable_Impl);

    // CTaskSimpleWaitUntilPedIsOutCar
    Core::Hook::Install(0x00AA2EB0, &CTaskSimpleWaitUntilPedIsOutCar::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00A9FC20, &CTaskSimpleWaitUntilPedIsOutCar::Clone_Impl);
    Core::Hook::Install(0x00A9D950, &CTaskSimpleWaitUntilPedIsOutCar::GetTaskType_Impl);
    Core::Hook::Install(0x00A9D9A0, &CTaskSimpleWaitUntilPedIsOutCar::ProcessPed_Impl);
}
