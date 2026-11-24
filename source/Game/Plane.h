#pragma once

#include <cstddef>
#include <cstdint>

#include "Game/Automobile.h"

class CEntity;
class CPhysical;
class CVehicle;

struct CPlaneAmbientSoundCone
{
    std::uint8_t  m_aData[0x48];
    void*         m_pMatrix; // +0x48 (0x01647488 stride 0x50)
    std::uint32_t m_nPad4C;
};
static_assert(sizeof(CPlaneAmbientSoundCone) == 0x50);

class CPlane : public CAutomobile
{
public:
    static constexpr std::uintptr_t VTABLE_ADDR        = 0x00D86104;
    static constexpr std::size_t    VTABLE_SLOT_COUNT  = 117;
    static constexpr std::size_t    MAX_AMBIENT_PLANES = 6;

    // CPlane-specific fields starting at +0x1F00
    float         m_fYawControl;      // +0x1F00 (7936)
    float         m_fRollControl;     // +0x1F04 (7940)
    float         m_fPitchControl;    // +0x1F08 (7944)
    float         m_fThrottleControl; // +0x1F0C (7948)
    float         m_fUnk1F10;         // +0x1F10 (7952) - init 1.0f
    std::uint32_t m_nUnk1F14;         // +0x1F14 (7956)
    std::uint32_t m_nUnk1F18;         // +0x1F18 (7960) - cleared in ProcessControl
    std::uint32_t m_nUnk1F1C;         // +0x1F1C (7964)
    float         m_fUnk1F20;         // +0x1F20 (7968) - init 15.0f
    float         m_fUnk1F24;         // +0x1F24 (7972) - init 25.0f
    float         m_fUnk1F28;         // +0x1F28 (7976) - init 20.0f
    std::uint32_t m_nUnk1F2C;         // +0x1F2C (7980)
    std::uint32_t m_nUnk1F30;         // +0x1F30 (7984)
    std::uint32_t m_nUnk1F34;         // +0x1F34 (7988)
    std::uint32_t m_nUnk1F38;         // +0x1F38 (7992)
    float         m_fPropSpeed;       // +0x1F3C (7996)
    float         m_fPropAngle;       // +0x1F40 (8000) - [0, 2*pi)
    float         m_fUnk1F44;         // +0x1F44 (8004)
    std::uint32_t m_nUnk1F48;         // +0x1F48 (8008)
    std::uint32_t m_nUnk1F4C;         // +0x1F4C (8012)
    std::uint32_t m_nUnk1F50;         // +0x1F50 (8016)
    std::uint32_t m_nPad1F54[2];      // +0x1F54 (8020..8027)
    std::uint8_t  m_bUnk1F5C;         // +0x1F5C (8028)
    std::uint8_t  m_nPad1F5D[3];      // +0x1F5D (8029..8031)

    // Lifecycle (0x00A1AEF0, 0x00A1B060, 0x00A1D660)
    CPlane* Ctor(int createdBy);
    void    Dtor();
    CPlane* ScalarDeletingDtor(std::uint8_t flags);

    // Virtual / member overrides (vtable 0x00D86104)
    [[nodiscard]] bool HasControlInput() const;                                                    // 0x00A1B020
    void               SetModelIndex(int modelIndex);                                              // 0x00A1B070
    bool               ProcessControl();                                                           // 0x00A1B080
    int                PreRender();                                                                // 0x00A1B0C0
    void               Nullsub20(int a1, int a2, int a3, int a4, int a5, int a6);                  // 0x00A1B140
    void               ProcessControlInputs(int padIndex);                                         // 0x00A1B260
    void               ProcessFlyingCarStuff(float fTimeStep);                                     // 0x00A1B690
    void               BlowUpCar(CVehicle* culprit, int arg4, char a4, int a5, int a3);            // 0x00A1BAD0
    void*              CreateNetObject(int a2, int a3, char a4, char a5, int a6);                  // 0x00A1C240

    // Ambient airport / sky planes system (same TU)
    [[nodiscard]] static bool IsAmbientPlaneNearPoint(const float* planePos, const float* refPos); // 0x00A1B180
    static int __stdcall      SetAmbientJetRearParam(float value);                                 // 0x00A1B210
    static void               InitAmbientPlanes();                                                 // 0x00A1B950
    static void               ShutdownAmbientPlanes();                                             // 0x00A1BA00
    static int                UpdateTaxiingAmbientPlaneMatrix(CEntity* self, const float* target); // 0x00A1BE50
    static int                UpdateFlyingAmbientPlaneMatrix(CEntity* plane, const float* curPos,
                                                             const float* ahead5m,
                                                             const float* ahead80m);               // 0x00A1C050
    static void               UpdateAmbientPlanes();                                               // 0x00A1C290

    static void InjectHooks();
};

static_assert(sizeof(CAutomobile) == 0x1F00, "CAutomobile size mismatch");
static_assert(offsetof(CPlane, m_fYawControl) == 0x1F00, "CPlane::m_fYawControl offset mismatch");
static_assert(offsetof(CPlane, m_fPropSpeed) == 0x1F3C, "CPlane::m_fPropSpeed offset mismatch");
static_assert(offsetof(CPlane, m_fPropAngle) == 0x1F40, "CPlane::m_fPropAngle offset mismatch");
static_assert(offsetof(CPlane, m_bUnk1F5C) == 0x1F5C, "CPlane::m_bUnk1F5C offset mismatch");
static_assert(sizeof(CPlane) == 0x1F60, "CPlane size mismatch");
