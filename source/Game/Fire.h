#pragma once

#include <cstdint>

struct CEntity;
struct CPed;
struct CVehicle;

struct FireVec3
{
    float x;
    float y;
    float z;
};
VALIDATE_SIZE(FireVec3, 0x0C);

struct FireVec4
{
    float x;
    float y;
    float z;
    float w;
};
VALIDATE_SIZE(FireVec4, 0x10);

struct FireMatrix34
{
    FireVec4 a; // +0x00 Right
    FireVec4 b; // +0x10 Forward / Up
    FireVec4 c; // +0x20 Up / At
    FireVec4 d; // +0x30 Position
};
VALIDATE_SIZE(FireMatrix34, 0x40);
VALIDATE_OFFSET(FireMatrix34, a, 0x00);
VALIDATE_OFFSET(FireMatrix34, b, 0x10);
VALIDATE_OFFSET(FireMatrix34, c, 0x20);
VALIDATE_OFFSET(FireMatrix34, d, 0x30);

struct CFireAudioEntity
{
    void**  vftable;       // +0x00
    uint8_t pad04[0x54];   // +0x04
};
VALIDATE_SIZE(CFireAudioEntity, 0x58);

struct CFire
{
    static constexpr uint8_t FLAG_BEING_EXTINGUISHED = 0x01;
    static constexpr uint8_t FLAG_NO_SPREAD_NETWORK  = 0x02;
    static constexpr uint8_t FLAG_UNK_04             = 0x04;
    static constexpr uint8_t FLAG_ATTACHED_TO_ENTITY = 0x08;
    static constexpr uint8_t FLAG_IN_INTERIOR        = 0x10;

    FireMatrix34     m_Matrix;                     // +0x00
    int32_t          m_nFireType;                  // +0x40 (3 = vehicle/engine fire)
    CEntity*         m_pCulprit;                   // +0x44
    CEntity*         m_pEntity;                    // +0x48
    float            m_fMaxTime;                   // +0x4C
    float            m_fCurrTime;                  // +0x50
    float            m_fCurrStrength;              // +0x54
    float            m_fMaxStrength;               // +0x58
    float            m_fGrowTime;                  // +0x5C
    int16_t          m_nGenerations;               // +0x60
    int16_t          m_nMaxGenerations;            // +0x62
    int16_t          m_nReportId;                  // +0x64
    uint8_t          pad66[0x0A];                  // +0x66
    float            m_aPedLimbBurnThresholds[4];  // +0x70
    float            m_fDistSqToCam;               // +0x80 (STL introsort key)
    CFireAudioEntity m_AudioEntity;                // +0x84
    uint8_t          m_nFlags;                     // +0xDC
    uint8_t          padDD[3];                     // +0xDD

    // 0x00A28D80
    void Extinguish();

    // 0x00A28E00
    FireVec3* GetPosition(FireVec3* pOutPos);

    // 0x00A29020
    void TriggerPedFireVfx();

    // 0x00A298A0
    bool Init(
        bool                bActive,
        const FireMatrix34* pMat,
        bool                bInInterior,
        int32_t             fireType,
        CEntity*            pCulprit,
        uint32_t            materialId,
        bool                bIsScriptFire,
        uint32_t            maxGenerations,
        bool                bFromNetwork);

    // 0x00A2A450
    void Spread();

    // 0x00A2B400
    void Update(float fTimeStep);

    // Free / callback helpers in CFire range
    // 0x00A28F10
    static void __cdecl DamageVehicle(CVehicle* pVehicle, const FireVec3* pPos, float fStrength, CEntity* pCulprit, bool bSkipTyres);
    // 0x00A2AD50
    static void __cdecl CheckPedInFire(CPed* pPed, const FireVec3* pFirePos, float fRadius, CEntity* pCulprit);
    // 0x00A2AF00
    static void __cdecl DamageAndIgniteObject(CEntity* pObject, const FireVec3* pFirePos, float fStrength, CEntity* pCulprit);
    // 0x00A2B1C0
    static bool __cdecl FireSpreadEntityCallback(CEntity* pEntity, CFire* pFire);
    // 0x00A2B260
    static bool __cdecl WorldFireEntityCallback(CEntity* pEntity, void* pSearchSphere);
};
VALIDATE_SIZE(CFire, 0xE0);
VALIDATE_OFFSET(CFire, m_Matrix, 0x00);
VALIDATE_OFFSET(CFire, m_nFireType, 0x40);
VALIDATE_OFFSET(CFire, m_pCulprit, 0x44);
VALIDATE_OFFSET(CFire, m_pEntity, 0x48);
VALIDATE_OFFSET(CFire, m_fMaxTime, 0x4C);
VALIDATE_OFFSET(CFire, m_fCurrTime, 0x50);
VALIDATE_OFFSET(CFire, m_fCurrStrength, 0x54);
VALIDATE_OFFSET(CFire, m_fMaxStrength, 0x58);
VALIDATE_OFFSET(CFire, m_fGrowTime, 0x5C);
VALIDATE_OFFSET(CFire, m_nGenerations, 0x60);
VALIDATE_OFFSET(CFire, m_nMaxGenerations, 0x62);
VALIDATE_OFFSET(CFire, m_nReportId, 0x64);
VALIDATE_OFFSET(CFire, m_aPedLimbBurnThresholds, 0x70);
VALIDATE_OFFSET(CFire, m_fDistSqToCam, 0x80);
VALIDATE_OFFSET(CFire, m_AudioEntity, 0x84);
VALIDATE_OFFSET(CFire, m_nFlags, 0xDC);

struct CFireManager
{
    static constexpr int32_t MAX_FIRES      = 256;
    static constexpr uint8_t SLOT_ACTIVE    = 0x01;
    static constexpr uint8_t SLOT_SCRIPT    = 0x02;

    uint8_t  m_aFlags[MAX_FIRES];   // +0x0000 (0x0164B030)
    CFire    m_aFires[MAX_FIRES];   // +0x0100 (0x0164B130)
    uint32_t m_nMaxGenerations;     // +0xE100 (0x01659130)
    float    m_aBurnGrid[64 * 64];  // +0xE104 (0x01659134)
    int32_t  m_nNumType3Fires;      // +0x12104 (0x0165D134)

    static CFireManager& Get();

    // 0x00A290F0
    void ExtinguishAllFires();
    // 0x00A29120
    void Shutdown();
    // 0x00A29130
    void ExtinguishPoint(const FireVec3* pPos, float fRadius);
    // 0x00A291E0
    bool ExtinguishPointWithWater(const FireVec3* pPos, float fRadius);
    // 0x00A292B0
    void ExtinguishEntityFires(CEntity* pEntity);
    // 0x00A292F0
    CFire* GetFire(int32_t index);
    // 0x00A29310
    bool HasEnoughFreeFires() const;
    // 0x00A29340
    int32_t GetNumberOfFiresInRange(const FireVec3* pPos, float fRange);
    // 0x00A293E0
    int32_t GetNumberOfFiresInArea(float minX, float minY, float minZ, float maxX, float maxY, float maxZ);
    // 0x00A29480
    CFire* GetClosestFire(const FireVec3* pPos, int32_t unusedArg, bool bIgnoreScriptFires, bool bIncludeBoats, bool bIncludeInterior);
    // 0x00A29570
    CFire* GetEntityFire(const CEntity* pEntity);
    // 0x00A295C0
    float GetDistanceToClosestEntityFire(const CEntity* pEntity, const FireVec3* pPos);
    // 0x00A29680
    void RemoveScriptFire(int32_t index);
    // 0x00A296B0
    void ReleaseScriptFire(int32_t index);
    // 0x00A296D0
    FireVec3* GetScriptFireCoords(FireVec3* pOutPos, int32_t index);
    // 0x00A29700
    bool IsScriptFireExtinguished(int32_t index) const;
    // 0x00A29710
    CFire* GetNextFreeFire(bool bAllowReuse, bool bCheckPtfx);
    // 0x00A29BC0
    bool Init(int32_t initMode);
    // 0x00A29C50
    void CreateScorchMark(const FireVec3* pPos, CEntity* pCulprit);
    // 0x00A29F40
    CFire* StartFire(
        const FireVec3* pPos,
        int32_t         fireType,
        CEntity*        pCulprit,
        bool            bIsScriptFire,
        uint32_t        maxGenerations,
        float           fDuration,
        float           fStrength,
        bool            bFromNetwork);
    // 0x00A2A640
    CFire* StartEntityFire(
        CEntity*        pEntity,
        const FireVec3* pPos,
        const FireVec3* pNormal,
        uint32_t        materialId,
        CEntity*        pCulprit,
        int32_t         fireType,
        bool            bIsScriptFire,
        uint32_t        maxGenerations,
        float           fDuration,
        float           fStrength,
        bool            bFromNetwork);
    // 0x00A2AB80
    int32_t StartScriptFire(const FireVec3* pPos, CEntity* pEntity, uint32_t maxGenerations, float fDuration, float fStrength);

    static void InstallHooks();
};
VALIDATE_SIZE(CFireManager, 0x12108);
VALIDATE_OFFSET(CFireManager, m_aFlags, 0x0000);
VALIDATE_OFFSET(CFireManager, m_aFires, 0x0100);
VALIDATE_OFFSET(CFireManager, m_nMaxGenerations, 0xE100);
VALIDATE_OFFSET(CFireManager, m_aBurnGrid, 0xE104);
VALIDATE_OFFSET(CFireManager, m_nNumType3Fires, 0x12104);

// STL Introsort / Heapsort / Insertion sort helpers for CFire* sorted by m_fDistSqToCam (+0x80)
namespace FireSort
{
    // 0x00A297F0
    CFire** __cdecl UnguardedLinearInsert(CFire** pLast, CFire* pVal, int32_t pred);
    // 0x00A29830
    void __cdecl PushHeap(CFire** pFirst, int32_t holeIdx, int32_t topIdx, CFire* pVal, int32_t pred);
    // 0x00A29E80
    void __cdecl UnguardedInsertionSort(CFire** pFirst, CFire** pLast, int32_t unusedTag, int32_t pred);
    // 0x00A29EB0
    void __cdecl AdjustHeap(CFire** pFirst, int32_t holeIdx, int32_t len, CFire* pVal, int32_t pred);
    // 0x00A2A3F0
    void __cdecl MakeHeapImpl(CFire** pFirst, CFire** pLast, int32_t pred);
    // 0x00A2ACB0
    CFire** __cdecl UnguardedPartition(CFire** pFirst, CFire** pLast, CFire* pPivot, int32_t pred);
    // 0x00A2AD00
    void __cdecl MakeHeap(CFire** pFirst, CFire** pLast, int32_t pred);
    // 0x00A2AD20
    void __cdecl PopHeap(CFire** pFirst, CFire** pLast, int32_t pred);
    // 0x00A2B140
    void __cdecl InsertionSort(CFire** pFirst, CFire** pLast, int32_t unusedTag, int32_t pred);
    // 0x00A2B310
    void __cdecl FinalInsertionSort(CFire** pFirst, CFire** pLast, int32_t pred);
    // 0x00A2B360
    void __cdecl PartialSortImpl(CFire** pFirst, CFire** pMiddle, CFire** pLast, int32_t unusedTag, int32_t pred);
    // 0x00A2B840
    void __cdecl PartialSort(CFire** pFirst, CFire** pMiddle, CFire** pLast, int32_t pred);
    // 0x00A2B860
    void __cdecl IntrosortLoop(CFire** pFirst, CFire** pLast, int32_t unusedTag, int32_t depthLimit, int32_t pred);
    // 0x00A2B930
    void __cdecl Sort(CFire** pFirst, CFire** pLast, int32_t pred);
}
