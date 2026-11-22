#pragma once
#include "Core/Matrix.h"

namespace rage
{
    class phInst;

    class phCollider
    {
    public:
        void**  m_vftable = nullptr;                            // +0x000
        uint8   m_pad04[0x0C]{};                                // +0x004
        phInst* m_pInstance = nullptr;                          // +0x010
        int32   m_nUnk14 = 0;                                   // +0x014
        int32   m_nUnk18 = 0;                                   // +0x018
        uint8   m_pad1C[0x04]{};                                // +0x01C
        CMatrix m_matLast{};                                    // +0x020
        CMatrix m_matLastSafe{};                                // +0x060
        CVector m_vAngInertia{ 1.0f, 1.0f, 1.0f };              // +0x0A0
        float   m_fPadAC = 0.0f;                                // +0x0AC
        CVector m_vInvAngInertia{ 1.0f, 1.0f, 1.0f };           // +0x0B0
        float   m_fPadBC = 0.0f;                                // +0x0BC
        float   m_fMass = 1.0f;                                 // +0x0C0
        float   m_fInvMass = 1.0f;                              // +0x0C4
        float   m_fMaxSpeed = 80.0f;                            // +0x0C8
        float   m_fMaxAngSpeed = 6.2831854820251465f;           // +0x0CC
        CMatrix m_matCollider{};                                // +0x0D0
        CVector m_vUnk110{};                                    // +0x110 (Velocity)
        float   m_fPad11C = 0.0f;                               // +0x11C
        CVector m_vUnk120{};                                    // +0x120 (AngVelocity)
        float   m_fPad12C = 0.0f;                               // +0x12C
        CVector m_vUnk130{};                                    // +0x130 (Momentum)
        float   m_fPad13C = 0.0f;                               // +0x13C
        CVector m_vUnk140{};                                    // +0x140 (AngMomentum)
        float   m_fPad14C = 0.0f;                               // +0x14C
        CVector m_vForce{};                                     // +0x150
        float   m_fPad15C = 0.0f;                               // +0x15C
        CVector m_vTorque{};                                    // +0x160
        float   m_fPad16C = 0.0f;                               // +0x16C
        CVector m_vImpulse{};                                   // +0x170
        float   m_fPad17C = 0.0f;                               // +0x17C
        CVector m_vAngImpulse{};                                // +0x180
        float   m_fPad18C = 0.0f;                               // +0x18C
        CVector m_vUnk190{};                                    // +0x190 (Push)
        float   m_fPad19C = 0.0f;                               // +0x19C
        CVector m_vTurn{};                                      // +0x1A0 (Turn)
        float   m_fPad1AC = 0.0f;                               // +0x1AC
        CVector m_vUnk1B0{};                                    // +0x1B0 (AppliedPush)
        float   m_fPad1BC = 0.0f;                               // +0x1BC
        CVector m_vAppliedTurn{};                               // +0x1C0 (AppliedTurn)
        float   m_fPad1CC = 0.0f;                               // +0x1CC
        CMatrix m_matForceJacLinear{};                          // +0x1D0
        CMatrix m_matForceJacCross{};                           // +0x210
        CMatrix m_matForceJacAngular{};                         // +0x250
        uint8   m_bUseImplicitSolver = 0;                       // +0x290
        uint8   m_bNeedsNoCCD = 0;                              // +0x291
        uint8   m_nUnk292 = 0;                                  // +0x292
        uint8   m_nUnk293 = 0;                                  // +0x293
        uint8   m_nUnk294 = 0;                                  // +0x294
        uint8   m_pad295[0x03]{};                               // +0x295
        int32   m_nOrthonormalizeCount = 0;                     // +0x298
        int32   m_nUnk29C = 0;                                  // +0x29C

        static void InjectHooks();
        static void InitCallTargetsOnly();

        // Mevcut 9 hook'lu fonksiyon (implementasyonları mevcut .cpp'de korunur)
        void        __thiscall Dtor();
        phCollider* __thiscall DeletingDtor(uint8 flags);
        int32       __thiscall Init(int32 a2, int32 a3);
        int32       __thiscall InitFromInstance(phInst* instance);
        int32       __thiscall FixupInstance(uintptr_t fixupTable);
        int32       __thiscall Unk69EF20(int32 a2, int32 a3);
        float*      __thiscall GetInvMassMatrix(float* outMat, int32 a3);
        int32       __thiscall SetUnk69D450(float dt);
        static double __stdcall ReturnZeroDouble(int32 a1);

        // Yeni 42 vtable fonksiyonu
        void        __thiscall Reset();                                                                                                      // vt[3]  0x69CBA0
        void        __thiscall Freeze();                                                                                                     // vt[4]  0x69CDF0
        void        __thiscall ZeroForces();                                                                                                 // vt[5]  0x69CE60
        void        __thiscall Update(const float* timeStepVec);                                                                             // vt[6]  0x69D150
        void        __thiscall SelfCollision(void* manifold);                                                                                // vt[7]  0x550FF0 (stub)
        void        __thiscall UpdatePositionFromVelocity(const float* timeStepVec);                                                         // vt[8]  0x69D390
        void        __thiscall SetColliderMatrixFromInstance();                                                                              // vt[10] 0x69EC40
        void        __thiscall UpdateVelocity(const float* timeStepVec);                                                                     // vt[11] 0x69D760
        void        __thiscall ApplyInternalForce(const float* force, const float* pos, const float* dForceDv);                              // vt[12] 0x69D860
        void        __thiscall UpdateVelocityFromImpulse(const float* timeStepVec);                                                          // vt[13] 0x69DD00
        void        __thiscall UpdateVelocityImplicit(const float* timeStepVec);                                                             // vt[14] 0x69DE50
        void        __thiscall UpdateInstanceFromCollider();                                                                                 // vt[15] 0x69D690
        void        __thiscall GetInertiaMatrix(float* outMat, int32 component);                                                             // vt[17] 0x69EDA0
        void        __thiscall GetInverseMassMatrix(float* outMat, const float* pos1, const float* pos2, int32 comp1, int32 comp2, const float* normal); // vt[19] 0x69F070
        void        __thiscall GetInverseTorqueMatrix(float* outMat, const float* pos);                                                      // vt[21] 0x69EF40
        void        __thiscall GetLocalVelocity(const float* pos, float* outVel, int32 component);                                           // vt[22] 0x69F6A0
        float*      __thiscall GetLocalVelocityFromForce(float* outVel, const float* pos, float dt, int32 component);                        // vt[23] 0x69F770
        float*      __thiscall GetAngVelocityFromTorque(float* outAngVel, float dt, int32 component);                                        // vt[24] 0x69F9E0
        void        __thiscall GetLocalAcceleration(const float* pos, float* outAccel);                                                      // vt[25] 0x69FBC0
        void        __thiscall ApplyGravity();                                                                                               // vt[26] 0x69FF30
        void        __thiscall DampMotion(const float* timeStepVec);                                                                         // vt[27] 0x69FFE0
        void        __thiscall ApplyPush(const float* push, const float* pos, int32 component);                                              // vt[28] 0x6A0760
        void        __thiscall ApplyTurn(const float* turn);                                                                                 // vt[29] 0x6A0890
        void        __thiscall ApplyAngAccel(const float* angAccel);                                                                         // vt[30] 0x6A0A30
        void        __thiscall ApplyAngAccelAboutAxis(float angAccel, int32 axis);                                                           // vt[31] 0x6A09C0
        void        __thiscall ApplyForce(const float* force, const float* pos, int32 component);                                            // vt[32] 0x6A10F0
        void        __thiscall ApplyForceCenterOfMass(const float* force);                                                                   // vt[33] 0x6A11F0
        void        __thiscall ApplyTorque(const float* torque);                                                                             // vt[34] 0x6A1240
        void        __thiscall ApplyImpulse(const float* impulse, const float* pos, int32 component, float breakScale);                      // vt[35] 0x6A0B10
        void        __thiscall ApplyImpulseCenterOfMass(const float* impulse);                                                               // vt[36] 0x6A0F90
        void        __thiscall ApplyPushFromImpulse(const float* timeStepVec, const float* impulse, const float* pos, int32 component);      // vt[37] 0x6A0C10
        void        __thiscall ApplyTurnFromAngImpulse(const float* timeStepVec, const float* angImpulse, int32 component);                  // vt[38] 0x6A0E50
        void        __thiscall ApplyAngImpulse(const float* angImpulse, int32 component);                                                    // vt[39] 0x6A0FE0
        void        __thiscall GetTotalAppliedImpulse(float dt, float* outImpulse);                                                          // vt[41] 0x69C0B0
        void        __thiscall SetVelocity(const float* vel);                                                                                // vt[42] 0x6A1290
        void        __thiscall SetMomentum(const float* momentum);                                                                           // vt[43] 0x6A1300
        void        __thiscall SetAngVelocity(const float* angVel);                                                                          // vt[44] 0x6A1330
        void        __thiscall SetAngMomentum(const float* angMomentum);                                                                     // vt[45] 0x6A1420
        void        __thiscall UpdateVelocityFromMomentum();                                                                                 // vt[46] 0x6A1450
        void        __thiscall UpdateAngVelocityFromAngMomentum();                                                                           // vt[47] 0x6A14A0
        bool        __thiscall IsArticulated();                                                                                              // vt[48] 0x5FDCD0 (stub)
        bool        __thiscall NormalizeMatrix();                                                                                            // vt[49] 0x6A1620
    };

    VALIDATE_SIZE(phCollider, 0x2A0);
    VALIDATE_OFFSET(phCollider, m_vftable, 0x000);
    VALIDATE_OFFSET(phCollider, m_pInstance, 0x010);
    VALIDATE_OFFSET(phCollider, m_nUnk14, 0x014);
    VALIDATE_OFFSET(phCollider, m_nUnk18, 0x018);
    VALIDATE_OFFSET(phCollider, m_matLast, 0x020);
    VALIDATE_OFFSET(phCollider, m_matLastSafe, 0x060);
    VALIDATE_OFFSET(phCollider, m_vAngInertia, 0x0A0);
    VALIDATE_OFFSET(phCollider, m_vInvAngInertia, 0x0B0);
    VALIDATE_OFFSET(phCollider, m_fMass, 0x0C0);
    VALIDATE_OFFSET(phCollider, m_fInvMass, 0x0C4);
    VALIDATE_OFFSET(phCollider, m_fMaxSpeed, 0x0C8);
    VALIDATE_OFFSET(phCollider, m_fMaxAngSpeed, 0x0CC);
    VALIDATE_OFFSET(phCollider, m_matCollider, 0x0D0);
    VALIDATE_OFFSET(phCollider, m_vUnk110, 0x110);
    VALIDATE_OFFSET(phCollider, m_vUnk120, 0x120);
    VALIDATE_OFFSET(phCollider, m_vUnk130, 0x130);
    VALIDATE_OFFSET(phCollider, m_vUnk140, 0x140);
    VALIDATE_OFFSET(phCollider, m_vForce, 0x150);
    VALIDATE_OFFSET(phCollider, m_vTorque, 0x160);
    VALIDATE_OFFSET(phCollider, m_vImpulse, 0x170);
    VALIDATE_OFFSET(phCollider, m_vAngImpulse, 0x180);
    VALIDATE_OFFSET(phCollider, m_vUnk190, 0x190);
    VALIDATE_OFFSET(phCollider, m_vTurn, 0x1A0);
    VALIDATE_OFFSET(phCollider, m_vUnk1B0, 0x1B0);
    VALIDATE_OFFSET(phCollider, m_vAppliedTurn, 0x1C0);
    VALIDATE_OFFSET(phCollider, m_matForceJacLinear, 0x1D0);
    VALIDATE_OFFSET(phCollider, m_matForceJacCross, 0x210);
    VALIDATE_OFFSET(phCollider, m_matForceJacAngular, 0x250);
    VALIDATE_OFFSET(phCollider, m_bUseImplicitSolver, 0x290);
    VALIDATE_OFFSET(phCollider, m_bNeedsNoCCD, 0x291);
    VALIDATE_OFFSET(phCollider, m_nUnk292, 0x292);
    VALIDATE_OFFSET(phCollider, m_nUnk293, 0x293);
    VALIDATE_OFFSET(phCollider, m_nUnk294, 0x294);
    VALIDATE_OFFSET(phCollider, m_nOrthonormalizeCount, 0x298);
    VALIDATE_OFFSET(phCollider, m_nUnk29C, 0x29C);
}
