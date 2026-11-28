#pragma once

#include <cstdint>

class CPed;
class CEvent;
class CMatrix;
class CTaskMoveInterface;

// ============================================================================
// CTask (VTable: 0x00D87224, Size: 0x14, 17 vtable slots)
// ============================================================================
class CTask {
public:
    CTask*   m_pParentTask; // +0x04
    CTask*   m_pSubTask;    // +0x08
    uint32_t m_nFlags;      // +0x0C (bits 0..2: task state flags; bit 1 cleared & bit 2 set in 0x00A286C0)
    void*    m_pAnimPlayer; // +0x10 (CAnimPlayer* / anim blend association)

public:
    // --- VTable Slots (0x00D87224) ---
    virtual ~CTask();                                                                       // slot[0]  (+0x00) -> 0x00A28C90
    virtual CTask* Clone() const;                                                           // slot[1]  (+0x04) -> 0x00401210 (__purecall)
    virtual bool IsSimpleTask() const;                                                      // slot[2]  (+0x08) -> 0x004D7030
    virtual int32_t GetTaskType() const;                                                    // slot[3]  (+0x0C) -> 0x00401210 (__purecall)
    virtual void StopTimer(const CEvent* pEvent);                                           // slot[4]  (+0x10) -> 0x00550FF0 (nullsub_2)
    virtual bool MakeAbortable(CPed* pPed, int32_t priority, const CEvent* pEvent);         // slot[5]  (+0x14) -> 0x00401210 (__purecall)
    virtual void VFunc06();                                                                 // slot[6]  (+0x18) -> 0x004388B0
    virtual void VFunc07();                                                                 // slot[7]  (+0x1C) -> 0x00A1E350
    virtual void VFunc08();                                                                 // slot[8]  (+0x20) -> 0x00401210 (__purecall)
    virtual bool VFunc09() const;                                                           // slot[9]  (+0x24) -> 0x005FDCD0
    virtual bool VFunc10() const;                                                           // slot[10] (+0x28) -> 0x005FDCD0
    virtual void* VFunc11();                                                                // slot[11] (+0x2C) -> 0x0055A850
    virtual CTaskMoveInterface* GetMoveInterface();                                         // slot[12] (+0x30) -> 0x0055A850
    virtual void VFunc13();                                                                 // slot[13] (+0x34) -> 0x00401210 (__purecall)
    virtual void* VFunc14();                                                                // slot[14] (+0x38) -> 0x0055A850
    virtual CTask* FindSubTaskByType(int32_t taskType);                                     // slot[15] (+0x3C) -> 0x005765B0
    virtual CTask* FindParentTaskByType(int32_t taskType);                                  // slot[16] (+0x40) -> 0x00A287D0

public:
    // --- Lifecycle & Hook Implementations ---
    CTask* Constructor();                                                                   // 0x00A286A0
    void Destructor();                                                                      // 0x00A288D0
    CTask* ScalarDeletingDestructor(uint8_t flags);                                         // 0x00A28C90

    uint32_t MarkFinished();                                                                // 0x00A286C0
    CTask* FindParentTaskByType_Impl(int32_t taskType);                                     // 0x00A287D0

    void StopAnim(float fBlendDelta);                                                       // 0x00A28710
    void StopAnimDefault();                                                                 // 0x00A28750
    bool StartAnim(CPed* pPed, int32_t animGroupId, int32_t animId, float fBlendDelta, int32_t callbackFlags); // 0x00A28910
    bool StartAnimAtMatrix(CPed* pPed, int32_t animGroupId, int32_t animId, float fBlendDelta, const CMatrix* pMatrix, int32_t callbackFlags); // 0x00A28960

    // --- Static Helpers & Pool ---
    static int32_t __cdecl ResetStatics();                                                  // 0x00A286D0 / 0x00A28900
    static CTask* __cdecl FinishAnimCB(void* pAnimPlayer, CTask* pTask);                    // 0x00A28700
    static void* __cdecl InitPool();                                                        // 0x00A28C50

    static void*& ms_pTaskPool();                                                           // 0x0164B01C
    static void InjectHooks();
};

VALIDATE_SIZE(CTask, 0x14);
VALIDATE_OFFSET(CTask, m_pParentTask, 0x04);
VALIDATE_OFFSET(CTask, m_pSubTask,    0x08);
VALIDATE_OFFSET(CTask, m_nFlags,      0x0C);
VALIDATE_OFFSET(CTask, m_pAnimPlayer, 0x10);

// ============================================================================
// CTaskSimple (VTable: 0x00D8726C, Size: 0x14, 20 vtable slots)
// ============================================================================
class CTaskSimple : public CTask {
public:
    // --- VTable Overrides & New Slots (0x00D8726C) ---
    ~CTaskSimple() override;                                                                // slot[0]  (+0x00) -> 0x00A28CC0
    bool IsSimpleTask() const override;                                                     // slot[2]  (+0x08) -> 0x00707920
    void VFunc08() override;                                                                // slot[8]  (+0x20) -> 0x00550FF0 (nullsub_2)
    void VFunc13() override;                                                                // slot[13] (+0x34) -> 0x00720F80

    virtual bool ProcessPed(CPed* pPed);                                                    // slot[17] (+0x44) -> 0x00401210 (__purecall)
    virtual bool SetPedPosition(CPed* pPed);                                                // slot[18] (+0x48) -> 0x006619B0
    virtual bool VFunc19(CPed* pPed);                                                       // slot[19] (+0x4C) -> 0x006619B0

public:
    // --- Lifecycle & Hook Implementations ---
    CTaskSimple* Constructor();                                                             // 0x00A28AD0
    void Destructor();                                                                      // 0x00A28AE0
    CTaskSimple* ScalarDeletingDestructor(uint8_t flags);                                   // 0x00A28CC0
};

VALIDATE_SIZE(CTaskSimple, 0x14);

// ============================================================================
// CTaskComplex (VTable: 0x00D872C4, Size: 0x14, 21 vtable slots)
// ============================================================================
class CTaskComplex : public CTask {
public:
    // --- VTable Overrides & New Slots (0x00D872C4) ---
    ~CTaskComplex() override;                                                               // slot[0]  (+0x00) -> 0x00A28CF0
    bool IsSimpleTask() const override;                                                     // slot[2]  (+0x08) -> 0x005FDCD0
    bool MakeAbortable(CPed* pPed, int32_t priority, const CEvent* pEvent) override;        // slot[5]  (+0x14) -> 0x00448370
    void VFunc06() override;                                                                // slot[6]  (+0x18) -> 0x004388C0
    void VFunc07() override;                                                                // slot[7]  (+0x1C) -> 0x00438910
    void VFunc08() override;                                                                // slot[8]  (+0x20) -> 0x004388D0
    void VFunc13() override;                                                                // slot[13] (+0x34) -> 0x004388F0
    CTask* FindSubTaskByType(int32_t taskType) override;                                    // slot[15] (+0x3C) -> 0x00A28790

    virtual void SetSubTask(CTask* pSubTask);                                               // slot[17] (+0x44) -> 0x00A28760
    virtual CTask* CreateNextSubTask(CPed* pPed);                                           // slot[18] (+0x48) -> 0x00401210 (__purecall)
    virtual CTask* CreateFirstSubTask(CPed* pPed);                                          // slot[19] (+0x4C) -> 0x00401210 (__purecall)
    virtual CTask* ControlSubTask(CPed* pPed);                                              // slot[20] (+0x50) -> 0x00401210 (__purecall)

public:
    // --- Lifecycle & Hook Implementations ---
    CTaskComplex* Constructor();                                                            // 0x00A28AF0
    void Destructor();                                                                      // 0x00A28B00
    CTaskComplex* ScalarDeletingDestructor(uint8_t flags);                                  // 0x00A28CF0

    CTask* FindSubTaskByType_Impl(int32_t taskType);                                        // 0x00A28790
    void SetSubTask_Impl(CTask* pSubTask);                                                  // 0x00A28760
};

VALIDATE_SIZE(CTaskComplex, 0x14);
