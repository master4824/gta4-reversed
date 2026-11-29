#include "StdInc.h"
#include "Game/Events.h"
#include "Core/Hook.h"

#include <cmath>
#include <cstring>
#include <intrin.h>

namespace {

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

inline void* PoolAlloc(uintptr_t idaPoolPtrAddr) {
    void* pool = *reinterpret_cast<void**>(Core::Rebase(idaPoolPtrAddr));
    return Core::Hook::CallMethod<void*>(0x00439CB0, pool);
}

inline void PoolFree(uintptr_t idaPoolPtrAddr, void* elem) {
    void* pool = *reinterpret_cast<void**>(Core::Rebase(idaPoolPtrAddr));
    Core::Hook::CallMethod<void>(0x00448300, pool, elem);
}

// TLS RAGE allocator free (fs:[0x2C] -> [0] -> [+8] -> vt[3](ptr))
static __declspec(noinline) void RageTlsFree(void* ptr) {
    uintptr_t* tlsArr = *reinterpret_cast<uintptr_t**>(__readfsdword(0x2C));
    void* alloc = *reinterpret_cast<void**>(tlsArr[0] + 8);
    CallVSlot<void>(alloc, 3, ptr);
}

// Custom LTCG register thunks called from CEventHandlerNY::vt[2] (0x0045ABE0)
static __declspec(noinline) void Call_45BD70(void* handler, void* evt) {
    uintptr_t fn = Core::Rebase(0x0045BD70);
    __asm {
        mov eax, fn
        mov ecx, evt
        mov edx, handler
        push esi
        mov esi, edx
        push ecx
        call eax
        pop esi
    }
}

static __declspec(noinline) void Call_45D440(void* handler, void* evt) {
    uintptr_t fn = Core::Rebase(0x0045D440);
    __asm {
        mov ecx, fn
        mov eax, evt
        mov edx, handler
        push edx
        call ecx
    }
}

static __declspec(noinline) void Call_45D4C0(void* handler, void* evt) {
    uintptr_t fn = Core::Rebase(0x0045D4C0);
    __asm {
        mov ecx, fn
        mov eax, evt
        mov edx, handler
        push edi
        mov edi, edx
        call ecx
        pop edi
    }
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

inline uint32_t ReadU32At(uintptr_t idaAddr) {
    return *reinterpret_cast<const uint32_t*>(Core::Rebase(idaAddr));
}

inline uint32_t ReadGameTimeMs() {
    return *reinterpret_cast<const uint32_t*>(Core::Rebase(0x011DDE74));
}

inline CTask* AllocTaskFlee_AA8890(CEntity* target) {
    void* mem = PoolAlloc(0x0164B01C);
    if (!mem) return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00AA8890, mem, target, 1,
        ReadFloatAt(0x00D90200), ReadU32At(0x00D90204), ReadU32At(0x00D90248),
        ReadU32At(0x00D9024C), ReadFloatAt(0x00D90250), ReadU32At(0x00D90208), ReadFloatAt(0x00D9020C));
}

inline CTask* AllocTaskFlee_AA8600(CEntity* target) {
    void* mem = PoolAlloc(0x0164B01C);
    if (!mem) return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00AA8600, mem, target, 1,
        ReadFloatAt(0x00D90200), ReadU32At(0x00D90204), ReadU32At(0x00D90208), ReadFloatAt(0x00D9020C), 0);
}

inline CTask* AllocTaskCombat_A74C30(CEntity* target) {
    void* mem = PoolAlloc(0x0164B01C);
    if (!mem) return nullptr;
    return Core::Hook::CallMethod<CTask*>(0x00A74C30, mem, target, 0.0f);
}

inline CTask* AllocTaskReact_A211F0(CPed* ped, CEntity* target, int32_t mode) {
    void* mem = PoolAlloc(0x0164B01C);
    if (!mem) return nullptr;
    int32_t val = Core::Hook::Call<int32_t, CPed*>(0x00A1F440, ped);
    return Core::Hook::CallMethod<CTask*>(0x00A211F0, mem, mode, 1, val, target, 0, 0);
}

} // namespace

// =============================================================================
// CEventFactoryNY & CEventScannerNY (0x00441E00, 0x004519D0)
// =============================================================================

CEventFactoryNY* CEventFactoryNY::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventFactoryNY));
    CEventFactory::Dtor();
    if (flags & 1) {
        RageTlsFree(this);
    }
    return this;
}

CEventScannerNY* CEventScannerNY::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventScannerNY));
    Core::Hook::CallMethod<void>(0x00A53AD0, this);
    if (flags & 1) {
        RageTlsFree(this);
    }
    return this;
}

// =============================================================================
// CEventAcquaintancePed* subclasses
// =============================================================================

CEventAcquaintancePedHate* CEventAcquaintancePedHate::Ctor(CEntity* ped) {
    CEventAcquaintancePed::Ctor(ped);
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventAcquaintancePedHate));
    return this;
}

int32_t CEventAcquaintancePedHate::GetEventType()     { return EVENT_ACQUAINTANCE_PED_HATE; }
int32_t CEventAcquaintancePedHate::GetEventPriority() { return 0x1F; }

CEvent* CEventAcquaintancePedHate::CloneEditable() {
    auto* mem = static_cast<CEventAcquaintancePedHate*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pPed);
}

CEventAcquaintancePedHate* CEventAcquaintancePedHate::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventAcquaintancePedHate));
    CEventAcquaintancePed::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEventAcquaintancePedDislike* CEventAcquaintancePedDislike::Ctor(CEntity* ped) {
    CEventAcquaintancePed::Ctor(ped);
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventAcquaintancePedDislike));
    return this;
}

CEvent* CEventAcquaintancePedDislike::CloneEditable() {
    auto* mem = static_cast<CEventAcquaintancePedDislike*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pPed);
}

CEventAcquaintancePedDislike* CEventAcquaintancePedDislike::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventAcquaintancePedDislike));
    CEventAcquaintancePed::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEventAcquaintancePedWanted* CEventAcquaintancePedWanted::Ctor(CEntity* ped) {
    CEventAcquaintancePed::Ctor(ped);
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventAcquaintancePedWanted));
    return this;
}

int32_t CEventAcquaintancePedWanted::GetEventType() { return EVENT_ACQUAINTANCE_PED_WANTED; }

CEvent* CEventAcquaintancePedWanted::CloneEditable() {
    auto* mem = static_cast<CEventAcquaintancePedWanted*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pPed);
}

CEventAcquaintancePedWanted* CEventAcquaintancePedWanted::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventAcquaintancePedWanted));
    CEventAcquaintancePed::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEvent* CEventAcquaintancePedRespect::CloneEditable() {
    auto* mem = static_cast<CEventAcquaintancePedRespect*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    mem->CEventAcquaintancePed::Ctor(m_pPed);
    mem->m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventAcquaintancePedRespect));
    return mem;
}

CEventAcquaintancePedRespect* CEventAcquaintancePedRespect::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventAcquaintancePedRespect));
    CEventAcquaintancePed::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEvent* CEventAcquaintancePedLike::CloneEditable() {
    auto* mem = static_cast<CEventAcquaintancePedLike*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    mem->CEventAcquaintancePed::Ctor(m_pPed);
    mem->m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventAcquaintancePedLike));
    return mem;
}

CEventAcquaintancePedLike* CEventAcquaintancePedLike::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventAcquaintancePedLike));
    CEventAcquaintancePed::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEventAcquaintancePedHateBadlyLit* CEventAcquaintancePedHateBadlyLit::Ctor(CEntity* ped, uint32_t startTime, const EvVec4* pos) {
    CEventAcquaintancePed::Ctor(ped);
    m_vftable     = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventAcquaintancePedHateBadlyLit));
    m_nStartTime  = startTime;
    m_vPosition.x = pos->x;
    m_vPosition.y = pos->y;
    m_vPosition.z = pos->z;
    if (m_nStartTime == 0xFFFFFFFFu) {
        m_nStartTime = ReadGameTimeMs();
        const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
            EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);
        m_vPosition.x = pedPos->x;
        m_vPosition.y = pedPos->y;
        m_vPosition.z = pedPos->z;
        m_vPosition.w = pedPos->w;
    }
    return this;
}

CEvent* CEventAcquaintancePedHateBadlyLit::CloneEditable() {
    auto* mem = static_cast<CEventAcquaintancePedHateBadlyLit*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pPed, m_nStartTime, m_vPosition.AsVec4());
}

CEventAcquaintancePedHateBadlyLit* CEventAcquaintancePedHateBadlyLit::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventAcquaintancePedHateBadlyLit));
    CEventAcquaintancePed::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEventSeenCop* CEventSeenCop::Ctor(CEntity* ped) {
    CEventAcquaintancePed::Ctor(ped);
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventSeenCop));
    return this;
}

CEvent* CEventSeenCop::CloneEditable() {
    auto* mem = static_cast<CEventSeenCop*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pPed);
}

CEventSeenCop* CEventSeenCop::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventSeenCop));
    CEventAcquaintancePed::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

// =============================================================================
// CEventPedCollisionWithPlayer, CEventPlayerCollisionWithPed, CEventScriptedAttractor
// =============================================================================

CEventPedCollisionWithPlayer* CEventPedCollisionWithPlayer::Ctor(int16_t pieceType, float damageIntensity,
                                                                 CEntity* otherPed, const EvVec4* collisionNormal,
                                                                 const EvVec4* collisionPos, int16_t moveState,
                                                                 int16_t otherMoveState) {
    CEventPedCollisionWithPed::Ctor(pieceType, damageIntensity, otherPed, collisionNormal, collisionPos, moveState, otherMoveState);
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPedCollisionWithPlayer));
    return this;
}

CEvent* CEventPedCollisionWithPlayer::Clone() {
    auto* mem = static_cast<CEventPedCollisionWithPlayer*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(static_cast<uint16_t>(m_nPieceType), m_fDamageIntensity, m_pOtherPed,
                     m_vCollisionNormal.AsVec4(), m_vCollisionPos.AsVec4(), m_nMoveState, m_nOtherMoveState);
}

CEventPedCollisionWithPlayer* CEventPedCollisionWithPlayer::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPedCollisionWithPlayer));
    CEventPedCollisionWithPed::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEventPlayerCollisionWithPed* CEventPlayerCollisionWithPed::Ctor(int16_t pieceType, float damageIntensity,
                                                                 CEntity* otherPed, const EvVec4* collisionNormal,
                                                                 const EvVec4* collisionPos, int16_t moveState,
                                                                 int16_t otherMoveState) {
    CEventPedCollisionWithPed::Ctor(pieceType, damageIntensity, otherPed, collisionNormal, collisionPos, moveState, otherMoveState);
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPlayerCollisionWithPed));
    return this;
}

CEvent* CEventPlayerCollisionWithPed::Clone() {
    auto* mem = static_cast<CEventPlayerCollisionWithPed*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(static_cast<uint16_t>(m_nPieceType), m_fDamageIntensity, m_pOtherPed,
                     m_vCollisionNormal.AsVec4(), m_vCollisionPos.AsVec4(), m_nMoveState, m_nOtherMoveState);
}

CEventPlayerCollisionWithPed* CEventPlayerCollisionWithPed::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventPlayerCollisionWithPed));
    CEventPedCollisionWithPed::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEventScriptedAttractor* CEventScriptedAttractor::Ctor(void* effect, CEntity* entity) {
    CEventAttractor::Ctor(effect, entity, 0);
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventScriptedAttractor));
    return this;
}

CEvent* CEventScriptedAttractor::CloneEditable() {
    auto* mem = static_cast<CEventScriptedAttractor*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_p2dEffect, m_pEntity);
}

CEventScriptedAttractor* CEventScriptedAttractor::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventScriptedAttractor));
    CEventAttractor::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

// =============================================================================
// CEventHealthLow, CEventHealthReallyLow, CEventLeader*
// =============================================================================

int32_t CEventHealthLow::GetEventPriority() { return 0x5C; }

CEvent* CEventHealthLow::CloneEditable() {
    auto* mem = static_cast<CEventHealthLow*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    mem->CEventEditableResponse::Ctor();
    mem->m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventHealthLow));
    return mem;
}

CEventHealthLow* CEventHealthLow::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventHealthLow));
    CEventEditableResponse::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

int32_t CEventHealthReallyLow::GetEventPriority() { return 0x5D; }

CEvent* CEventHealthReallyLow::CloneEditable() {
    auto* mem = static_cast<CEventHealthReallyLow*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    mem->CEventEditableResponse::Ctor();
    mem->m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventHealthReallyLow));
    return mem;
}

CEventHealthReallyLow* CEventHealthReallyLow::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventHealthReallyLow));
    CEventEditableResponse::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEventLeaderEnteredCarAsDriver* CEventLeaderEnteredCarAsDriver::Ctor(CEntity* vehicle) {
    CEvent::Ctor();
    m_vftable  = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventLeaderEnteredCarAsDriver));
    m_pVehicle = vehicle;
    RegisterRef(&m_pVehicle);
    return this;
}

void CEventLeaderEnteredCarAsDriver::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventLeaderEnteredCarAsDriver));
    CleanUpRef(&m_pVehicle);
    CEvent::Dtor();
}

CEvent* CEventLeaderEnteredCarAsDriver::Clone() {
    auto* mem = static_cast<CEventLeaderEnteredCarAsDriver*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pVehicle);
}

CEventLeaderEnteredCarAsDriver* CEventLeaderEnteredCarAsDriver::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEvent* CEventLeaderExitedCarAsDriver::Clone() {
    auto* mem = static_cast<CEventLeaderExitedCarAsDriver*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    mem->CEvent::Ctor();
    mem->m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventLeaderExitedCarAsDriver));
    return mem;
}

CEventLeaderExitedCarAsDriver* CEventLeaderExitedCarAsDriver::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventLeaderExitedCarAsDriver));
    CEvent::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

int32_t CEventLeaderHolsteredWeapon::GetEventPriority() { return 0x3A; }

CEvent* CEventLeaderHolsteredWeapon::Clone() {
    auto* mem = static_cast<CEventLeaderHolsteredWeapon*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    mem->CEvent::Ctor();
    mem->m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventLeaderHolsteredWeapon));
    return mem;
}

CEventLeaderHolsteredWeapon* CEventLeaderHolsteredWeapon::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventLeaderHolsteredWeapon));
    CEvent::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEvent* CEventLeaderUnholsteredWeapon::Clone() {
    auto* mem = static_cast<CEventLeaderUnholsteredWeapon*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    mem->CEvent::Ctor();
    mem->m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventLeaderUnholsteredWeapon));
    return mem;
}

CEventLeaderUnholsteredWeapon* CEventLeaderUnholsteredWeapon::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventLeaderUnholsteredWeapon));
    CEvent::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEvent* CEventLeaderEnteredCover::Clone() {
    auto* mem = static_cast<CEventLeaderEnteredCover*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    mem->CEvent::Ctor();
    mem->m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventLeaderEnteredCover));
    return mem;
}

CEventLeaderEnteredCover* CEventLeaderEnteredCover::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventLeaderEnteredCover));
    CEvent::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEvent* CEventLeaderLeftCover::Clone() {
    auto* mem = static_cast<CEventLeaderLeftCover*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    mem->CEvent::Ctor();
    mem->m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventLeaderLeftCover));
    return mem;
}

CEventLeaderLeftCover* CEventLeaderLeftCover::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventLeaderLeftCover));
    CEvent::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

// =============================================================================
// CEventNewTask, CEventFlushTasks, CEventImminentDanger, CEventOnFire
// =============================================================================

CEventNewTask* CEventNewTask::Ctor(CTask* task, int32_t priority, uint8_t bUrgent) {
    CEvent::Ctor();
    m_vftable   = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventNewTask));
    m_bUrgent   = bUrgent;
    m_pTask     = task;
    m_nPriority = priority;
    return this;
}

CEvent* CEventNewTask::Clone() {
    auto* mem = static_cast<CEventNewTask*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pTask, m_nPriority, 0);
}

CEventNewTask* CEventNewTask::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventNewTask));
    CEvent::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEvent* CEventFlushTasks::Clone() {
    auto* mem = static_cast<CEventFlushTasks*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    mem->CEvent::Ctor();
    mem->m_vftable   = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventFlushTasks));
    mem->m_nPriority = m_nPriority;
    return mem;
}

CEventFlushTasks* CEventFlushTasks::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventFlushTasks));
    CEvent::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEventImminentDanger* CEventImminentDanger::Ctor(const EvVec4* dangerPos, float radius, const EvVec4* dir,
                                                 int32_t dangerType, CEntity* entity, int32_t minReactionLevel,
                                                 uint8_t bFlag4C) {
    CEvent::Ctor();
    m_vftable           = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventImminentDanger));
    m_vDangerPos.x      = dangerPos->x;
    m_vDangerPos.y      = dangerPos->y;
    m_vDangerPos.z      = dangerPos->z;
    m_fRadius           = radius;
    m_vDirection.x      = dir->x;
    m_vDirection.y      = dir->y;
    m_vDirection.z      = dir->z;
    m_nDangerType       = dangerType;
    m_pEntity           = entity;
    m_nMinReactionLevel = minReactionLevel;
    m_bFlag4C           = bFlag4C;
    RegisterRef(&m_pEntity);
    return this;
}

void CEventImminentDanger::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventImminentDanger));
    CleanUpRef(&m_pEntity);
    CEvent::Dtor();
}

int32_t CEventImminentDanger::GetEventPriority() { return 0x45; }

CEvent* CEventImminentDanger::Clone() {
    auto* mem = static_cast<CEventImminentDanger*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_vDangerPos.AsVec4(), m_fRadius, m_vDirection.AsVec4(),
                     m_nDangerType, m_pEntity, m_nMinReactionLevel, m_bFlag4C);
}

CEventImminentDanger* CEventImminentDanger::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

int32_t CEventOnFire::GetEventPriority() { return 0x5A; }

CEvent* CEventOnFire::Clone() {
    auto* mem = static_cast<CEventOnFire*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    mem->CEvent::Ctor();
    mem->m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventOnFire));
    return mem;
}

CEventOnFire* CEventOnFire::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventOnFire));
    CEvent::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

// =============================================================================
// CEventSoundDynamic, CEventShoutTargetPosition, CEventCallForCover, CEventInjuredCryForHelp
// =============================================================================

CEventSoundDynamic* CEventSoundDynamic::Ctor(CEntity* sourceEntity, float soundRange, int32_t startTime, const EvVec4* pos) {
    CEventEditableResponse::Ctor();
    m_vftable       = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventSoundDynamic));
    m_vPosition.x   = pos->x;
    m_vPosition.y   = pos->y;
    m_vPosition.z   = pos->z;
    m_pSourceEntity = sourceEntity;
    m_fSoundRange   = soundRange;
    m_nStartTime    = startTime;
    RegisterRef(&m_pSourceEntity);

    m_pAudioRef        = nullptr;
    m_fCalculatedLevel = 0.0f;
    if (m_nStartTime == -1 && m_pSourceEntity) {
        m_nStartTime = static_cast<int32_t>(ReadGameTimeMs());
        const EvVec4* entPos = EventInternal::GetEntityPosPtr(m_pSourceEntity);
        m_vPosition.x = entPos->x;
        m_vPosition.y = entPos->y;
        m_vPosition.z = entPos->z;
        m_vPosition.w = entPos->w;
    }
    return this;
}

void CEventSoundDynamic::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventSoundDynamic));
    CleanUpRefZero(&m_pSourceEntity);
    if (m_pAudioRef) {
        Core::Hook::Call<void, void*>(0x0093C280, m_pAudioRef);
        m_pAudioRef = nullptr;
    }
    CEventEditableResponse::Dtor();
}

CEvent* CEventSoundDynamic::CloneEditable() {
    auto* mem = static_cast<CEventSoundDynamic*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pSourceEntity, m_fSoundRange, m_nStartTime, m_vPosition.AsVec4());
}

CEventSoundDynamic* CEventSoundDynamic::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEventShoutTargetPosition* CEventShoutTargetPosition::Ctor(CEntity* shouter, CEntity* target) {
    CEventEditableResponse::Ctor();
    m_vftable  = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventShoutTargetPosition));
    m_pShouter = shouter;
    RegisterRef(&m_pShouter);
    m_pTarget  = target;
    RegisterRef(&m_pTarget);
    return this;
}

void CEventShoutTargetPosition::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventShoutTargetPosition));
    CleanUpRefZero(&m_pShouter);
    CleanUpRefZero(&m_pTarget);
    CEventEditableResponse::Dtor();
}

int32_t CEventShoutTargetPosition::GetEventType()       { return EVENT_SHOUT_TARGET_POSITION; }
float   CEventShoutTargetPosition::GetLocalSoundLevel() { return ReadFloatAt(0x00E86A68); }

CEvent* CEventShoutTargetPosition::CloneEditable() {
    auto* mem = static_cast<CEventShoutTargetPosition*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pShouter, m_pTarget);
}

CEventShoutTargetPosition* CEventShoutTargetPosition::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEventCallForCover* CEventCallForCover::Ctor(CEntity* caller) {
    CEventEditableResponse::Ctor();
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventCallForCover));
    m_pCaller = caller;
    RegisterRef(&m_pCaller);
    return this;
}

void CEventCallForCover::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventCallForCover));
    CleanUpRefZero(&m_pCaller);
    CEventEditableResponse::Dtor();
}

int32_t CEventCallForCover::GetEventType() { return EVENT_CALL_FOR_COVER; }

CEvent* CEventCallForCover::CloneEditable() {
    auto* mem = static_cast<CEventCallForCover*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pCaller);
}

CEventCallForCover* CEventCallForCover::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEvent* CEventInjuredCryForHelp::CloneEditable() {
    auto* mem = static_cast<CEventInjuredCryForHelp*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    mem->CEventEditableResponse::Ctor();
    mem->m_vftable     = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventInjuredCryForHelp));
    mem->m_pInjuredPed = m_pInjuredPed;
    RegisterRef(&mem->m_pInjuredPed);
    return mem;
}

CEventInjuredCryForHelp* CEventInjuredCryForHelp::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventInjuredCryForHelp));
    CleanUpRefZero(&m_pInjuredPed);
    CEventEditableResponse::Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

// =============================================================================
// CEventDamage, CEventDeath, CEventDeadPed (0x008ADE10, 0x00AB9A00..0x00ABB760)
// =============================================================================

CEventDamage* CEventDamage::Ctor(CEntity* inflictor, uint32_t startTime, int32_t weaponType) {
    CEventEditableResponse::Ctor();
    m_vftable                = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventDamage));
    m_pInflictor             = inflictor;
    m_nStartTime             = startTime;
    m_nWeaponType            = weaponType;
    m_nDamageFlags          &= 0xBEu;
    m_pDamageResponseVftable = reinterpret_cast<void*>(g_EvSym.PedDamageResponse_VTable);
    m_nEventDamageFlags     &= 0xFCu;
    m_pDamageTask            = nullptr;
    RegisterRef(&m_pInflictor);
    return this;
}

CEventDamage* CEventDamage::CopyCtor(const CEventDamage* src) {
    CEventEditableResponse::Ctor();
    m_vftable                = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventDamage));
    m_nDamageFlags          &= 0xBEu;
    m_pDamageResponseVftable = reinterpret_cast<void*>(g_EvSym.PedDamageResponse_VTable);
    Core::Hook::CallMethod<void>(0x00ABA710, this, src);
    return this;
}

void CEventDamage::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventDamage));
    CleanUpRef(&m_pInflictor);
    if (m_pDamageTask) {
        CallVSlot<void*, uint8_t>(m_pDamageTask, 0, 1);
    }
    m_pDamageResponseVftable = reinterpret_cast<void*>(g_EvSym.PedDamageResponse_VTable);
    CEventEditableResponse::Dtor();
}

CEventDamage* CEventDamage::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

bool    CEventDamage::IsUrgent()           { return ((m_nEventDamageFlags >> 1) & 1) != 0; }
void    CEventDamage::ClearUrgent()        { m_nEventDamageFlags &= 0xFDu; }
int32_t CEventDamage::GetEventPriority()   { return (m_nEventDamageFlags & 2) ? (0x58 + 0x0B) : 0x58; }
float   CEventDamage::GetLocalSoundLevel() { return ReadFloatAt(0x00D6AA04); }

CEntity* CEventDamage::GetSourceEntity() {
    if (!m_pInflictor) return nullptr;
    if (EventInternal::IsVehicleEntity(m_pInflictor)) {
        CEntity* driver = EventInternal::Field<CEntity*>(m_pInflictor, 0xFA0);
        if (driver) return driver;
    }
    return m_pInflictor;
}

CPed* CEventDamage::GetSourcePedIfPlayer() {
    if (!m_pInflictor) return nullptr;
    uint32_t type = (EventInternal::Field<uint32_t>(m_pInflictor, 0x28) >> 6) & 0x0Fu;
    CEntity* pedEnt = nullptr;
    if (type == 3) {
        pedEnt = m_pInflictor;
    } else if (type == 2) {
        pedEnt = EventInternal::Field<CEntity*>(m_pInflictor, 0xFA0);
    }
    if (pedEnt && EventInternal::Field<uint8_t>(pedEnt, 0x219) != 0) {
        return reinterpret_cast<CPed*>(pedEnt);
    }
    return nullptr;
}

void CEventDamage::ReportCriminalEvent(CPed* ped) {
    if (m_fArmourLost + m_fHealthLost <= 0.0f) return;

    CPed* criminal = VGetSourcePedIfPlayer();
    if (criminal) {
        void* wInfo = Core::Hook::Call<void*, int32_t>(0x00924E80, m_nWeaponType);
        bool isCop = (EventInternal::Field<int32_t>(EventInternal::Field<void*>(ped, 0x21C), 0x12C) == 2);
        if (EventInternal::Field<int32_t>(wInfo, 8) == 0 || m_nWeaponType == 0x2E) {
            Core::Hook::Call<void, int32_t, CPed*, CPed*>(0x00AB3B60, isCop ? 0x0C : 0x0B, ped, criminal);
        } else if (m_nWeaponType == 0x31 || m_nWeaponType == 0x32) {
            Core::Hook::Call<void, int32_t, CPed*, CPed*>(0x00AB3B60, isCop ? 0x10 : 0x0F, ped, criminal);
        }
    }

    void* wInfo = Core::Hook::Call<void*, int32_t>(0x00924E80, m_nWeaponType);
    if (((EventInternal::Field<uint32_t>(wInfo, 0x20) >> 5) & 1) != 0 && EventInternal::IsPedEntity(m_pInflictor)) {
        const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
            EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);
        Core::Hook::Call<void, int32_t, const EvVec4*, CPed*, CEntity*, int32_t, float>(0x00987730, 0x1C, pedPos, ped, m_pInflictor, 0, 0.0f);
    }
}

bool CEventDamage::ShouldBeCommunicated(CPed* /*ped*/) {
    if (!VGetSourceEntity()) return false;
    return m_nWeaponType != 0x35;
}

bool CEventDamage::TakesPriorityOver(CEvent* other) {
    int32_t oType = other->VGetEventType();
    if (oType == EVENT_IN_WATER && (m_nDamageFlags & 4) && m_bAddToEventGroup != 0) return true;
    if (oType == EVENT_ON_FIRE  && (m_nDamageFlags & 4) && m_bAddToEventGroup != 0) return true;

    if (EventInternal::IsPedEntity(m_pInflictor) &&
        EventInternal::Field<uint8_t>(m_pInflictor, 0x219) != 0 &&
        other->VGetEventType() == EVENT_DAMAGE) {
        (void)other->VGetSourceEntity();
        return true;
    }

    if (other->VGetEventType() == EVENT_DAMAGE) {
        if (VGetSourceEntity() != other->VGetSourceEntity()) return true;
        if ((m_nDamageFlags & 4) && m_bAddToEventGroup != 0) return true;
    }

    if (other->VGetEventType() == EVENT_SWITCH_2_NM && m_pDamageTask) {
        void* nm = Core::Hook::Call<void*, void*, int32_t, void*, void*, int32_t>(0x00D0F75A, m_pDamageTask, 0, g_EvSym.RTTI_CTask, g_EvSym.RTTI_CTaskSimpleNM, 0);
        if (nm) return true;
    }

    return VGetEventPriority() >= other->VGetEventPriority();
}

bool CEventDamage::AffectsPed(CPed* ped) {
    if ((m_nDamageFlags & 1) == 0 || (m_nDamageFlags & 2) == 0) return false;

    void* intel = EventInternal::Field<void*>(ped, 0x224);
    if (EventInternal::IsPedDeadOrNoIntel(ped)) {
        void** slots = reinterpret_cast<void**>(EventInternal::Raw(intel) + 0x44);
        void* activeTask = nullptr;
        for (int i = 0; i < 5; ++i) {
            if (slots[i]) {
                activeTask = slots[i];
                break;
            }
        }
        if (activeTask && CallVSlot<int32_t>(activeTask, 0x0C / 4) == 0xDA) return false;
        if (Core::Hook::CallMethod<void*>(0x00426850, EventInternal::Raw(intel) + 0x44, 0xD9) != nullptr) {
            return false;
        }
    }

    if (m_bAddToEventGroup == 0 && EventInternal::IsPedEntity(m_pInflictor)) {
        void* infIntel = EventInternal::Field<void*>(m_pInflictor, 0x224);
        void* infTask  = Core::Hook::CallMethod<void*>(0x00438B00, infIntel);
        if (infTask && CallVSlot<int32_t>(infTask, 0x0C / 4) == 0x403) {
            const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
                EventInternal::Raw(EventInternal::Field<void*>(ped, 0x20)) + 0x30);
            const EvVec4* infPos = EventInternal::GetEntityPosPtr(m_pInflictor);
            alignas(16) EvVec4 dir{ infPos->x - pedPos->x, infPos->y - pedPos->y, infPos->z - pedPos->z, 0.0f };
            Core::Hook::CallMethod<void>(0x0042F5D0, &dir);

            float vis = CallAbsMethod<float, CEntity*, int32_t>(g_EvSym.PedIntel_ComputeUnk9C2330, intel, m_pInflictor, 0);
            if (vis <= 0.0f) return false;

            void* pedMat = EventInternal::Field<void*>(ped, 0x20);
            float dot = EventInternal::Field<float>(pedMat, 0x10) * dir.x
                      + EventInternal::Field<float>(pedMat, 0x14) * dir.y
                      + EventInternal::Field<float>(pedMat, 0x18) * dir.z;
            if (dot < ReadFloatAt(0x01661CD0)) return false;
        }
    }

    if (m_bAddToEventGroup != 0 && EventInternal::IsPedEntity(m_pInflictor)) {
        if (!CallAbsMethod<bool, CEntity*>(g_EvSym.PedIntel_IsFriendlyWithPed, intel, m_pInflictor)) {
            CallAbsMethod<void, float>(g_EvSym.PedIntel_AdjustSub2C8, intel, ReadFloatAt(0x00D81C90));
        }
    }
    return true;
}

CEvent* CEventDamage::CloneEditable() {
    auto* mem = static_cast<CEventDamage*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->CopyCtor(this);
}

CEventDeath* CEventDeath::Ctor(uint8_t bDrowning) {
    CEvent::Ctor();
    m_vftable    = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventDeath));
    m_bDrowning  = bDrowning;
    m_nDeathTime = ReadGameTimeMs();
    return this;
}

CEventDeath* CEventDeath::CtorWithTime(uint8_t bDrowning, uint32_t deathTime) {
    CEvent::Ctor();
    m_vftable    = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventDeath));
    m_bDrowning  = bDrowning;
    m_nDeathTime = deathTime;
    return this;
}

void CEventDeath::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventDeath));
    CEvent::Dtor();
}

CEvent* CEventDeath::Clone() {
    auto* mem = static_cast<CEventDeath*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->CtorWithTime(m_bDrowning, m_nDeathTime);
}

CEventDeath* CEventDeath::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

CEventDeadPed* CEventDeadPed::Ctor(CEntity* ped, uint8_t bFlag1C, uint32_t deathTime) {
    CEventEditableResponse::Ctor();
    m_vftable    = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventDeadPed));
    m_pPed       = ped;
    m_bFlag1C    = bFlag1C;
    m_nDeathTime = deathTime;
    RegisterRef(&m_pPed);
    return this;
}

int32_t CEventDeadPed::GetEventType() { return EVENT_DEAD_PED; }

void CEventDeadPed::Dtor() {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventDeadPed));
    CleanUpRef(&m_pPed);
    CEventEditableResponse::Dtor();
}

bool CEventDeadPed::AffectsPed(CPed* ped) {
    if (!m_pPed) return false;
    if (reinterpret_cast<CEntity*>(ped) == m_pPed) return false;
    if (EventInternal::IsPedDeadOrNoIntel(ped)) return false;

    void* ikMgr = EventInternal::Raw(ped) + 0xBC0;
    if (Core::Hook::CallMethod<bool>(0x0094E7D0, ikMgr)) {
        if (Core::Hook::CallMethod<CEntity*>(0x0094E7E0, ikMgr) == m_pPed) {
            return false;
        }
    }
    if (EventInternal::Field<uint8_t>(m_pPed, 0x118) & 1) return false;

    if (ReadU32At(0x010F8044) == 2) {
        if (EventInternal::Field<uint8_t>(ped, 0xA70) == 1) return false;
        if ((EventInternal::Field<uint32_t>(ped, 0x24) >> 27) & 1) return false;
    }

    void* pedMat  = EventInternal::Field<void*>(ped, 0x20);
    void* deadMat = EventInternal::Field<void*>(m_pPed, 0x20);
    float dx = EventInternal::Field<float>(deadMat, 0x30) - EventInternal::Field<float>(pedMat, 0x30);
    float dy = EventInternal::Field<float>(deadMat, 0x34) - EventInternal::Field<float>(pedMat, 0x34);
    float dz = EventInternal::Field<float>(deadMat, 0x38) - EventInternal::Field<float>(pedMat, 0x38);
    float distSq = dz * dz + dy * dy + dx * dx;

    if (EventInternal::Field<uint8_t>(m_pPed, 0x26C) & 8) {
        float dot = EventInternal::Field<float>(pedMat, 0x10) * dx
                  + EventInternal::Field<float>(pedMat, 0x14) * dy
                  + EventInternal::Field<float>(pedMat, 0x18) * dz;
        if (dot < 0.0f) return false;
        if (distSq > ReadFloatAt(0x00EBE160)) return false;
    }
    return distSq < ReadFloatAt(0x00D5D694);
}

CEvent* CEventDeadPed::CloneEditable() {
    auto* mem = static_cast<CEventDeadPed*>(PoolAlloc(0x0152F4B4));
    if (!mem) return nullptr;
    return mem->Ctor(m_pPed, m_bFlag1C, m_nDeathTime);
}

CEventDeadPed* CEventDeadPed::ScalarDeletingDtor(uint8_t flags) {
    Dtor();
    if (flags & 1) PoolFree(0x0152F4B4, this);
    return this;
}

// =============================================================================
// CEventHandlerNY (0x004519A0, 0x0045ABE0..0x0045D290, 0x00A69390..0x00A6AC80)
// =============================================================================

CEventHandlerNY* CEventHandlerNY::ScalarDeletingDtor(uint8_t flags) {
    m_vftable = reinterpret_cast<void*>(Core::Rebase(EventVTables::CEventHandlerNY));
    Core::Hook::CallMethod<void>(0x00A6DD90, this);
    if (flags & 1) {
        RageTlsFree(this);
    }
    return this;
}

bool CEventHandlerNY::ComputeEventResponseTask_NY(CEvent* evt, CTask* /*curTask*/, CTask* /*physTask*/) {
    switch (evt->VGetEventType()) {
    case 0x10: // CEventCopCarBeingStolen
        Call_45D440(this, evt);
        return true;
    case 0x14:
        if (EventInternal::Field<void*>(evt, 0x18) != nullptr) {
            int32_t taskId = EventInternal::Field<int32_t>(evt, 0x10);
            if (taskId == 0xC8 || taskId == 0x4BC) {
                m_pEventResponseTask = nullptr;
            }
        }
        return true;
    case 0x15:
        Call_45D4C0(this, evt);
        return true;
    case 0x48: // CEventSeenCop
        Call_45BD70(this, evt);
        return true;
    default:
        return false;
    }
}

void CEventHandlerNY::ComputeVehicleCollisionResponse(CEventVehicleCollision* evt, CTask* /*cur*/, CTask* /*ph*/) {
    CEntity* vehicle = evt->m_pVehicle;
    if (!vehicle) return;

    if (evt->m_nCollisionType == 1) {
        if ((EventInternal::Field<uint32_t>(m_pPed, 0x264) & 0x100000u) == 0) {
            void* mem = PoolAlloc(0x0164B01C);
            if (mem) {
                alignas(16) EvVec4 outDir{};
                EvVec4* dir = Core::Hook::Call<EvVec4*, EvVec4*, CPed*, CEntity*>(0x00AAACB0, &outDir, m_pPed, vehicle);
                m_pEventResponseTask = Core::Hook::CallMethod<CTask*>(0x00AAA7F0, mem, vehicle, dir, 1, 0);
            } else {
                m_pEventResponseTask = nullptr;
            }
        }
    } else {
        void* intel   = EventInternal::Field<void*>(m_pPed, 0x224);
        void* taskMgr = EventInternal::Raw(intel) + 0x44;
        void* active  = Core::Hook::CallMethod<void*>(0x009E5730, taskMgr);
        void* active2 = Core::Hook::CallMethod<void*>(0x009E5730, taskMgr);
        if (CallVSlot<int32_t>(active2, 0x0C / 4) == 2 || !active) {
            if (EventInternal::Field<uint8_t>(m_pPed, 0x219) != 0 &&
                (EventInternal::Field<uint32_t>(m_pPed, 0x26C) & 0x2000u) == 0) {
                (void)CallAbsMethod<float>(g_EvSym.Ped_GetPedIntelligenceUnk08, m_pPed);
            }
        } else {
            void* moveTask = CallVSlot<void*>(active, 0x30 / 4);
            float speed = CallVSlot<float>(moveTask, 8 / 4);
            if (Core::Hook::Call<int32_t, float>(0x00A28660, speed) != 1) {
                if (vehicle == EventInternal::Field<CEntity*>(m_pPed, 0xAC0)) {
                    float dHeading = EventInternal::Field<float>(m_pPed, 0xAB0)
                                   - EventInternal::Field<float>(m_pPed, 0xAB4);
                    float absD = Core::Hook::Call<float, float>(0x00424C00, dHeading);
                    if (absD < ReadFloatAt(0x00E6CA78) &&
                        Core::Hook::Call<bool, CPed*, CEntity*>(0x008E9680, m_pPed, vehicle)) {
                        void* mem = PoolAlloc(0x0164B01C);
                        m_pEventResponseTask = mem
                            ? Core::Hook::CallMethod<CTask*>(0x00AB4D90, mem, 0, 0)
                            : nullptr;
                    }
                } else if (CallVSlot<bool>(moveTask, 0x18 / 4)) {
                    alignas(16) EvVec4 targetPos{};
                    CallVSlot<void, EvVec4*>(moveTask, 0x1C / 4, &targetPos);
                    void* doorPtr = Core::Hook::Call<void*, CEntity*, uint32_t>(0x00AA7260, vehicle, static_cast<uint16_t>(evt->m_nPieceType));
                    void* mem = PoolAlloc(0x0164B01C);
                    CTask* avoidTask = mem
                        ? Core::Hook::CallMethod<CTask*>(0x00AAAF40, mem, evt->m_nMoveState, &targetPos, vehicle, 0)
                        : nullptr;
                    if (doorPtr && !Core::Hook::CallMethod<bool>(0x004483B0, doorPtr)) {
                        EventInternal::Field<uint32_t>(avoidTask, 0x9C) |= 8u;
                        EventInternal::Field<int32_t>(avoidTask, 0x8C)   = *reinterpret_cast<int32_t*>(doorPtr);
                        EventInternal::Field<float>(avoidTask, 0x90)     = ReadFloatAt(0x00D84E14) * ReadFloatAt(0x00E03488);
                    }
                    Core::Hook::CallMethod<void>(0x0089BBB0, m_sub34, avoidTask);
                }
            }
        }
    }

    if (m_pEventResponseTask && CallVSlot<int32_t>(m_pEventResponseTask, 0x0C / 4) == 0x1F9) {
        void* driver = EventInternal::Field<void*>(vehicle, 0xFA0);
        if (driver && EventInternal::Field<uint8_t>(driver, 0x219) != 0) {
            void* intel = EventInternal::Field<void*>(m_pPed, 0x224);
            Core::Hook::CallMethod<void>(0x0045AB70, intel, 2);
        }
    }
}

void CEventHandlerNY::ComputeDamageResponse(CEventDamage* evt, CTask* /*curTask*/, CTask* /*phys*/) {
    if (EventInternal::IsPedDeadOrNoIntel(m_pPed)) {
        void* intel  = EventInternal::Field<void*>(m_pPed, 0x224);
        void** slots = reinterpret_cast<void**>(EventInternal::Raw(intel) + 0x44);
        void* topTask = nullptr;
        for (int i = 0; i < 5; ++i) {
            if (slots[i]) {
                topTask = slots[i];
                break;
            }
        }
        bool bHasDyingTask = false;
        if (topTask && CallVSlot<int32_t>(topTask, 0x0C / 4) == 0xDA) {
            bHasDyingTask = true;
        } else if (Core::Hook::CallMethod<void*>(0x00426850, EventInternal::Raw(intel) + 0x44, 0xD9) != nullptr) {
            bHasDyingTask = true;
        }
        if (!evt->VIsUrgent() || bHasDyingTask) return;
    }

    int32_t  weaponType = evt->m_nWeaponType;
    CEntity* inflictor  = evt->m_pInflictor;

    if (evt->m_bAddToEventGroup == 0) {
        bool bSameDamage = false;
        CEvent* histEvt = Core::Hook::CallMethod<CEvent*>(0x00A680A0, m_history);
        if (histEvt && histEvt->VGetEventType() == EVENT_DAMAGE) {
            if (Core::Hook::CallMethod<bool>(0x00AB9DE0, evt, histEvt)) {
                bSameDamage = true;
            }
        }
        void* intel = EventInternal::Field<void*>(m_pPed, 0x224);
        if (!Core::Hook::CallMethod<void*>(0x00426850, EventInternal::Raw(intel) + 0x44, 0x3EE) &&
            EventInternal::Field<uint8_t>(m_pPed, 0x219) == 0 &&
            !bSameDamage &&
            EventInternal::IsPedEntity(inflictor)) {
            CallVSlot<void, CEventDamage*, CEntity*>(this, 0x20 / 4, evt, inflictor);
        }
        return;
    }

    if ((weaponType == 0x31 || weaponType == 0x32) && inflictor) {
        Core::Hook::CallMethod<void>(0x00A53E40, reinterpret_cast<void*>(Core::Rebase(0x01661CE0)), 0x0F, m_pPed);
        const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
            EventInternal::Raw(EventInternal::Field<void*>(m_pPed, 0x20)) + 0x30);
        Core::Hook::Call<void, int32_t, const EvVec4*, CPed*, CEntity*, int32_t, float>(0x00987730, 0x13, pedPos, m_pPed, inflictor, 0, 0.0f);

        if (EventInternal::IsVehicleEntity(inflictor)) {
            CPed* driver = CallAbsMethod<CPed*, int32_t>(g_EvSym.Vehicle_GetPassenger, inflictor, 0);
            if (driver) {
                auto* ranOverMem = static_cast<CEventRanOverPed*>(PoolAlloc(0x0152F4B4));
                CEventRanOverPed* ranOver = ranOverMem
                    ? ranOverMem->Ctor(inflictor, reinterpret_cast<CEntity*>(m_pPed), evt->m_fArmourLost + evt->m_fHealthLost)
                    : nullptr;
                CEvent* cloned = ranOver->VClone();
                void* drvIntel = EventInternal::Field<void*>(driver, 0x224);
                auto* drvGroup = reinterpret_cast<CEventGroupLayout*>(EventInternal::Raw(drvIntel) + 0x84);
                drvGroup->Add(cloned, false, true);
                if (cloned) cloned->VCallDelete(1);
                ranOver->VCallDelete(1);

                void* pedGroup = CallAbsMethod<void*>(g_EvSym.Ped_CallUnkA66ED0, m_pPed);
                if (pedGroup) {
                    CEventAcquaintancePedHate hateEvt;
                    hateEvt.Ctor(reinterpret_cast<CEntity*>(driver));
                    void* pg2 = CallAbsMethod<void*>(g_EvSym.Ped_CallUnkA66ED0, m_pPed);
                    Core::Hook::CallMethod<void>(0x00A673C0, pg2, &hateEvt, m_pPed);
                    hateEvt.CEventAcquaintancePed::Dtor();
                }
            }

            CPed* passenger = nullptr;
            for (int32_t seat = 1; seat <= 3; ++seat) {
                CPed* p = CallAbsMethod<CPed*, int32_t>(g_EvSym.Vehicle_GetPassenger, inflictor, seat);
                if (p) passenger = p;
            }
            int32_t vehType = EventInternal::Field<int32_t>(inflictor, 0x1354);
            if (vehType == 0 || vehType == 1) {
                if (driver && Core::Hook::CallMethod<bool>(0x00454450, driver)) {
                    int32_t r = Core::Hook::Call<int32_t>(0x00D0D21A);
                    if (r < 0x3FFF && passenger) {
                        if (Core::Hook::CallMethod<bool>(0x004483E0, passenger, "CAR_HIT_PED", 0, 0, 0, -1, 0, 0, 1.0f, 0)) {
                            goto after_car_hit_speech;
                        }
                    }
                    Core::Hook::CallMethod<bool>(0x004483E0, driver, "CAR_HIT_PED", 0, 0, 0, -1, 0, 0, 1.0f, 0);
                } else if (passenger) {
                    Core::Hook::CallMethod<bool>(0x004483E0, passenger, "CAR_HIT_PED", 0, 0, 0, -1, 0, 0, 1.0f, 0);
                }
            }
        }
    }

after_car_hit_speech:
    bool bFatal = (((evt->m_nDamageFlags & 4) != 0 || (evt->m_nDamageFlags & 8) != 0) && evt->m_bAddToEventGroup != 0);
    if (!bFatal) {
        float health = CallVSlot<float>(m_pPed, 0xFC / 4);
        if (health < 1.0f) bFatal = true;
    }

    if (!bFatal) {
        if (evt->m_pDamageTask) {
            m_pPhysicalResponseTask = Core::Hook::CallMethod<CTask*>(0x0045AA70, evt);
        }
        bool bSameDamage = false;
        CEvent* histEvt = Core::Hook::CallMethod<CEvent*>(0x00A680A0, m_history);
        if (histEvt && histEvt->VGetEventType() == EVENT_DAMAGE) {
            if (Core::Hook::CallMethod<bool>(0x00AB9DE0, evt, histEvt)) {
                bSameDamage = true;
            }
        }
        void* intel = EventInternal::Field<void*>(m_pPed, 0x224);
        if (evt->m_bAddToEventGroup != 0 && (evt->m_fArmourLost + evt->m_fHealthLost) <= 0.0f) {
            if (Core::Hook::CallMethod<void*>(0x00426850, EventInternal::Raw(intel) + 0x44, 0x16C) != nullptr) {
                bSameDamage = false;
            }
        }
        if (!Core::Hook::CallMethod<void*>(0x00426850, EventInternal::Raw(intel) + 0x44, 0x3EE) &&
            EventInternal::Field<uint8_t>(m_pPed, 0x219) == 0 &&
            !bSameDamage) {
            CEntity* src = evt->VGetSourceEntity();
            if (EventInternal::IsPedEntity(src)) {
                CallVSlot<void, CEventDamage*, CEntity*>(this, 0x20 / 4, evt, src);
            }
        }
        return;
    }

    CTask* clonedDmgTask = evt->m_pDamageTask ? CallVSlot<CTask*>(evt->m_pDamageTask, 1) : nullptr;
    if (!clonedDmgTask) {
        int32_t animGrp = -1, animId = -1;
        Core::Hook::CallMethod<void>(0x00ABA980, evt, m_pPed, 0.0f, 0x4B3, &animGrp, &animId);
        void* mem = PoolAlloc(0x0164B01C);
        m_pEventResponseTask = mem
            ? Core::Hook::CallMethod<CTask*>(0x00ABC6C0, mem, evt->m_pInflictor, weaponType, animGrp, animId, ReadFloatAt(0x00E91EF8), 0.0f, 1)
            : nullptr;
    } else if (CallVSlot<int32_t>(clonedDmgTask, 0x0C / 4) == 0xD9) {
        if (EventInternal::Field<int32_t>(clonedDmgTask, 0x1C) == -1) {
            int32_t animGrp = -1, animId = -1;
            Core::Hook::CallMethod<void>(0x00ABA980, evt, m_pPed, 0.0f, 0x4B3, &animGrp, &animId);
            EventInternal::Field<int32_t>(clonedDmgTask, 0x18) = animGrp;
            EventInternal::Field<int32_t>(clonedDmgTask, 0x1C) = animId;
        }
        m_pEventResponseTask = clonedDmgTask;
        Core::Hook::CallMethod<void>(0x00AB9AC0, evt);
    } else {
        void* mem = PoolAlloc(0x0164B01C);
        m_pEventResponseTask = mem
            ? Core::Hook::CallMethod<CTask*>(0x00ABC6C0, mem, evt->m_pInflictor, weaponType, 0x2C, 0xBE, ReadFloatAt(0x00E91EF8), 0.0f, 1)
            : nullptr;
        if (CallVSlot<int32_t>(clonedDmgTask, 0x0C / 4) != 0x1AF) {
            EventInternal::Field<CTask*>(m_pEventResponseTask, 0x30) = clonedDmgTask;
        } else {
            CallVSlot<void*, uint8_t>(clonedDmgTask, 0, 1);
        }
    }

    Core::Hook::CallMethod<void>(0x00A53E40, reinterpret_cast<void*>(Core::Rebase(0x01661CE0)), 0x1E, m_pPed);
    const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
        EventInternal::Raw(EventInternal::Field<void*>(m_pPed, 0x20)) + 0x30);
    Core::Hook::Call<void, int32_t, const EvVec4*, CPed*, int32_t, int32_t, float>(0x00987730, 0x0E, pedPos, m_pPed, 0, 0, 0.0f);

    void* intel = EventInternal::Field<void*>(m_pPed, 0x224);
    CTask* slot0 = EventInternal::Field<CTask*>(intel, 0x44);
    if (slot0 && CallVSlot<int32_t>(slot0, 0x0C / 4) != 0x107) {
        Core::Hook::CallMethod<bool>(0x00438870, slot0, m_pPed, 1, nullptr);
    }
}

void CEventHandlerNY::ComputeVehiclePotentialCollisionResponse(CEvent* evt, CTask* /*curTask*/, CTask* /*phys*/) {
    CEntity* vehicle = EventInternal::Field<CEntity*>(evt, 0x18);
    if (!vehicle) return;
    if (EventInternal::Field<uint8_t>(m_pPed, 0x26C) & 4) return;

    const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
        EventInternal::Raw(EventInternal::Field<void*>(m_pPed, 0x20)) + 0x30);
    alignas(16) uint8_t box[0x80];
    Core::Hook::CallMethod<void>(0x008ECD30, box, vehicle, pedPos->z, ReadFloatAt(0x00D6D870), 0, 0, 0, 0, 0, 0);

    alignas(16) EvVec4 corners[4]{};
    Core::Hook::CallMethod<void>(0x008E71D0, box, corners);

    alignas(16) uint8_t out40[0x40];
    alignas(16) EvVec4  outF0{};
    Core::Hook::CallMethod<void>(0x008EA6C0, box, out40, &outF0);

    alignas(16) EvVec4 evadePos{};
    Core::Hook::Call<void, CPed*, CEntity*, EvVec4*>(0x008EEA30, m_pPed, vehicle, &evadePos);

    float half = ReadFloatAt(0x00E03490);
    EvVec4 midFront{
        (corners[3].x + corners[0].x) * half,
        (corners[3].y + corners[0].y) * half,
        (corners[3].z + corners[0].z) * half,
        outF0.w
    };
    EvVec4 midBack{
        (corners[1].x + corners[2].x) * half,
        (corners[1].y + corners[2].y) * half,
        (corners[1].z + corners[2].z) * half,
        outF0.w
    };

    alignas(16) EvVec4 velTmp{};
    EvVec4* vehVel = CallVSlot<EvVec4*, EvVec4*>(vehicle, 0xEC / 4, &velTmp);
    void* vehMat = EventInternal::Field<void*>(vehicle, 0x20);
    float fwdSpeed = vehVel->x * EventInternal::Field<float>(vehMat, 0x10)
                   + vehVel->y * EventInternal::Field<float>(vehMat, 0x14)
                   + vehVel->z * EventInternal::Field<float>(vehMat, 0x18);
    const EvVec4& refMid = (fwdSpeed > 0.0f) ? midFront : midBack;

    float dx = pedPos->x - refMid.x;
    float dy = pedPos->y - refMid.y;
    float dz = pedPos->z - refMid.z;
    float fwdDist = EventInternal::Field<float>(vehMat, 0x10) * dx
                  + EventInternal::Field<float>(vehMat, 0x14) * dy
                  + EventInternal::Field<float>(vehMat, 0x18) * dz;

    if (EventInternal::Field<uint8_t>(m_pPed, 0x219) != 0) {
        float absDist = (fwdDist < 0.0f) ? (ReadFloatAt(0x00EBDED0) - fwdDist) : fwdDist;
        if (absDist >= ReadFloatAt(0x00E91F34)) return;
        float a1 = Core::Hook::Call<float, float>(0x00424C00, fwdDist);
        float a2 = Core::Hook::Call<float, float>(0x00424C00, fwdSpeed);
        if (a1 <= a2) return;
        if (CallAbsMethod<float>(g_EvSym.Ped_GetPedIntelligenceUnk08, m_pPed) >= 1.0f) return;
        if (Core::Hook::CallMethod<bool>(0x0094E7D0, EventInternal::Raw(m_pPed) + 0xBC0)) return;
        Core::Hook::CallMethod<void>(0x00959CC0, EventInternal::Raw(m_pPed) + 0xBC0,
            "CompVhclPotCollResp", 0, vehicle, 0x5DC, -1, 0, 0, 0x1F4, 0x1F4, 1);
        return;
    }

    EvVec4* vel2 = CallVSlot<EvVec4*, EvVec4*>(vehicle, 0xEC / 4, &velTmp);
    float speedSq = vel2->x * vel2->x + vel2->y * vel2->y + vel2->z * vel2->z;
    int16_t modelIdx = EventInternal::Field<int16_t>(m_pPed, 0x2E);
    void** modelPtrs = reinterpret_cast<void**>(Core::Rebase(0x015F73B0));
    bool bBrave    = EventInternal::Field<uint8_t>(modelPtrs[modelIdx], 0xEF) > 1;
    bool bFast     = speedSq > ReadFloatAt(0x00EBE3BC);
    bool bMoving   = speedSq > ReadFloatAt(0x00D8523C);

    bool bDiveRand = false;
    void* driver = EventInternal::Field<void*>(vehicle, 0xFA0);
    if (driver && EventInternal::Field<uint8_t>(driver, 0x219) != 0 && EventInternal::Field<int32_t>(vehicle, 0x133C) != 0) {
        bDiveRand = true;
    } else {
        float rf = CallAbsCdecl<float, float, float>(g_EvSym.General_GetRandomFloat, 0.0f, 1.0f);
        bDiveRand = (rf < ReadFloatAt(0x00E03490));
    }

    void* intel  = EventInternal::Field<void*>(m_pPed, 0x224);
    void* sub2E0 = EventInternal::Raw(intel) + 0x2E0;
    bool bCombatNotFlee = Core::Hook::CallMethod<bool>(0x00426910, sub2E0, 0x76C, 0) &&
                         !Core::Hook::CallMethod<bool>(0x00426910, sub2E0, 0x770, 0);

    bool bDive = bMoving && ((bBrave && (bFast || bDiveRand)) || bCombatNotFlee);
    if (EventInternal::Field<uint32_t>(m_pPed, 0x264) & 0x100000u) return;

    void* mem = PoolAlloc(0x0164B01C);
    m_pPhysicalResponseTask = mem
        ? Core::Hook::CallMethod<CTask*>(0x00AAA7F0, mem, vehicle, &evadePos, 1, bDive ? 1 : 0)
        : nullptr;

    if (!EventInternal::Field<void*>(vehicle, 0xFA0)) return;
    if (EventInternal::Field<uint8_t>(m_pPed, 0xA70) != 1) return;

    CEntity* drvEnt = EventInternal::Field<CEntity*>(vehicle, 0xFA0);
    if (CallAbsMethod<bool>(g_EvSym.Ped_IsSpecialPedType, m_pPed) &&
        Core::Hook::CallMethod<bool>(0x00454450, drvEnt) &&
        !CallAbsMethod<bool, CEntity*>(g_EvSym.PedIntel_IsFriendlyWithPed, intel, drvEnt)) {
        Core::Hook::CallMethod<bool>(0x004483E0, m_pPed, "GANG_DODGE_WARNING", 0, 0, 0, -1, 0, 0, 1.0f, 0);
        void* spMem = PoolAlloc(0x0164B01C);
        m_pEventResponseTask = spMem
            ? CallAbsMethod<CTask*, CEntity*>(g_EvSym.PedAudio_AudSpeechObj2_Ctor, spMem, drvEnt)
            : nullptr;
        m_bUnk1C = 1;
        return;
    }

    void* sub20 = CallVSlot<void*>(intel, 0x20 / 4);
    if (EventInternal::Field<void*>(sub20, 8) != nullptr) {
        void* spMem = PoolAlloc(0x0164B01C);
        m_pEventResponseTask = spMem
            ? Core::Hook::CallMethod<CTask*>(0x00A1F940, spMem, "ABUSE_DRIVER",
                  ReadFloatAt(0x00E03490), 1.0f, drvEnt, ReadFloatAt(0x00E0348C))
            : nullptr;
    }
}

void CEventHandlerNY::ComputePedEnteredMyVehicleResponse_NY(CEventPedEnteredMyVehicle* evt, CTask* cur, CTask* ph) {
    if (!evt->m_pPed || !evt->m_pVehicle) return;
    Core::Hook::CallMethod<void>(0x00A6A9B0, this, evt, cur, ph);
}

void CEventHandlerNY::ComputeGunAimedAtResponse(CEventGunAimedAt* evt, CTask* curTask, CTask* /*phys*/) {
    CEntity* aimer = evt->m_pPed;
    if (!aimer) return;
    if (EventInternal::Field<uint8_t>(m_pPed, 0x219) != 0) return;

    void* intel = EventInternal::Field<void*>(m_pPed, 0x224);

    if (curTask) {
        int32_t ct = CallVSlot<int32_t>(curTask, 0x0C / 4);
        if (ct == 0x38D || ct == 0x38C || ct == 0x38F || ct == 0x38E) {
            m_pEventResponseTask = AllocTaskCombat_A74C30(aimer);
            if (m_pEventResponseTask) EventInternal::Field<uint32_t>(m_pEventResponseTask, 0x60) |= 8u;
            CallAbsMethod<void, CEntity*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, aimer, 1);
            return;
        }
    }

    if (EventInternal::Field<uint8_t>(m_pPed, 0xA70) == 1 &&
        (EventInternal::Field<uint8_t>(m_pPed, 0x26C) & 4) == 0) {
        void* wepObj = Core::Hook::CallMethod<void*>(0x009A9CF0, EventInternal::Raw(m_pPed) + 0x2B0);
        if (wepObj && !Core::Hook::CallMethod<bool>(0x0045A740, wepObj) &&
            EventInternal::Field<uint8_t>(aimer, 0x219) != 0 &&
            !CallAbsMethod<bool, CEntity*>(g_EvSym.PedIntel_IsFriendlyWithPed, intel, aimer)) {
            evt->m_nTaskID = 0x76C;
        }
    }

    if (!CallAbsMethod<bool, CEntity*>(g_EvSym.PedIntel_IsFriendlyWithPed, intel, aimer)) {
        CallAbsMethod<void, CEntity*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, aimer, 1);
    }

    switch (evt->m_nTaskID) {
    case 0xC8:
        m_pEventResponseTask = nullptr;
        return;
    case 0x19C: {
        void* mem = PoolAlloc(0x0164B01C);
        m_pEventResponseTask = mem ? Core::Hook::CallMethod<CTask*>(0x0045AAA0, mem) : nullptr;
        return;
    }
    case 0x19D: {
        void* mem = PoolAlloc(0x0164B01C);
        m_pEventResponseTask = mem ? Core::Hook::CallMethod<CTask*>(0x00AB7E80, mem, aimer) : nullptr;
        return;
    }
    case 0x19F:
        if (!CallAbsMethod<bool>(g_EvSym.Ped_GetIntelligenceUnk3C, m_pPed)) {
            CallAbsMethod<void, int32_t>(g_EvSym.Ped_SetRagdollUnkB90, m_pPed, 1);
            void* mem = PoolAlloc(0x0164B01C);
            m_pEventResponseTask = mem
                ? Core::Hook::CallMethod<CTask*>(0x00ABB8D0, mem, 0, 5000, -1)
                : nullptr;
        }
        return;
    case 0x1AB: {
        void* mem = PoolAlloc(0x0164B01C);
        m_pEventResponseTask = mem
            ? Core::Hook::CallMethod<CTask*>(0x00ABB8D0, mem, 0, 9999999, -1)
            : nullptr;
        return;
    }
    case 0x259:
        if (!CallAbsMethod<bool, CEntity*>(g_EvSym.PedIntel_IsFriendlyWithPed, intel, aimer)) {
            m_pEventResponseTask = AllocTaskCombat_A74C30(aimer);
            CallAbsMethod<void, CEntity*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, aimer, 1);
            if (m_pEventResponseTask) EventInternal::Field<uint32_t>(m_pEventResponseTask, 0x60) |= 0x4000u;
            if (!m_pPhysicalResponseTask && Core::Hook::Call<bool, CPed*, CEvent*>(0x00A1F2E0, m_pPed, evt)) {
                m_pPhysicalResponseTask = AllocTaskReact_A211F0(m_pPed, aimer, 2);
            }
        }
        return;
    case 0x2D6: {
        void* veh = EventInternal::Field<void*>(m_pPed, 0xB40);
        if (veh && CallAbsMethod<bool, CPed*>(g_EvSym.Vehicle_IsPedDriver, veh, m_pPed)) {
            void* mem = PoolAlloc(0x0164B01C);
            m_pEventResponseTask = mem
                ? Core::Hook::CallMethod<CTask*>(0x0045A760, mem, veh, 0)
                : nullptr;
            return;
        }
        if ((EventInternal::Field<uint32_t>(m_pPed, 0x264) & 8) &&
            EventInternal::Field<int32_t>(EventInternal::Field<void*>(aimer, 0x21C), 0x12C) == 2) {
            m_pEventResponseTask = AllocTaskFlee_AA8890(aimer);
            return;
        }
        m_pEventResponseTask = AllocTaskCombat_A74C30(aimer);
        if (m_pEventResponseTask) EventInternal::Field<uint32_t>(m_pEventResponseTask, 0x60) |= 8u;
        CallAbsMethod<void, CEntity*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, aimer, 1);
        return;
    }
    case 0x38D:
        m_pEventResponseTask = AllocTaskCombat_A74C30(aimer);
        if (m_pEventResponseTask) EventInternal::Field<uint32_t>(m_pEventResponseTask, 0x60) |= 8u;
        CallAbsMethod<void, CEntity*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, aimer, 1);
        if (!m_pPhysicalResponseTask && Core::Hook::Call<bool, CPed*, CEvent*>(0x00A1F2E0, m_pPed, evt)) {
            m_pPhysicalResponseTask = AllocTaskReact_A211F0(m_pPed, aimer, 1);
        }
        return;
    case 0x39F:
        m_pEventResponseTask = AllocTaskFlee_AA8890(aimer);
        if (!m_pPhysicalResponseTask && Core::Hook::Call<bool, CPed*, CEvent*>(0x00A1F2E0, m_pPed, evt)) {
            m_pPhysicalResponseTask = AllocTaskReact_A211F0(m_pPed, aimer, 1);
        }
        return;
    case 0x451:
        if (EventInternal::Field<uint8_t>(aimer, 0x219) != 0) {
            m_pEventResponseTask = nullptr;
            return;
        }
        if (Core::Hook::Call<bool, CPed*, CEntity*, CEvent*>(0x00A685D0, m_pPed, aimer, evt)) {
            m_pEventResponseTask = AllocTaskCombat_A74C30(aimer);
            CallAbsMethod<void, CEntity*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, aimer, 1);
            return;
        }
        m_pEventResponseTask = AllocTaskCombat_A74C30(aimer);
        if (m_pEventResponseTask) EventInternal::Field<uint32_t>(m_pEventResponseTask, 0x60) |= 8u;
        CallAbsMethod<void, CEntity*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, aimer, 1);
        return;
    case 0x76C:
        m_pEventResponseTask = AllocTaskCombat_A74C30(aimer);
        CallAbsMethod<void, CEntity*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, aimer, 1);
        if (!m_pPhysicalResponseTask && Core::Hook::Call<bool, CPed*, CEvent*>(0x00A1F2E0, m_pPed, evt)) {
            m_pPhysicalResponseTask = AllocTaskReact_A211F0(m_pPed, aimer, 2);
        }
        return;
    default:
        return;
    }
}

void CEventHandlerNY::ComputePedDamageReaction_NY(CEventDamage* evt, CPed* otherPed) {
    if (EventInternal::Field<uint8_t>(m_pPed, 0x262) & 1) return;
    if (!EventInternal::IsPedEntity(otherPed)) return;
    if (m_pPed == otherPed) return;

    void* intel = EventInternal::Field<void*>(m_pPed, 0x224);
    bool bBumpSpoken = false;
    float totalDmg = evt->m_fHealthLost + evt->m_fArmourLost;

    if (totalDmg <= 0.0f &&
        EventInternal::Field<uint8_t>(m_pPed, 0xA70) == 1 &&
        !Core::Hook::CallMethod<bool>(0x00426910, EventInternal::Raw(intel) + 0x2E0, 0x76C, 0) &&
        CallAbsMethod<bool>(g_EvSym.Ped_IsSpecialPedType, m_pPed) &&
        Core::Hook::CallMethod<bool>(0x00454450, otherPed) &&
        !CallAbsMethod<bool, CPed*>(g_EvSym.PedIntel_IsFriendlyWithPed, intel, otherPed)) {
        bool spoke = Core::Hook::CallMethod<bool>(0x004483E0, m_pPed, "GANG_BUMP", 0, 0, 0, -1, 0, 0, 1.0f, 0);
        int32_t level = EventInternal::Field<int32_t>(EventInternal::Field<void*>(otherPed, 0x224), 0x2E8) & 7;
        if (level > 2 && !spoke) {
            bool skipFace = false;
            if (Core::Hook::CallMethod<bool>(0x00A58510, EventInternal::Raw(m_pPed) + 0x580)) {
                uint32_t cur = EventInternal::Field<uint32_t>(m_pPed, 0x628);
                if (cur == ReadU32At(0x01661FC0) || cur == ReadU32At(0x01661FA8)) skipFace = true;
            }
            if (!skipFace) {
                struct SpeechParam { float f0; uint8_t b4, b5, b6, b7; };
                SpeechParam sp{ ReadFloatAt(0x00F36B1C) - ReadFloatAt(0x00E93650), 0, 0, 0, 0 };
                Core::Hook::CallMethod<void>(0x00A5CB00, EventInternal::Raw(m_pPed) + 0x580, &sp);
            }
        }
        CallAbsMethod<void, CPed*, int32_t>(g_EvSym.PedAudio_PlayBodyCollisionSounds, EventInternal::Raw(m_pPed) + 0x3D0, otherPed, level);
        void* spMem = PoolAlloc(0x0164B01C);
        m_pEventResponseTask = spMem
            ? CallAbsMethod<CTask*, CPed*>(g_EvSym.PedAudio_AudSpeechObj2_Ctor, spMem, otherPed)
            : nullptr;
        m_bUnk1C = 1;
        return;
    }

    if (totalDmg > ReadFloatAt(0x00E93B54)) {
        void* wInfo = Core::Hook::Call<void*, int32_t>(0x00924E80, evt->m_nWeaponType);
        bool bMelee = (EventInternal::Field<int32_t>(wInfo, 0x0C) == 1);
        bool bFriendly = EventInternal::IsPedEntity(evt->m_pInflictor) &&
                         CallAbsMethod<bool, CEntity*>(g_EvSym.PedIntel_IsFriendlyWithPed, intel, evt->m_pInflictor);
        const char* line = bMelee
            ? (bFriendly ? "HIT_BY_PLAYER_LIKE" : "HIT_BY_PLAYER_DISLIKE")
            : (bFriendly ? "SHOT_BY_PLAYER_LIKE" : "SHOT_BY_PLAYER_DISLIKE");
        Core::Hook::CallMethod<bool>(0x004483E0, m_pPed, line, 0, 0, 0, -1, 0, 0, 1.0f, 0);
    } else {
        bBumpSpoken = Core::Hook::CallMethod<bool>(0x004483E0, m_pPed, "BUMP", 0, 0, 0, -1, 0, 0, 1.0f, 0);
        int32_t level = EventInternal::Field<int32_t>(EventInternal::Field<void*>(otherPed, 0x224), 0x2E8) & 7;
        if (level > 2 && !bBumpSpoken) {
            bool skipFace = false;
            if (Core::Hook::CallMethod<bool>(0x00A58510, EventInternal::Raw(m_pPed) + 0x580)) {
                uint32_t cur = EventInternal::Field<uint32_t>(m_pPed, 0x628);
                if (cur == ReadU32At(0x01661FC0) || cur == ReadU32At(0x01661FA8)) skipFace = true;
            }
            if (!skipFace) {
                struct SpeechParam { float f0; uint8_t b4, b5, b6, b7; };
                SpeechParam sp{ ReadFloatAt(0x00F36B1C) - ReadFloatAt(0x00E93650), 0, 0, 0, 0 };
                Core::Hook::CallMethod<void>(0x00A5CB00, EventInternal::Raw(m_pPed) + 0x580, &sp);
            }
        }
        CallAbsMethod<void, CPed*, int32_t>(g_EvSym.PedAudio_PlayBodyCollisionSounds, EventInternal::Raw(m_pPed) + 0x3D0, otherPed, level);
    }

    if (evt->m_fHealthLost + evt->m_fArmourLost <= 0.0f) {
        Core::Hook::CallMethod<void>(0x0045A920, m_pPed);
        int32_t bumpCount = EventInternal::Field<int32_t>(m_pPed, 0xE14);
        int32_t threshold = CallAbsCdecl<int32_t, int32_t, int32_t>(g_EvSym.General_GetRandomInt, 2, 5);
        if (bumpCount < threshold) {
            if (!bBumpSpoken && evt->m_bAddToEventGroup != 0 &&
                !Core::Hook::CallMethod<bool>(0x00426910, EventInternal::Raw(intel) + 0x2E0, 0x76C, 0)) {
                void* mem = PoolAlloc(0x0164B01C);
                m_pEventResponseTask = mem
                    ? Core::Hook::CallMethod<CTask*>(0x00A1F940, mem, "BUMP",
                          ReadFloatAt(0x00E03490), 1.0f, otherPed, ReadFloatAt(0x00E0348C))
                    : nullptr;
            }
            return;
        }
    }

    auto handleCombatOrFleeCop = [&]() {
        if ((EventInternal::Field<uint32_t>(m_pPed, 0x264) & 8) &&
            EventInternal::Field<int32_t>(EventInternal::Field<void*>(otherPed, 0x21C), 0x12C) == 2) {
            m_pEventResponseTask = AllocTaskFlee_AA8890(reinterpret_cast<CEntity*>(otherPed));
            return;
        }
        m_pEventResponseTask = AllocTaskCombat_A74C30(reinterpret_cast<CEntity*>(otherPed));
        if (m_pEventResponseTask) EventInternal::Field<uint32_t>(m_pEventResponseTask, 0x60) |= 8u;
        CallAbsMethod<void, CPed*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, otherPed, 1);
    };

    switch (evt->m_nTaskID) {
    case 0xC8:
    case 0xFB:
    case 0x201:
        m_pEventResponseTask = nullptr;
        return;
    case 0x19F:
        if (!CallAbsMethod<bool>(g_EvSym.Ped_GetIntelligenceUnk3C, m_pPed)) {
            void* mem = PoolAlloc(0x0164B01C);
            if (mem) {
                int32_t dur = CallAbsCdecl<int32_t, int32_t, int32_t>(g_EvSym.General_GetRandomInt, 2000, 5000);
                m_pEventResponseTask = Core::Hook::CallMethod<CTask*>(0x00ABB8D0, mem, 0, dur, -1);
            } else {
                m_pEventResponseTask = nullptr;
            }
        }
        return;
    case 0x1AB: {
        void* mem = PoolAlloc(0x0164B01C);
        m_pEventResponseTask = mem
            ? Core::Hook::CallMethod<CTask*>(0x00ABB8D0, mem, 0, 99999999, -1)
            : nullptr;
        return;
    }
    case 0x2D6: {
        void* veh = EventInternal::Field<void*>(m_pPed, 0xB40);
        if (veh && CallAbsMethod<bool, CPed*>(g_EvSym.Vehicle_IsPedDriver, veh, m_pPed)) {
            void* mem = PoolAlloc(0x0164B01C);
            m_pEventResponseTask = mem
                ? Core::Hook::CallMethod<CTask*>(0x0045A760, mem, veh, 0)
                : nullptr;
            return;
        }
        handleCombatOrFleeCop();
        return;
    }
    case 0x2D9: {
        void* veh = EventInternal::Field<void*>(m_pPed, 0xB40);
        if ((EventInternal::Field<uint8_t>(m_pPed, 0x26C) & 4) && veh) {
            void* mem = PoolAlloc(0x0164B01C);
            m_pEventResponseTask = mem
                ? Core::Hook::CallMethod<CTask*>(0x0045A840, mem, veh, otherPed)
                : nullptr;
            return;
        }
        m_pEventResponseTask = AllocTaskCombat_A74C30(reinterpret_cast<CEntity*>(otherPed));
        return;
    }
    case 0x38D:
        m_pEventResponseTask = AllocTaskCombat_A74C30(reinterpret_cast<CEntity*>(otherPed));
        if (m_pEventResponseTask) EventInternal::Field<uint32_t>(m_pEventResponseTask, 0x60) |= 8u;
        CallAbsMethod<void, CPed*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, otherPed, 1);
        return;
    case 0x38F:
        handleCombatOrFleeCop();
        return;
    case 0x39F:
        m_pEventResponseTask = AllocTaskFlee_AA8890(reinterpret_cast<CEntity*>(otherPed));
        return;
    case 0x3FE: {
        if ((EventInternal::Field<uint8_t>(m_pPed, 0x26C) & 4) == 0) return;
        void* veh = EventInternal::Field<void*>(m_pPed, 0xB40);
        if (!veh || reinterpret_cast<void*>(m_pPed) == EventInternal::Field<void*>(veh, 0xFA0)) return;
        if (!Core::Hook::CallMethod<void*>(0x00426850, EventInternal::Raw(intel) + 0x44, 0x2C5)) return;

        int32_t slotIdx = EventInternal::Field<int32_t>(m_pPed, 0x2C8) + 5;
        int32_t wType   = *reinterpret_cast<const int32_t*>(EventInternal::Raw(m_pPed) + 0x2B0 + slotIdx * 12);
        void* wInfo     = Core::Hook::Call<void*, int32_t>(0x00924E80, wType);
        if (EventInternal::Field<int32_t>(wInfo, 8) != 1) return;
        if (CallAbsMethod<bool, CPed*>(g_EvSym.PedIntel_IsFriendlyWithPed, intel, otherPed)) return;

        float range1 = EventInternal::Field<float>(wInfo, 0x14);
        float range2 = EventInternal::Field<float>(intel, 0xE4) + ReadFloatAt(0x00D82338);
        float maxRange = (range1 > range2) ? range1 : range2;

        const EvVec4* otherPos = reinterpret_cast<const EvVec4*>(EventInternal::Raw(EventInternal::Field<void*>(otherPed, 0x20)) + 0x30);
        const EvVec4* myPos    = reinterpret_cast<const EvVec4*>(EventInternal::Raw(EventInternal::Field<void*>(m_pPed, 0x20)) + 0x30);
        float dx = otherPos->x - myPos->x;
        float dy = otherPos->y - myPos->y;
        float dz = otherPos->z - myPos->z;
        float dist = CallAbsCdecl<float, float>(g_EvSym.General_Sqrt, dy * dy + dz * dz + dx * dx);
        if (dist >= maxRange) {
            m_pEventResponseTask = nullptr;
            return;
        }
        uint32_t acc = EventInternal::Field<uint8_t>(m_pPed, 0x388);
        void* mem = PoolAlloc(0x0164B01C);
        m_pEventResponseTask = mem
            ? Core::Hook::CallMethod<CTask*>(0x00A98020, mem, otherPed, 0, maxRange, acc, 8, 0)
            : nullptr;
        return;
    }
    case 0x451:
        if (EventInternal::Field<uint8_t>(otherPed, 0x219) != 0) {
            m_pEventResponseTask = nullptr;
            return;
        }
        if (Core::Hook::Call<bool, CPed*, CPed*, CEvent*>(0x00A685D0, m_pPed, otherPed, evt)) {
            m_pEventResponseTask = AllocTaskCombat_A74C30(reinterpret_cast<CEntity*>(otherPed));
            CallAbsMethod<void, CPed*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, otherPed, 1);
            return;
        }
        m_pEventResponseTask = AllocTaskCombat_A74C30(reinterpret_cast<CEntity*>(otherPed));
        if (m_pEventResponseTask) EventInternal::Field<uint32_t>(m_pEventResponseTask, 0x60) |= 8u;
        CallAbsMethod<void, CPed*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, otherPed, 1);
        return;
    case 0x76C:
        if (evt->m_bAddToEventGroup != 0 &&
            EventInternal::Field<int32_t>(EventInternal::Field<void*>(m_pPed, 0x21C), 0x12C) == 2) {
            Core::Hook::Call<void, int32_t, CPed*, CPed*>(0x00AB3B60, 0x0C, m_pPed, otherPed);
        }
        m_pEventResponseTask = AllocTaskCombat_A74C30(reinterpret_cast<CEntity*>(otherPed));
        if (m_pEventResponseTask) EventInternal::Field<uint32_t>(m_pEventResponseTask, 0x60) |= 0x4000u;
        CallAbsMethod<void, CPed*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, otherPed, 1);
        return;
    default:
        return;
    }
}

void CEventHandlerNY::ComputeDraggedOutCarResponse(CEventDraggedOutCar* evt, CTask* /*curTask*/, CTask* /*phys*/) {
    CEntity* jacker  = evt->m_pCarJacker;
    CEntity* vehicle = evt->m_pVehicle;
    if (EventInternal::Field<uint8_t>(m_pPed, 0x219) != 0) return;
    if (!vehicle) return;

    void* seqMem = PoolAlloc(0x0164B01C);
    CTask* seq = seqMem ? Core::Hook::CallMethod<CTask*>(0x00A20E80, seqMem) : nullptr;

    if (EventInternal::Field<void*>(vehicle, 0xFA0) == m_pPed ||
        EventInternal::Field<void*>(vehicle, 0xFA4) == m_pPed) {
        void* exitMem = PoolAlloc(0x0164B01C);
        CTask* exitTask = exitMem
            ? Core::Hook::CallMethod<CTask*>(0x00A2C920, exitMem, vehicle, 0x400, 0.0f, jacker)
            : nullptr;
        Core::Hook::CallMethod<void>(0x00A1E770, seq, exitTask);
        if (Core::Hook::Call<bool, CPed*, CEvent*>(0x00A1F2E0, m_pPed, evt)) {
            CTask* reactTask = AllocTaskReact_A211F0(m_pPed, jacker, 0);
            Core::Hook::CallMethod<void>(0x00A1E770, seq, reactTask);
        }
    } else if (!m_pPhysicalResponseTask && Core::Hook::Call<bool, CPed*, CEvent*>(0x00A1F2E0, m_pPed, evt)) {
        m_pPhysicalResponseTask = AllocTaskReact_A211F0(m_pPed, jacker, 0);
    }

    m_pEventResponseTask = nullptr;
    CTask* combatTask = AllocTaskCombat_A74C30(jacker);
    if (EventInternal::Field<uint8_t>(m_pPed, 0xA70) == 1 &&
        EventInternal::Field<int32_t>(EventInternal::Field<void*>(m_pPed, 0x21C), 0x12C) != 2) {
        int32_t r = Core::Hook::Call<int32_t>(0x00D0D21A);
        uint32_t bit = (r < 0x3FFF) ? 0x20000u : 0u;
        uint32_t& f60 = EventInternal::Field<uint32_t>(combatTask, 0x60);
        f60 = (f60 & ~0x20000u) | bit;
    }
    if (evt->m_bFlag21 != 0) {
        EventInternal::Field<uint32_t>(combatTask, 0x60) |= 8u;
    }
    Core::Hook::CallMethod<void>(0x00A1E770, seq, combatTask);
    m_pEventResponseTask = seq;
}

void CEventHandlerNY::ComputeMeleeActionResponse(CEventMeleeAction* evt, CTask* /*c*/, CTask* /*p*/) {
    CEntity* attacker = evt->m_pAttacker;
    CEntity* target   = evt->m_pTarget;

    bool bLeaderTarget = false;
    void* pedGroup = CallAbsMethod<void*>(g_EvSym.Ped_CallUnkA66ED0, m_pPed);
    if (pedGroup) {
        void* groupData = EventInternal::Raw(pedGroup) + 8;
        void* leader = CallAbsMethod<void*>(g_EvSym.PedData_GetEntry3C, groupData);
        if (leader && leader == target) {
            const EvVec4* myPos = reinterpret_cast<const EvVec4*>(
                EventInternal::Raw(EventInternal::Field<void*>(m_pPed, 0x20)) + 0x30);
            void* leader2 = CallAbsMethod<void*>(g_EvSym.PedData_GetEntry3C, groupData);
            void* leaderIntel = EventInternal::Field<void*>(leader2, 0x224);
            if (CallAbsMethod<bool, const EvVec4*, int32_t>(
                    g_EvSym.PedIntelSub10_IsPointInside, EventInternal::Raw(leaderIntel) + 0x10, myPos, 0)) {
                bLeaderTarget = true;
            }
        }
    }

    if (!attacker || !target || !m_pPed) return;
    if (attacker != reinterpret_cast<CEntity*>(m_pPed) && target != reinterpret_cast<CEntity*>(m_pPed) && !bLeaderTarget) {
        return;
    }

    const EvVec4* atkPos = reinterpret_cast<const EvVec4*>(EventInternal::Raw(EventInternal::Field<void*>(attacker, 0x20)) + 0x30);
    const EvVec4* tgtPos = reinterpret_cast<const EvVec4*>(EventInternal::Raw(EventInternal::Field<void*>(target, 0x20)) + 0x30);
    float dx = atkPos->x - tgtPos->x;
    float dy = atkPos->y - tgtPos->y;
    float dz = atkPos->z - tgtPos->z;
    if (dy * dy + dx * dx + dz * dz > ReadFloatAt(0x00D5829C)) return;

    void* intel = EventInternal::Field<void*>(m_pPed, 0x224);
    if (bLeaderTarget) {
        m_pEventResponseTask = AllocTaskCombat_A74C30(attacker);
        CallAbsMethod<void, CEntity*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, attacker, 1);
        return;
    }

    switch (evt->m_nTaskID) {
    case 0xC8:
        m_pEventResponseTask = nullptr;
        return;
    case 0x19C:
        if (!CallAbsMethod<bool>(g_EvSym.Ped_GetIntelligenceUnk3C, m_pPed)) {
            void* mem = PoolAlloc(0x0164B01C);
            m_pEventResponseTask = mem ? Core::Hook::CallMethod<CTask*>(0x0045AAA0, mem) : nullptr;
        }
        return;
    case 0x19F:
        if (!CallAbsMethod<bool>(g_EvSym.Ped_GetIntelligenceUnk3C, m_pPed)) {
            void* mem = PoolAlloc(0x0164B01C);
            m_pEventResponseTask = mem
                ? Core::Hook::CallMethod<CTask*>(0x00ABB8D0, mem, 0, 3000, -1)
                : nullptr;
        }
        return;
    case 0x1AB: {
        void* mem = PoolAlloc(0x0164B01C);
        m_pEventResponseTask = mem
            ? Core::Hook::CallMethod<CTask*>(0x00ABB8D0, mem, 0, 9999999, -1)
            : nullptr;
        return;
    }
    case 0x2D6:
    case 0x3FE:
        return;
    case 0x38F:
        if (EventInternal::IsPedEntity(attacker)) {
            m_pEventResponseTask = AllocTaskCombat_A74C30(attacker);
            if (m_pEventResponseTask) EventInternal::Field<uint32_t>(m_pEventResponseTask, 0x60) |= 8u;
            CallAbsMethod<void, CEntity*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, attacker, 1);
        } else {
            m_pEventResponseTask = AllocTaskFlee_AA8600(attacker);
            if (m_pEventResponseTask) EventInternal::Field<uint8_t>(m_pEventResponseTask, 0x39) = 1;
        }
        if (!m_pPhysicalResponseTask && Core::Hook::Call<bool, CPed*, CEvent*>(0x00A1F2E0, m_pPed, evt)) {
            m_pPhysicalResponseTask = AllocTaskReact_A211F0(m_pPed, attacker, 1);
        }
        return;
    case 0x398: {
        void* mem = PoolAlloc(0x0164B01C);
        m_pEventResponseTask = mem
            ? Core::Hook::CallMethod<CTask*>(0x00A0AFE0, mem, attacker, ReadFloatAt(0x00D84E40), ReadFloatAt(0x00D84E44))
            : nullptr;
        return;
    }
    case 0x76C:
        if (!EventInternal::IsPedEntity(attacker)) return;
        if (EventInternal::Field<int32_t>(EventInternal::Field<void*>(m_pPed, 0x21C), 0x12C) == 2 &&
            EventInternal::Field<uint8_t>(attacker, 0x219) != 0) {
            void* wanted = Core::Hook::CallMethod<void*>(0x004389D0, attacker);
            if (CallAbsMethod<int32_t>(g_EvSym.Wanted_GetWantedLevel, wanted) == 0 &&
                EventInternal::Field<float>(wanted, 0x1C) > *g_EvSym.Float_String2) {
                Core::Hook::CallMethod<void>(0x009BEF20, attacker, 1, 1000);
                Core::Hook::CallMethod<void>(0x00A46740, reinterpret_cast<void*>(Core::Rebase(0x0165D340)), atkPos, 0x0C, 1000);
            }
        }
        m_pEventResponseTask = AllocTaskCombat_A74C30(attacker);
        CallAbsMethod<void, CEntity*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, attacker, 1);
        if (!m_pPhysicalResponseTask && Core::Hook::Call<bool, CPed*, CEvent*>(0x00A1F2E0, m_pPed, evt)) {
            m_pPhysicalResponseTask = AllocTaskReact_A211F0(m_pPed, attacker, 0);
        }
        return;
    default:
        CallVSlot<void, int32_t, CEntity*, CEvent*>(this, 0x13C / 4, evt->m_nTaskID, attacker, evt);
        return;
    }
}

void CEventHandlerNY::ComputeGunShotResponse(CEventGunShot* evt, CTask* /*c*/, CTask* /*p*/) {
    CEntity* shooter = evt->m_pFiringEntity;
    if (!shooter) return;

    void* intel = EventInternal::Field<void*>(m_pPed, 0x224);

    switch (evt->m_nTaskID) {
    case 0xC8:
        m_pEventResponseTask = nullptr;
        return;
    case 0x19F:
        if (!CallAbsMethod<bool>(g_EvSym.Ped_GetIntelligenceUnk3C, m_pPed)) {
            void* mem = PoolAlloc(0x0164B01C);
            m_pEventResponseTask = mem
                ? Core::Hook::CallMethod<CTask*>(0x00ABB8D0, mem, 0, 3000, -1)
                : nullptr;
        }
        return;
    case 0x1AB: {
        void* mem = PoolAlloc(0x0164B01C);
        m_pEventResponseTask = mem
            ? Core::Hook::CallMethod<CTask*>(0x00ABB8D0, mem, 0, 9999999, -1)
            : nullptr;
        return;
    }
    case 0x2C4: {
        void* mem = PoolAlloc(0x0164B01C);
        void* veh = EventInternal::Field<void*>(m_pPed, 0xB40);
        m_pEventResponseTask = mem
            ? Core::Hook::CallMethod<CTask*>(0x009B7470, mem, veh, 0)
            : nullptr;
        return;
    }
    case 0x38F:
        if (EventInternal::IsPedEntity(shooter)) {
            m_pEventResponseTask = AllocTaskCombat_A74C30(shooter);
            if (m_pEventResponseTask) EventInternal::Field<uint32_t>(m_pEventResponseTask, 0x60) |= 8u;
            CallAbsMethod<void, CEntity*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, shooter, 1);
        } else {
            m_pEventResponseTask = AllocTaskFlee_AA8600(shooter);
            if (m_pEventResponseTask) EventInternal::Field<uint8_t>(m_pEventResponseTask, 0x39) = 1;
        }
        if (!m_pPhysicalResponseTask && Core::Hook::Call<bool, CPed*, CEvent*>(0x00A1F2E0, m_pPed, evt)) {
            m_pPhysicalResponseTask = AllocTaskReact_A211F0(m_pPed, shooter, 1);
        }
        return;
    case 0x398: {
        void* mem = PoolAlloc(0x0164B01C);
        m_pEventResponseTask = mem
            ? Core::Hook::CallMethod<CTask*>(0x00A0AFE0, mem, shooter, ReadFloatAt(0x00D84E40), ReadFloatAt(0x00D84E44))
            : nullptr;
        return;
    }
    case 0x3FE: {
        if (!EventInternal::IsPedEntity(shooter)) return;
        if ((EventInternal::Field<uint8_t>(m_pPed, 0x26C) & 4) == 0) return;
        void* veh = EventInternal::Field<void*>(m_pPed, 0xB40);
        if (!veh || reinterpret_cast<void*>(m_pPed) == EventInternal::Field<void*>(veh, 0xFA0)) return;
        if (!Core::Hook::CallMethod<void*>(0x00426850, EventInternal::Raw(intel) + 0x44, 0x2C5)) return;

        int32_t slotIdx = EventInternal::Field<int32_t>(m_pPed, 0x2C8) + 5;
        int32_t wType   = *reinterpret_cast<const int32_t*>(EventInternal::Raw(m_pPed) + 0x2B0 + slotIdx * 12);
        void* wInfo     = Core::Hook::Call<void*, int32_t>(0x00924E80, wType);
        if (EventInternal::Field<int32_t>(wInfo, 8) != 1) return;
        if (CallAbsMethod<bool, CEntity*>(g_EvSym.PedIntel_IsFriendlyWithPed, intel, shooter)) return;

        float range1 = EventInternal::Field<float>(wInfo, 0x14);
        float range2 = Core::Hook::CallMethod<float>(0x0089BEA0, intel) + ReadFloatAt(0x00D82338);
        float maxRange = (range1 > range2) ? range1 : range2;

        const EvVec4* shPos = reinterpret_cast<const EvVec4*>(EventInternal::Raw(EventInternal::Field<void*>(shooter, 0x20)) + 0x30);
        const EvVec4* myPos = reinterpret_cast<const EvVec4*>(EventInternal::Raw(EventInternal::Field<void*>(m_pPed, 0x20)) + 0x30);
        float dx = shPos->x - myPos->x;
        float dy = shPos->y - myPos->y;
        float dz = shPos->z - myPos->z;
        if (std::sqrt(dz * dz + dx * dx + dy * dy) >= maxRange) {
            m_pEventResponseTask = nullptr;
            return;
        }
        uint32_t acc = EventInternal::Field<uint8_t>(m_pPed, 0x388);
        void* mem = PoolAlloc(0x0164B01C);
        m_pEventResponseTask = mem
            ? Core::Hook::CallMethod<CTask*>(0x00A98020, mem, shooter, 0, maxRange, acc, 8, 0)
            : nullptr;
        return;
    }
    case 0x2D6:
    case 0x76C: {
        if (!EventInternal::IsPedEntity(shooter)) return;
        if (EventInternal::Field<int32_t>(EventInternal::Field<void*>(m_pPed, 0x21C), 0x12C) == 2 &&
            EventInternal::Field<uint8_t>(shooter, 0x219) != 0) {
            void* wanted = Core::Hook::CallMethod<void*>(0x004389D0, shooter);
            if (CallAbsMethod<int32_t>(g_EvSym.Wanted_GetWantedLevel, wanted) == 0 &&
                EventInternal::Field<float>(wanted, 0x1C) > *g_EvSym.Float_String2) {
                Core::Hook::CallMethod<void>(0x009BEF20, shooter, 1, 1000);
                int32_t slotIdx = EventInternal::Field<int32_t>(shooter, 0x2C8) + 5;
                int32_t wType   = *reinterpret_cast<const int32_t*>(EventInternal::Raw(shooter) + 0x2B0 + slotIdx * 12);
                void* wInfo     = Core::Hook::Call<void*, int32_t>(0x00924E80, wType);
                int32_t fireType = EventInternal::Field<int32_t>(wInfo, 8);
                int32_t dmgType  = EventInternal::Field<int32_t>(wInfo, 0x0C);
                const EvVec4* shPos = reinterpret_cast<const EvVec4*>(
                    EventInternal::Raw(EventInternal::Field<void*>(shooter, 0x20)) + 0x30);
                int32_t crime = 0x1C, dur = 1000;
                if (dmgType == 4) {
                    crime = 0x1E;
                } else if (fireType == 3 && dmgType == 3) {
                    crime = 0x16;
                    dur   = 6000;
                }
                Core::Hook::CallMethod<void>(0x00A46740, reinterpret_cast<void*>(Core::Rebase(0x0165D340)), shPos, crime, dur);
            }
        }
        m_pEventResponseTask = AllocTaskCombat_A74C30(shooter);
        CallAbsMethod<void, CEntity*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, shooter, 1);
        if (!m_pPhysicalResponseTask && Core::Hook::Call<bool, CPed*, CEvent*>(0x00A1F2E0, m_pPed, evt)) {
            m_pPhysicalResponseTask = AllocTaskReact_A211F0(m_pPed, shooter, 0);
        }
        return;
    }
    default:
        CallVSlot<void, int32_t, CEntity*, CEvent*>(this, 0x13C / 4, evt->m_nTaskID, shooter, evt);
        return;
    }
}

void CEventHandlerNY::ComputePedCollisionWithPedResponse(CEventPedCollisionWithPed* evt, CTask* /*c*/, CTask* /*p*/) {
    CEntity* otherPed = evt->m_pOtherPed;
    if (!otherPed) return;

    void* otherMat = EventInternal::Field<void*>(otherPed, 0x20);
    void* myMat    = EventInternal::Field<void*>(m_pPed, 0x20);
    float dx = EventInternal::Field<float>(otherMat, 0x30) - EventInternal::Field<float>(myMat, 0x30);
    float dy = EventInternal::Field<float>(otherMat, 0x34) - EventInternal::Field<float>(myMat, 0x34);
    float dz = EventInternal::Field<float>(otherMat, 0x38) - EventInternal::Field<float>(myMat, 0x38);

    float dotMyFwd = EventInternal::Field<float>(myMat, 0x10) * dx
                   + EventInternal::Field<float>(myMat, 0x14) * dy
                   + EventInternal::Field<float>(myMat, 0x18) * dz;
    bool bOtherInFront = (dotMyFwd >= 0.0f);

    float dotOtherFwd = EventInternal::Field<float>(otherMat, 0x10) * dx
                      + EventInternal::Field<float>(otherMat, 0x14) * dy
                      + EventInternal::Field<float>(otherMat, 0x18) * dz;
    bool bMeInFrontOfOther = (dotOtherFwd <= 0.0f);

    int32_t myMove    = evt->m_nMoveState;
    int32_t otherMove = evt->m_nOtherMoveState;
    bool bSkipShove   = (ReadU32At(0x010F8044) == 2) && (((EventInternal::Field<uint32_t>(m_pPed, 0x2A0) >> 22) & 1) != 0);

    CTask* outTask = nullptr;
    void* otherIntel = EventInternal::Field<void*>(otherPed, 0x224);
    void** oSlots = reinterpret_cast<void**>(EventInternal::Raw(otherIntel) + 0x44);
    void* otherTop = nullptr;
    for (int i = 0; i < 5; ++i) {
        if (oSlots[i]) {
            otherTop = oSlots[i];
            break;
        }
    }
    if (otherTop && CallVSlot<int32_t>(otherTop, 0x0C / 4) == 0x391) {
        m_pEventResponseTask = nullptr;
        return;
    }

    auto tryShoveTask = [&](bool isSprint) {
        if (bSkipShove) return;
        if (otherPed == CallAbsMethod<CEntity*>(g_EvSym.Ped_GetUnkE10, m_pPed)) return;
        void* myIntel = EventInternal::Field<void*>(m_pPed, 0x224);
        if (CallAbsMethod<bool, CEntity*>(g_EvSym.PedIntel_IsFriendlyWithPed, myIntel, otherPed)) return;
        if (EventInternal::Field<uint8_t>(otherPed, 0x211) != 0) return;

        CallAbsMethod<void, CEntity*>(g_EvSym.Ped_SetUnkE10, m_pPed, otherPed);
        void* mem = PoolAlloc(0x0164B01C);
        CTask* shove = mem ? Core::Hook::CallMethod<CTask*>(0x00A1F6D0, mem, otherPed) : nullptr;
        (void)isSprint;
        Core::Hook::CallMethod<void>(0x009E5AC0, EventInternal::Raw(myIntel) + 0x44, shove, 4);
    };

    auto getPedSide = [&]() -> int32_t {
        const EvVec4* otherPos = reinterpret_cast<const EvVec4*>(EventInternal::Raw(otherMat) + 0x30);
        alignas(16) uint8_t box[0x80];
        Core::Hook::CallMethod<void>(0x008ECD30, box, m_pPed, otherPos->z, ReadFloatAt(0x00D6D870), 0, 0, 0, 0, 0, 0);
        return Core::Hook::CallMethod<int32_t>(0x008E7B20, box, otherPos);
    };

    if (myMove == 2 && otherMove == 2) {
        if (bOtherInFront) tryShoveTask(false);
    } else if ((myMove == 3 || myMove == 4) && (otherMove == 2 || otherMove == 3 || otherMove == 4)) {
        if (bOtherInFront) {
            if (!bMeInFrontOfOther) {
                tryShoveTask(false);
            } else {
                bool bYield = false;
                if (otherMove != 2) {
                    void** modelPtrs = reinterpret_cast<void**>(Core::Rebase(0x015F73B0));
                    float myVal    = EventInternal::Field<float>(modelPtrs[EventInternal::Field<int16_t>(m_pPed, 0x2E)], 0xF8);
                    float otherVal = EventInternal::Field<float>(modelPtrs[EventInternal::Field<int16_t>(otherPed, 0x2E)], 0xF8);
                    float thresh   = ReadFloatAt(0x00D70DA8);
                    if (myVal > thresh && (otherVal <= thresh || myVal > otherVal)) {
                        bYield = true;
                    }
                }
                if (bYield) {
                    int32_t side = getPedSide();
                    void* mem = PoolAlloc(0x0164B01C);
                    outTask = mem
                        ? Core::Hook::CallMethod<CTask*>(0x00C73C80, mem, side, 0)
                        : nullptr;
                } else if (myMove == 4) {
                    int32_t side = getPedSide();
                    void* mem = PoolAlloc(0x0164B01C);
                    outTask = mem ? Core::Hook::CallMethod<CTask*>(0x00ABC890, mem, side) : nullptr;
                }
            }
        }
    } else if ((myMove == 0 || myMove == 1) && (otherMove == 2 || otherMove == 3 || otherMove == 4)) {
        if (bMeInFrontOfOther) {
            int32_t side = getPedSide();
            if (otherMove != 2) {
                void* mem = PoolAlloc(0x0164B01C);
                outTask = mem ? Core::Hook::CallMethod<CTask*>(0x00ABC890, mem, side) : nullptr;
            }
        }
    } else if ((myMove == 2 || myMove == 3 || myMove == 4) && (otherMove == 0 || otherMove == 1)) {
        if (bOtherInFront) {
            tryShoveTask(myMove == 4);
        }
    }

    m_pEventResponseTask = outTask;
}

void CEventHandlerNY::ComputeBuildingCollisionResponse(CEventBuildingCollision* /*evt*/, CTask* curTask, CTask* /*p*/) {
    if (!curTask) return;
    void* mem = PoolAlloc(0x0164B01C);
    m_pEventResponseTask = mem ? Core::Hook::CallMethod<CTask*>(0x009F0980, mem) : nullptr;
}

void CEventHandlerNY::ComputeObjectCollisionResponse(CEventObjectCollision* evt, CTask* /*c*/, CTask* physTask) {
    m_pEventResponseTask = nullptr;
    if (!physTask) return;

    void* intel   = EventInternal::Field<void*>(m_pPed, 0x224);
    void* taskMgr = EventInternal::Raw(intel) + 0x44;
    void* active  = Core::Hook::CallMethod<void*>(0x009E5730, taskMgr);
    if (*reinterpret_cast<const uint8_t*>(Core::Rebase(0x00F317E8)) == 0) return;
    if (!active) return;
    if (!CallVSlot<bool>(active, 0x28 / 4) && EventInternal::Field<uint8_t>(m_pPed, 0x219) == 0) return;

    void* moveTask = CallVSlot<void*>(active, 0x30 / 4);
    int32_t moveState = evt->m_nMoveState;
    if (moveState == 1) return;

    CEntity* obj = evt->m_pObject;
    bool bIsDoor = EventInternal::Field<uint8_t>(obj, 0x22B) > 0;
    bool bFixed  = ((EventInternal::Field<uint32_t>(obj, 0x24) >> 2) & 1) != 0;
    void** modelPtrs = reinterpret_cast<void**>(Core::Rebase(0x015F73B0));
    bool bModelFlag  = ((EventInternal::Field<uint32_t>(modelPtrs[EventInternal::Field<int16_t>(obj, 0x2E)], 0x40) >> 19) & 1) != 0;

    bool bCanOpenDoor = false;
    if (bIsDoor && !bFixed && !bModelFlag && moveTask && CallVSlot<bool>(moveTask, 0x18 / 4)) {
        alignas(16) EvVec4 targetPos{};
        CallVSlot<void, EvVec4*>(moveTask, 0x1C / 4, &targetPos);
        const EvVec4* pedPos = reinterpret_cast<const EvVec4*>(
            EventInternal::Raw(EventInternal::Field<void*>(m_pPed, 0x20)) + 0x30);
        alignas(16) uint8_t box[0x80];
        Core::Hook::CallMethod<void>(0x008ECD30, box, obj, pedPos->z, ReadFloatAt(0x00D6D870), 0, 0, 0, 0, 0, 0);
        int32_t s1 = Core::Hook::CallMethod<int32_t>(0x008E7B20, box, pedPos);
        int32_t s2 = Core::Hook::CallMethod<int32_t>(0x008E7B20, box, &targetPos);
        if (s1 != s2) {
            alignas(16) EvVec4 dir{ targetPos.x - pedPos->x, targetPos.y - pedPos->y, targetPos.z - pedPos->z, 0.0f };
            Core::Hook::CallMethod<void>(0x0042F5D0, &dir);
            bCanOpenDoor = Core::Hook::CallMethod<bool>(0x008DFE00, obj, pedPos, &dir);
        }
    }

    if (evt->m_bPushObject != 0 && bIsDoor && !bFixed && !bCanOpenDoor) {
        void* slot4 = Core::Hook::CallMethod<void*>(0x009E56E0, taskMgr, 4);
        if (!slot4 || CallVSlot<int32_t>(slot4, 0x0C / 4) != 0x13D) {
            if (evt->m_fDamageIntensity > ReadFloatAt(0x00D50398)) {
                void* mem = PoolAlloc(0x0164B01C);
                CTask* pushTask = mem
                    ? Core::Hook::CallMethod<CTask*>(0x00A1F470, mem, obj)
                    : nullptr;
                Core::Hook::CallMethod<void>(0x009E5AC0, taskMgr, pushTask, 4);
            }
            return;
        }
    }

    if (evt->m_bPushObject != 0) return;
    void* pA90 = EventInternal::Field<void*>(m_pPed, 0xA90);
    if ((EventInternal::Field<uint32_t>(pA90, 0x50) >> 13) & 1) return;
    if (!CallVSlot<bool>(moveTask, 0x18 / 4)) return;
    if (bIsDoor && !bCanOpenDoor) return;
    if ((EventInternal::Field<uint32_t>(m_pPed, 0x29C) & 0x800u) && (bFixed || bModelFlag)) return;

    alignas(16) EvVec4 targetPos{};
    CallVSlot<void, EvVec4*>(moveTask, 0x1C / 4, &targetPos);
    void* mem = PoolAlloc(0x0164B01C);
    CTask* avoidTask = mem
        ? Core::Hook::CallMethod<CTask*>(0x00AAAF40, mem, moveState, &targetPos, obj, 0)
        : nullptr;
    if (avoidTask) {
        EventInternal::Field<uint32_t>(avoidTask, 0x9C) |= 0x10u;
        if (bIsDoor) EventInternal::Field<uint32_t>(avoidTask, 0x9C) |= 0x40u;
    }
    Core::Hook::CallMethod<void>(0x0089BBB0, m_sub34, avoidTask);
}

void CEventHandlerNY::ComputeDeathResponse(CEventDeath* evt, CTask* /*c*/, CTask* /*p*/) {
    void* mem = PoolAlloc(0x0164B01C);
    m_pEventResponseTask = mem
        ? Core::Hook::CallMethod<CTask*>(0x00ABCF10, mem, evt->m_nDeathTime, evt->m_bDrowning, 0)
        : nullptr;
}

void CEventHandlerNY::ComputeDeadPedResponse(CEventDeadPed* evt, CTask* /*c*/, CTask* /*p*/) {
    CEntity* deadPed = evt->m_pPed;
    if (!deadPed) return;

    const EvVec4* myPos   = reinterpret_cast<const EvVec4*>(EventInternal::Raw(EventInternal::Field<void*>(m_pPed, 0x20)) + 0x30);
    const EvVec4* deadPos = reinterpret_cast<const EvVec4*>(EventInternal::Raw(EventInternal::Field<void*>(deadPed, 0x20)) + 0x30);

    if (EventInternal::Field<uint8_t>(m_pPed, 0x219) != 0) {
        float dx = myPos->x - deadPos->x;
        float dy = myPos->y - deadPos->y;
        if (dy * dy + dx * dx >= ReadFloatAt(0x00DCB7C0)) return;
        void* intel = EventInternal::Field<void*>(m_pPed, 0x224);
        if (CallAbsMethod<void*>(g_EvSym.PedIntel_GetTask431, intel)) return;
        if (CallAbsMethod<void*>(g_EvSym.PedIntel_GetPrimaryTaskIf1016, intel)) return;
        if (Core::Hook::CallMethod<bool>(0x0094E7D0, EventInternal::Raw(m_pPed) + 0xBC0)) return;
        Core::Hook::CallMethod<void>(0x008332A0, reinterpret_cast<void*>(Core::Rebase(0x011DC4B0)), 9, 5, 0, 0);
        return;
    }

    switch (evt->m_nTaskID) {
    case 0xC8:
        m_pEventResponseTask = nullptr;
        return;
    case 0x1AB: {
        void* mem = PoolAlloc(0x0164B01C);
        m_pEventResponseTask = mem
            ? Core::Hook::CallMethod<CTask*>(0x00ABB8D0, mem, 0, 99999999, -1)
            : nullptr;
        return;
    }
    case 0x258: {
        int32_t r = Core::Hook::Call<int32_t>(0x00D0D21A) & 0xFFFF;
        float frac = static_cast<float>(r) * ReadFloatAt(0x00EBE1D8);
        int32_t dur = 15000 - static_cast<int32_t>(frac * ReadFloatAt(0x00D59E28));
        void* mem = PoolAlloc(0x0164B01C);
        m_pEventResponseTask = mem
            ? Core::Hook::CallMethod<CTask*>(0x00AB7DF0, mem, deadPed, dur)
            : nullptr;
        return;
    }
    case 0x38F: {
        void* intel = EventInternal::Field<void*>(m_pPed, 0x224);
        m_pEventResponseTask = AllocTaskCombat_A74C30(deadPed);
        if (m_pEventResponseTask) EventInternal::Field<uint32_t>(m_pEventResponseTask, 0x60) |= 8u;
        CallAbsMethod<void, CEntity*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, deadPed, 1);
        return;
    }
    default:
        CallVSlot<void, int32_t, CEntity*>(this, 0x12C / 4, evt->m_nTaskID, deadPed);
        return;
    }
}

void CEventHandlerNY::ComputeRevivedResponse(CEventRevived* evt, CTask* /*c*/, CTask* /*p*/) {
    evt->m_bLowPriority = 1;
    void* mem = PoolAlloc(0x0164B01C);
    m_pEventResponseTask = mem
        ? Core::Hook::CallMethod<CTask*>(0x00ABCAC0, mem, evt->m_pReviver, evt->m_pVehicle)
        : nullptr;
}

void CEventHandlerNY::ComputePedToChaseResponse(CEventPedToChase* evt, CTask* /*c*/, CTask* /*p*/) {
    if (!evt->m_pPed) return;
    m_pEventResponseTask = AllocTaskCombat_A74C30(evt->m_pPed);
}

void CEventHandlerNY::ComputePedToFleeResponse(CEventPedToFlee* evt, CTask* /*c*/, CTask* /*p*/) {
    CEntity* threat = evt->m_pPed;
    if (!threat) return;
    void* intel = EventInternal::Field<void*>(m_pPed, 0x224);
    m_pEventResponseTask = AllocTaskCombat_A74C30(threat);
    if (m_pEventResponseTask) EventInternal::Field<uint32_t>(m_pEventResponseTask, 0x60) |= 8u;
    CallAbsMethod<void, CEntity*, int32_t>(g_EvSym.PedIntel_SetSub25CTarget, intel, threat, 1);
    if (!m_pPhysicalResponseTask && Core::Hook::Call<bool, CPed*, CEvent*>(0x00A1F2E0, m_pPed, evt)) {
        m_pPhysicalResponseTask = AllocTaskReact_A211F0(m_pPed, threat, 1);
    }
}

// =============================================================================
// InstallEventsAIHooks() — Clusters B, C, D
// =============================================================================

void InstallEventsAIHooks() {
    ResolveEventSymbols();

    // FactoryNY & ScannerNY
    Core::Hook::Install(0x00441E00, &CEventFactoryNY::ScalarDeletingDtor);
    Core::Hook::Install(0x004519D0, &CEventScannerNY::ScalarDeletingDtor);

    // Acquaintance subclasses
    Core::Hook::Install(0x0045A980, &CEventAcquaintancePedHate::Ctor);
    Core::Hook::Install(0x0045A9A0, &CEventAcquaintancePedHate::GetEventType);
    Core::Hook::Install(0x0045A9B0, &CEventAcquaintancePedHate::CloneEditable);
    Core::Hook::Install(0x0045A9E0, &CEventAcquaintancePedHate::ScalarDeletingDtor);
    Core::Hook::Install(0x0045AA20, &CEventAcquaintancePedHate::GetEventPriority);

    Core::Hook::Install(0x009AD870, &CEventAcquaintancePedDislike::Ctor);
    Core::Hook::Install(0x009B1380, &CEventAcquaintancePedDislike::CloneEditable);
    Core::Hook::Install(0x009B3A00, &CEventAcquaintancePedDislike::ScalarDeletingDtor);

    Core::Hook::Install(0x00984DD0, &CEventAcquaintancePedWanted::Ctor);
    Core::Hook::Install(0x00984DF0, &CEventAcquaintancePedWanted::GetEventType);
    Core::Hook::Install(0x00987700, &CEventAcquaintancePedWanted::CloneEditable);
    Core::Hook::Install(0x00987DF0, &CEventAcquaintancePedWanted::ScalarDeletingDtor);

    Core::Hook::Install(0x00A542B0, &CEventAcquaintancePedRespect::CloneEditable);
    Core::Hook::Install(0x00A559B0, &CEventAcquaintancePedRespect::ScalarDeletingDtor);

    Core::Hook::Install(0x00A542E0, &CEventAcquaintancePedLike::CloneEditable);
    Core::Hook::Install(0x00A559E0, &CEventAcquaintancePedLike::ScalarDeletingDtor);

    Core::Hook::Install(0x00A525B0, &CEventAcquaintancePedHateBadlyLit::Ctor);
    Core::Hook::Install(0x00A54310, &CEventAcquaintancePedHateBadlyLit::CloneEditable);
    Core::Hook::Install(0x00A55A10, &CEventAcquaintancePedHateBadlyLit::ScalarDeletingDtor);

    Core::Hook::Install(0x00A50BD0, &CEventSeenCop::Ctor);
    Core::Hook::Install(0x00A54340, &CEventSeenCop::CloneEditable);
    Core::Hook::Install(0x00A55A40, &CEventSeenCop::ScalarDeletingDtor);

    // Player/Ped collision subclasses & ScriptedAttractor
    Core::Hook::Install(0x00A50B20, &CEventPedCollisionWithPlayer::Ctor);
    Core::Hook::Install(0x00A541D0, &CEventPedCollisionWithPlayer::Clone);
    Core::Hook::Install(0x00A55920, &CEventPedCollisionWithPlayer::ScalarDeletingDtor);

    Core::Hook::Install(0x00A50B60, &CEventPlayerCollisionWithPed::Ctor);
    Core::Hook::Install(0x00A54220, &CEventPlayerCollisionWithPed::Clone);
    Core::Hook::Install(0x00A55950, &CEventPlayerCollisionWithPed::ScalarDeletingDtor);

    Core::Hook::Install(0x00A50BA0, &CEventScriptedAttractor::Ctor);
    Core::Hook::Install(0x00A54270, &CEventScriptedAttractor::CloneEditable);
    Core::Hook::Install(0x00A55980, &CEventScriptedAttractor::ScalarDeletingDtor);

    // Health & Leader events
    Core::Hook::Install(0x00A50C70, &CEventHealthLow::GetEventPriority);
    Core::Hook::Install(0x00A54370, &CEventHealthLow::CloneEditable);
    Core::Hook::Install(0x00A55A70, &CEventHealthLow::ScalarDeletingDtor);

    Core::Hook::Install(0x00A50C60, &CEventHealthReallyLow::GetEventPriority);
    Core::Hook::Install(0x00A543A0, &CEventHealthReallyLow::CloneEditable);
    Core::Hook::Install(0x00A55AA0, &CEventHealthReallyLow::ScalarDeletingDtor);

    Core::Hook::Install(0x00A50BF0, &CEventLeaderEnteredCarAsDriver::Ctor);
    Core::Hook::Install(0x00A50C20, &CEventLeaderEnteredCarAsDriver::Dtor);
    Core::Hook::Install(0x00A543D0, &CEventLeaderEnteredCarAsDriver::Clone);
    Core::Hook::Install(0x00A55AD0, &CEventLeaderEnteredCarAsDriver::ScalarDeletingDtor);

    Core::Hook::Install(0x00A54410, &CEventLeaderExitedCarAsDriver::Clone);
    Core::Hook::Install(0x00A55B10, &CEventLeaderExitedCarAsDriver::ScalarDeletingDtor);

    Core::Hook::Install(0x00A50C50, &CEventLeaderHolsteredWeapon::GetEventPriority);
    Core::Hook::Install(0x00A54440, &CEventLeaderHolsteredWeapon::Clone);
    Core::Hook::Install(0x00A55B40, &CEventLeaderHolsteredWeapon::ScalarDeletingDtor);

    Core::Hook::Install(0x00A54470, &CEventLeaderUnholsteredWeapon::Clone);
    Core::Hook::Install(0x00A55B70, &CEventLeaderUnholsteredWeapon::ScalarDeletingDtor);

    Core::Hook::Install(0x00A544A0, &CEventLeaderEnteredCover::Clone);
    Core::Hook::Install(0x00A55BA0, &CEventLeaderEnteredCover::ScalarDeletingDtor);

    Core::Hook::Install(0x00A544D0, &CEventLeaderLeftCover::Clone);
    Core::Hook::Install(0x00A55BD0, &CEventLeaderLeftCover::ScalarDeletingDtor);

    // NewTask / FlushTasks / ImminentDanger / OnFire
    Core::Hook::Install(0x0088F680, &CEventNewTask::Ctor);
    Core::Hook::Install(0x00893C10, &CEventNewTask::Clone);
    Core::Hook::Install(0x008955D0, &CEventNewTask::ScalarDeletingDtor);

    Core::Hook::Install(0x009E5DE0, &CEventFlushTasks::Clone);
    Core::Hook::Install(0x009E6450, &CEventFlushTasks::ScalarDeletingDtor);

    Core::Hook::Install(0x0095C110, &CEventImminentDanger::Ctor);
    Core::Hook::Install(0x0095C190, &CEventImminentDanger::Dtor);
    Core::Hook::Install(0x0095C1C0, &CEventImminentDanger::GetEventPriority);
    Core::Hook::Install(0x0095E970, &CEventImminentDanger::Clone);
    Core::Hook::Install(0x0095FDA0, &CEventImminentDanger::ScalarDeletingDtor);

    Core::Hook::Install(0x0095C1D0, &CEventOnFire::GetEventPriority);
    Core::Hook::Install(0x0095E9B0, &CEventOnFire::Clone);
    Core::Hook::Install(0x0095FDE0, &CEventOnFire::ScalarDeletingDtor);

    // SoundDynamic / ShoutTargetPosition / CallForCover / InjuredCryForHelp
    Core::Hook::Install(0x00976B40, &CEventSoundDynamic::Ctor);
    Core::Hook::Install(0x00976200, &CEventSoundDynamic::Dtor);
    Core::Hook::Install(0x00978A30, &CEventSoundDynamic::CloneEditable);
    Core::Hook::Install(0x0097AAB0, &CEventSoundDynamic::ScalarDeletingDtor);

    Core::Hook::Install(0x00496B00, &CEventShoutTargetPosition::Ctor);
    Core::Hook::Install(0x00496B40, &CEventShoutTargetPosition::Dtor);
    Core::Hook::Install(0x00496B80, &CEventShoutTargetPosition::GetEventType);
    Core::Hook::Install(0x00496B90, &CEventShoutTargetPosition::GetLocalSoundLevel);
    Core::Hook::Install(0x00496BA0, &CEventShoutTargetPosition::CloneEditable);
    Core::Hook::Install(0x00496C00, &CEventShoutTargetPosition::ScalarDeletingDtor);

    Core::Hook::Install(0x00A74B30, &CEventCallForCover::Ctor);
    Core::Hook::Install(0x00A74B60, &CEventCallForCover::Dtor);
    Core::Hook::Install(0x00A74B90, &CEventCallForCover::GetEventType);
    Core::Hook::Install(0x00A80480, &CEventCallForCover::CloneEditable);
    Core::Hook::Install(0x00A8E1F0, &CEventCallForCover::ScalarDeletingDtor);

    Core::Hook::Install(0x00ABDE70, &CEventInjuredCryForHelp::CloneEditable);
    Core::Hook::Install(0x00AC0330, &CEventInjuredCryForHelp::ScalarDeletingDtor);

    // Damage / Death / DeadPed
    Core::Hook::Install(0x008ADE10, &CEventDamage::GetLocalSoundLevel);
    Core::Hook::Install(0x00AB9A00, &CEventDamage::Ctor);
    Core::Hook::Install(0x00AB9A50, &CEventDamage::IsUrgent);
    Core::Hook::Install(0x00AB9A60, &CEventDamage::ClearUrgent);
    Core::Hook::Install(0x00AB9A70, &CEventDamage::GetEventPriority);
    Core::Hook::Install(0x00AB9A80, &CEventDamage::Dtor);
    Core::Hook::Install(0x00AB9B70, &CEventDamage::GetSourceEntity);
    Core::Hook::Install(0x00AB9BA0, &CEventDamage::GetSourcePedIfPlayer);
    Core::Hook::Install(0x00AB9BD0, &CEventDamage::ReportCriminalEvent);
    Core::Hook::Install(0x00AB9CB0, &CEventDamage::ShouldBeCommunicated);
    Core::Hook::Install(0x00AB9CD0, &CEventDamage::TakesPriorityOver);
    Core::Hook::Install(0x00ABA780, &CEventDamage::AffectsPed);
    Core::Hook::Install(0x00ABB6B0, &CEventDamage::CopyCtor);
    Core::Hook::Install(0x00ABB6E0, &CEventDamage::CloneEditable);
    Core::Hook::Install(0x00ABB700, &CEventDamage::ScalarDeletingDtor);

    Core::Hook::Install(0x00AB9E00, &CEventDeath::Ctor);
    Core::Hook::Install(0x00AB9E30, &CEventDeath::CtorWithTime);
    Core::Hook::Install(0x00AB9E60, &CEventDeath::Dtor);
    Core::Hook::Install(0x00ABB110, &CEventDeath::Clone);
    Core::Hook::Install(0x00ABB730, &CEventDeath::ScalarDeletingDtor);

    Core::Hook::Install(0x00AB9E70, &CEventDeadPed::Ctor);
    Core::Hook::Install(0x00AB9EB0, &CEventDeadPed::GetEventType);
    Core::Hook::Install(0x00AB9EC0, &CEventDeadPed::Dtor);
    Core::Hook::Install(0x00ABAFD0, &CEventDeadPed::AffectsPed);
    Core::Hook::Install(0x00ABB140, &CEventDeadPed::CloneEditable);
    Core::Hook::Install(0x00ABB760, &CEventDeadPed::ScalarDeletingDtor);

    // CEventHandlerNY
    Core::Hook::Install(0x004519A0, &CEventHandlerNY::ScalarDeletingDtor);
    Core::Hook::Install(0x0045ABE0, &CEventHandlerNY::ComputeEventResponseTask_NY);
    Core::Hook::Install(0x0045ACB0, &CEventHandlerNY::ComputeVehicleCollisionResponse);
    Core::Hook::Install(0x0045AF30, &CEventHandlerNY::ComputeDamageResponse);
    Core::Hook::Install(0x0045B580, &CEventHandlerNY::ComputeVehiclePotentialCollisionResponse);
    Core::Hook::Install(0x0045BAF0, &CEventHandlerNY::ComputePedEnteredMyVehicleResponse_NY);
    Core::Hook::Install(0x0045BED0, &CEventHandlerNY::ComputeGunAimedAtResponse);
    Core::Hook::Install(0x0045C680, &CEventHandlerNY::ComputePedDamageReaction_NY);
    Core::Hook::Install(0x0045D290, &CEventHandlerNY::ComputeDraggedOutCarResponse);
    Core::Hook::Install(0x00A69390, &CEventHandlerNY::ComputeMeleeActionResponse);
    Core::Hook::Install(0x00A69930, &CEventHandlerNY::ComputeGunShotResponse);
    Core::Hook::Install(0x00A69F20, &CEventHandlerNY::ComputePedCollisionWithPedResponse);
    Core::Hook::Install(0x00A6A3E0, &CEventHandlerNY::ComputeBuildingCollisionResponse);
    Core::Hook::Install(0x00A6A410, &CEventHandlerNY::ComputeObjectCollisionResponse);
    Core::Hook::Install(0x00A6A750, &CEventHandlerNY::ComputeDeathResponse);
    Core::Hook::Install(0x00A6A7A0, &CEventHandlerNY::ComputeDeadPedResponse);
    Core::Hook::Install(0x00A6AC00, &CEventHandlerNY::ComputeRevivedResponse);
    Core::Hook::Install(0x00A6AC40, &CEventHandlerNY::ComputePedToChaseResponse);
    Core::Hook::Install(0x00A6AC80, &CEventHandlerNY::ComputePedToFleeResponse);
}

