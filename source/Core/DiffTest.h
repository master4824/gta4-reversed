#pragma once
#include "Core/Log.h"
#include <cmath>
#include <cstring>

namespace Core::Diff {
    inline bool ShouldRunThrottled(DWORD& lastTickMs, uint32 intervalMs = 1000) {
        const DWORD now = GetTickCount();
        if (now - lastTickMs < intervalMs) {
            return false;
        }
        lastTickMs = now;
        return true;
    }

    inline bool IsFiniteFloat(float v) {
        return std::isfinite(v);
    }

    inline void CompareDwords(
        const char* tag,
        uintptr_t idaAddr,
        const void* origBuf,
        const void* ourBuf,
        size_t sizeBytes,
        int32& logBudget,
        float floatTol = 1e-3f)
    {
        if (logBudget <= 0) {
            return;
        }

        const auto* a = static_cast<const uint32*>(origBuf);
        const auto* b = static_cast<const uint32*>(ourBuf);
        const size_t count = sizeBytes / 4;

        for (size_t i = 0; i < count; ++i) {
            if (a[i] == b[i]) {
                continue;
            }
            float fa = 0.0f, fb = 0.0f;
            std::memcpy(&fa, &a[i], 4);
            std::memcpy(&fb, &b[i], 4);

            // Both finite and within float tolerance? (covers -0.0f vs +0.0f and tiny FPU rounding)
            if (IsFiniteFloat(fa) && IsFiniteFloat(fb) && std::fabs(fa - fb) <= floatTol) {
                continue;
            }

            if (logBudget > 0) {
                --logBudget;
                Log::Error("[DIFF] %s (0x%06X) +0x%03X: orig=0x%08X (%.5f) | ours=0x%08X (%.5f)",
                    tag,
                    static_cast<uint32>(idaAddr),
                    static_cast<uint32>(i * 4),
                    a[i], fa,
                    b[i], fb);
            }
        }
    }

    template <typename T>
    struct ShadowRunner {
        alignas(16) uint8 buf[sizeof(T)]{};
        bool active = false;

        template <typename Fn, typename... Args>
        bool Begin(T* self, Fn origFn, DWORD& lastTick, int32& budget, uintptr_t expectedVtbl, Args&&... args) {
            if (!origFn || budget <= 0) return false;
            if (*reinterpret_cast<void**>(self) != reinterpret_cast<void*>(expectedVtbl)) return false;
            if (!ShouldRunThrottled(lastTick, 1000)) return false;
            std::memcpy(buf, self, sizeof(T));
            origFn(reinterpret_cast<T*>(buf), std::forward<Args>(args)...);
            active = true;
            return true;
        }

        void End(const char* tag, uintptr_t idaAddr, const T* self, int32& budget) {
            if (active) {
                CompareDwords(tag, idaAddr, buf, self, sizeof(T), budget);
            }
        }
    };
}
