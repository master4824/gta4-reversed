#include "StdInc.h"
#include "Tools/QuickCheckApi.h"
#include "Tools/QuickCheckAutoTraits.hpp"
#include "Rage/phCollider.h"
#include "Rage/phArticulatedCollider.h"
#include "Game/World.h"
#include "Game/Entity.h"
#include "Game/DynamicEntity.h"
#include "Game/Physical.h"
#include "Game/Vehicle.h"
#include "Game/Automobile.h"
#include "Game/Ped.h"
#include "Game/Object.h"
#include "Game/Building.h"
#include "Core/Hook.h"

// Stub for Ped.cpp telemetry hook (normally defined in dllmain.cpp)
void ValidateAndRecordPedMoveBlend(const void*, const void*, const void*, const void*) {}

#include <bit>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <intrin.h>
#include <malloc.h>

namespace
{
    struct alignas(16) RegSnapshot
    {
        uint32_t xmm[8][4];
        uint32_t eax;
        uint32_t ecx;
        uint32_t edx;
        uint32_t ebx;
        uint32_t esi;
        uint32_t edi;
        uint32_t espBefore;
        uint32_t espAfter;
        uint32_t preEbx;
        uint32_t preEsi;
        uint32_t preEdi;
    };

    alignas(16) static const uint32_t kTestXmmPattern[4] = { 0x3FA00000u, 0x3FA00000u, 0x3FA00000u, 0x3FA00000u };

    __declspec(noinline) __declspec(naked) static void __cdecl InvokeThiscallCaptured(
        void* fnAddr,
        void* obj,
        int argCount,
        const uint32_t* args,
        RegSnapshot* outPost)
    {
        __asm {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi

            mov  esi, [ebp+24]
            mov  [esi + 160], ebx
            mov  [esi + 164], esi
            mov  [esi + 168], edi

            mov  eax, [ebp+20]
            mov  ecx, [ebp+16]
            test ecx, ecx
            jle  args_done
        push_loop:
            dec  ecx
            push dword ptr [eax + ecx * 4]
            test ecx, ecx
            jg   push_loop
        args_done:
            mov  [esi + 152], esp

            lea  eax, kTestXmmPattern
            movaps xmm0, [eax]
            movaps xmm1, [eax]
            movaps xmm2, [eax]
            movaps xmm3, [eax]
            movaps xmm4, [eax]
            movaps xmm5, [eax]
            movaps xmm6, [eax]
            movaps xmm7, [eax]
            mov  eax, 0x5A5A5A5Au
            mov  edx, 0x5A5A5A5Au
            mov  ecx, [ebp+12]
            call dword ptr [ebp+8]

            push edi
            mov  edi, [ebp+24]
            mov  [edi + 128], eax
            mov  [edi + 132], ecx
            mov  [edi + 136], edx
            mov  [edi + 140], ebx
            mov  [edi + 144], esi
            pop  eax
            mov  [edi + 148], eax
            mov  [edi + 156], esp

            movups [edi + 0x00], xmm0
            movups [edi + 0x10], xmm1
            movups [edi + 0x20], xmm2
            movups [edi + 0x30], xmm3
            movups [edi + 0x40], xmm4
            movups [edi + 0x50], xmm5
            movups [edi + 0x60], xmm6
            movups [edi + 0x70], xmm7

            mov  esp, ebp
            sub  esp, 12
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    __declspec(noinline) __declspec(naked) static void __cdecl InvokeCdecl1Captured(
        void* fnAddr,
        void* arg0,
        RegSnapshot* outPost)
    {
        __asm {
            push ebp
            mov  ebp, esp
            push ebx
            push esi
            push edi

            mov  esi, [ebp+16]
            mov  [esi + 160], ebx
            mov  [esi + 164], esi
            mov  [esi + 168], edi

            push dword ptr [ebp+12]
            mov  [esi + 152], esp

            lea  eax, kTestXmmPattern
            movaps xmm0, [eax]
            movaps xmm1, [eax]
            movaps xmm2, [eax]
            movaps xmm3, [eax]
            movaps xmm4, [eax]
            movaps xmm5, [eax]
            movaps xmm6, [eax]
            movaps xmm7, [eax]
            mov  eax, 0x5A5A5A5Au
            mov  edx, 0x5A5A5A5Au
            call dword ptr [ebp+8]
            add  esp, 4

            push edi
            mov  edi, [ebp+16]
            mov  [edi + 128], eax
            mov  [edi + 132], ecx
            mov  [edi + 136], edx
            mov  [edi + 140], ebx
            mov  [edi + 144], esi
            pop  eax
            mov  [edi + 148], eax
            mov  [edi + 156], esp

            movups [edi + 0x00], xmm0
            movups [edi + 0x10], xmm1
            movups [edi + 0x20], xmm2
            movups [edi + 0x30], xmm3
            movups [edi + 0x40], xmm4
            movups [edi + 0x50], xmm5
            movups [edi + 0x60], xmm6
            movups [edi + 0x70], xmm7

            mov  esp, ebp
            sub  esp, 12
            pop  edi
            pop  esi
            pop  ebx
            pop  ebp
            ret
        }
    }

    static bool SafeInvoke(
        bool isCdecl1,
        void* fnAddr,
        void* obj,
        int argCount,
        const uint32_t* args,
        RegSnapshot* outPost,
        uint32_t* outExc)
    {
        __try
        {
            if (isCdecl1)
                InvokeCdecl1Captured(fnAddr, obj, outPost);
            else
                InvokeThiscallCaptured(fnAddr, obj, argCount, args, outPost);
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            *outExc = GetExceptionCode();
            return false;
        }
    }

    static int32_t FloatToOrderedInt(uint32_t bits)
    {
        return (bits & 0x80000000u)
            ? static_cast<int32_t>(0x80000000u - bits)
            : static_cast<int32_t>(bits);
    }

    enum class DiffKind { Exact, FloatUlpOk, RealFail };

    static DiffKind CompareDword(uint32_t a, uint32_t b, bool isStrictIntOrPtr)
    {
        if (a == b) return DiffKind::Exact;
        if (isStrictIntOrPtr) return DiffKind::RealFail;
        if (((a | b) & 0x7FFFFFFFu) == 0) return DiffKind::FloatUlpOk;

        float fa = 0.0f, fb = 0.0f;
        std::memcpy(&fa, &a, 4);
        std::memcpy(&fb, &b, 4);
        if (!std::isfinite(fa) || !std::isfinite(fb)) return DiffKind::RealFail;

        const int64_t ulp = std::llabs(
            static_cast<int64_t>(FloatToOrderedInt(a)) -
            static_cast<int64_t>(FloatToOrderedInt(b)));
        if (ulp <= 2 || std::fabsf(fa - fb) <= 1e-6f) return DiffKind::FloatUlpOk;

        return DiffKind::RealFail;
    }

    static bool IsVec3PadOffset(size_t off)
    {
        // Vec3 16-byte w-padding lanes in phCollider (+0x11C..+0x1AC)
        if (off >= 0x11C && off <= 0x1AC && (off & 0xF) == 0xC) return true;
        return false;
    }

    static bool IsStrictColliderOffset(size_t off)
    {
        if (off < 0x20) return true;
        if (off >= 0x290 && off < 0x2A0) return true;
        return false;
    }

    static uint32_t ComputeChangedMask(const RegSnapshot& s, int argCount, bool isCdecl1)
    {
        uint32_t mask = 0;
        if (s.eax != 0x5A5A5A5Au) mask |= QuickCheck::CLOBBER_EAX;
        if (s.edx != 0x5A5A5A5Au) mask |= QuickCheck::CLOBBER_EDX;
        if (s.ebx != s.preEbx || s.esi != s.preEsi || s.edi != s.preEdi)
            mask |= QuickCheck::CLOBBER_EBX;
        const uint32_t expEsp = isCdecl1 ? (s.espBefore + 4) : (s.espBefore + static_cast<uint32_t>(argCount * 4));
        if (s.espAfter != expEsp)
            mask |= QuickCheck::CLOBBER_ESP;

        for (int r = 0; r < 8; ++r)
        {
            if (std::memcmp(s.xmm[r], kTestXmmPattern, 16) != 0)
                mask |= (QuickCheck::CLOBBER_XMM0 << r);
        }
        return mask;
    }

    static void FormatClobbers(uint32_t mask, char* buf, size_t bufSize)
    {
        if (mask == 0)
        {
            std::snprintf(buf, bufSize, "None");
            return;
        }
        buf[0] = '\0';
        auto append = [&](const char* tok)
        {
            if (buf[0] != '\0') std::strncat(buf, " ", bufSize - std::strlen(buf) - 1);
            std::strncat(buf, tok, bufSize - std::strlen(buf) - 1);
        };
        if (mask & QuickCheck::CLOBBER_ESP) append("ESP!");
        if (mask & QuickCheck::CLOBBER_EBX) append("CALLEE!");
        if (mask & QuickCheck::CLOBBER_EAX) append("EAX");
        if (mask & QuickCheck::CLOBBER_ECX) append("ECX");
        if (mask & QuickCheck::CLOBBER_EDX) append("EDX");
        for (int r = 0; r < 8; ++r)
        {
            if (mask & (QuickCheck::CLOBBER_XMM0 << r))
            {
                char x[8];
                std::snprintf(x, sizeof(x), "XMM%d", r);
                append(x);
            }
        }
    }

    static void FlipMatrixUpsideDown(float* m)
    {
        m[0] = -m[0]; m[1] = -m[1]; m[2]  = -m[2];
        m[8] = -m[8]; m[9] = -m[9]; m[10] = -m[10];
    }

    enum class RetKind { Void, Int, Bool, Float };

    static QuickCheck::Report CompareColliderEx(
        const char* name,
        uint32_t origRva,
        void* cppAddr,
        const uint8_t* srcCol,
        size_t objSize,
        bool hasSleep, const uint8_t* srcSleep,
        bool hasInst,  const uint8_t* srcInst,
        bool upsideDown,
        int argCount,
        const uint32_t* args,
        RetKind retKind,
        bool inject1ByteBug = false)
    {
        QuickCheck::Report rep{};
        std::snprintf(rep.name, sizeof(rep.name), "%s", name);
        rep.origAddr = origRva;
        rep.firstDiffOffset = -1;

        auto* copyOrig = static_cast<uint8_t*>(_aligned_malloc(objSize, 16));
        auto* copyCpp  = static_cast<uint8_t*>(_aligned_malloc(objSize, 16));
        std::memcpy(copyOrig, srcCol, objSize);
        std::memcpy(copyCpp,  srcCol, objSize);

        if (upsideDown)
        {
            FlipMatrixUpsideDown(reinterpret_cast<float*>(copyOrig + 0xD0));
            FlipMatrixUpsideDown(reinterpret_cast<float*>(copyCpp  + 0xD0));
        }

        uint8_t* sleepOrig = nullptr;
        uint8_t* sleepCpp  = nullptr;
        void* origSleepPtr = *reinterpret_cast<void**>(copyOrig + 0x18);
        if (hasSleep)
        {
            sleepOrig = static_cast<uint8_t*>(_aligned_malloc(0x60, 16));
            sleepCpp  = static_cast<uint8_t*>(_aligned_malloc(0x60, 16));
            std::memcpy(sleepOrig, srcSleep, 0x60);
            std::memcpy(sleepCpp,  srcSleep, 0x60);
            *reinterpret_cast<void**>(copyOrig + 0x18) = sleepOrig;
            *reinterpret_cast<void**>(copyCpp  + 0x18) = sleepCpp;
        }

        uint8_t* instOrig = nullptr;
        uint8_t* instCpp  = nullptr;
        void* origInstPtr = *reinterpret_cast<void**>(copyOrig + 0x10);
        if (hasInst)
        {
            instOrig = static_cast<uint8_t*>(_aligned_malloc(0x100, 16));
            instCpp  = static_cast<uint8_t*>(_aligned_malloc(0x100, 16));
            std::memcpy(instOrig, srcInst, 0x100);
            std::memcpy(instCpp,  srcInst, 0x100);
            if (upsideDown)
            {
                FlipMatrixUpsideDown(reinterpret_cast<float*>(instOrig + 0x10));
                FlipMatrixUpsideDown(reinterpret_cast<float*>(instCpp  + 0x10));
            }
            *reinterpret_cast<void**>(copyOrig + 0x10) = instOrig;
            *reinterpret_cast<void**>(copyCpp  + 0x10) = instCpp;
        }

        volatile uint64_t* pRng = reinterpret_cast<volatile uint64_t*>(Core::Rebase(0x108BCA0));
        const uint64_t rngStart = *pRng;
        const unsigned int mxcsrStart = _mm_getcsr();

        RegSnapshot postOrig{}, postCpp{};
        uint32_t exc = 0;
        void* origAddr = reinterpret_cast<void*>(Core::Rebase(origRva));

        if (!SafeInvoke(false, origAddr, copyOrig, argCount, args, &postOrig, &exc))
        {
            *pRng = rngStart;
            _mm_setcsr(mxcsrStart);
            rep.crashed = true;
            rep.exceptionCode = exc;
            std::snprintf(rep.detail, sizeof(rep.detail), "ORIG CRASH 0x%08X", exc);
        }
        else
        {
            const uint64_t rngOrigAfter = *pRng;
            *pRng = rngStart;
            _mm_setcsr(mxcsrStart);

            if (!SafeInvoke(false, cppAddr, copyCpp, argCount, args, &postCpp, &exc))
            {
                *pRng = rngStart;
                _mm_setcsr(mxcsrStart);
                rep.crashed = true;
                rep.exceptionCode = exc;
                std::snprintf(rep.detail, sizeof(rep.detail), "CPP CRASH 0x%08X", exc);
            }
            else
            {
                const uint64_t rngCppAfter = *pRng;
                *pRng = rngStart;
                _mm_setcsr(mxcsrStart);

                if (inject1ByteBug)
                    *reinterpret_cast<float*>(copyCpp + 0x110) += 0.001f;

                *reinterpret_cast<void**>(copyOrig + 0x18) = origSleepPtr;
                *reinterpret_cast<void**>(copyCpp  + 0x18) = origSleepPtr;
                *reinterpret_cast<void**>(copyOrig + 0x10) = origInstPtr;
                *reinterpret_cast<void**>(copyCpp  + 0x10) = origInstPtr;

                bool sawUlp = false;
                auto checkBlock = [&](const uint8_t* a, const uint8_t* b, size_t bytes, int32_t baseOff, bool allStrict, bool colliderStrict)
                {
                    for (size_t off = 0; off + 4 <= bytes; off += 4)
                    {
                        if (colliderStrict && IsVec3PadOffset(off)) continue;
                        uint32_t va = 0, vb = 0;
                        std::memcpy(&va, a + off, 4);
                        std::memcpy(&vb, b + off, 4);
                        const bool strict = allStrict || (colliderStrict && IsStrictColliderOffset(off));
                        const DiffKind dk = CompareDword(va, vb, strict);
                        if (dk == DiffKind::FloatUlpOk)
                            sawUlp = true;
                        else if (dk == DiffKind::RealFail && rep.firstDiffOffset == -1)
                        {
                            rep.firstDiffOffset = baseOff + static_cast<int32_t>(off);
                            rep.origValAtDiff = va;
                            rep.cppValAtDiff  = vb;
                        }
                    }
                };

                checkBlock(copyOrig, copyCpp, objSize, 0, false, true);
                if (hasSleep) checkBlock(sleepOrig, sleepCpp, 0x40, 0x1000, true, false);
                if (hasInst)  checkBlock(instOrig,  instCpp,  0x80, 0x2000, false, false);

                rep.origRet = postOrig.eax;
                rep.cppRet  = postCpp.eax;
                bool retMatch = true;
                bool upperBitWarn = false;
                if (retKind == RetKind::Bool)
                {
                    retMatch = ((postOrig.eax & 0xFFu) == (postCpp.eax & 0xFFu));
                    if (retMatch && postOrig.eax != postCpp.eax) upperBitWarn = true;
                }
                else if (retKind == RetKind::Int)
                {
                    retMatch = (postOrig.eax == postCpp.eax);
                }

                const uint32_t origDirt = ComputeChangedMask(postOrig, argCount, false);
                const uint32_t cppDirt  = ComputeChangedMask(postCpp,  argCount, false);
                rep.clobberMask = cppDirt & ~origDirt;
                if (postOrig.ecx == reinterpret_cast<uint32_t>(copyOrig) &&
                    postCpp.ecx  != reinterpret_cast<uint32_t>(copyCpp))
                {
                    rep.clobberMask |= QuickCheck::CLOBBER_ECX;
                }

                char clobBuf[64]{};
                FormatClobbers(rep.clobberMask, clobBuf, sizeof(clobBuf));

                if (rngOrigAfter != rngCppAfter && rep.firstDiffOffset == -1)
                {
                    std::snprintf(rep.detail, sizeof(rep.detail), "RNG mismatch | Clob: %s", clobBuf);
                    rep.passed = false;
                }
                else if (rep.firstDiffOffset != -1)
                {
                    std::snprintf(rep.detail, sizeof(rep.detail), "Mem +0x%X (0x%08X vs 0x%08X) | Clob: %s",
                        rep.firstDiffOffset, rep.origValAtDiff, rep.cppValAtDiff, clobBuf);
                    rep.passed = false;
                }
                else if (!retMatch)
                {
                    std::snprintf(rep.detail, sizeof(rep.detail), "Ret 0x%08X vs 0x%08X | Clob: %s",
                        rep.origRet, rep.cppRet, clobBuf);
                    rep.passed = false;
                }
                else
                {
                    rep.passed = true;
                    rep.ulpOnly = sawUlp;
                    if (rep.clobberMask != 0 || upperBitWarn)
                    {
                        std::snprintf(rep.detail, sizeof(rep.detail), "%s%s%s",
                            sawUlp ? "1-2 ULP | " : "",
                            upperBitWarn ? "BOOL-UPPER | " : "",
                            clobBuf);
                    }
                    else
                    {
                        std::snprintf(rep.detail, sizeof(rep.detail), sawUlp ? "Match (<=2 ULP)" : "Exact match");
                    }
                }
            }
        }

        if (sleepOrig) _aligned_free(sleepOrig);
        if (sleepCpp)  _aligned_free(sleepCpp);
        if (instOrig)  _aligned_free(instOrig);
        if (instCpp)   _aligned_free(instCpp);
        _aligned_free(copyOrig);
        _aligned_free(copyCpp);
        return rep;
    }

    static QuickCheck::Report CompareGenericObj(
        const char* name,
        uint32_t origRva,
        void* cppAddr,
        const uint8_t* srcObj,
        size_t objSize,
        size_t matOffInObj,
        const uint8_t* srcMat,
        bool isCdecl1,
        int argCount,
        const uint32_t* args,
        RetKind retKind)
    {
        QuickCheck::Report rep{};
        std::snprintf(rep.name, sizeof(rep.name), "%s", name);
        rep.origAddr = origRva;
        rep.firstDiffOffset = -1;

        auto* copyOrig = static_cast<uint8_t*>(_aligned_malloc(objSize, 16));
        auto* copyCpp  = static_cast<uint8_t*>(_aligned_malloc(objSize, 16));
        std::memcpy(copyOrig, srcObj, objSize);
        std::memcpy(copyCpp,  srcObj, objSize);

        uint8_t* matOrig = nullptr;
        uint8_t* matCpp  = nullptr;
        void* origMatPtr = nullptr;
        if (srcMat && matOffInObj != 0)
        {
            origMatPtr = *reinterpret_cast<void**>(copyOrig + matOffInObj);
            matOrig = static_cast<uint8_t*>(_aligned_malloc(0x40, 16));
            matCpp  = static_cast<uint8_t*>(_aligned_malloc(0x40, 16));
            std::memcpy(matOrig, srcMat, 0x40);
            std::memcpy(matCpp,  srcMat, 0x40);
            *reinterpret_cast<void**>(copyOrig + matOffInObj) = matOrig;
            *reinterpret_cast<void**>(copyCpp  + matOffInObj) = matCpp;
        }

        volatile uint64_t* pRng = reinterpret_cast<volatile uint64_t*>(Core::Rebase(0x108BCA0));
        const uint64_t rngStart = *pRng;
        const unsigned int mxcsrStart = _mm_getcsr();

        RegSnapshot postOrig{}, postCpp{};
        uint32_t exc = 0;
        void* origAddr = reinterpret_cast<void*>(Core::Rebase(origRva));

        if (!SafeInvoke(isCdecl1, origAddr, copyOrig, argCount, args, &postOrig, &exc))
        {
            *pRng = rngStart; _mm_setcsr(mxcsrStart);
            rep.crashed = true; rep.exceptionCode = exc;
            std::snprintf(rep.detail, sizeof(rep.detail), "ORIG CRASH 0x%08X", exc);
        }
        else
        {
            *pRng = rngStart; _mm_setcsr(mxcsrStart);
            if (!SafeInvoke(isCdecl1, cppAddr, copyCpp, argCount, args, &postCpp, &exc))
            {
                *pRng = rngStart; _mm_setcsr(mxcsrStart);
                rep.crashed = true; rep.exceptionCode = exc;
                std::snprintf(rep.detail, sizeof(rep.detail), "CPP CRASH 0x%08X", exc);
            }
            else
            {
                *pRng = rngStart; _mm_setcsr(mxcsrStart);
                if (srcMat && matOffInObj != 0)
                {
                    *reinterpret_cast<void**>(copyOrig + matOffInObj) = origMatPtr;
                    *reinterpret_cast<void**>(copyCpp  + matOffInObj) = origMatPtr;
                }

                bool sawUlp = false;
                for (size_t off = 0; off + 4 <= objSize; off += 4)
                {
                    uint32_t va = 0, vb = 0;
                    std::memcpy(&va, copyOrig + off, 4);
                    std::memcpy(&vb, copyCpp  + off, 4);
                    const DiffKind dk = CompareDword(va, vb, false);
                    if (dk == DiffKind::FloatUlpOk) sawUlp = true;
                    else if (dk == DiffKind::RealFail && rep.firstDiffOffset == -1)
                    {
                        rep.firstDiffOffset = static_cast<int32_t>(off);
                        rep.origValAtDiff = va;
                        rep.cppValAtDiff  = vb;
                    }
                }

                rep.origRet = postOrig.eax;
                rep.cppRet  = postCpp.eax;
                bool retMatch = true;
                bool upperBitWarn = false;
                if (retKind == RetKind::Bool)
                {
                    retMatch = ((postOrig.eax & 0xFFu) == (postCpp.eax & 0xFFu));
                    if (retMatch && postOrig.eax != postCpp.eax) upperBitWarn = true;
                }
                else if (retKind == RetKind::Int)
                {
                    retMatch = (postOrig.eax == postCpp.eax);
                }

                const uint32_t origDirt = ComputeChangedMask(postOrig, argCount, isCdecl1);
                const uint32_t cppDirt  = ComputeChangedMask(postCpp,  argCount, isCdecl1);
                rep.clobberMask = cppDirt & ~origDirt;

                char clobBuf[64]{};
                FormatClobbers(rep.clobberMask, clobBuf, sizeof(clobBuf));

                if (rep.firstDiffOffset != -1)
                {
                    std::snprintf(rep.detail, sizeof(rep.detail), "Mem +0x%X (0x%08X vs 0x%08X) | Clob: %s",
                        rep.firstDiffOffset, rep.origValAtDiff, rep.cppValAtDiff, clobBuf);
                    rep.passed = false;
                }
                else if (!retMatch)
                {
                    std::snprintf(rep.detail, sizeof(rep.detail), "Ret 0x%08X vs 0x%08X | Clob: %s",
                        rep.origRet, rep.cppRet, clobBuf);
                    rep.passed = false;
                }
                else
                {
                    rep.passed = true;
                    rep.ulpOnly = sawUlp;
                    if (rep.clobberMask != 0 || upperBitWarn)
                        std::snprintf(rep.detail, sizeof(rep.detail), "%s%s%s", sawUlp ? "1-2 ULP | " : "", upperBitWarn ? "BOOL-UPPER | " : "", clobBuf);
                    else
                        std::snprintf(rep.detail, sizeof(rep.detail), sawUlp ? "Match (<=2 ULP)" : "Exact match");
                }
            }
        }

        if (matOrig) _aligned_free(matOrig);
        if (matCpp)  _aligned_free(matCpp);
        _aligned_free(copyOrig);
        _aligned_free(copyCpp);
        return rep;
    }
}

extern "C" __declspec(dllexport) int __cdecl RunQuickCheckBatch(
    const QuickCheck::FrozenSnapshot* snap,
    QuickCheck::Report* outReports,
    int maxReports)
{
    static bool s_inited = false;
    if (!s_inited)
    {
        rage::phCollider::InitCallTargetsOnly();
        rage::phArticulatedCollider::InitCallTargetsOnly();
        s_inited = true;
    }

    if (!snap || !snap->valid || !outReports || maxReports <= 0)
        return 0;

    int count = 0;
    auto push = [&](const QuickCheck::Report& r)
    {
        if (count < maxReports) outReports[count++] = r;
    };

    alignas(16) float dtVec[4]  = { 1.0f / 30.0f, 1.0f / 30.0f, 1.0f / 30.0f, 0.0f };
    alignas(16) float vecIn[4]  = { 1.5f, -2.25f, 0.75f, 0.0f };
    alignas(16) float posIn[4]  = { 0.3f, 0.4f, -0.2f, 0.0f };

    const uint32_t dtArg[1]      = { reinterpret_cast<uint32_t>(dtVec) };
    const uint32_t vecArg[1]     = { reinterpret_cast<uint32_t>(vecIn) };
    const uint32_t forceArgs[3]  = { reinterpret_cast<uint32_t>(vecIn), reinterpret_cast<uint32_t>(posIn), 0 };
    const uint32_t impArgs[4]    = { reinterpret_cast<uint32_t>(vecIn), reinterpret_cast<uint32_t>(posIn), 0, 0x3F800000u };
    const uint32_t pushImpArgs[4]= { reinterpret_cast<uint32_t>(vecIn), reinterpret_cast<uint32_t>(posIn), reinterpret_cast<uint32_t>(posIn), 0 };

    FILE* traceFp = std::fopen("quickcheck_trace.txt", "w");
    auto traceLog = [&](const char* msg)
    {
        if (traceFp)
        {
            std::fprintf(traceFp, "%s\n", msg);
            std::fflush(traceFp);
        }
    };
    traceLog("BEGIN RunQuickCheckBatch");

    // 1. Sanity checks
    traceLog("[SANITY] Orig vs Orig");
    push(CompareColliderEx("[SANITY] Orig vs Orig", 0x69D760,
        reinterpret_cast<void*>(Core::Rebase(0x69D760)),
        snap->collider, snap->colliderSize, snap->hasSleep, snap->sleep, snap->hasInst, snap->inst,
        snap->syntheticUpsideDown, 1, dtArg, RetKind::Void, false));
    push(CompareColliderEx("[SANITY] Intentional +0.001f", 0x69D760,
        reinterpret_cast<void*>(Core::Rebase(0x69D760)),
        snap->collider, snap->colliderSize, snap->hasSleep, snap->sleep, snap->hasInst, snap->inst,
        snap->syntheticUpsideDown, 1, dtArg, RetKind::Void, true));

    // 2. phCollider suite (23 funcs)
    auto testCol = [&](const char* name, uint32_t rva, void* cpp, int argc, const uint32_t* args, RetKind rk)
    {
        traceLog(name);
        push(CompareColliderEx(name, rva, cpp,
            snap->collider, snap->colliderSize, snap->hasSleep, snap->sleep, snap->hasInst, snap->inst,
            snap->syntheticUpsideDown, argc, args, rk));
    };

    testCol("phCollider::Reset", 0x69CBA0, std::bit_cast<void*>(&rage::phCollider::Reset), 0, nullptr, RetKind::Void);
    testCol("phCollider::Freeze", 0x69CDF0, std::bit_cast<void*>(&rage::phCollider::Freeze), 0, nullptr, RetKind::Void);
    testCol("phCollider::ZeroForces", 0x69CE60, std::bit_cast<void*>(&rage::phCollider::ZeroForces), 0, nullptr, RetKind::Void);
    testCol("phCollider::UpdatePositionFromVel", 0x69D390, std::bit_cast<void*>(&rage::phCollider::UpdatePositionFromVelocity), 1, dtArg, RetKind::Void);
    testCol("phCollider::SetColliderMatFromInst", 0x69EC40, std::bit_cast<void*>(&rage::phCollider::SetColliderMatrixFromInstance), 0, nullptr, RetKind::Void);
    testCol("phCollider::UpdateVelocity", 0x69D760, std::bit_cast<void*>(&rage::phCollider::UpdateVelocity), 1, dtArg, RetKind::Void);
    testCol("phCollider::UpdateVelFromImpulse", 0x69DD00, std::bit_cast<void*>(&rage::phCollider::UpdateVelocityFromImpulse), 1, dtArg, RetKind::Void);
    testCol("phCollider::UpdateVelocityImplicit", 0x69DE50, std::bit_cast<void*>(&rage::phCollider::UpdateVelocityImplicit), 1, dtArg, RetKind::Void);
    testCol("phCollider::UpdateInstFromCollider", 0x69D690, std::bit_cast<void*>(&rage::phCollider::UpdateInstanceFromCollider), 0, nullptr, RetKind::Void);
    testCol("phCollider::ApplyGravity", 0x69FF30, std::bit_cast<void*>(&rage::phCollider::ApplyGravity), 0, nullptr, RetKind::Void);
    testCol("phCollider::DampMotion", 0x69FFE0, std::bit_cast<void*>(&rage::phCollider::DampMotion), 1, dtArg, RetKind::Void);
    testCol("phCollider::ApplyPush", 0x6A0760, std::bit_cast<void*>(&rage::phCollider::ApplyPush), 3, forceArgs, RetKind::Void);
    testCol("phCollider::ApplyTurn", 0x6A0890, std::bit_cast<void*>(&rage::phCollider::ApplyTurn), 1, vecArg, RetKind::Void);
    testCol("phCollider::ApplyForce", 0x6A10F0, std::bit_cast<void*>(&rage::phCollider::ApplyForce), 3, forceArgs, RetKind::Void);
    testCol("phCollider::ApplyImpulse", 0x6A0B10, std::bit_cast<void*>(&rage::phCollider::ApplyImpulse), 4, impArgs, RetKind::Void);
    testCol("phCollider::ApplyPushFromImpulse", 0x6A0C10, std::bit_cast<void*>(&rage::phCollider::ApplyPushFromImpulse), 4, pushImpArgs, RetKind::Void);
    testCol("phCollider::ApplyTurnFromAngImpulse", 0x6A0E50, std::bit_cast<void*>(&rage::phCollider::ApplyTurnFromAngImpulse), 3, forceArgs, RetKind::Void);
    testCol("phCollider::SetVelocity", 0x6A1290, std::bit_cast<void*>(&rage::phCollider::SetVelocity), 1, vecArg, RetKind::Void);
    testCol("phCollider::SetMomentum", 0x6A1300, std::bit_cast<void*>(&rage::phCollider::SetMomentum), 1, vecArg, RetKind::Void);
    testCol("phCollider::SetAngVelocity", 0x6A1330, std::bit_cast<void*>(&rage::phCollider::SetAngVelocity), 1, vecArg, RetKind::Void);
    testCol("phCollider::UpdateVelFromMom", 0x6A1450, std::bit_cast<void*>(&rage::phCollider::UpdateVelocityFromMomentum), 0, nullptr, RetKind::Void);
    testCol("phCollider::UpdateAngVelFromAngMom", 0x6A14A0, std::bit_cast<void*>(&rage::phCollider::UpdateAngVelocityFromAngMomentum), 0, nullptr, RetKind::Void);
    testCol("phCollider::NormalizeMatrix", 0x6A1620, std::bit_cast<void*>(&rage::phCollider::NormalizeMatrix), 0, nullptr, RetKind::Bool);

    // 3. phArticulatedCollider suite (if ragdoll ped captured)
    if (snap->hasArt)
    {
        auto testArt = [&](const char* name, uint32_t rva, void* cpp, int argc, const uint32_t* args, RetKind rk)
        {
            traceLog(name);
            push(CompareColliderEx(name, rva, cpp,
                snap->artCollider, 0x2F0, snap->hasArtSleep, snap->artSleep, snap->hasArtInst, snap->artInst,
                snap->syntheticUpsideDown, argc, args, rk));
        };
        testArt("phArt::Freeze", 0x6FEE70, std::bit_cast<void*>(&rage::phArticulatedCollider::Freeze), 0, nullptr, RetKind::Void);
        testArt("phArt::ZeroForces", 0x6FEEF0, std::bit_cast<void*>(&rage::phArticulatedCollider::ZeroForces), 0, nullptr, RetKind::Void);
        testArt("phArt::ApplyGravity", 0x701480, std::bit_cast<void*>(&rage::phArticulatedCollider::ApplyGravity), 0, nullptr, RetKind::Void);
        testArt("phArt::DampMotion", 0x7014B0, std::bit_cast<void*>(&rage::phArticulatedCollider::DampMotion), 1, dtArg, RetKind::Void);
        testArt("phArt::ApplyForce", 0x702020, std::bit_cast<void*>(&rage::phArticulatedCollider::ApplyForce), 3, forceArgs, RetKind::Void);
        testArt("phArt::ApplyImpulse", 0x701EF0, std::bit_cast<void*>(&rage::phArticulatedCollider::ApplyImpulse), 4, impArgs, RetKind::Void);
        testArt("phArt::SetVelocity", 0x701DB0, std::bit_cast<void*>(&rage::phArticulatedCollider::SetVelocity), 1, vecArg, RetKind::Void);
        testArt("phArt::NormalizeMatrix", 0x702F20, std::bit_cast<void*>(&rage::phArticulatedCollider::NormalizeMatrix), 0, nullptr, RetKind::Bool);
    }

    // 4. CPhysicsWorld suite (operates on fragInst* / phInst*)
    if (snap->hasInst)
    {
        const uint32_t zeroArg[1] = { 0 };
        const uint32_t cacheArgs[4] = { 0, 0, 0, 0 };
        const uint32_t wImpArgs[4]  = { reinterpret_cast<uint32_t>(vecIn), reinterpret_cast<uint32_t>(posIn), 0, 0x3F800000u };

        traceLog("CPhysicsWorld::GetCompHealth");
        push(CompareGenericObj("CPhysicsWorld::GetCompHealth", 0x51A0E0,
            std::bit_cast<void*>(&CPhysicsWorld::GetComponentHealth),
            snap->inst, 0x100, 0, nullptr, false, 1, zeroArg, RetKind::Float));
    }

    // 5. CAutomobile suite (if vehicle captured)
    if (snap->hasAuto)
    {
        const uint32_t zeroArg[1] = { 0 };
        const uint32_t oneArg[1]  = { 1 };

        auto testAuto = [&](const char* name, uint32_t rva, void* cpp, bool isCdecl1, int argc, const uint32_t* args, RetKind rk)
        {
            traceLog(name);
            push(CompareGenericObj(name, rva, cpp,
                snap->autoData, sizeof(CAutomobile), 0x20,
                snap->hasAutoMatrix ? snap->autoMatrix : nullptr,
                isCdecl1, argc, args, rk));
        };

        testAuto("CAutomobile::SetTaxiLight", 0xBFDBA0, std::bit_cast<void*>(&CAutomobile::SetTaxiLight), false, 1, oneArg, RetKind::Void);
        testAuto("CAutomobile::IsSubmergingInWater", 0xBFE300, std::bit_cast<void*>(&CAutomobile::IsSubmergingInWater), false, 0, nullptr, RetKind::Bool);
        testAuto("CAutomobile::GetSeatLayoutType", 0xBFD930, std::bit_cast<void*>(&CAutomobile::GetSeatLayoutType), false, 0, nullptr, RetKind::Int);
        testAuto("CAutomobile::ResetWheels", 0xBFE050, std::bit_cast<void*>(&CAutomobile::ResetWheels), false, 0, nullptr, RetKind::Void);
        testAuto("CAutomobile::InitDoors", 0xBFE0A0, std::bit_cast<void*>(&CAutomobile::InitDoors), false, 0, nullptr, RetKind::Void);
        testAuto("CAutomobile::ProcessAutoCloseDoors", 0xBFDEB0, std::bit_cast<void*>(&CAutomobile::ProcessAutoCloseDoors), false, 0, nullptr, RetKind::Void);
        testAuto("CAutomobile::UpdateWheelBounds", 0xBFE480, std::bit_cast<void*>(&CAutomobile::UpdateWheelBounds), false, 1, zeroArg, RetKind::Void);
        testAuto("CAutomobile::ProcessControl", 0xBFE870, std::bit_cast<void*>(&CAutomobile::ProcessControl), false, 0, nullptr, RetKind::Bool);
        testAuto("CAutomobile::ProcessVehicleControl", 0xC00D00, std::bit_cast<void*>(&CAutomobile::ProcessVehicleControl), false, 0, nullptr, RetKind::Void);
        testAuto("CAutomobile::UpdateCarAI", 0xBFC020, std::bit_cast<void*>(&CAutomobile::UpdateCarAI), true, 0, nullptr, RetKind::Void);
        testAuto("CAutomobile::ProcessWheelProbes", 0xC00680, std::bit_cast<void*>(&CAutomobile::ProcessWheelProbes), false, 1, zeroArg, RetKind::Void);
        const uint32_t physArgs[3] = { 0x3D088889u, 0, 0 };
        testAuto("CAutomobile::ProcessPhysics", 0xC012E0, std::bit_cast<void*>(&CAutomobile::ProcessPhysics), false, 3, physArgs, RetKind::Int);
        testAuto("CAutomobile::GetDummyCollider", 0x8B8720, std::bit_cast<void*>(&CAutomobile::GetDummyCollider), false, 0, nullptr, RetKind::Int);
        testAuto("CAutomobile::GetNetworkObjType", 0x8B4D70, std::bit_cast<void*>(&CAutomobile::GetNetworkObjectType), false, 0, nullptr, RetKind::Int);
        testAuto("CAutomobile::GetGroundZOffset", 0x8B8710, std::bit_cast<void*>(&CAutomobile::GetGroundZOffset), false, 0, nullptr, RetKind::Float);
    }

    // 6. Auto-generated registry across all hooked classes (qc_registry_gen.inl)
    enum QcPoolKind
    {
        QC_POOL_SKIP = 0,
        QC_POOL_COLLIDER,
        QC_POOL_ART_COLLIDER,
        QC_POOL_INST,
        QC_POOL_AUTO,
        QC_POOL_PED,
        QC_POOL_OBJECT,
        QC_POOL_BUILDING,
    };

    auto getPoolSrc = [&](QcPoolKind pk, const uint8_t*& outPtr, size_t& outSize, size_t& outMatOff, const uint8_t*& outMatPtr) -> bool
    {
        outMatOff = 0; outMatPtr = nullptr;
        switch (pk)
        {
        case QC_POOL_COLLIDER:
            outPtr = snap->collider; outSize = snap->colliderSize; return snap->valid;
        case QC_POOL_ART_COLLIDER:
            outPtr = snap->artCollider; outSize = 0x2F0; return snap->hasArt;
        case QC_POOL_INST:
            outPtr = snap->inst; outSize = 0x100; return snap->hasInst;
        case QC_POOL_AUTO:
            outPtr = snap->autoData; outSize = sizeof(CAutomobile);
            outMatOff = 0x20; outMatPtr = snap->hasAutoMatrix ? snap->autoMatrix : nullptr;
            return snap->hasAuto;
        case QC_POOL_PED:
            outPtr = snap->pedData; outSize = 0x1500; return snap->hasPed;
        case QC_POOL_OBJECT:
            outPtr = snap->objectData; outSize = 0x300; return snap->hasObject;
        case QC_POOL_BUILDING:
            outPtr = snap->buildingData; outSize = 0x100; return snap->hasBuilding;
        default:
            return false;
        }
    };

    const uint32_t synZeroArgs[4] = { 0, 0, 0, 0 };
    auto toRetKind = [](QuickCheck::AutoRetKind k) -> RetKind
    {
        switch (k)
        {
        case QuickCheck::AutoRetKind::Void:  return RetKind::Void;
        case QuickCheck::AutoRetKind::Bool:  return RetKind::Bool;
        case QuickCheck::AutoRetKind::Float: return RetKind::Float;
        default:                             return RetKind::Int;
        }
    };

    #define QC_REG_SKIP(NameStr, Addr, TierStr) ((void)0);
    #define QC_REG_AUTO(Cls, Method, Addr, PoolKind)                                            \
        do {                                                                                    \
            using Traits = QuickCheck::QcFnTraits<decltype(&Cls::Method)>;                      \
            if constexpr (Traits::IsThiscallMember && Traits::CanAutoSynthesize && Traits::ArgStackDwords <= 4) \
            {                                                                                   \
                const uint8_t* srcPtr = nullptr;                                                \
                const uint8_t* matPtr = nullptr;                                                \
                size_t srcSize = 0, matOff = 0;                                                 \
                if (getPoolSrc((PoolKind), srcPtr, srcSize, matOff, matPtr))                    \
                {                                                                               \
                    traceLog(#Cls "::" #Method);                                                \
                    if ((PoolKind) == QC_POOL_COLLIDER)                                         \
                    {                                                                           \
                        push(CompareColliderEx(#Cls "::" #Method, (Addr),                       \
                            std::bit_cast<void*>(&Cls::Method),                                 \
                            snap->collider, snap->colliderSize,                                 \
                            snap->hasSleep, snap->sleep, snap->hasInst, snap->inst,             \
                            snap->syntheticUpsideDown, static_cast<int>(Traits::ArgStackDwords),\
                            synZeroArgs, toRetKind(Traits::RetKind)));                          \
                    }                                                                           \
                    else                                                                        \
                    {                                                                           \
                        push(CompareGenericObj(#Cls "::" #Method, (Addr),                       \
                            std::bit_cast<void*>(&Cls::Method),                                 \
                            srcPtr, srcSize, matOff, matPtr, false,                             \
                            static_cast<int>(Traits::ArgStackDwords), synZeroArgs,              \
                            toRetKind(Traits::RetKind)));                                       \
                    }                                                                           \
                }                                                                               \
            }                                                                                   \
        } while (0);

    #include "qc_registry_gen.inl"

    #undef QC_REG_AUTO
    #undef QC_REG_SKIP

    traceLog("END RunQuickCheckBatch");
    if (traceFp) std::fclose(traceFp);

    return count;
}

// ============================================================================
// Layer 2: 1-Shot Argument Capture + Offline Replay
// ============================================================================
namespace
{
    struct CaptureSlot
    {
        uint32_t    idaAddr;          // +0x00
        void*       origTrampoline;   // +0x04
        void*       cppAddr;          // +0x08
        const char* name;             // +0x0C
        uint16_t    argDwords;        // +0x10
        uint16_t    objBytes;         // +0x12
        uint16_t    capturedObjBytes; // +0x14
        uint8_t     retKind;          // +0x16
        uint8_t     pad17;            // +0x17
        uint32_t    argPtrMask;       // +0x18
        uint32_t    argValidMask;     // +0x1C
        volatile long state;          // +0x20 (0=armed, 1=capturing, 2=captured, 3=tested)
        uint32_t    args[8];          // +0x24
        uint8_t*    objCopy;
        uint8_t*    argStructCopy[8];
    };

    static_assert(offsetof(CaptureSlot, origTrampoline) == 4, "asm offset mismatch");
    static_assert(offsetof(CaptureSlot, state) == 32, "asm offset mismatch");

    static constexpr int kMaxCaptureSlots = 256;
    static CaptureSlot g_CaptureSlots[kMaxCaptureSlots]{};
    static int g_NumCaptureSlots = 0;
    static uint8_t* g_StubPage = nullptr;
    static bool g_CaptureInited = false;

    static size_t ReadableBytes(const void* p, size_t maxWanted)
    {
        if (!p || reinterpret_cast<uintptr_t>(p) < 0x10000u) return 0;
        MEMORY_BASIC_INFORMATION mbi{};
        if (VirtualQuery(p, &mbi, sizeof(mbi)) == 0) return 0;
        if (mbi.State != MEM_COMMIT) return 0;
        const DWORD prot = mbi.Protect & 0xFFu;
        if (prot == PAGE_NOACCESS || prot == PAGE_GUARD) return 0;
        const uintptr_t start = reinterpret_cast<uintptr_t>(p);
        const uintptr_t end = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
        if (start >= end) return 0;
        const size_t avail = static_cast<size_t>(end - start);
        return avail < maxWanted ? avail : maxWanted;
    }

    static void __stdcall OnOneShotCapture(CaptureSlot* slot, void* thisPtr, const uint32_t* pArgs)
    {
        if (!slot || InterlockedCompareExchange(&slot->state, 1, 0) != 0)
            return;

        const size_t nObj = ReadableBytes(thisPtr, slot->objBytes);
        if (nObj < 16 || !slot->objCopy)
        {
            slot->state = 3; // unusable
            return;
        }
        slot->capturedObjBytes = static_cast<uint16_t>(nObj);
        std::memcpy(slot->objCopy, thisPtr, nObj);

        uint32_t validMask = 0;
        for (uint16_t i = 0; i < slot->argDwords && i < 8; ++i)
        {
            slot->args[i] = pArgs[i];
            if ((slot->argPtrMask & (1u << i)) != 0 && slot->argStructCopy[i])
            {
                const void* ptrArg = reinterpret_cast<const void*>(pArgs[i]);
                const size_t nArg = ReadableBytes(ptrArg, 0x100);
                if (nArg >= 16)
                {
                    std::memset(slot->argStructCopy[i], 0, 0x100);
                    std::memcpy(slot->argStructCopy[i], ptrArg, nArg);
                    validMask |= (1u << i);
                }
            }
        }
        slot->argValidMask = validMask;
        MemoryBarrier();
        slot->state = 2;
    }

    __declspec(naked) static void CaptureDispatch()
    {
        __asm
        {
            pushad
            pushfd
            sub  esp, 128
            movups [esp + 0x00], xmm0
            movups [esp + 0x10], xmm1
            movups [esp + 0x20], xmm2
            movups [esp + 0x30], xmm3
            movups [esp + 0x40], xmm4
            movups [esp + 0x50], xmm5
            movups [esp + 0x60], xmm6
            movups [esp + 0x70], xmm7

            mov  eax, [esp + 128 + 36]
            cmp  dword ptr [eax + 32], 0
            jne  skip_cap

            lea  ecx, [esp + 128 + 44]
            mov  edx, [esp + 128 + 28]
            push ecx
            push edx
            push eax
            call OnOneShotCapture

        skip_cap:
            movups xmm0, [esp + 0x00]
            movups xmm1, [esp + 0x10]
            movups xmm2, [esp + 0x20]
            movups xmm3, [esp + 0x30]
            movups xmm4, [esp + 0x40]
            movups xmm5, [esp + 0x50]
            movups xmm6, [esp + 0x60]
            movups xmm7, [esp + 0x70]
            add  esp, 128
            popfd
            popad

            push eax
            mov  eax, [esp + 4]
            mov  eax, [eax + 4]
            mov  [esp + 4], eax
            pop  eax
            ret
        }
    }
}

extern "C" __declspec(dllexport) int __cdecl InitOneShotCapture()
{
    if (g_CaptureInited)
        return g_NumCaptureSlots;
    g_CaptureInited = true;
    g_NumCaptureSlots = 0;

    g_StubPage = static_cast<uint8_t*>(VirtualAlloc(
        nullptr, kMaxCaptureSlots * 16, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!g_StubPage)
        return 0;

    enum QcPoolKindCap
    {
        QC_POOL_SKIP = 0,
        QC_POOL_COLLIDER,
        QC_POOL_ART_COLLIDER,
        QC_POOL_INST,
        QC_POOL_AUTO,
        QC_POOL_PED,
        QC_POOL_OBJECT,
        QC_POOL_BUILDING,
    };

    auto poolObjBytes = [](QcPoolKindCap pk) -> uint16_t
    {
        switch (pk)
        {
        case QC_POOL_COLLIDER:     return 0x300;
        case QC_POOL_ART_COLLIDER: return 0x2F0;
        case QC_POOL_INST:         return 0x100;
        case QC_POOL_AUTO:         return static_cast<uint16_t>(sizeof(CAutomobile));
        case QC_POOL_PED:          return 0x1500;
        case QC_POOL_OBJECT:       return 0x300;
        case QC_POOL_BUILDING:     return 0x100;
        default:                   return 0;
        }
    };

    auto toRetU8 = [](QuickCheck::AutoRetKind k) -> uint8_t
    {
        switch (k)
        {
        case QuickCheck::AutoRetKind::Void:  return static_cast<uint8_t>(RetKind::Void);
        case QuickCheck::AutoRetKind::Bool:  return static_cast<uint8_t>(RetKind::Bool);
        case QuickCheck::AutoRetKind::Float: return static_cast<uint8_t>(RetKind::Float);
        default:                             return static_cast<uint8_t>(RetKind::Int);
        }
    };

    #define QC_REG_SKIP(NameStr, Addr, TierStr) ((void)0);
    #define QC_REG_AUTO(Cls, Method, Addr, PoolKind)                                            \
        do {                                                                                    \
            using Traits = QuickCheck::QcFnTraits<decltype(&Cls::Method)>;                      \
            if constexpr (Traits::IsThiscallMember && !Traits::CanAutoSynthesize && Traits::ArgStackDwords <= 8) \
            {                                                                                   \
                const uint16_t ob = poolObjBytes(static_cast<QcPoolKindCap>(PoolKind));         \
                if (ob > 0 && g_NumCaptureSlots < kMaxCaptureSlots)                             \
                {                                                                               \
                    const uintptr_t target = Core::Rebase(Addr);                                \
                    if (*reinterpret_cast<const uint8_t*>(target) != 0xE9)                      \
                    {                                                                           \
                        CaptureSlot& slot = g_CaptureSlots[g_NumCaptureSlots];                  \
                        slot.idaAddr = (Addr);                                                  \
                        slot.cppAddr = std::bit_cast<void*>(&Cls::Method);                      \
                        slot.name = #Cls "::" #Method;                                          \
                        slot.argDwords = static_cast<uint16_t>(Traits::ArgStackDwords);         \
                        slot.objBytes = ob;                                                     \
                        slot.retKind = toRetU8(Traits::RetKind);                                \
                        slot.argPtrMask = Traits::ArgPtrMask;                                   \
                        slot.state = 0;                                                         \
                        slot.objCopy = static_cast<uint8_t*>(std::malloc(ob));                  \
                        for (uint16_t k = 0; k < slot.argDwords && k < 8; ++k)                  \
                        {                                                                       \
                            if (slot.argPtrMask & (1u << k))                                    \
                                slot.argStructCopy[k] = static_cast<uint8_t*>(std::malloc(0x100)); \
                        }                                                                       \
                        uint8_t* stub = g_StubPage + g_NumCaptureSlots * 16;                    \
                        stub[0] = 0x68;                                                         \
                        const uint32_t slotAddr = reinterpret_cast<uint32_t>(&slot);            \
                        std::memcpy(stub + 1, &slotAddr, 4);                                    \
                        stub[5] = 0xE9;                                                         \
                        const int32_t rel = static_cast<int32_t>(                               \
                            reinterpret_cast<uintptr_t>(&CaptureDispatch) -                     \
                            (reinterpret_cast<uintptr_t>(stub) + 10));                          \
                        std::memcpy(stub + 6, &rel, 4);                                         \
                        FlushInstructionCache(GetCurrentProcess(), stub, 10);                   \
                        if (Core::Hook::InstallTrampoline((Addr), stub, &slot.origTrampoline))  \
                        {                                                                       \
                            ++g_NumCaptureSlots;                                                \
                        }                                                                       \
                    }                                                                           \
                }                                                                               \
            }                                                                                   \
        } while (0);

    #include "qc_registry_gen.inl"

    #undef QC_REG_AUTO
    #undef QC_REG_SKIP

    return g_NumCaptureSlots;
}

extern "C" __declspec(dllexport) int __cdecl PollOneShotCapture(QuickCheck::Report* outReports, int maxReports)
{
    if (!g_CaptureInited || !outReports || maxReports <= 0)
        return 0;

    int count = 0;
    for (int i = 0; i < g_NumCaptureSlots && count < maxReports; ++i)
    {
        CaptureSlot& slot = g_CaptureSlots[i];
        if (slot.state != 2)
            continue;
        slot.state = 3;

        const size_t ob = slot.capturedObjBytes;
        auto* copyOrig = static_cast<uint8_t*>(_aligned_malloc(ob, 16));
        auto* copyCpp  = static_cast<uint8_t*>(_aligned_malloc(ob, 16));
        std::memcpy(copyOrig, slot.objCopy, ob);
        std::memcpy(copyCpp,  slot.objCopy, ob);

        uint32_t argsOrig[8]{};
        uint32_t argsCpp[8]{};
        uint8_t* argBufOrig[8]{};
        uint8_t* argBufCpp[8]{};
        for (uint16_t k = 0; k < slot.argDwords && k < 8; ++k)
        {
            argsOrig[k] = slot.args[k];
            argsCpp[k]  = slot.args[k];
            if ((slot.argValidMask & (1u << k)) && slot.argStructCopy[k])
            {
                argBufOrig[k] = static_cast<uint8_t*>(_aligned_malloc(0x100, 16));
                argBufCpp[k]  = static_cast<uint8_t*>(_aligned_malloc(0x100, 16));
                std::memcpy(argBufOrig[k], slot.argStructCopy[k], 0x100);
                std::memcpy(argBufCpp[k],  slot.argStructCopy[k], 0x100);
                argsOrig[k] = reinterpret_cast<uint32_t>(argBufOrig[k]);
                argsCpp[k]  = reinterpret_cast<uint32_t>(argBufCpp[k]);
            }
        }

        QuickCheck::Report rep{};
        std::snprintf(rep.name, sizeof(rep.name), "[1SHOT] %s", slot.name);
        rep.origAddr = slot.idaAddr;
        rep.firstDiffOffset = -1;

        volatile uint64_t* pRng = reinterpret_cast<volatile uint64_t*>(Core::Rebase(0x108BCA0));
        const uint64_t rngStart = *pRng;
        const unsigned int mxcsrStart = _mm_getcsr();
        RegSnapshot postOrig{}, postCpp{};
        uint32_t exc = 0;

        if (!SafeInvoke(false, slot.origTrampoline, copyOrig, slot.argDwords, argsOrig, &postOrig, &exc))
        {
            *pRng = rngStart; _mm_setcsr(mxcsrStart);
            rep.crashed = true; rep.exceptionCode = exc;
            std::snprintf(rep.detail, sizeof(rep.detail), "ORIG CRASH 0x%08X", exc);
        }
        else
        {
            *pRng = rngStart; _mm_setcsr(mxcsrStart);
            if (!SafeInvoke(false, slot.cppAddr, copyCpp, slot.argDwords, argsCpp, &postCpp, &exc))
            {
                *pRng = rngStart; _mm_setcsr(mxcsrStart);
                rep.crashed = true; rep.exceptionCode = exc;
                std::snprintf(rep.detail, sizeof(rep.detail), "CPP CRASH 0x%08X", exc);
            }
            else
            {
                *pRng = rngStart; _mm_setcsr(mxcsrStart);
                bool sawUlp = false;
                for (size_t off = 0; off + 4 <= ob; off += 4)
                {
                    uint32_t va = 0, vb = 0;
                    std::memcpy(&va, copyOrig + off, 4);
                    std::memcpy(&vb, copyCpp  + off, 4);
                    const DiffKind dk = CompareDword(va, vb, false);
                    if (dk == DiffKind::FloatUlpOk) sawUlp = true;
                    else if (dk == DiffKind::RealFail && rep.firstDiffOffset == -1)
                    {
                        rep.firstDiffOffset = static_cast<int32_t>(off);
                        rep.origValAtDiff = va;
                        rep.cppValAtDiff  = vb;
                    }
                }
                for (uint16_t k = 0; k < slot.argDwords && k < 8 && rep.firstDiffOffset == -1; ++k)
                {
                    if (!argBufOrig[k]) continue;
                    for (size_t off = 0; off + 4 <= 0x100; off += 4)
                    {
                        uint32_t va = 0, vb = 0;
                        std::memcpy(&va, argBufOrig[k] + off, 4);
                        std::memcpy(&vb, argBufCpp[k]  + off, 4);
                        const DiffKind dk = CompareDword(va, vb, false);
                        if (dk == DiffKind::FloatUlpOk) sawUlp = true;
                        else if (dk == DiffKind::RealFail)
                        {
                            rep.firstDiffOffset = 0x10000 + static_cast<int32_t>(k * 0x100 + off);
                            rep.origValAtDiff = va;
                            rep.cppValAtDiff  = vb;
                            break;
                        }
                    }
                }

                rep.origRet = postOrig.eax;
                rep.cppRet  = postCpp.eax;
                bool retMatch = true;
                bool upperBitWarn = false;
                const RetKind rk = static_cast<RetKind>(slot.retKind);
                if (rk == RetKind::Bool)
                {
                    retMatch = ((postOrig.eax & 0xFFu) == (postCpp.eax & 0xFFu));
                    if (retMatch && postOrig.eax != postCpp.eax) upperBitWarn = true;
                }
                else if (rk == RetKind::Int)
                {
                    retMatch = (postOrig.eax == postCpp.eax);
                }

                const uint32_t origDirt = ComputeChangedMask(postOrig, slot.argDwords, false);
                const uint32_t cppDirt  = ComputeChangedMask(postCpp,  slot.argDwords, false);
                rep.clobberMask = cppDirt & ~origDirt;
                char clobBuf[64]{};
                FormatClobbers(rep.clobberMask, clobBuf, sizeof(clobBuf));

                if (rep.firstDiffOffset != -1)
                {
                    std::snprintf(rep.detail, sizeof(rep.detail), "Mem +0x%X (0x%08X vs 0x%08X) | Clob: %s",
                        rep.firstDiffOffset, rep.origValAtDiff, rep.cppValAtDiff, clobBuf);
                    rep.passed = false;
                }
                else if (!retMatch)
                {
                    std::snprintf(rep.detail, sizeof(rep.detail), "Ret 0x%08X vs 0x%08X | Clob: %s",
                        rep.origRet, rep.cppRet, clobBuf);
                    rep.passed = false;
                }
                else
                {
                    rep.passed = true;
                    rep.ulpOnly = sawUlp;
                    if (rep.clobberMask != 0 || upperBitWarn)
                    {
                        std::snprintf(rep.detail, sizeof(rep.detail), "%s%s%s",
                            sawUlp ? "1-2 ULP | " : "",
                            upperBitWarn ? "BOOL-UPPER | " : "",
                            clobBuf);
                    }
                    else
                    {
                        std::snprintf(rep.detail, sizeof(rep.detail), sawUlp ? "Match (<=2 ULP)" : "Exact match");
                    }
                }
            }
        }

        for (uint16_t k = 0; k < 8; ++k)
        {
            if (argBufOrig[k]) _aligned_free(argBufOrig[k]);
            if (argBufCpp[k])  _aligned_free(argBufCpp[k]);
        }
        _aligned_free(copyOrig);
        _aligned_free(copyCpp);
        outReports[count++] = rep;
    }
    return count;
}

extern "C" __declspec(dllexport) void __cdecl ShutdownOneShotCapture()
{
    if (!g_CaptureInited) return;
    Core::Hook::UninstallAll();
    for (int i = 0; i < g_NumCaptureSlots; ++i)
    {
        std::free(g_CaptureSlots[i].objCopy);
        g_CaptureSlots[i].objCopy = nullptr;
        for (int k = 0; k < 8; ++k)
        {
            std::free(g_CaptureSlots[i].argStructCopy[k]);
            g_CaptureSlots[i].argStructCopy[k] = nullptr;
        }
    }
    if (g_StubPage)
    {
        VirtualFree(g_StubPage, 0, MEM_RELEASE);
        g_StubPage = nullptr;
    }
    g_NumCaptureSlots = 0;
    g_CaptureInited = false;
}
