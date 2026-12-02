#include "StdInc.h"
#include "Game/TasksCombatArrest.h"
#include "Core/Hook.h"
#include <cmath>
#include <cstdint>

namespace {

using Core::Hook::Call;
using Core::Hook::CallMethod;
using Core::Hook::CallStdcall;
using Core::StaticRef;

template <typename T>
inline T& Field(void* base, std::uintptr_t off) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(base) + off);
}

template <typename T>
inline const T& Field(const void* base, std::uintptr_t off) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const uint8_t*>(base) + off);
}

inline void* PtrAt(void* base, std::uintptr_t off) {
    return reinterpret_cast<uint8_t*>(base) + off;
}

inline const float& RFloat(std::uintptr_t addr) { return StaticRef<const float>(addr); }
inline const double& RDouble(std::uintptr_t addr) { return StaticRef<const double>(addr); }
inline uint32_t GameTimeMs() { return StaticRef<uint32_t>(0x011DDE74); }
inline float GameTimeStep() { return StaticRef<float>(0x011DDE7C); }
inline int32_t NetworkMode() { return StaticRef<int32_t>(0x010F8044); }
inline void* ModelInfoAt(int16_t idx) { return (&StaticRef<void*>(0x015F73B0))[idx]; }

inline CTaskVec4* EntityPosPtr(void* pEntity) {
    void* pMat = Field<void*>(pEntity, 0x20);
    return pMat ? reinterpret_cast<CTaskVec4*>(PtrAt(pMat, 0x30))
                : reinterpret_cast<CTaskVec4*>(PtrAt(pEntity, 0x10));
}

inline CTaskVec4* MatrixPosPtr(void* pEntity) {
    return reinterpret_cast<CTaskVec4*>(PtrAt(Field<void*>(pEntity, 0x20), 0x30));
}

inline CTaskVec4* MatrixForwardPtr(void* pEntity) {
    return reinterpret_cast<CTaskVec4*>(PtrAt(Field<void*>(pEntity, 0x20), 0x10));
}

inline void RegisterRef(void* pEntity, void* ppRef) {
    CallMethod<void>(0x009E6550, pEntity, ppRef);
}

inline void CleanUpRef(void* pEntity, void* ppRef) {
    CallMethod<void>(0x009E6580, pEntity, ppRef);
}

inline int32_t GetTaskTypeVirt(void* pTask) {
    auto fn = reinterpret_cast<int32_t(__thiscall*)(void*)>((*reinterpret_cast<void***>(pTask))[3]);
    return fn(pTask);
}

inline bool MakeAbortableVirt(void* pTask, CPed* pPed, int32_t priority, const CEvent* pEvent) {
    auto fn = reinterpret_cast<bool(__thiscall*)(void*, CPed*, int32_t, const CEvent*)>((*reinterpret_cast<void***>(pTask))[5]);
    return fn(pTask, pPed, priority, pEvent);
}

inline bool AbortTaskFlagged(void* pTask, CPed* pPed, int32_t priority, const CEvent* pEvent = nullptr) {
    if (Field<uint8_t>(pTask, 0x0C) & 1) return true;
    if (!MakeAbortableVirt(pTask, pPed, priority, pEvent)) return false;
    Field<uint32_t>(pTask, 0x0C) |= 2u;
    return true;
}

inline CTask* CreateNextSubTaskVirt(void* pTask, CPed* pPed) {
    auto fn = reinterpret_cast<CTask*(__thiscall*)(void*, CPed*)>((*reinterpret_cast<void***>(pTask))[18]);
    return fn(pTask, pPed);
}

inline CTask* CreateFirstSubTaskVirt(void* pTask, CPed* pPed) {
    auto fn = reinterpret_cast<CTask*(__thiscall*)(void*, CPed*)>((*reinterpret_cast<void***>(pTask))[19]);
    return fn(pTask, pPed);
}

inline CTask* FindParentByTypeVirt(void* pTask, int32_t taskType) {
    auto fn = reinterpret_cast<CTask*(__thiscall*)(void*, int32_t)>((*reinterpret_cast<void***>(pTask))[16]);
    return fn(pTask, taskType);
}

inline CTask* FindSubTaskByTypeVirt(void* pTask, int32_t taskType) {
    auto fn = reinterpret_cast<CTask*(__thiscall*)(void*, int32_t)>((*reinterpret_cast<void***>(pTask))[15]);
    return fn(pTask, taskType);
}

inline bool IsPedPlayerVirt(void* pPed) {
    auto fn = reinterpret_cast<bool(__thiscall*)(void*)>((*reinterpret_cast<void***>(pPed))[0x128 / 4]);
    return fn(pPed);
}

inline void GetVelocityVirt(void* pEntity, CTaskVec4* pOut) {
    auto fn = reinterpret_cast<void(__thiscall*)(void*, CTaskVec4*)>((*reinterpret_cast<void***>(pEntity))[0xEC / 4]);
    fn(pEntity, pOut);
}

inline int32_t GetEventTypeVirt(const void* pEvent) {
    auto fn = reinterpret_cast<int32_t(__thiscall*)(const void*)>((*reinterpret_cast<void* const* const*>(pEvent))[1]);
    return fn(pEvent);
}

inline bool EventVirt18(const void* pEvent) {
    auto fn = reinterpret_cast<bool(__thiscall*)(const void*)>((*reinterpret_cast<void* const* const*>(pEvent))[0x18 / 4]);
    return fn(pEvent);
}

inline CEntity* EventGetSourceEntityVirt(const void* pEvent) {
    auto fn = reinterpret_cast<CEntity*(__thiscall*)(const void*)>((*reinterpret_cast<void* const* const*>(pEvent))[0x34 / 4]);
    return fn(pEvent);
}

inline bool IsPedInVeh(const void* pPed) { return (Field<uint8_t>(pPed, 0x26C) & 4) != 0; }
inline CVehicle* GetPedVeh(void* pPed) { return Field<CVehicle*>(pPed, 0xB40); }
inline void* GetPedIntel(void* pPed) { return Field<void*>(pPed, 0x224); }
inline void* GetPedWeaponObj(void* pPed) { return CallMethod<void*>(0x009A9CF0, PtrAt(pPed, 0x2B0)); }
inline void* GetWeaponInfo(int32_t weaponType) { return Call<void*>(0x00924E80, weaponType); }
inline bool IsEntityPed(const void* pEnt) { return (Field<uint32_t>(pEnt, 0x28) & 0x3C0u) == 0xC0u; }
inline bool IsEntityVeh(const void* pEnt) { return (Field<uint32_t>(pEnt, 0x28) & 0x3C0u) == 0x80u; }

inline bool HasPriorityTaskNode(void* pPed, int32_t targetTaskType) {
    void* pIntel = GetPedIntel(pPed);
    void* pNode = Field<void*>(pIntel, 0x2E0);
    if (!pNode) return false;
    uint32_t prevPrio = (Field<uint32_t>(pNode, 0x08) >> 1) & 7u;
    while (pNode) {
        uint32_t prio = (Field<uint32_t>(pNode, 0x08) >> 1) & 7u;
        if (prevPrio < prio) return false;
        if (Field<int32_t>(pNode, 0x04) == targetTaskType) return true;
        prevPrio = prio;
        pNode = Field<void*>(pNode, 0x0C);
    }
    return false;
}

inline void* GetOrCreateDecisionMakerMgr() {
    void*& pMgr = StaticRef<void*>(0x016C3454);
    if (!pMgr) {
        void* pMem = Call<void*>(0x004011D0, 0x20020);
        pMgr = pMem ? CallMethod<void*>(0x00804720, pMem) : nullptr;
    }
    return pMgr;
}

inline CTask* CreateDoNothingTask(int32_t nTimeMs) {
    void* pMem = TaskPoolAllocRaw();
    if (!pMem) return nullptr;
    CTask* pTask = CallMethod<CTask*>(0x00448570, pMem, 0, 0);
    if (pTask && nTimeMs != 0) Field<int32_t>(pTask, 0x14) = nTimeMs;
    return pTask;
}

inline float DistSq3(const CTaskVec4& a, const CTaskVec4& b) {
    float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

inline float DistSq2(const CTaskVec4& a, const CTaskVec4& b) {
    float dx = a.x - b.x, dy = a.y - b.y;
    return dx * dx + dy * dy;
}

inline float RandRangeF(float lo, float hi) { return Call<float>(0x00438960, lo, hi); }
inline int32_t RandRangeI(int32_t lo, int32_t hi) { return Call<int32_t>(0x00401950, lo, hi); }

inline void SayAmbientSpeech(CPed* pPed, const char* name, uint32_t a2 = 0, uint32_t a3 = 0, uint32_t a4 = 0, int32_t a5 = -1, uint32_t a6 = 0, uint32_t a7 = 0, float a8 = 1.0f, uint32_t a9 = 0) {
    CallMethod<bool>(0x004483E0, pPed, name, a2, a3, a4, a5, a6, a7, a8, a9);
}

inline void RequestLookAt(CPed* pPed, const char* tag, void* pTarget) {
    CallMethod<void>(0x00959CC0, PtrAt(pPed, 0xBC0), tag, 0, pTarget, 100, 0x4B5, 0, 0, 500, 500, 1);
}

// Custom LTCG helper for sub_454BD0 (ECX=this, EAX=taskType, [esp+4]=pPed, retn 4)
static uintptr_t s_fn454BD0 = 0;
static __declspec(naked) CTask* __fastcall CallArrestCreateSubTask_454BD0(void* /*pSelf*/, int32_t /*taskType*/, CPed* /*pPed*/) {
    __asm {
        mov eax, edx
        jmp dword ptr [s_fn454BD0]
    }
}

} // namespace

// ============================================================================
// CTaskComplexArrestPed
// ============================================================================

CTaskComplexArrestPed* CTaskComplexArrestPed::ScalarDeletingDtor_Impl(uint8_t flags) {
    *reinterpret_cast<std::uintptr_t*>(this) = 0x00E9F48C;
    if (m_pTargetPed) CleanUpRef(m_pTargetPed, &m_pTargetPed);
    CallMethod<void>(0x00A28B00, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexArrestPed::Clone_Impl() {
    auto* pClone = static_cast<CTaskComplexArrestPed*>(TaskPoolAllocRaw());
    if (!pClone) return nullptr;
    CallMethod<void>(0x00A28AF0, pClone);
    *reinterpret_cast<std::uintptr_t*>(pClone) = 0x00E9F48C;
    pClone->m_pTargetPed = m_pTargetPed;
    pClone->m_pLockedVehicle = nullptr;
    if (m_pTargetPed) RegisterRef(m_pTargetPed, &pClone->m_pTargetPed);
    return pClone;
}

eTaskType CTaskComplexArrestPed::GetTaskType_Impl() { return TASK_COMPLEX_ARREST_PED; }

void CTaskComplexArrestPed::CleanupPedState_Impl(CPed* pPed) {
    void* pSub = Field<void*>(pPed, 0x22C);
    Field<uint8_t>(pSub, 0x10) = 0;
}

CTask* CTaskComplexArrestPed::CreateNextSubTask_Impl(CPed* pPed) {
    if (!m_pTargetPed) return nullptr;
    if (Field<int32_t>(m_pTargetPed, 0xA80) == 1) {
        if (GetTaskTypeVirt(m_pSubTask) != 0x44C) {
            if (GetTaskTypeVirt(m_pSubTask) == 0x11D) {
                void* pMainMove = Field<void*>(m_pSubTask, 0x14);
                if (pMainMove && GetTaskTypeVirt(pMainMove) == 0x38B) {
                    void* pRunning = CallMethod<void*>(0x00A1D940, m_pSubTask, pPed);
                    if (pRunning && (Field<uint8_t>(pRunning, 0x78) & 2))
                        return CallArrestCreateSubTask_454BD0(this, 0x44C, pPed);
                    return CallArrestCreateSubTask_454BD0(this, 0x38B, pPed);
                }
            }
            return CallArrestCreateSubTask_454BD0(this, 0x38B, pPed);
        }
    }

    auto createCombatTask = [&]() -> CTask* {
        void* pMem = TaskPoolAllocRaw();
        return pMem ? CallMethod<CTask*>(0x00A74C30, pMem, m_pTargetPed, 0.0f) : nullptr;
    };

    int32_t subType = GetTaskTypeVirt(m_pSubTask);
    if (subType == 0x33D || subType == 0x2BF) return createCombatTask();
    if (subType == 0x11D) {
        return (CallMethod<int32_t>(0x004486A0, m_pSubTask) == 0x38B) ? createCombatTask() : nullptr;
    }
    if (subType == 0x2D8 || subType == 0x2DE) {
        CVehicle* pVeh = GetPedVeh(m_pTargetPed);
        if (pVeh && !CallMethod<bool>(0x009CA650, pVeh, pPed))
            m_pLockedVehicle = GetPedVeh(m_pTargetPed);
        if (Field<uint8_t>(m_pTargetPed, 0x211) != 0)
            return CallArrestCreateSubTask_454BD0(this, 0x44C, pPed);
        if (!IsPedInVeh(m_pTargetPed)) return createCombatTask();
        if (!CallMethod<bool>(0x00426910, PtrAt(GetPedIntel(m_pTargetPed), 0x2E0), 0x2E2, 0))
            return CallArrestCreateSubTask_454BD0(this, 0x44C, pPed);
        return createCombatTask();
    }
    if (subType == 0x3EB || subType == 0x44C) return nullptr;
    if (subType == 0x76C) {
        if (Field<uint8_t>(m_pTargetPed, 0x212) == 0) return createCombatTask();
        return CallArrestCreateSubTask_454BD0(this, 0x44C, pPed);
    }
    return nullptr;
}

CTask* CTaskComplexArrestPed::CreateFirstSubTask_Impl(CPed* pPed) {
    if (!m_pTargetPed) return nullptr;
    m_bRestartSubTask = 0;
    if (!IsPedInVeh(m_pTargetPed)) {
        void* pMem = TaskPoolAllocRaw();
        return pMem ? CallMethod<CTask*>(0x00A74C30, pMem, m_pTargetPed, 0.0f) : nullptr;
    }
    CVehicle* pVeh = GetPedVeh(m_pTargetPed);
    auto isBikeOrBoat = reinterpret_cast<bool(__thiscall*)(void*)>((*reinterpret_cast<void***>(pVeh))[0x170 / 4]);
    if (isBikeOrBoat(pVeh)) return CallArrestCreateSubTask_454BD0(this, 0x2BF, pPed);

    pVeh = GetPedVeh(m_pTargetPed);
    if (Field<int32_t>(pVeh, 0x1354) == 2) {
        void* pWeapMgr = PtrAt(pPed, 0x2B0);
        int32_t slotIdx = Field<int32_t>(pPed, 0x2C8) + 5;
        if (Field<int32_t>(pWeapMgr, slotIdx * 12) == 0) {
            CallMethod<void>(0x009AA330, pWeapMgr, 9, 0, 1, 0);
            slotIdx = Field<int32_t>(pWeapMgr, 0x18) + 5;
            if (Field<int32_t>(pWeapMgr, slotIdx * 12) == 0)
                CallMethod<void>(0x009AB750, pWeapMgr, 7, 0x61A8, 1, 0, 0);
        }
        void* pMem = TaskPoolAllocRaw();
        return pMem ? CallMethod<CTask*>(0x00A96C40, pMem, GetPedVeh(m_pTargetPed), 0, 0, 0) : nullptr;
    }
    if (CallMethod<bool>(0x009CA600, pVeh) || CallMethod<bool>(0x009CA620, GetPedVeh(m_pTargetPed))) {
        void* pMem = TaskPoolAllocRaw();
        return pMem ? CallMethod<CTask*>(0x00A96C40, pMem, GetPedVeh(m_pTargetPed), 0, 0, 0) : nullptr;
    }
    return CallArrestCreateSubTask_454BD0(this, 0x2DE, pPed);
}

CTask* CTaskComplexArrestPed::ControlSubTask_Impl(CPed* pPed) {
    CTask* pResult = m_pSubTask;
    int32_t nextTask = 1;
    bool bSwitch = false;

    if (!m_pTargetPed || Field<uint8_t>(m_pTargetPed, 0x212) != 0) {
        nextTask = 0x516;
        bSwitch = true;
    } else if (m_bRestartSubTask) {
        if (CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0))
            return CreateFirstSubTaskVirt(this, pPed);
        return pResult;
    } else {
        if (Field<int32_t>(m_pTargetPed, 0xA80) == 1 &&
            GetTaskTypeVirt(m_pSubTask) != 0x44C &&
            GetTaskTypeVirt(m_pSubTask) == 0x11D &&
            CallMethod<int32_t>(0x004486A0, m_pSubTask) == 0x38B) {
            nextTask = 0x38B;
            bSwitch = true;
        } else {
            int32_t subType = GetTaskTypeVirt(m_pSubTask);
            if (subType == 0x2DE) {
                CTaskVec4* pTargetPos = MatrixPosPtr(m_pTargetPed);
                CTaskVec4* pPedPos = MatrixPosPtr(pPed);
                if (CallMethod<bool>(0x00426910, PtrAt(GetPedIntel(m_pTargetPed), 0x2E0), 0x2E2, 0)) {
                    if (!IsPedInVeh(m_pTargetPed)) {
                        nextTask = 0x76C;
                        bSwitch = true;
                    } else if (DistSq3(*pTargetPos, *pPedPos) < RFloat(0x00E862F0)) {
                        nextTask = 0x33D;
                        bSwitch = true;
                    }
                } else if (!IsPedInVeh(m_pTargetPed)) {
                    nextTask = 0x76C;
                    bSwitch = true;
                }
            } else if (subType == 0x2BF || subType == 0x3EB) {
                if (!IsPedInVeh(m_pTargetPed)) {
                    nextTask = 0x76C;
                    bSwitch = true;
                }
            } else if (subType == 0x76C && IsPedInVeh(m_pTargetPed)) {
                CVehicle* pVeh = GetPedVeh(m_pTargetPed);
                if (pVeh) {
                    int32_t vehSubType = Field<int32_t>(pVeh, 0x1354);
                    if (Field<int32_t>(pVeh, 0x1350) == 2 || vehSubType == 5 || vehSubType == 4) {
                        void* pWeapMgr = PtrAt(pPed, 0x2B0);
                        int32_t slotIdx = Field<int32_t>(pPed, 0x2C8) + 5;
                        if (Field<int32_t>(pWeapMgr, slotIdx * 12) == 0) {
                            CallMethod<void>(0x009AA330, pWeapMgr, 9, 0, 1, 0);
                            slotIdx = Field<int32_t>(pWeapMgr, 0x18) + 5;
                            if (Field<int32_t>(pWeapMgr, slotIdx * 12) == 0)
                                CallMethod<void>(0x009AB750, pWeapMgr, 7, 0x61A8, 1, 0, 0);
                        }
                        nextTask = 0x3EB;
                        bSwitch = true;
                    } else {
                        int32_t slotIdx = Field<int32_t>(pPed, 0x2C8) + 5;
                        void* pWeapInfo = GetWeaponInfo(Field<int32_t>(pPed, 0x2B0 + slotIdx * 12));
                        if (Field<int32_t>(pWeapInfo, 0x0C) != 1 && !CallStdcall<bool>(0x004552E0, pPed)) {
                            nextTask = 0x3EB;
                            bSwitch = true;
                        } else if (m_pLockedVehicle != GetPedVeh(m_pTargetPed) &&
                                   !CallMethod<bool>(0x00426910, PtrAt(GetPedIntel(m_pTargetPed), 0x2E0), 0x2E2, 0)) {
                            CVehicle* pCurVeh = GetPedVeh(m_pTargetPed);
                            auto isBikeOrBoat = reinterpret_cast<bool(__thiscall*)(void*)>((*reinterpret_cast<void***>(pCurVeh))[0x170 / 4]);
                            if (isBikeOrBoat(pCurVeh)) {
                                nextTask = 0x2BF;
                                bSwitch = true;
                            } else if (CallMethod<bool>(0x009CA600, pCurVeh) || CallMethod<bool>(0x009CA620, GetPedVeh(m_pTargetPed))) {
                                nextTask = 0x3EB;
                                bSwitch = true;
                            } else {
                                nextTask = 0x2DE;
                                bSwitch = true;
                            }
                        }
                    }
                }
            }
        }
    }

    if (bSwitch && AbortTaskFlagged(m_pSubTask, pPed, 1, nullptr))
        pResult = CallArrestCreateSubTask_454BD0(this, nextTask, pPed);
    return pResult;
}

// ============================================================================
// CTaskComplexArrestedAIPedAndDriveAway
// ============================================================================

CTaskComplexArrestedAIPedAndDriveAway* CTaskComplexArrestedAIPedAndDriveAway::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A78A30, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexArrestedAIPedAndDriveAway::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A789D0, pMem, m_pArrestedPed) : nullptr;
}

eTaskType CTaskComplexArrestedAIPedAndDriveAway::GetTaskType_Impl() { return TASK_COMPLEX_ARRESTED_AI_PED_AND_DRIVE_AWAY; }

bool CTaskComplexArrestedAIPedAndDriveAway::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (m_pArrestedPed && pEvent) {
        CEntity* pSrc = EventGetSourceEntityVirt(pEvent);
        if (pSrc && IsEntityPed(pSrc) && IsPedPlayerVirt(pSrc))
            SayAmbientSpeech(m_pArrestedPed, "THANKS");
    }
    return AbortTaskFlagged(m_pSubTask, pPed, priority, pEvent);
}

CTask* CTaskComplexArrestedAIPedAndDriveAway::CreateFirstSubTask_Impl(CPed* pPed) {
    if (!m_pArrestedPed) return nullptr;
    void* pSubMem = TaskPoolAllocRaw();
    CTask* pBeArrested = pSubMem ? CallMethod<CTask*>(0x00A788E0, pSubMem, pPed) : nullptr;

    uint8_t evBuf[0x18];
    CallMethod<void>(0x00918C90, evBuf, 2, pBeArrested, 0);
    CallMethod<void>(0x00AA80D0, PtrAt(GetPedIntel(m_pArrestedPed), 0x84), evBuf, 0, 1);

    uint32_t hash = Call<uint32_t>(0x005B1C30, "ARRESTED", 0);
    CallMethod<void>(0x00A5AA70, PtrAt(pPed, 0x580), "ARREST_PED", 1, 1, 0, -1, m_pArrestedPed, hash, 1.0f, 0, 0);

    m_nState = 1;
    void* pMoveMem = TaskPoolAllocRaw();
    CTask* pMoveTask = pMoveMem ? CallMethod<CTask*>(0x00A17470, pMoveMem, m_pArrestedPed) : nullptr;
    if (pMoveTask) Field<float>(pMoveTask, 0x6C) = RFloat(0x00D82338);

    CTask* pResult = nullptr;
    void* pCtrlMem = TaskPoolAllocRaw();
    if (pCtrlMem) {
        void* pAimMem = TaskPoolAllocRaw();
        CTask* pAimTask = pAimMem ? CallMethod<CTask*>(0x00A75440, pAimMem, m_pArrestedPed, MatrixPosPtr(m_pArrestedPed), 1, 1, 0.0f) : nullptr;
        pResult = CallMethod<CTask*>(0x00A1D830, pCtrlMem, pMoveTask, pAimTask, 0, 0.0f);
    }
    CallMethod<void>(0x00918CC0, evBuf);
    return pResult;
}

CTask* CTaskComplexArrestedAIPedAndDriveAway::ControlSubTask_Impl(CPed* pPed) {
    m_fElapsedTime += GameTimeStep();
    if (!m_pArrestedPed) {
        if (AbortTaskFlagged(this, pPed, 1, nullptr)) return nullptr;
        return m_pSubTask;
    }

    if (m_nSpeechStage == 0) {
        if (m_fElapsedTime > RFloat(0x00DCB2A4)) {
            CallMethod<void>(0x00A5AA70, PtrAt(pPed, 0x580), "ASK_FOR_ID", 0, 0, 0, -1, 0, 0, 1.0f, 0, 0);
            m_nSpeechStage = 1;
        }
    } else if (m_nSpeechStage == 1) {
        if (m_fElapsedTime > RFloat(0x00D82338)) {
            m_nSpeechStage = 2;
            float r = static_cast<float>(Core::GameCRT::Rand()) * RFloat(0x00EBE17C);
            SayAmbientSpeech(pPed, (r < RFloat(0x00DCE03C)) ? "FOUND_WEAPON_ON_PED" : "FOUND_STOLEN_BANK_CARDS");
        }
    }

    if (m_nState == 1) {
        if (IsPedInVeh(m_pArrestedPed) && GetPedVeh(m_pArrestedPed) != nullptr &&
            CallMethod<bool>(0x00438870, this, pPed, 1, 0)) {
            CallMethod<void>(0x0089D030, pPed, static_cast<uint8_t>(0));
            void* pMem = TaskPoolAllocRaw();
            CTask* pEnter = pMem ? CallMethod<CTask*>(0x00A2BCF0, pMem, GetPedVeh(m_pArrestedPed), -5, 0x1B, 0x01200000u, 0.0f) : nullptr;
            m_nState = 3;
            if (pEnter) Field<int32_t>(pEnter, 0x2C) = 2;
            return pEnter;
        }
        if (m_fElapsedTime > RFloat(0x00DCB2A4) &&
            !CallMethod<bool>(0x00426910, PtrAt(GetPedIntel(m_pArrestedPed), 0x2E0), 0x2E7, 0)) {
            m_fNoTaskTimeout -= GameTimeStep();
            if (m_fNoTaskTimeout <= 0.0f && CallMethod<bool>(0x00438870, this, pPed, 1, 0))
                return nullptr;
        } else {
            m_fNoTaskTimeout = RFloat(0x00DCB2A4);
        }
    } else if (m_nState == 3) {
        CallMethod<void>(0x0089D030, pPed, static_cast<uint8_t>(0));
    }
    return m_pSubTask;
}

// ============================================================================
// CTaskComplexBeArrestedAndDrivenAway
// ============================================================================

CTaskComplexBeArrestedAndDrivenAway* CTaskComplexBeArrestedAndDrivenAway::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A78930, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexBeArrestedAndDrivenAway::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A788E0, pMem, m_pArrestingCop) : nullptr;
}

eTaskType CTaskComplexBeArrestedAndDrivenAway::GetTaskType_Impl() { return TASK_COMPLEX_BE_ARRESTED_AND_DRIVEN_AWAY; }

bool CTaskComplexBeArrestedAndDrivenAway::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (priority != 2 && pEvent && !EventVirt18(pEvent) && GetEventTypeVirt(pEvent) != 0x79) {
        void* pIntel = GetPedIntel(pPed);
        auto getSlot8 = reinterpret_cast<void*(__thiscall*)(void*)>((*reinterpret_cast<void***>(pIntel))[0x20 / 4]);
        void* pSub = getSlot8(pIntel);
        if (Field<uint32_t>(pSub, 0x08) == 0) {
            Field<uint32_t>(const_cast<CEvent*>(pEvent), 0x04) += 1;
            return false;
        }
        CallMethod<void>(0x00A68640, getSlot8(pIntel));
    }
    if (!AbortTaskFlagged(m_pSubTask, pPed, priority, pEvent)) return false;
    Field<int32_t>(pPed, 0xA80) = 0;
    return true;
}

CTask* CTaskComplexBeArrestedAndDrivenAway::CreateNextSubTask_Impl(CPed* pPed) {
    if (m_pArrestingCop && m_nState == 4 && !IsPedInVeh(pPed)) {
        Field<int32_t>(pPed, 0xA80) = 0;
        if (m_pArrestingCop) {
            uint8_t evBuf[0x10];
            CallMethod<void>(0x00918460, evBuf, m_pArrestingCop);
            CallMethod<void>(0x00AA80D0, PtrAt(GetPedIntel(pPed), 0x84), evBuf, 0, 1);
            CallMethod<void>(0x00918490, evBuf);
        }
    }
    return nullptr;
}

CTask* CTaskComplexBeArrestedAndDrivenAway::CreateFirstSubTask_Impl(CPed* pPed) {
    if (!m_pArrestingCop) return nullptr;
    Field<int32_t>(pPed, 0xA80) = 1;
    CallMethod<void>(0x009AB940, PtrAt(pPed, 0x2B0), pPed, 1);
    m_nState = 1;
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A62360, pMem, 0x16, 0x126, RFloat(0x00D5829C), 1, 1.0f, 0.0f) : nullptr;
}

CTask* CTaskComplexBeArrestedAndDrivenAway::ControlSubTask_Impl(CPed* pPed) {
    Field<int32_t>(pPed, 0xA80) = 1;
    m_fTimer += GameTimeStep();

    if (!m_pArrestingCop || !HasPriorityTaskNode(m_pArrestingCop, 0x2E8)) {
        if (!AbortTaskFlagged(this, pPed, 1, nullptr)) return m_pSubTask;
        if (m_pArrestingCop) {
            uint8_t evBuf[0x10];
            CallMethod<void>(0x00918460, evBuf, m_pArrestingCop);
            CallMethod<void>(0x00AA80D0, PtrAt(GetPedIntel(pPed), 0x84), evBuf, 0, 1);
            CallMethod<void>(0x00918490, evBuf);
        }
        Field<int32_t>(pPed, 0xA80) = 0;
        return nullptr;
    }

    if (m_nState == 1) {
        CallMethod<void>(0x0089D130, pPed, MatrixPosPtr(m_pArrestingCop));
        if (m_fTimer > RFloat(0x00D82338)) {
            if (CTask* pVehTask = CallMethod<CTask*>(0x00A8CF50, this, pPed)) return pVehTask;
            m_nState = 2;
            m_fTimer = 0.0f;
            int32_t carModel = 0, copModel = 0;
            CallMethod<void>(0x008EF610, reinterpret_cast<void*>(Core::Rebase(0x01354040)), &carModel, &copModel);
            int32_t modId = StaticRef<int32_t>(0x015F73A0);
            if (Call<bool>(0x00832DD0, carModel, modId) && Call<bool>(0x00832DD0, copModel, modId))
                Call<void>(0x00439520, copModel, MatrixPosPtr(pPed), 0);
        }
    } else if (m_nState == 2) {
        if (CTask* pVehTask = CallMethod<CTask*>(0x00A8CF50, this, pPed)) return pVehTask;
        if (m_fTimer > RFloat(0x00D8DCEC) && CallMethod<bool>(0x00438870, this, pPed, 1, 0)) {
            Field<int32_t>(pPed, 0xA80) = 1;
            m_nState = 3;
            float phase = 0.0f;
            void* pAnim = CallMethod<void*>(0x009EBF50, Field<void*>(pPed, 0x78), 0x126);
            if (pAnim) phase = Field<float>(pAnim, 0x4C);
            void* pCtrlMem = TaskPoolAllocRaw();
            if (!pCtrlMem) return nullptr;
            void* pAnimMem = TaskPoolAllocRaw();
            CTask* pAnimTask = pAnimMem ? CallMethod<CTask*>(0x00A62360, pAnimMem, 0x16, 0x126, RFloat(0x00DAF864), 1, 1.0f, phase) : nullptr;
            void* pMoveMem = TaskPoolAllocRaw();
            CTask* pMoveTask = nullptr;
            if (pMoveMem) {
                float h = CallMethod<float>(0x00441F30, pPed) + RFloat(0x00EBDFF0);
                pMoveTask = CallMethod<CTask*>(0x00A0EAE0, pMoveMem, 2, h, 1, RFloat(0x00DC9290), 1, 0);
            }
            return CallMethod<CTask*>(0x00A1D830, pCtrlMem, pMoveTask, pAnimTask, 0, 0.0f);
        }
    } else if (m_nState == 3) {
        CTask* pVehTask = CallMethod<CTask*>(0x00A8CF50, this, pPed);
        if (pVehTask) {
            if (CallMethod<bool>(0x00438870, this, pPed, 1, 0) || CallMethod<bool>(0x00438870, this, pPed, 2, 0))
                return pVehTask;
            auto dtor = reinterpret_cast<void(__thiscall*)(void*, uint8_t)>((*reinterpret_cast<void***>(pVehTask))[0]);
            dtor(pVehTask, 1);
        } else if (m_fTimer > RFloat(0x00EBE000) && CallMethod<bool>(0x00438870, this, pPed, 1, 0) && m_pArrestingCop) {
            uint8_t evBuf[0x10];
            CallMethod<void>(0x00918460, evBuf, m_pArrestingCop);
            CallMethod<void>(0x00AA80D0, PtrAt(GetPedIntel(pPed), 0x84), evBuf, 0, 1);
            Field<int32_t>(pPed, 0xA80) = 0;
            CallMethod<void>(0x00918490, evBuf);
            return nullptr;
        }
    }

    if (m_nState == 3 || m_nState == 4)
        CallMethod<void>(0x0089E010, m_pArrestingCop, "NOTHING_TO_SEE", RFloat(0x00DCE034), 0, 0);
    return m_pSubTask;
}

// ============================================================================
// CTaskComplexCarReactToVehicleCollision & GetOut
// ============================================================================

CTaskComplexCarReactToVehicleCollision* CTaskComplexCarReactToVehicleCollision::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00CCD240, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexCarReactToVehicleCollision::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00CCD1B0, pMem, m_pOwnVehicle, m_pOtherVehicle, m_fDamage, &m_vCollisionPos) : nullptr;
}

eTaskType CTaskComplexCarReactToVehicleCollision::GetTaskType_Impl() { return TASK_COMPLEX_CAR_REACT_TO_VEHICLE_COLLISION; }

CTask* CTaskComplexCarReactToVehicleCollision::CreateNextSubTask_Impl(CPed* pPed) {
    if (GetTaskTypeVirt(m_pSubTask) == 0x76C && m_pOwnVehicle && !IsPedInVeh(pPed))
        return CallMethod<CTask*>(0x00CCD760, this, 0x2DE, pPed);
    return CallMethod<CTask*>(0x00CCD760, this, 0x516, pPed);
}

CTask* CTaskComplexCarReactToVehicleCollision::CreateFirstSubTask_Impl(CPed* pPed) {
    if (!IsPedInVeh(pPed) || !m_pOwnVehicle || !m_pOtherVehicle ||
        m_pOtherVehicle == m_pOwnVehicle || Field<uint8_t>(pPed, 0x219) != 0)
        return nullptr;
    m_nReactionType = CallMethod<int32_t>(0x00CCD2E0, this, pPed);
    switch (m_nReactionType) {
    case 2:
        return CallMethod<CTask*>(0x00CCD760, this, m_pOtherDriver ? 0x76C : 0x516, pPed);
    case 3: case 4: case 5: case 6: case 7: case 8:
        return CallMethod<CTask*>(0x00CCD760, this, 0x149, pPed);
    case 9:
        return CallMethod<CTask*>(0x00CCD760, this, 0x2D6, pPed);
    default:
        return CallMethod<CTask*>(0x00CCD760, this, 0x16C, pPed);
    }
}

CTask* CTaskComplexCarReactToVehicleCollision::ControlSubTask_Impl(CPed* pPed) {
    if (GetTaskTypeVirt(m_pSubTask) == 0x76C && !Call<bool>(0x00CCD130, pPed, m_pOtherDriver))
        return CreateNextSubTaskVirt(this, pPed);
    return m_pSubTask;
}

CTaskComplexCarReactToVehicleCollisionGetOut* CTaskComplexCarReactToVehicleCollisionGetOut::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00CCD560, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexCarReactToVehicleCollisionGetOut::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00CCD4C0, pMem, m_pOwnVehicle, m_pOtherVehicle, &m_vCollisionPos, m_fDamage, static_cast<uint32_t>(m_nFlags)) : nullptr;
}

eTaskType CTaskComplexCarReactToVehicleCollisionGetOut::GetTaskType_Impl() { return TASK_COMPLEX_CAR_REACT_TO_VEHICLE_COLLISION_GET_OUT; }

bool CTaskComplexCarReactToVehicleCollisionGetOut::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (pEvent && GetEventTypeVirt(pEvent) == 0x3A && (m_nFlags & 2) && priority != 2 && !EventVirt18(pEvent))
        return false;
    return AbortTaskFlagged(m_pSubTask, pPed, priority, pEvent);
}

CTask* CTaskComplexCarReactToVehicleCollisionGetOut::CreateNextSubTask_Impl(CPed* pPed) {
    CTask* pTask = nullptr;
    switch (m_nState) {
    case 0:
        if (!m_pOwnVehicle || IsPedInVeh(pPed)) {
            pTask = CallMethod<CTask*>(0x00CCD9B0, this, 0x516, pPed);
            m_nState = 9;
            return pTask;
        }
        if ((m_nFlags & 2) && Call<bool>(0x00C5ED00, pPed, 3, 0, 0.0f)) {
            pTask = CallMethod<CTask*>(0x00CCD9B0, this, 0x83F, pPed);
            m_nState = 1;
        } else if ((m_nFlags & 4) && Call<bool>(0x00C5ED00, pPed, 4, 0, 0.0f)) {
            pTask = CallMethod<CTask*>(0x00CCD9B0, this, 0x83B, pPed);
            m_nState = 2;
        } else if (m_nFlags & 0x10) {
            CTaskVec4 vWorld = m_vCollisionPos;
            CallMethod<void>(0x0048A330, Field<void*>(m_pOwnVehicle, 0x20), &vWorld);
            CTaskVec4* pVehPos = MatrixPosPtr(m_pOwnVehicle);
            CTaskVec4 vDir{vWorld.x - pVehPos->x, vWorld.y - pVehPos->y, vWorld.z - pVehPos->z, 0.0f};
            CallMethod<void>(0x00454180, &vDir);
            vDir.x += vWorld.x; vDir.y += vWorld.y; vDir.z += vWorld.z;
            pTask = CallMethod<CTask*>(0x00CCDDD0, this, 0x3AE, pPed, &vDir);
            m_nState = 4;
        } else if (m_pOtherDriver) {
            if (m_nFlags & 8) {
                pTask = CallMethod<CTask*>(0x00CCD9B0, this, 0x76C, pPed);
                m_nState = 7;
            } else {
                pTask = CallMethod<CTask*>(0x00CCDDD0, this, 0x386, pPed, MatrixPosPtr(m_pOtherDriver));
                m_nState = 3;
            }
        }
        if (!pTask) {
            pTask = CallMethod<CTask*>(0x00CCD9B0, this, 0x516, pPed);
            m_nState = 9;
        }
        return pTask;
    case 1: case 2: case 3: case 5:
        pTask = CallMethod<CTask*>(0x00CCD9B0, this, 0x16C, pPed);
        m_nState = 6;
        return pTask;
    case 4:
        if (!m_pOwnVehicle || IsPedInVeh(pPed)) {
            pTask = CallMethod<CTask*>(0x00CCD9B0, this, 0x516, pPed);
            m_nState = 9;
            return pTask;
        } else {
            CTaskVec4 vWorld = m_vCollisionPos;
            CallMethod<void>(0x0048A330, Field<void*>(m_pOwnVehicle, 0x20), &vWorld);
            pTask = CallMethod<CTask*>(0x00CCDDD0, this, 0x386, pPed, &vWorld);
            m_nState = 5;
            return pTask;
        }
    case 6: case 7:
        if (m_pOwnVehicle && !IsPedInVeh(pPed)) {
            pTask = CallMethod<CTask*>(0x00CCD9B0, this, 0x2DE, pPed);
            m_nState = 8;
            return pTask;
        }
        pTask = CallMethod<CTask*>(0x00CCD9B0, this, 0x516, pPed);
        m_nState = 9;
        return pTask;
    case 8:
        pTask = CallMethod<CTask*>(0x00CCD9B0, this, 0x516, pPed);
        m_nState = 9;
        return pTask;
    default:
        return nullptr;
    }
}

CTask* CTaskComplexCarReactToVehicleCollisionGetOut::CreateFirstSubTask_Impl(CPed* pPed) {
    if (!m_pOwnVehicle || !IsPedInVeh(pPed)) {
        CTask* pTask = CallMethod<CTask*>(0x00CCD9B0, this, 0x516, pPed);
        m_nState = 9;
        return pTask;
    }
    if (CallMethod<bool>(0x009C5D60, m_pOwnVehicle, pPed)) m_nFlags |= 1;
    if ((m_nFlags & 2) && !((Field<uint32_t>(m_pOwnVehicle, 0x28) >> 21) & 1)) {
        CTaskVec4 vPos = *MatrixPosPtr(m_pOwnVehicle);
        float testY = (m_vCollisionPos.z + m_vCollisionPos.x) * 0.0f + m_vCollisionPos.y;
        bool bNeedBone = (testY > 0.0f) || !CallMethod<bool>(0x008B25A0, PtrAt(m_pOwnVehicle, 0x1120), &vPos);
        if (bNeedBone) {
            void* pInfo = ModelInfoAt(Field<int16_t>(m_pOwnVehicle, 0x2E));
            void* pStruct = Field<void*>(pInfo, 0xCC);
            int32_t boneIdx = Field<int32_t>(pStruct, 0xB4);
            if (boneIdx > -1) {
                void* pBoneMat = CallMethod<void*>(0x00447A60, m_pOwnVehicle, boneIdx);
                vPos = Field<CTaskVec4>(pBoneMat, 0x30);
            }
        }
        float fRand1 = RandRangeF(RFloat(0x00D7E2BC), RFloat(0x00EBE000));
        float fRand2 = RandRangeF(RFloat(0x00DCC5F4), 1.0f);
        CTaskVec4 vNormal{0.0f, 0.0f, RFloat(0x00D50398), 0.0f};
        void* pMatMgr = StaticRef<void*>(0x018A87B8);
        auto getMatIdx = reinterpret_cast<int32_t(__thiscall*)(void*, const char*)>((*reinterpret_cast<void***>(pMatMgr))[4]);
        auto getMatPtr = reinterpret_cast<void*(__thiscall*)(void*, int32_t)>((*reinterpret_cast<void***>(pMatMgr))[8]);
        void* pCarMetal = getMatPtr(pMatMgr, getMatIdx(pMatMgr, "CAR_METAL"));
        CallMethod<void>(0x00A2A640, reinterpret_cast<void*>(Core::Rebase(0x0164B030)), m_pOwnVehicle, &vPos, &vNormal, pCarMetal, 0, 0, 0, 2, fRand1, fRand2, 0);

        pMatMgr = StaticRef<void*>(0x018A87B8);
        getMatIdx = reinterpret_cast<int32_t(__thiscall*)(void*, const char*)>((*reinterpret_cast<void***>(pMatMgr))[4]);
        getMatPtr = reinterpret_cast<void*(__thiscall*)(void*, int32_t)>((*reinterpret_cast<void***>(pMatMgr))[8]);
        void* pButtocks = getMatPtr(pMatMgr, getMatIdx(pMatMgr, "BUTTOCKS"));
        CallMethod<void>(0x00A2A640, reinterpret_cast<void*>(Core::Rebase(0x0164B030)), pPed, MatrixPosPtr(pPed), &vNormal, pButtocks, m_pOwnVehicle, 0, 0, 5, 0.0f, 0.0f, 0);
    }
    CTask* pTask = CallMethod<CTask*>(0x00CCD9B0, this, 0x2E2, pPed);
    m_nState = 0;
    return pTask;
}

CTask* CTaskComplexCarReactToVehicleCollisionGetOut::ControlSubTask_Impl(CPed* pPed) {
    if (m_nState == 7) {
        if (!Call<bool>(0x00CCD130, pPed, m_pOtherDriver))
            return CreateNextSubTaskVirt(this, pPed);
    } else if (m_nState == 4 && m_pSubTask && GetTaskTypeVirt(m_pSubTask) == 0x11D) {
        void* pMain = Field<void*>(m_pSubTask, 0x14);
        if (pMain && GetTaskTypeVirt(pMain) == 0x3AE) {
            void* pRun = CallMethod<void*>(0x00A1D940, m_pSubTask, pPed);
            if (pRun && ((Field<uint32_t>(pRun, 0xD8) >> 9) & 1) &&
                CallMethod<float>(0x009F0BB0, pRun) > RFloat(0x00D82338))
                return CreateNextSubTaskVirt(this, pPed);
        }
    }
    return m_pSubTask;
}

// ============================================================================
// CTaskComplexCombatAdditionalTask & ClosestTargetInArea
// ============================================================================

CTaskComplexCombatAdditionalTask* CTaskComplexCombatAdditionalTask::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A77140, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexCombatAdditionalTask::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A770B0, pMem, m_nFlags, m_pTargetEntity, &m_vTargetPos, m_fDuration, m_nSubTaskParam) : nullptr;
}

eTaskType CTaskComplexCombatAdditionalTask::GetTaskType_Impl() { return TASK_COMPLEX_COMBAT_ADDITIONAL_TASK; }

CTask* CTaskComplexCombatAdditionalTask::CreateNextSubTask_Impl(CPed* pPed) {
    if (m_nCurrentSubTaskMode == 3) m_fTimer = 0.0f;
    int32_t mode = CallMethod<int32_t>(0x00A8AD80, this, pPed, 1);
    return CallMethod<CTask*>(0x00A8ABD0, this, pPed, mode);
}

CTask* CTaskComplexCombatAdditionalTask::CreateFirstSubTask_Impl(CPed* pPed) {
    float c = RFloat(0x00DCB2A4);
    m_fTimer = static_cast<float>(Core::GameCRT::Rand()) * RFloat(0x00EBE17C) * c + c;
    int32_t mode = CallMethod<int32_t>(0x00A8AD80, this, pPed, 1);
    return CallMethod<CTask*>(0x00A8ABD0, this, pPed, mode);
}

CTask* CTaskComplexCombatAdditionalTask::ControlSubTask_Impl(CPed* pPed) {
    m_fTimer += GameTimeStep();
    if (m_fDuration > 0.0f) {
        m_fDuration -= GameTimeStep();
        if (m_fDuration <= 0.0f) {
            if (AbortTaskFlagged(m_pSubTask, pPed, 1, nullptr)) return nullptr;
            m_fDuration = RFloat(0x00D8DD08);
        }
    }
    int32_t desired = CallMethod<int32_t>(0x00A8AD80, this, pPed, 0);
    if (desired != m_nCurrentSubTaskMode) {
        if (AbortTaskFlagged(m_pSubTask, pPed, 0, nullptr))
            return CallMethod<CTask*>(0x00A8ABD0, this, pPed, desired);
    }
    if (m_nCurrentSubTaskMode == 0) {
        CallMethod<void>(0x0089D030, pPed, static_cast<uint8_t>(1));
        CallMethod<void>(0x0089D130, pPed, m_pTargetEntity ? MatrixPosPtr(m_pTargetEntity) : &m_vTargetPos);
    } else {
        CallMethod<void>(0x0089D030, pPed, static_cast<uint8_t>(0));
    }
    return m_pSubTask;
}

CTaskComplexCombatClosestTargetInArea* CTaskComplexCombatClosestTargetInArea::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A770A0, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexCombatClosestTargetInArea::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A77040, pMem, &m_vAreaCenter, m_fAreaRadius, static_cast<uint32_t>(m_bUsePedPosAsCenter), m_fCombatTimer) : nullptr;
}

eTaskType CTaskComplexCombatClosestTargetInArea::GetTaskType_Impl() { return TASK_COMPLEX_COMBAT_CLOSEST_TARGET_IN_AREA; }

CTask* CTaskComplexCombatClosestTargetInArea::CreateFirstSubTask_Impl(CPed* pPed) {
    CTaskVec4 vCenter = m_bUsePedPosAsCenter ? *MatrixPosPtr(pPed) : m_vAreaCenter;
    uint8_t iterBuf[0x30];
    CallMethod<void>(0x009E9090, iterBuf, 1, pPed, &vCenter, m_fAreaRadius);

    CPed* pBest = nullptr;
    float bestDist = 0.0f;
    for (CPed* pCand = CallMethod<CPed*>(0x009E9340, iterBuf); pCand != nullptr; pCand = CallMethod<CPed*>(0x009E9340, iterBuf)) {
        if (Field<uint8_t>(pCand, 0x210) != 0) {
            int32_t s = Field<int32_t>(pCand, 0xA84);
            if (s == 1 || s == 2) continue;
        }
        if (!GetPedIntel(pCand)) continue;
        if (Field<uint8_t>(pCand, 0x211) != 0 && !CallMethod<bool>(0x008AA500, pPed)) continue;
        if (!CallMethod<bool>(0x009C4FC0, GetPedIntel(pPed), pCand, 1)) continue;
        CallMethod<void>(0x009C43A0, GetPedIntel(pPed), pCand, 1);
        float d = std::sqrt(DistSq3(vCenter, *MatrixPosPtr(pCand)));
        if (!pBest || d > bestDist) {
            pBest = pCand;
            bestDist = d;
        }
    }

    CTask* pResult = nullptr;
    if (pBest) {
        void* pMem = TaskPoolAllocRaw();
        if (pMem) pResult = CallMethod<CTask*>(0x00A74C30, pMem, pBest, m_fCombatTimer);
    }
    CallMethod<void>(0x00C28820, iterBuf);
    return pResult;
}

// ============================================================================
// Combat Subtasks (Shared + 6 Subclasses)
// ============================================================================

CTask* CTaskComplexCombatSubtaskBase::CreateFirstSubTaskShared_Impl(CPed* pPed) {
    auto slot23 = reinterpret_cast<int32_t(__thiscall*)(void*, CPed*)>((*reinterpret_cast<void***>(this))[23]);
    auto slot24 = reinterpret_cast<int32_t(__thiscall*)(void*, CPed*, int32_t)>((*reinterpret_cast<void***>(this))[24]);
    auto slot25 = reinterpret_cast<CTask*(__thiscall*)(void*, int32_t, CPed*)>((*reinterpret_cast<void***>(this))[25]);
    int32_t resp = slot23(this, pPed);
    int32_t taskType = slot24(this, pPed, resp);
    return slot25(this, taskType, pPed);
}

CTaskComplexCombatExecutePedSubtask* CTaskComplexCombatExecutePedSubtask::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A768B0, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexCombatExecutePedSubtask::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A76870, pMem, m_pTargetPed) : nullptr;
}

eTaskType CTaskComplexCombatExecutePedSubtask::GetTaskType_Impl() { return TASK_COMPLEX_COMBAT_EXECUTE_PED_SUBTASK; }

CTask* CTaskComplexCombatExecutePedSubtask::CreateNextSubTask_Impl(CPed* pPed) {
    if (!m_pTargetPed) return nullptr;
    auto createSub = reinterpret_cast<CTask*(__thiscall*)(void*, int32_t, CPed*)>((*reinterpret_cast<void***>(this))[25]);
    int32_t subType = GetTaskTypeVirt(m_pSubTask);
    if (subType == 0x3FC || subType == 0x410) {
        if (Field<uint8_t>(m_pTargetPed, 0x210) != 0) {
            int32_t s = Field<int32_t>(m_pTargetPed, 0xA84);
            if (s == 1 || s == 2) return nullptr;
        }
        if (GetPedIntel(m_pTargetPed) && CallMethod<bool>(0x009AB6D0, PtrAt(pPed, 0x2B0), 1))
            return createSub(this, 0x3FC, pPed);
        return nullptr;
    }
    if (subType == 0x11D) {
        void* pMain = Field<void*>(m_pSubTask, 0x14);
        if (pMain && GetTaskTypeVirt(pMain) == 0x38B) {
            void* pSub25C = CallMethod<void*>(0x009C4300, GetPedIntel(pPed), 1);
            if (pSub25C && CallMethod<int32_t>(0x00C88930, pSub25C, m_pTargetPed) == 2)
                return createSub(this, 0x38B, pPed);
            float distSq = CallMethod<float>(0x00444270, MatrixPosPtr(pPed), MatrixPosPtr(m_pTargetPed));
            if (distSq < RFloat(0x00D8523C)) return createSub(this, 0x3FC, pPed);
            return createSub(this, 0x38B, pPed);
        }
    }
    return nullptr;
}

CTask* CTaskComplexCombatExecutePedSubtask::ControlSubTask_Impl(CPed* pPed) {
    if (m_pTargetPed && GetTaskTypeVirt(m_pSubTask) == 0x11D) {
        void* pMain = Field<void*>(m_pSubTask, 0x14);
        if (pMain && GetTaskTypeVirt(pMain) == 0x38B) {
            void* pSub25C = CallMethod<void*>(0x009C4300, GetPedIntel(pPed), 1);
            if ((!pSub25C || CallMethod<int32_t>(0x00C88930, pSub25C, m_pTargetPed) != 2) &&
                DistSq3(*MatrixPosPtr(pPed), *MatrixPosPtr(m_pTargetPed)) < RFloat(0x00D8523C) &&
                CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
                auto createSub = reinterpret_cast<CTask*(__thiscall*)(void*, int32_t, CPed*)>((*reinterpret_cast<void***>(this))[25]);
                return createSub(this, 0x3FC, pPed);
            }
        }
    }
    return m_pSubTask;
}

int32_t CTaskComplexCombatExecutePedSubtask::OnSubTaskAbortCheck_Impl(CPed* /*pTarget*/, CPed* pPed) {
    return AbortTaskFlagged(m_pSubTask, pPed, 1, nullptr) ? 3 : 2;
}

CTaskComplexCombatFlankSubtask* CTaskComplexCombatFlankSubtask::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A77710, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexCombatFlankSubtask::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A77680, pMem, m_pTargetPed) : nullptr;
}

eTaskType CTaskComplexCombatFlankSubtask::GetTaskType_Impl() { return TASK_COMPLEX_COMBAT_FLANK_SUBTASK; }

bool CTaskComplexCombatFlankSubtask::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (!AbortTaskFlagged(m_pSubTask, pPed, priority, pEvent)) return false;
    CallMethod<void>(0x008D9E40, m_aPathHelper);
    CallMethod<void>(0x008D9F80, m_aLosProbe);
    m_nState = 0x0C;
    if (Field<void*>(pPed, 0xD78)) CallMethod<void>(0x0089DC70, pPed);
    return true;
}

CTask* CTaskComplexCombatFlankSubtask::CreateNextSubTask_Impl(CPed* pPed) {
    m_bSubTaskFinished = 1;
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A770B0, pMem, 0x0F, m_pTargetPed, MatrixPosPtr(m_pTargetPed), 0.0f, -1) : nullptr;
}

CTask* CTaskComplexCombatFlankSubtask::CreateFirstSubTask_Impl(CPed* pPed) {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A770B0, pMem, 0x0F, m_pTargetPed, MatrixPosPtr(m_pTargetPed), RFloat(0x00D8EB50), -1) : nullptr;
}

CTask* CTaskComplexCombatFlankSubtask::ControlSubTask_Impl(CPed* pPed) {
    int32_t numAvoid = 0;
    int32_t losResult = 0;
    uint8_t avoidBuf[0x100];

    if (!m_pTargetPed) {
        m_nState = 0x0D;
    } else {
        m_fStateTimer += GameTimeStep();
        void* pSub25C = CallMethod<void*>(0x009C4300, GetPedIntel(pPed), 1);
        losResult = CallMethod<int32_t>(0x00C88930, pSub25C, m_pTargetPed);
        Call<void>(0x00A7D210, this, avoidBuf, &numAvoid, pPed);
        float distSq = DistSq3(*MatrixPosPtr(pPed), *MatrixPosPtr(m_pTargetPed));
        if (losResult != 2) {
            float aggr = static_cast<float>(Field<int8_t>(GetPedIntel(pPed), 0x2C8));
            if ((aggr > RFloat(0x00DCB2A8) && m_fStateTimer > RFloat(0x00D82338)) ||
                m_fStateTimer > RFloat(0x00D5A154) || distSq < RFloat(0x00D5A154)) {
                m_nState = 0x0C;
            }
        }
        if (GetTaskTypeVirt(m_pSubTask) == 0x11D && GetTaskTypeVirt(Field<void*>(m_pSubTask, 0x14)) == 0x3AE) {
            Field<float>(pPed, 0x290) = RFloat(0x00EBE724);
            void* pRun = CallMethod<void*>(0x00A1D940, m_pSubTask, pPed);
            if (pRun && CallMethod<int32_t>(0x009F0FD0, pRun) == 2 && Field<int8_t>(pRun, 0x9A) >= 2)
                m_nState = 0x0C;
        }
    }

    for (;;) {
        int32_t prevState = m_nState;
        switch (m_nState) {
        case 0: {
            m_nFlankDirIndex = static_cast<int32_t>(static_cast<float>(Core::GameCRT::Rand() & 0xFFFF) * RFloat(0x00EBE1D8) * RFloat(0x00DCD0EC));
            CTaskVec4 vNavPos{};
            for (int32_t i = 0; i < 3; ++i) {
                CallMethod<void>(0x00A7D000, this, pPed);
                if (DistSq3(vNavPos, *MatrixPosPtr(m_pTargetPed)) >= RFloat(0x00D8F340) &&
                    Call<int32_t>(0x00AA66C0, &m_vFlankPos, &vNavPos, RFloat(0x00D50978), 0x42, 0, 0, 0) != 0) {
                    m_nState = 1;
                    m_vFlankPos = vNavPos;
                    break;
                }
                if (++m_nFlankDirIndex >= 3) m_nFlankDirIndex = 0;
            }
            if (m_nState == 0) m_nState = 0x0C;
            break;
        }
        case 1: {
            void* pCover = Field<void*>(pPed, 0xD78);
            if (pCover && m_aLosProbe[0] != 0) {
                int32_t probeRes = 0;
                if (!CallMethod<bool>(0x008D9F00, m_aLosProbe, &probeRes)) break;
                if (probeRes == 1) {
                    CTaskVec4* pT = MatrixPosPtr(m_pTargetPed);
                    CTaskVec4* pP = MatrixPosPtr(pPed);
                    CTaskVec4 vDir{pT->x - pP->x, pT->y - pP->y, pT->z - pP->z, 0.0f};
                    CTaskVec4 vCovOut{}, vExtra{};
                    if (Call<bool>(0x00C6C250, pCover, pPed, &vDir, &vCovOut, &vExtra)) {
                        m_vCoverPos = vCovOut;
                        CallMethod<void>(0x00C688E0, Field<void*>(pPed, 0xD78), pPed);
                        m_nState = 2;
                        break;
                    }
                }
                CallMethod<void>(0x00C68930, Field<void*>(pPed, 0xD78), pPed);
                if (m_nNumExcludedCoverPoints >= 8) {
                    m_nState = 5;
                } else {
                    m_aExcludedCoverPoints[m_nNumExcludedCoverPoints++] = Field<void*>(pPed, 0xD78);
                }
                CallMethod<void>(0x0089E480, pPed, static_cast<void*>(nullptr));
            }
            if (m_aLosProbe[0] != 0) CallMethod<void>(0x008D9F80, m_aLosProbe);
            if (void* pOld = Field<void*>(pPed, 0xD78)) {
                CallMethod<void>(0x00C68930, pOld, pPed);
                CallMethod<void>(0x0089E480, pPed, static_cast<void*>(nullptr));
            }
            CTaskVec4* pT = MatrixPosPtr(m_pTargetPed);
            CTaskVec4 vToTarget{pT->x - m_vFlankPos.x, pT->y - m_vFlankPos.y, pT->z - m_vFlankPos.z, 0.0f};
            CTaskVec4 vOutPos{};
            void* pFound = Call<void*>(0x00C6BBC0, &vOutPos, &m_vFlankPos, &vToTarget, RFloat(0x00EBDFF0), 0.0f, RFloat(0x00D8DCE4), 0, 1, pT, 2, m_aExcludedCoverPoints, m_nNumExcludedCoverPoints, 0, 0);
            if (!pFound) {
                if (m_fStateTimer > RFloat(0x00DCB2A4)) m_nState = 5;
                break;
            }
            CallMethod<void>(0x0089E480, pPed, pFound);
            CTaskVec4 vAimTo = *MatrixPosPtr(m_pTargetPed);
            CTaskVec4* pP = MatrixPosPtr(pPed);
            float dx = vAimTo.x - pP->x, dy = vAimTo.y - pP->y;
            float lsq = dx * dx + dy * dy;
            float inv = (lsq != 0.0f) ? (RFloat(0x00D50398) / std::sqrt(lsq)) : 0.0f;
            CTaskVec4 vNorm{dx * inv, dy * inv, 0.0f, 0.0f};
            CallMethod<void>(0x00C688E0, Field<void*>(pPed, 0xD78), pPed);
            CTaskVec4 vFireFrom{};
            bool bQueued = false;
            if (Call<bool>(0x00C6C250, Field<void*>(pPed, 0xD78), pPed, &vNorm, &vOutPos, &vFireFrom)) {
                if (m_pTargetPed && Field<void*>(m_pTargetPed, 0xD78)) {
                    CTaskVec4* pTP = MatrixPosPtr(m_pTargetPed);
                    CTaskVec4 vBack{pP->x - pTP->x, pP->y - pTP->y, pP->z - pTP->z, 0.0f};
                    CTaskVec4 vTOut{}, vTFir{};
                    if (Call<bool>(0x00C6C250, Field<void*>(m_pTargetPed, 0xD78), m_pTargetPed, &vBack, &vTOut, &vTFir))
                        vAimTo = vTFir;
                }
                void* pTVeh = CallMethod<void*>(0x00426AB0, m_pTargetPed);
                bQueued = CallMethod<bool>(0x008DA260, m_aLosProbe, &vFireFrom, &vAimTo, 2, pTVeh, 0x8E, 2);
            }
            if (!bQueued) {
                CallMethod<void>(0x00C68930, Field<void*>(pPed, 0xD78), pPed);
                if (m_nNumExcludedCoverPoints >= 8) {
                    m_nState = 5;
                } else {
                    m_aExcludedCoverPoints[m_nNumExcludedCoverPoints++] = Field<void*>(pPed, 0xD78);
                }
                CallMethod<void>(0x0089E480, pPed, static_cast<void*>(nullptr));
            }
            break;
        }
        case 2:
            m_nState = CallMethod<bool>(0x008D9E70, m_aPathHelper, pPed, MatrixPosPtr(pPed), &m_vCoverPos, 0.0f, 0, numAvoid, avoidBuf) ? 3 : 5;
            break;
        case 3: {
            int32_t res = 0; float dist = 0.0f; CTaskVec4 vEnd{};
            if (CallMethod<bool>(0x008DA060, m_aPathHelper, &res, &dist, &vEnd, 0, 0)) {
                if (res == 1) {
                    m_nState = 4;
                    return CallMethod<CTask*>(0x00A8B160, this, pPed, &m_vCoverPos);
                }
                m_nState = 5;
            }
            break;
        }
        case 4:
            CallMethod<void>(0x00A77740, this, pPed, &m_vCoverPos);
            if (m_bSubTaskFinished) m_nState = 0x0D;
            break;
        case 5:
            m_nState = CallMethod<bool>(0x008D9E70, m_aPathHelper, pPed, MatrixPosPtr(pPed), &m_vFlankPos, 0.0f, 0, numAvoid, avoidBuf) ? 6 : 10;
            break;
        case 6: {
            int32_t res = 0; float dist = 0.0f; CTaskVec4 vEnd{};
            if (CallMethod<bool>(0x008DA060, m_aPathHelper, &res, &dist, &vEnd, 0, 0))
                m_nState = (res == 1 && !(m_aPathHelper[8] & 1)) ? 7 : 0x0C;
            break;
        }
        case 7:
            m_nState = CallMethod<bool>(0x008D9E70, m_aPathHelper, pPed, &m_vFlankPos, MatrixPosPtr(m_pTargetPed), 0.0f, 0, numAvoid, avoidBuf) ? 8 : 10;
            break;
        case 8: {
            int32_t res = 0; float dist = 0.0f; CTaskVec4 vEnd{};
            if (CallMethod<bool>(0x008DA060, m_aPathHelper, &res, &dist, &vEnd, 0, 0)) {
                if (res == 1) {
                    float direct = CallMethod<float>(0x00426730, &m_vFlankPos, MatrixPosPtr(m_pTargetPed)) * RFloat(0x00EBDFB4);
                    if (direct > dist) {
                        m_nState = 9;
                        return CallMethod<CTask*>(0x00A8B160, this, pPed, &m_vFlankPos);
                    }
                }
                m_nState = 10;
            }
            break;
        }
        case 9:
            CallMethod<void>(0x00A77740, this, pPed, &m_vFlankPos);
            if (m_bSubTaskFinished) m_nState = 0x0D;
            break;
        case 10:
            m_nState = 0x0C;
            break;
        case 11:
            if (m_bSubTaskFinished) m_nState = 0x0D;
            break;
        case 12:
            if (m_pParentTask && GetTaskTypeVirt(m_pParentTask) == 0x76C)
                Field<float>(m_pParentTask, 0x70) = RFloat(0x00D82338);
            m_nFinishReason = 4;
            m_nNextSubTaskType = (losResult == 2) ? 0x76E : 0x76F;
            m_nState = 0x0D;
            break;
        case 13:
            CallMethod<void>(0x008D9E40, m_aPathHelper);
            CallMethod<void>(0x008D9F80, m_aLosProbe);
            if (AbortTaskFlagged(m_pSubTask, pPed, 1, nullptr) ||
                CallMethod<bool>(0x00438870, m_pSubTask, pPed, 2, 0))
                return nullptr;
            break;
        default:
            break;
        }

        bool bSame = (prevState == m_nState);
        m_bSubTaskFinished = 0;
        if (!bSame) m_fStateTimer = 0.0f;
        else break;
    }
    m_bSubTaskFinished = 0;
    return m_pSubTask;
}

CTaskComplexCombatInvestigateSubtask* CTaskComplexCombatInvestigateSubtask::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A761D0, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexCombatInvestigateSubtask::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A76160, pMem, m_pTargetPed) : nullptr;
}

eTaskType CTaskComplexCombatInvestigateSubtask::GetTaskType_Impl() { return TASK_COMPLEX_COMBAT_INVESTIGATE_SUBTASK; }

int32_t CTaskComplexCombatInvestigateSubtask::SelectInitialSubTaskType_Impl(CPed* pPed, int32_t decisionResponse) {
    void* pMgr = GetOrCreateDecisionMakerMgr();
    void* pDm = CallMethod<void*>(0x00B5B580, pMgr, Field<int32_t>(GetPedIntel(pPed), 0xD8));
    if ((Field<uint32_t>(pDm, 0x8F4) & 0x180u) == 0x80u) return 0xCB;
    return decisionResponse;
}

CTask* CTaskComplexCombatInvestigateSubtask::CreateNextSubTask_Impl(CPed* pPed) {
    if (!m_pTargetPed) return nullptr;
    if (m_nFlags & 1) {
        m_nFlags = (m_nFlags & ~1u) | 2u;
        if (m_pInvestigateVehicle) {
            CleanUpRef(m_pInvestigateVehicle, &m_pInvestigateVehicle);
            m_pInvestigateVehicle = nullptr;
        }
    }
    auto createSub = reinterpret_cast<CTask*(__thiscall*)(void*, int32_t, CPed*)>((*reinterpret_cast<void***>(this))[25]);
    if (m_nCornerState == 5) {
        m_nCornerState = 4;
        void* pMoveMem = TaskPoolAllocRaw();
        CTask* pMove = pMoveMem ? CallMethod<CTask*>(0x009F5C90, pMoveMem, 4, &m_vInvestigatePos, RFloat(0x00D842DC), RFloat(0x00D842E0), -1, 1, 0, reinterpret_cast<void*>(Core::Rebase(0x004D7030)), RFloat(0x00D8F340), 1) : nullptr;
        if (pMove && Field<uint8_t>(pPed, 0xA7D) > 2) Field<uint32_t>(pMove, 0xD8) |= 0x08000000u;
        void* pCtrlMem = TaskPoolAllocRaw();
        if (!pCtrlMem) return nullptr;
        void* pAddMem = TaskPoolAllocRaw();
        CTask* pAdd = pAddMem ? CallMethod<CTask*>(0x00A770B0, pAddMem, 0x0C, nullptr, MatrixPosPtr(pPed), RFloat(0x00D8EB48), -1) : nullptr;
        return CallMethod<CTask*>(0x00A1D830, pCtrlMem, pMove, pAdd, 0, 0.0f);
    }
    if (m_nCornerState == 6) return createSub(this, 0x390, pPed);

    int32_t subType = GetTaskTypeVirt(m_pSubTask);
    if (subType == 0x11D) {
        if (CallMethod<int32_t>(0x004486A0, m_pSubTask) == 0x3AE) {
            if (m_nInvestigateMode == 0x782 || m_nInvestigateMode == 0x390) return createSub(this, 0xCB, pPed);
            if (m_nInvestigateMode == 0x783) return createSub(this, 0x390, pPed);
        }
        return nullptr;
    }
    if (subType == 0x2C6) {
        if (m_nInvestigateMode == 0x783) {
            void* pSub25C = CallMethod<void*>(0x009C4300, GetPedIntel(pPed), 1);
            float angleDeg = 0.0f;
            if (!pSub25C || !CallMethod<bool>(0x00C889C0, pSub25C, m_pTargetPed, &angleDeg))
                angleDeg = CallMethod<float>(0x00441F30, pPed);
            float rad = angleDeg * RFloat(0x00D54638) * RFloat(0x00EBE128);
            float fx = RFloat(0x00EBDED0) - static_cast<float>(std::sin(static_cast<double>(rad)));
            float fy = static_cast<float>(std::cos(static_cast<double>(rad)));
            float rot = RandRangeF(RFloat(0x00EBE474), RFloat(0x00EBE478));
            float sr = static_cast<float>(std::sin(static_cast<double>(rot)));
            float cr = static_cast<float>(std::cos(static_cast<double>(rot)));
            float rx = (cr * fx - sr * fy) * RFloat(0x00D833C8);
            float ry = (cr * fy + sr * fx) * RFloat(0x00D833C8);
            CTaskVec4* pP = MatrixPosPtr(pPed);
            void* pMem = TaskPoolAllocRaw();
            if (!pMem) return nullptr;
            int32_t speed = RandRangeI(15, 40);
            return CallMethod<CTask*>(0x009B7B80, pMem, GetPedVeh(pPed), 0, 8, 2, speed, pP->x + rx, pP->y + ry, pP->z, 0, 4, 20, RFloat(0x00EBDED4), 30, 20, 1);
        }
        if (Field<uint32_t>(pPed, 0x26C) & 0x08000000u) {
            void* pMem = TaskPoolAllocRaw();
            return pMem ? CallMethod<CTask*>(0x00A2C920, pMem, GetPedVeh(pPed), 0, 0.0f, 0) : nullptr;
        }
        return nullptr;
    }
    if (subType == 0x2CA || subType == 0x2DE) return CreateFirstSubTaskVirt(this, pPed);
    if (subType == 0x2E2) return createSub(this, 0x390, pPed);
    if (subType == 0x3FC || subType == 0x410) return createSub(this, 0xCB, pPed);
    if (subType == 0xCB || subType == 0x76D) {
        void* pDm = CallMethod<void*>(0x008A6530, GetPedIntel(pPed));
        if ((Field<uint32_t>(pDm, 0x8F4) & 0x600u) == 0x400u) {
            void* pMem = TaskPoolAllocRaw();
            return pMem ? CallMethod<CTask*>(0x00A75440, pMem, m_pTargetPed, MatrixPosPtr(m_pTargetPed), 1, 1, 0.0f) : nullptr;
        }
    }
    return nullptr;
}

CTask* CTaskComplexCombatInvestigateSubtask::ControlSubTask_Impl(CPed* pPed) {
    void* pSub25C = CallMethod<void*>(0x009C4300, GetPedIntel(pPed), 1);
    void* pMgr = GetOrCreateDecisionMakerMgr();
    void* pDm = CallMethod<void*>(0x00B5B580, pMgr, Field<int32_t>(GetPedIntel(pPed), 0xD8));
    auto createSub = reinterpret_cast<CTask*(__thiscall*)(void*, int32_t, CPed*)>((*reinterpret_cast<void***>(this))[25]);

    if ((Field<uint32_t>(pDm, 0x8F4) & 0x180u) == 0x100u) {
        void* pCombat = CallMethod<void*>(0x00426850, PtrAt(GetPedIntel(pPed), 0x44), 0x76C);
        if (pCombat && DistSq3(*MatrixPosPtr(pPed), Field<CTaskVec4>(pCombat, 0x20)) > RFloat(0x00EBE3BC) &&
            CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0))
            return createSub(this, 0xCB, pPed);
    }

    if (GetTaskTypeVirt(m_pSubTask) == 0x11D && GetTaskTypeVirt(Field<void*>(m_pSubTask, 0x14)) == 0x3AE) {
        void* pRun = CallMethod<void*>(0x00A1D940, m_pSubTask, pPed);
        if (pRun && CallMethod<int32_t>(0x009F0FD0, pRun) == 2 && Field<int8_t>(pRun, 0x9A) >= 2 &&
            CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0))
            return nullptr;
    }

    if (m_nCornerState == 4) {
        void* pRun = CallMethod<void*>(0x00A1D940, m_pSubTask, pPed);
        void* pWeap = pRun ? GetPedWeaponObj(pPed) : nullptr;
        if (pRun && GetTaskTypeVirt(pRun) == 0x3AE && pWeap &&
            ((Field<uint32_t>(GetWeaponInfo(Field<int32_t>(pWeap, 0x18)), 0x20) >> 5) & 1)) {
            CTaskVec4 vPrev{}, vCurr{}, vNext{};
            if (CallMethod<bool>(0x009F23B0, pRun, pPed, &vPrev, &vCurr, 0) &&
                CallMethod<bool>(0x009F23B0, pRun, pPed, &vCurr, &vNext, 1) &&
                CallMethod<float>(0x00444270, &m_vLastCornerPos, &vCurr) > RFloat(0x00D57060) &&
                CallMethod<float>(0x00444270, MatrixPosPtr(pPed), &vCurr) < RFloat(0x00D5A154)) {
                int32_t idx = Field<int8_t>(pRun, 0x98);
                bool bDoorCorner = false;
                if (idx + 1 < CallMethod<int32_t>(0x009F0BA0, pRun)) {
                    int32_t i2 = Field<int8_t>(pRun, 0x98);
                    bDoorCorner = ((Field<uint16_t>(pRun, 0x78 + i2 * 4) & 0x200) != 0) ||
                                  ((Field<uint16_t>(pRun, 0x7C + i2 * 4) & 0x200) != 0);
                }
                CTaskVec4 d1{vCurr.x - vPrev.x, vCurr.y - vPrev.y, 0.0f, 0.0f};
                CTaskVec4 d2{vNext.x - vCurr.x, vNext.y - vCurr.y, 0.0f, 0.0f};
                CallMethod<void>(0x0042F5D0, &d1);
                CallMethod<void>(0x0042F5D0, &d2);
                float dot = d2.x * d1.x + d2.y * d1.y + d2.z * d1.z;
                if (bDoorCorner || dot < RFloat(0x00EBE688)) {
                    m_vLastCornerPos = vCurr;
                    bool bClear = bDoorCorner;
                    if (!bClear) {
                        CTaskVec4 vProbe{vNext.x + StaticRef<float>(0x0108A330), vNext.y + StaticRef<float>(0x0108A334), vNext.z + StaticRef<float>(0x0108A338), 0.0f};
                        bClear = !Call<bool>(0x009933E0, MatrixPosPtr(pPed), &vProbe, pPed, 0x8E, 0, 1);
                    }
                    if (bClear && CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
                        m_nCornerState = 5;
                        void* pMem = TaskPoolAllocRaw();
                        return pMem ? CallMethod<CTask*>(0x00A0E630, pMem, 3, &vCurr, nullptr, &vNext, RFloat(0x00D84EB0), RFloat(0x00D84EB4), 1) : nullptr;
                    }
                }
            }
        }
    }

    if (m_pTargetPed && pSub25C && !(m_nFlags & 3)) {
        CEntity* pVeh = CallMethod<CEntity*>(0x00C88660, pSub25C, m_pTargetPed);
        if (pVeh) {
            CVehicle* pTVeh = GetPedVeh(m_pTargetPed);
            if (!(pTVeh && IsPedInVeh(m_pTargetPed) && static_cast<void*>(pTVeh) == static_cast<void*>(pVeh)) &&
                Call<bool>(0x008E9980, pPed, MatrixPosPtr(pVeh), 0, pVeh, 0, 0, 0) &&
                CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
                if (m_pInvestigateVehicle) CleanUpRef(m_pInvestigateVehicle, &m_pInvestigateVehicle);
                m_pInvestigateVehicle = pVeh;
                RegisterRef(pVeh, &m_pInvestigateVehicle);
                m_nFlags |= 1;
                m_fSearchTimer = RandRangeF(RFloat(0x00D85DB0), RFloat(0x00DCC5EC)) * RFloat(0x00D50978);
                return createSub(this, 0x782, pPed);
            }
        }
    }

    if (m_fSearchTimer > 0.0f) {
        m_fSearchTimer -= GameTimeStep();
        if (m_fSearchTimer <= 0.0f && AbortTaskFlagged(m_pSubTask, pPed, 1, nullptr))
            return CreateNextSubTaskVirt(this, pPed);
    }
    return m_pSubTask;
}

CTaskComplexCombatPersueInCarSubtask* CTaskComplexCombatPersueInCarSubtask::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A76270, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexCombatPersueInCarSubtask::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A76210, pMem, m_pTargetPed) : nullptr;
}

eTaskType CTaskComplexCombatPersueInCarSubtask::GetTaskType_Impl() { return TASK_COMPLEX_COMBAT_PERSUE_IN_CAR_SUBTASK; }

int32_t CTaskComplexCombatPersueInCarSubtask::SelectInitialSubTaskType_Impl(CPed* pPed, int32_t /*decisionResponse*/) {
    m_fExitDelayTimer = 0.0f;
    CVehicle* pVeh = GetPedVeh(pPed);
    if (pVeh && IsPedInVeh(pPed)) {
        m_pPursuitVehicle = pVeh;
        RegisterRef(pVeh, &m_pPursuitVehicle);
        return 0x2D4;
    }
    return 0x2DE;
}

int32_t CTaskComplexCombatPersueInCarSubtask::HandleCombatEvent_Impl(CPed* pTarget, CPed* /*pPed*/) {
    switch (GetTaskTypeVirt(m_pSubTask)) {
    case 714: case 734: case 738: return 2;
    case 740:
        CallMethod<void>(0x00A9AA60, m_pSubTask, pTarget, 0);
        return 0;
    default: return 1;
    }
}

CTask* CTaskComplexCombatPersueInCarSubtask::CreateNextSubTask_Impl(CPed* pPed) {
    if (!m_pTargetPed) return nullptr;
    m_fExitDelayTimer = 0.0f;
    auto createSub = reinterpret_cast<CTask*(__thiscall*)(void*, int32_t, CPed*)>((*reinterpret_cast<void***>(this))[25]);
    switch (GetTaskTypeVirt(m_pSubTask)) {
    case 710: { // 0x2C6
        if (Field<uint32_t>(pPed, 0x26C) & 0x08000000u) {
            void* pMem = TaskPoolAllocRaw();
            return pMem ? CallMethod<CTask*>(0x00454360, pMem, 0, 1, 0, 0) : nullptr;
        }
        void* pMem = TaskPoolAllocRaw();
        return pMem ? CallMethod<CTask*>(0x009B7F60, pMem, GetPedVeh(pPed), 1, 1000) : nullptr;
    }
    case 714: case 738: { // 0x2CA, 0x2E2
        CVehicle* pVeh = GetPedVeh(pPed);
        if (IsPedInVeh(pPed) && pVeh) {
            void* pMem = TaskPoolAllocRaw();
            if (!pMem) return nullptr;
            if (CallMethod<bool>(0x009C5D60, pVeh, pPed)) {
                int32_t mode = (Core::GameCRT::Rand() < 0x3FFF) ? 22 : 9;
                return CallMethod<CTask*>(0x009B7F60, pMem, GetPedVeh(pPed), mode, 1000);
            }
            return CallMethod<CTask*>(0x009B79A0, pMem, GetPedVeh(pPed));
        }
        SayAmbientSpeech(pPed, "LEAVE_CAR_BEGIN_SEARCH");
        m_nFinishReason = 5;
        return nullptr;
    }
    case 723: // 0x2D3
        if (Field<uint32_t>(pPed, 0x26C) & 0x08000000u) {
            void* pMem = TaskPoolAllocRaw();
            return pMem ? CallMethod<CTask*>(0x00454360, pMem, 0, 1, 0, 0) : nullptr;
        }
        return createSub(this, 0x2D4, pPed);
    case 734: { // 0x2DE
        CVehicle* pVeh = GetPedVeh(pPed);
        if (!pVeh || !IsPedInVeh(pPed)) return nullptr;
        if (Field<CPed*>(pVeh, 0xFA0) == pPed) return createSub(this, 0x2D4, pPed);
        void* pMem = TaskPoolAllocRaw();
        CTask* pTask = pMem ? CallMethod<CTask*>(0x009B79A0, pMem, GetPedVeh(pPed)) : nullptr;
        if (pTask) Field<uint8_t>(pTask, 0x48) = 0;
        return pTask;
    }
    case 740: { // 0x2E4
        void* pMem = TaskPoolAllocRaw();
        return pMem ? CallMethod<CTask*>(0x009B79A0, pMem, GetPedVeh(pPed)) : nullptr;
    }
    default:
        return nullptr;
    }
}

CTask* CTaskComplexCombatPersueInCarSubtask::ControlSubTask_Impl(CPed* pPed) {
    uint8_t bOrigForce = m_bForceCloseRange;
    m_bWasCloseRange = (bOrigForce || m_bWasCloseRange) ? 1 : 0;
    m_bForceCloseRange = 0;
    if (!m_pTargetPed || !m_pPursuitVehicle) {
        return AbortTaskFlagged(m_pSubTask, pPed, 0, nullptr) ? nullptr : m_pSubTask;
    }
    auto createSub = reinterpret_cast<CTask*(__thiscall*)(void*, int32_t, CPed*)>((*reinterpret_cast<void***>(this))[25]);
    int32_t subType = GetTaskTypeVirt(m_pSubTask);
    if (subType == 0x2DE) {
        uint8_t bAbort = 0;
        if (!CallMethod<bool>(0x00A762F0, this, pPed, m_pPursuitVehicle, &bAbort) && !bAbort &&
            CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
            m_fExitDelayTimer = 0.0f;
            return CallMethod<CTask*>(0x00A87BB0, this, pPed);
        }
    }

    uint8_t bSpeedLowFlag = 0;
    subType = GetTaskTypeVirt(m_pSubTask);
    if (subType == 0x2C7) {
        if (Call<int32_t>(0x00A76430, pPed, GetPedVeh(pPed)) == 0 &&
            CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
            m_fExitDelayTimer = 0.0f;
            return createSub(this, 0x2D4, pPed);
        }
    } else if (subType == 0x2D4 || subType == 0x2D5 || subType == 0x2E4 || subType == 0x2C6) {
        CVehicle* pPedVeh = GetPedVeh(pPed);
        CPed* pDriver = Field<CPed*>(pPedVeh, 0xFA0);
        bool bHostileDriver = (pDriver == m_pTargetPed) || (pDriver && CallMethod<bool>(0x009C4FC0, GetPedIntel(pPed), pDriver, 1));
        void* pGrp = CallMethod<void*>(0x0089DD80, pPed);
        bool bIsFollower = pGrp && (CallMethod<CPed*>(0x00A66B40, PtrAt(pGrp, 8)) != pPed);
        bool bTargetStandingOnCar = (Field<uint8_t>(pPed, 0xA70) == 1 && pPedVeh &&
                                     Field<int32_t>(pPedVeh, 0x1354) == 2 &&
                                     Field<CVehicle*>(m_pTargetPed, 0xAC0) == pPedVeh);
        bool bDriverDeadOrMissing = false;
        if (Field<uint8_t>(pPed, 0xA70) == 1) {
            CPed* pD = Field<CPed*>(pPedVeh, 0xFA0);
            if ((!pD || Field<uint8_t>(pD, 0x211) != 0) && !CallMethod<bool>(0x009C5D60, pPedVeh, pPed))
                bDriverDeadOrMissing = true;
        }
        if (Field<int32_t>(pPedVeh, 0x1354) == 4) {
            if (bDriverDeadOrMissing) {
                bool bOk = CallMethod<int32_t>(0x009C5570, pPedVeh) > 0;
                if (!bOk) {
                    CTaskVec4 vel{}; GetVelocityVirt(pPedVeh, &vel);
                    bOk = (vel.x * vel.x + vel.y * vel.y + vel.z * vel.z) < RFloat(0x00D50398);
                }
                bDriverDeadOrMissing = bOk;
            }
        }

        if (subType == 0x2D4 && Call<int32_t>(0x00A76430, pPed, pPedVeh) > 0) {
            if (CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
                m_fExitDelayTimer = 0.0f;
                void* pMem = TaskPoolAllocRaw();
                return pMem ? CallMethod<CTask*>(0x009B7AE0, pMem, m_pPursuitVehicle, 0, 0, 0) : nullptr;
            }
        } else if (!bIsFollower &&
                   ((Field<uint32_t>(pPed, 0x26C) & 0x08000000u) || bDriverDeadOrMissing || bHostileDriver || bTargetStandingOnCar)) {
            bool bWantLeave = false;
            bool bTargetInCar = false;
            if (GetPedVeh(m_pTargetPed) && IsPedInVeh(m_pTargetPed)) {
                bTargetInCar = true;
                CTaskVec4 vel{}; GetVelocityVirt(GetPedVeh(m_pTargetPed), &vel);
                bool bSlow = (vel.x * vel.x + vel.y * vel.y + vel.z * vel.z) < RFloat(0x00DCB2A0);
                if (bSlow) {
                    float dSq = CallMethod<float>(0x00444270, MatrixPosPtr(m_pTargetPed), MatrixPosPtr(pPed));
                    bWantLeave = (dSq < RFloat(0x00D5D694));
                }
                if (Field<int32_t>(Field<void*>(pPed, 0x21C), 0x12C) == 2) {
                    CallMethod<void>(0x0089E010, pPed, "MEGAPHONE_PED_CLEAR_STREET", RFloat(0x00DCE034), 0, 0);
                    if (!bSlow) {
                        void* pTV = CallMethod<void*>(0x00426AB0, m_pTargetPed);
                        if (pTV && Field<int32_t>(pTV, 0x1354) != 4 && Field<int32_t>(pTV, 0x1354) != 2) {
                            void* pW = CallMethod<void*>(0x004389D0, m_pTargetPed);
                            const char* line = (pW && CallMethod<int32_t>(0x00920FF0, pW) >= 3) ? "PULL_OVER_WARNING" : "PULL_OVER";
                            CallMethod<void>(0x0089E010, pPed, line, RFloat(0x00DCE034), 0, 0);
                        }
                    }
                }
                if (bWantLeave) {
                    m_fExitDelayTimer += GameTimeStep();
                    float baseT = CallMethod<bool>(0x009C5D60, GetPedVeh(pPed), pPed) ? RFloat(0x00D8C4D8) : RFloat(0x00DCD0EC);
                    float limit = static_cast<float>(Field<uint16_t>(pPed, 0x2C)) * RFloat(0x00EBE17C) * RFloat(0x00EBDFB4) + baseT;
                    if (m_fExitDelayTimer < limit || CallMethod<bool>(0x00A58AE0, PtrAt(pPed, 0x580))) {
                        if (Field<int32_t>(Field<void*>(pPed, 0x21C), 0x12C) == 2) {
                            CVehicle* pTV = GetPedVeh(m_pTargetPed);
                            if (pTV && CallMethod<bool>(0x00AEA900, PtrAt(pTV, 0x260)))
                                CallMethod<void>(0x0089E010, pPed, "GET_OUT_OF_CAR_MEGAPHONE", RFloat(0x00DCE034), 0, 0);
                        }
                        bWantLeave = false;
                    }
                } else {
                    m_fExitDelayTimer = 0.0f;
                }
            } else {
                void* pSub25C = CallMethod<void*>(0x009C4300, GetPedIntel(pPed), 1);
                int32_t los = pSub25C ? CallMethod<int32_t>(0x00C88930, pSub25C, m_pTargetPed) : 1;
                float leaveDist = CallMethod<bool>(0x009AB640, PtrAt(m_pTargetPed, 0x2B0), 1) ? RFloat(0x00D50978) : RFloat(0x00D7E2BC);
                if (bOrigForce || (Field<uint8_t>(GetPedVeh(pPed), 0xF6F) & 0x10))
                    leaveDist = RFloat(0x00D8DDC8);
                float dSq = CallMethod<float>(0x00444270, MatrixPosPtr(m_pTargetPed), MatrixPosPtr(pPed));
                bool bCloseDriver = (los != 2 && CallMethod<bool>(0x009C5D60, GetPedVeh(pPed), pPed) && dSq < leaveDist * leaveDist);
                bool bNoActiveDriver = false;
                if (!CallMethod<bool>(0x009C5D60, GetPedVeh(pPed), pPed)) {
                    CPed* pD = Field<CPed*>(GetPedVeh(pPed), 0xFA0);
                    if (!pD || Field<uint8_t>(pD, 0x211) != 0) bNoActiveDriver = true;
                    else if (CallMethod<bool>(0x00426910, PtrAt(GetPedIntel(pD), 0x2E0), 0x2E2, 0) &&
                             CallMethod<uint32_t>(0x009A48C0, PtrAt(GetPedIntel(pD), 0x2E0), 0x2E2, 5) >= 11u)
                        bNoActiveDriver = true;
                }
                bool bCopHitTarget = (Field<int32_t>(Field<void*>(pPed, 0x21C), 0x12C) == 2 &&
                                      CallMethod<bool>(0x009C5D60, GetPedVeh(pPed), pPed) &&
                                      Field<CPed*>(GetPedVeh(pPed), 0x1E4) == m_pTargetPed);
                bWantLeave = bCloseDriver || bNoActiveDriver || bCopHitTarget;
                bSpeedLowFlag = (dSq < RFloat(0x00EBE470)) ? 1 : 0;
                int32_t seat = CallMethod<int32_t>(0x009C6E40, GetPedVeh(pPed), pPed);
                if (bWantLeave) {
                    if (seat == 1 || seat == 3) {
                        m_fExitDelayTimer += GameTimeStep();
                        float lim = static_cast<float>(Field<uint16_t>(pPed, 0x2C)) * RFloat(0x00EBE17C) * RFloat(0x00DCB2A4);
                        if (m_fExitDelayTimer < lim) bWantLeave = false;
                    } else if (seat == 0) {
                        if (CallMethod<bool>(0x004483E0, pPed, "MEGAPHONE_FOOT_PURSUIT", 0, 0, 0, -1, 0, 0, 1.0f, 0) ||
                            CallMethod<bool>(0x00A58AE0, PtrAt(pPed, 0x580)))
                            bWantLeave = false;
                    }
                } else {
                    m_fExitDelayTimer = 0.0f;
                }
            }

            bool bForceExit = bHostileDriver || bDriverDeadOrMissing || bTargetStandingOnCar ||
                              !GetPedVeh(pPed) || CallMethod<bool>(0x009CA620, GetPedVeh(pPed)) ||
                              CallMethod<bool>(0x009CA600, GetPedVeh(pPed)) ||
                              !CallMethod<bool>(0x008AEFE0, PtrAt(GetPedVeh(pPed), 0x1120), 0);
            if ((bWantLeave || bForceExit) && CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
                CTaskVec4* pTP = MatrixPosPtr(m_pTargetPed);
                CTaskVec4* pPP = MatrixPosPtr(pPed);
                CTaskVec4 vDelta{pTP->x - pPP->x, pTP->y - pPP->y, 0.0f, 0.0f};
                float d2Sq = vDelta.x * vDelta.x + vDelta.y * vDelta.y;
                CallMethod<void>(0x004541F0, &vDelta);
                CTaskVec4* pFwd = MatrixForwardPtr(pPed);
                bool bRam = (!bTargetInCar && d2Sq < RFloat(0x00D8F340) &&
                             (pFwd->x * vDelta.x + pFwd->y * vDelta.y + pFwd->z * vDelta.z) > RFloat(0x00EBE228));
                bool bSwerve = (!bTargetInCar && d2Sq < RFloat(0x00D6ADE8));
                m_fExitDelayTimer = 0.0f;
                bool bTargetArmed = CallMethod<bool>(0x009AB640, PtrAt(m_pTargetPed, 0x2B0), 1);
                bool bIsDrv = CallMethod<bool>(0x009C5D60, GetPedVeh(pPed), pPed);
                if (bIsDrv && bTargetArmed && bRam) {
                    void* pMem = TaskPoolAllocRaw();
                    return pMem ? CallMethod<CTask*>(0x009B7F60, pMem, GetPedVeh(pPed), 0x16, 2000) : nullptr;
                }
                if (bIsDrv && bTargetArmed && bSwerve) {
                    void* pMem = TaskPoolAllocRaw();
                    return pMem ? CallMethod<CTask*>(0x009B7F60, pMem, GetPedVeh(pPed), 9, 2000) : nullptr;
                }
                if (bIsDrv) {
                    CTaskVec4 vel{}; GetVelocityVirt(GetPedVeh(pPed), &vel);
                    if ((vel.x * vel.x + vel.y * vel.y + vel.z * vel.z) > RFloat(0x00D82338)) {
                        void* pMem = TaskPoolAllocRaw();
                        if (!pMem) return nullptr;
                        int32_t act = (Core::GameCRT::Rand() < 0x3FFF) ? 4 : 5;
                        return CallMethod<CTask*>(0x009B7F60, pMem, GetPedVeh(pPed), act, 1000);
                    }
                }
                void* pMem = TaskPoolAllocRaw();
                if (!pMem) return nullptr;
                float delay = static_cast<float>(Field<uint16_t>(pPed, 0x2C)) * RFloat(0x00EBE17C);
                return CallMethod<CTask*>(0x00A2C920, pMem, GetPedVeh(pPed), bHostileDriver ? 0x1C4 : 0x184, delay, 0);
            }
        }

        // Drive-by weapon check
        if (Field<uint32_t>(pPed, 0x26C) & 0x04000000u) {
            int32_t slotIdx = Field<int32_t>(pPed, 0x2C8) + 5;
            void* pWeapInfo = GetWeaponInfo(Field<int32_t>(pPed, 0x2B0 + slotIdx * 12));
            if (pWeapInfo) {
                if (!CallMethod<bool>(0x009252D0, pWeapInfo, pPed)) {
                    if (Field<uint32_t>(pPed, 0x34C) || Field<uint32_t>(pPed, 0x304) || Field<uint32_t>(pPed, 0x31C))
                        CallMethod<void>(0x0089E3E0, pPed);
                }
                if (CallMethod<bool>(0x009252D0, pWeapInfo, pPed)) {
                    bool bCanShoot = true;
                    if (Field<int32_t>(pWeapInfo, 0x04) == 8) {
                        CTaskVec4 vel{}; GetVelocityVirt(GetPedVeh(pPed), &vel);
                        CTaskVec4* pTP = MatrixPosPtr(m_pTargetPed);
                        CTaskVec4* pVP = MatrixPosPtr(GetPedVeh(pPed));
                        CTaskVec4 dir{pTP->x - pVP->x, pTP->y - pVP->y, pTP->z - pVP->z, 0.0f};
                        CallMethod<void>(0x0042F5D0, &dir);
                        CallMethod<void>(0x0042F5D0, &vel);
                        CTaskVec4 velRaw{}; GetVelocityVirt(GetPedVeh(pPed), &velRaw);
                        float spdSq = velRaw.x * velRaw.x + velRaw.y * velRaw.y + velRaw.z * velRaw.z;
                        float dot = vel.x * dir.x + vel.y * dir.y + vel.z * dir.z;
                        if (spdSq <= RFloat(0x00D8F340) || dot > RFloat(0x00D5095C) ||
                            (GetTaskTypeVirt(m_pSubTask) == 0x2D5 && RandRangeF(0.0f, 1.0f) < RFloat(0x00EBE140)))
                            bCanShoot = false;
                    }
                    int32_t curSub = GetTaskTypeVirt(m_pSubTask);
                    if (curSub == 0x2D5) {
                        float range = Field<float>(pWeapInfo, 0x14);
                        if (CVehicle* pV = GetPedVeh(pPed)) {
                            if (Field<int32_t>(ModelInfoAt(Field<int16_t>(pV, 0x2E)), 0xC4) == 0x59)
                                range = RFloat(0x00D8F340);
                        }
                        if (bCanShoot &&
                            CallMethod<float>(0x00444270, MatrixPosPtr(m_pTargetPed), MatrixPosPtr(pPed)) <= range * range &&
                            CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
                            void* pMem = TaskPoolAllocRaw();
                            return pMem ? CallMethod<CTask*>(0x00A98020, pMem, m_pTargetPed, 0, range, static_cast<uint32_t>(Field<uint8_t>(pPed, 0x388)), 8, 0) : nullptr;
                        }
                    } else if (!bCanShoot && curSub == 0x2E4 && CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
                        void* pMem = TaskPoolAllocRaw();
                        return pMem ? CallMethod<CTask*>(0x009B79A0, pMem, GetPedVeh(pPed)) : nullptr;
                    }
                }
            }
        }
    }

    if (GetTaskTypeVirt(m_pSubTask) == 0x2C6) {
        if (Field<int32_t>(Field<void*>(pPed, 0x21C), 0x12C) == 2 &&
            CallMethod<bool>(0x00454450, m_pTargetPed)) {
            void* pW = CallMethod<void*>(0x004389D0, m_pTargetPed);
            if (pW && CallMethod<int32_t>(0x00920FF0, pW) > 0) {
                CTaskVec4 vNode{};
                if (CallMethod<bool>(0x004471C0, reinterpret_cast<void*>(Core::Rebase(0x018A8C00)), MatrixPosPtr(m_pTargetPed), &vNode)) {
                    Field<float>(m_pSubTask, 0x18) = vNode.x;
                    Field<float>(m_pSubTask, 0x1C) = vNode.y;
                    Field<float>(m_pSubTask, 0x20) = vNode.z;
                }
            }
        }
        Field<uint8_t>(m_pSubTask, 0x3B) = (bSpeedLowFlag == 0) ? 0x17 : 0x0F;
    }
    return m_pSubTask;
}

CTaskComplexCombatPullFromCarSubtask* CTaskComplexCombatPullFromCarSubtask::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A765F0, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexCombatPullFromCarSubtask::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A765B0, pMem, m_pTargetPed) : nullptr;
}

eTaskType CTaskComplexCombatPullFromCarSubtask::GetTaskType_Impl() { return TASK_COMPLEX_COMBAT_PULL_FROM_CAR_SUBTASK; }

int32_t CTaskComplexCombatPullFromCarSubtask::SelectInitialSubTaskType_Impl(CPed* /*pPed*/, int32_t /*decisionResponse*/) {
    if (!m_pTargetPed || !GetPedVeh(m_pTargetPed) || !IsPedInVeh(m_pTargetPed)) return 0xC8;
    if (CallMethod<bool>(0x00426910, PtrAt(GetPedIntel(m_pTargetPed), 0x2E0), 0x2E2, 0)) return 0xCB;
    return Call<bool>(0x00AA6E60, m_pTargetPed) ? 0x2DE : 0xCB;
}

CTask* CTaskComplexCombatPullFromCarSubtask::CreateNextSubTask_Impl(CPed* pPed) {
    auto slot24 = reinterpret_cast<int32_t(__thiscall*)(void*, CPed*, int32_t)>((*reinterpret_cast<void***>(this))[24]);
    auto createSub = reinterpret_cast<CTask*(__thiscall*)(void*, int32_t, CPed*)>((*reinterpret_cast<void***>(this))[25]);
    int32_t subType = GetTaskTypeVirt(m_pSubTask);
    if (subType == 0x2DE && slot24(this, pPed, 0xC8) == 0x2DE) {
        m_fCooldownTimer = RFloat(0x00DCD0EC);
        return createSub(this, 0xCB, pPed);
    }
    if (subType == 0x2DE && IsPedInVeh(pPed) && m_pParentTask && GetTaskTypeVirt(m_pParentTask) == 0x76C) {
        uint32_t flags = Field<uint32_t>(m_pParentTask, 0x60);
        if ((flags >> 17) & 1) Field<uint32_t>(m_pParentTask, 0x60) = (flags & ~0x00020000u) | 8u;
    }
    return nullptr;
}

CTask* CTaskComplexCombatPullFromCarSubtask::ControlSubTask_Impl(CPed* pPed) {
    if (m_fCooldownTimer > 0.0f) m_fCooldownTimer -= GameTimeStep();
    if (!m_pTargetPed || !GetPedVeh(m_pTargetPed) || !IsPedInVeh(m_pTargetPed)) {
        return AbortTaskFlagged(m_pSubTask, pPed, 1, nullptr) ? nullptr : m_pSubTask;
    }
    if (GetTaskTypeVirt(m_pSubTask) == 0x2DE) {
        int32_t curSeat = Field<int32_t>(m_pSubTask, 0x24);
        if (curSeat != CallMethod<int32_t>(0x009C6E40, GetPedVeh(m_pTargetPed), m_pTargetPed) &&
            CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
            void* pMem = TaskPoolAllocRaw();
            if (!pMem) return nullptr;
            int32_t seat = CallMethod<int32_t>(0x009C6E40, GetPedVeh(m_pTargetPed), m_pTargetPed);
            return CallMethod<CTask*>(0x00A2BCF0, pMem, GetPedVeh(m_pTargetPed), seat, 0x15, 0x200000, 0.0f);
        }
    }

    bool bWanted1 = false;
    if (m_pTargetPed && CallMethod<bool>(0x00454450, m_pTargetPed)) {
        void* pW = CallMethod<void*>(0x004389D0, m_pTargetPed);
        if (pW && CallMethod<int32_t>(0x00920FF0, pW) == 1) bWanted1 = true;
    }
    if (m_pTargetPed && IsPedInVeh(m_pTargetPed) && GetPedVeh(m_pTargetPed) &&
        CallMethod<bool>(0x00AEA900, PtrAt(GetPedVeh(m_pTargetPed), 0x260)) &&
        Field<int32_t>(Field<void*>(pPed, 0x21C), 0x12C) == 2) {
        SayAmbientSpeech(pPed, bWanted1 ? "GET_OUT_OF_CAR" : "GET_OUT_OF_CAR_SHOUT");
    }

    if (m_fCooldownTimer <= 0.0f) {
        int32_t expected = (CallMethod<bool>(0x009AB640, PtrAt(pPed, 0x2B0), 1) || Call<bool>(0x00AA6E60, m_pTargetPed)) ? 0xCB : 0x2DE;
        if (GetTaskTypeVirt(m_pSubTask) == expected && CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0))
            return CreateFirstSubTaskVirt(this, pPed);
    }
    if (!Call<bool>(0x00A75890, pPed, m_pTargetPed) && CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0))
        return nullptr;
    return m_pSubTask;
}

CTaskComplexCombatRetreatSubtask* CTaskComplexCombatRetreatSubtask::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A75EE0, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexCombatRetreatSubtask::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    CTask* pClone = pMem ? CallMethod<CTask*>(0x00A75E60, pMem, m_pTargetPed) : nullptr;
    if (pClone) Field<uint8_t>(pClone, 0x69) = m_bPlayPanicSpeech;
    return pClone;
}

eTaskType CTaskComplexCombatRetreatSubtask::GetTaskType_Impl() { return TASK_COMPLEX_COMBAT_RETREAT_SUBTASK; }

bool CTaskComplexCombatRetreatSubtask::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (!AbortTaskFlagged(m_pSubTask, pPed, priority, pEvent)) return false;
    if (pEvent) {
        CEntity* pSrc = EventGetSourceEntityVirt(pEvent);
        if (pSrc && IsEntityPed(pSrc) && IsPedPlayerVirt(pSrc)) {
            void* pIntel = GetPedIntel(pPed);
            auto getSlot8 = reinterpret_cast<void*(__thiscall*)(void*)>((*reinterpret_cast<void***>(pIntel))[0x20 / 4]);
            if (Field<uint32_t>(getSlot8(pIntel), 0x08) != 0 && m_pTargetPed &&
                Field<int32_t>(Field<void*>(m_pTargetPed, 0x21C), 0x12C) == 2) {
                SayAmbientSpeech(m_pTargetPed, "GOOD_CITIZEN");
            }
        }
    }
    CallMethod<void>(0x008D9E40, m_aNavPathHelper);
    CallMethod<void>(0x0089DC70, pPed);
    return true;
}

CTask* CTaskComplexCombatRetreatSubtask::CreateNextSubTask_Impl(CPed* pPed) {
    if (!m_pTargetPed) return nullptr;
    CallMethod<void>(0x008A70C0, pPed, 0, -1);
    return CreateFirstSubTaskVirt(this, pPed);
}

int32_t CTaskComplexCombatRetreatSubtask::SetTargetPed_Impl(CPed* pTarget, CPed* /*pPed*/) {
    if (m_pTargetPed) CleanUpRef(m_pTargetPed, &m_pTargetPed);
    m_pTargetPed = pTarget;
    if (pTarget) RegisterRef(pTarget, &m_pTargetPed);
    return 0;
}

int32_t CTaskComplexCombatRetreatSubtask::SelectInitialSubTaskType_Impl(CPed* pPed, int32_t /*decisionResponse*/) {
    if (!m_bInitPos) {
        m_fProgressCheckTimer = RFloat(0x00D8DB48);
        m_vLastCheckPos = *MatrixPosPtr(pPed);
        m_bInitPos = 1;
    }
    if (IsPedInVeh(pPed) && GetPedVeh(pPed)) return 0x2D6;

    bool bCanCower = false;
    if (Field<void*>(pPed, 0xB0) && Field<int32_t>(pPed, 0xB8) > 0 &&
        !Field<void*>(pPed, 0xAC0) && NetworkMode() != 2) {
        int32_t count = 0;
        CPed** pList = reinterpret_cast<CPed**>(PtrAt(GetPedIntel(pPed), 0x168));
        for (int32_t i = 0; i < 16; ++i) {
            CPed* pO = pList[i];
            if (pO && pO != pPed && Field<void*>(pO, 0xB0) && Field<int32_t>(pO, 0xB8) > 0) {
                void* pTree = PtrAt(GetPedIntel(pO), 0x2E0);
                if (CallMethod<bool>(0x00426910, pTree, 0x770, 0) && !CallMethod<bool>(0x00426910, pTree, 0x420, 0))
                    ++count;
            }
        }
        bCanCower = (count >= 2);
    }
    if (m_fCowerTimer > 0.0f || (Field<uint32_t>(pPed, 0x264) & 0x40000000u)) bCanCower = true;
    bool bAllowCower = (NetworkMode() == 2 && (Field<uint32_t>(pPed, 0x264) & 0x40000000u)) ||
                       (Field<uint8_t>(pPed, 0xA70) == 1 && Field<int32_t>(Field<void*>(pPed, 0x21C), 0x12C) != 2);
    if (bAllowCower && bCanCower) return 0x420;

    uint32_t dmFlags = Field<uint32_t>(CallMethod<void*>(0x008A6530, GetPedIntel(pPed)), 0x8F4);
    if ((dmFlags & 0x1800u) == 0x1000u) return 0x39F;
    if ((dmFlags & 0x1800u) == 0x800u && Call<bool>(0x004D7030, pPed, m_pTargetPed)) return 0x76D;
    if (Call<bool>(0x00A75F20, pPed, m_pTargetPed)) return 0x41E;
    return Call<bool>(0x004D7030, pPed, m_pTargetPed) ? 0x11A : 0x3AE;
}

CTask* CTaskComplexCombatRetreatSubtask::ControlSubTask_Impl(CPed* pPed) {
    Field<uint32_t>(pPed, 0x2A0) |= 0x20u;
    Field<int32_t>(pPed, 0xBB0) = 0x1B9;
    if (!m_pTargetPed) {
        return AbortTaskFlagged(m_pSubTask, pPed, 1, nullptr) ? nullptr : m_pSubTask;
    }

    auto createSub = reinterpret_cast<CTask*(__thiscall*)(void*, int32_t, CPed*)>((*reinterpret_cast<void***>(this))[25]);
    void* pLookTask = CallMethod<void*>(0x00426850, PtrAt(GetPedIntel(pPed), 0x44), 0x123);
    if ((!pLookTask || !CallMethod<bool>(0x00980300, pLookTask)) &&
        DistSq3(*MatrixPosPtr(m_pTargetPed), *MatrixPosPtr(pPed)) < RFloat(0x00D8DCEC)) {
        RequestLookAt(pPed, "CombatRetreatSubtask", m_pTargetPed);
    }

    bool bInCar = IsPedInVeh(pPed) && GetPedVeh(pPed) != nullptr;
    if (((m_nRetreatState != 5 && m_nRetreatState != 7) && bInCar) || (m_nRetreatState == 5 && !IsPedInVeh(pPed))) {
        if (AbortTaskFlagged(m_pSubTask, pPed, 1, nullptr)) return createSub(this, 0x3AE, pPed);
    }

    if (m_nRetreatState == 4) {
        if (!Call<bool>(0x004D7030, pPed, m_pTargetPed) && CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0))
            return createSub(this, 0x3AE, pPed);
        CallMethod<void>(0x0089D130, pPed, MatrixPosPtr(m_pTargetPed));
        return m_pSubTask;
    }
    if (m_nRetreatState == 2) {
        m_fReevalTimer -= GameTimeStep();
        if (m_fReevalTimer <= 0.0f || !Call<bool>(0x00A75F20, pPed, m_pTargetPed)) {
            if (CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
                CallMethod<void>(0x008A70C0, pPed, 0, -1);
                return createSub(this, 0x3AE, pPed);
            }
        }
        return m_pSubTask;
    }
    if (m_nRetreatState == 1) {
        void* pCov = Field<void*>(pPed, 0xD78);
        if (!pCov || ((Field<uint32_t>(pCov, 0) >> 11) & 1) || CallMethod<bool>(0x00C68AA0, pCov) ||
            !Call<bool>(0x00A74AD0, pCov, MatrixPosPtr(m_pTargetPed))) {
            if (CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
                CallMethod<void>(0x008A70C0, pPed, 0, -1);
                return createSub(this, 0x3AE, pPed);
            }
        }
        return m_pSubTask;
    }
    if (m_nRetreatState == 5) {
        if (bInCar && !CallMethod<bool>(0x009C5D60, GetPedVeh(pPed), pPed)) {
            CPed* pD = Field<CPed*>(GetPedVeh(pPed), 0xFA0);
            if (!pD || CallMethod<bool>(0x00426910, PtrAt(GetPedIntel(pD), 0x2E0), 0x2E2, 0) || Field<uint8_t>(pD, 0x211) != 0) {
                if (CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
                    void* pMem = TaskPoolAllocRaw();
                    return pMem ? CallMethod<CTask*>(0x00454360, pMem, 0, 1, 0, 0) : nullptr;
                }
            }
        }
        bool bMoving = false;
        if (bInCar) {
            CTaskVec4 v1{}, v2{};
            GetVelocityVirt(GetPedVeh(pPed), &v1);
            GetVelocityVirt(GetPedVeh(pPed), &v2);
            bMoving = (v1.x * v2.x + v1.y * v2.y) >= RFloat(0x00D8EB44);
        }
        if (bMoving) {
            if (GetTaskTypeVirt(m_pSubTask) == 0x2D5) {
                float c = RFloat(0x00D8DCE4);
                m_fStuckInCarTimer = static_cast<float>(Field<uint16_t>(pPed, 0x2C)) * RFloat(0x00EBE17C) * c + c;
            } else {
                m_fStuckInCarTimer = RFloat(0x00D82338);
            }
        } else {
            m_fStuckInCarTimer -= GameTimeStep();
        }
        if (Field<uint32_t>(pPed, 0x26C) & 0x08000000u) {
            CVehicle* pV = GetPedVeh(pPed);
            if (!pV || CallMethod<bool>(0x009CA600, pV) || CallMethod<bool>(0x009CA620, pV) || m_fStuckInCarTimer <= 0.0f) {
                if (CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
                    void* pMem = TaskPoolAllocRaw();
                    return pMem ? CallMethod<CTask*>(0x00454360, pMem, 0, 1, 0, 0) : nullptr;
                }
            }
        }
        return m_pSubTask;
    }
    if (m_nRetreatState == 6) {
        m_fCowerTimer -= GameTimeStep();
        m_fReevalTimer -= GameTimeStep();
        if (m_fReevalTimer <= 0.0f) {
            m_fReevalTimer = RandRangeF(RFloat(0x00DCA2A8), RFloat(0x00EBDFD4)) * RFloat(0x00D5829C);
            auto slot24 = reinterpret_cast<int32_t(__thiscall*)(void*, CPed*, int32_t)>((*reinterpret_cast<void***>(this))[24]);
            int32_t nextT = slot24(this, pPed, 0xC8);
            if (nextT != 0x420 && CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0))
                return createSub(this, nextT, pPed);
        }
        return m_pSubTask;
    }
    if (m_nRetreatState != 0) return m_pSubTask;

    if (Field<uint8_t>(ModelInfoAt(Field<int16_t>(pPed, 0x2E)), 0xEE) < 3 && m_bPlayPanicSpeech &&
        RandRangeF(0.0f, 1.0f) < RFloat(0x00DC9290)) {
        SayAmbientSpeech(pPed, "PANIC", StaticRef<uint32_t>(0x016620C4), 0, 1, -1, 0, 0, 1.0f, 0);
    }
    if (GetTaskTypeVirt(m_pSubTask) == 0x11D) {
        int32_t mbr = 3;
        if (m_pTargetPed &&
            CallMethod<float>(0x00444270, MatrixPosPtr(m_pTargetPed), MatrixPosPtr(pPed)) < RFloat(0x00EBE5AC) &&
            Field<uint8_t>(ModelInfoAt(Field<int16_t>(pPed, 0x2E)), 0xEF) > 1)
            mbr = 4;
        CallMethod<void>(0x00A1DBA0, m_pSubTask, pPed, mbr);
    }

    m_fProgressCheckTimer -= GameTimeStep();
    if (CallMethod<float>(0x00444270, &m_vLastCheckPos, MatrixPosPtr(pPed)) > RFloat(0x00D6ADE8)) {
        m_fProgressCheckTimer = RFloat(0x00D8DB48);
        m_vLastCheckPos = *MatrixPosPtr(pPed);
    } else if (m_fProgressCheckTimer <= 0.0f && CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
        m_fProgressCheckTimer = RFloat(0x00D8DB48);
        m_vLastCheckPos = *MatrixPosPtr(pPed);
        m_fCowerTimer = RFloat(0x00D50978);
        return createSub(this, 0x420, pPed);
    }

    if (m_fReevalTimer > 0.0f) {
        m_fReevalTimer -= GameTimeStep();
        if (m_fReevalTimer <= 0.0f) {
            m_fReevalTimer = RandRangeF(RFloat(0x00DCA2A8), RFloat(0x00EBDFD4)) * RFloat(0x00D5829C);
            if (GetTaskTypeVirt(m_pSubTask) != 0x11D) {
                if (CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0))
                    return CreateNextSubTaskVirt(this, pPed);
            } else {
                uint32_t dmFlags = Field<uint32_t>(CallMethod<void*>(0x008A6530, GetPedIntel(pPed)), 0x8F4);
                if ((dmFlags & 0x1800u) == 0x800u && !Field<void*>(pPed, 0xD78) &&
                    (Call<bool>(0x004D7030, pPed, m_pTargetPed) || Call<bool>(0x004D7030, pPed, m_pTargetPed))) {
                    if (CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0))
                        return CreateNextSubTaskVirt(this, pPed);
                } else if (GetTaskTypeVirt(m_pSubTask) == 0x11D &&
                           CallMethod<int32_t>(0x004486A0, m_pSubTask) == 0x3AE &&
                           ((Field<uint32_t>(m_pSubTask, 0xD8) >> 5) & 1)) {
                    CTaskVec4 vNewTarget{};
                    if (CallMethod<bool>(0x00A84930, this, pPed, &vNewTarget))
                        CallMethod<void>(0x00A1DAC0, m_pSubTask, pPed, &vNewTarget, 0);
                }
            }
        }
    }

    if (m_aNavPathHelper[0] != 0) {
        void* pCov = Field<void*>(pPed, 0xD78);
        if (!pCov || (CallMethod<bool>(0x00A74AB0, pCov) && Field<CPed*>(pCov, 0x14) != pPed)) {
            CallMethod<void>(0x0089DC70, pPed);
            CallMethod<void>(0x008D9E40, m_aNavPathHelper);
            m_fCoverSearchCooldown = RandRangeF(RFloat(0x00D85DB0), RFloat(0x00DCC5EC));
        } else {
            int32_t res = 0; float dist = 0.0f; CTaskVec4 vEnd{};
            if (!CallMethod<bool>(0x008DA060, m_aNavPathHelper, &res, &dist, &vEnd, 0, 0)) return m_pSubTask;
            if (res == 1) {
                m_fCoverSearchCooldown = RandRangeF(RFloat(0x00D85DB0), RFloat(0x00DCC5EC));
                float direct2 = CallMethod<float>(0x00426730, &vEnd, MatrixPosPtr(pPed)) * 2.0f;
                if (direct2 >= dist && CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
                    CallMethod<void>(0x00C688E0, Field<void*>(pPed, 0xD78), pPed);
                    void* pMoveMem = TaskPoolAllocRaw();
                    CTask* pMove = nullptr;
                    if (pMoveMem) {
                        float mbr = Call<float>(0x00A81670, pPed);
                        pMove = CallMethod<CTask*>(0x009F5B30, pMoveMem, mbr, &vEnd, RFloat(0x00D842DC), RFloat(0x00DCE03C), -1, 1, 0, reinterpret_cast<void*>(Core::Rebase(0x004D7030)), 0.0f, 1);
                    }
                    if (pMove) {
                        Field<uint32_t>(pMove, 0xD8) |= 0x100000u;
                        Field<float>(pMove, 0x60) = RFloat(0x00DCD0EC);
                        Field<float>(pMove, 0x64) = RFloat(0x00EBE00C);
                    }
                    m_nRetreatState = 1;
                    if (GetTaskTypeVirt(m_pSubTask) == 0x11D) {
                        CallMethod<void>(0x00A1DA60, m_pSubTask, pMove);
                        return m_pSubTask;
                    }
                    void* pCtrlMem = TaskPoolAllocRaw();
                    if (!pCtrlMem) return nullptr;
                    void* pSubMem = TaskPoolAllocRaw();
                    CTask* pSub = pSubMem ? CallMethod<CTask*>(0x0097F590, pSubMem, 0, RFloat(0x00EBDED4), 0, 0, 0, 2) : nullptr;
                    return CallMethod<CTask*>(0x00A1D830, pCtrlMem, pMove, pSub, 0, 0.0f);
                }
            }
            CallMethod<void>(0x0089DC70, pPed);
        }
    }

    if (m_fCoverSearchCooldown > 0.0f) m_fCoverSearchCooldown -= GameTimeStep();
    if (m_pTargetPed && CallMethod<bool>(0x009AB640, PtrAt(m_pTargetPed, 0x2B0), 1)) {
        CTaskVec4 vTP = *MatrixPosPtr(m_pTargetPed);
        CTaskVec4* pPP = MatrixPosPtr(pPed);
        CTaskVec4 vDelta{vTP.x - pPP->x, vTP.y - pPP->y, vTP.z - pPP->z, 0.0f};
        float dSq = vDelta.x * vDelta.x + vDelta.y * vDelta.y + vDelta.z * vDelta.z;
        if (dSq > RFloat(0x00EBE3BC) && m_fCoverSearchCooldown <= 0.0f &&
            (Field<uint32_t>(CallMethod<void*>(0x008A6530, GetPedIntel(pPed)), 0x8F4) & 0x1800u) == 0x800u &&
            Field<uint8_t>(ModelInfoAt(Field<int16_t>(pPed, 0x2E)), 0xEE) > 1) {
            CTaskVec4 vCovPos{}, vCovToPed{}, vCovToThreat{}, vExtra{};
            float score = 0.0f;
            if (Call<bool>(0x00A830D0, pPed, &vTP, &vCovPos, &vCovToPed, &vCovToThreat, &score, &vExtra)) {
                void* pCov = Field<void*>(pPed, 0xD78);
                float dot = vCovToPed.x * vDelta.x + vCovToPed.y * vDelta.y + vCovToPed.z * vDelta.z;
                float lenPedSq = vCovToPed.x * vCovToPed.x + vCovToPed.y * vCovToPed.y + vCovToPed.z * vCovToPed.z;
                float lenThrSq = vCovToThreat.x * vCovToThreat.x + vCovToThreat.y * vCovToThreat.y + vCovToThreat.z * vCovToThreat.z;
                if (!((Field<uint32_t>(pCov, 0) >> 11) & 1) && dot < 0.0f &&
                    score > RFloat(0x00DCB2A4) && lenPedSq > RFloat(0x00D57060) &&
                    lenThrSq < RFloat(0x00D8F340) && Call<bool>(0x00A75F20, pPed, m_pTargetPed) &&
                    CallMethod<bool>(0x008D9E70, m_aNavPathHelper, pPed, MatrixPosPtr(pPed), &vCovPos, 0.0f, 0, 0, 0)) {
                    return m_pSubTask;
                }
                CallMethod<void>(0x0089DC70, pPed);
            }
            m_fCoverSearchCooldown = RandRangeF(RFloat(0x00D85DB0), RFloat(0x00DCC5EC));
        }
    }
    return m_pSubTask;
}

// ============================================================================
// CTaskComplexDestroyCar & CTaskComplexDestroyCarArmed
// ============================================================================

CTaskComplexDestroyCar* CTaskComplexDestroyCar::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A96C90, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexDestroyCar::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A96C40, pMem, m_pVehicle, m_nParam1C, m_nParam20, m_nParam24) : nullptr;
}

eTaskType CTaskComplexDestroyCar::GetTaskType_Impl() { return TASK_COMPLEX_DESTROY_CAR; }

bool CTaskComplexDestroyCar::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (priority != 1 && priority != 2) return false;
    return AbortTaskFlagged(m_pSubTask, pPed, priority, pEvent);
}

CTask* CTaskComplexDestroyCar::CreateNextSubTask_Impl(CPed* pPed) {
    int32_t subType = GetTaskTypeVirt(m_pSubTask);
    if (subType == 0x2BF) {
        void* pWeap = GetPedWeaponObj(pPed);
        if (pWeap && !CallMethod<bool>(0x0045A740, pWeap))
            return CallMethod<CTask*>(0x00A99F20, this, 0x3ED, nullptr);
        return CallMethod<CTask*>(0x00A99F20, this, 0x3EC, nullptr);
    }
    if (subType == 0x2E2) {
        void* pWeap = GetPedWeaponObj(pPed);
        if (pWeap) return CallMethod<CTask*>(0x00A99F20, this, 0x3EC, nullptr);
        if (Field<int32_t>(GetWeaponInfo(Field<int32_t>(pWeap, 0x18)), 0x0C) == 1)
            return CallMethod<CTask*>(0x00A99F20, this, 0x3EC, nullptr);
        return CallMethod<CTask*>(0x00A99F20, this, 0x3ED, nullptr);
    }
    if (subType == 0xD0 || subType == 0x3EC || subType == 0x3ED || subType == 0x3F0)
        return CallMethod<CTask*>(0x00A99F20, this, 0x516, nullptr);
    return nullptr;
}

CTask* CTaskComplexDestroyCar::CreateFirstSubTask_Impl(CPed* pPed) {
    m_bRestartSubTask = 0;
    if (!m_pVehicle) return CallMethod<CTask*>(0x00A99F20, this, 0x516, nullptr);
    if (GetPedVeh(pPed) && IsPedInVeh(pPed)) return CallMethod<CTask*>(0x00A99F20, this, 0x2E2, pPed);
    void* pWeap = GetPedWeaponObj(pPed);
    if (pWeap && Field<int32_t>(GetWeaponInfo(Field<int32_t>(pWeap, 0x18)), 0x0C) != 1)
        return CallMethod<CTask*>(0x00A99F20, this, 0x3ED, nullptr);
    return CallMethod<CTask*>(0x00A99F20, this, 0x3EC, nullptr);
}

CTask* CTaskComplexDestroyCar::ControlSubTask_Impl(CPed* pPed) {
    if (!m_pVehicle) return nullptr;
    auto getHealth = reinterpret_cast<float(__thiscall*)(void*)>((*reinterpret_cast<void***>(m_pVehicle))[0xFC / 4]);
    if (getHealth(m_pVehicle) <= 0.0f) return nullptr;
    void* pWeap = GetPedWeaponObj(pPed);
    if (m_bRestartSubTask) return CreateFirstSubTaskVirt(this, pPed);

    int32_t subType = GetTaskTypeVirt(m_pSubTask);
    int32_t switchTo = 0;
    if (subType == 0x3ED) {
        if ((!pWeap || CallMethod<int32_t>(0x00447370, PtrAt(pWeap, 0x60)) == 0) &&
            Field<uint8_t>(pPed, 0x219) == 0) {
            CallMethod<void>(0x009AA330, PtrAt(pPed, 0x2B0), 9, 0, 1, 0);
            if (Field<int32_t>(pPed, 0x2C8) <= 1) switchTo = 0x3EC;
        }
    } else if (subType == 0x3EC) {
        if (pWeap && !CallMethod<bool>(0x0045A740, GetPedWeaponObj(pPed))) switchTo = 0x3ED;
    }
    if (switchTo != 0 && CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0))
        return CallMethod<CTask*>(0x00A99F20, this, switchTo, pPed);
    return m_pSubTask;
}

CTaskComplexDestroyCarArmed* CTaskComplexDestroyCarArmed::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A96D70, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexDestroyCarArmed::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A96CC0, pMem, m_pVehicle, m_nParam70, m_nParam74, m_nParam78) : nullptr;
}

eTaskType CTaskComplexDestroyCarArmed::GetTaskType_Impl() { return TASK_COMPLEX_DESTROY_CAR_ARMED; }

CTask* CTaskComplexDestroyCarArmed::CreateNextSubTask_Impl(CPed* pPed) {
    if (!m_pVehicle) return nullptr;
    switch (GetTaskTypeVirt(m_pSubTask)) {
    case 0xCA: case 0x3FC: case 0x40E:
        CallMethod<void>(0x00A97EF0, this, pPed);
        return CallMethod<CTask*>(0x00A9A090, this, 0x38B, pPed);
    case 0x11D:
        if (CallMethod<int32_t>(0x004486A0, m_pSubTask) == 0x387)
            return CallMethod<CTask*>(0x00A9A090, this, 0x3FC, pPed);
        return nullptr;
    case 0x38B:
        return CallMethod<CTask*>(0x00A9A090, this, 0x3FC, pPed);
    default:
        return nullptr;
    }
}

CTask* CTaskComplexDestroyCarArmed::CreateFirstSubTask_Impl(CPed* pPed) {
    if (!m_pVehicle) return nullptr;
    m_bRestartSubTask = 0;
    CallMethod<void>(0x00A97EF0, this, pPed);
    if (m_fCurrentDist > m_fDesiredRange)
        return CallMethod<CTask*>(0x00A9A090, this, m_bUseApproach ? 0x387 : 0x38B, pPed);
    Field<float>(pPed, 0xAB4) = Call<float>(0x00A4E320, m_vTargetPos.x, m_vTargetPos.y, m_vPedPos.x, m_vPedPos.y);
    return CallMethod<CTask*>(0x00A9A090, this, 0x3FC, pPed);
}

CTask* CTaskComplexDestroyCarArmed::ControlSubTask_Impl(CPed* pPed) {
    if (!m_pVehicle) return nullptr;
    if (m_bRestartSubTask) return CreateFirstSubTaskVirt(this, pPed);
    auto getHealth = reinterpret_cast<float(__thiscall*)(void*)>((*reinterpret_cast<void***>(m_pVehicle))[0xFC / 4]);
    if (getHealth(m_pVehicle) <= 0.0f) return nullptr;
    if (GetTaskTypeVirt(m_pSubTask) == 0x11D) {
        void* pMain = Field<void*>(m_pSubTask, 0x14);
        int32_t mainType = pMain ? GetTaskTypeVirt(pMain) : 0xC8;
        if (mainType == 0x38B) {
            CallMethod<void>(0x00A97EF0, this, pPed);
            if (m_fMinRange > m_fCurrentDist) {
                CallMethod<void>(0x008A07E0, pPed, 1);
                return CallMethod<CTask*>(0x00A9A090, this, 0x3FC, pPed);
            }
        } else if (mainType == 0x387) {
            CallMethod<void>(0x00A97EF0, this, pPed);
            if (m_fMaxRange > m_fCurrentDist || m_fMinRange > m_fCurrentDist) {
                CallMethod<void>(0x008A07E0, pPed, 1);
                return CallMethod<CTask*>(0x00A9A090, this, 0x3FC, pPed);
            }
        }
    }
    return m_pSubTask;
}

// ============================================================================
// Flee & Reaction Complex Tasks
// ============================================================================

CTaskComplexFleeAndDive* CTaskComplexFleeAndDive::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00AA8760, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexFleeAndDive::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00AA86C0, pMem, m_fSafeDist, &m_vOrigin, m_fDiveDist, m_nDiveFlag, m_nFleeTime) : nullptr;
}

eTaskType CTaskComplexFleeAndDive::GetTaskType_Impl() { return TASK_COMPLEX_FLEE_AND_DIVE; }

bool CTaskComplexFleeAndDive::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (pEvent) {
        int32_t evType = GetEventTypeVirt(pEvent);
        if (evType == 0x87 || evType == 0x88) return false;
    }
    if (m_pSubTask && !AbortTaskFlagged(m_pSubTask, pPed, priority, pEvent)) return false;
    return true;
}

void* CTaskComplexFleeAndDive::GetAvoidancePos_Impl(CPed* /*pPed*/) {
    void* pObj = CallMethod<void*>(0x0096D520, StaticRef<void*>(0x01706E8C));
    return pObj ? CallMethod<void*>(0x00C77000, pObj, &m_vOrigin, 1, 0, 0) : nullptr;
}

CTask* CTaskComplexFleeAndDive::CreateNextSubTask_Impl(CPed* pPed) {
    if (GetTaskTypeVirt(m_pSubTask) == 0x11D) {
        void* pRun = CallMethod<void*>(0x00A1D940, m_pSubTask, pPed);
        if (pRun && GetTaskTypeVirt(pRun) == 0x3AE && (!m_bSkipDiveIfNoFlag || m_nDiveFlag != 0))
            return CallMethod<CTask*>(0x00AA9A20, this, 0x1F6);
    }
    return nullptr;
}

CTask* CTaskComplexFleeAndDive::CreateFirstSubTask_Impl(CPed* pPed) {
    float dist = std::sqrt(DistSq3(*MatrixPosPtr(pPed), m_vOrigin));
    return CallMethod<CTask*>(0x00AA9A20, this, (dist < m_fDiveDist) ? 0x3AE : 0x1F6);
}

CTask* CTaskComplexFleeAndDive::ControlSubTask_Impl(CPed* pPed) {
    if (m_bTimerStarted) {
        if (m_bTimerNeedsInit) {
            m_nTimerStart = GameTimeMs();
            m_bTimerNeedsInit = 0;
        }
        if (static_cast<int32_t>(m_nTimerStart + m_nTimerDuration) <= static_cast<int32_t>(GameTimeMs()) &&
            GetTaskTypeVirt(m_pSubTask) == 0x11D) {
            void* pRun = CallMethod<void*>(0x00A1D940, m_pSubTask, pPed);
            if (pRun && GetTaskTypeVirt(pRun) == 0x3AE)
                return CreateNextSubTaskVirt(this, pPed);
        }
    }
    return m_pSubTask;
}

CTaskComplexFleeAnyMeans* CTaskComplexFleeAnyMeans::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00AA8920, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexFleeAnyMeans::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00AA8890, pMem, m_pThreatEntity, static_cast<uint32_t>(m_bShootWhileFleeing), m_fSafeDist, m_nParam2C, m_nFleeTime, m_nParam20, m_fMinDistToStealCar, m_nParam30, m_fParam34) : nullptr;
}

eTaskType CTaskComplexFleeAnyMeans::GetTaskType_Impl() { return TASK_COMPLEX_FLEE_ANY_MEANS; }

CTask* CTaskComplexFleeAnyMeans::CreateNextSubTask_Impl(CPed* pPed) {
    switch (GetTaskTypeVirt(m_pSubTask)) {
    case 702: { // 0x2BE
        CTask* pNext = (IsPedInVeh(pPed) && GetPedVeh(pPed))
            ? CallMethod<CTask*>(0x00AA9B30, this, 0x2D4, pPed)
            : CreateFirstSubTaskVirt(this, pPed);
        if (m_pEscapeVehicle) {
            CleanUpRef(m_pEscapeVehicle, &m_pEscapeVehicle);
            m_pEscapeVehicle = nullptr;
        }
        return pNext;
    }
    case 724: // 0x2D4
        return (IsPedInVeh(pPed) && GetPedVeh(pPed))
            ? CallMethod<CTask*>(0x00AA9B30, this, 0x2D4, pPed)
            : CreateFirstSubTaskVirt(this, pPed);
    case 901: // 0x385
        if (m_pEscapeVehicle) return CallMethod<CTask*>(0x00AA9B30, this, 0x2BE, pPed);
        m_pEscapeVehicle = nullptr;
        return CreateFirstSubTaskVirt(this, pPed);
    case 911: case 928:
        return CallMethod<CTask*>(0x00AA9B30, this, 0x516, pPed);
    default:
        return nullptr;
    }
}

CTask* CTaskComplexFleeAnyMeans::CreateFirstSubTask_Impl(CPed* pPed) {
    if (GetPedVeh(pPed) && IsPedInVeh(pPed))
        return CallMethod<CTask*>(0x00AA9B30, this, 0x2D4, pPed);
    return CallMethod<CTask*>(0x00AA9B30, this, m_bShootWhileFleeing ? 0x3A0 : 0x38F, pPed);
}

CTask* CTaskComplexFleeAnyMeans::ControlSubTask_Impl(CPed* pPed) {
    Field<uint32_t>(pPed, 0x2A0) |= 0x20u;
    int32_t nextTask = 0xC8;
    if (!m_pThreatEntity) {
        if (AbortTaskFlagged(m_pSubTask, pPed, 0, nullptr))
            return CallMethod<CTask*>(0x00AA9B30, this, 0x516, pPed);
        return m_pSubTask;
    }
    CVehicle* pNearVeh = CallMethod<CVehicle*>(0x00A50EE0, PtrAt(GetPedIntel(pPed), 0xF4));
    CPed* pThreatPed = IsEntityPed(m_pThreatEntity) ? reinterpret_cast<CPed*>(m_pThreatEntity) : nullptr;
    if (pNearVeh && (!pThreatPed || !CallMethod<bool>(0x009C6230, pNearVeh, pThreatPed))) {
        int32_t st = GetTaskTypeVirt(m_pSubTask);
        if ((st == 0x3A0 || st == 0x38F) &&
            DistSq3(*MatrixPosPtr(pPed), *EntityPosPtr(m_pThreatEntity)) > m_fMinDistToStealCar * m_fMinDistToStealCar) {
            CTaskVec4* pVP = MatrixPosPtr(pNearVeh);
            CTaskVec4* pPP = MatrixPosPtr(pPed);
            float dx = pVP->x - pPP->x, dy = pVP->y - pPP->y, dz = pVP->z - pPP->z;
            float lsq = dx * dx + dy * dy + dz * dz;
            float inv = (lsq != 0.0f) ? (RFloat(0x00D50398) / std::sqrt(lsq)) : 0.0f;
            CTaskVec4* pFwd = MatrixForwardPtr(pPed);
            float dot = (dx * inv) * pFwd->x + (dy * inv) * pFwd->y + (dz * inv) * pFwd->z;
            if (dot > 0.0f && Call<bool>(0x00AA7950, pNearVeh, pPed, 1)) {
                if (m_pEscapeVehicle) {
                    CleanUpRef(m_pEscapeVehicle, &m_pEscapeVehicle);
                    m_pEscapeVehicle = nullptr;
                }
                m_pEscapeVehicle = pNearVeh;
                RegisterRef(pNearVeh, &m_pEscapeVehicle);
                if (m_bShootWhileFleeing) {
                    nextTask = 0x385;
                    auto notifyOccupant = [&](CPed* pOcc) {
                        if (!pOcc || Field<uint8_t>(pOcc, 0x219) != 0) return;
                        uint8_t evBuf[0x50];
                        CallMethod<void>(0x008ADDD0, evBuf, m_pEscapeVehicle, pPed, 7, 1.0f, MatrixPosPtr(m_pEscapeVehicle), Field<void*>(m_pEscapeVehicle, 0x20));
                        Field<int32_t>(evBuf, 0x10) = 0x2C2;
                        CallMethod<void>(0x00AA80D0, PtrAt(GetPedIntel(pOcc), 0x84), evBuf, 0, 1);
                        CallMethod<void>(0x009197B0, evBuf);
                    };
                    notifyOccupant(Field<CPed*>(m_pEscapeVehicle, 0xFA0));
                    uint8_t maxPass = Field<uint8_t>(m_pEscapeVehicle, 0x10C0);
                    for (uint8_t i = 0; i < maxPass; ++i)
                        notifyOccupant(Field<CPed*>(m_pEscapeVehicle, 0xFA4 + i * 4));
                } else {
                    auto canEnter = reinterpret_cast<bool(__thiscall*)(void*, int32_t)>((*reinterpret_cast<void***>(pNearVeh))[0x1B0 / 4]);
                    if (canEnter(pNearVeh, 0)) nextTask = 0x2BE;
                }
            }
        }
    }
    if (GetTaskTypeVirt(m_pSubTask) == 0x2BE && m_pEscapeVehicle && pThreatPed &&
        CallMethod<bool>(0x009C6230, m_pEscapeVehicle, pThreatPed) &&
        CallMethod<bool>(0x00438870, m_pSubTask, pPed, 0, 0)) {
        return CreateFirstSubTaskVirt(this, pPed);
    }
    if (nextTask != 0xC8 && AbortTaskFlagged(m_pSubTask, pPed, 0, nullptr))
        return CallMethod<CTask*>(0x00AA9B30, this, nextTask, pPed);
    return m_pSubTask;
}

CTaskComplexSmartFleeEntity* CTaskComplexSmartFleeEntity::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00AA8690, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexSmartFleeEntity::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    CTask* pClone = pMem ? CallMethod<CTask*>(0x00AA8600, pMem, m_pThreatEntity, static_cast<uint32_t>(m_bScream), m_fSafeDist, m_nFleeTime, m_nUpdateInterval, m_fUpdateDistThreshold, static_cast<uint32_t>(m_bFlag39)) : nullptr;
    if (pClone) Field<int32_t>(pClone, 0x44) = m_nFleeMode;
    return pClone;
}

eTaskType CTaskComplexSmartFleeEntity::GetTaskType_Impl() { return TASK_COMPLEX_SMART_FLEE_ENTITY; }

bool CTaskComplexSmartFleeEntity::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (m_pSubTask && !AbortTaskFlagged(m_pSubTask, pPed, priority, pEvent)) return false;
    return true;
}

void* CTaskComplexSmartFleeEntity::GetAvoidancePos_Impl(CPed* pPed) {
    if (m_pThreatEntity) {
        void* pObj = CallMethod<void*>(0x0096D520, StaticRef<void*>(0x01706E8C));
        return pObj ? CallMethod<void*>(0x00C77050, pObj, m_pThreatEntity, 1, 0, 0) : nullptr;
    }
    return CallStdcall<void*>(0x00A1E350, pPed);
}

CTask* CTaskComplexSmartFleeEntity::CreateNextSubTask_Impl(CPed* /*pPed*/) {
    int32_t st = GetTaskTypeVirt(m_pSubTask);
    if (!m_pThreatEntity) {
        if (st == 0xCB || st == 0x38E) return CallMethod<CTask*>(0x00AA9850, this, 0x516);
        return nullptr;
    }
    if (st == 0xCB) return CallMethod<CTask*>(0x00AA9850, this, 0x38E);
    if (st == 0x38E) return CallMethod<CTask*>(0x00AA9850, this, 0x516);
    return nullptr;
}

CTask* CTaskComplexSmartFleeEntity::CreateFirstSubTask_Impl(CPed* pPed) {
    if (!m_pThreatEntity) return nullptr;
    if (!IsPedInVeh(pPed)) CallMethod<void>(0x0094E7D0, PtrAt(pPed, 0xBC0));
    return CallMethod<CTask*>(0x00AA9850, this, 0x38E);
}

CTask* CTaskComplexSmartFleeEntity::ControlSubTask_Impl(CPed* pPed) {
    Field<uint32_t>(pPed, 0x2A0) |= 0x20u;
    if (!m_pThreatEntity) {
        AbortTaskFlagged(m_pSubTask, pPed, 0, nullptr);
        return m_pSubTask;
    }
    if (m_bScream && Field<uint8_t>(ModelInfoAt(Field<int16_t>(pPed, 0x2E)), 0xEE) < 3) {
        CallMethod<void>(0x00A5AA70, PtrAt(pPed, 0x580), "PANIC", 0, 1, StaticRef<uint32_t>(0x016620C4), -1, 0, 0, 1.0f, 0, 0);
    }
    if (GetTaskTypeVirt(m_pSubTask) == 0x38E) {
        Field<int32_t>(m_pSubTask, 0x58) = m_nFleeMode;
        if (m_bUpdateTimerStarted && CallMethod<bool>(0x00438930, &m_nUpdateTimerStart)) {
            CTaskVec4* pTP = EntityPosPtr(m_pThreatEntity);
            if (DistSq3(m_vLastThreatPos, *pTP) > m_fUpdateDistThreshold * m_fUpdateDistThreshold) {
                m_nUpdateTimerStart = GameTimeMs();
                m_nUpdateTimerDuration = m_nUpdateInterval;
                m_bUpdateTimerStarted = 1;
                m_vLastThreatPos = *EntityPosPtr(m_pThreatEntity);
                CallMethod<void>(0x00AA8B30, m_pSubTask, &m_vLastThreatPos, m_fSafeDist, static_cast<uint32_t>(m_bScream));
                if (m_nFleeMode > 2) {
                    uint8_t evBuf[0x1C];
                    CallMethod<void>(0x00919FF0, evBuf, pPed);
                    CallMethod<void>(0x00AA80D0, Call<void*>(0x00AA83F0), evBuf, 0, 1);
                    CallMethod<void>(0x0091A020, evBuf);
                }
            }
        }
    }
    return m_pSubTask;
}

CTaskComplexFleeShooting* CTaskComplexFleeShooting::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00AA8880, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexFleeShooting::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00AA8810, pMem, m_pThreatEntity, static_cast<uint32_t>(m_bScream), m_fSafeDist, m_nFleeTime, m_nShootInterval, m_nShootDuration, m_nUpdateInterval, m_fUpdateDistThreshold) : nullptr;
}

eTaskType CTaskComplexFleeShooting::GetTaskType_Impl() { return TASK_COMPLEX_FLEE_SHOOTING; }

CTask* CTaskComplexFleeShooting::ControlSubTask_Impl(CPed* pPed) {
    void* pSec = CallMethod<void*>(0x009E56E0, PtrAt(GetPedIntel(pPed), 0x44), 0);
    m_nFleeMode = 3;
    if (pSec) {
        GetTaskTypeVirt(pSec);
    } else if (m_bShootTimerStarted) {
        if (m_bShootTimerNeedsInit) {
            m_nShootTimerStart = GameTimeMs();
            m_bShootTimerNeedsInit = 0;
        }
        if (static_cast<int32_t>(m_nShootTimerStart + m_nShootTimerDuration) <= static_cast<int32_t>(GameTimeMs())) {
            void* pWeap = GetPedWeaponObj(pPed);
            if (pWeap && ((Field<uint32_t>(GetWeaponInfo(Field<int32_t>(pWeap, 0x18)), 0x20) >> 1) & 1)) {
                m_nShootTimerStart = GameTimeMs();
                m_nShootTimerDuration = m_nShootInterval;
                m_bShootTimerStarted = 1;
            }
        }
    }
    return CTaskComplexSmartFleeEntity::ControlSubTask_Impl(pPed);
}

CTaskComplexSmartFleePoint* CTaskComplexSmartFleePoint::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00AA85B0, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexSmartFleePoint::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    CTask* pClone = pMem ? CallMethod<CTask*>(0x00AA8510, pMem, &m_vOrigin, m_nFlags & 1u, m_fSafeDist, m_nFleeTime, (m_nFlags >> 3) & 1u) : nullptr;
    if (pClone) {
        uint32_t bit4 = m_nFlags & 0x10u;
        Field<uint32_t>(pClone, 0x6C) = (Field<uint32_t>(pClone, 0x6C) & ~0x10u) | bit4;
    }
    return pClone;
}

eTaskType CTaskComplexSmartFleePoint::GetTaskType_Impl() { return TASK_COMPLEX_SMART_FLEE_POINT; }

bool CTaskComplexSmartFleePoint::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (priority == 0 && m_bTimerStarted != 0) {
        m_nTimerStart = GameTimeMs();
        m_nTimerDuration = 0;
        m_bTimerStarted = 1;
    }
    return AbortTaskFlagged(m_pSubTask, pPed, priority, pEvent);
}

void* CTaskComplexSmartFleePoint::GetAvoidancePos_Impl(CPed* /*pPed*/) {
    void* pObj = CallMethod<void*>(0x0096D520, StaticRef<void*>(0x01706E8C));
    return pObj ? CallMethod<void*>(0x00C77000, pObj, &m_vOrigin, 1, 0, 0) : nullptr;
}

CTask* CTaskComplexSmartFleePoint::CreateNextSubTask_Impl(CPed* pPed) {
    switch (GetTaskTypeVirt(m_pSubTask)) {
    case 0xCB:
        if (m_bTimerStarted && CallMethod<bool>(0x00438930, &m_nTimerStart))
            return CallMethod<CTask*>(0x00AA91D0, this, 0x516, pPed);
        return CallMethod<CTask*>(0x00AA91D0, this,
            (std::sqrt(DistSq3(m_vOrigin, *MatrixPosPtr(pPed))) < m_fSafeDist) ? 0x3AE : 0xCB, pPed);
    case 0xF4:
        m_nFlags |= 4u;
        return CallMethod<CTask*>(0x00AA91D0, this, 0x3AE, pPed);
    case 0x11D: {
        void* pMain = Field<void*>(m_pSubTask, 0x14);
        if (pMain && GetTaskTypeVirt(pMain) == 0x3AE)
            return CallMethod<CTask*>(0x00AA91D0, this, (m_nFlags & 4u) ? 0x516 : 0xCB, pPed);
        return nullptr;
    }
    case 0x2CA:
        m_bFlag68 = CallMethod<uint8_t>(0x00AA85C0, this, pPed);
        return CallMethod<CTask*>(0x00AA91D0, this, 0x3AE, pPed);
    case 0x390:
        return CallMethod<CTask*>(0x00AA91D0, this, 0xCB, pPed);
    default:
        return nullptr;
    }
}

CTask* CTaskComplexSmartFleePoint::CreateFirstSubTask_Impl(CPed* pPed) {
    m_vStartPos = *MatrixPosPtr(pPed);
    if (IsPedInVeh(pPed) && GetPedVeh(pPed))
        return CallMethod<CTask*>(0x00AA91D0, this, 0x2CA, pPed);
    m_bFlag68 = CallMethod<uint8_t>(0x00AA85C0, this, pPed);
    return CallMethod<CTask*>(0x00AA91D0, this, 0x3AE, pPed);
}

CTask* CTaskComplexSmartFleePoint::ControlSubTask_Impl(CPed* pPed) {
    CTask* pResult = m_pSubTask;
    Field<uint32_t>(pPed, 0x2A0) |= 0x20u;
    Field<int32_t>(pPed, 0xBB0) = 0x1B9;
    if ((m_nFlags & 1u) && Field<uint8_t>(ModelInfoAt(Field<int16_t>(pPed, 0x2E)), 0xEE) < 3)
        CallMethod<void>(0x00A5AA70, PtrAt(pPed, 0x580), "PANIC", 0, 1, StaticRef<uint32_t>(0x016620C4), -1, 0, 0, 1.0f, 0, 0);

    if ((m_nFlags & 2u) && !(m_nFlags & 4u)) {
        m_nFlags &= ~2u;
        if (GetTaskTypeVirt(m_pSubTask) == 0x11D)
            CallMethod<void>(0x00A1DAC0, m_pSubTask, pPed, &m_vOrigin, 0);
        pResult = m_pSubTask;
    } else {
        bool bHandled = false;
        if (m_bTimerStarted) {
            if (m_bTimerNeedsInit) { m_nTimerStart = GameTimeMs(); m_bTimerNeedsInit = 0; }
            if (static_cast<int32_t>(m_nTimerStart + m_nTimerDuration) <= static_cast<int32_t>(GameTimeMs()) &&
                GetTaskTypeVirt(m_pSubTask) != 0xCB) {
                bHandled = true;
                if (CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
                    CallMethod<void>(0x00AA8A50, this, pPed);
                    return CallMethod<CTask*>(0x00AA91D0, this, 0x516, pPed);
                }
            }
        }
        if (!bHandled && !(m_nFlags & 4u)) {
            CTaskVec4* pPP = MatrixPosPtr(pPed);
            float safeSq = m_fSafeDist * m_fSafeDist;
            if (DistSq3(m_vOrigin, *pPP) > safeSq && DistSq3(m_vStartPos, *pPP) > safeSq)
                pResult = CallMethod<CTask*>(0x00AA91D0, this, 0xCB, pPed);
            else
                pResult = m_pSubTask;
        }
    }
    if (m_nFleeMode == 3 && !CallMethod<bool>(0x0094E7D0, PtrAt(pPed, 0xBC0)))
        (void)Core::GameCRT::Rand();
    return pResult;
}

CTaskComplexWanderFlee* CTaskComplexWanderFlee::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00AA84F0, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexWanderFlee::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00AA84B0, pMem, m_fMoveBlendRatio, m_fDir) : nullptr;
}

eTaskType CTaskComplexWanderFlee::GetTaskType_Impl() { return TASK_COMPLEX_WANDER_FLEE; }
int32_t CTaskComplexWanderFlee::GetWanderType_Impl() { return 6; }

float CTaskComplexWanderFlee::GetMoveBlendRatio_Impl(CPed* pPed) {
    if (m_pSubTask && GetTaskTypeVirt(m_pSubTask) == 0x11D) {
        void* pRun = CallMethod<void*>(0x00A1D940, m_pSubTask, pPed);
        if (pRun && GetTaskTypeVirt(pRun) == 0x3B8 && (Field<uint8_t>(pRun, 0x74) & 1))
            return RFloat(0x00EBDED4);
        void* pMain = Field<void*>(m_pSubTask, 0x14);
        if (pMain && GetTaskTypeVirt(pMain) == 0x3AE)
            return RFloat(0x00EBDED4);
    }
    return RFloat(0x00D50960);
}

bool CTaskComplexWanderFlee::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    void* pRun = nullptr;
    bool bIs3B8 = false;
    if (GetTaskTypeVirt(m_pSubTask) == 0x11D) {
        pRun = CallMethod<void*>(0x00A1D940, m_pSubTask, pPed);
        if (pRun && GetTaskTypeVirt(pRun) == 0x3B8) bIs3B8 = true;
    }
    bool bSavePos = bIs3B8;
    if (!bSavePos && pEvent && GetEventTypeVirt(pEvent) == 0x84) {
        uint8_t t = Field<uint8_t>(pEvent, 0x0C);
        if (t != 3 && t != 4) bSavePos = true;
    }

    bool bSaved = false;
    bool bWasNav = false;
    if (GetTaskTypeVirt(m_pSubTask) == 0x11D && Field<void*>(m_pSubTask, 0x14) &&
        GetTaskTypeVirt(Field<void*>(m_pSubTask, 0x14)) == 0x3AE) {
        bWasNav = true;
        if (pRun) {
            if (GetTaskTypeVirt(pRun) == 0x3AE) {
                void* pMoveIf = PtrAt(pRun, 0x14);
                auto getTarget = reinterpret_cast<CTaskVec4*(__thiscall*)(void*, CTaskVec4*)>((*reinterpret_cast<void***>(pMoveIf))[7]);
                CTaskVec4 vTmp{};
                m_vNextNodePos = *getTarget(pMoveIf, &vTmp);
                CTaskVec4* pPP = MatrixPosPtr(pPed);
                m_fTargetHeading = Call<float>(0x00A4E320, m_vNextNodePos.x - pPP->x, m_vNextNodePos.y - pPP->y, 0.0f, 0.0f);
                bSaved = true;
            }
        }
    }
    if (!bSaved && bSavePos && pRun) {
        if (GetTaskTypeVirt(pRun) == 0x3B5 && CallMethod<bool>(0x00A0ED10, pRun, &m_vNextNodePos)) {
            m_fTargetHeading = Field<float>(pRun, 0x2C);
            bSaved = true;
        }
        if (GetTaskTypeVirt(pRun) == 0x3B8 && (Field<uint8_t>(pRun, 0x74) & 1)) {
            m_vNextNodePos = Field<CTaskVec4>(pRun, 0x30);
            m_fTargetHeading = Call<float>(0x00A4E320, Field<float>(pRun, 0x40), Field<float>(pRun, 0x44), 0.0f, 0.0f);
            bSaved = true;
        }
    }

    if (!AbortTaskFlagged(m_pSubTask, pPed, priority, pEvent)) return false;
    if (m_pRouteData) {
        Call<void>(0x0093C280, m_pRouteData);
        m_pRouteData = nullptr;
    }
    if ((bSavePos || bWasNav) && bSaved) m_nFlags |= 0x200u;
    if (m_nFlags & 0x200u) m_nFlags &= ~0x04u; else m_nFlags |= 0x04u;
    return true;
}

CTask* CTaskComplexWanderFlee::CreateNextSubTask_Impl(CPed* pPed) {
    CTask* pNext = nullptr;
    int32_t subType = GetTaskTypeVirt(m_pSubTask);
    if (subType == 0xCB || subType == 0x2CF || subType == 0x4C4) {
        pNext = CreateFirstSubTaskVirt(this, pPed);
    } else if (subType == 0x2E2) {
        pNext = IsPedInVeh(pPed) ? CallMethod<CTask*>(0x00A15390, this, pPed, 0x2CF) : CreateFirstSubTaskVirt(this, pPed);
    } else if (subType == 0x11D) {
        void* pMain = Field<void*>(m_pSubTask, 0x14);
        int32_t mt = pMain ? GetTaskTypeVirt(pMain) : 0xC8;
        if (mt == 942 || mt == 949) {
            pNext = CreateFirstSubTaskVirt(this, pPed);
        } else if (mt == 952) {
            m_nTimerStart = GameTimeMs();
            m_nTimerDuration = (Core::GameCRT::Rand() & 0x1FFF) + 0x1F40;
            m_bTimerStarted = 1;
            pNext = CreateFirstSubTaskVirt(this, pPed);
        } else if (mt == 959) {
            auto slot24 = reinterpret_cast<bool(__thiscall*)(void*)>((*reinterpret_cast<void***>(this))[24]);
            if (Call<bool>(0x008786D0) && slot24(this) && !Call<bool>(0x00A0ABB0, pPed))
                return CallMethod<CTask*>(0x00A15390, this, pPed, 0x3BF);
            pNext = CreateFirstSubTaskVirt(this, pPed);
        }
    }
    if (!pNext) {
        if (m_pRouteData) { Call<void>(0x0093C280, m_pRouteData); m_pRouteData = nullptr; }
    }
    return pNext;
}

CTask* CTaskComplexWanderFlee::CreateFirstSubTask_Impl(CPed* pPed) {
    if (m_pRouteData) { Call<void>(0x0093C280, m_pRouteData); m_pRouteData = nullptr; }
    if (m_nFlags & 0x20u) {
        m_nFlags &= ~0x20u;
        float cx = static_cast<float>(std::cos(static_cast<double>(m_fDir)));
        float sx = RFloat(0x00EBDED0) - static_cast<float>(std::sin(static_cast<double>(m_fDir)));
        m_fDir = Call<float>(0x00A4E400, Call<float>(0x00A4E320, sx, cx, 0.0f, 0.0f));
        m_nFlags |= 0x10u;
        float spd = static_cast<float>(Field<uint16_t>(pPed, 0x2C)) * RFloat(0x00EBE17C) * RFloat(0x00D79274) + m_fMoveBlendRatio - RFloat(0x00DCB2A8);
        if (spd < RFloat(0x00DCE03C)) spd = RFloat(0x00DCE03C);
        else if (spd > RFloat(0x00DCD0EC)) spd = RFloat(0x00DCD0EC);
        m_fSpeed = spd;
    }
    if (IsPedInVeh(pPed) && GetPedVeh(pPed)) return CallMethod<CTask*>(0x00A15390, this, pPed, 0x2E2);
    return CallMethod<CTask*>(0x00A15390, this, pPed, 0x3B5);
}

CTaskComplexLeaveCarAndFlee* CTaskComplexLeaveCarAndFlee::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x009B7420, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexLeaveCarAndFlee::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x009B73B0, pMem, m_pVehicle, &m_vFleeOrigin, m_nLeaveFlags, m_nFleeTime, 0) : nullptr;
}

eTaskType CTaskComplexLeaveCarAndFlee::GetTaskType_Impl() { return TASK_COMPLEX_LEAVE_CAR_AND_FLEE; }

CTask* CTaskComplexLeaveCarAndFlee::CreateNextSubTask_Impl(CPed* pPed) {
    int32_t st = GetTaskTypeVirt(m_pSubTask);
    if (st == 0x11D) return CallMethod<CTask*>(0x009BAD90, this, 0x38E);
    if (st == 0x2E2) {
        CVehicle* pV = GetPedVeh(pPed);
        if (pV && Field<int32_t>(pV, 0x1350) == 2) {
            CTaskVec4* pFwd = MatrixForwardPtr(pV);
            auto getRadius = reinterpret_cast<float(__thiscall*)(void*)>((*reinterpret_cast<void***>(pV))[0x58 / 4]);
            float scale = getRadius(pV) * RFloat(0x00EBE0FC);
            CTaskVec4* pPos = MatrixPosPtr(GetPedVeh(pPed));
            m_vFleeOrigin.x = pPos->x + pFwd->x * scale;
            m_vFleeOrigin.y = pPos->y + pFwd->y * scale;
            m_vFleeOrigin.z = pPos->z + pFwd->z * scale;
            return CallMethod<CTask*>(0x009BAD90, this, 0x384);
        }
        return CallMethod<CTask*>(0x009BAD90, this, 0x38E);
    }
    if (st == 0x38E) {
        CTask* pNext = CallMethod<CTask*>(0x009BAD90, this, 0x516);
        void* pSub22C = Field<void*>(pPed, 0x22C);
        auto getDefaultTask = reinterpret_cast<CTask*(__thiscall*)(void*, CPed*)>((*reinterpret_cast<void***>(pSub22C))[3]);
        CallMethod<void>(0x009E58B0, PtrAt(GetPedIntel(pPed), 0x44), getDefaultTask(pSub22C, pPed), 4, 0);
        return pNext;
    }
    return nullptr;
}

CTask* CTaskComplexLeaveCarAndFlee::ControlSubTask_Impl(CPed* pPed) {
    Field<uint32_t>(pPed, 0x2A0) |= 0x20u;
    return m_pSubTask;
}

CTaskComplexReact* CTaskComplexReact::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A1F1C0, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexReact::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A211F0, pMem, m_nReactType, static_cast<uint32_t>(m_bFlag46), m_nParam30, m_pSourceEntity, &m_vSourcePos, static_cast<uint32_t>(m_bUseAnim)) : nullptr;
}

eTaskType CTaskComplexReact::GetTaskType_Impl() { return TASK_COMPLEX_REACT; }
void* CTaskComplexReact::GetAnimBlendData_Impl() { return m_pAnimBlendData; }

bool CTaskComplexReact::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (!AbortTaskFlagged(m_pSubTask, pPed, priority, pEvent)) return false;
    CallMethod<void>(0x0089D8D0, pPed);
    if (m_pAnimBlendData) {
        CallMethod<void>(0x00A4C350, m_pAnimBlendData, this);
        CallMethod<void>(0x00A4DBC0, m_pAnimBlendData, RFloat(0x00D886BC));
        m_pAnimBlendData = nullptr;
    }
    return true;
}

CTask* CTaskComplexReact::CreateNextSubTask_Impl(CPed* pPed) {
    if (GetTaskTypeVirt(m_pSubTask) == 0xDE)
        CallMethod<void>(0x008A0850, pPed, RFloat(0x00DCB2A4));
    CallMethod<void>(0x0089D8D0, pPed);
    return nullptr;
}

CTask* CTaskComplexReact::CreateFirstSubTask_Impl(CPed* pPed) {
    Field<uint32_t>(pPed, 0x26C) |= 0x80000000u;
    if (!m_bUseAnim) {
        void* pTaskMgr = PtrAt(GetPedIntel(pPed), 0x44);
        void* pCombat = CallMethod<void*>(0x009E5660, pTaskMgr, 1, 0x76C);
        if (!pCombat) pCombat = CallMethod<void*>(0x009E5660, pTaskMgr, 2, 0x76C);
        if (pCombat) {
            if (CallMethod<bool>(0x00A7A360, pCombat, pPed)) {
                if (!IsPedInVeh(pPed) && m_nReactType != 2) return nullptr;
                if (m_nReactType != 2 && m_nReactType != 3) m_nReactType = 1;
            } else {
                m_nReactType = 0;
            }
            m_bInCombat = 1;
        }
        float chance = (m_nReactType == 3) ? StaticRef<float>(0x00F35364) : StaticRef<float>(0x00F35360);
        if (static_cast<float>(Core::GameCRT::Rand()) * RFloat(0x00EBE17C) > chance) return nullptr;

        if (m_nReactType == 2 && m_pSourceEntity && IsEntityPed(m_pSourceEntity)) {
            if (!IsPedInVeh(pPed)) {
                void* pMem = TaskPoolAllocRaw();
                return pMem ? CallMethod<CTask*>(0x00AB7E80, pMem, m_pSourceEntity) : nullptr;
            }
            CVehicle* pV = GetPedVeh(pPed);
            if (pV && CallMethod<bool>(0x009C5D60, pV, pPed) &&
                Field<uint8_t>(ModelInfoAt(Field<int16_t>(pPed, 0x2E)), 0xEE) <= 2 &&
                Field<uint8_t>(pPed, 0xA70) == 1 &&
                Field<int32_t>(Field<void*>(pPed, 0x21C), 0x12C) != 2 &&
                CallMethod<float>(0x00444270, MatrixPosPtr(pPed), EntityPosPtr(m_pSourceEntity)) < RFloat(0x00EBE160)) {
                void* pMem = TaskPoolAllocRaw();
                return pMem ? CallMethod<CTask*>(0x00AB7E80, pMem, m_pSourceEntity) : nullptr;
            }
        }

        if (CallMethod<bool>(0x009E85A0, pPed) && m_pSourceEntity) {
            bool bActive = CallMethod<bool>(0x00454450, m_pSourceEntity);
            if (IsEntityVeh(m_pSourceEntity)) bActive = CallMethod<bool>(0x009C61A0, m_pSourceEntity);
            if (bActive && Call<bool>(0x00C5ED00, pPed, 0x11, 0, 0.0f)) {
                CTask* pSub = nullptr;
                if (m_nReactType == 3) {
                    CTaskVec4* pSP = EntityPosPtr(m_pSourceEntity);
                    CTaskVec4* pPP = MatrixPosPtr(pPed);
                    CTaskVec4 vDir{pPP->x - pSP->x, pPP->y - pSP->y, pPP->z - pSP->z, 0.0f};
                    void* pMem = TaskPoolAllocRaw();
                    pSub = pMem ? CallMethod<CTask*>(0x00C61B20, pMem, 500, 1000, m_pSourceEntity, 0, &vDir, StaticRef<float>(0x00F35764), 0, 0) : nullptr;
                    if (pSub) CallMethod<void>(0x00C5AC10, pSub, pPed);
                } else {
                    void* pMem = TaskPoolAllocRaw();
                    pSub = pMem ? CallMethod<CTask*>(0x00C5D5B0, pMem, 500, 1000, EntityPosPtr(m_pSourceEntity), m_pSourceEntity, 0) : nullptr;
                    if (pSub) {
                        bool bAlt = StaticRef<uint8_t>(0x00F40914) != 0 &&
                                    static_cast<int32_t>(Field<uint8_t>(ModelInfoAt(Field<int16_t>(pPed, 0x2E)), 0xEF)) < StaticRef<int32_t>(0x00F35760);
                        Field<int32_t>(pSub, 0x28) = bAlt ? 5 : 2;
                    }
                }
                void* pWrap = TaskPoolAllocRaw();
                return pWrap ? CallMethod<CTask*>(0x00C5DBE0, pWrap, 500, 30000, pSub, 0.0f) : nullptr;
            }
        }
    }

    CallMethod<void>(0x00A21570, this, pPed);
    if (m_pAnimBlendData) return CallMethod<CTask*>(0x00A24D80, this, 0x119, pPed);
    CallMethod<void>(0x0089D8D0, pPed);
    return nullptr;
}

CTask* CTaskComplexReact::ControlSubTask_Impl(CPed* pPed) {
    if (m_pSourceEntity) m_vSourcePos = *EntityPosPtr(m_pSourceEntity);
    int32_t st = GetTaskTypeVirt(m_pSubTask);
    if (st == 0x119) {
        if (!m_pAnimBlendData) {
            if (!AbortTaskFlagged(m_pSubTask, pPed, 2, nullptr)) return m_pSubTask;
            CallMethod<void>(0x0089D8D0, pPed);
            return nullptr;
        }
        if (((Field<uint32_t>(m_pAnimBlendData, 4) >> 6) & 1) && m_fLoopTimer > 0.0f) {
            m_fLoopTimer -= GameTimeStep();
            if (m_fLoopTimer <= 0.0f) {
                if (Field<int8_t>(GetPedIntel(pPed), 0x2C8) > StaticRef<const int8_t>(0x00D81B1F))
                    m_fLoopTimer += RFloat(0x00DAFA18);
                else if ((Field<uint32_t>(m_pAnimBlendData, 4) >> 6) & 1)
                    Field<uint32_t>(m_pAnimBlendData, 4) &= ~0x40u;
            }
        }
        if ((Field<uint32_t>(m_pAnimBlendData, 0x74) & 0x4000u) && !IsPedInVeh(pPed) &&
            RandRangeF(0.0f, 1.0f) < StaticRef<float>(0x00F3535C)) {
            CallMethod<void>(0x00A4DBC0, m_pAnimBlendData, RFloat(0x00D886BC));
        }
    } else if (st == 0xDE) {
        CallMethod<void>(0x008A0850, pPed, RFloat(0x00DCB2A4));
        void* pAnim = Field<void*>(m_pSubTask, 0x14);
        if (pAnim) {
            if (m_fLoopTimer > 0.0f) {
                m_fLoopTimer -= GameTimeStep();
                if (m_fLoopTimer <= 0.0f) {
                    if (Field<int8_t>(GetPedIntel(pPed), 0x2C8) > StaticRef<const int8_t>(0x00D81B1F))
                        m_fLoopTimer = RFloat(0x00DAFA18);
                    else if ((Field<uint32_t>(pAnim, 4) >> 6) & 1)
                        Field<uint32_t>(pAnim, 4) &= ~0x40u;
                }
            } else if (!m_bCheckedLoopEvent) {
                m_bCheckedLoopEvent = 1;
                float phase = 0.0f;
                if (CallMethod<bool>(0x00A4C370, pAnim, 0x80) &&
                    CallMethod<bool>(0x00A4C8F0, pAnim, 1, &phase, 0.0f, 1.0f)) {
                    m_fLoopTimer = RandRangeF(RFloat(0x00DCE03C), RFloat(0x00DCAFF0)) * 2.0f;
                    Field<uint32_t>(pAnim, 4) |= 0x40u;
                }
            }
        }
    }
    return m_pSubTask;
}

CTaskComplexReactToGunAimedAt* CTaskComplexReactToGunAimedAt::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00AB7EC0, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexReactToGunAimedAt::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00AB7E80, pMem, m_pAimerPed) : nullptr;
}

eTaskType CTaskComplexReactToGunAimedAt::GetTaskType_Impl() { return TASK_COMPLEX_REACT_TO_GUN_AIMED_AT; }

CTask* CTaskComplexReactToGunAimedAt::CreateNextSubTask_Impl(CPed* pPed) {
    int32_t st = GetTaskTypeVirt(m_pSubTask);
    if (st == 0x2E2) return CallMethod<CTask*>(0x00AB8AA0, this, 0x19D, pPed);
    if (st == 0x19D) return CallMethod<CTask*>(0x00AB8AA0, this, 0x516, pPed);
    if (st == 0xCA) {
        if (CVehicle* pV = GetPedVeh(pPed); pV && IsPedInVeh(pPed)) {
            Call<void>(0x00AA7010, pV, pPed, m_pAimerPed);
            return CallMethod<CTask*>(0x00AB8AA0, this, 0x2E2, pPed);
        }
        return CallMethod<CTask*>(0x00AB8AA0, this, 0x19D, pPed);
    }
    return nullptr;
}

CTask* CTaskComplexReactToGunAimedAt::CreateFirstSubTask_Impl(CPed* pPed) {
    return CallMethod<CTask*>(0x00AB8AA0, this, 0xCA, pPed);
}

CTask* CTaskComplexReactToGunAimedAt::ControlSubTask_Impl(CPed* pPed) {
    if (!m_pAimerPed || ((Field<uint32_t>(this, 0x0C) >> 1) & 1)) {
        return AbortTaskFlagged(m_pSubTask, pPed, 1, nullptr)
            ? CallMethod<CTask*>(0x00AB8AA0, this, 0x516, pPed)
            : m_pSubTask;
    }
    CTaskVec4* pAP = MatrixPosPtr(m_pAimerPed);
    CTaskVec4* pPP = MatrixPosPtr(pPed);
    float heading = Call<float>(0x00A4E400, Call<float>(0x00A4E320, pAP->x - pPP->x, pAP->y - pPP->y, 0.0f, 0.0f));
    CallMethod<void>(0x0089D110, pPed, heading);
    RequestLookAt(pPed, "CTaskComplexReactToGunAimedAt", m_pAimerPed);

    if (GetTaskTypeVirt(m_pSubTask) == 0x19D) {
        bool bStop = false;
        if (m_nReactionTimerMs > 0) {
            m_nReactionTimerMs -= Call<int32_t>(0x00448330);
            if (m_nReactionTimerMs <= 0) { m_nReactionTimerMs = 1; bStop = true; }
        }
        if (!bStop && DistSq3(*pPP, *pAP) < RFloat(0x00DCB2A0)) bStop = true;
        if (bStop) {
            uint32_t& guard = StaticRef<uint32_t>(0x01667CF4);
            uint32_t& hash = StaticRef<uint32_t>(0x01667CF0);
            if (!(guard & 1u)) {
                guard |= 1u;
                hash = Call<uint32_t>(0x005B1C30, "GUN_COOL", 0);
            }
            if (!CallMethod<bool>(0x00A58510, PtrAt(pPed, 0x580)) || Field<uint32_t>(pPed, 0x628) != hash) {
                if (CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0))
                    return CallMethod<CTask*>(0x00AB8AA0, this, 0x516, pPed);
            }
        }
    }
    return m_pSubTask;
}

CTaskComplexReactToRanPedOver* CTaskComplexReactToRanPedOver::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x009B8610, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexReactToRanPedOver::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x009B85C0, pMem, m_pVehicle, m_pVictimPed, m_fImpactSpeed, m_nReactionType) : nullptr;
}

eTaskType CTaskComplexReactToRanPedOver::GetTaskType_Impl() { return TASK_COMPLEX_REACT_TO_RAN_PED_OVER; }

CTask* CTaskComplexReactToRanPedOver::CreateNextSubTask_Impl(CPed* pPed) {
    if (!m_pVictimPed) {
        if (IsPedInVeh(pPed)) return CallMethod<CTask*>(0x009BBFE0, this, 0x516, pPed);
        return CallMethod<CTask*>(0x009BBFE0, this, (GetTaskTypeVirt(m_pSubTask) == 0x2DE) ? 0x11A : 0x2DE, pPed);
    }
    int32_t st = GetTaskTypeVirt(m_pSubTask);
    if (st == 0x11D) {
        int32_t mt = CallMethod<int32_t>(0x004486A0, m_pSubTask);
        if (mt == 0x11A) return CallMethod<CTask*>(0x009BBFE0, this, 0x2DE, pPed);
        if (mt == 0x386) return CallMethod<CTask*>(0x009BBFE0, this, 0x16C, pPed);
        if (mt == 0x387) return CallMethod<CTask*>(0x009BBFE0, this, 0x386, pPed);
        return nullptr;
    }
    if (st == 0x16C) return CallMethod<CTask*>(0x009BBFE0, this, IsPedInVeh(pPed) ? 0x516 : 0x11A, pPed);
    if (st == 0x2DE) {
        if (IsPedInVeh(pPed)) return CallMethod<CTask*>(0x009BBFE0, this, 0x516, pPed);
        if (m_pVehicle && CallMethod<CPed*>(0x009C6D20, m_pVehicle, 0))
            return CallMethod<CTask*>(0x009BBFE0, this, 0x516, pPed);
        return CallMethod<CTask*>(0x009BBFE0, this, 0x11A, pPed);
    }
    if (st == 0x2E2) {
        if (IsPedInVeh(pPed)) return nullptr;
        return CallMethod<CTask*>(0x009BBFE0, this, (m_nReactionType == 2) ? 0x387 : 0x386, pPed);
    }
    if (st == 0x76C) return CallMethod<CTask*>(0x009BBFE0, this, 0x516, pPed);
    return nullptr;
}

CTask* CTaskComplexReactToRanPedOver::CreateFirstSubTask_Impl(CPed* pPed) {
    if (!IsPedInVeh(pPed) || !m_pVictimPed || Field<uint8_t>(pPed, 0x219) != 0) return nullptr;
    int32_t pedType = Field<int32_t>(Field<void*>(pPed, 0x21C), 0x12C);
    if (pedType == 0x10 || pedType == 2 || pedType == 0x11) return nullptr;

    if (m_nReactionType == 0) {
        void* pEnterTask = CallMethod<void*>(0x009C2FD0, GetPedIntel(m_pVictimPed), 0x2DE);
        if (pEnterTask && Field<CVehicle*>(pEnterTask, 0x18) == m_pVehicle) m_nReactionType = 3;
    }
    if (m_nReactionType == 0) {
        bool bCanSpeak = CallMethod<bool>(0x00A584D0, PtrAt(pPed, 0x580), StaticRef<const char*>(0x00F2F2D0));
        float r = RandRangeF(0.0f, 1.0f);
        bool bFriendly = CallMethod<bool>(0x009C4EF0, GetPedIntel(pPed), m_pVictimPed);
        if (m_fImpactSpeed > StaticRef<float>(0x00F2F588)) {
            if (r < RFloat(0x00DCE03C) || bFriendly) {
                int32_t seat = CallMethod<int32_t>(0x009C6E40, m_pVehicle, pPed);
                int32_t exitScore = Call<int32_t>(0x00A2CCB0, pPed, m_pVehicle, seat, 0, 1, 0, 0);
                if (!bFriendly && (r < RFloat(0x00DCC5FC) || !bCanSpeak))
                    m_nReactionType = (exitScore <= 0) ? 3 : 1;
                else
                    m_nReactionType = (exitScore <= 0) ? 4 : 2;
            } else if (r < RFloat(0x00DCC5F4) && bCanSpeak) {
                m_nReactionType = 4;
            } else {
                m_nReactionType = 3;
            }
        } else {
            m_nReactionType = (bFriendly || (r >= RFloat(0x00DCE03C) && bCanSpeak)) ? 4 : 3;
        }
    }

    switch (m_nReactionType) {
    case 1: case 2:
        SayAmbientSpeech(pPed, "SHIT");
        return CallMethod<CTask*>(0x009BBFE0, this, 0x2E2, pPed);
    case 3: case 4:
        return CallMethod<CTask*>(0x009BBFE0, this, 0x16C, pPed);
    case 5:
        SayAmbientSpeech(pPed, "SHIT");
        return CallMethod<CTask*>(0x009BBFE0, this, 0x76C, pPed);
    default:
        return nullptr;
    }
}

CTask* CTaskComplexReactToRanPedOver::ControlSubTask_Impl(CPed* pPed) {
    if (m_pSubTask) {
        int32_t st = GetTaskTypeVirt(m_pSubTask);
        if (st == 0x11D) {
            void* pIntel = GetPedIntel(pPed);
            if (Field<int32_t>(pIntel, 0x264) > StaticRef<const int32_t>(0x00D81C68)) {
                Field<int32_t>(pIntel, 0x264) = 0;
                return CallMethod<CTask*>(0x009BBFE0, this, 0x516, pPed);
            }
        } else if (st != 0x2DE && m_pVictimPed) {
            RequestLookAt(pPed, "CTaskComplexReactToRanPedOver", m_pVictimPed);
        }
    }
    return m_pSubTask;
}

CTaskComplexShockingEventFlee* CTaskComplexShockingEventFlee::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00CC4890, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexShockingEventFlee::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    CTask* pClone = pMem ? CallMethod<CTask*>(0x00CC4870, pMem, &m_nEventType) : nullptr;
    if (pClone) Field<uint8_t>(pClone, 0x70) = m_bFlag70;
    return pClone;
}

eTaskType CTaskComplexShockingEventFlee::GetTaskType_Impl() { return TASK_COMPLEX_SHOCKING_EVENT_FLEE; }
int32_t CTaskComplexShockingEventFlee::GetShockingReactionType_Impl() { return 4; }

bool CTaskComplexShockingEventFlee::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (!AbortTaskFlagged(m_pSubTask, pPed, priority, pEvent)) return false;
    CallMethod<void>(0x00CC4720, this, pPed);
    return true;
}

void* CTaskComplexShockingEventFlee::GetAvoidancePos_Impl(CPed* /*pPed*/) {
    bool bValid = m_bHasSourceEntity ? (m_pSourceEntity != nullptr)
        : (m_pSourceEntity == nullptr && (m_vEventPos.x * m_vEventPos.x + m_vEventPos.y * m_vEventPos.y + m_vEventPos.z * m_vEventPos.z) > RFloat(0x00DCE034));
    if (!bValid) return nullptr;
    void* pObj = CallMethod<void*>(0x0096D520, StaticRef<void*>(0x01706E8C));
    if (!pObj) return nullptr;
    if (m_pSourceEntity) return CallMethod<void*>(0x00C77050, pObj, m_pSourceEntity, 1, 1, m_nEventType);
    CTaskVec4 pos = m_vEventPos;
    return CallMethod<void*>(0x00C77000, pObj, &pos, 1, 1, m_nEventType);
}

CTask* CTaskComplexShockingEventFlee::CreateNextSubTask_Impl(CPed* pPed) {
    if (GetTaskTypeVirt(m_pSubTask) == 0x16E && m_pSourceEntity && IsEntityPed(m_pSourceEntity) &&
        !CallMethod<bool>(0x009C4EF0, GetPedIntel(pPed), m_pSourceEntity)) {
        void* pMem = TaskPoolAllocRaw();
        CTask* pTask = pMem ? CallMethod<CTask*>(0x00A74C30, pMem, m_pSourceEntity, 0.0f) : nullptr;
        if (pTask) {
            Field<uint32_t>(pTask, 0x60) |= 8u;
            if (m_nEventType < 0x1B) Field<uint32_t>(pTask, 0x60) &= ~0x40000u;
        }
        return pTask;
    }
    CallMethod<void>(0x00CC4720, this, pPed);
    return nullptr;
}

CTask* CTaskComplexShockingEventFlee::CreateFirstSubTask_Impl(CPed* pPed) {
    bool bValid = m_bHasSourceEntity ? (m_pSourceEntity != nullptr)
        : (m_pSourceEntity == nullptr && (m_vEventPos.x * m_vEventPos.x + m_vEventPos.y * m_vEventPos.y + m_vEventPos.z * m_vEventPos.z) > RFloat(0x00DCE034));
    if (!bValid) return nullptr;
    CTaskVec4 vPos = m_vEventPos;
    if (Field<uint8_t>(ModelInfoAt(Field<int16_t>(pPed, 0x2E)), 0xEE) < 3) {
        if (m_nEventType >= 0x1B || (m_nEventType >= 0x15 && RandRangeF(0.0f, 1.0f) < RFloat(0x00EBE144))) {
            CallMethod<void>(0x00A5AA70, PtrAt(pPed, 0x580), "PANIC", 0, 0, StaticRef<uint32_t>(0x016620C4), -1, 0, 0, 1.0f, 0, 0);
        }
    }
    if (m_pSourceEntity && IsEntityPed(m_pSourceEntity) && !CallMethod<bool>(0x009C4EF0, GetPedIntel(pPed), m_pSourceEntity)) {
        if ((m_nEventType == 0x1B || m_nEventType == 0x1C || m_nEventType == 0x1D) &&
            !IsPedInVeh(pPed) && StaticRef<uint32_t>(0x017168D4) < GameTimeMs() &&
            (Field<uint8_t>(pPed, 0xF4) & 4) && RandRangeF(0.0f, 1.0f) < RFloat(0x00DCE03C)) {
            StaticRef<uint32_t>(0x017168D4) = GameTimeMs() + 0x4E20;
            void* pMem = TaskPoolAllocRaw();
            return pMem ? CallMethod<CTask*>(0x008F5E00, pMem, "REPORT_GUNFIRE", 1, m_pSourceEntity) : nullptr;
        }
        void* pMem = TaskPoolAllocRaw();
        CTask* pTask = pMem ? CallMethod<CTask*>(0x00A74C30, pMem, m_pSourceEntity, 0.0f) : nullptr;
        if (pTask) {
            uint32_t f = (Field<uint32_t>(pTask, 0x60) | 8u);
            f = (f & ~0x10u) | (static_cast<uint32_t>(m_bFlag70) << 4);
            if (m_nEventType < 0x1B) f &= ~0x40000u;
            Field<uint32_t>(pTask, 0x60) = f;
        }
        return pTask;
    }
    if (!IsPedInVeh(pPed)) {
        void* pMem = TaskPoolAllocRaw();
        CTask* pTask = pMem ? CallMethod<CTask*>(0x00AA8510, pMem, &vPos, 0, RFloat(0x00EBE294), StaticRef<const int32_t>(0x00D901DC), 0) : nullptr;
        if (pTask) {
            uint32_t f = (Field<uint32_t>(pTask, 0x6C) | 8u);
            Field<uint32_t>(pTask, 0x6C) = (f & ~0x10u) | (static_cast<uint32_t>(m_bFlag70) << 4);
        }
        return pTask;
    }
    if (CVehicle* pV = GetPedVeh(pPed)) {
        void* pMem = TaskPoolAllocRaw();
        return pMem ? CallMethod<CTask*>(0x009B73B0, pMem, pV, &vPos, 0, 0, 0) : nullptr;
    }
    return nullptr;
}

CTask* CTaskComplexShockingEventFlee::ControlSubTask_Impl(CPed* pPed) {
    bool bValid = m_bHasSourceEntity ? (m_pSourceEntity != nullptr)
        : (m_pSourceEntity == nullptr && (m_vEventPos.x * m_vEventPos.x + m_vEventPos.y * m_vEventPos.y + m_vEventPos.z * m_vEventPos.z) > RFloat(0x00DCE034));
    if (!bValid || !CallMethod<bool>(0x00CC46A0, this, pPed)) {
        if (AbortTaskFlagged(this, pPed, 1, nullptr)) {
            CallMethod<void>(0x00CC4720, this, pPed);
            return nullptr;
        }
    }
    return m_pSubTask;
}

// ============================================================================
// Aiming, Cover & Player Gun Complex Tasks
// ============================================================================

CTaskComplexGoIntoCover* CTaskComplexGoIntoCover::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A76C00, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexGoIntoCover::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A76BA0, pMem, m_pTargetEntity, &m_vCoverPos, m_fParam34, static_cast<uint32_t>(m_bFindDynamicCover)) : nullptr;
}

eTaskType CTaskComplexGoIntoCover::GetTaskType_Impl() { return TASK_COMPLEX_GO_INTO_COVER; }

CTask* CTaskComplexGoIntoCover::CreateFirstSubTask_Impl(CPed* pPed) {
    if (m_bFindDynamicCover) {
        CallMethod<void>(0x0089DC70, pPed);
        void* pCov = Call<void*>(0x00C6B670, &m_vCoverPos, 0, 2, 0, 0, 1);
        if (!pCov) return nullptr;
        CallMethod<void>(0x0089E480, pPed, pCov);
        CTaskVec4 vOut{};
        CTaskVec4* pN = CallMethod<CTaskVec4*>(0x00C68950, Field<void*>(pPed, 0xD78), &vOut, MatrixForwardPtr(pPed));
        float sc = RFloat(0x00D82338);
        m_vCoverPos.x += pN->x * sc;
        m_vCoverPos.y += pN->y * sc;
        m_vCoverPos.z += pN->z * sc;
        CallMethod<void>(0x00C688E0, Field<void*>(pPed, 0xD78), pPed);
    }
    if (Field<uint8_t>(pPed, 0x219) != 0) {
        if (!Field<void*>(pPed, 0xD78)) return nullptr;
        void* pMem = TaskPoolAllocRaw();
        CTask* pTask = pMem ? CallMethod<CTask*>(0x009AD950, pMem) : nullptr;
        if (pTask) Field<uint8_t>(pTask, 0x50) = 1;
        return pTask;
    }
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A75440, pMem, m_pTargetEntity, &m_vCoverPos, 1, 1, m_fParam34) : nullptr;
}

CTaskComplexGoToPointAiming* CTaskComplexGoToPointAiming::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A0A660, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexGoToPointAiming::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A0E630, pMem, m_nMoveState, &m_vTargetPos, m_pAimEntity, &m_vAimPos, m_fTargetRadius, m_fSlowDownDist, static_cast<uint32_t>(m_bUseNavMesh)) : nullptr;
}

eTaskType CTaskComplexGoToPointAiming::GetTaskType_Impl() { return TASK_COMPLEX_GO_TO_POINT_AIMING; }

CTask* CTaskComplexGoToPointAiming::CreateFirstSubTask_Impl(CPed* /*pPed*/) {
    void* pMoveMem = TaskPoolAllocRaw();
    CTask* pMove = nullptr;
    if (pMoveMem) {
        pMove = m_bUseNavMesh
            ? CallMethod<CTask*>(0x009F5C90, pMoveMem, m_nMoveState, &m_vTargetPos, m_fTargetRadius, m_fSlowDownDist, -1, 1, 0, 0, 0.0f, 1)
            : CallMethod<CTask*>(0x00A0DF00, pMoveMem, m_nMoveState, &m_vTargetPos, m_fTargetRadius, m_fSlowDownDist, 0, 0);
    }
    void* pGunMem = TaskPoolAllocRaw();
    int32_t gunMode = (GetTaskTypeVirt(this) == 0x385) ? 5 : 2;
    CTask* pGun = pGunMem ? CallMethod<CTask*>(0x00A5FD80, pGunMem, gunMode, m_pAimEntity, &m_vAimPos, RFloat(0x00EBE3D0), 0, 1, 1, 1.0f) : nullptr;
    void* pCtrlMem = TaskPoolAllocRaw();
    return pCtrlMem ? CallMethod<CTask*>(0x00A1D830, pCtrlMem, pMove, pGun, 0, 0.0f) : nullptr;
}

CTask* CTaskComplexGoToPointAiming::ControlSubTask_Impl(CPed* pPed) {
    if (GetPedWeaponObj(pPed)) {
        CallMethod<void>(0x0089D030, pPed, static_cast<uint8_t>(1));
        CallMethod<void>(0x0089D130, pPed, m_pAimEntity ? EntityPosPtr(m_pAimEntity) : &m_vAimPos);
    }
    if (Field<int32_t>(GetPedIntel(pPed), 0x264) >= StaticRef<const int32_t>(0x00D81C68)) {
        uint8_t evBuf[0x10];
        CallMethod<void>(0x0091A1A0, evBuf, GetTaskTypeVirt(this));
        CallMethod<void>(0x00AA80D0, PtrAt(GetPedIntel(pPed), 0x84), evBuf, 0, 1);
        CallMethod<void>(0x0091A1E0, evBuf);
    }
    return m_pSubTask;
}

CTask* CTaskComplexGoToPointShooting::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A0E710, pMem, m_nMoveState, &m_vTargetPos, m_pAimEntity, &m_vAimPos, m_fTargetRadius, m_fSlowDownDist, static_cast<uint32_t>(m_bUseNavMesh)) : nullptr;
}

eTaskType CTaskComplexGoToPointShooting::GetTaskType_Impl() { return TASK_COMPLEX_GO_TO_POINT_SHOOTING; }

CTaskComplexMoveAroundCoverPoints* CTaskComplexMoveAroundCoverPoints::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A0B510, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexMoveAroundCoverPoints::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A10C50, pMem, m_nParam50, &m_vCoverCenter, m_nCornerState, static_cast<uint32_t>(m_bFlag54), static_cast<uint32_t>(m_bFlag55), &m_vDestPos) : nullptr;
}

eTaskType CTaskComplexMoveAroundCoverPoints::GetTaskType_Impl() { return TASK_COMPLEX_MOVE_AROUND_COVER_POINTS; }
void* CTaskComplexMoveAroundCoverPoints::GetMoveInterface_Impl() { return this ? &m_vtableMoveInterface : nullptr; }

CTask* CTaskComplexMoveAroundCoverPoints::CreateNextSubTask_Impl(CPed* pPed) {
    if (!m_bFlag54 && DistSq2(m_vCurrentTarget, *MatrixPosPtr(pPed)) < RFloat(0x00D50964) && m_nCornerState != 2) {
        void* pCovInfo = CallMethod<void*>(0x00A0B540, this, pPed);
        if (Call<bool>(0x00A10CF0, pPed, &m_vCoverCenter, pCovInfo, &m_nCornerState, 0)) {
            CallMethod<void>(0x00A10DD0, this, pPed);
            if (DistSq2(m_vCurrentTarget, *MatrixPosPtr(pPed)) > RFloat(0x00D50964)) {
                void* pMem = TaskPoolAllocRaw();
                return pMem ? CallMethod<CTask*>(0x00A13680, pMem, m_fMoveBlendRatio, &m_vCurrentTarget, RFloat(0x00DCE034), 0, 0) : nullptr;
            }
        }
    }
    return nullptr;
}

CTask* CTaskComplexMoveAroundCoverPoints::CreateFirstSubTask_Impl(CPed* pPed) {
    CallMethod<void>(0x00A10DD0, this, pPed);
    CallMethod<void>(0x0089D030, pPed, static_cast<uint8_t>(1));
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A13680, pMem, m_fMoveBlendRatio, &m_vCurrentTarget, RFloat(0x00DCE034), 0, 0) : nullptr;
}

CTask* CTaskComplexMoveAroundCoverPoints::ControlSubTask_Impl(CPed* pPed) {
    CallMethod<void>(0x0089D030, pPed, static_cast<uint8_t>(1));
    Field<uint32_t>(Field<void*>(pPed, 0xA90), 0x50) |= 0x10000u;
    if (!Field<void*>(pPed, 0xD78)) {
        AbortTaskFlagged(m_pSubTask, pPed, 2, nullptr);
        return nullptr;
    }
    void* pMoveSub = (GetTaskTypeVirt(m_pSubTask) == 0x384) ? m_pSubTask : nullptr;
    bool bUpdated = CallMethod<bool>(0x00A10DD0, this, pPed);
    bool bReached = bUpdated;
    if (!bReached && pMoveSub) {
        void* pIf = PtrAt(pMoveSub, 0x14);
        auto getMbr = reinterpret_cast<float(__thiscall*)(void*)>((*reinterpret_cast<void***>(pIf))[2]);
        bReached = (Call<int32_t>(0x00A28660, getMbr(pIf)) == 1);
    }
    if (bReached) {
        if (pMoveSub) {
            CTaskVec4 vel{}; GetVelocityVirt(pPed, &vel);
            if ((vel.x * vel.x + vel.y * vel.y + vel.z * vel.z) > RFloat(0x00D50398) &&
                (Field<uint8_t>(Field<void*>(pPed, 0xD78), 0) & 0x60u) == 0x40u) {
                void* pIf = PtrAt(m_pSubTask, 0x14);
                auto setState = reinterpret_cast<void(__thiscall*)(void*, int32_t)>((*reinterpret_cast<void***>(pIf))[3]);
                setState(pIf, 1);
                return m_pSubTask;
            }
        }
        AbortTaskFlagged(m_pSubTask, pPed, 2, nullptr);
        return nullptr;
    }
    if (GetTaskTypeVirt(m_pSubTask) == 0x384) {
        void* pIf = PtrAt(m_pSubTask, 0x14);
        auto setTarget = reinterpret_cast<void(__thiscall*)(void*, CPed*, CTaskVec4*, int32_t)>((*reinterpret_cast<void***>(pIf))[9]);
        auto setState = reinterpret_cast<void(__thiscall*)(void*, int32_t)>((*reinterpret_cast<void***>(pIf))[3]);
        setTarget(pIf, pPed, &m_vCurrentTarget, 0);
        setState(pIf, 2);
    }
    return m_pSubTask;
}

CTaskComplexNewUseCover* CTaskComplexNewUseCover::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A77C10, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexNewUseCover::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    CTask* pClone = pMem ? CallMethod<CTask*>(0x00A77B40, pMem, m_pThreatEntity, &m_vThreatPos, static_cast<uint32_t>(m_bFlag34)) : nullptr;
    if (pClone && (m_nCoverFlags & 4)) {
        uint8_t bit1 = (m_nCoverFlags & 2u);
        Field<uint8_t>(pClone, 0x35) = (Field<uint8_t>(pClone, 0x35) & ~2u) | bit1 | 4u;
    }
    return pClone;
}

eTaskType CTaskComplexNewUseCover::GetTaskType_Impl() { return TASK_COMPLEX_NEW_USE_COVER; }

bool CTaskComplexNewUseCover::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (!AbortTaskFlagged(m_pSubTask, pPed, priority, pEvent)) return false;
    CallMethod<void>(0x008D9F80, m_aLosHelper);
    CallMethod<void>(0x00A28750, this);
    return true;
}

CTask* CTaskComplexNewUseCover::CreateNextSubTask_Impl(CPed* pPed) {
    m_nCoverFlags |= 1;
    CTask* pNext = CallMethod<CTask*>(0x00A94D70, this, pPed);
    if (!pNext) CallMethod<void>(0x00A28750, this);
    return pNext;
}

CTask* CTaskComplexNewUseCover::CreateFirstSubTask_Impl(CPed* pPed) {
    if (!(m_nCoverFlags & 4)) CallMethod<void>(0x00A7DBE0, this, pPed, 1);
    CTask* pFirst = CallMethod<CTask*>(0x00A94D70, this, pPed);
    CallMethod<void>(0x00A78110, this, pPed);
    return pFirst;
}

CTask* CTaskComplexNewUseCover::ControlSubTask_Impl(CPed* pPed) {
    Field<uint32_t>(pPed, 0x2A0) |= 0x400u;
    if (!Field<void*>(pPed, 0xD78)) {
        if (AbortTaskFlagged(m_pSubTask, pPed, 1, nullptr) || AbortTaskFlagged(m_pSubTask, pPed, 2, nullptr)) {
            CallMethod<void>(0x00A28750, this);
            return nullptr;
        }
    } else {
        Field<uint32_t>(pPed, 0x26C) |= 0x800u;
    }
    m_fTimeInCover += GameTimeStep();
    CallMethod<void>(0x00A78110, this, pPed);

    void* pWeap = GetPedWeaponObj(pPed);
    if (pWeap && Field<int32_t>(pWeap, 0x1C) == 3 && m_nCoverState != 7) {
        int32_t wType = Field<int32_t>(pWeap, 0x18);
        GetWeaponInfo(wType);
        int32_t fireDelay = 0;
        if (CallMethod<bool>(0x0089C780, pPed)) {
            fireDelay = Field<int32_t>(GetWeaponInfo(wType), 0x9C);
        } else {
            fireDelay = Field<int32_t>(GetWeaponInfo(wType), 0x94);
            if (CallMethod<bool>(0x00454450, pPed)) {
                int32_t animGrp = Field<int32_t>(GetWeaponInfo(wType), 0x28);
                if (Call<void*>(0x00909430, animGrp, 0xC8))
                    fireDelay = Field<int32_t>(GetWeaponInfo(wType), 0x98);
            }
        }
        if (NetworkMode() == 2 && Call<bool>(0x00462F90) && IsPedPlayerVirt(pPed)) {
            void* pPlr = Field<void*>(pPed, 0x228);
            if (pPlr && Field<float>(pPlr, 0x5A0) > RFloat(0x00D503BC))
                fireDelay = static_cast<int32_t>(static_cast<float>(fireDelay) * Field<float>(pPlr, 0x5A0));
        }
        Field<uint32_t>(pWeap, 0x20) = GameTimeMs() + static_cast<uint32_t>(fireDelay);
    }

    if (CTask* pNext = CallMethod<CTask*>(0x00A94D70, this, pPed)) {
        if (AbortTaskFlagged(m_pSubTask, pPed, 1, nullptr) || AbortTaskFlagged(m_pSubTask, pPed, 2, nullptr))
            return pNext;
    }
    if (m_nCoverState == 0x16) {
        if (AbortTaskFlagged(m_pSubTask, pPed, 1, nullptr) || CallMethod<bool>(0x00438870, m_pSubTask, pPed, 2, 0)) {
            CallMethod<void>(0x00A28750, this);
            return nullptr;
        }
    }
    return m_pSubTask;
}

CTaskComplexPlayerGun* CTaskComplexPlayerGun::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x009AF110, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexPlayerGun::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x009AE210, pMem) : nullptr;
}

eTaskType CTaskComplexPlayerGun::GetTaskType_Impl() { return TASK_COMPLEX_PLAYER_GUN; }

bool CTaskComplexPlayerGun::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (!AbortTaskFlagged(m_pSubTask, pPed, priority, pEvent)) return false;
    CallMethod<void>(0x008DA420, m_aAnimRequest);
    m_nAnimGroupId = -1;
    m_bAnimLoaded = 0;
    m_nAnimFlags = 0;
    CallMethod<void>(0x009AE270, this);
    return true;
}

CTask* CTaskComplexPlayerGun::CreateNextSubTask_Impl(CPed* /*pPed*/) {
    CallMethod<void>(0x008DA420, m_aAnimRequest);
    m_nAnimGroupId = -1;
    m_bAnimLoaded = 0;
    m_nAnimFlags = 0;
    return nullptr;
}

CTask* CTaskComplexPlayerGun::CreateFirstSubTask_Impl(CPed* pPed) {
    if (!CallMethod<bool>(0x0089C7A0, pPed) && CallMethod<bool>(0x0089C780, pPed))
        CallMethod<void>(0x008A70C0, pPed, 0, -1);
    int32_t slotIdx = Field<int32_t>(pPed, 0x2C8) + 5;
    void* pWeapInfo = GetWeaponInfo(Field<int32_t>(pPed, 0x2B0 + slotIdx * 12));
    if (Field<int32_t>(pWeapInfo, 8) == 3 && Field<int32_t>(pWeapInfo, 0x0C) != 0 &&
        ((Field<uint32_t>(pWeapInfo, 0x20) >> 6) & 1)) {
        CallMethod<void>(0x009B4B20, this, pPed);
        void* pMem = TaskPoolAllocRaw();
        return pMem ? CallMethod<CTask*>(0x00CABAA0, pMem, 0) : nullptr;
    }
    void* pMem = TaskPoolAllocRaw();
    CTask* pGun = pMem ? CallMethod<CTask*>(0x00A5FD80, pMem, 1, nullptr, nullptr, RFloat(0x00EBDED4), 0, 1, 1, 1.0f) : nullptr;
    if (pGun) {
        Field<uint32_t>(pGun, 0x74) |= 0x20040u;
        if (Field<int32_t>(pWeapInfo, 4) == 6) Field<uint32_t>(pGun, 0x74) |= 0x01000008u;
        if (StaticRef<uint8_t>(0x00F2F065) != 0) Field<uint32_t>(pGun, 0x74) |= 0x100u;
        void* pPad = (pPed && IsPedPlayerVirt(pPed)) ? CallMethod<void*>(0x009BE5D0, pPed) : nullptr;
        if (StaticRef<int32_t>(0x010C7A14) != 0 && (!pPad || Field<uint8_t>(pPad, 0x328D) == 0))
            Field<uint32_t>(pGun, 0x74) |= 0x80000000u;
    }
    CallMethod<void>(0x009B4B20, this, pPed);
    return pGun;
}

CTask* CTaskComplexPlayerGun::ControlSubTask_Impl(CPed* pPed) {
    CallMethod<void>(0x009B4B20, this, pPed);
    StaticRef<uint32_t>(0x017243D8) |= 0x40u;
    Call<void>(0x0098CA30, 0);
    bool bCrouch = CallMethod<bool>(0x0089C780, pPed);
    Field<uint32_t>(m_pSubTask, 0x9C) &= ~1u;
    if (!bCrouch) {
        if (m_nAnimGroupId == -1) m_nAnimGroupId = Call<int32_t>(0x00981E90, pPed, &m_nAnimFlags, 0, 4);
    } else if (m_nAnimGroupId != -1) {
        CallMethod<void>(0x008DA420, m_aAnimRequest);
        if (GetTaskTypeVirt(m_pSubTask) == 0x410) Field<uint32_t>(m_pSubTask, 0x9C) &= ~1u;
        m_nAnimGroupId = -1;
        m_bAnimLoaded = 0;
    }

    if (m_nAnimGroupId != -1) {
        if (!m_bAnimLoaded && CallMethod<bool>(0x008DA460, m_aAnimRequest, m_nAnimGroupId, m_nAnimFlags))
            m_bAnimLoaded = 1;
        if (m_bAnimLoaded && GetTaskTypeVirt(m_pSubTask) == 0x410) {
            int32_t idx = Call<int32_t>(0x00908A00, m_nAnimGroupId);
            Field<uint32_t>(m_pSubTask, 0x9C) |= 1u;
            Field<int32_t>(m_pSubTask, 0xA0) = idx;
        }
    } else {
        m_bAnimLoaded = 0;
        if (GetTaskTypeVirt(m_pSubTask) == 0x410) Field<uint32_t>(m_pSubTask, 0x9C) &= ~1u;
    }

    if (m_pSecondAimEntity) {
        CleanUpRef(m_pSecondAimEntity, &m_pSecondAimEntity);
        m_pSecondAimEntity = nullptr;
    }

    void* pWeapObj = Field<void*>(pPed, 0x2DC);
    void* pWeap = GetPedWeaponObj(pPed);
    if (!pWeap || !pWeapObj) { CallMethod<void>(0x009AE270, this); return m_pSubTask; }
    void* pWeapInfo = GetWeaponInfo(Field<int32_t>(pWeap, 0x18));
    bool bIsProj = (Field<int32_t>(pWeapInfo, 8) == 3 &&
                    (Field<int32_t>(pWeapInfo, 0x0C) == 3 || Field<int32_t>(pWeapInfo, 0x0C) == 4));
    if (!(((Field<uint32_t>(pWeapInfo, 0x20) >> 5) & 1) || bIsProj)) {
        CallMethod<void>(0x009AE270, this);
        return m_pSubTask;
    }

    CEntity* pAimTarget = Field<CEntity*>(pPed, 0x3A8);
    bool bValidLock = false;
    if (pAimTarget) {
        uint32_t entType = (Field<uint32_t>(pAimTarget, 0x28) >> 6) & 0xFu;
        bValidLock = (entType == 3 || entType == 6);
    }
    if (!bValidLock) {
        void* pPlrInfo = Field<void*>(pPed, 0x228);
        void* pPlr = pPlrInfo ? PtrAt(pPlrInfo, 0x60) : nullptr;
        if (!pPlr || !(Field<uint8_t>(pPlr, 0x3D0) & 8)) { CallMethod<void>(0x009AE270, this); return m_pSubTask; }
        CTaskVec4 vStart{}, vEnd{};
        if (!CallMethod<bool>(0x009793D0, pWeap, pPed, Field<void*>(pWeapObj, 0x20), &vStart, &vEnd)) {
            CallMethod<void>(0x009AE270, this);
            return m_pSubTask;
        }
        pAimTarget = Call<CEntity*>(0x009AF1B0, pPed, &vStart, &vEnd, 0, 1);
        m_pSecondAimEntity = Call<CEntity*>(0x009AF1B0, pPed, &vStart, &vEnd, 1, 0);
        if (m_pSecondAimEntity) RegisterRef(m_pSecondAimEntity, &m_pSecondAimEntity);
        if (!pAimTarget) { CallMethod<void>(0x009AE270, this); return m_pSubTask; }
    }

    if (pAimTarget != m_pAimedAtEntity) {
        CallMethod<void>(0x009AE270, this);
        m_pAimedAtEntity = pAimTarget;
        RegisterRef(pAimTarget, &m_pAimedAtEntity);
        return m_pSubTask;
    }

    int32_t evVal = 0; uint8_t evFlag = 0;
    if (CallMethod<bool>(0x009C2720, GetPedIntel(pPed), &evVal, &evFlag) && evVal != 0x12) {
        CallMethod<void>(0x009AE270, this);
        return m_pSubTask;
    }
    if (!IsEntityPed(m_pAimedAtEntity) || (Field<uint8_t>(m_pAimedAtEntity, 0x268) & 1)) {
        CallMethod<void>(0x009AE270, this);
        return m_pSubTask;
    }

    CPed* pTargetPed = reinterpret_cast<CPed*>(m_pAimedAtEntity);
    float dist = std::sqrt(DistSq3(*EntityPosPtr(pAimTarget), *MatrixPosPtr(pPed)));
    float scaled = (dist - RFloat(0x00D80758)) * RFloat(0x00EBE484);
    if (scaled < 0.0f) scaled = 0.0f;
    float reactThreshold = scaled * RFloat(0x00EBDF84) + RFloat(0x00D80760);

    if (CallMethod<void*>(0x0089DD80, pTargetPed) &&
        Call<bool>(0x00A66F40, pTargetPed, pPed) &&
        CallMethod<CPed*>(0x00A66B40, PtrAt(CallMethod<void*>(0x0089DD80, pTargetPed), 8)) == pPed &&
        GetPedWeaponObj(pPed) && !CallMethod<bool>(0x0045A740, GetPedWeaponObj(pPed))) {
        uint8_t evBuf[0x20];
        CallMethod<void>(0x0091A050, evBuf, pPed, pTargetPed, 0);
        CallMethod<void>(0x00AA80D0, PtrAt(GetPedIntel(pTargetPed), 0x84), evBuf, 0, 1);
        m_fAimTime = 0.0f;
        if (void* pT = CallMethod<void*>(0x00426850, PtrAt(GetPedIntel(pTargetPed), 0x44), 0x25D))
            Field<uint32_t>(pT, 0x34) = GameTimeMs();
        CallMethod<void>(0x0091A0A0, evBuf);
        return m_pSubTask;
    }

    if (CallMethod<bool>(0x009C2E80, GetPedIntel(pTargetPed), MatrixPosPtr(pPed), RFloat(0x00D70DCC), RFloat(0x00D70DD0), RFloat(0x00D8075C), 0.0f)) {
        m_fAimTime += GameTimeStep();
        if (m_fAimTime > reactThreshold) {
            if (((Field<uint32_t>(pWeapInfo, 0x20) >> 5) & 1) && dist < RFloat(0x00D8075C) &&
                (Field<uint8_t>(pTargetPed, 0xA70) == 1 || !(Field<uint8_t>(pTargetPed, 0x268) & 4)) &&
                Field<uint8_t>(pTargetPed, 0x210) == 0) {
                SayAmbientSpeech(pPed, "PULL_GUN");
            }
            uint8_t evBuf[0x20];
            CallMethod<void>(0x00918870, evBuf, pPed);
            CallMethod<void>(0x00AA80D0, PtrAt(GetPedIntel(pTargetPed), 0x84), evBuf, 0, 1);
            m_fAimTime = 0.0f;
            CallMethod<void>(0x009188B0, evBuf);
        }
    }
    return m_pSubTask;
}

CTaskComplexPlayerInCover* CTaskComplexPlayerInCover::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x009AE4D0, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexPlayerInCover::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x009AE490, pMem, static_cast<uint32_t>(m_bFlag18)) : nullptr;
}

eTaskType CTaskComplexPlayerInCover::GetTaskType_Impl() { return TASK_COMPLEX_PLAYER_IN_COVER; }

bool CTaskComplexPlayerInCover::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (!AbortTaskFlagged(m_pSubTask, pPed, priority, pEvent)) return false;
    CallMethod<void>(0x009AE500, this, pPed);
    return true;
}

CTask* CTaskComplexPlayerInCover::CreateNextSubTask_Impl(CPed* pPed) {
    CallMethod<void>(0x009AE500, this, pPed);
    return nullptr;
}

CTask* CTaskComplexPlayerInCover::CreateFirstSubTask_Impl(CPed* pPed) {
    void* pCov = Field<void*>(pPed, 0xD78);
    if (!pCov) return nullptr;
    m_bWasCrouching = CallMethod<uint8_t>(0x0089C780, pPed);
    float scale = RFloat(0x00D805DC);
    CTaskVec4* pPP = MatrixPosPtr(pPed);
    CTaskVec4* pFwd = MatrixForwardPtr(pPed);
    CTaskVec4 vCamDir{StaticRef<float>(0x011DC4C0) * scale, StaticRef<float>(0x011DC4C4) * scale, StaticRef<float>(0x011DC4C8) * scale, 0.0f};
    CTaskVec4 vThreatPos{pPP->x + vCamDir.x, pPP->y + vCamDir.y, pPP->z + vCamDir.z, 0.0f};
    CTaskVec4 vFwdPt{pPP->x + pFwd->x * scale, pPP->y + pFwd->y * scale, pPP->z + pFwd->z * scale, 0.0f};
    CTaskVec4 vCovOut{}, vRelDir{vThreatPos.x - pPP->x, vThreatPos.y - pPP->y, vThreatPos.z - pPP->z, 0.0f};
    Call<bool>(0x00C6C250, pCov, pPed, &vRelDir, &vCovOut, nullptr);
    vCovOut.z += RFloat(0x00D50398);

    CTaskVec4 vFwdRel{vFwdPt.x - pPP->x, vFwdPt.y - pPP->y, vFwdPt.z - pPP->z, 0.0f};
    CTaskVec4 vCovNorm{};
    CallMethod<void>(0x00C68950, Field<void*>(pPed, 0xD78), &vCovNorm, &vFwdRel);
    uint8_t bFaceRight = 0;
    float heading = Call<float>(0x00CB6AB0, pPed, &vCovNorm, &bFaceRight);
    float dist2D = std::sqrt(DistSq2(vCovOut, *pPP));

    if (dist2D < StaticRef<float>(0x00F2F0E0)) {
        void* pMem = TaskPoolAllocRaw();
        CTask* pUse = pMem ? CallMethod<CTask*>(0x00A77B40, pMem, nullptr, &vThreatPos, 0) : nullptr;
        if (pUse) {
            uint8_t bit1 = (bFaceRight == 0) ? 2u : 0u;
            Field<uint8_t>(pUse, 0x35) = (Field<uint8_t>(pUse, 0x35) & ~2u) | bit1 | 4u;
        }
        return pUse;
    }

    if (Field<uint8_t>(pPed, 0x218) == 0 && Field<uint8_t>(pPed, 0x219) != 0 &&
        Field<void*>(pPed, 0xD78) == PtrAt(pPed, 0xE80)) {
        CTaskVec4 vPosN{};
        CallMethod<void>(0x00C68950, Field<void*>(pPed, 0xD78), &vPosN, &vCovNorm);
        CTaskVec4 vSlidePos{vCovOut.x, vCovOut.y, vCovOut.z - RFloat(0x00D50398), 0.0f};
        Call<void>(0x00A7DEB0, pPed, &vPosN, &vSlidePos, static_cast<uint32_t>(bFaceRight == 0), 0);
    }

    uint32_t covType = (Field<uint32_t>(Field<void*>(pPed, 0xD78), 0) >> 3) & 3u;
    int32_t animId = Call<int32_t>(0x00CB5810, pPed, dist2D, static_cast<uint32_t>(bFaceRight), static_cast<uint32_t>(covType != 3));
    void* pSeqMem = TaskPoolAllocRaw();
    CTask* pSeq = pSeqMem ? CallMethod<CTask*>(0x00A20E80, pSeqMem) : nullptr;
    void* pSlideMem = TaskPoolAllocRaw();
    CTask* pSlide = pSlideMem ? CallMethod<CTask*>(0x00CB56F0, pSlideMem, 0x2A, animId, &vCovOut, heading, static_cast<uint32_t>(m_bFlag18 == 0), (bFaceRight ? 2 : 1)) : nullptr;
    CallMethod<void>(0x00A1E770, pSeq, pSlide);
    void* pUseMem = TaskPoolAllocRaw();
    CTask* pUse = pUseMem ? CallMethod<CTask*>(0x00A77B40, pUseMem, nullptr, &vThreatPos, 0) : nullptr;
    CallMethod<void>(0x00A1E770, pSeq, pUse);
    return pSeq;
}

CTask* CTaskComplexPlayerInCover::ControlSubTask_Impl(CPed* pPed) {
    CallMethod<void>(0x009B1020, this, pPed);
    return m_pSubTask;
}

CTaskComplexSeekCover* CTaskComplexSeekCover::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00CB5600, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexSeekCover::Clone_Impl() {
    uint32_t mode = m_nModeFlags & 7u;
    int32_t searchType = static_cast<int32_t>(m_nModeFlags << 26) >> 29;
    CTask* pClone = nullptr;
    if (mode == 0) {
        if (void* pMem = TaskPoolAllocRaw())
            pClone = CallMethod<CTask*>(0x00CB5430, pMem, m_pThreatEntity, &m_vThreatPos, static_cast<uint32_t>(m_bFlag5C), m_nSeekFlags & 1u, m_fMoveBlendRatio, searchType);
    } else if (mode == 1) {
        if (void* pMem = TaskPoolAllocRaw())
            pClone = CallMethod<CTask*>(0x00CB5510, pMem, m_pThreatEntity, &m_vThreatPos, static_cast<uint32_t>(m_bFlag5C), m_nSeekFlags & 1u, &m_vCoverPos, m_fMoveBlendRatio, searchType);
    } else if (mode == 2) {
        if (void* pMem = TaskPoolAllocRaw())
            pClone = CallMethod<CTask*>(0x00CB5980, pMem, m_pThreatEntity, &m_vThreatPos, static_cast<uint32_t>(m_bFlag5C), m_nSeekFlags & 1u, m_pCoverPoint, m_fMoveBlendRatio, searchType);
    }
    if (pClone) {
        uint8_t bit3 = m_nSeekFlags & 8u;
        Field<uint8_t>(pClone, 0x94) = (Field<uint8_t>(pClone, 0x94) & ~8u) | bit3;
    }
    return pClone;
}

eTaskType CTaskComplexSeekCover::GetTaskType_Impl() { return TASK_COMPLEX_SEEK_COVER; }

bool CTaskComplexSeekCover::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (!AbortTaskFlagged(m_pSubTask, pPed, priority, pEvent)) return false;
    CallMethod<void>(0x008D9E40, m_aNavPath);
    CallMethod<void>(0x008D9F80, m_aLosProbe);
    CallMethod<void>(0x0089DC70, pPed);
    return true;
}

CTask* CTaskComplexSeekCover::CreateWaitSubTask_Impl(int32_t durationMs) {
    return CreateDoNothingTask(durationMs);
}

CTask* CTaskComplexSeekCover::CreateNextSubTask_Impl(CPed* pPed) {
    if (GetTaskTypeVirt(m_pSubTask) == 0x2CA) return CreateFirstSubTaskVirt(this, pPed);
    auto createWait = reinterpret_cast<CTask*(__thiscall*)(void*, int32_t)>((*reinterpret_cast<void***>(this))[21]);
    CTask* pResult = nullptr;
    int32_t st = GetTaskTypeVirt(m_pSubTask);
    if (st == 0x11D) {
        int32_t mt = CallMethod<int32_t>(0x004486A0, m_pSubTask);
        if (mt == 0x3AE && Field<void*>(pPed, 0xD78) &&
            CallMethod<float>(0x00444270, MatrixPosPtr(pPed), &m_vFinalCoverPos) > 1.0f) {
            if (void* pCtrl = TaskPoolAllocRaw()) {
                void* pGoMem = TaskPoolAllocRaw();
                CTask* pGo = pGoMem ? CallMethod<CTask*>(0x00A135D0, pGoMem, 2, &m_vFinalCoverPos, RFloat(0x00DC9290), 1, 0) : nullptr;
                pResult = CallMethod<CTask*>(0x00A1D830, pCtrl, pGo, createWait(this, 60000), 0, 0.0f);
            }
        } else if ((mt == 0x384 || mt == 0x3AE) && Field<void*>(pPed, 0xD78) &&
                   CallMethod<float>(0x00444270, MatrixPosPtr(pPed), &m_vFinalCoverPos) > 1.0f) {
            CallMethod<void>(0x0089DC70, pPed);
        }
    } else if ((st == 0x119 || st == 0x41A || st == 0x76D) &&
               (m_nSeekFlags & 8) && (m_nModeFlags & 7u) == 1u &&
               DistSq3(m_vCoverPos, *MatrixPosPtr(pPed)) > RFloat(0x00D50398)) {
        void* pMoveMem = TaskPoolAllocRaw();
        CTask* pMove = pMoveMem ? CallMethod<CTask*>(0x009F5B30, pMoveMem, m_fMoveBlendRatio, &m_vCoverPos, RFloat(0x00D842DC), 1.0f, -1, 1, 0, 0, RFloat(0x00DCE03C), 1) : nullptr;
        if (void* pCtrl = TaskPoolAllocRaw())
            pResult = CallMethod<CTask*>(0x00A1D830, pCtrl, pMove, createWait(this, 60000), 0, 0.0f);
    }

    if (m_aNavPath[0] != 0 || m_aLosProbe[0] != 0) {
        CallMethod<void>(0x008D9F80, m_aLosProbe);
        CallMethod<void>(0x008D9E40, m_aNavPath);
        CallMethod<void>(0x0089DC70, pPed);
    }
    return pResult;
}

CTask* CTaskComplexSeekCover::ControlSubTask_Impl(CPed* pPed) {
    if (GetTaskTypeVirt(m_pSubTask) == 0x2CA) return m_pSubTask;
    if (Field<int32_t>(GetPedIntel(pPed), 0x264) >= StaticRef<const int32_t>(0x00D81C68)) {
        uint8_t evBuf[0x10];
        CallMethod<void>(0x0091A1A0, evBuf, GetTaskTypeVirt(this));
        CallMethod<void>(0x00AA80D0, PtrAt(GetPedIntel(pPed), 0x84), evBuf, 0, 1);
        CallMethod<void>(0x0091A1E0, evBuf);
        return m_pSubTask;
    }

    Field<uint32_t>(pPed, 0x29C) |= 0x10000000u;
    auto createWait = reinterpret_cast<CTask*(__thiscall*)(void*, int32_t)>((*reinterpret_cast<void***>(this))[21]);
    auto isShooting = reinterpret_cast<bool(__thiscall*)(void*)>((*reinterpret_cast<void***>(this))[22]);

    CTaskVec4 vCoverPos{};
    bool bSeeking = (!Field<void*>(pPed, 0xD78) || m_aNavPath[0] != 0 || m_aLosProbe[0] != 0);
    int32_t st = GetTaskTypeVirt(m_pSubTask);
    if (bSeeking && (st == 0x119 || st == 0x76D || st == 0x41A)) {
        if (CallMethod<bool>(0x00CB5B60, this, pPed, &vCoverPos) &&
            CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
            m_vFinalCoverPos = vCoverPos;
            void* pMoveMem = TaskPoolAllocRaw();
            CTask* pMove = pMoveMem ? CallMethod<CTask*>(0x009F5B30, pMoveMem, m_fMoveBlendRatio, &m_vFinalCoverPos, RFloat(0x00DC9290), RFloat(0x00DCD0EC), -1, 1, 0, 0, RFloat(0x00DCE03C), 1) : nullptr;
            uint32_t dm = Field<uint32_t>(CallMethod<void*>(0x008A6530, GetPedIntel(pPed)), 0x8F4);
            if (((dm & 0x1Cu) == 4u || (dm & 0x1Cu) == 0u) && RandRangeF(0.0f, 1.0f) < RFloat(0x00EBE144))
                CallMethod<void>(0x008A70C0, pPed, 1, 1000);
            CTaskVec4* pPP = MatrixPosPtr(pPed);
            float distToCov = CallMethod<float>(0x00426730, &vCoverPos, pPP);
            CTaskVec4 vThreatRel{m_vThreatPos.x - pPP->x, m_vThreatPos.y - pPP->y, m_vThreatPos.z - pPP->z, 0.0f};
            CTaskVec4 vNorm{};
            CallMethod<void>(0x00C68950, Field<void*>(pPed, 0xD78), &vNorm, &vThreatRel);
            uint8_t bFaceRight = 0;
            Call<float>(0x00CB6AB0, pPed, &vNorm, &bFaceRight);
            CallMethod<void>(0x00CB69D0, this, pPed, distToCov, static_cast<uint32_t>(bFaceRight));
            void* pCtrlMem = TaskPoolAllocRaw();
            return pCtrlMem ? CallMethod<CTask*>(0x00A1D830, pCtrlMem, pMove, createWait(this, 60000), 0, 0.0f) : nullptr;
        }
    } else if (!bSeeking) {
        void* pCov = Field<void*>(pPed, 0xD78);
        if (CallMethod<bool>(0x00C68AA0, pCov) || ((Field<uint32_t>(pCov, 0) >> 11) & 1)) {
            if (CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
                CallMethod<void>(0x0089DC70, pPed);
                return createWait(this, 1000);
            }
        }
    }

    if (GetTaskTypeVirt(m_pSubTask) == 0x11D) {
        if (void* pRun = CallMethod<void*>(0x00A1D940, m_pSubTask, pPed)) {
            int32_t rt = GetTaskTypeVirt(pRun);
            if (rt == 0x3AE) {
                if (static_cast<int32_t>(Field<int8_t>(pRun, 0x98)) == CallMethod<int32_t>(0x009F0BA0, pRun) - 1)
                    Field<uint32_t>(Field<void*>(pPed, 0xA90), 0x50) |= 0x180u;
                bool bBadCover = Field<void*>(pPed, 0xD78) && ((Field<uint32_t>(Field<void*>(pPed, 0xD78), 0) >> 11) & 1);
                if ((CallMethod<int32_t>(0x009F0FD0, pRun) == 2 || bBadCover) &&
                    CallMethod<bool>(0x00438870, this, pPed, 1, 0))
                    return nullptr;
            } else if (rt == 0x384) {
                Field<uint32_t>(Field<void*>(pPed, 0xA90), 0x50) |= 0x180u;
            }
        }
    }

    if (Field<void*>(pPed, 0xD78) && GetTaskTypeVirt(m_pSubTask) == 0x11D && m_nSlideAnimId != -1) {
        void* pRun = CallMethod<void*>(0x00A1D940, m_pSubTask, pPed);
        if (pRun && GetTaskTypeVirt(pRun) == 0x3AE &&
            static_cast<int32_t>(Field<int8_t>(pRun, 0x98)) == CallMethod<int32_t>(0x009F0BA0, pRun) - 1) {
            CTaskVec4 vDummy{}, vTarget{};
            if (CallMethod<bool>(0x009F23B0, pRun, pPed, &vDummy, &vTarget, 0)) {
                float dist2D = std::sqrt(DistSq2(*MatrixPosPtr(pPed), vTarget));
                if (dist2D > RFloat(0x00DCB6DC) && dist2D < RFloat(0x00D54D94) && FindSubTaskByTypeVirt(this, 0x41A)) {
                    CallMethod<void>(0x00A1DA90, m_pSubTask, CreateDoNothingTask(0));
                }
                CTaskVec4* pPP = MatrixPosPtr(pPed);
                CTaskVec4 vThrRel{m_vThreatPos.x - pPP->x, m_vThreatPos.y - pPP->y, m_vThreatPos.z - pPP->z, 0.0f};
                CTaskVec4 vNorm{};
                CallMethod<void>(0x00C68950, Field<void*>(pPed, 0xD78), &vNorm, &vThrRel);
                uint8_t bFaceRight = 0;
                float heading = Call<float>(0x00CB6AB0, pPed, &vNorm, &bFaceRight);
                float minSlide = IsPedPlayerVirt(pPed) ? RFloat(0x00DCB6B0) : RFloat(0x00DCB6B4);
                if (m_fSlideStartDist > minSlide && dist2D <= minSlide)
                    CallMethod<void>(0x00CB69D0, this, pPed, dist2D, static_cast<uint32_t>(bFaceRight));
                float diff = dist2D - (m_fSlideStartDist + StaticRef<float>(0x01716840));
                if (diff < RFloat(0x00DC9290) && diff > RFloat(0x00DCC5DC)) {
                    CTaskVec4 vToPed{pPP->x - vTarget.x, pPP->y - vTarget.y, pPP->z - vTarget.z, 0.0f};
                    CallMethod<void>(0x0042F5D0, &vToPed);
                    CTaskVec4* pFwd = MatrixForwardPtr(pPed);
                    if ((pFwd->x * vToPed.x + pFwd->y * vToPed.y + pFwd->z * vToPed.z) < 0.0f) {
                        CTaskVec4 vSlideTarget{};
                        if (Call<bool>(0x00C6C250, Field<void*>(pPed, 0xD78), pPed, &vThrRel, &vSlideTarget, nullptr) &&
                            CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0)) {
                            void* pMem = TaskPoolAllocRaw();
                            return pMem ? CallMethod<CTask*>(0x00CB56F0, pMem, 0x2A, m_nSlideAnimId, &vSlideTarget, heading, 1, 0) : nullptr;
                        }
                    }
                }
            }
        }
    }

    if (GetTaskTypeVirt(m_pSubTask) != 0x414 && isShooting(this)) {
        CallMethod<void>(0x0089D030, pPed, static_cast<uint8_t>(1));
        CallMethod<void>(0x0089D130, pPed, EntityPosPtr(m_pAimTarget));
    }
    if ((m_nSeekFlags & 2) && CallMethod<bool>(0x00438870, m_pSubTask, pPed, 1, 0))
        return CreateNextSubTaskVirt(this, pPed);
    return m_pSubTask;
}

CTask* CTaskComplexSeekCoverShooting::Clone_Impl() {
    uint32_t mode = m_nModeFlags & 7u;
    int32_t searchType = static_cast<int32_t>(m_nModeFlags << 26) >> 29;
    CTask* pClone = nullptr;
    if (mode == 0) {
        if (void* pMem = TaskPoolAllocRaw())
            pClone = CallMethod<CTask*>(0x00CB5930, pMem, m_pThreatEntity, &m_vThreatPos, static_cast<uint32_t>(m_bFlag5C), m_nSeekFlags & 1u, m_fMoveBlendRatio, m_pAimTarget, searchType);
    } else if (mode == 1) {
        if (void* pMem = TaskPoolAllocRaw())
            pClone = CallMethod<CTask*>(0x00A74BD0, pMem, m_pThreatEntity, &m_vThreatPos, static_cast<uint32_t>(m_bFlag5C), m_nSeekFlags & 1u, &m_vCoverPos, m_fMoveBlendRatio, m_pAimTarget, searchType);
    } else if (mode == 2) {
        if (void* pMem = TaskPoolAllocRaw())
            pClone = CallMethod<CTask*>(0x00CB7680, pMem, m_pThreatEntity, &m_vThreatPos, static_cast<uint32_t>(m_bFlag5C), m_nSeekFlags & 1u, m_pCoverPoint, m_fMoveBlendRatio, m_pAimTarget, searchType);
    }
    if (pClone) {
        uint8_t bit3 = m_nSeekFlags & 8u;
        Field<uint8_t>(pClone, 0x94) = (Field<uint8_t>(pClone, 0x94) & ~8u) | bit3;
    }
    return pClone;
}

CTask* CTaskComplexSeekCoverShooting::CreateWaitSubTask_Impl(int32_t durationMs) {
    void* pMem = TaskPoolAllocRaw();
    if (!pMem) return nullptr;
    float durSec = static_cast<float>(durationMs) * RFloat(0x00DCB2AC);
    return CallMethod<CTask*>(0x00A770B0, pMem, 0x0F, m_pThreatEntity, &m_vThreatPos, durSec, -1);
}

bool CTaskComplexSeekCoverShooting::IsShootingAtTarget_Impl() {
    if (GetTaskTypeVirt(m_pSubTask) != 0x11D) return false;
    void* pSub1 = Field<void*>(m_pSubTask, 0x08);
    if (GetTaskTypeVirt(pSub1) != 0x41A) return false;
    void* pSub2 = Field<void*>(pSub1, 0x08);
    if (GetTaskTypeVirt(pSub2) != 0x76D) return false;
    return m_pAimTarget != nullptr;
}

CTaskComplexSeekEntityAiming* CTaskComplexSeekEntityAiming::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A63B20, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexSeekEntityAiming::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A63AD0, pMem, m_pTargetEntity, m_fSeekRadius, m_fAimRange) : nullptr;
}

eTaskType CTaskComplexSeekEntityAiming::GetTaskType_Impl() { return TASK_COMPLEX_SEEK_ENTITY_AIMING; }

CTask* CTaskComplexSeekEntityAiming::CreateNextSubTask_Impl(CPed* /*pPed*/) {
    if (GetTaskTypeVirt(m_pSubTask) != 0x11D) return nullptr;
    void* pMain = Field<void*>(m_pSubTask, 0x14);
    if (!pMain || !m_pTargetEntity) return nullptr;
    int32_t mt = GetTaskTypeVirt(pMain);
    if (mt == 0x38B) {
        void* pGunMem = TaskPoolAllocRaw();
        CTask* pGun = pGunMem ? CallMethod<CTask*>(0x00A5FD80, pGunMem, 2, m_pTargetEntity, nullptr, RFloat(0x00DCE040), 0, 1, 1, 1.0f) : nullptr;
        void* pCtrlMem = TaskPoolAllocRaw();
        if (!pCtrlMem) return nullptr;
        void* pStandMem = TaskPoolAllocRaw();
        CTask* pStand = pStandMem ? CallMethod<CTask*>(0x00A1D6B0, pStandMem, 2000, 0, 0, RFloat(0x00D8C980)) : nullptr;
        return CallMethod<CTask*>(0x00A1D830, pCtrlMem, pStand, pGun, 0, 0.0f);
    }
    if (mt == 0x11A) {
        void* pSeekMem = TaskPoolAllocRaw();
        CTask* pSeek = pSeekMem ? CallMethod<CTask*>(0x004579B0, pSeekMem, m_pTargetEntity, 50000, 1000, m_fSeekRadius, RFloat(0x00DCB2A4), RFloat(0x00DCB2A4), 1) : nullptr;
        void* pGunMem = TaskPoolAllocRaw();
        CTask* pGun = pGunMem ? CallMethod<CTask*>(0x00A5FD80, pGunMem, 2, m_pTargetEntity, nullptr, RFloat(0x00DCE040), 0, 1, 1, 1.0f) : nullptr;
        void* pCtrlMem = TaskPoolAllocRaw();
        return pCtrlMem ? CallMethod<CTask*>(0x00A1D830, pCtrlMem, pSeek, pGun, 0, 0.0f) : nullptr;
    }
    return nullptr;
}

CTask* CTaskComplexSeekEntityAiming::CreateFirstSubTask_Impl(CPed* pPed) {
    if (!m_pTargetEntity) return nullptr;
    float d2Sq = DistSq2(*MatrixPosPtr(pPed), *EntityPosPtr(m_pTargetEntity));
    void* pSeekMem = TaskPoolAllocRaw();
    CTask* pSeek = pSeekMem ? CallMethod<CTask*>(0x004579B0, pSeekMem, m_pTargetEntity, 50000, 1000, m_fSeekRadius, RFloat(0x00DCB2A4), RFloat(0x00DCB2A4), 1) : nullptr;
    CTask* pSec = nullptr;
    if (m_fAimRange * m_fAimRange > d2Sq) {
        void* pGunMem = TaskPoolAllocRaw();
        pSec = pGunMem ? CallMethod<CTask*>(0x00A5FD80, pGunMem, 2, m_pTargetEntity, nullptr, RFloat(0x00DCE040), 0, 1, 1, 1.0f) : nullptr;
    } else {
        pSec = CreateDoNothingTask(0);
    }
    void* pCtrlMem = TaskPoolAllocRaw();
    return pCtrlMem ? CallMethod<CTask*>(0x00A1D830, pCtrlMem, pSeek, pSec, 0, 0.0f) : nullptr;
}

CTask* CTaskComplexSeekEntityAiming::ControlSubTask_Impl(CPed* pPed) {
    if (!m_pTargetEntity || !pPed || !m_pSubTask || GetTaskTypeVirt(m_pSubTask) != 0x11D)
        return m_pSubTask;
    float d2Sq = DistSq2(*MatrixPosPtr(pPed), *EntityPosPtr(m_pTargetEntity));
    void* pSec = Field<void*>(m_pSubTask, 0x08);
    if (!pSec) return m_pSubTask;
    int32_t secType = GetTaskTypeVirt(pSec);
    if (m_fAimRange * m_fAimRange > d2Sq) {
        if (secType == 0x119) {
            void* pGunMem = TaskPoolAllocRaw();
            CTask* pGun = pGunMem ? CallMethod<CTask*>(0x00A5FD80, pGunMem, 2, m_pTargetEntity, nullptr, RFloat(0x00DCE040), 0, 1, 1, 1.0f) : nullptr;
            CallMethod<void>(0x00A1DA90, m_pSubTask, pGun);
        }
    } else if (secType == 0x3FC) {
        CallMethod<void>(0x00A1DA90, m_pSubTask, CreateDoNothingTask(0));
    }
    return m_pSubTask;
}

CTaskComplexSlideIntoCover* CTaskComplexSlideIntoCover::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00CB5760, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskComplexSlideIntoCover::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00CB56F0, pMem, m_nAnimGroupId, m_nAnimId, &m_vCoverPos, m_fTargetHeading, static_cast<uint32_t>(m_bClearCoverOnFar), m_nTurnDirection) : nullptr;
}

eTaskType CTaskComplexSlideIntoCover::GetTaskType_Impl() { return TASK_COMPLEX_SLIDE_INTO_COVER; }

CTask* CTaskComplexSlideIntoCover::CreateNextSubTask_Impl(CPed* pPed) {
    if (m_bClearCoverOnFar && Field<void*>(pPed, 0xD78) &&
        DistSq2(*MatrixPosPtr(pPed), m_vCoverPos) > RFloat(0x00D50964))
        CallMethod<void>(0x0089DC70, pPed);
    return nullptr;
}

CTask* CTaskComplexSlideIntoCover::CreateFirstSubTask_Impl(CPed* pPed) {
    Field<int32_t>(pPed, 0x548) = Field<int32_t>(pPed, 0xB90);
    CTaskVec4 vAnimDisp{};
    m_fAnimDist = Call<CTaskVec4*>(0x009ED1D0, &vAnimDisp, 1.0f, m_nAnimGroupId, m_nAnimId)->y;

    CTaskVec4* pPP = MatrixPosPtr(pPed);
    float dx = pPP->x - m_vCoverPos.x, dy = pPP->y - m_vCoverPos.y, dz = pPP->z - m_vCoverPos.z;
    float lsq = dx * dx + dy * dy + dz * dz;
    float inv = (lsq != 0.0f) ? (RFloat(0x00D50398) / std::sqrt(lsq)) : 0.0f;
    CTaskVec4 vel{}; GetVelocityVirt(pPed, &vel);
    float dot = (dx * inv) * vel.x + (dy * inv) * vel.y + (dz * inv) * vel.z;

    float extraDist = StaticRef<float>(0x01716848);
    float startX = pPP->x, startY = pPP->y;
    if (dot > 0.0f) {
        extraDist = StaticRef<float>(0x01716840);
        CTaskVec4 vel2{}; GetVelocityVirt(pPed, &vel2);
        float dtScale = GameTimeStep() * RFloat(0x00D54D94);
        startX += vel2.x * dtScale;
        startY += vel2.y * dtScale;
    }
    float rx = startX - m_vCoverPos.x, ry = startY - m_vCoverPos.y;
    m_fSpeedScale = std::sqrt(rx * rx + ry * ry) / (extraDist + m_fAnimDist);

    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A62360, pMem, m_nAnimGroupId, m_nAnimId, RFloat(0x00DCB6B0), 0, 1.0f, 0.0f) : nullptr;
}

bool CTaskComplexSlideIntoCover::ProcessMoveSignals_Impl(CPed* pPed, float /*fTimeStep*/) {
    CTaskVec4* pPP = MatrixPosPtr(pPed);
    float dx = m_vCoverPos.x - pPP->x, dy = m_vCoverPos.y - pPP->y;
    float lsq = dx * dx + dy * dy;
    float inv = (lsq != 0.0f) ? (RFloat(0x00D50398) / std::sqrt(lsq)) : 0.0f;
    float nx = dx * inv, ny = dy * inv;
    if (nx * nx + ny * ny < RFloat(0x00DC96DC)) {
        Field<float>(pPed, 0xAA0) = 0.0f;
        Field<float>(pPed, 0xAA4) = 0.0f;
        Field<float>(pPed, 0xAA8) = 0.0f;
        return true;
    }
    void* pAnim = Field<void*>(m_pSubTask, 0x14);
    float vx, vy, vz;
    if (pAnim) {
        float phase = Field<float>(pAnim, 0x4C);
        CTaskVec4 v1{}, v2{};
        float y1 = Call<CTaskVec4*>(0x009ED1D0, &v1, phase, m_nAnimGroupId, m_nAnimId)->y;
        auto getDelta = reinterpret_cast<float(__thiscall*)(void*)>((*reinterpret_cast<void***>(pAnim))[2]);
        float y2 = Call<CTaskVec4*>(0x009ED1D0, &v2, phase - getDelta(pAnim), m_nAnimGroupId, m_nAnimId)->y;
        float spd = ((y1 - y2) / GameTimeStep()) * m_fSpeedScale;
        vx = nx * spd; vy = ny * spd; vz = 0.0f;
    } else {
        float sx = Field<float>(pPed, 0xE0), sy = Field<float>(pPed, 0xE4), sz = Field<float>(pPed, 0xE8);
        float spd = std::sqrt(sx * sx + sy * sy + sz * sz) * m_fSpeedScale;
        vx = nx * spd; vy = ny * spd; vz = 0.0f;
    }
    Field<float>(pPed, 0xAA0) = vx;
    Field<float>(pPed, 0xAA4) = vy;
    Field<float>(pPed, 0xAA8) = vz;
    return true;
}

CTask* CTaskComplexSlideIntoCover::ControlSubTask_Impl(CPed* pPed) {
    CTaskVec4* pPP = MatrixPosPtr(pPed);
    float dx = pPP->x - m_vCoverPos.x, dy = pPP->y - m_vCoverPos.y;
    float lsq = dx * dx + dy * dy;
    float inv = (lsq != 0.0f) ? (RFloat(0x00D50398) / std::sqrt(lsq)) : 0.0f;
    float nx = dx * inv, ny = dy * inv;

    if (Field<uint8_t>(pPed, 0x218) == 0 && Field<uint8_t>(pPed, 0x219) != 0 &&
        Field<void*>(pPed, 0x228) != nullptr) {
        void* pCov = Field<void*>(pPed, 0xD78);
        if (pCov && (Field<uint8_t>(pCov, 0) & 7u) != 1u) {
            CTaskVec4 vCorner{};
            if (CallMethod<bool>(0x00C697A0, pCov, &vCorner, 0)) {
                float r = StaticRef<float>(0x00F31804);
                if (DistSq2(*MatrixPosPtr(pPed), vCorner) < r * r) {
                    void* pW = CallMethod<void*>(0x004389D0, pPed);
                    Field<uint32_t>(pW, 0x3D0) |= 8u;
                }
            }
        }
    }

    void* pAnim = Field<void*>(m_pSubTask, 0x14);
    if (pAnim) {
        if (NetworkMode() == 2 && m_fAnimDist < RFloat(0x00DCD0EC)) {
            float rate = (m_fSpeedScale * m_fAnimDist) / CallMethod<float>(0x00A4C450, pAnim);
            if (rate > RFloat(0x00DCB6DC)) {
                float s = RFloat(0x00DCB6DC) / rate;
                if (s < RFloat(0x00DCB6D4)) s = RFloat(0x00DCB6D4);
                else if (s > RFloat(0x00D50398)) s = RFloat(0x00D50398);
                Field<float>(pAnim, 0x54) = s;
            }
        }
        void* pClip = (Field<uint16_t>(pAnim, 0x44) == 1) ? Field<void*>(pAnim, 0x40) : nullptr;
        float startP = 0.0f, endP = RFloat(0x00D50398);
        if (CallMethod<void*>(0x0058ABB0, pClip, 0x80, 0) &&
            (CallMethod<bool>(0x00A4C8F0, pAnim, 1, &startP, 0.0f, 1.0f) ||
             CallMethod<bool>(0x00A4C8F0, pAnim, 2, &endP, 0.0f, 1.0f))) {
            float curP = Field<float>(pAnim, 0x4C);
            float outHeading = 0.0f;
            if (curP <= startP) {
                float tgt = static_cast<float>(std::atan2(static_cast<double>(nx), static_cast<double>(RFloat(0x00EBDED0) - ny)));
                void* pMat = Field<void*>(pPed, 0x20);
                float curH = pMat ? static_cast<float>(std::atan2(static_cast<double>(RFloat(0x00EBDED0) - Field<float>(pMat, 0x10)), static_cast<double>(Field<float>(pMat, 0x14))))
                                  : Field<float>(pPed, 0x1C);
                outHeading = Call<float>(0x00A4E520, curH, tgt, RFloat(0x00DCB2A8));
            } else if (curP >= endP) {
                outHeading = m_fTargetHeading;
            } else {
                float t = RFloat(0x00D50398) - ((endP - curP) / (endP - startP));
                float curH = CallMethod<float>(0x00441F30, pPed);
                float pi = RFloat(0x00EBDFF0), twoPi = RFloat(0x00EBDEE4), negPi = RFloat(0x00EBDFFC);
                float diff = m_fTargetHeading - curH;
                while (diff > pi) diff -= twoPi;
                while (diff < negPi) diff += twoPi;
                if (m_nTurnDirection == 1 && diff < RFloat(0x00DCB7C4)) diff += twoPi;
                else if (m_nTurnDirection == 2 && diff > RFloat(0x00EBE55C)) diff -= twoPi;
                float h = diff * t + curH;
                double dTwoPi = RDouble(0x00EBE148);
                while (h > pi) h = static_cast<float>(static_cast<double>(h) - dTwoPi);
                while (h < negPi) h = static_cast<float>(static_cast<double>(h) + dTwoPi);
                outHeading = h;
            }
            CallMethod<void>(0x0089D0F0, pPed, outHeading);
            CallMethod<void>(0x0089D110, pPed, outHeading);
            auto setHeading = reinterpret_cast<void(__thiscall*)(void*, float)>((*reinterpret_cast<void***>(pPed))[3]);
            setHeading(pPed, outHeading);
        }
    }
    Field<uint32_t>(pPed, 0x29C) |= 0x2000u;
    Field<uint32_t>(pPed, 0x2A0) |= 0x1000u;
    return m_pSubTask;
}

// ============================================================================
// Simple Combat & Arrest Tasks (15 classes)
// ============================================================================

CTaskSimpleAimGun* CTaskSimpleAimGun::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00CC71C0, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskSimpleAimGun::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00CC7400, pMem, m_pTargetEntity, &m_vTargetPos, m_nFlags, m_fParam40, m_fParam5C, m_fParam60) : nullptr;
}

eTaskType CTaskSimpleAimGun::GetTaskType_Impl() { return TASK_SIMPLE_AIM_GUN; }

bool CTaskSimpleAimGun::MakeAbortable_Impl(CPed* pPed, int32_t /*priority*/, const CEvent* /*pEvent*/) {
    m_nAbortState = 1;
    CallMethod<void>(0x00CC7EE0, this, pPed);
    m_nIkFlags &= ~1u;
    m_nState = 0;
    m_nUnk84 = 0;
    m_nUnkA8 = 0;
    return true;
}

bool CTaskSimpleAimGun::ProcessPed_Impl(CPed* pPed) {
    void* pWeap = GetPedWeaponObj(pPed);
    if (!pWeap || !((Field<uint32_t>(GetWeaponInfo(Field<int32_t>(pWeap, 0x18)), 0x20) >> 5) & 1) ||
        (m_nState != 0 && !m_pAimAnim)) {
        CallMethod<void>(0x00CC7EE0, this, pPed);
        return true;
    }
    if (m_nState == 0 && Field<uint8_t>(pPed, 0x218) == 0 && Field<uint8_t>(pPed, 0x219) != 0)
        m_bUseIk = 1;
    if (!(Field<uint8_t>(pPed, 0x274) & 4)) Field<uint32_t>(pPed, 0x2A0) |= 0x10u;

    bool bTurningFar = false;
    if (m_nFlags & 0x02000000u) {
        float diff = Field<float>(pPed, 0xAB0) - Field<float>(pPed, 0xAB4);
        if (diff < 0.0f) diff = RFloat(0x00EBDED0) - diff;
        if (diff > RFloat(0x00EBDFF0)) diff = RFloat(0x00EBDEE4) - diff;
        if (diff > RFloat(0x00D66FC0)) bTurningFar = true;
    }
    if (m_pAimAnim) {
        if (bTurningFar) Field<uint32_t>(m_pAimAnim, 4) &= ~0x10u;
        else Field<uint32_t>(m_pAimAnim, 4) |= 0x10u;
        if (Call<bool>(0x00462F90) && IsPedPlayerVirt(pPed)) {
            Field<float>(m_pAimAnim, 0x54) = (m_fAnimPhaseThreshold > Field<float>(m_pAimAnim, 0x4C))
                ? RFloat(0x00DCB2A4) : RFloat(0x00D50398);
        }
    }

    m_bStateChanged = 1;
    for (int32_t iter = 0; iter < 10 && m_bStateChanged; ++iter) {
        m_bStateChanged = 0;
        switch (m_nState) {
        case 0: if (!bTurningFar || (Field<uint32_t>(pPed, 0x268) & 0x8000u)) CallMethod<void>(0x00CC7CC0, this, pPed); break;
        case 1: CallMethod<void>(0x00CC7CF0, this, pPed); break;
        case 2: CallMethod<void>(0x00CC7310, this, pPed); break;
        case 3: CallMethod<void>(0x00CC7D30, this, pPed); break;
        case 4: CallMethod<void>(0x00CC7D80, this, pPed); break;
        case 5: CallMethod<void>(0x00CC7E90, this, pPed); break;
        case 6: CallMethod<void>(0x00CC7340, this, pPed); break;
        case 7: CallMethod<void>(0x00CC7EE0, this, pPed); break;
        default: break;
        }
    }
    if (m_nState == 7) return true;
    CallMethod<void>(0x00CC7940, this, pPed);
    if (!((m_nFlags >> 24) & 1) && m_pAimAnim) {
        m_bUseIk = CallMethod<bool>(0x00454450, pPed) ? CallMethod<uint8_t>(0x00CC7280, this, pPed)
                                                      : static_cast<uint8_t>((m_nFlags >> 2) & 1);
        if (m_bUseIk) CallMethod<void>(0x00CC7FB0, this, pPed);
        else CallMethod<void>(0x00CC7350, this, pPed);
    } else {
        m_bUseIk = 0;
    }
    return false;
}

CTaskSimpleArrestPed* CTaskSimpleArrestPed::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A96E20, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskSimpleArrestPed::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A96DD0, pMem, m_pTargetPed) : nullptr;
}

eTaskType CTaskSimpleArrestPed::GetTaskType_Impl() { return TASK_SIMPLE_ARREST_PED; }
void* CTaskSimpleArrestPed::GetAnimBlendData_Impl() { return m_pAnimBlendData; }

bool CTaskSimpleArrestPed::MakeAbortable_Impl(CPed* /*pPed*/, int32_t priority, const CEvent* pEvent) {
    if (priority == 2) {
        if (m_pAnimBlendData) {
            CallMethod<void>(0x00A4DBC0, m_pAnimBlendData, RFloat(0x00EBE00C));
            CallMethod<void>(0x00A4C350, m_pAnimBlendData, this);
            m_pAnimBlendData = nullptr;
        }
        return true;
    }
    return pEvent && GetEventTypeVirt(pEvent) == 9;
}

bool CTaskSimpleArrestPed::ProcessPed_Impl(CPed* pPed) {
    uint32_t flags = Field<uint32_t>(this, 0x0C);
    if (!((flags >> 2) & 1)) m_fTimer = RFloat(0x00D7E2BC);
    if ((flags >> 1) & 1) m_fTimer = RFloat(0x00DCC5D0);
    if (m_fTimer > 0.0f) {
        m_fTimer -= GameTimeStep();
        if (m_fTimer <= 0.0f) {
            if (AbortTaskFlagged(this, pPed, 2, nullptr)) return true;
            m_fTimer = RFloat(0x00DCB2AC);
            return false;
        }
    }
    if (m_bFinished || (!m_pAnimBlendData && m_nAnimId == -1)) {
        if (AbortTaskFlagged(this, pPed, 2, nullptr)) return true;
    }
    if (m_fTimer < RFloat(0x00D8F014)) {
        if (!m_pTargetPed || !HasPriorityTaskNode(m_pTargetPed, 0x454)) {
            if (AbortTaskFlagged(this, pPed, 2, nullptr)) return true;
        }
    }
    if (!m_bFinished && !m_pAnimBlendData && m_nAnimId != -1) {
        void* pWeapMgr = PtrAt(pPed, 0x2B0);
        void* pWeap = GetPedWeaponObj(pPed);
        if (!pWeap || CallMethod<bool>(0x0045A740, GetPedWeaponObj(pPed))) {
            int32_t slot = Field<int32_t>(GetWeaponInfo(7), 4);
            if (Field<int32_t>(pPed, 0x2EC + slot * 12) == 7)
                CallMethod<void>(0x009AA330, pWeapMgr, 0, slot, 1, 0);
            else
                CallMethod<void>(0x009AB750, pWeapMgr, 7, 1000, 1, 0, 0);
            CallMethod<void>(0x009AC110, pWeapMgr, pPed, -1, 0);
        }
        CallMethod<void>(0x00A9A2F0, this, pPed);
        return false;
    }
    CTaskVec4 vTarget{0.0f, 0.0f, 0.0f, 0.0f};
    if (m_pTargetPed) {
        auto getPos = reinterpret_cast<void(__thiscall*)(void*, CTaskVec4*)>((*reinterpret_cast<void***>(m_pTargetPed))[0x9C / 4]);
        getPos(m_pTargetPed, &vTarget);
    }
    CTaskVec4* pPP = MatrixPosPtr(pPed);
    float heading = Call<float>(0x00A4E320, vTarget.x, vTarget.y, pPP->x, pPP->y);
    Field<float>(pPed, 0xAB4) = heading;
    Field<float>(pPed, 0xAB0) = heading;
    CallMethod<void>(0x0079AA40, pPed, 0.0f, 0.0f, heading);
    if (m_pAnimBlendData)
        CallMethod<void>(0x00950D60, PtrAt(pPed, 0xBC0), &vTarget, Field<float>(m_pAnimBlendData, 0x58));
    return false;
}

CTaskSimpleCombatRoll* CTaskSimpleCombatRoll::ScalarDeletingDtor_Impl(uint8_t flags) {
    *reinterpret_cast<std::uintptr_t*>(this) = 0x00D8DF54;
    CallMethod<void>(0x00A28AE0, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskSimpleCombatRoll::Clone_Impl() {
    auto* pClone = static_cast<CTaskSimpleCombatRoll*>(TaskPoolAllocRaw());
    if (!pClone) return nullptr;
    CallMethod<void>(0x00A28AD0, pClone);
    *reinterpret_cast<std::uintptr_t*>(pClone) = 0x00D8DF54;
    pClone->m_nRollDirection = m_nRollDirection;
    return pClone;
}

eTaskType CTaskSimpleCombatRoll::GetTaskType_Impl() { return TASK_SIMPLE_COMBAT_ROLL; }

bool CTaskSimpleCombatRoll::MakeAbortable_Impl(CPed* /*pPed*/, int32_t /*priority*/, const CEvent* /*pEvent*/) {
    CallMethod<void>(0x00A28750, this);
    return true;
}

bool CTaskSimpleCombatRoll::ProcessPed_Impl(CPed* pPed) {
    if ((Field<uint32_t>(this, 0x0C) >> 2) & 1)
        return Field<void*>(this, 0x10) == nullptr;
    int32_t animId = -1;
    switch (m_nRollDirection) {
    case 0: animId = 0xAB; break;
    case 1: animId = 0xAC; break;
    case 2: animId = 0xAD; break;
    case 3: animId = 0xAE; break;
    default: break;
    }
    CallMethod<void>(0x00A28910, this, pPed, 0x8B, animId, RFloat(0x00DCB2A0), 1);
    return false;
}

CTaskSimpleFireGun* CTaskSimpleFireGun::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00CC8400, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskSimpleFireGun::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00CC87F0, pMem, m_pTargetEntity, &m_vTargetPos, m_nFlags, static_cast<uint32_t>(m_nRoundsToFire), m_fParam60, m_fBlendOutDelta) : nullptr;
}

eTaskType CTaskSimpleFireGun::GetTaskType_Impl() { return TASK_SIMPLE_FIRE_GUN; }

bool CTaskSimpleFireGun::MakeAbortable_Impl(CPed* pPed, int32_t /*priority*/, const CEvent* /*pEvent*/) {
    m_nAbortState = 1;
    if (m_pMainAnim) {
        void* pSub = Field<void*>(pPed, 0x6C);
        float blend = (pSub && Field<uint8_t>(pSub, 0x0E) != 0) ? RFloat(0x00EBE008) : RFloat(0x00EBE00C);
        CallMethod<void>(0x00A4DBC0, m_pMainAnim, blend);
        CallMethod<void>(0x00A4C350, m_pMainAnim, this);
        m_pMainAnim = nullptr;
    }
    if (m_pFireAnim) {
        CallMethod<void>(0x00A4DBC0, m_pFireAnim, RFloat(0x00EBE00C));
        CallMethod<void>(0x00A4C350, m_pFireAnim, this);
        m_pFireAnim = nullptr;
    }
    if (m_pSecondaryAnim) {
        CallMethod<void>(0x00A4DBC0, m_pSecondaryAnim, m_fBlendOutDelta);
        CallMethod<void>(0x00A4C350, m_pSecondaryAnim, this);
        m_pSecondaryAnim = nullptr;
    }
    m_nIkFlags &= ~1u;
    m_nUnkA8 = 0;
    m_nTimeFiringMs = 0;
    if (m_bNeedsCleanup) CallMethod<void>(0x00CC8490, this, pPed);
    return true;
}

bool CTaskSimpleFireGun::ProcessPed_Impl(CPed* pPed) {
    void* pWeap = GetPedWeaponObj(pPed);
    if (!pWeap || !((Field<uint32_t>(GetWeaponInfo(Field<int32_t>(pWeap, 0x18)), 0x20) >> 5) & 1) ||
        (m_nState != 0 && !m_pMainAnim)) {
        CallMethod<void>(0x00CC8DF0, this, pPed);
        return true;
    }
    if (m_nState == 0 && Field<uint8_t>(pPed, 0x218) == 0 && Field<uint8_t>(pPed, 0x219) != 0)
        m_bUseIk = 1;
    Field<uint32_t>(pPed, 0x2A0) |= 0x10u;
    Call<void>(0x00CC85F0, pPed, m_pTargetEntity);
    m_nAnimEventFlags = m_pFireAnim ? Field<uint32_t>(m_pFireAnim, 0x74)
                                    : (m_pMainAnim ? Field<uint32_t>(m_pMainAnim, 0x74) : 0u);
    CallMethod<void>(0x00CC8D00, this, pPed);

    m_bStateChanged = 1;
    for (int32_t iter = 0; iter < 10 && m_bStateChanged; ++iter) {
        m_bStateChanged = 0;
        switch (m_nState) {
        case 0: CallMethod<void>(0x00CCA970, this, pPed); break;
        case 1: CallMethod<void>(0x00CCA150, this, pPed); break;
        case 2: CallMethod<void>(0x00CCA1A0, this, pPed); break;
        case 3: CallMethod<void>(0x00CCA1D0, this, pPed); break;
        case 4: CallMethod<void>(0x00CCA240, this, pPed); break;
        case 5: CallMethod<void>(0x00CCA440, this, pPed); break;
        case 6: CallMethod<void>(0x00CCA490, this, pPed); break;
        case 7: CallMethod<void>(0x00CC8DF0, this, pPed); break;
        default: break;
        }
    }
    if (m_bNeedsCleanup && ((m_nAnimEventFlags >> 15) & 1))
        CallMethod<void>(0x00CC8490, this, pPed);
    if (m_nState == 7) return true;

    CallMethod<void>(0x00CC9D60, this, pPed);
    if (!((m_nFlags >> 24) & 1) && m_pMainAnim) {
        m_bUseIk = CallMethod<bool>(0x00454450, pPed)
            ? Call<uint8_t>(0x00CC8A10, pPed, &m_vAimDir, static_cast<uint32_t>(m_bUseIk), 0, 0, 1.0f)
            : static_cast<uint8_t>((m_nFlags >> 2) & 1);
        if (m_bUseIk) CallMethod<void>(0x00CC9F70, this, pPed);
        else CallMethod<void>(0x00CC8560, this, pPed);
    } else {
        m_bUseIk = 0;
    }
    m_nTimeFiringMs += Call<uint32_t>(0x00448330);

    if (m_pMainAnim && IsPedPlayerVirt(pPed)) {
        void* pCurW = GetPedWeaponObj(pPed);
        void* pInfo = pCurW ? GetWeaponInfo(Field<int32_t>(pCurW, 0x18)) : nullptr;
        if (pInfo) {
            float rate = ((m_nFlags >> 15) & 1) ? Field<float>(pInfo, 0x30) : Field<float>(pInfo, 0x2C);
            if (NetworkMode() == 2 && Call<bool>(0x00462F90) && IsPedPlayerVirt(pPed)) {
                if (void* pPlr = Field<void*>(pPed, 0x228))
                    rate *= Field<float>(pPlr, 0x59C);
            }
            if (m_fAnimPhaseThreshold > Field<float>(m_pMainAnim, 0x4C))
                rate = Call<bool>(0x00462F90) ? RFloat(0x00DCB2A4) : RFloat(0x00D50398);
            Field<float>(m_pMainAnim, 0x54) = rate;
        }
    }
    return false;
}

bool CTaskSimpleFireGun::ProcessPedPostPhysics_Impl(CPed* pPed) {
    void* pWeap = GetPedWeaponObj(pPed);
    if (pWeap && ((Field<uint32_t>(GetWeaponInfo(Field<int32_t>(pWeap, 0x18)), 0x20) >> 5) & 1)) {
        if (m_nAnimEventFlags & 0x200u) CallMethod<void>(0x00CC8EF0, this, pPed, 0);
        if (m_nAnimEventFlags & 0x400u) CallMethod<void>(0x00CC8EF0, this, pPed, 1);
    }
    return false;
}

CTaskSimpleMeleeActionResult* CTaskSimpleMeleeActionResult::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00892400, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskSimpleMeleeActionResult::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00894A10, pMem, m_pActionData, m_pUnk18, m_pTargetEntity, static_cast<uint32_t>(m_bFlag20), (m_nFlags5C >> 6) & 1u, (m_nFlags5D >> 1) & 1u, (m_nFlags5D >> 2) & 1u) : nullptr;
}

eTaskType CTaskSimpleMeleeActionResult::GetTaskType_Impl() { return TASK_SIMPLE_MELEE_ACTION_RESULT; }

bool CTaskSimpleMeleeActionResult::MakeAbortable_Impl(CPed* /*pPed*/, int32_t priority, const CEvent* pEvent) {
    bool bIsEvent10 = false;
    if (pEvent) {
        (void)GetEventTypeVirt(pEvent);
        bIsEvent10 = (GetEventTypeVirt(pEvent) == 10);
    }
    if (m_pAnimBlendData && !bIsEvent10 &&
        Field<uint16_t>(m_pAnimBlendData, 0x44) == 1 && Field<void*>(m_pAnimBlendData, 0x40)) {
        if (NetworkMode() > 0 && CallMethod<int32_t>(0x00890320, this) == StaticRef<int32_t>(0x0121DF4C))
            Field<uint32_t>(m_pAnimBlendData, 4) |= 0x400000u;
        CallMethod<void>(0x00A4DBC0, m_pAnimBlendData, (priority == 2) ? RFloat(0x00EBE00C) : m_fBlendOutDelta);
        Field<uint32_t>(m_pAnimBlendData, 4) |= 0x4000u;
    }
    if (m_nFlags5D & 2) { Call<void>(0x0088F7B0, 0); m_nFlags5D &= ~2u; }
    if (m_nFlags5D & 4) { StaticRef<float>(0x00F1D9D8) = RFloat(0x00D50398); m_nFlags5D &= ~4u; }
    if (priority == 0) return m_pAnimBlendData == nullptr;
    if (m_pAnimBlendData) {
        CallMethod<void>(0x00A4C350, m_pAnimBlendData, this);
        m_bAnimFinished = 1;
        m_pAnimBlendData = nullptr;
    }
    return true;
}

bool CTaskSimpleMeleeActionResult::ProcessPed_Impl(CPed* pPed) {
    if (m_pTargetEntity && IsEntityPed(m_pTargetEntity) && Field<uint8_t>(m_pTargetEntity, 0x219) != 0)
        Field<uint32_t>(pPed, 0x29C) |= 0x80000000u;
    if (Field<int32_t>(GetPedIntel(pPed), 0x264) >= StaticRef<const int32_t>(0x00D81C68)) {
        uint8_t evBuf[0x10];
        CallMethod<void>(0x0091A1A0, evBuf, GetTaskTypeVirt(this));
        CallMethod<void>(0x00AA80D0, PtrAt(GetPedIntel(pPed), 0x84), evBuf, 0, 1);
        CallMethod<void>(0x0091A1E0, evBuf);
        return false;
    }
    if (!m_pActionData) return false;
    Field<uint32_t>(pPed, 0x2A0) |= 0x10u;
    CallMethod<void>(0x00BC98C0, Field<void*>(pPed, 0xA90));
    if (m_bHasAnim) {
        Field<uint32_t>(pPed, 0x2A0) |= 0x8000u;
        if (m_bAnimFinished) return true;
        if (!m_pAnimBlendData) {
            if (NetworkMode() == 2) {
                int32_t idx = Call<int32_t>(0x00908A00, m_nAnimGroupId);
                if (!Call<bool>(0x00832DD0, idx, StaticRef<int32_t>(0x00F27324))) {
                    m_bAnimFinished = 1;
                    m_pAnimBlendData = nullptr;
                    return true;
                }
            }
            bool bFlag = !CallMethod<bool>(0x00C4E570, m_pActionData);
            CallMethod<void>(0x00892730, this, pPed, static_cast<uint32_t>(bFlag));
        }
        if (!CallMethod<bool>(0x00890400, this)) {
            void* pSubA90 = Field<void*>(pPed, 0xA90);
            auto virt50 = reinterpret_cast<void(__thiscall*)(void*, int32_t)>((*reinterpret_cast<void***>(pSubA90))[0x50 / 4]);
            virt50(pSubA90, 0);
        }
        if (Field<uint16_t>(m_pAnimBlendData, 0x44) != 1 || !Field<void*>(m_pAnimBlendData, 0x40)) {
            m_bAnimFinished = 1;
            m_pAnimBlendData = nullptr;
            return true;
        }
    }
    CallMethod<void>(0x008929F0, this, pPed);
    CallMethod<void>(0x00890540, this, pPed, m_pTargetEntity, m_nParam58);
    CallMethod<void>(0x00890440, this, pPed);
    CallMethod<void>(0x00892B80, this, pPed, (m_nFlags5C >> 5) & 1u);
    m_nFlags5C &= ~0x20u;
    return m_bHasAnim == 0;
}

bool CTaskSimpleMeleeActionResult::ProcessPedPostPhysics_Impl(CPed* pPed) {
    if (!Call<bool>(0x00444370)) CallMethod<void>(0x008960F0, this, pPed);
    return true;
}

CTaskSimplePlayAnimAndSlideIntoCover* CTaskSimplePlayAnimAndSlideIntoCover::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A78720, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskSimplePlayAnimAndSlideIntoCover::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A78680, pMem, m_nAnimGroupId, m_nAnimId, m_fBlendDelta, &m_vCoverPointPos, &m_vSlideTarget) : nullptr;
}

eTaskType CTaskSimplePlayAnimAndSlideIntoCover::GetTaskType_Impl() { return TASK_SIMPLE_PLAY_ANIM_AND_SLIDE_INTO_COVER; }

bool CTaskSimplePlayAnimAndSlideIntoCover::ProcessMoveSignals_Impl(CPed* pPed, float /*fTimeStep*/) {
    if (m_bProcessedPhysics) return false;
    CTaskVec4* pPP = MatrixPosPtr(pPed);
    float dx = m_vSlideTarget.x - pPP->x, dy = m_vSlideTarget.y - pPP->y;
    if (m_bHasInitialDelta) {
        if (m_vInitialDelta.x * dx + m_vInitialDelta.y * dy < 0.0f) {
            if (!m_bStoppedVelocity) {
                static const CTaskVec4 kZero{0.0f, 0.0f, 0.0f, 0.0f};
                CallMethod<void>(0x00A47750, pPed, &kZero);
                m_bStoppedVelocity = 1;
            }
            Field<float>(pPed, 0xAA0) = 0.0f;
            Field<float>(pPed, 0xAA4) = 0.0f;
            Field<float>(pPed, 0xAA8) = 0.0f;
            return true;
        }
    } else {
        m_vInitialDelta = {dx, dy, 0.0f, 0.0f};
        m_bHasInitialDelta = 1;
    }
    float vx = Field<float>(pPed, 0xAA0), vy = Field<float>(pPed, 0xAA4), vz = Field<float>(pPed, 0xAA8);
    float speed = std::sqrt(vx * vx + vy * vy + vz * vz);
    float lsq = dx * dx + dy * dy;
    float inv = (lsq != 0.0f) ? (RFloat(0x00D50398) / std::sqrt(lsq)) : 0.0f;
    float scale = speed * m_fMoveScale;
    Field<float>(pPed, 0xAA0) = dx * inv * scale;
    Field<float>(pPed, 0xAA4) = dy * inv * scale;
    Field<float>(pPed, 0xAA8) = 0.0f;
    m_bProcessedPhysics = 1;
    return true;
}

bool CTaskSimplePlayAnimAndSlideIntoCover::ProcessPed_Impl(CPed* pPed) {
    m_bProcessedPhysics = 0;
    CTaskVec4* pPP = MatrixPosPtr(pPed);
    float dx = m_vCoverPointPos.x - pPP->x, dy = m_vCoverPointPos.y - pPP->y;
    float lsq = dx * dx + dy * dy;
    float inv = (lsq != 0.0f) ? (RFloat(0x00D50398) / std::sqrt(lsq)) : 0.0f;
    CTaskVec4 vDir{dx * inv, dy * inv, 0.0f, 0.0f}, vDirCopy = vDir, vCovOut{};
    void* pCov = Field<void*>(pPed, 0xD78);
    if (!pCov || !Call<bool>(0x00C6C250, pCov, pPed, &vDir, &vCovOut, nullptr)) {
        return AbortTaskFlagged(this, pPed, 1, nullptr);
    }
    CTaskVec4 vNormOut{};
    CTaskVec4 vCovNorm = *CallMethod<CTaskVec4*>(0x00C68950, Field<void*>(pPed, 0xD78), &vNormOut, &vDir);
    void* pParent = m_pParentTask;
    float fDot = 0.0f;
    Call<float>(0x00A781C0, (Field<uint8_t>(pParent, 0x35) >> 1) & 1u, &vCovNorm, &vDirCopy, &fDot, 1);

    if (!((Field<uint32_t>(this, 0x0C) >> 2) & 1)) {
        CallMethod<void>(0x00A28910, this, pPed, m_nAnimGroupId, m_nAnimId, m_fBlendDelta, 1);
        float dist2D = std::sqrt(DistSq2(m_vSlideTarget, *MatrixPosPtr(pPed)));
        if (Field<void*>(this, 0x10)) {
            CTaskVec4 vDisp{};
            Call<CTaskVec4*>(0x009ED1D0, &vDisp, 1.0f, m_nAnimGroupId, m_nAnimId);
            float dispLen = std::sqrt(vDisp.x * vDisp.x + vDisp.y * vDisp.y + vDisp.z * vDisp.z);
            float sc = dist2D / dispLen;
            if (sc <= RFloat(0x00DCA2A8)) sc = RFloat(0x00DCA2A8);
            else if (sc >= RFloat(0x00DCB2A4)) sc = RFloat(0x00DCB2A4);
            m_fMoveScale = sc;
        }
        float absDot = (fDot < 0.0f) ? (RFloat(0x00EBDED0) - fDot) : fDot;
        float aSin = static_cast<float>(std::asin(static_cast<double>(absDot)));
        float angle = (fDot < 0.0f) ? (aSin + RFloat(0x00D85DA8)) : (RFloat(0x00D85DA8) - aSin);
        float hOff = angle * RFloat(0x00D644C4);
        m_fHeadingOffset = (hOff > 0.0f) ? hOff : 0.0f;
    }

    Field<float>(pPed, 0x284) = m_fHeadingOffset;
    float rotAngle = (Field<uint8_t>(pParent, 0x35) & 2) ? RFloat(0x00D85DA8) : RFloat(0x00EBE050);
    float s = static_cast<float>(std::sin(static_cast<double>(rotAngle)));
    float c = static_cast<float>(std::cos(static_cast<double>(rotAngle)));
    float rx = c * vCovNorm.x - s * vCovNorm.y;
    float ry = s * vCovNorm.x + c * vCovNorm.y;
    CTaskVec4* pFwd = MatrixForwardPtr(pPed);
    float dotRot = pFwd->x * rx + pFwd->y * ry + pFwd->z * vCovNorm.z;
    float dotNorm = pFwd->x * vCovNorm.x + pFwd->y * vCovNorm.y + pFwd->z * vCovNorm.z;
    if (dotRot > RFloat(0x00D50398) || dotNorm < 0.0f) {
        float h = static_cast<float>(std::atan2(static_cast<double>(-rx), static_cast<double>(ry)));
        auto setH = reinterpret_cast<void(__thiscall*)(void*, float)>((*reinterpret_cast<void***>(pPed))[3]);
        setH(pPed, h);
        CallMethod<void>(0x0089D110, pPed, h);
        CallMethod<void>(0x0089D0F0, pPed, h);
        Field<float>(pPed, 0x284) = 0.0f;
    }
    if (!Field<void*>(this, 0x10)) return true;
    Field<uint32_t>(Field<void*>(pPed, 0xA90), 0x50) |= 0x200u;
    Field<uint32_t>(pPed, 0x29C) |= 0x2000u;
    return false;
}

CTaskSimplePlayAnimAndSlideOutOfCover* CTaskSimplePlayAnimAndSlideOutOfCover::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A787B0, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskSimplePlayAnimAndSlideOutOfCover::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A78730, pMem, m_nAnimGroupId, m_nAnimId, m_fBlendDelta, &m_vTargetPos, static_cast<uint32_t>(m_bSubtractNormal)) : nullptr;
}

eTaskType CTaskSimplePlayAnimAndSlideOutOfCover::GetTaskType_Impl() { return TASK_SIMPLE_PLAY_ANIM_AND_SLIDE_OUT_OF_COVER; }

bool CTaskSimplePlayAnimAndSlideOutOfCover::ProcessMoveSignals_Impl(CPed* pPed, float /*fTimeStep*/) {
    if (m_bProcessedPhysics) return false;
    CTaskVec4* pPP = MatrixPosPtr(pPed);
    float dx = m_vTargetPos.x - pPP->x, dy = m_vTargetPos.y - pPP->y;
    float lsq = dx * dx + dy * dy;
    float inv = (lsq != 0.0f) ? (RFloat(0x00D50398) / std::sqrt(lsq)) : 0.0f;
    CTaskVec4 vDir{dx * inv, dy * inv, 0.0f, 0.0f}, vDirCopy = vDir, vCovOut{};
    void* pCov = Field<void*>(pPed, 0xD78);
    if (!pCov || !Call<bool>(0x00C6C250, pCov, pPed, &vDir, &vCovOut, nullptr)) return false;
    CTaskVec4 vNormOut{};
    CTaskVec4 vCovNorm = *CallMethod<CTaskVec4*>(0x00C68950, Field<void*>(pPed, 0xD78), &vNormOut, &vDir);
    float fDot = 0.0f;
    float scale = Call<float>(0x00A781C0, (Field<uint8_t>(m_pParentTask, 0x35) >> 1) & 1u, &vCovNorm, &vDirCopy, &fDot, 0);
    if (scale >= RFloat(0x00DCB2A4)) scale = RFloat(0x00DCB2A4);
    else if (scale <= RFloat(0x00D50398)) scale = RFloat(0x00D50398);

    float absDot = (fDot < 0.0f) ? (RFloat(0x00EBDED0) - fDot) : fDot;
    float aSin = static_cast<float>(std::asin(static_cast<double>(absDot)));
    float angle = (fDot < 0.0f) ? (aSin + RFloat(0x00D85DA8)) : (RFloat(0x00D85DA8) - aSin);
    float hOff = angle * RFloat(0x00D644C4);
    m_fHeadingOffset = (hOff > 0.0f) ? hOff : 0.0f;

    Field<float>(pPed, 0xAA0) *= scale;
    Field<float>(pPed, 0xAA4) *= scale;
    Field<float>(pPed, 0xAA8) *= scale;
    if (m_bSubtractNormal) {
        Field<float>(pPed, 0xAA0) -= vCovNorm.x * scale;
        Field<float>(pPed, 0xAA4) -= vCovNorm.y * scale;
        Field<float>(pPed, 0xAA8) -= vCovNorm.z * scale;
    }
    m_bProcessedPhysics = 1;
    return true;
}

bool CTaskSimplePlayAnimAndSlideOutOfCover::ProcessPed_Impl(CPed* pPed) {
    m_bProcessedPhysics = 0;
    if (!((Field<uint32_t>(this, 0x0C) >> 2) & 1)) {
        CallMethod<void>(0x00A28910, this, pPed, m_nAnimGroupId, m_nAnimId, m_fBlendDelta, 1);
        if (NetworkMode() == 2 && Field<uint8_t>(pPed, 0x218) == 0 && Field<uint8_t>(pPed, 0x219) != 0) {
            if (void* pAnim = Field<void*>(this, 0x10)) Field<float>(pAnim, 0x54) = RFloat(0x00D8DE30);
        }
    }
    if (!Field<void*>(this, 0x10)) return true;
    Field<uint32_t>(pPed, 0x29C) |= 0x2000u;
    Field<float>(pPed, 0x284) = m_fHeadingOffset;
    Field<uint32_t>(Field<void*>(pPed, 0xA90), 0x50) |= 0x200u;
    return false;
}

CTaskSimplePlayUpperCombatAnim* CTaskSimplePlayUpperCombatAnim::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A774E0, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskSimplePlayUpperCombatAnim::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A774A0, pMem) : nullptr;
}

eTaskType CTaskSimplePlayUpperCombatAnim::GetTaskType_Impl() { return TASK_SIMPLE_PLAY_UPPER_COMBAT_ANIM; }

bool CTaskSimplePlayUpperCombatAnim::MakeAbortable_Impl(CPed* /*pPed*/, int32_t /*priority*/, const CEvent* /*pEvent*/) {
    CallMethod<void>(0x008DA340, m_aAnimRequest, -1);
    CallMethod<void>(0x00A28750, this);
    m_nState = 0;
    return true;
}

bool CTaskSimplePlayUpperCombatAnim::ProcessPed_Impl(CPed* pPed) {
    for (;;) {
        int32_t prev = m_nState;
        switch (m_nState) {
        case 0:
            m_nState = Call<bool>(0x00A77500, pPed, &m_nAnimGroupId, &m_nAnimId) ? 1 : 3;
            break;
        case 1:
            if (CallMethod<bool>(0x008DA340, m_aAnimRequest, m_nAnimGroupId)) {
                CallMethod<void>(0x00A28910, this, pPed, m_nAnimGroupId, m_nAnimId, RFloat(0x00DCB2A0), 1);
                m_nState = 2;
            }
            break;
        case 2:
            if (!Field<void*>(this, 0x10)) m_nState = 3;
            break;
        case 3:
            CallMethod<void>(0x008DA340, m_aAnimRequest, -1);
            CallMethod<void>(0x00A28750, this);
            return true;
        default:
            break;
        }
        if (prev == m_nState) return false;
    }
}

CTaskSimplePlayerAimProjectile* CTaskSimplePlayerAimProjectile::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00CAB6C0, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskSimplePlayerAimProjectile::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00CAB5E0, pMem) : nullptr;
}

eTaskType CTaskSimplePlayerAimProjectile::GetTaskType_Impl() { return TASK_SIMPLE_PLAYER_AIM_PROJECTILE; }
void* CTaskSimplePlayerAimProjectile::GetAnimBlendData_Impl() { return Field<void*>(this, 0x10); }

bool CTaskSimplePlayerAimProjectile::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (Field<void*>(this, 0x10))
        CallMethod<void>(0x00A28710, this, (priority == 2) ? RFloat(0x00EBE00C) : RFloat(0x00EBE008));
    if ((m_nState == 2 || m_nState == 3) && pEvent && GetEventTypeVirt(pEvent) == 9) {
        int32_t boneIdx = Call<int32_t>(0x00A4B8D0, CallMethod<void*>(0x00447AE0, pPed), 0x4D0);
        void* pBoneMat = CallMethod<void*>(0x00447A60, pPed, boneIdx);
        void* pWeap = GetPedWeaponObj(pPed);
        if (pWeap && Field<int32_t>(GetWeaponInfo(Field<int32_t>(pWeap, 0x18)), 4) == 8) {
            if (CallMethod<bool>(0x0097D7C0, pWeap, pPed, pBoneMat, nullptr, MatrixPosPtr(pPed), 0, 0, 0, 0, RFloat(0x00EBDED4)))
                CallMethod<void>(0x009ABF00, PtrAt(pPed, 0x2B0), pPed, 1, 0);
        }
    }
    return true;
}

bool CTaskSimplePlayerAimProjectile::ProcessPed_Impl(CPed* pPed) {
    void* pWeap = GetPedWeaponObj(pPed);
    if (!pWeap || !((Field<uint32_t>(GetWeaponInfo(Field<int32_t>(pWeap, 0x18)), 0x20) >> 6) & 1))
        m_nState = 5;
    void* pPad = CallMethod<void*>(0x009BE5D0, pPed);
    bool bInCover = FindParentByTypeVirt(this, 0x41E) != nullptr;
    m_fTotalTime += GameTimeStep();
    m_fStateTime += GameTimeStep();

    switch (m_nState) {
    case 0:
        m_nState = 1;
        if (!Call<bool>(0x00CAB970, pPed)) {
            m_nState = 4;
            m_fStateTime = 0.0f;
            return false;
        }
        if (!CallMethod<bool>(0x0089C780, pPed)) {
            bool bCheckQuick = (StaticRef<int32_t>(0x010C7A14) == 0 || Field<uint8_t>(pPad, 0x328D) != 0);
            if (bCheckQuick && !Call<bool>(0x009B3B00, 0) && !bInCover) {
                if (pWeap && Field<int32_t>(pWeap, 0x18) == 4)
                    CallMethod<void>(0x00A74B10, PtrAt(pPed, 0x3D0), "GRENADE_PULL_PIN");
                m_nState = 3;
                m_nThrowType = 4;
            }
            int32_t animGrp = 0, animId = 0;
            Call<void>(0x00CAB6D0, &animGrp, &animId, pWeap, m_nState);
            CallMethod<void>(0x00A28910, this, pPed, animGrp, animId, RFloat(0x00D57060), 2);
        }
        m_bAimPressed = Call<uint8_t>(0x009B3B00, 1);
        m_fStateTime = 0.0f;
        return false;
    case 1: case 2: case 3: case 4: {
        bool bShortDrop = false;
        if (CEntity* pLock = Field<CEntity*>(pPed, 0x3A8)) {
            CTaskVec4 vLaunch{};
            Call<void>(0x00CAB8A0, &vLaunch, pPed, 0xE1);
            CTaskVec4 vTgt = *EntityPosPtr(pLock);
            CTaskVec4 vVel{};
            if (CallMethod<bool>(0x004E0460, pLock)) GetVelocityVirt(pLock, &vVel);
            Call<void>(0x00CABF10, pPed, &vLaunch, &vTgt, &vVel, &m_vAimVelocity);
            CTaskVec4* pPP = MatrixPosPtr(pPed);
            float dz = vTgt.z - pPP->z;
            float absDz = (dz < 0.0f) ? (RFloat(0x00EBDED0) - dz) : dz;
            bShortDrop = (DistSq3(vTgt, *pPP) < RFloat(0x00D5A154) && absDz < RFloat(0x00D50964));
        } else {
            float upScale = RFloat(0x00DCAE00);
            m_vAimVelocity.x = StaticRef<float>(0x011DC4C0) + StaticRef<float>(0x011DC4D0) * upScale;
            m_vAimVelocity.y = StaticRef<float>(0x011DC4C4) + StaticRef<float>(0x011DC4D4) * upScale;
            m_vAimVelocity.z = StaticRef<float>(0x011DC4C8) + StaticRef<float>(0x011DC4D8) * upScale;
            CallMethod<void>(0x0042F5D0, &m_vAimVelocity);
            float spd = Call<float>(0x00CAB1B0, pPed);
            m_vAimVelocity.x *= spd; m_vAimVelocity.y *= spd; m_vAimVelocity.z *= spd;
        }
        bool bIs2E = (pWeap && Field<int32_t>(pWeap, 0x18) == 0x2E);
        bool bIsMolotov = false;
        if (pWeap) {
            void* pInfo = GetWeaponInfo(Field<int32_t>(pWeap, 0x18));
            if (pInfo) {
                bIsMolotov = (Field<int32_t>(pInfo, 0x0C) == 4) ||
                             (NetworkMode() == 2 && Field<int32_t>(pInfo, 0xA0) == 4);
            }
        }
        bool bFireBtn = Call<bool>(0x009B3B00, 1);
        bool bTrigger = Call<bool>(0x00CAB220, pPed);
        if ((!bFireBtn && !bInCover && !bTrigger) || (!bTrigger && m_nThrowType > -1)) {
            if (m_nThrowType == 0) {
                if (CallMethod<bool>(0x0089C780, pPed)) {
                    m_nThrowType = 7;
                } else if (bIs2E || bIsMolotov) {
                    m_nThrowType = 2;
                } else if (bShortDrop || ((m_fStateTime <= RFloat(0x00DCAE18) || CallMethod<bool>(0x0089C780, pPed)) && !Field<void*>(pPed, 0x3A8))) {
                    m_nThrowType = 1;
                } else {
                    m_nThrowType = 2;
                }
            } else if (m_nThrowType == 4 && pWeap && Field<int32_t>(GetWeaponInfo(Field<int32_t>(pWeap, 0x18)), 0xA0) == 4) {
                float h = Field<float>(pPed, 0xAB0);
                CTaskVec4 vFwd{RFloat(0x00EBDED0) - static_cast<float>(std::sin(static_cast<double>(h))),
                               static_cast<float>(std::cos(static_cast<double>(h))), 0.0f, 0.0f};
                CallMethod<void>(0x00454180, &vFwd);
                float ux = StaticRef<float>(0x0108A330), uy = StaticRef<float>(0x0108A334), uz = StaticRef<float>(0x0108A338);
                float rx = vFwd.y * uz - vFwd.z * uy;
                float ry = vFwd.z * ux - vFwd.x * uz;
                float rz = vFwd.x * uy - vFwd.y * ux;
                CTaskVec4* pPP = MatrixPosPtr(pPed);
                float half = RFloat(0x00DCB2A8), probeLen = RFloat(0x00DCAFF0);
                CTaskVec4 vA{rx * half + pPP->x, ry * half + pPP->y, rz * half + (pPP->z - half), 0.0f};
                CTaskVec4 vB{vFwd.x * probeLen + vA.x, vFwd.y * probeLen + vA.y, vFwd.z * probeLen + vA.z, 0.0f};
                uint8_t probeRes[0x50];
                CallMethod<void>(0x00425360, probeRes);
                if (CallMethod<int32_t>(0x006A71C0, StaticRef<void*>(0x01666880), &vA, &vB, RFloat(0x00DC9290), probeRes, Field<void*>(pPed, 0x38), 0x8E, -1, 7, 1, 1, 0) != 0) {
                    CTaskVec4 vHit = Field<CTaskVec4>(probeRes, 0x10);
                    m_nThrowType = (DistSq3(vHit, vA) < RFloat(0x00D50964)) ? 6 : 5;
                }
            }
            m_nState = 5;
        } else if (bTrigger && m_nState == 4) {
            m_nThrowType = 2;
            m_nState = 5;
        }
        if (Call<bool>(0x00CAB220, pPed) && m_nState == 1) {
            if (pWeap && Field<int32_t>(pWeap, 0x18) == 4)
                CallMethod<void>(0x00A74B10, PtrAt(pPed, 0x3D0), "GRENADE_PULL_PIN");
            m_nThrowType = 0;
            m_nState = 2;
            if (!CallMethod<bool>(0x0089C780, pPed)) {
                int32_t animGrp = 0, animId = 0;
                Call<void>(0x00CAB6D0, &animGrp, &animId, pWeap, 2);
                CallMethod<void>(0x00A28910, this, pPed, animGrp, animId, RFloat(0x00D57060), 1);
            }
            m_fStateTime = 0.0f;
            return false;
        }
        if (m_nState == 3 && Call<bool>(0x009B3B00, 0)) {
            m_nThrowType = 0;
            m_nState = 2;
            CallMethod<void>(0x00A28750, this);
            if (!CallMethod<bool>(0x0089C780, pPed)) {
                int32_t animGrp = 0, animId = 0;
                Call<void>(0x00CAB6D0, &animGrp, &animId, pWeap, 2);
                CallMethod<void>(0x00A28910, this, pPed, animGrp, animId, RFloat(0x00D57060), 1);
            }
            m_fStateTime = 0.0f;
            return false;
        }
        return false;
    }
    case 5:
        return true;
    default:
        return false;
    }
}

CTaskSimplePlayerBeArrested* CTaskSimplePlayerBeArrested::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00A97B20, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskSimplePlayerBeArrested::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00A97AD0, pMem, m_pArrestingCop) : nullptr;
}

eTaskType CTaskSimplePlayerBeArrested::GetTaskType_Impl() { return TASK_SIMPLE_PLAYER_BE_ARRESTED; }

bool CTaskSimplePlayerBeArrested::MakeAbortable_Impl(CPed* /*pPed*/, int32_t priority, const CEvent* pEvent) {
    if (priority != 2 && (!pEvent || !EventVirt18(pEvent))) return false;
    CallMethod<void>(0x00A28750, this);
    return true;
}

bool CTaskSimplePlayerBeArrested::ProcessPed_Impl(CPed* pPed) {
    bool bCopDone = !m_pArrestingCop || !HasPriorityTaskNode(m_pArrestingCop, 0x44C);
    if (!((Field<uint32_t>(this, 0x0C) >> 2) & 1)) {
        if (bCopDone) return true;
        CallMethod<void>(0x00A28910, this, pPed, 0x16, IsPedInVeh(pPed) ? 0x126 : 0x125, RFloat(0x00D5829C), 2);
    }
    if (!Field<void*>(this, 0x10)) return true;
    Field<uint32_t>(pPed, 0x2A0) |= 0x10u;
    m_fTimer += GameTimeStep();

    if (Field<int32_t>(pPed, 0xA80) != 1) {
        if (void* pNet = Call<void*>(0x00817FD0)) {
            if ((Field<uint8_t>(pNet, 0x5A) & 4) || (Field<uint8_t>(pNet, 0x5A) & 7)) {
                CallMethod<void>(0x00A28710, this, RFloat(0x00EBE008));
                return true;
            }
        }
        if (IsPedInVeh(pPed) || m_fTimer >= RFloat(0x00D8ECD8)) {
            Field<int32_t>(pPed, 0xA80) = 1;
        } else if (m_fTimer > RFloat(0x00D50398)) {
            void* pPad = CallMethod<void*>(0x009BE5D0, pPed);
            bool bEscaped = false;
            if (pPad) {
                bool bEdge = false;
                if (Field<uint8_t>(pPad, 0x328D) != 0) {
                    bool bMoved = (Call<float>(0x008347C0, CallMethod<void*>(0x00839030, pPad)) != 0.0f) ||
                                  (Call<float>(0x008347C0, CallMethod<void*>(0x00839060, pPad)) != 0.0f);
                    if (StaticRef<int32_t>(0x010C7C5C) == 0) {
                        void* pBtn = CallMethod<void*>(0x008393E0, pPad);
                        uint8_t diff = Field<uint8_t>(pBtn, 6) ^ Field<uint8_t>(pBtn, 4);
                        if (diff > 0x7Fu && !m_bPrevStickMoved && bMoved) bEdge = true;
                    }
                    m_bPrevStickMoved = bMoved ? 1 : 0;
                } else {
                    m_bPrevStickMoved = 0;
                }
                bEscaped = CallMethod<bool>(0x00426780, CallMethod<void*>(0x008393E0, pPad)) || bEdge;
            }
            if (bEscaped || bCopDone) {
                if (bEscaped) {
                    if (void* pW = CallMethod<void*>(0x004389D0, pPed)) {
                        CallMethod<void>(0x00922020, pW, MatrixPosPtr(pPed), 2, 0, 1);
                        CallMethod<void>(0x00A46740, reinterpret_cast<void*>(Core::Rebase(0x0165D340)), MatrixPosPtr(pPed), 0x1D, 0);
                    }
                }
                if (m_pArrestingCop && Field<uint8_t>(m_pArrestingCop, 0x211) == 0) {
                    int32_t numCops = Call<int32_t>(0x00A75570, m_pArrestingCop, MatrixPosPtr(m_pArrestingCop), RFloat(0x00D7E2BC), -1, -1, 0, 0);
                    uint32_t hash = Call<uint32_t>(0x005B1C30, "CHASED", 0);
                    SayAmbientSpeech(pPed, (numCops > 2) ? "CHASE_IN_GROUP" : "CHASE_SOLO", 0, 1, 1, -1, reinterpret_cast<uint32_t>(pPed), hash, 1.0f, 0);
                }
                CallMethod<void>(0x00A28710, this, RFloat(0x00EBE008));
                return true;
            }
        }
    }
    if (m_fTimer > RFloat(0x00D8ECD8)) {
        void* pWeap = GetPedWeaponObj(pPed);
        if (pWeap && Field<int32_t>(pWeap, 0x18) != 0) {
            void* pDrop = CallMethod<void*>(0x009AB940, PtrAt(pPed, 0x2B0), pPed, 1);
            Field<uint32_t>(pDrop, 0x210) &= ~0x02000000u;
        }
    }
    return false;
}

CTaskSimpleReloadGun* CTaskSimpleReloadGun::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00CCADB0, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskSimpleReloadGun::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00CCAD20, pMem, m_nFlags, m_fBlendIn, m_fBlendOut) : nullptr;
}

eTaskType CTaskSimpleReloadGun::GetTaskType_Impl() { return TASK_SIMPLE_RELOAD_GUN; }

bool CTaskSimpleReloadGun::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* /*pEvent*/) {
    m_nResult = 1;
    if (m_pReloadAnim) {
        CallMethod<void>(0x00A4DBC0, m_pReloadAnim, (priority == 1) ? RFloat(0x00EBE008) : RFloat(0x00EBE00C));
        CallMethod<void>(0x00A4C350, m_pReloadAnim, this);
        m_pReloadAnim = nullptr;
    }
    if (pPed) {
        void* pWeap = GetPedWeaponObj(pPed);
        if (pWeap && ((Field<uint32_t>(GetWeaponInfo(Field<int32_t>(pWeap, 0x18)), 0x20) >> 5) & 1)) {
            Field<uint32_t>(pWeap, 0x20) = GameTimeMs();
            CallMethod<void>(0x00976380, pWeap, 0);
        }
    }
    return true;
}

bool CTaskSimpleReloadGun::ProcessPed_Impl(CPed* pPed) {
    void* pWeap = GetPedWeaponObj(pPed);
    if (!pWeap || !((Field<uint32_t>(GetWeaponInfo(Field<int32_t>(pWeap, 0x18)), 0x20) >> 5) & 1) ||
        (m_nState != 0 && !m_pReloadAnim)) {
        CallMethod<void>(0x00CCAEC0, this, pPed);
        return true;
    }
    m_nAnimEventFlags = m_pReloadAnim ? Field<uint32_t>(m_pReloadAnim, 0x74) : 0u;
    m_bStateChanged = 1;
    for (int32_t iter = 0; iter < 5 && m_bStateChanged; ++iter) {
        m_bStateChanged = 0;
        switch (m_nState) {
        case 0:
            m_nResult = 0;
            CallMethod<void>(0x00CCAF70, this, pPed);
            Field<int32_t>(pWeap, 0x1C) = 2;
            CallMethod<void>(0x00CCAEA0, this, 1);
            break;
        case 1:
            CallMethod<void>(0x00A4D6E0, m_pReloadAnim, 0.0f);
            CallMethod<void>(0x00CCAEA0, this, 2);
            break;
        case 2: {
            if (((Field<uint32_t>(m_pReloadAnim, 0x74) >> 11) & 1) && CallMethod<bool>(0x004269D0, pWeap))
                CallMethod<void>(0x009ABA60, PtrAt(pPed, 0x2B0), pPed);
            bool bDone = false;
            if (Call<bool>(0x00462F90) && Field<uint8_t>(pPed, 0x219) != 0)
                bDone = ((Field<uint32_t>(m_pReloadAnim, 0x74) >> 1) & 1) != 0;
            if (!((m_nFlags >> 29) & 1)) {
                float curPhase = Field<float>(m_pReloadAnim, 0x4C);
                CallMethod<void>(0x00A4C590, m_pReloadAnim, Field<void*>(m_pReloadAnim, 0x40));
                if (curPhase > Field<float>(m_pReloadAnim, 0x70)) bDone = true;
            }
            if (Field<float>(m_pReloadAnim, 0x4C) >= RFloat(0x00EBE130) || bDone) {
                if (--m_nRoundsRemaining > 0) {
                    CallMethod<void>(0x00CCAEA0, this, 1);
                } else {
                    m_nResult = 2;
                    CallMethod<void>(0x00CCAEA0, this, 3);
                }
            }
            break;
        }
        case 3:
            CallMethod<void>(0x00CCAEC0, this, pPed);
            break;
        default:
            break;
        }
    }
    return m_nState == 3;
}

CTaskSimpleSetCharCombatDecisionMaker* CTaskSimpleSetCharCombatDecisionMaker::ScalarDeletingDtor_Impl(uint8_t flags) {
    *reinterpret_cast<std::uintptr_t*>(this) = 0x00DAD90C;
    CallMethod<void>(0x00A28AE0, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskSimpleSetCharCombatDecisionMaker::Clone_Impl() {
    auto* pClone = static_cast<CTaskSimpleSetCharCombatDecisionMaker*>(TaskPoolAllocRaw());
    if (!pClone) return nullptr;
    CallMethod<void>(0x00A28AD0, pClone);
    *reinterpret_cast<std::uintptr_t*>(pClone) = 0x00DAD90C;
    pClone->m_nDecisionMakerType = m_nDecisionMakerType;
    return pClone;
}

eTaskType CTaskSimpleSetCharCombatDecisionMaker::GetTaskType_Impl() { return TASK_SIMPLE_SET_CHAR_COMBAT_DECISION_MAKER; }
bool CTaskSimpleSetCharCombatDecisionMaker::MakeAbortable_Impl(CPed*, int32_t, const CEvent*) { return true; }

bool CTaskSimpleSetCharCombatDecisionMaker::ProcessPed_Impl(CPed* pPed) {
    CallMethod<void>(0x009C41F0, GetPedIntel(pPed), m_nDecisionMakerType);
    return true;
}

CTask* CTaskSimpleSetCharIgnoreWeaponRangeFlag::Clone_Impl() {
    auto* pClone = static_cast<CTaskSimpleSetCharIgnoreWeaponRangeFlag*>(TaskPoolAllocRaw());
    if (!pClone) return nullptr;
    CallMethod<void>(0x00A28AD0, pClone);
    *reinterpret_cast<std::uintptr_t*>(pClone) = 0x00DAD7AC;
    pClone->m_bIgnoreWeaponRange = m_bIgnoreWeaponRange;
    return pClone;
}

eTaskType CTaskSimpleSetCharIgnoreWeaponRangeFlag::GetTaskType_Impl() { return TASK_SIMPLE_SET_CHAR_IGNORE_WEAPON_RANGE_FLAG; }

bool CTaskSimpleSetCharIgnoreWeaponRangeFlag::MakeAbortable_Impl(CPed* pPed, int32_t, const CEvent*) {
    uint32_t bit = static_cast<uint32_t>(m_bIgnoreWeaponRange) << 24;
    Field<uint32_t>(pPed, 0x260) = (Field<uint32_t>(pPed, 0x260) & ~0x01000000u) | (bit & 0x01000000u);
    return true;
}

bool CTaskSimpleSetCharIgnoreWeaponRangeFlag::ProcessPed_Impl(CPed* pPed) {
    uint32_t bit = static_cast<uint32_t>(m_bIgnoreWeaponRange) << 24;
    Field<uint32_t>(pPed, 0x260) = (Field<uint32_t>(pPed, 0x260) & ~0x01000000u) | (bit & 0x01000000u);
    return true;
}

CTaskSimpleThrowProjectile* CTaskSimpleThrowProjectile::ScalarDeletingDtor_Impl(uint8_t flags) {
    CallMethod<void>(0x00CAB7B0, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskSimpleThrowProjectile::Clone_Impl() {
    void* pMem = TaskPoolAllocRaw();
    return pMem ? CallMethod<CTask*>(0x00CAB730, pMem, &m_vThrowVelocity, &m_vTargetPos, m_nThrowType, static_cast<uint32_t>(m_bFaceThrowDir), m_nParam40, m_nParam44) : nullptr;
}

eTaskType CTaskSimpleThrowProjectile::GetTaskType_Impl() { return TASK_SIMPLE_THROW_PROJECTILE; }

bool CTaskSimpleThrowProjectile::MakeAbortable_Impl(CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (priority == 2) {
        CallMethod<void>(0x00A28710, this, RFloat(0x00EBE00C));
        return true;
    }
    if (pEvent && GetEventTypeVirt(pEvent) == 9) {
        if (Field<uint32_t>(pEvent, 0x34) != 0) {
            CallMethod<void>(0x00A28710, this, RFloat(0x00EBE008));
            m_nState = 2;
        }
        int32_t boneIdx = Call<int32_t>(0x00A4B8D0, CallMethod<void*>(0x00447AE0, pPed), 0x4D0);
        void* pBoneMat = CallMethod<void*>(0x00447A60, pPed, boneIdx);
        void* pWeap = GetPedWeaponObj(pPed);
        if (pWeap && Field<int32_t>(GetWeaponInfo(Field<int32_t>(pWeap, 0x18)), 4) == 8) {
            if (CallMethod<bool>(0x0097D7C0, pWeap, pPed, pBoneMat, nullptr, MatrixPosPtr(pPed), 0, 0, 0, 0, RFloat(0x00EBDED4)))
                CallMethod<void>(0x009ABF00, PtrAt(pPed, 0x2B0), pPed, 1, 0);
        }
    }
    return true;
}

bool CTaskSimpleThrowProjectile::ProcessPed_Impl(CPed* pPed) {
    void* pWeap = GetPedWeaponObj(pPed);
    if ((!pWeap || !((Field<uint32_t>(GetWeaponInfo(Field<int32_t>(pWeap, 0x18)), 0x20) >> 6) & 1)) &&
        !Field<void*>(this, 0x10)) {
        m_nState = 2;
    }
    if (m_nState == 0) {
        if (Call<bool>(0x00CAB970, pPed)) CallMethod<void>(0x00CAB840, this, pPed);
        m_nState = 1;
        return false;
    }
    if (m_nState == 2) return true;
    if (m_nState != 1) return false;

    if (NetworkMode() == 2 && (m_nThrowType == 5 || m_nThrowType == 6)) {
        void* pMat = Field<void*>(pPed, 0x20);
        float upS = RFloat(0x00DCAE00);
        m_vThrowVelocity.x = Field<float>(pMat, 0x10) + Field<float>(pMat, 0x20) * upS;
        m_vThrowVelocity.y = Field<float>(pMat, 0x14) + Field<float>(pMat, 0x24) * upS;
        m_vThrowVelocity.z = Field<float>(pMat, 0x18) + Field<float>(pMat, 0x28) * upS;
        float lsq = m_vThrowVelocity.x * m_vThrowVelocity.x + m_vThrowVelocity.y * m_vThrowVelocity.y + m_vThrowVelocity.z * m_vThrowVelocity.z;
        float inv = (lsq != 0.0f) ? (RFloat(0x00D50398) / std::sqrt(lsq)) : 0.0f;
        m_vThrowVelocity.x *= inv; m_vThrowVelocity.y *= inv; m_vThrowVelocity.z *= inv;
        float distS = (m_vThrowVelocity.z < 0.0f) ? RFloat(0x00DCAE10) : RFloat(0x00D7E2BC);
        CTaskVec4* pPP = MatrixPosPtr(pPed);
        m_vTargetPos.x = pPP->x + m_vThrowVelocity.x * distS;
        m_vTargetPos.y = pPP->y + m_vThrowVelocity.y * distS;
        m_vTargetPos.z = pPP->z + m_vThrowVelocity.z * distS;
        float spd = RFloat(0x00DCAE10);
        m_vThrowVelocity.x *= spd; m_vThrowVelocity.y *= spd; m_vThrowVelocity.z *= spd;
    } else if (Field<uint8_t>(pPed, 0x218) == 0 && Field<uint8_t>(pPed, 0x219) != 0) {
        if (CEntity* pLock = Field<CEntity*>(pPed, 0x3A8)) {
            CTaskVec4 vVel{};
            if (CallMethod<bool>(0x004E0460, pLock)) GetVelocityVirt(pLock, &vVel);
            m_vTargetPos = *EntityPosPtr(pLock);
            void* pAnim = Field<void*>(this, 0x10);
            int32_t animId = pAnim ? Field<int32_t>(pAnim, 0x0C) : 0xE2;
            CTaskVec4 vLaunch{};
            Call<void>(0x00CAB8A0, &vLaunch, pPed, animId);
            Call<void>(0x00CABF10, pPed, &vLaunch, &m_vTargetPos, &vVel, &m_vThrowVelocity);
        } else {
            float upS = RFloat(0x00DCAE00);
            m_vThrowVelocity.x = StaticRef<float>(0x011DC4C0) + StaticRef<float>(0x011DC4D0) * upS;
            m_vThrowVelocity.y = StaticRef<float>(0x011DC4C4) + StaticRef<float>(0x011DC4D4) * upS;
            m_vThrowVelocity.z = StaticRef<float>(0x011DC4C8) + StaticRef<float>(0x011DC4D8) * upS;
            CallMethod<void>(0x0042F5D0, &m_vThrowVelocity);
            float distS = (m_vThrowVelocity.z < 0.0f) ? RFloat(0x00DCAE10) : RFloat(0x00D7E2BC);
            CTaskVec4* pPP = MatrixPosPtr(pPed);
            m_vTargetPos.x = pPP->x + m_vThrowVelocity.x * distS;
            m_vTargetPos.y = pPP->y + m_vThrowVelocity.y * distS;
            m_vTargetPos.z = pPP->z + m_vThrowVelocity.z * distS;
            float spd = Call<float>(0x00CAB1B0, pPed);
            m_vThrowVelocity.x *= spd; m_vThrowVelocity.y *= spd; m_vThrowVelocity.z *= spd;
        }
    } else {
        void* pAnim = Field<void*>(this, 0x10);
        int32_t animId = pAnim ? Field<int32_t>(pAnim, 0x0C) : 0xE2;
        CTaskVec4 vLaunch{}, vZero{}, vOutVel{};
        Call<void>(0x00CAB8A0, &vLaunch, pPed, animId);
        if (Call<bool>(0x00CABF10, pPed, &vLaunch, &m_vTargetPos, &vZero, &vOutVel))
            m_vThrowVelocity = vOutVel;
    }

    void* pAnim = Field<void*>(this, 0x10);
    bool bShouldRelease = pWeap && !m_bReleased &&
        (!pAnim || (((Field<uint32_t>(pAnim, 0x74) >> 9) & 1) && ((Field<uint32_t>(pAnim, 4) >> 4) & 1)));
    if (bShouldRelease) {
        if (m_nThrowType == 0 || m_nThrowType == 1) {
            float sc = RFloat(0x00DCE03C);
            m_vThrowVelocity.x *= sc; m_vThrowVelocity.y *= sc; m_vThrowVelocity.z *= sc;
        } else if (m_nThrowType == 4) {
            if (Field<int32_t>(GetWeaponInfo(Field<int32_t>(pWeap, 0x18)), 0x0C) == 4) {
                CTaskVec4* pFwd = MatrixForwardPtr(pPed);
                float sc = RFloat(0x00EBE008);
                m_vThrowVelocity = {pFwd->x * sc, pFwd->y * sc, pFwd->z * sc, 0.0f};
            } else {
                float z = RFloat(0x00EBDED0);
                m_vThrowVelocity = {z - StaticRef<float>(0x0108A330), z - StaticRef<float>(0x0108A334), z - StaticRef<float>(0x0108A338), 0.0f};
            }
        }
        void* pWeapObj = Field<void*>(pPed, 0x2DC);
        if (pWeapObj) {
            if (Field<int32_t>(GetWeaponInfo(Field<int32_t>(pWeap, 0x18)), 4) == 8) {
                int32_t slot = Field<int32_t>(pPed, 0x2C8);
                CallMethod<void>(0x009AB940, PtrAt(pPed, 0x2B0), pPed, 0);
                if (CallMethod<int32_t>(0x009A9FB0, PtrAt(pPed, 0x2B0), slot) > 1)
                    CallMethod<void>(0x009AA330, PtrAt(pPed, 0x2B0), 0, slot, 1, 0);
                else
                    CallMethod<void>(0x009AA330, PtrAt(pPed, 0x2B0), 10, 0, 1, 0);
            } else {
                if (Field<int32_t>(pWeap, 0x18) == 0x2E)
                    CallMethod<void>(0x00A489C0, pWeapObj, RFloat(0x00DC37B8));
                CallMethod<void>(0x009AB940, PtrAt(pPed, 0x2B0), pPed, 1);
            }
        }

        int32_t boneIdx = Call<int32_t>(0x00A4B8D0, CallMethod<void*>(0x00447AE0, pPed), 0x4D0);
        void* pLaunchSrc = pWeapObj ? Field<void*>(pWeapObj, 0x20) : CallMethod<void*>(0x00447A60, pPed, boneIdx);
        uint8_t matLaunch[0x40];
        CallMethod<void>(0x00441ED0, matLaunch, pLaunchSrc);
        CTaskVec4& vLaunchOrigin = Field<CTaskVec4>(matLaunch, 0x30);
        CTaskVec4 vDest = vLaunchOrigin;

        if (NetworkMode() >= 2 && CallMethod<void*>(0x00426800, pPed) &&
            Field<int32_t>(GetWeaponInfo(Field<int32_t>(pWeap, 0x18)), 0) == 0x24) {
            if (CEntity* pLock = Field<CEntity*>(pPed, 0x3A8)) {
                CTaskVec4 vTgt{};
                CallMethod<void>(0x00426A00, PtrAt(pPed, 0x2B0), &vTgt);
                float f = RFloat(0x00DCAE08);
                vDest.x += (vTgt.x - vLaunchOrigin.x) * f;
                vDest.y += (vTgt.y - vLaunchOrigin.y) * f;
                vDest.z += (vTgt.z - vLaunchOrigin.z) * f;
                if (CallMethod<bool>(0x004E0460, pLock)) {
                    CTaskVec4 vVel{}; GetVelocityVirt(pLock, &vVel);
                    float p = RFloat(0x00DCAFF0);
                    vDest.x += vVel.x * p; vDest.y += vVel.y * p; vDest.z += vVel.z * p;
                }
            } else {
                float p = RFloat(0x00EBDFB4);
                vDest.x += m_vThrowVelocity.x * p;
                vDest.y += m_vThrowVelocity.y * p;
                vDest.z += m_vThrowVelocity.z * p;
            }
            void* pAttach = CallMethod<void*>(0x00426800, pPed);
            if (CallMethod<bool>(0x004E0460, pAttach)) {
                CTaskVec4 vAVel{}; GetVelocityVirt(pAttach, &vAVel);
                if (IsEntityVeh(pAttach)) {
                    float spdCheck = 0.0f;
                    if (Call<bool>(0x0096A4C0, pAttach, &spdCheck) && spdCheck <= 0.0f)
                        vAVel = {0.0f, 0.0f, 0.0f, 0.0f};
                }
                vDest.x += vAVel.x; vDest.y += vAVel.y; vDest.z += vAVel.z;
            }
            CTaskVec4 vRel{vDest.x - vLaunchOrigin.x, vDest.y - vLaunchOrigin.y, vDest.z - vLaunchOrigin.z, 0.0f};
            if ((vRel.x * vRel.x + vRel.y * vRel.y + vRel.z * vRel.z) >= RFloat(0x00EB4E34)) {
                CallMethod<void>(0x00454180, &vRel);
                float maxD = RFloat(0x00D8D70C);
                vDest.x = vLaunchOrigin.x + vRel.x * maxD;
                vDest.y = vLaunchOrigin.y + vRel.y * maxD;
                vDest.z = vLaunchOrigin.z + vRel.z * maxD;
            }
        } else {
            vDest.x += m_vThrowVelocity.x;
            vDest.y += m_vThrowVelocity.y;
            vDest.z += m_vThrowVelocity.z;
        }

        CTaskVec4 vStart = vLaunchOrigin;
        if (CTask* pCovParent = FindParentByTypeVirt(this, 0x41E)) {
            bool bKeepZ = CallMethod<bool>(0x00A78030, pCovParent, pPed) ||
                          (CallMethod<bool>(0x00A78090, pCovParent, pPed) && !(Field<uint8_t>(pCovParent, 0x35) & 0x30));
            if (!bKeepZ) {
                float minZ = MatrixPosPtr(pPed)->z + RFloat(0x00DCAE48);
                if (minZ > vStart.z) vStart.z = minZ;
                if (vStart.z > vDest.z) vDest.z = vStart.z;
            }
            vLaunchOrigin.z = vStart.z;
        }

        if (CallMethod<bool>(0x0097D7C0, pWeap, pPed, matLaunch, &vStart, &vDest, 0, 0, pWeapObj, 0, RFloat(0x00EBDED4))) {
            CallMethod<void>(0x009ABF00, PtrAt(pPed, 0x2B0), pPed, 1, 0);
            if (GetWeaponInfo(Field<int32_t>(pWeap, 0x18))) {
                int32_t ammo = CallMethod<int32_t>(0x00447370, PtrAt(pWeap, 0x60));
                int32_t slot = Field<int32_t>(GetWeaponInfo(Field<int32_t>(pWeap, 0x18)), 4);
                CallMethod<void>(0x009A9CD0, PtrAt(pPed, 0x2EC + slot * 12), ammo);
            }
            if (pWeapObj && Field<void*>(pWeapObj, 0x25C)) {
                void* pSub = Field<void*>(pWeapObj, 0x25C);
                CallMethod<void>(0x00976C20, pSub, Field<uint32_t>(pSub, 0x18), 1, static_cast<uint32_t>(Field<uint8_t>(pSub, 0x24)));
            }
            m_bReleased = 1;
        }
        m_bTriedRelease = 1;
    }

    if (m_bFaceThrowDir) {
        Field<float>(pPed, 0xAB4) = static_cast<float>(std::atan2(static_cast<double>(RFloat(0x00EBDED0) - m_vThrowVelocity.x), static_cast<double>(m_vThrowVelocity.y)));
    }
    if (!Field<void*>(this, 0x10)) m_nState = 2;
    return false;
}

CTaskSimpleTogglePedThreatScanner* CTaskSimpleTogglePedThreatScanner::ScalarDeletingDtor_Impl(uint8_t flags) {
    *reinterpret_cast<std::uintptr_t*>(this) = 0x00DAD85C;
    CallMethod<void>(0x00A28AE0, this);
    if (flags & 1) TaskPoolFree(this);
    return this;
}

CTask* CTaskSimpleTogglePedThreatScanner::Clone_Impl() {
    auto* pClone = static_cast<CTaskSimpleTogglePedThreatScanner*>(TaskPoolAllocRaw());
    if (!pClone) return nullptr;
    CallMethod<void>(0x00A28AD0, pClone);
    *reinterpret_cast<std::uintptr_t*>(pClone) = 0x00DAD85C;
    pClone->m_bScanPedThreats = m_bScanPedThreats;
    pClone->m_bScanVehicleThreats = m_bScanVehicleThreats;
    pClone->m_bScanObjectThreats = m_bScanObjectThreats;
    return pClone;
}

eTaskType CTaskSimpleTogglePedThreatScanner::GetTaskType_Impl() { return TASK_SIMPLE_TOGGLE_PED_THREAT_SCANNER; }
bool CTaskSimpleTogglePedThreatScanner::MakeAbortable_Impl(CPed*, int32_t, const CEvent*) { return false; }

bool CTaskSimpleTogglePedThreatScanner::ProcessPed_Impl(CPed* pPed) {
    void* pIntel = GetPedIntel(pPed);
    auto getScanner = reinterpret_cast<void*(__thiscall*)(void*)>((*reinterpret_cast<void***>(pIntel))[2]);
    void* pSub = PtrAt(getScanner(pIntel), 0xCC);
    Field<uint8_t>(pSub, 0x18) = m_bScanPedThreats;
    Field<uint8_t>(pSub, 0x19) = m_bScanVehicleThreats;
    Field<uint8_t>(pSub, 0x1A) = m_bScanObjectThreats;
    return true;
}

// ============================================================================
// Hook Registration
// Skipped per ABI safety rules:
// - retn ? thunks: 0x004388C0, 0x009BCAB0, 0x00AA8500, 0x00AA9B00, 0x00AA9B10
// - ICF'd with __cdecl callback: 0x004D7030
// - External unknown vtables: 0x00CB7850 (CTaskComplexLeaveAnyCar), 0x00A869C0 (CWeightedTaskSet)
// - Already hooked (H) or shared CTask/CTaskSimple/CTaskComplex base defaults
// ============================================================================

void InstallTasksCombatArrestHooks() {
    s_fn454BD0 = Core::Rebase(0x00454BD0);
    using Core::Hook::Install;

    // CTaskComplexArrestPed
    Install(0x00454780, &CTaskComplexArrestPed::ScalarDeletingDtor_Impl);
    Install(0x00454470, &CTaskComplexArrestPed::Clone_Impl);
    Install(0x004544C0, &CTaskComplexArrestPed::GetTaskType_Impl);
    Install(0x004547D0, &CTaskComplexArrestPed::CleanupPedState_Impl);
    Install(0x004547F0, &CTaskComplexArrestPed::CreateNextSubTask_Impl);
    Install(0x00454A50, &CTaskComplexArrestPed::CreateFirstSubTask_Impl);
    Install(0x00454F90, &CTaskComplexArrestPed::ControlSubTask_Impl);

    // CTaskComplexArrestedAIPedAndDriveAway
    Install(0x00A91670, &CTaskComplexArrestedAIPedAndDriveAway::ScalarDeletingDtor_Impl);
    Install(0x00A80950, &CTaskComplexArrestedAIPedAndDriveAway::Clone_Impl);
    Install(0x00A78A20, &CTaskComplexArrestedAIPedAndDriveAway::GetTaskType_Impl);
    Install(0x00A7F780, &CTaskComplexArrestedAIPedAndDriveAway::MakeAbortable_Impl);
    Install(0x00A8D140, &CTaskComplexArrestedAIPedAndDriveAway::CreateFirstSubTask_Impl);
    Install(0x00A8D290, &CTaskComplexArrestedAIPedAndDriveAway::ControlSubTask_Impl);

    // CTaskComplexBeArrestedAndDrivenAway
    Install(0x00A912B0, &CTaskComplexBeArrestedAndDrivenAway::ScalarDeletingDtor_Impl);
    Install(0x00A80920, &CTaskComplexBeArrestedAndDrivenAway::Clone_Impl);
    Install(0x00A78920, &CTaskComplexBeArrestedAndDrivenAway::GetTaskType_Impl);
    Install(0x00A7F6E0, &CTaskComplexBeArrestedAndDrivenAway::MakeAbortable_Impl);
    Install(0x00A78960, &CTaskComplexBeArrestedAndDrivenAway::CreateNextSubTask_Impl);
    Install(0x00A8CEE0, &CTaskComplexBeArrestedAndDrivenAway::CreateFirstSubTask_Impl);
    Install(0x00A912E0, &CTaskComplexBeArrestedAndDrivenAway::ControlSubTask_Impl);

    // CTaskComplexCarReactToVehicleCollision
    Install(0x00CCDEE0, &CTaskComplexCarReactToVehicleCollision::ScalarDeletingDtor_Impl);
    Install(0x00CCD6E0, &CTaskComplexCarReactToVehicleCollision::Clone_Impl);
    Install(0x004D4500, &CTaskComplexCarReactToVehicleCollision::GetTaskType_Impl);
    Install(0x00CCDFF0, &CTaskComplexCarReactToVehicleCollision::CreateNextSubTask_Impl);
    Install(0x00CCDF10, &CTaskComplexCarReactToVehicleCollision::CreateFirstSubTask_Impl);
    Install(0x00CCD290, &CTaskComplexCarReactToVehicleCollision::ControlSubTask_Impl);

    // CTaskComplexCarReactToVehicleCollisionGetOut
    Install(0x00CCE040, &CTaskComplexCarReactToVehicleCollisionGetOut::ScalarDeletingDtor_Impl);
    Install(0x00CCD720, &CTaskComplexCarReactToVehicleCollisionGetOut::Clone_Impl);
    Install(0x00CCD550, &CTaskComplexCarReactToVehicleCollisionGetOut::GetTaskType_Impl);
    Install(0x00CCD670, &CTaskComplexCarReactToVehicleCollisionGetOut::MakeAbortable_Impl);
    Install(0x00CCE070, &CTaskComplexCarReactToVehicleCollisionGetOut::CreateNextSubTask_Impl);
    Install(0x00CCE350, &CTaskComplexCarReactToVehicleCollisionGetOut::CreateFirstSubTask_Impl);
    Install(0x00CCD5B0, &CTaskComplexCarReactToVehicleCollisionGetOut::ControlSubTask_Impl);

    // CTaskComplexCombatAdditionalTask
    Install(0x00A90470, &CTaskComplexCombatAdditionalTask::ScalarDeletingDtor_Impl);
    Install(0x00A80770, &CTaskComplexCombatAdditionalTask::Clone_Impl);
    Install(0x00A77130, &CTaskComplexCombatAdditionalTask::GetTaskType_Impl);
    Install(0x00A904A0, &CTaskComplexCombatAdditionalTask::CreateNextSubTask_Impl);
    Install(0x00A8AF80, &CTaskComplexCombatAdditionalTask::CreateFirstSubTask_Impl);
    Install(0x00A8AFD0, &CTaskComplexCombatAdditionalTask::ControlSubTask_Impl);

    // CTaskComplexCombatClosestTargetInArea
    Install(0x00A90440, &CTaskComplexCombatClosestTargetInArea::ScalarDeletingDtor_Impl);
    Install(0x00A80730, &CTaskComplexCombatClosestTargetInArea::Clone_Impl);
    Install(0x00A77090, &CTaskComplexCombatClosestTargetInArea::GetTaskType_Impl);
    Install(0x00A8A9F0, &CTaskComplexCombatClosestTargetInArea::CreateFirstSubTask_Impl);

    // Shared Combat Subtask CreateFirstSubTask
    Install(0x00A75410, &CTaskComplexCombatSubtaskBase::CreateFirstSubTaskShared_Impl);

    // CTaskComplexCombatExecutePedSubtask
    Install(0x00A8FC20, &CTaskComplexCombatExecutePedSubtask::ScalarDeletingDtor_Impl);
    Install(0x00A80700, &CTaskComplexCombatExecutePedSubtask::Clone_Impl);
    Install(0x00A768A0, &CTaskComplexCombatExecutePedSubtask::GetTaskType_Impl);
    Install(0x00A768E0, &CTaskComplexCombatExecutePedSubtask::CreateNextSubTask_Impl);
    Install(0x00A7B7B0, &CTaskComplexCombatExecutePedSubtask::ControlSubTask_Impl);
    Install(0x00A7B8A0, &CTaskComplexCombatExecutePedSubtask::OnSubTaskAbortCheck_Impl);

    // CTaskComplexCombatFlankSubtask
    Install(0x00A90500, &CTaskComplexCombatFlankSubtask::ScalarDeletingDtor_Impl);
    Install(0x00A80570, &CTaskComplexCombatFlankSubtask::Clone_Impl);
    Install(0x00A776F0, &CTaskComplexCombatFlankSubtask::GetTaskType_Impl);
    Install(0x00A7CF90, &CTaskComplexCombatFlankSubtask::MakeAbortable_Impl);
    Install(0x00A8B120, &CTaskComplexCombatFlankSubtask::CreateNextSubTask_Impl);
    Install(0x00A8B0E0, &CTaskComplexCombatFlankSubtask::CreateFirstSubTask_Impl);
    Install(0x00A8B270, &CTaskComplexCombatFlankSubtask::ControlSubTask_Impl);

    // CTaskComplexCombatInvestigateSubtask
    Install(0x00A8FB60, &CTaskComplexCombatInvestigateSubtask::ScalarDeletingDtor_Impl);
    Install(0x00A80610, &CTaskComplexCombatInvestigateSubtask::Clone_Impl);
    Install(0x00A761C0, &CTaskComplexCombatInvestigateSubtask::GetTaskType_Impl);
    Install(0x00A86510, &CTaskComplexCombatInvestigateSubtask::CreateNextSubTask_Impl);
    Install(0x00A873D0, &CTaskComplexCombatInvestigateSubtask::ControlSubTask_Impl);
    Install(0x00A86AA0, &CTaskComplexCombatInvestigateSubtask::SelectInitialSubTaskType_Impl);

    // CTaskComplexCombatPersueInCarSubtask
    Install(0x00A8FB90, &CTaskComplexCombatPersueInCarSubtask::ScalarDeletingDtor_Impl);
    Install(0x00A80640, &CTaskComplexCombatPersueInCarSubtask::Clone_Impl);
    Install(0x00A76260, &CTaskComplexCombatPersueInCarSubtask::GetTaskType_Impl);
    Install(0x00A87940, &CTaskComplexCombatPersueInCarSubtask::CreateNextSubTask_Impl);
    Install(0x00A880A0, &CTaskComplexCombatPersueInCarSubtask::ControlSubTask_Impl);
    Install(0x00A76530, &CTaskComplexCombatPersueInCarSubtask::HandleCombatEvent_Impl);
    Install(0x00A762B0, &CTaskComplexCombatPersueInCarSubtask::SelectInitialSubTaskType_Impl);

    // CTaskComplexCombatPullFromCarSubtask
    Install(0x00A8FBC0, &CTaskComplexCombatPullFromCarSubtask::ScalarDeletingDtor_Impl);
    Install(0x00A806A0, &CTaskComplexCombatPullFromCarSubtask::Clone_Impl);
    Install(0x00A765E0, &CTaskComplexCombatPullFromCarSubtask::GetTaskType_Impl);
    Install(0x00A76620, &CTaskComplexCombatPullFromCarSubtask::CreateNextSubTask_Impl);
    Install(0x00A88F80, &CTaskComplexCombatPullFromCarSubtask::ControlSubTask_Impl);
    Install(0x00A766D0, &CTaskComplexCombatPullFromCarSubtask::SelectInitialSubTaskType_Impl);

    // CTaskComplexCombatRetreatSubtask
    Install(0x00A8FB00, &CTaskComplexCombatRetreatSubtask::ScalarDeletingDtor_Impl);
    Install(0x00A86470, &CTaskComplexCombatRetreatSubtask::Clone_Impl);
    Install(0x004F4360, &CTaskComplexCombatRetreatSubtask::GetTaskType_Impl);
    Install(0x00A7B510, &CTaskComplexCombatRetreatSubtask::MakeAbortable_Impl);
    Install(0x00A76000, &CTaskComplexCombatRetreatSubtask::CreateNextSubTask_Impl);
    Install(0x00A85810, &CTaskComplexCombatRetreatSubtask::ControlSubTask_Impl);
    Install(0x00A76030, &CTaskComplexCombatRetreatSubtask::SetTargetPed_Impl);
    Install(0x00A846F0, &CTaskComplexCombatRetreatSubtask::SelectInitialSubTaskType_Impl);

    // CTaskComplexDestroyCar & CTaskComplexDestroyCarArmed
    Install(0x00A9B4B0, &CTaskComplexDestroyCar::ScalarDeletingDtor_Impl);
    Install(0x00A99DF0, &CTaskComplexDestroyCar::Clone_Impl);
    Install(0x00A96C80, &CTaskComplexDestroyCar::GetTaskType_Impl);
    Install(0x00A97EA0, &CTaskComplexDestroyCar::MakeAbortable_Impl);
    Install(0x00A9B4E0, &CTaskComplexDestroyCar::CreateNextSubTask_Impl);
    Install(0x00A9B5D0, &CTaskComplexDestroyCar::CreateFirstSubTask_Impl);
    Install(0x00A99FA0, &CTaskComplexDestroyCar::ControlSubTask_Impl);

    Install(0x00A9B680, &CTaskComplexDestroyCarArmed::ScalarDeletingDtor_Impl);
    Install(0x00A99E20, &CTaskComplexDestroyCarArmed::Clone_Impl);
    Install(0x00A96D60, &CTaskComplexDestroyCarArmed::GetTaskType_Impl);
    Install(0x00A9B6B0, &CTaskComplexDestroyCarArmed::CreateNextSubTask_Impl);
    Install(0x00A9B760, &CTaskComplexDestroyCarArmed::CreateFirstSubTask_Impl);
    Install(0x00A9A210, &CTaskComplexDestroyCarArmed::ControlSubTask_Impl);

    // Flee & Reaction Complex Tasks
    Install(0x00AAA550, &CTaskComplexFleeAndDive::ScalarDeletingDtor_Impl);
    Install(0x00AA9080, &CTaskComplexFleeAndDive::Clone_Impl);
    Install(0x00AA8750, &CTaskComplexFleeAndDive::GetTaskType_Impl);
    Install(0x00AA8DA0, &CTaskComplexFleeAndDive::MakeAbortable_Impl);
    Install(0x00AA99F0, &CTaskComplexFleeAndDive::GetAvoidancePos_Impl);
    Install(0x00AAA600, &CTaskComplexFleeAndDive::CreateNextSubTask_Impl);
    Install(0x00AAA580, &CTaskComplexFleeAndDive::CreateFirstSubTask_Impl);
    Install(0x00AA8790, &CTaskComplexFleeAndDive::ControlSubTask_Impl);

    Install(0x00AAA690, &CTaskComplexFleeAnyMeans::ScalarDeletingDtor_Impl);
    Install(0x00AA9110, &CTaskComplexFleeAnyMeans::Clone_Impl);
    Install(0x00AA8910, &CTaskComplexFleeAnyMeans::GetTaskType_Impl);
    Install(0x00AA9D00, &CTaskComplexFleeAnyMeans::CreateNextSubTask_Impl);
    Install(0x00AA9F00, &CTaskComplexFleeAnyMeans::CreateFirstSubTask_Impl);
    Install(0x00AA9F50, &CTaskComplexFleeAnyMeans::ControlSubTask_Impl);

    Install(0x00AAA520, &CTaskComplexSmartFleeEntity::ScalarDeletingDtor_Impl);
    Install(0x00AA9030, &CTaskComplexSmartFleeEntity::Clone_Impl);
    Install(0x00AA8680, &CTaskComplexSmartFleeEntity::GetTaskType_Impl);
    Install(0x00AB8090, &CTaskComplexSmartFleeEntity::MakeAbortable_Impl);
    Install(0x00AA9800, &CTaskComplexSmartFleeEntity::GetAvoidancePos_Impl);
    Install(0x00AA9950, &CTaskComplexSmartFleeEntity::CreateNextSubTask_Impl);
    Install(0x00AA99B0, &CTaskComplexSmartFleeEntity::CreateFirstSubTask_Impl);
    Install(0x00AA8BD0, &CTaskComplexSmartFleeEntity::ControlSubTask_Impl);

    Install(0x00AAA660, &CTaskComplexFleeShooting::ScalarDeletingDtor_Impl);
    Install(0x00AA90C0, &CTaskComplexFleeShooting::Clone_Impl);
    Install(0x00AA8870, &CTaskComplexFleeShooting::GetTaskType_Impl);
    Install(0x00AA8E10, &CTaskComplexFleeShooting::ControlSubTask_Impl);

    Install(0x00AAA4F0, &CTaskComplexSmartFleePoint::ScalarDeletingDtor_Impl);
    Install(0x00AA8FD0, &CTaskComplexSmartFleePoint::Clone_Impl);
    Install(0x00AA85A0, &CTaskComplexSmartFleePoint::GetTaskType_Impl);
    Install(0x00AA8A00, &CTaskComplexSmartFleePoint::MakeAbortable_Impl);
    Install(0x00AA91A0, &CTaskComplexSmartFleePoint::GetAvoidancePos_Impl);
    Install(0x00AA9430, &CTaskComplexSmartFleePoint::CreateNextSubTask_Impl);
    Install(0x00AA95B0, &CTaskComplexSmartFleePoint::CreateFirstSubTask_Impl);
    Install(0x00AA9620, &CTaskComplexSmartFleePoint::ControlSubTask_Impl);

    Install(0x00AAA4C0, &CTaskComplexWanderFlee::ScalarDeletingDtor_Impl);
    Install(0x00AA8FA0, &CTaskComplexWanderFlee::Clone_Impl);
    Install(0x00438A10, &CTaskComplexWanderFlee::GetTaskType_Impl);
    Install(0x00A0EED0, &CTaskComplexWanderFlee::MakeAbortable_Impl);
    Install(0x00A0AA80, &CTaskComplexWanderFlee::GetMoveBlendRatio_Impl);
    Install(0x00A18EC0, &CTaskComplexWanderFlee::CreateNextSubTask_Impl);
    Install(0x00A18DA0, &CTaskComplexWanderFlee::CreateFirstSubTask_Impl);

    Install(0x009BC920, &CTaskComplexLeaveCarAndFlee::ScalarDeletingDtor_Impl);
    Install(0x009BA7F0, &CTaskComplexLeaveCarAndFlee::Clone_Impl);
    Install(0x009B7410, &CTaskComplexLeaveCarAndFlee::GetTaskType_Impl);
    Install(0x009BC950, &CTaskComplexLeaveCarAndFlee::CreateNextSubTask_Impl);
    Install(0x009B7450, &CTaskComplexLeaveCarAndFlee::ControlSubTask_Impl);

    Install(0x00A26540, &CTaskComplexReact::ScalarDeletingDtor_Impl);
    Install(0x00A24DD0, &CTaskComplexReact::Clone_Impl);
    Install(0x00A1F210, &CTaskComplexReact::GetTaskType_Impl);
    Install(0x00A212B0, &CTaskComplexReact::MakeAbortable_Impl);
    Install(0x00A624F0, &CTaskComplexReact::GetAnimBlendData_Impl);
    Install(0x00A1F220, &CTaskComplexReact::CreateNextSubTask_Impl);
    Install(0x00A26570, &CTaskComplexReact::CreateFirstSubTask_Impl);
    Install(0x00A21320, &CTaskComplexReact::ControlSubTask_Impl);

    Install(0x00AB9110, &CTaskComplexReactToGunAimedAt::ScalarDeletingDtor_Impl);
    Install(0x00AB8810, &CTaskComplexReactToGunAimedAt::Clone_Impl);
    Install(0x00AB7EB0, &CTaskComplexReactToGunAimedAt::GetTaskType_Impl);
    Install(0x00AB9140, &CTaskComplexReactToGunAimedAt::CreateNextSubTask_Impl);
    Install(0x00AB91F0, &CTaskComplexReactToGunAimedAt::CreateFirstSubTask_Impl);
    Install(0x00AB9210, &CTaskComplexReactToGunAimedAt::ControlSubTask_Impl);

    Install(0x009BDC80, &CTaskComplexReactToRanPedOver::ScalarDeletingDtor_Impl);
    Install(0x009BC370, &CTaskComplexReactToRanPedOver::Clone_Impl);
    Install(0x004D4570, &CTaskComplexReactToRanPedOver::GetTaskType_Impl);
    Install(0x009BDEE0, &CTaskComplexReactToRanPedOver::CreateNextSubTask_Impl);
    Install(0x009BDCB0, &CTaskComplexReactToRanPedOver::CreateFirstSubTask_Impl);
    Install(0x009BC2D0, &CTaskComplexReactToRanPedOver::ControlSubTask_Impl);

    Install(0x00CC6110, &CTaskComplexShockingEventFlee::ScalarDeletingDtor_Impl);
    Install(0x00CC5100, &CTaskComplexShockingEventFlee::Clone_Impl);
    Install(0x004D42F0, &CTaskComplexShockingEventFlee::GetTaskType_Impl);
    Install(0x00CC4B80, &CTaskComplexShockingEventFlee::MakeAbortable_Impl);
    Install(0x00CC5A40, &CTaskComplexShockingEventFlee::GetAvoidancePos_Impl);
    Install(0x00CC5DE0, &CTaskComplexShockingEventFlee::CreateNextSubTask_Impl);
    Install(0x00CC5B20, &CTaskComplexShockingEventFlee::CreateFirstSubTask_Impl);
    Install(0x00CC5000, &CTaskComplexShockingEventFlee::ControlSubTask_Impl);
    Install(0x004C7A20, &CTaskComplexShockingEventFlee::GetShockingReactionType_Impl);

    // Aiming, Cover & Player Gun Complex Tasks
    Install(0x00A90410, &CTaskComplexGoIntoCover::ScalarDeletingDtor_Impl);
    Install(0x00A89D80, &CTaskComplexGoIntoCover::Clone_Impl);
    Install(0x00A76BF0, &CTaskComplexGoIntoCover::GetTaskType_Impl);
    Install(0x00A89DC0, &CTaskComplexGoIntoCover::CreateFirstSubTask_Impl);

    Install(0x00A18AB0, &CTaskComplexGoToPointAiming::ScalarDeletingDtor_Impl);
    Install(0x00A12EC0, &CTaskComplexGoToPointAiming::Clone_Impl);
    Install(0x00A0A690, &CTaskComplexGoToPointAiming::GetTaskType_Impl);
    Install(0x00A14810, &CTaskComplexGoToPointAiming::CreateFirstSubTask_Impl);
    Install(0x00A0A6A0, &CTaskComplexGoToPointAiming::ControlSubTask_Impl);

    Install(0x00A12F10, &CTaskComplexGoToPointShooting::Clone_Impl);
    Install(0x00A0E760, &CTaskComplexGoToPointShooting::GetTaskType_Impl);

    Install(0x00A199D0, &CTaskComplexMoveAroundCoverPoints::ScalarDeletingDtor_Impl);
    Install(0x00A13430, &CTaskComplexMoveAroundCoverPoints::Clone_Impl);
    Install(0x004D35B0, &CTaskComplexMoveAroundCoverPoints::GetTaskType_Impl);
    Install(0x00454350, &CTaskComplexMoveAroundCoverPoints::GetMoveInterface_Impl);
    Install(0x00A17300, &CTaskComplexMoveAroundCoverPoints::CreateNextSubTask_Impl);
    Install(0x00A172A0, &CTaskComplexMoveAroundCoverPoints::CreateFirstSubTask_Impl);
    Install(0x00A11A40, &CTaskComplexMoveAroundCoverPoints::ControlSubTask_Impl);

    Install(0x00A90590, &CTaskComplexNewUseCover::ScalarDeletingDtor_Impl);
    Install(0x00A8C4C0, &CTaskComplexNewUseCover::Clone_Impl);
    Install(0x00A77C00, &CTaskComplexNewUseCover::GetTaskType_Impl);
    Install(0x00A7DD70, &CTaskComplexNewUseCover::MakeAbortable_Impl);
    Install(0x00A967C0, &CTaskComplexNewUseCover::CreateNextSubTask_Impl);
    Install(0x00A96780, &CTaskComplexNewUseCover::CreateFirstSubTask_Impl);
    Install(0x00A967F0, &CTaskComplexNewUseCover::ControlSubTask_Impl);

    Install(0x009B4AF0, &CTaskComplexPlayerGun::ScalarDeletingDtor_Impl);
    Install(0x009B1400, &CTaskComplexPlayerGun::Clone_Impl);
    Install(0x004C78C0, &CTaskComplexPlayerGun::GetTaskType_Impl);
    Install(0x009AF150, &CTaskComplexPlayerGun::MakeAbortable_Impl);
    Install(0x009AE250, &CTaskComplexPlayerGun::CreateNextSubTask_Impl);
    Install(0x009B6FD0, &CTaskComplexPlayerGun::CreateFirstSubTask_Impl);
    Install(0x009B4EE0, &CTaskComplexPlayerGun::ControlSubTask_Impl);

    Install(0x009B5950, &CTaskComplexPlayerInCover::ScalarDeletingDtor_Impl);
    Install(0x009B1480, &CTaskComplexPlayerInCover::Clone_Impl);
    Install(0x009AE4C0, &CTaskComplexPlayerInCover::GetTaskType_Impl);
    Install(0x009AFC50, &CTaskComplexPlayerInCover::MakeAbortable_Impl);
    Install(0x009AE560, &CTaskComplexPlayerInCover::CreateNextSubTask_Impl);
    Install(0x009B2E80, &CTaskComplexPlayerInCover::CreateFirstSubTask_Impl);
    Install(0x009B31F0, &CTaskComplexPlayerInCover::ControlSubTask_Impl);

    Install(0x00CB86E0, &CTaskComplexSeekCover::ScalarDeletingDtor_Impl);
    Install(0x00CB7710, &CTaskComplexSeekCover::Clone_Impl);
    Install(0x00A74C20, &CTaskComplexSeekCover::GetTaskType_Impl);
    Install(0x00CB5B00, &CTaskComplexSeekCover::MakeAbortable_Impl);
    Install(0x00CB78F0, &CTaskComplexSeekCover::CreateNextSubTask_Impl);
    Install(0x00CB7B80, &CTaskComplexSeekCover::ControlSubTask_Impl);
    Install(0x00CB82F0, &CTaskComplexSeekCover::CreateWaitSubTask_Impl);

    Install(0x00CB8380, &CTaskComplexSeekCoverShooting::Clone_Impl);
    Install(0x00CB8330, &CTaskComplexSeekCoverShooting::CreateWaitSubTask_Impl);
    Install(0x00CB56A0, &CTaskComplexSeekCoverShooting::IsShootingAtTarget_Impl);

    Install(0x00A65ED0, &CTaskComplexSeekEntityAiming::ScalarDeletingDtor_Impl);
    Install(0x00A64A10, &CTaskComplexSeekEntityAiming::Clone_Impl);
    Install(0x00A63B10, &CTaskComplexSeekEntityAiming::GetTaskType_Impl);
    Install(0x00A64DF0, &CTaskComplexSeekEntityAiming::CreateNextSubTask_Impl);
    Install(0x00A64FA0, &CTaskComplexSeekEntityAiming::CreateFirstSubTask_Impl);
    Install(0x00A650F0, &CTaskComplexSeekEntityAiming::ControlSubTask_Impl);

    Install(0x00CB8710, &CTaskComplexSlideIntoCover::ScalarDeletingDtor_Impl);
    Install(0x00CB76D0, &CTaskComplexSlideIntoCover::Clone_Impl);
    Install(0x00CB5750, &CTaskComplexSlideIntoCover::GetTaskType_Impl);
    Install(0x00CB72B0, &CTaskComplexSlideIntoCover::ProcessMoveSignals_Impl);
    Install(0x00CB5770, &CTaskComplexSlideIntoCover::CreateNextSubTask_Impl);
    Install(0x00CB84D0, &CTaskComplexSlideIntoCover::CreateFirstSubTask_Impl);
    Install(0x00CB6EA0, &CTaskComplexSlideIntoCover::ControlSubTask_Impl);

    // Simple Combat & Arrest Tasks
    Install(0x00CC83D0, &CTaskSimpleAimGun::ScalarDeletingDtor_Impl);
    Install(0x00CC80B0, &CTaskSimpleAimGun::Clone_Impl);
    Install(0x00CC7270, &CTaskSimpleAimGun::GetTaskType_Impl);
    Install(0x00CC8100, &CTaskSimpleAimGun::MakeAbortable_Impl);
    Install(0x00CC8140, &CTaskSimpleAimGun::ProcessPed_Impl);

    Install(0x00A9B7F0, &CTaskSimpleArrestPed::ScalarDeletingDtor_Impl);
    Install(0x00A99E50, &CTaskSimpleArrestPed::Clone_Impl);
    Install(0x00A96E10, &CTaskSimpleArrestPed::GetTaskType_Impl);
    Install(0x00A96E70, &CTaskSimpleArrestPed::MakeAbortable_Impl);
    Install(0x00ABC570, &CTaskSimpleArrestPed::GetAnimBlendData_Impl);
    Install(0x00A9A530, &CTaskSimpleArrestPed::ProcessPed_Impl);

    Install(0x00A8E240, &CTaskSimpleCombatRoll::ScalarDeletingDtor_Impl);
    Install(0x00A80830, &CTaskSimpleCombatRoll::Clone_Impl);
    Install(0x00A74BC0, &CTaskSimpleCombatRoll::GetTaskType_Impl);
    Install(0x00A787C0, &CTaskSimpleCombatRoll::MakeAbortable_Impl);
    Install(0x00A77AC0, &CTaskSimpleCombatRoll::ProcessPed_Impl);

    Install(0x00CCA940, &CTaskSimpleFireGun::ScalarDeletingDtor_Impl);
    Install(0x00CCA090, &CTaskSimpleFireGun::Clone_Impl);
    Install(0x00CC8480, &CTaskSimpleFireGun::GetTaskType_Impl);
    Install(0x00CC8950, &CTaskSimpleFireGun::MakeAbortable_Impl);
    Install(0x00CCAA30, &CTaskSimpleFireGun::ProcessPed_Impl);
    Install(0x00CCA0E0, &CTaskSimpleFireGun::ProcessPedPostPhysics_Impl);

    Install(0x00895E40, &CTaskSimpleMeleeActionResult::ScalarDeletingDtor_Impl);
    Install(0x00894E80, &CTaskSimpleMeleeActionResult::Clone_Impl);
    Install(0x004D6D60, &CTaskSimpleMeleeActionResult::GetTaskType_Impl);
    Install(0x00892500, &CTaskSimpleMeleeActionResult::MakeAbortable_Impl);
    Install(0x00894EE0, &CTaskSimpleMeleeActionResult::ProcessPed_Impl);
    Install(0x00896990, &CTaskSimpleMeleeActionResult::ProcessPedPostPhysics_Impl);

    Install(0x00A91220, &CTaskSimplePlayAnimAndSlideIntoCover::ScalarDeletingDtor_Impl);
    Install(0x00A80870, &CTaskSimplePlayAnimAndSlideIntoCover::Clone_Impl);
    Install(0x00A78710, &CTaskSimplePlayAnimAndSlideIntoCover::GetTaskType_Impl);
    Install(0x00A7F230, &CTaskSimplePlayAnimAndSlideIntoCover::ProcessMoveSignals_Impl);
    Install(0x00A7EE30, &CTaskSimplePlayAnimAndSlideIntoCover::ProcessPed_Impl);

    Install(0x00A91250, &CTaskSimplePlayAnimAndSlideOutOfCover::ScalarDeletingDtor_Impl);
    Install(0x00A808B0, &CTaskSimplePlayAnimAndSlideOutOfCover::Clone_Impl);
    Install(0x00A787A0, &CTaskSimplePlayAnimAndSlideOutOfCover::GetTaskType_Impl);
    Install(0x00A7F3D0, &CTaskSimplePlayAnimAndSlideOutOfCover::ProcessMoveSignals_Impl);
    Install(0x00A787D0, &CTaskSimplePlayAnimAndSlideOutOfCover::ProcessPed_Impl);

    Install(0x00A904D0, &CTaskSimplePlayUpperCombatAnim::ScalarDeletingDtor_Impl);
    Install(0x00A807B0, &CTaskSimplePlayUpperCombatAnim::Clone_Impl);
    Install(0x00A774D0, &CTaskSimplePlayUpperCombatAnim::GetTaskType_Impl);
    Install(0x00A77940, &CTaskSimplePlayUpperCombatAnim::MakeAbortable_Impl);
    Install(0x00A775C0, &CTaskSimplePlayUpperCombatAnim::ProcessPed_Impl);

    Install(0x00CAD8C0, &CTaskSimplePlayerAimProjectile::ScalarDeletingDtor_Impl);
    Install(0x00CABEB0, &CTaskSimplePlayerAimProjectile::Clone_Impl);
    Install(0x004EAA60, &CTaskSimplePlayerAimProjectile::GetTaskType_Impl);
    Install(0x00CABC90, &CTaskSimplePlayerAimProjectile::MakeAbortable_Impl);
    Install(0x00C4E4D0, &CTaskSimplePlayerAimProjectile::GetAnimBlendData_Impl);
    Install(0x00CAC510, &CTaskSimplePlayerAimProjectile::ProcessPed_Impl);

    Install(0x00A9B9B0, &CTaskSimplePlayerBeArrested::ScalarDeletingDtor_Impl);
    Install(0x00A99E80, &CTaskSimplePlayerBeArrested::Clone_Impl);
    Install(0x00A97B10, &CTaskSimplePlayerBeArrested::GetTaskType_Impl);
    Install(0x00A97E70, &CTaskSimplePlayerBeArrested::MakeAbortable_Impl);
    Install(0x00A97B50, &CTaskSimplePlayerBeArrested::ProcessPed_Impl);

    Install(0x00CCB340, &CTaskSimpleReloadGun::ScalarDeletingDtor_Impl);
    Install(0x00CCB300, &CTaskSimpleReloadGun::Clone_Impl);
    Install(0x00CCADA0, &CTaskSimpleReloadGun::GetTaskType_Impl);
    Install(0x00CCADF0, &CTaskSimpleReloadGun::MakeAbortable_Impl);
    Install(0x00CCB130, &CTaskSimpleReloadGun::ProcessPed_Impl);

    Install(0x00B8EB10, &CTaskSimpleSetCharCombatDecisionMaker::ScalarDeletingDtor_Impl);
    Install(0x00B86790, &CTaskSimpleSetCharCombatDecisionMaker::Clone_Impl);
    Install(0x004D0910, &CTaskSimpleSetCharCombatDecisionMaker::GetTaskType_Impl);
    Install(0x009AE3C0, &CTaskSimpleSetCharCombatDecisionMaker::MakeAbortable_Impl);
    Install(0x00A1F1A0, &CTaskSimpleSetCharCombatDecisionMaker::ProcessPed_Impl);

    Install(0x00B86670, &CTaskSimpleSetCharIgnoreWeaponRangeFlag::Clone_Impl);
    Install(0x00B83E20, &CTaskSimpleSetCharIgnoreWeaponRangeFlag::GetTaskType_Impl);
    Install(0x00B83E30, &CTaskSimpleSetCharIgnoreWeaponRangeFlag::MakeAbortable_Impl);
    Install(0x00A96DA0, &CTaskSimpleSetCharIgnoreWeaponRangeFlag::ProcessPed_Impl);

    Install(0x00CAD8F0, &CTaskSimpleThrowProjectile::ScalarDeletingDtor_Impl);
    Install(0x00CABED0, &CTaskSimpleThrowProjectile::Clone_Impl);
    Install(0x00CAB7A0, &CTaskSimpleThrowProjectile::GetTaskType_Impl);
    Install(0x00CABD80, &CTaskSimpleThrowProjectile::MakeAbortable_Impl);
    Install(0x00CACCE0, &CTaskSimpleThrowProjectile::ProcessPed_Impl);

    Install(0x00B8EAE0, &CTaskSimpleTogglePedThreatScanner::ScalarDeletingDtor_Impl);
    Install(0x00B866F0, &CTaskSimpleTogglePedThreatScanner::Clone_Impl);
    Install(0x00B83E80, &CTaskSimpleTogglePedThreatScanner::GetTaskType_Impl);
    Install(0x00A6DD70, &CTaskSimpleTogglePedThreatScanner::MakeAbortable_Impl);
    Install(0x00A1E9D0, &CTaskSimpleTogglePedThreatScanner::ProcessPed_Impl);
}
