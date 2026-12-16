#include "StdInc.h"
#include "Game/PedData.h"
#include "Game/Ped.h"
#include "Game/PedIntelligence.h"
#include "Game/Vehicle.h"
#include "Game/PedFormation.h"
#include "Core/Hook.h"
#include <Windows.h>
#include <cmath>
#include <cstring>

namespace
{

__declspec(naked) uint8 __cdecl CallSub4833D0_Raw(uintptr_t /*argEax*/, uintptr_t /*fn*/)
{
    __asm
    {
        mov eax, [esp + 4]
        call dword ptr [esp + 8]
        ret
    }
}

// 0x00462F90: Check if network game/session is active
bool IsNetworkGameActive()
{
    const uint8 flag = Core::StaticRef<uint8>(0x18A82DE);
    if (flag == 0)
        return false;

    const int32 idx = Core::StaticRef<int32>(0xF1CC68);
    if (idx == -1)
        return false;

    const auto* arr = reinterpret_cast<const uint32*>(Core::Rebase(0x11A7008));
    if (arr[idx] == 0)
        return false;

    const int32 state = Core::StaticRef<int32>(0x17E49B8);
    if (state < 8 || state > 15)
        return false;

    if (state == 15)
    {
        if (CallSub4833D0_Raw(Core::Rebase(0x1968F40), Core::Rebase(0x004833D0)) == 0)
            return false;
    }
    return true;
}

// 0x00A666E0: Release/acquire ref on CPedData::m_pUnk148 via vtable[21]
void SetUnk148Ref(void*& slot, void* newObj)
{
    if (slot != nullptr)
    {
        auto* vtbl = *reinterpret_cast<void***>(slot);
        using GetCounterFn = uint8*(__thiscall*)(void*);
        uint8* pData = reinterpret_cast<GetCounterFn>(vtbl[21])(slot);
        --pData[0x15];
    }
    slot = newObj;
    if (newObj != nullptr)
    {
        auto* vtbl = *reinterpret_cast<void***>(newObj);
        using GetCounterFn = uint8*(__thiscall*)(void*);
        uint8* pData = reinterpret_cast<GetCounterFn>(vtbl[21])(newObj);
        ++pData[0x15];
    }
}

// 0x00A66070 / 0x00A661E0 helper
void InitGroupTimerRange(int32 type, int32 minNormal, int32 maxNormal, int32 minSpecial, int32 maxSpecial,
                         uint32& outStart, int32& outDuration, int32 offset)
{
    outStart = Core::StaticRef<uint32>(0x11DDE74);
    const bool isSpecial = (type == 2 || type == 0x10 || type == 0x11);
    const int32 minVal = isSpecial ? minSpecial : minNormal;
    const int32 maxVal = isSpecial ? maxSpecial : maxNormal;
    const uint16 r = static_cast<uint16>(Core::GameCRT::Rand());
    const float scale = Core::StaticRef<float>(0xEBE1D8);
    const int32 span = static_cast<int32>(static_cast<float>(r) * scale * static_cast<float>(maxVal - minVal));
    outDuration = minVal + span + offset;
}

// 0x00426910: Walk primary task linked list on CTaskManager
bool HasTaskInChain(const void* taskMgr, int32 taskType, bool respectPriority)
{
    const uint8* task = *reinterpret_cast<const uint8* const*>(taskMgr);
    uint32 prevPrio = task ? ((*reinterpret_cast<const uint32*>(task + 8) >> 1) & 7u) : 0u;
    while (task != nullptr)
    {
        const uint32 prio = (*reinterpret_cast<const uint32*>(task + 8) >> 1) & 7u;
        if (prevPrio < prio && prevPrio < 2u && respectPriority)
            return false;
        if (*reinterpret_cast<const int32*>(task + 4) == taskType)
            return true;
        prevPrio = prio;
        task = *reinterpret_cast<const uint8* const*>(task + 0x0C);
    }
    return false;
}

// 0x00493120: Find first active type-5 node in linked list at mgr + 0x2C
void* FindMgrNodeType5(void* mgr)
{
    const uint8* node = *reinterpret_cast<const uint8* const*>(static_cast<const uint8*>(mgr) + 0x2C);
    while (node != nullptr)
    {
        uint8* data = *reinterpret_cast<uint8* const*>(node + 4);
        if (*reinterpret_cast<const int32*>(data + 0x0C) == 5 &&
            *reinterpret_cast<const uint32*>(data + 0x10) == 0)
        {
            return data;
        }
        node = *reinterpret_cast<const uint8* const*>(node + 8);
    }
    return nullptr;
}

// 0x004A3A70: Check network player slot match on type-2 manager node
bool MatchesLocalPlayerSlot(const void* obj, uint8 val55)
{
    const auto* pBytes = static_cast<const uint8*>(obj);
    if (*reinterpret_cast<const int32*>(pBytes + 8) != 2)
        return true;

    const uint8* table = *reinterpret_cast<const uint8* const*>(pBytes + 0x38);
    const uint8 slotVal = table[static_cast<size_t>(val55) * 2];
    if (slotVal == 0xFFu)
        return true;

    const uint8* playerData = nullptr;
    if ((Core::StaticRef<uint8>(0x18CF5C0) & 2u) != 0 &&
        Core::StaticRef<uint8>(0x18C7EE0) != 0xFFu)
    {
        playerData = reinterpret_cast<const uint8*>(Core::Rebase(0x18C7ED0));
    }
    return playerData != nullptr && slotVal == playerData[0x10];
}

// 0x00CCB440: Validate/apply formation to ped group
bool ApplyFormationToGroup(void* formation, CPedGroup* group)
{
    if (reinterpret_cast<const CPedData*>(&group->m_membership)->GetEntry3C() == nullptr)
        return true;

    auto** vtbl = *reinterpret_cast<void***>(formation);
    using ApplyFn = bool(__thiscall*)(void*, CPedGroup*);
    return reinterpret_cast<ApplyFn>(vtbl[2])(formation, group);
}

} // namespace

void CPedData::InjectHooks()
{
    // Slice 1 (0xA66720..0xA66C6F)
    Core::Hook::Install(0xA66720, &CPedData::Ctor);
    Core::Hook::Install(0xA66830, &CPedData::Dtor);
    Core::Hook::Install(0xA66860, &CPedData::UpdateLodFlags);
    Core::Hook::Install(0xA66B20, &CPedData::HasEntry3C);
    Core::Hook::Install(0xA66B40, &CPedData::GetEntry3C);
    Core::Hook::Install(0xA66B50, &CPedData::HasSlotEntry);
    Core::Hook::Install(0xA66B70, &CPedData::GetSlotPtr);
    Core::Hook::Install(0xA66B80, &CPedData::GetSlotModelIndex);
    Core::Hook::Install(0xA66BB0, &CPedData::FindSlotIndex);
    Core::Hook::Install(0xA66BE0, &CPedData::GetActiveSlotOrder);
    Core::Hook::Install(0xA66C20, &CPedData::IsEntry3C);
    Core::Hook::Install(0xA66C40, &CPedData::HasSlotPtr);

    // Slice 2 (0xA66C70..0xA6701F)
    Core::Hook::Install(0xA66C70, &CPedDataSub8::HasMember);
    Core::Hook::Install(0xA66CA0, &CPedDataSub8::CountAllSlots);
    Core::Hook::Install(0xA66CF0, &CPedDataSub8::CountRegularSlots);
    Core::Hook::Install(0xA66D10, &CPedData::SetFlag56Bit0);
    Core::Hook::Install(0xA66D20, &CPedData::ClearFlag56Bit0AndSetBit2);
    Core::Hook::Install(0xA66D40, &CPedData::CreateDefaultSub50);
    Core::Hook::Install(0xA66D50, &CPedData::SetSub50ByType);
    Core::Hook::Install(0xA66D80, &CPedData::CheckSub55Match);
    Core::Hook::Install(0xA66DC0, &CPedData::SetSub50);
    Core::Hook::Install(0xA66DF0, &CPedData::NotifySub55IfActive);
    Core::Hook::Install(0xA66E40, &CPedData::HasMemberUsingTarget);
    Core::Hook::Install(0xA66EB0, &CPedData::IncrementGlobalCounter);
    Core::Hook::Install(0xA66ED0, &CPedData::GetPedGroupByPed);
    Core::Hook::Install(0xA66EF0, &CPedData::GetPoolIndex);
    Core::Hook::Install(0xA66F20, &CPedData::GetPedSub4DA);
    Core::Hook::Install(0xA66F40, &CPedData::ArePedsInSameGroup);
    Core::Hook::Install(0xA66F70, &CPedData::ResetGroupsByUnk58);
}

// 0xA66720
CPedData* __thiscall CPedData::Ctor()
{
    // 0x8DA800: initialize LOD/history tables at +0x00..+0x72
    std::memset(m_aUnk04, 0, sizeof(m_aUnk04));
    std::memset(m_aUnk30, 0, sizeof(m_aUnk30));
    std::memset(m_aUnk5C, 0, sizeof(m_aUnk5C));
    std::memset(m_aUnk67, 0, sizeof(m_aUnk67));
    m_fUnk00 = 0.0f;
    m_nLodFlags = (m_nLodFlags & 0xE8u) | 0x28u;

    // 0x9E31C0 forwards directly to 0x9E2B10
    Core::Hook::CallMethod<void>(0x9E2B10, m_sub80);

    // 0x9720C0: zero-initialize 0x1A-byte sub-struct at +0x110
    std::memset(m_sub110, 0, sizeof(m_sub110));

    m_fUnk144 = 1.0f;

    m_nUnk12C = 0;
    m_nUnk130 = 0;
    m_nUnk134 = 0;
    m_nUnk138 = 0;
    m_nUnk13C = 0;
    m_nUnk140 = 0;
    m_nUnk141 = 0;
    m_nUnk142 = 0;
    m_nUnk143 = 0;
    m_pUnk148 = nullptr;
    m_nUnk14C = 0;
    m_nUnk150 = 0;
    m_nUnk154 = 0;
    m_nUnk155 = 0;

    m_nUnk170 = 0;
    m_nUnk174 = -1;
    m_nUnk178 = 0;
    m_nUnk17C = 0;
    m_fUnk180 = 0.0f;

    // 0xA66630: zero m_aUnk15C[0..4]
    std::memset(m_aUnk15C, 0, sizeof(m_aUnk15C));

    const uint16 randVal = static_cast<uint16>(Core::GameCRT::Rand());
    const float scaled = static_cast<float>(randVal) * (1.0f / 32768.0f) * (-500.0f);
    const int32 delay = 500 - static_cast<int32>(scaled);

    m_nUnk14C = Core::StaticRef<uint32>(0x11DDE74);
    m_nUnk150 = delay;
    m_nUnk154 = 1;

    InitGroupTimerRange(
        m_nUnk12C,
        Core::StaticRef<int32>(0xF34C1C), Core::StaticRef<int32>(0xF34C20),
        Core::StaticRef<int32>(0xF34C24), Core::StaticRef<int32>(0xF34C28),
        m_nUnk130, m_nUnk134, 0);

    InitGroupTimerRange(
        m_nUnk12C,
        Core::StaticRef<int32>(0xF34C04), Core::StaticRef<int32>(0xF34C08),
        Core::StaticRef<int32>(0xF34C0C), Core::StaticRef<int32>(0xF34C10),
        m_nUnk138, m_nUnk13C, 0);

    m_nUnk158 = 0;
    return this;
}

// 0xA66830
void __thiscall CPedData::Dtor()
{
    SetUnk148Ref(m_pUnk148, nullptr);
    // 0xC28820 is nullsub_9 (no-op) for sub110, sub80, and base
}

// 0xA66860
uint8 __thiscall CPedData::UpdateLodFlags(CPed* ped)
{
    const uint8* pedBytes = reinterpret_cast<const uint8*>(ped);

    bool bPedUnk219 = false;
    bool bInVehicle = false;
    bool bDummyConvert2 = false;
    bool bTask419 = false;
    bool bVehType1 = false;
    bool bPlayerDriver = false;
    bool bPlayerPassenger = false;

    const uint32 entityFlags = *reinterpret_cast<const uint32*>(pedBytes + 0x28);
    if ((entityFlags & 0x3C0u) == 0xC0u)
    {
        bDummyConvert2 = (*reinterpret_cast<const uint8*>(pedBytes + 0xA70) == 2);
        const uint32 pedFlags2 = *reinterpret_cast<const uint32*>(pedBytes + 0x26C);
        bPedUnk219 = (*reinterpret_cast<const uint8*>(pedBytes + 0x219) != 0);
        bInVehicle = ((pedFlags2 & 4u) != 0);
        if (bInVehicle)
        {
            const uint8* pedIntel = *reinterpret_cast<const uint8* const*>(pedBytes + 0x224);
            if (pedIntel != nullptr)
            {
                const uint8* taskMgr = pedIntel + 0x2E0;
                bTask419 = HasTaskInChain(taskMgr, 0x419, false);
            }

            const uint8* myVeh = *reinterpret_cast<const uint8* const*>(pedBytes + 0xB40);
            if (myVeh != nullptr && *reinterpret_cast<const int32*>(myVeh + 0x1354) == 1)
                bVehType1 = true;

            // 0x817F80 calls unprovided-address CPlayerInfo__FindPlayerPedFast
            CVehicle* playerVeh = Core::Hook::Call<CVehicle*>(0x817F80);
            if (playerVeh != nullptr)
            {
                const auto* playerVehBytes = reinterpret_cast<const uint8*>(playerVeh);
                if (*reinterpret_cast<CPed* const*>(playerVehBytes + 0xFA0) == ped)
                    bPlayerDriver = true;
                else if (playerVeh->IsPedPassenger(ped))
                    bPlayerPassenger = true;
            }
        }
    }

    const uint8* mat = *reinterpret_cast<const uint8* const*>(pedBytes + 0x20);
    const float* pos = (mat != nullptr)
        ? reinterpret_cast<const float*>(mat + 0x30)
        : reinterpret_cast<const float*>(pedBytes + 0x10);

    const float dx = pos[0] - Core::StaticRef<float>(0x11DC4E0);
    const float dy = pos[1] - Core::StaticRef<float>(0x11DC4E4);
    const float dz = pos[2] - Core::StaticRef<float>(0x11DC4E8);
    const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);

    const float baseMult = Core::StaticRef<float>(0xF12F70);
    float scale = 0.0f;
    if (bInVehicle)
    {
        if (bPedUnk219)
        {
            scale = baseMult * Core::StaticRef<float>(0xF36D94);
        }
        else
        {
            const float vehMult = Core::StaticRef<float>(0xF36D90);
            scale = baseMult * vehMult;
            if (bVehType1 && Core::StaticRef<int32>(0x10F8044) == 1)
                scale = (vehMult + 8.0f) * Core::StaticRef<float>(0xF12F6C);
        }
    }
    else
    {
        scale = baseMult * Core::StaticRef<float>(0xF36D8C);
    }

    if (bTask419)
        scale = baseMult * Core::StaticRef<float>(0xF36D98);

    const bool isMainThread = (GetCurrentThreadId() == Core::StaticRef<DWORD>(0x108D158));
    const int32 lodSetting = isMainThread
        ? Core::StaticRef<int32>(0xFDCEA4)
        : Core::StaticRef<int32>(0xFDCEAC);
    float lodDistMult = static_cast<float>(lodSetting) * (1.0f / 1280.0f);

    if ((Core::StaticRef<int32>(0x10D0170) == 1
         || Core::StaticRef<int32>(0x10E1984) != -1
         || Core::StaticRef<int32>(0xF0E4A0) == 0x12)
        && Core::StaticRef<int32>(0x10D01A4) != 0)
    {
        lodDistMult = 2.0f;
    }

    bool bit3 = (dist <= lodDistMult * scale);
    const uint8 globalLodFlag = Core::StaticRef<uint8>(0x10F4C32);
    if (bPlayerDriver || (bPlayerPassenger && bVehType1) || globalLodFlag == 0)
        bit3 = true;

    bool bit5 = (dist <= (baseMult * Core::StaticRef<float>(0xF36D9C)) * lodDistMult);
    if (globalLodFlag == 0)
        bit5 = true;

    bool bit4 = (dist > (baseMult * Core::StaticRef<float>(0xF36DA0)) * lodDistMult);
    if (bDummyConvert2)
        bit4 = false;

    const uint8 packed = (bit5 ? 0x20u : 0u) | (bit4 ? 0x10u : 0u) | (bit3 ? 0x08u : 0u);
    m_nLodFlags = (m_nLodFlags & 0xC7u) | packed;
    return m_nLodFlags;
}

// 0xA66B20 (CPedDataSub8 method hooked via CPedData)
int32 __thiscall CPedData::HasEntry3C() const
{
    const auto* sub8 = reinterpret_cast<const CPedDataSub8*>(this);
    if (sub8->m_leaderSlot.m_pPtr != nullptr || sub8->m_leaderSlot.m_nId >= 0)
        return 1;
    return 0;
}

// 0xA66B40
void* __thiscall CPedData::GetEntry3C() const
{
    const auto* sub8 = reinterpret_cast<const CPedDataSub8*>(this);
    return sub8->m_leaderSlot.m_pPtr;
}

// 0xA66B50
int32 __thiscall CPedData::HasSlotEntry(int32 index) const
{
    const auto* sub8 = reinterpret_cast<const CPedDataSub8*>(this);
    const CPedDataSlot& slot = sub8->m_slots[index];
    if (slot.m_pPtr != nullptr || slot.m_nId >= 0)
        return 1;
    return 0;
}

// 0xA66B70
void* __thiscall CPedData::GetSlotPtr(int32 index) const
{
    const auto* sub8 = reinterpret_cast<const CPedDataSub8*>(this);
    return sub8->m_slots[index].m_pPtr;
}

// 0xA66B80
int32 __thiscall CPedData::GetSlotModelIndex(int32 index) const
{
    const auto* sub8 = reinterpret_cast<const CPedDataSub8*>(this);
    const CPedDataSlot& slot = sub8->m_slots[index];
    const auto* obj = static_cast<const uint8*>(slot.m_pPtr);
    if (obj != nullptr)
    {
        const auto* sub6C = *reinterpret_cast<const uint8* const*>(obj + 0x6C);
        if (sub6C != nullptr)
            return static_cast<int32>(*reinterpret_cast<const int16*>(sub6C + 0x0C));
    }
    return slot.m_nId;
}

// 0xA66BB0
int32 __thiscall CPedData::FindSlotIndex(const void* ptr) const
{
    const auto* sub8 = reinterpret_cast<const CPedDataSub8*>(this);
    for (int32 i = 0; i < 7; ++i)
    {
        if (sub8->m_slots[i].m_pPtr == ptr)
            return i;
    }
    return -1;
}

// 0xA66BE0
int32 __thiscall CPedData::GetActiveSlotOrder(const void* ptr) const
{
    const auto* sub8 = reinterpret_cast<const CPedDataSub8*>(this);
    int32 count = 0;
    for (int32 i = 0; i < 7; ++i)
    {
        const CPedDataSlot& slot = sub8->m_slots[i];
        if (slot.m_pPtr == ptr)
            return count;
        if (slot.m_pPtr != nullptr || slot.m_nId >= 0)
            ++count;
    }
    return -1;
}

// 0xA66C20
int32 __thiscall CPedData::IsEntry3C(const void* ptr) const
{
    const auto* sub8 = reinterpret_cast<const CPedDataSub8*>(this);
    if (ptr != nullptr && sub8->m_leaderSlot.m_pPtr == ptr)
        return 1;
    return 0;
}

// 0xA66C40
bool __thiscall CPedData::HasSlotPtr(const void* ptr) const
{
    if (ptr == nullptr)
        return false;

    const auto* sub8 = reinterpret_cast<const CPedDataSub8*>(this);
    for (int32 i = 0; i < 7; ++i)
    {
        if (sub8->m_slots[i].m_pPtr == ptr)
            return true;
    }
    return false;
}

// 0xA66C70
bool __thiscall CPedDataSub8::HasMember(void* ptr)
{
    const auto* view = reinterpret_cast<const CPedData*>(this);
    if (view->HasSlotPtr(ptr))
        return true;
    if (view->IsEntry3C(ptr) != 0)
        return true;
    return false;
}

// 0xA66CA0
int32 __thiscall CPedDataSub8::CountAllSlots()
{
    int32 count = 0;
    for (int32 i = 0; i < 7; ++i)
    {
        if (m_slots[i].m_pPtr != nullptr || m_slots[i].m_nId >= 0)
            ++count;
    }
    if (m_leaderSlot.m_pPtr != nullptr || m_leaderSlot.m_nId >= 0)
        ++count;
    return count;
}

// 0xA66CF0
int32 __thiscall CPedDataSub8::CountRegularSlots()
{
    int32 count = 0;
    for (int32 i = 0; i < 7; ++i)
    {
        if (m_slots[i].m_pPtr != nullptr || m_slots[i].m_nId >= 0)
            ++count;
    }
    return count;
}

// 0xA66D10 (CPedGroup method hooked via CPedData)
void __thiscall CPedData::SetFlag56Bit0()
{
    auto* group = reinterpret_cast<CPedGroup*>(this);
    group->m_nFlags |= 0x1u;
}

// 0xA66D20
void __thiscall CPedData::ClearFlag56Bit0AndSetBit2()
{
    auto* group = reinterpret_cast<CPedGroup*>(this);
    group->m_nFlags = (group->m_nFlags & 0xFFFEu) | 0x4u;
}

// 0xA66D40
void* __cdecl CPedData::CreateDefaultSub50()
{
    return CPedFormation::Create(0);
}

// 0xA66D50
bool __thiscall CPedData::SetSub50ByType(int32 type)
{
    auto* group = reinterpret_cast<CPedGroup*>(this);
    if (group->m_pFormation != nullptr)
    {
        using DtorFn = void(__thiscall*)(void*, int32);
        reinterpret_cast<DtorFn>((*reinterpret_cast<void***>(group->m_pFormation))[0])(group->m_pFormation, 1);
    }

    auto* created = static_cast<CPedFormation*>(CPedFormation::Create(type));
    group->m_pFormation = created;
    return ApplyFormationToGroup(created, group);
}

// 0xA66D80
bool __thiscall CPedData::CheckSub55Match()
{
    if (!IsNetworkGameActive())
        return true;

    void* mgr = Core::StaticRef<void*>(0x18A8300);
    void* obj = FindMgrNodeType5(mgr);
    if (obj == nullptr)
        return true;

    const auto* group = reinterpret_cast<const CPedGroup*>(this);
    return MatchesLocalPlayerSlot(obj, group->m_nUnk55);
}

// 0xA66DC0
bool __thiscall CPedData::SetSub50(void* obj)
{
    auto* group = reinterpret_cast<CPedGroup*>(this);
    if (group->m_pFormation != nullptr)
    {
        using DtorFn = void(__thiscall*)(void*, int32);
        reinterpret_cast<DtorFn>((*reinterpret_cast<void***>(group->m_pFormation))[0])(group->m_pFormation, 1);
    }

    group->m_pFormation = static_cast<CPedFormation*>(obj);
    return ApplyFormationToGroup(obj, group);
}

// 0xA66DF0
void __thiscall CPedData::NotifySub55IfActive()
{
    if (!IsNetworkGameActive())
        return;

    const auto* group = reinterpret_cast<const CPedGroup*>(this);
    if ((group->m_nFlags & 0x4u) == 0)
        return;

    if (!CheckSub55Match())
        return;

    void* obj = FindMgrNodeType5(Core::StaticRef<void*>(0x18A8300));
    if (obj == nullptr)
        return;

    using NotifyFn = void(__thiscall*)(void*, uint32);
    reinterpret_cast<NotifyFn>((*reinterpret_cast<void***>(obj))[0x34 / 4])(obj, static_cast<uint32>(group->m_nUnk55));
}

// 0xA66E40
bool __thiscall CPedData::HasMemberUsingTarget(void* target)
{
    const auto* group = reinterpret_cast<const CPedGroup*>(this);
    const auto* sub8View = reinterpret_cast<const CPedData*>(&group->m_membership);
    for (int32 i = 0; i < 8; ++i)
    {
        const uint8* ped = static_cast<const uint8*>(sub8View->GetSlotPtr(i));
        if (ped == nullptr)
            continue;

        void* veh = *reinterpret_cast<void* const*>(ped + 0xB40);
        if (veh != nullptr && (ped[0x26C] & 0x4u) != 0 && veh == target)
            return true;

        auto* intel = *reinterpret_cast<CPedIntelligence* const*>(ped + 0x224);
        const uint8* task = reinterpret_cast<const uint8*>(intel->FindTaskInAllSlots(0x2DE));
        if (task != nullptr && *reinterpret_cast<void* const*>(task + 0x18) == target)
            return true;
    }
    return false;
}

// 0xA66EB0
void __cdecl CPedData::IncrementGlobalCounter()
{
    if (Core::StaticRef<uint8>(0x1662168) != 0)
        ++Core::StaticRef<uint32>(0x166216C);
}

// 0xA66ED0
void* __cdecl CPedData::GetPedGroupByPed(const void* ped)
{
    const uint8 idx = reinterpret_cast<const uint8*>(ped)[0xD42];
    if (idx == 0xFF)
        return nullptr;

    auto* groups = reinterpret_cast<CPedGroup*>(Core::Rebase(0x1662170));
    return &groups[idx];
}

// 0xA66EF0
int32 __cdecl CPedData::GetPoolIndex(const void* ptr)
{
    const auto* groups = reinterpret_cast<const CPedGroup*>(Core::Rebase(0x1662170));
    for (int32 i = 0; i < 64; ++i)
    {
        if (&groups[i] == ptr)
            return i;
    }
    return -1;
}

// 0xA66F20
int32 __cdecl CPedData::GetPedSub4DA(const void* ped)
{
    const uint8* sub = *reinterpret_cast<const uint8* const*>(reinterpret_cast<const uint8*>(ped) + 0x228);
    return static_cast<int32>(*reinterpret_cast<const int8*>(sub + 0x4DA));
}

// 0xA66F40
bool __cdecl CPedData::ArePedsInSameGroup(void* ped1, void* ped2)
{
    const int32 g1 = static_cast<CPed*>(ped1)->CallUnkA66ED0();
    if (g1 == 0)
        return false;
    const int32 g2 = static_cast<CPed*>(ped2)->CallUnkA66ED0();
    return g1 == g2;
}

// 0xA66F70
void __cdecl CPedData::ResetGroupsByUnk58(uint32 val)
{
    auto* groups = reinterpret_cast<CPedGroup*>(Core::Rebase(0x1662170));
    for (int32 i = 0; i < 64; ++i)
    {
        if (groups[i].m_nUnk58 == val)
        {
            void* defaultObj = CreateDefaultSub50();
            reinterpret_cast<CPedData*>(&groups[i])->SetSub50(defaultObj);
        }
    }
}
