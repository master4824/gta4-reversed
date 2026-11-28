#pragma once
#include "StdInc.h"
#ifdef GetCurrentTime
#undef GetCurrentTime
#endif
#include "Core/Hook.h"
#include "Core/Log.h"
#include "Game/Scanners.h" // ScanVec3, ScanVec4

class CEntity;

struct crAnimTrack
{
    uint32_t m_unk00;       // +0x00
    uint16_t m_nChunkFrames;// +0x04
    uint16_t m_unk06;       // +0x06
    void**   m_ppChunks;    // +0x08
    uint16_t m_nNumChunks;  // +0x0C
};

struct crAnimation
{
    uint8_t  _pad00[0x06]; // +0x00
    uint8_t  m_nFlags06;   // +0x06 (bit 0x10 = mover track)
    uint8_t  _pad07[0x05]; // +0x07
    float    m_fDuration;  // +0x0C
    uint8_t  _pad10[0x18]; // +0x10
    uint8_t  m_nTrackMask; // +0x28 (0x40=track 134, 0x80=track 135)

    float ConvertFrameToPhase(float frame); // 0x00A4C250
};
VALIDATE_OFFSET(crAnimation, m_nFlags06, 0x06);
VALIDATE_OFFSET(crAnimation, m_fDuration, 0x0C);
VALIDATE_OFFSET(crAnimation, m_nTrackMask, 0x28);

struct CGenericPool
{
    uint8_t* m_pStorage;  // +0x00
    uint8_t* m_pFlags;    // +0x04
    int32_t  m_nSize;     // +0x08
    int32_t  m_nElemSize; // +0x0C

    void* GetAt(int32_t handle); // 0x00A4C560
};
VALIDATE_SIZE(CGenericPool, 0x10);

// ============================================================================
// CAnimPlayer
// VTable 0x00D8ACB8:
//   slot[0] (+0x00): 0x00A4DC50 (ScalarDeletingDtor)
//   slot[1] (+0x04): 0x00A4C3B0 (GetBlendDelta)
//   slot[2] (+0x08): 0x00A4D670 (GetPhaseDelta)
// ============================================================================
class CAnimPlayer
{
public:
    using AnimCallbackFn = void(__cdecl*)(CAnimPlayer*, void*);

    uintptr_t      m_vftable;               // +0x00
    uint32_t       m_nFlags;                // +0x04
    uint32_t       m_nUnk08;                // +0x08
    int32_t        m_nAnimId;               // +0x0C
    int32_t        m_nAnimGroupId;          // +0x10
    int32_t        m_nAnimDictIndex;        // +0x14
    uint32_t       m_nAnimHash;             // +0x18
    int32_t        m_nCallbackType;         // +0x1C (0=none, 1=finish, 2=delete)
    AnimCallbackFn m_pfnCallback;           // +0x20
    void*          m_pCallbackData;         // +0x24
    int32_t        m_nCallbackEntityHandle; // +0x28
    float          m_fManualBlendDelta;     // +0x2C
    float          m_fManualPhaseDelta;     // +0x30
    float          m_fUnk34;                // +0x34
    float          m_fUnk38;                // +0x38
    float          m_fBlendOutDelta;        // +0x3C (-4.0f)
    crAnimation*   m_pAnimation;            // +0x40
    uint16_t       m_nAnimState;            // +0x44 (0=empty, 1=bound)
    uint16_t       m_nPlayFlags;            // +0x46 (0x01=playing, 0x02=paused, 0x04=ended, 0x08=loop, 0x10=hold, 0x20=blending, 0x80=cached)
    uint32_t       m_nUnk48;                // +0x48
    float          m_fCurrentPhase;         // +0x4C
    float          m_fPrevPhase;            // +0x50
    float          m_fSpeed;                // +0x54
    float          m_fBlendWeight;          // +0x58
    float          m_fBlendTarget;          // +0x5C
    float          m_fBlendRate;            // +0x60
    float          m_fLoopStart1;           // +0x64
    float          m_fLoopEnd1;             // +0x68
    float          m_fLoopStart2;           // +0x6C
    float          m_fLoopEnd2;             // +0x70
    uint32_t       m_nEventFlags;           // +0x74
    uint32_t       m_nTrack134Value;        // +0x78
    uint32_t       m_nTrack135Value;        // +0x7C
    uint32_t       m_nTrack131Value;        // +0x80
    void*          m_pObserver;             // +0x84 (crmtObserverPooledObject*)

    // Ctor / Dtor
    CAnimPlayer* Ctor();                                // 0x00A4D920
    void         Dtor();                                // 0x00A4D980

    // Non-virtual *_Impl (vtable slotları)
    CAnimPlayer* ScalarDeletingDtor_Impl(uint8_t flags);// 0x00A4DC50 (slot 0)
    float        GetBlendDelta_Impl();                  // 0x00A4C3B0 (slot 1)
    float        GetPhaseDelta_Impl();                  // 0x00A4D670 (slot 2)

    // Çekirdek metotlar
    void     Reset();                                                               // 0x00A4C280
    void     SetCallback(int32_t type, AnimCallbackFn fn, void* data);              // 0x00A4C330
    void     ClearCallback(int32_t unused);                                         // 0x00A4C350
    bool     HasTrack(uint8_t trackId);                                             // 0x00A4C370
    void     SetManualPhaseDelta(float delta);                                      // 0x00A4C3A0
    float    GetCurrentTime();                                                      // 0x00A4C3E0
    float    GetTimeDelta();                                                        // 0x00A4C410
    float    GetDuration();                                                         // 0x00A4C450
    void     SetBlendWeight(float weight);                                          // 0x00A4C470
    uint8_t  Start();                                                               // 0x00A4C480
    void     Stop();                                                                // 0x00A4C4C0
    void     SetAnimation(crAnimation* anim);                                       // 0x00A4C4D0
    bool     IsMoverTrackActive();                                                  // 0x00A4C4E0
    void     CacheLoopingEvents(crAnimation* anim);                                 // 0x00A4C590
    uint32_t GetEventsInRange(float startPhase, float endPhase);                    // 0x00A4C770
    uint8_t  FindEventTimeInRange(uint32_t mask, float* outPhase, float startPhase, float endPhase); // 0x00A4C8F0
    int32_t  CountEventsInRange(uint32_t mask, float startPhase, float endPhase);   // 0x00A4CAC0
    void     UpdateTrack134(float prevPhase, float curPhase);                       // 0x00A4CC60
    void     UpdateTrack135(float prevPhase, float curPhase);                       // 0x00A4D070
    void     UpdateTrack131(float prevPhase, float curPhase);                       // 0x00A4D480
    void     TriggerCallback();                                                     // 0x00A4D5F0
    void     Terminate();                                                           // 0x00A4D660
    void     SetCurrentPhase(float phase);                                          // 0x00A4D6E0
    float    GetRawBlendRate();                                                     // 0x00A4D710
    void     UpdatePhase();                                                         // 0x00A4D750
    uint8_t  SetAnimAndPlay(crAnimation* anim, uint8_t bLoop);                      // 0x00A4D840
    void     SetBlendTarget(float targetWeight, float rate);                        // 0x00A4D8C0
    void     ApplyToMotionTree(void* node);                                         // 0x00A4D8F0
    void     UpdateBlend();                                                         // 0x00A4D9C0
    void     SetCurrentTime(float timeSec);                                         // 0x00A4DB40
    float    GetSignedBlendRate();                                                  // 0x00A4DB70
    void     BlendToTarget(float signedRate);                                       // 0x00A4DBC0
    uint8_t  StartAnim(crAnimation* anim, int32_t groupId, int32_t animId, uint32_t flags,
                       const char* dictName, const char* animName, int32_t dictIdx, uint32_t animHash); // 0x00A4DCA0
    void     UpdateEvents(float prevPhase, float curPhase);                         // 0x00A4DD60
    void     Update(CEntity* entity);                                               // 0x00A4E190
};
VALIDATE_SIZE(CAnimPlayer, 0x88);
VALIDATE_OFFSET(CAnimPlayer, m_nFlags, 0x04);
VALIDATE_OFFSET(CAnimPlayer, m_nAnimId, 0x0C);
VALIDATE_OFFSET(CAnimPlayer, m_nCallbackType, 0x1C);
VALIDATE_OFFSET(CAnimPlayer, m_fManualBlendDelta, 0x2C);
VALIDATE_OFFSET(CAnimPlayer, m_fBlendOutDelta, 0x3C);
VALIDATE_OFFSET(CAnimPlayer, m_pAnimation, 0x40);
VALIDATE_OFFSET(CAnimPlayer, m_nAnimState, 0x44);
VALIDATE_OFFSET(CAnimPlayer, m_nPlayFlags, 0x46);
VALIDATE_OFFSET(CAnimPlayer, m_fCurrentPhase, 0x4C);
VALIDATE_OFFSET(CAnimPlayer, m_fBlendWeight, 0x58);
VALIDATE_OFFSET(CAnimPlayer, m_fLoopStart1, 0x64);
VALIDATE_OFFSET(CAnimPlayer, m_nEventFlags, 0x74);
VALIDATE_OFFSET(CAnimPlayer, m_nTrack134Value, 0x78);
VALIDATE_OFFSET(CAnimPlayer, m_nTrack135Value, 0x7C);
VALIDATE_OFFSET(CAnimPlayer, m_nTrack131Value, 0x80);
VALIDATE_OFFSET(CAnimPlayer, m_pObserver, 0x84);

// ============================================================================
// Aynı .text bloğundaki yardımcı yapılar (Drawable Havuzu, Trail, Açı Matematiği)
// ============================================================================
struct CAnimWrapperPool
{
    void* Allocate(CEntity* entity, int32_t param); // 0x00A4C020
    void  Free(void* item);                         // 0x00A4C0B0
};

struct CProjectileTrailEntry
{
    uint32_t m_nActive;           // +0x000
    uint8_t  m_bUnk04;            // +0x004
    uint8_t  _pad05[3];           // +0x005
    uint32_t m_nStartTime;        // +0x008
    int32_t  m_nHeadIndex;        // +0x00C
    uint8_t  m_abValid[32];       // +0x010
    ScanVec4 m_avecPoints[32];    // +0x030
    uint8_t  _pad230[0x200];      // +0x230
    CEntity* m_pOwnerEntity;      // +0x430
    CEntity* m_pUnkEntity434;     // +0x434
    uint8_t  _pad438[0x28];       // +0x438
    CEntity* m_apHitEntities[5];  // +0x460
    uint8_t  _pad474[0xAC];       // +0x474

    void    Reset(CEntity* owner);                              // 0x00A4E800
    void    ClearRefs();                                        // 0x00A4E880
    uint8_t TraceSegments(ScanVec4* outPos, ScanVec4* outNorm); // 0x00A4E9E0
};
VALIDATE_SIZE(CProjectileTrailEntry, 0x520);
VALIDATE_OFFSET(CProjectileTrailEntry, m_abValid, 0x10);
VALIDATE_OFFSET(CProjectileTrailEntry, m_avecPoints, 0x30);
VALIDATE_OFFSET(CProjectileTrailEntry, m_pOwnerEntity, 0x430);
VALIDATE_OFFSET(CProjectileTrailEntry, m_pUnkEntity434, 0x434);
VALIDATE_OFFSET(CProjectileTrailEntry, m_apHitEntities, 0x460);

struct CProjectileTrailManager
{
    CProjectileTrailEntry m_aEntries[3]; // +0x000

    void InitAll();     // 0x00A4E8E0
    void ClearActive(); // 0x00A4E910
};
VALIDATE_SIZE(CProjectileTrailManager, 0xF60);

namespace AnimPlayer
{
    // Havuz / Drawable / Observer yardımcıları
    int32_t __fastcall InitAnimWrapperPool(void* self, void* /*edx*/);              // 0x00A4C010
    void*   __fastcall GtaDrawableCtor(void* self, void* /*edx*/, void* rsc);                     // 0x00A4C0F0
    void*   __fastcall GtaDrawableScalarDtor(void* self, void* /*edx*/, uint8_t flags);           // 0x00A4C120
    void*   __cdecl LoadGtaDrawable(const char* name, const char* txdName);        // 0x00A4C170
    void*   __fastcall ObserverPooledScalarDtor(void* self, void* /*edx*/, uint8_t flags);        // 0x00A4DC70
    void    __fastcall UpdateSmoothPitch(void* self, void* /*edx*/, const ScanVec3* vec, float speed, float offset); // 0x00A4E940

    // Açı / Yön matematiği
    float   __cdecl GetAngleBetweenPoints(float x1, float y1, float x2, float y2); // 0x00A4E320
    float   __cdecl LimitRadianAngle(float angle);                                 // 0x00A4E400
    float   __cdecl ApproachAngle(float cur, float target, float maxStep);         // 0x00A4E480
    float   __cdecl LerpAngle(float a, float b, float t);                          // 0x00A4E520
    float   __cdecl GetPositiveAngleBetweenXY(float x, float y);                   // 0x00A4E5D0
    int32_t __cdecl GetCompassDirectionFromAngle(float angle);                     // 0x00A4E6F0
    float   __cdecl GetAngleBetweenPointsDeg(float x1, float y1, float x2, float y2); // 0x00A4E780
    int32_t __cdecl GetCompassDirectionFromXY(float x, float y);                   // 0x00A4E7C0

    void InstallHooks();
}
