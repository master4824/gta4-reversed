#include "StdInc.h"
#include "Game/TasksMoveNav.h"
#include "Game/TaskTypes.h"

#include <cmath>
#include <cstdint>
#include <cstring>

namespace Game
{
    struct TaskVec3
    {
        float x;
        float y;
        float z;
    };

    struct alignas(16) TaskVec4
    {
        float x;
        float y;
        float z;
        float w;
    };

    using CTaskVec4 = TaskVec4;

    namespace
    {
        template <typename T>
        inline T& FieldAt(void* base, std::size_t offset)
        {
            return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(base) + offset);
        }

        template <typename T>
        inline const T& FieldAt(const void* base, std::size_t offset)
        {
            return *reinterpret_cast<const T*>(reinterpret_cast<const uint8_t*>(base) + offset);
        }

        template <typename T>
        inline T* PtrAt(void* base, std::size_t offset)
        {
            return reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(base) + offset);
        }

        inline uint8_t* AsBytes(void* base)
        {
            return reinterpret_cast<uint8_t*>(base);
        }

        template <typename Ret, typename... Args>
        inline Ret CallVMethod(void* obj, std::size_t slot, Args... args)
        {
            using Fn = Ret(__thiscall*)(void*, Args...);
            auto vtbl = *reinterpret_cast<Fn**>(obj);
            return vtbl[slot](obj, args...);
        }

        inline void* TaskPoolAlloc()
        {
            void* pPool = Core::StaticRef<void*>(0x0164B01C);
            return Core::Hook::CallMethod<void*>(0x00439CB0, pPool);
        }

        inline void TaskPoolFree(void* pTask)
        {
            void* pPool = Core::StaticRef<void*>(0x0164B01C);
            Core::Hook::CallMethod<void>(0x00448300, pPool, pTask);
        }

        inline void CleanUpRef(void** ppRef)
        {
            if (ppRef && *ppRef)
            {
                Core::Hook::CallMethod<void>(0x009E6580, *ppRef, ppRef);
            }
        }

        inline void RegisterRef(void** ppRef)
        {
            if (ppRef && *ppRef)
            {
                Core::Hook::CallMethod<void>(0x009E6550, *ppRef, ppRef);
            }
        }

        inline uint32_t GameTimeMs()
        {
            return Core::StaticRef<uint32_t>(0x011DDE74);
        }

        inline float GameTimeStep()
        {
            return Core::StaticRef<float>(0x011DDE7C);
        }

        inline bool MakeTaskAbortableWrapper(void* pTask, void* pPed, int32_t priority, void* pEvent)
        {
            return Core::Hook::CallMethod<bool>(0x00438870, pTask, pPed, priority, pEvent);
        }

        inline bool IsTaskTimerExpired(void* pTimer)
        {
            return Core::Hook::CallMethod<bool>(0x00438930, pTimer);
        }

        inline void EnsureEntityMatrix(void* pEntity)
        {
            if (FieldAt<void*>(pEntity, 0x20) == nullptr)
            {
                Core::Hook::CallMethod<void>(0x009EA460, pEntity);
                Core::Hook::CallMethod<void>(0x009E9440, PtrAt<void>(pEntity, 0x10), FieldAt<void*>(pEntity, 0x20));
            }
        }

        inline float* GetEntityPosPtr(void* pEntity)
        {
            void* pMat = FieldAt<void*>(pEntity, 0x20);
            if (pMat)
            {
                return PtrAt<float>(pMat, 0x30);
            }
            return PtrAt<float>(pEntity, 0x10);
        }

        inline bool AbortSubTaskInline(void* pSubTask, void* pPed, int32_t priority, void* pEvent)
        {
            if ((FieldAt<uint8_t>(pSubTask, 0x0C) & 1) == 0)
            {
                if (!CallVMethod<bool>(pSubTask, 5, pPed, priority, pEvent))
                {
                    return false;
                }
                FieldAt<uint32_t>(pSubTask, 0x0C) |= 2u;
            }
            return true;
        }
    } // namespace

    // =========================================================================
    // CTaskComplexWander (vt = 0x00D856A4)
    // =========================================================================

    void* __thiscall CTaskComplexWander::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A0AA10, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    int32_t __thiscall CTaskComplexWander::GetTaskType()
    {
        return 912; // 0x390
    }

    bool __thiscall CTaskComplexWander::MakeAbortable(void* pPed, int32_t priority, void* pEvent)
    {
        void* pSubTask = FieldAt<void*>(this, 0x08);
        void* pMoveTask = nullptr;
        bool isCrossRoad = false;

        if (CallVMethod<int32_t>(pSubTask, 3) == 0x11D)
        {
            pMoveTask = Core::Hook::CallMethod<void*>(0x00A1D940, pSubTask, pPed);
            if (pMoveTask && CallVMethod<int32_t>(pMoveTask, 3) == 0x3B8)
            {
                isCrossRoad = true;
            }
        }

        bool savedDir = false;
        bool saveFromMove = isCrossRoad;
        if (!saveFromMove && pEvent)
        {
            if (CallVMethod<int32_t>(pEvent, 1) == 0x84)
            {
                uint8_t evFlags = FieldAt<uint8_t>(pEvent, 0x0C);
                if (evFlags != 3 && evFlags != 4)
                {
                    saveFromMove = true;
                }
            }
        }

        bool isGoToNav = false;
        bool doComputeHeading = false;
        float headingDx = 0.0f;
        float headingDy = 0.0f;

        pSubTask = FieldAt<void*>(this, 0x08);
        if (CallVMethod<int32_t>(pSubTask, 3) == 0x11D)
        {
            void* pInner = FieldAt<void*>(pSubTask, 0x14);
            if (pInner && CallVMethod<int32_t>(pInner, 3) == 0x3AE)
            {
                isGoToNav = true;
                if (pMoveTask)
                {
                    if (CallVMethod<int32_t>(pMoveTask, 3) == 0x3AE)
                    {
                        CTaskVec4 targetBuf{};
                        CTaskVec4* pTarget = CallVMethod<CTaskVec4*>(PtrAt<void>(pMoveTask, 0x14), 7, &targetBuf);
                        FieldAt<CTaskVec4>(this, 0x40) = *pTarget;
                        float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                        headingDx = FieldAt<float>(this, 0x40) - pPedPos[0];
                        headingDy = FieldAt<float>(this, 0x44) - pPedPos[1];
                        doComputeHeading = true;
                    }
                    goto done_heading_check;
                }
            }
        }

        if (saveFromMove && pMoveTask)
        {
            if (CallVMethod<int32_t>(pMoveTask, 3) == 0x3B5)
            {
                if (Core::Hook::CallMethod<bool>(0x00A0ED10, pMoveTask, PtrAt<CTaskVec4>(this, 0x40)))
                {
                    FieldAt<float>(this, 0x50) = FieldAt<float>(pMoveTask, 0x2C);
                    savedDir = true;
                }
            }

            if (CallVMethod<int32_t>(pMoveTask, 3) == 0x3B8 && (FieldAt<uint8_t>(pMoveTask, 0x74) & 1))
            {
                FieldAt<CTaskVec4>(this, 0x40) = FieldAt<CTaskVec4>(pMoveTask, 0x30);
                headingDx = FieldAt<float>(pMoveTask, 0x40);
                headingDy = FieldAt<float>(pMoveTask, 0x44);
                doComputeHeading = true;
            }
        }

    done_heading_check:
        if (doComputeHeading)
        {
            FieldAt<float>(this, 0x50) = Core::Hook::Call<float>(0x00A4E320, headingDx, headingDy, 0.0f, 0.0f);
            savedDir = true;
        }

        void* pSub = FieldAt<void*>(this, 0x08);
        if (!AbortSubTaskInline(pSub, pPed, priority, pEvent))
        {
            return false;
        }

        if (void* pHandle = FieldAt<void*>(this, 0x70))
        {
            Core::Hook::Call<void>(0x0093C280, pHandle);
        }
        FieldAt<void*>(this, 0x70) = nullptr;

        if ((saveFromMove || isGoToNav) && savedDir)
        {
            FieldAt<uint32_t>(this, 0x54) |= 0x200u;
        }

        uint32_t flags = FieldAt<uint32_t>(this, 0x54);
        uint32_t bit = (~(flags >> 7)) & 1u;
        flags = (flags & ~4u) | (bit << 2);
        FieldAt<uint32_t>(this, 0x54) = flags;
        return true;
    }

    float __thiscall CTaskComplexWander::GetSlot6(void* pPed)
    {
        void* pSubTask = FieldAt<void*>(this, 0x08);
        if (pSubTask && CallVMethod<int32_t>(pSubTask, 3) == 0x11D)
        {
            void* pMoveTask = Core::Hook::CallMethod<void*>(0x00A1D940, pSubTask, pPed);
            if (pMoveTask && CallVMethod<int32_t>(pMoveTask, 3) == 0x3B8 && (FieldAt<uint8_t>(pMoveTask, 0x74) & 1))
            {
                return Core::StaticRef<float>(0x00EBDED4);
            }

            void* pInner = FieldAt<void*>(FieldAt<void*>(this, 0x08), 0x14);
            if (pInner && CallVMethod<int32_t>(pInner, 3) == 0x3AE)
            {
                return Core::StaticRef<float>(0x00EBDED4);
            }
        }
        return Core::StaticRef<float>(0x00D50960);
    }

    void* __thiscall CTaskComplexWander::CreateNextSubTask(void* pPed)
    {
        void* pSubTask = FieldAt<void*>(this, 0x08);
        int32_t subType = CallVMethod<int32_t>(pSubTask, 3);
        void* pResult = nullptr;

        if (subType == 0x2CF || subType == 0xCB || subType == 0x4C4)
        {
            pResult = CallVMethod<void*>(this, 19, pPed);
        }
        else if (subType == 0x2E2)
        {
            if (FieldAt<uint8_t>(pPed, 0x26C) & 4)
            {
                pResult = Core::Hook::CallMethod<void*>(0x00A15390, this, pPed, 0x2CF);
            }
            else
            {
                pResult = CallVMethod<void*>(this, 19, pPed);
            }
        }
        else if (subType == 0x11D)
        {
            void* pInner = FieldAt<void*>(pSubTask, 0x14);
            int32_t innerType = pInner ? CallVMethod<int32_t>(pInner, 3) : 0xC8;

            switch (innerType)
            {
            case 942: // 0x3AE
            case 949: // 0x3B5
                pResult = CallVMethod<void*>(this, 19, pPed);
                break;

            case 952: // 0x3B8
            {
                int32_t dur = (Core::GameCRT::Rand() & 0x1FFF) + 0x1F40;
                FieldAt<uint32_t>(this, 0x58) = GameTimeMs();
                FieldAt<int32_t>(this, 0x5C) = dur;
                FieldAt<uint8_t>(this, 0x60) = 1;
                pResult = CallVMethod<void*>(this, 19, pPed);
                break;
            }

            case 959: // 0x3BF
                if (Core::Hook::Call<bool>(0x008786D0)
                    && CallVMethod<bool>(this, 24)
                    && !Core::Hook::Call<bool>(0x00A0ABB0, pPed))
                {
                    return Core::Hook::CallMethod<void*>(0x00A15390, this, pPed, 0x3BF);
                }
                pResult = CallVMethod<void*>(this, 19, pPed);
                break;

            default:
                pResult = nullptr;
                break;
            }
        }

        if (!pResult)
        {
            if (void* pHandle = FieldAt<void*>(this, 0x70))
            {
                Core::Hook::Call<void>(0x0093C280, pHandle);
            }
            FieldAt<void*>(this, 0x70) = nullptr;
        }
        return pResult;
    }

    void* __thiscall CTaskComplexWander::CreateFirstSubTask(void* pPed)
    {
        if (void* pHandle = FieldAt<void*>(this, 0x70))
        {
            Core::Hook::Call<void>(0x0093C280, pHandle);
        }
        FieldAt<void*>(this, 0x70) = nullptr;

        uint32_t flags = FieldAt<uint32_t>(this, 0x54);
        if (flags & 0x20u)
        {
            FieldAt<uint32_t>(this, 0x54) = flags & ~0x20u;
            double heading = static_cast<double>(FieldAt<float>(this, 0x18));
            float cosH = static_cast<float>(std::cos(heading));
            float sinH = static_cast<float>(std::sin(heading));
            float negSinH = Core::StaticRef<float>(0x00EBDED0) - sinH;

            float newHeading = Core::Hook::Call<float>(0x00A4E320, negSinH, cosH, 0.0f, 0.0f);
            FieldAt<float>(this, 0x18) = newHeading;
            FieldAt<float>(this, 0x18) = Core::Hook::Call<float>(0x00A4E400, newHeading);
            FieldAt<uint32_t>(this, 0x54) |= 0x10u;

            uint16_t seed = FieldAt<uint16_t>(pPed, 0x2C);
            float mbr = static_cast<float>(seed) * Core::StaticRef<float>(0x00EBE17C)
                * Core::StaticRef<float>(0x00D79274)
                + FieldAt<float>(this, 0x14)
                - Core::StaticRef<float>(0x00DCB2A8);
            const float minMbr = Core::StaticRef<float>(0x00DCE03C);
            const float maxMbr = Core::StaticRef<float>(0x00DCD0EC);
            if (mbr < minMbr) mbr = minMbr;
            else if (mbr > maxMbr) mbr = maxMbr;
            FieldAt<float>(this, 0x20) = mbr;
        }

        if ((FieldAt<uint8_t>(pPed, 0x26C) & 4) && FieldAt<void*>(pPed, 0xB40) != nullptr)
        {
            return Core::Hook::CallMethod<void*>(0x00A15390, this, pPed, 0x2E2);
        }
        return Core::Hook::CallMethod<void*>(0x00A15390, this, pPed, 0x3B5);
    }

    void* __thiscall CTaskComplexWander::ControlSubTask(void* pPed)
    {
        void* pSubTask = FieldAt<void*>(this, 0x08);
        int32_t subType = CallVMethod<int32_t>(pSubTask, 3);
        if (subType == 0x2E2 || subType == 0x2CF)
        {
            return FieldAt<void*>(this, 0x08);
        }

        bool isCrossRoad = false;
        if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0x11D)
        {
            void* pInner = FieldAt<void*>(FieldAt<void*>(this, 0x08), 0x14);
            if (pInner && CallVMethod<int32_t>(pInner, 3) == 0x3B8)
            {
                isCrossRoad = true;
            }
        }

        bool isGoToNav = false;
        if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0x11D)
        {
            void* pInner = FieldAt<void*>(FieldAt<void*>(this, 0x08), 0x14);
            if (pInner && CallVMethod<int32_t>(pInner, 3) == 0x3AE)
            {
                isGoToNav = true;
            }
        }

        void* pTimer58 = PtrAt<void>(this, 0x58);
        if (FieldAt<uint8_t>(this, 0x60) != 0)
        {
            if (FieldAt<uint8_t>(pTimer58, 9) != 0)
            {
                FieldAt<uint32_t>(pTimer58, 0) = GameTimeMs();
                FieldAt<uint8_t>(pTimer58, 9) = 0;
            }
            if (static_cast<int32_t>(FieldAt<uint32_t>(pTimer58, 0) + FieldAt<uint32_t>(pTimer58, 4))
                <= static_cast<int32_t>(GameTimeMs()))
            {
                FieldAt<uint8_t>(this, 0x60) = 0;
            }
        }

        if ((FieldAt<uint32_t>(this, 0x0C) >> 1) & 1u)
        {
            uint32_t flags = FieldAt<uint32_t>(this, 0x54);
            if (flags & 0x200u)
            {
                FieldAt<uint32_t>(this, 0x54) = flags & ~0x204u;
                int32_t dur = (Core::GameCRT::Rand() & 0x1FFF) + 0x1F40;
                FieldAt<uint32_t>(pTimer58, 0) = GameTimeMs();
                FieldAt<int32_t>(pTimer58, 4) = dur;
                FieldAt<uint8_t>(pTimer58, 8) = 1;
                return Core::Hook::CallMethod<void*>(0x00A15390, this, pPed, 0x3AE);
            }

            if (isCrossRoad)
            {
                int32_t dur = (Core::GameCRT::Rand() & 0x1FFF) + 0x1F40;
                FieldAt<uint32_t>(pTimer58, 0) = GameTimeMs();
                FieldAt<int32_t>(pTimer58, 4) = dur;
                FieldAt<uint8_t>(pTimer58, 8) = 1;
            }
            FieldAt<float>(this, 0x18) = FieldAt<float>(pPed, 0xAB0);
        }

        FieldAt<uint32_t>(this, 0x54) &= ~0x200u;

        bool isSheltering = false;
        if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0x11D)
        {
            void* pInner = FieldAt<void*>(FieldAt<void*>(this, 0x08), 0x14);
            if (pInner && CallVMethod<int32_t>(pInner, 3) == 0x3BF)
            {
                isSheltering = true;
            }
        }
        FieldAt<uint32_t>(this, 0x54) = (FieldAt<uint32_t>(this, 0x54) & ~0x80u) | (isSheltering ? 0x80u : 0u);

        if (void* pHandle = FieldAt<void*>(this, 0x70))
        {
            if (Core::Hook::Call<bool>(0x00939300, pHandle))
            {
                int32_t res = Core::Hook::Call<int32_t>(0x0093D740, pHandle, PtrAt<CTaskVec4>(this, 0x30));
                FieldAt<void*>(this, 0x70) = nullptr;
                if (res == 0
                    && Core::Hook::Call<bool>(0x008786D0)
                    && Core::Hook::CallMethod<bool>(0x00A0AC40, this, PtrAt<CTaskVec4>(this, 0x30), Core::StaticRef<float>(0x00EBDFB4), 2)
                    && MakeTaskAbortableWrapper(FieldAt<void*>(this, 0x08), pPed, 1, nullptr))
                {
                    return Core::Hook::CallMethod<void*>(0x00A15390, this, pPed, 0x3BF);
                }
            }
        }
        else
        {
            if (Core::StaticRef<float>(0x016394E4) >= Core::StaticRef<float>(0x00DCB2A8)
                && CallVMethod<bool>(this, 24)
                && (FieldAt<uint8_t>(this, 0x54) & 0x80u) == 0
                && !isGoToNav
                && !Core::Hook::Call<bool>(0x00A0ABB0, pPed))
            {
                void* pMoveTask = Core::Hook::CallMethod<void*>(0x0088F6C0, FieldAt<void*>(pPed, 0x224));
                void* pPlayer = Core::Hook::Call<void*>(0x008788D0, 0);
                bool playerInShelter = false;
                if (pPlayer)
                {
                    void* pPlayerSub = PtrAt<void>(pPlayer, 0x80);
                    if (pPlayerSub)
                    {
                        playerInShelter = Core::Hook::CallMethod<bool>(0x004267C0, pPlayerSub);
                    }
                }

                if (!playerInShelter && (GameTimeMs() - FieldAt<uint32_t>(this, 0x74)) > 0x1F40u)
                {
                    float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                    CTaskVec4 searchPos{ pPedPos[0], pPedPos[1], pPedPos[2], 0.0f };
                    FieldAt<void*>(this, 0x70) = Core::Hook::Call<void*>(
                        0x0093D140, &searchPos, Core::StaticRef<float>(0x00D50960), pPed);
                    FieldAt<uint32_t>(this, 0x74) = GameTimeMs();
                }

                if (Core::Hook::Call<int32_t>(0x00401950, 0, 100) > 50
                    && pMoveTask
                    && CallVMethod<int32_t>(pMoveTask, 3) == 0x3B5)
                {
                    void* pPedGroup = CallVMethod<void*>(pPed, 52);
                    if (Core::Hook::CallMethod<void*>(0x00A664B0, pPedGroup, pPed) != nullptr
                        && !Core::Hook::Call<bool>(0x00A0ABB0, pPed))
                    {
                        void* pMoveIf = PtrAt<void>(pMoveTask, 0x14);
                        float curMbr = CallVMethod<float>(pMoveIf, 2);
                        if (1.0f >= curMbr)
                        {
                            float newMbr = Core::Hook::Call<float>(0x00438960, Core::StaticRef<float>(0x00DCE03C), 1.0f)
                                + FieldAt<float>(this, 0x20);
                            CallVMethod<void>(pMoveIf, 1, newMbr, 1);
                        }
                    }
                }
            }
        }

        if (FieldAt<void*>(this, 0x70) == nullptr)
        {
            if ((FieldAt<uint8_t>(this, 0x54) & 0x80u) == 0
                && CallVMethod<bool>(this, 23)
                && !isCrossRoad
                && !isGoToNav)
            {
                bool timer64Ok = (FieldAt<uint8_t>(this, 0x6C) == 0) || IsTaskTimerExpired(PtrAt<void>(this, 0x64));
                if (timer64Ok)
                {
                    bool isNet = Core::Hook::Call<bool>(0x00462F90);
                    bool timer58Ok = (FieldAt<uint8_t>(this, 0x60) == 0) || IsTaskTimerExpired(pTimer58);
                    if (timer58Ok && !isNet)
                    {
                        FieldAt<uint32_t>(this, 0x64) = GameTimeMs();
                        FieldAt<uint32_t>(this, 0x68) = 2000;
                        FieldAt<uint8_t>(this, 0x6C) = 1;

                        CTaskVec4 startPos{};
                        CTaskVec4 endPos{};
                        CTaskVec4 midPos{};
                        int32_t roadType = 0;
                        int32_t roadDir = 0;

                        if (Core::Hook::CallMethod<bool>(0x00A0F1E0, this, pPed, &startPos, &endPos, &roadType, &roadDir)
                            && MakeTaskAbortableWrapper(FieldAt<void*>(this, 0x08), pPed, 1, nullptr))
                        {
                            bool hasMid = Core::Hook::CallMethod<bool>(0x00A0F1B0, this, pPed, &midPos);
                            void* pCrossTask = TaskPoolAlloc();
                            if (pCrossTask)
                            {
                                pCrossTask = Core::Hook::CallMethod<void*>(
                                    0x00A0F800, pCrossTask, &startPos, &endPos, hasMid ? &midPos : nullptr, roadDir, roadType);
                            }

                            void* pCtrl = TaskPoolAlloc();
                            if (!pCtrl)
                            {
                                return nullptr;
                            }
                            void* pSecondary = TaskPoolAlloc();
                            if (pSecondary)
                            {
                                pSecondary = Core::Hook::CallMethod<void*>(
                                    0x0097F590, pSecondary, 0, Core::StaticRef<float>(0x00EBDED4), 0, 0, 0, 1);
                            }
                            return Core::Hook::CallMethod<void*>(0x00A1D830, pCtrl, pCrossTask, pSecondary, 0, 0.0f);
                        }
                    }
                }
            }
        }

        if (FieldAt<void*>(this, 0x70) == nullptr)
        {
            void* pScanTask = CallVMethod<void*>(this, 22, pPed);
            if (pScanTask)
            {
                if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0x11D
                    && CallVMethod<bool>(pScanTask, 9))
                {
                    Core::Hook::CallMethod<void>(0x00A1DA60, FieldAt<void*>(this, 0x08), pScanTask);
                }
                else
                {
                    if (MakeTaskAbortableWrapper(FieldAt<void*>(this, 0x08), pPed, 1, nullptr))
                    {
                        if (!CallVMethod<bool>(pScanTask, 9))
                        {
                            return pScanTask;
                        }
                        void* pCtrl = TaskPoolAlloc();
                        if (!pCtrl)
                        {
                            return nullptr;
                        }
                        void* pSecondary = TaskPoolAlloc();
                        if (pSecondary)
                        {
                            pSecondary = Core::Hook::CallMethod<void*>(
                                0x0097F590, pSecondary, 0, Core::StaticRef<float>(0x00EBDED4), 0, 0, 0, 1);
                        }
                        return Core::Hook::CallMethod<void*>(0x00A1D830, pCtrl, pScanTask, pSecondary, 0, 0.0f);
                    }
                    CallVMethod<void>(pScanTask, 0, 1);
                }
            }
        }

        void* pIntel = FieldAt<void*>(pPed, 0x224);
        void* pTaskMgr = PtrAt<void>(pIntel, 0x2E0);
        if (!Core::Hook::CallMethod<bool>(0x00426910, pTaskMgr, 0x147, 0)
            || !Core::Hook::CallMethod<bool>(0x00426910, pTaskMgr, 0x148, 0))
        {
            FieldAt<uint8_t>(pIntel, 0x2DC) = 1;
        }

        void* pCurSub = FieldAt<void*>(this, 0x08);
        if (CallVMethod<int32_t>(pCurSub, 3) == 0x11D)
        {
            if (Core::Hook::Call<int32_t>(0x00A28660, FieldAt<float>(this, 0x14)) == 2)
            {
                void* pCtrlSub = FieldAt<void*>(this, 0x08);
                void* pMainSub = FieldAt<void*>(pCtrlSub, 0x08);
                if (pMainSub
                    && Core::Hook::CallMethod<int32_t>(0x004486A0, pCtrlSub) == 0x3B5
                    && CallVMethod<int32_t>(pMainSub, 3) == 0x123)
                {
                    void* pInnerMain = FieldAt<void*>(FieldAt<void*>(this, 0x08), 0x08);
                    if (FieldAt<uint8_t>(pInnerMain, 0x5C) & 0x80u)
                    {
                        if (Core::Hook::CallMethod<int32_t>(0x00A1DCD0, pCtrlSub) == 2)
                        {
                            Core::Hook::CallMethod<void>(0x00A1DBA0, pCtrlSub, pPed, 3);
                        }
                    }
                    else if (Core::Hook::CallMethod<bool>(0x0097F800, pInnerMain))
                    {
                        if (Core::Hook::CallMethod<int32_t>(0x00A1DCD0, pCtrlSub) == 2)
                        {
                            Core::Hook::CallMethod<void>(0x00A1DBA0, pCtrlSub, pPed, 1);
                        }
                    }
                    else if (Core::Hook::CallMethod<int32_t>(0x00A1DCD0, pCtrlSub) != 2)
                    {
                        Core::Hook::CallMethod<void>(0x00A1DBA0, pCtrlSub, pPed, 2);
                    }
                }
            }
        }

        void* pRetSub = FieldAt<void*>(this, 0x08);
        if ((FieldAt<uint8_t>(this, 0x54) & 0x14u) != 0)
        {
            if (MakeTaskAbortableWrapper(pRetSub, pPed, 1, nullptr))
            {
                FieldAt<uint32_t>(this, 0x54) &= ~0x14u;
                if (void* pHandle = FieldAt<void*>(this, 0x70))
                {
                    Core::Hook::Call<void>(0x0093C280, pHandle);
                }
                FieldAt<void*>(this, 0x70) = nullptr;
                return CallVMethod<void*>(this, 19, pPed);
            }
        }

        return pRetSub;
    }

    // =========================================================================
    // CTaskComplexWanderStandard (vt = 0x00D69794)
    // =========================================================================

    void* __thiscall CTaskComplexWanderStandard::ScalarDeletingDtor(uint8_t flags)
    {
        FieldAt<uint32_t>(this, 0x00) = static_cast<uint32_t>(Core::Rebase(0x00D69794u));
        Core::Hook::CallMethod<void>(0x00A0AA10, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexWanderStandard::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        uint32_t sensibly = static_cast<uint32_t>(FieldAt<uint8_t>(this, 0x54) & 1u);
        Core::Hook::CallMethod<void*>(
            0x00A18D20, pNew,
            FieldAt<float>(this, 0x14),
            FieldAt<float>(this, 0x18),
            sensibly,
            FieldAt<float>(pNew, 0x1C),
            1u);
        FieldAt<uint32_t>(pNew, 0x00) = static_cast<uint32_t>(Core::Rebase(0x00D69794u));
        FieldAt<uint32_t>(pNew, 0x80) = Core::StaticRef<uint32_t>(0x00D84F10);
        return pNew;
    }

    // =========================================================================
    // CTaskComplexWanderMedic (vt = 0x00E9F044)
    // =========================================================================

    void* __thiscall CTaskComplexWanderMedic::ScalarDeletingDtor(uint8_t flags)
    {
        FieldAt<uint32_t>(this, 0x00) = static_cast<uint32_t>(Core::Rebase(0x00E9F044u));
        Core::Hook::CallMethod<void>(0x00A0AA10, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexWanderMedic::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        uint32_t sensibly = static_cast<uint32_t>(FieldAt<uint8_t>(this, 0x54) & 1u);
        Core::Hook::CallMethod<void*>(
            0x00A18D20, pNew,
            FieldAt<float>(this, 0x14),
            FieldAt<float>(this, 0x18),
            sensibly,
            Core::StaticRef<float>(0x00D84EE4),
            1u);
        FieldAt<uint32_t>(pNew, 0x00) = static_cast<uint32_t>(Core::Rebase(0x00E9F044u));
        return pNew;
    }

    int32_t __thiscall CTaskComplexWanderMedic::GetWanderType()
    {
        return 2;
    }

    // =========================================================================
    // CTaskComplexWanderCriminal (vt = 0x00E9F0CC)
    // =========================================================================

    void* __thiscall CTaskComplexWanderCriminal::ScalarDeletingDtor(uint8_t flags)
    {
        FieldAt<uint32_t>(this, 0x00) = static_cast<uint32_t>(Core::Rebase(0x00E9F0CCu));
        Core::Hook::CallMethod<void>(0x00A0AA10, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    int32_t __thiscall CTaskComplexWanderCriminal::GetWanderType()
    {
        return 3;
    }

    void* __thiscall CTaskComplexWanderCriminal::ScanForStuff(void* pPed)
    {
        if (FieldAt<uint8_t>(this, 0x88) == 0)
        {
            FieldAt<uint32_t>(this, 0x80) = GameTimeMs();
            FieldAt<uint32_t>(this, 0x84) = 50;
            FieldAt<uint8_t>(this, 0x88) = 1;

            uint32_t now = GameTimeMs();
            int32_t r = Core::GameCRT::Rand() & 0xFFFF;
            int32_t offset = static_cast<int32_t>(
                static_cast<float>(r) * Core::StaticRef<float>(0x00EBE1D8) * Core::StaticRef<float>(0x00EBE3C0));
            FieldAt<uint32_t>(this, 0x8C) = now - static_cast<uint32_t>(offset);
        }

        if (FieldAt<uint8_t>(this, 0x88) != 0)
        {
            if (FieldAt<uint8_t>(this, 0x89) != 0)
            {
                FieldAt<uint32_t>(this, 0x80) = GameTimeMs();
                FieldAt<uint8_t>(this, 0x89) = 0;
            }

            uint32_t now = GameTimeMs();
            if (static_cast<int32_t>(FieldAt<uint32_t>(this, 0x80) + FieldAt<uint32_t>(this, 0x84))
                <= static_cast<int32_t>(now))
            {
                FieldAt<uint32_t>(this, 0x80) = now;
                FieldAt<uint32_t>(this, 0x84) = 50;
                FieldAt<uint8_t>(this, 0x88) = 1;
                if (GameTimeMs() >= FieldAt<uint32_t>(this, 0x8C))
                {
                    Core::Hook::CallStdcall<void>(0x00458FA0, this, pPed);
                }
            }
        }
        return nullptr;
    }

    // =========================================================================
    // CTaskComplexWanderCop (vt = 0x00E9F644)
    // =========================================================================

    void* __thiscall CTaskComplexWanderCop::ScalarDeletingDtor(uint8_t flags)
    {
        FieldAt<uint32_t>(this, 0x00) = static_cast<uint32_t>(Core::Rebase(0x00E9F644u));
        if (void* pPatrol = FieldAt<void*>(this, 0x80))
        {
            CallVMethod<void>(pPatrol, 0, 1);
        }
        Core::Hook::CallMethod<void>(0x00A0AA10, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexWanderCop::CreateNextSubTask(void* pPed)
    {
        void* pPedInfo = FieldAt<void*>(pPed, 0x21C);
        if (FieldAt<uint32_t>(pPedInfo, 0x12C) == 2)
        {
            void* pPedData = FieldAt<void*>(pPed, 0x22C);
            if (FieldAt<uint8_t>(pPedData, 0x08) != 0)
            {
                return nullptr;
            }
            if (void* pPatrol = FieldAt<void*>(this, 0x80))
            {
                int32_t subType = CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3);
                int32_t patrolType = CallVMethod<int32_t>(pPatrol, 3);
                if (subType == patrolType)
                {
                    return nullptr;
                }
                if (void* pPatrol2 = FieldAt<void*>(this, 0x80))
                {
                    return CallVMethod<void*>(pPatrol2, 1);
                }
            }
        }
        return Core::Hook::CallMethod<void*>(0x00A18EC0, this, pPed);
    }

    void* __thiscall CTaskComplexWanderCop::CreateFirstSubTask(void* pPed)
    {
        void* pPedInfo = FieldAt<void*>(pPed, 0x21C);
        if (FieldAt<uint32_t>(pPedInfo, 0x12C) != 2)
        {
            return Core::Hook::CallMethod<void*>(0x00A18DA0, this, pPed);
        }

        void* pPedData = FieldAt<void*>(pPed, 0x22C);
        if (FieldAt<uint8_t>(pPedData, 0x08) != 0)
        {
            void* pTask = TaskPoolAlloc();
            if (!pTask)
            {
                return nullptr;
            }
            return Core::Hook::CallMethod<void*>(0x00A1D730, pTask, 100000, 1, 0, Core::StaticRef<float>(0x00E91DB4));
        }

        if (void* pPatrol = FieldAt<void*>(this, 0x80))
        {
            return CallVMethod<void*>(pPatrol, 1);
        }
        return Core::Hook::CallMethod<void*>(0x00A18DA0, this, pPed);
    }

    void* __thiscall CTaskComplexWanderCop::ControlSubTask(void* pPed)
    {
        void* pSubTask = FieldAt<void*>(this, 0x08);
        void* pPedInfo = FieldAt<void*>(pPed, 0x21C);
        if (FieldAt<uint32_t>(pPedInfo, 0x12C) != 2 || FieldAt<void*>(this, 0x80) == nullptr)
        {
            return Core::Hook::CallMethod<void*>(0x00A15690, this, pPed);
        }
        return pSubTask;
    }

    void* __thiscall CTaskComplexWanderCop::ScanForStuff(void* pPed)
    {
        if (FieldAt<uint8_t>(this, 0x8C) == 0)
        {
            FieldAt<uint32_t>(this, 0x84) = GameTimeMs();
            FieldAt<uint32_t>(this, 0x88) = 50;
            FieldAt<uint8_t>(this, 0x8C) = 1;
        }

        if (FieldAt<uint8_t>(this, 0x8C) != 0)
        {
            if (FieldAt<uint8_t>(this, 0x8D) != 0)
            {
                FieldAt<uint32_t>(this, 0x84) = GameTimeMs();
                FieldAt<uint8_t>(this, 0x8D) = 0;
            }
            uint32_t now = GameTimeMs();
            if (static_cast<int32_t>(FieldAt<uint32_t>(this, 0x84) + FieldAt<uint32_t>(this, 0x88))
                <= static_cast<int32_t>(now))
            {
                FieldAt<uint32_t>(this, 0x84) = now;
                FieldAt<uint32_t>(this, 0x88) = 50;
                FieldAt<uint8_t>(this, 0x8C) = 1;
                if (GameTimeMs() >= FieldAt<uint32_t>(this, 0x9C))
                {
                    Core::Hook::CallStdcall<void>(0x00458C60, this, pPed);
                }
            }
        }
        return nullptr;
    }

    // =========================================================================
    // CTaskComplexMedicWandering (vt = 0x00E9EEE4)
    // =========================================================================

    int32_t __thiscall CTaskComplexMedicWandering::GetTaskType()
    {
        return 113; // 0x71
    }

    // =========================================================================
    // CTaskComplexWanderingScenario (vt = 0x00D6F34C)
    // =========================================================================

    void* __thiscall CTaskComplexWanderingScenario::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x008F6FC0, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexWanderingScenario::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x008F9FC0, pNew, FieldAt<int32_t>(this, 0x14));
    }

    int32_t __thiscall CTaskComplexWanderingScenario::GetTaskType()
    {
        return 352; // 0x160
    }

    void* __thiscall CTaskComplexWanderingScenario::CreateTaskInfo(void* /*pPed*/)
    {
        void* pInfo = Core::Hook::CallMethod<void*>(0x0096D520, Core::StaticRef<void*>(0x01706E8C));
        if (!pInfo)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00C76C10, pInfo, 1, FieldAt<int32_t>(this, 0x14));
    }

    void* __thiscall CTaskComplexWanderingScenario::CreateFirstSubTask(void* /*pPed*/)
    {
        float speed = (FieldAt<int32_t>(this, 0x14) == 0x49)
            ? Core::StaticRef<float>(0x00DCB2A4)
            : Core::StaticRef<float>(0x00D50398);

        void* pMoveWander = TaskPoolAlloc();
        if (pMoveWander)
        {
            pMoveWander = Core::Hook::CallMethod<void*>(
                0x00A0EBC0, pMoveWander, speed, 0.0f, 1u, Core::StaticRef<float>(0x00DCE034), 1u, 0u);
        }

        void* pCtrl = TaskPoolAlloc();
        if (!pCtrl)
        {
            return nullptr;
        }

        void* pSecondary = TaskPoolAlloc();
        if (pSecondary)
        {
            pSecondary = Core::Hook::CallMethod<void*>(
                0x0097F590, pSecondary, 0, Core::StaticRef<float>(0x00EBDED4), 0, 0, 0, 0x0C);
        }

        return Core::Hook::CallMethod<void*>(0x00A1D830, pCtrl, pMoveWander, pSecondary, 0, 0.0f);
    }

    void* __thiscall CTaskComplexWanderingScenario::ControlSubTask(void* pPed)
    {
        FieldAt<uint8_t>(FieldAt<void*>(pPed, 0x224), 0x2DC) = 1;
        return FieldAt<void*>(this, 0x08);
    }

    void* __thiscall CTaskComplexWanderingScenario::GetScenarioProp()
    {
        void* pSub = FieldAt<void*>(this, 0x08);
        if (!pSub)
        {
            return nullptr;
        }
        if (CallVMethod<int32_t>(pSub, 3) == 0x15E)
        {
            return CallVMethod<void*>(pSub, 21);
        }
        if (CallVMethod<int32_t>(pSub, 3) == 0x123)
        {
            return FieldAt<void*>(pSub, 0x28);
        }
        if (CallVMethod<int32_t>(pSub, 3) == 0xDF)
        {
            void* pSub2 = FieldAt<void*>(pSub, 0x08);
            if (pSub2 && CallVMethod<int32_t>(pSub2, 3) == 0xDD)
            {
                return FieldAt<void*>(pSub2, 0x1C);
            }
        }
        return nullptr;
    }

    void* __thiscall CTaskComplexWanderingScenario::GetScenarioAnimData()
    {
        void* pSub = FieldAt<void*>(this, 0x08);
        if (!pSub)
        {
            return nullptr;
        }
        if (CallVMethod<int32_t>(pSub, 3) == 0x15E)
        {
            return CallVMethod<void*>(pSub, 22);
        }
        if (CallVMethod<int32_t>(pSub, 3) == 0x123)
        {
            return FieldAt<void*>(pSub, 0x24);
        }
        return nullptr;
    }

    // =========================================================================
    // CTaskComplexMoveBetweenPointsScenario (vt = 0x00D6F484)
    // =========================================================================

    void* __thiscall CTaskComplexMoveBetweenPointsScenario::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x008F7210, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexMoveBetweenPointsScenario::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(
            0x008FAB50, pNew,
            FieldAt<int32_t>(this, 0x14),
            FieldAt<int32_t>(this, 0x18),
            FieldAt<void*>(this, 0x1C));
    }

    int32_t __thiscall CTaskComplexMoveBetweenPointsScenario::GetTaskType()
    {
        return 354; // 0x162
    }

    bool __thiscall CTaskComplexMoveBetweenPointsScenario::MakeAbortable(void* pPed, int32_t priority, void* pEvent)
    {
        if (!AbortSubTaskInline(FieldAt<void*>(this, 0x08), pPed, priority, pEvent))
        {
            return false;
        }
        if (FieldAt<int32_t>(this, 0x28) == 1)
        {
            void* pHandle = FieldAt<void*>(this, 0x2C);
            FieldAt<int32_t>(this, 0x28) = 0;
            if (pHandle)
            {
                Core::Hook::Call<void>(0x0093C280, pHandle);
                FieldAt<void*>(this, 0x2C) = nullptr;
            }
        }
        return true;
    }

    float __thiscall CTaskComplexMoveBetweenPointsScenario::GetMoveBlendRatio(void* /*pPed*/)
    {
        if ((FieldAt<uint32_t>(this, 0x0C) >> 1) & 1u)
        {
            return Core::StaticRef<float>(0x00D5A154);
        }
        if (FieldAt<uint8_t>(this, 0x20) != 0 && FieldAt<void*>(this, 0x1C) == nullptr)
        {
            return Core::StaticRef<float>(0x00EBDED4);
        }
        int32_t state = FieldAt<int32_t>(this, 0x28);
        if (state == 0 || state == 1)
        {
            return Core::StaticRef<float>(0x00D5A154);
        }
        return Core::StaticRef<float>(0x00EBDED4);
    }

    void* __thiscall CTaskComplexMoveBetweenPointsScenario::CreateTaskInfo(void* pPed)
    {
        alignas(16) uint8_t syncBuf[0x28] = {};
        if (pPed)
        {
            Core::Hook::CallMethod<void>(0x008A3680, pPed, syncBuf);
        }

        void* pInfo = Core::Hook::CallMethod<void*>(0x0096D520, Core::StaticRef<void*>(0x01706E8C));
        if (pInfo)
        {
            void* pWorldObj = FieldAt<void*>(this, 0x1C);
            int32_t param = (pWorldObj == nullptr && FieldAt<uint8_t>(this, 0x20) != 0)
                ? 0
                : FieldAt<int32_t>(this, 0x18);
            int32_t taskType = CallVMethod<int32_t>(this, 3);
            pInfo = Core::Hook::CallMethod<void*>(
                0x00C765F0, pInfo, 1, taskType, FieldAt<int32_t>(this, 0x14), param, pWorldObj, syncBuf);
        }

        if (pPed && pInfo)
        {
            void* pNetObj = FieldAt<void*>(pPed, 0x6C);
            if (pNetObj && FieldAt<uint8_t>(pNetObj, 0x0E) != 0 && FieldAt<int32_t>(pInfo, 0x1C) == 0)
            {
                void* pIntel = FieldAt<void*>(pPed, 0x224);
                uint32_t outId = 0;
                CTaskVec4 outVec{};
                int32_t taskType = CallVMethod<int32_t>(this, 3);
                Core::Hook::CallMethod<void>(0x009A6CF0, PtrAt<void>(pIntel, 0x2E0), taskType, &outId, &outVec, 5);
                FieldAt<uint16_t>(pInfo, 0x4A) = static_cast<uint16_t>(outId);
                FieldAt<CTaskVec4>(pInfo, 0x50) = outVec;
            }
        }
        return pInfo;
    }

    void* __thiscall CTaskComplexMoveBetweenPointsScenario::CreateNextSubTask(void* pPed)
    {
        if (FieldAt<int32_t>(this, 0x28) == 1)
        {
            if (void* pHandle = FieldAt<void*>(this, 0x2C))
            {
                Core::Hook::Call<void>(0x0093C280, pHandle);
                FieldAt<void*>(this, 0x2C) = nullptr;
            }
        }

        if (FieldAt<uint8_t>(this, 0x20) != 0 && FieldAt<void*>(this, 0x1C) == nullptr)
        {
            return nullptr;
        }

        void* pScenarioInfo = Core::Hook::Call<void*>(0x008F4570, FieldAt<int32_t>(this, 0x14));
        if (FieldAt<uint8_t>(pPed, 0xA70) == 1
            && Core::StaticRef<float>(0x016394E4) >= Core::StaticRef<float>(0x00DCB2A8)
            && pScenarioInfo
            && (FieldAt<uint8_t>(pScenarioInfo, 0x50) & 2u) != 0
            && ((FieldAt<uint32_t>(pPed, 0x24) >> 27) & 1u) == 0)
        {
            return nullptr;
        }

        FieldAt<int32_t>(this, 0x28) = 0;
        void* pTask = TaskPoolAlloc();
        if (!pTask)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(
            0x008F8790, pTask,
            FieldAt<int32_t>(this, 0x14),
            FieldAt<int32_t>(this, 0x18),
            FieldAt<void*>(this, 0x1C),
            1, 0, 1);
    }

    void* __thiscall CTaskComplexMoveBetweenPointsScenario::CreateFirstSubTask(void* /*pPed*/)
    {
        FieldAt<int32_t>(this, 0x28) = 0;
        void* pInfo = Core::Hook::Call<void*>(0x008F4570, FieldAt<int32_t>(this, 0x14));
        float maxTime = FieldAt<float>(pInfo, 0x44) * Core::StaticRef<float>(0x00EBDFD4);
        float randVal = static_cast<float>(Core::GameCRT::Rand()) * Core::StaticRef<float>(0x00EBE17C) * maxTime;
        FieldAt<float>(this, 0x24) = randVal;

        void* pTask = TaskPoolAlloc();
        if (!pTask)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(
            0x008F8790, pTask,
            FieldAt<int32_t>(this, 0x14),
            FieldAt<int32_t>(this, 0x18),
            FieldAt<void*>(this, 0x1C),
            1, 1, 1);
    }

    void* __thiscall CTaskComplexMoveBetweenPointsScenario::ControlSubTask(void* pPed)
    {
        FieldAt<uint8_t>(FieldAt<void*>(pPed, 0x224), 0x2DC) = 1;

        if (FieldAt<uint8_t>(this, 0x20) != 0 && FieldAt<void*>(this, 0x1C) == nullptr)
        {
            if (AbortSubTaskInline(this, pPed, 1, nullptr) || AbortSubTaskInline(this, pPed, 2, nullptr))
            {
                return nullptr;
            }
        }

        void* pInfo = Core::Hook::Call<void*>(0x008F4570, FieldAt<int32_t>(this, 0x14));
        int32_t state = FieldAt<int32_t>(this, 0x28);

        if (state == 0)
        {
            float timer = FieldAt<float>(this, 0x24) - GameTimeStep();
            FieldAt<float>(this, 0x24) = timer;
            if (timer < 0.0f)
            {
                float baseTime = FieldAt<float>(pInfo, 0x44);
                float minT = baseTime * Core::StaticRef<float>(0x00DCA2A8);
                float maxT = baseTime * Core::StaticRef<float>(0x00EBDFD4);
                float r = static_cast<float>(Core::GameCRT::Rand()) * Core::StaticRef<float>(0x00EBE17C);
                FieldAt<float>(this, 0x24) = minT + r * (maxT - minT);

                void* pObj = nullptr;
                int32_t ptIdx = 0;
                float radius = (FieldAt<int32_t>(this, 0x14) == 0x1E)
                    ? Core::StaticRef<float>(0x00D82338)
                    : Core::StaticRef<float>(0x00D7E2BC);

                float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                if (Core::Hook::Call<bool>(
                        0x009FD9E0, pPedPos, radius, 1, PtrAt<int32_t>(this, 0x14), &pObj, &ptIdx, 1u, pPed, 1u))
                {
                    CTaskVec4 ptPos{};
                    Core::Hook::CallMethod<void>(0x00BBDF20, pObj, &ptPos, ptIdx);
                    float* pCurPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                    float dx = ptPos.x - pCurPos[0];
                    float dy = ptPos.y - pCurPos[1];
                    float dz = ptPos.z - pCurPos[2];
                    if (dx * dx + dy * dy + dz * dz > Core::StaticRef<float>(0x00DCB2A0))
                    {
                        FieldAt<CTaskVec4>(this, 0x30) = ptPos;
                        uint32_t intelFlags = FieldAt<uint32_t>(FieldAt<void*>(pPed, 0x224), 0x284);
                        uint32_t moveFlags = CallVMethod<uint32_t>(FieldAt<void*>(pPed, 0xA90), 17);
                        void* pPath = Core::Hook::Call<void*>(
                            0x0093D0E0, pCurPos, PtrAt<CTaskVec4>(this, 0x30), intelFlags | moveFlags, 0.0f, pPed);
                        FieldAt<void*>(this, 0x2C) = pPath;
                        if (pPath)
                        {
                            FieldAt<int32_t>(this, 0x28) = 1;
                        }
                    }
                }
            }
        }
        else if (state == 1)
        {
            if (Core::Hook::Call<bool>(0x00939300, FieldAt<void*>(this, 0x2C)))
            {
                uint32_t outA = 0, outB = 0, outC = 0;
                int32_t res = Core::Hook::Call<int32_t>(
                    0x009393F0, FieldAt<void*>(this, 0x2C), &outA, &outB, &outC, 0);
                Core::Hook::Call<void>(0x0093D200, FieldAt<void*>(this, 0x2C));
                FieldAt<void*>(this, 0x2C) = nullptr;

                if (res == 0)
                {
                    void* pObj = nullptr;
                    int32_t ptIdx = 0;
                    if (Core::Hook::Call<bool>(
                            0x009FD9E0, PtrAt<CTaskVec4>(this, 0x30), 1.0f, 1,
                            PtrAt<int32_t>(this, 0x14), &pObj, &ptIdx, 1u, pPed, 0u))
                    {
                        CTaskVec4 ptPos{};
                        Core::Hook::CallMethod<void>(0x00BBDF20, pObj, &ptPos, ptIdx);
                        FieldAt<int32_t>(this, 0x28) = 2;
                        Core::Hook::CallMethod<void>(0x008F53D0, this, ptIdx);
                        Core::Hook::CallMethod<void>(0x008F6790, this, pObj);

                        void* pSeq = TaskPoolAlloc();
                        if (pSeq)
                        {
                            pSeq = Core::Hook::CallMethod<void*>(0x00A20E80, pSeq);
                        }

                        void* pCtrl1 = TaskPoolAlloc();
                        if (pCtrl1)
                        {
                            void* pSec1 = TaskPoolAlloc();
                            if (pSec1)
                            {
                                pSec1 = Core::Hook::CallMethod<void*>(
                                    0x0097F590, pSec1, 0, Core::StaticRef<float>(0x00EBDED4), 0, 0, 0, 0x0C);
                            }
                            void* pNav = TaskPoolAlloc();
                            if (pNav)
                            {
                                pNav = Core::Hook::CallMethod<void*>(
                                    0x009F5C90, pNav, 2, &ptPos,
                                    Core::StaticRef<float>(0x00D842DC), Core::StaticRef<float>(0x00D842E0),
                                    -1, 1, 0, 0, 0.0f, 1);
                            }
                            pCtrl1 = Core::Hook::CallMethod<void*>(0x00A1D830, pCtrl1, pNav, pSec1, 0, 0.0f);
                        }
                        Core::Hook::CallMethod<void>(0x00A1E770, pSeq, pCtrl1);

                        CTaskVec4 dirVec{};
                        void* pNodeObj = CallVMethod<void*>(pObj, 21);
                        Core::Hook::CallMethod<void>(0x00BBE010, pNodeObj, &dirVec, 0);
                        float heading = static_cast<float>(std::atan2(
                            static_cast<double>(Core::StaticRef<float>(0x00EBDED0) - dirVec.x),
                            static_cast<double>(dirVec.y)));

                        void* pCtrl2 = TaskPoolAlloc();
                        if (pCtrl2)
                        {
                            void* pSec2 = TaskPoolAlloc();
                            if (pSec2)
                            {
                                pSec2 = Core::Hook::CallMethod<void*>(
                                    0x0097F590, pSec2, 0, Core::StaticRef<float>(0x00EBDED4), 0, 0, 0, 0x0C);
                            }
                            void* pTurn = TaskPoolAlloc();
                            if (pTurn)
                            {
                                pTurn = Core::Hook::CallMethod<void*>(
                                    0x00A0A350, pTurn, heading,
                                    Core::StaticRef<float>(0x00D84E40), Core::StaticRef<float>(0x00D84E44));
                            }
                            pCtrl2 = Core::Hook::CallMethod<void*>(0x00A1D830, pCtrl2, pTurn, pSec2, 0, 0.0f);
                        }
                        Core::Hook::CallMethod<void>(0x00A1E770, pSeq, pCtrl2);
                        return pSeq;
                    }
                }
                FieldAt<int32_t>(this, 0x28) = 0;
            }
        }

        if (FieldAt<int32_t>(this, 0x14) == 0x1D)
        {
            Core::Hook::CallMethod<void>(0x0089E010, pPed, "SECURITY_CHAT", Core::StaticRef<float>(0x00DCE034), 0, 0);
        }
        return FieldAt<void*>(this, 0x08);
    }

    // =========================================================================
    // CTaskSimpleMoveInAir (vt = 0x00D807CC)
    // =========================================================================

    void* __thiscall CTaskSimpleMoveInAir::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A28BC0, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskSimpleMoveInAir::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        Core::Hook::CallMethod<void>(0x00A28B30, pNew, 1);
        FieldAt<uint32_t>(pNew, 0x00) = FieldAt<uint32_t>(this, 0x00);
        FieldAt<uint32_t>(pNew, 0x14) = FieldAt<uint32_t>(this, 0x14);
        return pNew;
    }

    int32_t __thiscall CTaskSimpleMoveInAir::GetTaskType()
    {
        return 293; // 0x125
    }

    bool __thiscall CTaskSimpleMoveInAir::MakeAbortable(void* /*pPed*/, int32_t /*priority*/, void* /*pEvent*/)
    {
        return true;
    }

    // =========================================================================
    // CTaskSimpleMoveSwim (vt = 0x00D80A9C)
    // =========================================================================

    void* __thiscall CTaskSimpleMoveSwim::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x009AE390, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskSimpleMoveSwim::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x009AE2F0, pNew);
    }

    int32_t __thiscall CTaskSimpleMoveSwim::GetTaskType()
    {
        return 1304; // 0x518
    }

    bool __thiscall CTaskSimpleMoveSwim::ProcessPhysics(void* pPed, float fTimeStep)
    {
        Core::Hook::CallMethod<void>(0x009B25B0, this, pPed, fTimeStep);
        return true;
    }

    bool __thiscall CTaskSimpleMoveSwim::ProcessPed(void* pPed)
    {
        FieldAt<uint32_t>(pPed, 0x2A0) |= 0x800u;
        if (Core::Hook::CallMethod<bool>(0x009AE3D0, this, pPed))
        {
            Core::Hook::Call<void>(0x00928A50, FieldAt<void*>(pPed, 0x78), 0x3B, Core::StaticRef<float>(0x00EBE374));
            return true;
        }

        Core::Hook::CallStdcall<void>(0x009AE3F0, pPed);
        FieldAt<uint32_t>(pPed, 0x26C) &= ~0x2000u;
        FieldAt<uint32_t>(pPed, 0x118) |= 1u;
        FieldAt<uint8_t>(FieldAt<void*>(pPed, 0x224), 0x246) = 2;

        if (FieldAt<uint8_t>(pPed, 0x219) != 0)
        {
            void* pParent = FieldAt<void*>(this, 0x04);
            if (pParent && CallVMethod<int32_t>(pParent, 3) == 0x10C)
            {
                FieldAt<uint32_t>(FieldAt<void*>(pPed, 0xA90), 0x50) |= 0x2000u;
                void* pMoveMgr = PtrAt<void>(FieldAt<void*>(pPed, 0x224), 0x44);
                void* pActiveMove = Core::Hook::CallMethod<void*>(0x009E5720, pMoveMgr, 1);

                bool needCreatePlayerMove = false;
                if (FieldAt<uint8_t>(this, 0x88) != 0)
                {
                    if (pActiveMove)
                    {
                        MakeTaskAbortableWrapper(pActiveMove, pPed, 2, nullptr);
                    }
                    needCreatePlayerMove = true;
                }
                else
                {
                    void* pCheck = Core::Hook::CallMethod<void*>(0x009E5720, pMoveMgr, 1);
                    if (!pCheck)
                    {
                        needCreatePlayerMove = true;
                    }
                    else
                    {
                        void* pCheck2 = Core::Hook::CallMethod<void*>(0x009E5720, pMoveMgr, 1);
                        if (CallVMethod<int32_t>(pCheck2, 3) != 2)
                        {
                            needCreatePlayerMove = true;
                        }
                    }
                }

                if (needCreatePlayerMove)
                {
                    void* pNewMove = TaskPoolAlloc();
                    if (pNewMove)
                    {
                        pNewMove = Core::Hook::CallMethod<void*>(0x009AE430, pNewMove);
                    }
                    Core::Hook::CallMethod<void>(0x009E5E20, PtrAt<void>(FieldAt<void*>(pPed, 0x224), 0x44), pNewMove, 1);
                }

                void* pCurMove = Core::Hook::CallMethod<void*>(0x009E5720, PtrAt<void>(FieldAt<void*>(pPed, 0x224), 0x44), 1);
                void* pMoveIf = CallVMethod<void*>(pCurMove, 12);
                CallVMethod<void>(pMoveIf, 4, 1);
            }
        }

        Core::Hook::CallMethod<void>(0x009AE410, this, pPed);
        FieldAt<uint8_t>(this, 0x88) = 0;
        FieldAt<uint32_t>(pPed, 0x29C) |= 0x2000u;
        return false;
    }

    void __thiscall CTaskSimpleMoveSwim::GetTarget(TaskVec3* outTarget)
    {
        outTarget->x = FieldAt<float>(this, 0x20);
        outTarget->y = FieldAt<float>(this, 0x24);
        outTarget->z = FieldAt<float>(this, 0x28);
    }

    // =========================================================================
    // CTaskSimpleMovePlayer (vt = 0x00D80B34)
    // =========================================================================

    void* __thiscall CTaskSimpleMovePlayer::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x009AE460, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskSimpleMovePlayer::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x009AE430, pNew);
    }

    bool __thiscall CTaskSimpleMovePlayer::MakeAbortable(void* /*pPed*/, int32_t /*priority*/, void* /*pEvent*/)
    {
        FieldAt<float>(this, 0x24) = 0.0f;
        return true;
    }

    bool __thiscall CTaskSimpleMovePlayer::ProcessPed(void* pPed)
    {
        if (FieldAt<uint8_t>(pPed, 0x219) == 0)
        {
            return true;
        }

        void* pPad = Core::Hook::CallMethod<void*>(0x009BE5D0, pPed);
        FieldAt<uint32_t>(FieldAt<void*>(pPed, 0xA90), 0x50) |= 0x2000u;

        if (FieldAt<uint8_t>(this, 0x21) == 0)
        {
            FieldAt<uint8_t>(this, 0x20) = 0;
        }
        bool flag20 = FieldAt<uint8_t>(this, 0x20) != 0;
        FieldAt<uint8_t>(this, 0x21) = 0;

        if (flag20)
        {
            Core::Hook::CallMethod<void>(0x009B54A0, this, pPed);
        }
        else
        {
            Core::Hook::CallMethod<void>(0x009AF7B0, this, pPed);
        }

        if (Core::StaticRef<int32_t>(0x010F8044) == 2
            && (FieldAt<uint8_t>(pPed, 0x1E2) & 0x0Fu) >= 2u
            && ((FieldAt<uint32_t>(pPed, 0x24) >> 5) & 1u) == 0)
        {
            FieldAt<uint32_t>(pPed, 0xBF0) |= 2u;
            return false;
        }

        if (FieldAt<uint8_t>(pPad, 0x328D) != 0 && Core::StaticRef<int32_t>(0x010C7C60) != 0)
        {
            if (!Core::Hook::CallMethod<bool>(0x0089C780, pPed))
            {
                if (static_cast<uint8_t>(FieldAt<uint8_t>(pPad, 0x27DE) ^ FieldAt<uint8_t>(pPad, 0x27DC)) > 0x7Fu)
                {
                    Core::Hook::CallMethod<void>(0x008A70C0, pPed, 1, -1);
                    FieldAt<uint32_t>(pPed, 0xBF0) |= 2u;
                    return false;
                }
            }
            if (Core::Hook::CallMethod<bool>(0x0089C780, pPed))
            {
                if (static_cast<uint8_t>(FieldAt<uint8_t>(pPad, 0x27DE) ^ FieldAt<uint8_t>(pPad, 0x27DC)) <= 0x7Fu)
                {
                    Core::Hook::CallMethod<void>(0x008A70C0, pPed, 0, -1);
                }
            }
        }
        else
        {
            uint8_t base = FieldAt<uint8_t>(pPad, 0x27DC);
            if (static_cast<uint8_t>(FieldAt<uint8_t>(pPad, 0x27DE) ^ base) > 0x7Fu
                && static_cast<uint8_t>(FieldAt<uint8_t>(pPad, 0x27DF) ^ base) <= 0x7Fu)
            {
                if (Core::Hook::CallMethod<bool>(0x0089C780, pPed))
                {
                    Core::Hook::CallMethod<void>(0x008A70C0, pPed, 0, -1);
                }
                else if (Core::Hook::CallMethod<bool>(0x0089C7A0, pPed))
                {
                    Core::Hook::CallMethod<void>(0x008A70C0, pPed, 1, -1);
                }
            }
        }

        FieldAt<uint32_t>(pPed, 0xBF0) |= 2u;
        return false;
    }

    // =========================================================================
    // CTaskSimplePathfindProblem (vt = 0x00D843B4)
    // =========================================================================

    void* __thiscall CTaskSimplePathfindProblem::ScalarDeletingDtor(uint8_t flags)
    {
        FieldAt<uint32_t>(this, 0x00) = static_cast<uint32_t>(Core::Rebase(0x00D843B4u));
        Core::Hook::CallMethod<void>(0x00A1D780, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskSimplePathfindProblem::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        Core::Hook::CallMethod<void*>(0x00A1D730, pNew, FieldAt<int32_t>(this, 0x30), 0, 0, Core::StaticRef<float>(0x00D5829C));
        FieldAt<uint32_t>(pNew, 0x00) = static_cast<uint32_t>(Core::Rebase(0x00D843B4u));
        return pNew;
    }

    int32_t __thiscall CTaskSimplePathfindProblem::GetTaskType()
    {
        return 280; // 0x118
    }

    bool __thiscall CTaskSimplePathfindProblem::MakeAbortable(void* /*pPed*/, int32_t priority, void* /*pEvent*/)
    {
        if (priority == 0)
        {
            FieldAt<uint32_t>(this, 0x38) = GameTimeMs();
            FieldAt<int32_t>(this, 0x3C) = -1;
            FieldAt<uint8_t>(this, 0x40) = 1;
        }
        return true;
    }

    float __thiscall CTaskSimplePathfindProblem::GetSlot6(void* /*pPed*/)
    {
        return Core::StaticRef<float>(0x00EBE000);
    }

    bool __thiscall CTaskSimplePathfindProblem::ProcessPed(void* pPed)
    {
        FieldAt<CTaskVec4>(this, 0x20) = FieldAt<CTaskVec4>(FieldAt<void*>(pPed, 0x20), 0x30);

        bool skipRagdoll = false;
        if (FieldAt<uint8_t>(this, 0x40) == 0)
        {
            int32_t dur = FieldAt<int32_t>(this, 0x30);
            if (dur >= 0)
            {
                FieldAt<uint32_t>(this, 0x38) = GameTimeMs();
                FieldAt<int32_t>(this, 0x3C) = dur;
                FieldAt<uint8_t>(this, 0x40) = 1;
                if (FieldAt<uint8_t>(pPed, 0x26C) & 4u)
                {
                    skipRagdoll = true;
                }
            }
        }

        if (!skipRagdoll)
        {
            Core::Hook::CallMethod<void>(0x008A07E0, pPed, 1);
            Core::Hook::CallMethod<void>(0x008A0850, pPed, 0.0f);
        }

        if (FieldAt<uint8_t>(this, 0x44) == 0 && FieldAt<uint8_t>(this, 0x40) != 0)
        {
            if (FieldAt<uint8_t>(this, 0x41) != 0)
            {
                FieldAt<uint32_t>(this, 0x38) = GameTimeMs();
                FieldAt<uint8_t>(this, 0x41) = 0;
            }
            if (static_cast<int32_t>(FieldAt<uint32_t>(this, 0x38) + FieldAt<uint32_t>(this, 0x3C))
                <= static_cast<int32_t>(GameTimeMs()))
            {
                return true;
            }
        }
        return false;
    }

    // =========================================================================
    // CTaskSimpleMoveStandStill (vt = 0x00D86544)
    // =========================================================================

    void* __thiscall CTaskSimpleMoveStandStill::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A1D710, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskSimpleMoveStandStill::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(
            0x00A1D6B0, pNew,
            FieldAt<int32_t>(this, 0x30),
            static_cast<uint32_t>(FieldAt<uint8_t>(this, 0x38)),
            static_cast<uint32_t>(FieldAt<uint8_t>(this, 0x39)),
            FieldAt<float>(this, 0x34));
    }

    int32_t __thiscall CTaskSimpleMoveStandStill::GetTaskType()
    {
        return 282; // 0x11A
    }

    bool __thiscall CTaskSimpleMoveStandStill::MakeAbortable(void* /*pPed*/, int32_t priority, void* /*pEvent*/)
    {
        if (priority == 0)
        {
            FieldAt<uint32_t>(this, 0x3C) = GameTimeMs();
            FieldAt<int32_t>(this, 0x40) = -1;
            FieldAt<uint8_t>(this, 0x44) = 1;
        }
        return true;
    }

    bool __thiscall CTaskSimpleMoveStandStill::ProcessPed(void* pPed)
    {
        Core::Hook::CallMethod<void>(0x00BC9B00, FieldAt<void*>(pPed, 0xA90), 0.0f, 0.0f, 0);
        FieldAt<CTaskVec4>(this, 0x20) = FieldAt<CTaskVec4>(FieldAt<void*>(pPed, 0x20), 0x30);

        if (FieldAt<uint8_t>(this, 0x44) == 0 && FieldAt<int32_t>(this, 0x30) >= 0)
        {
            FieldAt<uint32_t>(this, 0x3C) = GameTimeMs();
            FieldAt<int32_t>(this, 0x40) = FieldAt<int32_t>(this, 0x30);
            FieldAt<uint8_t>(this, 0x44) = 1;
            if ((FieldAt<uint8_t>(pPed, 0x26C) & 4u) == 0)
            {
                Core::Hook::CallMethod<void>(0x008A0850, pPed, 0.0f);
            }
        }
        else
        {
            Core::Hook::CallMethod<void>(0x008A07E0, pPed, 1);
        }

        if (FieldAt<uint8_t>(this, 0x38) == 0 && FieldAt<uint8_t>(this, 0x44) != 0)
        {
            if (FieldAt<uint8_t>(this, 0x45) != 0)
            {
                FieldAt<uint32_t>(this, 0x3C) = GameTimeMs();
                FieldAt<uint8_t>(this, 0x45) = 0;
            }
            if (static_cast<int32_t>(FieldAt<uint32_t>(this, 0x3C) + FieldAt<uint32_t>(this, 0x40))
                <= static_cast<int32_t>(GameTimeMs()))
            {
                return true;
            }
        }
        return false;
    }

    // =========================================================================
    // CTaskSimpleMoveWaitForNavMeshSpecialActionEvent (vt = 0x00D84444)
    // =========================================================================

    void* __thiscall CTaskSimpleMoveWaitForNavMeshSpecialActionEvent::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x009F1070, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskSimpleMoveWaitForNavMeshSpecialActionEvent::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(
            0x009F0FF0, pNew,
            FieldAt<int32_t>(this, 0x30),
            static_cast<uint32_t>(FieldAt<uint8_t>(this, 0x38)),
            static_cast<uint32_t>(FieldAt<uint8_t>(this, 0x39)),
            FieldAt<float>(this, 0x34));
    }

    int32_t __thiscall CTaskSimpleMoveWaitForNavMeshSpecialActionEvent::GetTaskType()
    {
        return 956; // 0x3BC
    }

    // =========================================================================
    // CTaskComplexUseClimbOnRoute (vt = 0x00D8449C)
    // =========================================================================

    void* __thiscall CTaskComplexUseClimbOnRoute::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x009F1170, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexUseClimbOnRoute::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(
            0x009F1090, pNew,
            FieldAt<float>(this, 0x48),
            PtrAt<CTaskVec4>(this, 0x20),
            FieldAt<float>(this, 0x40),
            PtrAt<CTaskVec4>(this, 0x30),
            FieldAt<void*>(this, 0x44),
            FieldAt<int32_t>(this, 0x58),
            PtrAt<CTaskVec4>(this, 0x60));
    }

    int32_t __thiscall CTaskComplexUseClimbOnRoute::GetTaskType()
    {
        return 296; // 0x128
    }

    void* __thiscall CTaskComplexUseClimbOnRoute::CreateNextSubTask(void* /*pPed*/)
    {
        if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) != 0x3A6)
        {
            return nullptr;
        }
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00AB4D90, pNew, 0x140, 0);
    }

    void* __thiscall CTaskComplexUseClimbOnRoute::CreateFirstSubTask(void* /*pPed*/)
    {
        CTaskVec4 pos{ FieldAt<float>(this, 0x20), FieldAt<float>(this, 0x24), FieldAt<float>(this, 0x28), 0.0f };
        float heading = FieldAt<float>(this, 0x40);

        if (void* pEnt = FieldAt<void*>(this, 0x44))
        {
            EnsureEntityMatrix(pEnt);
            Core::Hook::Call<void>(0x009F2F80, &pos, &heading, FieldAt<void*>(pEnt, 0x20));
        }

        void* pTask = TaskPoolAlloc();
        if (!pTask)
        {
            return nullptr;
        }
        pTask = Core::Hook::CallMethod<void*>(0x00A0B120, pTask, &pos, heading, Core::StaticRef<float>(0x00D8F340));
        FieldAt<float>(pTask, 0xDC) = Core::StaticRef<float>(0x00EBDFF0);
        FieldAt<float>(pTask, 0xE4) = Core::StaticRef<float>(0x00DC9290);
        FieldAt<int32_t>(pTask, 0xE8) = 1000;
        return pTask;
    }

    void* __thiscall CTaskComplexUseClimbOnRoute::ControlSubTask(void* pPed)
    {
        FieldAt<uint32_t>(pPed, 0x29C) |= 0x800u;

        if (FieldAt<uint8_t>(this, 0x54) != 0)
        {
            if (FieldAt<uint8_t>(this, 0x55) != 0)
            {
                FieldAt<uint32_t>(this, 0x4C) = GameTimeMs();
                FieldAt<uint8_t>(this, 0x55) = 0;
            }
            if (static_cast<int32_t>(FieldAt<uint32_t>(this, 0x4C) + FieldAt<uint32_t>(this, 0x50))
                <= static_cast<int32_t>(GameTimeMs()))
            {
                if (AbortSubTaskInline(this, pPed, 1, nullptr))
                {
                    if (FieldAt<int32_t>(this, 0x58) >= 0)
                    {
                        CallVMethod<void>(pPed, 31, PtrAt<void>(this, 0x60), Core::StaticRef<float>(0x00EBE374), 1);
                    }
                    return nullptr;
                }
            }
        }

        if (void* pEnt = FieldAt<void*>(this, 0x44))
        {
            if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0x3A6)
            {
                CTaskVec4 pos{ FieldAt<float>(this, 0x20), FieldAt<float>(this, 0x24), FieldAt<float>(this, 0x28), 0.0f };
                float heading = FieldAt<float>(this, 0x40);
                EnsureEntityMatrix(pEnt);
                Core::Hook::Call<void>(0x009F2F80, &pos, &heading, FieldAt<void*>(pEnt, 0x20));
                void* pSub = FieldAt<void*>(this, 0x08);
                FieldAt<CTaskVec4>(pSub, 0xC0) = pos;
                FieldAt<float>(pSub, 0xD8) = heading;
            }
        }

        return FieldAt<void*>(this, 0x08);
    }

    // =========================================================================
    // CTaskComplexUseDropDownOnRoute (vt = 0x00D844F4)
    // =========================================================================

    void* __thiscall CTaskComplexUseDropDownOnRoute::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x009F1280, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexUseDropDownOnRoute::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(
            0x009F11A0, pNew,
            FieldAt<float>(this, 0x48),
            PtrAt<CTaskVec4>(this, 0x20),
            FieldAt<float>(this, 0x40),
            PtrAt<CTaskVec4>(this, 0x30),
            FieldAt<void*>(this, 0x44),
            FieldAt<int32_t>(this, 0x58),
            PtrAt<CTaskVec4>(this, 0x60));
    }

    int32_t __thiscall CTaskComplexUseDropDownOnRoute::GetTaskType()
    {
        return 297; // 0x129
    }

    void* __thiscall CTaskComplexUseDropDownOnRoute::CreateNextSubTask(void* /*pPed*/)
    {
        CTaskVec4 pos{ FieldAt<float>(this, 0x20), FieldAt<float>(this, 0x24), FieldAt<float>(this, 0x28), 0.0f };
        float heading = FieldAt<float>(this, 0x40);

        if (void* pEnt = FieldAt<void*>(this, 0x44))
        {
            EnsureEntityMatrix(pEnt);
            Core::Hook::Call<void>(0x009F2F80, &pos, &heading, FieldAt<void*>(pEnt, 0x20));
        }

        if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) != 0x3A6)
        {
            return nullptr;
        }

        float dirX = Core::StaticRef<float>(0x00EBDED0) - static_cast<float>(std::sin(static_cast<double>(heading)));
        float dirY = static_cast<float>(std::cos(static_cast<double>(heading)));
        float step = Core::StaticRef<float>(0x00DCB2A4);

        CTaskVec4 targetPos{ pos.x + dirX * step, pos.y + dirY * step, pos.z, 0.0f };

        void* pGoTo = TaskPoolAlloc();
        if (pGoTo)
        {
            pGoTo = Core::Hook::CallMethod<void*>(
                0x00A13680, pGoTo, FieldAt<float>(this, 0x48), &targetPos, Core::StaticRef<float>(0x00D84E14), 0u, 0u);
            FieldAt<float>(pGoTo, 0xA4) = Core::StaticRef<float>(0x00EB4E38);
        }

        void* pCtrl = TaskPoolAlloc();
        if (!pCtrl)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00A1D830, pCtrl, pGoTo, nullptr, 0, 0.0f);
    }

    void* __thiscall CTaskComplexUseDropDownOnRoute::ControlSubTask(void* pPed)
    {
        if (FieldAt<uint8_t>(this, 0x54) != 0)
        {
            if (FieldAt<uint8_t>(this, 0x55) != 0)
            {
                FieldAt<uint32_t>(this, 0x4C) = GameTimeMs();
                FieldAt<uint8_t>(this, 0x55) = 0;
            }
            if (static_cast<int32_t>(FieldAt<uint32_t>(this, 0x4C) + FieldAt<uint32_t>(this, 0x50))
                <= static_cast<int32_t>(GameTimeMs()))
            {
                if (AbortSubTaskInline(this, pPed, 1, nullptr))
                {
                    if (FieldAt<int32_t>(this, 0x58) >= 0)
                    {
                        CallVMethod<void>(pPed, 31, PtrAt<void>(this, 0x60), Core::StaticRef<float>(0x00EBE374), 1);
                    }
                    return nullptr;
                }
            }
        }

        if (void* pEnt = FieldAt<void*>(this, 0x44))
        {
            CTaskVec4 pos{ FieldAt<float>(this, 0x20), FieldAt<float>(this, 0x24), FieldAt<float>(this, 0x28), 0.0f };
            float heading = FieldAt<float>(this, 0x40);
            EnsureEntityMatrix(pEnt);
            Core::Hook::Call<void>(0x009F2F80, &pos, &heading, FieldAt<void*>(pEnt, 0x20));

            int32_t subType = CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3);
            if (subType == 0x3A6)
            {
                void* pSub = FieldAt<void*>(this, 0x08);
                FieldAt<CTaskVec4>(pSub, 0xC0) = pos;
                FieldAt<float>(pSub, 0xD8) = heading;
            }
            else if (subType == 0x11D)
            {
                void* pMove = Core::Hook::CallMethod<void*>(0x00A1D940, FieldAt<void*>(this, 0x08), pPed);
                if (pMove && CallVMethod<int32_t>(pMove, 3) == 0x384)
                {
                    alignas(16) uint8_t matBuf[0x40] = {};
                    Core::Hook::CallMethod<void>(0x004251F0, matBuf, heading);
                    float step = Core::StaticRef<float>(0x00DCB2A4);
                    CTaskVec4 target{
                        pos.x + FieldAt<float>(matBuf, 0x10) * step,
                        pos.y + FieldAt<float>(matBuf, 0x14) * step,
                        pos.z + FieldAt<float>(matBuf, 0x18) * step,
                        0.0f
                    };
                    CallVMethod<void>(PtrAt<void>(pMove, 0x14), 9, pPed, &target, 0);
                }
            }
        }

        if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0x11D)
        {
            void* pMove = Core::Hook::CallMethod<void*>(0x00A1D940, FieldAt<void*>(this, 0x08), pPed);
            if (pMove && CallVMethod<int32_t>(pMove, 3) == 0x384)
            {
                CTaskVec4 outVec{};
                CTaskVec4* pTarget = CallVMethod<CTaskVec4*>(PtrAt<void>(pMove, 0x14), 7, &outVec);
                float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                if (pTarget->z - pPedPos[2] > Core::StaticRef<float>(0x00D50398))
                {
                    if (MakeTaskAbortableWrapper(this, pPed, 1, nullptr))
                    {
                        return nullptr;
                    }
                }
            }
        }

        return FieldAt<void*>(this, 0x08);
    }

    // =========================================================================
    // CTaskComplexUseLadderOnRoute (vt = 0x00D8454C)
    // =========================================================================

    void* __thiscall CTaskComplexUseLadderOnRoute::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x009F1340, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexUseLadderOnRoute::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(
            0x009F12B0, pNew,
            FieldAt<float>(this, 0x38),
            PtrAt<CTaskVec4>(this, 0x20),
            FieldAt<float>(this, 0x30),
            FieldAt<void*>(this, 0x34));
    }

    int32_t __thiscall CTaskComplexUseLadderOnRoute::GetTaskType()
    {
        return 298; // 0x12A
    }

    void* __thiscall CTaskComplexUseLadderOnRoute::CreateNextSubTask(void* /*pPed*/)
    {
        if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) != 0x3A6)
        {
            return nullptr;
        }
        int32_t moveState = Core::Hook::Call<int32_t>(0x00A28660, FieldAt<float>(this, 0x38));
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00CADB40, pNew, moveState);
    }

    void* __thiscall CTaskComplexUseLadderOnRoute::CreateFirstSubTask(void* /*pPed*/)
    {
        CTaskVec4 pos{ FieldAt<float>(this, 0x20), FieldAt<float>(this, 0x24), FieldAt<float>(this, 0x28), 0.0f };
        float heading = FieldAt<float>(this, 0x30);

        if (void* pEnt = FieldAt<void*>(this, 0x34))
        {
            EnsureEntityMatrix(pEnt);
            Core::Hook::Call<void>(0x009F2F80, &pos, &heading, FieldAt<void*>(pEnt, 0x20));
        }

        void* pTask = TaskPoolAlloc();
        if (!pTask)
        {
            return nullptr;
        }
        pTask = Core::Hook::CallMethod<void*>(0x00A0B120, pTask, &pos, heading, Core::StaticRef<float>(0x00D8F340));
        FieldAt<float>(pTask, 0xDC) = Core::StaticRef<float>(0x00EBDFF0);
        FieldAt<float>(pTask, 0xE4) = Core::StaticRef<float>(0x00DC9290);
        FieldAt<int32_t>(pTask, 0xE8) = 1000;
        return pTask;
    }

    void* __thiscall CTaskComplexUseLadderOnRoute::ControlSubTask(void* pPed)
    {
        if (FieldAt<uint8_t>(this, 0x44) != 0)
        {
            if (FieldAt<uint8_t>(this, 0x45) != 0)
            {
                FieldAt<uint32_t>(this, 0x3C) = GameTimeMs();
                FieldAt<uint8_t>(this, 0x45) = 0;
            }
            if (static_cast<int32_t>(FieldAt<uint32_t>(this, 0x3C) + FieldAt<uint32_t>(this, 0x40))
                <= static_cast<int32_t>(GameTimeMs()))
            {
                if (AbortSubTaskInline(this, pPed, 1, nullptr))
                {
                    return nullptr;
                }
            }
        }

        if (void* pEnt = FieldAt<void*>(this, 0x34))
        {
            if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0x3A6)
            {
                CTaskVec4 pos{ FieldAt<float>(this, 0x20), FieldAt<float>(this, 0x24), FieldAt<float>(this, 0x28), 0.0f };
                float heading = FieldAt<float>(this, 0x30);
                EnsureEntityMatrix(pEnt);
                Core::Hook::Call<void>(0x009F2F80, &pos, &heading, FieldAt<void*>(pEnt, 0x20));
                void* pSub = FieldAt<void*>(this, 0x08);
                FieldAt<CTaskVec4>(pSub, 0xC0) = pos;
                FieldAt<float>(pSub, 0xD8) = heading;
            }
        }

        return FieldAt<void*>(this, 0x08);
    }

    // =========================================================================
    // CTaskSimpleMoveNone (vt = 0x00D85024)
    // =========================================================================

    void* __thiscall CTaskSimpleMoveNone::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A28BC0, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskSimpleMoveNone::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        Core::Hook::CallMethod<void>(0x00A28B30, pNew, 1);
        FieldAt<uint32_t>(pNew, 0x00) = FieldAt<uint32_t>(this, 0x00);
        FieldAt<uint32_t>(pNew, 0x14) = FieldAt<uint32_t>(this, 0x14);
        return pNew;
    }

    int32_t __thiscall CTaskSimpleMoveNone::GetTaskType()
    {
        return 284; // 0x11C
    }

    // =========================================================================
    // CTaskSimpleMovePathfindProblem (vt = 0x00D850B4)
    // =========================================================================

    void* __thiscall CTaskSimpleMovePathfindProblem::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A1D710, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskSimpleMovePathfindProblem::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        Core::Hook::CallMethod<void*>(0x00A1D6B0, pNew, FieldAt<int32_t>(this, 0x30), 0, 0, Core::StaticRef<float>(0x00D5829C));
        FieldAt<uint32_t>(pNew, 0x00) = FieldAt<uint32_t>(this, 0x00);
        FieldAt<uint32_t>(pNew, 0x14) = FieldAt<uint32_t>(this, 0x14);
        return pNew;
    }

    int32_t __thiscall CTaskSimpleMovePathfindProblem::GetTaskType()
    {
        return 292; // 0x124
    }

    // =========================================================================
    // CTaskSimpleMoveBase (vt = 0x00D85144)
    // =========================================================================

    void* __thiscall CTaskSimpleMoveBase::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A09EE0, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    bool __thiscall CTaskSimpleMoveBase::ProcessPed(void* pPed)
    {
        if (CallVMethod<bool>(this, 20, pPed))
        {
            return true;
        }
        Core::Hook::CallMethod<void>(0x00A0C1D0, this, pPed);
        return false;
    }

    // =========================================================================
    // CTaskSimpleMoveGoToPoint (vt = 0x00D851DC)
    // =========================================================================

    void* __thiscall CTaskSimpleMoveGoToPoint::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A0A010, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskSimpleMoveGoToPoint::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        uint32_t flags = FieldAt<uint32_t>(this, 0xC4);
        pNew = Core::Hook::CallMethod<void*>(
            0x00A13680, pNew,
            FieldAt<float>(this, 0x18),
            PtrAt<CTaskVec4>(this, 0x40),
            FieldAt<float>(this, 0xA0),
            flags & 1u,
            (flags >> 1) & 1u);
        FieldAt<float>(pNew, 0xA4) = FieldAt<float>(this, 0xA4);
        FieldAt<uint32_t>(pNew, 0xC4) = (FieldAt<uint32_t>(pNew, 0xC4) & ~0x400u) | (flags & 0x400u);
        return pNew;
    }

    int32_t __thiscall CTaskSimpleMoveGoToPoint::GetTaskType()
    {
        return 900; // 0x384
    }

    bool __thiscall CTaskSimpleMoveGoToPoint::MakeAbortable(void* pPed, int32_t priority, void* /*pEvent*/)
    {
        Core::Hook::CallMethod<void>(0x00A0A240, this, pPed);
        if (priority == 1 || priority == 2)
        {
            return true;
        }
        FieldAt<uint32_t>(this, 0xC4) |= 0x10u;
        return false;
    }

    bool __thiscall CTaskSimpleMoveGoToPoint::ProcessMove(void* pPed)
    {
        if (FieldAt<uint8_t>(this, 0xC4) & 8u)
        {
            FieldAt<CTaskVec4>(this, 0x30) = FieldAt<CTaskVec4>(FieldAt<void*>(pPed, 0x20), 0x30);
        }

        FieldAt<uint32_t>(this, 0xC4) |= 0x80u;
        FieldAt<uint32_t>(pPed, 0xBF0) |= 2u;

        if ((FieldAt<uint8_t>(this, 0xC4) & 0x10u) != 0
            || Core::Hook::CallMethod<bool>(0x00A13730, this, PtrAt<CTaskVec4>(this, 0x40), pPed))
        {
            FieldAt<uint32_t>(this, 0xC4) |= 0x20u;
            Core::Hook::CallMethod<void>(0x00A0A240, this, pPed);
            return true;
        }

        FieldAt<float>(this, 0x18) = FieldAt<float>(this, 0x24);
        CTaskVec4* pTarget = PtrAt<CTaskVec4>(this, 0x90);
        *pTarget = FieldAt<CTaskVec4>(this, 0x40);

        float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
        float dx = pTarget->x - pPedPos[0];
        float dy = pTarget->y - pPedPos[1];
        float distSq = dx * dx + dy * dy;
        float invDist = (distSq != 0.0f) ? (Core::StaticRef<float>(0x00D50398) / std::sqrt(distSq)) : 0.0f;

        CTaskVec4 dirVec{ dx * invDist, dy * invDist, 0.0f, 0.0f };
        float dist = Core::StaticRef<float>(0x00D50398) / invDist;
        if (dist < Core::StaticRef<float>(0x00F35980))
        {
            FieldAt<uint32_t>(FieldAt<void*>(pPed, 0xA90), 0x50) |= 0x80000u;
        }

        if (FieldAt<uint8_t>(this, 0xB0) != 0)
        {
            if (FieldAt<uint8_t>(this, 0xB1) != 0)
            {
                FieldAt<uint32_t>(this, 0xA8) = GameTimeMs();
                FieldAt<uint8_t>(this, 0xB1) = 0;
            }
            uint32_t now = GameTimeMs();
            if (static_cast<int32_t>(FieldAt<uint32_t>(this, 0xA8) + FieldAt<uint32_t>(this, 0xAC))
                <= static_cast<int32_t>(now)
                && (FieldAt<uint8_t>(pPed, 0x274) & 0x80u) != 0)
            {
                FieldAt<uint32_t>(this, 0xAC) = Core::StaticRef<uint32_t>(0x01646FCC);
                FieldAt<uint32_t>(this, 0xA8) = now;
                FieldAt<uint8_t>(this, 0xB0) = 1;
                FieldAt<uint8_t>(this, 0xC0) = Core::Hook::CallMethod<uint8_t>(
                    0x00A0C4E0, this, pPed, &dirVec, PtrAt<CTaskVec4>(this, 0x70));
            }
        }

        if (Core::StaticRef<uint8_t>(0x00F34CAD) != 0
            && IsTaskTimerExpired(PtrAt<void>(this, 0xB4))
            && (FieldAt<uint32_t>(pPed, 0x274) & 0x100u) != 0)
        {
            FieldAt<uint32_t>(this, 0xB4) = GameTimeMs();
            FieldAt<uint32_t>(this, 0xB8) = Core::StaticRef<uint32_t>(0x01646FD0);
            FieldAt<uint8_t>(this, 0xBC) = 1;

            CTaskVec4 combined{
                dirVec.x + FieldAt<float>(this, 0x70),
                dirVec.y + FieldAt<float>(this, 0x74),
                dirVec.z + FieldAt<float>(this, 0x78),
                0.0f
            };
            Core::Hook::CallMethod<void>(0x0042F5D0, &combined);
            FieldAt<uint8_t>(this, 0xC1) = Core::Hook::CallMethod<uint8_t>(
                0x00A0CC70, this, pPed, &combined, PtrAt<CTaskVec4>(this, 0x80));
        }

        if (FieldAt<uint8_t>(this, 0xC0) != 0 || FieldAt<uint8_t>(this, 0xC1) != 0)
        {
            float scale = Core::StaticRef<float>(0x00F34CC4);
            float* curPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
            float avoidX = FieldAt<float>(this, 0x70) + FieldAt<float>(this, 0x80);
            float avoidY = FieldAt<float>(this, 0x74) + FieldAt<float>(this, 0x84);
            float avoidZ = FieldAt<float>(this, 0x78) + FieldAt<float>(this, 0x88);

            float sx = dirVec.x * scale;
            float sy = dirVec.y * scale;
            float sz = dirVec.z * scale;

            pTarget->x = curPos[0] + sx + avoidX;
            pTarget->y = curPos[1] + sy + avoidY;
            pTarget->z = curPos[2] + sz + avoidZ;

            float dot = avoidX * sx + avoidY * sy + avoidZ * sz;
            if (dot < 0.0f)
            {
                float denom = Core::StaticRef<float>(0x00F34CC8);
                float t = ((Core::StaticRef<float>(0x00EBDED0) - dot) - denom) * (Core::StaticRef<float>(0x00D50398) / denom);
                float clamped = (t < 0.0f) ? 0.0f : t;
                float mult = Core::StaticRef<float>(0x00D50398) - clamped;
                float minMult = Core::StaticRef<float>(0x00DCE03C);
                if (mult < minMult)
                {
                    mult = minMult;
                }
                FieldAt<float>(this, 0x18) = mult * FieldAt<float>(this, 0x24);
            }
        }
        else if (Core::StaticRef<uint8_t>(0x00F34CAE) != 0
                 && (FieldAt<uint32_t>(pPed, 0x29C) & 0x800u) != 0)
        {
            float* curPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
            CTaskVec4 segStart{ FieldAt<float>(this, 0x30), FieldAt<float>(this, 0x34), 0.0f, 0.0f };
            CTaskVec4 segDelta{
                FieldAt<float>(this, 0x40) - segStart.x,
                FieldAt<float>(this, 0x44) - segStart.y,
                0.0f, 0.0f
            };
            CTaskVec4 pedPt{ curPos[0], curPos[1], 0.0f, 0.0f };

            float proj = Core::Hook::Call<float>(0x005C32F0, &segStart, &segDelta, &pedPt);
            CTaskVec4 corr{
                segStart.x + segDelta.x * proj - pedPt.x,
                segStart.y + segDelta.y * proj - pedPt.y,
                segStart.z + segDelta.z * proj - pedPt.z,
                0.0f
            };
            if (corr.x * corr.x + corr.y * corr.y > Core::StaticRef<float>(0x00F34CE0))
            {
                Core::Hook::CallMethod<void>(0x0042F5D0, &corr);
                float scale = Core::StaticRef<float>(0x00F34CC4);
                float weight = FieldAt<float>(pPed, 0x290);
                float* pedNow = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                pTarget->x = pedNow[0] + dirVec.x * scale + corr.x * weight;
                pTarget->y = pedNow[1] + dirVec.y * scale + corr.y * weight;
                pTarget->z = pedNow[2] + dirVec.z * scale + corr.z * weight;
            }
        }

        CallVMethod<void>(this, 22, pPed, pTarget);
        CallVMethod<void>(this, 23, pPed, pTarget);

        if (Core::StaticRef<uint8_t>(0x00F34CAC) != 0
            && ((FieldAt<uint32_t>(FieldAt<void*>(pPed, 0xA90), 0x50) >> 1) & 1u) == 0
            && FieldAt<float>(this, 0x24) >= Core::StaticRef<float>(0x00DCB2A4))
        {
            float mbrDiff = FieldAt<float>(this, 0x24) - Core::StaticRef<float>(0x00F34CF8);
            float angDiff = Core::Hook::Call<float>(0x00A4E400, FieldAt<float>(pPed, 0xAB4) - FieldAt<float>(pPed, 0xAB0));
            float absAng = Core::Hook::Call<float>(0x00424C00, angDiff);
            if (absAng > Core::StaticRef<float>(0x00F34CB0)
                && FieldAt<float>(this, 0x18) > Core::StaticRef<float>(0x00F34CF8))
            {
                if (CallVMethod<void*>(FieldAt<void*>(pPed, 0xA90), 21, FieldAt<void*>(pPed, 0x78)) != nullptr)
                {
                    FieldAt<float>(this, 0x18) = FieldAt<float>(this, 0x24);
                }
                else
                {
                    float norm = absAng / (Core::StaticRef<float>(0x00EBDFF0) - Core::StaticRef<float>(0x00F34CB0));
                    if (norm < 0.0f) norm = 0.0f;
                    else if (norm > Core::StaticRef<float>(0x00D50398)) norm = Core::StaticRef<float>(0x00D50398);

                    float drop = norm * mbrDiff * Core::StaticRef<float>(0x00DCB2A4);
                    float* curPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                    CTaskVec4 toGoal{
                        FieldAt<float>(this, 0x40) - curPos[0],
                        FieldAt<float>(this, 0x44) - curPos[1],
                        0.0f, 0.0f
                    };
                    float goalDist = Core::Hook::Call<float>(0x009F0900, &toGoal);
                    if (goalDist < Core::StaticRef<float>(0x00DCB2A4))
                    {
                        drop += (Core::StaticRef<float>(0x00D50398) - goalDist * Core::StaticRef<float>(0x00DCE03C));
                    }
                    FieldAt<float>(this, 0x18) = Core::Hook::Call<float>(
                        0x0041EBC0, FieldAt<float>(this, 0x24) - drop, Core::StaticRef<float>(0x00F34CF8));
                }
            }
        }

        if (!Core::Hook::CallMethod<bool>(0x00A0D330, this, pPed, pTarget))
        {
            FieldAt<float>(this, 0x18) = 0.0f;
        }

        if (FieldAt<uint32_t>(this, 0xC4) & 0x100u)
        {
            Core::Hook::CallMethod<void>(0x00A0A240, this, pPed);
            FieldAt<uint32_t>(this, 0xC4) &= ~0x100u;
        }

        Core::Hook::CallMethod<void>(0x00A0A0F0, this, pPed);
        FieldAt<uint32_t>(this, 0xC4) &= ~0x40u;

        if (FieldAt<uint8_t>(this, 0xC4) & 8u)
        {
            void* pIntel = FieldAt<void*>(pPed, 0x224);
            void* pSubObj = CallVMethod<void*>(pIntel, 2);
            Core::Hook::CallMethod<void>(0x00A558F0, pSubObj, pPed, 0);
            FieldAt<uint32_t>(this, 0xC4) &= ~8u;
        }
        return false;
    }

    TaskVec4* __thiscall CTaskSimpleMoveGoToPoint::GetTargetPtr()
    {
        return PtrAt<TaskVec4>(this, 0x90);
    }

    void __thiscall CTaskSimpleMoveGoToPoint::UpdateMoveBlendRatio(void* pPed, TaskVec4* pTarget)
    {
        if (FieldAt<uint8_t>(pPed, 0x219) == 0)
        {
            return;
        }

        if ((FieldAt<uint8_t>(this, 0xC4) & 1u) != 0
            && !Core::Hook::CallMethod<bool>(0x0089C780, pPed)
            && FieldAt<uint32_t>(FieldAt<void*>(pPed, 0x228), 0x4BC) == 0)
        {
            FieldAt<float>(this, 0x18) = Core::Hook::CallMethod<float>(0x00A0A080, this, pPed, pTarget);
            return;
        }
        FieldAt<float>(this, 0x18) = Core::Hook::CallMethod<float>(0x00A0A080, this, pPed, nullptr);
    }

    void __thiscall CTaskSimpleMoveGoToPoint::UpdateTargetHeading(void* pPed, TaskVec4* pTarget)
    {
        float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
        float dx = pTarget->x - pPedPos[0];
        float dy = pTarget->y - pPedPos[1];
        float distSq = dx * dx + dy * dy;
        float invLen = (distSq != 0.0f) ? (Core::StaticRef<float>(0x00D50398) / std::sqrt(distSq)) : 0.0f;

        float h = Core::Hook::Call<float>(0x00A4E320, dx * invLen, dy * invLen, 0.0f, 0.0f);
        FieldAt<float>(this, 0x20) = h;
        FieldAt<float>(this, 0x20) = Core::Hook::Call<float>(0x00A4E400, h);
    }

    // =========================================================================
    // CTaskSimpleMoveGoToPointOnRoute (vt = 0x00D8527C)
    // =========================================================================

    void* __thiscall CTaskSimpleMoveGoToPointOnRoute::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A0A280, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskSimpleMoveGoToPointOnRoute::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        uint32_t flags = FieldAt<uint32_t>(this, 0xC4);
        return Core::Hook::CallMethod<void*>(
            0x00A14120, pNew,
            FieldAt<float>(this, 0x18),
            PtrAt<CTaskVec4>(this, 0x40),
            PtrAt<CTaskVec4>(this, 0xD0),
            static_cast<uint32_t>(FieldAt<uint8_t>(this, 0xE0)),
            FieldAt<float>(this, 0xA0),
            flags & 1u,
            (flags >> 1) & 1u);
    }

    int32_t __thiscall CTaskSimpleMoveGoToPointOnRoute::GetTaskType()
    {
        return 943; // 0x3AF
    }

    void __thiscall CTaskSimpleMoveGoToPointOnRoute::UpdateMoveBlendRatio(void* pPed, TaskVec4* pTarget)
    {
        if (FieldAt<uint8_t>(this, 0xE0) == 0)
        {
            return;
        }

        float desiredMbr = FieldAt<float>(this, 0x24);
        if (((FieldAt<uint32_t>(FieldAt<void*>(pPed, 0xA90), 0x50) >> 1) & 1u) != 0
            || desiredMbr <= Core::StaticRef<float>(0x00D50398))
        {
            FieldAt<float>(this, 0x18) = desiredMbr;
            return;
        }

        uint32_t& initFlags = Core::StaticRef<uint32_t>(0x01647350);
        if ((initFlags & 1u) == 0)
        {
            initFlags |= 1u;
            Core::StaticRef<float>(0x0164734C) = Core::StaticRef<float>(0x00DCAFF0);
        }
        if ((initFlags & 2u) == 0)
        {
            initFlags |= 2u;
            Core::StaticRef<float>(0x01647348) = Core::StaticRef<float>(0x00DCB2A4);
        }

        float distThreshold = 0.0f;
        float minSlowMbr = 0.0f;
        if (desiredMbr > Core::StaticRef<float>(0x00DCB2A4))
        {
            distThreshold = Core::StaticRef<float>(0x00DCB2A0);
            minSlowMbr = Core::StaticRef<float>(0x01647348);
        }
        else
        {
            distThreshold = Core::StaticRef<float>(0x00DCD0EC);
            minSlowMbr = Core::StaticRef<float>(0x0164734C);
        }

        float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
        CTaskVec4 seg1{ pTarget->x - pPedPos[0], pTarget->y - pPedPos[1], 0.0f, 0.0f };
        float seg1Len = Core::Hook::Call<float>(0x009F0900, &seg1);

        if ((initFlags & 4u) == 0)
        {
            initFlags |= 4u;
            Core::StaticRef<float>(0x01647344) = static_cast<float>(std::cos(Core::StaticRef<double>(0x00D85CB8)));
        }

        if (seg1Len >= distThreshold)
        {
            FieldAt<float>(this, 0x18) = desiredMbr;
            return;
        }

        CTaskVec4 seg2{
            FieldAt<float>(this, 0xD0) - pTarget->x,
            FieldAt<float>(this, 0xD4) - pTarget->y,
            0.0f, 0.0f
        };
        Core::Hook::CallMethod<void>(0x0042F5D0, &seg2);

        float cosThresh = Core::StaticRef<float>(0x01647344);
        float factor = Core::StaticRef<float>(0x00D50398);
        if (cosThresh != 0.0f)
        {
            float dot = seg2.y * seg1.y + seg2.x * seg1.x + seg2.z * seg1.z;
            factor = dot / cosThresh;
            if (factor < 0.0f) factor = 0.0f;
            else if (factor > Core::StaticRef<float>(0x00D50398)) factor = Core::StaticRef<float>(0x00D50398);
        }

        float diff = desiredMbr - minSlowMbr;
        float outMbr = (factor * factor) * diff + (desiredMbr - diff);
        if (outMbr > desiredMbr) outMbr = desiredMbr;
        if (outMbr < Core::StaticRef<float>(0x00D84E3C)) outMbr = Core::StaticRef<float>(0x00D84E3C);
        FieldAt<float>(this, 0x18) = outMbr;
    }

    void __thiscall CTaskSimpleMoveGoToPointOnRoute::UpdateTargetHeading(void* pPed, TaskVec4* pTarget)
    {
        CTaskSimpleMoveGoToPoint::UpdateTargetHeading(pPed, pTarget);
    }

    // =========================================================================
    // CTaskSimpleMoveTrackingEntity (vt = 0x00D8531C)
    // =========================================================================

    void* __thiscall CTaskSimpleMoveTrackingEntity::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A0A2B0, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskSimpleMoveTrackingEntity::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(
            0x00A141A0, pNew,
            FieldAt<float>(this, 0x24),
            FieldAt<void*>(this, 0x28),
            PtrAt<CTaskVec4>(this, 0x30),
            static_cast<uint32_t>(FieldAt<uint8_t>(this, 0x58) & 1u));
    }

    int32_t __thiscall CTaskSimpleMoveTrackingEntity::GetTaskType()
    {
        return 941; // 0x3AD
    }

    bool __thiscall CTaskSimpleMoveTrackingEntity::MakeAbortable(void* pPed, int32_t priority, void* /*pEvent*/)
    {
        if (priority == 1)
        {
            return true;
        }
        if (priority == 2)
        {
            Core::Hook::CallMethod<void>(0x008A07E0, pPed, 1);
            return true;
        }
        FieldAt<uint8_t>(this, 0x58) |= 2u;
        return false;
    }

    bool __thiscall CTaskSimpleMoveTrackingEntity::ProcessMove(void* pPed)
    {
        if (FieldAt<void*>(this, 0x28) == nullptr || (FieldAt<uint8_t>(this, 0x58) & 2u) != 0)
        {
            return true;
        }

        Core::Hook::CallMethod<void>(0x00A0D9D0, this);

        if (Core::Hook::CallMethod<void*>(0x009EBF50, FieldAt<void*>(pPed, 0x78), 0x0F) != nullptr)
        {
            if (FieldAt<float>(this, 0x54) == Core::StaticRef<float>(0x00EBDED0))
            {
                FieldAt<float>(this, 0x54) = Core::StaticRef<float>(0x00D50398);
            }
        }

        float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
        float dx = FieldAt<float>(this, 0x40) - pPedPos[0];
        float dy = FieldAt<float>(this, 0x44) - pPedPos[1];
        float dist2D = std::sqrt(dx * dx + dy * dy);

        void* pTargetEnt = FieldAt<void*>(this, 0x28);
        CTaskVec4 velBuf{};
        CTaskVec4* pVel = CallVMethod<CTaskVec4*>(pTargetEnt, 59, &velBuf);
        float targetSpeed = std::sqrt(pVel->x * pVel->x + pVel->y * pVel->y + pVel->z * pVel->z);

        EnsureEntityMatrix(pTargetEnt);
        float* pEntFwd = PtrAt<float>(FieldAt<void*>(pTargetEnt, 0x20), 0x10);
        float planeD = Core::StaticRef<float>(0x00EBDED0)
            - (FieldAt<float>(this, 0x48) * pEntFwd[2]
               + FieldAt<float>(this, 0x44) * pEntFwd[1]
               + FieldAt<float>(this, 0x40) * pEntFwd[0]);

        EnsureEntityMatrix(pTargetEnt);
        pEntFwd = PtrAt<float>(FieldAt<void*>(pTargetEnt, 0x20), 0x10);
        pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
        float signedDist = pEntFwd[2] * pPedPos[2] + pEntFwd[1] * pPedPos[1] + pEntFwd[0] * pPedPos[0] + planeD;
        float negDist = Core::StaticRef<float>(0x00EBDED0) - signedDist;

        if (negDist < Core::StaticRef<float>(0x00DCC5DC))
        {
            float m = FieldAt<float>(this, 0x18) - Core::StaticRef<float>(0x00DCE034);
            if (m < Core::StaticRef<float>(0x00D796E4)) m = Core::StaticRef<float>(0x00D796E4);
            FieldAt<float>(this, 0x50) = m;
        }
        else if (negDist < Core::StaticRef<float>(0x00EBDFC4))
        {
            float m = FieldAt<float>(this, 0x18) - Core::StaticRef<float>(0x00D529C4);
            if (m < Core::StaticRef<float>(0x00D796E4)) m = Core::StaticRef<float>(0x00D796E4);
            FieldAt<float>(this, 0x50) = m;
        }
        else if (negDist > Core::StaticRef<float>(0x00DCB2A4))
        {
            float m = FieldAt<float>(this, 0x18) + Core::StaticRef<float>(0x00DCE034);
            FieldAt<float>(this, 0x50) = Core::Hook::Call<float>(0x0041EBF0, Core::StaticRef<float>(0x00DCD0EC), m);
        }
        else if (negDist > Core::StaticRef<float>(0x00D50398))
        {
            float m = FieldAt<float>(this, 0x18) + Core::StaticRef<float>(0x00D529C4);
            FieldAt<float>(this, 0x50) = Core::Hook::Call<float>(0x0041EBF0, Core::StaticRef<float>(0x00DCD0EC), m);
        }
        else
        {
            float speedMbr = Core::Hook::Call<float>(0x00A09F00, pPed, targetSpeed);
            float clampedMbr = Core::Hook::Call<float>(0x0041EBC0, Core::StaticRef<float>(0x00D796E4), speedMbr);
            float curMbr = FieldAt<float>(this, 0x18);
            if (clampedMbr > curMbr)
            {
                float stepUp = FieldAt<float>(this, 0x50) + Core::StaticRef<float>(0x00DCB2A8);
                FieldAt<float>(this, 0x50) = (stepUp > clampedMbr) ? clampedMbr : stepUp;
            }
            else if (curMbr > clampedMbr)
            {
                float stepDown = FieldAt<float>(this, 0x50) - Core::StaticRef<float>(0x00DCB2A8);
                FieldAt<float>(this, 0x50) = (clampedMbr > stepDown) ? clampedMbr : stepDown;
            }
        }

        if (signedDist < Core::StaticRef<float>(0x00EBDED4) || dist2D > Core::StaticRef<float>(0x00DCB2A4))
        {
            float* pPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
            float h = Core::Hook::Call<float>(
                0x00A4E320,
                FieldAt<float>(this, 0x40), FieldAt<float>(this, 0x44),
                pPos[0], pPos[1]);
            FieldAt<float>(this, 0x20) = Core::Hook::Call<float>(0x00A4E400, h);
        }

        if (FieldAt<float>(this, 0x54) > Core::StaticRef<float>(0x00EBDED0))
        {
            FieldAt<float>(this, 0x54) -= GameTimeStep();
            FieldAt<float>(this, 0x50) = Core::StaticRef<float>(0x00D50398);
        }

        FieldAt<float>(this, 0x18) = FieldAt<float>(this, 0x50);
        return false;
    }

    TaskVec4* __thiscall CTaskSimpleMoveTrackingEntity::GetTargetPtr()
    {
        return PtrAt<TaskVec4>(this, 0x40);
    }

    // =========================================================================
    // CTaskComplexMoveCrossRoadAtTrafficLights (vt = 0x00D85744)
    // =========================================================================

    void* __thiscall CTaskComplexMoveCrossRoadAtTrafficLights::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A0ACF0, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexMoveCrossRoadAtTrafficLights::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        uint32_t flags = FieldAt<uint32_t>(this, 0x74);
        CTaskVec4* pMid = (flags & 2u) ? PtrAt<CTaskVec4>(this, 0x60) : nullptr;
        return Core::Hook::CallMethod<void*>(
            0x00A0F800, pNew,
            PtrAt<CTaskVec4>(this, 0x20),
            PtrAt<CTaskVec4>(this, 0x30),
            pMid,
            FieldAt<int32_t>(this, 0x50),
            (flags >> 2) & 1u);
    }

    int32_t __thiscall CTaskComplexMoveCrossRoadAtTrafficLights::GetTaskType()
    {
        return 952; // 0x3B8
    }

    void* __thiscall CTaskComplexMoveCrossRoadAtTrafficLights::CreateNextSubTask(void* pPed)
    {
        void* pSub = FieldAt<void*>(this, 0x08);
        int32_t subType = CallVMethod<int32_t>(pSub, 3);

        if (subType == 0x3B9)
        {
            if (FieldAt<uint8_t>(pSub, 0x60) != 0)
            {
                return Core::Hook::CallMethod<void*>(0x00A15FA0, this, pPed);
            }
            return nullptr;
        }

        if (subType == 0x386 || subType == 0x11A || subType == 0x3B7)
        {
            float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
            int32_t node = Core::Hook::Call<int32_t>(0x0088C100, pPedPos);
            int32_t lightState = Core::Hook::Call<int32_t>(
                0x0088CC70, node, FieldAt<float>(this, 0x44), FieldAt<float>(this, 0x40));
            if (FieldAt<int32_t>(this, 0x50) != 0 && lightState == 0 && (FieldAt<uint8_t>(this, 0x74) & 8u) != 0)
            {
                return Core::Hook::CallMethod<void*>(0x00A15FA0, this, pPed);
            }
            return Core::Hook::CallMethod<void*>(0x00A15F30, this);
        }

        if (subType == 0x3AE)
        {
            uint32_t flags = FieldAt<uint32_t>(this, 0x74);
            if ((flags & 1u) == 0)
            {
                float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                float heading = Core::Hook::Call<float>(
                    0x00A4E320,
                    FieldAt<float>(this, 0x30), FieldAt<float>(this, 0x34),
                    pPedPos[0], pPedPos[1]);
                void* pTurn = TaskPoolAlloc();
                if (!pTurn)
                {
                    return nullptr;
                }
                return Core::Hook::CallMethod<void*>(
                    0x00A0A350, pTurn, heading, 1.0f, Core::StaticRef<float>(0x00D529C4));
            }
            FieldAt<uint32_t>(this, 0x74) = flags & ~1u;
            return nullptr;
        }

        return nullptr;
    }

    void* __thiscall CTaskComplexMoveCrossRoadAtTrafficLights::CreateFirstSubTask(void* pPed)
    {
        float speed = Core::StaticRef<float>(0x00D50398);
        if (FieldAt<uint32_t>(FieldAt<void*>(pPed, 0x21C), 0x12C) != 2)
        {
            speed = static_cast<float>(Core::GameCRT::Rand()) * Core::StaticRef<float>(0x00EBE17C)
                * Core::StaticRef<float>(0x00DCE03C) + Core::StaticRef<float>(0x00D50398);
        }

        void* pNav = TaskPoolAlloc();
        if (pNav)
        {
            pNav = Core::Hook::CallMethod<void*>(
                0x009F5B30, pNav, speed, PtrAt<CTaskVec4>(this, 0x20),
                1.0f, Core::StaticRef<float>(0x00D842E0), -1, 1u, 0u, 0, 0.0f, 1u);
            FieldAt<uint32_t>(pNav, 0xD8) |= 0x2000u;
            FieldAt<float>(pNav, 0x5C) = Core::StaticRef<float>(0x00DCB2A4);
        }
        return pNav;
    }

    void* __thiscall CTaskComplexMoveCrossRoadAtTrafficLights::ControlSubTask(void* pPed)
    {
        float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
        int32_t node = Core::Hook::Call<int32_t>(0x0088C100, pPedPos);
        int32_t lightState = Core::Hook::Call<int32_t>(
            0x0088CC70, node, FieldAt<float>(this, 0x44), FieldAt<float>(this, 0x40));

        uint32_t flags = FieldAt<uint32_t>(this, 0x74);
        if ((flags & 8u) == 0 && lightState != FieldAt<int32_t>(this, 0x70))
        {
            flags |= 8u;
            FieldAt<uint32_t>(this, 0x74) = flags;
        }

        if (FieldAt<int32_t>(this, 0x50) != 0 && (flags & 1u) != 0 && (flags & 4u) == 0)
        {
            void* pSub = FieldAt<void*>(this, 0x08);
            if (CallVMethod<int32_t>(pSub, 3) != 0x3AE)
            {
                return pSub;
            }

            if (FieldAt<uint8_t>(this, 0x5C) == 0)
            {
                FieldAt<uint32_t>(this, 0x54) = GameTimeMs();
                FieldAt<uint8_t>(this, 0x5C) = 1;
                FieldAt<uint32_t>(this, 0x58) = 1000;
            }
            else if (IsTaskTimerExpired(PtrAt<void>(this, 0x54)))
            {
                if (FieldAt<uint32_t>(FieldAt<void*>(pPed, 0x21C), 0x12C) != 2)
                {
                    float* curPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                    float dx = FieldAt<float>(this, 0x30) - curPos[0];
                    float dy = FieldAt<float>(this, 0x34) - curPos[1];
                    float dz = FieldAt<float>(this, 0x38) - curPos[2];
                    if (dx * dx + dy * dy + dz * dz > Core::StaticRef<float>(0x00D57060)
                        && (lightState == 1 || lightState == 2))
                    {
                        void* pMoveIf = PtrAt<void>(pSub, 0x14);
                        if (Core::Hook::CallMethod<int32_t>(0x0045A720, pMoveIf) < 3
                            && (Core::GameCRT::Rand() & 0x7FFF) < 0x1388)
                        {
                            float newMbr = Core::Hook::Call<float>(
                                0x00438960, Core::StaticRef<float>(0x00DCC5F4), Core::StaticRef<float>(0x00EBE2C0))
                                + Core::StaticRef<float>(0x00D50398);
                            if (Core::Hook::Call<bool>(0x00A0ABB0, pPed))
                            {
                                float minRun = Core::StaticRef<float>(0x00DCAFF0);
                                if (newMbr <= minRun) newMbr = minRun;
                            }
                            CallVMethod<void>(pMoveIf, 1, newMbr, 1);

                            if ((FieldAt<uint8_t>(this, 0x74) & 0x10u) == 0)
                            {
                                Core::Hook::CallMethod<void>(
                                    0x0089E010, pPed, "LATE", Core::StaticRef<float>(0x00DCE03C), 0, 0);
                                FieldAt<uint32_t>(this, 0x74) |= 0x10u;
                            }
                        }
                    }

                    FieldAt<uint32_t>(this, 0x54) = GameTimeMs();
                    FieldAt<uint8_t>(this, 0x5C) = 1;
                    FieldAt<uint32_t>(this, 0x58) = 1000;
                }
            }
        }
        return FieldAt<void*>(this, 0x08);
    }

    // =========================================================================
    // CTaskComplexGoToAttractor (vt = 0x00D8582C)
    // =========================================================================

    void* __thiscall CTaskComplexGoToAttractor::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A0AE70, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexGoToAttractor::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(
            0x00A0AE00, pNew,
            FieldAt<void*>(this, 0x14),
            PtrAt<CTaskVec4>(this, 0x20),
            FieldAt<float>(this, 0x30),
            FieldAt<float>(this, 0x34),
            FieldAt<int32_t>(this, 0x38),
            FieldAt<int32_t>(this, 0x3C));
    }

    int32_t __thiscall CTaskComplexGoToAttractor::GetTaskType()
    {
        return 915; // 0x393
    }

    void* __thiscall CTaskComplexGoToAttractor::CreateNextSubTask(void* pPed)
    {
        void* pAttrMgr = Core::Hook::Call<void*>(0x00CC2610);
        Core::Hook::CallMethod<void>(0x00CC36F0, pAttrMgr, pPed, FieldAt<void*>(this, 0x14));
        if (FieldAt<uint8_t>(pPed, 0x26C) & 0x40u)
        {
            if (Core::Hook::CallMethod<void*>(0x00CC20A0, FieldAt<void*>(this, 0x14)) != pPed)
            {
                FieldAt<uint32_t>(pPed, 0x26C) &= ~0x40u;
            }
        }
        return nullptr;
    }

    void* __thiscall CTaskComplexGoToAttractor::CreateFirstSubTask(void* pPed)
    {
        int32_t moveState = FieldAt<int32_t>(this, 0x3C);
        if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x14), 0) == 4)
        {
            moveState = 3;
        }

        if (FieldAt<uint8_t>(pPed, 0x26C) & 0x40u)
        {
            CTaskVec4* pPos = PtrAt<CTaskVec4>(this, 0x20);
            Core::Hook::Call<void>(0x00C8A150, pPos, 0, 0, 0, Core::StaticRef<float>(0x00D8F340), 0x0E, 0);
            CallVMethod<void>(pPed, 2, pPos, 0, 0);
            Core::Hook::CallMethod<void>(0x0089D110, pPed, FieldAt<float>(this, 0x30));
            Core::Hook::CallMethod<void>(0x0089D0F0, pPed, FieldAt<float>(this, 0x30));

            void* pStand = TaskPoolAlloc();
            if (!pStand)
            {
                return nullptr;
            }
            return Core::Hook::CallMethod<void*>(0x00A1D6B0, pStand, 0, 0, 0, Core::StaticRef<float>(0x00D5829C));
        }

        void* pSeq = TaskPoolAlloc();
        if (pSeq)
        {
            pSeq = Core::Hook::CallMethod<void*>(0x00A20E80, pSeq);
        }

        void* pCtrl = TaskPoolAlloc();
        if (pCtrl)
        {
            void* pNav = TaskPoolAlloc();
            if (pNav)
            {
                pNav = Core::Hook::CallMethod<void*>(
                    0x009F5C90, pNav, moveState, PtrAt<CTaskVec4>(this, 0x20),
                    Core::StaticRef<float>(0x00D842DC), Core::StaticRef<float>(0x00D842E0),
                    -1, 1, 0, 0, 0.0f, 1);
            }
            pCtrl = Core::Hook::CallMethod<void*>(0x00A1D830, pCtrl, pNav, nullptr, 0, 0.0f);
        }
        Core::Hook::CallMethod<void>(0x00A1E770, pSeq, pCtrl);

        void* pSlide = TaskPoolAlloc();
        if (pSlide)
        {
            pSlide = Core::Hook::CallMethod<void*>(
                0x00A0B120, pSlide, PtrAt<CTaskVec4>(this, 0x20),
                FieldAt<float>(this, 0x30), Core::StaticRef<float>(0x00DCE03C));
        }
        Core::Hook::CallMethod<void>(0x00A1E770, pSeq, pSlide);
        return pSeq;
    }

    // =========================================================================
    // CTaskComplexGoToPointAnyMeans (vt = 0x00D85884)
    // =========================================================================

    void* __thiscall CTaskComplexGoToPointAnyMeans::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A0AFB0, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexGoToPointAnyMeans::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        pNew = Core::Hook::CallMethod<void*>(
            0x00A0AF30, pNew,
            FieldAt<int32_t>(this, 0x30),
            PtrAt<CTaskVec4>(this, 0x20),
            FieldAt<void*>(this, 0x3C),
            FieldAt<float>(this, 0x34),
            FieldAt<int32_t>(this, 0x40));
        FieldAt<float>(pNew, 0x38) = FieldAt<float>(this, 0x38);
        uint32_t srcFlags = FieldAt<uint32_t>(this, 0x50);
        uint32_t dstFlags = FieldAt<uint32_t>(pNew, 0x50);
        FieldAt<uint32_t>(pNew, 0x50) = (dstFlags & ~3u) | (srcFlags & 3u);
        return pNew;
    }

    int32_t __thiscall CTaskComplexGoToPointAnyMeans::GetTaskType()
    {
        return 918; // 0x396
    }

    void* __thiscall CTaskComplexGoToPointAnyMeans::CreateNextSubTask(void* pPed)
    {
        void* pSub = FieldAt<void*>(this, 0x08);
        int32_t subType = CallVMethod<int32_t>(pSub, 3);

        switch (subType)
        {
        case 0xCB:
        case 0x2E2:
            return Core::Hook::CallMethod<void*>(0x00A16390, this, 0x3AE, pPed);

        case 0x11D:
        {
            void* pInner = FieldAt<void*>(pSub, 0x14);
            int32_t innerType = pInner ? CallVMethod<int32_t>(pInner, 3) : 0xC8;
            if (innerType == 0x387)
            {
                return Core::Hook::CallMethod<void*>(0x00A16390, this, 0x516, pPed);
            }
            if (innerType == 0x3AE)
            {
                float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                float dx = pPedPos[0] - FieldAt<float>(this, 0x20);
                float dy = pPedPos[1] - FieldAt<float>(this, 0x24);
                float absDz = Core::Hook::Call<float>(0x00424C00, pPedPos[2] - FieldAt<float>(this, 0x28));
                if (absDz < Core::StaticRef<float>(0x00DCD0EC)
                    && (dx * dx + dy * dy) < Core::StaticRef<float>(0x00D8523C))
                {
                    return Core::Hook::CallMethod<void*>(0x00A16390, this, 0x516, pPed);
                }
                return Core::Hook::CallMethod<void*>(0x00A16390, this, 0xCB, pPed);
            }
            return nullptr;
        }

        case 0x2C6:
            return Core::Hook::CallMethod<void*>(0x00A16390, this, 0x2E2, pPed);

        case 0x2DE:
            if ((FieldAt<uint8_t>(pPed, 0x26C) & 4u) != 0 && FieldAt<void*>(pPed, 0xB40) != nullptr)
            {
                return Core::Hook::CallMethod<void*>(0x00A16390, this, 0x2C6, pPed);
            }
            return Core::Hook::CallMethod<void*>(0x00A16390, this, 0x3AE, pPed);

        case 0x340:
            if (FieldAt<uint8_t>(pPed, 0x26C) & 4u)
            {
                return Core::Hook::CallMethod<void*>(0x00A16390, this, 0x2C6, pPed);
            }
            return Core::Hook::CallMethod<void*>(0x00A16390, this, 0x3AE, pPed);

        case 0x516:
        default:
            return nullptr;
        }
    }

    void* __thiscall CTaskComplexGoToPointAnyMeans::CreateFirstSubTask(void* pPed)
    {
        if (FieldAt<void*>(this, 0x3C) != nullptr)
        {
            if (FieldAt<void*>(pPed, 0xB40) != nullptr && (FieldAt<uint8_t>(pPed, 0x26C) & 4u) != 0)
            {
                return Core::Hook::CallMethod<void*>(0x00A16390, this, 0x2C6, pPed);
            }
            return Core::Hook::CallMethod<void*>(0x00A16390, this, 0x2DE, pPed);
        }

        void* pVeh = FieldAt<void*>(pPed, 0xB40);
        if (pVeh && (FieldAt<uint8_t>(pPed, 0x26C) & 4u) != 0
            && Core::Hook::CallMethod<bool>(0x009C5D60, pVeh, pPed))
        {
            return Core::Hook::CallMethod<void*>(0x00A16390, this, 0x2C6, pPed);
        }
        return Core::Hook::CallMethod<void*>(0x00A16390, this, 0x3AE, pPed);
    }

    void* __thiscall CTaskComplexGoToPointAnyMeans::ControlSubTask(void* pPed)
    {
        void* pSub = FieldAt<void*>(this, 0x08);
        if (CallVMethod<int32_t>(pSub, 3) != 0x11D)
        {
            return pSub;
        }
        void* pInner = FieldAt<void*>(pSub, 0x14);
        if (!pInner || CallVMethod<int32_t>(pInner, 3) != 0x3AE)
        {
            return pSub;
        }

        if (FieldAt<int32_t>(this, 0x40) != -1 && FieldAt<uint8_t>(this, 0x4C) == 0)
        {
            FieldAt<uint32_t>(this, 0x44) = GameTimeMs();
            FieldAt<uint32_t>(this, 0x48) = 3000;
            FieldAt<uint8_t>(this, 0x4C) = 1;
        }

        if (FieldAt<uint8_t>(this, 0x4C) != 0 && IsTaskTimerExpired(PtrAt<void>(this, 0x44)))
        {
            void* pNewSub = Core::Hook::CallMethod<void*>(0x00A16390, this, 0x340, pPed);
            FieldAt<uint32_t>(this, 0x44) = GameTimeMs();
            FieldAt<uint32_t>(this, 0x48) = 3000;
            FieldAt<uint8_t>(this, 0x4C) = 1;
            return pNewSub;
        }

        float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
        float dx = pPedPos[0] - FieldAt<float>(this, 0x20);
        float dy = pPedPos[1] - FieldAt<float>(this, 0x24);
        float dz = pPedPos[2] - FieldAt<float>(this, 0x28);
        if (dx * dx + dy * dy + dz * dz > Core::StaticRef<float>(0x00D8FA3C))
        {
            void* pVeh = Core::Hook::CallMethod<void*>(0x00A50EE0, PtrAt<void>(FieldAt<void*>(pPed, 0x224), 0xF4));
            if (pVeh && pVeh != FieldAt<void*>(this, 0x3C)
                && Core::Hook::Call<bool>(0x00AA7950, pVeh, pPed, 1))
            {
                void** ppTargetVeh = PtrAt<void*>(this, 0x3C);
                CleanUpRef(ppTargetVeh);
                *ppTargetVeh = pVeh;
                void* pNewSub = Core::Hook::CallMethod<void*>(0x00A16390, this, 0x2DE, pPed);
                RegisterRef(ppTargetVeh);
                return pNewSub;
            }
        }
        return pSub;
    }

    // =========================================================================
    // CTaskComplexTurnToFaceEntityOrCoord (vt = 0x00D858DC)
    // =========================================================================

    void* __thiscall CTaskComplexTurnToFaceEntityOrCoord::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A0B090, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexTurnToFaceEntityOrCoord::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        if (FieldAt<uint8_t>(this, 0x18) != 0)
        {
            return Core::Hook::CallMethod<void*>(
                0x00A0AFE0, pNew, FieldAt<void*>(this, 0x14),
                FieldAt<float>(this, 0x30), FieldAt<float>(this, 0x34));
        }
        return Core::Hook::CallMethod<void*>(
            0x00A0B040, pNew, PtrAt<CTaskVec4>(this, 0x20),
            FieldAt<float>(this, 0x30), FieldAt<float>(this, 0x34));
    }

    int32_t __thiscall CTaskComplexTurnToFaceEntityOrCoord::GetTaskType()
    {
        return 920; // 0x398
    }

    void* __thiscall CTaskComplexTurnToFaceEntityOrCoord::CreateFirstSubTask(void* pPed)
    {
        if (FieldAt<uint8_t>(this, 0x18) != 0 && FieldAt<void*>(this, 0x14) == nullptr)
        {
            return nullptr;
        }

        float heading = Core::Hook::CallMethod<float>(0x00A10050, this, pPed);
        void* pTurn = TaskPoolAlloc();
        if (pTurn)
        {
            pTurn = Core::Hook::CallMethod<void*>(
                0x00A0A350, pTurn, heading, FieldAt<float>(this, 0x30), FieldAt<float>(this, 0x34));
        }

        void* pCtrl = TaskPoolAlloc();
        if (!pCtrl)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00A1D830, pCtrl, pTurn, nullptr, 0, 0.0f);
    }

    void* __thiscall CTaskComplexTurnToFaceEntityOrCoord::ControlSubTask(void* pPed)
    {
        if (FieldAt<uint8_t>(this, 0x18) != 0)
        {
            float heading = FieldAt<float>(pPed, 0xAB0);
            if (FieldAt<void*>(this, 0x14) != nullptr)
            {
                heading = Core::Hook::CallMethod<float>(0x00A10050, this, pPed);
            }

            float p1 = FieldAt<float>(this, 0x30);
            float p2 = FieldAt<float>(this, 0x34);

            void* pMove = Core::Hook::CallMethod<void*>(0x00A1D940, FieldAt<void*>(this, 0x08), pPed);
            if (pMove)
            {
                if (FieldAt<float>(pMove, 0x20) != heading
                    || FieldAt<float>(pMove, 0x24) != p1
                    || FieldAt<float>(pMove, 0x28) != p2)
                {
                    FieldAt<float>(pMove, 0x20) = heading;
                    FieldAt<float>(pMove, 0x24) = p1;
                    FieldAt<float>(pMove, 0x28) = p2;
                }
            }

            void* pInner = FieldAt<void*>(FieldAt<void*>(this, 0x08), 0x14);
            if (FieldAt<float>(pInner, 0x20) != heading
                || FieldAt<float>(pInner, 0x24) != p1
                || FieldAt<float>(pInner, 0x28) != p2)
            {
                FieldAt<float>(pInner, 0x20) = heading;
                FieldAt<float>(pInner, 0x24) = p1;
                FieldAt<float>(pInner, 0x28) = p2;
            }
        }
        return FieldAt<void*>(this, 0x08);
    }

    // =========================================================================
    // CTaskSimpleMoveSlideToCoord (vt = 0x00D85A1C)
    // =========================================================================

    void* __thiscall CTaskSimpleMoveSlideToCoord::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A0B3B0, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskSimpleMoveSlideToCoord::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        pNew = Core::Hook::CallMethod<void*>(
            0x00A0B2F0, pNew,
            PtrAt<CTaskVec4>(this, 0x20),
            FieldAt<float>(this, 0x38),
            FieldAt<float>(this, 0x44),
            FieldAt<float>(this, 0x3C),
            FieldAt<int32_t>(this, 0x48));
        FieldAt<float>(pNew, 0x40) = FieldAt<float>(this, 0x40);
        return pNew;
    }

    int32_t __thiscall CTaskSimpleMoveSlideToCoord::GetTaskType()
    {
        return 961; // 0x3C1
    }

    bool __thiscall CTaskSimpleMoveSlideToCoord::MakeAbortable(void* pPed, int32_t /*priority*/, void* /*pEvent*/)
    {
        Core::Hook::CallMethod<void>(0x00A0B420, this, pPed);
        return true;
    }

    bool __thiscall CTaskSimpleMoveSlideToCoord::ProcessPhysics(void* pPed, float fTimeStep)
    {
        return Core::Hook::Call<bool>(
            0x00A106E0, PtrAt<CTaskVec4>(this, 0x20), pPed, fTimeStep,
            FieldAt<float>(this, 0x44), FieldAt<float>(this, 0x40));
    }

    bool __thiscall CTaskSimpleMoveSlideToCoord::ProcessPed(void* pPed)
    {
        FieldAt<float>(pPed, 0xE0) = 0.0f;
        FieldAt<float>(pPed, 0xE4) = 0.0f;
        FieldAt<float>(pPed, 0xE8) = 0.0f;

        if (FieldAt<uint8_t>(this, 0x4C) & 1u)
        {
            Core::Hook::CallMethod<void>(0x00A0B3D0, this, pPed);
            int32_t timeout = FieldAt<int32_t>(this, 0x48);
            if (timeout != -1)
            {
                FieldAt<int32_t>(this, 0x48) = timeout + static_cast<int32_t>(GameTimeMs());
            }

            float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
            FieldAt<float>(this, 0x30) = FieldAt<float>(this, 0x20) - pPedPos[0];
            FieldAt<float>(this, 0x34) = FieldAt<float>(this, 0x24) - pPedPos[1];

            Core::Hook::CallMethod<void>(0x008A07E0, pPed, 1);
            if (FieldAt<uint8_t>(pPed, 0x219) != 0)
            {
                void* pIntel = FieldAt<void*>(pPed, 0x224);
                if (Core::Hook::CallMethod<int32_t>(0x009E5890, PtrAt<void>(pIntel, 0x44)) != 4)
                {
                    MakeTaskAbortableWrapper(FieldAt<void*>(pIntel, 0x54), pPed, 2, nullptr);
                }
            }
            FieldAt<uint32_t>(this, 0x4C) &= ~1u;
        }

        float turnRate = FieldAt<float>(this, 0x3C);
        float targetHeading = FieldAt<float>(this, 0x38);
        if (turnRate != 0.0f)
        {
            float origHeading = FieldAt<float>(pPed, 0xAB0);
            float negDiff = -Core::Hook::Call<float>(0x005C90C0, origHeading, targetHeading);
            float sign = 0.0f;
            if (negDiff < 0.0f)
            {
                sign = Core::StaticRef<float>(0x00EBDED4);
            }
            else if (negDiff != 0.0f)
            {
                sign = Core::StaticRef<float>(0x00D50398);
            }

            float newHeading = origHeading + turnRate * sign * GameTimeStep();
            if (Core::StaticRef<int32_t>(0x010F8044) < 2)
            {
                newHeading = Core::Hook::Call<float>(0x00A4E400, newHeading);
            }

            if ((targetHeading >= origHeading && newHeading >= targetHeading)
                || (origHeading >= targetHeading && targetHeading >= newHeading))
            {
                FieldAt<float>(this, 0x3C) = 0.0f;
                newHeading = targetHeading;
            }
            else if (Core::StaticRef<int32_t>(0x010F8044) >= 2)
            {
                newHeading = Core::Hook::Call<float>(0x00A4E400, newHeading);
            }

            CallVMethod<void>(pPed, 3, newHeading);
            Core::Hook::CallMethod<void>(0x0089D0F0, pPed, newHeading);
            Core::Hook::CallMethod<void>(0x0089D110, pPed, newHeading);
        }
        else
        {
            Core::Hook::CallMethod<void>(0x0089D110, pPed, targetHeading);
        }

        float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
        float dx = FieldAt<float>(this, 0x20) - pPedPos[0];
        float dy = FieldAt<float>(this, 0x24) - pPedPos[1];

        int32_t endTime = FieldAt<int32_t>(this, 0x48);
        if (endTime != -1 && endTime < static_cast<int32_t>(GameTimeMs()))
        {
            float d = Core::Hook::Call<float>(0x00A4E400, FieldAt<float>(this, 0x38) - FieldAt<float>(pPed, 0xAB0));
            if (std::fabs(d) < Core::StaticRef<float>(0x00F34CEC))
            {
                Core::Hook::CallMethod<void>(0x00A0B420, this, pPed);
                return true;
            }
        }

        float radius = FieldAt<float>(this, 0x40);
        if (dx * dx + dy * dy < radius * radius)
        {
            float d = Core::Hook::Call<float>(0x00A4E400, FieldAt<float>(this, 0x38) - FieldAt<float>(pPed, 0xAB0));
            if (std::fabs(d) < Core::StaticRef<float>(0x00F34CEC))
            {
                Core::Hook::CallMethod<void>(0x00A0B420, this, pPed);
                return true;
            }
        }

        FieldAt<uint32_t>(pPed, 0x29C) |= 0x2000u;
        int32_t animGrp = FieldAt<int32_t>(this, 0x50);
        if (animGrp != -1 || FieldAt<int32_t>(this, 0x54) != -1)
        {
            Core::Hook::CallMethod<void>(
                0x009EFE40, FieldAt<void*>(pPed, 0x78),
                animGrp, 0x4B, 0x4020, 3, Core::StaticRef<float>(0x00DCB2A0), FieldAt<int32_t>(this, 0x54));
        }
        return false;
    }

    // =========================================================================
    // CTaskComplexMoveCrowdAroundLocation (vt = 0x00D85BCC)
    // =========================================================================

    void* __thiscall CTaskComplexMoveCrowdAroundLocation::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A0B8E0, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexMoveCrowdAroundLocation::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        pNew = Core::Hook::CallMethod<void*>(
            0x00A0B850, pNew, PtrAt<CTaskVec4>(this, 0x20),
            FieldAt<float>(this, 0x50), Core::StaticRef<float>(0x00F34D08));
        FieldAt<uint8_t>(pNew, 0x58) = FieldAt<uint8_t>(this, 0x58);
        return pNew;
    }

    int32_t __thiscall CTaskComplexMoveCrowdAroundLocation::GetTaskType()
    {
        return 951; // 0x3B7
    }

    void* __thiscall CTaskComplexMoveCrowdAroundLocation::CreateNextSubTask(void* pPed)
    {
        if (!Core::Hook::CallMethod<bool>(0x00A0B910, this, pPed))
        {
            FieldAt<uint8_t>(this, 0x59) = 0;
            return Core::Hook::CallMethod<void*>(0x00A18020, this, 0x3AE, pPed);
        }

        if (FieldAt<uint8_t>(this, 0x59) != 0)
        {
            float dx = FieldAt<float>(this, 0x40) - FieldAt<float>(this, 0x20);
            float dy = FieldAt<float>(this, 0x44) - FieldAt<float>(this, 0x24);
            float dz = FieldAt<float>(this, 0x48) - FieldAt<float>(this, 0x28);
            if (dx * dx + dy * dy + dz * dz < Core::StaticRef<float>(0x00D50398))
            {
                return Core::Hook::CallMethod<void*>(0x00A18020, this, 0x11A, pPed);
            }
        }

        FieldAt<uint8_t>(this, 0x59) = 0;
        Core::Hook::CallMethod<void>(0x00A12930, this, pPed);
        Core::Hook::CallMethod<void>(0x00A12A00, this, pPed);

        float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
        float tdx = FieldAt<float>(this, 0x30) - pPedPos[0];
        float tdy = FieldAt<float>(this, 0x34) - pPedPos[1];
        float dist2DSq = tdx * tdx + tdy * tdy;

        bool stayNear = FieldAt<uint8_t>(this, 0x5A) != 0;
        if (stayNear)
        {
            float cdx = FieldAt<float>(this, 0x20) - pPedPos[0];
            float cdy = FieldAt<float>(this, 0x24) - pPedPos[1];
            float cdz = FieldAt<float>(this, 0x28) - pPedPos[2];
            if (std::sqrt(cdx * cdx + cdy * cdy + cdz * cdz) < FieldAt<float>(this, 0x50))
            {
                return Core::Hook::CallMethod<void*>(0x00A18020, this, 0x11A, pPed);
            }
        }

        if (dist2DSq < Core::StaticRef<float>(0x00D50964))
        {
            return Core::Hook::CallMethod<void*>(0x00A18020, this, 0x11A, pPed);
        }
        if (dist2DSq < Core::StaticRef<float>(0x00D8523C) && !stayNear)
        {
            return Core::Hook::CallMethod<void*>(0x00A18020, this, 0x384, pPed);
        }
        return Core::Hook::CallMethod<void*>(0x00A18020, this, 0x3AE, pPed);
    }

    void* __thiscall CTaskComplexMoveCrowdAroundLocation::CreateFirstSubTask(void* pPed)
    {
        if (Core::Hook::CallMethod<bool>(0x00A0B910, this, pPed))
        {
            Core::Hook::CallMethod<void>(0x00A12930, this, pPed);
            Core::Hook::CallMethod<void>(0x00A12A00, this, pPed);
            if (FieldAt<uint8_t>(this, 0x5A) != 0)
            {
                float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                float dx = FieldAt<float>(this, 0x20) - pPedPos[0];
                float dy = FieldAt<float>(this, 0x24) - pPedPos[1];
                float dz = FieldAt<float>(this, 0x28) - pPedPos[2];
                if (std::sqrt(dx * dx + dy * dy + dz * dz) < FieldAt<float>(this, 0x50))
                {
                    return Core::Hook::CallMethod<void*>(0x00A18020, this, 0x11A, pPed);
                }
            }
        }
        return Core::Hook::CallMethod<void*>(0x00A18020, this, 0x3AE, pPed);
    }

    void* __thiscall CTaskComplexMoveCrowdAroundLocation::ControlSubTask(void* pPed)
    {
        if (Core::Hook::CallMethod<bool>(0x00A0B910, this, pPed))
        {
            Core::Hook::CallMethod<void>(0x0089D030, pPed, 1);
            Core::Hook::CallMethod<void>(0x0089D130, pPed, PtrAt<CTaskVec4>(this, 0x20));
            Core::Hook::CallMethod<void>(0x00A12930, this, pPed);
            Core::Hook::CallMethod<void>(0x00A12A00, this, pPed);
        }

        void* pRetSub = FieldAt<void*>(this, 0x08);
        if (CallVMethod<int32_t>(pRetSub, 3) == 0x384)
        {
            void* pIntel = FieldAt<void*>(pPed, 0x224);
            if (FieldAt<int32_t>(pIntel, 0x264) > 20)
            {
                FieldAt<int32_t>(pIntel, 0x264) = 0;
                FieldAt<uint8_t>(this, 0x59) = 1;
                FieldAt<CTaskVec4>(this, 0x40) = FieldAt<CTaskVec4>(this, 0x20);
            }

            float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
            float dx = FieldAt<float>(this, 0x30) - pPedPos[0];
            float dy = FieldAt<float>(this, 0x34) - pPedPos[1];
            float dz = FieldAt<float>(this, 0x38) - pPedPos[2];
            if (dx * dx + dy * dy + dz * dz > Core::StaticRef<float>(0x00D57060)
                || FieldAt<uint8_t>(this, 0x59) != 0)
            {
                if (AbortSubTaskInline(FieldAt<void*>(this, 0x08), pPed, 1, nullptr))
                {
                    pRetSub = CallVMethod<void*>(this, 18, pPed);
                }
            }
            else
            {
                CallVMethod<void>(PtrAt<void>(FieldAt<void*>(this, 0x08), 0x14), 9, pPed, PtrAt<CTaskVec4>(this, 0x30), 0);
            }
        }

        if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0x11A
            && FieldAt<uint8_t>(this, 0x5A) == 0)
        {
            bool shouldMove = false;
            if (FieldAt<uint8_t>(this, 0x59) != 0)
            {
                float dx = FieldAt<float>(this, 0x40) - FieldAt<float>(this, 0x20);
                float dy = FieldAt<float>(this, 0x44) - FieldAt<float>(this, 0x24);
                float dz = FieldAt<float>(this, 0x48) - FieldAt<float>(this, 0x28);
                shouldMove = (dx * dx + dy * dy + dz * dz) > Core::StaticRef<float>(0x00D50398);
            }
            else
            {
                uint32_t& guard = Core::StaticRef<uint32_t>(0x01647360);
                if ((guard & 1u) == 0)
                {
                    guard |= 1u;
                    Core::StaticRef<float>(0x0164735C) = Core::StaticRef<float>(0x00EBE6D0);
                }
                float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                float dx = FieldAt<float>(this, 0x30) - pPedPos[0];
                float dy = FieldAt<float>(this, 0x34) - pPedPos[1];
                float dz = FieldAt<float>(this, 0x38) - pPedPos[2];
                shouldMove = (dx * dx + dy * dy + dz * dz) > Core::StaticRef<float>(0x0164735C);
            }

            if (shouldMove && MakeTaskAbortableWrapper(FieldAt<void*>(this, 0x08), pPed, 0, nullptr))
            {
                return Core::Hook::CallMethod<void*>(0x00A18020, this, 0x384, pPed);
            }
        }

        return pRetSub;
    }

    // =========================================================================
    // CTaskComplexMoveWander (vt = 0x00D85D54)
    // =========================================================================

    void* __thiscall CTaskComplexMoveWander::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A18C20, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexMoveWander::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        uint32_t flags = FieldAt<uint32_t>(this, 0xB0);
        pNew = Core::Hook::CallMethod<void*>(
            0x00A0EBC0, pNew,
            FieldAt<float>(this, 0x18),
            FieldAt<float>(this, 0x28),
            flags & 1u,
            FieldAt<float>(this, 0xA0),
            (flags >> 1) & 1u,
            (flags >> 5) & 1u);
        FieldAt<float>(pNew, 0xA4) = FieldAt<float>(this, 0xA4);
        FieldAt<float>(pNew, 0xA8) = FieldAt<float>(this, 0xA8);
        return pNew;
    }

    int32_t __thiscall CTaskComplexMoveWander::GetTaskType()
    {
        return 949; // 0x3B5
    }

    bool __thiscall CTaskComplexMoveWander::MakeAbortable(void* pPed, int32_t priority, void* pEvent)
    {
        if (pEvent && CallVMethod<int32_t>(pEvent, 1) == 6)
        {
            if ((FieldAt<uint8_t>(this, 0xB0) & 0x80u) == 0)
            {
                void* pSub = FieldAt<void*>(this, 0x08);
                if (pSub && CallVMethod<int32_t>(pSub, 3) != 0x3BE)
                {
                    FieldAt<uint32_t>(this, 0xB0) |= 0x80u;
                    FieldAt<int32_t>(pEvent, 0x04) += 1;
                }
            }
            return false;
        }

        if (!AbortSubTaskInline(FieldAt<void*>(this, 0x08), pPed, priority, pEvent))
        {
            return false;
        }

        if (void* pHandle = FieldAt<void*>(this, 0x44))
        {
            Core::Hook::Call<void>(0x0093C280, pHandle);
            FieldAt<void*>(this, 0x44) = nullptr;
        }
        FieldAt<uint32_t>(this, 0xB0) |= 4u;
        return true;
    }

    void* __thiscall CTaskComplexMoveWander::CreateNextSubTask(void* pPed)
    {
        int32_t subType = CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3);

        if (subType == 0x11A || subType == 0x204)
        {
            if (FieldAt<void*>(this, 0x44) != nullptr)
            {
                Core::Hook::CallMethod<void>(0x00A15060, this, pPed);
                int32_t state = FieldAt<int32_t>(this, 0x20);
                if (state == 1)
                {
                    if (FieldAt<void*>(this, 0x64) != nullptr)
                    {
                        return Core::Hook::CallMethod<void*>(0x00A1A3B0, this, pPed, 0x389);
                    }
                    return nullptr;
                }
                if (state != 0)
                {
                    FieldAt<int32_t>(this, 0x60) += 1;
                }
                return Core::Hook::CallMethod<void*>(0x00A1A3B0, this, pPed, 0x11A);
            }
            return CallVMethod<void*>(this, 19, pPed);
        }

        if (subType == 0x124 || subType == 0x389 || subType == 0x3AE || subType == 0x3BE)
        {
            return CallVMethod<void*>(this, 19, pPed);
        }

        return nullptr;
    }

    void* __thiscall CTaskComplexMoveWander::CreateFirstSubTask(void* pPed)
    {
        if (void* pHandle = FieldAt<void*>(this, 0x44))
        {
            Core::Hook::Call<void>(0x0093C280, pHandle);
            FieldAt<void*>(this, 0x44) = nullptr;
        }

        float dist = FieldAt<float>(this, 0xA4);
        if (FieldAt<float>(this, 0x40) == Core::StaticRef<float>(0x00EBDED0))
        {
            float maxD = FieldAt<float>(this, 0xA8);
            float r = static_cast<float>(Core::GameCRT::Rand()) * Core::StaticRef<float>(0x00EBE17C);
            dist = dist + r * (maxD - dist);
        }

        float angle = Core::Hook::Call<float>(0x00A4E400, FieldAt<float>(this, 0x2C) + FieldAt<float>(this, 0x40));
        if (FieldAt<int32_t>(this, 0x24) == 2)
        {
            return Core::Hook::CallMethod<void*>(0x00A1A3B0, this, pPed, 0x3AE);
        }

        Core::Hook::CallMethod<void>(0x00A0A7E0, this, pPed, angle, dist);
        FieldAt<uint32_t>(this, 0xB0) &= ~0x40u;

        uint32_t flags = FieldAt<uint32_t>(this, 0xB0);
        if (flags & 0x20u)
        {
            FieldAt<uint32_t>(this, 0xB0) = flags & ~0x20u;
            void* pRoute = Core::Hook::CallMethod<void*>(0x0096D520, Core::StaticRef<void*>(0x01706E80));
            if (pRoute)
            {
                FieldAt<int32_t>(pRoute, 0x00) = 0;
            }
            FieldAt<void*>(this, 0x64) = pRoute;

            void* pMat = FieldAt<void*>(pPed, 0x20);
            float step = Core::StaticRef<float>(0x00DCB2A0);
            float px = FieldAt<float>(pMat, 0x30) + FieldAt<float>(pMat, 0x10) * step;
            float py = FieldAt<float>(pMat, 0x34) + FieldAt<float>(pMat, 0x14) * step;
            float pz = FieldAt<float>(pMat, 0x38) + FieldAt<float>(pMat, 0x18) * step;

            int32_t count = FieldAt<int32_t>(pRoute, 0x00);
            if (count < 8)
            {
                CTaskVec4* pSlot = PtrAt<CTaskVec4>(pRoute, static_cast<std::size_t>(count + 1) * 16u);
                pSlot->x = px;
                pSlot->y = py;
                pSlot->z = pz;
                pSlot->w = 0.0f;
                FieldAt<int32_t>(pRoute, 0x00) = count + 1;
            }
            return Core::Hook::CallMethod<void*>(0x00A1A3B0, this, pPed, 0x389);
        }

        return Core::Hook::CallMethod<void*>(0x00A1A3B0, this, pPed, 0x11A);
    }

    void* __thiscall CTaskComplexMoveWander::ControlSubTask(void* pPed)
    {
        FieldAt<uint32_t>(pPed, 0x29C) |= 0x1800u;

        if ((FieldAt<uint32_t>(this, 0x0C) >> 1) & 1u)
        {
            if (AbortSubTaskInline(this, pPed, 1, nullptr))
            {
                return CallVMethod<void*>(this, 19, pPed);
            }
        }

        uint32_t flags = FieldAt<uint32_t>(this, 0xB0);
        void* pRetSub = FieldAt<void*>(this, 0x08);

        if (flags & 4u)
        {
            FieldAt<float>(this, 0x2C) = FieldAt<float>(pPed, 0xAB0);
            FieldAt<float>(this, 0x40) = 0.0f;
            FieldAt<int32_t>(this, 0x60) = 0;
        }

        if (flags & 0x80u)
        {
            if (CallVMethod<int32_t>(pRetSub, 3) != 0x3AE)
            {
                CTaskVec4 pos{};
                bool ok = Core::Hook::CallMethod<bool>(0x00A0EDF0, this, pPed, &pos);
                FieldAt<uint32_t>(this, 0xB0) &= ~0x80u;
                if (ok)
                {
                    void* pCur = FieldAt<void*>(this, 0x08);
                    if (!pCur || MakeTaskAbortableWrapper(pCur, pPed, 1, nullptr))
                    {
                        void* pNew = TaskPoolAlloc();
                        if (!pNew)
                        {
                            return nullptr;
                        }
                        return Core::Hook::CallMethod<void*>(
                            0x009F1370, pNew, FieldAt<float>(this, 0x18), &pos, Core::StaticRef<float>(0x0163D44C));
                    }
                }
            }
        }

        int32_t curType = CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3);
        if (curType == 0x389 || curType == 0x3AE)
        {
            if (FieldAt<uint8_t>(this, 0x38) != 0)
            {
                if (FieldAt<uint8_t>(this, 0x39) != 0)
                {
                    FieldAt<uint32_t>(this, 0x30) = GameTimeMs();
                    FieldAt<uint8_t>(this, 0x39) = 0;
                }
                if (static_cast<int32_t>(FieldAt<uint32_t>(this, 0x30) + FieldAt<uint32_t>(this, 0x34))
                    <= static_cast<int32_t>(GameTimeMs()))
                {
                    double h1 = static_cast<double>(FieldAt<float>(this, 0x2C));
                    double h2 = static_cast<double>(FieldAt<float>(pPed, 0xAB0));
                    float half = Core::StaticRef<float>(0x00DCE03C);
                    float x1 = (Core::StaticRef<float>(0x00EBDED0) - static_cast<float>(std::sin(h1))) * half;
                    float y1 = static_cast<float>(std::cos(h1)) * half;
                    float x2 = (Core::StaticRef<float>(0x00EBDED0) - static_cast<float>(std::sin(h2))) * half;
                    float y2 = static_cast<float>(std::cos(h2)) * half;
                    float bx = x1 + x2;
                    float by = y1 + y2;
                    float lenSq = bx * bx + by * by;
                    float invLen = (lenSq != 0.0f) ? (Core::StaticRef<float>(0x00D50398) / std::sqrt(lenSq)) : 0.0f;

                    float avgH = Core::Hook::Call<float>(0x00A4E320, bx * invLen, by * invLen, 0.0f, 0.0f);
                    FieldAt<float>(this, 0x2C) = Core::Hook::Call<float>(0x00A4E400, avgH);
                    FieldAt<uint32_t>(this, 0x30) = GameTimeMs();
                    FieldAt<uint32_t>(this, 0x34) = 1000;
                    FieldAt<uint8_t>(this, 0x38) = 1;
                }
            }

            float distSq = 0.0f;
            bool forceSearch = false;
            if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0x3AE
                && FieldAt<void*>(this, 0x44) == nullptr
                && IsTaskTimerExpired(PtrAt<void>(this, 0x54)))
            {
                distSq = 0.0f;
            }
            else
            {
                float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                float dx = FieldAt<float>(this, 0x90) - pPedPos[0];
                float dy = FieldAt<float>(this, 0x94) - pPedPos[1];
                float dz = FieldAt<float>(this, 0x98) - pPedPos[2];
                distSq = dx * dx + dy * dy + dz * dz;
            }

            if ((FieldAt<uint8_t>(this, 0xB0) & 4u) != 0)
            {
                forceSearch = true;
            }
            else if (distSq < Core::StaticRef<float>(0x00D57060)
                     && FieldAt<void*>(this, 0x44) == nullptr
                     && (FieldAt<uint8_t>(this, 0x50) == 0 || IsTaskTimerExpired(PtrAt<void>(this, 0x48))))
            {
                forceSearch = true;
            }

            if (forceSearch)
            {
                float dist = Core::StaticRef<float>(0x00F34CFC);
                if (FieldAt<float>(this, 0x40) == Core::StaticRef<float>(0x00EBDED0))
                {
                    float maxD = Core::StaticRef<float>(0x00F34D00);
                    float r = static_cast<float>(Core::GameCRT::Rand()) * Core::StaticRef<float>(0x00EBE17C);
                    dist = dist + r * (maxD - dist);
                }
                float angle = Core::Hook::Call<float>(0x00A4E400, FieldAt<float>(this, 0x2C) + FieldAt<float>(this, 0x40));
                Core::Hook::CallMethod<void>(0x00A0A7E0, this, pPed, angle, dist);
                FieldAt<uint32_t>(this, 0x48) = GameTimeMs();
                FieldAt<uint32_t>(this, 0x4C) = 4000;
                FieldAt<uint8_t>(this, 0x50) = 1;
            }
        }

        FieldAt<uint32_t>(this, 0xB0) &= ~4u;
        void* pSubNow = FieldAt<void*>(this, 0x08);
        if (!pSubNow)
        {
            return pRetSub;
        }

        if (CallVMethod<int32_t>(pSubNow, 3) == 0x11A && FieldAt<int32_t>(this, 0x60) != 0)
        {
            return pRetSub;
        }

        Core::Hook::CallMethod<void>(0x00A15060, this, pPed);
        if (FieldAt<int32_t>(this, 0x20) == 1)
        {
            FieldAt<int32_t>(this, 0x60) = 0;
            if (MakeTaskAbortableWrapper(FieldAt<void*>(this, 0x08), pPed, 1, nullptr))
            {
                return Core::Hook::CallMethod<void*>(0x00A1A3B0, this, pPed, 0x389);
            }
        }
        else if (FieldAt<int32_t>(this, 0x24) == 2)
        {
            if (MakeTaskAbortableWrapper(FieldAt<void*>(this, 0x08), pPed, 1, nullptr))
            {
                return CallVMethod<void*>(this, 19, pPed);
            }
        }

        if (FieldAt<int32_t>(FieldAt<void*>(pPed, 0x224), 0x264) > Core::StaticRef<int32_t>(0x00D81C68))
        {
            if (MakeTaskAbortableWrapper(FieldAt<void*>(this, 0x08), pPed, 1, nullptr))
            {
                alignas(16) uint8_t eventBuf[0x20] = {};
                int32_t myType = CallVMethod<int32_t>(this, 3);
                Core::Hook::CallMethod<void>(0x0091A1A0, eventBuf, myType);
                Core::Hook::CallMethod<void>(0x00AA80D0, PtrAt<void>(FieldAt<void*>(pPed, 0x224), 0x84), eventBuf, 0, 1);
                void* pOut = FieldAt<void*>(this, 0x08);
                Core::Hook::CallMethod<void>(0x0091A1E0, eventBuf);
                return pOut;
            }
        }

        return pRetSub;
    }

    // =========================================================================
    // CTaskComplexMoveBeInFormation (vt = 0x00D85E04)
    // =========================================================================

    void* __thiscall CTaskComplexMoveBeInFormation::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A11C80, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexMoveBeInFormation::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        if (FieldAt<uint8_t>(this, 0xB4) & 1u)
        {
            return Core::Hook::CallMethod<void*>(0x00A17400, pNew, FieldAt<void*>(this, 0x20));
        }
        return Core::Hook::CallMethod<void*>(0x00A17470, pNew, FieldAt<void*>(this, 0x24));
    }

    int32_t __thiscall CTaskComplexMoveBeInFormation::GetTaskType()
    {
        return 950; // 0x3B6
    }

    void* __thiscall CTaskComplexMoveBeInFormation::CreateNextSubTask(void* pPed)
    {
        int32_t subType = CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3);

        if (subType == 0x384 || subType == 0x3AE)
        {
            return Core::Hook::CallMethod<void*>(0x00A174F0, this, 0x386, pPed);
        }
        if (subType == 0x38B)
        {
            return Core::Hook::CallMethod<void*>(0x00A174F0, this, 0x11A, pPed);
        }
        if (subType != 0x11A && subType != 0x386 && subType != 0x3B7)
        {
            return nullptr;
        }

        if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0x11A
            && (FieldAt<uint8_t>(pPed, 0x1E2) & 0x0Fu) >= 2u)
        {
            return Core::Hook::CallMethod<void*>(0x00A174F0, this, 0x11A, pPed);
        }

        bool onBoat = false;
        if (void* pGround = FieldAt<void*>(pPed, 0xAC0))
        {
            if ((FieldAt<uint32_t>(pGround, 0x28) & 0x3C0u) == 0x80u
                && FieldAt<int32_t>(pGround, 0x1354) == 2)
            {
                onBoat = true;
            }
        }

        if (Core::Hook::CallMethod<bool>(0x00A11CE0, this, pPed) && !onBoat)
        {
            void* pLeader = Core::Hook::CallMethod<void*>(0x00A0B770, this);
            float leaderVal = Core::Hook::CallMethod<float>(0x0089CF80, pLeader);
            if (leaderVal == 0.0f)
            {
                return Core::Hook::CallMethod<void*>(0x00A174F0, this, 0x3B7, pPed);
            }
            return Core::Hook::CallMethod<void*>(0x00A174F0, this, 0x3AE, pPed);
        }

        float diff = Core::Hook::Call<float>(0x005C90C0, FieldAt<float>(pPed, 0xAB4), FieldAt<float>(this, 0x60));
        float wrapped = Core::Hook::Call<float>(0x00A4E400, diff);
        if (std::fabs(wrapped) > Core::StaticRef<float>(0x00D85F50))
        {
            return Core::Hook::CallMethod<void*>(0x00A174F0, this, 0x386, pPed);
        }
        return Core::Hook::CallMethod<void*>(0x00A174F0, this, 0x11A, pPed);
    }

    void* __thiscall CTaskComplexMoveBeInFormation::CreateFirstSubTask(void* pPed)
    {
        if (!Core::Hook::CallMethod<bool>(0x00A12510, this, pPed))
        {
            return nullptr;
        }
        if ((FieldAt<uint8_t>(pPed, 0x1E2) & 0x0Fu) >= 2u)
        {
            return Core::Hook::CallMethod<void*>(0x00A174F0, this, 0x11A, pPed);
        }
        return Core::Hook::CallMethod<void*>(0x00A174F0, this, 0x3AE, pPed);
    }

    void* __thiscall CTaskComplexMoveBeInFormation::ControlSubTask(void* pPed)
    {
        if ((FieldAt<uint8_t>(pPed, 0x1E2) & 0x0Fu) >= 2u)
        {
            return FieldAt<void*>(this, 0x08);
        }

        FieldAt<uint32_t>(this, 0xB4) &= ~4u;
        if (FieldAt<uint8_t>(this, 0xB4) & 1u)
        {
            void* pGroup = FieldAt<void*>(this, 0x20);
            void* pMembers = pGroup ? PtrAt<void>(pGroup, 0x08) : nullptr;
            if (!pMembers || !Core::Hook::CallMethod<bool>(0x00A66C70, pMembers, pPed))
            {
                if (AbortSubTaskInline(this, pPed, 1, nullptr))
                {
                    return nullptr;
                }
                return FieldAt<void*>(this, 0x08);
            }
        }

        void* pSub = FieldAt<void*>(this, 0x08);
        if (pSub && CallVMethod<int32_t>(pSub, 3) == 0x3B7)
        {
            if (void* pLeader = Core::Hook::CallMethod<void*>(0x00A0B770, this))
            {
                FieldAt<CTaskVec4>(pSub, 0x20) = FieldAt<CTaskVec4>(FieldAt<void*>(pLeader, 0x20), 0x30);
            }
        }

        int32_t leaderState = 1;
        bool stateChangedTo1 = false;
        if (void* pLeader = Core::Hook::CallMethod<void*>(0x00A0B770, this))
        {
            leaderState = static_cast<int32_t>(FieldAt<uint32_t>(FieldAt<void*>(pLeader, 0x224), 0x2E8) & 7u);
        }
        if (leaderState == 1 && FieldAt<int32_t>(this, 0x78) > 1)
        {
            stateChangedTo1 = true;
        }

        FieldAt<uint32_t>(this, 0xB4) = (FieldAt<uint32_t>(this, 0xB4) & ~4u) | (stateChangedTo1 ? 4u : 0u);
        FieldAt<int32_t>(this, 0x78) = leaderState;

        if (!Core::Hook::CallMethod<bool>(0x00A12510, this, pPed))
        {
            if (AbortSubTaskInline(this, pPed, 1, nullptr))
            {
                return nullptr;
            }
        }

        CTaskVec4 formPos{};
        Core::Hook::CallMethod<void>(0x00A11E70, this, &formPos);

        void* pNext = Core::Hook::CallMethod<void*>(0x00A17DA0, this, pPed, &formPos);
        if (pNext && pNext != FieldAt<void*>(this, 0x08))
        {
            return pNext;
        }

        pNext = Core::Hook::CallMethod<void*>(0x00A17A40, this, pPed, &formPos);
        if (pNext && pNext != FieldAt<void*>(this, 0x08))
        {
            return pNext;
        }

        Core::Hook::CallMethod<void>(0x00A12150, this, pPed, &formPos);
        return FieldAt<void*>(this, 0x08);
    }

    // =========================================================================
    // CTaskComplexMoveFollowPointRoute (vt = 0x00D85E9C)
    // =========================================================================

    void* __thiscall CTaskComplexMoveFollowPointRoute::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A18B50, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexMoveFollowPointRoute::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        uint32_t flags = FieldAt<uint32_t>(this, 0x3C);
        return Core::Hook::CallMethod<void*>(
            0x00A1A230, pNew,
            FieldAt<float>(this, 0x18),
            FieldAt<void*>(this, 0x34),
            FieldAt<int32_t>(this, 0x20),
            FieldAt<float>(this, 0x2C),
            FieldAt<float>(this, 0x30),
            flags & 1u,
            (flags >> 3) & 1u,
            (flags >> 2) & 1u,
            FieldAt<int32_t>(this, 0x38),
            FieldAt<float>(this, 0x28));
    }

    int32_t __thiscall CTaskComplexMoveFollowPointRoute::GetTaskType()
    {
        return 905; // 0x389
    }

    bool __thiscall CTaskComplexMoveFollowPointRoute::MakeAbortable(void* pPed, int32_t priority, void* pEvent)
    {
        if (pEvent && (FieldAt<int32_t>(this, 0x38) + 1) < FieldAt<int32_t>(FieldAt<void*>(this, 0x34), 0x00))
        {
            int32_t evType = CallVMethod<int32_t>(pEvent, 1);
            void* pBlocker = nullptr;
            if (evType == 1)
            {
                pBlocker = FieldAt<void*>(pEvent, 0x14);
            }
            else if (evType == 0x38)
            {
                pBlocker = FieldAt<void*>(pEvent, 0x18);
            }

            if (CallVMethod<bool>(FieldAt<void*>(this, 0x08), 10))
            {
                void* pMoveIf = CallVMethod<void*>(FieldAt<void*>(this, 0x08), 12);
                if (pMoveIf && pBlocker)
                {
                    CTaskVec4 velBuf{};
                    CTaskVec4* pVel = CallVMethod<CTaskVec4*>(pBlocker, 59, &velBuf);
                    float speedSq = pVel->x * pVel->x + pVel->y * pVel->y + pVel->z * pVel->z;
                    if (speedSq < Core::StaticRef<float>(0x00EBE038))
                    {
                        float radius = CallVMethod<float>(pMoveIf, 8);
                        CTaskVec4 targetBuf{};
                        CTaskVec4* pTarget = CallVMethod<CTaskVec4*>(pMoveIf, 7, &targetBuf);
                        if (Core::Hook::Call<bool>(0x008EEC50, pBlocker, pTarget, radius))
                        {
                            MakeTaskAbortableWrapper(FieldAt<void*>(this, 0x08), pPed, 0, pEvent);
                        }
                    }
                }
            }
        }

        if (priority == 0)
        {
            FieldAt<int32_t>(FieldAt<void*>(this, 0x34), 0x00) = 0;
        }

        return AbortSubTaskInline(FieldAt<void*>(this, 0x08), pPed, priority, pEvent);
    }

    void* __thiscall CTaskComplexMoveFollowPointRoute::CreateNextSubTask(void* pPed)
    {
        void* pSub = FieldAt<void*>(this, 0x08);
        if (CallVMethod<int32_t>(pSub, 3) == 0x516)
        {
            return nullptr;
        }
        if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0x11C
            || CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0x11A)
        {
            return Core::Hook::CallMethod<void*>(0x00A149C0, this, 0x516, pPed);
        }

        if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0x384
            && (FieldAt<int32_t>(this, 0x38) + 1) == FieldAt<int32_t>(FieldAt<void*>(this, 0x34), 0x00)
            && (FieldAt<uint8_t>(this, 0x3C) & 4u) == 0)
        {
            return Core::Hook::CallMethod<void*>(0x00A149C0, this, 0x516, pPed);
        }

        FieldAt<int32_t>(this, 0x38) += 1;
        int32_t nextType = Core::Hook::CallMethod<int32_t>(0x00A0E8B0, this);
        return Core::Hook::CallMethod<void*>(0x00A149C0, this, nextType, pPed);
    }

    void* __thiscall CTaskComplexMoveFollowPointRoute::CreateFirstSubTask(void* pPed)
    {
        void* pRoute = FieldAt<void*>(this, 0x34);
        FieldAt<uint32_t>(this, 0x3C) &= ~2u;

        int32_t count = FieldAt<int32_t>(pRoute, 0x00);
        if (count == FieldAt<int32_t>(this, 0x38))
        {
            return Core::Hook::CallMethod<void*>(0x00A149C0, this, 0x11C, pPed);
        }

        if (FieldAt<uint8_t>(pPed, 0x26C) & 4u)
        {
            return nullptr;
        }

        if (FieldAt<int32_t>(this, 0x20) != 0)
        {
            float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
            int32_t bestIdx = -1;
            float bestDist = Core::StaticRef<float>(0x00EBDECC);

            for (int32_t i = 0; i < count; ++i)
            {
                int32_t nextIdx = (i + 1) % count;
                int32_t curIdx = i % count;
                CTaskVec4* pA = PtrAt<CTaskVec4>(pRoute, static_cast<std::size_t>(curIdx + 1) * 16u);
                CTaskVec4* pB = PtrAt<CTaskVec4>(pRoute, static_cast<std::size_t>(nextIdx + 1) * 16u);

                float sx = pB->x - pA->x;
                float sy = pB->y - pA->y;
                float sz = pB->z - pA->z;
                float segLenSq = sx * sx + sy * sy + sz * sz;
                float segLen = std::sqrt(segLenSq);
                float invLen = (segLenSq != 0.0f) ? (Core::StaticRef<float>(0x00D50398) / segLen) : 0.0f;

                float nx = sx * invLen;
                float ny = sy * invLen;
                float nz = sz * invLen;

                float proj = (pPedPos[0] - pA->x) * nx + (pPedPos[1] - pA->y) * ny + (pPedPos[2] - pA->z) * nz;
                if (proj > 0.0f && proj < segLen)
                {
                    float px = pA->x + nx * proj;
                    float py = pA->y + ny * proj;
                    float pz = pA->z + nz * proj;
                    float dx = pPedPos[0] - px;
                    float dy = pPedPos[1] - py;
                    float dz = pPedPos[2] - pz;
                    float dSq = dx * dx + dy * dy + dz * dz;
                    if (dSq < bestDist * bestDist)
                    {
                        bestIdx = nextIdx;
                        bestDist = dSq;
                    }
                }
            }

            if (bestIdx == -1)
            {
                bestDist = Core::StaticRef<float>(0x00EBDECC);
                for (int32_t i = 0; i < count; ++i)
                {
                    CTaskVec4* pPt = PtrAt<CTaskVec4>(pRoute, static_cast<std::size_t>(i + 1) * 16u);
                    float dx = pPedPos[0] - pPt->x;
                    float dy = pPedPos[1] - pPt->y;
                    float dz = pPedPos[2] - pPt->z;
                    float dSq = dx * dx + dy * dy + dz * dz;
                    if (dSq < bestDist * bestDist)
                    {
                        bestIdx = i;
                        bestDist = dSq;
                    }
                }
            }

            FieldAt<int32_t>(this, 0x38) = bestIdx;
        }

        int32_t nextType = Core::Hook::CallMethod<int32_t>(0x00A0E8B0, this);
        return Core::Hook::CallMethod<void*>(0x00A149C0, this, nextType, pPed);
    }

    void* __thiscall CTaskComplexMoveFollowPointRoute::ControlSubTask(void* pPed)
    {
        if (FieldAt<int32_t>(FieldAt<void*>(pPed, 0x224), 0x264) > Core::StaticRef<int32_t>(0x00D81C68)
            || FieldAt<int32_t>(FieldAt<void*>(this, 0x34), 0x00) <= 0)
        {
            if (AbortSubTaskInline(FieldAt<void*>(this, 0x08), pPed, 1, nullptr))
            {
                return nullptr;
            }
            return FieldAt<void*>(this, 0x08);
        }

        if ((FieldAt<uint8_t>(this, 0x3C) & 2u) != 0
            && MakeTaskAbortableWrapper(FieldAt<void*>(this, 0x08), pPed, 1, nullptr))
        {
            return CallVMethod<void*>(this, 19, pPed);
        }
        return FieldAt<void*>(this, 0x08);
    }

    void __thiscall CTaskComplexMoveFollowPointRoute::GetRoutePoint(TaskVec3* outPoint, int32_t index)
    {
        CTaskVec4* pPt = PtrAt<CTaskVec4>(FieldAt<void*>(this, 0x34), static_cast<std::size_t>(index + 1) * 16u);
        outPoint->x = pPt->x;
        outPoint->y = pPt->y;
        outPoint->z = pPt->z;
    }

    // =========================================================================
    // CTaskComplexFollowPatrolRoute (vt = 0x00D85EFC)
    // =========================================================================

    void* __thiscall CTaskComplexFollowPatrolRoute::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A1A6F0, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexFollowPatrolRoute::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(
            0x00A19680, pNew,
            static_cast<int32_t>(FieldAt<int16_t>(this, 0x18)),
            FieldAt<void*>(this, 0x24),
            static_cast<int32_t>(FieldAt<int16_t>(this, 0x14)),
            FieldAt<float>(this, 0x1C),
            FieldAt<float>(this, 0x20));
    }

    int32_t __thiscall CTaskComplexFollowPatrolRoute::GetTaskType()
    {
        return 931; // 0x3A3
    }

    bool __thiscall CTaskComplexFollowPatrolRoute::MakeAbortable(void* pPed, int32_t priority, void* pEvent)
    {
        if (priority == 0)
        {
            FieldAt<int32_t>(FieldAt<void*>(this, 0x24), 0x00) = 0;
        }

        FieldAt<CTaskVec4>(this, 0x30) = FieldAt<CTaskVec4>(FieldAt<void*>(pPed, 0x20), 0x30);

        bool ok = AbortSubTaskInline(FieldAt<void*>(this, 0x08), pPed, priority, pEvent);
        uint32_t flags = FieldAt<uint32_t>(this, 0x28);
        flags = (flags & ~2u) | (ok ? 2u : 0u);
        FieldAt<uint32_t>(this, 0x28) = flags;
        return (flags & 2u) != 0;
    }

    void* __thiscall CTaskComplexFollowPatrolRoute::CreateNextSubTask(void* /*pPed*/)
    {
        void* pSub = FieldAt<void*>(this, 0x08);
        if (CallVMethod<int32_t>(pSub, 3) == 0x11D)
        {
            void* pInner = FieldAt<void*>(pSub, 0x14);
            if (pInner && CallVMethod<int32_t>(pInner, 3) == 0x3AE)
            {
                int32_t nextType = Core::Hook::CallMethod<int32_t>(0x00A101D0, this);
                return Core::Hook::CallMethod<void*>(0x00A16800, this, nextType);
            }
        }

        if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0x11D)
        {
            void* pInner = FieldAt<void*>(FieldAt<void*>(this, 0x08), 0x14);
            if (pInner && CallVMethod<int32_t>(pInner, 3) == 0x11C)
            {
                return Core::Hook::CallMethod<void*>(0x00A16800, this, 0x516);
            }
        }

        if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) != 0x191)
        {
            int32_t idx = static_cast<int32_t>(FieldAt<int16_t>(this, 0x1A));
            void* pRoute = FieldAt<void*>(this, 0x24);
            const uint8_t* pName = PtrAt<uint8_t>(pRoute, static_cast<std::size_t>(idx) * 0x38u + 4u);
            if (*pName != Core::StaticRef<uint8_t>(0x00E9E83B))
            {
                return Core::Hook::CallMethod<void*>(0x00A16800, this, 0x191);
            }
        }

        FieldAt<int16_t>(this, 0x1A) += 1;
        int32_t nextType = Core::Hook::CallMethod<int32_t>(0x00A101D0, this);
        return Core::Hook::CallMethod<void*>(0x00A16800, this, nextType);
    }

    void* __thiscall CTaskComplexFollowPatrolRoute::CreateFirstSubTask(void* pPed)
    {
        FieldAt<uint32_t>(this, 0x28) &= ~1u;
        uint32_t flags = FieldAt<uint32_t>(this, 0x28);
        void* pRoute = FieldAt<void*>(this, 0x24);

        int32_t rawCount = FieldAt<int32_t>(pRoute, 0x00);
        if (rawCount == 0)
        {
            return Core::Hook::CallMethod<void*>(0x00A16800, this, 0xC8);
        }

        float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
        int16_t count = static_cast<int16_t>(rawCount & 0xFFFF);
        int16_t bestIdx = -1;
        float bestDist = Core::StaticRef<float>(0x00EBDECC);

        for (int32_t i = 0; i < count; ++i)
        {
            int16_t nextIdx = static_cast<int16_t>((i + 1) % count);
            int16_t curIdx = static_cast<int16_t>(i % count);
            CTaskVec4* pA = PtrAt<CTaskVec4>(pRoute, static_cast<std::size_t>(curIdx + 0x1D) * 16u);
            CTaskVec4* pB = PtrAt<CTaskVec4>(pRoute, static_cast<std::size_t>(nextIdx + 0x1D) * 16u);

            float sx = pB->x - pA->x;
            float sy = pB->y - pA->y;
            float sz = pB->z - pA->z;
            float segLenSq = sx * sx + sy * sy + sz * sz;
            float segLen = std::sqrt(segLenSq);
            float invLen = (segLenSq != 0.0f) ? (Core::StaticRef<float>(0x00D50398) / segLen) : 0.0f;

            float nx = sx * invLen;
            float ny = sy * invLen;
            float nz = sz * invLen;
            float proj = (pPedPos[0] - pA->x) * nx + (pPedPos[1] - pA->y) * ny + (pPedPos[2] - pA->z) * nz;
            if (proj > 0.0f && proj < segLen)
            {
                float dx = pPedPos[0] - (pA->x + nx * proj);
                float dy = pPedPos[1] - (pA->y + ny * proj);
                float dz = pPedPos[2] - (pA->z + nz * proj);
                float dSq = dx * dx + dy * dy + dz * dz;
                if (dSq < bestDist * bestDist)
                {
                    bestIdx = nextIdx;
                    bestDist = dSq;
                }
            }
        }

        if (bestIdx == -1)
        {
            bestDist = Core::StaticRef<float>(0x00EBDECC);
            for (int16_t i = 0; i < count; ++i)
            {
                CTaskVec4* pPt = PtrAt<CTaskVec4>(pRoute, 0x1D0u + static_cast<std::size_t>(i) * 16u);
                float dx = pPedPos[0] - pPt->x;
                float dy = pPedPos[1] - pPt->y;
                float dz = pPedPos[2] - pPt->z;
                float dSq = dx * dx + dy * dy + dz * dz;
                if (dSq < bestDist * bestDist)
                {
                    bestIdx = i;
                    bestDist = dSq;
                }
            }
        }

        FieldAt<int16_t>(this, 0x1A) = bestIdx;
        FieldAt<uint32_t>(this, 0x28) = flags & ~2u;

        if (flags & 2u)
        {
            return Core::Hook::CallMethod<void*>(0x00A16800, this, 0x3AE);
        }
        int32_t nextType = Core::Hook::CallMethod<int32_t>(0x00A101D0, this);
        return Core::Hook::CallMethod<void*>(0x00A16800, this, nextType);
    }

    void* __thiscall CTaskComplexFollowPatrolRoute::ControlSubTask(void* pPed)
    {
        if ((FieldAt<uint8_t>(this, 0x28) & 3u) == 0)
        {
            return FieldAt<void*>(this, 0x08);
        }
        FieldAt<uint16_t>(this, 0x1A) = 0;
        return CallVMethod<void*>(this, 19, pPed);
    }

    // =========================================================================
    // CTaskComplexMoveSequence (vt = 0x00D86E94)
    // =========================================================================

    void* __thiscall CTaskComplexMoveSequence::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A20F80, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexMoveSequence::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        pNew = Core::Hook::CallMethod<void*>(0x00A20F10, pNew);
        Core::Hook::CallMethod<void>(0x00A1E630, PtrAt<void>(pNew, 0x20), PtrAt<void>(this, 0x20));
        FieldAt<int32_t>(pNew, 0x68) = FieldAt<int32_t>(this, 0x68);
        FieldAt<int32_t>(pNew, 0x64) = FieldAt<int32_t>(this, 0x64);
        return pNew;
    }

    int32_t __thiscall CTaskComplexMoveSequence::GetTaskType()
    {
        return 286; // 0x11E
    }

    void* __thiscall CTaskComplexMoveSequence::CreateNextSubTask(void* pPed)
    {
        return Core::Hook::CallMethod<void*>(
            0x00A1E7C0, this, pPed, PtrAt<void>(this, 0x64), PtrAt<void>(this, 0x6C));
    }

    void* __thiscall CTaskComplexMoveSequence::CreateFirstSubTask(void* pPed)
    {
        return Core::Hook::CallMethod<void*>(
            0x00A1E840, this, pPed, PtrAt<void>(this, 0x64), PtrAt<void>(this, 0x6C));
    }

    // =========================================================================
    // CTaskComplexFollowLeaderInFormation (vt = 0x00D8C9BC)
    // =========================================================================

    void* __thiscall CTaskComplexFollowLeaderInFormation::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A63A30, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexFollowLeaderInFormation::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(
            0x00A63990, pNew,
            FieldAt<void*>(this, 0x14),
            FieldAt<void*>(this, 0x18),
            FieldAt<float>(this, 0x1C));
    }

    int32_t __thiscall CTaskComplexFollowLeaderInFormation::GetTaskType()
    {
        return 913; // 0x391
    }

    void* __thiscall CTaskComplexFollowLeaderInFormation::CreateNextSubTask(void* pPed)
    {
        int32_t leaderRagdoll = FieldAt<int32_t>(FieldAt<void*>(this, 0x18), 0xB90);
        void* pSub = FieldAt<void*>(this, 0x08);
        int32_t subType = CallVMethod<int32_t>(pSub, 3);

        switch (subType)
        {
        case 0xCA:
            return Core::Hook::CallMethod<void*>(0x00A64A50, this, 0xCA, pPed);
        case 0xCB:
        case 0x2D4:
        case 0x2E2:
            return Core::Hook::CallMethod<void*>(0x00A64A50, this, 0x38B, pPed);
        case 0x2DE:
            return CallVMethod<void*>(this, 19, pPed);
        case 0x11D:
        {
            void* pInner = FieldAt<void*>(pSub, 0x14);
            int32_t innerType = pInner ? CallVMethod<int32_t>(pInner, 3) : 0xC8;
            if (innerType == 0x38B)
            {
                if (leaderRagdoll == 1 || leaderRagdoll == 0)
                {
                    return Core::Hook::CallMethod<void*>(0x00A64A50, this, 0xCB, pPed);
                }
                return Core::Hook::CallMethod<void*>(0x00A64A50, this, 0x38B, pPed);
            }
            if (innerType == 0x3B6)
            {
                return Core::Hook::CallMethod<void*>(0x00A64A50, this, 0x38B, pPed);
            }
            return nullptr;
        }
        default:
            return nullptr;
        }
    }

    void* __thiscall CTaskComplexFollowLeaderInFormation::ControlSubTask(void* pPed)
    {
        void* pRetSub = FieldAt<void*>(this, 0x08);
        if (FieldAt<void*>(this, 0x18) == nullptr)
        {
            Core::Hook::CallMethod<void>(0x00A63FF0, this, pPed);
            pRetSub = Core::Hook::CallMethod<void*>(0x00A64A50, this, 0x516, pPed);
        }
        else if (CallVMethod<int32_t>(pRetSub, 3) != 0x2D4)
        {
            void* pLeader = FieldAt<void*>(this, 0x18);
            if ((FieldAt<uint8_t>(pLeader, 0x26C) & 4u) != 0 && FieldAt<void*>(pLeader, 0xB40) != nullptr)
            {
                float* pLPos = PtrAt<float>(FieldAt<void*>(pLeader, 0x20), 0x30);
                float* pPPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                float dx = pLPos[0] - pPPos[0];
                float dy = pLPos[1] - pPPos[1];
                float dz = pLPos[2] - pPPos[2];

                void* pMove = Core::Hook::CallMethod<void*>(0x009E5720, PtrAt<void>(FieldAt<void*>(pPed, 0x224), 0x44), 1);
                if (pMove && CallVMethod<int32_t>(pMove, 3) == 0x3B6
                    && (dx * dx + dy * dy + dz * dz) < Core::StaticRef<float>(0x00D5A154)
                    && Core::Hook::CallMethod<void*>(0x0089DD80, pPed) == nullptr)
                {
                    void* pLeaderVeh = FieldAt<void*>(FieldAt<void*>(this, 0x18), 0xB40);
                    float r1 = CallVMethod<float>(pLeaderVeh, 22);
                    float r2 = CallVMethod<float>(pLeaderVeh, 22);
                    float radSq = r1 * r2;

                    void* pLNow = FieldAt<void*>(this, 0x18);
                    float* pPosP = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                    float* pPosL = PtrAt<float>(FieldAt<void*>(pLNow, 0x20), 0x30);
                    float ddx = pPosP[0] - pPosL[0];
                    float ddy = pPosP[1] - pPosL[1];
                    float ddz = pPosP[2] - pPosL[2];
                    float distSq = ddx * ddx + ddy * ddy + ddz * ddz;

                    if (distSq < radSq)
                    {
                        int32_t passengers = Core::Hook::CallMethod<int32_t>(0x009C6CF0, FieldAt<void*>(pLNow, 0xB40));
                        void* pVeh = FieldAt<void*>(FieldAt<void*>(this, 0x18), 0xB40);
                        if (passengers < static_cast<int32_t>(FieldAt<uint8_t>(pVeh, 0x10C0))
                            && MakeTaskAbortableWrapper(FieldAt<void*>(this, 0x08), pPed, 0, nullptr))
                        {
                            Core::Hook::CallMethod<void>(0x00A63FF0, this, pPed);
                            pRetSub = Core::Hook::CallMethod<void*>(0x00A64A50, this, 0x2DE, pPed);
                        }
                    }
                    else
                    {
                        float maxDist = FieldAt<float>(this, 0x1C);
                        if (distSq < maxDist * maxDist
                            && MakeTaskAbortableWrapper(FieldAt<void*>(this, 0x08), pPed, 0, nullptr))
                        {
                            void* pGroup = Core::Hook::CallMethod<void*>(0x0089DD80, pPed);
                            if (!pGroup)
                            {
                                return nullptr;
                            }
                            void* pForm = TaskPoolAlloc();
                            if (pForm)
                            {
                                pForm = Core::Hook::CallMethod<void*>(0x00A17400, pForm, pGroup);
                            }
                            void* pCtrl = TaskPoolAlloc();
                            if (!pCtrl)
                            {
                                return nullptr;
                            }
                            void* pSec = TaskPoolAlloc();
                            if (pSec)
                            {
                                pSec = Core::Hook::CallMethod<void*>(0x00448570, pSec, 0, 0);
                            }
                            return Core::Hook::CallMethod<void*>(0x00A1D830, pCtrl, pForm, pSec, 0, 0.0f);
                        }
                    }
                }
            }
            else if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0x2DE
                     && MakeTaskAbortableWrapper(FieldAt<void*>(this, 0x08), pPed, 0, nullptr))
            {
                pRetSub = CallVMethod<void*>(this, 19, pPed);
            }
        }

        void* pCurSub = FieldAt<void*>(this, 0x08);
        if (CallVMethod<int32_t>(pCurSub, 3) == 0x11D && FieldAt<void*>(this, 0x18) != nullptr)
        {
            void* pLeaderIntel = FieldAt<void*>(FieldAt<void*>(this, 0x18), 0x224);
            void* pLeaderTaskMgr = PtrAt<void>(pLeaderIntel, 0x2E0);
            if (Core::Hook::CallMethod<bool>(0x00426910, pLeaderTaskMgr, 0x76C, 0))
            {
                void* pTargetEnt = nullptr;
                if (!Core::Hook::CallMethod<bool>(0x00426910, pLeaderTaskMgr, 0x779, 0))
                {
                    pTargetEnt = Core::Hook::CallMethod<void*>(0x009A4850, pLeaderTaskMgr, 0x76C, 5);
                }

                void* pSubInner = FieldAt<void*>(pCurSub, 0x08);
                bool alreadySame = (pSubInner
                    && CallVMethod<int32_t>(pSubInner, 3) == 0x41A
                    && FieldAt<void*>(pSubInner, 0x18) == pTargetEnt);
                if (!alreadySame)
                {
                    void* pAimTask = TaskPoolAlloc();
                    if (pTargetEnt)
                    {
                        if (pAimTask)
                        {
                            pAimTask = Core::Hook::CallMethod<void*>(
                                0x00A770B0, pAimTask, 0x0F, pTargetEnt,
                                PtrAt<CTaskVec4>(FieldAt<void*>(pTargetEnt, 0x20), 0x30), 0.0f, -1);
                        }
                    }
                    else if (pAimTask)
                    {
                        pAimTask = Core::Hook::CallMethod<void*>(
                            0x00A770B0, pAimTask, 0x0C, nullptr,
                            PtrAt<CTaskVec4>(FieldAt<void*>(pPed, 0x20), 0x30), 0.0f, -1);
                    }
                    Core::Hook::CallMethod<void>(0x00A1DA90, pCurSub, pAimTask);
                }
            }
            else if (Core::Hook::CallMethod<bool>(0x00426910, pLeaderTaskMgr, 0x41A, 0))
            {
                void* pSec = FieldAt<void*>(pCurSub, 0x18);
                bool alreadyAimNull = (pSec
                    && CallVMethod<int32_t>(pSec, 3) == 0x41A
                    && FieldAt<void*>(FieldAt<void*>(pCurSub, 0x08), 0x18) == nullptr);
                if (!alreadyAimNull)
                {
                    void* pAimTask = TaskPoolAlloc();
                    if (pAimTask)
                    {
                        pAimTask = Core::Hook::CallMethod<void*>(
                            0x00A770B0, pAimTask, 0x0C, nullptr,
                            PtrAt<CTaskVec4>(FieldAt<void*>(pPed, 0x20), 0x30), 0.0f, -1);
                    }
                    Core::Hook::CallMethod<void>(0x00A1DA90, pCurSub, pAimTask);
                }
            }
        }

        Core::Hook::CallMethod<void>(0x00A64050, this, pPed);
        return pRetSub;
    }

    // =========================================================================
    // CTaskComplexFollowLeaderAnyMeans (vt = 0x00D8CA14)
    // =========================================================================

    void* __thiscall CTaskComplexFollowLeaderAnyMeans::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A63AA0, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexFollowLeaderAnyMeans::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(
            0x00A63A60, pNew, FieldAt<void*>(this, 0x14), FieldAt<void*>(this, 0x18));
    }

    int32_t __thiscall CTaskComplexFollowLeaderAnyMeans::GetTaskType()
    {
        return 923; // 0x39B
    }

    bool __thiscall CTaskComplexFollowLeaderAnyMeans::MakeAbortable(void* pPed, int32_t priority, void* pEvent)
    {
        void* pGroup = Core::Hook::CallMethod<void*>(0x0089DD80, pPed);
        if (pEvent && pGroup)
        {
            void* pLeader = Core::Hook::CallMethod<void*>(0x00A66B40, PtrAt<void>(pGroup, 0x08));
            if (pLeader && pPed != pLeader)
            {
                void* pTaskMgr = CallVMethod<void*>(FieldAt<void*>(pPed, 0x224), 8);
                void* pPrimaryTask = FieldAt<void*>(pTaskMgr, 0x0C);
                if (pPrimaryTask && CallVMethod<int32_t>(pPrimaryTask, 3) == 0x76C)
                {
                    void* pTarget = FieldAt<void*>(pPrimaryTask, 0x3C);
                    bool keepFollowing = false;

                    if (CallVMethod<bool>(pLeader, 74))
                    {
                        void* pIntel = FieldAt<void*>(pPed, 0x224);
                        if ((FieldAt<uint8_t>(pIntel, 0x38) & 1u) != 0)
                        {
                            float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                            if (!Core::Hook::CallMethod<bool>(0x009C3930, PtrAt<void>(pIntel, 0x10), pPedPos, 0))
                            {
                                if (!pTarget)
                                {
                                    keepFollowing = true;
                                }
                                else
                                {
                                    float* pTargetPos = PtrAt<float>(FieldAt<void*>(pTarget, 0x20), 0x30);
                                    if (!Core::Hook::CallMethod<bool>(0x009C3930, PtrAt<void>(pIntel, 0x10), pTargetPos, 0))
                                    {
                                        keepFollowing = true;
                                    }
                                }
                            }
                        }
                    }
                    else
                    {
                        void* pLeaderTaskMgr = PtrAt<void>(FieldAt<void*>(pLeader, 0x224), 0x2E0);
                        if (!Core::Hook::CallMethod<bool>(0x00426910, pLeaderTaskMgr, 0x76C, 0)
                            || Core::Hook::CallMethod<bool>(0x00426910, pLeaderTaskMgr, 0x772, 0)
                            || (Core::Hook::CallMethod<bool>(0x00426910, pLeaderTaskMgr, 0x779, 0)
                                && Core::Hook::CallMethod<bool>(0x00426910, pLeaderTaskMgr, 0x11D, 0)))
                        {
                            keepFollowing = true;
                        }
                    }

                    if (priority != 2 && keepFollowing && CallVMethod<int32_t>(pEvent, 1) != 0x20)
                    {
                        void* pMgr = CallVMethod<void*>(FieldAt<void*>(pPed, 0x224), 8);
                        if (FieldAt<void*>(pMgr, 0x08) == nullptr)
                        {
                            FieldAt<int32_t>(pEvent, 0x04) += 1;
                            return false;
                        }
                        Core::Hook::CallMethod<void>(0x00A68640, pMgr);
                    }
                }
            }
        }

        return AbortSubTaskInline(FieldAt<void*>(this, 0x08), pPed, priority, pEvent);
    }

    void* __thiscall CTaskComplexFollowLeaderAnyMeans::CreateNextSubTask(void* pPed)
    {
        int32_t subType = CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3);
        switch (subType)
        {
        case 0xCA:
        case 0xCB:
        case 0x2D4:
            return Core::Hook::CallMethod<void*>(0x00A65D40, this, 0x391, pPed);
        case 0x391:
            return Core::Hook::CallMethod<void*>(0x00A65D40, this, 0x516, pPed);
        case 0x39A:
            if (FieldAt<uint8_t>(pPed, 0x26C) & 4u)
            {
                return Core::Hook::CallMethod<void*>(0x00A65D40, this, 0x2D4, pPed);
            }
            return Core::Hook::CallMethod<void*>(0x00A65D40, this, 0xCB, pPed);
        default:
            return nullptr;
        }
    }

    void* __thiscall CTaskComplexFollowLeaderAnyMeans::CreateFirstSubTask(void* pPed)
    {
        return Core::Hook::CallMethod<void*>(0x00A65D40, this, 0xCA, pPed);
    }

    void* __thiscall CTaskComplexFollowLeaderAnyMeans::ControlSubTask(void* pPed)
    {
        void* pGroup = Core::Hook::CallMethod<void*>(0x0089DD80, pPed);
        void* pLeader = FieldAt<void*>(this, 0x18);
        if (!pLeader
            || (pGroup && Core::Hook::CallMethod<void*>(0x00A66B40, PtrAt<void>(pGroup, 0x08)) != pLeader))
        {
            if (AbortSubTaskInline(this, pPed, 1, nullptr))
            {
                return nullptr;
            }
            return FieldAt<void*>(this, 0x08);
        }

        if (FieldAt<int32_t>(FieldAt<void*>(pPed, 0x21C), 0x12C) == 2
            && FieldAt<int32_t>(FieldAt<void*>(pLeader, 0x21C), 0x12C) == 2)
        {
            if (CallVMethod<bool>(FieldAt<void*>(pPed, 0x22C), 6, pPed, 0))
            {
                FieldAt<uint32_t>(pPed, 0x29C) |= 0x40000000u;
            }

            void* pLeaderInv = PtrAt<void>(FieldAt<void*>(this, 0x18), 0x2B0);
            void* pLeaderWeap = Core::Hook::CallMethod<void*>(0x009A9CF0, pLeaderInv);
            if (pLeaderWeap && FieldAt<int32_t>(pLeaderWeap, 0x18) != 0)
            {
                void* pPedInv = PtrAt<void>(pPed, 0x2B0);
                void* pPedWeap = Core::Hook::CallMethod<void*>(0x009A9CF0, pPedInv);
                if (pPedWeap && FieldAt<int32_t>(pPedWeap, 0x18) == 0)
                {
                    int32_t bestWeap = Core::Hook::CallMethod<int32_t>(0x009A9DC0, pPedInv, 9);
                    if (bestWeap > 0)
                    {
                        void* pCurW = Core::Hook::CallMethod<void*>(0x009A9CF0, pPedInv);
                        if (bestWeap != FieldAt<int32_t>(pCurW, 0x18))
                        {
                            Core::Hook::CallMethod<void>(0x009AA330, pPedInv, 9, 0, 1, 0);
                        }
                    }
                }
            }
        }

        void* pSub = FieldAt<void*>(this, 0x08);
        if (CallVMethod<int32_t>(pSub, 3) == 0x2D4)
        {
            void* pDrive = TaskPoolAlloc();
            if (!pDrive)
            {
                return nullptr;
            }
            return Core::Hook::CallMethod<void*>(
                0x009B7B80, pDrive,
                FieldAt<void*>(pPed, 0xB40),
                FieldAt<void*>(this, 0x18),
                7, 2, 0x28,
                0.0f, 0.0f, 0.0f,
                0, 4, 0x14,
                Core::StaticRef<float>(0x00EBDED4),
                0x1E, 0x14, 1);
        }
        return pSub;
    }

    // =========================================================================
    // CTaskComplexFollowPedFootsteps (vt = 0x00D8CB24)
    // =========================================================================

    void* __thiscall CTaskComplexFollowPedFootsteps::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00A65F00, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexFollowPedFootsteps::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00A65250, pNew, FieldAt<void*>(this, 0x14));
    }

    int32_t __thiscall CTaskComplexFollowPedFootsteps::GetTaskType()
    {
        return 936; // 0x3A8
    }

    void* __thiscall CTaskComplexFollowPedFootsteps::CreateNextSubTask(void* pPed)
    {
        if (FieldAt<void*>(this, 0x14) == nullptr)
        {
            return CallVMethod<void*>(this, 21, 0x516, pPed);
        }

        void* pSub = FieldAt<void*>(this, 0x08);
        int32_t subType = CallVMethod<int32_t>(pSub, 3);
        if (subType == 0x11D)
        {
            void* pInner = FieldAt<void*>(pSub, 0x14);
            subType = pInner ? CallVMethod<int32_t>(pInner, 3) : 0xC8;
        }

        switch (subType)
        {
        case 0xCB:
        case 0x384:
        {
            void* pRoute = FieldAt<void*>(this, 0x20);
            if (!pRoute || FieldAt<int32_t>(pRoute, 0x00) == 0)
            {
                return CallVMethod<void*>(this, 21, 0xCB, pPed);
            }
            return CallVMethod<void*>(this, 21, 0x384, pPed);
        }
        case 0x1F4:
            return CallVMethod<void*>(this, 21, 0xCB, pPed);
        case 0x38B:
        {
            float* pTPos = PtrAt<float>(FieldAt<void*>(FieldAt<void*>(this, 0x14), 0x20), 0x30);
            float* pPPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
            float dx = pTPos[0] - pPPos[0];
            float dy = pTPos[1] - pPPos[1];
            float dz = pTPos[2] - pPPos[2];
            if (dx * dx + dy * dy + dz * dz > Core::StaticRef<float>(0x00D50398))
            {
                return CallVMethod<void*>(this, 21, 0x38B, pPed);
            }
            return CallVMethod<void*>(this, 21, 0xCB, pPed);
        }
        default:
            return CallVMethod<void*>(this, 21, 0x516, pPed);
        }
    }

    void* __thiscall CTaskComplexFollowPedFootsteps::CreateFirstSubTask(void* pPed)
    {
        void* pTarget = FieldAt<void*>(this, 0x14);
        if (!pTarget)
        {
            return CallVMethod<void*>(this, 21, 0x516, pPed);
        }

        float* pTPos = PtrAt<float>(FieldAt<void*>(pTarget, 0x20), 0x30);
        float* pPPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
        float dx = pTPos[0] - pPPos[0];
        float dy = pTPos[1] - pPPos[1];
        float dz = pTPos[2] - pPPos[2];
        if (dx * dx + dy * dy + dz * dz > Core::StaticRef<float>(0x00D50398))
        {
            return CallVMethod<void*>(this, 21, 0x38B, pPed);
        }
        return CallVMethod<void*>(this, 21, 0xCB, pPed);
    }

    void* __thiscall CTaskComplexFollowPedFootsteps::ControlSubTask(void* pPed)
    {
        void* pTarget = FieldAt<void*>(this, 0x14);
        void* pRetSub = FieldAt<void*>(this, 0x08);
        int32_t nextTaskType = 0xC8;

        if (!pTarget
            || FieldAt<void*>(this, 0x20) == nullptr
            || (FieldAt<uint8_t>(pTarget, 0x210) != 0
                && (FieldAt<int32_t>(pTarget, 0xA84) == 1 || FieldAt<int32_t>(pTarget, 0xA84) == 2))
            || FieldAt<void*>(pTarget, 0x224) == nullptr)
        {
            nextTaskType = 0x516;
            goto apply_subtask_switch;
        }

        if (CallVMethod<int32_t>(pRetSub, 3) == 0x11D)
        {
            void* pInner = FieldAt<void*>(FieldAt<void*>(this, 0x08), 0x14);
            if (pInner && CallVMethod<int32_t>(pInner, 3) == 0x38B)
            {
                return FieldAt<void*>(this, 0x08);
            }
        }

        if (FieldAt<uint8_t>(FieldAt<void*>(this, 0x14), 0x26C) & 4u)
        {
            nextTaskType = 0x38B;
            goto apply_subtask_switch;
        }

        if (FieldAt<int32_t>(FieldAt<void*>(pPed, 0x224), 0x264) > Core::StaticRef<int32_t>(0x00D81C68))
        {
            nextTaskType = 0x1F4;
            goto apply_subtask_switch;
        }

        {
            uint32_t now = GameTimeMs();
            if ((now - FieldAt<uint32_t>(this, 0x1C)) > 500u)
            {
                FieldAt<uint32_t>(this, 0x1C) = now;
                float* pPPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                float* pTPos = PtrAt<float>(FieldAt<void*>(FieldAt<void*>(this, 0x14), 0x20), 0x30);
                bool los = Core::Hook::Call<bool>(0x009933E0, pPPos, pTPos, 0, 0x86, 0, 0);
                FieldAt<uint16_t>(this, 0x26) = static_cast<uint16_t>(
                    (FieldAt<uint16_t>(this, 0x26) & ~1u) | (los ? 1u : 0u));
            }
        }

        {
            CTaskVec4 targetPos = FieldAt<CTaskVec4>(FieldAt<void*>(FieldAt<void*>(this, 0x14), 0x20), 0x30);
            float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
            float dx = targetPos.x - pPedPos[0];
            float dy = targetPos.y - pPedPos[1];
            float dz = targetPos.z - pPedPos[2];
            float dist2DSq = dx * dx + dy * dy;
            float dist3DSq = dist2DSq + dz * dz;
            float dist2D = std::sqrt(dist2DSq);

            if (dist3DSq < Core::StaticRef<float>(0x00D50398))
            {
                if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) != 0xCB)
                {
                    if ((FieldAt<uint8_t>(this, 0x26) & 1u) == 0)
                    {
                        return pRetSub;
                    }
                    FieldAt<int32_t>(FieldAt<void*>(this, 0x20), 0x00) = 0;
                    nextTaskType = 0xCB;
                    goto apply_subtask_switch;
                }
            }

            if (dist3DSq > Core::StaticRef<float>(0x00EBE160))
            {
                nextTaskType = 0x38B;
                goto apply_subtask_switch;
            }

            if (dist2D < Core::StaticRef<float>(0x00D50398)
                && Core::Hook::Call<float>(0x00424C00, dz) > Core::StaticRef<float>(0x00DCB2A4))
            {
                nextTaskType = 0x38B;
                goto apply_subtask_switch;
            }

            if (FieldAt<uint8_t>(this, 0x26) & 1u)
            {
                FieldAt<int32_t>(FieldAt<void*>(this, 0x20), 0x00) = 0;
                float* pTPos = PtrAt<float>(FieldAt<void*>(FieldAt<void*>(this, 0x14), 0x20), 0x30);
                Core::Hook::CallMethod<void>(0x008E7130, FieldAt<void*>(this, 0x20), pTPos);
                FieldAt<uint32_t>(this, 0x18) = GameTimeMs() - 0x14Cu;

                void* pActiveMove = Core::Hook::CallMethod<void*>(
                    0x009E5730, PtrAt<void>(FieldAt<void*>(pPed, 0x224), 0x44));
                if (pActiveMove
                    && CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0x11D
                    && Core::Hook::CallMethod<int32_t>(0x004486A0, FieldAt<void*>(this, 0x08)) == 0x384)
                {
                    void* pMove = Core::Hook::CallMethod<void*>(0x00A1D940, FieldAt<void*>(this, 0x08), pPed);
                    if (pMove)
                    {
                        CTaskVec4 curTargetBuf{};
                        CTaskVec4* pCurTarget = CallVMethod<CTaskVec4*>(PtrAt<void>(pMove, 0x14), 7, &curTargetBuf);
                        float* pTNow = PtrAt<float>(FieldAt<void*>(FieldAt<void*>(this, 0x14), 0x20), 0x30);
                        if (!Core::Hook::CallMethod<bool>(
                                0x0057F700, pCurTarget, pTNow, Core::StaticRef<float>(0x00DAFDD8)))
                        {
                            nextTaskType = 0x384;
                        }
                    }
                }
            }

            if ((GameTimeMs() - FieldAt<uint32_t>(this, 0x18)) >= 0xA6u
                && FieldAt<int32_t>(FieldAt<void*>(this, 0x20), 0x00) < 8)
            {
                void* pRoute = FieldAt<void*>(this, 0x20);
                FieldAt<uint32_t>(this, 0x18) = GameTimeMs();
                int32_t count = FieldAt<int32_t>(pRoute, 0x00);
                if (count == 0)
                {
                    Core::Hook::CallMethod<void>(0x008E7130, pRoute, &targetPos);
                }
                else
                {
                    CTaskVec4* pLast = PtrAt<CTaskVec4>(pRoute, static_cast<std::size_t>(count) * 16u);
                    CTaskVec4 step{ targetPos.x - pLast->x, targetPos.y - pLast->y, targetPos.z - pLast->z, 0.0f };
                    if (step.x * step.x + step.y * step.y + step.z * step.z > Core::StaticRef<float>(0x00EBE578))
                    {
                        if (count >= 2)
                        {
                            CTaskVec4* pPrev = pLast - 1;
                            CTaskVec4 prevStep{ pLast->x - pPrev->x, pLast->y - pPrev->y, pLast->z - pPrev->z, 0.0f };
                            Core::Hook::CallMethod<void>(0x0042F5D0, &prevStep);
                            Core::Hook::CallMethod<void>(0x0042F5D0, &step);
                            float dot = prevStep.x * step.x + prevStep.y * step.y + prevStep.z * step.z;
                            if (dot >= Core::StaticRef<float>(0x00EBE5A0))
                            {
                                Core::Hook::CallMethod<void>(0x008E7170, pRoute, count - 1);
                            }
                        }
                        Core::Hook::CallMethod<void>(0x008E7130, FieldAt<void*>(this, 0x20), &targetPos);
                    }
                }

                void* pRouteNow = FieldAt<void*>(this, 0x20);
                float totalDistSq = 0.0f;
                int32_t nPts = FieldAt<int32_t>(pRouteNow, 0x00);
                if (nPts > 1)
                {
                    CTaskVec4* pFirst = PtrAt<CTaskVec4>(pRouteNow, 0x10);
                    for (int32_t i = 1; i < nPts; ++i)
                    {
                        CTaskVec4* pCur = PtrAt<CTaskVec4>(pRouteNow, 0x10u + static_cast<std::size_t>(i) * 16u);
                        float ddx = pCur->x - pFirst->x;
                        float ddy = pCur->y - pFirst->y;
                        float ddz = pCur->z - pFirst->z;
                        totalDistSq += ddx * ddx + ddy * ddy + ddz * ddz;
                    }
                }

                float* pPNow = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                float* pTNow = PtrAt<float>(FieldAt<void*>(FieldAt<void*>(this, 0x14), 0x20), 0x30);
                float pdx = pPNow[0] - pTNow[0];
                float pdy = pPNow[1] - pTNow[1];
                float pdz = pPNow[2] - pTNow[2];
                totalDistSq += pdx * pdx + pdy * pdy + pdz * pdz;

                FieldAt<int16_t>(this, 0x24) = (totalDistSq > Core::StaticRef<float>(0x00D8CB18)) ? 3 : 2;

                if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0x11D
                    && Core::Hook::CallMethod<int32_t>(0x004486A0, FieldAt<void*>(this, 0x08)) == 0x384)
                {
                    void* pMove = Core::Hook::CallMethod<void*>(0x00A1D940, FieldAt<void*>(this, 0x08), pPed);
                    if (pMove)
                    {
                        CallVMethod<void>(PtrAt<void>(pMove, 0x14), 3, static_cast<int32_t>(FieldAt<int16_t>(this, 0x24)));
                    }
                }
            }
            else if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0xCB
                     && FieldAt<int32_t>(FieldAt<void*>(this, 0x20), 0x00) > 1)
            {
                nextTaskType = 0x384;
            }
        }

    apply_subtask_switch:
        if (nextTaskType != 0xC8)
        {
            if (AbortSubTaskInline(FieldAt<void*>(this, 0x08), pPed, 1, nullptr))
            {
                pRetSub = CallVMethod<void*>(this, 21, nextTaskType, pPed);
            }
        }
        return pRetSub;
    }

    void* __thiscall CTaskComplexFollowPedFootsteps::CreateSubTask(int32_t taskType, void* /*pPed*/)
    {
        void* pTarget = FieldAt<void*>(this, 0x14);
        if (!pTarget || FieldAt<void*>(this, 0x20) == nullptr)
        {
            return nullptr;
        }

        if (taskType == 0xCB)
        {
            void* pTask = TaskPoolAlloc();
            if (!pTask)
            {
                return nullptr;
            }
            return Core::Hook::CallMethod<void*>(
                0x00A1D730, pTask, 10000, 0, 0, Core::StaticRef<float>(0x00D8C980));
        }

        if (taskType == 0x1F4)
        {
            void* pTask = TaskPoolAlloc();
            if (!pTask)
            {
                return nullptr;
            }
            return Core::Hook::CallMethod<void*>(0x00AAA730, pTask);
        }

        void* pMoveTask = nullptr;
        if (taskType == 0x384)
        {
            void* pRoute = FieldAt<void*>(this, 0x20);
            CTaskVec4 pt{ FieldAt<float>(pRoute, 0x10), FieldAt<float>(pRoute, 0x14), FieldAt<float>(pRoute, 0x18), 0.0f };
            Core::Hook::CallMethod<void>(0x008E7170, pRoute, 0);

            pMoveTask = TaskPoolAlloc();
            if (pMoveTask)
            {
                pMoveTask = Core::Hook::CallMethod<void*>(
                    0x00A135D0, pMoveTask,
                    static_cast<int32_t>(FieldAt<int16_t>(this, 0x24)),
                    &pt, Core::StaticRef<float>(0x00D8C970), 0, 0);
            }
        }
        else if (taskType == 0x38B)
        {
            float dist = (FieldAt<uint8_t>(pTarget, 0x26C) & 4u)
                ? Core::StaticRef<float>(0x00DCB2A0)
                : Core::StaticRef<float>(0x00EBE2C0);
            pMoveTask = TaskPoolAlloc();
            if (pMoveTask)
            {
                pMoveTask = Core::Hook::CallMethod<void*>(
                    0x004579B0, pMoveTask,
                    FieldAt<void*>(this, 0x14), 50000, 1000, dist,
                    Core::StaticRef<float>(0x00DCB2A4), Core::StaticRef<float>(0x00DCB2A4), 1);
            }
        }
        else
        {
            return nullptr;
        }

        void* pCtrl = TaskPoolAlloc();
        if (!pCtrl)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00A1D830, pCtrl, pMoveTask, nullptr, 0, 0.0f);
    }

    // =========================================================================
    // CTaskComplexEvasiveStep (vt = 0x00D907BC)
    // =========================================================================

    void* __thiscall CTaskComplexEvasiveStep::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00AAA8B0, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexEvasiveStep::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        if (FieldAt<uint8_t>(this, 0x46) != 0)
        {
            return Core::Hook::CallMethod<void*>(0x00AAA860, pNew, PtrAt<CTaskVec4>(this, 0x30));
        }
        return Core::Hook::CallMethod<void*>(
            0x00AAA7F0, pNew,
            FieldAt<void*>(this, 0x40),
            PtrAt<CTaskVec4>(this, 0x20),
            static_cast<uint32_t>(FieldAt<uint8_t>(this, 0x44)),
            static_cast<uint32_t>(FieldAt<uint8_t>(this, 0x45)));
    }

    int32_t __thiscall CTaskComplexEvasiveStep::GetTaskType()
    {
        return 502; // 0x1F6
    }

    bool __thiscall CTaskComplexEvasiveStep::MakeAbortable(void* pPed, int32_t priority, void* pEvent)
    {
        if (priority != 2)
        {
            if (!pEvent)
            {
                return false;
            }
            if (CallVMethod<int32_t>(pEvent, 1) != 0x82 && !CallVMethod<bool>(pEvent, 6))
            {
                return false;
            }
        }

        void* pSub = FieldAt<void*>(this, 0x08);
        if (pSub && !AbortSubTaskInline(pSub, pPed, priority, pEvent))
        {
            return false;
        }
        return true;
    }

    void* __thiscall CTaskComplexEvasiveStep::CreateNextSubTask(void* /*pPed*/)
    {
        if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0xCD)
        {
            return nullptr;
        }
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00C737B0, pNew, -1, -1, 1);
    }

    void* __thiscall CTaskComplexEvasiveStep::CreateFirstSubTask(void* pPed)
    {
        bool rightSide = true;

        if (FieldAt<uint8_t>(this, 0x46) != 0)
        {
            float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
            CTaskVec4* pDir = PtrAt<CTaskVec4>(this, 0x20);
            pDir->x = FieldAt<float>(this, 0x30) - pPedPos[0];
            pDir->y = FieldAt<float>(this, 0x34) - pPedPos[1];
            pDir->z = 0.0f;
            pDir->w = 0.0f;
            Core::Hook::CallMethod<void>(0x004541F0, pDir);

            float* pPedFwd = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x10);
            float dot = pDir->z * pPedFwd[2] + pDir->y * pPedFwd[1] + pDir->x * pPedFwd[0];
            if (dot > Core::StaticRef<float>(0x00EBDED0))
            {
                rightSide = false;
            }
        }
        else if (void* pEnt = FieldAt<void*>(this, 0x40))
        {
            uint32_t entType = (FieldAt<uint32_t>(pEnt, 0x28) >> 6) & 0x0Fu;
            if (entType == 2)
            {
                if (Core::Hook::CallMethod<bool>(0x0089DE90, pPed)
                    && Core::Hook::CallMethod<bool>(0x00454450, pEnt))
                {
                    if (!Core::Hook::CallMethod<bool>(
                            0x004483E0, pPed, "GANG_DODGE_WARNING", 0, 0, 0, -1, 0, 0, 1.0f, 0))
                    {
                        Core::Hook::CallMethod<bool>(
                            0x004483E0, pPed, "DODGE", 0, 0, 0, -1, 0, 0, 1.0f, 0);
                    }
                }
                else
                {
                    Core::Hook::CallMethod<void>(
                        0x00A5AA70, PtrAt<void>(pPed, 0x580), "DODGE", 0, 0, 0, -1, 0, 0, 1.0f, 0, 0);
                }
            }
            else if (entType == 3)
            {
                bool said = false;
                if (Core::Hook::CallMethod<bool>(0x0089DE90, pPed)
                    && Core::Hook::CallMethod<bool>(0x00454450, pEnt))
                {
                    said = Core::Hook::CallMethod<bool>(
                        0x004483E0, pPed, "GANG_BUMP", 0, 0, 0, -1, 0, 0, 1.0f, 0);
                }
                if (!said)
                {
                    if (!Core::Hook::CallMethod<bool>(
                            0x004483E0, pPed, "BUMP", 0, 0, 0, -1, 0, 0, 1.0f, 0))
                    {
                        void* pOther = FieldAt<void*>(this, 0x40);
                        if (Core::Hook::CallMethod<bool>(0x00454450, pOther))
                        {
                            Core::Hook::CallMethod<bool>(
                                0x004483E0, pOther, "KNOCK_OVER_PED", 0, 0, 0, -1, 0, 0, 1.0f, 0);
                        }
                    }
                }
            }

            void* pTargetEnt = FieldAt<void*>(this, 0x40);
            float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
            float* pEntPos = GetEntityPosPtr(pTargetEnt);

            float dx = pEntPos[0] - pPedPos[0];
            float dy = pEntPos[1] - pPedPos[1];
            float dz = pEntPos[2] - pPedPos[2];
            float lenSq = dx * dx + dy * dy + dz * dz;
            float invLen = (lenSq != 0.0f) ? (Core::StaticRef<float>(0x00D50398) / std::sqrt(lenSq)) : 0.0f;
            FieldAt<float>(this, 0x20) = dx * invLen;
            FieldAt<float>(this, 0x24) = dy * invLen;
            FieldAt<float>(this, 0x28) = dz * invLen;

            EnsureEntityMatrix(pTargetEnt);
            float* pEntFwd = PtrAt<float>(FieldAt<void*>(pTargetEnt, 0x20), 0x10);
            float moveX = pEntFwd[0];
            float moveY = pEntFwd[1];
            float moveZ = pEntFwd[2];

            uint32_t t = (FieldAt<uint32_t>(pTargetEnt, 0x28) >> 6) & 0x0Fu;
            if (t > 1 && t < 5)
            {
                CTaskVec4 velBuf{};
                CallVMethod<CTaskVec4*>(pTargetEnt, 59, &velBuf);
                if (velBuf.x * velBuf.x + velBuf.y * velBuf.y + velBuf.z * velBuf.z
                    > Core::StaticRef<float>(0x00DCE03C))
                {
                    moveX = velBuf.x;
                    moveY = velBuf.y;
                    moveZ = velBuf.z;
                }
            }

            float rx = FieldAt<float>(this, 0x20);
            float ry = FieldAt<float>(this, 0x24);
            float rz = FieldAt<float>(this, 0x28);
            float ux = Core::StaticRef<float>(0x0108A330);
            float uy = Core::StaticRef<float>(0x0108A334);
            float uz = Core::StaticRef<float>(0x0108A338);

            float cx = ry * uz - rz * uy;
            float cy = rz * ux - rx * uz;
            float cz = rx * uy - ry * ux;
            float sideDot = cx * moveX + cy * moveY + cz * moveZ;
            if (sideDot > Core::StaticRef<float>(0x00EBDED0))
            {
                rightSide = false;
            }
        }

        float dirHeading = static_cast<float>(std::atan2(
            static_cast<double>(Core::StaticRef<float>(0x00EBDED0) - FieldAt<float>(this, 0x20)),
            static_cast<double>(FieldAt<float>(this, 0x24))));

        float pedHeading = 0.0f;
        if (void* pMat = FieldAt<void*>(pPed, 0x20))
        {
            pedHeading = static_cast<float>(std::atan2(
                static_cast<double>(Core::StaticRef<float>(0x00EBDED0) - FieldAt<float>(pMat, 0x10)),
                static_cast<double>(FieldAt<float>(pMat, 0x14))));
        }
        else
        {
            pedHeading = FieldAt<float>(pPed, 0x1C);
        }

        float ang = Core::Hook::Call<float>(0x00A4E400, dirHeading - pedHeading)
            + Core::StaticRef<float>(0x00EBE478);
        if (ang < 0.0f)
        {
            ang += Core::StaticRef<float>(0x00EBDEE4);
        }
        int32_t quadrant = static_cast<int32_t>(ang * Core::StaticRef<float>(0x00D644C4));

        int32_t animId = -1;
        switch (quadrant)
        {
        case 0: animId = rightSide ? 0xAF : 0xB0; break;
        case 1: animId = rightSide ? 0xB4 : 0xB3; break;
        case 2: animId = rightSide ? 0xB2 : 0xB1; break;
        case 3: animId = rightSide ? 0xB5 : 0xB6; break;
        default: animId = -1; break;
        }

        float r = static_cast<float>(Core::GameCRT::Rand()) * Core::StaticRef<float>(0x00EBE17C);
        int32_t animGroup = (FieldAt<uint8_t>(this, 0x45) != 0) ? 0x8A : 0x89;

        void* pTask = TaskPoolAlloc();
        if (!pTask)
        {
            return nullptr;
        }
        float rate = r * Core::StaticRef<float>(0x00EBE6DC) + Core::StaticRef<float>(0x00D85DB0);
        return Core::Hook::CallMethod<void*>(
            0x00A62360, pTask, animGroup, animId, Core::StaticRef<float>(0x00D5829C), 0, rate, 0.0f);
    }

    void* __thiscall CTaskComplexEvasiveStep::ControlSubTask(void* pPed)
    {
        int32_t animGroup = (FieldAt<uint8_t>(this, 0x45) != 0) ? 0x8A : 0x89;
        void* pSub = FieldAt<void*>(this, 0x08);

        if (CallVMethod<int32_t>(pSub, 3) == 0x190)
        {
            void* pAnim = FieldAt<void*>(pSub, 0x14);
            if (pAnim && FieldAt<uint8_t>(this, 0x45) == 0)
            {
                if (FieldAt<uint32_t>(pAnim, 0x04) & 0x1000u)
                {
                    if (FieldAt<float>(pAnim, 0x4C) > Core::StaticRef<float>(0x00F38000)
                        && MakeTaskAbortableWrapper(pSub, pPed, 1, nullptr))
                    {
                        uint32_t out1 = 0, out2 = 0;
                        Core::Hook::CallMethod<void>(
                            0x0092F340, Core::StaticRef<void*>(0x01548F88),
                            animGroup, FieldAt<int32_t>(pAnim, 0x0C), &out1, &out2);

                        void* pRunAnim = TaskPoolAlloc();
                        if (!pRunAnim)
                        {
                            return nullptr;
                        }
                        pRunAnim = Core::Hook::CallMethod<void*>(
                            0x00A628E0, pRunAnim,
                            out1, out2, 3, 0xE600, Core::StaticRef<float>(0x00D906A4),
                            -1, 0, 0, 0, 0, 0, 0, 0.0f);
                        FieldAt<float>(pRunAnim, 0xB4) = FieldAt<float>(pAnim, 0x4C);
                        return pRunAnim;
                    }
                }
                else if (void* pEnt = FieldAt<void*>(this, 0x40))
                {
                    float* pEntPos = GetEntityPosPtr(pEnt);
                    float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                    float dx = pEntPos[0] - pPedPos[0];
                    float dy = pEntPos[1] - pPedPos[1];
                    FieldAt<float>(pPed, 0xAB4) = static_cast<float>(std::atan2(
                        static_cast<double>(Core::StaticRef<float>(0x00EBDED0) - dx),
                        static_cast<double>(dy)));
                }
            }
        }
        return FieldAt<void*>(this, 0x08);
    }

    // =========================================================================
    // CTaskComplexJump (vt = 0x00D92604)
    // =========================================================================

    void* __thiscall CTaskComplexJump::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00AB3EC0, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexJump::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        CTaskVec4* pPos = (FieldAt<uint8_t>(this, 0x5C) & 8u) ? PtrAt<CTaskVec4>(this, 0x20) : nullptr;
        return Core::Hook::CallMethod<void*>(
            0x00AB4D90, pNew, static_cast<uint32_t>(FieldAt<uint16_t>(this, 0x3C)), pPos);
    }

    int32_t __thiscall CTaskComplexJump::GetTaskType()
    {
        return 211; // 0xD3
    }

    void* __thiscall CTaskComplexJump::CreateNextSubTask(void* pPed)
    {
        void* pSub = FieldAt<void*>(this, 0x08);
        int32_t subType = CallVMethod<int32_t>(pSub, 3);

        switch (subType)
        {
        case 0xCD:
        case 0xF2:
        case 0x1F4:
            return Core::Hook::CallMethod<void*>(0x00AB6120, this, 0x516, pPed);

        case 0xCF:
            return Core::Hook::CallMethod<void*>(0x00AB6120, this, 0xCD, pPed);

        case 0xD2:
        {
            uint8_t launchFlags = FieldAt<uint8_t>(pSub, 0x92);
            FieldAt<uint8_t>(this, 0x5C) = static_cast<uint8_t>(
                (FieldAt<uint8_t>(this, 0x5C) & ~4u) | (launchFlags & 4u));

            if (launchFlags & 1u)
            {
                FieldAt<uint32_t>(pPed, 0x26C) |= 0x4000u;
                return Core::Hook::CallMethod<void*>(0x00AB6120, this, 0x1F4, pPed);
            }

            if ((launchFlags & 2u) == 0)
            {
                return Core::Hook::CallMethod<void*>(0x00AB6120, this, 0x516, pPed);
            }

            FieldAt<uint8_t>(this, 0x5C) = static_cast<uint8_t>(
                (FieldAt<uint8_t>(this, 0x5C) & ~1u) | ((launchFlags >> 1) & 1u));
            FieldAt<uint32_t>(pPed, 0x26C) |= 0x2000u;

            if ((launchFlags & 8u) != 0 && (FieldAt<uint8_t>(this, 0x3C) & 0x3Fu) != 1u)
            {
                CTaskVec4 climbPos = FieldAt<CTaskVec4>(pSub, 0x20);
                float climbHeading = FieldAt<float>(pSub, 0x30);
                void* pClimbEnt = FieldAt<void*>(pSub, 0x34);
                if (pClimbEnt && Core::Hook::CallMethod<bool>(0x004E0460, pClimbEnt))
                {
                    void* pMat = Core::Hook::CallMethod<void*>(0x00447980, pClimbEnt);
                    Core::Hook::CallMethod<void>(0x0048A330, pMat, &climbPos);
                    float entH = static_cast<float>(std::atan2(
                        static_cast<double>(FieldAt<float>(pMat, 0x04)),
                        static_cast<double>(FieldAt<float>(pMat, 0x00))));
                    climbHeading = Core::Hook::Call<float>(0x00A4E400, entH + climbHeading);
                }

                uint16_t jFlags = FieldAt<uint16_t>(this, 0x3C);
                if (Core::Hook::Call<bool>(
                        0x00CBFDA0, pPed, &climbPos, climbHeading,
                        (jFlags >> 7) & 1u, (jFlags >> 8) & 1u, pClimbEnt))
                {
                    void* pClimb = Core::Hook::CallMethod<void*>(
                        0x00AB6700, this, 0xFE, pPed, PtrAt<CTaskVec4>(pSub, 0x20),
                        FieldAt<float>(pSub, 0x30), FieldAt<void*>(pSub, 0x34), FieldAt<int32_t>(pSub, 0x38));
                    if (pClimb)
                    {
                        return pClimb;
                    }
                }
            }
            return Core::Hook::CallMethod<void*>(0x00AB6120, this, 0xF1, pPed);
        }

        case 0xF1:
        {
            float soundRange = 0.0f;
            void* pNext = nullptr;
            if (FieldAt<uint8_t>(pPed, 0x118) & 1u)
            {
                pNext = Core::Hook::CallMethod<void*>(0x00AB6120, this, 0x516, pPed);
            }
            else if (FieldAt<uint8_t>(pSub, 0x70) & 1u)
            {
                soundRange = Core::StaticRef<float>(0x00DCE040);
                Core::Hook::CallMethod<void>(0x00AB4020, this, pPed);
                pNext = Core::Hook::CallMethod<void*>(0x00AB6120, this, 0xCF, pPed);
            }
            else
            {
                soundRange = Core::StaticRef<float>(0x00D6AA04);
                pNext = Core::Hook::CallMethod<void*>(0x00AB6120, this, 0xF2, pPed);
            }

            CTaskVec4 zeroPos{ 0.0f, 0.0f, 0.0f, 0.0f };
            alignas(16) uint8_t eventBuf[0x50] = {};
            Core::Hook::CallMethod<void>(0x00976B40, eventBuf, pPed, soundRange, -1, &zeroPos);
            void* pEvtGroup = Core::Hook::Call<void*>(0x00AA83F0);
            Core::Hook::CallMethod<void>(0x00AA80D0, pEvtGroup, eventBuf, 0, 1);
            Core::Hook::CallMethod<void>(0x00976200, eventBuf);
            return pNext;
        }

        case 0xFE:
        {
            if (FieldAt<uint8_t>(pSub, 0x89) & 4u)
            {
                void* pAir = Core::Hook::CallMethod<void*>(0x00AB6120, this, 0xF1, pPed);
                Core::Hook::CallMethod<void>(0x00AB4100, this, 1);
                return pAir;
            }
            return Core::Hook::CallMethod<void*>(0x00AB6120, this, 0x516, pPed);
        }

        case 0x846:
        {
            uint16_t jFlags = FieldAt<uint16_t>(this, 0x3C);
            if ((FieldAt<uint8_t>(pPed, 0x26C) & 1u) == 0
                && (jFlags & 0x1000u) != 0
                && (jFlags & 0x2000u) == 0)
            {
                return Core::Hook::CallMethod<void*>(0x00AB6120, this, 0x83D, pPed);
            }
            return Core::Hook::CallMethod<void*>(0x00AB6120, this, 0x516, pPed);
        }

        default:
            return nullptr;
        }
    }

    void* __thiscall CTaskComplexJump::CreateFirstSubTask(void* pPed)
    {
        FieldAt<float>(this, 0x34) = FieldAt<float>(FieldAt<void*>(pPed, 0x20), 0x38);
        uint16_t jFlags = FieldAt<uint16_t>(this, 0x3C);

        if (jFlags & 0x400u)
        {
            return Core::Hook::CallMethod<void*>(
                0x00AB6700, this, 0xFE, pPed, PtrAt<CTaskVec4>(this, 0x40),
                FieldAt<float>(this, 0x50), FieldAt<void*>(this, 0x54), FieldAt<int32_t>(this, 0x58));
        }

        if (((jFlags & 0x200u) != 0 || (FieldAt<uint8_t>(pPed, 0x26C) & 1u) == 0)
            && (FieldAt<uint8_t>(pPed, 0x118) & 1u) == 0)
        {
            FieldAt<float>(this, 0x38) = Core::StaticRef<float>(0x00D925D8);
            return Core::Hook::CallMethod<void*>(0x00AB6120, this, 0xF1, pPed);
        }
        return Core::Hook::CallMethod<void*>(0x00AB6120, this, 0xD2, pPed);
    }

    void* __thiscall CTaskComplexJump::ControlSubTask(void* pPed)
    {
        void* pRetSub = FieldAt<void*>(this, 0x08);
        if ((FieldAt<uint32_t>(this, 0x0C) >> 1) & 1u)
        {
            return Core::Hook::CallMethod<void*>(0x00AB6120, this, 0x516, pPed);
        }

        if (FieldAt<uint8_t>(pPed, 0x218) == 0 && FieldAt<uint8_t>(pPed, 0x219) != 0)
        {
            Core::Hook::CallMethod<void>(0x00AB4EA0, this, pPed);
        }
        else
        {
            Core::Hook::CallMethod<void>(0x00AB3F20, this, pPed);
        }

        void* pSub = FieldAt<void*>(this, 0x08);
        if (!pSub)
        {
            return pRetSub;
        }

        int32_t subType = CallVMethod<int32_t>(pSub, 3);
        if (subType == 0xD2)
        {
            uint8_t lf = FieldAt<uint8_t>(pSub, 0x92);
            uint8_t cur = FieldAt<uint8_t>(this, 0x5C);
            cur = static_cast<uint8_t>((cur & ~1u) | ((lf >> 1) & 1u));
            cur = static_cast<uint8_t>((cur & ~2u) | ((lf >> 3) & 2u));
            FieldAt<uint8_t>(this, 0x5C) = cur;
            return pRetSub;
        }

        if (subType == 0xF1)
        {
            return Core::Hook::CallMethod<void*>(0x00AB6760, this, pPed);
        }

        if (subType == 0xFE)
        {
            void* pClimbEnt = FieldAt<void*>(pSub, 0x64);
            if (pClimbEnt
                && Core::Hook::CallMethod<bool>(0x004E0460, pClimbEnt)
                && Core::Hook::CallMethod<bool>(0x00AB3ED0, this))
            {
                if (!Core::Hook::CallMethod<bool>(0x00426910, PtrAt<void>(FieldAt<void*>(pPed, 0x224), 0x2E0), 0x10C, 0))
                {
                    CTaskVec4 velBuf{};
                    CallVMethod<CTaskVec4*>(pClimbEnt, 59, &velBuf);
                    uint32_t entType = (FieldAt<uint32_t>(pClimbEnt, 0x28) >> 6) & 0x0Fu;
                    float thresh = Core::StaticRef<float>(0x00EBE6D0);
                    if (entType == 2 && FieldAt<int32_t>(pClimbEnt, 0x1354) == 2)
                    {
                        thresh = Core::StaticRef<float>(0x00D8F340);
                    }
                    if (velBuf.x * velBuf.x + velBuf.y * velBuf.y + velBuf.z * velBuf.z > thresh)
                    {
                        if (entType == 2 && FieldAt<int32_t>(pClimbEnt, 0x1354) == 3)
                        {
                            void* pAir = Core::Hook::CallMethod<void*>(0x00AB6120, this, 0xF1, pPed);
                            Core::Hook::CallMethod<void>(0x00AB4100, this, 1);
                            return pAir;
                        }
                        return Core::Hook::CallMethod<void*>(0x00AB6120, this, 0x83D, pPed);
                    }
                }
                else if (Core::StaticRef<int32_t>(0x010F8044) >= 2
                         && (FieldAt<uint32_t>(pClimbEnt, 0x28) & 0x3C0u) == 0x80u
                         && FieldAt<int32_t>(pClimbEnt, 0x1354) == 2)
                {
                    CTaskVec4 grabPos{};
                    Core::Hook::CallMethod<void>(0x00CB2BE0, pSub, &grabPos);
                    float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                    float dx = grabPos.x - pPedPos[0];
                    float dy = grabPos.y - pPedPos[1];
                    if (dx * dx + dy * dy > Core::StaticRef<float>(0x00DCB7C0))
                    {
                        void* pAir = Core::Hook::CallMethod<void*>(0x00AB6120, this, 0xF1, pPed);
                        Core::Hook::CallMethod<void>(0x00AB4100, this, 1);
                        return pAir;
                    }
                }
            }
            return pRetSub;
        }

        if (subType == 0x846)
        {
            void* pNmSub = FieldAt<void*>(pSub, 0x28);
            if (pNmSub
                && CallVMethod<int32_t>(pNmSub, 3) == 0x83D
                && Core::Hook::CallMethod<bool>(0x00454450, pPed))
            {
                void* pPad = Core::Hook::CallMethod<void*>(0x009BE5D0, pPed);
                if (pPad
                    && static_cast<uint8_t>(FieldAt<uint8_t>(pPad, 0x294E) ^ FieldAt<uint8_t>(pPad, 0x294C)) > 0x7Fu)
                {
                    MakeTaskAbortableWrapper(pRetSub, pPed, 2, nullptr);
                }
            }
        }

        return pRetSub;
    }

    // =========================================================================
    // CTaskSimpleJumpInAir (vt = 0x00D926BC)
    // =========================================================================

    void* __thiscall CTaskSimpleJumpInAir::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00AB46E0, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskSimpleJumpInAir::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        uint8_t flags = FieldAt<uint8_t>(this, 0x70);
        uint32_t hasTarget = (flags & 8u) ? 1u : 0u;
        float arg3 = static_cast<float>((flags >> 1) & 1u);
        uint32_t arg4 = (flags >> 2) & 1u;
        return Core::Hook::CallMethod<void*>(
            0x00AB5BC0, pNew, FieldAt<int32_t>(this, 0x18), FieldAt<int32_t>(this, 0x1C), arg3, arg4, hasTarget, 0);
    }

    int32_t __thiscall CTaskSimpleJumpInAir::GetTaskType()
    {
        return 241; // 0xF1
    }

    bool __thiscall CTaskSimpleJumpInAir::MakeAbortable(void* pPed, int32_t priority, void* pEvent)
    {
        bool allow = false;
        if (priority == 2)
        {
            allow = true;
        }
        else if (priority == 1)
        {
            if (FieldAt<uint8_t>(pPed, 0x29C) & 4u)
            {
                allow = true;
            }
            else if (pEvent)
            {
                int32_t evType = CallVMethod<int32_t>(pEvent, 1);
                if ((evType == 0x20 && CallVMethod<int32_t>(pEvent, 2) == 0x65) || evType == 0x5D)
                {
                    allow = true;
                }
            }
        }

        if (!allow)
        {
            return false;
        }

        Core::Hook::CallMethod<void>(0x00A28710, this, Core::StaticRef<float>(0x00EBE008));
        FieldAt<uint32_t>(pPed, 0x26C) &= ~0x2000u;
        return true;
    }

    bool __thiscall CTaskSimpleJumpInAir::ProcessPhysics(void* pPed, float /*fTimeStep*/)
    {
        void* pAttach = FieldAt<void*>(pPed, 0x38);
        if (pAttach && pAttach == FieldAt<void*>(pPed, 0x7C4))
        {
            return false;
        }

        uint32_t startTime = FieldAt<uint32_t>(this, 0x44);
        if (startTime == 0 || GameTimeMs() > startTime + 1500u)
        {
            return false;
        }

        CTaskVec4 velBuf{};
        CallVMethod<CTaskVec4*>(pPed, 59, &velBuf);
        float* pFwd = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x10);
        float fwdSpeed = pFwd[0] * velBuf.x + pFwd[1] * velBuf.y + pFwd[2] * velBuf.z;
        if (fwdSpeed >= Core::StaticRef<float>(0x00D925D0) || velBuf.z <= Core::StaticRef<float>(0x00EBDED0))
        {
            return true;
        }

        void* pMat = FieldAt<void*>(pPed, 0x20);
        float probeLen = Core::StaticRef<float>(0x00D925D8);
        CTaskVec4 pStart{ FieldAt<float>(pMat, 0x30), FieldAt<float>(pMat, 0x34), FieldAt<float>(pMat, 0x38), 0.0f };
        CTaskVec4 pEnd{
            pStart.x + FieldAt<float>(pMat, 0x10) * probeLen,
            pStart.y + FieldAt<float>(pMat, 0x14) * probeLen,
            pStart.z + FieldAt<float>(pMat, 0x18) * probeLen,
            0.0f
        };

        if (!Core::Hook::Call<bool>(0x009933E0, &pStart, &pEnd, 0, 6, 0, 4))
        {
            FieldAt<uint32_t>(this, 0x44) = 1;
            return false;
        }

        float* pFwdNow = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x10);
        void* pArch = Core::Hook::CallMethod<void*>(0x009E86F0, pPed);
        float mass = CallVMethod<float>(pArch, 9);
        float forceMag = mass * Core::StaticRef<float>(0x00D925D4);
        CTaskVec4 force{ pFwdNow[0] * forceMag, pFwdNow[1] * forceMag, pFwdNow[2] * forceMag, 0.0f };
        Core::Hook::CallMethod<void>(0x00A47C30, pPed, &force);
        return true;
    }

    bool __thiscall CTaskSimpleJumpInAir::ProcessPed(void* pPed)
    {
        FieldAt<uint32_t>(pPed, 0x29C) |= 0x2000u;
        if (FieldAt<int32_t>(this, 0x14) == -1)
        {
            return false;
        }

        int32_t prevState;
        do
        {
            prevState = FieldAt<int32_t>(this, 0x14);
            if (prevState == 0)
            {
                FieldAt<uint32_t>(pPed, 0x26C) |= 0x2000u;
                FieldAt<uint32_t>(this, 0x44) = GameTimeMs();
                bool skipWater = (FieldAt<uint8_t>(this, 0x70) & 4u) != 0;
                if (!skipWater && Core::Hook::Call<bool>(0x00CBC4B0, pPed, PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30)))
                {
                    FieldAt<int32_t>(this, 0x14) = 2;
                }
                else if (Core::Hook::CallMethod<bool>(
                             0x00AB4160, this, pPed,
                             FieldAt<int32_t>(this, 0x18), FieldAt<int32_t>(this, 0x1C), FieldAt<float>(this, 0x20)))
                {
                    FieldAt<int32_t>(this, 0x14) = 1;
                }
                else
                {
                    FieldAt<int32_t>(this, 0x14) = 2;
                }
            }
            else if (prevState == 1)
            {
                Core::Hook::CallMethod<void>(0x00AB5C80, this, pPed);
            }
            else if (prevState == 2)
            {
                FieldAt<uint32_t>(pPed, 0x26C) &= ~0x2000u;
                return true;
            }
        } while (FieldAt<int32_t>(this, 0x14) != prevState);

        return false;
    }

    bool __thiscall CTaskSimpleJumpInAir::CanAbortForMovement(void* pPed)
    {
        void* pAnim = FieldAt<void*>(this, 0x10);
        if (!pAnim || ((FieldAt<uint32_t>(pAnim, 0x74) >> 14) & 1u) == 0)
        {
            return false;
        }

        if (FieldAt<uint8_t>(pPed, 0x218) == 0 && FieldAt<uint8_t>(pPed, 0x219) != 0)
        {
            void* pPad = Core::Hook::CallMethod<void*>(0x009BE5D0, pPed);
            if (!pPad)
            {
                return false;
            }
            if (Core::Hook::Call<int32_t>(0x00834730, Core::Hook::CallMethod<int32_t>(0x00839030, pPad)) != 0
                || Core::Hook::Call<int32_t>(0x00834730, Core::Hook::CallMethod<int32_t>(0x00839060, pPad)) != 0)
            {
                return true;
            }
            return false;
        }

        void* pBlender = FieldAt<void*>(pPed, 0xA90);
        float vx = FieldAt<float>(pBlender, 0x0C);
        float vy = FieldAt<float>(pBlender, 0x10);
        return (vx * vx + vy * vy) > Core::StaticRef<float>(0x00DAFA18);
    }

    // =========================================================================
    // CTaskSimpleJumpLand (vt = 0x00D9271C)
    // =========================================================================

    void* __thiscall CTaskSimpleJumpLand::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00AB4B20, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskSimpleJumpLand::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(
            0x00AB4AF0, pNew, FieldAt<int32_t>(this, 0x18), FieldAt<int32_t>(this, 0x1C));
    }

    int32_t __thiscall CTaskSimpleJumpLand::GetTaskType()
    {
        return 242; // 0xF2
    }

    bool __thiscall CTaskSimpleJumpLand::MakeAbortable(void* pPed, int32_t priority, void* /*pEvent*/)
    {
        if (priority < 1)
        {
            return false;
        }
        if (FieldAt<void*>(this, 0x10) != nullptr)
        {
            Core::Hook::CallMethod<void>(0x00A28710, this, Core::StaticRef<float>(0x00EBE008));
        }
        FieldAt<uint32_t>(pPed, 0x26C) &= ~0x4000u;
        return true;
    }

    bool __thiscall CTaskSimpleJumpLand::ProcessPed(void* pPed)
    {
        FieldAt<uint32_t>(pPed, 0xBF0) |= 4u;
        int32_t state = FieldAt<int32_t>(this, 0x14);

        if (state == 0)
        {
            FieldAt<uint32_t>(pPed, 0x26C) |= 0x4000u;
            FieldAt<uint8_t>(pPed, 0x298) = 50;

            int32_t animId = FieldAt<int32_t>(this, 0x1C);
            if (animId < 0x57 || animId > 0x5A)
            {
                Core::Hook::CallMethod<void>(0x0089D1B0, pPed, 1);
                if (void* pWeapMgr = FieldAt<void*>(pPed, 0x228))
                {
                    FieldAt<float>(pWeapMgr, 0x60 + 0x3B8) = 0.0f;
                }
            }

            if (!Core::Hook::CallMethod<bool>(
                    0x00AB4160, this, pPed,
                    FieldAt<int32_t>(this, 0x18), FieldAt<int32_t>(this, 0x1C), Core::StaticRef<float>(0x00D5829C)))
            {
                FieldAt<int32_t>(this, 0x14) = 2;
                return false;
            }

            void* pAttach = FieldAt<void*>(pPed, 0x38);
            if (!pAttach || pAttach != FieldAt<void*>(pPed, 0x7C4))
            {
                CallVMethod<void>(pPed, 3, FieldAt<float>(pPed, 0xAB0));
            }
            FieldAt<int32_t>(this, 0x14) = 1;
            return false;
        }

        if (state == 1)
        {
            if (FieldAt<void*>(this, 0x10) == nullptr || CallVMethod<bool>(this, 20, pPed))
            {
                FieldAt<int32_t>(this, 0x14) = 2;
            }
            return false;
        }

        if (state == 2)
        {
            uint32_t flags = FieldAt<uint32_t>(pPed, 0x26C);
            FieldAt<uint32_t>(pPed, 0x26C) = (flags & ~0x4000u) | 1u;

            if (FieldAt<int32_t>(this, 0x18) != -1 && FieldAt<int32_t>(this, 0x1C) != -1)
            {
                Core::Hook::Call<void>(0x009289F0, pPed, 0.0f);
                int32_t animId = FieldAt<int32_t>(this, 0x1C);
                if (animId == 0x57 || animId == 0x59)
                {
                    void* pAnim = Core::Hook::CallMethod<void*>(0x009EBF50, FieldAt<void*>(pPed, 0x78), animId);
                    if (pAnim)
                    {
                        Core::Hook::CallMethod<void>(0x00A4DBC0, pAnim, Core::StaticRef<float>(0x00EBE00C));
                    }
                }
            }
            return true;
        }

        return false;
    }

    bool __thiscall CTaskSimpleJumpLand::CanAbortForMovement(void* pPed)
    {
        return Core::Hook::CallMethod<bool>(0x00AB41C0, this, pPed);
    }

    // =========================================================================
    // CTaskComplexMoveAboutInjured (vt = 0x00D9382C)
    // =========================================================================

    void* __thiscall CTaskComplexMoveAboutInjured::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00ABCA70, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexMoveAboutInjured::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00ABCA20, pNew, FieldAt<void*>(this, 0x14));
    }

    int32_t __thiscall CTaskComplexMoveAboutInjured::GetTaskType()
    {
        return 1310; // 0x51E
    }

    bool __thiscall CTaskComplexMoveAboutInjured::MakeAbortable(void* pPed, int32_t priority, void* pEvent)
    {
        if (!AbortSubTaskInline(FieldAt<void*>(this, 0x08), pPed, priority, pEvent))
        {
            return false;
        }
        Core::Hook::CallMethod<void>(0x00ABCAA0, this, pPed);
        return true;
    }

    void* __thiscall CTaskComplexMoveAboutInjured::CreateNextSubTask(void* pPed)
    {
        int32_t subType = CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3);

        if (subType == 0xCD)
        {
            float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
            CTaskVec4 threatPos{ pPedPos[0], pPedPos[1], pPedPos[2], 0.0f };
            if (void* pThreat = FieldAt<void*>(this, 0x14))
            {
                float* pTPos = GetEntityPosPtr(pThreat);
                threatPos.x = pTPos[0];
                threatPos.y = pTPos[1];
                threatPos.z = pTPos[2];
                threatPos.w = pTPos[3];
            }

            void* pNew = TaskPoolAlloc();
            if (!pNew)
            {
                return nullptr;
            }
            return Core::Hook::CallMethod<void*>(
                0x00CB5510, pNew, 0, &threatPos, 0, 1,
                PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30),
                Core::StaticRef<float>(0x00DCB2A4), 1);
        }

        if (subType == 0xCB || (subType == 0x40C && FieldAt<void*>(pPed, 0xD78) == nullptr))
        {
            void* pThreat = FieldAt<void*>(this, 0x14);
            if (pThreat)
            {
                uint32_t t = (FieldAt<uint32_t>(pThreat, 0x28) >> 6) & 0x0Fu;
                if (t == 2 || t == 3)
                {
                    void* pFlee = TaskPoolAlloc();
                    if (!pFlee)
                    {
                        return nullptr;
                    }
                    return Core::Hook::CallMethod<void*>(
                        0x00AA8600, pFlee, pThreat, 0,
                        Core::StaticRef<float>(0x00D90200),
                        Core::StaticRef<uint32_t>(0x00D90204),
                        Core::StaticRef<uint32_t>(0x00D90208),
                        Core::StaticRef<float>(0x00D9020C),
                        0);
                }
            }
            FieldAt<float>(this, 0x18) = Core::StaticRef<float>(0x00DAFA18);
            void* pStand = TaskPoolAlloc();
            if (!pStand)
            {
                return nullptr;
            }
            return Core::Hook::CallMethod<void*>(
                0x00A1D730, pStand, 3000, 0, 0, Core::StaticRef<float>(0x00D5829C));
        }

        if (subType == 0x38D || subType == 0x40C)
        {
            FieldAt<float>(this, 0x18) = Core::StaticRef<float>(0x00DAFA18);
            void* pStand = TaskPoolAlloc();
            if (!pStand)
            {
                return nullptr;
            }
            return Core::Hook::CallMethod<void*>(
                0x00A1D730, pStand, 3000, 0, 0, Core::StaticRef<float>(0x00D5829C));
        }

        return nullptr;
    }

    void* __thiscall CTaskComplexMoveAboutInjured::CreateFirstSubTask(void* pPed)
    {
        FieldAt<int32_t>(this, 0x1C) = FieldAt<int32_t>(pPed, 0xBA4);
        int32_t moveSet = (Core::GameCRT::Rand() >= 0x3FFF) ? 0x40 : 0x3F;
        FieldAt<int32_t>(pPed, 0xBA4) = moveSet;

        void* pTask = TaskPoolAlloc();
        if (pTask)
        {
            pTask = Core::Hook::CallMethod<void*>(0x00C737B0, pTask, 5, 0x65, 1);
        }

        float r = static_cast<float>(Core::GameCRT::Rand()) * Core::StaticRef<float>(0x00EBE17C);
        FieldAt<float>(this, 0x18) = r * Core::StaticRef<float>(0x00D7E2BC) + Core::StaticRef<float>(0x00D7817C);
        return pTask;
    }

    void* __thiscall CTaskComplexMoveAboutInjured::ControlSubTask(void* pPed)
    {
        Core::Hook::CallMethod<void>(0x0089D030, pPed, 0);
        if (CallVMethod<void*>(FieldAt<void*>(pPed, 0x224), 5, pPed) != nullptr)
        {
            FieldAt<float>(this, 0x18) = Core::StaticRef<float>(0x00DCC5D0);
        }

        float timer = FieldAt<float>(this, 0x18);
        if (timer > 0.0f)
        {
            timer -= GameTimeStep();
            FieldAt<float>(this, 0x18) = timer;
            if (timer <= 0.0f)
            {
                if (AbortSubTaskInline(FieldAt<void*>(this, 0x08), pPed, 2, nullptr))
                {
                    Core::Hook::CallMethod<void>(0x00ABCAA0, this, pPed);
                    return nullptr;
                }
            }
        }
        return FieldAt<void*>(this, 0x08);
    }

    // =========================================================================
    // CTaskComplexClimbLadder (vt = 0x00DCB194)
    // =========================================================================

    void* __thiscall CTaskComplexClimbLadder::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00CADA50, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexClimbLadder::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00CAD950, pNew, FieldAt<int32_t>(this, 0x7C));
    }

    int32_t __thiscall CTaskComplexClimbLadder::GetTaskType()
    {
        return 287; // 0x11F
    }

    bool __thiscall CTaskComplexClimbLadder::MakeAbortable(void* pPed, int32_t priority, void* pEvent)
    {
        if (pEvent && CallVMethod<int32_t>(pEvent, 1) == 0x42)
        {
            return false;
        }
        Core::Hook::CallMethod<void>(0x00CADA60, this, pPed);
        void* pSub = FieldAt<void*>(this, 0x08);
        if (pSub && !AbortSubTaskInline(pSub, pPed, priority, pEvent))
        {
            return false;
        }
        return true;
    }

    void* __thiscall CTaskComplexClimbLadder::CreateNextSubTask(void* pPed)
    {
        if ((FieldAt<uint32_t>(this, 0x0C) >> 1) & 1u)
        {
            Core::Hook::CallMethod<void>(0x00CADA60, this, pPed);
            return nullptr;
        }

        void* pSub = FieldAt<void*>(this, 0x08);
        int32_t subType = CallVMethod<int32_t>(pSub, 3);
        if (subType == 0x11D)
        {
            void* pInner = FieldAt<void*>(pSub, 0x14);
            subType = pInner ? CallVMethod<int32_t>(pInner, 3) : 0xC8;
        }

        switch (subType)
        {
        case 0xCB:
            return Core::Hook::CallMethod<void*>(0x00CAFDB0, this, 0x516, pPed);

        case 0x120:
        {
            int32_t dismount = FieldAt<int32_t>(FieldAt<void*>(this, 0x08), 0x1C);
            if (dismount == 2)
            {
                Core::Hook::CallMethod<void>(
                    0x0089D110, pPed, FieldAt<float>(this, 0x70) + Core::StaticRef<float>(0x00EBDFF0));
            }
            return Core::Hook::CallMethod<void*>(0x00CAFDB0, this, 0x516, pPed);
        }

        case 0x191:
        {
            if (FieldAt<uint8_t>(this, 0x78) != 0)
            {
                Core::Hook::CallMethod<void>(0x00BC98D0, FieldAt<void*>(pPed, 0xA90), 0);
            }
            int32_t mode = FieldAt<int32_t>(this, 0x14);
            if (mode == 1 || mode == 4)
            {
                return Core::Hook::CallMethod<void*>(0x00CAFDB0, this, 0x120, pPed);
            }
            return Core::Hook::CallMethod<void*>(0x00CAFDB0, this, 0x516, pPed);
        }

        case 0x386:
        {
            Core::Hook::CallMethod<void>(0x00CADA80, this, pPed);
            if (FieldAt<int32_t>(this, 0x14) == 1)
            {
                return Core::Hook::CallMethod<void*>(0x00CAFDB0, this, 0x120, pPed);
            }
            return Core::Hook::CallMethod<void*>(0x00CAFDB0, this, 0x191, pPed);
        }

        case 0x387:
        case 0x3AE:
            return Core::Hook::CallMethod<void*>(0x00CAFDB0, this, 0x3A6, pPed);

        case 0x3A6:
            return Core::Hook::CallMethod<void*>(0x00CAFDB0, this, 0x386, pPed);

        default:
            Core::Hook::CallMethod<void>(0x00CADA60, this, pPed);
            return nullptr;
        }
    }

    void* __thiscall CTaskComplexClimbLadder::CreateFirstSubTask(void* pPed)
    {
        if (Core::StaticRef<uint8_t>(0x01716811) == 0)
        {
            Core::StaticRef<uint8_t>(0x01716811) = 1;
        }

        void* pLadder = FieldAt<void*>(this, 0x90);
        if (!pLadder)
        {
            pLadder = Core::Hook::Call<void*>(
                0x00CAFB20, pPed, PtrAt<int32_t>(this, 0x94), FieldAt<int32_t>(this, 0x7C) != 0 ? 1u : 0u);
            if (!pLadder)
            {
                return Core::Hook::CallMethod<void*>(0x00CAFDB0, this, 0xCB, pPed);
            }
        }

        if (!Core::Hook::Call<bool>(
                0x00CB0C00, pLadder, FieldAt<int32_t>(this, 0x94),
                PtrAt<CTaskVec4>(this, 0x20), PtrAt<CTaskVec4>(this, 0x30), PtrAt<void>(this, 0x74)))
        {
            return Core::Hook::CallMethod<void*>(0x00CAFDB0, this, 0xCB, pPed);
        }

        float pedZ = FieldAt<float>(FieldAt<void*>(pPed, 0x20), 0x38);
        float topZ = FieldAt<float>(this, 0x38);
        float one = Core::StaticRef<float>(0x00D50398);
        if ((topZ - pedZ) > one)
        {
            return Core::Hook::CallMethod<void*>(0x00CAFDB0, this, 0xCB, pPed);
        }

        float feetZ = pedZ - one;
        float distBottom = std::fabs(feetZ - FieldAt<float>(this, 0x28));
        float distTop = std::fabs(feetZ - topZ);

        if (distTop > distBottom)
        {
            FieldAt<int32_t>(this, 0x14) = 4;
            FieldAt<uint8_t>(this, 0x76) = 0;
        }
        else
        {
            FieldAt<int32_t>(this, 0x14) = 1;
            FieldAt<uint8_t>(this, 0x76) = 1;
        }

        if (!Core::Hook::Call<bool>(
                0x00CAE680, pPed, pLadder, FieldAt<int32_t>(this, 0x94),
                PtrAt<CTaskVec4>(this, 0x20), PtrAt<CTaskVec4>(this, 0x30), PtrAt<CTaskVec4>(this, 0x40),
                PtrAt<float>(this, 0x70), FieldAt<int32_t>(this, 0x14), PtrAt<CTaskVec4>(this, 0x50), 1))
        {
            return Core::Hook::CallMethod<void*>(0x00CAFDB0, this, 0xCB, pPed);
        }

        return Core::Hook::CallMethod<void*>(0x00CAFDB0, this, 0x3AE, pPed);
    }

    void* __thiscall CTaskComplexClimbLadder::ControlSubTask(void* pPed)
    {
        FieldAt<float>(this, 0x98) += GameTimeStep();
        if ((FieldAt<uint32_t>(this, 0x0C) >> 1) & 1u)
        {
            Core::Hook::CallMethod<void>(0x00CADA60, this, pPed);
            return nullptr;
        }

        FieldAt<uint32_t>(FieldAt<void*>(pPed, 0x224), 0x28C) = GameTimeMs();

        void* pSub = FieldAt<void*>(this, 0x08);
        int32_t subType = CallVMethod<int32_t>(pSub, 3);
        if (subType == 0x11D)
        {
            void* pInner = FieldAt<void*>(pSub, 0x14);
            if (!pInner)
            {
                return pSub;
            }
            subType = CallVMethod<int32_t>(pInner, 3);
        }

        if (subType == 0x386)
        {
            if (Core::StaticRef<int32_t>(0x010F8044) >= 2)
            {
                FieldAt<uint32_t>(FieldAt<void*>(pPed, 0xA90), 0x50) |= 0x100u;
            }
            return FieldAt<void*>(this, 0x08);
        }

        if (subType == 0x120)
        {
            int32_t mode = FieldAt<int32_t>(this, 0x7C);
            if (mode != 0)
            {
                int32_t climbCmd = 2;
                if (FieldAt<uint8_t>(this, 0x76) != 0)
                {
                    climbCmd = (mode < 2) ? 1 : 3;
                }
                else if (mode == 2)
                {
                    climbCmd = 4;
                }
                else if (mode == 3)
                {
                    climbCmd = 5;
                }
                FieldAt<int32_t>(FieldAt<void*>(this, 0x08), 0x20) = climbCmd;
            }
            return FieldAt<void*>(this, 0x08);
        }

        if (subType == 0x3AE)
        {
            void* pMove = Core::Hook::CallMethod<void*>(0x00A1D940, FieldAt<void*>(this, 0x08), pPed);
            if (pMove)
            {
                if (Core::Hook::CallMethod<int32_t>(0x009F0FD0, pMove) == 2
                    && MakeTaskAbortableWrapper(FieldAt<void*>(this, 0x08), pPed, 1, nullptr))
                {
                    return Core::Hook::CallMethod<void*>(0x00CAFDB0, this, 0x387, pPed);
                }

                if (FieldAt<uint8_t>(this, 0x77) == 0
                    && ((FieldAt<uint32_t>(pMove, 0xD8) >> 9) & 1u) != 0)
                {
                    void* pRoute = FieldAt<void*>(pMove, 0x70);
                    if (pRoute && FieldAt<int32_t>(pRoute, 0x00) > 0)
                    {
                        float dx = FieldAt<float>(pRoute, 0x10) - FieldAt<float>(this, 0x40);
                        float dy = FieldAt<float>(pRoute, 0x14) - FieldAt<float>(this, 0x44);
                        float dz = FieldAt<float>(pRoute, 0x18) - FieldAt<float>(this, 0x48);
                        if (dx * dx + dy * dy + dz * dz > Core::StaticRef<float>(0x00D8523C)
                            && MakeTaskAbortableWrapper(FieldAt<void*>(this, 0x08), pPed, 1, nullptr))
                        {
                            FieldAt<uint8_t>(this, 0x77) = 1;
                            return Core::Hook::CallMethod<void*>(0x00CAFDB0, this, 0x387, pPed);
                        }
                    }
                }
            }
        }
        else if (subType != 0x387)
        {
            return FieldAt<void*>(this, 0x08);
        }

        if (FieldAt<int32_t>(FieldAt<void*>(pPed, 0x224), 0x264) >= Core::StaticRef<int32_t>(0x00D81C68))
        {
            alignas(16) uint8_t eventBuf[0x20] = {};
            int32_t myType = CallVMethod<int32_t>(this, 3);
            Core::Hook::CallMethod<void>(0x0091A1A0, eventBuf, myType);
            Core::Hook::CallMethod<void>(0x00AA80D0, PtrAt<void>(FieldAt<void*>(pPed, 0x224), 0x84), eventBuf, 0, 1);
            void* pOut = FieldAt<void*>(this, 0x08);
            Core::Hook::CallMethod<void>(0x0091A1E0, eventBuf);
            return pOut;
        }

        FieldAt<uint32_t>(FieldAt<void*>(pPed, 0xA90), 0x50) |= 0x100u;
        Core::Hook::CallMethod<void>(0x0089D030, pPed, 1);

        double ladderH = static_cast<double>(FieldAt<float>(this, 0x70));
        float dirX = Core::StaticRef<float>(0x00EBDED0) - static_cast<float>(std::sin(ladderH));
        float dirY = static_cast<float>(std::cos(ladderH));

        int32_t climbDir = FieldAt<int32_t>(this, 0x14);
        CTaskVec4 targetPos{};
        if (climbDir == 1)
        {
            targetPos.x = FieldAt<float>(this, 0x40) + dirX;
            targetPos.y = FieldAt<float>(this, 0x44) + dirY;
        }
        else
        {
            targetPos.x = FieldAt<float>(this, 0x40) - dirX;
            targetPos.y = FieldAt<float>(this, 0x44) - dirY;
        }
        targetPos.z = FieldAt<float>(this, 0x48);

        bool shouldAbort = false;
        if (climbDir == 4)
        {
            float dz = std::fabs(FieldAt<float>(this, 0x48) - FieldAt<float>(FieldAt<void*>(pPed, 0x20), 0x38));
            if (dz > Core::StaticRef<float>(0x00EBDFB4))
            {
                shouldAbort = true;
            }
        }

        float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
        float relX = pPedPos[0] - FieldAt<float>(this, 0x40);
        float relY = pPedPos[1] - FieldAt<float>(this, 0x44);
        float relZ = pPedPos[2] - FieldAt<float>(this, 0x48);

        if (climbDir == 1)
        {
            void* pGround = FieldAt<void*>(pPed, 0xAC0);
            if (pGround && Core::Hook::CallMethod<bool>(0x004E0460, pGround))
            {
                int16_t modelIdx = FieldAt<int16_t>(pGround, 0x2E);
                if (modelIdx >= 0)
                {
                    void* pModelInfo = (&Core::StaticRef<void*>(0x015F73B0))[modelIdx];
                    if ((FieldAt<uint32_t>(pModelInfo, 0x40) & 0x80000u) == 0
                        && relZ > Core::StaticRef<float>(0x00DCE03C)
                        && (relX * relX + relY * relY) < Core::StaticRef<float>(0x00D50398))
                    {
                        shouldAbort = true;
                    }
                }
            }
        }

        Core::Hook::CallMethod<void>(0x0089D130, pPed, &targetPos);

        if (FieldAt<uint8_t>(pPed, 0x218) == 0 && FieldAt<uint8_t>(pPed, 0x219) != 0)
        {
            void* pPad = Core::Hook::CallMethod<void*>(0x009BE5D0, pPed);
            if (pPad && pPad != reinterpret_cast<void*>(0x01102D20))
            {
                if (FieldAt<int32_t>(this, 0x14) != 3
                    && FieldAt<float>(this, 0x98) > Core::StaticRef<float>(0x00DCB144))
                {
                    if (Core::Hook::CallMethod<bool>(0x00426780, PtrAt<void>(pPad, 0x26C8)))
                    {
                        shouldAbort = true;
                    }
                    else
                    {
                        float* pNow = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
                        float hToLadder = Core::Hook::Call<float>(
                            0x00A4E320,
                            pNow[0] - FieldAt<float>(this, 0x40),
                            pNow[1] - FieldAt<float>(this, 0x44),
                            0.0f, 0.0f) - Core::StaticRef<float>(0x00EBDFF0);
                        float desiredH = Core::Hook::Call<float>(0x00A4E400, hToLadder);

                        float sx = static_cast<float>(Core::Hook::Call<int32_t>(
                            0x00834730, Core::Hook::CallMethod<int32_t>(0x00839030, pPad)));
                        float sy = Core::StaticRef<float>(0x00EBDED0) - static_cast<float>(Core::Hook::Call<int32_t>(
                            0x00834730, Core::Hook::CallMethod<int32_t>(0x00839060, pPad)));

                        float stickAng = static_cast<float>(std::atan2(
                            static_cast<double>(Core::StaticRef<float>(0x00EBDED0) - sx),
                            static_cast<double>(sy))) + Core::StaticRef<float>(0x011DC540);
                        float stickMag = std::sqrt(sx * sx + sy * sy) * Core::StaticRef<float>(0x00D503CC);

                        float pi = Core::StaticRef<float>(0x00EBDFF0);
                        float twoPi = Core::StaticRef<float>(0x00EBDEE4);
                        if (stickAng > desiredH + pi) stickAng -= twoPi;
                        else if (stickAng < desiredH - pi) stickAng += twoPi;

                        if (stickMag > Core::StaticRef<float>(0x00DCB148)
                            && Core::Hook::Call<float>(0x00424C00, stickAng - desiredH)
                               > Core::StaticRef<float>(0x00EBE478))
                        {
                            shouldAbort = true;
                        }
                    }
                }

                if (FieldAt<int32_t>(this, 0x14) == 3)
                {
                    bool btnA = (static_cast<uint8_t>(FieldAt<uint8_t>(pPad, 0x26CE) ^ FieldAt<uint8_t>(pPad, 0x26CC)) > 0x7Fu
                        && static_cast<uint8_t>(FieldAt<uint8_t>(pPad, 0x26CF) ^ FieldAt<uint8_t>(pPad, 0x26CC)) <= 0x7Fu);
                    bool btnB = (static_cast<uint8_t>(FieldAt<uint8_t>(pPad, 0x26BE) ^ FieldAt<uint8_t>(pPad, 0x26BC)) > 0x7Fu
                        && static_cast<uint8_t>(FieldAt<uint8_t>(pPad, 0x26BF) ^ FieldAt<uint8_t>(pPad, 0x26BC)) <= 0x7Fu);
                    if (btnA || btnB)
                    {
                        shouldAbort = true;
                    }
                }
            }
        }

        if (shouldAbort && MakeTaskAbortableWrapper(this, pPed, 1, nullptr))
        {
            Core::Hook::CallMethod<void>(0x00CADA60, this, pPed);
            return nullptr;
        }

        return FieldAt<void*>(this, 0x08);
    }

    // =========================================================================
    // CTaskComplexClimbLadderFully (vt = 0x00DCB1EC)
    // =========================================================================

    void* __thiscall CTaskComplexClimbLadderFully::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00CADB60, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexClimbLadderFully::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00CADB40, pNew, FieldAt<int32_t>(this, 0x14));
    }

    int32_t __thiscall CTaskComplexClimbLadderFully::GetTaskType()
    {
        return 289; // 0x121
    }

    void* __thiscall CTaskComplexClimbLadderFully::CreateNextSubTask(void* pPed)
    {
        return Core::Hook::CallMethod<void*>(0x00CB0300, this, 0x516, pPed);
    }

    void* __thiscall CTaskComplexClimbLadderFully::CreateFirstSubTask(void* pPed)
    {
        int32_t outIdx = 0;
        void* pLadder = Core::Hook::Call<void*>(0x00CAFB20, pPed, &outIdx, 1u);
        return Core::Hook::CallMethod<void*>(0x00CB0300, this, pLadder ? 0x11F : 0xCB, pPed);
    }

    // =========================================================================
    // CTaskComplexMoveAvoidOtherPedWhileWandering (vt = 0x00DCC7E4)
    // =========================================================================

    void* __thiscall CTaskComplexMoveAvoidOtherPedWhileWandering::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00CC01E0, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexMoveAvoidOtherPedWhileWandering::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        pNew = Core::Hook::CallMethod<void*>(
            0x00CC0130, pNew, FieldAt<void*>(this, 0x20), PtrAt<CTaskVec4>(this, 0x40), FieldAt<float>(this, 0x18));
        if (FieldAt<uint8_t>(this, 0x88) & 4u)
        {
            FieldAt<uint8_t>(pNew, 0x88) |= 4u;
        }
        return pNew;
    }

    int32_t __thiscall CTaskComplexMoveAvoidOtherPedWhileWandering::GetTaskType()
    {
        return 917; // 0x395
    }

    bool __thiscall CTaskComplexMoveAvoidOtherPedWhileWandering::MakeAbortable(void* pPed, int32_t priority, void* pEvent)
    {
        if (!AbortSubTaskInline(FieldAt<void*>(this, 0x08), pPed, priority, pEvent))
        {
            return false;
        }
        Core::Hook::CallMethod<void>(0x00CC0210, this, pPed);
        return true;
    }

    void* __thiscall CTaskComplexMoveAvoidOtherPedWhileWandering::CreateNextSubTask(void* pPed)
    {
        if (FieldAt<void*>(this, 0x20) == nullptr)
        {
            return nullptr;
        }

        int32_t subType = CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3);
        if (subType == 0x386)
        {
            return CallVMethod<void*>(this, 19, pPed);
        }
        if (subType == 0x384)
        {
            Core::Hook::CallMethod<void>(0x00CC0210, this, pPed);
            FieldAt<uint8_t>(this, 0x88) &= ~8u;
            return nullptr;
        }
        if (subType == 0x11A)
        {
            if (FieldAt<uint8_t>(this, 0x88) & 0x20u)
            {
                return nullptr;
            }
            bool ok = Core::Hook::CallMethod<bool>(0x00CC0A30, this, pPed);
            FieldAt<uint8_t>(this, 0x89) = ok ? 1 : 0;
            if (!ok)
            {
                FieldAt<uint8_t>(this, 0x88) &= ~8u;
                return nullptr;
            }
            return Core::Hook::CallMethod<void*>(0x00CC0FB0, this, pPed, 0x386);
        }
        return nullptr;
    }

    void* __thiscall CTaskComplexMoveAvoidOtherPedWhileWandering::CreateFirstSubTask(void* pPed)
    {
        FieldAt<uint8_t>(this, 0x88) &= ~8u;
        if (FieldAt<void*>(this, 0x20) == nullptr)
        {
            FieldAt<uint8_t>(this, 0x88) |= 0x20u;
            return Core::Hook::CallMethod<void*>(0x00CC0FB0, this, pPed, 0x11A);
        }

        FieldAt<CTaskVec4>(this, 0x30) = FieldAt<CTaskVec4>(FieldAt<void*>(pPed, 0x20), 0x30);

        if (Core::Hook::CallMethod<bool>(0x008B8740, this, pPed))
        {
            FieldAt<uint8_t>(this, 0x88) = static_cast<uint8_t>((FieldAt<uint8_t>(this, 0x88) & ~0x20u) | 0x18u);
            return Core::Hook::CallMethod<void*>(0x00CC0FB0, this, pPed, 0x11A);
        }

        FieldAt<uint8_t>(this, 0x88) &= ~8u;
        if (!Core::Hook::CallMethod<bool>(0x00CC0A30, this, pPed))
        {
            Core::Hook::CallMethod<void>(0x00CC0210, this, pPed);
            FieldAt<uint8_t>(this, 0x88) |= 0x20u;
            return Core::Hook::CallMethod<void*>(0x00CC0FB0, this, pPed, 0x11A);
        }

        void* pTask = Core::Hook::CallMethod<void*>(0x00CC0FB0, this, pPed, 0x384);
        FieldAt<uint32_t>(this, 0x7C) = GameTimeMs();
        FieldAt<uint32_t>(this, 0x80) = 2000;
        FieldAt<uint8_t>(this, 0x84) = 1;
        return pTask;
    }

    void* __thiscall CTaskComplexMoveAvoidOtherPedWhileWandering::ControlSubTask(void* pPed)
    {
        if (FieldAt<void*>(this, 0x20) == nullptr)
        {
            if (AbortSubTaskInline(FieldAt<void*>(this, 0x08), pPed, 1, nullptr))
            {
                Core::Hook::CallMethod<void>(0x00CC0210, this, pPed);
                return nullptr;
            }
        }

        if (FieldAt<uint8_t>(this, 0x88) & 2u)
        {
            if (AbortSubTaskInline(FieldAt<void*>(this, 0x08), pPed, 1, nullptr))
            {
                return nullptr;
            }
        }

        if (FieldAt<uint8_t>(this, 0x78) == 0)
        {
            FieldAt<uint32_t>(this, 0x70) = GameTimeMs();
            FieldAt<uint32_t>(this, 0x74) = 200;
            FieldAt<uint8_t>(this, 0x78) = 1;
        }

        Core::Hook::CallMethod<void>(0x00CC02F0, this, pPed);

        if (CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0x11A)
        {
            return FieldAt<void*>(this, 0x08);
        }

        if (FieldAt<int32_t>(FieldAt<void*>(pPed, 0x224), 0x264) > Core::StaticRef<int32_t>(0x00D81C68))
        {
            Core::Hook::CallMethod<void>(0x00CC0210, this, pPed);
            return Core::Hook::CallMethod<void*>(0x00CC0FB0, this, pPed, 0x11A);
        }

        void* pOther = FieldAt<void*>(this, 0x20);
        float dz = std::fabs(
            FieldAt<float>(FieldAt<void*>(pPed, 0x20), 0x38)
            - FieldAt<float>(FieldAt<void*>(pOther, 0x20), 0x38));
        if (dz > Core::StaticRef<float>(0x00DCD0EC)
            && MakeTaskAbortableWrapper(FieldAt<void*>(this, 0x08), pPed, 1, nullptr))
        {
            Core::Hook::CallMethod<void>(0x00CC0210, this, pPed);
            return nullptr;
        }

        float* pPedPos = PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x30);
        float* pOtherPos = PtrAt<float>(FieldAt<void*>(pOther, 0x20), 0x30);
        float dx = pPedPos[0] - pOtherPos[0];
        float dy = pPedPos[1] - pOtherPos[1];
        float dist2DSq = dx * dx + dy * dy;

        void* pOtherMove = Core::Hook::CallMethod<void*>(
            0x009E5730, PtrAt<void>(FieldAt<void*>(pOther, 0x224), 0x44));
        if (pOtherMove && IsTaskTimerExpired(PtrAt<void>(this, 0x7C)) && CallVMethod<bool>(pOtherMove, 10))
        {
            uint32_t& guard = Core::StaticRef<uint32_t>(0x017168B4);
            if ((guard & 1u) == 0)
            {
                guard |= 1u;
                Core::StaticRef<float>(0x017168B0) = static_cast<float>(std::cos(Core::StaticRef<double>(0x00DCAF38)));
            }

            float dot = Core::Hook::Call<float>(
                0x00458850,
                PtrAt<float>(FieldAt<void*>(pPed, 0x20), 0x10),
                PtrAt<float>(FieldAt<void*>(FieldAt<void*>(this, 0x20), 0x20), 0x10));
            if (dot >= Core::StaticRef<float>(0x017168B0))
            {
                CTaskVec4 pedVel{};
                CallVMethod<CTaskVec4*>(pPed, 59, &pedVel);
                pedVel.z = 0.0f;

                CTaskVec4 otherVel{};
                CallVMethod<CTaskVec4*>(FieldAt<void*>(this, 0x20), 59, &otherVel);
                otherVel.z = 0.0f;

                float otherSpeed = std::sqrt(otherVel.x * otherVel.x + otherVel.y * otherVel.y)
                    + Core::StaticRef<float>(0x00D50964);
                float pedSpeed = std::sqrt(pedVel.x * pedVel.x + pedVel.y * pedVel.y + pedVel.z * pedVel.z);
                if (otherSpeed >= pedSpeed
                    && dist2DSq > Core::StaticRef<float>(0x00D50398)
                    && MakeTaskAbortableWrapper(FieldAt<void*>(this, 0x08), pPed, 1, nullptr))
                {
                    Core::Hook::CallMethod<void>(0x00CC0210, this, pPed);
                    return nullptr;
                }
            }
        }

        uint32_t& guard = Core::StaticRef<uint32_t>(0x017168B4);
        if ((guard & 2u) == 0)
        {
            guard |= 2u;
            float r = Core::StaticRef<float>(0x00D8B128) + Core::StaticRef<float>(0x00D50398);
            Core::StaticRef<float>(0x017168AC) = r * r;
        }
        if (dist2DSq > Core::StaticRef<float>(0x017168AC))
        {
            Core::Hook::CallMethod<void>(0x00CC0210, this, pPed);
            return nullptr;
        }

        if (IsTaskTimerExpired(PtrAt<void>(this, 0x70)))
        {
            FieldAt<uint32_t>(this, 0x70) = GameTimeMs();
            FieldAt<uint32_t>(this, 0x74) = 200;
            FieldAt<uint8_t>(this, 0x78) = 1;

            if (Core::Hook::CallMethod<bool>(0x008B8740, this, pPed))
            {
                FieldAt<uint8_t>(this, 0x88) |= 0x18u;
                return Core::Hook::CallMethod<void*>(0x00CC0FB0, this, pPed, 0x11A);
            }

            bool ok = Core::Hook::CallMethod<bool>(0x00CC0A30, this, pPed);
            FieldAt<uint8_t>(this, 0x89) = ok ? 1 : 0;
            if (ok && CallVMethod<int32_t>(FieldAt<void*>(this, 0x08), 3) == 0x384)
            {
                void* pSub = FieldAt<void*>(this, 0x08);
                CallVMethod<void>(PtrAt<void>(pSub, 0x14), 9, pPed, PtrAt<CTaskVec4>(this, 0x50), 0);
                return FieldAt<void*>(this, 0x08);
            }

            if (MakeTaskAbortableWrapper(FieldAt<void*>(this, 0x08), pPed, 1, nullptr))
            {
                Core::Hook::CallMethod<void>(0x00CC0210, this, pPed);
                return nullptr;
            }
        }

        return FieldAt<void*>(this, 0x08);
    }

    // =========================================================================
    // CTaskComplexShockingEventGoto (vt = 0x00DCD154)
    // =========================================================================

    void* __thiscall CTaskComplexShockingEventGoto::ScalarDeletingDtor(uint8_t flags)
    {
        Core::Hook::CallMethod<void>(0x00CC4820, this);
        if (flags & 1)
        {
            TaskPoolFree(this);
        }
        return this;
    }

    void* __thiscall CTaskComplexShockingEventGoto::Clone()
    {
        void* pNew = TaskPoolAlloc();
        if (!pNew)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00CC47E0, pNew, PtrAt<void>(this, 0x20));
    }

    int32_t __thiscall CTaskComplexShockingEventGoto::GetTaskType()
    {
        return 323; // 0x143
    }

    bool __thiscall CTaskComplexShockingEventGoto::MakeAbortable(void* pPed, int32_t priority, void* pEvent)
    {
        if (!AbortSubTaskInline(FieldAt<void*>(this, 0x08), pPed, priority, pEvent))
        {
            return false;
        }
        Core::Hook::CallMethod<void>(0x00CC4720, this, pPed);
        return true;
    }

    void* __thiscall CTaskComplexShockingEventGoto::CreateNextSubTask(void* pPed)
    {
        Core::Hook::CallMethod<void>(0x00CC4720, this, pPed);
        return nullptr;
    }

    void* __thiscall CTaskComplexShockingEventGoto::CreateFirstSubTask(void* pPed)
    {
        Core::Hook::CallMethod<void>(
            0x00A5AA70, PtrAt<void>(pPed, 0x580), "SURPRISED", 0, 0, 0, -1, 0, 0, 1.0f, 0, 0);

        uint32_t evType = FieldAt<uint32_t>(this, 0x20);
        uint32_t minSec = Core::Hook::Call<uint32_t>(0x00985A40, evType) / 1000u;
        uint32_t maxSec = Core::Hook::Call<uint32_t>(0x00985A60, evType) / 1000u;
        int32_t r = Core::GameCRT::Rand() & 0xFFFF;
        int32_t delta = static_cast<int32_t>(
            static_cast<float>(r) * Core::StaticRef<float>(0x00EBE1D8) * static_cast<float>(static_cast<int32_t>(maxSec - minSec)));
        int32_t durMs = (delta + static_cast<int32_t>(minSec)) * 1000;
        FieldAt<int32_t>(this, 0x70) = durMs;

        CTaskVec4 evPos{};
        Core::Hook::CallMethod<void>(0x009851E0, PtrAt<void>(this, 0x20), &evPos);

        FieldAt<uint32_t>(this, 0x74) = GameTimeMs();
        FieldAt<int32_t>(this, 0x78) = FieldAt<int32_t>(this, 0x70);
        FieldAt<uint8_t>(this, 0x7C) = 1;

        void* pCrowd = TaskPoolAlloc();
        if (pCrowd)
        {
            pCrowd = Core::Hook::CallMethod<void*>(
                0x00A0B850, pCrowd, &evPos, FieldAt<float>(this, 0x80), Core::StaticRef<float>(0x00F34D08));
        }

        void* pSec = TaskPoolAlloc();
        if (pSec)
        {
            pSec = Core::Hook::CallMethod<void*>(
                0x0097F590, pSec, 0, Core::StaticRef<float>(0x00EBE144), 0, 0, 0, 0x14);
        }

        void* pCtrl = TaskPoolAlloc();
        if (!pCtrl)
        {
            return nullptr;
        }
        return Core::Hook::CallMethod<void*>(0x00A1D830, pCtrl, pCrowd, pSec, 0, 0.0f);
    }

    void* __thiscall CTaskComplexShockingEventGoto::ControlSubTask(void* pPed)
    {
        bool expired = false;
        if (FieldAt<uint8_t>(this, 0x7C) != 0)
        {
            if (FieldAt<uint8_t>(this, 0x7D) != 0)
            {
                FieldAt<uint32_t>(this, 0x74) = GameTimeMs();
                FieldAt<uint8_t>(this, 0x7D) = 0;
            }
            if (static_cast<int32_t>(FieldAt<uint32_t>(this, 0x74) + FieldAt<uint32_t>(this, 0x78))
                <= static_cast<int32_t>(GameTimeMs()))
            {
                expired = true;
            }
        }

        bool valid = !expired;
        if (valid)
        {
            uint8_t hasEnt = FieldAt<uint8_t>(this, 0x46);
            void* pEnt = FieldAt<void*>(this, 0x48);
            if (hasEnt != 0)
            {
                valid = (pEnt != nullptr);
            }
            else if (pEnt != nullptr)
            {
                valid = false;
            }
            else
            {
                float x = FieldAt<float>(this, 0x30);
                float y = FieldAt<float>(this, 0x34);
                float z = FieldAt<float>(this, 0x38);
                valid = (x * x + y * y + z * z) > Core::StaticRef<float>(0x00DCE034);
            }
        }

        if (!valid || !Core::Hook::CallMethod<bool>(0x00CC46A0, this, pPed))
        {
            if (AbortSubTaskInline(FieldAt<void*>(this, 0x08), pPed, 1, nullptr))
            {
                Core::Hook::CallMethod<void>(0x00CC4720, this, pPed);
                return nullptr;
            }
        }

        Core::Hook::CallMethod<void>(0x0089E010, pPed, "SURPRISED", Core::StaticRef<float>(0x00DCE034), 0, 0);
        return FieldAt<void*>(this, 0x08);
    }

    // =========================================================================
    // Hook Installation (All 46 classes in 03_move_nav, deduplicated)
    // =========================================================================

    void InstallTasksMoveNavHooks()
    {
        // Note:
        // - Universal base / already-hooked / ICF-folded trivial stubs are intentionally NOT re-hooked:
        //   0x00401210, 0x004388B0..0x00438910, 0x00448370, 0x00454350, 0x004D7030, 0x00550FF0,
        //   0x0055A850, 0x005765B0, 0x005FDCD0, 0x006619B0, 0x00707920, 0x00720F80, 0x0074BEB0,
        //   0x0088FEB0, 0x008B8740, 0x008F6FD0, 0x00919B60, 0x009D6A60, 0x00A1E350, 0x00A1E860,
        //   0x00A28760..0x00A28870, 0x00A97EA0, 0x00AB2D60, 0x00AB8090, 0x00B781A0, 0x00B83E70,
        //   0x00CFAEE0.
        // - Functions relying on LTCG custom register callees or unprovided external vtable symbols are skipped:
        //   * 0x0044B300 (CTaskComplexMedicWandering::slot[0] -> sub_44B340 unknown/LTCG ABI)
        //   * 0x00448840 (CTaskComplexMedicWandering::Clone -> sub_44B2A0 takes `this` in ESI)
        //   * 0x0044B3B0 (CTaskComplexMedicWandering::CreateFirstSubTask -> sub_44BC40 uses EAX/ECX)
        //   * 0x0044B400 (CTaskComplexMedicWandering::CreateNextSubTask -> sub_448E40 ESI/EDI, sub_44BC40 EAX/ECX)
        //   * 0x0044B7E0 (CTaskComplexMedicWandering::ControlSubTask -> sub_449A50 EAX, sub_449940 ESI, sub_44BC40 EAX/ECX)
        //   * 0x0044C530 (CTaskComplexWanderCriminal::Clone -> sub_44C4D0 uses ESI/AL)
        //   * 0x00458870 (CTaskComplexWanderCop::Clone -> sub_4589E0 uses ESI/AL/CL)
        //   * 0x00A657C0 (CTaskComplexFollowLeaderInFormation::CreateFirstSubTask -> external CTaskSimpleDoNothing vtable)
        //   * 0x00AB4E10 (CTaskComplexJump::MakeAbortable -> sub_AB4120 relies on LTCG DL register)

        // 1. CTaskComplexClimbLadder
        Core::Hook::Install(0x00CB03D0, &CTaskComplexClimbLadder::ScalarDeletingDtor);
        Core::Hook::Install(0x00CAFA70, &CTaskComplexClimbLadder::Clone);
        Core::Hook::Install(0x004D3470, &CTaskComplexClimbLadder::GetTaskType);
        Core::Hook::Install(0x00CAE440, &CTaskComplexClimbLadder::MakeAbortable);
        Core::Hook::Install(0x00CB0400, &CTaskComplexClimbLadder::CreateNextSubTask);
        Core::Hook::Install(0x00CB1F50, &CTaskComplexClimbLadder::CreateFirstSubTask);
        Core::Hook::Install(0x00CB05F0, &CTaskComplexClimbLadder::ControlSubTask);

        // 2. CTaskComplexClimbLadderFully
        Core::Hook::Install(0x00CB0ED0, &CTaskComplexClimbLadderFully::ScalarDeletingDtor);
        Core::Hook::Install(0x00CAFAA0, &CTaskComplexClimbLadderFully::Clone);
        Core::Hook::Install(0x004D3540, &CTaskComplexClimbLadderFully::GetTaskType);
        Core::Hook::Install(0x00CB0F00, &CTaskComplexClimbLadderFully::CreateNextSubTask);
        Core::Hook::Install(0x00CB0F20, &CTaskComplexClimbLadderFully::CreateFirstSubTask);

        // 3. CTaskComplexEvasiveStep
        Core::Hook::Install(0x00AAC2F0, &CTaskComplexEvasiveStep::ScalarDeletingDtor);
        Core::Hook::Install(0x00AAB640, &CTaskComplexEvasiveStep::Clone);
        Core::Hook::Install(0x00AAA850, &CTaskComplexEvasiveStep::GetTaskType);
        Core::Hook::Install(0x00AAAC40, &CTaskComplexEvasiveStep::MakeAbortable);
        Core::Hook::Install(0x00AAB810, &CTaskComplexEvasiveStep::CreateNextSubTask);
        Core::Hook::Install(0x00AAB850, &CTaskComplexEvasiveStep::CreateFirstSubTask);
        Core::Hook::Install(0x00AABDA0, &CTaskComplexEvasiveStep::ControlSubTask);

        // 4. CTaskComplexFollowLeaderAnyMeans
        Core::Hook::Install(0x00A65D10, &CTaskComplexFollowLeaderAnyMeans::ScalarDeletingDtor);
        Core::Hook::Install(0x00A649E0, &CTaskComplexFollowLeaderAnyMeans::Clone);
        Core::Hook::Install(0x00A63A90, &CTaskComplexFollowLeaderAnyMeans::GetTaskType);
        Core::Hook::Install(0x00A64230, &CTaskComplexFollowLeaderAnyMeans::MakeAbortable);
        Core::Hook::Install(0x00A65F70, &CTaskComplexFollowLeaderAnyMeans::CreateNextSubTask);
        Core::Hook::Install(0x00A66020, &CTaskComplexFollowLeaderAnyMeans::CreateFirstSubTask);
        Core::Hook::Install(0x00A64C60, &CTaskComplexFollowLeaderAnyMeans::ControlSubTask);

        // 5. CTaskComplexFollowLeaderInFormation
        Core::Hook::Install(0x00A65670, &CTaskComplexFollowLeaderInFormation::ScalarDeletingDtor);
        Core::Hook::Install(0x00A649B0, &CTaskComplexFollowLeaderInFormation::Clone);
        Core::Hook::Install(0x00A63A20, &CTaskComplexFollowLeaderInFormation::GetTaskType);
        Core::Hook::Install(0x00A656A0, &CTaskComplexFollowLeaderInFormation::CreateNextSubTask);
        Core::Hook::Install(0x00A658B0, &CTaskComplexFollowLeaderInFormation::ControlSubTask);

        // 6. CTaskComplexFollowPatrolRoute
        Core::Hook::Install(0x00A1AEC0, &CTaskComplexFollowPatrolRoute::ScalarDeletingDtor);
        Core::Hook::Install(0x00A1A1F0, &CTaskComplexFollowPatrolRoute::Clone);
        Core::Hook::Install(0x00A196F0, &CTaskComplexFollowPatrolRoute::GetTaskType);
        Core::Hook::Install(0x00A10150, &CTaskComplexFollowPatrolRoute::MakeAbortable);
        Core::Hook::Install(0x00A16A60, &CTaskComplexFollowPatrolRoute::CreateNextSubTask);
        Core::Hook::Install(0x00A16B40, &CTaskComplexFollowPatrolRoute::CreateFirstSubTask);
        Core::Hook::Install(0x00A0B0C0, &CTaskComplexFollowPatrolRoute::ControlSubTask);

        // 7. CTaskComplexFollowPedFootsteps
        Core::Hook::Install(0x00A66040, &CTaskComplexFollowPedFootsteps::ScalarDeletingDtor);
        Core::Hook::Install(0x00A65640, &CTaskComplexFollowPedFootsteps::Clone);
        Core::Hook::Install(0x00A652C0, &CTaskComplexFollowPedFootsteps::GetTaskType);
        Core::Hook::Install(0x00A63B50, &CTaskComplexFollowPedFootsteps::CreateNextSubTask);
        Core::Hook::Install(0x00A63CA0, &CTaskComplexFollowPedFootsteps::CreateFirstSubTask);
        Core::Hook::Install(0x00A643F0, &CTaskComplexFollowPedFootsteps::ControlSubTask);
        Core::Hook::Install(0x00A652D0, &CTaskComplexFollowPedFootsteps::CreateSubTask);

        // 8. CTaskComplexGoToAttractor
        Core::Hook::Install(0x00A19210, &CTaskComplexGoToAttractor::ScalarDeletingDtor);
        Core::Hook::Install(0x00A13190, &CTaskComplexGoToAttractor::Clone);
        Core::Hook::Install(0x00A0AE60, &CTaskComplexGoToAttractor::GetTaskType);
        Core::Hook::Install(0x00A0AE80, &CTaskComplexGoToAttractor::CreateNextSubTask);
        Core::Hook::Install(0x00A16200, &CTaskComplexGoToAttractor::CreateFirstSubTask);

        // 9. CTaskComplexGoToPointAnyMeans
        Core::Hook::Install(0x00A19240, &CTaskComplexGoToPointAnyMeans::ScalarDeletingDtor);
        Core::Hook::Install(0x00A131D0, &CTaskComplexGoToPointAnyMeans::Clone);
        Core::Hook::Install(0x00A0AF20, &CTaskComplexGoToPointAnyMeans::GetTaskType);
        Core::Hook::Install(0x00A19270, &CTaskComplexGoToPointAnyMeans::CreateNextSubTask);
        Core::Hook::Install(0x00A19460, &CTaskComplexGoToPointAnyMeans::CreateFirstSubTask);
        Core::Hook::Install(0x00A194F0, &CTaskComplexGoToPointAnyMeans::ControlSubTask);

        // 10. CTaskComplexJump
        Core::Hook::Install(0x00AB7250, &CTaskComplexJump::ScalarDeletingDtor);
        Core::Hook::Install(0x00AB6020, &CTaskComplexJump::Clone);
        Core::Hook::Install(0x004CF7A0, &CTaskComplexJump::GetTaskType);
        Core::Hook::Install(0x00AB7280, &CTaskComplexJump::CreateNextSubTask);
        Core::Hook::Install(0x00AB7610, &CTaskComplexJump::CreateFirstSubTask);
        Core::Hook::Install(0x00AB7690, &CTaskComplexJump::ControlSubTask);

        // 11. CTaskComplexMedicWandering
        Core::Hook::Install(0x00448860, &CTaskComplexMedicWandering::GetTaskType);

        // 12. CTaskComplexMoveAboutInjured
        Core::Hook::Install(0x00AC13D0, &CTaskComplexMoveAboutInjured::ScalarDeletingDtor);
        Core::Hook::Install(0x00ABE170, &CTaskComplexMoveAboutInjured::Clone);
        Core::Hook::Install(0x00ABCA60, &CTaskComplexMoveAboutInjured::GetTaskType);
        Core::Hook::Install(0x00ABDD10, &CTaskComplexMoveAboutInjured::MakeAbortable);
        Core::Hook::Install(0x00ABFE20, &CTaskComplexMoveAboutInjured::CreateNextSubTask);
        Core::Hook::Install(0x00AC0050, &CTaskComplexMoveAboutInjured::CreateFirstSubTask);
        Core::Hook::Install(0x00ABDD60, &CTaskComplexMoveAboutInjured::ControlSubTask);

        // 13. CTaskComplexMoveAvoidOtherPedWhileWandering
        Core::Hook::Install(0x00CC1570, &CTaskComplexMoveAvoidOtherPedWhileWandering::ScalarDeletingDtor);
        Core::Hook::Install(0x00CC0F50, &CTaskComplexMoveAvoidOtherPedWhileWandering::Clone);
        Core::Hook::Install(0x00CC01D0, &CTaskComplexMoveAvoidOtherPedWhileWandering::GetTaskType);
        Core::Hook::Install(0x00CC0520, &CTaskComplexMoveAvoidOtherPedWhileWandering::MakeAbortable);
        Core::Hook::Install(0x00CC15A0, &CTaskComplexMoveAvoidOtherPedWhileWandering::CreateNextSubTask);
        Core::Hook::Install(0x00CC1640, &CTaskComplexMoveAvoidOtherPedWhileWandering::CreateFirstSubTask);
        Core::Hook::Install(0x00CC1130, &CTaskComplexMoveAvoidOtherPedWhileWandering::ControlSubTask);

        // 14. CTaskComplexMoveBeInFormation
        Core::Hook::Install(0x00A19A00, &CTaskComplexMoveBeInFormation::ScalarDeletingDtor);
        Core::Hook::Install(0x00A186C0, &CTaskComplexMoveBeInFormation::Clone);
        Core::Hook::Install(0x00A11CC0, &CTaskComplexMoveBeInFormation::GetTaskType);
        Core::Hook::Install(0x00A19A80, &CTaskComplexMoveBeInFormation::CreateNextSubTask);
        Core::Hook::Install(0x00A19A30, &CTaskComplexMoveBeInFormation::CreateFirstSubTask);
        Core::Hook::Install(0x00A19C10, &CTaskComplexMoveBeInFormation::ControlSubTask);

        // 15. CTaskComplexMoveBetweenPointsScenario
        Core::Hook::Install(0x008FE4C0, &CTaskComplexMoveBetweenPointsScenario::ScalarDeletingDtor);
        Core::Hook::Install(0x008FAB90, &CTaskComplexMoveBetweenPointsScenario::Clone);
        Core::Hook::Install(0x004D4B10, &CTaskComplexMoveBetweenPointsScenario::GetTaskType);
        Core::Hook::Install(0x008F7240, &CTaskComplexMoveBetweenPointsScenario::MakeAbortable);
        Core::Hook::Install(0x008F57C0, &CTaskComplexMoveBetweenPointsScenario::GetMoveBlendRatio);
        Core::Hook::Install(0x008F88D0, &CTaskComplexMoveBetweenPointsScenario::CreateTaskInfo);
        Core::Hook::Install(0x008FAC40, &CTaskComplexMoveBetweenPointsScenario::CreateNextSubTask);
        Core::Hook::Install(0x008FABC0, &CTaskComplexMoveBetweenPointsScenario::CreateFirstSubTask);
        Core::Hook::Install(0x008FACF0, &CTaskComplexMoveBetweenPointsScenario::ControlSubTask);

        // 16. CTaskComplexMoveCrossRoadAtTrafficLights
        Core::Hook::Install(0x00A19040, &CTaskComplexMoveCrossRoadAtTrafficLights::ScalarDeletingDtor);
        Core::Hook::Install(0x00A13110, &CTaskComplexMoveCrossRoadAtTrafficLights::Clone);
        Core::Hook::Install(0x00A0AD20, &CTaskComplexMoveCrossRoadAtTrafficLights::GetTaskType);
        Core::Hook::Install(0x00A19070, &CTaskComplexMoveCrossRoadAtTrafficLights::CreateNextSubTask);
        Core::Hook::Install(0x00A15E80, &CTaskComplexMoveCrossRoadAtTrafficLights::CreateFirstSubTask);
        Core::Hook::Install(0x00A0F9D0, &CTaskComplexMoveCrossRoadAtTrafficLights::ControlSubTask);

        // 17. CTaskComplexMoveCrowdAroundLocation
        Core::Hook::Install(0x00A19DA0, &CTaskComplexMoveCrowdAroundLocation::ScalarDeletingDtor);
        Core::Hook::Install(0x00A13470, &CTaskComplexMoveCrowdAroundLocation::Clone);
        Core::Hook::Install(0x00A0B8D0, &CTaskComplexMoveCrowdAroundLocation::GetTaskType);
        Core::Hook::Install(0x00A19E80, &CTaskComplexMoveCrowdAroundLocation::CreateNextSubTask);
        Core::Hook::Install(0x00A19DD0, &CTaskComplexMoveCrowdAroundLocation::CreateFirstSubTask);
        Core::Hook::Install(0x00A18180, &CTaskComplexMoveCrowdAroundLocation::ControlSubTask);

        // 18. CTaskComplexMoveFollowPointRoute
        Core::Hook::Install(0x00A1A2C0, &CTaskComplexMoveFollowPointRoute::ScalarDeletingDtor);
        Core::Hook::Install(0x00A1A720, &CTaskComplexMoveFollowPointRoute::Clone);
        Core::Hook::Install(0x00A18B80, &CTaskComplexMoveFollowPointRoute::GetTaskType);
        Core::Hook::Install(0x00A0E770, &CTaskComplexMoveFollowPointRoute::MakeAbortable);
        Core::Hook::Install(0x00A14B70, &CTaskComplexMoveFollowPointRoute::CreateNextSubTask);
        Core::Hook::Install(0x00A14C20, &CTaskComplexMoveFollowPointRoute::CreateFirstSubTask);
        Core::Hook::Install(0x00A0E950, &CTaskComplexMoveFollowPointRoute::ControlSubTask);
        Core::Hook::Install(0x00A18B90, &CTaskComplexMoveFollowPointRoute::GetRoutePoint);

        // 19. CTaskComplexMoveSequence
        Core::Hook::Install(0x00A260C0, &CTaskComplexMoveSequence::ScalarDeletingDtor);
        Core::Hook::Install(0x00A21DA0, &CTaskComplexMoveSequence::Clone);
        Core::Hook::Install(0x004D3400, &CTaskComplexMoveSequence::GetTaskType);
        Core::Hook::Install(0x00A20FB0, &CTaskComplexMoveSequence::CreateNextSubTask);
        Core::Hook::Install(0x00A20FD0, &CTaskComplexMoveSequence::CreateFirstSubTask);

        // 20. CTaskComplexMoveWander
        Core::Hook::Install(0x00A1A380, &CTaskComplexMoveWander::ScalarDeletingDtor);
        Core::Hook::Install(0x00A13090, &CTaskComplexMoveWander::Clone);
        Core::Hook::Install(0x00A0EB90, &CTaskComplexMoveWander::GetTaskType);
        Core::Hook::Install(0x00A0EC60, &CTaskComplexMoveWander::MakeAbortable);
        Core::Hook::Install(0x00A1A940, &CTaskComplexMoveWander::CreateNextSubTask);
        Core::Hook::Install(0x00A1A790, &CTaskComplexMoveWander::CreateFirstSubTask);
        Core::Hook::Install(0x00A1A9F0, &CTaskComplexMoveWander::ControlSubTask);

        // 21. CTaskComplexShockingEventGoto
        Core::Hook::Install(0x00CC5ED0, &CTaskComplexShockingEventGoto::ScalarDeletingDtor);
        Core::Hook::Install(0x00CC50A0, &CTaskComplexShockingEventGoto::Clone);
        Core::Hook::Install(0x004D4360, &CTaskComplexShockingEventGoto::GetTaskType);
        // Already hooked in TasksCombatArrest.cpp:5597 (CTaskComplexShockingEventFlee::MakeAbortable_Impl)
        // Core::Hook::Install(0x00CC4B80, &CTaskComplexShockingEventGoto::MakeAbortable);
        Core::Hook::Install(0x00CC47D0, &CTaskComplexShockingEventGoto::CreateNextSubTask);
        Core::Hook::Install(0x00CC54C0, &CTaskComplexShockingEventGoto::CreateFirstSubTask);
        Core::Hook::Install(0x00CC4BD0, &CTaskComplexShockingEventGoto::ControlSubTask);

        // 22. CTaskComplexTurnToFaceEntityOrCoord
        Core::Hook::Install(0x00A19650, &CTaskComplexTurnToFaceEntityOrCoord::ScalarDeletingDtor);
        Core::Hook::Install(0x00A13230, &CTaskComplexTurnToFaceEntityOrCoord::Clone);
        Core::Hook::Install(0x00A0B030, &CTaskComplexTurnToFaceEntityOrCoord::GetTaskType);
        Core::Hook::Install(0x00A16630, &CTaskComplexTurnToFaceEntityOrCoord::CreateFirstSubTask);
        Core::Hook::Install(0x00A166B0, &CTaskComplexTurnToFaceEntityOrCoord::ControlSubTask);

        // 23. CTaskComplexUseClimbOnRoute (slot[19] 0x009F5660 shared with UseDropDownOnRoute)
        Core::Hook::Install(0x009F5DF0, &CTaskComplexUseClimbOnRoute::ScalarDeletingDtor);
        Core::Hook::Install(0x009F39A0, &CTaskComplexUseClimbOnRoute::Clone);
        Core::Hook::Install(0x009F1160, &CTaskComplexUseClimbOnRoute::GetTaskType);
        Core::Hook::Install(0x009F5730, &CTaskComplexUseClimbOnRoute::CreateNextSubTask);
        Core::Hook::Install(0x009F5660, &CTaskComplexUseClimbOnRoute::CreateFirstSubTask);
        Core::Hook::Install(0x009F30F0, &CTaskComplexUseClimbOnRoute::ControlSubTask);

        // 24. CTaskComplexUseDropDownOnRoute
        Core::Hook::Install(0x009F5E20, &CTaskComplexUseDropDownOnRoute::ScalarDeletingDtor);
        Core::Hook::Install(0x009F39F0, &CTaskComplexUseDropDownOnRoute::Clone);
        Core::Hook::Install(0x009F1270, &CTaskComplexUseDropDownOnRoute::GetTaskType);
        Core::Hook::Install(0x009F5770, &CTaskComplexUseDropDownOnRoute::CreateNextSubTask);
        Core::Hook::Install(0x009F3250, &CTaskComplexUseDropDownOnRoute::ControlSubTask);

        // 25. CTaskComplexUseLadderOnRoute
        Core::Hook::Install(0x009F5E50, &CTaskComplexUseLadderOnRoute::ScalarDeletingDtor);
        Core::Hook::Install(0x009F3A40, &CTaskComplexUseLadderOnRoute::Clone);
        Core::Hook::Install(0x009F1330, &CTaskComplexUseLadderOnRoute::GetTaskType);
        Core::Hook::Install(0x009F59C0, &CTaskComplexUseLadderOnRoute::CreateNextSubTask);
        Core::Hook::Install(0x009F58F0, &CTaskComplexUseLadderOnRoute::CreateFirstSubTask);
        Core::Hook::Install(0x009F34C0, &CTaskComplexUseLadderOnRoute::ControlSubTask);

        // 26. CTaskComplexWander (shared slots installed ONCE for all Wander subclasses)
        Core::Hook::Install(0x00A18CF0, &CTaskComplexWander::ScalarDeletingDtor);
        // Already hooked in TasksCombatArrest.cpp:5559..5563 (CTaskComplexWanderFlee)
        // Core::Hook::Install(0x00438A10, &CTaskComplexWander::GetTaskType);
        // Core::Hook::Install(0x00A0EED0, &CTaskComplexWander::MakeAbortable);
        // Core::Hook::Install(0x00A0AA80, &CTaskComplexWander::GetSlot6);
        // Core::Hook::Install(0x00A18EC0, &CTaskComplexWander::CreateNextSubTask);
        // Core::Hook::Install(0x00A18DA0, &CTaskComplexWander::CreateFirstSubTask);
        Core::Hook::Install(0x00A15690, &CTaskComplexWander::ControlSubTask);

        // 27. CTaskComplexWanderCop
        Core::Hook::Install(0x00458980, &CTaskComplexWanderCop::ScalarDeletingDtor);
        Core::Hook::Install(0x00458B00, &CTaskComplexWanderCop::CreateNextSubTask);
        Core::Hook::Install(0x00458A80, &CTaskComplexWanderCop::CreateFirstSubTask);
        Core::Hook::Install(0x00458B80, &CTaskComplexWanderCop::ControlSubTask);
        Core::Hook::Install(0x00458BC0, &CTaskComplexWanderCop::ScanForStuff);

        // 28. CTaskComplexWanderCriminal
        Core::Hook::Install(0x0044C580, &CTaskComplexWanderCriminal::ScalarDeletingDtor);
        Core::Hook::Install(0x0044C570, &CTaskComplexWanderCriminal::GetWanderType);
        Core::Hook::Install(0x00458EA0, &CTaskComplexWanderCriminal::ScanForStuff);

        // 29. CTaskComplexWanderMedic
        Core::Hook::Install(0x004489E0, &CTaskComplexWanderMedic::ScalarDeletingDtor);
        Core::Hook::Install(0x00448970, &CTaskComplexWanderMedic::Clone);
        Core::Hook::Install(0x004489D0, &CTaskComplexWanderMedic::GetWanderType);

        // 30. CTaskComplexWanderStandard
        Core::Hook::Install(0x00438AC0, &CTaskComplexWanderStandard::ScalarDeletingDtor);
        Core::Hook::Install(0x00438A60, &CTaskComplexWanderStandard::Clone);

        // 31. CTaskComplexWanderingScenario (slots[21/22] shared with MoveBetweenPointsScenario)
        Core::Hook::Install(0x008FE430, &CTaskComplexWanderingScenario::ScalarDeletingDtor);
        Core::Hook::Install(0x008F9FE0, &CTaskComplexWanderingScenario::Clone);
        Core::Hook::Install(0x004D4A30, &CTaskComplexWanderingScenario::GetTaskType);
        Core::Hook::Install(0x008FB260, &CTaskComplexWanderingScenario::CreateTaskInfo);
        Core::Hook::Install(0x008FA010, &CTaskComplexWanderingScenario::CreateFirstSubTask);
        Core::Hook::Install(0x008F57A0, &CTaskComplexWanderingScenario::ControlSubTask);
        // Already hooked in TasksVehicleDrive.cpp:5543..5544 (CTaskComplexSeatedScenario)
        // Core::Hook::Install(0x008F52D0, &CTaskComplexWanderingScenario::GetScenarioProp);
        // Core::Hook::Install(0x008F5340, &CTaskComplexWanderingScenario::GetScenarioAnimData);

        // 32. CTaskSimpleJumpInAir
        Core::Hook::Install(0x00AB7990, &CTaskSimpleJumpInAir::ScalarDeletingDtor);
        Core::Hook::Install(0x00AB6090, &CTaskSimpleJumpInAir::Clone);
        Core::Hook::Install(0x004D1EC0, &CTaskSimpleJumpInAir::GetTaskType);
        Core::Hook::Install(0x00AB46F0, &CTaskSimpleJumpInAir::MakeAbortable);
        Core::Hook::Install(0x00AB4770, &CTaskSimpleJumpInAir::ProcessPhysics);
        Core::Hook::Install(0x00AB7190, &CTaskSimpleJumpInAir::ProcessPed);
        Core::Hook::Install(0x00AB41C0, &CTaskSimpleJumpInAir::CanAbortForMovement);

        // 33. CTaskSimpleJumpLand
        Core::Hook::Install(0x00AB79C0, &CTaskSimpleJumpLand::ScalarDeletingDtor);
        Core::Hook::Install(0x00AB60F0, &CTaskSimpleJumpLand::Clone);
        Core::Hook::Install(0x004D1D70, &CTaskSimpleJumpLand::GetTaskType);
        Core::Hook::Install(0x00AB4B30, &CTaskSimpleJumpLand::MakeAbortable);
        Core::Hook::Install(0x00AB4B70, &CTaskSimpleJumpLand::ProcessPed);
        Core::Hook::Install(0x00AB4CB0, &CTaskSimpleJumpLand::CanAbortForMovement);

        // 34. CTaskSimpleMoveBase (slot[17] 0x00A135A0 shared with GoToPoint/OnRoute/TrackingEntity)
        Core::Hook::Install(0x00A18770, &CTaskSimpleMoveBase::ScalarDeletingDtor);
        Core::Hook::Install(0x00A135A0, &CTaskSimpleMoveBase::ProcessPed);

        // 35. CTaskSimpleMoveGoToPoint (slots[5/20/21] shared with GoToPointOnRoute)
        Core::Hook::Install(0x00A187A0, &CTaskSimpleMoveGoToPoint::ScalarDeletingDtor);
        Core::Hook::Install(0x00A185A0, &CTaskSimpleMoveGoToPoint::Clone);
        Core::Hook::Install(0x00A0A030, &CTaskSimpleMoveGoToPoint::GetTaskType);
        Core::Hook::Install(0x00A0C4B0, &CTaskSimpleMoveGoToPoint::MakeAbortable);
        Core::Hook::Install(0x00A13990, &CTaskSimpleMoveGoToPoint::ProcessMove);
        // Already hooked in InteriorPortal.cpp:1255 (CPortalInst::GetBoxMinPtr_Impl)
        // Core::Hook::Install(0x00A0A070, &CTaskSimpleMoveGoToPoint::GetTargetPtr);
        Core::Hook::Install(0x00A0D570, &CTaskSimpleMoveGoToPoint::UpdateMoveBlendRatio);
        Core::Hook::Install(0x00A0D5D0, &CTaskSimpleMoveGoToPoint::UpdateTargetHeading);

        // 36. CTaskSimpleMoveGoToPointOnRoute
        Core::Hook::Install(0x00A187D0, &CTaskSimpleMoveGoToPointOnRoute::ScalarDeletingDtor);
        Core::Hook::Install(0x00A18620, &CTaskSimpleMoveGoToPointOnRoute::Clone);
        Core::Hook::Install(0x00A0A2A0, &CTaskSimpleMoveGoToPointOnRoute::GetTaskType);
        Core::Hook::Install(0x00A0D740, &CTaskSimpleMoveGoToPointOnRoute::UpdateMoveBlendRatio);
        Core::Hook::Install(0x00A0D9C0, &CTaskSimpleMoveGoToPointOnRoute::UpdateTargetHeading);

        // 37. CTaskSimpleMoveInAir (slot[5] 0x009AE3C0 shared with MoveNone & MoveSwim)
        Core::Hook::Install(0x009B39D0, &CTaskSimpleMoveInAir::ScalarDeletingDtor);
        Core::Hook::Install(0x009B1350, &CTaskSimpleMoveInAir::Clone);
        Core::Hook::Install(0x004D3700, &CTaskSimpleMoveInAir::GetTaskType);
        // Already hooked in TasksCombatArrest.cpp:5752 (CTaskSimpleSetCharCombatDecisionMaker::MakeAbortable_Impl)
        // Core::Hook::Install(0x009AE3C0, &CTaskSimpleMoveInAir::MakeAbortable);

        // 38. CTaskSimpleMoveNone
        Core::Hook::Install(0x00A18710, &CTaskSimpleMoveNone::ScalarDeletingDtor);
        Core::Hook::Install(0x00A13520, &CTaskSimpleMoveNone::Clone);
        Core::Hook::Install(0x00A09E30, &CTaskSimpleMoveNone::GetTaskType);

        // 39. CTaskSimpleMovePathfindProblem
        Core::Hook::Install(0x00A18740, &CTaskSimpleMovePathfindProblem::ScalarDeletingDtor);
        Core::Hook::Install(0x00A13550, &CTaskSimpleMovePathfindProblem::Clone);
        Core::Hook::Install(0x004D3690, &CTaskSimpleMovePathfindProblem::GetTaskType);

        // 40. CTaskSimpleMovePlayer
        Core::Hook::Install(0x009B5470, &CTaskSimpleMovePlayer::ScalarDeletingDtor);
        Core::Hook::Install(0x009B1460, &CTaskSimpleMovePlayer::Clone);
        Core::Hook::Install(0x009AE480, &CTaskSimpleMovePlayer::MakeAbortable);
        Core::Hook::Install(0x009B7110, &CTaskSimpleMovePlayer::ProcessPed);

        // 41. CTaskSimpleMoveSlideToCoord
        Core::Hook::Install(0x00A19970, &CTaskSimpleMoveSlideToCoord::ScalarDeletingDtor);
        Core::Hook::Install(0x00A13390, &CTaskSimpleMoveSlideToCoord::Clone);
        Core::Hook::Install(0x00A0B380, &CTaskSimpleMoveSlideToCoord::GetTaskType);
        Core::Hook::Install(0x00A10830, &CTaskSimpleMoveSlideToCoord::MakeAbortable);
        Core::Hook::Install(0x00A10B80, &CTaskSimpleMoveSlideToCoord::ProcessPhysics);
        Core::Hook::Install(0x00A10840, &CTaskSimpleMoveSlideToCoord::ProcessPed);

        // 42. CTaskSimpleMoveStandStill (slots[5/17] shared with MovePathfindProblem & MoveWaitForNavMeshSpecialActionEvent)
        Core::Hook::Install(0x00A24FF0, &CTaskSimpleMoveStandStill::ScalarDeletingDtor);
        Core::Hook::Install(0x00A21A50, &CTaskSimpleMoveStandStill::Clone);
        Core::Hook::Install(0x00A1D700, &CTaskSimpleMoveStandStill::GetTaskType);
        Core::Hook::Install(0x009F1040, &CTaskSimpleMoveStandStill::MakeAbortable);
        Core::Hook::Install(0x00A1FBF0, &CTaskSimpleMoveStandStill::ProcessPed);

        // 43. CTaskSimpleMoveSwim
        Core::Hook::Install(0x009B5420, &CTaskSimpleMoveSwim::ScalarDeletingDtor);
        Core::Hook::Install(0x009B1440, &CTaskSimpleMoveSwim::Clone);
        Core::Hook::Install(0x009AE360, &CTaskSimpleMoveSwim::GetTaskType);
        Core::Hook::Install(0x009B5450, &CTaskSimpleMoveSwim::ProcessPhysics);
        Core::Hook::Install(0x009B2440, &CTaskSimpleMoveSwim::ProcessPed);
        Core::Hook::Install(0x009AE370, &CTaskSimpleMoveSwim::GetTarget);

        // 44. CTaskSimpleMoveTrackingEntity
        Core::Hook::Install(0x00A18800, &CTaskSimpleMoveTrackingEntity::ScalarDeletingDtor);
        Core::Hook::Install(0x00A18680, &CTaskSimpleMoveTrackingEntity::Clone);
        Core::Hook::Install(0x00A0A2E0, &CTaskSimpleMoveTrackingEntity::GetTaskType);
        Core::Hook::Install(0x00A0A300, &CTaskSimpleMoveTrackingEntity::MakeAbortable);
        Core::Hook::Install(0x00A0DA90, &CTaskSimpleMoveTrackingEntity::ProcessMove);
        Core::Hook::Install(0x00A0A2F0, &CTaskSimpleMoveTrackingEntity::GetTargetPtr);

        // 45. CTaskSimpleMoveWaitForNavMeshSpecialActionEvent
        Core::Hook::Install(0x009F5DC0, &CTaskSimpleMoveWaitForNavMeshSpecialActionEvent::ScalarDeletingDtor);
        Core::Hook::Install(0x009F3960, &CTaskSimpleMoveWaitForNavMeshSpecialActionEvent::Clone);
        Core::Hook::Install(0x009F1030, &CTaskSimpleMoveWaitForNavMeshSpecialActionEvent::GetTaskType);

        // 46. CTaskSimplePathfindProblem (slot[6] 0x009F0A20 shared with MovePathfindProblem/StandStill/WaitForNavMesh)
        Core::Hook::Install(0x009F5AD0, &CTaskSimplePathfindProblem::ScalarDeletingDtor);
        Core::Hook::Install(0x009F3920, &CTaskSimplePathfindProblem::Clone);
        Core::Hook::Install(0x004D31A0, &CTaskSimplePathfindProblem::GetTaskType);
        Core::Hook::Install(0x009F09F0, &CTaskSimplePathfindProblem::MakeAbortable);
        Core::Hook::Install(0x009F0A20, &CTaskSimplePathfindProblem::GetSlot6);
        Core::Hook::Install(0x00A1FCC0, &CTaskSimplePathfindProblem::ProcessPed);
    }
}
