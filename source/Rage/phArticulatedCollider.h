#pragma once
#include "Rage/phCollider.h"

namespace rage
{
    struct phArticulatedArray
    {
        void*  m_pData = nullptr;   // +0x00
        uint16 m_nCount = 0;        // +0x04
        uint16 m_nCapacity = 0;     // +0x06
    };

    VALIDATE_SIZE(phArticulatedArray, 0x08);

    class phArticulatedCollider : public phCollider
    {
    public:
        void*              m_pBody = nullptr;           // +0x2A0 (672)
        uint8              m_pad2A4[0x04]{};            // +0x2A4 (676)
        int32              m_nUnk2A8 = 0;               // +0x2A8 (680)
        phArticulatedArray m_aUnk2AC{};                 // +0x2AC (684)
        phArticulatedArray m_aUnk2B4{};                 // +0x2B4 (692)
        phArticulatedArray m_aUnk2BC{};                 // +0x2BC (700)
        phArticulatedArray m_aUnk2C4{};                 // +0x2C4 (708)
        phArticulatedArray m_aComponentToLink{};        // +0x2CC (716)
        phArticulatedArray m_aUnk2D4{};                 // +0x2D4 (724) (SelfCollisionPairsA)
        phArticulatedArray m_aUnk2DC{};                 // +0x2DC (732) (SelfCollisionPairsB)
        uint8              m_bSelfCollisionEnabled = 0; // +0x2E4 (740)
        uint8              m_pad2E5[0x03]{};            // +0x2E5 (741)
        int32              m_nSelfCollisionDelay = 0;   // +0x2E8 (744)
        uintptr_t          m_nUnk2EC = 0;               // +0x2EC (748)

        static void InjectHooks();
        static void InitCallTargetsOnly();

        // Mevcut 4 hook'lu fonksiyon (+ Dtor)
        void                   Dtor();
        phArticulatedCollider* __thiscall DeletingDtor(uint8 flags);
        int32                  __thiscall FixupInstance(uintptr_t fixupTable);
        float*                 __thiscall GetMatrix3x3_7029D0(float* outMat, int32 componentIdx);
        float*                 __thiscall GetMatrix3x3_702A60(float* outMat, int32 componentIdx);

        // Yeni 39 vtable fonksiyonu
        int32  __thiscall Init(phInst* instance, int32 sleep);                                                                                     // vt[1]  0x6FEB40
        void   __thiscall Reset();                                                                                                                 // vt[3]  0x6FEE00
        void   __thiscall Freeze();                                                                                                                // vt[4]  0x6FEE70
        void   __thiscall ZeroForces();                                                                                                            // vt[5]  0x6FEEF0
        void   __thiscall Update(const float* timeStepVec);                                                                                        // vt[6]  0x6FEF00
        void   __thiscall SelfCollision(void* manifold);                                                                                           // vt[7]  0x6FEF80
        void   __thiscall UpdatePositionFromVelocity(const float* timeStepVec);                                                                    // vt[8]  0x700740
        void   __thiscall SetColliderMatrixFromInstance();                                                                                         // vt[10] 0x7007E0
        void   __thiscall UpdateVelocity(const float* timeStepVec);                                                                                // vt[11] 0x700E30
        void   __thiscall ApplyInternalForce(const float* force, const float* pos, const float* dForceDv);                                         // vt[12] 0x61D1A0 (stub)
        void   __thiscall UpdateVelocityFromImpulse(const float* timeStepVec);                                                                     // vt[13] 0x700E10
        float  __thiscall GetTotalInternalMotion(float dt);                                                                                        // vt[16] 0x702500
        void   __thiscall GetInverseMassMatrix(float* outMat, const float* pos1, const float* pos2, int32 comp1, int32 comp2, const float* normal); // vt[19] 0x702AF0
        void   __thiscall GetInverseTorqueMatrix(float* outMat, const float* pos);                                                                 // vt[21] 0x59BA00 (stub)
        void   __thiscall GetLocalVelocity(const float* pos, float* outVel, int32 component);                                                      // vt[22] 0x702BA0
        float* __thiscall GetLocalVelocityFromForce(float* outVel, const float* pos, float dt, int32 component);                                   // vt[23] 0x702CA0
        float* __thiscall GetAngVelocityFromTorque(float* outAngVel, float dt, int32 component);                                                   // vt[24] 0x702D80
        void   __thiscall ApplyGravity();                                                                                                          // vt[26] 0x701480
        void   __thiscall DampMotion(const float* timeStepVec);                                                                                    // vt[27] 0x7014B0
        void   __thiscall ApplyPush(const float* push, const float* pos, int32 component);                                                         // vt[28] 0x7023A0 (5B jmp)
        void   __thiscall ApplyTurn(const float* turn);                                                                                            // vt[29] 0x7023B0
        void   __thiscall ApplyAngAccelAboutAxis(float angAccel, int32 axis);                                                                      // vt[31] 0x7023D0
        void   __thiscall ApplyForce(const float* force, const float* pos, int32 component);                                                       // vt[32] 0x702020
        void   __thiscall ApplyForceCenterOfMass(const float* force);                                                                              // vt[33] 0x702150
        void   __thiscall ApplyTorque(const float* torque);                                                                                        // vt[34] 0x702350
        void   __thiscall ApplyImpulse(const float* impulse, const float* pos, int32 component, float breakScale);                                 // vt[35] 0x701EF0
        void   __thiscall ApplyImpulseCenterOfMass(const float* impulse);                                                                          // vt[36] 0x702250
        void   __thiscall ApplyPushFromImpulse(const float* timeStepVec, const float* impulse, const float* pos, int32 component);                 // vt[37] 0x701050
        void   __thiscall ApplyTurnFromAngImpulse(const float* timeStepVec, const float* angImpulse, int32 component);                             // vt[38] 0x701080
        void   __thiscall ApplyAngImpulse(const float* angImpulse, int32 component);                                                               // vt[39] 0x7010A0
        void   __thiscall ApplyJointAngImpulse(const float* angImpulse, int32 jointIdx);                                                           // vt[40] 0x701120
        void   __thiscall GetTotalAppliedImpulse(float dt, float* outImpulse);                                                                     // vt[41] 0x702DE0
        void   __thiscall SetVelocity(const float* vel);                                                                                           // vt[42] 0x701DB0
        void   __thiscall SetMomentum(const float* momentum);                                                                                      // vt[43] 0x701E20
        void   __thiscall SetAngVelocity(const float* angVel);                                                                                     // vt[44] 0x701E70
        void   __thiscall SetAngMomentum(const float* angMomentum);                                                                                // vt[45] 0x701EA0
        bool   __thiscall NormalizeMatrix();                                                                                                       // vt[49] 0x702F20
        void   __thiscall GetInverseMassMatrixSelf(int32 comp1, const float* pos1, int32 comp2, const float* pos2, float* outMat);                 // vt[50] 0x7028C0
        void   __thiscall GetInverseMassMatrixSelfSingle(int32 comp, const float* pos, float* outMat);                                             // vt[51] 0x702820

    private:
        float* CopyLinkMatrix3x3(float* outMat, int32 componentIdx, size_t linkMatOffset);
        int32  MapComponentToLink(int32 componentIdx) const;
    };

    VALIDATE_SIZE(phArticulatedCollider, 0x2F0);
    VALIDATE_OFFSET(phArticulatedCollider, m_pBody, 0x2A0);
    VALIDATE_OFFSET(phArticulatedCollider, m_nUnk2A8, 0x2A8);
    VALIDATE_OFFSET(phArticulatedCollider, m_aUnk2AC, 0x2AC);
    VALIDATE_OFFSET(phArticulatedCollider, m_aUnk2B4, 0x2B4);
    VALIDATE_OFFSET(phArticulatedCollider, m_aUnk2BC, 0x2BC);
    VALIDATE_OFFSET(phArticulatedCollider, m_aUnk2C4, 0x2C4);
    VALIDATE_OFFSET(phArticulatedCollider, m_aComponentToLink, 0x2CC);
    VALIDATE_OFFSET(phArticulatedCollider, m_aUnk2D4, 0x2D4);
    VALIDATE_OFFSET(phArticulatedCollider, m_aUnk2DC, 0x2DC);
    VALIDATE_OFFSET(phArticulatedCollider, m_bSelfCollisionEnabled, 0x2E4);
    VALIDATE_OFFSET(phArticulatedCollider, m_nSelfCollisionDelay, 0x2E8);
    VALIDATE_OFFSET(phArticulatedCollider, m_nUnk2EC, 0x2EC);
}
