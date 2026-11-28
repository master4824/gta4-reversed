#include "StdInc.h"
#include "Game/AnimPlayer.h"
#include <cmath>

namespace
{
    constexpr float kFps       = 30.0f;
    constexpr float kInvFps    = 0.033333335f; // 1.0f / 30.0f
    constexpr float kHalfPi    = 1.5707964f;
    constexpr float kPi        = 3.1415927f;
    constexpr float kThreeHalfPi = 4.712389f;
    constexpr float kTwoPi     = 6.2831855f;
    constexpr double kTwoPiD   = 6.283185482025146;

    inline uintptr_t PtrAt(const void* base, size_t offset)
    {
        return *reinterpret_cast<const uintptr_t*>(reinterpret_cast<const uint8_t*>(base) + offset);
    }

    inline uintptr_t PtrAt(uintptr_t base, size_t offset)
    {
        return PtrAt(reinterpret_cast<const void*>(base), offset);
    }

    template <typename T>
    inline T& Field(void* base, size_t offset)
    {
        return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(base) + offset);
    }

    inline uint32_t EvaluateTrackFrame(const crAnimTrack* track, float frame)
    {
        float f = frame - 0.5f;
        if (f < 0.0f)
            f = 0.0f;
        const int32_t chunkFrames = track->m_nChunkFrames;
        const int32_t lastChunk = static_cast<int32_t>(track->m_nNumChunks) - 1;
        int32_t chunkIdx = static_cast<int32_t>(f / static_cast<float>(chunkFrames));
        if (chunkIdx >= lastChunk)
            chunkIdx = lastChunk;

        void* chunk = track->m_ppChunks[chunkIdx];
        void* channel = reinterpret_cast<void**>(chunk)[1];
        using EvalFn = void(__thiscall*)(void*, float, uint32_t*);
        uint32_t outVal = 0;
        reinterpret_cast<EvalFn>(PtrAt(PtrAt(channel, 0), 0x14))(
            channel, f - static_cast<float>(chunkIdx * chunkFrames), &outVal);
        return outVal;
    }

    inline crAnimation* GetBoundAnim(const CAnimPlayer* player)
    {
        return (player->m_nAnimState == 1) ? player->m_pAnimation : nullptr;
    }

    inline float FrameToNormalizedPhase(float frame, float duration)
    {
        return (duration > 0.0f) ? ((frame * kInvFps) / duration) : 0.0f;
    }

    inline void CleanUpOldEntityRef(CEntity* ent, CEntity** ppRef)
    {
        Core::Hook::CallMethod<void>(0x009E6580, ent, ppRef);
    }

    inline void RegisterEntityRef(CEntity* ent, CEntity** ppRef)
    {
        Core::Hook::CallMethod<void>(0x009E6550, ent, ppRef);
    }

    inline void nullsub_9(CAnimPlayer*, void*) {}
}

// ============================================================================
// crAnimation & CGenericPool
// ============================================================================

// 0x00A4C250
float crAnimation::ConvertFrameToPhase(float frame)
{
    return (m_fDuration > 0.0f) ? ((frame * kInvFps) / m_fDuration) : 0.0f;
}

// 0x00A4C560
void* CGenericPool::GetAt(int32_t handle)
{
    const int32_t slot = handle >> 8;
    if (m_pFlags[slot] == static_cast<uint8_t>(handle))
        return m_pStorage + slot * m_nElemSize;
    return nullptr;
}

// ============================================================================
// CAnimWrapperPool (0x00A4C020, 0x00A4C0B0)
// ============================================================================

// 0x00A4C020
void* CAnimWrapperPool::Allocate(CEntity* entity, int32_t param)
{
    uint32_t& spinLock = Core::StaticRef<uint32_t>(0x01660CB0);
    Core::Hook::Call<void>(0x00524F30, &spinLock);

    void* item = Core::Hook::CallMethod<void*>(0x00A4BFC0, this);
    if (!item)
    {
        Core::Hook::CallMethod<void>(0x00AC18C0, &Core::StaticRef<uint8_t>(0x011DC448));
        item = Core::Hook::CallMethod<void*>(0x00A4BFC0, this);
        if (!item)
        {
            spinLock = 0;
            return nullptr;
        }
    }

    Core::Hook::CallMethod<void>(0x00A4BC20, item, param);
    if (entity)
    {
        const uint32_t entType = (Field<uint32_t>(entity, 0x28) >> 6) & 0x0F;
        if (entType == 1 || entType == 5)
            Core::Hook::CallMethod<void>(0x00A4BC60, item, entity);
    }
    spinLock = 0;
    return item;
}

// 0x00A4C0B0 (__thiscall, Hex-Rays __stdcall hatası düzeltildi)
void CAnimWrapperPool::Free(void* item)
{
    uint32_t& spinLock = Core::StaticRef<uint32_t>(0x01660CB0);
    Core::Hook::Call<void>(0x00524F30, &spinLock);

    Core::Hook::CallMethod<void>(0x00A4BC80, item);
    Core::Hook::CallMethod<void>(0x00A4BC30, item);
    Core::Hook::CallMethod<void>(0x00A4BFF0, this, item);
    spinLock = 0;
}

// ============================================================================
// CAnimPlayer
// ============================================================================

// 0x00A4C280
void CAnimPlayer::Reset()
{
    m_fManualBlendDelta = -1.0f;
    m_fManualPhaseDelta = -1.0f;
    m_fLoopStart1 = 0.0f;
    m_fLoopStart2 = 0.0f;
    m_fUnk34 = 0.0f;
    m_fUnk38 = 0.0f;
    m_fCurrentPhase = 0.0f;
    m_fPrevPhase = 0.0f;
    m_fBlendTarget = 0.0f;
    m_fBlendRate = 0.0f;
    m_nFlags = 0;
    m_nUnk08 = 0;
    m_nAnimId = -1;
    m_nAnimGroupId = -1;
    m_nAnimDictIndex = -1;
    m_nAnimHash = 0;
    m_nCallbackType = 0;
    m_pfnCallback = &nullsub_9;
    m_pCallbackData = nullptr;
    m_nCallbackEntityHandle = -1;
    m_nEventFlags = 0;
    m_fLoopEnd1 = 1.0f;
    m_fLoopEnd2 = 1.0f;
    m_nTrack131Value = 0;
    m_nUnk48 = 0;
    m_nPlayFlags = 0;
    m_fSpeed = 1.0f;
    m_fBlendWeight = 1.0f;
    m_nAnimState = 0;
    m_fBlendOutDelta = -4.0f;
}

// 0x00A4C330 (LTCG ECX koruma thunk'ı aşağıda)
void CAnimPlayer::SetCallback(int32_t type, AnimCallbackFn fn, void* data)
{
    m_pfnCallback = fn;
    m_pCallbackData = data;
    m_nCallbackType = (data != nullptr) ? type : 0;
}

// 0x00A4C350
void CAnimPlayer::ClearCallback(int32_t /*unused*/)
{
    SetCallback(0, &nullsub_9, nullptr);
}

// 0x00A4C370
bool CAnimPlayer::HasTrack(uint8_t trackId)
{
    if (m_nAnimState == 1 && m_pAnimation)
        return Core::Hook::CallMethod<void*>(0x0058ABB0, m_pAnimation, trackId, 0) != nullptr;
    return false;
}

// 0x00A4C3A0
void CAnimPlayer::SetManualPhaseDelta(float delta)
{
    m_fManualPhaseDelta = delta;
}

// 0x00A4C3B0 (slot 1)
float CAnimPlayer::GetBlendDelta_Impl()
{
    if (m_fManualBlendDelta == -1.0f)
        return m_fBlendRate * Core::StaticRef<float>(0x011DDE7C);
    return m_fManualBlendDelta;
}

// 0x00A4C3E0
float CAnimPlayer::GetCurrentTime()
{
    crAnimation* anim = GetBoundAnim(this);
    return anim->m_fDuration * m_fCurrentPhase;
}

// 0x00A4C410
float CAnimPlayer::GetTimeDelta()
{
    crAnimation* anim = GetBoundAnim(this);
    using GetPhaseDeltaFn = float(__thiscall*)(CAnimPlayer*);
    const float phaseDelta = reinterpret_cast<GetPhaseDeltaFn>(PtrAt(m_vftable, 0x08))(this);
    return phaseDelta * anim->m_fDuration;
}

// 0x00A4C450
float CAnimPlayer::GetDuration()
{
    crAnimation* anim = GetBoundAnim(this);
    return anim->m_fDuration;
}

// 0x00A4C470
void CAnimPlayer::SetBlendWeight(float weight)
{
    m_fBlendWeight = weight;
}

// 0x00A4C480
uint8_t CAnimPlayer::Start()
{
    m_nFlags |= 0x10u;
    const float initPhase = (m_fSpeed < 0.0f) ? 1.0f : 0.0f;
    m_nPlayFlags &= ~0x02u;
    m_fCurrentPhase = initPhase;
    m_fPrevPhase = initPhase;
    if (m_nAnimState == 1)
        m_nPlayFlags |= 0x01u;
    return 1;
}

// 0x00A4C4C0 (LTCG ECX/EDX koruma thunk'ı aşağıda)
void CAnimPlayer::Stop()
{
    if (m_nAnimState != 0)
        m_nPlayFlags &= ~0x01u;
}

// 0x00A4C4D0 (LTCG ECX/EDX koruma thunk'ı aşağıda)
void CAnimPlayer::SetAnimation(crAnimation* anim)
{
    m_nAnimState = 1;
    m_pAnimation = anim;
}

// 0x00A4C4E0
bool CAnimPlayer::IsMoverTrackActive()
{
    if ((m_nFlags & 0x200000) == 0)
    {
        crAnimation* anim = GetBoundAnim(this);
        if ((anim->m_nFlags06 & 0x10) != 0 && (m_nFlags & 0x20000) == 0)
        {
            const uint32_t low = m_nFlags & 0x0F;
            if (low == 0 || Core::Hook::Call<uint8_t>(0x00A4BBA0, low, 0))
                return true;
        }
    }
    return (m_nFlags & (0x200 | 0x400 | 0x800 | 0x1000)) != 0;
}

// 0x00A4C590
void CAnimPlayer::CacheLoopingEvents(crAnimation* anim)
{
    if (!anim || (m_nPlayFlags & 0x80) != 0)
        return;

    m_nPlayFlags |= 0x80u;
    crAnimTrack* track = Core::Hook::CallMethod<crAnimTrack*>(0x0058ABB0, anim, 0x80, 0);
    if (!track)
        return;

    const int32_t numFrames = static_cast<int32_t>(anim->m_fDuration * kFps + 1.0f);
    for (int32_t i = 0; i < numFrames; ++i)
    {
        const float f = static_cast<float>(i);
        const uint32_t ev = EvaluateTrackFrame(track, f);
        if (ev & 1)
            m_fLoopStart1 = FrameToNormalizedPhase(f, anim->m_fDuration);
        if (ev & 4)
            m_fLoopStart2 = FrameToNormalizedPhase(f, anim->m_fDuration);
        if (ev & 2)
        {
            float p = FrameToNormalizedPhase(f, anim->m_fDuration);
            if (p < 0.0f) p = 0.0f;
            else if (p > 1.0f) p = 1.0f;
            m_fLoopEnd1 = p;
        }
        if (ev & 8)
        {
            float p = FrameToNormalizedPhase(f, anim->m_fDuration);
            if (p < 0.0f) p = 0.0f;
            else if (p > 1.0f) p = 1.0f;
            m_fLoopEnd2 = p;
        }
    }
}

// 0x00A4C770
uint32_t CAnimPlayer::GetEventsInRange(float startPhase, float endPhase)
{
    crAnimation* anim = GetBoundAnim(this);
    if (!anim)
        return 0;
    crAnimTrack* track = Core::Hook::CallMethod<crAnimTrack*>(0x0058ABB0, anim, 0x80, 0);
    if (!track)
        return 0;

    const int32_t numFrames = static_cast<int32_t>(anim->m_fDuration * kFps + 1.0f);
    const float startF = anim->m_fDuration * startPhase * kFps;
    const float endF   = anim->m_fDuration * endPhase * kFps;

    uint32_t accum = 0;
    for (int32_t i = 0; i < numFrames; ++i)
    {
        const float f = static_cast<float>(i);
        if (f >= startF && f <= endF)
            accum |= EvaluateTrackFrame(track, f);
    }
    return accum;
}

// 0x00A4C8F0
uint8_t CAnimPlayer::FindEventTimeInRange(uint32_t mask, float* outPhase, float startPhase, float endPhase)
{
    crAnimation* anim = GetBoundAnim(this);
    if (!anim)
        return 0;
    crAnimTrack* track = Core::Hook::CallMethod<crAnimTrack*>(0x0058ABB0, anim, 0x80, 0);
    if (!track)
        return 0;

    const int32_t numFrames = static_cast<int32_t>(anim->m_fDuration * kFps + 1.0f);
    const float startF = anim->m_fDuration * startPhase * kFps;
    const float endF   = anim->m_fDuration * endPhase * kFps;

    for (int32_t i = 0; i < numFrames; ++i)
    {
        const float f = static_cast<float>(i);
        if (f >= startF && f <= endF)
        {
            if ((EvaluateTrackFrame(track, f) & mask) != 0)
            {
                *outPhase = FrameToNormalizedPhase(f, anim->m_fDuration);
                return 1;
            }
        }
    }
    return 0;
}

// 0x00A4CAC0
int32_t CAnimPlayer::CountEventsInRange(uint32_t mask, float startPhase, float endPhase)
{
    crAnimation* anim = GetBoundAnim(this);
    if (!anim)
        return 0;
    crAnimTrack* track = Core::Hook::CallMethod<crAnimTrack*>(0x0058ABB0, anim, 0x80, 0);
    if (!track)
        return 0;

    const int32_t numFrames = static_cast<int32_t>(anim->m_fDuration * kFps + 1.0f);
    const float startF = anim->m_fDuration * startPhase * kFps;
    const float endF   = anim->m_fDuration * endPhase * kFps;

    int32_t count = 0;
    for (int32_t i = 0; i < numFrames; ++i)
    {
        const float f = static_cast<float>(i);
        if (f >= startF && f <= endF && (EvaluateTrackFrame(track, f) & mask) != 0)
            ++count;
    }
    return count;
}

// 0x00A4CC60
void CAnimPlayer::UpdateTrack134(float prevPhase, float curPhase)
{
    m_nTrack134Value = 0;
    crAnimation* anim = GetBoundAnim(this);
    if ((anim->m_nTrackMask & 0x40) == 0)
        return;

    crAnimTrack* track = Core::Hook::CallMethod<crAnimTrack*>(0x0058ABB0, anim, 0x86, 0);
    if (!track)
        return;

    const float startF = anim->m_fDuration * prevPhase * kFps;
    const float endF   = anim->m_fDuration * curPhase * kFps;

    auto scanSpan = [&](float fromF, float toF) {
        const float lastF = std::floor(toF);
        for (float f = std::floor(fromF) + 1.0f; f <= lastF; f += 1.0f)
        {
            const uint32_t val = EvaluateTrackFrame(track, f);
            if (val != 0)
                m_nTrack134Value = val;
        }
    };

    if (curPhase > prevPhase)
    {
        scanSpan(startF, endF);
    }
    else
    {
        scanSpan(startF, anim->m_fDuration * kFps);
        scanSpan(0.0f, endF);
    }
}

// 0x00A4D070
void CAnimPlayer::UpdateTrack135(float prevPhase, float curPhase)
{
    m_nTrack135Value = 0;
    crAnimation* anim = GetBoundAnim(this);
    if ((anim->m_nTrackMask & 0x80) == 0)
        return;

    crAnimTrack* track = Core::Hook::CallMethod<crAnimTrack*>(0x0058ABB0, anim, 0x87, 0);
    if (!track)
        return;

    const float startF = anim->m_fDuration * prevPhase * kFps;
    const float endF   = anim->m_fDuration * curPhase * kFps;

    auto scanSpan = [&](float fromF, float toF) {
        const float lastF = std::floor(toF);
        for (float f = std::floor(fromF) + 1.0f; f <= lastF; f += 1.0f)
        {
            const uint32_t val = EvaluateTrackFrame(track, f);
            if (val != 0)
                m_nTrack135Value = val;
        }
    };

    if (curPhase > prevPhase)
    {
        scanSpan(startF, endF);
    }
    else
    {
        scanSpan(startF, anim->m_fDuration * kFps);
        scanSpan(0.0f, endF);
    }
}

// 0x00A4D480
void CAnimPlayer::UpdateTrack131(float prevPhase, float curPhase)
{
    m_nTrack131Value = 0;
    crAnimation* anim = GetBoundAnim(this);
    crAnimTrack* track = Core::Hook::CallMethod<crAnimTrack*>(0x0058ABB0, anim, 0x83, 0);
    if (!track)
        return;

    const float startF = anim->m_fDuration * prevPhase * kFps;
    const float endF   = anim->m_fDuration * curPhase * kFps;
    for (float f = std::floor(startF) + 1.0f; f < endF; f += 1.0f)
    {
        const uint32_t val = EvaluateTrackFrame(track, f);
        if (val != 0)
            m_nTrack131Value = val;
    }
}

// 0x00A4D5F0
void CAnimPlayer::TriggerCallback()
{
    if (m_nCallbackType == 1 || m_nCallbackType == 2)
    {
        if (m_nCallbackEntityHandle == -1
            || Core::StaticRef<CGenericPool*>(0x0164B01C)->GetAt(m_nCallbackEntityHandle) != nullptr)
        {
            m_pfnCallback(this, m_pCallbackData);
        }
        SetCallback(m_nCallbackType == 2 ? 2 : 1, &nullsub_9, nullptr);
    }
}

// 0x00A4D660
void CAnimPlayer::Terminate()
{
    TriggerCallback();
    m_nAnimState = 0;
}

// 0x00A4D670 (slot 2)
float CAnimPlayer::GetPhaseDelta_Impl()
{
    if (m_fManualPhaseDelta != -1.0f)
        return m_fManualPhaseDelta;

    float frames = (m_pAnimation->m_fDuration * kFps + 1.0f) - 1.0f;
    if (frames < 1.0f)
        frames = 1.0f;
    return (kFps / frames) * m_fSpeed * Core::StaticRef<float>(0x011DDE7C);
}

// 0x00A4D6E0 (LTCG ECX koruma thunk'ı aşağıda)
void CAnimPlayer::SetCurrentPhase(float phase)
{
    if (phase < 0.0f)
        phase = 0.0f;
    else if (phase > 1.0f)
        phase = 1.0f;
    m_fCurrentPhase = phase;
    m_fPrevPhase = phase;
}

// 0x00A4D710
float CAnimPlayer::GetRawBlendRate()
{
    if ((m_nPlayFlags & 0x20) != 0 && (m_fBlendTarget == 1.0f || m_fBlendTarget == 0.0f))
        return m_fBlendRate;
    return 0.0f;
}

// 0x00A4D750
void CAnimPlayer::UpdatePhase()
{
    m_nPlayFlags &= ~0x04u;
    m_fPrevPhase = m_fCurrentPhase;

    if ((m_nPlayFlags & 0x01) == 0 || (m_nPlayFlags & 0x02) != 0)
        return;

    if (m_nAnimState == 1)
    {
        using GetPhaseDeltaFn = float(__thiscall*)(CAnimPlayer*);
        const float nextPhase = reinterpret_cast<GetPhaseDeltaFn>(PtrAt(m_vftable, 0x08))(this) + m_fCurrentPhase;
        m_fCurrentPhase = nextPhase;

        if (nextPhase >= 1.0f)
        {
            m_nPlayFlags |= 0x04u;
            if ((m_nPlayFlags & 0x08) != 0)
            {
                float intPart = 0.0f;
                m_fCurrentPhase = Core::Hook::Call<float>(0x008ADD90, nextPhase, &intPart);
            }
            else
            {
                m_fCurrentPhase = 1.0f;
                if ((m_nPlayFlags & 0x10) != 0)
                    m_fPrevPhase = 1.0f;
                else
                    Stop();
            }
        }
        else if (nextPhase < 0.0f)
        {
            m_nPlayFlags |= 0x04u;
            if ((m_nPlayFlags & 0x08) != 0)
            {
                m_fCurrentPhase = static_cast<float>(std::fmod(static_cast<double>(nextPhase) + 100.0, 1.0));
            }
            else
            {
                m_fCurrentPhase = 0.0f;
                if ((m_nPlayFlags & 0x10) != 0)
                    m_fPrevPhase = 0.0f;
                else
                    Stop();
            }
        }
    }

    if (m_fPrevPhase > m_fCurrentPhase)
        m_fPrevPhase = 0.0f;
}

// 0x00A4D840
uint8_t CAnimPlayer::SetAnimAndPlay(crAnimation* anim, uint8_t bLoop)
{
    if (m_nAnimState != 0)
        Stop();

    m_nPlayFlags = 0;
    m_fCurrentPhase = 0.0f;
    m_fPrevPhase = 0.0f;
    m_fSpeed = 1.0f;
    m_fBlendWeight = 1.0f;
    m_fBlendTarget = 0.0f;
    m_fBlendRate = 0.0f;
    m_nAnimState = 0;

    SetAnimation(anim);
    m_nPlayFlags |= 0x01u;
    if (bLoop)
        m_nPlayFlags |= 0x08u;
    else
        m_nPlayFlags &= ~0x08u;
    return 1;
}

// 0x00A4D8C0
void CAnimPlayer::SetBlendTarget(float targetWeight, float rate)
{
    m_nPlayFlags |= 0x20u;
    m_fBlendTarget = targetWeight;
    m_fBlendRate = (rate > 0.001f) ? rate : 0.001f;
}

// 0x00A4D8F0
void CAnimPlayer::ApplyToMotionTree(void* node)
{
    Core::Hook::CallMethod<void>(0x00CBA1F0, node, &m_pAnimation);
    Core::Hook::CallMethod<void>(0x0053BDA0, node, &m_nUnk48);
}

// 0x00A4D920
CAnimPlayer* CAnimPlayer::Ctor()
{
    // Not: crmtObserverPooledObject vtable adresi pakette sembolik olarak geçtiği için
    // uydurma adres yazmadan orijinale delege edilir.
    return Core::Hook::CallMethod<CAnimPlayer*>(0x00A4D920, this);
}

// 0x00A4D980
void CAnimPlayer::Dtor()
{
    m_vftable = Core::Rebase(0x00D8ACB8);
    if (m_nAnimDictIndex != -1)
        Core::Hook::Call<void>(0x009C0A70, m_nAnimDictIndex);
    if (m_pObserver)
    {
        using ReleaseFn = void(__thiscall*)(void*);
        reinterpret_cast<ReleaseFn>(PtrAt(PtrAt(m_pObserver, 0), 0x08))(m_pObserver);
        m_pObserver = nullptr;
    }
}

// 0x00A4D9C0
void CAnimPlayer::UpdateBlend()
{
    if ((m_nFlags & 0x400000) != 0)
    {
        m_nFlags &= ~0x400000u;
    }
    else if ((m_nPlayFlags & 0x20) != 0)
    {
        using GetBlendDeltaFn = float(__thiscall*)(CAnimPlayer*);
        const float step = reinterpret_cast<GetBlendDeltaFn>(PtrAt(m_vftable, 0x04))(this);
        const float diff = m_fBlendTarget - m_fBlendWeight;
        const float absDiff = (diff >= 0.0f) ? diff : -diff;

        if (step >= absDiff)
        {
            SetBlendWeight(m_fBlendTarget);
            m_nPlayFlags &= ~0x20u;
        }
        else
        {
            const float sign = (diff < 0.0f) ? -1.0f : ((diff == 0.0f) ? 0.0f : 1.0f);
            float nextW = m_fBlendWeight + sign * step;
            if (nextW < 0.0f)
                nextW = 0.0f;
            SetBlendWeight(nextW);
        }
    }

    if (m_fBlendWeight <= 0.0f)
    {
        SetBlendWeight(0.0f);
        if ((m_nPlayFlags & 0x20) == 0 && (m_nFlags & 0x4000) != 0)
        {
            TriggerCallback();
            Terminate();
        }
    }
}

// 0x00A4DB40
void CAnimPlayer::SetCurrentTime(float timeSec)
{
    crAnimation* anim = GetBoundAnim(this);
    SetCurrentPhase(timeSec / anim->m_fDuration);
}

// 0x00A4DB70
float CAnimPlayer::GetSignedBlendRate()
{
    if ((m_nPlayFlags & 0x20) != 0)
    {
        if (m_fBlendTarget == 1.0f)
            return GetRawBlendRate();
        if (m_fBlendTarget == 0.0f)
            return -GetRawBlendRate();
    }
    return 0.0f;
}

// 0x00A4DBC0
void CAnimPlayer::BlendToTarget(float signedRate)
{
    if (signedRate > 0.0f)
    {
        if (m_fBlendWeight < 1.0f || signedRate > GetSignedBlendRate())
            SetBlendTarget(1.0f, signedRate);
    }
    else if (signedRate < 0.0f)
    {
        if (m_fBlendWeight > 0.0f || GetSignedBlendRate() > signedRate)
            SetBlendTarget(0.0f, -signedRate);
    }
    else
    {
        m_nPlayFlags &= ~0x20u;
    }
}

// 0x00A4DC50 (slot 0)
CAnimPlayer* CAnimPlayer::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Dtor();
    if ((flags & 1) != 0)
        Core::Hook::Call<void>(0x005B1C10, this);
    return this;
}

// 0x00A4DCA0
uint8_t CAnimPlayer::StartAnim(
    crAnimation* anim,
    int32_t groupId,
    int32_t animId,
    uint32_t flags,
    const char* dictName,
    const char* animName,
    int32_t dictIdx,
    uint32_t animHash)
{
    m_nAnimId = animId;
    m_nAnimGroupId = groupId;
    m_nFlags = flags;

    if (dictIdx != -1)
    {
        m_nAnimDictIndex = dictIdx;
    }
    else if (groupId != -1)
    {
        void* animMgr = Core::StaticRef<void*>(0x01548F88);
        m_nAnimDictIndex = Core::Hook::CallMethod<int32_t>(0x0092F590, animMgr, groupId);
    }
    else if (dictName)
    {
        m_nAnimDictIndex = Core::Hook::Call<int32_t>(0x008631E0, dictName);
    }

    Core::Hook::Call<void>(0x008DA2A0, m_nAnimDictIndex);

    if (animHash != 0xFFFFFFFFu)
    {
        m_nAnimHash = animHash;
    }
    else if (m_nAnimGroupId != -1 && m_nAnimId != -1)
    {
        void* animMgr = Core::StaticRef<void*>(0x01548F88);
        m_nAnimHash = Core::Hook::CallMethod<uint32_t>(0x0092F5B0, animMgr, m_nAnimGroupId, m_nAnimId);
    }
    else if (animName)
    {
        m_nAnimHash = Core::Hook::Call<uint32_t>(0x005B1C30, animName, 0);
    }

    return SetAnimAndPlay(anim, (flags & 0x20) ? 1 : 0);
}

// 0x00A4DD60
void CAnimPlayer::UpdateEvents(float prevPhase, float curPhase)
{
    if (prevPhase < 0.0f) prevPhase = 0.0f;
    else if (prevPhase > 1.0f) prevPhase = 1.0f;

    if (curPhase < 0.0f) curPhase = 0.0f;
    else if (curPhase > 1.0f) curPhase = 1.0f;

    crAnimation* anim = GetBoundAnim(this);
    crAnimTrack* track = Core::Hook::CallMethod<crAnimTrack*>(0x0058ABB0, anim, 0x80, 0);
    if (!track)
        return;

    const float totalFrames = anim->m_fDuration * kFps + 1.0f;
    if ((prevPhase - 0.5f) > curPhase)
        curPhase += 1.0f;

    const float startF = anim->m_fDuration * prevPhase * kFps;
    float targetF      = anim->m_fDuration * curPhase * kFps;
    float curF         = static_cast<float>(static_cast<int32_t>(startF) + 1);
    float endF         = static_cast<float>(static_cast<int32_t>(targetF));

    if (startF > targetF || endF < curF)
        return;

    do
    {
        const uint32_t ev = EvaluateTrackFrame(track, curF);
        m_nEventFlags |= ev;

        const float nextF = curF + 1.0f;
        if (nextF < endF && (ev & 0x10) != 0)
        {
            crAnimation* a1 = Core::Hook::CallMethod<crAnimation*>(0x0085F200, this);
            crAnimation* a2 = Core::Hook::CallMethod<crAnimation*>(0x0085F200, this);
            const float stepSec = a1->m_fDuration / ((a2->m_fDuration * kFps + 1.0f) - 1.0f);
            SetCurrentTime(static_cast<float>(static_cast<int32_t>(curF)) * stepSec + stepSec * 0.1f);
            endF = curF;
        }

        curF = nextF;

        if ((m_nFlags & 0x40) != 0 && (ev & 2) != 0)
        {
            CacheLoopingEvents(m_pAnimation);
            m_nPlayFlags &= ~0x04u;
            crAnimation* a = Core::Hook::CallMethod<crAnimation*>(0x0085F200, this);
            const float newPhase = FrameToNormalizedPhase(targetF, a->m_fDuration) - m_fLoopEnd1 + m_fLoopStart1;
            SetCurrentPhase(newPhase);
            crAnimation* a2 = Core::Hook::CallMethod<crAnimation*>(0x0085F200, this);
            curF = a2->m_fDuration * m_fLoopStart1 * kFps;
            crAnimation* a3 = Core::Hook::CallMethod<crAnimation*>(0x0085F200, this);
            targetF = a3->m_fDuration * newPhase * kFps;
            endF = targetF;
        }
        else if ((m_nFlags & 0x80) != 0 && (ev & 8) != 0)
        {
            CacheLoopingEvents(m_pAnimation);
            m_nPlayFlags &= ~0x04u;
            crAnimation* a = Core::Hook::CallMethod<crAnimation*>(0x0085F200, this);
            const float newPhase = FrameToNormalizedPhase(targetF, a->m_fDuration) - m_fLoopEnd2 + m_fLoopStart2;
            SetCurrentPhase(newPhase);
            crAnimation* a2 = Core::Hook::CallMethod<crAnimation*>(0x0085F200, this);
            curF = a2->m_fDuration * m_fLoopStart2 * kFps;
            crAnimation* a3 = Core::Hook::CallMethod<crAnimation*>(0x0085F200, this);
            targetF = a3->m_fDuration * newPhase * kFps;
            endF = targetF;
        }

        if (curF >= totalFrames && (m_nPlayFlags & 0x08) != 0)
        {
            curPhase -= 1.0f;
            crAnimation* a = Core::Hook::CallMethod<crAnimation*>(0x0085F200, this);
            endF = a->m_fDuration * curPhase * kFps;
            curF = 0.0f;
            targetF = 0.0f;
        }
    } while (endF >= curF);
}

// 0x00A4E190
void CAnimPlayer::Update(CEntity* entity)
{
    m_nEventFlags = 0;
    if ((m_nFlags & 0x20) != 0)
        m_nPlayFlags |= 0x08u;
    else
        m_nPlayFlags = (m_nPlayFlags & ~0x08u) | 0x10u;

    const float prevPhase = m_fCurrentPhase;
    UpdatePhase();
    const float curPhase = m_fCurrentPhase;
    UpdateEvents(prevPhase, curPhase);

    if ((Field<uint32_t>(entity, 0x28) & 0x3C0) == 0xC0)
    {
        using GetAudioFn = void* (__thiscall*)(CEntity*);
        void* audio = reinterpret_cast<GetAudioFn>(PtrAt(PtrAt(entity, 0), 0xD0))(entity);
        const bool audioFlag = (audio != nullptr && (Field<uint8_t>(audio, 0x72) & 8) != 0);
        if (audioFlag || (!Field<uint8_t>(entity, 0x218) && Field<uint8_t>(entity, 0x219)))
        {
            UpdateTrack134(prevPhase, curPhase);
            UpdateTrack135(prevPhase, curPhase);
        }
    }

    UpdateTrack131(prevPhase, curPhase);

    if ((m_nPlayFlags & 0x08) == 0 && (m_nPlayFlags & 0x04) != 0)
    {
        m_nFlags &= ~0x10u;
        if ((m_nFlags & 0x8000) != 0)
        {
            m_nFlags |= 0x4000u;
            BlendToTarget(m_fBlendOutDelta);
        }
        if (m_nCallbackType == 1)
        {
            AnimCallbackFn fn = m_pfnCallback;
            void* data = m_pCallbackData;
            SetCallback(1, &nullsub_9, nullptr);
            if (m_nCallbackEntityHandle == -1
                || Core::StaticRef<CGenericPool*>(0x0164B01C)->GetAt(m_nCallbackEntityHandle) != nullptr)
            {
                fn(this, data);
            }
        }
    }
}

// ============================================================================
// CProjectileTrailEntry & CProjectileTrailManager (0x00A4E800..0x00A4E9E0)
// ============================================================================

// 0x00A4E800
void CProjectileTrailEntry::Reset(CEntity* owner)
{
    m_nActive = 0;
    m_nHeadIndex = 0;
    m_nStartTime = Core::StaticRef<uint32_t>(0x011DDE74);
    if (m_pOwnerEntity)
        CleanUpOldEntityRef(m_pOwnerEntity, &m_pOwnerEntity);
    m_pOwnerEntity = owner;
    if (owner)
        RegisterEntityRef(owner, &m_pOwnerEntity);

    memset(m_abValid, 0, sizeof(m_abValid));
    m_bUnk04 = 0;
    m_pUnkEntity434 = nullptr;
    for (int i = 0; i < 5; ++i)
        m_apHitEntities[i] = nullptr;
}

// 0x00A4E880
void CProjectileTrailEntry::ClearRefs()
{
    memset(m_abValid, 0, sizeof(m_abValid));
    for (int i = 0; i < 5; ++i)
    {
        if (m_apHitEntities[i])
        {
            CleanUpOldEntityRef(m_apHitEntities[i], &m_apHitEntities[i]);
            m_apHitEntities[i] = nullptr;
        }
    }
    if (m_pUnkEntity434)
    {
        CleanUpOldEntityRef(m_pUnkEntity434, &m_pUnkEntity434);
        m_pUnkEntity434 = nullptr;
    }
}

// 0x00A4E8E0
void CProjectileTrailManager::InitAll()
{
    for (int i = 0; i < 3; ++i)
        m_aEntries[i].Reset(nullptr);
}

// 0x00A4E910
void CProjectileTrailManager::ClearActive()
{
    for (int i = 0; i < 3; ++i)
    {
        if (m_aEntries[i].m_nActive)
            m_aEntries[i].ClearRefs();
    }
}

// 0x00A4E9E0
uint8_t CProjectileTrailEntry::TraceSegments(ScanVec4* outPos, ScanVec4* outNorm)
{
    int32_t cur = m_nHeadIndex % 32;
    int32_t prev = cur - 1;
    if (prev < 0)
        prev += 32;

    for (int i = 0; i < 31; ++i)
    {
        if (m_abValid[cur] && m_abValid[prev])
        {
            alignas(16) struct RayResult
            {
                uint32_t unk00[4];
                ScanVec4 hitPos;
                ScanVec4 hitNorm;
                ScanVec4 unk30;
                float    f40, f44;
                uint32_t unk48;
                uint16_t u4C, u4E;
                uint8_t  b50, pad51;
                uint16_t u52;
            } ray = {};

            const float defX = Core::StaticRef<float>(0x018A8C50);
            const float defY = Core::StaticRef<float>(0x018A8C54);
            const float defZ = Core::StaticRef<float>(0x018A8C58);
            ray.hitPos  = { defX, defY, defZ, 0.0f };
            ray.hitNorm = { defX, defY, defZ, 0.0f };
            ray.unk30   = { defX, defY, defZ, 0.0f };
            ray.u4C = 0xFFFF;

            if (Core::Hook::Call<int32_t>(0x00991D00, &m_avecPoints[cur], &m_avecPoints[prev], 0, &ray, 14, 1, 4))
            {
                *outPos  = ray.hitPos;
                *outNorm = ray.hitNorm;

                const float dx = m_avecPoints[prev].x - m_avecPoints[cur].x;
                const float dy = m_avecPoints[prev].y - m_avecPoints[cur].y;
                const float dz = m_avecPoints[prev].z - m_avecPoints[cur].z;
                const float lenSq = dx * dx + dy * dy + dz * dz;
                const float invLen = (lenSq == 0.0f) ? 0.0f : (1.0f / std::sqrt(lenSq));
                ScanVec4 dir = { dx * invLen, dy * invLen, dz * invLen, 0.0f };

                void* mgr = &Core::StaticRef<uint8_t>(0x01228910);
                Core::Hook::CallMethod<void>(0x00898C50, mgr, this, outPos, outNorm, &dir);
                return 1;
            }

            const float* camMat = Core::Hook::CallMethod<float*>(0x00C4E4C0, &Core::StaticRef<uint8_t>(0x00F21A6C));
            const float dx = m_avecPoints[cur].x - camMat[16];
            const float dy = m_avecPoints[cur].y - camMat[17];
            const float dz = m_avecPoints[cur].z - camMat[18];
            if ((dz * dz + dy * dy + dx * dx) <= 1.0f)
                Core::Hook::CallMethod<void>(0x00B4FED0, &Core::StaticRef<uint8_t>(0x0169F49C), 1.0f);
        }

        cur = prev;
        --prev;
        if (prev < 0)
            prev += 32;
    }
    return 0;
}

// ============================================================================
// LTCG ECX/EDX Koruyucu Thunk'lar & AnimPlayer Namespace
// ============================================================================
namespace AnimPlayer
{
    static void __stdcall SetCallback_Inner(CAnimPlayer* self, int32_t type, CAnimPlayer::AnimCallbackFn fn, void* data)
    {
        self->SetCallback(type, fn, data);
    }

    static __declspec(naked) void SetCallback_Thunk()
    {
        __asm
        {
            push ecx
            push [esp + 16]
            push [esp + 16]
            push [esp + 16]
            push ecx
            call SetCallback_Inner
            pop ecx
            ret 12
        }
    }

    static void __stdcall Stop_Inner(CAnimPlayer* self)
    {
        self->Stop();
    }

    static __declspec(naked) void Stop_Thunk()
    {
        __asm
        {
            push ecx
            push edx
            push ecx
            call Stop_Inner
            pop edx
            pop ecx
            ret
        }
    }

    static void __stdcall SetAnimation_Inner(CAnimPlayer* self, crAnimation* anim)
    {
        self->SetAnimation(anim);
    }

    static __declspec(naked) void SetAnimation_Thunk()
    {
        __asm
        {
            push ecx
            push edx
            push [esp + 12]
            push ecx
            call SetAnimation_Inner
            pop edx
            pop ecx
            ret 4
        }
    }

    static void __stdcall SetCurrentPhase_Inner(CAnimPlayer* self, float phase)
    {
        self->SetCurrentPhase(phase);
    }

    static __declspec(naked) void SetCurrentPhase_Thunk()
    {
        __asm
        {
            push ecx
            push [esp + 8]
            push ecx
            call SetCurrentPhase_Inner
            pop ecx
            ret 4
        }
    }

    // 0x00A4C010
    int32_t __fastcall InitAnimWrapperPool(void* self, void* /*edx*/)
    {
        return Core::Hook::CallMethod<int32_t>(0x00A4BF40, self, 13000);
    }

    // 0x00A4C0F0 (gtaDrawable vtable adresi pakette sembolik -> delege)
    void* __fastcall GtaDrawableCtor(void* self, void* /*edx*/, void* rsc)
    {
        return Core::Hook::CallMethod<void*>(0x00A4C0F0, self, rsc);
    }

    // 0x00A4C120 (gtaDrawable vtable adresi pakette sembolik -> delege)
    void* __fastcall GtaDrawableScalarDtor(void* self, void* /*edx*/, uint8_t flags)
    {
        return Core::Hook::CallMethod<void*>(0x00A4C120, self, flags);
    }

    // 0x00A4C170
    void* __cdecl LoadGtaDrawable(const char* name, const char* txdName)
    {
        void* result = nullptr;
        void* prevTxd = nullptr;
        void* loadedTxd = nullptr;
        void* loadedDrawable = nullptr;

        void*& currentTxd = Core::StaticRef<void*>(0x019ACACC);
        auto releaseRef = [](void* obj) {
            if (obj && (--Field<int32_t>(obj, 0x0C)) == 0)
            {
                using DtorFn = void(__thiscall*)(void*, int32_t);
                reinterpret_cast<DtorFn>(PtrAt(PtrAt(obj, 0), 0x00))(obj, 1);
            }
        };

        if (txdName)
        {
            Core::Hook::Call<void>(0x00636300, &loadedTxd, txdName, &Core::StaticRef<uint8_t>(0x00D8AAB0), 8, 0);
            prevTxd = currentTxd;
            currentTxd = loadedTxd;
            if (loadedTxd)
                ++Field<int32_t>(loadedTxd, 0x0C);
            releaseRef(prevTxd);
        }

        const int32_t rscVersion = Core::StaticRef<int32_t>(0x00E08B58) + 16;
        if (Core::Hook::CallMethod<uint8_t>(0x00AC2130, &Core::StaticRef<uint8_t>(0x011DC448),
                                            name, &Core::StaticRef<uint8_t>(0x00D8AAB4), rscVersion))
        {
            Core::Hook::Call<void>(0x0098A740, &loadedDrawable, name,
                                   &Core::StaticRef<uint8_t>(0x00D8AAB8), rscVersion, 0);
            result = loadedDrawable;
        }

        if (txdName)
        {
            void* cur = currentTxd;
            currentTxd = prevTxd;
            if (prevTxd)
                ++Field<int32_t>(prevTxd, 0x0C);
            releaseRef(cur);
        }
        return result;
    }

    // 0x00A4DC70
    void* __fastcall ObserverPooledScalarDtor(void* self, void* /*edx*/, uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x0050B770, self);
        if ((flags & 1) != 0)
            Core::Hook::CallMethod<void>(0x00C79660, Core::StaticRef<void*>(0x016397C8), self);
        return self;
    }

    // 0x00A4E320
    float __cdecl GetAngleBetweenPoints(float x1, float y1, float x2, float y2)
    {
        float dy = y2 - y1;
        if (dy == 0.0f)
            dy = 0.0001f;
        const float dx = x2 - x1;
        const float r = static_cast<float>(std::atan(static_cast<double>(dx / dy)));
        if (dx > 0.0f)
            return (dy > 0.0f) ? ((kHalfPi - r) + kHalfPi) : (kHalfPi - (r + kHalfPi));
        return (dy > 0.0f) ? (-kHalfPi - (r + kHalfPi)) : ((kHalfPi - r) - kHalfPi);
    }

    // 0x00A4E400
    float __cdecl LimitRadianAngle(float angle)
    {
        if (angle < -25.0f)
        {
            angle = -25.0f;
            do { angle += kTwoPi; } while (angle < -kPi);
            return angle;
        }
        if (angle > 25.0f)
            angle = 25.0f;
        while (angle > kPi)
            angle -= kTwoPi;
        while (angle < -kPi)
            angle += kTwoPi;
        return angle;
    }

    // 0x00A4E480
    float __cdecl ApproachAngle(float cur, float target, float maxStep)
    {
        float diff = target - cur;
        while (diff > kPi)  diff -= kTwoPi;
        while (diff < -kPi) diff += kTwoPi;
        if (maxStep > std::fabs(diff))
            return LimitRadianAngle(target);
        return LimitRadianAngle((diff >= 0.0f) ? (cur + maxStep) : (cur - maxStep));
    }

    // 0x00A4E520
    float __cdecl LerpAngle(float a, float b, float t)
    {
        float diff = b - a;
        while (diff > kPi)  diff -= kTwoPi;
        while (diff < -kPi) diff += kTwoPi;
        float res = a + diff * t;
        while (res > kPi)
            res = static_cast<float>(static_cast<double>(res) - kTwoPiD);
        while (res < -kPi)
            res = static_cast<float>(static_cast<double>(res) + kTwoPiD);
        return res;
    }

    // 0x00A4E5D0
    float __cdecl GetPositiveAngleBetweenXY(float x, float y)
    {
        if (x == 0.0f && y == 0.0f)
            return 0.0f;
        const float ax = (x >= 0.0f) ? x : -x;
        const float ay = (y >= 0.0f) ? y : -y;
        if (ay <= ax)
        {
            if (y <= 0.0f)
                return (x <= 0.0f)
                    ? static_cast<float>(std::atan2(y / x, 1.0) + kPi)
                    : static_cast<float>(kTwoPi - std::atan2((-1.0 / x) * y, 1.0));
            return (x <= 0.0f)
                ? static_cast<float>(kPi - std::atan2((-1.0 / x) * y, 1.0))
                : static_cast<float>(std::atan2(y / x, 1.0));
        }
        if (y <= 0.0f)
            return (x <= 0.0f)
                ? static_cast<float>(kThreeHalfPi - std::atan2(x / y, 1.0))
                : static_cast<float>(std::atan2((-1.0 / y) * x, 1.0) + kThreeHalfPi);
        return (x <= 0.0f)
            ? static_cast<float>(std::atan2((-1.0 / y) * x, 1.0) + kHalfPi)
            : static_cast<float>(kHalfPi - std::atan2(x / y, 1.0));
    }

    // 0x00A4E6F0
    int32_t __cdecl GetCompassDirectionFromAngle(float angle)
    {
        if (angle < 0.0f)
            angle += kTwoPi;
        float a = (kTwoPi - angle) + 0.39269909f; // + PI/8
        if (a >= kTwoPi)
            a -= kTwoPi;
        return static_cast<int32_t>(std::floor((a * 0.15915494f) * 8.0f));
    }

    // 0x00A4E780
    float __cdecl GetAngleBetweenPointsDeg(float x1, float y1, float x2, float y2)
    {
        return GetAngleBetweenPoints(x1, y1, x2, y2) * 57.295776f;
    }

    // 0x00A4E7C0
    int32_t __cdecl GetCompassDirectionFromXY(float x, float y)
    {
        return GetCompassDirectionFromAngle(GetAngleBetweenPoints(x, y, 0.0f, 0.0f));
    }

    // 0x00A4E940
    void __fastcall UpdateSmoothPitch(void* self, void* /*edx*/, const ScanVec3* vec, float speed, float offset)
    {
        const float horiz = std::sqrt(vec->x * vec->x + vec->y * vec->y);
        const float target = static_cast<float>(std::atan2(static_cast<double>(vec->z), static_cast<double>(horiz))) + offset;
        float& cur = Field<float>(self, 0x14EC);
        const float maxStep = Core::StaticRef<float>(0x011DDE7C) * speed;
        const float diff = target - cur;
        if (diff > maxStep)
            cur += maxStep;
        else if (diff < -maxStep)
            cur -= maxStep;
        else
            cur = target;
    }

    void InstallHooks()
    {
        Core::Hook::Install(0x00A4C010, &InitAnimWrapperPool);
        Core::Hook::Install(0x00A4C020, &CAnimWrapperPool::Allocate);
        Core::Hook::Install(0x00A4C0B0, &CAnimWrapperPool::Free);
        // 0x00A4C0F0, 0x00A4C120 (gtaDrawable), 0x00A4D920 (CAnimPlayer::Ctor) harici vtable adresi sebebiyle orijinalinde bırakılır.
        Core::Hook::Install(0x00A4C170, &LoadGtaDrawable);
        Core::Hook::Install(0x00A4C250, &crAnimation::ConvertFrameToPhase);
        Core::Hook::Install(0x00A4C280, &CAnimPlayer::Reset);
        Core::Hook::Install(0x00A4C330, &SetCallback_Thunk);
        Core::Hook::Install(0x00A4C350, &CAnimPlayer::ClearCallback);
        Core::Hook::Install(0x00A4C370, &CAnimPlayer::HasTrack);
        Core::Hook::Install(0x00A4C3A0, &CAnimPlayer::SetManualPhaseDelta);
        Core::Hook::Install(0x00A4C3B0, &CAnimPlayer::GetBlendDelta_Impl);
        Core::Hook::Install(0x00A4C3E0, &CAnimPlayer::GetCurrentTime);
        Core::Hook::Install(0x00A4C410, &CAnimPlayer::GetTimeDelta);
        Core::Hook::Install(0x00A4C450, &CAnimPlayer::GetDuration);
        Core::Hook::Install(0x00A4C470, &CAnimPlayer::SetBlendWeight);
        Core::Hook::Install(0x00A4C480, &CAnimPlayer::Start);
        Core::Hook::Install(0x00A4C4C0, &Stop_Thunk);
        Core::Hook::Install(0x00A4C4D0, &SetAnimation_Thunk);
        Core::Hook::Install(0x00A4C4E0, &CAnimPlayer::IsMoverTrackActive);
        Core::Hook::Install(0x00A4C560, &CGenericPool::GetAt);
        Core::Hook::Install(0x00A4C590, &CAnimPlayer::CacheLoopingEvents);
        Core::Hook::Install(0x00A4C770, &CAnimPlayer::GetEventsInRange);
        Core::Hook::Install(0x00A4C8F0, &CAnimPlayer::FindEventTimeInRange);
        Core::Hook::Install(0x00A4CAC0, &CAnimPlayer::CountEventsInRange);
        Core::Hook::Install(0x00A4CC60, &CAnimPlayer::UpdateTrack134);
        Core::Hook::Install(0x00A4D070, &CAnimPlayer::UpdateTrack135);
        Core::Hook::Install(0x00A4D480, &CAnimPlayer::UpdateTrack131);
        Core::Hook::Install(0x00A4D5F0, &CAnimPlayer::TriggerCallback);
        Core::Hook::Install(0x00A4D660, &CAnimPlayer::Terminate);
        Core::Hook::Install(0x00A4D670, &CAnimPlayer::GetPhaseDelta_Impl);
        Core::Hook::Install(0x00A4D6E0, &SetCurrentPhase_Thunk);
        Core::Hook::Install(0x00A4D710, &CAnimPlayer::GetRawBlendRate);
        Core::Hook::Install(0x00A4D750, &CAnimPlayer::UpdatePhase);
        Core::Hook::Install(0x00A4D840, &CAnimPlayer::SetAnimAndPlay);
        Core::Hook::Install(0x00A4D8C0, &CAnimPlayer::SetBlendTarget);
        Core::Hook::Install(0x00A4D8F0, &CAnimPlayer::ApplyToMotionTree);
        Core::Hook::Install(0x00A4D980, &CAnimPlayer::Dtor);
        Core::Hook::Install(0x00A4D9C0, &CAnimPlayer::UpdateBlend);
        Core::Hook::Install(0x00A4DB40, &CAnimPlayer::SetCurrentTime);
        Core::Hook::Install(0x00A4DB70, &CAnimPlayer::GetSignedBlendRate);
        Core::Hook::Install(0x00A4DBC0, &CAnimPlayer::BlendToTarget);
        Core::Hook::Install(0x00A4DC50, &CAnimPlayer::ScalarDeletingDtor_Impl);
        Core::Hook::Install(0x00A4DC70, &ObserverPooledScalarDtor);
        Core::Hook::Install(0x00A4DCA0, &CAnimPlayer::StartAnim);
        Core::Hook::Install(0x00A4DD60, &CAnimPlayer::UpdateEvents);
        Core::Hook::Install(0x00A4E190, &CAnimPlayer::Update);
        Core::Hook::Install(0x00A4E320, &GetAngleBetweenPoints);
        Core::Hook::Install(0x00A4E400, &LimitRadianAngle);
        Core::Hook::Install(0x00A4E480, &ApproachAngle);
        Core::Hook::Install(0x00A4E520, &LerpAngle);
        Core::Hook::Install(0x00A4E5D0, &GetPositiveAngleBetweenXY);
        Core::Hook::Install(0x00A4E6F0, &GetCompassDirectionFromAngle);
        Core::Hook::Install(0x00A4E780, &GetAngleBetweenPointsDeg);
        Core::Hook::Install(0x00A4E7C0, &GetCompassDirectionFromXY);
        Core::Hook::Install(0x00A4E800, &CProjectileTrailEntry::Reset);
        Core::Hook::Install(0x00A4E880, &CProjectileTrailEntry::ClearRefs);
        Core::Hook::Install(0x00A4E8E0, &CProjectileTrailManager::InitAll);
        Core::Hook::Install(0x00A4E910, &CProjectileTrailManager::ClearActive);
        Core::Hook::Install(0x00A4E940, &UpdateSmoothPitch);
        Core::Hook::Install(0x00A4E9E0, &CProjectileTrailEntry::TraceSegments);
    }
}
