#include "StdInc.h"
#include "Hook.h"
#include "LtcgThunk.h"
#include "Log.h"
#include <vector>
#include <array>

namespace Core::Hook {
    struct PatchRecord {
        uintptr_t             addr;
        std::array<uint8, 5>  origBytes;
        std::array<uint8, 5>  patchBytes;
    };

    static std::vector<PatchRecord> g_Patches;
    static std::vector<void*>       g_Trampolines;

    namespace {
        // Minimal x86-32 instruction length decoder for function prologues (5..16 bytes).
        size_t CalcModRMSize(const uint8* p, bool addr16) {
            const uint8 modrm = p[0];
            const uint8 mod = (modrm >> 6) & 3;
            const uint8 rm = modrm & 7;
            size_t len = 1;
            if (addr16) {
                if (mod == 0 && rm == 6) len += 2;
                else if (mod == 1) len += 1;
                else if (mod == 2) len += 2;
                return len;
            }
            if (mod != 3 && rm == 4) {
                const uint8 sib = p[1];
                len += 1;
                if (mod == 0 && (sib & 7) == 5) len += 4;
            }
            if (mod == 0 && rm == 5) len += 4;
            else if (mod == 1) len += 1;
            else if (mod == 2) len += 4;
            return len;
        }

        size_t CalcX86InsnLen(const uint8* code) {
            const uint8* p = code;
            bool op16 = false;
            bool addr16 = false;

            // Legacy prefixes
            for (int i = 0; i < 4; ++i) {
                const uint8 b = *p;
                if (b == 0x66) { op16 = true; ++p; }
                else if (b == 0x67) { addr16 = true; ++p; }
                else if (b == 0xF0 || b == 0xF2 || b == 0xF3 ||
                         b == 0x26 || b == 0x2E || b == 0x36 || b == 0x3E || b == 0x64 || b == 0x65) {
                    ++p;
                } else {
                    break;
                }
            }

            const uint8 op = *p++;
            if (op == 0x0F) {
                const uint8 op2 = *p++;
                if (op2 >= 0x80 && op2 <= 0x8F) return static_cast<size_t>(p - code) + 4; // jcc rel32
                if (op2 == 0x38 || op2 == 0x3A) {
                    const uint8 op3 = *p++;
                    (void)op3;
                    p += CalcModRMSize(p, addr16);
                    if (op2 == 0x3A) ++p;
                    return static_cast<size_t>(p - code);
                }
                // Standard 0F-prefixed SSE/MOVZX/MOVSX/etc. (ModRM)
                p += CalcModRMSize(p, addr16);
                if (op2 == 0x70 || op2 == 0x71 || op2 == 0x72 || op2 == 0x73 ||
                    op2 == 0xBA || op2 == 0xC2 || op2 == 0xC4 || op2 == 0xC5 || op2 == 0xC6) {
                    ++p; // imm8
                }
                return static_cast<size_t>(p - code);
            }

            // 1-byte opcodes
            if ((op >= 0x40 && op <= 0x5F) || op == 0x90 || op == 0xC3 || op == 0xC9 || op == 0xCC) {
                return static_cast<size_t>(p - code);
            }
            if (op == 0x6A || (op >= 0x70 && op <= 0x7F) || op == 0xEB) {
                return static_cast<size_t>(p - code) + 1;
            }
            if (op == 0x68 || op == 0xE8 || op == 0xE9 || op == 0xA1 || op == 0xA3) {
                return static_cast<size_t>(p - code) + (op16 && op == 0x68 ? 2 : 4);
            }
            if (op >= 0xB0 && op <= 0xB7) return static_cast<size_t>(p - code) + 1;
            if (op >= 0xB8 && op <= 0xBF) return static_cast<size_t>(p - code) + (op16 ? 2 : 4);
            if (op == 0xC2) return static_cast<size_t>(p - code) + 2;

            // ModRM opcodes
            const uint8 modrm = *p;
            p += CalcModRMSize(p, addr16);
            if (op == 0x80 || op == 0x82 || op == 0x83 || op == 0xC0 || op == 0xC1 || op == 0xC6 || op == 0x6B) {
                ++p;
            } else if (op == 0x81 || op == 0xC7 || op == 0x69) {
                p += (op16 ? 2 : 4);
            } else if (op == 0xF6 && ((modrm >> 3) & 7) <= 1) {
                ++p;
            } else if (op == 0xF7 && ((modrm >> 3) & 7) <= 1) {
                p += (op16 ? 2 : 4);
            }
            return static_cast<size_t>(p - code);
        }
    }

    bool InstallJmp(uintptr_t idaAddr, void* detour) {
        const uintptr_t addr = Rebase(idaAddr);
        DWORD oldProtect = 0;
        if (!VirtualProtect(reinterpret_cast<void*>(addr), 5, PAGE_EXECUTE_READWRITE, &oldProtect)) {
            Log::Error("VirtualProtect failed at 0x%08X (IDA 0x%08X)", addr, idaAddr);
            return false;
        }

        PatchRecord rec{};
        rec.addr = addr;
        std::memcpy(rec.origBytes.data(), reinterpret_cast<const void*>(addr), 5);

        const int32 rel = static_cast<int32>(reinterpret_cast<uintptr_t>(detour) - (addr + 5));
        uint8* p = reinterpret_cast<uint8*>(addr);
        p[0] = 0xE9;
        std::memcpy(p + 1, &rel, 4);
        std::memcpy(rec.patchBytes.data(), p, 5);
        g_Patches.push_back(rec);

        DWORD dummy = 0;
        VirtualProtect(reinterpret_cast<void*>(addr), 5, oldProtect, &dummy);
        FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(addr), 5);
        return true;
    }

    bool InstallTrampoline(uintptr_t idaAddr, void* detour, void** outOriginal) {
        if (!outOriginal) {
            return InstallJmp(idaAddr, detour);
        }

        const uintptr_t addr = Rebase(idaAddr);
        const uint8* src = reinterpret_cast<const uint8*>(addr);
        size_t copyLen = 0;
        while (copyLen < 5) {
            const size_t insnLen = CalcX86InsnLen(src + copyLen);
            if (insnLen == 0 || copyLen + insnLen > 24) {
                Log::Error("InstallTrampoline failed to decode prologue at 0x%08X (IDA 0x%08X)", addr, idaAddr);
                return false;
            }
            copyLen += insnLen;
        }

        uint8* tramp = static_cast<uint8*>(VirtualAlloc(nullptr, copyLen * 4 + 16, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!tramp) {
            Log::Error("VirtualAlloc failed for trampoline at IDA 0x%08X", idaAddr);
            return false;
        }

        // Copy & relocate relative branches (E8, E9, EB, 70..7F, 0F 80..8F)
        size_t off = 0;
        size_t dstOff = 0;
        while (off < copyLen) {
            const size_t ilen = CalcX86InsnLen(src + off);
            const uint8 op = src[off];
            if ((op == 0xE8 || op == 0xE9) && ilen == 5) {
                int32 origRel = 0;
                std::memcpy(&origRel, src + off + 1, 4);
                const uintptr_t target = (addr + off + 5) + static_cast<intptr_t>(origRel);
                const int32 newRel = static_cast<int32>(target - (reinterpret_cast<uintptr_t>(tramp) + dstOff + 5));
                tramp[dstOff] = op;
                std::memcpy(tramp + dstOff + 1, &newRel, 4);
                dstOff += 5;
            } else if (op == 0xEB && ilen == 2) {
                const int8 origRel = static_cast<int8>(src[off + 1]);
                const uintptr_t target = (addr + off + 2) + static_cast<intptr_t>(origRel);
                const int32 newRel = static_cast<int32>(target - (reinterpret_cast<uintptr_t>(tramp) + dstOff + 5));
                tramp[dstOff] = 0xE9;
                std::memcpy(tramp + dstOff + 1, &newRel, 4);
                dstOff += 5;
            } else if (op >= 0x70 && op <= 0x7F && ilen == 2) {
                const int8 origRel = static_cast<int8>(src[off + 1]);
                const uintptr_t target = (addr + off + 2) + static_cast<intptr_t>(origRel);
                const int32 newRel = static_cast<int32>(target - (reinterpret_cast<uintptr_t>(tramp) + dstOff + 6));
                tramp[dstOff] = 0x0F;
                tramp[dstOff + 1] = static_cast<uint8>(0x80 | (op & 0x0F));
                std::memcpy(tramp + dstOff + 2, &newRel, 4);
                dstOff += 6;
            } else if (op == 0x0F && ilen == 6 && src[off + 1] >= 0x80 && src[off + 1] <= 0x8F) {
                int32 origRel = 0;
                std::memcpy(&origRel, src + off + 2, 4);
                const uintptr_t target = (addr + off + 6) + static_cast<intptr_t>(origRel);
                const int32 newRel = static_cast<int32>(target - (reinterpret_cast<uintptr_t>(tramp) + dstOff + 6));
                tramp[dstOff] = 0x0F;
                tramp[dstOff + 1] = src[off + 1];
                std::memcpy(tramp + dstOff + 2, &newRel, 4);
                dstOff += 6;
            } else {
                std::memcpy(tramp + dstOff, src + off, ilen);
                dstOff += ilen;
            }
            off += ilen;
        }

        // Append JMP back to addr + copyLen
        tramp[dstOff] = 0xE9;
        const int32 backRel = static_cast<int32>((addr + copyLen) - (reinterpret_cast<uintptr_t>(tramp) + dstOff + 5));
        std::memcpy(tramp + dstOff + 1, &backRel, 4);
        dstOff += 5;

        FlushInstructionCache(GetCurrentProcess(), tramp, dstOff);
        g_Trampolines.push_back(tramp);
        *outOriginal = tramp;

        return InstallJmp(idaAddr, detour);
    }

    void UninstallAll() {
        for (auto it = g_Patches.rbegin(); it != g_Patches.rend(); ++it) {
            DWORD oldProtect = 0;
            if (VirtualProtect(reinterpret_cast<void*>(it->addr), 5, PAGE_EXECUTE_READWRITE, &oldProtect)) {
                std::memcpy(reinterpret_cast<void*>(it->addr), it->origBytes.data(), 5);
                DWORD dummy = 0;
                VirtualProtect(reinterpret_cast<void*>(it->addr), 5, oldProtect, &dummy);
                FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(it->addr), 5);
            }
        }
        g_Patches.clear();

        for (void* tramp : g_Trampolines) {
            VirtualFree(tramp, 0, MEM_RELEASE);
        }
        g_Trampolines.clear();
    }

    static void WritePatch5(uintptr_t addr, const uint8* bytes) {
        DWORD oldProtect = 0;
        if (VirtualProtect(reinterpret_cast<void*>(addr), 5, PAGE_EXECUTE_READWRITE, &oldProtect)) {
            std::memcpy(reinterpret_cast<void*>(addr), bytes, 5);
            DWORD dummy = 0;
            VirtualProtect(reinterpret_cast<void*>(addr), 5, oldProtect, &dummy);
            FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(addr), 5);
        }
    }

    void SuspendAll() {
        for (auto it = g_Patches.rbegin(); it != g_Patches.rend(); ++it) {
            WritePatch5(it->addr, it->origBytes.data());
        }
    }

    void ResumeAll() {
        for (const auto& rec : g_Patches) {
            WritePatch5(rec.addr, rec.patchBytes.data());
        }
    }

    static volatile bool g_QuickCheckActive = false;
    void SetQuickCheckActive(bool active) { g_QuickCheckActive = active; }
    bool IsQuickCheckActive() { return g_QuickCheckActive; }
}

namespace Core::Bisect
{
    namespace
    {
        std::vector<Entry> g_Entries;
    }

    void Register(const char* name, uint32_t addr, volatile uint8_t* pEnabled)
    {
        if (pEnabled)
        {
            *pEnabled = 1;
        }
        g_Entries.push_back(Entry{ name, addr, pEnabled });
    }

    int Count()
    {
        return static_cast<int>(g_Entries.size());
    }

    const Entry& Get(int index)
    {
        return g_Entries[static_cast<size_t>(index)];
    }

    void SetRange(int lo, int hi, bool enabled)
    {
        const uint8_t v = enabled ? 1 : 0;
        for (int i = 0; i < static_cast<int>(g_Entries.size()); ++i)
        {
            if (g_Entries[i].pEnabled)
            {
                *g_Entries[i].pEnabled = (i >= lo && i <= hi) ? v : (enabled ? 0 : 1);
            }
        }
    }

    void EnableAll()
    {
        for (auto& e : g_Entries)
        {
            if (e.pEnabled) *e.pEnabled = 1;
        }
    }

    void DisableAll()
    {
        for (auto& e : g_Entries)
        {
            if (e.pEnabled) *e.pEnabled = 0;
        }
    }
}
