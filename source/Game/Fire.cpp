#include "StdInc.h"
#include "Game/Fire.h"
#include "Core/Hook.h"
#include "Core/Log.h"

#include <cmath>
#include <cstring>

namespace
{
    struct SGroundProbeResult
    {
        void*    pPhysInst;      // +0x00
        uint8_t  pad04[0x0C];    // +0x04
        FireVec4 vHitPos;        // +0x10
        FireVec4 vHitNormal;     // +0x20
        FireVec4 vUnk30;         // +0x30
        float    fUnk40;         // +0x40
        float    fUnk44;         // +0x44
        uint32_t nMaterialId;    // +0x48
        int16_t  nUnk4C;         // +0x4C
        int16_t  nUnk4E;         // +0x4E
        uint8_t  nUnk50;         // +0x50
        uint8_t  pad51;          // +0x51
        uint16_t nComponentId;   // +0x52
        uint8_t  pad54[0x0C];    // +0x54
    };
    VALIDATE_SIZE(SGroundProbeResult, 0x60);

    struct SFireSearchSphere
    {
        float x;      // +0x00
        float y;      // +0x04
        float z;      // +0x08
        float pad0C;  // +0x0C
        float radius; // +0x10
    };
    VALIDATE_SIZE(SFireSearchSphere, 0x14);

    struct SWorldSphereQueryData
    {
        uint8_t  pad00[0x40]; // +0x00
        FireVec3 vPos;        // +0x40
        float    pad4C;       // +0x4C
        float    fUnk50;      // +0x50
        float    fRadius;     // +0x54
        uint8_t  pad58[0x08]; // +0x58
    };
    VALIDATE_SIZE(SWorldSphereQueryData, 0x60);

    // MWC RNG helper matching qword_108BCB0 (0x0108BCB0)
    inline uint32_t NextMwcRand23()
    {
        uint64_t& state = Core::StaticRef<uint64_t>(0x0108BCB0);
        const uint32_t lo = static_cast<uint32_t>(state);
        const uint32_t hi = static_cast<uint32_t>(state >> 32);
        state = static_cast<uint64_t>(lo) * 0x5CDCFAA7ULL + hi;
        return static_cast<uint32_t>(state) & 0x7FFFFFu;
    }

    inline float RandRange(float fMin, float fMax)
    {
        void* pRng = &Core::StaticRef<uint64_t>(0x0108BCB0);
        return Core::Hook::CallMethod<float>(0x0052E640, pRng, fMin, fMax);
    }

    inline void* GetMaterialManager()
    {
        return Core::StaticRef<void*>(0x018A87B8);
    }

    inline void* GetMaterialInfo(uint32_t materialId)
    {
        void* pMgr = GetMaterialManager();
        using Fn = void* (__thiscall*)(void*, uint32_t);
        return (*reinterpret_cast<Fn**>(pMgr))[5](pMgr, materialId); // +0x14
    }

    inline uint32_t GetMaterialIdByName(const char* name)
    {
        void* pMgr = GetMaterialManager();
        using FindFn = int32_t(__thiscall*)(void*, const char*);
        using IdFn   = uint32_t(__thiscall*)(void*, int32_t);
        void** vtbl = *reinterpret_cast<void***>(pMgr);
        const int32_t idx = reinterpret_cast<FindFn>(vtbl[4])(pMgr, name); // +0x10
        return reinterpret_cast<IdFn>(vtbl[8])(pMgr, idx);                 // +0x20
    }

    inline uint32_t& EntityFlags2(void* pEntity)
    {
        return *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(pEntity) + 0x28);
    }

    inline uint32_t EntityType(const void* pEntity)
    {
        return (*reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(pEntity) + 0x28) >> 6) & 0xF;
    }

    inline float GetTimeStep()
    {
        return Core::StaticRef<float>(0x011DDE7C);
    }

    inline void* GetVfxFireMgr()
    {
        return &Core::StaticRef<uint8_t>(0x017168DC);
    }

    inline void* GetPtfxMgr()
    {
        return &Core::StaticRef<uint8_t>(0x0110A890);
    }

    inline void InitProbeResult(SGroundProbeResult& r)
    {
        const float defX = Core::StaticRef<float>(0x018A8C50);
        const float defY = Core::StaticRef<float>(0x018A8C54);
        const float defZ = Core::StaticRef<float>(0x018A8C58);
        r.pPhysInst    = nullptr;
        r.vHitPos.x    = defX;
        r.vHitPos.y    = defY;
        r.vHitPos.z    = defZ;
        r.vHitNormal.x = defX;
        r.vHitNormal.y = defY;
        r.vHitNormal.z = defZ;
        r.vUnk30.x     = defX;
        r.vUnk30.y     = defY;
        r.vUnk30.z     = defZ;
        r.fUnk40       = 0.0f;
        r.fUnk44       = 0.0f;
        r.nMaterialId  = 0;
        r.nUnk4C       = -1;
        r.nUnk4E       = 0;
        r.nUnk50       = 0;
        r.nComponentId = 0;
    }
}

// ============================================================================
// CFireManager singleton accessor
// ============================================================================
CFireManager& CFireManager::Get()
{
    return Core::StaticRef<CFireManager>(0x0164B030);
}

// ============================================================================
// 0x00A28D80 — CFire::Extinguish
// NOTA: CEntity__CleanUpOldReference adresi pakette verilmedigi icin
// orijinale delege edilir (hook kurulmaz).
// ============================================================================
void CFire::Extinguish()
{
#if 0
    // Reversed body (pending CEntity__CleanUpOldReference address):
    CFireManager& mgr = CFireManager::Get();
    const int32_t idx = static_cast<int32_t>(this - mgr.m_aFires);
    mgr.m_aFlags[idx] &= ~CFireManager::SLOT_ACTIVE;

    if (m_pCulprit)
        CEntity__CleanUpOldReference(m_pCulprit, &m_pCulprit);

    if (m_pEntity)
    {
        EntityFlags2(m_pEntity) &= ~0x200000u;
        if (m_pEntity)
            CEntity__CleanUpOldReference(m_pEntity, &m_pEntity);
        m_pEntity = nullptr;
    }

    using StopAudioFn = void(__thiscall*)(CFireAudioEntity*);
    reinterpret_cast<StopAudioFn>(m_AudioEntity.vftable[2])(&m_AudioEntity);
    Core::Hook::Call<void>(0x00BC2A60, this);
#else
    Core::Hook::CallMethod<void>(0x00A28D80, this);
#endif
}

// ============================================================================
// 0x00A28E00 — CFire::GetPosition
// NOTA: CEntity__AllocateStaticMatrix adresi pakette verilmedigi icin
// orijinale delege edilir (hook kurulmaz).
// ============================================================================
FireVec3* CFire::GetPosition(FireVec3* pOutPos)
{
#if 0
    // Reversed body (pending CEntity__AllocateStaticMatrix address):
    if (m_pEntity)
    {
        alignas(16) FireMatrix34 mat;
        mat.a.x = m_Matrix.a.x; mat.a.y = m_Matrix.a.y; mat.a.z = m_Matrix.a.z;
        mat.b.x = m_Matrix.b.x; mat.b.y = m_Matrix.b.y; mat.b.z = m_Matrix.b.z;
        mat.c.x = m_Matrix.c.x; mat.c.y = m_Matrix.c.y; mat.c.z = m_Matrix.c.z;
        mat.d.x = m_Matrix.d.x; mat.d.y = m_Matrix.d.y; mat.d.z = m_Matrix.d.z;

        uint8_t* pEntBytes = reinterpret_cast<uint8_t*>(m_pEntity);
        void*& pMat = *reinterpret_cast<void**>(pEntBytes + 0x20);
        if (!pMat)
        {
            CEntity__AllocateStaticMatrix(m_pEntity);
            Core::Hook::CallMethod<void>(0x009E9440, pEntBytes + 0x10, pMat);
        }
        Core::Hook::CallMethod<void>(0x00513430, &mat, pMat);
        pOutPos->x = mat.d.x;
        pOutPos->y = mat.d.y;
        pOutPos->z = mat.d.z;
        return pOutPos;
    }

    pOutPos->x = m_Matrix.d.x;
    pOutPos->y = m_Matrix.d.y;
    pOutPos->z = m_Matrix.d.z;
    return pOutPos;
#else
    return Core::Hook::CallMethod<FireVec3*>(0x00A28E00, this, pOutPos);
#endif
}

// ============================================================================
// 0x00A28F10 — CFire::DamageVehicle
// ============================================================================
void __cdecl CFire::DamageVehicle(CVehicle* pVehicle, const FireVec3* pPos, float fStrength, CEntity* pCulprit, bool bSkipTyres)
{
    static const FireVec3 kZeroOffset = { 0.0f, 0.0f, 0.0f };

    uint8_t* pVehBytes = reinterpret_cast<uint8_t*>(pVehicle);
    const float fDamage = ((fStrength * 4.0f) * GetTimeStep()) * 1200.0f;

    // ASM: lea ecx, [edi+1120h]; call sub_8B2FA0; fstp st
    Core::Hook::CallMethod<float>(
        0x008B2FA0,
        pVehBytes + 0x1120,
        pCulprit,
        4,
        5,
        fDamage,
        pPos,
        &kZeroOffset,
        &kZeroOffset,
        0,
        0,
        -1,
        0);

    if (!bSkipTyres)
    {
        const int32_t numWheels = *reinterpret_cast<int32_t*>(pVehBytes + 0xFD4);
        for (int32_t i = 0; i < numWheels; ++i)
        {
            uintptr_t wheelsBase = *reinterpret_cast<uintptr_t*>(pVehBytes + 0xFD0);
            void* pWheel = reinterpret_cast<void*>(wheelsBase + static_cast<uintptr_t>(i) * 0x170);
            if (pWheel)
            {
                alignas(16) FireVec4 wheelPos{};
                // ASM: mov ecx, esi; call sub_B49290; fstp st
                Core::Hook::CallMethod<float>(0x00B49290, pWheel, pVehicle, &wheelPos);

                const float dx = wheelPos.x - pPos->x;
                const float dy = wheelPos.y - pPos->y;
                const float dz = wheelPos.z - pPos->z;
                const float distSq = (dy * dy + dz * dz) + dx * dx;
                if (distSq <= 0.64000005f)
                {
                    // ASM: mov ecx, esi; push edi; call sub_B42DF0
                    Core::Hook::CallMethod<void>(0x00B42DF0, pWheel, pVehicle);
                }
            }
        }
    }
}

// ============================================================================
// 0x00A29020 — CFire::TriggerPedFireVfx
// ============================================================================
void CFire::TriggerPedFireVfx()
{
    void* pVfx = GetVfxFireMgr();
    Core::Hook::CallMethod<void>(0x00CC6A10, pVfx, this, 0, 0x04B3, 0x36A1);

    const float ratio = m_fCurrTime / m_fMaxTime;
    if (m_aPedLimbBurnThresholds[0] > ratio)
        Core::Hook::CallMethod<void>(0x00CC6A10, pVfx, this, 1, 0x04C2, 0x04C1);
    if (m_aPedLimbBurnThresholds[1] > ratio)
        Core::Hook::CallMethod<void>(0x00CC6A10, pVfx, this, 2, 0x04C9, 0x04C8);
    if (m_aPedLimbBurnThresholds[2] > ratio)
        Core::Hook::CallMethod<void>(0x00CC6A10, pVfx, this, 3, 0x01A3, 0x01A2);
    if (m_aPedLimbBurnThresholds[3] > ratio)
        Core::Hook::CallMethod<void>(0x00CC6A10, pVfx, this, 4, 0x01A8, 0x01A7);
}

// ============================================================================
// 0x00A290F0 — CFireManager::ExtinguishAllFires
// ============================================================================
void CFireManager::ExtinguishAllFires()
{
    for (int32_t i = 0; i < MAX_FIRES; ++i)
        m_aFires[i].Extinguish();
}

// ============================================================================
// 0x00A29120 — CFireManager::Shutdown (thunk -> ExtinguishAllFires)
// ============================================================================
void CFireManager::Shutdown()
{
    ExtinguishAllFires();
}

// ============================================================================
// 0x00A29130 — CFireManager::ExtinguishPoint
// ============================================================================
void CFireManager::ExtinguishPoint(const FireVec3* pPos, float fRadius)
{
    const float radiusSq = fRadius * fRadius;
    for (int32_t i = 0; i < MAX_FIRES; ++i)
    {
        if ((m_aFlags[i] & SLOT_ACTIVE) != 0)
        {
            FireVec3 firePos;
            m_aFires[i].GetPosition(&firePos);

            const float dx = pPos->x - firePos.x;
            const float dy = pPos->y - firePos.y;
            const float dz = pPos->z - firePos.z;
            if (radiusSq > (dx * dx + dy * dy + dz * dz))
                m_aFires[i].Extinguish();
        }
    }
}

// ============================================================================
// 0x00A291E0 — CFireManager::ExtinguishPointWithWater
// ============================================================================
bool CFireManager::ExtinguishPointWithWater(const FireVec3* pPos, float fRadius)
{
    const float radiusSq = fRadius * fRadius;
    bool bExtinguishedAny = false;

    for (int32_t i = 0; i < MAX_FIRES; ++i)
    {
        if ((m_aFlags[i] & SLOT_ACTIVE) != 0)
        {
            FireVec3 firePos;
            m_aFires[i].GetPosition(&firePos);

            const float dx = pPos->x - firePos.x;
            const float dy = pPos->y - firePos.y;
            const float dz = pPos->z - firePos.z;
            if (radiusSq > (dx * dx + dy * dy + dz * dz))
            {
                Core::Hook::CallMethod<void>(0x00CC6190, GetVfxFireMgr(), &m_aFires[i]);
                m_aFires[i].m_nFlags |= CFire::FLAG_BEING_EXTINGUISHED;
                bExtinguishedAny = true;
            }
        }
    }
    return bExtinguishedAny;
}

// ============================================================================
// 0x00A292B0 — CFireManager::ExtinguishEntityFires
// ============================================================================
void CFireManager::ExtinguishEntityFires(CEntity* pEntity)
{
    for (int32_t i = 0; i < MAX_FIRES; ++i)
    {
        if ((m_aFlags[i] & SLOT_ACTIVE) != 0 && m_aFires[i].m_pEntity == pEntity)
            m_aFires[i].Extinguish();
    }
}

// ============================================================================
// 0x00A292F0 — CFireManager::GetFire
// ============================================================================
CFire* CFireManager::GetFire(int32_t index)
{
    return &m_aFires[index];
}

// ============================================================================
// 0x00A29310 — CFireManager::HasEnoughFreeFires
// ============================================================================
bool CFireManager::HasEnoughFreeFires() const
{
    int32_t freeCount = 0;
    for (int32_t i = 0; i < MAX_FIRES; ++i)
    {
        if ((m_aFlags[i] & SLOT_ACTIVE) == 0)
        {
            if (++freeCount >= 6)
                return true;
        }
    }
    return false;
}

// ============================================================================
// 0x00A29340 — CFireManager::GetNumberOfFiresInRange
// ============================================================================
int32_t CFireManager::GetNumberOfFiresInRange(const FireVec3* pPos, float fRange)
{
    int32_t count = 0;
    for (int32_t i = 0; i < MAX_FIRES; ++i)
    {
        const uint8_t flags = m_aFlags[i];
        if ((flags & SLOT_ACTIVE) != 0 && (flags & SLOT_SCRIPT) == 0)
        {
            FireVec3 firePos;
            m_aFires[i].GetPosition(&firePos);

            const float dx = firePos.x - pPos->x;
            const float dy = firePos.y - pPos->y;
            if (fRange >= std::sqrt(dx * dx + dy * dy))
                ++count;
        }
    }
    return count;
}

// ============================================================================
// 0x00A293E0 — CFireManager::GetNumberOfFiresInArea
// ============================================================================
int32_t CFireManager::GetNumberOfFiresInArea(float minX, float minY, float minZ, float maxX, float maxY, float maxZ)
{
    int32_t count = 0;
    for (int32_t i = 0; i < MAX_FIRES; ++i)
    {
        const uint8_t flags = m_aFlags[i];
        if ((flags & SLOT_ACTIVE) != 0 && (flags & SLOT_SCRIPT) == 0)
        {
            FireVec3 firePos;
            m_aFires[i].GetPosition(&firePos);

            if (firePos.x >= minX && maxX >= firePos.x &&
                firePos.y >= minY && maxY >= firePos.y &&
                firePos.z >= minZ && maxZ >= firePos.z)
            {
                ++count;
            }
        }
    }
    return count;
}

// ============================================================================
// 0x00A29480 — CFireManager::GetClosestFire
// ============================================================================
CFire* CFireManager::GetClosestFire(const FireVec3* pPos, int32_t /*unusedArg*/, bool bIgnoreScriptFires, bool bIncludeBoats, bool bIncludeInterior)
{
    float  bestDistSq = 3.4028235e38f;
    CFire* pClosest   = nullptr;

    for (int32_t i = 0; i < MAX_FIRES; ++i)
    {
        const uint8_t flags = m_aFlags[i];
        if ((flags & SLOT_ACTIVE) == 0)
            continue;
        if (bIgnoreScriptFires && (flags & SLOT_SCRIPT) != 0)
            continue;

        CFire& fire = m_aFires[i];
        if (!bIncludeBoats && fire.m_pEntity != nullptr)
        {
            const uint8_t* pEnt = reinterpret_cast<const uint8_t*>(fire.m_pEntity);
            if ((*reinterpret_cast<const uint32_t*>(pEnt + 0x28) & 0x3C0u) == 0x80u &&
                *reinterpret_cast<const int32_t*>(pEnt + 0x1354) == 2)
            {
                continue;
            }
        }

        if (!bIncludeInterior && (fire.m_nFlags & CFire::FLAG_IN_INTERIOR) != 0)
            continue;

        FireVec3 firePos;
        fire.GetPosition(&firePos);

        const float dx = firePos.x - pPos->x;
        const float dy = firePos.y - pPos->y;
        const float distSq = dx * dx + dy * dy;
        if (bestDistSq > distSq)
        {
            bestDistSq = distSq;
            pClosest = &fire;
        }
    }
    return pClosest;
}

// ============================================================================
// 0x00A29570 — CFireManager::GetEntityFire
// ============================================================================
CFire* CFireManager::GetEntityFire(const CEntity* pEntity)
{
    for (int32_t i = 0; i < MAX_FIRES; ++i)
    {
        if ((m_aFlags[i] & SLOT_ACTIVE) != 0 && m_aFires[i].m_pEntity == pEntity)
            return &m_aFires[i];
    }
    return nullptr;
}

// ============================================================================
// 0x00A295C0 — CFireManager::GetDistanceToClosestEntityFire
// ============================================================================
float CFireManager::GetDistanceToClosestEntityFire(const CEntity* pEntity, const FireVec3* pPos)
{
    float bestDistSq = 3.4028235e38f;
    for (int32_t i = 0; i < MAX_FIRES; ++i)
    {
        if ((m_aFlags[i] & SLOT_ACTIVE) != 0 && m_aFires[i].m_pEntity == pEntity)
        {
            FireVec3 firePos;
            m_aFires[i].GetPosition(&firePos);

            const float dx = pPos->x - firePos.x;
            const float dy = pPos->y - firePos.y;
            const float dz = pPos->z - firePos.z;
            const float distSq = (dz * dz + dx * dx) + dy * dy;
            if (bestDistSq > distSq)
                bestDistSq = distSq;
        }
    }
    return std::sqrt(bestDistSq);
}

// ============================================================================
// 0x00A29680 — CFireManager::RemoveScriptFire
// ============================================================================
void CFireManager::RemoveScriptFire(int32_t index)
{
    if ((m_aFlags[index] & SLOT_SCRIPT) != 0)
    {
        m_aFlags[index] &= ~SLOT_SCRIPT;
        m_aFires[index].Extinguish();
    }
}

// ============================================================================
// 0x00A296B0 — CFireManager::ReleaseScriptFire
// ============================================================================
void CFireManager::ReleaseScriptFire(int32_t index)
{
    if ((m_aFlags[index] & SLOT_SCRIPT) != 0)
        m_aFlags[index] &= ~SLOT_SCRIPT;
}

// ============================================================================
// 0x00A296D0 — CFireManager::GetScriptFireCoords
// ============================================================================
FireVec3* CFireManager::GetScriptFireCoords(FireVec3* pOutPos, int32_t index)
{
    m_aFires[index].GetPosition(pOutPos);
    return pOutPos;
}

// ============================================================================
// 0x00A29700 — CFireManager::IsScriptFireExtinguished
// ============================================================================
bool CFireManager::IsScriptFireExtinguished(int32_t index) const
{
    return (m_aFlags[index] & SLOT_ACTIVE) == 0;
}

// ============================================================================
// 0x00A29710 — CFireManager::GetNextFreeFire
// ============================================================================
CFire* CFireManager::GetNextFreeFire(bool bAllowReuse, bool bCheckPtfx)
{
    void* pPtfx = GetPtfxMgr();
    for (int32_t i = 0; i < MAX_FIRES; ++i)
    {
        if ((m_aFlags[i] & (SLOT_ACTIVE | SLOT_SCRIPT)) == 0)
        {
            if (!bCheckPtfx)
                return &m_aFires[i];

            uint8_t* pBase = reinterpret_cast<uint8_t*>(&m_aFires[i]);
            void* p0 = Core::Hook::CallMethod<void*>(0x007C7880, pPtfx, pBase + 0);
            void* p1 = Core::Hook::CallMethod<void*>(0x007C7880, pPtfx, pBase + 1);
            void* p2 = Core::Hook::CallMethod<void*>(0x007C7880, pPtfx, pBase + 2);
            if (!p0 && !p1 && !p2)
                return &m_aFires[i];
        }
    }

    if (!bAllowReuse)
        return nullptr;

    for (int32_t i = 0; i < MAX_FIRES; ++i)
    {
        if ((m_aFlags[i] & SLOT_SCRIPT) == 0 && m_aFires[i].m_pEntity == nullptr)
        {
            m_aFires[i].Extinguish();
            return &m_aFires[i];
        }
    }

    return nullptr;
}

// ============================================================================
// 0x00A298A0 — CFire::Init
// ============================================================================
bool CFire::Init(
    bool                bActive,
    const FireMatrix34* pMat,
    bool                bInInterior,
    int32_t             fireType,
    CEntity*            pCulprit,
    uint32_t            materialId,
    bool                bIsScriptFire,
    uint32_t            maxGenerations,
    bool                bFromNetwork)
{
    CFireManager& mgr = CFireManager::Get();
    const int32_t idx = static_cast<int32_t>(this - mgr.m_aFires);

    if (!bActive)
    {
        mgr.m_aFlags[idx] &= ~CFireManager::SLOT_ACTIVE;
        return true;
    }

    const uint8_t* pMatInfoA = reinterpret_cast<const uint8_t*>(GetMaterialInfo(materialId));
    const float fBurnTime     = *reinterpret_cast<const float*>(pMatInfoA + 0x28);
    const uint8_t* pMatInfoB = reinterpret_cast<const uint8_t*>(GetMaterialInfo(materialId));
    const float fFlammability = *reinterpret_cast<const float*>(pMatInfoB + 0x24);
    const uint8_t* pMatInfoC = reinterpret_cast<const uint8_t*>(GetMaterialInfo(materialId));
    const float fBurnStrength = *reinterpret_cast<const float*>(pMatInfoC + 0x2C);

    m_Matrix.a.x = pMat->a.x; m_Matrix.a.y = pMat->a.y; m_Matrix.a.z = pMat->a.z;
    m_Matrix.b.x = pMat->b.x; m_Matrix.b.y = pMat->b.y; m_Matrix.b.z = pMat->b.z;
    m_Matrix.c.x = pMat->c.x; m_Matrix.c.y = pMat->c.y; m_Matrix.c.z = pMat->c.z;
    m_Matrix.d.x = pMat->d.x; m_Matrix.d.y = pMat->d.y; m_Matrix.d.z = pMat->d.z;

    m_pCulprit  = pCulprit;
    m_nFireType = fireType;
    m_pEntity   = nullptr;

    m_fMaxTime      = (static_cast<float>(NextMwcRand23()) * 0.00000004768372f + 0.80000001f) * fBurnTime;
    m_fCurrTime     = 0.0f;
    m_fCurrStrength = 0.0f;
    m_fMaxStrength  = (static_cast<float>(NextMwcRand23()) * 0.000000059604645f + 0.5f) * fBurnStrength;
    m_fGrowTime     = ((1.0f - fFlammability) * m_fMaxTime) * 0.69999999f;

    m_nGenerations    = 1;
    m_nMaxGenerations = static_cast<int16_t>(maxGenerations < mgr.m_nMaxGenerations ? maxGenerations : mgr.m_nMaxGenerations);
    m_nReportId       = -1;

    uint8_t& slotFlags = mgr.m_aFlags[idx];
    slotFlags |= CFireManager::SLOT_ACTIVE;
    if (bIsScriptFire)
        slotFlags |= CFireManager::SLOT_SCRIPT;
    else
        slotFlags &= ~CFireManager::SLOT_SCRIPT;

    // ASM 0x00A29A88..0x00A29ABA: bit 4 = bInInterior, bit 1 = bFromNetwork, bits 0/2/3 = 0
    const uint8_t packedBits = static_cast<uint8_t>(2u * ((static_cast<uint8_t>(bFromNetwork) & 1u) | (8u * (static_cast<uint8_t>(bInInterior) & 1u))));
    m_nFlags = (m_nFlags & 0xE0u) | packedBits;

    for (int32_t i = 0; i < 4; ++i)
        m_aPedLimbBurnThresholds[i] = static_cast<float>(NextMwcRand23()) * 0.000000017881391f + 0.85000002f;

    // ASM: lea ecx, [esi+84h]; push esi; call sub_CBBA00
    Core::Hook::CallMethod<void>(0x00CBBA00, &m_AudioEntity, this);
    return true;
}

// ============================================================================
// 0x00A29BC0 — CFireManager::Init
// ============================================================================
bool CFireManager::Init(int32_t /*initMode*/)
{
    FireMatrix34 dummyMat{};
    for (int32_t i = 0; i < MAX_FIRES; ++i)
        m_aFires[i].Init(false, &dummyMat, false, 0, nullptr, 0, false, 100u, false);

    m_nNumType3Fires  = 0;
    m_nMaxGenerations = 999999u;
    std::memset(m_aBurnGrid, 0, sizeof(m_aBurnGrid));

    Core::Hook::Call<void>(0x00CBB480);
    return true;
}

// ============================================================================
// 0x00A29C50 — CFireManager::CreateScorchMark
// NOTA: CPlayerInfo__FindPlayerPed adresi pakette verilmedigi icin
// orijinale delege edilir (hook kurulmaz).
// ============================================================================
void CFireManager::CreateScorchMark(const FireVec3* pPos, CEntity* pCulprit)
{
#if 0
    // Reversed body (pending CPlayerInfo__FindPlayerPed address):
    FireVec4 startPos;
    startPos.x = pPos->x;
    startPos.y = pPos->y;
    startPos.z = pPos->z + 0.050000001f;
    startPos.w = 0.0f;

    SGroundProbeResult probe;
    InitProbeResult(probe);

    if (Core::Hook::Call<bool>(0x00991E90, &startPos, startPos.z - 0.1f, 0, &probe, 6, 4))
    {
        struct SDecalDesc
        {
            void*    pEntity;      // +0x00
            uint8_t  pad04[0x0C];  // +0x04
            FireVec4 vPos;         // +0x10
            FireVec4 vNormal;      // +0x20
            FireVec3 vNegNormal;   // +0x30
            float    fW;           // +0x3C
            uint32_t nMaterialId;  // +0x40
            uint32_t nComponentId; // +0x44
            int32_t  nType;        // +0x48
            float    fSize;        // +0x4C
            uint8_t  bUnk50[3];    // +0x50
            uint8_t  pad53;
        } desc{};

        desc.pEntity      = Core::Hook::Call<void*>(0x00A72220, probe.pPhysInst);
        desc.vPos         = probe.vHitPos;
        desc.vNormal      = probe.vHitNormal;
        desc.vNegNormal.x = -0.0f - probe.vHitNormal.x;
        desc.vNegNormal.y = -0.0f - probe.vHitNormal.y;
        desc.vNegNormal.z = -0.0f - probe.vHitNormal.z;
        desc.fW           = startPos.w;
        desc.nMaterialId  = probe.nMaterialId;
        desc.nComponentId = probe.nComponentId;
        desc.nType        = 15;
        desc.fSize        = -1.0f;

        const bool bIsPlayer = (pCulprit == CPlayerInfo__FindPlayerPed(0));
        Core::Hook::CallMethod<void>(0x0092E9D0, &Core::StaticRef<uint8_t>(0x01544BE8), &desc, bIsPlayer);
    }
#else
    Core::Hook::CallMethod<void>(0x00A29C50, this, pPos, pCulprit);
#endif
}

// ============================================================================
// 0x00A29F40 — CFireManager::StartFire
// NOTA: CEntity__RegisterReference adresi pakette verilmedigi icin
// orijinale delege edilir (hook kurulmaz).
// ============================================================================
CFire* CFireManager::StartFire(
    const FireVec3* pPos,
    int32_t         fireType,
    CEntity*        pCulprit,
    bool            bIsScriptFire,
    uint32_t        maxGenerations,
    float           fDuration,
    float           fStrength,
    bool            bFromNetwork)
{
#if 0
    // Reversed body (pending CEntity__RegisterReference address;
    // note: fixes Hex-Rays missed ST(0) returns from sub_52E640):
    bool bDoGroundProbe = !bIsScriptFire;
    if (Core::Hook::Call<bool>(0x00462F90) && !Core::Hook::Call<bool>(0x00463000))
    {
        if (!bFromNetwork)
        {
            const uint16_t netId = Core::Hook::Call<uint16_t>(0x0095C640, pCulprit);
            Core::Hook::CallMethod<void>(
                0x004709E0,
                &Core::StaticRef<uint8_t>(0x018CF5C8),
                pPos,
                fireType,
                static_cast<uint32_t>(netId),
                bIsScriptFire,
                maxGenerations,
                fDuration,
                fStrength);
            return nullptr;
        }
        bDoGroundProbe = false;
    }

    FireVec4 firePos   = { pPos->x, pPos->y, pPos->z, 0.0f };
    FireVec4 normal    = { 0.0f, 0.0f, 1.0f, 0.0f };
    uint32_t matId     = 0;
    bool     bInterior = false;

    if (bDoGroundProbe)
    {
        FireVec4 probeStart = { pPos->x, pPos->y, pPos->z + 0.25f, 0.0f };
        SGroundProbeResult probe;
        InitProbeResult(probe);

        if (!Core::Hook::Call<bool>(0x00991E90, &probeStart, probeStart.z - 0.5f, 0, &probe, 6, 4))
            return nullptr;

        firePos = probe.vHitPos;

        if (fDuration == 0.0f)
        {
            const float fFlammability = *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(GetMaterialInfo(probe.nMaterialId)) + 0x24);
            // Raw ASM: call sub_52E640(0.0f, 1.0f); if (randVal > fFlammability) return nullptr;
            if (RandRange(0.0f, 1.0f) > fFlammability)
                return nullptr;
        }

        float fWaterZ = 0.0f;
        if (Core::Hook::Call<bool>(0x00941DF0, firePos.x, firePos.y, firePos.z, &fWaterZ, 6.0f, 20.0f, 0) &&
            fWaterZ > firePos.z)
        {
            uint8_t probe2[0x60];
            Core::Hook::CallMethod<void>(0x00425360, probe2);
            FireVec4 upStart = { firePos.x, firePos.y, firePos.z + 0.050000001f, 0.0f };
            const float upEndZ = ((fWaterZ - firePos.z) - 0.1f) + upStart.z;
            if (!Core::Hook::Call<bool>(0x00991E90, &upStart, upEndZ, 0, probe2, 6, 4))
                return nullptr;
        }

        matId = probe.nMaterialId;
        if ((matId & 0x1F0000u) != 0)
            bInterior = true;
        normal = probe.vHitNormal;
    }

    CFire* pFire = GetNextFreeFire(false, false);
    if (!pFire)
        return nullptr;

    FireMatrix34 mat;
    Core::Hook::Call<void>(0x00B1F2A0, &mat, &firePos, &normal, 0);
    pFire->Init(true, &mat, bInterior, fireType, pCulprit, matId, bIsScriptFire, maxGenerations, bFromNetwork);

    if (pCulprit)
        CEntity__RegisterReference(pCulprit, &pFire->m_pCulprit);

    if (bFromNetwork)
    {
        pFire->m_fMaxTime     = fDuration;
        pFire->m_fMaxStrength = fStrength;
        pFire->m_fGrowTime    = fDuration * 0.14f;
    }
    else if (fDuration > 0.0f)
    {
        pFire->m_fMaxTime     = RandRange(0.80000001f, 1.2f) * fDuration;
        pFire->m_fMaxStrength = RandRange(0.5f, 1.0f) * fStrength;
        pFire->m_fGrowTime    = pFire->m_fMaxTime * 0.14f;
    }

    CreateScorchMark(reinterpret_cast<const FireVec3*>(&firePos), pCulprit);

    if (Core::Hook::Call<bool>(0x00462F90) && Core::Hook::Call<bool>(0x00463000))
    {
        const uint16_t netId = Core::Hook::Call<uint16_t>(0x0095C640, pCulprit);
        Core::Hook::CallMethod<void>(
            0x00470C10,
            &Core::StaticRef<uint8_t>(0x018CF5C8),
            &firePos,
            fireType,
            static_cast<uint32_t>(netId),
            bIsScriptFire,
            maxGenerations,
            pFire->m_fMaxTime,
            pFire->m_fMaxStrength);
    }

    Core::Hook::Call<void>(0x00BC32F0, pFire);
    return pFire;
#else
    return Core::Hook::CallMethod<CFire*>(
        0x00A29F40, this, pPos, fireType, pCulprit, bIsScriptFire, maxGenerations, fDuration, fStrength, bFromNetwork);
#endif
}

// ============================================================================
// 0x00A2A450 — CFire::Spread
// ============================================================================
void CFire::Spread()
{
    FireVec3 pos;
    GetPosition(&pos);

    if (!m_pEntity)
    {
        const float rx = static_cast<float>(NextMwcRand23()) * 0.00000023841858f - 1.0f;
        const float ry = static_cast<float>(NextMwcRand23()) * 0.00000023841858f - 1.0f;
        const float lenSq = ry * ry + rx * rx;
        const float invLen = (lenSq == 0.0f) ? 0.0f : (1.0f / std::sqrt(lenSq));

        const float dx = invLen * rx;
        const float dy = invLen * ry;
        const float dz = invLen * 0.0f;
        const float dist = static_cast<float>(NextMwcRand23()) * 0.000000059604645f + 1.0f;

        FireVec3 curPos;
        GetPosition(&curPos);
        pos.x = curPos.x + dist * dx;
        pos.y = curPos.y + dist * dy;
        pos.z = curPos.z + dist * dz;
    }

    CFireManager& mgr = CFireManager::Get();
    const int32_t cellIdx = ((static_cast<int32_t>(pos.x) & 0x3F) << 6) + (static_cast<int32_t>(pos.y) & 0x3F);
    float& burnCell = mgr.m_aBurnGrid[cellIdx];

    if (burnCell == 0.0f && mgr.HasEnoughFreeFires())
    {
        CFire* pNew = mgr.StartFire(
            &pos,
            0,
            nullptr,
            false,
            static_cast<uint32_t>(static_cast<int32_t>(m_nMaxGenerations) - 1),
            0.0f,
            0.0f,
            false);
        if (pNew)
            burnCell = pNew->m_fMaxTime * 5.0f;
    }
}

// ============================================================================
// 0x00A2A640 — CFireManager::StartEntityFire
// NOTA: CEntity__AllocateStaticMatrix, CVehicle__IsPedOccupant ve
// CEntity__RegisterReference adresleri pakette verilmedigi icin
// orijinale delege edilir (hook kurulmaz).
// ============================================================================
CFire* CFireManager::StartEntityFire(
    CEntity*        pEntity,
    const FireVec3* pPos,
    const FireVec3* pNormal,
    uint32_t        materialId,
    CEntity*        pCulprit,
    int32_t         fireType,
    bool            bIsScriptFire,
    uint32_t        maxGenerations,
    float           fDuration,
    float           fStrength,
    bool            bFromNetwork)
{
#if 0
    // Reversed body (pending CEntity__AllocateStaticMatrix, CVehicle__IsPedOccupant,
    // CEntity__RegisterReference addresses):
    if (pCulprit && (EntityFlags2(pCulprit) & 0x3C0u) != 0xC0u)
        pCulprit = nullptr;

    if (fireType == 3 && m_nNumType3Fires >= 4)
        return nullptr;

    // Network friendly-fire check
    if (Core::Hook::Call<bool>(0x00462F90) && Core::StaticRef<int32_t>(0x01088F8C) == 0)
    {
        uint8_t* pTargetPed  = (pEntity && (EntityFlags2(pEntity) & 0x3C0u) == 0xC0u) ? reinterpret_cast<uint8_t*>(pEntity) : nullptr;
        uint8_t* pCulpritPed = (pCulprit && (EntityFlags2(pCulprit) & 0x3C0u) == 0xC0u) ? reinterpret_cast<uint8_t*>(pCulprit) : nullptr;
        if (pTargetPed && pTargetPed[0x219] && pCulpritPed && pCulpritPed[0x219])
        {
            uint8_t* pInfoA = *reinterpret_cast<uint8_t**>(pCulpritPed + 0x228);
            uint8_t* pInfoB = *reinterpret_cast<uint8_t**>(pTargetPed + 0x228);
            const int32_t teamA = pInfoA ? *reinterpret_cast<int32_t*>(pInfoA + 0x574) : -1;
            const int32_t teamB = pInfoB ? *reinterpret_cast<int32_t*>(pInfoB + 0x574) : -1;
            if (teamA == teamB && teamA != -1)
                return nullptr;
        }
    }

    if (fireType == 3)
    {
        uint8_t* pEntBytes = reinterpret_cast<uint8_t*>(pEntity);
        const float seedNorm = static_cast<float>(pEntBytes[0x2C]) * 0.0039215689f;
        if (Core::Hook::CallMethod<bool>(0x00C79E90, &Core::StaticRef<uint8_t>(0x01706EB0), pEntity))
        {
            fDuration = seedNorm * 15.0f + 30.0f;
        }
        else
        {
            const int32_t vehType = *reinterpret_cast<int32_t*>(pEntBytes + 0x1354);
            if (vehType == 0 || vehType == 2)
                fDuration = seedNorm * 20.0f + 25.0f;
            else if (vehType == 1)
                fDuration = seedNorm * 20.0f + 15.0f;
            else if (vehType == 4)
                fDuration = seedNorm * 15.0f + 30.0f;
        }
    }

    if (Core::Hook::Call<bool>(0x00462F90) && !Core::Hook::Call<bool>(0x00463000) && !bFromNetwork)
    {
        if (fDuration <= 0.0f)
        {
            if (CFire* pTmp = GetNextFreeFire(false, true))
            {
                FireMatrix34 ident{};
                ident.a.x = 1.0f; ident.b.y = 1.0f; ident.c.z = 1.0f;
                pTmp->Init(true, &ident, false, fireType, pCulprit, materialId, bIsScriptFire, maxGenerations, false);
                fDuration = pTmp->m_fMaxTime;
                fStrength = pTmp->m_fGrowTime; // ASM 0x00A2A899: [edi+5Ch]
                pTmp->Extinguish();
            }
        }
        const uint16_t entId = Core::Hook::Call<uint16_t>(0x0095C640, pEntity);
        const uint16_t culId = Core::Hook::Call<uint16_t>(0x0095C640, pCulprit);
        Core::Hook::CallMethod<void>(
            0x00470AF0,
            &Core::StaticRef<uint8_t>(0x018CF5C8),
            static_cast<uint32_t>(entId),
            static_cast<uint32_t>(culId),
            bIsScriptFire,
            maxGenerations,
            fDuration,
            fStrength);
        return nullptr;
    }

    uint8_t* pEntBytes = reinterpret_cast<uint8_t*>(pEntity);
    const uint32_t flags2 = EntityFlags2(pEntity);
    const uint32_t entType = (flags2 >> 6) & 0xF;
    if (entType == 3)
    {
        if ((flags2 & 0x200000u) != 0)
            return nullptr;
        const uint32_t physFlags = *reinterpret_cast<uint32_t*>(pEntBytes + 0x118);
        if ((physFlags & 0x80u) != 0 || (physFlags & 0x400u) != 0)
            return nullptr;
    }
    else if (entType == 2)
    {
        const uint32_t physFlags = *reinterpret_cast<uint32_t*>(pEntBytes + 0x118);
        if ((physFlags & 0x80u) != 0 || (physFlags & 0x400u) != 0)
            return nullptr;
    }
    else if (entType != 4)
    {
        return nullptr;
    }

    CFire* pFire = GetNextFreeFire(false, true);
    if (!pFire)
        return nullptr;

    FireMatrix34 worldMat, invEntMat, localMat;
    Core::Hook::Call<void>(0x00B1F2A0, &worldMat, pPos, pNormal, 0);

    void*& pEntMat = *reinterpret_cast<void**>(pEntBytes + 0x20);
    if (!pEntMat)
    {
        CEntity__AllocateStaticMatrix(pEntity);
        Core::Hook::CallMethod<void>(0x009E9440, pEntBytes + 0x10, pEntMat);
    }
    Core::Hook::CallMethod<void>(0x00441ED0, &invEntMat, pEntMat);
    Core::Hook::CallMethod<void>(0x00513A00, &invEntMat);
    Core::Hook::CallMethod<void>(0x00441ED0, &localMat, &worldMat);
    Core::Hook::CallMethod<void>(0x00513430, &localMat, &invEntMat);

    pFire->Init(true, &localMat, false, fireType, pCulprit, materialId, bIsScriptFire, maxGenerations, bFromNetwork);

    if (entType == 3)
    {
        if (pCulprit && (EntityFlags2(pCulprit) & 0x3C0u) == 0xC0u)
        {
            uint8_t* pPedType = *reinterpret_cast<uint8_t**>(pEntBytes + 0x21C);
            const int32_t crimeType = (*reinterpret_cast<int32_t*>(pPedType + 0x12C) == 2) ? 19 : 18;
            Core::Hook::Call<void>(0x00AB3B60, crimeType, pEntity, pCulprit);
        }
    }
    else if ((entType == 2 || entType == 4) && pCulprit && (EntityFlags2(pCulprit) & 0x3C0u) == 0xC0u)
    {
        if (entType != 2 || !CVehicle__IsPedOccupant(reinterpret_cast<CVehicle*>(pEntity), reinterpret_cast<CPed*>(pCulprit)))
            Core::Hook::Call<void>(0x00AB3B60, 20, pEntity, pCulprit);
    }

    EntityFlags2(pEntity) |= 0x200000u;

    if (bFromNetwork)
    {
        pFire->m_fMaxTime     = fDuration;
        pFire->m_fMaxStrength = fStrength;
        pFire->m_fGrowTime    = fDuration * 0.14f;
    }
    else if (fDuration > 0.0f)
    {
        pFire->m_fMaxTime     = RandRange(0.80000001f, 1.2f) * fDuration;
        pFire->m_fMaxStrength = RandRange(0.5f, 1.0f) * fStrength;
        pFire->m_fGrowTime    = pFire->m_fMaxTime * 0.14f;
    }

    if (fireType == 3)
        pFire->m_fGrowTime = 0.0f;

    pFire->m_pEntity = pEntity;
    CEntity__RegisterReference(pEntity, &pFire->m_pEntity);
    pFire->m_nFlags |= CFire::FLAG_ATTACHED_TO_ENTITY;

    if (pCulprit)
        CEntity__RegisterReference(pCulprit, &pFire->m_pCulprit);

    if (Core::Hook::Call<bool>(0x00462F90) && Core::Hook::Call<bool>(0x00463000))
    {
        const uint16_t entId = Core::Hook::Call<uint16_t>(0x0095C640, pEntity);
        const uint16_t culId = Core::Hook::Call<uint16_t>(0x0095C640, pCulprit);
        Core::Hook::CallMethod<void>(
            0x00470D20,
            &Core::StaticRef<uint8_t>(0x018CF5C8),
            static_cast<uint32_t>(entId),
            static_cast<uint32_t>(culId),
            bIsScriptFire,
            maxGenerations,
            pFire->m_fMaxTime,
            pFire->m_fMaxStrength);
    }

    if ((EntityFlags2(pEntity) & 0x3C0u) == 0xC0u)
        Core::Hook::Call<void>(0x00BC32F0, pFire);

    return pFire;
#else
    return Core::Hook::CallMethod<CFire*>(
        0x00A2A640,
        this,
        pEntity,
        pPos,
        pNormal,
        materialId,
        pCulprit,
        fireType,
        bIsScriptFire,
        maxGenerations,
        fDuration,
        fStrength,
        bFromNetwork);
#endif
}

// ============================================================================
// 0x00A2AB80 — CFireManager::StartScriptFire
// ============================================================================
int32_t CFireManager::StartScriptFire(const FireVec3* pPos, CEntity* pEntity, uint32_t maxGenerations, float fDuration, float fStrength)
{
    CFire* pFire = nullptr;
    if (pEntity)
    {
        if ((EntityFlags2(pEntity) & 0x3C0u) != 0xC0u)
            return -1;

        ExtinguishEntityFires(pEntity);
        const FireVec3 upVec = { 0.0f, 0.0f, 1.0f };
        const uint32_t matId = GetMaterialIdByName("BUTTOCKS");
        pFire = StartEntityFire(pEntity, pPos, &upVec, matId, nullptr, 0, true, maxGenerations, fDuration, fStrength, false);
    }
    else
    {
        pFire = StartFire(pPos, 0, nullptr, true, maxGenerations, fDuration, fStrength, false);
    }

    if (!pFire)
        return -1;

    const int32_t fireIdx   = static_cast<int32_t>(pFire - m_aFires);
    const int32_t handle    = Core::Hook::Call<int32_t>(0x00808780, fireIdx, 5);
    const int32_t threadId  = Core::Hook::Call<int32_t>(0x00804230);
    void*         pScriptMgr = Core::StaticRef<void*>(0x01544AD0);
    Core::Hook::CallMethod<void>(0x00926C60, pScriptMgr, handle, 6, threadId, 0, 0);
    return handle;
}

// ============================================================================
// 0x00A2AD50 — CFire::CheckPedInFire
// ============================================================================
void __cdecl CFire::CheckPedInFire(CPed* pPed, const FireVec3* pFirePos, float fRadius, CEntity* pCulprit)
{
    if (!pPed)
        return;

    uint8_t* pPedBytes = reinterpret_cast<uint8_t*>(pPed);
    const uint32_t physFlags = *reinterpret_cast<uint32_t*>(pPedBytes + 0x118);
    if ((physFlags & 0x80u) != 0 || (physFlags & 0x400u) != 0)
        return;

    const uint8_t* pUnk6C = *reinterpret_cast<const uint8_t* const*>(pPedBytes + 0x6C);
    if (pUnk6C && pUnk6C[0x0E] != 0)
        return;

    if ((pPedBytes[0x26C] & 4u) != 0)
    {
        const uint8_t* pVeh = *reinterpret_cast<const uint8_t* const*>(pPedBytes + 0xB40);
        if (!pVeh || *reinterpret_cast<const int32_t*>(pVeh + 0x1354) != 1)
            return;
    }

    if ((EntityFlags2(pPed) & 0x200000u) != 0)
        return;

    const uint16_t flags1E2 = *reinterpret_cast<uint16_t*>(pPedBytes + 0x1E2);
    if ((flags1E2 & 0xFu) >= 2u && (flags1E2 & 0x1000u) == 0)
        return;

    const FireMatrix34* pMat = *reinterpret_cast<const FireMatrix34* const*>(pPedBytes + 0x20);
    const float dx = pMat->d.x - pFirePos->x;
    const float dy = pMat->d.y - pFirePos->y;
    const float dz = pMat->d.z - pFirePos->z;

    if (Core::Hook::Call<float>(0x00424C00, dz) >= 1.12f)
        return;

    const float thresh = fRadius + 0.25f;
    if (thresh * thresh <= (dy * dy + dx * dx))
        return;

    // ASM: if (pPedBytes[0x219]) nullsub_9(pPed); (no-op)

    const FireVec3 upVec = { 0.0f, 0.0f, 1.0f };
    const uint32_t matId = GetMaterialIdByName("BUTTOCKS");
    const FireVec3* pPedPos = reinterpret_cast<const FireVec3*>(&(*reinterpret_cast<const FireMatrix34* const*>(pPedBytes + 0x20))->d);
    CFireManager::Get().StartEntityFire(
        reinterpret_cast<CEntity*>(pPed),
        pPedPos,
        &upVec,
        matId,
        pCulprit,
        0,
        false,
        5u,
        0.0f,
        0.0f,
        false);
}

// ============================================================================
// 0x00A2AF00 — CFire::DamageAndIgniteObject
// NOTA: CEntity__Process2dEffectsPtfx adresi pakette verilmedigi icin
// orijinale delege edilir (hook kurulmaz).
// ============================================================================
void __cdecl CFire::DamageAndIgniteObject(CEntity* pObject, const FireVec3* pFirePos, float fStrength, CEntity* pCulprit)
{
#if 0
    // Reversed body (pending CEntity__Process2dEffectsPtfx address):
    using GetHealthFn = float(__thiscall*)(CEntity*);
    void** vtbl = *reinterpret_cast<void***>(pObject);
    if (reinterpret_cast<GetHealthFn>(vtbl[63])(pObject) > 0.0f)
    {
        const FireVec3 upVec = { 0.0f, 0.0f, 1.0f };
        const float dmg = ((fStrength * 4.0f) * GetTimeStep()) * 2000.0f;
        Core::Hook::CallMethod<void>(0x008DF8D0, pObject, dmg, pFirePos, &upVec, pCulprit, 5);

        vtbl = *reinterpret_cast<void***>(pObject);
        if (reinterpret_cast<GetHealthFn>(vtbl[63])(pObject) <= 0.0f)
            CEntity__Process2dEffectsPtfx(pObject);
    }

    SGroundProbeResult probe;
    InitProbeResult(probe);

    const float rx = static_cast<float>(NextMwcRand23()) * 0.00000011920929f - 0.5f;
    const float ry = static_cast<float>(NextMwcRand23()) * 0.00000011920929f - 0.5f;
    FireVec4 startPos = { pFirePos->x + rx, pFirePos->y + ry, pFirePos->z - 0.1f, 0.0f };
    const float endZ = pFirePos->z + 0.5f;

    void* pPhysInst = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(pObject) + 0x38);
    if (Core::Hook::Call<bool>(0x00991E90, &startPos, endZ, 0, &probe, 0x80, 4) &&
        probe.pPhysInst == pPhysInst &&
        CFireManager::Get().GetDistanceToClosestEntityFire(pObject, reinterpret_cast<const FireVec3*>(&probe.vHitPos)) > 1.0f)
    {
        CFireManager::Get().StartEntityFire(
            pObject,
            reinterpret_cast<const FireVec3*>(&probe.vHitPos),
            reinterpret_cast<const FireVec3*>(&probe.vHitNormal),
            probe.nMaterialId,
            pCulprit,
            0,
            false,
            5u,
            0.0f,
            0.0f,
            false);
    }
#else
    Core::Hook::Call<void>(0x00A2AF00, pObject, pFirePos, fStrength, pCulprit);
#endif
}

// ============================================================================
// 0x00A2B1C0 — CFire::FireSpreadEntityCallback
// ============================================================================
bool __cdecl CFire::FireSpreadEntityCallback(CEntity* pEntity, CFire* pFire)
{
    FireVec3 pos;
    pFire->GetPosition(&pos);

    const uint32_t type = EntityType(pEntity);
    if (type == 3)
        CheckPedInFire(reinterpret_cast<CPed*>(pEntity), &pos, 0.25f, pFire->m_pCulprit);
    else if (type == 2)
        DamageVehicle(reinterpret_cast<CVehicle*>(pEntity), &pos, 0.25f, pFire->m_pCulprit, false);
    else if (type == 4)
        DamageAndIgniteObject(pEntity, &pos, 0.25f, pFire->m_pCulprit);

    return true;
}

// ============================================================================
// 0x00A2B260 — CFire::WorldFireEntityCallback
// ============================================================================
bool __cdecl CFire::WorldFireEntityCallback(CEntity* pEntity, void* pSearchSphere)
{
    SWorldSphereQueryData sphereData;
    Core::Hook::CallMethod<void>(0x0052A0E0, pSearchSphere, &sphereData);

    const uint32_t type = EntityType(pEntity);
    if (type == 3)
        CheckPedInFire(reinterpret_cast<CPed*>(pEntity), &sphereData.vPos, sphereData.fRadius, nullptr);
    else if (type == 2)
        DamageVehicle(reinterpret_cast<CVehicle*>(pEntity), &sphereData.vPos, sphereData.fRadius, nullptr, true);
    else if (type == 4)
        DamageAndIgniteObject(pEntity, &sphereData.vPos, sphereData.fRadius, nullptr);

    return true;
}

// ============================================================================
// 0x00A2B400 — CFire::Update
// ============================================================================
void CFire::Update(float fTimeStep)
{
    CFireManager& mgr = CFireManager::Get();
    const int32_t idx = static_cast<int32_t>(this - mgr.m_aFires);
    uint8_t& slotFlags = mgr.m_aFlags[idx];

    if ((m_nFlags & FLAG_BEING_EXTINGUISHED) != 0)
    {
        m_fCurrTime += fTimeStep * 5.0f;
        m_nFlags &= ~FLAG_BEING_EXTINGUISHED;
    }
    else if ((slotFlags & CFireManager::SLOT_SCRIPT) == 0)
    {
        m_fCurrTime += fTimeStep;
    }

    bool bShouldExtinguish = false;
    if ((slotFlags & CFireManager::SLOT_SCRIPT) == 0)
    {
        const float maxDistSq = (m_nFireType == 3) ? 10000.0f : 3600.0f;
        FireVec3 pos;
        GetPosition(&pos);
        if (Core::Hook::Call<float>(0x00B1E4C0, &pos) > maxDistSq)
            bShouldExtinguish = true;
    }

    if (((m_nFlags & FLAG_ATTACHED_TO_ENTITY) != 0 && !m_pEntity) ||
        m_fCurrTime > m_fMaxTime ||
        bShouldExtinguish)
    {
        Extinguish();
        return;
    }

    bool bCheckWaterSubmerge = false;
    if (m_pEntity)
    {
        uint8_t* pEnt = reinterpret_cast<uint8_t*>(m_pEntity);
        EntityFlags2(m_pEntity) |= 0x200000u;

        const uint32_t type = EntityType(m_pEntity);
        if (type == 3)
        {
            if ((pEnt[0x26C] & 4u) != 0)
            {
                uint8_t* pVeh = *reinterpret_cast<uint8_t**>(pEnt + 0xB40);
                if (pVeh)
                {
                    const int16_t modelIdx = *reinterpret_cast<int16_t*>(pVeh + 0x2E);
                    if (modelIdx != Core::StaticRef<int32_t>(0x012308EC) &&
                        *reinterpret_cast<int32_t*>(pVeh + 0x1350) == 0 &&
                        !Core::Hook::CallMethod<bool>(0x004443C0, pVeh))
                    {
                        using GetHealthFn = float(__thiscall*)(void*);
                        using SetHealthFn = void(__thiscall*)(void*, float, int32_t);
                        void** vtbl = *reinterpret_cast<void***>(pVeh);
                        if (reinterpret_cast<GetHealthFn>(vtbl[63])(pVeh) > 75.0f)
                        {
                            void* pVehCur = *reinterpret_cast<void**>(pEnt + 0xB40);
                            void** vtblCur = *reinterpret_cast<void***>(pVehCur);
                            reinterpret_cast<SetHealthFn>(vtblCur[61])(pVehCur, 75.0f, 0);
                        }
                    }
                }
            }
            else if (pEnt[0x219] == 0 && Core::Hook::CallMethod<bool>(0x00444410, pEnt))
            {
                *reinterpret_cast<uint32_t*>(pEnt + 0x118) |= 0x10000u;
            }
            bCheckWaterSubmerge = (pEnt[0x118] & 1u) != 0;
        }
        else if (type == 2)
        {
            bCheckWaterSubmerge = (pEnt[0x118] & 1u) != 0;
        }

        if ((EntityFlags2(m_pEntity) & 0x3C0u) == 0xC0u && m_nReportId != -1)
            Core::Hook::Call<void>(0x00BC3210, this);

        // Sync FLAG_IN_INTERIOR (bit 4) from entity->m_nFlags1 bit 27 (+0x24)
        const uint8_t entInteriorBit = static_cast<uint8_t>((*reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(m_pEntity) + 0x24) >> 27) << 4);
        m_nFlags ^= (m_nFlags ^ entInteriorBit) & FLAG_IN_INTERIOR;
    }

    FireVec3 worldPos;
    GetPosition(&worldPos);

    if (m_pEntity && bCheckWaterSubmerge)
    {
        float fWaterZ = 0.0f;
        if (Core::Hook::Call<bool>(0x00946870, worldPos.x, worldPos.y, worldPos.z, &fWaterZ, 1, 0, 0, 6.0f, 20.0f, 0) &&
            fWaterZ > worldPos.z)
        {
            Extinguish();
            return;
        }
    }

    FireVec3 localPos = { m_Matrix.d.x, m_Matrix.d.y, m_Matrix.d.z };
    Core::Hook::Call<void>(0x00987730, 26, &localPos, m_pEntity, 0, 0, 0.0f);

    const float decayStart = m_fMaxTime * 0.69999999f;
    if ((slotFlags & CFireManager::SLOT_SCRIPT) != 0)
    {
        m_fCurrStrength = m_fMaxStrength;
    }
    else if (m_fCurrTime > decayStart)
    {
        m_fCurrStrength = (1.0f - (m_fCurrTime - decayStart) / (m_fMaxTime - decayStart)) * m_fMaxStrength;
    }
    else if (m_fGrowTime > m_fCurrTime)
    {
        m_fCurrStrength = (m_fCurrTime / m_fGrowTime) * m_fMaxStrength;
    }
    else
    {
        m_fCurrStrength = m_fMaxStrength;
    }

    if (m_pEntity && (EntityFlags2(m_pEntity) & 0x3C0u) == 0xC0u)
    {
        TriggerPedFireVfx();
    }
    else if (m_pEntity && (EntityFlags2(m_pEntity) & 0x3C0u) == 0x80u && m_nFireType == 3)
    {
        Core::Hook::CallMethod<void>(0x00CC6640, GetVfxFireMgr(), this);
    }
    else
    {
        Core::Hook::CallMethod<void>(0x00CC6280, GetVfxFireMgr(), this);
    }

    if ((m_nFlags & FLAG_NO_SPREAD_NETWORK) == 0 && m_nMaxGenerations > 0)
    {
        // Raw ASM: call sub_52E640(0.0f, 1.0f); if (0.015f > randVal) Spread();
        if (RandRange(0.0f, 1.0f) < 0.015f)
            Spread();
    }

    const uint32_t frameCounter = Core::StaticRef<uint32_t>(0x011DDF38);
    if (((reinterpret_cast<uintptr_t>(this) + frameCounter) % 31u) == 0)
    {
        FireVec3 curPos;
        GetPosition(&curPos);

        SFireSearchSphere sphere{};
        sphere.x      = curPos.x;
        sphere.y      = curPos.y;
        sphere.z      = curPos.z;
        sphere.radius = 0.25f;
        Core::Hook::Call<void>(0x0081B4A0, &sphere, &CFire::FireSpreadEntityCallback, this, 0x1C, 0x0F);
    }

    // ASM: lea ecx, [esi+84h];
// ASM: lea ecx, [esi+84h]; push fTimeStep; push esi; call sub_CBBC30
    Core::Hook::CallMethod<void>(0x00CBBC30, &m_AudioEntity, this, fTimeStep);
    m_nFlags &= ~FLAG_UNK_04;
}

// ============================================================================
// STL Introsort / Heapsort / Insertion sort helpers (CFire* by m_fDistSqToCam)
// ============================================================================
namespace FireSort
{
    // 0x00A297F0
    CFire** __cdecl UnguardedLinearInsert(CFire** pLast, CFire* pVal, int32_t /*pred*/)
    {
        const float valKey = pVal->m_fDistSqToCam;
        CFire** pNext = pLast - 1;
        while ((*pNext)->m_fDistSqToCam > valKey)
        {
            *pLast = *pNext;
            pLast = pNext;
            --pNext;
        }
        *pLast = pVal;
        return pNext;
    }

    // 0x00A29830
    void __cdecl PushHeap(CFire** pFirst, int32_t holeIdx, int32_t topIdx, CFire* pVal, int32_t /*pred*/)
    {
        int32_t parent = (holeIdx - 1) / 2;
        if (holeIdx > topIdx)
        {
            const float valKey = pVal->m_fDistSqToCam;
            do
            {
                CFire* pParent = pFirst[parent];
                if (valKey <= pParent->m_fDistSqToCam)
                    break;
                pFirst[holeIdx] = pParent;
                holeIdx = parent;
                parent = (parent - 1) / 2;
            }
            while (holeIdx > topIdx);
        }
        pFirst[holeIdx] = pVal;
    }

    // 0x00A29E80
    void __cdecl UnguardedInsertionSort(CFire** pFirst, CFire** pLast, int32_t /*unusedTag*/, int32_t pred)
    {
        for (CFire** p = pFirst; p != pLast; ++p)
            UnguardedLinearInsert(p, *p, pred);
    }

    // 0x00A29EB0
    void __cdecl AdjustHeap(CFire** pFirst, int32_t holeIdx, int32_t len, CFire* pVal, int32_t pred)
    {
        const int32_t topIdx = holeIdx;
        int32_t secondChild = 2 * holeIdx + 2;
        while (secondChild < len)
        {
            if (pFirst[secondChild - 1]->m_fDistSqToCam > pFirst[secondChild]->m_fDistSqToCam)
                --secondChild;
            pFirst[holeIdx] = pFirst[secondChild];
            holeIdx = secondChild;
            secondChild = 2 * secondChild + 2;
        }
        if (secondChild == len)
        {
            pFirst[holeIdx] = pFirst[secondChild - 1];
            holeIdx = secondChild - 1;
        }
        PushHeap(pFirst, holeIdx, topIdx, pVal, pred);
    }

    // 0x00A2A3F0
    void __cdecl MakeHeapImpl(CFire** pFirst, CFire** pLast, int32_t pred)
    {
        const int32_t len = static_cast<int32_t>(pLast - pFirst);
        if (len < 2)
            return;

        int32_t parent = (len - 2) / 2;
        for (;;)
        {
            AdjustHeap(pFirst, parent, len, pFirst[parent], pred);
            if (parent == 0)
                break;
            --parent;
        }
    }

    // 0x00A2ACB0
    CFire** __cdecl UnguardedPartition(CFire** pFirst, CFire** pLast, CFire* pPivot, int32_t /*pred*/)
    {
        const float pivotKey = pPivot->m_fDistSqToCam;
        for (;;)
        {
            while (pivotKey > (*pFirst)->m_fDistSqToCam)
                ++pFirst;

            do
            {
                --pLast;
            }
            while ((*pLast)->m_fDistSqToCam > pivotKey);

            if (pFirst >= pLast)
                return pFirst;

            CFire* pTmp = *pFirst;
            *pFirst = *pLast;
            *pLast = pTmp;
            ++pFirst;
        }
    }

    // 0x00A2AD00
    void __cdecl MakeHeap(CFire** pFirst, CFire** pLast, int32_t pred)
    {
        MakeHeapImpl(pFirst, pLast, pred);
    }

    // 0x00A2AD20
    void __cdecl PopHeap(CFire** pFirst, CFire** pLast, int32_t pred)
    {
        CFire* pVal = *(pLast - 1);
        *(pLast - 1) = *pFirst;
        AdjustHeap(pFirst, 0, static_cast<int32_t>((pLast - pFirst) - 1), pVal, pred);
    }

    // 0x00A2B140
    void __cdecl InsertionSort(CFire** pFirst, CFire** pLast, int32_t /*unusedTag*/, int32_t pred)
    {
        if (pFirst == pLast)
            return;

        for (CFire** pCur = pFirst + 1; pCur != pLast; ++pCur)
        {
            CFire* pVal = *pCur;
            if ((*pFirst)->m_fDistSqToCam > pVal->m_fDistSqToCam)
            {
                const ptrdiff_t count = pCur - pFirst;
                if (count > 0)
                    std::memmove(pFirst + 1, pFirst, static_cast<size_t>(count) * sizeof(CFire*));
                *pFirst = pVal;
            }
            else
            {
                UnguardedLinearInsert(pCur, pVal, pred);
            }
        }
    }

    // 0x00A2B310
    void __cdecl FinalInsertionSort(CFire** pFirst, CFire** pLast, int32_t pred)
    {
        if ((pLast - pFirst) > 16)
        {
            InsertionSort(pFirst, pFirst + 16, 0, pred);
            UnguardedInsertionSort(pFirst + 16, pLast, 0, pred);
        }
        else
        {
            InsertionSort(pFirst, pLast, 0, pred);
        }
    }

    // 0x00A2B360
    void __cdecl PartialSortImpl(CFire** pFirst, CFire** pMiddle, CFire** pLast, int32_t /*unusedTag*/, int32_t pred)
    {
        MakeHeap(pFirst, pMiddle, pred);
        const int32_t heapLen = static_cast<int32_t>(pMiddle - pFirst);

        for (CFire** pCur = pMiddle; pCur < pLast; ++pCur)
        {
            if ((*pFirst)->m_fDistSqToCam > (*pCur)->m_fDistSqToCam)
            {
                CFire* pVal = *pCur;
                *pCur = *pFirst;
                AdjustHeap(pFirst, 0, heapLen, pVal, pred);
            }
        }

        for (CFire** pEnd = pMiddle; (pEnd - pFirst) > 1; --pEnd)
            PopHeap(pFirst, pEnd, pred);
    }

    // 0x00A2B840
    void __cdecl PartialSort(CFire** pFirst, CFire** pMiddle, CFire** pLast, int32_t pred)
    {
        PartialSortImpl(pFirst, pMiddle, pLast, 0, pred);
    }

    // 0x00A2B860
    void __cdecl IntrosortLoop(CFire** pFirst, CFire** pLast, int32_t /*unusedTag*/, int32_t depthLimit, int32_t pred)
    {
        while ((pLast - pFirst) > 16)
        {
            if (depthLimit == 0)
            {
                PartialSort(pFirst, pLast, pLast, pred);
                return;
            }
            --depthLimit;

            const ptrdiff_t count = pLast - pFirst;
            CFire** pMid  = pFirst + (count / 2);
            CFire** pBack = pLast - 1;

            const float kFirst = (*pFirst)->m_fDistSqToCam;
            const float kMid   = (*pMid)->m_fDistSqToCam;
            const float kBack  = (*pBack)->m_fDistSqToCam;

            CFire** pPivotSlot = pMid;
            if (kMid > kFirst)
            {
                if (kBack <= kMid)
                    pPivotSlot = (kBack > kFirst) ? pBack : pFirst;
            }
            else
            {
                if (kBack > kFirst)
                    pPivotSlot = pFirst;
                else if (kBack > kMid)
                    pPivotSlot = pBack;
            }

            CFire** pCut = UnguardedPartition(pFirst, pLast, *pPivotSlot, pred);
            IntrosortLoop(pCut, pLast, 0, depthLimit, pred);
            pLast = pCut;
        }
    }

    // 0x00A2B930
    void __cdecl Sort(CFire** pFirst, CFire** pLast, int32_t pred)
    {
        if (pFirst == pLast)
            return;

        int32_t n = static_cast<int32_t>(pLast - pFirst);
        int32_t lg = 0;
        while (n != 1)
        {
            n >>= 1;
            ++lg;
        }
        IntrosortLoop(pFirst, pLast, 0, 2 * lg, pred);
        FinalInsertionSort(pFirst, pLast, pred);
    }
}

// ============================================================================
// Hook Installation
// ============================================================================
void CFireManager::InstallHooks()
{
    // Delegated (harici sembol adresleri pakette yok — sonsuz ozyineleme olmamasi icin hook kapali):
    // 0x00A28D80 — CFire::Extinguish            (eksik: CEntity__CleanUpOldReference)
    // 0x00A28E00 — CFire::GetPosition           (eksik: CEntity__AllocateStaticMatrix)
    // 0x00A29C50 — CFireManager::CreateScorchMark (eksik: CPlayerInfo__FindPlayerPed)
    // 0x00A29F40 — CFireManager::StartFire      (eksik: CEntity__RegisterReference)
    // 0x00A2A640 — CFireManager::StartEntityFire (eksik: CEntity__AllocateStaticMatrix, CVehicle__IsPedOccupant, CEntity__RegisterReference)
    // 0x00A2AF00 — CFire::DamageAndIgniteObject (eksik: CEntity__Process2dEffectsPtfx)

    Core::Hook::Install(0x00A28F10, &CFire::DamageVehicle);
    Core::Hook::Install(0x00A29020, &CFire::TriggerPedFireVfx);
    Core::Hook::Install(0x00A290F0, &CFireManager::ExtinguishAllFires);
    Core::Hook::Install(0x00A29120, &CFireManager::Shutdown);
    Core::Hook::Install(0x00A29130, &CFireManager::ExtinguishPoint);
    Core::Hook::Install(0x00A291E0, &CFireManager::ExtinguishPointWithWater);
    Core::Hook::Install(0x00A292B0, &CFireManager::ExtinguishEntityFires);
    Core::Hook::Install(0x00A292F0, &CFireManager::GetFire);
    Core::Hook::Install(0x00A29310, &CFireManager::HasEnoughFreeFires);
    Core::Hook::Install(0x00A29340, &CFireManager::GetNumberOfFiresInRange);
    Core::Hook::Install(0x00A293E0, &CFireManager::GetNumberOfFiresInArea);
    Core::Hook::Install(0x00A29480, &CFireManager::GetClosestFire);
    Core::Hook::Install(0x00A29570, &CFireManager::GetEntityFire);
    Core::Hook::Install(0x00A295C0, &CFireManager::GetDistanceToClosestEntityFire);
    Core::Hook::Install(0x00A29680, &CFireManager::RemoveScriptFire);
    Core::Hook::Install(0x00A296B0, &CFireManager::ReleaseScriptFire);
    Core::Hook::Install(0x00A296D0, &CFireManager::GetScriptFireCoords);
    Core::Hook::Install(0x00A29700, &CFireManager::IsScriptFireExtinguished);
    Core::Hook::Install(0x00A29710, &CFireManager::GetNextFreeFire);
    Core::Hook::Install(0x00A297F0, &FireSort::UnguardedLinearInsert);
    Core::Hook::Install(0x00A29830, &FireSort::PushHeap);
    Core::Hook::Install(0x00A298A0, &CFire::Init);
    Core::Hook::Install(0x00A29BC0, &CFireManager::Init);
    Core::Hook::Install(0x00A29E80, &FireSort::UnguardedInsertionSort);
    Core::Hook::Install(0x00A29EB0, &FireSort::AdjustHeap);
    Core::Hook::Install(0x00A2A3F0, &FireSort::MakeHeapImpl);
    Core::Hook::Install(0x00A2A450, &CFire::Spread);
    Core::Hook::Install(0x00A2AB80, &CFireManager::StartScriptFire);
    Core::Hook::Install(0x00A2ACB0, &FireSort::UnguardedPartition);
    Core::Hook::Install(0x00A2AD00, &FireSort::MakeHeap);
    Core::Hook::Install(0x00A2AD20, &FireSort::PopHeap);
    Core::Hook::Install(0x00A2AD50, &CFire::CheckPedInFire);
    Core::Hook::Install(0x00A2B140, &FireSort::InsertionSort);
    Core::Hook::Install(0x00A2B1C0, &CFire::FireSpreadEntityCallback);
    Core::Hook::Install(0x00A2B260, &CFire::WorldFireEntityCallback);
    Core::Hook::Install(0x00A2B310, &FireSort::FinalInsertionSort);
    Core::Hook::Install(0x00A2B360, &FireSort::PartialSortImpl);
    Core::Hook::Install(0x00A2B400, &CFire::Update);
    Core::Hook::Install(0x00A2B840, &FireSort::PartialSort);
    Core::Hook::Install(0x00A2B860, &FireSort::IntrosortLoop);
    Core::Hook::Install(0x00A2B930, &FireSort::Sort);

    Core::Log::Info("CFireManager: 41/47 hooks installed (6 delegated due to external symbols not in pack).");
}
