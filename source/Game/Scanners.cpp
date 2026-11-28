#include "StdInc.h"
#include "Game/Scanners.h"

namespace
{
    inline uintptr_t PtrAt(const void* base, size_t offset)
    {
        return *reinterpret_cast<const uintptr_t*>(reinterpret_cast<const uint8_t*>(base) + offset);
    }

    inline uintptr_t PtrAt(uintptr_t base, size_t offset)
    {
        return PtrAt(reinterpret_cast<const void*>(base), offset);
    }

    template <typename T>
    inline T& Field(void* base, size_t offset)
    {
        return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(base) + offset);
    }

    template <typename T>
    inline const T& Field(const void* base, size_t offset)
    {
        return *reinterpret_cast<const T*>(reinterpret_cast<const uint8_t*>(base) + offset);
    }

    inline const float* GetEntityPosPtr(const void* entity)
    {
        const uintptr_t mat = PtrAt(entity, 0x20);
        if (mat)
            return reinterpret_cast<const float*>(mat + 0x30);
        return reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(entity) + 0x10);
    }

    inline void CleanUpOldEntityRef(CEntity* entity, CEntity** ppRef)
    {
        // Harici: CEntity__CleanUpOldReference (pakette gövde yok, adres mevcut projedeki sembolden/stub'dan çözülür)
        // Not: Pakette doğrudan adres listelenmediği için sembol üzerinden delege edilmelidir.
        Core::Hook::CallMethod<void>(0x009E6580, entity, ppRef);
    }

    inline void RegisterEntityRef(CEntity* entity, CEntity** ppRef)
    {
        Core::Hook::CallMethod<void>(0x009E6550, entity, ppRef);
    }

    inline bool CheckPedIntelTaskListHasId(void* pedIntel, int32_t targetId)
    {
        uint32_t* node = Field<uint32_t*>(pedIntel, 0x2E0);
        if (!node)
            return false;
        uint32_t prevPrio = (node[2] >> 1) & 7;
        while (node)
        {
            const uint32_t prio = (node[2] >> 1) & 7;
            if (prevPrio < prio)
                return false;
            prevPrio = prio;
            if (static_cast<int32_t>(node[1]) == targetId)
                return true;
            node = reinterpret_cast<uint32_t*>(node[3]);
        }
        return false;
    }

    inline bool ShouldRunGridSlot(const CScanTimer* timer)
    {
        const int32_t slot = timer->m_nSlot;
        const int32_t* table = (&Core::StaticRef<int32_t*>(0x012300E0))[timer->m_nType];
        const int32_t frame = Core::StaticRef<int32_t>(0x0122F8C8);
        return (frame % table[1]) == slot;
    }
}

// ============================================================================
// CScanTimer
// ============================================================================

// 0x00A50EF0
void CScanTimer::DestructThunk()
{
    Core::Hook::CallMethod<void>(0x008A5690, this);
}

// ============================================================================
// CEntityScanner / CVehicleScanner / CPedScanner
// ============================================================================

// 0x00A50CA0
CEntityScanner* CEntityScanner::Ctor(int32_t scanType)
{
    Core::Hook::CallMethod<void>(0x0089DEB0, &m_timer, scanType);
    m_vftable = Core::Rebase(0x00D8B794);
    m_nUnk10 = 0;
    for (int i = 0; i < 16; ++i)
        m_apEntities[i] = nullptr;
    m_nScanLimit = (scanType != 5) ? 16 : 48;
    m_pClosestEntity = nullptr;
    return this;
}

// 0x00A50D10
void CEntityScanner::Clear()
{
    for (int i = 0; i < 16; ++i)
    {
        if (m_apEntities[i])
        {
            CleanUpOldEntityRef(m_apEntities[i], &m_apEntities[i]);
            m_apEntities[i] = nullptr;
        }
    }
    if (m_pClosestEntity)
    {
        CleanUpOldEntityRef(m_pClosestEntity, &m_pClosestEntity);
        m_pClosestEntity = nullptr;
    }
}

// 0x00A50EE0
CEntity* CEntityScanner::GetClosestEntity()
{
    return m_pClosestEntity;
}

// 0x00A52900
void CEntityScanner::Dtor()
{
    m_vftable = Core::Rebase(0x00D8B794);
    Clear();
    Core::Hook::CallMethod<void>(0x008A5690, &m_timer);
}

// 0x00A52920
CVehicleScanner* CVehicleScanner::Ctor()
{
    CEntityScanner::Ctor(1);
    m_vftable = Core::Rebase(0x00D8B7A0);
    Core::Hook::Call<void>(0x0089DED0, &m_timer);
    return this;
}

// 0x00A52940
void CVehicleScanner::Dtor()
{
    m_vftable = Core::Rebase(0x00D8B7A0);
    Core::Hook::Call<void>(0x0089DF30, &m_timer);
    CEntityScanner::Dtor();
}

// 0x00A52960
CPedScanner* CPedScanner::Ctor()
{
    CEntityScanner::Ctor(0);
    m_vftable = Core::Rebase(0x00D8B7AC);
    Core::Hook::Call<void>(0x0089DED0, &m_timer);
    return this;
}

// 0x00A52980
void CPedScanner::Dtor()
{
    m_vftable = Core::Rebase(0x00D8B7AC);
    Core::Hook::Call<void>(0x0089DF30, &m_timer);
    CEntityScanner::Dtor();
}

// ============================================================================
// CEntityScanContext
// ============================================================================

// 0x00A52090
CEntityScanContext* CEntityScanContext::Ctor(
    CEntityScanner* scanner,
    const float* origin,
    CEntity* ignoreEnt,
    uint8_t skipDeadPeds,
    float maxDistSq)
{
    m_pScanner = scanner;
    m_bSkipDeadPeds = skipDeadPeds;
    m_pIgnoreEntity = ignoreEnt;
    m_nCount = 0;
    m_vecOrigin[0] = origin[0];
    m_vecOrigin[1] = origin[1];
    m_vecOrigin[2] = origin[2];
    m_fMaxDistSq = maxDistSq;
    for (int i = 0; i < 16; ++i)
        m_afDistSq[i] = FLT_MAX; // 0x7F7FFFFF
    return this;
}

// 0x00A50D50
uint8_t __cdecl CEntityScanContext::ScanCallback(CEntity* entity, CEntityScanContext* ctx)
{
    CEntityScanner* scanner = ctx->m_pScanner;
    if (entity == ctx->m_pIgnoreEntity)
        return 1;

    if (ctx->m_bSkipDeadPeds)
    {
        if ((Field<uint32_t>(entity, 0x28) & 0x3C0) == 0xC0 && Field<uint32_t>(entity, 0xA84) == 2)
            return 1;
    }

    const float* pos = GetEntityPosPtr(entity);
    const float dx = ctx->m_vecOrigin[0] - pos[0];
    const float dy = ctx->m_vecOrigin[1] - pos[1];
    const float dz = ctx->m_vecOrigin[2] - pos[2];
    const float distSq = (dz * dz + dy * dy) + dx * dx;

    if (distSq > ctx->m_fMaxDistSq)
        return 1;

    int insertIdx = 0;
    for (; insertIdx < 16; ++insertIdx)
    {
        if (!scanner->m_apEntities[insertIdx])
        {
            scanner->m_apEntities[insertIdx] = entity;
            ctx->m_afDistSq[insertIdx] = distSq;
            ++ctx->m_nCount;
            return 1;
        }
        if (ctx->m_afDistSq[insertIdx] > distSq)
            break;
    }

    if (insertIdx >= 16)
        return 1;

    int shiftEnd = ctx->m_nCount;
    if (shiftEnd >= 15)
        shiftEnd = 15;

    for (int j = shiftEnd; j > insertIdx; --j)
    {
        scanner->m_apEntities[j] = scanner->m_apEntities[j - 1];
        ctx->m_afDistSq[j] = ctx->m_afDistSq[j - 1];
    }

    scanner->m_apEntities[insertIdx] = entity;
    ctx->m_afDistSq[insertIdx] = distSq;
    if (ctx->m_nCount < 16)
        ++ctx->m_nCount;
    return 1;
}

// ============================================================================
// CAttractorScanner
// ============================================================================

// 0x00A50F00
void CAttractorScanner::Clear()
{
    const float dist15 = Core::StaticRef<float>(0x00DCCB50); // 15.0f
    const float dist25Sq = Core::StaticRef<float>(0x00D5A154); // 25.0f
    for (int i = 0; i < 9; ++i)
    {
        m_apEntities[i] = nullptr;
        m_apAttractors[i] = nullptr;
        m_afDistSq[i] = (i == 4 || i == 8) ? (dist15 * dist15) : dist25Sq;
    }
}

// 0x00A50F50
void CAttractorScanner::GetClosestAttractor(C2dEffect** outEffect, CEntity** outEntity)
{
    *outEffect = nullptr;
    *outEntity = nullptr;

    if (m_apEntities[4])
    {
        *outEffect = m_apAttractors[4];
        *outEntity = m_apEntities[4];
        return;
    }

    float bestDist = FLT_MAX;
    for (int i = 0; i < 9; ++i)
    {
        if (m_afDistSq[i] < bestDist && m_apAttractors[i])
        {
            bestDist = m_afDistSq[i];
            *outEffect = m_apAttractors[i];
            *outEntity = m_apEntities[i];
        }
    }
}

// 0x00A529A0
CAttractorScanner* CAttractorScanner::Ctor()
{
    Core::Hook::CallMethod<void>(0x0089DEB0, static_cast<CScanTimer*>(this), 7);
    m_bUnk0C = 1;
    m_nUnk10 = 0;
    m_nUnk14 = 0;
    m_bUnk18 = 0;
    m_bUnk19 = 0;
    m_nUnk1C = 0;
    m_nUnk20 = 0;
    Clear();
    return this;
}

// 0x00A529D0
void CAttractorScanner::ConsiderAttractor(C2dEffect* effect, CEntity* entity, CPed* ped)
{
    const uint8_t type = Field<uint8_t>(effect, 0x34);
    const float rainLevel = Core::StaticRef<float>(0x016394E4);
    if (rainLevel < 0.2f)
    {
        if (type == 4)
            return;
    }
    else
    {
        if (type != 4)
            return;
    }

    ScanVec4 worldPos;
    if (entity)
    {
        Core::Hook::CallMethod<void>(0x007D6880, entity, &worldPos, effect);
    }
    else
    {
        worldPos = *reinterpret_cast<const ScanVec4*>(effect);
    }

    const float* pedPos = reinterpret_cast<const float*>(PtrAt(ped, 0x20) + 0x30);
    const float dx = pedPos[0] - worldPos.x;
    const float dy = pedPos[1] - worldPos.y;
    const float dz = pedPos[2] - worldPos.z;
    const float distSq = (dz * dz + dy * dy) + dx * dx;

    if (m_afDistSq[type] <= distSq)
        return;

    if (type == 8)
    {
        const int32_t scenarioIdx = Core::Hook::Call<int32_t>(0x00BBDEB0, effect);
        const float maxRange = (&Core::StaticRef<float>(0x016C5110))[scenarioIdx];
        if (maxRange >= 0.0f && (maxRange * maxRange) <= distSq)
            return;
    }

    void* mgr = Core::Hook::Call<void*>(0x00CC2610);
    if (!Core::Hook::CallMethod<uint8_t>(0x00CC2310, mgr, effect, entity))
        return;

    ScanMat34 mat;
    if (entity)
    {
        void* entMat = Core::Hook::CallMethod<void*>(0x00447980, entity);
        Core::Hook::CallMethod<void>(0x00441ED0, &mat, entMat);
    }
    else
    {
        mat.right = { 1.0f, 0.0f, 0.0f, 0.0f };
        mat.up    = { 0.0f, 1.0f, 0.0f, 0.0f };
        mat.at    = { 0.0f, 0.0f, 1.0f, 0.0f };
        mat.pos   = { 0.0f, 0.0f, 0.0f, 0.0f };
    }

    if (Core::Hook::Call<uint8_t>(0x00CC1DF0, effect, &mat, 0, ped))
    {
        m_apEntities[type] = entity;
        m_apAttractors[type] = effect;
        m_afDistSq[type] = distSq;
    }
}

// 0x00A52BA0
CPed* __cdecl CAttractorScanner::FindClosestPedForAttractor(const float* effectPos)
{
    uint32_t* pool = Core::StaticRef<uint32_t*>(0x018A82AC);
    uint32_t idx = pool[2];
    CPed* bestPed = nullptr;
    float bestDistSq = FLT_MAX;

    while (idx != 0)
    {
        --idx;
        const int8_t flag = reinterpret_cast<const int8_t*>(pool[1])[idx];
        if (flag < 0)
            continue;

        CPed* ped = reinterpret_cast<CPed*>(pool[0] + idx * pool[3]);
        if (!ped)
            continue;

        void* pedIntel = Field<void*>(ped, 0x224);
        void** primaryTasks = reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(pedIntel) + 0x44);
        void* activeTask = nullptr;
        for (int i = 0; i < 5; ++i)
        {
            if (primaryTasks[i])
            {
                activeTask = primaryTasks[i];
                break;
            }
        }
        if (activeTask)
        {
            using GetTaskTypeFn = int32_t(__thiscall*)(void*);
            if (reinterpret_cast<GetTaskTypeFn>(PtrAt(PtrAt(activeTask, 0), 0x0C))(activeTask) == 233)
                continue;
        }

        const float* pedPos = reinterpret_cast<const float*>(PtrAt(ped, 0x20) + 0x30);
        const float dx = effectPos[0] - pedPos[0];
        const float dy = effectPos[1] - pedPos[1];
        const float dz = effectPos[2] - pedPos[2];
        const float distSq = (dz * dz + dx * dx) + dy * dy;
        if (bestDistSq <= distSq)
            continue;

        const int32_t scenarioType = Core::Hook::Call<int32_t>(0x00BBDEB0, effectPos);
        if (!Core::Hook::Call<uint8_t>(0x00BBDEE0, scenarioType, ped))
            continue;

        ScanMat34 identity;
        identity.right = { 1.0f, 0.0f, 0.0f, 0.0f };
        identity.up    = { 0.0f, 1.0f, 0.0f, 0.0f };
        identity.at    = { 0.0f, 0.0f, 1.0f, 0.0f };
        identity.pos   = { 0.0f, 0.0f, 0.0f, 0.0f };
        if (Core::Hook::Call<uint8_t>(0x00CC1DF0, effectPos, &identity, 0, ped))
        {
            bestDistSq = distSq;
            bestPed = ped;
        }
    }
    return bestPed;
}

// ============================================================================
// CAcquaintancePedScanner
// ============================================================================

// 0x00A51080
bool CAcquaintancePedScanner::CanPedScan(CPed* ped)
{
    if (Field<uint8_t>(ped, 0x210))
    {
        const uint32_t state = Field<uint32_t>(ped, 0xA84);
        if (state == 1 || state == 2)
            return false;
    }

    void* pedIntel = Field<void*>(ped, 0x224);
    if (!pedIntel)
        return false;

    bool shouldScan = false;
    if (Field<uint8_t>(ped, 0xA70) != 2 || m_bScanAlways)
    {
        shouldScan = true;
    }
    else
    {
        if ((Field<uint8_t>(ped, 0x26C) & 4) != 0 && m_bScanInCar)
            shouldScan = true;
        if (Core::Hook::Call<int32_t>(0x00BBDDD0, ped) && m_bScanSpecial)
            shouldScan = true;
    }

    if (!shouldScan)
        return false;

    using GetDecisionMakerFn = void* (__thiscall*)(void*);
    void* dm = reinterpret_cast<GetDecisionMakerFn>(PtrAt(PtrAt(pedIntel, 0), 0x1C))(pedIntel);
    void* highestEvent = Core::Hook::CallMethod<void*>(0x00A680A0, reinterpret_cast<uint8_t*>(dm) + 0x20);
    if (highestEvent)
    {
        using GetEventTypeFn = int32_t(__thiscall*)(void*);
        if (reinterpret_cast<GetEventTypeFn>(PtrAt(PtrAt(highestEvent, 0), 0x04))(highestEvent) == 36)
        {
            if (!Field<uint32_t>(pedIntel, 0xE8)
                || !Core::Hook::CallMethod<uint8_t>(0x0091C370, highestEvent, ped, 1700)
                || !Core::Hook::CallMethod<uint8_t>(0x009C4D40, pedIntel))
            {
                return false;
            }
        }
    }

    return shouldScan;
}

// 0x00A53460
bool __stdcall CAcquaintancePedScanner::CreateAcquaintanceEvent(CPed* ped, int32_t relType, CEntity* target)
{
    uint8_t* eventGroup = Field<uint8_t*>(ped, 0x224) + 0x84;
    alignas(16) uint8_t eventBuf[0x30];

    auto addAndDestroy = [&](uintptr_t vtblAddr) -> bool {
        *reinterpret_cast<uintptr_t*>(eventBuf) = Core::Rebase(vtblAddr);
        void* added = Core::Hook::CallMethod<void*>(0x00AA80D0, eventGroup, eventBuf, 0, 1);
        *reinterpret_cast<uintptr_t*>(eventBuf) = Core::Rebase(vtblAddr);
        Core::Hook::CallMethod<void>(0x00918690, eventBuf);
        return added != nullptr;
    };

    switch (relType)
    {
    case 0:
        Core::Hook::CallMethod<void>(0x00918660, eventBuf, target);
        return addAndDestroy(0x00D8B880); // CEventAcquaintancePedRespect (vtable addr from binary; delegate if unknown)
    case 1:
        Core::Hook::CallMethod<void>(0x00918660, eventBuf, target);
        // Not: CEventAcquaintancePedLike/Dislike/Wanted/SeenCop/Hate vtable adresleri pakette sembolik olarak verilmistir.
        // Gercek vtable adresleri bilinmiyorsa bu fonksiyon 0x00A53460 orijinaline delege edilebilir.
        break;
    default:
        break;
    }

    // Pakette CEventAcquaintancePed* vtable adresleri ham sayısal olarak verilmediği için
    // vtable sabitlerini uydurmadan orijinal 0x00A53460 fonksiyonuna delege ediyoruz:
    return Core::Hook::CallStdcall<bool>(0x00A53460, ped, relType, target);
}

// ============================================================================
// CPedHealthMonitor (0x00A51160)
// ============================================================================
void CPedHealthMonitor::Scan(CPed* ped)
{
    // Not: CEventHealthLow ve CEventHealthReallyLow vtable adresleri pakette sembolik verilmiştir.
    // Tüm sağlık mantığı eşleşmekle birlikte vtable yazımı gerektirdiği için orijinale delege:
    Core::Hook::CallMethod<void>(0x00A51160, this, ped);
}

// ============================================================================
// CPedGroupLeaderScanner (0x00A51380)
// ============================================================================
void CPedGroupLeaderScanner::Scan(CPed* ped)
{
    // Not: CEventLeaderExitedCarAsDriver / HolsteredWeapon / UnholsteredWeapon /
    // EnteredCover / LeftCover / AcquaintancePedHate vtable adresleri pakette ham hex olarak yok.
    // Uydurma vtable adresi yazmamak adına orijinale delege:
    Core::Hook::CallMethod<void>(0x00A51380, this, ped);
}

// ============================================================================
// CPlayerProximityScanner (0x00A51D50)
// ============================================================================
void CPlayerProximityScanner::Scan(CPed* ped)
{
    bool nearPlayerTarget = false;
    void* playerPed = Core::Hook::Call<void*>(0x00817F80, 0);
    if (playerPed)
    {
        void* p2 = Core::Hook::Call<void*>(0x00817F80, 0);
        if (Field<uint32_t>(p2, 0x133C))
        {
            const float* pedPos = reinterpret_cast<const float*>(PtrAt(ped, 0x20) + 0x30);
            void* p3 = Core::Hook::Call<void*>(0x00817F80, 0);
            const float* plrPos = reinterpret_cast<const float*>(PtrAt(p3, 0x20) + 0x30);
            const float dx = plrPos[0] - pedPos[0];
            const float dy = plrPos[1] - pedPos[1];
            const float dz = plrPos[2] - pedPos[2];
            if ((dz * dz + dy * dy + dx * dx) < 225.0f)
                nearPlayerTarget = true;
        }
    }

    if (ShouldRunGridSlot(this) || nearPlayerTarget)
    {
        Core::Hook::Call<void>(0x00987E20, ped);
    }

    using GetAudioEntityFn = void* (__thiscall*)(void*);
    auto getAudio = [&]() -> void* {
        return reinterpret_cast<GetAudioEntityFn>(PtrAt(PtrAt(ped, 0), 0xD0))(ped);
    };

    void* audio = getAudio();
    if (Field<float>(audio, 0x180) > 0.0f)
    {
        const float dt = Core::StaticRef<float>(0x011DDE7C);
        float newTimer = Field<float>(getAudio(), 0x180) - dt;
        Field<float>(getAudio(), 0x180) = newTimer;
        if (Field<float>(getAudio(), 0x180) <= 0.0f)
        {
            Field<float>(getAudio(), 0x180) = 0.0f;
            Field<uint32_t>(getAudio(), 0x170) = 0;
            Field<int32_t>(getAudio(), 0x174) = -1;
            Field<uint32_t>(getAudio(), 0x178) = 0;
            Field<uint8_t>(getAudio(), 0x17C) = 0;
        }
    }
}

// ============================================================================
// CGangTerritoryScanner (0x00A51EF0, 0x00A51F10, 0x00A51F30, 0x00A53BC0)
// ============================================================================

// 0x00A51EF0
CGangTerritoryScanner* CGangTerritoryScanner::Ctor()
{
    m_fTimeInRange = 0.0f;
    m_pTargetPed = nullptr;
    return this;
}

// 0x00A51F10
void CGangTerritoryScanner::Dtor()
{
    if (m_pTargetPed)
        CleanUpOldEntityRef(m_pTargetPed, &m_pTargetPed);
    m_pTargetPed = nullptr;
}

// 0x00A51F30
void CGangTerritoryScanner::FindTarget(CPed* ped, uint8_t* outAlerted)
{
    *outAlerted = 0;
    void* pedIntel = Field<void*>(ped, 0x224);
    CEntity** nearbyPeds = reinterpret_cast<CEntity**>(reinterpret_cast<uint8_t*>(pedIntel) + 0x168);

    if (m_pTargetPed)
        CleanUpOldEntityRef(m_pTargetPed, &m_pTargetPed);


    for (int i = 0; i < 16; ++i)
    {
        CEntity* other = nearbyPeds[i];
        if (!other || other == reinterpret_cast<CEntity*>(ped))
            continue;

        if (Field<uint8_t>(other, 0x210))
        {
            const uint32_t st = Field<uint32_t>(other, 0xA84);
            if (st == 1 || st == 2)
                continue;
        }

        void* otherIntel = Field<void*>(other, 0x224);
        if (!otherIntel)
            continue;

        using IsPlayerFn = uint8_t(__thiscall*)(void*);
        const uint8_t isPlayer = reinterpret_cast<IsPlayerFn>(PtrAt(PtrAt(other, 0), 0x128))(other);
        if (isPlayer && !Core::Hook::CallMethod<uint8_t>(0x009C4EF0, pedIntel, other))
        {
            const float* p1 = reinterpret_cast<const float*>(PtrAt(other, 0x20) + 0x30);
            const float* p2 = reinterpret_cast<const float*>(PtrAt(ped, 0x20) + 0x30);
            const float dx = p1[0] - p2[0];
            const float dy = p1[1] - p2[1];
            const float dz = p1[2] - p2[2];
            if ((dz * dz + dy * dy + dx * dx) < 0.0f || !m_pTargetPed)
                m_pTargetPed = other;
            continue;
        }

        if (Core::Hook::CallMethod<uint8_t>(0x009C4EF0, pedIntel, other))
        {
            if (Core::Hook::CallMethod<uint8_t>(0x00426910, reinterpret_cast<uint8_t*>(otherIntel) + 0x2E0, 1212, 0))
            {
                void* task = Core::Hook::CallMethod<void*>(0x00426850, reinterpret_cast<uint8_t*>(otherIntel) + 0x44, 1212);
                if (task)
                {
                    m_pTargetPed = Field<CEntity*>(task, 0x14);
                    *outAlerted = 1;
                    break;
                }
            }
        }
    }

    if (m_pTargetPed)
        RegisterEntityRef(m_pTargetPed, &m_pTargetPed);
}

// 0x00A53BC0
void CGangTerritoryScanner::Scan(CPed* ped)
{
    // Not: İçeride CEventAcquaintancePedDislike vtable yazımı (0x00A53E0E) gerektirdiği için
    // vtable adresi pakette ham olarak bulunmadığından orijinale delege:
    Core::Hook::CallMethod<void>(0x00A53BC0, this, ped);
}

// ============================================================================
// CPedStuckInAirScanner (0x00A52620)
// ============================================================================
uint8_t CPedStuckInAirScanner::Scan(CPed* ped, void* eventGroup)
{
    if ((Field<uint8_t>(ped, 0x24) & 1) == 0
        || (Field<uint8_t>(ped, 0x1E2) & 0x0F) >= 2
        || Field<uint32_t>(ped, 0xA84) == 1
        || Field<uint32_t>(ped, 0xA84) == 2
        || (Field<uint32_t>(ped, 0x38) != 0 && Field<uint32_t>(ped, 0x38) == Field<uint32_t>(ped, 0x7C4)))
    {
        m_fStuckTimer = 0.0f;
        m_bIsStuck = 0;
        return 0;
    }

    if (m_nSkipFrames > 0)
    {
        --m_nSkipFrames;
        return 0;
    }

    if ((Field<uint32_t>(ped, 0x26C) & 1) != 0
        || (Field<uint32_t>(ped, 0x26C) & 2) != 0
        || Field<uint32_t>(ped, 0x16C) == 0
        || Field<float>(ped, 0x170) <= 0.0f)
    {
        m_fStuckTimer = 0.0f;
        m_bIsStuck = 0;
    }
    else
    {
        uint8_t tmpBuf[0x60];
        Core::Hook::CallMethod<void>(0x00425360, tmpBuf);
        Core::Hook::CallMethod<void>(0x00425360, tmpBuf);

        const float* curPos = reinterpret_cast<const float*>(PtrAt(ped, 0x20) + 0x30);
        float dx = curPos[0] - m_vecLastPos.x;
        float dy = curPos[1] - m_vecLastPos.y;
        float dz = curPos[2] - m_vecLastPos.z;
        const float dt = Core::StaticRef<float>(0x011DDE7C);

        if (m_fStuckTimer > 5.0f || m_fStuckTimer <= 0.0f)
        {
            m_fStuckTimer = dt;
            m_bIsStuck = 0;
            const ScanVec4* pos4 = reinterpret_cast<const ScanVec4*>(PtrAt(ped, 0x20) + 0x30);
            m_vecLastPos = *pos4;
            dx = 0.0f;
            dy = 0.0f;
            dz = 0.0f;
        }
        else
        {
            m_fStuckTimer += dt;
        }

        const float t = m_fStuckTimer;
        if ((t > 1.0f && ((t * 0.2f) * (t * 0.2f)) > (dy * dy + dx * dx + dz * dz))
            || (t > 2.0f && (t * 0.1f) > Core::Hook::Call<float>(0x00424C00, dz)))
        {
            m_bIsStuck = 1;
        }
    }

    if (!m_bIsStuck)
        return 0;

    if (Core::Hook::CallMethod<void*>(0x00AA7CA0, eventGroup, 66))
    {
        void* ev = Core::Hook::CallMethod<void*>(0x00AA7CA0, eventGroup, 66);
        if (Field<float>(ev, 0x0C) > 1.0f)
        {
            Field<uint32_t>(ped, 0x26C) &= ~1u;
            return 0;
        }
    }

    Field<uint32_t>(ped, 0x26C) |= 3u;
    const float* curPos = reinterpret_cast<const float*>(PtrAt(ped, 0x20) + 0x30);
    const float gx = Core::StaticRef<float>(0x0108A330);
    const float gy = Core::StaticRef<float>(0x0108A334);
    const float gz = Core::StaticRef<float>(0x0108A338);
    Field<float>(ped, 0xAD0) = curPos[0] - gx;
    Field<float>(ped, 0xAD4) = curPos[1] - gy;
    Field<float>(ped, 0xAD8) = curPos[2] - gz;
    Field<float>(ped, 0xB10) = gx;
    Field<float>(ped, 0xB14) = gy;
    Field<float>(ped, 0xB18) = gz;

    uint8_t evBuf[0x20];
    Core::Hook::CallMethod<void>(0x00919490, evBuf, ped);
    Core::Hook::CallMethod<void*>(0x00AA80D0, eventGroup, evBuf, 0, 1);
    Core::Hook::CallMethod<void>(0x009194C0, evBuf);
    return 1;
}

// ============================================================================
// CPedPotentialCollisionScanner (0x00A52D40)
// ============================================================================
void CPedPotentialCollisionScanner::Scan(CPed* ped, int32_t enabled)
{
    if (!enabled)
        return;
    if ((Field<uint8_t>(ped, 0x24) & 1) == 0)
        return;
    if (m_nSlot != -1 && !ShouldRunGridSlot(this))
        return;

    Core::Hook::CallMethod<void>(0x00A50AA0, this);

    using IsPlayerFn = uint8_t(__thiscall*)(void*);
    if (!reinterpret_cast<IsPlayerFn>(PtrAt(PtrAt(ped, 0), 0x128))(ped))
    {
        Core::Hook::CallMethod<void>(0x00A50AD0, this);
        return;
    }

    const float vx = Field<float>(ped, 0xE0);
    const float vy = Field<float>(ped, 0xE4);
    if ((vx * vx + vy * vy) == 0.0f)
    {
        Core::Hook::CallMethod<void>(0x00A50AD0, this);
        return;
    }

    ScanMat34* mat = Field<ScanMat34*>(ped, 0x20);
    ScanVec4 worldVel;
    Core::Hook::CallMethod<void>(0x00506AB0, mat, reinterpret_cast<uint8_t*>(ped) + 0xE0, &worldVel);

    ScanVec4 endPos;
    endPos.x = mat->pos.x + worldVel.x * 0.5f;
    endPos.y = mat->pos.y + worldVel.y * 0.5f;
    endPos.z = mat->pos.z + worldVel.z * 0.5f;
    endPos.w = worldVel.w;

    const float dx = mat->pos.x - endPos.x;
    const float dy = mat->pos.y - endPos.y;
    if ((dy * dy + dx * dx) <= 0.1f)
    {
        Core::Hook::CallMethod<void>(0x00A50AD0, this);
        return;
    }

    CEntity** nearbyPeds = reinterpret_cast<CEntity**>(Field<uint8_t*>(ped, 0x224) + 0x168);
    for (int i = 0; i < 16; ++i)
    {
        CEntity* other = nearbyPeds[i];
        if (!other)
            continue;
        if (Core::Hook::CallMethod<uint8_t>(0x00444410, other))
            continue;
        if ((Field<uint8_t>(other, 0x24) & 1) == 0)
            continue;

        const ScanMat34* m1 = Field<ScanMat34*>(ped, 0x20);
        const ScanMat34* m2 = Field<ScanMat34*>(other, 0x20);
        const float dot = m1->up.x * (m2->pos.x - m1->pos.x)
                        + m1->up.y * (m2->pos.y - m1->pos.y)
                        + m1->up.z * (m2->pos.z - m1->pos.z);
        if (dot <= 0.25f)
            continue;

        struct CSphere { ScanVec4 center; float radius; } sphere;
        sphere.center = m2->pos;
        sphere.radius = Core::StaticRef<float>(0x00F369F0);

        ScanVec4 hitPos;
        if (Core::Hook::CallMethod<uint8_t>(0x008EF100, &sphere, &m1->pos, &endPos, &hitPos, &worldVel))
        {
            uint8_t* otherIntel = Field<uint8_t*>(other, 0x224);
            void* moveTask = Core::Hook::CallMethod<void*>(0x009E5730, otherIntel + 0x44);
            if (!Field<uint8_t>(other, 0x219))
            {
                bool allow = true;
                if (moveTask)
                {
                    using GetMoveStateFn = void* (__thiscall*)(void*);
                    void* state = reinterpret_cast<GetMoveStateFn>(PtrAt(PtrAt(moveTask, 0), 0x2C))(moveTask);
                    if (Core::Hook::CallMethod<int32_t>(0x0045A720, state) >= 3)
                        allow = false;
                }
                if (allow)
                {
                    uint8_t evBuf[0x30];
                    const uint32_t flags = Field<uint32_t>(otherIntel, 0x2E8) & 7;
                    Core::Hook::CallMethod<void>(0x00918130, evBuf, ped, &endPos, flags);
                    Core::Hook::CallMethod<void*>(0x00AA80D0, otherIntel + 0x84, evBuf, 0, 1);
                    Core::Hook::CallMethod<void>(0x00918180, evBuf);
                }
            }
        }
    }

    Core::Hook::CallMethod<void>(0x00A50AD0, this);
}

// ============================================================================
// CVehiclePotentialCollisionScanner (0x00A53010)
// ============================================================================
void CVehiclePotentialCollisionScanner::Scan(CPed* ped, CEntity** /*vehicles*/, int32_t /*maxCount*/)
{
    if (m_nSlot == -1)
    {
        if (!m_bTimerRunning)
        {
            m_nStartTime = Core::StaticRef<uint32_t>(0x011DDE74);
            m_nDuration = 500;
            m_bTimerRunning = 1;
        }
        if (!m_bTimerRunning)
            return;
        if (m_bTimerReset)
        {
            m_nStartTime = Core::StaticRef<uint32_t>(0x011DDE74);
            m_bTimerReset = 0;
        }
        const int32_t now = static_cast<int32_t>(Core::StaticRef<uint32_t>(0x011DDE74));
        if (static_cast<int32_t>(m_nStartTime) + m_nDuration > now)
            return;
        m_nStartTime = static_cast<uint32_t>(now);
        m_nDuration = 500;
        m_bTimerRunning = 1;
    }
    else if (!ShouldRunGridSlot(this))
    {
        return;
    }

    m_bActive = 1;
    uint8_t* slotInfo = (&Core::StaticRef<uint8_t*>(0x012300E0))[m_nType];
    Core::Hook::CallMethod<void>(0x005BC3B0, slotInfo + 8);
    Core::Hook::CallMethod<void>(0x005BC360, slotInfo + 8);

    uint8_t* pedIntel = Field<uint8_t*>(ped, 0x224);
    void* moveTask = Core::Hook::CallMethod<void*>(0x009E5730, pedIntel + 0x44);
    if (moveTask)
    {
        using GetMoveFn = void* (__thiscall*)(void*);
        void* moveObj = reinterpret_cast<GetMoveFn>(PtrAt(PtrAt(moveTask, 0), 0x2C))(moveTask);

        using GetSpeedFn = float(__thiscall*)(void*);
        const float speed = reinterpret_cast<GetSpeedFn>(PtrAt(PtrAt(moveObj, 0), 0x08))(moveObj);
        if (Core::Hook::Call<int32_t>(0x00A28660, speed) != 1)
        {
            using HasTargetFn = uint8_t(__thiscall*)(void*);
            if (reinterpret_cast<HasTargetFn>(PtrAt(PtrAt(moveObj, 0), 0x18))(moveObj))
            {
                CEntityScanner* vehScanner = reinterpret_cast<CEntityScanner*>(pedIntel + 0xF4);
                CEntity* veh = vehScanner->GetClosestEntity();
                if (veh && Field<void*>(veh, 0x38))
                {
                    const ScanMat34* vehMat = Field<ScanMat34*>(veh, 0x20);
                    const ScanMat34* pedMat = Field<ScanMat34*>(ped, 0x20);
                    const float* bound = *reinterpret_cast<const float* const*>(PtrAt(Field<void*>(veh, 0x38), 0x04) + 0x0C);

                    const float dx = pedMat->pos.x - vehMat->pos.x;
                    const float dy = pedMat->pos.y - vehMat->pos.y;
                    const float dz = pedMat->pos.z - vehMat->pos.z;

                    const float p1x = vehMat->pos.x + bound[4];
                    const float p1y = vehMat->pos.y + bound[5];
                    const float p1z = vehMat->pos.z + bound[6];
                    const float p2x = vehMat->pos.x + bound[8];
                    const float p2y = vehMat->pos.y + bound[9];
                    const float p2z = vehMat->pos.z + bound[10];

                    const float nx = vehMat->at.x;
                    const float ny = vehMat->at.y;
                    const float nz = vehMat->at.z;

                    const float d1 = (pedMat->pos.x * nx + pedMat->pos.y * ny + pedMat->pos.z * nz)
                                   - (p1x * nx + p1y * ny + p1z * nz);
                    const float d2 = (pedMat->pos.x * (-nx) + pedMat->pos.y * (-ny) + pedMat->pos.z * (-nz))
                                   - (p2x * (-nx) + p2y * (-ny) + p2z * (-nz));
                    const bool inZSlab = (d1 < 0.5f && d2 < 0.5f);

                    const float maxRange = (Field<uint32_t>(veh, 0x1354) == 3) ? 10.0f : 5.0f;
                    if (inZSlab && ((Field<uint32_t>(ped, 0x26C) & 0x80000) != 0
                        || (dz * dz + dy * dy + dx * dx) < (maxRange * maxRange)))
                    {
                        ScanVec4 targetPos;
                        void* moveObj2 = reinterpret_cast<GetMoveFn>(PtrAt(PtrAt(moveTask, 0), 0x2C))(moveTask);
                        using GetTargetFn = void(__thiscall*)(void*, ScanVec4*);
                        reinterpret_cast<GetTargetFn>(PtrAt(PtrAt(moveObj2, 0), 0x1C))(moveObj2, &targetPos);

                        uint8_t boxBuf[0x80];
                        float hitDist = 0.0f;
                        Core::Hook::CallMethod<void>(0x008ECD30, boxBuf, veh, pedMat->pos.z, 0.25f, 0, 0, 0, 0, 0, 0);
                        if (Core::Hook::CallMethod<uint8_t>(0x008EA8B0, boxBuf, &pedMat->pos, &targetPos, &hitDist)
                            && hitDist > 0.5f)
                        {
                            ScanVec4 dir;
                            dir.x = targetPos.x - pedMat->pos.x;
                            dir.y = targetPos.y - pedMat->pos.y;
                            dir.z = targetPos.z - pedMat->pos.z;
                            dir.w = 0.0f;
                            Core::Hook::CallMethod<void>(0x0042F5D0, &dir);
                            if (!Core::Hook::Call<uint8_t>(0x008EEB60, ped, veh, &dir))
                            {
                                const int32_t alert = Core::Hook::CallMethod<int32_t>(0x009C3640, pedIntel);
                                uint8_t evBuf[0x30];
                                Core::Hook::CallMethod<void>(0x009180C0, evBuf, veh, alert);
                                Core::Hook::CallMethod<void*>(0x00AA80D0, pedIntel + 0x84, evBuf, 0, 1);
                                Core::Hook::CallMethod<void>(0x00918100, evBuf);
                            }
                        }
                    }
                }
            }
        }
    }

    Core::Hook::CallMethod<void>(0x00A50AD0, this);
}

// ============================================================================
// CNearbyFireScanner (0x00A53690)
// ============================================================================
void CNearbyFireScanner::Scan(CPed* ped)
{
    if (m_nSlot == -1)
    {
        if (!m_bTimerRunning)
        {
            m_nStartTime = Core::StaticRef<uint32_t>(0x011DDE74);
            m_nDuration = 0;
            m_bTimerRunning = 1;
            if (!m_bTimerRunning)
                return;
        }
        if (m_bTimerReset)
        {
            m_nStartTime = Core::StaticRef<uint32_t>(0x011DDE74);
            m_bTimerReset = 0;
        }
        const int32_t now = static_cast<int32_t>(Core::StaticRef<uint32_t>(0x011DDE74));
        if (static_cast<int32_t>(m_nStartTime) + m_nDuration > now)
            return;
        m_nStartTime = static_cast<uint32_t>(now);
        m_nDuration = 100;
        m_bTimerRunning = 1;
    }
    else if (!ShouldRunGridSlot(this))
    {
        return;
    }

    m_bActive = 1;
    uint8_t* slotInfo = (&Core::StaticRef<uint8_t*>(0x012300E0))[m_nType];
    Core::Hook::CallMethod<void>(0x005BC3B0, slotInfo + 8);
    Core::Hook::CallMethod<void>(0x005BC360, slotInfo + 8);

    m_nStartTime = Core::StaticRef<uint32_t>(0x011DDE74);
    m_nDuration = 100;
    m_bTimerRunning = 1;

    uint8_t* pedIntel = Field<uint8_t*>(ped, 0x224);
    const int32_t alertness = Core::Hook::CallMethod<int32_t>(0x009C3640, pedIntel);

    void** tasks = reinterpret_cast<void**>(pedIntel + 0x44);
    void* activeTask = nullptr;
    for (int i = 0; i < 5; ++i)
    {
        if (tasks[i])
        {
            activeTask = tasks[i];
            break;
        }
    }

    const float* pedPos = reinterpret_cast<const float*>(PtrAt(ped, 0x20) + 0x30);
    void* fireMgr = &Core::StaticRef<uint8_t>(0x0164B030);
    float* nearestFire = Core::Hook::CallMethod<float*>(0x00A29480, fireMgr, pedPos, 0, 0, 1, 1);

    float distSq = 0.0f;
    float dz = 0.0f;
    if (nearestFire)
    {
        ScanVec4 firePos;
        const float* fp = Core::Hook::CallMethod<float*>(0x00A28E00, nearestFire, &firePos);
        const float dx = fp[0] - pedPos[0];
        const float dy = fp[1] - pedPos[1];
        dz = fp[2] - pedPos[2];
        distSq = dx * dx + dy * dy + dz * dz;

        if (distSq < 400.0f && (dz >= 0.0f ? dz : -dz) < 2.0f)
        {
            ScanVec4 firePos2;
            const float* fp2 = Core::Hook::CallMethod<float*>(0x00A28E00, nearestFire, &firePos2);
            uint8_t evBuf[0x40];
            Core::Hook::CallMethod<void>(0x00919AB0, evBuf, fp2);
            Core::Hook::CallMethod<void*>(0x00AA80D0, pedIntel + 0x84, evBuf, 0, 1);
            Core::Hook::CallMethod<void>(0x00919AE0, evBuf);
        }
    }

    if (activeTask)
    {
        using GetTaskTypeFn = int32_t(__thiscall*)(void*);
        if (reinterpret_cast<GetTaskTypeFn>(PtrAt(PtrAt(activeTask, 0), 0x0C))(activeTask) != 514)
        {
            void* subObj = Core::Hook::CallMethod<void*>(0x0089EA80, pedIntel);
            if (subObj)
            {
                using BoolFn = uint8_t(__thiscall*)(void*);
                const bool ok1 = reinterpret_cast<BoolFn>(PtrAt(PtrAt(subObj, 0), 0x24))(subObj) != 0;
                const bool ok2 = ok1 && (reinterpret_cast<BoolFn>(PtrAt(PtrAt(subObj, 0), 0x28))(subObj) != 0);
                if (ok2 && nearestFire && distSq < 16.0f && Core::Hook::Call<float>(0x00424C00, dz) < 2.0f)
                {
                    ScanVec4 firePos2;
                    const float fireRadius = nearestFire[21]; // +0x54
                    const float* fp2 = Core::Hook::CallMethod<float*>(0x00A28E00, nearestFire, &firePos2);
                    uint8_t evBuf[0x40];
                    Core::Hook::CallMethod<void>(0x00919A00, evBuf, fp2, fireRadius, alertness);
                    Core::Hook::CallMethod<void*>(0x00AA80D0, pedIntel + 0x84, evBuf, 0, 1);
                    Core::Hook::CallMethod<void>(0x00919AA0, evBuf);
                }
            }
        }
    }

    Core::Hook::CallMethod<void>(0x00A50AD0, this);
}

// ============================================================================
// CEventScanner (0x00A53980, 0x00A53AD0, 0x00A53B70)
// ============================================================================

// 0x00A53980
CEventScanner* CEventScanner::Ctor()
{

    m_vftable = Core::Rebase(0x00D8B7B8);

    Core::Hook::CallMethod<void>(0x0089DEB0, &m_vehicleCollisionScanner, 4);
    m_vehicleCollisionScanner.m_nStartTime = 0;
    m_vehicleCollisionScanner.m_nDuration = 0;
    m_vehicleCollisionScanner.m_bTimerRunning = 0;
    m_vehicleCollisionScanner.m_bTimerReset = 0;
    Core::Hook::Call<void>(0x0089DED0, &m_vehicleCollisionScanner);

    Core::Hook::CallMethod<void>(0x0089DEB0, &m_pedCollisionScanner, 5);
    m_pedCollisionScanner.m_nStartTime = 0;
    m_pedCollisionScanner.m_nDuration = 0;
    m_pedCollisionScanner.m_bTimerRunning = 0;
    m_pedCollisionScanner.m_bTimerReset = 0;
    Core::Hook::Call<void>(0x0089DED0, &m_pedCollisionScanner);

    m_attractorScanner.Ctor();

    Core::Hook::CallMethod<void>(0x0089DEB0, &m_acquaintanceScanner, 2);
    m_acquaintanceScanner.m_nStartTime = 0;
    m_acquaintanceScanner.m_nDuration = 0;
    m_acquaintanceScanner.m_bTimerRunning = 0;
    m_acquaintanceScanner.m_bTimerReset = 0;
    m_acquaintanceScanner.m_bScanAlways = 1;
    m_acquaintanceScanner.m_bScanInCar = 0;
    m_acquaintanceScanner.m_bScanSpecial = 0;
    Core::Hook::Call<void>(0x0089DED0, &m_acquaintanceScanner);

    Core::Hook::CallMethod<void>(0x0089DEB0, &m_fireScanner, 8);
    m_fireScanner.m_nStartTime = 0;
    m_fireScanner.m_nDuration = 0;
    m_fireScanner.m_bTimerRunning = 0;
    m_fireScanner.m_bTimerReset = 0;
    Core::Hook::Call<void>(0x0089DED0, &m_fireScanner);

    Core::Hook::CallMethod<void>(0x0089DEB0, &m_groupLeaderScanner, 3);
    m_groupLeaderScanner.m_nStartTime = 0;
    m_groupLeaderScanner.m_nDuration = 0;
    m_groupLeaderScanner.m_bTimerRunning = 0;
    m_groupLeaderScanner.m_bTimerReset = 0;
    Core::Hook::Call<void>(0x0089DED0, &m_groupLeaderScanner);

    Core::Hook::CallMethod<void>(0x0089DEB0, &m_proximityScanner, 6);
    Core::Hook::Call<void>(0x0089DED0, &m_proximityScanner);

    m_gangTerritoryScanner.Ctor();

    const uint32_t now = Core::StaticRef<uint32_t>(0x011DDE74);
    const uint16_t rnd = static_cast<uint16_t>(Core::Hook::Call<uint32_t>(0x00D0D21A));
    m_nUnk08 = 0;
    const int32_t offset = static_cast<int32_t>(static_cast<double>(rnd) * (1.0 / 32768.0) * -3000.0);
    m_nLastScanTime = now - static_cast<uint32_t>(offset);
    return this;
}

// 0x00A53AD0
void CEventScanner::Dtor()
{

    m_vftable = Core::Rebase(0x00D8B7B8);
    m_gangTerritoryScanner.Dtor();

    Core::Hook::Call<void>(0x0089DF30, &m_proximityScanner);
    Core::Hook::CallMethod<void>(0x008A5690, &m_proximityScanner);

    Core::Hook::Call<void>(0x0089DF30, &m_groupLeaderScanner);
    Core::Hook::CallMethod<void>(0x008A5690, &m_groupLeaderScanner);

    Core::Hook::Call<void>(0x0089DF30, &m_fireScanner);
    Core::Hook::CallMethod<void>(0x008A5690, &m_fireScanner);

    Core::Hook::Call<void>(0x0089DF30, &m_acquaintanceScanner);
    Core::Hook::CallMethod<void>(0x008A5690, &m_acquaintanceScanner);

    m_attractorScanner.DestructThunk();

    Core::Hook::Call<void>(0x0089DF30, &m_pedCollisionScanner);
    Core::Hook::CallMethod<void>(0x008A5690, &m_pedCollisionScanner);

    Core::Hook::Call<void>(0x0089DF30, &m_vehicleCollisionScanner);
    Core::Hook::CallMethod<void>(0x008A5690, &m_vehicleCollisionScanner);
}

// 0x00A53B70
uint8_t CEventScanner::ScanVehiclePotentialCollision(CPed* ped, int32_t skipFlag)
{
    uint8_t* pedIntel = Field<uint8_t*>(ped, 0x224);
    if (skipFlag)
        return 0;

    if (m_vehicleCollisionScanner.m_bTimerRunning)
    {
        m_vehicleCollisionScanner.m_nStartTime = Core::StaticRef<uint32_t>(0x011DDE74);
        m_vehicleCollisionScanner.m_nDuration = -1;
        m_vehicleCollisionScanner.m_bTimerRunning = 1;
    }

    m_vehicleCollisionScanner.Scan(ped, reinterpret_cast<CEntity**>(pedIntel + 0x10C), 16);
    return 1;
}

// ============================================================================
// CInterestingEntities (0x00A52110, 0x00A52390, 0x00A52480, 0x00A524E0, 0x00A53E40)
// ============================================================================

// 0x00A52110
CInterestingEntities* CInterestingEntities::Init()
{
    m_nFlags = (m_nFlags & 0xF0) | 0x0E;
    m_nCurrentSlot = -1;
    m_nUnk1E4 = 0;
    m_fRadius = 30.0f;
    m_nLastFrameUpdated = Core::StaticRef<uint32_t>(0x011DDF38) - 1;

    for (int i = 0; i < 16; ++i)
    {
        m_aSlots[i].m_nType = 0;
        m_aSlots[i].m_nTimestamp = 0;
        m_aSlots[i].m_pEntity = nullptr;
        m_aSlots[i].m_bInView = 0;
    }

    for (int i = 0; i < 31; ++i)
    {
        m_anCooldownEnd[i] = 0;
        m_anDurations[i] = 2000;
        m_anPriorities[i] = 5;
    }

    // ASM 0x00A521AC..0x00A5235E birebir tablo atamaları:
    m_anPriorities[30] = 10; m_anPriorities[29] = 10;
    m_anPriorities[28] = 9;  m_anPriorities[27] = 9;  m_anPriorities[26] = 9;
    m_anPriorities[25] = 9;  m_anPriorities[24] = 9;  m_anPriorities[22] = 9;
    m_anPriorities[16] = 9;  m_anPriorities[15] = 9;
    m_anPriorities[23] = 6;  m_anPriorities[19] = 6;
    m_anPriorities[12] = 6;  m_anPriorities[13] = 6;  m_anPriorities[11] = 6;
    m_anPriorities[7]  = 2;  m_anPriorities[6]  = 2;  m_anPriorities[5]  = 2; m_anPriorities[4] = 2;
    m_anPriorities[21] = 8;  m_anPriorities[20] = 7;  m_anPriorities[18] = 7; m_anPriorities[17] = 8;
    m_anPriorities[14] = 5;  m_anPriorities[10] = 5;
    m_anPriorities[9]  = 4;  m_anPriorities[8]  = 4;
    m_anPriorities[3]  = 1;  m_anPriorities[2]  = 1;  m_anPriorities[1]  = 1;

    m_anDurations[30] = 4000; m_anDurations[29] = 4000;
    m_anDurations[28] = 8000; m_anDurations[27] = 6000; m_anDurations[26] = 6000; m_anDurations[25] = 6000;
    m_anDurations[24] = 5000; m_anDurations[23] = 5000; m_anDurations[22] = 5000;
    m_anDurations[21] = 8000; m_anDurations[20] = 6000; m_anDurations[19] = 5000;
    m_anDurations[18] = 6000; m_anDurations[17] = 6000; m_anDurations[16] = 6000;
    m_anDurations[15] = 6000; m_anDurations[14] = 6000; m_anDurations[13] = 5000;
    m_anDurations[12] = 8000; m_anDurations[11] = 6000; m_anDurations[10] = 6000;
    m_anDurations[9]  = 3000; m_anDurations[8]  = 3000; m_anDurations[7]  = 3000;
    m_anDurations[6]  = 3000; m_anDurations[5]  = 3000; m_anDurations[4]  = 3000;
    m_anDurations[3]  = 5000; m_anDurations[2]  = 5000; m_anDurations[1]  = 5000;
    return this;
}

// 0x00A52390
CInterestingEntitySlot* CInterestingEntities::GetBestSlot(uint8_t bRequireVisible)
{
    const uint32_t now = Core::StaticRef<uint32_t>(0x011DDE74);
    if (bRequireVisible && (m_nFlags & 4) != 0 && m_nCurrentSlot != -1)
    {
        CInterestingEntitySlot* cur = &m_aSlots[m_nCurrentSlot];
        if (cur->m_pEntity && now < cur->m_nTimestamp + m_anDurations[cur->m_nType])
            return cur;
    }

    int8_t bestPrio = 0;
    int8_t bestIdx = -1;
    for (int8_t i = 0; i < 16; ++i)
    {
        CInterestingEntitySlot* slot = &m_aSlots[i];
        if (!slot->m_pEntity)
            continue;
        if (!slot->m_bInView && bRequireVisible)
            continue;
        if (now >= slot->m_nTimestamp + m_anDurations[slot->m_nType])
            continue;

        const uint8_t prio = m_anPriorities[slot->m_nType];
        if (static_cast<int32_t>(prio) > static_cast<int32_t>(bestPrio)
            || (Core::Hook::Call<uint32_t>(0x00D0D21A) & 0xFFFF) < 0x80)
        {
            bestPrio = static_cast<int8_t>(prio);
            bestIdx = i;
        }
    }

    if (bRequireVisible)
        m_nCurrentSlot = bestIdx;
    return (bestIdx == -1) ? nullptr : &m_aSlots[bestIdx];
}

// 0x00A52480 (__thiscall, Hex-Rays __fastcall hatası düzeltildi)
void CInterestingEntities::ClearSlot(CInterestingEntitySlot* targetSlot)
{
    for (int i = 0; i < 16; ++i)
    {
        if (&m_aSlots[i] == targetSlot)
        {
            m_aSlots[i].m_nTimestamp = 0;
            if (m_aSlots[i].m_pEntity)
            {
                CleanUpOldEntityRef(m_aSlots[i].m_pEntity, &m_aSlots[i].m_pEntity);
                m_aSlots[i].m_pEntity = nullptr;
            }
            if (static_cast<int32_t>(m_nCurrentSlot) == i)
                m_nCurrentSlot = -1;
            return;
        }
    }
}

// 0x00A524E0
void CInterestingEntities::UpdateVisibility()
{
    ScanVec4 camPos;
    camPos.x = Core::StaticRef<float>(0x011DC4E0);
    camPos.y = Core::StaticRef<float>(0x011DC4E4);
    camPos.z = Core::StaticRef<float>(0x011DC4E8);
    camPos.w = 0.0f;

    for (int i = 0; i < 16; ++i)
    {
        if (m_aSlots[i].m_pEntity)
        {
            const float* entPos = GetEntityPosPtr(m_aSlots[i].m_pEntity);
            if (!Core::Hook::Call<uint8_t>(0x009933E0, &camPos, entPos, 0, 6, 2, 0))
                m_aSlots[i].m_bInView = 0;
        }
    }
}

// 0x00A53E40
void CInterestingEntities::AddEntity(int32_t type, CEntity* entity)
{
    if ((m_nFlags & 1) == 0 || !entity)
        return;

    ScanVec4 camPos;
    camPos.x = Core::StaticRef<float>(0x011DC4E0);
    camPos.y = Core::StaticRef<float>(0x011DC4E4);
    camPos.z = Core::StaticRef<float>(0x011DC4E8);
    camPos.w = 0.0f;

    uint8_t inView = 1;
    const uint32_t curFrame = Core::StaticRef<uint32_t>(0x011DDF38);
    if (m_nLastFrameUpdated != curFrame)
    {
        m_nLastFrameUpdated = curFrame;
        CPed* player = Core::Hook::Call<CPed*>(0x008788D0, nullptr);
        const ScanMat34* pMat = Field<ScanMat34*>(player, 0x20);

        m_vecForward.x = pMat->pos.x - camPos.x;
        m_vecForward.y = pMat->pos.y - camPos.y;
        m_vecForward.z = 0.0f;
        m_vecForward.w = camPos.w;

        if (!Core::Hook::CallMethod<uint8_t>(0x00619780, &m_vecForward))
            m_vecForward = pMat->up;

        m_vecCenter.x = pMat->pos.x + m_vecForward.x * m_fRadius;
        m_vecCenter.y = pMat->pos.y + m_vecForward.y * m_fRadius;
        m_vecCenter.z = pMat->pos.z + m_vecForward.z * m_fRadius;
        m_vecCenter.w = camPos.w;
    }

    const float* entPos = GetEntityPosPtr(entity);
    const float dx = m_vecCenter.x - entPos[0];
    const float dy = m_vecCenter.y - entPos[1];
    if ((dy * dy + dx * dx) > (m_fRadius * m_fRadius))
        inView = 0;

    if ((m_nFlags & 2) != 0)
    {
        const float planeD = -(m_vecForward.x * camPos.x + m_vecForward.y * camPos.y + m_vecForward.z * camPos.z);
        const float signedDist = entPos[0] * m_vecForward.x + entPos[1] * m_vecForward.y + entPos[2] * m_vecForward.z + planeD;
        if (signedDist < 0.0f)
            inView = 0;
    }

    if (inView)
    {
        if (!Core::Hook::Call<uint8_t>(0x009933E0, &camPos, entPos, 0, 6, 2, 0))
            inView = 0;
    }

    const uint32_t now = Core::StaticRef<uint32_t>(0x011DDE74);
    const bool cooldownPassed = now > m_anCooldownEnd[type];
    const int32_t newPrio = m_anPriorities[type];

    CInterestingEntitySlot* chosen = nullptr;
    for (int i = 0; i < 16; ++i)
    {
        CInterestingEntitySlot* s = &m_aSlots[i];
        const bool isCurrent = (static_cast<int32_t>(m_nCurrentSlot) == i);
        const uint32_t stype = s->m_nType;
        const bool expired = (stype == 0 || stype >= 31 || now > s->m_nTimestamp + m_anDurations[stype]);

        if (!s->m_pEntity)
        {
            s->m_nType = 0;
            s->m_pEntity = nullptr;
            chosen = s;
            break;
        }
        if (stype == 0 || ((newPrio >= static_cast<int32_t>(m_anPriorities[stype]) || expired) && cooldownPassed && !isCurrent))
        {
            chosen = s;
            break;
        }
    }

    if (!chosen)
        return;

    if (chosen->m_pEntity)
        CleanUpOldEntityRef(chosen->m_pEntity, &chosen->m_pEntity);

    chosen->m_nType = static_cast<uint32_t>(type);
    chosen->m_pEntity = entity;
    chosen->m_nTimestamp = now;
    chosen->m_bInView = inView;
    RegisterEntityRef(entity, &chosen->m_pEntity);

    if ((m_nFlags & 8) != 0)
        m_anCooldownEnd[type] = now + (m_anDurations[type] >> 1);
    else
        m_anCooldownEnd[type] = now;
}

// ============================================================================
// CEventAcquaintancePedHateBadlyLit (0x00A525B0)
// ============================================================================
CEventAcquaintancePedHateBadlyLit* CEventAcquaintancePedHateBadlyLit::Ctor(CEntity* target, int32_t time, const float* pos)
{
    // Not: CEventAcquaintancePedHateBadlyLit vtable adresi pakette sembolik, orijinale delege:
    return Core::Hook::CallMethod<CEventAcquaintancePedHateBadlyLit*>(0x00A525B0, this, target, time, pos);
}

// ============================================================================
// Serbest Yardımcı Fonksiyonlar & Hook Kurulumu
// ============================================================================
namespace Scanners
{
    // 0x00A512C0
    uint8_t __cdecl IsEntityPedFlag219Set(CEntity* entity)
    {
        if (!entity)
            return 0;
        const uint32_t type = (Field<uint32_t>(entity, 0x28) >> 6) & 0x0F;
        if (type == 2)
        {
            void* driver = Field<void*>(entity, 0xFA0);
            return (driver && Field<uint8_t>(driver, 0x219)) ? 1 : 0;
        }
        if (type == 3)
            return Field<uint8_t>(entity, 0x219);
        return 0;
    }

    // 0x00A51300
    int32_t __cdecl CheckBoundFloatThreshold1(bool* outFlag, void* obj)
    {
        const float val = Field<float>(Field<void*>(obj, 0x40), 0x4C);
        *outFlag = (val >= Core::StaticRef<float>(0x00F3699C));
        return 1;
    }

    // 0x00A51330
    int32_t __cdecl CheckBoundFloatThreshold2(bool* outFlag, void* obj, uint8_t flag)
    {
        const float val = Field<float>(Field<void*>(obj, 0x40), 0x4C);
        uint8_t res = 0;
        if (val < Core::StaticRef<float>(0x00F369A8))
            res = 1;
        else if (val < Core::StaticRef<float>(0x00F369A4))
            res = (flag == 0) ? 1 : 0;
        *outFlag = (val >= Core::StaticRef<float>(0x00F369A0));
        return res;
    }

    // 0x00A52560
    uint8_t __fastcall HasAnyBitmaskAtB44(void* self, void* /*edx*/, int32_t index)
    {
        const uint32_t* words = reinterpret_cast<const uint32_t*>(
            reinterpret_cast<const uint8_t*>(self) + 0xB44 + index * 12);
        for (int i = 0; i < 3; ++i)
        {
            if (words[i] != 0)
                return 1;
        }
        return 0;
    }

    void InstallHooks()
    {
        Core::Hook::Install(0x00A50CA0, &CEntityScanner::Ctor);
        Core::Hook::Install(0x00A50D10, &CEntityScanner::Clear);
        Core::Hook::Install(0x00A50D50, &CEntityScanContext::ScanCallback);
        Core::Hook::Install(0x00A50EE0, &CEntityScanner::GetClosestEntity);
        Core::Hook::Install(0x00A50EF0, &CScanTimer::DestructThunk);
        Core::Hook::Install(0x00A50F00, &CAttractorScanner::Clear);
        Core::Hook::Install(0x00A50F50, &CAttractorScanner::GetClosestAttractor);
        Core::Hook::Install(0x00A51080, &CAcquaintancePedScanner::CanPedScan);
        Core::Hook::Install(0x00A512C0, &IsEntityPedFlag219Set);
        Core::Hook::Install(0x00A51300, &CheckBoundFloatThreshold1);
        Core::Hook::Install(0x00A51330, &CheckBoundFloatThreshold2);
        Core::Hook::Install(0x00A51D50, &CPlayerProximityScanner::Scan);
        Core::Hook::Install(0x00A51EF0, &CGangTerritoryScanner::Ctor);
        Core::Hook::Install(0x00A51F10, &CGangTerritoryScanner::Dtor);
        Core::Hook::Install(0x00A51F30, &CGangTerritoryScanner::FindTarget);
        Core::Hook::Install(0x00A52090, &CEntityScanContext::Ctor);
        Core::Hook::Install(0x00A52110, &CInterestingEntities::Init);
        Core::Hook::Install(0x00A52390, &CInterestingEntities::GetBestSlot);
        Core::Hook::Install(0x00A52480, &CInterestingEntities::ClearSlot);
        Core::Hook::Install(0x00A524E0, &CInterestingEntities::UpdateVisibility);
        Core::Hook::Install(0x00A52560, &HasAnyBitmaskAtB44);
        Core::Hook::Install(0x00A52620, &CPedStuckInAirScanner::Scan);
        Core::Hook::Install(0x00A52900, &CEntityScanner::Dtor);
        Core::Hook::Install(0x00A52920, &CVehicleScanner::Ctor);
        Core::Hook::Install(0x00A52940, &CVehicleScanner::Dtor);
        Core::Hook::Install(0x00A52960, &CPedScanner::Ctor);
        Core::Hook::Install(0x00A52980, &CPedScanner::Dtor);
        Core::Hook::Install(0x00A529A0, &CAttractorScanner::Ctor);
        Core::Hook::Install(0x00A529D0, &CAttractorScanner::ConsiderAttractor);
        Core::Hook::Install(0x00A52BA0, &CAttractorScanner::FindClosestPedForAttractor);
        Core::Hook::Install(0x00A52D40, &CPedPotentialCollisionScanner::Scan);
        Core::Hook::Install(0x00A53010, &CVehiclePotentialCollisionScanner::Scan);
        Core::Hook::Install(0x00A53690, &CNearbyFireScanner::Scan);
        Core::Hook::Install(0x00A53980, &CEventScanner::Ctor);
        Core::Hook::Install(0x00A53AD0, &CEventScanner::Dtor);
        Core::Hook::Install(0x00A53B70, &CEventScanner::ScanVehiclePotentialCollision);
        Core::Hook::Install(0x00A53E40, &CInterestingEntities::AddEntity);
        // Not: 0x00A51160, 0x00A51380, 0x00A525B0, 0x00A53460, 0x00A53BC0 pakette ham adresi olmayan
        // CEvent* vtable pointer yazımları içerdiğinden orijinalinde bırakılmıştır.
    }
}
