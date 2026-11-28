#pragma once

#include <cstddef>
#include <cstdint>

class CCam;
class CEntity;
class CPed;

class CCamera {
public:
    int32_t m_nActiveCamCount;
    CCam* m_pFinalCam;
    uint32_t m_nUnk08;
    CCam* m_pGameCam;

    static void InjectHooks();

    bool Reset();
    CCam* GetTopActiveCam() const;
    bool DestroyCam(CCam* cam);
    CCam* GetScriptCam() const;
    CCam* GetCutsceneCam() const;
    CCam* GetAimWeaponCam() const;
    CCam* GetViewportsCam() const;
    CCam* GetFpsWeaponCam() const;
    CCam* GetIntermezzoCam() const;
    CCam* GetCinematicCam() const;
    CCam* GetReplayCam() const;
    CCam* GetDebugCam() const;
    CCam* GetFreeCam() const;
    bool DestroyUnusedCams(bool onlyUnmarked);
    static void __fastcall DestroyAllPooledCams(void* pool);
    CCam* CreateCam(int32_t type, uint32_t* outPoolIndex, CCam* copyFromCam);
    bool Shutdown();
};

namespace CCameraAux {

void __fastcall Sub_91EDB0(uint8_t* self, void* edx);
int32_t __fastcall Sub_91F080(void* self, void* edx, uint8_t* a1);

void __fastcall RenderPhase_ReleaseTargets(uint8_t* self, void* edx);
int32_t __fastcall RenderPhase_SetTargetA(uint8_t* self, void* edx, int32_t index, uint32_t target);
int32_t __fastcall RenderPhase_SetTargetB(uint8_t* self, void* edx, int32_t index, uint32_t target);
void __fastcall RenderPhase_SetupViewport(uint8_t* self, void* edx, uint8_t* viewport);
int32_t __fastcall RenderPhase_Execute(uint8_t* self, void* edx);
void __fastcall RenderPhase_ResetUnk8DC(uint8_t* self, void* edx);
int32_t __fastcall RenderPhase_GetState(const uint8_t* self, void* edx);
void __fastcall RenderPhase_ClearTargets(uint8_t* self, void* edx);
int32_t __fastcall RenderPhase_ReflectPlane(uint8_t* self, void* edx, const float* plane);
uint8_t* __fastcall RenderPhase_ScalarDtor(uint8_t* self, void* edx, uint8_t flags);

int32_t CullZones_Init();
int32_t __fastcall CullZone_GetBounds(const int16_t* zone, void* edx, float* outMin, float* outMax);
bool __fastcall CullZone_IsPointInside(const int16_t* zone, void* edx, const float* point);
int32_t CullZones_FindAttributesForCoors(const float* pos);
int32_t CullZones_AddCullZone(
    const float* pos,
    float x1,
    float y1,
    float z1,
    float x2,
    float y2,
    float z2,
    int16_t flags);
uint32_t CullZones_AddMirrorOrTunnelZone(
    const float* pos,
    float x1,
    float y1,
    float z1,
    float x2,
    float y2,
    float z2,
    uint8_t flags,
    float unkFloat,
    float mx,
    float my,
    float mz);
bool CullZones_CamNoRain();
bool CullZones_PlayerNoRain();

int32_t __fastcall Wanted_Dtor(uint8_t* self, void* edx);
CPed* __fastcall Wanted_SetPed(uint8_t* self, void* edx, CPed* ped);
bool __fastcall Wanted_IsTimeSinceLastSeenOver1s(const uint8_t* self, void* edx);
int32_t __fastcall Wanted_ResetSearchTimers(uint8_t* self, void* edx);
int32_t Wanted_SetMaximumWantedLevel(int32_t level);
int32_t __fastcall Wanted_Sub_920DC0(const uint8_t* self, void* edx, int32_t a2);
int32_t Wanted_CountCopsInSphere(const void* pos, float radius);
void __fastcall Wanted_ClearCrimes(uint8_t* self, void* edx);
int32_t __fastcall Wanted_TriggerPoliceSpotSpeech(uint8_t* self, void* edx);
int32_t __fastcall Wanted_GetWantedLevel(const uint8_t* self, void* edx);
void __fastcall Wanted_SetWantedLevelRaw(uint8_t* self, void* edx, int32_t level);
uint8_t* __fastcall Wanted_Ctor(uint8_t* self, void* edx);
int32_t __fastcall Wanted_CheckHeliOrSwat(uint8_t* self, void* edx, uint8_t* veh);
void Wanted_UpdateHighestWantedPed();
uint32_t* __fastcall Wanted_ActivateMinimumWanted(uint8_t* self, void* edx);
bool __fastcall Wanted_ReportCrimeNow(
    uint8_t* self,
    void* edx,
    int32_t crimeType,
    int32_t crimeEntity,
    const float* coors4,
    uint8_t bFlagA0,
    uint8_t bFlagA1);
int32_t __fastcall Wanted_UpdateCops(uint8_t* self, void* edx);
CEntity* Wanted_GetHighestWantedPed();
int32_t Wanted_GetPlayerWantedAndCoors(float* outCoors4);
bool __fastcall Wanted_ReportCrime(
    uint8_t* self,
    void* edx,
    int32_t crimeType,
    const float* coors4,
    int32_t crimeEntity,
    uint8_t bFlagA1);
uint8_t __fastcall Wanted_UpdateLastSeenPos(
    uint8_t* self,
    void* edx,
    const float* pos4,
    int32_t oldWanted,
    int32_t a4);
int32_t __fastcall Wanted_UpdateWantedLevel(
    uint8_t* self,
    void* edx,
    const float* pos4,
    int32_t a3,
    uint8_t notifyPolice);
int32_t __fastcall Wanted_SetWantedLevelNoDrop(
    uint8_t* self,
    void* edx,
    const float* pos4,
    int32_t level,
    int32_t delayMs,
    uint8_t propagateToOccupants);
void __fastcall Wanted_SetWantedLevel(uint8_t* self, void* edx, int32_t level);
}

