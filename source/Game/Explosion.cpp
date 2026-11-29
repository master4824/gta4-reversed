#include "Game/Explosion.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "Core/Hook.h"

namespace {

template <typename Ret, typename... Args>
inline Ret CallVTable(void* instance, std::size_t slotIndex, Args... args) {
    using Fn = Ret(__thiscall*)(void*, Args...);
    auto* vtable = *reinterpret_cast<std::uintptr_t**>(instance);
    auto  fn     = reinterpret_cast<Fn>(vtable[slotIndex]);
    return fn(instance, args...);
}

inline CExplosionFxInfo* GetExplosionFxTable() {
    return reinterpret_cast<CExplosionFxInfo*>(Core::Rebase(0x015C0778));
}

inline CExplosion** GetActiveExplosions() {
    return reinterpret_cast<CExplosion**>(Core::Rebase(0x015C12A8));
}

inline CExplosionEntityPair* GetExplosionEntityPairs() {
    return reinterpret_cast<CExplosionEntityPair*>(Core::Rebase(0x015C1328));
}

inline int32_t& GetExplosionEntityPairCount() {
    return *reinterpret_cast<int32_t*>(Core::Rebase(0x015C1734));
}

inline CExplosionHitPair* GetPendingHitPairs() {
    return reinterpret_cast<CExplosionHitPair*>(Core::Rebase(0x015C1938));
}

inline int32_t& GetPendingHitCount() {
    return *reinterpret_cast<int32_t*>(Core::Rebase(0x015C1728));
}

struct PhPoolHeader {
    uint8_t* m_pStorage; // +0x00
    uint8_t* m_pFlags;   // +0x04
    int32_t  m_nSize;    // +0x08
    int32_t  m_nStride;  // +0x0C
};

struct ExplosionFragDamageMsg {
    CEntity* m_pEntity;     // +0x00
    uint8_t  m_pad04[0x0C]; // +0x04
    float    m_aOrigin[4];  // +0x10
    float    m_fRadius;     // +0x20
    float    m_fForce;      // +0x24
    uint8_t  m_bFlag;       // +0x28
    uint8_t  m_pad29[3];    // +0x29
};
static_assert(sizeof(ExplosionFragDamageMsg) == 0x2C, "ExplosionFragDamageMsg size mismatch");

struct DataFileIter {
    char    m_szPath[128]; // +0x00
    int32_t m_nFileType;   // +0x80
    int32_t m_nIndex;      // +0x84
};
static_assert(sizeof(DataFileIter) == 0x88, "DataFileIter size mismatch");

// __thiscall -> __fastcall hook adaptors

CExplosionDamageList* __fastcall Hook_DamageListCtor(CExplosionDamageList* self, void* /*edx*/) {
    for (int32_t i = 0; i < CExplosionDamageList::MAX_ENTITIES; ++i) {
        self->m_apEntities[i] = nullptr;
    }
    return self;
}

void __fastcall Hook_DamageListInsertIfCloser(
    CExplosionDamageList* self,
    void* /*edx*/,
    CEntity*       entity,
    const CVector* origin) {
    self->InsertIfCloser(entity, origin);
}

void __fastcall Hook_DamageListClear(CExplosionDamageList* self, void* /*edx*/) {
    self->Clear();
}

void __fastcall Hook_DamageListApplyExplosionForce(
    CExplosionDamageList* self,
    void* /*edx*/,
    const float* originVec4,
    float        forceScale,
    float        radius,
    float        baseForce) {
    self->ApplyExplosionForce(originVec4, forceScale, radius, baseForce);
}

int32_t __fastcall Hook_BehaviorTestBoundOverlap(
    const phInstBehaviorExplosionGta* self,
    void* /*edx*/,
    const CVector* relPos,
    const CVector* radii) {
    return self->TestBoundOverlap(relPos, radii);
}

void __fastcall Hook_BehaviorCollectAttachedPeds(
    phInstBehaviorExplosionGta* self,
    void* /*edx*/,
    const void* vehicleEntity) {
    self->CollectAttachedPeds(vehicleEntity);
}

void __fastcall Hook_BehaviorModifyForceThunk(
    phInstBehaviorExplosionGta* self,
    void* /*edx*/,
    float*  impulseData,
    int32_t explosionType) {
    self->ModifyForceThunk(impulseData, explosionType);
}

void __fastcall Hook_BehaviorOnApplyImpulse(
    phInstBehaviorExplosionGta* self,
    void* /*edx*/,
    const float* impulseData) {
    self->OnApplyImpulse(impulseData);
}

void __fastcall Hook_BehaviorReset(phInstBehaviorExplosionGta* self, void* /*edx*/) {
    self->Reset();
}

bool __fastcall Hook_BehaviorCollideObjects(
    phInstBehaviorExplosionGta* self,
    void* /*edx*/,
    int32_t a2,
    int32_t a3,
    void*   otherInst,
    int32_t a5,
    int32_t a6) {
    return self->CollideObjects(a2, a3, otherInst, a5, a6);
}

int32_t __fastcall Hook_BehaviorUpdate(phInstBehaviorExplosionGta* self, void* /*edx*/, float dt) {
    return self->Update(dt);
}

bool __fastcall Hook_BehaviorFindHitPointsSimple(
    phInstBehaviorExplosionGta* self,
    void* /*edx*/,
    void*    otherInst,
    uint8_t* outHits,
    int32_t* outCount,
    int32_t  maxHits) {
    return self->FindHitPointsSimple(otherInst, outHits, outCount, maxHits);
}

bool __fastcall Hook_BehaviorFindHitPointsDetailed(
    phInstBehaviorExplosionGta* self,
    void* /*edx*/,
    void*    otherInst,
    uint8_t* outHits,
    int32_t* outCount,
    int32_t  maxHits) {
    return self->FindHitPointsDetailed(otherInst, outHits, outCount, maxHits);
}

void __fastcall Hook_BehaviorProcessHits(
    phInstBehaviorExplosionGta* self,
    void* /*edx*/,
    const CExplosionHitPair* hits,
    int32_t                  count) {
    self->ProcessHits(hits, count);
}

void* __fastcall Hook_BehaviorDeletingDtor(
    phInstBehaviorExplosionGta* self,
    void* /*edx*/,
    uint8_t flags) {
    auto* bytes = reinterpret_cast<uint8_t*>(self);
    const uintptr_t baseVtbl = Core::Rebase(0x00D796BC);
    if ((flags & 2u) != 0) {
        auto*    allocBase = bytes - 4;
        uint32_t count     = *reinterpret_cast<uint32_t*>(allocBase);
        uint8_t* cur       = bytes + static_cast<std::size_t>(count) * 0x1Cu;
        while (count > 0) {
            cur -= 0x1Cu;
            --count;
            *reinterpret_cast<uintptr_t*>(cur) = baseVtbl;
        }
        if ((flags & 1u) != 0) {
            Core::Hook::Call<void>(0x005B1C10, allocBase);
        }
        return allocBase;
    }

    *reinterpret_cast<uintptr_t*>(bytes) = baseVtbl;
    if ((flags & 1u) != 0) {
        Core::Hook::Call<void>(0x005B1C10, bytes);
    }
    return bytes;
}

void __fastcall Hook_DamageListCollectNearbyObjects(
    CExplosionDamageList* self,
    void* /*edx*/,
    int32_t        unusedFlag,
    const CVector* origin) {
    self->CollectNearbyObjects(unusedFlag, origin);
}

bool __fastcall Hook_BehaviorIsActive(const phInstBehaviorExplosionGta* self, void* /*edx*/) {
    return self->IsActive();
}

} // namespace

// ============================================================================
// CExplosionDamageList
// ============================================================================

// 0x0095C300
CExplosionDamageList::CExplosionDamageList() {
    for (int32_t i = 0; i < MAX_ENTITIES; ++i) {
        m_apEntities[i] = nullptr;
    }
}

// 0x0095C320
void CExplosionDamageList::InsertIfCloser(CEntity* entity, const CVector* origin) {
    CVector tempCenter{};
    const CVector* center = CallVTable<const CVector*>(entity, 21, &tempCenter);

    const double dx   = static_cast<double>(center->x) - static_cast<double>(origin->x);
    const double dy   = static_cast<double>(center->y) - static_cast<double>(origin->y);
    const double dz   = static_cast<double>(center->z) - static_cast<double>(origin->z);
    const float  dist = static_cast<float>(std::sqrt(dx * dx + dy * dy + dz * dz));

    const float boundRadius   = CallVTable<float>(entity, 22);
    const float effectiveDist = dist - boundRadius;

    for (int32_t i = 0; i < MAX_ENTITIES; ++i) {
        CEntity* cur = m_apEntities[i];
        if (!cur) {
            continue;
        }

        const CVector* curCenter = CallVTable<const CVector*>(cur, 21, &tempCenter);
        const double   cdx       = static_cast<double>(curCenter->x) - static_cast<double>(origin->x);
        const double   cdy       = static_cast<double>(curCenter->y) - static_cast<double>(origin->y);
        const double   cdz       = static_cast<double>(curCenter->z) - static_cast<double>(origin->z);
        const float    curDist   = static_cast<float>(std::sqrt(cdx * cdx + cdy * cdy + cdz * cdz));
        const float    curRadius = CallVTable<float>(cur, 22);

        if (curDist - curRadius > effectiveDist) {
            if (m_apEntities[i]) {
                m_apEntities[i]->CleanUpOldReference(&m_apEntities[i]);
            }
            m_apEntities[i] = entity;
            entity->RegisterReference(&m_apEntities[i]);
            return;
        }
    }
}

// 0x0095C410
void CExplosionDamageList::Clear() {
    for (int32_t i = 0; i < MAX_ENTITIES; ++i) {
        if (m_apEntities[i]) {
            m_apEntities[i]->CleanUpOldReference(&m_apEntities[i]);
            m_apEntities[i] = nullptr;
        }
    }
}

// 0x0095D910
void CExplosionDamageList::CollectNearbyObjects(int32_t /*unusedFlag*/, const CVector* origin) {
    Clear();

    void* const critSec = reinterpret_cast<void*>(Core::Rebase(0x019AA06C));
    Core::Hook::CallMethod<void>(0x005BC260, critSec);

    struct SpatialQueryBox {
        float    m_aData[4];
        float    m_aBoundsMin[4];
        uint8_t  m_pad20[0x30];
        uint32_t m_aFlags[4];
        uint32_t m_nTypeMask;
        uint32_t m_nFlags64;
        uint8_t  m_pad68[0x40];
    };
    static_assert(sizeof(SpatialQueryBox) == 0xA8, "SpatialQueryBox size mismatch");

    alignas(16) SpatialQueryBox queryBox{};
    std::memset(&queryBox, 0, sizeof(queryBox));
    queryBox.m_aFlags[0] = 0;
    queryBox.m_aFlags[1] = 0xFFFFFFFFu;
    queryBox.m_aFlags[2] = 0;
    queryBox.m_aFlags[3] = 0xFFFFFFFFu;
    queryBox.m_nTypeMask = 4u;
    queryBox.m_nFlags64  = 0u;

    queryBox.m_aData[0] = origin->x;
    queryBox.m_aData[1] = origin->y;
    queryBox.m_aData[2] = origin->z;

    const float radius = *reinterpret_cast<const float*>(Core::Rebase(0x00D50960));
    queryBox.m_aBoundsMin[0] = radius;
    queryBox.m_aBoundsMin[1] = radius;
    queryBox.m_aBoundsMin[2] = radius;

    void* const phLevel = *reinterpret_cast<void**>(Core::Rebase(0x01666880));
    int32_t     count   = 0;
    uint16_t    idx     = Core::Hook::CallMethod<uint16_t>(0x006A60C0, phLevel, &queryBox);
    while (idx != 0xFFFFu) {
        const auto* levelBytes = static_cast<const uint8_t*>(phLevel);
        const auto* entryTable = *reinterpret_cast<const uint8_t* const*>(levelBytes + 0x70);
        const auto  instAddr   = *reinterpret_cast<const std::uintptr_t*>(entryTable + static_cast<std::size_t>(idx) * 8 + 4) & ~std::uintptr_t(0xFu);
        auto*       entity     = Core::Hook::Call<CEntity*>(0x00A72220, reinterpret_cast<void*>(instAddr));

        if (Core::Hook::CallMethod<bool>(0x008C9990, reinterpret_cast<void*>(Core::Rebase(0x012C0400)), entity)) {
            if (count < MAX_ENTITIES) {
                m_apEntities[count] = entity;
                entity->RegisterReference(&m_apEntities[count]);
                ++count;
            } else {
                InsertIfCloser(entity, origin);
            }
        }

        idx = Core::Hook::CallMethod<uint16_t>(0x006A6120, phLevel, &queryBox);
    }

    Core::Hook::CallMethod<void>(0x005BC290, critSec);
}

// 0x0095DA80
void CExplosionDamageList::ApplyExplosionForce(
    const float* originVec4,
    float        forceScale,
    float        radius,
    float        baseForce) {
    const float forceStep = *reinterpret_cast<const float*>(Core::Rebase(0x00D796E8)); // 0.03334f

    for (int32_t i = 0; i < MAX_ENTITIES; ++i) {
        CEntity* entity = m_apEntities[i];
        if (!entity) {
            continue;
        }

        CVector entityPos{};
        CallVTable<void>(entity, 20, &entityPos);

        const double dx   = static_cast<double>(entityPos.x) - static_cast<double>(originVec4[0]);
        const double dy   = static_cast<double>(entityPos.y) - static_cast<double>(originVec4[1]);
        const double dz   = static_cast<double>(entityPos.z) - static_cast<double>(originVec4[2]);
        const float  dist = static_cast<float>(std::sqrt(dx * dx + dy * dy + dz * dz));

        const float boundRadius = CallVTable<float>(m_apEntities[i], 22);
        if (radius > dist - boundRadius) {
            float clampedForce = (forceScale * baseForce) * forceStep;
            if (clampedForce > 1.0f) {
                clampedForce = 1.0f;
            }

            ExplosionFragDamageMsg msg{};
            msg.m_pEntity    = m_apEntities[i];
            msg.m_aOrigin[0] = originVec4[0];
            msg.m_aOrigin[1] = originVec4[1];
            msg.m_aOrigin[2] = originVec4[2];
            msg.m_aOrigin[3] = originVec4[3];
            msg.m_fRadius    = radius;
            msg.m_fForce     = clampedForce;
            msg.m_bFlag      = 1;

            Core::Hook::CallMethod<void>(
                0x008CDFB0,
                reinterpret_cast<void*>(Core::Rebase(0x012C0400)),
                &msg,
                0);

            if (*reinterpret_cast<const uint8_t*>(Core::Rebase(0x00F2A8E4)) == 0) {
                if (m_apEntities[i]) {
                    m_apEntities[i]->CleanUpOldReference(&m_apEntities[i]);
                }
                m_apEntities[i] = nullptr;
            }
        }
    }
}

// ============================================================================
// phInstBehaviorExplosionGta
// ============================================================================

// 0x0095D6E0
int32_t phInstBehaviorExplosionGta::TestBoundOverlap(const CVector* relPos, const CVector* radii) const {
    const auto* inst      = static_cast<const uint8_t*>(m_pInst);
    const auto* archetype = *reinterpret_cast<const uint8_t* const*>(inst + 0x04);
    const auto* bound     = *reinterpret_cast<const uint8_t* const*>(archetype + 0x0C);

    if (bound[0x04] == 0) {
        const float boundRadius = *reinterpret_cast<const float*>(bound + 0x08);
        const float distSq      = (relPos->z * relPos->z) + (relPos->y * relPos->y) + (relPos->x * relPos->x);

        const float rx = boundRadius + radii->x;
        const float ry = boundRadius + radii->y;
        const float rz = boundRadius + radii->z;

        if ((rx * rx) < distSq) {
            return 0;
        }
        if ((ry * ry) < distSq) {
            return 0;
        }
        if ((rz * rz) < distSq) {
            return 0;
        }
        return 1;
    }

    const uint32_t rawX = *reinterpret_cast<const uint32_t*>(bound + 0x90);
    const uint32_t rawY = *reinterpret_cast<const uint32_t*>(bound + 0x94);
    const uint32_t rawZ = *reinterpret_cast<const uint32_t*>(bound + 0x98);

    const uint32_t maskX = *reinterpret_cast<const uint32_t*>(Core::Rebase(0x018A8CB0));
    const uint32_t maskY = *reinterpret_cast<const uint32_t*>(Core::Rebase(0x018A8CB4));
    const uint32_t maskZ = *reinterpret_cast<const uint32_t*>(Core::Rebase(0x018A8CB8));

    const uint32_t maskedX = rawX & maskX;
    const uint32_t maskedY = rawY & maskY;
    const uint32_t maskedZ = rawZ & maskZ;

    float absX = 0.0f;
    float absY = 0.0f;
    float absZ = 0.0f;
    std::memcpy(&absX, &maskedX, sizeof(float));
    std::memcpy(&absY, &maskedY, sizeof(float));
    std::memcpy(&absZ, &maskedZ, sizeof(float));

    const float negHalf = *reinterpret_cast<const float*>(Core::Rebase(0x00DCC5DC)); // -0.5f

    float negHalfExtents[4]{};
    negHalfExtents[0] = absX * negHalf;
    negHalfExtents[1] = absY * negHalf;
    negHalfExtents[2] = absZ * negHalf;

    uint32_t extentsRaw[4]{};
    extentsRaw[0] = rawX;
    extentsRaw[1] = rawY;
    extentsRaw[2] = rawZ;

    return Core::Hook::Call<int32_t>(
        0x005C5CA0,
        relPos,
        radii,
        negHalfExtents,
        reinterpret_cast<const void*>(Core::Rebase(0x0108A320)),
        extentsRaw,
        bound + 0x80);
}

// 0x0095D840
void phInstBehaviorExplosionGta::CollectAttachedPeds(const void* vehicleEntity) {
    const auto* pedPool = *reinterpret_cast<const PhPoolHeader* const*>(Core::Rebase(0x018A82AC));
    int32_t     index   = pedPool->m_nSize;

    while (index != 0) {
        --index;
        if ((pedPool->m_pFlags[index] & 0x80u) != 0) {
            continue;
        }

        auto* ped = pedPool->m_pStorage + static_cast<std::ptrdiff_t>(index) * pedPool->m_nStride;
        if (!ped) {
            continue;
        }

        if (!CallVTable<void*>(ped, 40)) {
            continue;
        }

        if ((ped[0x26C] & 0x04u) != 0) {
            continue;
        }

        if ((ped[0x1E2] & 0x0Fu) < 2u) {
            continue;
        }

        const void* attachedEntity = *reinterpret_cast<const void* const*>(ped + 0x1BC);
        if (!attachedEntity || attachedEntity != vehicleEntity) {
            continue;
        }

        int32_t& hitCount = GetPendingHitCount();
        if (hitCount < CExplosion::MAX_PENDING_HITS) {
            void*              inst = CallVTable<void*>(ped, 40);
            CExplosionHitPair* hits = GetPendingHitPairs();
            hits[hitCount].m_nBehaviorAddr = static_cast<uint32_t>(reinterpret_cast<std::uintptr_t>(this));
            hits[hitCount].m_pInst         = inst;
            ++hitCount;
        }
    }
}

// 0x0095ED50
void phInstBehaviorExplosionGta::ModifyForceThunk(float* impulseData, int32_t explosionType) {
    Core::Hook::Call<void>(0x0095DFA0, impulseData, explosionType);
}

// 0x0095ED70
void phInstBehaviorExplosionGta::OnApplyImpulse(const float* impulseData) {
    const auto* inst = static_cast<const uint8_t*>(m_pInst);
    float posX = *reinterpret_cast<const float*>(inst + 0x40);
    float posY = *reinterpret_cast<const float*>(inst + 0x44);
    float posZ = *reinterpret_cast<const float*>(inst + 0x48);

    const auto* archetype = *reinterpret_cast<const uint8_t* const*>(inst + 0x04);
    const auto* bound     = *reinterpret_cast<const uint8_t* const*>(archetype + 0x0C);
    if (bound[0x04] == 1) {
        const float half = *reinterpret_cast<const float*>(Core::Rebase(0x00DCE03C)); // 0.5f
        posX -= (*reinterpret_cast<const float*>(inst + 0x20) * m_fCurrentRadius) * half;
        posY -= (*reinterpret_cast<const float*>(inst + 0x24) * m_fCurrentRadius) * half;
        posZ -= (*reinterpret_cast<const float*>(inst + 0x28) * m_fCurrentRadius) * half;
    }

    const float explosionPos[3] = { posX, posY, posZ };
    const auto* expl            = reinterpret_cast<const uint8_t*>(m_pExplosion);
    const auto* hitInst         = *reinterpret_cast<void* const*>(impulseData);
    const int32_t explType      = *reinterpret_cast<const int32_t*>(expl + 0x40);
    const int32_t weaponType    = *reinterpret_cast<const int32_t*>(expl + 0x44);
    const void*   owner         = *reinterpret_cast<void* const*>(expl + 0x48);
    const void*   cause         = *reinterpret_cast<void* const*>(expl + 0x4C);
    const int32_t component     = *reinterpret_cast<const int32_t*>(impulseData + 0x0E);

    Core::Hook::Call<void>(
        0x0095E100,
        hitInst,
        impulseData[12],
        impulseData[13],
        m_fCurrentRadius,
        impulseData + 8,
        impulseData + 4,
        owner,
        cause,
        explosionPos,
        m_pExplosion,
        component);
    static_cast<void>(explType);
    static_cast<void>(weaponType);
}

// 0x0095FE10
bool phInstBehaviorExplosionGta::IsActive() const {
    if (!m_pExplosion) {
        return false;
    }

    const CExplosionFxInfo* fxTable   = GetExplosionFxTable();
    const float             maxRadius = fxTable[m_pExplosion->m_nType].m_fEndRadius * m_pExplosion->m_fRadiusScale;
    return maxRadius > m_fCurrentRadius;
}

// 0x0095FE40
void phInstBehaviorExplosionGta::Reset() {
    auto*       expl    = reinterpret_cast<uint8_t*>(m_pExplosion);
    const int32_t explType = *reinterpret_cast<const int32_t*>(expl + 0x40);
    const CExplosionFxInfo* fxTable = GetExplosionFxTable();

    m_fCurrentRadius = 0.001f;
    m_fSpeed         = fxTable[explType].m_fInitSpeed * *reinterpret_cast<const float*>(expl + 0x60);
    m_fDirectedWidth = fxTable[explType].m_fDirectedWidth;

    float life = fxTable[explType].m_fDirectedLifetime;
    if (life < 0.001f) {
        life = 0.001f;
    }
    m_fDirectedLifetime = life;

    auto* inst      = static_cast<uint8_t*>(m_pInst);
    auto* archetype = *reinterpret_cast<uint8_t**>(inst + 0x04);
    auto* bound     = *reinterpret_cast<uint8_t**>(archetype + 0x0C);
    if (bound[0x04] == 0) {
        Core::Hook::CallMethod<void>(0x006D49B0, bound, 0.001f);
        return;
    }

    if (*reinterpret_cast<const uint32_t*>(expl + 0x64) != 0) {
        alignas(16) uint8_t mat[0x40]{};
        Core::Hook::CallMethod<void>(0x00441ED0, mat, expl);
        const void* attachPos = Core::Hook::CallMethod<const void*>(0x00C748C0, expl);
        Core::Hook::CallMethod<void>(0x00513430, mat, attachPos);

        auto* m = reinterpret_cast<float*>(mat);
        const float halfR = m_fCurrentRadius * 0.5f;
        m[12] += m[8]  * halfR;
        m[13] += m[9]  * halfR;
        m[14] += m[10] * halfR;

        const double angle = *reinterpret_cast<const double*>(Core::Rebase(0x00D582A8));
        const float  c     = static_cast<float>(std::cos(angle));
        const float  s     = static_cast<float>(std::sin(angle));

        const float r0 = m[4] * c + m[8]  * s;
        const float r1 = m[5] * c + m[9]  * s;
        const float r2 = m[6] * c + m[10] * s;
        m[8]  = m[8]  * c - m[4] * s;
        m[9]  = m[9]  * c - m[5] * s;
        m[10] = m[10] * c - m[6] * s;
        m[4]  = r0;
        m[5]  = r1;
        m[6]  = r2;
        *reinterpret_cast<int32_t*>(mat + 0x3C) = *reinterpret_cast<const int32_t*>(mat + 0x1C);
        Core::Hook::CallMethod<void>(0x005171A0, inst, mat);
    } else {
        *reinterpret_cast<float*>(inst + 0x40) = *reinterpret_cast<const float*>(expl + 0x50) + (*reinterpret_cast<const float*>(expl + 0x70) * 0.001f) * 0.5f;
        *reinterpret_cast<float*>(inst + 0x44) = *reinterpret_cast<const float*>(expl + 0x54) + (*reinterpret_cast<const float*>(expl + 0x74) * 0.001f) * 0.5f;
        *reinterpret_cast<float*>(inst + 0x48) = *reinterpret_cast<const float*>(expl + 0x58) + (*reinterpret_cast<const float*>(expl + 0x78) * 0.001f) * 0.5f;
    }

    Core::Hook::CallMethod<void>(0x0068E2A0, bound, m_fDirectedWidth, m_fCurrentRadius);
}

// 0x0095E9E0
bool phInstBehaviorExplosionGta::CollideObjects(int32_t /*a2*/, int32_t /*a3*/, void* otherInst, int32_t /*a5*/, int32_t /*a6*/) {
    const uint16_t levelIdx = *reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(otherInst) + 0x08);
    const auto*    phLevel  = *reinterpret_cast<const uint8_t* const*>(Core::Rebase(0x018A87D8));
    if (levelIdx >= *reinterpret_cast<const uint16_t*>(phLevel + 0x26)) {
        return false;
    }

    if (m_fSpeed <= 1.0f || GetPendingHitCount() >= CExplosion::MAX_PENDING_HITS) {
        return false;
    }

    const auto* otherArch = *reinterpret_cast<const uint8_t* const*>(static_cast<const uint8_t*>(otherInst) + 0x04);
    const auto* selfArch  = *reinterpret_cast<const uint8_t* const*>(static_cast<const uint8_t*>(m_pInst) + 0x04);
    if ((*reinterpret_cast<const uint32_t*>(otherArch + 0x10) & *reinterpret_cast<const uint32_t*>(selfArch + 0x14)) == 0
        || (*reinterpret_cast<const uint32_t*>(otherArch + 0x14) & *reinterpret_cast<const uint32_t*>(selfArch + 0x10)) == 0) {
        return false;
    }

    auto*      entity    = Core::Hook::Call<uint8_t*>(0x00A72220, otherInst);
    const bool isPhysical = Core::Hook::CallMethod<bool>(0x004E0460, entity);
    uint8_t*   physEnt    = isPhysical ? entity : nullptr;

    bool isRagdollPed = false;
    if (physEnt && (*reinterpret_cast<const uint32_t*>(physEnt + 0x28) & 0x3C0u) == 0xC0u) {
        const uint16_t pedFlags = *reinterpret_cast<const uint16_t*>(physEnt + 0x1E2);
        if ((pedFlags & 0xFu) >= 2u && (pedFlags & 0x1000u) != 0) {
            isRagdollPed = true;
        }
    }

    if (((entity[0x24] & 1u) == 0 && !isRagdollPed)
        || (physEnt && CExplosionAux::HasPhysicalFlag1400(physEnt, nullptr) != 0)) {
        return false;
    }

    const auto* instBytes = static_cast<const uint8_t*>(m_pInst);
    const auto* expl      = reinterpret_cast<const uint8_t*>(m_pExplosion);
    const int32_t explType = *reinterpret_cast<const int32_t*>(expl + 0x40);
    const CExplosionFxInfo* fxTable = GetExplosionFxTable();
    const float forceScale = 1.0f - (m_fCurrentRadius / (fxTable[explType].m_fEndRadius * *reinterpret_cast<const float*>(expl + 0x60)));

    if (Core::Hook::CallMethod<bool>(0x008C9990, reinterpret_cast<void*>(Core::Rebase(0x012C0400)), entity)
        && Core::Hook::CallMethod<int32_t>(0x00C748E0, m_pExplosion) != 1
        && Core::Hook::CallMethod<int32_t>(0x00C74930, m_pExplosion) != 4) {
        ExplosionFragDamageMsg msg{};
        msg.m_pEntity    = reinterpret_cast<CEntity*>(entity);
        msg.m_aOrigin[0] = *reinterpret_cast<const float*>(instBytes + 0x40);
        msg.m_aOrigin[1] = *reinterpret_cast<const float*>(instBytes + 0x44);
        msg.m_aOrigin[2] = *reinterpret_cast<const float*>(instBytes + 0x48);
        msg.m_aOrigin[3] = *reinterpret_cast<const float*>(instBytes + 0x4C);
        msg.m_fRadius    = m_fCurrentRadius;
        msg.m_fForce     = fxTable[explType].m_fForceFactor * forceScale;
        msg.m_bFlag      = 1;
        Core::Hook::CallMethod<void>(0x008CDFB0, reinterpret_cast<void*>(Core::Rebase(0x012C0400)), &msg, 0);
    }

    int32_t&           hitCount = GetPendingHitCount();
    CExplosionHitPair* hits     = GetPendingHitPairs();
    hits[hitCount].m_nBehaviorAddr = static_cast<uint32_t>(reinterpret_cast<std::uintptr_t>(this));
    hits[hitCount].m_pInst         = otherInst;
    ++hitCount;

    if ((*reinterpret_cast<const uint32_t*>(entity + 0x28) & 0x3C0u) == 0x80u) {
        CollectAttachedPeds(entity);
        const int32_t vehType = *reinterpret_cast<const int32_t*>(entity + 0x1354);
        auto addCompInst = [&](uint32_t offset) {
            void* comp = *reinterpret_cast<void**>(entity + offset);
            if (!comp) {
                return;
            }
            void* compInst = CallVTable<void*>(comp, 40);
            if (compInst && hitCount < CExplosion::MAX_PENDING_HITS) {
                hits[hitCount].m_nBehaviorAddr = static_cast<uint32_t>(reinterpret_cast<std::uintptr_t>(this));
                hits[hitCount].m_pInst         = compInst;
                ++hitCount;
            }
        };
        if (vehType == 1) {
            addCompInst(0x0FA0);
            addCompInst(0x0FA4);
        } else if (vehType == 4) {
            addCompInst(0x0FA8);
            addCompInst(0x0FAC);
        }
    }

    return false;
}

// 0x0095EE50
bool phInstBehaviorExplosionGta::FindHitPointsSimple(void* otherInst, uint8_t* outHits, int32_t* outCount, int32_t maxHits) {
    *outCount = 0;

    const auto* otherBytes = static_cast<const uint8_t*>(otherInst);
    const auto* otherArch  = *reinterpret_cast<const uint8_t* const*>(otherBytes + 0x04);
    const auto* otherBound = *reinterpret_cast<const float* const*>(otherArch + 0x0C);
    const float* om        = reinterpret_cast<const float*>(otherBytes + 0x10);
    const float  otherCx   = (om[8] * otherBound[14] + om[4] * otherBound[13] + om[0] * otherBound[12]) + om[12];
    const float  otherCy   = (om[9] * otherBound[14] + om[5] * otherBound[13] + om[1] * otherBound[12]) + om[13];
    const float  otherCz   = (om[10] * otherBound[14] + om[6] * otherBound[13] + om[2] * otherBound[12]) + om[14];

    const auto* selfBytes = static_cast<const uint8_t*>(m_pInst);
    const auto* selfArch  = *reinterpret_cast<const uint8_t* const*>(selfBytes + 0x04);
    const auto* selfBound = *reinterpret_cast<const float* const*>(selfArch + 0x0C);
    const float* sm       = reinterpret_cast<const float*>(selfBytes + 0x10);
    const float  selfCx   = (sm[8] * selfBound[14] + sm[4] * selfBound[13] + sm[0] * selfBound[12]) + sm[12];
    const float  selfCy   = (sm[9] * selfBound[14] + sm[5] * selfBound[13] + sm[1] * selfBound[12]) + sm[13];
    const float  selfCz   = (sm[10] * selfBound[14] + sm[6] * selfBound[13] + sm[2] * selfBound[12]) + sm[14];

    const CVector relPos{ selfCx - otherCx, selfCy - otherCy, selfCz - otherCz };
    const CVector radii{ otherBound[2], otherBound[2], otherBound[2] };
    if (!TestBoundOverlap(&relPos, &radii)) {
        return false;
    }

    CVector norm{ relPos.x, relPos.y, relPos.z };
    Core::Hook::CallMethod<void>(0x004541F0, &norm);
    *reinterpret_cast<CVector*>(outHits + 0x20) = norm;
    *reinterpret_cast<float*>(outHits + 0x10)   = otherCx;
    *reinterpret_cast<float*>(outHits + 0x14)   = otherCy;
    *reinterpret_cast<float*>(outHits + 0x18)   = otherCz;
    *reinterpret_cast<uint16_t*>(outHits + 0x52) = 0;
    *outCount = 1;

    const int32_t classType = CallVTable<int32_t>(otherInst, 1);
    if (classType == 3 || static_cast<uint32_t>(classType - 13) <= 5u) {
        if (CallVTable<int32_t>(otherInst, 1) == 15) {
            auto* comp = Core::Hook::Call<uint8_t*>(
                0x00D0F75A,
                *reinterpret_cast<void* const*>(otherArch + 0x0C),
                0,
                reinterpret_cast<void*>(Core::Rebase(0x010C5460)),
                reinterpret_cast<void*>(Core::Rebase(0x010C54E0)),
                0);
            alignas(16) float compMat[16]{};
            Core::Hook::CallMethod<void>(0x00441ED0, compMat, *reinterpret_cast<uint8_t* const*>(comp + 0x84) + 576);
            Core::Hook::CallMethod<void>(0x00513430, compMat, otherBytes + 0x10);
            CVector d{ selfCx - compMat[12], selfCy - compMat[13], selfCz - compMat[14] };
            Core::Hook::CallMethod<void>(0x004541F0, &d);
            *reinterpret_cast<CVector*>(outHits + 0x20)  = d;
            *reinterpret_cast<float*>(outHits + 0x10)    = compMat[12];
            *reinterpret_cast<float*>(outHits + 0x14)    = compMat[13];
            *reinterpret_cast<float*>(outHits + 0x18)    = compMat[14];
            *reinterpret_cast<uint16_t*>(outHits + 0x52) = 9;
            *outCount = 1;
            return true;
        }

        const auto* fragData = Core::Hook::CallMethod<const uint8_t*>(0x0051DDD0, otherInst);
        auto*       comp     = Core::Hook::Call<uint8_t*>(
            0x00D0F75A,
            *reinterpret_cast<void* const*>(otherArch + 0x0C),
            0,
            reinterpret_cast<void*>(Core::Rebase(0x010C5460)),
            reinterpret_cast<void*>(Core::Rebase(0x010C54E0)),
            0);
        if (!comp) {
            return false;
        }

        *outCount = 0;
        const auto* bigVec = reinterpret_cast<const float*>(Core::Rebase(0x0108A380));
        float minDist = bigVec[0];
        int32_t bestIdx = 0;
        const uint8_t numChildren = *reinterpret_cast<const uint8_t*>(Core::Hook::CallMethod<const uint8_t*>(0x0051DDD0, otherInst) + 0x1F3);

        for (int32_t i = 0; i < numChildren; ++i) {
            if (*outCount >= maxHits) {
                break;
            }
            const auto* childBound = *reinterpret_cast<const float* const*>(*reinterpret_cast<const uint8_t* const*>(comp + 0x80) + i * 4);
            if (!childBound) {
                continue;
            }

            alignas(16) float childMat[16]{};
            Core::Hook::CallMethod<void>(0x00441ED0, childMat, *reinterpret_cast<const uint8_t* const*>(comp + 0x84) + i * 64);
            Core::Hook::CallMethod<void>(0x00513430, childMat, otherBytes + 0x10);

            const float cx = (childMat[8] * childBound[14] + childMat[4] * childBound[13] + childMat[0] * childBound[12]) + childMat[12];
            const float cy = (childMat[9] * childBound[14] + childMat[5] * childBound[13] + childMat[1] * childBound[12]) + childMat[13];
            const float cz = (childMat[10] * childBound[14] + childMat[6] * childBound[13] + childMat[2] * childBound[12]) + childMat[14];

            const CVector childRel{ cx - selfCx, cy - selfCy, cz - selfCz };
            const CVector childRad{ childBound[2], childBound[2], childBound[2] };
            if (TestBoundOverlap(&childRel, &childRad)) {
                CVector hitNorm{ selfCx - cx, selfCy - cy, selfCz - cz };
                Core::Hook::CallMethod<void>(0x004541F0, &hitNorm);

                uint8_t* dst = outHits + static_cast<std::size_t>(*outCount) * 96u;
                *reinterpret_cast<CVector*>(dst + 0x20)  = hitNorm;
                *reinterpret_cast<float*>(dst + 0x10)    = cx;
                *reinterpret_cast<float*>(dst + 0x14)    = cy;
                *reinterpret_cast<float*>(dst + 0x18)    = cz;
                *reinterpret_cast<uint16_t*>(dst + 0x52) = static_cast<uint16_t>(i);

                const float d = (cx - hitNorm.x * radii.x) * hitNorm.x
                              + (cy - hitNorm.y * radii.y) * hitNorm.y
                              + (cz - hitNorm.z * radii.z) * hitNorm.z;
                if (minDist > d) {
                    minDist = d;
                    bestIdx = *outCount;
                }
                ++(*outCount);
            }
        }

        if (*outCount > 0) {
            if (*reinterpret_cast<const float*>(fragData + 0x200) >= 0.0f
                || (fragData[0x1F3] != 0
                    && *reinterpret_cast<const float*>(
                           (*reinterpret_cast<const uint8_t* const*>(fragData + 0xD0))[*reinterpret_cast<const uint8_t*>(*reinterpret_cast<const uint8_t* const*>(fragData + 0xD4) + 12)]
                           + 0xD0) >= 0.0f)) {
                Core::Hook::CallMethod<void>(0x005EBD80, outHits, outHits + static_cast<std::size_t>(bestIdx) * 96u);
                *outCount = 1;
            }
        }
    }

    return *outCount > 0;
}

// 0x00961B50
bool phInstBehaviorExplosionGta::FindHitPointsDetailed(void* otherInst, uint8_t* outHits, int32_t* outCount, int32_t maxHits) {
    *outCount = 0;

    auto*       otherBytes = static_cast<uint8_t*>(otherInst);
    const auto* otherArch  = *reinterpret_cast<const uint8_t* const*>(otherBytes + 0x04);
    auto*       otherBound = *reinterpret_cast<float* const*>(otherArch + 0x0C);
    const float* om        = reinterpret_cast<const float*>(otherBytes + 0x10);
    const float  otherCx   = (om[8] * otherBound[14] + om[4] * otherBound[13] + om[0] * otherBound[12]) + om[12];
    const float  otherCy   = (om[9] * otherBound[14] + om[5] * otherBound[13] + om[1] * otherBound[12]) + om[13];
    const float  otherCz   = (om[10] * otherBound[14] + om[6] * otherBound[13] + om[2] * otherBound[12]) + om[14];

    const auto* selfBytes = static_cast<const uint8_t*>(m_pInst);
    const auto* selfArch  = *reinterpret_cast<const uint8_t* const*>(selfBytes + 0x04);
    const auto* selfBound = *reinterpret_cast<const float* const*>(selfArch + 0x0C);
    const float* sm       = reinterpret_cast<const float*>(selfBytes + 0x10);
    float        selfCx   = (sm[8] * selfBound[14] + sm[4] * selfBound[13] + sm[0] * selfBound[12]) + sm[12];
    float        selfCy   = (sm[9] * selfBound[14] + sm[5] * selfBound[13] + sm[1] * selfBound[12]) + sm[13];
    float        selfCz   = (sm[10] * selfBound[14] + sm[6] * selfBound[13] + sm[2] * selfBound[12]) + sm[14];

    const float dx = otherCx - sm[12];
    const float dy = otherCy - sm[13];
    const float dz = otherCz - sm[14];
    const CVector relLocal{
        sm[2] * dz + sm[1] * dy + sm[0] * dx,
        sm[6] * dz + sm[5] * dy + sm[4] * dx,
        sm[10] * dz + sm[9] * dy + sm[8] * dx
    };
    const CVector radii{ otherBound[2], otherBound[2], otherBound[2] };
    if (!TestBoundOverlap(&relLocal, &radii)) {
        return false;
    }

    const int32_t classType = CallVTable<int32_t>(otherInst, 1);
    void*         fragInst  = (classType == 3 || static_cast<uint32_t>(classType - 13) <= 5u) ? otherInst : nullptr;
    const uint8_t selfBoundType = *reinterpret_cast<const uint8_t*>(reinterpret_cast<const uint8_t*>(selfBound) + 0x04);

    alignas(16) uint8_t queryBuf[0xA00]{};
    alignas(16) uint8_t instBuf[0x4020]{};

    if (selfBoundType == 0) {
        const float rdx = selfCx - om[12];
        const float rdy = selfCy - om[13];
        const float rdz = selfCz - om[14];
        CVector localSelf{
            om[2] * rdz + om[1] * rdy + om[0] * rdx,
            om[6] * rdz + om[5] * rdy + om[4] * rdx,
            om[10] * rdz + om[9] * rdy + om[8] * rdx
        };

        if (*reinterpret_cast<const uint8_t*>(reinterpret_cast<const uint8_t*>(otherBound) + 0x04) != 10) {
            if (!CallVTable<bool>(otherBound, 31, &localSelf, m_fCurrentRadius, outHits)) {
                return false;
            }
            Core::Hook::CallMethod<void>(0x006880F0, outHits, otherBytes + 0x10);
        } else {
            Core::Hook::CallMethod<void>(0x006A7CC0, queryBuf, instBuf, 0x2000, &fragInst, 1);
            const float center[4] = { selfCx, selfCy, selfCz, 0.0f };
            Core::Hook::CallMethod<void>(0x006A7DE0, queryBuf, center, m_fCurrentRadius, outHits, 1);
            if (!CExplosionAux::ExecuteSphereShapeTest(queryBuf, nullptr, otherBound, otherInst)) {
                Core::Hook::CallMethod<void>(0x006A7440, queryBuf);
                return false;
            }
            Core::Hook::CallMethod<void>(0x006A7440, queryBuf);
        }

        *outCount = 1;
        if (!fragInst) {
            return true;
        }
        if (CallVTable<int32_t>(fragInst, 1) == 15) {
            auto* comp = Core::Hook::Call<uint8_t*>(
                0x00D0F75A,
                *reinterpret_cast<void* const*>(*reinterpret_cast<const uint8_t* const*>(static_cast<const uint8_t*>(fragInst) + 0x04) + 0x0C),
                0,
                reinterpret_cast<void*>(Core::Rebase(0x010C5460)),
                reinterpret_cast<void*>(Core::Rebase(0x010C54E0)),
                0);
            alignas(16) float compMat[16]{};
            Core::Hook::CallMethod<void>(0x00441ED0, compMat, *reinterpret_cast<uint8_t* const*>(comp + 0x84) + 576);
            Core::Hook::CallMethod<void>(0x00513430, compMat, static_cast<const uint8_t*>(fragInst) + 0x10);
            CVector d{ selfCx - compMat[12], selfCy - compMat[13], selfCz - compMat[14] };
            Core::Hook::CallMethod<void>(0x004541F0, &d);
            *reinterpret_cast<CVector*>(outHits + 0x20)  = d;
            *reinterpret_cast<float*>(outHits + 0x10)    = compMat[12];
            *reinterpret_cast<float*>(outHits + 0x14)    = compMat[13];
            *reinterpret_cast<float*>(outHits + 0x18)    = compMat[14];
            *reinterpret_cast<uint16_t*>(outHits + 0x52) = 9;
            *outCount = 1;
            return true;
        }
    } else if (selfBoundType == 1) {
        selfCx = sm[12];
        selfCy = sm[13];
        selfCz = sm[14];
        if (*reinterpret_cast<const uint8_t*>(reinterpret_cast<const uint8_t*>(selfBound) + 0x04) == 1) {
            selfCx -= (sm[4] * m_fCurrentRadius) * 0.5f;
            selfCy -= (sm[5] * m_fCurrentRadius) * 0.5f;
            selfCz -= (sm[6] * m_fCurrentRadius) * 0.5f;
        }

        const float capStart[4] = { selfCx, selfCy, selfCz, 0.0f };
        const float capEnd[4]   = {
            selfCx + (sm[4] * m_fCurrentRadius) * 2.0f,
            selfCy + (sm[5] * m_fCurrentRadius) * 2.0f,
            selfCz + (sm[6] * m_fCurrentRadius) * 2.0f,
            0.0f
        };

        CExplosionAux::InitSphereShapeTest(queryBuf, nullptr);
        void* shapeTest = Core::Hook::CallMethod<void*>(0x00988AC0, queryBuf);
        Core::Hook::CallMethod<void>(0x006E3D60, shapeTest, capStart, m_fDirectedWidth, outHits + static_cast<std::size_t>(*outCount) * 96u, maxHits);
        *outCount = CExplosionAux::ExecuteSphereShapeTest(queryBuf, nullptr, otherBound, otherInst);

        if (*outCount < maxHits) {
            alignas(16) uint8_t capsuleBuf[0xA00]{};
            const float seg[8] = {
                capStart[0], capStart[1], capStart[2], 0.0f,
                capEnd[0],   capEnd[1],   capEnd[2],   0.0f
            };
            CExplosionAux::InitCapsuleShapeTest(capsuleBuf, nullptr);
            void* capTest = Core::Hook::CallMethod<void*>(0x00988AC0, capsuleBuf);
            Core::Hook::CallMethod<void>(0x006E51C0, capTest, seg, m_fDirectedWidth, outHits, maxHits - *outCount);
            *outCount += CExplosionAux::ExecuteCapsuleShapeTest(capsuleBuf, nullptr, otherBound, otherInst);
            Core::Hook::CallMethod<void>(0x006A72E0, capsuleBuf);
        }

        if (*outCount <= 0) {
            Core::Hook::CallMethod<void>(0x006A7440, queryBuf);
            return false;
        }

        if (fragInst && CallVTable<int32_t>(fragInst, 1) == 15 && *outCount < maxHits) {
            bool hasComp9 = false;
            for (int32_t i = 0; i < *outCount; ++i) {
                if (*reinterpret_cast<const uint16_t*>(outHits + static_cast<std::size_t>(i) * 96u + 0x52) == 9) {
                    hasComp9 = true;
                    break;
                }
            }
            if (!hasComp9) {
                auto* comp = Core::Hook::Call<uint8_t*>(
                    0x00D0F75A,
                    *reinterpret_cast<void* const*>(*reinterpret_cast<const uint8_t* const*>(static_cast<const uint8_t*>(fragInst) + 0x04) + 0x0C),
                    0,
                    reinterpret_cast<void*>(Core::Rebase(0x010C5460)),
                    reinterpret_cast<void*>(Core::Rebase(0x010C54E0)),
                    0);
                alignas(16) float compMat[16]{};
                Core::Hook::CallMethod<void>(0x00441ED0, compMat, *reinterpret_cast<uint8_t* const*>(comp + 0x84) + 576);
                Core::Hook::CallMethod<void>(0x00513430, compMat, static_cast<const uint8_t*>(fragInst) + 0x10);
                CVector d{ selfCx - compMat[12], selfCy - compMat[13], selfCz - compMat[14] };
                Core::Hook::CallMethod<void>(0x004541F0, &d);
                const int32_t idx = (*outCount)++;
                uint8_t* dst = outHits + static_cast<std::size_t>(idx) * 96u;
                *reinterpret_cast<CVector*>(dst + 0x20)  = d;
                *reinterpret_cast<float*>(dst + 0x10)    = compMat[12];
                *reinterpret_cast<float*>(dst + 0x14)    = compMat[13];
                *reinterpret_cast<float*>(dst + 0x18)    = compMat[14];
                *reinterpret_cast<uint16_t*>(dst + 0x52) = 9;
            }
        }

        if (queryBuf[0x1AA] != 0) {
            Core::Hook::Call<void>(0x005B1C10, *reinterpret_cast<void**>(queryBuf + 0x124));
        }
        return true;
    }

    if (fragInst) {
        const auto* fragData = Core::Hook::CallMethod<const uint8_t*>(0x0051DDD0, fragInst);
        if (*reinterpret_cast<const float*>(fragData + 0x200) >= 0.0f) {
            return true;
        }
        if (Core::Hook::CallMethod<bool>(0x00517A60, fragInst, 0)) {
            return true;
        }
        const auto* fragArch = *reinterpret_cast<const uint8_t* const*>(static_cast<const uint8_t*>(fragInst) + 0x04);
        const auto* fragComp = *reinterpret_cast<const uint8_t* const*>(fragArch + 0x0C);
        if (!fragComp) {
            return true;
        }

        *outCount = 0;
        const uint8_t numChildren = *reinterpret_cast<const uint8_t*>(Core::Hook::CallMethod<const uint8_t*>(0x0051DDD0, fragInst) + 0x1F3);
        for (int32_t i = 0; i < numChildren && *outCount < 16; ++i) {
            bool allowChild = (i != 0);
            if (!allowChild) {
                const auto* fd = Core::Hook::CallMethod<const uint8_t*>(0x0051DDD0, fragInst);
                const auto* const* groups = fd ? *reinterpret_cast<const uint8_t* const* const*>(fd + 0xD4) : nullptr;
                const uint32_t rootGroupFlag = (groups && groups[0]) ? *reinterpret_cast<const uint32_t*>(groups[0] + 148) : 0u;
                allowChild = (rootGroupFlag != 0);
            }
            if (allowChild && !Core::Hook::CallMethod<bool>(0x00517AA0, fragInst, i)) {
                alignas(16) float childMat[16]{};
                Core::Hook::CallMethod<void>(0x00441ED0, childMat, *reinterpret_cast<const uint8_t* const*>(fragComp + 0x84) + i * 64);
                Core::Hook::CallMethod<void>(0x00513430, childMat, static_cast<const uint8_t*>(fragInst) + 0x10);
                CVector d{ selfCx - childMat[12], selfCy - childMat[13], selfCz - childMat[14] };
                Core::Hook::CallMethod<void>(0x004541F0, &d);
                uint8_t* dst = outHits + static_cast<std::size_t>(*outCount) * 96u;
                *reinterpret_cast<CVector*>(dst + 0x20)  = d;
                *reinterpret_cast<float*>(dst + 0x10)    = childMat[12];
                *reinterpret_cast<float*>(dst + 0x14)    = childMat[13];
                *reinterpret_cast<float*>(dst + 0x18)    = childMat[14];
                *reinterpret_cast<uint16_t*>(dst + 0x52) = static_cast<uint16_t>(i);
                ++(*outCount);
            }
        }
    }

    return *outCount > 0;
}

// 0x0095C6B0
void phInstBehaviorExplosionGta::ProcessHits(const CExplosionHitPair* hits, int32_t count) {
    int32_t firstNonExplodable = 0;
    const auto* phLevel = *reinterpret_cast<const uint8_t* const*>(Core::Rebase(0x018A87D8));
    const auto* globalLevel = Core::StaticRef<const uint8_t*>(0x01666880);
    const int32_t maxInst = *reinterpret_cast<const int32_t*>(globalLevel + 0x24);

    while (firstNonExplodable < count) {
        void* hitInst = hits[firstNonExplodable].m_pInst;
        const int32_t levelIdx = *reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(hitInst) + 0x08);
        if (levelIdx < maxInst) {
            const auto* entryTable = *reinterpret_cast<const uint8_t* const*>(phLevel + 0x70);
            if ((*reinterpret_cast<const uint32_t*>(entryTable + static_cast<std::size_t>(levelIdx) * 8 + 4) & 3u) != 2u) {
                break;
            }
            const auto* ent = Core::Hook::Call<const uint8_t*>(0x00A72220, hitInst);
            if (!ent) {
                break;
            }
            const int32_t modelIdx = *reinterpret_cast<const int16_t*>(ent + 0x2E);
            if (CExplosion::IsSpecialExplodableModel(modelIdx)) {
                break;
            }
        }
        ++firstNonExplodable;
    }

    const auto* selfBytes = static_cast<const uint8_t*>(m_pInst);
    float origX = *reinterpret_cast<const float*>(selfBytes + 0x40);
    float origY = *reinterpret_cast<const float*>(selfBytes + 0x44);
    float origZ = *reinterpret_cast<const float*>(selfBytes + 0x48);
    const auto* selfArch  = *reinterpret_cast<const uint8_t* const*>(selfBytes + 0x04);
    const auto* selfBound = *reinterpret_cast<const uint8_t* const*>(selfArch + 0x0C);
    if (selfBound[0x04] == 1) {
        origX -= (*reinterpret_cast<const float*>(selfBytes + 0x20) * m_fCurrentRadius) * 0.5f;
        origY -= (*reinterpret_cast<const float*>(selfBytes + 0x24) * m_fCurrentRadius) * 0.5f;
        origZ -= (*reinterpret_cast<const float*>(selfBytes + 0x28) * m_fCurrentRadius) * 0.5f;
    }

    const uint32_t defX = Core::StaticRef<uint32_t>(0x018A8C50);
    const uint32_t defY = Core::StaticRef<uint32_t>(0x018A8C54);
    const uint32_t defZ = Core::StaticRef<uint32_t>(0x018A8C58);

    alignas(16) uint8_t hitBuf[16 * 96]{};
    for (int32_t i = firstNonExplodable; i < count; ++i) {
        for (int32_t k = 0; k < 16; ++k) {
            auto* elem = reinterpret_cast<uint32_t*>(hitBuf + static_cast<std::size_t>(k) * 96u);
            elem[0] = 0;
            elem[4] = defX; elem[5] = defY; elem[6] = defZ;
            elem[8] = defX; elem[9] = defY; elem[10] = defZ;
            elem[12] = defX; elem[13] = defY; elem[14] = defZ;
            elem[16] = 0; elem[17] = 0; elem[18] = 0;
            *reinterpret_cast<uint16_t*>(hitBuf + static_cast<std::size_t>(k) * 96u + 0x4E) = 0xFFFFu;
            *reinterpret_cast<uint16_t*>(hitBuf + static_cast<std::size_t>(k) * 96u + 0x50) = 0;
            hitBuf[static_cast<std::size_t>(k) * 96u + 0x52] = 0;
            *reinterpret_cast<uint16_t*>(hitBuf + static_cast<std::size_t>(k) * 96u + 0x54) = 0;
        }

        void* hitInst = hits[i].m_pInst;
        if (*reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(hitInst) + 0x08) >= static_cast<uint16_t>(maxInst)) {
            continue;
        }

        auto*          ent     = Core::Hook::Call<uint8_t*>(0x00A72220, hitInst);
        const uint32_t entType = (*reinterpret_cast<const uint32_t*>(ent + 0x28) >> 6) & 0xFu;
        void*          pedPtr  = (entType > 1u && entType < 5u) ? ent : nullptr;
        const auto*    hitArch = *reinterpret_cast<const uint8_t* const*>(static_cast<const uint8_t*>(hitInst) + 0x04);
        const auto*    hitBound = *reinterpret_cast<const float* const*>(hitArch + 0x0C);
        const bool     isPed   = (entType == 3u);
        const int32_t  maxPts  = (selfBound[0x04] == 1 && !isPed) ? 1 : 16;

        int32_t numHits = 0;
        if (!CallVTable<bool>(this, 11, hitInst, hitBuf, &numHits, maxPts)) {
            continue;
        }

        if (*reinterpret_cast<const int32_t*>(Core::Rebase(0x010F8044)) >= 2) {
            const auto* explBytes = reinterpret_cast<const uint8_t*>(m_pExplosion);
            if (*reinterpret_cast<const void* const*>(explBytes + 0x48) == ent) {
                const int32_t et = *reinterpret_cast<const int32_t*>(explBytes + 0x40);
                if (et == 16 || et == 22) {
                    continue;
                }
            }
        }

        for (int32_t h = 0; h < numHits; ++h) {
            const uint8_t* hp = hitBuf + static_cast<std::size_t>(h) * 96u;
            float hitX = *reinterpret_cast<const float*>(hp + 0x10);
            float hitY = *reinterpret_cast<const float*>(hp + 0x14);
            float hitZ = *reinterpret_cast<const float*>(hp + 0x18);
            float nX   = *reinterpret_cast<const float*>(hp + 0x20);
            float nY   = *reinterpret_cast<const float*>(hp + 0x24);
            float nZ   = *reinterpret_cast<const float*>(hp + 0x28);
            const uint16_t compIdx = *reinterpret_cast<const uint16_t*>(hp + 0x52);

            const float ddx = hitZ - origZ;
            const float ddy = hitY - origY;
            const float ddz = hitX - origX;
            if (ddx * ddx + ddy * ddy + ddz * ddz > m_fCurrentRadius * m_fCurrentRadius) {
                continue;
            }

            if (h == 0 && firstNonExplodable > 0) {
                const float* defOff = reinterpret_cast<const float*>(Core::Rebase(0x0108A330));
                const float  rayStart[4] = { origX + defOff[0] * 0.5f, origY + defOff[1] * 0.5f, origZ + defOff[2] * 0.5f, 0.0f };
                const float  rayEnd[3]   = { hitX, hitY, hitZ };
                bool         blocked     = false;
                for (int32_t b = 0; b < firstNonExplodable && !blocked; ++b) {
                    void* bInst = hits[b].m_pInst;
                    if (*reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(bInst) + 0x08) < static_cast<uint16_t>(maxInst)) {
                        void*   bEnt = Core::Hook::Call<void*>(0x00A72220, bInst);
                        uint8_t isect[0x60]{};
                        if (Core::Hook::Call<bool>(0x009988F0, bEnt, rayStart, rayEnd, isect, 1, 1, 1)) {
                            void* hitBInst = *reinterpret_cast<void**>(isect);
                            void* causeEnt = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(m_pExplosion) + 0x4C);
                            blocked = (Core::Hook::Call<void*>(0x00A72220, hitBInst) != causeEnt);
                        }
                    }
                }
                if (blocked) {
                    break;
                }
            }

            const uint16_t hitLevelIdx = *reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(hitInst) + 0x08);
            void*          collider    = nullptr;
            if (hitLevelIdx < *reinterpret_cast<const uint16_t*>(phLevel + 0x26)) {
                const auto* entryTable = *reinterpret_cast<const uint8_t* const*>(phLevel + 0x70);
                if ((*reinterpret_cast<const uint8_t*>(entryTable + static_cast<std::size_t>(hitLevelIdx) * 8 + 4) & 3u) == 0u) {
                    const auto* simLevel = *reinterpret_cast<const uint8_t* const*>(Core::StaticRef<const uint8_t*>(0x01666884) + 0x04);
                    if (hitLevelIdx < *reinterpret_cast<const uint16_t*>(simLevel + 0x26)) {
                        const auto* simEntries = *reinterpret_cast<const uint8_t* const*>(simLevel + 0x70);
                        if ((*reinterpret_cast<const uint8_t*>(simEntries + static_cast<std::size_t>(hitLevelIdx) * 8 + 4) & 3u) == 0u) {
                            collider = (*reinterpret_cast<void* const* const*>(simLevel + 0x80))[hitLevelIdx];
                        }
                    }
                }
            }

            CVector velAtPoint{};
            if (collider) {
                CallVTable<void>(collider, 22, &hitX, &velAtPoint, 0);
            } else {
                CallVTable<void>(hitInst, 7, &hitX, &velAtPoint, 0);
            }

            const float rx = origX - hitX;
            const float ry = origY - hitY;
            const float rz = origZ - hitZ;
            float       dirX = 0.0f, dirY = 0.0f, dirZ = 0.0f;

            if (Core::Hook::CallMethod<int32_t>(0x00C748E0, m_pExplosion) == 1) {
                void* attachEnt = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(m_pExplosion) + 0x64);
                if (attachEnt && attachEnt == Core::Hook::Call<void*>(0x00A72220, hitInst)) {
                    dirX = *reinterpret_cast<const float*>(selfBytes + 0x20);
                    dirY = *reinterpret_cast<const float*>(selfBytes + 0x24);
                    dirZ = *reinterpret_cast<const float*>(selfBytes + 0x28);
                } else {
                    const float w = isPed ? ((compIdx == 9) ? 0.3f : 0.4f) : 1.0f;
                    const float oneMinusW = 1.0f - w;
                    const float bx = oneMinusW * rx - w * *reinterpret_cast<const float*>(selfBytes + 0x20);
                    const float by = oneMinusW * ry - w * *reinterpret_cast<const float*>(selfBytes + 0x24);
                    const float bz = oneMinusW * rz - w * *reinterpret_cast<const float*>(selfBytes + 0x28);
                    const float lenSq = bx * bx + by * by + bz * bz;
                    const float inv   = (lenSq != 0.0f) ? (1.0f / std::sqrt(lenSq)) : 0.0f;
                    dirX = bx * inv; dirY = by * inv; dirZ = bz * inv;
                    nX = dirX; nY = dirY; nZ = dirZ;
                }
            } else {
                const float lenSq = rx * rx + ry * ry + rz * rz;
                const float inv   = (lenSq != 0.0f) ? (1.0f / std::sqrt(lenSq)) : 0.0f;
                dirX = rx * inv; dirY = ry * inv; dirZ = rz * inv;
            }

            const float closingSpeed = (dirX * velAtPoint.x + dirY * velAtPoint.y + dirZ * velAtPoint.z) + m_fSpeed;
            if (closingSpeed <= 0.0f) {
                continue;
            }

            const float* im = reinterpret_cast<const float*>(static_cast<const uint8_t*>(hitInst) + 0x10);
            const float ax = std::fabs(im[0] * nX + im[4] * nY + im[8]  * nZ);
            const float ay = std::fabs(im[1] * nX + im[5] * nY + im[9]  * nZ);
            const float az = std::fabs(im[2] * nX + im[6] * nY + im[10] * nZ);
            const float ex = hitBound[4] - hitBound[8];
            const float ey = hitBound[5] - hitBound[9];
            const float ez = hitBound[6] - hitBound[10];

            float area = (hitBound[2] * hitBound[2]) * 6.2831855f;
            if (!isPed && ((hitBound[2] * hitBound[2]) * hitBound[2]) * 4.1887903f > (ez * ey) * ex) {
                area = (ax * ez * ey) + (ay * ez * ex) + (az * ey * ex);
            }

            const int32_t explType = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(m_pExplosion) + 0x40);
            float rawForce = ((GetExplosionFxTable()[explType].m_fForceFactor * area) * closingSpeed * closingSpeed) * 0.2f;
            if (Core::Hook::CallMethod<int32_t>(0x00C748E0, m_pExplosion) == 1 && compIdx == 9 && isPed) {
                rawForce *= 25.0f;
            }

            struct ImpulseData {
                void*    inst;
                uint32_t pad04[3];
                float    hitPos[3];
                uint32_t pad1C;
                float    dir[3];
                float    impulseMag;
                float    rawMag;
                int32_t  component;
            } impData{};
            impData.inst       = hitInst;
            impData.hitPos[0]  = hitX;
            impData.hitPos[1]  = hitY;
            impData.hitPos[2]  = hitZ;
            impData.dir[0]     = -nX;
            impData.dir[1]     = -nY;
            impData.dir[2]     = -nZ;
            impData.impulseMag = rawForce;
            impData.rawMag     = rawForce;
            impData.component  = compIdx;

            CallVTable<void>(this, 12, &impData, explType);
            if (impData.impulseMag <= 0.0f) {
                continue;
            }

            float impVec[3] = { impData.dir[0] * impData.impulseMag, impData.dir[1] * impData.impulseMag, impData.dir[2] * impData.impulseMag };
            bool  useHitInst = true;
            if ((*reinterpret_cast<const uint32_t*>(ent + 0x28) & 0x3C0u) == 0xC0u) {
                float pedForce = impData.impulseMag;
                if (Core::Hook::CallMethod<int32_t>(0x00C748E0, m_pExplosion) == 1) {
                    pedForce *= 10.0f;
                }
                void* explOwner = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(m_pExplosion) + 0x48);
                if (Core::Hook::Call<bool>(0x00C5ED00, ent, 2, explOwner, pedForce)) {
                    if (*reinterpret_cast<const int32_t*>(ent + 0x7C8) == 2) {
                        Core::Hook::CallMethod<void>(0x0089C390, ent, 5, 0);
                    }
                } else {
                    impData.inst = *reinterpret_cast<void* const*>(ent + 0x7C4);
                    useHitInst   = false;
                }
            }
            static_cast<void>(useHitInst);

            auto* targetInst = static_cast<uint8_t*>(impData.inst);
            if (*reinterpret_cast<const uint16_t*>(targetInst + 0x08) == 0xFFFFu) {
                continue;
            }

            if (pedPtr) {
                uint8_t tmpVel[16]{};
                const auto* pedVel = CallVTable<const float*>(pedPtr, 59, tmpVel);
                if ((pedVel[2] * -nZ + pedVel[1] * -nY + pedVel[0] * -nX) > 20.0f) {
                    CallVTable<void>(this, 13, &impData);
                    continue;
                }
            }

            void* ragdollInst = isPed ? *reinterpret_cast<void* const*>(ent + 0x7C0) : nullptr;
            void* phSim       = Core::StaticRef<void*>(0x01666884);
            if (!ragdollInst || targetInst != ragdollInst) {
                if (CallVTable<int32_t>(targetInst, 1) == 16 && *reinterpret_cast<const uint32_t*>(targetInst + 0x64) == 0) {
                    CallVTable<void>(targetInst, 42);
                }
                const float pos3[3] = { hitX, hitY, hitZ };
                Core::Hook::CallMethod<void>(0x00699BF0, phSim, static_cast<uint32_t>(*reinterpret_cast<const uint16_t*>(targetInst + 0x08)), impVec, pos3, static_cast<int32_t>(compIdx), 0, 500.0f);
            } else if (selfBound[0x04] == 1) {
                const float pos3[3] = { hitX, hitY, hitZ };
                Core::Hook::CallMethod<void>(0x00699BF0, phSim, static_cast<uint32_t>(*reinterpret_cast<const uint16_t*>(targetInst + 0x08)), impVec, pos3, static_cast<int32_t>(compIdx), 0, 500.0f);
            } else {
                const uint16_t ragIdx = *reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(ragdollInst) + 0x08);
                Core::Hook::CallMethod<void>(0x0069A5B0, phSim, static_cast<uint32_t>(ragIdx), 0, 0);
                const auto* simLevel = *reinterpret_cast<const uint8_t* const*>(static_cast<const uint8_t*>(phSim) + 0x04);
                if (ragIdx < *reinterpret_cast<const uint16_t*>(simLevel + 0x26)) {
                    const auto* simEntries = *reinterpret_cast<const uint8_t* const*>(simLevel + 0x70);
                    if ((*reinterpret_cast<const uint8_t*>(simEntries + static_cast<std::size_t>(ragIdx) * 8 + 4) & 3u) == 0u) {
                        auto* ragCollider = (*reinterpret_cast<uint8_t* const* const*>(simLevel + 0x80))[ragIdx];
                        if (ragCollider) {
                            Core::Hook::CallMethod<void>(0x006EEF20, *reinterpret_cast<void**>(ragCollider + 0x2A0), impVec, 0);
                            const int32_t bone = ((*reinterpret_cast<const uint32_t*>(ent + 0x4C) & 1u) != 0u) ? 13 : 17;
                            alignas(16) float boneMat[16]{};
                            const auto* ragArch  = *reinterpret_cast<const uint8_t* const*>(static_cast<const uint8_t*>(ragdollInst) + 0x04);
                            const auto* ragComp  = *reinterpret_cast<const uint8_t* const*>(ragArch + 0x0C);
                            Core::Hook::CallMethod<void>(0x00441ED0, boneMat, *reinterpret_cast<const uint8_t* const*>(ragComp + 0x84) + (bone << 6));
                            Core::Hook::CallMethod<void>(0x00513430, boneMat, static_cast<const uint8_t*>(ragdollInst) + 0x10);

                            const float bdx = boneMat[12] - origX;
                            const float bdy = boneMat[13] - origY;
                            const float bdz = boneMat[14] - origZ;
                            const float bLenSq = bdx * bdx + bdy * bdy + bdz * bdz;
                            const float bInv   = (bLenSq != 0.0f) ? (1.0f / std::sqrt(bLenSq)) : 0.0f;
                            const float impLen = std::sqrt(impVec[0] * impVec[0] + impVec[1] * impVec[1] + impVec[2] * impVec[2]);
                            const float scale  = Core::StaticRef<float>(Core::Hook::CallMethod<int32_t>(0x00C748E0, m_pExplosion) == 1 ? 0x00F2A8E0 : 0x00F2A8DC);
                            float       ragImp[3] = { (bdx * bInv) * impLen * scale, (bdy * bInv) * impLen * scale, (bdz * bInv) * impLen * scale };
                            const float ragPos[3] = { boneMat[12], boneMat[13], boneMat[14] };
                            Core::Hook::CallMethod<void>(0x00699BF0, phSim, static_cast<uint32_t>(*reinterpret_cast<const uint16_t*>(targetInst + 0x08)), ragImp, ragPos, bone, 0, 500.0f);
                        }
                    }
                }
            }

            CallVTable<void>(this, 13, &impData);
        }
    }
}

// 0x009600C0
int32_t phInstBehaviorExplosionGta::Update(float dt) {
    auto* expl = reinterpret_cast<uint8_t*>(m_pExplosion);
    if (*reinterpret_cast<const uint32_t*>(expl + 0x64) != 0) {
        const auto* attachPos = Core::Hook::CallMethod<const float*>(0x00C748C0, expl);
        if (attachPos[0] == 0.0f && attachPos[1] == 0.0f && attachPos[2] == 0.0f) {
            bool                  found      = false;
            int32_t&              pairCount  = GetExplosionEntityPairCount();
            CExplosionEntityPair* pairs      = GetExplosionEntityPairs();
            for (int32_t i = 0; i < pairCount; ++i) {
                if (pairs[i].m_pFirst == *reinterpret_cast<CEntity* const*>(expl + 0x64)) {
                    CEntity* second    = pairs[i].m_pSecond;
                    uint8_t  foundFlag = 1;
                    const auto* boneVec = Core::Hook::Call<const float*>(
                        0x00B1E560,
                        second,
                        *reinterpret_cast<const int32_t*>(expl + 0x68),
                        1,
                        &foundFlag);
                    if (foundFlag && boneVec && (boneVec[0] != 0.0f || boneVec[1] != 0.0f || boneVec[2] != 0.0f)) {
                        Core::Hook::CallMethod<void>(0x00C749D0, expl, second, boneVec);
                        if (pairs[i].m_pFirst) {
                            pairs[i].m_pFirst->CleanUpOldReference(&pairs[i].m_pFirst);
                        }
                        pairs[i].m_pFirst = nullptr;
                        if (pairs[i].m_pSecond) {
                            pairs[i].m_pSecond->CleanUpOldReference(&pairs[i].m_pSecond);
                        }
                        pairs[i].m_pSecond = nullptr;
                        found = true;
                    }
                }
            }
            if (!found) {
                return 0;
            }
        }
    }

    expl = reinterpret_cast<uint8_t*>(m_pExplosion);
    const auto* attachEnt = *reinterpret_cast<const uint8_t* const*>(expl + 0x64);
    if (attachEnt) {
        const auto* pfxSlot = *reinterpret_cast<const int32_t* const*>(attachEnt + 0x34);
        if (pfxSlot && *pfxSlot == 0) {
            return 0;
        }
    }

    const int32_t           explType = *reinterpret_cast<const int32_t*>(expl + 0x40);
    const CExplosionFxInfo& fx       = GetExplosionFxTable()[explType];
    const float             oldSpeed = m_fSpeed;
    m_fSpeed         = (fx.m_fDecayFactor * dt + 1.0f) * oldSpeed;
    m_fCurrentRadius = (m_fSpeed * dt) + m_fCurrentRadius;

    const float endRadius = fx.m_fEndRadius * *reinterpret_cast<const float*>(expl + 0x60);
    if (m_fDirectedLifetime <= 0.0f) {
        if (m_fCurrentRadius > endRadius) {
            return 0;
        }
    } else {
        m_fDirectedLifetime -= dt;
        if (m_fCurrentRadius < endRadius) {
            if (m_fDirectedLifetime <= 0.0f) {
                m_fDirectedLifetime = 0.001f;
            }
        } else {
            m_fCurrentRadius = endRadius - 0.001f;
            m_fSpeed         = oldSpeed;
        }
    }

    auto*       inst      = static_cast<uint8_t*>(m_pInst);
    auto*       archetype = *reinterpret_cast<uint8_t**>(inst + 0x04);
    auto*       bound     = *reinterpret_cast<uint8_t**>(archetype + 0x0C);
    const uint16_t levelIdx = *reinterpret_cast<const uint16_t*>(inst + 0x08);
    void* const phLevel   = Core::StaticRef<void*>(0x01666880);

    if (Core::Hook::CallMethod<int32_t>(0x00C748E0, expl) != 0) {
        const float oldRadius = *reinterpret_cast<const float*>(bound + 0x08);
        if (*reinterpret_cast<const uint32_t*>(expl + 0x64) == 0) {
            *reinterpret_cast<float*>(inst + 0x40) = *reinterpret_cast<const float*>(expl + 0x50) + (*reinterpret_cast<const float*>(expl + 0x70) * m_fCurrentRadius) * 0.5f;
            *reinterpret_cast<float*>(inst + 0x44) = *reinterpret_cast<const float*>(expl + 0x54) + (*reinterpret_cast<const float*>(expl + 0x74) * m_fCurrentRadius) * 0.5f;
            *reinterpret_cast<float*>(inst + 0x48) = *reinterpret_cast<const float*>(expl + 0x58) + (*reinterpret_cast<const float*>(expl + 0x78) * m_fCurrentRadius) * 0.5f;
        } else {
            alignas(16) uint8_t mat[0x40]{};
            Core::Hook::CallMethod<void>(0x00441ED0, mat, expl);
            const void* attachPos = Core::Hook::CallMethod<const void*>(0x00C748C0, expl);
            Core::Hook::CallMethod<void>(0x00513430, mat, attachPos);

            auto* m = reinterpret_cast<float*>(mat);
            const float halfR = m_fCurrentRadius * 0.5f;
            m[12] += m[8]  * halfR;
            m[13] += m[9]  * halfR;
            m[14] += m[10] * halfR;

            const double angle = *reinterpret_cast<const double*>(Core::Rebase(0x00D582A8));
            const float  c     = static_cast<float>(std::cos(angle));
            const float  s     = static_cast<float>(std::sin(angle));

            const float r0 = m[4] * c + m[8]  * s;
            const float r1 = m[5] * c + m[9]  * s;
            const float r2 = m[6] * c + m[10] * s;
            m[8]  = m[8]  * c - m[4] * s;
            m[9]  = m[9]  * c - m[5] * s;
            m[10] = m[10] * c - m[6] * s;
            m[4]  = r0;
            m[5]  = r1;
            m[6]  = r2;
            *reinterpret_cast<int32_t*>(mat + 0x3C) = *reinterpret_cast<const int32_t*>(mat + 0x1C);
            Core::Hook::CallMethod<void>(0x005171A0, inst, mat);
        }

        Core::Hook::CallMethod<void>(0x0068E2A0, bound, m_fDirectedWidth, m_fCurrentRadius);
        if (oldRadius != (m_fCurrentRadius * 0.5f + m_fDirectedWidth)) {
            return Core::Hook::CallMethod<int32_t>(0x006A4470, phLevel, static_cast<uint32_t>(levelIdx), oldRadius, 0);
        }
        return Core::Hook::CallMethod<int32_t>(0x006A3960, phLevel, static_cast<uint32_t>(levelIdx), 0);
    }

    const float oldRadius = *reinterpret_cast<const float*>(bound + 0x08);
    Core::Hook::CallMethod<void>(0x006D49B0, bound, m_fCurrentRadius);
    const bool radiusChanged = (oldRadius != m_fCurrentRadius);

    alignas(16) uint8_t sphereSearch[0x40]{};
    const float* explOrigin = reinterpret_cast<const float*>(expl + 0x50);
    Core::Hook::CallMethod<void>(0x009E9090, sphereSearch, 2, 0, explOrigin, m_fCurrentRadius);
    while (void* obj = Core::Hook::CallMethod<void*>(0x009E9340, sphereSearch)) {
        void* objInst = Core::Hook::CallMethod<void*>(0x00BC6020, obj);
        if (objInst && CallVTable<int32_t>(objInst, 1) != 4) {
            const auto* objMat = *reinterpret_cast<const float* const*>(static_cast<const uint8_t*>(obj) + 0x20);
            float       dx     = objMat[12] - explOrigin[0];
            float       dy     = objMat[13] - explOrigin[1];
            const float invLen = Core::Hook::Call<float>(0x005BB1F0, dx * dx + dy * dy);
            float       dir[3] = { dx * invLen, dy * invLen, 0.0f };
            void* const taskPool = Core::StaticRef<void*>(0x01706E8C);
            void*       taskSlot = Core::Hook::CallMethod<void*>(0x0096D520, taskPool);
            void*       task     = taskSlot ? Core::Hook::CallMethod<void*>(0x00C77CB0, taskSlot, dir, 103) : nullptr;
            Core::Hook::CallMethod<void>(0x00BC5F50, obj, task, 1);
        }
    }

    if (*reinterpret_cast<const int32_t*>(Core::Rebase(0x010F8044)) == 2
        && *reinterpret_cast<const uint32_t*>(expl + 0x64) != 0) {
        alignas(16) uint8_t mat[0x40]{};
        Core::Hook::CallMethod<void>(0x00441ED0, mat, expl);
        const void* attachPos = Core::Hook::CallMethod<const void*>(0x00C748C0, expl);
        Core::Hook::CallMethod<void>(0x00513430, mat, attachPos);
        Core::Hook::CallMethod<void>(0x005171A0, inst, mat);
    }

    if (radiusChanged) {
        return Core::Hook::CallMethod<int32_t>(0x006A4470, phLevel, static_cast<uint32_t>(levelIdx), oldRadius, 0);
    }
    return Core::Hook::CallMethod<int32_t>(0x006A3960, phLevel, static_cast<uint32_t>(levelIdx), 0);
}

// ============================================================================
// CExplosion
// ============================================================================

// 0x0095C1E0
bool __cdecl CExplosion::IsSpecialExplodableModel(int32_t modelIndex) {
    if (modelIndex == -1) {
        return false;
    }

    return modelIndex == *reinterpret_cast<const int32_t*>(Core::Rebase(0x01230AFC))
        || modelIndex == *reinterpret_cast<const int32_t*>(Core::Rebase(0x0123079C))
        || modelIndex == *reinterpret_cast<const int32_t*>(Core::Rebase(0x01230838))
        || modelIndex == *reinterpret_cast<const int32_t*>(Core::Rebase(0x01230940))
        || modelIndex == *reinterpret_cast<const int32_t*>(Core::Rebase(0x01230268))
        || modelIndex == *reinterpret_cast<const int32_t*>(Core::Rebase(0x01230658));
}

// 0x0095C230
bool __cdecl CExplosion::IsInstSpecialExplodable(void* inst) {
    const uint16_t levelIdx   = *reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(inst) + 0x08);
    const auto*    phLevel    = *reinterpret_cast<const uint8_t* const*>(Core::Rebase(0x018A87D8));
    const auto*    entryTable = *reinterpret_cast<const uint8_t* const*>(phLevel + 0x70);
    const uint32_t flags      = *reinterpret_cast<const uint32_t*>(entryTable + static_cast<std::size_t>(levelIdx) * 8 + 4);

    if ((flags & 3u) != 2u) {
        return false;
    }

    const auto* entity = Core::Hook::Call<const uint8_t*>(0x00A72220, inst);
    if (!entity) {
        return false;
    }

    const int32_t modelIndex = *reinterpret_cast<const int16_t*>(entity + 0x2E);
    return !IsSpecialExplodableModel(modelIndex);
}

// 0x0095C4B0
void __cdecl CExplosion::RegisterExplosionPair(CEntity* entity1, CEntity* entity2) {
    int32_t& pairCount = GetExplosionEntityPairCount();
    if (pairCount >= MAX_ENTITY_PAIRS) {
        return;
    }

    CExplosionEntityPair* pairs = GetExplosionEntityPairs();
    pairs[pairCount].m_pFirst = entity1;
    entity1->RegisterReference(&pairs[pairCount].m_pFirst);

    const int32_t currentIdx = pairCount;
    pairs[currentIdx].m_pSecond = entity2;
    entity2->RegisterReference(&pairs[currentIdx].m_pSecond);

    ++pairCount;
}

// 0x0095C4F0
bool __cdecl CExplosion::TestForExplosionInArea(int32_t type, const CVector* minPos, const CVector* maxPos) {
    CExplosion** explosions = GetActiveExplosions();

    for (int32_t i = 0; i < MAX_ACTIVE_EXPLOSIONS; ++i) {
        const CExplosion* expl = explosions[i];
        if (!expl) {
            continue;
        }
        if (expl->m_nType != type && type != -1) {
            continue;
        }

        const float x = expl->m_vecPos.x;
        const float y = expl->m_vecPos.y;
        const float z = expl->m_vecPos.z;

        if (x >= minPos->x && maxPos->x >= x
            && y >= minPos->y && maxPos->y >= y
            && z >= minPos->z && maxPos->z >= z) {
            return true;
        }
    }

    return false;
}


// 0x0095C580
bool __cdecl CExplosion::TestForExplosionInSphere(int32_t type, const CVector* pos, float radius) {
    const float  radiusSq   = radius * radius;
    CExplosion** explosions = GetActiveExplosions();

    for (int32_t i = 0; i < MAX_ACTIVE_EXPLOSIONS; ++i) {
        const CExplosion* expl = explosions[i];
        if (!expl) {
            continue;
        }
        if (expl->m_nType != type && type != -1) {
            continue;
        }

        const float dy     = expl->m_vecPos.y - pos->y;
        const float dz     = expl->m_vecPos.z - pos->z;
        const float dx     = expl->m_vecPos.x - pos->x;
        const float distSq = (dy * dy) + (dz * dz) + (dx * dx);

        if (radiusSq > distSq) {
            return true;
        }
    }

    return false;
}


// 0x0095C610
bool __cdecl CExplosion::IsDirected(int32_t type) {
    const CExplosionFxInfo* fxTable = GetExplosionFxTable();
    return fxTable[type].m_fDirectedWidth > 0.0f;
}

// 0x0095C640
uint32_t __cdecl CExplosion::GetEntityNetObjectId(const CEntity* entity) {
    if (!entity) {
        return 0;
    }

    void* netObj = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(entity) + 0x6C);
    if (!netObj) {
        return 0;
    }

    return static_cast<uint32_t>(Core::Hook::CallMethod<uint16_t>(0x0049F370, netObj));
}

// 0x0095F590
void __cdecl CExplosion::LoadAllExplosionFxFiles() {
    auto* dataFileMgr = *reinterpret_cast<uint8_t**>(Core::Rebase(0x019AB8E0));

    DataFileIter iter{};
    iter.m_nFileType = 21;
    iter.m_nIndex    = static_cast<int32_t>(*reinterpret_cast<const uint16_t*>(dataFileMgr + 0x04));

    auto* entry = Core::Hook::CallMethod<DataFileIter*>(0x004052A0, dataFileMgr, &iter);
    while (entry->m_nIndex != -1) {
        Core::Hook::Call<void>(0x0095DBB0, entry->m_szPath);
        dataFileMgr = *reinterpret_cast<uint8_t**>(Core::Rebase(0x019AB8E0));
        entry       = Core::Hook::CallMethod<DataFileIter*>(0x004052A0, dataFileMgr, entry);
    }
}

// 0x0095FB90
void* __cdecl CExplosion::CreateExplosionObject(
    void*          ownerEntity,
    void*          causeEntity,
    int32_t        explosionType,
    float          sizeScale,
    const CVector* pos,
    uint8_t        makeSound,
    uint8_t        noFx,
    const CVector* dir,
    void*          attachEntity,
    int32_t        attachBone) {
    void* explPool = *reinterpret_cast<void**>(Core::Rebase(0x01706E78));
    if (Core::Hook::CallMethod<int32_t>(0x0089E690, explPool) == 0) {
        return nullptr;
    }

    void* slot = Core::Hook::CallMethod<void*>(0x0096D520, explPool);
    if (!slot) {
        return nullptr;
    }

    return Core::Hook::CallMethod<void*>(
        0x00C759B0,
        slot,
        explosionType,
        causeEntity,
        pos,
        ownerEntity,
        sizeScale,
        dir,
        attachEntity,
        attachBone,
        makeSound != 0,
        noFx != 0);
}

// 0x00961520
bool __cdecl CExplosion::RemoveExplosionsInArea(int32_t type, const CVector* pos, float radius) {
    bool         removed    = false;
    CExplosion** explosions = GetActiveExplosions();

    for (int32_t i = 0; i < MAX_ACTIVE_EXPLOSIONS; ++i) {
        const CExplosion* expl = explosions[i];
        if (!expl) {
            continue;
        }
        if (expl->m_nType != type && type != -1) {
            continue;
        }

        const float dz     = expl->m_vecPos.z - pos->z;
        const float dy     = expl->m_vecPos.y - pos->y;
        const float dx     = expl->m_vecPos.x - pos->x;
        const float distSq = (dz * dz) + (dy * dy) + (dx * dx);

        if ((radius * radius) > distSq) {
            Core::Hook::Call<void>(0x00961470, i);
            removed = true;
        }
    }

    return removed;
}

// 0x009618C0
void __cdecl CExplosion::RemoveAllExplosions() {
    CExplosion** explosions = GetActiveExplosions();

    for (int32_t i = 0; i < MAX_ACTIVE_EXPLOSIONS; ++i) {
        if (explosions[i]) {
            Core::Hook::Call<void>(0x00961470, i);
        }
    }
}

// 0x0095F610
bool __cdecl CExplosion::ActivateExplosionSlot(int32_t slotIdx) {
    void*    bldgPool = Core::StaticRef<void*>(0x0168FED0);
    void*    bldgSlot = Core::Hook::CallMethod<void*>(0x0096D520, bldgPool);
    CEntity* building = bldgSlot ? Core::Hook::CallMethod<CEntity*>(0x00B1B3E0, bldgSlot) : nullptr;

    void** instArr = reinterpret_cast<void**>(Core::Rebase(0x015C1268));
    void*  inst    = instArr[slotIdx];
    Core::Hook::CallMethod<void>(0x009E6FA0, building, inst, 0);

    void* phSim = Core::StaticRef<void*>(0x01666884);
    Core::Hook::CallMethod<void>(0x0069A240, phSim, inst, 0);

    auto*       phLevel    = *reinterpret_cast<uint8_t**>(Core::Rebase(0x01666880));
    uint8_t*    instStates = *reinterpret_cast<uint8_t**>(phLevel + 0x34);
    const auto  levelIdx   = *reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(inst) + 0x08);
    instStates[levelIdx] |= 0x08u;
    instStates[levelIdx] |= 0x10u;

    auto* behaviors = *reinterpret_cast<uint8_t**>(Core::Rebase(0x015C1730));
    void* behavior  = behaviors + static_cast<std::ptrdiff_t>(slotIdx) * 0x1C;
    if (!Core::Hook::CallMethod<bool>(0x006982B0, phSim, behavior)) {
        const uint16_t curLevelIdx = *reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(inst) + 0x08);
        Core::Hook::CallMethod<void>(0x0069A470, phSim, static_cast<uint32_t>(curLevelIdx), 0);
    }

    auto* damageLists = reinterpret_cast<CExplosionDamageList*>(Core::Rebase(0x015C1738));
    const auto* explPos = reinterpret_cast<const CVector*>(static_cast<const uint8_t*>(inst) + 0x40);
    damageLists[slotIdx].CollectNearbyObjects(reinterpret_cast<int32_t>(GetActiveExplosions()[slotIdx]), explPos);
    return true;
}

// 0x00961470
void __cdecl CExplosion::RemoveExplosionSlot(int32_t slotIdx) {
    auto*       timers  = reinterpret_cast<int32_t*>(Core::Rebase(0x015C12E8));
    void**      instArr = reinterpret_cast<void**>(Core::Rebase(0x015C1268));
    void* const inst    = instArr[slotIdx];

    if (timers[slotIdx] == 0) {
        auto* entity = Core::Hook::Call<uint8_t*>(0x00A72220, inst);
        *reinterpret_cast<uint32_t*>(entity + 0x38) = 0;
        CallVTable<void>(entity, 0, 1);
        *reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(inst) + 0x0C) = 0;

        auto* behaviors = *reinterpret_cast<uint8_t**>(Core::Rebase(0x015C1730));
        void* behavior  = behaviors + static_cast<std::ptrdiff_t>(slotIdx) * 0x1C;
        void* phSim     = Core::StaticRef<void*>(0x01666884);
        Core::Hook::CallMethod<void>(0x006982E0, phSim, behavior);

        const uint16_t levelIdx = *reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(inst) + 0x08);
        Core::Hook::CallMethod<void>(0x0069A470, phSim, static_cast<uint32_t>(levelIdx), 0);
    }

    CExplosion** explosions = GetActiveExplosions();
    CExplosion*  expl       = explosions[slotIdx];
    if (expl) {
        Core::Hook::CallMethod<void>(0x00C74830, expl);
        void* explPool = Core::StaticRef<void*>(0x01706E78);
        Core::Hook::CallMethod<void>(0x00C79660, explPool, expl);
    }
    explosions[slotIdx] = nullptr;

    auto* damageLists = reinterpret_cast<CExplosionDamageList*>(Core::Rebase(0x015C1738));
    damageLists[slotIdx].Clear();
}

// 0x0095DFA0
void __cdecl CExplosion::ModifyImpulseForce(float* impulseData, int32_t explosionType) {
    void* inst   = *reinterpret_cast<void**>(impulseData);
    void* entity = Core::Hook::Call<void*>(0x00A72220, inst);
    if (!entity) {
        return;
    }

    auto* phys = Core::Hook::Call<uint8_t*>(
        0x00D0F75A,
        entity,
        0,
        reinterpret_cast<void*>(Core::Rebase(0x0108F4EC)),
        reinterpret_cast<void*>(Core::Rebase(0x0108F524)),
        0);
    if (!phys) {
        return;
    }

    const uint32_t entType = (*reinterpret_cast<const uint32_t*>(phys + 0x28) >> 6) & 0xFu;
    if (entType == 3u && CallVTable<int32_t>(inst, 1) == 15) {
        const CExplosionFxInfo* fxTable = GetExplosionFxTable();
        impulseData[12] *= fxTable[explosionType].m_fRagdollForceModifier;

        if (*reinterpret_cast<const int32_t*>(Core::Rebase(0x010F8044)) == 2
            && Core::Hook::Call<bool>(0x00462F90)
            && explosionType == 16) {
            impulseData[12] *= *reinterpret_cast<const float*>(Core::Rebase(0x00D82338));
        }

        void*       arch     = *reinterpret_cast<void**>(static_cast<uint8_t*>(inst) + 0x04);
        const float maxForce = CallVTable<float>(arch, 9) * *reinterpret_cast<const float*>(Core::Rebase(0x00F2A8EC));
        if (impulseData[12] > maxForce) {
            impulseData[12] = maxForce;
        }

        if (impulseData[10] > 0.0f) {
            float up = impulseData[10] + *reinterpret_cast<const float*>(Core::Rebase(0x00D796E4));
            const float cap = *reinterpret_cast<const float*>(Core::Rebase(0x00D50398));
            if (up > cap) {
                up = cap;
            }
            impulseData[10] = up;
        }
        return;
    }

    if (entType == 3u && CallVTable<int32_t>(inst, 1) == 8) {
        impulseData[12] = 0.0f;
        return;
    }

    void*       arch     = *reinterpret_cast<void**>(static_cast<uint8_t*>(inst) + 0x04);
    const float maxForce = CallVTable<float>(arch, 9) * *reinterpret_cast<const float*>(Core::Rebase(0x00F2A8E8));
    if (impulseData[12] > maxForce) {
        impulseData[12] = maxForce;
    }
}

// 0x0095DBB0
void __cdecl CExplosion::LoadExplosionFxFile(const char* path) {
    void* f = Core::Hook::Call<void*>(0x007B2740, path, "r"); // CFileMgr::OpenFile
    if (f) {
        Core::Hook::Call<void>(0x007B29E0, f); // CFileMgr::CloseFile
    }
    void* file = Core::Hook::Call<void*>(0x007B2740, path, "r");
    if (!file) {
        return;
    }

    uint32_t tokenizer[137]{};
    tokenizer[0]   = static_cast<uint32_t>(Core::Rebase(0x00D7049C));
    tokenizer[136] = 0;
    Core::Hook::CallMethod<void>(0x005C6F80, tokenizer, "explosionFx", file);

    int32_t tableActive = -1;
    *reinterpret_cast<float*>(Core::Rebase(0x015C172C)) = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);

    char tok[128]{};
    for (;;) {
        for (;;) {
            Core::Hook::CallMethod<void>(0x005C7120, tokenizer, tok, 128);
            if (tok[0] == '#') {
                Core::Hook::CallMethod<void>(0x005C7630, tokenizer);
                continue;
            }
            if (std::strcmp(tok, "EXPLOSIONFX_TABLE_START") == 0) {
                tableActive = 0;
                continue;
            }
            break;
        }

        if (std::strcmp(tok, "EXPLOSIONFX_TABLE_END") == 0) {
            break;
        }

        if (tableActive == 0) {
            const int32_t idx = Core::Hook::Call<int32_t>(0x009250D0, tok);
            if (idx < 25) {
                CExplosionFxInfo& info = GetExplosionFxTable()[idx];
                info.m_fDamageAtCentre        = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);
                info.m_fDamageAtEdge          = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);
                info.m_fNetworkPlayerModifier = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);
                info.m_fNetworkPedModifier    = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);
                float endR                    = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);
                if (endR > 15.0f) {
                    endR = 15.0f;
                }
                info.m_fEndRadius            = endR;
                info.m_fInitSpeed            = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);
                info.m_fDecayFactor          = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);
                info.m_fForceFactor          = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);
                info.m_fRagdollForceModifier = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);
                info.m_fDirectedWidth        = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);
                info.m_fDirectedLifetime     = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);

                Core::Hook::CallMethod<void>(0x005C7120, tokenizer, tok, 128);
                info.m_nVfxTagHash = (std::strcmp(tok, "-") != 0) ? Core::Hook::Call<uint32_t>(0x007BDBF0, tok) : 0u;

                Core::Hook::CallMethod<void>(0x005C7120, tokenizer, tok, 128);
                info.m_nVfxTagAirHash = (std::strcmp(tok, "-") != 0) ? Core::Hook::Call<uint32_t>(0x007BDBF0, tok) : 0u;

                info.m_fVfxScale     = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);
                info.m_nFireType     = Core::Hook::CallMethod<int32_t>(0x005C7750, tokenizer, 1);
                info.m_nNumFires     = Core::Hook::CallMethod<int32_t>(0x005C7750, tokenizer, 1);
                info.m_fFireRadius   = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);
                info.m_fFireBurnTime = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);
                info.m_fCamShake     = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);

                Core::Hook::CallMethod<void>(0x005C7120, tokenizer, tok, 128);
                info.m_nWeaponType   = Core::Hook::Call<int32_t>(0x009257E0, tok, 0);
                info.m_bDirectedFlag = Core::Hook::CallMethod<int32_t>(0x005C7750, tokenizer, 1) > 0 ? 1 : 0;
                info.m_fLightR       = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);
                info.m_fLightG       = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);
                info.m_fLightB       = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);
                info.m_fLightRange   = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);
                info.m_fLightIntensity = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);
                info.m_fLightDuration  = Core::Hook::CallMethod<float>(0x005C77A0, tokenizer, 1);
                info.m_nFlags        = Core::Hook::CallMethod<int32_t>(0x005C7750, tokenizer, 1);
                if (info.m_fDirectedWidth == 0.0f) {
                    info.m_bDirectedFlag = 0;
                }
            }
        }
    }

    Core::Hook::Call<void>(0x007B29E0, file);
}

// 0x0095E100
void __cdecl CExplosion::ApplyDamageToEntity(
    void*        hitInst,
    float        impulseMag,
    float        /*a3*/,
    float        radius,
    const float* dir,
    const void*  hitPos,
    void*        ownerEntity,
    void*        causeEntity,
    const float* explosionPos,
    CExplosion*  explosion,
    int32_t      component) {
    if (!hitInst) {
        return;
    }

    auto* entity = Core::Hook::Call<uint8_t*>(0x00A72220, hitInst);
    if (!entity) {
        return;
    }

    const uint32_t flags2      = *reinterpret_cast<const uint32_t*>(entity + 0x28);
    const bool     isRagdoll5  = (flags2 & 0x3C0u) == 0xC0u && *reinterpret_cast<const int32_t*>(entity + 0x7C8) == 5;

    const auto* explBytes  = reinterpret_cast<const uint8_t*>(explosion);
    int32_t     weaponType = 51;
    int32_t     damageCat  = 3;
    if (explosion) {
        weaponType = GetExplosionFxTable()[*reinterpret_cast<const int32_t*>(explBytes + 0x44)].m_nWeaponType;
        if (weaponType < 47) {
            const auto* wInfo = Core::Hook::Call<const uint8_t*>(0x00924E80, weaponType);
            damageCat = *reinterpret_cast<const int32_t*>(wInfo + 0x0C);
        }
    }

    const auto* netObj = *reinterpret_cast<const uint8_t* const*>(entity + 0x6C);
    if (netObj && netObj[0x0E] != 0) {
        if (ownerEntity == Core::Hook::Call<void*>(0x00817F20, 0)) {
            entity[0x1EC] = static_cast<uint8_t>(weaponType);
            Core::Hook::CallMethod<void>(0x00A47990, entity, ownerEntity);
            *reinterpret_cast<uint32_t*>(entity + 0x1E8) = Core::StaticRef<uint32_t>(0x011DDE74);
        }
        return;
    }

    const bool unkFlagA40 = Core::Hook::CallMethod<bool>(0x00C74A40, explosion, entity);
    const bool unkFlagA00 = Core::Hook::CallMethod<bool>(0x00C74A00, explosion, entity);
    if ((unkFlagA40 || !unkFlagA00) && !isRagdoll5) {
        return;
    }

    const int32_t explType = *reinterpret_cast<const int32_t*>(explBytes + 0x40);
    const CExplosionFxInfo& fx = GetExplosionFxTable()[explType];
    float ratio = radius / fx.m_fEndRadius;
    if (ratio > 1.0f) {
        ratio = 1.0f;
    }
    float damage = (fx.m_fDamageAtCentre - fx.m_fDamageAtEdge) * (1.0f - ratio) + fx.m_fDamageAtEdge;

    const auto*  mat    = *reinterpret_cast<const float* const*>(entity + 0x20);
    const float* entPos = mat ? (mat + 12) : reinterpret_cast<const float*>(entity + 0x10);
    const float  dx     = *reinterpret_cast<const float*>(explBytes + 0x50) - entPos[0];
    const float  dy     = *reinterpret_cast<const float*>(explBytes + 0x54) - entPos[1];
    const float  dz     = *reinterpret_cast<const float*>(explBytes + 0x58) - entPos[2];
    const float  distSq = dx * dx + dy * dy + dz * dz;

    const uint32_t entType = (flags2 >> 6) & 0xFu;
    switch (entType) {
    case 2: {
        const float vehDmg = damage * 3.0f;
        if ((!causeEntity || (*reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(causeEntity) + 0x28) & 0x3C0u) != 0x80u)
            && distSq < 25.0f
            && vehDmg > 600.0f
            && Core::Hook::CallMethod<int32_t>(0x00C74930, explosion) != 4
            && Core::Hook::CallMethod<bool>(0x00A4ACB0, entity, ownerEntity, weaponType, 1)
            && (entity[0xF71] & 0x10u) != 0) {
            CallVTable<void>(entity, 96, ownerEntity, 0, 0, 0, weaponType);
            Core::Hook::CallMethod<void>(0x00ACD3F0, reinterpret_cast<uint8_t*>(explosion) + 0x108, 4, mat + 12, entity, 0, 0);
        }

        alignas(16) float negDir[4] = { -dir[0], -dir[1], -dir[2], 0.0f };
        Core::Hook::CallMethod<float>(
            0x008B2FA0,
            entity + 0x1120,
            ownerEntity,
            damageCat,
            weaponType,
            vehDmg,
            explosionPos,
            negDir,
            dir,
            component,
            0,
            -1,
            0);

        alignas(16) float imp[4] = { dir[0] * impulseMag, dir[1] * impulseMag, dir[2] * impulseMag, 0.0f };
        Core::Hook::CallMethod<void>(0x008AFF80, entity + 0x1130, imp, hitPos, ownerEntity);
        break;
    }
    case 3: {
        if (*reinterpret_cast<const int32_t*>(Core::Rebase(0x010F8044)) == 2
            && Core::Hook::CallMethod<bool>(0x00454450, entity)
            && Core::Hook::Call<bool>(0x00803E00)
            && !Core::Hook::Call<bool>(0x00462F90)) {
            const float px = mat[12] - 1783.9399f;
            const float py = mat[13] - (-718.78998f);
            const float pz = mat[14] - 521.72998f;
            if (px * px + py * py + pz * pz < 56.25f) {
                damage *= 50.0f;
            }
        }

        if (Core::Hook::CallMethod<int32_t>(0x00C74930, explosion) == 4) {
            const float upVec[4] = { 0.0f, 0.0f, 1.0f, 0.0f };
            void* const skel     = Core::StaticRef<void*>(0x018A87B8);
            const int32_t boneId = CallVTable<int32_t>(skel, 4, "BUTTOCKS");
            const int32_t boneIdx = CallVTable<int32_t>(skel, 8, boneId);
            Core::Hook::CallMethod<void>(
                0x00A2A640,
                reinterpret_cast<void*>(Core::Rebase(0x0164B030)),
                entity,
                explosionPos,
                upVec,
                boneIdx,
                ownerEntity,
                0,
                0,
                5,
                0.0f,
                0.0f,
                0);

            uint32_t evt[16]{};
            Core::Hook::CallMethod<void>(0x00916490, evt);
            evt[0] = static_cast<uint32_t>(Core::Rebase(0x00D79664));
            auto* intel = *reinterpret_cast<uint8_t**>(entity + 0x224);
            Core::Hook::CallMethod<void>(0x00AA80D0, intel + 0x84, evt, 0, 1);
            evt[0] = static_cast<uint32_t>(Core::Rebase(0x00D79664));
            Core::Hook::CallMethod<void>(0x009164B0, evt);
        } else {
            const float pedDmg = unkFlagA40 ? 0.0f : damage;
            Core::Hook::Call<void>(0x0097B0E0, ownerEntity, entity, weaponType, pedDmg, explosionPos, 0, 0, 0.0f, 0);

            if (*reinterpret_cast<const int32_t*>(Core::Rebase(0x010F8044)) == 2 && explType == 8) {
                Core::Hook::CallMethod<void>(
                    0x00A5AA70,
                    entity + 0x580,
                    "ON_FIRE",
                    1,
                    1,
                    Core::StaticRef<int32_t>(0x016620C4),
                    -1,
                    0,
                    0,
                    1.0f,
                    0,
                    0);
            }

            if (ownerEntity && (*reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(ownerEntity) + 0x28) & 0x3C0u) == 0xC0u) {
                const auto* pedData = *reinterpret_cast<const int32_t* const*>(entity + 0x21C);
                if (pedData[75] == 2) {
                    const int32_t speechId = (Core::Hook::CallMethod<int32_t>(0x00C74930, explosion) == 4) ? 30 : 14;
                    Core::Hook::Call<void>(0x00AB3B60, speechId, entity, ownerEntity);
                } else {
                    Core::Hook::Call<void>(0x00AB3B60, 13, entity, ownerEntity);
                }
            }
        }
        break;
    }
    case 4:
        Core::Hook::CallMethod<void>(0x008DF8D0, entity, damage * 10.0f, 0, 0, ownerEntity, weaponType);
        break;
    default:
        break;
    }
}

// 0x0095F6F0
void* __cdecl CExplosion::AttachExplosionToSlot(CExplosion* expl, int32_t delayMs) {
    const bool isDirected = Core::Hook::CallMethod<int32_t>(0x00C748E0, expl) != 0;
    const int32_t startSlot = isDirected ? 8 : 0;
    const int32_t endSlot   = isDirected ? 16 : 8;

    CExplosion** explosions = GetActiveExplosions();
    int32_t      slot       = startSlot;
    while (slot < endSlot && explosions[slot] != nullptr) {
        ++slot;
    }
    if (slot >= endSlot) {
        return nullptr;
    }

    auto* behaviors = *reinterpret_cast<uint8_t**>(Core::Rebase(0x015C1730));
    auto* behavior  = reinterpret_cast<phInstBehaviorExplosionGta*>(behaviors + static_cast<std::ptrdiff_t>(slot) * 0x1C);
    explosions[slot]       = expl;
    behavior->m_pExplosion = expl;
    CallVTable<void>(behavior, 1);

    void**      instArr   = reinterpret_cast<void**>(Core::Rebase(0x015C1268));
    auto*       instBytes = static_cast<uint8_t*>(instArr[slot]);
    const auto* explBytes = reinterpret_cast<const uint8_t*>(expl);
    *reinterpret_cast<float*>(instBytes + 0x40) = *reinterpret_cast<const float*>(explBytes + 0x50);
    *reinterpret_cast<float*>(instBytes + 0x44) = *reinterpret_cast<const float*>(explBytes + 0x54);
    *reinterpret_cast<float*>(instBytes + 0x48) = *reinterpret_cast<const float*>(explBytes + 0x58);

    if (*reinterpret_cast<const uint32_t*>(explBytes + 0x64) != 0) {
        alignas(16) float mat[16]{};
        std::memcpy(mat, explBytes, 0x40);
        const void* attachPos = Core::Hook::CallMethod<const void*>(0x00C748C0, expl);
        Core::Hook::CallMethod<void>(0x00513430, mat, attachPos);

        if (isDirected) {
            const float halfR = behavior->m_fCurrentRadius * 0.5f;
            mat[12] += mat[8]  * halfR;
            mat[13] += mat[9]  * halfR;
            mat[14] += mat[10] * halfR;
        }

        std::memcpy(instBytes + 0x10, mat, 0x3C);
    } else if (isDirected) {
        float dirX = *reinterpret_cast<const float*>(explBytes + 0x70);
        float dirY = *reinterpret_cast<const float*>(explBytes + 0x74);
        const float dirZ = *reinterpret_cast<const float*>(explBytes + 0x78);
        if (dirX == 0.0f && dirY == 0.0f) {
            dirX = 0.0001f;
            dirY = 0.0001f;
        }

        const float upX = *reinterpret_cast<const float*>(Core::Rebase(0x0108A330));
        const float upY = *reinterpret_cast<const float*>(Core::Rebase(0x0108A334));
        const float upZ = *reinterpret_cast<const float*>(Core::Rebase(0x0108A338));

        float rightX = upZ * dirY - dirZ * upY;
        float rightY = dirZ * upX - upZ * dirX;
        float rightZ = upY * dirX - upX * dirY;
        const float rLenSq = rightX * rightX + rightY * rightY + rightZ * rightZ;
        const float rInv   = (rLenSq != 0.0f) ? (1.0f / std::sqrt(rLenSq)) : 0.0f;
        rightX *= rInv;
        rightY *= rInv;
        rightZ *= rInv;

        float atX = rightY * dirZ - rightZ * dirY;
        float atY = rightZ * dirX - rightX * dirZ;
        float atZ = rightX * dirY - rightY * dirX;
        const float aLenSq = atX * atX + atY * atY + atZ * atZ;
        const float aInv   = (aLenSq != 0.0f) ? (1.0f / std::sqrt(aLenSq)) : 0.0f;
        atX *= aInv;
        atY *= aInv;
        atZ *= aInv;

        auto* m = reinterpret_cast<float*>(instBytes + 0x10);
        const float halfR = behavior->m_fCurrentRadius * 0.5f;
        m[0]  = rightX; m[1] = rightY; m[2]  = rightZ;
        m[4]  = dirX;   m[5] = dirY;   m[6]  = dirZ;
        m[8]  = atX;    m[9] = atY;    m[10] = atZ;
        m[12] = *reinterpret_cast<const float*>(explBytes + 0x50) + *reinterpret_cast<const float*>(explBytes + 0x70) * halfR;
        m[13] = *reinterpret_cast<const float*>(explBytes + 0x54) + dirY * halfR;
        m[14] = *reinterpret_cast<const float*>(explBytes + 0x58) + dirZ * halfR;
    }

    auto* timers = reinterpret_cast<int32_t*>(Core::Rebase(0x015C12E8));
    timers[slot] = delayMs;
    if (delayMs == 0) {
        ActivateExplosionSlot(slot);
    }
    return behavior;
}

// 0x00960720
void __cdecl CExplosion::Init() {
    GetExplosionEntityPairCount() = 0;
    CExplosionEntityPair* pairs = GetExplosionEntityPairs();
    for (int32_t i = 0; i < MAX_ENTITY_PAIRS; ++i) {
        if (pairs[i].m_pFirst) {
            pairs[i].m_pFirst->CleanUpOldReference(&pairs[i].m_pFirst);
        }
        pairs[i].m_pFirst = nullptr;
        if (pairs[i].m_pSecond) {
            pairs[i].m_pSecond->CleanUpOldReference(&pairs[i].m_pSecond);
        }
        pairs[i].m_pSecond = nullptr;
    }

    auto* rawBehaviors = Core::Hook::Call<uint32_t*>(0x004011D0, 452);
    if (rawBehaviors) {
        rawBehaviors[0] = 16;
        auto* cur       = rawBehaviors + 1;
        for (int32_t i = 0; i < 16; ++i) {
            cur[0] = static_cast<uint32_t>(Core::Rebase(0x00D796BC));
            Core::Hook::Call<void>(0x00712810, cur + 1);
            cur[1] = 0;
            cur[0] = static_cast<uint32_t>(Core::Rebase(0x00D796FC));
            cur[6] = 0;
            cur += 7;
        }
        *reinterpret_cast<uint32_t*>(Core::Rebase(0x015C1730)) = static_cast<uint32_t>(reinterpret_cast<std::uintptr_t>(rawBehaviors + 1));
    } else {
        *reinterpret_cast<uint32_t*>(Core::Rebase(0x015C1730)) = 0;
    }

    void**                instArr     = reinterpret_cast<void**>(Core::Rebase(0x015C1268));
    CExplosion**          explosions  = GetActiveExplosions();
    auto*                 timers      = reinterpret_cast<int32_t*>(Core::Rebase(0x015C12E8));
    auto*                 behaviors   = *reinterpret_cast<uint8_t**>(Core::Rebase(0x015C1730));
    auto*                 damageLists = reinterpret_cast<CExplosionDamageList*>(Core::Rebase(0x015C1738));
    void* const           instPool    = Core::StaticRef<void*>(0x01706658);

    for (int32_t i = 0; i < MAX_ACTIVE_EXPLOSIONS; ++i) {
        void* instSlot = Core::Hook::CallMethod<void*>(0x0096D520, instPool);
        void* inst     = instSlot ? Core::Hook::CallMethod<void*>(0x00C70E60, instSlot, 11) : nullptr;
        instArr[i]     = inst;

        void* bound = nullptr;
        if (i < 8) {
            void* bMem = Core::Hook::Call<void*>(0x004011D0, 160);
            bound = bMem ? Core::Hook::CallMethod<void*>(0x006D4890, bMem, 1.0f) : nullptr;
            Core::Hook::CallMethod<void>(0x006D49B0, bound, 0.1f);
        } else {
            void* bMem = Core::Hook::Call<void*>(0x004011D0, 224);
            bound = bMem ? Core::Hook::CallMethod<void*>(0x0068E140, bMem) : nullptr;
            Core::Hook::CallMethod<void>(0x0068E2A0, bound, 1.0f, 0.5f);
        }

        void* archMem = Core::Hook::Call<void*>(0x004011D0, 28);
        auto* arch    = archMem ? Core::Hook::CallMethod<uint32_t*>(0x006BF360, archMem) : nullptr;
        Core::Hook::CallMethod<void>(0x006BF7C0, arch, bound);
        CallVTable<void>(arch, 15, 0.0f);
        float zeroVec[4]{};
        CallVTable<void>(arch, 16, zeroVec);
        arch[4] = 512u;
        arch[5] = 478u;

        Core::Hook::CallMethod<void>(0x00686A80, inst, arch);
        auto* instBytes = static_cast<uint8_t*>(inst);
        std::memcpy(instBytes + 0x10, reinterpret_cast<const void*>(Core::Rebase(0x0108BC20)), 0x40);
        Core::Hook::CallMethod<void>(0x00684C50, inst, 1);

        *reinterpret_cast<void**>(behaviors + static_cast<std::ptrdiff_t>(i) * 0x1C + 4) = inst;
        explosions[i] = nullptr;
        timers[i]     = 0;
        damageLists[i].Clear();
    }

    LoadAllExplosionFxFiles();
}

// 0x009609F0
bool __cdecl CExplosion::AddExplosion(
    CEntity*       ownerEntity,
    void*          causeEntity,
    int32_t        type,
    float          sizeScale,
    const CVector* pos,
    uint8_t        makeSound,
    int32_t        delayMs,
    int32_t        a8,
    float          camShake,
    int32_t        a10,
    const CVector* dir,
    void*          attachEntity,
    int32_t        attachBone,
    int32_t        a14,
    uint8_t        a15,
    uint8_t        noFx,
    void*          a17,
    uint8_t        fromNetwork,
    int32_t        weaponType) {
    CExplosion**            explosions = GetActiveExplosions();
    const CExplosionFxInfo* fxTable    = GetExplosionFxTable();

    for (int32_t i = 0; i < MAX_ACTIVE_EXPLOSIONS; ++i) {
        const CExplosion* existing = explosions[i];
        if (!existing) {
            continue;
        }

        float distThreshSq = 0.0f;
        if (IsDirected(type) || IsDirected(existing->m_nType)) {
            if (!IsDirected(type) || !IsDirected(existing->m_nType)) {
                continue;
            }
            const auto* exBytes = reinterpret_cast<const uint8_t*>(existing);
            if (*reinterpret_cast<void* const*>(exBytes + 0x64) == nullptr
                || *reinterpret_cast<void* const*>(exBytes + 0x64) != attachEntity
                || *reinterpret_cast<const int32_t*>(exBytes + 0x68) != attachBone) {
                continue;
            }
            distThreshSq = 0.25f;
        } else {
            const float r = fxTable[existing->m_nType].m_fEndRadius;
            if (r < fxTable[type].m_fEndRadius) {
                continue;
            }
            distThreshSq = (r * 0.333f) * (r * 0.333f);
            if (distThreshSq <= 0.0f) {
                continue;
            }
        }

        const auto* exBytes = reinterpret_cast<const uint8_t*>(existing);
        float ex = *reinterpret_cast<const float*>(exBytes + 0x50);
        float ey = *reinterpret_cast<const float*>(exBytes + 0x54);
        float ez = *reinterpret_cast<const float*>(exBytes + 0x58);
        if (*reinterpret_cast<const uint32_t*>(exBytes + 0x64) != 0) {
            alignas(16) float mat[16]{};
            std::memcpy(mat, exBytes, 0x40);
            const void* attachPos = Core::Hook::CallMethod<const void*>(0x00C748C0, existing);
            Core::Hook::CallMethod<void>(0x00513430, mat, attachPos);
            ex = mat[12];
            ey = mat[13];
            ez = mat[14];
        }

        const float dx = pos->x - ex;
        const float dy = pos->y - ey;
        const float dz = pos->z - ez;
        if (distThreshSq > (dx * dx + dy * dy + dz * dz)) {
            return false;
        }
    }

    if (sizeScale <= 0.01f) {
        sizeScale = 0.01f;
    } else if (sizeScale >= 1.0f) {
        sizeScale = 1.0f;
    }

    if (Core::Hook::Call<bool>(0x00462F90) && !fromNetwork) {
        if (noFx) {
            return false;
        }
        const uint32_t ownerNetId  = GetEntityNetObjectId(ownerEntity);
        const uint32_t causeNetId  = GetEntityNetObjectId(static_cast<const CEntity*>(causeEntity));
        const uint32_t attachNetId = GetEntityNetObjectId(static_cast<const CEntity*>(attachEntity));

        float   netPos[4] = { pos->x, pos->y, pos->z, 0.0f };
        uint8_t hasPos17  = 0;
        if (a17) {
            const auto* a17Bytes = static_cast<const uint8_t*>(a17);
            const auto* a17Mat   = *reinterpret_cast<const float* const*>(a17Bytes + 0x20);
            const float* srcPos  = a17Mat ? (a17Mat + 12) : reinterpret_cast<const float*>(a17Bytes + 0x10);
            netPos[0] = srcPos[0];
            netPos[1] = srcPos[1];
            netPos[2] = srcPos[2];
            netPos[3] = srcPos[3];
            hasPos17  = 1;
        }

        void* netMgr = reinterpret_cast<void*>(Core::Rebase(0x018CF5C8));
        if (Core::Hook::Call<bool>(0x00463000)) {
            Core::Hook::CallMethod<void>(0x00470EF0, netMgr, ownerNetId, causeNetId, type, sizeScale, netPos, hasPos17, delayMs, a8, camShake, a10, dir, attachNetId, attachBone);
        } else if (!a15) {
            Core::Hook::CallMethod<void>(0x00470E40, netMgr, ownerNetId, causeNetId, type, sizeScale, netPos, hasPos17, delayMs, a8, camShake, a10, dir, attachNetId, attachBone);
            return false;
        }
    }

    if (causeEntity) {
        const auto*    causeBytes = static_cast<const uint8_t*>(causeEntity);
        const uint32_t causeType  = (*reinterpret_cast<const uint32_t*>(causeBytes + 0x28) >> 6) & 0xFu;
        const uint8_t* pedCheck   = nullptr;
        float          wantedRad  = 7.0f;
        if (causeType == 3u) {
            pedCheck = causeBytes;
        } else if (*reinterpret_cast<const int32_t*>(Core::Rebase(0x010F8044)) == 2 && causeType == 2u) {
            pedCheck  = *reinterpret_cast<const uint8_t* const*>(causeBytes + 0xFA0);
            wantedRad = 2.0f;
        }

        if (pedCheck && pedCheck[0x218] == 0 && pedCheck[0x219] != 0) {
            auto* playerPed = Core::Hook::Call<uint8_t*>(0x00817F40);
            auto* pInfo     = *reinterpret_cast<int32_t**>(playerPed + 0xA94);
            pInfo[336] += 5;
            Core::Hook::Call<void>(0x009339E0, pos, wantedRad);
        }
    }

    void* explMem = CreateExplosionObject(
        ownerEntity,
        causeEntity,
        type,
        sizeScale,
        pos,
        static_cast<uint8_t>(a8 != 0),
        static_cast<uint8_t>(dir != nullptr ? 1 : 0),
        reinterpret_cast<const CVector*>(attachEntity),
        reinterpret_cast<void*>(static_cast<intptr_t>(attachBone)),
        a14);
    auto* expl    = static_cast<CExplosion*>(explMem);
    if (!expl) {
        return false;
    }

    if (weaponType != -1) {
        expl->m_nWeaponExplosionType = weaponType;
    }

    if (!AttachExplosionToSlot(expl, delayMs)) {
        Core::Hook::CallMethod<void>(0x00C74830, expl);
        void* explPool = Core::StaticRef<void*>(0x01706E78);
        Core::Hook::CallMethod<void>(0x00C79660, explPool, expl);
        return false;
    }

    auto* explBytes = reinterpret_cast<uint8_t*>(expl);
    if (explBytes[0x84] == 0) {
        if (Core::Hook::CallMethod<bool>(0x00C75280, expl, makeSound != 0)) {
            const CExplosionFxInfo& fx = fxTable[expl->m_nType];
            if (fx.m_fLightDuration > 0.0f) {
                const float lightPos[3] = {
                    *reinterpret_cast<const float*>(explBytes + 0x50),
                    *reinterpret_cast<const float*>(explBytes + 0x54),
                    *reinterpret_cast<const float*>(explBytes + 0x58)
                };
                Core::Hook::Call<void>(
                    0x008C32E0,
                    lightPos,
                    fx.m_fLightDuration,
                    fx.m_fLightR,
                    fx.m_fLightG,
                    fx.m_fLightB,
                    fx.m_fLightRange,
                    fx.m_fLightIntensity);
            }
        }
    }

    if (*reinterpret_cast<const uint32_t*>(explBytes + 0x80) != 0) {
        Core::Hook::CallMethod<void>(0x00C74A70, expl);
    }

    if (Core::Hook::CallMethod<int32_t>(0x00C74930, expl) != 4) {
        const float shakeScale = (explBytes[0x85] != 0) ? 0.5f : 1.0f;
        const float finalShake = (camShake == -1.0f) ? (fxTable[expl->m_nType].m_fCamShake * shakeScale) : (shakeScale * camShake);
        Core::Hook::CallMethod<void>(0x00C74A80, expl, finalShake);

        if (type != 10 && type != 8 && type != 9) {
            if (ownerEntity) {
                Core::Hook::CallMethod<void>(0x00A53E40, reinterpret_cast<void*>(Core::Rebase(0x01661CE0)), 29, ownerEntity);
                const auto*    ownerBytes = reinterpret_cast<const uint8_t*>(ownerEntity);
                const auto*    ownerMat   = *reinterpret_cast<const float* const*>(ownerBytes + 0x20);
                const void*    crimePos   = ownerMat ? static_cast<const void*>(ownerMat + 12) : static_cast<const void*>(ownerBytes + 0x10);
                Core::Hook::Call<void>(0x00987730, 30, crimePos, ownerEntity, 0, 0, 0.0f);
            } else {
                Core::Hook::Call<void>(0x00987730, 30, pos, 0, 0, 0, 0.0f);
            }
        }

        if (*reinterpret_cast<const int32_t*>(Core::Rebase(0x010F8044)) != 2 || fxTable[expl->m_nType].m_fEndRadius >= 2.0f) {
            const float   dangerRad = fxTable[expl->m_nType].m_fEndRadius + 7.5f;
            const auto*   defDir    = reinterpret_cast<const CVector*>(Core::Rebase(0x0108A320));
            uint8_t       evt[0x50]{};
            CExplosionAux::EventImminentDangerCtor(evt, nullptr, pos, dangerRad, defDir, 0, nullptr, 3, 1);
            void* globalEvtMgr = Core::Hook::Call<void*>(0x00AA83F0);
            Core::Hook::CallMethod<void>(0x00AA80D0, globalEvtMgr, evt, 0, 1);
            CExplosionAux::EventImminentDangerDtor(evt, nullptr);
        }
    }

    if ((!Core::Hook::Call<bool>(0x00462F90) || (Core::Hook::Call<bool>(0x00463000) && !fromNetwork)) && !noFx) {
        Core::Hook::CallMethod<void>(0x00C74AC0, expl, makeSound != 0);
    }

    return true;
}

// 0x009616A0
void __cdecl CExplosion::Update() {
    int32_t&              pairCount = GetExplosionEntityPairCount();
    CExplosionEntityPair* pairs     = GetExplosionEntityPairs();
    for (int32_t i = 0; i < pairCount; ++i) {
        if (pairs[i].m_pFirst) {
            pairs[i].m_pFirst->CleanUpOldReference(&pairs[i].m_pFirst);
            pairs[i].m_pFirst = nullptr;
        }
        if (pairs[i].m_pSecond) {
            pairs[i].m_pSecond->CleanUpOldReference(&pairs[i].m_pSecond);
            pairs[i].m_pSecond = nullptr;
        }
    }
    pairCount = 0;

    CExplosion**          explosions  = GetActiveExplosions();
    auto*                 timers      = reinterpret_cast<int32_t*>(Core::Rebase(0x015C12E8));
    void**                instArr     = reinterpret_cast<void**>(Core::Rebase(0x015C1268));
    auto*                 behaviors   = *reinterpret_cast<uint8_t**>(Core::Rebase(0x015C1730));
    auto*                 damageLists = reinterpret_cast<CExplosionDamageList*>(Core::Rebase(0x015C1738));
    const CExplosionFxInfo* fxTable   = GetExplosionFxTable();

    for (int32_t i = 0; i < MAX_ACTIVE_EXPLOSIONS; ++i) {
        CExplosion* expl = explosions[i];
        if (!expl) {
            continue;
        }

        if (timers[i] > 0) {
            const float   dtMs    = *reinterpret_cast<const float*>(Core::Rebase(0x011DDE7C))
                                  * *reinterpret_cast<const float*>(Core::Rebase(0x00DAF864));
            const int32_t elapsed = static_cast<int32_t>(dtMs);
            timers[i] -= elapsed;
            if (timers[i] > 0) {
                continue;
            }
            timers[i] = 0;
            ActivateExplosionSlot(i);
        }

        expl = explosions[i];
        auto* behavior = reinterpret_cast<phInstBehaviorExplosionGta*>(behaviors + static_cast<std::ptrdiff_t>(i) * 0x1C);
        auto* inst     = static_cast<uint8_t*>(instArr[i]);

        const float endRadius = fxTable[expl->m_nType].m_fEndRadius * expl->m_fRadiusScale;
        float       forceScale = 1.0f - (behavior->m_fCurrentRadius / endRadius);
        const float minScale   = *reinterpret_cast<const float*>(Core::Rebase(0x00DC9290));
        if (forceScale < minScale) {
            forceScale = minScale;
        }

        if (Core::Hook::CallMethod<int32_t>(0x00C74930, expl) != 4) {
            damageLists[i].ApplyExplosionForce(
                reinterpret_cast<const float*>(inst + 0x40),
                forceScale,
                behavior->m_fCurrentRadius,
                fxTable[expl->m_nType].m_fForceFactor);
        }

        if (*reinterpret_cast<const uint16_t*>(inst + 0x08) != 0xFFFFu && !CallVTable<bool>(behavior, 2)) {
            RemoveExplosionSlot(i);
            continue;
        }

        expl = explosions[i];
        const auto* attachEntity = *reinterpret_cast<const void* const*>(reinterpret_cast<const uint8_t*>(expl) + 0x64);
        if (attachEntity) {
            const auto* attachPos = Core::Hook::CallMethod<const float*>(0x00C748C0, expl);
            if (attachPos[0] == 0.0f && attachPos[1] == 0.0f && attachPos[2] == 0.0f) {
                RemoveExplosionSlot(i);
                continue;
            }
        }

        if (attachEntity) {
            const auto* pfxSlot = *reinterpret_cast<const int32_t* const*>(static_cast<const uint8_t*>(attachEntity) + 0x34);
            if (!pfxSlot || *pfxSlot == 0) {
                RemoveExplosionSlot(i);
            }
        }
    }
}

// ============================================================================
// CExplosionAux (KomÅŸu TU / YardÄ±mcÄ± Fonksiyonlar â€” Kural 7)
// ============================================================================

namespace CExplosionAux {

// 0x0095C0F0
int32_t __fastcall HasPhysicalFlag1400(const void* self, void* /*edx*/) {
    const uint32_t flags = *reinterpret_cast<const uint32_t*>(static_cast<const uint8_t*>(self) + 0x118);
    return (flags & 0x1400u) != 0 ? 1 : 0;
}

// 0x0095C1C0
int32_t __cdecl GetImminentDangerEventPriority() {
    return 69;
}

// 0x0095C1D0
int32_t __cdecl GetOnFireEventPriority() {
    return 90;
}

// 0x0095C280
void* __fastcall CopyIntersection(void* self, void* /*edx*/, const void* src) {
    auto*       dstBytes = static_cast<uint8_t*>(self);
    const auto* srcBytes = static_cast<const uint8_t*>(src);

    *reinterpret_cast<uint32_t*>(dstBytes + 0x00) = *reinterpret_cast<const uint32_t*>(srcBytes + 0x00);

    *reinterpret_cast<float*>(dstBytes + 0x10) = *reinterpret_cast<const float*>(srcBytes + 0x10);
    *reinterpret_cast<float*>(dstBytes + 0x14) = *reinterpret_cast<const float*>(srcBytes + 0x14);
    *reinterpret_cast<float*>(dstBytes + 0x18) = *reinterpret_cast<const float*>(srcBytes + 0x18);

    *reinterpret_cast<float*>(dstBytes + 0x20) = *reinterpret_cast<const float*>(srcBytes + 0x20);
    *reinterpret_cast<float*>(dstBytes + 0x24) = *reinterpret_cast<const float*>(srcBytes + 0x24);
    *reinterpret_cast<float*>(dstBytes + 0x28) = *reinterpret_cast<const float*>(srcBytes + 0x28);

    *reinterpret_cast<float*>(dstBytes + 0x30) = *reinterpret_cast<const float*>(srcBytes + 0x30);
    *reinterpret_cast<float*>(dstBytes + 0x34) = *reinterpret_cast<const float*>(srcBytes + 0x34);
    *reinterpret_cast<float*>(dstBytes + 0x38) = *reinterpret_cast<const float*>(srcBytes + 0x38);

    *reinterpret_cast<float*>(dstBytes + 0x40)    = *reinterpret_cast<const float*>(srcBytes + 0x40);
    *reinterpret_cast<float*>(dstBytes + 0x44)    = *reinterpret_cast<const float*>(srcBytes + 0x44);
    *reinterpret_cast<uint32_t*>(dstBytes + 0x48) = *reinterpret_cast<const uint32_t*>(srcBytes + 0x48);

    *reinterpret_cast<uint16_t*>(dstBytes + 0x4C) = *reinterpret_cast<const uint16_t*>(srcBytes + 0x4C);
    *reinterpret_cast<uint16_t*>(dstBytes + 0x4E) = *reinterpret_cast<const uint16_t*>(srcBytes + 0x4E);
    dstBytes[0x50]                                = srcBytes[0x50];
    *reinterpret_cast<uint16_t*>(dstBytes + 0x52) = *reinterpret_cast<const uint16_t*>(srcBytes + 0x52);

    return self;
}

// 0x0095C660
int32_t __stdcall CompareHitPairs(const CExplosionHitPair* a, const CExplosionHitPair* b) {
    if (b->m_nBehaviorAddr > a->m_nBehaviorAddr) {
        return 1;
    }
    if (b->m_nBehaviorAddr < a->m_nBehaviorAddr) {
        return 0;
    }

    if (CExplosion::IsInstSpecialExplodable(a->m_pInst)
        && !CExplosion::IsInstSpecialExplodable(b->m_pInst)) {
        return 1;
    }

    return 0;
}

// 0x0095E670
CExplosionHitPair* __cdecl MedianOfThreeHitPairs(
    CExplosionHitPair* a,
    CExplosionHitPair* b,
    CExplosionHitPair* c) {
    if (CompareHitPairs(a, b) != 0) {
        if (CompareHitPairs(b, c) != 0) {
            return b;
        }
        return CompareHitPairs(a, c) != 0 ? c : a;
    }

    if (CompareHitPairs(a, c) != 0) {
        return a;
    }

    return CompareHitPairs(b, c) != 0 ? c : b;
}

// 0x0095E740
void __cdecl UnguardedLinearInsertHitPair(
    CExplosionHitPair* hole,
    uint32_t           behaviorAddr,
    void*              inst) {
    CExplosionHitPair* cur  = hole;
    CExplosionHitPair* prev = hole - 1;

    for (;;) {
        if (prev->m_nBehaviorAddr <= behaviorAddr) {
            if (prev->m_nBehaviorAddr < behaviorAddr) {
                break;
            }
            if (!CExplosion::IsInstSpecialExplodable(inst)) {
                break;
            }
            if (CExplosion::IsInstSpecialExplodable(prev->m_pInst)) {
                break;
            }
        }

        *cur = *prev;
        cur  = prev;
        --prev;
    }

    cur->m_nBehaviorAddr = behaviorAddr;
    cur->m_pInst         = inst;
}

// 0x0095E970
void* __fastcall CloneEventImminentDanger(const void* self, void* /*edx*/) {
    void* eventPool = *reinterpret_cast<void**>(Core::Rebase(0x0152F4B4));
    void* slot      = Core::Hook::CallMethod<void*>(0x00439CB0, eventPool);
    if (!slot) {
        return nullptr;
    }

    const auto* src = static_cast<const uint8_t*>(self);
    return Core::Hook::CallMethod<void*>(
        0x0095C110,
        slot,
        src + 0x10,
        *reinterpret_cast<const float*>(src + 0x20),
        src + 0x30,
        *reinterpret_cast<const int32_t*>(src + 0x40),
        *reinterpret_cast<CEntity* const*>(src + 0x44),
        *reinterpret_cast<const int32_t*>(src + 0x48),
        static_cast<uint32_t>(src[0x4C]));
}

// 0x0095FC00
void __cdecl UnguardedInsertionSortHitPairs(
    CExplosionHitPair* first,
    CExplosionHitPair* last,
    uint32_t           unused,
    uint32_t           pred) {
    static_cast<void>(unused);
    static_cast<void>(pred);

    for (CExplosionHitPair* it = first; it != last; ++it) {
        UnguardedLinearInsertHitPair(it, it->m_nBehaviorAddr, it->m_pInst);
    }
}

// 0x009610F0
int32_t __fastcall ExecuteSphereShapeTest(void* self, void* /*edx*/, void* bound, void* inst) {
    Core::Hook::CallMethod<void>(0x006E2520, self);
    void* matrix = static_cast<uint8_t*>(inst) + 0x10;
    Core::Hook::CallMethod<void>(0x006E3E70, self, matrix);

    if (Core::Hook::CallMethod<bool>(0x006A98F0, self, bound, inst)) {
        Core::Hook::CallMethod<void>(0x006E2760, self, matrix, 0);
    }

    return Core::Hook::CallMethod<int32_t>(0x006E2A30, self);
}

// 0x00961140
int32_t __fastcall ExecuteCapsuleShapeTest(void* self, void* /*edx*/, void* bound, void* inst) {
    Core::Hook::CallMethod<void>(0x006E2520, self);
    void* matrix = static_cast<uint8_t*>(inst) + 0x10;
    Core::Hook::CallMethod<void>(0x006E54B0, self, matrix);

    if (Core::Hook::CallMethod<bool>(0x006A9250, self, bound, inst)) {
        Core::Hook::CallMethod<void>(0x006E2760, self, matrix, 0);
    }

    return Core::Hook::CallMethod<int32_t>(0x006E2A30, self);
}

// 0x009613E0
CExplosionHitPair* __cdecl CopyBackwardHitPairs(
    const CExplosionHitPair* first,
    const CExplosionHitPair* last,
    CExplosionHitPair*       destEnd) {
    std::ptrdiff_t     count = last - first;
    CExplosionHitPair* dst   = destEnd;
    const auto*        src   = last;

    while (count > 0) {
        --dst;
        --src;
        *dst = *src;
        --count;
    }

    return dst;
}

// 0x00961420
void __cdecl MakeHeapHitPairs(
    CExplosionHitPair* first,
    CExplosionHitPair* last,
    uint32_t           pred) {
    const int32_t count = static_cast<int32_t>(last - first);
    if (count < 2) {
        return;
    }

    for (int32_t holeIndex = (count - 2) / 2;; --holeIndex) {
        const CExplosionHitPair val = first[holeIndex];
        Core::Hook::Call<void>(
            0x0095FC40,
            first,
            holeIndex,
            count,
            val.m_nBehaviorAddr,
            val.m_pInst,
            pred);
        if (holeIndex == 0) {
            break;
        }
    }
}

// 0x009615C0
void __cdecl LinearInsertHitPair(
    CExplosionHitPair* first,
    CExplosionHitPair* last,
    uint32_t           behaviorAddr,
    void*              inst,
    uint32_t           pred) {
    static_cast<void>(pred);

    const bool lessThanFirst = (first->m_nBehaviorAddr > behaviorAddr)
        || (first->m_nBehaviorAddr == behaviorAddr
            && CExplosion::IsInstSpecialExplodable(inst)
            && !CExplosion::IsInstSpecialExplodable(first->m_pInst));

    if (lessThanFirst) {
        CopyBackwardHitPairs(first, last, last + 1);
        first->m_nBehaviorAddr = behaviorAddr;
        first->m_pInst         = inst;
        return;
    }

    UnguardedLinearInsertHitPair(last, behaviorAddr, inst);
}

// 0x00961630
void __cdecl MakeHeapHitPairsWrapper(
    CExplosionHitPair* first,
    CExplosionHitPair* last,
    uint32_t           pred) {
    MakeHeapHitPairs(first, last, pred);
}

// 0x00961650
void __cdecl PopHeapHitPairs(
    CExplosionHitPair* first,
    CExplosionHitPair* last,
    uint32_t           pred) {
    const CExplosionHitPair val = *(last - 1);
    *(last - 1) = *first;

    const int32_t newLen = static_cast<int32_t>((last - first) - 1);
    Core::Hook::Call<void>(
        0x0095FC40,
        first,
        0,
        newLen,
        val.m_nBehaviorAddr,
        val.m_pInst,
        pred);
}

// 0x009618E0
void* __fastcall InitSphereShapeTest(void* self, void* /*edx*/) {
    auto* bytes = static_cast<uint8_t*>(self);

    *reinterpret_cast<uint32_t*>(bytes + 0x20)  = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x24)  = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x40)  = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x44)  = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x48)  = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x4C)  = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x124) = 0;
    *reinterpret_cast<uint16_t*>(bytes + 0x128) = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x3B4) = 0;

    std::memset(bytes + 0x334, 0, 0x80);
    std::memset(bytes + 0x12A, 0, 0x80);

    bytes[0x1AA]                                = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x998) = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x99C) = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x9A0) = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x9A4) = 0;

    std::memset(bytes + 0x690, 0, 0x100);
    std::memset(bytes + 0x790, 0, 0x200);

    *reinterpret_cast<uint32_t*>(bytes + 0x990) = 0;
    bytes[0x994]                                = 0;
    bytes[0x995]                                = 0;
    bytes[0x9A8]                                = 0;

    uint32_t       outAux = 0;
    const uint32_t handle = Core::Hook::Call<uint32_t>(
        0x006ABED0,
        self,
        0,
        reinterpret_cast<void*>(Core::Rebase(0x006A98B0)),
        &outAux);

    *reinterpret_cast<uint32_t*>(bytes + 0x998) = handle;
    *reinterpret_cast<int32_t*>(bytes + 0x9B0)  = -1;
    *reinterpret_cast<int32_t*>(bytes + 0x9B4)  = -1;
    *reinterpret_cast<uint32_t*>(bytes + 0x9AC) = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x9BC) = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x9C0) = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x99C) = outAux;
    bytes[0x9B8]                                = 7;

    return self;
}

// 0x009619F0
void* __fastcall InitCapsuleShapeTest(void* self, void* /*edx*/) {
    auto* bytes = static_cast<uint8_t*>(self);

    *reinterpret_cast<uint32_t*>(bytes + 0x20)  = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x24)  = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x40)  = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x44)  = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x48)  = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x4C)  = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x144) = 0;
    *reinterpret_cast<uint16_t*>(bytes + 0x148) = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x3D4) = 0;

    std::memset(bytes + 0x354, 0, 0x80);
    std::memset(bytes + 0x14A, 0, 0x80);

    bytes[0x1CA]                                = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x9B8) = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x9BC) = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x9C0) = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x9C4) = 0;

    std::memset(bytes + 0x6B0, 0, 0x100);
    std::memset(bytes + 0x7B0, 0, 0x200);

    *reinterpret_cast<uint32_t*>(bytes + 0x9B0) = 0;
    bytes[0x9B4]                                = 0;
    bytes[0x9B5]                                = 0;
    bytes[0x9C8]                                = 0;

    uint32_t       outAux = 0;
    const uint32_t handle = Core::Hook::Call<uint32_t>(
        0x006ABED0,
        self,
        0,
        reinterpret_cast<void*>(Core::Rebase(0x006A9210)),
        &outAux);

    *reinterpret_cast<uint32_t*>(bytes + 0x9B8) = handle;
    *reinterpret_cast<int32_t*>(bytes + 0x9D0)  = -1;
    *reinterpret_cast<int32_t*>(bytes + 0x9D4)  = -1;
    *reinterpret_cast<uint32_t*>(bytes + 0x9CC) = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x9DC) = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x9E0) = 0;
    *reinterpret_cast<uint32_t*>(bytes + 0x9BC) = outAux;
    bytes[0x9D8]                                = 7;

    return self;
}

// 0x00961B00
void __cdecl InsertionSortHitPairs(
    CExplosionHitPair* first,
    CExplosionHitPair* last,
    uint32_t           unused,
    uint32_t           pred) {
    static_cast<void>(unused);

    if (first == last) {
        return;
    }

    for (CExplosionHitPair* it = first + 1; it != last; ++it) {
        LinearInsertHitPair(first, it, it->m_nBehaviorAddr, it->m_pInst, pred);
    }
}

// 0x0095E840
void __cdecl PushHeapHitPairs(
    CExplosionHitPair* first,
    int32_t            holeIndex,
    int32_t            topIndex,
    uint32_t           behaviorAddr,
    void*              inst,
    uint32_t           pred) {
    static_cast<void>(pred);

    int32_t parent = (holeIndex - 1) / 2;
    while (holeIndex > topIndex) {
        const CExplosionHitPair cur = first[parent];
        const bool less = (cur.m_nBehaviorAddr < behaviorAddr)
            || (cur.m_nBehaviorAddr == behaviorAddr
                && !CExplosion::IsInstSpecialExplodable(cur.m_pInst)
                && CExplosion::IsInstSpecialExplodable(inst));
        if (!less) {
            break;
        }
        first[holeIndex] = cur;
        holeIndex        = parent;
        parent           = (holeIndex - 1) / 2;
    }

    first[holeIndex].m_nBehaviorAddr = behaviorAddr;
    first[holeIndex].m_pInst         = inst;
}

// 0x0095FC40
void __cdecl AdjustHeapHitPairs(
    CExplosionHitPair* first,
    int32_t            holeIndex,
    int32_t            count,
    uint32_t           behaviorAddr,
    void*              inst,
    uint32_t           pred) {
    const int32_t topIndex   = holeIndex;
    int32_t       secondChild = 2 * holeIndex + 2;

    while (secondChild < count) {
        const CExplosionHitPair& right = first[secondChild];
        const CExplosionHitPair& left  = first[secondChild - 1];
        const bool rightLessThanLeft = (right.m_nBehaviorAddr < left.m_nBehaviorAddr)
            || (right.m_nBehaviorAddr == left.m_nBehaviorAddr
                && !CExplosion::IsInstSpecialExplodable(right.m_pInst)
                && CExplosion::IsInstSpecialExplodable(left.m_pInst));
        if (rightLessThanLeft) {
            --secondChild;
        }
        first[holeIndex] = first[secondChild];
        holeIndex        = secondChild;
        secondChild      = 2 * secondChild + 2;
    }

    if (secondChild == count) {
        first[holeIndex] = first[count - 1];
        holeIndex        = count - 1;
    }

    PushHeapHitPairs(first, holeIndex, topIndex, behaviorAddr, inst, pred);
}

// 0x0095C110
void* __fastcall EventImminentDangerCtor(
    void*          self,
    void*          /*edx*/,
    const CVector* posA,
    float          radius,
    const CVector* posB,
    int32_t        explosionType,
    CEntity*       entity,
    int32_t        arg14,
    uint8_t        arg18) {
    Core::Hook::CallMethod<void>(0x00916490, self);
    auto* bytes = static_cast<uint8_t*>(self);
    *reinterpret_cast<uintptr_t*>(bytes)       = Core::Rebase(0x00D7960C);
    *reinterpret_cast<CVector*>(bytes + 0x10)  = *posA;
    *reinterpret_cast<float*>(bytes + 0x20)    = radius;
    *reinterpret_cast<CVector*>(bytes + 0x30)  = *posB;
    *reinterpret_cast<int32_t*>(bytes + 0x40)  = explosionType;
    *reinterpret_cast<int32_t*>(bytes + 0x48)  = arg14;
    *reinterpret_cast<CEntity**>(bytes + 0x44) = entity;
    bytes[0x4C]                                = arg18;
    if (entity) {
        entity->RegisterReference(reinterpret_cast<CEntity**>(bytes + 0x44));
    }
    return self;
}

// 0x0095C190
void __fastcall EventImminentDangerDtor(void* self, void* /*edx*/) {
    auto* bytes = static_cast<uint8_t*>(self);
    *reinterpret_cast<uintptr_t*>(bytes) = Core::Rebase(0x00D7960C);
    auto** ppEntity = reinterpret_cast<CEntity**>(bytes + 0x44);
    if (*ppEntity) {
        (*ppEntity)->CleanUpOldReference(ppEntity);
    }
    Core::Hook::CallMethod<void>(0x009164B0, self);
}

// 0x0095FDA0
void* __fastcall EventImminentDangerDeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    EventImminentDangerDtor(self, nullptr);
    if ((flags & 1u) != 0) {
        void* pool = Core::StaticRef<void*>(0x0152F4B4);
        Core::Hook::CallMethod<void>(0x00448300, pool, self);
    }
    return self;
}

// 0x0095E9B0
void* __cdecl EventOnFireClone() {
    void* pool = Core::StaticRef<void*>(0x0152F4B4);
    void* slot = Core::Hook::CallMethod<void*>(0x00439CB0, pool);
    if (!slot) {
        return nullptr;
    }
    Core::Hook::CallMethod<void>(0x00916490, slot);
    *reinterpret_cast<uintptr_t*>(slot) = Core::Rebase(0x00D79664);
    return slot;
}

// 0x0095FDE0
void* __fastcall EventOnFireDeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    *reinterpret_cast<uintptr_t*>(self) = Core::Rebase(0x00D79664);
    Core::Hook::CallMethod<void>(0x009164B0, self);
    if ((flags & 1u) != 0) {
        void* pool = Core::StaticRef<void*>(0x0152F4B4);
        Core::Hook::CallMethod<void>(0x00448300, pool, self);
    }
    return self;
}

// 0x00961190
CExplosionHitPair* __cdecl PartitionHitPairs(
    CExplosionHitPair* first,
    CExplosionHitPair* last,
    uint32_t           pivotBehaviorAddr,
    void*              pivotInst) {
    auto isLess = [](uint32_t bA, void* iA, uint32_t bB, void* iB) -> bool {
        if (bA < bB) {
            return true;
        }
        if (bA > bB) {
            return false;
        }
        return !CExplosion::IsInstSpecialExplodable(iA) && CExplosion::IsInstSpecialExplodable(iB);
    };

    for (;;) {
        while (isLess(pivotBehaviorAddr, pivotInst, first->m_nBehaviorAddr, first->m_pInst)) {
            ++first;
        }
        do {
            --last;
        } while (isLess(last->m_nBehaviorAddr, last->m_pInst, pivotBehaviorAddr, pivotInst));

        if (first >= last) {
            return first;
        }

        const CExplosionHitPair tmp = *first;
        *first = *last;
        *last  = tmp;
        ++first;
    }
}

} // namespace CExplosionAux

// ============================================================================
// Hook Kurulumu
// ============================================================================

void CExplosion::InjectHooks() {
    // CExplosion
    Core::Hook::Install(0x0095C1E0, &CExplosion::IsSpecialExplodableModel);
    Core::Hook::Install(0x0095C230, &CExplosion::IsInstSpecialExplodable);
    Core::Hook::Install(0x0095C4B0, &CExplosion::RegisterExplosionPair);
    Core::Hook::Install(0x0095C4F0, &CExplosion::TestForExplosionInArea);
    Core::Hook::Install(0x0095C580, &CExplosion::TestForExplosionInSphere);
    Core::Hook::Install(0x0095C610, &CExplosion::IsDirected);
    Core::Hook::Install(0x0095C640, &CExplosion::GetEntityNetObjectId);
    Core::Hook::Install(0x0095F590, &CExplosion::LoadAllExplosionFxFiles);
    Core::Hook::Install(0x0095DBB0, &CExplosion::LoadExplosionFxFile);
    Core::Hook::Install(0x0095FB90, &CExplosion::CreateExplosionObject);
    Core::Hook::Install(0x00961520, &CExplosion::RemoveExplosionsInArea);
    Core::Hook::Install(0x009618C0, &CExplosion::RemoveAllExplosions);
    Core::Hook::Install(0x0095F610, &CExplosion::ActivateExplosionSlot);
    Core::Hook::Install(0x00961470, &CExplosion::RemoveExplosionSlot);
    Core::Hook::Install(0x0095DFA0, &CExplosion::ModifyImpulseForce);
    Core::Hook::Install(0x0095E100, &CExplosion::ApplyDamageToEntity);
    Core::Hook::Install(0x0095F6F0, &CExplosion::AttachExplosionToSlot);
    Core::Hook::Install(0x00960720, &CExplosion::Init);
    Core::Hook::Install(0x009609F0, &CExplosion::AddExplosion);
    Core::Hook::Install(0x009616A0, &CExplosion::Update);

    // CExplosionDamageList
    Core::Hook::Install(0x0095C300, &Hook_DamageListCtor);
    Core::Hook::Install(0x0095C320, &Hook_DamageListInsertIfCloser);
    Core::Hook::Install(0x0095C410, &Hook_DamageListClear);
    Core::Hook::Install(0x0095D910, &Hook_DamageListCollectNearbyObjects);
    Core::Hook::Install(0x0095DA80, &Hook_DamageListApplyExplosionForce);

    // phInstBehaviorExplosionGta
    Core::Hook::Install(0x0095C440, &Hook_BehaviorDeletingDtor);
    Core::Hook::Install(0x0095C6B0, &Hook_BehaviorProcessHits);
    Core::Hook::Install(0x0095D6E0, &Hook_BehaviorTestBoundOverlap);
    Core::Hook::Install(0x0095D840, &Hook_BehaviorCollectAttachedPeds);
    Core::Hook::Install(0x0095E9E0, &Hook_BehaviorCollideObjects);
    Core::Hook::Install(0x0095ED50, &Hook_BehaviorModifyForceThunk);
    Core::Hook::Install(0x0095ED70, &Hook_BehaviorOnApplyImpulse);
    Core::Hook::Install(0x0095EE50, &Hook_BehaviorFindHitPointsSimple);
    Core::Hook::Install(0x0095FE10, &Hook_BehaviorIsActive);
    Core::Hook::Install(0x0095FE40, &Hook_BehaviorReset);
    Core::Hook::Install(0x009600C0, &Hook_BehaviorUpdate);
    Core::Hook::Install(0x00961B50, &Hook_BehaviorFindHitPointsDetailed);

    // CExplosionAux
    Core::Hook::Install(0x0095C0F0, &CExplosionAux::HasPhysicalFlag1400);
    Core::Hook::Install(0x0095C110, &CExplosionAux::EventImminentDangerCtor);
    Core::Hook::Install(0x0095C190, &CExplosionAux::EventImminentDangerDtor);
    Core::Hook::Install(0x0095C1C0, &CExplosionAux::GetImminentDangerEventPriority);
    Core::Hook::Install(0x0095C1D0, &CExplosionAux::GetOnFireEventPriority);
    Core::Hook::Install(0x0095C280, &CExplosionAux::CopyIntersection);
    Core::Hook::Install(0x0095C660, &CExplosionAux::CompareHitPairs);
    Core::Hook::Install(0x0095E670, &CExplosionAux::MedianOfThreeHitPairs);
    Core::Hook::Install(0x0095E740, &CExplosionAux::UnguardedLinearInsertHitPair);
    Core::Hook::Install(0x0095E840, &CExplosionAux::PushHeapHitPairs);
    Core::Hook::Install(0x0095E970, &CExplosionAux::CloneEventImminentDanger);
    Core::Hook::Install(0x0095E9B0, &CExplosionAux::EventOnFireClone);
    Core::Hook::Install(0x0095FC00, &CExplosionAux::UnguardedInsertionSortHitPairs);
    Core::Hook::Install(0x0095FC40, &CExplosionAux::AdjustHeapHitPairs);
    Core::Hook::Install(0x0095FDA0, &CExplosionAux::EventImminentDangerDeletingDtor);
    Core::Hook::Install(0x0095FDE0, &CExplosionAux::EventOnFireDeletingDtor);
    Core::Hook::Install(0x009610F0, &CExplosionAux::ExecuteSphereShapeTest);
    Core::Hook::Install(0x00961140, &CExplosionAux::ExecuteCapsuleShapeTest);
    Core::Hook::Install(0x00961190, &CExplosionAux::PartitionHitPairs);
    Core::Hook::Install(0x009613E0, &CExplosionAux::CopyBackwardHitPairs);
    Core::Hook::Install(0x00961420, &CExplosionAux::MakeHeapHitPairs);
    Core::Hook::Install(0x009615C0, &CExplosionAux::LinearInsertHitPair);
    Core::Hook::Install(0x00961630, &CExplosionAux::MakeHeapHitPairsWrapper);
    Core::Hook::Install(0x00961650, &CExplosionAux::PopHeapHitPairs);
    Core::Hook::Install(0x009618E0, &CExplosionAux::InitSphereShapeTest);
    Core::Hook::Install(0x009619F0, &CExplosionAux::InitCapsuleShapeTest);
    Core::Hook::Install(0x00961B00, &CExplosionAux::InsertionSortHitPairs);
}
