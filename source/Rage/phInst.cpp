#include "StdInc.h"
#include "Rage/phInst.h"
#include "Core/Hook.h"
#include "Core/Log.h"
#include "Core/LtcgThunk.h"

#include <cfloat>
#include <cstdint>
#include <intrin.h>

namespace
{
    template <typename T>
    [[nodiscard]] inline T& FieldAt(void* base, std::uintptr_t offset) noexcept
    {
        return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
    }

    template <typename T>
    [[nodiscard]] inline const T& FieldAt(const void* base, std::uintptr_t offset) noexcept
    {
        return *reinterpret_cast<const T*>(static_cast<const uint8*>(base) + offset);
    }

    inline void PatchVtableSlot(uintptr_t vtableIdaAddr, size_t slotIdx, void* fn)
    {
        void** vtbl = reinterpret_cast<void**>(Core::Rebase(vtableIdaAddr));
        DWORD oldProtect = 0;
        if (VirtualProtect(&vtbl[slotIdx], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldProtect))
        {
            vtbl[slotIdx] = fn;
            DWORD dummy = 0;
            VirtualProtect(&vtbl[slotIdx], sizeof(void*), oldProtect, &dummy);
        }
    }
}

// -----------------------------------------------------------------------------
// LTCG Full Thunks — rage::phInst
// -----------------------------------------------------------------------------
DEFINE_LTCG_FULL_THUNK(phInst_Ctor,                   0, INT);
DEFINE_LTCG_FULL_THUNK(phInst_Dtor,                   0, VOID);
DEFINE_LTCG_FULL_THUNK(phInst_DeletingDtor,           1, INT);
DEFINE_LTCG_FULL_THUNK(phInst_GetClassType,           0, INT);
DEFINE_LTCG_FULL_THUNK(phInst_ResourceFixup,          1, INT);
DEFINE_LTCG_FULL_THUNK(phInst_GetMatrixVirtual,       0, INT);
DEFINE_LTCG_FULL_THUNK(phInst_GetVelocity,            1, INT);
DEFINE_LTCG_FULL_THUNK(phInst_GetVelocityAtPoint,     3, VOID);
DEFINE_LTCG_FULL_THUNK(phInst_ReturnFalse,            0, BOOL);
DEFINE_LTCG_FULL_THUNK(phInst_GetBreakStrength,       1, FLOAT);
DEFINE_LTCG_FULL_THUNK(phInst_ApplyImpulseCenter,     2, INT);
DEFINE_LTCG_FULL_THUNK(phInst_ApplyImpulseElem,       5, INT);
DEFINE_LTCG_FULL_THUNK(phInst_ApplyForce,             4, INT);
DEFINE_LTCG_FULL_THUNK(phInst_ApplyImpulse,           4, INT);
DEFINE_LTCG_FULL_THUNK(phInst_ReturnMinusOne,         0, INT);
DEFINE_LTCG_FULL_THUNK(phInst_ShouldFindImpactsBase,  1, BOOL);
DEFINE_LTCG_FULL_THUNK(phInst_PrepareForActivation,   1, INT);
DEFINE_LTCG_FULL_THUNK(phInst_PrepareForDeactivation, 1, BOOL);
DEFINE_LTCG_FULL_THUNK(phInst_GetInvMassMatrix,       6, INT);

// -----------------------------------------------------------------------------
// LTCG Full Thunks — phInstGta
// -----------------------------------------------------------------------------
DEFINE_LTCG_FULL_THUNK(phInstGta_Ctor,                    1, INT);
DEFINE_LTCG_FULL_THUNK(phInstGta_Dtor,                    0, VOID);
DEFINE_LTCG_FULL_THUNK(phInstGta_DeletingDtor,            1, INT);
DEFINE_LTCG_FULL_THUNK(phInstGta_GetClassType,            0, INT);
DEFINE_LTCG_FULL_THUNK(phInstGta_GetVelocityGta,          1, VOID);
DEFINE_LTCG_FULL_THUNK(phInstGta_GetAngVelocityGta,       1, VOID);
DEFINE_LTCG_FULL_THUNK(phInstGta_ShouldFindImpacts,       1, BOOL);
DEFINE_LTCG_FULL_THUNK(phInstGta_PreComputeImpacts,       4, VOID);
DEFINE_LTCG_FULL_THUNK(phInstGta_PrepareForActivationGta, 1, INT);
DEFINE_LTCG_FULL_THUNK(phInstGta_PrepareForDeactGta,      1, BOOL);

namespace rage
{
    void phInst::InjectHooks()
    {
        // Safe (>= 5 bytes, non-ICF) inline LTCG hooks
        INSTALL_LTCG_HOOK(0x6869C0, phInst_Ctor,                   &phInst::Ctor,                   "phInst::Ctor");
        INSTALL_LTCG_HOOK(0x6869E0, phInst_Dtor,                   &phInst::Dtor,                   "phInst::Dtor");
        INSTALL_LTCG_HOOK(0x7318F0, phInst_DeletingDtor,           &phInst::DeletingDtor,           "phInst::DeletingDtor");
        INSTALL_LTCG_HOOK(0x517170, phInst_ResourceFixup,          &phInst::ResourceFixup,          "phInst::ResourceFixup");
        INSTALL_LTCG_HOOK(0x686BE0, phInst_GetVelocity,            &phInst::GetVelocity,            "phInst::GetVelocity");
        INSTALL_LTCG_HOOK(0x686C00, phInst_GetVelocityAtPoint,     &phInst::GetVelocityAtPoint,     "phInst::GetVelocityAtPoint");
        INSTALL_LTCG_HOOK(0x5FDCE0, phInst_GetBreakStrength,       &phInst::GetBreakStrength,       "phInst::GetBreakStrength");
        INSTALL_LTCG_HOOK(0x686B20, phInst_ApplyImpulseCenter,     &phInst::ApplyImpulseCenter,     "phInst::ApplyImpulseCenter");
        INSTALL_LTCG_HOOK(0x686AF0, phInst_ApplyImpulseElem,       &phInst::ApplyImpulseElem,       "phInst::ApplyImpulseElem");
        INSTALL_LTCG_HOOK(0x686B40, phInst_ApplyForce,             &phInst::ApplyForce,             "phInst::ApplyForce");
        INSTALL_LTCG_HOOK(0x686B70, phInst_ApplyImpulse,           &phInst::ApplyImpulse,           "phInst::ApplyImpulse");
        INSTALL_LTCG_HOOK(0x5FDCF0, phInst_PrepareForActivation,   &phInst::PrepareForActivation,   "phInst::PrepareForActivation");
        INSTALL_LTCG_HOOK(0x5FDD00, phInst_PrepareForDeactivation, &phInst::PrepareForDeactivation, "phInst::PrepareForDeactivation");
        INSTALL_LTCG_HOOK(0x686CD0, phInst_GetInvMassMatrix,       &phInst::GetInvMassMatrix,       "phInst::GetInvMassMatrix");

        // 3-4 byte / COMDAT-ICF shared stubs: hook ONLY via phInst vtable (0xEBBAA4)
        INSTALL_LTCG_VTABLE_HOOK(0xEBBAA4, 1,  0x55A850, phInst_GetClassType,          &phInst::GetClassType,          "phInst::GetClassType");
        INSTALL_LTCG_VTABLE_HOOK(0xEBBAA4, 3,  0x5879B0, phInst_GetMatrixVirtual,      &phInst::GetMatrixVirtual,      "phInst::GetMatrixVirtual");
        INSTALL_LTCG_VTABLE_HOOK(0xEBBAA4, 8,  0x5FDCD0, phInst_ReturnFalse,           &phInst::ReturnFalse,           "phInst::ReturnFalse");
        INSTALL_LTCG_VTABLE_HOOK(0xEBBAA4, 9,  0x5FDCD0, phInst_ReturnFalse,           &phInst::ReturnFalse,           "phInst::ReturnFalse");
        INSTALL_LTCG_VTABLE_HOOK(0xEBBAA4, 20, 0x510B90, phInst_ReturnMinusOne,        &phInst::ReturnMinusOne,        "phInst::ReturnMinusOne");
        INSTALL_LTCG_VTABLE_HOOK(0xEBBAA4, 21, 0x784520, phInst_ShouldFindImpactsBase, &phInst::ShouldFindImpactsBase, "phInst::ShouldFindImpactsBase");

        phInstGta::InjectHooks();

        Core::Log::Info("rage::phInst hooks installed (14 inline + 6 vtable)");
    }

    // 0x6869C0 (size 0x1B, retn)
    phInst* __thiscall phInst::Ctor()
    {
        m_vftable     = reinterpret_cast<void**>(Core::Rebase(0xEBBAA4));
        m_pArchetype  = nullptr;
        m_nLevelIndex = 0xFFFFu;
        m_nFlags      = 0;
        m_pUserData   = nullptr;
        return this;
    }

    // 0x6869E0 (size 0x3E, retn)
    void __thiscall phInst::Dtor()
    {
        void* arch = m_pArchetype;
        m_vftable = reinterpret_cast<void**>(Core::Rebase(0xEBBAA4));
        if (arch != nullptr && Core::StaticRef<uint8>(0x18A87F6) != 0)
        {
            uint16& refCount = FieldAt<uint16>(arch, 0x1A);
            if (--refCount == 0)
            {
                void** archVftable = *reinterpret_cast<void***>(arch);
                using DeletingDtorFn = void(__thiscall*)(void*, int32);
                reinterpret_cast<DeletingDtorFn>(archVftable[0])(arch, 1);
            }
        }
        m_pArchetype = nullptr;
        m_vftable = reinterpret_cast<void**>(Core::Rebase(0x00EBB998));
    }

    // 0x7318F0 (size 0x6F, retn 4) — Slot 0
    void* __thiscall phInst::DeletingDtor(uint8 flags)
    {
        auto freeViaTlsAllocator = [](void* ptr) {
            void** tlsArray  = reinterpret_cast<void**>(__readfsdword(0x2C));
            void*  tlsBlock  = tlsArray[0];
            void*  allocator = FieldAt<void*>(tlsBlock, 0x08);
            void** allocVtbl = *reinterpret_cast<void***>(allocator);
            using FreeFn = void(__thiscall*)(void*, void*);
            reinterpret_cast<FreeFn>(allocVtbl[3])(allocator, ptr);
        };

        if ((flags & 2) != 0)
        {
            uint8* allocBase = reinterpret_cast<uint8*>(this) - 0x10;
            const uint32 count = *reinterpret_cast<uint32*>(allocBase);
            Core::Hook::CallStdcall<void>(0x401240, this, 0x50u, count, Core::Rebase(0x6869E0));
            if ((flags & 1) != 0 && allocBase != nullptr)
            {
                freeViaTlsAllocator(allocBase);
            }
            return allocBase;
        }

        Dtor();
        if ((flags & 1) != 0 && this != nullptr)
        {
            freeViaTlsAllocator(this);
        }
        return this;
    }

    // 0x55A850 (size 0x03, retn) — Slot 1
    int32 __thiscall phInst::GetClassType() const
    {
        return 0;
    }

    // 0x517170 (size 0x2B, retn 4) — Slot 2
    int32 __thiscall phInst::ResourceFixup(void* rscMap)
    {
        void* arch = m_pArchetype;
        const int32 idx = Core::Hook::CallMethod<int32>(0x43B510, rscMap, arch);
        if (idx != -1)
        {
            const int32 delta = FieldAt<int32>(rscMap, 0x400 + static_cast<std::uintptr_t>(idx) * 4);
            const auto fixedAddr = reinterpret_cast<std::uintptr_t>(arch) + static_cast<std::uintptr_t>(delta);
            m_pArchetype = reinterpret_cast<phArchetype*>(fixedAddr);
            return static_cast<int32>(fixedAddr);
        }
        return idx;
    }

    // 0x5879B0 (size 0x04, retn) — Slot 3
    CMatrix* __thiscall phInst::GetMatrixVirtual()
    {
        return &m_matTransform;
    }

    // 0x686BE0 (size 0x18, retn 4) — Slots 5 & 6
    Vector3Pad* __thiscall phInst::GetVelocity(Vector3Pad* outVel)
    {
        outVel->z = 0.0f;
        outVel->y = 0.0f;
        outVel->x = 0.0f;
        return outVel;
    }

    // 0x686C00 (size 0xC4, retn 0Ch) — Slot 7
    void __thiscall phInst::GetVelocityAtPoint(const CVector* point, Vector3Pad* outVel, int32 /*componentIndex*/)
    {
        using GetVelFn = void(__thiscall*)(phInst*, Vector3Pad*);
        reinterpret_cast<GetVelFn>(m_vftable[5])(this, outVel);

        Vector3Pad angVel{};
        reinterpret_cast<GetVelFn>(m_vftable[6])(this, &angVel);

        if (angVel.x != 0.0f || angVel.y != 0.0f || angVel.z != 0.0f)
        {
            const float dx = point->x - m_matTransform.pos.x;
            const float dy = point->y - m_matTransform.pos.y;
            const float dz = point->z - m_matTransform.pos.z;

            outVel->x += dz * angVel.y - dy * angVel.z;
            outVel->y += dx * angVel.z - dz * angVel.x;
            outVel->z += dy * angVel.x - dx * angVel.y;
        }
    }

    // 0x5FDCD0 (size 0x03, retn) — Slots 8 & 9
    bool __thiscall phInst::ReturnFalse() const
    {
        return false;
    }

    // 0x5FDCE0 (size 0x09, retn 4) — Slot 10
    float __thiscall phInst::GetBreakStrength(int32 /*componentIndex*/) const
    {
        return FLT_MAX;
    }

    // 0x686B20 (size 0x1F, retn 8) — Slot 11
    int32 __thiscall phInst::ApplyImpulseCenter(const CVector* impulse, float breakScale)
    {
        using Slot12Fn = int32(__thiscall*)(phInst*, const CVector*, const CVector*, int32, int32, float);
        return reinterpret_cast<Slot12Fn>(m_vftable[12])(this, impulse, &m_matTransform.pos, 0, 0, breakScale);
    }

    // 0x686AF0 (size 0x21, retn 14h) — Slot 12
    int32 __thiscall phInst::ApplyImpulseElem(const CVector* impulse, const CVector* pos, int32 component, int32 /*element*/, float breakScale)
    {
        using Slot17Fn = int32(__thiscall*)(phInst*, const CVector*, const CVector*, int32, float);
        return reinterpret_cast<Slot17Fn>(m_vftable[17])(this, impulse, pos, component, breakScale);
    }

    // 0x686B40 (size 0x21, retn 10h) — Slot 13
    int32 __thiscall phInst::ApplyForce(const CVector* force, const CVector* pos, int32 component, float timeStep)
    {
        using Slot18Fn = int32(__thiscall*)(phInst*, const CVector*, const CVector*, int32, float);
        return reinterpret_cast<Slot18Fn>(m_vftable[18])(this, force, pos, component, timeStep);
    }

    // 0x686B70 (size 0x23, retn 10h) — Slot 16
    int32 __thiscall phInst::ApplyImpulse(const CVector* impulse, const CVector* pos, int32 component, float breakScale)
    {
        using Slot12Fn = int32(__thiscall*)(phInst*, const CVector*, const CVector*, int32, int32, float);
        return reinterpret_cast<Slot12Fn>(m_vftable[12])(this, impulse, pos, component, 0, breakScale);
    }

    // 0x510B90 (size 0x04, retn) — Slot 20
    int32 __thiscall phInst::ReturnMinusOne() const
    {
        return -1;
    }

    // 0x784520 (size 0x05, retn 4) — Slot 21
    bool __thiscall phInst::ShouldFindImpactsBase(const phInst* /*otherInst*/) const
    {
        return true;
    }

    // 0x5FDCF0 (size 0x10, retn 4) — Slot 29
    phInst* __thiscall phInst::PrepareForActivation(void** /*colliderToUse*/)
    {
        return (m_nFlags & FLAG_NEVER_ACTIVATE) == 0 ? this : nullptr;
    }

    // 0x5FDD00 (size 0x07, retn 4) — Slot 30
    bool __thiscall phInst::PrepareForDeactivation(bool colliderManagedBySim)
    {
        return colliderManagedBySim;
    }

    // 0x686CD0 (size 0x36, retn 18h) — Slot 31
    Matrix33Pad* __thiscall phInst::GetInvMassMatrix(
        Matrix33Pad* outInvMass,
        const CVector* /*a2*/,
        const CVector* /*a3*/,
        int32 /*a4*/,
        int32 /*a5*/,
        const CVector* /*a6*/)
    {
        outInvMass->a.x = 0.0f; outInvMass->a.y = 0.0f; outInvMass->a.z = 0.0f;
        outInvMass->b.x = 0.0f; outInvMass->b.y = 0.0f; outInvMass->b.z = 0.0f;
        outInvMass->c.x = 0.0f; outInvMass->c.y = 0.0f; outInvMass->c.z = 0.0f;
        return outInvMass;
    }
}

// =============================================================================
// phInstGta
// =============================================================================

void phInstGta::InjectHooks()
{
    INSTALL_LTCG_HOOK(0xC70E60, phInstGta_Ctor,                    &phInstGta::Ctor,                    "phInstGta::Ctor");
    INSTALL_LTCG_HOOK(0xC70EA0, phInstGta_Dtor,                    &phInstGta::Dtor,                    "phInstGta::Dtor");
    INSTALL_LTCG_HOOK(0xC736C0, phInstGta_DeletingDtor,            &phInstGta::DeletingDtor,            "phInstGta::DeletingDtor");
    INSTALL_LTCG_HOOK(0xC719A0, phInstGta_GetVelocityGta,          &phInstGta::GetVelocityGta,          "phInstGta::GetVelocityGta");
    INSTALL_LTCG_HOOK(0xC71A90, phInstGta_GetAngVelocityGta,       &phInstGta::GetAngVelocityGta,       "phInstGta::GetAngVelocityGta");
    INSTALL_LTCG_HOOK(0xC70EB0, phInstGta_ShouldFindImpacts,       &phInstGta::ShouldFindImpacts,       "phInstGta::ShouldFindImpacts");
    INSTALL_LTCG_HOOK(0xC71040, phInstGta_PreComputeImpacts,       &phInstGta::PreComputeImpacts,       "phInstGta::PreComputeImpacts");
    INSTALL_LTCG_HOOK(0xC71110, phInstGta_PrepareForActivationGta, &phInstGta::PrepareForActivationGta, "phInstGta::PrepareForActivationGta");

    // 4-byte (0xC70E90) and ICF (0x919B60, 58 callers) overrides hooked via vtable slot
    INSTALL_LTCG_VTABLE_HOOK(0xDC2354, 1,  0xC70E90, phInstGta_GetClassType,       &phInstGta::GetClassType,             "phInstGta::GetClassType");
    INSTALL_LTCG_VTABLE_HOOK(0xDC2354, 3,  0x5879B0, phInst_GetMatrixVirtual,      &rage::phInst::GetMatrixVirtual,      "phInstGta::GetMatrixVirtual");
    INSTALL_LTCG_VTABLE_HOOK(0xDC2354, 30, 0x919B60, phInstGta_PrepareForDeactGta, &phInstGta::PrepareForDeactivationGta, "phInstGta::PrepareForDeactivationGta");

    Core::Log::Info("phInstGta hooks installed (8 inline + 3 vtable)");
}

// 0xC70E60 (size 0x22, retn 4)
phInstGta* __thiscall phInstGta::Ctor(int32 classType)
{
    rage::phInst::Ctor();
    m_nClassType = classType;
    m_vftable    = reinterpret_cast<void**>(Core::Rebase(0xDC2354));
    m_pUserData  = nullptr;
    return this;
}

// 0xC70EA0 (size 0x0B, retn)
void __thiscall phInstGta::Dtor()
{
    m_vftable = reinterpret_cast<void**>(Core::Rebase(0xDC2354));
    rage::phInst::Dtor();
}

// 0xC736C0 (size 0x21, retn 4) — Slot 0
phInstGta* __thiscall phInstGta::DeletingDtor(uint8 flags)
{
    Dtor();
    if ((flags & 1) != 0)
    {
        void* pool = Core::StaticRef<void*>(0x1706658);
        Core::Hook::CallMethod<void>(0xC79660, pool, this);
    }
    return this;
}

// 0xC70E90 (size 0x04, retn) — Slot 1
int32 __thiscall phInstGta::GetClassType() const
{
    return m_nClassType;
}

// 0xC719A0 (size 0xEA, retn 4) — Slot 5
void __thiscall phInstGta::GetVelocityGta(rage::Vector3Pad* outVel)
{
    outVel->z = 0.0f;
    outVel->y = 0.0f;
    outVel->x = 0.0f;

    void* ent = m_pUserData;
    if (ent == nullptr)
        return;

    const uint32 entityType = (FieldAt<uint32>(ent, 0x28) >> 6) & 0xFu;
    if (entityType == 3u)
        return;

    void* entInst = FieldAt<void*>(ent, 0x38);
    if (entInst != nullptr && entInst != static_cast<void*>(this))
    {
        const uint16 levelIdx = FieldAt<uint16>(entInst, 0x08);
        if (levelIdx != 0xFFFFu)
        {
            void* sim   = Core::StaticRef<void*>(0x1666884);
            void* level = FieldAt<void*>(sim, 0x04);
            if (levelIdx < FieldAt<uint16>(level, 0x26))
            {
                const uint8* stateTable = FieldAt<const uint8*>(level, 0x70);
                if ((stateTable[static_cast<std::uintptr_t>(levelIdx) * 8 + 4] & 3u) == 0u)
                {
                    void* const* colliders = FieldAt<void* const*>(level, 0x80);
                    void* collider = colliders[levelIdx];
                    if (collider != nullptr)
                    {
                        outVel->x = FieldAt<float>(collider, 0x110);
                        outVel->y = FieldAt<float>(collider, 0x114);
                        outVel->z = FieldAt<float>(collider, 0x118);
                        outVel->w = FieldAt<float>(collider, 0x11C);
                    }
                }
            }
            return;
        }
    }

    if (entityType > 1u && entityType < 5u)
    {
        void** entVtbl = *reinterpret_cast<void***>(ent);
        using GetEntVelFn = rage::Vector3Pad*(__thiscall*)(void*, rage::Vector3Pad*);
        rage::Vector3Pad tmp{};
        const rage::Vector3Pad* res = reinterpret_cast<GetEntVelFn>(entVtbl[0xEC / 4])(ent, &tmp);
        outVel->x = res->x;
        outVel->y = res->y;
        outVel->z = res->z;
    }
}

// 0xC71A90 (size 0xD9, retn 4) — Slot 6
void __thiscall phInstGta::GetAngVelocityGta(rage::Vector3Pad* outAngVel)
{
    outAngVel->z = 0.0f;
    outAngVel->y = 0.0f;
    outAngVel->x = 0.0f;

    void* ent = m_pUserData;
    if (ent == nullptr)
        return;

    void* entInst = FieldAt<void*>(ent, 0x38);
    if (entInst != nullptr && entInst != static_cast<void*>(this))
    {
        const uint16 levelIdx = FieldAt<uint16>(entInst, 0x08);
        if (levelIdx != 0xFFFFu)
        {
            void* sim   = Core::StaticRef<void*>(0x1666884);
            void* level = FieldAt<void*>(sim, 0x04);
            if (levelIdx < FieldAt<uint16>(level, 0x26))
            {
                const uint8* stateTable = FieldAt<const uint8*>(level, 0x70);
                if ((stateTable[static_cast<std::uintptr_t>(levelIdx) * 8 + 4] & 3u) == 0u)
                {
                    void* const* colliders = FieldAt<void* const*>(level, 0x80);
                    void* collider = colliders[levelIdx];
                    if (collider != nullptr)
                    {
                        outAngVel->x = FieldAt<float>(collider, 0x120);
                        outAngVel->y = FieldAt<float>(collider, 0x124);
                        outAngVel->z = FieldAt<float>(collider, 0x128);
                        outAngVel->w = FieldAt<float>(collider, 0x12C);
                    }
                }
            }
            return;
        }
    }

    const uint32 entityType = (FieldAt<uint32>(ent, 0x28) >> 6) & 0xFu;
    if (entityType > 1u && entityType < 5u)
    {
        rage::Vector3Pad tmp{};
        const rage::Vector3Pad* res = Core::Hook::CallMethod<rage::Vector3Pad*>(0xA478E0, ent, &tmp);
        outAngVel->x = res->x;
        outAngVel->y = res->y;
        outAngVel->z = res->z;
    }
}

// 0xC70EB0 (size 0x184, retn 4) — Slot 21
bool __thiscall phInstGta::ShouldFindImpacts(const rage::phInst* otherInst)
{
    if ((m_nFlags & FLAG_NO_IMPACTS) != 0)
        return false;

    using GetClassTypeFn = int32(__thiscall*)(const rage::phInst*);
    if (reinterpret_cast<GetClassTypeFn>(m_vftable[1])(this) == 8)
    {
        void* ent = m_pUserData;
        if (ent != nullptr)
        {
            if ((FieldAt<uint8>(ent, 0x26C) & 4u) != 0u ||
                (FieldAt<uint8>(ent, 0x24) & 1u) == 0u ||
                FieldAt<int32>(ent, 0x7C8) > 3 ||
                (otherInst != nullptr && ent == otherInst->m_pUserData))
            {
                return false;
            }
        }
    }

    void* ent = m_pUserData;
    if (ent != nullptr)
    {
        const uint32 entityType = (FieldAt<uint32>(ent, 0x28) >> 6) & 0xFu;
        if (entityType > 1u && entityType < 5u)
        {
            if ((FieldAt<uint8>(ent, 0x24) & 1u) == 0u)
                return false;

            void* attachEnt = FieldAt<void*>(ent, 0x1BC);
            if (attachEnt != nullptr && FieldAt<const rage::phInst*>(attachEnt, 0x38) == otherInst)
            {
                const uint16 attachFlags = FieldAt<uint16>(ent, 0x1E2);
                const uint16 mode = attachFlags & 0xFu;
                if ((mode != 3u && mode != 7u) || (attachFlags & 0x80u) == 0u)
                    return false;
            }

            void* otherEnt = Core::Hook::Call<void*>(0xA72220, otherInst);
            if (otherEnt != nullptr && (FieldAt<uint32>(otherEnt, 0x28) & 0x3C0u) == 0xC0u)
            {
                void* otherLink = FieldAt<void*>(otherEnt, 0x2DC);
                if (otherLink != nullptr && FieldAt<const rage::phInst*>(otherLink, 0x38) == this)
                    return false;
            }

            if (FieldAt<void*>(ent, 0x1F8) != nullptr)
            {
                if (Core::Hook::CallMethod<bool>(0xA49860, ent, otherInst, 0))
                    return false;
            }
        }
    }

    if ((m_nFlags & FLAG_COLLISION_FILTER) == 0)
        return true;

    if (otherInst == nullptr)
        return true;

    const uint16 otherLevelIdx = otherInst->m_nLevelIndex;
    if (otherLevelIdx == 0xFFFFu)
        return true;

    if ((otherInst->m_nFlags & FLAG_COLLISION_FILTER) != 0)
        return false;

    void* level = Core::StaticRef<void*>(0x1666880);
    const uint8* stateTable = FieldAt<const uint8*>(level, 0x70);
    if ((FieldAt<uint32>(stateTable, static_cast<std::uintptr_t>(otherLevelIdx) * 8 + 4) & 3u) == 2u)
        return false;

    if ((FieldAt<uint8>(otherInst->m_pUserData, 0x24) & 0x1Cu) != 0u)
        return false;

    if (reinterpret_cast<GetClassTypeFn>(otherInst->m_vftable[1])(otherInst) < 13)
        return true;

    void* fragData = Core::Hook::CallMethod<void*>(0x51DDD0, const_cast<rage::phInst*>(otherInst));
    if (!(FieldAt<float>(fragData, 0x200) > 0.0f))
        return true;

    return Core::Hook::CallMethod<bool>(0x517A60, const_cast<rage::phInst*>(otherInst), 0);
}

// 0xC71040 (size 0xC1, retn 10h) — Slot 24
void __thiscall phInstGta::PreComputeImpacts(rage::phContactIterator impacts)
{
    void* ent = m_pUserData;
    if (ent == nullptr)
        return;

    const uint32 entityType = (FieldAt<uint32>(ent, 0x28) >> 6) & 0xFu;
    if (entityType <= 1u || entityType >= 5u)
        return;

    if (FieldAt<void*>(ent, 0x1F8) != nullptr && (FieldAt<uint8>(ent, 0x1F4) & 0x40u) != 0u)
    {
        for (; impacts.m_nCurIdx < impacts.m_nEndIdx; ++impacts.m_nCurIdx)
        {
            void* impact   = impacts.m_ppImpacts[impacts.m_nCurIdx];
            void* manifold = FieldAt<void*>(impact, 0xA0);
            void* instA    = FieldAt<void*>(manifold, 0x34);
            void* other    = (impacts.m_pInst == instA) ? FieldAt<void*>(manifold, 0x38) : instA;

            if (Core::Hook::CallMethod<bool>(0xA49860, ent, other, 1))
            {
                FieldAt<uint8>(impact, 0xA5) &= ~1u;
            }
        }
    }

    if ((FieldAt<uint32>(ent, 0x28) & 0x3C0u) == 0xC0u)
    {
        Core::Hook::CallMethod<void>(0x8A2050, ent, impacts);
    }
}

// 0xC71110 (size 0xDE, retn 4) — Slot 29
rage::phInst* __thiscall phInstGta::PrepareForActivationGta(void** colliderToUse)
{
    void* ent = Core::Hook::Call<void*>(0xA72220, this);
    if (ent != nullptr)
    {
        if ((FieldAt<uint8>(ent, 0x24) & 0x1Cu) != 0u || (FieldAt<uint8>(ent, 0x24) & 1u) == 0u)
            return nullptr;
    }

    if ((m_nFlags & FLAG_NEVER_ACTIVATE) != 0)
        return nullptr;

    if (ent != nullptr)
    {
        void** entVtbl = *reinterpret_cast<void***>(ent);
        using GetColliderFn  = void*(__thiscall*)(void*);
        using GetClassTypeFn = int32(__thiscall*)(phInstGta*);
        using GetMatrixFn    = const CMatrix*(__thiscall*)(phInstGta*);

        if (reinterpret_cast<GetColliderFn>(entVtbl[0xA4 / 4])(ent) != nullptr &&
            reinterpret_cast<GetClassTypeFn>(m_vftable[1])(this) != 12)
        {
            void* collider = reinterpret_cast<GetColliderFn>(entVtbl[0xA4 / 4])(ent);
            *colliderToUse = collider;

            Core::Hook::CallMethod<void>(0x69C760, collider, this);

            const CMatrix* mat = reinterpret_cast<GetMatrixFn>(m_vftable[3])(this);
            Core::Hook::CallMethod<void>(0x5D35A0, *colliderToUse, mat);
        }
    }

    if ((m_nFlags & FLAG_NEVER_ACTIVATE) != 0)
        return nullptr;

    void* ent2 = Core::Hook::Call<void*>(0xA72220, this);
    if (ent2 != nullptr)
    {
        const uint32 entityType = (FieldAt<uint32>(ent2, 0x28) >> 6) & 0xFu;
        if (entityType > 1u && entityType < 5u && FieldAt<void*>(ent2, 0x74) == nullptr)
        {
            Core::Hook::CallMethod<void>(0x9E1B20, ent2);
        }

        if ((FieldAt<uint32>(ent2, 0x28) & 0x3C0u) == 0x100u)
        {
            FieldAt<uint32>(ent2, 0x210) |= 0x40u;
            Core::Hook::CallMethod<void>(0x8E4600, ent2, ent2);
        }
    }

    return this;
}

// 0x919B60 (size 0x05, retn 4) — Slot 30
bool __thiscall phInstGta::PrepareForDeactivationGta(bool /*managedBySim*/)
{
    return true;
}
