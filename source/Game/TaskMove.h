#pragma once

#include "Game/Task.h"

#include <cstddef>
#include <cstdint>

// ============================================================================
// CTaskMoveInterface
//   Size: 0x0C
//   VTable: 0x00D871E8 (??_7CTaskMoveInterface@@6B@) - 13 slots (+0x00 .. +0x30)
// ============================================================================
class CTaskMoveInterface
{
public:
    static constexpr int32_t PEDMOVE_NONE   = 0;
    static constexpr int32_t PEDMOVE_STILL  = 1;
    static constexpr int32_t PEDMOVE_WALK   = 2;
    static constexpr int32_t PEDMOVE_RUN    = 3;
    static constexpr int32_t PEDMOVE_SPRINT = 4;

    static constexpr float MOVEBLENDRATIO_STILL  = 0.0f;
    static constexpr float MOVEBLENDRATIO_WALK   = 1.0f;
    static constexpr float MOVEBLENDRATIO_RUN    = 2.0f;
    static constexpr float MOVEBLENDRATIO_SPRINT = 3.0f;

    float    m_fMoveBlendRatio; // +0x04
    uint32_t m_nFlags;          // +0x08 (bit 0: cleared on ctor/reset, updated by SetMoveBlendRatio)

    CTaskMoveInterface()
        : m_fMoveBlendRatio(MOVEBLENDRATIO_STILL)
        , m_nFlags(0)
    {
    }

    explicit CTaskMoveInterface(float fMoveBlendRatio)
        : m_fMoveBlendRatio(fMoveBlendRatio)
        , m_nFlags(0)
    {
    }

    // VTable 0x00D871E8 (13 slots, +0x00 .. +0x30)
    virtual ~CTaskMoveInterface();                                                  // slot[ 0] (+0x00): 0x00A28600
    virtual void SetMoveBlendRatio(float fMoveBlendRatio, uint8_t nFlag = 0);       // slot[ 1] (+0x04): 0x00A28890
    virtual void VFunc02_0x00435650();                                              // slot[ 2] (+0x08): 0x00435650 (external)
    virtual void VFunc03_0x004542F0();                                              // slot[ 3] (+0x0C): 0x004542F0 (external)
    virtual void VFunc04_0x00454320();                                              // slot[ 4] (+0x10): 0x00454320 (external)
    virtual void VFunc05_0x00454340();                                              // slot[ 5] (+0x14): 0x00454340 (external)
    virtual void VFunc06_0x00401210();                                              // slot[ 6] (+0x18): 0x00401210 (external)
    virtual void VFunc07_0x00401210();                                              // slot[ 7] (+0x1C): 0x00401210 (external)
    virtual void VFunc08_0x00401210();                                              // slot[ 8] (+0x20): 0x00401210 (external)
    virtual void VFunc09_0x00491800();                                              // slot[ 9] (+0x24): 0x00491800 (nullsub_13)
    virtual void VFunc10_0x00AAAF20();                                              // slot[10] (+0x28): 0x00AAAF20 (nullsub_8)
    virtual void VFunc11_0x00AAAF20();                                              // slot[11] (+0x2C): 0x00AAAF20 (nullsub_8)
    virtual void VFunc12_0x00550FF0();                                              // slot[12] (+0x30): 0x00550FF0 (nullsub_2)

    // Non-virtual hook implementations (avoid MSVC vcall thunk trap)
    CTaskMoveInterface* ScalarDeletingDestructor_Impl(uint8_t nFlags);              // 0x00A28600
    void SetMoveBlendRatio_Impl(float fMoveBlendRatio, uint8_t nFlag);              // 0x00A28890

    // Static move-state / blend-ratio conversion helpers
    static float __cdecl GetMoveBlendRatioFromMoveState(int32_t nMoveState);        // 0x00A28620
    static int32_t __cdecl GetMoveStateFromMoveBlendRatio(float fMoveBlendRatio);   // 0x00A28660

    static void InstallHooks();
};

VALIDATE_SIZE(CTaskMoveInterface, 0x0C);
VALIDATE_OFFSET(CTaskMoveInterface, m_fMoveBlendRatio, 0x04);
VALIDATE_OFFSET(CTaskMoveInterface, m_nFlags, 0x08);

// ============================================================================
// CTaskSimpleMove
//   Size: 0x20 (CTaskSimple [0x00..0x13] + CTaskMoveInterface [0x14..0x1F])
//   Primary VTable   (+0x00): 0x00D87354 (??_7CTaskSimpleMove@@6B@)    - 20 slots (+0x00 .. +0x4C)
//   Secondary VTable (+0x14): 0x00D8731C (??_7CTaskSimpleMove@@6B@_0)  - 13 slots (+0x00 .. +0x30)
// ============================================================================
class CTaskSimpleMove : public CTaskSimple, public CTaskMoveInterface
{
public:
    explicit CTaskSimpleMove(int32_t nMoveState);                                   // 0x00A28B30
    explicit CTaskSimpleMove(float fMoveBlendRatio);                                // 0x00A28B80
    ~CTaskSimpleMove() override;                                                    // 0x00A28BC0 / 0x00A28D20 / adjustor 0x00A28B70

    // Non-virtual hook implementations
    CTaskSimpleMove* CtorFromMoveState_Impl(int32_t nMoveState);                    // 0x00A28B30
    CTaskSimpleMove* CtorFromBlendRatio_Impl(float fMoveBlendRatio);                // 0x00A28B80
    void Dtor_Impl();                                                               // 0x00A28BC0
    CTaskSimpleMove* ScalarDeletingDestructor_Impl(uint8_t nFlags);                 // 0x00A28D20
    int32_t IsMoving_Impl() const;                                                  // 0x00A28850 (slot[10] +0x28)

    static void InstallHooks();
};

static_assert(sizeof(CTaskSimple) == 0x14, "CTaskSimple must be 0x14 bytes so CTaskMoveInterface lies at +0x14");
VALIDATE_SIZE(CTaskSimpleMove, 0x20);
VALIDATE_OFFSET(CTaskSimpleMove, m_fMoveBlendRatio, 0x18);
VALIDATE_OFFSET(CTaskSimpleMove, CTaskMoveInterface::m_nFlags, 0x1C);

// ============================================================================
// CTaskComplexMove
//   Size: 0x20 (CTaskComplex [0x00..0x13] + CTaskMoveInterface [0x14..0x1F])
//   Primary VTable   (+0x00): 0x00D873E4 (??_7CTaskComplexMove@@6B@)   - 21 slots (+0x00 .. +0x50)
//   Secondary VTable (+0x14): 0x00D873A8 (??_7CTaskComplexMove@@6B@_0) - 13 slots (+0x00 .. +0x30)
// ============================================================================
class CTaskComplexMove : public CTaskComplex, public CTaskMoveInterface
{
public:
    explicit CTaskComplexMove(float fMoveBlendRatio);                               // 0x00A28BE0
    ~CTaskComplexMove() override;                                                   // 0x00A28C30 / 0x00A28D50 / adjustor 0x00A28C20

    void SetMoveBlendRatioForAllSubTasks(float fMoveBlendRatio);                    // 0x00A28810

    // Non-virtual hook implementations
    CTaskComplexMove* CtorFromBlendRatio_Impl(float fMoveBlendRatio);               // 0x00A28BE0
    void Dtor_Impl();                                                               // 0x00A28C30
    CTaskComplexMove* ScalarDeletingDestructor_Impl(uint8_t nFlags);                // 0x00A28D50
    CTaskMoveInterface* SetMoveBlendRatioForAllSubTasks_Impl(float fMoveBlendRatio);// 0x00A28810
    int32_t IsMoving_Impl() const;                                                  // 0x00A28870 (slot[10] +0x28)

    static void InstallHooks();
};

static_assert(sizeof(CTaskComplex) == 0x14, "CTaskComplex must be 0x14 bytes so CTaskMoveInterface lies at +0x14");
VALIDATE_SIZE(CTaskComplexMove, 0x20);
VALIDATE_OFFSET(CTaskComplexMove, m_fMoveBlendRatio, 0x18);
VALIDATE_OFFSET(CTaskComplexMove, CTaskMoveInterface::m_nFlags, 0x1C);
