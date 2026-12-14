#include "StdInc.h"
#include "Timer.h"
#include "Stats.h"
#include "Core/Hook.h"
#include "Core/Log.h"

namespace {
    struct TimerChannel {
        uint32 timeInMs;
        uint32 prevTimeInMs;
        float  timeStep;
        float  invTimeStep;

        void Advance(float step) {
            prevTimeInMs = timeInMs;
            timeStep     = step;
            invTimeStep  = 1.0f / step;
            timeInMs    += static_cast<uint32>(static_cast<int64>(step * 1000.0f));
        }

        void AdvanceNoTimeMs(float step) {
            prevTimeInMs = timeInMs;
            timeStep     = step;
            invTimeStep  = 1.0f / step;
        }
    };
    VALIDATE_SIZE(TimerChannel, 16);

    // 0x01968EE8 ağ saati arayüzü (0x007679F0 ve 0x00767A40 disassembly'lerinden)
    struct NetworkClockState {
        void** vftable;       // +0x00
        uint8  pad04[0x0C];   // +0x04 .. +0x0F
        uint32 timeOffset;    // +0x10
        uint8  pad14[0x3C];   // +0x14 .. +0x4F
        uint8  flags50;       // +0x50 (bit 0: aktif)

        // 0x00767A40
        bool IsActive() const {
            return (flags50 & 1u) != 0;
        }

        // 0x007679F0
        uint32 GetNetworkTimeMs() {
            using GetBaseTimeFn = uint32(__thiscall*)(NetworkClockState*);
            return reinterpret_cast<GetBaseTimeFn>(vftable[1])(this) + timeOffset;
        }
    };
    VALIDATE_OFFSET(NetworkClockState, timeOffset, 0x10);
    VALIDATE_OFFSET(NetworkClockState, flags50,    0x50);

    TimerChannel& ChannelAt(uintptr_t idaAddr) {
        return *reinterpret_cast<TimerChannel*>(Core::Rebase(idaAddr));
    }

    // 0x0085F210: cmp dword_11E45F0, 0; setnz al; retn
    inline bool ShouldBypassMaxStep() {
        return Core::StaticRef<int32>(0x011E45F0) != 0;
    }

    // 0x00462F80: mov al, byte_18A82DE; retn
    inline bool IsNetworkFlagActive() {
        return Core::StaticRef<bool>(0x018A82DE);
    }

    // 0x00463000: mov al, byte_18A82FD; retn
    inline bool IsNetworkHost() {
        return Core::StaticRef<bool>(0x018A82FD);
    }

    float ClampStep(float step, bool bypassMax) {
        const float minStep = CTimer::ms_fMinTimeStep;
        const float maxStep = CTimer::ms_fMaxTimeStep;
        float       clamped = (step > minStep) ? step : minStep;
        if (!bypassMax && clamped >= maxStep) {
            clamped = maxStep;
        }
        return clamped;
    }
}

void CTimer::InjectHooks() {
    Core::Hook::Install(0x444370, &CTimer::GetIsPaused);
    Core::Hook::Install(0x404DF0, &CTimer::GetTimeStepInMilliseconds);
    Core::Hook::Install(0x848770, &CTimer::StartUserPause);
    Core::Hook::Install(0x848780, &CTimer::EndUserPause);
    Core::Hook::Install(0x848790, &CTimer::GetIsUserPaused);
    Core::Hook::Install(0x8487A0, &CTimer::StartCodePause);
    Core::Hook::Install(0x8487B0, &CTimer::EndCodePause);
    Core::Hook::Install(0x8487C0, &CTimer::GetIsCodePaused);
    Core::Hook::Install(0x8487D0, &CTimer::Stop);
    Core::Hook::Install(0x848A10, &CTimer::Update);
    Core::Log::Info("CTimer hooks installed.");
}

// 0x444370
bool __cdecl CTimer::GetIsPaused() {
    const HWND hwnd = Core::StaticRef<HWND>(0x1849DDC);
    const bool b1   = Core::StaticRef<bool>(0xFC7E79);
    const bool b2   = Core::StaticRef<bool>(0x18A8607);

    const uint8 paused = static_cast<uint8>(m_CodePause) | static_cast<uint8>(m_UserPause);
    if (IsIconic(hwnd) || (b1 && b2)) {
        return (paused | 1) != 0;
    }
    return paused != 0;
}

// 0x404DF0
int32 __cdecl CTimer::GetTimeStepInMilliseconds() {
    return static_cast<int32>(ms_fTimeStep * 1000.0f);
}

// 0x848770
void __cdecl CTimer::StartUserPause() {
    m_UserPause = true;
}

// 0x848780
void __cdecl CTimer::EndUserPause() {
    m_UserPause = false;
}

// 0x848790
bool __cdecl CTimer::GetIsUserPaused() {
    return m_UserPause;
}

// 0x8487A0
void __cdecl CTimer::StartCodePause() {
    m_CodePause = true;
}

// 0x8487B0
void __cdecl CTimer::EndCodePause() {
    m_CodePause = false;
}

// 0x8487C0
bool __cdecl CTimer::GetIsCodePaused() {
    return m_CodePause;
}

// 0x8487D0
bool __cdecl CTimer::Stop() {
    ms_fTimeScale  = 1.0f;
    ms_fTimeScale1 = 1.0f;
    ms_fTimeScale2 = 1.0f;
    ms_bUnkFlag40  = false;
    m_UserPause    = false;
    m_CodePause    = false;
    return false;
}

// 0x848A10
void __cdecl CTimer::Update() {
    ms_bJustPaused = false;
    if (ms_bPendingPause) {
        StartUserPause();
        ms_bJustPaused   = true;
        ms_bPendingPause = false;
    }

    if (ms_fTimeScale1 < 1.0f) {
        ms_fTimeScale = ms_fTimeScale1;
    } else if (ms_fTimeScale2 < 1.0f) {
        ms_fTimeScale = ms_fTimeScale2;
    }
    const float scale = ms_fTimeScale;

    const float invFreq = Core::StaticRef<float>(0x18A85D8);
    // 0x005AFB70: yüksek çözünürlüklü QPC/timeGetTime zamanlayıcısı (dump kesik)
    const uint64 now   = Core::Hook::Call<uint64>(0x005AFB70);
    const float  rawDt = static_cast<float>(static_cast<double>(static_cast<int64>(now - ms_nLastTick)) * invFreq);
    ms_nLastTick       = Core::Hook::Call<uint64>(0x005AFB70);

    if (!GetIsPaused() || ms_bJustPaused) {
        const float scaledDt = rawDt * scale;
        ChannelAt(0x11DDE74).Advance(ClampStep(scaledDt, ShouldBypassMaxStep()));
        ChannelAt(0x11DDEB4).Advance(scaledDt);
        ChannelAt(0x11DDE54).Advance(ClampStep(rawDt, ShouldBypassMaxStep()));
        ChannelAt(0x11DDEF4).Advance(ClampStep(rawDt, ShouldBypassMaxStep()));
    }

    ++m_FrameCounter;
    ChannelAt(0x11DDE84).Advance(rawDt);

    const float unpausedDt = ClampStep(rawDt, ShouldBypassMaxStep());
    auto&       chUnpaused = ChannelAt(0x11DDEE4);
    if (!m_UserPause || ms_bJustPaused) {
        chUnpaused.Advance(unpausedDt);
    } else {
        chUnpaused.AdvanceNoTimeMs(unpausedDt);
    }

    (void)ShouldBypassMaxStep();
    ChannelAt(0x11DDF24).Advance(ClampStep(rawDt, false));

    auto& chGame = ChannelAt(0x11DDE74);
    auto& chReal = ChannelAt(0x11DDE54);

    auto* netClock = reinterpret_cast<NetworkClockState*>(Core::Rebase(0x1968EE8));
    if (IsNetworkFlagActive() && (IsNetworkHost() || netClock->IsActive())) {
        m_snTimeInMilliseconds = netClock->GetNetworkTimeMs();
    } else {
        m_snTimeInMilliseconds = chGame.timeInMs;
    }

    Core::StaticRef<float>(0x19A5AC4)  = 1.0f / chGame.timeStep;
    Core::StaticRef<float>(0x19A5AC0)  = chGame.timeStep;
    Core::StaticRef<uint32>(0x19A5AE0) = m_FrameCounter;
    Core::StaticRef<float>(0x19A5B08)  = chReal.timeStep;
    Core::StaticRef<float>(0x19A5ACC)  = static_cast<float>(static_cast<double>(chGame.timeInMs) * 0.001);

    // 0x00462F90: sub_4833D0 özel eax register ABI'si kullanıp pakette açılmadığından korundu
    if (!GetIsPaused() && Core::StaticRef<int32>(0x15C4A90) && !Core::Hook::Call<bool>(0x00462F90)) {
        float dtMs = chReal.timeStep * 1000.0f;
        if (dtMs < 0.0f) {
            dtMs = 0.0f;
        } else if (dtMs > 1000.0f) {
            dtMs = 1000.0f;
        }

        ms_nStatTimeMs += static_cast<uint32>(static_cast<int64>(dtMs));
        // 0x009655C0 / 0x00962B90 / 0x00963D00: CStats alt yordamları (sub_B52620/sub_963AF0/sub_440BE0 açılmamış)
        Core::Hook::Call<void>(0x009655C0, 118, static_cast<float>(ms_nStatTimeMs));
        Core::Hook::Call<void>(0x00962B90, 44, dtMs);

        const uint32 remoteStatMs = static_cast<uint32>(static_cast<int64>(CStats::GetStatValue(44)));
        if (remoteStatMs < ms_nStatTimeMs) {
            ms_nStatTimeMs = remoteStatMs;
            Core::Hook::Call<void>(0x00963D00, 118, static_cast<float>(remoteStatMs));
        }
    }
}
