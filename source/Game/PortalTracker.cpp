#include "StdInc.h"
#include "Game/PortalTracker.h"
#include <cmath>

namespace
{
    struct SListNode
    {
        void*      m_pData;
        SListNode* m_pNext;
    };

    struct CSphere
    {
        ScanVec4 m_center;
        float    m_radius;
    };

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

    inline const ScanVec4* GetEntityPos4(const void* entity)
    {
        const uintptr_t mat = PtrAt(entity, 0x20);
        if (mat)
            return reinterpret_cast<const ScanVec4*>(mat + 0x30);
        return reinterpret_cast<const ScanVec4*>(reinterpret_cast<const uint8_t*>(entity) + 0x10);
    }

    inline bool IsVisTrackerVirtual(CPortalTracker* tracker)
    {
        using IsVisFn = uint8_t(__thiscall*)(CPortalTracker*);
        return reinterpret_cast<IsVisFn>(PtrAt(tracker->m_vftable, 0x10))(tracker) != 0;
    }

    inline void CallUpdateVirtual(CPortalTracker* tracker, const ScanVec4* pos, uint8_t bForce)
    {
        using UpdateFn = void(__thiscall*)(CPortalTracker*, const ScanVec4*, uint8_t);
        reinterpret_cast<UpdateFn>(PtrAt(tracker->m_vftable, 0x04))(tracker, pos, bForce);
    }

    inline void CallEntityAddToInterior(CEntity* ent)
    {
        using VoidFn = void(__thiscall*)(CEntity*);
        reinterpret_cast<VoidFn>(PtrAt(PtrAt(ent, 0), 0x18))(ent);
    }

    inline void CallEntityRemoveFromInterior(CEntity* ent)
    {
        using VoidFn = void(__thiscall*)(CEntity*);
        reinterpret_cast<VoidFn>(PtrAt(PtrAt(ent, 0), 0x10))(ent);
    }
}

// ============================================================================
// CPortalTracker — Statik / Global Fonksiyonlar
// ============================================================================

// 0x00B29620
void* __cdecl CPortalTracker::AddToInteriorList(CInteriorInst* interior)
{
    SListNode*& listHead = Core::StaticRef<SListNode*>(0x01690C30);
    if (Core::Hook::CallMethod<uint8_t>(0x00B53470, &listHead, interior))
        return reinterpret_cast<void*>(1);

    void* nodePool = Core::StaticRef<void*>(0x016B7758);
    SListNode* node = Core::Hook::CallMethod<SListNode*>(0x0096D520, nodePool);
    if (node)
    {
        node->m_pData = interior;
        node->m_pNext = listHead;
        listHead = node;
    }
    else
    {
        listHead = nullptr;
    }
    return node;
}

// 0x00B29DA0
uint8_t __cdecl CPortalTracker::ActivateInteriorCallback(CEntity* entity)
{
    const int16_t modelIdx = Field<int16_t>(entity, 0x2E);
    void* modelInfo = (&Core::StaticRef<void*>(0x015F73B0))[modelIdx];
    using GetModelTypeFn = uint8_t(__thiscall*)(void*);
    if (reinterpret_cast<GetModelTypeFn>(PtrAt(PtrAt(modelInfo, 0), 0x0C))(modelInfo) == 2)
    {
        Core::Hook::CallMethod<void>(0x00A40D70, entity);
        AddToInteriorList(reinterpret_cast<CInteriorInst*>(entity));
        Core::Hook::CallMethod<void>(0x00A40BF0, entity, 0, 0);
    }
    return 1;
}

// 0x00B29E50
uint8_t __cdecl CPortalTracker::AddToActiveList(CPortalTracker* tracker)
{
    if (tracker->m_bInActiveList)
        return 0;

    SListNode*& activeList = Core::StaticRef<SListNode*>(0x0169037C);
    if (IsVisTrackerVirtual(tracker))
    {
        void* nodePool = Core::StaticRef<void*>(0x016B7758);
        SListNode* node = Core::Hook::CallMethod<SListNode*>(0x0096D520, nodePool);
        if (node)
            node->m_pData = tracker;
        node->m_pNext = activeList;
        activeList = node;
        tracker->m_bInActiveList = 1;
        return 1;
    }

    CEntity* owner = tracker->m_pOwner;
    if (!owner)
        return 0;

    const uint32_t flags2 = Field<uint32_t>(owner, 0x28);
    const uint32_t entType = (flags2 >> 6) & 0x0F;
    bool shouldAdd = false;

    if (entType == 3) // Ped
    {
        const uint8_t st = Field<uint8_t>(owner, 0xA70);
        shouldAdd = (st == 2 || st == 3);
    }
    else if (entType == 2) // Vehicle
    {
        const uint8_t st = Field<uint8_t>(owner, 0x1108);
        shouldAdd = (st == 2 || st == 5);
    }
    else if (entType == 4) // Object
    {
        const uint8_t st = Field<uint8_t>(owner, 0x22A);
        shouldAdd = (st == 2 || st == 7);
    }
    else
    {
        shouldAdd = ((flags2 & 0x7C00) == 0);
    }

    if (shouldAdd)
    {
        Core::Hook::CallMethod<void>(0x007D9800, &activeList, tracker);
        tracker->m_bInActiveList = 1;
    }
    return 0;
}

// 0x00B29FA0
void __cdecl CPortalTracker::ResetGlobalInteriorState()
{
    CInteriorInst*& curInt  = Core::StaticRef<CInteriorInst*>(0x01690370);
    CInteriorInst*& nextInt = Core::StaticRef<CInteriorInst*>(0x0169036C);
    int32_t& curRoom  = Core::StaticRef<int32_t>(0x00F3BE84);
    int32_t& nextRoom = Core::StaticRef<int32_t>(0x00F3BE80);

    Core::Hook::Call<void>(0x00B29400, curInt, curRoom, 0);
    curInt = nullptr;
    nextInt = nullptr;
    curRoom = -1;
    nextRoom = -1;
}

// 0x00B29FE0
void __cdecl CPortalTracker::UpdateGlobalInteriorState()
{
    CInteriorInst*& curInt  = Core::StaticRef<CInteriorInst*>(0x01690370);
    CInteriorInst*& nextInt = Core::StaticRef<CInteriorInst*>(0x0169036C);
    int32_t& curRoom  = Core::StaticRef<int32_t>(0x00F3BE84);
    int32_t& nextRoom = Core::StaticRef<int32_t>(0x00F3BE80);

    if (curInt != nextInt || curRoom != nextRoom)
    {
        Core::Hook::Call<void>(0x00B29400, curInt, curRoom, 0);
        Core::Hook::Call<void>(0x00B29400, nextInt, nextRoom, 1);
    }
    curRoom = nextRoom;
    if (nextInt != curInt)
        curInt = nextInt;
}

// 0x00B2A050
void __cdecl CPortalTracker::OnInteriorDestroyed(CInteriorInst* interior)
{
    if (Core::StaticRef<CInteriorInst*>(0x0169036C) == interior)
        ResetGlobalInteriorState();
    if (Core::StaticRef<CInteriorInst*>(0x01690370) == interior)
        ResetGlobalInteriorState();
}

// 0x00B2A0D0
void __cdecl CPortalTracker::ResetGlobalInteriorStateThunk()
{
    ResetGlobalInteriorState();
}

// 0x00B2A270
void __cdecl CPortalTracker::ActivateInteriorsNearPos(const float* pos)
{
    CSphere sphere;
    sphere.m_center = { pos[0], pos[1], pos[2], 0.0f };
    sphere.m_radius = 10.0f;
    Core::Hook::Call<void>(0x0081C3D0, &sphere, &ActivateInteriorCallback, nullptr, 0x100, 4);
}

// 0x00B2A470
void __cdecl CPortalTracker::DetermineInteriorForEntity(CEntity* entity, int32_t param, CInteriorInst** outInterior)
{
    CPortalTracker* tracker = reinterpret_cast<CPortalTracker*>(reinterpret_cast<uint8_t*>(entity) + 0x80);
    if (tracker && entity)
    {
        CallUpdateVirtual(tracker, GetEntityPos4(entity), 0);
    }

    *outInterior = nullptr;
    if (!tracker)
        return;

    int32_t roomIdx = -1;
    CInteriorInst* foundInt = nullptr;
    Core::Hook::CallMethod<uint8_t>(0x00B28A30, tracker, &roomIdx, &foundInt, 0.0f);
    if (roomIdx > 0 && foundInt)
    {
        Core::Hook::CallMethod<void>(0x00A3CA40, foundInt, roomIdx);
        *outInterior = foundInt;
        return;
    }

    const ScanVec4* pos = GetEntityPos4(entity);
    CSphere sphere;
    sphere.m_center = *pos;
    sphere.m_radius = 0.1f;
    Core::StaticRef<CInteriorInst*>(0x01690360) = nullptr;
    Core::StaticRef<int32_t>(0x01690364) = param;
    Core::Hook::Call<void>(0x0081C3D0, &sphere, Core::Rebase(0x00B28F90), tracker, 0x180, 4);
    *outInterior = Core::StaticRef<CInteriorInst*>(0x01690360);
}

// 0x00B2A590
void __cdecl CPortalTracker::RemoveFromActiveList(CPortalTracker* tracker)
{
    if (tracker->m_bInActiveList)
    {
        SListNode*& activeList = Core::StaticRef<SListNode*>(0x0169037C);
        Core::Hook::CallMethod<void>(0x007DB8D0, &activeList, tracker);
        tracker->m_bInActiveList = 0;
    }
}

// ============================================================================
// CPortalTracker — Üye Fonksiyonlar
// ============================================================================

// 0x00B29670
CPortalTracker* CPortalTracker::Ctor()
{
    m_vftable = Core::Rebase(0x00DA602C);
    m_pInteriorInst = nullptr;
    m_nRoomIdx = 0;
    m_bLoadCollisions = 0;
    m_bSkipUpdate = 0;
    m_bUnk3F = 0;
    m_pOwner = nullptr;
    m_bInitialized = 0;

    void* nodePool = Core::StaticRef<void*>(0x016B7758);
    SListNode* node = Core::Hook::CallMethod<SListNode*>(0x0096D520, nodePool);
    if (node)
        node->m_pData = this;
    SListNode*& allList = Core::StaticRef<SListNode*>(0x01690378);
    node->m_pNext = allList;
    allList = node;

    m_bInActiveList = 0;
    m_pSecondaryInterior = nullptr;
    m_bProbed = 0;
    m_bForceRescan2 = 0;
    m_bForceRescan = 0;
    return this;
}

// 0x00B296D0 (slot 3)
void CPortalTracker::SetOwner_Impl(CEntity* owner)
{
    m_pOwner = owner;
    if (owner)
    {
        const ScanVec4* pos = GetEntityPos4(owner);
        m_vecOldPos = *pos;
        m_vecCurPos = m_vecOldPos;
    }
}

// 0x00B29730
void CPortalTracker::SetInteriorAndRoom(CInteriorInst* interior, int32_t roomIdx)
{
    m_pInteriorInst = interior;
    m_nRoomIdx = roomIdx;
    if (m_pOwner)
    {
        Field<uint8_t>(m_pOwner, 0x40) = static_cast<uint8_t>(roomIdx);
        void* intPool = Core::StaticRef<void*>(0x0165D2E4);
        Field<int32_t>(m_pOwner, 0x48) = Core::Hook::CallMethod<int32_t>(0x0088F5D0, intPool, m_pInteriorInst);
    }
}

// 0x00B29760 (slot 2)
uint32_t CPortalTracker::ScanUntilProbeTrue_Impl(float probeDist, int32_t hintRoom)
{
    const bool wasInInterior = (m_pOwner && (Field<uint32_t>(m_pOwner, 0x24) & 0x08000000) != 0);

    if (!m_bInitialized && m_pOwner)
        CallUpdateVirtual(this, GetEntityPos4(m_pOwner), 0);

    const int32_t oldRoom = m_nRoomIdx;
    if (m_pInteriorInst && oldRoom > 0)
        Core::Hook::CallMethod<void>(0x00A40710, m_pInteriorInst, this);

    CInteriorInst* oldInterior = m_pInteriorInst;
    m_nRoomIdx = 0;
    m_pInteriorInst = nullptr;

    int32_t roomIdx = 0;
    CInteriorInst* interior = nullptr;
    if (hintRoom != 0 && hintRoom != -1 && hintRoom != 63)
    {
        Core::Hook::CallMethod<uint8_t>(0x00B28A30, this, &roomIdx, &interior, probeDist);
    }

    const bool allowOffsetRetry =
        (Core::StaticRef<int32_t>(0x010D0170) == 1
         || Core::StaticRef<int32_t>(0x010E1984) != -1
         || Core::StaticRef<int32_t>(0x00F0E4A0) == 18);

    if (allowOffsetRetry && !interior && roomIdx <= 0 && hintRoom != 0 && hintRoom != -1 && hintRoom != 63)
    {
        const ScanVec4 savedPos = m_vecCurPos;
        const ScanVec4 offsets[4] = {
            {  1.0f,  0.0f, 0.0f, 0.0f },
            { -1.0f,  0.0f, 0.0f, 0.0f },
            {  0.0f,  1.0f, 0.0f, 0.0f },
            {  0.0f, -1.0f, 0.0f, 0.0f }
        };

        if (hintRoom == -2)
        {
            CInteriorInst* ints[4] = { nullptr, nullptr, nullptr, nullptr };
            int32_t rooms[4] = { 0, 0, 0, 0 };
            int32_t hitCount = 0;

            for (int i = 0; i < 4; ++i)
            {
                m_vecCurPos.x = savedPos.x + offsets[i].x;
                m_vecCurPos.y = savedPos.y + offsets[i].y;
                m_vecCurPos.z = savedPos.z + offsets[i].z;
                Core::Hook::CallMethod<uint8_t>(0x00B28A30, this, &rooms[i], &ints[i], -10.0f);
                if (rooms[i] > 0 && ints[i])
                    ++hitCount;
            }

            if (hitCount > 1)
            {
                for (int i = 0; i < 4; ++i)
                {
                    if (rooms[i] != oldRoom)
                    {
                        interior = ints[i];
                        roomIdx = rooms[i];
                    }
                }
                if (roomIdx <= 0 && !interior)
                {
                    for (int i = 0; i < 4; ++i)
                    {
                        if (rooms[i] == oldRoom)
                        {
                            interior = ints[i];
                            roomIdx = rooms[i];
                        }
                    }
                }
            }
        }
        else
        {
            for (int i = 0; i < 4 && ((!interior && roomIdx <= 0) || (hintRoom > 0 && hintRoom != roomIdx)); ++i)
            {
                m_vecCurPos.x = savedPos.x + offsets[i].x;
                m_vecCurPos.y = savedPos.y + offsets[i].y;
                m_vecCurPos.z = savedPos.z + offsets[i].z;
                Core::Hook::CallMethod<uint8_t>(0x00B28A30, this, &roomIdx, &interior, -10.0f);
            }
        }
        m_vecCurPos = savedPos;
    }

    m_bProbed = 1;
    uint32_t result = 0;

    if (interior && roomIdx > -1)
    {
        const uint32_t numPortals = Core::Hook::CallMethod<uint32_t>(0x00A3C7F0, interior, roomIdx);
        for (uint32_t i = 0; i < numPortals; ++i)
        {
            const int32_t portalIdx = Core::Hook::CallMethod<int32_t>(0x00A3C820, interior, roomIdx, i);
            int32_t destRoom = Core::Hook::CallMethod<int32_t>(0x00A3D0B0, interior, portalIdx, &m_vecCurPos);
            if (Core::Hook::CallMethod<uint8_t>(0x00A3C8C0, interior, roomIdx, i) && destRoom == 0)
            {
                void* portalInst = Core::Hook::CallMethod<void*>(0x00A3DF10, interior, roomIdx, i);
                if (Core::Hook::Call<uint8_t>(0x00405180))
                {
                    if (!portalInst)
                        return 1;
                }
                else if (!portalInst)
                {
                    roomIdx = destRoom;
                    break;
                }

                CInteriorInst* linkedInt = nullptr;
                int32_t linkedPortal = -1;
                Core::Hook::CallMethod<void>(0x00B59C30, portalInst, interior, &linkedInt, &linkedPortal);
                if (Core::Hook::Call<uint8_t>(0x00405180) && !linkedInt)
                    return 1;
                destRoom = Core::Hook::CallMethod<int32_t>(0x00A3CA80, linkedInt, 0, linkedPortal);
                interior = linkedInt;
            }
            if (destRoom > -1)
            {
                roomIdx = destRoom;
                break;
            }
        }
    }
    else if (oldInterior && Field<uint8_t>(oldInterior, 0x74))
    {
        const uint32_t numPortals = Core::Hook::CallMethod<uint32_t>(0x00A3C7F0, oldInterior, 0);
        for (uint32_t i = 0; i < numPortals; ++i)
        {
            const int32_t portalIdx = Core::Hook::CallMethod<int32_t>(0x00A3C820, oldInterior, 0, i);
            int32_t destRoom = Core::Hook::CallMethod<int32_t>(0x00A3D0B0, oldInterior, portalIdx, &m_vecCurPos);
            if (Core::Hook::CallMethod<uint8_t>(0x00A3C8C0, interior, roomIdx, i) && destRoom == 0)
            {
                void* portalInst = Core::Hook::CallMethod<void*>(0x00A3DF10, interior, roomIdx, i);
                if (!portalInst)
                {
                    interior = oldInterior;
                    roomIdx = destRoom;
                    break;
                }
                CInteriorInst* linkedInt = nullptr;
                int32_t linkedPortal = -1;
                Core::Hook::CallMethod<void>(0x00B59C30, portalInst, interior, &linkedInt, &linkedPortal);
                destRoom = Core::Hook::CallMethod<int32_t>(0x00A3CA80, linkedInt, 0, linkedPortal);
                interior = linkedInt;
            }
            if (destRoom > -1)
            {
                interior = oldInterior;
                roomIdx = destRoom;
                break;
            }
        }
    }

    if (roomIdx != 0)
    {
        m_pInteriorInst = interior;
        m_nRoomIdx = roomIdx;
        result = Core::Hook::CallMethod<uint32_t>(0x00A3DEF0, interior);
        if (m_pInteriorInst)
        {
            Core::Hook::CallMethod<void>(0x00A3EF40, m_pInteriorInst, this);
            if (m_pOwner)
            {
                Field<uint8_t>(m_pOwner, 0x40) = static_cast<uint8_t>(m_nRoomIdx);
                void* intPool = Core::StaticRef<void*>(0x0165D2E4);
                Field<int32_t>(m_pOwner, 0x48) = Core::Hook::CallMethod<int32_t>(0x0088F5D0, intPool, m_pInteriorInst);
            }
        }
    }

    if (m_pOwner)
    {
        if (m_pInteriorInst && m_nRoomIdx)
        {
            if (!wasInInterior)
                CallEntityAddToInterior(m_pOwner);
        }
        else if (wasInInterior)
        {
            CallEntityRemoveFromInterior(m_pOwner);
        }
    }
    return result;
}

// 0x00B29DE0
uint8_t CPortalTracker::CheckRemoveFromWorld()
{
    CEntity* owner = m_pOwner;
    if (!owner)
        return 0;
    if (Core::Hook::Call<uint8_t>(0x00B29140, owner))
        return 0;

    void* netObj = Field<void*>(owner, 0x6C);
    if (netObj)
    {
        if (Field<uint8_t>(netObj, 0x0E))
            return 0;
        using CanDeleteFn = uint8_t(__thiscall*)(void*);
        if (!reinterpret_cast<CanDeleteFn>(PtrAt(PtrAt(netObj, 0), 0x60))(netObj))
            return 0;
    }

    if ((Field<uint32_t>(owner, 0x24) & 0x200000) != 0)
        return 0;

    const uint32_t entType = (Field<uint32_t>(owner, 0x28) >> 6) & 0x0F;
    if (entType == 2 && Field<uint32_t>(owner, 0x1354) == 3)
        return 0;

    if (entType == 4 || entType == 2 || entType == 3 || entType == 6)
    {
        using DeleteFn = void(__thiscall*)(CEntity*);
        reinterpret_cast<DeleteFn>(PtrAt(PtrAt(owner, 0), 0x98))(owner);
    }
    return 1;
}

// 0x00B29F70
void CPortalTracker::SetInteriorAndRegister(CInteriorInst* interior, int32_t roomIdx)
{
    if (interior)
    {
        SetInteriorAndRoom(interior, roomIdx);
        Core::Hook::CallMethod<void>(0x00A3EF40, m_pInteriorInst, this);
    }
}

// 0x00B2A080
void CPortalTracker::Dtor()
{
    m_vftable = Core::Rebase(0x00DA602C);
    Core::Hook::CallMethod<void>(0x00B28800, this);

    SListNode*& allList = Core::StaticRef<SListNode*>(0x01690378);
    if (Core::Hook::CallMethod<uint8_t>(0x00B53470, &allList, this))
        Core::Hook::CallMethod<void>(0x007DB8D0, &allList, this);

    SListNode*& activeList = Core::StaticRef<SListNode*>(0x0169037C);
    if (Core::Hook::CallMethod<uint8_t>(0x00B53470, &activeList, this))
        Core::Hook::CallMethod<void>(0x007DB8D0, &activeList, this);
}

// 0x00B2A0E0
void CPortalTracker::MoveToNewLocation(CInteriorInst* interior, int32_t roomIdx)
{
    bool wasInInterior = (m_pOwner && (Field<uint32_t>(m_pOwner, 0x24) & 0x08000000) != 0);
    if (IsVisTrackerVirtual(this))
        wasInInterior = (m_pInteriorInst && m_nRoomIdx > 0);

    if (interior && roomIdx > 0)
    {
        if (!wasInInterior && m_pOwner)
            CallEntityAddToInterior(m_pOwner);

        if (m_pInteriorInst == interior)
        {
            if (roomIdx != m_nRoomIdx)
                Core::Hook::CallMethod<void>(0x00B28840, this, roomIdx);
        }
        else if (wasInInterior)
        {
            Core::Hook::CallMethod<void>(0x00B28800, this);
        }

        SetInteriorAndRoom(interior, roomIdx);
        Core::Hook::CallMethod<void>(0x00A3EF40, interior, this);
    }
    else if (wasInInterior)
    {
        Core::Hook::CallMethod<void>(0x00B28800, this);
        if (m_pOwner)
            CallEntityRemoveFromInterior(m_pOwner);
    }

    if (m_pInteriorInst && m_nRoomIdx > 0)
    {
        m_bUnk3F = 0;
        Core::Hook::CallMethod<int32_t>(0x00A3C7D0, m_pInteriorInst);
    }
    Core::Hook::CallMethod<void>(0x00B287D0, this);
}

// 0x00B2A1B0
uint8_t CPortalTracker::Teleport(int32_t interiorHash, int32_t roomIdx, const ScanVec4* pos)
{
    if (m_pOwner && Field<uint16_t>(m_pOwner, 0x44) != 0xFFFF && Field<uint8_t>(m_pOwner, 0x40) == 63)
        return 1;

    m_vecOldPos = *pos;
    m_vecCurPos = m_vecOldPos;

    if (interiorHash)
    {
        const ScanVec4* ownerPos = GetEntityPos4(m_pOwner);
        CInteriorInst* found = Core::Hook::Call<CInteriorInst*>(0x00A3FB60, ownerPos, interiorHash, 0.1f);
        if (!found || Core::Hook::CallMethod<int32_t>(0x00A3C7D0, found) >= roomIdx)
            MoveToNewLocation(found, roomIdx);
        return 1;
    }

    MoveToNewLocation(nullptr, roomIdx);
    return 1;
}

// 0x00B2A2E0
void CPortalTracker::DetermineInteriorAndRoom(int32_t filterInterior, uint8_t bUseFlag)
{
    if (!m_bInitialized && m_pOwner)
        CallUpdateVirtual(this, GetEntityPos4(m_pOwner), 0);

    if (m_pInteriorInst && m_nRoomIdx > 0)
        Core::Hook::CallMethod<void>(0x00A40710, m_pInteriorInst, this);

    m_nRoomIdx = 0;
    m_pInteriorInst = nullptr;

    CSphere sphere;
    sphere.m_center = m_vecCurPos;
    sphere.m_radius = 0.1f;

    Core::StaticRef<float>(0x00F3BE74) = 1000000.0f;
    Core::StaticRef<CInteriorInst*>(0x0169035C) = nullptr;
    Core::StaticRef<int32_t>(0x00F3BE78) = -1;
    Core::StaticRef<int32_t>(0x01690368) = filterInterior;
    Core::StaticRef<uint8_t>(0x00F3BE7C) = bUseFlag;

    Core::Hook::Call<void>(0x0081C3D0, &sphere, Core::Rebase(0x00B288F0), this, 0x180, 4);
    Core::StaticRef<uint8_t>(0x00F3BE7C) = 1;

    if (Core::StaticRef<int32_t>(0x00F3BE78) != -1)
    {
        m_pInteriorInst = Core::StaticRef<CInteriorInst*>(0x0169035C);
        m_nRoomIdx = Core::StaticRef<int32_t>(0x00F3BE78);
    }

    int32_t probeRoom = 0;
    CInteriorInst* probeInt = nullptr;
    const uint8_t probed = Core::Hook::CallMethod<uint8_t>(0x00B28A30, this, &probeRoom, &probeInt, 0.0f);
    m_bProbed = 0;
    if (probed)
    {
        m_bForceRescan = 0;
        m_bUnk3F = 0;
    }

    if (probeRoom > 0)
    {
        m_nRoomIdx = probeRoom;
        m_pInteriorInst = probeInt;
        m_bProbed = 1;
    }
    else if (probed && !filterInterior)
    {
        m_nRoomIdx = -1;
        m_pInteriorInst = nullptr;
    }

    if (m_pInteriorInst && m_nRoomIdx > 0)
    {
        Core::Hook::CallMethod<void>(0x00A3EF40, m_pInteriorInst, this);
        if (m_pOwner)
        {
            Field<uint8_t>(m_pOwner, 0x40) = static_cast<uint8_t>(m_nRoomIdx);
            void* intPool = Core::StaticRef<void*>(0x0165D2E4);
            Field<int32_t>(m_pOwner, 0x48) = Core::Hook::CallMethod<int32_t>(0x0088F5D0, intPool, m_pInteriorInst);
        }
    }
}

// 0x00B2A840
void CPortalTracker::TryEnterInterior(CInteriorInst* interior)
{
    if (IsVisTrackerVirtual(this))
        return;

    int32_t roomIdx = -1;
    if (m_pOwner)
        m_vecCurPos = *GetEntityPos4(m_pOwner);

    if (Core::Hook::CallMethod<uint8_t>(0x00B28C60, this, interior, &roomIdx) && roomIdx != 0)
    {
        MoveToNewLocation(interior, roomIdx);
        if (m_pOwner)
        {
            Field<uint32_t>(m_pOwner, 0x24) &= ~8u;
            Field<uint32_t>(m_pOwner, 0x24) &= ~0x20000000u;
        }
    }
}

// 0x00B2A8D0 (slot 0)
CPortalTracker* CPortalTracker::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Dtor();
    if ((flags & 1) != 0)
        Core::Hook::Call<void>(0x005B1C10, this);
    return this;
}

// 0x00B2A8F0
void CPortalTracker::SetLoadCollisions(uint8_t enable)
{
    auto updateInteriorCol = [&]() {
        if (m_pInteriorInst && m_pOwner && (Field<uint32_t>(m_pOwner, 0x24) & 0x08000000) != 0)
        {
            if (enable)
                Core::Hook::Call<void>(0x00B295D0, m_pInteriorInst);
            else
                Core::Hook::Call<void>(0x00A3FEE0, m_pInteriorInst);
        }
    };

    if (m_bLoadCollisions != enable)
    {
        if (enable == 1)
            AddToActiveList(this);
        else
            RemoveFromActiveList(this);

        m_bLoadCollisions = enable;
        updateInteriorCol();
    }

    m_bLoadCollisions = enable;
    updateInteriorCol();
}

// 0x00B2A980
void CPortalTracker::FallbackToExterior()
{
    if (!m_pOwner)
        return;

    const uint32_t entType = (Field<uint32_t>(m_pOwner, 0x28) >> 6) & 0x0F;
    if (entType == 4 || entType == 2)
    {
        Field<uint32_t>(m_pOwner, 0x118) |= 8u;
        using UnkDCFn = void(__thiscall*)(CEntity*);
        reinterpret_cast<UnkDCFn>(PtrAt(PtrAt(m_pOwner, 0), 0xDC))(m_pOwner);
    }

    MoveToNewLocation(nullptr, 0);
    Field<uint32_t>(m_pOwner, 0x24) |= 8u;
    SetLoadCollisions(0);
}

// 0x00B2A9D0 (slot 1)
void CPortalTracker::Update_Impl(const ScanVec4* newPos, uint8_t bForce)
{
    if (m_pOwner)
    {
        void* netObj = Field<void*>(m_pOwner, 0x6C);
        if (netObj && Field<uint8_t>(netObj, 0x0E))
            return;
    }

    if (!m_bInitialized)
    {
        m_bInitialized = 1;
        m_vecCurPos = *newPos;
        m_vecOldPos = *newPos;
        return;
    }

    if (m_bLoadCollisions)
    {
        if (m_pInteriorInst)
            Field<uint8_t>(m_pInteriorInst, 0x70) = 1;
        if (m_pSecondaryInterior)
            Field<uint8_t>(m_pSecondaryInterior, 0x70) = 1;
    }

    const uint8_t globalRescan = Core::StaticRef<uint8_t>(0x01690375);
    const float mdx = newPos->x - m_vecCurPos.x;
    const float mdy = newPos->y - m_vecCurPos.y;
    const float mdz = newPos->z - m_vecCurPos.z;
    if (!globalRescan && (mdx * mdx + mdy * mdy + mdz * mdz) < 0.0001f)
        return;

    m_vecOldPos = m_vecCurPos;
    m_vecCurPos = *newPos;
    if (m_bSkipUpdate)
    {
        if (m_pOwner)
            Core::Hook::Call<CPed*>(0x00817F40);
        return;
    }

    const bool wasInInterior = (m_pOwner && (Field<uint32_t>(m_pOwner, 0x24) & 0x08000000) != 0);

    const float sdx = m_vecCurPos.x - m_vecOldPos.x;
    const float sdy = m_vecCurPos.y - m_vecOldPos.y;
    const float sdz = m_vecCurPos.z - m_vecOldPos.z;
    if (globalRescan || m_bForceRescan || m_bForceRescan2 || (sdx * sdx + sdz * sdz + sdy * sdy) > 625.0f)
    {
        DetermineInteriorAndRoom(0, 1);
        m_bForceRescan2 = 0;
        m_vecOldPos = m_vecCurPos;
    }

    Core::StaticRef<uint32_t>(0x01690358) = 0;

    const float dx = m_vecCurPos.x - m_vecOldPos.x;
    const float dy = m_vecCurPos.y - m_vecOldPos.y;
    const float dz = m_vecCurPos.z - m_vecOldPos.z;
    CSphere moveSphere;
    moveSphere.m_center.x = m_vecOldPos.x + dx * 0.5f;
    moveSphere.m_center.y = m_vecOldPos.y + dy * 0.5f;
    moveSphere.m_center.z = m_vecOldPos.z + dz * 0.5f;
    moveSphere.m_center.w = 0.0f;
    float radius = std::sqrt(dx * dx + dz * dz + dy * dy) + 0.5f;
    if (radius > 25.0f)
        radius = 25.0f;
    moveSphere.m_radius = radius;

    const uint8_t isPlayer = (m_pOwner && m_pOwner == reinterpret_cast<CEntity*>(Core::Hook::Call<CPed*>(0x00817F40))) ? 1 : 0;

    if (m_pInteriorInst && m_nRoomIdx > 0)
    {
        using GetRadiusFn = float(__thiscall*)(CInteriorInst*);
        using GetCenterFn = ScanVec4* (__thiscall*)(CInteriorInst*, ScanVec4*);
        ScanVec4 intCenter;
        const float intRadius = reinterpret_cast<GetRadiusFn>(PtrAt(PtrAt(m_pInteriorInst, 0), 0x58))(m_pInteriorInst);
        reinterpret_cast<GetCenterFn>(PtrAt(PtrAt(m_pInteriorInst, 0), 0x54))(m_pInteriorInst, &intCenter);

        CSphere intSphere;
        intSphere.m_center = intCenter;
        intSphere.m_radius = intRadius;

        if (!bForce && !Core::Hook::CallMethod<uint8_t>(0x008EEE40, &moveSphere, &intSphere))
        {
            Core::Hook::CallMethod<void>(0x00A40710, m_pInteriorInst, this);
            m_nRoomIdx = 0;
            m_pInteriorInst = nullptr;
        }
        else
        {
            const uint32_t numPortals = Core::Hook::CallMethod<uint32_t>(0x00A3C7F0, m_pInteriorInst, m_nRoomIdx);
            for (uint32_t i = 0; i < numPortals; ++i)
            {
                uint8_t portalCorners[0x40];
                Core::Hook::CallMethod<void>(0x00A3E720, m_pInteriorInst, m_nRoomIdx, i, portalCorners);
                if (!Core::Hook::CallMethod<uint8_t>(0x00B592F0, portalCorners, &m_vecOldPos, &m_vecCurPos, isPlayer))
                    continue;

                m_bProbed = 0;
                const int32_t destRoom = Core::Hook::CallMethod<int32_t>(0x00A3CA80, m_pInteriorInst, m_nRoomIdx, i);
                if (destRoom != 0)
                {
                    Core::Hook::CallMethod<void>(0x00A40710, m_pInteriorInst, this);
                    m_nRoomIdx = destRoom;
                    break;
                }

                if (!Core::Hook::CallMethod<uint8_t>(0x00A3C8C0, m_pInteriorInst, m_nRoomIdx, i))
                {
                    Core::Hook::CallMethod<void>(0x00A40710, m_pInteriorInst, this);
                    m_pInteriorInst = nullptr;
                    m_nRoomIdx = 0;
                    break;
                }

                void* portalInst = Core::Hook::CallMethod<void*>(0x00A3DF10, m_pInteriorInst, m_nRoomIdx, i);
                if (!portalInst)
                {
                    CSphere querySphere = moveSphere;
                    Core::Hook::Call<void>(0x0081C3D0, &querySphere, Core::Rebase(0x00B29000), this, 0x100, 4);
                    portalInst = Core::Hook::CallMethod<void*>(0x00A3DF10, m_pInteriorInst, m_nRoomIdx, i);
                    if (!portalInst)
                    {
                        if (CheckRemoveFromWorld())
                            break;
                        FallbackToExterior();
                        return;
                    }
                }

                CInteriorInst* linkedInt = nullptr;
                int32_t linkedPortal = -1;
                Core::Hook::CallMethod<void>(0x00B59C30, portalInst, m_pInteriorInst, &linkedInt, &linkedPortal);
                if (!linkedInt || !Field<uint8_t>(linkedInt, 0x73))
                {
                    CSphere querySphere = moveSphere;
                    Core::Hook::Call<void>(0x0081C3D0, &querySphere, Core::Rebase(0x00B29000), this, 0x100, 4);
                    Core::Hook::CallMethod<void>(0x00B59C30, portalInst, m_pInteriorInst, &linkedInt, &linkedPortal);
                }

                if (linkedInt)
                {
                    Core::Hook::CallMethod<void>(0x00A40710, m_pInteriorInst, this);
                    m_pInteriorInst = linkedInt;
                    m_nRoomIdx = Core::Hook::CallMethod<int32_t>(0x00A3CA80, linkedInt, 0, linkedPortal);
                    Core::Hook::CallMethod<void>(0x00A3EF40, m_pInteriorInst, this);
                    if (m_pOwner && (Field<uint32_t>(m_pOwner, 0x28) & 0x3C0) == 0x100)
                    {
                        Field<int16_t>(m_pOwner, 0x44) = -1;
                        Field<int16_t>(m_pOwner, 0x42) = -1;
                    }
                    break;
                }
            }
        }
    }
    else
    {
        CSphere querySphere = moveSphere;
        Core::StaticRef<uint8_t>(0x01690374) = 0;
        m_bProbed = 0;
        Core::Hook::Call<void>(0x0081C3D0, &querySphere, Core::Rebase(0x00B29000), this, 0x180, 4);
        if (!Core::StaticRef<uint8_t>(0x01690374))
            m_pInteriorInst = nullptr;
    }

    m_pSecondaryInterior = nullptr;
    if (m_pInteriorInst && (m_nRoomIdx > 0 || Core::StaticRef<uint32_t>(0x01690358) != 0))
        Core::Hook::CallMethod<void>(0x00A3EF40, m_pInteriorInst, this);

    if (m_bLoadCollisions && m_pInteriorInst)
    {
        if ((m_nRoomIdx != 0 || Core::StaticRef<uint32_t>(0x01690358) != 0) && Field<uint8_t>(m_pInteriorInst, 0x73))
        {
            Core::Hook::Call<void>(0x00B295D0, m_pInteriorInst);
            Core::Hook::Call<void>(0x00B373A0, m_pInteriorInst);
        }

        if (m_nRoomIdx > 0)
        {
            const uint32_t numPortals = Core::Hook::CallMethod<uint32_t>(0x00A3C7F0, m_pInteriorInst, m_nRoomIdx);
            for (uint32_t i = 0; i < numPortals; ++i)
            {
                if (!Core::Hook::CallMethod<uint8_t>(0x00A3C8C0, m_pInteriorInst, m_nRoomIdx, i))
                    continue;
                void* portalInst = Core::Hook::CallMethod<void*>(0x00A3DF10, m_pInteriorInst, m_nRoomIdx, i);
                if (!portalInst)
                    continue;

                using GetCenterFn = ScanVec4* (__thiscall*)(void*, ScanVec4*);
                using GetRadiusFn = float(__thiscall*)(void*);
                ScanVec4 pCenterBuf;
                ScanVec4* pCenter = reinterpret_cast<GetCenterFn>(PtrAt(PtrAt(portalInst, 0), 0x54))(portalInst, &pCenterBuf);
                const float pRadius = reinterpret_cast<GetRadiusFn>(PtrAt(PtrAt(portalInst, 0), 0x58))(portalInst);

                CSphere pSphere;
                pSphere.m_center = *pCenter;
                pSphere.m_radius = pRadius;
                if (Core::Hook::CallMethod<uint8_t>(0x008EEDD0, &pSphere, &m_vecCurPos))
                {
                    CInteriorInst* linkedInt = nullptr;
                    int32_t linkedPortal = 0;
                    Core::Hook::CallMethod<void>(0x00B59C30, portalInst, m_pInteriorInst, &linkedInt, &linkedPortal);
                    if (linkedInt)
                        Core::Hook::Call<void>(0x00B295D0, linkedInt);
                    m_pSecondaryInterior = linkedInt;
                }
            }
        }
    }

    if (m_pOwner)
    {
        if (m_pInteriorInst)
        {
            Field<uint8_t>(m_pOwner, 0x40) = static_cast<uint8_t>(m_nRoomIdx);
            void* intPool = Core::StaticRef<void*>(0x0165D2E4);
            Field<int32_t>(m_pOwner, 0x48) = Core::Hook::CallMethod<int32_t>(0x0088F5D0, intPool, m_pInteriorInst);

            void* streamingMgr = Core::StaticRef<void*>(0x019AB8F0);
            if (Core::Hook::CallMethod<uint8_t>(0x00814880, streamingMgr, 2)
                && m_pOwner == reinterpret_cast<CEntity*>(Core::Hook::Call<CPed*>(0x00817F40))
                && m_nRoomIdx > 0
                && !wasInInterior)
            {
                m_bForceRescan = 0;
            }
        }
        else
        {
            Field<int32_t>(m_pOwner, 0x48) = -1;
        }

        if (m_pInteriorInst && m_nRoomIdx > 0)
        {
            if (!wasInInterior)
                CallEntityAddToInterior(m_pOwner);
        }
        else if (wasInInterior)
        {
            CallEntityRemoveFromInterior(m_pOwner);
            Core::Hook::CallMethod<void>(0x00B287D0, this);
        }
    }
}

// ============================================================================
// CPortalVisTracker
// ============================================================================

// 0x00B29F00 (slot 2)
uint32_t CPortalVisTracker::ScanUntilProbeTrue_Impl(float probeDist, int32_t /*hintRoom*/)
{
    if (m_bInitialized)
    {
        const float* camPos = reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(m_pCamera) + 0x510);
        ScanVec4 pos = { camPos[0], camPos[1], camPos[2], 0.0f };
        CallUpdateVirtual(this, &pos, 0);
    }
    else
    {
        m_bInitialized = 1;
    }
    return CPortalTracker::ScanUntilProbeTrue_Impl(probeDist, -2);
}

// 0x00B2A5B0
CPortalVisTracker* CPortalVisTracker::Ctor()
{
    CPortalTracker::Ctor();
    m_bUnk74 = 0;
    m_pOwner = nullptr;
    m_nUnk78 = 0;
    m_nUnk7C = 0;
    m_nUnkC0 = 0;
    m_vftable = Core::Rebase(0x00DA6044);
    m_bUnk75 = 1;
    return this;
}

// 0x00B2A5E0
void CPortalVisTracker::Dtor()
{
    m_vftable = Core::Rebase(0x00DA6044);
    CPortalTracker::Dtor();
}

// 0x00B2A5F0
void CPortalVisTracker::UpdateFromCamera(const void* camera)
{
    const uint8_t* cam = reinterpret_cast<const uint8_t*>(camera);
    const float angleY = static_cast<float>(std::atan(static_cast<double>(*reinterpret_cast<const float*>(cam + 0x2CC))));
    const float angleX = static_cast<float>(std::atan(static_cast<double>(*reinterpret_cast<const float*>(cam + 0x2C8))));

    m_fFovAngleY1 = angleY;
    m_fFovAngleY2 = angleY;
    m_fFovAngleX1 = angleX;
    m_fFovAngleX2 = angleX;
    m_fNegFovAngleX1 = -angleX;
    m_fNegFovAngleX2 = -angleX;
    m_fNegFovAngleY1 = -angleY;
    m_fNegFovAngleY2 = -angleY;

    const ScanMat34* camMat = reinterpret_cast<const ScanMat34*>(cam + 0x40);
    m_matCamera.right.x = camMat->right.x; m_matCamera.right.y = camMat->right.y; m_matCamera.right.z = camMat->right.z;
    m_matCamera.up.x    = camMat->up.x;    m_matCamera.up.y    = camMat->up.y;    m_matCamera.up.z    = camMat->up.z;
    m_matCamera.at.x    = camMat->at.x;    m_matCamera.at.y    = camMat->at.y;    m_matCamera.at.z    = camMat->at.z;
    m_matCamera.pos.x   = camMat->pos.x;   m_matCamera.pos.y   = camMat->pos.y;   m_matCamera.pos.z   = camMat->pos.z;

    ScanMat34 tmp = m_matCamera;
    Core::Hook::CallMethod<void>(0x00513AA0, &m_matCamera, &tmp);
    m_bUnk74 = 0;
}

// 0x00B2A760
void CPortalVisTracker::UpdateFromEntity(CEntity* entity, const ScanVec4* pos)
{
    if (!m_bSkipEntityCopy && entity)
    {
        const uint32_t entType = (Field<uint32_t>(entity, 0x28) >> 6) & 0x0F;
        if (entType == 4 || entType == 3 || entType == 2)
        {
            MoveToNewLocation(Field<CInteriorInst*>(entity, 0xB0), Field<int32_t>(entity, 0xB8));
            const ScanVec4& entTrackerPos = Field<ScanVec4>(entity, 0xA0);
            m_vecCurPos = entTrackerPos;
            m_vecOldPos = entTrackerPos;
            CallUpdateVirtual(this, pos, 0);
            return;
        }
    }
    CallUpdateVirtual(this, pos, 0);
    m_bSkipEntityCopy = 0;
}

// ============================================================================
// PortalTracker Hook Kurulumu
// ============================================================================
namespace PortalTracker
{
    void InstallHooks()
    {
        Core::Hook::Install(0x00B29620, &CPortalTracker::AddToInteriorList);
        Core::Hook::Install(0x00B29670, &CPortalTracker::Ctor);
        Core::Hook::Install(0x00B296D0, &CPortalTracker::SetOwner_Impl);
        Core::Hook::Install(0x00B29730, &CPortalTracker::SetInteriorAndRoom);
        Core::Hook::Install(0x00B29760, &CPortalTracker::ScanUntilProbeTrue_Impl);
        Core::Hook::Install(0x00B29DA0, &CPortalTracker::ActivateInteriorCallback);
        Core::Hook::Install(0x00B29DE0, &CPortalTracker::CheckRemoveFromWorld);
        Core::Hook::Install(0x00B29E50, &CPortalTracker::AddToActiveList);
        Core::Hook::Install(0x00B29F00, &CPortalVisTracker::ScanUntilProbeTrue_Impl);
        Core::Hook::Install(0x00B29F70, &CPortalTracker::SetInteriorAndRegister);
        Core::Hook::Install(0x00B29FA0, &CPortalTracker::ResetGlobalInteriorState);
        Core::Hook::Install(0x00B29FE0, &CPortalTracker::UpdateGlobalInteriorState);
        Core::Hook::Install(0x00B2A050, &CPortalTracker::OnInteriorDestroyed);
        Core::Hook::Install(0x00B2A080, &CPortalTracker::Dtor);
        Core::Hook::Install(0x00B2A0D0, &CPortalTracker::ResetGlobalInteriorStateThunk);
        Core::Hook::Install(0x00B2A0E0, &CPortalTracker::MoveToNewLocation);
        Core::Hook::Install(0x00B2A1B0, &CPortalTracker::Teleport);
        Core::Hook::Install(0x00B2A270, &CPortalTracker::ActivateInteriorsNearPos);
        Core::Hook::Install(0x00B2A2E0, &CPortalTracker::DetermineInteriorAndRoom);
        Core::Hook::Install(0x00B2A470, &CPortalTracker::DetermineInteriorForEntity);
        Core::Hook::Install(0x00B2A590, &CPortalTracker::RemoveFromActiveList);
        Core::Hook::Install(0x00B2A5B0, &CPortalVisTracker::Ctor);
        Core::Hook::Install(0x00B2A5E0, &CPortalVisTracker::Dtor);
        Core::Hook::Install(0x00B2A5F0, &CPortalVisTracker::UpdateFromCamera);
        Core::Hook::Install(0x00B2A760, &CPortalVisTracker::UpdateFromEntity);
        Core::Hook::Install(0x00B2A840, &CPortalTracker::TryEnterInterior);
        Core::Hook::Install(0x00B2A8D0, &CPortalTracker::ScalarDeletingDtor_Impl);
        Core::Hook::Install(0x00B2A8F0, &CPortalTracker::SetLoadCollisions);
        Core::Hook::Install(0x00B2A980, &CPortalTracker::FallbackToExterior);
        Core::Hook::Install(0x00B2A9D0, &CPortalTracker::Update_Impl);
    }
}
