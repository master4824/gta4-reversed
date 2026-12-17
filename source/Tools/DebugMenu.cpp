#include "StdInc.h"
#include "Tools/DebugMenu.h"
#include "Tools/QuickCheckApi.h"
#include "Core/Hook.h"
#include "Core/Log.h"
#include "Core/LtcgThunk.h"
#include "Game/Cheat.h"
#include "Game/Clock.h"
#include "Game/Explosion.h"
#include "Game/Game.h"
#include "Game/Ped.h"
#include "Game/Pickups.h"
#include "Game/PlayerInfo.h"
#include "Game/Pools.h"
#include "Game/Timer.h"
#include "Game/Vehicle.h"
#include "Game/Weather.h"
#include "Game/Zones.h"

#include "imgui.h"
#include "imgui_impl_dx9.h"
#include "imgui_impl_win32.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <functional>
#include <mutex>
#include <d3d9.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace Tools::DebugMenu {

namespace {
    using EndSceneFn       = HRESULT(__stdcall*)(IDirect3DDevice9*);
    using ResetFn          = HRESULT(__stdcall*)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
    using GetDeviceStateFn = HRESULT(__stdcall*)(IDirectInputDevice8A*, DWORD, LPVOID);
    using GetDeviceDataFn  = HRESULT(__stdcall*)(IDirectInputDevice8A*, DWORD, LPDIDEVICEOBJECTDATA, LPDWORD, DWORD);
    using SetCursorPosFn   = BOOL(WINAPI*)(int, int);
    using ClipCursorFn     = BOOL(WINAPI*)(const RECT*);

    EndSceneFn       oEndScene       = nullptr;
    ResetFn          oReset          = nullptr;
    GetDeviceStateFn oGetDeviceState = nullptr;
    GetDeviceDataFn  oGetDeviceData  = nullptr;
    SetCursorPosFn   oSetCursorPos   = nullptr;
    ClipCursorFn     oClipCursor     = nullptr;

    struct InlineHookBackup {
        uintptr_t addr = 0;
        uint8     bytes[7]{}; // up to 5 before + 2 at addr (for hotpatch) or 5 at addr
        int32     offsetFromAddr = 0;
        size_t    size = 0;
        void*     trampoline = nullptr;
        bool      installed = false;
    };

    InlineHookBackup g_EndSceneHook{};
    InlineHookBackup g_ResetHook{};
    InlineHookBackup g_DiStateHook{};
    InlineHookBackup g_DiDataHook{};
    InlineHookBackup g_SetCursorPosHook{};
    InlineHookBackup g_ClipCursorHook{};

    HWND    g_GameHwnd   = nullptr;
    WNDPROC g_OrigWndProc = nullptr;
    HANDLE  g_HookThread = nullptr;

    bool g_ImGuiReady = false;
    bool g_MenuOpen   = false;
    bool g_Running    = true;

    // Independent modular debug windows (gta-reversed style)
    bool g_WinPlayerVeh    = true;
    bool g_WinTeleport     = false;
    bool g_WinCheats       = false;
    bool g_WinWorld        = false;
    bool g_WinPools        = false;
    bool g_WinPedInspector = false;
    bool g_WinEventsLog    = false;
    bool g_WinQuickCheck   = false;
    bool g_WinHooks        = false;

    bool g_PinPools        = false;
    bool g_PinPedInspector = false;

    // Per-frame persistent toggles
    bool  g_GodMode           = false;
    bool  g_FreezeWanted      = false;
    int32 g_FrozenWantedLevel = 0;
    bool  g_FreezeClock       = false;
    int32 g_FrozenHour        = 12;
    int32 g_FrozenMin         = 0;

    float g_TpPos[3] = { -16.0f, -52.0f, 15.0f };
    int   g_InspectTarget = 0; // 0 = Local Player, 1 = Nearest NPC
    char  g_LogFilter[128]   = "";
    char  g_QcFilter[128]    = "";
    char  g_HookFilter[128]  = "";

    bool InstallInlineHook(void* target, void* detour, void** outOrig, InlineHookBackup& bk, const char* name) {
        if (!target || !detour || !outOrig) return false;
        uint8* p = reinterpret_cast<uint8*>(target);

        Core::Log::Info("[DebugMenu] %s @ 0x%p bytes: [-5:%02X %02X %02X %02X %02X] [%02X %02X %02X %02X %02X %02X]",
            name, p, p[-5], p[-4], p[-3], p[-2], p[-1], p[0], p[1], p[2], p[3], p[4], p[5]);

        auto isPad = [](uint8 b) { return b == 0x90 || b == 0xCC; };

        // Case 1: Standard Windows /hotpatch prologue (5x NOP/INT3 before func, mov edi, edi at +0)
        if (p[0] == 0x8B && p[1] == 0xFF && isPad(p[-5]) && isPad(p[-4]) && isPad(p[-3]) && isPad(p[-2]) && isPad(p[-1])) {
            DWORD oldProt = 0;
            if (!VirtualProtect(p - 5, 7, PAGE_EXECUTE_READWRITE, &oldProt)) return false;
            bk.addr = reinterpret_cast<uintptr_t>(p);
            bk.offsetFromAddr = -5;
            bk.size = 7;
            std::memcpy(bk.bytes, p - 5, 7);

            const int32 rel = static_cast<int32>(reinterpret_cast<uintptr_t>(detour) - reinterpret_cast<uintptr_t>(p));
            p[-5] = 0xE9;
            std::memcpy(p - 4, &rel, 4);
            p[0] = 0xEB; // jmp short -7 (to p - 5)
            p[1] = 0xF9;

            DWORD dummy = 0;
            VirtualProtect(p - 5, 7, oldProt, &dummy);
            FlushInstructionCache(GetCurrentProcess(), p - 5, 7);

            *outOrig = p + 2;
            bk.installed = true;
            return true;
        }

        // Case 2: 5-byte prologue "8B FF 55 8B EC" without hotpatch padding
        if (p[0] == 0x8B && p[1] == 0xFF && p[2] == 0x55 && p[3] == 0x8B && p[4] == 0xEC) {
            uint8* tramp = static_cast<uint8*>(VirtualAlloc(nullptr, 16, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
            if (!tramp) return false;
            std::memcpy(tramp, p, 5);
            tramp[5] = 0xE9;
            const int32 backRel = static_cast<int32>((reinterpret_cast<uintptr_t>(p) + 5) - (reinterpret_cast<uintptr_t>(tramp) + 10));
            std::memcpy(tramp + 6, &backRel, 4);

            DWORD oldProt = 0;
            if (!VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &oldProt)) {
                VirtualFree(tramp, 0, MEM_RELEASE);
                return false;
            }
            bk.addr = reinterpret_cast<uintptr_t>(p);
            bk.offsetFromAddr = 0;
            bk.size = 5;
            std::memcpy(bk.bytes, p, 5);
            bk.trampoline = tramp;

            p[0] = 0xE9;
            const int32 rel = static_cast<int32>(reinterpret_cast<uintptr_t>(detour) - (reinterpret_cast<uintptr_t>(p) + 5));
            std::memcpy(p + 1, &rel, 4);

            DWORD dummy = 0;
            VirtualProtect(p, 5, oldProt, &dummy);
            FlushInstructionCache(GetCurrentProcess(), p, 5);

            *outOrig = tramp;
            bk.installed = true;
            return true;
        }

        // Case 3: Already hooked with E9 rel32 (chain onto existing detour)
        if (p[0] == 0xE9) {
            int32 existingRel = 0;
            std::memcpy(&existingRel, p + 1, 4);
            void* existingTarget = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(p) + 5 + existingRel);

            DWORD oldProt = 0;
            if (!VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &oldProt)) return false;
            bk.addr = reinterpret_cast<uintptr_t>(p);
            bk.offsetFromAddr = 0;
            bk.size = 5;
            std::memcpy(bk.bytes, p, 5);

            const int32 rel = static_cast<int32>(reinterpret_cast<uintptr_t>(detour) - (reinterpret_cast<uintptr_t>(p) + 5));
            std::memcpy(p + 1, &rel, 4);

            DWORD dummy = 0;
            VirtualProtect(p, 5, oldProt, &dummy);
            FlushInstructionCache(GetCurrentProcess(), p, 5);

            *outOrig = existingTarget;
            bk.installed = true;
            return true;
        }

        // Case 4: MSVC SEH4 prologue "6A <imm8> B8 <imm32>" (7 bytes: push imm8; mov eax, imm32)
        if (p[0] == 0x6A && p[2] == 0xB8) {
            uint8* tramp = static_cast<uint8*>(VirtualAlloc(nullptr, 16, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
            if (!tramp) return false;
            std::memcpy(tramp, p, 7);
            tramp[7] = 0xE9;
            const int32 backRel = static_cast<int32>((reinterpret_cast<uintptr_t>(p) + 7) - (reinterpret_cast<uintptr_t>(tramp) + 12));
            std::memcpy(tramp + 8, &backRel, 4);

            DWORD oldProt = 0;
            if (!VirtualProtect(p, 7, PAGE_EXECUTE_READWRITE, &oldProt)) {
                VirtualFree(tramp, 0, MEM_RELEASE);
                return false;
            }
            bk.addr = reinterpret_cast<uintptr_t>(p);
            bk.offsetFromAddr = 0;
            bk.size = 7;
            std::memcpy(bk.bytes, p, 7);
            bk.trampoline = tramp;

            p[0] = 0xE9;
            const int32 rel = static_cast<int32>(reinterpret_cast<uintptr_t>(detour) - (reinterpret_cast<uintptr_t>(p) + 5));
            std::memcpy(p + 1, &rel, 4);
            p[5] = 0x90;
            p[6] = 0x90;

            DWORD dummy = 0;
            VirtualProtect(p, 7, oldProt, &dummy);
            FlushInstructionCache(GetCurrentProcess(), p, 7);

            *outOrig = tramp;
            bk.installed = true;
            return true;
        }

        Core::Log::Error("[DebugMenu] Unsupported prologue for %s at 0x%p", name, p);
        return false;
    }

    void RemoveInlineHook(InlineHookBackup& bk) {
        if (!bk.installed || !bk.addr || bk.size == 0) return;
        uint8* p = reinterpret_cast<uint8*>(bk.addr) + bk.offsetFromAddr;
        DWORD oldProt = 0;
        if (VirtualProtect(p, bk.size, PAGE_EXECUTE_READWRITE, &oldProt)) {
            std::memcpy(p, bk.bytes, bk.size);
            DWORD dummy = 0;
            VirtualProtect(p, bk.size, oldProt, &dummy);
            FlushInstructionCache(GetCurrentProcess(), p, bk.size);
        }
        if (bk.trampoline) {
            VirtualFree(bk.trampoline, 0, MEM_RELEASE);
            bk.trampoline = nullptr;
        }
        bk.installed = false;
    }

    HRESULT __stdcall HookedGetDeviceState(IDirectInputDevice8A* dev, DWORD cbData, LPVOID lpvData) {
        if (g_MenuOpen && lpvData && cbData > 0) {
            std::memset(lpvData, 0, cbData);
            return DI_OK;
        }
        return oGetDeviceState(dev, cbData, lpvData);
    }

    HRESULT __stdcall HookedGetDeviceData(IDirectInputDevice8A* dev, DWORD cbObjectData,
        LPDIDEVICEOBJECTDATA rgdod, LPDWORD pdwInOut, DWORD dwFlags) {
        if (g_MenuOpen) {
            const HRESULT hr = oGetDeviceData(dev, cbObjectData, rgdod, pdwInOut, dwFlags);
            if (pdwInOut) {
                *pdwInOut = 0;
            }
            return SUCCEEDED(hr) ? DI_OK : hr;
        }
        return oGetDeviceData(dev, cbObjectData, rgdod, pdwInOut, dwFlags);
    }

    BOOL WINAPI HookedSetCursorPos(int X, int Y) {
        if (g_MenuOpen) {
            return TRUE;
        }
        return oSetCursorPos(X, Y);
    }

    BOOL WINAPI HookedClipCursor(const RECT* lpRect) {
        if (g_MenuOpen) {
            return TRUE;
        }
        return oClipCursor(lpRect);
    }

    LRESULT CALLBACK HookedWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (msg == WM_KEYDOWN && (wParam == VK_F10 || wParam == VK_INSERT) && ((lParam & (1 << 30)) == 0)) {
            g_MenuOpen = !g_MenuOpen;
            if (g_MenuOpen) {
                if (oClipCursor) oClipCursor(nullptr);
                else ClipCursor(nullptr);
            }
            Core::Log::InfoOnce("debug_menu_toggled", "[TEST] DebugMenu toggled via hotkey (%s)",
                g_MenuOpen ? "OPEN" : "CLOSED");
            return 0;
        }

        if (g_MenuOpen && g_ImGuiReady) {
            if (msg == WM_SETCURSOR) {
                SetCursor(nullptr);
                return TRUE;
            }
            if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam)) {
                return 1;
            }
            switch (msg) {
            case WM_INPUT:
            case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK:
            case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_RBUTTONDBLCLK:
            case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_MBUTTONDBLCLK:
            case WM_XBUTTONDOWN: case WM_XBUTTONUP: case WM_XBUTTONDBLCLK:
            case WM_MOUSEWHEEL:  case WM_MOUSEHWHEEL: case WM_MOUSEMOVE:
            case WM_KEYDOWN:     case WM_KEYUP:     case WM_CHAR:
            case WM_SYSKEYDOWN:  case WM_SYSKEYUP:  case WM_SYSCHAR:
                return 0;
            default:
                break;
            }
        }

        return CallWindowProcA(g_OrigWndProc, hwnd, msg, wParam, lParam);
    }

    void InitImGui(IDirect3DDevice9* device) {
        D3DDEVICE_CREATION_PARAMETERS cp{};
        const HRESULT cpHr = device->GetCreationParameters(&cp);
        if (FAILED(cpHr) || !cp.hFocusWindow) {
            Core::Log::InfoOnce("debug_menu_cp_fail",
                "[DebugMenu] GetCreationParameters failed (hr=0x%08X, hwnd=0x%p)",
                static_cast<uint32>(cpHr), cp.hFocusWindow);
            return;
        }

        g_GameHwnd = cp.hFocusWindow;
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        // Mouse-only menu navigation: no keyboard nav flags
        io.IniFilename = nullptr; // Don't clutter game dir with imgui.ini

        ImGui::StyleColorsDark();
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding    = 4.0f;
        style.FrameRounding     = 3.0f;
        style.ScrollbarRounding = 3.0f;
        style.WindowBorderSize  = 1.0f;
        style.FrameBorderSize   = 1.0f;
        style.ItemSpacing       = ImVec2(6.0f, 4.0f);
        style.Colors[ImGuiCol_MenuBarBg]     = ImVec4(0.08f, 0.10f, 0.12f, 0.94f);
        style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.12f, 0.24f, 0.16f, 1.00f);
        style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.20f, 0.50f, 0.30f, 0.80f);

        ImGui_ImplWin32_Init(g_GameHwnd);
        ImGui_ImplDX9_Init(device);

        g_OrigWndProc = reinterpret_cast<WNDPROC>(
            SetWindowLongPtrA(g_GameHwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&HookedWndProc)));

        g_ImGuiReady = true;
        Core::Log::InfoOnce("debug_menu_init", "[TEST] ImGui D3D9 Test Menu initialized (hwnd=0x%p, F10/Insert to toggle)", g_GameHwnd);
    }

    HMODULE s_qcDll = nullptr;
    QuickCheck::RunBatchFn s_qcRun = nullptr;
    QuickCheck::InitCaptureFn s_qcInitCap = nullptr;
    QuickCheck::PollCaptureFn s_qcPollCap = nullptr;
    QuickCheck::ShutdownCaptureFn s_qcShutCap = nullptr;
    QuickCheck::FrozenSnapshot s_qcSnap{};
    std::vector<QuickCheck::Report> s_qcReports;
    char s_qcStatus[256] = "Auto-run armed (waiting 180 frames after world load)...";

    void GetQcBaseDir(char* outDir, size_t sz) {
        outDir[0] = '\0';
        HMODULE hSelf = GetModuleHandleA("gta4_reversed.asi");
        if (hSelf && GetModuleFileNameA(hSelf, outDir, static_cast<DWORD>(sz))) {
            char* slash = std::strrchr(outDir, '\\');
            if (slash) *(slash + 1) = '\0';
        }
    }

    void FindLiveVehicleAndCollider(void*& outVeh, void*& outCol) {
        outVeh = nullptr; outCol = nullptr;
        if (void* pVeh = CPlayerInfo::FindPlayerVehicle(nullptr)) {
            if (void* pCol = Core::Hook::CallMethod<void*>(0x9E7080, pVeh)) {
                outVeh = pVeh; outCol = pCol; return;
            }
        }
        if (CPools::ms_pVehiclePool) {
            for (int32 i = 0; i < CPools::ms_pVehiclePool->m_nSize; ++i) {
                if (void* pVeh = CPools::ms_pVehiclePool->GetAt(i)) {
                    if (void* pCol = Core::Hook::CallMethod<void*>(0x9E7080, pVeh)) {
                        outVeh = pVeh; outCol = pCol; return;
                    }
                }
            }
        }
        if (void* pPed = CPlayerInfo::FindPlayerPed(nullptr)) {
            outCol = Core::Hook::CallMethod<void*>(0x9E7080, pPed);
        }
    }

    bool CaptureQuickCheckSnapshot() {
        void* liveVeh = nullptr;
        void* liveCol = nullptr;
        FindLiveVehicleAndCollider(liveVeh, liveCol);
        if (!liveCol) {
            std::snprintf(s_qcStatus, sizeof(s_qcStatus), "No live collider found yet.");
            return false;
        }
        const uintptr_t base = reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));
        const uint32_t vtblAbs = *reinterpret_cast<const uint32_t*>(liveCol);
        const uint32_t vtblRva = static_cast<uint32_t>(vtblAbs - base + 0x400000u);
        uint32_t colSize = 0x2A0;
        if (vtblRva == 0x00EBC78C) colSize = 0x2F0;
        else if (vtblRva == 0x00EBBFE0 || vtblRva == 0x00EBBFCC) colSize = 0x300;

        const bool flip = s_qcSnap.syntheticUpsideDown;
        std::memset(&s_qcSnap, 0, sizeof(s_qcSnap));
        s_qcSnap.syntheticUpsideDown = flip;
        s_qcSnap.vtblRva = vtblRva;
        s_qcSnap.colliderSize = colSize;
        std::memcpy(s_qcSnap.collider, liveCol, colSize);

        if (void* pSleep = *reinterpret_cast<void* const*>(static_cast<const uint8_t*>(liveCol) + 0x18)) {
            s_qcSnap.hasSleep = true;
            std::memcpy(s_qcSnap.sleep, pSleep, 0x60);
        }
        if (void* pInst = *reinterpret_cast<void* const*>(static_cast<const uint8_t*>(liveCol) + 0x10)) {
            s_qcSnap.hasInst = true;
            std::memcpy(s_qcSnap.inst, pInst, 0x100);
        }

        if (CPools::ms_pPedPool) {
            for (int32 i = 0; i < CPools::ms_pPedPool->m_nSize; ++i) {
                if (void* pPed = CPools::ms_pPedPool->GetAt(i)) {
                    if (!s_qcSnap.hasPed) {
                        s_qcSnap.hasPed = true;
                        std::memcpy(s_qcSnap.pedData, pPed, sizeof(s_qcSnap.pedData));
                    }
                    if (!s_qcSnap.hasArt) {
                        if (void* pArt = Core::Hook::CallMethod<void*>(0x9E7080, pPed)) {
                            const uint32_t av = static_cast<uint32_t>(*reinterpret_cast<const uint32_t*>(pArt) - base + 0x400000u);
                            if (av == 0x00EBC78C) {
                                s_qcSnap.hasArt = true;
                                s_qcSnap.artVtblRva = av;
                                std::memcpy(s_qcSnap.artCollider, pArt, 0x2F0);
                                if (void* pS = *reinterpret_cast<void* const*>(static_cast<const uint8_t*>(pArt) + 0x18)) {
                                    s_qcSnap.hasArtSleep = true;
                                    std::memcpy(s_qcSnap.artSleep, pS, 0x60);
                                }
                                if (void* pI = *reinterpret_cast<void* const*>(static_cast<const uint8_t*>(pArt) + 0x10)) {
                                    s_qcSnap.hasArtInst = true;
                                    std::memcpy(s_qcSnap.artInst, pI, 0x100);
                                }
                            }
                        }
                    }
                    if (s_qcSnap.hasPed && s_qcSnap.hasArt) break;
                }
            }
        }

        if (!liveVeh && CPools::ms_pVehiclePool) {
            for (int32 i = 0; i < CPools::ms_pVehiclePool->m_nSize; ++i) {
                if (void* pVeh = CPools::ms_pVehiclePool->GetAt(i)) {
                    liveVeh = pVeh;
                    break;
                }
            }
        }
        if (liveVeh) {
            s_qcSnap.hasAuto = true;
            std::memcpy(s_qcSnap.autoData, liveVeh, sizeof(s_qcSnap.autoData));
            if (void* pMat = *reinterpret_cast<void* const*>(static_cast<const uint8_t*>(liveVeh) + 0x20)) {
                s_qcSnap.hasAutoMatrix = true;
                std::memcpy(s_qcSnap.autoMatrix, pMat, 0x40);
            }
        }

        if (CPools::ms_pObjectPool) {
            for (int32 i = 0; i < CPools::ms_pObjectPool->m_nSize; ++i) {
                if (void* pObj = CPools::ms_pObjectPool->GetAt(i)) {
                    s_qcSnap.hasObject = true;
                    std::memcpy(s_qcSnap.objectData, pObj, sizeof(s_qcSnap.objectData));
                    break;
                }
            }
        }

        if (CPools::ms_pBuildingPool) {
            for (int32 i = 0; i < CPools::ms_pBuildingPool->m_nSize; ++i) {
                if (void* pBld = CPools::ms_pBuildingPool->GetAt(i)) {
                    s_qcSnap.hasBuilding = true;
                    std::memcpy(s_qcSnap.buildingData, pBld, sizeof(s_qcSnap.buildingData));
                    break;
                }
            }
        }

        s_qcSnap.valid = true;
        std::snprintf(s_qcStatus, sizeof(s_qcStatus), "Frozen! col=0x%X auto=%d ped=%d obj=%d bld=%d art=%d",
            vtblRva, s_qcSnap.hasAuto ? 1 : 0, s_qcSnap.hasPed ? 1 : 0,
            s_qcSnap.hasObject ? 1 : 0, s_qcSnap.hasBuilding ? 1 : 0, s_qcSnap.hasArt ? 1 : 0);
        return true;
    }

    void RunQuickCheckNow(bool doReload) {
        if (!s_qcSnap.valid) {
            if (!CaptureQuickCheckSnapshot()) return;
        }
        char baseDir[MAX_PATH]{};
        GetQcBaseDir(baseDir, MAX_PATH);
        if (doReload || !s_qcRun) {
            if (s_qcDll) {
                if (s_qcShutCap) s_qcShutCap();
                FreeLibrary(s_qcDll);
                s_qcDll = nullptr;
                s_qcRun = nullptr;
                s_qcInitCap = nullptr;
                s_qcPollCap = nullptr;
                s_qcShutCap = nullptr;
            }
            char srcPath[MAX_PATH]{}, dstPath[MAX_PATH]{};
            std::snprintf(srcPath, MAX_PATH, "%sQuickCheckTests.dll", baseDir);
            std::snprintf(dstPath, MAX_PATH, "%sQuickCheckTests_live.dll", baseDir);
            if (!CopyFileA(srcPath, dstPath, FALSE)) {
                std::snprintf(s_qcStatus, sizeof(s_qcStatus), "CopyFile failed (err=%lu)", GetLastError());
                return;
            }
            s_qcDll = LoadLibraryA(dstPath);
            if (!s_qcDll) {
                std::snprintf(s_qcStatus, sizeof(s_qcStatus), "LoadLibrary failed (err=%lu)", GetLastError());
                return;
            }
            s_qcRun = reinterpret_cast<QuickCheck::RunBatchFn>(GetProcAddress(s_qcDll, "RunQuickCheckBatch"));
            s_qcInitCap = reinterpret_cast<QuickCheck::InitCaptureFn>(GetProcAddress(s_qcDll, "InitOneShotCapture"));
            s_qcPollCap = reinterpret_cast<QuickCheck::PollCaptureFn>(GetProcAddress(s_qcDll, "PollOneShotCapture"));
            s_qcShutCap = reinterpret_cast<QuickCheck::ShutdownCaptureFn>(GetProcAddress(s_qcDll, "ShutdownOneShotCapture"));
            if (!s_qcRun) {
                std::snprintf(s_qcStatus, sizeof(s_qcStatus), "Missing RunQuickCheckBatch export");
                return;
            }
        }
        s_qcReports.resize(1024);
        Core::Hook::SetQuickCheckActive(true);
        const int n = s_qcRun(&s_qcSnap, s_qcReports.data(), static_cast<int>(s_qcReports.size()));
        Core::Hook::SetQuickCheckActive(false);
        s_qcReports.resize(n);

        int pass = 0, ulp = 0, clob = 0, fail = 0;
        for (const auto& r : s_qcReports) {
            if (r.crashed || !r.passed) ++fail;
            else if (r.clobberMask != 0) ++clob;
            else if (r.ulpOnly) ++ulp;
            else ++pass;
        }
        std::snprintf(s_qcStatus, sizeof(s_qcStatus),
            "Total=%d | %d PASS / %d ULP / %d CLOB / %d FAIL (saved quickcheck_report.txt)",
            n, pass, ulp, clob, fail);

        char repPath[MAX_PATH]{};
        std::snprintf(repPath, MAX_PATH, "%squickcheck_report.txt", baseDir);
        if (FILE* fp = std::fopen(repPath, "w")) {
            std::fprintf(fp, "=== GTAIV ZERO-CLICK QUICKCHECK REPORT ===\n");
            std::fprintf(fp, "colVtblRVA=0x%08X auto=%d ped=%d obj=%d bld=%d art=%d upsideDown=%d\n",
                s_qcSnap.vtblRva, s_qcSnap.hasAuto ? 1 : 0, s_qcSnap.hasPed ? 1 : 0,
                s_qcSnap.hasObject ? 1 : 0, s_qcSnap.hasBuilding ? 1 : 0, s_qcSnap.hasArt ? 1 : 0,
                s_qcSnap.syntheticUpsideDown ? 1 : 0);
            std::fprintf(fp, "TOTAL: %d | PASS: %d | ULP: %d | CLOBBER: %d | FAIL/CRASH: %d\n",
                n, pass, ulp, clob, fail);
            std::fprintf(fp, "--------------------------------------------------------------------------------------------------------\n");
            for (const auto& r : s_qcReports) {
                const char* st = r.crashed ? "CRASH" : !r.passed ? "FAIL" : (r.clobberMask != 0 ? "CLOBBER" : (r.ulpOnly ? "PASS-ULP" : "PASS"));
                std::fprintf(fp, "%-40s | %-8s | 0x%06X | %s\n", r.name, st, r.origAddr, r.detail);
            }
            std::fclose(fp);
        }
        Core::Log::Info("[QuickCheck] Auto-run: total=%d pass=%d ulp=%d clob=%d fail=%d", n, pass, ulp, clob, fail);
    }

    void TickZeroClickQuickCheck() {
        static bool s_autoDone = false;
        static bool s_captureArmed = false;
        static int s_readyFrames = 0;
        static int s_pollFrames = 0;
        if (!s_autoDone) {
            if (CPlayerInfo::FindPlayerPed(nullptr) != nullptr
                && CPools::ms_pVehiclePool != nullptr
                && CPools::ms_pVehiclePool->m_nUsed > 0) {
                ++s_readyFrames;
                if (s_readyFrames >= 180) {
                    void* v = nullptr;
                    void* c = nullptr;
                    FindLiveVehicleAndCollider(v, c);
                    if (v != nullptr || s_readyFrames >= 600) {
                        s_autoDone = true;
                        CaptureQuickCheckSnapshot();
                        RunQuickCheckNow(true);
                        if (s_qcInitCap) {
                            const int armed = s_qcInitCap();
                            s_captureArmed = (armed > 0);
                            Core::Log::Info("[QuickCheck] Layer 2 1-Shot Capture armed %d hooks", armed);
                        }
                    }
                }
            }
            return;
        }
        if (s_captureArmed && s_qcPollCap) {
            ++s_pollFrames;
            if ((s_pollFrames % 60) == 0) {
                QuickCheck::Report capBuf[64]{};
                Core::Hook::SetQuickCheckActive(true);
                const int nNew = s_qcPollCap(capBuf, 64);
                Core::Hook::SetQuickCheckActive(false);
                if (nNew > 0) {
                    char baseDir[MAX_PATH]{}, repPath[MAX_PATH]{};
                    GetQcBaseDir(baseDir, MAX_PATH);
                    std::snprintf(repPath, MAX_PATH, "%squickcheck_report.txt", baseDir);
                    if (FILE* fp = std::fopen(repPath, "a")) {
                        for (int i = 0; i < nNew; ++i) {
                            const auto& r = capBuf[i];
                            s_qcReports.push_back(r);
                            const char* st = r.crashed ? "CRASH" : !r.passed ? "FAIL" : (r.clobberMask != 0 ? "CLOBBER" : (r.ulpOnly ? "PASS-ULP" : "PASS"));
                            std::fprintf(fp, "%-40s | %-8s | 0x%06X | %s\n", r.name, st, r.origAddr, r.detail);
                        }
                        std::fclose(fp);
                    }
                    Core::Log::Info("[QuickCheck] Layer 2 captured & tested %d new calls", nNew);
                }
            }
        }
    }

    bool IsReadablePtr(const void* ptr, size_t len) {
        if (!ptr || reinterpret_cast<uintptr_t>(ptr) < 0x10000u) return false;
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery(ptr, &mbi, sizeof(mbi))) return false;
        if (mbi.State != MEM_COMMIT) return false;
        if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) return false;
        constexpr DWORD kReadMask = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY
                                  | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
        if ((mbi.Protect & kReadMask) == 0) return false;
        const uintptr_t endPtr = reinterpret_cast<uintptr_t>(ptr) + len;
        const uintptr_t regEnd = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
        return endPtr >= reinterpret_cast<uintptr_t>(ptr) && endPtr <= regEnd;
    }

    bool IsExecutablePtr(const void* ptr) {
        if (!ptr || reinterpret_cast<uintptr_t>(ptr) < 0x10000u) return false;
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery(ptr, &mbi, sizeof(mbi))) return false;
        if (mbi.State != MEM_COMMIT) return false;
        if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) return false;
        constexpr DWORD kExecMask = PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
        return (mbi.Protect & kExecMask) != 0;
    }

    float GetEntityHealth(const CPhysical* ent) {
        if (!ent || !IsReadablePtr(ent, sizeof(CPhysical))) return 0.0f;
        if (ent->m_vftable && IsReadablePtr(ent->m_vftable, 64 * sizeof(void*))) {
            using GetHealthFn = float(__thiscall*)(const CPhysical*);
            auto fn = reinterpret_cast<GetHealthFn>(ent->m_vftable[63]);
            if (IsExecutablePtr(reinterpret_cast<const void*>(fn))) {
                return fn(ent);
            }
        }
        return ent->m_fMaxHealth; // CPhysical +0x1F0 (actual health field)
    }

    void SetEntityHealth(CPhysical* ent, float hp) {
        if (!ent || !IsReadablePtr(ent, sizeof(CPhysical))) return;
        if (ent->m_vftable && IsReadablePtr(ent->m_vftable, 62 * sizeof(void*))) {
            using SetHealthFn = void(__thiscall*)(CPhysical*, float, int32);
            auto fn = reinterpret_cast<SetHealthFn>(ent->m_vftable[61]);
            if (IsExecutablePtr(reinterpret_cast<const void*>(fn))) {
                fn(ent, hp, 0);
                return;
            }
        }
        ent->m_fMaxHealth = hp;
    }

    void RepairVehicleFull(CVehicle* veh) {
        if (!veh || !IsReadablePtr(veh, sizeof(CVehicle))) return;
        SetEntityHealth(veh, 1000.0f);
        if (veh->m_vftable && IsReadablePtr(veh->m_vftable, 102 * sizeof(void*))) {
            using FixVehicleFn = void(__thiscall*)(CVehicle*);
            auto fixFn = reinterpret_cast<FixVehicleFn>(veh->m_vftable[101]);
            if (IsExecutablePtr(reinterpret_cast<const void*>(fixFn))) {
                fixFn(veh);
            }
        }
    }

    void GetRttiClassName(const void* obj, char* outBuf, size_t outSz) {
        std::snprintf(outBuf, outSz, "Unknown");
        if (!IsReadablePtr(obj, sizeof(uintptr_t))) return;
        const uintptr_t vtbl = *reinterpret_cast<const uintptr_t*>(obj);
        if (!IsReadablePtr(reinterpret_cast<const void*>(vtbl - sizeof(uintptr_t)), sizeof(uintptr_t))) return;
        const uintptr_t col = *reinterpret_cast<const uintptr_t*>(vtbl - sizeof(uintptr_t));
        if (!IsReadablePtr(reinterpret_cast<const void*>(col), 16)) return;
        const uintptr_t td = *reinterpret_cast<const uintptr_t*>(col + 12);
        if (!IsReadablePtr(reinterpret_cast<const void*>(td + 8), 64)) return;
        const char* mangled = reinterpret_cast<const char*>(td + 8);
        if (mangled[0] == '.' && mangled[1] == '?' && mangled[2] == 'A') {
            const char* start = mangled + 4;
            const char* at = std::strstr(start, "@@");
            if (at && at > start) {
                const size_t len = std::min(static_cast<size_t>(at - start), outSz - 1);
                std::memcpy(outBuf, start, len);
                outBuf[len] = '\0';
            }
        }
    }

    bool CaseInsensitiveContains(const char* haystack, const char* needle) {
        if (!needle || !needle[0]) return true;
        if (!haystack) return false;
        for (const char* h = haystack; *h; ++h) {
            const char* p = h;
            const char* q = needle;
            while (*p && *q && std::tolower(static_cast<unsigned char>(*p)) == std::tolower(static_cast<unsigned char>(*q))) {
                ++p;
                ++q;
            }
            if (!*q) return true;
        }
        return false;
    }

    void TeleportPlayer(float x, float y, float z) {
        CVehicle* veh = CPlayerInfo::FindPlayerVehicle(nullptr);
        CPed* ped = CPlayerInfo::FindPlayerPed(nullptr);
        CPhysical* target = veh ? static_cast<CPhysical*>(veh) : static_cast<CPhysical*>(ped);
        if (!target) return;
        alignas(16) float pos4[4] = { x, y, z, 0.0f };
        target->SetPosition(pos4, false, 0);
        CVector zero{ 0.0f, 0.0f, 0.0f };
        target->SetMoveSpeed(&zero);
        Core::Log::Info("[DebugMenu] Teleported to (%.2f, %.2f, %.2f)", x, y, z);
    }

    std::mutex g_MainActionMutex;
    std::vector<std::function<void()>> g_MainActions;

    void QueueMainAction(std::function<void()> fn) {
        std::lock_guard<std::mutex> lock(g_MainActionMutex);
        g_MainActions.push_back(std::move(fn));
    }

    void TickDebugActions() {
        const int32 localIdx = CPlayerInfo::ms_nLocalPlayerIndex;
        CPlayerInfo* player = (localIdx >= 0 && localIdx < 32) ? CPlayerInfo::ms_apPlayers[localIdx] : nullptr;
        CPed* ped = CPlayerInfo::FindPlayerPed(nullptr);

        if (g_GodMode && ped && IsReadablePtr(ped, sizeof(CPed)) && !ped->m_bIsDead) {
            const float targetHp = (player && IsReadablePtr(player, sizeof(CPlayerInfo)) && player->m_nMaxHealth > 0)
                ? static_cast<float>(player->m_nMaxHealth)
                : 200.0f;
            if (GetEntityHealth(ped) < targetHp) {
                SetEntityHealth(ped, targetHp);
            }
        }
        if (g_FreezeWanted && player && IsReadablePtr(player, sizeof(CPlayerInfo))) {
            if (player->m_Wanted.GetWantedLevel() != g_FrozenWantedLevel) {
                player->m_Wanted.SetWantedLevel(g_FrozenWantedLevel);
            }
        }
        if (g_FreezeClock) {
            CClock::ms_nGameClockHours = g_FrozenHour;
            CClock::ms_nGameClockMinutes = g_FrozenMin;
        }
    }

    void DrawPoolBar(const char* name, const CPoolBase* pool) {
        if (!pool || !IsReadablePtr(pool, sizeof(CPoolBase)) || pool->m_nSize <= 0) {
            ImGui::TextDisabled("%-15s: <unavailable>", name);
            return;
        }
        const float frac = std::clamp(static_cast<float>(pool->m_nUsed) / static_cast<float>(pool->m_nSize), 0.0f, 1.0f);
        char overlay[64];
        std::snprintf(overlay, sizeof(overlay), "%d / %d (%.0f%%)", pool->m_nUsed, pool->m_nSize, frac * 100.0f);
        ImGui::Text("%-15s", name);
        ImGui::SameLine(130.0f);
        ImGui::ProgressBar(frac, ImVec2(-1.0f, 0.0f), overlay);
    }

    void DrawTaskChain(const char* slotLabel, void* taskPtr) {
        if (!taskPtr) return;
        char prefix[32];
        std::snprintf(prefix, sizeof(prefix), "%s:", slotLabel);
        void* cur = taskPtr;
        for (int depth = 0; depth < 8 && cur && IsReadablePtr(cur, 0x10); ++depth) {
            char clsName[96]{};
            GetRttiClassName(cur, clsName, sizeof(clsName));
            const bool isTask = (std::strncmp(clsName, "CTask", 5) == 0);
            int32 taskId = -1;
            const uintptr_t vtbl = *reinterpret_cast<const uintptr_t*>(cur);
            if (isTask && IsReadablePtr(reinterpret_cast<const void*>(vtbl), 4 * sizeof(uintptr_t))) {
                using GetTypeFn = int32(__thiscall*)(void*);
                auto fn = reinterpret_cast<GetTypeFn*>(vtbl)[3];
                if (IsExecutablePtr(reinterpret_cast<const void*>(fn))) {
                    taskId = fn(cur);
                }
            }
            if (depth == 0) {
                ImGui::TextColored(ImVec4(0.45f, 0.90f, 0.55f, 1.0f), "%-11s %s (id=%d) [0x%p]",
                    prefix, clsName, taskId, cur);
            } else {
                ImGui::Text("  %.*s-> %s (id=%d) [0x%p]",
                    depth * 2, "                ", clsName, taskId, cur);
            }
            if (!isTask) break;
            cur = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8*>(cur) + 0x08);
        }
    }

    void RenderPlayerVehicleWindow() {
        ImGui::SetNextWindowSize(ImVec2(430, 400), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowPos(ImVec2(16, 30), ImGuiCond_FirstUseEver);
        if (!ImGui::Begin("Player & Vehicle", &g_WinPlayerVeh)) {
            ImGui::End();
            return;
        }

        const int32 localIdx = CPlayerInfo::ms_nLocalPlayerIndex;
        CPlayerInfo* player = (localIdx >= 0 && localIdx < 32) ? CPlayerInfo::ms_apPlayers[localIdx] : nullptr;
        CPed* ped = CPlayerInfo::FindPlayerPed(nullptr);

        if (ImGui::CollapsingHeader("Local Ped", ImGuiTreeNodeFlags_DefaultOpen)) {
            if (ped && IsReadablePtr(ped, sizeof(CPed))) {
                const CVector& pos = ped->GetPosition();
                const float speedMs = std::sqrt(
                    ped->m_vecMoveSpeed.x * ped->m_vecMoveSpeed.x +
                    ped->m_vecMoveSpeed.y * ped->m_vecMoveSpeed.y +
                    ped->m_vecMoveSpeed.z * ped->m_vecMoveSpeed.z);
                const float headingDeg = ped->m_fCurrentHeading * (180.0f / 3.14159265f);
                ImGui::Text("Ptr: 0x%p | Model: %d | Dead: %s",
                    ped, ped->m_nModelIndex, ped->m_bIsDead ? "YES" : "NO");
                ImGui::Text("Pos: (%.2f, %.2f, %.2f) | Hdg: %.1f deg", pos.x, pos.y, pos.z, headingDeg);
                ImGui::Text("HP: %.1f | Speed: %.1f km/h | PedState: %d | MoveState: %d",
                    GetEntityHealth(ped), speedMs * 3.6f, ped->m_nPedState, ped->m_nMoveState);

                if (ImGui::Button("Heal (200 HP)")) {
                    QueueMainAction([] {
                        const int32 idx = CPlayerInfo::ms_nLocalPlayerIndex;
                        CPlayerInfo* pl = (idx >= 0 && idx < 32) ? CPlayerInfo::ms_apPlayers[idx] : nullptr;
                        CPed* p = CPlayerInfo::FindPlayerPed(nullptr);
                        if (!p || !IsReadablePtr(p, sizeof(CPed))) return;
                        const float maxHp = (pl && IsReadablePtr(pl, sizeof(CPlayerInfo)) && pl->m_nMaxHealth > 0)
                            ? static_cast<float>(pl->m_nMaxHealth)
                            : 200.0f;
                        SetEntityHealth(p, maxHp);
                    });
                }
                ImGui::SameLine();
                if (ImGui::Button("Full Armour")) {
                    QueueMainAction([] {
                        const int32 idx = CPlayerInfo::ms_nLocalPlayerIndex;
                        CPlayerInfo* pl = (idx >= 0 && idx < 32) ? CPlayerInfo::ms_apPlayers[idx] : nullptr;
                        CPed* p = CPlayerInfo::FindPlayerPed(nullptr);
                        if (!p || !IsReadablePtr(p, sizeof(CPed))) return;
                        const float maxArmour = (pl && IsReadablePtr(pl, sizeof(CPlayerInfo)) && pl->m_nMaxArmour > 0)
                            ? static_cast<float>(pl->m_nMaxArmour)
                            : 100.0f;
                        Core::Hook::CallMethod<void>(0x0089E640, p, maxArmour);
                    });
                }
                ImGui::SameLine();
                if (ImGui::Button("Health+Armour+Ammo")) {
                    QueueMainAction([] { CCheat::HealthArmourAmmoCheat(); });
                }
                ImGui::SameLine();
                if (ImGui::Button("Stop Velocity")) {
                    QueueMainAction([] {
                        CPed* p = CPlayerInfo::FindPlayerPed(nullptr);
                        if (!p || !IsReadablePtr(p, sizeof(CPed))) return;
                        CVector zero{ 0.0f, 0.0f, 0.0f };
                        p->SetMoveSpeed(&zero);
                    });
                }
                ImGui::Checkbox("God Mode (Lock 200 HP)", &g_GodMode);
            } else {
                ImGui::TextDisabled("Local CPed not active.");
            }
        }

        if (ImGui::CollapsingHeader("Wanted Level", ImGuiTreeNodeFlags_DefaultOpen)) {
            if (player && IsReadablePtr(player, sizeof(CPlayerInfo))) {
                const int32 wl = player->m_Wanted.GetWantedLevel();
                ImGui::Text("Current Wanted: %d*", wl);
                for (int32 lvl = 0; lvl <= 6; ++lvl) {
                    if (lvl > 0) ImGui::SameLine();
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "%d*", lvl);
                    if (ImGui::Button(buf)) {
                        g_FrozenWantedLevel = lvl;
                        QueueMainAction([lvl] {
                            const int32 idx = CPlayerInfo::ms_nLocalPlayerIndex;
                            CPlayerInfo* pl = (idx >= 0 && idx < 32) ? CPlayerInfo::ms_apPlayers[idx] : nullptr;
                            if (pl && IsReadablePtr(pl, sizeof(CPlayerInfo))) {
                                pl->m_Wanted.SetWantedLevel(lvl);
                            }
                        });
                    }
                }
                if (ImGui::Checkbox("Freeze Wanted Level", &g_FreezeWanted) && g_FreezeWanted) {
                    g_FrozenWantedLevel = wl;
                }
            } else {
                ImGui::TextDisabled("Local CPlayerInfo not active.");
            }
        }

        if (ImGui::CollapsingHeader("Current Vehicle", ImGuiTreeNodeFlags_DefaultOpen)) {
            CVehicle* veh = CPlayerInfo::FindPlayerVehicle(nullptr);
            if (!veh && ped && IsReadablePtr(ped, sizeof(CPed))) {
                veh = ped->m_pMyVehicle;
            }
            if (veh && IsReadablePtr(veh, sizeof(CVehicle))) {
                const float speedMs = std::sqrt(
                    veh->m_vecMoveSpeed.x * veh->m_vecMoveSpeed.x +
                    veh->m_vecMoveSpeed.y * veh->m_vecMoveSpeed.y +
                    veh->m_vecMoveSpeed.z * veh->m_vecMoveSpeed.z);
                ImGui::Text("Ptr: 0x%p | Model: %d | MaxPass: %u",
                    veh, veh->m_nModelIndex, static_cast<unsigned>(veh->m_nMaxPassengers));
                const float bodyHp = GetEntityHealth(veh);
                const float engineHp = *reinterpret_cast<const float*>(reinterpret_cast<const uint8*>(veh) + 0x10FC);
                ImGui::Text("Body HP: %.1f | Engine HP: %.1f | Speed: %.1f km/h | DoorLock: %d",
                    bodyHp, engineHp, speedMs * 3.6f, veh->m_nVehDoorLockState1320);

                if (ImGui::Button("Repair Vehicle")) {
                    QueueMainAction([] {
                        CVehicle* v = CPlayerInfo::FindPlayerVehicle(nullptr);
                        if (!v) {
                            CPed* p = CPlayerInfo::FindPlayerPed(nullptr);
                            if (p && IsReadablePtr(p, sizeof(CPed))) v = p->m_pMyVehicle;
                        }
                        RepairVehicleFull(v);
                    });
                }
                ImGui::SameLine();
                if (ImGui::Button("Flip Upright")) {
                    QueueMainAction([] {
                        CVehicle* v = CPlayerInfo::FindPlayerVehicle(nullptr);
                        if (!v) {
                            CPed* p = CPlayerInfo::FindPlayerPed(nullptr);
                            if (p && IsReadablePtr(p, sizeof(CPed))) v = p->m_pMyVehicle;
                        }
                        if (v && IsReadablePtr(v, sizeof(CVehicle)) && v->m_pMatrix && IsReadablePtr(v->m_pMatrix, sizeof(CMatrix))) {
                            v->m_pMatrix->right = { 1.0f, 0.0f, 0.0f };
                            v->m_pMatrix->up    = { 0.0f, 1.0f, 0.0f };
                            v->m_pMatrix->at    = { 0.0f, 0.0f, 1.0f };
                            alignas(16) float p4[4] = {
                                v->m_pMatrix->pos.x,
                                v->m_pMatrix->pos.y,
                                v->m_pMatrix->pos.z + 1.0f,
                                0.0f
                            };
                            v->SetPosition(p4, false, 0);
                            CVector zero{ 0.0f, 0.0f, 0.0f };
                            v->SetMoveSpeed(&zero);
                        }
                    });
                }
                ImGui::SameLine();
                if (ImGui::Button("Unlock Doors")) {
                    QueueMainAction([] {
                        CVehicle* v = CPlayerInfo::FindPlayerVehicle(nullptr);
                        if (!v) {
                            CPed* p = CPlayerInfo::FindPlayerPed(nullptr);
                            if (p && IsReadablePtr(p, sizeof(CPed))) v = p->m_pMyVehicle;
                        }
                        if (v && IsReadablePtr(v, sizeof(CVehicle))) {
                            v->m_nVehDoorLockState1320 = 0;
                        }
                    });
                }
            } else {
                ImGui::TextDisabled("Not inside / near a player vehicle.");
            }
        }

        if (ImGui::CollapsingHeader("World Cleanup")) {
            int32 activePickups = 0;
            CPickup* arr = CPickups::GetArray();
            for (int32 i = 0; i < CPickups::MAX_NUM_PICKUPS; ++i) {
                if (arr[i].m_nType != 0) ++activePickups;
            }
            ImGui::Text("CPickups: %d / %d active", activePickups, CPickups::MAX_NUM_PICKUPS);
            if (ImGui::Button("Remove Temp Pickups")) {
                QueueMainAction([] { CPickups::RemoveTemporaryPickups(); });
            }
            ImGui::SameLine();
            if (ImGui::Button("Clear Explosions")) {
                QueueMainAction([] { CExplosion::RemoveAllExplosions(); });
            }
        }

        ImGui::End();
    }

    void RenderTeleportWindow() {
        ImGui::SetNextWindowSize(ImVec2(390, 340), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowPos(ImVec2(455, 30), ImGuiCond_FirstUseEver);
        if (!ImGui::Begin("Teleport", &g_WinTeleport)) {
            ImGui::End();
            return;
        }

        CPed* ped = CPlayerInfo::FindPlayerPed(nullptr);
        if (ped && IsReadablePtr(ped, sizeof(CPed))) {
            const CVector& pos = ped->GetPosition();
            ImGui::Text("Current: (%.2f, %.2f, %.2f)", pos.x, pos.y, pos.z);
            ImGui::SameLine();
            if (ImGui::Button("Copy")) {
                g_TpPos[0] = pos.x;
                g_TpPos[1] = pos.y;
                g_TpPos[2] = pos.z;
            }
        }
        ImGui::InputFloat3("Target XYZ", g_TpPos, "%.2f");
        if (ImGui::Button("Teleport to Coords")) {
            const float tx = g_TpPos[0], ty = g_TpPos[1], tz = g_TpPos[2];
            QueueMainAction([tx, ty, tz] { TeleportPlayer(tx, ty, tz); });
        }

        ImGui::Separator();
        ImGui::Text("Liberty City Landmarks:");
        struct Landmark { const char* name; float x, y, z; };
        static constexpr Landmark kLandmarks[] = {
            { "Hove Beach (Safehouse)",    896.0f,  -505.0f, 15.5f },
            { "Star Junction (Algonquin)", -178.0f,   216.0f, 15.5f },
            { "Middle Park",               -194.0f,   760.0f, 19.0f },
            { "Francis Intl. Airport",     2245.0f,  465.0f, 10.5f },
            { "Schottler Hospital",        1212.0f,  183.0f, 34.0f },
            { "Happiness Island",         -590.0f, -1355.0f, 12.0f },
            { "Alderney State Prison",    -1110.0f, -490.0f, 10.0f },
            { "Bohan Safehouse",            598.0f, 1412.0f, 17.5f },
        };
        for (size_t i = 0; i < sizeof(kLandmarks) / sizeof(kLandmarks[0]); ++i) {
            if ((i % 2) == 1) ImGui::SameLine(200.0f);
            if (ImGui::Button(kLandmarks[i].name, ImVec2(180.0f, 0.0f))) {
                const float lx = kLandmarks[i].x, ly = kLandmarks[i].y, lz = kLandmarks[i].z;
                g_TpPos[0] = lx;
                g_TpPos[1] = ly;
                g_TpPos[2] = lz;
                QueueMainAction([lx, ly, lz] { TeleportPlayer(lx, ly, lz); });
            }
        }
        ImGui::End();
    }

    void RenderCheatsWindow() {
        ImGui::SetNextWindowSize(ImVec2(410, 340), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowPos(ImVec2(455, 380), ImGuiCond_FirstUseEver);
        if (!ImGui::Begin("Cheats (CCheat)", &g_WinCheats)) {
            ImGui::End();
            return;
        }

        ImGui::Text("Player & World:");
        if (ImGui::Button("Weapon Set 1")) QueueMainAction([] { CCheat::WeaponSet1Cheat(); });
        ImGui::SameLine();
        if (ImGui::Button("Weapon Set 2")) QueueMainAction([] { CCheat::WeaponSet2Cheat(); });
        ImGui::SameLine();
        if (ImGui::Button("Health+Armour")) QueueMainAction([] { CCheat::HealthArmourAmmoCheat(); });

        if (ImGui::Button("Wanted +")) QueueMainAction([] { CCheat::WantedLevelUpCheat(); });
        ImGui::SameLine();
        if (ImGui::Button("Wanted -")) QueueMainAction([] { CCheat::WantedLevelDownCheat(); });
        ImGui::SameLine();
        if (ImGui::Button("Cycle Weather")) QueueMainAction([] { CCheat::ChangeWeatherCheat(); });
        ImGui::SameLine();
        if (ImGui::Button("Slow-Mo")) QueueMainAction([] { CCheat::ToggleSlowMoCheat(); });

        ImGui::Separator();
        ImGui::Text("Spawn Vehicles (GTA IV):");
        if (ImGui::Button("Comet", ImVec2(92, 0)))       QueueMainAction([] { CCheat::SpawnCometCheat(); });
        ImGui::SameLine();
        if (ImGui::Button("Turismo", ImVec2(92, 0)))     QueueMainAction([] { CCheat::SpawnTurismoCheat(); });
        ImGui::SameLine();
        if (ImGui::Button("Super GT", ImVec2(92, 0)))    QueueMainAction([] { CCheat::SpawnSuperGtCheat(); });
        ImGui::SameLine();
        if (ImGui::Button("Cognoscenti", ImVec2(92, 0))) QueueMainAction([] { CCheat::SpawnCognoscentiCheat(); });

        if (ImGui::Button("FBI Buffalo", ImVec2(92, 0))) QueueMainAction([] { CCheat::SpawnFbiBuffaloCheat(); });
        ImGui::SameLine();
        if (ImGui::Button("NRG-900", ImVec2(92, 0)))     QueueMainAction([] { CCheat::SpawnNrg900Cheat(); });
        ImGui::SameLine();
        if (ImGui::Button("Sanchez", ImVec2(92, 0)))     QueueMainAction([] { CCheat::SpawnSanchezCheat(); });
        ImGui::SameLine();
        if (ImGui::Button("Annihilator", ImVec2(92, 0))) QueueMainAction([] { CCheat::SpawnAnnihilatorCheat(); });

        if (ImGui::Button("Jetmax", ImVec2(92, 0)))      QueueMainAction([] { CCheat::SpawnJetmaxCheat(); });

        ImGui::Separator();
        ImGui::Text("Spawn Vehicles (EFLC - Ep 1/2 only):");
        const bool isBaseEp = (CGame::ms_nCurrentEpisode == 0);
        ImGui::BeginDisabled(isBaseEp);
        if (ImGui::Button("Akuma", ImVec2(92, 0)))       QueueMainAction([] { CCheat::SpawnAkumaCheat(); });
        ImGui::SameLine();
        if (ImGui::Button("Vader", ImVec2(92, 0)))       QueueMainAction([] { CCheat::SpawnVaderCheat(); });
        ImGui::SameLine();
        if (ImGui::Button("Double T", ImVec2(92, 0)))    QueueMainAction([] { CCheat::SpawnDouble2Cheat(); });
        ImGui::SameLine();
        if (ImGui::Button("Hakuchou", ImVec2(92, 0)))    QueueMainAction([] { CCheat::SpawnHakuchou2Cheat(); });

        if (ImGui::Button("Hexer", ImVec2(92, 0)))       QueueMainAction([] { CCheat::SpawnHexerCheat(); });
        ImGui::SameLine();
        if (ImGui::Button("APC", ImVec2(92, 0)))         QueueMainAction([] { CCheat::SpawnApcCheat(); });
        ImGui::SameLine();
        if (ImGui::Button("Buzzard", ImVec2(92, 0)))     QueueMainAction([] { CCheat::SpawnBuzzardCheat(); });
        ImGui::SameLine();
        if (ImGui::Button("Bullet GT", ImVec2(92, 0)))   QueueMainAction([] { CCheat::SpawnBulletCheat(); });

        if (ImGui::Button("GangBurrito", ImVec2(92, 0))) QueueMainAction([] { CCheat::SpawnGangBurritoCheat(); });
        ImGui::SameLine();
        if (ImGui::Button("Slamvan", ImVec2(92, 0)))     QueueMainAction([] { CCheat::SpawnSlamvanCheat(); });
        ImGui::EndDisabled();

        ImGui::End();
    }

    void RenderWorldWindow() {
        ImGui::SetNextWindowSize(ImVec2(430, 360), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowPos(ImVec2(16, 440), ImGuiCond_FirstUseEver);
        if (!ImGui::Begin("World & Time", &g_WinWorld)) {
            ImGui::End();
            return;
        }

        int hour = CClock::ms_nGameClockHours;
        int min  = CClock::ms_nGameClockMinutes;
        ImGui::Text("CClock: %02d:%02d:%02d (Day %d)",
            hour, min, CClock::ms_nGameClockSeconds, CClock::CurrentDay);
        if (ImGui::SliderInt("Hour", &hour, 0, 23)) {
            g_FrozenHour = hour;
            QueueMainAction([hour, min] { CClock::SetGameClock(hour, min, 0, CClock::CurrentDay); });
        }
        if (ImGui::SliderInt("Minute", &min, 0, 59)) {
            g_FrozenMin = min;
            QueueMainAction([hour, min] { CClock::SetGameClock(hour, min, 0, CClock::CurrentDay); });
        }
        if (ImGui::Button("06:00")) { g_FrozenHour = 6;  g_FrozenMin = 0; QueueMainAction([] { CClock::SetGameClock(6, 0, 0, CClock::CurrentDay); }); }
        ImGui::SameLine();
        if (ImGui::Button("12:00")) { g_FrozenHour = 12; g_FrozenMin = 0; QueueMainAction([] { CClock::SetGameClock(12, 0, 0, CClock::CurrentDay); }); }
        ImGui::SameLine();
        if (ImGui::Button("18:00")) { g_FrozenHour = 18; g_FrozenMin = 0; QueueMainAction([] { CClock::SetGameClock(18, 0, 0, CClock::CurrentDay); }); }
        ImGui::SameLine();
        if (ImGui::Button("00:00")) { g_FrozenHour = 0;  g_FrozenMin = 0; QueueMainAction([] { CClock::SetGameClock(0, 0, 0, CClock::CurrentDay); }); }
        ImGui::SameLine();
        if (ImGui::Button("+1h")) {
            const int nh = (hour + 1) % 24;
            g_FrozenHour = nh;
            QueueMainAction([nh, min] { CClock::SetGameClock(nh, min, 0, CClock::CurrentDay); });
        }
        ImGui::SameLine();
        if (ImGui::Button("Next Day")) QueueMainAction([] { CClock::StepDay(true); });
        if (ImGui::Checkbox("Freeze Clock", &g_FreezeClock) && g_FreezeClock) {
            g_FrozenHour = CClock::ms_nGameClockHours;
            g_FrozenMin  = CClock::ms_nGameClockMinutes;
        }

        ImGui::Separator();
        static const char* kWeatherNames[] = {
            "0: ExtraSunny", "1: Sunny", "2: SunnyWindy", "3: Cloudy",
            "4: Rain", "5: Drizzle", "6: Foggy", "7: Lightning", "8: ExtraSunny2"
        };
        ImGui::Text("CWeather (Old=%d, New=%d, Forced=%d):",
            CWeather::OldWeatherType, CWeather::NewWeatherType, CWeather::ForcedWeatherType);
        for (int w = 0; w < 9; ++w) {
            if ((w % 3) != 0) ImGui::SameLine();
            if (ImGui::Button(kWeatherNames[w], ImVec2(128, 0))) {
                QueueMainAction([w] { CWeather::ForceWeatherNow(w); });
            }
        }
        if (ImGui::Button("Release Forced Weather")) {
            QueueMainAction([] { CWeather::ReleaseWeather(); });
        }
        ImGui::SliderFloat("Rain", &CWeather::Rain, 0.0f, 1.0f);
        ImGui::SliderFloat("WetRoads", &CWeather::WetRoads, 0.0f, 1.0f);
        ImGui::SliderFloat("Wind", &CWeather::Wind, 0.0f, 2.0f);
        ImGui::SliderFloat("Foggyness", &CWeather::Foggyness, 0.0f, 1.0f);

        ImGui::Separator();
        ImGui::SliderFloat("CTimer TimeScale", &CTimer::ms_fTimeScale, 0.05f, 2.0f, "%.2fx");
        ImGui::SameLine();
        if (ImGui::Button("1.0x")) CTimer::ms_fTimeScale = 1.0f;
        ImGui::Text("Zones: %d/%d | Ep: %d (Target %d) | Frame: %u",
            CTheZones::ms_nZonesRevealed, CTheZones::ms_nTotalNumberOfMapZones,
            CGame::ms_nCurrentEpisode, CGame::ms_nTargetEpisode, CTimer::m_FrameCounter);

        ImGui::End();
    }

    void RenderPoolsWindow() {
        ImGui::SetNextWindowSize(ImVec2(380, 310), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowPos(ImVec2(860, 30), ImGuiCond_FirstUseEver);
        bool* pOpen = g_MenuOpen ? &g_WinPools : nullptr;
        if (!ImGui::Begin("Pools Stats", pOpen)) {
            ImGui::End();
            return;
        }
        if (g_MenuOpen) {
            ImGui::Checkbox("Pin Overlay (Visible when menu closed)", &g_PinPools);
            ImGui::Separator();
        }
        DrawPoolBar("Peds",          CPools::ms_pPedPool);
        DrawPoolBar("Vehicles",      CPools::ms_pVehiclePool);
        DrawPoolBar("Objects",       CPools::ms_pObjectPool);
        DrawPoolBar("Buildings",     CPools::ms_pBuildingPool);
        DrawPoolBar("DummyObjects",  CPools::ms_pDummyObjectPool);
        DrawPoolBar("Tasks",         CPools::ms_pTaskPool);
        DrawPoolBar("Events",        CPools::ms_pEventPool);
        DrawPoolBar("InteriorInsts", CPools::ms_pInteriorInstPool);
        DrawPoolBar("PtrNodeSingle", CPools::ms_pPtrNodeSinglePool);
        DrawPoolBar("PtrNodeDouble", CPools::ms_pPtrNodeDoublePool);
        DrawPoolBar("QuadTreeNodes", CPools::ms_pQuadTreeNodePool);

        int32 activePickups = 0;
        CPickup* arr = CPickups::GetArray();
        for (int32 i = 0; i < CPickups::MAX_NUM_PICKUPS; ++i) {
            if (arr[i].m_nType != 0) ++activePickups;
        }
        const float pFrac = static_cast<float>(activePickups) / static_cast<float>(CPickups::MAX_NUM_PICKUPS);
        char pBuf[48];
        std::snprintf(pBuf, sizeof(pBuf), "%d / %d", activePickups, CPickups::MAX_NUM_PICKUPS);
        ImGui::Text("%-15s", "Pickups");
        ImGui::SameLine(130.0f);
        ImGui::ProgressBar(pFrac, ImVec2(-1.0f, 0.0f), pBuf);
        ImGui::End();
    }

    CPed* FindNearestNpc(CPed* localPed) {
        if (!CPools::ms_pPedPool || !IsReadablePtr(CPools::ms_pPedPool, sizeof(CPoolBase))) return nullptr;
        CVector origin{ 0.0f, 0.0f, 0.0f };
        if (localPed && IsReadablePtr(localPed, sizeof(CPed))) {
            origin = localPed->GetPosition();
        }
        CPed* best = nullptr;
        float bestDistSq = 1e12f;
        for (int32 i = 0; i < CPools::ms_pPedPool->m_nSize; ++i) {
            CPed* p = CPools::ms_pPedPool->GetAt(i);
            if (!p || p == localPed || !IsReadablePtr(p, sizeof(CPed))) continue;
            const CVector& pos = p->GetPosition();
            const float dx = pos.x - origin.x;
            const float dy = pos.y - origin.y;
            const float dz = pos.z - origin.z;
            const float d2 = dx * dx + dy * dy + dz * dz;
            if (d2 < bestDistSq) {
                bestDistSq = d2;
                best = p;
            }
        }
        return best;
    }

    void RenderPedInspectorWindow() {
        ImGui::SetNextWindowSize(ImVec2(480, 360), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowPos(ImVec2(860, 350), ImGuiCond_FirstUseEver);
        bool* pOpen = g_MenuOpen ? &g_WinPedInspector : nullptr;
        if (!ImGui::Begin("Ped & Tasks Inspector", pOpen)) {
            ImGui::End();
            return;
        }
        if (g_MenuOpen) {
            ImGui::RadioButton("Local Player", &g_InspectTarget, 0);
            ImGui::SameLine();
            ImGui::RadioButton("Nearest NPC", &g_InspectTarget, 1);
            ImGui::SameLine();
            ImGui::Checkbox("Pin Overlay", &g_PinPedInspector);
            ImGui::Separator();
        }

        CPed* localPed = CPlayerInfo::FindPlayerPed(nullptr);
        CPed* ped = (g_InspectTarget == 0) ? localPed : FindNearestNpc(localPed);
        if (!ped || !IsReadablePtr(ped, sizeof(CPed))) {
            ImGui::TextDisabled("Target ped not found.");
            ImGui::End();
            return;
        }

        const CVector& pos = ped->GetPosition();
        ImGui::Text("CPed: 0x%p | Model: %d | HP: %.1f | State: %d | Veh: 0x%p",
            ped, ped->m_nModelIndex, GetEntityHealth(ped), ped->m_nPedState, ped->m_pMyVehicle);
        ImGui::Text("Pos: (%.2f, %.2f, %.2f)", pos.x, pos.y, pos.z);
        ImGui::Separator();

        void* intel = ped->m_pPedIntelligence;
        if (!intel || !IsReadablePtr(intel, 0x90)) {
            ImGui::TextDisabled("CPedIntelligence not readable.");
            ImGui::End();
            return;
        }

        void* const* primary   = reinterpret_cast<void* const*>(static_cast<const uint8*>(intel) + 0x44);
        void* const* secondary = reinterpret_cast<void* const*>(static_cast<const uint8*>(intel) + 0x70);

        ImGui::BeginChild("TaskTreeScroll", ImVec2(0, 0), true);
        ImGui::TextUnformatted("--- Primary Tasks (5 slots) ---");
        bool anyPrimary = false;
        for (int i = 0; i < 5; ++i) {
            if (primary[i]) {
                char lbl[16];
                std::snprintf(lbl, sizeof(lbl), "Primary[%d]", i);
                DrawTaskChain(lbl, primary[i]);
                anyPrimary = true;
            }
        }
        if (!anyPrimary) ImGui::TextDisabled("  (none)");

        ImGui::Separator();
        ImGui::TextUnformatted("--- Secondary Tasks (3 slots) ---");
        bool anySecondary = false;
        for (int i = 0; i < 3; ++i) {
            if (secondary[i]) {
                char lbl[20];
                std::snprintf(lbl, sizeof(lbl), "Second[%d]", i);
                DrawTaskChain(lbl, secondary[i]);
                anySecondary = true;
            }
        }
        if (!anySecondary) ImGui::TextDisabled("  (none)");
        ImGui::EndChild();
        ImGui::End();
    }

    void RenderEventsLogWindow() {
        ImGui::SetNextWindowSize(ImVec2(540, 320), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowPos(ImVec2(220, 260), ImGuiCond_FirstUseEver);
        if (!ImGui::Begin("Test Events Log", &g_WinEventsLog)) {
            ImGui::End();
            return;
        }
        const auto events = Core::Log::GetRecentEvents();
        ImGui::InputText("Filter", g_LogFilter, sizeof(g_LogFilter));
        ImGui::SameLine();
        if (ImGui::Button("Clear")) g_LogFilter[0] = '\0';
        ImGui::SameLine();
        ImGui::Text("Total: %zu", events.size());
        ImGui::Separator();

        ImGui::BeginChild("EventScroll", ImVec2(0, 0), true);
        for (const auto& line : events) {
            if (!CaseInsensitiveContains(line.c_str(), g_LogFilter)) continue;
            if (std::strstr(line.c_str(), "[ERR")) {
                ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "%s", line.c_str());
            } else {
                ImGui::TextUnformatted(line.c_str());
            }
        }
        ImGui::EndChild();
        ImGui::End();
    }

    void RenderQuickCheckWindow() {
        ImGui::SetNextWindowSize(ImVec2(640, 360), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowPos(ImVec2(160, 120), ImGuiCond_FirstUseEver);
        if (!ImGui::Begin("QuickCheck Parity Tests", &g_WinQuickCheck)) {
            ImGui::End();
            return;
        }
        if (ImGui::Button("Capture Snapshot")) CaptureQuickCheckSnapshot();
        ImGui::SameLine();
        if (ImGui::Button("Reload DLL & Run")) RunQuickCheckNow(true);
        ImGui::SameLine();
        if (ImGui::Button("Re-Run")) RunQuickCheckNow(false);
        ImGui::SameLine();
        ImGui::Checkbox("Synthetic Upside-Down", &s_qcSnap.syntheticUpsideDown);
        ImGui::TextUnformatted(s_qcStatus);
        ImGui::InputText("Filter##QC", g_QcFilter, sizeof(g_QcFilter));
        ImGui::Separator();

        if (ImGui::BeginTable("QCTable", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY)) {
            ImGui::TableSetupColumn("Function", ImGuiTableColumnFlags_WidthFixed, 235.0f);
            ImGui::TableSetupColumn("Status", ImGuiTableColumnFlags_WidthFixed, 95.0f);
            ImGui::TableSetupColumn("Orig", ImGuiTableColumnFlags_WidthFixed, 75.0f);
            ImGui::TableSetupColumn("Detail / Diff / Clobber", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableHeadersRow();

            for (const auto& r : s_qcReports) {
                if (!CaseInsensitiveContains(r.name, g_QcFilter) && !CaseInsensitiveContains(r.detail, g_QcFilter)) {
                    continue;
                }
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(r.name);

                ImGui::TableNextColumn();
                if (r.crashed) {
                    ImGui::TextColored(ImVec4(1.0f, 0.25f, 0.25f, 1.0f), "CRASH");
                } else if (!r.passed) {
                    ImGui::TextColored(ImVec4(1.0f, 0.25f, 0.25f, 1.0f), "FAIL");
                } else if (r.clobberMask != 0) {
                    ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "CLOBBER");
                } else if (r.ulpOnly) {
                    ImGui::TextColored(ImVec4(0.4f, 0.9f, 1.0f, 1.0f), "PASS-ULP");
                } else {
                    ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.4f, 1.0f), "PASS");
                }

                ImGui::TableNextColumn();
                ImGui::Text("0x%X", r.origAddr);

                ImGui::TableNextColumn();
                ImGui::TextUnformatted(r.detail);
            }
            ImGui::EndTable();
        }
        ImGui::End();
    }

    void RenderHooksBisectWindow() {
        ImGui::SetNextWindowSize(ImVec2(560, 380), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowPos(ImVec2(200, 140), ImGuiCond_FirstUseEver);
        if (!ImGui::Begin("Hook Bisection", &g_WinHooks)) {
            ImGui::End();
            return;
        }
        const int total = Core::Bisect::Count();
        static int s_lo = 0;
        static int s_hi = -1;
        static std::vector<std::pair<int, int>> s_hist;
        if (s_hi < 0 && total > 0) s_hi = total - 1;

        int activeCount = 0;
        for (int i = 0; i < total; ++i) {
            if (Core::Bisect::Get(i).pEnabled && *Core::Bisect::Get(i).pEnabled) {
                ++activeCount;
            }
        }
        ImGui::Text("Registered: %d | Active: %d | Range: [%d .. %d]", total, activeCount, s_lo, s_hi);

        if (ImGui::Button("Enable All")) {
            Core::Bisect::EnableAll();
            s_lo = 0; s_hi = total > 0 ? total - 1 : 0;
            s_hist.clear();
        }
        ImGui::SameLine();
        if (ImGui::Button("Disable All")) {
            Core::Bisect::DisableAll();
            s_hist.clear();
        }
        ImGui::SameLine();
        if (ImGui::Button("Undo") && !s_hist.empty()) {
            auto prev = s_hist.back();
            s_hist.pop_back();
            s_lo = prev.first; s_hi = prev.second;
            Core::Bisect::SetRange(s_lo, s_hi, true);
        }

        if (total > 0 && s_lo < s_hi) {
            const int mid = s_lo + (s_hi - s_lo) / 2;
            if (ImGui::Button("Only First Half (C++ On)")) {
                s_hist.push_back({ s_lo, s_hi });
                s_hi = mid;
                Core::Bisect::SetRange(s_lo, s_hi, true);
            }
            ImGui::SameLine();
            if (ImGui::Button("Only Second Half (C++ On)")) {
                s_hist.push_back({ s_lo, s_hi });
                s_lo = mid + 1;
                Core::Bisect::SetRange(s_lo, s_hi, true);
            }
        } else if (total > 0 && s_lo == s_hi) {
            const auto& e = Core::Bisect::Get(s_lo);
            ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "ISOLATED: [%d] %s @ 0x%08X", s_lo, e.name, e.addr);
        }

        ImGui::InputText("Search Name / Addr", g_HookFilter, sizeof(g_HookFilter));
        ImGui::Separator();
        ImGui::BeginChild("BisectScroll", ImVec2(0, 0), true);
        for (int i = 0; i < total; ++i) {
            const auto& e = Core::Bisect::Get(i);
            char label[180];
            std::snprintf(label, sizeof(label), "[%d] %s (0x%08X)", i, e.name, e.addr);
            if (!CaseInsensitiveContains(label, g_HookFilter)) continue;
            bool on = e.pEnabled && (*e.pEnabled != 0);
            if (ImGui::Checkbox(label, &on) && e.pEnabled) {
                *e.pEnabled = on ? 1 : 0;
            }
        }
        ImGui::EndChild();
        ImGui::End();
    }

    void RenderDebugMenu() {
        // Slim gta-reversed style top main menu bar (always visible)
        if (ImGui::BeginMainMenuBar()) {
            ImGui::TextColored(ImVec4(0.35f, 0.90f, 0.48f, 1.0f), "gta4-reversed");
            ImGui::Separator();

            if (g_MenuOpen) {
                if (ImGui::BeginMenu("Tools")) {
                    ImGui::MenuItem("Player & Vehicle", nullptr, &g_WinPlayerVeh);
                    ImGui::MenuItem("Teleport",         nullptr, &g_WinTeleport);
                    ImGui::MenuItem("Cheats",           nullptr, &g_WinCheats);
                    ImGui::MenuItem("World & Time",     nullptr, &g_WinWorld);
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu("Settings")) {
                    ImGui::MenuItem("Hooks (Bisection)", nullptr, &g_WinHooks);
                    ImGui::MenuItem("QuickCheck",        nullptr, &g_WinQuickCheck);
                    ImGui::Separator();
                    if (ImGui::MenuItem("Close All Windows")) {
                        g_WinPlayerVeh = g_WinTeleport = g_WinCheats = g_WinWorld = false;
                        g_WinPools = g_WinPedInspector = g_WinEventsLog = false;
                        g_WinQuickCheck = g_WinHooks = false;
                    }
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu("Stats")) {
                    ImGui::MenuItem("Pools", nullptr, &g_WinPools);
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu("Extra")) {
                    ImGui::MenuItem("Ped & Tasks Inspector", nullptr, &g_WinPedInspector);
                    ImGui::MenuItem("Events Log",            nullptr, &g_WinEventsLog);
                    ImGui::EndMenu();
                }
            } else {
                ImGui::TextDisabled("Press F10 / INS for cursor & menus");
            }

            // Right-aligned live FPS [ms] + clock status (inspired by gta-reversed)
            const float winW = ImGui::GetWindowWidth();
            const float rightStart = std::max(380.0f, winW - 350.0f);
            ImGui::SameLine(rightStart);
            if (g_MenuOpen) {
                ImGui::TextColored(ImVec4(0.35f, 0.90f, 0.48f, 1.0f), "[F10 OPEN]");
            } else {
                ImGui::TextDisabled("[F10]");
            }
            ImGui::SameLine();
            ImGui::Text("|");
            ImGui::SameLine();

            const float fps = ImGui::GetIO().Framerate;
            const float ms  = (fps > 0.0f) ? (1000.0f / fps) : 0.0f;
            const float t   = std::clamp((fps - 18.0f) / 42.0f, 0.0f, 1.0f);
            ImGui::TextColored(ImVec4(1.0f - t, t, 0.0f, 1.0f), "%.1f FPS [%.2f ms]", fps, ms);
            ImGui::SameLine();
            ImGui::Text("| %02d:%02d | Ep %d",
                CClock::ms_nGameClockHours, CClock::ms_nGameClockMinutes, CGame::ms_nCurrentEpisode);

            ImGui::EndMainMenuBar();
        }

        if (!g_MenuOpen) {
            if (g_PinPools)        RenderPoolsWindow();
            if (g_PinPedInspector) RenderPedInspectorWindow();
            return;
        }

        if (g_WinPlayerVeh)    RenderPlayerVehicleWindow();
        if (g_WinTeleport)     RenderTeleportWindow();
        if (g_WinCheats)       RenderCheatsWindow();
        if (g_WinWorld)        RenderWorldWindow();
        if (g_WinPools)        RenderPoolsWindow();
        if (g_WinPedInspector) RenderPedInspectorWindow();
        if (g_WinEventsLog)    RenderEventsLogWindow();
        if (g_WinQuickCheck)   RenderQuickCheckWindow();
        if (g_WinHooks)        RenderHooksBisectWindow();
    }

    HRESULT __stdcall HookedEndScene(IDirect3DDevice9* device) {
        Core::Log::InfoOnce("debug_menu_endscene", "[TEST] HookedEndScene entered (device=0x%p)", device);
        if (device && g_Running) {
            TickZeroClickQuickCheck();
            if (!g_ImGuiReady) {
                InitImGui(device);
            }
            if (g_ImGuiReady) {
                ImGui_ImplDX9_NewFrame();
                ImGui_ImplWin32_NewFrame();
                if (g_MenuOpen && g_GameHwnd) {
                    ImGuiIO& io = ImGui::GetIO();
                    POINT pt{};
                    if (GetCursorPos(&pt) && ScreenToClient(g_GameHwnd, &pt)) {
                        io.AddMousePosEvent(static_cast<float>(pt.x), static_cast<float>(pt.y));
                    }
                    io.AddMouseButtonEvent(0, (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0);
                    io.AddMouseButtonEvent(1, (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0);
                }
                ImGui::NewFrame();
                ImGui::GetIO().MouseDrawCursor = g_MenuOpen;

                RenderDebugMenu();

                ImGui::EndFrame();
                ImGui::Render();
                ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
            }
        }
        return oEndScene(device);
    }

    HRESULT __stdcall HookedReset(IDirect3DDevice9* device, D3DPRESENT_PARAMETERS* params) {
        if (g_ImGuiReady) {
            ImGui_ImplDX9_InvalidateDeviceObjects();
        }
        const HRESULT hr = oReset(device, params);
        if (SUCCEEDED(hr) && g_ImGuiReady) {
            ImGui_ImplDX9_CreateDeviceObjects();
        }
        return hr;
    }

    DWORD WINAPI SetupThread(LPVOID) {
        HMODULE d3d9Mod = nullptr;
        while (g_Running) {
            d3d9Mod = GetModuleHandleA("d3d9.dll");
            if (d3d9Mod) break;
            Sleep(50);
        }
        if (!d3d9Mod || !g_Running) return 0;

        using Direct3DCreate9Fn = IDirect3D9* (WINAPI*)(UINT);
        auto d3dCreate9 = reinterpret_cast<Direct3DCreate9Fn>(GetProcAddress(d3d9Mod, "Direct3DCreate9"));
        if (!d3dCreate9) return 0;

        IDirect3D9* d3d = d3dCreate9(D3D_SDK_VERSION);
        if (!d3d) return 0;

        HWND tmpHwnd = CreateWindowExA(0, "STATIC", "gta4_rev_dummy", WS_OVERLAPPEDWINDOW,
            0, 0, 100, 100, nullptr, nullptr, GetModuleHandleA(nullptr), nullptr);
        if (!tmpHwnd) {
            d3d->Release();
            return 0;
        }

        D3DPRESENT_PARAMETERS pp{};
        pp.Windowed = TRUE;
        pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
        pp.BackBufferFormat = D3DFMT_UNKNOWN;
        pp.BackBufferCount = 1;
        pp.hDeviceWindow = tmpHwnd;

        IDirect3DDevice9* dummyDev = nullptr;
        const char* devType = "HAL";
        HRESULT hr = d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, tmpHwnd,
            D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_DISABLE_DRIVER_MANAGEMENT, &pp, &dummyDev);
        if (FAILED(hr) || !dummyDev) {
            devType = "NULLREF";
            hr = d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_NULLREF, tmpHwnd,
                D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &dummyDev);
        }

        if (SUCCEEDED(hr) && dummyDev) {
            void** vtable = *reinterpret_cast<void***>(dummyDev);
            void* resetAddr = vtable[16];
            void* endSceneAddr = vtable[42];
            dummyDev->Release();

            const bool okReset = InstallInlineHook(resetAddr, reinterpret_cast<void*>(&HookedReset),
                reinterpret_cast<void**>(&oReset), g_ResetHook, "Reset");
            const bool okEnd = InstallInlineHook(endSceneAddr, reinterpret_cast<void*>(&HookedEndScene),
                reinterpret_cast<void**>(&oEndScene), g_EndSceneHook, "EndScene");
            Core::Log::Info("[DebugMenu] D3D9 %s inline hooks: EndScene=%s, Reset=%s",
                devType, okEnd ? "OK" : "FAIL", okReset ? "OK" : "FAIL");
        } else {
            Core::Log::Error("[DebugMenu] Failed to create dummy D3D9 device (hr=0x%08X)", static_cast<uint32>(hr));
        }

        DestroyWindow(tmpHwnd);
        d3d->Release();

        // Hook Win32 cursor & DirectInput8 so opening the menu blocks all game input
        if (HMODULE user32 = GetModuleHandleA("user32.dll")) {
            void* pSetCursorPos = reinterpret_cast<void*>(GetProcAddress(user32, "SetCursorPos"));
            void* pClipCursor   = reinterpret_cast<void*>(GetProcAddress(user32, "ClipCursor"));
            const bool okScp = InstallInlineHook(pSetCursorPos, reinterpret_cast<void*>(&HookedSetCursorPos),
                reinterpret_cast<void**>(&oSetCursorPos), g_SetCursorPosHook, "SetCursorPos");
            const bool okClip = InstallInlineHook(pClipCursor, reinterpret_cast<void*>(&HookedClipCursor),
                reinterpret_cast<void**>(&oClipCursor), g_ClipCursorHook, "ClipCursor");
            Core::Log::Info("[DebugMenu] Cursor hooks: SetCursorPos=%s, ClipCursor=%s",
                okScp ? "OK" : "FAIL", okClip ? "OK" : "FAIL");
        }

        if (HMODULE di8Mod = GetModuleHandleA("dinput8.dll")) {
            using DirectInput8CreateFn = HRESULT(WINAPI*)(HINSTANCE, DWORD, REFIID, LPVOID*, LPUNKNOWN);
            auto pDi8Create = reinterpret_cast<DirectInput8CreateFn>(GetProcAddress(di8Mod, "DirectInput8Create"));
            static const GUID kIID_IDirectInput8A = { 0xBF798030, 0x483A, 0x4DA2, { 0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00 } };
            static const GUID kGUID_SysKeyboard  = { 0x6F1D2B61, 0xD5A0, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };
            IDirectInput8A* di8 = nullptr;
            if (pDi8Create && SUCCEEDED(pDi8Create(GetModuleHandleA(nullptr), DIRECTINPUT_VERSION, kIID_IDirectInput8A, reinterpret_cast<void**>(&di8), nullptr)) && di8) {
                IDirectInputDevice8A* diDev = nullptr;
                if (SUCCEEDED(di8->CreateDevice(kGUID_SysKeyboard, &diDev, nullptr)) && diDev) {
                    void** diVtable = *reinterpret_cast<void***>(diDev);
                    void* stateAddr = diVtable[9];
                    void* dataAddr  = diVtable[10];
                    diDev->Release();

                    const bool okState = InstallInlineHook(stateAddr, reinterpret_cast<void*>(&HookedGetDeviceState),
                        reinterpret_cast<void**>(&oGetDeviceState), g_DiStateHook, "DI8::GetDeviceState");
                    const bool okData = InstallInlineHook(dataAddr, reinterpret_cast<void*>(&HookedGetDeviceData),
                        reinterpret_cast<void**>(&oGetDeviceData), g_DiDataHook, "DI8::GetDeviceData");
                    Core::Log::Info("[DebugMenu] DirectInput8 hooks: GetDeviceState=%s, GetDeviceData=%s",
                        okState ? "OK" : "FAIL", okData ? "OK" : "FAIL");
                }
                di8->Release();
            }
        }
        return 0;
    }
} // namespace

void Init() {
    g_Running = true;
    CCheat::SetMainTickCallback(&ProcessMainThread);
    g_HookThread = CreateThread(nullptr, 0, &SetupThread, nullptr, 0, nullptr);
}

void ProcessMainThread() {
    if (!g_Running) return;
    std::vector<std::function<void()>> pending;
    {
        std::lock_guard<std::mutex> lock(g_MainActionMutex);
        pending.swap(g_MainActions);
    }
    for (auto& fn : pending) {
        if (fn) fn();
    }
    TickDebugActions();
}

void Shutdown() {
    CCheat::SetMainTickCallback(nullptr);
    g_Running = false;
    {
        std::lock_guard<std::mutex> lock(g_MainActionMutex);
        g_MainActions.clear();
    }
    if (g_HookThread) {
        WaitForSingleObject(g_HookThread, 1000);
        CloseHandle(g_HookThread);
        g_HookThread = nullptr;
    }
    RemoveInlineHook(g_ClipCursorHook);
    RemoveInlineHook(g_SetCursorPosHook);
    RemoveInlineHook(g_DiDataHook);
    RemoveInlineHook(g_DiStateHook);
    RemoveInlineHook(g_ResetHook);
    RemoveInlineHook(g_EndSceneHook);
    if (g_GameHwnd && g_OrigWndProc) {
        SetWindowLongPtrA(g_GameHwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(g_OrigWndProc));
        g_OrigWndProc = nullptr;
    }
    if (g_ImGuiReady) {
        ImGui_ImplDX9_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        g_ImGuiReady = false;
    }
}

} // namespace Tools::DebugMenu
