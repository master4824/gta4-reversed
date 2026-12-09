#include "StdInc.h"
#include "Game/TasksComplexMiscA.h"
#include "Game/TaskTypes.h"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace {

inline void* TaskPoolAlloc() {
    return ::TaskPoolAlloc<uint8_t>();
}

template <typename T>
inline T& FieldAt(void* obj, size_t offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(obj) + offset);
}

template <typename T>
inline const T& FieldAt(const void* obj, size_t offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const uint8_t*>(obj) + offset);
}

template <typename Ret, size_t Slot, typename... Args>
inline Ret CallVMethod(void* obj, Args... args) {
    auto* vtbl = *reinterpret_cast<uintptr_t**>(obj);
    using Fn = Ret(__thiscall*)(void*, Args...);
    return reinterpret_cast<Fn>(vtbl[Slot])(obj, args...);
}

// ============================================================================
// Named .data / .rdata Globals (via Core::StaticRef)
// ============================================================================
inline uint32_t& g_GameTimeMs = Core::StaticRef<uint32_t>(0x011DDE74);
inline float& g_TimeStep = Core::StaticRef<float>(0x011DDE7C);
inline float& g_TimeStepNonClipped = Core::StaticRef<float>(0x011DDE8C);

inline void*& g_EventPool = Core::StaticRef<void*>(0x0152F4B4);
inline void*& g_Unk1548F88 = Core::StaticRef<void*>(0x01548F88);
inline int32_t& g_StreamingModuleId = Core::StaticRef<int32_t>(0x015F73A0);
inline int32_t& g_StreamingModuleId2 = Core::StaticRef<int32_t>(0x00F27324);
inline void*& g_Unk1706E8C = Core::StaticRef<void*>(0x01706E8C);
inline uint32_t& g_Unk10F8044 = Core::StaticRef<uint32_t>(0x010F8044);
inline uint32_t& g_Unk10C7C18 = Core::StaticRef<uint32_t>(0x010C7C18);
inline uint32_t& g_Unk1667C40 = Core::StaticRef<uint32_t>(0x01667C40);
inline uint8_t& g_Unk1724286 = Core::StaticRef<uint8_t>(0x01724286);
inline uint8_t& g_Unk18A8262 = Core::StaticRef<uint8_t>(0x018A8262);
inline uint8_t& g_UnkF2F066 = Core::StaticRef<uint8_t>(0x00F2F066);
inline uint8_t& g_UnkF40914 = Core::StaticRef<uint8_t>(0x00F40914);
inline int32_t& g_UnkF386B0 = Core::StaticRef<int32_t>(0x00F386B0);
inline int32_t& g_UnkD81C68 = Core::StaticRef<int32_t>(0x00D81C68);
inline int32_t& g_UnkF1CC68 = Core::StaticRef<int32_t>(0x00F1CC68);
inline uint32_t& g_UnkF22B8C = Core::StaticRef<uint32_t>(0x00F22B8C);
inline uint32_t& g_Unk1618058 = Core::StaticRef<uint32_t>(0x01618058);
inline int32_t& g_Unk161805C = Core::StaticRef<int32_t>(0x0161805C);
inline float& g_Unk1618060 = Core::StaticRef<float>(0x01618060);
inline uint8_t& g_Unk1618064 = Core::StaticRef<uint8_t>(0x01618064);
inline int32_t& g_Unk16180E8 = Core::StaticRef<int32_t>(0x016180E8);
inline int32_t& g_Unk16180EC = Core::StaticRef<int32_t>(0x016180EC);

inline float& g_FltD50398 = Core::StaticRef<float>(0x00D50398);
inline float& g_FltD503CC = Core::StaticRef<float>(0x00D503CC);
inline float& g_FltD50960 = Core::StaticRef<float>(0x00D50960);
inline float& g_FltD50964 = Core::StaticRef<float>(0x00D50964);
inline float& g_FltD54D94 = Core::StaticRef<float>(0x00D54D94);
inline float& g_FltD57060 = Core::StaticRef<float>(0x00D57060);
inline float& g_FltD5829C = Core::StaticRef<float>(0x00D5829C);
inline float& g_FltD59918 = Core::StaticRef<float>(0x00D59918);
inline float& g_FltD5A154 = Core::StaticRef<float>(0x00D5A154);
inline float& g_FltD5D694 = Core::StaticRef<float>(0x00D5D694);
inline float& g_FltD6B3BC = Core::StaticRef<float>(0x00D6B3BC);
inline float& g_FltD7817C = Core::StaticRef<float>(0x00D7817C);
inline float& g_FltD79274 = Core::StaticRef<float>(0x00D79274);
inline float& g_FltD7E2BC = Core::StaticRef<float>(0x00D7E2BC);
inline float& g_FltD805CC = Core::StaticRef<float>(0x00D805CC);
inline float& g_FltD805DC = Core::StaticRef<float>(0x00D805DC);
inline float& g_FltD805FC = Core::StaticRef<float>(0x00D805FC);
inline float& g_FltD80758 = Core::StaticRef<float>(0x00D80758);
inline float& g_FltD8075C = Core::StaticRef<float>(0x00D8075C);
inline float& g_FltD8076C = Core::StaticRef<float>(0x00D8076C);
inline float& g_FltD82338 = Core::StaticRef<float>(0x00D82338);
inline float& g_FltD842DC = Core::StaticRef<float>(0x00D842DC);
inline float& g_FltD842E0 = Core::StaticRef<float>(0x00D842E0);
inline float& g_FltD84E40 = Core::StaticRef<float>(0x00D84E40);
inline float& g_FltD84E44 = Core::StaticRef<float>(0x00D84E44);
inline float& g_FltD84E5C = Core::StaticRef<float>(0x00D84E5C);
inline float& g_FltD85DB0 = Core::StaticRef<float>(0x00D85DB0);
inline float& g_FltD86EEC = Core::StaticRef<float>(0x00D86EEC);
inline float& g_FltD8F340 = Core::StaticRef<float>(0x00D8F340);
inline float& g_FltD92AB0 = Core::StaticRef<float>(0x00D92AB0);
inline float& g_FltD93420 = Core::StaticRef<float>(0x00D93420);
inline float& g_FltD93944 = Core::StaticRef<float>(0x00D93944);
inline float& g_FltDAF864 = Core::StaticRef<float>(0x00DAF864);
inline float& g_FltDAFA18 = Core::StaticRef<float>(0x00DAFA18);
inline float& g_FltDAFDD8 = Core::StaticRef<float>(0x00DAFDD8);
inline float& g_FltDC9290 = Core::StaticRef<float>(0x00DC9290);
inline float& g_FltDCAFF0 = Core::StaticRef<float>(0x00DCAFF0);
inline float& g_FltDCB2A0 = Core::StaticRef<float>(0x00DCB2A0);
inline float& g_FltDCB2A4 = Core::StaticRef<float>(0x00DCB2A4);
inline float& g_FltDCB7C0 = Core::StaticRef<float>(0x00DCB7C0);
inline float& g_FltDCD0EC = Core::StaticRef<float>(0x00DCD0EC);
inline float& g_FltDCE034 = Core::StaticRef<float>(0x00DCE034);
inline float& g_FltDCE03C = Core::StaticRef<float>(0x00DCE03C);
inline float& g_FltDCE040 = Core::StaticRef<float>(0x00DCE040);
inline float& g_FltE862F0 = Core::StaticRef<float>(0x00E862F0);
inline float& g_FltEBDED0 = Core::StaticRef<float>(0x00EBDED0);
inline float& g_FltEBDED4 = Core::StaticRef<float>(0x00EBDED4);
inline float& g_FltEBE008 = Core::StaticRef<float>(0x00EBE008);
inline float& g_FltEBE00C = Core::StaticRef<float>(0x00EBE00C);
inline float& g_FltEBE010 = Core::StaticRef<float>(0x00EBE010);
inline float& g_FltEBE034 = Core::StaticRef<float>(0x00EBE034);
inline float& g_FltEBE098 = Core::StaticRef<float>(0x00EBE098);
inline float& g_FltEBE0D8 = Core::StaticRef<float>(0x00EBE0D8);
inline float& g_FltEBE0FC = Core::StaticRef<float>(0x00EBE0FC);
inline float& g_FltEBE144 = Core::StaticRef<float>(0x00EBE144);
inline float& g_FltEBE178 = Core::StaticRef<float>(0x00EBE178);
inline float& g_FltEBE17C = Core::StaticRef<float>(0x00EBE17C);
inline float& g_FltEBE1D8 = Core::StaticRef<float>(0x00EBE1D8);
inline float& g_FltEBE284 = Core::StaticRef<float>(0x00EBE284);
inline float& g_FltEBE36C = Core::StaticRef<float>(0x00EBE36C);
inline float& g_FltEBE374 = Core::StaticRef<float>(0x00EBE374);
inline float& g_FltEBE3BC = Core::StaticRef<float>(0x00EBE3BC);
inline float& g_FltEBE404 = Core::StaticRef<float>(0x00EBE404);
inline float& g_FltEBE6DC = Core::StaticRef<float>(0x00EBE6DC);
inline float& g_FltEBE724 = Core::StaticRef<float>(0x00EBE724);
inline float& g_FltEBDFF0 = Core::StaticRef<float>(0x00EBDFF0);
inline float& g_FltEBDFAC = Core::StaticRef<float>(0x00EBDFAC);
inline float& g_FltEBDFB4 = Core::StaticRef<float>(0x00EBDFB4);
inline float& g_FltF22B90 = Core::StaticRef<float>(0x00F22B90);
inline float& g_FltF22B94 = Core::StaticRef<float>(0x00F22B94);
inline float& g_FltF22B98 = Core::StaticRef<float>(0x00F22B98);
inline float& g_FltF22BEC = Core::StaticRef<float>(0x00F22BEC);
inline float& g_FltF22BF0 = Core::StaticRef<float>(0x00F22BF0);
inline float& g_FltF22BF4 = Core::StaticRef<float>(0x00F22BF4);
inline float& g_FltF2F068 = Core::StaticRef<float>(0x00F2F068);
inline float& g_FltF2F06C = Core::StaticRef<float>(0x00F2F06C);
inline float& g_FltF2F078 = Core::StaticRef<float>(0x00F2F078);
inline float& g_FltF2F07C = Core::StaticRef<float>(0x00F2F07C);
inline float& g_FltF2F298 = Core::StaticRef<float>(0x00F2F298);
inline float& g_FltF2F29C = Core::StaticRef<float>(0x00F2F29C);
inline float& g_FltF2F2A0 = Core::StaticRef<float>(0x00F2F2A0);
inline float& g_FltF36DB0 = Core::StaticRef<float>(0x00F36DB0);
inline float& g_FltF36DB4 = Core::StaticRef<float>(0x00F36DB4);
inline float& g_FltF36DB8 = Core::StaticRef<float>(0x00F36DB8);
inline float& g_FltF36DBC = Core::StaticRef<float>(0x00F36DBC);
inline float& g_FltF380F8 = Core::StaticRef<float>(0x00F380F8);
inline float& g_FltF380FC = Core::StaticRef<float>(0x00F380FC);
inline float& g_FltF38100 = Core::StaticRef<float>(0x00F38100);
inline float& g_FltF38104 = Core::StaticRef<float>(0x00F38104);
inline float& g_FltF38108 = Core::StaticRef<float>(0x00F38108);
inline float& g_FltF386B4 = Core::StaticRef<float>(0x00F386B4);
inline float& g_FltF386B8 = Core::StaticRef<float>(0x00F386B8);
inline float& g_FltF386BC = Core::StaticRef<float>(0x00F386BC);
inline float& g_Flt11DC4B0 = Core::StaticRef<float>(0x011DC4B0);
inline float& g_Flt11DC4B4 = Core::StaticRef<float>(0x011DC4B4);
inline float& g_Flt1354770 = Core::StaticRef<float>(0x01354770);

// Relocated vtable / RTTI pointers read safely past 5-byte hook prologues
inline uint32_t GetVtbl_CTaskSimpleDoNothing() {
    return Core::StaticRef<uint32_t>(0x00A8CEBB);
}
inline uint32_t GetVtbl_CEventShoutTargetPosition() {
    return Core::StaticRef<uint32_t>(0x008F7BAB);
}
inline uint32_t GetVtbl_CEventAcquaintancePedDislike() {
    return Core::StaticRef<uint32_t>(0x009B6D77);
}
inline uint32_t GetVtbl_CEventInjuredCryForHelp() {
    return Core::StaticRef<uint32_t>(0x00ABE3E0);
}
inline uint32_t GetVtbl_CEventNewTask() {
    return Core::StaticRef<uint32_t>(0x00ABE66B);
}
inline void* GetRTTI_CTaskSimpleNM() {
    return Core::StaticRef<void*>(0x00ABEF0C);
}
inline void* GetRTTI_CTask() {
    return Core::StaticRef<void*>(0x00ABEF11);
}

inline void ConstructSimpleDoNothing(void* mem) {
    Core::Hook::CallMethod<void>(0x00A28AD0, mem);
    FieldAt<uint32_t>(mem, 0x00) = GetVtbl_CTaskSimpleDoNothing();
    FieldAt<uint32_t>(mem, 0x14) = 0;
    FieldAt<uint8_t>(mem, 0x18) = 0;
    FieldAt<uint32_t>(mem, 0x1C) = 0;
}

inline void* SpawnSimpleDoNothing() {
    void* task = TaskPoolAlloc();
    if (!task) {
        return nullptr;
    }
    ConstructSimpleDoNothing(task);
    return task;
}

inline void* GetPedPosPtr(void* ped) {
    void* mat = FieldAt<void*>(ped, 0x20);
    return mat ? (reinterpret_cast<uint8_t*>(mat) + 0x30) : (reinterpret_cast<uint8_t*>(ped) + 0x10);
}

// ============================================================================
// Shared Hooks (each address installed ONCE)
// ============================================================================

// 0x00448370 | used by BackOff, EscapeBlast, ExtinguishFires, HitResponse,
//              MedicPassenger, MedicTreatInjuredPed, Revive, Scenario slot[5]
bool __fastcall Hook_CTaskComplex_MakeAbortable_SharedA(void* self, void* /*edx*/, void* ped, int priority, void* evt) {
    void* subTask = FieldAt<void*>(self, 0x08);
    if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
        if (!CallVMethod<bool, 5>(subTask, ped, priority, evt)) {
            return false;
        }
        FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
    }
    return true;
}

// 0x008F6FD0 | used by GetOutOfWater, InWater, PickUpObject slot[5]
bool __fastcall Hook_CTaskComplex_MakeAbortable_SharedB(void* self, void* /*edx*/, void* ped, int priority, void* evt) {
    void* subTask = FieldAt<void*>(self, 0x08);
    if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
        if (!CallVMethod<bool, 5>(subTask, ped, priority, evt)) {
            return false;
        }
        FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
    }
    return true;
}

// 0x004D7030 | used by DrivingScenario, PoliceSniperScenario slot[23]
bool __fastcall Hook_CTaskComplexScenario_Slot23_False(void* /*self*/, void* /*edx*/) {
    return false;
}

// 0x008F5EC0 | used by MobileChatScenario, MobileMakeCall slot[6]
float __fastcall Hook_CTaskComplexMobileScenario_Slot6(void* self, void* /*edx*/, void* /*ped*/) {
    uint32_t flags = FieldAt<uint32_t>(self, 0x0C);
    if ((flags >> 1) & 1u) {
        return g_FltD5A154;
    }
    return g_FltEBDED4;
}

// 0x00A1E860 | used by DrivingScenario, HitResponse, Revive slot[20]
void* __fastcall Hook_CTaskComplex_ControlSubTask_Default(void* self, void* /*edx*/, void* /*ped*/) {
    return FieldAt<void*>(self, 0x08);
}

// 0x00AB2D60 | used by GangHasslePed, InWater, PoliceSniperScenario slot[6]
float __fastcall Hook_CTaskComplex_Slot6_Default(void* /*self*/, void* /*edx*/, void* /*ped*/) {
    return g_FltEBDED4;
}

// ============================================================================
// 1. CTaskComplexScenario (vt=0x00D6F214)
//    Note: slot[1,3,18,19,20] = 0x00401210 (already hooked)
//          slot[5] = 0x00448370 (shared above)
//          slot[21,22,23] = 0x008F52D0, 0x008F5340, 0x00CFAEE0 (already hooked)
// ============================================================================

// 0x008FE3A0 | slot[0]
void* __fastcall Hook_CTaskComplexScenario_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x008F6760, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// ============================================================================
// 2. CTaskComplexAvoidPlayerTargetting (vt=0x00D92BFC, ID=605)
// ============================================================================

// 0x00AB9420 | slot[0]
void* __fastcall Hook_CTaskComplexAvoidPlayerTargetting_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00AB8050, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x00AB8860 | slot[1]
void* __fastcall Hook_CTaskComplexAvoidPlayerTargetting_Clone(void* self, void* /*edx*/) {
    void* clone = TaskPoolAlloc();
    if (!clone) {
        return nullptr;
    }
    if (FieldAt<uint8_t>(self, 0x1C) != 0) {
        return Core::Hook::CallMethod<void*>(0x00AB7FE0, clone,
            FieldAt<void*>(self, 0x14),
            FieldAt<void*>(self, 0x18),
            reinterpret_cast<uint8_t*>(self) + 0x20);
    }
    return Core::Hook::CallMethod<void*>(0x00AB7F90, clone,
        FieldAt<void*>(self, 0x14),
        FieldAt<void*>(self, 0x18));
}

// 0x00AB7F80 | slot[3]
eTaskType __fastcall Hook_CTaskComplexAvoidPlayerTargetting_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(605);
}

// 0x00AB8170 | slot[5]
bool __fastcall Hook_CTaskComplexAvoidPlayerTargetting_MakeAbortable(void* self, void* /*edx*/, void* ped, int priority, void* evt) {
    if (evt != nullptr && CallVMethod<int32_t, 1>(evt) == 0x4E && FieldAt<void*>(evt, 0x10) == ped) {
        return false;
    }
    void* subTask = FieldAt<void*>(self, 0x08);
    if (subTask != nullptr && (FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
        if (!CallVMethod<bool, 5>(subTask, ped, priority, evt)) {
            return false;
        }
        FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
    }
    return true;
}

// 0x00AB8EC0 | slot[18]
void* __fastcall Hook_CTaskComplexAvoidPlayerTargetting_CreateNextSubTask(void* self, void* /*edx*/, void* ped) {
    void* subTask = FieldAt<void*>(self, 0x08);
    int32_t subType = CallVMethod<int32_t, 3>(subTask);
    if (subType == 0x11D) {
        void* subSubTask = FieldAt<void*>(subTask, 0x14);
        if (subSubTask != nullptr && CallVMethod<int32_t, 3>(subSubTask) == 0x386) {
            return Core::Hook::CallMethod<void*>(0x00AB8DD0, self, ped, 0x19F);
        }
    } else if (subType == 0x19F) {
        return Core::Hook::CallMethod<void*>(0x00AB8DD0, self, ped, 0x516);
    }
    return nullptr;
}

// 0x00AB8F30 | slot[19]
void* __fastcall Hook_CTaskComplexAvoidPlayerTargetting_CreateFirstSubTask(void* self, void* /*edx*/, void* ped) {
    if (FieldAt<void*>(self, 0x14) == nullptr || FieldAt<void*>(self, 0x18) == nullptr) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00AB8DD0, self, ped, 0x386);
}

// 0x00AB84C0 | slot[20]
void* __fastcall Hook_CTaskComplexAvoidPlayerTargetting_ControlSubTask(void* self, void* /*edx*/, void* ped) {
    float vec40[4] = {};
    float vec30[4] = {};
    float vec20[4] = {};
    float vec10[4] = {};
    bool var41 = false;

    void* ped14 = FieldAt<void*>(self, 0x14);
    if (ped14 != nullptr && FieldAt<void*>(ped14, 0x3A8) == nullptr) {
        void* ped2DC = FieldAt<void*>(ped14, 0x2DC);
        void* weaponMgr = Core::Hook::CallMethod<void*>(0x009A9CF0, reinterpret_cast<uint8_t*>(ped14) + 0x2B0);
        if (weaponMgr != nullptr && ped2DC != nullptr) {
            void* unk228 = FieldAt<void*>(ped14, 0x228);
            uint8_t* ptr3D0 = unk228 ? (reinterpret_cast<uint8_t*>(unk228) + 0x60) : nullptr;
            if (ptr3D0 && (FieldAt<uint8_t>(ptr3D0, 0x3D0) & 8) != 0) {
                void* unk20 = FieldAt<void*>(ped2DC, 0x20);
                Core::Hook::CallMethod<void>(0x009793D0, weaponMgr, ped, unk20, vec10, vec20);
                var41 = true;
            }
        }
    }

    bool keepGoing = false;
    void* ped14Check = FieldAt<void*>(self, 0x14);
    if (ped14Check != nullptr && FieldAt<void*>(self, 0x18) != nullptr) {
        void* unk3A8 = FieldAt<void*>(ped14Check, 0x3A8);
        if (unk3A8 == nullptr || unk3A8 == FieldAt<void*>(self, 0x18)) {
            if (var41 || unk3A8 != nullptr) {
                uint32_t elapsed = g_GameTimeMs - FieldAt<uint32_t>(self, 0x34);
                if (elapsed <= 0x3E8u) {
                    keepGoing = true;
                }
            }
        }
    }

    if (!keepGoing) {
        void* subTask = FieldAt<void*>(self, 0x08);
        if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
            if (!CallVMethod<bool, 5>(subTask, ped, 1, nullptr)) {
                return FieldAt<void*>(self, 0x08);
            }
            FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
        }
        return nullptr;
    }

    void* subTask = FieldAt<void*>(self, 0x08);
    int32_t subType = CallVMethod<int32_t, 3>(subTask);
    if (subType == 0x11D) {
        void* subSubTask = FieldAt<void*>(subTask, 0x14);
        if (subSubTask != nullptr && CallVMethod<int32_t, 3>(subSubTask) == 0x386) {
            void* subMove = Core::Hook::CallMethod<void*>(0x00A1D940, subTask, ped);
            if (subMove != nullptr) {
                float dist = Core::Hook::CallMethod<float>(0x00AB8300, self, ped);
                float curX = FieldAt<float>(subMove, 0x20);
                float curY = FieldAt<float>(subMove, 0x24);
                float curZ = FieldAt<float>(subMove, 0x28);
                if (curX != dist || curY != g_FltD84E40 || curZ != g_FltD84E44) {
                    FieldAt<float>(subMove, 0x20) = dist;
                    FieldAt<float>(subMove, 0x24) = g_FltD84E40;
                    FieldAt<float>(subMove, 0x28) = g_FltD84E44;
                }
            }
        }
        return FieldAt<void*>(self, 0x08);
    }

    if (subType != 0x19F) {
        return FieldAt<void*>(self, 0x08);
    }

    Core::Hook::CallMethod<void>(0x00ABB9F0, subTask, 0x64);
    bool checkOk = true;
    if (FieldAt<uint8_t>(self, 0x1C) != 0) {
        if (Core::Hook::Call<bool>(0x0091C730,
                FieldAt<void*>(self, 0x14),
                FieldAt<void*>(self, 0x18),
                reinterpret_cast<uint8_t*>(self) + 0x20,
                g_FltD92AB0)) {
            checkOk = false;
        }
    }

    if (FieldAt<uint8_t>(self, 0x30) != 0 || !checkOk) {
        Core::Hook::CallMethod<void>(0x009AE3C0, subTask, 0.0f, 0.0f, 0);
        return FieldAt<void*>(self, 0x08);
    }

    Core::Hook::CallMethod<void>(0x00AB81D0, self, vec40, vec30);
    uint8_t* mat = FieldAt<uint8_t*>(ped, 0x20);
    float inX = vec30[0];
    float inY = vec30[1];
    float fwdDot = FieldAt<float>(mat, 0x14) * inY + FieldAt<float>(mat, 0x10) * inX;
    float rightDot = FieldAt<float>(mat, 0x04) * inY + FieldAt<float>(mat, 0x00) * inX;

    float absRight = (0.0f > rightDot) ? (g_FltEBDED0 - rightDot) : rightDot;
    float absFwd = (0.0f > fwdDot) ? (g_FltEBDED0 - fwdDot) : fwdDot;

    float outX = 0.0f;
    float outY = 0.0f;
    if (absRight > absFwd) {
        float denom = Core::Hook::Call<float>(0x00424C00, rightDot);
        outX = rightDot / denom;
        outY = 0.0f;
    } else {
        float denom = Core::Hook::Call<float>(0x00424C00, fwdDot);
        outX = 0.0f;
        outY = -(fwdDot / denom);
    }
    Core::Hook::CallMethod<void>(0x009AE3C0, subTask, outX, outY, 0);
    return FieldAt<void*>(self, 0x08);
}

// ============================================================================
// 3. CTaskComplexBackOff (vt=0x00D8EA34, ID=742)
// ============================================================================

// 0x00A91280 | slot[0]
void* __fastcall Hook_CTaskComplexBackOff_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00A788B0, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x00A808F0 | slot[1]
void* __fastcall Hook_CTaskComplexBackOff_Clone(void* self, void* /*edx*/) {
    void* clone = TaskPoolAlloc();
    if (!clone) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00A78870, clone, FieldAt<void*>(self, 0x14));
}

// 0x00A788A0 | slot[3]
eTaskType __fastcall Hook_CTaskComplexBackOff_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(742);
}

// 0x00A8CEA0 | slot[18]
void* __fastcall Hook_CTaskComplexBackOff_CreateNextSubTask(void* /*self*/, void* /*edx*/, void* /*ped*/) {
    return SpawnSimpleDoNothing();
}

// 0x00A8CCC0 | slot[19]
void* __fastcall Hook_CTaskComplexBackOff_CreateFirstSubTask(void* self, void* /*edx*/, void* ped) {
    void* modelInfo = FieldAt<void*>(ped, 0x21C);
    if (FieldAt<int32_t>(modelInfo, 0x12C) != 2 || (FieldAt<uint8_t>(ped, 0x26C) & 4) != 0) {
        return SpawnSimpleDoNothing();
    }

    void* targetPed = FieldAt<void*>(self, 0x14);
    if (!targetPed) {
        return SpawnSimpleDoNothing();
    }

    bool validTarget = false;
    void* resolvedTarget = targetPed;
    if ((FieldAt<uint32_t>(targetPed, 0x28) & 0x3C0u) == 0xC0u) {
        if (Core::Hook::CallMethod<bool>(0x00454450, targetPed)) {
            if (FieldAt<int32_t>(targetPed, 0xA80) == 1) {
                validTarget = true;
            } else {
                void* targetIntell = FieldAt<void*>(targetPed, 0x224);
                void* subTask = Core::Hook::CallMethod<void*>(0x00438B00, targetIntell);
                if (subTask != nullptr && CallVMethod<int32_t, 3>(subTask) == 0x454) {
                    validTarget = true;
                }
            }
        }
    } else {
        resolvedTarget = nullptr;
    }

    if (resolvedTarget != nullptr &&
        (validTarget || (Core::Hook::CallMethod<bool>(0x00454450, resolvedTarget) &&
                         FieldAt<uint8_t>(resolvedTarget, 0x211) != 0))) {
        uint8_t flagByte = 0;
        if (FieldAt<int32_t>(resolvedTarget, 0xA80) != 1) {
            flagByte = (Core::GameCRT::Rand() < 0x3FFF) ? 1 : 0;
        }
        void* task = TaskPoolAlloc();
        if (!task) {
            return nullptr;
        }
        void* origTarget = FieldAt<void*>(self, 0x14);
        void* pos = GetPedPosPtr(origTarget);
        return Core::Hook::CallMethod<void*>(0x00A75440, task, origTarget, pos, static_cast<uint32_t>(flagByte), 1, 0.0f);
    }

    void* seqTask = TaskPoolAlloc();
    if (!seqTask) {
        return nullptr;
    }
    void* gotoTask = TaskPoolAlloc();
    if (gotoTask != nullptr) {
        void* pos = GetPedPosPtr(FieldAt<void*>(self, 0x14));
        gotoTask = Core::Hook::CallMethod<void*>(0x009F5C90, gotoTask, 2, pos, g_FltD8F340, g_FltD842E0, 0.0f, -1, 1, 1, 0, 1);
    }
    return Core::Hook::CallMethod<void*>(0x00A1D830, seqTask, gotoTask, 0, 0, 0.0f);
}

// 0x00A7F680 | slot[20]
void* __fastcall Hook_CTaskComplexBackOff_ControlSubTask(void* self, void* /*edx*/, void* ped) {
    if (FieldAt<uint8_t>(self, 0x18) != 0) {
        void* subTask = FieldAt<void*>(self, 0x08);
        if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
            if (!CallVMethod<bool, 5>(subTask, ped, 1, nullptr)) {
                subTask = FieldAt<void*>(self, 0x08);
                if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
                    if (!CallVMethod<bool, 5>(subTask, ped, 2, nullptr)) {
                        return FieldAt<void*>(self, 0x08);
                    }
                    FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
                }
                return nullptr;
            }
            FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
        }
        return nullptr;
    }
    return FieldAt<void*>(self, 0x08);
}

// ============================================================================
// 4. CTaskComplexChatScenario (vt=0x00D6F554, ID=355)
// ============================================================================

// 0x008FE520 | slot[0]
void* __fastcall Hook_CTaskComplexChatScenario_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x008F73B0, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x008FB3D0 | slot[1]
void* __fastcall Hook_CTaskComplexChatScenario_Clone(void* self, void* /*edx*/) {
    void* clone = TaskPoolAlloc();
    if (!clone) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x008FB370, clone,
        FieldAt<uint32_t>(self, 0x14),
        FieldAt<void*>(self, 0x24),
        FieldAt<uint32_t>(self, 0x34),
        FieldAt<uint32_t>(self, 0x18),
        FieldAt<uint32_t>(self, 0x1C),
        FieldAt<uint32_t>(self, 0x28),
        FieldAt<uint32_t>(self, 0x30));
}

// 0x004D4B80 | slot[3]
eTaskType __fastcall Hook_CTaskComplexChatScenario_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(355);
}

// 0x008F7420 | slot[5]
bool __fastcall Hook_CTaskComplexChatScenario_MakeAbortable(void* self, void* /*edx*/, void* ped, int priority, void* evt) {
    if (priority != 2 && evt != nullptr && CallVMethod<int32_t, 1>(evt) == 0x83) {
        return false;
    }
    void* subTask = FieldAt<void*>(self, 0x08);
    if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
        if (!CallVMethod<bool, 5>(subTask, ped, priority, evt)) {
            return false;
        }
        FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
    }
    int32_t chatState = FieldAt<int32_t>(self, 0x28);
    if (chatState == 2 || chatState == 3) {
        uint8_t* speech = reinterpret_cast<uint8_t*>(ped) + 0x580;
        if (Core::Hook::CallMethod<bool>(0x00A58510, speech)) {
            Core::Hook::CallMethod<void>(0x00A58D40, speech);
        }
    }
    Core::Hook::CallMethod<void>(0x0089C900, ped, nullptr);
    return true;
}

// 0x008F73E0 | slot[6]
float __fastcall Hook_CTaskComplexChatScenario_Slot6(void* self, void* /*edx*/, void* /*ped*/) {
    if (FieldAt<uint8_t>(self, 0x20) == 0 || FieldAt<uint32_t>(self, 0x1C) != 0) {
        return g_FltD5A154;
    }
    return g_FltEBDED4;
}

// 0x008FB410 | slot[19]
void* __fastcall Hook_CTaskComplexChatScenario_CreateFirstSubTask(void* self, void* /*edx*/, void* /*ped*/) {
    if (FieldAt<void*>(self, 0x24) == nullptr) {
        return nullptr;
    }
    uint32_t mode = FieldAt<uint32_t>(self, 0x30);
    FieldAt<float>(self, 0x2C) = g_FltD50398;
    if (mode == 0x15E) {
        void* task = TaskPoolAlloc();
        if (!task) {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x008F8790, task,
            FieldAt<uint32_t>(self, 0x14),
            FieldAt<uint32_t>(self, 0x18),
            FieldAt<uint32_t>(self, 0x1C),
            0, 0, 1);
    }
    if (mode == 0x15F) {
        void* task = TaskPoolAlloc();
        if (!task) {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x008F9BA0, task,
            FieldAt<uint32_t>(self, 0x14),
            FieldAt<uint32_t>(self, 0x18),
            FieldAt<uint32_t>(self, 0x1C));
    }
    return nullptr;
}

// 0x008F74C0 | slot[20]
void* __fastcall Hook_CTaskComplexChatScenario_ControlSubTask(void* self, void* /*edx*/, void* ped) {
    void* pedIntell = FieldAt<void*>(ped, 0x224);
    FieldAt<uint8_t>(pedIntell, 0x2DC) = 1;

    if (FieldAt<uint8_t>(self, 0x20) != 0 && FieldAt<uint32_t>(self, 0x1C) == 0) {
        if ((FieldAt<uint8_t>(self, 0x0C) & 1) == 0) {
            if (CallVMethod<bool, 5>(self, ped, 1, nullptr) ||
                ((FieldAt<uint8_t>(self, 0x0C) & 1) == 0 && CallVMethod<bool, 5>(self, ped, 2, nullptr))) {
                FieldAt<uint32_t>(self, 0x0C) |= 2u;
                return nullptr;
            }
        } else {
            return nullptr;
        }
    }

    void* partnerPed = FieldAt<void*>(self, 0x24);
    void* partnerTask = nullptr;
    if (partnerPed != nullptr) {
        void* partnerIntell = FieldAt<void*>(partnerPed, 0x224);
        partnerTask = Core::Hook::CallMethod<void*>(0x00426850, reinterpret_cast<uint8_t*>(partnerIntell) + 0x44, 0x163);
    }

    if (!partnerTask) {
        if ((FieldAt<uint8_t>(self, 0x0C) & 1) == 0) {
            if (CallVMethod<bool, 5>(self, ped, 1, nullptr)) {
                FieldAt<uint32_t>(self, 0x0C) |= 2u;
            }
        }
        return nullptr;
    }

    int32_t state = FieldAt<int32_t>(self, 0x28);
    int32_t partnerState = FieldAt<int32_t>(partnerTask, 0x28);

    auto rollState0Timer = [self]() {
        FieldAt<int32_t>(self, 0x28) = 0;
        if (FieldAt<uint32_t>(self, 0x34) == 0x100u) {
            float r = Core::Hook::Call<float>(0x00438960, 0.0f, 1.0f);
            if (g_FltDCE03C > r) {
                FieldAt<float>(self, 0x2C) = Core::Hook::Call<float>(0x00438960, g_FltDCE03C, 1.0f);
                return;
            }
        }
        FieldAt<float>(self, 0x2C) = Core::Hook::Call<float>(0x00438960, g_FltF22B90, g_FltF22B94);
    };

    switch (state) {
    case 0:
    case 1: {
        float t = FieldAt<float>(self, 0x2C) - g_TimeStepNonClipped;
        FieldAt<float>(self, 0x2C) = t;
        if (t <= 0.0f) {
            void* speechStr = Core::Hook::CallMethod<void*>(0x008F5810, self, (state == 0) ? 1 : 0);
            if (state == 0) {
                if (Core::Hook::CallMethod<bool>(0x004483E0, ped, speechStr, 0, 0, 0, -1, 0, 0, 1.0f, 0)) {
                    FieldAt<int32_t>(self, 0x28) = 2;
                    return FieldAt<void*>(self, 0x08);
                }
            } else {
                Core::Hook::CallMethod<bool>(0x004483E0, ped, speechStr, 0, 0, 0, -1, 0, 0, 1.0f, 0);
                FieldAt<int32_t>(self, 0x28) = 3;
                return FieldAt<void*>(self, 0x08);
            }
        }
        break;
    }
    case 2:
    case 3: {
        if (!Core::Hook::CallMethod<bool>(0x00A58510, reinterpret_cast<uint8_t*>(ped) + 0x580)) {
            if (state == 3) {
                float r = Core::Hook::Call<float>(0x00438960, 0.0f, 1.0f);
                if (g_FltEBE144 > r) {
                    rollState0Timer();
                    return FieldAt<void*>(self, 0x08);
                }
                Core::Hook::CallMethod<void>(0x0089C900, ped, partnerPed);
                FieldAt<int32_t>(self, 0x28) = 5;
                return FieldAt<void*>(self, 0x08);
            }
            Core::Hook::CallMethod<void>(0x0089C900, ped, partnerPed);
            FieldAt<int32_t>(self, 0x28) = 6;
            return FieldAt<void*>(self, 0x08);
        }
        break;
    }
    case 4: {
        Core::Hook::CallMethod<void>(0x0089C900, ped, partnerPed);
        FieldAt<int32_t>(self, 0x28) = 5;
        return FieldAt<void*>(self, 0x08);
    }
    case 5:
    case 6: {
        if (partnerState == 5) {
            rollState0Timer();
            Core::Hook::CallMethod<void>(0x0089C980, ped);
            return FieldAt<void*>(self, 0x08);
        }
        if (partnerState == 6) {
            FieldAt<int32_t>(self, 0x28) = 1;
            FieldAt<float>(self, 0x2C) = Core::Hook::Call<float>(0x00438960, g_Flt1354770, g_FltF22B98);
            Core::Hook::CallMethod<void>(0x0089C980, ped);
            return FieldAt<void*>(self, 0x08);
        }
        if (state == 6 && partnerState == 2) {
            Core::Hook::CallMethod<void>(0x0089C900, ped, partnerPed);
            FieldAt<int32_t>(self, 0x28) = 5;
            return FieldAt<void*>(self, 0x08);
        }
        break;
    }
    default:
        break;
    }
    return FieldAt<void*>(self, 0x08);
}

// ============================================================================
// 5. CTaskComplexDie (vt=0x00D936CC, ID=217)
// ============================================================================

// 0x00AC0B00 | slot[0]
void* __fastcall Hook_CTaskComplexDie_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00ABC750, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x00ABE070 | slot[1]
void* __fastcall Hook_CTaskComplexDie_Clone(void* self, void* /*edx*/) {
    void* clone = nullptr;
    void* mem = TaskPoolAlloc();
    if (mem) {
        clone = Core::Hook::CallMethod<void*>(0x00ABC6C0, mem,
            FieldAt<uint32_t>(self, 0x2C),
            FieldAt<uint32_t>(self, 0x14),
            FieldAt<uint32_t>(self, 0x18),
            FieldAt<uint32_t>(self, 0x1C),
            FieldAt<float>(self, 0x20),
            FieldAt<float>(self, 0x24),
            static_cast<uint32_t>(FieldAt<uint8_t>(self, 0x28)));
    }
    void* nmTask = FieldAt<void*>(self, 0x30);
    if (nmTask != nullptr && clone != nullptr) {
        FieldAt<void*>(clone, 0x30) = CallVMethod<void*, 1>(nmTask);
    }
    return clone;
}

// 0x00ABC740 | slot[3]
eTaskType __fastcall Hook_CTaskComplexDie_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(217);
}

// 0x00ABCE30 | slot[5]
bool __fastcall Hook_CTaskComplexDie_MakeAbortable(void* self, void* /*edx*/, void* ped, int priority, void* evt) {
    if (priority != 1 && priority != 2) {
        return false;
    }
    void* subTask = FieldAt<void*>(self, 0x08);
    if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
        if (!CallVMethod<bool, 5>(subTask, ped, priority, evt)) {
            return false;
        }
        FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
    }
    Core::Hook::CallMethod<void>(0x008A92C0, ped, 0);
    return true;
}

// 0x00ABCE80 | slot[6]
float __fastcall Hook_CTaskComplexDie_Slot6(void* self, void* /*edx*/, void* ped) {
    if ((FieldAt<uint32_t>(self, 0x0C) >> 1) & 1u) {
        return g_FltD5A154;
    }
    if (ped != nullptr) {
        if (FieldAt<uint8_t>(ped, 0x212) == 0) {
            void* subTask = FieldAt<void*>(self, 0x08);
            if (subTask != nullptr && CallVMethod<int32_t, 3>(subTask) == 0x116) {
                if (!Core::Hook::CallMethod<bool>(0x00426A90, ped)) {
                    void* subData = FieldAt<void*>(subTask, 0x14);
                    if (subData != nullptr &&
                        FieldAt<int32_t>(subData, 0x10) != -1 &&
                        FieldAt<int32_t>(subData, 0x0C) != -1) {
                        return g_FltD5A154;
                    }
                }
            }
        }
        void* ped6C = FieldAt<void*>(ped, 0x6C);
        if (ped6C != nullptr && FieldAt<uint8_t>(ped6C, 0x0E) != 0) {
            return g_FltD5A154;
        }
    }
    return g_FltEBDED4;
}

// 0x00ABF840 | slot[7]
void* __fastcall Hook_CTaskComplexDie_Slot7(void* self, void* /*edx*/, void* ped) {
    if ((FieldAt<uint32_t>(self, 0x0C) >> 1) & 1u) {
        return nullptr;
    }
    if (ped != nullptr && FieldAt<uint8_t>(ped, 0x212) == 0) {
        void* subTask = FieldAt<void*>(self, 0x08);
        if (subTask != nullptr && CallVMethod<int32_t, 3>(subTask) == 0x116) {
            if (!Core::Hook::CallMethod<bool>(0x00426A90, ped)) {
                void* subData = FieldAt<void*>(subTask, 0x14);
                if (subData != nullptr &&
                    FieldAt<int32_t>(subData, 0x10) != -1 &&
                    FieldAt<int32_t>(subData, 0x0C) != -1) {
                    void* mgr = Core::Hook::CallMethod<void*>(0x0096D520, g_Unk1706E8C);
                    if (!mgr) {
                        return nullptr;
                    }
                    return Core::Hook::CallMethod<void*>(0x00C78020, mgr,
                        FieldAt<int32_t>(subData, 0x10),
                        FieldAt<int32_t>(subData, 0x0C),
                        g_FltDAF864);
                }
            }
        }
    }
    return nullptr;
}

// 0x00ABE800 | slot[18]
void* __fastcall Hook_CTaskComplexDie_CreateNextSubTask(void* self, void* /*edx*/, void* ped) {
    if (g_Unk10F8044 == 2 && FieldAt<uint8_t>(self, 0x28) == 0) {
        FieldAt<uint8_t>(self, 0x28) = 1;
        if (Core::Hook::Call<bool>(0x00C5ED00, ped, 7, 0, 0.0f)) {
            Core::Hook::CallMethod<void>(0x0089F140, ped, 1, 1);
        }
    }

    if ((FieldAt<uint8_t>(ped, 0x26C) & 4) != 0) {
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00ABC4F0, mem,
            FieldAt<uint32_t>(self, 0x18),
            FieldAt<uint32_t>(self, 0x1C),
            FieldAt<float>(self, 0x20),
            FieldAt<float>(self, 0x24),
            0.0f,
            g_FltEBE034,
            g_FltEBE0D8);
    }

    void* subTask = FieldAt<void*>(self, 0x08);
    int32_t subType = CallVMethod<int32_t, 3>(subTask);
    void* nextTask = nullptr;

    auto handleCase212Or2117 = [&]() {
        if (Core::Hook::CallMethod<bool>(0x00444410, ped)) {
            if (FieldAt<uint8_t>(self, 0x29) == 0) {
                uint8_t var14[0x14] = {};
                Core::Hook::CallMethod<void>(0x00AB9E00, var14,
                    (FieldAt<uint32_t>(self, 0x14) == 0x35u) ? 1 : 0);
                void* pedIntell = FieldAt<void*>(ped, 0x224);
                Core::Hook::CallMethod<void>(0x00AA80D0, reinterpret_cast<uint8_t*>(pedIntell) + 0x84, var14, 0, 1);
                FieldAt<uint8_t>(self, 0x29) = 1;
                static constexpr int32_t kIds[4] = { 0x171, 0x172, 0x173, 0x174 };
                void* obj78 = FieldAt<void*>(ped, 0x78);
                for (int32_t id : kIds) {
                    void* found = Core::Hook::CallMethod<void*>(0x009EBF50, obj78, id);
                    if (found) {
                        FieldAt<uint32_t>(found, 0x04) |= 0x400000u;
                        break;
                    }
                }
                Core::Hook::CallMethod<void>(0x00AB9E60, var14);
            }
            return true;
        }
        return false;
    };

    auto spawnDeadTask2C_BE = [&]() -> void* {
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00ABC4F0, mem,
            0x2C, 0xBE,
            g_FltDCB2A0, 0.0f, 0.0f,
            g_FltEBE034, g_FltEBE0D8);
    };

    auto spawnDeadOnGround2E_BF = [&]() -> void* {
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00ABC4F0, mem,
            0x2E, 0xBF,
            g_FltDCB2A0, 0.0f, 0.0f,
            g_FltEBE034, g_FltEBE0D8);
    };

    auto spawnUnkC58E70 = [&](int32_t a, int32_t b) -> void* {
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00C58E70, mem, a, b, g_FltEBDED4, g_FltEBDED4);
    };

    bool skipToCheck29 = false;
    if (subType == 0xD0) {
        nextTask = spawnDeadTask2C_BE();
    } else if (subType == 0xD4 || subType == 0x845 || subType == 0x846) {
        if (!handleCase212Or2117()) {
            void* mem = TaskPoolAlloc();
            nextTask = mem ? Core::Hook::CallMethod<void*>(0x00ABC5F0, mem, -1, -1) : nullptr;
        }
    } else if (subType == 0x116) {
        if (Core::Hook::CallMethod<bool>(0x00444410, ped)) {
            if (Core::Hook::Call<bool>(0x00C5ED00, ped, 7, 0, 0.0f)) {
                if (!Core::Hook::CallMethod<bool>(0x00426A90, ped)) {
                    Core::Hook::CallMethod<void>(0x0089F140, ped, 1, 1);
                }
                nextTask = spawnUnkC58E70(0x3E8, 0x2710);
            } else {
                nextTask = spawnDeadOnGround2E_BF();
            }
        } else {
            void* mem = TaskPoolAlloc();
            nextTask = mem ? Core::Hook::CallMethod<void*>(0x00ABCA20, mem, FieldAt<uint32_t>(self, 0x2C)) : nullptr;
        }
    } else if (subType == 0x51E) {
        if (Core::Hook::Call<bool>(0x00C5ED00, ped, 7, 0, 0.0f)) {
            Core::Hook::CallMethod<void>(0x0089F140, ped, 1, 1);
            nextTask = spawnUnkC58E70(0x3E8, 0x2710);
        } else {
            nextTask = spawnDeadTask2C_BE();
        }
    } else if (subType == 0x838 || subType == 0x83B || subType == 0x83E || subType == 0x83F) {
        void* ped38 = FieldAt<void*>(ped, 0x38);
        if (ped38 != nullptr && ped38 == FieldAt<void*>(ped, 0x7C4)) {
            void* curSub = FieldAt<void*>(self, 0x08);
            if (CallVMethod<int32_t, 3>(curSub) == 0x83B && (FieldAt<uint8_t>(curSub, 0x14) & 4) != 0) {
                nextTask = spawnUnkC58E70(0x7D0, 0x2710);
            } else if (Core::Hook::CallMethod<bool>(0x00444410, ped)) {
                if (FieldAt<uint8_t>(self, 0x29) == 0) {
                    uint8_t var14[0x14] = {};
                    Core::Hook::CallMethod<void>(0x00AB9E00, var14,
                        (FieldAt<uint32_t>(self, 0x14) == 0x35u) ? 1 : 0);
                    void* pedIntell = FieldAt<void*>(ped, 0x224);
                    Core::Hook::CallMethod<void>(0x00AA80D0, reinterpret_cast<uint8_t*>(pedIntell) + 0x84, var14, 0, 1);
                    FieldAt<uint8_t>(self, 0x29) = 1;
                    Core::Hook::CallMethod<void>(0x00AB9E60, var14);
                }
                nextTask = spawnUnkC58E70(0x3E8, 0x2710);
            } else {
                int32_t t = CallVMethod<int32_t, 3>(FieldAt<void*>(self, 0x08));
                if (t == 0x83E) {
                    nextTask = spawnUnkC58E70(0x3E8, 0x2710);
                } else {
                    t = CallVMethod<int32_t, 3>(FieldAt<void*>(self, 0x08));
                    if (t == 0x83F && ((FieldAt<uint32_t>(ped, 0x28) >> 0x15) & 1u) != 0) {
                        nextTask = spawnUnkC58E70(0xFA, 0x1F4);
                    } else {
                        t = CallVMethod<int32_t, 3>(FieldAt<void*>(self, 0x08));
                        if (t == 0x83F) {
                            nextTask = spawnUnkC58E70(0x3E8, 0x2710);
                        } else {
                            t = CallVMethod<int32_t, 3>(FieldAt<void*>(self, 0x08));
                            if (t == 0x838 && ((FieldAt<uint32_t>(ped, 0x28) >> 0x15) & 1u) != 0) {
                                void* mem = TaskPoolAlloc();
                                if (mem) {
                                    nextTask = Core::Hook::CallMethod<void*>(0x00C62EE0, mem, 0x1388, 0x3A98, 0.0f, 0, 0);
                                }
                                if (g_UnkF40914 != 0) {
                                    int16_t modelIdx = FieldAt<int16_t>(ped, 0x2E);
                                    void* modelInfo = (&Core::StaticRef<void*>(0x015F73B0))[modelIdx];
                                    if (static_cast<int32_t>(FieldAt<uint8_t>(modelInfo, 0xEF)) < g_UnkF386B0 && nextTask != nullptr) {
                                        FieldAt<uint32_t>(nextTask, 0x4C) = 1;
                                    }
                                }
                            } else {
                                void* mem = TaskPoolAlloc();
                                nextTask = mem ? Core::Hook::CallMethod<void*>(0x00ABC5F0, mem, -1, -1) : nullptr;
                            }
                        }
                    }
                }
            }
        } else {
            nextTask = spawnDeadTask2C_BE();
        }
    } else {
        skipToCheck29 = true;
    }
    (void)skipToCheck29;

    if (FieldAt<uint8_t>(self, 0x29) != 0) {
        if (nextTask == nullptr) {
            void* curSub = FieldAt<void*>(self, 0x08);
            if (curSub == nullptr || CallVMethod<int32_t, 3>(curSub) != 0x119) {
                void* mem = TaskPoolAlloc();
                if (!mem) {
                    return nullptr;
                }
                int32_t arg = ((FieldAt<uint8_t>(ped, 0x26C) & 4) != 0) ? 0 : 2;
                return Core::Hook::CallMethod<void*>(0x00448570, mem, 0, arg);
            }
        }
    }

    if (nextTask == nullptr) {
        bool cond = false;
        if (FieldAt<uint8_t>(ped, 0x210) != 0) {
            uint32_t s = FieldAt<uint32_t>(ped, 0xA84);
            if (s == 1 || s == 2) {
                cond = true;
            }
        }
        if (cond || FieldAt<void*>(ped, 0x224) == nullptr) {
            if (FieldAt<uint8_t>(self, 0x29) == 0) {
                uint8_t var14[0x14] = {};
                Core::Hook::CallMethod<void>(0x00AB9E00, var14,
                    (FieldAt<uint32_t>(self, 0x14) == 0x35u) ? 1 : 0);
                void* pedIntell = FieldAt<void*>(ped, 0x224);
                Core::Hook::CallMethod<void>(0x00AA80D0, reinterpret_cast<uint8_t*>(pedIntell) + 0x84, var14, 0, 1);
                FieldAt<uint8_t>(self, 0x29) = 1;
                Core::Hook::CallMethod<void>(0x00AB9E60, var14);
            }
        }
    }

    return nextTask;
}

// 0x00ABEE10 | slot[19]
void* __fastcall Hook_CTaskComplexDie_CreateFirstSubTask(void* self, void* /*edx*/, void* ped) {
    if (FieldAt<uint8_t>(self, 0x28) == 0) {
        FieldAt<uint32_t>(ped, 0x29C) |= 0x80000000u;
    }

    Core::Hook::CallMethod<void>(0x00ABC790, self, ped);
    uint8_t* ped2B0 = reinterpret_cast<uint8_t*>(ped) + 0x2B0;
    Core::Hook::CallMethod<void>(0x009ABA30, ped2B0, ped);
    Core::Hook::CallMethod<void>(0x00ABC790, self, ped);
    Core::Hook::CallMethod<void>(0x009AA330, ped2B0, 0, 0, 1, 0);

    if (FieldAt<uint8_t>(ped, 0x219) != 0) {
        if (g_Unk10F8044 == 2 && Core::Hook::Call<bool>(0x00462F90)) {
            Core::Hook::Call<void>(0x0099C5E0, ped);
        }
        Core::Hook::CallMethod<void>(0x009386D0, ped);
        if (FieldAt<uint8_t>(ped, 0x218) != 0 || FieldAt<uint8_t>(ped, 0x219) != 0) {
            Core::Hook::Call<void>(0x0096DA40);
        }
    } else {
        Core::Hook::CallMethod<void>(0x009386D0, ped);
    }

    Core::Hook::CallMethod<void>(0x0089D110, ped, FieldAt<float>(ped, 0xAB0));
    if (FieldAt<uint32_t>(self, 0x14) == 0x35u) {
        uint32_t flags26C = FieldAt<uint32_t>(ped, 0x26C);
        flags26C = (flags26C & 0xFFFFFFFCu) | 0x2000u;
        FieldAt<uint32_t>(ped, 0x118) |= 5u;
        FieldAt<uint32_t>(ped, 0x26C) = flags26C;
    }

    Core::Hook::CallMethod<void>(0x008A92C0, ped, 1);
    FieldAt<uint32_t>(ped, 0xD4C) = g_GameTimeMs;

    void* resultTask = nullptr;
    void* nmTask = FieldAt<void*>(self, 0x30);
    if (nmTask != nullptr) {
        void* pedIntell = FieldAt<void*>(ped, 0x224);
        Core::Hook::CallMethod<void>(0x009C4400, pedIntell, 0, 1);
        resultTask = nmTask;
        FieldAt<void*>(self, 0x30) = nullptr;
        void* dynCast = Core::Hook::Call<void*>(0x00D0F75A, resultTask, 0, GetRTTI_CTask(), GetRTTI_CTaskSimpleNM(), 0);
        if (dynCast != nullptr) {
            void* ped38 = FieldAt<void*>(ped, 0x38);
            if (ped38 == nullptr || ped38 != FieldAt<void*>(ped, 0x7C4)) {
                Core::Hook::CallMethod<void>(0x0089F140, ped, 1, 1);
            }
        }
    } else {
        void* ped38 = FieldAt<void*>(ped, 0x38);
        if (ped38 != nullptr && ped38 == FieldAt<void*>(ped, 0x7C4)) {
            void* mem = TaskPoolAlloc();
            resultTask = mem ? Core::Hook::CallMethod<void*>(0x00C58E70, mem, 0x3E8, 0x2710, g_FltEBDED4, g_FltEBDED4) : nullptr;
        } else {
            static constexpr int32_t kIds[4] = { 0x171, 0x172, 0x173, 0x174 };
            void* obj78 = FieldAt<void*>(ped, 0x78);
            void* found = nullptr;
            for (int32_t id : kIds) {
                found = Core::Hook::CallMethod<void*>(0x009EBF50, obj78, id);
                if (found) {
                    break;
                }
            }
            float animParam = 0.0f;
            if (found) {
                FieldAt<uint32_t>(self, 0x18) = FieldAt<uint32_t>(found, 0x10);
                FieldAt<uint32_t>(self, 0x1C) = FieldAt<uint32_t>(found, 0x0C);
                animParam = FieldAt<float>(found, 0x4C);
                FieldAt<uint32_t>(found, 0x04) |= 0x400000u;
            }
            void* mem = TaskPoolAlloc();
            if (mem) {
                float f1 = (g_Unk10F8044 == 2 && FieldAt<uint8_t>(self, 0x28) == 0) ? g_FltF386B4 : g_FltEBE034;
                float f2 = (g_Unk10F8044 == 2 && FieldAt<uint8_t>(self, 0x28) == 0) ? g_FltF386B8 : g_FltEBE0D8;
                resultTask = Core::Hook::CallMethod<void*>(0x00ABC4F0, mem,
                    FieldAt<uint32_t>(self, 0x18),
                    FieldAt<uint32_t>(self, 0x1C),
                    FieldAt<float>(self, 0x20),
                    FieldAt<float>(self, 0x24),
                    animParam, f1, f2);
            }
        }
    }

    FieldAt<uint32_t>(ped, 0x270) &= 0xFFFFDFFFu;
    if (Core::Hook::Call<bool>(0x00462F90)) {
        CallVMethod<void, 61>(ped, 0.0f, 0);
    }
    return resultTask;
}

// 0x00ABF0C0 | slot[20]
void* __fastcall Hook_CTaskComplexDie_ControlSubTask(void* self, void* /*edx*/, void* ped) {
    if (FieldAt<uint8_t>(self, 0x28) == 0) {
        FieldAt<uint32_t>(ped, 0x29C) |= 0x80000000u;
    }

    void* retTask = FieldAt<void*>(self, 0x08);
    void* nmPending = FieldAt<void*>(self, 0x30);
    if (nmPending != nullptr) {
        retTask = nmPending;
        FieldAt<void*>(self, 0x30) = nullptr;
        bool isNM = (Core::Hook::Call<void*>(0x00D0F75A, nmPending, 0, GetRTTI_CTask(), GetRTTI_CTaskSimpleNM(), 0) != nullptr);

        uint8_t evtBuf[0x20] = {};
        Core::Hook::CallMethod<void>(0x00916490, evtBuf);
        FieldAt<uint32_t>(evtBuf, 0x00) = GetVtbl_CEventNewTask();
        FieldAt<uint8_t>(evtBuf, 0x0C) = isNM ? 1 : 0;
        FieldAt<void*>(evtBuf, 0x10) = nmPending;
        FieldAt<uint32_t>(evtBuf, 0x14) = 1;

        void* curSub = FieldAt<void*>(self, 0x08);
        bool aborted = false;
        if ((FieldAt<uint8_t>(curSub, 0x0C) & 1) == 0) {
            if (CallVMethod<bool, 5>(curSub, ped, 1, evtBuf)) {
                aborted = true;
            } else {
                curSub = FieldAt<void*>(self, 0x08);
                if ((FieldAt<uint8_t>(curSub, 0x0C) & 1) == 0 && CallVMethod<bool, 5>(curSub, ped, 2, evtBuf)) {
                    aborted = true;
                }
            }
            if (aborted) {
                FieldAt<uint32_t>(curSub, 0x0C) |= 2u;
            }
        }
        Core::Hook::CallMethod<void>(0x008A92C0, ped, 1);

        if (Core::Hook::Call<void*>(0x00D0F75A, retTask, 0, GetRTTI_CTask(), GetRTTI_CTaskSimpleNM(), 0) != nullptr) {
            void* ped38 = FieldAt<void*>(ped, 0x38);
            if (ped38 == nullptr || ped38 != FieldAt<void*>(ped, 0x7C4)) {
                Core::Hook::CallMethod<void>(0x0089F140, ped, 1, 1);
            }
        }
        FieldAt<uint32_t>(evtBuf, 0x00) = GetVtbl_CEventNewTask();
        Core::Hook::CallMethod<void>(0x009164B0, evtBuf);
    }

    bool ped210Cond = false;
    if (FieldAt<uint8_t>(ped, 0x210) != 0) {
        uint32_t s = FieldAt<uint32_t>(ped, 0xA84);
        if (s == 1 || s == 2) {
            ped210Cond = true;
        }
    }
    if (!ped210Cond && FieldAt<void*>(ped, 0x224) != nullptr) {
        void* hitData = Core::Hook::Call<void*>(0x00924E80, FieldAt<uint32_t>(self, 0x14));
        if (hitData != nullptr && ((FieldAt<uint32_t>(hitData, 0x20) >> 5) & 1u) != 0) {
            Core::Hook::CallMethod<void>(0x0089E010, ped, "BEEN_SHOT", g_FltEBE284, 0, 0);
            Core::Hook::CallMethod<void>(0x0089E010, ped, "BEEN_SHOT_SUBMIT", g_FltEBE284, 0, 0);
        }
    }

    Core::Hook::Call<void>(0x00ABC910, ped, 5);

    if ((FieldAt<uint8_t>(ped, 0x26C) & 4) != 0) {
        void* veh = FieldAt<void*>(ped, 0xB40);
        if (veh != nullptr && FieldAt<uint8_t>(ped, 0x219) == 0 && (FieldAt<uint32_t>(veh, 0x28) & 0x7C00u) != 0xC00u) {
            int32_t vehType = FieldAt<int32_t>(veh, 0x1354);
            if (FieldAt<uint8_t>(self, 0x50) != 0 && vehType != 4 && vehType != 2) {
                float velBuf[4] = {};
                float* vel = CallVMethod<float*, 59>(veh, velBuf);
                void* curVeh = FieldAt<void*>(ped, 0xB40);
                float dtScale = g_FltD50398 / g_TimeStep;
                float dvx = (vel[0] - FieldAt<float>(self, 0x40)) * dtScale;
                float dvy = (vel[1] - FieldAt<float>(self, 0x44)) * dtScale;
                float dvz = (vel[2] - FieldAt<float>(self, 0x48)) * dtScale;

                uint8_t* mat = FieldAt<uint8_t*>(curVeh, 0x20);
                float fwdAccel = FieldAt<float>(mat, 0x08) * dvz +
                                 FieldAt<float>(mat, 0x04) * dvy +
                                 FieldAt<float>(mat, 0x00) * dvx;
                bool isType1 = (FieldAt<int32_t>(curVeh, 0x1354) == 1);

                bool accelCheck = true;
                if (!isType1) {
                    float absFwd = (0.0f > fwdAccel) ? (g_FltEBDED0 - fwdAccel) : fwdAccel;
                    if (absFwd <= g_FltD93420) {
                        accelCheck = false;
                    }
                }

                if (accelCheck) {
                    int32_t seat = Core::Hook::CallMethod<int32_t>(0x009C6E40, curVeh, ped);
                    bool seatDirOk = false;
                    if ((seat == 0 || seat == 1) && fwdAccel > 0.0f) {
                        seatDirOk = true;
                    } else if ((seat == 2 || seat == 3) && 0.0f > fwdAccel) {
                        seatDirOk = true;
                    }
                    if (isType1 || seatDirOk) {
                        float timer54 = FieldAt<float>(self, 0x54) + g_TimeStep;
                        FieldAt<float>(self, 0x54) = timer54;
                        if (timer54 > g_FltF386BC) {
                            float r = Core::Hook::Call<float>(0x00438960, 0.0f, 1.0f);
                            if (g_FltEBE144 > r) {
                                void* leaveTask = TaskPoolAlloc();
                                if (leaveTask) {
                                    leaveTask = Core::Hook::CallMethod<void*>(0x00A2C920, leaveTask,
                                        FieldAt<void*>(ped, 0xB40), 0x444, 0.0f, ped);
                                }
                                uint8_t evtLeave[0x20] = {};
                                Core::Hook::CallMethod<void>(0x00918C90, evtLeave, 1, leaveTask, 1);
                                void* pedIntell = FieldAt<void*>(ped, 0x224);
                                Core::Hook::CallMethod<void>(0x00AA80D0, reinterpret_cast<uint8_t*>(pedIntell) + 0x84, evtLeave, 0, 1);
                                Core::Hook::CallMethod<void>(0x00918CC0, evtLeave);
                            }
                        }
                    } else {
                        FieldAt<float>(self, 0x54) = 0.0f;
                    }
                } else {
                    FieldAt<float>(self, 0x54) = 0.0f;
                }
            } else {
                FieldAt<float>(self, 0x54) = 0.0f;
            }

            float curVelBuf[4] = {};
            float* curVel = CallVMethod<float*, 59>(FieldAt<void*>(ped, 0xB40), curVelBuf);
            FieldAt<float>(self, 0x40) = curVel[0];
            FieldAt<float>(self, 0x44) = curVel[1];
            FieldAt<float>(self, 0x48) = curVel[2];
            FieldAt<float>(self, 0x4C) = curVel[3];
            FieldAt<uint8_t>(self, 0x50) = 1;
        }
    }

    float health = CallVMethod<float, 63>(ped);
    if (health > 0.0f) {
        FieldAt<uint32_t>(ped, 0xBB0) = 0x1B8;
    } else if (FieldAt<uint8_t>(ped, 0x218) == 0 && FieldAt<uint8_t>(ped, 0x219) != 0) {
        FieldAt<uint32_t>(ped, 0xBB0) = 0x1BC;
    } else {
        float val2C = static_cast<float>(FieldAt<uint16_t>(ped, 0x2C)) * g_FltEBE17C;
        FieldAt<uint32_t>(ped, 0xBB0) = (val2C != 0.0f) ? 0x1BA : 0x1BB;
    }
    return retTask;
}

// ============================================================================
// 6. CTaskComplexDrivingScenario (vt=0x00D6F41C, ID=353)
// ============================================================================

// 0x008FE490 | slot[0]
void* __fastcall Hook_CTaskComplexDrivingScenario_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x008F7140, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x008FA1E0 | slot[1]
void* __fastcall Hook_CTaskComplexDrivingScenario_Clone(void* self, void* /*edx*/) {
    void* clone = TaskPoolAlloc();
    if (!clone) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x008FA1A0, clone,
        FieldAt<uint32_t>(self, 0x14),
        FieldAt<void*>(self, 0x24));
}

// 0x004D4AA0 | slot[3]
eTaskType __fastcall Hook_CTaskComplexDrivingScenario_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(353);
}

// 0x008F7170 | slot[5]
bool __fastcall Hook_CTaskComplexDrivingScenario_MakeAbortable(void* self, void* /*edx*/, void* ped, int priority, void* evt) {
    if (priority != 2 && evt != nullptr && CallVMethod<int32_t, 1>(evt) == 0x83) {
        return false;
    }
    if (FieldAt<int32_t>(self, 0x14) == 0x5A && evt != nullptr &&
        CallVMethod<int32_t, 1>(evt) == 0x7F && (FieldAt<uint8_t>(ped, 0x26C) & 4) == 0) {
        void* veh = FieldAt<void*>(self, 0x24);
        if (veh != nullptr) {
            FieldAt<uint8_t>(veh, 0xF6D) &= 0x7Fu;
        }
    }
    void* subTask = FieldAt<void*>(self, 0x08);
    if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
        if (!CallVMethod<bool, 5>(subTask, ped, priority, evt)) {
            return false;
        }
        FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
    }
    return true;
}

// 0x008F88D0 | slot[7]
void* __fastcall Hook_CTaskComplexDrivingScenario_Slot7(void* self, void* /*edx*/, void* ped) {
    uint8_t dataBuf[0x28] = {};
    if (ped != nullptr) {
        Core::Hook::CallMethod<void>(0x008A3680, ped, dataBuf);
    }

    void* mgr = Core::Hook::CallMethod<void*>(0x0096D520, g_Unk1706E8C);
    void* res = nullptr;
    if (mgr != nullptr) {
        uint32_t arg1C = FieldAt<uint32_t>(self, 0x1C);
        uint32_t arg18 = (arg1C == 0 && FieldAt<uint8_t>(self, 0x20) != 0) ? 0u : FieldAt<uint32_t>(self, 0x18);
        uint32_t arg14 = FieldAt<uint32_t>(self, 0x14);
        eTaskType t = CallVMethod<eTaskType, 3>(self);
        res = Core::Hook::CallMethod<void*>(0x00C765F0, mgr, 1, t, arg14, arg18, arg1C, dataBuf);
    }

    if (ped != nullptr && res != nullptr) {
        void* ped6C = FieldAt<void*>(ped, 0x6C);
        if (ped6C != nullptr && FieldAt<uint8_t>(ped6C, 0x0E) != 0 && FieldAt<uint32_t>(res, 0x1C) == 0) {
            void* pedIntell = FieldAt<void*>(ped, 0x224);
            uint32_t outId = 0;
            float outFloats[4] = {};
            eTaskType t = CallVMethod<eTaskType, 3>(self);
            Core::Hook::CallMethod<void>(0x009A6CF0, reinterpret_cast<uint8_t*>(pedIntell) + 0x2E0, t, &outId, outFloats, 5);
            FieldAt<uint16_t>(res, 0x4A) = static_cast<uint16_t>(outId);
            FieldAt<float>(res, 0x50) = outFloats[0];
            FieldAt<float>(res, 0x54) = outFloats[1];
            FieldAt<float>(res, 0x58) = outFloats[2];
            FieldAt<float>(res, 0x5C) = outFloats[3];
        }
    }
    return res;
}

// 0x008FA210 | slot[19]
void* __fastcall Hook_CTaskComplexDrivingScenario_CreateFirstSubTask(void* self, void* /*edx*/, void* ped) {
    int32_t scenarioId = FieldAt<int32_t>(self, 0x14);
    auto allocSeq = []() -> void* {
        void* mem = TaskPoolAlloc();
        return mem ? Core::Hook::CallMethod<void*>(0x00A20E80, mem) : nullptr;
    };
    auto addSeqTask = [](void* seq, void* t) {
        Core::Hook::CallMethod<void>(0x00A1E770, seq, t);
    };
    auto allocCarWait = []() -> void* {
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        float r = Core::Hook::Call<float>(0x00438960, g_FltD82338, g_FltD50960);
        return Core::Hook::CallMethod<void*>(0x008F44B0, mem, r);
    };
    auto allocCar450 = []() -> void* {
        void* mem = TaskPoolAlloc();
        return mem ? Core::Hook::CallMethod<void*>(0x008F4500, mem) : nullptr;
    };
    auto allocScenarioAnim9B7B80 = [self]() -> void* {
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x009B7B80, mem,
            FieldAt<void*>(self, 0x24), 0, 0x15, 0, g_UnkF22B8C,
            0.0f, 0.0f, 0.0f,
            0, 4, 0x14, g_FltEBDED4, 0x1E, 0x14, 1);
    };
    auto allocControlMove = [self](float fmin, float fmax, uint32_t flags) -> void* {
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        float r = Core::Hook::Call<float>(0x00438960, fmin, fmax);
        return Core::Hook::CallMethod<void*>(0x00A2C920, mem, FieldAt<void*>(self, 0x24), flags, r, nullptr);
    };
    auto allocCarDrive = [self](uint32_t a, uint32_t b, uint32_t c) -> void* {
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00A2BCF0, mem, FieldAt<void*>(self, 0x24), a, b, c, 0.0f);
    };
    auto allocCar44E0 = []() -> void* {
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        float r = Core::Hook::Call<float>(0x00438960, 1.0f, g_FltDCB2A4);
        return Core::Hook::CallMethod<void*>(0x008F44E0, mem, r);
    };
    auto allocCar58B0 = [ped](uint32_t mode) -> void* {
        void* mem = TaskPoolAlloc();
        return mem ? Core::Hook::CallMethod<void*>(0x008F58B0, mem, mode, FieldAt<void*>(ped, 0xB40)) : nullptr;
    };

    switch (scenarioId) {
    case 85: {
        if (FieldAt<void*>(ped, 0xB40) == nullptr || (FieldAt<uint8_t>(ped, 0x26C) & 4) == 0) {
            return nullptr;
        }
        void* seq = allocSeq();
        addSeqTask(seq, allocCarWait());
        addSeqTask(seq, allocCar450());
        addSeqTask(seq, allocScenarioAnim9B7B80());
        addSeqTask(seq, allocControlMove(g_FltDCB2A4, g_FltD82338, 0x180));
        void* t1 = allocCarDrive(3, 0x10, 0);
        if (t1) { FieldAt<int32_t>(t1, 0x2C) = 2; }
        addSeqTask(seq, t1);
        void* t2 = allocCarDrive(1, 0x10, 0);
        if (t2) { FieldAt<int32_t>(t2, 0x2C) = 2; }
        addSeqTask(seq, t2);
        addSeqTask(seq, allocCar44E0());
        void* t3 = allocCarDrive(1, 0x1D, 0x4000);
        if (t3) { FieldAt<int32_t>(t3, 0x2C) = 2; }
        addSeqTask(seq, t3);
        void* t4 = allocCarDrive(3, 0x1D, 0x4000);
        if (t4) { FieldAt<int32_t>(t4, 0x2C) = 2; }
        addSeqTask(seq, t4);
        void* t5 = allocCarDrive(0, 0x1B, 0);
        if (t5) { FieldAt<int32_t>(t5, 0x2C) = 2; }
        addSeqTask(seq, t5);
        return seq;
    }
    case 86: {
        void* veh = FieldAt<void*>(ped, 0xB40);
        if (veh == nullptr || (FieldAt<uint8_t>(ped, 0x26C) & 4) == 0) {
            return nullptr;
        }
        void* seq = allocSeq();
        if (Core::Hook::CallMethod<bool>(0x009C5D60, veh, ped)) {
            addSeqTask(seq, allocCarWait());
            addSeqTask(seq, allocCar450());
            addSeqTask(seq, allocScenarioAnim9B7B80());
            addSeqTask(seq, allocCar58B0(2));
            addSeqTask(seq, allocCar58B0(1));
            addSeqTask(seq, allocCar58B0(3));
            addSeqTask(seq, allocCar44E0());
        } else {
            void* mem = TaskPoolAlloc();
            void* t = mem ? Core::Hook::CallMethod<void*>(0x00438CA0, mem) : nullptr;
            addSeqTask(seq, t);
            addSeqTask(seq, allocControlMove(g_FltDCB2A4, g_FltDCD0EC, 0x80));
        }
        return seq;
    }
    case 87: {
        void* veh = FieldAt<void*>(ped, 0xB40);
        if (veh == nullptr || (FieldAt<uint8_t>(ped, 0x26C) & 4) == 0) {
            return nullptr;
        }
        void* seq = allocSeq();
        if (Core::Hook::CallMethod<bool>(0x009C5D60, veh, ped)) {
            addSeqTask(seq, allocCarWait());
            addSeqTask(seq, allocCar450());
            addSeqTask(seq, allocScenarioAnim9B7B80());
            addSeqTask(seq, allocControlMove(g_FltDCB2A4, g_FltD82338, 0x180));
            void* t1 = allocCarDrive(1, 0x10, 0);
            if (t1) { FieldAt<int32_t>(t1, 0x2C) = 2; }
            addSeqTask(seq, t1);
            addSeqTask(seq, allocCar58B0(1));
            addSeqTask(seq, allocCar44E0());
            void* t2 = allocCarDrive(1, 0x1D, 0x4000);
            if (t2) { FieldAt<int32_t>(t2, 0x2C) = 2; }
            addSeqTask(seq, t2);
            void* t3 = allocCarDrive(0, 0x1B, 0);
            if (t3) { FieldAt<int32_t>(t3, 0x2C) = 2; }
            addSeqTask(seq, t3);
        } else {
            int32_t seat = Core::Hook::CallMethod<int32_t>(0x009C6E40, veh, ped);
            void* mem = TaskPoolAlloc();
            void* t = nullptr;
            if (mem) {
                int32_t targetId = Core::Hook::CallMethod<int32_t>(0x009C6E90, FieldAt<void*>(ped, 0xB40), seat);
                t = Core::Hook::CallMethod<void*>(0x008F4490, mem, targetId);
            }
            addSeqTask(seq, t);
            addSeqTask(seq, allocControlMove(0.0f, g_FltDCB2A4, 0x80));
        }
        return seq;
    }
    case 90: {
        void* seq = allocSeq();
        void* mem = TaskPoolAlloc();
        void* t1 = mem ? Core::Hook::CallMethod<void*>(0x008F8790, mem,
            FieldAt<uint32_t>(self, 0x14), 0, FieldAt<void*>(self, 0x24), 1, 1, 1) : nullptr;
        addSeqTask(seq, t1);
        void* t2 = allocCarDrive(0, 0x1B, 0);
        if (t2) { FieldAt<int32_t>(t2, 0x2C) = 2; }
        addSeqTask(seq, t2);
        return seq;
    }
    default:
        return nullptr;
    }
}

// ============================================================================
// 7. CTaskComplexEscapeBlast (vt=0x00D904B4, ID=944)
// ============================================================================

// 0x00AAA6C0 | slot[0]
void* __fastcall Hook_CTaskComplexEscapeBlast_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00AA89D0, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x00AA9160 | slot[1]
void* __fastcall Hook_CTaskComplexEscapeBlast_Clone(void* self, void* /*edx*/) {
    void* clone = TaskPoolAlloc();
    if (!clone) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00AA8960, clone,
        FieldAt<void*>(self, 0x14),
        reinterpret_cast<uint8_t*>(self) + 0x20,
        FieldAt<float>(self, 0x30),
        static_cast<uint32_t>(FieldAt<uint8_t>(self, 0x38)),
        FieldAt<float>(self, 0x34));
}

// 0x00AA89C0 | slot[3]
eTaskType __fastcall Hook_CTaskComplexEscapeBlast_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(944);
}

// 0x00AAA340 | slot[18]
void* __fastcall Hook_CTaskComplexEscapeBlast_CreateNextSubTask(void* self, void* /*edx*/, void* /*ped*/) {
    void* subTask = FieldAt<void*>(self, 0x08);
    int32_t subType = CallVMethod<int32_t, 3>(subTask);
    if ((subType == 0x38E || subType == 0x38F) && FieldAt<uint8_t>(self, 0x38) == 0) {
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00ABB8D0, mem, 0, 0x0098967F, -1);
    }
    return nullptr;
}

// 0x00AAA390 | slot[19]
void* __fastcall Hook_CTaskComplexEscapeBlast_CreateFirstSubTask(void* self, void* /*edx*/, void* ped) {
    Core::Hook::CallMethod<void>(0x00A5AA70, reinterpret_cast<uint8_t*>(ped) + 0x580,
        "EXPLOSION_IS_IMMINENT", 0, 0, 0, -1, 0, 0, 1.0f, 0, 0);
    Core::Hook::CallMethod<void>(0x008A70C0, ped, 0, -1);

    float* pedPos = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(FieldAt<void*>(ped, 0x20)) + 0x30);
    float dx = FieldAt<float>(self, 0x20) - pedPos[0];
    float dy = FieldAt<float>(self, 0x24) - pedPos[1];
    float dz = FieldAt<float>(self, 0x28) - pedPos[2];
    float distSq = dx * dx + dy * dy + dz * dz;
    float safeDist = FieldAt<float>(self, 0x30);

    if (distSq > safeDist * safeDist) {
        if (FieldAt<uint8_t>(self, 0x38) != 0) {
            return nullptr;
        }
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00ABB8D0, mem, 0, 0x0098967F, -1);
    }

    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    if (FieldAt<void*>(self, 0x14) != nullptr) {
        return Core::Hook::CallMethod<void*>(0x00AA8600, mem,
            FieldAt<void*>(self, 0x14), 0, safeDist, 0xF4240, 0x3E8, 1.0f, 0);
    }
    return Core::Hook::CallMethod<void*>(0x00AA8510, mem,
        reinterpret_cast<uint8_t*>(self) + 0x20, 0, safeDist, 0xF4240, 0);
}

// 0x00AA8EC0 | slot[20]
void* __fastcall Hook_CTaskComplexEscapeBlast_ControlSubTask(void* self, void* /*edx*/, void* ped) {
    float timer = FieldAt<float>(self, 0x34);
    if (timer > 0.0f) {
        timer -= g_TimeStep;
        FieldAt<float>(self, 0x34) = timer;
        if (0.0f >= timer) {
            void* subTask = FieldAt<void*>(self, 0x08);
            if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
                if (CallVMethod<bool, 5>(subTask, ped, 2, nullptr)) {
                    FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
                    return nullptr;
                }
            } else {
                return nullptr;
            }
            FieldAt<float>(self, 0x34) = g_FltDAFA18;
        }
        return FieldAt<void*>(self, 0x08);
    }

    void* entity = FieldAt<void*>(self, 0x14);
    if (entity == nullptr) {
        FieldAt<float>(self, 0x34) = g_FltD82338;
        return FieldAt<void*>(self, 0x08);
    }

    if ((FieldAt<uint32_t>(entity, 0x28) & 0x3C0u) == 0x80u) {
        if (((FieldAt<uint32_t>(entity, 0x28) >> 0x15) & 1u) == 0) {
            FieldAt<float>(self, 0x34) = g_FltD82338;
        }
        uint8_t* subObj = reinterpret_cast<uint8_t*>(entity) + 0x1120;
        if (!Core::Hook::CallMethod<bool>(0x008AE620, subObj)) {
            float val = FieldAt<float>(subObj, 0x08);
            if (val <= g_FltEBE00C || 0.0f <= val) {
                FieldAt<float>(self, 0x34) = g_FltD82338;
            }
        }
    }
    return FieldAt<void*>(self, 0x08);
}

// ============================================================================
// 8. CTaskComplexExtinguishFires (vt=0x00D92BA4, ID=604)
// ============================================================================

// 0x00AB93F0 | slot[0]
void* __fastcall Hook_CTaskComplexExtinguishFires_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00AB7F20, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x00AB8840 | slot[1]
void* __fastcall Hook_CTaskComplexExtinguishFires_Clone(void* /*self*/, void* /*edx*/) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00AB7EF0, mem);
}

// 0x00AB7F10 | slot[3]
eTaskType __fastcall Hook_CTaskComplexExtinguishFires_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(604);
}

// 0x00AB8BA0 | slot[18]
void* __fastcall Hook_CTaskComplexExtinguishFires_CreateNextSubTask(void* self, void* /*edx*/, void* ped) {
    int32_t subType = CallVMethod<int32_t, 3>(FieldAt<void*>(self, 0x08));
    if (subType == 0x387) {
        void* fire = Core::Hook::CallMethod<void*>(0x00AB80D0, self, ped);
        if (FieldAt<void*>(self, 0x14) == fire) {
            void* mem = TaskPoolAlloc();
            if (!mem) {
                return nullptr;
            }
            return Core::Hook::CallMethod<void*>(0x00A1D730, mem, 0x7D0, 0, 0, g_FltD5829C);
        }
        return CallVMethod<void*, 19>(self, ped);
    }
    if (subType == 0xCB || subType == 0x3FC) {
        void* fire = Core::Hook::CallMethod<void*>(0x00AB80D0, self, ped);
        void* curFire = FieldAt<void*>(self, 0x14);
        if (fire == curFire && curFire != nullptr) {
            Core::Hook::CallMethod<void>(0x00A28D80, curFire);
            FieldAt<void*>(self, 0x14) = nullptr;
        }
        return CallVMethod<void*, 19>(self, ped);
    }
    return nullptr;
}

// 0x00AB8C40 | slot[19]
void* __fastcall Hook_CTaskComplexExtinguishFires_CreateFirstSubTask(void* self, void* /*edx*/, void* ped) {
    void* fire = Core::Hook::CallMethod<void*>(0x00AB80D0, self, ped);
    if (!fire) {
        FieldAt<void*>(self, 0x14) = nullptr;
        return nullptr;
    }
    FieldAt<void*>(self, 0x14) = fire;

    void* moveTask = nullptr;
    void* memMove = TaskPoolAlloc();
    if (memMove) {
        float firePos[4] = {};
        void* pos = Core::Hook::CallMethod<void*>(0x00A28E00, fire, firePos);
        moveTask = Core::Hook::CallMethod<void*>(0x00A0DF00, memMove, 3, pos, g_FltDCAFF0, g_FltD84E5C, 0, 0);
    }

    void* ctrlMem = TaskPoolAlloc();
    if (!ctrlMem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00A1D830, ctrlMem, moveTask, 0, 0, 0.0f);
}

// 0x00AB8CE0 | slot[20]
void* __fastcall Hook_CTaskComplexExtinguishFires_ControlSubTask(void* self, void* /*edx*/, void* ped) {
    void* subTask = FieldAt<void*>(self, 0x08);
    int32_t subType = CallVMethod<int32_t, 3>(subTask);
    if (subType == 0x3FC) {
        void* fire = Core::Hook::CallMethod<void*>(0x00AB80D0, self, ped);
        if (fire != FieldAt<void*>(self, 0x14)) {
            if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
                if (!CallVMethod<bool, 5>(subTask, ped, 1, nullptr)) {
                    return FieldAt<void*>(self, 0x08);
                }
                FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
            }
            return CallVMethod<void*, 19>(self, ped);
        }
    } else if (subType == 0x11D) {
        void* subSubTask = FieldAt<void*>(subTask, 0x14);
        if (subSubTask != nullptr && CallVMethod<int32_t, 3>(subSubTask) == 0x387) {
            void* fire = Core::Hook::CallMethod<void*>(0x00AB80D0, self, ped);
            if (!fire) {
                return nullptr;
            }
            if (FieldAt<void*>(self, 0x14) != fire) {
                FieldAt<void*>(self, 0x14) = fire;
                float firePos[4] = {};
                void* pos = Core::Hook::CallMethod<void*>(0x00A28E00, fire, firePos);
                Core::Hook::CallMethod<void>(0x00A1DAC0, subTask, ped, pos, 0);
                Core::Hook::CallMethod<void>(0x00A1DB20, subTask, ped, g_FltDCAFF0);
            }
        }
    }
    return FieldAt<void*>(self, 0x08);
}

// ============================================================================
// 9. CTaskComplexGangHasslePed (vt=0x00D92004, ID=1212)
// ============================================================================

// 0x00AB3AE0 | slot[0]
void* __fastcall Hook_CTaskComplexGangHasslePed_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00AB2D30, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x00AB3450 | slot[1]
void* __fastcall Hook_CTaskComplexGangHasslePed_Clone(void* self, void* /*edx*/) {
    void* clone = TaskPoolAlloc();
    if (!clone) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00AB2CD0, clone, FieldAt<void*>(self, 0x14));
}

// 0x00AB2D20 | slot[3]
eTaskType __fastcall Hook_CTaskComplexGangHasslePed_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(1212);
}

// 0x00AB30A0 | slot[5]
bool __fastcall Hook_CTaskComplexGangHasslePed_MakeAbortable(void* self, void* /*edx*/, void* ped, int priority, void* evt) {
    void* pedIntell = FieldAt<void*>(ped, 0x224);
    void* intellObj = CallVMethod<void*, 8>(pedIntell);
    void* activeTask = FieldAt<void*>(intellObj, 0x0C);
    if (activeTask != nullptr && CallVMethod<int32_t, 3>(activeTask) == 0x4BC) {
        FieldAt<uint8_t>(self, 0x30) = 1;
        intellObj = CallVMethod<void*, 8>(FieldAt<void*>(ped, 0x224));
        if (FieldAt<void*>(intellObj, 0x08) == nullptr) {
            FieldAt<uint32_t>(evt, 0x04) += 1;
            return false;
        }
        Core::Hook::CallMethod<void>(0x00A68640, intellObj);
    }

    void* subTask = FieldAt<void*>(self, 0x08);
    if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
        if (!CallVMethod<bool, 5>(subTask, ped, priority, evt)) {
            return false;
        }
        FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
    }
    return true;
}

// 0x00AB3480 | slot[18]
void* __fastcall Hook_CTaskComplexGangHasslePed_CreateNextSubTask(void* self, void* /*edx*/, void* /*ped*/) {
    FieldAt<int32_t>(self, 0x1C) = 1;
    return SpawnSimpleDoNothing();
}

// 0x00AB34D0 | slot[19]
void* __fastcall Hook_CTaskComplexGangHasslePed_CreateFirstSubTask(void* self, void* /*edx*/, void* ped) {
    float* pedPos = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(FieldAt<void*>(ped, 0x20)) + 0x30);
    FieldAt<float>(self, 0x20) = pedPos[0];
    FieldAt<float>(self, 0x24) = pedPos[1];
    FieldAt<float>(self, 0x28) = pedPos[2];
    FieldAt<float>(self, 0x2C) = pedPos[3];
    return SpawnSimpleDoNothing();
}

// 0x00AB3540 | slot[20]
void* __fastcall Hook_CTaskComplexGangHasslePed_ControlSubTask(void* self, void* /*edx*/, void* ped) {
    uint8_t var15 = FieldAt<uint8_t>(self, 0x30);
    void* targetPed = FieldAt<void*>(self, 0x14);
    FieldAt<uint8_t>(self, 0x30) = 0;

    if (!targetPed) {
        void* subTask = FieldAt<void*>(self, 0x08);
        if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0 && CallVMethod<bool, 5>(subTask, ped, 2, nullptr)) {
            FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
        }
        return nullptr;
    }

    float timer18 = FieldAt<float>(self, 0x18) + g_TimeStep;
    FieldAt<float>(self, 0x18) = timer18;

    float* pedPos = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(FieldAt<void*>(ped, 0x20)) + 0x30);
    float* targetPos = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(FieldAt<void*>(targetPed, 0x20)) + 0x30);

    float dxPT = pedPos[0] - targetPos[0];
    float dyPT = pedPos[1] - targetPos[1];
    float dzPT = pedPos[2] - targetPos[2];
    float distPTSq = dxPT * dxPT + dyPT * dyPT + dzPT * dzPT;

    float dxPI = pedPos[0] - FieldAt<float>(self, 0x20);
    float dyPI = pedPos[1] - FieldAt<float>(self, 0x24);
    float dzPI = pedPos[2] - FieldAt<float>(self, 0x28);
    float distPISq = dxPI * dxPI + dyPI * dyPI + dzPI * dzPI;

    float dxTI = targetPos[0] - FieldAt<float>(self, 0x20);
    float dyTI = targetPos[1] - FieldAt<float>(self, 0x24);
    float dzTI = targetPos[2] - FieldAt<float>(self, 0x28);
    float distTISq = dxTI * dxTI + dyTI * dyTI + dzTI * dzTI;

    float distF8Sq = g_FltF380F8 * g_FltF380F8;
    bool var17 = false;
    if ((distPISq < distF8Sq || distTISq < distF8Sq) &&
        timer18 > g_FltF38104 &&
        distPTSq > (g_FltF380FC * g_FltF380FC) &&
        (FieldAt<uint8_t>(targetPed, 0x26C) & 4) == 0) {
        var17 = true;
    }
    bool var16 = (distPTSq > distF8Sq);

    float heading = Core::Hook::Call<float>(0x00A4E320, targetPos[0], targetPos[1], pedPos[0], pedPos[1]);
    bool bl = false;
    if (!Core::Hook::CallMethod<bool>(0x009AB640, reinterpret_cast<uint8_t*>(targetPed) + 0x2B0, 1) &&
        (FieldAt<uint8_t>(targetPed, 0x26C) & 4) == 0 &&
        (var15 != 0 || (timer18 > g_FltF38108 && !Core::Hook::Call<bool>(0x00803E00)))) {
        bl = true;
    }

    if (g_Unk10F8044 == 1 && FieldAt<int32_t>(ped, 0xBB4) == 6) {
        uint8_t* ptr218 = reinterpret_cast<uint8_t*>(targetPed) + 0x218;
        if (ptr218[0] == 0 && ptr218[1] != 0 && bl) {
            CallVMethod<bool, 5>(self, ped, 2, nullptr);
            return nullptr;
        }
    }

    int32_t state = FieldAt<int32_t>(self, 0x1C);
    if (state == 0) {
        const char* line = (g_Unk1667C40 != 1) ? "GANG_WATCH_THIS_GUY_SOLO" : "GANG_WATCH_THIS_GUY_RESP";
        Core::Hook::CallMethod<void>(0x0089E010, ped, line, g_FltDCE034, 0, 0);
        if (Core::Hook::CallMethod<bool>(0x009AB6D0, reinterpret_cast<uint8_t*>(FieldAt<void*>(self, 0x14)) + 0x2B0, 1)) {
            Core::Hook::CallMethod<void>(0x0089E010, ped, "GANG_WEAPON_WARNING", g_FltDCE034, 0, 0);
        }
        if (FieldAt<float>(self, 0x18) > g_FltF38100 ||
            Core::Hook::CallMethod<bool>(0x00426910, reinterpret_cast<uint8_t*>(FieldAt<void*>(ped, 0x224)) + 0x2E0, 0x1AF, 0)) {
            FieldAt<int32_t>(self, 0x1C) = 1;
        }
        FieldAt<float>(ped, 0xAB4) = heading;
        return FieldAt<void*>(self, 0x08);
    }

    if (state == 1) {
        Core::Hook::CallMethod<void>(0x0089E010, ped, "GANG_ASK_PLAYER_LEAVE", g_FltDCE034, 0, 0);
        if (Core::Hook::CallMethod<bool>(0x009AB6D0, reinterpret_cast<uint8_t*>(FieldAt<void*>(self, 0x14)) + 0x2B0, 1)) {
            Core::Hook::CallMethod<void>(0x0089E010, ped, "GANG_WEAPON_WARNING", g_FltDCE034, 0, 0);
        }
        if (var17) {
            if (CallVMethod<bool, 5>(self, ped, 1, nullptr)) {
                FieldAt<int32_t>(self, 0x1C) = 2;
                void* ctrlMem = TaskPoolAlloc();
                if (!ctrlMem) {
                    return nullptr;
                }
                void* gotoMem = TaskPoolAlloc();
                void* gotoTask = nullptr;
                if (gotoMem) {
                    void* tgt = FieldAt<void*>(self, 0x14);
                    void* pos = reinterpret_cast<uint8_t*>(FieldAt<void*>(tgt, 0x20)) + 0x30;
                    gotoTask = Core::Hook::CallMethod<void*>(0x009F5C90, gotoMem, 2, pos, g_FltD842DC, g_FltD842E0, 0.0f, -1, 1, 0, 0, 1);
                }
                return Core::Hook::CallMethod<void*>(0x00A1D830, ctrlMem, gotoTask, 0, 0, 0.0f);
            }
        } else if (var16) {
            if (CallVMethod<bool, 5>(self, ped, 1, nullptr)) {
                return nullptr;
            }
        } else if (bl) {
            if (CallVMethod<bool, 5>(self, ped, 1, nullptr)) {
                FieldAt<int32_t>(self, 0x1C) = 3;
                void* mem = TaskPoolAlloc();
                if (!mem) {
                    return nullptr;
                }
                return Core::Hook::CallMethod<void*>(0x00A74C30, mem, FieldAt<void*>(self, 0x14), 0.0f);
            }
        }
        FieldAt<float>(ped, 0xAB4) = heading;
        return FieldAt<void*>(self, 0x08);
    }

    if (state == 2) {
        Core::Hook::CallMethod<void>(0x0089E010, ped, "GANG_CHASE", g_FltDCE034, 0, 0);
        if (Core::Hook::CallMethod<bool>(0x009AB6D0, reinterpret_cast<uint8_t*>(FieldAt<void*>(self, 0x14)) + 0x2B0, 1)) {
            Core::Hook::CallMethod<void>(0x0089E010, ped, "GANG_WEAPON_WARNING", g_FltDCE034, 0, 0);
        }
        if (!var17) {
            if (CallVMethod<bool, 5>(self, ped, 1, nullptr)) {
                FieldAt<int32_t>(self, 0x1C) = 1;
                void* mem = TaskPoolAlloc();
                if (!mem) {
                    return nullptr;
                }
                return Core::Hook::CallMethod<void*>(0x00448570, mem, 0, 0);
            }
        } else if (bl) {
            if (CallVMethod<bool, 5>(self, ped, 1, nullptr)) {
                Core::Hook::CallMethod<bool>(0x004483E0, ped, "GANG_ATTACK_WARNING", 0, 0, 0, -1, 0, 0, 1.0f, 0);
                FieldAt<int32_t>(self, 0x1C) = 3;
                void* mem = TaskPoolAlloc();
                if (!mem) {
                    return nullptr;
                }
                return Core::Hook::CallMethod<void*>(0x00A74C30, mem, FieldAt<void*>(self, 0x14), 0.0f);
            }
        }
        void* tgt = FieldAt<void*>(self, 0x14);
        void* pos = reinterpret_cast<uint8_t*>(FieldAt<void*>(tgt, 0x20)) + 0x30;
        Core::Hook::CallMethod<void>(0x00A1DAC0, FieldAt<void*>(self, 0x08), ped, pos, 0);
        return FieldAt<void*>(self, 0x08);
    }

    return FieldAt<void*>(self, 0x08);
}

// ============================================================================
// 10. CTaskComplexGetOutOfWater (vt=0x00D85934, ID=967)
// ============================================================================

// 0x00A19700 | slot[0]
void* __fastcall Hook_CTaskComplexGetOutOfWater_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00A0B0E0, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x00A13290 | slot[1]
void* __fastcall Hook_CTaskComplexGetOutOfWater_Clone(void* self, void* /*edx*/) {
    void* clone = TaskPoolAlloc();
    if (!clone) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00A10260, clone,
        FieldAt<float>(self, 0x34),
        FieldAt<float>(self, 0x38));
}

// 0x00A0B110 | slot[3]
eTaskType __fastcall Hook_CTaskComplexGetOutOfWater_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(967);
}

// 0x00A197C0 | slot[18]
void* __fastcall Hook_CTaskComplexGetOutOfWater_CreateNextSubTask(void* self, void* /*edx*/, void* ped) {
    int32_t subType = CallVMethod<int32_t, 3>(FieldAt<void*>(self, 0x08));
    if (subType == 0xCB) {
        void* route = FieldAt<void*>(self, 0x30);
        if (route != nullptr) {
            Core::Hook::Call<void>(0x0093C280, route);
            FieldAt<void*>(self, 0x30) = nullptr;
            return Core::Hook::CallMethod<void*>(0x00A16E60, self, ped, 0xCB);
        }
    }
    return nullptr;
}

// 0x00A19730 | slot[19]
void* __fastcall Hook_CTaskComplexGetOutOfWater_CreateFirstSubTask(void* self, void* /*edx*/, void* ped) {
    void* waterData = Core::Hook::CallMethod<void*>(0x0089DD80, ped);
    if (waterData != nullptr) {
        uint8_t* entry = reinterpret_cast<uint8_t*>(waterData) + 0x08;
        void* p3C = Core::Hook::CallMethod<void*>(0x00A66B40, entry);
        if (p3C != nullptr && p3C != ped && (FieldAt<uint8_t>(p3C, 0x29C) & 4) == 0) {
            FieldAt<int32_t>(self, 0x44) = 1;
        }
    }
    if ((FieldAt<uint8_t>(ped, 0x29C) & 4) == 0) {
        return Core::Hook::CallMethod<void*>(0x00A16E60, self, ped, 0xCA);
    }
    if (FieldAt<int32_t>(self, 0x44) == 1) {
        return Core::Hook::CallMethod<void*>(0x00A16E60, self, ped, 0x3AE);
    }
    return Core::Hook::CallMethod<void*>(0x00A16E60, self, ped, 0xCB);
}

// 0x00A19810 | slot[20]
void* __fastcall Hook_CTaskComplexGetOutOfWater_ControlSubTask(void* self, void* /*edx*/, void* ped) {
    void* subTask = FieldAt<void*>(self, 0x08);
    if (CallVMethod<int32_t, 3>(subTask) == 0xCB) {
        void* route = FieldAt<void*>(self, 0x30);
        if (route != nullptr && Core::Hook::Call<bool>(0x00939300, route)) {
            uint32_t tmp = 0;
            int32_t res = Core::Hook::Call<int32_t>(0x0093D220, route, reinterpret_cast<uint8_t*>(self) + 0x20, &tmp, 5);
            FieldAt<void*>(self, 0x30) = nullptr;
            if (res != 0) {
                Core::Hook::CallMethod<bool>(0x00438870, FieldAt<void*>(self, 0x08), ped, 2, 0);
                return nullptr;
            }
            FieldAt<uint8_t>(self, 0x40) = 1;
            if (Core::Hook::CallMethod<bool>(0x00438870, FieldAt<void*>(self, 0x08), ped, 2, 0)) {
                return Core::Hook::CallMethod<void*>(0x00A16E60, self, ped, 0x3AE);
            }
        }
    }

    if (FieldAt<int32_t>(self, 0x44) == 1) {
        subTask = FieldAt<void*>(self, 0x08);
        if (CallVMethod<int32_t, 3>(subTask) == 0x11D) {
            void* sub14 = FieldAt<void*>(subTask, 0x14);
            if (sub14 != nullptr && CallVMethod<int32_t, 3>(sub14) == 0x3AE) {
                void* subMove = Core::Hook::CallMethod<void*>(0x00A1D940, subTask, ped);
                if (subMove != nullptr && CallVMethod<int32_t, 3>(subMove) == 0x3AE) {
                    int32_t state = Core::Hook::CallMethod<int32_t>(0x009F0FD0, subMove);
                    if (state == 2 && FieldAt<int8_t>(subMove, 0x9A) >= 2) {
                        if (Core::Hook::CallMethod<bool>(0x00438870, FieldAt<void*>(self, 0x08), ped, 2, 0)) {
                            FieldAt<int32_t>(self, 0x44) = 2;
                            return Core::Hook::CallMethod<void*>(0x00A16E60, self, ped, 0xCB);
                        }
                    }
                }
            }
        }
    }
    return FieldAt<void*>(self, 0x08);
}

// ============================================================================
// 11. CTaskComplexHitResponse (vt=0x00D9377C, ID=230)
// ============================================================================

// 0x00AC0FF0 | slot[0]
void* __fastcall Hook_CTaskComplexHitResponse_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00ABC8C0, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x00ABE110 | slot[1]
void* __fastcall Hook_CTaskComplexHitResponse_Clone(void* self, void* /*edx*/) {
    void* clone = TaskPoolAlloc();
    if (!clone) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00ABC890, clone, FieldAt<int32_t>(self, 0x14));
}

// 0x00ABC8B0 | slot[3]
eTaskType __fastcall Hook_CTaskComplexHitResponse_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(230);
}

// 0x00ABFB60 | slot[19]
void* __fastcall Hook_CTaskComplexHitResponse_CreateFirstSubTask(void* self, void* /*edx*/, void* /*ped*/) {
    int32_t hitType = FieldAt<int32_t>(self, 0x14);
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    switch (hitType) {
    case 0: return Core::Hook::CallMethod<void*>(0x00ABCB50, mem);
    case 1: return Core::Hook::CallMethod<void*>(0x00ABC470, mem);
    case 2: return Core::Hook::CallMethod<void*>(0x00AAA6F0, mem);
    case 3: return Core::Hook::CallMethod<void*>(0x00ABC4B0, mem);
    default:
        TaskPoolFree(mem);
        return nullptr;
    }
}

// ============================================================================
// 12. CTaskComplexInWater (vt=0x00D86B34, ID=268)
// ============================================================================

// 0x00A26180 | slot[0]
void* __fastcall Hook_CTaskComplexInWater_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00A1EC90, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x00A24300 | slot[1]
void* __fastcall Hook_CTaskComplexInWater_Clone(void* self, void* /*edx*/) {
    void* mem = TaskPoolAlloc();
    void* clone = mem ? Core::Hook::CallMethod<void*>(0x00A1EC00, mem,
        FieldAt<void*>(self, 0x44),
        FieldAt<void*>(self, 0x48),
        0) : nullptr;
    if (clone != nullptr && FieldAt<uint8_t>(self, 0x68) != 0) {
        FieldAt<float>(clone, 0x20) = FieldAt<float>(self, 0x20);
        FieldAt<float>(clone, 0x24) = FieldAt<float>(self, 0x24);
        FieldAt<float>(clone, 0x28) = FieldAt<float>(self, 0x28);
        FieldAt<float>(clone, 0x2C) = FieldAt<float>(self, 0x2C);
        FieldAt<uint8_t>(clone, 0x68) = 1;
    }
    return clone;
}

// 0x004D2C80 | slot[3]
eTaskType __fastcall Hook_CTaskComplexInWater_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(268);
}

// 0x00A24370 | slot[18]
void* __fastcall Hook_CTaskComplexInWater_CreateNextSubTask(void* self, void* /*edx*/, void* ped) {
    int32_t subType = CallVMethod<int32_t, 3>(FieldAt<void*>(self, 0x08));
    if (subType == 0x2DE || subType == 0x845) {
        return CallVMethod<void*, 19>(self, ped);
    }
    if (subType == 0x3C7) {
        int32_t n = FieldAt<int32_t>(self, 0x6C) + 1;
        int32_t limit = FieldAt<int32_t>(self, 0x70);
        FieldAt<int32_t>(self, 0x6C) = (n < limit) ? n : limit;
        return CallVMethod<void*, 19>(self, ped);
    }
    if (subType == 0x518) {
        volatile float unusedHealth = CallVMethod<float, 63>(ped);
        (void)unusedHealth;
        return nullptr;
    }
    if (subType == 0xCB) {
        int32_t idx = Core::Hook::CallMethod<int32_t>(0x0092F590, g_Unk1548F88, 0x3B);
        if (idx != -1 && Core::Hook::Call<bool>(0x00832DD0, idx, g_StreamingModuleId2)) {
            void* mem = TaskPoolAlloc();
            return mem ? Core::Hook::CallMethod<void*>(0x00C65280, mem, 7, 0x3B, 0x0F, -1, 0) : nullptr;
        }
        void* mem = TaskPoolAlloc();
        return mem ? Core::Hook::CallMethod<void*>(0x00A1D730, mem, 0x3E8, 0, 0, g_FltD5829C) : nullptr;
    }
    return nullptr;
}

// 0x00A24530 | slot[19]
void* __fastcall Hook_CTaskComplexInWater_CreateFirstSubTask(void* self, void* /*edx*/, void* ped) {
    FieldAt<uint32_t>(ped, 0x26C) &= 0xFFFBFFFFu;
    Core::Hook::CallMethod<void>(0x00A1EEF0, self, ped);

    void* ped38 = FieldAt<void*>(ped, 0x38);
    if (ped38 != nullptr && ped38 == FieldAt<void*>(ped, 0x7C4)) {
        void* mem = TaskPoolAlloc();
        return mem ? Core::Hook::CallMethod<void*>(0x00C58E70, mem, 0xFA, 0x1F4, g_FltEBDED4, g_FltEBDED4) : nullptr;
    }

    if (FieldAt<uint8_t>(ped, 0x219) != 0) {
        void* mem = TaskPoolAlloc();
        return mem ? Core::Hook::CallMethod<void*>(0x009AE2F0, mem) : nullptr;
    }

    uint32_t randScaled = static_cast<uint32_t>(static_cast<float>(Core::GameCRT::Rand() & 0xFFFF) * g_FltEBE1D8 * g_FltD86EEC);
    FieldAt<int32_t>(self, 0x4C) = 0x1388 - static_cast<int32_t>(randScaled);

    void* water1EF5 = Core::Hook::CallMethod<void*>(0x00A1EF50, self, ped);
    void* subTask = FieldAt<void*>(self, 0x08);
    bool is2DE = (subTask != nullptr && CallVMethod<int32_t, 3>(subTask) == 0x2DE);

    void* waterData = Core::Hook::CallMethod<void*>(0x0089DD80, ped);
    FieldAt<void*>(self, 0x44) = waterData;

    if (waterData != nullptr && (FieldAt<uint8_t>(waterData, 0x56) & 1) != 0) {
        void* ownerPed = Core::Hook::CallMethod<void*>(0x00A66B40, reinterpret_cast<uint8_t*>(waterData) + 0x08);
        if (ownerPed != nullptr && Core::Hook::CallMethod<bool>(0x0089DCB0, ped, g_FltD82338)) {
            void* targetEnt = nullptr;
            if ((FieldAt<uint8_t>(ownerPed, 0x26C) & 4) == 0 ||
                (targetEnt = FieldAt<void*>(ownerPed, 0xB40)) == nullptr) {
                void* unkAC0 = FieldAt<void*>(ownerPed, 0xAC0);
                if (unkAC0 != nullptr && (FieldAt<uint32_t>(unkAC0, 0x28) & 0x3C0u) == 0x80u) {
                    targetEnt = unkAC0;
                }
            }
            if (targetEnt != nullptr && FieldAt<int32_t>(targetEnt, 0x1354) == 2 && !is2DE) {
                void* mem = TaskPoolAlloc();
                return mem ? Core::Hook::CallMethod<void*>(0x00A2BCF0, mem, targetEnt, -6, 0x0B, 0, 0.0f) : nullptr;
            }
            void* swimMem = TaskPoolAlloc();
            void* swimTask = swimMem ? Core::Hook::CallMethod<void*>(0x00A17400, swimMem, FieldAt<void*>(self, 0x44)) : nullptr;
            void* ctrlMem = TaskPoolAlloc();
            if (!ctrlMem) {
                return nullptr;
            }
            void* idleMem = TaskPoolAlloc();
            void* idleTask = idleMem ? Core::Hook::CallMethod<void*>(0x009AE2F0, idleMem) : nullptr;
            return Core::Hook::CallMethod<void*>(0x00A1D830, ctrlMem, swimTask, idleTask, 2, 0.0f);
        }
    }

    if (water1EF5 != nullptr) {
        void* ent18 = FieldAt<void*>(water1EF5, 0x18);
        if (ent18 != nullptr && FieldAt<int32_t>(ent18, 0x1354) == 2 && !is2DE) {
            void* mem = TaskPoolAlloc();
            return mem ? Core::Hook::CallMethod<void*>(0x00A2BCF0, mem, ent18, FieldAt<int32_t>(water1EF5, 0x24), 0x0B, 0, 0.0f) : nullptr;
        }
    }

    void* ent48 = FieldAt<void*>(self, 0x48);
    if (ent48 != nullptr && Core::Hook::CallMethod<bool>(0x0089DCB0, ped, g_FltD82338)) {
        float vec[4] = { g_FltDCB2A0, g_FltDCB2A0, 0.0f, 0.0f };
        void* followMem = TaskPoolAlloc();
        void* followTask = followMem ? Core::Hook::CallMethod<void*>(0x00AB2D70, followMem, ent48, vec, 1, -1, g_FltD7817C, g_FltD7E2BC, 1) : nullptr;
        void* ctrlMem = TaskPoolAlloc();
        if (!ctrlMem) {
            return nullptr;
        }
        void* idleMem = TaskPoolAlloc();
        void* idleTask = idleMem ? Core::Hook::CallMethod<void*>(0x009AE2F0, idleMem) : nullptr;
        return Core::Hook::CallMethod<void*>(0x00A1D830, ctrlMem, followTask, idleTask, 2, 0.0f);
    }

    if (FieldAt<uint8_t>(self, 0x68) != 0 && Core::Hook::CallMethod<bool>(0x0089DCB0, ped, g_FltD82338)) {
        void* gotoMem = TaskPoolAlloc();
        void* gotoTask = gotoMem ? Core::Hook::CallMethod<void*>(0x009F5C90, gotoMem,
            2, reinterpret_cast<uint8_t*>(self) + 0x20, g_FltD842DC, g_FltD842E0, 0.0f, -1, 1, 0, 0, 1) : nullptr;
        void* ctrlMem = TaskPoolAlloc();
        if (!ctrlMem) {
            return nullptr;
        }
        void* idleMem = TaskPoolAlloc();
        void* idleTask = idleMem ? Core::Hook::CallMethod<void*>(0x009AE2F0, idleMem) : nullptr;
        return Core::Hook::CallMethod<void*>(0x00A1D830, ctrlMem, gotoTask, idleTask, 2, 0.0f);
    }

    if (((~(FieldAt<uint32_t>(ped, 0x268) >> 9)) & 1u) != 0 &&
        FieldAt<int32_t>(self, 0x6C) < FieldAt<int32_t>(self, 0x70)) {
        void* mem = TaskPoolAlloc();
        return mem ? Core::Hook::CallMethod<void*>(0x00A10260, mem, g_FltD59918, g_FltDCB2A4) : nullptr;
    }

    void* mem = TaskPoolAlloc();
    return mem ? Core::Hook::CallMethod<void*>(0x009AE2F0, mem) : nullptr;
}

// 0x00A261B0 | slot[20]
void* __fastcall Hook_CTaskComplexInWater_ControlSubTask(void* self, void* /*edx*/, void* ped) {
    Core::Hook::CallMethod<void>(0x00686AD0, FieldAt<void*>(ped, 0x7C4), 0x1000, 1);

    bool has2DE = (CallVMethod<void*, 15>(self, 0x2DE) != nullptr);
    if ((FieldAt<uint8_t>(ped, 0x118) & 1) == 0) {
        if (has2DE) {
            return FieldAt<void*>(self, 0x08);
        }
        if (CallVMethod<void*, 15>(self, 0xFE) == nullptr) {
            if ((FieldAt<uint8_t>(self, 0x0C) & 1) == 0) {
                if (!CallVMethod<bool, 5>(self, ped, 1, nullptr)) {
                    goto continue_control;
                }
                FieldAt<uint32_t>(self, 0x0C) |= 2u;
            }
            return nullptr;
        }
    }

continue_control:
    Core::Hook::CallMethod<void>(0x00A1ECB0, self, ped);

    uint8_t* pedIntell = FieldAt<uint8_t*>(ped, 0x224) + 0x44;
    void* activeTask = nullptr;
    for (int i = 0; i < 3; ++i) {
        void* t = FieldAt<void*>(pedIntell, 0x2C + i * 4);
        if (t != nullptr && (FieldAt<uint8_t>(t, 0x0C) & 1) == 0) {
            activeTask = t;
            break;
        }
    }

    if (activeTask != nullptr && CallVMethod<int32_t, 3>(activeTask) == 0x125) {
        void* mat = FieldAt<void*>(ped, 0x20);
        float pedZ = FieldAt<float>(mat, 0x38);
        if ((FieldAt<float>(self, 0x38) - g_FltD79274) > pedZ ||
            (FieldAt<float>(self, 0x54) - g_FltD79274) >= pedZ) {
            FieldAt<uint32_t>(ped, 0x26C) &= 0xFFFFDFFFu;
            FieldAt<uint32_t>(ped, 0x118) |= 1u;
            void* mgr = Core::Hook::CallMethod<void*>(0x0088F6C0, FieldAt<void*>(ped, 0x224));
            bool aborted = false;
            if ((FieldAt<uint8_t>(mgr, 0x0C) & 1) != 0) {
                aborted = true;
            } else if (CallVMethod<bool, 5>(mgr, ped, 2, nullptr)) {
                FieldAt<uint32_t>(mgr, 0x0C) |= 2u;
                aborted = true;
            }
            if (aborted) {
                FieldAt<float>(self, 0x54) = g_FltEBE374;
                void* mem = TaskPoolAlloc();
                return mem ? Core::Hook::CallMethod<void*>(0x009AE2F0, mem) : nullptr;
            }
        } else {
            FieldAt<float>(self, 0x54) = pedZ;
        }
    }

    if (FieldAt<uint8_t>(ped, 0x219) != 0) {
        void* nextSwim = Core::Hook::CallMethod<void*>(0x00A24920, self, ped);
        if (nextSwim != nullptr) {
            if (CallVMethod<int32_t, 3>(nextSwim) == 0x11D && FieldAt<uint8_t>(self, 0x69) != 0) {
                float* pedPos = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(FieldAt<void*>(ped, 0x20)) + 0x30);
                FieldAt<float>(self, 0x30) = pedPos[0];
                FieldAt<float>(self, 0x34) = pedPos[1];
                FieldAt<float>(self, 0x38) = pedPos[2];
                FieldAt<float>(self, 0x3C) = pedPos[3];
            }
            return nextSwim;
        }
        if (((FieldAt<uint32_t>(self, 0x0C) >> 1) & 1u) != 0) {
            return nullptr;
        }
    }

    void* waterData = Core::Hook::CallMethod<void*>(0x0089DD80, ped);
    FieldAt<void*>(self, 0x44) = waterData;

    if (FieldAt<uint8_t>(ped, 0x218) == 0 && FieldAt<uint8_t>(ped, 0x219) != 0) {
        return FieldAt<void*>(self, 0x08);
    }

    if (CallVMethod<int32_t, 3>(FieldAt<void*>(self, 0x08)) == 0x2DE) {
        return FieldAt<void*>(self, 0x08);
    }

    void* pedIntellBase = FieldAt<void*>(ped, 0x224);
    if (Core::Hook::CallMethod<bool>(0x00426910, reinterpret_cast<uint8_t*>(pedIntellBase) + 0x2E0, 0xFE, 0)) {
        return FieldAt<void*>(self, 0x08);
    }

    if (waterData != nullptr) {
        void* ownerPed = Core::Hook::CallMethod<void*>(0x00A66B40, reinterpret_cast<uint8_t*>(waterData) + 0x08);
        if (ownerPed != nullptr && ownerPed != ped) {
            void* targetEnt = nullptr;
            if ((FieldAt<uint8_t>(ownerPed, 0x26C) & 4) == 0 ||
                (targetEnt = FieldAt<void*>(ownerPed, 0xB40)) == nullptr) {
                void* unkAC0 = FieldAt<void*>(ownerPed, 0xAC0);
                if (unkAC0 != nullptr && (FieldAt<uint32_t>(unkAC0, 0x28) & 0x3C0u) == 0x80u) {
                    targetEnt = unkAC0;
                }
            }
            if (targetEnt != nullptr && FieldAt<int32_t>(targetEnt, 0x1354) == 2) {
                if (Core::Hook::CallMethod<bool>(0x00438870, FieldAt<void*>(self, 0x08), ped, 1, 0)) {
                    void* mem = TaskPoolAlloc();
                    return mem ? Core::Hook::CallMethod<void*>(0x00A2BCF0, mem, targetEnt, -6, 0x0B, 0, 0.0f) : nullptr;
                }
            }
        }
    }

    void* boatRes = Core::Hook::CallMethod<void*>(0x00A1EF50, self, ped);
    if (boatRes != nullptr) {
        void* ent18 = FieldAt<void*>(boatRes, 0x18);
        if (ent18 != nullptr && FieldAt<int32_t>(ent18, 0x1354) == 2) {
            if (Core::Hook::CallMethod<bool>(0x00438870, FieldAt<void*>(self, 0x08), ped, 1, 0)) {
                void* mem = TaskPoolAlloc();
                return mem ? Core::Hook::CallMethod<void*>(0x00A2BCF0, mem, ent18, FieldAt<int32_t>(boatRes, 0x24), 0x0B, 0, 0.0f) : nullptr;
            }
        }
    }

    return FieldAt<void*>(self, 0x08);
}

// 0x009AE370 | slot[21]
void __fastcall Hook_CTaskComplexInWater_Slot21(void* self, void* /*edx*/, float* outPos) {
    outPos[0] = FieldAt<float>(self, 0x20);
    outPos[1] = FieldAt<float>(self, 0x24);
    outPos[2] = FieldAt<float>(self, 0x28);
}

// 0x00A1EC80 | slot[22]
float __fastcall Hook_CTaskComplexInWater_Slot22(void* self, void* /*edx*/) {
    return FieldAt<float>(self, 0x50);
}

// ============================================================================
// 13. CTaskComplexInjuredOnGround (vt=0x00D9361C, ID=278)
// ============================================================================

// 0x00AC03B0 | slot[0]
void* __fastcall Hook_CTaskComplexInjuredOnGround_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00ABCD20, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x00ABE020 | slot[1]
void* __fastcall Hook_CTaskComplexInjuredOnGround_Clone(void* self, void* /*edx*/) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00ABC5F0, mem,
        FieldAt<int32_t>(self, 0x1C),
        FieldAt<int32_t>(self, 0x20));
}

// 0x00ABC630 | slot[3]
eTaskType __fastcall Hook_CTaskComplexInjuredOnGround_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(278);
}

// 0x00ABCD50 | slot[5]
bool __fastcall Hook_CTaskComplexInjuredOnGround_MakeAbortable(void* self, void* /*edx*/, void* ped, int priority, void* evt) {
    if (priority == 2) {
        Core::Hook::CallMethod<void>(0x00ABC640, self, g_FltEBE00C);
        Core::Hook::CallMethod<void>(0x008A07E0, ped, 1);
        void* subTask = FieldAt<void*>(self, 0x08);
        if (subTask != nullptr && (FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
            if (CallVMethod<bool, 5>(subTask, ped, 2, evt)) {
                FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
            }
        }
        return true;
    }

    if (evt != nullptr) {
        int32_t evtType = CallVMethod<int32_t, 1>(evt);
        if (evtType == 0x0A || evtType == 0x09 || evtType == 0x78 || evtType == 0x12) {
            void* subTask = FieldAt<void*>(self, 0x08);
            if (subTask != nullptr && !Core::Hook::CallMethod<bool>(0x00438870, subTask, ped, priority, evt)) {
                return false;
            }
            Core::Hook::CallMethod<void>(0x00ABC640, self, g_FltEBE008);
            return true;
        }
    }
    return false;
}

// 0x004A10F0 | slot[14]
void* __fastcall Hook_CTaskComplexInjuredOnGround_Slot14(void* self, void* /*edx*/) {
    return FieldAt<void*>(self, 0x14);
}

// 0x00ABE6E0 | slot[18]
void* __fastcall Hook_CTaskComplexInjuredOnGround_CreateNextSubTask(void* self, void* /*edx*/, void* ped) {
    void* subTask = FieldAt<void*>(self, 0x08);
    int32_t subType = CallVMethod<int32_t, 3>(subTask);

    if (subType == 0x127) {
        int32_t animId = FieldAt<int32_t>(subTask, 0x14);
        if (animId == -1) {
            return nullptr;
        }
        void* animObj = Core::Hook::CallMethod<void*>(0x009EFEB0, FieldAt<void*>(ped, 0x78), 0x2B, animId, g_FltD57060, -1);
        FieldAt<void*>(self, 0x14) = animObj;
        Core::Hook::CallMethod<void>(0x00A4C330, animObj, 2, reinterpret_cast<void*>(Core::Rebase(0x00ABC670)), self);
        void* mem = TaskPoolAlloc();
        return mem ? Core::Hook::CallMethod<void*>(0x0097F590, mem, 0, g_FltEBDED4, 0, 0, 0, 0x12) : nullptr;
    }

    if (subType == 0x839) {
        void* mem = TaskPoolAlloc();
        return mem ? Core::Hook::CallMethod<void*>(0x00C65250, mem, 5, -1) : nullptr;
    }

    if (subType == 0x845) {
        if (FieldAt<uint8_t>(subTask, 0x15) != 0 && FieldAt<int32_t>(subTask, 0x2C) == 0x2B) {
            int32_t id28 = FieldAt<int32_t>(subTask, 0x28);
            if (id28 != -1) {
                int32_t nextAnim = (id28 == 0xA9 || id28 == 0xAA) ? 0xAA : 0xA8;
                void* animObj = Core::Hook::CallMethod<void*>(0x009EFEB0, FieldAt<void*>(ped, 0x78), 0x2B, nextAnim, g_FltD57060, -1);
                FieldAt<void*>(self, 0x14) = animObj;
                Core::Hook::CallMethod<void>(0x00A4C330, animObj, 2, reinterpret_cast<void*>(Core::Rebase(0x00ABC670)), self);
                void* mem = TaskPoolAlloc();
                return mem ? Core::Hook::CallMethod<void*>(0x0097F590, mem, 0, g_FltEBDED4, 0, 0, 0, 0x12) : nullptr;
            }
        }
        void* mem = TaskPoolAlloc();
        return mem ? Core::Hook::CallMethod<void*>(0x00ABC690, mem) : nullptr;
    }

    return nullptr;
}

// 0x00AC03E0 | slot[19]
void* __fastcall Hook_CTaskComplexInjuredOnGround_CreateFirstSubTask(void* self, void* /*edx*/, void* ped) {
    uint8_t bitVal = 0;
    if ((FieldAt<uint32_t>(ped, 0x26C) & 0x10000000u) != 0) {
        float r = static_cast<float>(Core::GameCRT::Rand()) * g_FltEBE17C;
        if (g_FltDCE03C > r) {
            bitVal = 1;
        }
    }
    FieldAt<uint8_t>(self, 0x24) = (FieldAt<uint8_t>(self, 0x24) & 0xFEu) | (bitVal & 1u);

    Core::Hook::Call<void>(0x00937FD0, ped);
    Core::Hook::CallMethod<void>(0x009AA330, reinterpret_cast<uint8_t*>(ped) + 0x2B0, 0, 0, 1, 0);

    if (FieldAt<uint8_t>(ped, 0x211) != 0) {
        float curHealth = CallVMethod<float, 63>(ped);
        float setVal = (g_FltEBE010 > curHealth) ? CallVMethod<float, 63>(ped) : g_FltEBE010;
        CallVMethod<void, 61>(ped, setVal, 0);
    }

    FieldAt<float>(self, 0x28) = static_cast<float>(FieldAt<uint16_t>(ped, 0x2C)) * g_FltEBE17C * g_FltD50960;

    void* ped38 = FieldAt<void*>(ped, 0x38);
    if (ped38 != nullptr && ped38 == FieldAt<void*>(ped, 0x7C4)) {
        if ((FieldAt<uint8_t>(ped, 0xF4) & 0x60u) != 0) {
            float vec50_tmp[4] = {};
            float* pedPos = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(FieldAt<void*>(ped, 0x20)) + 0x30);
            float* outPos = Core::Hook::Call<float*>(0x00818100, vec50_tmp);
            float dx = pedPos[0] - outPos[0];
            float dy = pedPos[1] - outPos[1];
            float dz = pedPos[2] - outPos[2];
            if (g_FltD5D694 > (dx * dx + dy * dy + dz * dz)) {
                uint8_t var50[0x10] = {};
                uint8_t var40[0x40] = {};
                void* pA8 = Core::Hook::Call<void*>(0x0092F8D0, 0x2B, 0xA8, 0);
                void** slot1 = Core::Hook::CallMethod<void**>(0x00ABDDF0, var50, 0x10);
                *slot1 = pA8;
                void* pAA = Core::Hook::Call<void*>(0x0092F8D0, 0x2B, 0xAA, 0);
                void** slot2 = Core::Hook::CallMethod<void**>(0x00ABDDF0, var50, 0x10);
                *slot2 = pAA;

                int32_t var58 = -1;
                int32_t var5C = -1;
                float var60 = 0.0f;
                float var54 = 0.0f;
                void* taskResult = nullptr;

                if (FieldAt<uint16_t>(var50, 0x04) != 0) {
                    void* arg0 = Core::Hook::CallMethod<void*>(0x00447A20, ped);
                    if (Core::Hook::Call<bool>(0x00930290, arg0, var50, &var58, &var5C, &var60, &var54, var40) &&
                        g_FltD50398 > var60) {
                        void* mem = TaskPoolAlloc();
                        if (mem) {
                            taskResult = Core::Hook::CallMethod<void*>(0x00C59050, mem,
                                0x3E8, 0xFA0, var58, var5C, g_FltD54D94, g_FltD5829C, 1);
                        }
                    }
                }
                if (FieldAt<uint16_t>(var50, 0x06) != 0) {
                    Core::Hook::Call<void>(0x005B1C10, FieldAt<void*>(var50, 0x00));
                }
                if (taskResult != nullptr) {
                    return taskResult;
                }
            }
        }
        void* mem = TaskPoolAlloc();
        return mem ? Core::Hook::CallMethod<void*>(0x00C65250, mem, 5, -1) : nullptr;
    }

    int32_t animGroup = FieldAt<int32_t>(self, 0x1C);
    int32_t animId = FieldAt<int32_t>(self, 0x20);
    if (animGroup != -1 && animId != -1) {
        void* animObj = Core::Hook::CallMethod<void*>(0x009EFEB0, FieldAt<void*>(ped, 0x78), animGroup, animId, g_FltD57060, -1);
        FieldAt<void*>(self, 0x14) = animObj;
        Core::Hook::CallMethod<void>(0x00A4C330, animObj, 2, reinterpret_cast<void*>(Core::Rebase(0x00ABC670)), self);
        void* mem = TaskPoolAlloc();
        return mem ? Core::Hook::CallMethod<void*>(0x0097F590, mem, 0, g_FltEBDED4, 0, 0, 0, 0x12) : nullptr;
    }

    void* mem = TaskPoolAlloc();
    return mem ? Core::Hook::CallMethod<void*>(0x00ABC690, mem) : nullptr;
}

// 0x00ABE380 | slot[20]
void* __fastcall Hook_CTaskComplexInjuredOnGround_ControlSubTask(void* self, void* /*edx*/, void* ped) {
    FieldAt<uint32_t>(ped, 0x2A0) |= 0x8000u;
    FieldAt<uint32_t>(ped, 0xBF0) |= 0x0Cu;

    float cryTimer = FieldAt<float>(self, 0x28) - g_TimeStep;
    FieldAt<float>(self, 0x28) = cryTimer;
    if (0.0f >= cryTimer) {
        void* evt = Core::Hook::CallMethod<void*>(0x00439CB0, g_EventPool);
        if (evt != nullptr) {
            Core::Hook::CallMethod<void>(0x00916A80, evt);
            FieldAt<uint32_t>(evt, 0x00) = GetVtbl_CEventInjuredCryForHelp();
            FieldAt<void*>(evt, 0x18) = ped;
            Core::Hook::CallMethod<void>(0x009E6550, ped, reinterpret_cast<uint8_t*>(evt) + 0x18);
        }
        uint8_t evtWrap[0x40] = {};
        float vec60[3] = { 0.0f, 0.0f, 0.0f };
        Core::Hook::CallMethod<void>(0x0091B620, evtWrap, ped, evt, g_FltDCE040, -1, vec60);
        void* globalEvtGrp = Core::Hook::Call<void*>(0x00AA83F0);
        Core::Hook::CallMethod<void>(0x00AA80D0, globalEvtGrp, evtWrap, 0, 1);

        FieldAt<float>(self, 0x28) = static_cast<float>(Core::GameCRT::Rand()) * g_FltEBE17C * g_FltEBE6DC * g_FltD50960 + g_FltEBE404;
        Core::Hook::CallMethod<void>(0x00919E90, evtWrap);
    }

    if (FieldAt<uint8_t>(ped, 0x212) != 0) {
        CallVMethod<void, 62>(ped, g_TimeStep * g_FltEBE098);
    } else {
        void* pedIntell = FieldAt<void*>(ped, 0x224);
        void* attacker = CallVMethod<void*, 5>(pedIntell, ped);
        if (attacker != nullptr) {
            FieldAt<uint8_t>(self, 0x24) &= 0xFEu;
            if (CallVMethod<bool, 6>(pedIntell, attacker, ped)) {
                Core::Hook::CallMethod<void>(0x00A53E40, reinterpret_cast<void*>(Core::Rebase(0x01661CE0)), 0x0B, ped);
                uint8_t shockEvt[0x60] = {};
                Core::Hook::CallMethod<void>(0x009182F0, shockEvt, attacker, FieldAt<void*>(attacker, 0xB40), 0);
                Core::Hook::CallMethod<void>(0x00AA80D0, reinterpret_cast<uint8_t*>(pedIntell) + 0x84, shockEvt, 0, 1);
                Core::Hook::CallMethod<void>(0x00A5AA70, reinterpret_cast<uint8_t*>(attacker) + 0x580,
                    "VICTIM", 0, 0, 0, -1, 0, 0, 1.0f, 0, 0);
                Core::Hook::CallMethod<void>(0x00918340, shockEvt);
            }
        } else {
            void* ped38 = FieldAt<void*>(ped, 0x38);
            if (ped38 == nullptr || ped38 != FieldAt<void*>(ped, 0x7C4)) {
                CallVMethod<void, 62>(ped, g_TimeStep * g_FltDCD0EC);
            }
        }
    }

    if ((FieldAt<uint32_t>(ped, 0x26C) & 0x10000000u) == 0) {
        FieldAt<uint8_t>(self, 0x24) &= 0xFEu;
    }

    float targetHealth = ((FieldAt<uint8_t>(self, 0x24) & 1) != 0) ? g_FltEBDFAC : g_FltD93944;
    float curHealth = CallVMethod<float, 63>(ped);
    float newHealth = (targetHealth > curHealth) ? CallVMethod<float, 63>(ped) : targetHealth;
    CallVMethod<void, 61>(ped, newHealth, 0);

    void* nextSub = FieldAt<void*>(self, 0x08);
    if (CallVMethod<int32_t, 3>(nextSub) == 0x123) {
        bool cond210 = false;
        if (FieldAt<uint8_t>(ped, 0x210) != 0) {
            uint32_t s = FieldAt<uint32_t>(ped, 0xA84);
            if (s == 1 || s == 2) {
                cond210 = true;
            }
        }
        if (cond210 || FieldAt<void*>(ped, 0x224) == nullptr) {
            nextSub = nullptr;
        } else if (CallVMethod<float, 63>(ped) >= g_FltEBDFAC) {
            CallVMethod<void, 61>(ped, g_FltEBDFAC, 0);
            nextSub = nullptr;
            FieldAt<uint32_t>(ped, 0x26C) &= 0xEFFFFFFFu;
        }
    }

    void* curSub = FieldAt<void*>(self, 0x08);
    if (nextSub != curSub) {
        uint8_t evtNewTask[0x20] = {};
        Core::Hook::CallMethod<void>(0x00916490, evtNewTask);
        FieldAt<uint32_t>(evtNewTask, 0x00) = GetVtbl_CEventNewTask();
        FieldAt<uint8_t>(evtNewTask, 0x0C) = 0;
        FieldAt<void*>(evtNewTask, 0x10) = nextSub;
        FieldAt<uint32_t>(evtNewTask, 0x14) = 1;

        if ((FieldAt<uint8_t>(curSub, 0x0C) & 1) == 0 && CallVMethod<bool, 5>(curSub, ped, 1, evtNewTask)) {
            FieldAt<uint32_t>(curSub, 0x0C) |= 2u;
        }
        Core::Hook::CallMethod<void>(0x00ABC640, self, g_FltEBE008);
        FieldAt<uint32_t>(evtNewTask, 0x00) = GetVtbl_CEventNewTask();
        Core::Hook::CallMethod<void>(0x009164B0, evtNewTask);
    }

    return nextSub;
}

// ============================================================================
// 14. CTaskComplexInvestigateDeadPed (vt=0x00D92AF4, ID=600)
// ============================================================================

// 0x00AB8F60 | slot[0]
void* __fastcall Hook_CTaskComplexInvestigateDeadPed_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00AB7E50, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x00AB87E0 | slot[1]
void* __fastcall Hook_CTaskComplexInvestigateDeadPed_Clone(void* self, void* /*edx*/) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00AB7DF0, mem, FieldAt<void*>(self, 0x14), 0x2710);
}

// 0x00AB7E40 | slot[3]
eTaskType __fastcall Hook_CTaskComplexInvestigateDeadPed_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(600);
}

// 0x00AB8090 | slot[5]
bool __fastcall Hook_CTaskComplexInvestigateDeadPed_MakeAbortable(void* self, void* /*edx*/, void* ped, int priority, void* evt) {
    void* subTask = FieldAt<void*>(self, 0x08);
    if (subTask != nullptr && (FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
        if (!CallVMethod<bool, 5>(subTask, ped, priority, evt)) {
            return false;
        }
        FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
    }
    return true;
}

// 0x00AB88B0 | slot[18]
void* __fastcall Hook_CTaskComplexInvestigateDeadPed_CreateNextSubTask(void* self, void* /*edx*/, void* /*ped*/) {
    if (CallVMethod<int32_t, 3>(FieldAt<void*>(self, 0x08)) != 0xCB) {
        return nullptr;
    }
    float f8 = static_cast<float>(Core::GameCRT::Rand()) * g_FltEBE17C * g_FltEBDFB4 + g_FltD92AB0;
    float f4 = static_cast<float>(Core::GameCRT::Rand()) * g_FltEBE17C;

    void* moveTask = nullptr;
    void* moveMem = TaskPoolAlloc();
    if (moveMem) {
        void* deadPed = FieldAt<void*>(self, 0x14);
        void* pos = reinterpret_cast<uint8_t*>(FieldAt<void*>(deadPed, 0x20)) + 0x30;
        float param2 = f8 * g_FltDCB2A4 * g_FltEBDFF0 * g_FltDAFDD8 + (f4 - g_FltD92AB0);
        moveTask = Core::Hook::CallMethod<void*>(0x00A0B850, moveMem, pos, f8, param2);
    }

    void* ctrlMem = TaskPoolAlloc();
    if (!ctrlMem) {
        return nullptr;
    }
    void* animMem = TaskPoolAlloc();
    void* animTask = animMem ? Core::Hook::CallMethod<void*>(0x0097F590, animMem, 0, g_FltEBDED4, 0, 0, 0, 6) : nullptr;
    return Core::Hook::CallMethod<void*>(0x00A1D830, ctrlMem, moveTask, animTask, 0, 0.0f);
}

// 0x00AB8F90 | slot[19]
void* __fastcall Hook_CTaskComplexInvestigateDeadPed_CreateFirstSubTask(void* self, void* /*edx*/, void* ped) {
    return Core::Hook::CallMethod<void*>(0x00AB89E0, self, 0xCB, ped);
}

// 0x00AB8FB0 | slot[20]
void* __fastcall Hook_CTaskComplexInvestigateDeadPed_ControlSubTask(void* self, void* /*edx*/, void* ped) {
    bool expired = false;
    if (FieldAt<void*>(self, 0x14) == nullptr) {
        expired = true;
    } else if (FieldAt<uint8_t>(self, 0x28) != 0) {
        if (FieldAt<uint8_t>(self, 0x29) != 0) {
            FieldAt<uint32_t>(self, 0x20) = g_GameTimeMs;
            FieldAt<uint8_t>(self, 0x29) = 0;
        }
        int32_t endTime = static_cast<int32_t>(FieldAt<uint32_t>(self, 0x24) + FieldAt<uint32_t>(self, 0x20));
        if (endTime <= static_cast<int32_t>(g_GameTimeMs)) {
            expired = true;
        }
    }

    if (expired) {
        void* subTask = FieldAt<void*>(self, 0x08);
        if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
            if (!CallVMethod<bool, 5>(subTask, ped, 1, nullptr)) {
                goto check_say_shocked;
            }
            FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
        }
        return Core::Hook::CallMethod<void*>(0x00AB89E0, self, 0x516, ped);
    }

check_say_shocked:
    void* pedIntell = FieldAt<void*>(ped, 0x224);
    if (FieldAt<int32_t>(pedIntell, 0x264) >= g_UnkD81C68) {
        uint8_t evtBuf[0x10] = {};
        eTaskType t = CallVMethod<eTaskType, 3>(self);
        Core::Hook::CallMethod<void>(0x0091A1A0, evtBuf, t);
        Core::Hook::CallMethod<void>(0x00AA80D0, reinterpret_cast<uint8_t*>(pedIntell) + 0x84, evtBuf, 0, 1);
        void* subTask = FieldAt<void*>(self, 0x08);
        Core::Hook::CallMethod<void>(0x0091A1E0, evtBuf);
        return subTask;
    }

    void* subTask = FieldAt<void*>(self, 0x08);
    if (CallVMethod<int32_t, 3>(subTask) == 0xCB) {
        void* deadPed = FieldAt<void*>(self, 0x14);
        void* pos = reinterpret_cast<uint8_t*>(FieldAt<void*>(deadPed, 0x20)) + 0x30;
        Core::Hook::CallMethod<void>(0x0089D130, ped, pos);
        return FieldAt<void*>(self, 0x08);
    }

    void* moveSub = Core::Hook::CallMethod<void*>(0x00A1D940, subTask, ped);
    if (moveSub != nullptr && FieldAt<uint8_t>(self, 0x18) == 0) {
        if (Core::Hook::CallMethod<bool>(0x00A0B910, moveSub, ped)) {
            uint32_t dur = FieldAt<uint32_t>(self, 0x1C);
            FieldAt<uint8_t>(self, 0x18) = 1;
            uint32_t now = g_GameTimeMs;
            FieldAt<uint32_t>(self, 0x20) = now;
            FieldAt<uint32_t>(self, 0x24) = dur;
            FieldAt<uint8_t>(self, 0x28) = 1;
            Core::Hook::CallMethod<bool>(0x004483E0, ped, "SHOCKED", 0, 0, 0, -1, 0, 0, 1.0f, now);
        }
    }
    return FieldAt<void*>(self, 0x08);
}

// ============================================================================
// 15. CTaskComplexMedicPassenger (vt=0x00E9EE8C, ID=113)
//     Note: 0x0044A560, 0x00448800, 0x0044A740, 0x0044A6B0, 0x0044ABD0
//           skipped due to LTCG custom-register callees (sub_44A620, sub_44A5A0,
//           sub_448900, sub_448E40, sub_44B070, sub_449A50, sub_449940).
// ============================================================================

// 0x00448860 | slot[3]
eTaskType __fastcall Hook_CTaskComplexMedicPassenger_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(113);
}

// 0x0044A690 | slot[6]
float __fastcall Hook_CTaskComplexMedicPassenger_Slot6(void* self, void* /*edx*/, void* /*ped*/) {
    if (FieldAt<uint8_t>(self, 0x48) != 0) {
        return g_FltE862F0;
    }
    return g_FltEBDED4;
}

// ============================================================================
// 16. CTaskComplexMedicTreatInjuredPed (vt=0x00E9EE34, ID=100)
//     Note: 0x00449400, 0x00448760, 0x00449610, 0x00449560 skipped due to
//           LTCG custom-register callees (sub_4494F0, sub_449440, sub_4496D0,
//           sub_449C30, sub_44A5A0, sub_44B2A0).
// ============================================================================

// 0x004487A0 | slot[3]
eTaskType __fastcall Hook_CTaskComplexMedicTreatInjuredPed_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(100);
}

// 0x004496C0 | slot[20]
void* __fastcall Hook_CTaskComplexMedicTreatInjuredPed_ControlSubTask(void* self, void* /*edx*/, void* /*ped*/) {
    return FieldAt<void*>(self, 0x08);
}

// ============================================================================
// 17. CTaskComplexMobileChatScenario (vt=0x00D6F5BC, ID=363)
// ============================================================================

// 0x008FE9C0 | slot[0]
void* __fastcall Hook_CTaskComplexMobileChatScenario_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x008F78D0, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x008FBE70 | slot[1]
void* __fastcall Hook_CTaskComplexMobileChatScenario_Clone(void* self, void* /*edx*/) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x008FBE20, mem, FieldAt<uint32_t>(self, 0x14));
}

// 0x004D4EF0 | slot[3]
eTaskType __fastcall Hook_CTaskComplexMobileChatScenario_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(363);
}

// 0x008F7900 | slot[5]
bool __fastcall Hook_CTaskComplexMobileChatScenario_MakeAbortable(void* self, void* /*edx*/, void* ped, int priority, void* evt) {
    if (evt != nullptr && priority != 2) {
        int32_t evtType = CallVMethod<int32_t, 1>(evt);
        if (evtType == 0x84 && CallVMethod<int32_t, 1>(evt) < 0x0C) {
            return false;
        }
        if (CallVMethod<int32_t, 1>(evt) == 0x83) {
            return false;
        }
    }

    void* subTask = FieldAt<void*>(self, 0x08);
    if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
        if (!CallVMethod<bool, 5>(subTask, ped, priority, evt)) {
            return false;
        }
        FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
    }

    if (FieldAt<int32_t>(self, 0x14) == 0x5D) {
        Core::Hook::CallMethod<void>(0x009ABE50, reinterpret_cast<uint8_t*>(ped) + 0x2B0);
    } else {
        void* ped2DC = FieldAt<void*>(ped, 0x2DC);
        if (ped2DC != nullptr &&
            static_cast<int32_t>(FieldAt<int16_t>(ped2DC, 0x2E)) == CallVMethod<int32_t, 75>(ped)) {
            Core::Hook::CallMethod<void>(0x009ABE50, reinterpret_cast<uint8_t*>(ped) + 0x2B0);
        }
    }

    uint8_t* speech = reinterpret_cast<uint8_t*>(ped) + 0x580;
    if (Core::Hook::CallMethod<bool>(0x00A58510, speech)) {
        Core::Hook::CallMethod<void>(0x00A58D40, speech);
    }

    uint8_t* pedAudio = reinterpret_cast<uint8_t*>(ped) + 0x3D0;
    if (Core::Hook::CallMethod<bool>(0x00AACC60, pedAudio)) {
        Core::Hook::CallMethod<void>(0x00AAD580, pedAudio);
    }
    if (Core::Hook::CallMethod<bool>(0x00AACC50, pedAudio)) {
        Core::Hook::CallMethod<void>(0x00AAD430, pedAudio);
    }
    return true;
}

// 0x008F5D70 | slot[18]
void* __fastcall Hook_CTaskComplexMobileChatScenario_CreateNextSubTask(void* self, void* /*edx*/, void* ped) {
    if (FieldAt<int32_t>(self, 0x14) == 0x5D) {
        Core::Hook::CallMethod<void>(0x009ABE50, reinterpret_cast<uint8_t*>(ped) + 0x2B0);
    }
    return nullptr;
}

// 0x008FE9F0 | slot[19]
void* __fastcall Hook_CTaskComplexMobileChatScenario_CreateFirstSubTask(void* self, void* /*edx*/, void* ped) {
    void* arg2 = Core::Hook::CallMethod<void*>(0x008FBEA0, self, ped);
    int32_t scenarioId = FieldAt<int32_t>(self, 0x14);
    if (scenarioId == 0x2B) {
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x008F8790, mem, scenarioId, 0, 0, 0, 1, 1);
    }

    void* subTask = nullptr;
    if (scenarioId == 0x5E) {
        void* mem = TaskPoolAlloc();
        if (mem) {
            subTask = Core::Hook::CallMethod<void*>(0x00A1D6B0, mem, 0, 1, 0, g_FltD5829C);
        }
    } else {
        void* mem = TaskPoolAlloc();
        if (mem) {
            subTask = Core::Hook::CallMethod<void*>(0x00A0EAE0, mem,
                2, FieldAt<float>(ped, 0xAB0), 1, g_FltDCE034, 1, 0);
        }
    }

    void* ctrlMem = TaskPoolAlloc();
    if (!ctrlMem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00A1D830, ctrlMem, subTask, arg2, 0, 0.0f);
}

// 0x008FC2D0 | slot[20]
void* __fastcall Hook_CTaskComplexMobileChatScenario_ControlSubTask(void* self, void* /*edx*/, void* ped) {
    void* pedIntell = FieldAt<void*>(ped, 0x224);
    FieldAt<uint8_t>(pedIntell, 0x2DC) = 1;

    if (((FieldAt<uint32_t>(self, 0x0C) >> 1) & 1u) != 0) {
        if ((FieldAt<uint8_t>(self, 0x0C) & 1) == 0) {
            if (CallVMethod<bool, 5>(self, ped, 1, nullptr) ||
                ((FieldAt<uint8_t>(self, 0x0C) & 1) == 0 && CallVMethod<bool, 5>(self, ped, 2, nullptr))) {
                FieldAt<uint32_t>(self, 0x0C) |= 2u;
            }
        }
        return nullptr;
    }

    bool ready = false;
    if (FieldAt<uint8_t>(self, 0x31) != 0) {
        if (FieldAt<uint32_t>(self, 0x24) == 7u) {
            ready = !Core::Hook::CallMethod<bool>(0x00AACC60, reinterpret_cast<uint8_t*>(ped) + 0x3D0);
        } else {
            ready = !Core::Hook::CallMethod<bool>(0x00A58510, reinterpret_cast<uint8_t*>(ped) + 0x580);
        }
    } else {
        float timer = FieldAt<float>(self, 0x2C);
        if (timer > 0.0f) {
            timer -= g_TimeStep;
            FieldAt<float>(self, 0x2C) = timer;
            if (0.0f >= timer) {
                ready = true;
            }
        }
    }

    int32_t modelIdx = CallVMethod<int32_t, 75>(ped);
    if (!Core::Hook::Call<bool>(0x00832DD0, modelIdx, g_StreamingModuleId)) {
        int32_t reqIdx = CallVMethod<int32_t, 75>(ped);
        Core::Hook::Call<void>(0x00832C40, reqIdx, g_StreamingModuleId, 8);
        FieldAt<float>(self, 0x2C) = g_FltDAFA18;
        return FieldAt<void*>(self, 0x08);
    }

    if (ready) {
        void* nextMobile = Core::Hook::CallMethod<void*>(0x008FBEA0, self, ped);
        if (nextMobile != nullptr) {
            void* subTask = FieldAt<void*>(self, 0x08);
            if (CallVMethod<int32_t, 3>(subTask) == 0x11D) {
                Core::Hook::CallMethod<void>(0x00A1DA90, subTask, nextMobile);
                return FieldAt<void*>(self, 0x08);
            }
        }
        if (FieldAt<uint8_t>(self, 0x30) != 0) {
            int32_t sId = FieldAt<int32_t>(self, 0x14);
            if (sId == 0x5D) {
                Core::Hook::CallMethod<void>(0x009ABE50, reinterpret_cast<uint8_t*>(ped) + 0x2B0);
            }
            if (sId == 0x2B) {
                Core::Hook::CallMethod<void>(0x009ABE50, reinterpret_cast<uint8_t*>(ped) + 0x2B0);
            }
            if (Core::Hook::CallMethod<bool>(0x00438870, self, ped, 1, 0) ||
                Core::Hook::CallMethod<bool>(0x00438870, self, ped, 2, 0)) {
                return nullptr;
            }
        }
    }
    return FieldAt<void*>(self, 0x08);
}

// ============================================================================
// 18. CTaskComplexMobileMakeCall (vt=0x00D6F1BC, ID=366)
// ============================================================================

// 0x008FEAF0 | slot[0]
void* __fastcall Hook_CTaskComplexMobileMakeCall_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x008F5E70, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x008F8100 | slot[1]
void* __fastcall Hook_CTaskComplexMobileMakeCall_Clone(void* self, void* /*edx*/) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x008F5E00, mem,
        reinterpret_cast<uint8_t*>(self) + 0x20,
        FieldAt<int32_t>(self, 0x14),
        FieldAt<void*>(self, 0x40));
}

// 0x008F5E60 | slot[3]
eTaskType __fastcall Hook_CTaskComplexMobileMakeCall_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(366);
}

// 0x008F7C00 | slot[5]
bool __fastcall Hook_CTaskComplexMobileMakeCall_MakeAbortable(void* self, void* /*edx*/, void* ped, int priority, void* evt) {
    if (priority != 2 && evt != nullptr && CallVMethod<int32_t, 1>(evt) == 0x83) {
        return false;
    }
    void* subTask = FieldAt<void*>(self, 0x08);
    if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
        if (!CallVMethod<bool, 5>(subTask, ped, priority, evt)) {
            return false;
        }
        FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
    }
    uint8_t* speech = reinterpret_cast<uint8_t*>(ped) + 0x580;
    if (Core::Hook::CallMethod<bool>(0x00A58510, speech)) {
        Core::Hook::CallMethod<void>(0x00A58D40, speech);
    }
    uint8_t* pedAudio = reinterpret_cast<uint8_t*>(ped) + 0x3D0;
    if (Core::Hook::CallMethod<bool>(0x00AACC50, pedAudio)) {
        Core::Hook::CallMethod<void>(0x00AAD430, pedAudio);
    }
    return true;
}

// 0x008F5E80 | slot[18]
void* __fastcall Hook_CTaskComplexMobileMakeCall_CreateNextSubTask(void* self, void* /*edx*/, void* ped) {
    if (CallVMethod<int32_t, 3>(FieldAt<void*>(self, 0x08)) == 0x11D) {
        return CallVMethod<void*, 19>(self, ped);
    }
    return nullptr;
}

// 0x008FEB20 | slot[19]
void* __fastcall Hook_CTaskComplexMobileMakeCall_CreateFirstSubTask(void* self, void* /*edx*/, void* ped) {
    void* sub8FC6 = Core::Hook::CallMethod<void*>(0x008FC610, self, ped);
    if (!sub8FC6) {
        return nullptr;
    }

    int32_t mode = FieldAt<int32_t>(self, 0x14);
    void* moveTask = nullptr;
    if (mode == 0) {
        void* mem = TaskPoolAlloc();
        if (mem) {
            moveTask = Core::Hook::CallMethod<void*>(0x00A1D6B0, mem, 0, 1, 0, g_FltD5829C);
        }
    } else if (mode == 1) {
        float* pedPos = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(FieldAt<void*>(ped, 0x20)) + 0x30);
        void* targetEnt = FieldAt<void*>(self, 0x40);
        float* tgtPos = nullptr;
        bool needMove = true;

        if (targetEnt != nullptr) {
            tgtPos = reinterpret_cast<float*>(GetPedPosPtr(targetEnt));
            float dy = pedPos[1] - tgtPos[1];
            float dx = pedPos[0] - tgtPos[0];
            float r = g_FltF22BF4;
            if ((r * r * g_FltD50964) > (dy * dy + dx * dx)) {
                needMove = false;
            }
        } else {
            tgtPos = pedPos;
        }

        if (!needMove) {
            void* mem = TaskPoolAlloc();
            if (mem) {
                moveTask = Core::Hook::CallMethod<void*>(0x00A1D6B0, mem, 0, 1, 0, g_FltD5829C);
            }
        } else {
            float posCopy[4] = { tgtPos[0], tgtPos[1], tgtPos[2], tgtPos[3] };
            void* mem = TaskPoolAlloc();
            if (mem) {
                moveTask = Core::Hook::CallMethod<void*>(0x009F5C90, mem,
                    3, posCopy, g_FltD842DC, g_FltD842E0, 0.0f, -1, 1, 1, 0, 1);
                if (moveTask) {
                    FieldAt<float>(moveTask, 0x58) = g_FltF22BF4;
                }
            }
        }
    }

    void* ctrlMem = TaskPoolAlloc();
    if (!ctrlMem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00A1D830, ctrlMem, moveTask, sub8FC6, 0, 0.0f);
}

// 0x008FECD0 | slot[20]
void* __fastcall Hook_CTaskComplexMobileMakeCall_ControlSubTask(void* self, void* /*edx*/, void* ped) {
    if (((FieldAt<uint32_t>(self, 0x0C) >> 1) & 1u) != 0) {
        if ((FieldAt<uint8_t>(self, 0x0C) & 1) == 0) {
            if (CallVMethod<bool, 5>(self, ped, 1, nullptr) ||
                ((FieldAt<uint8_t>(self, 0x0C) & 1) == 0 && CallVMethod<bool, 5>(self, ped, 2, nullptr))) {
                FieldAt<uint32_t>(self, 0x0C) |= 2u;
            }
        }
        return nullptr;
    }

    bool trigger = false;
    float timer = FieldAt<float>(self, 0x44);
    if (FieldAt<uint8_t>(self, 0x49) != 0) {
        timer -= g_TimeStep;
        FieldAt<float>(self, 0x44) = timer;
        if (0.0f >= timer) {
            trigger = !Core::Hook::CallMethod<bool>(0x00A58510, reinterpret_cast<uint8_t*>(ped) + 0x580);
        }
    } else if (timer > 0.0f) {
        timer -= g_TimeStep;
        FieldAt<float>(self, 0x44) = timer;
        if (0.0f >= timer) {
            trigger = true;
        }
    }

    int32_t modelIdx = CallVMethod<int32_t, 75>(ped);
    if (!Core::Hook::Call<bool>(0x00832DD0, modelIdx, g_StreamingModuleId)) {
        int32_t reqIdx = CallVMethod<int32_t, 75>(ped);
        Core::Hook::Call<void>(0x00832C40, reqIdx, g_StreamingModuleId, 8);
        FieldAt<float>(self, 0x44) = g_FltDAFA18;
        trigger = false;
    }

    void* curSub = FieldAt<void*>(self, 0x08);
    void* seqTask = nullptr;
    if (CallVMethod<int32_t, 3>(curSub) == 0x11D) {
        seqTask = curSub;
        void* sub14 = FieldAt<void*>(seqTask, 0x14);
        if (sub14 != nullptr && CallVMethod<int32_t, 3>(sub14) == 0x11A) {
            void* targetEnt = FieldAt<void*>(self, 0x40);
            if (targetEnt != nullptr) {
                float* tgtPos = reinterpret_cast<float*>(GetPedPosPtr(targetEnt));
                float* pedPos = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(FieldAt<void*>(ped, 0x20)) + 0x30);
                float heading = Core::Hook::Call<float>(0x00A4E320, tgtPos[0], tgtPos[1], pedPos[0], pedPos[1]);
                Core::Hook::CallMethod<void>(0x0089D110, ped, heading);
            }
        }
    }

    if (trigger) {
        void* nextMobile = Core::Hook::CallMethod<void*>(0x008FC610, self, ped);
        if (nextMobile != nullptr && seqTask != nullptr) {
            Core::Hook::CallMethod<void>(0x00A1DA90, seqTask, nextMobile);
            return FieldAt<void*>(self, 0x08);
        }
        if (FieldAt<uint8_t>(self, 0x48) != 0) {
            if (Core::Hook::CallMethod<bool>(0x00438870, self, ped, 1, 0) ||
                Core::Hook::CallMethod<bool>(0x00438870, self, ped, 2, 0)) {
                return nullptr;
            }
        }
    }
    return FieldAt<void*>(self, 0x08);
}

// ============================================================================
// 19. CTaskComplexOnFire (vt=0x00D937D4, ID=250)
// ============================================================================

// 0x00AC1020 | slot[0]
void* __fastcall Hook_CTaskComplexOnFire_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00ABC900, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x00ABE140 | slot[1]
void* __fastcall Hook_CTaskComplexOnFire_Clone(void* self, void* /*edx*/) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00ABC8D0, mem, FieldAt<uint32_t>(self, 0x18));
}

// 0x004D2490 | slot[3]
eTaskType __fastcall Hook_CTaskComplexOnFire_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(250);
}

// 0x00ABDBE0 | slot[5]
bool __fastcall Hook_CTaskComplexOnFire_MakeAbortable(void* self, void* /*edx*/, void* ped, int priority, void* evt) {
    if (evt != nullptr && CallVMethod<int32_t, 1>(evt) == 0x3A && CallVMethod<int32_t, 1>(evt) != 0x78) {
        if (!CallVMethod<bool, 6>(evt)) {
            return false;
        }
    }
    void* subTask = FieldAt<void*>(self, 0x08);
    if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
        if (!CallVMethod<bool, 5>(subTask, ped, priority, evt)) {
            return false;
        }
        FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
    }
    return true;
}

// 0x00AC1050 | slot[18]
void* __fastcall Hook_CTaskComplexOnFire_CreateNextSubTask(void* self, void* /*edx*/, void* ped) {
    void* fireObj = nullptr;
    if (((FieldAt<uint32_t>(ped, 0x28) >> 0x15) & 1u) != 0) {
        fireObj = Core::Hook::CallMethod<void*>(0x00A29570, reinterpret_cast<void*>(Core::Rebase(0x0164B030)), ped);
    }

    int32_t subType = CallVMethod<int32_t, 3>(FieldAt<void*>(self, 0x08));

    auto handle838_83F_CF = [&]() -> void* {
        bool dieCond = false;
        if (FieldAt<uint8_t>(ped, 0x210) != 0) {
            uint32_t s = FieldAt<uint32_t>(ped, 0xA84);
            if (s == 1 || s == 2) {
                dieCond = true;
            }
        }
        if (dieCond || FieldAt<void*>(ped, 0x224) == nullptr ||
            (FieldAt<uint8_t>(ped, 0x211) == 0 && fireObj == nullptr)) {
            void* dieTask = Core::Hook::CallMethod<void*>(0x00ABFBF0, self, ped, 0xD9);
            void* ped38 = FieldAt<void*>(ped, 0x38);
            if (ped38 != nullptr && ped38 == FieldAt<void*>(ped, 0x7C4)) {
                FieldAt<void*>(dieTask, 0x30) = Core::Hook::CallMethod<void*>(0x00ABFBF0, self, ped, 0x838);
            }
            return dieTask;
        }

        if (fireObj == nullptr) {
            void* ped38 = FieldAt<void*>(ped, 0x38);
            if (ped38 != nullptr && ped38 == FieldAt<void*>(ped, 0x7C4)) {
                void* subTask = FieldAt<void*>(self, 0x08);
                if (CallVMethod<int32_t, 3>(subTask) == 0x83F &&
                    (FieldAt<uint32_t>(subTask, 0x1C) & 0x00FFFF00u) == 0x84500u) {
                    return Core::Hook::CallMethod<void*>(0x00ABFBF0, self, ped, 0x845);
                }
                return Core::Hook::CallMethod<void*>(0x00ABFBF0, self, ped, 0x838);
            }
            return Core::Hook::CallMethod<void*>(0x00ABFBF0, self, ped, 0xCD);
        }

        void* ped38 = FieldAt<void*>(ped, 0x38);
        if ((ped38 == nullptr || ped38 != FieldAt<void*>(ped, 0x7C4)) &&
            !Core::Hook::Call<bool>(0x00C5ED00, ped, 3, 0, 0.0f)) {
            return Core::Hook::CallMethod<void*>(0x00ABFBF0, self, ped, 0xCD);
        }

        if (!Core::Hook::CallMethod<bool>(0x00426A90, ped)) {
            Core::Hook::CallMethod<void>(0x0089F140, ped, 1, 1);
        }
        int32_t curSubType = CallVMethod<int32_t, 3>(FieldAt<void*>(self, 0x08));
        if (curSubType == 0x838) {
            return Core::Hook::CallMethod<void*>(0x00ABFBF0, self, ped, 0x83F);
        }
        return Core::Hook::CallMethod<void*>(0x00ABFBF0, self, ped, 0x838);
    };

    auto handleCD_845 = [&]() -> void* {
        if (fireObj == nullptr) {
            return nullptr;
        }
        void* ped38 = FieldAt<void*>(ped, 0x38);
        if (ped38 == nullptr || ped38 != FieldAt<void*>(ped, 0x7C4)) {
            if (!Core::Hook::Call<bool>(0x00C5ED00, ped, 3, 0, 0.0f)) {
                return Core::Hook::CallMethod<void*>(0x00ABFBF0, self, ped, 0x38F);
            }
        }
        ped38 = FieldAt<void*>(ped, 0x38);
        if (ped38 == nullptr || ped38 != FieldAt<void*>(ped, 0x7C4)) {
            Core::Hook::CallMethod<void>(0x0089F140, ped, 1, 1);
        }
        return Core::Hook::CallMethod<void*>(0x00ABFBF0, self, ped, 0x83F);
    };

    if (subType == 0xCD || subType == 0x845) {
        return handleCD_845();
    }
    if (subType == 0xCF || subType == 0x838 || subType == 0x83F) {
        return handle838_83F_CF();
    }
    if (subType == 0xD9) {
        return Core::Hook::CallMethod<void*>(0x00ABFBF0, self, ped, 0x516);
    }
    if (subType == 0x38F) {
        bool dieCond = false;
        if (FieldAt<uint8_t>(ped, 0x210) != 0) {
            uint32_t s = FieldAt<uint32_t>(ped, 0xA84);
            if (s == 1 || s == 2) {
                dieCond = true;
            }
        }
        if (dieCond || FieldAt<void*>(ped, 0x224) == nullptr ||
            (FieldAt<uint8_t>(ped, 0x211) == 0 && fireObj == nullptr)) {
            return Core::Hook::CallMethod<void*>(0x00ABFBF0, self, ped, 0xD9);
        }
        if (fireObj == nullptr) {
            return Core::Hook::CallMethod<void*>(0x00ABFBF0, self, ped, 0x516);
        }
        if (!Core::Hook::CallMethod<bool>(0x00426A90, ped) &&
            !Core::Hook::Call<bool>(0x00C5ED00, ped, 3, 0, 0.0f)) {
            return Core::Hook::CallMethod<void*>(0x00ABFBF0, self, ped, 0xCF);
        }
        if (!Core::Hook::CallMethod<bool>(0x00426A90, ped)) {
            Core::Hook::CallMethod<void>(0x0089F140, ped, 1, 1);
        }
        return Core::Hook::CallMethod<void*>(0x00ABFBF0, self, ped, 0x83F);
    }
    return nullptr;
}

// 0x00AC1350 | slot[19]
void* __fastcall Hook_CTaskComplexOnFire_CreateFirstSubTask(void* self, void* /*edx*/, void* ped) {
    FieldAt<uint32_t>(self, 0x14) = g_GameTimeMs;
    void* ped38 = FieldAt<void*>(ped, 0x38);
    if (ped38 == nullptr || ped38 != FieldAt<void*>(ped, 0x7C4)) {
        if (!Core::Hook::Call<bool>(0x00C5ED00, ped, 3, 0, 0.0f)) {
            return Core::Hook::CallMethod<void*>(0x00ABFBF0, self, ped, 0x38F);
        }
    }
    ped38 = FieldAt<void*>(ped, 0x38);
    if (ped38 == nullptr || ped38 != FieldAt<void*>(ped, 0x7C4)) {
        Core::Hook::CallMethod<void>(0x0089F140, ped, 1, 1);
    }
    return Core::Hook::CallMethod<void*>(0x00ABFBF0, self, ped, 0x83F);
}

// 0x00ABDC50 | slot[20]
void* __fastcall Hook_CTaskComplexOnFire_ControlSubTask(void* self, void* /*edx*/, void* ped) {
    if ((FieldAt<uint8_t>(ped, 0x118) & 1) != 0 ||
        (FieldAt<uint8_t>(ped, 0x219) != 0 && g_GameTimeMs > (FieldAt<uint32_t>(self, 0x14) + 0xBB8u))) {
        Core::Hook::CallMethod<void>(0x00A292B0, reinterpret_cast<void*>(Core::Rebase(0x0164B030)), ped);
    }

    bool res = Core::Hook::Call<bool>(0x00ABC910, ped, FieldAt<uint32_t>(self, 0x18));
    void* subTask = FieldAt<void*>(self, 0x08);
    if (CallVMethod<int32_t, 3>(subTask) == 0x38F) {
        if (((FieldAt<uint32_t>(ped, 0x28) >> 0x15) & 1u) == 0 || res) {
            if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
                if (!CallVMethod<bool, 5>(subTask, ped, 1, nullptr)) {
                    return FieldAt<void*>(self, 0x08);
                }
                FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
            }
            return CallVMethod<void*, 18>(self, ped);
        }
    }
    return FieldAt<void*>(self, 0x08);
}

// ============================================================================
// 20. CTaskComplexPickUpObject (vt=0x00DCB99C, ID=314)
// ============================================================================

// 0x00CB9AC0 | slot[0]
void* __fastcall Hook_CTaskComplexPickUpObject_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00CB8970, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x00CB9A30 | slot[1]
void* __fastcall Hook_CTaskComplexPickUpObject_Clone(void* self, void* /*edx*/) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00CB9180, mem,
        FieldAt<void*>(self, 0x14),
        FieldAt<uint32_t>(self, 0x18));
}

// 0x004F3E00 | slot[3]
eTaskType __fastcall Hook_CTaskComplexPickUpObject_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(314);
}

// 0x00CB93D0 | slot[18]
void* __fastcall Hook_CTaskComplexPickUpObject_CreateNextSubTask(void* self, void* /*edx*/, void* /*ped*/) {
    if (FieldAt<void*>(self, 0x14) == nullptr) {
        return nullptr;
    }
    int32_t subType = CallVMethod<int32_t, 3>(FieldAt<void*>(self, 0x08));
    if (subType == 0x11D) {
        if (Core::Hook::Call<bool>(0x00CB8800, reinterpret_cast<uint8_t*>(self) + 0x3C)) {
            void* mem = TaskPoolAlloc();
            if (!mem) {
                return nullptr;
            }
            return Core::Hook::CallMethod<void*>(0x00CB8830, mem,
                FieldAt<void*>(self, 0x14),
                FieldAt<uint32_t>(self, 0x18));
        }
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00448570, mem, 0, 0);
    }
    return nullptr;
}

// 0x00CB9210 | slot[19]
void* __fastcall Hook_CTaskComplexPickUpObject_CreateFirstSubTask(void* self, void* /*edx*/, void* ped) {
    void* obj = FieldAt<void*>(self, 0x14);
    if (obj == nullptr) {
        return nullptr;
    }
    if ((FieldAt<uint8_t>(obj, 0x1E2) & 0x0Fu) >= 2u && FieldAt<void*>(obj, 0x1BC) == ped) {
        return nullptr;
    }

    float objPos[4] = {};
    CallVMethod<void, 20>(obj, objPos);

    int32_t valB90 = FieldAt<int32_t>(ped, 0xB90);
    if (valB90 == 3 || valB90 == 4) {
        return SpawnSimpleDoNothing();
    }

    float* pedPos = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(FieldAt<void*>(ped, 0x20)) + 0x30);
    float dir[4] = { pedPos[0] - objPos[0], pedPos[1] - objPos[1], pedPos[2] - objPos[2], 0.0f };
    Core::Hook::CallMethod<void>(0x00454180, dir);

    float targetX = objPos[0] + dir[0] * g_FltEBE724;
    float targetY = objPos[1] + dir[1] * g_FltEBE724;
    float dx = pedPos[0] - targetX;
    float dy = pedPos[1] - targetY;
    if ((dx * dx + dy * dy) > g_FltD50964) {
        return Core::Hook::Call<void*>(0x00CB8F20, objPos);
    }

    if (Core::Hook::Call<bool>(0x00CB8800, reinterpret_cast<uint8_t*>(self) + 0x3C)) {
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00CB8830, mem,
            FieldAt<void*>(self, 0x14),
            FieldAt<uint32_t>(self, 0x18));
    }

    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00448570, mem, 0, 0);
}

// 0x00CB9460 | slot[20]
void* __fastcall Hook_CTaskComplexPickUpObject_ControlSubTask(void* self, void* /*edx*/, void* ped) {
    void* obj = FieldAt<void*>(self, 0x14);
    void* retTask = FieldAt<void*>(self, 0x08);

    if (!Core::Hook::Call<bool>(0x00CB8B70, obj, ped)) {
        void* subTask = FieldAt<void*>(self, 0x08);
        if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0 && CallVMethod<bool, 5>(subTask, ped, 2, nullptr)) {
            FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
        }
        return nullptr;
    }

    if (((FieldAt<uint32_t>(self, 0x0C) >> 1) & 1u) != 0) {
        return nullptr;
    }

    void* pedIntell = FieldAt<void*>(ped, 0x224);
    if (FieldAt<int32_t>(pedIntell, 0x264) >= g_UnkD81C68) {
        void* subTask = FieldAt<void*>(self, 0x08);
        if (CallVMethod<int32_t, 3>(subTask) == 0x11D) {
            void* sub14 = FieldAt<void*>(subTask, 0x14);
            if (sub14 != nullptr && CallVMethod<int32_t, 3>(sub14) == 0x384) {
                uint8_t evtBuf[0x10] = {};
                eTaskType t = CallVMethod<eTaskType, 3>(self);
                Core::Hook::CallMethod<void>(0x0091A1A0, evtBuf, t);
                Core::Hook::CallMethod<void>(0x00AA80D0, reinterpret_cast<uint8_t*>(pedIntell) + 0x84, evtBuf, 0, 1);
                void* outSub = FieldAt<void*>(self, 0x08);
                Core::Hook::CallMethod<void>(0x0091A1E0, evtBuf);
                return outSub;
            }
        }
    }

    Core::Hook::CallMethod<void>(0x008DA340, reinterpret_cast<uint8_t*>(self) + 0x30, FieldAt<uint32_t>(self, 0x18));
    Core::Hook::Call<void>(0x00CB8740, ped, FieldAt<void*>(self, 0x14), reinterpret_cast<uint8_t*>(self) + 0x3C);

    int32_t subType = CallVMethod<int32_t, 3>(FieldAt<void*>(self, 0x08));
    if (subType == 0x119) {
        if (Core::Hook::Call<bool>(0x00CB8BC0, ped, FieldAt<void*>(self, 0x14))) {
            retTask = nullptr;
        }
        if (!Core::Hook::CallMethod<bool>(0x0089D190, ped) &&
            Core::Hook::Call<bool>(0x00CB8800, reinterpret_cast<uint8_t*>(self) + 0x3C)) {
            retTask = CallVMethod<void*, 19>(self, ped);
        }
    } else if (subType == 0x11D) {
        float objPos[4] = {};
        CallVMethod<void, 20>(FieldAt<void*>(self, 0x14), objPos);
        float* pedPos = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(FieldAt<void*>(ped, 0x20)) + 0x30);
        float desiredAngle = Core::Hook::Call<float>(0x00A4E320, objPos[0], objPos[1], pedPos[0], pedPos[1]);

        float curHeading = 0.0f;
        void* pedMat = FieldAt<void*>(ped, 0x20);
        if (pedMat != nullptr) {
            float negFwdX = g_FltEBDED0 - FieldAt<float>(pedMat, 0x10);
            float fwdY = FieldAt<float>(pedMat, 0x14);
            curHeading = static_cast<float>(std::atan2(static_cast<double>(negFwdX), static_cast<double>(fwdY)));
        } else {
            curHeading = FieldAt<float>(ped, 0x1C);
        }

        float newHeading = Core::Hook::Call<float>(0x00A4E520, curHeading, desiredAngle, g_TimeStep * g_FltDCD0EC);
        Core::Hook::CallMethod<void>(0x0089D0F0, ped, newHeading);
        Core::Hook::CallMethod<void>(0x0089D110, ped, newHeading);
        CallVMethod<void, 3>(ped, newHeading);

        if (Core::Hook::Call<bool>(0x00CB8BC0, ped, FieldAt<void*>(self, 0x14))) {
            retTask = nullptr;
        }
        if (retTask != FieldAt<void*>(self, 0x08)) {
            goto switch_subtask;
        }

        float dxT = objPos[0] - FieldAt<float>(self, 0x20);
        float dyT = objPos[1] - FieldAt<float>(self, 0x24);
        float dzT = objPos[2] - FieldAt<float>(self, 0x28);
        if ((dxT * dxT + dyT * dyT + dzT * dzT) > g_FltDAFA18) {
            FieldAt<float>(self, 0x20) = objPos[0];
            FieldAt<float>(self, 0x24) = objPos[1];
            FieldAt<float>(self, 0x28) = objPos[2];
            FieldAt<float>(self, 0x2C) = objPos[3];
            Core::Hook::CallMethod<void>(0x00A1DAC0, FieldAt<void*>(self, 0x08), ped, reinterpret_cast<uint8_t*>(self) + 0x20, 0);
        }

        float* curPedPos = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(FieldAt<void*>(ped, 0x20)) + 0x30);
        float dxP = curPedPos[0] - objPos[0];
        float dyP = curPedPos[1] - objPos[1];
        float distSqP = dxP * dxP + dyP * dyP;
        if (g_FltD50964 > distSqP) {
            if (Core::Hook::Call<bool>(0x00CB8800, reinterpret_cast<uint8_t*>(self) + 0x3C)) {
                void* mem = TaskPoolAlloc();
                retTask = mem ? Core::Hook::CallMethod<void*>(0x00CB8830, mem,
                    FieldAt<void*>(self, 0x14), FieldAt<uint32_t>(self, 0x18)) : nullptr;
            } else {
                void* mem = TaskPoolAlloc();
                retTask = mem ? Core::Hook::CallMethod<void*>(0x00448570, mem, 0, 0) : nullptr;
            }
        } else if (distSqP > g_FltEBE3BC) {
            retTask = nullptr;
        }
    } else if (subType == 0x138) {
        void* curObj = FieldAt<void*>(self, 0x14);
        void* obj6C = FieldAt<void*>(curObj, 0x6C);
        if (obj6C != nullptr && FieldAt<uint8_t>(obj6C, 0x0E) != 0) {
            Core::Hook::CallMethod<bool>(0x00438870, FieldAt<void*>(self, 0x08), ped, 2, 0);
            return nullptr;
        }
    }

switch_subtask:
    if (retTask != FieldAt<void*>(self, 0x08)) {
        uint8_t evtNewTask[0x20] = {};
        Core::Hook::CallMethod<void>(0x00916490, evtNewTask);
        FieldAt<uint32_t>(evtNewTask, 0x00) = GetVtbl_CEventNewTask();
        FieldAt<uint8_t>(evtNewTask, 0x0C) = 0;
        FieldAt<void*>(evtNewTask, 0x10) = retTask;
        FieldAt<uint32_t>(evtNewTask, 0x14) = 0x4A;
        Core::Hook::CallMethod<bool>(0x00438870, FieldAt<void*>(self, 0x08), ped, 1, evtNewTask);
        FieldAt<uint32_t>(evtNewTask, 0x00) = GetVtbl_CEventNewTask();
        Core::Hook::CallMethod<void>(0x009164B0, evtNewTask);
    }
    return retTask;
}

// ============================================================================
// 21. CTaskComplexPlayerIdles (vt=0x00D80A44, ID=8)
// ============================================================================

// 0x009B53F0 | slot[0]
void* __fastcall Hook_CTaskComplexPlayerIdles_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x009AE2E0, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x009B1420 | slot[1]
void* __fastcall Hook_CTaskComplexPlayerIdles_Clone(void* /*self*/, void* /*edx*/) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x009AE2C0, mem);
}

// 0x00826400 | slot[3]
eTaskType __fastcall Hook_CTaskComplexPlayerIdles_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(8);
}

// 0x009AF5F0 | slot[5]
bool __fastcall Hook_CTaskComplexPlayerIdles_MakeAbortable(void* self, void* /*edx*/, void* ped, int priority, void* evt) {
    void* subTask = FieldAt<void*>(self, 0x08);
    if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
        if (!CallVMethod<bool, 5>(subTask, ped, priority, evt)) {
            return false;
        }
        FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
    }

    void* ped2DC = FieldAt<void*>(ped, 0x2DC);
    if (ped2DC != nullptr &&
        static_cast<int32_t>(FieldAt<int16_t>(ped2DC, 0x2E)) == CallVMethod<int32_t, 75>(ped)) {
        bool skipClear = false;
        if (evt != nullptr && CallVMethod<int32_t, 1>(evt) == 0x20) {
            void* evtTask = FieldAt<void*>(evt, 0x10);
            if (evtTask != nullptr) {
                int32_t evtTaskType = CallVMethod<int32_t, 3>(evtTask);
                if (evtTaskType == 0x3C5 || evtTaskType == 0x640) {
                    skipClear = true;
                }
            }
        }
        if (!skipClear) {
            Core::Hook::CallMethod<void>(0x009ABE50, reinterpret_cast<uint8_t*>(ped) + 0x2B0);
        }
    }
    return true;
}

// 0x009B1FD0 | slot[18] & slot[19] (shared, installed once)
void* __fastcall Hook_CTaskComplexPlayerIdles_CreateSubTask(void* /*self*/, void* /*edx*/, void* /*ped*/) {
    void* ctrlMem = TaskPoolAlloc();
    if (!ctrlMem) {
        return nullptr;
    }
    void* animMem = TaskPoolAlloc();
    void* animTask = animMem ? Core::Hook::CallMethod<void*>(0x0097F590, animMem, 0, g_FltEBDED4, 0, 0, 0, 0) : nullptr;
    void* idleMem = TaskPoolAlloc();
    void* idleTask = idleMem ? Core::Hook::CallMethod<void*>(0x009AE430, idleMem) : nullptr;
    return Core::Hook::CallMethod<void*>(0x00A1D830, ctrlMem, idleTask, animTask, 0, 0.0f);
}

// 0x009B2050 | slot[20]
void* __fastcall Hook_CTaskComplexPlayerIdles_ControlSubTask(void* self, void* /*edx*/, void* ped) {
    if (Core::Hook::Call<bool>(0x00462F90)) {
        return FieldAt<void*>(self, 0x08);
    }

    bool var9 = false;
    void* subTask = FieldAt<void*>(self, 0x08);
    if (CallVMethod<int32_t, 3>(subTask) == 0x11D) {
        void* subSub = FieldAt<void*>(subTask, 0x08);
        if (subSub != nullptr) {
            bool b172 = (g_Unk1724286 != 0 && g_Unk18A8262 == 0);
            int32_t subSubType = CallVMethod<int32_t, 3>(subSub);
            if (subSubType == 0x123 && b172) {
                void* pedA90 = FieldAt<void*>(ped, 0xA90);
                float f4 = FieldAt<float>(pedA90, 0x04);
                float f8 = FieldAt<float>(pedA90, 0x08);
                if (Core::Hook::CallMethod<bool>(0x0089C780, ped) && (f4 * f4 + f8 * f8) >= g_FltDC9290) {
                    goto cleanup_anim;
                }
                if (Core::Hook::CallMethod<bool>(0x00438870, FieldAt<void*>(self, 0x08), ped, 1, 0)) {
                    if (g_Unk10F8044 == 1) {
                        uint8_t* ped2B0 = reinterpret_cast<uint8_t*>(ped) + 0x2B0;
                        int32_t slotIdx = FieldAt<int32_t>(ped, 0x2C8) + 5;
                        int32_t id1 = FieldAt<int32_t>(ped2B0, slotIdx * 12);
                        void* wData = Core::Hook::Call<void*>(0x00924E80, id1);
                        if (wData != nullptr) {
                            int32_t slotIdx2 = FieldAt<int32_t>(ped2B0, 0x18) + 5;
                            int32_t id2 = FieldAt<int32_t>(ped2B0, slotIdx2 * 12);
                            void* wData2 = Core::Hook::Call<void*>(0x00924E80, id2);
                            if (Core::Hook::CallMethod<bool>(0x0089BCA0, wData2)) {
                                Core::Hook::CallMethod<void>(0x009ABF00, ped2B0, ped, 0, 0);
                            }
                        }
                    }
                    void* ctrlMem = TaskPoolAlloc();
                    if (!ctrlMem) {
                        return nullptr;
                    }
                    void* turnMem = TaskPoolAlloc();
                    void* turnTask = nullptr;
                    if (turnMem) {
                        void* headingArg = Core::Hook::Call<void*>(0x00A1EBD0, ped, 0x0E);
                        turnTask = Core::Hook::CallMethod<void*>(0x00A62360, turnMem,
                            headingArg, 0x0E, g_FltDCB2A0, 0, 1.0f, 0.0f);
                    }
                    void* idleMem = TaskPoolAlloc();
                    void* idleTask = idleMem ? Core::Hook::CallMethod<void*>(0x009AE430, idleMem) : nullptr;
                    return Core::Hook::CallMethod<void*>(0x00A1D830, ctrlMem, idleTask, turnTask, 2, 0.0f);
                }
                goto cleanup_anim;
            }

            if (CallVMethod<int32_t, 3>(subSub) == 0x190) {
                CallVMethod<void, 52>(ped);
                FieldAt<float>(ped, 0xBE0) = g_FltF36DB0;
                FieldAt<float>(ped, 0xBE4) = g_FltF36DB4;
                FieldAt<float>(ped, 0xBE8) = g_FltF36DB8;
                FieldAt<float>(ped, 0xBEC) = g_FltF36DBC;

                void* targetTask = FieldAt<void*>(FieldAt<void*>(FieldAt<void*>(self, 0x08), 0x08), 0x14);
                bool canPlayIdle = b172;
                if (!b172) {
                    if (targetTask == nullptr) {
                        goto cleanup_anim;
                    }
                    uint32_t tFlags = FieldAt<uint32_t>(targetTask, 0x04);
                    if (((tFlags >> 6) & 1u) != 0) {
                        FieldAt<uint32_t>(targetTask, 0x04) = tFlags & 0xFFFFFFBFu;
                    }
                    void* animObj = (FieldAt<uint16_t>(targetTask, 0x44) == 1) ? FieldAt<void*>(targetTask, 0x40) : nullptr;
                    if (Core::Hook::CallMethod<int32_t>(0x0058ABB0, animObj, 0x80, 0) != 0) {
                        float outVal = 0.0f;
                        if (Core::Hook::CallMethod<bool>(0x00A4C8F0, targetTask, 2, &outVal, 0.0f, 1.0f)) {
                            if (outVal > FieldAt<float>(targetTask, 0x4C)) {
                                Core::Hook::CallMethod<void>(0x00A4D6E0, targetTask, outVal);
                            }
                        }
                    }
                    if (g_FltF2F07C <= FieldAt<float>(targetTask, 0x4C)) {
                        goto cleanup_anim;
                    }
                    canPlayIdle = true;
                } else {
                    if (targetTask == nullptr) {
                        goto cleanup_anim;
                    }
                    var9 = true;
                    canPlayIdle = (FieldAt<float>(targetTask, 0x4C) > g_FltF2F078);
                }

                void* ped2DC = FieldAt<void*>(ped, 0x2DC);
                if (ped2DC != nullptr &&
                    static_cast<int32_t>(FieldAt<int16_t>(ped2DC, 0x2E)) == CallVMethod<int32_t, 75>(ped)) {
                    return FieldAt<void*>(self, 0x08);
                }
                if (var9) {
                    int32_t mIdx = CallVMethod<int32_t, 75>(ped);
                    if (!Core::Hook::Call<bool>(0x00832DD0, mIdx, g_StreamingModuleId)) {
                        int32_t reqIdx = CallVMethod<int32_t, 75>(ped);
                        Core::Hook::Call<void>(0x00832C40, reqIdx, g_StreamingModuleId, 8);
                        return FieldAt<void*>(self, 0x08);
                    }
                }
                if (canPlayIdle) {
                    uint8_t* ped2B0 = reinterpret_cast<uint8_t*>(ped) + 0x2B0;
                    Core::Hook::CallMethod<void>(0x009AB8C0, ped2B0, 0x2E, 1);
                    int32_t mIdx = CallVMethod<int32_t, 75>(ped);
                    if (Core::Hook::CallMethod<bool>(0x009AC110, ped2B0, ped, mIdx, 0)) {
                        void* new2DC = FieldAt<void*>(ped, 0x2DC);
                        if (new2DC) {
                            FieldAt<uint32_t>(new2DC, 0x210) |= 0x4000000u;
                        }
                    }
                }
                return FieldAt<void*>(self, 0x08);
            }
        }
    }

cleanup_anim:
    void* ped2DC = FieldAt<void*>(ped, 0x2DC);
    if (ped2DC != nullptr &&
        static_cast<int32_t>(FieldAt<int16_t>(ped2DC, 0x2E)) == CallVMethod<int32_t, 75>(ped)) {
        Core::Hook::CallMethod<void>(0x009ABE50, reinterpret_cast<uint8_t*>(ped) + 0x2B0);
    }
    return FieldAt<void*>(self, 0x08);
}

// ============================================================================
// 22. CTaskComplexPlayerOnFoot (vt=0x00D8098C, ID=4)
// ============================================================================

// 0x009B3A60 | slot[0]
void* __fastcall Hook_CTaskComplexPlayerOnFoot_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x009ADA40, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x009B14E0 | slot[1]
void* __fastcall Hook_CTaskComplexPlayerOnFoot_Clone(void* self, void* /*edx*/) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    void* clone = Core::Hook::CallMethod<void*>(0x009AD950, mem);
    if (clone != nullptr) {
        FieldAt<uint8_t>(clone, 0x50) = FieldAt<uint8_t>(self, 0x50);
    }
    return clone;
}

// 0x004C7A20 | slot[3]
eTaskType __fastcall Hook_CTaskComplexPlayerOnFoot_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(4);
}

// 0x009AE820 | slot[5]
bool __fastcall Hook_CTaskComplexPlayerOnFoot_MakeAbortable(void* self, void* /*edx*/, void* ped, int priority, void* evt) {
    if (evt != nullptr) {
        int32_t evtType = CallVMethod<int32_t, 1>(evt);
        if (evtType == 0x42 && (FieldAt<uint32_t>(ped, 0x270) & 0x20000u) != 0) {
            return false;
        }
        if (FieldAt<void*>(self, 0x74) == nullptr && priority != 2 &&
            CallVMethod<int32_t, 1>(evt) == 9) {
            void* pedIntell = FieldAt<void*>(ped, 0x224);
            void* obj = CallVMethod<void*, 8>(pedIntell);
            void* t8 = FieldAt<void*>(obj, 0x08);
            if (t8 != nullptr && CallVMethod<int32_t, 3>(t8) == 0x1AF) {
                obj = CallVMethod<void*, 8>(FieldAt<void*>(ped, 0x224));
                if (FieldAt<void*>(obj, 0x0C) == nullptr) {
                    obj = CallVMethod<void*, 8>(FieldAt<void*>(ped, 0x224));
                    FieldAt<void*>(self, 0x74) = CallVMethod<void*, 1>(FieldAt<void*>(obj, 0x08));
                    FieldAt<uint32_t>(evt, 0x04) += 1;
                    return false;
                }
            }
        }
    }

    void* subTask = FieldAt<void*>(self, 0x08);
    if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
        if (!CallVMethod<bool, 5>(subTask, ped, priority, evt)) {
            return false;
        }
        FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
    }

    if (FieldAt<void*>(ped, 0x3A8) != nullptr) {
        Core::Hook::CallMethod<void>(0x009BEE70, ped);
    }
    void* unk228 = FieldAt<void*>(ped, 0x228);
    if (unk228 != nullptr) {
        FieldAt<uint32_t>(reinterpret_cast<uint8_t*>(unk228) + 0x60, 0x3D0) &= 0xFFFFFFF7u;
    }

    uint8_t* arr78 = reinterpret_cast<uint8_t*>(Core::Rebase(0x01618078));
    int32_t* arr40 = &Core::StaticRef<int32_t>(0x01618040);
    uint8_t* arr50 = &Core::StaticRef<uint8_t>(0x01618050);
    for (int i = 0; i < 4; ++i) {
        Core::Hook::CallMethod<void>(0x008DA420, arr78 + i * 0x10);
        arr40[i] = -1;
        arr50[i] = 0;
    }

    Core::Hook::CallMethod<void>(0x008DA420, reinterpret_cast<uint8_t*>(self) + 0x18);
    FieldAt<int32_t>(self, 0x28) = -1;
    FieldAt<uint8_t>(self, 0x2C) = 0;
    FieldAt<float>(self, 0x38) = 0.0f;
    FieldAt<float>(self, 0x34) = 0.0f;
    FieldAt<float>(self, 0x30) = 0.0f;
    FieldAt<uint8_t>(self, 0x40) = 0;
    FieldAt<float>(self, 0x44) = 0.0f;
    FieldAt<float>(self, 0x4C) = 0.0f;

    void** pRef48 = reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(self) + 0x48);
    if (*pRef48 != nullptr) {
        Core::Hook::CallMethod<void>(0x009E6580, *pRef48, pRef48);
        *pRef48 = nullptr;
    }

    void* task74 = FieldAt<void*>(self, 0x74);
    if (task74 != nullptr) {
        CallVMethod<void, 0>(task74, 1);
        FieldAt<void*>(self, 0x74) = nullptr;
    }

    void** pRef80 = reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(self) + 0x80);
    if (*pRef80 != nullptr) {
        Core::Hook::CallMethod<void>(0x009E6580, *pRef80, pRef80);
    }
    *pRef80 = nullptr;
    FieldAt<float>(self, 0xA0) = g_FltD805DC;
    return true;
}

// 0x009B59B0 | slot[18]
void* __fastcall Hook_CTaskComplexPlayerOnFoot_CreateNextSubTask(void* self, void* /*edx*/, void* ped) {
    int32_t subType = CallVMethod<int32_t, 3>(FieldAt<void*>(self, 0x08));

    auto returnNextTask8 = [self, ped]() -> void* {
        void* res = Core::Hook::CallMethod<void*>(0x009B1510, self, ped, 8);
        g_Unk1618058 = g_GameTimeMs;
        return res;
    };
    auto returnNullWithTime = []() -> void* {
        g_Unk1618058 = g_GameTimeMs;
        return nullptr;
    };

    if (subType == 6) {
        void* pedIntell = FieldAt<void*>(ped, 0x224);
        void* task = Core::Hook::CallMethod<void*>(0x009E5720, reinterpret_cast<uint8_t*>(pedIntell) + 0x44, 1);
        if (task != nullptr && CallVMethod<int32_t, 3>(task) == 2) {
            FieldAt<uint8_t>(task, 0x20) = 0;
            FieldAt<uint8_t>(task, 0x21) = 1;
        }
        return returnNextTask8();
    }

    if (subType == 7 || subType == 0x73 || subType == 0x11F ||
        (subType > 0x138 && subType <= 0x13C) ||
        subType == 0x1AF || subType == 0x1B1) {
        return returnNextTask8();
    }

    if (subType == 0x11D) {
        void* subTask = FieldAt<void*>(self, 0x08);
        void* sub18 = FieldAt<void*>(subTask, 0x18);
        int32_t sub18Type = (sub18 == nullptr) ? 0xC8 : CallVMethod<int32_t, 3>(sub18);
        if (sub18Type == 0xD3 || sub18Type == 0x13F || sub18Type == 0x1AF || sub18Type == 0x1B1) {
            return returnNextTask8();
        }
        if (sub18Type == 0x146) {
            void* res = Core::Hook::CallMethod<void*>(0x009B4180, self, ped);
            if (res != nullptr) {
                g_Unk1618058 = g_GameTimeMs;
                return res;
            }
            return returnNextTask8();
        }
        return returnNullWithTime();
    }

    if (subType == 0x207) {
        FieldAt<float>(self, 0x7C) = g_FltD50398;
        return returnNextTask8();
    }

    if (subType == 0x2DE) {
        if (FieldAt<void*>(ped, 0xB40) == nullptr || (FieldAt<uint8_t>(ped, 0x26C) & 4) == 0) {
            return returnNextTask8();
        }
        return returnNullWithTime();
    }

    if (subType == 0x416) {
        FieldAt<uint8_t>(self, 0x14) = 1;
        void* res = Core::Hook::CallMethod<void*>(0x009B1800, self, ped, 0, 1, 0);
        if (res != nullptr) {
            g_Unk1618058 = g_GameTimeMs;
            return res;
        }
        void* playerInfo = Core::Hook::CallMethod<void*>(0x009BE5D0, ped);
        if (FieldAt<uint8_t>(self, 0x50) != 0) {
            g_Unk1618058 = g_GameTimeMs;
            return nullptr;
        }
        if (playerInfo != nullptr &&
            Core::Hook::CallMethod<bool>(0x00426780, reinterpret_cast<uint8_t*>(playerInfo) + 0x26B8)) {
            void* resD3 = Core::Hook::CallMethod<void*>(0x009B1510, self, ped, 0xD3);
            g_Unk1618058 = g_GameTimeMs;
            return resD3;
        }
        return returnNextTask8();
    }

    return returnNullWithTime();
}

// 0x009B3A90 | slot[19]
void* __fastcall Hook_CTaskComplexPlayerOnFoot_CreateFirstSubTask(void* self, void* /*edx*/, void* ped) {
    uint8_t b50 = FieldAt<uint8_t>(self, 0x50);
    if (b50 != 0) {
        void* mem = TaskPoolAlloc();
        if (!mem) {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x009AE490, mem, static_cast<uint32_t>(b50));
    }

    uint32_t flags270 = FieldAt<uint32_t>(ped, 0x270);
    if ((flags270 & 1u) != 0) {
        FieldAt<uint32_t>(ped, 0x270) = flags270 & 0xFFFFFFFEu;
        void* t = Core::Hook::CallMethod<void*>(0x009B1800, self, ped, 0, 0, 1);
        if (t != nullptr) {
            return t;
        }
    }
    return Core::Hook::CallMethod<void*>(0x009B1510, self, ped, 8);
}

// 0x009B5CB0 | slot[20]
void* __fastcall Hook_CTaskComplexPlayerOnFoot_ControlSubTask(void* self, void* /*edx*/, void* ped) {
    if (((FieldAt<uint32_t>(self, 0x0C) >> 1) & 1u) == 0) {
        FieldAt<uint32_t>(ped, 0x270) &= 0x7FFDFFFFu;
    }

    float timer7C = FieldAt<float>(self, 0x7C);
    if (timer7C > 0.0f) {
        FieldAt<float>(self, 0x7C) = timer7C - g_TimeStep;
    }

    void* nextTask = nullptr;
    void* task74 = FieldAt<void*>(self, 0x74);
    if (task74 != nullptr) {
        void* subTask = FieldAt<void*>(self, 0x08);
        bool aborted = false;
        if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) != 0) {
            aborted = true;
        } else if (CallVMethod<bool, 5>(subTask, ped, 1, nullptr)) {
            FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
            aborted = true;
        } else if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) != 0) {
            aborted = true;
        } else if (CallVMethod<bool, 5>(subTask, ped, 2, nullptr)) {
            FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
            aborted = true;
        }
        if (aborted) {
            void* ret = FieldAt<void*>(self, 0x74);
            FieldAt<void*>(self, 0x74) = nullptr;
            return ret;
        }
        CallVMethod<void, 0>(task74, 1);
        FieldAt<void*>(self, 0x74) = nullptr;
    }

    void* playerInfo = Core::Hook::CallMethod<void*>(0x009BE5D0, ped);
    Core::Hook::Call<void>(0x009B3B30, ped, FieldAt<float>(self, 0x78), self);
    Core::Hook::CallMethod<void>(0x009AEF70, self, playerInfo);

    bool keepTimer78 = (FieldAt<void*>(ped, 0x3A8) != nullptr);
    if (!keepTimer78) {
        void* unk228 = FieldAt<void*>(ped, 0x228);
        if (unk228 != nullptr && (FieldAt<uint8_t>(reinterpret_cast<uint8_t*>(unk228) + 0x60, 0x3D0) & 8) != 0) {
            keepTimer78 = true;
        }
    }
    FieldAt<float>(self, 0x78) = keepTimer78 ? (FieldAt<float>(self, 0x78) + g_TimeStep) : 0.0f;

    int32_t subType = CallVMethod<int32_t, 3>(FieldAt<void*>(self, 0x08));
    if (subType == 6) {
        void* aimObj = Core::Hook::CallMethod<void*>(0x009A9CF0, reinterpret_cast<uint8_t*>(ped) + 0x2B0);
        bool var785 = false;
        if (aimObj != nullptr) {
            void* wData = Core::Hook::Call<void*>(0x00924E80, FieldAt<int32_t>(aimObj, 0x18));
            if (wData != nullptr && FieldAt<int32_t>(wData, 0x04) == 6) {
                var785 = true;
            }
        }
        if (playerInfo != nullptr) {
            bool bC18Zero = (g_Unk10C7C18 == 0);
            if (g_Unk1618064 != 0 && (!bC18Zero || FieldAt<uint8_t>(playerInfo, 0x328C) != 0)) {
                Core::Hook::Call<void>(0x009ADB50, nullptr);
            } else if (Core::Hook::CallMethod<bool>(0x00426780, reinterpret_cast<uint8_t*>(playerInfo) + 0x2C08) && bC18Zero) {
                Core::Hook::Call<void>(0x009ADB50, ped);
            }
        }

        void* candidate = nullptr;
        if (!var785) {
            candidate = Core::Hook::CallMethod<void*>(0x009B1800, self, ped, 0, 0, 0);
        }
        if (candidate == nullptr) {
            void* pInfo2 = Core::Hook::CallMethod<void*>(0x009BE5D0, ped);
            candidate = Core::Hook::CallMethod<void*>(0x009B4A00, self, ped, pInfo2);
        }
        if (candidate != nullptr) {
            if (Core::Hook::CallMethod<bool>(0x00438870, FieldAt<void*>(self, 0x08), ped, 1, 0)) {
                Core::Hook::CallMethod<void*>(0x009A9CF0, reinterpret_cast<uint8_t*>(ped) + 0x2B0);
                nextTask = candidate;
            } else {
                CallVMethod<void, 0>(candidate, 1);
            }
        }
    } else if (subType == 8) {
        nextTask = Core::Hook::CallMethod<void*>(0x009B4180, self, ped);
        if (nextTask == nullptr) {
            if (Core::Hook::CallMethod<bool>(0x008A5700, ped) &&
                (FieldAt<uint32_t>(ped, 0x264) & 0x20000u) == 0 &&
                !Core::Hook::CallMethod<bool>(0x00426AD0, ped)) {
                void* unk228 = FieldAt<void*>(ped, 0x228);
                if (((FieldAt<uint32_t>(unk228, 0x4BC) >> 5) & 1u) == 0) {
                    float t70 = FieldAt<float>(self, 0x70) + g_TimeStep;
                    FieldAt<float>(self, 0x70) = t70;
                    if (t70 > g_FltDCB2A0) {
                        nextTask = Core::Hook::CallMethod<void*>(0x009B1510, self, ped, 0x146);
                    }
                }
            }
            if (g_Unk1724286 != 0 && g_Unk18A8262 == 0) {
                void* pedA90 = FieldAt<void*>(ped, 0xA90);
                float f4 = FieldAt<float>(pedA90, 0x04);
                float f8 = FieldAt<float>(pedA90, 0x08);
                void* animObj = Core::Hook::CallMethod<void*>(0x009EBF50, FieldAt<void*>(ped, 0x78), 0x0E);
                if (animObj != nullptr) {
                    if (Core::Hook::CallMethod<bool>(0x0089C780, ped) && (f4 * f4 + f8 * f8) > g_FltDC9290) {
                        float v58 = FieldAt<float>(animObj, 0x58);
                        if (v58 == g_FltD50398) {
                            Core::Hook::CallMethod<void>(0x00A4DBC0, animObj, g_FltEBE0FC);
                        } else if (g_FltD50964 >= v58) {
                            Core::Hook::CallMethod<void>(0x00A4DBC0, animObj, 0.0f);
                            Core::Hook::CallMethod<void>(0x00A4C470, animObj, 0.0f);
                        }
                    } else {
                        Core::Hook::CallMethod<void>(0x00A4DBC0, animObj, 1.0f);
                    }
                }
            }
        }
    } else if (subType == 0x11D) {
        void* subTask = FieldAt<void*>(self, 0x08);
        void* sub18 = FieldAt<void*>(subTask, 0x18);
        if (sub18 != nullptr && CallVMethod<int32_t, 3>(sub18) == 0x13F) {
            nextTask = Core::Hook::CallMethod<void*>(0x009B4180, self, ped);
        }
    } else if (subType == 0x416) {
        void* sub8 = FieldAt<void*>(FieldAt<void*>(self, 0x08), 0x08);
        if (sub8 != nullptr && CallVMethod<int32_t, 3>(sub8) == 0x41E) {
            void* objD78 = FieldAt<void*>(ped, 0xD78);
            if (objD78 != nullptr) {
                float vecBuf[4] = {};
                float* v = Core::Hook::CallMethod<float*>(0x00C68950, objD78, vecBuf, 0);
                FieldAt<float>(self, 0x60) = v[0];
                FieldAt<float>(self, 0x64) = v[1];
                FieldAt<float>(self, 0x68) = v[2];
                FieldAt<float>(self, 0x6C) = v[3];
            }
        }
        void* unk228 = FieldAt<void*>(ped, 0x228);
        if ((FieldAt<uint8_t>(unk228, 0x554) & 1) == 0) {
            if (Core::Hook::CallMethod<bool>(0x00438870, FieldAt<void*>(self, 0x08), ped, 1, 0)) {
                return nullptr;
            }
        }
        uint8_t bCC = FieldAt<uint8_t>(playerInfo, 0x26CC);
        uint8_t bCE = FieldAt<uint8_t>(playerInfo, 0x26CE);
        uint8_t bCF = FieldAt<uint8_t>(playerInfo, 0x26CF);
        bool bEnter = ((static_cast<uint8_t>(bCE ^ bCC) > 0x7Fu) && (static_cast<uint8_t>(bCF ^ bCC) <= 0x7Fu));
        void* vehToEnter = nullptr;
        if (bEnter || Core::Hook::CallMethod<bool>(0x00426780, reinterpret_cast<uint8_t*>(playerInfo) + 0x2808)) {
            void* pedPos = reinterpret_cast<uint8_t*>(FieldAt<void*>(ped, 0x20)) + 0x10;
            vehToEnter = Core::Hook::Call<void*>(0x0087A840, ped, pedPos, 0);
        }
        void* cand = Core::Hook::CallMethod<void*>(0x009B1ED0, self, static_cast<uint32_t>(bEnter ? 1 : 0), vehToEnter, ped);
        if (cand != nullptr) {
            if (Core::Hook::CallMethod<bool>(0x00438870, FieldAt<void*>(self, 0x08), ped, 1, 0)) {
                return FieldAt<void*>(self, 0x08);
            }
            CallVMethod<void, 0>(cand, 1);
        }
    }

    FieldAt<uint8_t>(self, 0x14) = 0;
    if (nextTask != nullptr) {
        return nextTask;
    }

    if (!Core::Hook::Call<bool>(0x00462F90)) {
        if (g_Unk1618060 > 0.0f) {
            g_Unk1618060 -= g_TimeStep;
        } else {
            int32_t idx = g_Unk161805C + 1;
            g_Unk1618060 = g_FltD50398;
            if (idx >= 4) {
                idx = 0;
            }
            g_Unk161805C = idx;

            uint32_t mask = 0;
            switch (idx) {
            case 0: mask = 0x08; break;
            case 1: mask = 0x10; break;
            case 2: mask = 0x20; break;
            case 3: mask = 0x40; break;
            default: break;
            }

            uint32_t* arr30 = &Core::StaticRef<uint32_t>(0x01618030);
            int32_t* arr40 = &Core::StaticRef<int32_t>(0x01618040);
            uint8_t* arr50 = &Core::StaticRef<uint8_t>(0x01618050);

            if (arr40[idx] == -1) {
                arr40[idx] = Core::Hook::Call<int32_t>(0x00981E90, ped, &arr30[idx], mask, 0x0E);
                idx = g_Unk161805C;
            }
            int32_t handle = arr40[idx];
            if (handle != -1 && arr50[idx] != 0) {
                void* obj = Core::Hook::Call<void*>(0x0097F420, handle);
                uint8_t buf708[0x708] = {};
                Core::Hook::CallMethod<void>(0x0097DF30, buf708);
                uint32_t tmpOut = 0;
                if (!Core::Hook::CallMethod<bool>(0x00981450, obj, ped, &tmpOut, 0, mask, buf708)) {
                    int32_t curIdx = g_Unk161805C;
                    uint8_t* arr78 = reinterpret_cast<uint8_t*>(Core::Rebase(0x01618078));
                    Core::Hook::CallMethod<void>(0x008DA420, arr78 + curIdx * 0x10);
                    arr40[curIdx] = -1;
                    arr50[curIdx] = 0;
                }
            }
        }

        uint8_t* arr78 = reinterpret_cast<uint8_t*>(Core::Rebase(0x01618078));
        uint32_t* arr30 = &Core::StaticRef<uint32_t>(0x01618030);
        int32_t* arr40 = &Core::StaticRef<int32_t>(0x01618040);
        uint8_t* arr50 = &Core::StaticRef<uint8_t>(0x01618050);
        for (int i = 0; i < 4; ++i) {
            if (arr40[i] != -1 && arr50[i] == 0) {
                if (Core::Hook::CallMethod<bool>(0x008DA460, arr78 + i * 0x10, arr40[i], arr30[i])) {
                    arr50[i] = 1;
                }
            }
        }
    }

    uint8_t searchBuf[0x40] = {};
    void* pedPosPtr = reinterpret_cast<uint8_t*>(FieldAt<void*>(ped, 0x20)) + 0x30;
    Core::Hook::CallMethod<void>(0x009E9090, searchBuf, 0x40, 0, pedPosPtr, g_FltF2F2A0);
    void* bestEntity = nullptr;
    float bestDistSq = 0.0f;
    for (void* ent = Core::Hook::CallMethod<void*>(0x009E9340, searchBuf);
         ent != nullptr;
         ent = Core::Hook::CallMethod<void*>(0x009E9340, searchBuf)) {
        int16_t mIdx = FieldAt<int16_t>(ent, 0x2E);
        void* mInfo = (&Core::StaticRef<void*>(0x015F73B0))[mIdx];
        if (FieldAt<int32_t>(mInfo, 0xC8) != -1) {
            float* ePos = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(FieldAt<void*>(ent, 0x20)) + 0x30);
            float* pPos = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(FieldAt<void*>(ped, 0x20)) + 0x30);
            float dx = ePos[0] - pPos[0];
            float dy = ePos[1] - pPos[1];
            float dz = ePos[2] - pPos[2];
            float dSq = dx * dx + dy * dy + dz * dz;
            if (bestEntity == nullptr || bestDistSq > dSq) {
                bestEntity = ent;
                bestDistSq = dSq;
            }
        }
    }

    if (bestEntity != nullptr) {
        int16_t mIdx = FieldAt<int16_t>(bestEntity, 0x2E);
        void* mInfo = (&Core::StaticRef<void*>(0x015F73B0))[mIdx];
        int32_t valC8 = FieldAt<int32_t>(mInfo, 0xC8);
        int32_t cur28 = FieldAt<int32_t>(self, 0x28);
        if (valC8 != cur28) {
            if (cur28 != -1) {
                Core::Hook::CallMethod<void>(0x008DA420, reinterpret_cast<uint8_t*>(self) + 0x18);
                FieldAt<int32_t>(self, 0x28) = -1;
                FieldAt<uint8_t>(self, 0x2C) = 0;
            }
            FieldAt<int32_t>(self, 0x28) = valC8;
            FieldAt<uint8_t>(self, 0x2C) = Core::Hook::CallMethod<uint8_t>(0x008DA460,
                reinterpret_cast<uint8_t*>(self) + 0x18, valC8, 0x0A);
        } else if (cur28 != -1 && FieldAt<uint8_t>(self, 0x2C) == 0) {
            FieldAt<uint8_t>(self, 0x2C) = Core::Hook::CallMethod<uint8_t>(0x008DA460,
                reinterpret_cast<uint8_t*>(self) + 0x18, cur28, 0x0A);
        }
    } else if (FieldAt<int32_t>(self, 0x28) != -1) {
        Core::Hook::CallMethod<void>(0x008DA420, reinterpret_cast<uint8_t*>(self) + 0x18);
        FieldAt<int32_t>(self, 0x28) = -1;
        FieldAt<uint8_t>(self, 0x2C) = 0;
    }

    if (g_UnkF2F066 != 0) {
        void* pInfo = Core::Hook::CallMethod<void*>(0x009BE5D0, ped);
        void** pRef48 = reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(self) + 0x48);
        void* ped3A8 = FieldAt<void*>(ped, 0x3A8);
        if (*pRef48 != ped3A8) {
            if (*pRef48 != nullptr) {
                Core::Hook::CallMethod<void>(0x009E6580, *pRef48, pRef48);
            }
            *pRef48 = ped3A8;
            if (ped3A8 != nullptr) {
                Core::Hook::CallMethod<void>(0x009E6550, ped3A8, pRef48);
            }
            FieldAt<uint8_t>(self, 0x40) = 0;
            FieldAt<float>(self, 0x44) = 0.0f;
            FieldAt<float>(self, 0x4C) = 0.0f;
        }

        float scaleX = g_FltDCE03C;
        float scaleY = g_FltD50398;
        float scaleZ = g_FltDCB2A4;
        if (g_Unk16180E8 != 1 && g_Unk16180EC < static_cast<int32_t>(g_GameTimeMs)) {
            scaleX = static_cast<float>(Core::GameCRT::Rand()) * g_FltEBE17C * g_FltD805DC + g_FltD80758;
            scaleY = static_cast<float>(Core::GameCRT::Rand()) * g_FltEBE17C * g_FltD50960 + g_FltD80758;
            scaleZ = static_cast<float>(Core::GameCRT::Rand()) * g_FltEBE17C * g_FltEBE36C + g_FltD5829C;
        }

        void* ref48Ent = *pRef48;
        if (ref48Ent != nullptr &&
            (FieldAt<uint32_t>(ref48Ent, 0x28) & 0x3C0u) == 0xC0u &&
            ((FieldAt<uint32_t>(ref48Ent, 0x270) >> 4) & 1u) != 0) {
            if (g_Unk16180E8 != 1 && g_Unk16180EC < static_cast<int32_t>(g_GameTimeMs)) {
                scaleX = Core::Hook::Call<float>(0x00438960, g_FltD80758, g_FltD50960);
                scaleY = Core::Hook::Call<float>(0x00438960, g_FltD80758, g_FltD8075C);
                scaleZ = Core::Hook::Call<float>(0x00438960, g_FltD5829C, g_FltD5A154);
            } else {
                scaleX = g_FltD805FC;
                scaleY = g_FltDCE03C;
                scaleZ = g_FltDCE03C;
            }
        }

        int32_t rawX = Core::Hook::Call<int32_t>(0x00834730, Core::Hook::CallMethod<int32_t>(0x00839090, pInfo));
        float normA = static_cast<float>(rawX) * g_FltD503CC * scaleZ * g_FltD50964;
        float aimX = g_Flt11DC4B0 * normA;
        float aimY = g_Flt11DC4B4 * normA;

        int32_t rawZ = Core::Hook::Call<int32_t>(0x008347A0, Core::Hook::CallMethod<int32_t>(0x008390D0, pInfo));
        float aimZ = static_cast<float>(rawZ) * g_FltD503CC * g_FltF2F29C;
        aimZ *= (aimZ > 0.0f) ? scaleX : scaleY;

        if (Core::Hook::CallMethod<bool>(0x009AB690, reinterpret_cast<uint8_t*>(ped) + 0x2B0, 1)) {
            if (*pRef48 != nullptr) {
                Core::Hook::CallMethod<void>(0x009E6580, *pRef48, pRef48);
            }
            *pRef48 = nullptr;
            FieldAt<uint8_t>(self, 0x40) = 0;
            FieldAt<float>(self, 0x4C) = 0.0f;
            FieldAt<float>(self, 0x44) = 0.0f;
        } else if (FieldAt<uint8_t>(self, 0x40) == 0) {
            if (*pRef48 != nullptr) {
                FieldAt<float>(self, 0x30) = aimX;
                FieldAt<float>(self, 0x34) = aimY;
                FieldAt<float>(self, 0x38) = aimZ;
                float lenSq = aimX * aimX + aimY * aimY + aimZ * aimZ;
                if (lenSq > (g_FltF2F068 * g_FltF2F068)) {
                    FieldAt<float>(self, 0x44) += g_TimeStep;
                } else {
                    FieldAt<float>(self, 0x44) = 0.0f;
                }
                if (FieldAt<float>(self, 0x44) > g_FltF2F06C) {
                    FieldAt<uint8_t>(self, 0x40) = 1;
                }
                FieldAt<float>(self, 0x38) = 0.0f;
                FieldAt<float>(self, 0x34) = 0.0f;
                FieldAt<float>(self, 0x30) = 0.0f;
            }
        } else {
            float k = g_FltF2F298;
            FieldAt<float>(self, 0x30) = (aimX - FieldAt<float>(self, 0x30)) * k + FieldAt<float>(self, 0x30);
            FieldAt<float>(self, 0x34) = (aimY - FieldAt<float>(self, 0x34)) * k + FieldAt<float>(self, 0x34);
            FieldAt<float>(self, 0x38) = (aimZ - FieldAt<float>(self, 0x38)) * k + FieldAt<float>(self, 0x38);
            FieldAt<float>(self, 0x44) += g_TimeStep;
        }
    }

    void* bestTarget = nullptr;
    if (CallVMethod<int32_t, 3>(FieldAt<void*>(self, 0x08)) == 8 && 0.0f >= FieldAt<float>(self, 0x88)) {
        uint8_t* pedIntell = FieldAt<uint8_t*>(ped, 0x224);
        uint8_t* mat = FieldAt<uint8_t*>(ped, 0x20);
        for (int i = 0; i < 4; ++i) {
            uint8_t* block = pedIntell + 0x168 + i * 0x10;
            for (int j = 0; j < 4; ++j) {
                void* cand = FieldAt<void*>(block, j * 4);
                if (cand == nullptr || FieldAt<uint8_t>(cand, 0xA70) != 1) {
                    continue;
                }
                float* candPos = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(FieldAt<void*>(cand, 0x20)) + 0x30);
                float dx = candPos[0] - FieldAt<float>(mat, 0x30);
                float dy = candPos[1] - FieldAt<float>(mat, 0x34);
                float dz = candPos[2] - FieldAt<float>(mat, 0x38);
                float dot = FieldAt<float>(mat, 0x10) * dx +
                            FieldAt<float>(mat, 0x14) * dy +
                            FieldAt<float>(mat, 0x18) * dz;
                if (dot <= 0.0f) {
                    continue;
                }
                float distSq = dx * dx + dy * dy + dz * dz;
                if (distSq >= g_FltDCB7C0) {
                    continue;
                }
                if (bestTarget != nullptr) {
                    float* bestPos = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(FieldAt<void*>(bestTarget, 0x20)) + 0x30);
                    float bdx = bestPos[0] - FieldAt<float>(mat, 0x30);
                    float bdy = bestPos[1] - FieldAt<float>(mat, 0x34);
                    float bdz = bestPos[2] - FieldAt<float>(mat, 0x38);
                    float bDistSq = bdx * bdx + bdy * bdy + bdz * bdz;
                    if (bDistSq <= distSq) {
                        continue;
                    }
                }
                bestTarget = cand;
            }
        }
    }

    if (FieldAt<float>(self, 0x88) > 0.0f) {
        FieldAt<float>(self, 0x88) -= g_TimeStep;
    }

    void** pRef80 = reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(self) + 0x80);
    void* cur80 = *pRef80;
    if (bestTarget != cur80) {
        if (cur80 != nullptr) {
            Core::Hook::CallMethod<void>(0x009E6580, cur80, pRef80);
        }
        *pRef80 = bestTarget;
        if (bestTarget != nullptr) {
            Core::Hook::CallMethod<void>(0x009E6550, bestTarget, pRef80);
        }
        FieldAt<float>(self, 0x84) = 0.0f;
    } else if (cur80 != nullptr) {
        float t84 = FieldAt<float>(self, 0x84) + g_TimeStep;
        FieldAt<float>(self, 0x84) = t84;
        if (t84 > g_FltD805CC) {
            void* tgtIntell = FieldAt<void*>(cur80, 0x224);
            void* firstTask = nullptr;
            for (int k = 0; k < 5; ++k) {
                void* t = FieldAt<void*>(tgtIntell, 0x44 + k * 4);
                if (t != nullptr) {
                    firstTask = t;
                    break;
                }
            }
            if (firstTask == FieldAt<void*>(tgtIntell, 0x54)) {
                if (!Core::Hook::CallMethod<bool>(0x009C4EF0, tgtIntell, ped)) {
                    void* gInfo = (g_UnkF1CC68 != -1) ? (&Core::StaticRef<void*>(0x011A7008))[g_UnkF1CC68] : nullptr;
                    void* tgt224 = FieldAt<void*>(*pRef80, 0x224);
                    int32_t valAB = Core::Hook::CallMethod<int32_t>(0x009A6AB0, reinterpret_cast<uint8_t*>(tgt224) + 0x2E0, 0);
                    uint8_t blFlag = 0;
                    if (valAB != -1) {
                        void* sData = Core::Hook::Call<void*>(0x008F4570, valAB);
                        blFlag = static_cast<uint8_t>((FieldAt<uint32_t>(sData, 0x50) >> 7) & 1u);
                    }
                    void* target = *pRef80;
                    void* mdlInfo = FieldAt<void*>(target, 0x21C);
                    if (FieldAt<int32_t>(mdlInfo, 0x12C) == 2) {
                        uint32_t h = Core::Hook::Call<uint32_t>(0x005B1C30, "INTIMIDATE_RESP", 0);
                        Core::Hook::CallMethod<bool>(0x004483E0, target, "INTIMIDATE", 0, 0, 0, -1, ped, h, 1.0f, 0);
                        Core::Hook::CallMethod<void>(0x00959CC0, reinterpret_cast<uint8_t*>(*pRef80) + 0xBC0,
                            "Player_intimidate", 0, ped, 0x3E8, 0x4B5, 0, 0, 0x1F4, 0x1F4, 3);
                    } else if (Core::Hook::CallMethod<bool>(0x0089DE90, target) && gInfo != nullptr && FieldAt<uint8_t>(gInfo, 0x551) != 0) {
                        uint8_t dislikeEvt[0x20] = {};
                        Core::Hook::CallMethod<void>(0x009AD870, dislikeEvt, ped);
                        void* tIntell = FieldAt<void*>(*pRef80, 0x224);
                        Core::Hook::CallMethod<void>(0x00AA80D0, reinterpret_cast<uint8_t*>(tIntell) + 0x84, dislikeEvt, 0, 1);
                        FieldAt<uint32_t>(dislikeEvt, 0x00) = GetVtbl_CEventAcquaintancePedDislike();
                        Core::Hook::CallMethod<void>(0x00918690, dislikeEvt);
                    } else {
                        int16_t mIdx = FieldAt<int16_t>(ped, 0x2E);
                        void* mPtr = (&Core::StaticRef<void*>(0x015F73B0))[mIdx];
                        if (valAB != -1 && FieldAt<uint8_t>(mPtr, 0xEE) >= 3u) {
                            if (blFlag != 0) {
                                const char* speech = Core::Hook::CallMethod<bool>(0x00A584D0, reinterpret_cast<uint8_t*>(ped) + 0x580, "GENERIC_FUCK_OFF")
                                    ? "GENERIC_FUCK_OFF" : "GENERIC_DEJECTED";
                                void* mem = TaskPoolAlloc();
                                void* sayTask = mem ? Core::Hook::CallMethod<void*>(0x00A1F940, mem,
                                    speech, g_FltD8076C, 1.0f, ped, g_FltDCB2A4) : nullptr;
                                uint8_t evt8C9[0x20] = {};
                                Core::Hook::CallMethod<void>(0x00918C90, evt8C9, 2, sayTask, 0);
                                void* tIntell = FieldAt<void*>(*pRef80, 0x224);
                                Core::Hook::CallMethod<void>(0x00AA80D0, reinterpret_cast<uint8_t*>(tIntell) + 0x84, evt8C9, 0, 1);
                                Core::Hook::CallMethod<void>(0x00918CC0, evt8C9);
                            } else {
                                Core::Hook::CallMethod<void>(0x00959CC0, reinterpret_cast<uint8_t*>(target) + 0xBC0,
                                    "Player_intimidate", 0, ped, 0x3E8, 0x4B5, 0, 0, 0x1F4, 0x1F4, 3);
                                if (!Core::Hook::CallMethod<bool>(0x004483E0, *pRef80, "GENERIC_FUCK_OFF", 0, 0, 0, -1, 0, 0, 1.0f, 0)) {
                                    Core::Hook::CallMethod<bool>(0x004483E0, *pRef80, "GENERIC_DEJECTED", 0, 0, 0, -1, 0, 0, 1.0f, 0);
                                }
                            }
                        } else {
                            void* tPed = *pRef80;
                            void* tIntell = FieldAt<void*>(tPed, 0x224);
                            if (Core::Hook::CallMethod<bool>(0x00426910, reinterpret_cast<uint8_t*>(tIntell) + 0x2E0, 0x390, 0)) {
                                Core::Hook::CallMethod<void>(0x00959CC0, reinterpret_cast<uint8_t*>(tPed) + 0xBC0,
                                    "Player_intimidate", 0, ped, 0x3E8, 0x4B5, 0, 0, 0x1F4, 0x1F4, 3);
                                Core::Hook::CallMethod<bool>(0x004483E0, *pRef80, "FOLLOWED", 0, 0, 0, -1, 0, 0, 1.0f, 0);
                            } else {
                                int16_t mIdx2 = FieldAt<int16_t>(ped, 0x2E);
                                void* mPtr2 = (&Core::StaticRef<void*>(0x015F73B0))[mIdx2];
                                if (FieldAt<uint8_t>(mPtr2, 0xEE) <= 2u) {
                                    Core::Hook::CallMethod<void>(0x00959CC0, reinterpret_cast<uint8_t*>(tPed) + 0xBC0,
                                        "Player_intimidate", 0, ped, 0x3E8, 0x4B5, 0, 0, 0x1F4, 0x1F4, 3);
                                    Core::Hook::CallMethod<bool>(0x004483E0, *pRef80, "GENERIC_DEJECTED", 0, 0, 0, -1, 0, 0, 1.0f, 0);
                                }
                            }
                        }
                    }
                }
            }
            FieldAt<float>(self, 0x84) = 0.0f;
            FieldAt<float>(self, 0x88) = g_FltD80758;
        }
    }

    void* outSub = FieldAt<void*>(self, 0x08);
    Core::Hook::Call<void>(0x00C28820, searchBuf);
    return outSub;
}

// ============================================================================
// 23. CTaskComplexPoliceSniperScenario (vt=0x00D6F624, ID=365)
// ============================================================================

// 0x008FEAC0 | slot[0]
void* __fastcall Hook_CTaskComplexPoliceSniperScenario_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x008F7A00, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x008FC490 | slot[1]
void* __fastcall Hook_CTaskComplexPoliceSniperScenario_Clone(void* self, void* /*edx*/) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x008FC460, mem,
        FieldAt<uint32_t>(self, 0x14),
        FieldAt<uint32_t>(self, 0x18),
        FieldAt<uint32_t>(self, 0x1C));
}

// 0x004D4FC0 | slot[3]
eTaskType __fastcall Hook_CTaskComplexPoliceSniperScenario_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(365);
}

// 0x008F7A10 | slot[5]
bool __fastcall Hook_CTaskComplexPoliceSniperScenario_MakeAbortable(void* self, void* /*edx*/, void* ped, int priority, void* evt) {
    if (evt != nullptr) {
        void* pedIntell = FieldAt<void*>(ped, 0x224);
        void* obj = CallVMethod<void*, 8>(pedIntell);
        if (FieldAt<void*>(obj, 0x0C) != nullptr) {
            obj = CallVMethod<void*, 8>(FieldAt<void*>(ped, 0x224));
            if (CallVMethod<int32_t, 3>(FieldAt<void*>(obj, 0x0C)) == 0x76C) {
                obj = CallVMethod<void*, 8>(FieldAt<void*>(ped, 0x224));
                if (FieldAt<void*>(obj, 0x08) == nullptr) {
                    FieldAt<uint32_t>(evt, 0x04) += 1;
                    return false;
                }
                obj = CallVMethod<void*, 8>(FieldAt<void*>(ped, 0x224));
                Core::Hook::CallMethod<void>(0x00A68640, obj);
            }
        }
    }

    void* subTask = FieldAt<void*>(self, 0x08);
    if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0) {
        if (!CallVMethod<bool, 5>(subTask, ped, priority, evt)) {
            return false;
        }
        FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
    }
    return true;
}

// 0x008F5800 | slot[18]
void* __fastcall Hook_CTaskComplexPoliceSniperScenario_CreateNextSubTask(void* self, void* /*edx*/, void* ped) {
    return CallVMethod<void*, 19>(self, ped);
}

// 0x008FC4C0 | slot[19]
void* __fastcall Hook_CTaskComplexPoliceSniperScenario_CreateFirstSubTask(void* self, void* /*edx*/, void* ped) {
    void* playerPed = Core::Hook::Call<void*>(0x00817F40);
    if (!playerPed) {
        return nullptr;
    }

    void* sub25C = Core::Hook::CallMethod<void*>(0x009C4300, FieldAt<void*>(ped, 0x224), 0);
    void* aimObj = Core::Hook::CallMethod<void*>(0x009A9CF0, reinterpret_cast<uint8_t*>(ped) + 0x2B0);
    void* unk228 = FieldAt<void*>(playerPed, 0x228);
    void* wanted = unk228 ? (reinterpret_cast<uint8_t*>(unk228) + 0x60) : nullptr;
    int32_t wantedLevel = Core::Hook::CallMethod<int32_t>(0x00920FF0, wanted);

    if (wantedLevel != 0 && aimObj != nullptr) {
        void* wData = Core::Hook::Call<void*>(0x00924E80, FieldAt<int32_t>(aimObj, 0x18));
        if (((FieldAt<uint32_t>(wData, 0x20) >> 5) & 1u) != 0) {
            if (Core::Hook::CallMethod<int32_t>(0x008F5D90, self, ped, playerPed) == 1 &&
                FieldAt<int32_t>(playerPed, 0xA80) != 1) {
                void* mem = TaskPoolAlloc();
                if (!mem) {
                    return nullptr;
                }
                return Core::Hook::CallMethod<void*>(0x00A5FD80, mem, 4, playerPed, 0, g_FltF22BEC, 0, 1, 1, 1.0f);
            }
            if (sub25C != nullptr && Core::Hook::CallMethod<bool>(0x00C889F0, sub25C, 0, playerPed)) {
                void* mem = TaskPoolAlloc();
                if (!mem) {
                    return nullptr;
                }
                return Core::Hook::CallMethod<void*>(0x00A5FD80, mem, 2, playerPed, 0, 1.0f, 0, 1, 1, 1.0f);
            }
        }
    }

    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00A1D730, mem, 0x3E8, 0, 0, g_FltD5829C);
}

// 0x008F7AB0 | slot[20]
void* __fastcall Hook_CTaskComplexPoliceSniperScenario_ControlSubTask(void* self, void* /*edx*/, void* ped) {
    void* playerPed = Core::Hook::Call<void*>(0x00817F40);
    if (!playerPed) {
        void* subTask = FieldAt<void*>(self, 0x08);
        if ((FieldAt<uint8_t>(subTask, 0x0C) & 1) == 0 && CallVMethod<bool, 5>(subTask, ped, 2, nullptr)) {
            FieldAt<uint32_t>(subTask, 0x0C) |= 2u;
        }
        return nullptr;
    }

    if (Core::Hook::CallMethod<void*>(0x009A9CF0, reinterpret_cast<uint8_t*>(ped) + 0x2B0) != nullptr) {
        Core::Hook::CallMethod<void>(0x009C2310, FieldAt<void*>(ped, 0x224), g_FltD6B3BC);
    }

    if (Core::Hook::CallMethod<int32_t>(0x008F5D90, self, ped, playerPed) == 1) {
        void* unk228 = FieldAt<void*>(playerPed, 0x228);
        void* wanted = unk228 ? (reinterpret_cast<uint8_t*>(unk228) + 0x60) : nullptr;
        void* playerPos = reinterpret_cast<uint8_t*>(FieldAt<void*>(playerPed, 0x20)) + 0x30;
        int32_t wantedLevel = Core::Hook::CallMethod<int32_t>(0x00920FF0, wanted);
        Core::Hook::CallMethod<void>(0x00921A50, wanted, playerPos, wantedLevel, 0);
    }

    if (0.0f >= FieldAt<float>(self, 0x24)) {
        float nextT = (static_cast<float>(Core::GameCRT::Rand()) * g_FltEBE17C * g_FltEBE6DC + g_FltD85DB0) * g_FltF22BF0;
        FieldAt<float>(self, 0x24) = nextT;

        uint8_t shoutEvt[0x20] = {};
        Core::Hook::CallMethod<void>(0x00916A80, shoutEvt);
        FieldAt<uint32_t>(shoutEvt, 0x00) = GetVtbl_CEventShoutTargetPosition();
        FieldAt<void*>(shoutEvt, 0x18) = ped;
        if (ped != nullptr) {
            Core::Hook::CallMethod<void>(0x009E6550, ped, reinterpret_cast<uint8_t*>(shoutEvt) + 0x18);
        }
        FieldAt<void*>(shoutEvt, 0x1C) = playerPed;
        Core::Hook::CallMethod<void>(0x009E6550, playerPed, reinterpret_cast<uint8_t*>(shoutEvt) + 0x1C);
        Core::Hook::CallMethod<void>(0x0091C4B0, shoutEvt, ped);
        Core::Hook::CallMethod<void>(0x00496B40, shoutEvt);
    }

    return FieldAt<void*>(self, 0x08);
}

// ============================================================================
// 24. CTaskComplexRevive (vt=0x00D93884, ID=1311)
// ============================================================================

// 0x00AC1400 | slot[0]
void* __fastcall Hook_CTaskComplexRevive_DeletingDtor(void* self, void* /*edx*/, uint8_t flags) {
    Core::Hook::CallMethod<void>(0x00ABCB10, self);
    if (flags & 1) {
        TaskPoolFree(self);
    }
    return self;
}

// 0x00ABE1A0 | slot[1]
void* __fastcall Hook_CTaskComplexRevive_Clone(void* self, void* /*edx*/) {
    void* mem = TaskPoolAlloc();
    if (!mem) {
        return nullptr;
    }
    return Core::Hook::CallMethod<void*>(0x00ABCAC0, mem,
        FieldAt<uint32_t>(self, 0x14),
        FieldAt<void*>(self, 0x18));
}

// 0x00ABCB00 | slot[3]
eTaskType __fastcall Hook_CTaskComplexRevive_GetTaskType(void* /*self*/, void* /*edx*/) {
    return static_cast<eTaskType>(1311);
}

// 0x00AC01D0 | slot[18]
void* __fastcall Hook_CTaskComplexRevive_CreateNextSubTask(void* self, void* /*edx*/, void* ped) {
    int32_t subType = CallVMethod<int32_t, 3>(FieldAt<void*>(self, 0x08));

    auto saySavedAndFollow = [self, ped]() -> void* {
        Core::Hook::CallMethod<void>(0x00A5AA70, reinterpret_cast<uint8_t*>(ped) + 0x580,
            "SAVED", 1, 0, 0, -1, 0, 0, 1.0f, 0, 0);
        void* p18 = FieldAt<void*>(self, 0x18);
        if (p18 != nullptr) {
            void* mem = TaskPoolAlloc();
            if (mem) {
                return Core::Hook::CallMethod<void*>(0x00A2BCF0, mem, p18, -3, 0x1B, 8, 0.0f);
            }
        }
        return nullptr;
    };

    if (subType == 0xCE || subType == 0x845) {
        return saySavedAndFollow();
    }

    if (subType == 0x119) {
        if (FieldAt<int32_t>(ped, 0x7C8) == 6) {
            void* mem = TaskPoolAlloc();
            return mem ? Core::Hook::CallMethod<void*>(0x00C65250, mem, 2, 0x67) : nullptr;
        }
        CallVMethod<void, 44>(ped);
        CallVMethod<void, 43>(ped);
        void* mem = TaskPoolAlloc();
        return mem ? Core::Hook::CallMethod<void*>(0x00C73AB0, mem) : nullptr;
    }

    return nullptr;
}

// 0x00AC00D0 | slot[19]
void* __fastcall Hook_CTaskComplexRevive_CreateFirstSubTask(void* /*self*/, void* /*edx*/, void* ped) {
    CallVMethod<void, 61>(ped, g_FltEBE178, 0);
    FieldAt<uint32_t>(ped, 0x26C) &= 0xFFFF7FF7u;
    Core::Hook::CallMethod<void>(0x008A92C0, ped, 0);
    FieldAt<uint32_t>(ped, 0x118) &= 0xFFFEFFFFu;
    Core::Hook::CallMethod<void>(0x0089D260, ped);
    Core::Hook::CallMethod<void>(0x0089D1B0, ped, 0);

    void* pedIntell = FieldAt<void*>(ped, 0x224);
    if (FieldAt<void*>(pedIntell, 0x50) == nullptr && FieldAt<void*>(pedIntell, 0x54) == nullptr) {
        int32_t id = CallVMethod<int32_t, 3>(FieldAt<void*>(ped, 0x22C), ped);
        Core::Hook::CallMethod<void>(0x009E58B0, reinterpret_cast<uint8_t*>(pedIntell) + 0x44, id, 4, 0);
    }

    FieldAt<uint32_t>(ped, 0xBA4) = (Core::GameCRT::Rand() >= 0x3FFF) ? 0x40u : 0x3Fu;
    if (FieldAt<int32_t>(ped, 0x7C8) == 6) {
        void* mem = TaskPoolAlloc();
        return mem ? Core::Hook::CallMethod<void*>(0x00C65250, mem, 2, 0x67) : nullptr;
    }

    CallVMethod<void, 44>(ped);
    CallVMethod<void, 43>(ped);
    void* mem = TaskPoolAlloc();
    return mem ? Core::Hook::CallMethod<void*>(0x00C73AB0, mem) : nullptr;
}

} // namespace

namespace Game {

void InstallTasksComplexMiscAHooks() {
    // Shared methods (installed once each)
    Core::Hook::Install(0x00448370, &Hook_CTaskComplex_MakeAbortable_SharedA);
    Core::Hook::Install(0x008F6FD0, &Hook_CTaskComplex_MakeAbortable_SharedB);
    Core::Hook::Install(0x004D7030, &Hook_CTaskComplexScenario_Slot23_False);
    Core::Hook::Install(0x008F5EC0, &Hook_CTaskComplexMobileScenario_Slot6);
    Core::Hook::Install(0x00A1E860, &Hook_CTaskComplex_ControlSubTask_Default);
    // Already hooked in PedAudio.cpp:3040 (GetUnkFloatEBDED4)
    // Core::Hook::Install(0x00AB2D60, &Hook_CTaskComplex_Slot6_Default);

    // 1. CTaskComplexScenario (slot[1,3,18,19,20]=0x00401210, slot[21]=0x008F52D0,
    //    slot[22]=0x008F5340, slot[23]=0x00CFAEE0 already hooked)
    Core::Hook::Install(0x008FE3A0, &Hook_CTaskComplexScenario_DeletingDtor);

    // 2. CTaskComplexAvoidPlayerTargetting
    Core::Hook::Install(0x00AB9420, &Hook_CTaskComplexAvoidPlayerTargetting_DeletingDtor);
    Core::Hook::Install(0x00AB8860, &Hook_CTaskComplexAvoidPlayerTargetting_Clone);
    Core::Hook::Install(0x00AB7F80, &Hook_CTaskComplexAvoidPlayerTargetting_GetTaskType);
    Core::Hook::Install(0x00AB8170, &Hook_CTaskComplexAvoidPlayerTargetting_MakeAbortable);
    Core::Hook::Install(0x00AB8EC0, &Hook_CTaskComplexAvoidPlayerTargetting_CreateNextSubTask);
    Core::Hook::Install(0x00AB8F30, &Hook_CTaskComplexAvoidPlayerTargetting_CreateFirstSubTask);
    Core::Hook::Install(0x00AB84C0, &Hook_CTaskComplexAvoidPlayerTargetting_ControlSubTask);

    // 3. CTaskComplexBackOff
    Core::Hook::Install(0x00A91280, &Hook_CTaskComplexBackOff_DeletingDtor);
    Core::Hook::Install(0x00A808F0, &Hook_CTaskComplexBackOff_Clone);
    Core::Hook::Install(0x00A788A0, &Hook_CTaskComplexBackOff_GetTaskType);
    Core::Hook::Install(0x00A8CEA0, &Hook_CTaskComplexBackOff_CreateNextSubTask);
    Core::Hook::Install(0x00A8CCC0, &Hook_CTaskComplexBackOff_CreateFirstSubTask);
    Core::Hook::Install(0x00A7F680, &Hook_CTaskComplexBackOff_ControlSubTask);

    // 4. CTaskComplexChatScenario
    Core::Hook::Install(0x008FE520, &Hook_CTaskComplexChatScenario_DeletingDtor);
    Core::Hook::Install(0x008FB3D0, &Hook_CTaskComplexChatScenario_Clone);
    Core::Hook::Install(0x004D4B80, &Hook_CTaskComplexChatScenario_GetTaskType);
    Core::Hook::Install(0x008F7420, &Hook_CTaskComplexChatScenario_MakeAbortable);
    Core::Hook::Install(0x008F73E0, &Hook_CTaskComplexChatScenario_Slot6);
    Core::Hook::Install(0x008FB410, &Hook_CTaskComplexChatScenario_CreateFirstSubTask);
    Core::Hook::Install(0x008F74C0, &Hook_CTaskComplexChatScenario_ControlSubTask);

    // 5. CTaskComplexDie
    Core::Hook::Install(0x00AC0B00, &Hook_CTaskComplexDie_DeletingDtor);
    Core::Hook::Install(0x00ABE070, &Hook_CTaskComplexDie_Clone);
    Core::Hook::Install(0x00ABC740, &Hook_CTaskComplexDie_GetTaskType);
    Core::Hook::Install(0x00ABCE30, &Hook_CTaskComplexDie_MakeAbortable);
    Core::Hook::Install(0x00ABCE80, &Hook_CTaskComplexDie_Slot6);
    Core::Hook::Install(0x00ABF840, &Hook_CTaskComplexDie_Slot7);
    Core::Hook::Install(0x00ABE800, &Hook_CTaskComplexDie_CreateNextSubTask);
    Core::Hook::Install(0x00ABEE10, &Hook_CTaskComplexDie_CreateFirstSubTask);
    Core::Hook::Install(0x00ABF0C0, &Hook_CTaskComplexDie_ControlSubTask);

    // 6. CTaskComplexDrivingScenario
    Core::Hook::Install(0x008FE490, &Hook_CTaskComplexDrivingScenario_DeletingDtor);
    Core::Hook::Install(0x008FA1E0, &Hook_CTaskComplexDrivingScenario_Clone);
    Core::Hook::Install(0x004D4AA0, &Hook_CTaskComplexDrivingScenario_GetTaskType);
    Core::Hook::Install(0x008F7170, &Hook_CTaskComplexDrivingScenario_MakeAbortable);
    // Already hooked in TasksMoveNav.cpp:7495 (CTaskComplexMoveBetweenPointsScenario::CreateTaskInfo)
    // Core::Hook::Install(0x008F88D0, &Hook_CTaskComplexDrivingScenario_Slot7);
    Core::Hook::Install(0x008FA210, &Hook_CTaskComplexDrivingScenario_CreateFirstSubTask);

    // 7. CTaskComplexEscapeBlast
    Core::Hook::Install(0x00AAA6C0, &Hook_CTaskComplexEscapeBlast_DeletingDtor);
    Core::Hook::Install(0x00AA9160, &Hook_CTaskComplexEscapeBlast_Clone);
    Core::Hook::Install(0x00AA89C0, &Hook_CTaskComplexEscapeBlast_GetTaskType);
    Core::Hook::Install(0x00AAA340, &Hook_CTaskComplexEscapeBlast_CreateNextSubTask);
    Core::Hook::Install(0x00AAA390, &Hook_CTaskComplexEscapeBlast_CreateFirstSubTask);
    Core::Hook::Install(0x00AA8EC0, &Hook_CTaskComplexEscapeBlast_ControlSubTask);

    // 8. CTaskComplexExtinguishFires
    Core::Hook::Install(0x00AB93F0, &Hook_CTaskComplexExtinguishFires_DeletingDtor);
    Core::Hook::Install(0x00AB8840, &Hook_CTaskComplexExtinguishFires_Clone);
    Core::Hook::Install(0x00AB7F10, &Hook_CTaskComplexExtinguishFires_GetTaskType);
    Core::Hook::Install(0x00AB8BA0, &Hook_CTaskComplexExtinguishFires_CreateNextSubTask);
    Core::Hook::Install(0x00AB8C40, &Hook_CTaskComplexExtinguishFires_CreateFirstSubTask);
    Core::Hook::Install(0x00AB8CE0, &Hook_CTaskComplexExtinguishFires_ControlSubTask);

    // 9. CTaskComplexGangHasslePed
    Core::Hook::Install(0x00AB3AE0, &Hook_CTaskComplexGangHasslePed_DeletingDtor);
    Core::Hook::Install(0x00AB3450, &Hook_CTaskComplexGangHasslePed_Clone);
    // Already hooked in PedAudio.cpp:3038 (GetUnk4BC)
    // Core::Hook::Install(0x00AB2D20, &Hook_CTaskComplexGangHasslePed_GetTaskType);
    Core::Hook::Install(0x00AB30A0, &Hook_CTaskComplexGangHasslePed_MakeAbortable);
    Core::Hook::Install(0x00AB3480, &Hook_CTaskComplexGangHasslePed_CreateNextSubTask);
    Core::Hook::Install(0x00AB34D0, &Hook_CTaskComplexGangHasslePed_CreateFirstSubTask);
    Core::Hook::Install(0x00AB3540, &Hook_CTaskComplexGangHasslePed_ControlSubTask);

    // 10. CTaskComplexGetOutOfWater
    Core::Hook::Install(0x00A19700, &Hook_CTaskComplexGetOutOfWater_DeletingDtor);
    Core::Hook::Install(0x00A13290, &Hook_CTaskComplexGetOutOfWater_Clone);
    Core::Hook::Install(0x00A0B110, &Hook_CTaskComplexGetOutOfWater_GetTaskType);
    Core::Hook::Install(0x00A197C0, &Hook_CTaskComplexGetOutOfWater_CreateNextSubTask);
    Core::Hook::Install(0x00A19730, &Hook_CTaskComplexGetOutOfWater_CreateFirstSubTask);
    Core::Hook::Install(0x00A19810, &Hook_CTaskComplexGetOutOfWater_ControlSubTask);

    // 11. CTaskComplexHitResponse
    Core::Hook::Install(0x00AC0FF0, &Hook_CTaskComplexHitResponse_DeletingDtor);
    Core::Hook::Install(0x00ABE110, &Hook_CTaskComplexHitResponse_Clone);
    Core::Hook::Install(0x00ABC8B0, &Hook_CTaskComplexHitResponse_GetTaskType);
    Core::Hook::Install(0x00ABFB60, &Hook_CTaskComplexHitResponse_CreateFirstSubTask);

    // 12. CTaskComplexInWater
    Core::Hook::Install(0x00A26180, &Hook_CTaskComplexInWater_DeletingDtor);
    Core::Hook::Install(0x00A24300, &Hook_CTaskComplexInWater_Clone);
    Core::Hook::Install(0x004D2C80, &Hook_CTaskComplexInWater_GetTaskType);
    Core::Hook::Install(0x00A24370, &Hook_CTaskComplexInWater_CreateNextSubTask);
    Core::Hook::Install(0x00A24530, &Hook_CTaskComplexInWater_CreateFirstSubTask);
    Core::Hook::Install(0x00A261B0, &Hook_CTaskComplexInWater_ControlSubTask);
    // Already hooked in TasksMoveNav.cpp:7707 (CTaskSimpleMoveSwim::GetTarget)
    // Core::Hook::Install(0x009AE370, &Hook_CTaskComplexInWater_Slot21);
    Core::Hook::Install(0x00A1EC80, &Hook_CTaskComplexInWater_Slot22);

    // 13. CTaskComplexInjuredOnGround
    Core::Hook::Install(0x00AC03B0, &Hook_CTaskComplexInjuredOnGround_DeletingDtor);
    Core::Hook::Install(0x00ABE020, &Hook_CTaskComplexInjuredOnGround_Clone);
    Core::Hook::Install(0x00ABC630, &Hook_CTaskComplexInjuredOnGround_GetTaskType);
    Core::Hook::Install(0x00ABCD50, &Hook_CTaskComplexInjuredOnGround_MakeAbortable);
    // Already hooked in TasksSimpleMisc.cpp:5030 (Hook_CTaskSimpleShovePed_GetAnimBlendAssoc)
    // Core::Hook::Install(0x004A10F0, &Hook_CTaskComplexInjuredOnGround_Slot14);
    Core::Hook::Install(0x00ABE6E0, &Hook_CTaskComplexInjuredOnGround_CreateNextSubTask);
    Core::Hook::Install(0x00AC03E0, &Hook_CTaskComplexInjuredOnGround_CreateFirstSubTask);
    Core::Hook::Install(0x00ABE380, &Hook_CTaskComplexInjuredOnGround_ControlSubTask);

    // 14. CTaskComplexInvestigateDeadPed
    Core::Hook::Install(0x00AB8F60, &Hook_CTaskComplexInvestigateDeadPed_DeletingDtor);
    Core::Hook::Install(0x00AB87E0, &Hook_CTaskComplexInvestigateDeadPed_Clone);
    Core::Hook::Install(0x00AB7E40, &Hook_CTaskComplexInvestigateDeadPed_GetTaskType);
    // Already hooked in TasksCombatArrest.cpp:5537 (CTaskComplexSmartFleeEntity::MakeAbortable_Impl)
    // Core::Hook::Install(0x00AB8090, &Hook_CTaskComplexInvestigateDeadPed_MakeAbortable);
    Core::Hook::Install(0x00AB88B0, &Hook_CTaskComplexInvestigateDeadPed_CreateNextSubTask);
    Core::Hook::Install(0x00AB8F90, &Hook_CTaskComplexInvestigateDeadPed_CreateFirstSubTask);
    Core::Hook::Install(0x00AB8FB0, &Hook_CTaskComplexInvestigateDeadPed_ControlSubTask);

    // 15. CTaskComplexMedicPassenger
    // Skipped (LTCG custom registers): 0x0044A560 (slot[0]), 0x00448800 (slot[1]),
    // 0x0044A740 (slot[18]), 0x0044A6B0 (slot[19]), 0x0044ABD0 (slot[20])
    // Already hooked in TasksMoveNav.cpp:7461 (CTaskComplexMedicWandering::GetTaskType)
    // Core::Hook::Install(0x00448860, &Hook_CTaskComplexMedicPassenger_GetTaskType);
    Core::Hook::Install(0x0044A690, &Hook_CTaskComplexMedicPassenger_Slot6);

    // 16. CTaskComplexMedicTreatInjuredPed
    // Skipped (LTCG custom registers): 0x00449400 (slot[0]), 0x00448760 (slot[1]),
    // 0x00449610 (slot[18]), 0x00449560 (slot[19])
    Core::Hook::Install(0x004487A0, &Hook_CTaskComplexMedicTreatInjuredPed_GetTaskType);
    Core::Hook::Install(0x004496C0, &Hook_CTaskComplexMedicTreatInjuredPed_ControlSubTask);

    // 17. CTaskComplexMobileChatScenario
    Core::Hook::Install(0x008FE9C0, &Hook_CTaskComplexMobileChatScenario_DeletingDtor);
    Core::Hook::Install(0x008FBE70, &Hook_CTaskComplexMobileChatScenario_Clone);
    Core::Hook::Install(0x004D4EF0, &Hook_CTaskComplexMobileChatScenario_GetTaskType);
    Core::Hook::Install(0x008F7900, &Hook_CTaskComplexMobileChatScenario_MakeAbortable);
    Core::Hook::Install(0x008F5D70, &Hook_CTaskComplexMobileChatScenario_CreateNextSubTask);
    Core::Hook::Install(0x008FE9F0, &Hook_CTaskComplexMobileChatScenario_CreateFirstSubTask);
    Core::Hook::Install(0x008FC2D0, &Hook_CTaskComplexMobileChatScenario_ControlSubTask);

    // 18. CTaskComplexMobileMakeCall
    Core::Hook::Install(0x008FEAF0, &Hook_CTaskComplexMobileMakeCall_DeletingDtor);
    Core::Hook::Install(0x008F8100, &Hook_CTaskComplexMobileMakeCall_Clone);
    Core::Hook::Install(0x008F5E60, &Hook_CTaskComplexMobileMakeCall_GetTaskType);
    Core::Hook::Install(0x008F7C00, &Hook_CTaskComplexMobileMakeCall_MakeAbortable);
    Core::Hook::Install(0x008F5E80, &Hook_CTaskComplexMobileMakeCall_CreateNextSubTask);
    Core::Hook::Install(0x008FEB20, &Hook_CTaskComplexMobileMakeCall_CreateFirstSubTask);
    // Already hooked in Garages.cpp:2133 (CGaragesAux::Sub_8FECD0)
    // Core::Hook::Install(0x008FECD0, &Hook_CTaskComplexMobileMakeCall_ControlSubTask);

    // 19. CTaskComplexOnFire
    Core::Hook::Install(0x00AC1020, &Hook_CTaskComplexOnFire_DeletingDtor);
    Core::Hook::Install(0x00ABE140, &Hook_CTaskComplexOnFire_Clone);
    Core::Hook::Install(0x004D2490, &Hook_CTaskComplexOnFire_GetTaskType);
    Core::Hook::Install(0x00ABDBE0, &Hook_CTaskComplexOnFire_MakeAbortable);
    Core::Hook::Install(0x00AC1050, &Hook_CTaskComplexOnFire_CreateNextSubTask);
    Core::Hook::Install(0x00AC1350, &Hook_CTaskComplexOnFire_CreateFirstSubTask);
    Core::Hook::Install(0x00ABDC50, &Hook_CTaskComplexOnFire_ControlSubTask);

    // 20. CTaskComplexPickUpObject
    Core::Hook::Install(0x00CB9AC0, &Hook_CTaskComplexPickUpObject_DeletingDtor);
    Core::Hook::Install(0x00CB9A30, &Hook_CTaskComplexPickUpObject_Clone);
    Core::Hook::Install(0x004F3E00, &Hook_CTaskComplexPickUpObject_GetTaskType);
    Core::Hook::Install(0x00CB93D0, &Hook_CTaskComplexPickUpObject_CreateNextSubTask);
    Core::Hook::Install(0x00CB9210, &Hook_CTaskComplexPickUpObject_CreateFirstSubTask);
    Core::Hook::Install(0x00CB9460, &Hook_CTaskComplexPickUpObject_ControlSubTask);

    // 21. CTaskComplexPlayerIdles
    Core::Hook::Install(0x009B53F0, &Hook_CTaskComplexPlayerIdles_DeletingDtor);
    Core::Hook::Install(0x009B1420, &Hook_CTaskComplexPlayerIdles_Clone);
    Core::Hook::Install(0x00826400, &Hook_CTaskComplexPlayerIdles_GetTaskType);
    Core::Hook::Install(0x009AF5F0, &Hook_CTaskComplexPlayerIdles_MakeAbortable);
    Core::Hook::Install(0x009B1FD0, &Hook_CTaskComplexPlayerIdles_CreateSubTask);
    Core::Hook::Install(0x009B2050, &Hook_CTaskComplexPlayerIdles_ControlSubTask);

    // 22. CTaskComplexPlayerOnFoot
    Core::Hook::Install(0x009B3A60, &Hook_CTaskComplexPlayerOnFoot_DeletingDtor);
    Core::Hook::Install(0x009B14E0, &Hook_CTaskComplexPlayerOnFoot_Clone);
    // Already hooked in TasksCombatArrest.cpp:5602 (CTaskComplexShockingEventFlee::GetShockingReactionType_Impl)
    // Core::Hook::Install(0x004C7A20, &Hook_CTaskComplexPlayerOnFoot_GetTaskType);
    Core::Hook::Install(0x009AE820, &Hook_CTaskComplexPlayerOnFoot_MakeAbortable);
    Core::Hook::Install(0x009B59B0, &Hook_CTaskComplexPlayerOnFoot_CreateNextSubTask);
    Core::Hook::Install(0x009B3A90, &Hook_CTaskComplexPlayerOnFoot_CreateFirstSubTask);
    Core::Hook::Install(0x009B5CB0, &Hook_CTaskComplexPlayerOnFoot_ControlSubTask);

    // 23. CTaskComplexPoliceSniperScenario
    Core::Hook::Install(0x008FEAC0, &Hook_CTaskComplexPoliceSniperScenario_DeletingDtor);
    Core::Hook::Install(0x008FC490, &Hook_CTaskComplexPoliceSniperScenario_Clone);
    Core::Hook::Install(0x004D4FC0, &Hook_CTaskComplexPoliceSniperScenario_GetTaskType);
    Core::Hook::Install(0x008F7A10, &Hook_CTaskComplexPoliceSniperScenario_MakeAbortable);
    Core::Hook::Install(0x008F5800, &Hook_CTaskComplexPoliceSniperScenario_CreateNextSubTask);
    Core::Hook::Install(0x008FC4C0, &Hook_CTaskComplexPoliceSniperScenario_CreateFirstSubTask);
    Core::Hook::Install(0x008F7AB0, &Hook_CTaskComplexPoliceSniperScenario_ControlSubTask);

    // 24. CTaskComplexRevive
    Core::Hook::Install(0x00AC1400, &Hook_CTaskComplexRevive_DeletingDtor);
    Core::Hook::Install(0x00ABE1A0, &Hook_CTaskComplexRevive_Clone);
    Core::Hook::Install(0x00ABCB00, &Hook_CTaskComplexRevive_GetTaskType);
    Core::Hook::Install(0x00AC01D0, &Hook_CTaskComplexRevive_CreateNextSubTask);
    Core::Hook::Install(0x00AC00D0, &Hook_CTaskComplexRevive_CreateFirstSubTask);
}

} // namespace Game
