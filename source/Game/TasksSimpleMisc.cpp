#include "StdInc.h"
#include "Game/TasksSimpleMisc.h"
#include "Game/TaskTypes.h"

#include <cmath>
#include <cstring>

namespace Game
{
    namespace
    {
        template <typename T>
        inline T& Field(void* base, ptrdiff_t offset)
        {
            return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(base) + offset);
        }

        template <typename T>
        inline const T& CField(const void* base, ptrdiff_t offset)
        {
            return *reinterpret_cast<const T*>(reinterpret_cast<const uint8_t*>(base) + offset);
        }

        inline uint8_t* PtrAt(void* base, ptrdiff_t offset)
        {
            return reinterpret_cast<uint8_t*>(base) + offset;
        }

        inline void* TaskPoolAlloc()
        {
            return ::TaskPoolAlloc<uint8_t>();
        }

        inline void SetVTable(void* obj, uintptr_t idaVTableAddr)
        {
            *reinterpret_cast<uint32_t*>(obj) = static_cast<uint32_t>(Core::Rebase(idaVTableAddr));
        }

        template <typename Ret, typename... Args>
        inline Ret CallVMethod(void* obj, size_t slot, Args... args)
        {
            auto* vtbl = *reinterpret_cast<uintptr_t**>(obj);
            return reinterpret_cast<Ret(__thiscall*)(void*, Args...)>(vtbl[slot])(obj, args...);
        }

        inline bool IsNMTaskObject(void* task)
        {
            if (!task)
                return false;
            const int32_t taskType = CallVMethod<int32_t>(task, 3);
            if (taskType >= 2104 && taskType <= 2116)
                return true;
            auto* vtbl = *reinterpret_cast<uintptr_t**>(task);
            return vtbl && vtbl[13] == Core::Rebase(0x00C58970);
        }

        // =========================================================================
        // Base / Shared Task Anim & Misc Stubs
        // =========================================================================

        // 0x00401210 | CTaskSimpleNM::slot[1], slot[3]
        void* __fastcall Hook_CTaskSimpleNM_UnimplementedCloneOrType(void* /*self*/, uintptr_t)
        {
            Core::Hook::Call<void>(0x005A8CB0, "RMN50", 0, 0);
            return nullptr;
        }

        // 0x00448430 | CTaskSimpleAnim::slot[6] (Cower, HandsUp, HitFrom*, HitWall, Run*Anim, Shunt)
        float __fastcall Hook_CTaskSimpleAnim_GetControlPriority(void* /*self*/, uintptr_t, void* /*ped*/)
        {
            return Core::StaticRef<float>(0x00EBE000);
        }

        // 0x00448440 | CTaskSimpleAnim::slot[14]
        void* __fastcall Hook_CTaskSimpleAnim_GetAnimBlendAssoc(void* self, uintptr_t)
        {
            if ((Field<uint8_t>(self, 0x18) & 8) != 0)
                return Field<void*>(self, 0x14);
            return nullptr;
        }

        // 0x00A62750 | CTaskSimpleAnim::slot[5]
        bool __fastcall Hook_CTaskSimpleAnim_MakeAbortable(void* self, uintptr_t, void* /*ped*/, int32_t priority, void* event)
        {
            const uint8_t flags = Field<uint8_t>(self, 0x18);
            if (priority != 2 && (flags & 2) != 0 && event)
            {
                if (!CallVMethod<bool>(event, 6) && CallVMethod<int32_t>(event, 1) != 0x20)
                    return false;
            }

            if (priority != 1 && priority != 2 && (flags & 4) == 0)
                return false;

            uint8_t* animAssoc = Field<uint8_t*>(self, 0x14);
            if (animAssoc)
            {
                const float defaultBlend = Core::StaticRef<float>(0x00D886BC);
                float blendDelta = defaultBlend;
                if ((flags & 0x10) != 0)
                    blendDelta = Core::StaticRef<float>(0x00EBE678);
                if (priority == 2)
                    blendDelta = Core::StaticRef<float>(0x00EBE00C);
                if (Core::StaticRef<int32_t>(0x010F8044) == 2)
                {
                    const float assocRate = Field<float>(animAssoc, 0x3C);
                    if (assocRate != defaultBlend)
                        blendDelta = assocRate;
                }

                uint32_t animFlags = Field<uint32_t>(animAssoc, 4);
                if (((animFlags >> 0xF) & 1u) != 0)
                    Field<uint32_t>(animAssoc, 4) = animFlags & 0xFFFF7FFFu;

                Field<uint32_t>(animAssoc, 4) |= 0x4000u;
                Core::Hook::CallMethod<void>(0x00A4DBC0, animAssoc, blendDelta);
                Core::Hook::CallMethod<void>(0x00A4C350, animAssoc, self);
                Field<uint8_t>(self, 0x18) |= 1u;
                Field<void*>(self, 0x14) = nullptr;
            }
            return true;
        }

        // 0x00A636C0 | CTaskSimpleAnim::slot[0] (HitFrom*, HitWall, RunDictAnim, RunNamedAnim, RunScriptAnim)
        void* __fastcall Hook_CTaskSimpleAnim_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00A622E0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x0045AB30 | CTaskSimpleCower / CTaskSimpleHandsUp::slot[0]
        void* __fastcall Hook_CTaskSimpleCowerHandsUp_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00A622E0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x0045AA90 | CTaskSimpleCower / HitFrom* / HitWall::slot[3]
        eTaskType __fastcall Hook_CTaskSimpleAnim30_GetTaskType(void* self, uintptr_t)
        {
            return static_cast<eTaskType>(Field<int32_t>(self, 0x30));
        }

        // 0x00A62850 | CTaskSimpleCower / HitFrom* / HitWall::slot[17]
        bool __fastcall Hook_CTaskSimpleAnim_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if ((Field<uint8_t>(self, 0x18) & 1u) != 0)
                return true;

            if (!Field<void*>(self, 0x14))
                Core::Hook::CallMethod<void>(0x00A62420, self, ped);

            uint8_t* animAssoc = Field<uint8_t*>(self, 0x14);
            if (animAssoc)
            {
                const uint32_t mask = Field<uint32_t>(self, 0x2C);
                if (mask != 0 && (Field<uint32_t>(animAssoc, 0x74) & mask) != 0)
                {
                    Core::Hook::CallMethod<void>(0x00A4C350, animAssoc, self);
                    Core::Hook::CallMethod<void>(0x00A4DBC0, Field<void*>(self, 0x14), Core::StaticRef<float>(0x00EBE008));
                    Field<uint8_t>(self, 0x18) |= 1u;
                    Field<void*>(self, 0x14) = nullptr;
                }
            }
            return (Field<uint8_t>(self, 0x18) & 1u) != 0;
        }

        // =========================================================================
        // CTaskSimpleAffectSecondaryBehaviour
        // =========================================================================

        // 0x00ABC3B0 | slot[0]
        void* __fastcall Hook_CTaskSimpleAffectSecondaryBehaviour_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00ABB8B0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00ABC270 | slot[1]
        void* __fastcall Hook_CTaskSimpleAffectSecondaryBehaviour_Clone(void* self, uintptr_t)
        {
            void* clonedTask = nullptr;
            void* subTask = Field<void*>(self, 0x1C);
            if (subTask)
                clonedTask = CallVMethod<void*>(subTask, 1);

            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;

            return Core::Hook::CallMethod<void*>(
                0x00ABB870,
                mem,
                static_cast<uint32_t>(Field<uint8_t>(self, 0x14)),
                Field<uint32_t>(self, 0x18),
                clonedTask);
        }

        // 0x00ABB8A0 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleAffectSecondaryBehaviour_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(306);
        }

        // 0x00ABBB60 | slot[17]
        bool __fastcall Hook_CTaskSimpleAffectSecondaryBehaviour_ProcessPed(void* self, uintptr_t, void* ped)
        {
            uint8_t* intel = Field<uint8_t*>(ped, 0x224);
            void* secTask = Core::Hook::CallMethod<void*>(0x009E56E0, intel + 0x44, Field<uint32_t>(self, 0x18));

            if (Field<uint8_t>(self, 0x14) != 0)
            {
                if (secTask && (Field<uint8_t>(secTask, 0x0C) & 1u) == 0)
                {
                    if (!CallVMethod<bool>(secTask, 5, ped, 1, nullptr))
                        return false;
                    Field<uint32_t>(secTask, 0x0C) |= 2u;
                }

                void* cloned = CallVMethod<void*>(Field<void*>(self, 0x1C), 1);
                Core::Hook::CallMethod<void>(
                    0x009E5AC0,
                    Field<uint8_t*>(ped, 0x224) + 0x44,
                    cloned,
                    Field<uint32_t>(self, 0x18));
                return true;
            }

            if (secTask && (Field<uint8_t>(secTask, 0x0C) & 1u) == 0)
            {
                if (CallVMethod<bool>(secTask, 5, ped, 0, nullptr))
                    Field<uint32_t>(secTask, 0x0C) |= 2u;
            }
            return false;
        }

        // =========================================================================
        // CTaskSimpleAssessInjuredPed
        // =========================================================================
        // Note: 0x00448A90 (slot[0]), 0x004486C0 (slot[1]), and 0x00448B30 (slot[17])
        // call helpers sub_448AD0, sub_448A20, and sub_448C00 using an LTCG custom
        // ESI-thiscall convention and are intentionally NOT hooked.

        // 0x00448700 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleAssessInjuredPed_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(111);
        }

        // 0x00448D30 | slot[5]
        bool __fastcall Hook_CTaskSimpleAssessInjuredPed_MakeAbortable(void* self, uintptr_t, void* ped, int32_t priority, void* event)
        {
            bool shouldAbort = false;
            if (priority != 2 || !event)
            {
                shouldAbort = true;
            }
            else
            {
                const int32_t ev0 = CallVMethod<int32_t>(event, 1);
                if (ev0 == 0x0A || ev0 == 0x34 || ev0 == 0x3A || ev0 == 0x42 || ev0 == 0x29 || ev0 == 0x49)
                {
                    shouldAbort = true;
                }
                else
                {
                    if (ev0 == 9)
                    {
                        const float v1 = CallVMethod<float>(ped, 63);
                        if (v1 <= Core::StaticRef<float>(0x00EBE178))
                        {
                            shouldAbort = true;
                        }
                        else
                        {
                            const float v2 = CallVMethod<float>(ped, 63);
                            if ((Field<float>(self, 0x24) - v2) >= Core::StaticRef<float>(0x00E93678))
                                shouldAbort = true;
                        }
                    }
                    if (!shouldAbort && Field<uint8_t>(ped, 0x212) != 0)
                        shouldAbort = true;
                }
            }

            if (!shouldAbort)
                return false;

            Core::Hook::CallMethod<bool>(0x008DA340, PtrAt(self, 0x34), -1);
            void* animAssoc = Field<void*>(self, 0x20);
            if (animAssoc)
            {
                Core::Hook::CallMethod<void>(0x00A4C350, animAssoc, self);
                Core::Hook::CallMethod<void>(0x00A4DBC0, Field<void*>(self, 0x20), Core::StaticRef<float>(0x00EBE00C));
                Field<void*>(self, 0x20) = nullptr;
            }
            return true;
        }

        // 0x004486F0 | slot[6]
        float __fastcall Hook_CTaskSimpleAssessInjuredPed_GetControlPriority(void* /*self*/, uintptr_t, void* /*ped*/)
        {
            return Core::StaticRef<float>(0x00EBDED4);
        }

        // =========================================================================
        // CTaskSimpleBeHit
        // =========================================================================

        // 0x00A9B480 | slot[0]
        void* __fastcall Hook_CTaskSimpleBeHit_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00A96AB0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00A99DC0 | slot[1]
        void* __fastcall Hook_CTaskSimpleBeHit_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;

            return Core::Hook::CallMethod<void*>(
                0x00A96A50,
                mem,
                Field<uint32_t>(self, 0x14),
                Field<uint32_t>(self, 0x1C),
                Field<uint32_t>(self, 0x20),
                static_cast<uint32_t>(Field<uint8_t>(self, 0x19)));
        }

        // 0x00A96AA0 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleBeHit_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(1008);
        }

        // 0x00A96B00 | slot[5]
        bool __fastcall Hook_CTaskSimpleBeHit_MakeAbortable(void* self, uintptr_t, void* /*ped*/, int32_t priority, void* event)
        {
            if (priority != 1 && priority != 2)
            {
                uint8_t* animAssoc = Field<uint8_t*>(self, 0x24);
                if (animAssoc && ((Field<uint32_t>(animAssoc, 4) >> 4) & 1u) == 0)
                {
                    Field<uint32_t>(animAssoc, 4) |= 0x4000u;
                    Core::Hook::CallMethod<void>(0x00A4DBC0, Field<void*>(self, 0x24), Core::StaticRef<float>(0x00D886BC));
                }
                return false;
            }

            if (event && CallVMethod<int32_t>(event, 2) < 0x55)
                return false;

            void* animAssoc = Field<void*>(self, 0x24);
            if (animAssoc)
            {
                Core::Hook::CallMethod<void>(0x00A4DBC0, animAssoc, Core::StaticRef<float>(0x00D886BC));
                Core::Hook::CallMethod<void>(0x00A4C350, Field<void*>(self, 0x24), self);
                Field<void*>(self, 0x24) = nullptr;
            }
            Field<uint8_t>(self, 0x18) = 1;
            return true;
        }

        // 0x008B4D80 | slot[14]
        void* __fastcall Hook_CTaskSimpleBeHit_GetAnimBlendAssoc(void* self, uintptr_t)
        {
            return Field<void*>(self, 0x24);
        }

        // 0x00A96C20 | slot[17]
        bool __fastcall Hook_CTaskSimpleBeHit_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if (Field<uint8_t>(self, 0x18) != 0)
                return true;
            if (!Field<void*>(self, 0x24))
                Core::Hook::CallMethod<void>(0x00A96BA0, self, ped);
            return false;
        }

        // =========================================================================
        // CTaskSimpleBlendFromNM
        // =========================================================================

        // 0x00C66B60 | slot[0]
        void* __fastcall Hook_CTaskSimpleBlendFromNM_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00C5D800, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00C65710 | slot[1]
        void* __fastcall Hook_CTaskSimpleBlendFromNM_Clone(void* self, uintptr_t)
        {
            if (Field<int32_t>(self, 0x30) != -1 && Field<uint32_t>(self, 0x34) != 0)
            {
                void* mem = TaskPoolAlloc();
                if (!mem)
                    return nullptr;
                return Core::Hook::CallMethod<void*>(
                    0x00C652D0,
                    mem,
                    Field<int32_t>(self, 0x30),
                    Field<uint32_t>(self, 0x34),
                    Field<uint32_t>(self, 0x50),
                    PtrAt(self, 0x60));
            }

            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00C65280,
                mem,
                Field<uint32_t>(self, 0x24),
                Field<uint32_t>(self, 0x2C),
                Field<uint32_t>(self, 0x28),
                Field<uint32_t>(self, 0x38),
                Field<uint32_t>(self, 0x20));
        }

        // 0x00C5D860 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleBlendFromNM_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(2117);
        }

        // 0x00C5D8E0 | slot[5]
        bool __fastcall Hook_CTaskSimpleBlendFromNM_MakeAbortable(void* self, uintptr_t, void* ped, int32_t priority, void* event)
        {
            if (priority == 2)
            {
                void* phInst = Field<void*>(ped, 0x38);
                if (phInst && phInst == Field<void*>(ped, 0x7C4))
                {
                    Core::Hook::CallMethod<void>(0x008A6910, ped, 1, 1, 1);
                    Core::Hook::CallMethod<void>(0x0089C8B0, ped, -1);
                }
                uint8_t* animAssoc = Field<uint8_t*>(self, 0x40);
                if (animAssoc)
                {
                    Core::Hook::CallMethod<void>(0x00A4DBC0, animAssoc, Core::StaticRef<float>(0x00EBE00C));
                    Core::Hook::CallMethod<void>(0x00A4C350, Field<void*>(self, 0x40), self);
                    uint8_t* assocPtr = Field<uint8_t*>(self, 0x40);
                    Field<uint32_t>(assocPtr, 4) |= 0x4000u;
                    Field<void*>(self, 0x40) = nullptr;
                }
                uint8_t* blenderState = Core::Hook::CallMethod<uint8_t*>(0x009EB810, Field<void*>(ped, 0x78));
                Field<float>(blenderState, 0x48) = 0.0f;
                Field<uint8_t>(self, 0x14) = 1;
                return true;
            }

            bool canAbort = false;
            if (event && CallVMethod<int32_t>(event, 1) == 0x78)
            {
                canAbort = true;
            }
            else
            {
                uint8_t* intel = Field<uint8_t*>(ped, 0x224);
                void* unk8 = Field<void*>(CallVMethod<void*>(intel, 8), 8);
                void* checkPtr = unk8;
                if (!checkPtr)
                {
                    uint8_t* intel2 = Field<uint8_t*>(ped, 0x224);
                    checkPtr = Field<void*>(CallVMethod<void*>(intel2, 8), 0x0C);
                }
                if (checkPtr && Core::Hook::Call<bool>(0x00C58E00, checkPtr))
                    canAbort = true;
            }

            if (!canAbort)
                return false;

            uint8_t* animAssoc = Field<uint8_t*>(self, 0x40);
            if (animAssoc)
            {
                Core::Hook::CallMethod<void>(0x00A4DBC0, animAssoc, Core::StaticRef<float>(0x00EBE008));
                Core::Hook::CallMethod<void>(0x00A4C350, Field<void*>(self, 0x40), self);
                uint8_t* assocPtr = Field<uint8_t*>(self, 0x40);
                Field<uint32_t>(assocPtr, 4) |= 0x4000u;
                Field<void*>(self, 0x40) = nullptr;
            }
            uint8_t* blenderState = Core::Hook::CallMethod<uint8_t*>(0x009EB810, Field<void*>(ped, 0x78));
            Field<float>(blenderState, 0x4C) = Core::StaticRef<float>(0x00EBE008);
            Field<uint8_t>(self, 0x14) = 1;
            return true;
        }

        // 0x00C68190 | slot[17]
        bool __fastcall Hook_CTaskSimpleBlendFromNM_ProcessPed(void* self, uintptr_t, void* ped)
        {
            Field<uint32_t>(ped, 0xBF0) |= 0x0Cu;
            if (Field<uint8_t>(self, 0x15) != 0 || Field<uint8_t>(self, 0x14) != 0)
                return true;

            Field<uint8_t>(ped, 0x298) = 0x32;
            uint8_t* animAssoc = Field<uint8_t*>(self, 0x40);
            if (!animAssoc && Field<uint8_t>(self, 0x3C) == 0)
            {
                if (Field<uint8_t>(self, 0x3D) != 0)
                {
                    Core::Hook::CallMethod<void>(0x00C5DA20, self, ped);
                    return false;
                }
                if (Core::Hook::CallMethod<bool>(0x00426A90, ped))
                {
                    Core::Hook::CallMethod<void>(0x00C66FB0, self, ped);
                    return false;
                }
                Field<uint8_t>(self, 0x14) = 1;
                return true;
            }

            void* phInst = Field<void*>(ped, 0x38);
            if (phInst && phInst != Field<void*>(ped, 0x7C4))
            {
                // Continue into blend handling
            }
            else if (!animAssoc && Field<uint8_t>(self, 0x3C) == 0)
            {
                Field<uint8_t>(self, 0x14) = 1;
                return true;
            }

            uint32_t timerMs = Field<uint32_t>(self, 0x20);
            if (timerMs > 0 && animAssoc)
            {
                const uint32_t dtMs = Core::Hook::Call<uint32_t>(0x00448330);
                if (timerMs > dtMs)
                {
                    Field<uint32_t>(self, 0x20) = timerMs - dtMs;
                }
                else
                {
                    Field<uint32_t>(self, 0x20) = 0;
                    Field<uint32_t>(animAssoc, 4) |= 0x10u;
                    uint8_t* blenderState = Core::Hook::CallMethod<uint8_t*>(0x009EB810, Field<void*>(ped, 0x78));
                    Field<float>(blenderState, 0x4C) = Core::StaticRef<float>(0x00D886BC);
                }
            }

            if (Field<uint8_t>(self, 0x3C) == 0)
            {
                uint8_t* assoc = Field<uint8_t*>(self, 0x40);
                if (((Field<uint32_t>(assoc, 4) >> 5) & 1u) != 0)
                {
                    uint8_t* bs = Core::Hook::CallMethod<uint8_t*>(0x009EB810, Field<void*>(ped, 0x78));
                    if (!bs)
                        return false;
                    bs = Core::Hook::CallMethod<uint8_t*>(0x009EB810, Field<void*>(ped, 0x78));
                    if (Core::StaticRef<float>(0x00DAFA18) > Field<float>(bs, 0x48))
                    {
                        Core::Hook::CallMethod<void>(0x00A4DBC0, Field<void*>(self, 0x40), Core::StaticRef<float>(0x00EBE008));
                    }
                    else
                    {
                        return false;
                    }
                }
                else
                {
                    float blendOutDelta = 0.0f;
                    bool doBlendOut = false;
                    if (assoc && Field<uint8_t>(self, 0x44) != 0 &&
                        (Field<int32_t>(self, 0x2C) == 6 || Field<int32_t>(self, 0x2C) == 5) &&
                        Field<float>(assoc, 0x4C) >= Field<float>(self, 0x48))
                    {
                        blendOutDelta = Core::StaticRef<float>(0x00DCC5DC);
                        doBlendOut = true;
                    }
                    else
                    {
                        const float stopTime = Field<float>(self, 0x4C);
                        if (stopTime <= 0.0f)
                            return false;
                        const float curTime = Core::Hook::CallMethod<float>(0x00A4C3E0, assoc);
                        if (curTime <= stopTime)
                            return false;
                        blendOutDelta = Core::StaticRef<float>(0x00D886BC);
                        doBlendOut = true;
                    }

                    if (doBlendOut)
                    {
                        Core::Hook::CallMethod<void>(0x00A4DBC0, Field<void*>(self, 0x40), blendOutDelta);
                        Field<uint32_t>(Field<uint8_t*>(self, 0x40), 4) |= 0xC000u;
                    }
                }

                Core::Hook::CallMethod<void>(0x00A4C350, Field<void*>(self, 0x40), self);
                Field<void*>(self, 0x40) = nullptr;
            }

            Field<uint8_t>(self, 0x15) = 1;
            return true;
        }

        // =========================================================================
        // CTaskSimpleClearLookAt
        // =========================================================================

        // 0x00A26120 | slot[0]
        void* __fastcall Hook_CTaskSimpleClearLookAt_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00A1EAC0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00A21DE0 | slot[1]
        void* __fastcall Hook_CTaskSimpleClearLookAt_Clone(void* /*self*/, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(0x00A1EAA0, mem);
        }

        // 0x004D2D60 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleClearLookAt_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(270);
        }

        // 0x00A1EAD0 | slot[17]
        bool __fastcall Hook_CTaskSimpleClearLookAt_ProcessPed(void* /*self*/, uintptr_t, void* ped)
        {
            uint8_t* ikMgr = PtrAt(ped, 0xBC0);
            if (Core::Hook::CallMethod<bool>(0x0094E7D0, ikMgr))
                Core::Hook::CallMethod<void>(0x00950200, ikMgr, 0x1F4);
            return true;
        }

        // =========================================================================
        // CTaskSimpleCower
        // =========================================================================

        // 0x0045AAE0 | slot[1]
        void* __fastcall Hook_CTaskSimpleCower_Clone(void* /*self*/, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            Core::Hook::CallMethod<void*>(
                0x00A623C0,
                mem,
                0,
                3,
                Core::StaticRef<float>(0x00E91EF8),
                0x19C,
                "Cower",
                0,
                1.0f,
                0.0f);
            SetVTable(mem, CTaskSimpleCower::VTABLE);
            return mem;
        }

        // =========================================================================
        // CTaskSimpleDead
        // =========================================================================

        // 0x00AC0B30 | slot[0]
        void* __fastcall Hook_CTaskSimpleDead_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00ABC840, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00ABE0D0 | slot[1]
        void* __fastcall Hook_CTaskSimpleDead_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            const uint8_t flags = Field<uint8_t>(self, 0x18);
            return Core::Hook::CallMethod<void*>(
                0x00ABCF10,
                mem,
                Field<uint32_t>(self, 0x14),
                static_cast<uint32_t>((flags >> 1) & 1u),
                static_cast<uint32_t>((flags >> 6) & 1u));
        }

        // 0x00ABC850 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleDead_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(218);
        }

        // 0x00ABDBC0 | slot[5]
        bool __fastcall Hook_CTaskSimpleDead_MakeAbortable(void* /*self*/, uintptr_t, void* ped, int32_t /*priority*/, void* /*event*/)
        {
            uint8_t* pUnk6C = Field<uint8_t*>(ped, 0x6C);
            if (!pUnk6C || Field<uint8_t>(pUnk6C, 0x0E) == 0)
                Core::Hook::CallMethod<void>(0x008A92C0, ped, 0);
            return true;
        }

        // 0x00ABC860 | slot[6]
        float __fastcall Hook_CTaskSimpleDead_GetControlPriority(void* /*self*/, uintptr_t, void* ped)
        {
            void* phInst = Field<void*>(ped, 0x38);
            if (phInst && phInst == Field<void*>(ped, 0x7C4))
                return Core::StaticRef<float>(0x00EBDED4);
            return Core::StaticRef<float>(0x00D5A154);
        }

        // 0x00ABFAE0 | slot[7]
        void* __fastcall Hook_CTaskSimpleDead_CreateFirstSubTask(void* self, uintptr_t, void* ped)
        {
            uint32_t animId = 0xBF;
            uint32_t groupId = 0x2E;

            if (ped)
            {
                Core::Hook::CallMethod<void>(0x009E1190, ped);
                uint8_t* animAssoc = Field<uint8_t*>(self, 0x10);
                if (animAssoc)
                {
                    groupId = Field<uint32_t>(animAssoc, 0x10);
                    animId = Field<uint32_t>(animAssoc, 0x0C);
                }
                else if (Core::Hook::CallMethod<int32_t>(0x008A54B0, ped) == 2)
                {
                    animId = 0xC0;
                }
            }

            void* taskFactory = Core::Hook::CallMethod<void*>(0x0096D520, Core::StaticRef<void*>(0x01706E8C));
            if (!taskFactory)
                return nullptr;

            return Core::Hook::CallMethod<void*>(
                0x00C77DE0,
                taskFactory,
                groupId,
                animId,
                Core::StaticRef<float>(0x00DAF864),
                Field<uint32_t>(self, 0x14));
        }

        // 0x00AC1430 | slot[17]
        bool __fastcall Hook_CTaskSimpleDead_ProcessPed(void* self, uintptr_t, void* ped)
        {
            Field<uint32_t>(ped, 0xBF0) |= 0x0Cu;
            if (Field<uint8_t>(ped, 0x218) == 0 && Field<uint8_t>(ped, 0x219) != 0)
            {
                Field<int32_t>(ped, 0xBB0) = 0x1BC;
            }
            else
            {
                const float val = static_cast<float>(Field<uint16_t>(ped, 0x2C)) * Core::StaticRef<float>(0x00EBE17C);
                Field<int32_t>(ped, 0xBB0) = (val == 0.0f) ? 0x1BA : 0x1BB;
            }

            Field<uint8_t>(ped, 0xF4) |= 0x80u;

            if ((Field<uint8_t>(self, 0x18) & 1u) != 0)
            {
                Core::Hook::CallMethod<void>(0x008A92C0, ped, 2);
                uint8_t* mat = Field<uint8_t*>(ped, 0x20);
                Core::Hook::Call<void>(0x00987730, 0x0E, mat + 0x30, ped, 0, 0, 0.0f);

                uint8_t* pUnk6C = Field<uint8_t*>(ped, 0x6C);
                if (!pUnk6C || Field<uint8_t>(pUnk6C, 0x0E) == 0)
                    CallVMethod<void>(ped, 61, 0.0f, 0);

                Core::Hook::Call<void>(0x00937FD0, ped);
                Core::Hook::CallMethod<void>(0x009AA330, PtrAt(ped, 0x2B0), 0, 0, 1, 0);

                uint8_t eventBuf[0x40] = {};
                const uint32_t bFlag = static_cast<uint32_t>((Field<uint8_t>(self, 0x18) >> 1) & 1u);
                Core::Hook::CallMethod<void>(0x00AB9E70, eventBuf, ped, bFlag, Field<uint32_t>(self, 0x14));
                void* evMgr = Core::Hook::Call<void*>(0x00AA83F0);
                Core::Hook::CallMethod<void>(0x00AA80D0, evMgr, eventBuf, 0, 1);
                Core::Hook::CallMethod<void>(0x00AB9EC0, eventBuf);
            }

            bool setBit8 = false;
            if (Field<int32_t>(ped, 0x7C8) == 6)
            {
                setBit8 = true;
            }
            else
            {
                uint8_t* bs1 = Core::Hook::CallMethod<uint8_t*>(0x009EB810, Field<void*>(ped, 0x78));
                if (Field<float>(bs1, 0x48) > Core::StaticRef<float>(0x00EBE034))
                {
                    uint8_t* bs2 = Core::Hook::CallMethod<uint8_t*>(0x009EB810, Field<void*>(ped, 0x78));
                    if (Field<float>(bs2, 0x4C) >= 0.0f)
                        setBit8 = true;
                }
            }

            if (setBit8)
                Field<uint8_t>(self, 0x18) |= 8u;
            else
                Field<uint8_t>(self, 0x18) &= 0xF7u;

            if ((Field<uint8_t>(self, 0x18) & 8u) != 0)
                Core::Hook::CallMethod<void>(0x00ABF8E0, self, ped);
            else
                Core::Hook::CallMethod<void>(0x00AC0B60, self, ped);

            if ((Field<uint8_t>(self, 0x18) & 2u) == 0 && (Field<uint8_t>(ped, 0x26C) & 4u) == 0)
                Core::Hook::CallMethod<void>(0x00ABD800, self, ped);

            Field<uint8_t>(self, 0x18) &= 0xFEu;
            return false;
        }

        // =========================================================================
        // CTaskSimpleDie
        // =========================================================================

        // 0x00AC0380 | slot[0]
        void* __fastcall Hook_CTaskSimpleDie_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00ABCB90, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00ABDFD0 | slot[1]
        void* __fastcall Hook_CTaskSimpleDie_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00ABC4F0,
                mem,
                Field<uint32_t>(self, 0x14),
                Field<uint32_t>(self, 0x18),
                Field<float>(self, 0x20),
                Field<float>(self, 0x24),
                Field<float>(self, 0x2C),
                Field<float>(self, 0x30),
                Core::StaticRef<float>(0x00EBE0D8));
        }

        // 0x00ABC560 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleDie_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(212);
        }

        // 0x00ABCBB0 | slot[5]
        bool __fastcall Hook_CTaskSimpleDie_MakeAbortable(void* self, uintptr_t, void* ped, int32_t priority, void* event)
        {
            float blendDelta = Core::StaticRef<float>(0x00D886BC);
            bool aborted = false;
            if (priority == 2)
            {
                blendDelta = Core::StaticRef<float>(0x00EBE00C);
                aborted = true;
                Core::Hook::CallMethod<void>(0x008A92C0, ped, 0);
            }

            bool eventMatched = false;
            if (event)
            {
                const int32_t evType = CallVMethod<int32_t>(event, 1);
                if (evType == 0x0A || evType == 0x78)
                {
                    eventMatched = true;
                }
                else
                {
                    const int32_t evType2 = CallVMethod<int32_t>(event, 1);
                    if (evType2 == 9)
                        eventMatched = (Field<uint8_t>(event, 0x38) & 2u) != 0;
                    else if (CallVMethod<int32_t>(event, 1) == 0x7C)
                        eventMatched = Field<uint8_t>(event, 0x14) != 0;
                }
            }

            if (!eventMatched && !aborted)
                return false;

            Core::Hook::CallMethod<void>(0x008A07E0, ped, 1);
            Field<uint32_t>(ped, 0x26C) &= 0xFFFFEFFFu;
            Core::Hook::CallMethod<void>(0x00ABC580, self, blendDelta);
            Field<uint8_t>(self, 0x34) = 1;
            return true;
        }

        // 0x00ABC570 | slot[14]
        void* __fastcall Hook_CTaskSimpleDie_GetAnimBlendAssoc(void* self, uintptr_t)
        {
            return Field<void*>(self, 0x1C);
        }

        // 0x00ABE1D0 | slot[17]
        bool __fastcall Hook_CTaskSimpleDie_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if (Field<uint8_t>(self, 0x34) != 0)
            {
                Core::Hook::CallMethod<void>(0x008A92C0, ped, 1);
                Core::Hook::CallMethod<void>(0x00ABC580, self, Field<float>(self, 0x30));
                return true;
            }

            Field<uint8_t>(ped, 0x298) = 0x32;
            uint8_t* animAssoc = Field<uint8_t*>(self, 0x1C);
            if (animAssoc && Field<float>(animAssoc, 0x4C) > Field<float>(self, 0x2C))
            {
                uint8_t* pUnk6C = Field<uint8_t*>(ped, 0x6C);
                if (pUnk6C && Field<uint8_t>(pUnk6C, 0x0E) != 0)
                    return true;

                if ((Field<uint8_t>(ped, 0x26C) & 4u) == 0 &&
                    (Field<uint8_t>(ped, 0x26C) & 1u) != 0 &&
                    !Field<void*>(ped, 0xAC0) &&
                    (Field<uint8_t>(ped, 0x29C) & 4u) == 0)
                {
                    Core::Hook::CallMethod<void>(0x00ABC580, self, Field<float>(self, 0x30));
                    return true;
                }
            }

            Field<uint32_t>(ped, 0xBF0) |= 2u;
            if (!Field<void*>(self, 0x1C))
            {
                Core::Hook::CallMethod<void>(0x00ABCC80, self, ped);
                Core::Hook::CallMethod<void>(0x008A92C0, ped, 1);
                Field<uint32_t>(ped, 0xD4C) = Core::StaticRef<uint32_t>(0x011DDE74);
                if ((Field<uint8_t>(ped, 0x26C) & 4u) != 0)
                {
                    uint8_t* pUnk6C = Field<uint8_t*>(ped, 0x6C);
                    if (!pUnk6C || Field<uint8_t>(pUnk6C, 0x0E) == 0)
                        Field<uint32_t>(ped, 0x260) &= 0xEFFFFFFFu;
                }
            }

            uint32_t pedFlags = Field<uint32_t>(ped, 0x26C);
            if ((pedFlags & 4u) != 0)
            {
                uint8_t* veh = Field<uint8_t*>(ped, 0xB40);
                if (veh)
                {
                    pedFlags |= 0x1000u;
                    Field<uint32_t>(ped, 0x26C) = pedFlags;
                    if (Field<int32_t>(veh, 0x1354) != 2)
                    {
                        uint8_t* assoc = Field<uint8_t*>(self, 0x1C);
                        if (assoc && Field<int32_t>(assoc, 0x0C) == 0x185)
                        {
                            float eventTime = Core::StaticRef<float>(0x00D50398);
                            if (Field<int16_t>(assoc, 0x44) == 1 && Field<void*>(assoc, 0x40))
                            {
                                void* seq = Field<void*>(assoc, 0x40);
                                if (Core::Hook::CallMethod<void*>(0x0058ABB0, seq, 0x80, 0) &&
                                    Core::Hook::CallMethod<bool>(0x00A4C8F0, Field<void*>(self, 0x1C), 0x10, &eventTime, 0.0f, 1.0f) &&
                                    Field<float>(Field<uint8_t*>(self, 0x1C), 0x4C) > eventTime &&
                                    !Core::Hook::CallMethod<bool>(0x00454450, ped))
                                {
                                    Field<uint8_t>(Field<uint8_t*>(ped, 0xB40), 0xD89) = 1;
                                }
                            }
                        }
                    }
                }
            }
            return false;
        }

        // =========================================================================
        // CTaskSimpleDuck
        // =========================================================================

        // 0x00ABC3E0 | slot[0]
        void* __fastcall Hook_CTaskSimpleDuck_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00ABB910, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00ABC2B0 | slot[1]
        void* __fastcall Hook_CTaskSimpleDuck_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00ABB8D0,
                mem,
                static_cast<uint32_t>(Field<uint8_t>(self, 0x38)),
                Field<uint32_t>(self, 0x18),
                static_cast<int32_t>(Field<int16_t>(self, 0x1C)));
        }

        // 0x004D6590 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleDuck_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(415);
        }

        // 0x00ABB920 | slot[5]
        bool __fastcall Hook_CTaskSimpleDuck_MakeAbortable(void* self, uintptr_t, void* ped, int32_t priority, void* event)
        {
            if (priority == 2)
            {
                Core::Hook::CallMethod<void>(0x008A70C0, ped, 0, -1);
                return true;
            }
            if (priority == 1)
            {
                if (Field<int16_t>(self, 0x1C) > -1 && event && CallVMethod<int32_t>(event, 1) == 0x31 &&
                    Field<int32_t>(event, 0x10) == 0x137)
                {
                    CallVMethod<void>(event, 13);
                }
                Core::Hook::CallMethod<void>(0x008A70C0, ped, 0, -1);
                return true;
            }
            Field<uint8_t>(self, 0x2A) = 1;
            return false;
        }

        // 0x00ABBC00 | slot[17]
        bool __fastcall Hook_CTaskSimpleDuck_ProcessPed(void* self, uintptr_t, void* ped)
        {
            const uint32_t duration = Field<uint32_t>(self, 0x18);
            if (duration != 0)
            {
                const uint32_t now = Core::StaticRef<uint32_t>(0x011DDE74);
                if (now - Field<uint32_t>(self, 0x14) >= duration)
                    Field<uint8_t>(self, 0x29) = 1;
            }

            if (Field<uint8_t>(self, 0x29) == 0 && CallVMethod<float>(ped, 63) >= 1.0f)
            {
                Core::Hook::CallMethod<void>(0x008A70C0, ped, 1, -1);
                if (Field<uint8_t>(self, 0x2A) == 0)
                {
                    const uint32_t dur = Field<uint32_t>(self, 0x18);
                    if (dur > 0 && Core::StaticRef<uint32_t>(0x011DDE74) > Field<uint32_t>(self, 0x14) + dur)
                        Core::Hook::CallMethod<void>(0x00438870, self, ped, 0, 0);

                    if (Field<int16_t>(self, 0x1C) > 0)
                    {
                        const uint32_t dtMs = Core::Hook::Call<uint32_t>(0x00448330);
                        const int32_t rem = static_cast<int32_t>(Field<uint32_t>(self, 0x18) - dtMs);
                        Field<int16_t>(self, 0x1C) = static_cast<int16_t>(rem < 0 ? 0 : rem);
                    }
                }
                return false;
            }

            if (Field<uint8_t>(self, 0x2A) == 0 && (Field<uint8_t>(self, 0x0C) & 1u) == 0)
            {
                if (CallVMethod<bool>(self, 5, ped, 1, nullptr))
                    Field<uint32_t>(self, 0x0C) |= 2u;
            }
            Core::Hook::CallMethod<void>(0x008A70C0, ped, 0, -1);
            return true;
        }

        // =========================================================================
        // CTaskSimpleDuckToggle
        // =========================================================================

        // 0x00A25050 | slot[0]
        void* __fastcall Hook_CTaskSimpleDuckToggle_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00A1D7C0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00A21A20 | slot[1]
        void* __fastcall Hook_CTaskSimpleDuckToggle_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(0x00A1D790, mem, Field<int32_t>(self, 0x14));
        }

        // 0x00A1D7B0 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleDuckToggle_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(1306);
        }

        // 0x00A1D7D0 | slot[17]
        bool __fastcall Hook_CTaskSimpleDuckToggle_ProcessPed(void* self, uintptr_t, void* ped)
        {
            const int32_t mode = Field<int32_t>(self, 0x14);
            if (mode == 0 || mode == -1)
            {
                if (Core::Hook::CallMethod<bool>(0x0089C780, ped))
                {
                    Core::Hook::CallMethod<void>(0x008A70C0, ped, 0, -1);
                    return true;
                }
            }
            if (mode == 1 || mode == -1)
            {
                if (!Core::Hook::CallMethod<bool>(0x0089C780, ped))
                    Core::Hook::CallMethod<void>(0x008A70C0, ped, 1, -1);
            }
            return true;
        }

        // =========================================================================
        // CTaskSimpleHandsUp
        // =========================================================================

        // 0x004484A0 | slot[1]
        void* __fastcall Hook_CTaskSimpleHandsUp_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(0x00448460, mem, Field<uint32_t>(self, 0x2C));
        }

        // 0x00448450 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleHandsUp_GetTaskType(void* self, uintptr_t)
        {
            return static_cast<eTaskType>(Field<int32_t>(self, 0x3C));
        }

        // 0x00A62D50 | slot[17]
        bool __fastcall Hook_CTaskSimpleHandsUp_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if ((Field<uint8_t>(self, 0x18) & 1u) != 0)
                return true;

            if (Field<uint8_t>(self, 0x38) != 0)
            {
                if (Field<uint8_t>(self, 0x39) != 0)
                {
                    Field<uint32_t>(self, 0x30) = Core::StaticRef<uint32_t>(0x011DDE74);
                    Field<uint8_t>(self, 0x39) = 0;
                }

                if (static_cast<int32_t>(Field<int32_t>(self, 0x34) + Field<int32_t>(self, 0x30)) <=
                    Core::StaticRef<int32_t>(0x011DDE74))
                {
                    uint8_t animInfo[32] = {};
                    if (Core::Hook::CallMethod<bool>(
                            0x0092F400,
                            Core::StaticRef<void*>(0x01548F88),
                            Field<uint32_t>(self, 0x1C),
                            Field<uint32_t>(self, 0x20),
                            animInfo) &&
                        (Field<uint32_t>(animInfo, 4) & 0x40u) != 0)
                    {
                        uint8_t* assoc = Field<uint8_t*>(self, 0x14);
                        if (assoc)
                        {
                            uint32_t f = Field<uint32_t>(assoc, 4);
                            if (((f >> 6) & 1u) != 0)
                                Field<uint32_t>(assoc, 4) = f & 0xFFFFFFBFu;
                        }
                        return false;
                    }

                    if ((Field<uint8_t>(self, 0x0C) & 1u) == 0)
                    {
                        if (CallVMethod<bool>(self, 5, ped, 0, nullptr))
                            Field<uint32_t>(self, 0x0C) |= 2u;
                    }
                }
            }

            if (!Field<void*>(self, 0x14))
            {
                if (!Core::Hook::CallMethod<void*>(
                        0x009EBE90,
                        Field<void*>(ped, 0x78),
                        Field<uint32_t>(self, 0x1C),
                        Field<uint32_t>(self, 0x20)))
                {
                    Field<uint32_t>(self, 0x30) = Core::StaticRef<uint32_t>(0x011DDE74);
                    Field<uint32_t>(self, 0x34) = Field<uint32_t>(self, 0x2C);
                    Field<uint8_t>(self, 0x38) = 1;
                    Core::Hook::CallMethod<void>(0x00A62670, self, ped);
                }
            }

            return (Field<uint8_t>(self, 0x18) & 1u) != 0;
        }

        // =========================================================================
        // CTaskSimpleHitFromBack / Front / Left / Right / Wall
        // =========================================================================

        // 0x00AAB5C0 | CTaskSimpleHitFromBack::slot[1]
        void* __fastcall Hook_CTaskSimpleHitFromBack_Clone(void* /*self*/, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            Core::Hook::CallMethod<void*>(
                0x00A623C0,
                mem,
                0x2D,
                0xC2,
                Core::StaticRef<float>(0x00DCB2A0),
                0x193,
                "HitFromBack",
                0,
                1.0f,
                0.0f);
            SetVTable(mem, CTaskSimpleHitFromBack::VTABLE);
            return mem;
        }

        // 0x00ABDEB0 | CTaskSimpleHitFromFront::slot[1]
        void* __fastcall Hook_CTaskSimpleHitFromFront_Clone(void* /*self*/, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            Core::Hook::CallMethod<void*>(
                0x00A623C0,
                mem,
                0x2D,
                0xC1,
                Core::StaticRef<float>(0x00DCB2A0),
                0x194,
                "HitFromFront",
                0,
                1.0f,
                0.0f);
            SetVTable(mem, CTaskSimpleHitFromFront::VTABLE);
            return mem;
        }

        // 0x00ABDF10 | CTaskSimpleHitFromLeft::slot[1]
        void* __fastcall Hook_CTaskSimpleHitFromLeft_Clone(void* /*self*/, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            Core::Hook::CallMethod<void*>(
                0x00A623C0,
                mem,
                0x2D,
                0xC3,
                Core::StaticRef<float>(0x00DCB2A0),
                0x195,
                "HitFromLeft",
                0,
                1.0f,
                0.0f);
            SetVTable(mem, CTaskSimpleHitFromLeft::VTABLE);
            return mem;
        }

        // 0x00ABDF70 | CTaskSimpleHitFromRight::slot[1]
        void* __fastcall Hook_CTaskSimpleHitFromRight_Clone(void* /*self*/, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            Core::Hook::CallMethod<void*>(
                0x00A623C0,
                mem,
                0x2D,
                0xC4,
                Core::StaticRef<float>(0x00DCB2A0),
                0x196,
                "HitFromRight",
                0,
                1.0f,
                0.0f);
            SetVTable(mem, CTaskSimpleHitFromRight::VTABLE);
            return mem;
        }

        // 0x009F38D0 | CTaskSimpleHitWall::slot[1]
        void* __fastcall Hook_CTaskSimpleHitWall_Clone(void* /*self*/, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            Core::Hook::CallMethod<void*>(
                0x00A623C0,
                mem,
                0,
                1,
                Core::StaticRef<float>(0x00DCB2A0),
                0x19B,
                "HitWall",
                0,
                1.0f,
                0.0f);
            SetVTable(mem, CTaskSimpleHitWall::VTABLE);
            return mem;
        }

        // =========================================================================
        // CTaskSimpleHitHead
        // =========================================================================

        // 0x00AAC2C0 | slot[0]
        void* __fastcall Hook_CTaskSimpleHitHead_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00AAA760, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00AAB620 | slot[1]
        void* __fastcall Hook_CTaskSimpleHitHead_Clone(void* /*self*/, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(0x00AAA730, mem);
        }

        // 0x00AAA750 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleHitHead_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(500);
        }

        // 0x00AAA790 | slot[5]
        bool __fastcall Hook_CTaskSimpleHitHead_MakeAbortable(void* self, uintptr_t, void* /*ped*/, int32_t priority, void* /*event*/)
        {
            void* animAssoc = Field<void*>(self, 0x18);
            if (priority != 1 && priority != 2)
            {
                if (animAssoc)
                    Core::Hook::CallMethod<void>(0x00A4DBC0, animAssoc, Core::StaticRef<float>(0x00D886BC));
                return false;
            }

            if (animAssoc)
            {
                Core::Hook::CallMethod<void>(0x00A4DBC0, animAssoc, Core::StaticRef<float>(0x00D886BC));
                Core::Hook::CallMethod<void>(0x00A4C350, Field<void*>(self, 0x18), self);
                Field<void*>(self, 0x18) = nullptr;
            }
            Field<uint8_t>(self, 0x14) = 1;
            return true;
        }

        // 0x00AAB7E0 | slot[17]
        bool __fastcall Hook_CTaskSimpleHitHead_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if (Field<uint8_t>(self, 0x14) != 0)
                return true;
            if (!Field<void*>(self, 0x18))
                Core::Hook::CallMethod<void>(0x00AAAC00, self, ped);
            return Field<uint8_t>(self, 0x14) != 0;
        }

        // =========================================================================
        // CTaskSimpleIK (standalone non-CTask)
        // =========================================================================

        // 0x009543F0 | slot[0]
        void* __fastcall Hook_CTaskSimpleIK_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x0094EA50, self);
            if ((flags & 1u) != 0)
                Core::Hook::Call<void>(0x005B1C10, self);
            return self;
        }

        // 0x00957250 | slot[1]
        bool __fastcall Hook_CTaskSimpleIK_Process(void* self, uintptr_t, void* ped)
        {
            if ((Field<uint8_t>(self, 0x5C) & 1u) == 0)
                CallVMethod<void>(self, 2, ped);

            uint32_t ikFlags = Field<uint32_t>(self, 0x5C);
            if ((ikFlags & 2u) != 0 && !Field<void*>(self, 0x14))
            {
                Field<uint32_t>(self, 0x5C) = ikFlags & 0xFFFFFFFDu;
                Field<int32_t>(self, 0x2C) = -1;
                Core::Hook::CallMethod<void>(0x0094EAA0, self, Field<int32_t>(self, 0x28));
            }

            if (Field<uint8_t>(ped, 0x210) != 0)
                Core::Hook::CallMethod<void>(0x0094EAA0, self, Field<int32_t>(self, 0x28));

            if ((Field<uint32_t>(ped, 0x29C) & 0x300000u) != 0)
                Core::Hook::CallMethod<void>(0x0094EAA0, self, Field<int32_t>(self, 0x28));

            if ((Field<uint32_t>(ped, 0x29C) & 0xC00000u) != 0 && (Field<uint8_t>(self, 0x58) & 0x20u) == 0)
                Core::Hook::CallMethod<void>(0x0094EAA0, self, Field<int32_t>(self, 0x28));

            if (Core::Hook::CallMethod<int32_t>(0x009EBFF0, Field<void*>(ped, 0x78), 0x14000000, 1) != 0)
                Core::Hook::CallMethod<void>(0x0094EAA0, self, Field<int32_t>(self, 0x28));

            if (Field<uint8_t>(ped, 0x218) == 0 && Field<uint8_t>(ped, 0x219) != 0)
            {
                const int32_t idx = Core::StaticRef<int32_t>(0x00F1CC68);
                if (idx != -1)
                {
                    auto** playerArray = &Core::StaticRef<uint8_t*>(0x011A7008);
                    uint8_t* pInfo = playerArray[idx];
                    if (pInfo && Field<int32_t>(pInfo, 0x4BC) == 0)
                    {
                        if ((Field<uint8_t>(ped, 0x26C) & 4u) != 0)
                        {
                            uint8_t* veh = Field<uint8_t*>(ped, 0xB40);
                            if (veh && Field<int32_t>(veh, 0x1354) == 1 && (Field<uint32_t>(self, 0x58) & 0x400u) == 0)
                                Core::Hook::CallMethod<void>(0x0094EAA0, self, Field<int32_t>(self, 0x28));
                        }

                        uint8_t* taskMgr = Field<uint8_t*>(ped, 0x224) + 0x2E0;
                        if (Core::Hook::CallMethod<bool>(0x00426910, taskMgr, 0x410, 0) ||
                            Core::Hook::CallMethod<bool>(0x00426910, taskMgr, 0x2E4, 0))
                        {
                            Core::Hook::CallMethod<void>(0x0094EAA0, self, Field<int32_t>(self, 0x28));
                        }
                    }
                }
            }

            const int32_t dtMs = static_cast<int32_t>(
                Core::StaticRef<float>(0x011DDE7C) * Core::StaticRef<float>(0x00DAF864));

            const float denom = ((Field<uint8_t>(self, 0x5C) & 8u) != 0)
                ? static_cast<float>(Field<int32_t>(self, 0x28))
                : static_cast<float>(Field<int32_t>(self, 0x24));

            const float deltaWeight = static_cast<float>(dtMs) / denom;
            const float one = Core::StaticRef<float>(0x00D50398);
            float weight = Field<float>(self, 0x50);
            if (Field<float>(self, 0x54) == one)
                weight += deltaWeight;
            else
                weight -= deltaWeight;

            if (weight < 0.0f)
                weight = 0.0f;
            else if (weight > one)
                weight = one;

            Field<float>(self, 0x50) = weight;
            const int32_t duration = Field<int32_t>(self, 0x20);
            if (duration != -1)
            {
                if (weight == 0.0f)
                {
                    CallVMethod<void>(self, 3, ped);
                    return true;
                }
                if (weight == one)
                {
                    const int32_t rem = duration - dtMs;
                    Field<int32_t>(self, 0x20) = rem;
                    if (0.0f > static_cast<float>(rem))
                        Core::Hook::CallMethod<void>(0x0094EAA0, self, Field<int32_t>(self, 0x28));
                }
            }

            Core::Hook::CallMethod<void>(0x00954410, self);
            return false;
        }

        // 0x00957230 | slot[2]
        void __fastcall Hook_CTaskSimpleIK_Init(void* self, uintptr_t, void* /*ped*/)
        {
            Field<uint32_t>(self, 0x5C) |= 1u;
            Core::Hook::CallMethod<void>(0x00954410, self);
            Core::Hook::CallMethod<void>(0x0094EA80, self, Field<uint32_t>(self, 0x24));
        }

        // 0x0094EA70 | slot[3]
        void __fastcall Hook_CTaskSimpleIK_Reset(void* self, uintptr_t, void* /*ped*/)
        {
            Field<uint32_t>(self, 0x5C) &= 0xFFFFFFFEu;
            Field<float>(self, 0x50) = 0.0f;
        }

        // =========================================================================
        // CTaskSimpleInjuredOnGroundTransition
        // =========================================================================

        // 0x00AC0720 | slot[0]
        void* __fastcall Hook_CTaskSimpleInjuredOnGroundTransition_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00ABC6B0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00ABE050 | slot[1]
        void* __fastcall Hook_CTaskSimpleInjuredOnGroundTransition_Clone(void* /*self*/, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(0x00ABC690, mem);
        }

        // 0x004D37D0 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleInjuredOnGroundTransition_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(295);
        }

        // 0x00A787C0 | slot[5]
        bool __fastcall Hook_CTaskSimpleInjuredOnGroundTransition_MakeAbortable(void* self, uintptr_t, void* /*ped*/, int32_t /*priority*/, void* /*event*/)
        {
            Core::Hook::CallMethod<void>(0x00A28750, self);
            return true;
        }

        // 0x00AC0750 | slot[17]
        bool __fastcall Hook_CTaskSimpleInjuredOnGroundTransition_ProcessPed(void* self, uintptr_t, void* ped)
        {
            uint8_t* animAssoc = Field<uint8_t*>(self, 0x10);
            if (animAssoc)
            {
                if (Field<int32_t>(self, 0x18) == 4 &&
                    Field<float>(animAssoc, 0x58) >= Core::StaticRef<float>(0x00D50398))
                {
                    Core::Hook::CallMethod<void>(0x00A28710, self, Core::StaticRef<float>(0x00EBE0FC));
                    return true;
                }
                return false;
            }

            int32_t animId = 0xA8;
            int32_t groupId = 0x2B;
            if (Field<int32_t>(self, 0x14) != -1)
                return true;

            const int32_t state = Field<int32_t>(self, 0x18);
            if (state == 1)
            {
                animId = 0xA7;
                Core::Hook::CallMethod<void>(0x00A28910, self, ped, 0x2B, 0xA7, Core::StaticRef<float>(0x00D5829C), 1);
                Field<int32_t>(self, 0x14) = 0xA8;
                Field<int32_t>(self, 0x18) = 3;
                return false;
            }
            if (state == 2)
            {
                animId = 0xA9;
                Core::Hook::CallMethod<void>(0x00A28910, self, ped, 0x2B, 0xA9, Core::StaticRef<float>(0x00D5829C), 1);
                Field<int32_t>(self, 0x18) = 3;
                Field<int32_t>(self, 0x14) = 0xAA;
                return false;
            }

            alignas(16) float mat[16] = {};
            const float one = Core::StaticRef<float>(0x00D50398);
            mat[0] = one;
            mat[5] = one;
            mat[10] = one;

            bool useMatrixAnim = false;
            if ((Field<uint8_t>(ped, 0xF4) & 0x40u) != 0)
            {
                uint8_t atArr[8] = {};
                const uint32_t animIds[4] = { 0xA7, 0xA8, 0xAA, 0x5D };
                const uint32_t grpIds[4] = { 0x2B, 0x2B, 0x2B, 0x03 };
                for (int i = 0; i < 4; ++i)
                {
                    void* clip = Core::Hook::Call<void*>(0x0092F8D0, grpIds[i], animIds[i], 0);
                    void** slot = Core::Hook::CallMethod<void**>(0x00ABDDF0, atArr, 0x10);
                    *slot = clip;
                }

                float f1 = 0.0f;
                float f2 = 0.0f;
                if (Field<uint16_t>(atArr, 4) > 0)
                {
                    void* helperObj = Core::Hook::CallMethod<void*>(0x00447A20, ped);
                    Core::Hook::Call<void>(0x00930290, helperObj, atArr, &groupId, &animId, &f1, &f2, mat);
                }
                if (Field<uint16_t>(atArr, 6) != 0)
                    Core::Hook::Call<void>(0x005B1C10, Field<void*>(atArr, 0));

                if (mat[12] != 0.0f || mat[13] != 0.0f || mat[14] != 0.0f)
                {
                    uint8_t* pedPos = Field<uint8_t*>(ped, 0x20) + 0x30;
                    if (Core::Hook::CallMethod<bool>(0x004D9080, pedPos))
                    {
                        mat[12] = Field<float>(pedPos, 0x00);
                        mat[13] = Field<float>(pedPos, 0x04);
                        mat[14] = Field<float>(pedPos, 0x08);
                        mat[15] = Field<float>(pedPos, 0x0C);

                        Core::Hook::CallMethod<void>(
                            0x00A28960,
                            self,
                            ped,
                            groupId,
                            animId,
                            Core::StaticRef<float>(0x00D5829C),
                            mat,
                            1);

                        if (Field<int32_t>(Field<uint8_t*>(self, 0x10), 8) != 3)
                            Core::Hook::CallMethod<void>(0x009ED0E0, Field<void*>(ped, 0x78), 3, Core::StaticRef<float>(0x00EBE00C));
                        useMatrixAnim = true;
                    }
                }
            }

            if (!useMatrixAnim)
            {
                Core::Hook::CallMethod<void>(0x009ED0E0, Field<void*>(ped, 0x78), 3, Core::StaticRef<float>(0x00EBE008));
                Core::Hook::CallMethod<void>(
                    0x00A28910,
                    self,
                    ped,
                    groupId,
                    animId,
                    Core::StaticRef<float>(0x00D5829C),
                    1);
                if (Field<int32_t>(Field<uint8_t*>(self, 0x10), 8) != 3)
                    Core::Hook::CallMethod<void>(0x009ED0E0, Field<void*>(ped, 0x78), 3, Core::StaticRef<float>(0x00EBE008));
            }

            if (animId == 0xA8 || animId == 0xAA)
            {
                Field<int32_t>(self, 0x18) = 4;
                Field<int32_t>(self, 0x14) = animId;
            }
            else if (groupId == 3 || groupId == 4)
            {
                Field<int32_t>(self, 0x18) = 1;
            }
            else
            {
                Field<int32_t>(self, 0x18) = 3;
                if (animId == 0xA7)
                    Field<int32_t>(self, 0x14) = 0xA8;
                else if (animId == 0xA9)
                    Field<int32_t>(self, 0x14) = 0xAA;
            }
            return false;
        }

        // =========================================================================
        // CTaskSimpleLeaveGroup
        // =========================================================================

        // 0x00B8EB40 | slot[0]
        void* __fastcall Hook_CTaskSimpleLeaveGroup_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            SetVTable(self, CTaskSimpleLeaveGroup::VTABLE);
            Core::Hook::CallMethod<void>(0x00A28AE0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00B867D0 | slot[1]
        void* __fastcall Hook_CTaskSimpleLeaveGroup_Clone(void* /*self*/, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            Core::Hook::CallMethod<void>(0x00A28AD0, mem);
            SetVTable(mem, CTaskSimpleLeaveGroup::VTABLE);
            return mem;
        }

        // 0x004D0910 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleLeaveGroup_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(200);
        }

        // 0x00A1F900 | slot[17]
        bool __fastcall Hook_CTaskSimpleLeaveGroup_ProcessPed(void* /*self*/, uintptr_t, void* ped)
        {
            uint8_t* pedGroup = Core::Hook::CallMethod<uint8_t*>(0x0089DD80, ped);
            if (pedGroup)
            {
                uint8_t* groupMembers = pedGroup + 8;
                if (!Core::Hook::CallMethod<bool>(0x00A66C20, groupMembers, ped))
                {
                    Core::Hook::CallMethod<void>(0x00A67680, groupMembers, ped, 1);
                    Core::Hook::CallMethod<void>(0x00A67D70, pedGroup);
                }
            }
            return true;
        }

        // =========================================================================
        // CTaskSimpleLoadAnimPlayAnim
        // =========================================================================

        // 0x00A90560 | slot[0]
        void* __fastcall Hook_CTaskSimpleLoadAnimPlayAnim_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00A779D0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00A80800 | slot[1]
        void* __fastcall Hook_CTaskSimpleLoadAnimPlayAnim_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(0x00A77990, mem, Field<uint32_t>(self, 0x24), Field<uint32_t>(self, 0x28));
        }

        // 0x007BF3C0 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleLoadAnimPlayAnim_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(1056);
        }

        // 0x00A779F0 | slot[5]
        bool __fastcall Hook_CTaskSimpleLoadAnimPlayAnim_MakeAbortable(void* self, uintptr_t, void* /*ped*/, int32_t /*priority*/, void* /*event*/)
        {
            Core::Hook::CallMethod<bool>(0x008DA340, PtrAt(self, 0x18), -1);
            Core::Hook::CallMethod<void>(0x00A28710, self, Core::StaticRef<float>(0x00D886BC));
            Field<int32_t>(self, 0x14) = 0;
            return true;
        }

        // 0x00A77A20 | slot[17]
        bool __fastcall Hook_CTaskSimpleLoadAnimPlayAnim_ProcessPed(void* self, uintptr_t, void* ped)
        {
            int32_t prevState = 0;
            do
            {
                prevState = Field<int32_t>(self, 0x14);
                switch (prevState)
                {
                case 0:
                    Field<int32_t>(self, 0x14) = 1;
                    break;
                case 1:
                    if (Core::Hook::CallMethod<bool>(0x008DA340, PtrAt(self, 0x18), Field<int32_t>(self, 0x24)))
                    {
                        Core::Hook::CallMethod<void>(
                            0x00A28910,
                            self,
                            ped,
                            Field<int32_t>(self, 0x24),
                            Field<int32_t>(self, 0x28),
                            Core::StaticRef<float>(0x00DCB2A0),
                            1);
                        Field<int32_t>(self, 0x14) = 2;
                    }
                    break;
                case 2:
                    if (!Field<void*>(self, 0x10))
                        Field<int32_t>(self, 0x14) = 3;
                    break;
                case 3:
                    Core::Hook::CallMethod<bool>(0x008DA340, PtrAt(self, 0x18), -1);
                    Core::Hook::CallMethod<void>(0x00A28750, self);
                    return true;
                default:
                    break;
                }
            } while (prevState != Field<int32_t>(self, 0x14));

            return false;
        }

        // =========================================================================
        // CTaskSimpleNM (base) & Shared NM Slots
        // =========================================================================

        // 0x00C66890 | CTaskSimpleNM::slot[0]
        void* __fastcall Hook_CTaskSimpleNM_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00C58960, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00C5E6E0 | CTaskSimpleNM::slot[5] (shared by NMRelax..NMSit via thunk 0x00C63A10)
        bool __fastcall Hook_CTaskSimpleNM_MakeAbortable(void* self, uintptr_t, void* ped, int32_t priority, void* event)
        {
            if (priority == 2)
            {
                if (!event || !CallVMethod<bool>(event, 6))
                    Core::Hook::CallMethod<void>(0x008A6910, ped, 1, 1, 1);
                Core::Hook::CallMethod<void>(0x0089C8B0, ped, -1);
                Field<uint8_t>(self, 0x14) |= 1u;
                return true;
            }

            bool abortable = false;
            if (event && CallVMethod<int32_t>(event, 1) == 0x78)
            {
                void* subTask = Field<void*>(event, 0x10);
                if (subTask)
                {
                    if (CallVMethod<int32_t>(subTask, 3) == 0x845 || IsNMTaskObject(subTask))
                        abortable = true;
                }
            }
            else
            {
                uint8_t* intel = Field<uint8_t*>(ped, 0x224);
                void* checkPtr = Field<void*>(CallVMethod<void*>(intel, 8), 8);
                if (!checkPtr)
                {
                    uint8_t* intel2 = Field<uint8_t*>(ped, 0x224);
                    checkPtr = Field<void*>(CallVMethod<void*>(intel2, 8), 0x0C);
                }
                if (checkPtr && Core::Hook::Call<bool>(0x00C58E00, checkPtr))
                    abortable = true;
            }

            if (abortable)
            {
                Field<uint8_t>(self, 0x14) |= 1u;
                return true;
            }
            return false;
        }

        // 0x00C58970 | CTaskSimpleNM*::slot[13]
        bool __fastcall Hook_CTaskSimpleNM_HandleRagdollImpact(void* self, uintptr_t, void* ped, void* /*arg*/)
        {
            if (Field<uint8_t>(ped, 0x219) == 0)
                return false;

            uint8_t* physBase = Field<uint8_t*>(ped, 0x228);
            if (!physBase)
                return false;
            uint8_t* physInfo = physBase + 0x60;
            if ((Field<uint32_t>(physInfo, 0x3D0) & 0x4000u) == 0)
                return false;

            void* pad = Core::Hook::CallMethod<void*>(0x009BE5D0, ped);
            const int32_t rawX = Core::Hook::Call<int32_t>(0x00834730, Core::Hook::CallMethod<int32_t>(0x00839030, pad));
            float dirX = static_cast<float>(rawX);
            const int32_t rawY = Core::Hook::Call<int32_t>(0x00834730, Core::Hook::CallMethod<int32_t>(0x00839060, pad));
            float dirY = Core::StaticRef<float>(0x00EBDED0) - static_cast<float>(rawY);

            uint8_t* physNow = Field<uint8_t*>(ped, 0x228);
            uint8_t* physCheck = physNow ? (physNow + 0x60) : nullptr;
            const uint8_t hasTurnFlag = static_cast<uint8_t>((Field<uint32_t>(physCheck, 0x3D0) >> 0xE) & 1u);

            if ((dirY * dirY + dirX * dirX) <= 0.0f)
            {
                if (!physCheck || (Field<uint32_t>(physCheck, 0x3D0) & 0x4000u) == 0)
                    return false;

                int32_t randCountdown = Core::StaticRef<int32_t>(0x016E6404);
                if (randCountdown <= 0)
                {
                    Core::StaticRef<float>(0x016E6400) = Core::Hook::Call<float>(
                        0x00438960,
                        Core::StaticRef<float>(0x00EBE008),
                        Core::StaticRef<float>(0x00D5829C));
                    Core::StaticRef<float>(0x016E63FC) = Core::Hook::Call<float>(
                        0x00438960,
                        Core::StaticRef<float>(0x00D84CB0),
                        Core::StaticRef<float>(0x00EBE160));
                    randCountdown = Core::Hook::Call<int32_t>(0x00401950, 0x0A, 0x78);
                }
                dirX = Core::StaticRef<float>(0x016E6400);
                dirY = Core::StaticRef<float>(0x016E63FC);
                Core::StaticRef<int32_t>(0x016E6404) = randCountdown - 1;
            }

            const float negDirX = Core::StaticRef<float>(0x00EBDED0) - dirX;
            const float rawAngle = static_cast<float>(std::atan2(static_cast<double>(negDirX), static_cast<double>(dirY)));
            const float normAngle = Core::Hook::Call<float>(0x00A4E400, rawAngle + Core::StaticRef<float>(0x011DC540));

            const float sinVal = static_cast<float>(std::sin(static_cast<double>(normAngle)));
            const float cosVal = static_cast<float>(std::cos(static_cast<double>(normAngle)));

            float force[3] = {
                Core::StaticRef<float>(0x00EBDED0) - sinVal,
                cosVal,
                0.0f
            };
            const float lookScale = Core::StaticRef<float>(0x00DCD0EC);
            float lookOffset[3] = {
                force[0] * lookScale,
                force[1] * lookScale,
                0.0f
            };

            void* archetype = Core::Hook::CallMethod<void*>(0x009E86F0, ped);
            const float archMass = CallVMethod<float>(archetype, 9);
            const float impulseScale = CallVMethod<float>(self, 25);
            const float forceMag = std::sqrt(dirY * dirY + dirX * dirX) * impulseScale * archMass;

            force[0] *= forceMag;
            force[1] *= forceMag;
            force[2] *= forceMag;

            float outPos[3] = {};
            Core::Hook::CallMethod<void>(0x008A4C40, ped, outPos, 0);
            uint8_t* pedPos = Field<uint8_t*>(ped, 0x20) + 0x30;
            outPos[0] -= Field<float>(pedPos, 0x00);
            outPos[1] -= Field<float>(pedPos, 0x04);
            outPos[2] -= Field<float>(pedPos, 0x08);
            Core::Hook::CallMethod<void>(0x00A47B80, ped, force, outPos, 0);

            if (hasTurnFlag != 0)
            {
                uint8_t* pos = Field<uint8_t*>(ped, 0x20) + 0x30;
                lookOffset[0] += Field<float>(pos, 0x00);
                lookOffset[1] += Field<float>(pos, 0x04);
                lookOffset[2] = Field<float>(pos, 0x08);

                alignas(16) uint8_t msgParams[0xCD0] = {};
                Core::Hook::CallMethod<void>(0x005D3060, msgParams);
                Core::Hook::CallMethod<void>(0x005D3390, msgParams, Core::StaticRef<const char*>(0x00F405D4), 1);
                Core::Hook::CallMethod<void>(0x005D3390, msgParams, Core::StaticRef<const char*>(0x00F40590), 1);
                Core::Hook::CallMethod<void>(
                    0x005D34D0,
                    msgParams,
                    Core::StaticRef<const char*>(0x00F40594),
                    lookOffset[0],
                    lookOffset[1],
                    lookOffset[2]);
                Core::Hook::CallMethod<void>(
                    0x005D36C0,
                    Field<void*>(ped, 0x7C4),
                    Core::StaticRef<const char*>(0x00F40574),
                    msgParams);
                Core::Hook::CallMethod<void>(0x005D3090, msgParams);
            }

            return true;
        }

        // 0x00C5E870 | CTaskSimpleNM*::slot[17]
        bool __fastcall Hook_CTaskSimpleNM_ProcessPed(void* self, uintptr_t, void* ped)
        {
            void* nmObj = Field<void*>(ped, 0x7C4);
            if (CallVMethod<int32_t>(nmObj, 20) == -1)
                Field<uint8_t>(self, 0x14) |= 2u;

            if ((Field<uint8_t>(self, 0x14) & 7u) != 0)
                return true;

            Field<uint32_t>(ped, 0x7CC) = Core::StaticRef<uint32_t>(0x011DDE74);
            if (!Field<void*>(self, 0x24))
            {
                Core::Hook::CallMethod<void>(0x00C58DF0, self);
                if (CallVMethod<int32_t>(self, 3) != 0x840)
                {
                    alignas(16) uint8_t msgParams[0xCD0] = {};
                    Core::Hook::CallMethod<void>(0x005D3060, msgParams);
                    Core::Hook::CallMethod<void>(
                        0x005D36C0,
                        Field<void*>(ped, 0x7C4),
                        Core::StaticRef<const char*>(0x00F40438),
                        msgParams);
                    Core::Hook::CallMethod<void>(0x005D3090, msgParams);
                }
                CallVMethod<void>(self, 26, ped);
                return false;
            }

            CallVMethod<void>(self, 27, ped);
            if (!CallVMethod<bool>(self, 28, ped))
                Field<uint32_t>(ped, 0x29C) |= 0x2000u;
            return false;
        }

        // 0x00C59340 | CTaskSimpleNMBrace / CTaskSimpleNMShot::slot[21]
        void __fastcall Hook_CTaskSimpleNMBraceShot_Slot21(void* self, uintptr_t, void* /*ped*/, void* /*msg*/)
        {
            const uint32_t startTime = Field<uint16_t>(self, 0x20) + Field<uint32_t>(self, 0x24);
            if (Core::StaticRef<uint32_t>(0x011DDE74) > startTime)
            {
                Field<uint8_t>(self, 0x14) |= 4u;
                uint32_t val = Field<uint32_t>(self, 0x1C);
                Field<uint32_t>(self, 0x1C) = (val & 0xFF000000u) | 0x00084504u;
            }
        }

        // 0x00C59370 | CTaskSimpleNMBrace / CTaskSimpleNMFlinch / CTaskSimpleNMHighFall::slot[23]
        void __fastcall Hook_CTaskSimpleNM_Slot23CheckBalance(void* self, uintptr_t, void* ped, void* msg)
        {
            const uint32_t startTime = Field<uint16_t>(self, 0x20) + Field<uint32_t>(self, 0x24);
            if (Core::StaticRef<uint32_t>(0x011DDE74) > startTime)
            {
                if (Core::Hook::CallMethod<bool>(0x00C58D20, self, ped, msg))
                {
                    Field<uint8_t>(self, 0x14) |= 4u;
                    uint32_t val = Field<uint32_t>(self, 0x1C);
                    Field<uint32_t>(self, 0x1C) = (val & 0xFF000000u) | 0x00084504u;
                }
            }
        }

        // 0x00C5D610 | CTaskSimpleNMFlinch / CTaskSimpleNMHighFall::slot[24]
        bool __fastcall Hook_CTaskSimpleNM40_Slot24(void* self, uintptr_t)
        {
            return Field<uint8_t>(self, 0x40) != 0;
        }

        // =========================================================================
        // CTaskSimpleNMBalance
        // =========================================================================

        // 0x00C669E0 | slot[0]
        void* __fastcall Hook_CTaskSimpleNMBalance_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00C5ABD0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00C66110 | slot[1]
        void* __fastcall Hook_CTaskSimpleNMBalance_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            void* cloned = nullptr;
            if (mem)
            {
                cloned = Core::Hook::CallMethod<void*>(
                    0x00C61B20,
                    mem,
                    static_cast<uint32_t>(Field<uint16_t>(self, 0x20)),
                    static_cast<uint32_t>(Field<uint16_t>(self, 0x22)),
                    Field<uint32_t>(self, 0x28),
                    0,
                    PtrAt(self, 0x30),
                    Field<float>(self, 0x50),
                    PtrAt(self, 0x60),
                    Field<uint32_t>(self, 0xE0));
            }
            if (!cloned)
                return nullptr;

            Field<float>(cloned, 0x40) = Field<float>(self, 0x40);
            Field<float>(cloned, 0x44) = Field<float>(self, 0x44);
            Field<float>(cloned, 0x48) = Field<float>(self, 0x48);
            Field<float>(cloned, 0x4C) = Field<float>(self, 0x4C);
            Field<uint8_t>(cloned, 0x57) = Field<uint8_t>(self, 0x57);
            return cloned;
        }

        // 0x00976260 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleNMBalance_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(2109);
        }

        // 0x00C61BD0 | slot[20]
        void __fastcall Hook_CTaskSimpleNMBalance_Slot20(void* self, uintptr_t, void* ped, void* msg)
        {
            if (std::strncmp("balance", PtrAt(msg, 0x0C) ? reinterpret_cast<const char*>(PtrAt(msg, 0x0C)) : "", 7) != 0)
            {
                Core::Hook::CallMethod<void>(0x00C57BC0, PtrAt(self, 0x60), ped, msg);
                return;
            }

            uint32_t flags = Field<uint32_t>(self, 0xC0);
            Field<uint32_t>(self, 0xC0) = (flags & 0xFFF3FFFFu) | 0x30000u;

            if (Field<uint8_t>(self, 0x54) == 0)
            {
                alignas(16) uint8_t probeBuf[0x60] = {};
                Core::Hook::CallMethod<void>(0x00425360, probeBuf);

                alignas(16) uint8_t matBuf[0x40] = {};
                Core::Hook::CallMethod<void>(0x00441ED0, matBuf, Field<void*>(ped, 0x20));
                Core::Hook::CallMethod<void>(0x008A4F50, ped, matBuf, 0x0A);

                const float zEnd = Field<float>(matBuf, 0x38) - Core::StaticRef<float>(0x00EBDFB4);
                if (Core::Hook::Call<bool>(0x00991E90, matBuf + 0x30, zEnd, 0, probeBuf, 6, 4) &&
                    ((Field<uint32_t>(probeBuf, 0x48) >> 0x18) & 1u) != 0)
                {
                    alignas(16) uint8_t msgParams[0xCD0] = {};
                    Core::Hook::CallMethod<void>(0x005D3060, msgParams);
                    Core::Hook::CallMethod<void>(0x005D3390, msgParams, Core::StaticRef<const char*>(0x00F40440), 1);
                    Core::Hook::CallMethod<void>(
                        0x005D36C0,
                        Field<void*>(ped, 0x7C4),
                        Core::StaticRef<const char*>(0x00F40870),
                        msgParams);
                    Field<uint8_t>(self, 0x55) = 1;
                    Core::Hook::CallMethod<void>(0x005D3090, msgParams);
                }

                uint8_t* modelInfo = Field<uint8_t*>(ped, 0x21C);
                if (Field<int32_t>(modelInfo, 0x12C) == 2)
                {
                    uint8_t* veh = Field<uint8_t*>(self, 0x28);
                    if (veh && (Field<uint32_t>(veh, 0x28) & 0x3C0u) == 0xC0u && Field<uint8_t>(veh, 0x219) != 0)
                    {
                        if (Core::Hook::CallMethod<int32_t>(0x004389F0, veh) < 1)
                        {
                            const int32_t rnd = Core::Hook::Call<int32_t>(0x00401950, 0x3E8, 0xBB8);
                            Core::Hook::CallMethod<void>(0x009BEEF0, veh, 1, rnd);
                        }
                    }
                }

                Field<uint32_t>(ped, 0x2A0) |= 0x40000u;
                Field<uint8_t>(self, 0x54) = 1;
            }

            Core::Hook::CallMethod<void>(0x00C57BC0, PtrAt(self, 0x60), ped, msg);
        }

        // 0x00C61D70 | slot[21]
        void __fastcall Hook_CTaskSimpleNMBalance_Slot21(void* self, uintptr_t, void* ped, void* msg)
        {
            if (std::strncmp("balance", reinterpret_cast<const char*>(PtrAt(msg, 0x0C)), 7) == 0)
            {
                const uint32_t startTime = Field<uint16_t>(self, 0x20) + Field<uint32_t>(self, 0x24);
                if (Core::StaticRef<uint32_t>(0x011DDE74) > startTime)
                {
                    Field<uint8_t>(self, 0x14) |= 4u;
                    const uint32_t val = Field<uint32_t>(self, 0x1C);
                    Field<uint32_t>(self, 0x1C) = (val & 0xFF000000u) | 0x00084504u;
                    const uint32_t c0 = Field<uint32_t>(self, 0xC0);
                    Field<uint32_t>(self, 0xC0) = (c0 & 0xFFF2FFFFu) | 0x20000u;
                }
            }
            Core::Hook::CallMethod<void>(0x00C57C00, PtrAt(self, 0x60), ped, msg);
        }

        // 0x00C61DF0 | slot[23]
        void __fastcall Hook_CTaskSimpleNMBalance_Slot23(void* self, uintptr_t, void* ped, void* msg)
        {
            const uint32_t startTime = Field<uint16_t>(self, 0x20) + Field<uint32_t>(self, 0x24);
            if (Core::StaticRef<uint32_t>(0x011DDE74) > startTime &&
                Core::Hook::CallMethod<bool>(0x00C58D20, self, ped, msg))
            {
                Field<uint8_t>(self, 0x14) |= 4u;
                const uint32_t val = Field<uint32_t>(self, 0x1C);
                Field<uint32_t>(self, 0x1C) = (val & 0xFF000000u) | 0x00084504u;
                const uint32_t c0 = Field<uint32_t>(self, 0xC0);
                Field<uint32_t>(self, 0xC0) = (c0 & 0xFFF2FFFFu) | 0x20000u;
            }
        }

        // 0x00C5AC00 | slot[24]
        bool __fastcall Hook_CTaskSimpleNMBalance_Slot24(void* self, uintptr_t)
        {
            return Field<uint8_t>(self, 0x54) != 0;
        }

        // =========================================================================
        // CTaskSimpleNMBrace
        // =========================================================================

        // 0x00C66950 | slot[0]
        void* __fastcall Hook_CTaskSimpleNMBrace_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00C59310, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00C654B0 | slot[1]
        void* __fastcall Hook_CTaskSimpleNMBrace_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00C592A0,
                mem,
                static_cast<uint32_t>(Field<uint16_t>(self, 0x20)),
                static_cast<uint32_t>(Field<uint16_t>(self, 0x22)),
                Field<uint32_t>(self, 0x54),
                Field<uint32_t>(self, 0x58));
        }

        // 0x00C59300 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleNMBrace_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(2106);
        }

        // 0x00C5F7B0 | slot[20]
        void __fastcall Hook_CTaskSimpleNMBrace_Slot20(void* self, uintptr_t, void* ped, void* msg)
        {
            Core::Hook::CallMethod<void>(0x00C582F0, PtrAt(self, 0x28), msg);
            if (Field<uint8_t>(self, 0x50) == 0)
                return;

            if (Field<uint8_t>(self, 0x5C) == 0)
            {
                alignas(16) uint8_t probeBuf[0x60] = {};
                Core::Hook::CallMethod<void>(0x00425360, probeBuf);

                alignas(16) uint8_t matBuf[0x40] = {};
                Core::Hook::CallMethod<void>(0x00441ED0, matBuf, Field<void*>(ped, 0x20));
                Core::Hook::CallMethod<void>(0x008A4F50, ped, matBuf, 0x0A);

                const float zEnd = Field<float>(matBuf, 0x38) - Core::StaticRef<float>(0x00EBDFB4);
                if (Core::Hook::Call<bool>(0x00991E90, matBuf + 0x30, zEnd, 0, probeBuf, 6, 4) &&
                    ((Field<uint32_t>(probeBuf, 0x48) >> 0x18) & 1u) != 0)
                {
                    alignas(16) uint8_t msgParams[0xCD0] = {};
                    Core::Hook::CallMethod<void>(0x005D3060, msgParams);
                    Core::Hook::CallMethod<void>(0x005D3390, msgParams, Core::StaticRef<const char*>(0x00F40440), 1);
                    Core::Hook::CallMethod<void>(
                        0x005D36C0,
                        Field<void*>(ped, 0x7C4),
                        Core::StaticRef<const char*>(0x00F40870),
                        msgParams);
                    Core::Hook::CallMethod<void>(0x005D3090, msgParams);
                }

                uint8_t* modelInfo = Field<uint8_t*>(ped, 0x21C);
                if (Field<int32_t>(modelInfo, 0x12C) == 2)
                {
                    uint8_t* veh = Field<uint8_t*>(self, 0x54);
                    if (veh && (Field<uint32_t>(veh, 0x28) & 0x3C0u) == 0x80u)
                    {
                        uint8_t* driver = Field<uint8_t*>(veh, 0xFA0);
                        if (driver && Field<uint8_t>(driver, 0x219) != 0 &&
                            Core::Hook::CallMethod<int32_t>(0x004389F0, driver) < 1)
                        {
                            const int32_t rnd = Core::Hook::Call<int32_t>(0x00401950, 0x3E8, 0xBB8);
                            Core::Hook::CallMethod<void>(0x009BEEF0, driver, 1, rnd);
                        }
                    }
                }
            }
            Field<uint8_t>(self, 0x5C) = 1;
        }

        // 0x00C592F0 | slot[24]
        bool __fastcall Hook_CTaskSimpleNMBrace_Slot24(void* self, uintptr_t)
        {
            return Field<uint8_t>(self, 0x5C) != 0;
        }

        // =========================================================================
        // CTaskSimpleNMExplosion
        // =========================================================================

        // 0x00C66A10 | slot[0]
        void* __fastcall Hook_CTaskSimpleNMExplosion_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00C5B8A0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00C65580 | slot[1]
        void* __fastcall Hook_CTaskSimpleNMExplosion_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00C5B850,
                mem,
                static_cast<uint32_t>(Field<uint16_t>(self, 0x20)),
                static_cast<uint32_t>(Field<uint16_t>(self, 0x22)),
                PtrAt(self, 0x30));
        }

        // 0x00C5B890 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleNMExplosion_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(2110);
        }

        // =========================================================================
        // CTaskSimpleNMFallDown
        // =========================================================================

        // 0x00C66B30 | slot[0]
        void* __fastcall Hook_CTaskSimpleNMFallDown_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00C5D790, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00C656D0 | slot[1]
        void* __fastcall Hook_CTaskSimpleNMFallDown_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00C645F0,
                mem,
                static_cast<uint32_t>(Field<uint16_t>(self, 0x20)),
                static_cast<uint32_t>(Field<uint16_t>(self, 0x22)),
                Field<uint32_t>(self, 0x28),
                PtrAt(self, 0x30),
                Field<float>(self, 0x40),
                Field<uint32_t>(self, 0x4C),
                PtrAt(self, 0x50));
        }

        // 0x00C5D7C0 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleNMFallDown_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(2116);
        }

        // 0x00C5D7D0 | slot[20]
        void __fastcall Hook_CTaskSimpleNMFallDown_Slot20(void* self, uintptr_t, void* /*ped*/, void* msg)
        {
            if (std::strncmp("balance", reinterpret_cast<const char*>(PtrAt(msg, 0x0C)), 7) == 0)
                Field<uint32_t>(self, 0x48) = Core::StaticRef<uint32_t>(0x011DDE74);
        }

        // =========================================================================
        // CTaskSimpleNMFlinch
        // =========================================================================

        // 0x00C66AD0 | slot[0]
        void* __fastcall Hook_CTaskSimpleNMFlinch_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00C5D630, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00C65650 | slot[1]
        void* __fastcall Hook_CTaskSimpleNMFlinch_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00C5D5B0,
                mem,
                static_cast<uint32_t>(Field<uint16_t>(self, 0x20)),
                static_cast<uint32_t>(Field<uint16_t>(self, 0x22)),
                PtrAt(self, 0x30),
                Field<uint32_t>(self, 0x2C),
                Field<uint32_t>(self, 0x28));
        }

        // 0x00C5D620 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleNMFlinch_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(2114);
        }

        // 0x00C640E0 | slot[20]
        void __fastcall Hook_CTaskSimpleNMFlinch_Slot20(void* self, uintptr_t, void* ped, void* msg)
        {
            if (std::strncmp("balance", reinterpret_cast<const char*>(PtrAt(msg, 0x0C)), 7) != 0)
                return;

            if (Field<uint8_t>(self, 0x40) == 0)
            {
                uint8_t* attacker = Field<uint8_t*>(self, 0x2C);
                if (attacker && (Field<uint32_t>(attacker, 0x28) & 0x3C0u) == 0xC0u &&
                    Field<uint8_t>(attacker, 0x211) == 0)
                {
                    uint8_t* taskMgr = Field<uint8_t*>(attacker, 0x224) + 0x2E0;
                    if (Core::Hook::CallMethod<bool>(0x00426910, taskMgr, 0x1AF, 0))
                    {
                        Core::Hook::CallMethod<void>(
                            0x004483E0,
                            attacker,
                            "MELEE_KNOCK_DOWN",
                            0,
                            0,
                            0,
                            -1,
                            0,
                            0,
                            1.0f,
                            0);
                    }
                }

                Field<uint32_t>(ped, 0x2A0) |= 0x40000u;

                alignas(16) uint8_t msgParams1[0xCD0] = {};
                Core::Hook::CallMethod<void>(0x005D3060, msgParams1);
                Core::Hook::CallMethod<void>(0x005D3390, msgParams1, Core::StaticRef<const char*>(0x00F40440), 0);
                Core::Hook::CallMethod<void>(
                    0x005D36C0,
                    Field<void*>(ped, 0x7C4),
                    Core::StaticRef<const char*>(0x00F4067C),
                    msgParams1);

                alignas(16) uint8_t probeBuf[0x60] = {};
                Core::Hook::CallMethod<void>(0x00425360, probeBuf);

                alignas(16) uint8_t matBuf[0x40] = {};
                Core::Hook::CallMethod<void>(0x00441ED0, matBuf, Field<void*>(ped, 0x20));
                Core::Hook::CallMethod<void>(0x008A4F50, ped, matBuf, 0x0A);

                const float zEnd = Field<float>(matBuf, 0x38) - Core::StaticRef<float>(0x00EBDFB4);
                if (Core::Hook::Call<bool>(0x00991E90, matBuf + 0x30, zEnd, 0, probeBuf, 6, 4) &&
                    ((Field<uint32_t>(probeBuf, 0x48) >> 0x18) & 1u) != 0)
                {
                    alignas(16) uint8_t msgParams2[0xCD0] = {};
                    Core::Hook::CallMethod<void>(0x005D3060, msgParams2);
                    Core::Hook::CallMethod<void>(0x005D3390, msgParams2, Core::StaticRef<const char*>(0x00F40440), 1);
                    Core::Hook::CallMethod<void>(
                        0x005D36C0,
                        Field<void*>(ped, 0x7C4),
                        Core::StaticRef<const char*>(0x00F40870),
                        msgParams2);
                    Field<uint8_t>(self, 0x41) = 1;
                    Core::Hook::CallMethod<void>(0x005D3090, msgParams2);
                }

                Core::Hook::CallMethod<void>(0x005D3090, msgParams1);
            }

            Field<uint8_t>(self, 0x40) = 1;
        }

        // 0x00C5D660 | slot[21]
        void __fastcall Hook_CTaskSimpleNMFlinch_Slot21(void* self, uintptr_t, void* /*ped*/, void* msg)
        {
            const uint32_t startTime = Field<uint16_t>(self, 0x20) + Field<uint32_t>(self, 0x24);
            if (Core::StaticRef<uint32_t>(0x011DDE74) > startTime)
            {
                if (std::strcmp(
                        Core::StaticRef<const char*>(0x00F40578),
                        reinterpret_cast<const char*>(PtrAt(msg, 0x0C))) == 0)
                {
                    Field<uint8_t>(self, 0x14) |= 4u;
                }
            }
        }

        // =========================================================================
        // CTaskSimpleNMHighFall
        // =========================================================================

        // 0x00C669B0 | slot[0]
        void* __fastcall Hook_CTaskSimpleNMHighFall_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00C5AAC0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00C65540 | slot[1]
        void* __fastcall Hook_CTaskSimpleNMHighFall_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00C616F0,
                mem,
                static_cast<uint32_t>(Field<uint16_t>(self, 0x20)),
                static_cast<uint32_t>(Field<uint16_t>(self, 0x22)),
                PtrAt(self, 0x60),
                Field<uint32_t>(self, 0xE0));
        }

        // 0x00C5AAE0 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleNMHighFall_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(2108);
        }

        // 0x00C5AAF0 | slot[20]
        void __fastcall Hook_CTaskSimpleNMHighFall_Slot20(void* self, uintptr_t, void* ped, void* msg)
        {
            if (std::strncmp("HighFall", reinterpret_cast<const char*>(PtrAt(msg, 0x0C)), 7) == 0)
                Field<uint8_t>(self, 0x40) = 1;
            Core::Hook::CallMethod<void>(0x00C57BC0, PtrAt(self, 0x60), ped, msg);
        }

        // 0x00C5AB30 | slot[21]
        void __fastcall Hook_CTaskSimpleNMHighFall_Slot21(void* self, uintptr_t, void* ped, void* msg)
        {
            const bool isHighFall = std::strncmp("HighFall", reinterpret_cast<const char*>(PtrAt(msg, 0x0C)), 8) == 0;
            const uint32_t idx = Field<uint32_t>(self, 0xE0);
            const auto* table = &Core::StaticRef<uint8_t>(0x016E6A36);
            if (table[idx * 64] != 0 && isHighFall)
            {
                Field<uint8_t>(self, 0x14) |= 4u;
                const uint32_t val = Field<uint32_t>(self, 0x1C);
                Field<uint32_t>(self, 0x1C) = (val & 0xFF000000u) | 0x00084503u;
            }

            if (isHighFall)
            {
                const uint32_t startTime = Field<uint16_t>(self, 0x20) + Field<uint32_t>(self, 0x24);
                if (Core::StaticRef<uint32_t>(0x011DDE74) > startTime)
                {
                    Field<uint8_t>(self, 0x14) |= 4u;
                    const uint32_t val = Field<uint32_t>(self, 0x1C);
                    Field<uint32_t>(self, 0x1C) = (val & 0xFF000000u) | 0x00084504u;
                }
                return;
            }

            Core::Hook::CallMethod<void>(0x00C57C00, PtrAt(self, 0x60), ped, msg);
        }

        // =========================================================================
        // CTaskSimpleNMOnFire
        // =========================================================================

        // 0x00C66A40 | slot[0]
        void* __fastcall Hook_CTaskSimpleNMOnFire_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00C5C3F0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00C655B0 | slot[1]
        void* __fastcall Hook_CTaskSimpleNMOnFire_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00C62EE0,
                mem,
                static_cast<uint32_t>(Field<uint16_t>(self, 0x20)),
                static_cast<uint32_t>(Field<uint16_t>(self, 0x22)),
                Field<float>(self, 0x2C),
                PtrAt(self, 0x30),
                Field<uint32_t>(self, 0x4C));
        }

        // 0x00C5C400 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleNMOnFire_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(2111);
        }

        // 0x00C5C410 | slot[20]
        void __fastcall Hook_CTaskSimpleNMOnFire_Slot20(void* self, uintptr_t, void* /*ped*/, void* msg)
        {
            if (std::strncmp("balance", reinterpret_cast<const char*>(PtrAt(msg, 0x0C)), 7) == 0)
            {
                Field<uint32_t>(self, 0x28) |= 2u;
                Field<uint8_t>(self, 0x40) = 1;
            }
        }

        // =========================================================================
        // CTaskSimpleNMPose
        // =========================================================================

        // 0x00C66920 | slot[0]
        void* __fastcall Hook_CTaskSimpleNMPose_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00C590C0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00C65460 | slot[1]
        void* __fastcall Hook_CTaskSimpleNMPose_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00C59050,
                mem,
                static_cast<uint32_t>(Field<uint16_t>(self, 0x20)),
                static_cast<uint32_t>(Field<uint16_t>(self, 0x22)),
                Field<uint32_t>(self, 0x2C),
                Field<uint32_t>(self, 0x28),
                Field<float>(self, 0x30),
                Field<float>(self, 0x34),
                static_cast<uint32_t>(Field<uint8_t>(self, 0x3C)));
        }

        // 0x00C590B0 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleNMPose_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(2105);
        }

        // =========================================================================
        // CTaskSimpleNMRelax & CTaskSimpleNMRollUpAndRelax
        // =========================================================================

        // 0x00C668C0 | CTaskSimpleNMRelax::slot[0]
        void* __fastcall Hook_CTaskSimpleNMRelax_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00C58EB0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00C653E0 | CTaskSimpleNMRelax::slot[1]
        void* __fastcall Hook_CTaskSimpleNMRelax_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00C58E70,
                mem,
                static_cast<uint32_t>(Field<uint16_t>(self, 0x20)),
                static_cast<uint32_t>(Field<uint16_t>(self, 0x22)),
                Field<float>(self, 0x28),
                Field<float>(self, 0x2C));
        }

        // 0x009A02B0 | CTaskSimpleNMRelax / CTaskSimpleNMRollUpAndRelax::slot[3]
        eTaskType __fastcall Hook_CTaskSimpleNMRelax_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(2104);
        }

        // 0x00C668F0 | CTaskSimpleNMRollUpAndRelax::slot[0]
        void* __fastcall Hook_CTaskSimpleNMRollUpAndRelax_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00C58F00, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00C65420 | CTaskSimpleNMRollUpAndRelax::slot[1]
        void* __fastcall Hook_CTaskSimpleNMRollUpAndRelax_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00C58EC0,
                mem,
                static_cast<uint32_t>(Field<uint16_t>(self, 0x20)),
                static_cast<uint32_t>(Field<uint16_t>(self, 0x22)),
                Field<uint32_t>(self, 0x30),
                Field<float>(self, 0x28),
                Field<float>(self, 0x2C));
        }

        // =========================================================================
        // CTaskSimpleNMScriptControl
        // =========================================================================

        // 0x00C66A70 | slot[0]
        void* __fastcall Hook_CTaskSimpleNMScriptControl_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00C5C6C0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00C655F0 | slot[1]
        void* __fastcall Hook_CTaskSimpleNMScriptControl_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00C5C680,
                mem,
                static_cast<uint32_t>(Field<uint16_t>(self, 0x22)),
                static_cast<uint32_t>(Field<uint8_t>(self, 0x28)));
        }

        // 0x00C5C6B0 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleNMScriptControl_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(2112);
        }

        inline void SetNMScriptBehaviourMaskBit(void* self, ptrdiff_t fieldOffset, void* msg)
        {
            const auto* idxTable = &Core::StaticRef<int32_t>(0x00F40918);
            const auto* strTable = &Core::StaticRef<const char*>(0x00F4043C);
            const char* msgName = reinterpret_cast<const char*>(PtrAt(msg, 0x0C));
            for (int32_t i = 0; i < 0x1D; ++i)
            {
                const char* entry = strTable[idxTable[i]];
                if (entry[0] != '\0' && std::strcmp(entry, msgName) == 0)
                    Field<uint32_t>(self, fieldOffset) |= (1u << i);
            }
        }

        // 0x00C5C6D0 | slot[20]
        void __fastcall Hook_CTaskSimpleNMScriptControl_Slot20(void* self, uintptr_t, void* /*ped*/, void* msg)
        {
            SetNMScriptBehaviourMaskBit(self, 0x30, msg);
        }

        // 0x00C5C740 | slot[21]
        void __fastcall Hook_CTaskSimpleNMScriptControl_Slot21(void* self, uintptr_t, void* /*ped*/, void* msg)
        {
            SetNMScriptBehaviourMaskBit(self, 0x2C, msg);
        }

        // 0x00C5C7B0 | slot[22]
        void __fastcall Hook_CTaskSimpleNMScriptControl_Slot22(void* self, uintptr_t, void* /*ped*/, void* msg)
        {
            SetNMScriptBehaviourMaskBit(self, 0x34, msg);
        }

        // =========================================================================
        // CTaskSimpleNMShot
        // =========================================================================

        // 0x00C66980 | slot[0]
        void* __fastcall Hook_CTaskSimpleNMShot_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00C5A640, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00C654F0 | slot[1]
        void* __fastcall Hook_CTaskSimpleNMShot_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00C5A4F0,
                mem,
                0,
                static_cast<uint32_t>(Field<uint16_t>(self, 0x20)),
                static_cast<uint32_t>(Field<uint16_t>(self, 0x22)),
                Field<uint32_t>(self, 0x54),
                Field<uint32_t>(self, 0x5C),
                Field<uint32_t>(self, 0x58),
                PtrAt(self, 0x60),
                PtrAt(self, 0x70),
                PtrAt(self, 0x80));
        }

        // 0x00C5A630 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleNMShot_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(2107);
        }

        // 0x00C5FE90 | slot[20]
        void __fastcall Hook_CTaskSimpleNMShot_Slot20(void* self, uintptr_t, void* ped, void* msg)
        {
            Core::Hook::CallMethod<void>(0x00C582F0, PtrAt(self, 0x28), msg);
            if (std::strncmp("balance", reinterpret_cast<const char*>(PtrAt(msg, 0x0C)), 7) != 0)
                return;

            if (Field<uint8_t>(self, 0xA1) == 0)
            {
                uint8_t* attacker = Field<uint8_t*>(self, 0x54);
                if (attacker && (Field<uint32_t>(attacker, 0x28) & 0x3C0u) == 0xC0u &&
                    Field<uint8_t>(attacker, 0x211) == 0)
                {
                    uint8_t* taskMgr = Field<uint8_t*>(attacker, 0x224) + 0x2E0;
                    if (Core::Hook::CallMethod<bool>(0x00426910, taskMgr, 0x1AF, 0))
                    {
                        Core::Hook::CallMethod<void>(
                            0x004483E0,
                            attacker,
                            "MELEE_KNOCK_DOWN",
                            0,
                            0,
                            0,
                            -1,
                            0,
                            0,
                            1.0f,
                            0);
                    }
                }

                Field<uint32_t>(ped, 0x2A0) |= 0x40000u;

                alignas(16) uint8_t probeBuf[0x60] = {};
                Core::Hook::CallMethod<void>(0x00425360, probeBuf);

                alignas(16) uint8_t matBuf[0x40] = {};
                Core::Hook::CallMethod<void>(0x00441ED0, matBuf, Field<void*>(ped, 0x20));
                Core::Hook::CallMethod<void>(0x008A4F50, ped, matBuf, 0x0A);

                const float zEnd = Field<float>(matBuf, 0x38) - Core::StaticRef<float>(0x00EBDFB4);
                if (Core::Hook::Call<bool>(0x00991E90, matBuf + 0x30, zEnd, 0, probeBuf, 6, 4) &&
                    ((Field<uint32_t>(probeBuf, 0x48) >> 0x18) & 1u) != 0)
                {
                    alignas(16) uint8_t msgParams[0xCD0] = {};
                    Core::Hook::CallMethod<void>(0x005D3060, msgParams);
                    Core::Hook::CallMethod<void>(0x005D3390, msgParams, Core::StaticRef<const char*>(0x00F40440), 1);
                    Core::Hook::CallMethod<void>(
                        0x005D36C0,
                        Field<void*>(ped, 0x7C4),
                        Core::StaticRef<const char*>(0x00F40870),
                        msgParams);
                    Field<uint8_t>(self, 0xA2) = 1;
                    Core::Hook::CallMethod<void>(0x005D3090, msgParams);
                }
            }
            Field<uint8_t>(self, 0xA1) = 1;
        }

        // 0x00C60020 | slot[23]
        void __fastcall Hook_CTaskSimpleNMShot_Slot23(void* self, uintptr_t, void* ped, void* msg)
        {
            if (std::strncmp("shot", reinterpret_cast<const char*>(PtrAt(msg, 0x0C)), 4) != 0)
                return;
            if (Field<int32_t>(self, 0x4C) != 0)
                return;

            uint8_t* attacker = Field<uint8_t*>(self, 0x54);
            if (!attacker || (Field<uint32_t>(attacker, 0x28) & 0x3C0u) != 0xC0u)
                return;

            if (!Core::Hook::CallMethod<bool>(0x009C4FC0, Field<void*>(ped, 0x224), attacker, 1))
                return;

            uint8_t nmVec[20] = {};
            Core::Hook::CallMethod<void>(0x00C58290, nmVec);
            const int32_t idx = Core::Hook::CallMethod<int32_t>(0x00C5A670, self, ped);
            const auto* srcTable = reinterpret_cast<const uint8_t*>(&Core::StaticRef<uint32_t>(0x016E6AF4));
            std::memcpy(nmVec, srcTable + idx * 0x9C, 16);

            if (Field<uint8_t>(ped, 0x219) == 0)
            {
                void* subObj = PtrAt(self, 0x28);
                if (Core::Hook::CallMethod<bool>(0x00C58380, subObj, ped))
                    Core::Hook::CallMethod<void>(0x00C58400, subObj, 2, nmVec);
            }
        }

        // 0x00C5A620 | slot[24]
        bool __fastcall Hook_CTaskSimpleNMShot_Slot24(void* self, uintptr_t)
        {
            return Field<uint8_t>(self, 0xA1) != 0;
        }

        // =========================================================================
        // CTaskSimpleNMSit
        // =========================================================================

        // 0x00C66B00 | slot[0]
        void* __fastcall Hook_CTaskSimpleNMSit_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00C5D760, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00C65690 | slot[1]
        void* __fastcall Hook_CTaskSimpleNMSit_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00C5D6C0,
                mem,
                static_cast<uint32_t>(Field<uint16_t>(self, 0x20)),
                static_cast<uint32_t>(Field<uint16_t>(self, 0x22)),
                Field<uint32_t>(self, 0x28),
                Field<uint32_t>(self, 0x2C),
                PtrAt(self, 0x40),
                Field<uint32_t>(self, 0x30),
                PtrAt(self, 0x50));
        }

        // 0x00C5D750 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleNMSit_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(2115);
        }

        // =========================================================================
        // CTaskSimpleNetworkClone
        // =========================================================================

        // 0x00474210 | slot[0]
        void* __fastcall Hook_CTaskSimpleNetworkClone_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            SetVTable(self, CTaskSimpleNetworkClone::VTABLE);
            Core::Hook::CallMethod<void>(0x00A28AE0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x004741D0 | slot[1]
        void* __fastcall Hook_CTaskSimpleNetworkClone_Clone(void* /*self*/, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            Core::Hook::CallMethod<void>(0x00A28AD0, mem);
            SetVTable(mem, CTaskSimpleNetworkClone::VTABLE);
            return mem;
        }

        // 0x00474200 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleNetworkClone_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(294);
        }

        // =========================================================================
        // CTaskSimplePickUpObject
        // =========================================================================

        // 0x00CB9A90 | slot[0]
        void* __fastcall Hook_CTaskSimplePickUpObject_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00CB8880, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00CB8EC0 | slot[1]
        void* __fastcall Hook_CTaskSimplePickUpObject_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00CB8830,
                mem,
                Field<void*>(self, 0x14),
                Field<uint32_t>(self, 0x18));
        }

        // 0x00CB8870 | slot[3]
        eTaskType __fastcall Hook_CTaskSimplePickUpObject_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(312);
        }

        // 0x00CB88D0 | slot[5]
        bool __fastcall Hook_CTaskSimplePickUpObject_MakeAbortable(void* self, uintptr_t, void* /*ped*/, int32_t priority, void* event)
        {
            if (priority != 2 && event)
            {
                if (CallVMethod<int32_t>(event, 2) <= 0x2E && !CallVMethod<bool>(event, 6))
                    return false;
            }

            void* animAssoc = Field<void*>(self, 0x1C);
            if (animAssoc)
            {
                const float blend = (priority == 2)
                    ? Core::StaticRef<float>(0x00EBE00C)
                    : Core::StaticRef<float>(0x00EBE008);
                Core::Hook::CallMethod<void>(0x00A4DBC0, animAssoc, blend);
                Core::Hook::CallMethod<void>(0x00A4C350, Field<void*>(self, 0x1C), self);
                Field<void*>(self, 0x1C) = nullptr;
            }

            void* obj = Field<void*>(self, 0x14);
            if (obj)
            {
                Core::Hook::CallMethod<void>(0x009E6580, obj, PtrAt(self, 0x14));
                Field<void*>(self, 0x14) = nullptr;
            }
            Field<uint8_t>(self, 0x20) = 1;
            return true;
        }

        // 0x00CB8FA0 | slot[17]
        bool __fastcall Hook_CTaskSimplePickUpObject_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if (Field<uint8_t>(self, 0x20) != 0)
                return true;

            uint8_t* obj = Field<uint8_t*>(self, 0x14);
            if (!Core::Hook::Call<bool>(0x00CB8B70, obj, ped))
                return true;

            Field<uint32_t>(ped, 0x2A0) |= 0x10u;
            uint8_t* animAssoc = Field<uint8_t*>(self, 0x1C);
            if (!animAssoc)
            {
                Core::Hook::CallMethod<void>(0x008A70C0, ped, 0, -1);
                CallVMethod<void>(Field<void*>(self, 0x14), 55);
                Core::Hook::CallMethod<void>(0x00CB8D70, self, ped);
                return false;
            }

            if (((Field<uint32_t>(animAssoc, 0x74) >> 4) & 1u) != 0)
            {
                uint8_t* targetObj = Field<uint8_t*>(self, 0x14);
                if ((Field<uint8_t>(targetObj, 0x1E2) & 0x0Fu) >= 2 && Field<void*>(targetObj, 0x1BC))
                {
                    uint8_t* owner = Core::Hook::CallMethod<uint8_t*>(0x00426800, targetObj);
                    if ((Field<uint32_t>(owner, 0x28) & 0x3C0u) == 0xC0u)
                    {
                        uint8_t* owner2 = Core::Hook::CallMethod<uint8_t*>(0x00426800, targetObj);
                        if (Field<void*>(owner2, 0x2DC) == targetObj)
                            Core::Hook::CallMethod<void>(0x009AB940, owner2 + 0x2B0, owner2, 1);
                        else if (Field<void*>(owner2, 0x2E0) == targetObj)
                            Core::Hook::CallMethod<void>(0x009AB9C0, owner2 + 0x2B0, 1);
                    }
                }
                Core::Hook::CallMethod<void>(0x009AC3D0, PtrAt(ped, 0x2B0), ped, Field<void*>(self, 0x14));
                return false;
            }

            uint8_t* heldBy = nullptr;
            if ((Field<uint8_t>(obj, 0x1E2) & 0x0Fu) >= 2)
                heldBy = Field<uint8_t*>(obj, 0x1BC);

            if (heldBy != ped)
            {
                float vecBuf[4] = {};
                const float* objPos = CallVMethod<float*>(obj, 21, vecBuf);
                const float* pedPos = reinterpret_cast<const float*>(Field<uint8_t*>(ped, 0x20) + 0x30);
                const float maxStep = Core::StaticRef<float>(0x011DDE7C) * Core::StaticRef<float>(0x00DCD0EC);
                const float dx = objPos[0] - pedPos[0];
                const float dy = objPos[1] - pedPos[1];
                const float negDx = Core::StaticRef<float>(0x00EBDED0) - dx;
                const float desiredHeading = static_cast<float>(std::atan2(static_cast<double>(negDx), static_cast<double>(dy)));
                const float curHeading = Core::Hook::CallMethod<float>(0x00441F30, ped);
                const float newHeading = Core::Hook::Call<float>(0x00A4E520, curHeading, desiredHeading, maxStep);
                Core::Hook::CallMethod<void>(0x0089D0F0, ped, newHeading);
                Core::Hook::CallMethod<void>(0x0089D110, ped, newHeading);
                if (!Core::Hook::CallMethod<bool>(0x00426A90, ped))
                    CallVMethod<void>(ped, 3, newHeading);
            }
            return false;
        }

        // =========================================================================
        // CTaskSimplePlaySwatSignalAnim
        // =========================================================================

        // 0x00A90530 | slot[0]
        void* __fastcall Hook_CTaskSimplePlaySwatSignalAnim_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00A77920, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00A807D0 | slot[1]
        void* __fastcall Hook_CTaskSimplePlaySwatSignalAnim_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(0x00A778D0, mem, Field<uint32_t>(self, 0x28));
        }

        // 0x00A77910 | slot[3]
        eTaskType __fastcall Hook_CTaskSimplePlaySwatSignalAnim_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(1052);
        }

        // 0x00A77940 | slot[5]
        bool __fastcall Hook_CTaskSimplePlaySwatSignalAnim_MakeAbortable(void* self, uintptr_t, void* /*ped*/, int32_t /*priority*/, void* /*event*/)
        {
            Core::Hook::CallMethod<bool>(0x008DA340, PtrAt(self, 0x18), -1);
            Core::Hook::CallMethod<void>(0x00A28750, self);
            Field<int32_t>(self, 0x14) = 0;
            return true;
        }

        // 0x00A7D390 | slot[17]
        bool __fastcall Hook_CTaskSimplePlaySwatSignalAnim_ProcessPed(void* self, uintptr_t, void* ped)
        {
            int32_t prevState = 0;
            do
            {
                prevState = Field<int32_t>(self, 0x14);
                switch (prevState)
                {
                case 0:
                {
                    Core::StaticRef<uint32_t>(0x01666924) = Core::StaticRef<uint32_t>(0x011DDE74);
                    const bool ok = Core::Hook::Call<bool>(0x00A77970, ped, PtrAt(self, 0x24));
                    Field<int32_t>(self, 0x14) = ok ? 1 : 3;
                    break;
                }
                case 1:
                    if (Core::Hook::CallMethod<bool>(0x008DA340, PtrAt(self, 0x18), Field<int32_t>(self, 0x24)))
                    {
                        Core::Hook::CallMethod<void>(
                            0x00A28910,
                            self,
                            ped,
                            Field<int32_t>(self, 0x24),
                            Field<int32_t>(self, 0x28),
                            Core::StaticRef<float>(0x00DCB2A0),
                            1);
                        Field<int32_t>(self, 0x14) = 2;
                    }
                    break;
                case 2:
                    if (!Field<void*>(self, 0x10))
                        Field<int32_t>(self, 0x14) = 3;
                    break;
                case 3:
                    Core::Hook::CallMethod<bool>(0x008DA340, PtrAt(self, 0x18), -1);
                    Core::Hook::CallMethod<void>(0x00A28750, self);
                    return true;
                default:
                    break;
                }
            } while (prevState != Field<int32_t>(self, 0x14));

            return false;
        }

        // =========================================================================
        // CTaskSimplePutDownObject
        // =========================================================================

        // 0x00CB9AF0 | slot[0]
        void* __fastcall Hook_CTaskSimplePutDownObject_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00CB8A10, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00CB8EF0 | slot[1]
        void* __fastcall Hook_CTaskSimplePutDownObject_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00CB89B0,
                mem,
                Field<void*>(self, 0x14),
                Field<uint32_t>(self, 0x18));
        }

        // 0x00CB8A00 | slot[3]
        eTaskType __fastcall Hook_CTaskSimplePutDownObject_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(313);
        }

        // 0x00CB8A60 | slot[5]
        bool __fastcall Hook_CTaskSimplePutDownObject_MakeAbortable(void* self, uintptr_t, void* /*ped*/, int32_t priority, void* event)
        {
            if (priority != 2 && event)
            {
                if (CallVMethod<int32_t>(event, 2) <= 0x2E && !CallVMethod<bool>(event, 6))
                    return false;
            }

            void* animAssoc = Field<void*>(self, 0x1C);
            if (animAssoc)
            {
                const float blend = (priority == 2)
                    ? Core::StaticRef<float>(0x00EBE00C)
                    : Core::StaticRef<float>(0x00D886BC);
                Core::Hook::CallMethod<void>(0x00A4DBC0, animAssoc, blend);
                Core::Hook::CallMethod<void>(0x00A4C350, Field<void*>(self, 0x1C), self);
                Field<void*>(self, 0x1C) = nullptr;
            }

            void* obj = Field<void*>(self, 0x14);
            if (obj)
            {
                Core::Hook::CallMethod<void>(0x009E6580, obj, PtrAt(self, 0x14));
                Field<void*>(self, 0x14) = nullptr;
            }
            Field<uint8_t>(self, 0x2C) = 1;
            return true;
        }

        // 0x00CB9840 | slot[17]
        bool __fastcall Hook_CTaskSimplePutDownObject_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if (Field<uint8_t>(self, 0x2C) != 0)
                return true;

            Core::Hook::CallMethod<bool>(0x008DA340, PtrAt(self, 0x20), Field<int32_t>(self, 0x18));
            uint8_t* animAssoc = Field<uint8_t*>(self, 0x1C);
            if (!animAssoc)
            {
                Core::Hook::CallMethod<void>(0x00CB8E40, self, ped);
                return false;
            }

            void* obj = Field<void*>(self, 0x14);
            if (obj && ((Field<uint32_t>(animAssoc, 0x74) >> 4) & 1u) != 0)
            {
                float heading = 0.0f;
                uint8_t* mat = Field<uint8_t*>(ped, 0x20);
                if (mat)
                {
                    const float negBx = Core::StaticRef<float>(0x00EBDED0) - Field<float>(mat, 0x10);
                    const float by = Field<float>(mat, 0x14);
                    heading = static_cast<float>(std::atan2(static_cast<double>(negBx), static_cast<double>(by)));
                }
                else
                {
                    heading = Field<float>(ped, 0x1C);
                }

                Core::Hook::CallMethod<void>(0x0089D0F0, ped, heading);
                Core::Hook::CallMethod<void>(0x0089D110, ped, heading);
                Core::Hook::CallMethod<void>(0x009AB940, PtrAt(ped, 0x2B0), ped, 1);

                void* objRef = Field<void*>(self, 0x14);
                if (objRef)
                {
                    Core::Hook::CallMethod<void>(0x009E6580, objRef, PtrAt(self, 0x14));
                    Field<void*>(self, 0x14) = nullptr;
                }
            }
            return false;
        }

        // =========================================================================
        // CTaskSimplePutOnHelmet
        // =========================================================================

        // 0x00ABC410 | slot[0]
        void* __fastcall Hook_CTaskSimplePutOnHelmet_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00ABBA40, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00ABC2E0 | slot[1]
        void* __fastcall Hook_CTaskSimplePutOnHelmet_Clone(void* /*self*/, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(0x00ABBA10, mem);
        }

        // 0x00ABBA30 | slot[3]
        eTaskType __fastcall Hook_CTaskSimplePutOnHelmet_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(325);
        }

        // 0x00ABBCD0 | slot[5]
        bool __fastcall Hook_CTaskSimplePutOnHelmet_MakeAbortable(void* self, uintptr_t, void* ped, int32_t priority, void* event)
        {
            if (priority < 1 && (!event || !CallVMethod<bool>(event, 6)))
                return false;

            if (Field<void*>(self, 0x10) && priority == 2)
                Core::Hook::CallMethod<void>(0x00A28710, self, Core::StaticRef<float>(0x00EBE00C));

            Core::Hook::CallMethod<void>(0x00ABBA50, self, ped);
            Field<int32_t>(self, 0x14) = 4;
            return true;
        }

        // 0x00ABBD30 | slot[17]
        bool __fastcall Hook_CTaskSimplePutOnHelmet_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if (Field<uint8_t>(ped, 0x218) == 0 && Field<uint8_t>(ped, 0x219) != 0 &&
                (Field<uint32_t>(ped, 0x26C) & 4u) != 0)
            {
                uint8_t* pad = Core::Hook::CallMethod<uint8_t*>(0x009BE5D0, ped);
                if (pad)
                {
                    const uint8_t vA = Field<uint8_t>(pad, 0x26CC);
                    const uint8_t vC = Field<uint8_t>(pad, 0x26CE);
                    const uint8_t vD = Field<uint8_t>(pad, 0x26CF);
                    if ((static_cast<uint8_t>(vC ^ vA) > 0x7Fu && static_cast<uint8_t>(vD ^ vA) <= 0x7Fu) ||
                        Core::Hook::Call<int32_t>(0x00834870, pad + 0x2918) != 0 ||
                        Core::Hook::Call<int32_t>(0x00834870, pad + 0x2928) != 0)
                    {
                        Field<int32_t>(self, 0x14) = 4;
                    }
                }
            }

            switch (Field<int32_t>(self, 0x14))
            {
            case 0:
            {
                if (Core::Hook::CallMethod<bool>(0x008A5700, ped) ||
                    Core::Hook::CallMethod<int32_t>(0x0089E250, ped) < 0 ||
                    !Field<void*>(ped, 0xB40))
                {
                    Field<int32_t>(self, 0x14) = 4;
                    return false;
                }

                int32_t animId = 0x1A6;
                uint8_t* veh = Field<uint8_t*>(ped, 0xB40);
                const int16_t modelIdx = Field<int16_t>(veh, 0x2E);
                auto** modelArray = &Core::StaticRef<uint8_t*>(0x015F73B0);
                const uint32_t layout = Field<uint32_t>(modelArray[modelIdx], 0xC4);
                const int32_t dictIdx = Core::Hook::Call<int32_t>(
                    0x008A6E40,
                    layout,
                    &animId,
                    ped,
                    veh,
                    0,
                    0,
                    0,
                    1);
                if (!Core::Hook::CallMethod<bool>(0x009C5D60, Field<void*>(ped, 0xB40), ped))
                    animId = 0x1A7;

                if (dictIdx == -1 || animId == -1)
                {
                    Field<int32_t>(self, 0x14) = 4;
                    return false;
                }

                if (Core::Hook::CallMethod<bool>(
                        0x00A28910,
                        self,
                        ped,
                        dictIdx,
                        animId,
                        Core::StaticRef<float>(0x00D5829C),
                        1))
                {
                    Field<int32_t>(self, 0x14) = 1;
                }
                return false;
            }
            case 1:
            {
                uint8_t* animAssoc = Field<uint8_t*>(self, 0x10);
                if (!animAssoc)
                {
                    Field<int32_t>(self, 0x14) = 4;
                    return false;
                }
                if (Core::Hook::CallMethod<int32_t>(0x00A4CAC0, animAssoc, 0x800, 0.0f, 1.0f) == 0 ||
                    ((Field<uint32_t>(Field<uint8_t*>(self, 0x10), 0x74) >> 0xB) & 1u) != 0)
                {
                    Core::Hook::CallMethod<void>(0x008AC9D0, ped, 5);
                    Field<int32_t>(self, 0x14) = 2;
                }
                return false;
            }
            case 2:
            {
                uint8_t* animAssoc = Field<uint8_t*>(self, 0x10);
                if (!animAssoc)
                {
                    Field<int32_t>(self, 0x14) = 4;
                    return false;
                }
                Core::Hook::CallMethod<void>(0x008AC9D0, ped, 5);
                animAssoc = Field<uint8_t*>(self, 0x10);
                if (((Field<uint32_t>(animAssoc, 0x74) >> 0xD) & 1u) != 0 ||
                    (Core::Hook::CallMethod<int32_t>(0x00A4CAC0, animAssoc, 0x2000, 0.0f, 1.0f) == 0 &&
                     Field<float>(Field<uint8_t*>(self, 0x10), 0x4C) > Core::StaticRef<float>(0x00EBE140)))
                {
                    Core::Hook::CallMethod<void>(0x008AC9D0, ped, -1);
                    Field<int32_t>(self, 0x14) = 3;
                }
                return false;
            }
            case 3:
                if (!Field<void*>(self, 0x10))
                    Field<int32_t>(self, 0x14) = 4;
                return false;
            case 4:
                Core::Hook::CallMethod<void>(0x00ABBA50, self, ped);
                return true;
            default:
                return false;
            }
        }

        // =========================================================================
        // CTaskSimpleRunDictAnim
        // =========================================================================

        // 0x00A62EC0 | slot[1]
        void* __fastcall Hook_CTaskSimpleRunDictAnim_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00A626C0,
                mem,
                Field<uint32_t>(self, 0x1C),
                Field<uint32_t>(self, 0x20),
                static_cast<uint32_t>((Field<uint8_t>(self, 0x18) >> 2) & 1u),
                Field<float>(self, 0x24),
                Field<float>(self, 0x28));
        }

        // 0x004D5F00 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleRunDictAnim_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(400);
        }

        // 0x00A62E40 | slot[17]
        bool __fastcall Hook_CTaskSimpleRunDictAnim_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if ((Field<uint8_t>(self, 0x18) & 1u) != 0)
                return true;
            if (!Field<void*>(self, 0x14))
                Core::Hook::CallMethod<void>(0x00A62700, self, ped);
            return (Field<uint8_t>(self, 0x18) & 1u) != 0;
        }

        // =========================================================================
        // CTaskSimpleRunNamedAnim
        // =========================================================================

        // 0x00A12DD0 | slot[1]
        void* __fastcall Hook_CTaskSimpleRunNamedAnim_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;

            const uint8_t f18 = Field<uint8_t>(self, 0x18);
            const uint8_t f19 = Field<uint8_t>(self, 0x19);

            return Core::Hook::CallMethod<void*>(
                0x00A628E0,
                mem,
                PtrAt(self, 0x80),
                PtrAt(self, 0x60),
                Field<uint32_t>(self, 0xAC),
                Field<uint32_t>(self, 0xB0),
                Field<float>(self, 0x98),
                Field<int32_t>(self, 0x9C),
                static_cast<uint32_t>((f18 >> 1) & 1u),
                static_cast<uint32_t>((f18 >> 6) & 1u),
                static_cast<uint32_t>((f18 >> 7) & 1u),
                static_cast<uint32_t>((f18 >> 2) & 1u),
                static_cast<uint32_t>((f19 >> 1) & 1u),
                static_cast<uint32_t>((f19 >> 2) & 1u),
                Field<float>(self, 0xB4));
        }

        // 0x004EB380 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleRunNamedAnim_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(401);
        }

        // 0x00A636F0 | slot[17]
        bool __fastcall Hook_CTaskSimpleRunNamedAnim_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if ((Field<uint32_t>(self, 0xB0) & 0x200000u) != 0 && ped)
            {
                if (CallVMethod<void*>(ped, 52) != nullptr && CallVMethod<void*>(ped, 52) != nullptr)
                {
                    Field<float>(ped, 0xBE0) = Core::StaticRef<float>(0x00F36DB0);
                    Field<float>(ped, 0xBE4) = Core::StaticRef<float>(0x00F36DB4);
                    Field<float>(ped, 0xBE8) = Core::StaticRef<float>(0x00F36DB8);
                    Field<float>(ped, 0xBEC) = Core::StaticRef<float>(0x00F36DBC);
                }
            }

            if ((Field<uint8_t>(self, 0x19) & 1u) != 0)
                Core::Hook::CallMethod<void>(0x00A63180, self, ped);

            const uint8_t f18 = Field<uint8_t>(self, 0x18);
            if ((f18 & 1u) != 0)
            {
                uint8_t* assoc = Core::Hook::CallMethod<uint8_t*>(
                    0x009EDAF0,
                    Field<void*>(ped, 0x78),
                    PtrAt(self, 0x80),
                    PtrAt(self, 0x60));
                if (!assoc)
                    return true;

                if ((Field<uint8_t>(self, 0x18) & 0x80u) != 0)
                {
                    Core::Hook::CallMethod<void>(0x009EF450, Field<void*>(ped, 0x78), assoc);
                    return true;
                }

                float bonePos[3] = {};
                Core::Hook::CallMethod<void>(0x008A4C40, ped, bonePos, 0x4B3);
                if (Field<float>(self, 0x98) > Core::StaticRef<float>(0x00D8F340))
                {
                    const float* pedPos = reinterpret_cast<const float*>(Field<uint8_t*>(ped, 0x20) + 0x30);
                    const float dx = pedPos[0] - bonePos[0];
                    const float dy = pedPos[1] - bonePos[1];
                    const float dz = pedPos[2] - bonePos[2];
                    const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
                    if (dist > Core::StaticRef<float>(0x00D50398))
                    {
                        Field<uint32_t>(assoc, 4) |= 0x4000u;
                        const float blendOut = Field<float>(self, 0x98) * Core::StaticRef<float>(0x00EBDED4);
                        Core::Hook::CallMethod<void>(0x00A4DBC0, assoc, blendOut);
                    }
                }
                return true;
            }

            if ((f18 & 2u) != 0)
            {
                const uint32_t b0 = Field<uint32_t>(self, 0xB0);
                if ((b0 & 0x8000u) == 0 || (b0 & 0x20u) != 0)
                {
                    uint8_t* intelSub = Field<uint8_t*>(ped, 0x224) + 0x84;
                    Core::Hook::CallMethod<void>(0x00AA7E00, intelSub, 1);
                    Core::Hook::CallMethod<void>(0x00AA7DA0, Field<uint8_t*>(ped, 0x224) + 0x84);
                    if (Field<uint8_t>(ped, 0x212) != 0)
                        Core::Hook::CallMethod<void>(0x008A92C0, ped, 1);
                }
            }

            if (Field<uint8_t>(self, 0xA8) != 0)
            {
                if (Field<uint8_t>(self, 0xA9) != 0)
                {
                    Field<uint32_t>(self, 0xA0) = Core::StaticRef<uint32_t>(0x011DDE74);
                    Field<uint8_t>(self, 0xA9) = 0;
                }
                if (static_cast<int32_t>(Field<int32_t>(self, 0xA4) + Field<int32_t>(self, 0xA0)) <=
                    Core::StaticRef<int32_t>(0x011DDE74))
                {
                    void* assoc = Field<void*>(self, 0x14);
                    if (assoc)
                    {
                        Core::Hook::CallMethod<void>(0x00A4C350, assoc, self);
                        Core::Hook::CallMethod<void>(0x00A4DBC0, Field<void*>(self, 0x14), Core::StaticRef<float>(0x00D886BC));
                    }
                    Field<uint8_t>(self, 0x18) |= 1u;
                    Field<void*>(self, 0x14) = nullptr;
                    return true;
                }
            }

            if (!Field<void*>(self, 0x14))
            {
                uint8_t* found = Core::Hook::CallMethod<uint8_t*>(
                    0x009EDAF0,
                    Field<void*>(ped, 0x78),
                    PtrAt(self, 0x80),
                    PtrAt(self, 0x60));
                if (found && Field<uint32_t>(found, 0x24) != 0)
                    return true;
                Core::Hook::CallMethod<void>(0x00A62FC0, self, ped);
            }

            return (Field<uint8_t>(self, 0x18) & 1u) != 0;
        }

        // =========================================================================
        // CTaskSimpleRunScriptAnim
        // =========================================================================

        // 0x00A62F70 | slot[1]
        void* __fastcall Hook_CTaskSimpleRunScriptAnim_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;

            void* cloned = Core::Hook::CallMethod<void*>(
                0x00A62490,
                mem,
                Field<uint32_t>(self, 0x1C),
                Field<uint32_t>(self, 0x20),
                Field<float>(self, 0x24),
                Field<uint32_t>(self, 0x28),
                Field<uint32_t>(self, 0x2C));
            if (cloned)
            {
                Field<float>(cloned, 0x30) = Field<float>(self, 0x30);
                Field<float>(cloned, 0x34) = Field<float>(self, 0x34);
            }
            return cloned;
        }

        // 0x00A624F0 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleRunScriptAnim_GetTaskType(void* self, uintptr_t)
        {
            return static_cast<eTaskType>(Field<int32_t>(self, 0x38));
        }

        // 0x00A628B0 | slot[17]
        bool __fastcall Hook_CTaskSimpleRunScriptAnim_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if ((Field<uint8_t>(self, 0x18) & 1u) != 0)
                return true;
            if (!Field<void*>(self, 0x14))
                Core::Hook::CallMethod<void>(0x00A62500, self, ped);
            return (Field<uint8_t>(self, 0x18) & 1u) != 0;
        }

        // =========================================================================
        // CTaskSimpleSay
        // =========================================================================

        // 0x00B8EA80 | slot[0]
        void* __fastcall Hook_CTaskSimpleSay_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            SetVTable(self, CTaskSimpleSay::VTABLE);
            Core::Hook::CallMethod<void>(0x00A28AE0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00B86620 | slot[1]
        void* __fastcall Hook_CTaskSimpleSay_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;

            const uint32_t dur = Field<uint32_t>(self, 0x18);
            const uint32_t speechId = Field<uint32_t>(self, 0x14);
            Core::Hook::CallMethod<void>(0x00A28AD0, mem);
            Field<uint32_t>(mem, 0x18) = dur;
            Field<uint32_t>(mem, 0x14) = speechId;
            SetVTable(mem, CTaskSimpleSay::VTABLE);
            Field<uint32_t>(mem, 0x1C) = 0;
            Field<uint32_t>(mem, 0x20) = 0;
            Field<uint8_t>(mem, 0x24) = 0;
            Field<uint8_t>(mem, 0x25) = 0;
            return mem;
        }

        // 0x00B83DA0 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleSay_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(301);
        }

        // 0x00B83DB0 | slot[17]
        bool __fastcall Hook_CTaskSimpleSay_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if (Field<uint8_t>(self, 0x24) == 0)
            {
                Field<uint32_t>(self, 0x1C) = Core::StaticRef<uint32_t>(0x011DDE74);
                Field<uint32_t>(self, 0x20) = Field<uint32_t>(self, 0x18);
                Field<uint8_t>(self, 0x24) = 1;
            }

            Core::Hook::CallMethod<void>(
                0x00CD25E0,
                ped,
                static_cast<uint32_t>(Field<uint16_t>(self, 0x14)),
                0,
                1.0f,
                0,
                0,
                0);

            if (Field<uint8_t>(self, 0x24) == 0)
                return false;

            if (Field<uint8_t>(self, 0x25) != 0)
            {
                Field<uint32_t>(self, 0x1C) = Core::StaticRef<uint32_t>(0x011DDE74);
                Field<uint8_t>(self, 0x25) = 0;
            }

            return static_cast<int32_t>(Field<int32_t>(self, 0x20) + Field<int32_t>(self, 0x1C)) <=
                   Core::StaticRef<int32_t>(0x011DDE74);
        }

        // =========================================================================
        // CTaskSimpleSayAudio
        // =========================================================================

        // 0x00A26980 | slot[0]
        void* __fastcall Hook_CTaskSimpleSayAudio_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00A1F9C0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00A219E0 | slot[1]
        void* __fastcall Hook_CTaskSimpleSayAudio_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00A1F940,
                mem,
                PtrAt(self, 0x1C),
                Field<float>(self, 0x40),
                Field<float>(self, 0x40),
                Field<void*>(self, 0x44),
                Field<float>(self, 0x48));
        }

        // 0x00A1F9B0 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleSayAudio_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(364);
        }

        // 0x00A1F9F0 | slot[5]
        bool __fastcall Hook_CTaskSimpleSayAudio_MakeAbortable(void* self, uintptr_t, void* ped, int32_t /*priority*/, void* /*event*/)
        {
            uint8_t* speechSys = PtrAt(ped, 0x580);
            if (Core::Hook::CallMethod<bool>(0x00A58510, speechSys) && Field<int32_t>(self, 0x14) == 3)
                Core::Hook::CallMethod<void>(0x00A58D40, speechSys);
            Core::Hook::CallMethod<void>(0x0089D8D0, ped);
            return true;
        }

        // 0x00B83E70 | slot[6]
        float __fastcall Hook_CTaskSimpleSayAudio_GetControlPriority(void* /*self*/, uintptr_t, void* /*ped*/)
        {
            return Core::StaticRef<float>(0x00D50960);
        }

        // 0x00A1FA30 | slot[17]
        bool __fastcall Hook_CTaskSimpleSayAudio_ProcessPed(void* self, uintptr_t, void* ped)
        {
            int32_t prevState = 0;
            do
            {
                prevState = Field<int32_t>(self, 0x14);
                switch (prevState)
                {
                case 0:
                    Field<int32_t>(self, 0x14) = 1;
                    break;
                case 1:
                {
                    const float t = Field<float>(self, 0x3C);
                    if (0.0f < t)
                        Field<float>(self, 0x3C) = t - Core::StaticRef<float>(0x011DDE7C);
                    else
                        Field<int32_t>(self, 0x14) = 2;
                    break;
                }
                case 2:
                    Core::Hook::CallMethod<void>(
                        0x00A5AA70,
                        PtrAt(ped, 0x580),
                        PtrAt(self, 0x1C),
                        1,
                        0,
                        0,
                        -1,
                        0,
                        0,
                        1.0f,
                        0,
                        0);
                    Field<int32_t>(self, 0x14) = 3;
                    break;
                case 3:
                    if (!Core::Hook::CallMethod<bool>(0x00A58510, PtrAt(ped, 0x580)))
                        Field<int32_t>(self, 0x14) = 4;
                    break;
                case 4:
                {
                    const float t = Field<float>(self, 0x40);
                    if (0.0f < t)
                        Field<float>(self, 0x40) = t - Core::StaticRef<float>(0x011DDE7C);
                    else
                        Field<int32_t>(self, 0x14) = 5;
                    break;
                }
                case 5:
                    Core::Hook::CallMethod<void>(0x0089D8D0, ped);
                    return true;
                default:
                    break;
                }
            } while (prevState != Field<int32_t>(self, 0x14));

            uint8_t* target = Field<uint8_t*>(self, 0x44);
            if (target)
            {
                uint8_t* targetMat = Field<uint8_t*>(target, 0x20);
                const float* targetPos = targetMat
                    ? reinterpret_cast<const float*>(targetMat + 0x30)
                    : reinterpret_cast<const float*>(target + 0x10);
                const float* pedPos = reinterpret_cast<const float*>(Field<uint8_t*>(ped, 0x20) + 0x30);

                const float dir = Core::Hook::Call<float>(0x00A4E320, targetPos[0], targetPos[1], pedPos[0], pedPos[1]);
                const float normDir = Core::Hook::Call<float>(0x00A4E400, dir);
                Core::Hook::CallMethod<void>(0x0089D110, ped, normDir);
                Field<float>(ped, 0xAB8) = Field<float>(self, 0x48) * Core::StaticRef<float>(0x00DB0870);

                uint8_t* targetEntity = Field<uint8_t*>(self, 0x44);
                if ((Field<uint32_t>(targetEntity, 0x28) & 0x3C0u) == 0xC0u)
                {
                    Core::Hook::CallMethod<void>(
                        0x00959CC0,
                        PtrAt(ped, 0xBC0),
                        "CTaskSimpleSayAudio",
                        0,
                        targetEntity,
                        0x64,
                        0x4B5,
                        0,
                        0,
                        0x1F4,
                        0x1F4,
                        1);
                }
            }
            return false;
        }

        // =========================================================================
        // CTaskSimpleSetCharDecisionMaker
        // =========================================================================

        // 0x00B86750 | slot[1]
        void* __fastcall Hook_CTaskSimpleSetCharDecisionMaker_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            const uint32_t dm = Field<uint32_t>(self, 0x14);
            Core::Hook::CallMethod<void>(0x00A28AD0, mem);
            Field<uint32_t>(mem, 0x14) = dm;
            SetVTable(mem, CTaskSimpleSetCharDecisionMaker::VTABLE);
            return mem;
        }

        // 0x00B83E90 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleSetCharDecisionMaker_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(271);
        }

        // 0x00A1F000 | slot[5]
        bool __fastcall Hook_CTaskSimpleSetCharDecisionMaker_MakeAbortable(void* self, uintptr_t, void* ped, int32_t /*priority*/, void* /*event*/)
        {
            CallVMethod<bool>(self, 17, ped);
            return true;
        }

        // 0x00A1EFE0 | slot[17]
        bool __fastcall Hook_CTaskSimpleSetCharDecisionMaker_ProcessPed(void* self, uintptr_t, void* ped)
        {
            Core::Hook::CallMethod<void>(0x009C22C0, Field<void*>(ped, 0x224), Field<uint32_t>(self, 0x14));
            return true;
        }

        // =========================================================================
        // CTaskSimpleShakeFist
        // =========================================================================

        // 0x00ABC380 | slot[0]
        void* __fastcall Hook_CTaskSimpleShakeFist_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00ABB7D0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00ABC240 | slot[1]
        void* __fastcall Hook_CTaskSimpleShakeFist_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(0x00ABB790, mem, Field<void*>(self, 0x1C));
        }

        // 0x00ABB7C0 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleShakeFist_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(302);
        }

        // 0x00ABB810 | slot[5]
        bool __fastcall Hook_CTaskSimpleShakeFist_MakeAbortable(void* self, uintptr_t, void* /*ped*/, int32_t priority, void* /*event*/)
        {
            void* animAssoc = Field<void*>(self, 0x18);
            if (priority != 1 && priority != 2)
            {
                if (animAssoc)
                    Core::Hook::CallMethod<void>(0x00A4DBC0, animAssoc, Core::StaticRef<float>(0x00D886BC));
                return false;
            }
            if (animAssoc)
            {
                Core::Hook::CallMethod<void>(0x00A4DBC0, animAssoc, Core::StaticRef<float>(0x00D886BC));
                Core::Hook::CallMethod<void>(0x00A4C350, Field<void*>(self, 0x18), self);
                Field<void*>(self, 0x18) = nullptr;
            }
            return true;
        }

        // 0x00CF7480 | CTaskSimpleShakeFist / CTaskSimpleTired::slot[14]
        void* __fastcall Hook_CTaskSimpleShakeFistTired_GetAnimBlendAssoc(void* self, uintptr_t)
        {
            return Field<void*>(self, 0x18);
        }

        // 0x00ABC320 | slot[17]
        bool __fastcall Hook_CTaskSimpleShakeFist_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if (Field<uint8_t>(self, 0x14) != 0)
                return true;

            if (!Field<void*>(self, 0x18))
                Core::Hook::CallMethod<void>(0x00ABBB00, self, ped);

            uint8_t* target = Field<uint8_t*>(self, 0x1C);
            if (target)
            {
                uint8_t* mat = Field<uint8_t*>(target, 0x20);
                void* targetPos = mat ? static_cast<void*>(mat + 0x30) : static_cast<void*>(target + 0x10);
                Core::Hook::CallMethod<void>(0x0089D130, ped, targetPos);
            }
            return false;
        }

        // =========================================================================
        // CTaskSimpleShovePed
        // =========================================================================

        // 0x00A26950 | slot[0]
        void* __fastcall Hook_CTaskSimpleShovePed_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00A1F710, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00A21EE0 | slot[1]
        void* __fastcall Hook_CTaskSimpleShovePed_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(0x00A1F6D0, mem, Field<void*>(self, 0x18));
        }

        // 0x004D4130 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleShovePed_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(318);
        }

        // 0x00A1F750 | slot[5]
        bool __fastcall Hook_CTaskSimpleShovePed_MakeAbortable(void* self, uintptr_t, void* ped, int32_t priority, void* /*event*/)
        {
            if (Field<uint8_t>(self, 0x20) != 0)
            {
                void* animAssoc = Field<void*>(self, 0x14);
                if (animAssoc)
                {
                    Core::Hook::CallMethod<void>(0x00A4C350, animAssoc, self);
                    Core::Hook::CallMethod<void>(0x00A4DBC0, Field<void*>(self, 0x14), Core::StaticRef<float>(0x00EBE00C));
                    Field<void*>(self, 0x14) = nullptr;
                }
                return true;
            }
            if (priority == 2)
            {
                void* animAssoc = Field<void*>(self, 0x14);
                if (animAssoc)
                {
                    Core::Hook::CallMethod<void>(0x00A4C350, animAssoc, self);
                    Core::Hook::CallMethod<void>(0x00A4DBC0, Field<void*>(self, 0x14), Core::StaticRef<float>(0x00EBE00C));
                    Field<void*>(self, 0x14) = nullptr;
                }
                Core::Hook::CallMethod<void>(0x008A07E0, ped, 1);
                return true;
            }
            return false;
        }

        // 0x004A10F0 | slot[14]
        void* __fastcall Hook_CTaskSimpleShovePed_GetAnimBlendAssoc(void* self, uintptr_t)
        {
            return Field<void*>(self, 0x14);
        }

        // 0x00A24EC0 | slot[17]
        bool __fastcall Hook_CTaskSimpleShovePed_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if (!Field<void*>(self, 0x14))
            {
                if (Field<uint8_t>(self, 0x20) != 0)
                    return true;

                int32_t animIdx = Field<int32_t>(self, 0x1C);
                if (animIdx == -1)
                {
                    animIdx = Core::Hook::CallMethod<int32_t>(0x00A1F7D0, self, ped);
                    Field<int32_t>(self, 0x1C) = animIdx;
                    if (animIdx == -1)
                        return true;
                }
                Core::Hook::CallMethod<void>(0x00A21920, self, ped, animIdx);
            }

            if (Field<uint8_t>(self, 0x20) == 0)
                return false;

            void* animAssoc = Field<void*>(self, 0x14);
            if (animAssoc)
            {
                Core::Hook::CallMethod<void>(0x00A4C350, animAssoc, self);
                Core::Hook::CallMethod<void>(0x00A4DBC0, Field<void*>(self, 0x14), Core::StaticRef<float>(0x00EBE00C));
                Field<void*>(self, 0x14) = nullptr;
            }
            return true;
        }

        // =========================================================================
        // CTaskSimpleShunt
        // =========================================================================

        // 0x00AA2F10 | slot[0]
        void* __fastcall Hook_CTaskSimpleShunt_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00A9DBC0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00A9FC80 | slot[1]
        void* __fastcall Hook_CTaskSimpleShunt_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(0x00A9DB60, mem, Field<void*>(self, 0x34));
        }

        // 0x00A9DBB0 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleShunt_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(836);
        }

        // 0x00A9DBF0 | slot[17]
        bool __fastcall Hook_CTaskSimpleShunt_ProcessPed(void* self, uintptr_t, void* ped)
        {
            uint8_t* veh = Field<uint8_t*>(self, 0x34);
            if (!veh)
                return true;

            if (((Field<uint32_t>(self, 0x0C) >> 2) & 1u) == 0)
            {
                int32_t animId = 0x17B;
                if (Core::Hook::CallMethod<bool>(0x009C5D60, veh, ped))
                    animId = (Core::GameCRT::Rand() < 0x3FFF) ? 0x179 : 0x17A;

                uint8_t* vehPtr = Field<uint8_t*>(self, 0x34);
                const int16_t modelIdx = Field<int16_t>(vehPtr, 0x2E);
                auto** modelArray = &Core::StaticRef<uint8_t*>(0x015F73B0);
                const uint32_t layout = Field<uint32_t>(modelArray[modelIdx], 0xC4);
                const int32_t dictIdx = Core::Hook::Call<int32_t>(
                    0x008A6E40,
                    layout,
                    &animId,
                    ped,
                    vehPtr,
                    0,
                    0,
                    0,
                    1);
                if (dictIdx == -1)
                    return true;

                if (!Core::Hook::Call<void*>(0x00909430, dictIdx, animId))
                    return true;

                Field<uint8_t>(self, 0x18) &= 0xF7u;
                Field<int16_t>(self, 0x1C) = static_cast<int16_t>(dictIdx);
                Field<int16_t>(self, 0x1E) = static_cast<int16_t>(animId);
            }

            return Core::Hook::CallMethod<bool>(0x00A62850, self, ped);
        }

        // =========================================================================
        // CTaskSimpleSidewaysDive
        // =========================================================================

        // 0x004EDC30 | slot[0]
        void* __fastcall Hook_CTaskSimpleSidewaysDive_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            SetVTable(self, CTaskSimpleSidewaysDive::VTABLE);
            Core::Hook::CallMethod<void>(0x00A28AE0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x004EDBE0 | slot[1]
        void* __fastcall Hook_CTaskSimpleSidewaysDive_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            const uint32_t dir = Field<uint32_t>(self, 0x14);
            Core::Hook::CallMethod<void>(0x00A28AD0, mem);
            Field<uint32_t>(mem, 0x14) = dir;
            SetVTable(mem, CTaskSimpleSidewaysDive::VTABLE);
            return mem;
        }

        // 0x004EDC20 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleSidewaysDive_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(519);
        }

        // 0x00AB4CC0 | slot[5]
        bool __fastcall Hook_CTaskSimpleSidewaysDive_MakeAbortable(void* /*self*/, uintptr_t, void* /*ped*/, int32_t priority, void* event)
        {
            if (priority == 1)
            {
                if (!event || !CallVMethod<bool>(event, 6))
                    return false;
            }
            return true;
        }

        // 0x00AB4CF0 | slot[17]
        bool __fastcall Hook_CTaskSimpleSidewaysDive_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if (((Field<uint32_t>(self, 0x0C) >> 2) & 1u) == 0)
            {
                const uint32_t animId = (Field<uint32_t>(self, 0x14) != 0) ? 0xB8u : 0xB7u;
                if (Core::Hook::Call<void*>(0x00909430, 0x8A, animId))
                {
                    Core::Hook::CallMethod<void>(
                        0x00A28910,
                        self,
                        ped,
                        0x8A,
                        animId,
                        Core::StaticRef<float>(0x00DCB2A0),
                        1);
                }
            }

            uint8_t* animAssoc = Field<uint8_t*>(self, 0x10);
            if (!animAssoc)
                return true;

            if (!CallVMethod<bool>(ped, 74) ||
                !Core::Hook::CallMethod<bool>(0x0089C780, ped) ||
                (Field<uint32_t>(Field<uint8_t*>(self, 0x10), 0x74) & 0x4000u) == 0)
            {
                return false;
            }

            Core::Hook::CallMethod<void>(0x00A28710, self, Core::StaticRef<float>(0x00EBE008));
            return true;
        }

        // =========================================================================
        // CTaskSimpleSitDown
        // =========================================================================

        // 0x00A250E0 | slot[0]
        void* __fastcall Hook_CTaskSimpleSitDown_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00A1DDC0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00A21B00 | slot[1]
        void* __fastcall Hook_CTaskSimpleSitDown_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;

            void* optPos = (Field<uint8_t>(self, 0x75) != 0) ? PtrAt(self, 0x20) : nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00A1FFC0,
                mem,
                Field<uint32_t>(self, 0x68),
                Field<uint32_t>(self, 0x6C),
                Field<uint32_t>(self, 0x64),
                Field<float>(self, 0x70),
                PtrAt(self, 0x40),
                PtrAt(self, 0x50),
                optPos);
        }

        // 0x00A1DE00 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleSitDown_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(220);
        }

        // 0x00A1DE10 | slot[5]
        bool __fastcall Hook_CTaskSimpleSitDown_MakeAbortable(void* self, uintptr_t, void* /*ped*/, int32_t priority, void* /*event*/)
        {
            if (priority != 2)
                return false;

            void* animAssoc = Field<void*>(self, 0x60);
            if (animAssoc)
            {
                Core::Hook::CallMethod<void>(0x00A4DBC0, animAssoc, Core::StaticRef<float>(0x00EBE00C));
                Core::Hook::CallMethod<void>(0x00A4C350, Field<void*>(self, 0x60), self);
                Field<void*>(self, 0x60) = nullptr;
            }
            return true;
        }

        // 0x00A22400 | slot[17]
        bool __fastcall Hook_CTaskSimpleSitDown_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if (((Field<uint32_t>(self, 0x0C) >> 2) & 1u) == 0)
            {
                uint8_t* mat = Field<uint8_t*>(ped, 0x20);
                Field<float>(self, 0x30) = Field<float>(mat, 0x30);
                Field<float>(self, 0x34) = Field<float>(mat, 0x34);
                Field<float>(self, 0x38) = Field<float>(mat, 0x38);
                Field<float>(self, 0x3C) = Field<float>(mat, 0x3C);
            }

            if (Field<uint8_t>(self, 0x74) != 0)
            {
                void* loopAnim = Field<void*>(self, 0x64);
                if (loopAnim)
                {
                    Core::Hook::CallMethod<void>(
                        0x0089D950,
                        ped,
                        loopAnim,
                        0,
                        0x3505,
                        PtrAt(self, 0x40),
                        Field<float>(self, 0x70),
                        0.0f);
                }
                return true;
            }

            if (!Field<void*>(self, 0x60))
                Core::Hook::CallMethod<void>(0x00A20090, self, ped);

            uint8_t* sitAnim = Field<uint8_t*>(self, 0x60);
            if (!sitAnim)
                return false;

            void* loopAnim = Field<void*>(self, 0x64);
            if (loopAnim)
            {
                const float invBlend = Core::StaticRef<float>(0x00D50398) - Field<float>(sitAnim, 0x4C);
                float pos[3] = {
                    Field<float>(self, 0x40) + Field<float>(self, 0x50) * invBlend,
                    Field<float>(self, 0x44) + Field<float>(self, 0x54) * invBlend,
                    Field<float>(self, 0x48) + Field<float>(self, 0x58) * invBlend
                };
                Core::Hook::CallMethod<void>(
                    0x0089D950,
                    ped,
                    loopAnim,
                    0,
                    0x3505,
                    pos,
                    Field<float>(self, 0x70),
                    0.0f);
                return false;
            }

            if (Field<uint8_t>(self, 0x75) != 0)
            {
                const float blend = Field<float>(sitAnim, 0x4C);
                float targetPos[3] = {
                    Field<float>(self, 0x30) + (Field<float>(self, 0x40) + Field<float>(self, 0x20) - Field<float>(self, 0x30)) * blend,
                    Field<float>(self, 0x34) + (Field<float>(self, 0x44) + Field<float>(self, 0x24) - Field<float>(self, 0x34)) * blend,
                    Field<float>(self, 0x38) + (Field<float>(self, 0x48) + Field<float>(self, 0x28) - Field<float>(self, 0x38)) * blend
                };
                CallVMethod<void>(ped, 2, targetPos, 0, 1);

                uint8_t* mat = Field<uint8_t*>(ped, 0x20);
                float heading = 0.0f;
                if (mat)
                {
                    const float negBx = Core::StaticRef<float>(0x00EBDED0) - Field<float>(mat, 0x10);
                    const float by = Field<float>(mat, 0x14);
                    heading = static_cast<float>(std::atan2(static_cast<double>(negBx), static_cast<double>(by)));
                }
                else
                {
                    heading = Field<float>(ped, 0x1C);
                }
                Core::Hook::CallMethod<void>(0x0089D9C0, ped, 0x1505, mat + 0x30, heading, 0.0f);
            }
            return false;
        }

        // =========================================================================
        // CTaskSimpleStandUp
        // =========================================================================

        // 0x00A25140 | slot[0]
        void* __fastcall Hook_CTaskSimpleStandUp_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00A1DF90, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00A21BD0 | slot[1]
        void* __fastcall Hook_CTaskSimpleStandUp_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(
                0x00A1DF60,
                mem,
                Field<uint32_t>(self, 0x18),
                Field<uint32_t>(self, 0x1C));
        }

        // 0x004D1790 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleStandUp_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(222);
        }

        // 0x00A1DFC0 | slot[5]
        bool __fastcall Hook_CTaskSimpleStandUp_MakeAbortable(void* self, uintptr_t, void* /*ped*/, int32_t priority, void* /*event*/)
        {
            if (priority == 2)
            {
                void* animAssoc = Field<void*>(self, 0x14);
                if (animAssoc)
                {
                    Core::Hook::CallMethod<void>(0x00A4DBC0, animAssoc, Core::StaticRef<float>(0x00EBE00C));
                    Core::Hook::CallMethod<void>(0x00A4C350, Field<void*>(self, 0x14), self);
                    Field<void*>(self, 0x14) = nullptr;
                }
                return true;
            }
            if (priority == 1)
            {
                uint8_t* animAssoc = Field<uint8_t*>(self, 0x14);
                if (animAssoc)
                {
                    Field<uint32_t>(animAssoc, 4) |= 0x4000u;
                    Core::Hook::CallMethod<void>(0x00A4DBC0, Field<void*>(self, 0x14), Core::StaticRef<float>(0x00D886BC));
                }
                return true;
            }
            return false;
        }

        // 0x00A202A0 | slot[17]
        bool __fastcall Hook_CTaskSimpleStandUp_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if (Field<uint8_t>(self, 0x20) != 0)
                return true;
            if (!Field<void*>(self, 0x14))
                Core::Hook::CallMethod<void>(0x00A1E050, self, ped);
            return false;
        }

        // =========================================================================
        // CTaskSimpleTakeOffHelmet
        // =========================================================================

        // 0x00ABC440 | slot[0]
        void* __fastcall Hook_CTaskSimpleTakeOffHelmet_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00ABBAC0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00ABC300 | slot[1]
        void* __fastcall Hook_CTaskSimpleTakeOffHelmet_Clone(void* /*self*/, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(0x00ABBA90, mem);
        }

        // 0x00ABBAB0 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleTakeOffHelmet_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(326);
        }

        // 0x00ABBF80 | slot[5]
        bool __fastcall Hook_CTaskSimpleTakeOffHelmet_MakeAbortable(void* self, uintptr_t, void* ped, int32_t priority, void* event)
        {
            if (priority < 1 && (!event || !CallVMethod<bool>(event, 6)))
                return false;

            if (Field<void*>(self, 0x10) && priority == 2)
                Core::Hook::CallMethod<void>(0x00A28710, self, Core::StaticRef<float>(0x00EBE00C));

            Core::Hook::CallMethod<void>(0x00ABBAD0, self, ped);
            Field<int32_t>(self, 0x14) = 4;
            return true;
        }

        // 0x00ABBFE0 | slot[17]
        bool __fastcall Hook_CTaskSimpleTakeOffHelmet_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if (Field<uint8_t>(ped, 0x218) == 0 && Field<uint8_t>(ped, 0x219) != 0)
            {
                uint8_t* pad = Core::Hook::CallMethod<uint8_t*>(0x009BE5D0, ped);
                if (pad)
                {
                    bool forceExit = false;
                    if (static_cast<uint8_t>(Field<uint8_t>(pad, 0x26DE) ^ Field<uint8_t>(pad, 0x26DC)) > 0x7Fu ||
                        Core::Hook::Call<bool>(0x009B3B00, 1) ||
                        Core::Hook::Call<bool>(0x009ADB90))
                    {
                        forceExit = true;
                    }
                    else
                    {
                        const float* pedPos = reinterpret_cast<const float*>(Field<uint8_t*>(ped, 0x20) + 0x10);
                        float pos[3] = { pedPos[0], pedPos[1], pedPos[2] };
                        const uint8_t vA = Field<uint8_t>(pad, 0x26CC);
                        const uint8_t vC = Field<uint8_t>(pad, 0x26CE);
                        const uint8_t vD = Field<uint8_t>(pad, 0x26CF);
                        if (static_cast<uint8_t>(vC ^ vA) > 0x7Fu &&
                            static_cast<uint8_t>(vD ^ vA) <= 0x7Fu &&
                            Core::Hook::Call<void*>(0x0087A840, ped, pos, 0) != nullptr)
                        {
                            forceExit = true;
                        }
                    }

                    if (forceExit)
                        Field<int32_t>(self, 0x14) = 4;
                }
            }

            switch (Field<int32_t>(self, 0x14))
            {
            case 0:
                if (!Core::Hook::CallMethod<bool>(0x008A5700, ped) ||
                    !Core::Hook::Call<void*>(0x00909430, 0, 9))
                {
                    Field<int32_t>(self, 0x14) = 4;
                    return false;
                }
                Core::Hook::CallMethod<void>(0x008AC9D0, ped, -1);
                if (Core::Hook::CallMethod<bool>(
                        0x00A28910,
                        self,
                        ped,
                        0,
                        9,
                        Core::StaticRef<float>(0x00D5829C),
                        1))
                {
                    Field<int32_t>(self, 0x14) = 1;
                }
                return false;
            case 1:
            {
                uint8_t* animAssoc = Field<uint8_t*>(self, 0x10);
                if (!animAssoc)
                {
                    Field<int32_t>(self, 0x14) = 4;
                    return false;
                }
                if (((Field<uint32_t>(animAssoc, 0x74) >> 0xB) & 1u) != 0 ||
                    (Core::Hook::CallMethod<int32_t>(0x00A4CAC0, animAssoc, 0x800, 0.0f, 1.0f) == 0 &&
                     Field<float>(Field<uint8_t*>(self, 0x10), 0x4C) > Core::StaticRef<float>(0x00D79274)))
                {
                    Core::Hook::CallMethod<void>(0x008AC9D0, ped, 5);
                    Field<int32_t>(self, 0x14) = 2;
                }
                return false;
            }
            case 2:
            {
                uint8_t* animAssoc = Field<uint8_t*>(self, 0x10);
                if (!animAssoc)
                {
                    Field<int32_t>(self, 0x14) = 4;
                    return false;
                }
                Core::Hook::CallMethod<void>(0x008AC9D0, ped, 5);
                animAssoc = Field<uint8_t*>(self, 0x10);
                if (((Field<uint32_t>(animAssoc, 0x74) >> 0xD) & 1u) != 0 ||
                    (Core::Hook::CallMethod<int32_t>(0x00A4CAC0, animAssoc, 0x2000, 0.0f, 1.0f) == 0 &&
                     Field<float>(Field<uint8_t*>(self, 0x10), 0x4C) > Core::StaticRef<float>(0x00D85DB0)))
                {
                    Core::Hook::CallMethod<void>(0x008AA480, ped, 1);
                    Field<int32_t>(self, 0x14) = 3;
                }
                return false;
            }
            case 3:
                if (!Field<void*>(self, 0x10) ||
                    Core::Hook::CallMethod<float>(0x0089CF80, ped) > 1.0f)
                {
                    Field<int32_t>(self, 0x14) = 4;
                }
                return false;
            case 4:
                Core::Hook::CallMethod<void>(0x00ABBAD0, self, ped);
                return true;
            default:
                return false;
            }
        }

        // =========================================================================
        // CTaskSimpleTired
        // =========================================================================

        // 0x00A250B0 | slot[0]
        void* __fastcall Hook_CTaskSimpleTired_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00A1DD20, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00A21AD0 | slot[1]
        void* __fastcall Hook_CTaskSimpleTired_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(0x00A1DCF0, mem, Field<uint32_t>(self, 0x14));
        }

        // 0x004D1660 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleTired_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(219);
        }

        // 0x00A1DD80 | slot[5]
        bool __fastcall Hook_CTaskSimpleTired_MakeAbortable(void* self, uintptr_t, void* ped, int32_t /*priority*/, void* /*event*/)
        {
            void* animAssoc = Field<void*>(self, 0x18);
            if (animAssoc)
            {
                if (animAssoc == Core::Hook::CallMethod<void*>(0x009EBF50, Field<void*>(ped, 0x78), 0))
                    Core::Hook::CallMethod<void>(0x00A4DBC0, animAssoc, Core::StaticRef<float>(0x00D886BC));
            }
            return true;
        }

        // 0x00A1FF50 | slot[17]
        bool __fastcall Hook_CTaskSimpleTired_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if (!Field<void*>(self, 0x18))
                Core::Hook::CallMethod<void>(0x00A1DD30, self, ped);

            if (Field<uint8_t>(self, 0x24) == 0)
                return false;

            if (Field<uint8_t>(self, 0x25) != 0)
            {
                Field<uint32_t>(self, 0x1C) = Core::StaticRef<uint32_t>(0x011DDE74);
                Field<uint8_t>(self, 0x25) = 0;
            }

            if (static_cast<int32_t>(Field<int32_t>(self, 0x20) + Field<int32_t>(self, 0x1C)) <=
                Core::StaticRef<int32_t>(0x011DDE74))
            {
                if ((Field<uint8_t>(self, 0x0C) & 1u) == 0)
                {
                    if (CallVMethod<bool>(self, 5, ped, 0, nullptr))
                        Field<uint32_t>(self, 0x0C) |= 2u;
                }
                return true;
            }
            return false;
        }

        // =========================================================================
        // CTaskSimpleWaitForBus
        // =========================================================================

        // 0x00A26060 | slot[0]
        void* __fastcall Hook_CTaskSimpleWaitForBus_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00A1E4E0, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00A21D40 | slot[1]
        void* __fastcall Hook_CTaskSimpleWaitForBus_Clone(void* /*self*/, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(0x00A1E4B0, mem);
        }

        // 0x00A1E4D0 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleWaitForBus_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(238);
        }

        // 0x00A1E4F0 | slot[17]
        bool __fastcall Hook_CTaskSimpleWaitForBus_ProcessPed(void* self, uintptr_t, void* ped)
        {
            uint8_t* scannerVehs = Field<uint8_t*>(ped, 0x224) + 0x10C;
            for (int32_t i = 0; i < 0x10; ++i)
            {
                uint8_t* veh = reinterpret_cast<uint8_t**>(scannerVehs)[i];
                if (!veh || (Field<uint8_t>(veh, 0xF65) & 8u) == 0)
                    continue;

                float velBuf[4] = {};
                const float* vel = CallVMethod<float*>(veh, 59, velBuf);
                const float speedSq = vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2];
                if (Core::StaticRef<float>(0x00D86A1C) > speedSq)
                {
                    const int32_t passengers = Core::Hook::CallMethod<int32_t>(0x009C6CF0, veh);
                    const int32_t maxOther = static_cast<int32_t>(Field<uint8_t>(veh, 0x10C0)) - 1;
                    if (passengers < maxOther)
                    {
                        Field<void*>(self, 0x14) = veh;
                        return true;
                    }
                }
            }
            return false;
        }

        // =========================================================================
        // CTaskSimpleWaitUntilAreaCodesMatch
        // =========================================================================

        // 0x00A26510 | slot[0]
        void* __fastcall Hook_CTaskSimpleWaitUntilAreaCodesMatch_DeletingDtor(void* self, uintptr_t, uint8_t flags)
        {
            Core::Hook::CallMethod<void>(0x00A1F170, self);
            if ((flags & 1u) != 0)
                TaskPoolFree(self);
            return self;
        }

        // 0x00A21E80 | slot[1]
        void* __fastcall Hook_CTaskSimpleWaitUntilAreaCodesMatch_Clone(void* self, uintptr_t)
        {
            void* mem = TaskPoolAlloc();
            if (!mem)
                return nullptr;
            return Core::Hook::CallMethod<void*>(0x00A1F120, mem, Field<uint32_t>(self, 0x50));
        }

        // 0x00A1F160 | slot[3]
        eTaskType __fastcall Hook_CTaskSimpleWaitUntilAreaCodesMatch_GetTaskType(void* /*self*/, uintptr_t)
        {
            return static_cast<eTaskType>(1307);
        }

        // 0x00A9D010 | slot[5]
        bool __fastcall Hook_CTaskSimpleWaitUntilAreaCodesMatch_MakeAbortable(void* /*self*/, uintptr_t, void* /*ped*/, int32_t priority, void* /*event*/)
        {
            return priority == 2;
        }

        // 0x00A211C0 | slot[17]
        bool __fastcall Hook_CTaskSimpleWaitUntilAreaCodesMatch_ProcessPed(void* self, uintptr_t, void* ped)
        {
            if (!Field<void*>(self, 0x50))
                return true;
            if ((Field<uint8_t>(ped, 0x26C) & 4u) != 0)
                return false;
            return Core::Hook::CallMethod<bool>(0x00A1FCC0, self, ped);
        }
    } // namespace

    void InstallTasksSimpleMiscHooks()
    {
        // Note: Base/shared CTask & COMDAT stubs already hooked in Task.cpp / earlier modules are NOT re-hooked:
        // 0x004388B0, 0x00550FF0, 0x0055A850, 0x005765B0, 0x005FDCD0, 0x006619B0,
        // 0x00707920, 0x00720F80, 0x00A1E350, 0x00A287D0 (,H), 0x00A28CC0 (,H), 0x00A6DD70,
        // 0x009AE3C0, 0x009F0A20, 0x008B8740, 0x0092C4D0, 0x004D7030.
        // Note: 0x00C63A10 is a jmp thunk to 0x00C5E6E0 (hooked below); 0x00C64680 is a jmp thunk to external sub_C5E7B0.
        // Note: 0x004486C0, 0x00448A90, 0x00448B30 (CTaskSimpleAssessInjuredPed) are skipped due to LTCG ESI-thiscall callees.

        // Shared anim / base NM stubs (installed once)
        // _purecall stub — do not hook globally
        // Core::Hook::Install(0x00401210, reinterpret_cast<void*>(&Hook_CTaskSimpleNM_UnimplementedCloneOrType));
        // Already hooked in TasksVehicleDrive.cpp:5710..5711 (CTaskSimpleStartCar)
        // Core::Hook::Install(0x00448430, reinterpret_cast<void*>(&Hook_CTaskSimpleAnim_GetControlPriority));
        // Core::Hook::Install(0x00448440, reinterpret_cast<void*>(&Hook_CTaskSimpleAnim_GetAnimBlendAssoc));
        Core::Hook::Install(0x00A62750, reinterpret_cast<void*>(&Hook_CTaskSimpleAnim_MakeAbortable));
        Core::Hook::Install(0x00A636C0, reinterpret_cast<void*>(&Hook_CTaskSimpleAnim_DeletingDtor));
        Core::Hook::Install(0x0045AB30, reinterpret_cast<void*>(&Hook_CTaskSimpleCowerHandsUp_DeletingDtor));
        Core::Hook::Install(0x0045AA90, reinterpret_cast<void*>(&Hook_CTaskSimpleAnim30_GetTaskType));
        Core::Hook::Install(0x00A62850, reinterpret_cast<void*>(&Hook_CTaskSimpleAnim_ProcessPed));

        // CTaskSimpleAffectSecondaryBehaviour
        Core::Hook::Install(0x00ABC3B0, reinterpret_cast<void*>(&Hook_CTaskSimpleAffectSecondaryBehaviour_DeletingDtor));
        Core::Hook::Install(0x00ABC270, reinterpret_cast<void*>(&Hook_CTaskSimpleAffectSecondaryBehaviour_Clone));
        Core::Hook::Install(0x00ABB8A0, reinterpret_cast<void*>(&Hook_CTaskSimpleAffectSecondaryBehaviour_GetTaskType));
        Core::Hook::Install(0x00ABBB60, reinterpret_cast<void*>(&Hook_CTaskSimpleAffectSecondaryBehaviour_ProcessPed));

        // CTaskSimpleAssessInjuredPed
        Core::Hook::Install(0x00448700, reinterpret_cast<void*>(&Hook_CTaskSimpleAssessInjuredPed_GetTaskType));
        Core::Hook::Install(0x00448D30, reinterpret_cast<void*>(&Hook_CTaskSimpleAssessInjuredPed_MakeAbortable));
        Core::Hook::Install(0x004486F0, reinterpret_cast<void*>(&Hook_CTaskSimpleAssessInjuredPed_GetControlPriority));

        // CTaskSimpleBeHit
        Core::Hook::Install(0x00A9B480, reinterpret_cast<void*>(&Hook_CTaskSimpleBeHit_DeletingDtor));
        Core::Hook::Install(0x00A99DC0, reinterpret_cast<void*>(&Hook_CTaskSimpleBeHit_Clone));
        Core::Hook::Install(0x00A96AA0, reinterpret_cast<void*>(&Hook_CTaskSimpleBeHit_GetTaskType));
        Core::Hook::Install(0x00A96B00, reinterpret_cast<void*>(&Hook_CTaskSimpleBeHit_MakeAbortable));
        Core::Hook::Install(0x008B4D80, reinterpret_cast<void*>(&Hook_CTaskSimpleBeHit_GetAnimBlendAssoc));
        Core::Hook::Install(0x00A96C20, reinterpret_cast<void*>(&Hook_CTaskSimpleBeHit_ProcessPed));

        // CTaskSimpleBlendFromNM
        Core::Hook::Install(0x00C66B60, reinterpret_cast<void*>(&Hook_CTaskSimpleBlendFromNM_DeletingDtor));
        Core::Hook::Install(0x00C65710, reinterpret_cast<void*>(&Hook_CTaskSimpleBlendFromNM_Clone));
        Core::Hook::Install(0x00C5D860, reinterpret_cast<void*>(&Hook_CTaskSimpleBlendFromNM_GetTaskType));
        Core::Hook::Install(0x00C5D8E0, reinterpret_cast<void*>(&Hook_CTaskSimpleBlendFromNM_MakeAbortable));
        Core::Hook::Install(0x00C68190, reinterpret_cast<void*>(&Hook_CTaskSimpleBlendFromNM_ProcessPed));

        // CTaskSimpleClearLookAt
        Core::Hook::Install(0x00A26120, reinterpret_cast<void*>(&Hook_CTaskSimpleClearLookAt_DeletingDtor));
        Core::Hook::Install(0x00A21DE0, reinterpret_cast<void*>(&Hook_CTaskSimpleClearLookAt_Clone));
        Core::Hook::Install(0x004D2D60, reinterpret_cast<void*>(&Hook_CTaskSimpleClearLookAt_GetTaskType));
        Core::Hook::Install(0x00A1EAD0, reinterpret_cast<void*>(&Hook_CTaskSimpleClearLookAt_ProcessPed));

        // CTaskSimpleCower
        Core::Hook::Install(0x0045AAE0, reinterpret_cast<void*>(&Hook_CTaskSimpleCower_Clone));

        // CTaskSimpleDead
        Core::Hook::Install(0x00AC0B30, reinterpret_cast<void*>(&Hook_CTaskSimpleDead_DeletingDtor));
        Core::Hook::Install(0x00ABE0D0, reinterpret_cast<void*>(&Hook_CTaskSimpleDead_Clone));
        Core::Hook::Install(0x00ABC850, reinterpret_cast<void*>(&Hook_CTaskSimpleDead_GetTaskType));
        Core::Hook::Install(0x00ABDBC0, reinterpret_cast<void*>(&Hook_CTaskSimpleDead_MakeAbortable));
        Core::Hook::Install(0x00ABC860, reinterpret_cast<void*>(&Hook_CTaskSimpleDead_GetControlPriority));
        Core::Hook::Install(0x00ABFAE0, reinterpret_cast<void*>(&Hook_CTaskSimpleDead_CreateFirstSubTask));
        Core::Hook::Install(0x00AC1430, reinterpret_cast<void*>(&Hook_CTaskSimpleDead_ProcessPed));

        // CTaskSimpleDie
        Core::Hook::Install(0x00AC0380, reinterpret_cast<void*>(&Hook_CTaskSimpleDie_DeletingDtor));
        Core::Hook::Install(0x00ABDFD0, reinterpret_cast<void*>(&Hook_CTaskSimpleDie_Clone));
        Core::Hook::Install(0x00ABC560, reinterpret_cast<void*>(&Hook_CTaskSimpleDie_GetTaskType));
        Core::Hook::Install(0x00ABCBB0, reinterpret_cast<void*>(&Hook_CTaskSimpleDie_MakeAbortable));
        // Already hooked in TasksCombatArrest.cpp:5689 (CTaskSimpleArrestPed)
        // Core::Hook::Install(0x00ABC570, reinterpret_cast<void*>(&Hook_CTaskSimpleDie_GetAnimBlendAssoc));
        Core::Hook::Install(0x00ABE1D0, reinterpret_cast<void*>(&Hook_CTaskSimpleDie_ProcessPed));

        // CTaskSimpleDuck
        Core::Hook::Install(0x00ABC3E0, reinterpret_cast<void*>(&Hook_CTaskSimpleDuck_DeletingDtor));
        Core::Hook::Install(0x00ABC2B0, reinterpret_cast<void*>(&Hook_CTaskSimpleDuck_Clone));
        Core::Hook::Install(0x004D6590, reinterpret_cast<void*>(&Hook_CTaskSimpleDuck_GetTaskType));
        Core::Hook::Install(0x00ABB920, reinterpret_cast<void*>(&Hook_CTaskSimpleDuck_MakeAbortable));
        Core::Hook::Install(0x00ABBC00, reinterpret_cast<void*>(&Hook_CTaskSimpleDuck_ProcessPed));

        // CTaskSimpleDuckToggle
        Core::Hook::Install(0x00A25050, reinterpret_cast<void*>(&Hook_CTaskSimpleDuckToggle_DeletingDtor));
        Core::Hook::Install(0x00A21A20, reinterpret_cast<void*>(&Hook_CTaskSimpleDuckToggle_Clone));
        Core::Hook::Install(0x00A1D7B0, reinterpret_cast<void*>(&Hook_CTaskSimpleDuckToggle_GetTaskType));
        Core::Hook::Install(0x00A1D7D0, reinterpret_cast<void*>(&Hook_CTaskSimpleDuckToggle_ProcessPed));

        // CTaskSimpleHandsUp
        Core::Hook::Install(0x004484A0, reinterpret_cast<void*>(&Hook_CTaskSimpleHandsUp_Clone));
        Core::Hook::Install(0x00448450, reinterpret_cast<void*>(&Hook_CTaskSimpleHandsUp_GetTaskType));
        Core::Hook::Install(0x00A62D50, reinterpret_cast<void*>(&Hook_CTaskSimpleHandsUp_ProcessPed));

        // CTaskSimpleHitFromBack / Front / Left / Right / Wall
        Core::Hook::Install(0x00AAB5C0, reinterpret_cast<void*>(&Hook_CTaskSimpleHitFromBack_Clone));
        Core::Hook::Install(0x00ABDEB0, reinterpret_cast<void*>(&Hook_CTaskSimpleHitFromFront_Clone));
        Core::Hook::Install(0x00ABDF10, reinterpret_cast<void*>(&Hook_CTaskSimpleHitFromLeft_Clone));
        Core::Hook::Install(0x00ABDF70, reinterpret_cast<void*>(&Hook_CTaskSimpleHitFromRight_Clone));
        Core::Hook::Install(0x009F38D0, reinterpret_cast<void*>(&Hook_CTaskSimpleHitWall_Clone));

        // CTaskSimpleHitHead
        Core::Hook::Install(0x00AAC2C0, reinterpret_cast<void*>(&Hook_CTaskSimpleHitHead_DeletingDtor));
        Core::Hook::Install(0x00AAB620, reinterpret_cast<void*>(&Hook_CTaskSimpleHitHead_Clone));
        Core::Hook::Install(0x00AAA750, reinterpret_cast<void*>(&Hook_CTaskSimpleHitHead_GetTaskType));
        Core::Hook::Install(0x00AAA790, reinterpret_cast<void*>(&Hook_CTaskSimpleHitHead_MakeAbortable));
        Core::Hook::Install(0x00AAB7E0, reinterpret_cast<void*>(&Hook_CTaskSimpleHitHead_ProcessPed));

        // CTaskSimpleIK
        Core::Hook::Install(0x009543F0, reinterpret_cast<void*>(&Hook_CTaskSimpleIK_DeletingDtor));
        Core::Hook::Install(0x00957250, reinterpret_cast<void*>(&Hook_CTaskSimpleIK_Process));
        Core::Hook::Install(0x00957230, reinterpret_cast<void*>(&Hook_CTaskSimpleIK_Init));
        // Already hooked in IkManager.cpp:1398 / Train.cpp:1731
        // Core::Hook::Install(0x0094EA70, reinterpret_cast<void*>(&Hook_CTaskSimpleIK_Reset));

        // CTaskSimpleInjuredOnGroundTransition
        Core::Hook::Install(0x00AC0720, reinterpret_cast<void*>(&Hook_CTaskSimpleInjuredOnGroundTransition_DeletingDtor));
        Core::Hook::Install(0x00ABE050, reinterpret_cast<void*>(&Hook_CTaskSimpleInjuredOnGroundTransition_Clone));
        Core::Hook::Install(0x004D37D0, reinterpret_cast<void*>(&Hook_CTaskSimpleInjuredOnGroundTransition_GetTaskType));
        // Already hooked in TasksCombatArrest.cpp:5695 (CTaskSimpleCombatRoll)
        // Core::Hook::Install(0x00A787C0, reinterpret_cast<void*>(&Hook_CTaskSimpleInjuredOnGroundTransition_MakeAbortable));
        Core::Hook::Install(0x00AC0750, reinterpret_cast<void*>(&Hook_CTaskSimpleInjuredOnGroundTransition_ProcessPed));

        // CTaskSimpleLeaveGroup
        Core::Hook::Install(0x00B8EB40, reinterpret_cast<void*>(&Hook_CTaskSimpleLeaveGroup_DeletingDtor));
        Core::Hook::Install(0x00B867D0, reinterpret_cast<void*>(&Hook_CTaskSimpleLeaveGroup_Clone));
        // Already hooked in TasksCombatArrest.cpp:5751 (CTaskSimpleSetCharCombatDecisionMaker)
        // Core::Hook::Install(0x004D0910, reinterpret_cast<void*>(&Hook_CTaskSimpleLeaveGroup_GetTaskType));
        Core::Hook::Install(0x00A1F900, reinterpret_cast<void*>(&Hook_CTaskSimpleLeaveGroup_ProcessPed));

        // CTaskSimpleLoadAnimPlayAnim
        Core::Hook::Install(0x00A90560, reinterpret_cast<void*>(&Hook_CTaskSimpleLoadAnimPlayAnim_DeletingDtor));
        Core::Hook::Install(0x00A80800, reinterpret_cast<void*>(&Hook_CTaskSimpleLoadAnimPlayAnim_Clone));
        Core::Hook::Install(0x007BF3C0, reinterpret_cast<void*>(&Hook_CTaskSimpleLoadAnimPlayAnim_GetTaskType));
        Core::Hook::Install(0x00A779F0, reinterpret_cast<void*>(&Hook_CTaskSimpleLoadAnimPlayAnim_MakeAbortable));
        Core::Hook::Install(0x00A77A20, reinterpret_cast<void*>(&Hook_CTaskSimpleLoadAnimPlayAnim_ProcessPed));

        // CTaskSimpleNM & shared NM family slots (installed once)
        Core::Hook::Install(0x00C66890, reinterpret_cast<void*>(&Hook_CTaskSimpleNM_DeletingDtor));
        Core::Hook::Install(0x00C5E6E0, reinterpret_cast<void*>(&Hook_CTaskSimpleNM_MakeAbortable));
        Core::Hook::Install(0x00C58970, reinterpret_cast<void*>(&Hook_CTaskSimpleNM_HandleRagdollImpact));
        // Already hooked in TasksVehicleDrive.cpp:5673 (CTaskSimpleNMJumpRollFromRoadVehicle::ProcessPed_Impl)
        // Core::Hook::Install(0x00C5E870, reinterpret_cast<void*>(&Hook_CTaskSimpleNM_ProcessPed));
        Core::Hook::Install(0x00C59340, reinterpret_cast<void*>(&Hook_CTaskSimpleNMBraceShot_Slot21));
        Core::Hook::Install(0x00C59370, reinterpret_cast<void*>(&Hook_CTaskSimpleNM_Slot23CheckBalance));
        Core::Hook::Install(0x00C5D610, reinterpret_cast<void*>(&Hook_CTaskSimpleNM40_Slot24));

        // CTaskSimpleNMBalance
        Core::Hook::Install(0x00C669E0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMBalance_DeletingDtor));
        Core::Hook::Install(0x00C66110, reinterpret_cast<void*>(&Hook_CTaskSimpleNMBalance_Clone));
        Core::Hook::Install(0x00976260, reinterpret_cast<void*>(&Hook_CTaskSimpleNMBalance_GetTaskType));
        Core::Hook::Install(0x00C61BD0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMBalance_Slot20));
        Core::Hook::Install(0x00C61D70, reinterpret_cast<void*>(&Hook_CTaskSimpleNMBalance_Slot21));
        Core::Hook::Install(0x00C61DF0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMBalance_Slot23));
        Core::Hook::Install(0x00C5AC00, reinterpret_cast<void*>(&Hook_CTaskSimpleNMBalance_Slot24));

        // CTaskSimpleNMBrace
        Core::Hook::Install(0x00C66950, reinterpret_cast<void*>(&Hook_CTaskSimpleNMBrace_DeletingDtor));
        Core::Hook::Install(0x00C654B0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMBrace_Clone));
        Core::Hook::Install(0x00C59300, reinterpret_cast<void*>(&Hook_CTaskSimpleNMBrace_GetTaskType));
        Core::Hook::Install(0x00C5F7B0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMBrace_Slot20));
        Core::Hook::Install(0x00C592F0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMBrace_Slot24));

        // CTaskSimpleNMExplosion
        Core::Hook::Install(0x00C66A10, reinterpret_cast<void*>(&Hook_CTaskSimpleNMExplosion_DeletingDtor));
        Core::Hook::Install(0x00C65580, reinterpret_cast<void*>(&Hook_CTaskSimpleNMExplosion_Clone));
        Core::Hook::Install(0x00C5B890, reinterpret_cast<void*>(&Hook_CTaskSimpleNMExplosion_GetTaskType));

        // CTaskSimpleNMFallDown
        Core::Hook::Install(0x00C66B30, reinterpret_cast<void*>(&Hook_CTaskSimpleNMFallDown_DeletingDtor));
        Core::Hook::Install(0x00C656D0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMFallDown_Clone));
        Core::Hook::Install(0x00C5D7C0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMFallDown_GetTaskType));
        Core::Hook::Install(0x00C5D7D0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMFallDown_Slot20));

        // CTaskSimpleNMFlinch
        Core::Hook::Install(0x00C66AD0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMFlinch_DeletingDtor));
        Core::Hook::Install(0x00C65650, reinterpret_cast<void*>(&Hook_CTaskSimpleNMFlinch_Clone));
        Core::Hook::Install(0x00C5D620, reinterpret_cast<void*>(&Hook_CTaskSimpleNMFlinch_GetTaskType));
        Core::Hook::Install(0x00C640E0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMFlinch_Slot20));
        Core::Hook::Install(0x00C5D660, reinterpret_cast<void*>(&Hook_CTaskSimpleNMFlinch_Slot21));

        // CTaskSimpleNMHighFall
        Core::Hook::Install(0x00C669B0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMHighFall_DeletingDtor));
        Core::Hook::Install(0x00C65540, reinterpret_cast<void*>(&Hook_CTaskSimpleNMHighFall_Clone));
        Core::Hook::Install(0x00C5AAE0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMHighFall_GetTaskType));
        Core::Hook::Install(0x00C5AAF0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMHighFall_Slot20));
        Core::Hook::Install(0x00C5AB30, reinterpret_cast<void*>(&Hook_CTaskSimpleNMHighFall_Slot21));

        // CTaskSimpleNMOnFire
        Core::Hook::Install(0x00C66A40, reinterpret_cast<void*>(&Hook_CTaskSimpleNMOnFire_DeletingDtor));
        Core::Hook::Install(0x00C655B0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMOnFire_Clone));
        Core::Hook::Install(0x00C5C400, reinterpret_cast<void*>(&Hook_CTaskSimpleNMOnFire_GetTaskType));
        Core::Hook::Install(0x00C5C410, reinterpret_cast<void*>(&Hook_CTaskSimpleNMOnFire_Slot20));

        // CTaskSimpleNMPose
        Core::Hook::Install(0x00C66920, reinterpret_cast<void*>(&Hook_CTaskSimpleNMPose_DeletingDtor));
        Core::Hook::Install(0x00C65460, reinterpret_cast<void*>(&Hook_CTaskSimpleNMPose_Clone));
        Core::Hook::Install(0x00C590B0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMPose_GetTaskType));

        // CTaskSimpleNMRelax & CTaskSimpleNMRollUpAndRelax
        Core::Hook::Install(0x00C668C0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMRelax_DeletingDtor));
        Core::Hook::Install(0x00C653E0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMRelax_Clone));
        Core::Hook::Install(0x009A02B0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMRelax_GetTaskType));
        Core::Hook::Install(0x00C668F0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMRollUpAndRelax_DeletingDtor));
        Core::Hook::Install(0x00C65420, reinterpret_cast<void*>(&Hook_CTaskSimpleNMRollUpAndRelax_Clone));

        // CTaskSimpleNMScriptControl
        Core::Hook::Install(0x00C66A70, reinterpret_cast<void*>(&Hook_CTaskSimpleNMScriptControl_DeletingDtor));
        Core::Hook::Install(0x00C655F0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMScriptControl_Clone));
        Core::Hook::Install(0x00C5C6B0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMScriptControl_GetTaskType));
        Core::Hook::Install(0x00C5C6D0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMScriptControl_Slot20));
        Core::Hook::Install(0x00C5C740, reinterpret_cast<void*>(&Hook_CTaskSimpleNMScriptControl_Slot21));
        Core::Hook::Install(0x00C5C7B0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMScriptControl_Slot22));

        // CTaskSimpleNMShot
        Core::Hook::Install(0x00C66980, reinterpret_cast<void*>(&Hook_CTaskSimpleNMShot_DeletingDtor));
        Core::Hook::Install(0x00C654F0, reinterpret_cast<void*>(&Hook_CTaskSimpleNMShot_Clone));
        Core::Hook::Install(0x00C5A630, reinterpret_cast<void*>(&Hook_CTaskSimpleNMShot_GetTaskType));
        Core::Hook::Install(0x00C5FE90, reinterpret_cast<void*>(&Hook_CTaskSimpleNMShot_Slot20));
        Core::Hook::Install(0x00C60020, reinterpret_cast<void*>(&Hook_CTaskSimpleNMShot_Slot23));
        Core::Hook::Install(0x00C5A620, reinterpret_cast<void*>(&Hook_CTaskSimpleNMShot_Slot24));

        // CTaskSimpleNMSit
        Core::Hook::Install(0x00C66B00, reinterpret_cast<void*>(&Hook_CTaskSimpleNMSit_DeletingDtor));
        Core::Hook::Install(0x00C65690, reinterpret_cast<void*>(&Hook_CTaskSimpleNMSit_Clone));
        Core::Hook::Install(0x00C5D750, reinterpret_cast<void*>(&Hook_CTaskSimpleNMSit_GetTaskType));

        // CTaskSimpleNetworkClone
        Core::Hook::Install(0x00474210, reinterpret_cast<void*>(&Hook_CTaskSimpleNetworkClone_DeletingDtor));
        Core::Hook::Install(0x004741D0, reinterpret_cast<void*>(&Hook_CTaskSimpleNetworkClone_Clone));
        Core::Hook::Install(0x00474200, reinterpret_cast<void*>(&Hook_CTaskSimpleNetworkClone_GetTaskType));

        // CTaskSimplePickUpObject
        Core::Hook::Install(0x00CB9A90, reinterpret_cast<void*>(&Hook_CTaskSimplePickUpObject_DeletingDtor));
        Core::Hook::Install(0x00CB8EC0, reinterpret_cast<void*>(&Hook_CTaskSimplePickUpObject_Clone));
        Core::Hook::Install(0x00CB8870, reinterpret_cast<void*>(&Hook_CTaskSimplePickUpObject_GetTaskType));
        Core::Hook::Install(0x00CB88D0, reinterpret_cast<void*>(&Hook_CTaskSimplePickUpObject_MakeAbortable));
        Core::Hook::Install(0x00CB8FA0, reinterpret_cast<void*>(&Hook_CTaskSimplePickUpObject_ProcessPed));

        // CTaskSimplePlaySwatSignalAnim
        Core::Hook::Install(0x00A90530, reinterpret_cast<void*>(&Hook_CTaskSimplePlaySwatSignalAnim_DeletingDtor));
        Core::Hook::Install(0x00A807D0, reinterpret_cast<void*>(&Hook_CTaskSimplePlaySwatSignalAnim_Clone));
        Core::Hook::Install(0x00A77910, reinterpret_cast<void*>(&Hook_CTaskSimplePlaySwatSignalAnim_GetTaskType));
        // Already hooked in TasksCombatArrest.cpp:5727 (CTaskSimplePlayUpperCombatAnim)
        // Core::Hook::Install(0x00A77940, reinterpret_cast<void*>(&Hook_CTaskSimplePlaySwatSignalAnim_MakeAbortable));
        Core::Hook::Install(0x00A7D390, reinterpret_cast<void*>(&Hook_CTaskSimplePlaySwatSignalAnim_ProcessPed));

        // CTaskSimplePutDownObject
        Core::Hook::Install(0x00CB9AF0, reinterpret_cast<void*>(&Hook_CTaskSimplePutDownObject_DeletingDtor));
        Core::Hook::Install(0x00CB8EF0, reinterpret_cast<void*>(&Hook_CTaskSimplePutDownObject_Clone));
        Core::Hook::Install(0x00CB8A00, reinterpret_cast<void*>(&Hook_CTaskSimplePutDownObject_GetTaskType));
        Core::Hook::Install(0x00CB8A60, reinterpret_cast<void*>(&Hook_CTaskSimplePutDownObject_MakeAbortable));
        Core::Hook::Install(0x00CB9840, reinterpret_cast<void*>(&Hook_CTaskSimplePutDownObject_ProcessPed));

        // CTaskSimplePutOnHelmet
        Core::Hook::Install(0x00ABC410, reinterpret_cast<void*>(&Hook_CTaskSimplePutOnHelmet_DeletingDtor));
        Core::Hook::Install(0x00ABC2E0, reinterpret_cast<void*>(&Hook_CTaskSimplePutOnHelmet_Clone));
        Core::Hook::Install(0x00ABBA30, reinterpret_cast<void*>(&Hook_CTaskSimplePutOnHelmet_GetTaskType));
        Core::Hook::Install(0x00ABBCD0, reinterpret_cast<void*>(&Hook_CTaskSimplePutOnHelmet_MakeAbortable));
        Core::Hook::Install(0x00ABBD30, reinterpret_cast<void*>(&Hook_CTaskSimplePutOnHelmet_ProcessPed));

        // CTaskSimpleRunDictAnim
        Core::Hook::Install(0x00A62EC0, reinterpret_cast<void*>(&Hook_CTaskSimpleRunDictAnim_Clone));
        Core::Hook::Install(0x004D5F00, reinterpret_cast<void*>(&Hook_CTaskSimpleRunDictAnim_GetTaskType));
        Core::Hook::Install(0x00A62E40, reinterpret_cast<void*>(&Hook_CTaskSimpleRunDictAnim_ProcessPed));

        // CTaskSimpleRunNamedAnim
        Core::Hook::Install(0x00A12DD0, reinterpret_cast<void*>(&Hook_CTaskSimpleRunNamedAnim_Clone));
        Core::Hook::Install(0x004EB380, reinterpret_cast<void*>(&Hook_CTaskSimpleRunNamedAnim_GetTaskType));
        Core::Hook::Install(0x00A636F0, reinterpret_cast<void*>(&Hook_CTaskSimpleRunNamedAnim_ProcessPed));

        // CTaskSimpleRunScriptAnim
        Core::Hook::Install(0x00A62F70, reinterpret_cast<void*>(&Hook_CTaskSimpleRunScriptAnim_Clone));
        // Already hooked in TasksCombatArrest.cpp:5575 (CTaskComplexReact)
        // Core::Hook::Install(0x00A624F0, reinterpret_cast<void*>(&Hook_CTaskSimpleRunScriptAnim_GetTaskType));
        Core::Hook::Install(0x00A628B0, reinterpret_cast<void*>(&Hook_CTaskSimpleRunScriptAnim_ProcessPed));

        // CTaskSimpleSay
        Core::Hook::Install(0x00B8EA80, reinterpret_cast<void*>(&Hook_CTaskSimpleSay_DeletingDtor));
        Core::Hook::Install(0x00B86620, reinterpret_cast<void*>(&Hook_CTaskSimpleSay_Clone));
        Core::Hook::Install(0x00B83DA0, reinterpret_cast<void*>(&Hook_CTaskSimpleSay_GetTaskType));
        Core::Hook::Install(0x00B83DB0, reinterpret_cast<void*>(&Hook_CTaskSimpleSay_ProcessPed));

        // CTaskSimpleSayAudio
        Core::Hook::Install(0x00A26980, reinterpret_cast<void*>(&Hook_CTaskSimpleSayAudio_DeletingDtor));
        Core::Hook::Install(0x00A219E0, reinterpret_cast<void*>(&Hook_CTaskSimpleSayAudio_Clone));
        Core::Hook::Install(0x00A1F9B0, reinterpret_cast<void*>(&Hook_CTaskSimpleSayAudio_GetTaskType));
        Core::Hook::Install(0x00A1F9F0, reinterpret_cast<void*>(&Hook_CTaskSimpleSayAudio_MakeAbortable));
        Core::Hook::Install(0x00B83E70, reinterpret_cast<void*>(&Hook_CTaskSimpleSayAudio_GetControlPriority));
        Core::Hook::Install(0x00A1FA30, reinterpret_cast<void*>(&Hook_CTaskSimpleSayAudio_ProcessPed));

        // CTaskSimpleSetCharDecisionMaker
        Core::Hook::Install(0x00B86750, reinterpret_cast<void*>(&Hook_CTaskSimpleSetCharDecisionMaker_Clone));
        Core::Hook::Install(0x00B83E90, reinterpret_cast<void*>(&Hook_CTaskSimpleSetCharDecisionMaker_GetTaskType));
        Core::Hook::Install(0x00A1F000, reinterpret_cast<void*>(&Hook_CTaskSimpleSetCharDecisionMaker_MakeAbortable));
        Core::Hook::Install(0x00A1EFE0, reinterpret_cast<void*>(&Hook_CTaskSimpleSetCharDecisionMaker_ProcessPed));

        // CTaskSimpleShakeFist
        Core::Hook::Install(0x00ABC380, reinterpret_cast<void*>(&Hook_CTaskSimpleShakeFist_DeletingDtor));
        Core::Hook::Install(0x00ABC240, reinterpret_cast<void*>(&Hook_CTaskSimpleShakeFist_Clone));
        Core::Hook::Install(0x00ABB7C0, reinterpret_cast<void*>(&Hook_CTaskSimpleShakeFist_GetTaskType));
        Core::Hook::Install(0x00ABB810, reinterpret_cast<void*>(&Hook_CTaskSimpleShakeFist_MakeAbortable));
        // Already hooked in TasksVehicleDrive.cpp:5688 (CTaskSimpleOpenDoor)
        // Core::Hook::Install(0x00CF7480, reinterpret_cast<void*>(&Hook_CTaskSimpleShakeFistTired_GetAnimBlendAssoc));
        Core::Hook::Install(0x00ABC320, reinterpret_cast<void*>(&Hook_CTaskSimpleShakeFist_ProcessPed));

        // CTaskSimpleShovePed
        Core::Hook::Install(0x00A26950, reinterpret_cast<void*>(&Hook_CTaskSimpleShovePed_DeletingDtor));
        Core::Hook::Install(0x00A21EE0, reinterpret_cast<void*>(&Hook_CTaskSimpleShovePed_Clone));
        Core::Hook::Install(0x004D4130, reinterpret_cast<void*>(&Hook_CTaskSimpleShovePed_GetTaskType));
        Core::Hook::Install(0x00A1F750, reinterpret_cast<void*>(&Hook_CTaskSimpleShovePed_MakeAbortable));
        Core::Hook::Install(0x004A10F0, reinterpret_cast<void*>(&Hook_CTaskSimpleShovePed_GetAnimBlendAssoc));
        Core::Hook::Install(0x00A24EC0, reinterpret_cast<void*>(&Hook_CTaskSimpleShovePed_ProcessPed));

        // CTaskSimpleShunt
        Core::Hook::Install(0x00AA2F10, reinterpret_cast<void*>(&Hook_CTaskSimpleShunt_DeletingDtor));
        Core::Hook::Install(0x00A9FC80, reinterpret_cast<void*>(&Hook_CTaskSimpleShunt_Clone));
        Core::Hook::Install(0x00A9DBB0, reinterpret_cast<void*>(&Hook_CTaskSimpleShunt_GetTaskType));
        Core::Hook::Install(0x00A9DBF0, reinterpret_cast<void*>(&Hook_CTaskSimpleShunt_ProcessPed));

        // CTaskSimpleSidewaysDive
        Core::Hook::Install(0x004EDC30, reinterpret_cast<void*>(&Hook_CTaskSimpleSidewaysDive_DeletingDtor));
        Core::Hook::Install(0x004EDBE0, reinterpret_cast<void*>(&Hook_CTaskSimpleSidewaysDive_Clone));
        Core::Hook::Install(0x004EDC20, reinterpret_cast<void*>(&Hook_CTaskSimpleSidewaysDive_GetTaskType));
        Core::Hook::Install(0x00AB4CC0, reinterpret_cast<void*>(&Hook_CTaskSimpleSidewaysDive_MakeAbortable));
        Core::Hook::Install(0x00AB4CF0, reinterpret_cast<void*>(&Hook_CTaskSimpleSidewaysDive_ProcessPed));

        // CTaskSimpleSitDown
        Core::Hook::Install(0x00A250E0, reinterpret_cast<void*>(&Hook_CTaskSimpleSitDown_DeletingDtor));
        Core::Hook::Install(0x00A21B00, reinterpret_cast<void*>(&Hook_CTaskSimpleSitDown_Clone));
        Core::Hook::Install(0x00A1DE00, reinterpret_cast<void*>(&Hook_CTaskSimpleSitDown_GetTaskType));
        Core::Hook::Install(0x00A1DE10, reinterpret_cast<void*>(&Hook_CTaskSimpleSitDown_MakeAbortable));
        Core::Hook::Install(0x00A22400, reinterpret_cast<void*>(&Hook_CTaskSimpleSitDown_ProcessPed));

        // CTaskSimpleStandUp
        Core::Hook::Install(0x00A25140, reinterpret_cast<void*>(&Hook_CTaskSimpleStandUp_DeletingDtor));
        Core::Hook::Install(0x00A21BD0, reinterpret_cast<void*>(&Hook_CTaskSimpleStandUp_Clone));
        Core::Hook::Install(0x004D1790, reinterpret_cast<void*>(&Hook_CTaskSimpleStandUp_GetTaskType));
        Core::Hook::Install(0x00A1DFC0, reinterpret_cast<void*>(&Hook_CTaskSimpleStandUp_MakeAbortable));
        Core::Hook::Install(0x00A202A0, reinterpret_cast<void*>(&Hook_CTaskSimpleStandUp_ProcessPed));

        // CTaskSimpleTakeOffHelmet
        Core::Hook::Install(0x00ABC440, reinterpret_cast<void*>(&Hook_CTaskSimpleTakeOffHelmet_DeletingDtor));
        Core::Hook::Install(0x00ABC300, reinterpret_cast<void*>(&Hook_CTaskSimpleTakeOffHelmet_Clone));
        Core::Hook::Install(0x00ABBAB0, reinterpret_cast<void*>(&Hook_CTaskSimpleTakeOffHelmet_GetTaskType));
        Core::Hook::Install(0x00ABBF80, reinterpret_cast<void*>(&Hook_CTaskSimpleTakeOffHelmet_MakeAbortable));
        Core::Hook::Install(0x00ABBFE0, reinterpret_cast<void*>(&Hook_CTaskSimpleTakeOffHelmet_ProcessPed));

        // CTaskSimpleTired
        Core::Hook::Install(0x00A250B0, reinterpret_cast<void*>(&Hook_CTaskSimpleTired_DeletingDtor));
        Core::Hook::Install(0x00A21AD0, reinterpret_cast<void*>(&Hook_CTaskSimpleTired_Clone));
        Core::Hook::Install(0x004D1660, reinterpret_cast<void*>(&Hook_CTaskSimpleTired_GetTaskType));
        Core::Hook::Install(0x00A1DD80, reinterpret_cast<void*>(&Hook_CTaskSimpleTired_MakeAbortable));
        Core::Hook::Install(0x00A1FF50, reinterpret_cast<void*>(&Hook_CTaskSimpleTired_ProcessPed));

        // CTaskSimpleWaitForBus
        Core::Hook::Install(0x00A26060, reinterpret_cast<void*>(&Hook_CTaskSimpleWaitForBus_DeletingDtor));
        Core::Hook::Install(0x00A21D40, reinterpret_cast<void*>(&Hook_CTaskSimpleWaitForBus_Clone));
        Core::Hook::Install(0x00A1E4D0, reinterpret_cast<void*>(&Hook_CTaskSimpleWaitForBus_GetTaskType));
        Core::Hook::Install(0x00A1E4F0, reinterpret_cast<void*>(&Hook_CTaskSimpleWaitForBus_ProcessPed));

        // CTaskSimpleWaitUntilAreaCodesMatch
        Core::Hook::Install(0x00A26510, reinterpret_cast<void*>(&Hook_CTaskSimpleWaitUntilAreaCodesMatch_DeletingDtor));
        Core::Hook::Install(0x00A21E80, reinterpret_cast<void*>(&Hook_CTaskSimpleWaitUntilAreaCodesMatch_Clone));
        Core::Hook::Install(0x00A1F160, reinterpret_cast<void*>(&Hook_CTaskSimpleWaitUntilAreaCodesMatch_GetTaskType));
        Core::Hook::Install(0x00A9D010, reinterpret_cast<void*>(&Hook_CTaskSimpleWaitUntilAreaCodesMatch_MakeAbortable));
        Core::Hook::Install(0x00A211C0, reinterpret_cast<void*>(&Hook_CTaskSimpleWaitUntilAreaCodesMatch_ProcessPed));
    }
} // namespace Game
