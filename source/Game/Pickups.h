#pragma once

#include <cstddef>
#include <cstdint>

#include "Core/Vector.h"

class CEntity;
class CDynamicEntity;
class CObject;
class CPed;
class CVehicle;
class CPlayerInfo;

class CPickup;

class CSavePickup {
public:
    uint32_t m_nLastAmmoGiveTime;
    uint32_t m_pObjectRaw;
    int32_t m_nAmmo;
    uint32_t m_pInteriorInstRaw;
    uint32_t m_nUnk0C;
    int32_t m_nBlipIndex;
    uint32_t m_nRegenerationTime;
    CVector m_vecPos;
    uint8_t m_pad28[8];
    float m_vecRotation[4];
    int16_t m_nModelIndex;
    uint16_t m_nReferenceIndex;
    uint8_t m_nType;
    uint8_t m_nFlags;
    uint8_t m_nFlags2;
    uint8_t m_pad47[9];

    void CopyFromPickup(const CPickup* src);
    void CopyToPickup(CPickup* dst) const;
};
static_assert(sizeof(CSavePickup) == 0x50, "CSavePickup size mismatch");

class CPickup {
public:
    uint32_t m_nLastAmmoGiveTime;
    CObject* m_pObject;
    void* m_pInteriorInst;
    uint32_t m_nUnk0C;
    int32_t m_nBlipIndex;
    uint32_t m_nRegenerationTime;
    CVector m_vecPos;
    uint8_t m_pad24[0x0C];
    float m_vecRotation[4];
    int16_t m_nModelIndex;
    uint16_t m_nReferenceIndex;
    uint8_t m_nType;
    uint8_t m_nFlags;
    uint8_t m_nFlags2;
    uint8_t m_pad47;
    uint32_t m_nAmmoEncrypted[2];

    bool CanBePickedUpByPed(CPed* ped) const;
    CObject* SetInterior(void* interiorNameOrPtr, int32_t interiorIndex);
    bool IsWithinStreamingRange() const;
    void DestroyObject();
    bool IsBlockedFromPickup() const;
    void SetRegenerationTime();
    void SetAmmo(int32_t ammo);
    void Init(bool resetRefIndex);
    void GiveAmmoToPed(CPed* ped);
    CPickup* CopyFrom(const CPickup* src);
    uint8_t Remove();
    CVector* GetWorldCenter(CVector* outPos) const;
    bool GiveUsRewardTimeToLive(CPlayerInfo* playerInfo, bool forceNoSwitch);
};
static_assert(sizeof(CPickup) == 0x50, "CPickup size mismatch");

class CPickups {
public:
    static constexpr int32_t MAX_PICKUPS = 1500;
    static constexpr int32_t MAX_SAVE_PICKUPS = 650;
    static constexpr int32_t MAX_COLLECTED_LIST = 20;
    static constexpr int32_t MAX_GLOWS = 12;

        static constexpr int32_t MAX_NUM_PICKUPS = MAX_PICKUPS;
    static CPickup* GetArray() { return GetPickupsArray(); }
    static void InjectHooks();

    static CPickup* GetPickupsArray();

    static bool RemoveFromCollectedList(int32_t uniqueIndex, int32_t* outPlayerIndex);
    static bool HasPickupBeenCollectedByPlayer(int32_t playerIndex, int32_t uniqueIndex);
    static bool IsAnyPickupNearPos(const CVector* pos, float radius);
    static void PassTime(uint32_t deltaMs);
    static uint32_t AddToCollectedList(int32_t index, int32_t playerIndex);
    static int32_t GetActualPickupIndex(int32_t uniqueIndex);
    static int32_t CountPickupsOfType(int32_t type);
    static void SetPickupsOfTypeFlag10(int32_t type, bool enable);
    static void CheckLineForPigeonHit(const CVector* start, const CVector* end);
    static void CheckSphereForPigeonHit(const CVector* pos, float radius);
    static void CreateTempBlipsNearPos(const CVector* pos, float radius, int32_t category);
    static void RemoveTempBlips();
    static bool IsWeaponBetterThanCurrent(int32_t currentWeapon, int32_t newWeapon);
    static void ResetWeaponRegenTime();
    static void ResetArmourRegenTime();
    static void ResetMoneyRegenTime();
    static void AddPickupGlow(CDynamicEntity* entity);
    static void RenderPickupGlows();
    static float* FindPositionForNewPickup(
        float x,
        float y,
        float z,
        float* outX,
        float* outY,
        float* outZ,
        float extraRadius);
    static int32_t SnapObjectToGround(CEntity* obj);
    static int32_t GetNewUniquePickupIndex(int32_t index);
    static void RepairPlayerVehicle(CVehicle* veh);
    static bool FindNearestPigeonPos(CVector* outPos);
    static double CalcPickupScale(int32_t modelIndex);
    static bool Load();
    static void Reset();
    static void RemoveMoneyAndWeaponDropsInArea(const CVector* pos, float radius);
    static bool GiveSpecialPickup(int32_t modelIndex, CPed* ped, CPlayerInfo* playerInfo);
    static void RemoveTemporaryPickups();
    static void RemovePickupsOfType(int32_t type);
    static bool Save();
    static int32_t Init();
    static void RemoveAllPickups();
    static void RemovePickup(int32_t uniqueIndex);
};

namespace CPickupsAux {
float* __fastcall FindPickupPosNearEntity(CEntity* entity, void* edx, float* outX, float* outY, float* outZ);
}
