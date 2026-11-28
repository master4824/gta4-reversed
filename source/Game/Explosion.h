#pragma once

#include <cstdint>
#include "Game/Entity.h"

struct CExplosionFxInfo {
    float    m_fDamageAtCentre;        // +0x00 (0x015C0778)
    float    m_fDamageAtEdge;          // +0x04 (0x015C077C)
    float    m_fNetworkPlayerModifier; // +0x08 (0x015C0780)
    float    m_fNetworkPedModifier;    // +0x0C (0x015C0784)
    float    m_fEndRadius;             // +0x10 (0x015C0788)
    float    m_fInitSpeed;             // +0x14 (0x015C078C)
    float    m_fDecayFactor;           // +0x18 (0x015C0790)
    float    m_fForceFactor;           // +0x1C (0x015C0794)
    float    m_fRagdollForceModifier;  // +0x20 (0x015C0798)
    uint32_t m_nVfxTagHash;            // +0x24 (0x015C079C)
    uint32_t m_nVfxTagAirHash;         // +0x28 (0x015C07A0)
    float    m_fVfxScale;              // +0x2C (0x015C07A4)
    float    m_fDirectedWidth;         // +0x30 (0x015C07A8)
    float    m_fDirectedLifetime;      // +0x34 (0x015C07AC)
    int32_t  m_nFireType;              // +0x38 (0x015C07B0)
    int32_t  m_nNumFires;              // +0x3C (0x015C07B4)
    float    m_fFireRadius;            // +0x40 (0x015C07B8)
    float    m_fFireBurnTime;          // +0x44 (0x015C07BC)
    float    m_fCamShake;              // +0x48 (0x015C07C0)
    int32_t  m_nWeaponType;            // +0x4C (0x015C07C4)
    uint8_t  m_bDirectedFlag;          // +0x50 (0x015C07C8)
    uint8_t  m_pad51[3];               // +0x51
    float    m_fLightR;                // +0x54 (0x015C07CC)
    float    m_fLightG;                // +0x58 (0x015C07D0)
    float    m_fLightB;                // +0x5C (0x015C07D4)
    float    m_fLightRange;            // +0x60 (0x015C07D8)
    float    m_fLightIntensity;        // +0x64 (0x015C07DC)
    float    m_fLightDuration;         // +0x68 (0x015C07E0)
    int32_t  m_nFlags;                 // +0x6C (0x015C07E4)
};
static_assert(sizeof(CExplosionFxInfo) == 0x70, "CExplosionFxInfo size mismatch");

struct CExplosionEntityPair {
    CEntity* m_pFirst;  // +0x00
    CEntity* m_pSecond; // +0x04
};
static_assert(sizeof(CExplosionEntityPair) == 0x08, "CExplosionEntityPair size mismatch");

struct CExplosionHitPair {
    uint32_t m_nBehaviorAddr; // +0x00
    void*    m_pInst;         // +0x04
};
static_assert(sizeof(CExplosionHitPair) == 0x08, "CExplosionHitPair size mismatch");

class CExplosionDamageList {
public:
    static constexpr int32_t MAX_ENTITIES = 8;

    CEntity* m_apEntities[MAX_ENTITIES]; // +0x00

    CExplosionDamageList();
    void InsertIfCloser(CEntity* entity, const CVector* origin);
    void Clear();
    void CollectNearbyObjects(int32_t unusedFlag, const CVector* origin);
    void ApplyExplosionForce(const float* originVec4, float forceScale, float radius, float baseForce);
};
static_assert(sizeof(CExplosionDamageList) == 0x20, "CExplosionDamageList size mismatch");

class CExplosion;

class phInstBehaviorExplosionGta {
public:
    void*       m_pVtable;           // +0x00
    void*       m_pInst;             // +0x04
    float       m_fCurrentRadius;    // +0x08
    float       m_fSpeed;            // +0x0C
    float       m_fDirectedWidth;    // +0x10
    float       m_fDirectedLifetime; // +0x14
    CExplosion* m_pExplosion;        // +0x18

    int32_t TestBoundOverlap(const CVector* relPos, const CVector* radii) const;
    void    CollectAttachedPeds(const void* vehicleEntity);
    void    ModifyForceThunk(float* impulseData, int32_t explosionType);
    void    OnApplyImpulse(const float* impulseData);
    void    Reset();
    int32_t Update(float dt);
    bool    IsActive() const;
    bool    CollideObjects(int32_t a2, int32_t a3, void* otherInst, int32_t a5, int32_t a6);
    bool    FindHitPointsSimple(void* otherInst, uint8_t* outHits, int32_t* outCount, int32_t maxHits);
    bool    FindHitPointsDetailed(void* otherInst, uint8_t* outHits, int32_t* outCount, int32_t maxHits);
    void    ProcessHits(const CExplosionHitPair* hits, int32_t count);
};
static_assert(sizeof(phInstBehaviorExplosionGta) == 0x1C, "phInstBehaviorExplosionGta size mismatch");

class CExplosion {
public:
    static constexpr int32_t MAX_ACTIVE_EXPLOSIONS = 16;
    static constexpr int32_t MAX_ENTITY_PAIRS      = 128;
    static constexpr int32_t MAX_PENDING_HITS      = 256;

    uint8_t  m_pad00[0x40];          // +0x00
    int32_t  m_nType;                // +0x40
    int32_t  m_nWeaponExplosionType; // +0x44
    uint8_t  m_pad48[0x08];          // +0x48
    CVector  m_vecPos;               // +0x50
    float    m_fPosW;                // +0x5C
    float    m_fRadiusScale;         // +0x60

    static void InjectHooks();

    static bool     __cdecl IsSpecialExplodableModel(int32_t modelIndex);
    static bool     __cdecl IsInstSpecialExplodable(void* inst);
    static void     __cdecl RegisterExplosionPair(CEntity* entity1, CEntity* entity2);
    static bool     __cdecl TestForExplosionInArea(int32_t type, const CVector* minPos, const CVector* maxPos);
    static bool     __cdecl TestForExplosionInSphere(int32_t type, const CVector* pos, float radius);
    static bool     __cdecl IsDirected(int32_t type);
    static uint32_t __cdecl GetEntityNetObjectId(const CEntity* entity);
    static void     __cdecl LoadAllExplosionFxFiles();
    static void*    __cdecl CreateExplosionObject(
        void*          ownerEntity,
        void*          causeEntity,
        int32_t        explosionType,
        float          sizeScale,
        const CVector* pos,
        uint8_t        makeSound,
        uint8_t        noFx,
        const CVector* dir,
        void*          attachEntity,
        int32_t        attachBone);
    static bool     __cdecl RemoveExplosionsInArea(int32_t type, const CVector* pos, float radius);
    static void     __cdecl RemoveAllExplosions();
    static bool     __cdecl ActivateExplosionSlot(int32_t slotIdx);
    static void     __cdecl RemoveExplosionSlot(int32_t slotIdx);
    static void     __cdecl ModifyImpulseForce(float* impulseData, int32_t explosionType);
    static void     __cdecl ApplyDamageToEntity(
        void*        hitInst,
        float        impulseMag,
        float        a3,
        float        radius,
        const float* dir,
        const void*  hitPos,
        void*        ownerEntity,
        void*        causeEntity,
        const float* explosionPos,
        CExplosion*  explosion,
        int32_t      component);
    static void*    __cdecl AttachExplosionToSlot(CExplosion* expl, int32_t delayMs);
    static bool     __cdecl AddExplosion(
        CEntity*       ownerEntity,
        void*          causeEntity,
        int32_t        type,
        float          sizeScale,
        const CVector* pos,
        uint8_t        makeSound,
        int32_t        delayMs,
        int32_t        a8,
        float          camShake,
        int32_t        a10,
        const CVector* dir,
        void*          attachEntity,
        int32_t        attachBone,
        int32_t        a14,
        uint8_t        a15,
        uint8_t        noFx,
        void*          a17,
        uint8_t        fromNetwork,
        int32_t        weaponType);
    static void     __cdecl LoadExplosionFxFile(const char* path);
    static void     __cdecl Init();
    static void     __cdecl Update();
};

namespace CExplosionAux {

int32_t            __fastcall HasPhysicalFlag1400(const void* self, void* /*edx*/);
int32_t            __cdecl    GetImminentDangerEventPriority();
int32_t            __cdecl    GetOnFireEventPriority();
void*              __fastcall CopyIntersection(void* self, void* /*edx*/, const void* src);
int32_t            __stdcall  CompareHitPairs(const CExplosionHitPair* a, const CExplosionHitPair* b);
CExplosionHitPair* __cdecl    MedianOfThreeHitPairs(
    CExplosionHitPair* a,
    CExplosionHitPair* b,
    CExplosionHitPair* c);
void               __cdecl    UnguardedLinearInsertHitPair(
    CExplosionHitPair* hole,
    uint32_t           behaviorAddr,
    void*              inst);
void*              __fastcall CloneEventImminentDanger(const void* self, void* /*edx*/);
void               __cdecl    UnguardedInsertionSortHitPairs(
    CExplosionHitPair* first,
    CExplosionHitPair* last,
    uint32_t           unused,
    uint32_t           pred);
int32_t            __fastcall ExecuteSphereShapeTest(void* self, void* /*edx*/, void* bound, void* inst);
int32_t            __fastcall ExecuteCapsuleShapeTest(void* self, void* /*edx*/, void* bound, void* inst);
CExplosionHitPair* __cdecl    CopyBackwardHitPairs(
    const CExplosionHitPair* first,
    const CExplosionHitPair* last,
    CExplosionHitPair*       destEnd);
void               __cdecl    MakeHeapHitPairs(
    CExplosionHitPair* first,
    CExplosionHitPair* last,
    uint32_t           pred);
void               __cdecl    LinearInsertHitPair(
    CExplosionHitPair* first,
    CExplosionHitPair* last,
    uint32_t           behaviorAddr,
    void*              inst,
    uint32_t           pred);
void               __cdecl    MakeHeapHitPairsWrapper(
    CExplosionHitPair* first,
    CExplosionHitPair* last,
    uint32_t           pred);
void               __cdecl    PopHeapHitPairs(
    CExplosionHitPair* first,
    CExplosionHitPair* last,
    uint32_t           pred);
void*              __fastcall InitSphereShapeTest(void* self, void* /*edx*/);
void*              __fastcall InitCapsuleShapeTest(void* self, void* /*edx*/);
void               __cdecl    InsertionSortHitPairs(
    CExplosionHitPair* first,
    CExplosionHitPair* last,
    uint32_t           unused,
    uint32_t           pred);
void               __cdecl    PushHeapHitPairs(
    CExplosionHitPair* first,
    int32_t            holeIndex,
    int32_t            topIndex,
    uint32_t           behaviorAddr,
    void*              inst,
    uint32_t           pred);
void               __cdecl    AdjustHeapHitPairs(
    CExplosionHitPair* first,
    int32_t            holeIndex,
    int32_t            count,
    uint32_t           behaviorAddr,
    void*              inst,
    uint32_t           pred);
void*              __fastcall EventImminentDangerCtor(
    void*          self,
    void*          /*edx*/,
    const CVector* posA,
    float          radius,
    const CVector* posB,
    int32_t        explosionType,
    CEntity*       entity,
    int32_t        arg14,
    uint8_t        arg18);
void               __fastcall EventImminentDangerDtor(void* self, void* /*edx*/);
void*              __fastcall EventImminentDangerDeletingDtor(void* self, void* /*edx*/, uint8_t flags);
void*              __cdecl    EventOnFireClone();
void*              __fastcall EventOnFireDeletingDtor(void* self, void* /*edx*/, uint8_t flags);
CExplosionHitPair* __cdecl    PartitionHitPairs(
    CExplosionHitPair* first,
    CExplosionHitPair* last,
    uint32_t           pivotBehaviorAddr,
    void*              pivotInst);

} // namespace CExplosionAux
