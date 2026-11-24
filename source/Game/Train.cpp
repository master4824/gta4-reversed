#include "Game/Train.h"

#include <Windows.h>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "Core/Hook.h"

namespace
{
    constexpr uintptr_t kTextSectionMin = 0x00401000u;
    constexpr uintptr_t kTextSectionMax = 0x00D40000u;
    constexpr size_t    kMaxVTableSlots = 160u;

    constexpr float kTrackCoordScaleXY  = 0.125f;
    constexpr float kTrackCoordScaleZ   = 0.03125f;
    constexpr float kTrackDistScale     = 1.0f / 3.0f;
    constexpr float kPi                 = 3.1415927f;
    constexpr float kTwoPi              = 6.2831855f;

    struct TrainPoolRaw
    {
        uint8_t* objects;
        uint8_t* flags;
        int32_t  size;
        int32_t  elemSize;
    };

    struct TunnelBox
    {
        TrainVec4 minPt;
        TrainVec4 maxPt;
    };
    static_assert(sizeof(TunnelBox) == 0x20, "TunnelBox size mismatch");

    // Global data addresses verified directly from x86 disassembly
    constexpr uintptr_t kModelInfoPtrsAddr       = 0x015F73B0u;
    constexpr uintptr_t kTrackNodePtrsAddr       = 0x015BE4BCu; // TrainTrackNode*[12]
    constexpr uintptr_t kTrackNodeCountsAddr     = 0x015BE48Cu; // int32_t[12]
    constexpr uintptr_t kTrackLengthsAddr        = 0x015BD4D8u; // float[12]
    constexpr uintptr_t kTrackStationCountsAddr  = 0x015BD908u; // int32_t[12]
    constexpr uintptr_t kTrackStationCoordsAddr  = 0x015BE4F0u; // TrainVec4[12][20]
    constexpr uintptr_t kTrackStationDistsAddr   = 0x015BDD00u; // float[12][20]
    constexpr uintptr_t kTrackStationSidesAddr   = 0x015BD3E8u; // uint8_t[12][20]
    constexpr uintptr_t kTrackStationNamesAddr   = 0x015BE0C8u; // uint8_t*[4][20]
    constexpr uintptr_t kTrackStationNodesAddr   = 0x015BD940u; // int32_t[4][20]
    constexpr uintptr_t kRandomTrainsDisabled    = 0x015BE0C0u;
    constexpr uintptr_t kVehiclePoolPtrAddr      = 0x01619240u;
    constexpr uintptr_t kNetworkMgrPtrAddr       = 0x018A83A8u;
    constexpr uintptr_t kTaskPoolPtrAddr         = 0x0164B01Cu;
    constexpr uintptr_t kTimerMsAddr             = 0x011DDE74u;
    constexpr uintptr_t kStationTextMgrAddr      = 0x01716F74u;
    constexpr uintptr_t kPedPopMgrAddr           = 0x01354040u;
    constexpr uintptr_t kTunnelCountAddr         = 0x015BF400u;
    constexpr uintptr_t kTunnelBoxesAddr         = 0x015BF410u;

    inline uint8_t** GetModelInfoPtrs() noexcept
    {
        return reinterpret_cast<uint8_t**>(Core::Rebase(kModelInfoPtrsAddr));
    }

    inline TrainTrackNode** GetTrackNodePtrs() noexcept
    {
        return reinterpret_cast<TrainTrackNode**>(Core::Rebase(kTrackNodePtrsAddr));
    }

    inline int32_t* GetTrackNodeCounts() noexcept
    {
        return reinterpret_cast<int32_t*>(Core::Rebase(kTrackNodeCountsAddr));
    }

    inline float* GetTrackLengths() noexcept
    {
        return reinterpret_cast<float*>(Core::Rebase(kTrackLengthsAddr));
    }

    inline int32_t* GetTrackStationCounts() noexcept
    {
        return reinterpret_cast<int32_t*>(Core::Rebase(kTrackStationCountsAddr));
    }

    inline TrainVec4* GetTrackStationCoords() noexcept
    {
        return reinterpret_cast<TrainVec4*>(Core::Rebase(kTrackStationCoordsAddr));
    }

    inline float* GetTrackStationDists() noexcept
    {
        return reinterpret_cast<float*>(Core::Rebase(kTrackStationDistsAddr));
    }

    inline uint8_t* GetTrackStationSides() noexcept
    {
        return reinterpret_cast<uint8_t*>(Core::Rebase(kTrackStationSidesAddr));
    }

    inline uint8_t** GetTrackStationNames() noexcept
    {
        return reinterpret_cast<uint8_t**>(Core::Rebase(kTrackStationNamesAddr));
    }

    template <typename Ret, typename Self, typename... Args>
    inline Ret CallVTable(uintptr_t runtimeFnAddr, Self* self, Args... args)
    {
        using Fn = Ret(__thiscall*)(Self*, Args...);
        return reinterpret_cast<Fn>(runtimeFnAddr)(self, args...);
    }

    template <typename T>
    uintptr_t FuncToAddress(T fn) noexcept
    {
        static_assert(sizeof(T) == sizeof(uintptr_t), "Pointer-to-member must be single-inheritance size");
        uintptr_t addr = 0;
        std::memcpy(&addr, &fn, sizeof(uintptr_t));
        return addr;
    }

    bool PatchTrainVTableEntry(uintptr_t originalAddr, uintptr_t replacementAddr)
    {
        auto* vtable = reinterpret_cast<uintptr_t*>(Core::Rebase(CTrain::kVTableAddr));
        bool patched = false;

        for (size_t i = 0; i < kMaxVTableSlots; ++i)
        {
            const uintptr_t entry = vtable[i];
            if (entry == 0u || entry < Core::Rebase(kTextSectionMin) || entry >= Core::Rebase(kTextSectionMax))
            {
                break;
            }
            if (entry == Core::Rebase(originalAddr))
            {
                DWORD oldProtect = 0;
                if (VirtualProtect(&vtable[i], sizeof(uintptr_t), PAGE_READWRITE, &oldProtect) != 0)
                {
                    vtable[i] = replacementAddr;
                    VirtualProtect(&vtable[i], sizeof(uintptr_t), oldProtect, &oldProtect);
                    patched = true;
                }
            }
        }

        return patched;
    }

    bool IsSeatedPedActiveAndNotExiting(uint8_t* ped, const CTrain* carriage)
    {
        if (ped == nullptr)
        {
            return false;
        }
        if (ped[0x219] == 0u)
        {
            return false;
        }
        if ((*reinterpret_cast<const uint32_t*>(ped + 0x26C) & 4u) == 0u)
        {
            return false;
        }
        if (*reinterpret_cast<const CTrain* const*>(ped + 0xB40) != carriage)
        {
            return false;
        }

        uint8_t* intelligence = *reinterpret_cast<uint8_t**>(ped + 0x224);
        uint8_t* taskMgr = intelligence + 0x2E0;
        if (Core::Hook::CallMethod<bool>(0x00426910u, taskMgr, 0x2DE, 0))
        {
            return false;
        }
        if (Core::Hook::CallMethod<bool>(0x00426910u, taskMgr, 0x2E2, 0))
        {
            return false;
        }
        return true;
    }
} // namespace

// ============================================================================
// CTrain — LTCG PreserveEdx Naked Thunks
// (0x0094B9C0 relies on edx surviving calls to 0x00949690 and 0x00949860)
// ============================================================================

int32_t __fastcall CTrain::GetCurrentStationIndex_Impl(CTrain* self)
{
    return self->GetCurrentStationIndex();
}

__declspec(naked) void CTrain::GetEngine_PreserveEdx_Thunk()
{
    __asm
    {
        push edx
        push dword ptr [esp + 8]
        call CTrain::GetEngine
        add  esp, 4
        pop  edx
        ret
    }
}

__declspec(naked) void CTrain::GetCurrentStationIndex_PreserveEdx_Thunk()
{
    __asm
    {
        push edx
        call CTrain::GetCurrentStationIndex_Impl
        pop  edx
        ret
    }
}

// ============================================================================
// CTrain — Member & Static Method Implementations
// ============================================================================

// 0x00948FD0 (8-byte ICF virtual stub — patched via CTrain vtable only)
int32_t CTrain::ReturnOneStub(int32_t a1, int32_t a2, int32_t a3)
{
    (void)a1;
    (void)a2;
    (void)a3;
    return 1;
}

// 0x00948FE0 (Virtual — returns -m_vBoundCentre.z)
float CTrain::GetHeightAboveRoad()
{
    const int32_t modelIdx = static_cast<int32_t>(GetEntityModelIndex());
    const uint8_t* modelInfo = GetModelInfoPtrs()[modelIdx];
    const float boundCentreZ = *reinterpret_cast<const float*>(modelInfo + 0x28);
    return boundCentreZ * -1.0f;
}

// 0x00949170
void __cdecl CTrain::Shutdown()
{
    TrainTrackNode** trackPtrs = GetTrackNodePtrs();
    for (int32_t i = 0; i < 12; ++i)
    {
        if (trackPtrs[i] != nullptr)
        {
            Core::Hook::Call<void>(0x005B1C10u, trackPtrs[i]);
        }
        trackPtrs[i] = nullptr;
    }
}

// 0x00949240 (Verified __cdecl; caller 0x0094D917 ignores xmm0 and cleans 0x18 bytes)
void __cdecl CTrain::FindTrackNodeForDistance(
    int32_t* pCurrNode,
    uint32_t* pNextNode,
    float trackPos,
    uint32_t numNodes,
    float trackLength,
    const TrainTrackNode* pNodes)
{
    uint32_t currIdx = static_cast<uint32_t>(*pCurrNode);
    uint32_t nextIdx = currIdx + 1u;
    float currDist = static_cast<float>(pNodes[currIdx].distance) * kTrackDistScale;
    float nextDist = 0.0f;

    *pNextNode = nextIdx;
    if (nextIdx < numNodes)
    {
        nextDist = static_cast<float>(pNodes[nextIdx].distance) * kTrackDistScale;
    }
    else
    {
        *pNextNode = 0u;
        nextDist = trackLength;
    }

    for (;;)
    {
        if (currDist <= trackPos && trackPos <= nextDist)
        {
            return;
        }

        uint32_t candidate = 0u;
        if (currDist > trackPos)
        {
            candidate = static_cast<uint32_t>(*pCurrNode) + numNodes - 1u;
        }
        else
        {
            candidate = static_cast<uint32_t>(*pCurrNode) + 1u;
        }

        currIdx = candidate % numNodes;
        *pCurrNode = static_cast<int32_t>(currIdx);
        currDist = static_cast<float>(pNodes[currIdx].distance) * kTrackDistScale;

        nextIdx = currIdx + 1u;
        *pNextNode = nextIdx;
        if (nextIdx < numNodes)
        {
            nextDist = static_cast<float>(pNodes[nextIdx].distance) * kTrackDistScale;
        }
        else
        {
            *pNextNode = 0u;
            nextDist = trackLength;
        }
    }
}

// 0x00949390
int32_t CTrain::CountCarriagesBehind()
{
    int32_t count = 0;
    for (CTrain* cur = m_pNextCarriage; cur != nullptr; cur = cur->m_pNextCarriage)
    {
        ++count;
    }
    return count;
}

// 0x009493B0
CTrain* CTrain::SetDoorsSide(bool rightSide)
{
    const uint8_t sideBit = static_cast<uint8_t>((rightSide ? 1u : 0u) << 4);
    m_nTrainFlags1 = static_cast<uint8_t>((m_nTrainFlags1 & 0xEFu) | sideBit);

    CTrain* cur = m_pNextCarriage;
    while (cur != nullptr)
    {
        cur->m_nTrainFlags1 = static_cast<uint8_t>((cur->m_nTrainFlags1 & 0xEFu) | sideBit);
        cur = cur->m_pNextCarriage;
    }
    return cur;
}

// 0x00949420
TrainVec3* CTrain::GetTrainMoveSpeed(TrainVec3* outSpeed)
{
    outSpeed->x = m_vecTrainMoveSpeed.x;
    outSpeed->y = m_vecTrainMoveSpeed.y;
    outSpeed->z = m_vecTrainMoveSpeed.z;
    return outSpeed;
}

// 0x00949450 (Disassembly fix: sub_A5DE20 is __thiscall on &m_doors[doorCount])
void CTrain::InitDoors()
{
    auto*& doorArrayPtr = *reinterpret_cast<TrainDoorSlot**>(BaseBytes() + 0xFD8);
    auto&  doorCount    = *reinterpret_cast<int32_t*>(BaseBytes() + 0xFDC);

    doorArrayPtr = &m_doors[0];
    doorCount = 0;

    auto getBoneId = [this](int32_t boneSlot) -> int32_t
    {
        const uint8_t* modelInfo = GetModelInfoPtrs()[static_cast<int32_t>(GetEntityModelIndex())];
        const int32_t* boneTable = *reinterpret_cast<const int32_t* const*>(modelInfo + 0xCC);
        return boneTable[boneSlot];
    };

    if (getBoneId(5) > -1)
    {
        Core::Hook::CallMethod<void>(0x00A5DE20u, &m_doors[0], this, 5, 0.7f, 0.0f, 4);
        ++doorCount;
    }
    if (getBoneId(7) > -1)
    {
        Core::Hook::CallMethod<void>(0x00A5DE20u, &doorArrayPtr[doorCount], this, 7, 0.7f, 0.0f, 4);
        ++doorCount;
    }
    if (getBoneId(6) > -1)
    {
        Core::Hook::CallMethod<void>(0x00A5DE20u, &doorArrayPtr[doorCount], this, 6, -0.7f, 0.0f, 4);
        ++doorCount;
    }
    if (getBoneId(8) > -1)
    {
        Core::Hook::CallMethod<void>(0x00A5DE20u, &doorArrayPtr[doorCount], this, 8, -0.7f, 0.0f, 4);
        ++doorCount;
    }
}

// 0x00949590
uint8_t __cdecl CTrain::SetRandomTrainsDisabled(uint8_t disabled)
{
    *reinterpret_cast<uint8_t*>(Core::Rebase(kRandomTrainsDisabled)) = disabled;
    return disabled;
}

// 0x00949610
CTrain* __cdecl CTrain::SetTrainSpeed(CTrain* train, float speed)
{
    train->m_fTrainSpeed = speed;
    if ((train->m_nTrainFlags0 & 0x40u) == 0u)
    {
        train->m_fTrainSpeed = -0.0f - speed;
    }
    return train;
}

// 0x00949640
void __cdecl CTrain::SetTrainCruiseSpeed(CTrain* train, float speed)
{
    const uint8_t cruiseSpeed = static_cast<uint8_t>(static_cast<int32_t>(speed));
    train->BaseBytes()[0xEBF] = cruiseSpeed;

    uint8_t* netObj = Core::Hook::Call<uint8_t*>(0x00A26FC0u, train);
    if (netObj != nullptr)
    {
        netObj[0x27] = cruiseSpeed;
    }
}

// 0x00949670
CTrain* __cdecl CTrain::GetRearCarriage(CTrain* train)
{
    CTrain* result = train;
    for (CTrain* cur = train->m_pNextCarriage; cur != nullptr; cur = cur->m_pNextCarriage)
    {
        result = cur;
    }
    return result;
}

// 0x00949690
CTrain* __cdecl CTrain::GetEngine(CTrain* train)
{
    CTrain* result = train;
    for (CTrain* cur = train->m_pPrevCarriage; cur != nullptr; cur = cur->m_pPrevCarriage)
    {
        result = cur;
    }
    return result;
}

// 0x009496B0
CTrain* __cdecl CTrain::GetCarriage(CTrain* train, uint8_t index)
{
    CTrain* cur = train;
    for (uint8_t i = 0; i < index; ++i)
    {
        cur = cur->m_pNextCarriage;
        if (cur == nullptr)
        {
            return nullptr;
        }
    }
    return cur;
}

// 0x009496E0
int32_t __cdecl CTrain::FindClosestTrackNode(const TrainVec3* pos, int32_t* outTrackIndex)
{
    float bestDist = 99999.898f;
    int32_t bestNode = 0;

    const int32_t* nodeCounts = GetTrackNodeCounts();
    TrainTrackNode* const* trackPtrs = GetTrackNodePtrs();

    for (int32_t trackIdx = 0; trackIdx < 6; ++trackIdx)
    {
        const int32_t count = nodeCounts[trackIdx];
        const TrainTrackNode* nodes = trackPtrs[trackIdx];
        for (int32_t nodeIdx = 0; nodeIdx < count; ++nodeIdx)
        {
            const float dx = pos->x - static_cast<float>(nodes[nodeIdx].x) * kTrackCoordScaleXY;
            const float dy = pos->y - static_cast<float>(nodes[nodeIdx].y) * kTrackCoordScaleXY;
            const float dz = pos->z - static_cast<float>(nodes[nodeIdx].z) * kTrackCoordScaleZ;
            const float dist = std::sqrt(dy * dy + dx * dx + dz * dz);
            if (dist < bestDist)
            {
                bestDist = dist;
                bestNode = nodeIdx;
                *outTrackIndex = trackIdx;
            }
        }
    }

    return bestNode;
}

// 0x00949800
uint8_t CTrain::SetStopAtStations(bool stop)
{
    const uint8_t value = static_cast<uint8_t>((stop ? 0x80u : 0x00u) | (m_nTrainFlags0 & 0x7Fu));
    m_nTrainFlags0 = value;
    return value;
}

// 0x00949860
int32_t CTrain::GetCurrentStationIndex()
{
    if ((m_nTrainFlags0 & 8u) != 0u)
    {
        return *reinterpret_cast<const int32_t*>(BaseBytes() + 0xD48);
    }
    CTrain* engine = GetEngine(this);
    return *reinterpret_cast<const int32_t*>(engine->BaseBytes() + 0xD48);
}

// 0x00949880 (Disassembly fix: sub_CE38F0 is __thiscall on unk_1716F74)
const char* CTrain::GetStationName(int32_t stationIndex)
{
    if (stationIndex > -1)
    {
        const int32_t trackIdx = static_cast<int32_t>(m_nTrackIndex);
        if (stationIndex < GetTrackStationCounts()[trackIdx])
        {
            const uint8_t* entry = GetTrackStationNames()[20 * trackIdx + stationIndex];
            if (entry != nullptr)
            {
                const uint32_t hash = *reinterpret_cast<const uint32_t*>(entry + 1);
                return Core::Hook::CallMethod<const char*>(
                    0x00CE38F0u,
                    reinterpret_cast<void*>(Core::Rebase(kStationTextMgrAddr)),
                    hash);
            }
        }
    }
    return nullptr;
}

// 0x009498C0 (Disassembly fix: sub_426910 is __thiscall on task manager)
bool CTrain::HasSeatedPedNotExiting()
{
    for (CTrain* cur = this; cur != nullptr; cur = cur->m_pNextCarriage)
    {
        uint8_t* driver = *reinterpret_cast<uint8_t**>(cur->BaseBytes() + 0xFA0);
        if (IsSeatedPedActiveAndNotExiting(driver, cur))
        {
            return true;
        }

        uint8_t** passengers = reinterpret_cast<uint8_t**>(cur->BaseBytes() + 0xFA4);
        for (int32_t seat = 0; seat < 3; ++seat)
        {
            if (IsSeatedPedActiveAndNotExiting(passengers[seat], cur))
            {
                return true;
            }
        }
    }
    return false;
}

// 0x009499A0 (Disassembly fix: sub_8F2210 is __thiscall on unk_1354040 with 0 stack args)
void CTrain::PopulateCarriagePeds(int32_t* pMaxPedsToCreate)
{
    const uint16_t rawRand = static_cast<uint16_t>(Core::Hook::Call<int32_t>(0x00D0D21Au) & 0xFFFF);
    int32_t remainingInCarriage = static_cast<int32_t>(
        (static_cast<float>(rawRand) * (1.0f / 32768.0f)) * 3.0f);

    if (!Core::Hook::CallMethod<bool>(0x008F2210u, reinterpret_cast<void*>(Core::Rebase(kPedPopMgrAddr))))
    {
        return;
    }
    if (*pMaxPedsToCreate <= 0)
    {
        return;
    }

    auto*& driverSlot = *reinterpret_cast<void**>(BaseBytes() + 0xFA0);
    if (driverSlot == nullptr)
    {
        const int32_t r = Core::Hook::Call<int32_t>(0x00D0D21Au);
        if (static_cast<float>(r) * (1.0f / 32767.0f) < 0.7f)
        {
            driverSlot = Core::Hook::Call<void*>(0x009FBC30u, this, 1, 0, 0, 1, 0);
            --remainingInCarriage;
            --(*pMaxPedsToCreate);
            if (*pMaxPedsToCreate <= 0)
            {
                return;
            }
        }
    }

    void** passengers = reinterpret_cast<void**>(BaseBytes() + 0xFA4);
    for (int32_t seat = 0; seat < 3; ++seat)
    {
        if (remainingInCarriage <= 0)
        {
            break;
        }
        if (passengers[seat] == nullptr)
        {
            const int32_t r = Core::Hook::Call<int32_t>(0x00D0D21Au);
            if (static_cast<float>(r) * (1.0f / 32767.0f) < 0.7f)
            {
                passengers[seat] = Core::Hook::Call<void*>(0x009FBC30u, this, 0, seat, 0, 1, 0);
                --remainingInCarriage;
                --(*pMaxPedsToCreate);
                if (*pMaxPedsToCreate <= 0)
                {
                    break;
                }
            }
        }
    }
}

// 0x00949AF0
void CTrain::TriggerPadShake(int32_t durationMs)
{
    const bool inThisCarriage = Core::Hook::CallMethod<bool>(0x00949300u, this);
    const bool inThisTrain    = Core::Hook::CallMethod<bool>(0x00949330u, this);

    float intensity = 0.0f;
    if (inThisCarriage)
    {
        intensity = 0.1f;
    }
    else if (inThisTrain)
    {
        intensity = 0.02f;
    }
    else
    {
        return;
    }

    Core::Hook::Call<void>(0x007C3B90u, 50, intensity, 0);
    if (durationMs != 0)
    {
        const uint32_t nowMs = *reinterpret_cast<const uint32_t*>(Core::Rebase(kTimerMsAddr));
        m_nRumbleTimer = nowMs + static_cast<uint32_t>(durationMs);
    }
    else
    {
        m_nRumbleTimer = 0u;
    }
}

// 0x00949B70
int32_t CTrain::IsEngineRunningAndMoving()
{
    if ((BaseBytes()[0xF64] & 8u) == 0u)
    {
        return 0;
    }
    const float value = *reinterpret_cast<const float*>(BaseBytes() + 0x10C8);
    return (value != 0.0f) ? 1 : 0;
}

// 0x00949EB0
void CTrain::ProcessInteriorLights()
{
    const uint8_t* modelInfo = GetModelInfoPtrs()[static_cast<int32_t>(GetEntityModelIndex())];
    const TrainMatrix34* mat = GetEntityMatrix();

    const float distSq = Core::Hook::Call<float>(0x00B1E4C0u, &mat->pos);
    const float falloffScale = *reinterpret_cast<const float*>(Core::Rebase(0x00F2A618u));
    float intensity = (40.0f - std::sqrt(distSq)) * falloffScale;
    if (intensity < 0.0f)
    {
        return;
    }
    if (intensity > 1.0f)
    {
        intensity = 1.0f;
    }
    else if (intensity <= 0.0f)
    {
        return;
    }

    const uint32_t lightFlags = *reinterpret_cast<const uint32_t*>(Core::Rebase(0x00F22284u));
    for (int32_t byteOff = 0x144; byteOff <= 0x158; byteOff += 4)
    {
        const uint8_t* boneTable = *reinterpret_cast<const uint8_t* const*>(modelInfo + 0xCC);
        const int32_t boneId = *reinterpret_cast<const int32_t*>(boneTable + byteOff);
        if (boneId > -1)
        {
            uint8_t* boneMat = Core::Hook::CallMethod<uint8_t*>(0x00447A60u, this, boneId);
            TrainVec3 color{ 1.0f, 1.0f, 0.8f };
            TrainVec3 up{ 0.0f, 1.0f, 0.0f };
            TrainVec3 dir{ 0.0f, 0.0f, -1.0f };

            Core::Hook::Call<void>(
                0x008C60E0u,
                0,
                0,
                0x100,
                &dir,
                &up,
                boneMat + 0x30,
                &color,
                intensity * 40.0f,
                0,
                lightFlags,
                3.5f,
                45.0f,
                50.0f,
                GetEntityInteriorHash(),
                static_cast<int32_t>(GetEntityInteriorIndex()),
                0);
        }
    }
}

// 0x0094A700 (Disassembly fix: 0x0094A240 is standard 10-arg __cdecl, not __usercall)
void __cdecl CTrain::ReadTracksDat()
{
    static constexpr const char* kTrackFiles[12] = {
        "common:/data/paths/TracksQueens.dat",
        "common:/data/paths/TracksQueens2.dat",
        "common:/data/paths/TracksBronx.dat",
        "common:/data/paths/TracksBronx2.dat",
        "common:/data/paths/cablecar_northern.dat",
        "common:/data/paths/cablecar_southern.dat",
        "common:/data/paths/TracksPlaneOnGround1.dat",
        "common:/data/paths/TracksPlaneOnGround2.dat",
        "common:/data/paths/TracksPlaneInFlight.dat",
        "common:/data/paths/TracksPlaneInFlight2.dat",
        "common:/data/paths/TracksPlaneInFlight3.dat",
        "common:/data/paths/TracksPlaneInFlight4.dat",
    };

    TrainTrackNode** trackPtrs   = GetTrackNodePtrs();
    int32_t*         nodeCounts  = GetTrackNodeCounts();
    float*           trackLens   = GetTrackLengths();
    int32_t*         stnCounts   = GetTrackStationCounts();
    TrainVec4*       stnCoords   = GetTrackStationCoords();
    float*           stnDists    = GetTrackStationDists();
    uint8_t*         stnSides    = GetTrackStationSides();
    uint8_t**        stnNames    = GetTrackStationNames();
    int32_t*         stnNodes    = reinterpret_cast<int32_t*>(Core::Rebase(kTrackStationNodesAddr));

    for (int32_t i = 0; i < 12; ++i)
    {
        if (trackPtrs[i] == nullptr)
        {
            void* namesArg = (i < 4) ? static_cast<void*>(&stnNames[20 * i]) : nullptr;
            void* nodesArg = (i < 4) ? static_cast<void*>(&stnNodes[20 * i]) : nullptr;

            Core::Hook::Call<void>(
                0x0094A240u,
                kTrackFiles[i],
                &trackPtrs[i],
                &nodeCounts[i],
                &trackLens[i],
                &stnCounts[i],
                &stnCoords[20 * i],
                &stnDists[20 * i],
                &stnSides[20 * i],
                namesArg,
                nodesArg);
        }
    }
}

// 0x0094AA00 (Disassembly fixes: min(d1*0.5, d2*0.5), CallMethod 0x005B1D60, atan2/sin/cos args)
bool __cdecl CTrain::SmoothTrackCorner(
    int32_t prevNode,
    int32_t currNode,
    int32_t nextNode,
    const TrainTrackNode* pNodes,
    float distFromCorner,
    TrainVec3* outPos,
    float smoothRadius)
{
    const float prevX = static_cast<float>(pNodes[prevNode].x) * kTrackCoordScaleXY;
    const float prevY = static_cast<float>(pNodes[prevNode].y) * kTrackCoordScaleXY;
    const float currX = static_cast<float>(pNodes[currNode].x) * kTrackCoordScaleXY;
    const float currY = static_cast<float>(pNodes[currNode].y) * kTrackCoordScaleXY;
    const float nextX = static_cast<float>(pNodes[nextNode].x) * kTrackCoordScaleXY;
    const float nextY = static_cast<float>(pNodes[nextNode].y) * kTrackCoordScaleXY;

    const float dx1 = currX - prevX;
    const float dy1 = currY - prevY;
    const float dx2 = nextX - currX;
    const float dy2 = nextY - currY;

    const float len1 = std::sqrt(dx1 * dx1 + dy1 * dy1);
    const float len2 = std::sqrt(dx2 * dx2 + dy2 * dy2);

    float halfMin = len2 * 0.5f;
    const float half1 = len1 * 0.5f;
    if (halfMin > half1)
    {
        halfMin = half1;
    }

    const float limit = (halfMin <= smoothRadius) ? halfMin : smoothRadius;
    const float absDist = (distFromCorner >= 0.0f) ? distFromCorner : (-0.0f - distFromCorner);
    if (absDist > limit)
    {
        return false;
    }

    const float ratio1 = limit / len1;
    const float startX = currX - ratio1 * dx1;
    const float startY = currY - ratio1 * dy1;

    const float ratio2 = limit / len2;
    const float endX = currX + ratio2 * dx2;
    const float endY = currY + ratio2 * dy2;

    const float negDx1 = -0.0f - dx1;
    const float normSq1 = negDx1 * negDx1 + dy1 * dy1;
    const float invLen1 = (normSq1 == 0.0f) ? 0.0f : (1.0f / std::sqrt(normSq1));
    const float perp1[2] = { dy1 * invLen1, negDx1 * invLen1 };

    const float negDx2 = -0.0f - dx2;
    const float normSq2 = negDx2 * negDx2 + dy2 * dy2;
    const float invLen2 = (normSq2 == 0.0f) ? 0.0f : (1.0f / std::sqrt(normSq2));
    const float perp2[2] = { dy2 * invLen2, negDx2 * invLen2 };

    TrainVec3 unitPerp2{};
    TrainVec3 unitPerp1{};
    Core::Hook::CallMethod<void>(0x005B1D60u, &unitPerp2, perp2, 1);
    Core::Hook::CallMethod<void>(0x005B1D60u, &unitPerp1, perp1, 1);

    const float dot =
        unitPerp1.y * unitPerp2.y +
        unitPerp1.z * unitPerp2.z +
        unitPerp1.x * unitPerp2.x;
    if (dot > 0.995f)
    {
        return false;
    }

    const float t = (startX - endX) / (perp2[0] - perp1[0]);
    const float centerX = t * perp1[0] + startX;
    const float centerY = t * perp1[1] + startY;
    const float radius = (t >= 0.0f) ? t : (-0.0f - t);

    const float startAngle = static_cast<float>(
        std::atan2(static_cast<double>(startX - centerX), static_cast<double>(startY - centerY)));
    const float endAngle = static_cast<float>(
        std::atan2(static_cast<double>(endX - centerX), static_cast<double>(endY - centerY)));

    float deltaAngle = endAngle - startAngle;
    while (deltaAngle > kPi)
    {
        deltaAngle -= kTwoPi;
    }
    while (deltaAngle < -kPi)
    {
        deltaAngle += kTwoPi;
    }

    const float interpAngle = ((limit + distFromCorner) / (limit * 2.0f)) * deltaAngle + startAngle;
    outPos->x = std::sin(interpAngle) * radius + centerX;
    outPos->y = std::cos(interpAngle) * radius + centerY;
    return true;
}

// 0x0094B120
void CTrain::ClearExitingPassengers()
{
    if (*reinterpret_cast<const int32_t*>(Core::Rebase(0x010D0170u)) != 1)
    {
        const uintptr_t handleVal = *reinterpret_cast<const uintptr_t*>(Core::Rebase(0x010E1984u));
        const uintptr_t invalidHandle = *reinterpret_cast<const uintptr_t*>(Core::Rebase(0x00E3447Cu));
        if (handleVal == invalidHandle && *reinterpret_cast<const int32_t*>(Core::Rebase(0x00F0E4A0u)) != 18)
        {
            m_nPassengerCounts &= 0xF0u;
        }
    }
}

// 0x0094B250
void __cdecl CTrain::ReleaseMissionTrains()
{
    const TrainPoolRaw* pool = *reinterpret_cast<const TrainPoolRaw* const*>(Core::Rebase(kVehiclePoolPtrAddr));
    int32_t idx = pool->size;
    while (idx > 0)
    {
        --idx;
        if (static_cast<int8_t>(pool->flags[idx]) >= 0)
        {
            auto* train = reinterpret_cast<CTrain*>(pool->objects + idx * pool->elemSize);
            if (train != nullptr && train->m_nVehicleType == 3)
            {
                train->m_nTrainFlags0 = static_cast<uint8_t>((train->m_nTrainFlags0 & 0xDFu) | 0x80u);
                const uint8_t speed = ((train->m_nTrainFlags1 & 0x20u) != 0u) ? 0u : 10u;
                train->m_nStationState = 0;
                train->BaseBytes()[0xEBF] = speed;
            }
        }
    }
}

// 0x0094B2C0
bool __cdecl CTrain::IsPositionValidForTrackSpawn(const TrainVec3* pos, int32_t trackIndex, int32_t nodeIndex)
{
    if (trackIndex >= 4 && trackIndex <= 5)
    {
        return true;
    }
    if (pos->x > 171.0f || pos->y > 1250.0f)
    {
        return true;
    }

    const int32_t numNodes = GetTrackNodeCounts()[trackIndex];
    const TrainTrackNode* nodes = GetTrackNodePtrs()[trackIndex];

    float bestDist = 999999.88f;
    int32_t bestNode = -1;
    int32_t cursor = numNodes + nodeIndex - 50;

    for (int32_t i = 0; i < 100; ++i, ++cursor)
    {
        const int32_t wrappedIdx = cursor % numNodes;
        const TrainTrackNode& n = nodes[wrappedIdx];
        const float dx = pos->x - static_cast<float>(n.x) * kTrackCoordScaleXY;
        const float dy = pos->y - static_cast<float>(n.y) * kTrackCoordScaleXY;
        const float dz = pos->z - static_cast<float>(n.z) * kTrackCoordScaleZ;
        const float dist = std::sqrt(dz * dz + dy * dy + dx * dx);
        if (dist < bestDist)
        {
            bestDist = dist;
            bestNode = wrappedIdx;
        }
    }

    const TrainTrackNode& best = nodes[bestNode];
    const float bestDx = static_cast<float>(best.x) * kTrackCoordScaleXY - pos->x;
    const float bestDy = static_cast<float>(best.y) * kTrackCoordScaleXY - pos->y;
    if (std::sqrt(bestDy * bestDy + bestDx * bestDx) > 100.0f)
    {
        return false;
    }

    const float dz = static_cast<float>(best.z) * kTrackCoordScaleZ - pos->z;
    const float absDz = (dz >= 0.0f) ? dz : (-0.0f - dz);
    return absDz <= 12.0f;
}

// 0x0094B470
void CTrain::SnapToTrack()
{
    const int32_t trackIdx = static_cast<int32_t>(m_nTrackIndex);
    const int32_t numNodes = GetTrackNodeCounts()[trackIdx];
    if (numNodes <= 0)
    {
        return;
    }

    const TrainTrackNode* nodes = GetTrackNodePtrs()[trackIdx];
    const TrainMatrix34* mat = GetEntityMatrix();
    const float posX = mat->pos.x;
    const float posY = mat->pos.y;

    for (int32_t i = 0; i < numNodes; ++i)
    {
        const int32_t nextIdx = (i + 1) % numNodes;
        const float x0 = static_cast<float>(nodes[i].x) * kTrackCoordScaleXY;
        const float y0 = static_cast<float>(nodes[i].y) * kTrackCoordScaleXY;
        const float x1 = static_cast<float>(nodes[nextIdx].x) * kTrackCoordScaleXY;
        const float y1 = static_cast<float>(nodes[nextIdx].y) * kTrackCoordScaleXY;

        const float segLen = std::sqrt((x0 - x1) * (x0 - x1) + (y0 - y1) * (y0 - y1));
        const float dx = x1 - x0;
        const float dy = y1 - y0;
        const float t = (dy * (posY - y0) + (posX - x0) * dx) / (segLen * segLen);

        if (t > 0.001f && t < 1.001f)
        {
            const float errX = dx * t + x0 - posX;
            const float errY = dy * t + y0 - posY;
            if (std::sqrt(errY * errY + errX * errX) < 3.0f)
            {
                const float d0 = static_cast<float>(nodes[i].distance) * kTrackDistScale;
                const float d1 = static_cast<float>(nodes[nextIdx].distance) * kTrackDistScale;
                m_fTrackPos = (d1 - d0) * t + d0;

                const uintptr_t* vt = GetVTable();
                const auto* boundMax = CallVTable<const TrainVec3*>(vt[25], this);
                const auto* boundMin = CallVTable<const TrainVec3*>(vt[24], this);

                m_fTrackPos -= ((boundMax->y - boundMin->y) + 0.4f) * 0.5f;
                if (m_fTrackPos < 0.0f)
                {
                    m_fTrackPos += GetTrackLengths()[static_cast<int32_t>(m_nTrackIndex)];
                }

                TrainVec3 vel{};
                const TrainVec3* velPtr = CallVTable<const TrainVec3*>(vt[59], this, &vel);
                m_fTrainSpeed = std::sqrt(
                    velPtr->x * velPtr->x + velPtr->y * velPtr->y + velPtr->z * velPtr->z);

                const TrainVec3* velPtr2 = CallVTable<const TrainVec3*>(vt[59], this, &vel);
                const float dot = velPtr2->y * (y1 - y0) + velPtr2->x * (x1 - x0);
                const bool aligned = (dot > 0.0f);
                const bool dirFlag = ((m_nTrainFlags0 & 0x40u) != 0u);
                if (aligned == dirFlag)
                {
                    m_fTrainSpeed = -0.0f - m_fTrainSpeed;
                }
                return;
            }
        }
    }
}

// 0x0094B7B0
void __cdecl CTrain::SetTrainMatrixAndSnap(CTrain* train, const void* matOrPos)
{
    const uintptr_t* vt = train->GetVTable();
    CallVTable<void>(vt[2], train, matOrPos, 0, 0);
    train->SnapToTrack();
}

// 0x0094B7D0
float* CTrain::FindNextStationDist(bool forward, float trackPos, float* outDist, int32_t* outIdx)
{
    const int32_t trackIdx = static_cast<int32_t>(m_nTrackIndex);
    const int32_t numStations = GetTrackStationCounts()[trackIdx];
    const float* stationDists = &GetTrackStationDists()[20 * trackIdx];

    int32_t idx = 0;
    while (idx < numStations && stationDists[idx] <= trackPos)
    {
        ++idx;
    }
    if (idx >= numStations)
    {
        idx = 0;
    }

    if (!forward)
    {
        --idx;
        if (idx < 0)
        {
            idx += numStations;
        }
    }

    const float diff = trackPos - stationDists[idx];
    const float absDiff = (diff >= 0.0f) ? diff : (-0.0f - diff);
    if (absDiff < 100.0f)
    {
        idx += forward ? 1 : -1;
        if (idx < 0)
        {
            idx += numStations;
        }
        if (idx >= numStations)
        {
            idx = 0;
        }
    }

    *outIdx = idx;
    *outDist = GetTrackStationDists()[20 * static_cast<int32_t>(m_nTrackIndex) + idx];
    return outDist;
}

// 0x0094B8F0 (__stdcall, retn 8)
uint8_t __stdcall CTrain::GetClosestStationPlatformSide(int32_t trackIndex, float trackPos)
{
    float bestDist = 10000000.0f;
    const int32_t numStations = GetTrackStationCounts()[trackIndex];
    uint8_t result = 0u;

    if (numStations > 0)
    {
        const float trackLen = GetTrackLengths()[trackIndex];
        const float halfLen = trackLen * 0.5f;
        const float negHalfLen = trackLen * -0.5f;
        const float* stationDists = &GetTrackStationDists()[20 * trackIndex];
        const uint8_t* stationSides = &GetTrackStationSides()[20 * trackIndex];

        for (int32_t i = 0; i < numStations; ++i)
        {
            float diff = stationDists[i] - trackPos;
            while (diff > halfLen)
            {
                diff -= trackLen;
            }
            while (diff < negHalfLen)
            {
                diff += trackLen;
            }
            if (diff < 0.0f)
            {
                diff = -0.0f - diff;
            }
            if (diff < bestDist)
            {
                bestDist = diff;
                result = stationSides[i];
            }
        }
    }

    return result;
}

// 0x0094B9C0
int32_t CTrain::GetNextStationIndex()
{
    CTrain* engine = ((m_nTrainFlags0 & 8u) != 0u) ? this : GetEngine(this);
    const int32_t currStation = engine->GetCurrentStationIndex();
    const int32_t numStations = GetTrackStationCounts()[static_cast<int32_t>(m_nTrackIndex)];

    if ((engine->m_nTrainFlags0 & 0x40u) != 0u)
    {
        return (currStation + 1) % numStations;
    }
    return (numStations + currStation - 1) % numStations;
}

// 0x0094BA20
int32_t CTrain::GetTimeToNextStationMs()
{
    const uint8_t flags = m_nTrainFlags0;
    CTrain* engine = ((flags & 8u) != 0u) ? this : GetEngine(this);
    const int32_t nextStation = engine->GetNextStationIndex();
    if (nextStation == -1)
    {
        return 0;
    }

    const float speed = engine->m_fTrainSpeed;
    const float absSpeedCheck = (speed >= 0.0f) ? speed : (-0.0f - speed);
    if (absSpeedCheck < 5.0f)
    {
        return 0;
    }

    const int32_t trackIdx = static_cast<int32_t>(m_nTrackIndex);
    const float currPos = engine->m_fTrackPos;
    const float stationPos = GetTrackStationDists()[20 * trackIdx + nextStation];

    float dist = 0.0f;
    if ((flags & 0x40u) != 0u)
    {
        if (currPos <= stationPos)
        {
            dist = stationPos - currPos;
        }
        else if ((currPos - stationPos) < 30.0f)
        {
            dist = 0.01f;
        }
        else
        {
            dist = (GetTrackLengths()[trackIdx] - currPos) + stationPos;
        }
    }
    else
    {
        if (stationPos <= currPos)
        {
            dist = currPos - stationPos;
        }
        else if ((stationPos - currPos) < 30.0f)
        {
            dist = 0.01f;
        }
        else
        {
            dist = (GetTrackLengths()[trackIdx] - stationPos) + currPos;
        }
    }

    if (dist < 0.01f)
    {
        dist = 0.01f;
    }

    float absSpeed = (speed >= 0.0f) ? speed : (-0.0f - speed);
    if (absSpeed < 0.01f)
    {
        absSpeed = 0.01f;
    }

    return static_cast<int32_t>((dist / absSpeed) * 1000.0f);
}

// 0x0094BB60 (Disassembly fix: all 3 calls are __thiscall)
void* CTrain::CreateNetworkObject(int32_t a2, int32_t a3, uint8_t a4, uint8_t a5, int32_t a6)
{
    void* netMgrRoot = *reinterpret_cast<void**>(Core::Rebase(kNetworkMgrPtrAddr));
    void* netFactory = Core::Hook::CallMethod<void*>(0x0047E4A0u, netMgrRoot);
    void* netObj = nullptr;
    if (netFactory != nullptr)
    {
        netObj = Core::Hook::CallMethod<void*>(
            0x004E8DA0u,
            netFactory,
            this,
            6,
            a2,
            a3,
            static_cast<uint32_t>(a4),
            static_cast<uint32_t>(a5));
    }

    *reinterpret_cast<void**>(BaseBytes() + 0x6C) = netObj;
    Core::Hook::CallMethod<void>(0x0049F330u, netObj, a6);
    return *reinterpret_cast<void**>(BaseBytes() + 0x6C);
}

// 0x0094BBB0
void __cdecl CTrain::CalcPositionOnTrack(
    float trackPos,
    int32_t nodeA,
    int32_t nodeB,
    const TrainTrackNode* pNodes,
    int32_t numNodes,
    float trackLen,
    TrainVec3* outPos,
    float smoothRadius)
{
    const TrainTrackNode& a = pNodes[nodeA];
    const TrainTrackNode& b = pNodes[nodeB];

    const float distA = static_cast<float>(a.distance) * kTrackDistScale;
    float segLen = static_cast<float>(b.distance) * kTrackDistScale - distA;
    if (segLen < 0.0f)
    {
        segLen += trackLen;
    }

    const float localDist = trackPos - distA;
    if (localDist < smoothRadius && localDist < segLen * 0.5f)
    {
        const int32_t prevNode = (nodeA + numNodes - 1) % numNodes;
        const bool smoothed = SmoothTrackCorner(prevNode, nodeA, nodeB, pNodes, localDist, outPos, smoothRadius);
        const float t = localDist / segLen;
        if (!smoothed)
        {
            outPos->x = (static_cast<float>(a.x) * kTrackCoordScaleXY) * (1.0f - t)
                      + (static_cast<float>(b.x) * kTrackCoordScaleXY) * t;
            outPos->y = (static_cast<float>(b.y) * kTrackCoordScaleXY) * t
                      + (static_cast<float>(a.y) * kTrackCoordScaleXY) * (1.0f - t);
        }
        outPos->z = (static_cast<float>(a.z) * kTrackCoordScaleZ) * (1.0f - t)
                  + (static_cast<float>(b.z) * kTrackCoordScaleZ) * t;
        return;
    }

    if (localDist > (segLen - smoothRadius) && localDist > segLen * 0.5f)
    {
        const int32_t nextNode = (nodeB + 1) % numNodes;
        const bool smoothed = SmoothTrackCorner(nodeA, nodeB, nextNode, pNodes, localDist - segLen, outPos, smoothRadius);
        const float t = localDist / segLen;
        if (!smoothed)
        {
            outPos->x = (static_cast<float>(a.x) * kTrackCoordScaleXY) * (1.0f - t)
                      + (static_cast<float>(b.x) * kTrackCoordScaleXY) * t;
            outPos->y = (static_cast<float>(a.y) * kTrackCoordScaleXY) * (1.0f - t)
                      + (static_cast<float>(b.y) * kTrackCoordScaleXY) * t;
        }
        outPos->z = (static_cast<float>(a.z) * kTrackCoordScaleZ) * (1.0f - t)
                  + (static_cast<float>(b.z) * kTrackCoordScaleZ) * t;
        return;
    }

    const float t = localDist / segLen;
    outPos->x = (static_cast<float>(a.x) * kTrackCoordScaleXY) * (1.0f - t)
              + (static_cast<float>(b.x) * kTrackCoordScaleXY) * t;
    outPos->y = (static_cast<float>(a.y) * kTrackCoordScaleXY) * (1.0f - t)
              + (static_cast<float>(b.y) * kTrackCoordScaleXY) * t;
    outPos->z = (static_cast<float>(a.z) * kTrackCoordScaleZ) * (1.0f - t)
              + (static_cast<float>(b.z) * kTrackCoordScaleZ) * t;
}

// 0x0094BE90 (Disassembly fix: all 9 helper calls are __thiscall)
void CTrain::ProcessBoardingPeds()
{
    const TrainMatrix34* selfMat = GetEntityMatrix();
    TrainVec3 searchPos{ selfMat->pos.x, selfMat->pos.y, selfMat->pos.z };

    alignas(16) uint8_t pedIter[48]{};
    Core::Hook::CallMethod<void>(0x009E9090u, pedIter, 1, 0, &searchPos, 15.0f);

    for (uint8_t* ped = Core::Hook::CallMethod<uint8_t*>(0x009E9340u, pedIter);
         (m_nPassengerCounts & 0xF0u) != 0u && ped != nullptr;
         ped = Core::Hook::CallMethod<uint8_t*>(0x009E9340u, pedIter))
    {
        if (ped[0xA70] != 1u)
        {
            continue;
        }

        const uintptr_t* pedVt = *reinterpret_cast<const uintptr_t* const*>(ped);
        if (CallVTable<bool>(pedVt[74], ped))
        {
            continue;
        }

        const uint8_t* pedData = *reinterpret_cast<const uint8_t* const*>(ped + 0x21C);
        const int32_t pedType = *reinterpret_cast<const int32_t*>(pedData + 0x12C);
        if (pedType == 2 || pedType == 16)
        {
            continue;
        }

        uint8_t* intelligence = *reinterpret_cast<uint8_t**>(ped + 0x224);
        uint8_t* taskMgr = intelligence + 0x2E0;
        if (Core::Hook::CallMethod<bool>(0x00426910u, taskMgr, 0x2DE, 0) ||
            Core::Hook::CallMethod<bool>(0x00426910u, taskMgr, 0x2E2, 0))
        {
            continue;
        }

        void* pedVeh = *reinterpret_cast<void**>(ped + 0xB40);
        if (pedVeh == this)
        {
            continue;
        }

        const uint32_t pedFlags = *reinterpret_cast<const uint32_t*>(ped + 0x26C);
        if (((pedFlags & 0x100u) != 0u && pedVeh != nullptr) ||
            ((pedFlags & 0x200u) != 0u && pedVeh != nullptr))
        {
            continue;
        }

        bool eligible = (Core::Hook::CallMethod<int32_t>(0x009A6AB0u, taskMgr, 0) != -1);
        if (!eligible)
        {
            const uint32_t* node = *reinterpret_cast<const uint32_t* const*>(taskMgr);
            if (node != nullptr)
            {
                uint32_t prevPrio = (node[2] >> 1) & 7u;
                do
                {
                    const uint32_t curPrio = (node[2] >> 1) & 7u;
                    if (prevPrio < curPrio)
                    {
                        break;
                    }
                    prevPrio = curPrio;
                    if (node[1] == 0x390u)
                    {
                        eligible = true;
                        break;
                    }
                    node = reinterpret_cast<const uint32_t*>(node[3]);
                } while (node != nullptr);
            }
        }

        if (!eligible)
        {
            continue;
        }

        const TrainMatrix34* trainMat = GetEntityMatrix();
        const TrainMatrix34* pedMat = *reinterpret_cast<const TrainMatrix34* const*>(ped + 0x20);
        const float sideDot =
            trainMat->right.x * (pedMat->pos.x - trainMat->pos.x) +
            trainMat->right.y * (pedMat->pos.y - trainMat->pos.y);

        const bool rightSide = ((m_nTrainFlags1 >> 4) & 1u) != 0u;
        if ((sideDot < 0.0f && !rightSide) || (sideDot > 0.0f && rightSide))
        {
            const uint8_t newHi = static_cast<uint8_t>((m_nPassengerCounts >> 4) - 1u);
            m_nPassengerCounts = static_cast<uint8_t>((newHi << 4) | (m_nPassengerCounts & 0x0Fu));

            const uint32_t taskFlags = rightSide ? 0x40000u : 0x20000u;
            void* taskPool = *reinterpret_cast<void**>(Core::Rebase(kTaskPoolPtrAddr));
            uint8_t* mem = Core::Hook::CallMethod<uint8_t*>(0x00439CB0u, taskPool);
            uint8_t* task = nullptr;
            if (mem != nullptr)
            {
                task = Core::Hook::CallMethod<uint8_t*>(
                    0x00A2BCF0u, mem, this, -6, 0x1B, taskFlags, 0.0f);
            }

            if (task != nullptr)
            {
                *reinterpret_cast<int32_t*>(task + 0x2C) = 2;
            }

            alignas(16) uint8_t evtObj[24]{};
            Core::Hook::CallMethod<void>(0x00918C90u, evtObj, 2, task, 0);
            uint8_t* eventGroup = intelligence + 0x84;
            Core::Hook::CallMethod<void>(0x00AA80D0u, eventGroup, evtObj, 0, 1);
            *reinterpret_cast<uint32_t*>(ped + 0x26C) |= 0x200u;
            Core::Hook::CallMethod<void>(0x00918CC0u, evtObj);
        }
    }
}

// 0x0094CCB0
void __cdecl CTrain::SkipToNextStation(CTrain* train)
{
    CTrain* engine = GetEngine(train);
    const bool forward = (engine->m_nTrainFlags0 & 0x40u) != 0u;

    float targetDist = engine->m_fTrackPos;
    int32_t stationIdx = 0;
    engine->FindNextStationDist(forward, targetDist, &targetDist, &stationIdx);

    const float stopOffset = *reinterpret_cast<const float*>(Core::Rebase(0x00F2A658u));
    const float skipSpeed  = *reinterpret_cast<const float*>(Core::Rebase(0x00F2A654u));

    if (forward)
    {
        engine->m_fTrackPos = targetDist - stopOffset;
        engine->m_fTrainSpeed = skipSpeed;
    }
    else
    {
        engine->m_fTrackPos = targetDist + stopOffset;
        engine->m_fTrainSpeed = -0.0f - skipSpeed;
    }

    const TrainMatrix34* engMat = engine->GetEntityMatrix();
    const TrainVec4& stnCoord =
        GetTrackStationCoords()[20 * static_cast<int32_t>(engine->m_nTrackIndex) + stationIdx];

    const double dx = static_cast<double>(stnCoord.x) - static_cast<double>(engMat->pos.x);
    const double dy = static_cast<double>(stnCoord.y) - static_cast<double>(engMat->pos.y);
    const double dist = std::sqrt(dx * dx + dy * dy);
    const float timeScale = *reinterpret_cast<const float*>(Core::Rebase(0x00EBE3A0u)); // -0.005f
    const int32_t negSteps = static_cast<int32_t>(dist * static_cast<double>(timeScale));

    Core::Hook::Call<void>(0x007B7760u, 3 - negSteps, 0);

    for (CTrain* cur = engine; cur != nullptr; cur = cur->m_pNextCarriage)
    {
        const uintptr_t* vt = cur->GetVTable();
        CallVTable<void>(vt[29], cur);
    }
}

// 0x0094CE40 (Disassembly fix: sub_8BE6D0 is __thiscall on vehicle pool)
CTrain* CTrain::ScalarDeletingDtor(uint8_t flags)
{
    Core::Hook::CallMethod<void>(0x00948F50u, this);
    if ((flags & 1u) != 0u)
    {
        void* pool = *reinterpret_cast<void**>(Core::Rebase(kVehiclePoolPtrAddr));
        Core::Hook::CallMethod<void>(0x008BE6D0u, pool, this);
    }
    return this;
}

// 0x0094E0B0
void __cdecl CTrain::InitTunnels()
{
    *reinterpret_cast<int32_t*>(Core::Rebase(kTunnelCountAddr)) = 0;
}

// 0x0094E0C0
void __cdecl CTrain::AddTunnelBox(float minX, float minY, float minZ, float maxX, float maxY, float maxZ)
{
    auto& count = *reinterpret_cast<int32_t*>(Core::Rebase(kTunnelCountAddr));
    if (count < 86)
    {
        TunnelBox& box = reinterpret_cast<TunnelBox*>(Core::Rebase(kTunnelBoxesAddr))[count];
        box.minPt.x = minX;
        box.minPt.y = minY;
        box.minPt.z = minZ;
        box.minPt.w = 0.0f;
        box.maxPt.x = maxX;
        box.maxPt.y = maxY;
        box.maxPt.z = maxZ;
        box.maxPt.w = 0.0f;
        ++count;
    }
}

// ============================================================================
// IkAux — Neighboring TU (0x0094E200..0x0094F004, Rule 7)
// ============================================================================

namespace IkAux
{
    // 0x0094E200
    const TrainMatrix34* __fastcall Matrix34_Multiply3x3(TrainMatrix34* self, void* edx, const TrainMatrix34* rhs)
    {
        (void)edx;

        const float a00 = self->right.x;
        const float a01 = self->right.y;
        const float a02 = self->right.z;
        const float a10 = self->up.x;
        const float a11 = self->up.y;
        const float a12 = self->up.z;
        const float a20 = self->at.x;
        const float a21 = self->at.y;
        const float a22 = self->at.z;

        const float b00 = rhs->right.x;
        const float b01 = rhs->right.y;
        const float b02 = rhs->right.z;
        const float b10 = rhs->up.x;
        const float b11 = rhs->up.y;
        const float b12 = rhs->up.z;
        const float b20 = rhs->at.x;
        const float b21 = rhs->at.y;
        const float b22 = rhs->at.z;

        self->right.x = a00 * b00 + a10 * b01 + a20 * b02;
        self->right.y = a01 * b00 + a11 * b01 + a21 * b02;
        self->right.z = a02 * b00 + a12 * b01 + a22 * b02;

        self->up.x = a00 * b10 + a10 * b11 + a20 * b12;
        self->up.y = a01 * b10 + a11 * b11 + a21 * b12;
        self->up.z = a02 * b10 + a12 * b11 + a22 * b12;

        self->at.x = a00 * b20 + a10 * b21 + a20 * b22;
        self->at.y = a01 * b20 + a11 * b21 + a21 * b22;
        self->at.z = a02 * b20 + a12 * b21 + a22 * b22;

        return rhs;
    }

    // 0x0094E4C0
    void* __fastcall SimpleIk_SetUnk10(uint8_t* self, void* edx, void* value)
    {
        (void)edx;
        *reinterpret_cast<void**>(self + 0x10) = value;
        return value;
    }

    // 0x0094E4D0
    uint32_t __fastcall IkMgr_SetAimConstraint(uint8_t* self, void* edx, float a2, float a3, uint32_t flags)
    {
        (void)edx;
        const uint32_t result = flags | 1u;
        *reinterpret_cast<float*>(self + 0xF8) = a2;
        *reinterpret_cast<uint32_t*>(self + 0xF0) = result;
        *reinterpret_cast<float*>(self + 0xF4) = a3;
        return result;
    }

    // 0x0094E750
    int32_t __fastcall IkMgr_SetSlot(uint8_t* self, void* edx, void* task, int32_t slot)
    {
        (void)edx;
        reinterpret_cast<void**>(self + 0x44)[slot] = task;
        return slot;
    }

    // 0x0094E760
    void* __fastcall IkMgr_GetSlot(uint8_t* self, void* edx, int32_t slot)
    {
        (void)edx;
        return reinterpret_cast<void**>(self + 0x44)[slot];
    }

    // 0x0094E770
    void __fastcall IkMgr_ClearPrimarySlot(uint8_t* self, void* edx)
    {
        (void)edx;
        void*& slot0 = *reinterpret_cast<void**>(self + 0x44);
        if (slot0 != nullptr)
        {
            const uintptr_t* vt = *reinterpret_cast<const uintptr_t* const*>(slot0);
            CallVTable<void>(vt[0], slot0, 1);
            slot0 = nullptr;
        }
    }

    // 0x0094E790
    bool __fastcall IkMgr_IsSlotActive(uint8_t* self, void* edx, int32_t slot)
    {
        (void)edx;
        return Core::Hook::CallMethod<void*>(0x0094E760u, self, slot) != nullptr;
    }

    // 0x0094E7B0
    void* __fastcall IkMgr_GetSlotTargetEntity(uint8_t* self, void* edx, int32_t slot)
    {
        (void)edx;
        uint8_t* task = Core::Hook::CallMethod<uint8_t*>(0x0094E760u, self, slot);
        if (task != nullptr)
        {
            return *reinterpret_cast<void**>(task + 0x14);
        }
        return nullptr;
    }

    // 0x0094E7D0
    bool __fastcall IkMgr_IsPrimarySlotActive(uint8_t* self, void* edx)
    {
        (void)edx;
        return Core::Hook::CallMethod<bool>(0x0094E790u, self, 0);
    }

    // 0x0094E7E0
    void* __fastcall IkMgr_GetPrimarySlotTargetEntity(uint8_t* self, void* edx)
    {
        (void)edx;
        return Core::Hook::CallMethod<void*>(0x0094E7B0u, self, 0);
    }

    // 0x0094E7F0 (Disassembly fix: restore FPU st(0) returns from sub_5C9140)
    void __cdecl ClampVectorComponents(TrainVec3* vec, const TrainVec3* minVec, const TrainVec3* maxVec)
    {
        vec->x = Core::Hook::Call<float>(0x005C9140u, vec->x, minVec->x, maxVec->x);
        vec->y = Core::Hook::Call<float>(0x005C9140u, vec->y, minVec->y, maxVec->y);
        vec->z = Core::Hook::Call<float>(0x005C9140u, vec->z, minVec->z, maxVec->z);
    }

    // 0x0094E860
    uint8_t __fastcall IkMgr_SetAimAngles(uint8_t* self, void* edx, float yaw, float pitch, int32_t unused1, int32_t unused2)
    {
        (void)edx;
        (void)unused1;
        (void)unused2;
        *reinterpret_cast<float*>(self + 0x84) = yaw;
        *reinterpret_cast<float*>(self + 0x88) = pitch;
        self[0xBC] = 1u;
        return 1u;
    }

    // 0x0094E890
    void __fastcall IkMgr_ResetHeadLookLimits(uint8_t* self, void* edx, int32_t unused)
    {
        (void)edx;
        (void)unused;
        *reinterpret_cast<float*>(self + 0xE4) = 0.0f;
        *reinterpret_cast<float*>(self + 0xE0) = *reinterpret_cast<const float*>(Core::Rebase(0x00F2A6F8u));
        *reinterpret_cast<float*>(self + 0xEC) = 0.0f;
        *reinterpret_cast<float*>(self + 0xE8) = *reinterpret_cast<const float*>(Core::Rebase(0x00F2A704u));
    }

    // 0x0094EA70
    void __fastcall TaskSimpleIK_ResetBlendFlag(uint8_t* self, void* edx, int32_t unused)
    {
        (void)edx;
        (void)unused;
        *reinterpret_cast<uint32_t*>(self + 0x5C) &= ~1u;
        *reinterpret_cast<float*>(self + 0x50) = 0.0f;
    }

    // 0x0094EA80
    int32_t __fastcall TaskSimpleIK_StartBlendIn(uint8_t* self, void* edx, int32_t blendTime)
    {
        (void)edx;
        *reinterpret_cast<uint32_t*>(self + 0x5C) &= ~8u;
        *reinterpret_cast<int32_t*>(self + 0x24) = blendTime;
        *reinterpret_cast<float*>(self + 0x54) = 1.0f;
        return blendTime;
    }

    // 0x0094EAA0
    int32_t __fastcall TaskSimpleIK_StartBlendOut(uint8_t* self, void* edx, int32_t blendTime)
    {
        (void)edx;
        *reinterpret_cast<uint32_t*>(self + 0x5C) |= 8u;
        *reinterpret_cast<int32_t*>(self + 0x28) = blendTime;
        *reinterpret_cast<float*>(self + 0x54) = 0.0f;
        *reinterpret_cast<uint32_t*>(self + 0x20) = 0u;
        return blendTime;
    }

    // 0x0094EAC0
    float __cdecl ApproachFloat(float current, float target, float maxDelta)
    {
        const float diff = target - current;
        const float absDiff = std::fabs(diff);
        if (maxDelta > absDiff || (absDiff > maxDelta * 200.0f && maxDelta > 0.02f))
        {
            return target;
        }
        return (diff < 0.0f) ? (current - maxDelta) : (current + maxDelta);
    }

    // 0x0094EB30
    void __fastcall IkMgr_ResetArmBlendState(uint8_t* self, void* edx)
    {
        (void)edx;
        *reinterpret_cast<float*>(self + 0x120) = 0.0f;
        *reinterpret_cast<float*>(self + 0x124) = 0.0f;
        *reinterpret_cast<float*>(self + 0x128) = 0.0f;
        *reinterpret_cast<float*>(self + 0x12C) = 0.0f;
        *reinterpret_cast<float*>(self + 0x130) = 0.0f;
        *reinterpret_cast<float*>(self + 0x134) = -1.0f;
        *reinterpret_cast<float*>(self + 0x138) = 0.0f;
        *reinterpret_cast<float*>(self + 0x13C) = 0.0f;
    }

    // 0x0094ECE0
    void __fastcall IkMgr_SetMinPitchLimit(uint8_t* self, void* edx, float limit)
    {
        (void)edx;
        const float currentPitch = *reinterpret_cast<const float*>(self + 0x88);
        *reinterpret_cast<float*>(self + 0xA0) = limit;
        if (currentPitch > limit)
        {
            *reinterpret_cast<float*>(self + 0xB4) = limit;
        }
    }

    // 0x0094ED10
    void __fastcall IkMgr_SetMaxPitchLimit(uint8_t* self, void* edx, float limit)
    {
        (void)edx;
        const float currentPitch = *reinterpret_cast<const float*>(self + 0x88);
        *reinterpret_cast<float*>(self + 0x9C) = limit;
        if (limit > currentPitch)
        {
            *reinterpret_cast<float*>(self + 0xB8) = limit;
        }
    }

    // 0x0094ED40 (Disassembly fix: restore atan2 & asin arguments)
    TrainVec3* __fastcall ExtractEulerAngles(const TrainMatrix34* self, void* edx, TrainVec3* outAngles)
    {
        (void)edx;
        TrainMatrix34 tmp = *self;
        Core::Hook::CallMethod<void>(0x004A14C0u, &tmp);

        outAngles->x = static_cast<float>(
            std::atan2(static_cast<double>(tmp.up.z), static_cast<double>(tmp.at.z)));
        outAngles->y = static_cast<float>(
            std::asin(static_cast<double>(-0.0f - tmp.right.z)));
        outAngles->z = static_cast<float>(
            std::atan2(static_cast<double>(tmp.right.y), static_cast<double>(tmp.right.x)));
        return outAngles;
    }

    void InjectHooks()
    {
        Core::Hook::Install(0x0094E200u, &Matrix34_Multiply3x3);
        Core::Hook::Install(0x0094E4C0u, &SimpleIk_SetUnk10);
        Core::Hook::Install(0x0094E4D0u, &IkMgr_SetAimConstraint);
        Core::Hook::Install(0x0094E750u, &IkMgr_SetSlot);
        Core::Hook::Install(0x0094E760u, &IkMgr_GetSlot);
        Core::Hook::Install(0x0094E770u, &IkMgr_ClearPrimarySlot);
        Core::Hook::Install(0x0094E790u, &IkMgr_IsSlotActive);
        Core::Hook::Install(0x0094E7B0u, &IkMgr_GetSlotTargetEntity);
        Core::Hook::Install(0x0094E7D0u, &IkMgr_IsPrimarySlotActive);
        Core::Hook::Install(0x0094E7E0u, &IkMgr_GetPrimarySlotTargetEntity);
        Core::Hook::Install(0x0094E7F0u, &ClampVectorComponents);
        Core::Hook::Install(0x0094E860u, &IkMgr_SetAimAngles);
        Core::Hook::Install(0x0094E890u, &IkMgr_ResetHeadLookLimits);
        Core::Hook::Install(0x0094EA70u, &TaskSimpleIK_ResetBlendFlag);
        Core::Hook::Install(0x0094EA80u, &TaskSimpleIK_StartBlendIn);
        Core::Hook::Install(0x0094EAA0u, &TaskSimpleIK_StartBlendOut);
        Core::Hook::Install(0x0094EAC0u, &ApproachFloat);
        Core::Hook::Install(0x0094EB30u, &IkMgr_ResetArmBlendState);
        Core::Hook::Install(0x0094ECE0u, &IkMgr_SetMinPitchLimit);
        Core::Hook::Install(0x0094ED10u, &IkMgr_SetMaxPitchLimit);
        Core::Hook::Install(0x0094ED40u, &ExtractEulerAngles);
    }
} // namespace IkAux

// ============================================================================
// CTrain::InjectHooks
// ============================================================================

void CTrain::InjectHooks()
{
    // VTable-only patch for 8-byte ICF virtual stub
    PatchTrainVTableEntry(0x00948FD0u, FuncToAddress(&CTrain::ReturnOneStub));

    // VTable patch with safe inline fallback for non-ICF / virtual methods
    if (!PatchTrainVTableEntry(0x00948FE0u, FuncToAddress(&CTrain::GetHeightAboveRoad)))
    {
        Core::Hook::Install(0x00948FE0u, &CTrain::GetHeightAboveRoad);
    }
    if (!PatchTrainVTableEntry(0x00949B70u, FuncToAddress(&CTrain::IsEngineRunningAndMoving)))
    {
        Core::Hook::Install(0x00949B70u, &CTrain::IsEngineRunningAndMoving);
    }

    // Standard inline hooks (CTrain)
    Core::Hook::Install(0x00949170u, &CTrain::Shutdown);
    Core::Hook::Install(0x00949240u, &CTrain::FindTrackNodeForDistance);
    Core::Hook::Install(0x00949390u, &CTrain::CountCarriagesBehind);
    Core::Hook::Install(0x009493B0u, &CTrain::SetDoorsSide);
    Core::Hook::Install(0x00949420u, &CTrain::GetTrainMoveSpeed);
    Core::Hook::Install(0x00949450u, &CTrain::InitDoors);
    Core::Hook::Install(0x00949590u, &CTrain::SetRandomTrainsDisabled);
    Core::Hook::Install(0x00949610u, &CTrain::SetTrainSpeed);
    Core::Hook::Install(0x00949640u, &CTrain::SetTrainCruiseSpeed);
    Core::Hook::Install(0x00949670u, &CTrain::GetRearCarriage);
    Core::Hook::Install(0x00949690u, &CTrain::GetEngine_PreserveEdx_Thunk);
    Core::Hook::Install(0x009496B0u, &CTrain::GetCarriage);
    Core::Hook::Install(0x009496E0u, &CTrain::FindClosestTrackNode);
    Core::Hook::Install(0x00949800u, &CTrain::SetStopAtStations);
    Core::Hook::Install(0x00949860u, &CTrain::GetCurrentStationIndex_PreserveEdx_Thunk);
    Core::Hook::Install(0x00949880u, &CTrain::GetStationName);
    Core::Hook::Install(0x009498C0u, &CTrain::HasSeatedPedNotExiting);
    Core::Hook::Install(0x009499A0u, &CTrain::PopulateCarriagePeds);
    Core::Hook::Install(0x00949AF0u, &CTrain::TriggerPadShake);
    Core::Hook::Install(0x00949EB0u, &CTrain::ProcessInteriorLights);
    Core::Hook::Install(0x0094A700u, &CTrain::ReadTracksDat);
    Core::Hook::Install(0x0094AA00u, &CTrain::SmoothTrackCorner);
    Core::Hook::Install(0x0094B120u, &CTrain::ClearExitingPassengers);
    Core::Hook::Install(0x0094B250u, &CTrain::ReleaseMissionTrains);
    Core::Hook::Install(0x0094B2C0u, &CTrain::IsPositionValidForTrackSpawn);
    Core::Hook::Install(0x0094B470u, &CTrain::SnapToTrack);
    Core::Hook::Install(0x0094B7B0u, &CTrain::SetTrainMatrixAndSnap);
    Core::Hook::Install(0x0094B7D0u, &CTrain::FindNextStationDist);
    Core::Hook::Install(0x0094B8F0u, &CTrain::GetClosestStationPlatformSide);
    Core::Hook::Install(0x0094B9C0u, &CTrain::GetNextStationIndex);
    Core::Hook::Install(0x0094BA20u, &CTrain::GetTimeToNextStationMs);
    Core::Hook::Install(0x0094BB60u, &CTrain::CreateNetworkObject);
    Core::Hook::Install(0x0094BBB0u, &CTrain::CalcPositionOnTrack);
    Core::Hook::Install(0x0094BE90u, &CTrain::ProcessBoardingPeds);
    Core::Hook::Install(0x0094CCB0u, &CTrain::SkipToNextStation);
    Core::Hook::Install(0x0094CE40u, &CTrain::ScalarDeletingDtor);
    Core::Hook::Install(0x0094E0B0u, &CTrain::InitTunnels);
    Core::Hook::Install(0x0094E0C0u, &CTrain::AddTunnelBox);

    // Neighboring TU hooks (Rule 7)
    IkAux::InjectHooks();
}
