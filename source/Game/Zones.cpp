#include "Game/Zones.h"
#include "Game/Hud.h"
#include "Game/Timer.h"

#include "Core/Hook.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstring>
#include <intrin.h>
#include <numbers>

namespace {

struct IslandBox {
    float minX;
    float minY;
    float minZ;
    float pad0C;
    float maxX;
    float maxY;
    float maxZ;
    float pad1C;
};
VALIDATE_SIZE(IslandBox, 0x20);

struct ZonesHashNodeValue {
    uint8_t  m_bValid;   // +0x00
    uint8_t  m_pad01[3]; // +0x01
    uint32_t m_nValue;   // +0x04
};
VALIDATE_SIZE(ZonesHashNodeValue, 0x08);
VALIDATE_OFFSET(ZonesHashNodeValue, m_nValue, 0x04);

struct ZonesHashNode {
    uint32_t           m_nKey;   // +0x00
    ZonesHashNodeValue m_value;  // +0x04
    ZonesHashNode*     m_pNext;  // +0x0C
};
VALIDATE_SIZE(ZonesHashNode, 0x10);
VALIDATE_OFFSET(ZonesHashNode, m_value, 0x04);
VALIDATE_OFFSET(ZonesHashNode, m_pNext, 0x0C);

struct ZonesHashMap {
    ZonesHashNode** m_ppBuckets; // +0x00
    uint16_t        m_nCapacity; // +0x04
    uint16_t        m_nCount;    // +0x06
    uint8_t         m_pad08[3];  // +0x08
    uint8_t         m_bFlag;     // +0x0B
};
VALIDATE_SIZE(ZonesHashMap, 0x0C);
VALIDATE_OFFSET(ZonesHashMap, m_nCapacity, 0x04);
VALIDATE_OFFSET(ZonesHashMap, m_nCount,    0x06);
VALIDATE_OFFSET(ZonesHashMap, m_bFlag,     0x0B);

struct ZonesPairOfMaps {
    uint32_t     m_nUnk00;  // +0x00
    ZonesHashMap m_map0;    // +0x04 .. +0x0F (CDrawListMap alt nesnesi)
    ZonesHashMap m_map1;    // +0x10 .. +0x1B
};
VALIDATE_SIZE(ZonesPairOfMaps, 0x1C);
VALIDATE_OFFSET(ZonesPairOfMaps, m_map0, 0x04);
VALIDATE_OFFSET(ZonesPairOfMaps, m_map1, 0x10);

// 0x005B1C10 (sub_5B1C10): RAGE TLS sysMemAllocator::Free(ptr) (vtable[3])
inline void RageTlsFree(void* ptr) {
    if (!ptr) {
        return;
    }
    const uintptr_t tlsArray = __readfsdword(0x2C);
    const uintptr_t tlsBlock = *reinterpret_cast<const uintptr_t*>(tlsArray);
    void* allocator = *reinterpret_cast<void**>(tlsBlock + 8);
    using FreeFn = void(__thiscall*)(void*, void*);
    (*reinterpret_cast<FreeFn**>(allocator))[3](allocator, ptr);
}

uint32_t* GetIslandBoxCounts() {
    return reinterpret_cast<uint32_t*>(Core::Rebase(0x01205C94));
}

IslandBox (*GetIslandBoxes())[10] {
    return reinterpret_cast<IslandBox(*)[10]>(Core::Rebase(0x01208BF0));
}

uint8_t IsPointInIslandIndex(const CVector* pos, uint32_t islandIndex) {
    const uint32_t count = GetIslandBoxCounts()[islandIndex];
    if (count == 0u) {
        return 0;
    }

    const float x = pos->x;
    const IslandBox* boxes = GetIslandBoxes()[islandIndex];
    for (uint32_t i = 0; i < count; ++i) {
        if (boxes[i].minX <= x && x <= boxes[i].maxX) {
            const float y = pos->y;
            if (boxes[i].minY <= y && y <= boxes[i].maxY) {
                return 1;
            }
        }
    }
    return 0;
}

} // namespace

int __cdecl CTheZones::ComputeZoneCentersAndFlags() {
    const uint32_t numZones = ms_nTotalNumberOfMapZones;
    int result = static_cast<int>(numZones);
    if (numZones == 0u) {
        return result;
    }

    CZone* zones = GetMapZoneArray();
    for (uint32_t i = 0; i < numZones; ++i) {
        int64_t sumX = 0;
        int64_t sumY = 0;
        int32_t matchCount = 0;
        uint32_t totalDiag = 0;

        const uint32_t label0 = *reinterpret_cast<const uint32_t*>(zones[i].m_szTextLabel);
        const uint32_t label1 = *reinterpret_cast<const uint32_t*>(zones[i].m_szTextLabel + 4);
        const float outerDz = static_cast<float>(zones[i].m_nMinZ) - static_cast<float>(zones[i].m_nMaxZ);

        for (uint32_t j = 0; j < numZones; ++j) {
            const uint32_t other0 = *reinterpret_cast<const uint32_t*>(zones[j].m_szTextLabel);
            const uint32_t other1 = *reinterpret_cast<const uint32_t*>(zones[j].m_szTextLabel + 4);
            if (other0 == label0 && other1 == label1) {
                sumX += (static_cast<int32_t>(zones[j].m_nMaxX) + static_cast<int32_t>(zones[j].m_nMinX)) / 2;
                sumY += (static_cast<int32_t>(zones[j].m_nMaxY) + static_cast<int32_t>(zones[j].m_nMinY)) / 2;
                const float dx = static_cast<float>(zones[j].m_nMinX) - static_cast<float>(zones[j].m_nMaxX);
                const float dy = static_cast<float>(zones[j].m_nMinY) - static_cast<float>(zones[j].m_nMaxY);
                ++matchCount;
                const double dist = std::sqrt(
                    static_cast<double>(dx) * static_cast<double>(dx) +
                    static_cast<double>(outerDz) * static_cast<double>(outerDz) +
                    static_cast<double>(dy) * static_cast<double>(dy));
                totalDiag += static_cast<uint32_t>(static_cast<int64_t>(dist));
            }
        }

        zones[i].m_nCenterX = static_cast<int16_t>(sumX / matchCount);
        result = static_cast<int>(sumY / matchCount);
        zones[i].m_nCenterY = static_cast<int16_t>(result);

        const uint8_t isLarge = (totalDiag > 200u) ? 1u : 0u;
        zones[i].m_nFlags ^= (zones[i].m_nFlags ^ isLarge) & 1u;
    }

    return result;
}

uint8_t __cdecl CTheZones::PointLiesWithinZone(const CVector* pos, const CZone* zone) {
    if (pos->x >= static_cast<float>(zone->m_nMinX) &&
        static_cast<float>(zone->m_nMaxX) >= pos->x &&
        pos->y >= static_cast<float>(zone->m_nMinY) &&
        static_cast<float>(zone->m_nMaxY) >= pos->y &&
        pos->z >= static_cast<float>(zone->m_nMinZ) &&
        static_cast<float>(zone->m_nMaxZ) >= pos->z) {
        return 1;
    }
    return 0;
}

uint8_t __cdecl CTheZones::Save() {
    // 0x0082DEA0 (jmp sub_82BF60): Save tamponuna yazma alt sistemi (pakette açılmamış)
    Core::Hook::Call<void>(0x0082DEA0, &ms_nTotalNumberOfMapZones, 4);
    CZone* zones = GetMapZoneArray();
    for (int i = 0; i < MAX_NUM_MAP_ZONES; ++i) {
        Core::Hook::Call<void>(0x0082DEA0, &zones[i], static_cast<int>(sizeof(CZone)));
    }
    Core::Hook::Call<void>(0x0082DEA0, GetZonesVisited(), MAX_ZONES_VISITED);
    Core::Hook::Call<void>(0x0082DEA0, &ms_nZonesRevealed, 4);
    return 1;
}

uint8_t __cdecl CTheZones::Load() {
    // 0x0082DEB0 (jmp sub_82BFE0): Save tamponundan okuma alt sistemi (pakette açılmamış)
    Core::Hook::Call<void>(0x0082DEB0, &ms_nTotalNumberOfMapZones, 4);
    CZone* zones = GetMapZoneArray();
    for (int i = 0; i < MAX_NUM_MAP_ZONES; ++i) {
        Core::Hook::Call<void>(0x0082DEB0, &zones[i], static_cast<int>(sizeof(CZone)));
    }
    Core::Hook::Call<void>(0x0082DEB0, GetZonesVisited(), MAX_ZONES_VISITED);
    Core::Hook::Call<void>(0x0082DEB0, &ms_nZonesRevealed, 4);
    return 1;
}

CZone* __cdecl CTheZones::FindSmallestZoneForPosition(const CVector* pos) {
    CZone* zones = GetMapZoneArray();
    uint32_t bestSpan = static_cast<uint32_t>(
        (static_cast<int32_t>(zones[0].m_nMaxX) - static_cast<int32_t>(zones[0].m_nMinX)) +
        (static_cast<int32_t>(zones[0].m_nMaxY) - static_cast<int32_t>(zones[0].m_nMinY)));
    CZone* bestZone = &zones[0];

    const uint32_t numZones = ms_nTotalNumberOfMapZones;
    for (uint32_t i = 1; i < numZones; ++i) {
        if (PointLiesWithinZone(pos, &zones[i]) != 0) {
            const uint32_t span = static_cast<uint32_t>(
                (static_cast<int32_t>(zones[i].m_nMaxX) - static_cast<int32_t>(zones[i].m_nMinX)) +
                (static_cast<int32_t>(zones[i].m_nMaxY) - static_cast<int32_t>(zones[i].m_nMinY)));
            if (span < bestSpan) {
                bestZone = &zones[i];
                bestSpan = span;
            }
        }
    }

    return bestZone;
}

CZone* __cdecl CTheZones::GetMapZone(int index) {
    return &GetMapZoneArray()[index];
}

int __cdecl CTheZones::GetIslandForPosition(const CVector* pos) {
    const uint32_t* counts = GetIslandBoxCounts();
    const IslandBox (*boxes)[10] = GetIslandBoxes();

    for (uint32_t island = 0; island < 4u; ++island) {
        const uint32_t count = counts[island];
        if (count == 0u) {
            continue;
        }
        const float x = pos->x;
        for (uint32_t i = 0; i < count; ++i) {
            if (boxes[island][i].minX <= x && x <= boxes[island][i].maxX) {
                const float y = pos->y;
                if (boxes[island][i].minY <= y && y <= boxes[island][i].maxY) {
                    return static_cast<int>(island);
                }
            }
        }
    }
    return 5;
}

uint8_t __cdecl CTheZones::IsPointInIsland2(const CVector* pos) {
    return IsPointInIslandIndex(pos, 2u);
}

uint8_t __cdecl CTheZones::IsPointInIsland3(const CVector* pos) {
    return IsPointInIslandIndex(pos, 3u);
}

uint8_t __cdecl CTheZones::IsPointInIsland0(const CVector* pos) {
    return IsPointInIslandIndex(pos, 0u);
}

uint8_t __cdecl CTheZones::IsPointInIsland1(const CVector* pos) {
    return IsPointInIslandIndex(pos, 1u);
}

int __cdecl CTheZones::Init() {
    // 0x00B3CC50: CSaveGames::RegisterSaveHandler (harici alt sistem)
    return Core::Hook::CallMethod<int>(
        0x00B3CC50,
        reinterpret_cast<void*>(Core::Rebase(0x01692078)),
        "Zones",
        reinterpret_cast<void*>(&Load),
        reinterpret_cast<void*>(&Save));
}

int __cdecl CTheZones::PostZonesInit() {
    ComputeZoneCentersAndFlags();
    // 0x0088BB90 (loc_88BB90): pakette açılmamış post-init kuyruk atlaması
    return Core::Hook::Call<int>(0x0088BB90);
}

void __cdecl CTheZones::AddIslandBounds(
    float minX,
    float minY,
    float minZ,
    float maxX,
    float maxY,
    float maxZ,
    uint32_t islandIndex) {
    if (minX > maxX) {
        std::swap(minX, maxX);
    }
    if (minY > maxY) {
        std::swap(minY, maxY);
    }
    if (minZ > maxZ) {
        std::swap(minZ, maxZ);
    }

    if (islandIndex <= 3u) {
        uint32_t& count = GetIslandBoxCounts()[islandIndex];
        if (count < 10u) {
            IslandBox& box = GetIslandBoxes()[islandIndex][count];
            box.minX = minX;
            box.minY = minY;
            box.minZ = minZ;
            box.pad0C = 0.0f;
            box.maxX = maxX;
            box.maxY = maxY;
            box.maxZ = maxZ;
            box.pad1C = 0.0f;
            ++count;
        }
    }
}

uint8_t __cdecl CTheZones::IsPointInZone(const CVector* pos, uint32_t textLabelPart1, uint32_t textLabelPart2) {
    const uint32_t numZones = ms_nTotalNumberOfMapZones;
    for (uint32_t i = 0; i < numZones; ++i) {
        const CZone* zone = GetMapZone(static_cast<int>(i));
        if (*reinterpret_cast<const uint32_t*>(zone->m_szTextLabel) == textLabelPart1 &&
            *reinterpret_cast<const uint32_t*>(zone->m_szTextLabel + 4) == textLabelPart2 &&
            PointLiesWithinZone(pos, zone) != 0) {
            return 1;
        }
    }
    return 0;
}

void* __cdecl CTheZones::Initialise() {
    CZone* zones = GetMapZoneArray();
    for (int i = 0; i < MAX_NUM_MAP_ZONES; ++i) {
        *reinterpret_cast<uint32_t*>(zones[i].m_szInfoLabel) = 0;
        *reinterpret_cast<uint32_t*>(zones[i].m_szInfoLabel + 4) = 0;
        *reinterpret_cast<uint32_t*>(zones[i].m_szTextLabel) = 0;
        *reinterpret_cast<uint32_t*>(zones[i].m_szTextLabel + 4) = 0;
        zones[i].m_nMinX = 0;
        zones[i].m_nMinY = 0;
        zones[i].m_nMinZ = 0;
        zones[i].m_nMaxX = 0;
        zones[i].m_nMaxY = 0;
        zones[i].m_nMaxZ = 0;
        zones[i].m_nPopulationType = 35u;
        zones[i].m_nFlags = static_cast<uint8_t>((zones[i].m_nFlags & 0xF5u) | 4u);
    }

    std::memcpy(zones[0].m_szInfoLabel, "LIBERTY", 8);
    std::memcpy(zones[0].m_szTextLabel, "LIBERTY", 8);
    zones[0].m_nMinX = -3000;
    zones[0].m_nMinY = -3000;
    zones[0].m_nMinZ = -2000;
    zones[0].m_nMaxX = 3000;
    zones[0].m_nMaxY = 3000;
    zones[0].m_nMaxZ = 2000;

    uint32_t* counts = GetIslandBoxCounts();
    counts[0] = 0;
    counts[1] = 0;
    counts[2] = 0;
    counts[3] = 0;
    ms_nTotalNumberOfMapZones = 1;

    IslandBox (*boxes)[10] = GetIslandBoxes();
    for (int island = 0; island < 4; ++island) {
        for (int j = 0; j < 10; ++j) {
            boxes[island][j].minX = FLT_MAX;
            boxes[island][j].minY = FLT_MAX;
            boxes[island][j].minZ = FLT_MAX;
            boxes[island][j].pad0C = 0.0f;
            boxes[island][j].maxX = -FLT_MAX;
            boxes[island][j].maxY = -FLT_MAX;
            boxes[island][j].maxZ = -FLT_MAX;
            boxes[island][j].pad1C = 0.0f;
        }
    }

    return reinterpret_cast<uint8_t*>(boxes) + sizeof(IslandBox) * 40 + 0x18;
}

void CTheZones::InjectHooks() {
    Core::Hook::Install(0x0088BD20, &ComputeZoneCentersAndFlags);
    Core::Hook::Install(0x0088BEC0, &PointLiesWithinZone);
    Core::Hook::Install(0x0088BF30, &Save);
    Core::Hook::Install(0x0088BF90, &Load);
    Core::Hook::Install(0x0088BFF0, &FindSmallestZoneForPosition);
    Core::Hook::Install(0x0088C080, &GetMapZone);
    Core::Hook::Install(0x0088C090, &GetIslandForPosition);
    Core::Hook::Install(0x0088C100, &IsPointInIsland2);
    Core::Hook::Install(0x0088C160, &IsPointInIsland3);
    Core::Hook::Install(0x0088C1C0, &IsPointInIsland0);
    Core::Hook::Install(0x0088C220, &IsPointInIsland1);
    Core::Hook::Install(0x0088C280, &Init);
    Core::Hook::Install(0x0088C2A0, &PostZonesInit);
    Core::Hook::Install(0x0088C2B0, &AddIslandBounds);
    Core::Hook::Install(0x0088C370, &IsPointInZone);
    // 0x0088C3D0 (FindZoneIndexByInfoLabel): Kural 5 - TlsIndex adresi eksik
    Core::Hook::Install(0x0088C490, &Initialise);

    CTheZonesAux::InstallHooks();
}

namespace CTheZonesAux {

void __fastcall ClearHashNodeValue(void* self, void* /*edx*/) {
    auto* val = static_cast<ZonesHashNodeValue*>(self);
    val->m_bValid = 0;
    val->m_nValue = 0;
}

int __fastcall HashMapClear(void* self, void* /*edx*/) {
    auto* map = static_cast<ZonesHashMap*>(self);
    for (uint32_t i = 0; i < map->m_nCapacity; ++i) {
        ZonesHashNode* node = map->m_ppBuckets[i];
        while (node != nullptr) {
            ZonesHashNode* next = node->m_pNext;
            ClearHashNodeValue(&node->m_value, nullptr);
            RageTlsFree(node);
            node = next;
        }
    }

    RageTlsFree(map->m_ppBuckets);
    map->m_ppBuckets = nullptr;
    map->m_nCount = 0;
    map->m_nCapacity = 0;
    return 0;
}

int __fastcall ClearPairOfMaps(void* self, void* /*edx*/) {
    auto* pair = static_cast<ZonesPairOfMaps*>(self);
    reinterpret_cast<CDrawListMap*>(&pair->m_map0)->Kill();
    return HashMapClear(&pair->m_map1, nullptr);
}

void* __fastcall CtorPairOfMaps(void* self, void* /*edx*/) {
    auto* pair = static_cast<ZonesPairOfMaps*>(self);
    pair->m_nUnk00 = 0;
    pair->m_map0.m_nCapacity = 0;
    pair->m_map0.m_nCount = 0;
    pair->m_map0.m_ppBuckets = nullptr;
    pair->m_map0.m_bFlag = 0;
    pair->m_map1.m_nCount = 0;
    pair->m_map1.m_nCapacity = 0;
    pair->m_map1.m_ppBuckets = nullptr;
    pair->m_map1.m_bFlag = 0;
    reinterpret_cast<CDrawListMap*>(&pair->m_map0)->Kill();
    HashMapClear(&pair->m_map1, nullptr);
    return pair;
}

int __cdecl GetTrafficLightStateNS(uint8_t isLongCycle, int timeOffset) {
    const uint32_t gameTime = CTimer::m_snTimeInMilliseconds + static_cast<uint32_t>(timeOffset);
    if (isLongCycle != 0) {
        const uint32_t phase = gameTime % 40000u;
        if (phase < 25000u) {
            return 0;
        }
        return (phase < 27500u) ? 1 : 2;
    }

    const uint32_t phase = gameTime % 25000u;
    if (phase < 10000u) {
        return 0;
    }
    return (phase < 12500u) ? 1 : 2;
}

int __cdecl GetTrafficLightStateEW(uint8_t isLongCycle, int timeOffset) {
    const uint32_t gameTime = CTimer::m_snTimeInMilliseconds + static_cast<uint32_t>(timeOffset);
    if (isLongCycle != 0) {
        const uint32_t phase = gameTime % 40000u;
        if (phase < 27500u) {
            return 2;
        }
        return (phase < 37500u) ? 0 : 1;
    }

    const uint32_t phase = gameTime % 25000u;
    if (phase < 12500u) {
        return 2;
    }
    return (phase < 22500u) ? 0 : 1;
}

int __cdecl GetTrafficLightStateNSNow(uint8_t isLongCycle) {
    return GetTrafficLightStateNS(isLongCycle, 0);
}

int __cdecl GetTrafficLightStateEWNow(uint8_t isLongCycle) {
    return GetTrafficLightStateEW(isLongCycle, 0);
}

int __cdecl GetTrafficLightOrientationFromDeg(float angleDeg) {
    if ((angleDeg > 60.0f && angleDeg < 150.0f) || (angleDeg > 240.0f && angleDeg < 330.0f)) {
        return 1;
    }
    return 2;
}

int __cdecl GetTrafficLightOrientationFromDir(float dirX, float dirY) {
    constexpr float kRadToDeg = 180.0f / std::numbers::pi_v<float>;
    float deg = static_cast<float>(std::atan2(-static_cast<double>(dirX), static_cast<double>(dirY))) * kRadToDeg;
    while (deg < 0.0f) {
        deg += 360.0f;
    }
    return GetTrafficLightOrientationFromDeg(deg);
}

float* __cdecl InitTrafficLightColors() {
    // 0x0088A3E0 / 0x0088A230: görsel ayarlar/trafik ışığı renk yapılandırma okuyucusu (harici)
    Core::Hook::CallMethod<void>(
        0x0088A3E0,
        reinterpret_cast<void*>(Core::Rebase(0x01209140)),
        reinterpret_cast<void*>(Core::Rebase(0x011E916C)),
        "trafficLight",
        reinterpret_cast<void*>(Core::Rebase(0x00D673D0)));

    float tmp[4]{};
    auto* green = Core::Hook::CallMethod<float*>(
        0x0088A230,
        reinterpret_cast<void*>(Core::Rebase(0x011E916C)),
        tmp,
        "trafficLight.green.color");
    auto* greenDst = reinterpret_cast<float*>(Core::Rebase(0x01209120));
    greenDst[0] = green[0];
    greenDst[1] = green[1];
    greenDst[2] = green[2];
    greenDst[3] = green[3];

    auto* amber = Core::Hook::CallMethod<float*>(
        0x0088A230,
        reinterpret_cast<void*>(Core::Rebase(0x011E916C)),
        tmp,
        "trafficLight.amber.color");
    auto* amberDst = reinterpret_cast<float*>(Core::Rebase(0x01209130));
    amberDst[0] = amber[0];
    amberDst[1] = amber[1];
    amberDst[2] = amber[2];
    amberDst[3] = amber[3];
    return amber;
}

uint8_t __cdecl ShouldVehicleStopForTrafficLight(void* vehicle, float* outSpeed, int nodeIdx, int linkIdx) {
    // CVehicle alanları: +0x20 m_pMatrix, +0xE24 nodeAddr[], +0xE5C linkSlot[], +0xFA0 driverPed
    auto* veh = static_cast<uint8_t*>(vehicle);
    const uint32_t curNodeAddr = *reinterpret_cast<const uint32_t*>(veh + 0xE24 + nodeIdx * 4);
    const uint16_t areaId = static_cast<uint16_t>(curNodeAddr & 0xFFFFu);
    if (areaId == 0xFFFFu) {
        return 0;
    }

    auto** nodeArrays = reinterpret_cast<uint8_t**>(Core::Rebase(0x01640B64));
    auto** linkArrays = reinterpret_cast<uint8_t**>(Core::Rebase(0x01640C64));
    if (nodeArrays[areaId] == nullptr) {
        return 0;
    }

    const int16_t linkSlot = *reinterpret_cast<const int16_t*>(veh + 0xE5C + linkIdx * 2);
    const uint8_t lightType = static_cast<uint8_t>(linkArrays[areaId][8 * linkSlot + 5] >> 6);
    if (lightType == 0u) {
        return 0;
    }

    const uint16_t curNodeIndex = static_cast<uint16_t>(curNodeAddr >> 16);
    const uint8_t isLongCycle = static_cast<uint8_t>((nodeArrays[areaId][32 * curNodeIndex + 0x1F] >> 5) & 1u);

    const int lightState = (lightType == 1u)
        ? GetTrafficLightStateNS(isLongCycle, 0)
        : GetTrafficLightStateEW(isLongCycle, 0);

    if (lightState != 2) {
        if (lightState != 1) {
            return 0;
        }
        // 0x00BE6140: alt yordam sub_BE6020 pakette açılmamış (sürücü hız/agresiflik kontrolü)
        if (Core::Hook::Call<uint8_t>(0x00BE6140, *reinterpret_cast<void**>(veh + 0xFA0)) != 0) {
            return 0;
        }
    }

    const uint32_t nextNodeAddr = *reinterpret_cast<const uint32_t*>(veh + 0xE28 + nodeIdx * 4);
    const uint16_t nextAreaId = static_cast<uint16_t>(nextNodeAddr & 0xFFFFu);
    if (nextAreaId == 0xFFFFu || nodeArrays[nextAreaId] == nullptr) {
        return 0;
    }

    const uint16_t nextNodeIndex = static_cast<uint16_t>(nextNodeAddr >> 16);
    const auto* nextCoords = reinterpret_cast<const int16_t*>(nodeArrays[nextAreaId] + 32 * nextNodeIndex);
    const auto* curCoords = reinterpret_cast<const int16_t*>(nodeArrays[areaId] + 32 * curNodeIndex);

    const float curX = static_cast<float>(curCoords[10]) * 0.125f;
    const float curY = static_cast<float>(curCoords[11]) * 0.125f;
    const float curZ = static_cast<float>(curCoords[12]) * 0.015625f;

    const float nextX = static_cast<float>(nextCoords[10]) * 0.125f;
    const float nextY = static_cast<float>(nextCoords[11]) * 0.125f;
    const float nextZ = static_cast<float>(nextCoords[12]) * 0.015625f;

    const float stopRatio = static_cast<float>((linkArrays[areaId][8 * linkSlot + 6] >> 4) & 7u) * 0.125f;

    CVector dir{
        nextX - curX,
        nextY - curY,
        nextZ - curZ
    };
    const CVector stopPos{
        dir.x * stopRatio + curX,
        dir.y * stopRatio + curY,
        dir.z * stopRatio + curZ
    };

    dir.Normalise();

    const auto* mat = *reinterpret_cast<const float* const*>(veh + 0x20);
    const float proj =
        (mat[14] - stopPos.z) * dir.z +
        (mat[13] - stopPos.y) * dir.y +
        (mat[12] - stopPos.x) * dir.x;

    if (proj >= 0.0f || proj <= -14.0f) {
        return 0;
    }

    if (proj > -4.0f) {
        *outSpeed = 0.0f;
    } else {
        *outSpeed = 0.5f - (proj + 14.0f) * 0.04f;
    }
    return 1;
}

void InstallHooks() {
    Core::Hook::Install(0x0088C5E0, &ClearHashNodeValue);
    Core::Hook::Install(0x0088C5F0, &HashMapClear);
    Core::Hook::Install(0x0088C660, &ClearPairOfMaps);
    Core::Hook::Install(0x0088C680, &CtorPairOfMaps);
    Core::Hook::Install(0x0088C6F0, &GetTrafficLightStateNS);
    Core::Hook::Install(0x0088C750, &GetTrafficLightStateEW);
    Core::Hook::Install(0x0088C7B0, &GetTrafficLightStateNSNow);
    Core::Hook::Install(0x0088C7C0, &GetTrafficLightStateEWNow);
    Core::Hook::Install(0x0088C7D0, &GetTrafficLightOrientationFromDeg);
    Core::Hook::Install(0x0088C810, &GetTrafficLightOrientationFromDir);
    Core::Hook::Install(0x0088C880, &InitTrafficLightColors);
    Core::Hook::Install(0x0088C940, &ShouldVehicleStopForTrafficLight);
}

} // namespace CTheZonesAux
