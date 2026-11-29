#pragma once

#include "Core/Hook.h"
#include <cstddef>
#include <cstdint>

class CEntity;
class CPed;
class CVehicle;
class CTask;

#ifndef VALIDATE_SIZE
#define VALIDATE_SIZE(struc, size) \
    static_assert(sizeof(struc) == (size), "Invalid structure size of " #struc)
#endif

#ifndef VALIDATE_OFFSET
#define VALIDATE_OFFSET(struc, member, offset) \
    static_assert(offsetof(struc, member) == (offset), "Invalid offset of " #struc "::" #member)
#endif

// 16-byte aligned stack vector for all rage::Vector3 out-parameters & SSE ops
struct alignas(16) EvVec4 {
    float x;
    float y;
    float z;
    float w;
};
VALIDATE_SIZE(EvVec4, 0x10);

// 4-byte aligned 16-byte vector field for class layouts (exact offsets without C4324 base-padding drift)
struct EvVec4Field {
    float x;
    float y;
    float z;
    float w;

    inline EvVec4* AsVec4() { return reinterpret_cast<EvVec4*>(this); }
    inline const EvVec4* AsVec4() const { return reinterpret_cast<const EvVec4*>(this); }
};
VALIDATE_SIZE(EvVec4Field, 0x10);

enum eEventType : int32_t {
    EVENT_VEHICLE_COLLISION             = 0x01,
    EVENT_PED_COLLISION_WITH_PED        = 0x02,
    EVENT_PED_COLLISION_WITH_PLAYER     = 0x03,
    EVENT_PLAYER_COLLISION_WITH_PED     = 0x04,
    EVENT_OBJECT_COLLISION              = 0x05,
    EVENT_BUILDING_COLLISION            = 0x06,
    EVENT_DRAGGED_OUT_CAR               = 0x07,
    EVENT_DAMAGE                        = 0x09,
    EVENT_DEATH                         = 0x0A,
    EVENT_DEAD_PED                      = 0x0B,
    EVENT_POTENTIAL_GET_RUN_OVER        = 0x0C,
    EVENT_GUN_SHOT                      = 0x0F,
    EVENT_COP_CAR_BEING_STOLEN          = 0x10,
    EVENT_PED_ENTERED_MY_VEHICLE        = 0x11,
    EVENT_REVIVED                       = 0x12,
    EVENT_PED_TO_CHASE                  = 0x19,
    EVENT_PED_TO_FLEE                   = 0x1A,
    EVENT_ATTRACTOR                     = 0x1B,
    EVENT_VEHICLE_TO_STEAL              = 0x1C,
    EVENT_GUN_AIMED_AT                  = 0x1F,
    EVENT_SCRIPT_COMMAND                = 0x20,
    EVENT_IN_AIR                        = 0x21,
    EVENT_ACQUAINTANCE_PED_HATE         = 0x24,
    EVENT_ACQUAINTANCE_PED_DISLIKE      = 0x25,
    EVENT_ACQUAINTANCE_PED_LIKE         = 0x26,
    EVENT_ACQUAINTANCE_PED_RESPECT      = 0x27,
    EVENT_CAR_UNDRIVEABLE               = 0x2D,
    EVENT_POTENTIAL_WALK_INTO_FIRE      = 0x2E,
    EVENT_SCRIPTED_ATTRACTOR            = 0x30,
    EVENT_GUN_SHOT_WHIZZED_BY           = 0x31,
    EVENT_HEALTH_REALLY_LOW             = 0x34,
    EVENT_HEALTH_LOW                    = 0x35,
    EVENT_LEADER_ENTERED_CAR_AS_DRIVER  = 0x36,
    EVENT_LEADER_EXITED_CAR_AS_DRIVER   = 0x37,
    EVENT_POTENTIAL_WALK_INTO_VEHICLE   = 0x38,
    EVENT_ON_FIRE                       = 0x3A,
    EVENT_FIRE_NEARBY                   = 0x3B,
    EVENT_SOUND_LOUD                    = 0x3D,
    EVENT_SOUND_QUIET                   = 0x3E,
    EVENT_ACQUAINTANCE_PED_HATE_BADLY_LIT = 0x3F,
    EVENT_SEEN_PANICKED_PED             = 0x41,
    EVENT_IN_WATER                      = 0x42,
    EVENT_SEEN_COP                      = 0x48,
    EVENT_PLAYER_LOCK_ON_TARGET         = 0x4E,
    EVENT_VEHICLE_ON_FIRE               = 0x4F,
    EVENT_PED_ON_CAR_ROOF               = 0x53,
    EVENT_STUCK_IN_AIR                  = 0x5D,
    EVENT_COMMUNICATE_EVENT             = 0x62,
    EVENT_CALL_FOR_COVER                = 0x66,
    EVENT_SHOUT_TARGET_POSITION         = 0x67,
    EVENT_GUN_SHOT_BULLET_IMPACT        = 0x74,
    EVENT_ACQUAINTANCE_PED_WANTED       = 0x75,
    EVENT_INJURED_CRY_FOR_HELP          = 0x77,
    EVENT_NEW_TASK                      = 0x78,
    EVENT_STATIC_COUNT_REACHED_MAX      = 0x79,
    EVENT_POTENTIAL_BE_WALKED_INTO      = 0x7B,
    EVENT_GIVE_PED_TASK                 = 0x7C,
    EVENT_MELEE_ACTION                  = 0x7D,
    EVENT_FLUSH_TASKS                   = 0x7F,
    EVENT_CLIMB_LADDER_ON_ROUTE         = 0x80,
    EVENT_CLIMB_NAVMESH_ON_ROUTE        = 0x81,
    EVENT_SWITCH_2_NM                   = 0x82,
    EVENT_SHOCKING                      = 0x84,
    EVENT_RAN_OVER_PED                  = 0x86,
    EVENT_LEADER_HOLSTERED_WEAPON       = 0x87,
    EVENT_LEADER_UNHOLSTERED_WEAPON     = 0x88,
    EVENT_LEADER_ENTERED_COVER          = 0x89,
    EVENT_LEADER_LEFT_COVER             = 0x8A,
    EVENT_IMMINENT_DANGER               = 0x8B,
    EVENT_MUST_LEAVE_BOAT               = 0x8C,
};

// Complete IDA VTable address constants (base 0x00400000)
namespace EventVTables {
    constexpr uintptr_t CEvent                              = 0x00D70E1C;
    constexpr uintptr_t CEventEditableResponse              = 0x00D70E84;
    constexpr uintptr_t CEventFactory                       = 0x00D70E10;
    constexpr uintptr_t CEventFactoryNY                     = 0x00E9ED04;
    constexpr uintptr_t CEventHandler                       = 0x00D8D214;
    constexpr uintptr_t CEventHandlerNY                     = 0x00E9F274;
    constexpr uintptr_t CEventScanner                       = 0x00D8B7B8;
    constexpr uintptr_t CEventScannerNY                     = 0x00E9F3C8;
    constexpr uintptr_t CEventGroup                         = 0x00D90084;
    constexpr uintptr_t CEventGlobalGroup                   = 0x00D9008C;

    constexpr uintptr_t CEventMeleeAction                   = 0x00D70EE4;
    constexpr uintptr_t CEventGunShot                       = 0x00D70F44;
    constexpr uintptr_t CEventShocking                      = 0x00D70FA4;
    constexpr uintptr_t CEventRanOverPed                    = 0x00D70FFC;
    constexpr uintptr_t CEventVehicleCollision              = 0x00D71054;
    constexpr uintptr_t CEventPedCollisionWithPed           = 0x00D710AC;
    constexpr uintptr_t CEventObjectCollision               = 0x00D71104;
    constexpr uintptr_t CEventBuildingCollision             = 0x00D7115C;
    constexpr uintptr_t CEventDraggedOutCar                 = 0x00D711B4;
    constexpr uintptr_t CEventPotentialGetRunOver           = 0x00D71214;
    constexpr uintptr_t CEventPotentialWalkIntoVehicle      = 0x00D71274;
    constexpr uintptr_t CEventPotentialBeWalkedInto         = 0x00D712D4;
    constexpr uintptr_t CEventPedEnteredMyVehicle           = 0x00D7132C;
    constexpr uintptr_t CEventRevived                       = 0x00D7138C;
    constexpr uintptr_t CEventPedToChase                    = 0x00D713E4;
    constexpr uintptr_t CEventPedToFlee                     = 0x00D7143C;
    constexpr uintptr_t CEventAttractor                     = 0x00D71494;
    constexpr uintptr_t CEventVehicleToSteal                = 0x00D714F4;
    constexpr uintptr_t CEventAcquaintancePed               = 0x00D7154C;
    constexpr uintptr_t CEventGunAimedAt                    = 0x00D715AC;
    constexpr uintptr_t CEventScriptCommand                 = 0x00D7160C;
    constexpr uintptr_t CEventGivePedTask                   = 0x00D7166C;
    constexpr uintptr_t CEventInAir                         = 0x00D716CC;
    constexpr uintptr_t CEventMustLeaveBoat                 = 0x00D71724;
    constexpr uintptr_t CEventVehicleOnFire                 = 0x00D7177C;
    constexpr uintptr_t CEventInWater                       = 0x00D717DC;
    constexpr uintptr_t CEventStuckInAir                    = 0x00D71834;
    constexpr uintptr_t CEventCopCarBeingStolen             = 0x00D7188C;
    constexpr uintptr_t CEventCarUndriveable                = 0x00D71944;
    constexpr uintptr_t CEventPotentialWalkIntoFire         = 0x00D7199C;
    constexpr uintptr_t CEventFireNearby                    = 0x00D719FC;
    constexpr uintptr_t CEventGunShotWhizzedBy              = 0x00D71A5C;
    constexpr uintptr_t CEventGunShotBulletImpact           = 0x00D71ABC;
    constexpr uintptr_t CEventCommunicateEvent              = 0x00D71B1C;
    constexpr uintptr_t CEventSeenPanickedPed               = 0x00D71B74;
    constexpr uintptr_t CEventPlayerLockOnTarget            = 0x00D71BD4;
    constexpr uintptr_t CEventPedOnCarRoof                  = 0x00D71C2C;
    constexpr uintptr_t CEventStaticCountReachedMax         = 0x00D71C84;
    constexpr uintptr_t CEventClimbLadderOnRoute            = 0x00D71CDC;
    constexpr uintptr_t CEventClimbNavMeshOnRoute           = 0x00D71D34;
    constexpr uintptr_t CEventSwitch2NM                     = 0x00D71D8C;

    constexpr uintptr_t CEventNewTask                       = 0x00D68374;
    constexpr uintptr_t CEventAcquaintancePedHate           = 0x00D696A4;
    constexpr uintptr_t CEventShoutTargetPosition           = 0x00D6EE64;
    constexpr uintptr_t CEventImminentDanger                = 0x00D7960C;
    constexpr uintptr_t CEventOnFire                        = 0x00D79664;
    constexpr uintptr_t CEventSoundDynamic                  = 0x00D7BE64;
    constexpr uintptr_t CEventAcquaintancePedWanted         = 0x00D7CA74;
    constexpr uintptr_t CEventAcquaintancePedDislike        = 0x00D8087C;
    constexpr uintptr_t CEventFlushTasks                    = 0x00D83874;
    constexpr uintptr_t CEventPedCollisionWithPlayer        = 0x00D8B234;
    constexpr uintptr_t CEventPlayerCollisionWithPed        = 0x00D8B28C;
    constexpr uintptr_t CEventScriptedAttractor             = 0x00D8B2E4;
    constexpr uintptr_t CEventAcquaintancePedRespect        = 0x00D8B344;
    constexpr uintptr_t CEventAcquaintancePedLike           = 0x00D8B3A4;
    constexpr uintptr_t CEventAcquaintancePedHateBadlyLit   = 0x00D8B404;
    constexpr uintptr_t CEventSeenCop                       = 0x00D8B464;
    constexpr uintptr_t CEventHealthLow                     = 0x00D8B4C4;
    constexpr uintptr_t CEventHealthReallyLow               = 0x00D8B524;
    constexpr uintptr_t CEventLeaderEnteredCarAsDriver      = 0x00D8B584;
    constexpr uintptr_t CEventLeaderExitedCarAsDriver       = 0x00D8B5DC;
    constexpr uintptr_t CEventLeaderHolsteredWeapon         = 0x00D8B634;
    constexpr uintptr_t CEventLeaderUnholsteredWeapon       = 0x00D8B68C;
    constexpr uintptr_t CEventLeaderEnteredCover            = 0x00D8B6E4;
    constexpr uintptr_t CEventLeaderLeftCover               = 0x00D8B73C;
    constexpr uintptr_t CEventCallForCover                  = 0x00D8DEF4;
    constexpr uintptr_t CEventDamage                        = 0x00D92E94;
    constexpr uintptr_t CEventDeath                         = 0x00D92EF4;
    constexpr uintptr_t CEventDeadPed                       = 0x00D92F4C;
    constexpr uintptr_t CEventInjuredCryForHelp             = 0x00D93494;
}

// Runtime-resolved external symbols (populated once from binary rel32 callsites before hooks)
struct EventResolvedSymbols {
    bool initialized;
    uintptr_t Entity_RegisterReference;
    uintptr_t Entity_CleanUpOldReference;
    uintptr_t PlayerInfo_FindPlayerPed;
    uintptr_t PlayerInfo_FindPlayerPedFast;
    uintptr_t PedIntel_IsFriendlyWithPed;
    uintptr_t PedIntel_SetSub25CTarget;
    uintptr_t PedIntel_IsPedThreatening;
    uintptr_t PedIntel_IsTargetInViewCone;
    uintptr_t PedIntel_GetEvent2DEOrVehicle;
    uintptr_t PedIntel_GetTask433;
    uintptr_t PedIntel_GetTask431;
    uintptr_t PedIntel_GetPrimaryTaskIf1016;
    uintptr_t PedIntel_FindTaskInAllSlots;
    uintptr_t PedIntel_AdjustSub2C8;
    uintptr_t PedIntel_HasAnyCombatTask;
    uintptr_t PedIntel_ProcessCombatTask;
    uintptr_t PedIntel_ComputeUnk9C2330;
    uintptr_t PedIntel_SetUnkF0F1;
    uintptr_t PedIntelSub10_IsPointInside;
    uintptr_t PedData_ArePedsInSameGroup;
    uintptr_t PedData_GetEntry3C;
    uintptr_t PedData_IsEntry3C;
    uintptr_t PedDataSub8_HasMember;
    uintptr_t Ped_CallUnkA66ED0;
    uintptr_t Ped_IsSpecialPedType;
    uintptr_t Ped_GetPedIntelligenceUnk08;
    uintptr_t Ped_GetIntelligenceUnk3C;
    uintptr_t Ped_SetRagdollUnkB90;
    uintptr_t Ped_IsPerformingUnkAction;
    uintptr_t Ped_GetBonePosition;
    uintptr_t Ped_GetUnkE10;
    uintptr_t Ped_SetUnkE10;
    uintptr_t PedAudio_PlayBodyCollisionSounds;
    uintptr_t PedAudio_AudSpeechObj2_Ctor;
    uintptr_t Vehicle_GetPassenger;
    uintptr_t Vehicle_IsPedDriver;
    uintptr_t Vehicle_IsPedPassenger;
    uintptr_t Wanted_GetWantedLevel;
    uintptr_t General_GetRandomFloat;
    uintptr_t General_GetRandomInt;
    uintptr_t General_Sqrt;
    uintptr_t PedDamageResponse_VTable;
    void*     RTTI_CTaskSimpleNM;
    void*     RTTI_CTask;
    const float* Float_String2;
};

extern EventResolvedSymbols g_EvSym;
void ResolveEventSymbols();

// -----------------------------------------------------------------------------
// Factory & Base Classes
// -----------------------------------------------------------------------------

struct CEventFactory {
    void* m_vftable;

    CEventFactory* Ctor();
    void           Dtor();
    CEventFactory* ScalarDeletingDtor(uint8_t flags);
};
VALIDATE_SIZE(CEventFactory, 0x04);

struct CEventFactoryNY : public CEventFactory {
    CEventFactoryNY* ScalarDeletingDtor(uint8_t flags);
};
VALIDATE_SIZE(CEventFactoryNY, 0x04);

struct CEvent {
    void*    m_vftable;     // +0x00
    int32_t  m_nTimeActive; // +0x04
    uint8_t  m_bPersist;    // +0x08
    uint8_t  m_pad09[3];    // +0x09

    CEvent* Ctor();
    void    Dtor();
    CEvent* ScalarDeletingDtor(uint8_t flags);

    // Virtual slot dispatch helpers
    void*   VCallDelete(uint8_t flags);
    int32_t VGetEventType();
    int32_t VGetEventPriority();
    int32_t VGetLifeTime();
    CEvent* VClone();
    bool    VIsReadyForResponse(CPed* ped);
    bool    VIsUrgent();
    bool    VAffectsPed(CPed* ped);
    CPed*   VGetSourcePedIfPlayer();
    void    VReportCriminalEvent(CPed* ped);
    bool    VHasEditableResponse();
    CEntity* VGetSourceEntity();
    bool    VCanBeCombinedWith(CEvent* other);
    bool    VIsValid(CPed* ped);
    bool    VIsMovementEvent();

    // Base virtual implementations
    bool IsValid_Base(CPed* ped);            // 0x009164F0 vt[17]
    bool TakesPriorityOver_Base(CEvent* o);  // 0x00496AD0 vt[20]
};
VALIDATE_SIZE(CEvent, 0x0C);
VALIDATE_OFFSET(CEvent, m_nTimeActive, 0x04);
VALIDATE_OFFSET(CEvent, m_bPersist, 0x08);

struct CEventEditableResponse : public CEvent {
    uint8_t m_bAddToEventGroup;    // +0x0C
    uint8_t m_pad0D[3];            // +0x0D
    int32_t m_nTaskID;             // +0x10
    int32_t m_nEventResponseIndex; // +0x14

    CEventEditableResponse* Ctor();
    void                    Dtor();
    CEventEditableResponse* ScalarDeletingDtor(uint8_t flags);
    CEvent*                 Clone_Editable(); // 0x0045A950 vt[4]
};
VALIDATE_SIZE(CEventEditableResponse, 0x18);
VALIDATE_OFFSET(CEventEditableResponse, m_bAddToEventGroup, 0x0C);
VALIDATE_OFFSET(CEventEditableResponse, m_nTaskID, 0x10);
VALIDATE_OFFSET(CEventEditableResponse, m_nEventResponseIndex, 0x14);

// -----------------------------------------------------------------------------
// Cluster A Core Events (0x00916C50..0x0091D0B0)
// -----------------------------------------------------------------------------

struct CEventMeleeAction : public CEventEditableResponse {
    CEntity* m_pAttacker; // +0x18
    CEntity* m_pTarget;   // +0x1C
    uint8_t  m_bSilent;   // +0x20
    uint8_t  m_pad21[3];  // +0x21

    CEventMeleeAction* Ctor(CEntity* attacker, CEntity* target, uint8_t bSilent);
    void               Dtor();
    CEventMeleeAction* ScalarDeletingDtor(uint8_t flags);
    float              GetLocalSoundLevel();
    bool               AffectsPed(CPed* ped);
    CPed*              GetSourcePedIfPlayer();
    bool               TakesPriorityOver(CEvent* other);
    CEvent*            CloneEditable();
};
VALIDATE_SIZE(CEventMeleeAction, 0x24);
VALIDATE_OFFSET(CEventMeleeAction, m_pAttacker, 0x18);
VALIDATE_OFFSET(CEventMeleeAction, m_pTarget, 0x1C);
VALIDATE_OFFSET(CEventMeleeAction, m_bSilent, 0x20);

struct CEventGunShot : public CEventEditableResponse {
    CEntity*    m_pFiringEntity;    // +0x18
    uint32_t    m_pad1C;            // +0x1C
    EvVec4Field m_vStartPos;        // +0x20
    EvVec4Field m_vEndPos;          // +0x30
    uint8_t     m_bSilent;          // +0x40
    uint8_t     m_bNeedsDelayInit;  // +0x41
    uint8_t     m_bReady;           // +0x42
    uint8_t     m_bDelayExpired;    // +0x43
    float       m_fDelayTimer;      // +0x44
    int32_t     m_nWeaponType;      // +0x48
    uint32_t    m_pad4C;            // +0x4C

    CEventGunShot* Ctor(CEntity* firingEntity, const EvVec4* startPos, const EvVec4* endPos, uint8_t bSilent, int32_t weaponType);
    void           Dtor();
    CEventGunShot* ScalarDeletingDtor(uint8_t flags);
    bool           IsReadyForResponse(CPed* ped);
    bool           AffectsPed(CPed* ped);
    bool           CanBeCombinedWith(CEvent* other);
    float          GetLocalSoundLevel();
    bool           IsValid(CPed* ped);
    bool           TakesPriorityOver(CEvent* other);
    CEvent*        CloneEditable();
};
VALIDATE_SIZE(CEventGunShot, 0x50);
VALIDATE_OFFSET(CEventGunShot, m_pFiringEntity, 0x18);
VALIDATE_OFFSET(CEventGunShot, m_vStartPos, 0x20);
VALIDATE_OFFSET(CEventGunShot, m_vEndPos, 0x30);
VALIDATE_OFFSET(CEventGunShot, m_bSilent, 0x40);
VALIDATE_OFFSET(CEventGunShot, m_fDelayTimer, 0x44);
VALIDATE_OFFSET(CEventGunShot, m_nWeaponType, 0x48);

struct CEventGunShotWhizzedBy : public CEventGunShot {
    CEventGunShotWhizzedBy* Ctor(CEntity* firingEntity, const EvVec4* startPos, const EvVec4* endPos, uint8_t bSilent, int32_t weaponType);
    void                    Dtor();
    CEventGunShotWhizzedBy* ScalarDeletingDtor(uint8_t flags);
    int32_t                 GetEventType();
    bool                    AffectsPed(CPed* ped);
    bool                    CanBeCombinedWith(CEvent* other);
    CEvent*                 CloneEditable();
};
VALIDATE_SIZE(CEventGunShotWhizzedBy, 0x50);

struct CEventGunShotBulletImpact : public CEventGunShotWhizzedBy {
    CEventGunShotBulletImpact* Ctor(CEntity* firingEntity, const EvVec4* startPos, const EvVec4* endPos, uint8_t bSilent, int32_t weaponType);
    void                       Dtor();
    CEventGunShotBulletImpact* ScalarDeletingDtor(uint8_t flags);
    bool                       AffectsPed(CPed* ped);
    CEvent*                    CloneEditable();
};
VALIDATE_SIZE(CEventGunShotBulletImpact, 0x50);

struct CEventShocking : public CEvent {
    uint8_t  m_bFlag;             // +0x0C
    uint8_t  m_pad0D[3];          // +0x0D
    uint8_t  m_shockingSub10[16]; // +0x10..+0x1F
    float    m_vPos[3];           // +0x20..+0x2B
    uint8_t  m_shockingSub2C[10]; // +0x2C..+0x35
    uint8_t  m_bHasEntity;        // +0x36
    uint8_t  m_pad37;             // +0x37
    CEntity* m_pShockingEntity;   // +0x38
    uint32_t m_pad3C;             // +0x3C

    CEventShocking* Ctor(const void* srcShockingData, uint8_t bFlag);
    void            Dtor();
    CEventShocking* ScalarDeletingDtor(uint8_t flags);
    CEvent*         Clone();
    bool            AffectsPed(CPed* ped);
    bool            TakesPriorityOver(CEvent* other);
};
VALIDATE_SIZE(CEventShocking, 0x40);
VALIDATE_OFFSET(CEventShocking, m_bFlag, 0x0C);
VALIDATE_OFFSET(CEventShocking, m_vPos, 0x20);
VALIDATE_OFFSET(CEventShocking, m_bHasEntity, 0x36);
VALIDATE_OFFSET(CEventShocking, m_pShockingEntity, 0x38);

struct CEventRanOverPed : public CEvent {
    CEntity* m_pVehicle;  // +0x0C
    CEntity* m_pPed;      // +0x10
    int32_t  m_nPriority; // +0x14
    float    m_fDamage;   // +0x18

    CEventRanOverPed* Ctor(CEntity* vehicle, CEntity* ped, float fDamage);
    void              Dtor();
    CEventRanOverPed* ScalarDeletingDtor(uint8_t flags);
    int32_t           GetEventType();
    CEvent*           Clone();
    bool              AffectsPed(CPed* ped);
};
VALIDATE_SIZE(CEventRanOverPed, 0x1C);
VALIDATE_OFFSET(CEventRanOverPed, m_pVehicle, 0x0C);
VALIDATE_OFFSET(CEventRanOverPed, m_pPed, 0x10);
VALIDATE_OFFSET(CEventRanOverPed, m_nPriority, 0x14);
VALIDATE_OFFSET(CEventRanOverPed, m_fDamage, 0x18);

struct CEventVehicleCollision : public CEvent {
    int16_t     m_nPieceType;         // +0x0C
    int16_t     m_nCollisionType;     // +0x0E
    float       m_fDamageIntensity;   // +0x10
    CEntity*    m_pVehicle;           // +0x14
    uint32_t    m_pad18[2];           // +0x18
    EvVec4Field m_vImpactNormal;      // +0x20
    EvVec4Field m_vImpactPos;         // +0x30
    int8_t      m_nMoveState;         // +0x40
    uint8_t     m_bEvadeFlag41;       // +0x41
    uint8_t     m_bIgnoreNormalCheck; // +0x42
    uint8_t     m_pad43[13];          // +0x43

    CEventVehicleCollision* Ctor(CEntity* vehicle, const EvVec4* impactNormal, const EvVec4* impactPos,
                                 float damageIntensity, int16_t pieceType, int8_t moveState, int16_t collisionType);
    void                    Dtor();
    CEventVehicleCollision* ScalarDeletingDtor(uint8_t flags);
    int32_t                 GetEventType();
    CEvent*                 Clone();
    bool                    AffectsPed(CPed* ped);
    bool                    TakesPriorityOver(CEvent* other);
};
VALIDATE_SIZE(CEventVehicleCollision, 0x50);
VALIDATE_OFFSET(CEventVehicleCollision, m_nPieceType, 0x0C);
VALIDATE_OFFSET(CEventVehicleCollision, m_nCollisionType, 0x0E);
VALIDATE_OFFSET(CEventVehicleCollision, m_fDamageIntensity, 0x10);
VALIDATE_OFFSET(CEventVehicleCollision, m_pVehicle, 0x14);
VALIDATE_OFFSET(CEventVehicleCollision, m_vImpactNormal, 0x20);
VALIDATE_OFFSET(CEventVehicleCollision, m_vImpactPos, 0x30);
VALIDATE_OFFSET(CEventVehicleCollision, m_nMoveState, 0x40);
VALIDATE_OFFSET(CEventVehicleCollision, m_bIgnoreNormalCheck, 0x42);

struct CEventPedCollisionWithPed : public CEvent {
    int16_t     m_nPieceType;       // +0x0C
    int16_t     m_pad0E;            // +0x0E
    float       m_fDamageIntensity; // +0x10
    CEntity*    m_pOtherPed;        // +0x14
    uint32_t    m_pad18[2];         // +0x18
    EvVec4Field m_vCollisionNormal; // +0x20
    EvVec4Field m_vCollisionPos;    // +0x30
    int16_t     m_nMoveState;       // +0x40
    int16_t     m_nOtherMoveState;  // +0x42
    uint32_t    m_pad44[3];         // +0x44

    CEventPedCollisionWithPed* Ctor(int16_t pieceType, float damageIntensity, CEntity* otherPed,
                                    const EvVec4* collisionNormal, const EvVec4* collisionPos,
                                    int16_t moveState, int16_t otherMoveState);
    void                       Dtor();
    CEventPedCollisionWithPed* ScalarDeletingDtor(uint8_t flags);
    CEvent*                    Clone();
    bool                       AffectsPed(CPed* ped);
    bool                       AffectsPedCore(CPed* ped); // 0x00784530 vt[9]
    bool                       TakesPriorityOver(CEvent* other);
};
VALIDATE_SIZE(CEventPedCollisionWithPed, 0x50);
VALIDATE_OFFSET(CEventPedCollisionWithPed, m_nPieceType, 0x0C);
VALIDATE_OFFSET(CEventPedCollisionWithPed, m_fDamageIntensity, 0x10);
VALIDATE_OFFSET(CEventPedCollisionWithPed, m_pOtherPed, 0x14);
VALIDATE_OFFSET(CEventPedCollisionWithPed, m_vCollisionNormal, 0x20);
VALIDATE_OFFSET(CEventPedCollisionWithPed, m_vCollisionPos, 0x30);
VALIDATE_OFFSET(CEventPedCollisionWithPed, m_nMoveState, 0x40);
VALIDATE_OFFSET(CEventPedCollisionWithPed, m_nOtherMoveState, 0x42);

struct CEventPedCollisionWithPlayer : public CEventPedCollisionWithPed {
    CEventPedCollisionWithPlayer* Ctor(int16_t pieceType, float damageIntensity, CEntity* otherPed,
                                       const EvVec4* collisionNormal, const EvVec4* collisionPos,
                                       int16_t moveState, int16_t otherMoveState);
    CEventPedCollisionWithPlayer* ScalarDeletingDtor(uint8_t flags);
    CEvent*                       Clone();
};
VALIDATE_SIZE(CEventPedCollisionWithPlayer, 0x50);

struct CEventPlayerCollisionWithPed : public CEventPedCollisionWithPed {
    CEventPlayerCollisionWithPed* Ctor(int16_t pieceType, float damageIntensity, CEntity* otherPed,
                                       const EvVec4* collisionNormal, const EvVec4* collisionPos,
                                       int16_t moveState, int16_t otherMoveState);
    CEventPlayerCollisionWithPed* ScalarDeletingDtor(uint8_t flags);
    CEvent*                       Clone();
};
VALIDATE_SIZE(CEventPlayerCollisionWithPed, 0x50);

struct CEventObjectCollision : public CEvent {
    float       m_fDamageIntensity; // +0x0C
    int16_t     m_nPieceType;       // +0x10
    int16_t     m_nMoveState;       // +0x12
    CEntity*    m_pObject;          // +0x14
    uint32_t    m_pad18[2];         // +0x18
    EvVec4Field m_vImpactNormal;    // +0x20
    EvVec4Field m_vImpactPos;       // +0x30
    uint8_t     m_bPushObject;      // +0x40
    uint8_t     m_pad41[15];        // +0x41

    CEventObjectCollision* Ctor(int16_t pieceType, float damageIntensity, CEntity* obj,
                                const EvVec4* impactNormal, const EvVec4* impactPos, int16_t moveState);
    void                   Dtor();
    CEventObjectCollision* ScalarDeletingDtor(uint8_t flags);
    CEvent*                Clone();
    bool                   AffectsPed(CPed* ped);
};
VALIDATE_SIZE(CEventObjectCollision, 0x50);
VALIDATE_OFFSET(CEventObjectCollision, m_fDamageIntensity, 0x0C);
VALIDATE_OFFSET(CEventObjectCollision, m_nPieceType, 0x10);
VALIDATE_OFFSET(CEventObjectCollision, m_nMoveState, 0x12);
VALIDATE_OFFSET(CEventObjectCollision, m_pObject, 0x14);
VALIDATE_OFFSET(CEventObjectCollision, m_vImpactNormal, 0x20);
VALIDATE_OFFSET(CEventObjectCollision, m_vImpactPos, 0x30);
VALIDATE_OFFSET(CEventObjectCollision, m_bPushObject, 0x40);

struct CEventBuildingCollision : public CEvent {
    int16_t     m_nPieceType;       // +0x0C
    int16_t     m_nMoveState;       // +0x0E
    float       m_fDamageIntensity; // +0x10
    uint32_t    m_pad14[3];         // +0x14
    EvVec4Field m_vImpactNormal;    // +0x20
    EvVec4Field m_vImpactPos;       // +0x30

    CEventBuildingCollision* Ctor(int16_t pieceType, float damageIntensity, const EvVec4* impactNormal,
                                  const EvVec4* impactPos, int16_t moveState);
    void                     Dtor();
    CEventBuildingCollision* ScalarDeletingDtor(uint8_t flags);
    CEvent*                  Clone();
    bool                     AffectsPed(CPed* ped);
    bool                     TakesPriorityOver(CEvent* other);
};
VALIDATE_SIZE(CEventBuildingCollision, 0x40);
VALIDATE_OFFSET(CEventBuildingCollision, m_nPieceType, 0x0C);
VALIDATE_OFFSET(CEventBuildingCollision, m_nMoveState, 0x0E);
VALIDATE_OFFSET(CEventBuildingCollision, m_fDamageIntensity, 0x10);
VALIDATE_OFFSET(CEventBuildingCollision, m_vImpactNormal, 0x20);
VALIDATE_OFFSET(CEventBuildingCollision, m_vImpactPos, 0x30);

struct CEventDraggedOutCar : public CEventEditableResponse {
    CEntity* m_pCarJacker;    // +0x18
    CEntity* m_pVehicle;      // +0x1C
    uint8_t  m_bIsDriverSeat; // +0x20
    uint8_t  m_bFlag21;       // +0x21
    uint8_t  m_pad22[2];      // +0x22

    CEventDraggedOutCar* Ctor(CEntity* vehicle, CEntity* carJacker, uint8_t bIsDriverSeat, uint8_t bFlag21);
    void                 Dtor();
    CEventDraggedOutCar* ScalarDeletingDtor(uint8_t flags);
    bool                 AffectsPed(CPed* ped);
    float                GetLocalSoundLevel();
    CEvent*              CloneEditable();
};
VALIDATE_SIZE(CEventDraggedOutCar, 0x24);
VALIDATE_OFFSET(CEventDraggedOutCar, m_pCarJacker, 0x18);
VALIDATE_OFFSET(CEventDraggedOutCar, m_pVehicle, 0x1C);
VALIDATE_OFFSET(CEventDraggedOutCar, m_bIsDriverSeat, 0x20);
VALIDATE_OFFSET(CEventDraggedOutCar, m_bFlag21, 0x21);

struct CEventPotentialGetRunOver : public CEventEditableResponse {
    CEntity* m_pVehicle; // +0x18

    CEventPotentialGetRunOver* Ctor(CEntity* vehicle);
    void                       Dtor();
    CEventPotentialGetRunOver* ScalarDeletingDtor(uint8_t flags);
    int32_t                    GetEventPriority();
    bool                       AffectsPed(CPed* ped);
    CEntity*                   GetSourceEntity();
    CEvent*                    CloneEditable();
};
VALIDATE_SIZE(CEventPotentialGetRunOver, 0x1C);
VALIDATE_OFFSET(CEventPotentialGetRunOver, m_pVehicle, 0x18);

struct CEventPotentialWalkIntoVehicle : public CEventEditableResponse {
    CEntity* m_pVehicle;   // +0x18
    int32_t  m_nMoveState; // +0x1C

    CEventPotentialWalkIntoVehicle* Ctor(CEntity* vehicle, int32_t moveState);
    void                            Dtor();
    CEventPotentialWalkIntoVehicle* ScalarDeletingDtor(uint8_t flags);
    int32_t                         GetEventType();
    bool                            AffectsPed(CPed* ped);
    CEvent*                         CloneEditable();
};
VALIDATE_SIZE(CEventPotentialWalkIntoVehicle, 0x20);
VALIDATE_OFFSET(CEventPotentialWalkIntoVehicle, m_pVehicle, 0x18);
VALIDATE_OFFSET(CEventPotentialWalkIntoVehicle, m_nMoveState, 0x1C);

struct CEventPotentialBeWalkedInto : public CEvent {
    uint32_t    m_pad0C;      // +0x0C
    EvVec4Field m_vDirection; // +0x10
    CEntity*    m_pPed;       // +0x20
    int32_t     m_nMoveState; // +0x24
    uint32_t    m_pad28[2];   // +0x28

    CEventPotentialBeWalkedInto* Ctor(CEntity* ped, const EvVec4* dir, int32_t moveState);
    void                         Dtor();
    CEventPotentialBeWalkedInto* ScalarDeletingDtor(uint8_t flags);
    CEvent*                      Clone();
    bool                         AffectsPed(CPed* ped);
    CEntity*                     GetSourceEntity() const { return m_pPed; }
};
VALIDATE_SIZE(CEventPotentialBeWalkedInto, 0x30);
VALIDATE_OFFSET(CEventPotentialBeWalkedInto, m_vDirection, 0x10);
VALIDATE_OFFSET(CEventPotentialBeWalkedInto, m_pPed, 0x20);
VALIDATE_OFFSET(CEventPotentialBeWalkedInto, m_nMoveState, 0x24);

struct CEventPedEnteredMyVehicle : public CEventEditableResponse {
    CEntity* m_pPed;        // +0x18
    CEntity* m_pVehicle;    // +0x1C
    int32_t  m_nTargetDoor; // +0x20

    CEventPedEnteredMyVehicle* Ctor(CEntity* ped, CEntity* vehicle, int32_t targetDoor);
    void                       Dtor();
    CEventPedEnteredMyVehicle* ScalarDeletingDtor(uint8_t flags);
    int32_t                    GetEventPriority();
    bool                       AffectsPed(CPed* ped);
    CEvent*                    CloneEditable();
};
VALIDATE_SIZE(CEventPedEnteredMyVehicle, 0x24);
VALIDATE_OFFSET(CEventPedEnteredMyVehicle, m_pPed, 0x18);
VALIDATE_OFFSET(CEventPedEnteredMyVehicle, m_pVehicle, 0x1C);
VALIDATE_OFFSET(CEventPedEnteredMyVehicle, m_nTargetDoor, 0x20);

struct CEventRevived : public CEvent {
    CEntity* m_pReviver;     // +0x0C
    CEntity* m_pVehicle;     // +0x10
    uint8_t  m_bLowPriority; // +0x14
    uint8_t  m_pad15[3];     // +0x15

    CEventRevived* Ctor(CEntity* reviver, CEntity* vehicle, uint8_t bLowPriority);
    void           Dtor();
    CEventRevived* ScalarDeletingDtor(uint8_t flags);
    int32_t        GetEventPriority();
    CEvent*        Clone();
    bool           AffectsPed(CPed* ped);
};
VALIDATE_SIZE(CEventRevived, 0x18);
VALIDATE_OFFSET(CEventRevived, m_pReviver, 0x0C);
VALIDATE_OFFSET(CEventRevived, m_pVehicle, 0x10);
VALIDATE_OFFSET(CEventRevived, m_bLowPriority, 0x14);

struct CEventPedToChase : public CEvent {
    CEntity* m_pPed; // +0x0C

    CEventPedToChase* Ctor(CEntity* ped);
    void              Dtor();
    CEventPedToChase* ScalarDeletingDtor(uint8_t flags);
    int32_t           GetEventType();
    int32_t           GetEventPriority();
    CEvent*           Clone();
    bool              AffectsPed(CPed* ped);
};
VALIDATE_SIZE(CEventPedToChase, 0x10);
VALIDATE_OFFSET(CEventPedToChase, m_pPed, 0x0C);

struct CEventPedToFlee : public CEvent {
    CEntity* m_pPed; // +0x0C

    CEventPedToFlee* Ctor(CEntity* ped);
    void             Dtor();
    CEventPedToFlee* ScalarDeletingDtor(uint8_t flags);
    CEvent*          Clone();
};
VALIDATE_SIZE(CEventPedToFlee, 0x10);
VALIDATE_OFFSET(CEventPedToFlee, m_pPed, 0x0C);

struct CEventAttractor : public CEventEditableResponse {
    void*    m_p2dEffect; // +0x18
    CEntity* m_pEntity;   // +0x1C
    uint8_t  m_bInstant;  // +0x20
    uint8_t  m_pad21[3];  // +0x21

    CEventAttractor* Ctor(void* effect, CEntity* entity, uint8_t bInstant);
    void             Dtor();
    CEventAttractor* ScalarDeletingDtor(uint8_t flags);
    bool             AffectsPed(CPed* ped);
    CEvent*          CloneEditable();
};
VALIDATE_SIZE(CEventAttractor, 0x24);
VALIDATE_OFFSET(CEventAttractor, m_p2dEffect, 0x18);
VALIDATE_OFFSET(CEventAttractor, m_pEntity, 0x1C);
VALIDATE_OFFSET(CEventAttractor, m_bInstant, 0x20);

struct CEventScriptedAttractor : public CEventAttractor {
    CEventScriptedAttractor* Ctor(void* effect, CEntity* entity);
    CEventScriptedAttractor* ScalarDeletingDtor(uint8_t flags);
    CEvent*                  CloneEditable();
};
VALIDATE_SIZE(CEventScriptedAttractor, 0x24);

struct CEventVehicleToSteal : public CEvent {
    CEntity* m_pVehicle; // +0x0C

    CEventVehicleToSteal* Ctor(CEntity* vehicle);
    void                  Dtor();
    CEventVehicleToSteal* ScalarDeletingDtor(uint8_t flags);
    CEvent*               Clone();
    bool                  AffectsPed(CPed* ped);
};
VALIDATE_SIZE(CEventVehicleToSteal, 0x10);
VALIDATE_OFFSET(CEventVehicleToSteal, m_pVehicle, 0x0C);

struct CEventAcquaintancePed : public CEventEditableResponse {
    CEntity* m_pPed; // +0x18

    CEventAcquaintancePed* Ctor(CEntity* ped);
    void                   Dtor();
    CEventAcquaintancePed* ScalarDeletingDtor(uint8_t flags);
    bool                   AffectsPed(CPed* ped);
    CEntity*               GetSourceEntity() const { return m_pPed; }
    bool                   TakesPriorityOver(CEvent* other);
};
VALIDATE_SIZE(CEventAcquaintancePed, 0x1C);
VALIDATE_OFFSET(CEventAcquaintancePed, m_pPed, 0x18);

struct CEventAcquaintancePedHate : public CEventAcquaintancePed {
    CEventAcquaintancePedHate* Ctor(CEntity* ped);
    CEventAcquaintancePedHate* ScalarDeletingDtor(uint8_t flags);
    int32_t                    GetEventType();
    int32_t                    GetEventPriority();
    bool                       AffectsPed(CPed* ped);
    CEvent*                    CloneEditable();
};
VALIDATE_SIZE(CEventAcquaintancePedHate, 0x1C);

struct CEventAcquaintancePedDislike : public CEventAcquaintancePed {
    CEventAcquaintancePedDislike* Ctor(CEntity* ped);
    CEventAcquaintancePedDislike* ScalarDeletingDtor(uint8_t flags);
    bool                          AffectsPed(CPed* ped);
    CEvent*                       CloneEditable();
};
VALIDATE_SIZE(CEventAcquaintancePedDislike, 0x1C);

struct CEventAcquaintancePedLike : public CEventAcquaintancePed {
    CEventAcquaintancePedLike* ScalarDeletingDtor(uint8_t flags);
    CEvent*                    CloneEditable();
};
VALIDATE_SIZE(CEventAcquaintancePedLike, 0x1C);

struct CEventAcquaintancePedRespect : public CEventAcquaintancePed {
    CEventAcquaintancePedRespect* ScalarDeletingDtor(uint8_t flags);
    CEvent*                       CloneEditable();
};
VALIDATE_SIZE(CEventAcquaintancePedRespect, 0x1C);

struct CEventAcquaintancePedWanted : public CEventAcquaintancePed {
    CEventAcquaintancePedWanted* Ctor(CEntity* ped);
    CEventAcquaintancePedWanted* ScalarDeletingDtor(uint8_t flags);
    int32_t                      GetEventType();
    bool                         AffectsPed(CPed* ped);
    CEvent*                      CloneEditable();
};
VALIDATE_SIZE(CEventAcquaintancePedWanted, 0x1C);

struct CEventAcquaintancePedHateBadlyLit : public CEventAcquaintancePed {
    uint32_t    m_nStartTime; // +0x1C
    EvVec4Field m_vPosition;  // +0x20

    CEventAcquaintancePedHateBadlyLit* Ctor(CEntity* ped, uint32_t startTime, const EvVec4* pos);
    CEventAcquaintancePedHateBadlyLit* ScalarDeletingDtor(uint8_t flags);
    bool                               AffectsPed(CPed* ped);
    CEvent*                            CloneEditable();
};
VALIDATE_SIZE(CEventAcquaintancePedHateBadlyLit, 0x30);
VALIDATE_OFFSET(CEventAcquaintancePedHateBadlyLit, m_nStartTime, 0x1C);
VALIDATE_OFFSET(CEventAcquaintancePedHateBadlyLit, m_vPosition, 0x20);

struct CEventSeenCop : public CEventAcquaintancePed {
    CEventSeenCop* Ctor(CEntity* ped);
    CEventSeenCop* ScalarDeletingDtor(uint8_t flags);
    bool           AffectsPed(CPed* ped);
    CEvent*        CloneEditable();
};
VALIDATE_SIZE(CEventSeenCop, 0x1C);

struct CEventGunAimedAt : public CEventEditableResponse {
    CEntity* m_pPed; // +0x18

    CEventGunAimedAt* Ctor(CEntity* ped);
    void              Dtor();
    CEventGunAimedAt* ScalarDeletingDtor(uint8_t flags);
    int32_t           GetEventType();
    bool              AffectsPed(CPed* ped);
    CPed*             GetSourcePedIfPlayer();
    bool              TakesPriorityOver(CEvent* other);
    CEvent*           CloneEditable();
};
VALIDATE_SIZE(CEventGunAimedAt, 0x1C);
VALIDATE_OFFSET(CEventGunAimedAt, m_pPed, 0x18);

struct CEventScriptCommand : public CEvent {
    int32_t m_nSlot;           // +0x0C
    CTask*  m_pTask;           // +0x10
    uint8_t m_bAffectsDeadPed; // +0x14
    uint8_t m_pad15[3];        // +0x15

    CEventScriptCommand* Ctor(int32_t slot, CTask* task, uint8_t bAffectsDeadPed);
    void                 Dtor();
    CEventScriptCommand* ScalarDeletingDtor(uint8_t flags);
    int32_t              GetEventPriority();
    CEvent*              Clone();
    bool                 AffectsPed(CPed* ped);
    bool                 IsValid(CPed* ped);
    bool                 TakesPriorityOver(CEvent* other);
    CTask*               CloneTask();
};
VALIDATE_SIZE(CEventScriptCommand, 0x18);
VALIDATE_OFFSET(CEventScriptCommand, m_nSlot, 0x0C);
VALIDATE_OFFSET(CEventScriptCommand, m_pTask, 0x10);
VALIDATE_OFFSET(CEventScriptCommand, m_bAffectsDeadPed, 0x14);

struct CEventGivePedTask : public CEvent {
    int32_t m_nSlot;           // +0x0C
    CTask*  m_pTask;           // +0x10
    uint8_t m_bAffectsDeadPed; // +0x14
    uint8_t m_pad15[3];        // +0x15

    CEventGivePedTask* Ctor(int32_t slot, CTask* task, uint8_t bAffectsDeadPed);
    void               Dtor();
    CEventGivePedTask* ScalarDeletingDtor(uint8_t flags);
    CEvent*            Clone();
    bool               AffectsPed(CPed* ped);
    bool               IsValid(CPed* ped);
};
VALIDATE_SIZE(CEventGivePedTask, 0x18);
VALIDATE_OFFSET(CEventGivePedTask, m_nSlot, 0x0C);
VALIDATE_OFFSET(CEventGivePedTask, m_pTask, 0x10);
VALIDATE_OFFSET(CEventGivePedTask, m_bAffectsDeadPed, 0x14);

struct CEventInAir : public CEvent {
    CEventInAir* Ctor();
    void         Dtor();
    CEventInAir* ScalarDeletingDtor(uint8_t flags);
    int32_t      GetEventPriority();
    CEvent*      Clone();
    bool         AffectsPed(CPed* ped);
};
VALIDATE_SIZE(CEventInAir, 0x0C);

struct CEventMustLeaveBoat : public CEvent {
    CEntity* m_pBoat; // +0x0C

    CEventMustLeaveBoat* Ctor(CEntity* boat);
    void                 Dtor();
    CEventMustLeaveBoat* ScalarDeletingDtor(uint8_t flags);
    int32_t              GetEventType();
    int32_t              GetEventPriority();
    CEvent*              Clone();
    bool                 AffectsPed(CPed* ped);
    bool                 IsValid(CPed* ped);
};
VALIDATE_SIZE(CEventMustLeaveBoat, 0x10);
VALIDATE_OFFSET(CEventMustLeaveBoat, m_pBoat, 0x0C);

struct CEventVehicleOnFire : public CEventEditableResponse {
    CEntity* m_pVehicle; // +0x18

    CEventVehicleOnFire* Ctor(CEntity* vehicle);
    void                 Dtor();
    CEventVehicleOnFire* ScalarDeletingDtor(uint8_t flags);
    int32_t              GetEventType();
    bool                 AffectsPed(CPed* ped);
    float                GetLocalSoundLevel();
    CEvent*              CloneEditable();
};
VALIDATE_SIZE(CEventVehicleOnFire, 0x1C);
VALIDATE_OFFSET(CEventVehicleOnFire, m_pVehicle, 0x18);

struct CEventInWater : public CEvent {
    float m_fWaterDepth; // +0x0C

    CEventInWater* Ctor(float waterDepth);
    void           Dtor();
    CEventInWater* ScalarDeletingDtor(uint8_t flags);
    int32_t        GetEventPriority();
    CEvent*        Clone();
    bool           AffectsPed(CPed* ped);
    bool           TakesPriorityOver(CEvent* other);
};
VALIDATE_SIZE(CEventInWater, 0x10);
VALIDATE_OFFSET(CEventInWater, m_fWaterDepth, 0x0C);

struct CEventStuckInAir : public CEvent {
    CEntity* m_pPed; // +0x0C

    CEventStuckInAir* Ctor(CEntity* ped);
    void              Dtor();
    CEventStuckInAir* ScalarDeletingDtor(uint8_t flags);
    int32_t           GetEventPriority();
    CEvent*           Clone();
    bool              AffectsPed(CPed* ped);
    bool              TakesPriorityOver(CEvent* other);
};
VALIDATE_SIZE(CEventStuckInAir, 0x10);
VALIDATE_OFFSET(CEventStuckInAir, m_pPed, 0x0C);

struct CEventCopCarBeingStolen : public CEvent {
    CEntity* m_pThief;   // +0x0C
    CEntity* m_pVehicle; // +0x10

    CEventCopCarBeingStolen* Ctor(CEntity* thief, CEntity* vehicle);
    void                     Dtor();
    CEventCopCarBeingStolen* ScalarDeletingDtor(uint8_t flags);
    int32_t                  GetEventPriority();
    CEvent*                  Clone();
    bool                     AffectsPed(CPed* ped);
};
VALIDATE_SIZE(CEventCopCarBeingStolen, 0x14);
VALIDATE_OFFSET(CEventCopCarBeingStolen, m_pThief, 0x0C);
VALIDATE_OFFSET(CEventCopCarBeingStolen, m_pVehicle, 0x10);

struct CEventCarUndriveable : public CEvent {
    CEntity* m_pVehicle; // +0x0C

    CEventCarUndriveable* Ctor(CEntity* vehicle);
    void                  Dtor();
    CEventCarUndriveable* ScalarDeletingDtor(uint8_t flags);
    CEvent*               Clone();
    bool                  AffectsPed(CPed* ped);
};
VALIDATE_SIZE(CEventCarUndriveable, 0x10);
VALIDATE_OFFSET(CEventCarUndriveable, m_pVehicle, 0x0C);

struct CEventPotentialWalkIntoFire : public CEventEditableResponse {
    uint32_t    m_pad18[2];     // +0x18
    EvVec4Field m_vFirePos;     // +0x20
    float       m_fFireSize;    // +0x30
    float       m_fAvoidRadius; // +0x34
    int32_t     m_nMoveState;   // +0x38
    uint32_t    m_pad3C;        // +0x3C

    CEventPotentialWalkIntoFire* Ctor(const EvVec4* firePos, float fireSize, int32_t moveState);
    void                         Dtor();
    CEventPotentialWalkIntoFire* ScalarDeletingDtor(uint8_t flags);
    int32_t                      GetEventPriority();
    bool                         AffectsPed(CPed* ped);
    CEvent*                      CloneEditable();
};
VALIDATE_SIZE(CEventPotentialWalkIntoFire, 0x40);
VALIDATE_OFFSET(CEventPotentialWalkIntoFire, m_vFirePos, 0x20);
VALIDATE_OFFSET(CEventPotentialWalkIntoFire, m_fFireSize, 0x30);
VALIDATE_OFFSET(CEventPotentialWalkIntoFire, m_fAvoidRadius, 0x34);
VALIDATE_OFFSET(CEventPotentialWalkIntoFire, m_nMoveState, 0x38);

struct CEventFireNearby : public CEventEditableResponse {
    uint32_t    m_pad18[2]; // +0x18
    EvVec4Field m_vFirePos; // +0x20

    CEventFireNearby* Ctor(const EvVec4* firePos);
    void              Dtor();
    CEventFireNearby* ScalarDeletingDtor(uint8_t flags);
    bool              AffectsPed(CPed* ped);
    CEvent*           CloneEditable();
};
VALIDATE_SIZE(CEventFireNearby, 0x30);
VALIDATE_OFFSET(CEventFireNearby, m_vFirePos, 0x20);

struct CEventCommunicateEvent : public CEvent {
    CEntity*    m_pCommunicator; // +0x0C
    CEvent*     m_pEvent;        // +0x10
    float       m_fRange;        // +0x14
    int32_t     m_nStartTime;    // +0x18
    uint32_t    m_pad1C;         // +0x1C
    EvVec4Field m_vPosition;     // +0x20
    void*       m_pAudioRef;     // +0x30
    float       m_fSoundLevel;   // +0x34
    uint8_t     m_bCommunicated; // +0x38
    uint8_t     m_pad39[7];      // +0x39

    CEventCommunicateEvent* Ctor(CEntity* communicator, CEvent* evt, float fRange, int32_t nStartTime, const EvVec4* pos);
    void                    Dtor();
    CEventCommunicateEvent* ScalarDeletingDtor(uint8_t flags);
    CEvent*                 Clone();
    bool                    IsReadyForResponse(CPed* ped);
    bool                    AffectsPed(CPed* ped);
    float                   GetLocalSoundLevel() const { return m_fRange; }
};
VALIDATE_SIZE(CEventCommunicateEvent, 0x40);
VALIDATE_OFFSET(CEventCommunicateEvent, m_pCommunicator, 0x0C);
VALIDATE_OFFSET(CEventCommunicateEvent, m_pEvent, 0x10);
VALIDATE_OFFSET(CEventCommunicateEvent, m_fRange, 0x14);
VALIDATE_OFFSET(CEventCommunicateEvent, m_nStartTime, 0x18);
VALIDATE_OFFSET(CEventCommunicateEvent, m_vPosition, 0x20);
VALIDATE_OFFSET(CEventCommunicateEvent, m_pAudioRef, 0x30);
VALIDATE_OFFSET(CEventCommunicateEvent, m_fSoundLevel, 0x34);
VALIDATE_OFFSET(CEventCommunicateEvent, m_bCommunicated, 0x38);

struct CEventSeenPanickedPed : public CEventEditableResponse {
    CEntity* m_pPed; // +0x18

    CEventSeenPanickedPed* Ctor(CEntity* ped);
    void                   Dtor();
    CEventSeenPanickedPed* ScalarDeletingDtor(uint8_t flags);
    bool                   AffectsPed(CPed* ped);
    CEvent*                CloneEditable();
};
VALIDATE_SIZE(CEventSeenPanickedPed, 0x1C);
VALIDATE_OFFSET(CEventSeenPanickedPed, m_pPed, 0x18);

struct CEventPlayerLockOnTarget : public CEvent {
    CEntity* m_pPlayer; // +0x0C
    CEntity* m_pTarget; // +0x10
    int32_t  m_nUnk14;  // +0x14

    CEventPlayerLockOnTarget* Ctor(CEntity* player, CEntity* target, int32_t unk14);
    void                      Dtor();
    CEventPlayerLockOnTarget* ScalarDeletingDtor(uint8_t flags);
    CEvent*                   Clone();
    bool                      AffectsPed(CPed* ped);
};
VALIDATE_SIZE(CEventPlayerLockOnTarget, 0x18);
VALIDATE_OFFSET(CEventPlayerLockOnTarget, m_pPlayer, 0x0C);
VALIDATE_OFFSET(CEventPlayerLockOnTarget, m_pTarget, 0x10);
VALIDATE_OFFSET(CEventPlayerLockOnTarget, m_nUnk14, 0x14);

struct CEventPedOnCarRoof : public CEvent {
    CEntity* m_pPed;     // +0x0C
    CEntity* m_pVehicle; // +0x10

    CEventPedOnCarRoof* Ctor(CEntity* ped, CEntity* vehicle);
    void                Dtor();
    CEventPedOnCarRoof* ScalarDeletingDtor(uint8_t flags);
    CEvent*             Clone();
    bool                AffectsPed(CPed* ped);
};
VALIDATE_SIZE(CEventPedOnCarRoof, 0x14);
VALIDATE_OFFSET(CEventPedOnCarRoof, m_pPed, 0x0C);
VALIDATE_OFFSET(CEventPedOnCarRoof, m_pVehicle, 0x10);

struct CEventStaticCountReachedMax : public CEvent {
    int32_t m_nTaskType; // +0x0C

    CEventStaticCountReachedMax* Ctor(int32_t taskType);
    void                         Dtor();
    CEventStaticCountReachedMax* ScalarDeletingDtor(uint8_t flags);
    int32_t                      GetEventType();
    int32_t                      GetEventPriority();
    CEvent*                      Clone();
    bool                         AffectsPed(CPed* ped);
};
VALIDATE_SIZE(CEventStaticCountReachedMax, 0x10);
VALIDATE_OFFSET(CEventStaticCountReachedMax, m_nTaskType, 0x0C);

struct CEventClimbLadderOnRoute : public CEvent {
    uint32_t    m_pad0C;      // +0x0C
    EvVec4Field m_vStartPos;  // +0x10
    EvVec4Field m_vEndPos;    // +0x20
    int32_t     m_nClimbState;// +0x30
    float       m_fHeading;   // +0x34
    int32_t     m_nFlags;     // +0x38
    uint32_t    m_pad3C;      // +0x3C

    CEventClimbLadderOnRoute* Ctor(const EvVec4* startPos, const EvVec4* endPos, int32_t climbState, float heading, int32_t flags);
    void                      Dtor();
    CEventClimbLadderOnRoute* ScalarDeletingDtor(uint8_t flags);
    CEvent*                   Clone();
    bool                      AffectsPed(CPed* ped);
};
VALIDATE_SIZE(CEventClimbLadderOnRoute, 0x40);
VALIDATE_OFFSET(CEventClimbLadderOnRoute, m_vStartPos, 0x10);
VALIDATE_OFFSET(CEventClimbLadderOnRoute, m_vEndPos, 0x20);
VALIDATE_OFFSET(CEventClimbLadderOnRoute, m_nClimbState, 0x30);
VALIDATE_OFFSET(CEventClimbLadderOnRoute, m_fHeading, 0x34);
VALIDATE_OFFSET(CEventClimbLadderOnRoute, m_nFlags, 0x38);

struct CEventClimbNavMeshOnRoute : public CEvent {
    uint32_t    m_pad0C;    // +0x0C
    EvVec4Field m_vPos1;    // +0x10
    EvVec4Field m_vPos2;    // +0x20
    float       m_fHeading; // +0x30
    int32_t     m_nArgC;    // +0x34
    int32_t     m_nArg10;   // +0x38
    CEntity*    m_pEntity;  // +0x3C
    int32_t     m_nArg18;   // +0x40
    uint32_t    m_pad44[3]; // +0x44
    EvVec4Field m_vPos3;    // +0x50

    CEventClimbNavMeshOnRoute* Ctor(const EvVec4* pos1, float heading, const EvVec4* pos2, int32_t argC,
                                    int32_t arg10, CEntity* entity, int32_t arg18, const EvVec4* pos3);
    void                       Dtor();
    CEventClimbNavMeshOnRoute* ScalarDeletingDtor(uint8_t flags);
    int32_t                    GetEventType();
    CEvent*                    Clone();
};
VALIDATE_SIZE(CEventClimbNavMeshOnRoute, 0x60);
VALIDATE_OFFSET(CEventClimbNavMeshOnRoute, m_vPos1, 0x10);
VALIDATE_OFFSET(CEventClimbNavMeshOnRoute, m_vPos2, 0x20);
VALIDATE_OFFSET(CEventClimbNavMeshOnRoute, m_fHeading, 0x30);
VALIDATE_OFFSET(CEventClimbNavMeshOnRoute, m_pEntity, 0x3C);
VALIDATE_OFFSET(CEventClimbNavMeshOnRoute, m_vPos3, 0x50);

struct CEventSwitch2NM : public CEvent {
    int32_t m_nPriority;     // +0x0C
    CTask*  m_pNMTask;       // +0x10
    uint8_t m_bHighPriority; // +0x14
    uint8_t m_pad15[3];      // +0x15

    CEventSwitch2NM* Ctor(int32_t priority, CTask* nmTask, uint8_t bHighPriority);
    void             Dtor();
    CEventSwitch2NM* ScalarDeletingDtor(uint8_t flags);
    int32_t          GetEventType();
    int32_t          GetEventPriority();
    CEvent*          Clone();
    bool             AffectsPed(CPed* ped);
};
VALIDATE_SIZE(CEventSwitch2NM, 0x18);
VALIDATE_OFFSET(CEventSwitch2NM, m_nPriority, 0x0C);
VALIDATE_OFFSET(CEventSwitch2NM, m_pNMTask, 0x10);
VALIDATE_OFFSET(CEventSwitch2NM, m_bHighPriority, 0x14);

// -----------------------------------------------------------------------------
// Clusters B, C, D Events (EventsAI.cpp)
// -----------------------------------------------------------------------------

struct CEventNewTask : public CEvent {
    uint8_t m_bUrgent;   // +0x0C
    uint8_t m_pad0D[3];  // +0x0D
    CTask*  m_pTask;     // +0x10
    int32_t m_nPriority; // +0x14

    CEventNewTask* Ctor(CTask* task, int32_t priority, uint8_t bUrgent);
    CEventNewTask* ScalarDeletingDtor(uint8_t flags);
    CEvent*        Clone();
    bool           IsUrgent() const { return m_bUrgent != 0; }
};
VALIDATE_SIZE(CEventNewTask, 0x18);
VALIDATE_OFFSET(CEventNewTask, m_bUrgent, 0x0C);
VALIDATE_OFFSET(CEventNewTask, m_pTask, 0x10);
VALIDATE_OFFSET(CEventNewTask, m_nPriority, 0x14);

struct CEventFlushTasks : public CEvent {
    int32_t m_nPriority; // +0x0C

    CEventFlushTasks* ScalarDeletingDtor(uint8_t flags);
    CEvent*           Clone();
};
VALIDATE_SIZE(CEventFlushTasks, 0x10);
VALIDATE_OFFSET(CEventFlushTasks, m_nPriority, 0x0C);

struct CEventImminentDanger : public CEvent {
    uint32_t    m_pad0C;             // +0x0C
    EvVec4Field m_vDangerPos;        // +0x10
    float       m_fRadius;           // +0x20
    uint32_t    m_pad24[3];          // +0x24
    EvVec4Field m_vDirection;        // +0x30
    int32_t     m_nDangerType;       // +0x40
    CEntity*    m_pEntity;           // +0x44
    int32_t     m_nMinReactionLevel; // +0x48
    uint8_t     m_bFlag4C;           // +0x4C
    uint8_t     m_pad4D[3];          // +0x4D

    CEventImminentDanger* Ctor(const EvVec4* dangerPos, float radius, const EvVec4* dir, int32_t dangerType,
                               CEntity* entity, int32_t minReactionLevel, uint8_t bFlag4C);
    void                  Dtor();
    CEventImminentDanger* ScalarDeletingDtor(uint8_t flags);
    int32_t               GetEventPriority();
    CEvent*               Clone();
    bool                  AffectsPed(CPed* ped);
};
VALIDATE_SIZE(CEventImminentDanger, 0x50);
VALIDATE_OFFSET(CEventImminentDanger, m_vDangerPos, 0x10);
VALIDATE_OFFSET(CEventImminentDanger, m_fRadius, 0x20);
VALIDATE_OFFSET(CEventImminentDanger, m_vDirection, 0x30);
VALIDATE_OFFSET(CEventImminentDanger, m_nDangerType, 0x40);
VALIDATE_OFFSET(CEventImminentDanger, m_pEntity, 0x44);
VALIDATE_OFFSET(CEventImminentDanger, m_nMinReactionLevel, 0x48);
VALIDATE_OFFSET(CEventImminentDanger, m_bFlag4C, 0x4C);

struct CEventOnFire : public CEvent {
    CEventOnFire* ScalarDeletingDtor(uint8_t flags);
    int32_t       GetEventPriority();
    CEvent*       Clone();
    bool          AffectsPed(CPed* ped);
    bool          TakesPriorityOver(CEvent* other);
};
VALIDATE_SIZE(CEventOnFire, 0x0C);

struct CEventSoundDynamic : public CEventEditableResponse {
    uint32_t    m_pad18[2];         // +0x18
    EvVec4Field m_vPosition;        // +0x20
    CEntity*    m_pSourceEntity;    // +0x30
    float       m_fSoundRange;      // +0x34
    int32_t     m_nStartTime;       // +0x38
    void*       m_pAudioRef;        // +0x3C
    float       m_fCalculatedLevel; // +0x40
    uint32_t    m_pad44[3];         // +0x44

    CEventSoundDynamic* Ctor(CEntity* sourceEntity, float soundRange, int32_t startTime, const EvVec4* pos);
    void                Dtor();
    CEventSoundDynamic* ScalarDeletingDtor(uint8_t flags);
    int32_t             GetEventType();
    bool                IsReadyForResponse(CPed* ped);
    bool                AffectsPed(CPed* ped);
    float               GetLocalSoundLevel() const { return m_fSoundRange; }
    CEvent*             CloneEditable();
};
VALIDATE_SIZE(CEventSoundDynamic, 0x50);
VALIDATE_OFFSET(CEventSoundDynamic, m_vPosition, 0x20);
VALIDATE_OFFSET(CEventSoundDynamic, m_pSourceEntity, 0x30);
VALIDATE_OFFSET(CEventSoundDynamic, m_fSoundRange, 0x34);
VALIDATE_OFFSET(CEventSoundDynamic, m_nStartTime, 0x38);
VALIDATE_OFFSET(CEventSoundDynamic, m_pAudioRef, 0x3C);
VALIDATE_OFFSET(CEventSoundDynamic, m_fCalculatedLevel, 0x40);

struct CEventShoutTargetPosition : public CEventEditableResponse {
    CEntity* m_pShouter; // +0x18
    CEntity* m_pTarget;  // +0x1C

    CEventShoutTargetPosition* Ctor(CEntity* shouter, CEntity* target);
    void                       Dtor();
    CEventShoutTargetPosition* ScalarDeletingDtor(uint8_t flags);
    int32_t                    GetEventType();
    bool                       AffectsPed(CPed* ped);
    float                      GetLocalSoundLevel();
    CEvent*                    CloneEditable();
};
VALIDATE_SIZE(CEventShoutTargetPosition, 0x20);
VALIDATE_OFFSET(CEventShoutTargetPosition, m_pShouter, 0x18);
VALIDATE_OFFSET(CEventShoutTargetPosition, m_pTarget, 0x1C);

struct CEventCallForCover : public CEventEditableResponse {
    CEntity* m_pCaller; // +0x18

    CEventCallForCover* Ctor(CEntity* caller);
    void                Dtor();
    CEventCallForCover* ScalarDeletingDtor(uint8_t flags);
    int32_t             GetEventType();
    bool                AffectsPed(CPed* ped);
    CEvent*             CloneEditable();
};
VALIDATE_SIZE(CEventCallForCover, 0x1C);
VALIDATE_OFFSET(CEventCallForCover, m_pCaller, 0x18);

struct CEventInjuredCryForHelp : public CEventEditableResponse {
    CEntity* m_pInjuredPed; // +0x18

    CEventInjuredCryForHelp* ScalarDeletingDtor(uint8_t flags);
    bool                     AffectsPed(CPed* ped);
    CEvent*                  CloneEditable();
};
VALIDATE_SIZE(CEventInjuredCryForHelp, 0x1C);
VALIDATE_OFFSET(CEventInjuredCryForHelp, m_pInjuredPed, 0x18);

struct CEventDamage : public CEventEditableResponse {
    CEntity* m_pInflictor;               // +0x18
    uint32_t m_nStartTime;               // +0x1C
    int32_t  m_nWeaponType;              // +0x20
    void*    m_pDamageResponseVftable;   // +0x24 (CPedDamageResponse embedded subobject)
    uint8_t  m_nDamageFlags;             // +0x28 (bit0=1, bit1=2, bit2=4, bit3=8)
    uint8_t  m_pad29[3];                 // +0x29
    float    m_fHealthLost;              // +0x2C
    float    m_fArmourLost;              // +0x30
    CTask*   m_pDamageTask;              // +0x34
    uint8_t  m_nEventDamageFlags;        // +0x38 (bit0=1, bit1=2 urgent)
    uint8_t  m_pad39[3];                 // +0x39

    CEventDamage* Ctor(CEntity* inflictor, uint32_t startTime, int32_t weaponType);
    CEventDamage* CopyCtor(const CEventDamage* src);
    void          Dtor();
    CEventDamage* ScalarDeletingDtor(uint8_t flags);
    int32_t       GetEventPriority();
    bool          IsUrgent();
    void          ClearUrgent();
    bool          AffectsPed(CPed* ped);
    CPed*         GetSourcePedIfPlayer();
    void          ReportCriminalEvent(CPed* ped);
    CEntity*      GetSourceEntity();
    float         GetLocalSoundLevel();
    bool          ShouldBeCommunicated(CPed* ped);
    bool          TakesPriorityOver(CEvent* other);
    CEvent*       CloneEditable();
};
VALIDATE_SIZE(CEventDamage, 0x3C);
VALIDATE_OFFSET(CEventDamage, m_pInflictor, 0x18);
VALIDATE_OFFSET(CEventDamage, m_nStartTime, 0x1C);
VALIDATE_OFFSET(CEventDamage, m_nWeaponType, 0x20);
VALIDATE_OFFSET(CEventDamage, m_pDamageResponseVftable, 0x24);
VALIDATE_OFFSET(CEventDamage, m_nDamageFlags, 0x28);
VALIDATE_OFFSET(CEventDamage, m_fHealthLost, 0x2C);
VALIDATE_OFFSET(CEventDamage, m_fArmourLost, 0x30);
VALIDATE_OFFSET(CEventDamage, m_pDamageTask, 0x34);
VALIDATE_OFFSET(CEventDamage, m_nEventDamageFlags, 0x38);

struct CEventDeath : public CEvent {
    uint8_t  m_bDrowning;  // +0x0C
    uint8_t  m_pad0D[3];   // +0x0D
    uint32_t m_nDeathTime; // +0x10

    CEventDeath* Ctor(uint8_t bDrowning);
    CEventDeath* CtorWithTime(uint8_t bDrowning, uint32_t deathTime);
    void         Dtor();
    CEventDeath* ScalarDeletingDtor(uint8_t flags);
    CEvent*      Clone();
};
VALIDATE_SIZE(CEventDeath, 0x14);
VALIDATE_OFFSET(CEventDeath, m_bDrowning, 0x0C);
VALIDATE_OFFSET(CEventDeath, m_nDeathTime, 0x10);

struct CEventDeadPed : public CEventEditableResponse {
    CEntity* m_pPed;       // +0x18
    uint8_t  m_bFlag1C;    // +0x1C
    uint8_t  m_pad1D[3];   // +0x1D
    uint32_t m_nDeathTime; // +0x20

    CEventDeadPed* Ctor(CEntity* ped, uint8_t bFlag1C, uint32_t deathTime);
    void           Dtor();
    CEventDeadPed* ScalarDeletingDtor(uint8_t flags);
    int32_t        GetEventType();
    bool           AffectsPed(CPed* ped);
    CEvent*        CloneEditable();
};
VALIDATE_SIZE(CEventDeadPed, 0x24);
VALIDATE_OFFSET(CEventDeadPed, m_pPed, 0x18);
VALIDATE_OFFSET(CEventDeadPed, m_bFlag1C, 0x1C);
VALIDATE_OFFSET(CEventDeadPed, m_nDeathTime, 0x20);

struct CEventHealthLow : public CEventEditableResponse {
    CEventHealthLow* ScalarDeletingDtor(uint8_t flags);
    int32_t          GetEventPriority();
    CEvent*          CloneEditable();
};
VALIDATE_SIZE(CEventHealthLow, 0x18);

struct CEventHealthReallyLow : public CEventEditableResponse {
    CEventHealthReallyLow* ScalarDeletingDtor(uint8_t flags);
    int32_t                GetEventPriority();
    CEvent*                CloneEditable();
};
VALIDATE_SIZE(CEventHealthReallyLow, 0x18);

struct CEventLeaderEnteredCarAsDriver : public CEvent {
    CEntity* m_pVehicle; // +0x0C

    CEventLeaderEnteredCarAsDriver* Ctor(CEntity* vehicle);
    void                            Dtor();
    CEventLeaderEnteredCarAsDriver* ScalarDeletingDtor(uint8_t flags);
    CEvent*                         Clone();
    bool                            TakesPriorityOver(CEvent* other);
};
VALIDATE_SIZE(CEventLeaderEnteredCarAsDriver, 0x10);
VALIDATE_OFFSET(CEventLeaderEnteredCarAsDriver, m_pVehicle, 0x0C);

struct CEventLeaderExitedCarAsDriver : public CEvent {
    CEventLeaderExitedCarAsDriver* ScalarDeletingDtor(uint8_t flags);
    CEvent*                        Clone();
};
VALIDATE_SIZE(CEventLeaderExitedCarAsDriver, 0x0C);

struct CEventLeaderHolsteredWeapon : public CEvent {
    CEventLeaderHolsteredWeapon* ScalarDeletingDtor(uint8_t flags);
    int32_t                      GetEventPriority();
    CEvent*                      Clone();
};
VALIDATE_SIZE(CEventLeaderHolsteredWeapon, 0x0C);

struct CEventLeaderUnholsteredWeapon : public CEvent {
    CEventLeaderUnholsteredWeapon* ScalarDeletingDtor(uint8_t flags);
    CEvent*                        Clone();
};
VALIDATE_SIZE(CEventLeaderUnholsteredWeapon, 0x0C);

struct CEventLeaderEnteredCover : public CEvent {
    CEventLeaderEnteredCover* ScalarDeletingDtor(uint8_t flags);
    CEvent*                   Clone();
    bool                      AffectsPed(CPed* ped);
};
VALIDATE_SIZE(CEventLeaderEnteredCover, 0x0C);

struct CEventLeaderLeftCover : public CEvent {
    CEventLeaderLeftCover* ScalarDeletingDtor(uint8_t flags);
    CEvent*                Clone();
};
VALIDATE_SIZE(CEventLeaderLeftCover, 0x0C);

// -----------------------------------------------------------------------------
// CEventGroup / CEventGlobalGroup extended methods (0x00AA7AE0..0x00AA8440)
// (Ctor/Dtor/SDtor already live in EventHandler.cpp)
// -----------------------------------------------------------------------------

struct CEventGroupLayout {
    void*   m_vftable;      // +0x00
    CPed*   m_pPed;         // +0x04
    int32_t m_nCount;       // +0x08
    CEvent* m_apEvents[16]; // +0x0C

    void    Flush(bool bKeepSpecialScriptCommand);             // 0x00AA7AE0
    void    Remove(CEvent* pEvent);                            // 0x00AA7B90
    bool    HasEventOfType(CEvent* pEvent);                    // 0x00AA7BE0
    bool    HasSimilarEvent(CEvent* pEvent);                   // 0x00AA7C50
    CEvent* GetEventOfType(int32_t nEventType);                // 0x00AA7CA0
    void    RemoveEventsOfType(int32_t nEventType);            // 0x00AA7CF0
    bool    HasEvent(CEvent* pEvent);                          // 0x00AA7D40
    void    TickEvents();                                      // 0x00AA7D70
    void    Compact();                                         // 0x00AA7DA0
    void    RemoveInvalidEvents(bool bRemoveNonScriptCommands); // 0x00AA7E00
    CEvent* GetLowestPriorityEvent();                          // 0x00AA7E60
    CEvent* GetHighestPriorityEvent();                         // 0x00AA7ED0
    bool    HasScriptCommandOfTaskType(int32_t nTaskType);     // 0x00AA7FB0
    float   GetTotalSoundLevel(CEntity* pEnt, const EvVec4* p);// 0x00AA8030
    CEvent* Add(CEvent* pEvent, bool bPersist, bool bReplace); // 0x00AA80D0
    void    ProcessCommunicateEvents(CPed* pPed);              // 0x00AA8340
    void    AddEventsToPed(CPed* pPed);                        // 0x00AA8440

    static void               GlobalShutdown();                // 0x00AA8010 (__cdecl)
    static CEventGroupLayout* GlobalGetInstance();             // 0x00AA83F0 (__cdecl)
};
VALIDATE_SIZE(CEventGroupLayout, 0x4C);
VALIDATE_OFFSET(CEventGroupLayout, m_pPed, 0x04);
VALIDATE_OFFSET(CEventGroupLayout, m_nCount, 0x08);
VALIDATE_OFFSET(CEventGroupLayout, m_apEvents, 0x0C);

// -----------------------------------------------------------------------------
// CEventHandlerNY & CEventScannerNY (0x004519A0..0x0045D290, 0x00A69390..0x00A6AC80)
// -----------------------------------------------------------------------------

struct CEventHandlerNY {
    void*   m_vftable;               // +0x00
    CPed*   m_pPed;                  // +0x04
    CTask*  m_pPhysicalResponseTask; // +0x08
    CTask*  m_pEventResponseTask;    // +0x0C
    uint8_t m_pad10[0x0C];           // +0x10
    uint8_t m_bUnk1C;                // +0x1C
    uint8_t m_pad1D[3];              // +0x1D
    uint8_t m_history[0x14];         // +0x20
    uint8_t m_sub34[0x0C];           // +0x34

    CEventHandlerNY* ScalarDeletingDtor(uint8_t flags);                                                   // 0x004519A0 vt[0]
    bool             ComputeEventResponseTask_NY(CEvent* evt, CTask* curTask, CTask* physTask);           // 0x0045ABE0 vt[2]
    void             ComputeVehiclePotentialCollisionResponse(CEvent* evt, CTask* curTask, CTask* phys);  // 0x0045B580 vt[5]
    void             ComputeDamageResponse(CEventDamage* evt, CTask* curTask, CTask* phys);               // 0x0045AF30 vt[6]
    void             ComputeGunAimedAtResponse(CEventGunAimedAt* evt, CTask* curTask, CTask* phys);       // 0x0045BED0 vt[7]
    void             ComputePedDamageReaction_NY(CEventDamage* evt, CPed* otherPed);                      // 0x0045C680 vt[8] (retn 8!)
    void             ComputeDraggedOutCarResponse(CEventDraggedOutCar* evt, CTask* curTask, CTask* phys); // 0x0045D290 vt[9]
    void             ComputeVehicleCollisionResponse(CEventVehicleCollision* evt, CTask* cur, CTask* ph); // 0x0045ACB0 vt[10]
    void             ComputePedCollisionWithPedResponse(CEventPedCollisionWithPed* evt, CTask* c, CTask* p); // 0x00A69F20 vt[11]
    void             ComputeBuildingCollisionResponse(CEventBuildingCollision* evt, CTask* c, CTask* p);  // 0x00A6A3E0 vt[12]
    void             ComputeObjectCollisionResponse(CEventObjectCollision* evt, CTask* c, CTask* p);      // 0x00A6A410 vt[13]
    void             ComputeDeathResponse(CEventDeath* evt, CTask* c, CTask* p);                          // 0x00A6A750 vt[14]
    void             ComputeDeadPedResponse(CEventDeadPed* evt, CTask* c, CTask* p);                      // 0x00A6A7A0 vt[15]
    void             ComputeMeleeActionResponse(CEventMeleeAction* evt, CTask* c, CTask* p);              // 0x00A69390 vt[18]
    void             ComputeGunShotResponse(CEventGunShot* evt, CTask* c, CTask* p);                      // 0x00A69930 vt[19]
    void             ComputePedEnteredMyVehicleResponse_NY(CEventPedEnteredMyVehicle* e, CTask* c, CTask* p); // 0x0045BAF0 vt[20]
    void             ComputeRevivedResponse(CEventRevived* evt, CTask* c, CTask* p);                      // 0x00A6AC00 vt[21]
    void             ComputePedToChaseResponse(CEventPedToChase* evt, CTask* c, CTask* p);                // 0x00A6AC40 vt[23]
    void             ComputePedToFleeResponse(CEventPedToFlee* evt, CTask* c, CTask* p);                  // 0x00A6AC80 vt[24]
};
VALIDATE_SIZE(CEventHandlerNY, 0x40);
VALIDATE_OFFSET(CEventHandlerNY, m_pPed, 0x04);
VALIDATE_OFFSET(CEventHandlerNY, m_pPhysicalResponseTask, 0x08);
VALIDATE_OFFSET(CEventHandlerNY, m_pEventResponseTask, 0x0C);
VALIDATE_OFFSET(CEventHandlerNY, m_bUnk1C, 0x1C);
VALIDATE_OFFSET(CEventHandlerNY, m_history, 0x20);
VALIDATE_OFFSET(CEventHandlerNY, m_sub34, 0x34);

struct CEventScannerNY {
    void* m_vftable;

    CEventScannerNY* ScalarDeletingDtor(uint8_t flags); // 0x004519D0 vt[0]
};

// Shared inline helpers for Events.cpp & EventsAI.cpp
namespace EventInternal {
    struct CPoolHeader {
        uintptr_t m_pObjects;
        uint8_t*  m_pFlags;
        int32_t   m_nSize;
        int32_t   m_nElementSize;
        int32_t   m_nFirstFree;
        int32_t   m_nUsedCount;
    };

    inline uint8_t* Raw(void* p) { return reinterpret_cast<uint8_t*>(p); }
    inline const uint8_t* Raw(const void* p) { return reinterpret_cast<const uint8_t*>(p); }

    template <typename T>
    inline T& Field(void* p, uintptr_t off) {
        return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(p) + off);
    }

    template <typename T>
    inline const T& Field(const void* p, uintptr_t off) {
        return *reinterpret_cast<const T*>(reinterpret_cast<const uint8_t*>(p) + off);
    }

    inline uintptr_t* VTableOf(void* obj) {
        return *reinterpret_cast<uintptr_t**>(obj);
    }

    inline bool IsPedEntity(void* ent) {
        return ent && ((Field<uint32_t>(ent, 0x28) & 0x3C0u) == 0xC0u);
    }

    inline bool IsVehicleEntity(void* ent) {
        return ent && ((Field<uint32_t>(ent, 0x28) & 0x3C0u) == 0x80u);
    }

    inline bool IsPedDeadOrNoIntel(void* ped) {
        if (Field<uint8_t>(ped, 0x210) != 0) {
            int32_t st = Field<int32_t>(ped, 0xA84);
            if (st == 1 || st == 2) return true;
        }
        return Field<void*>(ped, 0x224) == nullptr;
    }

    inline const EvVec4* GetEntityPosPtr(void* ent) {
        void* mat = Field<void*>(ent, 0x20);
        if (mat) return reinterpret_cast<const EvVec4*>(Raw(mat) + 0x30);
        return reinterpret_cast<const EvVec4*>(Raw(ent) + 0x10);
    }

    // Typed CPed / CTaskManager / CTask offset & call wrappers (ABI-safe until full struct layouts are finalized)
    inline void*       GetPedIntelligence(void* ped)       { return Field<void*>(ped, 0x224); }
    inline const void* GetPedIntelligence(const void* ped) { return Field<void*>(ped, 0x224); }
    inline void*       GetPedTaskManager(void* ped)        { return Raw(GetPedIntelligence(ped)) + 0x44; }
    inline void*       GetPedMatrix(void* ped)             { return Field<void*>(ped, 0x20); }
    inline const void* GetPedMatrix(const void* ped)       { return Field<void*>(ped, 0x20); }
    inline CVehicle*   GetPedVehicle(void* ped)            { return Field<CVehicle*>(ped, 0xB40); }
    inline bool        IsPedInVehicle(const void* ped)     { return (Field<uint32_t>(ped, 0x26C) & 4u) != 0; }
    inline bool        IsPedPlayer(const void* ped)        { return Field<uint8_t>(ped, 0x219) != 0; }
    inline bool        IsPedInjured(const void* ped)       { return Field<uint8_t>(ped, 0x211) != 0; }
    inline int32_t     GetPedState(const void* ped)        { return Field<int32_t>(ped, 0xA84); }
    inline uint8_t     GetPedSubType(const void* ped)      { return Field<uint8_t>(ped, 0xA70); }

    inline void* FindTaskByType(void* taskMgr, int32_t taskType) {
        return Core::Hook::CallMethod<void*>(0x00426850, taskMgr, taskType);
    }
    inline bool HasQueuedTaskType(void* intel, int32_t taskType, bool includeLowPrio = false) {
        return Core::Hook::CallMethod<bool>(0x00426910, Raw(intel) + 0x2E0, taskType, includeLowPrio);
    }
    inline void* GetActiveSecondaryTask(void* intel) {
        return Core::Hook::CallMethod<void*>(0x009E5730, intel);
    }
    inline int32_t GetTaskType(void* task) {
        using Fn = int32_t(__thiscall*)(void*);
        return reinterpret_cast<Fn>(VTableOf(task)[0x0C / 4])(task);
    }
    inline bool CanPedReactToAcquaintanceEvent(CPed* ped, int32_t eventType) {
        return Core::Hook::Call<bool, CPed*, int32_t>(0x00A1F2E0, ped, eventType);
    }

    inline void* EventPoolAlloc();
    inline void  EventPoolFree(void* ptr);
    inline void* TaskPoolAlloc();
    inline void  RageTlsFree(void* ptr);
    inline void  RegisterEntityRef(CEntity** ppRef);
    inline void  CleanUpEntityRef(CEntity** ppRef);
    inline void  CleanUpEntityRefZero(CEntity** ppRef);
}

// Hook installation entry points
void InstallEventsHooks();
void InstallEventsAIHooks();

