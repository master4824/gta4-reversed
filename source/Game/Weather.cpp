#include "StdInc.h"
#include "Weather.h"
#include "Clock.h"
#include "PlayerInfo.h"
#include "Ped.h"
#include "Timer.h"
#include "Vehicle.h"
#include "Core/Hook.h"
#include "Core/Log.h"

#include <cmath>

namespace
{
    const uintptr_t kEpisodeAddr = Core::Rebase(0x010F8044);
    const uintptr_t kCycleE2     = Core::Rebase(0x00F34508);
    const uintptr_t kCycleMain   = Core::Rebase(0x00F34488);

    // 0x00463000: mov al, byte_18A82FD; retn
    inline bool IsNetworkHost()
    {
        return Core::StaticRef<bool>(0x018A82FD);
    }

    // 0x00462F90: alt yordam sub_4833D0 özel eax register ABI'si kullanıp pakette açılmadığından korundu
    inline bool IsNetworkSessionActive()
    {
        return Core::Hook::Call<bool>(0x00462F90);
    }

    inline void MarkWeatherSyncDirty()
    {
        auto* syncMgr = Core::StaticRef<uint8*>(0x011E8F0C);
        *reinterpret_cast<int32*>(syncMgr + 0x260) = 2;
    }

    inline float GetPlayerPositionZ()
    {
        // CEntity::m_pMatrix (+0x20) -> pos.z (+0x38 / mat[14])
        const uintptr_t pedAddr = reinterpret_cast<uintptr_t>(CPlayerInfo::FindPlayerPedFast());
        const auto* mat = *reinterpret_cast<const float* const*>(pedAddr + 0x20);
        return mat[14];
    }

    // LTCG ECX-preserving naked thunk (CWeather::Update and SetWeatherFromNetwork keep cycleIndex in ECX)
    __declspec(naked) const int8* GetWeatherCycle_Naked()
    {
        __asm {
            mov eax, kEpisodeAddr
            cmp dword ptr [eax], 2
            jz is_ep2
            mov eax, kCycleMain
            retn
        is_ep2:
            mov eax, kCycleE2
            retn
        }
    }
}

void CWeather::InjectHooks() {
    Core::Hook::Install(0x9E4090, &CWeather::Init);
    Core::Hook::Install(0x9E4100, &CWeather::CalcNightFactor);
    Core::Hook::Install(0x9E41C0, &CWeather::ForceWeather);
    Core::Hook::Install(0x9E41D0, &CWeather::ForceWeatherNow);
    Core::Hook::Install(0x9E4240, &CWeather::ReleaseWeather);
    Core::Hook::Install(0x9E4250, &GetWeatherCycle_Naked);
    Core::Hook::Install(0x9E4270, &CWeather::ProcessPlayerWetness);
    Core::Hook::Install(0x9E4490, &CWeather::Update);
    Core::Hook::Install(0x9E42A0, &CWeather::AdvanceWeather);
    Core::Hook::Install(0x9E4B30, &CWeather::SetWeatherFromNetwork);
    Core::Log::Info("CWeather hooks installed (10 functions).");
}

// 0x9E4090
void __cdecl CWeather::Init() {
    NewWeatherType = 1;
    OldWeatherType = 1;
    Unk510 = 0;
    InterpolationValue = 0.0f;
    WeatherTypeList = 0;
    ForcedWeatherType = -1;
    NextThunderTime = 0;
    Unk51D = 0;
    WetRoads = 0.0f;
    Unk528 = 0;
    Unk4E0 = 0;
    Unk518 = 0;
    ForcedWind = -1.0f;
    Thunder = 0.0f;
}

// 0x9E41C0
int32 __cdecl CWeather::ForceWeather(int32 weatherType) {
    ForcedWeatherType = weatherType;
    return weatherType;
}

// 0x9E41D0
void __cdecl CWeather::ForceWeatherNow(int32 weatherType) {
    if (NewWeatherType != weatherType || OldWeatherType != weatherType) {
        MarkWeatherSyncDirty();
    }
    const auto* rainTable = reinterpret_cast<const float*>(Core::Rebase(0x00F34430));
    ForcedWeatherType = weatherType;
    OldWeatherType = weatherType;
    NewWeatherType = weatherType;
    WetRoads = rainTable[weatherType];
    if (IsNetworkSessionActive() && IsNetworkHost()) {
        // Ağ hava durumu eşitleme alt sistemi (sub_470760 -> 0x471680 / 0x48D110 / 0x46F1B0 / 0x46E870)
        Core::Hook::CallMethod<void>(0x00470760, reinterpret_cast<void*>(Core::Rebase(0x018CF5C8)), 0);
    }
}

// 0x9E4240
void __cdecl CWeather::ReleaseWeather() {
    ForcedWeatherType = -1;
}

// 0x9E4B30
void __cdecl CWeather::SetWeatherFromNetwork(int32 oldWeather, int32 cycleIndex, bool forced) {
    if (forced) {
        ForceWeatherNow(oldWeather);
    } else {
        ReleaseWeather();
        if (OldWeatherType != oldWeather && WeatherTypeList != cycleIndex) {
            MarkWeatherSyncDirty();
        }
        WeatherTypeList = cycleIndex;
        OldWeatherType = oldWeather;
        NewWeatherType = GetWeatherCycle()[cycleIndex];
    }
    int32 mins = Core::StaticRef<int32>(0x011D52F0);
    if (mins == -1) mins = CClock::ms_nGameClockMinutes;
    InterpolationValue = (static_cast<float>(CClock::ms_nGameClockSeconds) * (1.0f / 60.0f) + static_cast<float>(mins)) * (1.0f / 60.0f);
}

// 0x9E4100
float __cdecl CWeather::CalcNightFactor() {
    const float minutes = static_cast<float>(
        CClock::ms_nGameClockMinutes + 60 * static_cast<uint16>(CClock::ms_nGameClockHours)
    ) + static_cast<float>(CClock::ms_nGameClockSeconds) * (1.0f / 60.0f);

    if (minutes < 360.0f) {
        return 1.0f;
    }
    if (minutes < 420.0f) {
        return (420.0f - minutes) * (1.0f / 60.0f);
    }
    if (minutes < 1140.0f) {
        return 0.0f;
    }
    if (minutes >= 1200.0f) {
        return 1.0f;
    }
    return 1.0f - (1200.0f - minutes) * (1.0f / 60.0f);
}

// 0x9E4250
const int8* __cdecl CWeather::GetWeatherCycle() {
    if (Core::StaticRef<int32>(0x10F8044) != 2) {
        return reinterpret_cast<const int8*>(Core::Rebase(0xF34488));
    }
    return reinterpret_cast<const int8*>(Core::Rebase(0xF34508));
}

// 0x9E4270
void __cdecl CWeather::ProcessPlayerWetness() {
    if (UnderWaterness <= 0.0f) {
        if (CVehicle* veh = CPlayerInfo::FindPlayerVehicle(nullptr)) {
            veh->IsConvertibleRoofClosedOrValid();
        }
    }
}

// 0x9E42A0
int32 __cdecl CWeather::AdvanceWeather() {
    const int32 current = (InterpolationValue >= 0.5f) ? NewWeatherType : OldWeatherType;
    const int32 target  = (current + 1) % 8;
    const auto* cycle   = reinterpret_cast<const int8*>(Core::Rebase(0xF34488));

    int32 idx   = WeatherTypeList;
    int32 steps = 0;
    while (true) {
        if (cycle[(idx + 127) % 128] == target && cycle[idx] == target) {
            break;
        }
        idx = (idx + 1) % 128;
        ++steps;
        if (steps > 128) {
            break;
        }
    }
    WeatherTypeList = idx;

    if (steps > 128) {
        const int32 offset = (InterpolationValue < 0.5f) ? -1 : 0;
        for (int32 i = 0; i <= 128; ++i) {
            if (cycle[(offset + idx + 128) % 128] == target) {
                break;
            }
            idx = (idx + 1) % 128;
        }
        WeatherTypeList = idx;
    }

    const int32 prevIdx = (idx + 127) % 128;
    const int32 result  = cycle[idx];
    OldWeatherType      = cycle[prevIdx];
    NewWeatherType      = result;
    return result;
}

// 0x9E4490
void __cdecl CWeather::Update() {
    const int32 minutes = CClock::GetGameClockMinutes();
    const float interp  = (static_cast<float>(CClock::ms_nGameClockSeconds) * (1.0f / 60.0f) + static_cast<float>(minutes)) * (1.0f / 60.0f);

    if (!IsNetworkSessionActive() || IsNetworkHost()) {
        if (InterpolationValue > interp) {
            OldWeatherType = NewWeatherType;
            if (ForcedWeatherType >= 0) {
                NewWeatherType = ForcedWeatherType;
            } else {
                WeatherTypeList = (WeatherTypeList + 1) % 128;
                NewWeatherType  = GetWeatherCycle()[WeatherTypeList];
            }
        }
        InterpolationValue = interp;
    } else if (interp > InterpolationValue) {
        InterpolationValue = interp;
    }

    const uint32 timeMs       = CTimer::ms_nTimeMs;
    const uint32 frameCounter = CTimer::m_FrameCounter;

    Thunder = 0.0f;
    if (NewWeatherType == 7) {
        Thunder = InterpolationValue;
    }
    if (OldWeatherType == 7) {
        Thunder += 1.0f - InterpolationValue;
    }

    if (Thunder <= 0.99f || UnderWaterness > 0.0f) {
        LightningBurst = false;
        LightningFlash = false;
    } else if (!LightningFlash) {
        if (static_cast<uint16>(Core::GameCRT::Rand()) >= 0x14u || Core::StaticRef<uint8>(0x1690C11) != 0) {
            LightningBurst = false;
        } else {
            LightningStartFrame    = frameCounter;
            LightningFlash         = true;
            LightningBurst         = true;
            LightningFlashLastTime = timeMs;
        }
    } else if (static_cast<uint8>(Core::GameCRT::Rand()) < 0x10u) {
        LightningFlash = false;
        uint32 dur = 20;
        if (frameCounter - LightningStartFrame <= 0x14u) {
            dur = frameCounter - LightningStartFrame;
        }
        LightningDuration = static_cast<int32>(dur);
        NextThunderTime   = timeMs + 150u * (20u - dur);
        LightningBurst    = false;
    } else if (timeMs - LightningFlashLastTime > 0x32u) {
        const bool prev = LightningBurst;
        const bool next = (Core::GameCRT::Rand() & 1) != 0;
        LightningBurst  = next;
        if (prev != next) {
            LightningFlashLastTime = timeMs;
        }
    }

    if (NextThunderTime != 0 && timeMs > NextThunderTime) {
        // 0x00AE9580: ses/gök gürültüsü motoru ("THUNDER_CLOSE", TLS ses havuzu, dump kesik)
        Core::Hook::Call<int32>(0x00AE9580);
        // 0x007C3B90: CPad::StartShake (özel register ABI'li sub_8974E0 alt çağrısı nedeniyle korundu)
        Core::Hook::Call<void>(0x007C3B90, 40 * LightningDuration + 70, static_cast<float>(LightningDuration) * 0.2f + 0.1f, 0);
        NextThunderTime = 0;
    }

    const auto isRainy = [](int32 weather) {
        return weather == 4 || weather == 5 || weather == 7;
    };

    if (isRainy(OldWeatherType)) {
        Rain = isRainy(NewWeatherType) ? 1.0f : (1.0f - InterpolationValue);
    } else {
        Rain = isRainy(NewWeatherType) ? InterpolationValue : 0.0f;
    }

    const double invInterp      = 1.0 - static_cast<double>(InterpolationValue);
    const float  invInterpFloat = static_cast<float>(invInterp);
    const float  step           = CTimer::ms_fFrameTimeStep * 0.1f;

    const auto* wetTable  = reinterpret_cast<const float*>(Core::Rebase(0xF34430));
    const auto* fogTable  = reinterpret_cast<const float*>(Core::Rebase(0xF3445C));
    const auto* windTable = reinterpret_cast<const float*>(Core::Rebase(0xF34404));

    const float targetWet = static_cast<float>(
        (static_cast<double>(InterpolationValue * wetTable[NewWeatherType]) + invInterp * static_cast<double>(wetTable[OldWeatherType]))
        * (static_cast<double>((timeMs >> 13) & 3u) * 0.1 + 0.7)
    );
    const float wetDiff = targetWet - WetRoads;
    if (step <= std::fabs(wetDiff)) {
        WetRoads += (wetDiff <= 0.0f) ? -step : step;
    } else {
        WetRoads = targetWet;
    }

    Unused504     = 0;
    CloudCoverage = (OldWeatherType >= 2 ? invInterpFloat : 0.0f) + (NewWeatherType >= 2 ? InterpolationValue : 0.0f);
    Foggyness     = fogTable[NewWeatherType] * InterpolationValue + fogTable[OldWeatherType] * invInterpFloat;
    Sun           = (OldWeatherType <= 2 ? invInterpFloat : 0.0f) + (NewWeatherType <= 2 ? InterpolationValue : 0.0f);
    Wind          = windTable[NewWeatherType] * InterpolationValue + windTable[OldWeatherType] * invInterpFloat;

    if (ForcedWind >= 0.0f) {
        Wind = ForcedWind;
    }

    const float camHeight = GetPlayerPositionZ();
    if (camHeight > 50.0f) {
        if (camHeight <= 200.0f) {
            Wind *= ((camHeight - 50.0f) * (1.0f / 150.0f) + 1.0f);
        } else {
            Wind *= 2.0f;
        }
    }

    if (Wind >= 1.0f) {
        Wind = 1.0f;
    }
    WindClipped = Core::StaticRef<float>(0xF3C5D4) * Wind;

    if (1.0f - UnderWaterness <= WetRoads) {
        WetRoads = 1.0f - UnderWaterness;
    }

    const int32 hours    = CClock::GetGameClockHours();
    float       darkness = 1.0f;
    if (hours > 20) {
        darkness = 1.0f;
    } else if (hours > 19) {
        darkness = static_cast<float>(minutes) * (1.0f / 60.0f);
    } else if (hours > 6) {
        darkness = 0.0f;
    } else if (hours > 5) {
        darkness = 1.0f - static_cast<float>(minutes) * (1.0f / 60.0f);
    }

    if (darkness <= Rain) {
        darkness = Rain;
    }
    if (darkness <= Foggyness) {
        darkness = Foggyness;
    }
    if (darkness <= WetRoads) {
        darkness = WetRoads;
    }
    StreetLightIntensity = darkness;

    ProcessPlayerWetness();
    NightFactor = CalcNightFactor();
}
