#pragma once

#include <cstdint>
#include "Game/Task.h"
#include "Game/TaskTypes.h"

class CTaskComplexScenario : public CTaskComplex {
public:
    int32_t m_nScenarioId;     // +0x14
    uint32_t m_uField18;       // +0x18
    uint32_t m_uField1C;       // +0x1C
    uint8_t m_bField20;        // +0x20
    uint8_t m_pad21[3];        // +0x21
};

class CTaskComplexAvoidPlayerTargetting : public CTaskComplex {
public:
    void* m_pPed14;            // +0x14
    void* m_pTargetPed;        // +0x18
    uint8_t m_bFlag1C;         // +0x1C
    uint8_t m_pad1D[3];        // +0x1D
    float m_vTargetPos[4];     // +0x20
    uint8_t m_bFlag30;         // +0x30
    uint8_t m_pad31[3];        // +0x31
    uint32_t m_uStartTime;     // +0x34
};

class CTaskComplexBackOff : public CTaskComplex {
public:
    void* m_pTargetPed;        // +0x14
    uint8_t m_bFinished;       // +0x18
    uint8_t m_pad19[3];        // +0x19
};

class CTaskComplexChatScenario : public CTaskComplexScenario {
public:
    void* m_pPartnerPed;       // +0x24
    int32_t m_nChatState;      // +0x28
    float m_fTimer;            // +0x2C
    uint32_t m_nSubTaskMode;   // +0x30
    uint32_t m_nFlags34;       // +0x34
};

class CTaskComplexDie : public CTaskComplex {
public:
    uint32_t m_uDeathCause;    // +0x14
    uint32_t m_uFlags18;       // +0x18
    uint32_t m_uFlags1C;       // +0x1C
    float m_f20;               // +0x20
    float m_f24;               // +0x24
    uint8_t m_b28;             // +0x28
    uint8_t m_b29;             // +0x29
    uint8_t m_pad2A[2];        // +0x2A
    uint32_t m_u2C;            // +0x2C
    void* m_pNMTask;           // +0x30
    uint8_t m_pad34[12];       // +0x34
    float m_vPrevVehVel[4];    // +0x40
    uint8_t m_bHasPrevVehVel;  // +0x50
    uint8_t m_pad51[3];        // +0x51
    float m_fVehEjectTimer;    // +0x54
};

class CTaskComplexDrivingScenario : public CTaskComplexScenario {
public:
    void* m_pVehicle;          // +0x24
};

class CTaskComplexEscapeBlast : public CTaskComplex {
public:
    void* m_pEntity;           // +0x14
    uint8_t m_pad18[8];        // +0x18
    float m_vBlastPos[4];      // +0x20
    float m_fSafeDistance;     // +0x30
    float m_fTimer;            // +0x34
    uint8_t m_b38;             // +0x38
    uint8_t m_pad39[3];        // +0x39
};

class CTaskComplexExtinguishFires : public CTaskComplex {
public:
    void* m_pFire;             // +0x14
};

class CTaskComplexGangHasslePed : public CTaskComplex {
public:
    void* m_pTargetPed;            // +0x14
    float m_fTimer;                // +0x18
    int32_t m_nState;              // +0x1C
    float m_vInitialTargetPos[4];  // +0x20
    uint8_t m_bFlag30;             // +0x30
    uint8_t m_pad31[3];            // +0x31
};

class CTaskComplexGetOutOfWater : public CTaskComplex {
public:
    uint8_t m_pad14[12];       // +0x14
    float m_vTargetPos[4];     // +0x20
    void* m_pRouteHandle;      // +0x30
    float m_f34;               // +0x34
    float m_f38;               // +0x38
    uint32_t m_pad3C;          // +0x3C
    uint8_t m_b40;             // +0x40
    uint8_t m_pad41[3];        // +0x41
    int32_t m_nState44;        // +0x44
};

class CTaskComplexHitResponse : public CTaskComplex {
public:
    int32_t m_nHitType;        // +0x14
};

class CTaskComplexInWater : public CTaskComplex {
public:
    uint8_t m_pad14[12];       // +0x14
    float m_vTargetPos[4];     // +0x20
    float m_v30[4];            // +0x30
    uint32_t m_pad40;          // +0x40
    void* m_pWaterSurface44;   // +0x44
    void* m_pEntity48;         // +0x48
    int32_t m_nTimer4C;        // +0x4C
    float m_f50;               // +0x50
    float m_f54;               // +0x54
    uint8_t m_pad58[16];       // +0x58
    uint8_t m_b68;             // +0x68
    uint8_t m_b69;             // +0x69
    uint8_t m_pad6A[2];        // +0x6A
    int32_t m_n6C;             // +0x6C
    int32_t m_n70;             // +0x70
};

class CTaskComplexInjuredOnGround : public CTaskComplex {
public:
    void* m_pUnk14;            // +0x14
    uint32_t m_pad18;          // +0x18
    int32_t m_nAnimGroup;      // +0x1C
    int32_t m_nAnimId;         // +0x20
    uint8_t m_uFlags24;        // +0x24
    uint8_t m_pad25[3];        // +0x25
    float m_fCryTimer;         // +0x28
};

class CTaskComplexInvestigateDeadPed : public CTaskComplex {
public:
    void* m_pDeadPed;          // +0x14
    uint8_t m_bSaidShocked;    // +0x18
    uint8_t m_pad19[3];        // +0x19
    uint32_t m_uDuration;      // +0x1C
    uint32_t m_uStartTime;     // +0x20
    uint32_t m_uTimerLength;   // +0x24
    uint8_t m_b28;             // +0x28
    uint8_t m_b29;             // +0x29
    uint8_t m_pad2A[2];        // +0x2A
};

class CTaskComplexMedicPassenger : public CTaskComplex {
public:
    void* m_pVehicle;          // +0x14
    void* m_pInjuredPed;       // +0x18
    void* m_pTargetPed;        // +0x1C
    float m_vPos[4];           // +0x20
    uint8_t m_b30;             // +0x30
    uint8_t m_b31;             // +0x31
    uint8_t m_pad32[14];       // +0x32
    int32_t m_nSeat40;         // +0x40
    uint32_t m_pad44;          // +0x44
    uint8_t m_bInVehicle;      // +0x48
    uint8_t m_pad49[3];        // +0x49
};

class CTaskComplexMedicTreatInjuredPed : public CTaskComplex {
public:
    void* m_pVehicle;          // +0x14
    void* m_pInjuredPed;       // +0x18
    uint8_t m_b1C;             // +0x1C
    uint8_t m_pad1D[19];       // +0x1D
    float m_vPos[4];           // +0x30
    uint16_t m_pad40;          // +0x40
    uint8_t m_b42;             // +0x42
    uint8_t m_pad43;           // +0x43
};

class CTaskComplexMobileChatScenario : public CTaskComplexScenario {
public:
    uint32_t m_nMode24;        // +0x24
    uint32_t m_pad28;          // +0x28
    float m_fTimer;            // +0x2C
    uint8_t m_b30;             // +0x30
    uint8_t m_b31;             // +0x31
    uint8_t m_pad32[2];        // +0x32
};

class CTaskComplexMobileMakeCall : public CTaskComplex {
public:
    int32_t m_nMode;           // +0x14
    uint8_t m_pad18[8];        // +0x18
    uint8_t m_data20[0x20];    // +0x20
    void* m_pTargetEntity;     // +0x40
    float m_fTimer;            // +0x44
    uint8_t m_b48;             // +0x48
    uint8_t m_b49;             // +0x49
    uint8_t m_pad4A[2];        // +0x4A
};

class CTaskComplexOnFire : public CTaskComplex {
public:
    uint32_t m_uStartTime;     // +0x14
    uint32_t m_u18;            // +0x18
};

class CTaskComplexPickUpObject : public CTaskComplex {
public:
    void* m_pObject;           // +0x14
    uint32_t m_u18;            // +0x18
    uint32_t m_pad1C;          // +0x1C
    float m_vTargetPos[4];     // +0x20
    uint8_t m_data30[12];      // +0x30
    uint8_t m_data3C[16];      // +0x3C
};

class CTaskComplexPlayerIdles : public CTaskComplex {
public:
};

class CTaskComplexPlayerOnFoot : public CTaskComplex {
public:
    uint8_t m_b14;             // +0x14
    uint8_t m_pad15[3];        // +0x15
    uint8_t m_data18[16];      // +0x18
    int32_t m_n28;             // +0x28
    uint8_t m_b2C;             // +0x2C
    uint8_t m_pad2D[3];        // +0x2D
    float m_v30[4];            // +0x30
    uint8_t m_b40;             // +0x40
    uint8_t m_pad41[3];        // +0x41
    float m_f44;               // +0x44
    void* m_pEntity48;         // +0x48
    float m_f4C;               // +0x4C
    uint8_t m_b50;             // +0x50
    uint8_t m_pad51[15];       // +0x51
    float m_v60[4];            // +0x60
    float m_f70;               // +0x70
    void* m_pTask74;           // +0x74
    float m_f78;               // +0x78
    float m_f7C;               // +0x7C
    void* m_pTargetPed80;      // +0x80
    float m_f84;               // +0x84
    float m_f88;               // +0x88
    uint8_t m_pad8C[20];       // +0x8C
    float m_fA0;               // +0xA0
};

class CTaskComplexPoliceSniperScenario : public CTaskComplexScenario {
public:
    float m_fTimer;            // +0x24
};

class CTaskComplexRevive : public CTaskComplex {
public:
    uint32_t m_u14;            // +0x14
    void* m_pPed18;            // +0x18
};

namespace Game {
    void InstallTasksComplexMiscAHooks();
}
