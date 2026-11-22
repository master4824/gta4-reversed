#include "StdInc.h"
#include "Rage/phCollider.h"
#include "Core/Hook.h"
#include "Core/LtcgThunk.h"
#include "Core/Log.h"
#include "Core/DiffTest.h"
#include <cmath>
#include <intrin.h>
#include <bit>
#include <cstring>

namespace
{
    void RageFree(void* ptr)
    {
        auto* tlsArray = reinterpret_cast<uintptr_t*>(__readfsdword(0x2C));
        auto* tlsBlock = reinterpret_cast<void**>(tlsArray[0]);
        void* allocator = tlsBlock[2];
        void** vtable = *reinterpret_cast<void***>(allocator);
        using FreeFn = void(__thiscall*)(void*, void*);
        reinterpret_cast<FreeFn>(vtable[3])(allocator, ptr);
    }

    // 0x5D35A0
    const float* CopyInstanceMatrices(void* collider, const float* mat)
    {
        auto* f = static_cast<float*>(collider);
        for (int32 base = 8; base <= 24; base += 16)
        {
            f[base + 0]  = mat[0];  f[base + 1]  = mat[1];  f[base + 2]  = mat[2];
            f[base + 4]  = mat[4];  f[base + 5]  = mat[5];  f[base + 6]  = mat[6];
            f[base + 8]  = mat[8];  f[base + 9]  = mat[9];  f[base + 10] = mat[10];
            f[base + 12] = mat[12]; f[base + 13] = mat[13]; f[base + 14] = mat[14];
        }
        return mat;
    }

    void SetIdentity3x4(float* dst)
    {
        dst[0] = 1.0f; dst[1] = 0.0f; dst[2] = 0.0f;
        dst[4] = 0.0f; dst[5] = 1.0f; dst[6] = 0.0f;
        dst[8] = 0.0f; dst[9] = 0.0f; dst[10] = 1.0f;
        dst[12] = 0.0f; dst[13] = 0.0f; dst[14] = 0.0f;
    }

    // 0x69CF30
    void ClampLinearVelocity(rage::phCollider* c)
    {
        const float maxSpd = c->m_fMaxSpeed;
        const float sq = c->m_vUnk110.x * c->m_vUnk110.x + c->m_vUnk110.y * c->m_vUnk110.y + c->m_vUnk110.z * c->m_vUnk110.z;
        if (sq > maxSpd * maxSpd)
        {
            const float invLen = (sq == 0.0f) ? 0.0f : (1.0f / std::sqrt(sq));
            const float scale = maxSpd * invLen;
            c->m_vUnk110.x *= scale; c->m_vUnk110.y *= scale; c->m_vUnk110.z *= scale;
            c->m_vUnk130.x *= scale; c->m_vUnk130.y *= scale; c->m_vUnk130.z *= scale;
        }
    }

    // 0x69D040
    void ClampAngularVelocity(rage::phCollider* c)
    {
        const float maxAng = c->m_fMaxAngSpeed;
        const float sq = c->m_vUnk120.x * c->m_vUnk120.x + c->m_vUnk120.y * c->m_vUnk120.y + c->m_vUnk120.z * c->m_vUnk120.z;
        if (sq > maxAng * maxAng)
        {
            const float invLen = (sq == 0.0f) ? 0.0f : (1.0f / std::sqrt(sq));
            const float scale = maxAng * invLen;
            c->m_vUnk120.x *= scale; c->m_vUnk120.y *= scale; c->m_vUnk120.z *= scale;
            c->m_vUnk140.x *= scale; c->m_vUnk140.y *= scale; c->m_vUnk140.z *= scale;
        }
    }

    template <typename MemberFn>
    void PatchVtableSlot(uintptr_t vtableRva, size_t slotIndex, MemberFn fn)
    {
        static_assert(sizeof(MemberFn) == sizeof(void*), "Single-inheritance member function pointer must be 4 bytes");
        void* target = std::bit_cast<void*>(fn);
        auto* slot = reinterpret_cast<void**>(Core::Rebase(vtableRva + slotIndex * sizeof(void*)));
        DWORD oldProtect = 0;
        VirtualProtect(slot, sizeof(void*), PAGE_EXECUTE_READWRITE, &oldProtect);
        *slot = target;
        VirtualProtect(slot, sizeof(void*), oldProtect, &oldProtect);
    }

    inline float MaskAbsFloat(float v)
    {
        const uint32 mask = Core::StaticRef<uint32>(0xEBE060);
        return std::bit_cast<float>(std::bit_cast<uint32>(v) & mask);
    }

    inline void ZeroVec3(CVector& v)
    {
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
    }

    inline void ZeroMat34Rows(CMatrix& m)
    {
        ZeroVec3(m.right);
        ZeroVec3(m.up);
        ZeroVec3(m.at);
        ZeroVec3(m.pos);
    }

    inline void CrossVec3(float ax, float ay, float az, float bx, float by, float bz, float& ox, float& oy, float& oz)
    {
        ox = ay * bz - az * by;
        oy = az * bx - ax * bz;
        oz = ax * by - ay * bx;
    }

    // RAGE Transform3x3: out = v.x * row0 + v.y * row1 + v.z * row2
    inline void Transform3x3(const float* m, float vx, float vy, float vz, float& ox, float& oy, float& oz)
    {
        ox = m[0] * vx + m[4] * vy + m[8]  * vz;
        oy = m[1] * vx + m[5] * vy + m[9]  * vz;
        oz = m[2] * vx + m[6] * vy + m[10] * vz;
    }

    // RAGE UnTransform3x3: out = (dot(row0, v), dot(row1, v), dot(row2, v))
    inline void UnTransform3x3(const float* m, float vx, float vy, float vz, float& ox, float& oy, float& oz)
    {
        ox = m[0] * vx + m[1] * vy + m[2]  * vz;
        oy = m[4] * vx + m[5] * vy + m[6]  * vz;
        oz = m[8] * vx + m[9] * vy + m[10] * vz;
    }

    // Pre-rebased LTCG __usercall naked bridges (MSVC 32-bit x86)
    static uintptr_t s_pfn_69D520 = 0;
    static uintptr_t s_pfn_69B2F0 = 0;
    static uintptr_t s_pfn_69D470 = 0;
    static uintptr_t s_pfn_69B3D0 = 0;
    static uintptr_t s_pfn_69C110 = 0;
    static uintptr_t s_pfn_5E4600 = 0;

    // Trampoline originals for A/B differential verification
    using VoidThisFnT = void(__thiscall*)(rage::phCollider*);
    using VecThisFnT  = void(__thiscall*)(rage::phCollider*, const float*);
    using BoolThisFnT = bool(__thiscall*)(rage::phCollider*);
    using Vec3ApplyFnT = void(__thiscall*)(rage::phCollider*, const float*, const float*, int32);
    using ImpApplyFnT  = void(__thiscall*)(rage::phCollider*, const float*, const float*, int32, float);

    void InitColliderCallTargets()
    {
        s_pfn_69D520 = Core::Rebase(0x69D520);
        s_pfn_69B2F0 = Core::Rebase(0x69B2F0);
        s_pfn_69D470 = Core::Rebase(0x69D470);
        s_pfn_69B3D0 = Core::Rebase(0x69B3D0);
        s_pfn_69C110 = Core::Rebase(0x69C110);
        s_pfn_5E4600 = Core::Rebase(0x5E4600);
    }

    inline void ZeroMat34RowsRaw(float* m)
    {
        m[0]  = 0.0f; m[1]  = 0.0f; m[2]  = 0.0f;
        m[4]  = 0.0f; m[5]  = 0.0f; m[6]  = 0.0f;
        m[8]  = 0.0f; m[9]  = 0.0f; m[10] = 0.0f;
        m[12] = 0.0f; m[13] = 0.0f; m[14] = 0.0f;
    }

    // 0x69D520: eax = ecx = esi = collider, retn
    __declspec(naked) void __cdecl Call_69D520(rage::phCollider* /*collider*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            mov  eax, [ebp+8]
            mov  ecx, eax
            mov  esi, eax
            call dword ptr [s_pfn_69D520]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x69B2F0: eax = edi = inVec, ecx = outVec, retn
    __declspec(naked) void __cdecl Call_69B2F0(const float* /*inVec*/, float* /*outVec*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            mov  eax, [ebp+8]
            mov  edi, eax
            mov  ecx, [ebp+12]
            call dword ptr [s_pfn_69B2F0]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x69D470: eax = deltaRot, esi = ecx = collider, retn
    __declspec(naked) void __cdecl Call_69D470(const float* /*deltaRot*/, rage::phCollider* /*collider*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            mov  eax, [ebp+8]
            mov  esi, [ebp+12]
            mov  ecx, esi
            call dword ptr [s_pfn_69D470]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x69B3D0: ecx = mat, eax = outVec, stack[0] = rhsVec, callee cleans 4
    __declspec(naked) void __cdecl Call_69B3D0(const float* /*mat*/, float* /*outVec*/, const float* /*rhsVec*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            push dword ptr [ebp+16]
            mov  eax, [ebp+12]
            mov  ecx, [ebp+8]
            call dword ptr [s_pfn_69B3D0]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x69C110: caller cleans 0x18 (6 pushes)
    __declspec(naked) void __cdecl Call_69C110(
        const float* /*dtVec*/,
        const float* /*invDtVec*/,
        const float* /*constEnable*/,
        const float* /*constDamp*/,
        const float* /*linearEnable*/,
        const float* /*linearDamp*/,
        const float* /*quadEnable*/,
        const float* /*quadDamp*/,
        const float* /*localVel*/,
        float*       /*outAccel*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            push dword ptr [ebp+28]
            push dword ptr [ebp+24]
            push dword ptr [ebp+20]
            push dword ptr [ebp+16]
            push dword ptr [ebp+12]
            push dword ptr [ebp+8]
            mov  eax, [ebp+36]
            mov  ecx, [ebp+32]
            mov  edi, [ebp+40]
            mov  esi, [ebp+44]
            call dword ptr [s_pfn_69C110]
            add  esp, 18h
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x5E4600: esi = vec, stack[0] = float maxMag, callee cleans 4
    __declspec(naked) void __cdecl Call_5E4600(float* /*vec*/, float /*maxMag*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            push dword ptr [ebp+12]
            mov  esi, [ebp+8]
            call dword ptr [s_pfn_5E4600]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }
}

namespace rage
{
    DEFINE_LTCG_FULL_THUNK(69C730, 0, VOID)
    DEFINE_LTCG_FULL_THUNK(697DD0, 1, INT)
    DEFINE_LTCG_FULL_THUNK(69C740, 2, INT)
    DEFINE_LTCG_FULL_THUNK(69C760, 1, INT)
    DEFINE_LTCG_FULL_THUNK(69C080, 1, INT)
    DEFINE_LTCG_FULL_THUNK(69D450, 1, INT)
    DEFINE_LTCG_FULL_THUNK(69ED90, 1, FLOAT)
    DEFINE_LTCG_FULL_THUNK(69EF20, 2, INT)
    DEFINE_LTCG_FULL_THUNK(69F650, 2, INT)
    DEFINE_LTCG_FULL_THUNK(69CBA0, 0, VOID)
    DEFINE_LTCG_FULL_THUNK(69CDF0, 0, VOID)
    DEFINE_LTCG_FULL_THUNK(69CE60, 0, VOID)
    DEFINE_LTCG_FULL_THUNK(69D150, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(550FF0, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(69D390, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(69EC40, 0, VOID)
    DEFINE_LTCG_FULL_THUNK(69D760, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(69D860, 3, VOID)
    DEFINE_LTCG_FULL_THUNK(69DD00, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(69DE50, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(69D690, 0, VOID)
    DEFINE_LTCG_FULL_THUNK(69EDA0, 2, VOID)
    DEFINE_LTCG_FULL_THUNK(69F070, 6, VOID)
    DEFINE_LTCG_FULL_THUNK(69EF40, 2, VOID)
    DEFINE_LTCG_FULL_THUNK(69F6A0, 3, VOID)
    DEFINE_LTCG_FULL_THUNK(69F770, 4, INT)
    DEFINE_LTCG_FULL_THUNK(69F9E0, 3, INT)
    DEFINE_LTCG_FULL_THUNK(69FBC0, 2, VOID)
    DEFINE_LTCG_FULL_THUNK(69FF30, 0, VOID)
    DEFINE_LTCG_FULL_THUNK(69FFE0, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(6A0760, 3, VOID)
    DEFINE_LTCG_FULL_THUNK(6A0890, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(6A0A30, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(6A09C0, 2, VOID)
    DEFINE_LTCG_FULL_THUNK(6A10F0, 3, VOID)
    DEFINE_LTCG_FULL_THUNK(6A11F0, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(6A1240, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(6A0B10, 4, VOID)
    DEFINE_LTCG_FULL_THUNK(6A0F90, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(6A0C10, 4, VOID)
    DEFINE_LTCG_FULL_THUNK(6A0E50, 3, VOID)
    DEFINE_LTCG_FULL_THUNK(6A0FE0, 2, VOID)
    DEFINE_LTCG_FULL_THUNK(69C0B0, 2, VOID)
    DEFINE_LTCG_FULL_THUNK(6A1290, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(6A1300, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(6A1330, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(6A1420, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(6A1450, 0, VOID)
    DEFINE_LTCG_FULL_THUNK(6A14A0, 0, VOID)
    DEFINE_LTCG_FULL_THUNK(5FDCD0, 0, BOOL)
    DEFINE_LTCG_FULL_THUNK(6A1620, 0, BOOL)

    void phCollider::InitCallTargetsOnly()
    {
        InitColliderCallTargets();
    }

    void phCollider::InjectHooks()
    {
        InitColliderCallTargets();

        INSTALL_LTCG_HOOK(0x69C730, 69C730, &phCollider::Dtor, "phCollider::Dtor");
        INSTALL_LTCG_HOOK(0x697DD0, 697DD0, &phCollider::DeletingDtor, "phCollider::DeletingDtor");
        INSTALL_LTCG_HOOK(0x69C740, 69C740, &phCollider::Init, "phCollider::Init");
        INSTALL_LTCG_HOOK(0x69C760, 69C760, &phCollider::InitFromInstance, "phCollider::InitFromInstance");
        INSTALL_LTCG_HOOK(0x69C080, 69C080, &phCollider::FixupInstance, "phCollider::FixupInstance");
        INSTALL_LTCG_HOOK(0x69D450, 69D450, &phCollider::SetUnk69D450, "phCollider::SetUnk69D450");
        INSTALL_LTCG_HOOK(0x69ED90, 69ED90, &phCollider::ReturnZeroDouble, "phCollider::ReturnZeroDouble");
        INSTALL_LTCG_HOOK(0x69EF20, 69EF20, &phCollider::Unk69EF20, "phCollider::Unk69EF20");
        INSTALL_LTCG_HOOK(0x69F650, 69F650, &phCollider::GetInvMassMatrix, "phCollider::GetInvMassMatrix");
        INSTALL_LTCG_HOOK(0x69CBA0, 69CBA0, &phCollider::Reset, "phCollider::Reset");
        INSTALL_LTCG_HOOK(0x69CDF0, 69CDF0, &phCollider::Freeze, "phCollider::Freeze");
        INSTALL_LTCG_HOOK(0x69CE60, 69CE60, &phCollider::ZeroForces, "phCollider::ZeroForces");
        INSTALL_LTCG_HOOK(0x69D150, 69D150, &phCollider::Update, "phCollider::Update");
        INSTALL_LTCG_VTABLE_HOOK(0xEBBD14, 7, 0x550FF0, 550FF0, &phCollider::SelfCollision, "phCollider::SelfCollision");
        INSTALL_LTCG_HOOK(0x69D390, 69D390, &phCollider::UpdatePositionFromVelocity, "phCollider::UpdatePositionFromVelocity");
        INSTALL_LTCG_HOOK(0x69EC40, 69EC40, &phCollider::SetColliderMatrixFromInstance, "phCollider::SetColliderMatrixFromInstance");
        INSTALL_LTCG_HOOK(0x69D760, 69D760, &phCollider::UpdateVelocity, "phCollider::UpdateVelocity");
        INSTALL_LTCG_HOOK(0x69D860, 69D860, &phCollider::ApplyInternalForce, "phCollider::ApplyInternalForce");
        INSTALL_LTCG_HOOK(0x69DD00, 69DD00, &phCollider::UpdateVelocityFromImpulse, "phCollider::UpdateVelocityFromImpulse");
        INSTALL_LTCG_HOOK(0x69DE50, 69DE50, &phCollider::UpdateVelocityImplicit, "phCollider::UpdateVelocityImplicit");
        INSTALL_LTCG_HOOK(0x69D690, 69D690, &phCollider::UpdateInstanceFromCollider, "phCollider::UpdateInstanceFromCollider");
        INSTALL_LTCG_HOOK(0x69EDA0, 69EDA0, &phCollider::GetInertiaMatrix, "phCollider::GetInertiaMatrix");
        INSTALL_LTCG_HOOK(0x69F070, 69F070, &phCollider::GetInverseMassMatrix, "phCollider::GetInverseMassMatrix");
        INSTALL_LTCG_HOOK(0x69EF40, 69EF40, &phCollider::GetInverseTorqueMatrix, "phCollider::GetInverseTorqueMatrix");
        INSTALL_LTCG_HOOK(0x69F6A0, 69F6A0, &phCollider::GetLocalVelocity, "phCollider::GetLocalVelocity");
        INSTALL_LTCG_HOOK(0x69F770, 69F770, &phCollider::GetLocalVelocityFromForce, "phCollider::GetLocalVelocityFromForce");
        INSTALL_LTCG_HOOK(0x69F9E0, 69F9E0, &phCollider::GetAngVelocityFromTorque, "phCollider::GetAngVelocityFromTorque");
        INSTALL_LTCG_HOOK(0x69FBC0, 69FBC0, &phCollider::GetLocalAcceleration, "phCollider::GetLocalAcceleration");
        INSTALL_LTCG_HOOK(0x69FF30, 69FF30, &phCollider::ApplyGravity, "phCollider::ApplyGravity");
        INSTALL_LTCG_HOOK(0x69FFE0, 69FFE0, &phCollider::DampMotion, "phCollider::DampMotion");
        INSTALL_LTCG_HOOK(0x6A0760, 6A0760, &phCollider::ApplyPush, "phCollider::ApplyPush");
        INSTALL_LTCG_HOOK(0x6A0890, 6A0890, &phCollider::ApplyTurn, "phCollider::ApplyTurn");
        INSTALL_LTCG_HOOK(0x6A0A30, 6A0A30, &phCollider::ApplyAngAccel, "phCollider::ApplyAngAccel");
        INSTALL_LTCG_HOOK(0x6A09C0, 6A09C0, &phCollider::ApplyAngAccelAboutAxis, "phCollider::ApplyAngAccelAboutAxis");
        INSTALL_LTCG_HOOK(0x6A10F0, 6A10F0, &phCollider::ApplyForce, "phCollider::ApplyForce");
        INSTALL_LTCG_HOOK(0x6A11F0, 6A11F0, &phCollider::ApplyForceCenterOfMass, "phCollider::ApplyForceCenterOfMass");
        INSTALL_LTCG_HOOK(0x6A1240, 6A1240, &phCollider::ApplyTorque, "phCollider::ApplyTorque");
        INSTALL_LTCG_HOOK(0x6A0B10, 6A0B10, &phCollider::ApplyImpulse, "phCollider::ApplyImpulse");
        INSTALL_LTCG_HOOK(0x6A0F90, 6A0F90, &phCollider::ApplyImpulseCenterOfMass, "phCollider::ApplyImpulseCenterOfMass");
        INSTALL_LTCG_HOOK(0x6A0C10, 6A0C10, &phCollider::ApplyPushFromImpulse, "phCollider::ApplyPushFromImpulse");
        INSTALL_LTCG_HOOK(0x6A0E50, 6A0E50, &phCollider::ApplyTurnFromAngImpulse, "phCollider::ApplyTurnFromAngImpulse");
        INSTALL_LTCG_HOOK(0x6A0FE0, 6A0FE0, &phCollider::ApplyAngImpulse, "phCollider::ApplyAngImpulse");
        INSTALL_LTCG_HOOK(0x69C0B0, 69C0B0, &phCollider::GetTotalAppliedImpulse, "phCollider::GetTotalAppliedImpulse");
        INSTALL_LTCG_HOOK(0x6A1290, 6A1290, &phCollider::SetVelocity, "phCollider::SetVelocity");
        INSTALL_LTCG_HOOK(0x6A1300, 6A1300, &phCollider::SetMomentum, "phCollider::SetMomentum");
        INSTALL_LTCG_HOOK(0x6A1330, 6A1330, &phCollider::SetAngVelocity, "phCollider::SetAngVelocity");
        INSTALL_LTCG_HOOK(0x6A1420, 6A1420, &phCollider::SetAngMomentum, "phCollider::SetAngMomentum");
        INSTALL_LTCG_HOOK(0x6A1450, 6A1450, &phCollider::UpdateVelocityFromMomentum, "phCollider::UpdateVelocityFromMomentum");
        INSTALL_LTCG_HOOK(0x6A14A0, 6A14A0, &phCollider::UpdateAngVelocityFromAngMomentum, "phCollider::UpdateAngVelocityFromAngMomentum");
        INSTALL_LTCG_VTABLE_HOOK(0xEBBD14, 48, 0x5FDCD0, 5FDCD0, &phCollider::IsArticulated, "phCollider::IsArticulated");
        INSTALL_LTCG_HOOK(0x6A1620, 6A1620, &phCollider::NormalizeMatrix, "phCollider::NormalizeMatrix");

        Core::Log::Info("rage::phCollider hooks installed (51 functions total)");
    }

    // 0x69C730 (retn)
    void __thiscall phCollider::Dtor()
    {
        m_vftable = reinterpret_cast<void**>(Core::Rebase(0x00EBBD14));
    }

    // 0x697DD0 (retn 4)
    phCollider* __thiscall phCollider::DeletingDtor(uint8 flags)
    {
        if (flags & 2)
        {
            auto* rawBase = reinterpret_cast<uint8*>(this) - 16;
            const uint32 count = *reinterpret_cast<uint32*>(rawBase);
            for (uint32 i = count; i > 0; --i)
            {
                this[i - 1].Dtor();
            }
            if ((flags & 1) && rawBase != nullptr)
            {
                RageFree(rawBase);
            }
            return reinterpret_cast<phCollider*>(rawBase);
        }

        Dtor();
        if (flags & 1)
        {
            RageFree(this);
        }
        return this;
    }

    // 0x69C740 (retn 8)
    int32 __thiscall phCollider::Init(int32 a2, int32 a3)
    {
        const int32 result = InitFromInstance(reinterpret_cast<phInst*>(static_cast<uintptr_t>(a2)));
        m_nUnk18 = a3;
        return result;
    }

    // 0x69C760 (retn 4)
    int32 __thiscall phCollider::InitFromInstance(phInst* instance)
    {
        m_nUnk29C = 0;
        m_pInstance = instance;

        // 0x69CBA0: reset collider state
        auto* rawBytes = reinterpret_cast<uint8*>(this);
        auto* rawFloats = reinterpret_cast<float*>(this);
        auto* rawDwords = reinterpret_cast<uint32*>(this);

        SetIdentity3x4(&m_matCollider.right.x);

        using VoidThisFn = void(__thiscall*)(phCollider*);
        reinterpret_cast<VoidThisFn>(m_vftable[4])(this);

        if (m_pInstance)
        {
            void** instVtable = *reinterpret_cast<void***>(m_pInstance);
            using GetMatFn = const float*(__thiscall*)(void*);
            const float* instMat = reinterpret_cast<GetMatFn>(instVtable[3])(m_pInstance);
            CopyInstanceMatrices(this, instMat);
            reinterpret_cast<VoidThisFn>(m_vftable[10])(this);
        }
        else
        {
            SetIdentity3x4(rawFloats + 8);
        }

        auto* sleepObj = reinterpret_cast<int32*>(static_cast<uintptr_t>(m_nUnk18));
        rawBytes[0x291] = 0;
        rawDwords[166] = 0;
        m_nUnk29C = 0;
        if (sleepObj)
        {
            sleepObj[8] = sleepObj[4] - 2;
            sleepObj[9] = sleepObj[5] - 2;
            reinterpret_cast<uint8*>(sleepObj)[40] = 0;
            void** sleepVtable = *reinterpret_cast<void***>(sleepObj);
            using SleepWakeFn = void(__thiscall*)(void*);
            reinterpret_cast<SleepWakeFn>(sleepVtable[1])(sleepObj);
        }

        rawBytes[0x290] = 0;
        for (int32 off = 116; off <= 160; off += 4)
        {
            rawDwords[off] = 0;
            rawDwords[off + 1] = 0;
            rawDwords[off + 2] = 0;
        }

        if (m_pInstance)
        {
            void* archetype = *reinterpret_cast<void**>(reinterpret_cast<uint8*>(m_pInstance) + 4);
            void** archVtable = *reinterpret_cast<void***>(archetype);

            using GetFloatFn = float(__thiscall*)(void*);
            using GetVecFn = const float*(__thiscall*)(void*);

            // 0x69C930: copy mass & inertia properties from archetype
            m_fMass = reinterpret_cast<GetFloatFn>(archVtable[9])(archetype);
            m_fInvMass = reinterpret_cast<GetFloatFn>(archVtable[10])(archetype);
            const float* ang = reinterpret_cast<GetVecFn>(archVtable[11])(archetype);
            m_vAngInertia = { ang[0], ang[1], ang[2] };
            const float* invAng = reinterpret_cast<GetVecFn>(archVtable[12])(archetype);
            m_vInvAngInertia = { invAng[0], invAng[1], invAng[2] };

            m_fMaxSpeed = reinterpret_cast<GetFloatFn>(archVtable[18])(archetype);
            m_fMaxAngSpeed = reinterpret_cast<GetFloatFn>(archVtable[19])(archetype);

            // 0x69C9A0: apply instance linear/angular velocities and matrix
            alignas(16) float tmpVec[4]{};
            void** instVtable = *reinterpret_cast<void***>(m_pInstance);
            using GetInstVecFn = void(__thiscall*)(void*, float*);
            using SetColVecFn = void(__thiscall*)(phCollider*, const float*);
            using GetMatFn = const float*(__thiscall*)(void*);

            reinterpret_cast<GetInstVecFn>(instVtable[5])(m_pInstance, tmpVec);
            reinterpret_cast<SetColVecFn>(m_vftable[42])(this, tmpVec);
            ClampLinearVelocity(this);

            reinterpret_cast<GetInstVecFn>(instVtable[6])(m_pInstance, tmpVec);
            reinterpret_cast<SetColVecFn>(m_vftable[44])(this, tmpVec);
            ClampAngularVelocity(this);

            const float* instMat = reinterpret_cast<GetMatFn>(instVtable[3])(m_pInstance);
            return static_cast<int32>(reinterpret_cast<uintptr_t>(CopyInstanceMatrices(this, instMat)));
        }

        m_fMass = 1.0f;
        m_fInvMass = 1.0f;
        m_vAngInertia = { 1.0f, 1.0f, 1.0f };
        m_vInvAngInertia = { 1.0f, 1.0f, 1.0f };
        return 0;
    }

    // 0x69C080 (retn 4)
    int32 __thiscall phCollider::FixupInstance(uintptr_t fixupTable)
    {
        const uintptr_t origPtr = reinterpret_cast<uintptr_t>(m_pInstance);
        const auto* table = reinterpret_cast<const uint32*>(fixupTable);
        const int32 count = static_cast<int32>(table[384]);

        int32 result = -1;
        for (int32 i = 0; i < count; ++i)
        {
            if (origPtr >= table[i] && origPtr < table[i + 128])
            {
                result = i;
                break;
            }
        }

        if (result != -1)
        {
            const int32 offset = *reinterpret_cast<const int32*>(fixupTable + 4 * result + 1024);
            result = static_cast<int32>(origPtr) + offset;
            m_pInstance = reinterpret_cast<phInst*>(static_cast<uintptr_t>(result));
        }
        return result;
    }

    // 0x69D450 (retn 4) - sub_69B280 (phSleep::Update) rewritten in pure C++
    int32 __thiscall phCollider::SetUnk69D450(float dt)
    {
        auto* sleepObj = reinterpret_cast<int32*>(static_cast<uintptr_t>(m_nUnk18));
        if (!sleepObj)
            return 0;
        void** vtable = *reinterpret_cast<void***>(sleepObj);
        using CheckSleepFn = uint8(__thiscall*)(void*, float, float);
        using WakeFn = int32(__thiscall*)(void*);

        if (reinterpret_cast<CheckSleepFn>(vtable[2])(sleepObj, dt, dt))
        {
            int32 result = 0;
            if (sleepObj[6] == 1)
            {
                result = ++sleepObj[8];
                if (result >= sleepObj[4])
                {
                    sleepObj[6] = 0;
                }
            }
            if (sleepObj[6] != 1)
            {
                result = ++sleepObj[9];
                if (result >= sleepObj[5])
                {
                    sleepObj[6] = 2;
                }
            }
            return result;
        }
        if (sleepObj[6] == 1)
        {
            sleepObj[8] = 0;
            sleepObj[9] = 0;
            return 0;
        }
        return reinterpret_cast<WakeFn>(vtable[1])(sleepObj);
    }

    // 0x69ED90 (retn 4)
    double __stdcall phCollider::ReturnZeroDouble(int32 /*a1*/)
    {
        return 0.0;
    }

    // 0x69EF20 (retn 8) - sub_732110 (R * diag(m_vInvAngInertia) * R^T) rewritten in pure C++
    int32 __thiscall phCollider::Unk69EF20(int32 a2, int32 /*a3*/)
    {
        float* a1 = reinterpret_cast<float*>(static_cast<uintptr_t>(a2));
        const float* d = &m_vInvAngInertia.x;
        const float* r = &m_matCollider.right.x;

        const float r00 = r[0], r01 = r[1], r02 = r[2];
        const float r10 = r[4], r11 = r[5], r12 = r[6];
        const float r20 = r[8], r21 = r[9], r22 = r[10];

        const float d0 = d[0], d1 = d[1], d2 = d[2];

        a1[0]  = r20 * (d2 * r20) + r10 * (d1 * r10) + (d0 * r00) * r00;
        a1[1]  = (d2 * r21) * r20 + (d1 * r11) * r10 + (d0 * r00) * r01;
        a1[2]  = (d2 * r22) * r20 + (d1 * r12) * r10 + (d0 * r00) * r02;

        a1[4]  = r11 * (d1 * r10) + r01 * (d0 * r00) + (d2 * r20) * r21;
        a1[5]  = (d1 * r11) * r11 + (d0 * r01) * r01 + (d2 * r21) * r21;
        a1[6]  = (d1 * r12) * r11 + (d0 * r02) * r01 + (d2 * r22) * r21;

        a1[8]  = r22 * (d2 * r20) + r12 * (d1 * r10) + r02 * (d0 * r00);
        a1[9]  = r22 * (d2 * r21) + r12 * (d1 * r11) + (d0 * r01) * r02;
        a1[10] = (d2 * r22) * r22 + (d1 * r12) * r12 + (d0 * r02) * r02;

        return static_cast<int32>(reinterpret_cast<uintptr_t>(&m_matCollider));
    }

    // 0x69F650 (retn 8)
    float* __thiscall phCollider::GetInvMassMatrix(float* outMat, int32 /*a3*/)
    {
        outMat[0]  = m_fInvMass;
        outMat[1]  = 0.0f;
        outMat[2]  = 0.0f;
        outMat[4]  = 0.0f;
        outMat[5]  = m_fInvMass;
        outMat[6]  = 0.0f;
        outMat[8]  = 0.0f;
        outMat[9]  = 0.0f;
        outMat[10] = m_fInvMass;
        return outMat;
    }

    // 0x69CBA0 (vt[3], retn)
    // 0x69CBA0 (vt[3], retn)
    void __thiscall phCollider::Reset()
    {
        const float one = Core::StaticRef<float>(0xE93650);
        float* m = &m_matCollider.right.x;
        m[0]  = one;  m[1]  = 0.0f; m[2]  = 0.0f;
        m[4]  = 0.0f; m[5]  = one;  m[6]  = 0.0f;
        m[8]  = 0.0f; m[9]  = 0.0f; m[10] = one;
        m[12] = 0.0f; m[13] = 0.0f; m[14] = 0.0f;

        using VoidThisFn = void(__thiscall*)(phCollider*);
        reinterpret_cast<VoidThisFn>(m_vftable[4])(this);

        if (m_pInstance != nullptr)
        {
            void** instVt = *reinterpret_cast<void***>(m_pInstance);
            using GetMatFn = const float*(__thiscall*)(void*);
            const float* instMat = reinterpret_cast<GetMatFn>(instVt[3])(m_pInstance);
            CopyInstanceMatrices(this, instMat);
            reinterpret_cast<VoidThisFn>(m_vftable[10])(this);
        }
        else
        {
            const float one2 = Core::StaticRef<float>(0xE93650);
            float* lm = &m_matLast.right.x;
            lm[0]  = one2; lm[1]  = 0.0f; lm[2]  = 0.0f;
            lm[4]  = 0.0f; lm[5]  = one2; lm[6]  = 0.0f;
            lm[8]  = 0.0f; lm[9]  = 0.0f; lm[10] = one2;
            lm[12] = 0.0f; lm[13] = 0.0f; lm[14] = 0.0f;
        }

        m_bNeedsNoCCD = 0;
        m_nOrthonormalizeCount = 0;
        m_nUnk29C = 0;

        auto* sleepObj = reinterpret_cast<int32*>(static_cast<uintptr_t>(m_nUnk18));
        if (sleepObj != nullptr)
        {
            sleepObj[8] = sleepObj[4] - 2;
            sleepObj[9] = sleepObj[5] - 2;
            reinterpret_cast<uint8*>(sleepObj)[0x28] = 0;
            void** sleepVt = *reinterpret_cast<void***>(sleepObj);
            using SleepWakeFn = void(__thiscall*)(void*);
            reinterpret_cast<SleepWakeFn>(sleepVt[1])(sleepObj);
        }

        m_bUseImplicitSolver = 0;
        ZeroMat34RowsRaw(&m_matForceJacLinear.right.x);
        ZeroMat34RowsRaw(&m_matForceJacCross.right.x);
        ZeroMat34RowsRaw(&m_matForceJacAngular.right.x);
    }

    // 0x69CDF0 (vt[4], tail-jmp vt[5])
    void __thiscall phCollider::Freeze()
    {
        ZeroVec3(m_vUnk130);
        ZeroVec3(m_vUnk140);
        ZeroVec3(m_vUnk110);
        ZeroVec3(m_vUnk120);

        using VoidThisFn = void(__thiscall*)(phCollider*);
        reinterpret_cast<VoidThisFn>(m_vftable[5])(this);
    }

    // 0x69CE60 (vt[5], retn)
    void __thiscall phCollider::ZeroForces()
    {
        ZeroVec3(m_vForce);
        ZeroVec3(m_vTorque);
        ZeroVec3(m_vImpulse);
        ZeroVec3(m_vAngImpulse);
        ZeroVec3(m_vUnk1B0);
        ZeroVec3(m_vAppliedTurn);
        ZeroVec3(m_vUnk190);
        ZeroVec3(m_vTurn);
    }

    // 0x69D150 (vt[6], retn 4)
    void __thiscall phCollider::Update(const float* timeStepVec)
    {
        static DWORD s_lastTick = 0;
        static int32 s_budget = 16;
        alignas(16) uint8 shadowBuf[sizeof(phCollider)];
        const bool doDiff = (reinterpret_cast<VecThisFnT>(s_orig_69D150) != nullptr) && (s_budget > 0)
                         && (m_vftable == reinterpret_cast<void**>(Core::Rebase(0x00EBBD14)))
                         && Core::Diff::ShouldRunThrottled(s_lastTick, 1000);
        if (doDiff)
        {
            std::memcpy(shadowBuf, this, sizeof(phCollider));
            reinterpret_cast<VecThisFnT>(s_orig_69D150)(reinterpret_cast<phCollider*>(shadowBuf), timeStepVec);
        }

        alignas(16) float savedPush[4] = { m_vUnk190.x, m_vUnk190.y, m_vUnk190.z, 0.0f };

        Call_69D520(this);

        using VecThisFn = void(__thiscall*)(phCollider*, const float*);
        using VoidThisFn = void(__thiscall*)(phCollider*);

        reinterpret_cast<VecThisFn>(m_vftable[13])(this, timeStepVec);
        reinterpret_cast<VecThisFn>(m_vftable[8])(this, timeStepVec);

        Core::Hook::CallMethod<void>(0x69EA70, this);

        const auto* inst = reinterpret_cast<const uint8*>(m_pInstance);
        const auto* arch = *reinterpret_cast<const uint8* const*>(inst + 0x04);
        const auto* bound = *reinterpret_cast<const uint8* const*>(arch + 0x0C);

        const float zero = Core::StaticRef<float>(0xEBDED0);
        const float boxMaxX = *reinterpret_cast<const float*>(bound + 0x10);
        const float boxMaxY = *reinterpret_cast<const float*>(bound + 0x14);
        const float boxMaxZ = *reinterpret_cast<const float*>(bound + 0x18);
        const float negMinX = zero - *reinterpret_cast<const float*>(bound + 0x20);
        const float negMinY = zero - *reinterpret_cast<const float*>(bound + 0x24);
        const float negMinZ = zero - *reinterpret_cast<const float*>(bound + 0x28);

        const float extX = (boxMaxX > negMinX) ? boxMaxX : negMinX;
        const float extY = (boxMaxY > negMinY) ? boxMaxY : negMinY;
        const float extZ = (boxMaxZ > negMinZ) ? boxMaxZ : negMinZ;

        const float absWx = MaskAbsFloat(m_vUnk120.x);
        const float absWy = MaskAbsFloat(m_vUnk120.y);
        const float absWz = MaskAbsFloat(m_vUnk120.z);

        const float threshold = Core::StaticRef<float>(0xFD288C);
        const float angSpdX = (extZ + extY) * absWx;
        const float angSpdY = (extZ + extX) * absWy;
        const float angSpdZ = (extY + extX) * absWz;

        alignas(16) float invDtVec[4]{};
        Call_69B2F0(timeStepVec, invDtVec);

        const float effVx = invDtVec[0] * savedPush[0] + m_vUnk110.x;
        const float effVy = invDtVec[1] * savedPush[1] + m_vUnk110.y;
        const float effVz = invDtVec[2] * savedPush[2] + m_vUnk110.z;
        const float linSpeed = std::sqrt(effVz * effVz + effVy * effVy + effVx * effVx);

        const float dispX = timeStepVec[0] * (linSpeed + angSpdX);
        const float dispY = timeStepVec[1] * (linSpeed + angSpdY);
        const float dispZ = timeStepVec[2] * (linSpeed + angSpdZ);

        m_bNeedsNoCCD = (threshold > dispX && threshold > dispY && threshold > dispZ) ? 1 : 0;

        if ((inst[0x0A] & 0x10) == 0)
        {
            reinterpret_cast<VoidThisFn>(m_vftable[26])(this);
        }

        reinterpret_cast<VecThisFn>(m_vftable[27])(this, timeStepVec);

        ++m_nOrthonormalizeCount;
        if (m_nOrthonormalizeCount > 0x20)
        {
            reinterpret_cast<VoidThisFn>(m_vftable[49])(this);
        }

        if (doDiff)
        {
            Core::Diff::CompareDwords("phCollider::Update", 0x69D150, shadowBuf, this, sizeof(phCollider), s_budget);
        }
    }

    // 0x550FF0 (vt[7], retn 4) — 3-byte shared COMDAT stub, patched via vtable slot 7
    void __thiscall phCollider::SelfCollision(void* /*manifold*/)
    {
    }

    // 0x69D390 (vt[8], retn 4)
    void __thiscall phCollider::UpdatePositionFromVelocity(const float* timeStepVec)
    {
        static DWORD s_lastTick = 0;
        static int32 s_budget = 16;
        alignas(16) uint8 shadowBuf[sizeof(phCollider)];
        const bool doDiff = (reinterpret_cast<VecThisFnT>(s_orig_69D390) != nullptr) && (s_budget > 0)
                         && (m_vftable == reinterpret_cast<void**>(Core::Rebase(0x00EBBD14)))
                         && Core::Diff::ShouldRunThrottled(s_lastTick, 1000);
        if (doDiff)
        {
            std::memcpy(shadowBuf, this, sizeof(phCollider));
            reinterpret_cast<VecThisFnT>(s_orig_69D390)(reinterpret_cast<phCollider*>(shadowBuf), timeStepVec);
        }

        m_matCollider.pos.x += m_vUnk110.x * timeStepVec[0];
        m_matCollider.pos.y += m_vUnk110.y * timeStepVec[1];
        m_matCollider.pos.z += m_vUnk110.z * timeStepVec[2];

        alignas(16) float deltaRot[4] = {
            timeStepVec[0] * m_vUnk120.x,
            timeStepVec[1] * m_vUnk120.y,
            timeStepVec[2] * m_vUnk120.z,
            0.0f
        };
        Call_69D470(deltaRot, this);

        if (doDiff)
        {
            Core::Diff::CompareDwords("phCollider::UpdatePosFromVel", 0x69D390, shadowBuf, this, sizeof(phCollider), s_budget);
        }
    }

    // 0x69EC40 (vt[10], retn)
    void __thiscall phCollider::SetColliderMatrixFromInstance()
    {
        const auto* inst = reinterpret_cast<const uint8*>(m_pInstance);
        const auto* src = reinterpret_cast<const float*>(inst + 0x10);
        float* dst = &m_matCollider.right.x;

        dst[0]  = src[0];  dst[1]  = src[1];  dst[2]  = src[2];
        dst[4]  = src[4];  dst[5]  = src[5];  dst[6]  = src[6];
        dst[8]  = src[8];  dst[9]  = src[9];  dst[10] = src[10];
        dst[12] = src[12]; dst[13] = src[13]; dst[14] = src[14];

        const auto* arch = *reinterpret_cast<const uint8* const*>(inst + 0x04);
        const auto* bound = *reinterpret_cast<const uint8* const*>(arch + 0x0C);
        if (bound[0x06] != 0)
        {
            const float cgX = *reinterpret_cast<const float*>(bound + 0x50);
            const float cgY = *reinterpret_cast<const float*>(bound + 0x54);
            const float cgZ = *reinterpret_cast<const float*>(bound + 0x58);

            float wx, wy, wz;
            Transform3x3(dst, cgX, cgY, cgZ, wx, wy, wz);
            m_matCollider.pos.x += wx;
            m_matCollider.pos.y += wy;
            m_matCollider.pos.z += wz;
        }
    }

    // 0x69D760 (vt[11], tail-jmp vt[13] / vt[14])
    void __thiscall phCollider::UpdateVelocity(const float* timeStepVec)
    {
        m_vImpulse.x    += m_vForce.x  * timeStepVec[0];
        m_vImpulse.y    += m_vForce.y  * timeStepVec[1];
        m_vImpulse.z    += m_vForce.z  * timeStepVec[2];
        m_vAngImpulse.x += m_vTorque.x * timeStepVec[0];
        m_vAngImpulse.y += m_vTorque.y * timeStepVec[1];
        m_vAngImpulse.z += m_vTorque.z * timeStepVec[2];

        ZeroVec3(m_vForce);
        ZeroVec3(m_vTorque);

        using VecThisFn = void(__thiscall*)(phCollider*, const float*);
        if (m_bUseImplicitSolver == 0)
        {
            reinterpret_cast<VecThisFn>(m_vftable[13])(this, timeStepVec);
        }
        else
        {
            reinterpret_cast<VecThisFn>(m_vftable[14])(this, timeStepVec);
        }
    }

    // 0x69D860 (vt[12], retn 0Ch)
    void __thiscall phCollider::ApplyInternalForce(const float* force, const float* pos, const float* dForceDv)
    {
        m_bUseImplicitSolver = 1;

        m_vForce.x += force[0];
        m_vForce.y += force[1];
        m_vForce.z += force[2];

        const float rx = pos[0] - m_matCollider.pos.x;
        const float ry = pos[1] - m_matCollider.pos.y;
        const float rz = pos[2] - m_matCollider.pos.z;

        float tx, ty, tz;
        CrossVec3(rx, ry, rz, force[0], force[1], force[2], tx, ty, tz);
        m_vTorque.x += tx;
        m_vTorque.y += ty;
        m_vTorque.z += tz;

        float* lin = &m_matForceJacLinear.right.x;
        lin[0]  += dForceDv[0];  lin[1]  += dForceDv[1];  lin[2]  += dForceDv[2];
        lin[4]  += dForceDv[4];  lin[5]  += dForceDv[5];  lin[6]  += dForceDv[6];
        lin[8]  += dForceDv[8];  lin[9]  += dForceDv[9];  lin[10] += dForceDv[10];

        const float zero = Core::StaticRef<float>(0xEBDED0);
        alignas(16) float crossMat[16]{};
        crossMat[0]  = 0.0f;       crossMat[1]  = zero - rz;  crossMat[2]  = ry;
        crossMat[4]  = rz;         crossMat[5]  = 0.0f;       crossMat[6]  = zero - rx;
        crossMat[8]  = zero - ry;  crossMat[9]  = rx;         crossMat[10] = 0.0f;

        Core::Hook::CallMethod<void>(0x424CA0, crossMat, dForceDv);

        float* crs = &m_matForceJacCross.right.x;
        crs[0]  += crossMat[0];  crs[1]  += crossMat[1];  crs[2]  += crossMat[2];
        crs[4]  += crossMat[4];  crs[5]  += crossMat[5];  crs[6]  += crossMat[6];
        crs[8]  += crossMat[8];  crs[9]  += crossMat[9];  crs[10] += crossMat[10];

        float* ang = &m_matForceJacAngular.right.x;
        for (int32 row = 0; row < 3; ++row)
        {
            const int32 idx = row * 4;
            float cx, cy, cz;
            CrossVec3(rx, ry, rz, crossMat[idx + 0], crossMat[idx + 1], crossMat[idx + 2], cx, cy, cz);
            ang[idx + 0] += cx;
            ang[idx + 1] += cy;
            ang[idx + 2] += cz;
        }
    }

    // 0x69DD00 (vt[13], retn 4)
    void __thiscall phCollider::UpdateVelocityFromImpulse(const float* timeStepVec)
    {
        static DWORD s_lastTick = 0;
        static int32 s_budget = 16;
        alignas(16) uint8 shadowBuf[sizeof(phCollider)];
        const bool doDiff = (reinterpret_cast<VecThisFnT>(s_orig_69DD00) != nullptr) && (s_budget > 0)
                         && (m_vftable == reinterpret_cast<void**>(Core::Rebase(0x00EBBD14)))
                         && Core::Diff::ShouldRunThrottled(s_lastTick, 1000);
        if (doDiff)
        {
            std::memcpy(shadowBuf, this, sizeof(phCollider));
            reinterpret_cast<VecThisFnT>(s_orig_69DD00)(reinterpret_cast<phCollider*>(shadowBuf), timeStepVec);
        }

        using VoidThisFn = void(__thiscall*)(phCollider*);

        if (!(m_vImpulse.x == 0.0f && m_vImpulse.y == 0.0f && m_vImpulse.z == 0.0f))
        {
            m_vUnk130.x += m_vImpulse.x;
            m_vUnk130.y += m_vImpulse.y;
            m_vUnk130.z += m_vImpulse.z;
            reinterpret_cast<VoidThisFn>(m_vftable[46])(this);
            ZeroVec3(m_vImpulse);
        }

        if (!(m_vAngImpulse.x == 0.0f && m_vAngImpulse.y == 0.0f && m_vAngImpulse.z == 0.0f))
        {
            m_vUnk140.x += m_vAngImpulse.x;
            m_vUnk140.y += m_vAngImpulse.y;
            m_vUnk140.z += m_vAngImpulse.z;
            reinterpret_cast<VoidThisFn>(m_vftable[47])(this);
            ZeroVec3(m_vAngImpulse);
        }

        if (doDiff)
        {
            Core::Diff::CompareDwords("phCollider::UpdateVelFromImp", 0x69DD00, shadowBuf, this, sizeof(phCollider), s_budget);
        }
    }

    // 0x69DE50 (vt[14], retn 4)
    void __thiscall phCollider::UpdateVelocityImplicit(const float* timeStepVec)
    {
        static DWORD s_lastTick = 0;
        static int32 s_budget = 16;
        alignas(16) uint8 shadowBuf[sizeof(phCollider)];
        const bool doDiff = (reinterpret_cast<VecThisFnT>(s_orig_69DE50) != nullptr) && (s_budget > 0)
                         && (m_vftable == reinterpret_cast<void**>(Core::Rebase(0x00EBBD14)))
                         && Core::Diff::ShouldRunThrottled(s_lastTick, 1000);
        if (doDiff)
        {
            std::memcpy(shadowBuf, this, sizeof(phCollider));
            reinterpret_cast<VecThisFnT>(s_orig_69DE50)(reinterpret_cast<phCollider*>(shadowBuf), timeStepVec);
        }

        const float dt = timeStepVec[0];
        const float dtInvM = m_fInvMass * dt;
        const float one = Core::StaticRef<float>(0xE93650);
        const float zero = Core::StaticRef<float>(0xEBDED0);

        const float* lin = &m_matForceJacLinear.right.x;
        alignas(16) float matM[16]{};
        alignas(16) float matMCopy[16]{};

        matM[0]  = lin[0]  * dtInvM + one;
        matM[1]  = lin[1]  * dtInvM;
        matM[2]  = lin[2]  * dtInvM;
        matM[4]  = lin[4]  * dtInvM;
        matM[5]  = lin[5]  * dtInvM + one;
        matM[6]  = lin[6]  * dtInvM;
        matM[8]  = lin[8]  * dtInvM;
        matM[9]  = lin[9]  * dtInvM;
        matM[10] = lin[10] * dtInvM + one;
        matM[12] = lin[12];
        matM[13] = lin[13];
        matM[14] = lin[14];

        for (int32 i = 0; i < 16; ++i)
        {
            matMCopy[i] = matM[i];
        }

        Core::Hook::CallMethod<void>(0x513AA0, matMCopy, matM);

        const float* crs = &m_matForceJacCross.right.x;
        alignas(16) float matK[16]{};
        matK[0]  = crs[0];  matK[1]  = crs[1];  matK[2]  = crs[2];
        matK[4]  = crs[4];  matK[5]  = crs[5];  matK[6]  = crs[6];
        matK[8]  = crs[8];  matK[9]  = crs[9];  matK[10] = crs[10];
        matK[12] = crs[12]; matK[13] = crs[13]; matK[14] = crs[14];

        Core::Hook::CallMethod<void>(0x424CA0, matK, matM);

        const float negDt2InvM = zero - (dtInvM * dt);
        const float* ang = &m_matForceJacAngular.right.x;
        alignas(16) float matSys[16]{};

        for (int32 r = 0; r < 3; ++r)
        {
            for (int32 c = 0; c < 3; ++c)
            {
                const float dot = matK[r * 4 + 0] * crs[c * 4 + 0]
                                + matK[r * 4 + 1] * crs[c * 4 + 1]
                                + matK[r * 4 + 2] * crs[c * 4 + 2];
                matSys[r * 4 + c] = ang[r * 4 + c] * dt + dot * negDt2InvM;
            }
        }

        alignas(16) float matI[16]{};
        using GetInertiaFn = void(__thiscall*)(phCollider*, float*, int32);
        reinterpret_cast<GetInertiaFn>(m_vftable[17])(this, matI, 0);

        for (int32 r = 0; r < 3; ++r)
        {
            matSys[r * 4 + 0] += matI[r * 4 + 0];
            matSys[r * 4 + 1] += matI[r * 4 + 1];
            matSys[r * 4 + 2] += matI[r * 4 + 2];
        }

        const float negDtInvM = zero - dtInvM;
        const float jx = m_vImpulse.x * negDtInvM;
        const float jy = m_vImpulse.y * negDtInvM;
        const float jz = m_vImpulse.z * negDtInvM;

        float mjx, mjy, mjz;
        Transform3x3(matM, jx, jy, jz, mjx, mjy, mjz);

        alignas(16) float rhs[4]{};
        rhs[0] = m_vAngImpulse.x + (crs[0] * mjx + crs[1] * mjy + crs[2]  * mjz);
        rhs[1] = m_vAngImpulse.y + (crs[4] * mjx + crs[5] * mjy + crs[6]  * mjz);
        rhs[2] = m_vAngImpulse.z + (crs[8] * mjx + crs[9] * mjy + crs[10] * mjz);

        alignas(16) float dw[4]{};
        Call_69B3D0(matSys, dw, rhs);

        float dLx, dLy, dLz;
        Transform3x3(matI, dw[0], dw[1], dw[2], dLx, dLy, dLz);
        m_vUnk140.x += dLx;
        m_vUnk140.y += dLy;
        m_vUnk140.z += dLz;

        using VoidThisFn = void(__thiscall*)(phCollider*);
        reinterpret_cast<VoidThisFn>(m_vftable[47])(this);

        const float dwDtX = dw[0] * dt;
        const float dwDtY = dw[1] * dt;
        const float dwDtZ = dw[2] * dt;

        float cdwx, cdwy, cdwz;
        Transform3x3(crs, dwDtX, dwDtY, dwDtZ, cdwx, cdwy, cdwz);

        const float linRhsX = (m_vImpulse.x + cdwx) * m_fInvMass;
        const float linRhsY = (m_vImpulse.y + cdwy) * m_fInvMass;
        const float linRhsZ = (m_vImpulse.z + cdwz) * m_fInvMass;

        float dvx, dvy, dvz;
        Transform3x3(matM, linRhsX, linRhsY, linRhsZ, dvx, dvy, dvz);

        m_vUnk130.x += dvx * m_fMass;
        m_vUnk130.y += dvy * m_fMass;
        m_vUnk130.z += dvz * m_fMass;

        reinterpret_cast<VoidThisFn>(m_vftable[46])(this);

        ZeroVec3(m_vImpulse);
        ZeroVec3(m_vAngImpulse);
        m_bUseImplicitSolver = 0;
        ZeroMat34Rows(m_matForceJacLinear);
        ZeroMat34Rows(m_matForceJacCross);
        ZeroMat34Rows(m_matForceJacAngular);

        if (doDiff)
        {
            Core::Diff::CompareDwords("phCollider::UpdateVelImplicit", 0x69DE50, shadowBuf, this, sizeof(phCollider), s_budget);
        }
    }

    // 0x69D690 (vt[15], tail-jmp m_pInstance->vt[28])
    void __thiscall phCollider::UpdateInstanceFromCollider()
    {
        Call_69D520(this);
        Core::Hook::CallMethod<void>(0x69EA70, this);

        auto* inst = reinterpret_cast<uint8*>(m_pInstance);
        const auto* src = reinterpret_cast<const float*>(inst + 0x10);
        float* dst = &m_matLast.right.x;

        dst[0]  = src[0];  dst[1]  = src[1];  dst[2]  = src[2];
        dst[4]  = src[4];  dst[5]  = src[5];  dst[6]  = src[6];
        dst[8]  = src[8];  dst[9]  = src[9];  dst[10] = src[10];
        dst[12] = src[12]; dst[13] = src[13]; dst[14] = src[14];

        if (m_nUnk292 == 0)
        {
            Core::Hook::CallMethod<void>(0x439D50, &m_matLastSafe, inst + 0x10);
            m_nUnk294 = 1;
        }
        else if (m_nUnk294 == 0 || m_nUnk293 > 8)
        {
            Core::Hook::CallMethod<void>(0x439D50, &m_matLastSafe, inst + 0x10);
        }

        if (m_nUnk292 != 0)
        {
            m_nUnk292 = 0;
        }
        else
        {
            m_nUnk293 = 0;
        }

        void** instVt = *reinterpret_cast<void***>(m_pInstance);
        using InstPostFn = void(__thiscall*)(void*);
        reinterpret_cast<InstPostFn>(instVt[28])(m_pInstance);
    }

    // 0x69EDA0 (vt[17], retn 8)
    // 0x69EDA0 (vt[17], retn 8) — Pure C++ (R^T * diag(m_vAngInertia) * R)
    void __thiscall phCollider::GetInertiaMatrix(float* outMat, int32 /*component*/)
    {
        const float* r = &m_matCollider.right.x;
        const float r00 = r[0], r01 = r[1], r02 = r[2];
        const float r10 = r[4], r11 = r[5], r12 = r[6];
        const float r20 = r[8], r21 = r[9], r22 = r[10];

        const float d0 = m_vAngInertia.x;
        const float d1 = m_vAngInertia.y;
        const float d2 = m_vAngInertia.z;

        outMat[0]  = r20 * (d2 * r20) + r10 * (d1 * r10) + (d0 * r00) * r00;
        outMat[1]  = (d2 * r21) * r20 + (d1 * r11) * r10 + (d0 * r00) * r01;
        outMat[2]  = (d2 * r22) * r20 + (d1 * r12) * r10 + (d0 * r00) * r02;

        outMat[4]  = r11 * (d1 * r10) + r01 * (d0 * r00) + (d2 * r20) * r21;
        outMat[5]  = (d1 * r11) * r11 + (d0 * r01) * r01 + (d2 * r21) * r21;
        outMat[6]  = (d1 * r12) * r11 + (d0 * r02) * r01 + (d2 * r22) * r21;

        outMat[8]  = r22 * (d2 * r20) + r12 * (d1 * r10) + r02 * (d0 * r00);
        outMat[9]  = r22 * (d2 * r21) + r12 * (d1 * r11) + (d0 * r01) * r02;
        outMat[10] = (d2 * r22) * r22 + (d1 * r12) * r12 + (d0 * r02) * r02;
    }

    // 0x69F070 (vt[19], retn 18h)
    void __thiscall phCollider::GetInverseMassMatrix(
        float* outMat,
        const float* pos1,
        const float* pos2,
        int32 /*comp1*/,
        int32 /*comp2*/,
        const float* /*normal*/)
    {
        const float* pA = (pos2 != nullptr) ? pos2 : pos1;
        const float rAx = pA[0] - m_matCollider.pos.x;
        const float rAy = pA[1] - m_matCollider.pos.y;
        const float rAz = pA[2] - m_matCollider.pos.z;

        const float* r = &m_matCollider.right.x;

        float u[3][3];
        CrossVec3(r[0], r[1], r[2],  rAx, rAy, rAz, u[0][0], u[0][1], u[0][2]);
        CrossVec3(r[4], r[5], r[6],  rAx, rAy, rAz, u[1][0], u[1][1], u[1][2]);
        CrossVec3(r[8], r[9], r[10], rAx, rAy, rAz, u[2][0], u[2][1], u[2][2]);

        const float iI[3] = { m_vInvAngInertia.x, m_vInvAngInertia.y, m_vInvAngInertia.z };
        float iu[3][3];
        for (int32 k = 0; k < 3; ++k)
        {
            iu[k][0] = u[k][0] * iI[k];
            iu[k][1] = u[k][1] * iI[k];
            iu[k][2] = u[k][2] * iI[k];
        }

        float v[3][3];
        if (pos2 != nullptr)
        {
            const float rBx = pos1[0] - m_matCollider.pos.x;
            const float rBy = pos1[1] - m_matCollider.pos.y;
            const float rBz = pos1[2] - m_matCollider.pos.z;
            CrossVec3(r[0], r[1], r[2],  rBx, rBy, rBz, v[0][0], v[0][1], v[0][2]);
            CrossVec3(r[4], r[5], r[6],  rBx, rBy, rBz, v[1][0], v[1][1], v[1][2]);
            CrossVec3(r[8], r[9], r[10], rBx, rBy, rBz, v[2][0], v[2][1], v[2][2]);
        }
        else
        {
            for (int32 k = 0; k < 3; ++k)
            {
                v[k][0] = u[k][0];
                v[k][1] = u[k][1];
                v[k][2] = u[k][2];
            }
        }

        for (int32 row = 0; row < 3; ++row)
        {
            for (int32 col = 0; col < 3; ++col)
            {
                outMat[row * 4 + col] = v[0][row] * iu[0][col]
                                      + v[1][row] * iu[1][col]
                                      + v[2][row] * iu[2][col];
            }
        }

        outMat[0]  += m_fInvMass;
        outMat[5]  += m_fInvMass;
        outMat[10] += m_fInvMass;
    }

    // 0x69EF40 (vt[21], retn 8)
    void __thiscall phCollider::GetInverseTorqueMatrix(float* outMat, const float* pos)
    {
        using GetInvInertiaFn = void(__thiscall*)(phCollider*, float*, int32);
        reinterpret_cast<GetInvInertiaFn>(m_vftable[18])(this, outMat, 0);

        const float rx = pos[0] - m_matCollider.pos.x;
        const float ry = pos[1] - m_matCollider.pos.y;
        const float rz = pos[2] - m_matCollider.pos.z;

        for (int32 row = 0; row < 3; ++row)
        {
            const int32 idx = row * 4;
            const float mx = outMat[idx + 0];
            const float my = outMat[idx + 1];
            const float mz = outMat[idx + 2];
            CrossVec3(mx, my, mz, rx, ry, rz, outMat[idx + 0], outMat[idx + 1], outMat[idx + 2]);
        }
    }

    // 0x69F6A0 (vt[22], retn 0Ch)
    void __thiscall phCollider::GetLocalVelocity(const float* pos, float* outVel, int32 /*component*/)
    {
        const float rx = pos[0] - m_matCollider.pos.x;
        const float ry = pos[1] - m_matCollider.pos.y;
        const float rz = pos[2] - m_matCollider.pos.z;

        float cx, cy, cz;
        CrossVec3(m_vUnk120.x, m_vUnk120.y, m_vUnk120.z, rx, ry, rz, cx, cy, cz);

        outVel[0] = m_vUnk110.x + cx;
        outVel[1] = m_vUnk110.y + cy;
        outVel[2] = m_vUnk110.z + cz;
    }

    // 0x69F770 (vt[23], retn 10h) — returns outVel in EAX
    float* __thiscall phCollider::GetLocalVelocityFromForce(float* outVel, const float* pos, float dt, int32 /*component*/)
    {
        const float invMDt = m_fInvMass * dt;
        const float vx = m_vForce.x * invMDt;
        const float vy = m_vForce.y * invMDt;
        const float vz = m_vForce.z * invMDt;

        outVel[0] = vx;
        outVel[1] = vy;
        outVel[2] = vz;

        if (!(m_vTorque.x == 0.0f && m_vTorque.y == 0.0f && m_vTorque.z == 0.0f))
        {
            const float* r = &m_matCollider.right.x;
            float ltx, lty, ltz;
            UnTransform3x3(r, m_vTorque.x * dt, m_vTorque.y * dt, m_vTorque.z * dt, ltx, lty, ltz);

            float dwx, dwy, dwz;
            Transform3x3(r, ltx * m_vInvAngInertia.x, lty * m_vInvAngInertia.y, ltz * m_vInvAngInertia.z, dwx, dwy, dwz);

            const float rx = pos[0] - m_matCollider.pos.x;
            const float ry = pos[1] - m_matCollider.pos.y;
            const float rz = pos[2] - m_matCollider.pos.z;

            float cx, cy, cz;
            CrossVec3(dwx, dwy, dwz, rx, ry, rz, cx, cy, cz);

            outVel[0] = vx + cx;
            outVel[1] = vy + cy;
            outVel[2] = vz + cz;
        }

        return outVel;
    }

    // 0x69F9E0 (vt[24], retn 0Ch) — returns outAngVel in EAX
    float* __thiscall phCollider::GetAngVelocityFromTorque(float* outAngVel, float dt, int32 /*component*/)
    {
        outAngVel[0] = Core::StaticRef<float>(0x18A8C50);
        outAngVel[1] = Core::StaticRef<float>(0x18A8C54);
        outAngVel[2] = Core::StaticRef<float>(0x18A8C58);

        if (!(m_vTorque.x == 0.0f && m_vTorque.y == 0.0f && m_vTorque.z == 0.0f))
        {
            const float* r = &m_matCollider.right.x;
            float ltx, lty, ltz;
            UnTransform3x3(r, m_vTorque.x * dt, m_vTorque.y * dt, m_vTorque.z * dt, ltx, lty, ltz);

            float dwx, dwy, dwz;
            Transform3x3(r, ltx * m_vInvAngInertia.x, lty * m_vInvAngInertia.y, ltz * m_vInvAngInertia.z, dwx, dwy, dwz);

            outAngVel[0] = dwx;
            outAngVel[1] = dwy;
            outAngVel[2] = dwz;
            outAngVel[3] = 0.0f;
        }

        return outAngVel;
    }

    // 0x69FBC0 (vt[25], retn 8)
    void __thiscall phCollider::GetLocalAcceleration(const float* pos, float* outAccel)
    {
        const float rx = pos[0] - m_matCollider.pos.x;
        const float ry = pos[1] - m_matCollider.pos.y;
        const float rz = pos[2] - m_matCollider.pos.z;

        const float wx = m_vUnk120.x;
        const float wy = m_vUnk120.y;
        const float wz = m_vUnk120.z;

        float wrx, wry, wrz;
        CrossVec3(wx, wy, wz, rx, ry, rz, wrx, wry, wrz);

        float centX, centY, centZ;
        CrossVec3(wx, wy, wz, wrx, wry, wrz, centX, centY, centZ);

        outAccel[0] = centX + m_vForce.x * m_fInvMass;
        outAccel[1] = centY + m_vForce.y * m_fInvMass;
        outAccel[2] = centZ + m_vForce.z * m_fInvMass;

        float wLx, wLy, wLz;
        CrossVec3(wx, wy, wz, m_vUnk140.x, m_vUnk140.y, m_vUnk140.z, wLx, wLy, wLz);

        const float netTx = m_vTorque.x - wLx;
        const float netTy = m_vTorque.y - wLy;
        const float netTz = m_vTorque.z - wLz;

        const float* r = &m_matCollider.right.x;
        float ltx, lty, ltz;
        UnTransform3x3(r, netTx, netTy, netTz, ltx, lty, ltz);

        float ax, ay, az;
        Transform3x3(r, ltx * m_vInvAngInertia.x, lty * m_vInvAngInertia.y, ltz * m_vInvAngInertia.z, ax, ay, az);

        float arx, ary, arz;
        CrossVec3(ax, ay, az, rx, ry, rz, arx, ary, arz);

        outAccel[0] += arx;
        outAccel[1] += ary;
        outAccel[2] += arz;
    }

    // 0x69FF30 (vt[26], retn)
    void __thiscall phCollider::ApplyGravity()
    {
        static DWORD s_lastTick = 0;
        static int32 s_budget = 16;
        alignas(16) uint8 shadowBuf[sizeof(phCollider)];
        const bool doDiff = (reinterpret_cast<VoidThisFnT>(s_orig_69FF30) != nullptr) && (s_budget > 0)
                         && (m_vftable == reinterpret_cast<void**>(Core::Rebase(0x00EBBD14)))
                         && Core::Diff::ShouldRunThrottled(s_lastTick, 1000);
        if (doDiff)
        {
            std::memcpy(shadowBuf, this, sizeof(phCollider));
            reinterpret_cast<VoidThisFnT>(s_orig_69FF30)(reinterpret_cast<phCollider*>(shadowBuf));
        }

        const float gx = Core::StaticRef<float>(0x108D670);
        const float gy = Core::StaticRef<float>(0x108D674);
        const float gz = Core::StaticRef<float>(0x108D678);

        void* arch = *reinterpret_cast<void**>(reinterpret_cast<uint8*>(m_pInstance) + 0x04);
        void** archVt = *reinterpret_cast<void***>(arch);
        using GetGravFactorFn = float(__thiscall*)(void*);
        const float gravFactor = reinterpret_cast<GetGravFactorFn>(archVt[14])(arch);

        alignas(16) float force[4] = {
            (gx * gravFactor) * m_fMass,
            (gy * gravFactor) * m_fMass,
            (gz * gravFactor) * m_fMass,
            0.0f
        };

        using VecThisFn = void(__thiscall*)(phCollider*, const float*);
        reinterpret_cast<VecThisFn>(m_vftable[33])(this, force);

        if (doDiff)
        {
            Core::Diff::CompareDwords("phCollider::ApplyGravity", 0x69FF30, shadowBuf, this, sizeof(phCollider), s_budget);
        }
    }

    // 0x69FFE0 (vt[27], retn 4)
    void __thiscall phCollider::DampMotion(const float* timeStepVec)
    {
        static DWORD s_lastTick = 0;
        static int32 s_budget = 16;
        alignas(16) uint8 shadowBuf[sizeof(phCollider)];
        const bool doDiff = (reinterpret_cast<VecThisFnT>(s_orig_69FFE0) != nullptr) && (s_budget > 0)
                         && (m_vftable == reinterpret_cast<void**>(Core::Rebase(0x00EBBD14)))
                         && Core::Diff::ShouldRunThrottled(s_lastTick, 1000);
        if (doDiff)
        {
            std::memcpy(shadowBuf, this, sizeof(phCollider));
            reinterpret_cast<VecThisFnT>(s_orig_69FFE0)(reinterpret_cast<phCollider*>(shadowBuf), timeStepVec);
        }

        auto* arch = *reinterpret_cast<uint8**>(reinterpret_cast<uint8*>(m_pInstance) + 0x04);
        void** archVt = *reinterpret_cast<void***>(arch);
        using IsDampingFn = bool(__thiscall*)(void*);
        if (!reinterpret_cast<IsDampingFn>(archVt[20])(arch))
        {
            return;
        }

        const float* r = &m_matCollider.right.x;
        const auto* vecOne  = &Core::StaticRef<uint32>(0x199B9F0);
        const auto* vecZero = &Core::StaticRef<uint32>(0x18A8C60);

        alignas(16) float localVel[4]{};
        UnTransform3x3(r, m_vUnk110.x, m_vUnk110.y, m_vUnk110.z, localVel[0], localVel[1], localVel[2]);

        alignas(16) float invDtVec[4]{};
        Call_69B2F0(timeStepVec, invDtVec);

        const uint32* srcC = (arch[0xB0] != 0) ? vecOne : vecZero;
        const uint32* srcV = (arch[0xB1] != 0) ? vecOne : vecZero;
        const uint32* srcQ = (arch[0xB2] != 0) ? vecOne : vecZero;

        alignas(16) uint32 enableC[4] = { srcC[0], srcC[1], srcC[2], 0u };
        alignas(16) uint32 enableV[4] = { srcV[0], srcV[1], srcV[2], 0u };
        alignas(16) uint32 enableQ[4] = { srcQ[0], srcQ[1], srcQ[2], 0u };

        const auto* archLinC = reinterpret_cast<const float*>(arch + 0x50);
        const auto* archLinV = reinterpret_cast<const float*>(arch + 0x60);
        const auto* archLinQ = reinterpret_cast<const float*>(arch + 0x70);

        alignas(16) float dampC[4] = { archLinC[0], archLinC[1], archLinC[2], 0.0f };
        alignas(16) float dampV[4] = { archLinV[0], archLinV[1], archLinV[2], 0.0f };
        alignas(16) float dampQ[4] = { archLinQ[0], archLinQ[1], archLinQ[2], 0.0f };

        alignas(16) float linAccel[4]{};
        Call_69C110(timeStepVec, invDtVec,
                    reinterpret_cast<const float*>(enableC), dampC,
                    reinterpret_cast<const float*>(enableV), dampV,
                    reinterpret_cast<const float*>(enableQ), dampQ,
                    localVel, linAccel);

        alignas(16) float worldForce[4]{};
        Transform3x3(r, linAccel[0] * m_fMass, linAccel[1] * m_fMass, linAccel[2] * m_fMass,
                     worldForce[0], worldForce[1], worldForce[2]);

        using VecThisFn = void(__thiscall*)(phCollider*, const float*);
        reinterpret_cast<VecThisFn>(m_vftable[33])(this, worldForce);

        alignas(16) float localAngVel[4]{};
        UnTransform3x3(r, m_vUnk120.x, m_vUnk120.y, m_vUnk120.z, localAngVel[0], localAngVel[1], localAngVel[2]);

        const uint32* srcAC = (arch[0xB3] != 0) ? vecOne : vecZero;
        const uint32* srcAV = (arch[0xB4] != 0) ? vecOne : vecZero;
        const uint32* srcAQ = (arch[0xB5] != 0) ? vecOne : vecZero;

        alignas(16) uint32 enableAC[4] = { srcAC[0], srcAC[1], srcAC[2], srcAC[3] };
        alignas(16) uint32 enableAV[4] = { srcAV[0], srcAV[1], srcAV[2], srcAV[3] };
        alignas(16) uint32 enableAQ[4] = { srcAQ[0], srcAQ[1], srcAQ[2], srcAQ[3] };

        const auto* archAngC = reinterpret_cast<const float*>(arch + 0x80);
        const auto* archAngV = reinterpret_cast<const float*>(arch + 0x90);
        const auto* archAngQ = reinterpret_cast<const float*>(arch + 0xA0);

        alignas(16) float dampAC[4] = { archAngC[0], archAngC[1], archAngC[2], archAngC[3] };
        alignas(16) float dampAV[4] = { archAngV[0], archAngV[1], archAngV[2], archAngV[3] };
        alignas(16) float dampAQ[4] = { archAngQ[0], archAngQ[1], archAngQ[2], archAngQ[3] };

        alignas(16) float angAccel[4]{};
        Call_69C110(timeStepVec, invDtVec,
                    reinterpret_cast<const float*>(enableAC), dampAC,
                    reinterpret_cast<const float*>(enableAV), dampAV,
                    reinterpret_cast<const float*>(enableAQ), dampAQ,
                    localAngVel, angAccel);

        alignas(16) float worldTorque[4]{};
        Transform3x3(r,
                     angAccel[0] * m_vAngInertia.x,
                     angAccel[1] * m_vAngInertia.y,
                     angAccel[2] * m_vAngInertia.z,
                     worldTorque[0], worldTorque[1], worldTorque[2]);

        reinterpret_cast<VecThisFn>(m_vftable[34])(this, worldTorque);

        if (doDiff)
        {
            Core::Diff::CompareDwords("phCollider::DampMotion", 0x69FFE0, shadowBuf, this, sizeof(phCollider), s_budget);
        }
    }

    // 0x6A0760 (vt[28], retn 0Ch)
    void __thiscall phCollider::ApplyPush(const float* push, const float* /*pos*/, int32 /*component*/)
    {
        alignas(16) float clamped[4] = { push[0], push[1], push[2], 0.0f };
        Call_5E4600(clamped, Core::StaticRef<float>(0x108434C));

        const float dot = m_vUnk190.x * clamped[0] + m_vUnk190.y * clamped[1] + m_vUnk190.z * clamped[2];
        if (dot > Core::StaticRef<float>(0xE93B54))
        {
            const float magSq = m_vUnk190.x * m_vUnk190.x + m_vUnk190.y * m_vUnk190.y + m_vUnk190.z * m_vUnk190.z;
            const float scale = dot / magSq;
            clamped[0] -= m_vUnk190.x * scale;
            clamped[1] -= m_vUnk190.y * scale;
            clamped[2] -= m_vUnk190.z * scale;
        }

        m_vUnk190.x += clamped[0];
        m_vUnk190.y += clamped[1];
        m_vUnk190.z += clamped[2];
    }

    // 0x6A0890 (vt[29], retn 4)
    void __thiscall phCollider::ApplyTurn(const float* turn)
    {
        alignas(16) float clamped[4] = { turn[0], turn[1], turn[2], 0.0f };
        Call_5E4600(clamped, Core::StaticRef<float>(0x108434C));

        const float dot = m_vTurn.x * clamped[0] + m_vTurn.y * clamped[1] + m_vTurn.z * clamped[2];
        if (dot > Core::StaticRef<float>(0xE93B54))
        {
            const float magSq = m_vTurn.x * m_vTurn.x + m_vTurn.y * m_vTurn.y + m_vTurn.z * m_vTurn.z;
            const float scale = dot / magSq;
            clamped[0] -= m_vTurn.x * scale;
            clamped[1] -= m_vTurn.y * scale;
            clamped[2] -= m_vTurn.z * scale;
        }

        m_vTurn.x += clamped[0];
        m_vTurn.y += clamped[1];
        m_vTurn.z += clamped[2];
    }

    // 0x6A0A30 (vt[30], retn 4)
    void __thiscall phCollider::ApplyAngAccel(const float* angAccel)
    {
        alignas(16) float matI[16]{};
        using GetInertiaFn = void(__thiscall*)(phCollider*, float*, int32);
        reinterpret_cast<GetInertiaFn>(m_vftable[17])(this, matI, 0);

        alignas(16) float torque[4]{};
        Transform3x3(matI, angAccel[0], angAccel[1], angAccel[2], torque[0], torque[1], torque[2]);

        using VecThisFn = void(__thiscall*)(phCollider*, const float*);
        reinterpret_cast<VecThisFn>(m_vftable[34])(this, torque);
    }

    // 0x6A09C0 (vt[31], retn 8)
    void __thiscall phCollider::ApplyAngAccelAboutAxis(float angAccel, int32 axis)
    {
        const float scale = (&m_vAngInertia.x)[axis] * angAccel;
        const float* axisVec = (&m_matCollider.right.x) + axis * 4;

        alignas(16) float torque[4] = {
            axisVec[0] * scale,
            axisVec[1] * scale,
            axisVec[2] * scale,
            0.0f
        };

        using VecThisFn = void(__thiscall*)(phCollider*, const float*);
        reinterpret_cast<VecThisFn>(m_vftable[34])(this, torque);
    }

    // 0x6A10F0 (vt[32], retn 0Ch)
    void __thiscall phCollider::ApplyForce(const float* force, const float* pos, int32 component)
    {
        static DWORD s_lastTick = 0;
        static int32 s_budget = 16;
        Core::Diff::ShadowRunner<phCollider> diff;
        diff.Begin(this, reinterpret_cast<Vec3ApplyFnT>(s_orig_6A10F0), s_lastTick, s_budget, Core::Rebase(0x00EBBD14), force, pos, component);

        m_vForce.x += force[0];
        m_vForce.y += force[1];
        m_vForce.z += force[2];

        const float rx = pos[0] - m_matCollider.pos.x;
        const float ry = pos[1] - m_matCollider.pos.y;
        const float rz = pos[2] - m_matCollider.pos.z;

        float tx, ty, tz;
        CrossVec3(rx, ry, rz, force[0], force[1], force[2], tx, ty, tz);

        m_vTorque.x += tx;
        m_vTorque.y += ty;
        m_vTorque.z += tz;

        diff.End("phCollider::ApplyForce", 0x6A10F0, this, s_budget);
    }

    // 0x6A11F0 (vt[33], retn 4)
    void __thiscall phCollider::ApplyForceCenterOfMass(const float* force)
    {
        m_vForce.x += force[0];
        m_vForce.y += force[1];
        m_vForce.z += force[2];
    }

    // 0x6A1240 (vt[34], retn 4)
    void __thiscall phCollider::ApplyTorque(const float* torque)
    {
        m_vTorque.x += torque[0];
        m_vTorque.y += torque[1];
        m_vTorque.z += torque[2];
    }

    // 0x6A0B10 (vt[35], retn 10h)
    void __thiscall phCollider::ApplyImpulse(const float* impulse, const float* pos, int32 component, float breakScale)
    {
        static DWORD s_lastTick = 0;
        static int32 s_budget = 16;
        Core::Diff::ShadowRunner<phCollider> diff;
        diff.Begin(this, reinterpret_cast<ImpApplyFnT>(s_orig_6A0B10), s_lastTick, s_budget, Core::Rebase(0x00EBBD14), impulse, pos, component, breakScale);

        m_vImpulse.x += impulse[0];
        m_vImpulse.y += impulse[1];
        m_vImpulse.z += impulse[2];

        const float rx = pos[0] - m_matCollider.pos.x;
        const float ry = pos[1] - m_matCollider.pos.y;
        const float rz = pos[2] - m_matCollider.pos.z;

        float ax, ay, az;
        CrossVec3(rx, ry, rz, impulse[0], impulse[1], impulse[2], ax, ay, az);

        m_vAngImpulse.x += ax;
        m_vAngImpulse.y += ay;
        m_vAngImpulse.z += az;

        diff.End("phCollider::ApplyImpulse", 0x6A0B10, this, s_budget);
    }

    // 0x6A0F90 (vt[36], retn 4)
    void __thiscall phCollider::ApplyImpulseCenterOfMass(const float* impulse)
    {
        m_vImpulse.x += impulse[0];
        m_vImpulse.y += impulse[1];
        m_vImpulse.z += impulse[2];
    }

    // 0x6A0C10 (vt[37], retn 10h)
    void __thiscall phCollider::ApplyPushFromImpulse(const float* timeStepVec, const float* impulse, const float* pos, int32 /*component*/)
    {
        alignas(16) float invI[16]{};
        using GetInvInertiaFn = void(__thiscall*)(phCollider*, float*, int32);
        reinterpret_cast<GetInvInertiaFn>(m_vftable[18])(this, invI, 0);

        alignas(16) float push[4] = {
            (timeStepVec[0] * m_fInvMass) * impulse[0],
            (timeStepVec[1] * m_fInvMass) * impulse[1],
            (timeStepVec[2] * m_fInvMass) * impulse[2],
            0.0f
        };
        Call_5E4600(push, Core::StaticRef<float>(0x108434C));

        m_vUnk190.x += push[0];
        m_vUnk190.y += push[1];
        m_vUnk190.z += push[2];

        const float rx = pos[0] - m_matCollider.pos.x;
        const float ry = pos[1] - m_matCollider.pos.y;
        const float rz = pos[2] - m_matCollider.pos.z;

        float ax, ay, az;
        CrossVec3(rx, ry, rz, impulse[0], impulse[1], impulse[2], ax, ay, az);

        float dwx, dwy, dwz;
        Transform3x3(invI, ax, ay, az, dwx, dwy, dwz);

        alignas(16) float turn[4] = {
            timeStepVec[0] * dwx,
            timeStepVec[1] * dwy,
            timeStepVec[2] * dwz,
            0.0f
        };
        Call_5E4600(turn, Core::StaticRef<float>(0x108434C));

        m_vTurn.x += turn[0];
        m_vTurn.y += turn[1];
        m_vTurn.z += turn[2];
    }

    // 0x6A0E50 (vt[38], retn 0Ch)
    void __thiscall phCollider::ApplyTurnFromAngImpulse(const float* timeStepVec, const float* angImpulse, int32 /*component*/)
    {
        alignas(16) float invI[16]{};
        using GetInvInertiaFn = void(__thiscall*)(phCollider*, float*, int32);
        reinterpret_cast<GetInvInertiaFn>(m_vftable[18])(this, invI, 0);

        float dwx, dwy, dwz;
        Transform3x3(invI, angImpulse[0], angImpulse[1], angImpulse[2], dwx, dwy, dwz);

        alignas(16) float turn[4] = {
            timeStepVec[0] * dwx,
            timeStepVec[1] * dwy,
            timeStepVec[2] * dwz,
            0.0f
        };
        Call_5E4600(turn, Core::StaticRef<float>(0x108434C));

        m_vTurn.x += turn[0];
        m_vTurn.y += turn[1];
        m_vTurn.z += turn[2];
    }

    // 0x6A0FE0 (vt[39], retn 8)
    void __thiscall phCollider::ApplyAngImpulse(const float* angImpulse, int32 /*component*/)
    {
        m_vAngImpulse.x += angImpulse[0];
        m_vAngImpulse.y += angImpulse[1];
        m_vAngImpulse.z += angImpulse[2];
    }

    // 0x69C0B0 (vt[41], retn 8)
    void __thiscall phCollider::GetTotalAppliedImpulse(float dt, float* outImpulse)
    {
        outImpulse[0] = m_vForce.x * dt + m_vImpulse.x;
        outImpulse[1] = m_vForce.y * dt + m_vImpulse.y;
        outImpulse[2] = m_vForce.z * dt + m_vImpulse.z;
    }

    // 0x6A1290 (vt[42], retn 4)
    void __thiscall phCollider::SetVelocity(const float* vel)
    {
        m_vUnk110.x = vel[0];
        m_vUnk110.y = vel[1];
        m_vUnk110.z = vel[2];

        m_vUnk130.x = m_vUnk110.x * m_fMass;
        m_vUnk130.y = m_vUnk110.y * m_fMass;
        m_vUnk130.z = m_vUnk110.z * m_fMass;
    }

    // 0x6A1300 (vt[43], retn 4)
    void __thiscall phCollider::SetMomentum(const float* momentum)
    {
        m_vUnk130.x = momentum[0];
        m_vUnk130.y = momentum[1];
        m_vUnk130.z = momentum[2];

        using VoidThisFn = void(__thiscall*)(phCollider*);
        reinterpret_cast<VoidThisFn>(m_vftable[46])(this);
    }

    // 0x6A1330 (vt[44], retn 4)
    void __thiscall phCollider::SetAngVelocity(const float* angVel)
    {
        m_vUnk120.x = angVel[0];
        m_vUnk120.y = angVel[1];
        m_vUnk120.z = angVel[2];

        alignas(16) float matI[16]{};
        using GetInertiaFn = void(__thiscall*)(phCollider*, float*, int32);
        reinterpret_cast<GetInertiaFn>(m_vftable[17])(this, matI, 0);

        Transform3x3(matI, m_vUnk120.x, m_vUnk120.y, m_vUnk120.z, m_vUnk140.x, m_vUnk140.y, m_vUnk140.z);
        m_fPad14C = 0.0f;
    }

    // 0x6A1420 (vt[45], retn 4)
    void __thiscall phCollider::SetAngMomentum(const float* angMomentum)
    {
        m_vUnk140.x = angMomentum[0];
        m_vUnk140.y = angMomentum[1];
        m_vUnk140.z = angMomentum[2];

        using VoidThisFn = void(__thiscall*)(phCollider*);
        reinterpret_cast<VoidThisFn>(m_vftable[47])(this);
    }

    // 0x6A1450 (vt[46], retn)
    void __thiscall phCollider::UpdateVelocityFromMomentum()
    {
        static DWORD s_lastTick = 0;
        static int32 s_budget = 16;
        Core::Diff::ShadowRunner<phCollider> diff;
        diff.Begin(this, reinterpret_cast<VoidThisFnT>(s_orig_6A1450), s_lastTick, s_budget, Core::Rebase(0x00EBBD14));

        m_vUnk110.x = m_vUnk130.x * m_fInvMass;
        m_vUnk110.y = m_vUnk130.y * m_fInvMass;
        m_vUnk110.z = m_vUnk130.z * m_fInvMass;
        ClampLinearVelocity(this);

        diff.End("phCollider::UpdateVelFromMom", 0x6A1450, this, s_budget);
    }

    // 0x6A14A0 (vt[47], retn)
    void __thiscall phCollider::UpdateAngVelocityFromAngMomentum()
    {
        static DWORD s_lastTick = 0;
        static int32 s_budget = 16;
        Core::Diff::ShadowRunner<phCollider> diff;
        diff.Begin(this, reinterpret_cast<VoidThisFnT>(s_orig_6A14A0), s_lastTick, s_budget, Core::Rebase(0x00EBBD14));

        const float* r = &m_matCollider.right.x;
        float lx, ly, lz;
        UnTransform3x3(r, m_vUnk140.x, m_vUnk140.y, m_vUnk140.z, lx, ly, lz);

        Transform3x3(r,
                     lx * m_vInvAngInertia.x,
                     ly * m_vInvAngInertia.y,
                     lz * m_vInvAngInertia.z,
                     m_vUnk120.x, m_vUnk120.y, m_vUnk120.z);
        m_fPad12C = 0.0f;
        ClampAngularVelocity(this);

        diff.End("phCollider::UpdateAngVelFromAngMom", 0x6A14A0, this, s_budget);
    }

    // 0x5FDCD0 (vt[48], retn) — 3-byte shared COMDAT stub, patched via vtable slot 48
    bool __thiscall phCollider::IsArticulated()
    {
        return false;
    }

    // 0x6A1620 (vt[49], retn)
    // 0x6A1620 (vt[49], retn) — raw row0 (+0xD0), row1 (+0xE0), row2 (+0xF0)
    bool __thiscall phCollider::NormalizeMatrix()
    {
        static DWORD s_lastTick = 0;
        static int32 s_budget = 16;
        Core::Diff::ShadowRunner<phCollider> diff;
        diff.Begin(this, reinterpret_cast<BoolThisFnT>(s_orig_6A1620), s_lastTick, s_budget, Core::Rebase(0x00EBBD14));

        float* m = &m_matCollider.right.x;
        float* row0 = m + 0;
        float* row1 = m + 4;
        float* row2 = m + 8;

        const bool r0Zero = (row0[0] == 0.0f && row0[1] == 0.0f && row0[2] == 0.0f);
        const bool r1Zero = (row1[0] == 0.0f && row1[1] == 0.0f && row1[2] == 0.0f);
        const bool r2Zero = (row2[0] == 0.0f && row2[1] == 0.0f && row2[2] == 0.0f);

        if (!r0Zero && !r1Zero && !r2Zero)
        {
            Core::Hook::CallMethod<void>(0x42F5D0, row1);

            CrossVec3(row0[0], row0[1], row0[2],
                      row1[0], row1[1], row1[2],
                      row2[0], row2[1], row2[2]);

            Core::Hook::CallMethod<void>(0x42F5D0, row2);

            CrossVec3(row1[0], row1[1], row1[2],
                      row2[0], row2[1], row2[2],
                      row0[0], row0[1], row0[2]);
        }
        else
        {
            const float one = Core::StaticRef<float>(0xE93650);
            row0[0] = one;  row0[1] = 0.0f; row0[2] = 0.0f;
            row1[0] = 0.0f; row1[1] = one;  row1[2] = 0.0f;
            row2[0] = 0.0f; row2[1] = 0.0f; row2[2] = one;
        }

        Core::Hook::CallMethod<void>(0x69EA70, this);

        uint32& seed  = Core::StaticRef<uint32>(0x108BCA0);
        uint32& carry = Core::StaticRef<uint32>(0x108BCA4);
        const uint64 prod = static_cast<uint64>(seed) * 0x5CDCFAA7ull + static_cast<uint64>(carry);
        seed  = static_cast<uint32>(prod);
        carry = static_cast<uint32>(prod >> 32);
        m_nOrthonormalizeCount = static_cast<int32>(seed & 0x7FFFFFFFu) % 16;

        diff.End("phCollider::NormalizeMatrix", 0x6A1620, this, s_budget);
        return true;
    }
}
