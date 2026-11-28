#include "StdInc.h"
#include "Game/InteriorPortal.h"
#include "Core/Hook.h"
#include "Core/Log.h"

#include <cmath>
#include <cfloat>

namespace Game
{

namespace
{

constexpr uintptr_t VTABLE_CInteriorInst = 0x00D88DB4;
constexpr uintptr_t VTABLE_CPortalInst   = 0x00DAADDC;

// ============================================================================
// Shared CEntity VTable Methods (hooked once here, shared by PlayerDummyPed)
// ============================================================================

// 0x00447970 (5 bytes: xor al, al; retn 0Ch)
uint8_t __stdcall EntityReturnFalse3_Hook(int, int, int) { return 0; }

// 0x0089BBF0
uint32_t __fastcall Entity_SetVisibleFlag_Hook(CBuildingBase* self, void* /*edx*/, uint8_t visible)
{
    const uint32_t diff = (self->m_nFlags ^ (static_cast<uint32_t>(visible) << 5)) & 0x20u;
    self->m_nFlags ^= diff;
    return diff;
}

// 0x0089BC10
void __fastcall Entity_SetHeading_Hook(CBuildingBase* self, void* /*edx*/, float heading)
{
    if (self->m_pMatrix)
    {
        const float c = static_cast<float>(std::cos(static_cast<double>(heading)));
        const float s = static_cast<float>(std::sin(static_cast<double>(heading)));
        IntMat34* m = self->m_pMatrix;
        m->right.x = c;
        m->right.y = s;
        m->right.z = 0.0f;
        m->up.x    = -0.0f - s;
        m->up.y    = c;
        m->up.z    = 0.0f;
        m->at.x    = 0.0f;
        m->at.y    = 0.0f;
        m->at.z    = 1.0f;
    }
    else
    {
        self->m_fHeading = heading;
    }
}

// 0x0089E930 — CPed__SetPositionRaw
void* __fastcall Entity_SetPositionRaw_Hook(CBuildingBase* self, void* /*edx*/, const float* pos, int, int)
{
    if (self->m_pMatrix)
    {
        self->m_pMatrix->pos.x = pos[0];
        self->m_pMatrix->pos.y = pos[1];
        self->m_pMatrix->pos.z = pos[2];
        self->m_pMatrix->pos.w = pos[3];
        return self->m_pMatrix;
    }
    self->m_vecPos.x = pos[0];
    self->m_vecPos.y = pos[1];
    self->m_vecPos.z = pos[2];
    return const_cast<float*>(pos);
}

// 0x008B8FE0 — CEntity::GetPositionCopy
const float* __fastcall Entity_GetPositionCopy_Hook(CBuildingBase* self, void* /*edx*/, float* outPos)
{
    const float* src = self->m_pMatrix ? &self->m_pMatrix->pos.x : &self->m_vecPos.x;
    outPos[0] = src[0];
    outPos[1] = src[1];
    outPos[2] = src[2];
    outPos[3] = src[3];
    return src;
}

// 0x009E69E0 — CEntity__SetModelByName
int __fastcall CEntity_SetModelByName_Hook(CBuildingBase* self, void* /*edx*/, const char* modelName)
{
    int modelIdx = 0;
    Core::Hook::Call<void*>(0x0098AA80, modelName, &modelIdx);
    using SetModelFn = int(__thiscall*)(void*, int);
    return reinterpret_cast<SetModelFn*>(self->m_vftable)[14](self, modelIdx);
}

// 0x009E6A10 — CEntity__PreRender
int __fastcall CEntity_PreRender_Hook(CBuildingBase* self, void* /*edx*/, int arg)
{
    if (self->m_pDrawHandler)
        Core::Hook::CallMethod<void>(0x00A4BEA0, self->m_pDrawHandler, arg);
    using UpdatePhysFn = int(__thiscall*)(void*, int);
    return reinterpret_cast<UpdatePhysFn*>(self->m_vftable)[19](self, arg);
}

// 0x009E6A40 — CEntity__UpdatePhysics
void __fastcall CEntity_UpdatePhysics_Hook(CBuildingBase* self, void* /*edx*/, int arg)
{
    void* phys = self->m_pPhysicsInst;
    if (!phys)
        return;
    using GetTypeFn = int(__thiscall*)(void*);
    using UpdateFn  = void(__thiscall*)(void*, int);
    auto* vt = *reinterpret_cast<void***>(phys);
    auto getType = reinterpret_cast<GetTypeFn>(vt[1]);
    if (getType(phys) >= 13 || getType(phys) == 3)
        reinterpret_cast<UpdateFn>(vt[2])(phys, arg);
}

// 0x009E6A80 — CEntity__DeleteDrawHandler
void __fastcall CEntity_DeleteDrawHandler_Hook(CBuildingBase* self, void* /*edx*/)
{
    if (!self->m_pDrawHandler)
        return;

    Core::Hook::CallMethod<void>(0x00A4C0B0, &Core::StaticRef<uint8_t>(0x01660CB8), self->m_pDrawHandler);
    self->m_pDrawHandler = nullptr;

    void** modelTable = &Core::StaticRef<void*>(0x015F73B0);
    uintptr_t mi = reinterpret_cast<uintptr_t>(modelTable[self->m_nModelIndex]);
    Core::Hook::CallMethod<void>(0x0098E470, reinterpret_cast<void*>(mi));

    using GetModelTypeFn = uint8_t(__thiscall*)(void*);
    auto getType = (*reinterpret_cast<GetModelTypeFn**>(mi))[3]; // +0x0C
    if (getType(reinterpret_cast<void*>(mi)) == 5)
        --(*reinterpret_cast<int32_t*>(mi + 0xB0));
    else if (getType(reinterpret_cast<void*>(mi)) == 6)
        --(*reinterpret_cast<int32_t*>(mi + 0xAC));
}

// 0x009E6D80 — CEntity__UpdateTransform
int __fastcall CEntity_UpdateTransform_Hook(CBuildingBase* self, void* /*edx*/)
{
    Core::StaticRef<void*>(0x01639574) = self;
    if (self->m_pMatrix)
        self->m_nFlags2 |= 0x400000u;
    else
        self->m_nFlags2 &= ~0x400000u;

    float rect[4];
    using GetRectFn = void(__thiscall*)(void*, float*);
    using AddGridFn = int(__thiscall*)(void*, const float*);
    auto* vt = reinterpret_cast<void**>(self->m_vftable);
    reinterpret_cast<GetRectFn>(vt[26])(self, rect);
    return reinterpret_cast<AddGridFn>(vt[5])(self, rect);
}

// 0x009E7C20 — CEntity__SetModelIndex
void __fastcall CEntity_SetModelIndex_Hook(CBuildingBase* self, void* /*edx*/, int modelIndex)
{
    void** modelTable = &Core::StaticRef<void*>(0x015F73B0);
    const uintptr_t mi = reinterpret_cast<uintptr_t>(modelTable[modelIndex]);
    self->m_nModelIndex = static_cast<int16_t>(modelIndex);

    if ((self->m_nFlags2 & 0x10u) == 0)
    {
        const uint8_t hasDrawable = Core::Hook::CallMethod<uint8_t>(0x009E6B10, self);
        self->m_nFlags2 ^= (self->m_nFlags2 ^ (static_cast<uint32_t>(hasDrawable) << 4)) & 0x10u;
    }

    if ((*reinterpret_cast<const uint32_t*>(mi + 0x40) & 0x2000u) != 0)
        self->m_nFlags2 |= 0x4000000u;

    if (Core::Hook::CallMethod<int>(0x0098EA30, reinterpret_cast<void*>(mi)) > 0 ||
        (*reinterpret_cast<const uint8_t*>(mi + 0x5B) & 0x40u) != 0 ||
        Core::Hook::CallMethod<int>(0x0098ED70, reinterpret_cast<void*>(mi), 0x12) > 0)
    {
        self->m_nFlags |= 0x00800000u;
    }

    if (*reinterpret_cast<const float*>(mi + 0x1C) < 0.5f || (self->m_nFlags2 & 0x3C0u) == 0x40u)
        self->m_nFlags |= 0x40000000u;

    using GetModelTypeFn = uint8_t(__thiscall*)(void*);
    const uint8_t mtype = (*reinterpret_cast<GetModelTypeFn**>(mi))[3](reinterpret_cast<void*>(mi));
    if (mtype == 2 || modelIndex == Core::StaticRef<int>(0x01690BA8))
        self->m_nFlags2 |= 0x8000u;
    else
        self->m_nFlags2 &= ~0x8000u;

    self->m_nUnk50 = *reinterpret_cast<const uint32_t*>(mi + 0x2C);
    if (*reinterpret_cast<const uint16_t*>(mi + 0x52) != 0xFFFFu)
        self->m_nFlags2 |= 0x8000000u;
}

// 0x009E7CF0 — CEntity__CreateDrawHandler
uint8_t __fastcall CEntity_CreateDrawHandler_Hook(CBuildingBase* self, void* /*edx*/)
{
    if ((self->m_nFlags & 0x20u) == 0 || self->m_pDrawHandler != nullptr)
        return 0;

    void** modelTable = &Core::StaticRef<void*>(0x015F73B0);
    const uintptr_t mi = reinterpret_cast<uintptr_t>(modelTable[self->m_nModelIndex]);
    const uintptr_t fragType = *reinterpret_cast<const uintptr_t*>(mi + 0x08);
    void* drawable = nullptr;
    if (fragType)
    {
        drawable = *reinterpret_cast<void**>(fragType + 0xB4);
        self->m_nFlags |= 0x4000000u;
    }
    else
    {
        void** drawableHolder = *reinterpret_cast<void***>(mi + 0x0C);
        if (!drawableHolder)
            return 0;
        drawable = *drawableHolder;
    }
    if (!drawable)
        return 0;

    void* dh = Core::Hook::CallMethod<void*>(0x00A4C020, &Core::StaticRef<uint8_t>(0x01660CB8), self, drawable);
    self->m_pDrawHandler = dh;
    if (!dh)
        return 0;

    Core::Hook::CallMethod<void>(0x0098E460, reinterpret_cast<void*>(mi));
    using GetModelTypeFn = uint8_t(__thiscall*)(void*);
    auto getType = (*reinterpret_cast<GetModelTypeFn**>(mi))[3];
    if (getType(reinterpret_cast<void*>(mi)) == 5)
        ++(*reinterpret_cast<int32_t*>(mi + 0xB0));
    else if (getType(reinterpret_cast<void*>(mi)) == 6)
        ++(*reinterpret_cast<int32_t*>(mi + 0xAC));

    if ((*reinterpret_cast<const uint32_t*>(mi + 0x40) & 0x1000u) != 0)
        self->m_nFlags |= 0x10000u;
    if ((*reinterpret_cast<const uint8_t*>(mi + 0x40) & 0x10u) != 0)
        self->m_nFlags |= 0x20000u;

    int bucketMask = -1;
    if (*reinterpret_cast<void**>(mi + 0x08))
    {
        bucketMask = Core::Hook::CallMethod<int>(0x00521220, *reinterpret_cast<void**>(mi + 0x08));
    }
    else
    {
        using GetBucketMaskFn = int(__thiscall*)(void*, int);
        bucketMask = (*reinterpret_cast<GetBucketMaskFn**>(drawable))[16](drawable, 0); // +0x40
    }

    if (bucketMask != -1)
    {
        if ((bucketMask & 2) != 0) self->m_nFlags |= 0x1000u;
        if ((bucketMask & 4) != 0) self->m_nFlags |= 0x2000u;
        if ((bucketMask & 8) != 0) self->m_nFlags |= 0x4000u;
        if ((bucketMask & 0x10) != 0) self->m_nFlags |= 0x8000u;
        if ((bucketMask & 0x20) != 0) self->m_nFlags |= 0x8000u;
    }

    Core::Hook::CallMethod<void>(0x00A4BCA0, self->m_pDrawHandler, reinterpret_cast<void*>(mi), self);

    if ((self->m_nFlags2 & 0x10u) == 0)
    {
        const uint8_t hasDrawable = Core::Hook::CallMethod<uint8_t>(0x009E6B10, self);
        self->m_nFlags2 ^= (self->m_nFlags2 ^ (static_cast<uint32_t>(hasDrawable) << 4)) & 0x10u;
    }

    if ((*reinterpret_cast<const uint32_t*>(mi + 0x40) & 0x800u) != 0 && self->m_nLightAlpha == 0xFFu)
    {
        const void* posPtr = self->m_pMatrix ? static_cast<const void*>(&self->m_pMatrix->pos) : static_cast<const void*>(&self->m_vecPos);
        const double lum = Core::Hook::Call<double>(0x00888B00, posPtr, self->m_nInteriorHash, static_cast<int>(self->m_nInteriorIndex));
        if (lum == 1.0)
            self->m_nLightAlpha = 0xFEu;
        else
            self->m_nLightAlpha = static_cast<uint8_t>(static_cast<int>(static_cast<float>(lum) * 255.0f));
    }

    if (Core::Hook::CallMethod<int>(0x0098EA30, reinterpret_cast<void*>(mi)) > 0 ||
        (*reinterpret_cast<const uint8_t*>(mi + 0x5B) & 0x40u) != 0 ||
        Core::Hook::CallMethod<int>(0x0098ED70, reinterpret_cast<void*>(mi), 0x12) > 0)
    {
        self->m_nFlags |= 0x00800000u;
    }

    if ((self->m_nFlags & 0x10000u) != 0 && (self->m_nFlags & 0x80u) == 0 && (self->m_nFlags & 0x8000u) == 0)
        self->m_nFlags &= ~0x10000u;

    return 1;
}

// 0x009E8680 — CEntity__AddToInterior
int __fastcall CEntity_AddToInterior_Hook(CBuildingBase* self, void* /*edx*/)
{
    Core::StaticRef<void*>(0x01639574) = self;
    if (self->m_nInteriorHash > -1)
    {
        void* pool = Core::StaticRef<void*>(0x0165D2E4);
        void* interior = Core::Hook::CallMethod<void*>(0x00A4C560, pool, self->m_nInteriorHash);
        if (interior)
            return Core::Hook::CallMethod<int>(0x00A40000, interior, self, static_cast<int>(self->m_nInteriorIndex), static_cast<int>(self->m_nUnk44));
    }
    return self->m_nInteriorHash;
}

// 0x009E86C0 — CEntity__RemoveFromInterior
int __fastcall CEntity_RemoveFromInterior_Hook(CBuildingBase* self, void* /*edx*/)
{
    if (self->m_nInteriorHash > -1 && self->m_nInteriorIndex > -1)
    {
        void* pool = Core::StaticRef<void*>(0x0165D2E4);
        void* interior = Core::Hook::CallMethod<void*>(0x00A4C560, pool, self->m_nInteriorHash);
        if (interior)
            Core::Hook::CallMethod<void>(0x00A3D150, interior, self);
    }
    return self->m_nInteriorHash;
}

// 0x009E9BA0 — CEntity__UpdateRenderAlpha
int __fastcall CEntity_UpdateRenderAlpha_Hook(CBuildingBase* self, void* /*edx*/)
{
    void** modelTable = &Core::StaticRef<void*>(0x015F73B0);
    const uintptr_t mi = reinterpret_cast<uintptr_t>(modelTable[self->m_nModelIndex]);
    if ((self->m_nFlags2 & 0x10u) == 0)
        return 0;

    if (self->m_pDrawHandler)
    {
        const uint32_t entType = (self->m_nFlags2 >> 6) & 0xFu;
        if (entType != 6 &&
            !Core::Hook::Call<uint8_t>(0x007955D0) &&
            (!Core::Hook::Call<uint8_t>(0x00405180) || entType != 3))
        {
            void* shader = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(self->m_pDrawHandler) + 4);
            if (shader)
            {
                using UpdateShaderFn = void(__thiscall*)(void*, void*);
                (*reinterpret_cast<UpdateShaderFn**>(shader))[3](shader, self); // +0x0C
            }
        }
    }

    if (Core::Hook::CallMethod<int>(0x0098EA60, reinterpret_cast<void*>(mi)) != 0)
    {
        const uint32_t flags = self->m_nFlags;
        const bool inInterior = ((flags >> 27) & 1u) != 0;
        float alpha = static_cast<float>(self->m_nAlpha) * 0.0039215689f;

        if (inInterior && self->m_nInteriorHash != -1)
        {
            void* pool = Core::StaticRef<void*>(0x0165D2E4);
            const uintptr_t interior = Core::Hook::CallMethod<uintptr_t>(0x00A4C560, pool, self->m_nInteriorHash);
            if (interior && *reinterpret_cast<void**>(interior + 0xF4) != nullptr)
            {
                auto* entF4 = *reinterpret_cast<CBuildingBase**>(interior + 0xF4);
                alpha = static_cast<float>(entF4->m_nAlpha) * 0.0039215689f;
                if (self == entF4)
                {
                    alpha *= *reinterpret_cast<const float*>(interior + 0x10C);
                }
                else
                {
                    auto* entF8 = *reinterpret_cast<CBuildingBase**>(interior + 0xF8);
                    if (self == entF8)
                    {
                        if (entF8)
                            alpha = static_cast<float>(entF8->m_nAlpha) * 0.0039215689f;
                    }
                    else
                    {
                        alpha = 1.0f - (*reinterpret_cast<const float*>(interior + 0x10C) * alpha);
                    }
                }
            }
        }
        else if (self->m_pLod)
        {
            auto* lod = static_cast<CBuildingBase*>(self->m_pLod);
            if ((lod->m_nFlags & 0x00800000u) != 0 &&
                ((lod->m_nFlags2 & 0x80000u) != 0 || (lod->m_nUnk5C & 0x2000u) != 0) &&
                Core::StaticRef<uint8_t>(0x00F346C5) == 1)
            {
                const float lodFade = static_cast<float>(255 - static_cast<int>(lod->m_nAlpha)) * 0.0039215689f;
                if (alpha > lodFade)
                    alpha = lodFade;
            }
        }

        if ((flags & 0x00800000u) != 0 && (inInterior || !Core::Hook::Call<uint8_t>(0x00B37BA0)))
        {
            const uint32_t raw = *reinterpret_cast<const uint32_t*>(mi + 0x5C);
            const float maxA = static_cast<float>(static_cast<double>(raw) * 999.9999389648438);
            const float lightAlpha = (maxA <= alpha) ? maxA : alpha;
            Core::Hook::CallMethod<void>(0x007E2600, self, lightAlpha);
        }

        Core::Hook::CallMethod<void>(0x009E71B0, self, alpha);
    }

    const uintptr_t mi2 = reinterpret_cast<uintptr_t>(modelTable[self->m_nModelIndex]);
    if ((*reinterpret_cast<const uint32_t*>(mi2 + 0x40) & 0xFF000000u) == 0x03000000u)
        Core::Hook::Call<void>(0x0088CCD0, self);

    return 0;
}

// 0x009E9E10 — CEntity__AddToGrid
void __fastcall CEntity_AddToGrid_Hook(CBuildingBase* self, void* /*edx*/, const float* boundRect)
{
    float minX = boundRect[0];
    float maxY = boundRect[1];
    float maxX = boundRect[2];
    float minY = boundRect[3];

    if (minX < -3000.0f) minX = -3000.0f;
    if (maxX >= 3000.0f) maxX = 2999.0f;
    if (minY < -3000.0f) minY = -3000.0f;
    if (maxY >= 3000.0f) maxY = 2999.0f;

    if ((self->m_nFlags & 0x40u) != 0)
    {
        const int x0 = static_cast<int>(minX * 0.0049999999f + 15.0f);
        const int x1 = static_cast<int>(maxX * 0.0049999999f + 15.0f);
        const int y0 = static_cast<int>(minY * 0.0049999999f + 15.0f);
        const int y1 = static_cast<int>(maxY * 0.0049999999f + 15.0f);

        self->m_nGridInfo =
            (static_cast<uint32_t>(x0 - 1024) & 0x7FFu) |
            (static_cast<uint32_t>((y0 << 11) - 0x1FF801) & 0x3FF800u) |
            (static_cast<uint32_t>((x1 - x0) << 22) & 0x7C00000u) |
            (static_cast<uint32_t>((y1 - y0) << 27) & 0xF8000000u);

        void** grid = &Core::StaticRef<void*>(0x011D2870);
        void* singlePool = Core::StaticRef<void*>(0x016B7758);
        for (int y = y0; y <= y1; ++y)
        {
            for (int x = x0; x <= x1; ++x)
            {
                void** node = Core::Hook::CallMethod<void**>(0x0096D520, singlePool);
                if (node)
                    node[0] = self;
                void*& head = grid[y * 30 + x];
                node[1] = head;
                head = node;
            }
        }
        return;
    }

    const int x0 = static_cast<int>(std::floor(minX * 0.02f + 60.0f));
    const int y0 = static_cast<int>(std::floor(minY * 0.02f + 60.0f));
    const int x1 = static_cast<int>(std::floor(maxX * 0.02f + 60.0f));
    const int y1 = static_cast<int>(std::floor(maxY * 0.02f + 60.0f));

    self->m_nGridInfo =
        (static_cast<uint32_t>(x0 - 1024) & 0x7FFu) |
        (static_cast<uint32_t>((y0 << 11) - 0x1FF801) & 0x3FF800u) |
        (static_cast<uint32_t>((x1 - x0) << 22) & 0x7C00000u) |
        (static_cast<uint32_t>((y1 - y0) << 27) & 0xF8000000u);

    int maxZ = 0;
    if ((self->m_nFlags2 & 0x3C0u) == 0x40u)
    {
        void** modelTable = &Core::StaticRef<void*>(0x015F73B0);
        const uintptr_t mi = reinterpret_cast<uintptr_t>(modelTable[self->m_nModelIndex]);
        const float* bmin = reinterpret_cast<const float*>(mi + 0x20);
        const float* bmax = reinterpret_cast<const float*>(mi + 0x30);
        alignas(16) IntMat34 m;
        Core::Hook::CallMethod<float*>(0x005090F0, self, &m.right.x);
        const float z1 = m.right.z * bmin[0] + m.up.z * bmin[1] + m.at.z * bmin[2] + m.pos.z;
        const float z2 = m.right.z * bmax[0] + m.up.z * bmax[1] + m.at.z * bmax[2] + m.pos.z;
        maxZ = static_cast<int>((z1 > z2) ? z1 : z2);
        if (maxZ < 0) maxZ = 0;
    }

    void* singlePool = Core::StaticRef<void*>(0x016B7758);
    void* doublePool = Core::StaticRef<void*>(0x016B775C);
    const uint32_t entType = (self->m_nFlags2 >> 6) & 0xFu;

    for (int y = y0; y <= y1; ++y)
    {
        for (int x = x0; x <= x1; ++x)
        {
            const int cx = (x <= 0) ? 0 : (x >= 119 ? 119 : x);
            const int cy = (y <= 0) ? 0 : (y >= 119 ? 119 : y);

            if (entType == 1)
            {
                if ((self->m_nFlags & 0x40u) == 0)
                    Core::Hook::Call<void>(0x00818110, x, y, maxZ, self);
                void** head = reinterpret_cast<void**>(Core::Rebase(0x011A8568) + (cy * 120 + cx) * 12);
                void** node = Core::Hook::CallMethod<void**>(0x0096D520, singlePool);
                if (node)
                    node[0] = self;
                node[1] = *head;
                *head = node;
                continue;
            }

            void** head = nullptr;
            const int cell = ((y & 0xF) << 4) + (x & 0xF);
            switch (entType)
            {
                case 2: head = reinterpret_cast<void**>(Core::Rebase(0x011A7160) + cell * 20); break;
                case 3: head = reinterpret_cast<void**>(Core::Rebase(0x011A7164) + cell * 20); break;
                case 4: head = reinterpret_cast<void**>(Core::Rebase(0x011A7168) + cell * 20); break;
                case 5:
                case 6: head = reinterpret_cast<void**>(Core::Rebase(0x011A856C) + (cy * 120 + cx) * 12); break;
                case 7: head = reinterpret_cast<void**>(Core::Rebase(0x011A716C) + cell * 20); break;
                case 8: head = reinterpret_cast<void**>(Core::Rebase(0x011A7170) + cell * 20); break;
                default: break;
            }

            void** node = Core::Hook::CallMethod<void**>(0x0096D520, doublePool);
            if (node)
                node[0] = self;
            node[2] = nullptr;
            node[1] = *head;
            if (*head)
                static_cast<void**>(*head)[2] = node;
            *head = node;
        }
    }
}

// 0x009EA540 — CEntity__Render
int __fastcall CEntity_Render_Hook(CBuildingBase* self, void* /*edx*/, int arg0, int arg1, int arg2, int /*arg3*/)
{
    if (!self->m_pDrawHandler)
        return 0;

    void* drawable = *reinterpret_cast<void**>(self->m_pDrawHandler);
    if (drawable && (self->m_nFlags & 0x4000000u) == 0)
    {
        const uintptr_t skelData = *reinterpret_cast<const uintptr_t*>(reinterpret_cast<uintptr_t>(drawable) + 0x0C);
        if (skelData && *reinterpret_cast<const uint16_t*>(skelData + 0x14) > 1u)
            return 0;
    }

    Core::Hook::CallMethod<void>(0x00A4BD30, self->m_pDrawHandler, arg1);

    if ((self->m_nFlags & 0x4000000u) != 0)
    {
        void** modelTable = &Core::StaticRef<void*>(0x015F73B0);
        void* mi = modelTable[self->m_nModelIndex];
        using GetTypeFn = uint8_t(__thiscall*)(void*);
        if ((*reinterpret_cast<GetTypeFn**>(mi))[3](mi) != 6)
        {
            void* dc = Core::Hook::Call<void*>(0x007BDD80, 0x60, 0);
            if (dc)
            {
                void* mat = Core::Hook::CallMethod<void*>(0x00447980, self);
                const uint8_t rflags = Core::Hook::CallMethod<uint8_t>(0x004479A0, self);
                dc = Core::Hook::CallMethod<void*>(0x007BE560, dc, static_cast<int>(self->m_nModelIndex), arg2, static_cast<uint32_t>(self->m_nLightAlpha), static_cast<uint32_t>(rflags), mat, arg0, arg1);
            }
            Core::Hook::CallMethod<void>(0x00404E90, dc);
        }
    }
    else
    {
        if (!self->m_pMatrix)
        {
            Core::Hook::CallMethod<void>(0x009EA460, self);
            Core::Hook::CallMethod<void>(0x009E9440, &self->m_vecPos, self->m_pMatrix);
        }
        alignas(16) IntMat34 matCopy;
        Core::Hook::CallMethod<float*>(0x00441ED0, &matCopy, self->m_pMatrix);

        void* dc = Core::Hook::Call<void*>(0x007BDD80, 0x40, 0);
        if (dc)
        {
            const uint8_t rflags = Core::Hook::CallMethod<uint8_t>(0x004479A0, self);
            dc = Core::Hook::CallMethod<void*>(0x007BFAA0, dc, static_cast<int>(self->m_nModelIndex), arg2, static_cast<uint32_t>(self->m_nLightAlpha), static_cast<uint32_t>(rflags), &matCopy, arg0, arg1);
        }
        Core::Hook::CallMethod<void>(0x00404E90, dc);
    }

    Core::Hook::CallMethod<void>(0x00A4BD50, self->m_pDrawHandler, arg1);
    return 0;
}

// 0x009EA680 — CEntity__RemoveFromGrid
void __fastcall CEntity_RemoveFromGrid_Hook(CBuildingBase* self, void* /*edx*/)
{
    if ((self->m_nFlags2 & 0x400000u) != 0)
    {
        if (!self->m_pMatrix)
        {
            Core::Hook::CallMethod<void>(0x009EA460, self);
            Core::Hook::CallMethod<void>(0x009E9440, &self->m_vecPos, self->m_pMatrix);
        }
    }
    else if (self->m_pMatrix)
    {
        Core::Hook::CallMethod<void>(0x009EA4B0, self);
    }

    float rect[4];
    using GetRectFn = void(__thiscall*)(void*, float*);
    reinterpret_cast<GetRectFn*>(self->m_vftable)[26](self, rect);

    float minX = rect[0];
    float maxY = rect[1];
    float maxX = rect[2];
    float minY = rect[3];
    if (minX < -3000.0f) minX = -3000.0f;
    if (maxX >= 3000.0f) maxX = 2999.0f;
    if (minY < -3000.0f) minY = -3000.0f;
    if (maxY >= 3000.0f) maxY = 2999.0f;

    void* singlePool = Core::StaticRef<void*>(0x016B7758);
    void* doublePool = Core::StaticRef<void*>(0x016B775C);

    if ((self->m_nFlags & 0x40u) != 0)
    {
        const int x0 = static_cast<int>(minX * 0.0049999999f + 15.0f);
        const int x1 = static_cast<int>(maxX * 0.0049999999f + 15.0f);
        const int y0 = static_cast<int>(minY * 0.0049999999f + 15.0f);
        const int y1 = static_cast<int>(maxY * 0.0049999999f + 15.0f);
        void** grid = &Core::StaticRef<void*>(0x011D2870);

        for (int y = y0; y <= y1; ++y)
        {
            for (int x = x0; x <= x1; ++x)
            {
                void** head = &grid[y * 30 + x];
                void** cur = static_cast<void**>(*head);
                void** prev = nullptr;
                while (cur)
                {
                    if (cur[0] == self)
                    {
                        if (*head == cur)
                            *head = cur[1];
                        else if (prev)
                            prev[1] = cur[1];
                        Core::Hook::CallMethod<void>(0x00C79660, singlePool, cur);
                        break;
                    }
                    prev = cur;
                    cur = static_cast<void**>(cur[1]);
                }
            }
        }
        return;
    }

    const int x0 = static_cast<int>(std::floor(minX * 0.02f + 60.0f));
    const int x1 = static_cast<int>(std::floor(maxX * 0.02f + 60.0f));
    const int y0 = static_cast<int>(std::floor(minY * 0.02f + 60.0f));
    const int y1 = static_cast<int>(std::floor(maxY * 0.02f + 60.0f));
    const uint32_t entType = (self->m_nFlags2 >> 6) & 0xFu;

    for (int y = y0; y <= y1; ++y)
    {
        for (int x = x0; x <= x1; ++x)
        {
            const int cx = (x <= 0) ? 0 : (x >= 119 ? 119 : x);
            const int cy = (y <= 0) ? 0 : (y >= 119 ? 119 : y);

            if (entType == 1)
            {
                void** head = reinterpret_cast<void**>(Core::Rebase(0x011A8568) + (cy * 120 + cx) * 12);
                Core::Hook::CallMethod<void>(0x007DB8D0, head, self);
                continue;
            }

            void** head = nullptr;
            const int cell = ((y & 0xF) << 4) + (x & 0xF);
            switch (entType)
            {
                case 2: head = reinterpret_cast<void**>(Core::Rebase(0x011A7160) + cell * 20); break;
                case 3: head = reinterpret_cast<void**>(Core::Rebase(0x011A7164) + cell * 20); break;
                case 4: head = reinterpret_cast<void**>(Core::Rebase(0x011A7168) + cell * 20); break;
                case 5:
                case 6: head = reinterpret_cast<void**>(Core::Rebase(0x011A856C) + (cy * 120 + cx) * 12); break;
                case 7: head = reinterpret_cast<void**>(Core::Rebase(0x011A716C) + cell * 20); break;
                case 8: head = reinterpret_cast<void**>(Core::Rebase(0x011A7170) + cell * 20); break;
                default: break;
            }

            void** cur = static_cast<void**>(*head);
            while (cur)
            {
                if (cur[0] == self)
                {
                    if (*head == cur)
                        *head = cur[1];
                    if (cur[2])
                        static_cast<void**>(cur[2])[1] = cur[1];
                    if (cur[1])
                        static_cast<void**>(cur[1])[2] = cur[2];
                    Core::Hook::CallMethod<void>(0x00C79660, doublePool, cur);
                    break;
                }
                cur = static_cast<void**>(cur[1]);
            }
        }
    }
}

// 0x009EAF60 — CEntity__SetMatrix
void __fastcall CEntity_SetMatrix_Hook(CBuildingBase* self, void* /*edx*/, const IntMat34* mat, int, int)
{
    if (!self->m_pMatrix)
    {
        if (mat->at.z == 1.0f)
        {
            self->m_vecPos.x = mat->pos.x;
            self->m_vecPos.y = mat->pos.y;
            self->m_vecPos.z = mat->pos.z;
            self->m_fHeading = static_cast<float>(std::atan2(static_cast<double>(-0.0f - mat->up.x), static_cast<double>(mat->up.y)));
            return;
        }
        Core::Hook::CallMethod<void>(0x009EA460, self);
    }

    IntMat34* dst = self->m_pMatrix;
    dst->right.x = mat->right.x; dst->right.y = mat->right.y; dst->right.z = mat->right.z;
    dst->up.x    = mat->up.x;    dst->up.y    = mat->up.y;    dst->up.z    = mat->up.z;
    dst->at.x    = mat->at.x;    dst->at.y    = mat->at.y;    dst->at.z    = mat->at.z;
    dst->pos.x   = mat->pos.x;   dst->pos.y   = mat->pos.y;   dst->pos.z   = mat->pos.z;
}

// 0x00B59B30 — j_CEntity__RemoveFromGrid
void __fastcall Thunk_RemoveFromGrid_Hook(CBuildingBase* self, void* /*edx*/)
{
    CEntity_RemoveFromGrid_Hook(self, nullptr);
}

// 0x00C79550 — j_CEntity__UpdateTransform
int __fastcall Thunk_UpdateTransform_Hook(CBuildingBase* self, void* /*edx*/)
{
    return CEntity_UpdateTransform_Hook(self, nullptr);
}

inline float* ExpandRect2D(float* rect, float minX, float minY, float maxX, float maxY)
{
    rect[0] =  1000000.0f;
    rect[3] =  1000000.0f;
    rect[2] = -1000000.0f;
    rect[1] = -1000000.0f;

    if (minX < rect[0]) rect[0] = minX;
    if (minX > rect[2]) rect[2] = minX;
    if (minY < rect[3]) rect[3] = minY;
    if (minY > rect[1]) rect[1] = minY;

    if (maxX < rect[0]) rect[0] = maxX;
    if (maxX > rect[2]) rect[2] = maxX;
    if (maxY < rect[3]) rect[3] = maxY;
    if (maxY > rect[1]) rect[1] = maxY;
    return rect;
}

} // namespace

// ============================================================================
// CInteriorInst
// ============================================================================

// 0x00A3C6A0
float* CInteriorInst::GetBoundCentre3_Impl(float* out)
{
    out[0] = m_vecBoundCentre.x;
    out[1] = m_vecBoundCentre.y;
    out[2] = m_vecBoundCentre.z;
    return out;
}

// 0x00A3C6D0
void* CInteriorInst::GetUnkB0Ptr_Impl()
{
    return &m_vecUnkB0;
}

// 0x00A3D2A0
void* CInteriorInst::GetBoundCentre4_Impl(IntVec4* out)
{
    *out = m_vecBoundCentre;
    return out;
}

// 0x00A3D2E0
double CInteriorInst::GetBoundSphere_Impl(IntVec4* out)
{
    *out = m_vecBoundCentre;
    void** modelTable = &Core::StaticRef<void*>(0x015F73B0);
    const uintptr_t mi = reinterpret_cast<uintptr_t>(modelTable[m_nModelIndex]);
    return *reinterpret_cast<const float*>(mi + 0x1C);
}

// 0x00A3D320
float* CInteriorInst::GetWorldBoundRect_Impl(float* outRect)
{
    return ExpandRect2D(outRect, m_vecBoxMin.x, m_vecBoxMin.y, m_vecBoxMax.x, m_vecBoxMax.y);
}

// 0x00A3D3D0
void* CInteriorInst::GetBoundBox_Impl(IntVec4* outBox)
{
    outBox[0] = m_vecBoxMin;
    outBox[1] = m_vecBoxMax;
    return outBox;
}

// 0x00C4E5D0
double CInteriorInst::GetBoundRadius_Impl()
{
    return m_fBoundRadius;
}

// 0x00A41880
CInteriorInst* CInteriorInst::Ctor_Impl()
{
    Core::Hook::CallMethod<void*>(0x00B1B3E0, this);
    m_vftable = reinterpret_cast<void*>(Core::Rebase(VTABLE_CInteriorInst));

    m_portalObjects = { nullptr, 0, 0 };
    m_rooms         = { nullptr, 0, 0 };
    m_portals       = { nullptr, 0, 0 };
    m_unkArray150   = { nullptr, 0, 0 };

    m_nFlags  |= 0x21u;
    m_nFlags2  = (m_nFlags2 & 0xFFFFFE3Fu) | 0x200u;

    m_bUnk70 = 0; m_bUnk71 = 1; m_bUnk76 = 0;
    m_bUnk72 = 0; m_bUnk73 = 0; m_bUnk74 = 0; m_bUnk75 = 0;
    m_bUnk7B = 0; m_bUnk77 = 0; m_nUnk7C = 0;
    m_bUnk78 = 0; m_bUnk79 = 0; m_bUnk7A = 0;

    m_pUnkF4 = nullptr;
    m_pUnkF8 = nullptr;

    Core::Hook::CallMethod<void>(0x00A41830, &m_rooms, m_rooms.elements, static_cast<int>(m_rooms.capacity));
    m_rooms = { nullptr, 0, 0 };

    m_nUnkFC     = 0;
    m_nUnk100    = -1;
    m_nUnk108    = 0xFFu;
    m_fFadeAlpha = 1.0f;
    m_nUnk104    = 3;

    Core::Hook::Call<void>(0x005B1C10, m_unkArray150.elements);
    m_unkArray150 = { nullptr, 0, 0 };

    m_nFlags2 |= 0x4000000u;
    m_fUnk110  = 40.0f;
    m_fUnk114  = 40.0f;
    m_nUnk11C  = 0;
    m_bUnkE0   = 0;
    m_bUnk158  = 0;
    m_bUnk159  = 0;
    m_fUnk118  = 10001.0f; // 0x461C4400
    return this;
}

// 0x00A419F0
void CInteriorInst::Dtor_Impl()
{
    m_vftable = reinterpret_cast<void*>(Core::Rebase(VTABLE_CInteriorInst));
    m_fUnk118 = -10000.0f; // 0xC61C4000

    Core::Hook::CallMethod<void>(0x00A3CD00, this);
    Core::Hook::Call<void>(0x00B2A050, this);
    Core::Hook::CallMethod<void>(0x00A40650, this);
    if (!m_bUnk71)
        Core::Hook::CallMethod<void>(0x00A40DF0, this);

    Core::Hook::CallMethod<void>(0x00A3DF90, this);

    Core::Hook::Call<void>(0x005B1C10, m_unkArray150.elements);
    m_unkArray150 = { nullptr, 0, 0 };

    using ScalarDtorFn = void(__thiscall*)(void*, int);
    if (m_pUnkF4)
        (*reinterpret_cast<ScalarDtorFn**>(m_pUnkF4))[0](m_pUnkF4, 1);
    if (m_pUnkF8)
        (*reinterpret_cast<ScalarDtorFn**>(m_pUnkF8))[0](m_pUnkF8, 1);

    Core::Hook::Call<void>(0x005B1C10, m_portalObjects.elements);
    m_portalObjects = { nullptr, 0, 0 };

    if (Core::Hook::CallMethod<uint8_t>(0x00B53470, &Core::StaticRef<void*>(0x01690C2C), this))
        Core::Hook::CallMethod<void>(0x007DB8D0, &Core::StaticRef<void*>(0x01690C2C), this);

    Core::Hook::Call<void>(0x00936780, this);
    Core::Hook::CallMethod<void>(0x00A3CD00, this);

    Core::StaticRef<uint32_t>(0x0165D324) = 0;

    for (uint16_t roomIdx = 0; roomIdx < m_rooms.count; ++roomIdx)
    {
        const uintptr_t roomBase = reinterpret_cast<uintptr_t>(m_rooms.elements) + static_cast<uintptr_t>(roomIdx) * 0xA0u;
        void** listNode = *reinterpret_cast<void***>(roomBase + 8);
        while (listNode)
        {
            void* tracker = listNode[0];
            uintptr_t ent = *reinterpret_cast<uintptr_t*>(reinterpret_cast<uintptr_t>(tracker) + 0x34);

            using IsActiveFn = uint8_t(__thiscall*)(void*);
            if ((*reinterpret_cast<IsActiveFn**>(tracker))[4](tracker)) // +0x10
                Core::Hook::CallMethod<void>(0x00B28800, tracker);

            if (ent)
            {
                const uintptr_t netObj = *reinterpret_cast<const uintptr_t*>(ent + 0x6C);
                bool isLocal = true;
                if (netObj)
                {
                    using NetFn = uint8_t(__thiscall*)(void*);
                    isLocal = (*reinterpret_cast<const uint8_t*>(netObj + 0x0E) == 0) &&
                              ((*reinterpret_cast<NetFn**>(netObj))[24](reinterpret_cast<void*>(netObj)) != 0); // +0x60
                }

                const uint32_t entType = (*reinterpret_cast<const uint32_t*>(ent + 0x28) >> 6) & 0xFu;
                if (entType == 3) // Ped
                {
                    void* phys = *reinterpret_cast<void**>(ent + 0x38);
                    if (phys && phys == *reinterpret_cast<void**>(ent + 0x7C4))
                        Core::Hook::CallMethod<void>(0x008A6910, reinterpret_cast<void*>(ent), 1, 1, 1);

                    if (*reinterpret_cast<const uint8_t*>(ent + 0x219) != 0)
                    {
                        Core::Hook::Call<void>(0x008173C0, reinterpret_cast<void*>(ent), 1);
                        Core::Hook::Call<void>(0x00817350, reinterpret_cast<void*>(ent), 1);
                    }
                    else
                    {
                        const uint8_t createdBy = *reinterpret_cast<const uint8_t*>(ent + 0xA70);
                        if (createdBy != 2 && createdBy != 3 && isLocal)
                        {
                            Core::Hook::Call<void>(0x009F8D40, reinterpret_cast<void*>(ent), 1);
                        }
                        else if (!Core::Hook::CallMethod<uint8_t>(0x00926F20, Core::StaticRef<void*>(0x01544AD0), reinterpret_cast<void*>(ent)))
                        {
                            Core::Hook::Call<void>(0x008173C0, reinterpret_cast<void*>(ent), 1);
                            *reinterpret_cast<uint8_t*>(ent + 0x40) = 0;
                            *reinterpret_cast<uint8_t*>(ent + 0x41) = 2;
                            Core::Hook::Call<void>(0x00817350, reinterpret_cast<void*>(ent), 1);
                        }
                    }
                }
                else if (entType == 6) // DummyPed
                {
                    if (isLocal)
                    {
                        Core::Hook::Call<void>(0x009F8D40, reinterpret_cast<void*>(ent), 1);
                    }
                    else
                    {
                        Core::Hook::Call<void>(0x008173C0, reinterpret_cast<void*>(ent), 0);
                        *reinterpret_cast<uint8_t*>(ent + 0x40) = 0;
                        *reinterpret_cast<uint8_t*>(ent + 0x41) = 2;
                        Core::Hook::Call<void>(0x00817350, reinterpret_cast<void*>(ent), 0);
                    }
                }
                else if (entType == 2) // Vehicle
                {
                    const uint8_t createdBy = *reinterpret_cast<const uint8_t*>(ent + 0x1108);
                    if (createdBy != 2 && createdBy != 5 && isLocal)
                    {
                        void* vehFactory = Core::StaticRef<void*>(0x015F5514);
                        using DestroyVehFn = void(__thiscall*)(void*, void*);
                        (*reinterpret_cast<DestroyVehFn**>(vehFactory))[2](vehFactory, reinterpret_cast<void*>(ent));
                    }
                    else if (!Core::Hook::CallMethod<uint8_t>(0x00926F20, Core::StaticRef<void*>(0x01544AD0), reinterpret_cast<void*>(ent)))
                    {
                        Core::Hook::Call<void>(0x008173C0, reinterpret_cast<void*>(ent), 0);
                        *reinterpret_cast<uint8_t*>(ent + 0x40) = 0;
                        *reinterpret_cast<uint8_t*>(ent + 0x41) = 2;
                        Core::Hook::Call<void>(0x00817350, reinterpret_cast<void*>(ent), 0);
                    }
                }
                else if (entType == 4) // Object
                {
                    const uint8_t objBy = *reinterpret_cast<const uint8_t*>(ent + 0x22A);
                    const uint32_t objFlags = *reinterpret_cast<const uint32_t*>(ent + 0x210);
                    if (objBy != 2 && objBy != 7 && objBy != 6 && (objFlags & 0x20000u) == 0 && isLocal)
                    {
                        Core::StaticRef<uint32_t>(0x0165D324) = 1;
                        void* sub27C = *reinterpret_cast<void**>(ent + 0x27C);
                        if (sub27C)
                            (*reinterpret_cast<ScalarDtorFn**>(sub27C))[0](sub27C, 1);

                        const uint8_t objBy2 = *reinterpret_cast<const uint8_t*>(ent + 0x22A);
                        if (objBy2 == 1 || objBy2 == 4 || objBy2 == 3 || (*reinterpret_cast<const uint8_t*>(ent + 0x210) & 1u) != 0)
                        {
                            Core::Hook::Call<void>(0x008E05C0, reinterpret_cast<void*>(ent));
                            Core::StaticRef<uint32_t>(0x0165D324) |= 4u;
                        }
                        else
                        {
                            Core::Hook::Call<void>(0x008173C0, reinterpret_cast<void*>(ent), 1);
                            *reinterpret_cast<uint8_t*>(ent + 0x41) = 2;
                            Core::Hook::Call<void>(0x00817350, reinterpret_cast<void*>(ent), 1);
                            Core::StaticRef<uint32_t>(0x0165D324) |= 8u;
                        }
                    }
                    else
                    {
                        Core::StaticRef<uint32_t>(0x0165D324) = 0x10u;
                        if (Core::Hook::CallMethod<uint8_t>(0x00926F20, Core::StaticRef<void*>(0x01544AD0), reinterpret_cast<void*>(ent)))
                        {
                            Core::StaticRef<uint32_t>(0x0165D324) |= 0x80u;
                            Core::Hook::Call<void>(0x008173C0, reinterpret_cast<void*>(ent), 0);
                            *reinterpret_cast<uint8_t*>(ent + 0x41) = 2;
                            Core::Hook::Call<void>(0x00817350, reinterpret_cast<void*>(ent), 1);
                        }
                        else
                        {
                            Core::Hook::Call<void>(0x008173C0, reinterpret_cast<void*>(ent), 0);
                            Core::StaticRef<uint32_t>(0x0165D324) |= 0x20u;
                            *reinterpret_cast<int32_t*>(ent + 0x48) = -1;
                            *reinterpret_cast<uint8_t*>(ent + 0x40) = 0xFFu;
                            if ((*reinterpret_cast<const uint32_t*>(ent + 0x210) & 0x20000u) == 0)
                            {
                                *reinterpret_cast<uint8_t*>(ent + 0x41) = 2;
                                Core::Hook::Call<void>(0x00817350, reinterpret_cast<void*>(ent), 0);
                                Core::StaticRef<uint32_t>(0x0165D324) |= 0x40u;
                            }
                        }
                    }
                }
                else
                {
                    if ((*reinterpret_cast<const uint32_t*>(ent + 0x24) & 0x200000u) != 0)
                    {
                        Core::Hook::Call<void>(0x008173C0, reinterpret_cast<void*>(ent), 0);
                        *reinterpret_cast<int32_t*>(ent + 0x48) = -1;
                        *reinterpret_cast<uint8_t*>(ent + 0x40) = 0xFFu;
                    }
                    else
                    {
                        Core::Hook::Call<void>(0x008173C0, reinterpret_cast<void*>(ent), 0);
                        (*reinterpret_cast<ScalarDtorFn**>(ent))[0](reinterpret_cast<void*>(ent), 1);
                    }
                }
            }

            void** nextHead = *reinterpret_cast<void***>(reinterpret_cast<uintptr_t>(m_rooms.elements) + static_cast<uintptr_t>(roomIdx) * 0xA0u + 8);
            if (nextHead == listNode && nextHead && nextHead[0] &&
                *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(nextHead[0]) + 0x34) != nullptr)
            {
                Core::Hook::Call<void>(0x008173C0, reinterpret_cast<void*>(ent), 0);
                *reinterpret_cast<uint8_t*>(ent + 0x41) = 2;
                Core::Hook::Call<void>(0x00817350, reinterpret_cast<void*>(ent), 1);
                nextHead = *reinterpret_cast<void***>(reinterpret_cast<uintptr_t>(m_rooms.elements) + static_cast<uintptr_t>(roomIdx) * 0xA0u + 8);
            }
            listNode = nextHead;
        }

        const uintptr_t curRoom = reinterpret_cast<uintptr_t>(m_rooms.elements) + static_cast<uintptr_t>(roomIdx) * 0xA0u;
        Core::Hook::CallMethod<void>(0x00B53520, reinterpret_cast<void*>(curRoom + 8));
        auto* arr = reinterpret_cast<IntAtArray*>(curRoom);
        Core::Hook::Call<void>(0x005B1C10, arr->elements);
        *arr = { nullptr, 0, 0 };
    }

    Core::Hook::CallMethod<void>(0x00A41830, &m_rooms, m_rooms.elements, static_cast<int>(m_rooms.capacity));
    m_rooms = { nullptr, 0, 0 };

    if (m_unkArray150.capacity)
        Core::Hook::Call<void>(0x005B1C10, m_unkArray150.elements);
    if (m_portals.capacity)
        Core::Hook::Call<void>(0x005B1C10, m_portals.elements);
    if (m_rooms.capacity)
        Core::Hook::CallMethod<void>(0x00A41830, &m_rooms, m_rooms.elements, static_cast<int>(m_rooms.capacity));
    if (m_portalObjects.capacity)
        Core::Hook::Call<void>(0x005B1C10, m_portalObjects.elements);

    Core::Hook::CallMethod<void>(0x00B1B410, this);
}

// 0x00A424E0
CInteriorInst* CInteriorInst::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Dtor_Impl();
    if ((flags & 1) != 0)
        Core::Hook::CallMethod<void>(0x00C79660, Core::StaticRef<void*>(0x0165D2E4), this);
    return this;
}

// ============================================================================
// CPortalInst
// ============================================================================

// 0x00A0A070
void* CPortalInst::GetBoxMinPtr_Impl()
{
    return &m_vecBoxMin;
}

// 0x00CEF7A0
void* CPortalInst::GetBoxMaxPtr_Impl()
{
    return &m_vecBoxMax;
}

// 0x00B59B40
float* CPortalInst::GetBoundCentre3_Impl(float* out)
{
    out[0] = m_vecCentre.x;
    out[1] = m_vecCentre.y;
    out[2] = m_vecCentre.z;
    return out;
}

// 0x00B59DB0
void* CPortalInst::GetBoundCentre4_Impl(IntVec4* out)
{
    *out = m_vecCentre;
    return out;
}

// 0x00B59DF0
double CPortalInst::GetBoundSphere_Impl(IntVec4* out)
{
    *out = m_vecCentre;
    void** modelTable = &Core::StaticRef<void*>(0x015F73B0);
    const uintptr_t mi = reinterpret_cast<uintptr_t>(modelTable[m_nModelIndex]);
    return *reinterpret_cast<const float*>(mi + 0x1C);
}

// 0x00B59E30
float* CPortalInst::GetWorldBoundRect_Impl(float* outRect)
{
    return ExpandRect2D(outRect, m_vecBoxMin.x, m_vecBoxMin.y, m_vecBoxMax.x, m_vecBoxMax.y);
}

// 0x00B59EE0
void* CPortalInst::GetBoundBox_Impl(IntVec4* outBox)
{
    outBox[0] = m_vecBoxMin;
    outBox[1] = m_vecBoxMax;
    return outBox;
}

// 0x00B59FC0
CPortalInst* CPortalInst::Ctor_Impl(const float* corners, void* interiorA, int32_t portalIdxA)
{
    Core::Hook::CallMethod<void*>(0x00B1B3E0, this);
    m_vftable = reinterpret_cast<void*>(Core::Rebase(VTABLE_CPortalInst));
    m_nFlags2 = (m_nFlags2 & 0xFFFFFDFFu) | 0x1C0u;
    m_nFlags  = (m_nFlags & 0xFFFFFFFEu) | 0x20u;
    m_bUnkB0  = 0;
    m_bUnkB1  = 0;

    const float hx = (corners[0] - corners[8]) * 0.5f;
    const float hy = (corners[1] - corners[9]) * 0.5f;
    const float hz = (corners[2] - corners[10]) * 0.5f;

    m_vecCentre.x  = corners[0] - hx;
    m_vecCentre.y  = corners[1] - hy;
    m_vecCentre.z  = corners[2] - hz;
    m_fBoundRadius = std::sqrt(hz * hz + hy * hy + hx * hx);

    if (m_pMatrix)
    {
        m_pMatrix->pos = m_vecCentre;
    }
    else
    {
        m_vecPos.x = m_vecCentre.x;
        m_vecPos.y = m_vecCentre.y;
        m_vecPos.z = m_vecCentre.z;
    }

    const float r = m_fBoundRadius;
    const float minX = m_vecCentre.x - r, maxX = m_vecCentre.x + r;
    const float minY = m_vecCentre.y - r, maxY = m_vecCentre.y + r;
    const float minZ = m_vecCentre.z - r, maxZ = m_vecCentre.z + r;

    m_vecBoxMin = { FLT_MAX, FLT_MAX, FLT_MAX, 0.0f };
    m_vecBoxMax = { -FLT_MAX, -FLT_MAX, -FLT_MAX, 0.0f };

    auto expandPt = [&](float px, float py, float pz) {
        if (px <= m_vecBoxMin.x) m_vecBoxMin.x = px;
        if (py <= m_vecBoxMin.y) m_vecBoxMin.y = py;
        if (pz <= m_vecBoxMin.z) m_vecBoxMin.z = pz;
        if (px >= m_vecBoxMax.x) m_vecBoxMax.x = px;
        if (py >= m_vecBoxMax.y) m_vecBoxMax.y = py;
        if (pz >= m_vecBoxMax.z) m_vecBoxMax.z = pz;
    };
    expandPt(minX, minY, minZ);
    expandPt(maxX, maxY, maxZ);

    m_nPortalIdxA = portalIdxA;
    m_bUnkB1      = 0;
    m_nUnk70      = 0;
    m_fUnk74      = 0.0f;
    m_pInteriorA  = interiorA;
    m_pInteriorB  = nullptr;
    m_nPortalIdxB = -1;
    m_fUnkC4      = 0.0f;
    return this;
}

// 0x00B59B00
void CPortalInst::Dtor_Impl()
{
    m_vftable = reinterpret_cast<void*>(Core::Rebase(VTABLE_CPortalInst));
    if (m_pInteriorA)
        Core::Hook::CallMethod<void>(0x00A3D840, m_pInteriorA, this);
    Core::Hook::CallMethod<void>(0x00B1B410, this);
}

// 0x00B5A2F0
CPortalInst* CPortalInst::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Dtor_Impl();
    if ((flags & 1) != 0)
        Core::Hook::CallMethod<void>(0x00C79660, Core::StaticRef<void*>(0x016C3364), this);
    return this;
}

// ============================================================================
// Hook Installation
// ============================================================================

void InteriorPortal::InstallHooks()
{
    // Shared CEntity / CBuilding virtuals
    Core::Hook::Install(0x00447970, &EntityReturnFalse3_Hook);
    // < 5B yaprak fonksiyonlar (0x004D7030, 0x005FDCD0, 0x00C28820, 0x00C4E580, 0x00CFAEE0) detour ile ezilmez.
    Core::Hook::Install(0x0089BBF0, &Entity_SetVisibleFlag_Hook);
    Core::Hook::Install(0x0089BC10, &Entity_SetHeading_Hook);
    Core::Hook::Install(0x0089E930, &Entity_SetPositionRaw_Hook);
    Core::Hook::Install(0x008B8FE0, &Entity_GetPositionCopy_Hook);
    Core::Hook::Install(0x009E69E0, &CEntity_SetModelByName_Hook);
    Core::Hook::Install(0x009E6A10, &CEntity_PreRender_Hook);
    Core::Hook::Install(0x009E6A40, &CEntity_UpdatePhysics_Hook);
    Core::Hook::Install(0x009E6A80, &CEntity_DeleteDrawHandler_Hook);
    Core::Hook::Install(0x009E6D80, &CEntity_UpdateTransform_Hook);
    Core::Hook::Install(0x009E7C20, &CEntity_SetModelIndex_Hook);
    Core::Hook::Install(0x009E7CF0, &CEntity_CreateDrawHandler_Hook);
    Core::Hook::Install(0x009E8680, &CEntity_AddToInterior_Hook);
    Core::Hook::Install(0x009E86C0, &CEntity_RemoveFromInterior_Hook);
    Core::Hook::Install(0x009E9BA0, &CEntity_UpdateRenderAlpha_Hook);
    Core::Hook::Install(0x009E9E10, &CEntity_AddToGrid_Hook);
    Core::Hook::Install(0x009EA540, &CEntity_Render_Hook);
    Core::Hook::Install(0x009EA680, &CEntity_RemoveFromGrid_Hook);
    Core::Hook::Install(0x009EAF60, &CEntity_SetMatrix_Hook);
    Core::Hook::Install(0x00B59B30, &Thunk_RemoveFromGrid_Hook);
    Core::Hook::Install(0x00C79550, &Thunk_UpdateTransform_Hook);

    // CInteriorInst
    Core::Hook::Install(0x00A3C6A0, &CInteriorInst::GetBoundCentre3_Impl);
    Core::Hook::Install(0x00A3C6D0, &CInteriorInst::GetUnkB0Ptr_Impl);
    Core::Hook::Install(0x00A3D2A0, &CInteriorInst::GetBoundCentre4_Impl);
    Core::Hook::Install(0x00A3D2E0, &CInteriorInst::GetBoundSphere_Impl);
    Core::Hook::Install(0x00A3D320, &CInteriorInst::GetWorldBoundRect_Impl);
    Core::Hook::Install(0x00A3D3D0, &CInteriorInst::GetBoundBox_Impl);
    Core::Hook::Install(0x00A41880, &CInteriorInst::Ctor_Impl);
    Core::Hook::Install(0x00A419F0, &CInteriorInst::Dtor_Impl);
    Core::Hook::Install(0x00A424E0, &CInteriorInst::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00C4E5D0, &CInteriorInst::GetBoundRadius_Impl);

    // CPortalInst
    Core::Hook::Install(0x00A0A070, &CPortalInst::GetBoxMinPtr_Impl);
    Core::Hook::Install(0x00CEF7A0, &CPortalInst::GetBoxMaxPtr_Impl);
    Core::Hook::Install(0x00B59B00, &CPortalInst::Dtor_Impl);
    Core::Hook::Install(0x00B59B40, &CPortalInst::GetBoundCentre3_Impl);
    Core::Hook::Install(0x00B59DB0, &CPortalInst::GetBoundCentre4_Impl);
    Core::Hook::Install(0x00B59DF0, &CPortalInst::GetBoundSphere_Impl);
    Core::Hook::Install(0x00B59E30, &CPortalInst::GetWorldBoundRect_Impl);
    Core::Hook::Install(0x00B59EE0, &CPortalInst::GetBoundBox_Impl);
    Core::Hook::Install(0x00B59FC0, &CPortalInst::Ctor_Impl);
    Core::Hook::Install(0x00B5A2F0, &CPortalInst::ScalarDeletingDtor_Impl);

    Core::Log::Info("InteriorPortal: Hooks installed.");
}

} // namespace Game
