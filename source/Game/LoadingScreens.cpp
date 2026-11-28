#include "StdInc.h"
#include "Game/LoadingScreens.h"
#include "Game/TxdStore.h"
#include "Game/ModelInfo.h"
#include "Core/Hook.h"
#include "Core/Log.h"

namespace
{
    constexpr int32 kFlagNormal      = 0;
    constexpr int32 kFlagLegal       = 1;
    constexpr int32 kFlagLegal2      = 2;
    constexpr int32 kFlagStartIntro  = 3;
    constexpr int32 kFlagEndIntro    = 4;
    constexpr int32 kFlagInitialMain = 6;
    constexpr int32 kScreenStrideDwords = 100;

    inline int32* GetScreenDurations()
    {
        return reinterpret_cast<int32*>(Core::Rebase(0x18A8F40));
    }

    inline int32* GetScreenFlags()
    {
        return reinterpret_cast<int32*>(Core::Rebase(0x18A8F48));
    }

    inline int32* GetAnimBase()
    {
        return reinterpret_cast<int32*>(Core::Rebase(0x18A8FA0));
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

    if (count > 0)
    {
        int32* base = GetAnimBase();
        for (int32 i = 0; i < count; ++i)
        {
            int32* cur = base;
            for (int32 j = 0; j < 4; ++j)
            {
                cur[0] = cur[-8];
                cur[1] = cur[-7];
                cur[2] = cur[-4];
                cur[3] = cur[-3];
                cur[-10] = 0;
                cur[-9] = 0;
                cur += 24;
            }
            result = cur;
            base += kScreenStrideDwords;
        }
    }

    if (ms_bSkipIntroLogos && m_bIsInitialLoad && count > 0)
    {
        int32* flags = GetScreenFlags();
        int32* durations = GetScreenDurations();

        const int32 curIdx = m_nCurrentScreen;
        if (curIdx >= 0 && curIdx < count)
        {
            const int32 curFlag = flags[kScreenStrideDwords * curIdx];
            if (curFlag == kFlagLegal || curFlag == kFlagLegal2 ||
                curFlag == kFlagStartIntro || curFlag == kFlagEndIntro)
            {
                for (int32 i = 0; i < count; ++i)
                {
                    const int32 f = flags[kScreenStrideDwords * i];
                    if (f == kFlagLegal || f == kFlagLegal2 ||
                        f == kFlagStartIntro || f == kFlagEndIntro)
                    {
                        durations[kScreenStrideDwords * i] = 0;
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
        int32 foundIdx = 0;
        m_nCurrentScreen = 0;
        int32* flags = GetScreenFlags();
        if (flags[0] != kFlagInitialMain)
        {
            int32* cur = flags;
            while (true)
            {
                ++foundIdx;
                cur += kScreenStrideDwords;
                if (foundIdx > m_nNumScreens)
                {
                    m_nCurrentScreen = 0;
                    break;
                }
                if (*cur == kFlagInitialMain)
                {
                    m_nCurrentScreen = foundIdx;
                    break;
                }
            }
        }

        if (randomScreen)
        {
            const uint32 seed = Core::Hook::Call<uint32>(0x5AFB70);
            Core::Hook::Call<void>(0xD0D208, seed); // srand
            const int32 minIdx = (m_nCurrentScreen <= 0) ? 0 : (m_nCurrentScreen - 1);
            const int32 maxIdx = m_nNumScreens - 1;
            const uint16 rnd = static_cast<uint16>(Core::Hook::Call<int32>(0xD0D21A)); // rand
            m_nCurrentScreen = minIdx + static_cast<int32>(static_cast<float>(rnd) * 0.000030517578f * static_cast<float>(maxIdx - minIdx));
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
    const uint8 isEp = Core::Hook::CallMethod<uint8>(0x7B4270, reinterpret_cast<void*>(Core::Rebase(0x10F47E0)));
    return Core::Hook::Call<int32>(0x424140, isEp);
}

// 0x423E60
bool __cdecl CLoadingScreens::LoadLoadingScreenTxds()
{
    bool loadedEpisodeTxd = false;
    const uint32 hash = CModelInfo::HashString("LOADINGSCREENS");
    const int32 txdSlot = CTxdStore::FindTxdSlotByHash(hash);

    if (Core::StaticRef<uint8>(0x18A8260))
    {
        const uint8* epMgr = Core::StaticRef<const uint8*>(0x19AB8F0);
        if (epMgr)
        {
            const uint16 count = *reinterpret_cast<const uint16*>(epMgr + 328);
            const uint8* entries = *reinterpret_cast<const uint8* const*>(epMgr + 324);
            for (uint16 i = 0; i < count; ++i)
            {
                const uint8* entry = entries + static_cast<size_t>(i) * 556;
                if (entry[549])
                {
                    const char* txdPath = reinterpret_cast<const char*>(m_bIsInitialLoad ? (entry + 228) : (entry + 356));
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
            if (Core::StaticRef<uint8>(0x18A8260))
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
        Core::StaticRef<pgDictionaryBase*>(0x17243D4) = def->m_pDictionary;
    else
        Core::StaticRef<pgDictionaryBase*>(0x17243D4) = nullptr;

    return ok;
}

// 0x423FA0
void __cdecl CLoadingScreens::Shutdown(bool force)
{
    if (!force && !Core::StaticRef<uint8>(0x18A823A))
        return;

    Core::StaticRef<uint8>(0x18A823B) = 0;
    Core::Hook::CallMethod<void>(0x7BD9F0, reinterpret_cast<void*>(Core::Rebase(0x10F8B00)));
    Core::Hook::CallMethod<void>(0x7BC2C0, reinterpret_cast<void*>(Core::Rebase(0x10F8B00)), 0);
    CTxdStore::SetCurrentTxd(-1);
    const uint32 hash = CModelInfo::HashString("LOADINGSCREENS");
    const int32 txdSlot = CTxdStore::FindTxdSlotByHash(hash);
    if (!m_bIsInitialLoad)
        CTxdStore::RemoveRef(txdSlot);
    CTxdStore::RemoveTxdSlot(txdSlot);
    Core::StaticRef<void*>(0x17243D4) = nullptr;
    if (m_bIsInitialLoad)
        Core::Hook::Call<void>(0x850020);
    Core::StaticRef<uint8>(0x18A823A) = 0;
}

// 0x4240A0
uint8 __cdecl CLoadingScreens::IsInitialized()
{
    return Core::StaticRef<uint8>(0x18A823A);
}

// 0x4240B0
int32 __cdecl CLoadingScreens::StopLoading()
{
    Core::StaticRef<uint8>(0x18A825D) = 0;
    Core::StaticRef<uint8>(0x18A825C) = 1;
    Core::Hook::CallMethod<void>(0x7BC2C0, reinterpret_cast<void*>(Core::Rebase(0x10F8B00)), 0);
    Core::Hook::CallMethod<void>(0x7B57B0, reinterpret_cast<void*>(Core::Rebase(0x10F4CE8)), 0);
    return Core::Hook::Call<int32>(0x7FAD40);
}
