#include "StdInc.h"
#include "Game/PlayerDummyPed.h"
#include "Core/Hook.h"
#include "Core/Log.h"

#include <cmath>

namespace Game
{

namespace
{

constexpr uintptr_t VTABLE_CPlayerPed = 0x00D819C4;
constexpr uintptr_t VTABLE_CDummyPed  = 0x00DAFA24;

inline void* GetDynSkeleton(CDynamicEntityBase* self)
{
    using GetFragFn = void*(__thiscall*)(void*);
    auto getFrag = reinterpret_cast<GetFragFn*>(self->m_vftable)[40];
    void* frag = getFrag(self);
    if (frag)
    {
        frag = getFrag(self);
        using GetSkelFn = void*(__thiscall*)(void*);
        return (*reinterpret_cast<GetSkelFn**>(frag))[56](frag);
    }
    return self->m_pSkeleton;
}

inline void* GetDynPhysInst(CDynamicEntityBase* self)
{
    using GetFragFn = void*(__thiscall*)(void*);
    void* inst = reinterpret_cast<GetFragFn*>(self->m_vftable)[40](self);
    return inst ? inst : self->m_pPhysicsInst;
}

inline int GetPedBoneIndex(void* entity, int boneTag)
{
    const int16_t modelIdx = *reinterpret_cast<const int16_t*>(reinterpret_cast<uintptr_t>(entity) + 0x2E);
    void** modelTable = &Core::StaticRef<void*>(0x015F73B0);
    void* mi = modelTable[modelIdx];
    using GetBoneFn = int(__thiscall*)(void*, int);
    return (*reinterpret_cast<GetBoneFn**>(mi))[14](mi, boneTag);
}

inline void ExpandRect2D(float* rect, float x, float y)
{
    if (x < rect[0]) rect[0] = x;
    if (x > rect[2]) rect[2] = x;
    if (y < rect[3]) rect[3] = y;
    if (y > rect[1]) rect[1] = y;
}

inline void TransformPtByEntity(CDynamicEntityBase* self, const PedVec3& pt, float& outX, float& outY)
{
    if (self->m_pMatrix)
    {
        const IntMat34* m = self->m_pMatrix;
        outX = m->at.x * pt.z + m->up.x * pt.y + m->right.x * pt.x + m->pos.x;
        outY = m->at.y * pt.z + m->up.y * pt.y + m->right.y * pt.x + m->pos.y;
    }
    else
    {
        PedVec3 res;
        Core::Hook::Call<void*>(0x009E77F0, &res, &self->m_vecPos.x, &pt);
        outX = res.x;
        outY = res.y;
    }
}

} // namespace

// ============================================================================
// CDynamicEntityBase
// ============================================================================

// 0x009E0410
int CDynamicEntityBase::AddToInterior_Impl()
{
    if (m_nInteriorHash > -1)
    {
        void* interior = Core::Hook::CallMethod<void*>(0x00A4C560, Core::StaticRef<void*>(0x0165D2E4), m_nInteriorHash);
        Core::StaticRef<void*>(0x01639450) = interior;
        if (interior)
            return Core::Hook::CallMethod<int>(0x00A40220, interior, this, static_cast<int>(m_nUnk44));
    }
    return m_nInteriorHash;
}

// 0x009E0440
int CDynamicEntityBase::RemoveFromInterior_Impl()
{
    int res = m_nInteriorHash;
    if (m_nInteriorHash > -1)
    {
        void* interior = Core::Hook::CallMethod<void*>(0x00A4C560, Core::StaticRef<void*>(0x0165D2E4), m_nInteriorHash);
        res = reinterpret_cast<int>(interior);
        if (interior)
            res = Core::Hook::CallMethod<int>(0x00A41600, interior, this);
    }
    *reinterpret_cast<uint32_t*>(m_portalTracker + 0x30) = 0;
    *reinterpret_cast<uint32_t*>(m_portalTracker + 0x38) = 0;
    m_nInteriorIndex = 0;
    m_nInteriorHash  = -1;
    return res;
}

// 0x009E0490
double CDynamicEntityBase::GetBoundRadius_Impl()
{
    void* inst = GetDynPhysInst(this);
    if (inst)
    {
        const uintptr_t arch = *reinterpret_cast<const uintptr_t*>(reinterpret_cast<uintptr_t>(inst) + 4);
        const uintptr_t bound = *reinterpret_cast<const uintptr_t*>(arch + 0x0C);
        return *reinterpret_cast<const float*>(bound + 8) + m_fBoundRadiusOffset;
    }
    void** modelTable = &Core::StaticRef<void*>(0x015F73B0);
    const uintptr_t mi = reinterpret_cast<uintptr_t>(modelTable[m_nModelIndex]);
    return *reinterpret_cast<const float*>(mi + 0x1C) + m_fBoundRadiusOffset;
}

// 0x009E04D0
PedVec3* CDynamicEntityBase::GetWorldBoundCentre_Impl(PedVec3* out)
{
    const float* inst = static_cast<const float*>(GetDynPhysInst(this));
    if (inst)
    {
        const uintptr_t arch = *reinterpret_cast<const uintptr_t*>(reinterpret_cast<uintptr_t>(inst) + 4);
        const float* bound = *reinterpret_cast<const float**>(arch + 0x0C);
        const float bx = bound[12], by = bound[13], bz = bound[14];
        out->x = inst[12] * bz + inst[8]  * by + inst[4] * bx + inst[16];
        out->y = inst[13] * bz + inst[9]  * by + inst[5] * bx + inst[17];
        out->z = inst[14] * bz + inst[10] * by + inst[6] * bx + inst[18];
        return out;
    }
    Core::Hook::CallMethod<float*>(0x009E8280, this, &out->x);
    return out;
}

// 0x009E05C0
PedVec3* CDynamicEntityBase::GetBoundCentreTransformed_Impl(PedVec3* out)
{
    void* inst = GetDynPhysInst(this);
    if (inst)
    {
        const uintptr_t arch = *reinterpret_cast<const uintptr_t*>(reinterpret_cast<uintptr_t>(inst) + 4);
        const uintptr_t bound = *reinterpret_cast<const uintptr_t*>(arch + 0x0C);
        return Core::Hook::CallMethod<PedVec3*>(0x007D6880, this, out, reinterpret_cast<void*>(bound + 0x30));
    }
    return Core::Hook::CallMethod<PedVec3*>(0x009E8390, this, &out->x);
}

// 0x009E0610
double CDynamicEntityBase::GetBoundSphere_Impl(PedVec3* outCentre)
{
    void* inst = GetDynPhysInst(this);
    if (!inst)
        return Core::Hook::CallMethod<double>(0x009E8490, this, &outCentre->x);

    const uintptr_t arch = *reinterpret_cast<const uintptr_t*>(reinterpret_cast<uintptr_t>(inst) + 4);
    const uintptr_t bound = *reinterpret_cast<const uintptr_t*>(arch + 0x0C);
    Core::Hook::CallMethod<void*>(0x007D6880, this, outCentre, reinterpret_cast<void*>(bound + 0x30));
    return *reinterpret_cast<const float*>(bound + 8);
}

// 0x009E0660
const PedVec3* CDynamicEntityBase::GetBoundCentre_Impl()
{
    void* inst = GetDynPhysInst(this);
    if (inst)
    {
        const uintptr_t arch = *reinterpret_cast<const uintptr_t*>(reinterpret_cast<uintptr_t>(inst) + 4);
        const uintptr_t bound = *reinterpret_cast<const uintptr_t*>(arch + 0x0C);
        return reinterpret_cast<const PedVec3*>(bound + 0x20);
    }
    return Core::Hook::CallMethod<const PedVec3*>(0x009E6AF0, this);
}

// 0x009E0690
const PedVec3* CDynamicEntityBase::GetBoundBoxMin_Impl()
{
    void* inst = GetDynPhysInst(this);
    if (inst)
    {
        const uintptr_t arch = *reinterpret_cast<const uintptr_t*>(reinterpret_cast<uintptr_t>(inst) + 4);
        const uintptr_t bound = *reinterpret_cast<const uintptr_t*>(arch + 0x0C);
        return reinterpret_cast<const PedVec3*>(bound + 0x10);
    }
    return Core::Hook::CallMethod<const PedVec3*>(0x009E6B00, this);
}

// 0x009E06C0
float* CDynamicEntityBase::GetWorldBoundRect_Impl(float* outRect)
{
    outRect[0] =  1000000.0f;
    outRect[3] =  1000000.0f;
    outRect[2] = -1000000.0f;
    outRect[1] = -1000000.0f;

    PedVec3 bmin, bmax;
    void* inst = GetDynPhysInst(this);
    if (inst)
    {
        const uintptr_t arch = *reinterpret_cast<const uintptr_t*>(reinterpret_cast<uintptr_t>(inst) + 4);
        const float* bound = *reinterpret_cast<const float**>(arch + 0x0C);
        bmin = { bound[8], bound[9], bound[10] };
        bmax = { bound[4], bound[5], bound[6] };
    }
    else
    {
        void** modelTable = &Core::StaticRef<void*>(0x015F73B0);
        const float* mi = static_cast<const float*>(modelTable[m_nModelIndex]);
        bmin = { mi[8],  mi[9],  mi[10] };
        bmax = { mi[12], mi[13], mi[14] };
    }

    float wx, wy;
    TransformPtByEntity(this, bmin, wx, wy);
    ExpandRect2D(outRect, wx, wy);

    TransformPtByEntity(this, bmax, wx, wy);
    ExpandRect2D(outRect, wx, wy);

    const PedVec3 c3 = { bmax.x, bmin.y, bmin.z };
    TransformPtByEntity(this, c3, wx, wy);
    ExpandRect2D(outRect, wx, wy);

    const PedVec3 c4 = { bmin.x, bmax.y, bmax.z };
    TransformPtByEntity(this, c4, wx, wy);
    ExpandRect2D(outRect, wx, wy);

    return outRect;
}

// 0x009E0BD0
float* CDynamicEntityBase::CalcWorldBoundBox_Impl(float* outBox)
{
    float maxX, maxY, maxZ, minX, minY, minZ;
    void* inst = GetDynPhysInst(this);
    if (inst)
    {
        const uintptr_t arch = *reinterpret_cast<const uintptr_t*>(reinterpret_cast<uintptr_t>(inst) + 4);
        const float* bound = *reinterpret_cast<const float**>(arch + 0x0C);
        maxX = bound[4]; maxY = bound[5]; maxZ = bound[6];
        minX = bound[8]; minY = bound[9]; minZ = bound[10];
    }
    else
    {
        void** modelTable = &Core::StaticRef<void*>(0x015F73B0);
        const float* mi = static_cast<const float*>(modelTable[m_nModelIndex]);
        maxX = mi[12]; maxY = mi[13]; maxZ = mi[14];
        minX = mi[8];  minY = mi[9];  minZ = mi[10];
    }

    alignas(16) IntMat34 tempMat;
    const IntMat34* m = m_pMatrix;
    if (!m)
    {
        Core::Hook::CallMethod<void>(0x009E9440, &m_vecPos, &tempMat);
        m = &tempMat;
    }

    const float halfX = Core::StaticRef<float>(0x0108A350);
    const float halfY = Core::StaticRef<float>(0x0108A354);
    const float halfZ = Core::StaticRef<float>(0x0108A358);

    const float cx = (maxX + minX) * halfX;
    const float cy = (maxY + minY) * halfY;
    const float cz = (maxZ + minZ) * halfZ;
    const float ex = (maxX - minX) * halfX;
    const float ey = (maxY - minY) * halfY;
    const float ez = (maxZ - minZ) * halfZ;

    const float wcx = m->right.x * cx + m->up.x * cy + m->at.x * cz + m->pos.x;
    const float wcy = m->right.y * cx + m->up.y * cy + m->at.y * cz + m->pos.y;
    const float wcz = m->right.z * cx + m->up.z * cy + m->at.z * cz + m->pos.z;

    const float wex = std::fabs(m->right.x) * ex + std::fabs(m->right.y) * ey + std::fabs(m->right.z) * ez;
    const float wey = std::fabs(m->up.x)    * ex + std::fabs(m->up.y)    * ey + std::fabs(m->up.z)    * ez;
    const float wez = std::fabs(m->at.x)    * ex + std::fabs(m->at.y)    * ey + std::fabs(m->at.z)    * ez;

    outBox[0] = wcx - wex;
    outBox[1] = wcy - wey;
    outBox[2] = wcz - wez;
    outBox[4] = wcx + wex;
    outBox[5] = wcy + wey;
    outBox[6] = wcz + wez;
    return outBox;
}

// 0x009E18A0
void CDynamicEntityBase::UpdateSkeletonOrUnk_Impl(void* arg)
{
    Core::Hook::CallMethod<int>(0x009E6A10, this, reinterpret_cast<int>(arg));
    if (m_pSkeleton)
        Core::Hook::CallMethod<int>(0x0053BDA0, arg, reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(m_pSkeleton) + 4));
    if (m_pAnimBlender)
        Core::Hook::CallMethod<int>(0x009EBE30, m_pAnimBlender, arg);
    if (m_pCrAnimRef && m_pCrAnimObj)
    {
        const uintptr_t res = Core::Hook::CallMethod<uintptr_t>(0x0059A640, m_pCrAnimObj, 3);
        if (res)
            Core::Hook::CallMethod<uint32_t>(0x00CBA1F0, arg, reinterpret_cast<void*>(res + 0x18));
    }
}

// 0x009E1960
void CDynamicEntityBase::AddToWorldSectors_Impl()
{
    if ((m_nFlags2 & 0x3C0u) == 0x40u)
    {
        Core::Hook::CallMethod<int>(0x009E6D80, this);
        return;
    }

    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    Core::Hook::CallMethod<int>(0x009E0090, this, &x0, &y0, &x1, &y1);

    void* entryPool  = Core::StaticRef<void*>(0x01706E98);
    void* doublePool = Core::StaticRef<void*>(0x016B775C);
    const uint32_t entType = (m_nFlags2 >> 6) & 0xFu;

    for (int y = y0; y <= y1; ++y)
    {
        for (int x = x0; x <= x1; ++x)
        {
            const int cell = ((y & 0xF) << 4) + (x & 0xF);
            void** sectorBase = reinterpret_cast<void**>(Core::Rebase(0x011A7160) + cell * 20);
            const int cx = (x <= 0) ? 0 : (x >= 119 ? 119 : x);
            const int cy = (y <= 0) ? 0 : (y >= 119 ? 119 : y);

            void** head = nullptr;
            switch (entType)
            {
                case 2: head = sectorBase; break;
                case 3: head = sectorBase + 1; break;
                case 4: head = sectorBase + 2; break;
                case 6: head = reinterpret_cast<void**>(Core::Rebase(0x011A856C) + (cy * 120 + cx) * 12); break;
                default: break;
            }

            void** entry = Core::Hook::CallMethod<void**>(0x0096D520, entryPool);
            if (entry)
            {
                void** node = Core::Hook::CallMethod<void**>(0x0096D520, doublePool);
                if (node)
                    node[0] = this;
                node[2] = nullptr;
                node[1] = *head;
                if (*head)
                    static_cast<void**>(*head)[2] = node;
                *head = node;
                entry[1] = node;
                entry[2] = sectorBase;
                entry[0] = head;
            }
            entry[3] = nullptr;
            entry[4] = m_pSectorList;
            if (m_pSectorList)
                static_cast<void**>(m_pSectorList)[3] = entry;
            m_pSectorList = entry;
        }
    }
}

// 0x009E1B70
void CDynamicEntityBase::UpdateAnim_Impl()
{
    m_nDynFlagsF4 = static_cast<uint8_t>((m_nDynFlagsF4 & 0x9Fu) | ((m_nDynFlagsF4 & 0x20u) << 1));
    // Global zero/offset vec4 at 0x018A8C60..0x018A8C6C (0x018A8C6C = unk_18A8C6C)
    m_vecAnimDelta.x = Core::StaticRef<float>(0x018A8C60);
    m_vecAnimDelta.y = Core::StaticRef<float>(0x018A8C64);
    m_vecAnimDelta.z = Core::StaticRef<float>(0x018A8C68);
    m_vecAnimDelta.w = Core::StaticRef<float>(0x018A8C6C);

    m_nDynFlagsF4 &= ~0x10u;
    const bool needUpdate = (m_nDynFlagsF4 & 0x84u) != 0;
    m_fAnimRotDelta = 0.0f;
    m_nDynFlagsF4 &= 0x7Fu;

    using BoolVFn = uint8_t(__thiscall*)(void*);
    auto* vt = reinterpret_cast<BoolVFn*>(m_vftable);
    const uint32_t entType = (m_nFlags2 >> 6) & 0xFu;

    if (!needUpdate && entType != 3 && entType != 6 && !vt[9](this) && !vt[10](this) && !vt[11](this))
        return;

    if (Core::Hook::Call<uint8_t>(0x007955D0))
        return;

    if (!GetDynSkeleton(this) || !m_pAnimBlender || (m_nDynFlagsF4 & 1u) == 0)
        return;

    float dt = (vt[9](this) || vt[11](this) || vt[10](this)) ? 0.0f : Core::StaticRef<float>(0x011DDE7C);
    if (Core::StaticRef<uint8_t>(0x010C7CD0) != 0)
        dt = Core::StaticRef<float>(0x011DDE8C);

    Core::Hook::CallMethod<int>(0x009EFB80, m_pAnimBlender, this, dt);
}

// 0x009E1ED0
void CDynamicEntityBase::RemoveFromWorldSectors_Impl()
{
    if ((m_nFlags2 & 0x3C0u) == 0x40u)
    {
        Core::Hook::CallMethod<void>(0x009EA680, this);
        return;
    }

    void* doublePool = Core::StaticRef<void*>(0x016B775C);
    void* entryPool  = Core::StaticRef<void*>(0x01706E98);

    void** entry = static_cast<void**>(m_pSectorList);
    while (entry)
    {
        void** head = static_cast<void**>(entry[0]);
        void** node = static_cast<void**>(entry[1]);
        if (*head == node)
            *head = node[1];
        if (node[2])
            static_cast<void**>(node[2])[1] = node[1];
        if (node[1])
            static_cast<void**>(node[1])[2] = node[2];
        Core::Hook::CallMethod<void>(0x00C79660, doublePool, node);

        void** next = static_cast<void**>(entry[4]);
        if (m_pSectorList == entry)
            m_pSectorList = next;
        if (entry[3])
            static_cast<void**>(entry[3])[4] = next;
        if (next)
            next[3] = entry[3];
        Core::Hook::CallMethod<void>(0x00C79660, entryPool, entry);
        entry = next;
    }
}

// 0x009E22A0
void CDynamicEntityBase::CleanupDynamicData_Impl()
{
    m_nDynFlagsF4 &= ~1u;
    Core::Hook::CallMethod<void>(0x009E2270, this);
    Core::Hook::CallMethod<void>(0x009E6A80, this);
    Core::Hook::CallMethod<void>(0x009E1E70, this);
    Core::Hook::CallMethod<void>(0x009E1870, this);
}

// ============================================================================
// CPhysicalBase
// ============================================================================

// 0x00A48E40
void* CPhysicalBase::SetPosition_Impl(const float* pos, uint8_t skipPhysics, int arg)
{
    void* result = m_pMatrix;
    if (m_pMatrix)
    {
        m_pMatrix->pos.x = pos[0];
        m_pMatrix->pos.y = pos[1];
        m_pMatrix->pos.z = pos[2];
        m_pMatrix->pos.w = pos[3];
    }
    else
    {
        result = const_cast<float*>(pos);
        m_vecPos.x = pos[0];
        m_vecPos.y = pos[1];
        m_vecPos.z = pos[2];
    }

    if (m_pMatrix && !skipPhysics)
    {
        using SyncPhysFn = void*(__thiscall*)(void*, int);
        return reinterpret_cast<SyncPhysFn*>(m_vftable)[45](this, arg); // +0xB4
    }
    return result;
}

// 0x00A48EB0
void CPhysicalBase::SetMatrixAndWarp_Impl(const PedMat34* mat, uint8_t skipPhysics, int warpArg)
{
    alignas(16) PedMat34 localMat = *mat;
    if (!Core::Hook::CallMethod<uint8_t>(0x0089BA00, &localMat, 0.02f))
        Core::Hook::CallMethod<int>(0x0089E6B0, &localMat);

    Core::Hook::CallMethod<void>(0x009EAF60, this, &localMat, 0, 0);
    if (m_pMatrix && !skipPhysics)
    {
        using SyncPhysFn = void(__thiscall*)(void*, int);
        reinterpret_cast<SyncPhysFn*>(m_vftable)[45](this, warpArg); // +0xB4
    }
}

// ============================================================================
// CPlayerPed / CPed Virtuals
// ============================================================================

// 0x00447BA0
uint8_t CPlayerPed::CanConvertToDummyDefault_Impl()
{
    return Core::Hook::CallMethod<uint8_t>(0x008A33F0, this, static_cast<uint8_t>(0), static_cast<uint8_t>(1));
}

// 0x0089C520
int8_t CPlayerPed::ResetSubObj89C520_Impl()
{
    if (!Core::Hook::CallMethod<uint8_t>(0x009E7CF0, this))
        return 0;
    void* propData = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(m_pPedData) + 0x80);
    Core::Hook::Call<int>(0x009E3110, this, propData, m_pPedData);
    Core::Hook::Call<int>(0x008DB8B0, this, propData, m_pPedData);
    return 1;
}

// 0x0089C560
int CPlayerPed::UpdateUnk7C0And7C4_Impl(int arg)
{
    int res = 0;
    using UpdateFn = int(__thiscall*)(void*, int);
    if (m_pAnimBlendInst)
        res = (*reinterpret_cast<UpdateFn**>(m_pAnimBlendInst))[2](m_pAnimBlendInst, arg);
    if (m_pRagdollInst)
        return (*reinterpret_cast<UpdateFn**>(m_pRagdollInst))[2](m_pRagdollInst, arg);
    return res;
}

// 0x0089C5A0
void CPlayerPed::DeleteDrawHandlerThunk_Impl()
{
    Core::Hook::CallMethod<void>(0x009E6A80, this);
}

// 0x0089D360
int CPlayerPed::UpdateUnk137_Impl()
{
    void* evtGroup = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(m_pPedIntelligence) + 0x84);
    Core::Hook::CallMethod<int>(0x00AA7D70, evtGroup);
    Core::Hook::CallMethod<void>(0x00AA7E00, evtGroup, static_cast<uint8_t>(1));
    return Core::Hook::CallMethod<int>(0x00AA7DA0, evtGroup);
}

// 0x0089E4B0
int CPlayerPed::SetUnkFlag20AndNotifyD68_Impl(uint8_t flag)
{
    int res = static_cast<int>((m_nFlags ^ (static_cast<uint32_t>(flag) << 5)) & 0x20u);
    m_nFlags ^= static_cast<uint32_t>(res);
    using NotifyFn = int(__thiscall*)(void*, uint32_t);
    for (int i = 0; i < 4; ++i)
    {
        if (m_apSubObjD68[i])
            res = (*reinterpret_cast<NotifyFn**>(m_apSubObjD68[i]))[12](m_apSubObjD68[i], static_cast<uint32_t>(flag)); // +0x30
    }
    return res;
}

// 0x0089ED00
void* CPlayerPed::SetPedHeading_Impl(float heading)
{
    if (m_pPhysicsInst && m_pPhysicsInst == m_pRagdollInst)
        return m_pPhysicsInst;

    if (m_pMatrix)
    {
        const float c = static_cast<float>(std::cos(static_cast<double>(heading)));
        const float s = static_cast<float>(std::sin(static_cast<double>(heading)));
        m_pMatrix->right.x = c;        m_pMatrix->right.y = s; m_pMatrix->right.z = 0.0f;
        m_pMatrix->up.x    = -0.0f - s; m_pMatrix->up.y    = c; m_pMatrix->up.z    = 0.0f;
        m_pMatrix->at.x    = 0.0f;     m_pMatrix->at.y    = 0.0f; m_pMatrix->at.z  = 1.0f;
    }
    else
    {
        m_fHeading = heading;
    }

    if (!m_pPhysicsInst)
        return nullptr;

    alignas(16) PedMat34 tmp;
    Core::Hook::CallMethod<float*>(0x00441ED0, &tmp, reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(m_pPhysicsInst) + 0x10));
    const bool wasTilted = (tmp.at.z < 1.0f);

    auto buildHeadingMat = [&](PedMat34& m) {
        const float h = m_fCurrentHeading;
        const float c = static_cast<float>(std::cos(static_cast<double>(h)));
        const float s = static_cast<float>(std::sin(static_cast<double>(h)));
        m.right.x = c;        m.right.y = s; m.right.z = 0.0f;
        m.up.x    = -0.0f - s; m.up.y    = c; m.up.z    = 0.0f;
        m.at.x    = 0.0f;     m.at.y    = 0.0f; m.at.z  = 1.0f;

        using GetGroundNormalFn = void*(__thiscall*)(void*);
        auto getNorm = (*reinterpret_cast<GetGroundNormalFn**>(m_pMoveBlend))[16]; // +0x40
        if (getNorm(m_pMoveBlend))
        {
            float upVec[3] = { 0.0f, 0.0f, 1.0f };
            void* norm = getNorm(m_pMoveBlend);
            Core::Hook::CallMethod<float*>(0x00506C80, &m, upVec, norm);
        }
    };

    buildHeadingMat(tmp);
    Core::Hook::CallMethod<float*>(0x005171A0, m_pPhysicsInst, &tmp);

    void* collider = Core::Hook::CallMethod<void*>(0x009E7080, this);
    void* res = collider;
    if (collider)
    {
        Core::Hook::CallMethod<float*>(0x00441ED0, &tmp, reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(collider) + 0xD0));
        buildHeadingMat(tmp);
        collider = Core::Hook::CallMethod<void*>(0x009E7080, this);
        res = Core::Hook::CallMethod<void*>(0x00535080, collider, &tmp);
    }

    if (wasTilted)
    {
        const uint16_t levelIdx = *reinterpret_cast<const uint16_t*>(reinterpret_cast<uintptr_t>(m_pPhysicsInst) + 8);
        if (levelIdx != 0xFFFFu)
            return Core::Hook::CallMethod<void*>(0x006A3960, Core::StaticRef<void*>(0x01666880), static_cast<int>(levelIdx), 0);
    }
    return res;
}

// 0x008A3850
int CPlayerPed::PreRenderPedInternal_Impl()
{
    if (Core::Hook::Call<uint8_t>(0x00444370) && Core::StaticRef<uint8_t>(0x010C7CD0) == 0)
        return 0;

    using GetPedDataFn = void*(__thiscall*)(void*);
    void* pedData = reinterpret_cast<GetPedDataFn*>(m_vftable)[52](this); // +0xD0
    Core::Hook::CallMethod<uint8_t>(0x00A66860, pedData, this);

    void** modelTable = &Core::StaticRef<void*>(0x015F73B0);
    const uintptr_t mi = reinterpret_cast<uintptr_t>(modelTable[m_nModelIndex]);
    if (mi && *reinterpret_cast<const uint8_t*>(mi + 0x8C) != 0 && m_bIsLocalPlayer != 0)
    {
        void* shader = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(m_pPlayerDrawData) + 0x58);
        using UpdateShaderFn = void(__thiscall*)(void*, void*);
        (*reinterpret_cast<UpdateShaderFn**>(shader))[3](shader, this);
    }

    if (Core::StaticRef<int>(0x010D0170) == 1 ||
        Core::StaticRef<uint32_t>(0x010E1984) != Core::StaticRef<uint32_t>(0x00E3447C) ||
        Core::StaticRef<int>(0x00F0E4A0) == 0x12)
    {
        return 0;
    }

    uint32_t& ikFlags = *reinterpret_cast<uint32_t*>(m_ikManager + 0x30);
    if (Core::Hook::CallMethod<uint8_t>(0x009C3090, m_pPedIntelligence))
        ikFlags &= ~2u;

    if (Core::Hook::CallMethod<uint8_t>(0x009C2680, m_pPedIntelligence))
    {
        ikFlags &= ~2u;
    }
    else
    {
        const float lean = *reinterpret_cast<const float*>(m_ikManager + 0x48);
        if (((ikFlags & 2u) != 0 || (!m_bIsLocalPlayer && lean != 0.0f)) &&
            !Core::Hook::Call<uint8_t>(0x00444370) &&
            (m_nFlags2 & 0x00800000u) == 0)
        {
            Core::Hook::CallMethod<void>(0x00952250, m_ikManager);
        }
    }

    if ((m_nDynFlagsF4 & 2u) != 0)
    {
        using UpdateIkFn = void(__thiscall*)(void*);
        (*reinterpret_cast<UpdateIkFn**>(m_ikManager))[1](m_ikManager);
    }

    m_nRagdollAnimFlags |= 0x01000000u;
    const int res = Core::Hook::CallMethod<int>(0x009DFF40, this);
    if (!res)
    {
        using NotifyFn = void(__thiscall*)(void*);
        reinterpret_cast<NotifyFn*>(m_vftable)[51](this); // +0xCC
    }
    return res;
}

// 0x008A3B30
int CPlayerPed::RenderPed_Impl(int pass, int arg3, uint8_t alpha, int /*arg5*/)
{
    if (pass == 1 && Core::StaticRef<uint8_t>(0x01135BCC) != 0)
        return 0;

    void** modelTable = &Core::StaticRef<void*>(0x015F73B0);
    const uintptr_t mi = reinterpret_cast<uintptr_t>(modelTable[m_nModelIndex]);
    using GetPedDataFn = uintptr_t(__thiscall*)(void*);
    auto getPedData = reinterpret_cast<GetPedDataFn*>(m_vftable)[52];

    const uintptr_t pd = getPedData(this);
    const uint8_t hdFlag = ((*reinterpret_cast<const uint8_t*>(pd + 0x72) & 8u) != 0 ||
                            *reinterpret_cast<const uint8_t*>(*reinterpret_cast<const uintptr_t*>(mi + 0x128) + 2) == 0) ? 1 : 0;

    if ((m_nFlags & 0x20u) == 0 || (m_nRagdollAnimFlags & 2u) != 0)
        return 0;

    const uint8_t isPlayerModel = *reinterpret_cast<const uint8_t*>(mi + 0x8C);
    if (isPlayerModel)
    {
        const uintptr_t renderCfg = Core::StaticRef<uintptr_t>(0x015349DC);
        if ((*reinterpret_cast<const uint32_t*>(renderCfg + 0x8E8) & 0x01000000u) == 0)
            return 0;
    }

    if ((m_nPedFlags2 & 4u) != 0 && m_pMyVehicle &&
        *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(m_pMyVehicle) + 0x6C) != nullptr &&
        m_bIsLocalPlayer != 0)
    {
        const uintptr_t veh = Core::Hook::CallMethod<uintptr_t>(0x00426AB0, this);
        const uint8_t vehAlpha = *reinterpret_cast<const uint8_t*>(veh + 0xFE8);
        if (alpha >= vehAlpha)
            alpha = vehAlpha;
    }

    if (isPlayerModel && m_bIsLocalPlayer != 0)
    {
        const uintptr_t veh = Core::Hook::CallMethod<uintptr_t>(0x00426AB0, this);
        const bool isBoat = (veh != 0 && *reinterpret_cast<const int32_t*>(Core::Hook::CallMethod<uintptr_t>(0x00426AB0, this) + 0x1354) == 2);
        *reinterpret_cast<uint8_t*>(reinterpret_cast<uintptr_t>(m_pPlayerDrawData) + 0x5C) = isBoat ? 1 : 0;

        const float param = Core::Hook::Call<uint8_t>(0x00444370) ? 0.0f : m_fPedUnkE1C;
        if (pass != 3 || alpha > 0x61u)
        {
            void* dc = Core::Hook::Call<void*>(0x007BDD80, 0x3B0, 0);
            if (dc)
            {
                const uint8_t rflags = Core::Hook::CallMethod<uint8_t>(0x004479A0, this);
                void* skel = Core::Hook::CallMethod<void*>(0x00447A20, this);
                dc = Core::Hook::CallMethod<void*>(0x007C2B00, dc, static_cast<int>(m_nModelIndex), m_pPlayerDrawData, skel, pass, alpha, m_nLightAlpha, rflags, arg3, param, 0);
            }
            Core::Hook::CallMethod<void>(0x00404E90, dc);
        }
    }
    else
    {
        void* shaderVar = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(m_pDrawHandler) + 4);
        if ((*reinterpret_cast<const uint8_t*>(getPedData(this) + 0x72) & 0x10u) != 0)
        {
            if (pass == 0)
            {
                void* dc = Core::Hook::Call<void*>(0x007BDD80, 0x1C, 0);
                if (dc)
                {
                    void* skel = Core::Hook::CallMethod<void*>(0x00447A20, this);
                    dc = Core::Hook::CallMethod<void*>(0x007C30E0, dc, skel, pass, alpha, m_nLightAlpha, arg3);
                }
                Core::Hook::CallMethod<void>(0x00404E90, dc);
            }
        }
        else
        {
            const float param = Core::Hook::Call<uint8_t>(0x00444370) ? 0.0f : m_fPedUnkE1C;
            void* rtTex = Core::Hook::CallMethod<uint8_t>(0x009E2390, m_dynRenderHelper)
                ? *reinterpret_cast<void**>(m_dynRenderHelper + 0x1C)
                : nullptr;

            void* dc = Core::Hook::Call<void*>(0x007BDD80, 0xA0, 0);
            if (dc)
            {
                const uint32_t f28 = (m_nFlags2 >> 28) & 0xFFFFFF01u;
                const uint8_t rflags = Core::Hook::CallMethod<uint8_t>(0x004479A0, this);
                void* skel = Core::Hook::CallMethod<void*>(0x00447A20, this);
                dc = Core::Hook::CallMethod<void*>(
                    0x007C2BF0, dc,
                    static_cast<int>(m_nModelIndex), m_pPedData, skel, shaderVar,
                    pass, alpha, m_nLightAlpha, rflags, hdFlag, arg3,
                    static_cast<uint8_t>(0), static_cast<uint8_t>(f28), param, rtTex);
            }
            Core::Hook::CallMethod<void>(0x00404E90, dc);
        }
    }

    if ((*reinterpret_cast<const uint8_t*>(getPedData(this) + 0x72) & 0x20u) != 0 || m_bIsLocalPlayer != 0)
    {
        void* dc = Core::Hook::Call<void*>(0x007BDD80, 0xC0, 0);
        if (dc)
        {
            const uint32_t f28 = (m_nFlags2 >> 28) & 0xFFFFFF01u;
            void* propData = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(m_pPedData) + 0x80);
            const uint8_t rflags = Core::Hook::CallMethod<uint8_t>(0x004479A0, this);
            void* skel = Core::Hook::CallMethod<void*>(0x00447A20, this);
            dc = Core::Hook::CallMethod<void*>(
                0x007C2D50, dc,
                static_cast<int>(m_nModelIndex), skel, propData,
                pass, alpha, m_nLightAlpha, rflags, hdFlag, arg3, static_cast<uint8_t>(f28));
        }
        Core::Hook::CallMethod<void>(0x00404E90, dc);
    }

    return 0;
}

// 0x008A3EC0
int CPlayerPed::RemoveFromVehicleDefault_Impl()
{
    return Core::Hook::CallMethod<int>(0x0089D8F0, this, static_cast<uint8_t>(1));
}

// 0x008A5060
void* CPlayerPed::GetHeadOrCenterPosition_Impl(void* outPos)
{
    float* dst = static_cast<float*>(outPos);
    if ((m_nDynFlagsF4 & 0x40u) == 0 && !(m_pPhysicsInst && m_pPhysicsInst == m_pRagdollInst))
    {
        dst[0] = m_pMatrix->pos.x;
        dst[1] = m_pMatrix->pos.y;
        dst[2] = m_pMatrix->pos.z;
        dst[3] = m_pMatrix->pos.w;
        return outPos;
    }

    const int b6 = GetPedBoneIndex(this, 6);
    const float* m6 = Core::Hook::CallMethod<const float*>(0x00447A60, this, b6);
    const float x6 = m6[12], y6 = m6[13], z6 = m6[14];

    const int b3 = GetPedBoneIndex(this, 3);
    const float* m3 = Core::Hook::CallMethod<const float*>(0x00447A60, this, b3);

    dst[0] = x6 * 0.60000002f + m3[12] * 0.40000001f;
    dst[1] = y6 * 0.60000002f + m3[13] * 0.40000001f;
    dst[2] = z6 * 0.60000002f + m3[14] * 0.40000001f;
    return outPos;
}

// 0x008A8CC0 (standard __thiscall(pos, arg1, keepAlive))
int CPlayerPed::TeleportPed_Impl(const float* pos, int /*arg1*/, uint8_t keepAlive)
{
    alignas(16) float p[4] = { pos[0], pos[1], pos[2], 0.0f };
    const bool wasRagdoll = (m_pPhysicsInst != nullptr && m_pPhysicsInst == m_pRagdollInst);

    if (!keepAlive)
    {
        if (m_bIsLocalPlayer)
        {
            void* taskSlot4 = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(m_pPedIntelligence) + 0x54);
            if (taskSlot4)
            {
                using GetTypeFn = int(__thiscall*)(void*);
                if ((*reinterpret_cast<GetTypeFn**>(taskSlot4))[3](taskSlot4) != 3)
                {
                    if (!m_pNetworkObj || *reinterpret_cast<const uint8_t*>(reinterpret_cast<uintptr_t>(m_pNetworkObj) + 0x0E) == 0)
                        Core::Hook::CallMethod<void>(0x009C4DF0, m_pPedIntelligence, static_cast<uint8_t>(1));
                }
            }
        }
    }

    if (m_bIsLocalPlayer && (keepAlive || m_bIsLocalPlayer))
    {
        const float dx = p[0] - m_pMatrix->pos.x;
        const float dy = p[1] - m_pMatrix->pos.y;
        const float dz = p[2] - m_pMatrix->pos.z;
        if (dx * dx + dy * dy + dz * dz > 25.0f)
        {
            Core::Hook::Call<void>(0x00923A20);
            Core::Hook::Call<void>(0x00924D90, p);
        }
        *reinterpret_cast<uint32_t*>(m_ikManager + 0x30) |= 0x0Cu;
    }

    if (m_pPhysicsInst && m_pPhysicsInst == m_pRagdollInst)
        Core::Hook::CallMethod<void>(0x008A6910, this, 1, 1, 1);

    if (wasRagdoll)
    {
        *reinterpret_cast<uint8_t*>(m_pAnimBlender) &= ~2u;
        Core::Hook::CallMethod<void>(0x0089C390, this, 1, 0);
    }

    if (m_pPhysUnk16C)
    {
        Core::Hook::CallMethod<void>(0x009E6580, m_pPhysUnk16C, &m_pPhysUnk16C);
        m_pPhysUnk16C = nullptr;
    }

    m_nPedFlags2 &= ~1u;
    m_vecPrevPos.x = m_vecPrevPos.y = m_vecPrevPos.z = 0.0f;
    m_vecUnkAF0.x  = m_vecUnkAF0.y  = m_vecUnkAF0.z  = 0.0f;
    m_vecUnkB00.x  = m_vecUnkB00.y  = m_vecUnkB00.z  = 0.0f;

    using SetPosFn  = void(__thiscall*)(void*, const float*, int, int);
    using SetHeadFn = void(__thiscall*)(void*, float);
    using SyncFn    = void(__thiscall*)(void*, int);
    auto* vt = reinterpret_cast<void**>(m_vftable);
    reinterpret_cast<SetPosFn>(vt[2])(this, p, 1, 0);
    reinterpret_cast<SetHeadFn>(vt[3])(this, m_fCurrentHeading);

    Core::Hook::CallMethod<void>(0x009E1F70, this);
    reinterpret_cast<SyncFn>(vt[45])(this, 1);

    m_portalTracker[0x3E] = 1; // +0xBE
    if (m_pPhysicsInst)
    {
        const uint16_t levelIdx = *reinterpret_cast<const uint16_t*>(reinterpret_cast<uintptr_t>(m_pPhysicsInst) + 8);
        if (levelIdx != 0xFFFFu)
        {
            const uintptr_t phLevel = Core::StaticRef<uintptr_t>(0x01666880);
            const uintptr_t slots = *reinterpret_cast<const uintptr_t*>(phLevel + 0x70);
            if ((*reinterpret_cast<const uint32_t*>(slots + static_cast<uintptr_t>(levelIdx) * 8 + 4) & 3u) == 1u)
                Core::Hook::CallMethod<void>(0x00A47660, this);
        }
    }

    if (Core::Hook::CallMethod<void*>(0x009E7080, this))
    {
        void* col = Core::Hook::CallMethod<void*>(0x009E7080, this);
        Core::Hook::CallMethod<float*>(0x00535080, col, m_pMatrix);
        col = Core::Hook::CallMethod<void*>(0x009E7080, this);
        Core::Hook::CallMethod<float*>(0x005D35A0, col, m_pMatrix);
        col = Core::Hook::CallMethod<void*>(0x009E7080, this);
        using ResetColFn = void(__thiscall*)(void*);
        (*reinterpret_cast<ResetColFn**>(col))[3](col); // +0x0C
        col = Core::Hook::CallMethod<void*>(0x009E7080, this);
        void* sleep = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(col) + 0x18);
        if (sleep)
            Core::Hook::CallMethod<int>(0x0069AE50, sleep, static_cast<uint8_t>(0));
    }

    if (m_pRagdollInst)
    {
        const uint16_t rIdx = *reinterpret_cast<const uint16_t*>(reinterpret_cast<uintptr_t>(m_pRagdollInst) + 8);
        if (rIdx != 0xFFFFu && m_nRagdollState != 6 && m_nRagdollState != 3)
        {
            using VFnPtr  = void(__thiscall*)(void*, void*);
            using VFnVoid = void(__thiscall*)(void*);
            (*reinterpret_cast<VFnPtr**>(m_pRagdollInst))[4](m_pRagdollInst, reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(m_pRagdollInst) + 0x10));
            Core::Hook::CallMethod<float*>(0x005171A0, m_pRagdollInst, m_pMatrix);
            (*reinterpret_cast<VFnPtr**>(m_pRagdollInst))[4](m_pRagdollInst, reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(m_pRagdollInst) + 0x10));
            Core::Hook::CallMethod<void>(0x009E1190, this);
            (*reinterpret_cast<VFnVoid**>(m_pRagdollInst))[47](m_pRagdollInst); // +0xBC
            (*reinterpret_cast<VFnVoid**>(m_pRagdollInst))[47](m_pRagdollInst);

            const uintptr_t arch = *reinterpret_cast<const uintptr_t*>(reinterpret_cast<uintptr_t>(m_pRagdollInst) + 4);
            void* bound = *reinterpret_cast<void**>(arch + 0x0C);
            const float oldRad = *reinterpret_cast<const float*>(reinterpret_cast<uintptr_t>(bound) + 8);
            Core::Hook::CallMethod<void>(0x00688F70, bound, static_cast<uint8_t>(1));
            const uint16_t curIdx = *reinterpret_cast<const uint16_t*>(reinterpret_cast<uintptr_t>(m_pRagdollInst) + 8);
            void* phLevel = Core::StaticRef<void*>(0x01666880);
            if (oldRad != *reinterpret_cast<const float*>(reinterpret_cast<uintptr_t>(bound) + 8))
                Core::Hook::CallMethod<void>(0x006A4470, phLevel, static_cast<int>(curIdx), oldRad, 0);
            else
                Core::Hook::CallMethod<void>(0x006A3960, phLevel, static_cast<int>(curIdx), 0);
        }
    }

    m_nPhysFlags118 &= ~0x80000u;
    return Core::Hook::CallMethod<int>(0x007C8C00, &Core::StaticRef<uint8_t>(0x0110A890), this);
}

// 0x009C0AA0
int CPlayerPed::SetModelIndex_Impl(int modelIndex)
{
    void** modelTable = &Core::StaticRef<void*>(0x015F73B0);
    const uintptr_t mi = reinterpret_cast<uintptr_t>(modelTable[modelIndex]);
    if (*reinterpret_cast<const uint8_t*>(mi + 0x8C) == 0)
        return Core::Hook::CallMethod<int>(0x008AC500, this, modelIndex);

    Core::Hook::Call<int>(0x008DB2B0, modelIndex);
    Core::Hook::CallMethod<int>(0x008AC500, this, modelIndex);
    Core::Hook::CallMethod<int>(0x009BF660, this, static_cast<uint8_t>(m_nUnk68 != -1 ? 1 : 0));
    return Core::Hook::Call<int>(0x008DD530, this, m_pPedData);
}

// 0x009C1E60
int CPlayerPed::Dtor_Impl()
{
    m_vftable = reinterpret_cast<void*>(Core::Rebase(VTABLE_CPlayerPed));
    if (m_pPlayerDrawData)
    {
        Core::Hook::CallMethod<int>(0x008DD270, m_pPlayerDrawData);
        if (m_pPlayerDrawData)
        {
            Core::Hook::CallMethod<int>(0x008DD8B0, m_pPlayerDrawData);
            Core::Hook::Call<void>(0x005B1C10, m_pPlayerDrawData);
        }
        m_pPlayerDrawData = nullptr;
    }

    auto clearAnimRef = [&](size_t wantedOff) {
        uintptr_t wanted = m_pPlayerInfo ? (reinterpret_cast<uintptr_t>(m_pPlayerInfo) + 0x60) : 0;
        if (*reinterpret_cast<int32_t*>(wanted + wantedOff) != 0)
        {
            const int32_t assocId = *reinterpret_cast<int32_t*>(wanted + wantedOff);
            const int namePtr = Core::Hook::CallMethod<int>(0x0092F4D0, Core::StaticRef<void*>(0x01548F88), assocId);
            const int slot = Core::Hook::Call<int>(0x008631E0, namePtr);
            Core::Hook::Call<int>(0x009C0A70, slot);
            wanted = m_pPlayerInfo ? (reinterpret_cast<uintptr_t>(m_pPlayerInfo) + 0x60) : 0;
            *reinterpret_cast<int32_t*>(wanted + wantedOff) = 0;
        }
    };
    clearAnimRef(0x3E4);
    clearAnimRef(0x3E8);

    void* wanted = m_pPlayerInfo ? reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(m_pPlayerInfo) + 0x60) : nullptr;
    Core::Hook::CallMethod<void*>(0x00920CD0, wanted, nullptr);
    Core::Hook::CallMethod<int>(0x004475F0, &m_encHealthEAC);
    return Core::Hook::CallMethod<int>(0x008AC1E0, this);
}

// 0x009C2260
void* CPlayerPed::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Dtor_Impl();
    if ((flags & 1) != 0)
        Core::Hook::CallMethod<int>(0x00448300, Core::StaticRef<void*>(0x018A82AC), this);
    return this;
}

// ============================================================================
// CDummyPed
// ============================================================================

// 0x00BC64C0
void CDummyPed::SetFlag400_Impl()
{
    m_nFlags |= 0x400u;
}

// 0x00BC6DC0
int CDummyPed::SetModelIndex_Impl(int modelIndex)
{
    return Core::Hook::CallMethod<int>(0x00BC5DE0, this, modelIndex, -1);
}

// 0x00BC7080
void* CDummyPed::PreRender_Impl()
{
    if (Core::Hook::Call<uint8_t>(0x00444370))
        return nullptr;

    using GetPedDataFn = void*(__thiscall*)(void*);
    auto getPedData = reinterpret_cast<GetPedDataFn*>(m_vftable)[52];
    Core::Hook::CallMethod<uint8_t>(0x00A66860, getPedData(this), this);

    if (Core::Hook::CallMethod<void*>(0x009EBFF0, m_pAnimBlender, 0x200000, static_cast<uint8_t>(1)))
    {
        getPedData(this);
        float* dst = reinterpret_cast<float*>(reinterpret_cast<uintptr_t>(this) + 0x370);
        dst[0] = Core::StaticRef<float>(0x00F36DB0);
        dst[1] = Core::StaticRef<float>(0x00F36DB4);
        dst[2] = Core::StaticRef<float>(0x00F36DB8);
        dst[3] = Core::StaticRef<float>(0x00F36DBC);
    }

    using UpdateIkFn = void(__thiscall*)(void*);
    reinterpret_cast<UpdateIkFn*>(m_ikManager.m_vftable)[1](&m_ikManager);
    return Core::Hook::CallMethod<void*>(0x009E1480, this);
}

// 0x00BC7230
int CDummyPed::Render_Impl(int pass, int arg2, int /*arg3*/, int /*arg4*/)
{
    const uintptr_t cfg = Core::StaticRef<uintptr_t>(0x015349DC);
    if ((*reinterpret_cast<const uint8_t*>(cfg + 0x8E8) & 1u) != 0)
    {
        Core::Hook::CallMethod<int>(0x00BC6DD0, this, pass, arg2);
        Core::Hook::CallMethod<int>(0x00BC6F60, this, pass, arg2);
    }
    return 0;
}

// 0x00BC7270
bool CDummyPed::CanConvert_Impl()
{
    if (!m_pNetworkObj)
        return true;
    if (*reinterpret_cast<const uint8_t*>(reinterpret_cast<uintptr_t>(m_pNetworkObj) + 0x0E) != 0)
        return false;
    using NetCheckFn = uint8_t(__thiscall*)(void*);
    return (*reinterpret_cast<NetCheckFn**>(m_pNetworkObj))[24](m_pNetworkObj) != 0;
}

// 0x00BC7450
void* CDummyPed::GetHeadOrCenterPosition_Impl(void* outPos)
{
    float* dst = static_cast<float*>(outPos);
    if ((m_nDynFlagsF4 & 0x40u) == 0)
    {
        dst[0] = m_pMatrix->pos.x;
        dst[1] = m_pMatrix->pos.y;
        dst[2] = m_pMatrix->pos.z;
        dst[3] = m_pMatrix->pos.w;
        return outPos;
    }

    const int b6 = GetPedBoneIndex(this, 6);
    const float* m6 = Core::Hook::CallMethod<const float*>(0x00447A60, this, b6);
    const float x6 = m6[12], y6 = m6[13], z6 = m6[14];

    const int b3 = GetPedBoneIndex(this, 3);
    const float* m3 = Core::Hook::CallMethod<const float*>(0x00447A60, this, b3);
    dst[0] = x6 * 0.60000002f + m3[12] * 0.40000001f;
    dst[1] = y6 * 0.60000002f + m3[13] * 0.40000001f;
    dst[2] = z6 * 0.60000002f + m3[14] * 0.40000001f;
    return outPos;
}

// 0x00BC7570
CDummyPed* CDummyPed::CtorFromModel_Impl(int modelIndex, const PedMat34* mat)
{
    Core::Hook::CallMethod<void*>(0x009E0340, this);
    m_vftable            = reinterpret_cast<void*>(Core::Rebase(VTABLE_CDummyPed));
    m_pPedData           = nullptr;
    m_bOwnsPedData       = 0;
    m_pHeldObject        = nullptr;
    m_bInitProps         = 0;
    m_nFallbackAnimGroup = -1;
    m_nAnimGroup         = -1;
    m_pTask              = nullptr;
    m_pPrevTask          = nullptr;
    m_nPendingPropModel  = -1;
    m_nPendingWeaponType = 0;
    m_nSavedWeaponType   = 0;

    Core::Hook::CallMethod<void*>(0x00BC5CC0, m_subObj140);
    m_ikManager.Ctor_Impl();

    m_bUnk391        = 0;
    m_nTimerStart    = 0;
    m_nTimerDuration = 0;
    m_bTimerActive   = 0;
    m_bTimerReset    = 0;
    m_fMoveSpeed     = 0.0f;
    m_bUnk3A1        = 0;
    m_bSkipProcess   = 0;
    m_bDeletePedData = 1;
    m_bUnk3A4        = 1;
    m_fHealth        = 200.0f;
    m_nFlags2        = (m_nFlags2 & 0xFFFFFDBFu) | 0x180u;

    void* pdMem = Core::Hook::CallMethod<void*>(0x0096D520, Core::StaticRef<void*>(0x018A82B8));
    void* pd = pdMem ? Core::Hook::CallMethod<void*>(0x00A66720, pdMem) : nullptr;
    m_pPedData     = pd;
    m_bOwnsPedData = 1;

    void** modelTable = &Core::StaticRef<void*>(0x015F73B0);
    const uintptr_t mi = reinterpret_cast<uintptr_t>(modelTable[modelIndex]);
    *reinterpret_cast<uint32_t*>(reinterpret_cast<uintptr_t>(pd) + 0x12C) = *reinterpret_cast<const uint32_t*>(mi + 0x90);
    m_bInitProps = 1;

    SetModelIndex_Impl(modelIndex);
    m_nFallbackAnimGroup = Core::Hook::CallMethod<int>(0x00BC61B0, this);
    if (mat)
        Core::Hook::CallMethod<void>(0x009EAF60, this, mat, 0, 0);

    void* taskMem = Core::Hook::CallMethod<void*>(0x0096D520, Core::StaticRef<void*>(0x01706E8C));
    void* task = taskMem ? Core::Hook::CallMethod<void*>(0x00C76C10, taskMem, static_cast<uint8_t>(0), -1) : nullptr;
    m_pTask = task;
    using ProcessTaskFn = void(__thiscall*)(void*, void*);
    (*reinterpret_cast<ProcessTaskFn**>(task))[2](task, this);

    Core::Hook::CallMethod<void>(0x00BC72A0, this, static_cast<uint8_t>(1), static_cast<uint8_t>(1));
    m_nDynFlagsF4 |= 4u;
    m_nFlags = (m_nFlags & 0xFBFFFFFAu) | 0x10020u;
    m_bUnk390 = 0;
    Core::Hook::CallMethod<int>(0x00A661E0, m_pPedData, 0);
    m_bUnk3A0 = 0;

    const uint16_t rnd = static_cast<uint16_t>(Core::Hook::Call<int>(0x00D0D21A));
    m_nTimerStart    = Core::StaticRef<uint32_t>(0x011DDE74);
    m_nTimerDuration = 750 - static_cast<int>(static_cast<float>(rnd) * 0.000030517578f * -750.0f);
    m_bTimerActive   = 1;
    return this;
}

// 0x00BC77F0
CDummyPed* CDummyPed::CtorFromPed_Impl(CPlayerPed* ped)
{
    Core::Hook::CallMethod<void*>(0x009E0340, this);
    m_vftable            = reinterpret_cast<void*>(Core::Rebase(VTABLE_CDummyPed));
    m_pPedData           = nullptr;
    m_bOwnsPedData       = 0;
    m_pHeldObject        = nullptr;
    m_bInitProps         = 0;
    m_nFallbackAnimGroup = -1;
    m_nAnimGroup         = -1;
    m_pTask              = nullptr;
    m_pPrevTask          = nullptr;
    m_nPendingPropModel  = -1;
    m_nPendingWeaponType = 0;
    m_nSavedWeaponType   = 0;

    Core::Hook::CallMethod<void*>(0x00BC5CC0, m_subObj140);
    m_ikManager.Ctor_Impl();

    m_bUnk391        = 0;
    m_nTimerStart    = 0;
    m_nTimerDuration = 0;
    m_bTimerActive   = 0;
    m_bTimerReset    = 0;
    m_nFlags2        = (m_nFlags2 & 0xFFFFFDBFu) | 0x180u;
    m_bUnk3A1        = 0;
    m_bSkipProcess   = 0;
    m_bDeletePedData = 1;
    m_bUnk3A4        = 1;
    m_fMoveSpeed     = 0.0f;
    m_fHealth        = 0.0f;

    using GetPedDataFn = void*(__thiscall*)(void*);
    using GetHealthFn  = double(__thiscall*)(void*);
    auto* pedVt = reinterpret_cast<void**>(ped->m_vftable);
    m_pPedData        = reinterpret_cast<GetPedDataFn>(pedVt[52])(ped); // +0xD0
    ped->m_bHasPedData = 0;
    m_bOwnsPedData    = 1;
    m_fHealth         = static_cast<float>(reinterpret_cast<GetHealthFn>(pedVt[63])(ped)); // +0xFC
    m_bInitProps      = 0;

    m_nAnimGroup = *reinterpret_cast<const int32_t*>(reinterpret_cast<uintptr_t>(ped) + 0xBA0);
    Core::Hook::CallMethod<int>(0x00BC5DE0, this, static_cast<int>(ped->m_nModelIndex), m_nAnimGroup);
    m_nFallbackAnimGroup = Core::Hook::CallMethod<int>(0x0089C8C0, ped);

    if (m_pDrawHandler)
    {
        void** ppShader = reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(m_pDrawHandler) + 4);
        if (*ppShader)
        {
            using ReleaseShaderFn = void(__thiscall*)(void*, void*);
            (*reinterpret_cast<ReleaseShaderFn**>(*ppShader))[6](*ppShader, *ppShader); // +0x18
            if (m_pDrawHandler)
                *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(m_pDrawHandler) + 4) = nullptr;
        }
    }
    void* pedShader = ped->m_pDrawHandler ? *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(ped->m_pDrawHandler) + 4) : nullptr;
    if (m_pDrawHandler)
        *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(m_pDrawHandler) + 4) = pedShader;
    if (ped->m_pDrawHandler)
        *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(ped->m_pDrawHandler) + 4) = nullptr;

    Core::Hook::CallMethod<void>(0x009EAF60, this, ped->m_pMatrix, 0, 0);
    m_nUnk5C ^= (m_nUnk5C ^ ped->m_nUnk5C) & 0x1FFFu;
    Core::Hook::CallMethod<void>(0x009E6830, this, ped, static_cast<uint8_t>(0));

    if (ped->m_pPhysicsInst && ped->m_pPhysicsInst == ped->m_pRagdollInst)
    {
        if (GetDynSkeleton(ped))
        {
            if ((ped->m_nDynFlagsF4 & 0x20u) == 0)
                Core::Hook::CallMethod<void>(0x009E1190, ped);
            Core::Hook::CallMethod<int>(0x0063E4F0, GetDynSkeleton(ped));
        }
    }

    Core::Hook::CallMethod<int>(0x0063F320, GetDynSkeleton(this), GetDynSkeleton(ped));
    m_nDynFlagsF4 ^= (m_nDynFlagsF4 ^ ped->m_nDynFlagsF4) & 0x10u;

    Core::Hook::CallMethod<int>(0x0063F2F0, GetDynSkeleton(this), GetDynSkeleton(ped));
    m_nDynFlagsF4 ^= (m_nDynFlagsF4 ^ ped->m_nDynFlagsF4) & 0x20u;

    if (!m_pMatrix)
    {
        Core::Hook::CallMethod<void>(0x009EA460, this);
        Core::Hook::CallMethod<void>(0x009E9440, &m_vecPos, m_pMatrix);
    }

    void* mySkel = GetDynSkeleton(this);
    const float* rootGlobal = *reinterpret_cast<const float**>(reinterpret_cast<uintptr_t>(mySkel) + 0x14);
    const float dx = rootGlobal[12] - m_pMatrix->pos.x;
    const float dy = rootGlobal[13] - m_pMatrix->pos.y;
    const float dz = rootGlobal[14] - m_pMatrix->pos.z;
    if (dx * dx + dy * dy + dz * dz > 4.0f)
        Core::Hook::CallMethod<int>(0x0063DD30, GetDynSkeleton(this));

    void* pedWeaponMgr = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(ped) + 0x2B0);
    m_nSavedWeaponType = Core::Hook::CallMethod<int>(0x009A9DC0, pedWeaponMgr, 9);

    void* heldObj = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(ped) + 0x2DC);
    if (heldObj)
    {
        Core::Hook::CallMethod<int>(0x009A9E20, pedWeaponMgr);
        m_pHeldObject = heldObj;
        Core::Hook::CallMethod<void>(0x009E6550, heldObj, &m_pHeldObject);
        using DetachFn = void(__thiscall*)(void*);
        (*reinterpret_cast<DetachFn**>(m_pHeldObject))[55](m_pHeldObject); // +0xDC
        *reinterpret_cast<uint32_t*>(reinterpret_cast<uintptr_t>(m_pHeldObject) + 0x24) &= ~1u;
    }

    void* task123 = Core::Hook::CallMethod<void*>(0x00426850, reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(ped->m_pPedIntelligence) + 0x44), 0x123);
    if (task123 && !m_pHeldObject)
    {
        const int propModel = (*reinterpret_cast<const int32_t*>(reinterpret_cast<uintptr_t>(task123) + 0x78) == 2)
            ? *reinterpret_cast<const int32_t*>(reinterpret_cast<uintptr_t>(task123) + 0x1C)
            : -1;
        Core::Hook::CallMethod<int>(0x00BC5EE0, this, propModel, 0x2E);
    }

    Core::Hook::CallMethod<void*>(0x00BC6240, this, ped->m_pAnimBlender);
    if (!Core::Hook::CallMethod<int>(0x009ED5A0, m_pAnimBlender, 0))
    {
        Core::Hook::CallMethod<int>(0x009EFEB0, m_pAnimBlender, m_nAnimGroup, 0x0F, 1000.0f, m_nFallbackAnimGroup);
        void* clip = Core::Hook::CallMethod<void*>(0x009EBF50, m_pAnimBlender, 0x0F);
        if (clip)
        {
            const float rndPhase = static_cast<float>(static_cast<double>(Core::Hook::Call<int>(0x00D0D21A)) * 0.00003051850947599719);
            Core::Hook::CallMethod<void>(0x00A4D6E0, clip, rndPhase);
        }
    }

    void* dummyTask = nullptr;
    if (ped->m_pNetworkObj && *reinterpret_cast<const uint8_t*>(reinterpret_cast<uintptr_t>(ped->m_pNetworkObj) + 0x0E) != 0)
    {
        for (int slot = 0; slot < 5 && !dummyTask; ++slot)
        {
            void* t = Core::Hook::CallMethod<void*>(0x009A4F10, reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(ped->m_pPedIntelligence) + 0x2E0), slot, ped);
            if (t)
            {
                using MakeDummyFn = void*(__thiscall*)(void*, void*);
                using DtorFn      = void(__thiscall*)(void*, int);
                dummyTask = (*reinterpret_cast<MakeDummyFn**>(t))[7](t, ped); // +0x1C
                (*reinterpret_cast<DtorFn**>(t))[0](t, 1);
            }
        }
    }
    else
    {
        for (int i = 0; i < 5; ++i)
        {
            void* t = reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(ped->m_pPedIntelligence) + 0x44)[i];
            if (t)
            {
                using MakeDummyFn = void*(__thiscall*)(void*, void*);
                dummyTask = (*reinterpret_cast<MakeDummyFn**>(t))[7](t, ped);
                if (dummyTask)
                {
                    if (Core::Hook::CallMethod<uint8_t>(0x00BC6030, this, ped))
                        *reinterpret_cast<uint8_t*>(reinterpret_cast<uintptr_t>(dummyTask) + 7) = 1;
                    break;
                }
            }
        }
    }

    if (!dummyTask)
    {
        void* taskMem = Core::Hook::CallMethod<void*>(0x0096D520, Core::StaticRef<void*>(0x01706E8C));
        dummyTask = taskMem ? Core::Hook::CallMethod<void*>(0x00C76C10, taskMem, static_cast<uint8_t>(0), -1) : nullptr;
    }

    Core::Hook::CallMethod<uint8_t>(0x00BC5F50, this, dummyTask, 2);

    using InitFromPedFn = void(__thiscall*)(void*, void*, void*);
    using ProcessFn     = void(__thiscall*)(void*, void*);
    (*reinterpret_cast<InitFromPedFn**>(m_pTask))[9](m_pTask, this, ped); // +0x24
    (*reinterpret_cast<ProcessFn**>(m_pTask))[2](m_pTask, this);          // +0x08

    Core::Hook::CallMethod<void>(0x00BC72A0, this, static_cast<uint8_t>(1), static_cast<uint8_t>(0));

    m_nFlags      = (m_nFlags & 0xFFFFFFFEu) | 0x20u;
    m_nDynFlagsF4 ^= (m_nDynFlagsF4 ^ ped->m_nDynFlagsF4) & 4u;
    m_nAlpha       = ped->m_nAlpha;
    m_nFlags      ^= (m_nFlags ^ ped->m_nFlags) & 0x1000u;
    m_nFlags      ^= (m_nFlags ^ ped->m_nFlags) & 0x4000u;
    m_nFlags       = (m_nFlags & 0xFBFF7FFBu) | (ped->m_nFlags & 0x8000u);
    m_bUnk390      = 0;

    using DeleteDhFn = void(__thiscall*)(void*);
    reinterpret_cast<DeleteDhFn>(pedVt[17])(ped); // +0x44
    Core::Hook::CallMethod<int>(0x009E71A0, ped);
    Core::Hook::CallMethod<int>(0x00A661E0, m_pPedData, 0);

    *reinterpret_cast<uint32_t*>(reinterpret_cast<uintptr_t>(ped) + 0x270) |= 0x4000u;
    m_nFlags |= 0x10000u;

    const uint16_t rnd = static_cast<uint16_t>(Core::Hook::Call<int>(0x00D0D21A));
    m_nTimerStart    = Core::StaticRef<uint32_t>(0x011DDE74);
    m_nTimerDuration = 500 - static_cast<int>(static_cast<float>(rnd) * 0.000030517578f * -500.0f);
    m_bTimerActive   = 1;
    return this;
}

// 0x00BC8170
uint8_t CDummyPed::ProcessControl_Impl()
{
    if (m_bSkipProcess)
        return 1;

    if (m_nPendingPropModel != -1)
    {
        const int moduleId = Core::StaticRef<int>(0x015F73A0);
        if (Core::Hook::Call<uint8_t>(0x00832DD0, m_nPendingPropModel, moduleId))
        {
            void* obj = Core::Hook::Call<void*>(0x008E5990, m_nPendingPropModel, 6, static_cast<uint8_t>(1), static_cast<uint8_t>(1), static_cast<uint8_t>(0), -1);
            m_pHeldObject = obj;
            Core::Hook::CallMethod<void>(0x009E6550, obj, &m_pHeldObject);

            if (!m_pMatrix)
            {
                Core::Hook::CallMethod<void>(0x009EA460, this);
                Core::Hook::CallMethod<void>(0x009E9440, &m_vecPos, m_pMatrix);
            }

            using SetMatFn = void(__thiscall*)(void*, void*, int, int);
            (*reinterpret_cast<SetMatFn**>(m_pHeldObject))[1](m_pHeldObject, m_pMatrix, 0, 0);
            Core::Hook::CallMethod<void>(0x009E6830, m_pHeldObject, this, static_cast<uint8_t>(0));
            Core::Hook::Call<int>(0x00817350, m_pHeldObject, static_cast<uint8_t>(0));

            *reinterpret_cast<uint32_t*>(reinterpret_cast<uintptr_t>(m_pHeldObject) + 0x24) &= ~1u;
            *reinterpret_cast<uint8_t*>(reinterpret_cast<uintptr_t>(m_pHeldObject) + 0x63) = 0;

            void* wepMem = Core::Hook::Call<void*>(0x004011D0, 0x70);
            void* wep = wepMem ? Core::Hook::CallMethod<void*>(0x00976BE0, wepMem) : nullptr;
            const uint16_t ammo = (m_nPendingWeaponType == 0x2E) ? 1u : 25000u;
            void* wepInfo = Core::Hook::Call<void*>(0x00924E80, m_nPendingWeaponType);
            const uint8_t isModelMatch = (Core::Hook::CallMethod<int>(0x00925120, wepInfo) == m_nPendingPropModel) ? 1 : 0;
            Core::Hook::CallMethod<int>(0x00976C20, wep, m_nPendingWeaponType, static_cast<uint32_t>(ammo), isModelMatch);
            Core::Hook::CallMethod<int>(0x0099C4C0, m_pHeldObject, wep);

            void* objTracker = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(m_pHeldObject) + 0x80);
            if (objTracker)
                Core::Hook::CallMethod<int>(0x00B2A8F0, objTracker, static_cast<uint8_t>(0));

            Core::Hook::CallMethod<void>(0x00BC6380, this, static_cast<uint8_t>(1));
            *reinterpret_cast<uint32_t*>(reinterpret_cast<uintptr_t>(m_pHeldObject) + 0x210) |= 0x4000000u;
            m_nPendingPropModel  = -1;
            m_nPendingWeaponType = 0;
        }
        else if (Core::StaticRef<uint8_t>(0x0121DFA8) == 0)
        {
            Core::Hook::Call<int>(0x00832C40, m_nPendingPropModel, moduleId, 8);
        }
    }

    const bool isRemote = (m_pNetworkObj != nullptr && *reinterpret_cast<const uint8_t*>(reinterpret_cast<uintptr_t>(m_pNetworkObj) + 0x0E) != 0);
    if (!isRemote)
    {
        using TaskCheckFn = uint8_t(__thiscall*)(void*);
        const bool taskReady = (m_pTask != nullptr && (*reinterpret_cast<TaskCheckFn**>(m_pTask))[6](m_pTask) != 0); // +0x18

        if (m_bTimerActive)
        {
            if (m_bTimerReset)
            {
                m_nTimerStart = Core::StaticRef<uint32_t>(0x011DDE74);
                m_bTimerReset = 0;
            }
            const int32_t now = static_cast<int32_t>(Core::StaticRef<uint32_t>(0x011DDE74));
            if (static_cast<int32_t>(m_nTimerStart) + m_nTimerDuration <= now && taskReady)
            {
                const uint16_t rnd = static_cast<uint16_t>(Core::Hook::Call<int>(0x00D0D21A));
                m_nTimerStart    = Core::StaticRef<uint32_t>(0x011DDE74);
                m_nTimerDuration = 750 - static_cast<int>(static_cast<float>(rnd) * 0.000030517578f * -750.0f);
                m_bTimerActive   = 1;
                if (!Core::Hook::CallMethod<uint8_t>(0x00BC7ED0, this))
                    Core::Hook::Call<void>(0x00988250, this);
            }
        }

        using GetPedDataFn = uintptr_t(__thiscall*)(void*);
        auto getPedData = reinterpret_cast<GetPedDataFn*>(m_vftable)[52];
        if (*reinterpret_cast<const float*>(getPedData(this) + 0x180) > 0.0f)
        {
            const float newTime = *reinterpret_cast<const float*>(getPedData(this) + 0x180) - Core::StaticRef<float>(0x011DDE7C);
            *reinterpret_cast<float*>(getPedData(this) + 0x180) = newTime;
            if (*reinterpret_cast<const float*>(getPedData(this) + 0x180) <= 0.0f)
            {
                *reinterpret_cast<float*>(getPedData(this) + 0x180)    = 0.0f;
                *reinterpret_cast<uint32_t*>(getPedData(this) + 0x170) = 0;
                *reinterpret_cast<int32_t*>(getPedData(this) + 0x174)  = -1;
                *reinterpret_cast<uint32_t*>(getPedData(this) + 0x178) = 0;
                *reinterpret_cast<uint8_t*>(getPedData(this) + 0x17C)  = 0;
            }
        }
    }

    using TaskProcFn = uint8_t(__thiscall*)(void*, void*);
    const uint8_t taskFinished = (*reinterpret_cast<TaskProcFn**>(m_pTask))[2](m_pTask, this);
    const bool isRemote2 = (m_pNetworkObj != nullptr && *reinterpret_cast<const uint8_t*>(reinterpret_cast<uintptr_t>(m_pNetworkObj) + 0x0E) != 0);
    if (!isRemote2 && taskFinished)
    {
        void* nextTask = Core::Hook::CallMethod<void*>(0x00C75ED0, m_pTask);
        if (!nextTask)
        {
            void* mem = Core::Hook::CallMethod<void*>(0x0096D520, Core::StaticRef<void*>(0x01706E8C));
            nextTask = mem ? Core::Hook::CallMethod<void*>(0x00C76C10, mem, static_cast<uint8_t>(0), -1) : nullptr;
        }
        Core::Hook::CallMethod<uint8_t>(0x00BC5F50, this, nextTask, 2);
    }

    Core::Hook::CallMethod<void>(0x00BC72A0, this, static_cast<uint8_t>(0), static_cast<uint8_t>(0));
    m_fMoveSpeed = 0.0f;
    return 1;
}

// 0x00BC90C0
int CDummyPed::Dtor_Impl()
{
    m_vftable = reinterpret_cast<void*>(Core::Rebase(VTABLE_CDummyPed));
    if (m_pAnimBlender && (*reinterpret_cast<const uint8_t*>(m_pAnimBlender) & 1u) != 0)
    {
        Core::Hook::CallMethod<void*>(
            0x00509FF0,
            &Core::StaticRef<uint8_t>(0x016397D0),
            reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(m_pAnimBlender) + 0x1A04),
            static_cast<uint8_t>(1));
    }

    Core::Hook::CallMethod<void>(0x009E2220, this);
    if (Core::Hook::CallMethod<uint8_t>(0x00BC6120, this))
    {
        if (m_pDrawHandler)
            *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(m_pDrawHandler) + 4) = nullptr;
        if (m_pHeldObject)
        {
            Core::Hook::CallMethod<void>(0x009E6580, m_pHeldObject, &m_pHeldObject);
            m_pHeldObject = nullptr;
        }
        CleanupDynamicData_Impl();
        Core::Hook::CallMethod<int>(0x009E71A0, this);
    }

    Core::Hook::CallMethod<void>(0x00BC64D0, this);
    Core::Hook::CallMethod<int>(0x00BC5EE0, this, -1, 0x2E);

    if (m_pPedData && m_bOwnsPedData && m_bDeletePedData)
    {
        Core::Hook::CallMethod<void>(0x00A66830, m_pPedData);
        Core::Hook::CallMethod<void>(0x00C79660, Core::StaticRef<void*>(0x018A82B8), m_pPedData);
        m_pPedData = nullptr;
        m_bOwnsPedData = 0;
    }

    if (m_pDrawHandler)
    {
        void* shader = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(m_pDrawHandler) + 4);
        if (shader)
        {
            using RelFn = void(__thiscall*)(void*, void*);
            (*reinterpret_cast<RelFn**>(shader))[6](shader, shader);
            if (m_pDrawHandler)
                *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(m_pDrawHandler) + 4) = nullptr;
        }
    }

    using ScalarDtorFn = void(__thiscall*)(void*, int);
    if (m_pTask)
    {
        using AbortFn = void(__thiscall*)(void*, void*, int, int);
        (*reinterpret_cast<AbortFn**>(m_pTask))[5](m_pTask, this, 2, 0); // +0x14
        if (m_pTask)
            (*reinterpret_cast<ScalarDtorFn**>(m_pTask))[0](m_pTask, 1);
        m_pTask = nullptr;
    }

    Core::Hook::Call<void>(0x00929820, m_nAnimGroup);
    if (m_pPrevTask)
    {
        (*reinterpret_cast<ScalarDtorFn**>(m_pPrevTask))[0](m_pPrevTask, 1);
        m_pPrevTask = nullptr;
    }

    m_ikManager.Dtor_Impl();
    return Core::Hook::CallMethod<int>(0x009E22D0, this);
}

// 0x00BC9210
CDummyPed* CDummyPed::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Dtor_Impl();
    if ((flags & 1) != 0)
        Core::Hook::CallMethod<void>(0x00C79660, Core::StaticRef<void*>(0x018A82BC), this);
    return this;
}

// ============================================================================
// Hook Installation
// ============================================================================

void PlayerDummyPed::InstallHooks()
{
    // Ortak CEntity fonksiyonlari (0x447970, 0x89BBF0, 0x89BC10, 0x89E930, 0x9E69E0,
    // 0x9E6A40, 0x9E7CF0, 0x9E9E10, 0x9EAF60) InteriorPortal::InstallHooks() icinde zaten kuruldu.
    // < 5B yaprak fonksiyonlar (0x5FDCD0, 0x707920, 0xC28820, 0xCFAEE0) detour ile ezilmez.

    // CDynamicEntity
    Core::Hook::Install(0x009E0410, &CDynamicEntityBase::AddToInterior_Impl);
    Core::Hook::Install(0x009E0440, &CDynamicEntityBase::RemoveFromInterior_Impl);
    Core::Hook::Install(0x009E0490, &CDynamicEntityBase::GetBoundRadius_Impl);
    Core::Hook::Install(0x009E04D0, &CDynamicEntityBase::GetWorldBoundCentre_Impl);
    Core::Hook::Install(0x009E05C0, &CDynamicEntityBase::GetBoundCentreTransformed_Impl);
    Core::Hook::Install(0x009E0610, &CDynamicEntityBase::GetBoundSphere_Impl);
    Core::Hook::Install(0x009E0660, &CDynamicEntityBase::GetBoundCentre_Impl);
    Core::Hook::Install(0x009E0690, &CDynamicEntityBase::GetBoundBoxMin_Impl);
    Core::Hook::Install(0x009E06C0, &CDynamicEntityBase::GetWorldBoundRect_Impl);
    Core::Hook::Install(0x009E0BD0, &CDynamicEntityBase::CalcWorldBoundBox_Impl);
    Core::Hook::Install(0x009E18A0, &CDynamicEntityBase::UpdateSkeletonOrUnk_Impl);
    Core::Hook::Install(0x009E1960, &CDynamicEntityBase::AddToWorldSectors_Impl);
    Core::Hook::Install(0x009E1B70, &CDynamicEntityBase::UpdateAnim_Impl);
    Core::Hook::Install(0x009E1ED0, &CDynamicEntityBase::RemoveFromWorldSectors_Impl);
    Core::Hook::Install(0x009E22A0, &CDynamicEntityBase::CleanupDynamicData_Impl);

    // CPhysical
    Core::Hook::Install(0x00A48E40, &CPhysicalBase::SetPosition_Impl);
    Core::Hook::Install(0x00A48EB0, &CPhysicalBase::SetMatrixAndWarp_Impl);

    // CPlayerPed / CPed
    Core::Hook::Install(0x00447BA0, &CPlayerPed::CanConvertToDummyDefault_Impl);
    Core::Hook::Install(0x0089C520, &CPlayerPed::ResetSubObj89C520_Impl);
    Core::Hook::Install(0x0089C560, &CPlayerPed::UpdateUnk7C0And7C4_Impl);
    Core::Hook::Install(0x0089C5A0, &CPlayerPed::DeleteDrawHandlerThunk_Impl);
    Core::Hook::Install(0x0089D360, &CPlayerPed::UpdateUnk137_Impl);
    Core::Hook::Install(0x0089E4B0, &CPlayerPed::SetUnkFlag20AndNotifyD68_Impl);
    Core::Hook::Install(0x0089ED00, &CPlayerPed::SetPedHeading_Impl);
    Core::Hook::Install(0x008A3850, &CPlayerPed::PreRenderPedInternal_Impl);
    Core::Hook::Install(0x008A3B30, &CPlayerPed::RenderPed_Impl);
    Core::Hook::Install(0x008A3EC0, &CPlayerPed::RemoveFromVehicleDefault_Impl);
    Core::Hook::Install(0x008A5060, &CPlayerPed::GetHeadOrCenterPosition_Impl);
    Core::Hook::Install(0x008A8CC0, &CPlayerPed::TeleportPed_Impl);
    Core::Hook::Install(0x009C0AA0, &CPlayerPed::SetModelIndex_Impl);
    // 0x009C0B00: stru_F21A6C.m_pFinalCam alan ofseti ASM'de acik hex olarak yok -> orijinale delege.
    // 0x009C1910: global hWnd hex adresi pakette yok -> orijinale delege.
    Core::Hook::Install(0x009C1E60, &CPlayerPed::Dtor_Impl);
    Core::Hook::Install(0x009C2260, &CPlayerPed::ScalarDeletingDtor_Impl);

    // CDummyPed
    Core::Hook::Install(0x00BC64C0, &CDummyPed::SetFlag400_Impl);
    Core::Hook::Install(0x00BC6DC0, &CDummyPed::SetModelIndex_Impl);
    Core::Hook::Install(0x00BC7080, &CDummyPed::PreRender_Impl);
    Core::Hook::Install(0x00BC7230, &CDummyPed::Render_Impl);
    Core::Hook::Install(0x00BC7270, &CDummyPed::CanConvert_Impl);
    Core::Hook::Install(0x00BC7450, &CDummyPed::GetHeadOrCenterPosition_Impl);
    Core::Hook::Install(0x00BC7570, &CDummyPed::CtorFromModel_Impl);
    Core::Hook::Install(0x00BC77F0, &CDummyPed::CtorFromPed_Impl);
    Core::Hook::Install(0x00BC8170, &CDummyPed::ProcessControl_Impl);
    Core::Hook::Install(0x00BC90C0, &CDummyPed::Dtor_Impl);
    Core::Hook::Install(0x00BC9210, &CDummyPed::ScalarDeletingDtor_Impl);

    Core::Log::Info("PlayerDummyPed: Hooks installed.");
}

} // namespace Game
