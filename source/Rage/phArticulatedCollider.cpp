#include "StdInc.h"
#include "Rage/phArticulatedCollider.h"
#include "Core/Hook.h"
#include "Core/LtcgThunk.h"
#include "Core/Log.h"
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

    void FreeArticulatedArray(rage::phArticulatedArray& arr)
    {
        if (arr.m_nCapacity != 0 && arr.m_pData != nullptr)
        {
            RageFree(arr.m_pData);
        }
    }

    // 0x43B510 (__thiscall)
    int32 FindFixupIndex(uintptr_t fixupTable, uintptr_t addr)
    {
        const auto* table = reinterpret_cast<const uint32*>(fixupTable);
        const int32 count = static_cast<int32>(table[384]);
        for (int32 i = 0; i < count; ++i)
        {
            if (addr >= table[i] && addr < table[i + 128])
            {
                return i;
            }
        }
        return -1;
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

    inline void CrossVec3(float ax, float ay, float az, float bx, float by, float bz, float& ox, float& oy, float& oz)
    {
        ox = ay * bz - az * by;
        oy = az * bx - ax * bz;
        oz = ax * by - ay * bx;
    }

    inline void Transform3x3(const float* m, float vx, float vy, float vz, float& ox, float& oy, float& oz)
    {
        ox = m[0] * vx + m[4] * vy + m[8]  * vz;
        oy = m[1] * vx + m[5] * vy + m[9]  * vz;
        oz = m[2] * vx + m[6] * vy + m[10] * vz;
    }

    inline void UnTransform3x3(const float* m, float vx, float vy, float vz, float& ox, float& oy, float& oz)
    {
        ox = m[0] * vx + m[1] * vy + m[2]  * vz;
        oy = m[4] * vx + m[5] * vy + m[6]  * vz;
        oz = m[8] * vx + m[9] * vy + m[10] * vz;
    }

    inline void ComputeSweptOBB(
        const float* curMat,
        const float* lastMat,
        const float* localCenter,
        const float* localHalfExt,
        float* outSweptMat,
        float* outSweptHalfExt)
    {
        const float half = Core::StaticRef<float>(0xE03490);

        alignas(16) float relMat[16]{};
        Core::Hook::CallMethod<void>(0x516970, relMat, lastMat, curMat);

        const float cx = localCenter[0];
        const float cy = localCenter[1];
        const float cz = localCenter[2];
        const float hx = localHalfExt[0];
        const float hy = localHalfExt[1];
        const float hz = localHalfExt[2];

        const float lcX = relMat[0] * cx + relMat[4] * cy + relMat[8]  * cz + relMat[12];
        const float lcY = relMat[1] * cx + relMat[5] * cy + relMat[9]  * cz + relMat[13];
        const float lcZ = relMat[2] * cx + relMat[6] * cy + relMat[10] * cz + relMat[14];

        const float leX = MaskAbsFloat(relMat[0]) * hx + MaskAbsFloat(relMat[4]) * hy + MaskAbsFloat(relMat[8])  * hz;
        const float leY = MaskAbsFloat(relMat[1]) * hx + MaskAbsFloat(relMat[5]) * hy + MaskAbsFloat(relMat[9])  * hz;
        const float leZ = MaskAbsFloat(relMat[2]) * hx + MaskAbsFloat(relMat[6]) * hy + MaskAbsFloat(relMat[10]) * hz;

        const float curMinX = cx - hx, curMaxX = cx + hx;
        const float curMinY = cy - hy, curMaxY = cy + hy;
        const float curMinZ = cz - hz, curMaxZ = cz + hz;

        const float lastMinX = lcX - leX, lastMaxX = lcX + leX;
        const float lastMinY = lcY - leY, lastMaxY = lcY + leY;
        const float lastMinZ = lcZ - leZ, lastMaxZ = lcZ + leZ;

        const float minX = (lastMinX > curMinX) ? curMinX : lastMinX;
        const float minY = (lastMinY > curMinY) ? curMinY : lastMinY;
        const float minZ = (lastMinZ > curMinZ) ? curMinZ : lastMinZ;

        const float maxX = (curMaxX > lastMaxX) ? curMaxX : lastMaxX;
        const float maxY = (curMaxY > lastMaxY) ? curMaxY : lastMaxY;
        const float maxZ = (curMaxZ > lastMaxZ) ? curMaxZ : lastMaxZ;

        const float newCx = (maxX + minX) * half;
        const float newCy = (maxY + minY) * half;
        const float newCz = (maxZ + minZ) * half;

        outSweptHalfExt[0] = maxX - newCx;
        outSweptHalfExt[1] = maxY - newCy;
        outSweptHalfExt[2] = maxZ - newCz;

        outSweptMat[0]  = curMat[0];  outSweptMat[1]  = curMat[1];  outSweptMat[2]  = curMat[2];  outSweptMat[3]  = 0.0f;
        outSweptMat[4]  = curMat[4];  outSweptMat[5]  = curMat[5];  outSweptMat[6]  = curMat[6];  outSweptMat[7]  = 0.0f;
        outSweptMat[8]  = curMat[8];  outSweptMat[9]  = curMat[9];  outSweptMat[10] = curMat[10]; outSweptMat[11] = 0.0f;
        outSweptMat[12] = curMat[0] * newCx + curMat[4] * newCy + curMat[8]  * newCz + curMat[12];
        outSweptMat[13] = curMat[1] * newCx + curMat[5] * newCy + curMat[9]  * newCz + curMat[13];
        outSweptMat[14] = curMat[2] * newCx + curMat[6] * newCy + curMat[10] * newCz + curMat[14];
        outSweptMat[15] = 0.0f;
    }

    // LTCG __usercall / __fastcall wrappers (MSVC 32-bit x86)
    // 0x6EEE10: void __fastcall(void* collider@<ecx>, void* body@<edx>)
    inline void Call_6EEE10(void* collider, void* body)
    {
        using Fn = void(__fastcall*)(void*, void*);
        reinterpret_cast<Fn>(Core::Rebase(0x6EEE10))(collider, body);
    }

    // 0x6F14C0: void __fastcall(const float* matCollider@<ecx>, void* body@<edx>)
    inline void Call_6F14C0(const float* matCollider, void* body)
    {
        using Fn = void(__fastcall*)(const float*, void*);
        reinterpret_cast<Fn>(Core::Rebase(0x6F14C0))(matCollider, body);
    }

    // Pre-rebased LTCG __usercall naked bridges (MSVC 32-bit x86)
    static uintptr_t s_pfn_5D8A60 = 0;
    static uintptr_t s_pfn_6EEC60 = 0;
    static uintptr_t s_pfn_6EF8E0 = 0;
    static uintptr_t s_pfn_6EF940 = 0;
    static uintptr_t s_pfn_6EFFB0 = 0;
    static uintptr_t s_pfn_6F0680 = 0;
    static uintptr_t s_pfn_6F0CA0 = 0;
    static uintptr_t s_pfn_6F0D10 = 0;
    static uintptr_t s_pfn_6F1300 = 0;
    static uintptr_t s_pfn_6F3840 = 0;
    static uintptr_t s_pfn_6F4770 = 0;
    static uintptr_t s_pfn_6F47F0 = 0;
    static uintptr_t s_pfn_6F4DC0 = 0;
    static uintptr_t s_pfn_6F5120 = 0;
    static uintptr_t s_pfn_6F51F0 = 0;
    static uintptr_t s_pfn_700B30 = 0;
    static uintptr_t s_pfn_701260 = 0;
    static uintptr_t s_pfn_713260 = 0;
    static uintptr_t s_pfn_6957F0 = 0;
    static uintptr_t s_pfn_697380 = 0;
    static uintptr_t s_pfn_7340E0 = 0;

    void InitArticulatedCallTargets()
    {
        s_pfn_5D8A60 = Core::Rebase(0x5D8A60);
        s_pfn_6EEC60 = Core::Rebase(0x6EEC60);
        s_pfn_6EF8E0 = Core::Rebase(0x6EF8E0);
        s_pfn_6EF940 = Core::Rebase(0x6EF940);
        s_pfn_6EFFB0 = Core::Rebase(0x6EFFB0);
        s_pfn_6F0680 = Core::Rebase(0x6F0680);
        s_pfn_6F0CA0 = Core::Rebase(0x6F0CA0);
        s_pfn_6F0D10 = Core::Rebase(0x6F0D10);
        s_pfn_6F1300 = Core::Rebase(0x6F1300);
        s_pfn_6F3840 = Core::Rebase(0x6F3840);
        s_pfn_6F4770 = Core::Rebase(0x6F4770);
        s_pfn_6F47F0 = Core::Rebase(0x6F47F0);
        s_pfn_6F4DC0 = Core::Rebase(0x6F4DC0);
        s_pfn_6F5120 = Core::Rebase(0x6F5120);
        s_pfn_6F51F0 = Core::Rebase(0x6F51F0);
        s_pfn_700B30 = Core::Rebase(0x700B30);
        s_pfn_701260 = Core::Rebase(0x701260);
        s_pfn_713260 = Core::Rebase(0x713260);
        s_pfn_6957F0 = Core::Rebase(0x6957F0);
        s_pfn_697380 = Core::Rebase(0x697380);
        s_pfn_7340E0 = Core::Rebase(0x7340E0);
    }

    // 0x5D8A60: edi = body, esi = ecx = collider, retn
    __declspec(naked) void __cdecl Call_5D8A60(void* /*body*/, void* /*collider*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            mov  edi, [ebp+8]
            mov  esi, [ebp+12]
            mov  ecx, esi
            call dword ptr [s_pfn_5D8A60]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x6EEC60: eax = body, esi = collider, stack[0] = body, callee cleans 4
    __declspec(naked) void __cdecl Call_6EEC60(void* /*body*/, void* /*collider*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            mov  esi, [ebp+12]
            mov  eax, [ebp+8]
            push eax
            call dword ptr [s_pfn_6EEC60]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x6F0680: edi = body, esi = ecx = collider, xmm0 = 0.0f, retn
    __declspec(naked) void __cdecl Call_6F0680(void* /*body*/, void* /*collider*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            xorps xmm0, xmm0
            mov  edi, [ebp+8]
            mov  esi, [ebp+12]
            mov  ecx, esi
            call dword ptr [s_pfn_6F0680]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x6EF8E0: eax = body, esi = collider, stack = (body, maxSpd, maxAng), callee cleans 12
    __declspec(naked) void __cdecl Call_6EF8E0(void* /*body*/, float /*maxSpd*/, float /*maxAng*/, void* /*collider*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            mov  esi, [ebp+20]
            push dword ptr [ebp+16]
            push dword ptr [ebp+12]
            mov  eax, [ebp+8]
            push eax
            call dword ptr [s_pfn_6EF8E0]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x6EF940: ecx = body, esi = collider, xmm2 = dt, stack[0] = body, callee cleans 4
    __declspec(naked) void __cdecl Call_6EF940(void* /*body*/, float /*dt*/, void* /*collider*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            mov  esi, [ebp+16]
            mov  ecx, [ebp+8]
            movss xmm2, dword ptr [ebp+12]
            push ecx
            call dword ptr [s_pfn_6EF940]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x6EFFB0: cl = flag, eax = body, esi = collider, stack = (body, dt), callee cleans 8
    __declspec(naked) void __cdecl Call_6EFFB0(uint8 /*flag*/, void* /*body*/, float /*dt*/, void* /*collider*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            mov  esi, [ebp+20]
            push dword ptr [ebp+16]
            mov  eax, [ebp+12]
            push eax
            movzx ecx, byte ptr [ebp+8]
            call dword ptr [s_pfn_6EFFB0]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x6F0CA0: eax = body, ecx = collider, stack[0] = dt, callee cleans 4
    __declspec(naked) void __cdecl Call_6F0CA0(void* /*body*/, float /*dt*/, void* /*collider*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            push dword ptr [ebp+12]
            mov  eax, [ebp+8]
            mov  ecx, [ebp+16]
            call dword ptr [s_pfn_6F0CA0]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x6F0D10: ecx = body, esi = collider, stack = (body, dt), callee cleans 8
    __declspec(naked) void __cdecl Call_6F0D10(void* /*body*/, float /*dt*/, void* /*collider*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            mov  esi, [ebp+16]
            push dword ptr [ebp+12]
            mov  ecx, [ebp+8]
            push ecx
            call dword ptr [s_pfn_6F0D10]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x6F4770: edx = body, esi = collider, stack[0] = body, callee cleans 4
    __declspec(naked) void __cdecl Call_6F4770(void* /*body*/, void* /*collider*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            mov  esi, [ebp+12]
            mov  edx, [ebp+8]
            push edx
            call dword ptr [s_pfn_6F4770]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x701260: esi = collider, stack[0] = collider, callee cleans 4
    __declspec(naked) void __cdecl Call_701260(void* /*collider*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            mov  esi, [ebp+8]
            push esi
            call dword ptr [s_pfn_701260]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x700B30: esi = collider, retn
    __declspec(naked) void __cdecl Call_700B30(void* /*collider*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            mov  esi, [ebp+8]
            call dword ptr [s_pfn_700B30]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x713260: edi = link, retn
    __declspec(naked) void __cdecl Call_713260(void* /*link*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            mov  edi, [ebp+8]
            call dword ptr [s_pfn_713260]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x6957F0: esi = mgr, eax = entry, retn
    __declspec(naked) void __cdecl Call_6957F0(void* /*mgr*/, void* /*entry*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            mov  esi, [ebp+8]
            mov  eax, [ebp+12]
            call dword ptr [s_pfn_6957F0]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x697380: eax = mgr, stack[0] = flag, returns void* in EAX, callee cleans 4
    __declspec(naked) void* __cdecl Call_697380(void* /*mgr*/, uint32 /*flag*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            push dword ptr [ebp+12]
            mov  eax, [ebp+8]
            call dword ptr [s_pfn_697380]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x7340E0: eax = input, stack[0] = manifold, caller cleans 4
    __declspec(naked) void __cdecl Call_7340E0(void* /*input*/, void* /*manifold*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            push dword ptr [ebp+12]
            mov  eax, [ebp+8]
            call dword ptr [s_pfn_7340E0]
            add  esp, 4
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x6F1300: eax = turn, ecx = collider, stack[0] = body, callee cleans 4
    __declspec(naked) void __cdecl Call_6F1300(const float* /*turn*/, void* /*body*/, void* /*collider*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            push dword ptr [ebp+12]
            mov  eax, [ebp+8]
            mov  ecx, [ebp+16]
            call dword ptr [s_pfn_6F1300]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x6F3840: eax = relPos, ecx = linkIdx, esi = outMat, stack[0] = body, callee cleans 4
    __declspec(naked) void __cdecl Call_6F3840(const float* /*relPos*/, int32 /*linkIdx*/, float* /*outMat*/, void* /*body*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            push dword ptr [ebp+20]
            mov  eax, [ebp+8]
            mov  ecx, [ebp+12]
            mov  esi, [ebp+16]
            call dword ptr [s_pfn_6F3840]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x6F47F0: eax = relPos, ecx = linkIdx, esi = outMat, stack[0] = body, callee cleans 4
    __declspec(naked) void __cdecl Call_6F47F0(const float* /*relPos*/, int32 /*linkIdx*/, float* /*outMat*/, void* /*body*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            push dword ptr [ebp+20]
            mov  eax, [ebp+8]
            mov  ecx, [ebp+12]
            mov  esi, [ebp+16]
            call dword ptr [s_pfn_6F47F0]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x6F4DC0: ecx = body, edx = link1, esi = outMat, edi = relPos2, stack = (body, link1, relPos1, link2), callee cleans 16
    __declspec(naked) void __cdecl Call_6F4DC0(
        float* /*outMat*/,
        const float* /*relPos2*/,
        void* /*body*/,
        int32 /*link1*/,
        const float* /*relPos1*/,
        int32 /*link2*/)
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
            mov  edx, [ebp+20]
            push edx
            mov  ecx, [ebp+16]
            push ecx
            mov  esi, [ebp+8]
            mov  edi, [ebp+12]
            call dword ptr [s_pfn_6F4DC0]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x6F5120: eax = vel, ecx = body, stack[0] = body, callee cleans 4
    __declspec(naked) void __cdecl Call_6F5120(const float* /*vel*/, void* /*body*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            mov  ecx, [ebp+12]
            push ecx
            mov  eax, [ebp+8]
            call dword ptr [s_pfn_6F5120]
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    // 0x6F51F0: eax = angVel, ecx = body, stack[0] = body, callee cleans 4
    __declspec(naked) void __cdecl Call_6F51F0(const float* /*angVel*/, void* /*body*/)
    {
        __asm
        {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi
            mov  ecx, [ebp+12]
            push ecx
            mov  eax, [ebp+8]
            call dword ptr [s_pfn_6F51F0]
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
    DEFINE_LTCG_FULL_THUNK(6FE9B0, 1, INT)
    DEFINE_LTCG_FULL_THUNK(6FEB70, 1, INT)
    DEFINE_LTCG_FULL_THUNK(7029D0, 2, INT)
    DEFINE_LTCG_FULL_THUNK(702A60, 2, INT)
    DEFINE_LTCG_FULL_THUNK(6FEB40, 2, INT)
    DEFINE_LTCG_FULL_THUNK(6FEE00, 0, VOID)
    DEFINE_LTCG_FULL_THUNK(6FEE70, 0, VOID)
    DEFINE_LTCG_FULL_THUNK(6FEEF0, 0, VOID)
    DEFINE_LTCG_FULL_THUNK(6FEF00, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(6FEF80, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(700740, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(7007E0, 0, VOID)
    DEFINE_LTCG_FULL_THUNK(700E30, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(61D1A0, 3, VOID)
    DEFINE_LTCG_FULL_THUNK(700E10, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(702500, 1, FLOAT)
    DEFINE_LTCG_FULL_THUNK(702AF0, 6, VOID)
    DEFINE_LTCG_FULL_THUNK(59BA00, 2, VOID)
    DEFINE_LTCG_FULL_THUNK(702BA0, 3, VOID)
    DEFINE_LTCG_FULL_THUNK(702CA0, 4, INT)
    DEFINE_LTCG_FULL_THUNK(702D80, 3, INT)
    DEFINE_LTCG_FULL_THUNK(701480, 0, VOID)
    DEFINE_LTCG_FULL_THUNK(7014B0, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(7023A0, 3, VOID)
    DEFINE_LTCG_FULL_THUNK(7023B0, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(7023D0, 2, VOID)
    DEFINE_LTCG_FULL_THUNK(702020, 3, VOID)
    DEFINE_LTCG_FULL_THUNK(702150, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(702350, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(701EF0, 4, VOID)
    DEFINE_LTCG_FULL_THUNK(702250, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(701050, 4, VOID)
    DEFINE_LTCG_FULL_THUNK(701080, 3, VOID)
    DEFINE_LTCG_FULL_THUNK(7010A0, 2, VOID)
    DEFINE_LTCG_FULL_THUNK(701120, 2, VOID)
    DEFINE_LTCG_FULL_THUNK(702DE0, 2, VOID)
    DEFINE_LTCG_FULL_THUNK(701DB0, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(701E20, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(701E70, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(701EA0, 1, VOID)
    DEFINE_LTCG_FULL_THUNK(702F20, 0, BOOL)
    DEFINE_LTCG_FULL_THUNK(7028C0, 5, VOID)
    DEFINE_LTCG_FULL_THUNK(702820, 3, VOID)

    void phArticulatedCollider::InitCallTargetsOnly()
    {
        InitArticulatedCallTargets();
    }

    void phArticulatedCollider::InjectHooks()
    {
        InitArticulatedCallTargets();

        INSTALL_LTCG_HOOK(0x6FE9B0, 6FE9B0, &phArticulatedCollider::DeletingDtor, "phArticulatedCollider::DeletingDtor");
        INSTALL_LTCG_HOOK(0x6FEB70, 6FEB70, &phArticulatedCollider::FixupInstance, "phArticulatedCollider::FixupInstance");
        INSTALL_LTCG_HOOK(0x7029D0, 7029D0, &phArticulatedCollider::GetMatrix3x3_7029D0, "phArticulatedCollider::GetMatrix3x3_7029D0");
        INSTALL_LTCG_HOOK(0x702A60, 702A60, &phArticulatedCollider::GetMatrix3x3_702A60, "phArticulatedCollider::GetMatrix3x3_702A60");
        INSTALL_LTCG_HOOK(0x6FEB40, 6FEB40, &phArticulatedCollider::Init, "phArticulatedCollider::Init");
        INSTALL_LTCG_HOOK(0x6FEE00, 6FEE00, &phArticulatedCollider::Reset, "phArticulatedCollider::Reset");
        INSTALL_LTCG_HOOK(0x6FEE70, 6FEE70, &phArticulatedCollider::Freeze, "phArticulatedCollider::Freeze");
        INSTALL_LTCG_HOOK(0x6FEEF0, 6FEEF0, &phArticulatedCollider::ZeroForces, "phArticulatedCollider::ZeroForces");
        INSTALL_LTCG_HOOK(0x6FEF00, 6FEF00, &phArticulatedCollider::Update, "phArticulatedCollider::Update");
        INSTALL_LTCG_HOOK(0x6FEF80, 6FEF80, &phArticulatedCollider::SelfCollision, "phArticulatedCollider::SelfCollision");
        INSTALL_LTCG_HOOK(0x700740, 700740, &phArticulatedCollider::UpdatePositionFromVelocity, "phArticulatedCollider::UpdatePositionFromVelocity");
        INSTALL_LTCG_HOOK(0x7007E0, 7007E0, &phArticulatedCollider::SetColliderMatrixFromInstance, "phArticulatedCollider::SetColliderMatrixFromInstance");
        INSTALL_LTCG_HOOK(0x700E30, 700E30, &phArticulatedCollider::UpdateVelocity, "phArticulatedCollider::UpdateVelocity");
        INSTALL_LTCG_VTABLE_HOOK(0xEBC78C, 12, 0x61D1A0, 61D1A0, &phArticulatedCollider::ApplyInternalForce, "phArticulatedCollider::ApplyInternalForce");
        INSTALL_LTCG_HOOK(0x700E10, 700E10, &phArticulatedCollider::UpdateVelocityFromImpulse, "phArticulatedCollider::UpdateVelocityFromImpulse");
        INSTALL_LTCG_HOOK(0x702500, 702500, &phArticulatedCollider::GetTotalInternalMotion, "phArticulatedCollider::GetTotalInternalMotion");
        INSTALL_LTCG_HOOK(0x702AF0, 702AF0, &phArticulatedCollider::GetInverseMassMatrix, "phArticulatedCollider::GetInverseMassMatrix");
        INSTALL_LTCG_VTABLE_HOOK(0xEBC78C, 21, 0x59BA00, 59BA00, &phArticulatedCollider::GetInverseTorqueMatrix, "phArticulatedCollider::GetInverseTorqueMatrix");
        INSTALL_LTCG_HOOK(0x702BA0, 702BA0, &phArticulatedCollider::GetLocalVelocity, "phArticulatedCollider::GetLocalVelocity");
        INSTALL_LTCG_HOOK(0x702CA0, 702CA0, &phArticulatedCollider::GetLocalVelocityFromForce, "phArticulatedCollider::GetLocalVelocityFromForce");
        INSTALL_LTCG_HOOK(0x702D80, 702D80, &phArticulatedCollider::GetAngVelocityFromTorque, "phArticulatedCollider::GetAngVelocityFromTorque");
        INSTALL_LTCG_HOOK(0x701480, 701480, &phArticulatedCollider::ApplyGravity, "phArticulatedCollider::ApplyGravity");
        INSTALL_LTCG_HOOK(0x7014B0, 7014B0, &phArticulatedCollider::DampMotion, "phArticulatedCollider::DampMotion");
        INSTALL_LTCG_VTABLE_HOOK(0xEBC78C, 28, 0x7023A0, 7023A0, &phArticulatedCollider::ApplyPush, "phArticulatedCollider::ApplyPush");
        INSTALL_LTCG_HOOK(0x7023B0, 7023B0, &phArticulatedCollider::ApplyTurn, "phArticulatedCollider::ApplyTurn");
        INSTALL_LTCG_HOOK(0x7023D0, 7023D0, &phArticulatedCollider::ApplyAngAccelAboutAxis, "phArticulatedCollider::ApplyAngAccelAboutAxis");
        INSTALL_LTCG_HOOK(0x702020, 702020, &phArticulatedCollider::ApplyForce, "phArticulatedCollider::ApplyForce");
        INSTALL_LTCG_HOOK(0x702150, 702150, &phArticulatedCollider::ApplyForceCenterOfMass, "phArticulatedCollider::ApplyForceCenterOfMass");
        INSTALL_LTCG_HOOK(0x702350, 702350, &phArticulatedCollider::ApplyTorque, "phArticulatedCollider::ApplyTorque");
        INSTALL_LTCG_HOOK(0x701EF0, 701EF0, &phArticulatedCollider::ApplyImpulse, "phArticulatedCollider::ApplyImpulse");
        INSTALL_LTCG_HOOK(0x702250, 702250, &phArticulatedCollider::ApplyImpulseCenterOfMass, "phArticulatedCollider::ApplyImpulseCenterOfMass");
        INSTALL_LTCG_HOOK(0x701050, 701050, &phArticulatedCollider::ApplyPushFromImpulse, "phArticulatedCollider::ApplyPushFromImpulse");
        INSTALL_LTCG_HOOK(0x701080, 701080, &phArticulatedCollider::ApplyTurnFromAngImpulse, "phArticulatedCollider::ApplyTurnFromAngImpulse");
        INSTALL_LTCG_HOOK(0x7010A0, 7010A0, &phArticulatedCollider::ApplyAngImpulse, "phArticulatedCollider::ApplyAngImpulse");
        INSTALL_LTCG_HOOK(0x701120, 701120, &phArticulatedCollider::ApplyJointAngImpulse, "phArticulatedCollider::ApplyJointAngImpulse");
        INSTALL_LTCG_HOOK(0x702DE0, 702DE0, &phArticulatedCollider::GetTotalAppliedImpulse, "phArticulatedCollider::GetTotalAppliedImpulse");
        INSTALL_LTCG_HOOK(0x701DB0, 701DB0, &phArticulatedCollider::SetVelocity, "phArticulatedCollider::SetVelocity");
        INSTALL_LTCG_HOOK(0x701E20, 701E20, &phArticulatedCollider::SetMomentum, "phArticulatedCollider::SetMomentum");
        INSTALL_LTCG_HOOK(0x701E70, 701E70, &phArticulatedCollider::SetAngVelocity, "phArticulatedCollider::SetAngVelocity");
        INSTALL_LTCG_HOOK(0x701EA0, 701EA0, &phArticulatedCollider::SetAngMomentum, "phArticulatedCollider::SetAngMomentum");
        INSTALL_LTCG_HOOK(0x702F20, 702F20, &phArticulatedCollider::NormalizeMatrix, "phArticulatedCollider::NormalizeMatrix");
        INSTALL_LTCG_HOOK(0x7028C0, 7028C0, &phArticulatedCollider::GetInverseMassMatrixSelf, "phArticulatedCollider::GetInverseMassMatrixSelf");
        INSTALL_LTCG_HOOK(0x702820, 702820, &phArticulatedCollider::GetInverseMassMatrixSelfSingle, "phArticulatedCollider::GetInverseMassMatrixSelfSingle");

        Core::Log::Info("rage::phArticulatedCollider hooks installed (43 functions total)");
    }

    // 0x6FE9E0 (__usercall esi = this) rewritten in pure C++
    void phArticulatedCollider::Dtor()
    {
        FreeArticulatedArray(m_aUnk2DC);
        FreeArticulatedArray(m_aUnk2D4);
        FreeArticulatedArray(m_aComponentToLink);
        FreeArticulatedArray(m_aUnk2C4);
        FreeArticulatedArray(m_aUnk2BC);
        FreeArticulatedArray(m_aUnk2B4);
        FreeArticulatedArray(m_aUnk2AC);
        m_vftable = reinterpret_cast<void**>(Core::Rebase(0x00EBBD14));
    }

    // 0x6FE9B0 (retn 4)
    phArticulatedCollider* __thiscall phArticulatedCollider::DeletingDtor(uint8 flags)
    {
        Dtor();
        if ((flags & 1) != 0)
        {
            RageFree(this);
        }
        return this;
    }

    // 0x6FEB70 (retn 4)
    int32 __thiscall phArticulatedCollider::FixupInstance(uintptr_t fixupTable)
    {
        const uintptr_t origInst = reinterpret_cast<uintptr_t>(m_pInstance);
        const int32 idx1 = FindFixupIndex(fixupTable, origInst);
        if (idx1 != -1)
        {
            const int32 offset = *reinterpret_cast<const int32*>(fixupTable + 4 * idx1 + 1024);
            m_pInstance = reinterpret_cast<phInst*>(origInst + offset);
        }

        const uintptr_t orig2EC = m_nUnk2EC;
        const int32 idx2 = FindFixupIndex(fixupTable, orig2EC);
        if (idx2 != -1)
        {
            const int32 offset = *reinterpret_cast<const int32*>(fixupTable + 4 * idx2 + 1024);
            m_nUnk2EC = orig2EC + offset;
        }

        return idx2;
    }

    float* phArticulatedCollider::CopyLinkMatrix3x3(float* outMat, int32 componentIdx, size_t linkMatOffset)
    {
        int32 linkIdx = 0;
        if (componentIdx >= 0)
        {
            const auto* inst = reinterpret_cast<const uint8*>(m_pInstance);
            const auto* archetype = *reinterpret_cast<const uint8* const*>(inst + 0x04);
            const auto* bound = *reinterpret_cast<const uint8* const*>(archetype + 0x0C);
            const uint16 numBounds = *reinterpret_cast<const uint16*>(bound + 0x92);
            if (componentIdx < static_cast<int32>(numBounds))
            {
                const auto* body = reinterpret_cast<const int32*>(m_pBody);
                const int32 numLinks = body[0];
                const auto* componentToLink = static_cast<const int32*>(m_aComponentToLink.m_pData);
                const int32 mapped = componentToLink[componentIdx];
                if (mapped >= 0 && mapped < numLinks)
                {
                    linkIdx = mapped;
                }
            }
        }

        const auto* linkPtr = reinterpret_cast<const uint8*>(reinterpret_cast<const uintptr_t*>(m_pBody)[linkIdx + 1]);
        auto* srcMat = reinterpret_cast<float*>(const_cast<uint8*>(linkPtr + linkMatOffset));

        outMat[0]  = srcMat[0];
        outMat[1]  = srcMat[1];
        outMat[2]  = srcMat[2];
        outMat[4]  = srcMat[4];
        outMat[5]  = srcMat[5];
        outMat[6]  = srcMat[6];
        outMat[8]  = srcMat[8];
        outMat[9]  = srcMat[9];
        outMat[10] = srcMat[10];
        return srcMat;
    }

    // 0x7029D0 (retn 8)
    float* __thiscall phArticulatedCollider::GetMatrix3x3_7029D0(float* outMat, int32 componentIdx)
    {
        return CopyLinkMatrix3x3(outMat, componentIdx, 0x170);
    }

    // 0x702A60 (retn 8)
    float* __thiscall phArticulatedCollider::GetMatrix3x3_702A60(float* outMat, int32 componentIdx)
    {
        return CopyLinkMatrix3x3(outMat, componentIdx, 0x2E0);
    }
}
namespace rage
{
    int32 phArticulatedCollider::MapComponentToLink(int32 componentIdx) const
    {
        if (componentIdx < 0)
        {
            return 0;
        }
        const auto* inst = reinterpret_cast<const uint8*>(m_pInstance);
        const auto* arch = *reinterpret_cast<const uint8* const*>(inst + 0x04);
        const auto* bound = *reinterpret_cast<const uint8* const*>(arch + 0x0C);
        const uint16 numBounds = *reinterpret_cast<const uint16*>(bound + 0x92);
        if (componentIdx >= static_cast<int32>(numBounds))
        {
            return 0;
        }
        const auto* compToLink = static_cast<const int32*>(m_aComponentToLink.m_pData);
        const int32 linkIdx = compToLink[componentIdx];
        const auto* body = reinterpret_cast<const int32*>(m_pBody);
        if (linkIdx < 0 || linkIdx >= body[0])
        {
            return 0;
        }
        return linkIdx;
    }

    // 0x6FEB40 (vt[1], retn 8)
    int32 __thiscall phArticulatedCollider::Init(phInst* instance, int32 sleep)
    {
        Core::Hook::CallStdcall<void>(0x6EF070, m_pBody);
        const int32 result = phCollider::InitFromInstance(instance);
        m_nUnk18 = sleep;
        return result;
    }

    // 0x6FEE00 (vt[3], retn)
    void __thiscall phArticulatedCollider::Reset()
    {
        phCollider::Reset();
        m_nUnk2A8 = 0;
        Call_6EEC60(m_pBody, this);
        Core::Hook::CallStdcall<void>(0x6EF070, m_pBody);
        Call_700B30(this);

        const auto* inst = reinterpret_cast<const uint8*>(m_pInstance);
        const auto* arch = *reinterpret_cast<const uint8* const*>(inst + 0x04);
        const auto* bound = *reinterpret_cast<const uint8* const*>(arch + 0x0C);
        void* lastMats = *reinterpret_cast<void* const*>(bound + 0x88);
        const void* curMats = *reinterpret_cast<void* const*>(bound + 0x84);
        if (lastMats != curMats)
        {
            const size_t numBytes = static_cast<size_t>(*reinterpret_cast<const uint16*>(bound + 0x92)) << 6;
            std::memcpy(lastMats, curMats, numBytes);
        }
    }

    // 0x6FEE70 (vt[4], tail-jmp loc_6EEDC0)
    void __thiscall phArticulatedCollider::Freeze()
    {
        m_vUnk130 = { 0.0f, 0.0f, 0.0f };
        m_vUnk140 = { 0.0f, 0.0f, 0.0f };
        m_vUnk110 = { 0.0f, 0.0f, 0.0f };
        m_vUnk120 = { 0.0f, 0.0f, 0.0f };

        using VoidThisFn = void(__thiscall*)(phArticulatedCollider*);
        reinterpret_cast<VoidThisFn>(m_vftable[5])(this);

        Core::Hook::CallMethod<void>(0x6EEDC0, m_pBody);
    }

    // 0x6FEEF0 (vt[5], tail-jmp loc_6EEE10)
    void __thiscall phArticulatedCollider::ZeroForces()
    {
        phCollider::ZeroForces();
        Call_6EEE10(this, m_pBody);
    }

    // 0x6FEF00 (vt[6], retn 4)
    void __thiscall phArticulatedCollider::Update(const float* timeStepVec)
    {
        Call_5D8A60(m_pBody, this);
        phCollider::Update(timeStepVec);

        const float dt = timeStepVec[0];
        Core::Hook::CallMethod<void>(0x6F1CF0, m_pBody, dt);
        Call_6EFFB0(0, m_pBody, dt, this);

        const auto* inst = reinterpret_cast<const uint8*>(m_pInstance);
        const uint32 levelIdx = *reinterpret_cast<const uint16*>(inst + 0x08);
        auto* sim = Core::StaticRef<uint8*>(0x1897480);
        auto* level = *reinterpret_cast<uint8**>(sim + 0x04);
        void* broadphase = *reinterpret_cast<void**>(level + 0x9C);
        void** bpVt = *reinterpret_cast<void***>(broadphase);
        using UpdateObjFn = void(__thiscall*)(void*, uint32, uint32);
        reinterpret_cast<UpdateObjFn>(bpVt[10])(broadphase, levelIdx, levelIdx);
    }

    // 0x6FEF80 (vt[7], retn 4)
    void __thiscall phArticulatedCollider::SelfCollision(void* manifoldPtr)
    {
        if (m_bSelfCollisionEnabled == 0)
        {
            return;
        }
        if (m_nSelfCollisionDelay > 0)
        {
            --m_nSelfCollisionDelay;
            return;
        }

        auto* inst = reinterpret_cast<uint8*>(m_pInstance);
        const auto* arch = *reinterpret_cast<const uint8* const*>(inst + 0x04);
        auto* bound = *reinterpret_cast<uint8**>(const_cast<uint8*>(arch) + 0x0C);
        auto* manifold = reinterpret_cast<uint8*>(manifoldPtr);

        auto* oldSubManifolds = reinterpret_cast<uint8**>(manifold + 0x288);
        auto* oldPairs = reinterpret_cast<uint16*>(manifold + 0x80);
        const int32 oldCount = *reinterpret_cast<int32*>(manifold + 0x7C);

        uint8* newManifolds[130]{};
        uint16 newPairs[260]{};

        newManifolds[0] = manifold;
        newManifolds[1] = (oldCount > 1) ? oldSubManifolds[1] : nullptr;
        newPairs[0] = 0x00FF;
        newPairs[1] = 0x00FF;
        newPairs[2] = oldPairs[2];
        newPairs[3] = oldPairs[3];

        const uint32 manifoldFlag = (inst[0x0A] >> 2) & 1u;
        const float half = Core::StaticRef<float>(0xE03490);
        const float zero = Core::StaticRef<float>(0xEBDED0);
        const float eps0 = Core::StaticRef<float>(0x108A390);
        const float eps1 = Core::StaticRef<float>(0x108A394);
        const float eps2 = Core::StaticRef<float>(0x108A398);

        int32 oldIdx = 1;
        int32 newCount = 1;

        const auto* pairsA = static_cast<const int32*>(m_aUnk2D4.m_pData);
        const auto* pairsB = static_cast<const int32*>(m_aUnk2DC.m_pData);
        const int32 numPairs = static_cast<int32>(m_aUnk2D4.m_nCount);

        for (int32 pairIdx = 0; pairIdx < numPairs; ++pairIdx)
        {
            const int32 compA = pairsA[pairIdx];
            if (compA == -1)
            {
                break;
            }

            auto* subBounds = *reinterpret_cast<void***>(bound + 0x80);
            void* boundA = subBounds[compA];
            if (boundA == nullptr)
            {
                continue;
            }

            const int32 compB = pairsB[pairIdx];
            void* boundB = subBounds[compB];
            if (boundB == nullptr)
            {
                continue;
            }

            const auto* curMatsBase  = *reinterpret_cast<const uint8* const*>(bound + 0x84);
            const auto* lastMatsBase = *reinterpret_cast<const uint8* const*>(bound + 0x88);
            const auto* bboxesBase   = *reinterpret_cast<const float* const*>(bound + 0x8C);

            alignas(16) float curMatA[16]{};
            alignas(16) float lastMatA[16]{};
            alignas(16) float curMatB[16]{};
            alignas(16) float lastMatB[16]{};

            Core::Hook::CallMethod<void>(0x441ED0, curMatA, curMatsBase + (compA << 6));
            Core::Hook::CallMethod<void>(0x513430, curMatA, inst + 0x10);

            Core::Hook::CallMethod<void>(0x441ED0, lastMatA, lastMatsBase + (compA << 6));
            Core::Hook::CallMethod<void>(0x513430, lastMatA, &m_matLast);

            Core::Hook::CallMethod<void>(0x441ED0, curMatB, curMatsBase + (compB << 6));
            Core::Hook::CallMethod<void>(0x513430, curMatB, inst + 0x10);

            Core::Hook::CallMethod<void>(0x441ED0, lastMatB, lastMatsBase + (compB << 6));
            Core::Hook::CallMethod<void>(0x513430, lastMatB, &m_matLast);

            const float* boxA = bboxesBase + (compA * 8);
            const float* boxB = bboxesBase + (compB * 8);

            alignas(16) float halfExtA[4] = {
                (boxA[4] - boxA[0]) * half,
                (boxA[5] - boxA[1]) * half,
                (boxA[6] - boxA[2]) * half,
                0.0f
            };
            alignas(16) float centerA[4] = {
                (boxA[4] + boxA[0]) * half,
                (boxA[5] + boxA[1]) * half,
                (boxA[6] + boxA[2]) * half,
                0.0f
            };
            alignas(16) float halfExtB[4] = {
                (boxB[4] - boxB[0]) * half,
                (boxB[5] - boxB[1]) * half,
                (boxB[6] - boxB[2]) * half,
                0.0f
            };
            alignas(16) float centerB[4] = {
                (boxB[4] + boxB[0]) * half,
                (boxB[5] + boxB[1]) * half,
                (boxB[6] + boxB[2]) * half,
                0.0f
            };

            alignas(16) float sweptMatA[16]{};
            alignas(16) float sweptMatB[16]{};
            alignas(16) float a[4]{};
            alignas(16) float b[4]{};

            ComputeSweptOBB(curMatA, lastMatA, centerA, halfExtA, sweptMatA, a);
            ComputeSweptOBB(curMatB, lastMatB, centerB, halfExtB, sweptMatB, b);

            alignas(16) float q[16]{};
            Core::Hook::CallMethod<void>(0x516970, q, sweptMatA, sweptMatB);

            const float q00 = q[0], q01 = q[1], q02 = q[2];
            const float q10 = q[4], q11 = q[5], q12 = q[6];
            const float q20 = q[8], q21 = q[9], q22 = q[10];
            const float q30 = q[12], q31 = q[13], q32 = q[14];

            const float t0 = zero - (q00 * q30 + q01 * q31 + q02 * q32);
            const float t1 = zero - (q10 * q30 + q11 * q31 + q12 * q32);
            const float t2 = zero - (q20 * q30 + q21 * q31 + q22 * q32);

            const float abs00 = MaskAbsFloat(q00) + eps0;
            const float abs01 = MaskAbsFloat(q01) + eps1;
            const float abs02 = MaskAbsFloat(q02) + eps2;
            const float abs10 = MaskAbsFloat(q10) + eps0;
            const float abs11 = MaskAbsFloat(q11) + eps1;
            const float abs12 = MaskAbsFloat(q12) + eps2;
            const float abs20 = MaskAbsFloat(q20) + eps0;
            const float abs21 = MaskAbsFloat(q21) + eps1;
            const float abs22 = MaskAbsFloat(q22) + eps2;

            // 15-axis SAT OBB overlap test (axes 1..6: >, axes 7..15: >=)
            const float absT0 = (0.0f > t0) ? (zero - t0) : t0;
            if (absT0 > a[0] + abs00 * b[0] + abs01 * b[1] + abs02 * b[2]) continue;

            const float absT1 = (0.0f > t1) ? (zero - t1) : t1;
            if (absT1 > a[1] + abs10 * b[0] + abs11 * b[1] + abs12 * b[2]) continue;

            const float absT2 = (0.0f > t2) ? (zero - t2) : t2;
            if (absT2 > a[2] + abs20 * b[0] + abs21 * b[1] + abs22 * b[2]) continue;

            const float tb0 = t0 * q00 + t1 * q10 + t2 * q20;
            const float absTB0 = (0.0f > tb0) ? (zero - tb0) : tb0;
            if (absTB0 > b[0] + a[0] * abs00 + a[1] * abs10 + a[2] * abs20) continue;

            const float tb1 = t0 * q01 + t1 * q11 + t2 * q21;
            if (Core::Hook::Call<float>(0x424C00, tb1) > b[1] + a[0] * abs01 + a[1] * abs11 + a[2] * abs21) continue;

            const float tb2 = t0 * q02 + t1 * q12 + t2 * q22;
            if (Core::Hook::Call<float>(0x424C00, tb2) > b[2] + a[0] * abs02 + a[1] * abs12 + a[2] * abs22) continue;

            if (Core::Hook::Call<float>(0x424C00, t2 * q10 - t1 * q20) >= (a[1] * abs20 + a[2] * abs10) + (b[1] * abs02 + b[2] * abs01)) continue;
            if (Core::Hook::Call<float>(0x424C00, t2 * q11 - t1 * q21) >= (a[1] * abs21 + a[2] * abs11) + (b[0] * abs02 + b[2] * abs00)) continue;
            if (Core::Hook::Call<float>(0x424C00, t2 * q12 - t1 * q22) >= (a[1] * abs22 + a[2] * abs12) + (b[0] * abs01 + b[1] * abs00)) continue;

            if (Core::Hook::Call<float>(0x424C00, t0 * q20 - t2 * q00) >= (a[0] * abs20 + a[2] * abs00) + (b[1] * abs12 + b[2] * abs11)) continue;
            if (Core::Hook::Call<float>(0x424C00, t0 * q21 - t2 * q01) >= (a[0] * abs21 + a[2] * abs01) + (b[0] * abs12 + b[2] * abs10)) continue;
            if (Core::Hook::Call<float>(0x424C00, t0 * q22 - t2 * q02) >= (a[0] * abs22 + a[2] * abs02) + (b[0] * abs11 + b[1] * abs10)) continue;

            if (Core::Hook::Call<float>(0x424C00, t1 * q00 - t0 * q10) >= (a[0] * abs10 + a[1] * abs00) + (b[1] * abs22 + b[2] * abs21)) continue;
            if (Core::Hook::Call<float>(0x424C00, t1 * q01 - t0 * q11) >= (a[0] * abs11 + a[1] * abs01) + (b[0] * abs22 + b[2] * abs20)) continue;
            if (Core::Hook::Call<float>(0x424C00, t1 * q02 - t0 * q12) >= (a[0] * abs12 + a[1] * abs02) + (b[0] * abs21 + b[1] * abs20)) continue;

            // Overlapping pair: reconcile with sorted existing sub-manifold list
            uint8* subManifold = nullptr;
            bool reused = false;

            while (oldIdx < oldCount && oldSubManifolds[oldIdx] != nullptr)
            {
                const int32 oldA = static_cast<int32>(oldPairs[oldIdx * 2 + 0]);
                const int32 oldB = static_cast<int32>(oldPairs[oldIdx * 2 + 1]);

                if (oldB < compB || (oldB == compB && oldA < compA))
                {
                    uint8* stale = oldSubManifolds[oldIdx];
                    ++oldIdx;
                    if (stale != manifold)
                    {
                        auto* sim = Core::StaticRef<uint8*>(0x1897480);
                        auto* mgr = *reinterpret_cast<uint8**>(sim + 0x0C);
                        auto* cs = reinterpret_cast<CRITICAL_SECTION*>(mgr + 0x0C);
                        if (*reinterpret_cast<uint32*>(mgr + 0x0C) != 0)
                        {
                            ::EnterCriticalSection(cs);
                        }
                        auto& freeCount = *reinterpret_cast<uint32*>(mgr + 0x08);
                        auto* freeList = *reinterpret_cast<void***>(mgr + 0x04);
                        freeList[freeCount] = stale - 0x30;
                        ++freeCount;
                        if (*reinterpret_cast<uint32*>(mgr + 0x0C) != 0)
                        {
                            ::LeaveCriticalSection(cs);
                        }
                    }
                    continue;
                }

                if (compB == oldB && compA == oldA)
                {
                    subManifold = oldSubManifolds[oldIdx];
                    newPairs[newCount * 2 + 0] = static_cast<uint16>(static_cast<uint8>(compA));
                    newPairs[newCount * 2 + 1] = static_cast<uint16>(static_cast<uint8>(compB));
                    newManifolds[newCount] = subManifold;
                    ++newCount;
                    ++oldIdx;
                    reused = true;
                }
                break;
            }

            if (!reused)
            {
                auto* sim = Core::StaticRef<uint8*>(0x1897480);
                void* mgr = *reinterpret_cast<void**>(sim + 0x0C);
                subManifold = static_cast<uint8*>(Call_697380(mgr, manifoldFlag));
                if (subManifold != nullptr)
                {
                    std::memcpy(subManifold + 0x34, manifold + 0x34, 0x18);
                    const uint32 levelIdx = *reinterpret_cast<const uint16*>(inst + 0x08);
                    *reinterpret_cast<uint32*>(subManifold + 0x64) = levelIdx;
                    *reinterpret_cast<uint32*>(subManifold + 0x6C) = levelIdx;
                    *reinterpret_cast<int32*>(subManifold + 0x68) = compA;
                    *reinterpret_cast<int32*>(subManifold + 0x70) = compB;

                    newPairs[newCount * 2 + 0] = static_cast<uint16>(static_cast<uint8>(compA));
                    newPairs[newCount * 2 + 1] = static_cast<uint16>(static_cast<uint8>(compB));
                    newManifolds[newCount] = subManifold;
                    ++newCount;
                }
            }

            if (subManifold != nullptr)
            {
                *reinterpret_cast<void**>(subManifold + 0x44) = bound;
                *reinterpret_cast<void**>(subManifold + 0x48) = bound;
                *reinterpret_cast<int32*>(subManifold + 0x68) = compA;
                *reinterpret_cast<int32*>(subManifold + 0x70) = compB;

                struct alignas(16) CollisionInput
                {
                    float curA[16];     // +0x000
                    float curB[16];     // +0x040
                    float lastA[16];    // +0x080
                    float lastB[16];    // +0x0C0
                    void* boundA;       // +0x100
                    void* boundB;       // +0x104
                    int32 unk108;       // +0x108
                    int32 unk10C;       // +0x10C
                    int32 unk110;       // +0x110
                    int32 unk114;       // +0x114
                    uint8 unk118;       // +0x118
                    uint8 unk119;       // +0x119
                    uint8 pad11A[6];    // +0x11A
                };

                CollisionInput input{};
                Core::Hook::CallMethod<void>(0x441ED0, input.curA,  curMatA);
                Core::Hook::CallMethod<void>(0x441ED0, input.curB,  curMatB);
                Core::Hook::CallMethod<void>(0x441ED0, input.lastA, lastMatA);
                Core::Hook::CallMethod<void>(0x441ED0, input.lastB, lastMatB);
                input.boundA = boundA;
                input.boundB = boundB;
                input.unk108 = -1;
                input.unk10C = -1;
                input.unk110 = -1;
                input.unk114 = -1;
                input.unk118 = 0;
                input.unk119 = 0;

                Call_7340E0(&input, subManifold);
            }
        }

        while (oldIdx < oldCount)
        {
            auto* sim = Core::StaticRef<uint8*>(0x1897480);
            void* mgr = *reinterpret_cast<void**>(sim + 0x0C);
            Call_6957F0(mgr, oldSubManifolds[oldIdx] - 0x30);
            ++oldIdx;
        }

        const size_t copyBytes = static_cast<size_t>(newCount) * 4;
        std::memcpy(manifold + 0x288, newManifolds, copyBytes);
        std::memcpy(manifold + 0x80,  newPairs,     copyBytes);
        *reinterpret_cast<int32*>(manifold + 0x7C) = newCount;
    }

    // 0x700740 (vt[8], retn 4)
    void __thiscall phArticulatedCollider::UpdatePositionFromVelocity(const float* timeStepVec)
    {
        const float dt = timeStepVec[0];
        Call_6F0D10(m_pBody, dt, this);
        Call_6F4770(m_pBody, this);
        Call_701260(this);

        const auto* inst = reinterpret_cast<const uint8*>(m_pInstance);
        const auto* arch = *reinterpret_cast<const uint8* const*>(inst + 0x04);
        auto* bound = *reinterpret_cast<uint8**>(const_cast<uint8*>(arch) + 0x0C);
        const float oldRadius = *reinterpret_cast<const float*>(bound + 0x08);

        Call_700B30(this);

        Core::Hook::CallMethod<void>(0x688F70, bound, 1);

        const float newRadius = *reinterpret_cast<const float*>(bound + 0x08);
        if (oldRadius != newRadius)
        {
            const uint32 levelIdx = *reinterpret_cast<const uint16*>(inst + 0x08);
            void* level = Core::StaticRef<void*>(0x18A87D8);
            Core::Hook::CallMethod<void>(0x6A4470, level, levelIdx, oldRadius, 0);
        }

        Core::Hook::CallStdcall<void>(0x6EF070, m_pBody);
    }

    // 0x7007E0 (vt[10], retn)
    void __thiscall phArticulatedCollider::SetColliderMatrixFromInstance()
    {
        phCollider::SetColliderMatrixFromInstance();

        auto* rootLink = reinterpret_cast<uint8*>(reinterpret_cast<uintptr_t*>(m_pBody)[1]);
        auto* rootPos = reinterpret_cast<float*>(rootLink + 0x1D0);
        const auto* vecZero = &Core::StaticRef<float>(0x18A8C60);
        rootPos[0] = vecZero[0];
        rootPos[1] = vecZero[1];
        rootPos[2] = vecZero[2];

        Call_6F14C0(&m_matCollider.right.x, m_pBody);
    }

    // 0x700E30 (vt[11], retn 4)
    void __thiscall phArticulatedCollider::UpdateVelocity(const float* timeStepVec)
    {
        const float dt = timeStepVec[0];
        m_vForce  = { 0.0f, 0.0f, 0.0f };
        m_vTorque = { 0.0f, 0.0f, 0.0f };

        Call_6F0680(m_pBody, this);
        Call_6EF8E0(m_pBody, m_fMaxSpeed, m_fMaxAngSpeed, this);
        Call_6EF940(m_pBody, dt, this);

        const int32 rootLinkIdx = MapComponentToLink(0);
        const auto* link = reinterpret_cast<const uint8*>(reinterpret_cast<const uintptr_t*>(m_pBody)[rootLinkIdx + 1]);

        m_vUnk110.x = *reinterpret_cast<const float*>(link + 0x260);
        m_vUnk110.y = *reinterpret_cast<const float*>(link + 0x264);
        m_vUnk110.z = *reinterpret_cast<const float*>(link + 0x268);

        m_vUnk120.x = *reinterpret_cast<const float*>(link + 0x270);
        m_vUnk120.y = *reinterpret_cast<const float*>(link + 0x274);
        m_vUnk120.z = *reinterpret_cast<const float*>(link + 0x278);

        m_vUnk130.x = m_vUnk110.x * m_fMass;
        m_vUnk130.y = m_vUnk110.y * m_fMass;
        m_vUnk130.z = m_vUnk110.z * m_fMass;

        alignas(16) float matI[16]{};
        phCollider::GetInertiaMatrix(matI, 0);

        Transform3x3(matI, m_vUnk120.x, m_vUnk120.y, m_vUnk120.z, m_vUnk140.x, m_vUnk140.y, m_vUnk140.z);
        m_fPad14C = 0.0f;
    }

    // 0x61D1A0 (vt[12], retn 0Ch) — 3-byte shared COMDAT stub, patched via vtable slot 12
    void __thiscall phArticulatedCollider::ApplyInternalForce(const float* /*force*/, const float* /*pos*/, const float* /*dForceDv*/)
    {
    }

    // 0x700E10 (vt[13], retn 4)
    void __thiscall phArticulatedCollider::UpdateVelocityFromImpulse(const float* timeStepVec)
    {
        Call_6F0CA0(m_pBody, timeStepVec[0], this);
    }

    // 0x702500 (vt[16], retn 4) — returns float in ST(0)
    float __thiscall phArticulatedCollider::GetTotalInternalMotion(float dt)
    {
        Call_6EFFB0(1, m_pBody, dt, this);

        const auto* body = reinterpret_cast<const int32*>(m_pBody);
        const int32 numLinks = body[0];
        const auto* links = reinterpret_cast<const uint8* const*>(body + 1);

        const auto* rootVel = reinterpret_cast<const float*>(links[0] + 0x3E0);
        float sumSq = rootVel[0] * rootVel[0] + rootVel[1] * rootVel[1] + rootVel[2] * rootVel[2];

        for (int32 i = 0; i < numLinks; ++i)
        {
            const auto* link = links[i];
            const auto* w  = reinterpret_cast<const float*>(link + 0x270);
            const auto* dw = reinterpret_cast<const float*>(link + 0x3D0);
            sumSq += (w[0] * w[0] + w[1] * w[1] + w[2] * w[2])
                   + (dw[0] * dw[0] + dw[1] * dw[1] + dw[2] * dw[2]);
        }

        return sumSq / static_cast<float>(numLinks);
    }

    // 0x702AF0 (vt[19], retn 18h)
    void __thiscall phArticulatedCollider::GetInverseMassMatrix(
        float* outMat,
        const float* pos1,
        const float* pos2,
        int32 comp1,
        int32 comp2,
        const float* /*normal*/)
    {
        const float* usePos = (pos2 != nullptr) ? pos2 : pos1;
        const int32 useComp = (pos2 != nullptr) ? comp2 : comp1;

        alignas(16) float relPos[4] = {
            usePos[0] - m_matCollider.pos.x,
            usePos[1] - m_matCollider.pos.y,
            usePos[2] - m_matCollider.pos.z,
            0.0f
        };

        const int32 linkIdx = MapComponentToLink(useComp);
        Call_6F3840(relPos, linkIdx, outMat, m_pBody);
    }

    // 0x59BA00 (vt[21], retn 8) — 3-byte shared COMDAT stub, patched via vtable slot 21
    void __thiscall phArticulatedCollider::GetInverseTorqueMatrix(float* /*outMat*/, const float* /*pos*/)
    {
    }

    // 0x702BA0 (vt[22], retn 0Ch)
    void __thiscall phArticulatedCollider::GetLocalVelocity(const float* pos, float* outVel, int32 component)
    {
        const float rx = pos[0] - m_matCollider.pos.x;
        const float ry = pos[1] - m_matCollider.pos.y;
        const float rz = pos[2] - m_matCollider.pos.z;

        const int32 linkIdx = MapComponentToLink(component);
        const auto* link = reinterpret_cast<const uint8*>(reinterpret_cast<const uintptr_t*>(m_pBody)[linkIdx + 1]);

        const auto* linVel = reinterpret_cast<const float*>(link + 0x290);
        const auto* angVel = reinterpret_cast<const float*>(link + 0x280);

        float cx, cy, cz;
        CrossVec3(angVel[0], angVel[1], angVel[2], rx, ry, rz, cx, cy, cz);

        outVel[0] = linVel[0] + cx;
        outVel[1] = linVel[1] + cy;
        outVel[2] = linVel[2] + cz;
    }

    // 0x702CA0 (vt[23], retn 10h) — returns outVel in EAX
    float* __thiscall phArticulatedCollider::GetLocalVelocityFromForce(float* outVel, const float* pos, float /*dt*/, int32 component)
    {
        const int32 linkIdx = MapComponentToLink(component);
        const auto* link = reinterpret_cast<const uint8*>(reinterpret_cast<const uintptr_t*>(m_pBody)[linkIdx + 1]);

        const float rx = pos[0] - m_matCollider.pos.x;
        const float ry = pos[1] - m_matCollider.pos.y;
        const float rz = pos[2] - m_matCollider.pos.z;

        const auto* dAng = reinterpret_cast<const float*>(link + 0x3D0);
        const auto* dLin = reinterpret_cast<const float*>(link + 0x3E0);

        float cx, cy, cz;
        CrossVec3(dAng[0], dAng[1], dAng[2], rx, ry, rz, cx, cy, cz);

        outVel[0] = dLin[0] + cx;
        outVel[1] = dLin[1] + cy;
        outVel[2] = dLin[2] + cz;
        return outVel;
    }

    // 0x702D80 (vt[24], retn 0Ch) — returns outAngVel in EAX
    float* __thiscall phArticulatedCollider::GetAngVelocityFromTorque(float* outAngVel, float /*dt*/, int32 component)
    {
        const int32 linkIdx = MapComponentToLink(component);
        const auto* link = reinterpret_cast<const uint8*>(reinterpret_cast<const uintptr_t*>(m_pBody)[linkIdx + 1]);
        const auto* dAng = reinterpret_cast<const float*>(link + 0x3D0);

        outAngVel[0] = dAng[0];
        outAngVel[1] = dAng[1];
        outAngVel[2] = dAng[2];
        return outAngVel;
    }

    // 0x701480 (vt[26], retn)
    void __thiscall phArticulatedCollider::ApplyGravity()
    {
        const auto* inst = reinterpret_cast<const uint8*>(m_pInstance);
        const uint32 flag = (inst[0x0A] >> 5) & 1u;
        Core::Hook::CallMethod<void>(0x6EEF20, m_pBody, &Core::StaticRef<float>(0x108D670), flag);
    }

    // 0x7014B0 (vt[27], retn 4)
    void __thiscall phArticulatedCollider::DampMotion(const float* timeStepVec)
    {
        const float dt = timeStepVec[0];
        auto* arch = *reinterpret_cast<uint8**>(reinterpret_cast<uint8*>(m_pInstance) + 0x04);
        void** archVt = *reinterpret_cast<void***>(arch);
        using IsDampingFn = bool(__thiscall*)(void*);
        if (!reinterpret_cast<IsDampingFn>(archVt[20])(arch))
        {
            return;
        }

        const float zero = Core::StaticRef<float>(0xEBDED0);
        const float one  = Core::StaticRef<float>(0xE93650);
        const float eps  = Core::StaticRef<float>(0xE93B54);
        const float invDt = (dt != eps) ? (one / dt) : Core::StaticRef<float>(0xEBDECC);

        const auto* body = reinterpret_cast<const int32*>(m_pBody);
        const int32 numLinks = body[0];
        auto* links = reinterpret_cast<uint8* const*>(const_cast<int32*>(body + 1));

        for (int32 i = numLinks - 1; i >= 0; --i)
        {
            uint8* link = links[i];
            const auto* m = reinterpret_cast<const float*>(link + 0x1A0);
            const auto* vel = reinterpret_cast<const float*>(link + 0x260);
            const auto* angVel = reinterpret_cast<const float*>(link + 0x270);
            const auto* linkPos = reinterpret_cast<const float*>(link + 0x1D0);
            const auto* linkMass = reinterpret_cast<const float*>(link + 0x1E0);
            const auto* linkInertia = reinterpret_cast<const float*>(link + 0x1F0);
            auto* linkForce  = reinterpret_cast<float*>(link + 0x2A0);
            auto* linkTorque = reinterpret_cast<float*>(link + 0x2B0);

            // Linear damping in link-local space (m is world-to-local -> Transform3x3)
            float lvx, lvy, lvz;
            Transform3x3(m, vel[0], vel[1], vel[2], lvx, lvy, lvz);

            alignas(16) float linDamp[4] = {
                Core::StaticRef<float>(0x18A8C50),
                Core::StaticRef<float>(0x18A8C54),
                Core::StaticRef<float>(0x18A8C58),
                0.0f
            };

            if (arch[0xB2] != 0)
            {
                alignas(16) float dir[4] = { lvx, lvy, lvz, 0.0f };
                Core::Hook::CallMethod<void>(0x42F5D0, dir);
                const float speedSq = lvz * lvz + lvy * lvy + lvx * lvx;
                const auto* q = reinterpret_cast<const float*>(arch + 0x70);
                linDamp[0] = q[0] * (speedSq * dir[0]);
                linDamp[1] = q[1] * (speedSq * dir[1]);
                linDamp[2] = q[2] * (speedSq * dir[2]);
            }

            if (arch[0xB1] != 0)
            {
                const auto* c1 = reinterpret_cast<const float*>(arch + 0x60);
                linDamp[0] += c1[0] * lvx;
                linDamp[1] += c1[1] * lvy;
                linDamp[2] += c1[2] * lvz;
            }

            if (arch[0xB0] != 0)
            {
                const auto* c0 = reinterpret_cast<const float*>(arch + 0x50);
                linDamp[0] += (lvx > eps) ? c0[0] : (zero - c0[0]);
                linDamp[1] += (lvy > eps) ? c0[1] : (zero - c0[1]);
                linDamp[2] += (lvz > eps) ? c0[2] : (zero - c0[2]);
            }

            if (MaskAbsFloat(linDamp[0]) * dt > MaskAbsFloat(lvx)) linDamp[0] = lvx * invDt;
            if (MaskAbsFloat(linDamp[1]) * dt > MaskAbsFloat(lvy)) linDamp[1] = lvy * invDt;
            if (MaskAbsFloat(linDamp[2]) * dt > MaskAbsFloat(lvz)) linDamp[2] = lvz * invDt;

            const float flx = zero - linkMass[0] * linDamp[0];
            const float fly = zero - linkMass[1] * linDamp[1];
            const float flz = zero - linkMass[2] * linDamp[2];

            float fwx, fwy, fwz;
            UnTransform3x3(m, flx, fly, flz, fwx, fwy, fwz);

            float tLinX, tLinY, tLinZ;
            CrossVec3(linkPos[0], linkPos[1], linkPos[2], fwx, fwy, fwz, tLinX, tLinY, tLinZ);

            linkTorque[0] += tLinX;
            linkTorque[1] += tLinY;
            linkTorque[2] += tLinZ;

            linkForce[0] += fwx;
            linkForce[1] += fwy;
            linkForce[2] += fwz;

            // Angular damping in link-local space
            float lwx, lwy, lwz;
            Transform3x3(m, angVel[0], angVel[1], angVel[2], lwx, lwy, lwz);

            float angDamp[3] = { 0.0f, 0.0f, 0.0f };

            if (arch[0xB5] != 0)
            {
                const auto* aq = reinterpret_cast<const float*>(arch + 0xA0);
                angDamp[0] = (MaskAbsFloat(lwx) * lwx) * aq[0];
                angDamp[1] = (MaskAbsFloat(lwy) * lwy) * aq[1];
                angDamp[2] = (MaskAbsFloat(lwz) * lwz) * aq[2];
            }

            if (arch[0xB4] != 0)
            {
                const auto* av = reinterpret_cast<const float*>(arch + 0x90);
                angDamp[0] += av[0] * lwx;
                angDamp[1] += av[1] * lwy;
                angDamp[2] += av[2] * lwz;
            }

            if (arch[0xB3] != 0)
            {
                const auto* ac = reinterpret_cast<const float*>(arch + 0x80);
                angDamp[0] += (lwx > 0.0f) ? ac[0] : (zero - ac[0]);
                angDamp[1] += (lwy > 0.0f) ? ac[1] : (zero - ac[1]);
                angDamp[2] += (lwz > 0.0f) ? ac[2] : (zero - ac[2]);
            }

            if (MaskAbsFloat(angDamp[0]) * dt > MaskAbsFloat(lwx)) angDamp[0] = lwx * invDt;
            if (MaskAbsFloat(angDamp[1]) * dt > MaskAbsFloat(lwy)) angDamp[1] = lwy * invDt;
            if (MaskAbsFloat(angDamp[2]) * dt > MaskAbsFloat(lwz)) angDamp[2] = lwz * invDt;

            const float tlx = zero - linkInertia[0] * angDamp[0];
            const float tly = zero - linkInertia[1] * angDamp[1];
            const float tlz = zero - linkInertia[2] * angDamp[2];

            float twx, twy, twz;
            UnTransform3x3(m, tlx, tly, tlz, twx, twy, twz);

            linkTorque[0] += twx;
            linkTorque[1] += twy;
            linkTorque[2] += twz;
        }
    }

    // 0x7023A0 (vt[28], tail-jmp sub_6A0760) — 5-byte jmp thunk, patched via vtable slot 28
    void __thiscall phArticulatedCollider::ApplyPush(const float* push, const float* pos, int32 component)
    {
        phCollider::ApplyPush(push, pos, component);
    }

    // 0x7023B0 (vt[29], retn 4)
    void __thiscall phArticulatedCollider::ApplyTurn(const float* turn)
    {
        Call_6F1300(turn, m_pBody, this);
    }

    // 0x7023D0 (vt[31], retn 8)
    void __thiscall phArticulatedCollider::ApplyAngAccelAboutAxis(float angAccel, int32 axis)
    {
        const auto* rootLink = reinterpret_cast<const uint8*>(reinterpret_cast<const uintptr_t*>(m_pBody)[1]);
        const auto* m = reinterpret_cast<const float*>(rootLink + 0x1A0);

        alignas(16) float matT[16]{};
        matT[0]  = m[0];  matT[1]  = m[4];  matT[2]  = m[8];
        matT[4]  = m[1];  matT[5]  = m[5];  matT[6]  = m[9];
        matT[8]  = m[2];  matT[9]  = m[6];  matT[10] = m[10];
        matT[12] = m[12]; matT[13] = m[13]; matT[14] = m[14];

        const float* axisVec = matT + (axis * 4);
        const float scale = reinterpret_cast<const float*>(rootLink + 0x1F0)[axis] * angAccel;

        alignas(16) float torque[4] = {
            axisVec[0] * scale,
            axisVec[1] * scale,
            axisVec[2] * scale,
            0.0f
        };

        using VecThisFn = void(__thiscall*)(phArticulatedCollider*, const float*);
        reinterpret_cast<VecThisFn>(m_vftable[34])(this, torque);
    }

    // 0x702020 (vt[32], retn 0Ch)
    void __thiscall phArticulatedCollider::ApplyForce(const float* force, const float* pos, int32 component)
    {
        const float rx = pos[0] - m_matCollider.pos.x;
        const float ry = pos[1] - m_matCollider.pos.y;
        const float rz = pos[2] - m_matCollider.pos.z;

        const int32 linkIdx = MapComponentToLink(component);
        auto* link = reinterpret_cast<uint8*>(reinterpret_cast<uintptr_t*>(m_pBody)[linkIdx + 1]);

        float tx, ty, tz;
        CrossVec3(rx, ry, rz, force[0], force[1], force[2], tx, ty, tz);

        auto* linkTorque = reinterpret_cast<float*>(link + 0x2B0);
        auto* linkForce  = reinterpret_cast<float*>(link + 0x2A0);

        linkTorque[0] += tx;
        linkTorque[1] += ty;
        linkTorque[2] += tz;

        linkForce[0] += force[0];
        linkForce[1] += force[1];
        linkForce[2] += force[2];
    }

    // 0x702150 (vt[33], retn 4)
    void __thiscall phArticulatedCollider::ApplyForceCenterOfMass(const float* force)
    {
        void** instVt = *reinterpret_cast<void***>(m_pInstance);
        using NotifyForceFn = void(__thiscall*)(void*, const float*, const float*, int32, float);
        const float* origin = &Core::StaticRef<float>(0x18A8C50);
        reinterpret_cast<NotifyForceFn>(instVt[18])(m_pInstance, force, origin, 0, 1.0f);

        auto* rootLink = reinterpret_cast<uint8*>(reinterpret_cast<uintptr_t*>(m_pBody)[1]);
        auto* linkTorque = reinterpret_cast<float*>(rootLink + 0x2B0);
        auto* linkForce  = reinterpret_cast<float*>(rootLink + 0x2A0);

        float tx, ty, tz;
        CrossVec3(origin[0], origin[1], origin[2], force[0], force[1], force[2], tx, ty, tz);

        linkTorque[0] += tx;
        linkTorque[1] += ty;
        linkTorque[2] += tz;

        linkForce[0] += force[0];
        linkForce[1] += force[1];
        linkForce[2] += force[2];
    }

    // 0x702350 (vt[34], retn 4)
    void __thiscall phArticulatedCollider::ApplyTorque(const float* torque)
    {
        auto* rootLink = reinterpret_cast<uint8*>(reinterpret_cast<uintptr_t*>(m_pBody)[1]);
        auto* linkTorque = reinterpret_cast<float*>(rootLink + 0x2B0);

        linkTorque[0] += torque[0];
        linkTorque[1] += torque[1];
        linkTorque[2] += torque[2];
    }

    // 0x701EF0 (vt[35], retn 10h)
    void __thiscall phArticulatedCollider::ApplyImpulse(const float* impulse, const float* pos, int32 component, float /*breakScale*/)
    {
        const float rx = pos[0] - m_matCollider.pos.x;
        const float ry = pos[1] - m_matCollider.pos.y;
        const float rz = pos[2] - m_matCollider.pos.z;

        const int32 linkIdx = MapComponentToLink(component);
        auto* link = reinterpret_cast<uint8*>(reinterpret_cast<uintptr_t*>(m_pBody)[linkIdx + 1]);

        float ax, ay, az;
        CrossVec3(rx, ry, rz, impulse[0], impulse[1], impulse[2], ax, ay, az);

        auto* linkAngImp = reinterpret_cast<float*>(link + 0x2D0);
        auto* linkImp    = reinterpret_cast<float*>(link + 0x2C0);

        linkAngImp[0] += ax;
        linkAngImp[1] += ay;
        linkAngImp[2] += az;

        linkImp[0] += impulse[0];
        linkImp[1] += impulse[1];
        linkImp[2] += impulse[2];
    }

    // 0x702250 (vt[36], retn 4)
    void __thiscall phArticulatedCollider::ApplyImpulseCenterOfMass(const float* impulse)
    {
        void** instVt = *reinterpret_cast<void***>(m_pInstance);
        using NotifyImpFn = void(__thiscall*)(void*, const float*, const float*, int32, float);
        const float* origin = &Core::StaticRef<float>(0x18A8C50);
        reinterpret_cast<NotifyImpFn>(instVt[17])(m_pInstance, impulse, origin, 0, 1.0f);

        auto* rootLink = reinterpret_cast<uint8*>(reinterpret_cast<uintptr_t*>(m_pBody)[1]);
        auto* linkAngImp = reinterpret_cast<float*>(rootLink + 0x2D0);
        auto* linkImp    = reinterpret_cast<float*>(rootLink + 0x2C0);

        float ax, ay, az;
        CrossVec3(origin[0], origin[1], origin[2], impulse[0], impulse[1], impulse[2], ax, ay, az);

        linkAngImp[0] += ax;
        linkAngImp[1] += ay;
        linkAngImp[2] += az;

        linkImp[0] += impulse[0];
        linkImp[1] += impulse[1];
        linkImp[2] += impulse[2];
    }

    // 0x701050 (vt[37], retn 10h)
    void __thiscall phArticulatedCollider::ApplyPushFromImpulse(const float* /*timeStepVec*/, const float* impulse, const float* pos, int32 component)
    {
        using ApplyImpFn = void(__thiscall*)(phArticulatedCollider*, const float*, const float*, int32, float);
        reinterpret_cast<ApplyImpFn>(m_vftable[35])(this, impulse, pos, component, 1.0f);
    }

    // 0x701080 (vt[38], retn 0Ch)
    void __thiscall phArticulatedCollider::ApplyTurnFromAngImpulse(const float* /*timeStepVec*/, const float* angImpulse, int32 component)
    {
        using ApplyAngImpFn = void(__thiscall*)(phArticulatedCollider*, const float*, int32);
        reinterpret_cast<ApplyAngImpFn>(m_vftable[39])(this, angImpulse, component);
    }

    // 0x7010A0 (vt[39], retn 8)
    void __thiscall phArticulatedCollider::ApplyAngImpulse(const float* angImpulse, int32 component)
    {
        const int32 linkIdx = MapComponentToLink(component);
        auto* link = reinterpret_cast<uint8*>(reinterpret_cast<uintptr_t*>(m_pBody)[linkIdx + 1]);
        auto* linkAngImp = reinterpret_cast<float*>(link + 0x2D0);

        linkAngImp[0] += angImpulse[0];
        linkAngImp[1] += angImpulse[1];
        linkAngImp[2] += angImpulse[2];
    }

    // 0x701120 (vt[40], retn 8)
    void __thiscall phArticulatedCollider::ApplyJointAngImpulse(const float* angImpulse, int32 jointIdx)
    {
        const auto* body = reinterpret_cast<const uint8*>(m_pBody);
        const auto* joint = *reinterpret_cast<const uint8* const*>(body + 0x84 + jointIdx * 4);

        auto* childLink  = *reinterpret_cast<uint8* const*>(joint + 0x1C);
        auto* parentLink = *reinterpret_cast<uint8* const*>(joint + 0x18);

        auto* childAngImp  = reinterpret_cast<float*>(childLink + 0x2D0);
        auto* parentAngImp = reinterpret_cast<float*>(parentLink + 0x2D0);

        childAngImp[0] += angImpulse[0];
        childAngImp[1] += angImpulse[1];
        childAngImp[2] += angImpulse[2];

        const float zero = Core::StaticRef<float>(0xEBDED0);
        parentAngImp[0] += (zero - angImpulse[0]);
        parentAngImp[1] += (zero - angImpulse[1]);
        parentAngImp[2] += (zero - angImpulse[2]);
    }

    // 0x702DE0 (vt[41], retn 8)
    void __thiscall phArticulatedCollider::GetTotalAppliedImpulse(float dt, float* outImpulse)
    {
        outImpulse[0] = 0.0f;
        outImpulse[1] = 0.0f;
        outImpulse[2] = 0.0f;

        const auto* body = reinterpret_cast<const int32*>(m_pBody);
        const int32 numLinks = body[0];
        const auto* links = reinterpret_cast<const uint8* const*>(body + 1);

        for (int32 i = 0; i < numLinks; ++i)
        {
            const auto* link = links[i];
            const auto* linkForce = reinterpret_cast<const float*>(link + 0x2A0);
            const auto* linkImp   = reinterpret_cast<const float*>(link + 0x2C0);

            outImpulse[0] += linkForce[0] * dt + linkImp[0];
            outImpulse[1] += linkForce[1] * dt + linkImp[1];
            outImpulse[2] += linkForce[2] * dt + linkImp[2];
        }
    }

    // 0x701DB0 (vt[42], tail-jmp sub_6F5120)
    void __thiscall phArticulatedCollider::SetVelocity(const float* vel)
    {
        m_vUnk110.x = vel[0];
        m_vUnk110.y = vel[1];
        m_vUnk110.z = vel[2];

        m_vUnk130.x = m_vUnk110.x * m_fMass;
        m_vUnk130.y = m_vUnk110.y * m_fMass;
        m_vUnk130.z = m_vUnk110.z * m_fMass;

        Call_6F5120(&m_vUnk110.x, m_pBody);
    }

    // 0x701E20 (vt[43], tail-jmp sub_6F5120)
    void __thiscall phArticulatedCollider::SetMomentum(const float* momentum)
    {
        m_vUnk130.x = momentum[0];
        m_vUnk130.y = momentum[1];
        m_vUnk130.z = momentum[2];

        using VoidThisFn = void(__thiscall*)(phArticulatedCollider*);
        reinterpret_cast<VoidThisFn>(m_vftable[46])(this);

        Call_6F5120(&m_vUnk110.x, m_pBody);
    }

    // 0x701E70 (vt[44], retn 4)
    void __thiscall phArticulatedCollider::SetAngVelocity(const float* angVel)
    {
        phCollider::SetAngVelocity(angVel);
        Call_6F51F0(&m_vUnk120.x, m_pBody);
    }

    // 0x701EA0 (vt[45], tail-jmp sub_6F51F0)
    void __thiscall phArticulatedCollider::SetAngMomentum(const float* angMomentum)
    {
        m_vUnk140.x = angMomentum[0];
        m_vUnk140.y = angMomentum[1];
        m_vUnk140.z = angMomentum[2];

        using VoidThisFn = void(__thiscall*)(phArticulatedCollider*);
        reinterpret_cast<VoidThisFn>(m_vftable[47])(this);

        Call_6F51F0(&m_vUnk120.x, m_pBody);
    }

    // 0x702F20 (vt[49], retn)
    bool __thiscall phArticulatedCollider::NormalizeMatrix()
    {
        const bool normalized = phCollider::NormalizeMatrix();
        if (normalized)
        {
            const auto* body = reinterpret_cast<const int32*>(m_pBody);
            const int32 numLinks = body[0];
            auto* links = reinterpret_cast<void* const*>(body + 1);
            for (int32 i = 0; i < numLinks; ++i)
            {
                Call_713260(links[i]);
            }
            Call_700B30(this);
        }
        return normalized;
    }

    // 0x7028C0 (vt[50], retn 14h)
    void __thiscall phArticulatedCollider::GetInverseMassMatrixSelf(
        int32 comp1,
        const float* pos1,
        int32 comp2,
        const float* pos2,
        float* outMat)
    {
        alignas(16) float relPos1[4] = {
            pos1[0] - m_matCollider.pos.x,
            pos1[1] - m_matCollider.pos.y,
            pos1[2] - m_matCollider.pos.z,
            0.0f
        };
        alignas(16) float relPos2[4] = {
            pos2[0] - m_matCollider.pos.x,
            pos2[1] - m_matCollider.pos.y,
            pos2[2] - m_matCollider.pos.z,
            0.0f
        };

        const int32 link1 = MapComponentToLink(comp1);
        const int32 link2 = MapComponentToLink(comp2);

        Call_6F4DC0(outMat, relPos2, m_pBody, link1, relPos1, link2);
    }

    // 0x702820 (vt[51], retn 0Ch)
    void __thiscall phArticulatedCollider::GetInverseMassMatrixSelfSingle(int32 comp, const float* pos, float* outMat)
    {
        alignas(16) float relPos[4] = {
            pos[0] - m_matCollider.pos.x,
            pos[1] - m_matCollider.pos.y,
            pos[2] - m_matCollider.pos.z,
            0.0f
        };

        const int32 linkIdx = MapComponentToLink(comp);
        Call_6F47F0(relPos, linkIdx, outMat, m_pBody);
    }
}
