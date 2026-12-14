#include "TasksComplexMiscB.h"
#include "../Core/Hook.h"

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <intrin.h>

namespace {

struct alignas(16) Vec4 {
    float x;
    float y;
    float z;
    float w;
};

struct AtString {
    char* m_pData;
    uint16_t m_nLength;
    uint16_t m_nCapacity;
};

struct AtArrayAtString {
    AtString* m_pData;
    uint16_t m_nCount;
    uint16_t m_nCapacity;
};

template <typename Ret, typename... Args>
Ret CallVMethod(void* obj, size_t slot, Args... args) {
    auto* vtbl = *reinterpret_cast<uintptr_t**>(obj);
    using Fn = Ret(__thiscall*)(void*, Args...);
    return reinterpret_cast<Fn>(vtbl[slot])(obj, args...);
}

void* TaskPoolAlloc() {
    auto& pool = Core::StaticRef<void*>(0x0164B01C);
    return Core::Hook::CallMethod<void*>(0x00439CB0, pool);
}

void TaskPoolFree(void* ptr) {
    if (ptr) {
        auto& pool = Core::StaticRef<void*>(0x0164B01C);
        Core::Hook::CallMethod<void>(0x00448300, pool, ptr);
    }
}

void TaskInfoPoolFree(void* ptr) {
    if (ptr) {
        auto& pool = Core::StaticRef<void*>(0x01618014);
        Core::Hook::CallMethod<void>(0x00C79660, pool, ptr);
    }
}

__declspec(naked) void* __stdcall Invoke_Esi_1Arg(void* fn, void* esiVal, uint32_t arg1) {
    __asm {
        push esi
        mov eax, [esp + 8]
        mov esi, [esp + 12]
        push dword ptr [esp + 16]
        call eax
        pop esi
        ret 12
    }
}

__declspec(naked) void* __stdcall Invoke_EaxEcx_0Arg(void* fn, void* eaxVal, uint32_t ecxVal) {
    __asm {
        mov edx, [esp + 4]
        mov eax, [esp + 8]
        mov ecx, [esp + 12]
        call edx
        ret 12
    }
}

__declspec(naked) uint8_t __stdcall Invoke_EcxEdx_1Arg(void* fn, void* ecxVal, void* edxVal, void* arg1) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 8]
        mov edx, [esp + 12]
        push dword ptr [esp + 16]
        call eax
        ret 16
    }
}

float GetEntityHeading(void* entity) {
    auto* ent = reinterpret_cast<uint8_t*>(entity);
    auto* mat = *reinterpret_cast<float**>(ent + 0x20);
    if (mat) {
        return std::atan2(-mat[4], mat[5]);
    }
    return *reinterpret_cast<float*>(ent + 0x1C);
}

void TransformWorldToEntityLocal(void* entity, float* worldPos) {
    auto* ent = reinterpret_cast<uint8_t*>(entity);
    auto* mat = *reinterpret_cast<float**>(ent + 0x20);
    if (!mat) {
        Core::Hook::CallMethod<void>(0x009EA460, entity);
        mat = *reinterpret_cast<float**>(ent + 0x20);
        Core::Hook::CallMethod<void>(0x009E9440, ent + 0x10, mat);
        mat = *reinterpret_cast<float**>(ent + 0x20);
    }
    float dx = worldPos[0] - mat[12];
    float dy = worldPos[1] - mat[13];
    float dz = worldPos[2] - mat[14];
    worldPos[0] = mat[0] * dx + mat[1] * dy + mat[2] * dz;
    worldPos[1] = mat[4] * dx + mat[5] * dy + mat[6] * dz;
    worldPos[2] = mat[8] * dx + mat[9] * dy + mat[10] * dz;
}

void TransformLocalToWorld(void* entity, const float* localPos, float* outWorldPos) {
    auto* ent = reinterpret_cast<uint8_t*>(entity);
    auto* mat = *reinterpret_cast<float**>(ent + 0x20);
    if (!mat) {
        Core::Hook::CallMethod<void>(0x009EA460, entity);
        mat = *reinterpret_cast<float**>(ent + 0x20);
        Core::Hook::CallMethod<void>(0x009E9440, ent + 0x10, mat);
        mat = *reinterpret_cast<float**>(ent + 0x20);
    }
    float lx = localPos[0];
    float ly = localPos[1];
    float lz = localPos[2];
    outWorldPos[0] = mat[0] * lx + mat[4] * ly + mat[8] * lz + mat[12];
    outWorldPos[1] = mat[1] * lx + mat[5] * ly + mat[9] * lz + mat[13];
    outWorldPos[2] = mat[2] * lx + mat[6] * ly + mat[10] * lz + mat[14];
}

void AppendSearchSpeechOption(AtArrayAtString& arr, const char* text, uint16_t len) {
    AtString temp{};
    Core::Hook::CallMethod<void>(0x005AFFD0, &temp, text, static_cast<uint32_t>(len));
    AtString* slot = Core::Hook::CallMethod<AtString*>(0x00451110, &arr, 0x10u);
    slot->m_nLength = 0;
    Core::Hook::CallMethod<void>(0x005AFFD0, slot, temp.m_pData, static_cast<uint32_t>(temp.m_nLength));
    if (temp.m_pData) {
        auto* tlsArray = reinterpret_cast<uintptr_t*>(__readfsdword(0x2C));
        auto* tls0 = reinterpret_cast<uintptr_t*>(tlsArray[0]);
        void* allocator = reinterpret_cast<void*>(tls0[2]);
        CallVMethod<void>(allocator, 3, temp.m_pData);
    }
}

void* CreateScenarioApproachSequence(Vec4* targetPos, float targetHeading) {
    void* seqMem = TaskPoolAlloc();
    void* seq = seqMem ? Core::Hook::CallMethod<void*>(0x00A20E80, seqMem) : nullptr;

    void* outer1Mem = TaskPoolAlloc();
    if (outer1Mem) {
        void* pauseMem = TaskPoolAlloc();
        void* pauseTask = pauseMem
            ? Core::Hook::CallMethod<void*>(0x0097F590, pauseMem, 0, Core::StaticRef<float>(0x00EBDED4), 0, 0, 1, -1)
            : nullptr;

        void* goToMem = TaskPoolAlloc();
        void* goToTask = goToMem
            ? Core::Hook::CallMethod<void*>(
                0x009F5C90, goToMem, 2, targetPos,
                Core::StaticRef<float>(0x00D842DC),
                Core::StaticRef<float>(0x00D842E0),
                -1, 1, 0, 0, 0.0f, 1)
            : nullptr;

        void* paired1 = Core::Hook::CallMethod<void*>(0x00A1D830, outer1Mem, goToTask, pauseTask, nullptr, 0.0f);
        Core::Hook::CallMethod<void*>(0x00A1E770, seq, paired1);
    } else {
        Core::Hook::CallMethod<void*>(0x00A1E770, seq, nullptr);
    }

    void* outer2Mem = TaskPoolAlloc();
    if (outer2Mem) {
        void* pauseMem = TaskPoolAlloc();
        void* pauseTask = pauseMem
            ? Core::Hook::CallMethod<void*>(0x0097F590, pauseMem, 0, Core::StaticRef<float>(0x00EBDED4), 0, 0, 1, -1)
            : nullptr;

        void* achieveMem = TaskPoolAlloc();
        void* achieveTask = achieveMem
            ? Core::Hook::CallMethod<void*>(
                0x00A0B2F0, achieveMem, targetPos, targetHeading,
                Core::StaticRef<float>(0x00D5829C),
                Core::StaticRef<float>(0x00EBDFF0),
                0x7D0)
            : nullptr;

        void* paired2 = Core::Hook::CallMethod<void*>(0x00A1D830, outer2Mem, achieveTask, pauseTask, nullptr, 0.0f);
        Core::Hook::CallMethod<void*>(0x00A1E770, seq, paired2);
    } else {
        Core::Hook::CallMethod<void*>(0x00A1E770, seq, nullptr);
    }

    return seq;
}

void ReleaseSitPropFlag(void* selfBytesVoid) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(selfBytesVoid);
    void* propEntity = *reinterpret_cast<void**>(selfBytes + 0x30);
    if (propEntity && selfBytes[0x89] != 0) {
        if (Core::Hook::CallMethod<uint8_t>(0x004E0460, propEntity) != 0) {
            Core::Hook::CallMethod<void>(0x00A488D0, propEntity, 0, 0);
        } else {
            *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(propEntity) + 0x24) &= ~0x04u;
        }
        selfBytes[0x89] = 0;
    }
}

// ============================================================================
// CTaskComplexSearchForPedOnFoot (vt = 0x00E9F53C, type = 947)
// ============================================================================

void* __fastcall Hook_CTaskComplexSearchForPedOnFoot_ScalarDtor(void* self, void*, uint8_t flags) {
    *reinterpret_cast<void**>(self) = &Core::StaticRef<uintptr_t>(0x00E9F53C);
    Core::Hook::CallMethod<void>(0x00A28B00, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexSearchForPedOnFoot_Clone(void* self, void*) {
    void* cloned = TaskPoolAlloc();
    if (!cloned) {
        return nullptr;
    }
    auto* src = reinterpret_cast<uint8_t*>(self);
    auto* dst = reinterpret_cast<uint8_t*>(cloned);
    float f30 = *reinterpret_cast<float*>(src + 0x30);
    Core::Hook::CallMethod<void>(0x00A28AF0, cloned);
    *reinterpret_cast<void**>(cloned) = &Core::StaticRef<uintptr_t>(0x00E9F53C);
    *reinterpret_cast<float*>(dst + 0x20) = *reinterpret_cast<float*>(src + 0x20);
    *reinterpret_cast<float*>(dst + 0x24) = *reinterpret_cast<float*>(src + 0x24);
    *reinterpret_cast<float*>(dst + 0x28) = *reinterpret_cast<float*>(src + 0x28);
    *reinterpret_cast<float*>(dst + 0x30) = f30;
    dst[0x34] = 0;
    *reinterpret_cast<float*>(dst + 0x40) = 0.0f;
    *reinterpret_cast<float*>(dst + 0x44) = 0.0f;
    *reinterpret_cast<float*>(dst + 0x48) = 0.0f;
    return cloned;
}

int32_t __fastcall Hook_CTaskComplexSearchForPedOnFoot_GetTaskType(void*, void*) {
    return 947;
}

void* __fastcall Hook_CTaskComplexSearchForPedOnFoot_CreateFirstSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    alignas(16) Vec4 navPos{};
    void* searchPosPtr = selfBytes + 0x20;
    if (Core::Hook::Call<int32_t>(0x00AA66C0, searchPosPtr, &navPos, Core::StaticRef<float>(0x00E91DB8), 0x42, 0, 0, 0) == 0) {
        std::memcpy(&navPos, searchPosPtr, sizeof(Vec4));
    }

    void* goToMem = TaskPoolAlloc();
    void* goToTask = nullptr;
    if (goToMem) {
        goToTask = Core::Hook::CallMethod<void*>(
            0x009F5C90, goToMem, 3, &navPos,
            Core::StaticRef<float>(0x00D842DC),
            Core::StaticRef<float>(0x00D842E0),
            -1, 1, 0,
            &Core::StaticRef<uint8_t>(0x004D7030),
            Core::StaticRef<float>(0x0108434C),
            1);
    }
    if (goToTask) {
        *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(goToTask) + 0xD8) |= 0x08000000u;
    }

    uint32_t out1 = 0;
    uint32_t out2 = 0;
    void* pauseTask = nullptr;
    if (Core::Hook::Call<uint8_t>(0x00A77500, ped, &out1, &out2) != 0) {
        alignas(16) Vec4 zeroVec{};
        void* tMem = TaskPoolAlloc();
        if (tMem) {
            pauseTask = Core::Hook::CallMethod<void*>(0x00A770B0, tMem, 0x0C, nullptr, &zeroVec, 0.0f, 0xED);
        }
    } else {
        void* tMem = TaskPoolAlloc();
        if (tMem) {
            pauseTask = Core::Hook::CallMethod<void*>(0x0097F590, tMem, 0, Core::StaticRef<float>(0x00EBDED4), 0, 0, 0, 3);
        }
    }

    void* seqMem = TaskPoolAlloc();
    if (!seqMem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00A1D830, seqMem, goToTask, pauseTask, nullptr, 0.0f);
}

void* __fastcall Hook_CTaskComplexSearchForPedOnFoot_CreateNextSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    int32_t subType = CallVMethod<int32_t>(subTask, 3);
    if (subType == 0x39C || subType == 0x76D) {
        return CallVMethod<void*>(self, 19, ped);
    }

    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);
    auto* mat = *reinterpret_cast<float**>(pedBytes + 0x20);
    float heading = Core::Hook::Call<float>(0x00A4E320, mat[4], mat[5], 0.0f, 0.0f);

    void* wanderMem = TaskPoolAlloc();
    if (!wanderMem) {
        return nullptr;
    }
    Core::Hook::CallMethod<void>(0x00A28AF0, wanderMem);
    auto* wanderBytes = reinterpret_cast<uint8_t*>(wanderMem);
    *reinterpret_cast<float*>(wanderBytes + 0x14) = heading;
    *reinterpret_cast<void**>(wanderMem) = Core::StaticRef<void*>(0x004564EC);
    *reinterpret_cast<float*>(wanderBytes + 0x18) = 0.0f;
    return wanderMem;
}

void* __fastcall Hook_CTaskComplexSearchForPedOnFoot_ControlSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);
    *reinterpret_cast<uint32_t*>(pedBytes + 0x2A0) |= 0x200u;

    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    int32_t subType = CallVMethod<int32_t>(subTask, 3);

    bool triggerSpeechFallback = true;
    if (subType == 0x11D) {
        void* innerSub = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(subTask) + 0x14);
        if (innerSub && CallVMethod<int32_t>(innerSub, 3) == 0x3AE) {
            void* routeTask = Core::Hook::CallMethod<void*>(0x00A1D940, subTask, ped);
            if (routeTask && CallVMethod<int32_t>(routeTask, 3) == 0x3AE) {
                auto* routeBytes = reinterpret_cast<uint8_t*>(routeTask);
                int32_t routeState = Core::Hook::CallMethod<int32_t>(0x009F0FD0, routeTask);
                if (routeState == 2 && *reinterpret_cast<int8_t*>(routeBytes + 0x9A) >= 1) {
                    if (Core::Hook::CallMethod<uint8_t>(0x00438870, *reinterpret_cast<void**>(selfBytes + 0x08), ped, 1, nullptr) != 0) {
                        auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;
                        alignas(16) Vec4 dir{};
                        dir.x = *reinterpret_cast<float*>(selfBytes + 0x20) - pedPos[0];
                        dir.y = *reinterpret_cast<float*>(selfBytes + 0x24) - pedPos[1];
                        dir.z = *reinterpret_cast<float*>(selfBytes + 0x28) - pedPos[2];
                        Core::Hook::CallMethod<void>(0x00454180, &dir);
                        selfBytes[0x34] = 1;
                        float heading = Core::Hook::Call<float>(0x00A4E320, dir.x, dir.y, 0.0f, 0.0f);
                        void* mem = TaskPoolAlloc();
                        if (!mem) {
                            return nullptr;
                        }
                        return Invoke_Esi_1Arg(&Core::StaticRef<uint8_t>(0x00454590), mem, std::bit_cast<uint32_t>(heading));
                    }
                } else {
                    alignas(16) Vec4 wp0{};
                    alignas(16) Vec4 wp1{};
                    alignas(16) Vec4 wp2{};
                    if (Core::Hook::CallMethod<uint8_t>(0x009F23B0, routeTask, ped, &wp0, &wp1, 0) != 0 &&
                        Core::Hook::CallMethod<uint8_t>(0x009F23B0, routeTask, ped, &wp1, &wp2, 1) != 0) {
                        int32_t curWp = *reinterpret_cast<int8_t*>(routeBytes + 0x98);
                        int32_t numWp = Core::Hook::CallMethod<int32_t>(0x009F0BA0, routeTask);
                        bool flag58 = false;
                        if (curWp + 1 < numWp) {
                            int32_t idx = *reinterpret_cast<int8_t*>(routeBytes + 0x98);
                            if ((*reinterpret_cast<uint16_t*>(routeBytes + 0x78 + idx * 4) & 0x200u) == 0u &&
                                (*reinterpret_cast<uint16_t*>(routeBytes + 0x7C + idx * 4) & 0x200u) != 0u) {
                                flag58 = true;
                            }
                        }

                        float dist1 = Core::Hook::CallMethod<float>(0x00444270, selfBytes + 0x40, &wp1);
                        if (dist1 > Core::StaticRef<float>(0x00E7DE20)) {
                            auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;
                            float dist2 = Core::Hook::CallMethod<float>(0x00444270, pedPos, &wp1);
                            if (dist2 < Core::StaticRef<float>(0x00E862F0)) {
                                alignas(16) Vec4 d1{ wp1.x - wp0.x, wp1.y - wp0.y, 0.0f, 0.0f };
                                alignas(16) Vec4 d2{ wp2.x - wp1.x, wp2.y - wp1.y, 0.0f, 0.0f };
                                Core::Hook::CallMethod<void>(0x0042F5D0, &d1);
                                Core::Hook::CallMethod<void>(0x0042F5D0, &d2);
                                float dot = d2.x * d1.x + d2.y * d1.y + d2.z * d1.z;
                                if (dot < Core::StaticRef<float>(0x00EBE688)) {
                                    std::memcpy(selfBytes + 0x40, &wp1, sizeof(Vec4));
                                    bool blocked = false;
                                    if (!flag58) {
                                        alignas(16) Vec4 probePos{};
                                        probePos.x = wp2.x + Core::StaticRef<float>(0x0108A330);
                                        probePos.y = wp2.y + Core::StaticRef<float>(0x0108A334);
                                        probePos.z = wp2.z + Core::StaticRef<float>(0x0108A338);
                                        auto* curPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;
                                        if (Core::Hook::Call<uint8_t>(0x009933E0, curPos, &probePos, ped, 0x8E, nullptr, nullptr) != 0) {
                                            blocked = true;
                                        }
                                    }
                                    if (!blocked) {
                                        if (Core::Hook::CallMethod<uint8_t>(0x00438870, *reinterpret_cast<void**>(selfBytes + 0x08), ped, 1, nullptr) != 0) {
                                            void* mem = TaskPoolAlloc();
                                            if (!mem) {
                                                return nullptr;
                                            }
                                            return Core::Hook::CallMethod<void*>(
                                                0x00A0E630, mem, 3, &wp1, 0, &wp2,
                                                Core::StaticRef<float>(0x00D84EB0),
                                                Core::StaticRef<float>(0x00D84EB4),
                                                0);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    if (triggerSpeechFallback) {
        auto& speechGuard = Core::StaticRef<uint32_t>(0x01A4F994);
        auto& speechArr = Core::StaticRef<AtArrayAtString>(0x01A4F98C);
        if ((speechGuard & 1u) == 0u) {
            speechGuard |= 1u;
            speechArr.m_pData = nullptr;
            speechArr.m_nCount = 0;
            speechArr.m_nCapacity = 0;
            Core::Hook::Call<int32_t>(0x00D0CA92, &Core::StaticRef<uint8_t>(0x00D478B0));
        }

        Core::Hook::CallMethod<void>(0x00404440, &speechArr, speechArr.m_pData, static_cast<uint32_t>(speechArr.m_nCapacity));
        speechArr.m_pData = nullptr;
        speechArr.m_nCount = 0;
        speechArr.m_nCapacity = 0;

        AppendSearchSpeechOption(speechArr, "SCARE_HIDING_SUSPECT", 0x14u);

        auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;
        int32_t nearbyCount = Core::Hook::Call<int32_t>(
            0x00A75570, ped, pedPos, Core::StaticRef<float>(0x00E93684), -1, -1, 0, 0);
        if (nearbyCount > 1) {
            AppendSearchSpeechOption(speechArr, "REGROUP", 7u);
            AppendSearchSpeechOption(speechArr, "SPLIT_UP_AND_SEARCH", 0x13u);
        }

        uint32_t count = speechArr.m_nCount;
        uint32_t rnd = static_cast<uint32_t>(Core::Hook::Call<int32_t>(0x00D0D21A)) & 0xFFFFu;
        float t = static_cast<float>(static_cast<int32_t>(rnd)) * Core::StaticRef<float>(0x00EBE1D8);
        int32_t idx = static_cast<int32_t>(static_cast<float>(static_cast<int32_t>(count)) * t);
        const char* speechLine = (speechArr.m_pData[idx].m_nLength != 0)
            ? speechArr.m_pData[idx].m_pData
            : &Core::StaticRef<char>(0x00E9E83B);
        Core::Hook::CallMethod<void>(0x00A5AA70, pedBytes + 0x580, speechLine, uint8_t(0), uint8_t(0), 0, -1, 0, 0, 1.0f, 0, 0);
    }

    return *reinterpret_cast<void**>(selfBytes + 0x08);
}

// ============================================================================
// CTaskComplexSeperate (vt = 0x00D8E5EC, type = 1934)
// ============================================================================

void* __fastcall Hook_CTaskComplexSeperate_ScalarDtor(void* self, void*, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00A76B10, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexSeperate_Clone(void* self, void*) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    auto* src = reinterpret_cast<uint8_t*>(self);
    uint8_t flag = (src[0xB8] >> 1) & 1u;
    void* taskB0 = *reinterpret_cast<void**>(src + 0xB0);
    void* entityAC = *reinterpret_cast<void**>(src + 0xAC);
    return Core::Hook::CallMethod<void*>(0x00A89870, mem, src + 0x20, src + 0x80, entityAC, taskB0, static_cast<uint32_t>(flag));
}

int32_t __fastcall Hook_CTaskComplexSeperate_GetTaskType(void*, void*) {
    return 1934;
}

uint8_t __fastcall Hook_CTaskComplexSeperate_MakeAbortable(void* self, void*, void* ped, int32_t priority, void* pEvent) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    auto* subBytes = reinterpret_cast<uint8_t*>(subTask);
    if ((subBytes[0x0C] & 1u) == 0u) {
        if (CallVMethod<uint8_t>(subTask, 5, ped, priority, pEvent) == 0) {
            return 0;
        }
        *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
    }
    Core::Hook::CallMethod<void>(0x008D9F80, selfBytes + 0xA4);
    Core::Hook::CallMethod<void>(0x008D9E40, selfBytes + 0x98);
    return 1;
}

void* __fastcall Hook_CTaskComplexSeperate_CreateNextSubTask(void* self, void*, void*) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    Core::Hook::CallMethod<void>(0x008D9E40, selfBytes + 0x98);
    Core::Hook::CallMethod<void>(0x008D9F80, selfBytes + 0xA4);
    return nullptr;
}

void* __fastcall Hook_CTaskComplexSeperate_CreateFirstSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    if ((selfBytes[0xB8] & 1u) == 0u) {
        auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;
        if (Core::Hook::Call<uint8_t>(
                0x00A7BE80, ped, *reinterpret_cast<void**>(selfBytes + 0xAC), pedPos,
                Core::StaticRef<float>(0x00F36E88), selfBytes + 0x20, selfBytes + 0xB4, 0) == 0) {
            return nullptr;
        }
        selfBytes[0xB8] |= 1u;
    }

    Core::Hook::CallMethod<void>(0x00A7C0B0, self, ped, 0);
    if (selfBytes[0x98] == 0) {
        return nullptr;
    }
    void* taskB0 = *reinterpret_cast<void**>(selfBytes + 0xB0);
    return CallVMethod<void*>(taskB0, 1);
}

void* __fastcall Hook_CTaskComplexSeperate_ControlSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    void* entAC = *reinterpret_cast<void**>(selfBytes + 0xAC);
    if (!entAC) {
        return nullptr;
    }

    if ((selfBytes[0xB8] & 2u) != 0u) {
        Core::Hook::CallMethod<void>(0x0089D030, ped, 1);
        auto* entMat = *reinterpret_cast<float**>(reinterpret_cast<uint8_t*>(entAC) + 0x20);
        Core::Hook::CallMethod<void>(0x0089D130, ped, entMat + 12);
    }

    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    void* taskB0 = *reinterpret_cast<void**>(selfBytes + 0xB0);
    if (CallVMethod<int32_t>(subTask, 3) != CallVMethod<int32_t>(taskB0, 3)) {
        return *reinterpret_cast<void**>(selfBytes + 0x08);
    }

    if (selfBytes[0x98] != 0) {
        int32_t hitStatus = 0;
        float outDist = 0.0f;
        alignas(16) Vec4 hitNormal{};
        *reinterpret_cast<int32_t*>(selfBytes + 0x90) = 5;
        if (Core::Hook::CallMethod<uint8_t>(
                0x008DA060, selfBytes + 0x98, &hitStatus, &outDist, &hitNormal,
                selfBytes + 0x30, selfBytes + 0x90) != 0 && hitStatus == 1) {
            *reinterpret_cast<int32_t*>(selfBytes + 0x94) = 0;
        }
        if (selfBytes[0x98] != 0) {
            return *reinterpret_cast<void**>(selfBytes + 0x08);
        }
    }

    int32_t& timer94 = *reinterpret_cast<int32_t*>(selfBytes + 0x94);
    if (timer94 < 8) {
        alignas(16) Vec4 targetPos{};
        if (Core::Hook::CallMethod<uint8_t>(0x00A7C570, self, &targetPos, ped) != 0) {
            if (Core::Hook::CallMethod<uint8_t>(0x00438870, *reinterpret_cast<void**>(selfBytes + 0x08), ped, 1, nullptr) != 0) {
                auto* pedBytes = reinterpret_cast<uint8_t*>(ped);
                auto* pedMat = *reinterpret_cast<float**>(pedBytes + 0x20);
                float dx = targetPos.x - pedMat[12];
                float dy = targetPos.y - pedMat[13];
                alignas(16) Vec4 dir{ dx, dy, 0.0f, 0.0f };
                Core::Hook::CallMethod<void>(0x0042F5D0, &dir);

                float dotFwd = pedMat[4] * dir.y + pedMat[5] * dir.x * 0.0f; // compute directly below
                dotFwd = pedMat[4] * dir.x + pedMat[5] * dir.y + pedMat[6] * dir.z;
                float dotRight = pedMat[0] * dir.x + pedMat[1] * dir.y + pedMat[2] * dir.z;

                float thrPos = Core::StaticRef<float>(0x00D85DB0);
                float thrNeg = Core::StaticRef<float>(0x00EBE708);

                int32_t moveDir = -1;
                if (dotFwd > thrPos) {
                    moveDir = 2;
                } else if (thrNeg > dotFwd) {
                    moveDir = 2;
                } else if (dotRight > thrPos) {
                    moveDir = 1;
                } else if (thrNeg > dotRight) {
                    moveDir = 0;
                }

                uint8_t* ped21C = *reinterpret_cast<uint8_t**>(pedBytes + 0x21C);
                int16_t pedModelIdx = *reinterpret_cast<int16_t*>(pedBytes + 0x2E);
                if (*reinterpret_cast<int32_t*>(ped21C + 0x12C) == 2 &&
                    pedModelIdx == Core::StaticRef<int32_t>(0x01230AC0)) {
                    float rnd = Core::Hook::Call<float>(0x00438960, 0.0f, 1.0f);
                    if (rnd < Core::StaticRef<float>(0x00EBE144) && moveDir != -1) {
                        void* mem = TaskPoolAlloc();
                        if (!mem) {
                            return nullptr;
                        }
                        return Core::Hook::CallMethod<void*>(0x00A74BA0, mem, moveDir);
                    }
                }

                void* goToMem = TaskPoolAlloc();
                void* goToTask = goToMem
                    ? Core::Hook::CallMethod<void*>(
                        0x009F5C90, goToMem, 3, &targetPos,
                        Core::StaticRef<float>(0x00D842DC),
                        Core::StaticRef<float>(0x00D842E0),
                        -1, 1, 0,
                        &Core::StaticRef<uint8_t>(0x004D7030),
                        0.0f, 1)
                    : nullptr;

                void* outerMem = TaskPoolAlloc();
                if (!outerMem) {
                    return nullptr;
                }
                void* clonedB0 = CallVMethod<void*>(taskB0, 1);
                return Core::Hook::CallMethod<void*>(0x00A1D830, outerMem, goToTask, clonedB0, nullptr, 0.0f);
            } else {
                timer94 -= 1;
            }
        }
        if (timer94 < 8) {
            return *reinterpret_cast<void**>(selfBytes + 0x08);
        }
    }

    if ((selfBytes[0xB8] & 4u) == 0u) {
        timer94 = 0;
        if (*reinterpret_cast<int32_t*>(selfBytes + 0xB4) > 5) {
            *reinterpret_cast<uint32_t*>(selfBytes + 0xBC) |= 1u;
        }
        Core::Hook::CallMethod<void>(0x00A7C0B0, self, ped, 1);
        selfBytes[0xB8] |= 4u;
    }

    if (selfBytes[0x98] == 0) {
        if (Core::Hook::CallMethod<uint8_t>(0x00438870, *reinterpret_cast<void**>(selfBytes + 0x08), ped, 1, nullptr) != 0) {
            return nullptr;
        }
    }
    return *reinterpret_cast<void**>(selfBytes + 0x08);
}

// ============================================================================
// CTaskComplexSetAndGuardArea (vt = 0x00D8E534, type = 1932)
// ============================================================================

void* __fastcall Hook_CTaskComplexSetAndGuardArea_ScalarDtor(void* self, void*, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00A76A80, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexSetAndGuardArea_Clone(void* self, void*) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    auto* src = reinterpret_cast<uint8_t*>(self);
    return Core::Hook::CallMethod<void*>(
        0x00A7B8E0, mem,
        src + 0x20,
        *reinterpret_cast<float*>(src + 0x60),
        *reinterpret_cast<float*>(src + 0x64),
        *reinterpret_cast<int32_t*>(src + 0x68),
        *reinterpret_cast<float*>(src + 0x6C),
        src + 0x30,
        static_cast<uint32_t>(src[0x70]),
        static_cast<uint32_t>(src[0x71]));
}

int32_t __fastcall Hook_CTaskComplexSetAndGuardArea_GetTaskType(void*, void*) {
    return 1932;
}

void* __fastcall Hook_CTaskComplexSetAndGuardArea_CreateFirstSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    alignas(16) Vec4 outMin{};
    alignas(16) Vec4 outMax{};
    float outRadius = 0.0f;

    if (selfBytes[0x70] != 0) {
        auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;
        std::memcpy(selfBytes + 0x20, pedPos, sizeof(Vec4));
        *reinterpret_cast<float*>(selfBytes + 0x60) = GetEntityHeading(ped);

        if (Core::Hook::CallMethod<uint8_t>(0x009C3670, selfBytes + 0x30, &outMin, &outMax, &outRadius) != 0) {
            Core::Hook::CallMethod<void>(0x009C3DB0, selfBytes + 0x30, selfBytes + 0x20, outRadius, nullptr);
        }
        selfBytes[0x70] = 0;
    }

    if (selfBytes[0x71] != 0) {
        if (Core::Hook::CallMethod<uint8_t>(0x009C3670, selfBytes + 0x30, &outMin, &outMax, &outRadius) != 0) {
            uint8_t* intel = *reinterpret_cast<uint8_t**>(pedBytes + 0x224);
            if ((selfBytes[0x58] & 4u) != 0u) {
                Core::Hook::CallMethod<void>(0x009C3DB0, intel + 0x10, &outMin, outRadius, nullptr);
            } else {
                Core::Hook::CallMethod<void>(0x009C3CD0, intel + 0x10, &outMin, &outMax, outRadius, 0, 0);
            }
        }
    }

    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(
        0x00A7B950, mem,
        selfBytes + 0x20,
        *reinterpret_cast<float*>(selfBytes + 0x60),
        *reinterpret_cast<float*>(selfBytes + 0x64),
        *reinterpret_cast<int32_t*>(selfBytes + 0x68),
        *reinterpret_cast<float*>(selfBytes + 0x6C));
}

// Shared ControlSubTask (0x00A1E860) for SetAndGuardArea, WaitAtAttractor, WaitForBus, WaitForDryWeather
void* __fastcall Hook_CTaskComplexReturnSubTask_ControlSubTask(void* self, void*, void*) {
    return *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(self) + 0x08);
}

// ============================================================================
// CTaskComplexShockingEvent (vt = 0x00DCD094)
// ============================================================================

void* __fastcall Hook_CTaskComplexShockingEvent_ScalarDtor(void* self, void*, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00CC4680, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

// Shared MakeAbortable (0x00CC4B80) for ShockingEventHurryAway & ShockingEventWatch
uint8_t __fastcall Hook_CTaskComplexShockingEvent_MakeAbortable(void* self, void*, void* ped, int32_t priority, void* pEvent) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    auto* subBytes = reinterpret_cast<uint8_t*>(subTask);
    if ((subBytes[0x0C] & 1u) == 0u) {
        if (CallVMethod<uint8_t>(subTask, 5, ped, priority, pEvent) == 0) {
            return 0;
        }
        *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
    }
    Core::Hook::CallMethod<void>(0x00CC4720, self, ped);
    return 1;
}

// ============================================================================
// CTaskComplexShockingEventHurryAway (vt = 0x00DCD1B4, type = 324)
// ============================================================================

void* __fastcall Hook_CTaskComplexShockingEventHurryAway_ScalarDtor(void* self, void*, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00CC4860, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexShockingEventHurryAway_Clone(void* self, void*) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00CC4830, mem, reinterpret_cast<uint8_t*>(self) + 0x20);
}

int32_t __fastcall Hook_CTaskComplexShockingEventHurryAway_GetTaskType(void*, void*) {
    return 324;
}

void* __fastcall Hook_CTaskComplexShockingEventHurryAway_Slot7(void* self, void*, void*) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    uint8_t b46 = selfBytes[0x46];
    void* ent48 = *reinterpret_cast<void**>(selfBytes + 0x48);

    bool valid = false;
    if (b46 != 0 && ent48 != nullptr) {
        valid = true;
    } else if (b46 == 0 && ent48 == nullptr) {
        float vx = *reinterpret_cast<float*>(selfBytes + 0x30);
        float vy = *reinterpret_cast<float*>(selfBytes + 0x34);
        float vz = *reinterpret_cast<float*>(selfBytes + 0x38);
        if ((vx * vx + vy * vy + vz * vz) > Core::StaticRef<float>(0x00DCE034)) {
            valid = true;
        }
    }
    if (!valid) {
        return nullptr;
    }

    alignas(16) Vec4 pos{};
    pos.x = *reinterpret_cast<float*>(selfBytes + 0x30);
    pos.y = *reinterpret_cast<float*>(selfBytes + 0x34);
    pos.z = *reinterpret_cast<float*>(selfBytes + 0x38);

    void* mgr = Core::Hook::CallMethod<void*>(0x0096D520, Core::StaticRef<void*>(0x01706E8C));
    if (!mgr) {
        return nullptr;
    }
    int32_t evType = *reinterpret_cast<int32_t*>(selfBytes + 0x20);
    if (ent48) {
        return Core::Hook::CallMethod<void*>(0x00C77050, mgr, ent48, 0, 1, evType);
    }
    return Core::Hook::CallMethod<void*>(0x00C77000, mgr, &pos, 0, 1, evType);
}

void* __fastcall Hook_CTaskComplexShockingEventHurryAway_CreateNextSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    if (CallVMethod<int32_t>(subTask, 3) != 0x141) {
        return nullptr;
    }

    alignas(16) Vec4 evPos{};
    Core::Hook::CallMethod<void>(0x009851E0, selfBytes + 0x20, &evPos);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);
    auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;

    *reinterpret_cast<float*>(selfBytes + 0x70) = pedPos[0] - evPos.x;
    *reinterpret_cast<float*>(selfBytes + 0x74) = pedPos[1] - evPos.y;
    *reinterpret_cast<float*>(selfBytes + 0x78) = 0.0f;
    *reinterpret_cast<float*>(selfBytes + 0x7C) = evPos.w;
    Core::Hook::CallMethod<void>(0x004541F0, selfBytes + 0x70);

    return Core::Hook::CallMethod<void*>(0x00CC5720, self, 0x3AE, ped);
}

void* __fastcall Hook_CTaskComplexShockingEventHurryAway_CreateFirstSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    uint8_t b46 = selfBytes[0x46];
    void* ent48 = *reinterpret_cast<void**>(selfBytes + 0x48);

    bool valid = false;
    if (b46 != 0 && ent48 != nullptr) {
        valid = true;
    } else if (b46 == 0 && ent48 == nullptr) {
        float vx = *reinterpret_cast<float*>(selfBytes + 0x30);
        float vy = *reinterpret_cast<float*>(selfBytes + 0x34);
        float vz = *reinterpret_cast<float*>(selfBytes + 0x38);
        if ((vx * vx + vy * vy + vz * vz) > Core::StaticRef<float>(0x00DCE034)) {
            valid = true;
        }
    }
    if (!valid) {
        return nullptr;
    }

    alignas(16) Vec4 evPos{};
    Core::Hook::CallMethod<void>(0x009851E0, selfBytes + 0x20, &evPos);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);
    auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;

    *reinterpret_cast<float*>(selfBytes + 0x70) = pedPos[0] - evPos.x;
    *reinterpret_cast<float*>(selfBytes + 0x74) = pedPos[1] - evPos.y;
    *reinterpret_cast<float*>(selfBytes + 0x78) = 0.0f;
    *reinterpret_cast<float*>(selfBytes + 0x7C) = evPos.w;
    Core::Hook::CallMethod<void>(0x004541F0, selfBytes + 0x70);

    int32_t evType = *reinterpret_cast<int32_t*>(selfBytes + 0x20);
    if (evType == 0x1A || evType == 0x0C || evType == 0x17 || evType == 0x16 || evType == 0x12) {
        return Core::Hook::CallMethod<void*>(0x00CC5720, self, 0x3AE, ped);
    }

    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    void* watchTask = Core::Hook::CallMethod<void*>(0x00CC4740, mem, selfBytes + 0x20);
    if (watchTask) {
        *reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(watchTask) + 0x70) = 0x5DC;
    }
    return watchTask;
}

void* __fastcall Hook_CTaskComplexShockingEventHurryAway_ControlSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    uint8_t b46 = selfBytes[0x46];
    void* ent48 = *reinterpret_cast<void**>(selfBytes + 0x48);

    bool valid = false;
    if (b46 != 0 && ent48 != nullptr) {
        valid = true;
    } else if (b46 == 0 && ent48 == nullptr) {
        float vx = *reinterpret_cast<float*>(selfBytes + 0x30);
        float vy = *reinterpret_cast<float*>(selfBytes + 0x34);
        float vz = *reinterpret_cast<float*>(selfBytes + 0x38);
        if ((vx * vx + vy * vy + vz * vz) > Core::StaticRef<float>(0x00DCE034)) {
            valid = true;
        }
    }

    if (!valid || Core::Hook::CallMethod<uint8_t>(0x00CC46A0, self, ped) == 0) {
        void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
        auto* subBytes = reinterpret_cast<uint8_t*>(subTask);
        if ((subBytes[0x0C] & 1u) == 0u) {
            if (CallVMethod<uint8_t>(subTask, 5, ped, 1, nullptr) != 0) {
                *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
            }
        }
        Core::Hook::CallMethod<void>(0x00CC4720, self, ped);
        return nullptr;
    }

    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);
    int32_t evType = *reinterpret_cast<int32_t*>(selfBytes + 0x20);
    if (evType >= 0x15) {
        int16_t modelIdx = *reinterpret_cast<int16_t*>(pedBytes + 0x2E);
        auto** modelPtrs = &Core::StaticRef<uint8_t*>(0x015F73B0);
        if (modelPtrs[modelIdx][0xEE] <= 2) {
            int32_t r = Core::Hook::Call<int32_t>(0x00D0D21A);
            if (static_cast<float>(r) * Core::StaticRef<float>(0x00EBE17C) < Core::StaticRef<float>(0x00DCE034)) {
                Core::Hook::CallMethod<void>(
                    0x00A5AA70, pedBytes + 0x580, "PANIC_SHORT", uint8_t(0), uint8_t(1),
                    Core::StaticRef<int32_t>(0x016620C4), -1, 0, 0, 1.0f, 0, 0);
            }
        }
    }

    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    if (CallVMethod<int32_t>(subTask, 3) == 0x11D) {
        void* sub14 = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(subTask) + 0x14);
        if (sub14 && CallVMethod<int32_t>(sub14, 3) == 0x3AE) {
            alignas(16) Vec4 evPos{};
            Core::Hook::CallMethod<void>(0x009851E0, selfBytes + 0x20, &evPos);
            auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;

            float speed = Core::StaticRef<float>(0x00D9961C);
            float distThr = Core::StaticRef<float>(0x00D8F340);
            if (evType == 0x0C || evType == 0x16) {
                float dx = evPos.x - pedPos[0];
                float dy = evPos.y - pedPos[1];
                float dz = evPos.z - pedPos[2];
                if ((dx * dx + dy * dy + dz * dz) < distThr) {
                    speed = Core::StaticRef<float>(0x00DCD0EC);
                }
            } else if (evType > 0x0C) {
                float dx = evPos.x - pedPos[0];
                float dy = evPos.y - pedPos[1];
                float dz = evPos.z - pedPos[2];
                if ((dx * dx + dy * dy + dz * dz) < distThr) {
                    speed = Core::StaticRef<float>(0x00DCCF34);
                }
            }

            Core::Hook::CallMethod<void>(0x00A1DC30, subTask, ped, speed);

            alignas(16) Vec4 awayDir{ pedPos[0] - evPos.x, pedPos[1] - evPos.y, 0.0f, 0.0f };
            Core::Hook::CallMethod<void>(0x004541F0, &awayDir);

            void* subSub = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(subTask) + 0x08);
            if (subSub && CallVMethod<int32_t>(subSub, 3) == 0x123) {
                auto* pedMat = *reinterpret_cast<float**>(pedBytes + 0x20);
                float dot = pedMat[4] * awayDir.x + pedMat[5] * awayDir.y + pedMat[6] * awayDir.z;
                auto* subSubBytes = reinterpret_cast<uint8_t*>(subSub);
                if (dot < Core::StaticRef<float>(0x00EBE228)) {
                    subSubBytes[0x5D] |= 4u;
                    auto* ent48Ptr = reinterpret_cast<uint8_t*>(ent48);
                    if (ent48 && (*reinterpret_cast<uint32_t*>(ent48Ptr + 0x28) & 0x3C0u) == 0xC0u) {
                        Core::Hook::CallMethod<void>(
                            0x00959CC0, pedBytes + 0xBC0, "ShockingEventHurryAway",
                            0, ent48, 0x64, 0x4B5, 0, 0, 0x1F4, 0x1F4, 1);
                    } else {
                        Core::Hook::CallMethod<void>(
                            0x00959CC0, pedBytes + 0xBC0, "ShockingEventHurryAway",
                            0, 0, 0x64, -1, &evPos, 0, 0x1F4, 0x1F4, 1);
                    }
                } else {
                    subSubBytes[0x5D] &= static_cast<uint8_t>(~4u);
                }
            }

            Core::Hook::CallMethod<void>(0x00A1DAC0, subTask, ped, &evPos, 0);
        }
    }

    return *reinterpret_cast<void**>(selfBytes + 0x08);
}

// ============================================================================
// CTaskComplexShockingEventWatch (vt = 0x00DCD0F4, type = 321)
// ============================================================================

void* __fastcall Hook_CTaskComplexShockingEventWatch_ScalarDtor(void* self, void*, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00CC4770, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexShockingEventWatch_Clone(void* self, void*) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    auto* src = reinterpret_cast<uint8_t*>(self);
    void* cloned = Core::Hook::CallMethod<void*>(0x00CC4740, mem, src + 0x20);
    if (cloned) {
        *reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(cloned) + 0x70) = *reinterpret_cast<int32_t*>(src + 0x70);
    }
    return cloned;
}

int32_t __fastcall Hook_CTaskComplexShockingEventWatch_GetTaskType(void*, void*) {
    return 321;
}

float __fastcall Hook_CTaskComplexShockingEventWatch_Slot6(void*, void*, void* ped) {
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);
    auto* intel = *reinterpret_cast<uint8_t**>(pedBytes + 0x224);
    void* curTask = *reinterpret_cast<void**>(intel + 0x54);
    if (curTask && CallVMethod<int32_t>(curTask, 3) == 0x390) {
        if (Core::Hook::CallMethod<uint8_t>(0x00A0AA20, curTask, ped, 1) != 0) {
            return Core::StaticRef<float>(0x00EBDED4);
        }
    }
    return Core::StaticRef<float>(0x00D5A154);
}

void* __fastcall Hook_CTaskComplexShockingEventWatch_Slot7(void* self, void*, void*) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    uint8_t b46 = selfBytes[0x46];
    void* ent48 = *reinterpret_cast<void**>(selfBytes + 0x48);

    bool valid = false;
    if (b46 != 0 && ent48 != nullptr) {
        valid = true;
    } else if (b46 == 0 && ent48 == nullptr) {
        float vx = *reinterpret_cast<float*>(selfBytes + 0x30);
        float vy = *reinterpret_cast<float*>(selfBytes + 0x34);
        float vz = *reinterpret_cast<float*>(selfBytes + 0x38);
        if ((vx * vx + vy * vy + vz * vz) > Core::StaticRef<float>(0x00DCE034)) {
            valid = true;
        }
    }
    if (!valid) {
        return nullptr;
    }

    alignas(16) Vec4 pos{};
    pos.x = *reinterpret_cast<float*>(selfBytes + 0x30);
    pos.y = *reinterpret_cast<float*>(selfBytes + 0x34);
    pos.z = *reinterpret_cast<float*>(selfBytes + 0x38);

    void* mgr = Core::Hook::CallMethod<void*>(0x0096D520, Core::StaticRef<void*>(0x01706E8C));
    if (!mgr) {
        return nullptr;
    }
    int32_t evType = *reinterpret_cast<int32_t*>(selfBytes + 0x20);
    int32_t duration = *reinterpret_cast<int32_t*>(selfBytes + 0x70);
    return Core::Hook::CallMethod<void*>(0x00C777A0, mgr, duration, ent48, &pos, evType);
}

void* __fastcall Hook_CTaskComplexShockingEventWatch_CreateNextSubTask(void* self, void*, void* ped) {
    Core::Hook::CallMethod<void>(0x00CC4720, self, ped);
    return nullptr;
}

void* __fastcall Hook_CTaskComplexShockingEventWatch_CreateFirstSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    int32_t rndInt = Core::Hook::Call<int32_t>(0x00D0D21A);
    float rndFloat = static_cast<float>(rndInt) * Core::StaticRef<float>(0x00EBE17C);
    int32_t evType = *reinterpret_cast<int32_t*>(selfBytes + 0x20);

    if (evType > 2) {
        void* ent48 = *reinterpret_cast<void**>(selfBytes + 0x48);
        auto* ent48Bytes = reinterpret_cast<uint8_t*>(ent48);
        if (!ent48 || (*reinterpret_cast<uint32_t*>(ent48Bytes + 0x28) & 0x3C0u) != 0xC0u) {
            ent48 = nullptr;
        }

        bool playedSpecial = false;
        if (Core::StaticRef<int32_t>(0x010F8044) == 1 && ent48) {
            if (CallVMethod<uint8_t>(ent48, 74) != 0 &&
                (reinterpret_cast<uint8_t*>(ent48)[0x26C] & 4u) != 0u &&
                *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(ent48) + 0xB40) != nullptr) {
                void* veh = Core::Hook::CallMethod<void*>(0x00426AB0, ent48);
                if (*reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(veh) + 0x1354) == 1 && evType == 0x0F) {
                    Core::Hook::CallMethod<void>(
                        0x00A5AA70, pedBytes + 0x580, "SURPRISED", uint8_t(0), uint8_t(0),
                        0, -1, 0, 0, 1.0f, 0, 0);
                    playedSpecial = true;
                }
            }
        }

        if (!playedSpecial) {
            const char* speech = "SHIT";
            if (rndFloat < Core::StaticRef<float>(0x00D79274)) {
                speech = "SHOCKED";
            } else if (rndFloat < Core::StaticRef<float>(0x00D503BC)) {
                speech = "SURPRISED";
            }
            Core::Hook::CallMethod<void>(
                0x00A5AA70, pedBytes + 0x580, speech, uint8_t(0), uint8_t(0),
                0, -1, 0, 0, 1.0f, 0, 0);
        }
    }

    int32_t& durMs = *reinterpret_cast<int32_t*>(selfBytes + 0x70);
    if (durMs == 0) {
        uint32_t minSec = Core::Hook::Call<uint32_t>(0x00985A40, evType) / 1000u;
        uint32_t maxSec = Core::Hook::Call<uint32_t>(0x00985A60, evType) / 1000u;
        uint32_t r16 = static_cast<uint32_t>(Core::Hook::Call<int32_t>(0x00D0D21A)) & 0xFFFFu;
        int32_t sec = static_cast<int32_t>(
            static_cast<float>(r16) * Core::StaticRef<float>(0x00EBE1D8) * static_cast<float>(maxSec - minSec))
            + static_cast<int32_t>(minSec);
        durMs = sec * 1000;
    }

    if ((pedBytes[0x26C] & 4u) != 0u) {
        auto* pedTaskData = CallVMethod<uint8_t*>(ped, 52);
        pedTaskData[0x17C] = 1;
        return nullptr;
    }

    alignas(16) Vec4 targetPos{};
    Core::Hook::CallMethod<void>(0x009851E0, selfBytes + 0x20, &targetPos);
    Core::Hook::CallMethod<void>(0x0089D130, ped, &targetPos);

    void* t1Mem = TaskPoolAlloc();
    void* t1 = t1Mem
        ? Core::Hook::CallMethod<void*>(0x00A1D6B0, t1Mem, durMs, 0, 0, Core::StaticRef<float>(0x00D5829C))
        : nullptr;

    void* t2Mem = TaskPoolAlloc();
    void* t2 = t2Mem
        ? Core::Hook::CallMethod<void*>(0x0097F590, t2Mem, 0, Core::StaticRef<float>(0x00EBE144), 0, 0, 0, 0x15)
        : nullptr;

    void* seqMem = TaskPoolAlloc();
    if (!seqMem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00A1D830, seqMem, t1, t2, nullptr, 0.0f);
}

void* __fastcall Hook_CTaskComplexShockingEventWatch_ControlSubTask(void* self, void*, void* ped) {
    if (!ped) {
        return nullptr;
    }

    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    uint8_t b46 = selfBytes[0x46];
    void* ent48 = *reinterpret_cast<void**>(selfBytes + 0x48);

    bool valid = false;
    if (b46 != 0 && ent48 != nullptr) {
        valid = true;
    } else if (b46 == 0 && ent48 == nullptr) {
        float vx = *reinterpret_cast<float*>(selfBytes + 0x30);
        float vy = *reinterpret_cast<float*>(selfBytes + 0x34);
        float vz = *reinterpret_cast<float*>(selfBytes + 0x38);
        if ((vx * vx + vy * vy + vz * vz) > Core::StaticRef<float>(0x00DCE034)) {
            valid = true;
        }
    }

    if (!valid || Core::Hook::CallMethod<uint8_t>(0x00CC46A0, self, ped) == 0) {
        void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
        auto* subBytes = reinterpret_cast<uint8_t*>(subTask);
        if ((subBytes[0x0C] & 1u) == 0u) {
            if (CallVMethod<uint8_t>(subTask, 5, ped, 1, nullptr) != 0) {
                *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
            }
        }
        Core::Hook::CallMethod<void>(0x00CC4720, self, ped);
        return nullptr;
    }

    alignas(16) Vec4 targetPos{};
    Core::Hook::CallMethod<void>(0x009851E0, selfBytes + 0x20, &targetPos);
    Core::Hook::CallMethod<void>(0x0089D130, ped, &targetPos);

    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);
    auto* pedMat = *reinterpret_cast<float**>(pedBytes + 0x20);
    float dx = targetPos.x - pedMat[12];
    float dy = targetPos.y - pedMat[13];
    float lenSq = dx * dx + dy * dy;
    float invLen = (lenSq != 0.0f) ? (Core::StaticRef<float>(0x00D50398) / std::sqrt(lenSq)) : 0.0f;
    float nx = dx * invLen;
    float ny = dy * invLen;
    float dot = pedMat[4] * nx + pedMat[5] * ny;

    if (dot < Core::StaticRef<float>(0x00EBE688)) {
        auto* ent48Bytes = reinterpret_cast<uint8_t*>(ent48);
        if (ent48 && (*reinterpret_cast<uint32_t*>(ent48Bytes + 0x28) & 0x3C0u) == 0xC0u) {
            Core::Hook::CallMethod<void>(
                0x00959CC0, pedBytes + 0xBC0, "CTaskComplexShockingEventWatch",
                0, ent48, 0x64, 0x4B5, 0, 0, 0x1F4, 0x1F4, 1);
        } else {
            Core::Hook::CallMethod<void>(
                0x00959CC0, pedBytes + 0xBC0, "CTaskComplexShockingEventWatch",
                0, 0, 0x64, -1, &targetPos, 0, 0x1F4, 0x1F4, 1);
        }
    }

    int32_t evType = *reinterpret_cast<int32_t*>(selfBytes + 0x20);
    if (evType == 0x11 || evType == 0x12) {
        const char* cheer = (Core::Hook::CallMethod<uint8_t>(0x0089DE90, ped) != 0)
            ? "GANG_FIGHT_CHEER"
            : "FIGHT_CHEER";
        Core::Hook::CallMethod<void>(0x0089E010, ped, cheer, Core::StaticRef<float>(0x00DCE034), 0, 0);
        return *reinterpret_cast<void**>(selfBytes + 0x08);
    }

    if (evType <= 2) {
        return *reinterpret_cast<void**>(selfBytes + 0x08);
    }

    auto* targetPed = ent48;
    if (targetPed && (*reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(targetPed) + 0x28) & 0x3C0u) != 0xC0u) {
        targetPed = nullptr;
    }

    if (Core::StaticRef<int32_t>(0x010F8044) == 1 && targetPed) {
        if (CallVMethod<uint8_t>(targetPed, 74) != 0) {
            void* veh = Core::Hook::CallMethod<void*>(0x00426AB0, targetPed);
            if (veh && *reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(veh) + 0x1354) == 1 && evType == 0x0F) {
                Core::Hook::CallMethod<void>(0x004483E0, ped, "SURPRISED", 0, 0, 0, -1, 0, 0, 1.0f, 0);
                return *reinterpret_cast<void**>(selfBytes + 0x08);
            }
        }
    }

    int32_t r = Core::Hook::Call<int32_t>(0x00D0D21A);
    const char* react = (r < 0x3FFF) ? "SURPRISED" : "SHOCKED";
    Core::Hook::CallMethod<void>(0x0089E010, ped, react, Core::StaticRef<float>(0x00DCE034), 0, 0);
    return *reinterpret_cast<void**>(selfBytes + 0x08);
}

// ============================================================================
// CTaskComplexSitDownThenIdleThenStandUp (vt = 0x00D86DAC, type = 223)
// ============================================================================

void* __fastcall Hook_CTaskComplexSitDownThenIdleThenStandUp_ScalarDtor(void* self, void*, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00A229B0, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexSitDownThenIdleThenStandUp_Clone(void* self, void*) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    auto* src = reinterpret_cast<uint8_t*>(self);
    void* posPtr = (src[0x80] != 0) ? (src + 0x20) : nullptr;
    return Core::Hook::CallMethod<void*>(
        0x00A202C0, mem,
        *reinterpret_cast<int32_t*>(src + 0x34),
        *reinterpret_cast<int32_t*>(src + 0x38),
        posPtr,
        src + 0x74,
        *reinterpret_cast<void**>(src + 0x30),
        static_cast<uint32_t>(src[0x84]),
        *reinterpret_cast<int32_t*>(src + 0x6C),
        *reinterpret_cast<int32_t*>(src + 0x60),
        static_cast<uint32_t>(src[0x81]),
        *reinterpret_cast<int32_t*>(src + 0x68),
        *reinterpret_cast<int32_t*>(src + 0x64),
        static_cast<uint32_t>(src[0x83]));
}

int32_t __fastcall Hook_CTaskComplexSitDownThenIdleThenStandUp_GetTaskType(void*, void*) {
    return 223;
}

uint8_t __fastcall Hook_CTaskComplexSitDownThenIdleThenStandUp_MakeAbortable(void* self, void*, void* ped, int32_t priority, void* pEvent) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    auto* subBytes = reinterpret_cast<uint8_t*>(subTask);

    if (priority == 2) {
        if ((subBytes[0x0C] & 1u) == 0u) {
            if (CallVMethod<uint8_t>(subTask, 5, ped, 2, pEvent) == 0) {
                return 0;
            }
            *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
        }
        CallVMethod<void>(ped, 69, 1);
        Core::Hook::CallMethod<void>(0x00A488D0, ped, 0, 0);
        ReleaseSitPropFlag(self);
        return 1;
    }

    if (pEvent) {
        int32_t evType = CallVMethod<int32_t>(pEvent, 1);
        if (evType == 0x7B) {
            return 0;
        }
        if (evType == 0x83) {
            uint8_t ok = Core::Hook::CallMethod<uint8_t>(0x00438870, subTask, ped, priority, pEvent);
            if (ok != 0) {
                ReleaseSitPropFlag(self);
            }
            return ok;
        }
    }

    int32_t subType = CallVMethod<int32_t>(subTask, 3);
    if (subType != 0xDE && subType != 0xDC && subType != 0xDD) {
        if (Core::Hook::CallMethod<uint8_t>(0x00438870, subTask, ped, priority, pEvent) == 0) {
            return 0;
        }
        ReleaseSitPropFlag(self);
        CallVMethod<void>(ped, 69, 1);
        Core::Hook::CallMethod<void>(0x00A488D0, ped, 0, 0);
        return 1;
    }

    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);
    if (pEvent) {
        void* intel = *reinterpret_cast<void**>(pedBytes + 0x224);
        void* p20 = CallVMethod<void*>(intel, 8);
        void* evData = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(p20) + 0x08);
        if (!evData) {
            evData = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(p20) + 0x0C);
        }
        if (evData && Core::Hook::Call<uint8_t>(0x00C58E00, evData) != 0) {
            if (Core::Hook::CallMethod<uint8_t>(0x00438870, subTask, ped, 1, pEvent) == 0) {
                return 0;
            }
            ReleaseSitPropFlag(self);
            CallVMethod<void>(ped, 69, 1);
            Core::Hook::CallMethod<void>(0x00A488D0, ped, 0, 0);
            return 1;
        }
    }

    if (pedBytes[0xA70] == 1 && *reinterpret_cast<int32_t*>(*reinterpret_cast<uint8_t**>(pedBytes + 0x21C) + 0x12C) != 2) {
        if (CallVMethod<int32_t>(subTask, 3) != 0xDD) {
            return 0;
        }
        bool bChance = false;
        if (*reinterpret_cast<float*>(selfBytes + 0x78) > Core::StaticRef<float>(0x00D82338)) {
            if (Core::Hook::Call<float>(0x00438960, 0.0f, 1.0f) < Core::StaticRef<float>(0x00DC9290)) {
                bChance = true;
            }
        }
        if (selfBytes[0x87] != 0 && !bChance) {
            *reinterpret_cast<float*>(selfBytes + 0x78) = 0.0f;
            void* intel = *reinterpret_cast<void**>(pedBytes + 0x224);
            void* p20 = CallVMethod<void*>(intel, 8);
            void* p08 = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(p20) + 0x08);
            if (!p08 || CallVMethod<int32_t>(p08, 3) != 0x520) {
                Core::Hook::CallMethod<void>(0x00A68640, p20);
            }
            if (pEvent) {
                *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(pEvent) + 0x04) += 1u;
            }
            return 0;
        }

        if (*reinterpret_cast<int32_t*>(selfBytes + 0x38) == -1) {
            Core::Hook::CallMethod<void>(0x00A22A10, self, 0);
        }

        if (Core::Hook::CallMethod<uint8_t>(0x0089E450, ped) == 0 ||
            Core::Hook::CallMethod<uint8_t>(0x004267C0, pedBytes + 0x80) == 0 ||
            bChance ||
            selfBytes[0x88] != 0) {
            if (selfBytes[0x88] != 0) {
                if (!pEvent || CallVMethod<int32_t>(pEvent, 1) != 0x84 || *reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(pEvent) + 0x10) >= 0x1B) {
                    selfBytes[0x86] = 1;
                    *reinterpret_cast<int32_t*>(selfBytes + 0x60) = -1;
                    if (selfBytes[0x87] == 0) {
                        Core::Hook::CallMethod<void>(0x00A20C20, self);
                    }
                    *reinterpret_cast<float*>(selfBytes + 0x78) = 0.0f;
                }
                void* intel = *reinterpret_cast<void**>(pedBytes + 0x224);
                void* p20 = CallVMethod<void*>(intel, 8);
                void* p08 = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(p20) + 0x08);
                if (!p08 || CallVMethod<int32_t>(p08, 3) != 0x520) {
                    Core::Hook::CallMethod<void>(0x00A68640, p20);
                }
                if (pEvent) {
                    *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(pEvent) + 0x04) += 1u;
                }
                return 0;
            }
            *reinterpret_cast<int32_t*>(selfBytes + 0x60) = 2;
        } else {
            *reinterpret_cast<int32_t*>(selfBytes + 0x60) = 2;
        }
    } else {
        if (*reinterpret_cast<uint32_t*>(selfBytes + 0x70) > 0u) {
            return 0;
        }
        *reinterpret_cast<int32_t*>(selfBytes + 0x60) = 2;
    }

    Core::Hook::CallMethod<uint8_t>(0x00438870, subTask, ped, 0, pEvent);
    return 0;
}

void* __fastcall Hook_CTaskComplexSitDownThenIdleThenStandUp_CreateNextSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);
    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    int32_t subType = CallVMethod<int32_t>(subTask, 3);

    switch (subType) {
        case 0xCB:
        case 0x11D:
        case 0x1E7:
            if (selfBytes[0x82] == 0) {
                if (selfBytes[0x81] != 0) {
                    *reinterpret_cast<uint32_t*>(pedBytes + 0x29C) |= 2u;
                }
                break;
            }
            if (selfBytes[0x81] != 0) {
                void* ent30 = *reinterpret_cast<void**>(selfBytes + 0x30);
                if (ent30) {
                    Core::Hook::CallMethod<void>(
                        0x0089D950, ped, ent30, 0, 0x3505, selfBytes + 0x20,
                        *reinterpret_cast<float*>(selfBytes + 0x74), 0.0f);
                    Core::Hook::CallMethod<void>(0x00A488D0, ped, 0, 0);
                }
                *reinterpret_cast<uint32_t*>(pedBytes + 0x29C) |= 2u;
                return Core::Hook::CallMethod<void*>(0x00A25650, self, ped, 0xDD);
            }
            return Core::Hook::CallMethod<void*>(0x00A25650, self, ped, selfBytes[0x80] != 0 ? 0x11D : 0xDC);

        case 0xDC:
            *reinterpret_cast<uint32_t*>(selfBytes + 0x70) = 2;
            return Core::Hook::CallMethod<void*>(0x00A25650, self, ped, 0xDD);

        case 0xDD: {
            *reinterpret_cast<uint32_t*>(selfBytes + 0x70) = 1;
            if (*reinterpret_cast<int32_t*>(selfBytes + 0x38) == -1) {
                bool flag = (pedBytes[0xA70] != 1);
                if (!flag) {
                    void* curSub = *reinterpret_cast<void**>(selfBytes + 0x08);
                    if (CallVMethod<int32_t>(curSub, 3) == 0xDD) {
                        flag = (reinterpret_cast<uint8_t*>(curSub)[0x3E] != 0);
                    }
                }
                Core::Hook::CallMethod<void>(0x00A22A10, self, static_cast<uint32_t>(flag));
                if (*reinterpret_cast<int32_t*>(selfBytes + 0x38) == -1) {
                    *reinterpret_cast<int32_t*>(selfBytes + 0x60) = -1;
                    if (selfBytes[0x86] != 0) {
                        Core::Hook::CallMethod<void>(0x00A20C20, self);
                        auto* curSub = reinterpret_cast<uint8_t*>(*reinterpret_cast<void**>(selfBytes + 0x08));
                        *reinterpret_cast<int32_t*>(selfBytes + 0x68) = *reinterpret_cast<int32_t*>(curSub + 0x34);
                        *reinterpret_cast<int32_t*>(selfBytes + 0x64) = *reinterpret_cast<int32_t*>(curSub + 0x30);
                    }
                    void* res = Core::Hook::CallMethod<void*>(0x00A25650, self, ped, 0xDD);
                    *reinterpret_cast<uint32_t*>(selfBytes + 0x70) = 0;
                    return res;
                }
            }
            return Core::Hook::CallMethod<void*>(0x00A25650, self, ped, 0xDE);
        }

        case 0xDE:
            return Core::Hook::CallMethod<void*>(0x00A25650, self, ped, 0x516);

        case 0x2FB:
            return Core::Hook::CallMethod<void*>(0x00A25650, self, ped, 0x3A6);

        case 0x516:
            if (selfBytes[0x82] == 0) {
                break;
            }
            return Core::Hook::CallMethod<void*>(0x00A25650, self, ped, 0xDC);

        default:
            return nullptr;
    }

    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00A1D730, mem, 0x64, 0, 0, Core::StaticRef<float>(0x00D5829C));
}

void* __fastcall Hook_CTaskComplexSitDownThenIdleThenStandUp_CreateFirstSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    *reinterpret_cast<int32_t*>(selfBytes + 0x3C) = Core::Hook::Call<int32_t>(0x00A1E120, ped, *reinterpret_cast<int32_t*>(selfBytes + 0x34));

    if (selfBytes[0x84] != 0) {
        void* ent = Core::Hook::Call<void*>(0x00A22CD0, selfBytes + 0x20, self);
        *reinterpret_cast<void**>(selfBytes + 0x30) = ent;
        *reinterpret_cast<float*>(selfBytes + 0x20) = 0.0f;
        *reinterpret_cast<float*>(selfBytes + 0x24) = 0.0f;
        *reinterpret_cast<float*>(selfBytes + 0x28) = 0.0f;
        selfBytes[0x84] = 0;
    }

    void* ent30 = *reinterpret_cast<void**>(selfBytes + 0x30);
    if (ent30) {
        auto& gGuard = Core::StaticRef<uint32_t>(0x0164B010);
        auto& gOffX = Core::StaticRef<float>(0x0164B000);
        auto& gOffY = Core::StaticRef<float>(0x0164B004);
        auto& gOffZ = Core::StaticRef<float>(0x0164B008);
        if ((gGuard & 1u) == 0u) {
            gGuard |= 1u;
            gOffX = 0.0f;
            gOffY = 0.0f;
            gOffZ = Core::StaticRef<float>(0x00DCE030);
        }

        auto* pedPosSrc = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;
        alignas(16) Vec4 pedPos{ pedPosSrc[0], pedPosSrc[1], pedPosSrc[2], 0.0f };

        void* eff = nullptr;
        void* sub4 = *reinterpret_cast<void**>(selfBytes + 0x04);
        if (sub4 && CallVMethod<int32_t>(sub4, 3) == 0x15F) {
            eff = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(sub4) + 0x18);
        }
        if (!eff) {
            eff = Core::Hook::CallMethod<void*>(0x009E6E20, ent30, 0x11, &pedPos);
        }
        if (eff) {
            auto* effBytes = reinterpret_cast<uint8_t*>(eff);
            float* effMat = CallVMethod<float*>(eff, 21);
            float ex = *reinterpret_cast<float*>(effBytes + 0x04);
            float ey = *reinterpret_cast<float*>(effBytes + 0x08);
            float ez = *reinterpret_cast<float*>(effBytes + 0x0C);
            float heading = effMat[4];
            float s = std::sin(heading);
            float c = std::cos(heading);

            *reinterpret_cast<float*>(selfBytes + 0x20) += (gOffX * c - gOffY * s) + ex;
            *reinterpret_cast<float*>(selfBytes + 0x24) += (gOffY * c + gOffX * s) + ey;
            *reinterpret_cast<float*>(selfBytes + 0x28) += ez + gOffZ;
            *reinterpret_cast<float*>(selfBytes + 0x74) = heading;
        }
    }

    if (selfBytes[0x80] != 0) {
        int32_t seatType = *reinterpret_cast<int32_t*>(selfBytes + 0x34);
        if ((&Core::StaticRef<uint8_t>(0x01647710))[seatType] != 0 && selfBytes[0x81] == 0) {
            return Core::Hook::CallMethod<void*>(0x00A25650, self, ped, 0x11D);
        }
    }

    if (selfBytes[0x81] != 0) {
        *reinterpret_cast<uint32_t*>(pedBytes + 0x29C) |= 2u;
        if (ent30) {
            Core::Hook::CallMethod<void>(
                0x0089D950, ped, ent30, 0, 0x3505, selfBytes + 0x20,
                *reinterpret_cast<float*>(selfBytes + 0x74), 0.0f);
        } else {
            auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;
            Core::Hook::CallMethod<void>(0x0089D9C0, ped, 0x3505, pedPos, GetEntityHeading(ped), 0.0f);
        }
        Core::Hook::CallMethod<void>(0x00A488D0, ped, 0, 0);

        if (selfBytes[0x82] == 0) {
            int32_t entry = Core::Hook::CallMethod<int32_t>(0x00A66B40, self);
            int32_t animIdx = Core::Hook::CallMethod<int32_t>(0x0092F590, Core::StaticRef<void*>(0x01548F88), entry);
            int32_t modId = Core::StaticRef<int32_t>(0x00F27324);
            if (Core::Hook::Call<uint8_t>(0x00832DD0, animIdx, modId) == 0) {
                Core::Hook::Call<void>(0x00832C40, animIdx, modId, 8);
            } else {
                Core::Hook::Call<void>(0x008DA2A0, animIdx);
                selfBytes[0x82] = 1;
                int32_t e2 = Core::Hook::CallMethod<int32_t>(0x00A66B40, self);
                alignas(16) Vec4 tmpPos{};
                Core::Hook::Call<void>(0x00A20430, &tmpPos, 1, *reinterpret_cast<int32_t*>(selfBytes + 0x34), 0, e2);
                if (ent30) {
                    Core::Hook::CallMethod<void>(
                        0x0089D950, ped, ent30, 0, 0x3505, selfBytes + 0x20,
                        *reinterpret_cast<float*>(selfBytes + 0x74), 0.0f);
                    Core::Hook::CallMethod<void>(0x00A488D0, ped, 0, 0);
                }
                *reinterpret_cast<uint32_t*>(pedBytes + 0x29C) |= 2u;
                return Core::Hook::CallMethod<void*>(0x00A25650, self, ped, 0xDD);
            }
        }
    }

    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x0097F590, mem, 0, Core::StaticRef<float>(0x00EBDED4), 1, 0, 0, 0x0C);
}

void* __fastcall Hook_CTaskComplexSitDownThenIdleThenStandUp_ControlSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    int32_t subType = CallVMethod<int32_t>(subTask, 3);
    if (subType == 0xDE || subType == 0xDD || subType == 0xDC) {
        *reinterpret_cast<uint32_t*>(pedBytes + 0xBF0) |= 4u;
    }

    if (selfBytes[0x87] != 0) {
        float t = Core::StaticRef<float>(0x011DDE7C) + *reinterpret_cast<float*>(selfBytes + 0x78);
        float maxT = Core::StaticRef<float>(0x00DCE040);
        *reinterpret_cast<float*>(selfBytes + 0x78) = (t < maxT) ? t : maxT;
    }

    if (((*reinterpret_cast<uint32_t*>(selfBytes + 0x0C) >> 1) & 1u) != 0u) {
        auto* subBytes = reinterpret_cast<uint8_t*>(subTask);
        if ((subBytes[0x0C] & 1u) == 0u) {
            if (CallVMethod<uint8_t>(subTask, 5, ped, 2, nullptr) != 0) {
                *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
            }
        }
        return nullptr;
    }

    uint32_t& count70 = *reinterpret_cast<uint32_t*>(selfBytes + 0x70);
    if (count70 > 0u) {
        count70 -= 1u;
        if (count70 == 0u) {
            if (CallVMethod<int32_t>(subTask, 3) == 0xDD) {
                alignas(16) Vec4 localOff{};
                int32_t entry = Core::Hook::CallMethod<int32_t>(0x00A66B40, self);
                Core::Hook::Call<void>(
                    0x00A20430, &localOff, 1,
                    *reinterpret_cast<int32_t*>(selfBytes + 0x34),
                    *reinterpret_cast<int32_t*>(selfBytes + 0x38),
                    entry);
                float h = GetEntityHeading(ped);
                float s = std::sin(h);
                float c = std::cos(h);
                auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;
                alignas(16) Vec4 newPos{
                    pedPos[0] + (localOff.x * c - localOff.y * s),
                    pedPos[1] + (localOff.y * c + localOff.x * s),
                    pedPos[2] + localOff.z,
                    0.0f
                };
                CallVMethod<void>(ped, 31, &newPos, Core::StaticRef<float>(0x00EBE374), 1);

                if (*reinterpret_cast<int32_t*>(selfBytes + 0x38) == 0 && *reinterpret_cast<int32_t*>(selfBytes + 0x34) != 1) {
                    float curH = Core::Hook::CallMethod<float>(0x00441F30, ped) + Core::StaticRef<float>(0x00EBDFF0);
                    CallVMethod<void>(ped, 3, curH);
                    Core::Hook::CallMethod<void>(0x0089D0F0, ped, curH);
                    Core::Hook::CallMethod<void>(0x0089D110, ped, curH);
                }

                void* ent30 = *reinterpret_cast<void**>(selfBytes + 0x30);
                if (ent30) {
                    Core::Hook::CallMethod<void>(
                        0x0089D950, ped, ent30, 0, 0x3505, selfBytes + 0x20,
                        *reinterpret_cast<float*>(selfBytes + 0x74), 0.0f);
                } else {
                    float curH = Core::Hook::CallMethod<float>(0x00441F30, ped);
                    Core::Hook::CallMethod<void>(0x0089D9C0, ped, 0x3505, pedPos, curH, 0.0f);
                }
            } else {
                CallVMethod<void>(ped, 69, 1);
                Core::Hook::CallMethod<void>(0x00A488D0, ped, 0, 0);

                alignas(16) Vec4 localOff{};
                int32_t entry = Core::Hook::CallMethod<int32_t>(0x00A66B40, self);
                Core::Hook::Call<void>(
                    0x00A20430, &localOff, 0,
                    *reinterpret_cast<int32_t*>(selfBytes + 0x34),
                    *reinterpret_cast<int32_t*>(selfBytes + 0x38),
                    entry);

                auto* mat = *reinterpret_cast<float**>(pedBytes + 0x20);
                float wx = mat[0] * localOff.x + mat[4] * localOff.y + mat[8] * localOff.z;
                float wy = mat[1] * localOff.x + mat[5] * localOff.y + mat[9] * localOff.z;
                float wz = mat[2] * localOff.x + mat[6] * localOff.y + mat[10] * localOff.z;

                alignas(16) Vec4 diff{
                    mat[12] - wx,
                    mat[13] - wy,
                    mat[14] - wz,
                    localOff.w
                };
                std::memcpy(selfBytes + 0x40, &diff, sizeof(Vec4));
                std::memcpy(selfBytes + 0x50, &diff, sizeof(Vec4));

                alignas(16) Vec4 probePos = diff;
                if (Core::Hook::Call<uint8_t>(
                        0x00C8A150, &probePos, 0, 0, 0,
                        Core::StaticRef<float>(0x00DCAFF0), 0x0E, 0) != 0) {
                    std::memcpy(selfBytes + 0x50, &probePos, sizeof(Vec4));
                }

                alignas(16) Vec4 targetPos = diff;
                Core::Hook::CallMethod<void>(0x0089D9C0, ped, 0x1405, &targetPos, GetEntityHeading(ped), 0.0f);
                Core::Hook::CallMethod<void>(0x00A488D0, ped, 0, 0);
            }
        }
    } else {
        float h = GetEntityHeading(ped);
        Core::Hook::CallMethod<void>(0x0089D110, ped, h);
        void* curSub = *reinterpret_cast<void**>(selfBytes + 0x08);
        if (CallVMethod<int32_t>(curSub, 3) == 0xDE) {
            void* sub14 = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(curSub) + 0x14);
            if (sub14) {
                float blend = *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(sub14) + 0x4C);
                float invBlend = Core::StaticRef<float>(0x00D50398) - blend;
                alignas(16) Vec4 interpPos{};
                interpPos.x = *reinterpret_cast<float*>(selfBytes + 0x40) * invBlend + *reinterpret_cast<float*>(selfBytes + 0x50) * blend;
                interpPos.y = *reinterpret_cast<float*>(selfBytes + 0x44) * invBlend + *reinterpret_cast<float*>(selfBytes + 0x54) * blend;
                interpPos.z = *reinterpret_cast<float*>(selfBytes + 0x48) * invBlend + *reinterpret_cast<float*>(selfBytes + 0x58) * blend;
                Core::Hook::CallMethod<void>(0x0089D9C0, ped, 0x1405, &interpPos, GetEntityHeading(ped), 0.0f);
            }
        }
    }

    if (selfBytes[0x82] == 0) {
        int32_t entry = Core::Hook::CallMethod<int32_t>(0x00A66B40, self);
        int32_t animIdx = Core::Hook::CallMethod<int32_t>(0x0092F590, Core::StaticRef<void*>(0x01548F88), entry);
        int32_t modId = Core::StaticRef<int32_t>(0x00F27324);
        if (Core::Hook::Call<uint8_t>(0x00832DD0, animIdx, modId) == 0) {
            Core::Hook::Call<void>(0x00832C40, animIdx, modId, 8);
        } else {
            Core::Hook::Call<void>(0x008DA2A0, animIdx);
            selfBytes[0x82] = 1;
            int32_t e2 = Core::Hook::CallMethod<int32_t>(0x00A66B40, self);
            alignas(16) Vec4 tmpPos{};
            Core::Hook::Call<void>(0x00A20430, &tmpPos, 1, *reinterpret_cast<int32_t*>(selfBytes + 0x34), 0, e2);
        }
    }

    int32_t curSubType = CallVMethod<int32_t>(*reinterpret_cast<void**>(selfBytes + 0x08), 3);
    if ((curSubType == 0x123 || curSubType == 0xCB) && selfBytes[0x82] != 0) {
        void* curSub = *reinterpret_cast<void**>(selfBytes + 0x08);
        auto* curSubBytes = reinterpret_cast<uint8_t*>(curSub);
        if ((curSubBytes[0x0C] & 1u) == 0u) {
            if (CallVMethod<uint8_t>(curSub, 5, ped, 1, nullptr) != 0) {
                *reinterpret_cast<uint32_t*>(curSubBytes + 0x0C) |= 2u;
            }
        }
        return CallVMethod<void*>(self, 18, ped);
    }

    if (curSubType == 0x11D) {
        void* curSub = *reinterpret_cast<void**>(selfBytes + 0x08);
        void* sub14 = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(curSub) + 0x14);
        if (sub14 && CallVMethod<int32_t>(sub14, 3) == 0x3AE) {
            auto* intel = *reinterpret_cast<uint8_t**>(pedBytes + 0xA90);
            *reinterpret_cast<uint32_t*>(intel + 0x50) |= 0x80u;
            if (pedBytes[0xA70] == 1) {
                void* routeTask = Core::Hook::CallMethod<void*>(0x00A1D940, curSub, ped);
                if (routeTask && Core::Hook::CallMethod<int32_t>(0x009F0FD0, routeTask) == 2 &&
                    *reinterpret_cast<int8_t*>(reinterpret_cast<uint8_t*>(routeTask) + 0x9A) >= 2) {
                    if (Core::Hook::CallMethod<uint8_t>(0x00438870, *reinterpret_cast<void**>(selfBytes + 0x08), ped, 1, nullptr) != 0) {
                        return nullptr;
                    }
                }
            }
        }
    }

    if (*reinterpret_cast<void**>(selfBytes + 0x30) != nullptr) {
        void* curSub = *reinterpret_cast<void**>(selfBytes + 0x08);
        int32_t t = CallVMethod<int32_t>(curSub, 3);
        if (t == 0x11D) {
            alignas(16) Vec4 destPos{};
            float destH = 0.0f;
            Core::Hook::CallMethod<void>(0x00A20930, self, &destPos, &destH);
            Core::Hook::CallMethod<void>(0x00A1DAC0, *reinterpret_cast<void**>(selfBytes + 0x08), ped, &destPos, 0);
        } else if (t == 0x3A6) {
            alignas(16) Vec4 destPos{};
            float destH = 0.0f;
            Core::Hook::CallMethod<void>(0x00A20930, self, &destPos, &destH);
            auto* curSubBytes = reinterpret_cast<uint8_t*>(*reinterpret_cast<void**>(selfBytes + 0x08));
            std::memcpy(curSubBytes + 0xC0, &destPos, sizeof(Vec4));
            *reinterpret_cast<float*>(curSubBytes + 0xD8) = destH;
        }
    }

    return *reinterpret_cast<void**>(selfBytes + 0x08);
}

// ============================================================================
// CTaskComplexSitIdle (vt = 0x00D8675C, type = 221)
// ============================================================================

void* __fastcall Hook_CTaskComplexSitIdle_ScalarDtor(void* self, void*, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00A1DED0, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexSitIdle_Clone(void* self, void*) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    auto* src = reinterpret_cast<uint8_t*>(self);
    return Core::Hook::CallMethod<void*>(
        0x00A1DE60, mem,
        *reinterpret_cast<int32_t*>(src + 0x2C),
        *reinterpret_cast<int32_t*>(src + 0x14),
        *reinterpret_cast<int32_t*>(src + 0x18),
        -1, 0, 0);
}

int32_t __fastcall Hook_CTaskComplexSitIdle_GetTaskType(void*, void*) {
    return 221;
}

uint8_t __fastcall Hook_CTaskComplexSitIdle_MakeAbortable(void* self, void*, void* ped, int32_t priority, void* pEvent) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    if (priority == 2 || priority == 1) {
        void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
        auto* subBytes = reinterpret_cast<uint8_t*>(subTask);
        if ((subBytes[0x0C] & 1u) == 0u) {
            if (CallVMethod<uint8_t>(subTask, 5, ped, priority, pEvent) == 0) {
                goto check_parent_abort;
            }
            *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
        }
        void* prop1C = *reinterpret_cast<void**>(selfBytes + 0x1C);
        if (prop1C) {
            Core::Hook::CallMethod<void>(0x00A4DBC0, prop1C, Core::StaticRef<float>(0x00EBE00C));
            Core::Hook::CallMethod<void>(0x00A4C350, prop1C, self);
            *reinterpret_cast<void**>(selfBytes + 0x1C) = nullptr;
        }
        if (Core::Hook::CallMethod<uint8_t>(0x0094E7D0, pedBytes + 0xBC0) != 0) {
            Core::Hook::CallMethod<void>(0x00950200, pedBytes + 0xBC0, 0x2EE);
        }
        return 1;
    }

check_parent_abort:
    bool bSetFlag = false;
    void* intel = *reinterpret_cast<void**>(pedBytes + 0x224);
    void* p20 = CallVMethod<void*>(intel, 8);
    void* evObj = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(p20) + 0x0C);
    if (evObj && *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(p20) + 0x08) == nullptr) {
        int32_t evType = CallVMethod<int32_t>(evObj, 3);
        if (evType == 0x76C || evType == 0x142 || evType == 0x144) {
            void* parent = *reinterpret_cast<void**>(selfBytes + 0x04);
            if (parent && CallVMethod<int32_t>(parent, 3) == 0xDF) {
                Core::Hook::CallMethod<void>(0x00A25610, parent, 1, 0);
                if (*reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(parent) + 0x38) == -1) {
                    bSetFlag = true;
                }
                *reinterpret_cast<uint32_t*>(pedBytes + 0x26C) |= 0x80000000u;
                if (bSetFlag) {
                    if (pEvent) {
                        *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(pEvent) + 0x04) += 1u;
                    }
                    return 0;
                }
            }
        }
    }

    Core::Hook::CallMethod<void>(0x00A1DF10, self, 0);
    return 0;
}

void* __fastcall Hook_CTaskComplexSitIdle_CreateFirstSubTask(void*, void*, void*) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x0097F590, mem, 0, Core::StaticRef<float>(0x00EBDED4), 0, 0, 0, -1);
}

void* __fastcall Hook_CTaskComplexSitIdle_CreateNextSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    if (CallVMethod<uint8_t>(self, 21, ped) == 0) {
        if (selfBytes[0x3C] != 0 && selfBytes[0x3D] != 0) {
            void* mem = TaskPoolAlloc();
            if (mem) {
                return Core::Hook::CallMethod<void*>(0x00448570, mem, 0, 0);
            }
        } else {
            void* mem = TaskPoolAlloc();
            if (mem) {
                return Core::Hook::CallMethod<void*>(0x0097F590, mem, 0, Core::StaticRef<float>(0x00EBDED4), 0, 0, 0, 0x0C);
            }
        }
    }
    return nullptr;
}

void* __fastcall Hook_CTaskComplexSitIdle_ControlSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    if (CallVMethod<uint8_t>(self, 21, ped) != 0) {
        void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
        auto* subBytes = reinterpret_cast<uint8_t*>(subTask);
        if ((subBytes[0x0C] & 1u) == 0u) {
            if (CallVMethod<uint8_t>(subTask, 5, ped, 2, nullptr) == 0) {
                goto check_3c_3d;
            }
            *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
        }
        if (*reinterpret_cast<void**>(pedBytes + 0x2DC) != nullptr && *reinterpret_cast<int32_t*>(pedBytes + 0x380) == 3) {
            void* p2B0 = pedBytes + 0x2B0;
            void* obj = Core::Hook::CallMethod<void*>(0x009AB940, p2B0, ped, 1);
            if (obj) {
                auto* pedMat = *reinterpret_cast<float**>(pedBytes + 0x20);
                Core::Hook::CallMethod<void>(0x00A47750, obj, pedMat + 4);
            }
            Core::Hook::CallMethod<void>(0x009AA330, p2B0, 0x11, 0, 0, 0);
            *reinterpret_cast<int32_t*>(pedBytes + 0x380) = 0;
        }
        return nullptr;
    }

check_3c_3d:
    if (selfBytes[0x3C] != 0 && selfBytes[0x3D] != 0) {
        void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
        if (CallVMethod<int32_t>(subTask, 3) == 0x123) {
            if (Core::Hook::CallMethod<uint8_t>(0x00438870, subTask, ped, 2, nullptr) == 0) {
                return *reinterpret_cast<void**>(selfBytes + 0x08);
            }
            void* mem = TaskPoolAlloc();
            if (!mem) {
                return nullptr;
            }
            return Core::Hook::CallMethod<void*>(0x00448570, mem, 0, 0);
        }
    }

    if (selfBytes[0x3C] == 0 || selfBytes[0x3D] == 0) {
        void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
        if (CallVMethod<int32_t>(subTask, 3) == 0x119) {
            auto* subBytes = reinterpret_cast<uint8_t*>(subTask);
            if ((subBytes[0x0C] & 1u) == 0u) {
                if (CallVMethod<uint8_t>(subTask, 5, ped, 2, nullptr) == 0) {
                    return *reinterpret_cast<void**>(selfBytes + 0x08);
                }
                *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
            }
            void* mem = TaskPoolAlloc();
            if (!mem) {
                return nullptr;
            }
            return Core::Hook::CallMethod<void*>(0x0097F590, mem, 0, Core::StaticRef<float>(0x00EBDED4), 0, 0, 0, 0x0C);
        }
    }

    return *reinterpret_cast<void**>(selfBytes + 0x08);
}

uint8_t __fastcall Hook_CTaskComplexSitIdle_Slot21(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    if (*reinterpret_cast<void**>(selfBytes + 0x1C) != nullptr && selfBytes[0x39] == 0) {
        if (selfBytes[0x3A] != 0) {
            selfBytes[0x3A] = 0;
            selfBytes[0x39] = 1;
        }
    } else {
        Core::Hook::CallMethod<void>(0x00A200D0, self, ped);
    }

    if (*reinterpret_cast<int32_t*>(selfBytes + 0x2C) >= 0 && selfBytes[0x28] != 0) {
        auto curTime = Core::StaticRef<int32_t>(0x011DDE74);
        if (selfBytes[0x29] != 0) {
            *reinterpret_cast<int32_t*>(selfBytes + 0x20) = curTime;
            selfBytes[0x29] = 0;
        }
        int32_t endTime = *reinterpret_cast<int32_t*>(selfBytes + 0x24) + *reinterpret_cast<int32_t*>(selfBytes + 0x20);
        if (endTime <= curTime) {
            void* pBC0 = pedBytes + 0xBC0;
            if (Core::Hook::CallMethod<uint8_t>(0x0094E7D0, pBC0) != 0) {
                Core::Hook::CallMethod<void>(0x00950200, pBC0, 0x2EE);
            }
            return 1;
        }
    }

    uint16_t w1E2 = *reinterpret_cast<uint16_t*>(pedBytes + 0x1E2);
    uint8_t b1E2 = static_cast<uint8_t>(w1E2);
    if ((b1E2 & 0x0Fu) >= 2u && (b1E2 & 0x10u) == 0u) {
        auto* ent1BC = *reinterpret_cast<uint8_t**>(pedBytes + 0x1BC);
        if (!ent1BC) {
            CallVMethod<void>(ped, 69, 1);
            Core::Hook::CallMethod<void>(0x00A488D0, ped, 0, 0);
            Core::Hook::CallMethod<void>(0x00A1DF10, self, 0);
            selfBytes[0x3E] = 1;
            return 0;
        }

        auto* ptr38 = *reinterpret_cast<uint8_t**>(ent1BC + 0x38);
        bool stay = false;
        if (ptr38) {
            int32_t idx = *reinterpret_cast<uint16_t*>(ptr38 + 0x08);
            auto* objMgr = Core::StaticRef<uint8_t*>(0x01666880);
            int32_t limit = *reinterpret_cast<uint16_t*>(objMgr + 0x26);
            if (idx >= 0 && idx < limit) {
                auto* table70 = *reinterpret_cast<uint8_t**>(objMgr + 0x70);
                if ((table70[idx * 8 + 4] & 3u) == 0u) {
                    alignas(16) Vec4 vel{};
                    float* v = CallVMethod<float*>(ent1BC, 59, &vel);
                    float speedSq = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
                    if (speedSq > Core::StaticRef<float>(0x00D50964)) {
                        Core::Hook::CallMethod<void>(0x00A1DF10, self, 0);
                        return 0;
                    }
                    stay = true;
                }
            }
        }

        if (!stay) {
            auto* mat = *reinterpret_cast<float**>(ent1BC + 0x20);
            if (!mat) {
                Core::Hook::CallMethod<void>(0x009EA460, ent1BC);
                mat = *reinterpret_cast<float**>(ent1BC + 0x20);
                Core::Hook::CallMethod<void>(0x009E9440, ent1BC + 0x10, mat);
                mat = *reinterpret_cast<float**>(ent1BC + 0x20);
            }
            bool tipped = (Core::StaticRef<float>(0x00D86454) > mat[10]);
            if (!tipped) {
                void* pA0 = CallVMethod<void*>(ent1BC, 40);
                if (!pA0 || Core::Hook::CallMethod<uint8_t>(0x00517A20, pA0) == 0) {
                    return 0;
                }
            }
            Core::Hook::CallMethod<void>(0x00A1DF10, self, 0);
            selfBytes[0x3E] = 1;
        }
    }

    return 0;
}

// ============================================================================
// CTaskComplexStandGuard (vt = 0x00D8E58C, type = 1933)
// ============================================================================

void* __fastcall Hook_CTaskComplexStandGuard_ScalarDtor(void* self, void*, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00A76AC0, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexStandGuard_Clone(void* self, void*) {
    auto* src = reinterpret_cast<uint8_t*>(self);
    alignas(16) Vec4 pos{};
    pos.x = *reinterpret_cast<float*>(src + 0x20);
    pos.y = *reinterpret_cast<float*>(src + 0x24);
    pos.z = *reinterpret_cast<float*>(src + 0x28);

    float f60 = *reinterpret_cast<float*>(src + 0x60);
    float f68 = *reinterpret_cast<float*>(src + 0x68);
    float f74 = *reinterpret_cast<float*>(src + 0x74);
    int32_t raw90 = *reinterpret_cast<int32_t*>(src + 0x90);
    int32_t s3 = static_cast<int32_t>(static_cast<uint32_t>(raw90) << 29) >> 29;

    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00A7B950, mem, &pos, f60, f68, s3, f74);
}

int32_t __fastcall Hook_CTaskComplexStandGuard_GetTaskType(void*, void*) {
    return 1933;
}

uint8_t __fastcall Hook_CTaskComplexStandGuard_MakeAbortable(void* self, void*, void* ped, int32_t priority, void* pEvent) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    auto* subBytes = reinterpret_cast<uint8_t*>(subTask);
    if ((subBytes[0x0C] & 1u) == 0u) {
        if (CallVMethod<uint8_t>(subTask, 5, ped, priority, pEvent) == 0) {
            return 0;
        }
        *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
    }

    if (*reinterpret_cast<void**>(pedBytes + 0xD78) != nullptr) {
        *reinterpret_cast<uint32_t*>(pedBytes + 0x26C) &= ~0x800u;
        Core::Hook::CallMethod<void>(0x0089DC70, ped);
    }
    return 1;
}

void* __fastcall Hook_CTaskComplexStandGuard_CreateNextSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    if (CallVMethod<int32_t>(subTask, 3) != 0x11D) {
        return nullptr;
    }

    void* sub14 = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(subTask) + 0x14);
    int32_t innerType = sub14 ? CallVMethod<int32_t>(sub14, 3) : 0xC8;

    if (innerType == 0x11A) {
        *reinterpret_cast<uint16_t*>(selfBytes + 0x88) = 0x11A;
        float r6C = *reinterpret_cast<float*>(selfBytes + 0x6C);
        if (Core::Hook::CallMethod<uint8_t>(0x00A7BAD0, self, selfBytes + 0x20, r6C, ped) != 0) {
            if (Core::Hook::CallMethod<uint8_t>(0x00A7BB40, self, ped) != 0) {
                return Core::Hook::CallMethod<void*>(0x00A895B0, self, 0x3AE, ped);
            }
            int32_t raw90 = *reinterpret_cast<int32_t*>(selfBytes + 0x90);
            int32_t mode = static_cast<int32_t>(static_cast<uint32_t>(raw90) << 29) >> 29;
            selfBytes[0x94] |= 1u;
            if (mode == 1 || mode == 2) {
                int32_t lo = (selfBytes[0x94] & 1u) ? *reinterpret_cast<int16_t*>(selfBytes + 0x80)
                                                    : *reinterpret_cast<int16_t*>(selfBytes + 0x7C);
                int32_t hi = (selfBytes[0x94] & 1u) ? *reinterpret_cast<int16_t*>(selfBytes + 0x82)
                                                    : *reinterpret_cast<int16_t*>(selfBytes + 0x7E);
                *reinterpret_cast<int16_t*>(selfBytes + 0x78) =
                    static_cast<int16_t>(Core::Hook::Call<int32_t>(0x00401950, lo, hi));
            } else {
                *reinterpret_cast<int16_t*>(selfBytes + 0x78) = 0;
            }
            return Core::Hook::CallMethod<void*>(0x00A895B0, self, 0xCB, ped);
        } else {
            float p70 = *reinterpret_cast<float*>(selfBytes + 0x70);
            float rnd = Core::Hook::Call<float>(0x00438960, 0.0f, 1.0f);
            if (rnd <= p70) {
                Core::Hook::CallMethod<void>(0x00A7BDD0, self, ped);
                return Core::Hook::CallMethod<void*>(0x00A895B0, self, 0x3AE, ped);
            }
            float newP70 = p70 + Core::StaticRef<float>(0x00DCE034);
            float cap = Core::StaticRef<float>(0x00D50398);
            *reinterpret_cast<float*>(selfBytes + 0x70) = (newP70 <= cap) ? newP70 : cap;
            if (Core::Hook::CallMethod<uint8_t>(0x00A7BB40, self, ped) != 0) {
                return Core::Hook::CallMethod<void*>(0x00A895B0, self, 0x3AE, ped);
            }
            Core::Hook::CallMethod<void>(0x00A7BDD0, self, ped);
            return Core::Hook::CallMethod<void*>(0x00A895B0, self, 0x3AE, ped);
        }
    } else if (innerType == 0x386) {
        *reinterpret_cast<uint16_t*>(selfBytes + 0x88) = 0x386;
        int32_t raw90 = *reinterpret_cast<int32_t*>(selfBytes + 0x90);
        int32_t mode = static_cast<int32_t>(static_cast<uint32_t>(raw90) << 29) >> 29;
        if (mode == 1 || mode == 2) {
            int32_t lo = (selfBytes[0x94] & 1u) ? *reinterpret_cast<int16_t*>(selfBytes + 0x80)
                                                : *reinterpret_cast<int16_t*>(selfBytes + 0x7C);
            int32_t hi = (selfBytes[0x94] & 1u) ? *reinterpret_cast<int16_t*>(selfBytes + 0x82)
                                                : *reinterpret_cast<int16_t*>(selfBytes + 0x7E);
            *reinterpret_cast<int16_t*>(selfBytes + 0x78) =
                static_cast<int16_t>(Core::Hook::Call<int32_t>(0x00401950, lo, hi));
        } else {
            *reinterpret_cast<int16_t*>(selfBytes + 0x78) = 0;
        }
        return Core::Hook::CallMethod<void*>(0x00A895B0, self, 0x11A, ped);
    } else if (innerType == 0x3AE) {
        *reinterpret_cast<uint16_t*>(selfBytes + 0x88) = 0x3AE;
        return Core::Hook::CallMethod<void*>(0x00A895B0, self, 0x386, ped);
    }

    return nullptr;
}

void* __fastcall Hook_CTaskComplexStandGuard_CreateFirstSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    uint8_t iq = Core::Hook::CallMethod<uint8_t>(0x0089C780, ped);
    selfBytes[0x8C] = (selfBytes[0x8C] & ~1u) | (iq & 1u);
    selfBytes[0x94] |= 1u;

    float r6C = *reinterpret_cast<float*>(selfBytes + 0x6C);
    float r68 = *reinterpret_cast<float*>(selfBytes + 0x68);
    *reinterpret_cast<uint16_t*>(selfBytes + 0x84) = 3;
    if (r6C > r68) {
        *reinterpret_cast<uint32_t*>(selfBytes + 0x90) &= ~7u;
        *reinterpret_cast<float*>(selfBytes + 0x68) = r6C;
    }

    int32_t raw90 = *reinterpret_cast<int32_t*>(selfBytes + 0x90);
    int32_t mode = static_cast<int32_t>(static_cast<uint32_t>(raw90) << 29) >> 29;
    float radius = (mode == 1 || mode == 2) ? r6C : *reinterpret_cast<float*>(selfBytes + 0x68);

    if (Core::Hook::CallMethod<uint8_t>(0x00A7BAD0, self, selfBytes + 0x20, radius, ped) != 0) {
        return Core::Hook::CallMethod<void*>(0x00A895B0, self, 0x386, ped);
    }
    return Core::Hook::CallMethod<void*>(0x00A895B0, self, 0x3AE, ped);
}

void* __fastcall Hook_CTaskComplexStandGuard_ControlSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    float& timer74 = *reinterpret_cast<float*>(selfBytes + 0x74);
    if (timer74 > 0.0f) {
        timer74 -= Core::StaticRef<float>(0x011DDE7C);
        if (timer74 <= 0.0f) {
            void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
            auto* subBytes = reinterpret_cast<uint8_t*>(subTask);
            bool aborted = false;
            if ((subBytes[0x0C] & 1u) != 0u) {
                aborted = true;
            } else if (CallVMethod<uint8_t>(subTask, 5, ped, 1, nullptr) != 0) {
                *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
                aborted = true;
            }
            if (aborted) {
                if (*reinterpret_cast<void**>(pedBytes + 0xD78) != nullptr) {
                    Core::Hook::CallMethod<void>(0x0089DC70, ped);
                }
                return nullptr;
            }
            timer74 = Core::StaticRef<float>(0x00D58488);
        }
    }

    *reinterpret_cast<uint32_t*>(pedBytes + 0x29C) |= 0x10000000u;

    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    if (CallVMethod<int32_t>(subTask, 3) != 0x11D) {
        return *reinterpret_cast<void**>(selfBytes + 0x08);
    }

    void* sub14 = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(subTask) + 0x14);
    int32_t innerType = sub14 ? CallVMethod<int32_t>(sub14, 3) : 0xC8;

    if (innerType == 0x11A) {
        int32_t raw90 = *reinterpret_cast<int32_t*>(selfBytes + 0x90);
        int32_t mode = static_cast<int32_t>(static_cast<uint32_t>(raw90) << 29) >> 29;
        float radius = (mode == 1 || mode == 2) ? *reinterpret_cast<float*>(selfBytes + 0x6C)
                                                : *reinterpret_cast<float*>(selfBytes + 0x68);
        float dx = *reinterpret_cast<float*>(selfBytes + 0x40) - *reinterpret_cast<float*>(selfBytes + 0x50);
        float dy = *reinterpret_cast<float*>(selfBytes + 0x44) - *reinterpret_cast<float*>(selfBytes + 0x54);
        float dz = *reinterpret_cast<float*>(selfBytes + 0x48) - *reinterpret_cast<float*>(selfBytes + 0x58);

        if (Core::Hook::CallMethod<uint8_t>(0x00A7BAD0, self, selfBytes + 0x40, radius, ped) == 0) {
            float distSq = dx * dx + dy * dy + dz * dz;
            if (distSq <= Core::StaticRef<float>(0x00D8F340)) {
                if (Core::Hook::CallMethod<uint8_t>(0x00A7BAD0, self, selfBytes + 0x40, Core::StaticRef<float>(0x00EBDFB4), ped) != 0) {
                    auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;
                    std::memcpy(selfBytes + 0x40, pedPos, sizeof(Vec4));
                    if (Core::Hook::CallMethod<uint8_t>(0x00438870, *reinterpret_cast<void**>(selfBytes + 0x08), ped, 1, nullptr) != 0) {
                        Core::Hook::CallMethod<void>(0x00A7BB40, self, ped);
                        *reinterpret_cast<uint16_t*>(selfBytes + 0x88) = 0x11A;
                        return Core::Hook::CallMethod<void*>(0x00A895B0, self, 0x11A, ped);
                    }
                } else {
                    if (Core::Hook::CallMethod<uint8_t>(0x00438870, *reinterpret_cast<void**>(selfBytes + 0x08), ped, 1, nullptr) != 0) {
                        Core::Hook::CallMethod<void>(0x00A7BB40, self, ped);
                        *reinterpret_cast<uint16_t*>(selfBytes + 0x88) = 0x11A;
                        return Core::Hook::CallMethod<void*>(0x00A895B0, self, 0x3AE, ped);
                    }
                }
            } else {
                if (Core::Hook::CallMethod<uint8_t>(0x00438870, *reinterpret_cast<void**>(selfBytes + 0x08), ped, 1, nullptr) != 0) {
                    *reinterpret_cast<uint16_t*>(selfBytes + 0x88) = 0x11A;
                    return Core::Hook::CallMethod<void*>(0x00A895B0, self, 0x3AE, ped);
                }
            }
        }
        std::memcpy(selfBytes + 0x50, selfBytes + 0x40, sizeof(Vec4));
        return *reinterpret_cast<void**>(selfBytes + 0x08);
    }

    if (innerType == 0x11B) {
        if (Core::Hook::CallMethod<uint8_t>(0x00438870, *reinterpret_cast<void**>(selfBytes + 0x08), ped, 1, nullptr) != 0) {
            *reinterpret_cast<uint16_t*>(selfBytes + 0x88) = 0x11B;
            return Core::Hook::CallMethod<void*>(0x00A895B0, self, 0x11A, ped);
        }
        return *reinterpret_cast<void**>(selfBytes + 0x08);
    }

    if (innerType == 0x386) {
        auto* found = reinterpret_cast<float*>(Core::Hook::CallMethod<void*>(0x00A1D940, subTask, ped));
        float targetY = Core::StaticRef<float>(0x00D50398);
        float targetZ = Core::StaticRef<float>(0x00D529C4);
        bool use64 = ((*reinterpret_cast<uint32_t*>(selfBytes + 0x90) & 7u) != 0u && (selfBytes[0x94] & 1u) == 0u);
        float targetX = use64 ? *reinterpret_cast<float*>(selfBytes + 0x64) : *reinterpret_cast<float*>(selfBytes + 0x60);

        if (found) {
            if (found[8] != targetX || found[9] != targetY || found[10] != targetZ) {
                found[8] = targetX;
                found[9] = targetY;
                found[10] = targetZ;
            }
        }
        auto* innerBytes = reinterpret_cast<float*>(*reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(*reinterpret_cast<void**>(selfBytes + 0x08)) + 0x14));
        if (innerBytes[8] != targetX || innerBytes[9] != targetY || innerBytes[10] != targetZ) {
            innerBytes[8] = targetX;
            innerBytes[9] = targetY;
            innerBytes[10] = targetZ;
        }
        return *reinterpret_cast<void**>(selfBytes + 0x08);
    }

    if (innerType == 0x3AE) {
        auto* intel = *reinterpret_cast<uint8_t**>(pedBytes + 0x224);
        void* nav = Core::Hook::CallMethod<void*>(0x009E56A0, intel + 0x44, 1, 0x3AE);
        if (nav && Core::Hook::CallMethod<int32_t>(0x009F0FD0, nav) != 2) {
            return *reinterpret_cast<void**>(selfBytes + 0x08);
        }

        if ((*reinterpret_cast<uint32_t*>(selfBytes + 0x90) & 7u) != 0u) {
            int32_t state86 = *reinterpret_cast<int16_t*>(selfBytes + 0x86);
            if (state86 <= 5) {
                if (Core::Hook::CallMethod<uint8_t>(0x00438870, *reinterpret_cast<void**>(selfBytes + 0x08), ped, 1, nullptr) != 0) {
                    if (Core::Hook::CallMethod<uint8_t>(0x00A7BB40, self, ped) != 0) {
                        *reinterpret_cast<uint16_t*>(selfBytes + 0x88) = 0x3AE;
                        return Core::Hook::CallMethod<void*>(0x00A895B0, self, 0x3AE, ped);
                    }
                    Core::Hook::CallMethod<void>(0x00A7BDD0, self, ped);
                    *reinterpret_cast<uint16_t*>(selfBytes + 0x88) = 0x3AE;
                    return Core::Hook::CallMethod<void*>(0x00A895B0, self, 0x3AE, ped);
                }
            } else if (state86 == 6) {
                if (Core::Hook::CallMethod<uint8_t>(0x00438870, *reinterpret_cast<void**>(selfBytes + 0x08), ped, 1, nullptr) != 0) {
                    Core::Hook::CallMethod<void>(0x00A7BDD0, self, ped);
                    *reinterpret_cast<uint16_t*>(selfBytes + 0x88) = 0x3AE;
                    return Core::Hook::CallMethod<void*>(0x00A895B0, self, 0x3AE, ped);
                }
            } else {
                if (Core::Hook::CallMethod<uint8_t>(0x00438870, *reinterpret_cast<void**>(selfBytes + 0x08), ped, 1, nullptr) != 0) {
                    int32_t lo = (selfBytes[0x94] & 1u) ? *reinterpret_cast<int16_t*>(selfBytes + 0x80)
                                                        : *reinterpret_cast<int16_t*>(selfBytes + 0x7C);
                    int32_t hi = (selfBytes[0x94] & 1u) ? *reinterpret_cast<int16_t*>(selfBytes + 0x82)
                                                        : *reinterpret_cast<int16_t*>(selfBytes + 0x7E);
                    *reinterpret_cast<int16_t*>(selfBytes + 0x78) =
                        static_cast<int16_t>(Core::Hook::Call<int32_t>(0x00401950, lo, hi));
                    *reinterpret_cast<uint16_t*>(selfBytes + 0x88) = 0x3AE;
                    return Core::Hook::CallMethod<void*>(0x00A895B0, self, 0x11A, ped);
                }
            }
        }
    }

    return *reinterpret_cast<void**>(selfBytes + 0x08);
}

void* __fastcall Hook_CTaskComplexStandGuard_Slot21(void*, void*, void* ped) {
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);
    if (*reinterpret_cast<void**>(pedBytes + 0xD78) != nullptr) {
        Core::Hook::CallMethod<void>(0x0089DC70, ped);
    }
    *reinterpret_cast<uint32_t*>(pedBytes + 0x29C) &= ~0x10000000u;
    return nullptr;
}

// ============================================================================
// CTaskComplexStationaryScenario (vt = 0x00D6F27C, type = 350)
// ============================================================================

void* __fastcall Hook_CTaskComplexStationaryScenario_ScalarDtor(void* self, void*, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x008F67E0, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexStationaryScenario_Clone(void* self, void*) {
    auto* src = reinterpret_cast<uint8_t*>(self);
    void* mem = TaskPoolAlloc();
    void* cloned = nullptr;
    if (mem) {
        cloned = Core::Hook::CallMethod<void*>(
            0x008F8790, mem,
            *reinterpret_cast<int32_t*>(src + 0x14),
            *reinterpret_cast<void**>(src + 0x18),
            *reinterpret_cast<void**>(src + 0x1C),
            static_cast<uint32_t>(src[0x24]),
            static_cast<uint32_t>(src[0x59]),
            static_cast<uint32_t>(src[0x65]));
    }
    if (src[0x58] != 0) {
        Core::Hook::CallMethod<void>(0x008F6AB0, cloned, src + 0x30, *reinterpret_cast<float*>(src + 0x50));
    }
    *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(cloned) + 0x5C) = *reinterpret_cast<float*>(src + 0x5C);
    return cloned;
}

int32_t __fastcall Hook_CTaskComplexStationaryScenario_GetTaskType(void*, void*) {
    return 350;
}

uint8_t __fastcall Hook_CTaskComplexStationaryScenario_MakeAbortable(void* self, void*, void* ped, int32_t priority, void* pEvent) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);
    int32_t scenType = *reinterpret_cast<int32_t*>(selfBytes + 0x14);
    bool bCond8 = false;

    if ((scenType == 0x39 || scenType == 0x46 || scenType == 0x45) && priority != 2) {
        auto* intel = *reinterpret_cast<void**>(pedBytes + 0x224);
        auto* p20 = reinterpret_cast<uint8_t*>(CallVMethod<void*>(intel, 8));
        void* evData = *reinterpret_cast<void**>(p20 + 0x08);
        if (!evData) {
            evData = *reinterpret_cast<void**>(p20 + 0x0C);
        }
        if (evData && Core::Hook::Call<uint8_t>(0x00C58E00, evData) != 0) {
            bCond8 = true;
        }

        if (pEvent) {
            int32_t evType = CallVMethod<int32_t>(pEvent, 1);
            if (evType == 0x83 || evType == 0x7F) {
                goto continue_abort_check;
            }
        }

        if (!bCond8) {
            bool is7B = (pEvent && CallVMethod<int32_t>(pEvent, 1) == 0x7B);
            if (!is7B && scenType == 0x45) {
                void* pD0 = CallVMethod<void*>(ped, 52);
                Core::Hook::CallMethod<void>(0x00A666E0, pD0, *reinterpret_cast<void**>(selfBytes + 0x18));
                selfBytes[0x64] = 1;
            }
            return 0;
        }
    }

continue_abort_check:
    auto* ent1C = reinterpret_cast<uint8_t*>(*reinterpret_cast<void**>(selfBytes + 0x1C));
    if (ent1C && (*reinterpret_cast<uint32_t*>(ent1C + 0x28) & 0x3C0u) == 0x80u && pEvent) {
        int32_t evType = CallVMethod<int32_t>(pEvent, 1);
        if (evType == 0x0C || evType == 2 || evType == 3) {
            return 0;
        }
        if (evType == 0x84 && *reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(pEvent) + 0x10) == 0x0F) {
            auto* intel = *reinterpret_cast<void**>(pedBytes + 0x224);
            auto* p20 = reinterpret_cast<uint8_t*>(CallVMethod<void*>(intel, 8));
            if (*reinterpret_cast<void**>(p20 + 0x08) == nullptr) {
                *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(pEvent) + 0x04) += 1u;
                return 0;
            }
            Core::Hook::CallMethod<void>(0x00A68640, p20);
        }
        if (CallVMethod<int32_t>(pEvent, 1) == 0x7F &&
            (*reinterpret_cast<uint32_t*>(pedBytes + 0x270) & 0x4000u) == 0u &&
            *reinterpret_cast<void**>(ent1C + 0xFA0) == nullptr) {
            Core::Hook::Call<void>(0x008F55C0, scenType, ent1C);
        }
    }

    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    auto* subBytes = reinterpret_cast<uint8_t*>(subTask);
    if ((subBytes[0x0C] & 1u) == 0u) {
        if (CallVMethod<uint8_t>(subTask, 5, ped, priority, pEvent) == 0) {
            return 0;
        }
        *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
    }

    if (pEvent && CallVMethod<int32_t>(pEvent, 1) == 0x84 &&
        *reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(pEvent) + 0x10) >= 0x10 &&
        reinterpret_cast<uint8_t*>(pEvent)[0x0C] >= 3u) {
        selfBytes[0x66] = 1;
    }

    if (scenType == 0x2B || scenType == 0x45) {
        selfBytes[0x66] = 1;
    }

    if (scenType == 0x2B) {
        bool isPri2 = (priority == 2);
        bool isTask16B = false;
        if (pEvent && CallVMethod<int32_t>(pEvent, 1) == 0x78) {
            void* evTask = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(pEvent) + 0x10);
            if (evTask && CallVMethod<int32_t>(evTask, 3) == 0x16B) {
                isTask16B = true;
            }
        }
        if (!isPri2 && !isTask16B) {
            Core::Hook::CallMethod<void>(0x009ABFD0, pedBytes + 0x2B0, ped, 0x2E, 1);
        }
    }

    if (scenType == 0x39) {
        CallVMethod<void>(ped, 69, 1);
    }

    if (scenType == 0x46) {
        CallVMethod<void>(ped, 61, 0.0f, 0);
        CallVMethod<void>(ped, 69, 1);
    }

    if (pEvent) {
        void* pD0 = CallVMethod<void*>(ped, 52);
        Core::Hook::CallMethod<void>(0x00A666E0, pD0, *reinterpret_cast<void**>(selfBytes + 0x18));
    }

    return 1;
}

float __fastcall Hook_CTaskComplexStationaryScenario_Slot6(void* self, void*, void*) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    if (((*reinterpret_cast<uint32_t*>(selfBytes + 0x0C) >> 1) & 1u) != 0u) {
        return Core::StaticRef<float>(0x00D5A154);
    }
    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    if (subTask && CallVMethod<int32_t>(subTask, 3) == 0x123) {
        if (selfBytes[0x20] == 0 || *reinterpret_cast<void**>(selfBytes + 0x1C) != nullptr) {
            return Core::StaticRef<float>(0x00D5A154);
        }
    }
    return Core::StaticRef<float>(0x00EBDED4);
}

void* __fastcall Hook_CTaskComplexStationaryScenario_CreateNextSubTask(void* self, void*, void*) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    if (selfBytes[0x20] != 0 && *reinterpret_cast<void**>(selfBytes + 0x1C) == nullptr) {
        return nullptr;
    }
    int32_t& state54 = *reinterpret_cast<int32_t*>(selfBytes + 0x54);
    if (state54 == 2) {
        return nullptr;
    }
    state54 = 0;

    if (selfBytes[0x24] != 0) {
        float dur = (*reinterpret_cast<int32_t*>(selfBytes + 0x14) == 0x35)
            ? 0.0f
            : Core::StaticRef<float>(0x00EBDED4);
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(
            0x0097F590, mem, 0, dur, static_cast<uint32_t>(selfBytes[0x65]), 0, 0, 0x0C);
    }

    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00448570, mem, 0, 0);
}

void* __fastcall Hook_CTaskComplexStationaryScenario_CreateFirstSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);
    int32_t scenType = *reinterpret_cast<int32_t*>(selfBytes + 0x14);

    if (scenType == 0x39) {
        auto* mat = *reinterpret_cast<float**>(pedBytes + 0x20);
        float h = mat ? std::atan2(-mat[4], mat[5]) : *reinterpret_cast<float*>(pedBytes + 0x1C);
        Core::Hook::CallMethod<void>(0x0089D9C0, ped, 0x1505, mat + 12, h, 0.0f);
    }

    if (scenType == 0x46) {
        CallVMethod<void>(ped, 61, Core::StaticRef<float>(0x00D6F684), 0);
        *reinterpret_cast<uint32_t*>(pedBytes + 0x260) |= 0x08000000u;
        auto* pt18 = *reinterpret_cast<float**>(selfBytes + 0x18);
        void* ent1C = *reinterpret_cast<void**>(selfBytes + 0x1C);
        if (pt18 && ent1C) {
            alignas(16) Vec4 v{ pt18[1], pt18[2], pt18[3], 0.0f };
            Core::Hook::CallMethod<void>(
                0x0089D950, ped, ent1C, 0, 0x1505, &v,
                Core::StaticRef<float>(0x00EBE050), 0.0f);
        }
    }

    if (selfBytes[0x58] == 0) {
        auto* info = reinterpret_cast<uint8_t*>(Core::Hook::Call<void*>(0x008F4570, scenType));
        void* pt18 = *reinterpret_cast<void**>(selfBytes + 0x18);
        float targetHeading = 0.0f;

        if (pt18 && info && (*reinterpret_cast<int32_t*>(info + 0x14) == 0 || *reinterpret_cast<int32_t*>(info + 0x14) == 1)) {
            alignas(16) Vec4 tmpPos{};
            float* outPos = Core::Hook::CallMethod<float*>(0x00BBDF20, pt18, &tmpPos, *reinterpret_cast<void**>(selfBytes + 0x1C));
            std::memcpy(selfBytes + 0x30, outPos, sizeof(Vec4));

            alignas(16) Vec4 tmpDir{};
            void* dirRet = CallVMethod<void*>(pt18, 21);
            Core::Hook::CallMethod<void>(0x00BBE010, dirRet, &tmpDir, *reinterpret_cast<void**>(selfBytes + 0x1C));
            targetHeading = std::atan2(-tmpDir.x, tmpDir.y);
        } else {
            auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;
            std::memcpy(selfBytes + 0x30, pedPos, sizeof(Vec4));
            targetHeading = GetEntityHeading(ped);
        }

        *reinterpret_cast<float*>(selfBytes + 0x50) = targetHeading;
        void* ent1C = *reinterpret_cast<void**>(selfBytes + 0x1C);
        if (ent1C) {
            TransformWorldToEntityLocal(ent1C, reinterpret_cast<float*>(selfBytes + 0x30));
            *reinterpret_cast<float*>(selfBytes + 0x50) -= GetEntityHeading(ent1C);
        }
        selfBytes[0x58] = 1;
    }

    alignas(16) Vec4 worldPos{};
    worldPos.x = *reinterpret_cast<float*>(selfBytes + 0x30);
    worldPos.y = *reinterpret_cast<float*>(selfBytes + 0x34);
    worldPos.z = *reinterpret_cast<float*>(selfBytes + 0x38);
    float worldHeading = *reinterpret_cast<float*>(selfBytes + 0x50);

    void* ent1C = *reinterpret_cast<void**>(selfBytes + 0x1C);
    if (ent1C) {
        TransformLocalToWorld(ent1C, reinterpret_cast<float*>(selfBytes + 0x30), &worldPos.x);
        worldHeading += GetEntityHeading(ent1C);
    }

    auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;
    float dx = worldPos.x - pedPos[0];
    float dy = worldPos.y - pedPos[1];
    if ((dx * dx + dy * dy) > Core::StaticRef<float>(0x00EBE578)) {
        *reinterpret_cast<int32_t*>(selfBytes + 0x54) = 1;
        return CreateScenarioApproachSequence(&worldPos, worldHeading);
    }

    if (selfBytes[0x24] == 0 && selfBytes[0x65] == 0) {
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00448570, mem, 0, 0);
    }

    float waitDur = (scenType == 0x35) ? Core::StaticRef<float>(0x00DAFA18) : 0.0f;
    uint8_t b59 = selfBytes[0x59];
    selfBytes[0x59] = 0;
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(
        0x0097F590, mem, 0, waitDur, static_cast<uint32_t>(selfBytes[0x65]),
        static_cast<uint32_t>(b59), static_cast<uint32_t>(selfBytes[0x24] == 0), 0x0C);
}

void* __fastcall Hook_CTaskComplexStationaryScenario_ControlSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    auto* intel = *reinterpret_cast<uint8_t**>(pedBytes + 0x224);
    intel[0x2DC] = 1;

    bool shouldAbort = false;
    if (selfBytes[0x66] != 0 && ((*reinterpret_cast<uint32_t*>(selfBytes + 0x0C) >> 1) & 1u) != 0u) {
        shouldAbort = true;
    }

    int32_t scenType = *reinterpret_cast<int32_t*>(selfBytes + 0x14);
    auto* info = reinterpret_cast<uint8_t*>(Core::Hook::Call<void*>(0x008F4570, scenType));
    uint8_t bA70 = pedBytes[0xA70];

    if (bA70 == 1) {
        if (Core::StaticRef<float>(0x016394E4) >= Core::StaticRef<float>(0x00DCB2A8) &&
            info && (info[0x50] & 2u) != 0u) {
            if (((*reinterpret_cast<uint32_t*>(pedBytes + 0x24) >> 0x1B) & 1u) == 0u) {
                shouldAbort = true;
            }
        }
        if (info && (info[0x50] & 0x40u) != 0u) {
            if (*reinterpret_cast<void**>(pedBytes + 0x2DC) != nullptr) {
                selfBytes[0x6C] = 1;
            } else {
                auto* found123 = reinterpret_cast<uint8_t*>(CallVMethod<void*>(self, 15, 0x123));
                if (found123 &&
                    (*reinterpret_cast<int32_t*>(found123 + 0x78) != 2 || *reinterpret_cast<int32_t*>(found123 + 0x1C) == -1) &&
                    selfBytes[0x6C] != 0) {
                    shouldAbort = true;
                }
            }
        }
    }

    if (!shouldAbort && selfBytes[0x64] != 0) {
        if (*reinterpret_cast<int32_t*>(selfBytes + 0x54) == 2) {
            return *reinterpret_cast<void**>(selfBytes + 0x08);
        }
        if (Core::Hook::CallMethod<uint8_t>(0x00438870, *reinterpret_cast<void**>(selfBytes + 0x08), ped, 1, nullptr) != 0) {
            *reinterpret_cast<int32_t*>(selfBytes + 0x54) = 2;
            void* mem = TaskPoolAlloc();
            if (!mem) {
                return nullptr;
            }
            return Core::Hook::CallMethod<void*>(0x00C737B0, mem, -1, -1, 1);
        }
        return *reinterpret_cast<void**>(selfBytes + 0x08);
    }

    auto doAbortAndReturn = [&]() -> bool {
        if (intel && *reinterpret_cast<void**>(intel + 0x54) == self) {
            auto* subCtrl = *reinterpret_cast<void**>(pedBytes + 0x22C);
            uint8_t flag = static_cast<uint8_t>((*reinterpret_cast<uint32_t*>(selfBytes + 0x0C) >> 1) & 1u);
            if (CallVMethod<uint8_t>(subCtrl, 6, ped, flag) == 0) {
                return false;
            }
        }
        if ((selfBytes[0x0C] & 1u) == 0u) {
            if (CallVMethod<uint8_t>(self, 5, ped, 1, nullptr) == 0) {
                return false;
            }
            *reinterpret_cast<uint32_t*>(selfBytes + 0x0C) |= 2u;
        }
        {
            void* pD0 = CallVMethod<void*>(ped, 52);
            Core::Hook::CallMethod<void>(0x00A666E0, pD0, *reinterpret_cast<void**>(selfBytes + 0x18));
        }
        return true;
    };

    if (shouldAbort) {
        if (doAbortAndReturn()) {
            return nullptr;
        }
    }

    auto* ent1C = reinterpret_cast<uint8_t*>(*reinterpret_cast<void**>(selfBytes + 0x1C));
    if (ent1C && (*reinterpret_cast<uint32_t*>(ent1C + 0x28) & 0x3C0u) == 0x80u) {
        if (scenType == 0x51 || scenType == 0x52) {
            uint32_t key = (scenType == 0x51) ? 0x27u : 0x28u;
            void* subObj = Core::Hook::CallMethod<void*>(0x009C55E0, ent1C, key);
            if (subObj) {
                Core::Hook::CallMethod<void>(0x00A5DCC0, subObj, 1.0f, 0x200);
            }
        }
    }

    if (selfBytes[0x25] != 0) {
        bool movedTooFar = true;
        if (ent1C) {
            auto* mat = *reinterpret_cast<float**>(ent1C + 0x20);
            float* entPos = mat ? (mat + 12) : reinterpret_cast<float*>(ent1C + 0x10);
            float dx = entPos[0] - *reinterpret_cast<float*>(selfBytes + 0x40);
            float dy = entPos[1] - *reinterpret_cast<float*>(selfBytes + 0x44);
            float dz = entPos[2] - *reinterpret_cast<float*>(selfBytes + 0x48);
            if ((dx * dx + dy * dy + dz * dz) <= Core::StaticRef<float>(0x00DC9290)) {
                movedTooFar = false;
            }
        }
        if (movedTooFar) {
            shouldAbort = true;
        }
    }

    if (ent1C && (*reinterpret_cast<uint32_t*>(ent1C + 0x28) & 0x3C0u) == 0x80u && bA70 == 1) {
        void* targetPed = nullptr;
        auto* playerPed = reinterpret_cast<uint8_t*>(Core::Hook::Call<void*>(0x00817F40));
        if (playerPed) {
            auto* pIntel = *reinterpret_cast<uint8_t**>(playerPed + 0x224);
            if (Core::Hook::CallMethod<uint8_t>(0x00426910, pIntel + 0x2E0, 0x2DE, 0) != 0) {
                if (Core::Hook::CallMethod<void*>(0x009A4850, pIntel + 0x2E0, 0x2DE, 5) == ent1C &&
                    Core::Hook::CallMethod<uint32_t>(0x009A48C0, pIntel + 0x2E0, 0x2DE, 5) >= 0x10u) {
                    targetPed = playerPed;
                }
            }
        }
        if (!targetPed) {
            void* driver = *reinterpret_cast<void**>(ent1C + 0xFA0);
            if (driver && (ent1C[0xF64] & 0x10u) != 0u) {
                targetPed = driver;
            }
        }
        if (targetPed) {
            void* tMem = TaskPoolAlloc();
            void* subEvTask = tMem ? Core::Hook::CallMethod<void*>(0x00A74C30, tMem, targetPed, 0.0f) : nullptr;
            alignas(16) uint8_t evBuf[0x40]{};
            Core::Hook::CallMethod<void>(0x00918C90, evBuf, 2, subEvTask, 0);
            Core::Hook::CallMethod<void>(0x00AA80D0, intel + 0x84, evBuf, 0, 1);
            shouldAbort = true;
            Core::Hook::CallMethod<void>(0x00918CC0, evBuf);
        }
    }

    if (*reinterpret_cast<int32_t*>(selfBytes + 0x54) == 0) {
        float& timer5C = *reinterpret_cast<float*>(selfBytes + 0x5C);
        if (timer5C > 0.0f) {
            timer5C -= Core::StaticRef<float>(0x011DDE7C);
            if (timer5C <= 0.0f) {
                auto* subTask = reinterpret_cast<uint8_t*>(*reinterpret_cast<void**>(selfBytes + 0x08));
                if (*reinterpret_cast<void**>(subTask + 0x20) == nullptr) {
                    shouldAbort = true;
                }
                timer5C = Core::StaticRef<float>(0x00D58488);
            }
        }
    }

    if (scenType == 0x50) {
        Core::Hook::CallMethod<void>(0x0089E010, ped, "SHOP_CHP_WINDOW_SHOP", Core::StaticRef<float>(0x00DCE034), 0, 0);
        Core::Hook::CallMethod<void>(0x0089E010, ped, "SHOP_EXP_WINDOW_SHOP", Core::StaticRef<float>(0x00DCE034), 0, 0);
    }

    float& playerNearTime68 = *reinterpret_cast<float*>(selfBytes + 0x68);
    if (Core::Hook::Call<int32_t>(0x00817F80, 0) == 0) {
        alignas(16) Vec4 playerPos{};
        float* pCoors = Core::Hook::Call<float*>(0x00818050, &playerPos);
        auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;
        float dx = pCoors[0] - pedPos[0];
        float dy = pCoors[1] - pedPos[1];
        float dz = pCoors[2] - pedPos[2];
        if ((dx * dx + dy * dy + dz * dz) < Core::StaticRef<float>(0x00D7817C)) {
            float t = playerNearTime68 + Core::StaticRef<float>(0x011DDE7C);
            float maxT = Core::StaticRef<float>(0x00DCE040);
            playerNearTime68 = (t < maxT) ? t : maxT;
        } else {
            playerNearTime68 = 0.0f;
        }
    } else {
        playerNearTime68 = 0.0f;
    }

    if (bA70 == 1 && *reinterpret_cast<int32_t*>(selfBytes + 0x54) == 0 &&
        scenType >= 0x13 && scenType <= 0x1C &&
        CallVMethod<void*>(self, 16, 0x163) == nullptr) {
        float& timer60 = *reinterpret_cast<float*>(selfBytes + 0x60);
        timer60 -= Core::StaticRef<float>(0x011DDE7C);
        if (timer60 < 0.0f) {
            timer60 = Core::Hook::Call<float>(0x00438960, Core::StaticRef<float>(0x00DCD0EC), Core::StaticRef<float>(0x00D82338));
            bool checkHostile = (playerNearTime68 > Core::StaticRef<float>(0x00D6EC5C));

            alignas(16) uint8_t iter[0x40]{};
            auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;
            Core::Hook::CallMethod<void>(0x009E9090, iter, 3, ped, pedPos, Core::StaticRef<float>(0x00DCB2A4));
            void* other = Core::Hook::CallMethod<void*>(0x009E9340, iter);
            bool foundMatch = false;
            while (other) {
                void* oD0 = CallVMethod<void*>(other, 52);
                if (oD0 && Core::Hook::CallMethod<int32_t>(0x00A663A0, oD0, other, 0) == scenType) {
                    foundMatch = true;
                    break;
                }
                auto* oBytes = reinterpret_cast<uint8_t*>(other);
                if ((*reinterpret_cast<uint32_t*>(oBytes + 0x28) & 0x3C0u) == 0xC0u) {
                    auto* oIntel = *reinterpret_cast<uint8_t**>(oBytes + 0x224);
                    if (Core::Hook::CallMethod<uint8_t>(0x00426910, oIntel + 0x2E0, 0x141, 0) != 0) {
                        foundMatch = true;
                        break;
                    }
                }
                other = Core::Hook::CallMethod<void*>(0x009E9340, iter);
            }

            if (foundMatch) {
                if (checkHostile) {
                    auto* oBytes = reinterpret_cast<uint8_t*>(other);
                    if ((*reinterpret_cast<uint32_t*>(oBytes + 0x28) & 0x3C0u) == 0xC0u) {
                        uint16_t myRel = Core::Hook::CallMethod<uint16_t>(0x00A58AB0, pedBytes + 0x580);
                        uint16_t othRel = Core::Hook::CallMethod<uint16_t>(0x00A58AB0, oBytes + 0x580);
                        if (((myRel & othRel) & 0x10Fu) == 0u) {
                            auto* oIntel = *reinterpret_cast<uint8_t**>(oBytes + 0x224);
                            if (Core::Hook::CallMethod<uint8_t>(0x00426910, oIntel + 0x2E0, 0x163, 0) == 0) {
                                shouldAbort = true;
                            }
                        }
                    } else {
                        shouldAbort = true;
                    }
                }
            } else {
                shouldAbort = true;
            }
            Core::Hook::Call<void>(0x00C28820);
        }
    }

    if (shouldAbort) {
        if ((selfBytes[0x0C] & 1u) == 0u) {
            if (CallVMethod<uint8_t>(self, 5, ped, 1, nullptr) != 0) {
                *reinterpret_cast<uint32_t*>(selfBytes + 0x0C) |= 2u;
            }
        }
        return nullptr;
    }

    if (((*reinterpret_cast<uint32_t*>(selfBytes + 0x0C) >> 1) & 1u) != 0u) {
        auto* pD0 = reinterpret_cast<uint8_t*>(CallVMethod<void*>(ped, 52));
        if (*reinterpret_cast<void**>(pD0 + 0x148) == *reinterpret_cast<void**>(selfBytes + 0x18)) {
            Core::Hook::CallMethod<void>(0x00A666E0, pD0, nullptr);
        }
    }

    alignas(16) Vec4 worldPos{};
    worldPos.x = *reinterpret_cast<float*>(selfBytes + 0x30);
    worldPos.y = *reinterpret_cast<float*>(selfBytes + 0x34);
    worldPos.z = *reinterpret_cast<float*>(selfBytes + 0x38);
    float worldHeading = *reinterpret_cast<float*>(selfBytes + 0x50);
    if (ent1C) {
        TransformLocalToWorld(ent1C, reinterpret_cast<float*>(selfBytes + 0x30), &worldPos.x);
        worldHeading += GetEntityHeading(ent1C);
    }

    if (((*reinterpret_cast<uint32_t*>(selfBytes + 0x0C) >> 1) & 1u) != 0u &&
        *reinterpret_cast<int32_t*>(selfBytes + 0x54) == 1) {
        if (Core::Hook::CallMethod<uint8_t>(0x00438870, self, ped, 1, nullptr) != 0) {
            return CreateScenarioApproachSequence(&worldPos, worldHeading);
        }
    } else {
        float distMax = (scenType == 0x52) ? Core::StaticRef<float>(0x00D50398) : Core::StaticRef<float>(0x00D50964);
        if (*reinterpret_cast<int32_t*>(selfBytes + 0x54) == 0) {
            bool needRepath = ((*reinterpret_cast<uint32_t*>(selfBytes + 0x0C) >> 1) & 1u) != 0u;
            if (!needRepath) {
                auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;
                float dx = worldPos.x - pedPos[0];
                float dy = worldPos.y - pedPos[1];
                if ((dx * dx + dy * dy) > (distMax * distMax)) {
                    alignas(16) Vec4 vel{};
                    float* v = CallVMethod<float*>(ped, 59, &vel);
                    float speed = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
                    if (speed <= Core::StaticRef<float>(0x00DC9290)) {
                        needRepath = true;
                    }
                }
            }
            if (needRepath) {
                if ((selfBytes[0x0C] & 1u) == 0u) {
                    if (CallVMethod<uint8_t>(self, 5, ped, 1, nullptr) == 0) {
                        goto check_med_chat;
                    }
                    *reinterpret_cast<uint32_t*>(selfBytes + 0x0C) |= 2u;
                }
                *reinterpret_cast<int32_t*>(selfBytes + 0x54) = 1;
                return CreateScenarioApproachSequence(&worldPos, worldHeading);
            }
        }
    }

check_med_chat:
    if (static_cast<int32_t>(*reinterpret_cast<int16_t*>(pedBytes + 0x2E)) == Core::StaticRef<int32_t>(0x01230250)) {
        Core::Hook::CallMethod<void>(0x0089E010, ped, "MEDICAL_CHAT", Core::StaticRef<float>(0x00DCE034), 0, 0);
    }

    if (*reinterpret_cast<int32_t*>(selfBytes + 0x54) != 1) {
        Core::Hook::CallMethod<void>(0x00BC9B00, *reinterpret_cast<void**>(pedBytes + 0xA90), 0.0f, 0.0f, 0);
        Core::Hook::CallMethod<void>(0x008F5400, self, ped);
    }

    return *reinterpret_cast<void**>(selfBytes + 0x08);
}

// Shared Slot21 (0x008F52D0) for StationaryScenario & WalkWithPedScenario
void* __fastcall Hook_CTaskComplexScenario_Slot21(void* self, void*) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    if (!subTask) {
        return nullptr;
    }
    int32_t subType = CallVMethod<int32_t>(subTask, 3);
    if (subType == 0x15E) {
        return CallVMethod<void*>(subTask, 21);
    }
    if (subType == 0x123) {
        return *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(subTask) + 0x28);
    }
    if (subType == 0xDF) {
        void* subSub = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(subTask) + 0x08);
        if (subSub && CallVMethod<int32_t>(subSub, 3) == 0xDD) {
            return *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(subSub) + 0x1C);
        }
    }
    return nullptr;
}

// Shared Slot22 (0x008F5340) for StationaryScenario & WalkWithPedScenario
void* __fastcall Hook_CTaskComplexScenario_Slot22(void* self, void*) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    if (!subTask) {
        return nullptr;
    }
    int32_t subType = CallVMethod<int32_t>(subTask, 3);
    if (subType == 0x15E) {
        return CallVMethod<void*>(subTask, 22);
    }
    if (subType == 0x123) {
        return *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(subTask) + 0x24);
    }
    return nullptr;
}

// ============================================================================
// CTaskComplexTrackEntity (vt = 0x00D91FAC, type = 925)
// ============================================================================

void* __fastcall Hook_CTaskComplexTrackEntity_ScalarDtor(void* self, void*, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00AB2AD0, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexTrackEntity_Clone(void* self, void*) {
    auto* src = reinterpret_cast<uint8_t*>(self);
    int32_t val34 = (src[0x4C] != 0)
        ? (*reinterpret_cast<int32_t*>(src + 0x48) - Core::StaticRef<int32_t>(0x011DDE74) + *reinterpret_cast<int32_t*>(src + 0x44))
        : *reinterpret_cast<int32_t*>(src + 0x34);

    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    void* cloned = Core::Hook::CallMethod<void*>(
        0x00AB2D70, mem,
        *reinterpret_cast<void**>(src + 0x14),
        src + 0x20,
        static_cast<uint32_t>(src[0x30]),
        val34,
        *reinterpret_cast<float*>(src + 0x38),
        *reinterpret_cast<float*>(src + 0x3C),
        static_cast<uint32_t>(src[0x40]));
    if (cloned) {
        *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(cloned) + 0x50) = *reinterpret_cast<float*>(src + 0x50);
    }
    return cloned;
}

int32_t __fastcall Hook_CTaskComplexTrackEntity_GetTaskType(void*, void*) {
    return 925;
}

// Shared MakeAbortable (0x008F6FD0) for TrackEntity & WalkWithPedScenario
uint8_t __fastcall Hook_CTaskComplexTrackOrWalk_MakeAbortable(void* self, void*, void* ped, int32_t priority, void* pEvent) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    auto* subBytes = reinterpret_cast<uint8_t*>(subTask);
    if ((subBytes[0x0C] & 1u) == 0u) {
        if (CallVMethod<uint8_t>(subTask, 5, ped, priority, pEvent) == 0) {
            return 0;
        }
        *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
    }
    return 1;
}

void* __fastcall Hook_CTaskComplexTrackEntity_CreateNextSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    if (*reinterpret_cast<void**>(selfBytes + 0x14) == nullptr) {
        return nullptr;
    }

    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    if (subTask && CallVMethod<int32_t>(subTask, 3) == 0xCB) {
        float dist = *reinterpret_cast<float*>(selfBytes + 0x38);
        if ((dist * dist) > *reinterpret_cast<float*>(selfBytes + 0x70)) {
            void* mem = TaskPoolAlloc();
            if (!mem) {
                return nullptr;
            }
            void* t = Core::Hook::CallMethod<void*>(
                0x00A13680, mem,
                *reinterpret_cast<float*>(selfBytes + 0x50),
                selfBytes + 0x60,
                Core::StaticRef<float>(0x00D50964),
                0, 0);
            void* seqMem = TaskPoolAlloc();
            return seqMem ? Core::Hook::CallMethod<void*>(0x00A1D830, seqMem, t, nullptr, nullptr, 0.0f) : nullptr;
        } else {
            auto* ent14 = reinterpret_cast<uint8_t*>(*reinterpret_cast<void**>(selfBytes + 0x14));
            auto* mat = *reinterpret_cast<float**>(ent14 + 0x20);
            float* posPtr = mat ? (mat + 12) : reinterpret_cast<float*>(ent14 + 0x10);
            void* mem = TaskPoolAlloc();
            void* t = mem
                ? Core::Hook::CallMethod<void*>(
                    0x009F5C90, mem, 3, posPtr,
                    Core::StaticRef<float>(0x00DCE03C),
                    Core::StaticRef<float>(0x00DCB2A8),
                    -1, 1, 0, 0, 0.0f, 1)
                : nullptr;
            void* seqMem = TaskPoolAlloc();
            return seqMem ? Core::Hook::CallMethod<void*>(0x00A1D830, seqMem, t, nullptr, nullptr, 0.0f) : nullptr;
        }
    }

    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00A1D730, mem, 0x32, 0, 0, Core::StaticRef<float>(0x00D5829C));
}

void* __fastcall Hook_CTaskComplexTrackEntity_CreateFirstSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    float& f50 = *reinterpret_cast<float*>(selfBytes + 0x50);
    if (f50 < 0.0f) {
        int32_t m = *reinterpret_cast<int32_t*>(pedBytes + 0xB90);
        if (m == 1) {
            // keep negative? assembly at 0xAB2B26 jumps straight to loc_AB2B4E with xmm0 = 0.0f!
            f50 = 0.0f;
        } else if (m == 2) {
            f50 = Core::StaticRef<float>(0x00D50398);
        } else if (m == 3) {
            f50 = Core::StaticRef<float>(0x00DCB2A4);
        } else {
            f50 = Core::StaticRef<float>(0x00DCD0EC);
        }
    }
    return CallVMethod<void*>(self, 18, ped);
}

void* __fastcall Hook_CTaskComplexTrackEntity_ControlSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    if (*reinterpret_cast<void**>(selfBytes + 0x14) == nullptr) {
        void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
        auto* subBytes = reinterpret_cast<uint8_t*>(subTask);
        if ((subBytes[0x0C] & 1u) == 0u) {
            if (CallVMethod<uint8_t>(subTask, 5, ped, 1, nullptr) == 0) {
                return *reinterpret_cast<void**>(selfBytes + 0x08);
            }
            *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
        }
        return nullptr;
    }

    if (selfBytes[0x4C] != 0) {
        auto curTime = Core::StaticRef<int32_t>(0x011DDE74);
        if (selfBytes[0x4D] != 0) {
            *reinterpret_cast<int32_t*>(selfBytes + 0x44) = curTime;
            selfBytes[0x4D] = 0;
        }
        if ((*reinterpret_cast<int32_t*>(selfBytes + 0x48) + *reinterpret_cast<int32_t*>(selfBytes + 0x44)) <= curTime) {
            void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
            auto* subBytes = reinterpret_cast<uint8_t*>(subTask);
            if ((subBytes[0x0C] & 1u) == 0u) {
                if (CallVMethod<uint8_t>(subTask, 5, ped, 1, nullptr) == 0) {
                    return *reinterpret_cast<void**>(selfBytes + 0x08);
                }
                *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
            }
            return nullptr;
        }
    }

    Core::Hook::CallMethod<void>(0x00AB2E00, self, ped);

    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    int32_t subType = CallVMethod<int32_t>(subTask, 3);
    void* sub14 = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(subTask) + 0x14);
    int32_t innerType = sub14 ? CallVMethod<int32_t>(sub14, 3) : 0;

    if (subType == 0x11D && innerType == 0x3AE) {
        float distThr = *reinterpret_cast<float*>(selfBytes + 0x3C);
        float distSq = *reinterpret_cast<float*>(selfBytes + 0x70);
        if ((distThr * distThr) < distSq) {
            return nullptr;
        }
        float minD = *reinterpret_cast<float*>(selfBytes + 0x38);
        if ((minD * minD) > distSq) {
            if (Core::Hook::CallMethod<uint8_t>(0x00438870, subTask, ped, 1, nullptr) != 0) {
                return CallVMethod<void*>(self, 18, ped);
            }
        }
        return *reinterpret_cast<void**>(selfBytes + 0x08);
    }

    if (subType == 0x11D && innerType == 0x384) {
        float minD = *reinterpret_cast<float*>(selfBytes + 0x38);
        float distSq = *reinterpret_cast<float*>(selfBytes + 0x70);
        if (distSq <= (minD * minD)) {
            if (Core::Hook::CallMethod<uint8_t>(0x00438870, subTask, ped, 1, nullptr) != 0) {
                return CallVMethod<void*>(self, 18, ped);
            }
        }
        Core::Hook::CallMethod<void>(0x00AB2B60, self, ped);
        Core::Hook::CallMethod<void>(0x00A1DAC0, *reinterpret_cast<void**>(selfBytes + 0x08), ped, selfBytes + 0x60, 0);
        int32_t moveState = Core::Hook::Call<int32_t>(0x00A28660, *reinterpret_cast<float*>(selfBytes + 0x50));
        Core::Hook::CallMethod<void>(0x00A1DBA0, *reinterpret_cast<void**>(selfBytes + 0x08), ped, moveState);
    }

    return *reinterpret_cast<void**>(selfBytes + 0x08);
}

// ============================================================================
// CTaskComplexTreatAccident (vt = 0x00E9ED84, type = 101)
// ============================================================================

void* __fastcall Hook_CTaskComplexTreatAccident_ScalarDtor(void* self, void*, uint8_t flags) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    *reinterpret_cast<void**>(self) = &Core::StaticRef<uintptr_t>(0x00E9ED84);
    void* ent14 = *reinterpret_cast<void**>(selfBytes + 0x14);
    if (ent14) {
        Core::Hook::CallMethod<void>(0x009E6580, ent14, selfBytes + 0x14);
        *reinterpret_cast<void**>(selfBytes + 0x14) = nullptr;
    }
    Core::Hook::CallMethod<void>(0x00A28B00, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexTreatAccident_Clone(void* self, void*) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    void* ent14 = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(self) + 0x14);
    Core::Hook::CallMethod<void>(0x00A28AF0, mem);
    auto* dstBytes = reinterpret_cast<uint8_t*>(mem);
    *reinterpret_cast<void**>(mem) = &Core::StaticRef<uintptr_t>(0x00E9ED84);
    *reinterpret_cast<void**>(dstBytes + 0x14) = ent14;
    if (ent14) {
        Core::Hook::CallMethod<void>(0x009E6550, ent14, dstBytes + 0x14);
    }
    return mem;
}

int32_t __fastcall Hook_CTaskComplexTreatAccident_GetTaskType(void*, void*) {
    return 101;
}

float __fastcall Hook_CTaskComplexTreatAccident_Slot6(void*, void*, void*) {
    return Core::StaticRef<float>(0x00EBDED4);
}

void* __fastcall Hook_CTaskComplexTreatAccident_CreateNextSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    int32_t subType = CallVMethod<int32_t>(subTask, 3);

    if (subType == 0x6F) {
        void* ent14 = *reinterpret_cast<void**>(selfBytes + 0x14);
        if (!ent14 || Core::Hook::CallMethod<uint8_t>(0x00444410, ent14) != 0) {
            return nullptr;
        }
        return Invoke_EaxEcx_0Arg(&Core::StaticRef<uint8_t>(0x00448ED0), ped, 0x11Du);
    }

    if (subType == 0x4A6) {
        auto* ent14Bytes = reinterpret_cast<uint8_t*>(*reinterpret_cast<void**>(selfBytes + 0x14));
        if (!ent14Bytes) {
            return nullptr;
        }
        *reinterpret_cast<int32_t*>(ent14Bytes + 0xD4C) = Core::StaticRef<int32_t>(0x011DDE74);
        float heading = Core::Hook::CallMethod<float>(0x004492D0, ent14Bytes, ped);
        Core::Hook::CallMethod<void>(0x0089D0F0, ped, heading);
        Core::Hook::CallMethod<void>(0x0089D110, ped, heading);
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        return Invoke_Esi_1Arg(&Core::StaticRef<uint8_t>(0x00448A20), mem, reinterpret_cast<uint32_t>(ent14Bytes));
    }

    return nullptr;
}

void* __fastcall Hook_CTaskComplexTreatAccident_CreateFirstSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);
    auto* ent14Bytes = reinterpret_cast<uint8_t*>(*reinterpret_cast<void**>(selfBytes + 0x14));

    if (ent14Bytes) {
        *reinterpret_cast<int32_t*>(ent14Bytes + 0xD4C) = Core::StaticRef<int32_t>(0x011DDE74);
        Core::Hook::CallMethod<void>(0x00A5AA70, pedBytes + 0x580, "VICTIM", uint8_t(1), uint8_t(0), 0, -1, 0, 0, 1.0f, 0, 0);
        Core::Hook::CallMethod<void>(
            0x00959CC0, pedBytes + 0xBC0, "TaskTreatAccident",
            0, ent14Bytes, 0x1388, 0x4B5, 0, 0, 0x1F4, 0x1F4, 1);
        return Invoke_EaxEcx_0Arg(&Core::StaticRef<uint8_t>(0x00448ED0), ped, 0x3A6u);
    }

    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x004484D0, mem);
}

void* __fastcall Hook_CTaskComplexTreatAccident_ControlSubTask(void* self, void*, void*) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    if (CallVMethod<int32_t>(subTask, 3) == 0x11D) {
        void* sub14 = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(subTask) + 0x14);
        if (sub14 && CallVMethod<int32_t>(sub14, 3) == 0x3B6) {
            auto* ent14Bytes = reinterpret_cast<uint8_t*>(*reinterpret_cast<void**>(selfBytes + 0x14));
            if (!ent14Bytes || (ent14Bytes[0x26C] & 4u) != 0u) {
                return nullptr;
            }
            auto* intel = *reinterpret_cast<uint8_t**>(ent14Bytes + 0x224);
            if (Core::Hook::CallMethod<uint8_t>(0x00426910, intel + 0x2E0, 0x51F, 0) == 0) {
                return nullptr;
            }
        }
    }
    return *reinterpret_cast<void**>(selfBytes + 0x08);
}

// ============================================================================
// CTaskComplexUseEffect (vt = 0x00D86814, type = 233)
// ============================================================================

void* __fastcall Hook_CTaskComplexUseEffect_ScalarDtor(void* self, void*, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00A1E290, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexUseEffect_Clone(void* self, void*) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    auto* src = reinterpret_cast<uint8_t*>(self);
    return Core::Hook::CallMethod<void*>(
        0x00A1E250, mem,
        *reinterpret_cast<int32_t*>(src + 0x14),
        *reinterpret_cast<int32_t*>(src + 0x18));
}

int32_t __fastcall Hook_CTaskComplexUseEffect_GetTaskType(void*, void*) {
    return 233;
}

uint8_t __fastcall Hook_CTaskComplexUseEffect_MakeAbortable(void* self, void*, void* ped, int32_t priority, void* pEvent) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    auto* subBytes = reinterpret_cast<uint8_t*>(subTask);
    if ((subBytes[0x0C] & 1u) == 0u) {
        if (CallVMethod<uint8_t>(subTask, 5, ped, priority, pEvent) == 0) {
            return 0;
        }
        *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
    }

    void* mgr = Core::Hook::Call<void*>(0x00CC2610, ped, *reinterpret_cast<void**>(selfBytes + 0x1C));
    Core::Hook::CallMethod<void>(0x00CC26C0, mgr, ped, *reinterpret_cast<void**>(selfBytes + 0x1C));
    *reinterpret_cast<void**>(selfBytes + 0x1C) = nullptr;
    *reinterpret_cast<void**>(selfBytes + 0x20) = nullptr;

    if (pEvent && CallVMethod<int32_t>(*reinterpret_cast<void**>(selfBytes + 0x08), 3) == 0x393) {
        auto* subPos = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(*reinterpret_cast<void**>(selfBytes + 0x08)) + 0x20);
        int32_t evType = CallVMethod<int32_t>(pEvent, 1);
        if (evType == 2 || evType == 3) {
            auto* pedPos = *reinterpret_cast<float**>(reinterpret_cast<uint8_t*>(ped) + 0x20) + 12;
            float dx = pedPos[0] - subPos[0];
            float dy = pedPos[1] - subPos[1];
            float thr = Core::StaticRef<float>(0x00DCB7C0);
            if ((dx * dx + dy * dy) < thr) {
                void* attacker = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(pEvent) + 0x14);
                if (attacker) {
                    auto* attBytes = reinterpret_cast<uint8_t*>(attacker);
                    auto* attPos = *reinterpret_cast<float**>(attBytes + 0x20) + 12;
                    float ax = attPos[0] - subPos[0];
                    float ay = attPos[1] - subPos[1];
                    if ((ax * ax + ay * ay) < thr && *reinterpret_cast<int32_t*>(attBytes + 0xB90) == 1) {
                        selfBytes[0x28] = 1;
                    }
                }
            }
        }
    }

    return 1;
}

void* __fastcall Hook_CTaskComplexUseEffect_CreateNextSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    void* eff1C = *reinterpret_cast<void**>(selfBytes + 0x1C);
    if (!eff1C) {
        return nullptr;
    }
    void* mgr = Core::Hook::Call<void*>(0x00CC2610, ped, *reinterpret_cast<void**>(selfBytes + 0x14), *reinterpret_cast<void**>(selfBytes + 0x18));
    void* curEff = Core::Hook::CallMethod<void*>(0x00CC2290, mgr, ped, *reinterpret_cast<void**>(selfBytes + 0x14), *reinterpret_cast<void**>(selfBytes + 0x18));
    if (curEff == eff1C) {
        return Core::Hook::CallMethod<void*>(0x00CC24B0, eff1C, ped);
    }
    return nullptr;
}

void* __fastcall Hook_CTaskComplexUseEffect_CreateFirstSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    void* oldRef = *reinterpret_cast<void**>(selfBytes + 0x20);
    if (oldRef) {
        Core::Hook::CallMethod<void>(0x009E6580, oldRef, selfBytes + 0x20);
    }
    *reinterpret_cast<void**>(selfBytes + 0x20) = ped;
    if (ped) {
        Core::Hook::CallMethod<void>(0x009E6550, ped, selfBytes + 0x20);
    }

    if (selfBytes[0x28] == 0) {
        void* val18 = *reinterpret_cast<void**>(selfBytes + 0x18);
        if (val18) {
            void* mgr = Core::Hook::Call<void*>(0x00CC2610, ped, *reinterpret_cast<void**>(selfBytes + 0x14), val18, *reinterpret_cast<int32_t*>(selfBytes + 0x24));
            *reinterpret_cast<void**>(selfBytes + 0x1C) = Core::Hook::CallMethod<void*>(
                0x00CC3660, mgr, ped, *reinterpret_cast<void**>(selfBytes + 0x14), val18, *reinterpret_cast<int32_t*>(selfBytes + 0x24));
        } else if (Core::Hook::Call<int32_t>(0x00BBDEB0, *reinterpret_cast<void**>(selfBytes + 0x14)) >= 0) {
            void* mgr = Core::Hook::Call<void*>(0x00CC2610, ped, *reinterpret_cast<void**>(selfBytes + 0x14), nullptr, *reinterpret_cast<int32_t*>(selfBytes + 0x24));
            *reinterpret_cast<void**>(selfBytes + 0x1C) = Core::Hook::CallMethod<void*>(
                0x00CC3660, mgr, ped, *reinterpret_cast<void**>(selfBytes + 0x14), nullptr, *reinterpret_cast<int32_t*>(selfBytes + 0x24));
        } else {
            *reinterpret_cast<void**>(selfBytes + 0x1C) = nullptr;
        }
    } else {
        *reinterpret_cast<void**>(selfBytes + 0x1C) = nullptr;
    }

    void* eff1C = *reinterpret_cast<void**>(selfBytes + 0x1C);
    if (eff1C) {
        return Core::Hook::CallMethod<void*>(0x00CC24B0, eff1C, ped);
    }

    void* noneMem = TaskPoolAlloc();
    if (!noneMem) {
        return nullptr;
    }
    Core::Hook::Call<void>(0x00A28AD0, noneMem);
    *reinterpret_cast<void**>(noneMem) = Core::StaticRef<void*>(0x00A23620);
    return noneMem;
}

void* __fastcall Hook_CTaskComplexUseEffect_ControlSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    void* eff1C = *reinterpret_cast<void**>(selfBytes + 0x1C);
    if (eff1C) {
        void* nextTask = Core::Hook::CallMethod<void*>(0x00CC24B0, eff1C, ped);
        void* curSub = *reinterpret_cast<void**>(selfBytes + 0x08);
        if (nextTask && curSub) {
            if (CallVMethod<int32_t>(nextTask, 3) != CallVMethod<int32_t>(curSub, 3)) {
                Core::Hook::CallMethod<uint8_t>(0x00438870, curSub, ped, 1, nullptr);
            }
        }
        return nextTask;
    }
    return CallVMethod<void*>(self, 19, ped);
}

// ============================================================================
// CTaskComplexUseMobilePhone (vt = 0x00D86ADC, type = 1600)
// ============================================================================

void* __fastcall Hook_CTaskComplexUseMobilePhone_ScalarDtor(void* self, void*, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00A1EB50, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexUseMobilePhone_Clone(void* self, void*) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    int32_t dur = *reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(self) + 0x14);
    return Core::Hook::CallMethod<void*>(0x00A1EB00, mem, dur);
}

int32_t __fastcall Hook_CTaskComplexUseMobilePhone_GetTaskType(void*, void*) {
    return 1600;
}

uint8_t __fastcall Hook_CTaskComplexUseMobilePhone_MakeAbortable(void* self, void*, void* ped, int32_t priority, void* pEvent) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    auto* subBytes = reinterpret_cast<uint8_t*>(subTask);
    if ((subBytes[0x0C] & 1u) == 0u) {
        if (CallVMethod<uint8_t>(subTask, 5, ped, priority, pEvent) == 0) {
            return 0;
        }
        *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
    }

    if (pedBytes[0x218] == 0 && pedBytes[0x219] != 0) {
        bool keepPhone = false;
        if (pEvent && CallVMethod<int32_t>(pEvent, 1) == 0x20) {
            void* evTask = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(pEvent) + 0x10);
            if (evTask) {
                int32_t t = CallVMethod<int32_t>(evTask, 3);
                if (t == 0x640 || t == 0x3C5) {
                    keepPhone = true;
                }
            }
        }
        if (!keepPhone) {
            Core::StaticRef<uint32_t>(0x017243D8) |= 4u;
            Core::Hook::Call<void>(0x0098CA30, 0);
        }
        *reinterpret_cast<uint32_t*>(pedBytes + 0x270) &= 0x7FFFFFFFu;
    }

    bool skipCleanup = false;
    if (Core::StaticRef<uint8_t>(0x01724286) != 0 && Core::StaticRef<uint8_t>(0x018A8262) == 0) {
        if (pEvent && CallVMethod<int32_t>(pEvent, 1) == 0x20) {
            skipCleanup = true;
        }
    }
    if (!skipCleanup) {
        Core::Hook::CallMethod<void>(0x00A1EBA0, self, ped);
    }

    auto* p10 = *reinterpret_cast<uint8_t**>(selfBytes + 0x10);
    if (p10) {
        *reinterpret_cast<uint32_t*>(p10 + 0x04) |= 0x400000u;
    }
    Core::Hook::CallMethod<void>(0x00A28710, self, Core::StaticRef<float>(0x00EBE008));
    return 1;
}

void* __fastcall Hook_CTaskComplexUseMobilePhone_CreateNextSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    int32_t subType = CallVMethod<int32_t>(subTask, 3);

    if (subType == 0xCA) {
        selfBytes[0x28] = 0;
        selfBytes[0x20] = 0;
        if (selfBytes[0x29] == 0) {
            return CallVMethod<void*>(self, 19, ped);
        }
        return nullptr;
    }

    if (subType == 0x641) {
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        uint32_t animHash = Core::Hook::Call<uint32_t>(0x00A1EBD0, ped);
        return Core::Hook::CallMethod<void*>(
            0x00A623C0, mem, animHash, 0x0C,
            Core::StaticRef<float>(0x00DAF864), 0x643, "PhoneOut", 0, 1.0f, 0.0f);
    }

    if (subType == 0x642) {
        int32_t dur = *reinterpret_cast<int32_t*>(selfBytes + 0x14);
        if (dur >= 0) {
            *reinterpret_cast<int32_t*>(selfBytes + 0x18) = Core::StaticRef<int32_t>(0x011DDE74);
            *reinterpret_cast<int32_t*>(selfBytes + 0x1C) = dur;
            selfBytes[0x20] = 1;
        }
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        uint32_t animHash = Core::Hook::Call<uint32_t>(0x00A1EBD0, ped);
        return Core::Hook::CallMethod<void*>(
            0x00A623C0, mem, animHash, 0x0D,
            Core::StaticRef<float>(0x00DCB2A0), 0x641, "PhoneChat", 0, 1.0f, 0.0f);
    }

    if (subType == 0x643) {
        if (selfBytes[0x29] != 0) {
            Core::Hook::CallMethod<void>(0x00A1EBA0, self, ped);
            return nullptr;
        }
        if (selfBytes[0x28] != 0) {
            Core::Hook::CallMethod<void>(0x00A1EBA0, self, ped);
            void* mem = TaskPoolAlloc();
            if (!mem) {
                return nullptr;
            }
            return Core::Hook::CallMethod<void*>(0x00438B20, mem, 0x3E8);
        }
        Core::Hook::CallMethod<void>(0x00A1EBA0, self, ped);
    }

    return nullptr;
}

void* __fastcall Hook_CTaskComplexUseMobilePhone_CreateFirstSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    void* animEntry = Core::Hook::CallMethod<void*>(0x009EBEE0, *reinterpret_cast<void**>(pedBytes + 0x78), 0x0E, 0);
    float animBlend = 0.0f;
    if (animEntry) {
        selfBytes[0x2B] = 1;
        animBlend = *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(animEntry) + 0x4C);
    }

    bool useSlot11 = (selfBytes[0x2B] != 0);
    if (!useSlot11) {
        void* veh = *reinterpret_cast<void**>(pedBytes + 0x2DC);
        if (veh && static_cast<int32_t>(*reinterpret_cast<int16_t*>(reinterpret_cast<uint8_t*>(veh) + 0x2E)) == CallVMethod<int32_t>(ped, 75)) {
            useSlot11 = true;
        }
    }
    int32_t animSlot = useSlot11 ? 0x0B : 0x0A;

    if (pedBytes[0x219] != 0) {
        Core::Hook::CallMethod<void>(0x009BEE70, ped);
    }

    void* veh2DC = *reinterpret_cast<void**>(pedBytes + 0x2DC);
    if (!veh2DC || static_cast<int32_t>(*reinterpret_cast<int16_t*>(reinterpret_cast<uint8_t*>(veh2DC) + 0x2E)) != CallVMethod<int32_t>(ped, 75)) {
        Core::Hook::CallMethod<void>(0x009ABF00, pedBytes + 0x2B0, ped, 0, 0);
    }

    int32_t phoneModel = CallVMethod<int32_t>(ped, 75);
    *reinterpret_cast<int32_t*>(selfBytes + 0x24) = phoneModel;
    if (phoneModel == -1) {
        return nullptr;
    }

    if (pedBytes[0x219] != 0) {
        void* veh = *reinterpret_cast<void**>(pedBytes + 0xB40);
        if (veh && *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(veh) + 0xFA0) == ped) {
            Core::Hook::CallMethod<void>(0x009D3600, veh, uint32_t(1));
        }
    }

    int32_t modId = Core::StaticRef<int32_t>(0x015F73A0);
    if (Core::Hook::Call<uint8_t>(0x00832DD0, phoneModel, modId) == 0) {
        Core::Hook::Call<void>(0x00832C40, phoneModel, modId, 0x18);
        if (selfBytes[0x2B] != 0) {
            void* mem = TaskPoolAlloc();
            if (!mem) {
                return nullptr;
            }
            uint32_t animHash = Core::Hook::Call<uint32_t>(0x00A1EBD0, ped);
            return Core::Hook::CallMethod<void*>(
                0x00A62360, mem, animHash, 0x0E,
                Core::StaticRef<float>(0x00DCB2A0), 0, 1.0f, animBlend);
        }
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00438B20, mem, 0x12C);
    }

    auto** modelPtrs = &Core::StaticRef<void*>(0x015F73B0);
    Core::Hook::CallMethod<void>(0x0098E460, modelPtrs[phoneModel]);

    alignas(16) uint8_t tempTask[0x50]{};
    Core::Hook::CallMethod<void>(0x00A1D730, tempTask, 0, 0, 0, Core::StaticRef<float>(0x00D5829C));
    selfBytes[0x2A] = 1;
    Core::Hook::CallMethod<void>(0x00A1FCC0, tempTask, ped);

    void* mem = TaskPoolAlloc();
    void* created = nullptr;
    if (mem) {
        uint32_t animHash = Core::Hook::Call<uint32_t>(0x00A1EBD0, ped);
        created = Core::Hook::CallMethod<void*>(
            0x00A623C0, mem, animHash, animSlot,
            Core::StaticRef<float>(0x00DCB2A0), 0x642, "PhoneIn", 0, 1.0f, 0.0f);
    }
    CallVMethod<void>(created, 17, ped);
    Core::Hook::CallMethod<void>(0x00A1D780, tempTask);
    return created;
}

void* __fastcall Hook_CTaskComplexUseMobilePhone_ControlSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    if (((*reinterpret_cast<uint32_t*>(selfBytes + 0x0C) >> 1) & 1u) != 0u) {
        void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
        auto* subBytes = reinterpret_cast<uint8_t*>(subTask);
        if ((subBytes[0x0C] & 1u) == 0u) {
            if (CallVMethod<uint8_t>(subTask, 5, ped, 1, nullptr) != 0) {
                *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
            }
        }
        Core::Hook::CallMethod<void>(0x00A1EBA0, self, ped);
        return nullptr;
    }

    void* retTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    if (retTask) {
        int32_t t = CallVMethod<int32_t>(retTask, 3);
        if (t == 0x642 || t == 0x643 || t == 0x641) {
            CallVMethod<void*>(ped, 52);
            *reinterpret_cast<float*>(pedBytes + 0xBE0) = Core::StaticRef<float>(0x00F36DB0);
            *reinterpret_cast<float*>(pedBytes + 0xBE4) = Core::StaticRef<float>(0x00F36DB4);
            *reinterpret_cast<float*>(pedBytes + 0xBE8) = Core::StaticRef<float>(0x00F36DB8);
            *reinterpret_cast<float*>(pedBytes + 0xBEC) = Core::StaticRef<float>(0x00F36DBC);
        }
    }

    auto* p228 = *reinterpret_cast<uint8_t**>(pedBytes + 0x228);
    if (p228) {
        p228[0x475] = 1;
    }

    if (pedBytes[0x219] != 0) {
        void* parentTask = *reinterpret_cast<void**>(selfBytes + 0x04);
        if (parentTask && CallVMethod<int32_t>(parentTask, 3) == 0x11D) {
            void* parentSub = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(parentTask) + 0x14);
            int32_t pst = CallVMethod<int32_t>(parentSub, 3);
            if (pst != 2 && pst != 0x3AE) {
                void* mem = TaskPoolAlloc();
                void* arg = mem ? Core::Hook::CallMethod<void*>(0x009AE430, mem) : nullptr;
                Core::Hook::CallMethod<void>(0x00A1DA60, parentTask, arg);
            }
        }
    }

    *reinterpret_cast<uint32_t*>(pedBytes + 0x29C) |= 0x80u;
    int32_t animSlot = (selfBytes[0x2B] != 0) ? 11 : 10;

    if (selfBytes[0x2A] != 0) {
        void* animPlayer = *reinterpret_cast<void**>(pedBytes + 0x78);
        void* aSlot = Core::Hook::CallMethod<void*>(0x009EBF50, animPlayer, animSlot);
        void* aC = Core::Hook::CallMethod<void*>(0x009EBF50, animPlayer, 0x0C);

        if (aSlot) {
            float thr = (selfBytes[0x2B] != 0)
                ? Core::StaticRef<float>(0x01647720)
                : Core::StaticRef<float>(0x00F35354);
            float curT = Core::Hook::CallMethod<float>(0x00A4C3E0, aSlot);
            if ((curT >= thr || selfBytes[0x2B] != 0) && *reinterpret_cast<void**>(pedBytes + 0x2DC) == nullptr) {
                void* p2B0 = pedBytes + 0x2B0;
                Core::Hook::CallMethod<void>(0x009AB8C0, p2B0, 0x2E, 1);
                if (Core::Hook::CallMethod<void*>(0x009AC110, p2B0, ped, *reinterpret_cast<int32_t*>(selfBytes + 0x24), 0) != nullptr) {
                    auto* obj = *reinterpret_cast<uint8_t**>(pedBytes + 0x2DC);
                    *reinterpret_cast<uint32_t*>(obj + 0x210) |= 0x04000000u;
                }
            }
        } else if (aC) {
            float totalT = *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(aC) + 0x4C);
            float thr = Core::StaticRef<float>(0x00F35358);
            if (totalT >= thr) {
                float curT = CallVMethod<float>(aC, 2);
                if ((totalT - curT) < thr) {
                    Core::Hook::CallMethod<void>(0x00A1EBA0, self, ped);
                }
            }
        } else if (Core::Hook::CallMethod<uint8_t>(0x00438930, selfBytes + 0x18) != 0 || selfBytes[0x29] != 0) {
            if (Core::Hook::CallMethod<uint8_t>(0x00438870, *reinterpret_cast<void**>(selfBytes + 0x08), ped, 2, nullptr) != 0) {
                void* mem = TaskPoolAlloc();
                if (mem) {
                    uint32_t animHash = Core::Hook::Call<uint32_t>(0x00A1EBD0, ped);
                    retTask = Core::Hook::CallMethod<void*>(
                        0x00A623C0, mem, animHash, 0x0C,
                        Core::StaticRef<float>(0x00DAF864), 0x643, "PhoneOut", 0, 1.0f, 0.0f);
                } else {
                    retTask = nullptr;
                }
            }
        }
    } else if (selfBytes[0x28] == 0) {
        int32_t phoneModel = *reinterpret_cast<int32_t*>(selfBytes + 0x24);
        int32_t modId = Core::StaticRef<int32_t>(0x015F73A0);
        if (Core::Hook::Call<uint8_t>(0x00832DD0, phoneModel, modId) == 0) {
            Core::Hook::Call<void>(0x00832C40, phoneModel, modId, 0x18);
        } else {
            auto** modelPtrs = &Core::StaticRef<void*>(0x015F73B0);
            Core::Hook::CallMethod<void>(0x0098E460, modelPtrs[phoneModel]);
            selfBytes[0x2A] = 1;
            if (Core::Hook::CallMethod<uint8_t>(0x00438870, *reinterpret_cast<void**>(selfBytes + 0x08), ped, 1, nullptr) != 0) {
                void* mem = TaskPoolAlloc();
                if (mem) {
                    uint32_t animHash = Core::Hook::Call<uint32_t>(0x00A1EBD0, ped);
                    retTask = Core::Hook::CallMethod<void*>(
                        0x00A623C0, mem, animHash, animSlot,
                        Core::StaticRef<float>(0x00DCB2A0), 0x642, "PhoneIn", 0, 1.0f, 0.0f);
                } else {
                    retTask = nullptr;
                }
            }
        }
    }

    if (pedBytes[0x218] == 0 && pedBytes[0x219] != 0) {
        void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
        if (subTask && CallVMethod<int32_t>(subTask, 3) == 0x643) {
            void* p = Core::Hook::CallMethod<void*>(0x009BE5D0, ped);
            if (p && Core::Hook::CallMethod<uint8_t>(0x00426780, reinterpret_cast<uint8_t*>(p) + 0x26C8) != 0) {
                *reinterpret_cast<uint32_t*>(pedBytes + 0x270) |= 0x80000000u;
            }
        }
    }

    if (pedBytes[0x218] == 0 && pedBytes[0x219] != 0 && Core::StaticRef<int32_t>(0x010F8044) >= 1) {
        int32_t a2 = 0x180;
        bool checkVoice = false;
        if ((pedBytes[0x26C] & 4u) != 0u) {
            auto* veh = reinterpret_cast<uint8_t*>(*reinterpret_cast<void**>(pedBytes + 0xB40));
            if (veh && *reinterpret_cast<int32_t*>(veh + 0x1354) == 1 &&
                Core::Hook::CallMethod<uint8_t>(0x009C5D60, veh, ped) != 0) {
                alignas(16) Vec4 vel{};
                float* v = CallVMethod<float*>(veh, 59, &vel);
                float speedSq = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
                float thr1 = Core::StaticRef<float>(0x00D50964);
                float steer = *reinterpret_cast<float*>(veh + 0x10C8);
                if (speedSq < thr1 || (steer == 0.0f && speedSq < Core::StaticRef<float>(0x00DCB2A0))) {
                    int16_t vehModel = *reinterpret_cast<int16_t*>(veh + 0x2E);
                    auto** modelPtrs = &Core::StaticRef<uint8_t*>(0x015F73B0);
                    int32_t a1 = *reinterpret_cast<int32_t*>(modelPtrs[vehModel] + 0xC4);
                    int32_t voiceId = Core::Hook::Call<int32_t>(0x008A6E40, a1, &a2, ped, veh, 0, 0, 0, 1);
                    if (voiceId != -1) {
                        Core::Hook::CallMethod<void>(0x00A28910, self, ped, voiceId, a2, 2, Core::StaticRef<float>(0x00D5829C));
                        return retTask;
                    }
                }
                checkVoice = true;
            }
        }
        (void)checkVoice;
        auto* p10 = *reinterpret_cast<uint8_t**>(selfBytes + 0x10);
        if (p10) {
            *reinterpret_cast<uint32_t*>(p10 + 0x04) |= 0x400000u;
        }
        Core::Hook::CallMethod<void>(0x00A28710, self, Core::StaticRef<float>(0x00EBE008));
    }

    return retTask;
}

// ============================================================================
// CTaskComplexUseWaterCannon (vt = 0x00E9EFEC, type = 109)
// ============================================================================

void* __fastcall Hook_CTaskComplexUseWaterCannon_ScalarDtor(void* self, void*, uint8_t flags) {
    *reinterpret_cast<void**>(self) = &Core::StaticRef<uintptr_t>(0x00E9EFEC);
    Core::Hook::CallMethod<void>(0x00A28B00, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexUseWaterCannon_Clone(void* self, void*) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    int32_t val14 = *reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(self) + 0x14);
    Core::Hook::CallMethod<void>(0x00A28AF0, mem);
    *reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(mem) + 0x14) = val14;
    *reinterpret_cast<void**>(mem) = &Core::StaticRef<uintptr_t>(0x00E9EFEC);
    return mem;
}

int32_t __fastcall Hook_CTaskComplexUseWaterCannon_GetTaskType(void*, void*) {
    return 109;
}

void* __fastcall Hook_CTaskComplexUseWaterCannon_CreateNextSubTask(void* self, void*, void*) {
    void* subTask = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(self) + 0x08);
    CallVMethod<int32_t>(subTask, 3);
    return nullptr;
}

void* __fastcall Hook_CTaskComplexUseWaterCannon_CreateFirstSubTask(void*, void*, void* ped) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    void* veh = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(ped) + 0xB40);
    return Core::Hook::CallMethod<void*>(0x009B74F0, mem, veh, 0);
}

void* __fastcall Hook_CTaskComplexUseWaterCannon_ControlSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    if (CallVMethod<int32_t>(subTask, 3) == 0x2C5) {
        if (Invoke_EcxEdx_1Arg(&Core::StaticRef<uint8_t>(0x0044C3F0), subTask, self, ped) != 0) {
            void* mem = TaskPoolAlloc();
            if (!mem) {
                return nullptr;
            }
            void* veh = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(ped) + 0xB40);
            return Core::Hook::CallMethod<void*>(0x009B78A0, mem, veh, 0);
        }
    }
    return subTask;
}

// ============================================================================
// CTaskComplexWaitAtAttractor (vt = 0x00D8686C, type = 234)
// ============================================================================

void* __fastcall Hook_CTaskComplexWaitAtAttractor_ScalarDtor(void* self, void*, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00A1E340, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexWaitAtAttractor_Clone(void* self, void*) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    auto* src = reinterpret_cast<uint8_t*>(self);
    return Core::Hook::CallMethod<void*>(
        0x00A1E310, mem,
        *reinterpret_cast<int32_t*>(src + 0x14),
        *reinterpret_cast<int32_t*>(src + 0x18));
}

int32_t __fastcall Hook_CTaskComplexWaitAtAttractor_GetTaskType(void*, void*) {
    return 234;
}

void* __fastcall Hook_CTaskComplexWaitAtAttractor_CreateFirstSubTask(void*, void*, void*) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00A1D730, mem, 0, 1, 0, Core::StaticRef<float>(0x00D5829C));
}

// ============================================================================
// CTaskComplexWaitForBus (vt = 0x00D86974, type = 237)
// ============================================================================

void* __fastcall Hook_CTaskComplexWaitForBus_ScalarDtor(void* self, void*, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00A1E4A0, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexWaitForBus_Clone(void*, void*) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00A1E470, mem);
}

int32_t __fastcall Hook_CTaskComplexWaitForBus_GetTaskType(void*, void*) {
    return 237;
}

void* __fastcall Hook_CTaskComplexWaitForBus_CreateNextSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    int32_t subType = CallVMethod<int32_t>(subTask, 3);

    if (subType == 0xEE) {
        void* bus = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(subTask) + 0x14);
        *reinterpret_cast<void**>(selfBytes + 0x14) = bus;
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00A2BCF0, mem, bus, -4, 0x1B, 0, 0.0f);
    }

    if (subType == 0x2DE) {
        *reinterpret_cast<uint32_t*>(pedBytes + 0x260) |= 0x10000000u;
        *reinterpret_cast<uint32_t*>(pedBytes + 0x24) |= 0x400u;
        auto* busBytes = reinterpret_cast<uint8_t*>(*reinterpret_cast<void**>(selfBytes + 0x14));
        auto* driver = *reinterpret_cast<uint8_t**>(busBytes + 0xFA0);
        if (driver && driver[0x219] != 0) {
            Core::Hook::CallMethod<void>(0x00A1D690, driver);
        }
        return nullptr;
    }

    return nullptr;
}

void* __fastcall Hook_CTaskComplexWaitForBus_CreateFirstSubTask(void*, void*, void*) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00A1E4B0, mem);
}

// ============================================================================
// CTaskComplexWaitForCondition (vt = 0x00D6EEC4)
// ============================================================================

void* __fastcall Hook_CTaskComplexWaitForCondition_ScalarDtor(void* self, void*, uint8_t flags) {
    *reinterpret_cast<void**>(self) = &Core::StaticRef<uintptr_t>(0x00D6EEC4);
    Core::Hook::CallMethod<void>(0x00A28B00, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexWaitForCondition_CreateFirstSubTask(void* self, void*, void* ped) {
    if (CallVMethod<uint8_t>(self, 21, ped) == 0) {
        void* mem = TaskPoolAlloc();
        if (mem) {
            return Core::Hook::CallMethod<void*>(0x0097F590, mem, 0, Core::StaticRef<float>(0x00EBDED4), 0, 0, 0, 0x0C);
        }
    }
    return nullptr;
}

void* __fastcall Hook_CTaskComplexWaitForCondition_ControlSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    if (CallVMethod<uint8_t>(self, 21, ped) != 0) {
        if ((selfBytes[0x0C] & 1u) == 0u) {
            if (CallVMethod<uint8_t>(self, 5, ped, 1, nullptr) == 0) {
                return *reinterpret_cast<void**>(selfBytes + 0x08);
            }
            *reinterpret_cast<uint32_t*>(selfBytes + 0x0C) |= 2u;
        }
        return nullptr;
    }
    return *reinterpret_cast<void**>(selfBytes + 0x08);
}

// ============================================================================
// CTaskComplexWaitForDryWeather (vt = 0x00D8691C, type = 236)
// ============================================================================

void* __fastcall Hook_CTaskComplexWaitForDryWeather_ScalarDtor(void* self, void*, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00A1E440, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexWaitForDryWeather_Clone(void*, void*) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00A1E420, mem);
}

int32_t __fastcall Hook_CTaskComplexWaitForDryWeather_GetTaskType(void*, void*) {
    return 236;
}

void* __fastcall Hook_CTaskComplexWaitForDryWeather_CreateNextSubTask(void* self, void*, void* ped) {
    if (Core::StaticRef<float>(0x016394E4) < Core::StaticRef<float>(0x00DCB2A8)) {
        return nullptr;
    }
    return CallVMethod<void*>(self, 19, ped);
}

void* __fastcall Hook_CTaskComplexWaitForDryWeather_CreateFirstSubTask(void*, void*, void*) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00A1D730, mem, 0x3E8, 0, 0, Core::StaticRef<float>(0x00D5829C));
}

// ============================================================================
// CTaskComplexWalkRoundEntity (vt = 0x00D9093C, type = 517)
// ============================================================================

void* __fastcall Hook_CTaskComplexWalkRoundEntity_ScalarDtor(void* self, void*, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00AAC350, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexWalkRoundEntity_Clone(void* self, void*) {
    auto* src = reinterpret_cast<uint8_t*>(self);
    void* mem = TaskPoolAlloc();
    void* cloned = nullptr;
    if (mem) {
        uint8_t flag = (src[0x9C] >> 1) & 1u;
        cloned = Core::Hook::CallMethod<void*>(
            0x00AAAE60, mem,
            *reinterpret_cast<float*>(src + 0x18),
            src + 0x20,
            *reinterpret_cast<void**>(src + 0x70),
            static_cast<uint32_t>(flag));
    }
    if (cloned) {
        auto* dst = reinterpret_cast<uint8_t*>(cloned);
        uint32_t srcF = *reinterpret_cast<uint32_t*>(src + 0x9C);
        uint32_t dstF = *reinterpret_cast<uint32_t*>(dst + 0x9C);
        constexpr uint32_t kMask = 0x08u | 0x10u | 0x20u | 0x40u;
        *reinterpret_cast<uint32_t*>(dst + 0x9C) = (dstF & ~kMask) | (srcF & kMask);
        *reinterpret_cast<float*>(dst + 0x90) = *reinterpret_cast<float*>(src + 0x90);
        *reinterpret_cast<uint32_t*>(dst + 0x8C) = *reinterpret_cast<uint32_t*>(src + 0x8C);
    }
    return cloned;
}

int32_t __fastcall Hook_CTaskComplexWalkRoundEntity_GetTaskType(void*, void*) {
    return 517;
}

uint8_t __fastcall Hook_CTaskComplexWalkRoundEntity_MakeAbortable(void* self, void*, void* ped, int32_t priority, void* pEvent) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    if (pEvent) {
        int32_t evType = CallVMethod<int32_t>(pEvent, 1);
        void* ent70 = *reinterpret_cast<void**>(selfBytes + 0x70);
        if (evType == 0x38 && *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(pEvent) + 0x18) == ent70) {
            return 0;
        }
        if (evType == 0x2C && *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(pEvent) + 0x18) == ent70) {
            return 0;
        }
        if (evType == 1 &&
            *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(pEvent) + 0x14) == ent70 &&
            *reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(pEvent) + 0x0C) == *reinterpret_cast<uint32_t*>(selfBytes + 0x8C)) {
            return 0;
        }
    }

    void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
    auto* subBytes = reinterpret_cast<uint8_t*>(subTask);
    if ((subBytes[0x0C] & 1u) == 0u) {
        if (CallVMethod<uint8_t>(subTask, 5, ped, priority, pEvent) == 0) {
            return 0;
        }
        *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
    }
    return 1;
}

void* __fastcall Hook_CTaskComplexWalkRoundEntity_CreateNextSubTask(void* self, void*, void* ped) {
    return Core::Hook::CallMethod<void*>(0x00AABFD0, self, 0x516, ped);
}

void* __fastcall Hook_CTaskComplexWalkRoundEntity_CreateFirstSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    uint32_t& flags = *reinterpret_cast<uint32_t*>(selfBytes + 0x9C);
    if ((flags & 4u) != 0u) {
        flags &= ~4u;
        auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;
        std::memcpy(selfBytes + 0x30, pedPos, sizeof(Vec4));
    }

    *reinterpret_cast<int32_t*>(selfBytes + 0x78) = Core::StaticRef<int32_t>(0x011DDE74);
    *reinterpret_cast<int32_t*>(selfBytes + 0x7C) = *reinterpret_cast<int32_t*>(selfBytes + 0x88);
    selfBytes[0x80] = 1;

    auto* ent70 = reinterpret_cast<uint8_t*>(*reinterpret_cast<void**>(selfBytes + 0x70));
    auto* entMat = *reinterpret_cast<float**>(ent70 + 0x20);
    float* entPos = entMat ? (entMat + 12) : reinterpret_cast<float*>(ent70 + 0x10);
    std::memcpy(selfBytes + 0x40, entPos, sizeof(Vec4));

    if (!entMat) {
        Core::Hook::CallMethod<void>(0x009EA460, ent70);
        entMat = *reinterpret_cast<float**>(ent70 + 0x20);
        Core::Hook::CallMethod<void>(0x009E9440, ent70 + 0x10, entMat);
        entMat = *reinterpret_cast<float**>(ent70 + 0x20);
    }
    std::memcpy(selfBytes + 0x50, entMat, sizeof(Vec4));
    std::memcpy(selfBytes + 0x60, entMat + 8, sizeof(Vec4));

    alignas(16) uint8_t routeCtx[0x80]{};
    auto* pedMat = *reinterpret_cast<float**>(pedBytes + 0x20);
    Core::Hook::CallMethod<void>(0x008ECD30, routeCtx, ent70, pedMat[14], Core::StaticRef<float>(0x00D6D870),
        0, 0, 0, 0, 0, 0);
    *reinterpret_cast<int32_t*>(selfBytes + 0x94) = Core::Hook::CallMethod<int32_t>(0x008E7B20, routeCtx, pedMat + 12);
    *reinterpret_cast<int32_t*>(selfBytes + 0x98) = Core::Hook::CallMethod<int32_t>(0x008E7B20, routeCtx, selfBytes + 0x20);

    auto& routePool = Core::StaticRef<void*>(0x01706E80);
    auto*& route74 = *reinterpret_cast<int32_t**>(selfBytes + 0x74);
    if (!route74) {
        int32_t* p = Core::Hook::CallMethod<int32_t*>(0x0096D520, routePool);
        if (p) {
            *p = 0;
        }
        route74 = p;
    }

    uint32_t queryFlags = 0;
    uint32_t curFlags = *reinterpret_cast<uint32_t*>(selfBytes + 0x9C);
    if ((curFlags & 0x10u) != 0u) {
        queryFlags = 6u;
    }
    if ((curFlags & 0x20u) != 0u) {
        queryFlags |= 8u;
    }
    if ((curFlags & 0x40u) != 0u) {
        queryFlags |= 0x80u;
    }

    int32_t* newRoute = Core::Hook::CallMethod<int32_t*>(0x0096D520, routePool);
    if (newRoute) {
        *newRoute = 0;
    }

    uint32_t flagBit3 = (curFlags >> 3) & 1u;
    int32_t res = Core::Hook::Call<int32_t>(
        0x008EDBA0, ped, pedMat + 12, ent70, selfBytes + 0x20, selfBytes + 0x20,
        newRoute, queryFlags, 0, flagBit3, *reinterpret_cast<int32_t*>(selfBytes + 0x8C));

    if (res == 5) {
        if ((selfBytes[0x9C] & 4u) == 0u && route74 && *route74 > 0) {
            if (newRoute) {
                Core::Hook::CallMethod<void>(0x00C79660, routePool, newRoute);
            }
            return *reinterpret_cast<void**>(selfBytes + 0x08);
        }
    } else if (res == 0) {
        if (newRoute) {
            Core::Hook::CallMethod<void>(0x00C79660, routePool, newRoute);
        }
        if (route74) {
            *route74 = 0;
        }
        if ((selfBytes[0x9C] & 4u) != 0u) {
            return Core::Hook::CallMethod<void*>(0x00AABFD0, self, 0x384, ped);
        }
        return Core::Hook::CallMethod<void*>(0x00AABFD0, self, 0x516, ped);
    }

    if (route74) {
        Core::Hook::CallMethod<void>(0x00C79660, routePool, route74);
    }
    route74 = newRoute;
    if (newRoute) {
        float* dstSlot = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(newRoute) + ((*newRoute) << 4));
        std::memcpy(dstSlot, selfBytes + 0x20, sizeof(Vec4));
    }
    return Core::Hook::CallMethod<void*>(0x00AABFD0, self, 0x389, ped);
}

void* __fastcall Hook_CTaskComplexWalkRoundEntity_ControlSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    void* ent70 = *reinterpret_cast<void**>(selfBytes + 0x70);
    if (!ent70) {
        return nullptr;
    }

    uint32_t flags = *reinterpret_cast<uint32_t*>(selfBytes + 0x9C);
    if ((flags & 0x80u) != 0u) {
        return nullptr;
    }

    if ((flags & 2u) != 0u) {
        Core::Hook::CallMethod<void>(0x0089D030, ped, 1);
        auto* entBytes = reinterpret_cast<uint8_t*>(ent70);
        auto* entMat = *reinterpret_cast<float**>(entBytes + 0x20);
        float* entPos = entMat ? (entMat + 12) : reinterpret_cast<float*>(entBytes + 0x10);
        auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;

        float dx1 = entPos[0] - pedPos[0];
        float dy1 = entPos[1] - pedPos[1];
        float dz1 = entPos[2] - pedPos[2];
        float len1Sq = dx1 * dx1 + dy1 * dy1 + dz1 * dz1;
        float inv1 = (len1Sq != 0.0f) ? (Core::StaticRef<float>(0x00D50398) / std::sqrt(len1Sq)) : 0.0f;

        float dx2 = *reinterpret_cast<float*>(selfBytes + 0x20) - pedPos[0];
        float dy2 = *reinterpret_cast<float*>(selfBytes + 0x24) - pedPos[1];
        float dz2 = *reinterpret_cast<float*>(selfBytes + 0x28) - pedPos[2];
        float len2Sq = dx2 * dx2 + dy2 * dy2 + dz2 * dz2;
        float inv2 = (len2Sq != 0.0f) ? (Core::StaticRef<float>(0x00D50398) / std::sqrt(len2Sq)) : 0.0f;

        float dot = (dx1 * inv1) * (dx2 * inv2) + (dy1 * inv1) * (dy2 * inv2) + (dz1 * inv1) * (dz2 * inv2);
        void* lookTarget = (dot > Core::StaticRef<float>(0x00EBE228)) ? static_cast<void*>(entPos) : static_cast<void*>(selfBytes + 0x20);
        Core::Hook::CallMethod<void>(0x0089D130, ped, lookTarget);
    }

    auto* entBytes = reinterpret_cast<uint8_t*>(ent70);
    if ((*reinterpret_cast<uint32_t*>(entBytes + 0x28) & 0x3C0u) == 0xC0u) {
        auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;
        float dx = pedPos[0] - *reinterpret_cast<float*>(selfBytes + 0x30);
        float dy = pedPos[1] - *reinterpret_cast<float*>(selfBytes + 0x34);
        if ((dx * dx + dy * dy) > *reinterpret_cast<float*>(selfBytes + 0x84)) {
            if (Core::Hook::CallMethod<uint8_t>(0x00438870, *reinterpret_cast<void**>(selfBytes + 0x08), ped, 1, nullptr) != 0) {
                return nullptr;
            }
        }
    }

    auto* intel = *reinterpret_cast<uint8_t**>(pedBytes + 0x224);
    if (*reinterpret_cast<int32_t*>(intel + 0x264) >= Core::StaticRef<int32_t>(0x00D81C68)) {
        alignas(16) uint8_t evObj[0x40]{};
        int32_t selfType = CallVMethod<int32_t>(self, 3);
        Core::Hook::CallMethod<void>(0x0091A1A0, evObj, selfType);
        Core::Hook::CallMethod<void>(0x00AA80D0, intel + 0x84, evObj, 0, 1);
        void* ret = *reinterpret_cast<void**>(selfBytes + 0x08);
        Core::Hook::CallMethod<void>(0x0091A1E0, evObj);
        return ret;
    }

    void* curSub = *reinterpret_cast<void**>(selfBytes + 0x08);
    bool needUpdate = false;
    if (Core::Hook::CallMethod<uint8_t>(0x00438930, selfBytes + 0x78) != 0) {
        *reinterpret_cast<int32_t*>(selfBytes + 0x78) = Core::StaticRef<int32_t>(0x011DDE74);
        *reinterpret_cast<int32_t*>(selfBytes + 0x7C) = *reinterpret_cast<int32_t*>(selfBytes + 0x88);
        selfBytes[0x80] = 1;

        alignas(16) uint8_t routeCtx[0x80]{};
        auto* pedMat = *reinterpret_cast<float**>(pedBytes + 0x20);
        Core::Hook::CallMethod<void>(0x008ECD30, routeCtx, ent70, pedMat[14], Core::StaticRef<float>(0x00D6D870),
            0, 0, 0, 0, 0, 0);
        int32_t r1 = Core::Hook::CallMethod<int32_t>(0x008E7B20, routeCtx, pedMat + 12);
        int32_t r2 = Core::Hook::CallMethod<int32_t>(0x008E7B20, routeCtx, selfBytes + 0x20);

        if (Core::Hook::CallMethod<uint8_t>(0x00AAA9B0, self) != 0 ||
            *reinterpret_cast<int32_t*>(selfBytes + 0x94) != r1 ||
            *reinterpret_cast<int32_t*>(selfBytes + 0x98) != r2) {
            needUpdate = true;
        }
        *reinterpret_cast<int32_t*>(selfBytes + 0x94) = r1;
        *reinterpret_cast<int32_t*>(selfBytes + 0x98) = r2;
    }

    if ((selfBytes[0x9C] & 1u) != 0u || needUpdate) {
        if (Core::Hook::CallMethod<uint8_t>(0x00438870, *reinterpret_cast<void**>(selfBytes + 0x08), ped, 1, nullptr) != 0) {
            return CallVMethod<void*>(self, 19, ped);
        }
    }

    return curSub;
}

// ============================================================================
// CTaskComplexWalkRoundFire (vt = 0x00D90814, type = 514)
// ============================================================================

void* __fastcall Hook_CTaskComplexWalkRoundFire_ScalarDtor(void* self, void*, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00AAA940, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexWalkRoundFire_Clone(void* self, void*) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    auto* src = reinterpret_cast<uint8_t*>(self);
    return Core::Hook::CallMethod<void*>(
        0x00AAA8E0, mem,
        *reinterpret_cast<int32_t*>(src + 0x14),
        src + 0x20,
        *reinterpret_cast<float*>(src + 0x30),
        src + 0x40);
}

int32_t __fastcall Hook_CTaskComplexWalkRoundFire_GetTaskType(void*, void*) {
    return 514;
}

void* __fastcall Hook_CTaskComplexWalkRoundFire_CreateFirstSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedPos = *reinterpret_cast<float**>(reinterpret_cast<uint8_t*>(ped) + 0x20) + 12;
    std::memcpy(selfBytes + 0x50, pedPos, sizeof(Vec4));

    alignas(16) Vec4 destPos{};
    Core::Hook::CallMethod<void>(0x00AAADF0, self, ped, &destPos);

    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(
        0x00A135D0, mem,
        *reinterpret_cast<int32_t*>(selfBytes + 0x14),
        &destPos,
        Core::StaticRef<float>(0x00D84E14),
        0, 0);
}

void* __fastcall Hook_CTaskComplexWalkRoundFire_ControlSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    alignas(16) Vec4 destPos{};
    Core::Hook::CallMethod<void>(0x00AAADF0, self, ped, &destPos);

    auto* subTaskBytes = reinterpret_cast<uint8_t*>(*reinterpret_cast<void**>(selfBytes + 0x08));
    auto* inner14 = *reinterpret_cast<void**>(subTaskBytes + 0x14);
    CallVMethod<void>(inner14, 9, ped, &destPos, 0);
    return *reinterpret_cast<void**>(selfBytes + 0x08);
}

// ============================================================================
// CTaskComplexWalkWithPedScenario (vt = 0x00D6F4EC, type = 362)
// ============================================================================

void* __fastcall Hook_CTaskComplexWalkWithPedScenario_ScalarDtor(void* self, void*, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x008F72A0, self);
    if (flags & 1u) {
        TaskPoolFree(self);
    }
    return self;
}

void* __fastcall Hook_CTaskComplexWalkWithPedScenario_Clone(void* self, void*) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    auto* src = reinterpret_cast<uint8_t*>(self);
    return Core::Hook::CallMethod<void*>(
        0x008FB1D0, mem,
        *reinterpret_cast<int32_t*>(src + 0x14),
        *reinterpret_cast<int32_t*>(src + 0x18),
        *reinterpret_cast<int32_t*>(src + 0x1C));
}

int32_t __fastcall Hook_CTaskComplexWalkWithPedScenario_GetTaskType(void*, void*) {
    return 362;
}

void* __fastcall Hook_CTaskComplexWalkWithPedScenario_Slot7(void* self, void*, void*) {
    void* mgr = Core::Hook::CallMethod<void*>(0x0096D520, Core::StaticRef<void*>(0x01706E8C));
    if (!mgr) {
        return nullptr;
    }
    int32_t scenType = *reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(self) + 0x14);
    return Core::Hook::CallMethod<void*>(0x00C76C10, mgr, 1, scenType);
}

void* __fastcall Hook_CTaskComplexWalkWithPedScenario_CreateNextSubTask(void* self, void*, void* ped) {
    return CallVMethod<void*>(self, 19, ped);
}

void* __fastcall Hook_CTaskComplexWalkWithPedScenario_CreateFirstSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    if (*reinterpret_cast<void**>(selfBytes + 0x1C) == nullptr) {
        alignas(16) uint8_t iter[0x40]{};
        auto* pedPos = *reinterpret_cast<float**>(pedBytes + 0x20) + 12;
        Core::Hook::CallMethod<void>(0x009E9090, iter, 3, ped, pedPos, Core::StaticRef<float>(0x00DCB2A4));
        void* ent = Core::Hook::CallMethod<void*>(0x009E9340, iter);
        Core::Hook::CallMethod<void>(0x008F53D0, self, ent);
        if (*reinterpret_cast<void**>(selfBytes + 0x1C) == nullptr) {
            Core::Hook::Call<void>(0x00C28820);
            return nullptr;
        }
        Core::Hook::Call<void>(0x00C28820);
    }

    auto* ent1C = reinterpret_cast<uint8_t*>(*reinterpret_cast<void**>(selfBytes + 0x1C));
    auto* mat = *reinterpret_cast<float**>(ent1C + 0x20);
    float* posPtr = mat ? (mat + 12) : reinterpret_cast<float*>(ent1C + 0x10);
    std::memcpy(selfBytes + 0x30, posPtr, sizeof(Vec4));

    void* tMem = TaskPoolAlloc();
    void* moveTask = tMem
        ? Core::Hook::CallMethod<void*>(0x00A17470, tMem, *reinterpret_cast<void**>(selfBytes + 0x1C))
        : nullptr;

    void* seqMem = TaskPoolAlloc();
    if (!seqMem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00A1D830, seqMem, moveTask, nullptr, nullptr, 0.0f);
}

void* __fastcall Hook_CTaskComplexWalkWithPedScenario_ControlSubTask(void* self, void*, void* ped) {
    auto* selfBytes = reinterpret_cast<uint8_t*>(self);
    auto* pedBytes = reinterpret_cast<uint8_t*>(ped);

    auto* intel = *reinterpret_cast<uint8_t**>(pedBytes + 0x224);
    intel[0x2DC] = 1;

    if (*reinterpret_cast<void**>(selfBytes + 0x1C) == nullptr) {
        alignas(16) uint8_t iter[0x40]{};
        Core::Hook::CallMethod<void>(0x009E9090, iter, 3, ped, selfBytes + 0x30, 1.0f);
        void* ent = Core::Hook::CallMethod<void*>(0x009E9340, iter);
        Core::Hook::CallMethod<void>(0x008F53D0, self, ent);
        if (*reinterpret_cast<void**>(selfBytes + 0x1C) == nullptr) {
            void* subTask = *reinterpret_cast<void**>(selfBytes + 0x08);
            auto* subBytes = reinterpret_cast<uint8_t*>(subTask);
            if ((subBytes[0x0C] & 1u) == 0u) {
                if (CallVMethod<uint8_t>(subTask, 5, ped, 2, nullptr) != 0) {
                    *reinterpret_cast<uint32_t*>(subBytes + 0x0C) |= 2u;
                    Core::Hook::Call<void>(0x00C28820);
                    return nullptr;
                }
                Core::Hook::Call<void>(0x00C28820);
                return subTask;
            }
            Core::Hook::Call<void>(0x00C28820);
            return nullptr;
        }
        Core::Hook::Call<void>(0x00C28820);
    }

    auto* ent1C = reinterpret_cast<uint8_t*>(*reinterpret_cast<void**>(selfBytes + 0x1C));
    auto* mat = *reinterpret_cast<float**>(ent1C + 0x20);
    float* posPtr = mat ? (mat + 12) : reinterpret_cast<float*>(ent1C + 0x10);
    std::memcpy(selfBytes + 0x30, posPtr, sizeof(Vec4));
    return *reinterpret_cast<void**>(selfBytes + 0x08);
}

// ============================================================================
// CTaskInfo (vt = 0x00D7F264)
// ============================================================================

void* __fastcall Hook_CTaskInfo_ScalarDtor(void* self, void*, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x009A0300, self);
    if (flags & 1u) {
        TaskInfoPoolFree(self);
    }
    return self;
}

// ============================================================================
// CTaskInfoWithCloneTask (vt = 0x00D7F2AC)
// ============================================================================

void* __fastcall Hook_CTaskInfoWithCloneTask_ScalarDtor(void* self, void*, uint8_t flags) {
    *reinterpret_cast<void**>(self) = &Core::StaticRef<uintptr_t>(0x00D7F2AC);
    Core::Hook::CallMethod<void>(0x009A0300, self);
    if (flags & 1u) {
        TaskInfoPoolFree(self);
    }
    return self;
}

void __fastcall Hook_CTaskInfoWithCloneTask_Serialise1(void* self, void*, void* serializer) {
    Core::Hook::CallMethod<void>(0x004A1910, serializer, reinterpret_cast<uint8_t*>(self) + 0x14, 0x20);
}

void __fastcall Hook_CTaskInfoWithCloneTask_Serialise2(void* self, void*, void* serializer) {
    uint32_t val14 = *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(self) + 0x14);
    Core::Hook::CallMethod<void>(0x004A15C0, serializer, val14, 0x20);
}

void __fastcall Hook_CTaskInfoWithCloneTask_Serialise3(void*, void*, void* serializer) {
    Core::Hook::CallMethod<void>(0x004A1BF0, serializer, 0x20, 1);
}

uint8_t __fastcall Hook_CTaskInfoWithCloneTask_Compare(void* self, void*, void* serializer) {
    uint32_t val14 = *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(self) + 0x14);
    uint8_t a = Core::Hook::CallMethod<uint8_t>(0x004A1DA0, serializer, val14, 0x20, 0);
    uint8_t b = Core::Hook::CallMethod<uint8_t>(0x008B8740, self, serializer);
    return static_cast<uint8_t>(a | b);
}

void __fastcall Hook_CTaskInfoWithCloneTask_Log(void* self, void*, void* logger) {
    int32_t seqId = *reinterpret_cast<int32_t*>(reinterpret_cast<uint8_t*>(self) + 0x14);
    Core::Hook::Call<void>(0x00C28820, logger, 1, 1, "NetSequenceId - %d", seqId);
}

int32_t __fastcall Hook_CTaskInfoWithCloneTask_GetSize(void*, void*) {
    return Core::Hook::Call<int32_t>(0x007BDC00) + 0x20;
}

void __fastcall Hook_CTaskInfoWithCloneTask_SetSeqId(void* self, void*, uint32_t seqId) {
    *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(self) + 0x14) = seqId;
}

// ============================================================================
// CTaskSet (vt = 0x00D70E00)
// ============================================================================

void* __fastcall Hook_CTaskSet_ScalarDtor(void* self, void*, uint8_t flags) {
    *reinterpret_cast<void**>(self) = &Core::StaticRef<uintptr_t>(0x00D70E00);
    if (flags & 1u) {
        Core::Hook::Call<void>(0x005B1C10, self);
    }
    return self;
}

} // namespace

namespace Game::TasksComplexMiscB {

void Install() {
    // CTaskComplexSearchForPedOnFoot
    Core::Hook::Install(0x004562B0, &Hook_CTaskComplexSearchForPedOnFoot_ScalarDtor);
    Core::Hook::Install(0x00454510, &Hook_CTaskComplexSearchForPedOnFoot_Clone);
    Core::Hook::Install(0x00454580, &Hook_CTaskComplexSearchForPedOnFoot_GetTaskType);
    Core::Hook::Install(0x00456460, &Hook_CTaskComplexSearchForPedOnFoot_CreateNextSubTask);
    Core::Hook::Install(0x004562F0, &Hook_CTaskComplexSearchForPedOnFoot_CreateFirstSubTask);
    Core::Hook::Install(0x00456510, &Hook_CTaskComplexSearchForPedOnFoot_ControlSubTask);

    // CTaskComplexSeperate
    Core::Hook::Install(0x00A903E0, &Hook_CTaskComplexSeperate_ScalarDtor);
    Core::Hook::Install(0x00A899A0, &Hook_CTaskComplexSeperate_Clone);
    Core::Hook::Install(0x00A76B70, &Hook_CTaskComplexSeperate_GetTaskType);
    Core::Hook::Install(0x00A7BE20, &Hook_CTaskComplexSeperate_MakeAbortable);
    Core::Hook::Install(0x00A76B80, &Hook_CTaskComplexSeperate_CreateNextSubTask);
    Core::Hook::Install(0x00A7C3B0, &Hook_CTaskComplexSeperate_CreateFirstSubTask);
    Core::Hook::Install(0x00A899F0, &Hook_CTaskComplexSeperate_ControlSubTask);

    // CTaskComplexSetAndGuardArea (+ shared 0x00A1E860)
    Core::Hook::Install(0x00A8FC50, &Hook_CTaskComplexSetAndGuardArea_ScalarDtor);
    Core::Hook::Install(0x00A89360, &Hook_CTaskComplexSetAndGuardArea_Clone);
    Core::Hook::Install(0x00A76AB0, &Hook_CTaskComplexSetAndGuardArea_GetTaskType);
    Core::Hook::Install(0x00A893B0, &Hook_CTaskComplexSetAndGuardArea_CreateFirstSubTask);
    // [DUP_HOOK] Core::Hook::Install(0x00A1E860, &Hook_CTaskComplexReturnSubTask_ControlSubTask);

    // CTaskComplexShockingEvent (+ shared 0x00CC4B80)
    Core::Hook::Install(0x00CC5E70, &Hook_CTaskComplexShockingEvent_ScalarDtor);
    // [DUP_HOOK] Core::Hook::Install(0x00CC4B80, &Hook_CTaskComplexShockingEvent_MakeAbortable);

    // CTaskComplexShockingEventHurryAway
    Core::Hook::Install(0x00CC5F00, &Hook_CTaskComplexShockingEventHurryAway_ScalarDtor);
    Core::Hook::Install(0x00CC50D0, &Hook_CTaskComplexShockingEventHurryAway_Clone);
    Core::Hook::Install(0x004D43D0, &Hook_CTaskComplexShockingEventHurryAway_GetTaskType);
    Core::Hook::Install(0x00CC5640, &Hook_CTaskComplexShockingEventHurryAway_Slot7);
    Core::Hook::Install(0x00CC6070, &Hook_CTaskComplexShockingEventHurryAway_CreateNextSubTask);
    Core::Hook::Install(0x00CC5F30, &Hook_CTaskComplexShockingEventHurryAway_CreateFirstSubTask);
    Core::Hook::Install(0x00CC4CB0, &Hook_CTaskComplexShockingEventHurryAway_ControlSubTask);

    // CTaskComplexShockingEventWatch
    Core::Hook::Install(0x00CC5EA0, &Hook_CTaskComplexShockingEventWatch_ScalarDtor);
    Core::Hook::Install(0x00CC5490, &Hook_CTaskComplexShockingEventWatch_Clone);
    Core::Hook::Install(0x004D4280, &Hook_CTaskComplexShockingEventWatch_GetTaskType);
    Core::Hook::Install(0x00CC4780, &Hook_CTaskComplexShockingEventWatch_Slot6);
    Core::Hook::Install(0x00CC5130, &Hook_CTaskComplexShockingEventWatch_Slot7);
    // [DUP_HOOK] Core::Hook::Install(0x00CC47D0, &Hook_CTaskComplexShockingEventWatch_CreateNextSubTask);
    Core::Hook::Install(0x00CC5220, &Hook_CTaskComplexShockingEventWatch_CreateFirstSubTask);
    Core::Hook::Install(0x00CC48A0, &Hook_CTaskComplexShockingEventWatch_ControlSubTask);

    // CTaskComplexSitDownThenIdleThenStandUp
    Core::Hook::Install(0x00A25170, &Hook_CTaskComplexSitDownThenIdleThenStandUp_ScalarDtor);
    Core::Hook::Install(0x00A21C00, &Hook_CTaskComplexSitDownThenIdleThenStandUp_Clone);
    Core::Hook::Install(0x004D1800, &Hook_CTaskComplexSitDownThenIdleThenStandUp_GetTaskType);
    Core::Hook::Install(0x00A251A0, &Hook_CTaskComplexSitDownThenIdleThenStandUp_MakeAbortable);
    Core::Hook::Install(0x00A26B20, &Hook_CTaskComplexSitDownThenIdleThenStandUp_CreateNextSubTask);
    Core::Hook::Install(0x00A25BD0, &Hook_CTaskComplexSitDownThenIdleThenStandUp_CreateFirstSubTask);
    Core::Hook::Install(0x00A22DB0, &Hook_CTaskComplexSitDownThenIdleThenStandUp_ControlSubTask);

    // CTaskComplexSitIdle
    Core::Hook::Install(0x00A25110, &Hook_CTaskComplexSitIdle_ScalarDtor);
    Core::Hook::Install(0x00A21B50, &Hook_CTaskComplexSitIdle_Clone);
    Core::Hook::Install(0x00A1DEC0, &Hook_CTaskComplexSitIdle_GetTaskType);
    Core::Hook::Install(0x00A269B0, &Hook_CTaskComplexSitIdle_MakeAbortable);
    Core::Hook::Install(0x00A21B90, &Hook_CTaskComplexSitIdle_CreateFirstSubTask);
    Core::Hook::Install(0x00A22770, &Hook_CTaskComplexSitIdle_CreateNextSubTask);
    Core::Hook::Install(0x00A22610, &Hook_CTaskComplexSitIdle_ControlSubTask);
    Core::Hook::Install(0x00A227F0, &Hook_CTaskComplexSitIdle_Slot21);

    // CTaskComplexStandGuard
    Core::Hook::Install(0x00A8FC80, &Hook_CTaskComplexStandGuard_ScalarDtor);
    Core::Hook::Install(0x00A89510, &Hook_CTaskComplexStandGuard_Clone);
    Core::Hook::Install(0x00A76AD0, &Hook_CTaskComplexStandGuard_GetTaskType);
    Core::Hook::Install(0x00A7BA70, &Hook_CTaskComplexStandGuard_MakeAbortable);
    Core::Hook::Install(0x00A8FD50, &Hook_CTaskComplexStandGuard_CreateNextSubTask);
    Core::Hook::Install(0x00A8FCB0, &Hook_CTaskComplexStandGuard_CreateFirstSubTask);
    Core::Hook::Install(0x00A8FF70, &Hook_CTaskComplexStandGuard_ControlSubTask);
    Core::Hook::Install(0x00A76AE0, &Hook_CTaskComplexStandGuard_Slot21);

    // CTaskComplexStationaryScenario (+ shared scenario slots 0x008F52D0 / 0x008F5340)
    Core::Hook::Install(0x008FE3D0, &Hook_CTaskComplexStationaryScenario_ScalarDtor);
    Core::Hook::Install(0x008F8870, &Hook_CTaskComplexStationaryScenario_Clone);
    Core::Hook::Install(0x004D8B70, &Hook_CTaskComplexStationaryScenario_GetTaskType);
    Core::Hook::Install(0x008F67F0, &Hook_CTaskComplexStationaryScenario_MakeAbortable);
    Core::Hook::Install(0x008F5700, &Hook_CTaskComplexStationaryScenario_Slot6);
    Core::Hook::Install(0x008F89F0, &Hook_CTaskComplexStationaryScenario_CreateNextSubTask);
    Core::Hook::Install(0x008F8A90, &Hook_CTaskComplexStationaryScenario_CreateFirstSubTask);
    Core::Hook::Install(0x008F9110, &Hook_CTaskComplexStationaryScenario_ControlSubTask);
    // [DUP_HOOK] Core::Hook::Install(0x008F52D0, &Hook_CTaskComplexScenario_Slot21);
    // [DUP_HOOK] Core::Hook::Install(0x008F5340, &Hook_CTaskComplexScenario_Slot22);

    // CTaskComplexTrackEntity (+ shared 0x008F6FD0)
    Core::Hook::Install(0x00AB3AB0, &Hook_CTaskComplexTrackEntity_ScalarDtor);
    Core::Hook::Install(0x00AB3140, &Hook_CTaskComplexTrackEntity_Clone);
    // [DUP_HOOK] Core::Hook::Install(0x00AB2B00, &Hook_CTaskComplexTrackEntity_GetTaskType);
    // [DUP_HOOK] Core::Hook::Install(0x008F6FD0, &Hook_CTaskComplexTrackOrWalk_MakeAbortable);
    Core::Hook::Install(0x00AB31B0, &Hook_CTaskComplexTrackEntity_CreateNextSubTask);
    // [DUP_HOOK] Core::Hook::Install(0x00AB2B10, &Hook_CTaskComplexTrackEntity_CreateFirstSubTask);
    Core::Hook::Install(0x00AB32D0, &Hook_CTaskComplexTrackEntity_ControlSubTask);

    // CTaskComplexTreatAccident
    Core::Hook::Install(0x00448E70, &Hook_CTaskComplexTreatAccident_ScalarDtor);
    Core::Hook::Install(0x00448710, &Hook_CTaskComplexTreatAccident_Clone);
    Core::Hook::Install(0x00448750, &Hook_CTaskComplexTreatAccident_GetTaskType);
    // [DUP_HOOK] Core::Hook::Install(0x004486F0, &Hook_CTaskComplexTreatAccident_Slot6);
    Core::Hook::Install(0x00449180, &Hook_CTaskComplexTreatAccident_CreateNextSubTask);
    Core::Hook::Install(0x004490C0, &Hook_CTaskComplexTreatAccident_CreateFirstSubTask);
    Core::Hook::Install(0x00449250, &Hook_CTaskComplexTreatAccident_ControlSubTask);

    // CTaskComplexUseEffect
    Core::Hook::Install(0x00A25F70, &Hook_CTaskComplexUseEffect_ScalarDtor);
    Core::Hook::Install(0x00A21C70, &Hook_CTaskComplexUseEffect_Clone);
    Core::Hook::Install(0x004D1AA0, &Hook_CTaskComplexUseEffect_GetTaskType);
    Core::Hook::Install(0x00A20C80, &Hook_CTaskComplexUseEffect_MakeAbortable);
    Core::Hook::Install(0x00A1E2D0, &Hook_CTaskComplexUseEffect_CreateNextSubTask);
    Core::Hook::Install(0x00A23570, &Hook_CTaskComplexUseEffect_CreateFirstSubTask);
    Core::Hook::Install(0x00A20DB0, &Hook_CTaskComplexUseEffect_ControlSubTask);

    // CTaskComplexUseMobilePhone
    Core::Hook::Install(0x00A26150, &Hook_CTaskComplexUseMobilePhone_ScalarDtor);
    Core::Hook::Install(0x00A21E00, &Hook_CTaskComplexUseMobilePhone_Clone);
    Core::Hook::Install(0x00A1EB40, &Hook_CTaskComplexUseMobilePhone_GetTaskType);
    Core::Hook::Install(0x00A21080, &Hook_CTaskComplexUseMobilePhone_MakeAbortable);
    Core::Hook::Install(0x00A23A00, &Hook_CTaskComplexUseMobilePhone_CreateNextSubTask);
    Core::Hook::Install(0x00A23B80, &Hook_CTaskComplexUseMobilePhone_CreateFirstSubTask);
    Core::Hook::Install(0x00A23DC0, &Hook_CTaskComplexUseMobilePhone_ControlSubTask);

    // CTaskComplexUseWaterCannon
    Core::Hook::Install(0x0044C300, &Hook_CTaskComplexUseWaterCannon_ScalarDtor);
    Core::Hook::Install(0x004488B0, &Hook_CTaskComplexUseWaterCannon_Clone);
    Core::Hook::Install(0x004488F0, &Hook_CTaskComplexUseWaterCannon_GetTaskType);
    Core::Hook::Install(0x0044C340, &Hook_CTaskComplexUseWaterCannon_CreateNextSubTask);
    Core::Hook::Install(0x0044C350, &Hook_CTaskComplexUseWaterCannon_CreateFirstSubTask);
    Core::Hook::Install(0x0044C380, &Hook_CTaskComplexUseWaterCannon_ControlSubTask);

    // CTaskComplexWaitAtAttractor
    Core::Hook::Install(0x00A25FA0, &Hook_CTaskComplexWaitAtAttractor_ScalarDtor);
    Core::Hook::Install(0x00A21CA0, &Hook_CTaskComplexWaitAtAttractor_Clone);
    Core::Hook::Install(0x004D1FA0, &Hook_CTaskComplexWaitAtAttractor_GetTaskType);
    Core::Hook::Install(0x00A23640, &Hook_CTaskComplexWaitAtAttractor_CreateFirstSubTask);

    // CTaskComplexWaitForBus
    Core::Hook::Install(0x00A26030, &Hook_CTaskComplexWaitForBus_ScalarDtor);
    Core::Hook::Install(0x00A21D20, &Hook_CTaskComplexWaitForBus_Clone);
    Core::Hook::Install(0x00A1E490, &Hook_CTaskComplexWaitForBus_GetTaskType);
    Core::Hook::Install(0x00A238F0, &Hook_CTaskComplexWaitForBus_CreateNextSubTask);
    Core::Hook::Install(0x00A238D0, &Hook_CTaskComplexWaitForBus_CreateFirstSubTask);

    // CTaskComplexWaitForCondition
    Core::Hook::Install(0x00438C60, &Hook_CTaskComplexWaitForCondition_ScalarDtor);
    // [DUP_HOOK] Core::Hook::Install(0x008FB4A0, &Hook_CTaskComplexWaitForCondition_CreateFirstSubTask);
    // [DUP_HOOK] Core::Hook::Install(0x008F77D0, &Hook_CTaskComplexWaitForCondition_ControlSubTask);

    // CTaskComplexWaitForDryWeather
    Core::Hook::Install(0x00A26000, &Hook_CTaskComplexWaitForDryWeather_ScalarDtor);
    Core::Hook::Install(0x00A21D00, &Hook_CTaskComplexWaitForDryWeather_Clone);
    Core::Hook::Install(0x004D20E0, &Hook_CTaskComplexWaitForDryWeather_GetTaskType);
    Core::Hook::Install(0x00A1E450, &Hook_CTaskComplexWaitForDryWeather_CreateNextSubTask);
    Core::Hook::Install(0x00A23890, &Hook_CTaskComplexWaitForDryWeather_CreateFirstSubTask);

    // CTaskComplexWalkRoundEntity
    Core::Hook::Install(0x00AAC730, &Hook_CTaskComplexWalkRoundEntity_ScalarDtor);
    Core::Hook::Install(0x00AAB6D0, &Hook_CTaskComplexWalkRoundEntity_Clone);
    Core::Hook::Install(0x00AAAF00, &Hook_CTaskComplexWalkRoundEntity_GetTaskType);
    Core::Hook::Install(0x00AAAFE0, &Hook_CTaskComplexWalkRoundEntity_MakeAbortable);
    Core::Hook::Install(0x00AAC1A0, &Hook_CTaskComplexWalkRoundEntity_CreateNextSubTask);
    Core::Hook::Install(0x00AAC3A0, &Hook_CTaskComplexWalkRoundEntity_CreateFirstSubTask);
    Core::Hook::Install(0x00AAB0F0, &Hook_CTaskComplexWalkRoundEntity_ControlSubTask);

    // CTaskComplexWalkRoundFire
    Core::Hook::Install(0x00AAC320, &Hook_CTaskComplexWalkRoundFire_ScalarDtor);
    Core::Hook::Install(0x00AAB690, &Hook_CTaskComplexWalkRoundFire_Clone);
    Core::Hook::Install(0x00AAA930, &Hook_CTaskComplexWalkRoundFire_GetTaskType);
    Core::Hook::Install(0x00AABF10, &Hook_CTaskComplexWalkRoundFire_CreateFirstSubTask);
    Core::Hook::Install(0x00AABF90, &Hook_CTaskComplexWalkRoundFire_ControlSubTask);

    // CTaskComplexWalkWithPedScenario
    Core::Hook::Install(0x008FE4F0, &Hook_CTaskComplexWalkWithPedScenario_ScalarDtor);
    Core::Hook::Install(0x008FB230, &Hook_CTaskComplexWalkWithPedScenario_Clone);
    Core::Hook::Install(0x008F72B0, &Hook_CTaskComplexWalkWithPedScenario_GetTaskType);
    // [DUP_HOOK] Core::Hook::Install(0x008FB260, &Hook_CTaskComplexWalkWithPedScenario_Slot7);
    // [DUP_HOOK] Core::Hook::Install(0x008F5800, &Hook_CTaskComplexWalkWithPedScenario_CreateNextSubTask);
    Core::Hook::Install(0x008FB290, &Hook_CTaskComplexWalkWithPedScenario_CreateFirstSubTask);
    Core::Hook::Install(0x008F72C0, &Hook_CTaskComplexWalkWithPedScenario_ControlSubTask);

    // CTaskInfo
    Core::Hook::Install(0x009A96A0, &Hook_CTaskInfo_ScalarDtor);

    // CTaskInfoWithCloneTask
    Core::Hook::Install(0x009A9580, &Hook_CTaskInfoWithCloneTask_ScalarDtor);
    Core::Hook::Install(0x009A0330, &Hook_CTaskInfoWithCloneTask_Serialise1);
    Core::Hook::Install(0x009A0350, &Hook_CTaskInfoWithCloneTask_Serialise2);
    Core::Hook::Install(0x009A0370, &Hook_CTaskInfoWithCloneTask_Serialise3);
    Core::Hook::Install(0x009A0380, &Hook_CTaskInfoWithCloneTask_Compare);
    Core::Hook::Install(0x009A03B0, &Hook_CTaskInfoWithCloneTask_Log);
    Core::Hook::Install(0x009A03D0, &Hook_CTaskInfoWithCloneTask_GetSize);
    Core::Hook::Install(0x009A03E0, &Hook_CTaskInfoWithCloneTask_SetSeqId);

    // CTaskSet
    Core::Hook::Install(0x00916230, &Hook_CTaskSet_ScalarDtor);
}

} // namespace Game::TasksComplexMiscB
