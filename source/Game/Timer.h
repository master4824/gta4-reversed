#pragma once

class CTimer {
public:
    static inline uint32& m_snTimeInMilliseconds = Core::StaticRef<uint32>(0x11DDF3C);
    static inline float&  ms_fTimeStep           = Core::StaticRef<float>(0x11DDE8C);
    static inline uint32& ms_nTimeMs             = Core::StaticRef<uint32>(0x11DDE74);
    static inline float&  ms_fFrameTimeStep      = Core::StaticRef<float>(0x11DDE7C);
    static inline float&  ms_fTimeScale          = Core::StaticRef<float>(0xF1D9D8);
    static inline float&  ms_fTimeScale1         = Core::StaticRef<float>(0xF1D9DC);
    static inline float&  ms_fTimeScale2         = Core::StaticRef<float>(0xF1D9E0);
    static inline float&  ms_fMinTimeStep        = Core::StaticRef<float>(0xF1D9E4);
    static inline float&  ms_fMaxTimeStep        = Core::StaticRef<float>(0xF1D9E8);
    static inline uint32& m_FrameCounter         = Core::StaticRef<uint32>(0x11DDF38);
    static inline uint32& ms_nStatTimeMs         = Core::StaticRef<uint32>(0x11DDF34);
    static inline bool&   ms_bUnkFlag40          = Core::StaticRef<bool>(0x11DDF40);
    static inline bool&   m_UserPause            = Core::StaticRef<bool>(0x11DDF41);
    static inline bool&   m_CodePause            = Core::StaticRef<bool>(0x11DDF42);
    static inline bool&   ms_bJustPaused         = Core::StaticRef<bool>(0x11DDF43);
    static inline bool&   ms_bPendingPause       = Core::StaticRef<bool>(0x11DDF44);
    static inline uint64& ms_nLastTick           = Core::StaticRef<uint64>(0x11DDF48);

    static void InjectHooks();

    static bool  __cdecl GetIsPaused();
    static int32 __cdecl GetTimeStepInMilliseconds();
    static void  __cdecl StartUserPause();
    static void  __cdecl EndUserPause();
    static bool  __cdecl GetIsUserPaused();
    static void  __cdecl StartCodePause();
    static void  __cdecl EndCodePause();
    static bool  __cdecl GetIsCodePaused();
    static bool  __cdecl Stop();
    static void  __cdecl Update();
};
