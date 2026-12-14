#pragma once

class CWeather {
public:
    static inline float&  ForcedWind             = Core::StaticRef<float>(0x16394CC);
    static inline float&  WindClipped            = Core::StaticRef<float>(0x16394D0);
    static inline float&  NightFactor            = Core::StaticRef<float>(0x16394D4);
    static inline int32&  NewWeatherType         = Core::StaticRef<int32>(0x16394D8);
    static inline uint32& LightningFlashLastTime = Core::StaticRef<uint32>(0x16394DC);
    static inline uint32& Unk4E0                 = Core::StaticRef<uint32>(0x16394E0);
    static inline float&  WetRoads               = Core::StaticRef<float>(0x16394E4);
    static inline uint32& LightningStartFrame    = Core::StaticRef<uint32>(0x16394EC);
    static inline float&  StreetLightIntensity   = Core::StaticRef<float>(0x16394F0);
    static inline float&  Wind                   = Core::StaticRef<float>(0x16394F8);
    static inline float&  Thunder                = Core::StaticRef<float>(0x16394FC);
    static inline int32&  ForcedWeatherType      = Core::StaticRef<int32>(0x1639500);
    static inline int32&  Unused504              = Core::StaticRef<int32>(0x1639504);
    static inline float&  CloudCoverage          = Core::StaticRef<float>(0x1639508);
    static inline float&  InterpolationValue     = Core::StaticRef<float>(0x163950C);
    static inline uint32& Unk510                 = Core::StaticRef<uint32>(0x1639510);
    static inline float&  Sun                    = Core::StaticRef<float>(0x1639514);
    static inline uint32& Unk518                 = Core::StaticRef<uint32>(0x1639518);
    static inline bool&   LightningFlash         = Core::StaticRef<bool>(0x163951C);
    static inline uint8&  Unk51D                 = Core::StaticRef<uint8>(0x163951D);
    static inline bool&   LightningBurst         = Core::StaticRef<bool>(0x163951E);
    static inline int32&  LightningDuration      = Core::StaticRef<int32>(0x1639520);
    static inline int32&  OldWeatherType         = Core::StaticRef<int32>(0x1639524);
    static inline uint32& Unk528                 = Core::StaticRef<uint32>(0x1639528);
    static inline float&  Rain                   = Core::StaticRef<float>(0x163952C);
    static inline int32&  WeatherTypeList        = Core::StaticRef<int32>(0x1639530);
    static inline float&  Foggyness              = Core::StaticRef<float>(0x1639534);
    static inline uint32& NextThunderTime        = Core::StaticRef<uint32>(0x1639538);
    static inline float&  UnderWaterness         = Core::StaticRef<float>(0x163953C);

    static void InjectHooks();

    static void        __cdecl Init();
    static float       __cdecl CalcNightFactor();
    static int32       __cdecl ForceWeather(int32 weatherType);
    static void        __cdecl ForceWeatherNow(int32 weatherType);
    static void        __cdecl ReleaseWeather();
    static const int8* __cdecl GetWeatherCycle();
    static void        __cdecl ProcessPlayerWetness();
    static int32       __cdecl AdvanceWeather();
    static void        __cdecl SetWeatherFromNetwork(int32 oldWeather, int32 cycleIndex, bool forced);
    static void        __cdecl Update();
};
