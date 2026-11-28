#include "StdInc.h"
#include "Game/IkManager.h"
#include "Core/Hook.h"
#include "Core/Log.h"

#include <cmath>
#include <cstring>

namespace Game
{

namespace
{

constexpr uintptr_t VTABLE_CSimpleIkManager = 0x00D79218;
constexpr uintptr_t VTABLE_CIkManager       = 0x00D79228;

inline int GetBoneIndexByTag(void* entity, int boneTag)
{
    const int16_t modelIdx = *reinterpret_cast<const int16_t*>(reinterpret_cast<uintptr_t>(entity) + 0x2E);
    void** modelInfoTable = &Core::StaticRef<void*>(0x015F73B0);
    void* modelInfo = modelInfoTable[modelIdx];
    using GetBoneIdxFn = int(__thiscall*)(void*, int);
    auto fn = (*reinterpret_cast<GetBoneIdxFn**>(modelInfo))[14]; // +0x38
    return fn(modelInfo, boneTag);
}

inline void* GetEntitySkeleton(void* entity)
{
    using GetFragInstFn = void*(__thiscall*)(void*);
    auto getFrag = (*reinterpret_cast<GetFragInstFn**>(entity))[40]; // +0xA0
    void* fragInst = getFrag(entity);
    if (fragInst)
    {
        fragInst = getFrag(entity);
        using GetSkelFn = void*(__thiscall*)(void*);
        auto getSkel = (*reinterpret_cast<GetSkelFn**>(fragInst))[56]; // +0xE0
        return getSkel(fragInst);
    }
    return *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(entity) + 0x100);
}

inline void Copy3x3(float* dst, const float* src)
{
    dst[0]  = src[0];  dst[1]  = src[1];  dst[2]  = src[2];
    dst[4]  = src[4];  dst[5]  = src[5];  dst[6]  = src[6];
    dst[8]  = src[8];  dst[9]  = src[9];  dst[10] = src[10];
}

inline void Copy3x4(float* dst, const float* src)
{
    Copy3x3(dst, src);
    dst[12] = src[12]; dst[13] = src[13]; dst[14] = src[14];
}

// dst_3x3 = dst_3x3 * transpose(parent_3x3)
inline void Mul3x3TransposeInPlace(float* dst, const float* parent)
{
    for (int row = 0; row < 3; ++row)
    {
        float* r = dst + row * 4;
        const float x = r[0];
        const float y = r[1];
        const float z = r[2];
        r[0] = x * parent[0] + y * parent[1] + z * parent[2];
        r[1] = x * parent[4] + y * parent[5] + z * parent[6];
        r[2] = x * parent[8] + y * parent[9] + z * parent[10];
    }
}

inline void NormalizeVec3(float& x, float& y, float& z)
{
    const float lenSq = x * x + y * y + z * z;
    const float invLen = (lenSq != 0.0f) ? (1.0f / std::sqrt(lenSq)) : 0.0f;
    x *= invLen;
    y *= invLen;
    z *= invLen;
}

inline void CrossWithGlobalUpAndNormalize(float vx, float vy, float vz, float* outAxis)
{
    const float upX = Core::StaticRef<float>(0x0108A330);
    const float upY = Core::StaticRef<float>(0x0108A334);
    const float upZ = Core::StaticRef<float>(0x0108A338);

    float ax = vy * upZ - vz * upY;
    float ay = vz * upX - vx * upZ;
    float az = vx * upY - vy * upX;
    NormalizeVec3(ax, ay, az);
    outAxis[0] = ax;
    outAxis[1] = ay;
    outAxis[2] = az;
}

// 0x0094E7F0 — ClampEulerAngles (__cdecl)
void __cdecl ClampEulerAngles_Hook(float* euler, const float* minEuler, const float* maxEuler)
{
    euler[0] = static_cast<float>(Core::Hook::Call<double>(0x005C9140, euler[0], minEuler[0], maxEuler[0]));
    euler[1] = static_cast<float>(Core::Hook::Call<double>(0x005C9140, euler[1], minEuler[1], maxEuler[1]));
    euler[2] = static_cast<float>(Core::Hook::Call<double>(0x005C9140, euler[2], minEuler[2], maxEuler[2]));
}

// 0x0094EAC0 — ApproachValue (__cdecl)
double __cdecl ApproachValue_Hook(float cur, float target, float step)
{
    const float diff = target - cur;
    const float absDiff = std::fabs(diff);
    if (step > absDiff || (absDiff > step * 200.0f && step > 0.02f))
        return target;
    return (diff >= 0.0f) ? static_cast<double>(cur + step) : static_cast<double>(cur - step);
}

// 0x0094ED40 — MatrixToEulerXYZ (__thiscall via __fastcall)
float* __fastcall MatrixToEulerXYZ_Hook(const float* mat, void* /*edx*/, float* outEuler)
{
    alignas(16) float tmp[16];
    Copy3x4(tmp, mat);
    Core::Hook::CallMethod<int>(0x004A14C0, tmp);

    outEuler[0] = static_cast<float>(std::atan2(static_cast<double>(tmp[6]), static_cast<double>(tmp[10])));
    outEuler[1] = static_cast<float>(std::asin(static_cast<double>(-0.0f - tmp[2])));
    outEuler[2] = static_cast<float>(std::atan2(static_cast<double>(tmp[1]), static_cast<double>(tmp[0])));
    return outEuler;
}

// 0x0094EE40 — GetEntityBoneWorldMatrix (__thiscall on CEntity*)
void* __fastcall GetEntityBoneWorldMatrix_Hook(void* entity, void* /*edx*/, int boneIdx, float* outMat)
{
    void* skel = GetEntitySkeleton(entity);
    if (!skel)
    {
        void** ppMat = reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(entity) + 0x20);
        if (!*ppMat)
        {
            Core::Hook::CallMethod<void>(0x009EA460, entity);
            Core::Hook::CallMethod<void>(0x009E9440, reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(entity) + 0x10), *ppMat);
        }
        Copy3x4(outMat, static_cast<const float*>(*ppMat));
        return outMat;
    }

    outMat[0]  = 1.0f; outMat[1]  = 0.0f; outMat[2]  = 0.0f;
    outMat[4]  = 0.0f; outMat[5]  = 1.0f; outMat[6]  = 0.0f;
    outMat[8]  = 0.0f; outMat[9]  = 0.0f; outMat[10] = 1.0f;
    outMat[12] = 0.0f; outMat[13] = 0.0f; outMat[14] = 0.0f;

    skel = GetEntitySkeleton(entity);
    uintptr_t skelData = *reinterpret_cast<uintptr_t*>(reinterpret_cast<uintptr_t>(skel) + 0x04);
    uintptr_t boneData = *reinterpret_cast<uintptr_t*>(skelData) + 0xE0u * static_cast<uint32_t>(boneIdx);

    const uint16_t selfIdx = *reinterpret_cast<const uint16_t*>(boneData + 0x14);
    const float* localMat = Core::Hook::CallMethod<const float*>(0x004D9100, entity, static_cast<int>(selfIdx));
    Copy3x4(outMat, localMat);

    for (uintptr_t parent = *reinterpret_cast<uintptr_t*>(boneData + 0x10); parent != 0; parent = *reinterpret_cast<uintptr_t*>(parent + 0x10))
    {
        const uint16_t parentIdx = *reinterpret_cast<const uint16_t*>(parent + 0x14);
        const float* pMat = Core::Hook::CallMethod<const float*>(0x004D9100, entity, static_cast<int>(parentIdx));
        Core::Hook::CallMethod<float*>(0x00513430, outMat, pMat);
    }

    void** ppMat = reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(entity) + 0x20);
    if (!*ppMat)
    {
        Core::Hook::CallMethod<void>(0x009EA460, entity);
        Core::Hook::CallMethod<void>(0x009E9440, reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(entity) + 0x10), *ppMat);
    }
    return Core::Hook::CallMethod<void*>(0x00513430, outMat, *ppMat);
}

// 0x0094F170 — CopyBoneMatrix (__stdcall)
int __stdcall CopyBoneMatrix_Hook(void* entity, int srcBoneTag, int dstBoneTag)
{
    int srcIdx = GetBoneIndexByTag(entity, srcBoneTag);
    if (srcIdx == 0xFF)
        return srcIdx;

    int dstIdx = GetBoneIndexByTag(entity, dstBoneTag);
    if (dstIdx == 0xFF)
        return dstIdx;

    dstIdx = GetBoneIndexByTag(entity, dstBoneTag);
    float* dstMat = Core::Hook::CallMethod<float*>(0x00447A60, entity, dstIdx);

    srcIdx = GetBoneIndexByTag(entity, srcBoneTag);
    const float* srcMat = Core::Hook::CallMethod<const float*>(0x00447A60, entity, srcIdx);

    Core::Hook::CallMethod<float*>(0x00439D50, dstMat, srcMat);
    return reinterpret_cast<int>(srcMat);
}

// 0x0094F3D0 — ApplyRollBone (__stdcall)
int __stdcall ApplyRollBone_Hook(void* entity, int srcBoneTag, int refBoneTag, int dstBoneTag, float rollScale)
{
    int idx = GetBoneIndexByTag(entity, srcBoneTag);
    if (idx == 0xFF)
        return idx;
    idx = GetBoneIndexByTag(entity, refBoneTag);
    if (idx == 0xFF)
        return idx;
    idx = GetBoneIndexByTag(entity, dstBoneTag);
    if (idx == 0xFF)
        return idx;

    const int srcBoneIdx = GetBoneIndexByTag(entity, srcBoneTag);
    const float* srcGlobal = Core::Hook::CallMethod<const float*>(0x00447A60, entity, srcBoneIdx);
    const uintptr_t skelData = Core::Hook::CallMethod<uintptr_t>(0x00447AE0, entity);
    const int srcParentIdx = reinterpret_cast<const int*>(*reinterpret_cast<uintptr_t*>(skelData + 4))[srcBoneIdx];
    const float* srcParentGlobal = Core::Hook::CallMethod<const float*>(0x00447A60, entity, srcParentIdx);

    alignas(16) float tmpMat[16];
    alignas(16) float srcEuler[4];
    Core::Hook::CallMethod<float*>(0x00441ED0, tmpMat, srcGlobal);
    Core::Hook::CallMethod<float*>(0x0063D300, tmpMat, srcParentGlobal);
    MatrixToEulerXYZ_Hook(tmpMat, nullptr, srcEuler);

    const int refBoneIdx = GetBoneIndexByTag(entity, refBoneTag);
    const float* refGlobal = Core::Hook::CallMethod<const float*>(0x00447A60, entity, refBoneIdx);
    const uintptr_t skelData2 = Core::Hook::CallMethod<uintptr_t>(0x00447AE0, entity);
    const int refParentIdx = reinterpret_cast<const int*>(*reinterpret_cast<uintptr_t*>(skelData2 + 4))[refBoneIdx];
    const float* refParentGlobal = Core::Hook::CallMethod<const float*>(0x00447A60, entity, refParentIdx);

    alignas(16) float refEuler[4];
    Core::Hook::CallMethod<float*>(0x00441ED0, tmpMat, refGlobal);
    Core::Hook::CallMethod<float*>(0x0063D300, tmpMat, refParentGlobal);
    MatrixToEulerXYZ_Hook(tmpMat, nullptr, refEuler);

    const uintptr_t skelData3 = Core::Hook::CallMethod<uintptr_t>(0x00447AE0, entity);
    const float defaultRoll = *reinterpret_cast<const float*>(*reinterpret_cast<uintptr_t*>(skelData3) + 0xE0u * static_cast<uint32_t>(refBoneIdx) + 0x30);

    alignas(16) float dstEuler[4];
    dstEuler[1] = srcEuler[1];
    dstEuler[2] = srcEuler[2];
    const float delta = static_cast<float>(Core::Hook::Call<double>(0x00A4E400, refEuler[0] - defaultRoll));
    dstEuler[0] = static_cast<float>(Core::Hook::Call<double>(0x00A4E400, delta * rollScale + srcEuler[0]));

    const int dstBoneIdx = GetBoneIndexByTag(entity, dstBoneTag);
    float* dstGlobal = Core::Hook::CallMethod<float*>(0x00447A60, entity, dstBoneIdx);
    Core::Hook::CallMethod<void>(0x0042F8A0, dstGlobal, dstEuler);
    const int res = reinterpret_cast<int>(Core::Hook::CallMethod<float*>(0x00424CA0, dstGlobal, srcParentGlobal));

    dstGlobal[12] = srcGlobal[12];
    dstGlobal[13] = srcGlobal[13];
    dstGlobal[14] = srcGlobal[14];
    dstGlobal[15] = srcGlobal[15];
    return res;
}

} // namespace

// ============================================================================
// CSimpleIkManager
// ============================================================================

// 0x0094E470
CSimpleIkManager* CSimpleIkManager::Ctor_Impl()
{
    m_vftable = reinterpret_cast<void*>(Core::Rebase(VTABLE_CSimpleIkManager));
    m_pEntity = nullptr;
    const float* defOff = &Core::StaticRef<float>(0x0108A340);
    m_vecRootOffset.x = defOff[0];
    m_vecRootOffset.y = defOff[1];
    m_vecRootOffset.z = defOff[2];
    m_nFlags = 0;
    return this;
}

// 0x0094E4B0
void CSimpleIkManager::Dtor_Impl()
{
    m_vftable = reinterpret_cast<void*>(Core::Rebase(VTABLE_CSimpleIkManager));
}

// 0x0094F010
CSimpleIkManager* CSimpleIkManager::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Dtor_Impl();
    if ((flags & 1) != 0)
        Core::Hook::Call<void>(0x005B1C10, this);
    return this;
}

// 0x0094E4C0
void* CSimpleIkManager::SetEntity_Impl(void* entity)
{
    m_pEntity = entity;
    return entity;
}

// 0x0094F030
uint8_t CSimpleIkManager::ApplyRootOffset_Impl()
{
    const uintptr_t ent = reinterpret_cast<uintptr_t>(m_pEntity);
    const uint32_t entType = (*reinterpret_cast<const uint32_t*>(ent + 0x28) >> 6) & 0xF;
    const bool isPedOrDummy = (entType == 3 || entType == 6);
    const uint8_t* animBlender = *reinterpret_cast<const uint8_t**>(ent + 0x78);
    const bool hasBlenderFlag = (animBlender != nullptr && (*animBlender & 2) != 0);

    if (!isPedOrDummy || !hasBlenderFlag)
        return static_cast<uint8_t>(hasBlenderFlag ? 1 : 0);

    const int rootBoneIdx = GetBoneIndexByTag(m_pEntity, 0);
    const uintptr_t skelData = Core::Hook::CallMethod<uintptr_t>(0x00447AE0, m_pEntity);
    const uintptr_t boneData = *reinterpret_cast<uintptr_t*>(skelData) + 0xE0u * static_cast<uint32_t>(rootBoneIdx);
    if (!boneData)
        return 0;

    float* localMat = Core::Hook::CallMethod<float*>(0x004D9100, m_pEntity, rootBoneIdx);
    const float curZ = localMat[14];
    float addX = 0.0f;
    float addY = 0.0f;
    float addZ = *reinterpret_cast<const float*>(boneData + 0x28);

    if (curZ < -0.40000001f)
    {
        float t = (-0.40000001f - curZ) * Core::StaticRef<float>(0x00F2A7F0);
        if (t < 0.0f) t = 0.0f;
        else if (t > 1.0f) t = 1.0f;

        const float invT = 1.0f - t;
        const float w = 1.0f - invT;
        addX = invT * 0.0f + Core::StaticRef<float>(0x00F2A7E0) * w;
        addY = invT * 0.0f + Core::StaticRef<float>(0x00F2A7E4) * w;
        addZ = addZ * invT + Core::StaticRef<float>(0x00F2A7E8) * w;
    }

    localMat[12] += addX;
    localMat[13] += addY;
    localMat[14] += addZ;
    return static_cast<uint8_t>(reinterpret_cast<uintptr_t>(localMat) & 0xFF);
}

// 0x0094F200
int CSimpleIkManager::ApplyTwistBone_Impl(void* entity, int srcBoneTag, int dstBoneTag, float weight, uint8_t invertMode)
{
    int res = GetBoneIndexByTag(entity, srcBoneTag);
    if (res == 0xFF)
        return res;

    res = GetBoneIndexByTag(entity, dstBoneTag);
    if (res == 0xFF)
        return res;

    const int srcBoneIdx = GetBoneIndexByTag(entity, srcBoneTag);
    const float* srcGlobal = Core::Hook::CallMethod<const float*>(0x00447A60, entity, srcBoneIdx);
    const uintptr_t skelData = Core::Hook::CallMethod<uintptr_t>(0x00447AE0, entity);
    const int parentIdx = reinterpret_cast<const int*>(*reinterpret_cast<uintptr_t*>(skelData + 4))[srcBoneIdx];
    const float* parentGlobal = Core::Hook::CallMethod<const float*>(0x00447A60, entity, parentIdx);

    alignas(16) float tmpMat[16];
    alignas(16) float euler[4];
    Core::Hook::CallMethod<float*>(0x00441ED0, tmpMat, srcGlobal);
    Core::Hook::CallMethod<float*>(0x0063D300, tmpMat, parentGlobal);
    MatrixToEulerXYZ_Hook(tmpMat, nullptr, euler);

    using VFunc9 = uint8_t(__thiscall*)(void*);
    const bool hasV9 = ((*reinterpret_cast<VFunc9**>(entity))[9](entity) != 0);
    bool overrideWeight = false;
    if (hasV9 && m_pEntity)
    {
        const uintptr_t sub290 = *reinterpret_cast<const uintptr_t*>(reinterpret_cast<uintptr_t>(m_pEntity) + 0x290);
        if (sub290 && ((*reinterpret_cast<const uint32_t*>(sub290 + 0x30) >> 8) & 1) != 0)
            overrideWeight = true;
    }

    if (invertMode)
    {
        const float w = overrideWeight ? 0.0f : weight;
        euler[0] = static_cast<float>(Core::Hook::Call<double>(0x00A4E400, euler[0] * w + 3.1415927f));
        euler[1] = 0.0f;
        euler[2] = 0.0f;
    }
    else
    {
        const float w = overrideWeight ? 1.0f : weight;
        euler[0] *= w;
    }

    const int dstBoneIdx = GetBoneIndexByTag(entity, dstBoneTag);
    float* dstGlobal = Core::Hook::CallMethod<float*>(0x00447A60, entity, dstBoneIdx);
    Core::Hook::CallMethod<void>(0x0042F8A0, dstGlobal, euler);
    res = reinterpret_cast<int>(Core::Hook::CallMethod<float*>(0x00424CA0, dstGlobal, parentGlobal));

    if (!invertMode)
    {
        dstGlobal[12] = srcGlobal[12];
        dstGlobal[13] = srcGlobal[13];
        dstGlobal[14] = srcGlobal[14];
        dstGlobal[15] = srcGlobal[15];
    }
    return res;
}

// 0x0094F5D0
int CSimpleIkManager::UpdateTwistAndRollBones_Impl()
{
    void* skel = GetEntitySkeleton(m_pEntity);
    const int bone18 = GetBoneIndexByTag(m_pEntity, 0x18);
    if (bone18 != 0xFF)
    {
        const uintptr_t skelData = *reinterpret_cast<uintptr_t*>(reinterpret_cast<uintptr_t>(skel) + 4);
        const uintptr_t boneData = *reinterpret_cast<uintptr_t*>(skelData) + 0xE0u * static_cast<uint32_t>(bone18);
        if (boneData)
        {
            const uintptr_t parent = *reinterpret_cast<uintptr_t*>(boneData + 0x10);
            if (parent)
            {
                const uint16_t boneId = *reinterpret_cast<const uint16_t*>(parent + 0x16);
                if (boneId == 0x36A1 || boneId == 0x04B4)
                {
                    const float w = Core::StaticRef<float>(0x00F2A6CC);
                    const int srcTag = (GetBoneIndexByTag(m_pEntity, 0x1A) == 0xFF) ? 6 : 7;
                    ApplyTwistBone_Impl(m_pEntity, srcTag, 0x18, w, 0);
                }
            }
        }
    }

    ApplyTwistBone_Impl(m_pEntity, 0x0D, 0x1A, Core::StaticRef<float>(0x00F2A6D8), 0);
    ApplyTwistBone_Impl(m_pEntity, 0x09, 0x1D, Core::StaticRef<float>(0x00F2A6D8), 0);
    ApplyTwistBone_Impl(m_pEntity, 0x0D, 0x19, Core::StaticRef<float>(0x00F2A6D4), 1);
    ApplyTwistBone_Impl(m_pEntity, 0x09, 0x1C, Core::StaticRef<float>(0x00F2A6D4), 1);
    ApplyRollBone_Hook(m_pEntity, 0x0E, 0x0F, 0x1B, Core::StaticRef<float>(0x00F2A6D0));
    ApplyRollBone_Hook(m_pEntity, 0x0A, 0x0B, 0x1E, Core::StaticRef<float>(0x00F2A6D0));
    CopyBoneMatrix_Hook(m_pEntity, 0x11, 0x1F);
    const int res = CopyBoneMatrix_Hook(m_pEntity, 0x15, 0x20);
    m_nFlags &= ~0x100u;
    return res;
}

// ============================================================================
// CIkManager
// ============================================================================

// 0x0094E500
CIkManager* CIkManager::Ctor_Impl()
{
    CSimpleIkManager::Ctor_Impl();
    m_vftable = reinterpret_cast<void*>(Core::Rebase(VTABLE_CIkManager));
    m_pPed = nullptr;

    m_vecRootOffset.x = 1.0f;
    m_vecRootOffset.y = 1.0f;
    m_vecRootOffset.z = 1.0f;

    m_fUnk48 = 0.0f;
    m_fUnk4C = 0.0f;
    m_fUnk50 = 0.0f;
    m_fUnk54 = 0.0f;

    m_vecPelvisOffset = { 0.0f, 0.0f, 0.0f };
    m_vecGunTarget.x = 0.0f;
    m_vecGunTarget.y = 0.0f;
    m_vecGunTarget.z = 0.0f;

    m_fTorsoBlend = 0.0f;
    m_fArmYaw = 0.0f;
    m_fArmPitch = 0.0f;
    m_nTorsoStatus = 1;

    m_torsoLimits.yawMax     = Core::StaticRef<float>(0x00F2A6B4);
    m_torsoLimits.yawMin     = Core::StaticRef<float>(0x00F2A6B8);
    m_torsoLimits.yawSpeed   = Core::StaticRef<float>(0x00F2A6BC);
    m_torsoLimits.pitchMax   = Core::StaticRef<float>(0x00F2A6C0);
    m_torsoLimits.pitchMin   = Core::StaticRef<float>(0x00F2A6C4);
    m_torsoLimits.pitchSpeed = Core::StaticRef<float>(0x00F2A6C8);

    m_fTorsoYawOffset = 0.0f;
    m_fTorsoYaw       = 0.0f;
    m_fTorsoPitch     = 0.0f;
    m_fCurPitchMin    = Core::StaticRef<float>(0x00F2A6C4);
    m_fCurPitchMax    = Core::StaticRef<float>(0x00F2A6C0);
    m_bArmIkActive    = 0;

    m_nAimTwistFlags  = 0;
    m_fUnkC0          = 0.0f;
    m_fUnkC4          = 0.0f;
    m_nHeadLookFlags  = 1;
    m_fUnkCC          = 0.0f;
    m_fUnkD0          = 0.0f;
    m_fUnkD4          = 0.0f;
    m_fHeadYawSpeed   = 0.0f;
    m_fHeadYawAccel   = 0.0f;
    m_fHeadPitchSpeed = 0.0f;
    m_fHeadPitchAccel = 0.0f;
    m_fAimTwistWeight = 0.0f;
    m_fAimTwistAngle  = 0.0f;
    m_fUnkD8          = 0.0f;
    m_fUnkDC          = 0.0f;

    m_vecLegBlend = { 0.0f, 0.0f, 0.0f };
    m_vecUnk100   = { 0.0f, 0.0f, 0.0f };
    m_vecUnk110   = { 0.0f, 0.0f, 0.0f };

    m_bUnk140    = 0;
    m_fLegUnk130 = 0.0f;
    m_fLegUnk134 = -1.0f;
    m_fLegUnk12C = 0.0f;

    m_vecUnk150 = { 0.0f, 0.0f, 0.0f };
    m_vecUnk160 = { 0.0f, 0.0f, 0.0f };
    return this;
}

// 0x0094E740
void CIkManager::Dtor_Impl()
{
    m_vftable = reinterpret_cast<void*>(Core::Rebase(VTABLE_CIkManager));
    CSimpleIkManager::Dtor_Impl();
}

// 0x009501C0
CIkManager* CIkManager::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Dtor_Impl();
    if ((flags & 1) != 0)
        Core::Hook::Call<void>(0x005B1C10, this);
    return this;
}

// 0x0094E4D0
uint32_t CIkManager::SetAimTwistParams_Impl(float angle, float weight, uint32_t flags)
{
    const uint32_t result = flags | 1u;
    m_fAimTwistAngle  = angle;
    m_nAimTwistFlags  = result;
    m_fAimTwistWeight = weight;
    return result;
}

// 0x0094E750
int CIkManager::SetIkTask_Impl(void* task, int slot)
{
    m_pIkTasks[slot] = task;
    return slot;
}

// 0x0094E760
void* CIkManager::GetIkTask_Impl(int slot)
{
    return m_pIkTasks[slot];
}

// 0x0094E770
int CIkManager::ClearLookAtTask_Impl()
{
    void* task = m_pIkTasks[0];
    int result = 0;
    if (task)
    {
        using DtorFn = int(__thiscall*)(void*, int);
        result = (*reinterpret_cast<DtorFn**>(task))[0](task, 1);
        m_pIkTasks[0] = nullptr;
    }
    return result;
}

// 0x0094E790
bool CIkManager::HasIkTask_Impl(int slot)
{
    return GetIkTask_Impl(slot) != nullptr;
}

// 0x0094E7B0
void* CIkManager::GetIkTaskEntity_Impl(int slot)
{
    void* task = GetIkTask_Impl(slot);
    if (!task)
        return nullptr;
    return *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(task) + 0x14);
}

// 0x0094E7D0
bool CIkManager::IsLooking_Impl()
{
    return HasIkTask_Impl(0);
}

// 0x0094E7E0
void* CIkManager::GetLookAtEntity_Impl()
{
    return GetIkTaskEntity_Impl(0);
}

// 0x0094E860
uint8_t CIkManager::SetArmIkAngles_Impl(float yaw, float pitch, int /*unused1*/, int /*unused2*/)
{
    m_fArmYaw      = yaw;
    m_fArmPitch    = pitch;
    m_bArmIkActive = 1;
    return 1;
}

// 0x0094E890
void CIkManager::ResetHeadLookSpeeds_Impl(int /*unused*/)
{
    m_fHeadYawAccel   = 0.0f;
    m_fHeadYawSpeed   = Core::StaticRef<float>(0x00F2A6F8);
    m_fHeadPitchAccel = 0.0f;
    m_fHeadPitchSpeed = Core::StaticRef<float>(0x00F2A704);
}

// 0x0094E8D0
int CIkManager::CalcAimYawPitch_Impl(const float* targetPos, float* outYaw, float* outPitch)
{
    const uintptr_t ped = reinterpret_cast<uintptr_t>(m_pPed);
    const int32_t slotIdx = *reinterpret_cast<const int32_t*>(ped + 0x2C8);
    const int32_t weaponType = *reinterpret_cast<const int32_t*>(ped + 0x2B0 + (slotIdx + 5) * 12);
    const uintptr_t weaponInfo = Core::Hook::Call<uintptr_t>(0x00924E80, weaponType);

    const float* pedMat = *reinterpret_cast<const float**>(ped + 0x20);
    float ox = pedMat[12];
    float oy = pedMat[13];
    float oz = pedMat[14];

    const bool isCrouched = (Core::Hook::CallMethod<uint8_t>(0x0089C780, m_pPed) != 0);
    pedMat = *reinterpret_cast<const float**>(ped + 0x20);
    const float offX = *reinterpret_cast<const float*>(weaponInfo + (isCrouched ? 0x50 : 0x40));
    const float offZ = *reinterpret_cast<const float*>(weaponInfo + (isCrouched ? 0x58 : 0x48));

    ox = (pedMat[0] * offX + ox) + pedMat[8] * offZ;
    oy = (pedMat[1] * offX + oy) + pedMat[9] * offZ;
    oz = (pedMat[2] * offX + oz) + pedMat[10] * offZ;

    *outYaw = static_cast<float>(Core::Hook::Call<double>(0x00A4E320, targetPos[0], targetPos[1], ox, oy));
    const float dx = ox - targetPos[0];
    const float dy = oy - targetPos[1];
    const float distXY = std::sqrt(dy * dy + dx * dx);
    *outPitch = -static_cast<float>(Core::Hook::Call<double>(0x00A4E320, targetPos[2], distXY, oz, 0.0f));
    return 0;
}

// 0x0094EB30
void CIkManager::ResetLegIk_Impl()
{
    m_vecLegBlend = { 0.0f, 0.0f, 0.0f };
    m_fLegUnk138  = 0.0f;
    m_fLegUnk13C  = 0.0f;
    m_fLegUnk134  = -1.0f;
    m_fLegUnk130  = 0.0f;
    m_fLegUnk12C  = 0.0f;
}

// 0x0094EB80
uint8_t CIkManager::ShouldDisableLegIk_Impl()
{
    const uintptr_t ped = reinterpret_cast<uintptr_t>(m_pPed);
    if (((*reinterpret_cast<const uint32_t*>(ped + 0xBF0) >> 2) & 1u) != 0)
        return 1;

    const bool condPlayer = (*reinterpret_cast<const uint8_t*>(ped + 0x218) != 0 ||
                             *reinterpret_cast<const uint8_t*>(ped + 0x219) == 0) &&
                            ((*reinterpret_cast<const uint32_t*>(ped + 0x264) & 0x20000000u) == 0);
    const void* physInst = *reinterpret_cast<void**>(ped + 0x38);
    const bool isRagdoll = (physInst != nullptr && physInst == *reinterpret_cast<void**>(ped + 0x7C4));

    if (condPlayer ||
        isRagdoll ||
        *reinterpret_cast<const int32_t*>(ped + 0x7C8) > 4 ||
        (*reinterpret_cast<const uint8_t*>(ped + 0x118) & 1u) != 0 ||
        (*reinterpret_cast<const uint8_t*>(ped + 0x1E2) & 0x0Fu) >= 2u)
    {
        m_nFlags |= 8u;
        return 1;
    }

    const uintptr_t intel = *reinterpret_cast<const uintptr_t*>(ped + 0x224);
    const uint8_t hasTask32E = Core::Hook::CallMethod<uint8_t>(0x00426910, reinterpret_cast<void*>(intel + 0x2E0), 0x32E, static_cast<uint8_t>(0));
    const uint8_t hasEventFE = Core::Hook::CallMethod<uint8_t>(0x009C26C0, reinterpret_cast<void*>(intel));
    const uintptr_t intel2 = *reinterpret_cast<const uintptr_t*>(reinterpret_cast<uintptr_t>(m_pPed) + 0x224);
    const uint8_t hasEvent120 = Core::Hook::CallMethod<uint8_t>(0x009C28B0, reinterpret_cast<void*>(intel2));

    const uintptr_t curPed = reinterpret_cast<uintptr_t>(m_pPed);
    const uintptr_t curIntel = *reinterpret_cast<const uintptr_t*>(curPed + 0x224);
    const uint32_t dt = Core::StaticRef<uint32_t>(0x011DDE74) - *reinterpret_cast<const uint32_t*>(curIntel + 0x28C);
    const uint8_t isRecent = (dt < 0x7D0u) ? 1 : 0;

    if (isRecent && !hasEventFE && !hasEvent120)
    {
        const float blend = static_cast<float>(static_cast<double>(dt) * 0.0005000000237487257);
        m_vecLegBlend.x = blend;
        m_vecLegBlend.y = blend;
        m_vecLegBlend.z = blend;
    }

    const uint32_t flags2 = *reinterpret_cast<const uint32_t*>(curPed + 0x26C);
    const uint32_t inVehicle = (flags2 >> 2) & 1u;

    if (!inVehicle && (flags2 & 0x6000u) == 0 && !hasEventFE && !hasEvent120 && !isRecent && !hasTask32E)
        return 0;

    if (inVehicle || hasEventFE || hasEvent120)
        m_nFlags |= 8u;
    return 1;
}

// 0x0094ECE0
void CIkManager::SetPitchMin_Impl(float val)
{
    m_torsoLimits.pitchMin = val;
    if (m_fArmPitch > val)
        m_fCurPitchMin = val;
}

// 0x0094ED10
void CIkManager::SetPitchMax_Impl(float val)
{
    m_torsoLimits.pitchMax = val;
    if (val > m_fArmPitch)
        m_fCurPitchMax = val;
}

// 0x0094F760
float* CIkManager::ApplyPelvisOffset_Impl()
{
    const int rootIdx = GetBoneIndexByTag(m_pPed, 0);
    float* localMat = Core::Hook::CallMethod<float*>(0x004D9100, m_pPed, rootIdx);
    float* pos = localMat + 12;
    pos[0] += m_vecPelvisOffset.x;
    pos[1] += m_vecPelvisOffset.y;
    pos[2] += m_vecPelvisOffset.z;
    return pos;
}

// 0x0094F7C0
uint8_t CIkManager::ApplyRootHeightOffset_Impl()
{
    const uintptr_t ent = reinterpret_cast<uintptr_t>(m_pEntity);
    const uint32_t entType = (*reinterpret_cast<const uint32_t*>(ent + 0x28) >> 6) & 0xF;
    const bool isPedOrDummy = (entType == 3 || entType == 6);
    const uint8_t* animBlender = *reinterpret_cast<const uint8_t**>(ent + 0x78);
    uint8_t res = (animBlender != nullptr && (*animBlender & 2) != 0) ? 1 : 0;

    if (isPedOrDummy && res)
    {
        const int rootIdx = GetBoneIndexByTag(m_pPed, 0);
        const uintptr_t skelData = Core::Hook::CallMethod<uintptr_t>(0x00447AE0, m_pPed);
        const uintptr_t boneData = *reinterpret_cast<uintptr_t*>(skelData) + 0xE0u * static_cast<uint32_t>(rootIdx);
        if (boneData)
        {
            float* localMat = Core::Hook::CallMethod<float*>(0x004D9100, m_pPed, rootIdx);
            float ox = 0.0f;
            float oy = 0.0f;
            float oz = *reinterpret_cast<const float*>(boneData + 0x28);

            if (localMat[14] < -0.40000001f)
            {
                float t = (-0.40000001f - localMat[14]) * Core::StaticRef<float>(0x00F2A7F0);
                if (t < 0.0f) t = 0.0f;
                else if (t > 1.0f) t = 1.0f;

                const float invT = 1.0f - t;
                const float w = 1.0f - invT;
                ox = Core::StaticRef<float>(0x00F2A7E0) * w;
                oy = Core::StaticRef<float>(0x00F2A7E4) * w;
                oz = oz * invT + Core::StaticRef<float>(0x00F2A7E8) * w;
            }

            void* pedBlender = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(m_pPed) + 0x78);
            const uintptr_t sub1A40 = Core::Hook::CallMethod<uintptr_t>(0x009EB810, pedBlender);
            if (*reinterpret_cast<const float*>(sub1A40 + 0x48) > 0.0f)
            {
                const uintptr_t sub2 = Core::Hook::CallMethod<uintptr_t>(0x009EB810, *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(m_pPed) + 0x78));
                const float scale = 1.0f - *reinterpret_cast<const float*>(sub2 + 0x48);
                ox *= scale;
                oy *= scale;
                oz *= scale;
            }

            const float pedScale = *reinterpret_cast<const float*>(reinterpret_cast<uintptr_t>(m_pPed) + 0x288);
            localMat[12] += ox * pedScale;
            localMat[13] += oy * pedScale;
            localMat[14] += oz * pedScale;
            res = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(m_pPed) & 0xFF);
        }
    }

    *reinterpret_cast<float*>(reinterpret_cast<uintptr_t>(m_pPed) + 0x288) = 1.0f;
    return res;
}

// 0x0094F9D0
int CIkManager::ProcessArmAimTwist_Impl()
{
    *reinterpret_cast<uint32_t*>(reinterpret_cast<uintptr_t>(m_pPed) + 0x29C) |= 0x300000u;

    const uint32_t flags = m_nAimTwistFlags;
    const bool doArm   = (flags & 4u) != 0;
    const bool doSpine = (flags & 8u) != 0;

    float armW   = doArm ? m_fAimTwistWeight : 0.0f;
    float spineW = doSpine ? m_fAimTwistWeight : 0.0f;
    if (doArm && doSpine)
    {
        armW = m_fAimTwistWeight * 0.5f;
        spineW = m_fAimTwistWeight - armW;
    }

    int res = static_cast<int>(flags & 8u);

    auto applyBoneTwist = [&](int parentTag, int childTag, float angle) -> int {
        const int parentIdx = GetBoneIndexByTag(m_pPed, parentTag);
        const int childIdx  = GetBoneIndexByTag(m_pPed, childTag);
        const float* parentGlobal = Core::Hook::CallMethod<const float*>(0x00447A60, m_pPed, parentIdx);
        float* childGlobal        = Core::Hook::CallMethod<float*>(0x00447A60, m_pPed, childIdx);

        float rx = childGlobal[0];
        float ry = childGlobal[1];
        float rz = childGlobal[2];
        NormalizeVec3(rx, ry, rz);

        alignas(16) float axis[4] = {};
        CrossWithGlobalUpAndNormalize(rx, ry, rz, axis);
        Core::Hook::CallMethod<float*>(0x00506B60, childGlobal, axis, angle);

        float* childLocal = Core::Hook::CallMethod<float*>(0x004D9100, m_pPed, childIdx);
        Copy3x3(childLocal, childGlobal);
        Mul3x3TransposeInPlace(childLocal, parentGlobal);

        void* skel = GetEntitySkeleton(m_pPed);
        const uintptr_t skelData = *reinterpret_cast<uintptr_t*>(reinterpret_cast<uintptr_t>(skel) + 4);
        void* boneData = reinterpret_cast<void*>(*reinterpret_cast<uintptr_t*>(skelData) + 0xE0u * static_cast<uint32_t>(childIdx));
        return Core::Hook::CallMethod<int>(0x0063E230, skel, boneData);
    };

    if (doArm)
    {
        const int parentTag = ((m_nAimTwistFlags & 2u) != 0) ? 0x0E : 0x0A;
        res = applyBoneTwist(parentTag, 0x0B, m_fAimTwistAngle * armW);
    }

    if ((m_nAimTwistFlags & 8u) != 0)
    {
        res = applyBoneTwist(3, 4, m_fAimTwistAngle * spineW);
    }

    m_nAimTwistFlags &= ~1u;
    return res;
}

// 0x009501E0
void* CIkManager::AbortIkTask_Impl(int slot, int blendOutTime)
{
    auto* task = static_cast<CTaskSimpleIK*>(GetIkTask_Impl(slot));
    if (task)
        return reinterpret_cast<void*>(task->BlendOut_Impl(blendOutTime));
    return nullptr;
}

// 0x00950200
void* CIkManager::AbortLookAt_Impl(int blendOutTime)
{
    return AbortIkTask_Impl(0, blendOutTime);
}

// 0x00950210
void* CIkManager::AbortLookAtByPriority_Impl(int blendOutTime, int priority)
{
    auto* task = static_cast<CTaskSimpleIK*>(GetIkTask_Impl(0));
    if (task && task->m_nPriority == priority)
        return reinterpret_cast<void*>(task->BlendOut_Impl(blendOutTime));
    return task;
}

// 0x00950240
int CIkManager::UpdateYawPitchLimits_Impl(float targetYaw, float targetPitch, float* curYaw, float* curPitch, const IkTorsoLimits* limits)
{
    const float dt = Core::StaticRef<float>(0x011DDE7C);
    const float yawStep   = limits->yawSpeed * dt;
    const float pitchStep = limits->pitchSpeed * dt;
    const float minStep   = dt * 3.1415927f;
    uint8_t status = 0;

    if (std::fabs(m_fCurPitchMin - limits->pitchMin) < minStep)
        m_fCurPitchMin = limits->pitchMin;
    else if (limits->pitchMin > m_fCurPitchMin)
        m_fCurPitchMin += minStep;
    else if (*curPitch > limits->pitchMin)
        m_fCurPitchMin -= minStep;

    if (std::fabs(m_fCurPitchMax - limits->pitchMax) < pitchStep)
        m_fCurPitchMax = limits->pitchMax;
    else if (limits->pitchMax > m_fCurPitchMax)
        m_fCurPitchMax += pitchStep;
    else if (*curPitch > limits->pitchMax)
        m_fCurPitchMax -= pitchStep;

    const float yawDiff = std::fabs(*curYaw - targetYaw);
    const float pitchDiff = std::fabs(*curPitch - targetPitch);

    if (yawStep > yawDiff)
    {
        *curYaw = targetYaw;
        status = 1;
    }
    else if (targetYaw > *curYaw)
    {
        *curYaw += yawStep;
    }
    else if (*curYaw > targetYaw)
    {
        *curYaw -= yawStep;
    }

    if (*curYaw > limits->yawMax)
    {
        *curYaw = limits->yawMax;
        status = (status & 0xFEu) | 4u;
    }
    else if (limits->yawMin > *curYaw)
    {
        *curYaw = limits->yawMin;
        status = (status & 0xFEu) | 4u;
    }

    if (pitchStep > pitchDiff)
    {
        *curPitch = targetPitch;
        status |= 8u;
    }
    else if (targetPitch > *curPitch)
    {
        *curPitch += pitchStep;
    }
    else if (*curPitch > targetPitch)
    {
        *curPitch -= pitchStep;
    }

    if (*curPitch > m_fCurPitchMax)
    {
        *curPitch = m_fCurPitchMax;
        status = (status & 0xF7u) | 0x10u;
    }
    else if (m_fCurPitchMin > *curPitch)
    {
        *curPitch = m_fCurPitchMin;
        status = (status & 0xF7u) | 0x10u;
    }

    if ((status & 0x14u) != 0)
        return 0;
    if ((status & 8u) != 0 && (status & 1u) != 0)
        return 2;
    return 1;
}

// 0x00950430
int CIkManager::IsTargetInHeadRange_Impl(const float* targetPos, const float* minAngles, const float* maxAngles)
{
    const int headIdx = GetBoneIndexByTag(m_pPed, 7);
    const float* headMat = Core::Hook::CallMethod<const float*>(0x00447A60, m_pPed, headIdx);

    const int neckIdx = GetBoneIndexByTag(m_pPed, 6);
    const float* neckMat = Core::Hook::CallMethod<const float*>(0x00447A60, m_pPed, neckIdx);

    const float dx = targetPos[0] - headMat[12];
    const float dy = targetPos[1] - headMat[13];
    const float dz = targetPos[2] - headMat[14];

    const float lx = neckMat[0] * dx + neckMat[1] * dy + neckMat[2] * dz;
    float ly = neckMat[4] * dx + neckMat[5] * dy + neckMat[6] * dz;
    float lz = neckMat[8] * dx + neckMat[9] * dy + neckMat[10] * dz;

    if (std::fabs(ly) < 0.001f && std::fabs(lz) < 0.001f)
    {
        ly = 0.001f;
        lz = 0.0f;
    }

    const float ang1 = static_cast<float>(std::atan2(static_cast<double>(lz), static_cast<double>(ly)));
    const float ang2 = static_cast<float>(std::atan2(static_cast<double>(-0.0f - lx), static_cast<double>(std::sqrt(lz * lz + ly * ly))));

    const bool ok1 = !(ang1 > maxAngles[0] || minAngles[0] > ang1);
    const bool ok2 = !(ang2 > maxAngles[2] || minAngles[2] > ang2);
    return (ok1 && ok2) ? 1 : 0;
}

// 0x00950660
int CIkManager::ProcessHeadLookAt_Impl(
    void* entity,
    int /*unused*/,
    const float* targetPos,
    float blend,
    int16_t flags,
    float yawRateDeg,
    float pitchRateDeg,
    float* curYaw,
    float* curPitch)
{
    const int headIdx = GetBoneIndexByTag(entity, 7);
    const float* headMat = Core::Hook::CallMethod<const float*>(0x00447A60, entity, headIdx);

    const int neckIdx = GetBoneIndexByTag(entity, 6);
    const float* neckMat = Core::Hook::CallMethod<const float*>(0x00447A60, entity, neckIdx);

    const float dx = targetPos[0] - headMat[12];
    const float dy = targetPos[1] - headMat[13];
    const float dz = targetPos[2] - headMat[14];

    const float lx = neckMat[0] * dx + neckMat[1] * dy + neckMat[2] * dz;
    float ly = neckMat[4] * dx + neckMat[5] * dy + neckMat[6] * dz;
    float lz = neckMat[8] * dx + neckMat[9] * dy + neckMat[10] * dz;

    if (std::fabs(ly) < 0.001f && std::fabs(lz) < 0.001f)
    {
        ly = 0.001f;
        lz = 0.0f;
    }

    float desiredYaw   = static_cast<float>(std::atan2(static_cast<double>(lz), static_cast<double>(ly)));
    float desiredPitch = static_cast<float>(std::atan2(static_cast<double>(-0.0f - lx), static_cast<double>(std::sqrt(lz * lz + ly * ly))));

    m_nHeadLookFlags = 0;
    if (desiredYaw >= 1.5700001f) desiredYaw = 1.5700001f;
    else if (desiredYaw <= -1.5700001f) desiredYaw = -1.5700001f;

    const float interpPitch = static_cast<float>(Core::Hook::Call<double>(0x00A4E520, desiredPitch, -0.40000001f, std::fabs(desiredYaw * 0.63694263f)));
    if (desiredPitch > interpPitch)
        desiredPitch = interpPitch;

    const float dt = Core::StaticRef<float>(0x011DDE7C);
    const float yawStep   = yawRateDeg * 0.017453292f * dt;
    const float pitchStep = pitchRateDeg * 0.017453292f * dt;

    if (yawStep > std::fabs(*curYaw - desiredYaw))
    {
        *curYaw = desiredYaw;
        m_nHeadLookFlags |= 1u;
    }
    else if (desiredYaw > *curYaw)
    {
        *curYaw += yawStep;
    }
    else if (*curYaw > desiredYaw)
    {
        *curYaw -= yawStep;
    }

    if (pitchStep > std::fabs(*curPitch - desiredPitch))
    {
        *curPitch = desiredPitch;
        m_nHeadLookFlags |= 8u;
    }
    else if (desiredPitch > *curPitch)
    {
        *curPitch += pitchStep;
    }
    else if (*curPitch > desiredPitch)
    {
        *curPitch -= pitchStep;
    }

    float* headLocal = Core::Hook::CallMethod<float*>(0x004D9100, entity, headIdx);

    alignas(16) float rotMat[16];
    alignas(16) float targetMat[16];
    Core::Hook::CallMethod<void>(0x00528550, rotMat, &Core::StaticRef<float>(0x0108A310), *curYaw);
    Copy3x4(targetMat, &Core::StaticRef<float>(0x0108BC20));
    Core::Hook::CallMethod<float*>(0x0094E200, targetMat, rotMat);

    Core::Hook::CallMethod<void>(0x00528550, rotMat, &Core::StaticRef<float>(0x0108A330), *curPitch);
    Core::Hook::CallMethod<float*>(0x0094E200, targetMat, rotMat);

    targetMat[12] = headLocal[12];
    targetMat[13] = headLocal[13];
    targetMat[14] = headLocal[14];
    targetMat[15] = headLocal[15];

    void* skel = GetEntitySkeleton(entity);
    const uintptr_t skelData = *reinterpret_cast<uintptr_t*>(reinterpret_cast<uintptr_t>(skel) + 4);
    const uintptr_t headBoneData = *reinterpret_cast<uintptr_t*>(skelData) + 0xE0u * static_cast<uint32_t>(headIdx);

    alignas(16) float minLimits[4] = {
        *reinterpret_cast<const float*>(headBoneData + 0xB0),
        *reinterpret_cast<const float*>(headBoneData + 0xB4),
        *reinterpret_cast<const float*>(headBoneData + 0xB8),
        0.0f
    };
    alignas(16) float maxLimits[4] = {
        *reinterpret_cast<const float*>(headBoneData + 0xC0),
        *reinterpret_cast<const float*>(headBoneData + 0xC4),
        *reinterpret_cast<const float*>(headBoneData + 0xC8),
        0.0f
    };

    if ((flags & 0x80) != 0)
    {
        minLimits[2] = -0.95993114f;
        maxLimits[2] =  0.37524581f;
    }
    if ((flags & 0x200) != 0)
    {
        minLimits[2] = -1.134464f;
        maxLimits[2] =  0.5497787f;
    }
    if ((flags & 0x40) != 0)
    {
        minLimits[0] = -1.2217305f;
        maxLimits[0] =  1.2217305f;
    }
    if ((flags & 0x100) != 0)
    {
        minLimits[0] = -1.5707964f;
        maxLimits[0] =  1.5707964f;
    }

    alignas(16) float euler[4];
    Core::Hook::CallMethod<float*>(0x004A12F0, targetMat, euler);
    ClampEulerAngles_Hook(euler, minLimits, maxLimits);
    Core::Hook::CallMethod<void>(0x0042F8A0, targetMat, euler);
    Core::Hook::CallMethod<int>(0x005BE140, headLocal, headLocal, targetMat, blend);

    if (*curPitch > maxLimits[2])
    {
        *curPitch = maxLimits[2];
        m_nHeadLookFlags = (m_nHeadLookFlags & ~8u) | 0x10u;
    }
    else if (minLimits[2] > *curPitch)
    {
        *curPitch = minLimits[2];
        m_nHeadLookFlags = (m_nHeadLookFlags & ~8u) | 0x10u;
    }

    if (*curYaw > maxLimits[0])
    {
        *curYaw = maxLimits[0];
        m_nHeadLookFlags = (m_nHeadLookFlags & ~1u) | 4u;
    }
    else if (minLimits[0] > *curYaw)
    {
        *curYaw = minLimits[0];
        m_nHeadLookFlags = (m_nHeadLookFlags & ~1u) | 4u;
    }

    skel = GetEntitySkeleton(entity);
    const uintptr_t skelData2 = *reinterpret_cast<uintptr_t*>(reinterpret_cast<uintptr_t>(skel) + 4);
    void* neckBoneData = reinterpret_cast<void*>(*reinterpret_cast<uintptr_t*>(skelData2) + 0xE0u * static_cast<uint32_t>(neckIdx));
    return Core::Hook::CallMethod<int>(0x0063E230, skel, neckBoneData);
}

// 0x00950D60
uint8_t CIkManager::PointGunAtPosition_Impl(const float* targetPos, float unusedTime)
{
    m_vecGunTarget.x = targetPos[0];
    m_vecGunTarget.y = targetPos[1];
    m_vecGunTarget.z = targetPos[2];
    m_vecGunTarget.w = targetPos[3];

    const uintptr_t ped = reinterpret_cast<uintptr_t>(m_pPed);
    const uintptr_t weapon = Core::Hook::CallMethod<uintptr_t>(0x009A9CF0, reinterpret_cast<void*>(ped + 0x2B0));
    if (!weapon)
        return 0;

    const uintptr_t weaponInfo = Core::Hook::Call<uintptr_t>(0x00924E80, *reinterpret_cast<const int32_t*>(weapon + 0x18));
    const float* pedMat = *reinterpret_cast<const float**>(ped + 0x20);
    float ox = pedMat[12];
    float oy = pedMat[13];
    float oz = pedMat[14];

    const bool isCrouched = (Core::Hook::CallMethod<uint8_t>(0x0089C780, m_pPed) != 0);
    pedMat = *reinterpret_cast<const float**>(ped + 0x20);
    const float offX = *reinterpret_cast<const float*>(weaponInfo + (isCrouched ? 0x50 : 0x40));
    const float offZ = *reinterpret_cast<const float*>(weaponInfo + (isCrouched ? 0x58 : 0x48));

    ox = (pedMat[0] * offX + ox) + pedMat[8] * offZ;
    oy = (pedMat[1] * offX + oy) + pedMat[9] * offZ;
    oz = (pedMat[2] * offX + oz) + pedMat[10] * offZ;

    const float dx = targetPos[0] - ox;
    const float dy = targetPos[1] - oy;
    const float dz = targetPos[2] - oz;
    const float distXY = std::sqrt(dx * dx + dy * dy);

    const float pitch = static_cast<float>(std::atan2(static_cast<double>(dz), static_cast<double>(distXY)));
    const float yaw   = static_cast<float>(std::atan2(static_cast<double>(-0.0f - dx), static_cast<double>(dy)));

    int unusedBits = 0;
    std::memcpy(&unusedBits, &unusedTime, sizeof(int));
    return SetArmIkAngles_Impl(yaw, pitch, 0, unusedBits);
}

// 0x00950F10
int CIkManager::ProcessTorsoAim_Impl()
{
    const int rootIdx   = GetBoneIndexByTag(m_pPed, 0);
    const int spine0Idx = GetBoneIndexByTag(m_pPed, 2);
    const int spine1Idx = GetBoneIndexByTag(m_pPed, 3);
    const int spine2Idx = GetBoneIndexByTag(m_pPed, 4);
    const int spine3Idx = GetBoneIndexByTag(m_pPed, 5);

    const float* rootGlobal = Core::Hook::CallMethod<const float*>(0x00447A60, m_pPed, rootIdx);
    float* spine0Global     = Core::Hook::CallMethod<float*>(0x00447A60, m_pPed, spine0Idx);
    float* spine1Global     = Core::Hook::CallMethod<float*>(0x00447A60, m_pPed, spine1Idx);
    float* spine2Global     = Core::Hook::CallMethod<float*>(0x00447A60, m_pPed, spine2Idx);
    float* spine3Global     = Core::Hook::CallMethod<float*>(0x00447A60, m_pPed, spine3Idx);

    alignas(16) float pitchAxis[4] = {
        Core::StaticRef<float>(0x0108A310),
        Core::StaticRef<float>(0x0108A314),
        Core::StaticRef<float>(0x0108A318),
        0.0f
    };

    bool useHeadingAxis = true;
    if (std::fabs(m_fTorsoYawOffset) > 0.0f)
    {
        const uintptr_t ped = reinterpret_cast<uintptr_t>(m_pPed);
        const uintptr_t intel = *reinterpret_cast<const uintptr_t*>(ped + 0x224);
        uintptr_t node = *reinterpret_cast<const uintptr_t*>(intel + 0x2E0);
        if (node)
        {
            uint32_t prevPri = (*reinterpret_cast<const uint32_t*>(node + 8) >> 1) & 7u;
            while (node)
            {
                const uint32_t pri = (*reinterpret_cast<const uint32_t*>(node + 8) >> 1) & 7u;
                if (prevPri < pri)
                    break;
                prevPri = pri;
                if (*reinterpret_cast<const uint32_t*>(node + 4) == 0x41Eu)
                {
                    useHeadingAxis = false;
                    const float* pedMat = *reinterpret_cast<const float**>(ped + 0x20);
                    float ox = pedMat[12];
                    float oy = pedMat[13];
                    float oz = pedMat[14];

                    void* weaponMgr = reinterpret_cast<void*>(ped + 0x2B0);
                    if (weaponMgr && Core::Hook::CallMethod<uintptr_t>(0x009A9CF0, weaponMgr) != 0)
                    {
                        const bool isCrouched = (Core::Hook::CallMethod<uint8_t>(0x0089C780, m_pPed) != 0);
                        const uintptr_t curPed = reinterpret_cast<uintptr_t>(m_pPed);
                        const float* m1 = *reinterpret_cast<const float**>(curPed + 0x20);
                        const uintptr_t w1 = Core::Hook::CallMethod<uintptr_t>(0x009A9CF0, reinterpret_cast<void*>(curPed + 0x2B0));
                        const uintptr_t wi1 = Core::Hook::Call<uintptr_t>(0x00924E80, *reinterpret_cast<const int32_t*>(w1 + 0x18));
                        const float offX = *reinterpret_cast<const float*>(wi1 + (isCrouched ? 0x50 : 0x40));
                        ox += m1[0] * offX;
                        oy += m1[1] * offX;
                        oz += m1[2] * offX;

                        const uintptr_t curPed2 = reinterpret_cast<uintptr_t>(m_pPed);
                        const float* m2 = *reinterpret_cast<const float**>(curPed2 + 0x20);
                        const uintptr_t w2 = Core::Hook::CallMethod<uintptr_t>(0x009A9CF0, reinterpret_cast<void*>(curPed2 + 0x2B0));
                        const uintptr_t wi2 = Core::Hook::Call<uintptr_t>(0x00924E80, *reinterpret_cast<const int32_t*>(w2 + 0x18));
                        const float offZ = *reinterpret_cast<const float*>(wi2 + (isCrouched ? 0x58 : 0x48));
                        ox += m2[8] * offZ;
                        oy += m2[9] * offZ;
                        oz += m2[10] * offZ;
                    }

                    float dx = m_vecGunTarget.x - ox;
                    float dy = m_vecGunTarget.y - oy;
                    float dz = m_vecGunTarget.z - oz;
                    if (dx == 0.0f && dy == 0.0f && dz == 0.0f)
                    {
                        dx = Core::StaticRef<float>(0x0108A320);
                        dy = Core::StaticRef<float>(0x0108A324);
                        dz = Core::StaticRef<float>(0x0108A328);
                    }
                    NormalizeVec3(dx, dy, dz);
                    CrossWithGlobalUpAndNormalize(dx, dy, dz, pitchAxis);
                    break;
                }
                node = *reinterpret_cast<const uintptr_t*>(node + 0x0C);
            }
        }
    }

    auto getPedHeading = [&]() -> float {
        const uintptr_t ped = reinterpret_cast<uintptr_t>(m_pPed);
        const float* mat = *reinterpret_cast<const float**>(ped + 0x20);
        if (mat)
            return static_cast<float>(std::atan2(static_cast<double>(-0.0f - mat[4]), static_cast<double>(mat[5])));
        return *reinterpret_cast<const float*>(ped + 0x1C);
    };

    const float heading = getPedHeading();
    const float relYaw = static_cast<float>(Core::Hook::Call<double>(0x00A4E400, m_fArmYaw - heading));
    const float desiredYaw = static_cast<float>(Core::Hook::Call<double>(0x00A4E400, relYaw + m_fTorsoBlend * m_fTorsoYawOffset));

    m_nTorsoStatus = UpdateYawPitchLimits_Impl(
        desiredYaw * m_fTorsoBlend,
        m_fArmPitch * m_fTorsoBlend,
        &m_fTorsoYaw,
        &m_fTorsoPitch,
        &m_torsoLimits);

    if (useHeadingAxis)
    {
        const float fx = Core::StaticRef<float>(0x0108A320);
        const float fy = Core::StaticRef<float>(0x0108A324);
        const float fz = Core::StaticRef<float>(0x0108A328);
        const float h = getPedHeading();
        const float ang = static_cast<float>(Core::Hook::Call<double>(0x00A4E400, m_fTorsoYaw + h));
        const float s = static_cast<float>(std::sin(static_cast<double>(ang)));
        const float c = static_cast<float>(std::cos(static_cast<double>(ang)));
        const float rx = c * fx - s * fy;
        const float ry = s * fx + c * fy;
        CrossWithGlobalUpAndNormalize(rx, ry, fz, pitchAxis);
    }

    float* spine0Local = Core::Hook::CallMethod<float*>(0x004D9100, m_pPed, spine0Idx);
    float* spine1Local = Core::Hook::CallMethod<float*>(0x004D9100, m_pPed, spine1Idx);
    float* spine2Local = Core::Hook::CallMethod<float*>(0x004D9100, m_pPed, spine2Idx);
    float* spine3Local = Core::Hook::CallMethod<float*>(0x004D9100, m_pPed, spine3Idx);

    auto applySpineStep = [&](float* curGlobal, float* curLocal, const float* parentGlobal, float weight, bool mulFromParent) {
        if (mulFromParent)
        {
            Copy3x3(curGlobal, parentGlobal);
            Core::Hook::CallMethod<float*>(0x0094E200, curGlobal, curLocal);
        }

        const float yaw = m_fTorsoYaw * weight;
        const float c = static_cast<float>(std::cos(static_cast<double>(yaw)));
        const float s = static_cast<float>(std::sin(static_cast<double>(yaw)));
        alignas(16) float zRot[16] = {};
        zRot[0] = c;        zRot[1] = s; zRot[2]  = 0.0f;
        zRot[4] = -0.0f - s; zRot[5] = c; zRot[6]  = 0.0f;
        zRot[8] = 0.0f;     zRot[9] = 0.0f; zRot[10] = 1.0f;

        Core::Hook::CallMethod<float*>(0x00424CA0, curGlobal, zRot);
        Core::Hook::CallMethod<float*>(0x00506B60, curGlobal, pitchAxis, m_fTorsoPitch * weight);
        if (!Core::Hook::CallMethod<uint8_t>(0x0089BA00, curGlobal, 0.02f))
            Core::Hook::CallMethod<int>(0x004A14C0, curGlobal);

        Copy3x3(curLocal, curGlobal);
        Mul3x3TransposeInPlace(curLocal, parentGlobal);
        if (!Core::Hook::CallMethod<uint8_t>(0x0089BA00, curLocal, 0.02f))
            Core::Hook::CallMethod<int>(0x004A14C0, curLocal);
    };

    applySpineStep(spine0Global, spine0Local, rootGlobal,   Core::StaticRef<float>(0x00F2A710), false);
    applySpineStep(spine1Global, spine1Local, spine0Global, Core::StaticRef<float>(0x00F2A714), true);
    applySpineStep(spine2Global, spine2Local, spine1Global, Core::StaticRef<float>(0x00F2A718), true);
    applySpineStep(spine3Global, spine3Local, spine2Global, Core::StaticRef<float>(0x00F2A71C), true);

    void* skel = GetEntitySkeleton(m_pPed);
    const uintptr_t skelData = *reinterpret_cast<uintptr_t*>(reinterpret_cast<uintptr_t>(skel) + 4);
    void* spine3BoneData = reinterpret_cast<void*>(*reinterpret_cast<uintptr_t*>(skelData) + 0xE0u * static_cast<uint32_t>(spine3Idx));
    return Core::Hook::CallMethod<int>(0x0063E230, skel, spine3BoneData);
}

// ============================================================================
// CTaskSimpleIK
// ============================================================================

// 0x0094EA70
void CTaskSimpleIK::ClearActiveFlag_Impl(int /*unused*/)
{
    m_nFlags &= ~1u;
    m_fBlend = 0.0f;
}

// 0x0094EA80
int CTaskSimpleIK::BlendIn_Impl(int blendInTime)
{
    m_nFlags &= ~8u;
    m_nBlendInTime = blendInTime;
    m_fTargetBlend = 1.0f;
    return blendInTime;
}

// 0x0094EAA0
int CTaskSimpleIK::BlendOut_Impl(int blendOutTime)
{
    m_nFlags |= 8u;
    m_nBlendOutTime = blendOutTime;
    m_fTargetBlend = 0.0f;
    m_nTimer = 0;
    return blendOutTime;
}

// ============================================================================
// Hook Installation
// ============================================================================

void IkManager::InstallHooks()
{
    Core::Hook::Install(0x0094E470, &CSimpleIkManager::Ctor_Impl);
    Core::Hook::Install(0x0094E4B0, &CSimpleIkManager::Dtor_Impl);
    Core::Hook::Install(0x0094E4C0, &CSimpleIkManager::SetEntity_Impl);
    Core::Hook::Install(0x0094E4D0, &CIkManager::SetAimTwistParams_Impl);
    Core::Hook::Install(0x0094E500, &CIkManager::Ctor_Impl);
    Core::Hook::Install(0x0094E740, &CIkManager::Dtor_Impl);
    Core::Hook::Install(0x0094E750, &CIkManager::SetIkTask_Impl);
    Core::Hook::Install(0x0094E760, &CIkManager::GetIkTask_Impl);
    Core::Hook::Install(0x0094E770, &CIkManager::ClearLookAtTask_Impl);
    Core::Hook::Install(0x0094E790, &CIkManager::HasIkTask_Impl);
    Core::Hook::Install(0x0094E7B0, &CIkManager::GetIkTaskEntity_Impl);
    Core::Hook::Install(0x0094E7D0, &CIkManager::IsLooking_Impl);
    Core::Hook::Install(0x0094E7E0, &CIkManager::GetLookAtEntity_Impl);
    Core::Hook::Install(0x0094E7F0, &ClampEulerAngles_Hook);
    Core::Hook::Install(0x0094E860, &CIkManager::SetArmIkAngles_Impl);
    Core::Hook::Install(0x0094E890, &CIkManager::ResetHeadLookSpeeds_Impl);
    Core::Hook::Install(0x0094E8D0, &CIkManager::CalcAimYawPitch_Impl);
    // 0x0094EA50 (CTaskSimpleIK::Dtor): harici ??_7CTaskSimpleIK@@6B@ vtable adresi pakette yok -> orijinale delege.
    Core::Hook::Install(0x0094EA70, &CTaskSimpleIK::ClearActiveFlag_Impl);
    Core::Hook::Install(0x0094EA80, &CTaskSimpleIK::BlendIn_Impl);
    Core::Hook::Install(0x0094EAA0, &CTaskSimpleIK::BlendOut_Impl);
    Core::Hook::Install(0x0094EAC0, &ApproachValue_Hook);
    Core::Hook::Install(0x0094EB30, &CIkManager::ResetLegIk_Impl);
    Core::Hook::Install(0x0094EB80, &CIkManager::ShouldDisableLegIk_Impl);
    Core::Hook::Install(0x0094ECE0, &CIkManager::SetPitchMin_Impl);
    Core::Hook::Install(0x0094ED10, &CIkManager::SetPitchMax_Impl);
    Core::Hook::Install(0x0094ED40, &MatrixToEulerXYZ_Hook);
    Core::Hook::Install(0x0094EE40, &GetEntityBoneWorldMatrix_Hook);
    Core::Hook::Install(0x0094F010, &CSimpleIkManager::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x0094F030, &CSimpleIkManager::ApplyRootOffset_Impl);
    Core::Hook::Install(0x0094F170, &CopyBoneMatrix_Hook);
    Core::Hook::Install(0x0094F200, &CSimpleIkManager::ApplyTwistBone_Impl);
    Core::Hook::Install(0x0094F3D0, &ApplyRollBone_Hook);
    Core::Hook::Install(0x0094F5D0, &CSimpleIkManager::UpdateTwistAndRollBones_Impl);
    Core::Hook::Install(0x0094F760, &CIkManager::ApplyPelvisOffset_Impl);
    Core::Hook::Install(0x0094F7C0, &CIkManager::ApplyRootHeightOffset_Impl);
    Core::Hook::Install(0x0094F9D0, &CIkManager::ProcessArmAimTwist_Impl);
    Core::Hook::Install(0x009501C0, &CIkManager::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x009501E0, &CIkManager::AbortIkTask_Impl);
    Core::Hook::Install(0x00950200, &CIkManager::AbortLookAt_Impl);
    Core::Hook::Install(0x00950210, &CIkManager::AbortLookAtByPriority_Impl);
    Core::Hook::Install(0x00950240, &CIkManager::UpdateYawPitchLimits_Impl);
    Core::Hook::Install(0x00950430, &CIkManager::IsTargetInHeadRange_Impl);
    Core::Hook::Install(0x00950660, &CIkManager::ProcessHeadLookAt_Impl);
    Core::Hook::Install(0x00950D60, &CIkManager::PointGunAtPosition_Impl);
    Core::Hook::Install(0x00950F10, &CIkManager::ProcessTorsoAim_Impl);

    Core::Log::Info("IkManager: Hooks installed.");
}

} // namespace Game
