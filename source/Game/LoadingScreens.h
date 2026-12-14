#pragma once

struct pgDictionaryBase;

class CLoadingScreens
{
public:
    static inline uint8&             m_bIsInitialized    = Core::StaticRef<uint8>(0x18A823A);
    static inline uint8&             m_bLoadingActive    = Core::StaticRef<uint8>(0x18A823B);
    static inline float&             m_fTimer            = Core::StaticRef<float>(0x18A824C);
    static inline int32&             m_nCurrentScreen    = Core::StaticRef<int32>(0x18A8254);
    static inline int32&             m_nNumScreens       = Core::StaticRef<int32>(0x18A8258);
    static inline uint8&             m_bUnk25C           = Core::StaticRef<uint8>(0x18A825C);
    static inline uint8&             m_bUnk25D           = Core::StaticRef<uint8>(0x18A825D);
    static inline bool&              m_bIsInitialLoad    = Core::StaticRef<bool>(0x18A825E);
    static inline uint8&             m_bUseEpisodeTxds   = Core::StaticRef<uint8>(0x18A8260);
    static inline uint8&             m_bWaitForIntro     = Core::StaticRef<uint8>(0xFC7F7F);
    static inline pgDictionaryBase*& ms_pDictionary      = Core::StaticRef<pgDictionaryBase*>(0x17243D4);

    static inline bool ms_bSkipIntroLogos = true;

    static void InjectHooks();

    static int32* __cdecl ResetScreenAnimations();
    static int32* __cdecl AdvanceScreen(bool forceReset, bool randomScreen);
    static int32  __cdecl LoadActiveScreenDat();
    static bool   __cdecl LoadLoadingScreenTxds();
    static void   __cdecl Shutdown(bool force);
    static uint8  __cdecl IsInitialized();
    static int32  __cdecl StopLoading();
};
