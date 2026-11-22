#pragma once
#include "Core/Matrix.h"

class CEntity;

namespace rage
{
    class phArchetype;

    // Disassembly verification: sub_C719A0 (+0x110..+0x11C) and sub_C71A90 (+0x120..+0x12C)
    // write 16 bytes to the output vector; sub_686C00 local buffer is 16-byte aligned.
    struct alignas(16) Vector3Pad
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        float w = 0.0f;
    };
    VALIDATE_SIZE(Vector3Pad, 0x10);

    // Disassembly verification: sub_686CD0 (+0x00..+0x08, +0x10..+0x18, +0x20..+0x28)
    struct Matrix33Pad
    {
        Vector3Pad a; // +0x00
        Vector3Pad b; // +0x10
        Vector3Pad c; // +0x20
    };
    VALIDATE_SIZE(Matrix33Pad, 0x30);

    // Disassembly verification: sub_C71040 (retn 10h; 16 bytes copied by value to sub_8A2050)
    struct phContactIterator
    {
        void** m_ppImpacts; // +0x00
        void*  m_pInst;     // +0x04
        int32  m_nCurIdx;   // +0x08
        int32  m_nEndIdx;   // +0x0C
    };
    VALIDATE_SIZE(phContactIterator, 0x10);

    class phInst
    {
    public:
        enum eFlags : uint16
        {
            FLAG_NEVER_ACTIVATE   = 0x0008, // sub_5FDCF0, sub_C71110 ([this+0x0A] & 0x08)
            FLAG_NO_IMPACTS       = 0x0100, // sub_C70EB0 ([this+0x0A] & 0x100)
            FLAG_COLLISION_FILTER = 0x0200, // sub_C70EB0 ([this+0x0A] & 0x200)
        };

        void**       m_vftable     = nullptr; // +0x00
        phArchetype* m_pArchetype  = nullptr; // +0x04
        uint16       m_nLevelIndex = 0xFFFFu; // +0x08
        uint16       m_nFlags      = 0;       // +0x0A
        CEntity*     m_pUserData   = nullptr; // +0x0C
        CMatrix      m_matTransform{};        // +0x10

        static void InjectHooks();

        // Constructor / Destructors
        phInst* __thiscall Ctor();                       // 0x6869C0
        void    __thiscall Dtor();                       // 0x6869E0
        void*   __thiscall DeletingDtor(uint8 flags);    // 0x7318F0 (slot 0)

        // Vtable slots (0xEBBAA4)
        int32        __thiscall GetClassType() const;                                                                                                          // 0x55A850 (slot 1, ICF)
        int32        __thiscall ResourceFixup(void* rscMap);                                                                                                   // 0x517170 (slot 2)
        CMatrix*     __thiscall GetMatrixVirtual();                                                                                                            // 0x5879B0 (slot 3, 4B)
        Vector3Pad*  __thiscall GetVelocity(Vector3Pad* outVel);                                                                                               // 0x686BE0 (slots 5 & 6)
        void         __thiscall GetVelocityAtPoint(const CVector* point, Vector3Pad* outVel, int32 componentIndex);                                            // 0x686C00 (slot 7)
        bool         __thiscall ReturnFalse() const;                                                                                                           // 0x5FDCD0 (slots 8 & 9, ICF)
        float        __thiscall GetBreakStrength(int32 componentIndex) const;                                                                                  // 0x5FDCE0 (slot 10)
        int32        __thiscall ApplyImpulseCenter(const CVector* impulse, float breakScale);                                                                  // 0x686B20 (slot 11)
        int32        __thiscall ApplyImpulseElem(const CVector* impulse, const CVector* pos, int32 component, int32 element, float breakScale);                // 0x686AF0 (slot 12)
        int32        __thiscall ApplyForce(const CVector* force, const CVector* pos, int32 component, float timeStep);                                         // 0x686B40 (slot 13)
        int32        __thiscall ApplyImpulse(const CVector* impulse, const CVector* pos, int32 component, float breakScale);                                   // 0x686B70 (slot 16)
        int32        __thiscall ReturnMinusOne() const;                                                                                                        // 0x510B90 (slot 20, ICF)
        bool         __thiscall ShouldFindImpactsBase(const phInst* otherInst) const;                                                                          // 0x784520 (slot 21, ICF)
        phInst*      __thiscall PrepareForActivation(void** colliderToUse);                                                                                    // 0x5FDCF0 (slot 29)
        bool         __thiscall PrepareForDeactivation(bool colliderManagedBySim);                                                                             // 0x5FDD00 (slot 30)
        Matrix33Pad* __thiscall GetInvMassMatrix(Matrix33Pad* outInvMass, const CVector* a2, const CVector* a3, int32 a4, int32 a5, const CVector* a6);        // 0x686CD0 (slot 31)

        // Non-virtual helpers
        phArchetype*   GetArchetype() const { return m_pArchetype; }
        const CMatrix& GetMatrix() const { return m_matTransform; }
        void           SetMatrix(const CMatrix& mat) { m_matTransform = mat; }
        CEntity*       GetEntity() const { return m_pUserData; }
    };

    VALIDATE_SIZE(phInst, 0x50);
    VALIDATE_OFFSET(phInst, m_vftable, 0x00);
    VALIDATE_OFFSET(phInst, m_pArchetype, 0x04);
    VALIDATE_OFFSET(phInst, m_nLevelIndex, 0x08);
    VALIDATE_OFFSET(phInst, m_nFlags, 0x0A);
    VALIDATE_OFFSET(phInst, m_pUserData, 0x0C);
    VALIDATE_OFFSET(phInst, m_matTransform, 0x10);
}

class phInstGta : public rage::phInst
{
public:
    int32 m_nClassType = 0; // +0x50

    static void InjectHooks();

    // Constructor / Destructors
    phInstGta* __thiscall Ctor(int32 classType);                         // 0xC70E60
    void       __thiscall Dtor();                                        // 0xC70EA0
    phInstGta* __thiscall DeletingDtor(uint8 flags);                     // 0xC736C0 (slot 0)

    // Vtable overrides (0xDC2354)
    int32      __thiscall GetClassType() const;                          // 0xC70E90 (slot 1, 4B)
    void       __thiscall GetVelocityGta(rage::Vector3Pad* outVel);      // 0xC719A0 (slot 5)
    void       __thiscall GetAngVelocityGta(rage::Vector3Pad* outVel);   // 0xC71A90 (slot 6)
    bool       __thiscall ShouldFindImpacts(const rage::phInst* other);  // 0xC70EB0 (slot 21)
    void       __thiscall PreComputeImpacts(rage::phContactIterator it); // 0xC71040 (slot 24)
    phInst*    __thiscall PrepareForActivationGta(void** colliderToUse); // 0xC71110 (slot 29)
    bool       __thiscall PrepareForDeactivationGta(bool managedBySim);  // 0x919B60 (slot 30, ICF)
};

VALIDATE_SIZE(phInstGta, 0x54);
VALIDATE_OFFSET(phInstGta, m_nClassType, 0x50);
