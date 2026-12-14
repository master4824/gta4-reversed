#include "StdInc.h"
#include "Core/Hook.h"
#include "Core/Log.h"
#include "Core/Vector.h"
#include "Core/Matrix.h"
#include "Core/Pool.h"
#include "Game/Timer.h"
#include "Game/Clock.h"
#include "Game/Weather.h"
#include "Game/Cheat.h"
#include "Game/Stats.h"
#include "Game/General.h"
#include "Game/Entity.h"
#include "Game/DynamicEntity.h"
#include "Game/Physical.h"
#include "Game/Ped.h"
#include "Game/PedData.h"
#include "Game/PedIntelligence.h"
#include "Game/Vehicle.h"
#include "Game/Automobile.h"
#include "Game/Bike.h"
#include "Game/Boat.h"
#include "Game/Heli.h"
#include "Game/Train.h"
#include "Game/Plane.h"
#include "Game/Object.h"
#include "Game/PedMoveBlend.h"
#include "Game/PedAudio.h"
#include "Game/LoadingScreens.h"
#include "Game/World.h"
#include "Game/WeaponInfo.h"
#include "Game/Cam.h"
#include "Game/Camera.h"
#include "Game/Explosion.h"
#include "Game/FileMgr.h"
#include "Game/DummyObject.h"
#include "Game/IplStore.h"
#include "Game/Font.h"
#include "Game/Radar.h"
#include "Rage/fiStream.h"
#include "Game/PlayerInfo.h"
#include "Game/Wanted.h"
#include "Game/Building.h"
#include "Game/ModelInfo.h"
#include "Game/TxdStore.h"
#include "Game/Task.h"
#include "Game/TaskMove.h"
#include "Game/TasksSimple.h"
#include "Game/TasksSimpleMisc.h"
#include "Game/TasksMove.h"
#include "Game/TasksMoveNav.h"
#include "Game/TasksVehicle.h"
#include "Game/TasksVehicleDrive.h"
#include "Game/TasksCombat.h"
#include "Game/TasksCombatArrest.h"
#include "Game/TasksComplex.h"
#include "Game/TasksComplexMiscA.h"
#include "Game/TasksComplexMiscB.h"
#include "Game/Fire.h"
#include "Game/Hud.h"
#include "Game/Effect2d.h"
#include "Game/FactoriesMisc.h"
#include "Game/PedFormation.h"
#include "Game/PedAttractor.h"
#include "Game/Scanners.h"
#include "Game/PortalTracker.h"
#include "Game/AnimPlayer.h"
#include "Game/IkManager.h"
#include "Game/EventHandler.h"
#include "Game/Events.h"
#include "Game/InteriorPortal.h"
#include "Game/PlayerDummyPed.h"
#include "Game/AnimScriptMisc.h"
#include "Game/Streaming.h"
#include "Game/Pad.h"
#include "Game/Pickups.h"
#include "Game/Game.h"
#include "Game/Zones.h"
#include "Game/Explosion.h"
#include "Game/Garages.h"
#include "Rage/phBound.h"
#include "Rage/phBoundComposite.h"
#include "Rage/phBoundBVH.h"
#include "Rage/phArchetype.h"
#include "Rage/phInst.h"
#include "Rage/phCollider.h"
#include "Rage/phArticulatedCollider.h"
#include "Rage/phConstraint.h"
#include "Rage/phLevelNew.h"
#include "Rage/phSimulator.h"
#include "Tools/DebugMenu.h"

#include <DbgHelp.h>
#include <TlHelp32.h>
#include <atomic>
#include <cstdarg>

namespace {
    using SymSetOptionsFn              = DWORD(WINAPI*)(DWORD);
    using SymInitializeFn              = BOOL(WINAPI*)(HANDLE, PCSTR, BOOL);
    using SymFromAddrFn                = BOOL(WINAPI*)(HANDLE, DWORD64, PDWORD64, PSYMBOL_INFO);
    using SymGetLineFromAddr64Fn       = BOOL(WINAPI*)(HANDLE, DWORD64, PDWORD, PIMAGEHLP_LINE64);
    using StackWalk64Fn                = BOOL(WINAPI*)(DWORD, HANDLE, HANDLE, LPSTACKFRAME64, PVOID,
                                                       PREAD_PROCESS_MEMORY_ROUTINE64,
                                                       PFUNCTION_TABLE_ACCESS_ROUTINE64,
                                                       PGET_MODULE_BASE_ROUTINE64,
                                                       PTRANSLATE_ADDRESS_ROUTINE64);
    using SymFunctionTableAccess64Fn   = PVOID(WINAPI*)(HANDLE, DWORD64);
    using SymGetModuleBase64Fn         = DWORD64(WINAPI*)(HANDLE, DWORD64);
    using MiniDumpWriteDumpFn          = BOOL(WINAPI*)(HANDLE, DWORD, HANDLE, MINIDUMP_TYPE,
                                                       PMINIDUMP_EXCEPTION_INFORMATION,
                                                       PMINIDUMP_USER_STREAM_INFORMATION,
                                                       PMINIDUMP_CALLBACK_INFORMATION);

    struct DbgHelpApi {
        HMODULE                    mod = nullptr;
        SymSetOptionsFn            pSymSetOptions = nullptr;
        SymInitializeFn            pSymInitialize = nullptr;
        SymFromAddrFn              pSymFromAddr = nullptr;
        SymGetLineFromAddr64Fn     pSymGetLineFromAddr64 = nullptr;
        StackWalk64Fn              pStackWalk64 = nullptr;
        SymFunctionTableAccess64Fn pSymFunctionTableAccess64 = nullptr;
        SymGetModuleBase64Fn       pSymGetModuleBase64 = nullptr;
        MiniDumpWriteDumpFn        pMiniDumpWriteDump = nullptr;
        bool                       triedInit = false;
        bool                       ready = false;
    } g_DbgHelp{};

    struct ModuleRange {
        uintptr_t start = 0;
        uintptr_t end = 0;
    };

    HMODULE g_SelfModule = nullptr;
    ModuleRange g_GameRange{};
    ModuleRange g_SelfRange{};

    // Lock-free 32-entry breadcrumb ring buffer (zero heap allocations).
    constexpr uint32 BREADCRUMB_COUNT = 32;
    struct BreadcrumbEntry {
        volatile LONG seq;
        DWORD tick;
        DWORD tid;
        char text[160];
    };
    BreadcrumbEntry g_Breadcrumbs[BREADCRUMB_COUNT]{};
    volatile LONG g_BreadcrumbWriteSeq = 0;

    // Last observed CPed::UpdateMovementAndSpeech state for crash diagnostics.
    volatile uint32 g_LastMoveBlendPed = 0;
    volatile uint32 g_LastMoveBlendObj = 0;
    volatile uint32 g_LastMoveBlendVtbl = 0;
    volatile uint32 g_LastMoveBlendFn1 = 0;
    volatile LONG   g_LastRecordedMoveBlendFn1 = 0;

    ModuleRange GetModuleRange(HMODULE mod) {
        ModuleRange r{};
        if (!mod) {
            return r;
        }
        const auto base = reinterpret_cast<uintptr_t>(mod);
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE) {
            return r;
        }
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE) {
            return r;
        }
        r.start = base;
        r.end = base + nt->OptionalHeader.SizeOfImage;
        return r;
    }

    bool IsReadableMemory(uintptr_t addr, size_t size) {
        if (addr < 0x10000u) {
            return false;
        }
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery(reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi))) {
            return false;
        }
        if (mbi.State != MEM_COMMIT) {
            return false;
        }
        if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) {
            return false;
        }
        if (!(mbi.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY |
                             PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))) {
            return false;
        }
        const uintptr_t regionEnd = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
        return (addr + size) <= regionEnd;
    }

    void EnsureDbgHelpInitialized() {
        if (g_DbgHelp.triedInit) {
            return;
        }
        g_DbgHelp.triedInit = true;

        g_DbgHelp.mod = LoadLibraryA("dbghelp.dll");
        if (!g_DbgHelp.mod) {
            return;
        }

        g_DbgHelp.pSymSetOptions = reinterpret_cast<SymSetOptionsFn>(GetProcAddress(g_DbgHelp.mod, "SymSetOptions"));
        g_DbgHelp.pSymInitialize = reinterpret_cast<SymInitializeFn>(GetProcAddress(g_DbgHelp.mod, "SymInitialize"));
        g_DbgHelp.pSymFromAddr = reinterpret_cast<SymFromAddrFn>(GetProcAddress(g_DbgHelp.mod, "SymFromAddr"));
        g_DbgHelp.pSymGetLineFromAddr64 = reinterpret_cast<SymGetLineFromAddr64Fn>(GetProcAddress(g_DbgHelp.mod, "SymGetLineFromAddr64"));
        g_DbgHelp.pStackWalk64 = reinterpret_cast<StackWalk64Fn>(GetProcAddress(g_DbgHelp.mod, "StackWalk64"));
        g_DbgHelp.pSymFunctionTableAccess64 = reinterpret_cast<SymFunctionTableAccess64Fn>(GetProcAddress(g_DbgHelp.mod, "SymFunctionTableAccess64"));
        g_DbgHelp.pSymGetModuleBase64 = reinterpret_cast<SymGetModuleBase64Fn>(GetProcAddress(g_DbgHelp.mod, "SymGetModuleBase64"));
        g_DbgHelp.pMiniDumpWriteDump = reinterpret_cast<MiniDumpWriteDumpFn>(GetProcAddress(g_DbgHelp.mod, "MiniDumpWriteDump"));

        if (!g_DbgHelp.pSymInitialize || !g_DbgHelp.pSymFromAddr) {
            return;
        }

        if (g_DbgHelp.pSymSetOptions) {
            g_DbgHelp.pSymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES);
        }

        char symSearchPath[MAX_PATH * 2]{};
        if (g_SelfModule) {
            char selfPath[MAX_PATH]{};
            if (GetModuleFileNameA(g_SelfModule, selfPath, sizeof(selfPath))) {
                char* lastSlash = nullptr;
                for (char* p = selfPath; *p; ++p) {
                    if (*p == '\\' || *p == '/') {
                        lastSlash = p;
                    }
                }
                if (lastSlash) {
                    *lastSlash = '\0';
                    std::snprintf(symSearchPath, sizeof(symSearchPath), "%s", selfPath);
                }
            }
        }

        g_DbgHelp.ready = g_DbgHelp.pSymInitialize(
            GetCurrentProcess(),
            symSearchPath[0] ? symSearchPath : nullptr,
            TRUE) != FALSE;
    }

    const char* GetExceptionName(DWORD code) {
        switch (code) {
        case EXCEPTION_ACCESS_VIOLATION:         return "Access Violation";
        case EXCEPTION_IN_PAGE_ERROR:            return "In Page Error";
        case EXCEPTION_ILLEGAL_INSTRUCTION:      return "Illegal Instruction";
        case EXCEPTION_INT_DIVIDE_BY_ZERO:       return "Integer Divide by Zero";
        case EXCEPTION_INT_OVERFLOW:             return "Integer Overflow";
        case EXCEPTION_PRIV_INSTRUCTION:         return "Privileged Instruction";
        case EXCEPTION_STACK_OVERFLOW:           return "Stack Overflow";
        case 0xC0000409u:                        return "Stack Buffer Overrun (/GS)";
        case 0xC0000374u:                        return "Heap Corruption";
        case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:    return "Array Bounds Exceeded";
        case EXCEPTION_FLT_DENORMAL_OPERAND:     return "Float Denormal Operand";
        case EXCEPTION_FLT_DIVIDE_BY_ZERO:       return "Float Divide by Zero";
        case EXCEPTION_FLT_INEXACT_RESULT:       return "Float Inexact Result";
        case EXCEPTION_FLT_INVALID_OPERATION:    return "Float Invalid Operation";
        case EXCEPTION_FLT_OVERFLOW:             return "Float Overflow";
        case EXCEPTION_FLT_STACK_CHECK:          return "Float Stack Check";
        case EXCEPTION_FLT_UNDERFLOW:            return "Float Underflow";
        case EXCEPTION_NONCONTINUABLE_EXCEPTION: return "Noncontinuable Exception";
        case EXCEPTION_INVALID_DISPOSITION:      return "Invalid Disposition";
        case EXCEPTION_DATATYPE_MISALIGNMENT:    return "Datatype Misalignment";
        case EXCEPTION_BREAKPOINT:               return "Breakpoint";
        case EXCEPTION_SINGLE_STEP:              return "Single Step";
        default:                                 return "Unhandled Exception";
        }
    }

    const char* GetBaseName(const char* path) {
        if (!path) return "";
        const char* name = path;
        for (const char* p = path; *p; ++p) {
            if (*p == '\\' || *p == '/') {
                name = p + 1;
            }
        }
        return name;
    }
}

void RecordBreadcrumb(const char* fmt, ...) {
    char msg[160]{};
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(msg, sizeof(msg), fmt, args);
    va_end(args);

    const LONG seq = InterlockedIncrement(&g_BreadcrumbWriteSeq);
    const uint32 idx = static_cast<uint32>(seq - 1) & (BREADCRUMB_COUNT - 1);
    BreadcrumbEntry& entry = g_Breadcrumbs[idx];
    // Mark slot in-progress (0) while writing so concurrent readers skip torn entries.
    InterlockedExchange(&entry.seq, 0);
    entry.tick = GetTickCount();
    entry.tid = GetCurrentThreadId();
    std::memcpy(entry.text, msg, sizeof(entry.text));
    entry.text[sizeof(entry.text) - 1] = '\0';
    InterlockedExchange(&entry.seq, seq);
}

void ValidateAndRecordPedMoveBlend(const void* ped, const void* objA90, const void* vtable, const void* fn1) {
    const uint32 pedU = static_cast<uint32>(reinterpret_cast<uintptr_t>(ped));
    const uint32 objU = static_cast<uint32>(reinterpret_cast<uintptr_t>(objA90));
    const uint32 vtblU = static_cast<uint32>(reinterpret_cast<uintptr_t>(vtable));
    const uint32 fnU = static_cast<uint32>(reinterpret_cast<uintptr_t>(fn1));

    g_LastMoveBlendPed = pedU;
    g_LastMoveBlendObj = objU;
    g_LastMoveBlendVtbl = vtblU;
    g_LastMoveBlendFn1 = fnU;

    const bool inGame = (g_GameRange.start != 0 && fnU >= g_GameRange.start && fnU < g_GameRange.end);
    const bool inSelf = (g_SelfRange.start != 0 && fnU >= g_SelfRange.start && fnU < g_SelfRange.end);
    const uint32 idaAddr = inGame ? static_cast<uint32>(0x400000u + (fnU - g_GameRange.start)) : 0u;
    const bool near9AC = (idaAddr >= 0x9AC000u && idaAddr < 0x9AD000u);

    if (!objA90 || !vtable || !fn1 || (!inGame && !inSelf) || near9AC) {
        RecordBreadcrumb("ERR MoveBlend ped=%08X obj=%08X vtbl=%08X fn1=%08X IDA=%08X",
            pedU, objU, vtblU, fnU, idaAddr);
        Core::Log::Error(
            "[Ped] Suspicious m_pMoveBlend in UpdateMovementAndSpeech: ped=0x%08X objA90=0x%08X vtable=0x%08X vtable[1]=0x%08X (IDA=0x%08X)",
            pedU, objU, vtblU, fnU, idaAddr);
        return;
    }

    if (static_cast<uint32>(g_LastRecordedMoveBlendFn1) != fnU) {
        InterlockedExchange(&g_LastRecordedMoveBlendFn1, static_cast<LONG>(fnU));
        RecordBreadcrumb("MoveBlend ped=%08X obj=%08X fn1=%08X", pedU, objU, fnU);
    }
}

static void DumpBreadcrumbs() {
    Core::Log::Error("=== RECENT BREADCRUMBS ===");
    const LONG head = InterlockedCompareExchange(&g_BreadcrumbWriteSeq, 0, 0);
    if (head <= 0) {
        Core::Log::Error("  (none)");
        return;
    }
    const LONG start = (head > static_cast<LONG>(BREADCRUMB_COUNT)) ? (head - static_cast<LONG>(BREADCRUMB_COUNT)) : 0;
    for (LONG s = start; s < head; ++s) {
        const uint32 idx = static_cast<uint32>(s) & (BREADCRUMB_COUNT - 1);
        const BreadcrumbEntry& entry = g_Breadcrumbs[idx];
        const LONG entrySeq = InterlockedCompareExchange(const_cast<volatile LONG*>(&entry.seq), 0, 0);
        if (entrySeq == s + 1) {
            Core::Log::Error("  [#%ld t=%lu tid=%lu] %s",
                entrySeq, static_cast<unsigned long>(entry.tick), static_cast<unsigned long>(entry.tid), entry.text);
        }
    }
}

static bool FormatAddressDetailed(uintptr_t addr, char* out, size_t outSize) {
    if (addr < 0x10000u) {
        std::snprintf(out, outSize, "unknown");
        return false;
    }

    const uintptr_t gameBase = Core::GetBaseAddr();
    char modPart[160]{};
    HMODULE mod = nullptr;
    if (GetModuleHandleExA(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCSTR>(addr),
            &mod) && mod) {
        char path[MAX_PATH]{};
        GetModuleFileNameA(mod, path, sizeof(path));
        const char* name = GetBaseName(path);
        const uintptr_t modBase = reinterpret_cast<uintptr_t>(mod);
        if (modBase == gameBase) {
            std::snprintf(modPart, sizeof(modPart), "%s+0x%08X (IDA: 0x%08X)",
                name,
                static_cast<uint32>(addr - modBase),
                static_cast<uint32>(0x400000u + (addr - modBase)));
        } else {
            std::snprintf(modPart, sizeof(modPart), "%s+0x%08X", name, static_cast<uint32>(addr - modBase));
        }
    } else {
        std::snprintf(modPart, sizeof(modPart), "unknown");
        std::snprintf(out, outSize, "%s", modPart);
        return false;
    }

    if (g_DbgHelp.ready && mod && g_DbgHelp.pSymFromAddr) {
        alignas(SYMBOL_INFO) uint8 symBuf[sizeof(SYMBOL_INFO) + MAX_SYM_NAME]{};
        auto* sym = reinterpret_cast<PSYMBOL_INFO>(symBuf);
        sym->SizeOfStruct = sizeof(SYMBOL_INFO);
        sym->MaxNameLen = MAX_SYM_NAME;

        DWORD64 disp = 0;
        if (g_DbgHelp.pSymFromAddr(GetCurrentProcess(), static_cast<DWORD64>(addr), &disp, sym)) {
            char linePart[160]{};
            if (g_DbgHelp.pSymGetLineFromAddr64) {
                IMAGEHLP_LINE64 line{};
                line.SizeOfStruct = sizeof(IMAGEHLP_LINE64);
                DWORD lineDisp = 0;
                if (g_DbgHelp.pSymGetLineFromAddr64(GetCurrentProcess(), static_cast<DWORD64>(addr), &lineDisp, &line) && line.FileName) {
                    std::snprintf(linePart, sizeof(linePart), " [%s:%lu]", GetBaseName(line.FileName), line.LineNumber);
                }
            }
            std::snprintf(out, outSize, "%s -> %s+0x%llX%s", modPart, sym->Name, disp, linePart);
            return true;
        }
    }

    std::snprintf(out, outSize, "%s", modPart);
    return true;
}

static bool IsExecutableAddress(uintptr_t addr) {
        if (addr < 0x10000u) {
            return false;
        }
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery(reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT) {
            return false;
        }
        if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) {
            return false;
        }
        return (mbi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
    }

static bool TryReadRttiNameFromObject(uintptr_t objAddr, uintptr_t& outVtbl, char* outRtti, size_t outRttiSize) {
        outVtbl = 0;
        if (outRtti && outRttiSize > 0) {
            outRtti[0] = '\0';
        }
        if (!IsReadableMemory(objAddr, sizeof(uintptr_t))) {
            return false;
        }
        const uintptr_t vtbl = *reinterpret_cast<const uintptr_t*>(objAddr);
        const bool vtblInGame = (g_GameRange.start != 0 && vtbl >= g_GameRange.start && vtbl < g_GameRange.end);
        const bool vtblInSelf = (g_SelfRange.start != 0 && vtbl >= g_SelfRange.start && vtbl < g_SelfRange.end);
        if (!vtblInGame && !vtblInSelf) {
            return false;
        }
        if (!IsReadableMemory(vtbl - sizeof(uintptr_t), sizeof(uintptr_t) * 2)) {
            return false;
        }
        // First vtable slot should point to executable code
        const uintptr_t slot0 = *reinterpret_cast<const uintptr_t*>(vtbl);
        if (!IsExecutableAddress(slot0)) {
            return false;
        }
        outVtbl = vtbl;

        // MSVC 32-bit RTTI: vtbl[-1] -> CompleteObjectLocator -> +0xC = TypeDescriptor -> +0x8 = name
        const uintptr_t col = *reinterpret_cast<const uintptr_t*>(vtbl - sizeof(uintptr_t));
        if (IsReadableMemory(col, 0x14)) {
            const uint32 sig = *reinterpret_cast<const uint32*>(col);
            const uintptr_t td = *reinterpret_cast<const uintptr_t*>(col + 0x0C);
            if (sig == 0 && IsReadableMemory(td + 8, 64)) {
                const char* rawName = reinterpret_cast<const char*>(td + 8);
                if (rawName[0] == '.' && rawName[1] == '?' && rawName[2] == 'A') {
                    size_t len = 0;
                    while (len + 1 < outRttiSize && rawName[len] >= 0x20 && rawName[len] < 0x7F) {
                        outRtti[len] = rawName[len];
                        ++len;
                    }
                    outRtti[len] = '\0';
                }
            }
        }
        return true;
    }

static void DumpCodeBytes(const char* label, uintptr_t addr, size_t beforeBytes, size_t afterBytes) {
        if (addr <= beforeBytes || !IsReadableMemory(addr - beforeBytes, beforeBytes + afterBytes)) {
            return;
        }
        char hexBuf[256]{};
        size_t pos = 0;
        const auto* bytes = reinterpret_cast<const uint8*>(addr - beforeBytes);
        const size_t total = beforeBytes + afterBytes;
        for (size_t i = 0; i < total && pos + 4 < sizeof(hexBuf); ++i) {
            if (i == beforeBytes) {
                pos += std::snprintf(hexBuf + pos, sizeof(hexBuf) - pos, "[%02X] ", bytes[i]);
            } else {
                pos += std::snprintf(hexBuf + pos, sizeof(hexBuf) - pos, "%02X ", bytes[i]);
            }
        }
        Core::Log::Error("  %s @ 0x%08X: %s", label, static_cast<uint32>(addr), hexBuf);
    }

static void WriteCrashMinidump(EXCEPTION_POINTERS* ex) {
        if (!g_DbgHelp.pMiniDumpWriteDump || !ex) {
            return;
        }
        static volatile LONG s_dumpWritten = 0;
        if (InterlockedCompareExchange(&s_dumpWritten, 1, 0) != 0) {
            return;
        }
        char dumpPath[MAX_PATH]{};
        if (g_SelfModule && GetModuleFileNameA(g_SelfModule, dumpPath, sizeof(dumpPath))) {
            char* lastSlash = nullptr;
            for (char* p = dumpPath; *p; ++p) {
                if (*p == '\\' || *p == '/') {
                    lastSlash = p;
                }
            }
            if (lastSlash) {
                std::snprintf(lastSlash + 1, sizeof(dumpPath) - static_cast<size_t>((lastSlash + 1) - dumpPath), "gta4_reversed_crash.dmp");
            } else {
                std::snprintf(dumpPath, sizeof(dumpPath), "gta4_reversed_crash.dmp");
            }
        } else {
            std::snprintf(dumpPath, sizeof(dumpPath), "gta4_reversed_crash.dmp");
        }

        HANDLE hFile = CreateFileA(dumpPath, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hFile == INVALID_HANDLE_VALUE) {
            return;
        }

        MINIDUMP_EXCEPTION_INFORMATION mei{};
        mei.ThreadId = GetCurrentThreadId();
        mei.ExceptionPointers = ex;
        mei.ClientPointers = FALSE;

        const MINIDUMP_TYPE dumpType = static_cast<MINIDUMP_TYPE>(
            MiniDumpNormal | MiniDumpWithIndirectlyReferencedMemory | MiniDumpWithThreadInfo);
        if (g_DbgHelp.pMiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), hFile, dumpType, &mei, nullptr, nullptr)) {
            Core::Log::Error("Minidump saved: %s", dumpPath);
        }
        CloseHandle(hFile);
    }

static void AnnotateValue(uint32 val, uint32 esp, char* out, size_t outSize) {
    if (val == 0) {
        std::snprintf(out, outSize, "NULL");
        return;
    }
    if (val < 0x10000u) {
        std::snprintf(out, outSize, "[NULL+0x%X]", val);
        return;
    }
    if (esp >= 0x10000u) {
        if (val >= esp && val < esp + 0x10000u) {
            std::snprintf(out, outSize, "[STACK+0x%X]", val - esp);
            return;
        }
        if (val < esp && (esp - val) <= 0x4000u) {
            std::snprintf(out, outSize, "[STACK-0x%X]", esp - val);
            return;
        }
    }
    if (FormatAddressDetailed(val, out, outSize)) {
        return;
    }

    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQuery(reinterpret_cast<LPCVOID>(val), &mbi, sizeof(mbi)) && mbi.State == MEM_COMMIT) {
        uintptr_t vtbl = 0;
        char rtti[96]{};
        if (TryReadRttiNameFromObject(val, vtbl, rtti, sizeof(rtti))) {
            char vtblInfo[192]{};
            FormatAddressDetailed(vtbl, vtblInfo, sizeof(vtblInfo));
            if (rtti[0]) {
                std::snprintf(out, outSize, "[MEM prot=0x%02lX] vtbl=%s RTTI=\"%s\"",
                    static_cast<unsigned long>(mbi.Protect), vtblInfo, rtti);
            } else {
                std::snprintf(out, outSize, "[MEM prot=0x%02lX] vtbl=%s",
                    static_cast<unsigned long>(mbi.Protect), vtblInfo);
            }
            return;
        }
        std::snprintf(out, outSize, "[MEM prot=0x%02lX]", static_cast<unsigned long>(mbi.Protect));
        return;
    }
    std::snprintf(out, outSize, "unmapped");
}

    std::atomic_flag g_CrashLogLock = ATOMIC_FLAG_INIT;
    std::atomic<uint32> g_CrashSeq{0};
    std::atomic<bool>   g_FirstFatalDumpSaved{false};

    struct CrashLockGuard {
        CrashLockGuard() {
            while (g_CrashLogLock.test_and_set(std::memory_order_acquire)) {
                SwitchToThread();
            }
        }
        ~CrashLockGuard() {
            g_CrashLogLock.clear(std::memory_order_release);
        }
    };

    bool IsBenignOsModuleAddress(uintptr_t addr) {
        HMODULE mod = nullptr;
        if (!GetModuleHandleExA(
                GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCSTR>(addr), &mod) || !mod) {
            return false;
        }
        char path[MAX_PATH]{};
        if (!GetModuleFileNameA(mod, path, sizeof(path))) {
            return false;
        }
        const char* base = std::strrchr(path, '\\');
        base = base ? (base + 1) : path;
        return _stricmp(base, "WININET.dll") == 0
            || _stricmp(base, "fastprox.dll") == 0
            || _stricmp(base, "wbemcomn.dll") == 0
            || _stricmp(base, "dxdiagn.dll") == 0
            || _stricmp(base, "CRYPT32.dll") == 0
            || _stricmp(base, "RPCRT4.dll") == 0;
    }

    void DumpOtherThreads(DWORD crashTid) {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
        if (snap == INVALID_HANDLE_VALUE) {
            return;
        }
        const DWORD pid = GetCurrentProcessId();
        THREADENTRY32 te{};
        te.dwSize = sizeof(te);
        Core::Log::Error("Other Active Threads (PID=%lu):", static_cast<unsigned long>(pid));
        int count = 0;
        if (Thread32First(snap, &te)) {
            do {
                if (te.th32OwnerProcessID == pid && te.th32ThreadID != crashTid) {
                    HANDLE hThd = OpenThread(THREAD_GET_CONTEXT | THREAD_SUSPEND_RESUME | THREAD_QUERY_INFORMATION, FALSE, te.th32ThreadID);
                    if (hThd) {
                        if (SuspendThread(hThd) != static_cast<DWORD>(-1)) {
                            CONTEXT tctx{};
                            tctx.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
                            if (GetThreadContext(hThd, &tctx)) {
                                char eipInfo[384]{};
                                FormatAddressDetailed(static_cast<uintptr_t>(tctx.Eip), eipInfo, sizeof(eipInfo));
                                Core::Log::Error("  TID=%lu EIP=0x%08X (%s) EBP=0x%08X ESP=0x%08X",
                                    static_cast<unsigned long>(te.th32ThreadID),
                                    static_cast<uint32>(tctx.Eip), eipInfo,
                                    static_cast<uint32>(tctx.Ebp), static_cast<uint32>(tctx.Esp));
                            }
                            ResumeThread(hThd);
                        }
                        CloseHandle(hThd);
                    }
                    if (++count >= 24) {
                        break;
                    }
                }
            } while (Thread32Next(snap, &te));
        }
        CloseHandle(snap);
    }

static LONG WINAPI CrashHandler(EXCEPTION_POINTERS* ex) {
    if (!ex || !ex->ExceptionRecord || !ex->ContextRecord) {
        return EXCEPTION_CONTINUE_SEARCH;
    }

    static thread_local bool t_inCrashHandler = false;
    if (t_inCrashHandler) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    t_inCrashHandler = true;

    const EXCEPTION_RECORD* rec = ex->ExceptionRecord;
    const CONTEXT* ctx = ex->ContextRecord;
    const uintptr_t addr = reinterpret_cast<uintptr_t>(rec->ExceptionAddress);

    // Stack-safe raw crash dump (before DbgHelp / vsnprintf) so stack corruption still leaves exact EIP/ESP
    if (!IsBenignOsModuleAddress(addr)) {
        HANDLE hRaw = CreateFileA("gta4_reversed_raw_crash.txt", GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hRaw != INVALID_HANDLE_VALUE) {
            static char rawBuf[4096];
            auto hexWrite = [](char* dst, const char* lbl, uint32_t v) -> char* {
                while (*lbl) *dst++ = *lbl++;
                *dst++ = '0'; *dst++ = 'x';
                for (int s = 28; s >= 0; s -= 4) {
                    uint32_t n = (v >> s) & 0xFu;
                    *dst++ = static_cast<char>(n < 10 ? ('0' + n) : ('A' + n - 10));
                }
                *dst++ = '\r'; *dst++ = '\n';
                return dst;
            };
            auto getImgSize = [](uintptr_t base) -> uint32_t {
                if (!base) return 0;
                const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
                if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
                const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);
                if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;
                return nt->OptionalHeader.SizeOfImage;
            };
            const uintptr_t asiBase = reinterpret_cast<uintptr_t>(g_SelfModule);
            const uint32_t  asiSize = getImgSize(asiBase);
            const uintptr_t gtaBase = reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));
            const uint32_t  gtaSize = getImgSize(gtaBase);
            char* p = rawBuf;
            p = hexWrite(p, "Code=", static_cast<uint32_t>(rec->ExceptionCode));
            p = hexWrite(p, "Addr=", static_cast<uint32_t>(addr));
            p = hexWrite(p, "GTAIV_RVA=", static_cast<uint32_t>(addr - Core::Rebase(0)));
            p = hexWrite(p, "ASI_RVA=", static_cast<uint32_t>(addr - reinterpret_cast<uintptr_t>(g_SelfModule)));
            p = hexWrite(p, "EIP=", static_cast<uint32_t>(ctx->Eip));
            p = hexWrite(p, "ESP=", static_cast<uint32_t>(ctx->Esp));
            p = hexWrite(p, "EBP=", static_cast<uint32_t>(ctx->Ebp));
            p = hexWrite(p, "EAX=", static_cast<uint32_t>(ctx->Eax));
            p = hexWrite(p, "ECX=", static_cast<uint32_t>(ctx->Ecx));
            const uint32_t* sp = reinterpret_cast<const uint32_t*>(ctx->Esp);
            MEMORY_BASIC_INFORMATION mbi{};
            if (VirtualQuery(sp, &mbi, sizeof(mbi)) && mbi.State == MEM_COMMIT && (mbi.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE))) {
                for (int i = 0; i < 16; ++i) {
                    p = hexWrite(p, "STK=", sp[i]);
                }
            }
            uint32_t bp = static_cast<uint32_t>(ctx->Ebp);
            for (int f = 0; f < 16 && bp >= 0x10000u && (bp & 3u) == 0; ++f) {
                MEMORY_BASIC_INFORMATION bmbi{};
                if (!VirtualQuery(reinterpret_cast<const void*>(bp), &bmbi, sizeof(bmbi)) || bmbi.State != MEM_COMMIT) break;
                const uint32_t* frame = reinterpret_cast<const uint32_t*>(bp);
                p = hexWrite(p, "RET=", frame[1]);
                uint32_t nextBp = frame[0];
                if (nextBp <= bp) break;
                bp = nextBp;
            }
            if (mbi.State == MEM_COMMIT && (mbi.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE))) {
                const uintptr_t regionEnd = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
                int asiCount = 0, gtaCount = 0;
                for (int i = 0; i < 512 && (asiCount < 48 || gtaCount < 48) && (p - rawBuf) < 3950; ++i) {
                    const uintptr_t slotAddr = reinterpret_cast<uintptr_t>(&sp[i]);
                    if (slotAddr + sizeof(uint32_t) > regionEnd) break;
                    const uint32_t v = sp[i];
                    if (asiCount < 48 && asiSize && v >= asiBase && v < asiBase + asiSize) {
                        p = hexWrite(p, "ASI_RET=", static_cast<uint32_t>(v - asiBase));
                        ++asiCount;
                    } else if (gtaCount < 48 && gtaSize && v >= gtaBase && v < gtaBase + gtaSize) {
                        p = hexWrite(p, "GTA_RET=", static_cast<uint32_t>(v - gtaBase));
                        ++gtaCount;
                    }
                }
            }
            DWORD written = 0;
            WriteFile(hRaw, rawBuf, static_cast<DWORD>(p - rawBuf), &written, nullptr);
            CloseHandle(hRaw);
        }
    }

    EnsureDbgHelpInitialized();

    CrashLockGuard lock;

    if (IsBenignOsModuleAddress(addr)) {
        char osInfo[384]{};
        FormatAddressDetailed(addr, osInfo, sizeof(osInfo));
        Core::Log::Info("[VEH] Caught OS/COM exception %s (0x%08X) at 0x%08X (%s) TID=%lu",
            GetExceptionName(rec->ExceptionCode),
            static_cast<uint32>(rec->ExceptionCode),
            static_cast<uint32>(addr),
            osInfo,
            static_cast<unsigned long>(GetCurrentThreadId()));
        t_inCrashHandler = false;
        return EXCEPTION_CONTINUE_SEARCH;
    }

    const uint32 seq = g_CrashSeq.fetch_add(1, std::memory_order_relaxed) + 1;
    const DWORD tid = GetCurrentThreadId();
    const bool isShutdown = (addr != 0) && [&]() {
        char tmp[256]{};
        FormatAddressDetailed(addr, tmp, sizeof(tmp));
        return std::strstr(tmp, "RtlDllShutdownInProgress") != nullptr;
    }();

    char addrInfo[384]{};
    FormatAddressDetailed(addr, addrInfo, sizeof(addrInfo));

    Core::Log::Error("=== CRASH DETECTED (#%u, TID=%lu%s) ===",
        seq, static_cast<unsigned long>(tid), isShutdown ? ", SHUTDOWN" : "");
    Core::Log::Error("Exception: %s (0x%08X) at 0x%08X (%s)",
        GetExceptionName(rec->ExceptionCode),
        static_cast<uint32>(rec->ExceptionCode),
        static_cast<uint32>(addr),
        addrInfo);

    if ((rec->ExceptionCode == EXCEPTION_ACCESS_VIOLATION || rec->ExceptionCode == EXCEPTION_IN_PAGE_ERROR) &&
        rec->NumberParameters >= 2) {
        const ULONG_PTR op = rec->ExceptionInformation[0];
        const char* opName = (op == 0) ? "READ" : (op == 1) ? "WRITE" : (op == 8) ? "DEP/EXECUTE" : "UNKNOWN";
        Core::Log::Error("Reason: Invalid memory %s at address 0x%08X%s",
            opName,
            static_cast<uint32>(rec->ExceptionInformation[1]),
            (rec->ExceptionInformation[1] < 0x10000u) ? " (likely NULL/offset pointer dereference)" : "");
    }

    struct RegEntry { const char* name; DWORD val; };
    const RegEntry regs[] = {
        { "EAX", ctx->Eax }, { "EBX", ctx->Ebx }, { "ECX", ctx->Ecx },
        { "EDX", ctx->Edx }, { "ESI", ctx->Esi }, { "EDI", ctx->Edi },
        { "EBP", ctx->Ebp }, { "ESP", ctx->Esp }, { "EIP", ctx->Eip },
    };
    Core::Log::Error("Registers:");
    for (const auto& r : regs) {
        char regInfo[384]{};
        AnnotateValue(r.val, ctx->Esp, regInfo, sizeof(regInfo));
        Core::Log::Error("  %s=0x%08X (%s)", r.name, static_cast<uint32>(r.val), regInfo);
    }

    if (g_LastMoveBlendPed || g_LastMoveBlendObj || g_LastMoveBlendFn1) {
        char fn1Info[384]{};
        AnnotateValue(g_LastMoveBlendFn1, ctx->Esp, fn1Info, sizeof(fn1Info));
        Core::Log::Error("Last CPed::UpdateMovementAndSpeech: ped=0x%08X objA90=0x%08X vtbl=0x%08X fn1=0x%08X (%s)",
            g_LastMoveBlendPed, g_LastMoveBlendObj, g_LastMoveBlendVtbl, g_LastMoveBlendFn1, fn1Info);
    }

    DumpBreadcrumbs();

    int walkedFrames = 0;
    if (g_DbgHelp.ready && g_DbgHelp.pStackWalk64 && g_DbgHelp.pSymFunctionTableAccess64 && g_DbgHelp.pSymGetModuleBase64) {
        CONTEXT walkCtx = *ctx;
        STACKFRAME64 frame{};
        frame.AddrPC.Offset = ctx->Eip;
        frame.AddrPC.Mode = AddrModeFlat;
        frame.AddrFrame.Offset = ctx->Ebp;
        frame.AddrFrame.Mode = AddrModeFlat;
        frame.AddrStack.Offset = ctx->Esp;
        frame.AddrStack.Mode = AddrModeFlat;

        Core::Log::Error("Call Stack (up to 64 frames, PDB symbols %s):", g_DbgHelp.ready ? "loaded" : "unavailable");
        const HANDLE proc = GetCurrentProcess();
        const HANDLE thd = GetCurrentThread();
        for (int i = 0; i < 64; ++i) {
            if (!g_DbgHelp.pStackWalk64(
                    IMAGE_FILE_MACHINE_I386, proc, thd, &frame, &walkCtx, nullptr,
                    g_DbgHelp.pSymFunctionTableAccess64, g_DbgHelp.pSymGetModuleBase64, nullptr)) {
                break;
            }
            if (frame.AddrPC.Offset == 0) {
                break;
            }
            char frameInfo[384]{};
            FormatAddressDetailed(static_cast<uintptr_t>(frame.AddrPC.Offset), frameInfo, sizeof(frameInfo));
            Core::Log::Error("  #%02d 0x%08X (%s)", i, static_cast<uint32>(frame.AddrPC.Offset), frameInfo);
            ++walkedFrames;
        }
    }

    // Fallback EBP-chain + ESP-seeded StackWalk64 when EIP==0 or StackWalk64 stops early
    if (walkedFrames <= 2) {
        if (IsReadableMemory(static_cast<uintptr_t>(ctx->Ebp), 8)) {
            Core::Log::Error("EBP Frame Chain Fallback:");
            uintptr_t curEbp = static_cast<uintptr_t>(ctx->Ebp);
            for (int i = 0; i < 32 && curEbp >= 0x10000u && IsReadableMemory(curEbp, 8); ++i) {
                const uint32 nextEbp = *reinterpret_cast<const uint32*>(curEbp);
                const uint32 retAddr = *reinterpret_cast<const uint32*>(curEbp + 4);
                char retInfo[384]{};
                FormatAddressDetailed(retAddr, retInfo, sizeof(retInfo));
                Core::Log::Error("  EBP#%02d [0x%08X] -> 0x%08X (%s)", i, static_cast<uint32>(curEbp), retAddr, retInfo);
                if (nextEbp <= curEbp || nextEbp - curEbp > 0x100000u) {
                    break;
                }
                curEbp = nextEbp;
            }
        }
        if (g_DbgHelp.ready && g_DbgHelp.pStackWalk64 && IsReadableMemory(static_cast<uintptr_t>(ctx->Esp), 4)) {
            for (int j = 0; j < 64; ++j) {
                const uintptr_t sp = static_cast<uintptr_t>(ctx->Esp) + static_cast<uintptr_t>(j * 4);
                if (!IsReadableMemory(sp, 4)) break;
                const uint32 candidate = *reinterpret_cast<const uint32*>(sp);
                if (IsExecutableAddress(candidate)) {
                    CONTEXT seedCtx = *ctx;
                    seedCtx.Eip = candidate;
                    seedCtx.Esp = static_cast<DWORD>(sp + 4);
                    STACKFRAME64 sframe{};
                    sframe.AddrPC.Offset = seedCtx.Eip;
                    sframe.AddrPC.Mode = AddrModeFlat;
                    sframe.AddrFrame.Offset = seedCtx.Ebp;
                    sframe.AddrFrame.Mode = AddrModeFlat;
                    sframe.AddrStack.Offset = seedCtx.Esp;
                    sframe.AddrStack.Mode = AddrModeFlat;
                    Core::Log::Error("ESP-Seeded Call Stack (from Ret@+0x%X):", j * 4);
                    for (int k = 0; k < 24; ++k) {
                        if (!g_DbgHelp.pStackWalk64(
                                IMAGE_FILE_MACHINE_I386, GetCurrentProcess(), GetCurrentThread(),
                                &sframe, &seedCtx, nullptr,
                                g_DbgHelp.pSymFunctionTableAccess64, g_DbgHelp.pSymGetModuleBase64, nullptr)) {
                            break;
                        }
                        if (sframe.AddrPC.Offset == 0) break;
                        char sInfo[384]{};
                        FormatAddressDetailed(static_cast<uintptr_t>(sframe.AddrPC.Offset), sInfo, sizeof(sInfo));
                        Core::Log::Error("  Seed#%02d 0x%08X (%s)", k, static_cast<uint32>(sframe.AddrPC.Offset), sInfo);
                    }
                    break;
                }
            }
        }
    }

    if (IsReadableMemory(static_cast<uintptr_t>(ctx->Esp), 4)) {
        const uintptr_t ret0 = *reinterpret_cast<const uintptr_t*>(ctx->Esp);
        Core::Log::Error("Code Bytes:");
        DumpCodeBytes("EIP", addr, 8, 16);
        if (IsExecutableAddress(ret0)) {
            DumpCodeBytes("[ESP] Caller", ret0, 12, 8);
        }

        Core::Log::Error("Stack Return Addresses (executable code pointers in ESP..ESP+0x800):");
        int retCount = 0;
        uintptr_t firstExecRet = 0;
        for (int i = 0; i < 512; ++i) {
            const uintptr_t sp = static_cast<uintptr_t>(ctx->Esp) + static_cast<uintptr_t>(i * 4);
            if (!IsReadableMemory(sp, 4)) {
                break;
            }
            const uint32 val = *reinterpret_cast<const uint32*>(sp);
            if (IsExecutableAddress(val)) {
                if (!firstExecRet) firstExecRet = val;
                char codeInfo[384]{};
                if (FormatAddressDetailed(val, codeInfo, sizeof(codeInfo))) {
                    Core::Log::Error("  Ret[+%03X]: 0x%08X (%s)", i * 4, val, codeInfo);
                    if (++retCount >= 48) {
                        break;
                    }
                }
            }
        }
        if (firstExecRet && firstExecRet != ret0) {
            DumpCodeBytes("FirstStackRet", firstExecRet, 16, 8);
        }

        Core::Log::Error("Raw Stack (ESP, 0x100 bytes / 64 dwords):");
        for (int i = 0; i < 64; ++i) {
            const uintptr_t sp = static_cast<uintptr_t>(ctx->Esp) + static_cast<uintptr_t>(i * 4);
            if (!IsReadableMemory(sp, 4)) {
                break;
            }
            const uint32 val = *reinterpret_cast<const uint32*>(sp);
            char stackMod[384]{};
            AnnotateValue(val, ctx->Esp, stackMod, sizeof(stackMod));
            Core::Log::Error("  Stack[+%02X]: 0x%08X (%s)", i * 4, val, stackMod);
        }
    }

    if (!isShutdown && !g_FirstFatalDumpSaved.exchange(true, std::memory_order_relaxed)) {
        DumpOtherThreads(tid);
        WriteCrashMinidump(ex);
    }

    t_inCrashHandler = false;
    return EXCEPTION_CONTINUE_SEARCH;
}

static LONG WINAPI VectoredCrashHandler(EXCEPTION_POINTERS* ex) {
    if (Core::Hook::IsQuickCheckActive()) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    if (!ex || !ex->ExceptionRecord) {
        return EXCEPTION_CONTINUE_SEARCH;
    }

    const DWORD code = ex->ExceptionRecord->ExceptionCode;
    switch (code) {
    case EXCEPTION_ACCESS_VIOLATION:
    case EXCEPTION_IN_PAGE_ERROR:
    case EXCEPTION_ILLEGAL_INSTRUCTION:
    case EXCEPTION_INT_DIVIDE_BY_ZERO:
    case EXCEPTION_INT_OVERFLOW:
    case EXCEPTION_PRIV_INSTRUCTION:
    case EXCEPTION_STACK_OVERFLOW:
    case 0xC0000409u: // STATUS_STACK_BUFFER_OVERRUN
    case 0xC0000374u: // STATUS_HEAP_CORRUPTION
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:
    case EXCEPTION_FLT_DIVIDE_BY_ZERO:
    case EXCEPTION_FLT_INVALID_OPERATION:
    case EXCEPTION_FLT_OVERFLOW:
    case EXCEPTION_FLT_STACK_CHECK:
    case EXCEPTION_DATATYPE_MISALIGNMENT:
    case EXCEPTION_BREAKPOINT:
        break;
    default:
        return EXCEPTION_CONTINUE_SEARCH;
    }

    static thread_local bool t_inCrash = false;
    if (t_inCrash) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    t_inCrash = true;
    const LONG result = CrashHandler(ex);
    t_inCrash = false;
    return result;
}

// Complete Edition -> 1.0.7.0 script native compatibility (0x5A76D0, __usercall @<eax>(hash@<esi>)):
// Complete Edition script.img calls newer/multiplayer natives (e.g. 0x2C89A1F9 / 747217401 on phone open)
// that don't exist in 1.0.7.0, causing SCRT70. Stub missing natives to safely return 0.
static void __cdecl StubNativeReturnZero(uint32* ctx) {
    if (ctx && ctx[0]) {
        *reinterpret_cast<uint32*>(ctx[0]) = 0;
    }
}

static uint32 __stdcall LookupOrStubNative(uint32 hash) {
    const uint32 capacity = Core::StaticRef<uint32>(0x198332C);
    const uint32* table = Core::StaticRef<uint32*>(0x1983328);
    if (capacity != 0 && table != nullptr) {
        uint32 idx = hash % capacity;
        uint32 probe = hash;
        uint32 entryHash = table[2 * idx];
        if (entryHash != hash) {
            while (entryHash != 0) {
                probe = (probe >> 1) + 1;
                idx = (probe + idx) % capacity;
                entryHash = table[2 * idx];
                if (entryHash == hash) {
                    break;
                }
            }
        }
        if (entryHash == hash) {
            return table[2 * idx + 1];
        }
    }

    Core::Log::Info("[Script] Stubbed missing 1.0.7.0 native: 0x%08X (%u)", hash, hash);
    return reinterpret_cast<uint32>(&StubNativeReturnZero);
}

static void __declspec(naked) HookedLookupNative() {
    __asm {
        push esi
        call LookupOrStubNative
        ret
    }
}

// Complete Edition multi-WTD radio logo fix (0x821500 / 0x821520, __thiscall):
// radiohud.dat lists both base and _eflc WTDs; don't overwrite an already-loaded sprite with null
// when scanning a WTD that doesn't contain that station's logo.
static char __fastcall HookedLoadRadioColoredLogo(uint8* self) {
    if (*reinterpret_cast<uint32*>(self + 4) != 0) {
        return 1;
    }
    if (self[0x10F] == 0) {
        return 0;
    }
    Core::Hook::CallMethod<int>(0x8534A0, self + 4, reinterpret_cast<const char*>(self + 0x10F));
    return 1;
}

static char __fastcall HookedLoadRadioNonColoredLogo(uint8* self) {
    if (*reinterpret_cast<uint32*>(self + 8) != 0) {
        return 1;
    }
    if (self[0x10] == 0) {
        return 0;
    }
    Core::Hook::CallMethod<int>(0x8534A0, self + 8, reinterpret_cast<const char*>(self + 0x10));
    return 1;
}

static void InstallCompatibilityHooks() {
    Core::Hook::Install(0x821500, &HookedLoadRadioColoredLogo);
    Core::Hook::Install(0x821520, &HookedLoadRadioNonColoredLogo);
    Core::Hook::Install(0x5A76D0, &HookedLookupNative);

    Core::Log::Info("Complete Edition compatibility hooks installed");
}

static int32 __cdecl HookedOnEpisodeChangedBreadcrumb() {
    RecordBreadcrumb("CGame::OnEpisodeChanged");
    return CGame::OnEpisodeChanged();
}

static int32 __cdecl HookedPickupsInitBreadcrumb() {
    RecordBreadcrumb("CPickups::Init");
    return CPickups::Init();
}

static void __fastcall HookedPlayerInfoClearBreadcrumb(CPlayerInfo* self, void*) {
    RecordBreadcrumb("CPlayerInfo::Clear (self=%p)", self);
    self->Clear();
}

static void InstallBreadcrumbHooks() {
    Core::Hook::Install(0x4202A0, &HookedOnEpisodeChangedBreadcrumb);
    Core::Hook::Install(0x9357E0, &HookedPickupsInitBreadcrumb);
    Core::Hook::Install(0x878AF0, &HookedPlayerInfoClearBreadcrumb);
}

static void InitPlugin() {
    const uintptr_t base = Core::GetBaseAddr();
    g_GameRange = GetModuleRange(GetModuleHandleA(nullptr));
    g_SelfRange = GetModuleRange(g_SelfModule);

    Core::Log::Init();
    AddVectoredExceptionHandler(1, VectoredCrashHandler);
    SetUnhandledExceptionFilter(CrashHandler);
    RecordBreadcrumb("InitPlugin start (GTAIV=%08X Self=%08X)",
        static_cast<uint32>(g_GameRange.start), static_cast<uint32>(g_SelfRange.start));

    Core::Log::Info("gta4_reversed loaded!");
    Core::Log::Info("GTAIV.exe Base: 0x%08X (ASLR delta: 0x%08X)",
        static_cast<uint32>(base),
        static_cast<uint32>(base - 0x400000u));

    InstallCompatibilityHooks();

    CVector::InjectHooks();
    CMatrix::InjectHooks();
    CPoolBase::InjectHooks();
    CGeneral::InjectHooks();
    CTimer::InjectHooks();
    CClock::InjectHooks();
    CWeather::InjectHooks();
    CCheat::InjectHooks();
    CStats::InjectHooks();
    CEntity::InjectHooks();
    CDynamicEntity::InjectHooks();
    CPhysical::InjectHooks();
    CPed::InjectHooks();
    CPedData::InjectHooks();
    CPedIntelligence::InjectHooks();
    CPedMoveBlend::InjectHooks();
    CPedAudio::InjectHooks();
    CVehicle::InjectHooks();
    CAutomobile::InjectHooks();
    CBike::InjectHooks();
    CBoat::InjectHooks();
    CHeli::InjectHooks();
    CTrain::InjectHooks();
    CPlane::InjectHooks();
    CObject::InjectHooks();
    CLoadingScreens::InjectHooks();
    CWorld::InjectHooks();
    CWeaponInfo::InjectHooks();
    CCam::InjectHooks();
    rage::fiStream::InjectHooks();
    CFileMgr::InjectHooks();
    CDummyObject::InjectHooks();
    CIplStore::InjectHooks();
    CRadar::InjectHooks();
    CFont::InjectHooks();
    CCamera::InjectHooks();
    CExplosion::InjectHooks();
    CPlayerInfo::InjectHooks();
    CWanted::InjectHooks();
    CBuilding::InjectHooks();
    CModelInfo::InjectHooks();
    CTxdStore::InjectHooks();
    CStreaming::InjectHooks();
    CPad::InjectHooks();
    CPickups::InjectHooks();
    CGame::InjectHooks();
    CTheZones::InjectHooks();
    CGarages::InjectHooks();
    CTask::InjectHooks();
    CTaskMoveInterface::InstallHooks();
    CTaskSimpleMove::InstallHooks();
    CTaskComplexMove::InstallHooks();
    InstallTasksSimpleHooks();
    Game::InstallTasksSimpleMiscHooks();
    InstallTasksMoveHooks();
    Game::InstallTasksMoveNavHooks();
    InstallTasksVehicleHooks();
    InstallTasksVehicleDriveHooks();
    InstallTasksCombatHooks();
    InstallTasksCombatArrestHooks();
    InstallTasksComplexHooks();
    Game::InstallTasksComplexMiscAHooks();
    Game::TasksComplexMiscB::Install();
    CFireManager::InstallHooks();
    CHud::InstallHooks();
    C2dEffect::InjectHooks();
    FactoriesMisc::InjectHooks();
    CPedFormation::InjectHooks();
    CPedAttractor::InjectHooks();
    Scanners::InstallHooks();
    PortalTracker::InstallHooks();
    AnimPlayer::InstallHooks();
    Game::IkManager::InstallHooks();
    ResolveEventSymbols();
    InstallEventsHooks();
    InstallEventsAIHooks();
    Game::EventHandler::InstallHooks();
    Game::InteriorPortal::InstallHooks();
    Game::PlayerDummyPed::InstallHooks();
    Game::AnimScriptMisc::InstallHooks();
    rage::phBound::InjectHooks();
    rage::phBoundComposite::InjectHooks();
    rage::phBoundGeometry::InjectHooks();
    rage::phBoundBVH::InjectHooks();
    rage::phArchetype::InjectHooks();
    rage::phInst::InjectHooks();
    rage::phCollider::InjectHooks();
    rage::phArticulatedCollider::InjectHooks();
    rage::phConstraint::InjectHooks();
    rage::phLevelNew::InjectHooks();
    rage::phSimulator::InjectHooks();

    Tools::DebugMenu::Init();
    InstallBreadcrumbHooks();
    RecordBreadcrumb("InitPlugin complete");
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_SelfModule = hModule;
        DisableThreadLibraryCalls(hModule);
        InitPlugin();
    } else if (reason == DLL_PROCESS_DETACH) {
        Tools::DebugMenu::Shutdown();
        Core::Hook::UninstallAll();
        Core::Log::Shutdown();
    }
    return TRUE;
}
