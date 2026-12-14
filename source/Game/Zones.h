#pragma once

#include <cstdint>

#include "Core/Vector.h"

struct CZone {
    char    m_szInfoLabel[8];    // +0x00
    char    m_szTextLabel[8];    // +0x08
    int16_t m_nMinX;             // +0x10
    int16_t m_nMinY;             // +0x12
    int16_t m_nMinZ;             // +0x14
    int16_t m_nMaxX;             // +0x16
    int16_t m_nMaxY;             // +0x18
    int16_t m_nMaxZ;             // +0x1A
    int16_t m_nCenterX;          // +0x1C
    int16_t m_nCenterY;          // +0x1E
    uint8_t m_nPopulationType;   // +0x20
    uint8_t m_nFlags;            // +0x21
    uint8_t m_pad22[6];          // +0x22
};
VALIDATE_SIZE(CZone, 0x28);
VALIDATE_OFFSET(CZone, m_szTextLabel, 0x08);
VALIDATE_OFFSET(CZone, m_nMinX, 0x10);
VALIDATE_OFFSET(CZone, m_nCenterX, 0x1C);
VALIDATE_OFFSET(CZone, m_nPopulationType, 0x20);
VALIDATE_OFFSET(CZone, m_nFlags, 0x21);

class CTheZones {
public:
    static int __cdecl ComputeZoneCentersAndFlags();                                            // 0x0088BD20
    static uint8_t __cdecl PointLiesWithinZone(const CVector* pos, const CZone* zone);          // 0x0088BEC0
    static uint8_t __cdecl Save();                                                              // 0x0088BF30
    static uint8_t __cdecl Load();                                                              // 0x0088BF90
    static CZone* __cdecl FindSmallestZoneForPosition(const CVector* pos);                      // 0x0088BFF0
    static CZone* __cdecl GetMapZone(int index);                                                // 0x0088C080
    static int __cdecl GetIslandForPosition(const CVector* pos);                                // 0x0088C090
    static uint8_t __cdecl IsPointInIsland2(const CVector* pos);                                // 0x0088C100
    static uint8_t __cdecl IsPointInIsland3(const CVector* pos);                                // 0x0088C160
    static uint8_t __cdecl IsPointInIsland0(const CVector* pos);                                // 0x0088C1C0
    static uint8_t __cdecl IsPointInIsland1(const CVector* pos);                                // 0x0088C220
    static int __cdecl Init();                                                                  // 0x0088C280
    static int __cdecl PostZonesInit();                                                         // 0x0088C2A0
    static void __cdecl AddIslandBounds(float minX, float minY, float minZ, float maxX, float maxY, float maxZ, uint32_t islandIndex); // 0x0088C2B0
    static uint8_t __cdecl IsPointInZone(const CVector* pos, uint32_t textLabelPart1, uint32_t textLabelPart2); // 0x0088C370
    static void* __cdecl Initialise();                                                          // 0x0088C490

    static constexpr int32_t MAX_NUM_MAP_ZONES = 300;
    static constexpr int32_t MAX_ZONES_VISITED = 100;

    static inline uint32_t& ms_nTotalNumberOfMapZones = Core::StaticRef<uint32_t>(0x1205CA4);
    static inline uint32_t& ms_nZonesRevealed         = Core::StaticRef<uint32_t>(0x1205C90);

    static CZone* GetMapZoneArray() { return reinterpret_cast<CZone*>(Core::Rebase(0x1205D10)); }
    static bool*  GetZonesVisited() { return reinterpret_cast<bool*>(Core::Rebase(0x1205CA8)); }

    static void InjectHooks();
};

namespace CTheZonesAux {
    void __fastcall ClearHashNodeValue(void* self, void* edx);                                  // 0x0088C5E0
    int __fastcall HashMapClear(void* self, void* edx);                                         // 0x0088C5F0
    int __fastcall ClearPairOfMaps(void* self, void* edx);                                      // 0x0088C660
    void* __fastcall CtorPairOfMaps(void* self, void* edx);                                     // 0x0088C680
    int __cdecl GetTrafficLightStateNS(uint8_t isLongCycle, int timeOffset);                    // 0x0088C6F0
    int __cdecl GetTrafficLightStateEW(uint8_t isLongCycle, int timeOffset);                    // 0x0088C750
    int __cdecl GetTrafficLightStateNSNow(uint8_t isLongCycle);                                 // 0x0088C7B0
    int __cdecl GetTrafficLightStateEWNow(uint8_t isLongCycle);                                 // 0x0088C7C0
    int __cdecl GetTrafficLightOrientationFromDeg(float angleDeg);                              // 0x0088C7D0
    int __cdecl GetTrafficLightOrientationFromDir(float dirX, float dirY);                      // 0x0088C810
    float* __cdecl InitTrafficLightColors();                                                    // 0x0088C880
    uint8_t __cdecl ShouldVehicleStopForTrafficLight(void* vehicle, float* outSpeed, int nodeIdx, int linkIdx); // 0x0088C940

    void InstallHooks();
}
