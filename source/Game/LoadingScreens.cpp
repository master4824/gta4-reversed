#include "StdInc.h"
#include "Game/LoadingScreens.h"
#include "Game/TxdStore.h"
#include "Game/ModelInfo.h"
#include "Core/Hook.h"
#include "Core/Log.h"

#include <cstddef>

namespace
{
    constexpr int32 kFlagNormal      = 0;
    constexpr int32 kFlagLegal       = 1;
    constexpr int32 kFlagLegal2      = 2;
    constexpr int32 kFlagStartIntro  = 3;
    constexpr int32 kFlagEndIntro    = 4;
    constexpr int32 kFlagInitialMain = 6;

    // 0x18A8F78 + j * 0x60 blok yapısı (toplam 0x38 bayt: cur[-10] .. cur[3])
    struct LoadingScreenAnim
    {
        int32 m_nZero00;    // +0x00
        int32 m_nZero04;    // +0x04
        int32 m_nInitial0;  // +0x08
        int32 m_nInitial1;  // +0x0C
        int32 m_nUnk10;     // +0x10
        int32 m_nUnk14;     // +0x14
        int32 m_nInitial2;  // +0x18
        int32 m_nInitial3;  // +0x1C
        int32 m_nUnk20;     // +0x20
        int32 m_nUnk24;     // +0x24
        int32 m_nCurrent0;  // +0x28
        int32 m_nCurrent1;  // +0x2C
        int32 m_nCurrent2;  // +0x30
        int32 m_nCurrent3;  // +0x34
    };
    VALIDATE_SIZE(LoadingScreenAnim, 0x38);
    VALIDATE_OFFSET(LoadingScreenAnim, m_nZero00,   0x00);
    VALIDATE_OFFSET(LoadingScreenAnim, m_nInitial0, 0x08);
    VALIDATE_OFFSET(LoadingScreenAnim, m_nInitial2, 0x18);
    VALIDATE_OFFSET(LoadingScreenAnim, m_nCurrent0, 0x28);

    struct LoadingScreenEntry
    {
        int32             m_nDuration;   // +0x00 (0x18A8F40)
        int32             m_nUnk04;      // +0x04
        int32             m_nFlags;      // +0x08 (0x18A8F48)
        uint8             m_pad0C[0x2C]; // +0x0C .. +0x37
        LoadingScreenAnim m_anim0;       // +0x38 .. +0x6F
        uint8             m_pad70[0x28]; // +0x70 .. +0x97
        LoadingScreenAnim m_anim1;       // +0x98 .. +0xCF
        uint8             m_padD0[0x28]; // +0xD0 .. +0xF7
        LoadingScreenAnim m_anim2;       // +0xF8 .. +0x12F
        uint8             m_pad130[0x28];// +0x130 .. +0x157
        LoadingScreenAnim m_anim3;       // +0x158 .. +0x18F

        LoadingScreenAnim* GetAnim(int32 index)
        {
            return reinterpret_cast<LoadingScreenAnim*>(
                reinterpret_cast<uint8*>(this) + offsetof(LoadingScreenEntry, m_anim0) + static_cast<size_t>(index) * 0x60u);
        }
    };
    VALIDATE_SIZE(LoadingScreenEntry, 0x190);
    VALIDATE_OFFSET(LoadingScreenEntry, m_nDuration, 0x00);
    VALIDATE_OFFSET(LoadingScreenEntry, m_nFlags,    0x08);
    VALIDATE_OFFSET(LoadingScreenEntry, m_anim0,     0x38);
    VALIDATE_OFFSET(LoadingScreenEntry, m_anim1,     0x98);
    VALIDATE_OFFSET(LoadingScreenEntry, m_anim2,     0xF8);
    VALIDATE_OFFSET(LoadingScreenEntry, m_anim3,     0x158);

    struct EpisodeContentEntry
    {
        uint8 m_pad00[0xE4];            // +0x000
        char  m_szInitialLoadingTxd[128];// +0x0E4 (228)
        char  m_szIngameLoadingTxd[128]; // +0x164 (356)
        uint8 m_pad1E4[0x41];           // +0x1E4
        uint8 m_bEnabled;               // +0x225 (549)
        uint8 m_pad226[0x06];           // +0x226
    };
    VALIDATE_SIZE(EpisodeContentEntry, 0x22C);
    VALIDATE_OFFSET(EpisodeContentEntry, m_szInitialLoadingTxd, 0xE4);
    VALIDATE_OFFSET(EpisodeContentEntry, m_szIngameLoadingTxd,  0x164);
    VALIDATE_OFFSET(EpisodeContentEntry, m_bEnabled,            0x225);

    struct EpisodeManager
    {
        uint8                      m_pad00[0x144]; // +0x000
        const EpisodeContentEntry* m_pEntries;     // +0x144 (324)
        uint16                     m_nCount;       // +0x148 (328)
    };
    VALIDATE_OFFSET(EpisodeManager, m_pEntries, 0x144);
    VALIDATE_OFFSET(EpisodeManager, m_nCount,   0x148);

    inline LoadingScreenEntry* GetScreenEntries()
    {
        return reinterpret_cast<LoadingScreenEntry*>(Core::Rebase(0x18A8F40));
    }
}

void CLoadingScreens::InjectHooks()
{
    Core::Hook::Install(0x422F70, &CLoadingScreens::AdvanceScreen);
    Core::Hook::Install(0x423E40, &CLoadingScreens::LoadActiveScreenDat);
    Core::Hook::Install(0x423E60, &CLoadingScreens::LoadLoadingScreenTxds);
    Core::Hook::Install(0x423FA0, &CLoadingScreens::Shutdown);
    Core::Hook::Install(0x4240A0, &CLoadingScreens::IsInitialized);
    Core::Hook::Install(0x4240B0, &CLoadingScreens::StopLoading);
    Core::Hook::Install(0x4240E0, &CLoadingScreens::ResetScreenAnimations);

    Core::Log::Info("CLoadingScreens hooks installed (7 functions, intro skip enabled)");
}

int32* __cdecl CLoadingScreens::ResetScreenAnimations()
{
    const int32 count = m_nNumScreens;
    int32* result = reinterpret_cast<int32*>(static_cast<intptr_t>(count));
    LoadingScreenEntry* entries = GetScreenEntries();

    if (count > 0)
    {
        for (int32 i = 0; i < count; ++i)
        {
            for (int32 j = 0; j < 4; ++j)
            {
                LoadingScreenAnim* anim = entries[i].GetAnim(j);
                anim->m_nCurrent0 = anim->m_nInitial0;
                anim->m_nCurrent1 = anim->m_nInitial1;
                anim->m_nCurrent2 = anim->m_nInitial2;
                anim->m_nCurrent3 = anim->m_nInitial3;
                anim->m_nZero00   = 0;
                anim->m_nZero04   = 0;
            }
            // Orijinal döngü sonu cur (+0x60 * 4 = entry + 0x1E0) dönüş değeri ABI uyumu için korundu
            result = reinterpret_cast<int32*>(reinterpret_cast<uint8*>(&entries[i]) + 0x1E0);
        }
    }

    if (ms_bSkipIntroLogos && m_bIsInitialLoad && count > 0)
    {
        const int32 curIdx = m_nCurrentScreen;
        if (curIdx >= 0 && curIdx < count)
        {
            const int32 curFlag = entries[curIdx].m_nFlags;
            if (curFlag == kFlagLegal || curFlag == kFlagLegal2 ||
                curFlag == kFlagStartIntro || curFlag == kFlagEndIntro)
            {
                for (int32 i = 0; i < count; ++i)
                {
                    const int32 f = entries[i].m_nFlags;
                    if (f == kFlagLegal || f == kFlagLegal2 ||
                        f == kFlagStartIntro || f == kFlagEndIntro)
                    {
                        entries[i].m_nDuration = 0;
                    }
                    else if (f == kFlagInitialMain)
                    {
                        m_nCurrentScreen = i;
                        m_bWaitForIntro = 0;
                        m_fTimer = 0.0f;
                        break;
                    }
                }
            }
        }
    }

    return result;
}

// 0x422F70
int32* __cdecl CLoadingScreens::AdvanceScreen(bool forceReset, bool randomScreen)
{
    int32* result = reinterpret_cast<int32*>(static_cast<intptr_t>(m_nNumScreens - 1));
    if (forceReset || m_nCurrentScreen >= (m_nNumScreens - 1))
    {
        LoadingScreenEntry* entries = GetScreenEntries();
        m_nCurrentScreen = 0;
        if (entries[0].m_nFlags != kFlagInitialMain)
        {
            int32 foundIdx = 0;
            while (true)
            {
                ++foundIdx;
                if (foundIdx > m_nNumScreens)
                {
                    m_nCurrentScreen = 0;
                    break;
                }
                if (entries[foundIdx].m_nFlags == kFlagInitialMain)
                {
                    m_nCurrentScreen = foundIdx;
                    break;
                }
            }
        }

        if (randomScreen)
        {
            // 0x005AFB70: QPC/timeGetTime zamanlayıcısı (dump kesik); 0x00D0D208: CRT srand (_getptd()->_holdrand)
            const uint32 seed = Core::Hook::Call<uint32>(0x005AFB70);
            Core::Hook::Call<void>(0x00D0D208, seed);

            const int32 minIdx = (m_nCurrentScreen <= 0) ? 0 : (m_nCurrentScreen - 1);
            const int32 maxIdx = m_nNumScreens - 1;
            const uint16 rnd = static_cast<uint16>(Core::GameCRT::Rand());
            m_nCurrentScreen = minIdx + static_cast<int32>(static_cast<float>(rnd) * (1.0f / 32768.0f) * static_cast<float>(maxIdx - minIdx));
            if (m_nCurrentScreen >= m_nNumScreens)
                AdvanceScreen(true, false);
        }

        result = ResetScreenAnimations();
        m_fTimer = 0.0f;
    }
    else
    {
        ++m_nCurrentScreen;
        m_fTimer = 0.0f;
    }
    return result;
}

// 0x423E40
int32 __cdecl CLoadingScreens::LoadActiveScreenDat()
{
    // 0x007B4270: alt çağrı sub_7B4110 açılmamış; 0x00424140: loadingscreens.dat parser (dump kesik)
    const uint8 isEp = Core::Hook::CallMethod<uint8>(0x007B4270, reinterpret_cast<void*>(Core::Rebase(0x10F47E0)));
    return Core::Hook::Call<int32>(0x00424140, isEp);
}

// 0x423E60
bool __cdecl CLoadingScreens::LoadLoadingScreenTxds()
{
    bool loadedEpisodeTxd = false;
    const uint32 hash = CModelInfo::HashString("LOADINGSCREENS");
    const int32 txdSlot = CTxdStore::FindTxdSlotByHash(hash);

    if (m_bUseEpisodeTxds)
    {
        const auto* epMgr = Core::StaticRef<const EpisodeManager*>(0x19AB8F0);
        if (epMgr)
        {
            for (uint16 i = 0; i < epMgr->m_nCount; ++i)
            {
                const EpisodeContentEntry& entry = epMgr->m_pEntries[i];
                if (entry.m_bEnabled)
                {
                    const char* txdPath = m_bIsInitialLoad ? entry.m_szInitialLoadingTxd : entry.m_szIngameLoadingTxd;
                    if (*txdPath)
                    {
                        CTxdStore::LoadTxd(txdSlot, txdPath);
                        loadedEpisodeTxd = true;
                    }
                }
            }
        }
    }

    bool ok = true;
    if (!loadedEpisodeTxd)
    {
        if (m_bIsInitialLoad)
        {
            CTxdStore::LoadTxd(txdSlot, "platform:/textures/loadingscreens");
        }
        else
        {
            CTxdStore::LoadTxd(txdSlot, "platform:/textures/loadingscreens_ingame");
            if (m_bUseEpisodeTxds)
                ok = (Core::StaticRef<void*>(0x19AB8F0) == nullptr);
        }
    }

    auto* pool = CTxdStore::ms_pTxdPool;
    if (!m_bIsInitialLoad)
    {
        if (TxdDef* def = pool->GetAt(txdSlot))
            ++def->m_nRefCount;
    }

    if (TxdDef* def = pool->GetAt(txdSlot))
        ms_pDictionary = def->m_pDictionary;
    else
        ms_pDictionary = nullptr;

    return ok;
}

// 0x423FA0
void __cdecl CLoadingScreens::Shutdown(bool force)
{
    if (!force && !m_bIsInitialized)
        return;

    m_bLoadingActive = 0;
    // 0x007BD9F0 / 0x007BC2C0: yükleme/render thread ve semafor senkronizasyonu (derin alt sistem)
    Core::Hook::CallMethod<void>(0x007BD9F0, reinterpret_cast<void*>(Core::Rebase(0x10F8B00)));
    Core::Hook::CallMethod<void>(0x007BC2C0, reinterpret_cast<void*>(Core::Rebase(0x10F8B00)), 0);
    CTxdStore::SetCurrentTxd(-1);
    const uint32 hash = CModelInfo::HashString("LOADINGSCREENS");
    const int32 txdSlot = CTxdStore::FindTxdSlotByHash(hash);
    if (!m_bIsInitialLoad)
        CTxdStore::RemoveRef(txdSlot);
    CTxdStore::RemoveTxdSlot(txdSlot);
    ms_pDictionary = nullptr;
    if (m_bIsInitialLoad)
    {
        // 0x00850020: alt çağrı sub_84F570 pakette açılmadığı için korundu
        Core::Hook::Call<void>(0x00850020);
    }
    m_bIsInitialized = 0;
}

// 0x4240A0
uint8 __cdecl CLoadingScreens::IsInitialized()
{
    return m_bIsInitialized;
}

// 0x4240B0
int32 __cdecl CLoadingScreens::StopLoading()
{
    m_bUnk25D = 0;
    m_bUnk25C = 1;
    // 0x007BC2C0 / 0x007B57B0 / 0x007FAD40: yükleme iş parçacığı, dil/kayıt defteri ve font yeniden yükleme (dump kesik)
    Core::Hook::CallMethod<void>(0x007BC2C0, reinterpret_cast<void*>(Core::Rebase(0x10F8B00)), 0);
    Core::Hook::CallMethod<void>(0x007B57B0, reinterpret_cast<void*>(Core::Rebase(0x10F4CE8)), 0);
    return Core::Hook::Call<int32>(0x007FAD40);
}
