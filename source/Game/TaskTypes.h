#pragma once

#include "Core/Hook.h"
#include "Game/Task.h"
#include "Game/Timer.h"

#include <cmath>
#include <cstddef>
#include <cstdint>

class CEntity;
class CVehicle;

// ============================================================================
// eTaskType — Exact IDs verified from GetTaskType() in Section 2 & 3
// ============================================================================
enum eTaskType : int32_t {
    TASK_INVALID                                                = -1,

    // Player tasks
    TASK_COMPLEX_PLAYER_ON_FOOT                                 = 4,
    TASK_COMPLEX_PLAYER_GUN                                     = 6,
    TASK_COMPLEX_PLAYER_PLACE_CAR_BOMB                          = 7,
    TASK_COMPLEX_PLAYER_IDLES                                   = 8,

    // Emergency / AI service tasks
    TASK_COMPLEX_MEDIC_TREAT_INJURED_PED                        = 100,
    TASK_COMPLEX_TREAT_ACCIDENT                                 = 101,
    TASK_COMPLEX_DRIVE_FIRE_TRUCK                               = 107,
    TASK_COMPLEX_USE_WATER_CANNON                               = 109,
    TASK_SIMPLE_ASSESS_INJURED_PED                              = 111,
    TASK_COMPLEX_MEDIC_DRIVER                                   = 112,
    TASK_COMPLEX_MEDIC_PASSENGER                                = 113,
    TASK_COMPLEX_PLAYER_SETTINGS_TASK                           = 115,

    // Core simple & complex tasks (200..399)
    TASK_SIMPLE_NONE                                            = 200,
    TASK_SIMPLE_PAUSE                                           = 202,
    TASK_SIMPLE_STAND_STILL                                     = 203,
    TASK_SIMPLE_GET_UP                                          = 205,
    TASK_COMPLEX_GET_UP_AND_STAND_STILL                         = 206,
    TASK_SIMPLE_FALL                                            = 207,
    TASK_COMPLEX_FALL_AND_GET_UP                                = 208,
    TASK_SIMPLE_JUMP_LAUNCH                                     = 210,
    TASK_COMPLEX_JUMP                                           = 211,
    TASK_SIMPLE_DIE                                             = 212,
    TASK_COMPLEX_DIE                                            = 217,
    TASK_SIMPLE_DEAD                                            = 218,
    TASK_SIMPLE_SIT_DOWN                                        = 220,
    TASK_COMPLEX_SIT_IDLE                                       = 221,
    TASK_SIMPLE_STAND_UP                                        = 222,
    TASK_COMPLEX_SIT_DOWN_THEN_IDLE_THEN_STAND_UP               = 223,
    TASK_COMPLEX_HIT_RESPONSE                                   = 230,
    TASK_COMPLEX_USE_EFFECT                                     = 233,
    TASK_COMPLEX_WAIT_AT_ATTRACTOR                              = 234,
    TASK_COMPLEX_USE_ATTRACTOR                                  = 235,
    TASK_COMPLEX_WAIT_FOR_DRY_WEATHER                           = 236,
    TASK_COMPLEX_WAIT_FOR_BUS                                   = 237,
    TASK_SIMPLE_WAIT_FOR_BUS                                    = 238,
    TASK_SIMPLE_JUMP_IN_AIR                                     = 241,
    TASK_SIMPLE_JUMP_LAND                                       = 242,
    TASK_COMPLEX_SEQUENCE                                       = 244,
    TASK_COMPLEX_ON_FIRE                                        = 250,
    TASK_SIMPLE_CLIMB                                           = 254,
    TASK_COMPLEX_IN_WATER                                       = 268,
    TASK_SIMPLE_TRIGGER_LOOK_AT                                 = 269,
    TASK_COMPLEX_USE_SEQUENCE                                   = 273,
    TASK_COMPLEX_INJURED_ON_GROUND                              = 278,
    TASK_SIMPLE_MOVE_WAIT_FOR_NAVMESH_SPECIAL_ACTION            = 280,
    TASK_SIMPLE_DO_NOTHING                                      = 281,
    TASK_SIMPLE_MOVE_STAND_STILL                                = 282,
    TASK_SIMPLE_MOVE_DO_NOTHING                                 = 283,
    TASK_SIMPLE_MOVE_NONE                                       = 284,
    TASK_COMPLEX_CONTROL_MOVEMENT                               = 285,
    TASK_COMPLEX_MOVE_SEQUENCE                                  = 286,
    TASK_COMPLEX_CLIMB_LADDER                                   = 287,
    TASK_SIMPLE_CLIMB_LADDER                                    = 288,
    TASK_COMPLEX_CLIMB_LADDER_FULLY                             = 289,
    TASK_COMPLEX_MOVE_AROUND_COVER_POINTS                       = 290,
    TASK_SIMPLE_PLAY_RANDOM_AMBIENTS                            = 291,
    TASK_SIMPLE_MOVE_SWIM                                       = 293,
    TASK_SIMPLE_INJURED_ON_GROUND_TRANSITION                    = 295,
    TASK_COMPLEX_USE_CLIMB_ON_ROUTE                             = 296,
    TASK_COMPLEX_USE_DROP_DOWN_ON_ROUTE                         = 297,
    TASK_COMPLEX_USE_LADDER_ON_ROUTE                            = 298,

    // Object / Shocking / Scenario tasks (314..367)
    TASK_SIMPLE_PICK_UP_OBJECT                                  = 312,
    TASK_SIMPLE_PUT_DOWN_OBJECT                                 = 313,
    TASK_COMPLEX_PICK_UP_OBJECT                                 = 314,
    TASK_COMPLEX_PICK_UP_AND_CARRY_OBJECT                       = 315,
    TASK_SIMPLE_SWAP_WEAPON                                     = 319,
    TASK_COMPLEX_SHOCKING_EVENT_WATCH                           = 321,
    TASK_COMPLEX_SHOCKING_EVENT_FLEE                            = 322,
    TASK_COMPLEX_SHOCKING_EVENT_GOTO                            = 323,
    TASK_COMPLEX_SHOCKING_EVENT_HURRY_AWAY                      = 324,
    TASK_COMPLEX_CAR_REACT_TO_VEHICLE_COLLISION                 = 327,
    TASK_COMPLEX_REACT_TO_RAN_PED_OVER                          = 328,
    TASK_COMPLEX_CAR_REACT_TO_VEHICLE_COLLISION_GET_OUT         = 329,
    TASK_COMPLEX_STATIONARY_SCENARIO                            = 350,
    TASK_COMPLEX_SEATED_SCENARIO                                = 351,
    TASK_COMPLEX_WANDERING_SCENARIO                             = 352,
    TASK_COMPLEX_DRIVING_SCENARIO                               = 353,
    TASK_COMPLEX_MOVE_BETWEEN_POINTS_SCENARIO                   = 354,
    TASK_COMPLEX_CHAT_SCENARIO                                  = 355,
    TASK_COMPLEX_WAIT_FOR_SEAT_TO_BE_FREE                       = 356,
    TASK_COMPLEX_WAIT_FOR_MY_CAR_TO_STOP                        = 357,
    TASK_COMPLEX_WAIT_FOR_DOOR_TO_BE_OPEN                       = 358,
    TASK_COMPLEX_DRIVE_WANDER_FOR_TIME                          = 359,
    TASK_COMPLEX_WAIT_FOR_TIME                                  = 360,
    TASK_COMPLEX_GET_IN_CAR_SCENARIO                            = 361,
    TASK_COMPLEX_WALK_WITH_PED_SCENARIO                         = 362,
    TASK_COMPLEX_MOBILE_CHAT_SCENARIO                           = 363,
    TASK_SIMPLE_SAY_AUDIO                                       = 364,
    TASK_COMPLEX_POLICE_SNIPER_SCENARIO                         = 365,
    TASK_COMPLEX_MOBILE_MAKE_CALL                               = 366,
    TASK_COMPLEX_WAIT_FOR_STEPPING_OUT                          = 367,

    // Anim & Melee tasks (400..434)
    TASK_SIMPLE_RUN_ANIM                                        = 400,
    TASK_SIMPLE_RUN_NAMED_ANIM                                  = 401,
    TASK_SIMPLE_HIT_FROM_BACK                                   = 403,
    TASK_SIMPLE_HIT_FROM_FRONT                                  = 404,
    TASK_SIMPLE_HIT_FROM_LEFT                                   = 405,
    TASK_SIMPLE_HIT_FROM_RIGHT                                  = 406,
    TASK_SIMPLE_HIT_WALL                                        = 411,
    TASK_SIMPLE_COWER                                           = 412,
    TASK_SIMPLE_HANDS_UP                                        = 413,
    TASK_SIMPLE_DUCK                                            = 415,
    TASK_COMPLEX_MELEE                                          = 431,
    TASK_SIMPLE_MOVE_MELEE_MOVEMENT                             = 432,
    TASK_SIMPLE_MELEE_ACTION_RESULT                             = 433,
    TASK_SIMPLE_RUN_SCRIPT_ANIM                                 = 434,

    // Evasion & Obstacle tasks (500..605)
    TASK_COMPLEX_EVASIVE_STEP                                   = 502,
    TASK_COMPLEX_WALK_ROUND_CAR_WHILE_WANDERING                 = 508,
    TASK_COMPLEX_WALK_ROUND_FIRE                                = 514,
    TASK_COMPLEX_STUCK_IN_AIR                                   = 515,
    TASK_COMPLEX_MOVE_STEP_AWAY_FROM_COLLISION_OBJECTS          = 516,
    TASK_COMPLEX_WALK_ROUND_ENTITY                              = 517,
    TASK_COMPLEX_INVESTIGATE_DEAD_PED                           = 600,
    TASK_COMPLEX_REACT_TO_GUN_AIMED_AT                          = 601,
    TASK_COMPLEX_EXTINGUISH_FIRES                               = 604,
    TASK_COMPLEX_AVOID_PLAYER_TARGETTING                        = 605,

    // Vehicle tasks (702..839)
    TASK_COMPLEX_STEAL_CAR                                      = 702,
    TASK_COMPLEX_LEAVE_CAR_AND_FLEE                             = 706,
    TASK_COMPLEX_LEAVE_CAR_AND_WANDER                           = 707,
    TASK_COMPLEX_SCREAM_IN_CAR_THEN_LEAVE                       = 708,
    TASK_COMPLEX_CAR_DRIVE_BASIC                                = 709,
    TASK_COMPLEX_DRIVE_TO_POINT                                 = 710,
    TASK_COMPLEX_CAR_DRIVE_WANDER                               = 711,
    TASK_COMPLEX_LEAVE_ANY_CAR                                  = 714,
    TASK_COMPLEX_GET_OFF_BOAT                                   = 716,
    TASK_COMPLEX_ENTER_ANY_CAR_AS_DRIVER                        = 717,
    TASK_COMPLEX_CAR_DRIVE_TIMED                                = 719,
    TASK_COMPLEX_DRIVE_POINT_ROUTE                              = 721,
    TASK_COMPLEX_CAR_SET_TEMP_ACTION                            = 723,
    TASK_COMPLEX_CAR_DRIVE_MISSION                              = 724,
    TASK_COMPLEX_CAR_DRIVE                                      = 725,
    TASK_COMPLEX_CAR_DRIVE_MISSION_FLEE_SCENE                   = 726,
    TASK_COMPLEX_CAR_DRIVE_MISSION_KILL_PED                     = 729,
    TASK_COMPLEX_PLAYER_DRIVE                                   = 732,
    TASK_COMPLEX_NEW_GET_IN_VEHICLE                             = 734,
    TASK_COMPLEX_OPEN_VEHICLE_DOOR                              = 735,
    TASK_COMPLEX_CLIMB_INTO_VEHICLE                             = 736,
    TASK_COMPLEX_CLEAR_VEHICLE_SEAT                             = 737,
    TASK_COMPLEX_NEW_EXIT_VEHICLE                               = 738,
    TASK_COMPLEX_SHUFFLE_BETWEEN_SEATS                          = 739,
    TASK_COMPLEX_GANG_DRIVEBY                                   = 740,
    TASK_COMPLEX_CLOSE_VEHICLE_DOOR                             = 741,
    TASK_COMPLEX_BACK_OFF                                       = 742,
    TASK_COMPLEX_BE_ARRESTED_AND_DRIVEN_AWAY                    = 743,
    TASK_COMPLEX_ARRESTED_AI_PED_AND_DRIVE_AWAY                 = 744,
    TASK_COMPLEX_GO_TO_CAR_DOOR_AND_STAND_STILL                 = 800,
    TASK_SIMPLE_CAR_SET_PED_IN_VEHICLE                          = 811,
    TASK_SIMPLE_CAR_GET_OUT                                     = 813,
    TASK_SIMPLE_CAR_JUMP_OUT                                    = 814,
    TASK_SIMPLE_CAR_SET_PED_OUT                                 = 816,
    TASK_SIMPLE_START_CAR                                       = 835,
    TASK_SIMPLE_SMASH_CAR_WINDOW                                = 838,
    TASK_SIMPLE_THROW_GRENADE_FROM_VEHICLE                      = 839,

    // Navigation & Move tasks (900..969)
    TASK_SIMPLE_MOVE_GO_TO_POINT                                = 900,
    TASK_COMPLEX_GO_TO_POINT_SHOOTING                           = 901,
    TASK_SIMPLE_MOVE_ACHIEVE_HEADING                            = 902,
    TASK_COMPLEX_MOVE_GO_TO_POINT_AND_STAND_STILL               = 903,
    TASK_COMPLEX_MOVE_FOLLOW_POINT_ROUTE                        = 905,
    TASK_SIMPLE_MOVE_TRACKING_ENTITY                            = 907,
    TASK_COMPLEX_SMART_FLEE_POINT                               = 910,
    TASK_COMPLEX_SMART_FLEE_ENTITY                              = 911,
    TASK_COMPLEX_WANDER                                         = 912,
    TASK_COMPLEX_FOLLOW_LEADER_IN_FORMATION                     = 913,
    TASK_COMPLEX_GO_TO_ATTRACTOR                                = 915,
    TASK_COMPLEX_MOVE_AVOID_OTHER_PED_WHILE_WANDERING           = 917,
    TASK_COMPLEX_GO_TO_POINT_ANY_MEANS                          = 918,
    TASK_COMPLEX_TURN_TO_FACE_ENTITY_OR_COORD                   = 920,
    TASK_COMPLEX_FOLLOW_LEADER_ANY_MEANS                        = 923,
    TASK_COMPLEX_GO_TO_POINT_AIMING                             = 924,
    TASK_COMPLEX_FLEE_ANY_MEANS                                 = 927,
    TASK_COMPLEX_FLEE_SHOOTING                                  = 928,
    TASK_COMPLEX_FOLLOW_PATROL_ROUTE                            = 931,
    TASK_COMPLEX_SEEK_ENTITY_AIMING                             = 933,
    TASK_SIMPLE_SLIDE_TO_COORD                                  = 934,
    TASK_COMPLEX_FOLLOW_PED_FOOTSTEPS                           = 936,
    TASK_COMPLEX_MOVE_FOLLOW_NAVMESH_ROUTE                      = 942,
    TASK_SIMPLE_MOVE_GO_TO_POINT_ON_ROUTE                       = 943,
    TASK_COMPLEX_ESCAPE_BLAST                                   = 944,
    TASK_COMPLEX_MOVE_GET_TO_POINT_CONTINUOUS                   = 945,
    TASK_COMPLEX_COP                                            = 946,
    TASK_COMPLEX_SEARCH_FOR_PED_ON_FOOT                         = 947,
    TASK_COMPLEX_SEARCH_FOR_PED_IN_CAR                          = 948,
    TASK_COMPLEX_MOVE_WANDER                                    = 949,
    TASK_COMPLEX_MOVE_BE_IN_FORMATION                           = 950,
    TASK_COMPLEX_MOVE_CROWD_AROUND_LOCATION                     = 951,
    TASK_COMPLEX_MOVE_CROSS_ROAD_AT_TRAFFIC_LIGHTS              = 952,
    TASK_COMPLEX_MOVE_WAIT_FOR_TRAFFIC                          = 953,
    TASK_COMPLEX_MOVE_GO_TO_POINT_STAND_STILL_ACHIEVE_HEADING   = 955,
    TASK_COMPLEX_MOVE_RETURN_TO_ROUTE                           = 958,
    TASK_COMPLEX_MOVE_GO_TO_SHELTER_AND_WAIT                    = 959,
    TASK_COMPLEX_MOVE_GET_ONTO_MAIN_NAVMESH                     = 960,
    TASK_COMPLEX_MOVE_GO_TO_POINT_RELATIVE_TO_ENTITY_STAND_STILL = 962,
    TASK_COMPLEX_COP_HELICOPTER                                 = 963,
    TASK_COMPLEX_HELICOPTER_STRAFE                              = 964,
    TASK_COMPLEX_USE_MOBILE_PHONE_AND_MOVEMENT                  = 965,
    TASK_COMPLEX_FLEE_AND_DIVE                                  = 966,
    TASK_COMPLEX_GET_OUT_OF_WATER                               = 967,
    TASK_COMPLEX_SEARCH_WANDER_ACTIVE                           = 968,
    TASK_COMPLEX_SEARCH_WANDER_EXPIRED                          = 969,

    // Combat, Cover & Weapons (1003..1934)
    TASK_COMPLEX_DESTROY_CAR                                    = 1003,
    TASK_COMPLEX_DESTROY_CAR_ARMED                              = 1005,
    TASK_SIMPLE_THROW_PROJECTILE                                = 1018,
    TASK_COMPLEX_SEEK_COVER                                     = 1036,
    TASK_COMPLEX_AIM_AND_THROW_PROJECTILE                       = 1038,
    TASK_SIMPLE_PLAYER_AIM_PROJECTILE                           = 1039,
    TASK_COMPLEX_GUN                                            = 1040,
    TASK_SIMPLE_AIM_GUN                                         = 1041,
    TASK_SIMPLE_FIRE_GUN                                        = 1042,
    TASK_SIMPLE_RELOAD_GUN                                      = 1043,
    TASK_COMPLEX_SLIDE_INTO_COVER                               = 1044,
    TASK_COMPLEX_PLAYER_IN_COVER                                = 1046,
    TASK_COMPLEX_GO_INTO_COVER                                  = 1047,
    TASK_COMPLEX_COMBAT_CLOSEST_TARGET_IN_AREA                  = 1048,
    TASK_SIMPLE_NEW_GANG_DRIVE_BY                               = 1049,
    TASK_COMPLEX_COMBAT_ADDITIONAL_TASK                         = 1050,
    TASK_COMPLEX_NEW_USE_COVER                                  = 1054,
    TASK_SIMPLE_PLAY_ANIM_AND_SLIDE_INTO_COVER                  = 1055,
    TASK_COMPLEX_THROW_PROJECTILE                               = 1058,

    // Arrest / Misc / Phone / Combat Subtasks / NM
    TASK_SIMPLE_ARREST_PED                                      = 1100,
    TASK_COMPLEX_ARREST_PED                                     = 1101,
    TASK_SIMPLE_PLAYER_BE_ARRESTED                              = 1108,
    TASK_FINISHED                                               = 1302,
    TASK_COMPLEX_MOVE_ABOUT_INJURED                             = 1310,
    TASK_COMPLEX_REVIVE                                         = 1311,
    TASK_COMPLEX_REACT                                          = 1312,
    TASK_COMPLEX_USE_MOBILE_PHONE                               = 1600,
    TASK_SIMPLE_PHONE_CHAT                                      = 1601,
    TASK_SIMPLE_PHONE_IN                                        = 1602,
    TASK_SIMPLE_PHONE_OUT                                       = 1603,
    TASK_COMPLEX_COMBAT                                         = 1900,
    TASK_COMPLEX_COMBAT_FIRE_SUBTASK                            = 1901,
    TASK_COMPLEX_COMBAT_ADVANCE_SUBTASK                         = 1902,
    TASK_COMPLEX_COMBAT_SEEK_COVER_SUBTASK                      = 1903,
    TASK_COMPLEX_COMBAT_RETREAT_SUBTASK                         = 1904,
    TASK_COMPLEX_COMBAT_CHARGE_SUBTASK                          = 1905,
    TASK_COMPLEX_COMBAT_INVESTIGATE_SUBTASK                     = 1906,
    TASK_COMPLEX_COMBAT_PULL_FROM_CAR_SUBTASK                   = 1907,
    TASK_COMPLEX_COMBAT_PERSUE_IN_CAR_SUBTASK                   = 1908,
    TASK_COMPLEX_COMBAT_BUST_PED                                = 1910,
    TASK_COMPLEX_COMBAT_EXECUTE_PED_SUBTASK                     = 1911,
    TASK_COMPLEX_COMBAT_FLANK_SUBTASK                           = 1913,
    TASK_COMPLEX_SET_AND_GUARD_AREA                             = 1932,
    TASK_COMPLEX_STAND_GUARD                                    = 1933,
    TASK_COMPLEX_SEPERATE                                       = 1934,

    // NaturalMotion (2104..2118)
    TASK_SIMPLE_NM_RELAX                                        = 2104,
    TASK_SIMPLE_NM_BALANCE                                      = 2109,
    TASK_SIMPLE_NM_ON_FIRE                                      = 2111,
    TASK_SIMPLE_BLEND_FROM_NM                                   = 2117,
    TASK_COMPLEX_NM                                             = 2118,

    // Additional Combat / Arrest / Cover / Flee Tasks
    TASK_SIMPLE_SET_CHAR_COMBAT_DECISION_MAKER                  = 200,
    TASK_COMPLEX_WANDER_FLEE                                    = 912,
    TASK_SIMPLE_SET_CHAR_IGNORE_WEAPON_RANGE_FLAG               = 1033,
    TASK_SIMPLE_PLAY_UPPER_COMBAT_ANIM                          = 1051,
    TASK_SIMPLE_COMBAT_ROLL                                     = 1053,
    TASK_SIMPLE_PLAY_ANIM_AND_SLIDE_OUT_OF_COVER                = 1057,
    TASK_SIMPLE_TOGGLE_PED_THREAT_SCANNER                       = 1301,

    // Additional Vehicle / Drive / Door / Boat / NM Tasks
    TASK_SIMPLE_OPEN_DOOR                                       = 317,
    TASK_SIMPLE_CAR_ALIGN                                       = 801,
    TASK_SIMPLE_CAR_OPEN_DOOR_FROM_OUTSIDE                      = 802,
    TASK_SIMPLE_CAR_OPEN_LOCKED_DOOR_FROM_OUTSIDE               = 803,
    TASK_SIMPLE_CAR_CLOSE_DOOR_FROM_INSIDE                      = 805,
    TASK_SIMPLE_CAR_CLOSE_DOOR_FROM_OUTSIDE                     = 806,
    TASK_SIMPLE_CAR_GET_IN                                      = 807,
    TASK_SIMPLE_CAR_SHUFFLE                                     = 808,
    TASK_SIMPLE_CAR_SLOW_DRAG_PED_OUT                           = 820,
    TASK_SIMPLE_CAR_SLOW_BE_DRAGGED_OUT                         = 821,
    TASK_SIMPLE_SET_PED_AS_AUTO_DRIVER                          = 827,
    TASK_SIMPLE_WAIT_UNTIL_PED_IS_OUT_CAR                       = 829,
    TASK_SIMPLE_CREATE_CAR_AND_GET_IN                           = 832,
    TASK_SIMPLE_NM_JUMP_ROLL_FROM_ROAD_VEHICLE                  = 2113,
};

// ============================================================================
// Common Embedded Helpers (4-byte aligned for MSVC x86 layout fidelity)
// ============================================================================
struct TaskVec4 {
    float x;
    float y;
    float z;
    float w;
};
VALIDATE_SIZE(TaskVec4, 0x10);

struct CTaskTimer {
    uint32_t m_nStartTime; // +0x00
    uint32_t m_nInterval;  // +0x04
    bool     m_bStarted;   // +0x08
    bool     m_bStopped;   // +0x09
    uint8_t  m_pad0A[2];   // +0x0A

    void Start(uint32_t durationMs) {
        m_nStartTime = CTimer::ms_nTimeMs;
        m_nInterval  = durationMs;
        m_bStarted   = true;
    }

    void Stop() {
        if (m_bStarted) {
            m_bStopped = true;
            m_nInterval -= (CTimer::ms_nTimeMs - m_nStartTime);
        }
    }

    bool IsOutOfTime() {
        if (!m_bStarted)
            return false;
        if (m_bStopped) {
            m_nStartTime = CTimer::ms_nTimeMs;
            m_bStopped   = false;
        }
        return static_cast<int32_t>(m_nStartTime + m_nInterval) <= static_cast<int32_t>(CTimer::ms_nTimeMs);
    }
};
VALIDATE_SIZE(CTaskTimer, 0x0C);

struct CAnimRequestHelperStub {
    void*   m_pVTable;     // +0x00 (CAnimRequestHelper::`vftable')
    int32_t m_nAnimSlot;   // +0x04
    uint8_t m_pad08[2];    // +0x08
    uint8_t m_nFlags;      // +0x0A (bit 0: loaded/ref held)
    uint8_t m_pad0B;       // +0x0B
};
VALIDATE_SIZE(CAnimRequestHelperStub, 0x0C);

// ============================================================================
// Task Pool Allocation & Abort Helpers (Verified from Section 2/3/5)
// ============================================================================
inline void* TaskPoolAllocRaw() {
    // 0x00439CB0 [r0] -> __thiscall CPoolBase::New(void* pPool)
    return Core::Hook::CallMethod<void*>(0x00439CB0, CTask::ms_pTaskPool());
}

template <typename T>
inline T* TaskPoolAlloc() {
    return static_cast<T*>(TaskPoolAllocRaw());
}

inline void TaskPoolFree(void* pTask) {
    // 0x00448300 [r4] -> __thiscall CPool::Delete(void* pPool, void* pElem)
    Core::Hook::CallMethod<void>(0x00448300, CTask::ms_pTaskPool(), pTask);
}

inline bool TryAbortTask(CTask* pTask, CPed* pPed, int32_t priority, const CEvent* pEvent) {
    // 0x00438870 [rC] -> __thiscall CTask::MakeAbortableWrapper
    return Core::Hook::CallMethod<bool>(0x00438870, pTask, pPed, priority, pEvent);
}

inline bool AbortSubTaskIfActive(CTask* pSubTask, CPed* pPed, int32_t priority, const CEvent* pEvent) {
    if (!pSubTask)
        return true;
    if ((pSubTask->m_nFlags & 1u) != 0)
        return true;
    if (pSubTask->MakeAbortable(pPed, priority, pEvent)) {
        pSubTask->m_nFlags |= 2u;
        return true;
    }
    return false;
}

inline float RandUnitFloat() {
    // Matches MSVC 2008 CRT rand() / 32767.0f (0.000030518509f)
    return static_cast<float>(Core::GameCRT::Rand()) * 0.000030518509f;
}

inline float RandUnitFloat32768() {
    // Matches (uint16_t)rand() / 32768.0f (0.000030517578f)
    return static_cast<float>(static_cast<uint16_t>(Core::GameCRT::Rand())) * 0.000030517578f;
}
