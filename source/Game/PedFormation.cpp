#include "StdInc.h"
#include "Game/PedFormation.h"
#include "Game/PedData.h"
#include "Core/Hook.h"
#include "Core/Log.h"

#include <cmath>
#include <intrin.h>
#include <numbers>

namespace
{
    // Harici alt sistem rutinleri (pakette disassembly verilmemiş)
    constexpr uintptr_t kAddr_PureCall                 = 0x00401210;
    constexpr uintptr_t kAddr_PedGetHeading            = 0x00441F30;
    constexpr uintptr_t kAddr_GetAngleBetweenPoints    = 0x00A4E320;
    constexpr uintptr_t kAddr_LimitRadianAngle         = 0x00A4E400;
    constexpr uintptr_t kAddr_PedData_GetEntry3C       = 0x00A66B40;
    constexpr uintptr_t kAddr_PedData_GetSlotPtr       = 0x00A66B70;
    constexpr uintptr_t kAddr_PedDataSub8_CountRegular = 0x00A66CF0;

    constexpr uintptr_t kVTable_CPedFormation                       = 0x00DCDC04;
    constexpr uintptr_t kVTable_CPedFormation_Loose                 = 0x00DCDC14;
    constexpr uintptr_t kVTable_CPedFormation_SurroundFacingInwards = 0x00DCDC24;
    constexpr uintptr_t kVTable_CPedFormation_SurroundFacingAhead   = 0x00DCDC34;
    constexpr uintptr_t kVTable_CPedFormation_LineAbreast           = 0x00DCDC44;
    constexpr uintptr_t kVTable_CPedFormation_Arrowhead             = 0x00DCDC54;
    constexpr uintptr_t kVTable_CPedFormation_V                     = 0x00DCDC64;
    constexpr uintptr_t kVTable_CPedFormation_FollowInLine          = 0x00DCDC74;

    constexpr uintptr_t kAddr_ArrowheadInitFlags  = 0x01716BE4;
    constexpr uintptr_t kAddr_ArrowheadRowSpacing = 0x01716BE0;
    constexpr uintptr_t kAddr_ArrowheadColSpacing = 0x01716BDC;

    constexpr uintptr_t kAddr_VInitFlags          = 0x01716BF0;
    constexpr uintptr_t kAddr_VRowSpacing         = 0x01716BEC;
    constexpr uintptr_t kAddr_VColSpacing         = 0x01716BE8;

    constexpr float kPi    = std::numbers::pi_v<float>;
    constexpr float kTwoPi = 2.0f * std::numbers::pi_v<float>;

    // 0x004011D0 (sub_4011D0): RAGE TLS sysMemAllocator::Allocate(size, 16, 0) (vtable[2])
    inline void* RageTlsAlloc(size_t size)
    {
        const uintptr_t tlsArray = __readfsdword(0x2C);
        const uintptr_t tlsBlock = *reinterpret_cast<const uintptr_t*>(tlsArray);
        void* allocator = *reinterpret_cast<void**>(tlsBlock + 8);
        using AllocFn = void*(__thiscall*)(void*, size_t, size_t, uint32);
        return (*reinterpret_cast<AllocFn**>(allocator))[2](allocator, size, 16, 0);
    }

    // 0x005B1C10 (sub_5B1C10): RAGE TLS sysMemAllocator::Free(ptr) (vtable[3])
    inline void RageTlsFree(void* ptr)
    {
        if (!ptr)
            return;
        const uintptr_t tlsArray = __readfsdword(0x2C);
        const uintptr_t tlsBlock = *reinterpret_cast<const uintptr_t*>(tlsArray);
        void* allocator = *reinterpret_cast<void**>(tlsBlock + 8);
        using FreeFn = void(__thiscall*)(void*, void*);
        (*reinterpret_cast<FreeFn**>(allocator))[3](allocator, ptr);
    }

    inline CPedData* GetPedData(void* pedGroup)
    {
        return reinterpret_cast<CPedData*>(reinterpret_cast<uint8*>(pedGroup) + 8);
    }

    inline void* GetLeaderPed(CPedData* pedData)
    {
        return Core::Hook::CallMethod<void*>(kAddr_PedData_GetEntry3C, pedData);
    }

    inline void* GetSlotPed(CPedData* pedData, int32 index)
    {
        return Core::Hook::CallMethod<void*>(kAddr_PedData_GetSlotPtr, pedData, index);
    }

    inline int32 CountRegularSlots(CPedData* pedData)
    {
        return Core::Hook::CallMethod<int32>(kAddr_PedDataSub8_CountRegular, pedData);
    }

    inline float GetPedHeading(void* ped)
    {
        return Core::Hook::CallMethod<float>(kAddr_PedGetHeading, ped);
    }

    inline float GetAngleBetweenPoints(float x1, float y1, float x2, float y2)
    {
        return static_cast<float>(Core::Hook::Call<double>(kAddr_GetAngleBetweenPoints, x1, y1, x2, y2));
    }

    inline float LimitRadianAngle(float angle)
    {
        return static_cast<float>(Core::Hook::Call<double>(kAddr_LimitRadianAngle, angle));
    }

    // CEntity::m_pMatrix (+0x20) -> matrix.pos (mat[12..14])
    inline CVector GetPedPosition(const void* ped)
    {
        const float* mat = *reinterpret_cast<const float* const*>(reinterpret_cast<const uint8*>(ped) + 0x20);
        return CVector(mat[12], mat[13], mat[14]);
    }

    // CPed::m_fCurrentHeading (+0xAB4) (Ped.h görünür olmadığından offset korundu)
    inline float GetPedCachedHeading(const void* ped)
    {
        return *reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(ped) + 0xAB4);
    }

    inline float GetPedMatrixOrFallbackHeading(const void* ped)
    {
        const float* mat = *reinterpret_cast<const float* const*>(reinterpret_cast<const uint8*>(ped) + 0x20);
        if (mat != nullptr)
            return static_cast<float>(std::atan2(static_cast<double>(-mat[4]), static_cast<double>(mat[5])));
        return *reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(ped) + 0x1C);
    }

    inline float ComputeFacingHeading(uint32 flags, void* leader, const CVector& leaderPos, const CVector& slotPos)
    {
        float rawHeading = 0.0f;
        if ((flags & 2u) != 0)
        {
            rawHeading = GetAngleBetweenPoints(leaderPos.x, leaderPos.y, slotPos.x, slotPos.y);
        }
        else if ((flags & 4u) != 0)
        {
            rawHeading = GetAngleBetweenPoints(slotPos.x, slotPos.y, leaderPos.x, leaderPos.y);
        }
        else
        {
            rawHeading = GetPedHeading(leader);
        }
        return LimitRadianAngle(rawHeading);
    }

    bool CalculateWedgeFormation(
        CPedFormation* self,
        void* pedGroup,
        uintptr_t initFlagsAddr,
        uintptr_t rowSpacingAddr,
        uintptr_t colSpacingAddr)
    {
        CPedData* pedData = GetPedData(pedGroup);
        void* leader = GetLeaderPed(pedData);
        const CVector leaderPos = GetPedPosition(leader);
        const float leaderHeading = GetPedCachedHeading(leader);

        float cosH = 1.0f;
        float sinH = 0.0f;
        float negSinH = 0.0f;
        if ((self->m_nFlags & 1u) != 0)
        {
            cosH = std::cos(leaderHeading);
            sinH = std::sin(leaderHeading);
            negSinH = -sinH;
        }

        self->m_leaderSlot.m_vPos = leaderPos;
        self->m_leaderSlot.m_fHeading = leaderHeading;
        self->m_leaderSlot.m_fUnk10 = 1.0f;

        uint32& initFlags = Core::StaticRef<uint32>(initFlagsAddr);
        float& rowSpacing = Core::StaticRef<float>(rowSpacingAddr);
        float& colSpacing = Core::StaticRef<float>(colSpacingAddr);

        if ((initFlags & 1u) == 0)
        {
            initFlags |= 1u;
            rowSpacing = self->m_fSpacing;
        }

        if ((initFlags & 2u) == 0)
        {
            initFlags |= 2u;
            colSpacing = self->m_fSpacing;
        }

        const float halfCol = colSpacing * 0.5f;
        const float halfColX = halfCol * cosH;
        const float halfColY = halfCol * sinH;

        int32 colIdx = 0;
        int32 rowCount = 3;
        int32 rowIdx = 1;

        for (int32 i = 0; i < 7; ++i)
        {
            if (GetSlotPed(pedData, i) != nullptr)
            {
                const float halfRowCount = static_cast<float>(rowCount) * 0.5f;
                const float rowOffset = static_cast<float>(rowIdx) * rowSpacing;

                const float baseX = halfColX + (leaderPos.x - rowOffset * negSinH - (cosH * rowSpacing) * halfRowCount);
                const float baseY = halfColY + (leaderPos.y - rowOffset * cosH    - (sinH * rowSpacing) * halfRowCount);
                const float baseZ = leaderPos.z;

                const float slotX = baseX + (cosH * colSpacing) * static_cast<float>(colIdx);
                const float slotY = baseY + (sinH * colSpacing) * static_cast<float>(colIdx);
                const float slotZ = baseZ;

                self->m_slots[i].m_vPos = CVector(slotX, slotY, slotZ);
                self->m_slots[i].m_fUnk10 = 1.0f;
                self->m_slots[i].m_fHeading = ComputeFacingHeading(self->m_nFlags, leader, leaderPos, self->m_slots[i].m_vPos);

                ++colIdx;
                if (colIdx == rowCount)
                {
                    ++rowIdx;
                    rowCount += 2;
                    colIdx = 0;
                }
            }
        }

        return true;
    }

    inline void InitBaseFormationFields(
        CPedFormation* obj,
        uintptr_t vtableAddr,
        int32 type,
        float spacing,
        float unk0C,
        float unk10,
        uint32 flagsMask,
        uint32 flagsValue)
    {
        for (int32 i = 0; i < 7; ++i)
        {
            obj->m_slots[i].m_nUnk14 = 0;
        }
        obj->m_leaderSlot.m_nUnk14 = 0;

        *reinterpret_cast<uintptr_t*>(obj) = Core::Rebase(vtableAddr);
        obj->m_nType    = type;
        obj->m_fSpacing = spacing;
        obj->m_fUnk0C   = unk0C;
        obj->m_fUnk10   = unk10;
        obj->m_nFlags   = (obj->m_nFlags & flagsMask) | flagsValue;
    }
}

void CPedFormation::InjectHooks()
{
    Core::Hook::Install(0x00CCB8C0, &CPedFormation::ScalarDeletingDestructor_Impl);
    Core::Hook::Install(0x00919B60, &CPedFormation::VFunc01_Impl);
    Core::Hook::Install(0x00CCCF90, &CPedFormation::Create);

    Core::Hook::Install(0x00CCB4E0, &CPedFormation_Loose::Calculate_Impl);
    Core::Hook::Install(0x00CCB620, &CPedFormation_SurroundFacingInwards::Calculate_Impl);
    Core::Hook::Install(0x00CCB8E0, &CPedFormation_SurroundFacingAhead::Calculate_Impl);
    Core::Hook::Install(0x00CCBB50, &CPedFormation_LineAbreast::Calculate_Impl);
    Core::Hook::Install(0x00CCBE20, &CPedFormation_Arrowhead::Calculate_Impl);
    Core::Hook::Install(0x00CCC210, &CPedFormation_V::Calculate_Impl);

    Core::Hook::Install(0x00CCC590, &CPedFormation_FollowInLine::Ctor);
    Core::Hook::Install(0x00CCC640, &CPedFormation_FollowInLine::Calculate_Impl);

    Core::Log::Info("CPedFormation::InjectHooks() installed");
}

// 0x00919B60
bool CPedFormation::VFunc01(int32 a1)
{
    return VFunc01_Impl(a1);
}

// 0x00401210
bool CPedFormation::Calculate(void* pedGroup)
{
    return Core::Hook::CallMethod<bool>(kAddr_PureCall, this, pedGroup);
}

// 0x00CCB8C0
CPedFormation* __thiscall CPedFormation::ScalarDeletingDestructor_Impl(uint8 flags)
{
    *reinterpret_cast<uintptr_t*>(this) = Core::Rebase(kVTable_CPedFormation);
    if ((flags & 1u) != 0)
    {
        RageTlsFree(this);
    }
    return this;
}

// 0x00919B60
bool __thiscall CPedFormation::VFunc01_Impl(int32 /*a1*/)
{
    return true;
}

// 0x00CCCF90
CPedFormation* __cdecl CPedFormation::Create(int32 type)
{
    switch (type)
    {
    case FORMATION_LOOSE:
    {
        auto* obj = static_cast<CPedFormation*>(RageTlsAlloc(sizeof(CPedFormation)));
        if (!obj)
            return nullptr;
        InitBaseFormationFields(obj, kVTable_CPedFormation_Loose, 0, 2.5f, 3.0f, 16.0f, 0xFFFFFF80u, 0x72u);
        return obj;
    }
    case FORMATION_SURROUND_FACING_INWARDS:
    {
        auto* obj = static_cast<CPedFormation*>(RageTlsAlloc(sizeof(CPedFormation)));
        if (!obj)
            return nullptr;
        InitBaseFormationFields(obj, kVTable_CPedFormation_SurroundFacingInwards, 1, 3.0f, 3.0f, 16.0f, 0xFFFFFFA2u, 0x22u);
        return obj;
    }
    case FORMATION_SURROUND_FACING_AHEAD:
    {
        auto* obj = static_cast<CPedFormation*>(RageTlsAlloc(sizeof(CPedFormation)));
        if (!obj)
            return nullptr;
        InitBaseFormationFields(obj, kVTable_CPedFormation_SurroundFacingAhead, 2, 3.0f, 3.0f, 16.0f, 0xFFFFFFA8u, 0x28u);
        return obj;
    }
    case FORMATION_LINE_ABREAST:
    {
        auto* obj = static_cast<CPedFormation*>(RageTlsAlloc(sizeof(CPedFormation)));
        if (!obj)
            return nullptr;
        InitBaseFormationFields(obj, kVTable_CPedFormation_LineAbreast, 3, 2.0f, 3.0f, 16.0f, 0xFFFFFF80u, 0x29u);
        return obj;
    }
    case FORMATION_ARROWHEAD:
    {
        auto* obj = static_cast<CPedFormation*>(RageTlsAlloc(sizeof(CPedFormation)));
        if (!obj)
            return nullptr;
        InitBaseFormationFields(obj, kVTable_CPedFormation_Arrowhead, 4, 2.0f, 3.0f, 16.0f, 0xFFFFFF80u, 0x29u);
        return obj;
    }
    case FORMATION_V:
    {
        auto* obj = static_cast<CPedFormation*>(RageTlsAlloc(sizeof(CPedFormation)));
        if (!obj)
            return nullptr;
        InitBaseFormationFields(obj, kVTable_CPedFormation_V, 5, 2.0f, 3.0f, 16.0f, 0xFFFFFF80u, 0x29u);
        return obj;
    }
    case FORMATION_FOLLOW_IN_LINE:
    {
        auto* obj = static_cast<CPedFormation_FollowInLine*>(RageTlsAlloc(sizeof(CPedFormation_FollowInLine)));
        if (!obj)
            return nullptr;
        return obj->Ctor();
    }
    default:
        return nullptr;
    }
}

// 0x00CCB4E0
bool CPedFormation_Loose::Calculate(void* pedGroup)
{
    return Calculate_Impl(pedGroup);
}

bool __thiscall CPedFormation_Loose::Calculate_Impl(void* pedGroup)
{
    CPedData* pedData = GetPedData(pedGroup);
    void* leader = GetLeaderPed(pedData);
    const CVector leaderPos = GetPedPosition(leader);

    for (int32 i = 0; i < 7; ++i)
    {
        void* slotPed = GetSlotPed(pedData, i);
        if (slotPed != nullptr)
        {
            const CVector slotPos = GetPedPosition(slotPed);
            m_slots[i].m_vPos = leaderPos;
            m_slots[i].m_fHeading = GetAngleBetweenPoints(leaderPos.x, leaderPos.y, slotPos.x, slotPos.y);
            m_slots[i].m_fUnk10 = m_fSpacing;
        }
    }

    return true;
}

// 0x00CCB620
bool CPedFormation_SurroundFacingInwards::Calculate(void* pedGroup)
{
    return Calculate_Impl(pedGroup);
}

bool __thiscall CPedFormation_SurroundFacingInwards::Calculate_Impl(void* pedGroup)
{
    CPedData* pedData = GetPedData(pedGroup);
    void* leader = GetLeaderPed(pedData);
    const CVector leaderPos = GetPedPosition(leader);
    const int32 slotCount = CountRegularSlots(pedData);
    const float angleStep = kTwoPi / static_cast<float>(slotCount);

    float angle = 0.0f;
    for (int32 i = 0; i < 7; ++i)
    {
        if (GetSlotPed(pedData, i) != nullptr)
        {
            float targetAngle = angle;
            if ((m_nFlags & 1u) != 0)
            {
                targetAngle = LimitRadianAngle(GetPedHeading(leader) + angle);
            }

            m_slots[i].m_vPos.x = leaderPos.x - std::sin(targetAngle) * m_fSpacing;
            m_slots[i].m_vPos.y = leaderPos.y + std::cos(targetAngle) * m_fSpacing;
            m_slots[i].m_vPos.z = leaderPos.z;
            m_slots[i].m_fUnk10 = 1.0f;

            float heading = 0.0f;
            if ((m_nFlags & 2u) != 0)
            {
                heading = LimitRadianAngle(angle + kPi);
            }
            else if ((m_nFlags & 4u) != 0)
            {
                heading = LimitRadianAngle(angle);
            }
            else
            {
                heading = GetPedHeading(leader);
            }
            m_slots[i].m_fHeading = heading;

            angle += angleStep;
        }
    }

    m_leaderSlot.m_vPos = leaderPos;
    m_leaderSlot.m_fHeading = GetPedMatrixOrFallbackHeading(leader);
    m_leaderSlot.m_fUnk10 = 1.0f;

    return true;
}

// 0x00CCB8E0
bool CPedFormation_SurroundFacingAhead::Calculate(void* pedGroup)
{
    return Calculate_Impl(pedGroup);
}

bool __thiscall CPedFormation_SurroundFacingAhead::Calculate_Impl(void* pedGroup)
{
    CPedData* pedData = GetPedData(pedGroup);
    void* leader = GetLeaderPed(pedData);
    const CVector leaderPos = GetPedPosition(leader);
    const float leaderHeading = GetPedCachedHeading(leader);
    const int32 slotCount = CountRegularSlots(pedData);
    const float angleStep = kTwoPi / static_cast<float>(slotCount);

    float angle = 0.0f;
    for (int32 i = 0; i < 7; ++i)
    {
        if (GetSlotPed(pedData, i) != nullptr)
        {
            float targetAngle = angle;
            if ((m_nFlags & 1u) != 0)
            {
                targetAngle = LimitRadianAngle(GetPedHeading(leader) + angle);
            }

            m_slots[i].m_vPos.x = leaderPos.x - std::sin(targetAngle) * m_fSpacing;
            m_slots[i].m_vPos.y = leaderPos.y + std::cos(targetAngle) * m_fSpacing;
            m_slots[i].m_vPos.z = leaderPos.z;
            m_slots[i].m_fUnk10 = 1.0f;

            if ((m_nFlags & 2u) != 0)
            {
                (void)LimitRadianAngle(angle + kPi);
            }
            else if ((m_nFlags & 4u) != 0)
            {
                (void)LimitRadianAngle(angle);
            }

            angle += angleStep;
        }
    }

    m_leaderSlot.m_vPos = leaderPos;
    m_leaderSlot.m_fHeading = leaderHeading;
    m_leaderSlot.m_fUnk10 = 1.0f;

    return true;
}

// 0x00CCBB50
bool CPedFormation_LineAbreast::Calculate(void* pedGroup)
{
    return Calculate_Impl(pedGroup);
}

bool __thiscall CPedFormation_LineAbreast::Calculate_Impl(void* pedGroup)
{
    CPedData* pedData = GetPedData(pedGroup);
    void* leader = GetLeaderPed(pedData);
    const CVector leaderPos = GetPedPosition(leader);
    const float leaderHeading = GetPedCachedHeading(leader);

    float dirX = 1.0f;
    float dirY = 0.0f;
    if ((m_nFlags & 1u) != 0)
    {
        dirX = std::cos(leaderHeading);
        dirY = std::sin(leaderHeading);
    }

    m_leaderSlot.m_vPos = leaderPos;
    m_leaderSlot.m_fHeading = leaderHeading;
    m_leaderSlot.m_fUnk10 = 1.0f;

    float sideSign = -1.0f;
    float dist = m_fSpacing;

    for (int32 i = 0; i < 7; ++i)
    {
        if (GetSlotPed(pedData, i) != nullptr)
        {
            const float slotX = (dirX * sideSign) * dist + leaderPos.x;
            const float slotY = (dirY * sideSign) * dist + leaderPos.y;
            const float slotZ = leaderPos.z;

            m_slots[i].m_vPos = CVector(slotX, slotY, slotZ);
            m_slots[i].m_fUnk10 = 1.0f;
            m_slots[i].m_fHeading = ComputeFacingHeading(m_nFlags, leader, leaderPos, m_slots[i].m_vPos);

            if (sideSign > 0.0f)
            {
                dist += m_fSpacing;
            }
            sideSign = -sideSign;
        }
    }

    return true;
}

// 0x00CCBE20
bool CPedFormation_Arrowhead::Calculate(void* pedGroup)
{
    return Calculate_Impl(pedGroup);
}

bool __thiscall CPedFormation_Arrowhead::Calculate_Impl(void* pedGroup)
{
    return CalculateWedgeFormation(this, pedGroup, kAddr_ArrowheadInitFlags, kAddr_ArrowheadRowSpacing, kAddr_ArrowheadColSpacing);
}

// 0x00CCC210
bool CPedFormation_V::Calculate(void* pedGroup)
{
    return Calculate_Impl(pedGroup);
}

bool __thiscall CPedFormation_V::Calculate_Impl(void* pedGroup)
{
    return CalculateWedgeFormation(this, pedGroup, kAddr_VInitFlags, kAddr_VRowSpacing, kAddr_VColSpacing);
}

// 0x00CCC590
CPedFormation_FollowInLine* __thiscall CPedFormation_FollowInLine::Ctor()
{
    InitBaseFormationFields(this, kVTable_CPedFormation_FollowInLine, 6, 2.0f, 1.0f, 5.0f, 0xFFFFFF89u, 9u);
    m_nLastSlotCount = 0;
    m_vLastLeaderPos.x = 9999.9f;
    m_vLastLeaderPos.y = 9999.9f;
    m_vLastLeaderPos.z = 9999.9f;
    return this;
}

// 0x00CCC640
bool CPedFormation_FollowInLine::Calculate(void* pedGroup)
{
    return Calculate_Impl(pedGroup);
}

bool __thiscall CPedFormation_FollowInLine::Calculate_Impl(void* pedGroup)
{
    const float spacingSq = m_fSpacing * m_fSpacing;
    CPedData* pedData = GetPedData(pedGroup);
    const int32 slotCount = CountRegularSlots(pedData);
    void* leader = GetLeaderPed(pedData);

    const CVector leaderPos = GetPedPosition(leader);
    const float leaderHeading = GetPedCachedHeading(leader);

    float deltaX = leaderPos.x - m_vLastLeaderPos.x;
    float deltaY = leaderPos.y - m_vLastLeaderPos.y;
    const float deltaZ = leaderPos.z - m_vLastLeaderPos.z;
    float distSq = deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ;

    if (distSq > 100.0f)
    {
        for (int32 i = 0; i < 8; ++i)
        {
            m_aTrailPos[i].x = leaderPos.x;
            m_aTrailPos[i].y = leaderPos.y;
            m_aTrailPos[i].z = leaderPos.z;
            m_aTrailPos[i].w = m_vLastLeaderPos.w;
            m_aTrailUnk[i] = 6.0f;
            m_aTrailHeadings[i] = leaderHeading;
        }
        m_vLastLeaderPos.x = leaderPos.x;
        m_vLastLeaderPos.y = leaderPos.y;
        m_vLastLeaderPos.z = leaderPos.z;
        deltaX = 0.0f;
        deltaY = 0.0f;
        distSq = 0.001f;
    }

    if (distSq > spacingSq)
    {
        for (int32 i = 7; i > 0; --i)
        {
            m_aTrailPos[i] = m_aTrailPos[i - 1];
            m_aTrailUnk[i] = m_aTrailUnk[i - 1];
            m_aTrailHeadings[i] = m_aTrailHeadings[i - 1];
        }

        m_aTrailPos[0].x = leaderPos.x;
        m_aTrailPos[0].y = leaderPos.y;
        m_aTrailPos[0].z = leaderPos.z;
        m_aTrailPos[0].w = m_vLastLeaderPos.w;
        m_aTrailUnk[0] = 1.0f;

        const float stepX = leaderPos.x - m_vLastLeaderPos.x;
        const float stepY = leaderPos.y - m_vLastLeaderPos.y;
        if (stepX * stepX + stepY * stepY <= 0.05f)
        {
            m_aTrailHeadings[0] = leaderHeading;
        }
        else
        {
            m_aTrailHeadings[0] = GetAngleBetweenPoints(stepX, stepY, 0.0f, 0.0f);
        }

        deltaX = 0.0f;
        deltaY = 0.0f;
        m_vLastLeaderPos.x = leaderPos.x;
        m_vLastLeaderPos.y = leaderPos.y;
        m_vLastLeaderPos.z = leaderPos.z;
        distSq = 0.001f;
    }

    using GetVelFn = CVector*(__thiscall*)(void*, CVector*);
    CVector velTmp{};
    CVector* vel = (*reinterpret_cast<GetVelFn**>(leader))[236 / 4](leader, &velTmp);
    const float speed = std::sqrt(vel->x * vel->x + vel->y * vel->y + vel->z * vel->z);

    if (distSq == 0.0f && slotCount == m_nLastSlotCount)
    {
        m_nLastSlotCount = slotCount;
        return true;
    }

    m_leaderSlot.m_vPos = leaderPos;
    m_leaderSlot.m_fHeading = leaderHeading;
    m_leaderSlot.m_fUnk10 = 1.0f;

    float move2d = std::sqrt(deltaX * deltaX + deltaY * deltaY);
    if (move2d > m_fSpacing)
    {
        move2d = m_fSpacing;
    }
    const float t = move2d / m_fSpacing;

    int32 trailIdx = 0;
    for (int32 i = 0; i < 7; ++i)
    {
        if (GetSlotPed(pedData, i) != nullptr)
        {
            const CPedFormationTrailPoint& curr = m_aTrailPos[trailIdx];
            const CPedFormationTrailPoint& prev = m_aTrailPos[trailIdx + 1];

            const float segX = curr.x - prev.x;
            const float segY = curr.y - prev.y;
            const float segZ = curr.z - prev.z;

            float posX = prev.x + segX * t;
            float posY = prev.y + segY * t;
            float posZ = prev.z + segZ * t;

            if (speed > 0.1f)
            {
                posX += segX * 0.5f;
                posY += segY * 0.5f;
                posZ += segZ * 0.5f;
            }

            m_slots[i].m_vPos = CVector(posX, posY, posZ);
            m_slots[i].m_fHeading = GetAngleBetweenPoints(segX, segY, 0.0f, 0.0f);
            m_slots[i].m_fUnk10 = m_aTrailUnk[trailIdx + 1];

            ++trailIdx;
        }
    }

    m_nLastSlotCount = slotCount;
    return true;
}
