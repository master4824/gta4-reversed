#include "StdInc.h"
#include "Game/Effect2d.h"
#include "Game/ModelInfo.h"
#include "Core/Hook.h"
#include "Core/Log.h"

namespace
{

constexpr uintptr_t kVTable_C2dEffect         = 0x00D745B4;
constexpr uintptr_t kVTable_CLightAttr        = 0x00DAECA4;
constexpr uintptr_t kVTable_CParticleAttr     = 0x00D74634;
constexpr uintptr_t kVTable_CEscalatorAttr    = 0x00D7CDC4;
constexpr uintptr_t kVTable_CProcObjAttr      = 0x00D7CE44;
constexpr uintptr_t kVTable_CWorldPointAttr   = 0x00D7D244;
constexpr uintptr_t kVTable_CLadderInfo       = 0x00D7CEC4;
constexpr uintptr_t kVTable_CAudioAttr        = 0x00D7D1C4;
constexpr uintptr_t kVTable_CSpawnPoint       = 0x00D7CF44;
constexpr uintptr_t kVTable_CLightShaftAttr   = 0x00D7CFC4;
constexpr uintptr_t kVTable_CSwayableAttr     = 0x00D7D0C4;
constexpr uintptr_t kVTable_CWalkDontWalkAttr = 0x00D7D2C4;

constexpr uintptr_t kAddr_OperatorDelete      = 0x005B1C10;
constexpr uintptr_t kAddr_MaterialManager     = 0x018A87B8;
constexpr uintptr_t kAddr_ParticleSys         = 0x0170F670;
constexpr uintptr_t kAddr_SpawnParticleAttr   = 0x00C85E50;

inline void SetVTable(void* obj, uintptr_t gameVTableAddr)
{
    *reinterpret_cast<uintptr_t*>(obj) = Core::Rebase(gameVTableAddr);
}

template <typename T>
T* ConstructWithVTable(T* self, uintptr_t vtableAddr)
{
    SetVTable(self, vtableAddr);
    return self;
}

template <size_t Stride>
void* ScalarDeletingDestructorHelper(void* self, uint8 flags)
{
    auto* base = static_cast<uint8*>(self);
    const uintptr_t baseVtbl = Core::Rebase(kVTable_C2dEffect);

    if ((flags & 2u) != 0)
    {
        const int32 count = *reinterpret_cast<int32*>(base - 4);
        uint8* elem = base + static_cast<size_t>(count) * Stride;
        for (int32 i = count - 1; i >= 0; --i)
        {
            elem -= Stride;
            *reinterpret_cast<uintptr_t*>(elem) = baseVtbl;
        }
        if ((flags & 1u) != 0)
        {
            Core::Hook::Call<void>(kAddr_OperatorDelete, base - 4);
        }
        return base - 4;
    }

    *reinterpret_cast<uintptr_t*>(base) = baseVtbl;
    if ((flags & 1u) != 0)
    {
        Core::Hook::Call<void>(kAddr_OperatorDelete, base);
    }
    return base;
}

// ----------------------------------------------------------------------------
// LTCG-Safe Naked Thunks for Leaf Constructors (preserve ECX and EDX)
// ----------------------------------------------------------------------------

#define DEFINE_CTOR_THUNK(ClassName, DispatchName) \
    ClassName* __fastcall DispatchName(ClassName* self) { return self->Constructor(); } \
    __declspec(naked) void ClassName##_Constructor_Hook() \
    { \
        __asm { push ecx } \
        __asm { push edx } \
        __asm { call DispatchName } \
        __asm { pop edx } \
        __asm { pop ecx } \
        __asm { ret } \
    }

DEFINE_CTOR_THUNK(CEscalatorAttr,    CEscalatorAttr_Ctor_Dispatch)
DEFINE_CTOR_THUNK(CProcObjAttr,      CProcObjAttr_Ctor_Dispatch)
DEFINE_CTOR_THUNK(CLadderInfo,       CLadderInfo_Ctor_Dispatch)
DEFINE_CTOR_THUNK(CSpawnPoint,       CSpawnPoint_Ctor_Dispatch)
DEFINE_CTOR_THUNK(CLightShaftAttr,   CLightShaftAttr_Ctor_Dispatch)
DEFINE_CTOR_THUNK(CSwayableAttr,     CSwayableAttr_Ctor_Dispatch)
DEFINE_CTOR_THUNK(CAudioAttr,        CAudioAttr_Ctor_Dispatch)
DEFINE_CTOR_THUNK(CWorldPointAttr,   CWorldPointAttr_Ctor_Dispatch)
DEFINE_CTOR_THUNK(CWalkDontWalkAttr, CWalkDontWalkAttr_Ctor_Dispatch)
DEFINE_CTOR_THUNK(CLightAttr,        CLightAttr_Ctor_Dispatch)

#undef DEFINE_CTOR_THUNK

CLightAttr* __fastcall CLightAttr_CtorWithArg_Dispatch(CLightAttr* self, void* /*edx*/, int32 arg)
{
    return self->ConstructorWithArg(arg);
}

__declspec(naked) void CLightAttr_ConstructorWithArg_Hook()
{
    __asm {
        push ecx
        push edx
        mov  eax, [esp + 12]
        push eax
        call CLightAttr_CtorWithArg_Dispatch
        pop  edx
        pop  ecx
        ret  4
    }
}

} // namespace

// ============================================================================
// C2dEffect
// ============================================================================

C2dEffect::~C2dEffect() = default;

uint8 C2dEffect::GetType() const
{
    return Core::Hook::CallMethod<uint8>(0x00401210, const_cast<C2dEffect*>(this));
}

CLightAttr* C2dEffect::GetLight()                     { return nullptr; }
const CLightAttr* C2dEffect::GetLightConst() const    { return nullptr; }
CLightShaftAttr* C2dEffect::GetLightShaft()           { return nullptr; }
const CLightShaftAttr* C2dEffect::GetLightShaftConst() const { return nullptr; }
CParticleAttr* C2dEffect::GetParticle()               { return nullptr; }
const CParticleAttr* C2dEffect::GetParticleConst() const { return nullptr; }
void* C2dEffect::VFunc08()                            { return nullptr; }
const void* C2dEffect::VFunc09() const                { return nullptr; }
CEscalatorAttr* C2dEffect::GetEscalator()             { return nullptr; }
const CEscalatorAttr* C2dEffect::GetEscalatorConst() const { return nullptr; }
CProcObjAttr* C2dEffect::GetProcObj()                 { return nullptr; }
const CProcObjAttr* C2dEffect::GetProcObjConst() const { return nullptr; }
CWorldPointAttr* C2dEffect::GetWorldPoint()           { return nullptr; }

// 0x0092C610
C2dEffect* C2dEffect::ScalarDeletingDestructor(uint8 flags)
{
    SetVTable(this, kVTable_C2dEffect);
    if ((flags & 1u) != 0)
    {
        Core::Hook::Call<void>(kAddr_OperatorDelete, this);
    }
    return this;
}

// 0x0098A620
C2dEffect* C2dEffect::ScalarDeletingDestructor_0x10(uint8 flags)
{
    return static_cast<C2dEffect*>(ScalarDeletingDestructorHelper<0x10>(this, flags));
}

// 0x0098A5B0
C2dEffect* C2dEffect::ScalarDeletingDestructor_0xA8(uint8 flags)
{
    return static_cast<C2dEffect*>(ScalarDeletingDestructorHelper<0xA8>(this, flags));
}

// 0x0092C870
void __stdcall C2dEffect::ProcessBulletImpactEffect(void* pImpactData)
{
    struct MaterialEffectEntry
    {
        uint32      matMgrOffset;
        const char* effectName;
    };

    static constexpr MaterialEffectEntry kMaterialEffects[] = {
        { 0x8Cu, "SHT_GAS_PIPE_FLAME"    },
        { 0x90u, "SHT_WATER_PIPE"        },
        { 0x94u, "SHT_STEAM_PIPE"        },
        { 0x98u, "SHT_OIL_BARREL_GLUG"   },
        { 0x9Cu, "SHT_WATER_BARREL_GLUG" },
        { 0xA0u, "SHT_WATER_PIPE"        },
        { 0xA4u, "SHT_ELECTRICAL"        },
    };

    const auto* impactBytes = static_cast<const uint8*>(pImpactData);
    const uint32 materialId = impactBytes[0x40];
    const auto* matMgr = Core::StaticRef<const uint8*>(kAddr_MaterialManager);

    const char* matchedEffect = nullptr;
    for (const auto& entry : kMaterialEffects)
    {
        if (materialId == *reinterpret_cast<const uint32*>(matMgr + entry.matMgrOffset))
        {
            matchedEffect = entry.effectName;
            break;
        }
    }

    if (!matchedEffect)
        return;

    CParticleAttr attr{};
    SetVTable(&attr, kVTable_CParticleAttr);
    attr.m_vPos = CVector(0.0f, 0.0f, 0.0f);
    attr.m_qRot[0] = 0.0f;
    attr.m_qRot[1] = 0.0f;
    attr.m_qRot[2] = 0.0f;
    attr.m_qRot[3] = 1.0f;
    attr.m_nEffectHash = CModelInfo::HashString(matchedEffect, 0);
    attr.m_nTriggerType = 2;
    attr.m_nBoneTag = 0;
    attr.m_fScale = 1.0f;
    attr.m_nProbability = 10;
    attr.m_bIgnoreDamageModel = 0;
    attr.m_nRed = 0xFF;
    attr.m_nGreen = 0xFF;
    attr.m_nBlue = 0xFF;
    attr.m_nFlags = 0;
    attr.m_nUnk39 = 0;

    void* entity = *reinterpret_cast<void* const*>(impactBytes + 0x00);
    const void* pos = impactBytes + 0x10;
    const void* dir = impactBytes + 0x20;

    Core::Hook::CallMethod<void>(
        kAddr_SpawnParticleAttr,
        &Core::StaticRef<uint8>(kAddr_ParticleSys),
        entity,
        &attr,
        pos,
        dir,
        0);
}

// ============================================================================
// CLightAttr
// ============================================================================

CLightAttr::~CLightAttr() = default;
uint8 CLightAttr::GetType() const                   { return EFFECT_LIGHT; }
CLightAttr* CLightAttr::GetLight()                  { return this; }
const CLightAttr* CLightAttr::GetLightConst() const { return this; }

CLightAttr* CLightAttr::Constructor()                   { return ConstructWithVTable(this, kVTable_CLightAttr); }
CLightAttr* CLightAttr::ConstructorWithArg(int32)       { return ConstructWithVTable(this, kVTable_CLightAttr); }
CLightAttr* CLightAttr::ScalarDeletingDestructor(uint8 flags)
{
    return static_cast<CLightAttr*>(ScalarDeletingDestructorHelper<sizeof(CLightAttr)>(this, flags));
}

// ============================================================================
// CParticleAttr
// ============================================================================

CParticleAttr::~CParticleAttr() = default;
uint8 CParticleAttr::GetType() const                      { return EFFECT_PARTICLE; }
CParticleAttr* CParticleAttr::GetParticle()               { return this; }
const CParticleAttr* CParticleAttr::GetParticleConst() const { return this; }

CParticleAttr* CParticleAttr::ScalarDeletingDestructor(uint8 flags)
{
    return static_cast<CParticleAttr*>(ScalarDeletingDestructorHelper<sizeof(CParticleAttr)>(this, flags));
}

// ============================================================================
// CEscalatorAttr
// ============================================================================

CEscalatorAttr::~CEscalatorAttr() = default;
uint8 CEscalatorAttr::GetType() const                       { return EFFECT_ESCALATOR; }
CEscalatorAttr* CEscalatorAttr::GetEscalator()              { return this; }
const CEscalatorAttr* CEscalatorAttr::GetEscalatorConst() const { return this; }

CEscalatorAttr* CEscalatorAttr::Constructor() { return ConstructWithVTable(this, kVTable_CEscalatorAttr); }
CEscalatorAttr* CEscalatorAttr::ScalarDeletingDestructor(uint8 flags)
{
    return static_cast<CEscalatorAttr*>(ScalarDeletingDestructorHelper<sizeof(CEscalatorAttr)>(this, flags));
}

// ============================================================================
// CProcObjAttr
// ============================================================================

CProcObjAttr::~CProcObjAttr() = default;
uint8 CProcObjAttr::GetType() const                     { return EFFECT_PROC_OBJ; }
CProcObjAttr* CProcObjAttr::GetProcObj()                { return this; }
const CProcObjAttr* CProcObjAttr::GetProcObjConst() const { return this; }

CProcObjAttr* CProcObjAttr::Constructor() { return ConstructWithVTable(this, kVTable_CProcObjAttr); }
CProcObjAttr* CProcObjAttr::ScalarDeletingDestructor(uint8 flags)
{
    return static_cast<CProcObjAttr*>(ScalarDeletingDestructorHelper<sizeof(CProcObjAttr)>(this, flags));
}

// ============================================================================
// CWorldPointAttr
// ============================================================================

CWorldPointAttr::~CWorldPointAttr() = default;
uint8 CWorldPointAttr::GetType() const          { return EFFECT_WORLD_POINT; }
CWorldPointAttr* CWorldPointAttr::GetWorldPoint() { return this; }

CWorldPointAttr* CWorldPointAttr::Constructor() { return ConstructWithVTable(this, kVTable_CWorldPointAttr); }
CWorldPointAttr* CWorldPointAttr::ScalarDeletingDestructor(uint8 flags)
{
    return static_cast<CWorldPointAttr*>(ScalarDeletingDestructorHelper<sizeof(CWorldPointAttr)>(this, flags));
}

// ============================================================================
// CLadderInfo
// ============================================================================

CLadderInfo::~CLadderInfo() = default;
uint8 CLadderInfo::GetType() const { return EFFECT_LADDER; }

CLadderInfo* CLadderInfo::Constructor() { return ConstructWithVTable(this, kVTable_CLadderInfo); }
CLadderInfo* CLadderInfo::ScalarDeletingDestructor(uint8 flags)
{
    return static_cast<CLadderInfo*>(ScalarDeletingDestructorHelper<sizeof(CLadderInfo)>(this, flags));
}

// ============================================================================
// CAudioAttr
// ============================================================================

CAudioAttr::~CAudioAttr() = default;
uint8 CAudioAttr::GetType() const { return EFFECT_AUDIO; }

CAudioAttr* CAudioAttr::Constructor() { return ConstructWithVTable(this, kVTable_CAudioAttr); }
CAudioAttr* CAudioAttr::ScalarDeletingDestructor(uint8 flags)
{
    return static_cast<CAudioAttr*>(ScalarDeletingDestructorHelper<sizeof(CAudioAttr)>(this, flags));
}

// ============================================================================
// CSpawnPoint
// ============================================================================

CSpawnPoint::~CSpawnPoint() = default;
uint8 CSpawnPoint::GetType() const { return EFFECT_SPAWN_POINT; }

CSpawnPoint* CSpawnPoint::Constructor() { return ConstructWithVTable(this, kVTable_CSpawnPoint); }
CSpawnPoint* CSpawnPoint::ScalarDeletingDestructor(uint8 flags)
{
    return static_cast<CSpawnPoint*>(ScalarDeletingDestructorHelper<sizeof(CSpawnPoint)>(this, flags));
}

// ============================================================================
// CLightShaftAttr
// ============================================================================

CLightShaftAttr::~CLightShaftAttr() = default;
uint8 CLightShaftAttr::GetType() const                        { return EFFECT_LIGHT_SHAFT; }
CLightShaftAttr* CLightShaftAttr::GetLightShaft()             { return this; }
const CLightShaftAttr* CLightShaftAttr::GetLightShaftConst() const { return this; }

CLightShaftAttr* CLightShaftAttr::Constructor() { return ConstructWithVTable(this, kVTable_CLightShaftAttr); }
CLightShaftAttr* CLightShaftAttr::ScalarDeletingDestructor(uint8 flags)
{
    return static_cast<CLightShaftAttr*>(ScalarDeletingDestructorHelper<sizeof(CLightShaftAttr)>(this, flags));
}

// ============================================================================
// CSwayableAttr
// ============================================================================

CSwayableAttr::~CSwayableAttr() = default;
uint8 CSwayableAttr::GetType() const { return EFFECT_SWAYABLE; }

CSwayableAttr* CSwayableAttr::Constructor() { return ConstructWithVTable(this, kVTable_CSwayableAttr); }
CSwayableAttr* CSwayableAttr::ScalarDeletingDestructor(uint8 flags)
{
    return static_cast<CSwayableAttr*>(ScalarDeletingDestructorHelper<sizeof(CSwayableAttr)>(this, flags));
}

// ============================================================================
// CWalkDontWalkAttr
// ============================================================================

CWalkDontWalkAttr::~CWalkDontWalkAttr() = default;
uint8 CWalkDontWalkAttr::GetType() const { return EFFECT_WALK_DONT_WALK; }

CWalkDontWalkAttr* CWalkDontWalkAttr::Constructor() { return ConstructWithVTable(this, kVTable_CWalkDontWalkAttr); }
CWalkDontWalkAttr* CWalkDontWalkAttr::ScalarDeletingDestructor(uint8 flags)
{
    return static_cast<CWalkDontWalkAttr*>(ScalarDeletingDestructorHelper<sizeof(CWalkDontWalkAttr)>(this, flags));
}

// ============================================================================
// Hook Registration
// ============================================================================

void C2dEffect::InjectHooks()
{
    // --- C2dEffect ---
    Core::Hook::Install(0x0092C610, &C2dEffect::ScalarDeletingDestructor);
    Core::Hook::Install(0x0092C870, &C2dEffect::ProcessBulletImpactEffect);
    Core::Hook::Install(0x0098A5B0, &C2dEffect::ScalarDeletingDestructor_0xA8);
    Core::Hook::Install(0x0098A620, &C2dEffect::ScalarDeletingDestructor_0x10);

    // --- Constructors ---
    Core::Hook::Install(0x00988A40, &CEscalatorAttr_Constructor_Hook);
    Core::Hook::Install(0x00988A60, &CProcObjAttr_Constructor_Hook);
    Core::Hook::Install(0x00988A80, &CLadderInfo_Constructor_Hook);
    Core::Hook::Install(0x00988AA0, &CSpawnPoint_Constructor_Hook);
    Core::Hook::Install(0x00988AD0, &CLightShaftAttr_Constructor_Hook);
    Core::Hook::Install(0x00988B10, &CSwayableAttr_Constructor_Hook);
    Core::Hook::Install(0x00988B50, &CAudioAttr_Constructor_Hook);
    Core::Hook::Install(0x00988B70, &CWorldPointAttr_Constructor_Hook);
    Core::Hook::Install(0x00988E10, &CWalkDontWalkAttr_Constructor_Hook);
    Core::Hook::Install(0x00BBDDF0, &CLightAttr_Constructor_Hook);
    Core::Hook::Install(0x00BBDE00, &CLightAttr_ConstructorWithArg_Hook);

    // --- ScalarDeletingDestructors ---
    Core::Hook::Install(0x00988B90, &CWalkDontWalkAttr::ScalarDeletingDestructor);
    Core::Hook::Install(0x0098A360, &CLightAttr::ScalarDeletingDestructor);
    Core::Hook::Install(0x0098A3C0, &CParticleAttr::ScalarDeletingDestructor);
    Core::Hook::Install(0x0098A480, &CEscalatorAttr::ScalarDeletingDestructor);
    Core::Hook::Install(0x0098A4F0, &CSpawnPoint::ScalarDeletingDestructor);
    Core::Hook::Install(0x0098A550, &CLightShaftAttr::ScalarDeletingDestructor);
    Core::Hook::Install(0x0098A680, &CAudioAttr::ScalarDeletingDestructor);
    Core::Hook::Install(0x0098A6E0, &CWorldPointAttr::ScalarDeletingDestructor);

    Core::Log::Info("[Effect2d] C2dEffect and attr subclass hooks installed.");
}
