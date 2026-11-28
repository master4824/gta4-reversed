#include "Game/Object.h"

#include "Core/Hook.h"

#include <cmath>
#include <cstring>

namespace {

struct DoorHashNode {
    uint32_t key;
    float ratio;
    uint8_t locked;
    uint8_t pad09[3];
    uint32_t modelHash;
    DoorHashNode* next;
};
static_assert(sizeof(DoorHashNode) == 0x14, "DoorHashNode size mismatch");

struct DoorHashMap {
    DoorHashNode** buckets;
    uint16_t capacity;
    uint16_t count;
    uint8_t pad08[3];
    uint8_t canGrow;
};
static_assert(sizeof(DoorHashMap) == 0x0C, "DoorHashMap size mismatch");

struct ObjectPool {
    uint8_t* data;
    int8_t* flags;
    int32_t size;
    int32_t itemSize;
};

template <typename T>
T& Ref(uintptr_t addr) {
    return *reinterpret_cast<T*>(Core::Rebase(addr));
}

template <typename Ret, typename... Args>
Ret CallVTable(void* obj, size_t slotIndex, Args... args) {
    auto** vtable = *reinterpret_cast<void***>(obj);
    using Fn = Ret(__thiscall*)(void*, Args...);
    return reinterpret_cast<Fn>(vtable[slotIndex])(obj, args...);
}

const float* GetEntityPosPtr(const uint8_t* ent) {
    const auto* mat = *reinterpret_cast<const float* const*>(ent + 0x20);
    if (mat != nullptr) {
        return mat + 12;
    }
    return reinterpret_cast<const float*>(ent + 0x10);
}

float WrapAnglePi(float angle) {
    if (angle > 3.1415927f) {
        return angle - 6.2831855f;
    }
    if (angle < -3.1415927f) {
        return angle + 6.2831855f;
    }
    return angle;
}

} // namespace

void __fastcall CObject::Init(CObject* self, void* /*edx*/) {
    auto* p = reinterpret_cast<uint8_t*>(self);
    auto& flags2 = *reinterpret_cast<uint32_t*>(p + 0x28);
    flags2 = (flags2 & 0xFFFFFD3Fu) | 0x110u;

    auto* mat = *reinterpret_cast<float**>(p + 0x20);
    mat[0] = 1.0f;
    mat[1] = 0.0f;
    mat[2] = 0.0f;
    mat[4] = 0.0f;
    mat[5] = 1.0f;
    mat[6] = 0.0f;
    mat[8] = 0.0f;
    mat[9] = 0.0f;
    mat[10] = 1.0f;
    mat[12] = 0.0f;
    mat[13] = 0.0f;
    mat[14] = 0.0f;

    CallVTable<void>(p + 0x264, 2, p);

    auto& flags214 = *reinterpret_cast<uint32_t*>(p + 0x214);
    flags214 = (flags214 & 0xFFFFFF91u) | 0x11u;
    p[0x22A] = 1;
    *reinterpret_cast<uint32_t*>(p + 0x210) = 0x2000u;
    *reinterpret_cast<uint64_t*>(p + 0x218) = 0ULL;

    CallVTable<void>(p, 60, 1000.0f);

    *reinterpret_cast<uint32_t*>(p + 0x240) = 0;
    *reinterpret_cast<uint32_t*>(p + 0x244) = 0;
    *reinterpret_cast<uint32_t*>(p + 0x248) = 0;
    p[0x22B] = 0;
    *reinterpret_cast<uint32_t*>(p + 0x224) = 0;
    *reinterpret_cast<uint32_t*>(p + 0x27C) = 0;
    *reinterpret_cast<uint32_t*>(p + 0x280) = 0;
    *reinterpret_cast<uint32_t*>(p + 0x284) = 0;
    *reinterpret_cast<float*>(p + 0x250) = 1.0f;
    *reinterpret_cast<uint16_t*>(p + 0x220) = 0xFFFFu;
    *reinterpret_cast<uint16_t*>(p + 0x228) = 0xFFFFu;
    *reinterpret_cast<uint32_t*>(p + 0x254) = 0;
    *reinterpret_cast<uint32_t*>(p + 0x258) = 0;
    *reinterpret_cast<uint32_t*>(p + 0x25C) = 0;
    *reinterpret_cast<uint32_t*>(p + 0x260) = 0;
    *reinterpret_cast<uint32_t*>(p + 0x288) = 0;
    *reinterpret_cast<uint32_t*>(p + 0x28C) = 0;
}

uint32_t __fastcall CObject::SetObjFlagBit7(CObject* self, void* /*edx*/, uint8_t enable) {
    auto& flags = *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(self) + 0x210);
    const uint32_t diff = (flags ^ (static_cast<uint32_t>(enable) << 7)) & 0x80u;
    flags ^= diff;
    return diff;
}

uint8_t __fastcall CObject::GetObjFlagBit7(CObject* self, void* /*edx*/) {
    return static_cast<uint8_t>(reinterpret_cast<const uint8_t*>(self)[0x210] >> 7);
}

void __fastcall CObject::MarkAsTempObject(CObject* self, void* /*edx*/) {
    auto* p = reinterpret_cast<uint8_t*>(self);
    p[0x22A] = 3;
    *reinterpret_cast<uint32_t*>(p + 0x224) = 0;
}

uint8_t __fastcall CObject::SaveObjectState(CObject* self, void* /*edx*/) {
    int size = 44;
    uint8_t buf[44]{};
    CObjectAux::SaveObjectStateStruct(buf, nullptr, self);
    Core::Hook::Call<void>(0x0082DEA0, &size, 4);
    Core::Hook::Call<void>(0x0082DEA0, buf, 44);
    return 1;
}

uint8_t __fastcall CObject::LoadObjectState(CObject* self, void* /*edx*/) {
    int size = 0;
    uint8_t buf[44]{};
    Core::Hook::Call<void>(0x0082DEB0, &size, 4);
    Core::Hook::Call<void>(0x0082DEB0, buf, 44);
    if (Ref<uint8_t>(0x011DC169) == 0) {
        CObjectAux::LoadObjectStateStruct(buf, nullptr, self);
    }
    return 1;
}

bool __fastcall CObject::IsDoorBlockingDirection(CObject* self, void* /*edx*/, const float* pos, const float* dir) {
    auto* p = reinterpret_cast<uint8_t*>(self);
    const uint8_t doorType = p[0x22B];
    if (doorType != 1u && doorType != 4u) {
        return false;
    }
    if ((p[0x24] & 0x1Cu) != 0u) {
        return false;
    }

    auto* physInst = *reinterpret_cast<uint8_t**>(p + 0x38);
    if (physInst == nullptr || *reinterpret_cast<uint16_t*>(physInst + 8) == 0xFFFFu) {
        return false;
    }

    auto* joint = CallVTable<uint8_t*>(p, 41);
    float refMat[16]{};
    Core::Hook::CallMethod<void>(0x005BE050, refMat, joint + 0x2D0);

    const float refHeading = static_cast<float>(std::atan2(-static_cast<double>(refMat[4]), static_cast<double>(refMat[5])));
    const auto* mat = *reinterpret_cast<const float* const*>(p + 0x20);
    const float curHeading = (mat != nullptr)
        ? static_cast<float>(std::atan2(-static_cast<double>(mat[4]), static_cast<double>(mat[5])))
        : *reinterpret_cast<const float*>(p + 0x1C);

    const float delta = WrapAnglePi(curHeading - refHeading);
    const float ratio = delta / *reinterpret_cast<const float*>(joint + 0x2E8);

    const float* entPos = GetEntityPosPtr(p);
    const float sidePos =
        mat[6] * (entPos[2] - pos[2]) +
        mat[5] * (entPos[1] - pos[1]) +
        mat[4] * (entPos[0] - pos[0]);
    const float sideDir =
        mat[6] * dir[2] +
        mat[5] * dir[1] +
        mat[4] * dir[0];

    const float* minBounds = CallVTable<const float*>(p, 24);
    const float signedRatio = (minBounds[0] < -0.25f) ? (ratio * -1.0f) : ratio;

    if (sidePos > 0.0f && sideDir > 0.0f && signedRatio > 0.89999998f) {
        return true;
    }
    return (sidePos < 0.0f && sideDir < 0.0f && signedRatio < -0.89999998f);
}

int __fastcall CObject::ApplyDoorPushFromEntity(CObject* self, void* /*edx*/, void* entity) {
    auto* p = reinterpret_cast<uint8_t*>(self);
    auto* other = static_cast<const uint8_t*>(entity);
    const uint32_t entType = (*reinterpret_cast<const uint32_t*>(other + 0x28) >> 6) & 0xFu;

    if (entType == 3u && other[0x219] != 0) {
        const auto* mat = *reinterpret_cast<const float* const*>(p + 0x20);
        const float* myPos = GetEntityPosPtr(p);
        const float* otherPos = GetEntityPosPtr(other);
        const float dot =
            mat[6] * (otherPos[2] - myPos[2]) +
            mat[5] * (otherPos[1] - myPos[1]) +
            mat[4] * (otherPos[0] - myPos[0]);

        int8_t pushVal = static_cast<int8_t>(p[0x249]);
        if (dot > 0.0f) {
            if (pushVal < 16) {
                pushVal = 16;
            }
        } else {
            if (pushVal > -16) {
                pushVal = -16;
            }
        }
        p[0x249] = static_cast<uint8_t>(pushVal);
        return static_cast<int>(pushVal);
    }

    if (entType == 2u || entType == 4u) {
        const int8_t pushVal = static_cast<int8_t>(p[0x249]);
        if (pushVal != 0) {
            const auto* mat = *reinterpret_cast<const float* const*>(p + 0x20);
            const float* myPos = GetEntityPosPtr(p);
            const float* otherPos = GetEntityPosPtr(other);
            const float dot =
                mat[5] * (otherPos[1] - myPos[1]) +
                mat[6] * (otherPos[2] - myPos[2]) +
                mat[4] * (otherPos[0] - myPos[0]);
            if (dot > 0.0f) {
                if (pushVal < 0) {
                    p[0x249] = static_cast<uint8_t>(-127);
                }
            } else if (pushVal > 0) {
                p[0x249] = 127u;
            }
        }
    }

    return static_cast<int>(entType);
}

int __fastcall CObject::GetEffect17Index(CObject* self, void* /*edx*/, void* effectPtr) {
    const int16_t modelIndex = *reinterpret_cast<const int16_t*>(reinterpret_cast<const uint8_t*>(self) + 0x2E);
    auto** modelInfos = reinterpret_cast<void**>(Core::Rebase(0x015F73B0));
    void* mi = modelInfos[modelIndex];

    int count17 = 0;
    const int total = Core::Hook::CallMethod<int>(0x0098EA60, mi);
    for (int i = 0; i < total; ++i) {
        void* eff = Core::Hook::CallMethod<void*>(0x0098EAA0, mi, i);
        if (eff == effectPtr) {
            return (count17 <= 31) ? count17 : -1;
        }
        if (CallVTable<uint8_t>(eff, 1) == 17u) {
            ++count17;
        }
    }
    return -1;
}

int __fastcall CObject::AdjustEffect17RefCount(CObject* self, void* /*edx*/, void* effectPtr, uint8_t increment) {
    const int idx = GetEffect17Index(self, nullptr, effectPtr);
    if (idx != -1) {
        auto* p = reinterpret_cast<uint8_t*>(self);
        if (increment != 0) {
            ++p[0x218 + idx];
        } else {
            --p[0x218 + idx];
        }
    }
    return idx;
}

int __fastcall CObject::GetEffect17RefCount(CObject* self, void* /*edx*/, void* effectPtr) {
    const int idx = GetEffect17Index(self, nullptr, effectPtr);
    if (idx == -1) {
        return 0;
    }
    return reinterpret_cast<const uint8_t*>(self)[0x218 + idx];
}

void* __fastcall CObject::GetFragInst(CObject* self, void* /*edx*/) {
    auto* p = reinterpret_cast<uint8_t*>(self);
    if ((*reinterpret_cast<const uint32_t*>(p + 0x24) & 0x04000000u) != 0u) {
        return *reinterpret_cast<void**>(p + 0x38);
    }
    return nullptr;
}

int __cdecl CObject::DestroyObject(CObject* obj) {
    auto* p = reinterpret_cast<uint8_t*>(obj);
    auto* netObj = *reinterpret_cast<uint8_t**>(p + 0x6C);
    if (netObj != nullptr) {
        bool isClone = false;
        if (netObj[0x0E] != 0) {
            isClone = true;
            Core::Hook::CallMethod<void>(0x0049F4D0, netObj, 0);
        }
        const int res = Core::Hook::CallMethod<int>(
            0x00475AA0,
            reinterpret_cast<void*>(Core::Rebase(0x018EDB70)),
            *reinterpret_cast<void**>(p + 0x6C),
            0,
            0);
        if (isClone && p[0x22A] != 1u) {
            return res;
        }
    }

    void* physInst = *reinterpret_cast<void**>(p + 0x38);
    if (physInst != nullptr && CallVTable<int>(physInst, 1) == 18) {
        return CallVTable<int>(*reinterpret_cast<void**>(p + 0x38), 41);
    }

    Core::Hook::Call<void>(0x008173C0, p, 0);
    return CallVTable<int>(p, 0, 1);
}

uint8_t __fastcall CObject::CanBeDeleted(CObject* self, void* /*edx*/) {
    auto* p = reinterpret_cast<uint8_t*>(self);
    auto* netObj = *reinterpret_cast<uint8_t**>(p + 0x6C);
    if (netObj != nullptr) {
        if (netObj[0x0E] != 0 || CallVTable<uint8_t>(netObj, 24) == 0) {
            return 0;
        }
    }

    switch (p[0x22A]) {
    case 2:
    case 5:
    case 6:
    case 7:
        return 0;
    default:
        return 1;
    }
}

int __fastcall CObject::PreRenderAddToDrawList(CObject* self, void* /*edx*/, int a2, int a3, int a4, int /*a5*/) {
    auto* p = reinterpret_cast<uint8_t*>(self);
    if ((*reinterpret_cast<const uint32_t*>(p + 0x210) & 0x00100000u) != 0u) {
        return 0;
    }

    auto* attachedTo = *reinterpret_cast<const uint8_t* const*>(p + 0x1BC);
    if (attachedTo != nullptr && (*reinterpret_cast<const uint32_t*>(attachedTo + 0x28) & 0x00800000u) != 0u) {
        return 0;
    }

    bool hasSlot1AC = false;
    const auto* slots = reinterpret_cast<const uint32_t*>(p + 0x1AC);
    for (int i = 0; i < 4; ++i) {
        if (slots[i] != 0u) {
            hasSlot1AC = true;
            break;
        }
    }

    if (hasSlot1AC && (*reinterpret_cast<const uint32_t*>(p + 0x24) & 0x04000000u) == 0u) {
        void* dc = Core::Hook::Call<void*>(0x007BDD80, 12, 0);
        void* cmd = (dc != nullptr)
            ? Core::Hook::CallMethod<void*>(0x008DF540, dc, static_cast<int>(*reinterpret_cast<const int16_t*>(p + 0x2E)))
            : nullptr;
        Core::Hook::CallMethod<void>(0x00404E90, cmd);
    }

    bool swappedDrawable = false;
    uint32_t savedDrawable4 = 0;
    if ((*reinterpret_cast<const uint32_t*>(p + 0x210) & 0x800u) != 0u || *reinterpret_cast<void**>(p + 0x280) != nullptr) {
        auto* parentObj = *reinterpret_cast<uint8_t**>(p + 0x280);
        if (parentObj == nullptr) {
            *reinterpret_cast<uint32_t*>(p + 0x24) |= 0x400u;
            return 0;
        }

        const int16_t modelIndex = *reinterpret_cast<const int16_t*>(p + 0x2E);
        auto** modelInfos = reinterpret_cast<void**>(Core::Rebase(0x015F73B0));
        if (CallVTable<uint8_t>(modelInfos[modelIndex], 3) == 5u) {
            auto* myDraw = *reinterpret_cast<uint32_t**>(p + 0x34);
            swappedDrawable = true;
            savedDrawable4 = (myDraw != nullptr) ? myDraw[1] : 0u;
            auto* parentDraw = *reinterpret_cast<uint32_t**>(parentObj + 0x34);
            const uint32_t parentDraw4 = (parentDraw != nullptr) ? parentDraw[1] : 0u;
            if (myDraw != nullptr) {
                myDraw[1] = parentDraw4;
            }
        }
    }

    uint8_t* drawCmd = nullptr;
    if ((*reinterpret_cast<const uint32_t*>(p + 0x210) & 0x08000000u) != 0u) {
        void* dc = Core::Hook::Call<void*>(0x007BDD80, 256, 0);
        if (dc != nullptr) {
            void* cmd = Core::Hook::CallMethod<void*>(
                0x007BE3A0,
                dc,
                *reinterpret_cast<uint32_t*>(p + 0x240),
                *reinterpret_cast<void**>(p + 0x20),
                *reinterpret_cast<uint32_t*>(p + 0x244),
                *reinterpret_cast<uint32_t*>(p + 0x248),
                a2,
                a4,
                static_cast<uint32_t>(p[0x5B]),
                a3,
                ((*reinterpret_cast<const uint32_t*>(p + 0x28) >> 28) & 1u));
            Core::Hook::CallMethod<void>(0x00404E90, cmd);
        } else {
            Core::Hook::CallMethod<void>(0x00404E90, static_cast<void*>(nullptr));
        }
    } else if ((*reinterpret_cast<const uint32_t*>(p + 0x28) & 0x10000000u) != 0u) {
        void* dc1 = Core::Hook::Call<void*>(0x007BDD80, 12, 0);
        void* cmd1 = (dc1 != nullptr)
            ? Core::Hook::CallMethod<void*>(0x0044CE70, dc1, reinterpret_cast<void*>(Core::Rebase(0x00B41300)))
            : nullptr;
        Core::Hook::CallMethod<void>(0x00404E90, cmd1);

        drawCmd = Core::Hook::CallMethod<uint8_t*>(0x009E15D0, p, a2, a3, a4, -1);

        void* dc2 = Core::Hook::Call<void*>(0x007BDD80, 12, 0);
        void* cmd2 = (dc2 != nullptr)
            ? Core::Hook::CallMethod<void*>(0x0044CE70, dc2, reinterpret_cast<void*>(Core::Rebase(0x00B41330)))
            : nullptr;
        Core::Hook::CallMethod<void>(0x00404E90, cmd2);
    } else {
        drawCmd = Core::Hook::CallMethod<uint8_t*>(0x009E15D0, p, a2, a3, a4, -1);
    }

    if (swappedDrawable) {
        auto* myDraw = *reinterpret_cast<uint32_t**>(p + 0x34);
        if (myDraw != nullptr) {
            myDraw[1] = savedDrawable4;
        }
        if ((p[0x214] & 8u) != 0u &&
            (*reinterpret_cast<const uint32_t*>(p + 0x24) & 0x04000000u) != 0u &&
            drawCmd != nullptr) {
            drawCmd[0x59] |= 2u;
        }
    }

    bool hasSlotEnd = false;
    for (int i = 0; i < 4; ++i) {
        if (slots[i] != 0u) {
            hasSlotEnd = true;
            break;
        }
    }

    if (hasSlotEnd && (*reinterpret_cast<const uint32_t*>(p + 0x24) & 0x04000000u) == 0u) {
        void* dc = Core::Hook::Call<void*>(0x007BDD80, 12, 0);
        void* cmd = (dc != nullptr)
            ? Core::Hook::CallMethod<void*>(0x008DF580, dc, static_cast<int>(*reinterpret_cast<const int16_t*>(p + 0x2E)))
            : nullptr;
        Core::Hook::CallMethod<void>(0x00404E90, cmd);
    }

    return 0;
}

uint8_t __cdecl CObject::RemoveTempObjectsInSphere(const float* center, float radius) {
    auto* pool = Ref<ObjectPool*>(0x01350CE0);
    const int poolSize = pool->size;
    const float radiusSq = radius * radius;
    uint8_t result = 0;

    for (int i = 0; i < poolSize; ++i) {
        if (pool->flags[i] < 0) {
            continue;
        }
        auto* obj = pool->data + i * pool->itemSize;
        if (obj == nullptr) {
            continue;
        }

        auto* netObj = *reinterpret_cast<uint8_t**>(obj + 0x6C);
        if (netObj != nullptr && netObj[0x0E] != 0) {
            result = Core::Hook::CallMethod<uint8_t>(0x0049F4D0, netObj, 0);
            if (result != 0) {
                continue;
            }
        }

        const uint8_t createdBy = obj[0x22A];
        result = createdBy;
        if (createdBy == 3u || createdBy == 4u) {
            const float* pos = GetEntityPosPtr(obj);
            const float dx = center[0] - pos[0];
            const float dy = center[1] - pos[1];
            const float dz = center[2] - pos[2];
            if (dx * dx + dy * dy + dz * dz < radiusSq) {
                result = static_cast<uint8_t>(DestroyObject(reinterpret_cast<CObject*>(obj)));
            }
            pool = Ref<ObjectPool*>(0x01350CE0);
        }
    }

    return result;
}

bool __fastcall CObject::IsValidCoverObject(CObject* self, void* /*edx*/) {
    auto* p = reinterpret_cast<uint8_t*>(self);
    if ((p[0x1E2] & 0xFu) >= 2u) {
        auto* attached = *reinterpret_cast<const uint8_t* const*>(p + 0x1BC);
        if (attached != nullptr && (*reinterpret_cast<const uint32_t*>(attached + 0x28) & 0x3C0u) == 0xC0u) {
            return false;
        }
    }

    if ((*reinterpret_cast<const uint32_t*>(p + 0x24) & 0x04000000u) != 0u && p[0x22A] == 4u) {
        return false;
    }

    const int16_t modelIndex = *reinterpret_cast<const int16_t*>(p + 0x2E);
    auto** modelInfos = reinterpret_cast<uint8_t**>(Core::Rebase(0x015F73B0));
    if ((*reinterpret_cast<const uint32_t*>(modelInfos[modelIndex] + 0x40) & 0x4000u) != 0u) {
        return false;
    }

    const float* minB = CallVTable<const float*>(p, 24);
    const float minX = minB[0];
    const float minY = minB[1];
    const float minZ = minB[2];

    const float* maxB = CallVTable<const float*>(p, 25);
    const float sizeX = maxB[0] - minX;
    const float sizeY = maxB[1] - minY;
    const float sizeZ = maxB[2] - minZ;

    return sizeZ > 0.57999998f && sizeX < 15.0f && sizeY < 15.0f && (sizeX > 0.2f || sizeY > 0.2f);
}

float __fastcall CObject::GetDoorOpenRatio(
    CObject* self,
    void* /*edx*/,
    float minDistSq,
    float minAngle,
    float maxDistSq,
    float maxAngle) {
    auto* p = reinterpret_cast<uint8_t*>(self);
    const uint8_t doorType = p[0x22B];

    if (doorType == 2u || doorType == 5u) {
        const float* curPos = GetEntityPosPtr(p);
        const float dx = *reinterpret_cast<const float*>(p + 0x230) - curPos[0];
        const float dy = *reinterpret_cast<const float*>(p + 0x234) - curPos[1];
        const float dz = *reinterpret_cast<const float*>(p + 0x238) - curPos[2];
        const float distSq = dx * dx + dy * dy + dz * dz;
        if (distSq < minDistSq) {
            return 0.0f;
        }
        const float minD = std::sqrt(minDistSq);
        const float maxD = std::sqrt(maxDistSq);
        const float t = (std::sqrt(distSq) - minD) / (maxD - minD);
        if (t < 0.0f) {
            return 0.0f;
        }
        return (t > 1.0f) ? 1.0f : t;
    }

    if (doorType != 3u && doorType != 6u && doorType != 1u && doorType != 4u) {
        return 1.0f;
    }

    auto* joint = CallVTable<uint8_t*>(p, 41);
    const auto* refQuat = reinterpret_cast<const float*>(joint + 0x2D0);
    float curQuat[4]{};
    Core::Hook::CallMethod<void>(0x00506DB0, curQuat, *reinterpret_cast<void**>(p + 0x20));

    const float dot =
        curQuat[1] * refQuat[1] +
        curQuat[3] * refQuat[3] +
        curQuat[2] * refQuat[2] +
        curQuat[0] * refQuat[0];

    float angle = 0.0f;
    if (dot > -1.0f && dot < 1.0f) {
        angle = static_cast<float>(std::acos(static_cast<double>(std::fabs(dot)))) * 2.0f;
    }

    const float absAngle = std::fabs(angle);
    if (absAngle < minAngle) {
        return 0.0f;
    }

    const float t = (absAngle - minAngle) / (maxAngle - minAngle);
    if (t < 0.0f) {
        return 0.0f;
    }
    return (t > 1.0f) ? 1.0f : t;
}

uint8_t __fastcall CObject::IsDoorClosed(CObject* self, void* /*edx*/, float maxDistSq, float maxAngle) {
    auto* p = reinterpret_cast<uint8_t*>(self);
    const uint8_t doorType = p[0x22B];

    if (doorType == 2u || doorType == 5u) {
        const float* curPos = GetEntityPosPtr(p);
        const float dx = *reinterpret_cast<const float*>(p + 0x230) - curPos[0];
        const float dy = *reinterpret_cast<const float*>(p + 0x234) - curPos[1];
        const float dz = *reinterpret_cast<const float*>(p + 0x238) - curPos[2];
        return (dx * dx + dy * dy + dz * dz < maxDistSq) ? 1u : 0u;
    }

    if (doorType == 3u || doorType == 6u || doorType == 1u || doorType == 4u) {
        auto* joint = CallVTable<uint8_t*>(p, 41);
        const auto* refQuat = reinterpret_cast<const float*>(joint + 0x2D0);
        float curQuat[4]{};
        Core::Hook::CallMethod<void>(0x00506DB0, curQuat, *reinterpret_cast<void**>(p + 0x20));

        const float dot =
            curQuat[1] * refQuat[1] +
            curQuat[2] * refQuat[2] +
            curQuat[3] * refQuat[3] +
            curQuat[0] * refQuat[0];

        float angle = 0.0f;
        if (dot > -1.0f && dot < 1.0f) {
            angle = static_cast<float>(std::acos(static_cast<double>(std::fabs(dot)))) * 2.0f;
        }
        return (std::fabs(angle) < maxAngle) ? 1u : 0u;
    }

    return 0;
}

void __fastcall CObject::SetDoorTargetRatio(CObject* self, void* /*edx*/, float ratio, uint8_t warpImmediate) {
    auto* p = reinterpret_cast<uint8_t*>(self);
    uint8_t doorType = p[0x22B];
    if (doorType == 0u) {
        return;
    }

    if (ratio != 0.0f || warpImmediate != 0) {
        if (doorType < 4u) {
            doorType = static_cast<uint8_t>(doorType + 3u);
            p[0x22B] = doorType;
        }
    } else if (doorType >= 4u) {
        doorType = static_cast<uint8_t>(doorType - 3u);
        p[0x22B] = doorType;
    }

    *reinterpret_cast<float*>(p + 0x244) = *reinterpret_cast<float*>(p + 0x240);
    *reinterpret_cast<float*>(p + 0x240) = ratio;

    if (warpImmediate != 0) {
        Ref<uint8_t>(0x01350CE8) = 1;
        *reinterpret_cast<float*>(p + 0x244) = ratio;
        doorType = p[0x22B];

        if (doorType == 5u) {
            const auto* mat = *reinterpret_cast<const float* const*>(p + 0x20);
            float newPos[4]{
                *reinterpret_cast<const float*>(p + 0x230) + mat[0] * ratio,
                *reinterpret_cast<const float*>(p + 0x234) + mat[1] * ratio,
                *reinterpret_cast<const float*>(p + 0x238) + mat[2] * ratio,
                0.0f
            };
            CallVTable<void>(p, 2, newPos, 0, 0);
            Ref<uint8_t>(0x01350CE8) = 0;
            return;
        }

        if (doorType == 6u) {
            auto* joint = CallVTable<uint8_t*>(p, 41);
            float tmpMat[16]{};
            Core::Hook::CallMethod<void>(0x005BE050, tmpMat, joint + 0x2D0);
            Core::Hook::CallMethod<void>(0x006ABEF0, tmpMat, *reinterpret_cast<const float*>(joint + 0x2E0) * ratio);

            tmpMat[12] = *reinterpret_cast<const float*>(joint + 0x100);
            tmpMat[13] = *reinterpret_cast<const float*>(joint + 0x104);
            tmpMat[14] = *reinterpret_cast<const float*>(joint + 0x108);
            tmpMat[15] = *reinterpret_cast<const float*>(joint + 0x10C);

            Core::Hook::CallMethod<void>(0x00535080, joint, tmpMat);
            Core::Hook::CallMethod<void>(0x0069EA70, joint);
            Core::Hook::CallMethod<void>(0x00441ED0, tmpMat, *reinterpret_cast<uint8_t**>(p + 0x38) + 0x10);
            CallVTable<void>(p, 1, tmpMat, 0, 0);
            Ref<uint8_t>(0x01350CE8) = 0;
            return;
        }

        if (doorType == 4u) {
            auto* joint = CallVTable<uint8_t*>(p, 41);
            float tmpMat[16]{};
            Core::Hook::CallMethod<void>(0x005BE050, tmpMat, joint + 0x2D0);
            const float baseHeading = static_cast<float>(std::atan2(-static_cast<double>(tmpMat[4]), static_cast<double>(tmpMat[5])));
            const float newHeading = baseHeading + *reinterpret_cast<const float*>(joint + 0x2E8) * ratio;
            CallVTable<void>(p, 3, newHeading);
        }
    }

    Ref<uint8_t>(0x01350CE8) = 0;
}

int __fastcall CObject::SetupSwingDoorConstraints(CObject* self, void* /*edx*/) {
    auto* p = reinterpret_cast<uint8_t*>(self);
    auto* physInst = *reinterpret_cast<uint8_t**>(p + 0x38);
    if (*reinterpret_cast<uint16_t*>(physInst + 8) == 0xFFFFu) {
        return reinterpret_cast<int>(physInst);
    }

    void* constraintMgr = *reinterpret_cast<void**>(Ref<uint8_t*>(0x01666884) + 8);
    void* handles[8]{};
    const int numExisting = Core::Hook::CallMethod<int>(0x006B7700, constraintMgr, physInst, handles, 8);
    for (int i = 0; i < numExisting; ++i) {
        if (handles[i] != nullptr) {
            Core::Hook::CallMethod<void>(0x006B66F0, *reinterpret_cast<void**>(Ref<uint8_t*>(0x01666884) + 8), handles[i]);
        }
    }

    auto* joint = CallVTable<uint8_t*>(p, 41);
    float refMat[16]{};
    Core::Hook::CallMethod<void>(0x005BE050, refMat, joint + 0x2D0);

    const float* basePos = GetEntityPosPtr(p);
    float ptTop[3]{ basePos[0], basePos[1], basePos[2] };

    const float minX = CallVTable<const float*>(p, 24)[0];
    const float absMinX = std::fabs(minX);
    const float maxX = CallVTable<const float*>(p, 25)[0];

    float edgeOffset = 0.0f;
    float radiusBase = 0.0f;
    if (maxX > absMinX) {
        edgeOffset = CallVTable<const float*>(p, 25)[0];
        radiusBase = CallVTable<const float*>(p, 25)[0];
    } else {
        edgeOffset = CallVTable<const float*>(p, 24)[0];
        radiusBase = CallVTable<const float*>(p, 24)[0];
    }

    ptTop[0] += refMat[0] * edgeOffset;
    ptTop[1] += refMat[1] * edgeOffset;
    ptTop[2] += refMat[2] * edgeOffset;

    const float maxDist = std::sqrt(radiusBase * radiusBase * 1.687131f);
    float ptBot[3]{ ptTop[0], ptTop[1], ptTop[2] };

    const float upX = Ref<float>(0x0108A330);
    const float upY = Ref<float>(0x0108A334);
    const float upZ = Ref<float>(0x0108A338);

    const float maxZ = CallVTable<const float*>(p, 25)[2];
    ptTop[0] += upX * maxZ;
    ptTop[1] += upY * maxZ;
    ptTop[2] += upZ * maxZ;

    const float minZ = CallVTable<const float*>(p, 24)[2];
    ptBot[0] += upX * minZ;
    ptBot[1] += upY * minZ;
    ptBot[2] += upZ * minZ;

    Core::Hook::CallMethod<void>(0x006B6800, *reinterpret_cast<void**>(Ref<uint8_t*>(0x01666884) + 8), ptTop, *reinterpret_cast<void**>(p + 0x38), 0, maxDist, 0, 0);
    Core::Hook::CallMethod<void>(0x006B6800, *reinterpret_cast<void**>(Ref<uint8_t*>(0x01666884) + 8), ptBot, *reinterpret_cast<void**>(p + 0x38), 0, maxDist, 0, 0);

    const float* hingePos = GetEntityPosPtr(p);
    ptTop[0] = hingePos[0];
    ptTop[1] = hingePos[1];
    ptTop[2] = hingePos[2];
    ptBot[0] = hingePos[0];
    ptBot[1] = hingePos[1];
    ptBot[2] = hingePos[2];

    const float maxZ2 = CallVTable<const float*>(p, 25)[2];
    ptTop[0] += upX * maxZ2;
    ptTop[1] += upY * maxZ2;
    ptTop[2] += upZ * maxZ2;

    const float minZ2 = CallVTable<const float*>(p, 24)[2];
    ptBot[0] += upX * minZ2;
    ptBot[1] += upY * minZ2;
    ptBot[2] += upZ * minZ2;

    Core::Hook::CallMethod<void>(0x006B6800, *reinterpret_cast<void**>(Ref<uint8_t*>(0x01666884) + 8), ptTop, *reinterpret_cast<void**>(p + 0x38), 0, 0.0f, 1, 0);
    Core::Hook::CallMethod<void>(0x006B6800, *reinterpret_cast<void**>(Ref<uint8_t*>(0x01666884) + 8), ptBot, *reinterpret_cast<void**>(p + 0x38), 0, 0.0f, 1, 0);

    return Core::Hook::CallMethod<int>(0x00686AD0, *reinterpret_cast<void**>(p + 0x38), 0x2000, 1);
}

void* __fastcall CObject::CreateNetworkObject(CObject* self, void* /*edx*/, int a2, uint8_t a3, int a4, int a5, int a6) {
    auto* p = reinterpret_cast<uint8_t*>(self);
    void* mgr = Core::Hook::CallMethod<void*>(0x0047E4A0, Ref<void*>(0x018A83B8));
    void* netObj = (mgr != nullptr)
        ? Core::Hook::CallMethod<void*>(0x004E4540, mgr, p, 4, a2, static_cast<int>(a3), a4, a5)
        : nullptr;
    *reinterpret_cast<void**>(p + 0x6C) = netObj;
    Core::Hook::CallMethod<void>(0x0049F330, netObj, a6);
    return *reinterpret_cast<void**>(p + 0x6C);
}

void* __cdecl CObject::CreateObjectPool() {
    void* mem = Core::Hook::Call<void*>(0x004011D0, 0x1C);
    if (mem != nullptr) {
        Ref<void*>(0x01350CE0) = Core::Hook::CallMethod<void*>(0x00C72F10, mem, 0x514, "Object", 0x320);
    } else {
        Ref<void*>(0x01350CE0) = nullptr;
    }
    return Ref<void*>(0x01350CE0);
}

void __fastcall CObject::ProcessDoorControl(CObject* self, void* /*edx*/) {
    auto* p = reinterpret_cast<uint8_t*>(self);
    if (p[0x22B] == 0u) {
        return;
    }

    Core::Hook::CallMethod<void>(0x008E2940, p);

    int8_t pushVal = static_cast<int8_t>(p[0x249]);
    if (pushVal > 0) {
        p[0x249] = static_cast<uint8_t>(pushVal - 1);
    } else if (pushVal < 0) {
        p[0x249] = static_cast<uint8_t>(pushVal + 1);
    }

    auto& timerMs = *reinterpret_cast<int16_t*>(p + 0x24A);
    const uint16_t deltaMs = static_cast<uint16_t>(static_cast<int>(Ref<float>(0x011DDE7C) * 1000.0f));
    if (static_cast<int>(timerMs) <= static_cast<int>(deltaMs)) {
        timerMs = 0;
    } else {
        timerMs = static_cast<int16_t>(static_cast<uint16_t>(timerMs) - deltaMs);
    }
}

uint8_t __cdecl CObject::Save() {
    auto* pool = Ref<ObjectPool*>(0x01350CE0);
    const int poolSize = pool->size;
    int scriptObjCount = 0;

    for (int i = 0; i < poolSize; ++i) {
        if (pool->flags[i] < 0) {
            continue;
        }
        auto* obj = pool->data + i * pool->itemSize;
        if (obj != nullptr && obj[0x22A] == 2u) {
            if (Core::Hook::CallMethod<uint8_t>(0x00928090, Ref<void*>(0x01544AD0), obj) != 0) {
                ++scriptObjCount;
            }
            pool = Ref<ObjectPool*>(0x01350CE0);
        }
    }

    if (scriptObjCount > 10) {
        return 0;
    }

    Core::Hook::Call<void>(0x0082DEA0, &scriptObjCount, 4);

    int written = 0;
    auto** modelInfos = reinterpret_cast<uint8_t**>(Core::Rebase(0x015F73B0));
    pool = Ref<ObjectPool*>(0x01350CE0);

    for (int i = 0; i < poolSize; ++i) {
        if (pool->flags[i] < 0) {
            continue;
        }
        auto* obj = pool->data + i * pool->itemSize;
        if (obj == nullptr || obj[0x22A] != 2u) {
            continue;
        }

        if (Core::Hook::CallMethod<uint8_t>(0x00928090, Ref<void*>(0x01544AD0), obj) != 0) {
            int handle = Core::Hook::CallMethod<int>(0x004810A0, Ref<void*>(0x01350CE0), obj);
            const int16_t modelIndex = *reinterpret_cast<const int16_t*>(obj + 0x2E);
            uint8_t* mi = modelInfos[modelIndex];
            if (mi == nullptr) {
                return 0;
            }

            uint32_t modelHash = *reinterpret_cast<uint32_t*>(mi + 0x3C);
            const float* posPtr = GetEntityPosPtr(obj);
            float pos[4]{ posPtr[0], posPtr[1], posPtr[2], posPtr[3] };

            Core::Hook::Call<void>(0x0082DEA0, &handle, 4);
            Core::Hook::Call<void>(0x0082DEA0, &modelHash, 4);
            Core::Hook::Call<void>(0x0082DEA0, pos, 16);
            SaveObjectState(reinterpret_cast<CObject*>(obj), nullptr);
            ++written;
        }
        pool = Ref<ObjectPool*>(0x01350CE0);
    }

    if (written != scriptObjCount) {
        return 0;
    }

    int padHandle = 0;
    int padHash = -1;
    float padPos[4]{ 0.0f, 0.0f, 0.0f, 0.0f };
    int padStateSize = 0;
    uint8_t padState[44]{};

    for (int i = written; i < 10; ++i) {
        Core::Hook::Call<void>(0x0082DEA0, &padHandle, 4);
        Core::Hook::Call<void>(0x0082DEA0, &padHash, 4);
        Core::Hook::Call<void>(0x0082DEA0, padPos, 16);
        Core::Hook::Call<void>(0x0082DEA0, &padStateSize, 4);
        Core::Hook::Call<void>(0x0082DEA0, padState, 44);
    }

    CObjectAux::SaveDoorStateTable(reinterpret_cast<void*>(Core::Rebase(0x01350CEC)), nullptr);
    return 1;
}

void __fastcall CObject::InitDoorJoint(CObject* self, void* /*edx*/) {
    auto* p = reinterpret_cast<uint8_t*>(self);
    void* joint = *reinterpret_cast<void**>(p + 0x260);
    if (joint == nullptr) {
        return;
    }

    const uint8_t audioSlot = p[0x248];
    if (audioSlot == 0u) {
        const uint8_t newSlot = CObjectAux::AllocDoorAudioSlot();
        p[0x248] = newSlot;
        if (newSlot != 0u) {
            auto* audioArr = Ref<uint8_t*>(0x00F22A5C);
            *reinterpret_cast<void**>(audioArr + 32 * newSlot - 8) = nullptr;
        }
    } else {
        auto* audioArr = Ref<uint8_t*>(0x00F22A5C);
        auto* snd = *reinterpret_cast<uint8_t**>(audioArr + 32 * audioSlot - 8);
        if (snd != nullptr) {
            Core::Hook::Call<void>(0x007A9C90, *reinterpret_cast<uint32_t*>(snd + 0xA4));
            Core::Hook::CallMethod<void>(0x00CE1830, *reinterpret_cast<void**>(Ref<uint8_t*>(0x00F22A5C) + 32 * p[0x248] - 8), 0);
        }
    }

    const float* posPtr = GetEntityPosPtr(p);
    *reinterpret_cast<float*>(p + 0x230) = posPtr[0];
    *reinterpret_cast<float*>(p + 0x234) = posPtr[1];
    *reinterpret_cast<float*>(p + 0x238) = posPtr[2];
    *reinterpret_cast<float*>(p + 0x23C) = posPtr[3];

    const float maxZ = CallVTable<const float*>(p, 25)[2];
    const float minZ = CallVTable<const float*>(p, 24)[2];

    if (maxZ > minZ * -2.0f) {
        float axisZ[3]{ 0.0f, 0.0f, 1.0f };
        p[0x22B] = 2;
        Core::Hook::CallMethod<void>(0x006AC410, joint, 0, axisZ);
        Core::Hook::CallMethod<void>(0x006AC3E0, joint, 1, *reinterpret_cast<void**>(p + 0x20));

        const float absMinX = std::fabs(CallVTable<const float*>(p, 24)[0]);
        const float absMaxX = std::fabs(CallVTable<const float*>(p, 25)[0]);
        const auto* mat = *reinterpret_cast<const float* const*>(p + 0x20);

        float boxMin[4]{};
        float boxMax[4]{};
        if (absMinX > absMaxX) {
            const float* curPos = GetEntityPosPtr(p);
            boxMin[0] = curPos[0];
            boxMin[1] = curPos[1];
            boxMin[2] = curPos[2];
            boxMin[3] = curPos[3];

            const float minX = CallVTable<const float*>(p, 24)[0];
            const float* curPos2 = GetEntityPosPtr(p);
            boxMax[0] = curPos2[0] - mat[0] * minX;
            boxMax[1] = curPos2[1] - mat[1] * minX;
            boxMax[2] = curPos2[2] - mat[2] * minX;
            boxMax[3] = 0.0f;
        } else {
            const float maxX = CallVTable<const float*>(p, 25)[0];
            const float* curPos = GetEntityPosPtr(p);
            boxMin[0] = curPos[0] - mat[0] * maxX;
            boxMin[1] = curPos[1] - mat[1] * maxX;
            boxMin[2] = curPos[2] - mat[2] * maxX;
            boxMin[3] = 0.0f;

            boxMax[0] = curPos[0];
            boxMax[1] = curPos[1];
            boxMax[2] = curPos[2];
            boxMax[3] = curPos[3];
        }

        for (int axis = 0; axis < 3; ++axis) {
            if (boxMin[axis] > boxMax[axis]) {
                const float tmp = boxMin[axis];
                boxMin[axis] = boxMax[axis];
                boxMax[axis] = tmp;
            }
            boxMax[axis] += 0.001f;
        }
        Core::Hook::CallMethod<void>(0x006AC510, *reinterpret_cast<void**>(p + 0x260), boxMin, boxMax);
    } else if (CallVTable<const float*>(p, 25)[0] <= 1.0f || CallVTable<const float*>(p, 24)[0] >= -1.0f) {
        p[0x22B] = 1;
        float vec[3]{ 0.0f, 0.0f, 1.0f };
        Core::Hook::CallMethod<void>(0x006AC410, joint, 1, vec);
        vec[0] = 1.0f;
        vec[1] = 0.0f;
        vec[2] = 0.0f;
        Core::Hook::CallMethod<void>(0x006AC310, *reinterpret_cast<void**>(p + 0x260), 0, vec);
        Core::Hook::CallMethod<void>(0x006AC620, *reinterpret_cast<void**>(p + 0x260), 1.4137167f, *reinterpret_cast<void**>(p + 0x20));
        Core::Hook::CallMethod<void>(0x006AC720, *reinterpret_cast<void**>(p + 0x260), 0.001f);
        Core::Hook::CallMethod<void>(0x006AC3E0, *reinterpret_cast<void**>(p + 0x260), 3, reinterpret_cast<void*>(Core::Rebase(0x0108A320)));
        Core::Hook::CallMethod<void>(0x006ACBF0, *reinterpret_cast<void**>(p + 0x260));
        Core::Hook::CallMethod<void>(0x006AC410, *reinterpret_cast<void**>(p + 0x260), 3, reinterpret_cast<void*>(Core::Rebase(0x0108A320)));
        Core::Hook::CallMethod<void>(0x006ACC00, *reinterpret_cast<void**>(p + 0x260));
        SetupSwingDoorConstraints(self, nullptr);

        const uint8_t slot = p[0x248];
        if (slot != 0u) {
            const uint32_t offset = 32u * (static_cast<uint32_t>(slot) - 1u);
            auto* audioArr = Ref<uint8_t*>(0x00F22A5C);
            audioArr[offset + 0x1C] = 0;
            audioArr[offset + 0x1D] = 1;

            uint32_t& guard = Ref<uint32_t>(0x01350D38);
            if ((guard & 1u) == 0u) {
                guard |= 1u;
                Core::Hook::CallMethod<void>(0x00435E10, reinterpret_cast<void*>(Core::Rebase(0x01350D34)), "SHOP_PASS_BRUSH");
            }
            *reinterpret_cast<uint32_t*>(Ref<uint8_t*>(0x00F22A5C) + offset + 8) = Ref<uint32_t>(0x01350D34);

            if ((guard & 2u) == 0u) {
                guard |= 2u;
                Core::Hook::CallMethod<void>(0x00435E10, reinterpret_cast<void*>(Core::Rebase(0x01350D30)), "SHOP_LIMIT");
            }
            *reinterpret_cast<uint32_t*>(Ref<uint8_t*>(0x00F22A5C) + offset + 0) = Ref<uint32_t>(0x01350D30);
            *reinterpret_cast<uint32_t*>(Ref<uint8_t*>(0x00F22A5C) + offset + 12) = Ref<uint32_t>(0x017192D0);

            if ((guard & 4u) == 0u) {
                guard |= 4u;
                Core::Hook::CallMethod<void>(0x00435E10, reinterpret_cast<void*>(Core::Rebase(0x01350D2C)), "SHOP_DOOR_OPEN");
            }
            *reinterpret_cast<uint32_t*>(Ref<uint8_t*>(0x00F22A5C) + offset + 4) = Ref<uint32_t>(0x01350D2C);
            *reinterpret_cast<float*>(Ref<uint8_t*>(0x00F22A5C) + offset + 20) = Ref<float>(0x00D5A178);

            auto* matInfo = Core::Hook::CallMethod<uint8_t*>(
                0x00AD5160,
                reinterpret_cast<void*>(Core::Rebase(0x01674D30)),
                *reinterpret_cast<void**>(p + 0x38),
                0);
            if (matInfo == nullptr) {
                auto* physInst = *reinterpret_cast<uint8_t**>(p + 0x38);
                auto* archetype = *reinterpret_cast<uint8_t**>(physInst + 4);
                void* bound = *reinterpret_cast<void**>(archetype + 0x0C);
                const uint32_t matId = static_cast<uint32_t>(CallVTable<uint8_t>(bound, 23, 0));
                if (matId < static_cast<uint32_t>(Ref<uint16_t>(0x01685CE8))) {
                    auto** matTable = Ref<uint8_t**>(0x01685CE4);
                    matInfo = matTable[matId];
                }
            }

            if (matInfo != nullptr) {
                auto* doorSnd = Core::Hook::CallMethod<uint8_t*>(
                    0x00CDB630,
                    reinterpret_cast<void*>(Core::Rebase(0x01716CA0)),
                    *reinterpret_cast<uint32_t*>(matInfo + 0x64));
                if (doorSnd != nullptr) {
                    *reinterpret_cast<uint32_t*>(Ref<uint8_t*>(0x00F22A5C) + offset + 8) = *reinterpret_cast<uint32_t*>(doorSnd + 0x0A);
                    *reinterpret_cast<uint32_t*>(Ref<uint8_t*>(0x00F22A5C) + offset + 0) = *reinterpret_cast<uint32_t*>(doorSnd + 0x0E);
                    *reinterpret_cast<uint32_t*>(Ref<uint8_t*>(0x00F22A5C) + offset + 12) = *reinterpret_cast<uint32_t*>(doorSnd + 0x16);
                    *reinterpret_cast<uint32_t*>(Ref<uint8_t*>(0x00F22A5C) + offset + 4) = *reinterpret_cast<uint32_t*>(doorSnd + 0x12);
                    *reinterpret_cast<float*>(Ref<uint8_t*>(0x00F22A5C) + offset + 20) = *reinterpret_cast<float*>(doorSnd + 0x1A);
                }
            }
        }
    } else {
        p[0x22B] = 3;
        float tmpMat[16]{};
        Core::Hook::CallMethod<void>(0x00441ED0, tmpMat, *reinterpret_cast<void**>(p + 0x20));
        Core::Hook::CallMethod<void>(0x006ABEF0, tmpMat, 0.76969022f);
        Core::Hook::CallMethod<void>(0x006AC4E0, *reinterpret_cast<void**>(p + 0x260), 1, tmpMat);

        float axisX[3]{ 1.0f, 0.0f, 0.0f };
        Core::Hook::CallMethod<void>(0x006AC310, *reinterpret_cast<void**>(p + 0x260), 0, axisX);
        Core::Hook::CallMethod<void>(0x006AC620, *reinterpret_cast<void**>(p + 0x260), 0.76969022f, tmpMat);
        Core::Hook::CallMethod<void>(0x006AC720, *reinterpret_cast<void**>(p + 0x260), 0.050000001f);

        const float ratio = Ref<float>(0x00F22B0C);
        float cgOffset[3]{
            0.0f,
            -(CallVTable<const float*>(p, 25)[2] * ratio),
            (1.0f - ratio) * CallVTable<const float*>(p, 25)[2]
        };
        auto* physInst = *reinterpret_cast<uint8_t**>(p + 0x38);
        auto* archetype = *reinterpret_cast<uint8_t**>(physInst + 4);
        Core::Hook::CallMethod<void>(0x00684FC0, *reinterpret_cast<void**>(archetype + 0x0C), cgOffset);
    }

    auto* jointBytes = *reinterpret_cast<uint8_t**>(p + 0x260);
    auto* collider = *reinterpret_cast<uint8_t**>(jointBytes + 0x18);
    if (collider != nullptr) {
        *reinterpret_cast<float*>(collider + 8) = 0.001f;
        *reinterpret_cast<float*>(*reinterpret_cast<uint8_t**>(*reinterpret_cast<uint8_t**>(p + 0x260) + 0x18) + 4) = 0.001f;
    }
}

int __fastcall CObject::PlaceOnGroundProperly(CObject* self, void* /*edx*/, float probeDepth, uint8_t alignToNormal) {
    struct ProbeResult {
        uint32_t unk00[4];
        float hitPos[4];
        float hitNormal[4];
        float unk30[4];
        float unk40[3];
        int16_t unk4C;
        int16_t unk4E;
        uint8_t unk50;
        uint8_t pad51;
        int16_t unk52;
    };

    auto* p = reinterpret_cast<uint8_t*>(self);
    const float* curPos = GetEntityPosPtr(p);
    const float upX = Ref<float>(0x0108A330);
    const float upY = Ref<float>(0x0108A334);
    const float upZ = Ref<float>(0x0108A338);

    float startPos[4]{ curPos[0], curPos[1], curPos[2], 0.0f };
    float endPos[4]{
        startPos[0] - upX * probeDepth,
        startPos[1] - upY * probeDepth,
        startPos[2] - upZ * probeDepth,
        0.0f
    };

    ProbeResult hit{};
    const float defX = Ref<float>(0x018A8C50);
    const float defY = Ref<float>(0x018A8C54);
    const float defZ = Ref<float>(0x018A8C58);
    hit.unk00[0] = 0;
    hit.hitPos[0] = defX;
    hit.hitPos[1] = defY;
    hit.hitPos[2] = defZ;
    hit.hitNormal[0] = defX;
    hit.hitNormal[1] = defY;
    hit.hitNormal[2] = defZ;
    hit.unk30[0] = defX;
    hit.unk30[1] = defY;
    hit.unk30[2] = defZ;
    hit.unk4C = -1;

    const int hitCount = Core::Hook::Call<int>(0x00991D00, startPos, endPos, 0, &hit, 6, 1, 4);
    if (hitCount <= 0) {
        return hitCount;
    }

    float newMat[16]{
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f
    };

    if (alignToNormal != 0) {
        Core::Hook::CallMethod<void>(0x00890C10, newMat, reinterpret_cast<void*>(Core::Rebase(0x0108A330)), hit.hitNormal);
    }

    const auto* mat = *reinterpret_cast<const float* const*>(p + 0x20);
    const float heading = (mat != nullptr)
        ? static_cast<float>(std::atan2(-static_cast<double>(mat[4]), static_cast<double>(mat[5])))
        : *reinterpret_cast<const float*>(p + 0x1C);

    float rotMat[16]{};
    Core::Hook::CallMethod<void>(0x00528550, rotMat, &newMat[8], heading);
    Core::Hook::CallMethod<void>(0x00424CA0, newMat, rotMat);

    const float minZ = CallVTable<const float*>(p, 24)[2];
    newMat[12] = hit.hitPos[0] - upX * minZ;
    newMat[13] = hit.hitPos[1] - upY * minZ;
    newMat[14] = hit.hitPos[2] - upZ * minZ;
    newMat[15] = startPos[3];

    return CallVTable<int>(p, 1, newMat, 0, 1);
}

void __fastcall CObject::TryRegisterAmbientNetworkObject(CObject* self, void* /*edx*/, void* causer) {
    auto* p = reinterpret_cast<uint8_t*>(self);
    if ((*reinterpret_cast<const uint32_t*>(p + 0x210) & 0x00400000u) != 0u ||
        *reinterpret_cast<void**>(p + 0x6C) != nullptr ||
        p[0x22A] == 2u ||
        Core::Hook::Call<uint8_t>(0x00462F90) == 0 ||
        Core::Hook::Call<uint8_t>(0x004E59A0, p) == 0) {
        return;
    }

    if (causer != nullptr &&
        Core::Hook::CallMethod<uint8_t>(0x004E0460, causer) != 0 &&
        Core::Hook::CallMethod<uint8_t>(0x004443C0, causer) == 0) {
        CObjectAux::RegisterNetworkObject(reinterpret_cast<void*>(Core::Rebase(0x018EDB70)), nullptr, p, 0, 0, 0);
        *reinterpret_cast<uint32_t*>(p + 0x214) |= 2u;
        *reinterpret_cast<uint32_t*>(p + 0x210) |= 0x00400000u;
    } else {
        *reinterpret_cast<uint32_t*>(p + 0x210) |= 0x00400000u;
        *reinterpret_cast<int32_t*>(p + 0x28C) = 500;
    }
}

CObject* __fastcall CObject::DeletingDtor(CObject* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x008E4870, self);
    if ((flags & 1u) != 0u) {
        Core::Hook::CallMethod<void>(0x00C79660, Ref<void*>(0x01350CE0), self);
    }
    return self;
}

CObject* __cdecl CObject::CreateFromDummy(void* dummyEntity) {
    auto* pool = Ref<uint8_t*>(0x01350CE0);
    pool[0x19] = 1;
    void* slot = Core::Hook::CallMethod<void*>(0x0096D520, Ref<void*>(0x01350CE0));
    CObject* obj = (slot != nullptr)
        ? Core::Hook::CallMethod<CObject*>(0x008E58C0, slot, dummyEntity)
        : nullptr;
    Ref<uint8_t*>(0x01350CE0)[0x19] = 0;

    if (obj != nullptr) {
        return obj;
    }

    Core::Hook::Call<void>(0x008E2010, 5);
    void* retrySlot = Core::Hook::CallMethod<void*>(0x0096D520, Ref<void*>(0x01350CE0));
    if (retrySlot != nullptr) {
        return Core::Hook::CallMethod<CObject*>(0x008E58C0, retrySlot, dummyEntity);
    }
    return nullptr;
}

uint8_t __cdecl CObject::Load() {
    int count = 0;
    int loaded = 0;
    Core::Hook::Call<void>(0x0082DEB0, &count, 4);

    int handle = 0;
    uint32_t modelHash = 0;
    float pos[4]{};
    uint8_t padState[44]{};

    if (Ref<uint8_t>(0x011DC169) == 0) {
        if (count > 10) {
            return 0;
        }

        for (; loaded < count; ++loaded) {
            Core::Hook::Call<void>(0x0082DEB0, &handle, 4);
            Core::Hook::Call<void>(0x0082DEB0, &modelHash, 4);
            Core::Hook::Call<void>(0x0082DEB0, pos, 16);

            auto* pool = Ref<ObjectPool*>(0x01350CE0);
            const int slotIdx = handle >> 8;
            if (pool->flags[slotIdx] >= 0) {
                uint8_t* existing = pool->data + slotIdx * pool->itemSize;
                if (existing != nullptr) {
                    Core::Hook::Call<void>(0x00A3BAF0, existing, 0);
                }
            }

            int createdHandle = -1;
            Core::Hook::Call<void>(0x00B75950, modelHash, pos[0], pos[1], pos[2], 0, 0, handle, &createdHandle, 0);
            auto* obj = Core::Hook::CallMethod<CObject*>(0x00426700, Ref<void*>(0x01350CE0), createdHandle);
            if (obj == nullptr) {
                return 0;
            }
            LoadObjectState(obj, nullptr);
        }
    }

    int padSize = 0;
    for (int i = loaded; i < 10; ++i) {
        Core::Hook::Call<void>(0x0082DEB0, &handle, 4);
        Core::Hook::Call<void>(0x0082DEB0, &modelHash, 4);
        Core::Hook::Call<void>(0x0082DEB0, pos, 16);
        Core::Hook::Call<void>(0x0082DEB0, &padSize, 4);
        Core::Hook::Call<void>(0x0082DEB0, padState, 44);
    }

    CObjectAux::LoadDoorStateTable(reinterpret_cast<void*>(Core::Rebase(0x01350CEC)), nullptr);
    return 1;
}

uint32_t __cdecl CObject::InitSaveAndDoors() {
    Core::Hook::CallMethod<void>(
        0x00B3CC50,
        reinterpret_cast<void*>(Core::Rebase(0x01692078)),
        "Objects",
        reinterpret_cast<void*>(&Load),
        reinterpret_cast<void*>(&Save));

    uint32_t offset = 0;
    for (; offset < 0x800u; offset += 32u) {
        Ref<uint8_t*>(0x00F22A5C)[offset + 0x1E] = 0;
    }
    return offset;
}

void CObject::InjectHooks() {
    // 0x008DF5C0: Kural 5 - CEntity__SetModelIndex eksik
    // 0x008DF640: Kural 5 - 5B jmp thunk (CDynamicEntity__CleanupDynamicData)
    Core::Hook::Install(0x008DF650, &Init);
    // 0x008DF780..0x008DF8D0 (9 func): Kural 5 - CEntity/CDynamicEntity/CPhysical adresleri eksik
    Core::Hook::Install(0x008DFA50, &SetObjFlagBit7);
    Core::Hook::Install(0x008DFA70, &GetObjFlagBit7);
    // 0x008DFA80: Kural 5 - CDynamicEntity__UpdateWorldSectors eksik
    Core::Hook::Install(0x008DFBC0, &MarkAsTempObject);
    Core::Hook::Install(0x008DFD40, &SaveObjectState);
    Core::Hook::Install(0x008DFD80, &LoadObjectState);
    Core::Hook::Install(0x008DFE00, &IsDoorBlockingDirection);
    Core::Hook::Install(0x008E0000, &ApplyDoorPushFromEntity);
    Core::Hook::Install(0x008E0180, &GetEffect17Index);
    Core::Hook::Install(0x008E01F0, &AdjustEffect17RefCount);
    Core::Hook::Install(0x008E0230, &GetEffect17RefCount);
    // 0x008E0550 (Ctor): Kural 5 - CPhysical__Ctor / vtable adresleri eksik
    Core::Hook::Install(0x008E05A0, &GetFragInst);
    // 0x008E05B0: Kural 4 - 7B vtable stub (??_7CObject@@6B@ pakette yok)
    Core::Hook::Install(0x008E05C0, &DestroyObject);
    // 0x008E0640, 0x008E0790: Kural 5 - CEntity/CDynamicEntity/CPhysical/CPed adresleri eksik
    Core::Hook::Install(0x008E0830, &CanBeDeleted);
    // 0x008E0890, 0x008E08F0: Kural 5 - CEntity/CPhysical/CModelInfo adresleri eksik
    Core::Hook::Install(0x008E1B00, &PreRenderAddToDrawList);
    // 0x008E1D90, 0x008E2010: Kural 5 - CPed/CDynamicEntity/CPhysical/CEntity adresleri eksik
    Core::Hook::Install(0x008E2070, &RemoveTempObjectsInSphere);
    Core::Hook::Install(0x008E21C0, &IsValidCoverObject);
    Core::Hook::Install(0x008E22C0, &GetDoorOpenRatio);
    Core::Hook::Install(0x008E24F0, &IsDoorClosed);
    Core::Hook::Install(0x008E2670, &SetDoorTargetRatio);
    // 0x008E28A0, 0x008E2940: Kural 5 - CPhysical/CEntity adresleri eksik
    Core::Hook::Install(0x008E2D80, &SetupSwingDoorConstraints);
    // 0x008E3370: Kural 5 - CDynamicEntity/CEntity/CModelInfo adresleri eksik
    Core::Hook::Install(0x008E3900, &CreateNetworkObject);
    Core::Hook::Install(0x008E3950, &CreateObjectPool);
    Core::Hook::Install(0x008E3990, &ProcessDoorControl);
    Core::Hook::Install(0x008E3A00, &Save);
    Core::Hook::Install(0x008E3C20, &InitDoorJoint);
    Core::Hook::Install(0x008E4340, &PlaceOnGroundProperly);
    Core::Hook::Install(0x008E4600, &TryRegisterAmbientNetworkObject);
    // 0x008E4770..0x008E5170 (7 func): Kural 5 - CTimer/CObject vtable/CPhysical/CEntity/hours eksik
    Core::Hook::Install(0x008E5810, &DeletingDtor);
    // 0x008E5840, 0x008E58C0, 0x008E5990: Kural 5 - CPhysical__Ctor / CEntity__* / vtable eksik
    Core::Hook::Install(0x008E5AB0, &CreateFromDummy);
    Core::Hook::Install(0x008E5B10, &Load);
    Core::Hook::Install(0x008E5CD0, &InitSaveAndDoors);

    CObjectAux::InstallHooks();
}

namespace CObjectAux {

uint8_t __fastcall SaveObjectStateStruct(void* self, void* /*edx*/, void* obj) {
    auto* dst = static_cast<uint8_t*>(self);
    auto* src = static_cast<const uint8_t*>(obj);

    Core::Hook::CallMethod<void>(0x00C87630, dst, *reinterpret_cast<void* const*>(src + 0x20));
    *reinterpret_cast<uint32_t*>(dst + 0x18) = *reinterpret_cast<const uint32_t*>(src + 0x24);
    *reinterpret_cast<uint32_t*>(dst + 0x1C) = *reinterpret_cast<const uint32_t*>(src + 0x28);
    *reinterpret_cast<uint32_t*>(dst + 0x20) = *reinterpret_cast<const uint32_t*>(src + 0x210);
    *reinterpret_cast<uint32_t*>(dst + 0x24) = *reinterpret_cast<const uint32_t*>(src + 0x214);
    dst[0x28] = src[0x22A];

    uint8_t packedFlags = 0;
    const uint32_t physFlags = *reinterpret_cast<const uint32_t*>(src + 0x118);
    if ((physFlags & 0x40u) != 0u) packedFlags |= 0x04u;
    if ((physFlags & 0x80u) != 0u) packedFlags |= 0x08u;
    if ((physFlags & 0x100u) != 0u) packedFlags |= 0x10u;
    if ((physFlags & 0x200u) != 0u) packedFlags |= 0x20u;
    if ((physFlags & 0x1000u) != 0u) packedFlags |= 0x40u;
    dst[0x29] = packedFlags;
    return 0x40u;
}

int __fastcall LoadObjectStateStruct(void* self, void* /*edx*/, void* obj) {
    auto* src = static_cast<const uint8_t*>(self);
    auto* dst = static_cast<uint8_t*>(obj);

    Core::Hook::CallMethod<void>(0x00C876B0, const_cast<uint8_t*>(src), *reinterpret_cast<void**>(dst + 0x20));
    *reinterpret_cast<uint32_t*>(dst + 0x24) = *reinterpret_cast<const uint32_t*>(src + 0x18);
    *reinterpret_cast<uint32_t*>(dst + 0x28) = *reinterpret_cast<const uint32_t*>(src + 0x1C);
    *reinterpret_cast<uint32_t*>(dst + 0x210) = *reinterpret_cast<const uint32_t*>(src + 0x20);
    *reinterpret_cast<uint32_t*>(dst + 0x214) = *reinterpret_cast<const uint32_t*>(src + 0x24);
    dst[0x22A] = src[0x28];

    const uint8_t packedFlags = src[0x29];
    auto& physFlags = *reinterpret_cast<uint32_t*>(dst + 0x118);

    if ((packedFlags & 0x04u) != 0u) physFlags |= 0x40u; else physFlags &= ~0x40u;
    if ((packedFlags & 0x08u) != 0u) physFlags |= 0x80u; else physFlags &= ~0x80u;
    if ((packedFlags & 0x10u) != 0u) physFlags |= 0x100u; else physFlags &= ~0x100u;
    if ((packedFlags & 0x20u) != 0u) physFlags |= 0x200u; else physFlags &= ~0x200u;
    if ((packedFlags & 0x40u) != 0u) physFlags |= 0x1000u; else physFlags &= ~0x1000u;
    return 0x40;
}

uint8_t __cdecl AllocDoorAudioSlot() {
    auto* arr = Ref<uint8_t*>(0x00F22A5C);
    for (uint32_t i = 0; i < 64u; ++i) {
        if (arr[32u * i + 0x1E] == 0u) {
            arr[32u * i + 0x1E] = 1u;
            return static_cast<uint8_t>(i + 1u);
        }
    }
    return 0;
}

uint32_t __fastcall HashDoorPosition(void* /*self*/, void* /*edx*/, const float* pos) {
    const int32_t iz = (static_cast<int32_t>(std::floor(pos[2] + 0.5f)) + 100) / 2;
    const uint32_t iy = static_cast<uint32_t>(static_cast<int64_t>(std::floor(static_cast<double>(pos[1]) + 0.5)));
    const uint32_t ix = static_cast<uint32_t>(static_cast<int64_t>(std::floor(static_cast<double>(pos[0]) + 0.5)));
    return ((((static_cast<uint32_t>(iz) << 12) | iy) << 12) | ix);
}

void __fastcall DoorHashMapRehash(void* self, void* /*edx*/, uint16_t newCapacity) {
    auto* map = static_cast<DoorHashMap*>(self);
    if (map->canGrow == 0u) {
        return;
    }

    const uint32_t allocBytes = 4u * static_cast<uint32_t>(newCapacity);
    auto** newBuckets = Core::Hook::Call<DoorHashNode**>(0x004011D0, allocBytes);
    if (newCapacity != 0u) {
        std::memset(newBuckets, 0, allocBytes);
    }

    for (uint32_t i = 0; i < map->capacity; ++i) {
        DoorHashNode* node = map->buckets[i];
        while (node != nullptr) {
            DoorHashNode* next = node->next;
            const uint32_t bucket = node->key % static_cast<uint32_t>(newCapacity);
            node->next = newBuckets[bucket];
            newBuckets[bucket] = node;
            node = next;
        }
    }

    DoorHashNode** oldBuckets = map->buckets;
    map->capacity = newCapacity;
    Core::Hook::Call<void>(0x005B1C10, oldBuckets);
    map->buckets = newBuckets;
}

float* __fastcall SampleWindGrid(void* self, void* /*edx*/, const float* pos, float* outVec4) {
    auto* grid = static_cast<uint8_t*>(self);
    int ix = 0;
    int iy = 0;
    int iz = 0;

    if (Core::Hook::CallMethod<uint8_t>(
            0x00B50DE0,
            grid,
            static_cast<int>(pos[0]),
            static_cast<int>(pos[1]),
            static_cast<int>(pos[2]),
            &ix,
            &iy,
            &iz) != 0) {
        const int cellIdx = iz + 8 * (iy + 32 * ix);
        const auto* dynCell = reinterpret_cast<const int16_t*>(grid + 0xC250 + 6 * cellIdx);
        outVec4[0] = static_cast<float>(dynCell[0]) * 0.00390625f;
        outVec4[1] = static_cast<float>(dynCell[1]) * 0.00390625f;
        outVec4[2] = static_cast<float>(dynCell[2]) * 0.00390625f;
        outVec4[3] = 0.0f;

        Core::Hook::CallMethod<void>(0x00B50B10, grid, outVec4);

        const auto* baseCell = reinterpret_cast<const int16_t*>(grid + 0x250 + 6 * cellIdx);
        outVec4[0] += static_cast<float>(baseCell[0]) * 0.00390625f;
        outVec4[1] += static_cast<float>(baseCell[1]) * 0.00390625f;
        outVec4[2] += static_cast<float>(baseCell[2]) * 0.00390625f;
        return outVec4;
    }

    const auto* fallback = reinterpret_cast<const float*>(grid + 0x10);
    outVec4[0] = fallback[0];
    outVec4[1] = fallback[1];
    outVec4[2] = fallback[2];
    outVec4[3] = fallback[3];
    return outVec4;
}

float* __fastcall GetDoorQuadrantAndOffsetPos(
    void* /*self*/,
    void* /*edx*/,
    const float* inPos,
    int* outQX,
    int* outQY,
    float* outPos) {
    outPos[0] = inPos[0];
    outPos[1] = inPos[1];
    outPos[2] = inPos[2];
    outPos[3] = inPos[3];

    if (inPos[0] >= 0.0f) {
        *outQX = 1;
    } else {
        *outQX = 0;
        outPos[0] += 4096.0f;
    }

    if (inPos[1] >= 0.0f) {
        *outQY = 1;
    } else {
        *outQY = 0;
        outPos[1] += 4096.0f;
    }

    return outPos;
}

uint8_t __fastcall SaveDoorStateTable(void* self, void* /*edx*/) {
    auto* maps = static_cast<DoorHashMap*>(self);
    uint32_t totalEntries = 0;

    for (int m = 0; m < 4; ++m) {
        int mapEntries = 0;
        for (uint16_t b = 0; b < maps[m].capacity; ++b) {
            for (DoorHashNode* node = maps[m].buckets[b]; node != nullptr; node = node->next) {
                ++totalEntries;
                ++mapEntries;
            }
        }
        Core::Hook::Call<void>(0x0082DEA0, &mapEntries, 4);

        for (uint16_t b = 0; b < maps[m].capacity; ++b) {
            for (DoorHashNode* node = maps[m].buckets[b]; node != nullptr; node = node->next) {
                Core::Hook::Call<void>(0x0082DEA0, &node->key, 4);
                Core::Hook::Call<void>(0x0082DEA0, &node->ratio, 12);
            }
        }
    }

    Core::Hook::Call<void>(0x0082DEA0, &totalEntries, 4);

    uint32_t padKey = 0;
    struct {
        float ratio;
        uint8_t locked;
        uint8_t pad[3];
        uint32_t hash;
    } padVal{ 0.0f, 0, {}, 0 };

    while (totalEntries < 800u) {
        Core::Hook::Call<void>(0x0082DEA0, &padKey, 4);
        Core::Hook::Call<void>(0x0082DEA0, &padVal, 12);
        ++totalEntries;
    }

    return 1;
}

uint8_t __fastcall RegisterNetworkObject(void* self, void* /*edx*/, void* entity, int a3, int a4, uint8_t a5) {
    if (entity == nullptr) {
        return 0;
    }

    const int typeId = CallVTable<int>(entity, 48);
    const uint8_t isMission = static_cast<uint8_t>((a4 >> 3) & 1);

    if (a5 != 0 && Core::Hook::CallMethod<uint8_t>(0x00475170, self, typeId, static_cast<int>(isMission)) == 0) {
        Core::Hook::CallMethod<void>(0x0047B7C0, self, typeId);
    }

    if (Core::Hook::Call<uint8_t>(0x0047F450, typeId, static_cast<int>(isMission)) == 0 ||
        Core::Hook::CallMethod<uint8_t>(0x00478020, self, static_cast<int>(isMission)) == 0) {
        if (isMission != 0) {
            Core::Hook::Call<void>(0x0047F0D0, entity, a3, a4);
        }
        return 0;
    }

    if ((Core::Hook::Call<int>(0x0047F120, typeId) != 0 && isMission == 0 && a5 == 0) ||
        (Core::Hook::CallMethod<uint8_t>(0x00478410, self) != 0 && isMission == 0 && a5 == 0)) {
        return 0;
    }

    const int netId = Core::Hook::CallMethod<int>(0x00478050, self);
    Core::Hook::CallMethod<void>(0x0096D3C0, self, entity, netId, a3, a4);
    if (isMission != 0) {
        Core::Hook::Call<void>(0x0047F7D0, *reinterpret_cast<void**>(static_cast<uint8_t*>(entity) + 0x6C));
    }
    return 1;
}

void* __fastcall DoorHashMapFind(void* self, void* /*edx*/, const uint32_t* key) {
    auto* map = static_cast<DoorHashMap*>(self);
    if (map->capacity == 0u) {
        return nullptr;
    }
    const uint32_t k = *key;
    DoorHashNode* node = map->buckets[k % static_cast<uint32_t>(map->capacity)];
    while (node != nullptr) {
        if (node->key == k) {
            return &node->ratio;
        }
        node = node->next;
    }
    return nullptr;
}

void* __fastcall FindDoorStateByPos(void* self, void* /*edx*/, const float* pos, uint32_t /*modelHash*/) {
    int qx = 0;
    int qy = 0;
    float offsetPos[4]{};
    GetDoorQuadrantAndOffsetPos(self, nullptr, pos, &qx, &qy, offsetPos);
    const uint32_t key = HashDoorPosition(self, nullptr, offsetPos);
    auto* maps = static_cast<DoorHashMap*>(self);
    return DoorHashMapFind(&maps[qy + 2 * qx], nullptr, &key);
}

void* __fastcall FindDoorStateForObject(void* self, void* /*edx*/, void* obj) {
    auto* ent = static_cast<const uint8_t*>(obj);
    const int16_t modelIndex = *reinterpret_cast<const int16_t*>(ent + 0x2E);
    auto** modelInfos = reinterpret_cast<uint8_t**>(Core::Rebase(0x015F73B0));
    const uint32_t modelHash = *reinterpret_cast<const uint32_t*>(modelInfos[modelIndex] + 0x3C);
    return FindDoorStateByPos(self, nullptr, GetEntityPosPtr(ent), modelHash);
}

void* __fastcall DoorHashMapInsert(void* self, void* /*edx*/, const uint32_t* key, const void* value) {
    auto* map = static_cast<DoorHashMap*>(self);
    if (map->capacity == 0u) {
        Core::Hook::CallMethod<void>(0x008DA9D0, map, 10, 1);
    }

    ++map->count;
    if (map->count == map->capacity) {
        const uint16_t nextCap = Core::Hook::Call<uint16_t>(0x005B4BE0, static_cast<uint32_t>(map->capacity));
        DoorHashMapRehash(map, nullptr, nextCap);
    }

    const uint32_t bucket = (*key) % static_cast<uint32_t>(map->capacity);
    DoorHashNode* oldHead = map->buckets[bucket];
    auto* node = Core::Hook::Call<DoorHashNode*>(0x004011D0, static_cast<int>(sizeof(DoorHashNode)));
    if (node != nullptr) {
        node->key = *key;
        std::memcpy(&node->ratio, value, 12);
        node->next = oldHead;
        map->buckets[bucket] = node;
    } else {
        map->buckets[bucket] = nullptr;
    }
    return map->buckets[bucket];
}

void* __fastcall SetDoorState(
    void* self,
    void* /*edx*/,
    const float* pos,
    uint8_t locked,
    float ratio,
    uint32_t modelHash) {
    struct DoorVal {
        float ratio;
        uint8_t locked;
        uint8_t pad[3];
        uint32_t modelHash;
    } val{ ratio, locked, {}, modelHash };

    int qx = 0;
    int qy = 0;
    float offsetPos[4]{};
    GetDoorQuadrantAndOffsetPos(self, nullptr, pos, &qx, &qy, offsetPos);
    const uint32_t key = HashDoorPosition(self, nullptr, offsetPos);

    auto* map = &static_cast<DoorHashMap*>(self)[qy + 2 * qx];
    if (map->count >= 200u) {
        return nullptr;
    }

    auto* existing = static_cast<DoorVal*>(DoorHashMapFind(map, nullptr, &key));
    if (existing != nullptr) {
        if (existing->modelHash == modelHash) {
            existing->ratio = ratio;
            existing->locked = locked;
        }
        return existing;
    }

    auto* inserted = static_cast<DoorHashNode*>(DoorHashMapInsert(map, nullptr, &key, &val));
    return &inserted->ratio;
}

uint8_t __fastcall LoadDoorStateTable(void* self, void* /*edx*/) {
    auto* maps = static_cast<DoorHashMap*>(self);
    uint32_t totalLoaded = 0;
    uint32_t key = 0;
    struct {
        float ratio;
        uint8_t locked;
        uint8_t pad[3];
        uint32_t hash;
    } val{ 0.0f, 0, {}, 0 };

    for (int qx = 0; qx < 2; ++qx) {
        for (int qy = 0; qy < 2; ++qy) {
            int mapCount = 0;
            Core::Hook::Call<void>(0x0082DEB0, &mapCount, 4);
            if (Ref<uint8_t>(0x011DC169) == 0) {
                if (mapCount >= 200) {
                    return 0;
                }
                DoorHashMap* map = &maps[qy + 2 * qx];
                for (int i = 0; i < mapCount; ++i) {
                    Core::Hook::Call<void>(0x0082DEB0, &key, 4);
                    Core::Hook::Call<void>(0x0082DEB0, &val, 12);
                    DoorHashMapInsert(map, nullptr, &key, &val);
                    ++totalLoaded;
                }
            }
        }
    }

    int savedTotal = 0;
    Core::Hook::Call<void>(0x0082DEB0, &savedTotal, 4);

    for (uint32_t i = totalLoaded; i < 800u; ++i) {
        Core::Hook::Call<void>(0x0082DEB0, &key, 4);
        Core::Hook::Call<void>(0x0082DEB0, &val, 12);
    }

    return 1;
}

int __fastcall DoorHashMapClear(void* self, void* /*edx*/) {
    auto* map = static_cast<DoorHashMap*>(self);
    for (uint32_t i = 0; i < map->capacity; ++i) {
        DoorHashNode* node = map->buckets[i];
        while (node != nullptr) {
            DoorHashNode* next = node->next;
            Core::Hook::Call<void>(0x005B1C10, node);
            node = next;
        }
    }
    const int result = Core::Hook::Call<int>(0x005B1C10, map->buckets);
    map->buckets = nullptr;
    map->count = 0;
    map->capacity = 0;
    return result;
}

int __fastcall ClearDoorStateTable(void* self, void* /*edx*/) {
    auto* maps = static_cast<DoorHashMap*>(self);
    DoorHashMapClear(&maps[0], nullptr);
    DoorHashMapClear(&maps[1], nullptr);
    DoorHashMapClear(&maps[2], nullptr);
    return DoorHashMapClear(&maps[3], nullptr);
}

int __cdecl SetRestartPointFlag(int index, uint8_t value) {
    if (index >= 0 && index < Ref<int>(0x01350FCC)) {
        reinterpret_cast<uint8_t*>(Core::Rebase(0x01351238))[64 * index] = value;
        return index << 6;
    }
    return index;
}

void __cdecl ClearRestartOverride() {
    Ref<uint32_t>(0x01350FD4) = 0;
}

void __cdecl ClearRestartFlagDB8() {
    Ref<uint8_t>(0x01350DB8) = 0;
}

void __cdecl ClearRestartFlagDB9() {
    Ref<uint8_t>(0x01350DB9) = 0;
}

uint8_t __cdecl SaveRestartData() {
    Core::Hook::Call<void>(0x0082DEA0, reinterpret_cast<void*>(Core::Rebase(0x01350FC8)), 4);
    for (int i = 0; i < 10; ++i) {
        Core::Hook::Call<void>(0x0082DEA0, reinterpret_cast<uint8_t*>(Core::Rebase(0x01351380)) + 16 * i, 16);
        Core::Hook::Call<void>(0x0082DEA0, reinterpret_cast<uint8_t*>(Core::Rebase(0x01350DC4)) + 4 * i, 4);
        Core::Hook::Call<void>(0x0082DEA0, reinterpret_cast<uint8_t*>(Core::Rebase(0x01350D90)) + 4 * i, 4);
    }

    Core::Hook::Call<void>(0x0082DEA0, reinterpret_cast<void*>(Core::Rebase(0x01350FD0)), 4);
    for (int i = 0; i < 20; ++i) {
        Core::Hook::Call<void>(0x0082DEA0, reinterpret_cast<uint8_t*>(Core::Rebase(0x01351420)) + 16 * i, 16);
        Core::Hook::Call<void>(0x0082DEA0, reinterpret_cast<uint8_t*>(Core::Rebase(0x01350DF8)) + 4 * i, 4);
        Core::Hook::Call<void>(0x0082DEA0, reinterpret_cast<uint8_t*>(Core::Rebase(0x01350D40)) + 4 * i, 4);
    }

    Core::Hook::Call<void>(0x0082DEA0, reinterpret_cast<void*>(Core::Rebase(0x01350FCC)), 4);
    auto* entry = reinterpret_cast<uint8_t*>(Core::Rebase(0x01351210));
    for (int i = 0; i < 6; ++i) {
        Core::Hook::Call<void>(0x0082DEA0, entry - 0x10, 16);
        Core::Hook::Call<void>(0x0082DEA0, entry, 4);
        Core::Hook::Call<void>(0x0082DEA0, entry + 4, 32);
        Core::Hook::Call<void>(0x0082DEA0, entry + 0x24, 4);
        Core::Hook::Call<void>(0x0082DEA0, entry + 0x28, 1);
        entry += 0x40;
    }

    Core::Hook::Call<void>(0x0082DEA0, reinterpret_cast<void*>(Core::Rebase(0x01350DB8)), 1);
    Core::Hook::Call<void>(0x0082DEA0, reinterpret_cast<void*>(Core::Rebase(0x01351560)), 16);
    Core::Hook::Call<void>(0x0082DEA0, reinterpret_cast<void*>(Core::Rebase(0x01350DBC)), 4);
    Core::Hook::Call<void>(0x0082DEA0, reinterpret_cast<void*>(Core::Rebase(0x01350FD8)), 1);
    Core::Hook::Call<void>(0x0082DEA0, reinterpret_cast<void*>(Core::Rebase(0x01351570)), 16);
    Core::Hook::Call<void>(0x0082DEA0, reinterpret_cast<void*>(Core::Rebase(0x01350DEC)), 4);
    Core::Hook::Call<void>(0x0082DEA0, reinterpret_cast<void*>(Core::Rebase(0x01350DC0)), 4);
    Core::Hook::Call<void>(0x0082DEA0, reinterpret_cast<void*>(Core::Rebase(0x01350FF0)), 16);
    Core::Hook::Call<void>(0x0082DEA0, reinterpret_cast<void*>(Core::Rebase(0x01350DF0)), 4);
    Core::Hook::Call<void>(0x0082DEA0, reinterpret_cast<void*>(Core::Rebase(0x01350DF4)), 4);
    return 1;
}

uint8_t __cdecl LoadRestartData() {
    Core::Hook::Call<void>(0x0082DEB0, reinterpret_cast<void*>(Core::Rebase(0x01350FC8)), 4);
    for (int i = 0; i < 10; ++i) {
        Core::Hook::Call<void>(0x0082DEB0, reinterpret_cast<uint8_t*>(Core::Rebase(0x01351380)) + 16 * i, 16);
        Core::Hook::Call<void>(0x0082DEB0, reinterpret_cast<uint8_t*>(Core::Rebase(0x01350DC4)) + 4 * i, 4);
        Core::Hook::Call<void>(0x0082DEB0, reinterpret_cast<uint8_t*>(Core::Rebase(0x01350D90)) + 4 * i, 4);
    }

    Core::Hook::Call<void>(0x0082DEB0, reinterpret_cast<void*>(Core::Rebase(0x01350FD0)), 4);
    for (int i = 0; i < 20; ++i) {
        Core::Hook::Call<void>(0x0082DEB0, reinterpret_cast<uint8_t*>(Core::Rebase(0x01351420)) + 16 * i, 16);
        Core::Hook::Call<void>(0x0082DEB0, reinterpret_cast<uint8_t*>(Core::Rebase(0x01350DF8)) + 4 * i, 4);
        Core::Hook::Call<void>(0x0082DEB0, reinterpret_cast<uint8_t*>(Core::Rebase(0x01350D40)) + 4 * i, 4);
    }

    Core::Hook::Call<void>(0x0082DEB0, reinterpret_cast<void*>(Core::Rebase(0x01350FCC)), 4);
    auto* entry = reinterpret_cast<uint8_t*>(Core::Rebase(0x01351210));
    for (int i = 0; i < 6; ++i) {
        Core::Hook::Call<void>(0x0082DEB0, entry - 0x10, 16);
        Core::Hook::Call<void>(0x0082DEB0, entry, 4);
        Core::Hook::Call<void>(0x0082DEB0, entry + 4, 32);
        Core::Hook::Call<void>(0x0082DEB0, entry + 0x24, 4);
        Core::Hook::Call<void>(0x0082DEB0, entry + 0x28, 1);
        entry += 0x40;
    }

    Core::Hook::Call<void>(0x0082DEB0, reinterpret_cast<void*>(Core::Rebase(0x01350DB8)), 1);
    Core::Hook::Call<void>(0x0082DEB0, reinterpret_cast<void*>(Core::Rebase(0x01351560)), 16);
    Core::Hook::Call<void>(0x0082DEB0, reinterpret_cast<void*>(Core::Rebase(0x01350DBC)), 4);
    Core::Hook::Call<void>(0x0082DEB0, reinterpret_cast<void*>(Core::Rebase(0x01350FD8)), 1);
    Core::Hook::Call<void>(0x0082DEB0, reinterpret_cast<void*>(Core::Rebase(0x01351570)), 16);
    Core::Hook::Call<void>(0x0082DEB0, reinterpret_cast<void*>(Core::Rebase(0x01350DEC)), 4);
    Core::Hook::Call<void>(0x0082DEB0, reinterpret_cast<void*>(Core::Rebase(0x01350DC0)), 4);
    Core::Hook::Call<void>(0x0082DEB0, reinterpret_cast<void*>(Core::Rebase(0x01350FF0)), 16);
    Core::Hook::Call<void>(0x0082DEB0, reinterpret_cast<void*>(Core::Rebase(0x01350DF0)), 4);
    Core::Hook::Call<void>(0x0082DEB0, reinterpret_cast<void*>(Core::Rebase(0x01350DF4)), 4);
    return 1;
}

void InstallHooks() {
    Core::Hook::Install(0x008DFBE0, &SaveObjectStateStruct);
    Core::Hook::Install(0x008DFC70, &LoadObjectStateStruct);
    Core::Hook::Install(0x008DFDC0, &AllocDoorAudioSlot);
    Core::Hook::Install(0x008E0260, &HashDoorPosition);
    Core::Hook::Install(0x008E0340, &DoorHashMapRehash);
    Core::Hook::Install(0x008E03F0, &SampleWindGrid);
    Core::Hook::Install(0x008E31A0, &GetDoorQuadrantAndOffsetPos);
    Core::Hook::Install(0x008E3230, &SaveDoorStateTable);
    Core::Hook::Install(0x008E37B0, &RegisterNetworkObject);
    Core::Hook::Install(0x008E38B0, &DoorHashMapFind);
    Core::Hook::Install(0x008E46A0, &FindDoorStateByPos);
    Core::Hook::Install(0x008E4730, &FindDoorStateForObject);
    Core::Hook::Install(0x008E47D0, &DoorHashMapInsert);
    Core::Hook::Install(0x008E55C0, &SetDoorState);
    Core::Hook::Install(0x008E5680, &LoadDoorStateTable);
    Core::Hook::Install(0x008E57B0, &DoorHashMapClear);
    Core::Hook::Install(0x008E5CA0, &ClearDoorStateTable);
    Core::Hook::Install(0x008E5D10, &SetRestartPointFlag);
    Core::Hook::Install(0x008E5D30, &ClearRestartOverride);
    Core::Hook::Install(0x008E5D40, &ClearRestartFlagDB8);
    Core::Hook::Install(0x008E5D50, &ClearRestartFlagDB9);
    Core::Hook::Install(0x008E5D60, &SaveRestartData);
    Core::Hook::Install(0x008E5F00, &LoadRestartData);
}

} // namespace CObjectAux

