#pragma once

#include <cstddef>
#include <cstdint>

#include "Core/Vector.h"

class CEntity;
class CDynamicEntity;
class CPhysical;
class CVehicle;
class CPed;
class CPlayerInfo;

struct CStoredCar {
    uint8_t m_data[0x10];
    uint16_t m_nModelIndex;
    uint8_t m_data12[0x36];
};
static_assert(sizeof(CStoredCar) == 0x48, "CStoredCar size mismatch");

class CGarage;

class CSaveGarage {
public:
    uint8_t m_nType;
    uint8_t m_nState;
    uint8_t m_nFlags;
    uint8_t m_pad03;
    float m_fBaseX;
    float m_fBaseY;
    float m_fBaseZ;
    float m_fDelta1X;
    float m_fDelta1Y;
    float m_fDelta2X;
    float m_fDelta2Y;
    float m_fCeilingZ;
    float m_fDelta1Length;
    float m_fDelta2Length;
    float m_fMinX;
    float m_fMaxX;
    float m_fMinY;
    float m_fMaxY;
    uint32_t m_nTimeOfNextEvent;
    uint32_t m_nNameHash;
    uint8_t m_nOriginalType;
    uint8_t m_nSafehouseIndex;
    uint8_t m_pad46[2];

    void CopyGarageIntoSaveGarage(const CGarage* garage);
    CGarage* CopyGarageOutOfSaveGarage(CGarage* garage) const;
};
static_assert(sizeof(CSaveGarage) == 0x48, "CSaveGarage size mismatch");

class CGarage {
public:
    float m_fBaseX;
    float m_fBaseY;
    float m_fBaseZ;
    float m_fDelta1X;
    float m_fDelta1Y;
    float m_fDelta2X;
    float m_fDelta2Y;
    float m_fCeilingZ;
    float m_fDelta1Length;
    float m_fDelta2Length;
    float m_fMinX;
    float m_fMaxX;
    float m_fMinY;
    float m_fMaxY;
    uint32_t m_nTimeOfNextEvent;
    CEntity* m_pCarToCollect;
    uint32_t m_nNameHash;
    uint32_t m_nDoorMoveStartTime;
    uint8_t m_nType;
    uint8_t m_nState;
    uint8_t m_nOriginalType;
    uint8_t m_nSafehouseIndex;
    uint8_t m_nFlags;
    uint8_t m_pad4D[3];
    CPhysical* m_pDoorObject;
    float m_fPrevDoorRatio;
    uint32_t m_nLastDoorUpdateFrame;
    uint8_t m_audioEntity[0x10];

    int32_t InitState();
    double GetDoorOpenRatio() const;
    float CalcDistToGarageRectangleSquared(float x, float y) const;
    bool RestoreCarsForThisHideOut(CStoredCar* storedCars);
    void PlayerArrestedOrDied();
    bool IsPointInsideGarage(const CVector* point) const;
    bool IsPointInsideGarageWithMargin(const CVector* point, float margin) const;
    bool OpenDoor();
    bool CloseDoor();
    bool IsEntityEntirelyInside3D(CEntity* entity, float margin) const;
    bool IsEntityEntirelyOutside(CEntity* entity, float margin) const;
    bool AreAllPlayersOutside(float margin) const;
    bool IsAnyPlayerOnFootInside(float margin) const;
    bool IsPlayerEntirelyOutside(float margin) const;
    bool IsEntityTouching3D(CEntity* entity) const;
    bool IsEntityPartiallyOutside(CEntity* entity, float margin) const;
    void ThrowCarsNearDoorOutOfGarage(CPhysical* excludeVeh);
    void RemoveFlippedOrWreckedCarsInside();
    void RemoveWreckedCarsInside();
    CVector* CalcCentre(CVector* outCentre) const;
    bool IsStaticPlayerCarEntirelyInside() const;
    int32_t StoreAndRemoveCarsForThisHideOut(CStoredCar* storedCars, bool removeCars);
    uint8_t Update(int32_t garageIndex);
};
static_assert(sizeof(CGarage) == 0x6C, "CGarage size mismatch");

class CGarages {
public:
    static constexpr int32_t MAX_GARAGES = 40;
    static constexpr int32_t MAX_SAFEHOUSES = 10;
    static constexpr int32_t MAX_CARS_PER_SAFEHOUSE = 2;

    static void InjectHooks();

    static CGarage* GetGaragesArray();
    static CStoredCar (*GetSafehouseCarsArray())[MAX_CARS_PER_SAFEHOUSE];

    static void Shutdown();
    static void InitBeforeLevel();
    static void Reset();
    static int32_t FindGarageByName(const char* name);
    static void ChangeGarageType(int32_t index, uint8_t type);
    static bool IsCarSprayable(CVehicle* veh);
    static void SetTargetCarForMissionGarage(int32_t index, CEntity* veh);
    static CGarage* CameraShouldBeOutside();
    static void TidyUpGaragesAfterSave();
    static bool IsPointInAnyHideOutGarage(const CVector* point);
    static bool IsPointInAnyGarage(const CVector* point);
    static void SetAllSprayShopsOpen(bool open);
    static bool IsAnySprayShopBusy();
    static bool IsCameraRestrictedByGarage();
    static bool CanVehicleBeSavedInGarage(CVehicle* veh);
    static int32_t AddOne(
        float baseX,
        float baseY,
        float baseZ,
        float x2,
        float y2,
        float x3,
        float y3,
        float ceilingZ,
        int32_t type,
        int32_t unusedArg,
        const char* name,
        uint8_t flags);
    static bool IsCarInsideGarage(int32_t index, CEntity* entity);
    static void PlayerArrestedOrDied();
    static bool RegisterGarageDoor(CEntity* doorObj);
    static void CloseHideOutGaragesBeforeSave(uint8_t removeCars);
    static bool Save();
    static bool Load();
    static int32_t Init();
};

namespace CGaragesAux {
void* __fastcall Sub_8FECD0(uint8_t* task, void* edx, CPed* self);
int32_t Sub_8FEEA0();
}
