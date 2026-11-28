#include "Game/Game.h"

#include "Core/Hook.h"
#include "Core/Log.h"

#include <Windows.h>
#include <mmsystem.h>
#include <intrin.h>
#include <cstring>

namespace {

template <typename T>
T& Ref(uintptr_t addr) {
    return *reinterpret_cast<T*>(Core::Rebase(addr));
}

template <typename Ret, typename... Args>
Ret CallVTable(void* obj, size_t slotIndex, Args... args) {
    auto** vtable = *reinterpret_cast<void***>(obj);
    using Fn = Ret(__thiscall*)(void*, Args...);
    return reinterpret_cast<Fn>(vtable[slotIndex])(obj, args...);
}

void* GetTlsAllocator() {
    auto** tlsArray = reinterpret_cast<void**>(static_cast<uintptr_t>(__readfsdword(0x2C)));
    auto* tlsSlot0 = static_cast<uint8_t*>(tlsArray[0]);
    return *reinterpret_cast<void**>(tlsSlot0 + 8);
}

void CallWithEaxVoid(uintptr_t addr, void* eaxVal) {
    const uintptr_t target = Core::Rebase(addr);
    __asm {
        mov eax, eaxVal
        call target
    }
}

uint32_t CallWithEsiRet(uintptr_t addr, void* esiVal) {
    const uintptr_t target = Core::Rebase(addr);
    uint32_t result = 0;
    __asm {
        push esi
        mov esi, esiVal
        call target
        pop esi
        mov result, eax
    }
    return result;
}

__declspec(naked) bool SwitchEpisodeThunk() {
    __asm {
        movzx ecx, byte ptr [esp + 12]
        push ecx
        movzx ecx, byte ptr [esp + 12]
        push ecx
        movzx ecx, byte ptr [esp + 12]
        push ecx
        push eax
        call CGame::SwitchEpisode
        add esp, 16
        ret
    }
}

__declspec(naked) void* FreeStruct10Thunk() {
    __asm {
        push esi
        call CGameAux::FreeStruct10
        add esp, 4
        ret
    }
}

__declspec(naked) uint32_t FreeEpisodeManagerArraysThunk() {
    __asm {
        push esi
        call CGameAux::FreeEpisodeManagerArrays
        add esp, 4
        ret
    }
}

void TriggerFadeTransition(int a1, int duration, int fadeIn, int a4, uint32_t* color, float a6, float a7, int a8, int a9) {
    auto* viewport = Ref<uint8_t*>(0x010F47F4);
    Core::Hook::CallMethod<int>(
        0x00974290,
        viewport + 0x424,
        a1,
        duration,
        fadeIn,
        a4,
        color,
        a6,
        a7,
        a8,
        a9);
}

void EnsureFadeSystemInitialized() {
    uint32_t& initGuard = Ref<uint32_t>(0x01A4FBC4);
    if ((initGuard & 1u) == 0u) {
        initGuard |= 1u;
        Core::Hook::Call<void>(0x006242D0);
        Core::Hook::Call<void>(0x00D0CA92, reinterpret_cast<void*>(Core::Rebase(0x00D49250)));
    }
    Core::Hook::CallMethod<void>(0x00626BF0, reinterpret_cast<void*>(Core::Rebase(0x019AF3A8)));
}

void ResetActiveJoystickIfNeeded() {
    const int joyIdx = Ref<int>(0x00F10A08);
    if (joyIdx != -1) {
        auto* joy = reinterpret_cast<uint8_t*>(Core::Rebase(0x0110A590)) + 0xBC * joyIdx;
        if (joy != nullptr) {
            Core::Hook::CallMethod<void>(0x00897220, joy, 1);
        }
    }
}

} // namespace

int __cdecl CGame::InitCore() {
    Core::Hook::CallMethod<void>(0x00814320, Ref<void*>(0x019AB8F0));
    Core::Hook::Call<void>(0x007C3A30);
    Core::Hook::Call<void>(0x007964E0);
    Core::Hook::Call<void>(0x007DB930);
    Core::Hook::Call<void>(0x008FF050);
    Core::Hook::Call<void>(0x00966E00);
    Core::Hook::Call<void>(0x008ACC90);
    Core::Hook::Call<void>(0x0088C490);
    Core::Hook::Call<void>(0x0094E0B0);
    Core::Hook::Call<void>(0x009718F0);
    Core::Hook::Call<void>(0x008ADA50, "common:/data/gta.dat");
    Core::Hook::Call<void>(0x008ACB10);
    Core::Hook::Call<void>(0x00971FC0);
    Core::Hook::Call<void>(0x00972040);
    Core::Hook::Call<void>(0x00985A80);
    Core::Hook::Call<void>(0x008250E0);
    Core::Hook::Call<void>(0x00932EC0);
    Core::Hook::Call<void>(0x009755D0);
    Core::Hook::Call<void>(0x00983700);
    Core::Hook::Call<void>(0x0088F6F0);
    Core::Hook::Call<void>(0x00975F60);
    Core::Hook::Call<void>(0x008FCC50);
    Core::Hook::CallMethod<void>(0x008D9B90, reinterpret_cast<void*>(Core::Rebase(0x013501E8)));
    Core::Hook::Call<void>(0x008DE510);
    Core::Hook::Call<void>(0x00972F40);
    return Core::Hook::Call<int>(0x008300B0);
}

int __cdecl CGame::ShutdownCore() {
    Ref<uint32_t>(0x018A8240) = 0;
    Ref<uint32_t>(0x018A8244) = 0;
    Core::Hook::Call<void>(0x008DE520);
    Core::Hook::Call<void>(0x008AD090);
    Core::Hook::Call<void>(0x0080BAB0);
    Core::Hook::Call<void>(0x007DBA00);
    Core::Hook::Call<void>(0x00832A60);
    Core::Hook::Call<void>(0x00824D60);
    Core::Hook::Call<void>(0x00902DA0);
    Core::Hook::Call<void>(0x00794360);
    Core::Hook::Call<void>(0x00984040);
    Core::Hook::Call<void>(0x0088F700);
    return Core::Hook::Call<int>(0x0082C080);
}

int __cdecl CGame::ShutdownRenderWare() {
    void* epMgr = Ref<void*>(0x019AB8F0);
    if (epMgr != nullptr) {
        Core::Hook::CallMethod<void>(0x00814EF0, epMgr);
    }
    return Core::Hook::CallMethod<int>(0x008015C0, reinterpret_cast<void*>(Core::Rebase(0x018A8D78)), 0);
}

bool __cdecl CGame::SwitchEpisode(int episodeId, uint8_t isSaveLoad, uint8_t skipShutdown, uint8_t forceReload) {
    bool success = true;
    void* viewport = Ref<void*>(0x010F47F4);
    if (viewport != nullptr) {
        CallVTable<void>(viewport, 2);
        CallVTable<void>(viewport, 1);
    }

    if (skipShutdown == 0) {
        Core::Hook::Call<void>(0x00420360);
    }

    Core::Hook::Call<void>(0x0087FE70);

    if (Core::Hook::CallMethod<uint8_t>(0x00814810, Ref<void*>(0x019AB8F0), episodeId) == 0) {
        episodeId = 0;
        success = false;
        isSaveLoad = 0;
        if (Ref<uint8_t>(0x00F1D128) != 0) {
            Core::Hook::Call<void>(0x0084F620, "FE_NODLC3", 0, -1);
            Core::Hook::Call<void>(0x0082D840, 1);
        } else {
            Core::Hook::Call<void>(0x0084F620, "FE_NODLC2", 0, -1);
            Core::Hook::Call<void>(0x0082F390);
        }
        if (Ref<uint8_t>(0x018A823A) != 0) {
            Core::Hook::Call<void>(0x00424030);
        }
    }

    Ref<int>(0x010F8078) = episodeId;

    bool shouldInitCore = (skipShutdown != 0);
    if (Ref<int>(0x010F8044) != episodeId || forceReload != 0) {
        if (skipShutdown == 0) {
            ShutdownCore();
        }
        Core::Hook::CallMethod<void>(0x008147A0, Ref<void*>(0x019AB8F0), Ref<int>(0x010F8044), 0);
        Core::Hook::CallMethod<void>(0x008147A0, Ref<void*>(0x019AB8F0), episodeId, 1);
        Core::Hook::CallMethod<void>(0x008143F0, Ref<void*>(0x019AB8F0));

        bool mountFailed = false;
        if (episodeId > 0) {
            if (Core::Hook::CallMethod<uint8_t>(0x00814880, Ref<void*>(0x019AB8F0), episodeId) == 0) {
                episodeId = 0;
                Ref<int>(0x010F8078) = 0;
                success = false;
                isSaveLoad = 0;
                mountFailed = true;
                if (Ref<uint8_t>(0x00F1D128) != 0) {
                    Core::Hook::Call<void>(0x0084F620, "FE_NODLC3", 0, -1);
                    Core::Hook::Call<void>(0x0082D840, 1);
                } else {
                    Core::Hook::Call<void>(0x0084F620, "FE_NODLC2", 0, -1);
                }
            }
        }

        if (!mountFailed && episodeId != 0) {
            Core::Hook::Call<void>(0x00423FA0, 0);
        }

        EnsureFadeSystemInitialized();

        if (Ref<uint8_t>(0x018A823A) == 0) {
            Core::Hook::Call<void>(0x00423CE0, static_cast<int>(skipShutdown), episodeId != 0 ? 1 : 0, 0);
        }
        if (isSaveLoad == 0) {
            Core::Hook::Call<void>(0x0082F390);
        }
        shouldInitCore = true;
    } else {
        Core::Hook::Call<void>(0x00832AA0, 0, 0x20000000);
        EnsureFadeSystemInitialized();
    }

    if (shouldInitCore) {
        InitCore();
        if (Ref<uint8_t>(0x018A8239) != 0) {
            Ref<uint8_t>(0x018A8239) = 0;
        }
    }

    if (Ref<uint8_t>(0x011DE801) != 0) {
        Core::Hook::Call<void>(0x0084F570);
    }

    void* movieObj = Ref<void*>(0x018A8DD8);
    if (movieObj != nullptr) {
        CallWithEaxVoid(0x0042EC40, movieObj);
    }

    Core::Hook::Call<void>(0x0041FE80, static_cast<int>(isSaveLoad));
    Core::Hook::Call<void>(0x00423FA0, 0);
    Core::Hook::Call<void>(0x00CFAEE0);
    return success;
}

int __cdecl CGame::ProcessInitialLoadScreen() {
    DWORD nextWatchdogTime = 0;
    const uint8_t savedFlag = Core::Hook::Call<uint8_t>(0x0082DBE0);
    Core::Hook::Call<void>(0x007C3A30);
    Sleep(20u);
    Core::Hook::CallMethod<void>(0x00815380, Ref<void*>(0x019AB8F0));
    Core::Hook::Call<void>(0x008D5CB0);
    Core::Hook::Call<void>(0x00437A30);

    const int expectedVal = Ref<int>(0x010C7A68);
    if (Core::Hook::Call<int>(0x007882A0) != expectedVal) {
        Core::Hook::CallMethod<void>(0x007B5CC0, reinterpret_cast<void*>(Core::Rebase(0x010F4CE8)));
    }

    int done = 0;
    Core::Hook::Call<void>(0x007870A0, 14);
    uint8_t aborted = 0;

    while (aborted == 0) {
        if (nextWatchdogTime < timeGetTime()) {
            auto* watchdog = Ref<DWORD*>(0x0172427C);
            if (watchdog != nullptr) {
                if (*watchdog > 0u) {
                    if (*watchdog < timeGetTime()) {
                        TerminateProcess(GetCurrentProcess(), 0x8000FFFFu);
                    }
                    watchdog = Ref<DWORD*>(0x0172427C);
                }
                if (watchdog != nullptr) {
                    CallWithEaxVoid(0x00402950, watchdog);
                }
            }
            nextWatchdogTime = timeGetTime() + 250u;
        }

        Ref<uint8_t>(0x00F1D129) = 0;
        Sleep(1u);
        Core::Hook::CallMethod<void>(0x00815380, Ref<void*>(0x019AB8F0));
        ProcessLoadingTick();
        Core::Hook::Call<void>(0x0079A8A0);

        const int menuState = Ref<int>(0x010C7F80);
        if (menuState == 6 || menuState == 5) {
            done = 1;
        }

        aborted = Core::Hook::Call<uint8_t>(0x00796610);
        if (done == 1) {
            break;
        }
    }

    Ref<uint8_t>(0x00F1D129) = savedFlag;
    Ref<uint8_t>(0x018A825D) = 0;
    Ref<uint8_t>(0x018A825C) = 1;
    Core::Hook::CallMethod<void>(0x007BC2C0, reinterpret_cast<void*>(Core::Rebase(0x010F8B00)), 0);
    Core::Hook::CallMethod<void>(0x007B57B0, reinterpret_cast<void*>(Core::Rebase(0x010F4CE8)), 0);
    Core::Hook::Call<void>(0x007FAD40);
    Core::Hook::Call<void>(0x00424030);
    Ref<uint8_t>(0x018A81AE) = 0;

    if (Ref<int>(0x00F0C018) != 52 && aborted == 0) {
        ShutdownViewport();
    }

    Core::Hook::Call<void>(0x00437AC0);
    Ref<uint8_t>(0x010C79E4) = 0;
    Ref<uint8_t>(0x010C74E1) = 0;
    return (aborted == 0 && Ref<int>(0x00F0C018) != 52) ? 1 : 0;
}

int __cdecl CGame::ProcessStartupFlow() {
    Core::Hook::Call<void>(0x0082F060);
    int state = 0;

    do {
        Sleep(1u);
        ProcessLoadingTick();

        switch (state) {
        case 0: {
            const int r = Core::Hook::Call<int>(0x0082F1B0);
            if (r == 1) {
                Ref<uint32_t>(0x011DC174) = 0;
                state = 1;
            } else if (r == 2) {
                state = 4;
            }
            break;
        }
        case 1: {
            const uint32_t r = static_cast<uint32_t>(Core::Hook::Call<int>(0x0082DA30) - 1);
            if (r <= 1u) {
                state = 2;
            }
            break;
        }
        case 2: {
            const int r = Core::Hook::Call<int>(0x0082DB30);
            if (r == 1) {
                state = 4;
            } else if (r == 2) {
                state = 8;
            }
            break;
        }
        case 3:
            state = 4;
            break;
        case 4: {
            const int r = Core::Hook::Call<int>(0x00830ED0);
            if (r == 1) {
                state = 7;
            } else if (r == 2) {
                state = 5;
            }
            break;
        }
        case 5:
            Core::Hook::Call<void>(0x0082E130, Ref<int>(0x00F1D114));
            state = 6;
            [[fallthrough]];
        case 6: {
            const int r = Core::Hook::Call<int>(0x008317A0);
            if (r == 0) {
                state = 9;
            } else if (r == 2) {
                state = 7;
            }
            break;
        }
        default:
            break;
        }
    } while (state <= 6);

    Ref<uint8_t>(0x018A825D) = 0;
    Ref<uint8_t>(0x018A825C) = 1;
    Core::Hook::CallMethod<void>(0x007BC2C0, reinterpret_cast<void*>(Core::Rebase(0x010F8B00)), 0);
    Core::Hook::CallMethod<void>(0x007B57B0, reinterpret_cast<void*>(Core::Rebase(0x010F4CE8)), 0);
    Core::Hook::Call<void>(0x007FAD40);
    ShutdownViewport();
    Ref<uint8_t>(0x018A825C) = 0;

    if (state == 8 && Ref<int>(0x018A8354) == 2) {
        Core::Hook::Call<void>(0x007B7990);
        const int ep = Core::Hook::Call<int>(0x00467510);
        Ref<int>(0x010F8048) = ep;
        auto* epMgr = Ref<uint8_t*>(0x019AB8F0);
        Core::Hook::CallMethod<void>(0x00814300, epMgr);
        if (epMgr[0x169] != 0 && ep > 0) {
            Ref<int>(0x010F805C) = ep;
        }
        ReloadEpisode(1);
        Core::Hook::Call<void>(0x0082DC00);
        return Core::Hook::Call<int>(0x007A4700);
    }

    if (state == 8 || state == 7) {
        if (Ref<uint8_t>(0x018A81AE) != 0) {
            Core::Hook::Call<void>(0x00424030);
            Ref<uint8_t>(0x018A81AE) = 0;
            if (Ref<int>(0x010F8078) == 0) {
                Core::Hook::CallMethod<void>(0x007B9980, reinterpret_cast<void*>(Core::Rebase(0x010F85B0)));
            }
        }
        const int ep = (Ref<uint8_t>(0x011DC19A) != 0) ? Ref<int>(0x00F1D124) : Ref<int>(0x011DC1A4);
        SwitchEpisode(ep, 0, 1, 0);
        TriggerFadeTransition(0, 100000, 0, 0, nullptr, 0.0f, 1.0f, 1, 0);
        Core::Hook::Call<void>(0x0082DC00);
        return Core::Hook::Call<int>(0x007A4700);
    }

    const int ep = (Ref<uint8_t>(0x011DC19A) != 0) ? Ref<int>(0x00F1D124) : Ref<int>(0x011DC1A4);
    const bool ok = SwitchEpisode(ep, 1, 1, 0);
    Core::Hook::Call<void>(0x00466E10);

    if (ok) {
        if (Core::Hook::Call<int>(0x008308D0) != 2) {
            Core::Hook::Call<void>(0x004202A0);
            Core::Hook::Call<void>(0x00830940, 1);
            uint32_t fadeColor = 0xFF000000u;
            TriggerFadeTransition(0, 80, 1, 0, &fadeColor, Ref<float>(0x00E75FE0), 1.0f, 0, 0);
            if (Ref<uint8_t>(0x011DE801) != 0) {
                Core::Hook::Call<void>(0x0084F570);
            }
            Core::Hook::Call<void>(0x0082DC00);
            return Core::Hook::Call<int>(0x007A4700);
        }

        Core::Hook::Call<void>(0x0082D840, 1);
        auto* epMgr = Ref<uint8_t*>(0x019AB8F0);
        Core::Hook::CallMethod<void>(0x00814300, epMgr);
        if (epMgr[0x169] != 0) {
            SwitchEpisode(Ref<int>(0x010F8078), 0, 0, 1);
        } else {
            SwitchEpisode(0, 0, 0, 1);
        }
    } else {
        Core::Hook::Call<void>(0x0082C4D0);
        Core::Hook::Call<void>(0x0082D840, 1);
    }

    TriggerFadeTransition(0, 100000, 0, 0, nullptr, 0.0f, 1.0f, 1, 0);
    Core::Hook::Call<void>(0x0082DC00);
    return Core::Hook::Call<int>(0x007A4700);
}

uint32_t __cdecl CGame::ProcessLoadingTick() {
    MSG msg{};
    msg.message = 0;
    PeekMessageA(&msg, nullptr, 0, 0, PM_NOREMOVE);

    if (msg.message == WM_QUIT || msg.message == WM_CLOSE) {
        void* watchdog = Ref<void*>(0x0172427C);
        if (watchdog == nullptr) {
            return msg.message;
        }
        const uint32_t res = CallWithEsiRet(0x00402A00, watchdog);
        if (Ref<void*>(0x0172427C) != nullptr) {
            Ref<uint32_t>(0x018A865C) = 0;
            Core::Hook::Call<void>(0x0041FBA0);
            Core::Hook::Call<void>(0x007970E0);
            Core::Hook::Call<void>(0x00CFAEE0);
            Core::Hook::Call<void>(0x00D0CD2C, 0);
        }
        return res;
    }

    Core::Hook::Call<void>(0x007965A0);

    bool runEpisodeTick = true;
    int ep = Ref<int>(0x010F8078);
    if (ep >= 1) {
        if (Core::Hook::CallMethod<uint8_t>(0x00814810, Ref<void*>(0x019AB8F0), ep) == 0) {
            runEpisodeTick = false;
        } else {
            ep = Ref<int>(0x010F8078);
        }
    }

    if (runEpisodeTick) {
        if (ep > 0 && Core::Hook::CallMethod<uint8_t>(0x00814880, Ref<void*>(0x019AB8F0), ep) == 0) {
            Core::Hook::CallMethod<void>(0x008147A0, Ref<void*>(0x019AB8F0), ep, 1);
            Core::Hook::CallMethod<void>(0x008143F0, Ref<void*>(0x019AB8F0));
        }
        Core::Hook::Call<void>(0x0040F040);
    }

    Core::Hook::CallMethod<void>(0x00832680, Ref<void*>(0x011DC41C), 0);

    if (Ref<uint8_t>(0x018A81AE) == 0 && Ref<uint8_t>(0x010C7F6F) != 0) {
        Core::Hook::CallMethod<void>(0x007BD980, reinterpret_cast<void*>(Core::Rebase(0x010F8B00)));
        Core::Hook::CallMethod<void>(0x007BC2C0, reinterpret_cast<void*>(Core::Rebase(0x010F8B00)), 1);
        Core::Hook::CallMethod<void>(0x007B4470, reinterpret_cast<void*>(Core::Rebase(0x010F47E0)));
        Ref<uint8_t*>(0x010F47F0)[0x558] &= static_cast<uint8_t>(~1u);
        Ref<uint8_t*>(0x010F47F8)[0x558] &= static_cast<uint8_t>(~1u);
        Ref<uint8_t>(0x018A81AE) = 1;
    }

    Core::Hook::Call<void>(0x00466E10);

    if (Ref<uint8_t>(0x018A81AE) != 0) {
        Core::Hook::CallMethod<void>(0x007B4700, reinterpret_cast<void*>(Core::Rebase(0x010F47E0)));
    }

    Core::Hook::CallMethod<void>(0x007B3BE0, reinterpret_cast<void*>(Core::Rebase(0x010F47E0)));
    Ref<uint8_t>(0x011A3789) = 0;
    Core::Hook::Call<void>(0x007965F0);
    Core::Hook::Call<void>(0x00796690);
    Core::Hook::CallMethod<void>(0x007B4030, reinterpret_cast<void*>(Core::Rebase(0x010F47E0)));
    Core::Hook::CallMethod<void>(0x007BC290, reinterpret_cast<void*>(Core::Rebase(0x010F8B00)));
    Core::Hook::Call<void>(0x00796B20);
    return Core::Hook::CallMethod<uint32_t>(0x007BC110, reinterpret_cast<void*>(Core::Rebase(0x010F8B00)));
}

void* __cdecl CGame::ShutdownViewport() {
    auto* movieObj = Ref<uint8_t*>(0x018A8DD8);
    if (movieObj != nullptr) {
        auto** innerPtr = reinterpret_cast<void**>(movieObj + 4);
        CallVTable<void>(*innerPtr, 2, 1);
        auto* subObj = *reinterpret_cast<uint8_t**>(movieObj + 0x28);
        if (subObj != nullptr) {
            CallVTable<void>(*innerPtr, 4, *reinterpret_cast<uint32_t*>(subObj + 0x10));
        }
        movieObj[0x34] = 1;
    }

    Core::Hook::CallMethod<void>(0x007B3850, reinterpret_cast<void*>(Core::Rebase(0x010F47E0)));
    Core::Hook::Call<void>(0x0040ACE0);
    Core::Hook::CallMethod<void>(0x00833460, reinterpret_cast<void*>(Core::Rebase(0x011DC4B0)), 0, 0, 1);

    auto* viewport = Ref<uint8_t*>(0x010F47F4);
    if (viewport != nullptr) {
        viewport[0x560] = 1;
    }
    return viewport;
}

uint8_t __cdecl CGame::LoadRequestedEpisode() {
    ResetActiveJoystickIfNeeded();

    if (Ref<uint32_t>(0x017E4928) == 0) {
        return SwitchEpisode(Ref<int>(0x010F805C), 0, 0, 0) ? 1u : 0u;
    }

    const int requestedEp = Ref<int>(0x010F805C);
    SwitchEpisode(requestedEp, 1, 0, 0);

    if (Core::Hook::Call<uint8_t>(0x004633F0) != 0) {
        Core::Hook::Call<void>(0x004202A0);
        Core::Hook::Call<void>(0x00830940, 0);
        return Core::Hook::CallMethod<uint8_t>(0x008334B0, reinterpret_cast<void*>(Core::Rebase(0x011DC4B0)), 200, 0, 0);
    }

    if (requestedEp == Ref<int>(0x010F805C)) {
        return SwitchEpisode(requestedEp, 0, 0, 0) ? 1u : 0u;
    }

    auto* epMgr = Ref<uint8_t*>(0x019AB8F0);
    Core::Hook::CallMethod<void>(0x00814300, epMgr);
    if (epMgr[0x169] != 0) {
        return SwitchEpisode(Ref<int>(0x010F8044), 0, 0, 1) ? 1u : 0u;
    }
    return SwitchEpisode(0, 0, 0, 1) ? 1u : 0u;
}

uint8_t __cdecl CGame::ReloadEpisode(uint8_t skipShutdown) {
    Core::Hook::Call<void>(0x00822D90, 1);
    ResetActiveJoystickIfNeeded();
    return SwitchEpisode(Ref<int>(0x010F8048), 0, skipShutdown, 0) ? 1u : 0u;
}

uint8_t __cdecl CGame::RestartEpisode() {
    ResetActiveJoystickIfNeeded();
    return SwitchEpisode(Ref<int>(0x010F8064), 0, 0, 0) ? 1u : 0u;
}

void __cdecl CGame::ProcessEpisodeTransition() {
    if (Core::Hook::Call<uint8_t>(0x007B79D0) == 0) {
        return;
    }

    if (Ref<uint8_t>(0x011DE801) != 0) {
        if (Core::Hook::Call<uint8_t>(0x00788F30, 8, 1, 2, 1, 0, 0, 0) != 0) {
            Core::Hook::Call<void>(0x0084F570);
        }
        return;
    }

    void* camFade = reinterpret_cast<void*>(Core::Rebase(0x011DC4B0));
    if (Core::Hook::CallMethod<float>(0x00833900, camFade) == 0.0f &&
        Core::Hook::CallMethod<uint8_t>(0x00833500, camFade) == 0) {
        Core::Hook::CallMethod<void>(0x00833460, camFade, 300, 1, 1);
        return;
    }

    if (Core::Hook::CallMethod<float>(0x00833900, camFade) != 1.0f) {
        return;
    }

    void* menuFade = reinterpret_cast<void*>(Core::Rebase(0x010C8028));
    if (Ref<uint8_t>(0x010C7F6F) != 0 &&
        Core::Hook::CallMethod<uint8_t>(0x00785F10, menuFade) == 0 &&
        Core::Hook::Call<uint8_t>(0x00788110) == 0) {
        Core::Hook::CallMethod<void>(0x00788380, menuFade, 0, 0, 255);
        return;
    }

    if (Ref<uint8_t>(0x011E6F94) != 0 && Ref<int>(0x010F8044) == 2) {
        auto* epMgr = Ref<uint8_t*>(0x019AB8F0);
        Core::Hook::CallMethod<void>(0x00814300, epMgr);
        if (epMgr[0x169] != 0 && Core::Hook::Call<uint8_t>(0x004674B0) != 0) {
            return;
        }
    }

    if (Ref<uint8_t>(0x010C7F6F) != 0) {
        Core::Hook::Call<void>(0x0040ACE0);
        return;
    }

    if (Core::Hook::Call<int>(0x007B79C0) != 0) {
        if (Core::Hook::Call<int>(0x007B79C0) != 1) {
            return;
        }
        if (Core::Hook::Call<int>(0x007B79B0) == 0) {
            Ref<int>(0x010F805C) = Ref<int>(0x010F8044);
        }
        ReloadEpisode(0);
    } else if (Core::Hook::Call<int>(0x007B79B0) == 1) {
        LoadRequestedEpisode();
    } else {
        RestartEpisode();
    }

    Core::Hook::CallMethod<void>(0x00788380, menuFade, 1000, 255, 0);
}

void __cdecl CGame::ProcessSaveLoadTransition() {
    if (Ref<uint8_t>(0x00F1D128) != 0 || Ref<uint8_t>(0x018A8238) == 0) {
        return;
    }

    uint32_t& state = Ref<uint32_t>(0x019AB8F4);
    switch (state) {
    case 0:
        state = 1;
        break;
    case 1: {
        const int ep = Core::Hook::Call<int>(0x0041F290);
        if (SwitchEpisode(ep, 1, 0, 0)) {
            if (Core::Hook::Call<int>(0x008308D0) == 2) {
                state = 2;
            } else {
                Core::Hook::Call<void>(0x004202A0);
                Core::Hook::Call<void>(0x00830940, 1);
                Core::Hook::Call<void>(0x00410C00);
                state = 0;
                Ref<uint8_t>(0x018A8238) = 0;
            }
        } else {
            Core::Hook::Call<void>(0x0082C4D0);
            Ref<uint8_t>(0x018A8238) = 0;
            state = 0;
            Core::Hook::CallMethod<void>(0x00788380, reinterpret_cast<void*>(Core::Rebase(0x010C8028)), 0, 255, 0);
        }
        break;
    }
    case 2:
        if (Core::Hook::Call<uint8_t>(0x00830B40) != 0) {
            Core::Hook::CallMethod<void>(0x00788380, reinterpret_cast<void*>(Core::Rebase(0x010C8028)), 0, 255, 0);
            Core::Hook::CallMethod<void>(0x00833460, reinterpret_cast<void*>(Core::Rebase(0x011DC4B0)), 0, 0, 1);
            state = 3;
        }
        break;
    case 3: {
        auto* epMgr = Ref<uint8_t*>(0x019AB8F0);
        Core::Hook::CallMethod<void>(0x00814300, epMgr);
        int ep = 0;
        if (epMgr[0x169] != 0) {
            ep = Ref<int>(0x010F8078);
            if (ep <= 0) {
                ep = Ref<int>(0x010F8044);
            }
        }
        SwitchEpisode(ep, 0, 0, 1);
        Core::Hook::Call<void>(0x0082F390);
        state = 0;
        Ref<uint8_t>(0x018A8238) = 0;
        break;
    }
    default:
        break;
    }
}

uint32_t __cdecl CGame::ProcessTimeStep() {
    Core::Hook::CallMethod<void>(0x007B4030, reinterpret_cast<void*>(Core::Rebase(0x010F47E0)));

    const int replayMode = Ref<int>(0x00F0E4A0);
    if ((Ref<int>(0x010D0170) == 1 ||
         Ref<void*>(0x010E1984) != reinterpret_cast<void*>(static_cast<intptr_t>(-1)) ||
         replayMode == 18) &&
        (replayMode == 2 || replayMode == 7) &&
        Ref<uint8_t>(0x010D00D8) != 0) {
        Ref<uint32_t>(0x00F0E49C) = Ref<uint32_t>(0x00F21C98) + Ref<uint32_t>(0x00F21C9C);
        Ref<uint8_t>(0x010D017B) = Ref<uint8_t>(0x0121DFA8);
    }

    if (Ref<uint8_t>(0x018A81AF) == 0) {
        return Core::Hook::Call<uint32_t>(0x007E0F60);
    }

    Core::Hook::Call<void>(0x007E0B10);
    return Core::Hook::CallMethod<uint32_t>(0x00959F30, reinterpret_cast<void*>(Core::Rebase(0x015BFF28)));
}

int __cdecl CGame::InitCamera() {
    Core::Hook::CallMethod<void>(0x0088EE10, reinterpret_cast<void*>(Core::Rebase(0x00F21A68)));
    auto*& finalCam = Ref<uint8_t*>(0x00F21A70);
    if (finalCam == nullptr) {
        finalCam = Core::Hook::CallMethod<uint8_t*>(
            0x0091F510,
            reinterpret_cast<void*>(Core::Rebase(0x00F21A6C)),
            5,
            0,
            0);
        *reinterpret_cast<uintptr_t*>(finalCam + 0x114) = Core::Rebase(0x00F21A6C);
        Core::Hook::CallMethod<void>(0x0092B3E0, finalCam, Ref<void*>(0x010F47F0));
    }

    CallVTable<void>(finalCam, 1);
    return Core::Hook::CallMethod<int>(0x0088F5F0, reinterpret_cast<void*>(Core::Rebase(0x00F21A68)));
}

void __cdecl CGame::PreloadImgArchives(const char* const* archiveNames) {
    char nameBuf[32]{};
    auto* const imgBegin = reinterpret_cast<uint8_t*>(Core::Rebase(0x0121DFD8));
    auto* const imgEnd = reinterpret_cast<uint8_t*>(Core::Rebase(0x01227F38));

    for (int i = 0; i < 8; ++i) {
        if (archiveNames[0] == nullptr) {
            continue;
        }

        const char* src = archiveNames[i];
        size_t len = 0;
        while (src[len] != '\0' && len < sizeof(nameBuf) - 5) {
            nameBuf[len] = src[len];
            ++len;
        }
        std::memcpy(nameBuf + len, ".img", 5);

        for (uint8_t* entry = imgBegin; entry < imgEnd; entry += 0xA0) {
            if (Core::Hook::Call<const char*>(0x00D0E9E0, reinterpret_cast<const char*>(entry + 0x10), nameBuf) != nullptr) {
                void* device = *reinterpret_cast<void**>(entry + 0x90);
                CallVTable<void>(device, 30);
                break;
            }
        }
    }
}

int __cdecl CGame::UpdateLoadingProgress() {
    Core::Hook::Call<void>(0x0061D000);
    const uint32_t flag = (static_cast<uint32_t>(~Ref<uint8_t>(0x01970A21)) & 1u);
    return Core::Hook::Call<int>(0x00623C30, flag);
}

void* __cdecl CGame::CreateEpisodeManager() {
    void* allocator = GetTlsAllocator();
    auto* mgr = static_cast<uint8_t*>(CallVTable<void*>(allocator, 2, 0x178, 0x10, 0));
    if (mgr != nullptr) {
        *reinterpret_cast<uint32_t*>(mgr + 0x144) = 0;
        *reinterpret_cast<uint16_t*>(mgr + 0x148) = 0;
        *reinterpret_cast<uint16_t*>(mgr + 0x14A) = 0;
        *reinterpret_cast<uint32_t*>(mgr + 0x14C) = 0;
        *reinterpret_cast<uint16_t*>(mgr + 0x150) = 0;
        *reinterpret_cast<uint16_t*>(mgr + 0x152) = 0;
        *reinterpret_cast<int32_t*>(mgr + 0x158) = -1;
        *reinterpret_cast<int32_t*>(mgr + 0x15C) = -1;
        Ref<void*>(0x019AB8F0) = mgr;
    } else {
        Ref<void*>(0x019AB8F0) = nullptr;
    }
    return mgr;
}

int32 __cdecl CGame::OnEpisodeChanged()
{
    Core::Log::InfoOnce("game_episode_changed", "CGame::OnEpisodeChanged executed (target=%d)", ms_nTargetEpisode);
    const int32 prevEpisode = ms_nCurrentEpisode;
    ms_nCurrentEpisode = ms_nTargetEpisode;
    ms_nActiveEpisode = ms_nTargetEpisode;

    Core::Hook::Call<void>(0x7B2DF0);

    uint32* playerPed = Core::Hook::Call<uint32*>(0x8788D0, 0);
    if (playerPed)
    {
        void** vtable = *reinterpret_cast<void***>(playerPed);
        using GetVehicleFn = int32(__thiscall*)(uint32*);
        int32 veh = reinterpret_cast<GetVehicleFn>(vtable[40])(playerPed);
        int32 node = 0;
        if (veh)
        {
            veh = reinterpret_cast<GetVehicleFn>(vtable[40])(playerPed);
            void** vehVtable = *reinterpret_cast<void***>(veh);
            using GetModelFn = int32(__thiscall*)(int32);
            node = reinterpret_cast<GetModelFn>(vehVtable[56])(veh);
        }
        else
        {
            node = static_cast<int32>(playerPed[64]);
        }
        Core::Hook::Call<void>(0x930CA0, *reinterpret_cast<uint32*>(node + 4));
    }

    Core::Hook::CallMethod<void>(0x814300, Core::StaticRef<void*>(0x19AB8F0));

    if (prevEpisode != ms_nTargetEpisode)
    {
        Core::Hook::Call<void>(0x848390);
        Core::Hook::Call<void>(0x42E380);
    }

    const int32 result = Core::Hook::Call<int32>(0x82DF50);
    ms_bEpisodeFlag = 0;
    return result;
}

void CGame::InjectHooks() {
    Core::Hook::Install(0x0041FD90, &InitCore);
    Core::Hook::Install(0x0041FE30, &ShutdownCore);
    // 0x0041FE80 (InitLevelAfterLoad): Kural 5 - harici sembol adresleri eksik
        Core::Hook::Install(0x004202A0, &OnEpisodeChanged);
    // 0x00420360 (ShutdownLevel): Kural 5 - CPad/CTxdStore/CPickups/CWeaponInfo adresleri eksik
    Core::Hook::Install(0x00420580, &ShutdownRenderWare);
    Core::Hook::Install(0x004205B0, &SwitchEpisodeThunk);
    Core::Hook::Install(0x004207F0, &ProcessInitialLoadScreen);
    Core::Hook::Install(0x00420980, &ProcessStartupFlow);
    Core::Hook::Install(0x00420C80, &ProcessLoadingTick);
    Core::Hook::Install(0x00420E10, &ShutdownViewport);
    Core::Hook::Install(0x00420E80, &LoadRequestedEpisode);
    Core::Hook::Install(0x00420F60, &ReloadEpisode);
    Core::Hook::Install(0x00420FB0, &RestartEpisode);
    Core::Hook::Install(0x00420FF0, &ProcessEpisodeTransition);
    Core::Hook::Install(0x00421160, &ProcessSaveLoadTransition);
    // 0x004212A0 (Process): Kural 5 - CCheat__DoCheats / CPlayerInfo__FindPlayerPedFast adresleri eksik
    Core::Hook::Install(0x004217D0, &ProcessTimeStep);
    Core::Hook::Install(0x00421850, &InitCamera);
    // 0x004218B0 (InitViewports): Kural 5 - CViewportGame/CViewportRadar vtable adresleri eksik
    Core::Hook::Install(0x004219B0, &PreloadImgArchives);
    // 0x00421A60 (PreloadAreaImgArchives): Kural 5 - CPlayerInfo__FindPlayerPedFast / CGeneral__Sqrt adresleri eksik
    Core::Hook::Install(0x00421E10, &UpdateLoadingProgress);
    Core::Hook::Install(0x00421E30, &CreateEpisodeManager);

    CGameAux::InstallHooks();
}

namespace CGameAux {

void* __cdecl FreeStruct10(void* ptr) {
    auto* base = static_cast<uint8_t*>(ptr);
    const uint16_t count = *reinterpret_cast<uint16_t*>(base + 0x0E);
    if (count != 0) {
        Core::Hook::CallMethod<void>(0x00404440, base + 8, *reinterpret_cast<void**>(base + 8), static_cast<uint32_t>(count));
    }
    if (*reinterpret_cast<uint16_t*>(base + 6) != 0) {
        void* buf = *reinterpret_cast<void**>(base);
        if (buf != nullptr) {
            CallVTable<void>(GetTlsAllocator(), 3, buf);
        }
    }
    CallVTable<void>(GetTlsAllocator(), 3, base);
    return base;
}

uint32_t __cdecl FreeEpisodeManagerArrays(void* mgr) {
    auto* base = static_cast<uint8_t*>(mgr);
    uint32_t result = *reinterpret_cast<uint16_t*>(base + 0x152);
    if (result != 0) {
        result = DestroyEpisodeEntries(*reinterpret_cast<void**>(base + 0x14C), static_cast<int>(result));
    }
    if (*reinterpret_cast<uint16_t*>(base + 0x14A) != 0) {
        void* buf = *reinterpret_cast<void**>(base + 0x144);
        result = reinterpret_cast<uint32_t>(buf);
        if (buf != nullptr) {
            return CallVTable<uint32_t>(GetTlsAllocator(), 3, buf);
        }
    }
    return result;
}

uint32_t __stdcall DestroyEpisodeEntries(void* base, int count) {
    uint32_t result = static_cast<uint32_t>(count);
    if (count > 0) {
        auto* cursor = static_cast<uint8_t*>(base) + 0x154;
        for (int i = 0; i < count; ++i) {
            void* entry = *reinterpret_cast<void**>(cursor);
            if (entry != nullptr) {
                result = CallVTable<uint32_t>(entry, 0, 1);
            }
            cursor += 0x168;
        }
    }
    if (base != nullptr) {
        return CallVTable<uint32_t>(GetTlsAllocator(), 3, base);
    }
    return result;
}

void* __cdecl CleanupAnimStorePool(uint8_t forceAll) {
    struct Pool {
        uint8_t* m_pData;
        int8_t* m_pFlags;
        int32_t m_nSize;
        int32_t m_nItemSize;
    };

    auto* pool = Ref<Pool*>(0x013D3628);
    for (int i = 0; i < pool->m_nSize; ++i) {
        if (pool->m_pFlags[i] < 0) {
            continue;
        }
        auto* slot = reinterpret_cast<uint32_t*>(pool->m_pData + i * pool->m_nItemSize);
        if (slot == nullptr || slot[0] == 0) {
            continue;
        }
        if (forceAll == 0) {
            if (slot[1] != 0) {
                continue;
            }
            const uint16_t flags = Core::Hook::Call<uint16_t>(0x00832C90, i, Ref<int>(0x00F272E4));
            if ((flags & 0xC6u) != 0u) {
                pool = Ref<Pool*>(0x013D3628);
                continue;
            }
        }
        Core::Hook::Call<void>(0x004220D0, i);
        pool = Ref<Pool*>(0x013D3628);
    }
    return pool;
}

void InstallHooks() {
    Core::Hook::Install(0x00421EA0, &FreeStruct10Thunk);
    Core::Hook::Install(0x00421EF0, &FreeEpisodeManagerArraysThunk);
    Core::Hook::Install(0x00421F40, &DestroyEpisodeEntries);
    Core::Hook::Install(0x00421F90, &CleanupAnimStorePool);
}

} // namespace CGameAux
