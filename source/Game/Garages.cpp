#include "Game/Garages.h"

#include <cmath>
#include <cstring>

#include "Core/Hook.h"

#include "Game/DynamicEntity.h"
#include "Game/Entity.h"
#include "Game/General.h"
#include "Game/ModelInfo.h"
#include "Game/Ped.h"
#include "Game/Physical.h"
#include "Game/PlayerInfo.h"
#include "Game/Stats.h"
#include "Game/Streaming.h"
#include "Game/Vehicle.h"
#include "Game/Wanted.h"

namespace {

template <typename Ret, typename... Args>
inline Ret CallVTable(void* obj, std::size_t index, Args... args) {
    auto** vt = *reinterpret_cast<void***>(obj);
    using Fn = Ret(__thiscall*)(void*, Args...);
    return reinterpret_cast<Fn>(vt[index])(obj, args...);
}

struct CGenericPool {
    uint8_t* m_pObjects;
    int8_t* m_pFlags;
    int32_t m_nSize;
    int32_t m_nElemSize;
};

struct alignas(16) CVector4 {
    float x;
    float y;
    float z;
    float w;
};

inline uint32_t& NumGaragesRef() {
    return *reinterpret_cast<uint32_t*>(Core::Rebase(0x01354A64));
}

inline int32_t& NumSafehousesRef() {
    return *reinterpret_cast<int32_t*>(Core::Rebase(0x01354A50));
}

inline uint32_t& Unk1354A54Ref() {
    return *reinterpret_cast<uint32_t*>(Core::Rebase(0x01354A54));
}

inline uint8_t& Unk1354A60Ref() {
    return *reinterpret_cast<uint8_t*>(Core::Rebase(0x01354A60));
}

inline uint8_t& NoRespraysRef() {
    return *reinterpret_cast<uint8_t*>(Core::Rebase(0x01354A61));
}

inline uint8_t& ResprayHappenedRef() {
    return *reinterpret_cast<uint8_t*>(Core::Rebase(0x01354A62));
}

inline uint8_t& RespraysAreFreeRef() {
    return *reinterpret_cast<uint8_t*>(Core::Rebase(0x01354A63));
}

inline uint32_t& Unk1354A68Ref() {
    return *reinterpret_cast<uint32_t*>(Core::Rebase(0x01354A68));
}

inline int32_t& LastResprayGarageIndexRef() {
    return *reinterpret_cast<int32_t*>(Core::Rebase(0x01354A70));
}

inline uint32_t& Unk1354A74Ref() {
    return *reinterpret_cast<uint32_t*>(Core::Rebase(0x01354A74));
}

inline CGarage*& CameraOutsideGarageRef() {
    return *reinterpret_cast<CGarage**>(Core::Rebase(0x01354A7C));
}

inline uint32_t& WreckedRemovalCounterRef() {
    return *reinterpret_cast<uint32_t*>(Core::Rebase(0x01356110));
}

inline uint32_t& ResprayIgnorePoliceUntilRef() {
    return *reinterpret_cast<uint32_t*>(Core::Rebase(0x01356114));
}

inline uint32_t GetTimeInMs() {
    return *reinterpret_cast<uint32_t*>(Core::Rebase(0x011DDE74));
}

inline float GetTimeStep() {
    return *reinterpret_cast<float*>(Core::Rebase(0x011DDE7C));
}

inline uint32_t GetFrameCounter() {
    return *reinterpret_cast<uint32_t*>(Core::Rebase(0x011DDF38));
}

inline int32_t GetEpisodeId() {
    return *reinterpret_cast<int32_t*>(Core::Rebase(0x010F8044));
}

inline uint8_t IsCalculatingSaveSize() {
    return *reinterpret_cast<uint8_t*>(Core::Rebase(0x011DC169));
}

inline CGenericPool* GetVehiclePool() {
    return *reinterpret_cast<CGenericPool**>(Core::Rebase(0x01619240));
}

inline CVehicle* FindPlayerVehicle(int32_t playerIndex) {
    return Core::Hook::Call<CVehicle*>(0x00817F80, playerIndex);
}

inline CWanted* FindPlayerWanted() {
    return Core::Hook::Call<CWanted*>(0x00817FD0);
}

inline bool IsNetworkGame() {
    return Core::Hook::Call<uint8_t>(0x00462F90) != 0;
}

inline const CVector* GetEntityPosPtr(const CEntity* entity) {
    if (entity->m_pMatrix != nullptr) {
        return reinterpret_cast<const CVector*>(&entity->m_pMatrix->pos);
    }
    return &entity->m_vecPos;
}

inline void ShowGarageMessage(const char* gxtKey) {
    void* text = Core::Hook::CallMethod<void*>(0x007B54C0, reinterpret_cast<void*>(Core::Rebase(0x010F4CE8)), gxtKey);
    const int32_t textParam = *reinterpret_cast<int32_t*>(Core::Rebase(0x010F4F44));
    Core::Hook::Call<void>(
        0x0085DA20,
        text,
        textParam,
        0,
        -1,
        4000,
        10000,
        1,
        1,
        -1,
        -1,
        -1,
        -1,
        -1,
        -1,
        -1,
        -1,
        0);
}

// __thiscall hook trampolines (ABI-identical to __thiscall on x86 MSVC)
void __fastcall Hook_CopyGarageIntoSaveGarage(CSaveGarage* self, void* /*edx*/, const CGarage* garage) {
    self->CopyGarageIntoSaveGarage(garage);
}

CGarage* __fastcall Hook_CopyGarageOutOfSaveGarage(const CSaveGarage* self, void* /*edx*/, CGarage* garage) {
    return self->CopyGarageOutOfSaveGarage(garage);
}

int32_t __fastcall Hook_InitState(CGarage* self, void* /*edx*/) {
    return self->InitState();
}

double __fastcall Hook_GetDoorOpenRatio(const CGarage* self, void* /*edx*/) {
    return self->GetDoorOpenRatio();
}

float __fastcall Hook_CalcDistToGarageRectangleSquared(const CGarage* self, void* /*edx*/, float x, float y) {
    return self->CalcDistToGarageRectangleSquared(x, y);
}

bool __fastcall Hook_RestoreCarsForThisHideOut(CGarage* self, void* /*edx*/, CStoredCar* storedCars) {
    return self->RestoreCarsForThisHideOut(storedCars);
}

void __fastcall Hook_GaragePlayerArrestedOrDied(CGarage* self, void* /*edx*/) {
    self->PlayerArrestedOrDied();
}

bool __fastcall Hook_IsPointInsideGarage(const CGarage* self, void* /*edx*/, const CVector* point) {
    return self->IsPointInsideGarage(point);
}

bool __fastcall Hook_IsPointInsideGarageWithMargin(
    const CGarage* self,
    void* /*edx*/,
    const CVector* point,
    float margin) {
    return self->IsPointInsideGarageWithMargin(point, margin);
}

bool __fastcall Hook_OpenDoor(CGarage* self, void* /*edx*/) {
    return self->OpenDoor();
}

bool __fastcall Hook_CloseDoor(CGarage* self, void* /*edx*/) {
    return self->CloseDoor();
}

bool __fastcall Hook_IsEntityEntirelyInside3D(const CGarage* self, void* /*edx*/, CEntity* entity, float margin) {
    return self->IsEntityEntirelyInside3D(entity, margin);
}

bool __fastcall Hook_IsEntityEntirelyOutside(const CGarage* self, void* /*edx*/, CEntity* entity, float margin) {
    return self->IsEntityEntirelyOutside(entity, margin);
}

bool __fastcall Hook_AreAllPlayersOutside(const CGarage* self, void* /*edx*/, float margin) {
    return self->AreAllPlayersOutside(margin);
}

bool __fastcall Hook_IsAnyPlayerOnFootInside(const CGarage* self, void* /*edx*/, float margin) {
    return self->IsAnyPlayerOnFootInside(margin);
}

bool __fastcall Hook_IsPlayerEntirelyOutside(const CGarage* self, void* /*edx*/, float margin) {
    return self->IsPlayerEntirelyOutside(margin);
}

bool __fastcall Hook_IsEntityTouching3D(const CGarage* self, void* /*edx*/, CEntity* entity) {
    return self->IsEntityTouching3D(entity);
}

bool __fastcall Hook_IsEntityPartiallyOutside(const CGarage* self, void* /*edx*/, CEntity* entity, float margin) {
    return self->IsEntityPartiallyOutside(entity, margin);
}

void __fastcall Hook_ThrowCarsNearDoorOutOfGarage(CGarage* self, void* /*edx*/, CPhysical* excludeVeh) {
    self->ThrowCarsNearDoorOutOfGarage(excludeVeh);
}

void __fastcall Hook_RemoveFlippedOrWreckedCarsInside(CGarage* self, void* /*edx*/) {
    self->RemoveFlippedOrWreckedCarsInside();
}

void __fastcall Hook_RemoveWreckedCarsInside(CGarage* self, void* /*edx*/) {
    self->RemoveWreckedCarsInside();
}

CVector* __fastcall Hook_CalcCentre(const CGarage* self, void* /*edx*/, CVector* outCentre) {
    return self->CalcCentre(outCentre);
}

bool __fastcall Hook_IsStaticPlayerCarEntirelyInside(const CGarage* self, void* /*edx*/) {
    return self->IsStaticPlayerCarEntirelyInside();
}

int32_t __fastcall Hook_StoreAndRemoveCarsForThisHideOut(
    CGarage* self,
    void* /*edx*/,
    CStoredCar* storedCars,
    bool removeCars) {
    return self->StoreAndRemoveCarsForThisHideOut(storedCars, removeCars);
}

uint8_t __fastcall Hook_GarageUpdate(CGarage* self, void* /*edx*/, int32_t garageIndex) {
    return self->Update(garageIndex);
}

} // namespace

// ============================================================================
// CGaragesAux (neighbor TU functions in 0x008FECD0..0x008FEEFF)
// ============================================================================

namespace CGaragesAux {

// 0x008FECD0
void* __fastcall Sub_8FECD0(uint8_t* task, void* /*edx*/, CPed* self) {
    auto* taskDwords = reinterpret_cast<uint32_t*>(task);
    if (((taskDwords[3] >> 1) & 1u) != 0) {
        if ((task[12] & 1u) != 0) {
            return nullptr;
        }
        if (CallVTable<uint8_t>(task, 5, self, 1, 0) != 0) {
            taskDwords[3] |= 2u;
            return nullptr;
        }
        if ((task[12] & 1u) != 0) {
            return nullptr;
        }
        if (CallVTable<uint8_t>(task, 5, self, 2, 0) != 0) {
            taskDwords[3] |= 2u;
            return nullptr;
        }
    }

    float& timer = *reinterpret_cast<float*>(task + 0x44);
    bool ready = false;
    if (task[0x49] != 0) {
        timer -= GetTimeStep();
        if (timer <= 0.0f) {
            void* speechAudio = reinterpret_cast<uint8_t*>(self) + 0x580;
            ready = (Core::Hook::CallMethod<uint8_t>(0x00A58510, speechAudio) == 0);
        }
    } else if (timer > 0.0f) {
        timer -= GetTimeStep();
        ready = (timer <= 0.0f);
    }

    const int32_t moduleId = *reinterpret_cast<int32_t*>(Core::Rebase(0x015F73A0));
    const int32_t modelIndex = CallVTable<int32_t>(self, 75);
    if (!CStreaming::HasModelLoaded(modelIndex, moduleId)) {
        const int32_t reqModuleId = *reinterpret_cast<int32_t*>(Core::Rebase(0x015F73A0));
        const int32_t reqModelIndex = CallVTable<int32_t>(self, 75);
        CStreaming::RequestModel(reqModelIndex, reqModuleId, 8);
        ready = false;
        timer = 0.01f;
    }

    void* subTask = *reinterpret_cast<void**>(task + 0x08);
    void* matchedSubTask = nullptr;
    if (CallVTable<int32_t>(subTask, 3) == 285) {
        matchedSubTask = subTask;
        void* innerSubTask = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(matchedSubTask) + 0x14);
        if (innerSubTask != nullptr && CallVTable<int32_t>(innerSubTask, 3) == 282) {
            auto* targetEnt = *reinterpret_cast<CEntity**>(task + 0x40);
            if (targetEnt != nullptr) {
                const CVector* targetPos = GetEntityPosPtr(targetEnt);
                const float angle = static_cast<float>(Core::Hook::Call<double>(
                    0x00A4E320,
                    targetPos->x,
                    targetPos->y,
                    self->m_pMatrix->pos.x,
                    self->m_pMatrix->pos.y));
                self->SetUnkAB4(angle);
            }
        }
    }

    if (!ready) {
        return *reinterpret_cast<void**>(task + 0x08);
    }

    void* nextTask = Core::Hook::CallMethod<void*>(0x008FC610, task, self);
    if (nextTask != nullptr && matchedSubTask != nullptr) {
        Core::Hook::CallMethod<void>(0x00A1DA90, matchedSubTask, nextTask);
        return *reinterpret_cast<void**>(task + 0x08);
    }

    if (task[0x48] == 0) {
        return *reinterpret_cast<void**>(task + 0x08);
    }

    if (Core::Hook::CallMethod<uint8_t>(0x00438870, task, self, 1, 0) != 0 ||
        Core::Hook::CallMethod<uint8_t>(0x00438870, task, self, 2, 0) != 0) {
        return nullptr;
    }

    return *reinterpret_cast<void**>(task + 0x08);
}

// 0x008FEEA0
int32_t Sub_8FEEA0() {
    int32_t count = 0;
    uint8_t buffer[256]{};
    Core::Hook::Call<void>(0x008FB570, buffer, &count);
    Core::Hook::Call<void>(0x008FB840, buffer, &count);
    count = 0;
    Core::Hook::Call<void>(0x008F7810, buffer, &count);
    return Core::Hook::Call<int32_t>(0x008FE580, buffer, &count);
}

} // namespace CGaragesAux

// ============================================================================
// CSaveGarage
// ============================================================================

// 0x008FEF00
void CSaveGarage::CopyGarageIntoSaveGarage(const CGarage* garage) {
    m_nType = garage->m_nType;
    m_nState = garage->m_nState;
    m_nFlags = garage->m_nFlags;
    m_fBaseX = garage->m_fBaseX;
    m_fBaseY = garage->m_fBaseY;
    m_fBaseZ = garage->m_fBaseZ;
    m_fDelta1X = garage->m_fDelta1X;
    m_fDelta1Y = garage->m_fDelta1Y;
    m_fDelta2X = garage->m_fDelta2X;
    m_fDelta2Y = garage->m_fDelta2Y;
    m_fCeilingZ = garage->m_fCeilingZ;
    m_fDelta1Length = garage->m_fDelta1Length;
    m_fDelta2Length = garage->m_fDelta2Length;
    m_fMinX = garage->m_fMinX;
    m_fMaxX = garage->m_fMaxX;
    m_fMinY = garage->m_fMinY;
    m_fMaxY = garage->m_fMaxY;
    m_nTimeOfNextEvent = garage->m_nTimeOfNextEvent;
    m_nNameHash = garage->m_nNameHash;
    m_nOriginalType = garage->m_nOriginalType;
    m_nSafehouseIndex = garage->m_nSafehouseIndex;
}

// 0x008FEF90
CGarage* CSaveGarage::CopyGarageOutOfSaveGarage(CGarage* garage) const {
    garage->m_nType = m_nType;
    garage->m_nState = m_nState;
    garage->m_nFlags = m_nFlags;
    garage->m_fBaseX = m_fBaseX;
    garage->m_fBaseY = m_fBaseY;
    garage->m_fBaseZ = m_fBaseZ;
    garage->m_fDelta1X = m_fDelta1X;
    garage->m_fDelta1Y = m_fDelta1Y;
    garage->m_fDelta2X = m_fDelta2X;
    garage->m_fDelta2Y = m_fDelta2Y;
    garage->m_fCeilingZ = m_fCeilingZ;
    garage->m_fDelta1Length = m_fDelta1Length;
    garage->m_fDelta2Length = m_fDelta2Length;
    garage->m_fMinX = m_fMinX;
    garage->m_fMaxX = m_fMaxX;
    garage->m_fMinY = m_fMinY;
    garage->m_fMaxY = m_fMaxY;
    garage->m_nTimeOfNextEvent = m_nTimeOfNextEvent;
    garage->m_pCarToCollect = nullptr;
    garage->m_nNameHash = m_nNameHash;
    garage->m_nOriginalType = m_nOriginalType;
    garage->m_nSafehouseIndex = m_nSafehouseIndex;
    return garage;
}

// ============================================================================
// CGarage
// ============================================================================

// 0x008FF130
int32_t CGarage::InitState() {
    const int32_t type = m_nType;
    m_nFlags &= static_cast<uint8_t>(~0x10u);
    m_nState = 0;
    m_nTimeOfNextEvent = 0xFFFFFFFFu;
    m_nDoorMoveStartTime = 0;
    switch (type) {
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
        m_nState = 0;
        break;
    case 2:
        m_nState = 1;
        break;
    default:
        break;
    }
    return type;
}

// 0x008FF180
double CGarage::GetDoorOpenRatio() const {
    const auto* mat = reinterpret_cast<const float*>(m_pDoorObject->m_pMatrix);
    const double upX = static_cast<double>(mat[4]);
    const double upY = static_cast<double>(mat[5]);
    const double upZ = static_cast<double>(mat[6]);
    const float invHalfPi = *reinterpret_cast<const float*>(Core::Rebase(0x00D644C4));
    return std::atan2(upZ, std::sqrt(upY * upY + upX * upX)) * static_cast<double>(invHalfPi);
}

// 0x008FF340
float CGarage::CalcDistToGarageRectangleSquared(float x, float y) const {
    float dx = 0.0f;
    if (m_fMinX > x) {
        dx = x - m_fMinX;
    } else if (x > m_fMaxX) {
        dx = x - m_fMaxX;
    }

    float dy = 0.0f;
    if (m_fMinY > y) {
        dy = y - m_fMinY;
    } else if (y > m_fMaxY) {
        dy = y - m_fMaxY;
    }

    return dy * dy + dx * dx;
}

// 0x008FF3D0
bool CGarage::RestoreCarsForThisHideOut(CStoredCar* storedCars) {
    bool allLoaded = true;
    const int32_t moduleId = *reinterpret_cast<int32_t*>(Core::Rebase(0x015F73A0));
    for (int32_t i = 0; i < CGarages::MAX_CARS_PER_SAFEHOUSE; ++i) {
        if (Core::Hook::CallMethod<uint8_t>(0x00C8A5F0, &storedCars[i]) != 0) {
            const uint16_t modelIndex = storedCars[i].m_nModelIndex;
            if (!CStreaming::HasModelLoaded(modelIndex, moduleId)) {
                CStreaming::RequestModel(modelIndex, moduleId, 8);
                allLoaded = false;
            }
        }
    }

    if (!allLoaded) {
        return false;
    }

    for (int32_t i = 0; i < CGarages::MAX_CARS_PER_SAFEHOUSE; ++i) {
        if (Core::Hook::CallMethod<uint8_t>(0x00C8A5F0, &storedCars[i]) != 0) {
            if (Core::Hook::CallMethod<void*>(0x00C8A600, &storedCars[i]) != nullptr) {
                Core::Hook::CallMethod<void>(0x00C8A5E0, &storedCars[i]);
            }
        }
    }
    return true;
}

// 0x008FF480
void CGarage::PlayerArrestedOrDied() {
    switch (m_nType) {
    case 1u:
    case 3u:
    case 4u:
    case 5u:
        if (static_cast<uint8_t>(m_nState - 1u) <= 2u) {
            m_nState = 2u;
        }
        break;
    case 2u:
        if (m_nState == 0u || static_cast<uint8_t>(m_nState - 2u) <= 1u) {
            m_nState = 3u;
        }
        break;
    default:
        break;
    }
}

// 0x008FF4D0
bool CGarage::IsPointInsideGarage(const CVector* point) const {
    const float z = point->z;
    if (m_fBaseZ > z || z > m_fCeilingZ) {
        return false;
    }
    const float dx = point->x - m_fBaseX;
    const float dy = point->y - m_fBaseY;
    const float proj1 = m_fDelta1X * dx + m_fDelta1Y * dy;
    if (proj1 < 0.0f || proj1 > m_fDelta1Length) {
        return false;
    }
    const float proj2 = m_fDelta2X * dx + m_fDelta2Y * dy;
    return proj2 >= 0.0f && proj2 <= m_fDelta2Length;
}

// 0x008FF550
bool CGarage::IsPointInsideGarageWithMargin(const CVector* point, float margin) const {
    const float z = point->z;
    if (m_fBaseZ - margin > z || z > m_fCeilingZ + margin) {
        return false;
    }
    const float dx = point->x - m_fBaseX;
    const float dy = point->y - m_fBaseY;
    const float proj1 = m_fDelta1X * dx + m_fDelta1Y * dy;
    if (-margin > proj1 || proj1 > m_fDelta1Length + margin) {
        return false;
    }
    const float proj2 = m_fDelta2X * dx + m_fDelta2Y * dy;
    return -margin <= proj2 && proj2 <= m_fDelta2Length + margin;
}

// 0x008FFB50
bool CGarage::OpenDoor() {
    m_nFlags |= 0x20u;
    bool timedOut = false;
    const uint32_t now = GetTimeInMs();
    if ((m_nFlags & 0x10u) == 0) {
        m_nDoorMoveStartTime = now;
    }
    if (now > m_nDoorMoveStartTime + 5000u) {
        timedOut = true;
        m_nFlags &= static_cast<uint8_t>(~0x20u);
    }

    if (m_pDoorObject == nullptr || m_pDoorObject->m_pPhysicsInst == nullptr) {
        return false;
    }

    m_pDoorObject->SetPhysFlag(0u, 0u);
    Core::Hook::CallMethod<void>(0x008E2670, m_pDoorObject, 1.0f, 0);

    const float ratio = static_cast<float>(GetDoorOpenRatio());
    const uint32_t frame = GetFrameCounter();
    if (!timedOut &&
        ratio <= 0.98000002f &&
        (ratio <= 0.5f || m_fPrevDoorRatio < ratio || m_nLastDoorUpdateFrame != frame - 1u)) {
        m_fPrevDoorRatio = ratio;
        m_nLastDoorUpdateFrame = frame;
        return false;
    }

    Core::Hook::CallMethod<void>(0x008E2670, m_pDoorObject, 1.0f, 1);
    m_pDoorObject->SetPhysFlag(1u, 0u);
    return true;
}

// 0x008FFC20
bool CGarage::CloseDoor() {
    m_nFlags |= 0x20u;
    bool timedOut = false;
    const uint32_t now = GetTimeInMs();
    if ((m_nFlags & 0x10u) == 0) {
        m_nDoorMoveStartTime = now;
    }
    if (now > m_nDoorMoveStartTime + 5000u) {
        timedOut = true;
        m_nFlags &= static_cast<uint8_t>(~0x20u);
    }

    if (m_pDoorObject == nullptr || m_pDoorObject->m_pPhysicsInst == nullptr) {
        return timedOut;
    }

    m_pDoorObject->SetPhysFlag(0u, 0u);
    Core::Hook::CallMethod<void>(0x008E2670, m_pDoorObject, 0.000099999997f, 0);

    const float ratio = static_cast<float>(GetDoorOpenRatio());
    const uint32_t frame = GetFrameCounter();
    if (!timedOut &&
        ratio >= 0.02f &&
        (ratio >= 0.5f || ratio < m_fPrevDoorRatio || m_nLastDoorUpdateFrame != frame - 1u)) {
        m_fPrevDoorRatio = ratio;
        m_nLastDoorUpdateFrame = frame;
        return false;
    }

    m_pDoorObject->SetPhysFlag(1u, 0u);
    return true;
}

// 0x008FFD00
bool CGarage::IsEntityEntirelyInside3D(CEntity* entity, float margin) const {
    const CVector* pos = GetEntityPosPtr(entity);
    if (m_fMinX - margin > pos->x || pos->x > m_fMaxX + margin) {
        return false;
    }
    if (m_fMinY - margin > pos->y || pos->y > m_fMaxY + margin) {
        return false;
    }
    if (m_fBaseZ - margin > pos->z || pos->z > m_fCeilingZ + margin) {
        return false;
    }

    CVector4 worldMin{};
    CVector4 worldMax{};
    void* boundMin = CallVTable<void*>(entity, 24);
    void* mat1 = Core::Hook::CallMethod<void*>(0x00447980, entity);
    Core::Hook::Call<void>(0x00C2FCC0, &worldMin, mat1, boundMin);

    void* boundMax = CallVTable<void*>(entity, 25);
    void* mat2 = Core::Hook::CallMethod<void*>(0x00447980, entity);
    Core::Hook::Call<void>(0x00C2FCC0, &worldMax, mat2, boundMax);

    const float midZ = (worldMax.z + worldMin.z) * 0.5f;
    CVector pt{};

    pt = {worldMin.x, worldMin.y, midZ};
    if (!IsPointInsideGarageWithMargin(&pt, margin)) {
        return false;
    }
    pt = {worldMin.x, worldMax.y, midZ};
    if (!IsPointInsideGarageWithMargin(&pt, margin)) {
        return false;
    }
    pt = {worldMax.x, worldMin.y, midZ};
    if (!IsPointInsideGarageWithMargin(&pt, margin)) {
        return false;
    }
    pt = {worldMax.x, worldMax.y, midZ};
    return IsPointInsideGarageWithMargin(&pt, margin);
}

// 0x008FFF00
bool CGarage::IsEntityEntirelyOutside(CEntity* entity, float margin) const {
    const CVector* pos = GetEntityPosPtr(entity);
    if (pos->x > m_fMinX - margin &&
        m_fMaxX + margin > pos->x &&
        pos->y > m_fMinY - margin &&
        m_fMaxY + margin > pos->y) {
        return false;
    }

    if (entity->m_pMatrix == nullptr) {
        entity->AllocateStaticMatrix();
        Core::Hook::CallMethod<void>(0x009E9440, &entity->m_vecPos, entity->m_pMatrix);
    }

    CVector4 worldMin{};
    CVector4 worldMax{};
    void* boundMin = CallVTable<void*>(entity, 24);
    Core::Hook::Call<void>(0x00C2FCC0, &worldMin, entity->m_pMatrix, boundMin);

    if (entity->m_pMatrix == nullptr) {
        entity->AllocateStaticMatrix();
        Core::Hook::CallMethod<void>(0x009E9440, &entity->m_vecPos, entity->m_pMatrix);
    }

    void* boundMax = CallVTable<void*>(entity, 25);
    Core::Hook::Call<void>(0x00C2FCC0, &worldMax, entity->m_pMatrix, boundMax);

    CVector pt{};
    pt = {worldMin.x, worldMin.y, worldMin.z};
    if (IsPointInsideGarageWithMargin(&pt, margin)) {
        return false;
    }
    pt = {worldMax.x, worldMax.y, worldMax.z};
    if (IsPointInsideGarageWithMargin(&pt, margin)) {
        return false;
    }
    pt = {worldMin.x, worldMin.y, worldMax.z};
    if (IsPointInsideGarageWithMargin(&pt, margin)) {
        return false;
    }
    pt = {worldMin.x, worldMax.y, worldMax.z};
    if (IsPointInsideGarageWithMargin(&pt, margin)) {
        return false;
    }
    pt = {worldMin.x, worldMax.y, worldMin.z};
    if (IsPointInsideGarageWithMargin(&pt, margin)) {
        return false;
    }
    pt = {worldMax.x, worldMax.y, worldMin.z};
    if (IsPointInsideGarageWithMargin(&pt, margin)) {
        return false;
    }
    pt = {worldMax.x, worldMin.y, worldMin.z};
    if (IsPointInsideGarageWithMargin(&pt, margin)) {
        return false;
    }
    pt = {worldMax.x, worldMin.y, worldMax.z};
    return !IsPointInsideGarageWithMargin(&pt, margin);
}

// 0x00900160
bool CGarage::AreAllPlayersOutside(float margin) const {
    for (uint32_t i = 0; i < 32u; ++i) {
        CPlayerInfo* playerInfo = CPlayerInfo::GetPlayerInfo(i);
        if (playerInfo == nullptr) {
            continue;
        }
        CPed* ped = CPlayerInfo::GetPlayerInfo(i)->m_pPed;
        if (ped == nullptr) {
            continue;
        }

        bool outside = false;
        if ((ped->m_nPedFlags2 & 4u) != 0 && ped->m_pMyVehicle != nullptr) {
            outside = IsEntityEntirelyOutside(ped->m_pMyVehicle, margin);
        } else {
            outside = IsEntityEntirelyOutside(ped, margin);
        }
        if (!outside) {
            return false;
        }
    }
    return true;
}

// 0x009001D0
bool CGarage::IsAnyPlayerOnFootInside(float margin) const {
    if (!IsNetworkGame()) {
        return false;
    }

    for (uint32_t i = 0; i < 32u; ++i) {
        CPlayerInfo* playerInfo = CPlayerInfo::GetPlayerInfo(i);
        if (playerInfo == nullptr) {
            continue;
        }
        CPed* ped = CPlayerInfo::GetPlayerInfo(i)->m_pPed;
        if (ped == nullptr) {
            continue;
        }
        if ((ped->m_nPedFlags2 & 4u) == 0) {
            const auto* pos = reinterpret_cast<const CVector*>(&ped->m_pMatrix->pos);
            if (IsPointInsideGarageWithMargin(pos, margin)) {
                return true;
            }
        }
    }
    return false;
}

// 0x00900240
bool CGarage::IsPlayerEntirelyOutside(float margin) const {
    CEntity* entity = FindPlayerVehicle(0);
    if (entity != nullptr) {
        entity = FindPlayerVehicle(0);
    } else {
        entity = CPlayerInfo::FindPlayerPed(0);
    }
    return IsEntityEntirelyOutside(entity, margin);
}

// 0x00900290
bool CGarage::IsEntityTouching3D(CEntity* entity) const {
    const float radius = static_cast<float>(CallVTable<double>(entity, 22));
    const CVector* pos = GetEntityPosPtr(entity);
    if (m_fMinX - radius > pos->x || pos->x > m_fMaxX + radius) {
        return false;
    }
    if (m_fMinY - radius > pos->y || pos->y > m_fMaxY + radius) {
        return false;
    }
    if (m_fBaseZ - radius > pos->z || pos->z > m_fCeilingZ + radius) {
        return false;
    }

    CVector4 worldMin{};
    CVector4 worldMax{};
    void* boundMin = CallVTable<void*>(entity, 24);
    void* mat1 = Core::Hook::CallMethod<void*>(0x00447980, entity);
    Core::Hook::Call<void>(0x00C2FCC0, &worldMin, mat1, boundMin);

    void* boundMax = CallVTable<void*>(entity, 25);
    void* mat2 = Core::Hook::CallMethod<void*>(0x00447980, entity);
    Core::Hook::Call<void>(0x00C2FCC0, &worldMax, mat2, boundMax);

    CVector pt{};
    pt = {worldMin.x, worldMin.y, worldMin.z};
    if (IsPointInsideGarage(&pt)) {
        return true;
    }
    pt = {worldMax.x, worldMax.y, worldMax.z};
    if (IsPointInsideGarage(&pt)) {
        return true;
    }
    pt = {worldMin.x, worldMin.y, worldMax.z};
    if (IsPointInsideGarage(&pt)) {
        return true;
    }
    pt = {worldMin.x, worldMax.y, worldMax.z};
    if (IsPointInsideGarage(&pt)) {
        return true;
    }
    pt = {worldMin.x, worldMax.y, worldMin.z};
    if (IsPointInsideGarage(&pt)) {
        return true;
    }
    pt = {worldMax.x, worldMax.y, worldMin.z};
    if (IsPointInsideGarage(&pt)) {
        return true;
    }
    pt = {worldMax.x, worldMin.y, worldMin.z};
    if (IsPointInsideGarage(&pt)) {
        return true;
    }
    pt = {worldMax.x, worldMin.y, worldMax.z};
    return IsPointInsideGarage(&pt);
}

// 0x009004D0
bool CGarage::IsEntityPartiallyOutside(CEntity* entity, float margin) const {
    if (entity->m_pMatrix == nullptr) {
        entity->AllocateStaticMatrix();
        Core::Hook::CallMethod<void>(0x009E9440, &entity->m_vecPos, entity->m_pMatrix);
    }

    CVector4 worldMin{};
    CVector4 worldMax{};
    void* boundMin = CallVTable<void*>(entity, 24);
    Core::Hook::Call<void>(0x00C2FCC0, &worldMin, entity->m_pMatrix, boundMin);

    if (entity->m_pMatrix == nullptr) {
        entity->AllocateStaticMatrix();
        Core::Hook::CallMethod<void>(0x009E9440, &entity->m_vecPos, entity->m_pMatrix);
    }

    void* boundMax = CallVTable<void*>(entity, 25);
    Core::Hook::Call<void>(0x00C2FCC0, &worldMax, entity->m_pMatrix, boundMax);

    CVector pt{};
    pt = {worldMin.x, worldMin.y, worldMin.z};
    if (!IsPointInsideGarageWithMargin(&pt, margin)) {
        return true;
    }
    pt = {worldMax.x, worldMax.y, worldMax.z};
    if (!IsPointInsideGarageWithMargin(&pt, margin)) {
        return true;
    }
    pt = {worldMin.x, worldMin.y, worldMax.z};
    if (!IsPointInsideGarageWithMargin(&pt, margin)) {
        return true;
    }
    pt = {worldMin.x, worldMax.y, worldMax.z};
    if (!IsPointInsideGarageWithMargin(&pt, margin)) {
        return true;
    }
    pt = {worldMin.x, worldMax.y, worldMin.z};
    if (!IsPointInsideGarageWithMargin(&pt, margin)) {
        return true;
    }
    pt = {worldMax.x, worldMax.y, worldMin.z};
    if (!IsPointInsideGarageWithMargin(&pt, margin)) {
        return true;
    }
    pt = {worldMax.x, worldMin.y, worldMin.z};
    if (!IsPointInsideGarageWithMargin(&pt, margin)) {
        return true;
    }
    pt = {worldMax.x, worldMin.y, worldMax.z};
    return !IsPointInsideGarageWithMargin(&pt, margin);
}

// 0x009006C0
void CGarage::ThrowCarsNearDoorOutOfGarage(CPhysical* excludeVeh) {
    CGenericPool* pool = GetVehiclePool();
    int32_t idx = pool->m_nSize;
    while (idx != 0) {
        --idx;
        if (pool->m_pFlags[idx] < 0) {
            continue;
        }
        auto* veh = reinterpret_cast<CPhysical*>(pool->m_pObjects + idx * pool->m_nElemSize);
        if (veh == nullptr || veh == excludeVeh) {
            continue;
        }
        if (IsEntityTouching3D(veh) && IsEntityPartiallyOutside(veh, 0.0f)) {
            const float dx = veh->m_pMatrix->pos.x - (m_fMaxX + m_fMinX) * 0.5f;
            const float dy = veh->m_pMatrix->pos.y - (m_fMaxY + m_fMinY) * 0.5f;
            const float distSq = dy * dy + dx * dx;
            const float invLen = (distSq == 0.0f) ? 0.0f : (1.0f / std::sqrt(distSq));
            const float dt = GetTimeStep();
            const float pushX = dt * (((invLen * dx) * 0.02f) * 50.0f);
            const float pushY = dt * (((invLen * dy) * 0.02f) * 50.0f);
            const float pushZ = (((invLen * 0.0f) * 0.02f) * 50.0f) * dt;

            CVector4 tmpVel{};
            auto* curVel = CallVTable<float*>(veh, 59, &tmpVel);
            CVector newSpeed{curVel[0] + pushX, curVel[1] + pushY, curVel[2] + pushZ};
            veh->SetMoveSpeed(&newSpeed);
        }
    }
}

// 0x00900890
void CGarage::RemoveFlippedOrWreckedCarsInside() {
    CGenericPool* pool = GetVehiclePool();
    for (int32_t i = pool->m_nSize - 1; i > 0; --i) {
        if (pool->m_pFlags[i] < 0) {
            continue;
        }
        auto* veh = reinterpret_cast<CDynamicEntity*>(pool->m_pObjects + i * pool->m_nElemSize);
        if (veh == nullptr) {
            continue;
        }

        const uint32_t vehType = *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(veh) + 0x1350);
        if (vehType > 1u) {
            continue;
        }

        const auto* mat = veh->m_pMatrix;
        if (!IsPointInsideGarage(reinterpret_cast<const CVector*>(&mat->pos))) {
            continue;
        }

        const bool isWrecked = (veh->m_nFlags2 & 0x7C00u) == 0x0C00u;
        const bool isFlipped = mat->up.z < 0.5f;
        if (!isWrecked && !isFlipped) {
            continue;
        }

        if (CallVTable<uint8_t>(veh, 13) == 0) {
            continue;
        }

        void* netObj = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(veh) + 0x6C);
        if (netObj != nullptr) {
            if (CallVTable<uint8_t>(netObj, 24) == 0) {
                continue;
            }
            void* netObj2 = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(veh) + 0x6C);
            if (netObj2 != nullptr && *reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(netObj2) + 0x0E) != 0) {
                continue;
            }
        }

        Core::Hook::Call<void>(0x008173C0, veh, 0);
        void* vehFactory = *reinterpret_cast<void**>(Core::Rebase(0x015F5514));
        CallVTable<void>(vehFactory, 2, veh);
    }
}

// 0x00900960
void CGarage::RemoveWreckedCarsInside() {
    CGenericPool* pool = GetVehiclePool();
    for (int32_t i = pool->m_nSize - 1; i > 0; --i) {
        if (pool->m_pFlags[i] < 0) {
            continue;
        }
        auto* veh = reinterpret_cast<CDynamicEntity*>(pool->m_pObjects + i * pool->m_nElemSize);
        if (veh == nullptr) {
            continue;
        }

        const uint32_t vehType = *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(veh) + 0x1350);
        if (vehType > 1u || (veh->m_nFlags2 & 0x7C00u) != 0x0C00u) {
            continue;
        }

        if (!IsEntityTouching3D(veh)) {
            continue;
        }

        const bool shouldRemove = (m_nState == 0u) || IsEntityPartiallyOutside(veh, 0.0f);
        void* netObj = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(veh) + 0x6C);
        if (netObj != nullptr) {
            if (CallVTable<uint8_t>(netObj, 24) == 0) {
                continue;
            }
            void* netObj2 = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(veh) + 0x6C);
            if (netObj2 != nullptr && *reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(netObj2) + 0x0E) != 0) {
                continue;
            }
        }

        if (!shouldRemove) {
            continue;
        }

        void* vehFactory = *reinterpret_cast<void**>(Core::Rebase(0x015F5514));
        if (CallVTable<uint8_t>(veh, 13) != 0) {
            Core::Hook::Call<void>(0x008173C0, veh, 0);
            CallVTable<void>(vehFactory, 2, veh);
        } else if (++WreckedRemovalCounterRef() > 100u) {
            Core::Hook::Call<void>(0x008173C0, veh, 0);
            CallVTable<void>(vehFactory, 2, veh);
            WreckedRemovalCounterRef() = 0;
        }
    }
}

// 0x00900AC0
CVector* CGarage::CalcCentre(CVector* outCentre) const {
    outCentre->x = m_fBaseX + (m_fDelta2X * m_fDelta2Length + m_fDelta1X * m_fDelta1Length) * 0.5f;
    outCentre->y = m_fBaseY + (m_fDelta2Y * m_fDelta2Length + m_fDelta1Y * m_fDelta1Length) * 0.5f;
    outCentre->z = (m_fCeilingZ + m_fBaseZ) * 0.5f;
    return outCentre;
}

// 0x00900BF0
bool CGarage::IsStaticPlayerCarEntirelyInside() const {
    CVehicle* veh = FindPlayerVehicle(0);
    if (veh == nullptr) {
        return false;
    }

    const uint32_t vehType = *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(FindPlayerVehicle(0)) + 0x1350);
    if (vehType != 0u && vehType != 1u) {
        return false;
    }

    CPed* playerPed = CPlayerInfo::FindPlayerPed(0);
    auto* pedIntel = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(playerPed) + 0x224);
    if (Core::Hook::CallMethod<void*>(0x00426850, pedIntel + 0x44, 0x2E2) != nullptr) {
        return false;
    }

    veh = FindPlayerVehicle(0);
    const auto* mat = veh->m_pMatrix;
    if (m_fMinX > mat->pos.x || mat->pos.x > m_fMaxX) {
        return false;
    }
    if (m_fMinY > mat->pos.y || mat->pos.y > m_fMaxY) {
        return false;
    }

    CVector4 tmpVel{};
    const auto* vel = CallVTable<const float*>(veh, 59, &tmpVel);
    const float absX = std::fabs(vel[0]);
    if (absX > 0.0099999998f) {
        return false;
    }

    vel = CallVTable<const float*>(veh, 59, &tmpVel);
    const float absY = std::fabs(vel[1]);
    if (absY > 0.0099999998f) {
        return false;
    }

    vel = CallVTable<const float*>(veh, 59, &tmpVel);
    const float absZ = std::fabs(vel[2]);
    if (absZ > 0.0099999998f) {
        return false;
    }

    if ((absZ * absZ + absY * absY) + absX * absX > 0.000099999997f) {
        return false;
    }

    return IsEntityEntirelyInside3D(veh, 0.5f);
}

// 0x00900DF0
int32_t CGarage::StoreAndRemoveCarsForThisHideOut(CStoredCar* storedCars, bool removeCars) {
    CVector centre{};
    CalcCentre(&centre);

    for (int32_t i = 0; i < CGarages::MAX_CARS_PER_SAFEHOUSE; ++i) {
        Core::Hook::CallMethod<void>(0x00C8A5E0, &storedCars[i]);
    }

    CVehicle* closest[CGarages::MAX_CARS_PER_SAFEHOUSE] = {nullptr, nullptr};
    float closestDist[CGarages::MAX_CARS_PER_SAFEHOUSE] = {99999.898f, 99999.898f};

    CGenericPool* pool = GetVehiclePool();
    int32_t idx = pool->m_nSize;
    while (idx != 0) {
        --idx;
        if (pool->m_pFlags[idx] < 0) {
            continue;
        }
        auto* veh = reinterpret_cast<CVehicle*>(pool->m_pObjects + idx * pool->m_nElemSize);
        if (veh == nullptr) {
            continue;
        }
        if (!IsPointInsideGarage(reinterpret_cast<const CVector*>(&veh->m_pMatrix->pos))) {
            continue;
        }
        if (veh->m_nCreatedBy == 2 || veh->HasAnyOccupants()) {
            continue;
        }

        const uint32_t subType = *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(veh) + 0x1354);
        if ((subType >= 2u && subType != 4u) || !CGarages::CanVehicleBeSavedInGarage(veh)) {
            continue;
        }

        const float dx = veh->m_pMatrix->pos.x - centre.x;
        const float dy = veh->m_pMatrix->pos.y - centre.y;
        const float dz = veh->m_pMatrix->pos.z - centre.z;
        const float dist = std::sqrt((dz * dz + dy * dy) + dx * dx);

        if (dist < closestDist[0]) {
            closest[1] = closest[0];
            closestDist[1] = closestDist[0];
            closest[0] = veh;
            closestDist[0] = dist;
        } else if (dist < closestDist[1]) {
            closest[1] = veh;
            closestDist[1] = dist;
        }
    }

    int32_t storedCount = 0;
    for (int32_t i = 0; i < CGarages::MAX_CARS_PER_SAFEHOUSE; ++i) {
        CVehicle* veh = closest[i];
        if (veh == nullptr) {
            continue;
        }
        void* netObj = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(veh) + 0x6C);
        if (netObj != nullptr && *reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(netObj) + 0x0E) != 0) {
            continue;
        }

        Core::Hook::CallMethod<void>(0x00C8A430, &storedCars[storedCount], veh);
        if (removeCars) {
            void* vehFactory = *reinterpret_cast<void**>(Core::Rebase(0x015F5514));
            CallVTable<void>(vehFactory, 2, veh);
        }
        ++storedCount;
    }

    for (int32_t i = storedCount; i < CGarages::MAX_CARS_PER_SAFEHOUSE; ++i) {
        Core::Hook::CallMethod<void>(0x00C8A5E0, &storedCars[i]);
    }

    return storedCount;
}

// 0x00901230
uint8_t CGarage::Update(int32_t garageIndex) {
    bool colorChanged = false;
    CPed* playerPed = CPlayerInfo::FindPlayerPed(0);
    auto* playerInfo = reinterpret_cast<CPlayerInfo*>(playerPed->m_pPlayerInfo);
    m_nFlags &= static_cast<uint8_t>(~0x20u);

    if (m_nState <= 5u &&
        CPlayerInfo::FindPlayerPed(0) != nullptr &&
        (m_nFlags & 8u) == 0 &&
        m_nType != 5u &&
        FindPlayerVehicle(0) != nullptr) {
        CPed* checkPed = CPlayerInfo::FindPlayerPed(0);
        if (IsEntityEntirelyInside3D(checkPed, 1.0f)) {
            CameraOutsideGarageRef() = this;
            Core::Hook::Call<void>(0x004255A0, 0x100);
        }
    }

    auto clearPlayerGarageLock = [playerInfo]() {
        *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(playerInfo) + 0x4BC) &= ~4u;
        CWanted* wanted = FindPlayerWanted();
        *reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(wanted) + 0x5A) &= static_cast<uint8_t>(~2u);
    };

    switch (m_nType) {
    case 1u:
        switch (m_nState) {
        case 0u: {
            CEntity* target = m_pCarToCollect;
            if (target != nullptr && FindPlayerVehicle(0) == target) {
                CVehicle* pv1 = FindPlayerVehicle(0);
                CVehicle* pv2 = FindPlayerVehicle(0);
                if (CalcDistToGarageRectangleSquared(pv2->m_pMatrix->pos.x, pv1->m_pMatrix->pos.y) < 64.0f) {
                    m_nState = 3u;
                }
            }
            break;
        }
        case 1u: {
            CVector c1{};
            CVector c2{};
            CVector c3{};
            CVector c4{};
            const float centerY = (m_fMaxY + m_fMinY) * 0.5f;
            const float centerX = (m_fMaxX + m_fMinX) * 0.5f;
            const float dy = CPlayerInfo::FindPlayerCoors(&c1)->y - centerY;
            const float dySq = (CPlayerInfo::FindPlayerCoors(&c2)->y - centerY) * dy;
            const float dx = CPlayerInfo::FindPlayerCoors(&c3)->x - centerX;
            const float distSq = (CPlayerInfo::FindPlayerCoors(&c4)->x - centerX) * dx + dySq;
            if (distSq > 900.0f) {
                if ((GetFrameCounter() & 0x1Fu) == 0 &&
                    (m_pCarToCollect == nullptr || !IsEntityTouching3D(m_pCarToCollect))) {
                    m_nFlags |= 1u;
                    m_nState = 2u;
                }
            } else if (IsNetworkGame() || FindPlayerVehicle(0) != m_pCarToCollect) {
                if (m_pCarToCollect != nullptr && IsEntityEntirelyInside3D(m_pCarToCollect, 0.0f)) {
                    AreAllPlayersOutside(0.0f);
                    if (!IsNetworkGame()) {
                        *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(playerInfo) + 0x4BC) |= 4u;
                        CWanted* wanted = FindPlayerWanted();
                        *reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(wanted) + 0x5A) |= 2u;
                    }
                    m_nFlags &= static_cast<uint8_t>(~1u);
                    m_nState = 2u;
                }
            }
            break;
        }
        case 2u:
            if (m_pCarToCollect != nullptr) {
                ThrowCarsNearDoorOutOfGarage(reinterpret_cast<CPhysical*>(m_pCarToCollect));
            }
            if (CloseDoor()) {
                if ((m_nFlags & 1u) != 0) {
                    m_nState = 0u;
                } else {
                    if (m_pCarToCollect != nullptr) {
                        CEntity* collected = m_pCarToCollect;
                        m_nState = 5u;
                        CVehicle::GetVehicleAnimGroupIndex(reinterpret_cast<int32_t>(collected));
                        m_pCarToCollect = nullptr;
                    } else {
                        m_nState = 0u;
                    }
                    if (!IsNetworkGame()) {
                        clearPlayerGarageLock();
                    }
                }
            }
            break;
        case 3u:
            if (OpenDoor()) {
                m_nState = 1u;
            }
            break;
        default:
            break;
        }
        break;

    case 2u:
        switch (m_nState) {
        case 0u: {
            if (NoRespraysRef() != 0) {
                break;
            }
            void* fadeMgr = reinterpret_cast<void*>(Core::Rebase(0x011DC4B0));
            if (GetTimeInMs() > m_nTimeOfNextEvent &&
                Core::Hook::CallMethod<uint8_t>(0x00833500, fadeMgr) == 0) {
                if (!IsNetworkGame()) {
                    Core::Hook::Call<void>(0x007B7760, 180, 0);
                    Core::Hook::Call<void>(0x008BB440);
                    CVector outPos{};
                    CVector* pos = playerInfo->GetPos(&outPos);
                    Core::Hook::Call<void>(0x0081B890, pos, 4000.0f, 1, 1, 1, m_pDoorObject);
                }
                IsNetworkGame();
                Core::Hook::CallMethod<void>(0x008334B0, fadeMgr, 400, 0, 0);
                m_nState = 3u;

                bool chargedWork = false;
                CWanted* wanted = FindPlayerWanted();
                const bool hadWanted = wanted->GetWantedLevel() != 0;
                if (hadWanted) {
                    chargedWork = true;
                    CPed* ped = CPlayerInfo::FindPlayerPed(0);
                    Core::Hook::CallMethod<void>(0x009BEEF0, ped, 0, 0);
                    auto& wantedFlag = *reinterpret_cast<uint8_t*>(Core::Rebase(0x018A82CD));
                    if (wantedFlag != 0) {
                        wantedFlag = 0;
                    }
                }

                CVehicle* veh = FindPlayerVehicle(0);
                if (veh != nullptr && Core::Hook::CallMethod<uint8_t>(0x004443C0, veh) == 0) {
                    const uint32_t vehType = *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(veh) + 0x1350);
                    if (vehType <= 1u && (veh->m_nFlags2 & 0x7C00u) != 0x0C00u) {
                        if (CallVTable<double>(veh, 63) < 970.0) {
                            chargedWork = true;
                        }
                        const float curHealth = static_cast<float>(CallVTable<double>(veh, 63));
                        const float newHealth = (curHealth >= 1000.0f) ? curHealth : 1000.0f;
                        CallVTable<void>(veh, 61, newHealth, 0);

                        if (vehType != 0u) {
                            *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(veh) + 0x148C) = 0.0f;
                        } else {
                            *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(veh) + 0x14E4) = 0.0f;
                        }
                        CallVTable<void>(veh, 101);
                        Core::Hook::Call<void>(0x00962B90, 282, 1.0f);

                        if (veh->m_pMatrix->up.z < 0.0f) {
                            veh->m_pMatrix->up.x = -veh->m_pMatrix->up.x;
                            veh->m_pMatrix->up.y = -veh->m_pMatrix->up.y;
                            veh->m_pMatrix->up.z = -veh->m_pMatrix->up.z;
                            veh->m_pMatrix->right.x = -veh->m_pMatrix->right.x;
                            veh->m_pMatrix->right.y = -veh->m_pMatrix->right.y;
                            veh->m_pMatrix->right.z = -veh->m_pMatrix->right.z;
                        }

                        colorChanged = false;
                        if ((*reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(veh) + 0x14C4) & 2u) == 0) {
                            uint8_t c1 = 0;
                            uint8_t c2 = 0;
                            uint8_t c3 = 0;
                            uint8_t c4 = 0;
                            void** modelInfoPtrs = reinterpret_cast<void**>(Core::Rebase(0x015F73B0));
                            Core::Hook::CallMethod<void>(
                                0x00BE69A0,
                                modelInfoPtrs[veh->m_nModelIndex],
                                veh,
                                &c1,
                                &c2,
                                &c3,
                                &c4);

                            auto* vehColors = reinterpret_cast<uint8_t*>(veh) + 0xFE4;
                            if (vehColors[0] != c1 || vehColors[1] != c2 || vehColors[2] != c3 || vehColors[3] != c4) {
                                colorChanged = true;
                            }
                            vehColors[0] = c1;
                            vehColors[1] = c2;
                            vehColors[2] = c3;
                            vehColors[3] = c4;
                            veh->ResetDrawHandler();

                            if (m_pDoorObject != nullptr) {
                                const CVector* doorPos = GetEntityPosPtr(m_pDoorObject);
                                CVector4 sprayPos{doorPos->x, doorPos->y, m_fBaseZ, 0.0f};
                                CVector4 sprayDir{
                                    m_pDoorObject->m_pMatrix->at.x,
                                    m_pDoorObject->m_pMatrix->at.y,
                                    0.0f,
                                    0.0f};
                                Core::Hook::CallMethod<void>(0x0042F5D0, &sprayDir);
                                Core::Hook::CallMethod<void>(
                                    0x00C7B620,
                                    reinterpret_cast<void*>(Core::Rebase(0x01706EB0)),
                                    veh,
                                    &sprayPos,
                                    &sprayDir);
                            }
                        }

                        *reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(veh) + 0xF6B) &= static_cast<uint8_t>(~2u);
                        *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(veh) + 0x1118) = 0.0f;
                    }

                    if (RespraysAreFreeRef() != 0) {
                        ShowGarageMessage("GA_22");
                        RespraysAreFreeRef() = 0;
                    } else if (chargedWork) {
                        if (!IsNetworkGame()) {
                            playerInfo->AddMoney(-100);
                        }
                        Core::Hook::Call<void>(0x00962B90, 90, 100.0f);
                        const int32_t modelIdx = veh->m_nModelIndex;
                        if (hadWanted) {
                            if (Core::Hook::Call<uint8_t>(0x0083AD70, 24, modelIdx) != 0) {
                                ShowGarageMessage("GA_2T");
                            } else {
                                ShowGarageMessage("GA_2");
                            }
                        } else if (Core::Hook::Call<uint8_t>(0x0083AD70, 24, modelIdx) != 0 ||
                                   modelIdx == *reinterpret_cast<int32_t*>(Core::Rebase(0x012308EC))) {
                            ShowGarageMessage("GA_XT");
                        } else if (modelIdx == *reinterpret_cast<int32_t*>(Core::Rebase(0x01230328)) ||
                                   modelIdx == *reinterpret_cast<int32_t*>(Core::Rebase(0x0123025C)) ||
                                   modelIdx == *reinterpret_cast<int32_t*>(Core::Rebase(0x012307A8))) {
                            ShowGarageMessage("GA_WRECK");
                        } else {
                            const int32_t rnd = CGeneral::GetRandomNumberInRange(0, 3);
                            if (rnd == 0) {
                                ShowGarageMessage("GA_X1");
                            } else if (rnd == 1) {
                                ShowGarageMessage("GA_X2");
                            } else if (rnd == 2) {
                                ShowGarageMessage("GA_X3");
                            }
                        }
                    } else if (colorChanged) {
                        const int32_t modelIdx = veh->m_nModelIndex;
                        if (modelIdx == *reinterpret_cast<int32_t*>(Core::Rebase(0x01230328)) ||
                            modelIdx == *reinterpret_cast<int32_t*>(Core::Rebase(0x0123025C)) ||
                            modelIdx == *reinterpret_cast<int32_t*>(Core::Rebase(0x012307A8))) {
                            ShowGarageMessage("GA_WRECK");
                        } else if ((Core::Hook::Call<int32_t>(0x00D0D21A) & 1) != 0) {
                            ShowGarageMessage("GA_15");
                        } else {
                            ShowGarageMessage("GA_16");
                        }
                    }

                    ResprayHappenedRef() = 1;
                    if (FindPlayerVehicle(0) != nullptr) {
                        CVehicle* pv = FindPlayerVehicle(0);
                        *reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(pv) + 0xF6B) |= 4u;
                    }
                }
            }

            Core::Hook::Call<void>(0x0081A330, m_fMinX - 10.0f, m_fMinY - 10.0f, m_fMaxX + 10.0f, m_fMaxY + 10.0f);
            break;
        }
        case 1u: {
            if (NoRespraysRef() != 0) {
                break;
            }

            bool blockedByEvent = false;
            if (IsStaticPlayerCarEntirelyInside() && !IsAnyPlayerOnFootInside(1.0f)) {
                auto* eventNode = *reinterpret_cast<uint32_t**>(
                    reinterpret_cast<uint8_t*>(playerPed->m_pPedIntelligence) + 0x2E0);
                if (eventNode != nullptr) {
                    uint32_t prevPrio = (eventNode[2] >> 1) & 7u;
                    while (eventNode != nullptr) {
                        const uint32_t curPrio = (eventNode[2] >> 1) & 7u;
                        if (prevPrio < curPrio) {
                            break;
                        }
                        prevPrio = curPrio;
                        if (eventNode[1] == 1600u) {
                            blockedByEvent = true;
                            break;
                        }
                        eventNode = reinterpret_cast<uint32_t*>(eventNode[3]);
                    }
                }

                if (!blockedByEvent &&
                    *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(playerInfo) + 0x4BC) == 0u) {
                    if (CGarages::IsCarSprayable(FindPlayerVehicle(0))) {
                        if (playerInfo->GetMoney() < 100 && RespraysAreFreeRef() == 0 && !IsNetworkGame()) {
                            ShowGarageMessage("GA_3");
                            m_nState = 4u;
                            ResprayIgnorePoliceUntilRef() = GetTimeInMs() + 10000u;
                        } else {
                            CVector centre{};
                            CalcCentre(&centre);
                            auto* playerWanted = reinterpret_cast<CWanted*>(
                                reinterpret_cast<uint8_t*>(playerInfo) + 0x60);
                            if (playerWanted->GetWantedLevel() >= 1 &&
                                Core::Hook::Call<int32_t>(0x00920E00, &centre, 35.0f) > 0) {
                                ShowGarageMessage("GA_POL");
                                m_nState = 4u;
                                ResprayIgnorePoliceUntilRef() = GetTimeInMs() + 8000u;
                            } else {
                                m_nState = 2u;
                                *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(playerInfo) + 0x4BC) |= 4u;
                            }
                        }
                    } else {
                        ShowGarageMessage("GA_1");
                        m_nState = 4u;
                        ResprayIgnorePoliceUntilRef() = GetTimeInMs() + 10000u;
                    }

                    CWanted* wanted = FindPlayerWanted();
                    *reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(wanted) + 0x5A) |= 2u;
                    LastResprayGarageIndexRef() = garageIndex;
                } else {
                    if (IsPlayerEntirelyOutside(0.0f)) {
                        if (garageIndex == LastResprayGarageIndexRef()) {
                            CWanted* wanted = FindPlayerWanted();
                            *reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(wanted) + 0x5A) &=
                                static_cast<uint8_t>(~2u);
                        }
                    } else {
                        CWanted* wanted = FindPlayerWanted();
                        *reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(wanted) + 0x5A) |= 2u;
                        LastResprayGarageIndexRef() = garageIndex;
                    }
                }
            } else {
                if (IsPlayerEntirelyOutside(0.0f)) {
                    if (garageIndex == LastResprayGarageIndexRef()) {
                        CWanted* wanted = FindPlayerWanted();
                        *reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(wanted) + 0x5A) &=
                            static_cast<uint8_t>(~2u);
                    }
                } else {
                    CWanted* wanted = FindPlayerWanted();
                    *reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(wanted) + 0x5A) |= 2u;
                    LastResprayGarageIndexRef() = garageIndex;
                }
            }

            if (FindPlayerVehicle(0) != nullptr) {
                CVehicle* pv1 = FindPlayerVehicle(0);
                CVehicle* pv2 = FindPlayerVehicle(0);
                if (CalcDistToGarageRectangleSquared(pv2->m_pMatrix->pos.x, pv1->m_pMatrix->pos.y) < 64.0f) {
                    Core::Hook::Call<void>(
                        0x0081A330,
                        m_fMinX - 10.0f,
                        m_fMinY - 10.0f,
                        m_fMaxX + 10.0f,
                        m_fMaxY + 10.0f);
                }
            }
            break;
        }
        case 2u: {
            if (FindPlayerVehicle(0) != nullptr) {
                ThrowCarsNearDoorOutOfGarage(FindPlayerVehicle(0));
            }
            if (CloseDoor()) {
                m_nState = 0u;
                Core::Hook::CallMethod<void>(0x00C8A9F0, m_audioEntity);
                void* fadeMgr = reinterpret_cast<void*>(Core::Rebase(0x011DC4B0));
                if (IsNetworkGame()) {
                    m_nTimeOfNextEvent = GetTimeInMs() + 400u;
                    Core::Hook::CallMethod<void>(0x00833460, fadeMgr, 400, 0, 1);
                } else {
                    m_nTimeOfNextEvent = GetTimeInMs() + 2000u;
                    Core::Hook::CallMethod<void>(0x00833460, fadeMgr, 2000, 0, 1);
                }
                const float statVal = static_cast<float>(CStats::GetStatValue(432));
                Core::Hook::Call<void>(0x00962B90, 421, statVal);
                Core::Hook::Call<void>(0x00963D00, 432, 0.0f);
            }
            if (FindPlayerVehicle(0) != nullptr) {
                CVehicle* pv1 = FindPlayerVehicle(0);
                *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(pv1) + 0x14E4) = 0.0f;
                CVehicle* pv2 = FindPlayerVehicle(0);
                *reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(pv2) + 0xF6B) |= 2u;
            }
            Core::Hook::Call<void>(0x0081A330, m_fMinX - 10.0f, m_fMinY - 10.0f, m_fMaxX + 10.0f, m_fMaxY + 10.0f);
            break;
        }
        case 3u:
            Core::Hook::CallMethod<void>(0x00C8AAF0, m_audioEntity);
            if (OpenDoor()) {
                m_nState = 4u;
                ResprayIgnorePoliceUntilRef() = GetTimeInMs() + 5000u;
            }
            clearPlayerGarageLock();
            break;
        case 4u:
            if (GetTimeInMs() > ResprayIgnorePoliceUntilRef()) {
                CWanted* wanted = FindPlayerWanted();
                *reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(wanted) + 0x5A) &= static_cast<uint8_t>(~2u);
            }
            if (IsPlayerEntirelyOutside(0.0f)) {
                m_nState = 1u;
            }
            break;
        default:
            break;
        }
        break;

    case 3u:
        if (m_nState == 2u) {
            if (CloseDoor()) {
                m_nState = 0u;
            }
        } else if (m_nState == 3u) {
            if (OpenDoor()) {
                m_nState = 1u;
            }
        }
        break;

    case 4u:
        switch (m_nState) {
        case 0u:
            if (m_pDoorObject != nullptr &&
                (((static_cast<uint32_t>(garageIndex) + GetFrameCounter()) & 0x0Fu) == 0u)) {
                CGenericPool* pool = GetVehiclePool();
                int32_t idx = pool->m_nSize;
                while (idx != 0) {
                    --idx;
                    auto* veh = Core::Hook::CallMethod<CEntity*>(0x00447250, pool, idx);
                    if (veh != nullptr) {
                        const CVector* doorPos = GetEntityPosPtr(m_pDoorObject);
                        const float dx = doorPos->x - veh->m_pMatrix->pos.x;
                        const float dy = doorPos->y - veh->m_pMatrix->pos.y;
                        if (std::sqrt(dy * dy + dx * dx) < 5.0f) {
                            m_nState = 3u;
                        }
                    }
                }
            }
            break;
        case 1u:
            if (m_pDoorObject == nullptr) {
                m_nState = 0u;
            }
            break;
        case 2u:
            if (CloseDoor()) {
                m_nState = 0u;
            }
            break;
        case 3u:
            if (OpenDoor()) {
                m_nState = 1u;
            }
            break;
        default:
            break;
        }
        break;

    case 5u:
        if (!IsNetworkGame()) {
            if (m_nState == 0u) {
                CVector playerPos{};
                CPlayerInfo::FindPlayerCoors(&playerPos);
                const float dx = playerPos.x - m_fBaseX;
                const float dy = playerPos.y - m_fBaseY;
                const float dz = playerPos.z - m_fBaseZ;
                if ((dz * dz + dy * dy) + dx * dx < 16900.0f) {
                    if (RestoreCarsForThisHideOut(CGarages::GetSafehouseCarsArray()[m_nSafehouseIndex])) {
                        m_nState = 1u;
                    }
                }
            } else if (m_nState == 1u) {
                CVector playerPos{};
                CPlayerInfo::FindPlayerCoors(&playerPos);
                const float dx = playerPos.x - m_fBaseX;
                const float dy = playerPos.y - m_fBaseY;
                const float dz = playerPos.z - m_fBaseZ;
                if ((dz * dz + dy * dy) + dx * dx > 21025.0f) {
                    StoreAndRemoveCarsForThisHideOut(CGarages::GetSafehouseCarsArray()[m_nSafehouseIndex], true);
                    m_nState = 0u;
                }
            }
        }
        break;

    default:
        break;
    }

    const uint8_t flags = m_nFlags;
    m_nFlags = static_cast<uint8_t>(flags ^ ((flags ^ (flags >> 1)) & 0x10u));
    return flags;
}

// ============================================================================
// CGarages
// ============================================================================

CGarage* CGarages::GetGaragesArray() {
    return reinterpret_cast<CGarage*>(Core::Rebase(0x01355030));
}

CStoredCar (*CGarages::GetSafehouseCarsArray())[CGarages::MAX_CARS_PER_SAFEHOUSE] {
    return reinterpret_cast<CStoredCar(*)[MAX_CARS_PER_SAFEHOUSE]>(Core::Rebase(0x01354A88));
}

// 0x008FF020
void CGarages::Shutdown() {
    NumGaragesRef() = 0;
    CGarage* garages = GetGaragesArray();
    for (int32_t i = 0; i < MAX_GARAGES; ++i) {
        Core::Hook::CallMethod<void>(0x00CE8280, garages[i].m_audioEntity);
    }
}

// 0x008FF050
void CGarages::InitBeforeLevel() {
    NumGaragesRef() = 0;
    NumSafehousesRef() = 0;
    CGarage* garages = GetGaragesArray();
    for (int32_t i = 0; i < MAX_GARAGES; ++i) {
        garages[i].m_nType = 0;
        garages[i].m_nOriginalType = 0;
    }
}

// 0x008FF080
void CGarages::Reset() {
    CGarage* garages = GetGaragesArray();
    const uint32_t count = NumGaragesRef();
    for (uint32_t i = 0; i < count; ++i) {
        garages[i].m_nType = garages[i].m_nOriginalType;
        garages[i].m_pDoorObject = nullptr;
        garages[i].m_fPrevDoorRatio = 0.0f;
        garages[i].m_nLastDoorUpdateFrame = 0;
        Core::Hook::CallMethod<void>(0x00C8AAF0, garages[i].m_audioEntity);
    }

    Unk1354A74Ref() = 0;
    Unk1354A54Ref() = 0;
    Unk1354A60Ref() = 0;
    RespraysAreFreeRef() = 0;
    NoRespraysRef() = 0;
    ResprayHappenedRef() = 0;
    Unk1354A68Ref() = 0;
    LastResprayGarageIndexRef() = -1;

    auto (*safehouseCars)[MAX_CARS_PER_SAFEHOUSE] = GetSafehouseCarsArray();
    for (int32_t slot = 0; slot < MAX_CARS_PER_SAFEHOUSE; ++slot) {
        for (int32_t sh = 0; sh < MAX_SAFEHOUSES; ++sh) {
            Core::Hook::CallMethod<void>(0x00C8A5E0, &safehouseCars[sh][slot]);
        }
    }
}

// 0x008FF1B0
int32_t CGarages::FindGarageByName(const char* name) {
    const uint32_t hash = CModelInfo::HashString(name, 0);
    const uint32_t count = NumGaragesRef();
    CGarage* garages = GetGaragesArray();
    for (uint32_t i = 0; i < count; ++i) {
        if (garages[i].m_nNameHash == hash) {
            return static_cast<int32_t>(i);
        }
    }
    return -1;
}

// 0x008FF1F0
void CGarages::ChangeGarageType(int32_t index, uint8_t type) {
    GetGaragesArray()[index].m_nType = type;
}

// 0x008FF210
bool CGarages::IsCarSprayable(CVehicle* veh) {
    if ((*reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(veh) + 0xF6F) & 0x20u) != 0) {
        return false;
    }
    if (CallVTable<uint8_t>(veh, 94) != 0) {
        return false;
    }
    if (*reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(veh) + 0x1354) == 4) {
        return false;
    }
    const int32_t modelIdx = veh->m_nModelIndex;
    if (modelIdx == *reinterpret_cast<int32_t*>(Core::Rebase(0x01230778)) ||
        modelIdx == *reinterpret_cast<int32_t*>(Core::Rebase(0x012308EC)) ||
        modelIdx == *reinterpret_cast<int32_t*>(Core::Rebase(0x01230700))) {
        return false;
    }
    if (GetEpisodeId() == 2 && modelIdx == *reinterpret_cast<int32_t*>(Core::Rebase(0x01230478))) {
        return false;
    }
    return true;
}

// 0x008FF270
void CGarages::SetTargetCarForMissionGarage(int32_t index, CEntity* veh) {
    CGarage& g = GetGaragesArray()[index];
    if (veh != nullptr) {
        g.m_pCarToCollect = veh;
        veh->RegisterReference(&g.m_pCarToCollect);
        if (g.m_nState == 5u) {
            g.m_nState = 0u;
        }
    } else {
        g.m_pCarToCollect = nullptr;
    }
}

// 0x008FF470
CGarage* CGarages::CameraShouldBeOutside() {
    return CameraOutsideGarageRef();
}

// 0x008FF600
void CGarages::TidyUpGaragesAfterSave() {
    CGarage* garages = GetGaragesArray();
    for (int32_t i = 0; i < MAX_GARAGES; ++i) {
        if (garages[i].m_nType == 5u && (garages[i].m_nFlags & 0x40u) != 0) {
            garages[i].m_nState = 1u;
        }
    }
}

// 0x008FF630
bool CGarages::IsPointInAnyHideOutGarage(const CVector* point) {
    CGarage* garages = GetGaragesArray();
    for (int32_t i = 0; i < MAX_GARAGES; ++i) {
        if (garages[i].m_nType == 5u && garages[i].IsPointInsideGarage(point)) {
            return true;
        }
    }
    return false;
}

// 0x008FF670
bool CGarages::IsPointInAnyGarage(const CVector* point) {
    CGarage* garages = GetGaragesArray();
    for (int32_t i = 0; i < MAX_GARAGES; ++i) {
        if (garages[i].m_nType != 0u && garages[i].IsPointInsideGarage(point)) {
            return true;
        }
    }
    return false;
}

// 0x008FF6B0
void CGarages::SetAllSprayShopsOpen(bool open) {
    if (open) {
        CPed* ped = CPlayerInfo::FindPlayerPed(0);
        *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(ped->m_pPlayerInfo) + 0x4BC) &= ~4u;
    }

    const uint32_t count = NumGaragesRef();
    CGarage* garages = GetGaragesArray();
    for (uint32_t i = 0; i < count; ++i) {
        if (garages[i].m_nType == 2u) {
            if (garages[i].m_pDoorObject != nullptr) {
                if (garages[i].m_nState == 0u) {
                    garages[i].m_nState = 3u;
                }
            } else {
                garages[i].m_nState = open ? 1u : 0u;
            }
        }
    }
}

// 0x008FF710
bool CGarages::IsAnySprayShopBusy() {
    if (NoRespraysRef() != 0) {
        return false;
    }

    CGarage* garages = GetGaragesArray();
    for (int32_t i = 0; i < MAX_GARAGES; ++i) {
        if (garages[i].m_nType == 2u && garages[i].m_pDoorObject != nullptr && garages[i].m_nState != 1u) {
            return true;
        }
    }
    return false;
}

// 0x008FF740
bool CGarages::IsCameraRestrictedByGarage() {
    return IsAnySprayShopBusy() || CameraShouldBeOutside() != nullptr;
}

// 0x008FF760
bool CGarages::CanVehicleBeSavedInGarage(CVehicle* veh) {
    if (GetEpisodeId() == 2 && veh != nullptr) {
        const int32_t modelIdx = veh->m_nModelIndex;
        if (modelIdx == *reinterpret_cast<int32_t*>(Core::Rebase(0x01230478)) ||
            modelIdx == *reinterpret_cast<int32_t*>(Core::Rebase(0x01230364))) {
            return false;
        }
    }
    return true;
}

// 0x008FF790
int32_t CGarages::AddOne(
    float baseX,
    float baseY,
    float baseZ,
    float x2,
    float y2,
    float x3,
    float y3,
    float ceilingZ,
    int32_t type,
    int32_t /*unusedArg*/,
    const char* name,
    uint8_t flags) {
    const float x4 = (x2 + x3) - baseX;
    const float y4 = (y2 + y3) - baseY;

    auto min4 = [](float a, float b, float c, float d) {
        float m = (b <= a) ? b : a;
        if (c <= m) {
            m = c;
        }
        if (d <= m) {
            m = d;
        }
        return m;
    };
    auto max4 = [](float a, float b, float c, float d) {
        float m = (a <= b) ? b : a;
        if (m <= c) {
            m = c;
        }
        if (m <= d) {
            m = d;
        }
        return m;
    };

    const uint32_t idx = NumGaragesRef();
    CGarage& g = GetGaragesArray()[idx];

    g.m_fMinX = min4(baseX, x2, x3, x4);
    g.m_fMaxX = max4(baseX, x2, x3, x4);
    g.m_fMinY = min4(baseY, y2, y3, y4);
    g.m_fMaxY = max4(baseY, y2, y3, y4);

    g.m_fBaseX = baseX;
    g.m_fBaseY = baseY;
    g.m_fBaseZ = baseZ;
    g.m_fDelta1X = x2 - baseX;
    g.m_fDelta1Y = y2 - baseY;
    g.m_fDelta2X = x3 - baseX;
    g.m_fDelta2Y = y3 - baseY;
    g.m_fCeilingZ = ceilingZ;

    g.m_fDelta1Length = std::sqrt(g.m_fDelta1Y * g.m_fDelta1Y + g.m_fDelta1X * g.m_fDelta1X);
    g.m_fDelta1X /= g.m_fDelta1Length;
    g.m_fDelta1Y /= g.m_fDelta1Length;

    g.m_fDelta2Length = std::sqrt(g.m_fDelta2Y * g.m_fDelta2Y + g.m_fDelta2X * g.m_fDelta2X);
    g.m_fDelta2X /= g.m_fDelta2Length;
    g.m_fDelta2Y /= g.m_fDelta2Length;

    g.m_nType = static_cast<uint8_t>(type);
    g.m_nOriginalType = static_cast<uint8_t>(type);
    if (type == 5) {
        g.m_nSafehouseIndex = static_cast<uint8_t>(NumSafehousesRef()++);
    } else {
        g.m_nSafehouseIndex = 0;
    }

    char shortName[32]{};
    Core::Hook::Call<char*>(0x00D0ECA0, shortName, name, 7);
    g.m_nNameHash = CModelInfo::HashString(shortName, 0);
    g.m_nTimeOfNextEvent = 0xFFFFFFFFu;

    if ((flags & 1u) != 0) {
        g.m_nFlags |= 2u;
    } else {
        g.m_nFlags &= static_cast<uint8_t>(~2u);
    }
    if ((flags & 2u) != 0) {
        g.m_nFlags |= 4u;
    } else {
        g.m_nFlags &= static_cast<uint8_t>(~4u);
    }
    if ((flags & 4u) != 0) {
        g.m_nFlags |= 8u;
    } else {
        g.m_nFlags &= static_cast<uint8_t>(~8u);
    }

    g.InitState();
    Core::Hook::CallMethod<void>(0x00C8AB00, g.m_audioEntity);

    NumGaragesRef() = idx + 1u;
    return static_cast<int32_t>(idx);
}

// 0x00900870
bool CGarages::IsCarInsideGarage(int32_t index, CEntity* entity) {
    return GetGaragesArray()[index].IsEntityEntirelyInside3D(entity, 0.0f);
}

// 0x00900A90
void CGarages::PlayerArrestedOrDied() {
    CGarage* garages = GetGaragesArray();
    for (int32_t i = 0; i < MAX_GARAGES; ++i) {
        if (garages[i].m_nType != 0u) {
            garages[i].PlayerArrestedOrDied();
        }
    }
    Unk1354A74Ref() = 0;
    Unk1354A54Ref() = 0;
}

// 0x00900B60
bool CGarages::RegisterGarageDoor(CEntity* doorObj) {
    CGarage* garages = GetGaragesArray();
    for (int32_t i = 0; i < MAX_GARAGES; ++i) {
        if (garages[i].m_pDoorObject == nullptr) {
            const CVector* pos = Core::Hook::CallMethod<const CVector*>(0x00441F20, doorObj);
            if (garages[i].IsPointInsideGarageWithMargin(pos, 3.0f)) {
                garages[i].m_pDoorObject = reinterpret_cast<CPhysical*>(doorObj);
                doorObj->RegisterReference(reinterpret_cast<CEntity**>(&garages[i].m_pDoorObject));
                const uint8_t state = garages[i].m_nState;
                if (state == 1u || (state > 2u && state <= 4u)) {
                    garages[i].OpenDoor();
                } else {
                    garages[i].CloseDoor();
                }
                return true;
            }
        }
    }
    return false;
}

// 0x00900FE0
void CGarages::CloseHideOutGaragesBeforeSave(uint8_t removeCars) {
    CGarage* garages = GetGaragesArray();
    auto (*safehouseCars)[MAX_CARS_PER_SAFEHOUSE] = GetSafehouseCarsArray();
    for (int32_t i = 0; i < MAX_GARAGES; ++i) {
        if (garages[i].m_nType == 5u) {
            if (garages[i].m_nState != 0u) {
                garages[i].StoreAndRemoveCarsForThisHideOut(
                    safehouseCars[garages[i].m_nSafehouseIndex],
                    removeCars != 0);
                garages[i].m_nFlags |= 0x40u;
                garages[i].m_nState = 0u;
            } else {
                garages[i].m_nFlags &= static_cast<uint8_t>(~0x40u);
            }
        }
    }
}

// 0x00901030
bool CGarages::Save() {
    if (IsCalculatingSaveSize() == 0) {
        CloseHideOutGaragesBeforeSave(0u);
    }

    Core::Hook::Call<void>(0x0082DEA0, &NumGaragesRef(), 4);
    Core::Hook::Call<void>(0x0082DEA0, &Unk1354A60Ref(), 1);
    Core::Hook::Call<void>(0x0082DEA0, &RespraysAreFreeRef(), 1);
    Core::Hook::Call<void>(0x0082DEA0, &NoRespraysRef(), 1);
    Core::Hook::Call<void>(0x0082DEA0, &Unk1354A68Ref(), 4);
    Core::Hook::Call<void>(0x0082DEA0, &NumSafehousesRef(), 4);

    auto (*safehouseCars)[MAX_CARS_PER_SAFEHOUSE] = GetSafehouseCarsArray();
    for (int32_t sh = 0; sh < MAX_SAFEHOUSES; ++sh) {
        for (int32_t slot = 0; slot < MAX_CARS_PER_SAFEHOUSE; ++slot) {
            Core::Hook::Call<void>(0x0082DEA0, &safehouseCars[sh][slot], sizeof(CStoredCar));
        }
    }

    CSaveGarage saveGarage{};
    CGarage* garages = GetGaragesArray();
    for (int32_t i = 0; i < MAX_GARAGES; ++i) {
        if (IsCalculatingSaveSize() == 0) {
            saveGarage.CopyGarageIntoSaveGarage(&garages[i]);
        }
        Core::Hook::Call<void>(0x0082DEA0, &saveGarage, sizeof(CSaveGarage));
    }

    if (IsCalculatingSaveSize() == 0) {
        TidyUpGaragesAfterSave();
    }
    return true;
}

// 0x00901110
bool CGarages::Load() {
    if (IsCalculatingSaveSize() == 0) {
        CloseHideOutGaragesBeforeSave(0u);
    }

    Core::Hook::Call<void>(0x0082DEB0, &NumGaragesRef(), 4);
    Core::Hook::Call<void>(0x0082DEB0, &Unk1354A60Ref(), 1);
    Core::Hook::Call<void>(0x0082DEB0, &RespraysAreFreeRef(), 1);
    Core::Hook::Call<void>(0x0082DEB0, &NoRespraysRef(), 1);
    Core::Hook::Call<void>(0x0082DEB0, &Unk1354A68Ref(), 4);
    Core::Hook::Call<void>(0x0082DEB0, &NumSafehousesRef(), 4);

    auto (*safehouseCars)[MAX_CARS_PER_SAFEHOUSE] = GetSafehouseCarsArray();
    for (int32_t sh = 0; sh < MAX_SAFEHOUSES; ++sh) {
        for (int32_t slot = 0; slot < MAX_CARS_PER_SAFEHOUSE; ++slot) {
            Core::Hook::Call<void>(0x0082DEB0, &safehouseCars[sh][slot], sizeof(CStoredCar));
        }
    }

    CSaveGarage saveGarage{};
    CGarage* garages = GetGaragesArray();
    uint8_t calcSize = 0;
    for (int32_t i = 0; i < MAX_GARAGES; ++i) {
        Core::Hook::Call<void>(0x0082DEB0, &saveGarage, sizeof(CSaveGarage));
        calcSize = IsCalculatingSaveSize();
        if (calcSize == 0) {
            saveGarage.CopyGarageOutOfSaveGarage(&garages[i]);
        }
    }

    if (calcSize == 0) {
        Unk1354A74Ref() = 0;
        Unk1354A54Ref() = 0;
        CameraOutsideGarageRef() = nullptr;
    }
    return true;
}

// 0x00901210
int32_t CGarages::Init() {
    return Core::Hook::CallMethod<int32_t>(
        0x00B3CC50,
        reinterpret_cast<void*>(Core::Rebase(0x01692078)),
        "Garages",
        &CGarages::Load,
        &CGarages::Save);
}

void CGarages::InjectHooks() {
    Core::Hook::Install(0x008FECD0, &CGaragesAux::Sub_8FECD0);
    Core::Hook::Install(0x008FEEA0, &CGaragesAux::Sub_8FEEA0);
    Core::Hook::Install(0x008FEF00, &Hook_CopyGarageIntoSaveGarage);
    Core::Hook::Install(0x008FEF90, &Hook_CopyGarageOutOfSaveGarage);
    Core::Hook::Install(0x008FF020, &CGarages::Shutdown);
    Core::Hook::Install(0x008FF050, &CGarages::InitBeforeLevel);
    Core::Hook::Install(0x008FF080, &CGarages::Reset);
    Core::Hook::Install(0x008FF130, &Hook_InitState);
    Core::Hook::Install(0x008FF180, &Hook_GetDoorOpenRatio);
    Core::Hook::Install(0x008FF1B0, &CGarages::FindGarageByName);
    Core::Hook::Install(0x008FF1F0, &CGarages::ChangeGarageType);
    Core::Hook::Install(0x008FF210, &CGarages::IsCarSprayable);
    Core::Hook::Install(0x008FF270, &CGarages::SetTargetCarForMissionGarage);
    Core::Hook::Install(0x008FF340, &Hook_CalcDistToGarageRectangleSquared);
    Core::Hook::Install(0x008FF3D0, &Hook_RestoreCarsForThisHideOut);
    Core::Hook::Install(0x008FF470, &CGarages::CameraShouldBeOutside);
    Core::Hook::Install(0x008FF480, &Hook_GaragePlayerArrestedOrDied);
    Core::Hook::Install(0x008FF4D0, &Hook_IsPointInsideGarage);
    Core::Hook::Install(0x008FF550, &Hook_IsPointInsideGarageWithMargin);
    Core::Hook::Install(0x008FF600, &CGarages::TidyUpGaragesAfterSave);
    Core::Hook::Install(0x008FF630, &CGarages::IsPointInAnyHideOutGarage);
    Core::Hook::Install(0x008FF670, &CGarages::IsPointInAnyGarage);
    Core::Hook::Install(0x008FF6B0, &CGarages::SetAllSprayShopsOpen);
    Core::Hook::Install(0x008FF710, &CGarages::IsAnySprayShopBusy);
    Core::Hook::Install(0x008FF740, &CGarages::IsCameraRestrictedByGarage);
    Core::Hook::Install(0x008FF760, &CGarages::CanVehicleBeSavedInGarage);
    Core::Hook::Install(0x008FF790, &CGarages::AddOne);
    Core::Hook::Install(0x008FFB50, &Hook_OpenDoor);
    Core::Hook::Install(0x008FFC20, &Hook_CloseDoor);
    Core::Hook::Install(0x008FFD00, &Hook_IsEntityEntirelyInside3D);
    Core::Hook::Install(0x008FFF00, &Hook_IsEntityEntirelyOutside);
    Core::Hook::Install(0x00900160, &Hook_AreAllPlayersOutside);
    Core::Hook::Install(0x009001D0, &Hook_IsAnyPlayerOnFootInside);
    Core::Hook::Install(0x00900240, &Hook_IsPlayerEntirelyOutside);
    Core::Hook::Install(0x00900290, &Hook_IsEntityTouching3D);
    Core::Hook::Install(0x009004D0, &Hook_IsEntityPartiallyOutside);
    Core::Hook::Install(0x009006C0, &Hook_ThrowCarsNearDoorOutOfGarage);
    Core::Hook::Install(0x00900870, &CGarages::IsCarInsideGarage);
    Core::Hook::Install(0x00900890, &Hook_RemoveFlippedOrWreckedCarsInside);
    Core::Hook::Install(0x00900960, &Hook_RemoveWreckedCarsInside);
    Core::Hook::Install(0x00900A90, &CGarages::PlayerArrestedOrDied);
    Core::Hook::Install(0x00900AC0, &Hook_CalcCentre);
    Core::Hook::Install(0x00900B60, &CGarages::RegisterGarageDoor);
    Core::Hook::Install(0x00900BF0, &Hook_IsStaticPlayerCarEntirelyInside);
    Core::Hook::Install(0x00900DF0, &Hook_StoreAndRemoveCarsForThisHideOut);
    Core::Hook::Install(0x00900FE0, &CGarages::CloseHideOutGaragesBeforeSave);
    Core::Hook::Install(0x00901030, &CGarages::Save);
    Core::Hook::Install(0x00901110, &CGarages::Load);
    Core::Hook::Install(0x00901210, &CGarages::Init);
    Core::Hook::Install(0x00901230, &Hook_GarageUpdate);
}
