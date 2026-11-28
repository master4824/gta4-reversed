#pragma once

#include "Game/Physical.h"
#include <cstdint>

class CObject : public CPhysical {
public:
    uint32 m_nObjUnk210;                  // +0x210
    uint32 m_nObjFlags214;                // +0x214
    uint32 m_nObjUnk218;                  // +0x218
    uint32 m_nObjUnk21C;                  // +0x21C
    int16  m_nObjUnk220;                  // +0x220
    uint8  pad222[2];                     // +0x222..+0x223
    uint32 m_nObjUnk224;                  // +0x224
    int16  m_nObjUnk228;                  // +0x228
    uint8  m_nCreatedBy;                  // +0x22A
    uint8  m_nObjUnk22B;                  // +0x22B
    uint8  pad22C[0x14];                  // +0x22C..+0x23F
    uint32 m_nObjUnk240;                  // +0x240
    uint32 m_nObjUnk244;                  // +0x244
    uint32 m_nObjUnk248;                  // +0x248
    uint8  pad24C[4];                     // +0x24C..+0x24F
    float  m_fObjScale250;                // +0x250
    uint32 m_nObjUnk254;                  // +0x254
    uint32 m_nObjUnk258;                  // +0x258
    void*  m_pObjUnk25C;                  // +0x25C
    void*  m_pObjUnk260;                  // +0x260
    uint8  m_audPlaceableTracker[0xC];    // +0x264..+0x26F
    uint8  m_audObjectAudioEntity[0x30];  // +0x270..+0x29F
    static void __fastcall Init(CObject* self, void* edx);                                      // 0x008DF650
    static uint32_t __fastcall SetObjFlagBit7(CObject* self, void* edx, uint8_t enable);        // 0x008DFA50
    static uint8_t __fastcall GetObjFlagBit7(CObject* self, void* edx);                         // 0x008DFA70
    static void __fastcall MarkAsTempObject(CObject* self, void* edx);                          // 0x008DFBC0
    static uint8_t __fastcall SaveObjectState(CObject* self, void* edx);                        // 0x008DFD40
    static uint8_t __fastcall LoadObjectState(CObject* self, void* edx);                        // 0x008DFD80
    static bool __fastcall IsDoorBlockingDirection(CObject* self, void* edx, const float* pos, const float* dir); // 0x008DFE00
    static int __fastcall ApplyDoorPushFromEntity(CObject* self, void* edx, void* entity);      // 0x008E0000
    static int __fastcall GetEffect17Index(CObject* self, void* edx, void* effectPtr);          // 0x008E0180
    static int __fastcall AdjustEffect17RefCount(CObject* self, void* edx, void* effectPtr, uint8_t increment); // 0x008E01F0
    static int __fastcall GetEffect17RefCount(CObject* self, void* edx, void* effectPtr);       // 0x008E0230
    static void* __fastcall GetFragInst(CObject* self, void* edx);                              // 0x008E05A0
    static int __cdecl DestroyObject(CObject* obj);                                             // 0x008E05C0
    static uint8_t __fastcall CanBeDeleted(CObject* self, void* edx);                           // 0x008E0830
    static int __fastcall PreRenderAddToDrawList(CObject* self, void* edx, int a2, int a3, int a4, int a5); // 0x008E1B00
    static uint8_t __cdecl RemoveTempObjectsInSphere(const float* center, float radius);        // 0x008E2070
    static bool __fastcall IsValidCoverObject(CObject* self, void* edx);                        // 0x008E21C0
    static float __fastcall GetDoorOpenRatio(CObject* self, void* edx, float minDistSq, float minAngle, float maxDistSq, float maxAngle); // 0x008E22C0
    static uint8_t __fastcall IsDoorClosed(CObject* self, void* edx, float maxDistSq, float maxAngle); // 0x008E24F0
    static void __fastcall SetDoorTargetRatio(CObject* self, void* edx, float ratio, uint8_t warpImmediate); // 0x008E2670
    static int __fastcall SetupSwingDoorConstraints(CObject* self, void* edx);                  // 0x008E2D80
    static void* __fastcall CreateNetworkObject(CObject* self, void* edx, int a2, uint8_t a3, int a4, int a5, int a6); // 0x008E3900
    static void* __cdecl CreateObjectPool();                                                    // 0x008E3950
    static void __fastcall ProcessDoorControl(CObject* self, void* edx);                        // 0x008E3990
    static uint8_t __cdecl Save();                                                              // 0x008E3A00
    static void __fastcall InitDoorJoint(CObject* self, void* edx);                             // 0x008E3C20
    static int __fastcall PlaceOnGroundProperly(CObject* self, void* edx, float probeDepth, uint8_t alignToNormal); // 0x008E4340
    static void __fastcall TryRegisterAmbientNetworkObject(CObject* self, void* edx, void* causer); // 0x008E4600
    static CObject* __fastcall DeletingDtor(CObject* self, void* edx, uint8_t flags);           // 0x008E5810
    static CObject* __cdecl CreateFromDummy(void* dummyEntity);                                 // 0x008E5AB0
    static uint8_t __cdecl Load();                                                              // 0x008E5B10
    static uint32_t __cdecl InitSaveAndDoors();                                                 // 0x008E5CD0

    static void InjectHooks();
};
VALIDATE_SIZE(CObject, 0x2A0);

namespace CObjectAux {
    uint8_t __fastcall SaveObjectStateStruct(void* self, void* edx, void* obj);                 // 0x008DFBE0
    int __fastcall LoadObjectStateStruct(void* self, void* edx, void* obj);                     // 0x008DFC70
    uint8_t __cdecl AllocDoorAudioSlot();                                                       // 0x008DFDC0
    uint32_t __fastcall HashDoorPosition(void* self, void* edx, const float* pos);              // 0x008E0260
    void __fastcall DoorHashMapRehash(void* self, void* edx, uint16_t newCapacity);             // 0x008E0340
    float* __fastcall SampleWindGrid(void* self, void* edx, const float* pos, float* outVec4);  // 0x008E03F0
    float* __fastcall GetDoorQuadrantAndOffsetPos(void* self, void* edx, const float* inPos, int* outQX, int* outQY, float* outPos); // 0x008E31A0
    uint8_t __fastcall SaveDoorStateTable(void* self, void* edx);                               // 0x008E3230
    uint8_t __fastcall RegisterNetworkObject(void* self, void* edx, void* entity, int a3, int a4, uint8_t a5); // 0x008E37B0
    void* __fastcall DoorHashMapFind(void* self, void* edx, const uint32_t* key);               // 0x008E38B0
    void* __fastcall FindDoorStateByPos(void* self, void* edx, const float* pos, uint32_t modelHash); // 0x008E46A0
    void* __fastcall FindDoorStateForObject(void* self, void* edx, void* obj);                  // 0x008E4730
    void* __fastcall DoorHashMapInsert(void* self, void* edx, const uint32_t* key, const void* value); // 0x008E47D0
    void* __fastcall SetDoorState(void* self, void* edx, const float* pos, uint8_t locked, float ratio, uint32_t modelHash); // 0x008E55C0
    uint8_t __fastcall LoadDoorStateTable(void* self, void* edx);                               // 0x008E5680
    int __fastcall DoorHashMapClear(void* self, void* edx);                                     // 0x008E57B0
    int __fastcall ClearDoorStateTable(void* self, void* edx);                                  // 0x008E5CA0
    int __cdecl SetRestartPointFlag(int index, uint8_t value);                                  // 0x008E5D10
    void __cdecl ClearRestartOverride();                                                        // 0x008E5D30
    void __cdecl ClearRestartFlagDB8();                                                         // 0x008E5D40
    void __cdecl ClearRestartFlagDB9();                                                         // 0x008E5D50
    uint8_t __cdecl SaveRestartData();                                                          // 0x008E5D60
    uint8_t __cdecl LoadRestartData();                                                          // 0x008E5F00

    void InstallHooks();
}
