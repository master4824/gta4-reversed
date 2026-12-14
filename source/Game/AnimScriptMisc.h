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

// CAnimAssociations içindeki animasyon grup tanımı (0x58 bayt, 0x00930F70 disassembly'sinden)
struct CAnimAssocDef
{
    char     m_szName[32];     // +0x00
    char     m_szIfpName[24];  // +0x20
    int32_t  m_nNumAnims;      // +0x38
    void*    m_pAnimNames;     // +0x3C
    void*    m_pAnims;         // +0x40
    void*    m_pAnimFlags;     // +0x44
    int32_t  m_nId;            // +0x48
    int32_t  m_nUnk4C;         // +0x4C
    int32_t  m_nUnk50;         // +0x50
    uint32_t m_nFlags;         // +0x54
};
VALIDATE_SIZE(CAnimAssocDef, 0x58);
VALIDATE_OFFSET(CAnimAssocDef, m_pAnims, 0x40);

class CAnimAssociations
{
public:
    void* m_vftable; // +0x00

    CAnimAssociations* Ctor_Impl();
    void               Dtor_Impl();
    CAnimAssociations* ScalarDeletingDtor_Impl(uint8_t flags);
    int                Shutdown_Impl();
};

VALIDATE_OFFSET(CAnimAssociations, m_vftable, 0x00);
VALIDATE_SIZE(CAnimAssociations, 0x04);

class CAnimAssociationsNY : public CAnimAssociations
{
public:
    CAnimAssociationsNY* ScalarDeletingDtor_Impl(uint8_t flags);
    int                  Init_Impl();
};

VALIDATE_SIZE(CAnimAssociationsNY, 0x04);

class CScriptCommands
{
public:
    void* m_vftable; // +0x00

    CScriptCommands* ScalarDeletingDtor_Impl(uint8_t flags);
};

VALIDATE_OFFSET(CScriptCommands, m_vftable, 0x00);
VALIDATE_SIZE(CScriptCommands, 0x04);

class CScriptCommandsNY : public CScriptCommands
{
public:
    int RegisterCommands_Impl();
};

VALIDATE_SIZE(CScriptCommandsNY, 0x04);

namespace AnimScriptMisc
{
    void InstallHooks();
}

} // namespace Game
