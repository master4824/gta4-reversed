#include "StdInc.h"
#include "Game/Events.h"
#include "Core/Hook.h"

#include <cmath>
#include <cstring>

EventResolvedSymbols g_EvSym = {};

namespace {

inline uintptr_t ResolveRel32Call(uintptr_t idaCallSite) {
    uintptr_t addr = Core::Rebase(idaCallSite);
    int32_t rel = *reinterpret_cast<const int32_t*>(addr + 1);
    return (addr + 5) + static_cast<uintptr_t>(static_cast<intptr_t>(rel));
}

template <typename Ret, typename... Args>
inline Ret CallAbsMethod(uintptr_t runtimeAddr, void* self, Args... args) {
    using Fn = Ret(__thiscall*)(void*, Args...);
    return reinterpret_cast<Fn>(runtimeAddr)(self, args...);
}

template <typename Ret, typename... Args>
inline Ret CallAbsCdecl(uintptr_t runtimeAddr, Args... args) {
    using Fn = Ret(__cdecl*)(Args...);
    return reinterpret_cast<Fn>(runtimeAddr)(args...);
}

template <typename Ret, typename... Args>
inline Ret CallVSlot(void* obj, size_t slotIndex, Args... args) {
    uintptr_t* vt = *reinterpret_cast<uintptr_t**>(obj);
    using Fn = Ret(__thiscall*)(void*, Args...);
    return reinterpret_cast<Fn>(vt[slotIndex])(obj, args...);
}

// LTCG __usercall bool<al>(void* netObj<eax/ecx>) at 0x0049F3F0
static __declspec(noinline) bool Call_49F3F0(void* netObj) {
    uintptr_t fn = Core::Rebase(0x0049F3F0);
    bool res;
    __asm {
        mov eax, netObj
        mov ecx, eax
        call fn
        mov res, al
    }
    return res;
}

// MSVC SSE2 libm helper at 0x00D112E3: double<xmm0>(double<xmm0>)
static __declspec(noinline) double Call_D112E3(double x) {
    uintptr_t fn = Core::Rebase(0x00D112E3);
    double res;
    __asm {
        movsd xmm0, x
        call fn
        movsd res, xmm0
    }
    return res;
}

// 0x00447980 called in CEventAttractor::AffectsPed with ecx=entity, eax=randVal
static __declspec(noinline) void Call_447980(void* entity, int32_t randVal) {
    uintptr_t fn = Core::Rebase(0x00447980);
    __asm {
        mov ecx, entity
        mov eax, randVal
        call fn
    }
}

inline void* PoolAlloc(uintptr_t idaPoolPtrAddr) {
    void* pool = *reinterpret_cast<void**>(Core::Rebase(idaPoolPtrAddr));
    return Core::Hook::CallMethod<void*>(0x00439CB0, pool);
}

inline void PoolFree(uintptr_t idaPoolPtrAddr, void* elem) {
    void* pool = *reinterpret_cast<void**>(Core::Rebase(idaPoolPtrAddr));
    Core::Hook::CallMethod<void>(0x00448300, pool, elem);
}

inline void RegisterRef(CEntity** ppRef) {
    if (*ppRef) {
        CallAbsMethod<void, CEntity**>(g_EvSym.Entity_RegisterReference, *ppRef, ppRef);
    }
}

inline void CleanUpRef(CEntity** ppRef) {
    if (*ppRef) {
        CallAbsMethod<void, CEntity**>(g_EvSym.Entity_CleanUpOldReference, *ppRef, ppRef);
    }
}

inline void CleanUpRefZero(CEntity** ppRef) {
    if (*ppRef) {
        CallAbsMethod<void, CEntity**>(g_EvSym.Entity_CleanUpOldReference, *ppRef, ppRef);
        *ppRef = nullptr;
    }
}

inline float ReadFloatAt(uintptr_t idaAddr) {
    return *reinterpret_cast<const float*>(Core::Rebase(idaAddr));
}

inline uint32_t ReadGameTimeMs() {
    return *reinterpret_cast<const uint32_t*>(Core::Rebase(0x011DDE74));
}

inline float ReadTimeStepSec() {
    return *reinterpret_cast<const float*>(Core::Rebase(0x011DDE7C));
}

} // namespace

void ResolveEventSymbols() {
    if (g_EvSym.initialized) return;

    g_EvSym.Entity_RegisterReference       = ResolveRel32Call(0x00496B1C);
    g_EvSym.Entity_CleanUpOldReference     = ResolveRel32Call(0x00496B55);
    g_EvSym.PlayerInfo_FindPlayerPed       = ResolveRel32Call(0x009185C9);
    g_EvSym.PlayerInfo_FindPlayerPedFast   = ResolveRel32Call(0x008F7ABC);
    g_EvSym.PedIntel_IsFriendlyWithPed     = ResolveRel32Call(0x00917EF6);
    g_EvSym.PedIntel_SetSub25CTarget       = ResolveRel32Call(0x0045BFE5);
    g_EvSym.PedIntel_IsPedThreatening      = ResolveRel32Call(0x0091794D);
    g_EvSym.PedIntel_IsTargetInViewCone    = ResolveRel32Call(0x00918A1F);
    g_EvSym.PedIntel_GetEvent2DEOrVehicle  = ResolveRel32Call(0x0091766C);
    g_EvSym.PedIntel_GetTask433            = ResolveRel32Call(0x00917902);
    g_EvSym.PedIntel_GetTask431            = ResolveRel32Call(0x00A6A811);
    g_EvSym.PedIntel_GetPrimaryTaskIf1016  = ResolveRel32Call(0x00A6A827);
    g_EvSym.PedIntel_FindTaskInAllSlots    = ResolveRel32Call(0x009187FD);
    g_EvSym.PedIntel_AdjustSub2C8          = ResolveRel32Call(0x00919D32);
    g_EvSym.PedIntel_HasAnyCombatTask      = ResolveRel32Call(0x0091ACC7);
    g_EvSym.PedIntel_ProcessCombatTask     = ResolveRel32Call(0x0091ACDF);
    g_EvSym.PedIntel_ComputeUnk9C2330      = ResolveRel32Call(0x00ABA8D8);
    g_EvSym.PedIntel_SetUnkF0F1            = ResolveRel32Call(0x00AA8280);
    g_EvSym.PedIntelSub10_IsPointInside    = ResolveRel32Call(0x0091A60B);
    g_EvSym.PedData_ArePedsInSameGroup     = ResolveRel32Call(0x00918793);
    g_EvSym.PedData_GetEntry3C             = ResolveRel32Call(0x00918EBD);
    g_EvSym.PedData_IsEntry3C              = ResolveRel32Call(0x009192E8);
    g_EvSym.PedDataSub8_HasMember          = ResolveRel32Call(0x0091CF01);
    g_EvSym.Ped_CallUnkA66ED0              = ResolveRel32Call(0x0045B16C);
    g_EvSym.Ped_IsSpecialPedType           = ResolveRel32Call(0x0045B9EB);
    g_EvSym.Ped_GetPedIntelligenceUnk08    = ResolveRel32Call(0x0045AF1D);
    g_EvSym.Ped_GetIntelligenceUnk3C       = ResolveRel32Call(0x0045C076);
    g_EvSym.Ped_SetRagdollUnkB90           = ResolveRel32Call(0x0045C088);
    g_EvSym.Ped_IsPerformingUnkAction      = ResolveRel32Call(0x009187E9);
    g_EvSym.Ped_GetBonePosition            = ResolveRel32Call(0x0091A9FB);
    g_EvSym.Ped_GetUnkE10                  = ResolveRel32Call(0x00A6A085);
    g_EvSym.Ped_SetUnkE10                  = ResolveRel32Call(0x00A6A0B9);
    g_EvSym.PedAudio_PlayBodyCollisionSounds = ResolveRel32Call(0x0045C7EE);
    g_EvSym.PedAudio_AudSpeechObj2_Ctor    = ResolveRel32Call(0x0045BA55);
    g_EvSym.Vehicle_GetPassenger           = ResolveRel32Call(0x0045B0F0);
    g_EvSym.Vehicle_IsPedDriver            = ResolveRel32Call(0x0045C261);
    g_EvSym.Vehicle_IsPedPassenger         = ResolveRel32Call(0x0091A66B);
    g_EvSym.Wanted_GetWantedLevel          = ResolveRel32Call(0x00A69754);
    g_EvSym.General_GetRandomFloat         = ResolveRel32Call(0x0045B90B);
    g_EvSym.General_GetRandomInt           = ResolveRel32Call(0x0045CA22);
    g_EvSym.General_Sqrt                   = ResolveRel32Call(0x0045CF09);

    g_EvSym.PedDamageResponse_VTable       = *reinterpret_cast<const uintptr_t*>(Core::Rebase(0x00AB9A2C));
    g_EvSym.RTTI_CTaskSimpleNM             = *reinterpret_cast<void* const*>(Core::Rebase(0x00AB9D99));
    g_EvSym.RTTI_CTask                     = *reinterpret_cast<void* const*>(Core::Rebase(0x00AB9D9E));
    g_EvSym.Float_String2                  = *reinterpret_cast<const float* const*>(Core::Rebase(0x0091A870));

    g_EvSym.initialized = true;
}

// =============================================================================
// CEventFactory (0x00916470, 0x00916480, 0x0091A550)
// =============================================================================

CEventFactory* CEventFactory::Ctor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventFactory));
    return this;
}

void CEventFactory::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventFactory));
}

CEventFactory* CEventFactory::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) {
        Core::Hook::Call<void, void*>(0x005B1C10, this);
    }
    return this;
}

// =============================================================================
// CEvent (0x00916490, 0x009164B0, 0x009164F0, 0x0091C760, 0x00496AD0)
// =============================================================================

CEvent* CEvent::Ctor() {
    m_vftable     = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEvent));
    m_nTimeActive = 0;
    m_bPersist    = 0;
    return this;
}

void CEvent::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEvent));
}

CEvent* CEvent::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) {
        PoolFree(0x0152F4B4, this);
    }
    return this;
}

void* CEvent::VCallDelete(uint8_t flags)       { return CallVSlot<void*, uint8_t>(this, 0, flags); }
int32_t CEvent::VGetEventType()                { return CallVSlot<int32_t>(this, 1); }
int32_t CEvent::VGetEventPriority()            { return CallVSlot<int32_t>(this, 2); }
int32_t CEvent::VGetLifeTime()                 { return CallVSlot<int32_t>(this, 3); }
CEvent* CEvent::VClone()                       { return CallVSlot<CEvent*>(this, 4); }
bool CEvent::VIsReadyForResponse(CPed* ped)    { return CallVSlot<bool, CPed*>(this, 5, ped); }
bool CEvent::VIsUrgent()                       { return CallVSlot<bool>(this, 6); }
bool CEvent::VAffectsPed(CPed* ped)            { return CallVSlot<bool, CPed*>(this, 8, ped); }
CPed* CEvent::VGetSourcePedIfPlayer()          { return CallVSlot<CPed*>(this, 10); }
void CEvent::VReportCriminalEvent(CPed* ped)   { CallVSlot<void, CPed*>(this, 11, ped); }
bool CEvent::VHasEditableResponse()            { return CallVSlot<bool>(this, 12); }
CEntity* CEvent::VGetSourceEntity()            { return CallVSlot<CEntity*>(this, 13); }
bool CEvent::VCanBeCombinedWith(CEvent* other) { return CallVSlot<bool, CEvent*>(this, 14, other); }
bool CEvent::VIsValid(CPed* ped)               { return CallVSlot<bool, CPed*>(this, 17, ped); }
bool CEvent::VIsMovementEvent()                { return CallVSlot<bool>(this, 19); }

bool CEvent::IsValid_Base(CPed* /*ped*/) {
    if (m_bPersist != 0) return true;
    int32_t lifeTime = VGetLifeTime();
    return m_nTimeActive <= lifeTime;
}

bool CEvent::TakesPriorityOver_Base(CEvent* other) {
    int32_t otherPrio = other->VGetEventPriority();
    int32_t myPrio    = VGetEventPriority();
    return myPrio >= otherPrio;
}

// =============================================================================
// CEventEditableResponse (0x00916A80, 0x00916AB0, 0x0091C790, 0x0045A950)
// =============================================================================

CEventEditableResponse* CEventEditableResponse::Ctor() {
    CEvent::Ctor();
    m_vftable             = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventEditableResponse));
    m_bAddToEventGroup    = 1;
    m_nTaskID             = 0xC8;
    m_nEventResponseIndex = -1;
    return this;
}

void CEventEditableResponse::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventEditableResponse));
    CEvent::Dtor();
}

CEventEditableResponse* CEventEditableResponse::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) {
        PoolFree(0x0152F4B4, this);
    }
    return this;
}

CEvent* CEventEditableResponse::Clone_Editable() {
    auto* clone = CallVSlot<CEventEditableResponse*>(this, 21);
    clone->m_nTaskID             = m_nTaskID;
    clone->m_nEventResponseIndex = m_nEventResponseIndex;
    clone->m_bAddToEventGroup    = m_bAddToEventGroup;
    return clone;
}

// =============================================================================
// CEventMeleeAction (0x00916C50..0x00916DF3, 0x0091A5B0, 0x0091B9D0, 0x0091C7C0)
// =============================================================================

CEventMeleeAction* CEventMeleeAction::Ctor(CEntity* attacker, CEntity* target, uint8_t bSilent) {
    CEventEditableResponse::Ctor();
    m_vftable   = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventMeleeAction));
    m_pAttacker = attacker;
    m_pTarget   = target;
    m_bSilent   = bSilent;
    RegisterRef(&m_pAttacker);
    RegisterRef(&m_pTarget);
    return this;
}

void CEventMeleeAction::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventMeleeAction));
    CleanUpRef(&m_pAttacker);
    CleanUpRef(&m_pTarget);
    CEventEditableResponse::Dtor();
}

CEventMeleeAction* CEventMeleeAction::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) {
        PoolFree(0x0152F4B4, this);
    }
    return this;
}

float CEventMeleeAction::GetLocalSoundLevel() {
    return m_bSilent ? 0.0f : ReadFloatAt(0x00D6AA04);
}

CPed* CEventMeleeAction::GetSourcePedIfPlayer() {
    if (EventInternal::IsPedEntity(m_pAttacker) && EventInternal::Field<uint8_t>(m_pAttacker, 0x219) != 0) {
        return reinterpret_cast<CPed*>(m_pAttacker);
    }
    return nullptr;
}

bool CEventMeleeAction::TakesPriorityOver(CEvent* other) {
    if (other->VGetEventType() == VGetEventType()) {
        bool myPlayer    = EventInternal::IsPedEntity(m_pAttacker) && EventInternal::Field<uint8_t>(m_pAttacker, 0x219) != 0;
        CEntity* oEnt    = EventInternal::Field<CEntity*>(other, 0x18);
        bool otherPlayer = EventInternal::IsPedEntity(oEnt) && EventInternal::Field<uint8_t>(oEnt, 0x219) != 0;
        if (!myPlayer || otherPlayer) return false;
        return VGetEventPriority() >= other->VGetEventPriority();
    }
    return VGetEventPriority() >= other->VGetEventPriority();
}

bool CEventMeleeAction::AffectsPed(CPed* ped) {
    if (!m_pAttacker) return false;

    bool bLeaderTarget = false;
    void* pedGroup = CallAbsMethod<void*>(g_EvSym.Ped_CallUnkA66ED0, ped);
    if (pedGroup) {
        void* groupData = EventInternal::Raw(pedGroup) + 8;
        void* leader = CallAbsMethod<void*>(g_EvSym.PedData_GetEntry3C, groupData);
        if (leader && leader == m_pTarget) {
            const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
                EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);
            void* leader2 = CallAbsMethod<void*>(g_EvSym.PedData_GetEntry3C, groupData);
            void* leaderIntel = EventInternal::Field<void*>(leader2, 0x224);
            if (CallAbsMethod<bool, const EvVec4*, int32_t>(
                    g_EvSym.PedIntelSub10_IsPointInside, EventInternal::Raw(leaderIntel) + 0x10, pedPos, 0)) {
                bLeaderTarget = true;
            }
        }
    }

    if (!bLeaderTarget) {
        if (EventInternal::IsPedEntity(m_pAttacker)) {
            if (CallAbsCdecl<bool, CPed*, CEntity*>(g_EvSym.PedData_ArePedsInSameGroup, ped, m_pAttacker)) {
                return false;
            }
        }
    }

    if (m_pTarget && m_pTarget != reinterpret_cast<CEntity*>(ped) && !bLeaderTarget) {
        return false;
    }

    if (EventInternal::Field<uint8_t>(ped, 0x26C) & 4) {
        void* veh = EventInternal::Field<void*>(ped, 0xB40);
        if (veh && CallAbsMethod<bool, CPed*>(g_EvSym.Vehicle_IsPedPassenger, veh, ped)) {
            if (EventInternal::Field<void*>(veh, 0xFA0) != nullptr) {
                if (!CallAbsMethod<void*>(g_EvSym.Ped_CallUnkA66ED0, ped)) {
                    return false;
                }
            }
        }
    }

    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    if (reinterpret_cast<CEntity*>(ped) == m_pAttacker) return false;
    if (EventInternal::Field<uint8_t>(ped, 0x219) != 0) return false;
    if (bLeaderTarget) return true;

    const EvVec4* atkPos = EventInternal::GetEntityPosPtr(m_pAttacker);
    const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
        EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);
    float dx = pedPos->x - atkPos->x;
    float dy = pedPos->y - atkPos->y;
    float dz = pedPos->z - atkPos->z;
    float distSq = dz * dz + dx * dx + dy * dy;
    float maxRange = ReadFloatAt(0x00F2738C);
    return distSq <= maxRange * maxRange;
}

CEvent* CEventMeleeAction::CloneEditable() {
    auto* mem = static_cast<CEventMeleeAction*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pAttacker, m_pTarget, m_bSilent);
}

// =============================================================================
// CEventGunShot (0x00916E00..0x009170C9, 0x0091A750, 0x0091BA00, 0x0091C7F0)
// =============================================================================

CEventGunShot* CEventGunShot::Ctor(CEntity* firingEntity, const EvVec4* startPos, const EvVec4* endPos,
                                   uint8_t bSilent, int32_t weaponType) {
    CEventEditableResponse::Ctor();
    m_vftable         = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventGunShot));
    m_pFiringEntity   = firingEntity;
    m_vStartPos.x     = startPos->x;
    m_vStartPos.y     = startPos->y;
    m_vStartPos.z     = startPos->z;
    m_vEndPos.x       = endPos->x;
    m_vEndPos.y       = endPos->y;
    m_vEndPos.z       = endPos->z;
    m_bSilent         = bSilent;
    m_bNeedsDelayInit = 1;
    m_bReady          = 0;
    m_bDelayExpired   = 0;
    m_fDelayTimer     = 0.0f;
    m_nWeaponType     = weaponType;
    *reinterpret_cast<uint32_t*>(Core::Rebase(0x0152F4B8)) = ReadGameTimeMs();
    RegisterRef(&m_pFiringEntity);
    return this;
}

void CEventGunShot::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventGunShot));
    CleanUpRef(&m_pFiringEntity);
    CEventEditableResponse::Dtor();
}

CEventGunShot* CEventGunShot::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) {
        PoolFree(0x0152F4B4, this);
    }
    return this;
}

float CEventGunShot::GetLocalSoundLevel() {
    return m_bSilent ? 0.0f : ReadFloatAt(0x00EBE768);
}

bool CEventGunShot::TakesPriorityOver(CEvent* other) {
    if (other->VGetEventType() == VGetEventType()) {
        bool myPlayer    = EventInternal::IsPedEntity(m_pFiringEntity) && EventInternal::Field<uint8_t>(m_pFiringEntity, 0x219) != 0;
        CEntity* oEnt    = EventInternal::Field<CEntity*>(other, 0x18);
        bool otherPlayer = EventInternal::IsPedEntity(oEnt) && EventInternal::Field<uint8_t>(oEnt, 0x219) != 0;
        if (!myPlayer || otherPlayer) return false;
        return VGetEventPriority() >= other->VGetEventPriority();
    }
    if (other->VGetEventType() == EVENT_GUN_AIMED_AT) return true;
    return VGetEventPriority() >= other->VGetEventPriority();
}

bool CEventGunShot::IsReadyForResponse(CPed* ped) {
    void* intel = EventInternal::Field<void*>(ped, 0x224);
    if (EventInternal::Field<void*>(intel, 0x44) != nullptr ||
        EventInternal::Field<void*>(intel, 0x48) != nullptr ||
        EventInternal::Field<void*>(intel, 0x4C) != nullptr) {
        m_bReady        = 1;
        m_bDelayExpired = 0;
        return true;
    }
    if (m_bReady != 0) return true;
    if (m_bNeedsDelayInit != 0) {
        float maxDelay = ReadFloatAt(0x00F27394);
        int32_t r = Core::Hook::Call<int32_t>(0x00D0D21A);
        m_fDelayTimer     = static_cast<float>(r) * ReadFloatAt(0x00EBE17C) * maxDelay;
        m_bNeedsDelayInit = 0;
    }
    m_fDelayTimer -= ReadTimeStepSec();
    bool ready = (m_fDelayTimer <= 0.0f);
    m_bReady = ready ? 1 : 0;
    if (ready && m_bDelayExpired == 0) {
        m_nTimeActive   = 0;
        m_bDelayExpired = 1;
    }
    return ready;
}

bool CEventGunShot::IsValid(CPed* ped) {
    if (m_bReady != 0 && m_bDelayExpired == 0) {
        return CEvent::IsValid_Base(ped);
    }
    return true;
}

bool CEventGunShot::CanBeCombinedWith(CEvent* other) {
    if (other->VGetEventType() == EVENT_GUN_SHOT &&
        EventInternal::Field<CEntity*>(other, 0x18) == m_pFiringEntity) {
        return true;
    }
    return false;
}

bool CEventGunShot::AffectsPed(CPed* ped) {
    if (!m_pFiringEntity) return false;
    if (EventInternal::IsPedEntity(m_pFiringEntity)) {
        if (CallAbsCdecl<bool, CPed*, CEntity*>(g_EvSym.PedData_ArePedsInSameGroup, ped, m_pFiringEntity)) {
            return false;
        }
        if (m_pFiringEntity == reinterpret_cast<CEntity*>(ped)) return false;
        void* intel = EventInternal::Field<void*>(ped, 0x224);
        if (CallAbsMethod<bool, CEntity*>(g_EvSym.PedIntel_IsFriendlyWithPed, intel, m_pFiringEntity)) {
            return false;
        }
    }

    if (m_nWeaponType == 0x24 && EventInternal::Field<uint8_t>(ped, 0xA70) == 1 && m_bSilent != 0) {
        return false;
    }
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    if (reinterpret_cast<CEntity*>(ped) == m_pFiringEntity) return false;
    if (EventInternal::Field<uint8_t>(ped, 0x219) != 0) return false;

    void* intel = EventInternal::Field<void*>(ped, 0x224);
    auto* evtGroup = reinterpret_cast<CEventGroupLayout*>(EventInternal::Raw(intel) + 0x84);
    if (evtGroup->HasSimilarEvent(this)) return false;

    const EvVec4* firePos = EventInternal::GetEntityPosPtr(m_pFiringEntity);
    const EvVec4* pedPos  = reinterpret_cast<const EvVec4*>(
        EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);
    float dx = pedPos->x - firePos->x;
    float dy = pedPos->y - firePos->y;
    float dz = pedPos->z - firePos->z;
    float distSq = dz * dz + dy * dy + dx * dx;

    float range = ReadFloatAt(0x00F27390);
    if (range <= *g_EvSym.Float_String2 || EventInternal::Field<uint8_t>(ped, 0xA70) != 2) {
        if (EventInternal::Field<uint8_t>(ped, 0xA70) == 2) {
            range = Core::Hook::CallMethod<float>(0x0089BEA0, intel);
        } else {
            range = ReadFloatAt(0x00D582B0);
        }
    }
    if (distSq > range * range) return false;

    if (m_bSilent == 0) return true;

    void* pedMat = EventInternal::Field<void*>(ped, 0x20);
    float vx = m_vStartPos.x - EventInternal::Field<float>(pedMat, 0x30);
    float vy = m_vStartPos.y - EventInternal::Field<float>(pedMat, 0x34);
    float vz = m_vStartPos.z - EventInternal::Field<float>(pedMat, 0x38);
    float dot = EventInternal::Field<float>(pedMat, 0x10) * vx
              + EventInternal::Field<float>(pedMat, 0x14) * vy
              + EventInternal::Field<float>(pedMat, 0x18) * vz;
    if (dot <= 0.0f) return false;

    alignas(16) void* excludeList[0x48];
    int32_t excludeCount = 0;

    if ((EventInternal::Field<uint8_t>(ped, 0x26C) & 4) && EventInternal::Field<void*>(ped, 0xB40)) {
        void* veh = EventInternal::Field<void*>(ped, 0xB40);
        CallVSlot<void, void**, int32_t*, int32_t, void*>(veh, 0xB8 / 4, excludeList, &excludeCount, 0x48, veh);
    } else {
        CallVSlot<void, void**, int32_t*, int32_t, void*>(ped, 0xB8 / 4, excludeList, &excludeCount, 0x48, ped);
    }

    if (EventInternal::IsPedEntity(m_pFiringEntity) &&
        (EventInternal::Field<uint8_t>(m_pFiringEntity, 0x26C) & 4) &&
        EventInternal::Field<void*>(m_pFiringEntity, 0xB40)) {
        void* veh = EventInternal::Field<void*>(m_pFiringEntity, 0xB40);
        CallVSlot<void, void**, int32_t*, int32_t, void*>(veh, 0xB8 / 4, excludeList, &excludeCount, 0x48, veh);
    } else {
        CallVSlot<void, void**, int32_t*, int32_t, void*>(
            m_pFiringEntity, 0xB8 / 4, excludeList, &excludeCount, 0x48, m_pFiringEntity);
    }

    alignas(16) EvVec4 eyePos{};
    if (EventInternal::Field<uint8_t>(ped, 0x29F) & 1) {
        CallAbsMethod<void, EvVec4*, int32_t>(g_EvSym.Ped_GetBonePosition, ped, &eyePos, 0x4B5);
    } else {
        eyePos = *pedPos;
    }

    alignas(16) uint8_t probeRes[0x60];
    Core::Hook::CallMethod<void>(0x00425360, probeRes);
    int32_t hit = Core::Hook::Call<int32_t, const EvVec4*, const EvVec4*, void**, void*, int32_t, int32_t, int32_t, int32_t, int32_t>(0x00996D80, m_vStartPos.AsVec4(), &eyePos, excludeList, probeRes, 0xAE, 1, excludeCount, 0, 0);
    return hit == 0;
}

CEvent* CEventGunShot::CloneEditable() {
    auto* mem = static_cast<CEventGunShot*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pFiringEntity, m_vStartPos.AsVec4(), m_vEndPos.AsVec4(), m_bSilent, m_nWeaponType);
}

// =============================================================================
// CEventGunShotWhizzedBy & CEventGunShotBulletImpact
// =============================================================================

CEventGunShotWhizzedBy* CEventGunShotWhizzedBy::Ctor(CEntity* firingEntity, const EvVec4* startPos,
                                                     const EvVec4* endPos, uint8_t bSilent, int32_t weaponType) {
    CEventGunShot::Ctor(firingEntity, startPos, endPos, bSilent, weaponType);
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventGunShotWhizzedBy));
    return this;
}

void CEventGunShotWhizzedBy::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventGunShotWhizzedBy));
    CEventGunShot::Dtor();
}

CEventGunShotWhizzedBy* CEventGunShotWhizzedBy::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

int32_t CEventGunShotWhizzedBy::GetEventType() {
    return EVENT_GUN_SHOT_WHIZZED_BY;
}

bool CEventGunShotWhizzedBy::CanBeCombinedWith(CEvent* other) {
    int32_t t = other->VGetEventType();
    if ((t == EVENT_GUN_SHOT_BULLET_IMPACT || t == EVENT_GUN_SHOT_WHIZZED_BY) &&
        EventInternal::Field<CEntity*>(other, 0x18) == m_pFiringEntity) {
        return true;
    }
    return false;
}

bool CEventGunShotWhizzedBy::AffectsPed(CPed* ped) {
    if (EventInternal::Field<uint8_t>(ped, 0x219) != 0) return false;
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    if (m_nWeaponType == 0x24 && EventInternal::Field<uint8_t>(ped, 0xA70) == 1 && m_bSilent != 0) {
        return false;
    }

    if (EventInternal::IsPedEntity(m_pFiringEntity)) {
        if (CallAbsCdecl<bool, CPed*, CEntity*>(g_EvSym.PedData_ArePedsInSameGroup, ped, m_pFiringEntity)) {
            return false;
        }
        if (m_pFiringEntity == reinterpret_cast<CEntity*>(ped)) return false;
        void* intel = EventInternal::Field<void*>(ped, 0x224);
        if (CallAbsMethod<bool, CEntity*>(g_EvSym.PedIntel_IsFriendlyWithPed, intel, m_pFiringEntity)) {
            return false;
        }
    }

    void* intel = EventInternal::Field<void*>(ped, 0x224);
    auto* evtGroup = reinterpret_cast<CEventGroupLayout*>(EventInternal::Raw(intel) + 0x84);
    if (evtGroup->HasSimilarEvent(this)) return false;

    float dx = m_vEndPos.x - m_vStartPos.x;
    float dy = m_vEndPos.y - m_vStartPos.y;
    float dz = m_vEndPos.z - m_vStartPos.z;
    float lenSq = dy * dy + dz * dz + dx * dx;
    float invLen = (lenSq == 0.0f) ? 0.0f : (ReadFloatAt(0x00D50398) / std::sqrt(lenSq));

    float dirX = dx * invLen;
    float dirY = dy * invLen;
    float dirZ = dz * invLen;

    void* pedMat = EventInternal::Field<void*>(ped, 0x20);
    float px = EventInternal::Field<float>(pedMat, 0x30) - m_vStartPos.x;
    float py = EventInternal::Field<float>(pedMat, 0x34) - m_vStartPos.y;
    float pz = EventInternal::Field<float>(pedMat, 0x38) - m_vStartPos.z;

    float proj = dirY * py + dirZ * pz + dirX * px;
    bool bHit = false;
    if (proj > 0.0f) {
        float closestX = m_vStartPos.x + dirX * proj;
        float closestY = m_vStartPos.y + dirY * proj;
        float rx = EventInternal::Field<float>(pedMat, 0x30) - closestX;
        float ry = EventInternal::Field<float>(pedMat, 0x34) - closestY;
        float whizzDist = ReadFloatAt(0x00F27398);
        if (ry * ry + rx * rx < whizzDist * whizzDist) {
            bHit = true;
        }
    }

    if (m_bAddToEventGroup != 0 && bHit && EventInternal::IsPedEntity(m_pFiringEntity)) {
        float scale = ReadFloatAt(0x00D81C8C) * ReadFloatAt(0x00DCE03C);
        CallAbsMethod<void, float>(g_EvSym.PedIntel_AdjustSub2C8, intel, scale);
    }
    return bHit;
}

CEvent* CEventGunShotWhizzedBy::CloneEditable() {
    auto* mem = static_cast<CEventGunShotWhizzedBy*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pFiringEntity, m_vStartPos.AsVec4(), m_vEndPos.AsVec4(), m_bSilent, m_nWeaponType);
}

CEventGunShotBulletImpact* CEventGunShotBulletImpact::Ctor(CEntity* firingEntity, const EvVec4* startPos,
                                                           const EvVec4* endPos, uint8_t bSilent, int32_t weaponType) {
    CEventGunShotWhizzedBy::Ctor(firingEntity, startPos, endPos, bSilent, weaponType);
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventGunShotBulletImpact));
    return this;
}

void CEventGunShotBulletImpact::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventGunShotBulletImpact));
    CEventGunShotWhizzedBy::Dtor();
}

CEventGunShotBulletImpact* CEventGunShotBulletImpact::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventGunShotBulletImpact::AffectsPed(CPed* ped) {
    if (EventInternal::Field<uint8_t>(ped, 0x219) != 0) return false;
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;

    void* intel = EventInternal::Field<void*>(ped, 0x224);
    auto* evtGroup = reinterpret_cast<CEventGroupLayout*>(EventInternal::Raw(intel) + 0x84);
    if (evtGroup->HasSimilarEvent(this)) return false;

    if (EventInternal::IsPedEntity(m_pFiringEntity)) {
        if (CallAbsCdecl<bool, CPed*, CEntity*>(g_EvSym.PedData_ArePedsInSameGroup, ped, m_pFiringEntity)) {
            return false;
        }
        if (m_pFiringEntity == reinterpret_cast<CEntity*>(ped)) return false;
        if (CallAbsMethod<bool, CEntity*>(g_EvSym.PedIntel_IsFriendlyWithPed, intel, m_pFiringEntity)) {
            return false;
        }
    }

    const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
        EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);
    float dx = m_vEndPos.x - pedPos->x;
    float dy = m_vEndPos.y - pedPos->y;
    float dz = m_vEndPos.z - pedPos->z;
    float maxRange = ReadFloatAt(0x00F2739C);
    if (dy * dy + dz * dz + dx * dx >= maxRange * maxRange) return false;

    if (m_bAddToEventGroup != 0 && EventInternal::IsPedEntity(m_pFiringEntity)) {
        float scale = ReadFloatAt(0x00D81C88) * ReadFloatAt(0x00DCE03C);
        CallAbsMethod<void, float>(g_EvSym.PedIntel_AdjustSub2C8, intel, scale);
    }
    return true;
}

CEvent* CEventGunShotBulletImpact::CloneEditable() {
    auto* mem = static_cast<CEventGunShotBulletImpact*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pFiringEntity, m_vStartPos.AsVec4(), m_vEndPos.AsVec4(), m_bSilent, m_nWeaponType);
}

// =============================================================================
// CEventShocking (0x009170D0..0x00917190, 0x009172A0, 0x0091BA40, 0x0091C820)
// =============================================================================

CEventShocking* CEventShocking::Ctor(const void* srcShockingData, uint8_t bFlag) {
    CEvent::Ctor();
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventShocking));
    m_bFlag   = bFlag;
    Core::Hook::CallMethod<void>(0x00985C10, m_shockingSub10);
    Core::Hook::CallMethod<void>(0x00985FC0, m_shockingSub10, srcShockingData);
    return this;
}

void CEventShocking::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventShocking));
    Core::Hook::CallMethod<void>(0x00985C40, m_shockingSub10);
    CEvent::Dtor();
}

CEventShocking* CEventShocking::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventShocking::AffectsPed(CPed* ped) {
    if (EventInternal::Field<uint8_t>(ped, 0x211) != 0) return false;
    if (m_bHasEntity != 0) {
        return m_pShockingEntity != nullptr;
    }
    if (m_pShockingEntity != nullptr) return false;
    float lenSq = m_vPos[0] * m_vPos[0] + m_vPos[1] * m_vPos[1] + m_vPos[2] * m_vPos[2];
    return lenSq > ReadFloatAt(0x00DCE034);
}

bool CEventShocking::TakesPriorityOver(CEvent* other) {
    if (other->VGetEventType() == EVENT_STATIC_COUNT_REACHED_MAX) return false;
    return VGetEventPriority() >= other->VGetEventPriority();
}

CEvent* CEventShocking::Clone() {
    auto* mem = static_cast<CEventShocking*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_shockingSub10, m_bFlag);
}

// =============================================================================
// CEventRanOverPed (0x009171A0..0x00917292, 0x0091BA70, 0x0091C850)
// =============================================================================

CEventRanOverPed* CEventRanOverPed::Ctor(CEntity* vehicle, CEntity* ped, float fDamage) {
    CEvent::Ctor();
    m_vftable   = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventRanOverPed));
    m_pVehicle  = vehicle;
    m_pPed      = ped;
    m_nPriority = 0x16;
    m_fDamage   = fDamage;
    RegisterRef(&m_pVehicle);
    RegisterRef(&m_pPed);
    return this;
}

int32_t CEventRanOverPed::GetEventType() {
    return EVENT_RAN_OVER_PED;
}

void CEventRanOverPed::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventRanOverPed));
    CleanUpRef(&m_pVehicle);
    CleanUpRef(&m_pPed);
    CEvent::Dtor();
}

CEventRanOverPed* CEventRanOverPed::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventRanOverPed::AffectsPed(CPed* ped) {
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    if (CallVSlot<bool>(ped, 0x128 / 4)) return false;
    if (EventInternal::Field<uint8_t>(ped, 0xA70) == 2) return false;
    return (EventInternal::Field<uint8_t>(ped, 0x26C) & 4) != 0;
}

CEvent* CEventRanOverPed::Clone() {
    auto* mem = static_cast<CEventRanOverPed*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pVehicle, m_pPed, m_fDamage);
}

// =============================================================================
// CEventVehicleCollision (0x009172E0..0x009177A0, 0x0091BAA0, 0x0091C880)
// =============================================================================

CEventVehicleCollision* CEventVehicleCollision::Ctor(CEntity* vehicle, const EvVec4* impactNormal,
                                                     const EvVec4* impactPos, float damageIntensity,
                                                     int16_t pieceType, int8_t moveState, int16_t collisionType) {
    CEvent::Ctor();
    m_vftable            = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventVehicleCollision));
    m_nPieceType         = pieceType;
    m_nCollisionType     = collisionType;
    m_fDamageIntensity   = damageIntensity;
    m_pVehicle           = vehicle;
    m_vImpactNormal.x    = impactNormal->x;
    m_vImpactNormal.y    = impactNormal->y;
    m_vImpactNormal.z    = impactNormal->z;
    m_vImpactPos.x       = impactPos->x;
    m_vImpactPos.y       = impactPos->y;
    m_vImpactPos.z       = impactPos->z;
    m_nMoveState         = moveState;
    m_bEvadeFlag41       = 0;
    m_bIgnoreNormalCheck = 0;
    RegisterRef(&m_pVehicle);
    return this;
}

void CEventVehicleCollision::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventVehicleCollision));
    CleanUpRef(&m_pVehicle);
    CEvent::Dtor();
}

CEventVehicleCollision* CEventVehicleCollision::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

int32_t CEventVehicleCollision::GetEventType() {
    return EVENT_VEHICLE_COLLISION;
}

bool CEventVehicleCollision::TakesPriorityOver(CEvent* other) {
    return other->VGetEventType() != EVENT_STATIC_COUNT_REACHED_MAX;
}

bool CEventVehicleCollision::AffectsPed(CPed* ped) {
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    if (m_nCollisionType != 0) return true;
    if (!m_pVehicle) return false;
    if (EventInternal::Field<uint8_t>(ped, 0x26C) & 4) return false;
    if (EventInternal::Field<int32_t>(m_pVehicle, 0x1350) == 2) return false;

    if (m_bIgnoreNormalCheck == 0) {
        alignas(16) EvVec4 moveDir{};
        void* pA90 = EventInternal::Field<void*>(ped, 0xA90);
        Core::Hook::CallMethod<void>(0x00BC9B40, pA90, &moveDir);
        float dot = m_vImpactNormal.y * moveDir.y + m_vImpactNormal.z * moveDir.z + m_vImpactNormal.x * moveDir.x;
        if (dot > ReadFloatAt(0x00EBE220)) return false;
    }

    void* intel = EventInternal::Field<void*>(ped, 0x224);
    void* taskMgr = EventInternal::Raw(intel) + 0x44;
    if (Core::Hook::CallMethod<void*>(0x00426850, taskMgr, 0x41E)) {
        void* coverPt = EventInternal::Field<void*>(ped, 0xD78);
        if (coverPt && EventInternal::Field<CEntity*>(coverPt, 0x10) == m_pVehicle) {
            return false;
        }
    }

    void* doorPtr = Core::Hook::Call<void*, CEntity*, uint32_t>(0x00AA7260, m_pVehicle, static_cast<uint16_t>(m_nPieceType));
    void* activeTask = Core::Hook::CallMethod<void*>(0x009E5730, taskMgr);
    if (activeTask && CallVSlot<bool>(activeTask, 0x24 / 4) && CallVSlot<bool>(activeTask, 0x28 / 4)) {
        void* moveTask = CallVSlot<void*>(activeTask, 0x30 / 4);
        if (CallVSlot<bool>(moveTask, 0x18 / 4)) {
            alignas(16) EvVec4 targetPos{};
            CallVSlot<void, EvVec4*>(moveTask, 0x1C / 4, &targetPos);
            const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
                EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);

            if (doorPtr && Core::Hook::Call<bool, CEntity*, void*, const EvVec4*, const EvVec4*>(0x00AA76D0, m_pVehicle, doorPtr, pedPos, &targetPos)) {
                void* t320 = Core::Hook::CallMethod<void*>(0x00426850, taskMgr, 0x320);
                if (!t320) return false;
                if (EventInternal::Field<CEntity*>(t320, 0x14) != m_pVehicle) return false;
                int32_t t70 = EventInternal::Field<int32_t>(t320, 0x70);
                int32_t doorId = *reinterpret_cast<int32_t*>(doorPtr);
                if (t70 == 5) {
                    if (doorId != 6) return false;
                } else if (t70 == 7) {
                    if (doorId != 8) return false;
                } else {
                    return false;
                }
                float dx = EventInternal::Field<float>(t320, 0x60) - pedPos->x;
                float dy = EventInternal::Field<float>(t320, 0x64) - pedPos->y;
                float dist = std::sqrt(dy * dy + dx * dx);
                if (dist < EventInternal::Field<float>(t320, 0x20) * ReadFloatAt(0x00DCB2A4)) {
                    EventInternal::Field<uint8_t>(t320, 0x78) = 1;
                }
                return false;
            }

            alignas(16) EvVec4 heliPts[2]{};
            int32_t numHeliPts = 0;
            if (EventInternal::Field<int32_t>(m_pVehicle, 0x1354) == 4) {
                numHeliPts = Core::Hook::Call<int32_t, CEntity*, EvVec4*, int32_t>(0x00AA7400, m_pVehicle, heliPts, -1);
            }
            alignas(16) uint8_t box[0x80];
            Core::Hook::CallMethod<void>(0x008ECD30, box, m_pVehicle, pedPos->z, ReadFloatAt(0x00D6D870),
                0, 0, numHeliPts, heliPts, 0, 0);
            int32_t sidePed    = Core::Hook::CallMethod<int32_t>(0x008E7B20, box, pedPos);
            int32_t sideTarget = Core::Hook::CallMethod<int32_t>(0x008E7B20, box, &targetPos);
            if (sidePed == sideTarget) {
                if (!doorPtr) return false;
                if (Core::Hook::CallMethod<bool>(0x004483B0, doorPtr)) return false;
            }
        }
    }

    CEntity* evVeh = CallAbsMethod<CEntity*>(g_EvSym.PedIntel_GetEvent2DEOrVehicle, intel);
    if (evVeh && evVeh == m_pVehicle && !doorPtr) return false;

    if (*reinterpret_cast<const uint8_t*>(Core::Rebase(0x0152F760)) != 0) {
        void* t320 = Core::Hook::CallMethod<void*>(0x00426850, taskMgr, 0x320);
        if (t320 && EventInternal::Field<CEntity*>(t320, 0x14) == m_pVehicle) {
            void* subTask = EventInternal::Field<void*>(t320, 8);
            if (subTask && CallVSlot<int32_t>(subTask, 0x0C / 4) == 0x11D) {
                int32_t st = Core::Hook::CallMethod<int32_t>(0x004486A0, subTask);
                if (st == 0x389 || st == 0x387 || st == 0x384) return false;
            }
        }
    }

    void* t438 = Core::Hook::CallMethod<void*>(0x00438B00, intel);
    if (t438 && CallVSlot<int32_t>(t438, 0x0C / 4) == 0x1F9 &&
        EventInternal::Field<CEntity*>(t438, 0x14) == m_pVehicle) {
        return false;
    }

    void* t205 = Core::Hook::CallMethod<void*>(0x00426850, taskMgr, 0x205);
    if (t205 && EventInternal::Field<CEntity*>(t205, 0x70) == m_pVehicle) {
        bool bOpenDoor = doorPtr && !Core::Hook::CallMethod<bool>(0x004483B0, doorPtr);
        if (!bOpenDoor) return false;
        if (((EventInternal::Field<uint32_t>(t205, 0x9C) >> 3) & 1) &&
            EventInternal::Field<int32_t>(t205, 0x8C) == *reinterpret_cast<int32_t*>(doorPtr)) {
            return false;
        }
    }
    return true;
}

CEvent* CEventVehicleCollision::Clone() {
    auto* mem = static_cast<CEventVehicleCollision*>(PoolAlloc(0x0152F4B4));
    CEventVehicleCollision* clone = nullptr;
    if (mem) {
        clone = mem->Ctor(m_pVehicle, m_vImpactNormal.AsVec4(), m_vImpactPos.AsVec4(),
                          m_fDamageIntensity, static_cast<uint16_t>(m_nPieceType), m_nMoveState, 0);
    }
    if (clone) {
        if (m_bIgnoreNormalCheck != 0) clone->m_bIgnoreNormalCheck = 1;
        clone->m_bEvadeFlag41 = m_bEvadeFlag41;
    }
    return clone;
}

// =============================================================================
// CEventPedCollisionWithPed (0x009177B0..0x009179CC, 0x00784530, 0x0091BAF0, 0x0091C8B0)
// =============================================================================

CEventPedCollisionWithPed* CEventPedCollisionWithPed::Ctor(int16_t pieceType, float damageIntensity,
                                                           CEntity* otherPed, const EvVec4* collisionNormal,
                                                           const EvVec4* collisionPos, int16_t moveState,
                                                           int16_t otherMoveState) {
    CEvent::Ctor();
    m_vftable            = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPedCollisionWithPed));
    m_nPieceType         = pieceType;
    m_fDamageIntensity   = damageIntensity;
    m_pOtherPed          = otherPed;
    m_vCollisionNormal.x = collisionNormal->x;
    m_vCollisionNormal.y = collisionNormal->y;
    m_vCollisionNormal.z = collisionNormal->z;
    m_vCollisionPos.x    = collisionPos->x;
    m_vCollisionPos.y    = collisionPos->y;
    m_vCollisionPos.z    = collisionPos->z;
    m_nMoveState         = moveState;
    m_nOtherMoveState    = otherMoveState;
    RegisterRef(&m_pOtherPed);
    return this;
}

void CEventPedCollisionWithPed::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPedCollisionWithPed));
    CleanUpRef(&m_pOtherPed);
    CEvent::Dtor();
}

CEventPedCollisionWithPed* CEventPedCollisionWithPed::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventPedCollisionWithPed::TakesPriorityOver(CEvent* other) {
    if (other->VIsMovementEvent()) return true;
    return VGetEventPriority() >= other->VGetEventPriority();
}

bool CEventPedCollisionWithPed::AffectsPedCore(CPed* ped) {
    void* intel    = EventInternal::Field<void*>(ped, 0x224);
    void* sub2E0   = EventInternal::Raw(intel) + 0x2E0;
    void* otherInt = EventInternal::Field<void*>(m_pOtherPed, 0x224);
    void* other2E0 = EventInternal::Raw(otherInt) + 0x2E0;

    if (Core::Hook::CallMethod<bool>(0x00426910, sub2E0, 0x4B2, 0) &&
        Core::Hook::CallMethod<bool>(0x00426910, other2E0, 0x4B2, 0)) {
        return false;
    }
    if (Core::Hook::CallMethod<bool>(0x00426910, sub2E0, 0x4B3, 0) &&
        Core::Hook::CallMethod<bool>(0x00426910, other2E0, 0x4B3, 0)) {
        return false;
    }
    return true;
}

bool CEventPedCollisionWithPed::AffectsPed(CPed* ped) {
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    if ((EventInternal::Field<uint8_t>(ped, 0x1E2) & 0x0F) >= 2) return false;
    if (!m_pOtherPed) return false;
    if (Core::Hook::CallMethod<bool>(0x00444410, m_pOtherPed)) return false;

    void* intel = EventInternal::Field<void*>(ped, 0x224);
    if (CallAbsMethod<void*>(g_EvSym.PedIntel_GetTask433, intel) != nullptr) return false;
    if (EventInternal::Field<uint8_t>(ped, 0x26C) & 4) return false;
    if (EventInternal::Field<uint8_t>(m_pOtherPed, 0x26C) & 4) return false;

    void* otherIntel = EventInternal::Field<void*>(m_pOtherPed, 0x224);
    if (EventInternal::Field<int32_t>(otherIntel, 0x264) > *reinterpret_cast<const int32_t*>(Core::Rebase(0x00D81C68))) {
        return false;
    }
    if (CallAbsMethod<bool, CEntity*, int32_t>(g_EvSym.PedIntel_IsPedThreatening, intel, m_pOtherPed, 1)) {
        return false;
    }
    if (m_nMoveState < 2) return false;

    void* pedMat = EventInternal::Field<void*>(ped, 0x20);
    float dot = EventInternal::Field<float>(pedMat, 0x10) * m_vCollisionNormal.x
              + EventInternal::Field<float>(pedMat, 0x14) * m_vCollisionNormal.y
              + EventInternal::Field<float>(pedMat, 0x18) * m_vCollisionNormal.z;
    if (dot > ReadFloatAt(0x00D50398)) return false;

    void* slot0 = Core::Hook::CallMethod<void*>(0x009E5720, EventInternal::Raw(intel) + 0x44, 0);
    if (slot0 && CallVSlot<int32_t>(slot0, 0x0C / 4) == 0x205 &&
        EventInternal::Field<CEntity*>(slot0, 0x70) == m_pOtherPed) {
        return false;
    }
    return true;
}

CEvent* CEventPedCollisionWithPed::Clone() {
    auto* mem = static_cast<CEventPedCollisionWithPed*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(static_cast<uint16_t>(m_nPieceType), m_fDamageIntensity, m_pOtherPed,
                     m_vCollisionNormal.AsVec4(), m_vCollisionPos.AsVec4(), m_nMoveState, m_nOtherMoveState);
}

// =============================================================================
// CEventObjectCollision (0x009179D0..0x00917D7F, 0x0091C660, 0x0091C8E0)
// =============================================================================

CEventObjectCollision* CEventObjectCollision::Ctor(int16_t pieceType, float damageIntensity, CEntity* obj,
                                                   const EvVec4* impactNormal, const EvVec4* impactPos,
                                                   int16_t moveState) {
    CEvent::Ctor();
    m_vftable          = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventObjectCollision));
    m_fDamageIntensity = damageIntensity;
    m_nPieceType       = pieceType;
    m_nMoveState       = moveState;
    m_pObject          = obj;
    m_vImpactNormal.x  = impactNormal->x;
    m_vImpactNormal.y  = impactNormal->y;
    m_vImpactNormal.z  = impactNormal->z;
    m_vImpactPos.x     = impactPos->x;
    m_vImpactPos.y     = impactPos->y;
    m_vImpactPos.z     = impactPos->z;
    m_bPushObject      = 0;
    RegisterRef(&m_pObject);
    return this;
}

void CEventObjectCollision::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventObjectCollision));
    CleanUpRef(&m_pObject);
    CEvent::Dtor();
}

CEventObjectCollision* CEventObjectCollision::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventObjectCollision::AffectsPed(CPed* ped) {
    if ((EventInternal::Field<uint8_t>(ped, 0x1E2) & 0x0F) >= 2) return false;
    if (!m_pObject) return false;
    if (EventInternal::Field<uint8_t>(m_pObject, 0x22A) == 4) return false;

    void* intel   = EventInternal::Field<void*>(ped, 0x224);
    void* taskMgr = EventInternal::Raw(intel) + 0x44;
    void* active  = Core::Hook::CallMethod<void*>(0x009E5730, taskMgr);
    if (*reinterpret_cast<const uint8_t*>(Core::Rebase(0x00F317E8)) == 0) return false;
    if (!active) return false;
    if (!CallVSlot<bool>(active, 0x28 / 4) && EventInternal::Field<uint8_t>(ped, 0x219) == 0) return false;

    void* slot0 = Core::Hook::CallMethod<void*>(0x009E5720, taskMgr, 0);
    if (slot0 && CallVSlot<int32_t>(slot0, 0x0C / 4) == 0x205) return false;

    void* t3AE = Core::Hook::CallMethod<void*>(0x00426850, taskMgr, 0x3AE);
    void* t3B5 = Core::Hook::CallMethod<void*>(0x00426850, taskMgr, 0x3B5);
    bool bInRestrictedState = ((EventInternal::Field<uint32_t>(ped, 0x29C) & 0x800u) != 0) || t3AE != nullptr || t3B5 != nullptr;

    bool bIsDoor = EventInternal::Field<uint8_t>(m_pObject, 0x22B) > 0;
    bool bFixed  = ((EventInternal::Field<uint32_t>(m_pObject, 0x24) >> 2) & 1) != 0;
    int16_t modelIdx = EventInternal::Field<int16_t>(m_pObject, 0x2E);
    void** modelPtrs = reinterpret_cast<void**>(Core::Rebase(0x015F73B0));
    void* modelInfo  = modelPtrs[modelIdx];
    bool bModelFlag  = ((EventInternal::Field<uint32_t>(modelInfo, 0x40) >> 19) & 1) != 0;

    void* moveTask = CallVSlot<void*>(active, 0x30 / 4);
    bool bCanOpenDoor = false;
    if (bIsDoor && !bFixed && !bModelFlag && moveTask && CallVSlot<bool>(moveTask, 0x18 / 4)) {
        alignas(16) EvVec4 targetPos{};
        CallVSlot<void, EvVec4*>(moveTask, 0x1C / 4, &targetPos);
        const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
            EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);
        alignas(16) uint8_t box[0x80];
        Core::Hook::CallMethod<void>(0x008ECD30, box, m_pObject, pedPos->z, ReadFloatAt(0x00D6D870), 0, 0, 0, 0, 0, 0);
        int32_t sidePed    = Core::Hook::CallMethod<int32_t>(0x008E7B20, box, pedPos);
        int32_t sideTarget = Core::Hook::CallMethod<int32_t>(0x008E7B20, box, &targetPos);
        if (sidePed != sideTarget) {
            alignas(16) EvVec4 dir{ targetPos.x - pedPos->x, targetPos.y - pedPos->y, targetPos.z - pedPos->z, 0.0f };
            Core::Hook::CallMethod<void>(0x0042F5D0, &dir);
            bCanOpenDoor = Core::Hook::CallMethod<bool>(0x008DFE00, m_pObject, pedPos, &dir);
        }
    }

    void* active2 = Core::Hook::CallMethod<void*>(0x009E5730, taskMgr);
    bool bIsTask2 = active2 && (CallVSlot<int32_t>(active2, 0x0C / 4) == 2);
    if (bIsTask2 && bIsDoor && !bCanOpenDoor) {
        m_bPushObject = 1;
        return !Core::Hook::CallMethod<bool>(0x00444410, ped);
    }

    bool bAvoid = !(bIsDoor && !bCanOpenDoor);
    bool bCannotAvoid = bFixed || bModelFlag;
    if (bAvoid && (!bInRestrictedState || !bCannotAvoid)) {
        if (!bIsTask2 && !Core::Hook::CallMethod<bool>(0x00444410, ped)) {
            return true;
        }
        return false;
    }

    if (bIsDoor && !bFixed) {
        m_bPushObject = 1;
        return true;
    }
    return false;
}

CEvent* CEventObjectCollision::Clone() {
    auto* mem = static_cast<CEventObjectCollision*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    auto* clone = mem->Ctor(static_cast<uint16_t>(m_nPieceType), m_fDamageIntensity, m_pObject,
                            m_vImpactNormal.AsVec4(), m_vImpactPos.AsVec4(), m_nMoveState);
    if (clone) clone->m_bPushObject = m_bPushObject;
    return clone;
}

// =============================================================================
// CEventBuildingCollision (0x00917D90..0x00917E21, 0x0091AA90, 0x0091BB40, 0x0091C910)
// =============================================================================

CEventBuildingCollision* CEventBuildingCollision::Ctor(int16_t pieceType, float damageIntensity,
                                                       const EvVec4* impactNormal, const EvVec4* impactPos,
                                                       int16_t moveState) {
    CEvent::Ctor();
    m_vftable          = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventBuildingCollision));
    m_nPieceType       = pieceType;
    m_nMoveState       = moveState;
    m_fDamageIntensity = damageIntensity;
    m_vImpactNormal.x  = impactNormal->x;
    m_vImpactNormal.y  = impactNormal->y;
    m_vImpactNormal.z  = impactNormal->z;
    m_vImpactPos.x     = impactPos->x;
    m_vImpactPos.y     = impactPos->y;
    m_vImpactPos.z     = impactPos->z;
    return this;
}

void CEventBuildingCollision::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventBuildingCollision));
    CEvent::Dtor();
}

CEventBuildingCollision* CEventBuildingCollision::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventBuildingCollision::TakesPriorityOver(CEvent* other) {
    return other->VGetEventType() != VGetEventType();
}

bool CEventBuildingCollision::AffectsPed(CPed* ped) {
    if (*reinterpret_cast<const uint8_t*>(Core::Rebase(0x01618114)) == 0) return false;
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    if (m_nMoveState == 1) return false;
    if ((EventInternal::Field<uint8_t>(ped, 0x1E2) & 0x0F) >= 2) return false;

    uint32_t& initFlags = *reinterpret_cast<uint32_t*>(Core::Rebase(0x0152F76C));
    float& maxNormalZ   = *reinterpret_cast<float*>(Core::Rebase(0x0152F768));
    float& minDistSq2D  = *reinterpret_cast<float*>(Core::Rebase(0x0152F764));

    if ((initFlags & 1) == 0) {
        initFlags |= 1;
        double d = *reinterpret_cast<const double*>(Core::Rebase(0x00D71DE0));
        maxNormalZ = static_cast<float>(Call_D112E3(d));
    }

    float absZ = (m_vImpactNormal.z < 0.0f) ? (ReadFloatAt(0x00EBDED0) - m_vImpactNormal.z) : m_vImpactNormal.z;
    if (absZ > maxNormalZ) return false;

    if ((initFlags & 2) == 0) {
        initFlags |= 2;
        minDistSq2D = ReadFloatAt(0x00D50964);
    }

    void* intel   = EventInternal::Field<void*>(ped, 0x224);
    void* taskMgr = EventInternal::Raw(intel) + 0x44;
    void* active  = Core::Hook::CallMethod<void*>(0x009E5730, taskMgr);
    void* moveTask = CallVSlot<void*>(active, 0x30 / 4);
    if (!CallVSlot<bool>(moveTask, 0x18 / 4)) return false;

    alignas(16) EvVec4 targetPos{};
    CallVSlot<void, EvVec4*>(moveTask, 0x1C / 4, &targetPos);
    const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
        EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);

    alignas(16) EvVec4 toPed{ pedPos->x - targetPos.x, pedPos->y - targetPos.y, 0.0f, 0.0f };
    if (std::sqrt(toPed.y * toPed.y + toPed.x * toPed.x) < ReadFloatAt(0x00DCE03C)) return false;
    Core::Hook::CallMethod<void>(0x0042F5D0, &toPed);

    alignas(16) EvVec4 norm2D{ m_vImpactNormal.x, m_vImpactNormal.y, 0.0f, 0.0f };
    Core::Hook::CallMethod<void>(0x0042F5D0, &norm2D);

    float dot = norm2D.y * toPed.y + norm2D.z * toPed.z + toPed.x * norm2D.x;
    if (dot < ReadFloatAt(0x00EBE228)) return false;

    if (Core::Hook::CallMethod<void*>(0x00426850, taskMgr, 0x3BE) != nullptr) return false;

    void* tD3 = Core::Hook::CallMethod<void*>(0x00426850, taskMgr, 0xD3);
    if (tD3 && Core::Hook::CallMethod<bool>(0x00AB3ED0, tD3)) return false;

    void* evtHandler = CallVSlot<void*>(intel, 0x1C / 4);
    if (Core::Hook::CallMethod<int32_t>(0x00A68170, evtHandler) == 0x1F) return false;

    if (!CallAbsMethod<bool>(g_EvSym.PedIntel_HasAnyCombatTask, intel)) return false;

    alignas(16) EvVec4 combatPos{};
    if (!CallAbsMethod<bool, EvVec4*>(g_EvSym.PedIntel_ProcessCombatTask, intel, &combatPos)) return false;

    float dx = pedPos->x - combatPos.x;
    float dy = pedPos->y - combatPos.y;
    float dz = pedPos->z - combatPos.z;
    if (dy * dy + dx * dx < minDistSq2D) {
        float absDz = Core::Hook::Call<float, float>(0x00424C00, dz);
        if (absDz < ReadFloatAt(0x00DCB2A4)) return false;
    }
    return true;
}

CEvent* CEventBuildingCollision::Clone() {
    auto* mem = static_cast<CEventBuildingCollision*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(static_cast<uint16_t>(m_nPieceType), m_fDamageIntensity,
                     m_vImpactNormal.AsVec4(), m_vImpactPos.AsVec4(), m_nMoveState);
}

// =============================================================================
// CEventDraggedOutCar (0x00917E30..0x00917F00, 0x00917F60, 0x0091BB80, 0x0091C940)
// =============================================================================

CEventDraggedOutCar* CEventDraggedOutCar::Ctor(CEntity* vehicle, CEntity* carJacker,
                                               uint8_t bIsDriverSeat, uint8_t bFlag21) {
    CEventEditableResponse::Ctor();
    m_vftable       = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventDraggedOutCar));
    m_pVehicle      = vehicle;
    m_pCarJacker    = carJacker;
    m_bIsDriverSeat = bIsDriverSeat;
    m_bFlag21       = bFlag21;
    RegisterRef(&m_pVehicle);
    RegisterRef(&m_pCarJacker);
    return this;
}

void CEventDraggedOutCar::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventDraggedOutCar));
    CleanUpRef(&m_pVehicle);
    CleanUpRef(&m_pCarJacker);
    CEventEditableResponse::Dtor();
}

CEventDraggedOutCar* CEventDraggedOutCar::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

float CEventDraggedOutCar::GetLocalSoundLevel() {
    return ReadFloatAt(0x00D8F340);
}

bool CEventDraggedOutCar::AffectsPed(CPed* ped) {
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    if (!m_pCarJacker) return false;
    void* intel = EventInternal::Field<void*>(ped, 0x224);
    return !CallAbsMethod<bool, CEntity*>(g_EvSym.PedIntel_IsFriendlyWithPed, intel, m_pCarJacker);
}

CEvent* CEventDraggedOutCar::CloneEditable() {
    auto* mem = static_cast<CEventDraggedOutCar*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pVehicle, m_pCarJacker, m_bIsDriverSeat, m_bFlag21);
}

// =============================================================================
// CEventPotentialGetRunOver (0x00917F10..0x00918003, 0x0091BBC0, 0x0091C970)
// =============================================================================

CEventPotentialGetRunOver* CEventPotentialGetRunOver::Ctor(CEntity* vehicle) {
    CEventEditableResponse::Ctor();
    m_vftable  = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPotentialGetRunOver));
    m_pVehicle = vehicle;
    RegisterRef(&m_pVehicle);
    return this;
}

void CEventPotentialGetRunOver::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPotentialGetRunOver));
    CleanUpRef(&m_pVehicle);
    CEventEditableResponse::Dtor();
}

CEventPotentialGetRunOver* CEventPotentialGetRunOver::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

int32_t CEventPotentialGetRunOver::GetEventPriority() {
    return 0x44;
}

CEntity* CEventPotentialGetRunOver::GetSourceEntity() {
    if (!m_pVehicle) return nullptr;
    return EventInternal::Field<CEntity*>(m_pVehicle, 0xFA0);
}

bool CEventPotentialGetRunOver::AffectsPed(CPed* ped) {
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    if ((EventInternal::Field<uint8_t>(ped, 0x1E2) & 0x0F) >= 2) return false;
    if (EventInternal::Field<uint8_t>(ped, 0x26C) & 4) return false;
    if (!m_pVehicle) return false;
    return EventInternal::Field<int32_t>(m_pVehicle, 0x1350) != 2;
}

CEvent* CEventPotentialGetRunOver::CloneEditable() {
    auto* mem = static_cast<CEventPotentialGetRunOver*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pVehicle);
}

// =============================================================================
// CEventPotentialWalkIntoVehicle (0x009180C0..0x0091811C, 0x0091AD70, 0x0091BBF0, 0x0091C9A0)
// =============================================================================

CEventPotentialWalkIntoVehicle* CEventPotentialWalkIntoVehicle::Ctor(CEntity* vehicle, int32_t moveState) {
    CEventEditableResponse::Ctor();
    m_vftable    = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPotentialWalkIntoVehicle));
    m_pVehicle   = vehicle;
    m_nMoveState = moveState;
    RegisterRef(&m_pVehicle);
    return this;
}

void CEventPotentialWalkIntoVehicle::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPotentialWalkIntoVehicle));
    CleanUpRef(&m_pVehicle);
    CEventEditableResponse::Dtor();
}

CEventPotentialWalkIntoVehicle* CEventPotentialWalkIntoVehicle::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

int32_t CEventPotentialWalkIntoVehicle::GetEventType() {
    return EVENT_POTENTIAL_WALK_INTO_VEHICLE;
}

bool CEventPotentialWalkIntoVehicle::AffectsPed(CPed* ped) {
    void* intel   = EventInternal::Field<void*>(ped, 0x224);
    void* taskMgr = EventInternal::Raw(intel) + 0x44;
    void* t2DE    = Core::Hook::CallMethod<void*>(0x00426850, taskMgr, 0x2DE);
    void* active  = Core::Hook::CallMethod<void*>(0x009E5730, taskMgr);

    if (EventInternal::Field<uint8_t>(ped, 0x219) != 0 && !t2DE && !CallVSlot<bool>(active, 0x28 / 4)) {
        return false;
    }
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    if (EventInternal::Field<uint8_t>(ped, 0x26C) & 4) return false;
    if (m_nMoveState == 1) return false;

    void* t3AE = Core::Hook::CallMethod<void*>(0x009E56A0, taskMgr, 1, 0x3AE);
    void* t3B8 = Core::Hook::CallMethod<void*>(0x009E56A0, taskMgr, 1, 0x3B8);
    bool bAllowSameVeh = false;
    if (t3AE) {
        int8_t st = EventInternal::Field<int8_t>(t3AE, 0x9A);
        if (st < 3 && !t3B8) return false;
        if (st >= 3) bAllowSameVeh = true;
    }

    void* t205 = Core::Hook::CallMethod<void*>(0x009E56A0, taskMgr, 0, 0x205);
    if (t205 && EventInternal::Field<CEntity*>(t205, 0x70) == m_pVehicle) return false;

    if (Core::Hook::CallMethod<void*>(0x009E56A0, taskMgr, 0, 0x1FC) != nullptr) {
        return false;
    }
    if ((EventInternal::Field<uint8_t>(ped, 0x1E2) & 0x0F) >= 2) return false;
    if (!m_pVehicle) return false;

    alignas(16) EvVec4 destPos{};
    bool bHasDest = false;
    if (CallVSlot<int32_t>(active, 0x0C / 4) == 0x384) {
        alignas(16) EvVec4 tmp{};
        EvVec4* out = CallVSlot<EvVec4*, EvVec4*>(EventInternal::Raw(active) + 0x14, 0x1C / 4, &tmp);
        destPos = *out;
        bHasDest = true;
    }

    if (t2DE && EventInternal::Field<CEntity*>(t2DE, 0x18) == m_pVehicle && !bAllowSameVeh) {
        return false;
    }

    if (bHasDest) {
        const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
            EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);
        alignas(16) uint8_t box[0x80];
        Core::Hook::CallMethod<void>(0x008ECD30, box, m_pVehicle, pedPos->z, ReadFloatAt(0x00D6D870), 0, 0, 0, 0, 0, 0);
        alignas(16) EvVec4 clampedPos{};
        Core::Hook::CallMethod<void>(0x008E7C10, box, pedPos, &clampedPos);
        int32_t sidePed  = Core::Hook::CallMethod<int32_t>(0x008E7B20, box, &clampedPos);
        int32_t sideDest = Core::Hook::CallMethod<int32_t>(0x008E7B20, box, &destPos);
        if (sidePed == sideDest) return false;
    }

    CEntity* evVeh = CallAbsMethod<CEntity*>(g_EvSym.PedIntel_GetEvent2DEOrVehicle, intel);
    if (evVeh && evVeh == m_pVehicle && !bAllowSameVeh) return false;
    return true;
}

CEvent* CEventPotentialWalkIntoVehicle::CloneEditable() {
    auto* mem = static_cast<CEventPotentialWalkIntoVehicle*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pVehicle, m_nMoveState);
}

// =============================================================================
// CEventPotentialBeWalkedInto (0x00918130..0x009181F5, 0x0091BC20, 0x0091C9D0)
// =============================================================================

CEventPotentialBeWalkedInto* CEventPotentialBeWalkedInto::Ctor(CEntity* ped, const EvVec4* dir, int32_t moveState) {
    CEvent::Ctor();
    m_vftable      = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPotentialBeWalkedInto));
    m_vDirection.x = dir->x;
    m_vDirection.y = dir->y;
    m_vDirection.z = dir->z;
    m_pPed         = ped;
    m_nMoveState   = moveState;
    RegisterRef(&m_pPed);
    return this;
}

void CEventPotentialBeWalkedInto::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPotentialBeWalkedInto));
    CleanUpRef(&m_pPed);
    CEvent::Dtor();
}

CEventPotentialBeWalkedInto* CEventPotentialBeWalkedInto::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventPotentialBeWalkedInto::AffectsPed(CPed* ped) {
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    if (!m_pPed) return false;
    if (EventInternal::Field<int32_t>(m_pPed, 0xB90) == 1) return false;
    return EventInternal::Field<uint8_t>(ped, 0xA70) != 2;
}

CEvent* CEventPotentialBeWalkedInto::Clone() {
    auto* mem = static_cast<CEventPotentialBeWalkedInto*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pPed, m_vDirection.AsVec4(), m_nMoveState);
}

// =============================================================================
// CEventPedEnteredMyVehicle (0x00918200..0x009182E3, 0x0091BC50, 0x0091CA00)
// =============================================================================

CEventPedEnteredMyVehicle* CEventPedEnteredMyVehicle::Ctor(CEntity* ped, CEntity* vehicle, int32_t targetDoor) {
    CEventEditableResponse::Ctor();
    m_vftable     = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPedEnteredMyVehicle));
    m_pPed        = ped;
    m_pVehicle    = vehicle;
    m_nTargetDoor = targetDoor;
    RegisterRef(&m_pPed);
    RegisterRef(&m_pVehicle);
    return this;
}

int32_t CEventPedEnteredMyVehicle::GetEventPriority() {
    return 0x33;
}

void CEventPedEnteredMyVehicle::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPedEnteredMyVehicle));
    CleanUpRef(&m_pPed);
    CleanUpRef(&m_pVehicle);
    CEventEditableResponse::Dtor();
}

CEventPedEnteredMyVehicle* CEventPedEnteredMyVehicle::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventPedEnteredMyVehicle::AffectsPed(CPed* ped) {
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    void* veh = EventInternal::Field<void*>(ped, 0xB40);
    if (!veh) return false;
    if ((EventInternal::Field<uint8_t>(ped, 0x26C) & 4) == 0) return false;
    if (veh != m_pVehicle) return false;
    if (EventInternal::Field<int32_t>(veh, 0x1354) == 3) return false;
    return m_pPed != nullptr;
}

CEvent* CEventPedEnteredMyVehicle::CloneEditable() {
    auto* mem = static_cast<CEventPedEnteredMyVehicle*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pPed, m_pVehicle, m_nTargetDoor);
}

// =============================================================================
// CEventRevived (0x009182F0..0x009183DD, 0x0091BC80, 0x0091CA30)
// =============================================================================

CEventRevived* CEventRevived::Ctor(CEntity* reviver, CEntity* vehicle, uint8_t bLowPriority) {
    CEvent::Ctor();
    m_vftable      = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventRevived));
    m_pReviver     = reviver;
    m_pVehicle     = vehicle;
    m_bLowPriority = bLowPriority;
    RegisterRef(&m_pReviver);
    RegisterRef(&m_pVehicle);
    return this;
}

void CEventRevived::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventRevived));
    CleanUpRefZero(&m_pReviver);
    CleanUpRefZero(&m_pVehicle);
    CEvent::Dtor();
}

CEventRevived* CEventRevived::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

int32_t CEventRevived::GetEventPriority() {
    return m_bLowPriority ? 0x2D : 0x68;
}

bool CEventRevived::AffectsPed(CPed* ped) {
    if (EventInternal::Field<uint8_t>(ped, 0xA70) == 2) return false;
    if (EventInternal::Field<uint8_t>(ped, 0x211) == 0) return false;
    return !EventInternal::IsPedDeadOrNoIntel(ped);
}

CEvent* CEventRevived::Clone() {
    auto* mem = static_cast<CEventRevived*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pReviver, m_pVehicle, m_bLowPriority);
}

// =============================================================================
// CEventPedToChase & CEventPedToFlee (0x009183E0..0x009184AC, 0x00918E40)
// =============================================================================

CEventPedToChase* CEventPedToChase::Ctor(CEntity* ped) {
    CEvent::Ctor();
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPedToChase));
    m_pPed    = ped;
    RegisterRef(&m_pPed);
    return this;
}

int32_t CEventPedToChase::GetEventType() { return EVENT_PED_TO_CHASE; }
int32_t CEventPedToChase::GetEventPriority() { return 1; }

void CEventPedToChase::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPedToChase));
    CleanUpRef(&m_pPed);
    CEvent::Dtor();
}

CEventPedToChase* CEventPedToChase::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventPedToChase::AffectsPed(CPed* ped) {
    return !EventInternal::IsPedDeadOrNoIntel(ped);
}

CEvent* CEventPedToChase::Clone() {
    auto* mem = static_cast<CEventPedToChase*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pPed);
}

CEventPedToFlee* CEventPedToFlee::Ctor(CEntity* ped) {
    CEvent::Ctor();
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPedToFlee));
    m_pPed    = ped;
    RegisterRef(&m_pPed);
    return this;
}

void CEventPedToFlee::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPedToFlee));
    CleanUpRef(&m_pPed);
    CEvent::Dtor();
}

CEventPedToFlee* CEventPedToFlee::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEvent* CEventPedToFlee::Clone() {
    auto* mem = static_cast<CEventPedToFlee*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pPed);
}

// =============================================================================
// CEventAttractor (0x009184C0..0x0091851C, 0x0091AFD0, 0x0091BD10, 0x0091CAC0)
// =============================================================================

CEventAttractor* CEventAttractor::Ctor(void* effect, CEntity* entity, uint8_t bInstant) {
    CEventEditableResponse::Ctor();
    m_vftable   = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventAttractor));
    m_p2dEffect = effect;
    m_pEntity   = entity;
    m_bInstant  = bInstant;
    RegisterRef(&m_pEntity);
    return this;
}

void CEventAttractor::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventAttractor));
    CleanUpRef(&m_pEntity);
    CEventEditableResponse::Dtor();
}

CEventAttractor* CEventAttractor::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventAttractor::AffectsPed(CPed* ped) {
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;

    if (VGetEventType() == EVENT_ATTRACTOR && !m_pEntity) return false;
    if (VGetEventType() == EVENT_ATTRACTOR) {
        if (!Core::Hook::Call<bool, CEntity*, void*>(0x00CFAEE0, m_pEntity, m_p2dEffect)) {
            return false;
        }
    }

    void* intel = EventInternal::Field<void*>(ped, 0x224);
    if (CallAbsMethod<void*, int32_t>(g_EvSym.PedIntel_FindTaskInAllSlots, intel, 0x4BF) != nullptr) {
        return false;
    }

    void* pedTypeData = EventInternal::Field<void*>(ped, 0x21C);
    if (EventInternal::Field<int32_t>(pedTypeData, 0x12C) == 2 && VGetEventType() == EVENT_ATTRACTOR) {
        return false;
    }

    void** slots = reinterpret_cast<void**>(EventInternal::Raw(intel) + 0x44);
    void* activeTask = nullptr;
    for (int i = 0; i < 5; ++i) {
        if (slots[i]) {
            activeTask = slots[i];
            break;
        }
    }
    if (activeTask && m_bInstant == 0 && CallVSlot<int32_t>(activeTask, 0x0C / 4) == 0xE9) {
        return false;
    }

    if (EventInternal::Field<uint8_t>(m_p2dEffect, 0x34) == 4) {
        if (ReadFloatAt(0x016394E4) < ReadFloatAt(0x00DCB2A8)) return false;
    }
    if (m_bInstant != 0) return true;

    int32_t r1 = CallAbsCdecl<int32_t, int32_t, int32_t>(g_EvSym.General_GetRandomInt, 0, 100);
    if (r1 >= static_cast<int32_t>(EventInternal::Field<uint8_t>(m_p2dEffect, 0x35))) return false;

    int32_t r2 = CallAbsCdecl<int32_t, int32_t, int32_t>(g_EvSym.General_GetRandomInt, 0, 100);
    if (r2 >= static_cast<int32_t>(EventInternal::Field<uint8_t>(m_p2dEffect, 0x36))) return true;

    if (!Core::Hook::CallMethod<bool>(0x0094E7D0, EventInternal::Raw(ped) + 0xBC0)) {
        int32_t dur = CallAbsCdecl<int32_t, int32_t, int32_t>(g_EvSym.General_GetRandomInt, 2000, 4000);
        Call_447980(m_pEntity, dur);
    }
    return false;
}

CEvent* CEventAttractor::CloneEditable() {
    auto* mem = static_cast<CEventAttractor*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_p2dEffect, m_pEntity, m_bInstant);
}

// =============================================================================
// CEventVehicleToSteal (0x00918530..0x00918656, 0x0091BD40, 0x0091CAF0)
// =============================================================================

CEventVehicleToSteal* CEventVehicleToSteal::Ctor(CEntity* vehicle) {
    CEvent::Ctor();
    m_vftable  = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventVehicleToSteal));
    m_pVehicle = vehicle;
    RegisterRef(&m_pVehicle);
    return this;
}

void CEventVehicleToSteal::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventVehicleToSteal));
    CleanUpRef(&m_pVehicle);
    CEvent::Dtor();
}

CEventVehicleToSteal* CEventVehicleToSteal::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventVehicleToSteal::AffectsPed(CPed* ped) {
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    if (!m_pVehicle) return false;

    void* playerPed = CallAbsCdecl<void*, int32_t>(g_EvSym.PlayerInfo_FindPlayerPed, 0);
    void* playerIntel = EventInternal::Field<void*>(playerPed, 0x224);
    void* t2DE = Core::Hook::CallMethod<void*>(0x009E5660, EventInternal::Raw(playerIntel) + 0x44, 3, 0x2DE);
    if (t2DE && EventInternal::Field<void*>(t2DE, 0x18) != nullptr) return false;

    void* playerPed2 = CallAbsCdecl<void*, int32_t>(g_EvSym.PlayerInfo_FindPlayerPed, 0);
    if (m_pVehicle == EventInternal::Field<CEntity*>(playerPed2, 0xB40)) {
        if (Core::Hook::Call<bool>(0x00803E00)) return false;
        void* p4EE0 = Core::Hook::Call<void*>(0x00404EE0);
        if (EventInternal::Field<int32_t>(p4EE0, 0x4BC) != 0) return false;
    }

    void* pedTypeData = EventInternal::Field<void*>(ped, 0x21C);
    int32_t pedType = EventInternal::Field<int32_t>(pedTypeData, 0x12C);
    if (pedType == 0x12 && EventInternal::Field<CEntity*>(ped, 0xB40) != m_pVehicle) return true;
    if (pedType == 2 && EventInternal::Field<CEntity*>(ped, 0xB40) == m_pVehicle) return true;
    return false;
}

CEvent* CEventVehicleToSteal::Clone() {
    auto* mem = static_cast<CEventVehicleToSteal*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pVehicle);
}

// =============================================================================
// CEventAcquaintancePed & Base/Derived AffectsPed (0x00918660..0x00918865, 0x0091B150)
// =============================================================================

CEventAcquaintancePed* CEventAcquaintancePed::Ctor(CEntity* ped) {
    CEventEditableResponse::Ctor();
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventAcquaintancePed));
    m_pPed    = ped;
    RegisterRef(&m_pPed);
    return this;
}

void CEventAcquaintancePed::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventAcquaintancePed));
    CleanUpRef(&m_pPed);
    CEventEditableResponse::Dtor();
}

CEventAcquaintancePed* CEventAcquaintancePed::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventAcquaintancePed::TakesPriorityOver(CEvent* other) {
    if (other->VGetEventType() == VGetEventType()) {
        bool myPlayer    = m_pPed && (EventInternal::Field<uint8_t>(m_pPed, 0x219) != 0);
        CEntity* oEnt    = EventInternal::Field<CEntity*>(other, 0x18);
        bool otherPlayer = oEnt && (EventInternal::Field<uint8_t>(oEnt, 0x219) != 0);
        return myPlayer && !otherPlayer;
    }
    return VGetEventPriority() >= other->VGetEventPriority();
}

bool CEventAcquaintancePed::AffectsPed(CPed* ped) {
    if (!m_pPed) return false;
    if ((EventInternal::Field<uint32_t>(ped, 0x28) >> 21) & 1) return false;
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    if (Core::Hook::CallMethod<bool>(0x00444410, m_pPed)) return false;
    return !CallAbsCdecl<bool, CPed*, CEntity*>(g_EvSym.PedData_ArePedsInSameGroup, ped, m_pPed);
}

bool CEventAcquaintancePedHate::AffectsPed(CPed* ped) {
    if (!CEventAcquaintancePed::AffectsPed(ped)) return false;
    void* intel = EventInternal::Field<void*>(ped, 0x224);
    if (CallAbsMethod<bool, CEntity*>(g_EvSym.PedIntel_IsFriendlyWithPed, intel, m_pPed)) return false;
    if (EventInternal::Field<uint8_t>(m_pPed, 0x211) != 0) {
        if (!CallAbsMethod<bool>(g_EvSym.Ped_IsPerformingUnkAction, ped)) return false;
    }
    return CallAbsMethod<void*, int32_t>(g_EvSym.PedIntel_FindTaskInAllSlots, intel, 0x76C) == nullptr;
}

bool CEventAcquaintancePedDislike::AffectsPed(CPed* ped) {
    if (!CEventAcquaintancePed::AffectsPed(ped)) return false;
    void* intel = EventInternal::Field<void*>(ped, 0x224);
    return !CallAbsMethod<bool, CEntity*>(g_EvSym.PedIntel_IsFriendlyWithPed, intel, m_pPed);
}

bool CEventAcquaintancePedWanted::AffectsPed(CPed* ped) {
    return CEventAcquaintancePed::AffectsPed(ped);
}

bool CEventSeenCop::AffectsPed(CPed* ped) {
    return CEventAcquaintancePed::AffectsPed(ped);
}

bool CEventAcquaintancePedHateBadlyLit::AffectsPed(CPed* ped) {
    if (!CEventAcquaintancePed::AffectsPed(ped)) return false;
    void* intel = EventInternal::Field<void*>(ped, 0x224);
    if (CallAbsMethod<void*, int32_t>(g_EvSym.PedIntel_FindTaskInAllSlots, intel, 0x76C) != nullptr) {
        return false;
    }
    void* evtHandler = CallVSlot<void*>(intel, 0x1C / 4);
    CEvent* curEvt = Core::Hook::CallMethod<CEvent*>(0x00A680A0, EventInternal::Raw(evtHandler) + 0x20);
    if (curEvt && curEvt->VGetEventType() == EVENT_ACQUAINTANCE_PED_HATE_BADLY_LIT &&
        curEvt->VGetSourceEntity() == VGetSourceEntity()) {
        int32_t dt = static_cast<int32_t>(m_nStartTime - EventInternal::Field<uint32_t>(curEvt, 0x1C));
        if (dt < 2000) return false;
        float dx = m_vPosition.x - EventInternal::Field<float>(curEvt, 0x20);
        float dy = m_vPosition.y - EventInternal::Field<float>(curEvt, 0x24);
        float dz = m_vPosition.z - EventInternal::Field<float>(curEvt, 0x28);
        if (dz * dz + dx * dx + dy * dy < ReadFloatAt(0x00D50398)) return false;
    }
    return true;
}

// =============================================================================
// CEventGunAimedAt (0x00918870..0x00918AE2, 0x0091BD70, 0x0091CB50)
// =============================================================================

CEventGunAimedAt* CEventGunAimedAt::Ctor(CEntity* ped) {
    CEventEditableResponse::Ctor();
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventGunAimedAt));
    m_pPed    = ped;
    RegisterRef(&m_pPed);
    return this;
}

int32_t CEventGunAimedAt::GetEventType() {
    return EVENT_GUN_AIMED_AT;
}

void CEventGunAimedAt::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventGunAimedAt));
    CleanUpRef(&m_pPed);
    CEventEditableResponse::Dtor();
}

CEventGunAimedAt* CEventGunAimedAt::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CPed* CEventGunAimedAt::GetSourcePedIfPlayer() {
    if (m_pPed && EventInternal::Field<uint8_t>(m_pPed, 0x219) != 0) {
        return reinterpret_cast<CPed*>(m_pPed);
    }
    return nullptr;
}

bool CEventGunAimedAt::TakesPriorityOver(CEvent* other) {
    if (m_pPed && EventInternal::Field<uint8_t>(m_pPed, 0x219) != 0) {
        if (other->VGetSourceEntity() == m_pPed) {
            return VGetEventPriority() >= other->VGetEventPriority();
        }
        int32_t t = other->VGetEventType();
        if (t == EVENT_DAMAGE || t == EVENT_ACQUAINTANCE_PED_HATE || t == EVENT_ACQUAINTANCE_PED_RESPECT) {
            return true;
        }
        return CEvent::TakesPriorityOver_Base(other);
    }
    return VGetEventPriority() >= other->VGetEventPriority();
}

bool CEventGunAimedAt::AffectsPed(CPed* ped) {
    if (EventInternal::Field<uint8_t>(ped, 0x219) != 0) return false;

    void* intel = EventInternal::Field<void*>(ped, 0x224);
    void** slots = reinterpret_cast<void**>(EventInternal::Raw(intel) + 0x44);
    void* activeTask = nullptr;
    for (int i = 0; i < 5; ++i) {
        if (slots[i]) {
            activeTask = slots[i];
            break;
        }
    }
    if (activeTask && CallVSlot<int32_t>(activeTask, 0x0C / 4) == 0x259) return false;
    if (!m_pPed) return false;

    const EvVec4* targetPos = reinterpret_cast<const EvVec4*>(
        EventInternal::Raw(EventInternal::Field<void*>(m_pPed, 0x20)) + 0x30);
    float minDist  = ReadFloatAt(0x00D70DCC);
    float maxDist  = ReadFloatAt(0x00D70DD0);
    if (!CallAbsMethod<bool, const EvVec4*, float, float, float, float>(
            g_EvSym.PedIntel_IsTargetInViewCone, intel, targetPos, minDist, maxDist, maxDist, 0.0f)) {
        return false;
    }
    if (Core::Hook::CallMethod<bool>(0x00444410, ped)) return false;
    if (EventInternal::Field<uint8_t>(m_pPed, 0x219) == 0) {
        if (CallAbsCdecl<bool, CPed*, CEntity*>(g_EvSym.PedData_ArePedsInSameGroup, ped, m_pPed)) {
            return false;
        }
    }

    int32_t slotIdx = EventInternal::Field<int32_t>(m_pPed, 0x2C8) + 5;
    int32_t weaponType = *reinterpret_cast<const int32_t*>(
        EventInternal::Raw(m_pPed) + 0x2B0 + slotIdx * 12);
    void* wInfo = Core::Hook::Call<void*, int32_t>(0x00924E80, weaponType);
    if (((EventInternal::Field<uint32_t>(wInfo, 0x20) >> 5) & 1) == 0) {
        if (!Core::Hook::CallMethod<bool>(0x004267E0, wInfo)) return false;
    }

    void* pedTypeData = EventInternal::Field<void*>(ped, 0x21C);
    if (EventInternal::Field<int32_t>(pedTypeData, 0x12C) == 2 && m_pPed &&
        EventInternal::Field<uint8_t>(m_pPed, 0x219) != 0) {
        Core::Hook::Call<void, int32_t, CPed*, CEntity*>(0x00AB3B60, 0x1B, ped, m_pPed);
    }
    return true;
}

CEvent* CEventGunAimedAt::CloneEditable() {
    auto* mem = static_cast<CEventGunAimedAt*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pPed);
}

// =============================================================================
// CEventScriptCommand & CEventGivePedTask (0x00918AF0..0x00918E04, 0x0091C6B0..0x0091C724)
// =============================================================================

CEventScriptCommand* CEventScriptCommand::Ctor(int32_t slot, CTask* task, uint8_t bAffectsDeadPed) {
    CEvent::Ctor();
    m_vftable         = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventScriptCommand));
    m_nSlot           = slot;
    m_pTask           = task;
    m_bAffectsDeadPed = bAffectsDeadPed;
    return this;
}

void CEventScriptCommand::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventScriptCommand));
    void* tracker = Core::Hook::Call<void*, CEventScriptCommand*>(0x00BBDBC0, this);
    if (tracker) {
        Core::Hook::CallMethod<void>(0x00BBDA70, tracker);
    }
    if (m_pTask) {
        CallVSlot<void*, uint8_t>(m_pTask, 0, 1);
    }
    CEvent::Dtor();
}

CEventScriptCommand* CEventScriptCommand::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventScriptCommand::IsValid(CPed* ped) {
    if (!ped) return CEvent::IsValid_Base(nullptr);
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    return EventInternal::Field<uint8_t>(ped, 0x211) == 0;
}

bool CEventScriptCommand::AffectsPed(CPed* ped) {
    if (EventInternal::Field<uint8_t>(ped, 0x211) != 0) return false;
    if (EventInternal::IsPedDeadOrNoIntel(ped) && m_bAffectsDeadPed == 0) return false;
    return true;
}

int32_t CEventScriptCommand::GetEventPriority() {
    if (m_bAffectsDeadPed != 0) return 0x69;
    if (!m_pTask) return 0x4B;
    int32_t taskType = CallVSlot<int32_t>(m_pTask, 0x0C / 4);
    if (taskType == 0x191 && (EventInternal::Field<uint8_t>(m_pTask, 0x18) & 2) != 0) {
        return 0x65;
    }
    if (taskType == 0xD4 || taskType == 0x518 || taskType == 0x640 || taskType == 0xD9) {
        return 0x65;
    }
    return 0x4B;
}

CTask* CEventScriptCommand::CloneTask() {
    if (!m_pTask) return nullptr;
    return CallVSlot<CTask*>(m_pTask, 1);
}

bool CEventScriptCommand::TakesPriorityOver(CEvent* other) {
    if (m_bAffectsDeadPed != 0) {
        int32_t t = other->VGetEventType();
        if (t == EVENT_DEATH || t == EVENT_DAMAGE) return true;
    }
    if (other->VGetEventType() == EVENT_DAMAGE) return true;
    return VGetEventPriority() >= other->VGetEventPriority();
}

CEvent* CEventScriptCommand::Clone() {
    CTask* clonedTask = CallVSlot<CTask*>(this, 21);
    auto* mem = static_cast<CEventScriptCommand*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_nSlot, clonedTask, m_bAffectsDeadPed);
}

CEventGivePedTask* CEventGivePedTask::Ctor(int32_t slot, CTask* task, uint8_t bAffectsDeadPed) {
    CEvent::Ctor();
    m_vftable         = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventGivePedTask));
    m_nSlot           = slot;
    m_pTask           = task;
    m_bAffectsDeadPed = bAffectsDeadPed;
    return this;
}

void CEventGivePedTask::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventGivePedTask));
    if (m_pTask) {
        CallVSlot<void*, uint8_t>(m_pTask, 0, 1);
    }
    CEvent::Dtor();
}

CEventGivePedTask* CEventGivePedTask::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventGivePedTask::IsValid(CPed* ped) {
    if (!ped) return CEvent::IsValid_Base(nullptr);
    if (!EventInternal::IsPedDeadOrNoIntel(ped) && EventInternal::Field<uint8_t>(ped, 0x211) == 0) {
        return true;
    }
    return m_bAffectsDeadPed != 0;
}

bool CEventGivePedTask::AffectsPed(CPed* ped) {
    if (EventInternal::Field<uint8_t>(ped, 0x211) == 0 && !EventInternal::IsPedDeadOrNoIntel(ped)) {
        return true;
    }
    return m_bAffectsDeadPed != 0;
}

CEvent* CEventGivePedTask::Clone() {
    CTask* clonedTask = CallVSlot<CTask*>(this, 21);
    auto* mem = static_cast<CEventGivePedTask*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_nSlot, clonedTask, m_bAffectsDeadPed);
}

// =============================================================================
// CEventInAir, CEventMustLeaveBoat, CEventVehicleOnFire, CEventInWater, CEventStuckInAir
// =============================================================================

CEventInAir* CEventInAir::Ctor() {
    CEvent::Ctor();
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventInAir));
    return this;
}

int32_t CEventInAir::GetEventPriority() { return 0x54; }

void CEventInAir::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventInAir));
    CEvent::Dtor();
}

CEventInAir* CEventInAir::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventInAir::AffectsPed(CPed* ped) {
    void* intel = EventInternal::Field<void*>(ped, 0x224);
    void** slots = reinterpret_cast<void**>(EventInternal::Raw(intel) + 0x44);
    void* task = nullptr;
    for (int i = 0; i < 5; ++i) {
        if (slots[i]) {
            task = slots[i];
            break;
        }
    }
    while (task) {
        int32_t tt = CallVSlot<int32_t>(task, 0x0C / 4);
        if (tt == 0x6C || tt == 0x201 || tt == 0xD3) return false;
        task = EventInternal::Field<void*>(task, 8);
    }

    void* t89E = Core::Hook::CallMethod<void*>(0x0089EA80, intel);
    if (t89E && CallVSlot<int32_t>(t89E, 0x0C / 4) == 0xCF) return false;

    if (EventInternal::Field<void*>(ped, 0x16C) != nullptr) return false;
    if ((EventInternal::Field<uint8_t>(ped, 0x24) & 1) == 0) return false;
    if ((EventInternal::Field<uint8_t>(ped, 0x1E2) & 0x0F) >= 2) return false;
    if (!Core::Hook::Call<bool, CPed*>(0x008EA4C0, ped)) return false;
    return !Core::Hook::CallMethod<bool>(0x00444410, ped);
}

CEvent* CEventInAir::Clone() {
    auto* mem = static_cast<CEventInAir*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor();
}

CEventMustLeaveBoat* CEventMustLeaveBoat::Ctor(CEntity* boat) {
    CEvent::Ctor();
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventMustLeaveBoat));
    m_pBoat   = boat;
    RegisterRef(&m_pBoat);
    return this;
}

int32_t CEventMustLeaveBoat::GetEventType() { return EVENT_MUST_LEAVE_BOAT; }
int32_t CEventMustLeaveBoat::GetEventPriority() { return 0x3E; }

void CEventMustLeaveBoat::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventMustLeaveBoat));
    CleanUpRef(&m_pBoat);
    CEvent::Dtor();
}

CEventMustLeaveBoat* CEventMustLeaveBoat::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventMustLeaveBoat::AffectsPed(CPed* ped) {
    void* ground = EventInternal::Field<void*>(ped, 0xAC0);
    if (EventInternal::IsVehicleEntity(ground) && EventInternal::Field<int32_t>(ground, 0x1354) == 2) {
        return true;
    }
    if (EventInternal::Field<uint8_t>(ped, 0x26C) & 4) {
        void* veh = EventInternal::Field<void*>(ped, 0xB40);
        if (veh && EventInternal::Field<int32_t>(veh, 0x1354) == 2) return true;
    }
    return false;
}

bool CEventMustLeaveBoat::IsValid(CPed* ped) {
    if (!ped) return CEvent::IsValid_Base(nullptr);
    return !EventInternal::IsPedDeadOrNoIntel(ped);
}

CEvent* CEventMustLeaveBoat::Clone() {
    auto* mem = static_cast<CEventMustLeaveBoat*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pBoat);
}

CEventVehicleOnFire* CEventVehicleOnFire::Ctor(CEntity* vehicle) {
    CEventEditableResponse::Ctor();
    m_vftable  = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventVehicleOnFire));
    m_pVehicle = vehicle;
    RegisterRef(&m_pVehicle);
    return this;
}

int32_t CEventVehicleOnFire::GetEventType() { return EVENT_VEHICLE_ON_FIRE; }
float   CEventVehicleOnFire::GetLocalSoundLevel() { return ReadFloatAt(0x00DCE040); }

void CEventVehicleOnFire::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventVehicleOnFire));
    CleanUpRef(&m_pVehicle);
    CEventEditableResponse::Dtor();
}

CEventVehicleOnFire* CEventVehicleOnFire::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventVehicleOnFire::AffectsPed(CPed* ped) {
    if (!m_pVehicle) return false;
    void* myVeh = EventInternal::Field<void*>(ped, 0xB40);
    if (myVeh && (EventInternal::Field<uint8_t>(ped, 0x26C) & 4) && myVeh != m_pVehicle) {
        return false;
    }
    if (EventInternal::Field<uint8_t>(ped, 0x219) != 0) return false;
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;

    void* pedGroup = CallAbsMethod<void*>(g_EvSym.Ped_CallUnkA66ED0, ped);
    if (pedGroup && !CallAbsMethod<bool, CPed*>(g_EvSym.PedData_IsEntry3C, EventInternal::Raw(pedGroup) + 8, ped)) {
        if (EventInternal::Field<uint8_t>(ped, 0x26C) & 4) return false;
    } else if (EventInternal::Field<uint8_t>(ped, 0x26C) & 4) {
        return true;
    }

    const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
        EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);
    const EvVec4* vehPos = reinterpret_cast<const EvVec4*>(
        EventInternal::Raw(EventInternal::Field<void*>(m_pVehicle, 0x20)) + 0x30);
    float dx = pedPos->x - vehPos->x;
    float dy = pedPos->y - vehPos->y;
    float dz = pedPos->z - vehPos->z;
    return (dz * dz + dx * dx + dy * dy) <= ReadFloatAt(0x00D5A154);
}

CEvent* CEventVehicleOnFire::CloneEditable() {
    auto* mem = static_cast<CEventVehicleOnFire*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pVehicle);
}

CEventInWater* CEventInWater::Ctor(float waterDepth) {
    CEvent::Ctor();
    m_vftable     = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventInWater));
    m_fWaterDepth = waterDepth;
    return this;
}

int32_t CEventInWater::GetEventPriority() { return 0x55; }

void CEventInWater::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventInWater));
    CEvent::Dtor();
}

CEventInWater* CEventInWater::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventInWater::AffectsPed(CPed* ped) {
    void* intel = EventInternal::Field<void*>(ped, 0x224);
    void** slots = reinterpret_cast<void**>(EventInternal::Raw(intel) + 0x44);
    void* activeTask = nullptr;
    for (int i = 0; i < 5; ++i) {
        if (slots[i]) {
            activeTask = slots[i];
            break;
        }
    }
    if (EventInternal::Field<uint8_t>(ped, 0x219) == 0 && activeTask &&
        CallVSlot<int32_t>(activeTask, 0x0C / 4) == 0x10C) {
        return false;
    }
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    return (EventInternal::Field<uint8_t>(ped, 0x26C) & 1) == 0;
}

bool CEventInWater::TakesPriorityOver(CEvent* other) {
    int32_t t = other->VGetEventType();
    if (t == EVENT_DAMAGE) return true;
    if (t == EVENT_STUCK_IN_AIR && m_fWaterDepth > ReadFloatAt(0x00D50398)) return true;
    return VGetEventPriority() >= other->VGetEventPriority();
}

CEvent* CEventInWater::Clone() {
    auto* mem = static_cast<CEventInWater*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_fWaterDepth);
}

CEventStuckInAir* CEventStuckInAir::Ctor(CEntity* ped) {
    CEvent::Ctor();
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventStuckInAir));
    m_pPed    = ped;
    RegisterRef(&m_pPed);
    return this;
}

void CEventStuckInAir::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventStuckInAir));
    CleanUpRef(&m_pPed);
    CEvent::Dtor();
}

CEventStuckInAir* CEventStuckInAir::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventStuckInAir::AffectsPed(CPed* ped) {
    if (EventInternal::Field<uint8_t>(ped, 0x26C) & 1) return false;
    void* intel = EventInternal::Field<void*>(ped, 0x224);
    return EventInternal::Field<uint16_t>(intel, 0x244) != 0;
}

bool CEventStuckInAir::TakesPriorityOver(CEvent* other) {
    if (other->VGetEventPriority() < 0x68 && other->VGetEventType() != EVENT_STUCK_IN_AIR) {
        return true;
    }
    return VGetEventPriority() >= other->VGetEventPriority();
}

int32_t CEventStuckInAir::GetEventPriority() {
    if (m_pPed) {
        void* intel = EventInternal::Field<void*>(m_pPed, 0x224);
        void* evtHandler = CallVSlot<void*>(intel, 0x1C / 4);
        if (Core::Hook::CallMethod<int32_t>(0x00A68170, evtHandler) != EVENT_STUCK_IN_AIR) {
            if (EventInternal::Field<int32_t>(intel, 0x8C) > 1) return 0x69;
        }
    }
    return 0x56;
}

CEvent* CEventStuckInAir::Clone() {
    auto* mem = static_cast<CEventStuckInAir*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pPed);
}

// =============================================================================
// CEventCopCarBeingStolen, CEventCarUndriveable, CEventPotentialWalkIntoFire, CEventFireNearby
// =============================================================================

CEventCopCarBeingStolen* CEventCopCarBeingStolen::Ctor(CEntity* thief, CEntity* vehicle) {
    CEvent::Ctor();
    m_vftable  = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventCopCarBeingStolen));
    m_pThief   = thief;
    m_pVehicle = vehicle;
    RegisterRef(&m_pThief);
    RegisterRef(&m_pVehicle);
    return this;
}

int32_t CEventCopCarBeingStolen::GetEventPriority() { return 0x32; }

void CEventCopCarBeingStolen::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventCopCarBeingStolen));
    CleanUpRef(&m_pThief);
    CleanUpRef(&m_pVehicle);
    CEvent::Dtor();
}

CEventCopCarBeingStolen* CEventCopCarBeingStolen::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventCopCarBeingStolen::AffectsPed(CPed* ped) {
    if (!m_pThief || !m_pVehicle) return false;
    if (EventInternal::IsPedDeadOrNoIntel(m_pThief)) return false;
    if (Core::Hook::CallMethod<bool>(0x00444410, ped)) return false;
    void* pedTypeData = EventInternal::Field<void*>(ped, 0x21C);
    if (EventInternal::Field<int32_t>(pedTypeData, 0x12C) != 2) return false;
    if (m_pVehicle != EventInternal::Field<CEntity*>(ped, 0xB40)) return false;
    return (EventInternal::Field<uint8_t>(ped, 0x26C) & 4) != 0;
}

CEvent* CEventCopCarBeingStolen::Clone() {
    auto* mem = static_cast<CEventCopCarBeingStolen*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pThief, m_pVehicle);
}

CEventCarUndriveable* CEventCarUndriveable::Ctor(CEntity* vehicle) {
    CEvent::Ctor();
    m_vftable  = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventCarUndriveable));
    m_pVehicle = vehicle;
    RegisterRef(&m_pVehicle);
    return this;
}

void CEventCarUndriveable::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventCarUndriveable));
    CleanUpRef(&m_pVehicle);
    CEvent::Dtor();
}

CEventCarUndriveable* CEventCarUndriveable::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventCarUndriveable::AffectsPed(CPed* ped) {
    if (EventInternal::Field<uint8_t>(ped, 0x219) != 0) return false;
    if (Core::Hook::Call<bool>(0x00462F90)) return false;
    if ((EventInternal::Field<uint32_t>(ped, 0x260) & 0x80000000u) == 0) return false;
    if ((EventInternal::Field<uint8_t>(ped, 0x26C) & 4) == 0) return false;
    if (EventInternal::Field<uint8_t>(ped, 0xA70) == 2) {
        void* veh = EventInternal::Field<void*>(ped, 0xB40);
        if (!veh || EventInternal::Field<int32_t>(veh, 0x1350) == 2) return false;
    }
    return !Core::Hook::CallMethod<bool>(0x00444410, ped);
}

CEvent* CEventCarUndriveable::Clone() {
    auto* mem = static_cast<CEventCarUndriveable*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pVehicle);
}

CEventPotentialWalkIntoFire* CEventPotentialWalkIntoFire::Ctor(const EvVec4* firePos, float fireSize, int32_t moveState) {
    CEventEditableResponse::Ctor();
    m_vftable    = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPotentialWalkIntoFire));
    m_vFirePos.x = firePos->x;
    m_vFirePos.y = firePos->y;
    m_vFirePos.z = firePos->z;
    m_fFireSize  = fireSize;
    m_nMoveState = moveState;

    float t1 = ReadFloatAt(0x00D50398);
    if (fireSize < t1) {
        m_fAvoidRadius = ReadFloatAt(0x00D503BC);
    } else if (fireSize < ReadFloatAt(0x00DCB2A4)) {
        m_fAvoidRadius = t1;
    } else {
        m_fAvoidRadius = ReadFloatAt(0x00DCAFF0);
    }
    m_fAvoidRadius += ReadFloatAt(0x00D50964);
    return this;
}

int32_t CEventPotentialWalkIntoFire::GetEventPriority() { return 0x28; }

void CEventPotentialWalkIntoFire::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPotentialWalkIntoFire));
    CEventEditableResponse::Dtor();
}

CEventPotentialWalkIntoFire* CEventPotentialWalkIntoFire::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventPotentialWalkIntoFire::AffectsPed(CPed* ped) {
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    if (m_nMoveState == 1) return false;

    void* intel   = EventInternal::Field<void*>(ped, 0x224);
    void* active  = Core::Hook::CallMethod<void*>(0x009E5730, EventInternal::Raw(intel) + 0x44);
    if (!active || !CallVSlot<bool>(active, 0x28 / 4)) return false;

    void* moveTask = CallVSlot<void*>(active, 0x30 / 4);
    alignas(16) EvVec4 targetPos{};
    CallVSlot<void, EvVec4*>(moveTask, 0x1C / 4, &targetPos);

    struct alignas(16) FireSphere {
        EvVec4 center;
        float  radius;
    } sphere;
    sphere.center.x = m_vFirePos.x;
    sphere.center.y = m_vFirePos.y;
    sphere.center.z = m_vFirePos.z;
    sphere.center.w = m_vFirePos.w;
    sphere.radius   = m_fAvoidRadius;

    const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
        EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);
    alignas(16) EvVec4 out1{};
    alignas(16) EvVec4 out2{};
    return Core::Hook::CallMethod<bool>(0x008EF100, &sphere, pedPos, &targetPos, &out1, &out2);
}

CEvent* CEventPotentialWalkIntoFire::CloneEditable() {
    auto* mem = static_cast<CEventPotentialWalkIntoFire*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_vFirePos.AsVec4(), m_fFireSize, m_nMoveState);
}

CEventFireNearby* CEventFireNearby::Ctor(const EvVec4* firePos) {
    CEventEditableResponse::Ctor();
    m_vftable    = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventFireNearby));
    m_vFirePos.x = firePos->x;
    m_vFirePos.y = firePos->y;
    m_vFirePos.z = firePos->z;
    return this;
}

void CEventFireNearby::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventFireNearby));
    CEventEditableResponse::Dtor();
}

CEventFireNearby* CEventFireNearby::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventFireNearby::AffectsPed(CPed* ped) {
    void* intel = EventInternal::Field<void*>(ped, 0x224);
    if (Core::Hook::CallMethod<void*>(0x00426850, EventInternal::Raw(intel) + 0x44, 0x25C) != nullptr) {
        return false;
    }
    return !EventInternal::IsPedDeadOrNoIntel(ped);
}

CEvent* CEventFireNearby::CloneEditable() {
    auto* mem = static_cast<CEventFireNearby*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_vFirePos.AsVec4());
}

// =============================================================================
// CEventCommunicateEvent (0x0091B620, 0x00919E90..0x00919FE2, 0x0091BFC0, 0x0091CE20)
// =============================================================================

CEventCommunicateEvent* CEventCommunicateEvent::Ctor(CEntity* communicator, CEvent* evt, float fRange,
                                                     int32_t nStartTime, const EvVec4* pos) {
    CEvent::Ctor();
    m_vftable       = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventCommunicateEvent));
    m_bCommunicated = 0;
    m_pCommunicator = communicator;
    RegisterRef(&m_pCommunicator);

    m_fSoundLevel = 0.0f;
    m_pAudioRef   = nullptr;
    m_fRange      = fRange;
    m_pEvent      = evt;
    m_nStartTime  = nStartTime;
    if (pos) {
        m_vPosition.x = pos->x;
        m_vPosition.y = pos->y;
        m_vPosition.z = pos->z;
        m_vPosition.w = pos->w;
    }
    if (m_nStartTime == -1 && m_pCommunicator) {
        m_nStartTime = static_cast<int32_t>(ReadGameTimeMs());
        const EvVec4* entPos = EventInternal::GetEntityPosPtr(m_pCommunicator);
        m_vPosition.x = entPos->x;
        m_vPosition.y = entPos->y;
        m_vPosition.z = entPos->z;
        m_vPosition.w = entPos->w;
    }
    return this;
}

void CEventCommunicateEvent::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventCommunicateEvent));
    CleanUpRefZero(&m_pCommunicator);
    if (m_pAudioRef) {
        Core::Hook::Call<void, void*>(0x0093C280, m_pAudioRef);
        m_pAudioRef = nullptr;
    }
    if (m_pEvent) {
        m_pEvent->VCallDelete(1);
        m_pEvent = nullptr;
    }
    CEvent::Dtor();
}

CEventCommunicateEvent* CEventCommunicateEvent::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventCommunicateEvent::IsReadyForResponse(CPed* ped) {
    const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
        EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);
    float level = Core::Hook::CallMethod<float>(0x00916520, this, nullptr, pedPos);
    m_fSoundLevel = level;
    if (m_bCommunicated == 0 && m_pEvent && level > ReadFloatAt(0x00D50978)) {
        void* intel = EventInternal::Field<void*>(ped, 0x224);
        auto* grp = reinterpret_cast<CEventGroupLayout*>(EventInternal::Raw(intel) + 0x84);
        grp->Add(m_pEvent, false, false);
        m_bCommunicated = 1;
    }
    return true;
}

bool CEventCommunicateEvent::AffectsPed(CPed* ped) {
    if (m_bCommunicated != 0) return false;
    if (EventInternal::Field<uint8_t>(ped, 0x219) != 0) return false;
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    if (!VGetSourceEntity()) return false;
    if (!m_pEvent) return false;
    if (!Core::Hook::CallMethod<bool>(0x009164C0, m_pEvent, ped)) return false;

    const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
        EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);
    float level = Core::Hook::CallMethod<float>(0x00916520, this, nullptr, pedPos);
    return level >= ReadFloatAt(0x00D50978);
}

CEvent* CEventCommunicateEvent::Clone() {
    auto* mem = static_cast<CEventCommunicateEvent*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    CEvent* clonedInner = m_pEvent->VClone();
    return mem->Ctor(m_pCommunicator, clonedInner, m_fRange, m_nStartTime, m_vPosition.AsVec4());
}

// =============================================================================
// CEventSeenPanickedPed, CEventPlayerLockOnTarget, CEventPedOnCarRoof
// =============================================================================

CEventSeenPanickedPed* CEventSeenPanickedPed::Ctor(CEntity* ped) {
    CEventEditableResponse::Ctor();
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventSeenPanickedPed));
    m_pPed    = ped;
    RegisterRef(&m_pPed);
    return this;
}

void CEventSeenPanickedPed::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventSeenPanickedPed));
    CleanUpRef(&m_pPed);
    CEventEditableResponse::Dtor();
}

CEventSeenPanickedPed* CEventSeenPanickedPed::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventSeenPanickedPed::AffectsPed(CPed* ped) {
    if (EventInternal::Field<uint8_t>(ped, 0x219) != 0) return false;
    if (!m_pPed || m_pPed == reinterpret_cast<CEntity*>(ped)) return false;

    void* otherIntel   = EventInternal::Field<void*>(m_pPed, 0x224);
    void* otherHandler = CallVSlot<void*>(otherIntel, 0x1C / 4);
    CEvent* curEvt = Core::Hook::CallMethod<CEvent*>(0x00A680A0, EventInternal::Raw(otherHandler) + 0x20);
    if (!curEvt || !curEvt->VGetSourceEntity()) return false;

    const EvVec4* otherPos = reinterpret_cast<const EvVec4*>(
        EventInternal::Raw(EventInternal::Field<void*>(m_pPed, 0x20)) + 0x30);
    const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
        EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);
    float dx = pedPos->x - otherPos->x;
    float dy = pedPos->y - otherPos->y;
    float dz = pedPos->z - otherPos->z;
    return (dz * dz + dx * dx + dy * dy) < ReadFloatAt(0x00D8F340);
}

CEvent* CEventSeenPanickedPed::CloneEditable() {
    auto* mem = static_cast<CEventSeenPanickedPed*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pPed);
}

CEventPlayerLockOnTarget* CEventPlayerLockOnTarget::Ctor(CEntity* player, CEntity* target, int32_t unk14) {
    CEvent::Ctor();
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPlayerLockOnTarget));
    m_pPlayer = player;
    m_pTarget = target;
    m_nUnk14  = unk14;
    RegisterRef(&m_pPlayer);
    RegisterRef(&m_pTarget);
    return this;
}

void CEventPlayerLockOnTarget::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPlayerLockOnTarget));
    CleanUpRef(&m_pPlayer);
    CleanUpRef(&m_pTarget);
    CEvent::Dtor();
}

CEventPlayerLockOnTarget* CEventPlayerLockOnTarget::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventPlayerLockOnTarget::AffectsPed(CPed* ped) {
    if (EventInternal::Field<uint8_t>(ped, 0x219) != 0) return false;
    if (!m_pPlayer || !m_pTarget) return false;
    if (EventInternal::Field<uint8_t>(ped, 0x26C) & 4) return false;

    void* playerInfo = EventInternal::Field<void*>(m_pPlayer, 0x228);
    void* pInfo60    = playerInfo ? (EventInternal::Raw(playerInfo) + 0x60) : nullptr;
    int32_t groupIdx = EventInternal::Field<int32_t>(pInfo60, 0x3D4);
    uint8_t* groupsBase = reinterpret_cast<uint8_t*>(Core::Rebase(0x01662170));
    void* groupSub8  = groupsBase + groupIdx * 0x5C + 8;
    if (!CallAbsMethod<bool, CPed*>(g_EvSym.PedDataSub8_HasMember, groupSub8, ped)) return false;

    void* intel = EventInternal::Field<void*>(ped, 0x224);
    if (Core::Hook::CallMethod<bool>(0x00426910, EventInternal::Raw(intel) + 0x2E0, 0x76C, 0)) {
        return false;
    }

    const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
        EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);
    if (!Core::Hook::Call<bool, CEntity*, CEntity*, const EvVec4*, float>(0x0091C730, m_pPlayer, m_pTarget, pedPos, ReadFloatAt(0x00D70DD8))) {
        return false;
    }

    void* t25D = Core::Hook::CallMethod<void*>(0x00426850, EventInternal::Raw(intel) + 0x44, 0x25D);
    if (t25D) {
        EventInternal::Field<uint32_t>(t25D, 0x34) = ReadGameTimeMs();
        return false;
    }

    void* evtHandler = CallVSlot<void*>(intel, 0x1C / 4);
    CEvent* curEvt = Core::Hook::CallMethod<CEvent*>(0x00A680A0, EventInternal::Raw(evtHandler) + 0x20);
    if (curEvt && curEvt->VGetEventType() == VGetEventType() &&
        EventInternal::Field<CEntity*>(curEvt, 0x10) == m_pTarget) {
        return false;
    }
    return true;
}

CEvent* CEventPlayerLockOnTarget::Clone() {
    auto* mem = static_cast<CEventPlayerLockOnTarget*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pPlayer, m_pTarget, m_nUnk14);
}

CEventPedOnCarRoof* CEventPedOnCarRoof::Ctor(CEntity* ped, CEntity* vehicle) {
    CEvent::Ctor();
    m_vftable  = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPedOnCarRoof));
    m_pPed     = ped;
    m_pVehicle = vehicle;
    RegisterRef(&m_pPed);
    RegisterRef(&m_pVehicle);
    return this;
}

void CEventPedOnCarRoof::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPedOnCarRoof));
    CleanUpRef(&m_pPed);
    CleanUpRef(&m_pVehicle);
    CEvent::Dtor();
}

CEventPedOnCarRoof* CEventPedOnCarRoof::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventPedOnCarRoof::AffectsPed(CPed* ped) {
    if (!m_pPed || !m_pVehicle) return false;
    if (EventInternal::Field<CEntity*>(ped, 0xB40) != m_pVehicle) return false;
    if (Core::Hook::CallMethod<bool>(0x00444410, ped)) return false;
    return !Core::Hook::CallMethod<bool>(0x00444410, m_pPed);
}

CEvent* CEventPedOnCarRoof::Clone() {
    auto* mem = static_cast<CEventPedOnCarRoof*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pPed, m_pVehicle);
}

// =============================================================================
// CEventStaticCountReachedMax, CEventClimbLadderOnRoute, CEventClimbNavMeshOnRoute, CEventSwitch2NM
// =============================================================================

CEventStaticCountReachedMax* CEventStaticCountReachedMax::Ctor(int32_t taskType) {
    CEvent::Ctor();
    m_vftable   = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventStaticCountReachedMax));
    m_nTaskType = taskType;
    return this;
}

int32_t CEventStaticCountReachedMax::GetEventType() { return EVENT_STATIC_COUNT_REACHED_MAX; }
int32_t CEventStaticCountReachedMax::GetEventPriority() { return 0x61; }

void CEventStaticCountReachedMax::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventStaticCountReachedMax));
    CEvent::Dtor();
}

CEventStaticCountReachedMax* CEventStaticCountReachedMax::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventStaticCountReachedMax::AffectsPed(CPed* ped) {
    void* physInst = EventInternal::Field<void*>(ped, 0x38);
    if (physInst && physInst == EventInternal::Field<void*>(ped, 0x7C4)) return false;
    return true;
}

CEvent* CEventStaticCountReachedMax::Clone() {
    auto* mem = static_cast<CEventStaticCountReachedMax*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_nTaskType);
}

CEventClimbLadderOnRoute* CEventClimbLadderOnRoute::Ctor(const EvVec4* startPos, const EvVec4* endPos,
                                                         int32_t climbState, float heading, int32_t flags) {
    CEvent::Ctor();
    m_vftable     = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventClimbLadderOnRoute));
    m_vStartPos.x = startPos->x;
    m_vStartPos.y = startPos->y;
    m_vStartPos.z = startPos->z;
    m_vEndPos.x   = endPos->x;
    m_vEndPos.y   = endPos->y;
    m_vEndPos.z   = endPos->z;
    m_nClimbState = climbState;
    m_fHeading    = heading;
    m_nFlags      = flags;
    return this;
}

void CEventClimbLadderOnRoute::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventClimbLadderOnRoute));
    CEvent::Dtor();
}

CEventClimbLadderOnRoute* CEventClimbLadderOnRoute::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventClimbLadderOnRoute::AffectsPed(CPed* ped) {
    void* physInst = EventInternal::Field<void*>(ped, 0x38);
    if (physInst && physInst == EventInternal::Field<void*>(ped, 0x7C4)) return false;
    return EventInternal::Field<uint8_t>(ped, 0x211) == 0;
}

CEvent* CEventClimbLadderOnRoute::Clone() {
    auto* mem = static_cast<CEventClimbLadderOnRoute*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_vStartPos.AsVec4(), m_vEndPos.AsVec4(), m_nClimbState, m_fHeading, m_nFlags);
}

CEventClimbNavMeshOnRoute* CEventClimbNavMeshOnRoute::Ctor(const EvVec4* pos1, float heading, const EvVec4* pos2,
                                                           int32_t argC, int32_t arg10, CEntity* entity,
                                                           int32_t arg18, const EvVec4* pos3) {
    CEvent::Ctor();
    m_vftable  = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventClimbNavMeshOnRoute));
    m_vPos1.x  = pos1->x;
    m_vPos1.y  = pos1->y;
    m_vPos1.z  = pos1->z;
    m_vPos2.x  = pos2->x;
    m_vPos2.y  = pos2->y;
    m_vPos2.z  = pos2->z;
    m_fHeading = heading;
    m_nArgC    = argC;
    m_nArg10   = arg10;
    m_pEntity  = entity;
    m_nArg18   = arg18;
    m_vPos3.x  = pos3->x;
    m_vPos3.y  = pos3->y;
    m_vPos3.z  = pos3->z;
    RegisterRef(&m_pEntity);
    return this;
}

int32_t CEventClimbNavMeshOnRoute::GetEventType() { return EVENT_CLIMB_NAVMESH_ON_ROUTE; }

void CEventClimbNavMeshOnRoute::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventClimbNavMeshOnRoute));
    CleanUpRef(&m_pEntity);
    CEvent::Dtor();
}

CEventClimbNavMeshOnRoute* CEventClimbNavMeshOnRoute::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEvent* CEventClimbNavMeshOnRoute::Clone() {
    auto* mem = static_cast<CEventClimbNavMeshOnRoute*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_vPos1.AsVec4(), m_fHeading, m_vPos2.AsVec4(), m_nArgC, m_nArg10,
                     m_pEntity, m_nArg18, m_vPos3.AsVec4());
}

CEventSwitch2NM* CEventSwitch2NM::Ctor(int32_t priority, CTask* nmTask, uint8_t bHighPriority) {
    CEvent::Ctor();
    m_vftable       = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventSwitch2NM));
    m_nPriority     = priority;
    m_pNMTask       = nmTask;
    m_bHighPriority = bHighPriority;
    return this;
}

int32_t CEventSwitch2NM::GetEventType() { return EVENT_SWITCH_2_NM; }
int32_t CEventSwitch2NM::GetEventPriority() { return m_bHighPriority ? 0x64 : 0x62; }

void CEventSwitch2NM::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventSwitch2NM));
    if (m_pNMTask) {
        CallVSlot<void*, uint8_t>(m_pNMTask, 0, 1);
    }
    CEvent::Dtor();
}

CEventSwitch2NM* CEventSwitch2NM::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool CEventSwitch2NM::AffectsPed(CPed* ped) {
    return m_pNMTask != nullptr && EventInternal::Field<uint8_t>(ped, 0x211) == 0;
}

CEvent* CEventSwitch2NM::Clone() {
    auto* mem = static_cast<CEventSwitch2NM*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    CTask* clonedTask = m_pNMTask ? CallVSlot<CTask*>(m_pNMTask, 1) : nullptr;
    return mem->Ctor(m_nPriority, clonedTask, m_bHighPriority);
}

// =============================================================================
// Cluster A shared vtable methods belonging to AI events (0x00918010, 0x00918E70..0x009191F4, 0x00919D90..0x00919E82)
// =============================================================================

bool CEventImminentDanger::AffectsPed(CPed* ped) {
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    if (CallVSlot<bool>(ped, 0x128 / 4)) return false;
    if ((EventInternal::Field<uint8_t>(ped, 0x1E2) & 0x0F) >= 2) return false;
    if (EventInternal::Field<uint8_t>(ped, 0x26C) & 4) return false;
    if (EventInternal::Field<uint32_t>(ped, 0x264) & 0x100000u) return false;

    const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
        EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);
    float distSq = Core::Hook::CallMethod<float>(0x00444270, const_cast<EvVec4*>(pedPos), m_vDangerPos.AsVec4());
    if (distSq > m_fRadius * m_fRadius) return false;

    int16_t modelIdx = EventInternal::Field<int16_t>(ped, 0x2E);
    void** modelPtrs = reinterpret_cast<void**>(Core::Rebase(0x015F73B0));
    uint8_t reactionLvl = EventInternal::Field<uint8_t>(modelPtrs[modelIdx], 0xEF);
    return static_cast<int32_t>(reactionLvl) >= m_nMinReactionLevel;
}

bool CEventLeaderEnteredCarAsDriver::TakesPriorityOver(CEvent* other) {
    return other->VGetEventType() != EVENT_IN_WATER;
}

bool CEventLeaderEnteredCover::AffectsPed(CPed* ped) {
    void* intel = EventInternal::Field<void*>(ped, 0x224);
    if (Core::Hook::CallMethod<void*>(0x00426850, EventInternal::Raw(intel) + 0x44, 0x40C) != nullptr) {
        return false;
    }
    void* pedGroup = CallAbsMethod<void*>(g_EvSym.Ped_CallUnkA66ED0, ped);
    if (!pedGroup) return false;
    void* leader = CallAbsMethod<void*>(g_EvSym.PedData_GetEntry3C, EventInternal::Raw(pedGroup) + 8);
    if (!leader) return false;

    void* leaderIntel = EventInternal::Field<void*>(leader, 0x224);
    void* sub2E0      = EventInternal::Raw(leaderIntel) + 0x2E0;
    void* node        = EventInternal::Field<void*>(leaderIntel, 0x2E0);
    if (!node) return false;

    uint32_t prevPrio = (EventInternal::Field<uint32_t>(node, 8) >> 1) & 7;
    while (node) {
        uint32_t curPrio = (EventInternal::Field<uint32_t>(node, 8) >> 1) & 7;
        if (prevPrio < curPrio) return false;
        if (EventInternal::Field<int32_t>(node, 4) == 0x41E) {
            uint8_t a4 = 0, a5 = 0, a6 = 0, a7 = 0, a8 = 0, a9 = 0, a10 = 0;
            Core::Hook::CallMethod<void>(0x009A4520, sub2E0, &a4, &a5, &a6, &a7, &a8, &a9, &a10);
            return a4 == 3;
        }
        prevPrio = curPrio;
        node = EventInternal::Field<void*>(node, 0x0C);
    }
    return false;
}

bool CEventOnFire::AffectsPed(CPed* ped) {
    if (((EventInternal::Field<uint32_t>(ped, 0x28) >> 21) & 1) == 0) return false;
    uint32_t f118 = EventInternal::Field<uint32_t>(ped, 0x118);
    if (static_cast<int8_t>(f118 & 0xFF) < 0) return false;
    if (f118 & 0x400u) return false;

    void* intel = EventInternal::Field<void*>(ped, 0x224);
    void** slots = reinterpret_cast<void**>(EventInternal::Raw(intel) + 0x44);
    for (int i = 0; i < 5; ++i) {
        if (slots[i]) {
            if (CallVSlot<int32_t>(slots[i], 0x0C / 4) == 0xFA) return false;
            break;
        }
    }
    void* slot4 = Core::Hook::CallMethod<void*>(0x009E56E0, EventInternal::Raw(intel) + 0x44, 4);
    if (slot4 && CallVSlot<int32_t>(slot4, 0x0C / 4) == 0xFF) return false;

    return !Core::Hook::CallMethod<bool>(0x00444410, ped);
}

bool CEventOnFire::TakesPriorityOver(CEvent* other) {
    int32_t p = other->VGetEventPriority();
    if (p >= 0x5F && p <= 0x60) return true;
    return VGetEventPriority() >= other->VGetEventPriority();
}

bool CEventCallForCover::AffectsPed(CPed* ped) {
    return EventInternal::Field<uint8_t>(ped, 0x211) == 0;
}

bool CEventInjuredCryForHelp::AffectsPed(CPed* ped) {
    if (EventInternal::Field<uint8_t>(ped, 0x211) != 0) return false;
    if (!CallAbsMethod<bool>(g_EvSym.Ped_IsPerformingUnkAction, ped)) return false;

    void* intel = EventInternal::Field<void*>(ped, 0x224);
    if (Core::Hook::CallMethod<void*>(0x00426850, EventInternal::Raw(intel) + 0x44, 0x76C) != nullptr) {
        CEntity* src = VGetSourceEntity();
        if (!CallAbsMethod<bool, CEntity*>(g_EvSym.PedIntel_IsFriendlyWithPed, intel, src)) {
            CallAbsMethod<void, CEntity*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, src, 1);
        }
        return false;
    }
    return true;
}

bool CEventShoutTargetPosition::AffectsPed(CPed* ped) {
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    if (m_pTarget) {
        void* intel = EventInternal::Field<void*>(ped, 0x224);
        if (!CallAbsMethod<bool, CEntity*>(g_EvSym.PedIntel_IsFriendlyWithPed, intel, m_pTarget)) {
            CallAbsMethod<void, CEntity*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, m_pTarget, 1);
        }
    }
    return true;
}

bool CEventSoundDynamic::IsReadyForResponse(CPed* ped) {
    const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
        EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);
    m_fCalculatedLevel = Core::Hook::CallMethod<float>(0x00916520, this, nullptr, pedPos);
    return true;
}

int32_t CEventSoundDynamic::GetEventType() {
    return (m_fCalculatedLevel >= ReadFloatAt(0x00D55F30)) ? EVENT_SOUND_LOUD : EVENT_SOUND_QUIET;
}

bool CEventSoundDynamic::AffectsPed(CPed* ped) {
    if (EventInternal::Field<uint8_t>(ped, 0x219) != 0) return false;
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;
    if (!VGetSourceEntity()) return false;

    const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
        EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);
    float level = Core::Hook::CallMethod<float>(0x00916520, this, nullptr, pedPos);
    if (level < ReadFloatAt(0x00D50978)) return false;

    void* intel = EventInternal::Field<void*>(ped, 0x224);
    void* evtHandler = CallVSlot<void*>(intel, 0x1C / 4);
    CEvent* curEvt = Core::Hook::CallMethod<CEvent*>(0x00A680A0, EventInternal::Raw(evtHandler) + 0x20);
    if (curEvt) {
        int32_t t = curEvt->VGetEventType();
        if (t == 0x61 || t == EVENT_SOUND_QUIET || t == EVENT_SOUND_LOUD) return false;
    }
    return true;
}

// =============================================================================
// CEventGroup & CEventGlobalGroup remaining methods (0x00AA7AE0..0x00AA8440)
// =============================================================================

void CEventGroupLayout::Flush(bool bKeepSpecialScriptCommand) {
    CEvent* saved = nullptr;
    if (bKeepSpecialScriptCommand && m_nCount > 0) {
        for (int32_t i = 0; i < m_nCount; ++i) {
            CEvent* evt = m_apEvents[i];
            if (evt->VGetEventType() == EVENT_SCRIPT_COMMAND) {
                CTask* task = EventInternal::Field<CTask*>(evt, 0x10);
                if (task && CallVSlot<int32_t>(task, 0x0C / 4) == 0xF3) {
                    saved = m_apEvents[i];
                    m_apEvents[i] = nullptr;
                    break;
                }
            }
        }
    }

    for (int32_t i = 0; i < m_nCount; ++i) {
        if (m_apEvents[i]) {
            m_apEvents[i]->VCallDelete(1);
            m_apEvents[i] = nullptr;
        }
    }
    m_nCount = 0;
    if (saved) {
        m_apEvents[0] = saved;
        m_nCount = 1;
    }
}

void CEventGroupLayout::Remove(CEvent* pEvent) {
    if (!pEvent) return;
    for (int32_t i = 0; i < m_nCount; ++i) {
        if (m_apEvents[i] == pEvent) {
            m_apEvents[i] = nullptr;
            pEvent->VCallDelete(1);
            return;
        }
    }
}

bool CEventGroupLayout::HasEventOfType(CEvent* pEvent) {
    if (!pEvent) return true;
    for (int32_t i = 0; i < m_nCount; ++i) {
        int32_t curType = m_apEvents[i]->VGetEventType();
        if (pEvent->VGetEventType() == curType) return true;
    }
    return false;
}

bool CEventGroupLayout::HasSimilarEvent(CEvent* pEvent) {
    for (int32_t i = 0; i < m_nCount; ++i) {
        CEvent* cur = m_apEvents[i];
        if (cur && cur != pEvent && cur->VCanBeCombinedWith(pEvent)) {
            return true;
        }
    }
    return false;
}

CEvent* CEventGroupLayout::GetEventOfType(int32_t nEventType) {
    for (int32_t i = 0; i < m_nCount; ++i) {
        if (m_apEvents[i]->VGetEventType() == nEventType) {
            return m_apEvents[i];
        }
    }
    return nullptr;
}

void CEventGroupLayout::RemoveEventsOfType(int32_t nEventType) {
    for (int32_t i = 0; i < m_nCount; ++i) {
        if (m_apEvents[i]->VGetEventType() == nEventType) {
            if (m_apEvents[i]) {
                m_apEvents[i]->VCallDelete(1);
            }
            m_apEvents[i] = nullptr;
        }
    }
}

bool CEventGroupLayout::HasEvent(CEvent* pEvent) {
    for (int32_t i = 0; i < m_nCount; ++i) {
        if (m_apEvents[i] == pEvent) return true;
    }
    return false;
}

void CEventGroupLayout::TickEvents() {
    for (int32_t i = 0; i < m_nCount; ++i) {
        m_apEvents[i]->m_nTimeActive += 1;
    }
}

void CEventGroupLayout::Compact() {
    CEvent* temp[16];
    int32_t dst = 0;
    for (int32_t i = 0; i < m_nCount; ++i) {
        if (m_apEvents[i]) {
            temp[dst++] = m_apEvents[i];
            m_apEvents[i] = nullptr;
        }
    }
    m_nCount = dst;
    for (int32_t i = 0; i < m_nCount; ++i) {
        m_apEvents[i] = temp[i];
    }
}

void CEventGroupLayout::RemoveInvalidEvents(bool bKeepScriptCommand) {
    for (int32_t i = 0; i < m_nCount; ++i) {
        CEvent* evt = m_apEvents[i];
        if (!evt) continue;
        if (evt->VIsValid(m_pPed)) {
            if (!bKeepScriptCommand || evt->VGetEventType() == EVENT_SCRIPT_COMMAND) {
                continue;
            }
        }
        evt->VCallDelete(1);
        m_apEvents[i] = nullptr;
    }
}

CEvent* CEventGroupLayout::GetLowestPriorityEvent() {
    CEvent* best = nullptr;
    int32_t bestPrio = 0x69;
    for (int32_t i = 0; i < m_nCount; ++i) {
        CEvent* evt = m_apEvents[i];
        int32_t prio = evt->VGetEventPriority();
        if (evt->VGetEventType() != EVENT_SCRIPT_COMMAND && prio <= bestPrio) {
            bestPrio = prio;
            best = evt;
        }
    }
    return best;
}

CEvent* CEventGroupLayout::GetHighestPriorityEvent() {
    CEvent* best = nullptr;
    int32_t bestPrio = -1;
    for (int32_t i = 0; i < m_nCount; ++i) {
        CEvent* evt = m_apEvents[i];
        int32_t prio = evt->VGetEventPriority();
        if (evt->VGetEventType() == EVENT_SCRIPT_COMMAND) {
            if (prio > bestPrio &&
                evt->VIsReadyForResponse(m_pPed) &&
                evt->VIsValid(m_pPed) &&
                Core::Hook::CallMethod<bool>(0x009164C0, evt, m_pPed)) {
                bestPrio = prio;
                best = evt;
            }
        } else {
            if (prio >= bestPrio) {
                if (evt->VIsReadyForResponse(m_pPed) &&
                    evt->VIsValid(m_pPed) &&
                    Core::Hook::CallMethod<bool>(0x009164C0, evt, m_pPed)) {
                    bestPrio = prio;
                    best = evt;
                }
            } else {
                // Must still tick event readiness (e.g., CEventGunShot delay timer)
                evt->VIsReadyForResponse(m_pPed);
            }
        }
    }
    return best;
}

bool CEventGroupLayout::HasScriptCommandOfTaskType(int32_t nTaskType) {
    for (int32_t i = 0; i < m_nCount; ++i) {
        CEvent* evt = m_apEvents[i];
        if (evt && evt->VGetEventType() == EVENT_SCRIPT_COMMAND) {
            CTask* task = EventInternal::Field<CTask*>(evt, 0x10);
            if (task && CallVSlot<int32_t>(task, 0x0C / 4) == nTaskType) {
                return true;
            }
        }
    }
    return false;
}

void CEventGroupLayout::GlobalShutdown() {
    auto*& inst = *reinterpret_cast<CEventGroupLayout**>(Core::Rebase(0x01667798));
    if (inst) {
        CallVSlot<void*, uint8_t>(inst, 0, 1);
    }
    inst = nullptr;
}

float CEventGroupLayout::GetTotalSoundLevel(CEntity* pEntity, const EvVec4* pPos) {
    float total = 0.0f;
    for (int32_t i = 0; i < m_nCount; ++i) {
        CEvent* evt = m_apEvents[i];
        if (evt->VGetSourceEntity() == pEntity || !pEntity) {
            float lvl = Core::Hook::CallMethod<float>(0x00916520, evt, pEntity, pPos);
            if (lvl > 0.0f) {
                total += Core::Hook::Call<float, float, float>(0x00916670, total, lvl);
            }
        }
    }
    return total;
}

CEvent* CEventGroupLayout::Add(CEvent* pEvent, bool bPersist, bool bAllowReplace) {
    if (m_pPed) {
        void* netObj = EventInternal::Field<void*>(m_pPed, 0x6C);
        if (netObj) {
            if (EventInternal::Field<uint8_t>(netObj, 0x0E) != 0) return nullptr;
            if (Call_49F3F0(netObj)) return nullptr;
        }
    }

    if (m_pPed) {
        bool bShouldAdd = true;
        bool bCanInform = true;
        bool bInform4B0 = false;
        bool bInform6A4 = false;

        if (pEvent->VHasEditableResponse()) {
            bInform4B0 = Core::Hook::CallMethod<bool>(0x0091C370, pEvent, m_pPed, 0x4B0);
            bInform6A4 = Core::Hook::CallMethod<bool>(0x0091C370, pEvent, m_pPed, 0x6A4);
            Core::Hook::CallMethod<bool>(0x0091C370, pEvent, m_pPed, 0x12C);
            Core::Hook::CallMethod<void>(0x0091C230, pEvent, m_pPed);
            if (!Core::Hook::CallMethod<bool>(0x00916AC0, pEvent)) {
                int32_t t = pEvent->VGetEventType();
                if ((t != EVENT_DAMAGE && t != EVENT_MELEE_ACTION) ||
                    EventInternal::Field<uint8_t>(pEvent, 0x0C) == 0) {
                    bShouldAdd = false;
                }
            }
        }

        if (EventInternal::Field<uint8_t>(m_pPed, 0x262) & 1) {
            if (!pEvent->VIsMovementEvent() && pEvent->VGetEventPriority() < 0x47) {
                int32_t t = pEvent->VGetEventType();
                if (t != EVENT_SCRIPT_COMMAND && t != EVENT_LEADER_ENTERED_CAR_AS_DRIVER &&
                    t != EVENT_LEADER_EXITED_CAR_AS_DRIVER) {
                    bShouldAdd = false;
                    bCanInform = false;
                }
            }
        }

        if (!Core::Hook::CallMethod<bool>(0x009164C0, pEvent, m_pPed)) {
            return nullptr;
        }

        if (bCanInform) {
            if (pEvent->VHasEditableResponse()) {
                if (bInform4B0) {
                    Core::Hook::CallMethod<void>(0x00916AD0, pEvent, m_pPed);
                }
                if (bInform6A4) {
                    if (pEvent->VGetEventType() != EVENT_DAMAGE ||
                        (EventInternal::Field<uint8_t>(pEvent, 0x38) & 1) == 0) {
                        Core::Hook::CallMethod<void>(0x0091C4B0, pEvent, m_pPed);
                    }
                }
                Core::Hook::CallMethod<void>(0x00916B30, pEvent, m_pPed);
            }
            void* intel = EventInternal::Field<void*>(m_pPed, 0x224);
            int32_t prio = pEvent->VGetEventPriority();
            int32_t type = pEvent->VGetEventType();
            CallAbsMethod<void, int32_t, int32_t>(g_EvSym.PedIntel_SetUnkF0F1, intel, type, prio);
        }

        if (!bShouldAdd) return nullptr;
    }

    if (m_nCount < 16) {
        if (pEvent->VGetEventType() == EVENT_GIVE_PED_TASK) {
            RemoveEventsOfType(EVENT_GIVE_PED_TASK);
            Compact();
        }
    } else {
        if (!bAllowReplace || !m_pPed) return nullptr;
        CEvent* lowest = GetLowestPriorityEvent();
        if (!lowest) return nullptr;
        if (lowest->VGetEventPriority() >= pEvent->VGetEventPriority()) return nullptr;
        Remove(lowest);
        Compact();
    }

    CEvent* cloned = pEvent->VClone();
    cloned->m_bPersist = bPersist ? 1 : 0;
    if (m_pPed) {
        cloned->VReportCriminalEvent(m_pPed);
    }
    m_apEvents[m_nCount] = cloned;
    m_nCount += 1;
    return cloned;
}

void CEventGroupLayout::ProcessCommunicateEvents(CPed* pPed) {
    for (int32_t i = 0; i < m_nCount; ++i) {
        CEvent* evt = m_apEvents[i];
        if (evt && evt->VGetEventType() == EVENT_COMMUNICATE_EVENT) {
            if (evt->VIsReadyForResponse(pPed)) {
                evt->VCallDelete(1);
                m_apEvents[i] = nullptr;
            }
        }
    }
    Compact();
}

CEventGroupLayout* CEventGroupLayout::GlobalGetInstance() {
    auto*& inst = *reinterpret_cast<CEventGroupLayout**>(Core::Rebase(0x01667798));
    if (!inst) {
        void* mem = Core::Hook::Call<void*, size_t>(0x004011D0, 0x4C);
        if (mem) {
            inst = Core::Hook::CallMethod<CEventGroupLayout*>(0x00AA83A0, mem);
        } else {
            inst = nullptr;
        }
    }
    return inst;
}

void CEventGroupLayout::AddEventsToPed(CPed* pPed) {
    if (EventInternal::Field<int32_t>(pPed, 0xA84) == 2) return;
    void* intel = EventInternal::Field<void*>(pPed, 0x224);
    auto* pedGroup = reinterpret_cast<CEventGroupLayout*>(EventInternal::Raw(intel) + 0x84);
    for (int32_t i = 0; i < m_nCount; ++i) {
        CEvent* cloned = m_apEvents[i]->VClone();
        pedGroup->Add(cloned, false, true);
        if (cloned) {
            cloned->VCallDelete(1);
        }
    }
}

// =============================================================================
// InstallEventsHooks() — Cluster A + CEventGroup remaining methods
// =============================================================================

void InstallEventsHooks() {
    ResolveEventSymbols();

    // Base & Factory
    Core::Hook::Install(0x00916470, &CEventFactory::Ctor);
    Core::Hook::Install(0x00916480, &CEventFactory::Dtor);
    Core::Hook::Install(0x0091A550, &CEventFactory::ScalarDeletingDtor);

    Core::Hook::Install(0x00916490, &CEvent::Ctor);
    Core::Hook::Install(0x009164B0, &CEvent::Dtor);
    Core::Hook::Install(0x009164F0, &CEvent::IsValid_Base);
    Core::Hook::Install(0x00496AD0, &CEvent::TakesPriorityOver_Base);
    Core::Hook::Install(0x0091C760, &CEvent::ScalarDeletingDtor);

    Core::Hook::Install(0x00916A80, &CEventEditableResponse::Ctor);
    Core::Hook::Install(0x00916AB0, &CEventEditableResponse::Dtor);
    Core::Hook::Install(0x0045A950, &CEventEditableResponse::Clone_Editable);
    Core::Hook::Install(0x0091C790, &CEventEditableResponse::ScalarDeletingDtor);

    // CEventMeleeAction
    Core::Hook::Install(0x00916C50, &CEventMeleeAction::Ctor);
    Core::Hook::Install(0x00916CA0, &CEventMeleeAction::GetLocalSoundLevel);
    Core::Hook::Install(0x00916CD0, &CEventMeleeAction::Dtor);
    Core::Hook::Install(0x00916D10, &CEventMeleeAction::TakesPriorityOver);
    Core::Hook::Install(0x00916DD0, &CEventMeleeAction::GetSourcePedIfPlayer);
    Core::Hook::Install(0x0091A5B0, &CEventMeleeAction::AffectsPed);
    Core::Hook::Install(0x0091B9D0, &CEventMeleeAction::CloneEditable);
    Core::Hook::Install(0x0091C7C0, &CEventMeleeAction::ScalarDeletingDtor);

    // CEventGunShot / WhizzedBy / BulletImpact
    Core::Hook::Install(0x00916E00, &CEventGunShot::Ctor);
    Core::Hook::Install(0x00916E90, &CEventGunShot::GetLocalSoundLevel);
    Core::Hook::Install(0x00916EC0, &CEventGunShot::Dtor);
    Core::Hook::Install(0x00916EF0, &CEventGunShot::TakesPriorityOver);
    Core::Hook::Install(0x00916FD0, &CEventGunShot::IsReadyForResponse);
    Core::Hook::Install(0x00917080, &CEventGunShot::IsValid);
    Core::Hook::Install(0x009170A0, &CEventGunShot::CanBeCombinedWith);
    Core::Hook::Install(0x0091A750, &CEventGunShot::AffectsPed);
    Core::Hook::Install(0x0091BA00, &CEventGunShot::CloneEditable);
    Core::Hook::Install(0x0091C7F0, &CEventGunShot::ScalarDeletingDtor);

    Core::Hook::Install(0x00919B70, &CEventGunShotWhizzedBy::Ctor);
    Core::Hook::Install(0x00919BA0, &CEventGunShotWhizzedBy::GetEventType);
    Core::Hook::Install(0x00919BB0, &CEventGunShotWhizzedBy::Dtor);
    Core::Hook::Install(0x0091B410, &CEventGunShotWhizzedBy::AffectsPed);
    Core::Hook::Install(0x00919D50, &CEventGunShotWhizzedBy::CanBeCombinedWith);
    Core::Hook::Install(0x0091BF40, &CEventGunShotWhizzedBy::CloneEditable);
    Core::Hook::Install(0x0091CDC0, &CEventGunShotWhizzedBy::ScalarDeletingDtor);

    Core::Hook::Install(0x00919BC0, &CEventGunShotBulletImpact::Ctor);
    Core::Hook::Install(0x00919BF0, &CEventGunShotBulletImpact::Dtor);
    Core::Hook::Install(0x00919C00, &CEventGunShotBulletImpact::AffectsPed);
    Core::Hook::Install(0x0091BF80, &CEventGunShotBulletImpact::CloneEditable);
    Core::Hook::Install(0x0091CDF0, &CEventGunShotBulletImpact::ScalarDeletingDtor);

    // CEventShocking & CEventRanOverPed
    Core::Hook::Install(0x009170D0, &CEventShocking::Ctor);
    Core::Hook::Install(0x00917110, &CEventShocking::Dtor);
    Core::Hook::Install(0x00917130, &CEventShocking::AffectsPed);
    Core::Hook::Install(0x009172A0, &CEventShocking::TakesPriorityOver);
    Core::Hook::Install(0x0091BA40, &CEventShocking::Clone);
    Core::Hook::Install(0x0091C820, &CEventShocking::ScalarDeletingDtor);

    Core::Hook::Install(0x009171A0, &CEventRanOverPed::Ctor);
    Core::Hook::Install(0x009171F0, &CEventRanOverPed::GetEventType);
    Core::Hook::Install(0x00917200, &CEventRanOverPed::Dtor);
    Core::Hook::Install(0x00917240, &CEventRanOverPed::AffectsPed);
    Core::Hook::Install(0x0091BA70, &CEventRanOverPed::Clone);
    Core::Hook::Install(0x0091C850, &CEventRanOverPed::ScalarDeletingDtor);

    // Collision Events
    Core::Hook::Install(0x009172E0, &CEventVehicleCollision::Ctor);
    Core::Hook::Install(0x00917360, &CEventVehicleCollision::Dtor);
    Core::Hook::Install(0x00917390, &CEventVehicleCollision::TakesPriorityOver);
    Core::Hook::Install(0x009173B0, &CEventVehicleCollision::AffectsPed);
    Core::Hook::Install(0x0091BAA0, &CEventVehicleCollision::Clone);
    Core::Hook::Install(0x0091C880, &CEventVehicleCollision::ScalarDeletingDtor);

    Core::Hook::Install(0x009177B0, &CEventPedCollisionWithPed::Ctor);
    Core::Hook::Install(0x00917830, &CEventPedCollisionWithPed::Dtor);
    Core::Hook::Install(0x00917860, &CEventPedCollisionWithPed::TakesPriorityOver);
    Core::Hook::Install(0x009178A0, &CEventPedCollisionWithPed::AffectsPed);
    Core::Hook::Install(0x00784530, &CEventPedCollisionWithPed::AffectsPedCore);
    Core::Hook::Install(0x0091BAF0, &CEventPedCollisionWithPed::Clone);
    Core::Hook::Install(0x0091C8B0, &CEventPedCollisionWithPed::ScalarDeletingDtor);

    Core::Hook::Install(0x009179D0, &CEventObjectCollision::Ctor);
    Core::Hook::Install(0x00917A50, &CEventObjectCollision::Dtor);
    Core::Hook::Install(0x00917A80, &CEventObjectCollision::AffectsPed);
    Core::Hook::Install(0x0091C660, &CEventObjectCollision::Clone);
    Core::Hook::Install(0x0091C8E0, &CEventObjectCollision::ScalarDeletingDtor);

    Core::Hook::Install(0x00917D90, &CEventBuildingCollision::Ctor);
    Core::Hook::Install(0x00917DF0, &CEventBuildingCollision::Dtor);
    Core::Hook::Install(0x00917E00, &CEventBuildingCollision::TakesPriorityOver);
    Core::Hook::Install(0x0091AA90, &CEventBuildingCollision::AffectsPed);
    Core::Hook::Install(0x0091BB40, &CEventBuildingCollision::Clone);
    Core::Hook::Install(0x0091C910, &CEventBuildingCollision::ScalarDeletingDtor);

    // DraggedOutCar / Potential* / PedEnteredMyVehicle / Revived / Chase / Flee / Attractor / Steal
    Core::Hook::Install(0x00917E30, &CEventDraggedOutCar::Ctor);
    Core::Hook::Install(0x00917E80, &CEventDraggedOutCar::Dtor);
    Core::Hook::Install(0x00917EC0, &CEventDraggedOutCar::AffectsPed);
    Core::Hook::Install(0x00917F60, &CEventDraggedOutCar::GetLocalSoundLevel);
    Core::Hook::Install(0x0091BB80, &CEventDraggedOutCar::CloneEditable);
    Core::Hook::Install(0x0091C940, &CEventDraggedOutCar::ScalarDeletingDtor);

    Core::Hook::Install(0x00917F10, &CEventPotentialGetRunOver::Ctor);
    Core::Hook::Install(0x00917F40, &CEventPotentialGetRunOver::GetSourceEntity);
    Core::Hook::Install(0x00917F70, &CEventPotentialGetRunOver::GetEventPriority);
    Core::Hook::Install(0x00917F80, &CEventPotentialGetRunOver::Dtor);
    Core::Hook::Install(0x00917FB0, &CEventPotentialGetRunOver::AffectsPed);
    Core::Hook::Install(0x0091BBC0, &CEventPotentialGetRunOver::CloneEditable);
    Core::Hook::Install(0x0091C970, &CEventPotentialGetRunOver::ScalarDeletingDtor);

    Core::Hook::Install(0x009180C0, &CEventPotentialWalkIntoVehicle::Ctor);
    Core::Hook::Install(0x009180F0, &CEventPotentialWalkIntoVehicle::GetEventType);
    Core::Hook::Install(0x00918100, &CEventPotentialWalkIntoVehicle::Dtor);
    Core::Hook::Install(0x0091AD70, &CEventPotentialWalkIntoVehicle::AffectsPed);
    Core::Hook::Install(0x0091BBF0, &CEventPotentialWalkIntoVehicle::CloneEditable);
    Core::Hook::Install(0x0091C9A0, &CEventPotentialWalkIntoVehicle::ScalarDeletingDtor);

    Core::Hook::Install(0x00918130, &CEventPotentialBeWalkedInto::Ctor);
    Core::Hook::Install(0x00918180, &CEventPotentialBeWalkedInto::Dtor);
    Core::Hook::Install(0x009181B0, &CEventPotentialBeWalkedInto::AffectsPed);
    Core::Hook::Install(0x0091BC20, &CEventPotentialBeWalkedInto::Clone);
    Core::Hook::Install(0x0091C9D0, &CEventPotentialBeWalkedInto::ScalarDeletingDtor);

    Core::Hook::Install(0x00918200, &CEventPedEnteredMyVehicle::Ctor);
    Core::Hook::Install(0x00918240, &CEventPedEnteredMyVehicle::GetEventPriority);
    Core::Hook::Install(0x00918250, &CEventPedEnteredMyVehicle::Dtor);
    Core::Hook::Install(0x00918290, &CEventPedEnteredMyVehicle::AffectsPed);
    Core::Hook::Install(0x0091BC50, &CEventPedEnteredMyVehicle::CloneEditable);
    Core::Hook::Install(0x0091CA00, &CEventPedEnteredMyVehicle::ScalarDeletingDtor);

    Core::Hook::Install(0x009182F0, &CEventRevived::Ctor);
    Core::Hook::Install(0x00918340, &CEventRevived::Dtor);
    Core::Hook::Install(0x00918380, &CEventRevived::AffectsPed);
    Core::Hook::Install(0x009183D0, &CEventRevived::GetEventPriority);
    Core::Hook::Install(0x0091BC80, &CEventRevived::Clone);
    Core::Hook::Install(0x0091CA30, &CEventRevived::ScalarDeletingDtor);

    Core::Hook::Install(0x009183E0, &CEventPedToChase::Ctor);
    Core::Hook::Install(0x00918410, &CEventPedToChase::GetEventType);
    Core::Hook::Install(0x00918420, &CEventPedToChase::GetEventPriority);
    Core::Hook::Install(0x00918430, &CEventPedToChase::Dtor);
    Core::Hook::Install(0x00918E40, &CEventPedToChase::AffectsPed);
    Core::Hook::Install(0x0091BCB0, &CEventPedToChase::Clone);
    Core::Hook::Install(0x0091CA60, &CEventPedToChase::ScalarDeletingDtor);

    Core::Hook::Install(0x00918460, &CEventPedToFlee::Ctor);
    Core::Hook::Install(0x00918490, &CEventPedToFlee::Dtor);
    Core::Hook::Install(0x0091BCE0, &CEventPedToFlee::Clone);
    Core::Hook::Install(0x0091CA90, &CEventPedToFlee::ScalarDeletingDtor);

    Core::Hook::Install(0x009184C0, &CEventAttractor::Ctor);
    Core::Hook::Install(0x00918500, &CEventAttractor::Dtor);
    Core::Hook::Install(0x0091AFD0, &CEventAttractor::AffectsPed);
    Core::Hook::Install(0x0091BD10, &CEventAttractor::CloneEditable);
    Core::Hook::Install(0x0091CAC0, &CEventAttractor::ScalarDeletingDtor);

    Core::Hook::Install(0x00918530, &CEventVehicleToSteal::Ctor);
    Core::Hook::Install(0x00918560, &CEventVehicleToSteal::Dtor);
    Core::Hook::Install(0x00918590, &CEventVehicleToSteal::AffectsPed);
    Core::Hook::Install(0x0091BD40, &CEventVehicleToSteal::Clone);
    Core::Hook::Install(0x0091CAF0, &CEventVehicleToSteal::ScalarDeletingDtor);

    // Acquaintance base & AffectsPed overrides
    Core::Hook::Install(0x00918660, &CEventAcquaintancePed::Ctor);
    Core::Hook::Install(0x00918690, &CEventAcquaintancePed::Dtor);
    Core::Hook::Install(0x009186C0, &CEventAcquaintancePed::TakesPriorityOver);
    Core::Hook::Install(0x00918740, &CEventAcquaintancePed::AffectsPed);
    Core::Hook::Install(0x0091CB20, &CEventAcquaintancePed::ScalarDeletingDtor);
    Core::Hook::Install(0x009187B0, &CEventAcquaintancePedHate::AffectsPed);
    Core::Hook::Install(0x00918810, &CEventAcquaintancePedDislike::AffectsPed);
    Core::Hook::Install(0x00918840, &CEventAcquaintancePedWanted::AffectsPed);
    Core::Hook::Install(0x00918860, &CEventSeenCop::AffectsPed);
    Core::Hook::Install(0x0091B150, &CEventAcquaintancePedHateBadlyLit::AffectsPed);

    // GunAimedAt / ScriptCommand / GivePedTask
    Core::Hook::Install(0x00918870, &CEventGunAimedAt::Ctor);
    Core::Hook::Install(0x009188A0, &CEventGunAimedAt::GetEventType);
    Core::Hook::Install(0x009188B0, &CEventGunAimedAt::Dtor);
    Core::Hook::Install(0x009188E0, &CEventGunAimedAt::TakesPriorityOver);
    Core::Hook::Install(0x00918980, &CEventGunAimedAt::AffectsPed);
    Core::Hook::Install(0x00918AD0, &CEventGunAimedAt::GetSourcePedIfPlayer);
    Core::Hook::Install(0x0091BD70, &CEventGunAimedAt::CloneEditable);
    Core::Hook::Install(0x0091CB50, &CEventGunAimedAt::ScalarDeletingDtor);

    Core::Hook::Install(0x00918AF0, &CEventScriptCommand::Ctor);
    Core::Hook::Install(0x00918B20, &CEventScriptCommand::Dtor);
    Core::Hook::Install(0x00918B60, &CEventScriptCommand::IsValid);
    Core::Hook::Install(0x00918BB0, &CEventScriptCommand::AffectsPed);
    Core::Hook::Install(0x00918C00, &CEventScriptCommand::GetEventPriority);
    Core::Hook::Install(0x00918CE0, &CEventScriptCommand::CloneTask);
    Core::Hook::Install(0x00918DA0, &CEventScriptCommand::TakesPriorityOver);
    Core::Hook::Install(0x0091C6B0, &CEventScriptCommand::Clone);
    Core::Hook::Install(0x0091CB80, &CEventScriptCommand::ScalarDeletingDtor);

    Core::Hook::Install(0x00918C90, &CEventGivePedTask::Ctor);
    Core::Hook::Install(0x00918CC0, &CEventGivePedTask::Dtor);
    Core::Hook::Install(0x00918D00, &CEventGivePedTask::IsValid);
    Core::Hook::Install(0x00918D50, &CEventGivePedTask::AffectsPed);
    Core::Hook::Install(0x0091C6F0, &CEventGivePedTask::Clone);
    Core::Hook::Install(0x0091CBB0, &CEventGivePedTask::ScalarDeletingDtor);

    // InAir / MustLeaveBoat / VehicleOnFire / InWater / StuckInAir
    Core::Hook::Install(0x00918E10, &CEventInAir::Ctor);
    Core::Hook::Install(0x00918E20, &CEventInAir::GetEventPriority);
    Core::Hook::Install(0x00918E30, &CEventInAir::Dtor);
    Core::Hook::Install(0x0091B240, &CEventInAir::AffectsPed);
    Core::Hook::Install(0x0091BDA0, &CEventInAir::Clone);
    Core::Hook::Install(0x0091CBE0, &CEventInAir::ScalarDeletingDtor);

    Core::Hook::Install(0x00918F50, &CEventMustLeaveBoat::Ctor);
    Core::Hook::Install(0x00918F80, &CEventMustLeaveBoat::GetEventType);
    Core::Hook::Install(0x00918F90, &CEventMustLeaveBoat::GetEventPriority);
    Core::Hook::Install(0x00918FA0, &CEventMustLeaveBoat::Dtor);
    Core::Hook::Install(0x00918FD0, &CEventMustLeaveBoat::AffectsPed);
    Core::Hook::Install(0x009195C0, &CEventMustLeaveBoat::IsValid);
    Core::Hook::Install(0x0091BDC0, &CEventMustLeaveBoat::Clone);
    Core::Hook::Install(0x0091CC10, &CEventMustLeaveBoat::ScalarDeletingDtor);

    Core::Hook::Install(0x00919200, &CEventVehicleOnFire::Ctor);
    Core::Hook::Install(0x00919230, &CEventVehicleOnFire::GetEventType);
    Core::Hook::Install(0x00919240, &CEventVehicleOnFire::GetLocalSoundLevel);
    Core::Hook::Install(0x00919250, &CEventVehicleOnFire::Dtor);
    Core::Hook::Install(0x00919280, &CEventVehicleOnFire::AffectsPed);
    Core::Hook::Install(0x0091BDF0, &CEventVehicleOnFire::CloneEditable);
    Core::Hook::Install(0x0091CC40, &CEventVehicleOnFire::ScalarDeletingDtor);

    Core::Hook::Install(0x00919370, &CEventInWater::Ctor);
    Core::Hook::Install(0x00919390, &CEventInWater::GetEventPriority);
    Core::Hook::Install(0x009193A0, &CEventInWater::Dtor);
    Core::Hook::Install(0x009193B0, &CEventInWater::AffectsPed);
    Core::Hook::Install(0x00919430, &CEventInWater::TakesPriorityOver);
    Core::Hook::Install(0x0091BE20, &CEventInWater::Clone);
    Core::Hook::Install(0x0091CC70, &CEventInWater::ScalarDeletingDtor);

    Core::Hook::Install(0x00919490, &CEventStuckInAir::Ctor);
    Core::Hook::Install(0x009194C0, &CEventStuckInAir::Dtor);
    Core::Hook::Install(0x009194F0, &CEventStuckInAir::AffectsPed);
    Core::Hook::Install(0x00919520, &CEventStuckInAir::TakesPriorityOver);
    Core::Hook::Install(0x00919570, &CEventStuckInAir::GetEventPriority);
    Core::Hook::Install(0x0091BE50, &CEventStuckInAir::Clone);
    Core::Hook::Install(0x0091CCA0, &CEventStuckInAir::ScalarDeletingDtor);

    // CopCarBeingStolen / CarUndriveable / WalkIntoFire / FireNearby / Communicate / Panicked / LockOn / CarRoof / StaticCount / Climb / Switch2NM
    Core::Hook::Install(0x00919620, &CEventCopCarBeingStolen::Ctor);
    Core::Hook::Install(0x00919660, &CEventCopCarBeingStolen::GetEventPriority);
    Core::Hook::Install(0x00919670, &CEventCopCarBeingStolen::Dtor);
    Core::Hook::Install(0x009196B0, &CEventCopCarBeingStolen::AffectsPed);
    Core::Hook::Install(0x0091BE80, &CEventCopCarBeingStolen::Clone);
    Core::Hook::Install(0x0091CCD0, &CEventCopCarBeingStolen::ScalarDeletingDtor);

    Core::Hook::Install(0x00919930, &CEventCarUndriveable::Ctor);
    Core::Hook::Install(0x00919960, &CEventCarUndriveable::Dtor);
    Core::Hook::Install(0x00919990, &CEventCarUndriveable::AffectsPed);
    Core::Hook::Install(0x0091BEB0, &CEventCarUndriveable::Clone);
    Core::Hook::Install(0x0091CD30, &CEventCarUndriveable::ScalarDeletingDtor);

    Core::Hook::Install(0x00919A00, &CEventPotentialWalkIntoFire::Ctor);
    Core::Hook::Install(0x00919A90, &CEventPotentialWalkIntoFire::GetEventPriority);
    Core::Hook::Install(0x00919AA0, &CEventPotentialWalkIntoFire::Dtor);
    Core::Hook::Install(0x0091B320, &CEventPotentialWalkIntoFire::AffectsPed);
    Core::Hook::Install(0x0091BEE0, &CEventPotentialWalkIntoFire::CloneEditable);
    Core::Hook::Install(0x0091CD60, &CEventPotentialWalkIntoFire::ScalarDeletingDtor);

    Core::Hook::Install(0x00919AB0, &CEventFireNearby::Ctor);
    Core::Hook::Install(0x00919AE0, &CEventFireNearby::Dtor);
    Core::Hook::Install(0x00919AF0, &CEventFireNearby::AffectsPed);
    Core::Hook::Install(0x0091BF10, &CEventFireNearby::CloneEditable);
    Core::Hook::Install(0x0091CD90, &CEventFireNearby::ScalarDeletingDtor);

    Core::Hook::Install(0x0091B620, &CEventCommunicateEvent::Ctor);
    Core::Hook::Install(0x00919E90, &CEventCommunicateEvent::Dtor);
    Core::Hook::Install(0x00919F00, &CEventCommunicateEvent::IsReadyForResponse);
    Core::Hook::Install(0x00919F60, &CEventCommunicateEvent::AffectsPed);
    Core::Hook::Install(0x0091BFC0, &CEventCommunicateEvent::Clone);
    Core::Hook::Install(0x0091CE20, &CEventCommunicateEvent::ScalarDeletingDtor);

    Core::Hook::Install(0x00919FF0, &CEventSeenPanickedPed::Ctor);
    Core::Hook::Install(0x0091A020, &CEventSeenPanickedPed::Dtor);
    Core::Hook::Install(0x0091B6C0, &CEventSeenPanickedPed::AffectsPed);
    Core::Hook::Install(0x0091C010, &CEventSeenPanickedPed::CloneEditable);
    Core::Hook::Install(0x0091CE50, &CEventSeenPanickedPed::ScalarDeletingDtor);

    Core::Hook::Install(0x0091A050, &CEventPlayerLockOnTarget::Ctor);
    Core::Hook::Install(0x0091A0A0, &CEventPlayerLockOnTarget::Dtor);
    Core::Hook::Install(0x0091CEB0, &CEventPlayerLockOnTarget::AffectsPed);
    Core::Hook::Install(0x0091C040, &CEventPlayerLockOnTarget::Clone);
    Core::Hook::Install(0x0091CE80, &CEventPlayerLockOnTarget::ScalarDeletingDtor);

    Core::Hook::Install(0x0091A0E0, &CEventPedOnCarRoof::Ctor);
    Core::Hook::Install(0x0091A120, &CEventPedOnCarRoof::Dtor);
    Core::Hook::Install(0x0091A160, &CEventPedOnCarRoof::AffectsPed);
    Core::Hook::Install(0x0091C070, &CEventPedOnCarRoof::Clone);
    Core::Hook::Install(0x0091CFC0, &CEventPedOnCarRoof::ScalarDeletingDtor);

    Core::Hook::Install(0x0091A1A0, &CEventStaticCountReachedMax::Ctor);
    Core::Hook::Install(0x0091A1C0, &CEventStaticCountReachedMax::GetEventType);
    Core::Hook::Install(0x0091A1D0, &CEventStaticCountReachedMax::GetEventPriority);
    Core::Hook::Install(0x0091A1E0, &CEventStaticCountReachedMax::Dtor);
    Core::Hook::Install(0x0091A1F0, &CEventStaticCountReachedMax::AffectsPed);
    Core::Hook::Install(0x0091C0F0, &CEventStaticCountReachedMax::Clone);
    Core::Hook::Install(0x0091CFF0, &CEventStaticCountReachedMax::ScalarDeletingDtor);

    Core::Hook::Install(0x0091A210, &CEventClimbLadderOnRoute::Ctor);
    Core::Hook::Install(0x0091A270, &CEventClimbLadderOnRoute::Dtor);
    Core::Hook::Install(0x0091A350, &CEventClimbLadderOnRoute::AffectsPed);
    Core::Hook::Install(0x0091C120, &CEventClimbLadderOnRoute::Clone);
    Core::Hook::Install(0x0091D020, &CEventClimbLadderOnRoute::ScalarDeletingDtor);

    Core::Hook::Install(0x0091A280, &CEventClimbNavMeshOnRoute::Ctor);
    Core::Hook::Install(0x0091A310, &CEventClimbNavMeshOnRoute::GetEventType);
    Core::Hook::Install(0x0091A320, &CEventClimbNavMeshOnRoute::Dtor);
    Core::Hook::Install(0x0091C160, &CEventClimbNavMeshOnRoute::Clone);
    Core::Hook::Install(0x0091D050, &CEventClimbNavMeshOnRoute::ScalarDeletingDtor);

    Core::Hook::Install(0x0091A380, &CEventSwitch2NM::Ctor);
    Core::Hook::Install(0x0091A3B0, &CEventSwitch2NM::GetEventType);
    Core::Hook::Install(0x0091A3E0, &CEventSwitch2NM::GetEventPriority);
    Core::Hook::Install(0x0091A3F0, &CEventSwitch2NM::Dtor);
    Core::Hook::Install(0x0091A410, &CEventSwitch2NM::AffectsPed);
    Core::Hook::Install(0x0091C0A0, &CEventSwitch2NM::Clone);
    Core::Hook::Install(0x0091D080, &CEventSwitch2NM::ScalarDeletingDtor);

    // Cluster A AI-event virtual methods
    Core::Hook::Install(0x00918010, &CEventImminentDanger::AffectsPed);
    Core::Hook::Install(0x00918E70, &CEventLeaderEnteredCarAsDriver::TakesPriorityOver);
    Core::Hook::Install(0x00918E90, &CEventLeaderEnteredCover::AffectsPed);
    Core::Hook::Install(0x00919030, &CEventOnFire::AffectsPed);
    Core::Hook::Install(0x009190C0, &CEventOnFire::TakesPriorityOver);
    Core::Hook::Install(0x00919110, &CEventCallForCover::AffectsPed);
    Core::Hook::Install(0x00919130, &CEventInjuredCryForHelp::AffectsPed);
    Core::Hook::Install(0x009191A0, &CEventShoutTargetPosition::AffectsPed);
    Core::Hook::Install(0x00919D90, &CEventSoundDynamic::IsReadyForResponse);
    Core::Hook::Install(0x00919DB0, &CEventSoundDynamic::GetEventType);
    Core::Hook::Install(0x00919DD0, &CEventSoundDynamic::AffectsPed);

    // Remaining CEventGroup / CEventGlobalGroup methods (Ctor/Dtor/SDtor are in EventHandler.cpp)
    Core::Hook::Install(0x00AA7AE0, &CEventGroupLayout::Flush);
    Core::Hook::Install(0x00AA7B90, &CEventGroupLayout::Remove);
    Core::Hook::Install(0x00AA7BE0, &CEventGroupLayout::HasEventOfType);
    Core::Hook::Install(0x00AA7C50, &CEventGroupLayout::HasSimilarEvent);
    Core::Hook::Install(0x00AA7CA0, &CEventGroupLayout::GetEventOfType);
    Core::Hook::Install(0x00AA7CF0, &CEventGroupLayout::RemoveEventsOfType);
    Core::Hook::Install(0x00AA7D40, &CEventGroupLayout::HasEvent);
    Core::Hook::Install(0x00AA7D70, &CEventGroupLayout::TickEvents);
    Core::Hook::Install(0x00AA7DA0, &CEventGroupLayout::Compact);
    Core::Hook::Install(0x00AA7E00, &CEventGroupLayout::RemoveInvalidEvents);
    Core::Hook::Install(0x00AA7E60, &CEventGroupLayout::GetLowestPriorityEvent);
    Core::Hook::Install(0x00AA7ED0, &CEventGroupLayout::GetHighestPriorityEvent);
    Core::Hook::Install(0x00AA7FB0, &CEventGroupLayout::HasScriptCommandOfTaskType);
    Core::Hook::Install(0x00AA8010, &CEventGroupLayout::GlobalShutdown);
    Core::Hook::Install(0x00AA8030, &CEventGroupLayout::GetTotalSoundLevel);
    Core::Hook::Install(0x00AA80D0, &CEventGroupLayout::Add);
    Core::Hook::Install(0x00AA8340, &CEventGroupLayout::ProcessCommunicateEvents);
    Core::Hook::Install(0x00AA83F0, &CEventGroupLayout::GlobalGetInstance);
    Core::Hook::Install(0x00AA8440, &CEventGroupLayout::AddEventsToPed);
}

