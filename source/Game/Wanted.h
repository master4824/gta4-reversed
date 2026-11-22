#pragma once

class CPed;
class CVector;

struct CCrimeBeingQd
{
    int32  m_nCrimeType = 0;            // +0x00
    int32  m_nCrimeId = 0;              // +0x04
    uint32 m_nTimeOfQing = 0;           // +0x08
    uint32 m_pad0C = 0;                 // +0x0C
    float  m_vecCoors[4]{};             // +0x10..+0x1F
    uint8  m_bAlreadyReported = 0;      // +0x20
    uint8  m_bPoliceDontReallyCare = 0; // +0x21
    uint8  m_pad22[0x0E]{};             // +0x22..+0x2F
};
VALIDATE_SIZE(CCrimeBeingQd, 0x30);

class CWanted
{
public:
    static inline int32& ms_nMaximumWantedLevel  = Core::StaticRef<int32>(0xF27A14);
    static inline int32& ms_nMaximumChaos        = Core::StaticRef<int32>(0xF27A18);
    static inline int32& ms_nTimeToEscape        = Core::StaticRef<int32>(0xF27A3C);
    static inline int32& ms_nHighestWantedLevel  = Core::StaticRef<int32>(0x153FA54);
    static inline CPed*& ms_pHighestWantedPed    = Core::StaticRef<CPed*>(0x153FA58);
    static inline int32* ms_pWantedCircleBlip    = nullptr;

    uint32        m_nWantedUnk00 = 0;               // +0x000
    uint32        m_nWantedUnk04 = 0;               // +0x004 (pending chaos)
    uint32        m_nLastWantedLevelChangeTime = 0; // +0x008
    uint32        m_nWantedUnk0C = 0;               // +0x00C (accumulated chaos)
    int32         m_nWantedUnk10 = 0;               // +0x010 (delayed apply time, -1 = inactive)
    uint32        m_nWantedUnk14 = 0;               // +0x014 (time outside search radius ms)
    uint32        m_nWantedUnk18 = 0;               // +0x018 (pending crime start time)
    float         m_fMultiplier = 1.0f;             // +0x01C
    uint8         m_nMaxCopCars = 0;                // +0x020
    uint8         m_pad21[0x0F]{};                  // +0x021..+0x02F
    float         m_vecSearchCentre[4]{};           // +0x030..+0x03F
    uint32        m_nWantedUnk40 = 0;               // +0x040 (last seen pos x)
    uint32        m_nWantedUnk44 = 0;               // +0x044 (last seen pos y)
    uint32        m_nWantedUnk48 = 0;               // +0x048 (last seen pos z)
    uint32        m_nWantedUnk4C = 0;               // +0x04C (last seen pos w/pad)
    uint32        m_nLastTimeSeen = 0;              // +0x050
    uint32        m_nWantedUnk54 = 0;               // +0x054 (crime cooldown timestamp)
    uint16        m_nMaxCopHelis = 0;               // +0x058 (roadblock chance: 0/0/0/12/18/24/30)
    uint8         m_nFlags = 0;                     // +0x05A
    uint8         m_nFlags2 = 0;                    // +0x05B
    float         m_fTimeAtWanted2Plus = 0.0f;      // +0x05C
    float         m_fTimeAtWanted6 = 0.0f;          // +0x060
    uint8         m_bTrackingWanted2Plus = 0;       // +0x064
    uint8         m_bTrackingWanted6 = 0;           // +0x065
    uint8         m_pad66[6]{};                     // +0x066..+0x06B
    uint32        m_nWantedUnk6C = 0;               // +0x06C (pending wanted level)
    int32         m_nChaosLevelThreshold = 0;       // +0x070
    uint8         m_pad74[0x0C]{};                  // +0x074..+0x07F
    CCrimeBeingQd m_crimeEntries[16]{};             // +0x080..+0x37F
    uint8         m_nMaxCops = 0;                   // +0x380
    uint8         m_pad381[3]{};                    // +0x381..+0x383
    uint32        m_nWantedLevelEncrypted = 0;      // +0x384
    uint32        m_nChaosEncrypted = 0;            // +0x388
    uint8         m_nWantedUnk38C = 0;              // +0x38C
    uint8         m_pad38D[3]{};                    // +0x38D..+0x38F
    CPed*         m_pPed = nullptr;                 // +0x390
    uint8         m_pad394[0xBC]{};                 // +0x394..+0x44F

    static void InjectHooks();

    CWanted* __thiscall Ctor();
    int32    __thiscall Dtor();
    CPed*    __thiscall SetPed(CPed* ped);
    bool     __thiscall IsTimeSinceLastSeenOver1s() const;
    int32    __thiscall ResetSearchTimers();
    int32    __thiscall GetNumHelisRequired(int32 wantedLevel);
    void     __thiscall ClearCrimes();
    void     __thiscall TriggerPassengerPoliceSpottedSpeech();
    int32    __thiscall GetWantedLevel();
    void     __thiscall SetWantedLevelRaw(int32 level);
    bool     __thiscall Initialise();
    bool     __thiscall Clear();
    void     __thiscall MarkVehicleSpotted(void* vehicle);
    void     __thiscall ReportPendingCrime();
    bool     __thiscall AddCrimeToQ(int32 crimeType, int32 crimeId, const float* pos4, uint8 bAlreadyReported, uint8 bPoliceDontReallyCare);
    void     __thiscall UpdateCopBehavior();
    bool     __thiscall UpdateWantedCircleBlip();
    bool     __thiscall RegisterCrime(int32 crimeType, const float* pos4, int32 crimeId, uint8 bPoliceDontReallyCare);
    bool     __thiscall ReportPlayerLocation(const float* pos4, int32 prevWantedLevel, int32 bMarkVehicle);
    void     __thiscall UpdateWantedLevel(const float* pos4, int32 bMarkVehicle, uint8 bReportLocation);
    void     __thiscall SetWantedLevelWithDelay(const float* pos4, int32 level, int32 delayMs, uint8 bSyncNetwork);
    void     __thiscall SetWantedLevel(int32 level);
    void     __thiscall SetWantedLevelNoDrop(const float* pos4, int32 level, int32 delayMs, uint8 bSyncNetwork);
    void     __thiscall FlushPendingWantedLevel(const float* pos4);
    void     __thiscall ReportCrimeNow(int32 crimeType, const float* pos4, int32 bPoliceDontReallyCare, uint8 bSyncNetwork);
    void     __thiscall RegisterCrimeImmediately(int32 crimeType, const float* pos4, int32 crimeId, int32 bPoliceDontReallyCare);
    void     __thiscall ReportCrimes();
    bool     __thiscall Update(const float* playerPos4, void* playerVehicle);

    static int32 __cdecl SetMaximumWantedLevel(int32 level);
    static int32 __cdecl CountCopsInArea(const CVector* pos, float radius);
    static void  __cdecl UpdateHighestWantedPlayer();
    static CPed* __cdecl GetHighestWantedPed();
    static int32 __cdecl GetLocalPlayerWantedLevelAndPos(float* outPos4);
};

VALIDATE_SIZE(CWanted, 0x450);
VALIDATE_OFFSET(CWanted, m_nLastWantedLevelChangeTime, 0x008);
VALIDATE_OFFSET(CWanted, m_nMaxCopCars, 0x020);
VALIDATE_OFFSET(CWanted, m_vecSearchCentre, 0x030);
VALIDATE_OFFSET(CWanted, m_nWantedUnk40, 0x040);
VALIDATE_OFFSET(CWanted, m_nLastTimeSeen, 0x050);
VALIDATE_OFFSET(CWanted, m_nMaxCopHelis, 0x058);
VALIDATE_OFFSET(CWanted, m_nFlags, 0x05A);
VALIDATE_OFFSET(CWanted, m_nFlags2, 0x05B);
VALIDATE_OFFSET(CWanted, m_nWantedUnk6C, 0x06C);
VALIDATE_OFFSET(CWanted, m_nChaosLevelThreshold, 0x070);
VALIDATE_OFFSET(CWanted, m_crimeEntries, 0x080);
VALIDATE_OFFSET(CWanted, m_nMaxCops, 0x380);
VALIDATE_OFFSET(CWanted, m_nWantedLevelEncrypted, 0x384);
VALIDATE_OFFSET(CWanted, m_nChaosEncrypted, 0x388);
VALIDATE_OFFSET(CWanted, m_nWantedUnk38C, 0x38C);
VALIDATE_OFFSET(CWanted, m_pPed, 0x390);
