#pragma once

#include <cstddef>
#include <cstdint>

#include "Game/Vehicle.h"

struct TrainVec3
{
    float x;
    float y;
    float z;
};

struct alignas(16) TrainVec4
{
    float x;
    float y;
    float z;
    float w;
};

struct alignas(16) TrainMatrix34
{
    TrainVec4 right;
    TrainVec4 up;
    TrainVec4 at;
    TrainVec4 pos;
};

struct TrainTrackNode
{
    int16_t  x;
    int16_t  y;
    int16_t  z;
    uint16_t distance;
    uint16_t unk08;
    uint8_t  stationFlag;
    uint8_t  pad0B;
};

struct TrainDoorSlot
{
    uint8_t data[0x34];
};

static_assert(sizeof(TrainVec3) == 0x0C, "TrainVec3 size mismatch");
static_assert(sizeof(TrainVec4) == 0x10, "TrainVec4 size mismatch");
static_assert(sizeof(TrainMatrix34) == 0x40, "TrainMatrix34 size mismatch");
static_assert(sizeof(TrainTrackNode) == 0x0C, "TrainTrackNode size mismatch");
static_assert(sizeof(TrainDoorSlot) == 0x34, "TrainDoorSlot size mismatch");
static_assert(sizeof(CVehicle) == 0x1350, "CVehicle base size mismatch");

class CTrain : public CVehicle
{
public:
    static constexpr uintptr_t kVTableAddr = 0x00D78D4Cu;

    int32_t       m_nVehicleType;         // +0x1350 (3 = train)
    int32_t       m_nVehicleSubType;      // +0x1354 (3 = train)
    uint8_t       m_pad1358[8];           // +0x1358
    TrainDoorSlot m_doors[6];             // +0x1360..+0x1498
    uint8_t       m_pad1498[8];           // +0x1498
    TrainVec4     m_vecTrainMoveSpeed;    // +0x14A0
    TrainMatrix34 m_prevMatrix;           // +0x14B0
    float         m_fTrainSpeed;          // +0x14F0
    float         m_fTrackPos;            // +0x14F4
    float         m_fCarriageOffset;      // +0x14F8
    float         m_fAcceleration;        // +0x14FC
    float         m_fBraking;             // +0x1500
    float         m_fSparkIntensity;      // +0x1504
    float         m_fCableCarPitch;       // +0x1508
    int32_t       m_nCurrentTrackNode;    // +0x150C
    uint32_t      m_nStationTimer;        // +0x1510
    int32_t       m_nStationState;        // +0x1514
    uint32_t      m_nCreationTime;        // +0x1518
    uint32_t      m_nUnk151C;             // +0x151C
    CTrain*       m_pPrevCarriage;        // +0x1520
    CTrain*       m_pNextCarriage;        // +0x1524
    uint16_t      m_nUnk1528;             // +0x1528
    uint16_t      m_nPad152A;             // +0x152A
    int32_t       m_nNextStation;         // +0x152C
    int32_t       m_nPrevStation;         // +0x1530
    uint8_t       m_nTrainFlags0;         // +0x1534
    uint8_t       m_nTrainFlags1;         // +0x1535
    uint8_t       m_nTrainFlags2;         // +0x1536
    uint8_t       m_nTrackIndex;          // +0x1537
    uint8_t       m_nPassengerState;      // +0x1538
    uint8_t       m_nPassengerCounts;     // +0x1539
    uint16_t      m_nPad153A;             // +0x153A
    uint32_t      m_nRumbleTimer;         // +0x153C

    CTrain() = delete;
    ~CTrain() = delete;

    static void InjectHooks();

    // Virtual / member methods (hooked)
    int32_t    ReturnOneStub(int32_t a1, int32_t a2, int32_t a3);                              // 0x00948FD0 (VTable)
    float      GetHeightAboveRoad();                                                           // 0x00948FE0 (VTable)
    int32_t    CountCarriagesBehind();                                                         // 0x00949390
    CTrain*    SetDoorsSide(bool rightSide);                                                   // 0x009493B0
    TrainVec3* GetTrainMoveSpeed(TrainVec3* outSpeed);                                         // 0x00949420
    void       InitDoors();                                                                    // 0x00949450
    uint8_t    SetStopAtStations(bool stop);                                                   // 0x00949800
    int32_t    GetCurrentStationIndex();                                                       // 0x00949860
    const char* GetStationName(int32_t stationIndex);                                          // 0x00949880
    bool       HasSeatedPedNotExiting();                                                       // 0x009498C0
    void       PopulateCarriagePeds(int32_t* pMaxPedsToCreate);                                // 0x009499A0
    void       TriggerPadShake(int32_t durationMs);                                            // 0x00949AF0
    int32_t    IsEngineRunningAndMoving();                                                     // 0x00949B70
    void       ProcessInteriorLights();                                                        // 0x00949EB0
    void       ClearExitingPassengers();                                                       // 0x0094B120
    void       SnapToTrack();                                                                  // 0x0094B470
    float*     FindNextStationDist(bool forward, float trackPos, float* outDist, int32_t* outIdx); // 0x0094B7D0
    int32_t    GetNextStationIndex();                                                          // 0x0094B9C0
    int32_t    GetTimeToNextStationMs();                                                       // 0x0094BA20
    void*      CreateNetworkObject(int32_t a2, int32_t a3, uint8_t a4, uint8_t a5, int32_t a6); // 0x0094BB60
    void       ProcessBoardingPeds();                                                          // 0x0094BE90
    CTrain*    ScalarDeletingDtor(uint8_t flags);                                              // 0x0094CE40

    // Static methods (hooked)
    static void    __cdecl   Shutdown();                                                       // 0x00949170
    static void    __cdecl   FindTrackNodeForDistance(int32_t* pCurrNode, uint32_t* pNextNode, float trackPos, uint32_t numNodes, float trackLength, const TrainTrackNode* pNodes); // 0x00949240
    static uint8_t __cdecl   SetRandomTrainsDisabled(uint8_t disabled);                        // 0x00949590
    static CTrain* __cdecl   SetTrainSpeed(CTrain* train, float speed);                        // 0x00949610
    static void    __cdecl   SetTrainCruiseSpeed(CTrain* train, float speed);                  // 0x00949640
    static CTrain* __cdecl   GetRearCarriage(CTrain* train);                                   // 0x00949670
    static CTrain* __cdecl   GetEngine(CTrain* train);                                         // 0x00949690
    static CTrain* __cdecl   GetCarriage(CTrain* train, uint8_t index);                        // 0x009496B0
    static int32_t __cdecl   FindClosestTrackNode(const TrainVec3* pos, int32_t* outTrackIndex); // 0x009496E0
    static void    __cdecl   ReadTracksDat();                                                  // 0x0094A700
    static bool    __cdecl   SmoothTrackCorner(int32_t prevNode, int32_t currNode, int32_t nextNode, const TrainTrackNode* pNodes, float distFromCorner, TrainVec3* outPos, float smoothRadius); // 0x0094AA00
    static void    __cdecl   ReleaseMissionTrains();                                           // 0x0094B250
    static bool    __cdecl   IsPositionValidForTrackSpawn(const TrainVec3* pos, int32_t trackIndex, int32_t nodeIndex); // 0x0094B2C0
    static void    __cdecl   SetTrainMatrixAndSnap(CTrain* train, const void* matOrPos);       // 0x0094B7B0
    static uint8_t __stdcall GetClosestStationPlatformSide(int32_t trackIndex, float trackPos); // 0x0094B8F0
    static void    __cdecl   CalcPositionOnTrack(float trackPos, int32_t nodeA, int32_t nodeB, const TrainTrackNode* pNodes, int32_t numNodes, float trackLen, TrainVec3* outPos, float smoothRadius); // 0x0094BBB0
    static void    __cdecl   SkipToNextStation(CTrain* train);                                 // 0x0094CCB0
    static void    __cdecl   InitTunnels();                                                    // 0x0094E0B0
    static void    __cdecl   AddTunnelBox(float minX, float minY, float minZ, float maxX, float maxY, float maxZ); // 0x0094E0C0

private:
    // LTCG PreserveEdx thunks for 0x00949690 and 0x00949860
    static int32_t __fastcall GetCurrentStationIndex_Impl(CTrain* self);
    static void               GetEngine_PreserveEdx_Thunk();
    static void               GetCurrentStationIndex_PreserveEdx_Thunk();

    // Base CVehicle/CEntity field accessors (exact verified offsets)
    uint8_t*             BaseBytes() noexcept { return reinterpret_cast<uint8_t*>(this); }
    const uint8_t*       BaseBytes() const noexcept { return reinterpret_cast<const uint8_t*>(this); }
    TrainMatrix34*       GetEntityMatrix() noexcept { return *reinterpret_cast<TrainMatrix34**>(BaseBytes() + 0x20); }
    const TrainMatrix34* GetEntityMatrix() const noexcept { return *reinterpret_cast<TrainMatrix34* const*>(BaseBytes() + 0x20); }
    int16_t              GetEntityModelIndex() const noexcept { return *reinterpret_cast<const int16_t*>(BaseBytes() + 0x2E); }
    int8_t               GetEntityInteriorIndex() const noexcept { return *reinterpret_cast<const int8_t*>(BaseBytes() + 0x40); }
    uint32_t             GetEntityInteriorHash() const noexcept { return *reinterpret_cast<const uint32_t*>(BaseBytes() + 0x48); }
    uintptr_t*           GetVTable() const noexcept { return *reinterpret_cast<uintptr_t* const*>(BaseBytes()); }
};

static_assert(sizeof(CTrain) == 0x1540, "CTrain size mismatch");
static_assert(offsetof(CTrain, m_nVehicleType) == 0x1350, "CTrain::m_nVehicleType offset mismatch");
static_assert(offsetof(CTrain, m_nVehicleSubType) == 0x1354, "CTrain::m_nVehicleSubType offset mismatch");
static_assert(offsetof(CTrain, m_doors) == 0x1360, "CTrain::m_doors offset mismatch");
static_assert(offsetof(CTrain, m_vecTrainMoveSpeed) == 0x14A0, "CTrain::m_vecTrainMoveSpeed offset mismatch");
static_assert(offsetof(CTrain, m_prevMatrix) == 0x14B0, "CTrain::m_prevMatrix offset mismatch");
static_assert(offsetof(CTrain, m_fTrainSpeed) == 0x14F0, "CTrain::m_fTrainSpeed offset mismatch");
static_assert(offsetof(CTrain, m_fTrackPos) == 0x14F4, "CTrain::m_fTrackPos offset mismatch");
static_assert(offsetof(CTrain, m_fCarriageOffset) == 0x14F8, "CTrain::m_fCarriageOffset offset mismatch");
static_assert(offsetof(CTrain, m_nCurrentTrackNode) == 0x150C, "CTrain::m_nCurrentTrackNode offset mismatch");
static_assert(offsetof(CTrain, m_pPrevCarriage) == 0x1520, "CTrain::m_pPrevCarriage offset mismatch");
static_assert(offsetof(CTrain, m_pNextCarriage) == 0x1524, "CTrain::m_pNextCarriage offset mismatch");
static_assert(offsetof(CTrain, m_nTrainFlags0) == 0x1534, "CTrain::m_nTrainFlags0 offset mismatch");
static_assert(offsetof(CTrain, m_nTrainFlags1) == 0x1535, "CTrain::m_nTrainFlags1 offset mismatch");
static_assert(offsetof(CTrain, m_nTrackIndex) == 0x1537, "CTrain::m_nTrackIndex offset mismatch");
static_assert(offsetof(CTrain, m_nPassengerCounts) == 0x1539, "CTrain::m_nPassengerCounts offset mismatch");
static_assert(offsetof(CTrain, m_nRumbleTimer) == 0x153C, "CTrain::m_nRumbleTimer offset mismatch");

// Neighboring TU (0x0094E200..0x0094F004): Matrix34 / CSimpleIkManager / CIkManager / CTaskSimpleIK (Rule 7)
namespace IkAux
{
    void InjectHooks();

    const TrainMatrix34* __fastcall Matrix34_Multiply3x3(TrainMatrix34* self, void* edx, const TrainMatrix34* rhs);          // 0x0094E200
    void*                __fastcall SimpleIk_SetUnk10(uint8_t* self, void* edx, void* value);                                // 0x0094E4C0
    uint32_t             __fastcall IkMgr_SetAimConstraint(uint8_t* self, void* edx, float a2, float a3, uint32_t flags);    // 0x0094E4D0
    int32_t              __fastcall IkMgr_SetSlot(uint8_t* self, void* edx, void* task, int32_t slot);                       // 0x0094E750
    void*                __fastcall IkMgr_GetSlot(uint8_t* self, void* edx, int32_t slot);                                   // 0x0094E760
    void                 __fastcall IkMgr_ClearPrimarySlot(uint8_t* self, void* edx);                                        // 0x0094E770
    bool                 __fastcall IkMgr_IsSlotActive(uint8_t* self, void* edx, int32_t slot);                              // 0x0094E790
    void*                __fastcall IkMgr_GetSlotTargetEntity(uint8_t* self, void* edx, int32_t slot);                       // 0x0094E7B0
    bool                 __fastcall IkMgr_IsPrimarySlotActive(uint8_t* self, void* edx);                                     // 0x0094E7D0
    void*                __fastcall IkMgr_GetPrimarySlotTargetEntity(uint8_t* self, void* edx);                              // 0x0094E7E0
    void                 __cdecl    ClampVectorComponents(TrainVec3* vec, const TrainVec3* minVec, const TrainVec3* maxVec); // 0x0094E7F0
    uint8_t              __fastcall IkMgr_SetAimAngles(uint8_t* self, void* edx, float yaw, float pitch, int32_t unused1, int32_t unused2); // 0x0094E860
    void                 __fastcall IkMgr_ResetHeadLookLimits(uint8_t* self, void* edx, int32_t unused);                     // 0x0094E890
    void                 __fastcall TaskSimpleIK_ResetBlendFlag(uint8_t* self, void* edx, int32_t unused);                   // 0x0094EA70
    int32_t              __fastcall TaskSimpleIK_StartBlendIn(uint8_t* self, void* edx, int32_t blendTime);                  // 0x0094EA80
    int32_t              __fastcall TaskSimpleIK_StartBlendOut(uint8_t* self, void* edx, int32_t blendTime);                 // 0x0094EAA0
    float                __cdecl    ApproachFloat(float current, float target, float maxDelta);                              // 0x0094EAC0
    void                 __fastcall IkMgr_ResetArmBlendState(uint8_t* self, void* edx);                                      // 0x0094EB30
    void                 __fastcall IkMgr_SetMinPitchLimit(uint8_t* self, void* edx, float limit);                           // 0x0094ECE0
    void                 __fastcall IkMgr_SetMaxPitchLimit(uint8_t* self, void* edx, float limit);                           // 0x0094ED10
    TrainVec3*           __fastcall ExtractEulerAngles(const TrainMatrix34* self, void* edx, TrainVec3* outAngles);          // 0x0094ED40
} // namespace IkAux
