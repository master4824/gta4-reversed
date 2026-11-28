#pragma once

#include <cstdint>
#include <cstddef>

#ifndef VALIDATE_SIZE
#define VALIDATE_SIZE(type, size) static_assert(sizeof(type) == (size), #type " size mismatch")
#endif
#ifndef VALIDATE_OFFSET
#define VALIDATE_OFFSET(type, member, offset) static_assert(offsetof(type, member) == (offset), #type "::" #member " offset mismatch")
#endif

namespace Game
{

struct IkVec3
{
    float x;
    float y;
    float z;
};

struct alignas(16) IkVec4
{
    float x;
    float y;
    float z;
    float w;
};

struct alignas(16) IkMat34
{
    IkVec4 right;
    IkVec4 up;
    IkVec4 at;
    IkVec4 pos;
};

struct IkTorsoLimits
{
    float yawMax;     // +0x00
    float yawMin;     // +0x04
    float yawSpeed;   // +0x08
    float pitchMax;   // +0x0C
    float pitchMin;   // +0x10
    float pitchSpeed; // +0x14
};

// VTable 0x00D79218 (??_7CSimpleIkManager@@6B@)
//   slot[0] (+0x00): 0x0094F010 (ScalarDeletingDtor)
//   slot[1] (+0x04): 0x00956D50
//   slot[2] (+0x08): 0x00956D90
class CSimpleIkManager
{
public:
    void*    m_vftable;       // +0x00
    uint8_t  m_pad04[0x0C];   // +0x04
    void*    m_pEntity;       // +0x10
    uint8_t  m_pad14[0x0C];   // +0x14
    IkVec3   m_vecRootOffset; // +0x20
    uint32_t m_pad2C;         // +0x2C
    uint32_t m_nFlags;        // +0x30
    uint8_t  m_pad34[0x0C];   // +0x34

    CSimpleIkManager* Ctor_Impl();
    void              Dtor_Impl();
    CSimpleIkManager* ScalarDeletingDtor_Impl(uint8_t flags);
    void*             SetEntity_Impl(void* entity);
    uint8_t           ApplyRootOffset_Impl();
    int               ApplyTwistBone_Impl(void* entity, int srcBoneTag, int dstBoneTag, float weight, uint8_t invertMode);
    int               UpdateTwistAndRollBones_Impl();
};

VALIDATE_OFFSET(CSimpleIkManager, m_vftable, 0x00);
VALIDATE_OFFSET(CSimpleIkManager, m_pEntity, 0x10);
VALIDATE_OFFSET(CSimpleIkManager, m_vecRootOffset, 0x20);
VALIDATE_OFFSET(CSimpleIkManager, m_nFlags, 0x30);
VALIDATE_SIZE(CSimpleIkManager, 0x40);

// VTable 0x00D79228 (??_7CIkManager@@6B@)
//   slot[0] (+0x00): 0x009501C0 (ScalarDeletingDtor)
//   slot[1] (+0x04): 0x00956F20
//   slot[2] (+0x08): 0x00959A90
class CIkManager : public CSimpleIkManager
{
public:
    void*         m_pPed;              // +0x40
    void*         m_pIkTasks[1];       // +0x44 (indexed via +0x44 + idx*4)
    float         m_fUnk48;            // +0x48
    float         m_fUnk4C;            // +0x4C
    float         m_fUnk50;            // +0x50
    float         m_fUnk54;            // +0x54
    uint32_t      m_pad58[2];          // +0x58
    IkVec3        m_vecPelvisOffset;   // +0x60
    uint32_t      m_pad6C;             // +0x6C
    IkVec4        m_vecGunTarget;      // +0x70
    float         m_fTorsoBlend;       // +0x80
    float         m_fArmYaw;           // +0x84
    float         m_fArmPitch;         // +0x88
    int32_t       m_nTorsoStatus;      // +0x8C
    IkTorsoLimits m_torsoLimits;       // +0x90..+0xA4
    float         m_fTorsoYawOffset;   // +0xA8
    float         m_fTorsoYaw;         // +0xAC
    float         m_fTorsoPitch;       // +0xB0
    float         m_fCurPitchMin;      // +0xB4
    float         m_fCurPitchMax;      // +0xB8
    uint8_t       m_bArmIkActive;      // +0xBC
    uint8_t       m_padBD[3];          // +0xBD
    float         m_fUnkC0;            // +0xC0
    float         m_fUnkC4;            // +0xC4
    uint32_t      m_nHeadLookFlags;    // +0xC8
    float         m_fUnkCC;            // +0xCC
    float         m_fUnkD0;            // +0xD0
    float         m_fUnkD4;            // +0xD4
    float         m_fUnkD8;            // +0xD8
    float         m_fUnkDC;            // +0xDC
    float         m_fHeadYawSpeed;     // +0xE0
    float         m_fHeadYawAccel;     // +0xE4
    float         m_fHeadPitchSpeed;   // +0xE8
    float         m_fHeadPitchAccel;   // +0xEC
    uint32_t      m_nAimTwistFlags;    // +0xF0
    float         m_fAimTwistWeight;   // +0xF4
    float         m_fAimTwistAngle;    // +0xF8
    uint32_t      m_padFC;             // +0xFC
    IkVec3        m_vecUnk100;         // +0x100
    uint32_t      m_pad10C;            // +0x10C
    IkVec3        m_vecUnk110;         // +0x110
    uint32_t      m_pad11C;            // +0x11C
    IkVec3        m_vecLegBlend;       // +0x120
    float         m_fLegUnk12C;        // +0x12C
    float         m_fLegUnk130;        // +0x130
    float         m_fLegUnk134;        // +0x134
    float         m_fLegUnk138;        // +0x138
    float         m_fLegUnk13C;        // +0x13C
    uint8_t       m_bUnk140;           // +0x140
    uint8_t       m_pad141[0x0F];      // +0x141
    IkVec3        m_vecUnk150;         // +0x150
    uint32_t      m_pad15C;            // +0x15C
    IkVec3        m_vecUnk160;         // +0x160
    uint32_t      m_pad16C;            // +0x16C

    CIkManager* Ctor_Impl();
    void        Dtor_Impl();
    CIkManager* ScalarDeletingDtor_Impl(uint8_t flags);
    uint32_t    SetAimTwistParams_Impl(float angle, float weight, uint32_t flags);
    int         SetIkTask_Impl(void* task, int slot);
    void*       GetIkTask_Impl(int slot);
    int         ClearLookAtTask_Impl();
    bool        HasIkTask_Impl(int slot);
    void*       GetIkTaskEntity_Impl(int slot);
    bool        IsLooking_Impl();
    void*       GetLookAtEntity_Impl();
    uint8_t     SetArmIkAngles_Impl(float yaw, float pitch, int unused1, int unused2);
    void        ResetHeadLookSpeeds_Impl(int unused);
    int         CalcAimYawPitch_Impl(const float* targetPos, float* outYaw, float* outPitch);
    void        ResetLegIk_Impl();
    uint8_t     ShouldDisableLegIk_Impl();
    void        SetPitchMin_Impl(float val);
    void        SetPitchMax_Impl(float val);
    float*      ApplyPelvisOffset_Impl();
    uint8_t     ApplyRootHeightOffset_Impl();
    int         ProcessArmAimTwist_Impl();
    void*       AbortIkTask_Impl(int slot, int blendOutTime);
    void*       AbortLookAt_Impl(int blendOutTime);
    void*       AbortLookAtByPriority_Impl(int blendOutTime, int priority);
    int         UpdateYawPitchLimits_Impl(float targetYaw, float targetPitch, float* curYaw, float* curPitch, const IkTorsoLimits* limits);
    int         IsTargetInHeadRange_Impl(const float* targetPos, const float* minAngles, const float* maxAngles);
    int         ProcessHeadLookAt_Impl(void* entity, int unused, const float* targetPos, float blend, int16_t flags, float yawRateDeg, float pitchRateDeg, float* curYaw, float* curPitch);
    uint8_t     PointGunAtPosition_Impl(const float* targetPos, float unusedTime);
    int         ProcessTorsoAim_Impl();
};

VALIDATE_OFFSET(CIkManager, m_pPed, 0x40);
VALIDATE_OFFSET(CIkManager, m_pIkTasks, 0x44);
VALIDATE_OFFSET(CIkManager, m_vecPelvisOffset, 0x60);
VALIDATE_OFFSET(CIkManager, m_vecGunTarget, 0x70);
VALIDATE_OFFSET(CIkManager, m_fArmYaw, 0x84);
VALIDATE_OFFSET(CIkManager, m_torsoLimits, 0x90);
VALIDATE_OFFSET(CIkManager, m_fCurPitchMin, 0xB4);
VALIDATE_OFFSET(CIkManager, m_bArmIkActive, 0xBC);
VALIDATE_OFFSET(CIkManager, m_nHeadLookFlags, 0xC8);
VALIDATE_OFFSET(CIkManager, m_fHeadYawSpeed, 0xE0);
VALIDATE_OFFSET(CIkManager, m_nAimTwistFlags, 0xF0);
VALIDATE_OFFSET(CIkManager, m_vecLegBlend, 0x120);
VALIDATE_OFFSET(CIkManager, m_fLegUnk134, 0x134);
VALIDATE_OFFSET(CIkManager, m_bUnk140, 0x140);
VALIDATE_OFFSET(CIkManager, m_vecUnk160, 0x160);
VALIDATE_SIZE(CIkManager, 0x170);

class CTaskSimpleIK
{
public:
    void*    m_vftable;       // +0x00
    uint8_t  m_pad04[0x10];   // +0x04
    void*    m_pTargetEntity; // +0x14
    uint8_t  m_pad18[0x08];   // +0x18
    int32_t  m_nTimer;        // +0x20
    int32_t  m_nBlendInTime;  // +0x24
    int32_t  m_nBlendOutTime; // +0x28
    uint8_t  m_pad2C[0x24];   // +0x2C
    float    m_fBlend;        // +0x50
    float    m_fTargetBlend;  // +0x54
    uint32_t m_pad58;         // +0x58
    uint32_t m_nFlags;        // +0x5C
    uint32_t m_pad60;         // +0x60
    int32_t  m_nPriority;     // +0x64

    void ClearActiveFlag_Impl(int unused);
    int  BlendIn_Impl(int blendInTime);
    int  BlendOut_Impl(int blendOutTime);
};

VALIDATE_OFFSET(CTaskSimpleIK, m_pTargetEntity, 0x14);
VALIDATE_OFFSET(CTaskSimpleIK, m_nTimer, 0x20);
VALIDATE_OFFSET(CTaskSimpleIK, m_nBlendInTime, 0x24);
VALIDATE_OFFSET(CTaskSimpleIK, m_nBlendOutTime, 0x28);
VALIDATE_OFFSET(CTaskSimpleIK, m_fBlend, 0x50);
VALIDATE_OFFSET(CTaskSimpleIK, m_fTargetBlend, 0x54);
VALIDATE_OFFSET(CTaskSimpleIK, m_nFlags, 0x5C);
VALIDATE_OFFSET(CTaskSimpleIK, m_nPriority, 0x64);

namespace IkManager
{
    void InstallHooks();
}

} // namespace Game
