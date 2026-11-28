#pragma once

#include <cstdint>
#include <cstddef>

#ifndef VALIDATE_SIZE
#define VALIDATE_SIZE(type, size) static_assert(sizeof(type) == (size), #type " size mismatch")
#endif
#ifndef VALIDATE_OFFSET
#define VALIDATE_OFFSET(type, member, offset) static_assert(offsetof(type, member) == (offset), #type "::" #member " offset mismatch")
#endif

namespace Game
{

struct alignas(16) EvVec4
{
    float x;
    float y;
    float z;
    float w;
};

struct EvScriptDrawItem
{
    uint32_t textureOrType; // +0x00
    float    x1;            // +0x04
    float    y1;            // +0x08
    float    x2;            // +0x0C
    float    y2;            // +0x10
    float    rotationRad;   // +0x14
    uint32_t unk18;         // +0x18
    uint32_t unk1C;         // +0x1C
    uint32_t colorARGB;     // +0x20
    uint8_t  unk24;         // +0x24
    uint8_t  pad25[0x15];   // +0x25
    uint8_t  flags;         // +0x3A
    uint8_t  pad3B;         // +0x3B
    float    u1;            // +0x3C
    float    v1;            // +0x40
    float    u2;            // +0x44
    float    v2;            // +0x48
};
VALIDATE_OFFSET(EvScriptDrawItem, colorARGB, 0x20);
VALIDATE_OFFSET(EvScriptDrawItem, flags, 0x3A);
VALIDATE_OFFSET(EvScriptDrawItem, u1, 0x3C);
VALIDATE_SIZE(EvScriptDrawItem, 0x4C);

struct EvScriptDrawBuffer
{
    EvScriptDrawItem items[200]; // +0x0000..+0x3B5F
    uint32_t         count;      // +0x3B60
};
VALIDATE_OFFSET(EvScriptDrawBuffer, count, 0x3B60);
VALIDATE_SIZE(EvScriptDrawBuffer, 0x3B64);

struct CEventHandlerHistory
{
    void* m_pCurrentTask;        // +0x00
    void* m_pNonTempEvent;       // +0x04
    void* m_pTempEvent;          // +0x08
    void* m_pStoredNonTempEvent; // +0x0C
    void* m_pMovementEvent;      // +0x10
};
VALIDATE_SIZE(CEventHandlerHistory, 0x14);

struct CMovementEventHandler
{
    void* m_vftable; // +0x00
    void* m_pPed;    // +0x04
    void* m_pTask;   // +0x08
};
VALIDATE_SIZE(CMovementEventHandler, 0x0C);

// VTable 0x00D8D214 (??_7CEventHandler@@6B@)
//   slot[0] (+0x00): 0x00A6E210 (ScalarDeletingDtor)
class CEventHandler
{
public:
    void*                 m_vftable;               // +0x00
    void*                 m_pPed;                  // +0x04
    void*                 m_pPhysicalResponseTask; // +0x08
    void*                 m_pEventResponseTask;    // +0x0C
    void*                 m_pSecondaryTask0;       // +0x10
    void*                 m_pSecondaryTask2;       // +0x14
    void*                 m_pSecondaryTask4;       // +0x18
    uint8_t               m_bFlag1C;               // +0x1C
    uint8_t               m_pad1D[3];              // +0x1D
    CEventHandlerHistory  m_history;               // +0x20
    CMovementEventHandler m_movementHandler;       // +0x34

    CEventHandler* Ctor_Impl(void* ped);
    int            Dtor_Impl();
    CEventHandler* ScalarDeletingDtor_Impl(uint8_t flags);
    void*          ComputeGetOffBoatResponse_Impl(void* evt, void* currentTask, void* activeTask);
};

VALIDATE_OFFSET(CEventHandler, m_pPed, 0x04);
VALIDATE_OFFSET(CEventHandler, m_pPhysicalResponseTask, 0x08);
VALIDATE_OFFSET(CEventHandler, m_pEventResponseTask, 0x0C);
VALIDATE_OFFSET(CEventHandler, m_bFlag1C, 0x1C);
VALIDATE_OFFSET(CEventHandler, m_history, 0x20);
VALIDATE_OFFSET(CEventHandler, m_movementHandler, 0x34);
VALIDATE_SIZE(CEventHandler, 0x40);

// VTable 0x00D90084 (??_7CEventGroup@@6B@)
//   slot[0] (+0x00): 0x00AA83D0 (ScalarDeletingDtor)
class CEventGroup
{
public:
    void*   m_vftable;      // +0x00
    void*   m_pPed;         // +0x04
    int32_t m_nCount;       // +0x08
    void*   m_apEvents[16]; // +0x0C

    CEventGroup* Ctor_Impl(void* ped);
    int          Dtor_Impl();
    CEventGroup* ScalarDeletingDtor_Impl(uint8_t flags);
};

VALIDATE_OFFSET(CEventGroup, m_pPed, 0x04);
VALIDATE_OFFSET(CEventGroup, m_nCount, 0x08);
VALIDATE_OFFSET(CEventGroup, m_apEvents, 0x0C);
VALIDATE_SIZE(CEventGroup, 0x4C);

// VTable 0x00D9008C (??_7CEventGlobalGroup@@6B@)
//   slot[0] (+0x00): 0x00AA8420 (ScalarDeletingDtor)
class CEventGlobalGroup : public CEventGroup
{
public:
    CEventGlobalGroup* Ctor_Impl();
    int                Dtor_Impl();
    CEventGlobalGroup* ScalarDeletingDtor_Impl(uint8_t flags);
};

VALIDATE_SIZE(CEventGlobalGroup, 0x4C);

namespace EventHandler
{
    void InstallHooks();
}

} // namespace Game
