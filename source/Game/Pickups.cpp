#include "Game/Pickups.h"

#include <cmath>
#include <cstring>

#include "Core/Hook.h"

#include "Game/DynamicEntity.h"
#include "Game/Entity.h"
#include "Game/ModelInfo.h"
#include "Game/Object.h"
#include "Game/Ped.h"
#include "Game/PlayerInfo.h"
#include "Game/Radar.h"
#include "Game/Stats.h"
#include "Game/Vehicle.h"
#include "Game/Wanted.h"
#include "Game/WeaponInfo.h"

namespace {

template <typename Ret, typename... Args>
inline Ret CallVTable(void* obj, std::size_t index, Args... args) {
    auto** vt = *reinterpret_cast<void***>(obj);
    using Fn = Ret(__thiscall*)(void*, Args...);
    return reinterpret_cast<Fn>(vt[index])(obj, args...);
}

struct alignas(16) CVector4 {
    float x;
    float y;
    float z;
    float w;
};

struct alignas(16) CMat34Temp {
    CVector4 right;
    CVector4 up;
    CVector4 at;
    CVector4 pos;
};

inline uint32_t* CollectedIndicesPtr() {
    return reinterpret_cast<uint32_t*>(Core::Rebase(0x015490B8));
}

inline int32_t* CollectedPlayersPtr() {
    return reinterpret_cast<int32_t*>(Core::Rebase(0x01548FD8));
}

inline uint32_t& CollectedWritePosRef() {
    return *reinterpret_cast<uint32_t*>(Core::Rebase(0x01548FD4));
}

inline int32_t& GlowCountRef() {
    return *reinterpret_cast<int32_t*>(Core::Rebase(0x01548FD0));
}

inline CVector4* GlowPositionsPtr() {
    return reinterpret_cast<CVector4*>(Core::Rebase(0x01566610));
}

inline float* GlowDistsPtr() {
    return reinterpret_cast<float*>(Core::Rebase(0x01549088));
}

inline float* GlowAlphasPtr() {
    return reinterpret_cast<float*>(Core::Rebase(0x01549028));
}

inline int32_t* GlowModelsPtr() {
    return reinterpret_cast<int32_t*>(Core::Rebase(0x01549058));
}

inline int32_t& ShotPigeonIndexRef() {
    return *reinterpret_cast<int32_t*>(Core::Rebase(0x00F2A05C));
}

inline uint32_t& PigeonDoneTimerRef() {
    return *reinterpret_cast<uint32_t*>(Core::Rebase(0x01549108));
}

inline uint32_t& WeaponRegenTimeRef() {
    return *reinterpret_cast<uint32_t*>(Core::Rebase(0x00F2A068));
}

inline uint32_t& ArmourRegenTimeRef() {
    return *reinterpret_cast<uint32_t*>(Core::Rebase(0x00F2A06C));
}

inline uint32_t& MoneyRegenTimeRef() {
    return *reinterpret_cast<uint32_t*>(Core::Rebase(0x00F2A070));
}

inline uint32_t GetTimeInMs() {
    return *reinterpret_cast<uint32_t*>(Core::Rebase(0x011DDE74));
}

inline int32_t GetEpisodeId() {
    return *reinterpret_cast<int32_t*>(Core::Rebase(0x010F8044));
}

inline uint8_t IsCalculatingSaveSize() {
    return *reinterpret_cast<uint8_t*>(Core::Rebase(0x011DC169));
}

inline bool IsNetworkGame() {
    return Core::Hook::Call<uint8_t>(0x00462F90) != 0;
}

inline bool IsNetworkGame2() {
    return Core::Hook::Call<uint8_t>(0x00462FE0) != 0;
}

inline bool IsNetworkHost() {
    return Core::Hook::Call<uint8_t>(0x00463000) != 0;
}

inline int32_t GetHealthModel() {
    return *reinterpret_cast<int32_t*>(Core::Rebase(0x01230850));
}

inline int32_t GetBribeModel() {
    return *reinterpret_cast<int32_t*>(Core::Rebase(0x01549130));
}

inline int32_t GetArmourModel() {
    return *reinterpret_cast<int32_t*>(Core::Rebase(0x015666E0));
}

inline int32_t GetPigeonModel() {
    return *reinterpret_cast<int32_t*>(Core::Rebase(0x01230214));
}

inline int32_t GetSeagullModel() {
    return *reinterpret_cast<int32_t*>(Core::Rebase(0x01230220));
}

inline int32_t GetWeaponTypeFromModel(int16_t modelIndex) {
    return Core::Hook::Call<int32_t>(0x00932FA0, static_cast<int32_t>(modelIndex));
}

inline int32_t ReadEncryptedInt(const uint32_t* enc) {
    return Core::Hook::CallMethod<int32_t>(0x00447370, const_cast<uint32_t*>(enc));
}

inline void ShowPickupHelpMessage(const char* gxtKey, int32_t numberArg) {
    void* text = Core::Hook::CallMethod<void*>(0x007B54C0, reinterpret_cast<void*>(Core::Rebase(0x010F4CE8)), gxtKey);
    const int32_t textParam = *reinterpret_cast<int32_t*>(Core::Rebase(0x010F4F44));
    Core::Hook::Call<void>(
        0x0085DA20,
        text,
        textParam,
        0,
        -1,
        6000,
        10000,
        0,
        1,
        numberArg,
        -1,
        -1,
        -1,
        -1,
        -1,
        -1,
        -1,
        0);
}

// __thiscall hook trampolines
bool __fastcall Hook_CanBePickedUpByPed(const CPickup* self, void* /*edx*/, CPed* ped) {
    return self->CanBePickedUpByPed(ped);
}

CObject* __fastcall Hook_SetInterior(CPickup* self, void* /*edx*/, void* interiorNameOrPtr, int32_t interiorIndex) {
    return self->SetInterior(interiorNameOrPtr, interiorIndex);
}

bool __fastcall Hook_IsWithinStreamingRange_Impl(const CPickup* self, void* /*edx*/) {
    return self->IsWithinStreamingRange();
}

// 0x009367EA -> 0x009369C9: LTCG caller relies on ECX (CPickup*) surviving IsWithinStreamingRange!
__declspec(naked) void Hook_IsWithinStreamingRange() {
    __asm {
        push ecx
        push edx
        call Hook_IsWithinStreamingRange_Impl
        pop edx
        pop ecx
        ret
    }
}

void __fastcall Hook_DestroyObject(CPickup* self, void* /*edx*/) {
    self->DestroyObject();
}

bool __fastcall Hook_IsBlockedFromPickup(const CPickup* self, void* /*edx*/) {
    return self->IsBlockedFromPickup();
}

void __fastcall Hook_SetRegenerationTime(CPickup* self, void* /*edx*/) {
    self->SetRegenerationTime();
}

void __fastcall Hook_SetAmmo(CPickup* self, void* /*edx*/, int32_t ammo) {
    self->SetAmmo(ammo);
}

void __fastcall Hook_PickupInit(CPickup* self, void* /*edx*/, bool resetRefIndex) {
    self->Init(resetRefIndex);
}

void __fastcall Hook_GiveAmmoToPed(CPickup* self, void* /*edx*/, CPed* ped) {
    self->GiveAmmoToPed(ped);
}

void __fastcall Hook_SavePickupCopyFrom(CSavePickup* self, void* /*edx*/, const CPickup* src) {
    self->CopyFromPickup(src);
}

void __fastcall Hook_SavePickupCopyTo(const CSavePickup* self, void* /*edx*/, CPickup* dst) {
    self->CopyToPickup(dst);
}

CPickup* __fastcall Hook_PickupCopyFrom(CPickup* self, void* /*edx*/, const CPickup* src) {
    return self->CopyFrom(src);
}

uint8_t __fastcall Hook_PickupRemove(CPickup* self, void* /*edx*/) {
    return self->Remove();
}

CVector* __fastcall Hook_GetWorldCenter(const CPickup* self, void* /*edx*/, CVector* outPos) {
    return self->GetWorldCenter(outPos);
}

bool __fastcall Hook_GiveUsRewardTimeToLive(
    CPickup* self,
    void* /*edx*/,
    CPlayerInfo* playerInfo,
    bool forceNoSwitch) {
    return self->GiveUsRewardTimeToLive(playerInfo, forceNoSwitch);
}

} // namespace

// ============================================================================
// CPickupsAux (neighbor / entity helper in CPickups TU)
// ============================================================================

namespace CPickupsAux {

// 0x00935370
float* __fastcall FindPickupPosNearEntity(CEntity* entity, void* /*edx*/, float* outX, float* outY, float* outZ) {
    const auto* mat = entity->m_pMatrix;
    return CPickups::FindPositionForNewPickup(mat->pos.x, mat->pos.y, mat->pos.z, outX, outY, outZ, 1.2f);
}

} // namespace CPickupsAux

// ============================================================================
// CSavePickup
// ============================================================================

// 0x00933E70
void CSavePickup::CopyFromPickup(const CPickup* src) {
    if (src == nullptr) {
        return;
    }

    m_nLastAmmoGiveTime = src->m_nLastAmmoGiveTime;
    m_pObjectRaw = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(src->m_pObject));
    m_nAmmo = ReadEncryptedInt(src->m_nAmmoEncrypted);
    m_pInteriorInstRaw = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(src->m_pInteriorInst));
    m_nUnk0C = src->m_nUnk0C;
    m_nBlipIndex = src->m_nBlipIndex;
    m_nRegenerationTime = src->m_nRegenerationTime;
    m_vecPos = src->m_vecPos;
    std::memcpy(m_vecRotation, src->m_vecRotation, sizeof(m_vecRotation));
    m_nModelIndex = src->m_nModelIndex;
    m_nReferenceIndex = src->m_nReferenceIndex;
    m_nType = src->m_nType;
    m_nFlags = src->m_nFlags;
    m_nFlags2 = static_cast<uint8_t>((m_nFlags2 & ~0x07u) | (src->m_nFlags2 & 0x07u));
}

// 0x00933F90
void CSavePickup::CopyToPickup(CPickup* dst) const {
    if (dst == nullptr) {
        return;
    }

    dst->m_nLastAmmoGiveTime = m_nLastAmmoGiveTime;
    dst->m_pObject = reinterpret_cast<CObject*>(static_cast<uintptr_t>(m_pObjectRaw));
    dst->SetAmmo(m_nAmmo);
    dst->m_pInteriorInst = reinterpret_cast<void*>(static_cast<uintptr_t>(m_pInteriorInstRaw));
    dst->m_nUnk0C = m_nUnk0C;
    dst->m_nBlipIndex = m_nBlipIndex;
    dst->m_nRegenerationTime = m_nRegenerationTime;
    dst->m_vecPos = m_vecPos;
    std::memcpy(dst->m_vecRotation, m_vecRotation, sizeof(m_vecRotation));
    dst->m_nModelIndex = m_nModelIndex;
    dst->m_nReferenceIndex = m_nReferenceIndex;
    dst->m_nType = m_nType;
    dst->m_nFlags = m_nFlags;
    dst->m_nFlags2 = static_cast<uint8_t>((dst->m_nFlags2 & ~0x07u) | (m_nFlags2 & 0x07u));
}

// ============================================================================
// CPickup
// ============================================================================

// 0x00933090
bool CPickup::CanBePickedUpByPed(CPed* ped) const {
    if (ped == nullptr || *reinterpret_cast<uint8_t*>(Core::Rebase(0x01549114)) != 0) {
        return true;
    }

    const int32_t mi = m_nModelIndex;
    if (mi == GetHealthModel() ||
        mi == GetBribeModel() ||
        mi == GetPigeonModel() ||
        mi == GetSeagullModel() ||
        (ped->m_nPedFlags2 & 4u) == 0) {
        return true;
    }

    auto* weaponSlots = reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(ped) + 0x2EC);
    void* weaponData = reinterpret_cast<uint8_t*>(ped) + 0x2B0;
    for (int32_t slot = 0; slot < 11; ++slot) {
        const int32_t weaponId = weaponSlots[slot * 3];
        if (weaponId == 0) {
            continue;
        }
        void* weaponInfo = Core::Hook::Call<void*>(0x00924E80, weaponId);
        if (weaponInfo == nullptr) {
            continue;
        }
        if (Core::Hook::CallMethod<uint8_t>(0x009252D0, weaponInfo, ped) != 0 &&
            Core::Hook::CallMethod<int32_t>(0x009A9FB0, weaponData, slot) > 0 &&
            mi != Core::Hook::CallMethod<int32_t>(0x00925120, weaponInfo)) {
            return false;
        }
    }
    return true;
}

// 0x00933150
CObject* CPickup::SetInterior(void* interiorNameOrPtr, int32_t interiorIndex) {
    if (m_pObject != nullptr && interiorNameOrPtr != nullptr && interiorIndex > 0) {
        Core::Hook::Call<void>(0x008173C0, m_pObject, 0);
        m_pObject->SetInteriorByName(interiorNameOrPtr, interiorIndex, -1);
        Core::Hook::Call<void>(0x00817350, m_pObject, 0);
        m_pInteriorInst = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(m_pObject) + 0xB0);
    }
    return m_pObject;
}

// 0x009331B0
bool CPickup::IsWithinStreamingRange() const {
    if (static_cast<int8_t>(m_nFlags) < 0) {
        return true;
    }
    const float maxDist = ((m_nFlags & 0x10u) != 0) ? 250.0f : 135.0f;
    const float camX = *reinterpret_cast<float*>(Core::Rebase(0x011DC4E0));
    const float camY = *reinterpret_cast<float*>(Core::Rebase(0x011DC4E4));
    const float dx = camX - m_vecPos.x;
    const float dy = camY - m_vecPos.y;
    return (maxDist * maxDist) > (dx * dx + dy * dy);
}

// 0x00933220
void CPickup::DestroyObject() {
    if (m_pObject == nullptr) {
        return;
    }

    const int32_t mi = m_pObject->m_nModelIndex;
    if (mi == GetPigeonModel() || mi == GetSeagullModel()) {
        m_pObject->RemoveFromDynList();
    }
    if (m_pObject != nullptr) {
        m_pObject->CleanUpOldReference(reinterpret_cast<CEntity**>(&m_pObject));
    }
    Core::Hook::CallMethod<void>(0x008DFBC0, m_pObject);
    CallVTable<void>(m_pObject, 12, 0);
    m_pObject = nullptr;
    m_pInteriorInst = nullptr;
}

// 0x00933280
bool CPickup::IsBlockedFromPickup() const {
    if (Core::Hook::Call<uint8_t>(0x0085F210) != 0) {
        return true;
    }
    if (m_nModelIndex == *reinterpret_cast<int32_t*>(Core::Rebase(0x015666D4))) {
        if (Core::Hook::Call<uint8_t>(0x00803E00) != 0 || Core::Hook::Call<uint8_t>(0x00C7FBA0) != 0) {
            return true;
        }
    }
    return false;
}

// 0x009332C0
void CPickup::SetRegenerationTime() {
    const int32_t weaponType = GetWeaponTypeFromModel(m_nModelIndex);
    const uint32_t now = GetTimeInMs();

    switch (m_nType) {
    case 2u:
        m_nRegenerationTime = now + 45000u;
        break;
    case 4u:
        m_nRegenerationTime = now + 20000u;
        if (IsNetworkGame() || IsNetworkGame2()) {
            m_nRegenerationTime = now + 40000u;
        }
        break;
    case 5u:
        m_nRegenerationTime = now + 120000u;
        break;
    case 8u:
        if (IsNetworkGame() || IsNetworkGame2()) {
            m_nRegenerationTime = now + MoneyRegenTimeRef();
        } else {
            m_nRegenerationTime = now + 30000u;
        }
        break;
    case 9u:
    case 10u:
        m_nType = 9u;
        m_nRegenerationTime = now + 1500u;
        break;
    case 11u:
    case 12u:
        m_nType = 11u;
        m_nRegenerationTime = now + 1500u;
        break;
    case 15u:
        if (m_nModelIndex == GetBribeModel()) {
            m_nRegenerationTime = IsNetworkGame() ? (now + 60000u) : (now + 300000u);
        } else {
            m_nRegenerationTime = IsNetworkGame() ? (now + 45000u) : (now + 360000u);
        }
        break;
    case 23u:
        if (weaponType != 0) {
            if (weaponType == 47) {
                m_nRegenerationTime = now + WeaponRegenTimeRef();
            } else if (weaponType < 47) {
                auto* info = Core::Hook::Call<uint8_t*>(0x00924E80, weaponType);
                const int32_t mpRegen = *reinterpret_cast<int32_t*>(info + 0x7C);
                const uint32_t regen = (mpRegen == -1) ? *reinterpret_cast<uint32_t*>(info + 0x78)
                                                       : static_cast<uint32_t>(mpRegen);
                m_nRegenerationTime = now + regen;
            } else {
                const int32_t mi = m_nModelIndex;
                if (mi == GetHealthModel() || mi == *reinterpret_cast<int32_t*>(Core::Rebase(0x01230304))) {
                    m_nRegenerationTime = now + WeaponRegenTimeRef();
                } else if (mi == GetArmourModel()) {
                    m_nRegenerationTime = now + ArmourRegenTimeRef();
                }
            }
        }
        break;
    default:
        break;
    }
}

// 0x00933CD0
void CPickup::SetAmmo(int32_t ammo) {
    Core::Hook::CallMethod<void>(0x00447350, m_nAmmoEncrypted, ammo);
}

// 0x00933CE0
void CPickup::Init(bool resetRefIndex) {
    m_vecPos = {0.0f, 0.0f, 0.0f};
    m_nType = 0u;
    m_pObject = nullptr;
    m_nRegenerationTime = 0u;
    m_nFlags = static_cast<uint8_t>((m_nFlags & ~2u) | 1u);
    m_vecRotation[0] = 0.0f;
    m_vecRotation[1] = 0.0f;
    m_vecRotation[2] = 0.0f;
    m_vecRotation[3] = 0.0f;
    m_pInteriorInst = nullptr;
    SetAmmo(0);
    m_nFlags &= 3u;
    m_nFlags2 &= 0xF8u;
    m_nUnk0C = 0u;
    m_nLastAmmoGiveTime = 0u;
    m_nBlipIndex = -1;
    if (resetRefIndex) {
        m_nReferenceIndex = 1u;
    }
}

// 0x00933D60
void CPickup::GiveAmmoToPed(CPed* ped) {
    const int32_t weaponType = GetWeaponTypeFromModel(m_nModelIndex);
    auto* weaponInfo = Core::Hook::Call<uint8_t*>(0x00924E80, weaponType);
    const int32_t slot = *reinterpret_cast<int32_t*>(weaponInfo + 4);
    if (m_nType == 1u || slot < 1 || slot > 6) {
        return;
    }

    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);
    if (GetEpisodeId() >= 2 && slot == 3) {
        const int32_t slot3Weapon = *reinterpret_cast<int32_t*>(pedBytes + 0x310);
        if ((weaponType == 30 && slot3Weapon != 30) || (weaponType != 30 && slot3Weapon == 30)) {
            return;
        }
    }

    int32_t ammo = ReadEncryptedInt(m_nAmmoEncrypted);
    void* weaponData = pedBytes + 0x2B0;
    const int32_t currentSlotWeapon = *reinterpret_cast<int32_t*>(pedBytes + 0x2EC + slot * 12);

    if (ammo != 0) {
        if (ammo > 25000) {
            ammo = 24999;
            SetAmmo(24999);
        }
        Core::Hook::CallMethod<void>(0x009AA280, weaponData, currentSlotWeapon, ammo);
        Core::Hook::CallMethod<void>(0x007B9290, reinterpret_cast<void*>(Core::Rebase(0x010F85B0)), 0);
    } else if (m_nLastAmmoGiveTime == 0u) {
        auto* info2 = Core::Hook::Call<uint8_t*>(0x00924E80, weaponType);
        const uint16_t defaultAmmo = *reinterpret_cast<uint16_t*>(info2 + 0x80);
        Core::Hook::CallMethod<void>(0x009AA280, weaponData, currentSlotWeapon, static_cast<int32_t>(defaultAmmo));
        Core::Hook::CallMethod<void>(0x007B9290, reinterpret_cast<void*>(Core::Rebase(0x010F85B0)), 0);
    }

    SetAmmo(0);
    m_nLastAmmoGiveTime = GetTimeInMs();
}

// 0x00934D10
CPickup* CPickup::CopyFrom(const CPickup* src) {
    m_nLastAmmoGiveTime = src->m_nLastAmmoGiveTime;
    m_pObject = src->m_pObject;
    m_pInteriorInst = src->m_pInteriorInst;
    m_nUnk0C = src->m_nUnk0C;
    m_nBlipIndex = src->m_nBlipIndex;
    m_nRegenerationTime = src->m_nRegenerationTime;
    m_vecPos = src->m_vecPos;
    std::memcpy(m_vecRotation, src->m_vecRotation, sizeof(m_vecRotation));
    m_nModelIndex = src->m_nModelIndex;
    m_nReferenceIndex = src->m_nReferenceIndex;
    m_nType = src->m_nType;
    m_nFlags = src->m_nFlags;
    m_nFlags2 = static_cast<uint8_t>((m_nFlags2 & ~0x07u) | (src->m_nFlags2 & 0x07u));
    Core::Hook::CallMethod<void>(0x00447310, m_nAmmoEncrypted, src->m_nAmmoEncrypted);
    return this;
}

// 0x009350C0
uint8_t CPickup::Remove() {
    const int32_t index = static_cast<int32_t>(this - CPickups::GetPickupsArray());
    if (CRadar::IsBlipIdInUse(m_nBlipIndex)) {
        CRadar::RemoveBlip(m_nBlipIndex, 1u);
        m_nBlipIndex = -1;
    }

    DestroyObject();
    Init(false);

    uint8_t res = 0u;
    if (m_nType != 23u && IsNetworkGame()) {
        void* netMgr = *reinterpret_cast<void**>(Core::Rebase(0x018A8300));
        void* pickupHandler = Core::Hook::CallMethod<void*>(0x004930F0, netMgr);
        if (pickupHandler != nullptr && index >= 1400) {
            void* handler2 = Core::Hook::CallMethod<void*>(0x004930F0, netMgr);
            res = CallVTable<uint8_t>(handler2, 13, index - 1400);
        }
    }
    return res;
}

// 0x00935160
CVector* CPickup::GetWorldCenter(CVector* outPos) const {
    if (*reinterpret_cast<uint8_t*>(Core::Rebase(0x01549116)) == 0) {
        *outPos = m_vecPos;
        return outPos;
    }

    CMat34Temp rotMat{};
    Core::Hook::CallMethod<void>(0x0042F8A0, &rotMat, m_vecRotation);

    auto** modelInfoPtrs = reinterpret_cast<float**>(Core::Rebase(0x015F73B0));
    const float* mi = modelInfoPtrs[m_nModelIndex];
    const float midX = (mi[12] + mi[8]) * 0.5f;
    const float midY = (mi[13] + mi[9]) * 0.5f;
    const float midZ = (mi[14] + mi[10]) * 0.5f;

    const float scale = static_cast<float>(CPickups::CalcPickupScale(m_nModelIndex)) * 0.80000001f;
    const float offX = *reinterpret_cast<float*>(Core::Rebase(0x015666EC)) + midX * scale;
    const float offY = *reinterpret_cast<float*>(Core::Rebase(0x015666F4)) + midY * scale;
    const float offZ = *reinterpret_cast<float*>(Core::Rebase(0x015666F0)) + midZ * scale;

    outPos->x = (rotMat.at.x * offZ + rotMat.up.x * offY + rotMat.right.x * offX) + m_vecPos.x;
    outPos->y = (rotMat.at.y * offZ + rotMat.up.y * offY + rotMat.right.y * offX) + m_vecPos.y;
    outPos->z = (rotMat.at.z * offZ + rotMat.up.z * offY + rotMat.right.z * offX) + m_vecPos.z;
    return outPos;
}

// 0x00935870
bool CPickup::GiveUsRewardTimeToLive(CPlayerInfo* playerInfo, bool forceNoSwitch) {
    if (*reinterpret_cast<int32_t*>(Core::Rebase(0x010D0170)) == 1 ||
        *reinterpret_cast<uint32_t*>(Core::Rebase(0x010E1984)) != *reinterpret_cast<uint32_t*>(Core::Rebase(0x00E3447C)) ||
        *reinterpret_cast<int32_t*>(Core::Rebase(0x00F0E4A0)) == 18) {
        return false;
    }

    CPed* ped = (playerInfo != nullptr) ? playerInfo->m_pPed : nullptr;
    bool collected = false;

    if (ped != nullptr && playerInfo->CanControlPlayer()) {
        if (!CanBePickedUpByPed(ped)) {
            return false;
        }
        if (m_nType != 21u) {
            Core::Hook::Call<void>(0x007C3B90, 120, 0.1f, 0);
        }
    }

    const int32_t weaponType = GetWeaponTypeFromModel(m_nModelIndex);

    if (m_pObject != nullptr) {
        const int32_t mi = m_nModelIndex;
        const int32_t pigeonModel = GetPigeonModel();
        const int32_t seagullModel = GetSeagullModel();
        if (mi == pigeonModel || mi == seagullModel) {
            if (mi == pigeonModel) {
                Core::Hook::Call<void>(0x00962B90, 361, 1.0f);
            } else if (GetEpisodeId() == 1) {
                Core::Hook::Call<void>(0x00962B90, 143, 1.0f);
            } else {
                Core::Hook::Call<void>(0x00962B90, 211, 1.0f);
            }

            CWeaponInfo::RecordEvent41();
            Core::Hook::CallMethod<void>(0x00C82FC0, reinterpret_cast<void*>(Core::Rebase(0x0170B068)), m_pObject);

            uint8_t audioParams[0x44]{};
            Core::Hook::CallMethod<void>(0x00797520, audioParams);
            *reinterpret_cast<void**>(audioParams + 0x0C) = reinterpret_cast<uint8_t*>(m_pObject) + 0x264;
            *reinterpret_cast<void**>(audioParams + 0x20) = m_pObject->GetTypeSpecificPtr();

            const int32_t audioSlot = Core::Hook::Call<int32_t>(0x00799A90);
            const int32_t audioMeta = Core::Hook::Call<int32_t>(0x00799CC0, audioSlot);
            if (Core::Hook::CallMethod<uint8_t>(
                    0x00CE8E70,
                    reinterpret_cast<void*>(Core::Rebase(0x010F85B0)),
                    "PIGEON_EXPLOSION",
                    audioParams,
                    audioSlot,
                    audioMeta,
                    0) != 0) {
                int32_t extraData[3] = {0, -1, 99};
                const uint32_t soundHash = CModelInfo::HashString("PIGEON_EXPLOSION", 0);
                Core::Hook::Call<void>(0x007A9810, soundHash, 0, 0, 1, audioParams, extraData, m_pObject, audioSlot);
            } else {
                Core::Hook::Call<void>(0x00799B20, audioSlot);
            }

            int32_t remaining = 0;
            CPickup* pickups = CPickups::GetPickupsArray();
            for (int32_t i = 0; i < CPickups::MAX_PICKUPS; ++i) {
                if (pickups[i].m_nType != 0u &&
                    (pickups[i].m_nModelIndex == pigeonModel || pickups[i].m_nModelIndex == seagullModel) &&
                    &pickups[i] != this) {
                    ++remaining;
                }
            }

            if (remaining == 0) {
                const char* key = (mi == pigeonModel) ? "PU_PIGDONE"
                                                      : (GetEpisodeId() == 1 ? "PU_SEADONE" : "PU_SEADONEE2");
                ShowPickupHelpMessage(key, -1);
                if (mi == pigeonModel) {
                    PigeonDoneTimerRef() = 7000u;
                }
            } else if (remaining == 1) {
                const char* key = (mi == pigeonModel) ? "PU_PIGEON1"
                                                      : (GetEpisodeId() == 1 ? "PU_SEAGULL1" : "PU_SEAGULL1E2");
                ShowPickupHelpMessage(key, -1);
            } else {
                const char* key = (mi == pigeonModel) ? "PU_PIGEON"
                                                      : (GetEpisodeId() == 1 ? "PU_SEAGULL" : "PU_SEAGULLE2");
                ShowPickupHelpMessage(key, remaining);
            }
        }
    }

    if (weaponType != 0 && weaponType < 60) {
        CWeaponInfo::RecordEvent46(weaponType);
    }

    auto shareWeaponWithVehicleOccupants = [this, weaponType, ped]() {
        if ((m_nFlags & 0x10u) == 0 || weaponType == 0 || ped == nullptr || (ped->m_nPedFlags2 & 4u) == 0) {
            return;
        }
        CVehicle* veh = ped->m_pMyVehicle;
        if (veh == nullptr) {
            return;
        }
        const int32_t ammo = ReadEncryptedInt(m_nAmmoEncrypted);
        void* netEventMgr = reinterpret_cast<void*>(Core::Rebase(0x018CF5C8));
        CPed* driver = veh->m_pDriver;
        if (driver != nullptr && driver->m_nPedUnk219 != 0 && driver != ped) {
            Core::Hook::CallMethod<void>(0x004708B0, netEventMgr, driver, weaponType, ammo, 1);
        }
        for (uint32_t i = 0; i < veh->m_nMaxPassengers; ++i) {
            CPed* passenger = veh->m_pPassengers[i];
            if (passenger != nullptr && passenger->m_nPedUnk219 != 0 && passenger != ped) {
                Core::Hook::CallMethod<void>(0x004708B0, netEventMgr, passenger, weaponType, ammo, 1);
            }
        }
    };

    auto giveWeaponToPed = [this, weaponType, ped, forceNoSwitch](bool checkVehicleWeapon) {
        Core::Hook::Call<void>(0x00962B90, 299, 1.0f);

        auto* pedBytes = reinterpret_cast<uint8_t*>(ped);
        void* weaponData = pedBytes + 0x2B0;
        auto* pedIntel = *reinterpret_cast<uint8_t**>(pedBytes + 0x224);

        bool switchToWeapon = true;
        if (Core::Hook::CallMethod<uint8_t>(0x009AB640, weaponData, 0) != 0 ||
            forceNoSwitch ||
            Core::Hook::CallMethod<uint8_t>(0x00426910, pedIntel + 0x2E0, 0x1AF, 0) != 0) {
            switchToWeapon = false;
        }

        const int32_t activeSlot = *reinterpret_cast<int32_t*>(pedBytes + 0x2C8);
        if (Core::Hook::Call<int32_t>(0x0048A420, weaponType) == activeSlot) {
            switchToWeapon = true;
        }

        const int32_t currentWeapon = *reinterpret_cast<int32_t*>(pedBytes + 0x2EC + activeSlot * 12);
        if (*reinterpret_cast<uint8_t*>(Core::Rebase(0x00F2A05B)) != 0 &&
            IsNetworkGame() &&
            CPickups::IsWeaponBetterThanCurrent(currentWeapon, weaponType)) {
            switchToWeapon = true;
        }

        if (checkVehicleWeapon) {
            if (IsNetworkGame() && (ped->m_nPedFlags2 & 4u) != 0 && ped->m_pMyVehicle != nullptr) {
                void* newInfo = Core::Hook::Call<void*>(0x00924E80, weaponType);
                void* curInfo = Core::Hook::Call<void*>(0x00924E80, currentWeapon);
                if (newInfo != nullptr && curInfo != nullptr &&
                    Core::Hook::CallMethod<uint8_t>(0x009252D0, newInfo, ped) == 0) {
                    switchToWeapon = false;
                }
            }
            if (IsNetworkGame() &&
                GetEpisodeId() == 2 &&
                (ped->m_nPedFlags2 & 4u) != 0 &&
                ped->m_pMyVehicle != nullptr &&
                ped->m_pMyVehicle->m_nModelIndex == *reinterpret_cast<int32_t*>(Core::Rebase(0x01230478))) {
                switchToWeapon = false;
            }
        }

        int32_t ammo = ReadEncryptedInt(m_nAmmoEncrypted);
        if (ammo != 0) {
            if (ammo > 25000) {
                ammo = 24999;
                SetAmmo(24999);
            }
            Core::Hook::CallMethod<void>(0x009AB750, weaponData, weaponType, ammo, switchToWeapon ? 1 : 0, 1, 0);
        } else if (m_nLastAmmoGiveTime != 0u) {
            const int32_t slot = Core::Hook::Call<int32_t>(0x0048A420, weaponType);
            int32_t giveAmt = 5 - Core::Hook::CallMethod<int32_t>(0x009A9FB0, weaponData, slot);
            if (giveAmt < 0) {
                giveAmt = 0;
            }
            Core::Hook::CallMethod<void>(0x009AB750, weaponData, weaponType, giveAmt, switchToWeapon ? 1 : 0, 1, 0);
        } else {
            auto* info = Core::Hook::Call<uint8_t*>(0x00924E80, weaponType);
            const int32_t defaultAmmo = *reinterpret_cast<uint16_t*>(info + 0x80);
            Core::Hook::CallMethod<void>(0x009AB750, weaponData, weaponType, defaultAmmo, switchToWeapon ? 1 : 0, 1, 0);
        }

        if (checkVehicleWeapon && IsNetworkGame() && (ped->m_nPedFlags2 & 4u) != 0 && ped->m_pMyVehicle != nullptr) {
            const int32_t updatedSlot = *reinterpret_cast<int32_t*>(pedBytes + 0x2C8);
            const int32_t updatedWeapon = *reinterpret_cast<int32_t*>(pedBytes + 0x2EC + updatedSlot * 12);
            void* updatedInfo = Core::Hook::Call<void*>(0x00924E80, updatedWeapon);
            if (updatedInfo != nullptr && Core::Hook::CallMethod<uint8_t>(0x009252D0, updatedInfo, ped) == 0) {
                ped->UpdateVehicleSeatState();
            }
        }
    };

    switch (m_nType) {
    case 2u:
    case 15u:
    case 23u: {
        if (playerInfo != nullptr && playerInfo->CanControlPlayer()) {
            if (m_pObject != nullptr &&
                !CPickups::GiveSpecialPickup(m_pObject->m_nModelIndex, ped, playerInfo)) {
                if (Core::Hook::CallMethod<uint8_t>(0x009BE790, ped, weaponType, 0) == 0) {
                    GiveAmmoToPed(ped);
                    return false;
                }
                if (weaponType != 0) {
                    giveWeaponToPed(true);
                    Core::Hook::CallMethod<void>(
                        0x007B9EE0,
                        reinterpret_cast<void*>(Core::Rebase(0x010F85B0)),
                        weaponType,
                        static_cast<int32_t>(m_nType),
                        static_cast<int32_t>(m_nModelIndex));
                }
            }
        } else if (m_pObject != nullptr) {
            const CVector* pos = (m_pObject->m_pMatrix != nullptr)
                                     ? reinterpret_cast<const CVector*>(&m_pObject->m_pMatrix->pos)
                                     : &m_pObject->m_vecPos;
            Core::Hook::CallMethod<void>(
                0x007BA030,
                reinterpret_cast<void*>(Core::Rebase(0x010F85B0)),
                pos,
                weaponType,
                static_cast<int32_t>(m_nType),
                static_cast<int32_t>(m_nModelIndex));
        }

        SetRegenerationTime();
        collected = true;
        DestroyObject();
        m_nFlags |= 1u;
        if (CRadar::IsBlipIdInUse(m_nBlipIndex)) {
            CRadar::RemoveBlip(m_nBlipIndex, 1u);
            m_nBlipIndex = -1;
        }
        if (IsNetworkHost()) {
            void* netMgr = *reinterpret_cast<void**>(Core::Rebase(0x018A8300));
            if (Core::Hook::CallMethod<void*>(0x004930C0, netMgr) != nullptr) {
                void* handler = Core::Hook::CallMethod<void*>(0x004930C0, netMgr);
                const int32_t idx = static_cast<int32_t>(this - CPickups::GetPickupsArray());
                CallVTable<void>(handler, 13, idx);
            }
        }
        shareWeaponWithVehicleOccupants();
        return collected;
    }

    case 3u:
    case 4u:
    case 5u:
    case 22u: {
        if (playerInfo != nullptr &&
            playerInfo->CanControlPlayer() &&
            !CPickups::GiveSpecialPickup(m_nModelIndex, ped, playerInfo)) {
            if (Core::Hook::CallMethod<uint8_t>(0x009BE790, ped, weaponType, 0) == 0) {
                GiveAmmoToPed(ped);
                return false;
            }
            if (weaponType != 0) {
                giveWeaponToPed(false);
            }
            if (m_nModelIndex != *reinterpret_cast<int32_t*>(Core::Rebase(0x01549148))) {
                Core::Hook::CallMethod<void>(
                    0x007B9EE0,
                    reinterpret_cast<void*>(Core::Rebase(0x010F85B0)),
                    weaponType,
                    static_cast<int32_t>(m_nType),
                    static_cast<int32_t>(m_nModelIndex));
            }
        }
        collected = true;
        Remove();
        shareWeaponWithVehicleOccupants();
        return collected;
    }

    case 8u:
    case 19u: {
        if (IsNetworkGame()) {
            if (playerInfo != nullptr) {
                if (IsNetworkHost()) {
                    const int32_t cash = ReadEncryptedInt(m_nAmmoEncrypted);
                    playerInfo->m_pPed->AddUnkB98(cash);
                }
                if (playerInfo->CanControlPlayer()) {
                    Core::Hook::CallMethod<void>(0x007B9290, reinterpret_cast<void*>(Core::Rebase(0x010F85B0)), 1);
                }
            }
        } else if (playerInfo != nullptr && playerInfo->CanControlPlayer()) {
            const int32_t cash = ReadEncryptedInt(m_nAmmoEncrypted);
            playerInfo->AddMoney(cash);
            *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(playerInfo) + 0x55C) = 0u;
            Core::Hook::CallMethod<void>(0x007B9290, reinterpret_cast<void*>(Core::Rebase(0x010F85B0)), 1);
            const float cashStat = static_cast<float>(ReadEncryptedInt(m_nAmmoEncrypted));
            Core::Hook::Call<void>(0x00962B90, 117, cashStat);
        }
        collected = true;
        Remove();
        shareWeaponWithVehicleOccupants();
        return collected;
    }

    case 10u:
    case 12u:
        Remove();
        return false;

    case 14u:
        Remove();
        collected = true;
        if (playerInfo != nullptr && playerInfo->CanControlPlayer()) {
            Core::Hook::CallMethod<void>(0x007B9290, reinterpret_cast<void*>(Core::Rebase(0x010F85B0)), 6);
        }
        shareWeaponWithVehicleOccupants();
        return collected;

    case 17u:
        if ((m_nFlags & 4u) == 0) {
            m_nFlags |= 4u;
        }
        return false;

    default:
        return false;
    }
}

// ============================================================================
// CPickups
// ============================================================================

CPickup* CPickups::GetPickupsArray() {
    return reinterpret_cast<CPickup*>(Core::Rebase(0x01549150));
}

// 0x00932FF0
bool CPickups::RemoveFromCollectedList(int32_t uniqueIndex, int32_t* outPlayerIndex) {
    uint32_t* indices = CollectedIndicesPtr();
    int32_t* players = CollectedPlayersPtr();
    for (int32_t i = 0; i < MAX_COLLECTED_LIST; ++i) {
        if (static_cast<int32_t>(indices[i]) == uniqueIndex) {
            if (outPlayerIndex != nullptr) {
                *outPlayerIndex = players[i];
            }
            indices[i] = 0u;
            players[i] = -1;
            return true;
        }
    }
    return false;
}

// 0x00933040
bool CPickups::HasPickupBeenCollectedByPlayer(int32_t playerIndex, int32_t uniqueIndex) {
    uint32_t* indices = CollectedIndicesPtr();
    int32_t* players = CollectedPlayersPtr();
    for (int32_t i = 0; i < MAX_COLLECTED_LIST; ++i) {
        if (static_cast<int32_t>(indices[i]) == uniqueIndex && players[i] == playerIndex) {
            indices[i] = 0u;
            players[i] = -1;
            return true;
        }
    }
    return false;
}

// 0x009334D0
bool CPickups::IsAnyPickupNearPos(const CVector* pos, float radius) {
    CPickup* pickups = GetPickupsArray();
    for (int32_t i = 0; i < MAX_PICKUPS; ++i) {
        const float dx = pickups[i].m_vecPos.x - pos->x;
        const float dy = pickups[i].m_vecPos.y - pos->y;
        const float dz = pickups[i].m_vecPos.z - pos->z;
        if (std::sqrt((dy * dy + dx * dx) + dz * dz) < radius) {
            return true;
        }
    }
    return false;
}

// 0x00933550
void CPickups::PassTime(uint32_t deltaMs) {
    CPickup* pickups = GetPickupsArray();
    for (int32_t i = 0; i < MAX_PICKUPS; ++i) {
        const uint8_t type = pickups[i].m_nType;
        if (type != 0u && type != 16u) {
            if (pickups[i].m_nRegenerationTime <= deltaMs) {
                pickups[i].m_nRegenerationTime = 0u;
            } else {
                pickups[i].m_nRegenerationTime -= deltaMs;
            }
        }
    }
}

// 0x00933780
uint32_t CPickups::AddToCollectedList(int32_t index, int32_t playerIndex) {
    const uint32_t writePos = CollectedWritePosRef();
    const uint32_t refIdx = GetPickupsArray()[index].m_nReferenceIndex;
    CollectedIndicesPtr()[writePos] = (refIdx << 16) | static_cast<uint32_t>(index);
    CollectedPlayersPtr()[writePos] = playerIndex;
    uint32_t nextPos = writePos + 1u;
    CollectedWritePosRef() = nextPos;
    if (nextPos >= static_cast<uint32_t>(MAX_COLLECTED_LIST)) {
        CollectedWritePosRef() = 0u;
    }
    return nextPos;
}

// 0x009337F0
int32_t CPickups::GetActualPickupIndex(int32_t uniqueIndex) {
    if (uniqueIndex == -1) {
        return -1;
    }
    const int32_t idx = static_cast<uint16_t>(uniqueIndex);
    const uint16_t ref = static_cast<uint16_t>(static_cast<uint32_t>(uniqueIndex) >> 16);
    if (ref != GetPickupsArray()[idx].m_nReferenceIndex) {
        return -1;
    }
    return idx;
}

// 0x00933820
int32_t CPickups::CountPickupsOfType(int32_t type) {
    int32_t count = 0;
    CPickup* pickups = GetPickupsArray();
    for (int32_t i = 0; i < MAX_PICKUPS; ++i) {
        if (pickups[i].m_nType == type) {
            ++count;
        }
    }
    return count;
}

// 0x00933890
void CPickups::SetPickupsOfTypeFlag10(int32_t type, bool enable) {
    CPickup* pickups = GetPickupsArray();
    const uint8_t bit = enable ? 0x10u : 0x00u;
    for (int32_t i = 0; i < MAX_PICKUPS; ++i) {
        if (pickups[i].m_nType == type) {
            pickups[i].m_nFlags = static_cast<uint8_t>((pickups[i].m_nFlags & ~0x10u) | bit);
        }
    }
}

// 0x00933960
void CPickups::CheckLineForPigeonHit(const CVector* start, const CVector* end) {
    CPickup* pickups = GetPickupsArray();
    const int32_t pigeonModel = GetPigeonModel();
    const int32_t seagullModel = GetSeagullModel();
    for (int32_t i = 0; i < MAX_PICKUPS; ++i) {
        if (pickups[i].m_nType == 0u || pickups[i].m_pObject == nullptr) {
            continue;
        }
        const int32_t mi = pickups[i].m_pObject->m_nModelIndex;
        if (mi == pigeonModel || mi == seagullModel) {
            const CVector* pos = (pickups[i].m_pObject->m_pMatrix != nullptr)
                                     ? reinterpret_cast<const CVector*>(&pickups[i].m_pObject->m_pMatrix->pos)
                                     : &pickups[i].m_pObject->m_vecPos;
            if (Core::Hook::Call<double>(0x00C2F960, start, end, pos) < 0.25) {
                ShotPigeonIndexRef() = i;
                return;
            }
        }
    }
}

// 0x009339E0
void CPickups::CheckSphereForPigeonHit(const CVector* pos, float radius) {
    CPickup* pickups = GetPickupsArray();
    const int32_t pigeonModel = GetPigeonModel();
    const int32_t seagullModel = GetSeagullModel();
    const float radiusSq = radius * radius;
    for (int32_t i = 0; i < MAX_PICKUPS; ++i) {
        if (pickups[i].m_nType == 0u || pickups[i].m_pObject == nullptr) {
            continue;
        }
        const int32_t mi = pickups[i].m_pObject->m_nModelIndex;
        if (mi == pigeonModel || mi == seagullModel) {
            const CVector* objPos = (pickups[i].m_pObject->m_pMatrix != nullptr)
                                        ? reinterpret_cast<const CVector*>(&pickups[i].m_pObject->m_pMatrix->pos)
                                        : &pickups[i].m_pObject->m_vecPos;
            const float dx = objPos->x - pos->x;
            const float dy = objPos->y - pos->y;
            const float dz = objPos->z - pos->z;
            if ((dz * dz + dx * dx) + dy * dy < radiusSq) {
                ShotPigeonIndexRef() = i;
                return;
            }
        }
    }
}

// 0x00933A90
void CPickups::CreateTempBlipsNearPos(const CVector* pos, float radius, int32_t category) {
    CPickup* pickups = GetPickupsArray();
    const float radiusSq = radius * radius;
    void** modelInfoPtrs = reinterpret_cast<void**>(Core::Rebase(0x015F73B0));

    for (int32_t i = 0; i < MAX_PICKUPS; ++i) {
        if (pickups[i].m_nType == 0u || (pickups[i].m_nFlags & 1u) != 0) {
            continue;
        }

        const int32_t mi = pickups[i].m_nModelIndex;
        if (category == 0) {
            if (mi != GetPigeonModel() && mi != GetSeagullModel()) {
                continue;
            }
        } else if (category == 1) {
            if (CallVTable<uint8_t>(modelInfoPtrs[mi], 3) != 4u) {
                continue;
            }
        } else if (category == 2) {
            if (mi != GetHealthModel()) {
                continue;
            }
        } else {
            continue;
        }

        const float dx = pickups[i].m_vecPos.x - pos->x;
        const float dy = pickups[i].m_vecPos.y - pos->y;
        if (dx * dx + dy * dy < radiusSq && !CRadar::IsBlipIdInUse(pickups[i].m_nBlipIndex)) {
            CVector4 blipPos{pickups[i].m_vecPos.x, pickups[i].m_vecPos.y, pickups[i].m_vecPos.z, 0.0f};
            const int32_t blip = Core::Hook::Call<int32_t>(0x00812780, &blipPos, "TempPickupBlip", i);
            pickups[i].m_nFlags |= 0x20u;
            pickups[i].m_nBlipIndex = blip;
        }
    }
}

// 0x00933BC0
void CPickups::RemoveTempBlips() {
    CPickup* pickups = GetPickupsArray();
    for (int32_t i = 0; i < MAX_PICKUPS; ++i) {
        if ((pickups[i].m_nFlags & 0x20u) != 0 && CRadar::IsBlipIdInUse(pickups[i].m_nBlipIndex)) {
            CRadar::RemoveBlip(pickups[i].m_nBlipIndex, 1u);
            pickups[i].m_nBlipIndex = -1;
        }
    }
}

// 0x00933C00
bool CPickups::IsWeaponBetterThanCurrent(int32_t currentWeapon, int32_t newWeapon) {
    auto* newInfo = Core::Hook::Call<uint8_t*>(0x00924E80, newWeapon);
    auto* curInfo = Core::Hook::Call<uint8_t*>(0x00924E80, currentWeapon);
    if (newInfo == nullptr || curInfo == nullptr) {
        return false;
    }

    const int32_t newSlot = *reinterpret_cast<int32_t*>(newInfo + 4);
    const int32_t curSlot = *reinterpret_cast<int32_t*>(curInfo + 4);
    switch (newSlot) {
    case 2:
        return curSlot == 2 &&
               *reinterpret_cast<int32_t*>(curInfo + 0x10) < *reinterpret_cast<int32_t*>(newInfo + 0x10);
    case 3:
        return GetEpisodeId() == 2 && newWeapon >= 21 && (curSlot == 2 || curSlot == 4);
    case 4:
        return curSlot == 2;
    case 5:
        return curSlot == 2 || curSlot == 4;
    default:
        return false;
    }
}

// 0x00933CA0
void CPickups::ResetWeaponRegenTime() {
    WeaponRegenTimeRef() = 120000u;
}

// 0x00933CB0
void CPickups::ResetArmourRegenTime() {
    ArmourRegenTimeRef() = 120000u;
}

// 0x00933CC0
void CPickups::ResetMoneyRegenTime() {
    MoneyRegenTimeRef() = 60000u;
}

// 0x009340B0
void CPickups::AddPickupGlow(CDynamicEntity* entity) {
    if (entity->m_nModelIndex == GetHealthModel()) {
        auto* drawHandler = reinterpret_cast<uint8_t**>(entity->m_pDrawHandler);
        if (drawHandler != nullptr && *drawHandler != nullptr &&
            *reinterpret_cast<void**>(*drawHandler + 0x0C) != nullptr &&
            Core::Hook::CallMethod<void*>(0x00447A20, entity) == nullptr) {
            entity->InitSkeleton();
        }
    }

    const CVector* pos = (entity->m_pMatrix != nullptr)
                             ? reinterpret_cast<const CVector*>(&entity->m_pMatrix->pos)
                             : &entity->m_vecPos;
    const float gx = pos->x;
    const float gy = pos->y;
    const float gz = pos->z + 0.2f;

    const float dx = gx - *reinterpret_cast<float*>(Core::Rebase(0x011DC4E0));
    const float dy = gy - *reinterpret_cast<float*>(Core::Rebase(0x011DC4E4));
    const float dz = gz - *reinterpret_cast<float*>(Core::Rebase(0x011DC4E8));
    const float dist = std::sqrt((dz * dz + dy * dy) + dx * dx);
    if (dist >= 30.0f) {
        return;
    }

    float alpha = 1.0f - (dist - 22.0f) * 0.125f;
    if (alpha >= 1.0f) {
        alpha = 1.0f;
    }

    int32_t slot = -1;
    if (GlowCountRef() < MAX_GLOWS) {
        slot = GlowCountRef()++;
    } else {
        float maxDist = dist;
        float* dists = GlowDistsPtr();
        for (int32_t i = 0; i < MAX_GLOWS; ++i) {
            if (dists[i] > maxDist) {
                maxDist = dists[i];
                slot = i;
            }
        }
    }

    if (slot >= 0) {
        GlowDistsPtr()[slot] = dist;
        GlowAlphasPtr()[slot] = alpha;
        GlowPositionsPtr()[slot] = {gx, gy, gz, 0.0f};
        GlowModelsPtr()[slot] = entity->m_nModelIndex;
    }
}

// 0x00934280
void CPickups::RenderPickupGlows() {
    const float radius = IsNetworkGame() ? 2.2f : 1.5f;
    const int32_t count = GlowCountRef();
    const int32_t healthModel = GetHealthModel();
    const int32_t model970 = *reinterpret_cast<int32_t*>(Core::Rebase(0x01230970));
    const int32_t lightParam = *reinterpret_cast<int32_t*>(Core::Rebase(0x00F22284));

    for (int32_t i = 0; i < count; ++i) {
        const int32_t mi = GlowModelsPtr()[i];
        float intensity = 25.0f;
        CVector4 color{};
        if (mi == healthModel) {
            color = {0.34509805f, 0.49019608f, 0.34901962f, 0.0f};
        } else if (mi == model970) {
            color = {0.15f, 0.35f, 0.0f, 0.0f};
            intensity = 20.0f;
        } else {
            color = {1.0f, 0.225f, 0.0f, 0.0f};
        }

        if (GetEpisodeId() == 2) {
            intensity *= 0.64999998f;
        }

        CVector4 dir{0.0f, 0.0f, -1.0f, 0.0f};
        CVector4 tangent{0.0f, 1.0f, 0.0f, 0.0f};
        const float finalIntensity = GlowAlphasPtr()[i] * intensity;
        Core::Hook::Call<uint8_t>(
            0x008C60E0,
            0,
            0,
            513,
            &dir,
            &tangent,
            &GlowPositionsPtr()[i],
            &color,
            finalIntensity,
            0,
            lightParam,
            radius,
            0.30000001f,
            3.0f,
            -1,
            0,
            0);
    }

    GlowCountRef() = 0;
}

// 0x00934440
float* CPickups::FindPositionForNewPickup(
    float x,
    float y,
    float z,
    float* outX,
    float* outY,
    float* outZ,
    float extraRadius) {
    float groundZ = z;
    uint8_t found1 = 0u;
    float probeZ = static_cast<float>(Core::Hook::Call<double>(0x00994490, x, y, z + 1.5f, &found1, 0, 4));
    if (found1 != 0u) {
        const float diff1 = z - probeZ;
        if (std::fabs(diff1) < 1.5f) {
            groundZ = probeZ;
            uint8_t found2 = 0u;
            const float probeZ2 = static_cast<float>(
                Core::Hook::Call<double>(0x00994490, x, y, probeZ - 0.050000001f, &found2, 0, 4));
            if (found2 != 0u && std::fabs(diff1) > std::fabs(z - probeZ2)) {
                groundZ = probeZ2;
            }
        }
    }

    const float dist = extraRadius + 1.6f;
    for (int32_t attempt = 0; attempt < 32; ++attempt) {
        const double angle =
            static_cast<double>(static_cast<uint8_t>(Core::Hook::Call<int32_t>(0x00D0D21A))) * 0.024543693;
        CVector4 candidate{
            x + static_cast<float>(std::sin(angle)) * dist,
            y + static_cast<float>(std::cos(angle)) * dist,
            groundZ,
            0.0f};

        candidate.z = static_cast<float>(
            Core::Hook::Call<double>(0x00994490, candidate.x, candidate.y, candidate.z + 1.0f, &found1, 0, 4));
        if (found1 == 0u) {
            continue;
        }

        const float dx = candidate.x - x;
        const float dy = candidate.y - y;
        const float dz = (candidate.z + 0.30000001f) - (groundZ + 0.30000001f);
        const float segLen = std::sqrt((dz * dz + dy * dy) + dx * dx);
        const float extendScale = (segLen + 0.30000001f) / segLen;

        CVector4 lineStart{x, y, groundZ + 0.30000001f, 0.0f};
        CVector4 lineEnd{
            x + dx * extendScale,
            y + dy * extendScale,
            (groundZ + 0.30000001f) + dz * extendScale,
            0.0f};

        CVector p1{};
        CVector p2{};
        CVector p3{};
        CVector p4{};
        const float pdy = candidate.y - CPlayerInfo::FindPlayerCoors(&p1)->y;
        const float pdySq = (candidate.y - CPlayerInfo::FindPlayerCoors(&p2)->y) * pdy;
        const float pdx = candidate.x - CPlayerInfo::FindPlayerCoors(&p3)->x;
        const float pDist = std::sqrt((candidate.x - CPlayerInfo::FindPlayerCoors(&p4)->x) * pdx + pdySq);

        if (pDist <= 2.0f) {
            if (attempt <= 16) {
                continue;
            }
        } else if (attempt <= 16) {
            const CVector candVec{candidate.x, candidate.y, candidate.z};
            if (IsAnyPickupNearPos(&candVec, 1.3f)) {
                continue;
            }
        }

        const int32_t flags = (attempt < 16) ? 134 : 6;
        if (Core::Hook::Call<uint8_t>(0x009933E0, &lineStart, &lineEnd, 0, flags, 0, 4) == 0) {
            continue;
        }
        if (attempt <= 24 && Core::Hook::Call<int32_t>(0x009940B0, &candidate, 0.5f, 0, 8, 0, 0) != 0) {
            continue;
        }

        *outX = candidate.x;
        *outY = candidate.y;
        *outZ = candidate.z;
        return outY;
    }

    *outX = x;
    *outY = y;
    *outZ = groundZ;
    return outY;
}

// 0x009348C0
int32_t CPickups::SnapObjectToGround(CEntity* obj) {
    const CVector* pos = (obj->m_pMatrix != nullptr)
                             ? reinterpret_cast<const CVector*>(&obj->m_pMatrix->pos)
                             : &obj->m_vecPos;

    alignas(16) uint8_t hitResult[0x60]{};
    const float defX = *reinterpret_cast<float*>(Core::Rebase(0x018A8C50));
    const float defY = *reinterpret_cast<float*>(Core::Rebase(0x018A8C54));
    const float defZ = *reinterpret_cast<float*>(Core::Rebase(0x018A8C58));

    *reinterpret_cast<uint32_t*>(hitResult + 0x00) = 0u;
    for (int32_t k = 0; k < 3; ++k) {
        auto* v = reinterpret_cast<float*>(hitResult + 0x10 + k * 0x10);
        v[0] = defX;
        v[1] = defY;
        v[2] = defZ;
    }
    *reinterpret_cast<float*>(hitResult + 0x40) = 0.0f;
    *reinterpret_cast<float*>(hitResult + 0x44) = 0.0f;
    *reinterpret_cast<uint32_t*>(hitResult + 0x48) = 0u;
    *reinterpret_cast<int16_t*>(hitResult + 0x4C) = -1;
    *reinterpret_cast<uint16_t*>(hitResult + 0x4E) = 0u;
    *reinterpret_cast<uint8_t*>(hitResult + 0x50) = 0u;
    *reinterpret_cast<uint16_t*>(hitResult + 0x52) = 0u;

    CVector4 startPos{pos->x, pos->y, pos->z + 1.5f, 0.0f};
    CVector4 endPos{pos->x, pos->y, pos->z - 0.30000001f, 0.0f};

    const int32_t hit = Core::Hook::Call<int32_t>(0x00991D00, &startPos, &endPos, obj, hitResult, 6, 1, 4);
    if (hit != 0) {
        const auto* hitPos = reinterpret_cast<const float*>(hitResult + 0x10);
        CVector4 newPos{hitPos[0], hitPos[1], hitPos[2] + 0.30000001f, 0.0f};
        return CallVTable<int32_t>(obj, 2, &newPos, 0, 0);
    }
    return 0;
}

// 0x00934A20
int32_t CPickups::GetNewUniquePickupIndex(int32_t index) {
    CPickup& p = GetPickupsArray()[index];
    if (p.m_nReferenceIndex >= 0xFFFEu) {
        p.m_nReferenceIndex = 1u;
    } else {
        ++p.m_nReferenceIndex;
    }
    return static_cast<int32_t>((static_cast<uint32_t>(p.m_nReferenceIndex) << 16) | static_cast<uint32_t>(index));
}

// 0x00934A60
void CPickups::RepairPlayerVehicle(CVehicle* veh) {
    auto* vehBytes = reinterpret_cast<uint8_t*>(veh);
    void* netObj = *reinterpret_cast<void**>(vehBytes + 0x6C);
    if (netObj == nullptr || *reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(netObj) + 0x0E) == 0) {
        const float curHealth = static_cast<float>(CallVTable<double>(veh, 63));
        const float newHealth = (curHealth >= 1000.0f) ? curHealth : 1000.0f;
        CallVTable<void>(veh, 61, newHealth, 0);
    }

    const uint32_t vehType = *reinterpret_cast<uint32_t*>(vehBytes + 0x1350);
    if (vehType <= 2u || vehType == 4u) {
        CallVTable<void>(veh, 101);
    }

    if (veh->m_nModelIndex == *reinterpret_cast<int32_t*>(Core::Rebase(0x01230478)) &&
        IsNetworkGame() &&
        GetEpisodeId() == 2) {
        CallVTable<void>(veh, 61, *reinterpret_cast<float*>(Core::Rebase(0x00F2A078)), 0);
        *reinterpret_cast<float*>(vehBytes + 0x1128) = *reinterpret_cast<float*>(Core::Rebase(0x00F2A07C));
        *reinterpret_cast<float*>(vehBytes + 0x10FC) = *reinterpret_cast<float*>(Core::Rebase(0x00F2A080));
    }
}

// 0x00934B40
bool CPickups::FindNearestPigeonPos(CVector* outPos) {
    if (CStats::GetStatValue(361) > 0.0) {
        return false;
    }

    CVector playerPos{};
    CPlayerInfo::FindPlayerCoors(&playerPos);

    CPickup* pickups = GetPickupsArray();
    const int32_t pigeonModel = GetPigeonModel();
    const int32_t seagullModel = GetSeagullModel();
    for (int32_t i = 0; i < MAX_PICKUPS; ++i) {
        if (pickups[i].m_nType == 0u || pickups[i].m_pObject == nullptr) {
            continue;
        }
        const int32_t mi = pickups[i].m_nModelIndex;
        if (mi == pigeonModel || mi == seagullModel) {
            const float dx = playerPos.x - pickups[i].m_vecPos.x;
            const float dy = playerPos.y - pickups[i].m_vecPos.y;
            const float dz = playerPos.z - pickups[i].m_vecPos.z;
            if (std::sqrt((dz * dz + dy * dy) + dx * dx) < 8.0f) {
                *outPos = pickups[i].m_vecPos;
                return true;
            }
        }
    }
    return false;
}

// 0x00934C60
double CPickups::CalcPickupScale(int32_t modelIndex) {
    auto** modelInfoPtrs = reinterpret_cast<float**>(Core::Rebase(0x015F73B0));
    const float* mi = modelInfoPtrs[modelIndex];
    float maxDim = mi[12] - mi[8];
    const float dimY = mi[13] - mi[9];
    if (maxDim <= dimY) {
        maxDim = dimY;
    }
    const float dimZ = mi[14] - mi[10];
    if (maxDim <= dimZ) {
        maxDim = dimZ;
    }

    float scale = 2.5f / maxDim;
    if (scale < 1.0f) {
        scale = 1.0f;
    } else if (scale >= 6.0f) {
        scale = 6.0f;
    }

    const double phase = static_cast<double>(GetTimeInMs() & 0x3FFu) * 0.0061328127;
    return (std::sin(phase) * 0.050000001 + 1.0) * ((static_cast<double>(scale) - 1.0) * 0.5 + 1.0);
}

// 0x00934E30
bool CPickups::Load() {
    int32_t slotIndex = -1;
    CPickup tempPickup{};
    Core::Hook::CallMethod<void>(0x00447290, tempPickup.m_nAmmoEncrypted);

    int32_t savedCount = 0;
    Core::Hook::Call<void>(0x0082DEB0, &savedCount, 4);

    if (IsCalculatingSaveSize() == 0 && *reinterpret_cast<int32_t*>(Core::Rebase(0x010F8078)) == 1) {
        Core::Hook::CallMethod<void>(0x00814300, *reinterpret_cast<void**>(Core::Rebase(0x019AB8F0)));
    }

    CPickup* pickups = GetPickupsArray();
    CSavePickup saveData{};
    for (int32_t i = 0; i < MAX_SAVE_PICKUPS; ++i) {
        Core::Hook::Call<void>(0x0082DEB0, &slotIndex, 4);
        Core::Hook::Call<void>(0x0082DEB0, &saveData, sizeof(CSavePickup));
        saveData.CopyToPickup(&tempPickup);
        if (IsCalculatingSaveSize() == 0 && i < savedCount) {
            pickups[slotIndex].CopyFrom(&tempPickup);
            if (pickups[slotIndex].m_nType != 0u && pickups[slotIndex].m_pObject != nullptr) {
                pickups[slotIndex].m_pObject = nullptr;
                pickups[slotIndex].m_nFlags &= static_cast<uint8_t>(~8u);
            }
        }
    }

    Core::Hook::Call<void>(0x0082DEB0, Core::Rebase(0x00F2A058), 1);
    Core::Hook::Call<void>(0x0082DEB0, &PigeonDoneTimerRef(), 4);
    Core::Hook::CallMethod<void>(0x004475F0, tempPickup.m_nAmmoEncrypted);
    return true;
}

// 0x00934F70
void CPickups::Reset() {
    CPickup* pickups = GetPickupsArray();
    for (int32_t i = 0; i < MAX_PICKUPS; ++i) {
        pickups[i].Init(true);
    }

    int32_t* players = CollectedPlayersPtr();
    uint32_t* indices = CollectedIndicesPtr();
    for (int32_t i = 0; i < MAX_COLLECTED_LIST; ++i) {
        players[i] = -1;
        indices[i] = 0u;
    }

    *reinterpret_cast<uint8_t*>(Core::Rebase(0x00F2A058)) = 0x0Au;
    *reinterpret_cast<uint8_t*>(Core::Rebase(0x00F2A059)) = 1u;
    *reinterpret_cast<uint8_t*>(Core::Rebase(0x00F2A05A)) = 1u;
    *reinterpret_cast<uint8_t*>(Core::Rebase(0x00F2A05B)) = 1u;
    *reinterpret_cast<uint8_t*>(Core::Rebase(0x00F2A064)) = 1u;

    CollectedWritePosRef() = 0u;
    *reinterpret_cast<uint32_t*>(Core::Rebase(0x0154910C)) = 0u;
    *reinterpret_cast<uint32_t*>(Core::Rebase(0x01549110)) = 0u;
    ShotPigeonIndexRef() = -1;

    *reinterpret_cast<uint8_t*>(Core::Rebase(0x01549114)) = 0u;
    *reinterpret_cast<uint8_t*>(Core::Rebase(0x01549116)) = 0u;
    *reinterpret_cast<uint8_t*>(Core::Rebase(0x01549117)) = 0u;
    *reinterpret_cast<uint8_t*>(Core::Rebase(0x01549118)) = 0u;
    *reinterpret_cast<uint8_t*>(Core::Rebase(0x0154911A)) = 0u;
    *reinterpret_cast<uint8_t*>(Core::Rebase(0x01549119)) = 0u;

    GlowCountRef() = 0;
    PigeonDoneTimerRef() = 0u;
    *reinterpret_cast<int32_t*>(Core::Rebase(0x00F2A060)) = 1400;
}

// 0x009352E0
void CPickups::RemoveMoneyAndWeaponDropsInArea(const CVector* pos, float radius) {
    CPickup* pickups = GetPickupsArray();
    for (int32_t i = 0; i < MAX_PICKUPS; ++i) {
        const uint8_t type = pickups[i].m_nType;
        if (type == 4u || type == 5u || type == 8u) {
            const float dx = pickups[i].m_vecPos.x - pos->x;
            const float dy = pickups[i].m_vecPos.y - pos->y;
            const float dz = pickups[i].m_vecPos.z - pos->z;
            if (std::sqrt((dy * dy + dx * dx) + dz * dz) < radius) {
                pickups[i].Remove();
            }
        }
    }
}

// 0x009353B0
bool CPickups::GiveSpecialPickup(int32_t modelIndex, CPed* ped, CPlayerInfo* playerInfo) {
    if (modelIndex == GetArmourModel()) {
        const float maxArmour = static_cast<float>(
            *reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(playerInfo) + 0x54C));
        Core::Hook::CallMethod<void>(0x0089E640, ped, maxArmour);
        Core::Hook::CallMethod<void>(0x007B9290, reinterpret_cast<void*>(Core::Rebase(0x010F85B0)), 3);
        return true;
    }

    if (modelIndex == *reinterpret_cast<int32_t*>(Core::Rebase(0x0154913C))) {
        Core::Hook::CallMethod<void>(0x007B9290, reinterpret_cast<void*>(Core::Rebase(0x010F85B0)), 5);
        return true;
    }

    if (modelIndex == GetBribeModel()) {
        auto* pInfo = reinterpret_cast<uint8_t*>(ped->m_pPlayerInfo);
        auto* wanted = (pInfo != nullptr) ? reinterpret_cast<CWanted*>(pInfo + 0x60) : nullptr;
        int32_t newLevel = wanted->GetWantedLevel() - 1;
        if (newLevel < 0) {
            newLevel = 0;
        }
        Core::Hook::CallMethod<void>(0x009BEEF0, ped, newLevel, 0);
        Core::Hook::Call<void>(0x00962B90, 448, 1.0f);
        Core::Hook::CallMethod<void>(0x007B9290, reinterpret_cast<void*>(Core::Rebase(0x010F85B0)), 2);
        return true;
    }

    if (modelIndex == *reinterpret_cast<int32_t*>(Core::Rebase(0x015666D4))) {
        Core::Hook::CallMethod<void>(0x007B9290, reinterpret_cast<void*>(Core::Rebase(0x010F85B0)), 4);
        return true;
    }

    if (modelIndex != GetHealthModel()) {
        return false;
    }

    if (playerInfo != nullptr) {
        if (*reinterpret_cast<uint8_t*>(Core::Rebase(0x00F2A064)) != 0) {
            CPed* pPed = playerInfo->m_pPed;
            if ((pPed->m_nPedFlags2 & 4u) != 0 && pPed->m_pMyVehicle != nullptr) {
                if (IsNetworkGame() && (pPed->m_pMyVehicle->m_nFlags2 & 0x7C00u) == 0x0C00u) {
                    return true;
                }
                RepairPlayerVehicle(pPed->m_pMyVehicle);
            }
        }

        const float maxHealth = static_cast<float>(
            *reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(playerInfo) + 0x54A));
        static_cast<void>(CallVTable<double>(ped, 63));
        Core::Hook::Call<void>(0x00962B90, 362, 1.0f);
        CallVTable<void>(ped, 61, maxHealth, 0);
        *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(playerInfo) + 0x55C) = 0u;
        Core::Hook::CallMethod<void>(0x007B9290, reinterpret_cast<void*>(Core::Rebase(0x010F85B0)), 7);
    }
    return true;
}

// 0x009355C0
void CPickups::RemoveTemporaryPickups() {
    CPickup* pickups = GetPickupsArray();
    for (int32_t i = 0; i < MAX_PICKUPS; ++i) {
        if (pickups[i].m_nType == 22u || pickups[i].m_nType == 23u) {
            pickups[i].Remove();
        }
    }
}

// 0x009355F0
void CPickups::RemovePickupsOfType(int32_t type) {
    CPickup* pickups = GetPickupsArray();
    for (int32_t i = 0; i < MAX_PICKUPS; ++i) {
        if (pickups[i].m_nType == type) {
            pickups[i].Remove();
        }
    }
    if (type == 23) {
        *reinterpret_cast<uint32_t*>(Core::Rebase(0x01549110)) = 0u;
    }
}

// 0x00935630
bool CPickups::Save() {
    int32_t invalidIdx = -1;
    CPickup emptyPickup{};
    CPickup tempPickup{};
    Core::Hook::CallMethod<void>(0x00447290, emptyPickup.m_nAmmoEncrypted);
    Core::Hook::CallMethod<void>(0x00447290, tempPickup.m_nAmmoEncrypted);

    emptyPickup.m_nType = 0u;
    emptyPickup.m_nFlags = static_cast<uint8_t>((emptyPickup.m_nFlags & ~2u) | 1u);
    emptyPickup.m_pObject = nullptr;
    emptyPickup.m_pInteriorInst = nullptr;
    emptyPickup.m_nReferenceIndex = 1u;

    CSavePickup emptySave{};
    emptySave.CopyFromPickup(&emptyPickup);

    if (IsCalculatingSaveSize() == 0) {
        RemoveTempBlips();
    }

    CPickup* pickups = GetPickupsArray();
    int32_t activeCount = 0;
    for (int32_t i = 0; i < MAX_PICKUPS; ++i) {
        if (pickups[i].m_nType != 0u) {
            ++activeCount;
        }
    }

    Core::Hook::Call<void>(0x0082DEA0, &activeCount, 4);
    if (IsCalculatingSaveSize() == 0 && GetEpisodeId() == 1) {
        Core::Hook::CallMethod<void>(0x00814300, *reinterpret_cast<void**>(Core::Rebase(0x019AB8F0)));
    }

    int32_t written = 0;
    CSavePickup curSave{};
    for (int32_t i = 0; i < MAX_PICKUPS; ++i) {
        if (pickups[i].m_nType != 0u && written < MAX_SAVE_PICKUPS) {
            tempPickup.CopyFrom(&pickups[i]);
            int32_t slotIdx = i;
            Core::Hook::Call<void>(0x0082DEA0, &slotIdx, 4);
            curSave.CopyFromPickup(&tempPickup);
            Core::Hook::Call<void>(0x0082DEA0, &curSave, sizeof(CSavePickup));
            ++written;
        }
    }

    for (int32_t i = written; i < MAX_SAVE_PICKUPS; ++i) {
        Core::Hook::Call<void>(0x0082DEA0, &invalidIdx, 4);
        Core::Hook::Call<void>(0x0082DEA0, &emptySave, sizeof(CSavePickup));
    }

    Core::Hook::Call<void>(0x0082DEA0, Core::Rebase(0x00F2A058), 1);
    Core::Hook::Call<void>(0x0082DEA0, &PigeonDoneTimerRef(), 4);

    Core::Hook::CallMethod<void>(0x004475F0, tempPickup.m_nAmmoEncrypted);
    Core::Hook::CallMethod<void>(0x004475F0, emptyPickup.m_nAmmoEncrypted);
    return true;
}

// 0x009357E0
int32_t CPickups::Init() {
    return Core::Hook::CallMethod<int32_t>(
        0x00B3CC50,
        reinterpret_cast<void*>(Core::Rebase(0x01692078)),
        "Pickups",
        &CPickups::Load,
        &CPickups::Save);
}

// 0x00935800
void CPickups::RemoveAllPickups() {
    CPickup* pickups = GetPickupsArray();
    for (int32_t i = 0; i < MAX_PICKUPS; ++i) {
        if (pickups[i].m_nType != 0u) {
            pickups[i].Remove();
        }
    }
}

// 0x00935820
void CPickups::RemovePickup(int32_t uniqueIndex) {
    const int32_t idx = GetActualPickupIndex(uniqueIndex);
    if (idx == -1) {
        return;
    }
    CPickup& p = GetPickupsArray()[idx];
    if (IsNetworkGame() && p.m_nType != 23u) {
        IsNetworkHost();
    }
    p.Remove();
}

void CPickups::InjectHooks() {
    Core::Hook::Install(0x00932FF0, &CPickups::RemoveFromCollectedList);
    Core::Hook::Install(0x00933040, &CPickups::HasPickupBeenCollectedByPlayer);
    Core::Hook::Install(0x00933090, &Hook_CanBePickedUpByPed);
    Core::Hook::Install(0x00933150, &Hook_SetInterior);
    Core::Hook::Install(0x009331B0, &Hook_IsWithinStreamingRange);
    Core::Hook::Install(0x00933220, &Hook_DestroyObject);
    Core::Hook::Install(0x00933280, &Hook_IsBlockedFromPickup);
    Core::Hook::Install(0x009332C0, &Hook_SetRegenerationTime);
    Core::Hook::Install(0x009334D0, &CPickups::IsAnyPickupNearPos);
    Core::Hook::Install(0x00933550, &CPickups::PassTime);
    Core::Hook::Install(0x00933780, &CPickups::AddToCollectedList);
    Core::Hook::Install(0x009337F0, &CPickups::GetActualPickupIndex);
    Core::Hook::Install(0x00933820, &CPickups::CountPickupsOfType);
    Core::Hook::Install(0x00933890, &CPickups::SetPickupsOfTypeFlag10);
    Core::Hook::Install(0x00933960, &CPickups::CheckLineForPigeonHit);
    Core::Hook::Install(0x009339E0, &CPickups::CheckSphereForPigeonHit);
    Core::Hook::Install(0x00933A90, &CPickups::CreateTempBlipsNearPos);
    Core::Hook::Install(0x00933BC0, &CPickups::RemoveTempBlips);
    Core::Hook::Install(0x00933C00, &CPickups::IsWeaponBetterThanCurrent);
    Core::Hook::Install(0x00933CA0, &CPickups::ResetWeaponRegenTime);
    Core::Hook::Install(0x00933CB0, &CPickups::ResetArmourRegenTime);
    Core::Hook::Install(0x00933CC0, &CPickups::ResetMoneyRegenTime);
    Core::Hook::Install(0x00933CD0, &Hook_SetAmmo);
    Core::Hook::Install(0x00933CE0, &Hook_PickupInit);
    Core::Hook::Install(0x00933D60, &Hook_GiveAmmoToPed);
    Core::Hook::Install(0x00933E70, &Hook_SavePickupCopyFrom);
    Core::Hook::Install(0x00933F90, &Hook_SavePickupCopyTo);
    Core::Hook::Install(0x009340B0, &CPickups::AddPickupGlow);
    Core::Hook::Install(0x00934280, &CPickups::RenderPickupGlows);
    Core::Hook::Install(0x00934440, &CPickups::FindPositionForNewPickup);
    Core::Hook::Install(0x009348C0, &CPickups::SnapObjectToGround);
    Core::Hook::Install(0x00934A20, &CPickups::GetNewUniquePickupIndex);
    Core::Hook::Install(0x00934A60, &CPickups::RepairPlayerVehicle);
    Core::Hook::Install(0x00934B40, &CPickups::FindNearestPigeonPos);
    Core::Hook::Install(0x00934C60, &CPickups::CalcPickupScale);
    Core::Hook::Install(0x00934D10, &Hook_PickupCopyFrom);
    Core::Hook::Install(0x00934E30, &CPickups::Load);
    Core::Hook::Install(0x00934F70, &CPickups::Reset);
    Core::Hook::Install(0x009350C0, &Hook_PickupRemove);
    Core::Hook::Install(0x00935160, &Hook_GetWorldCenter);
    Core::Hook::Install(0x009352E0, &CPickups::RemoveMoneyAndWeaponDropsInArea);
    Core::Hook::Install(0x00935370, &CPickupsAux::FindPickupPosNearEntity);
    Core::Hook::Install(0x009353B0, &CPickups::GiveSpecialPickup);
    Core::Hook::Install(0x009355C0, &CPickups::RemoveTemporaryPickups);
    Core::Hook::Install(0x009355F0, &CPickups::RemovePickupsOfType);
    Core::Hook::Install(0x00935630, &CPickups::Save);
    Core::Hook::Install(0x009357E0, &CPickups::Init);
    Core::Hook::Install(0x00935800, &CPickups::RemoveAllPickups);
    Core::Hook::Install(0x00935820, &CPickups::RemovePickup);
    Core::Hook::Install(0x00935870, &Hook_GiveUsRewardTimeToLive);
}
