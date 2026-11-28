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

// VTable 0x00D77B24 (??_7CAnimAssociations@@6B@)
//   slot[0] (+0x00): 0x0092F320 (ScalarDeletingDtor)
//   slot[1] (+0x04): 0x00931120 (Init)
//   slot[2] (+0x08): 0x0092FB30 (Shutdown)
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

// VTable 0x00E9ED28 (??_7CAnimAssociationsNY@@6B@)
//   slot[0] (+0x00): 0x00443C20 (ScalarDeletingDtor)
//   slot[1] (+0x04): 0x00443C50 (Init)
//   slot[2] (+0x08): 0x0092FB30 (Shutdown)
class CAnimAssociationsNY : public CAnimAssociations
{
public:
    CAnimAssociationsNY* ScalarDeletingDtor_Impl(uint8_t flags);
    int                  Init_Impl();
};

VALIDATE_SIZE(CAnimAssociationsNY, 0x04);

// VTable 0x00E9ED38 (??_7CScriptCommands@@6B@)
//   slot[0] (+0x00): 0x00443CF0 (ScalarDeletingDtor)
//   slot[1] (+0x04): 0x00401210 (purecall)
class CScriptCommands
{
public:
    void* m_vftable; // +0x00

    CScriptCommands* ScalarDeletingDtor_Impl(uint8_t flags);
};

VALIDATE_OFFSET(CScriptCommands, m_vftable, 0x00);
VALIDATE_SIZE(CScriptCommands, 0x04);

// VTable 0x00E9ED44 (??_7CScriptCommandsNY@@6B@)
//   slot[0] (+0x00): 0x00443CF0 (ScalarDeletingDtor)
//   slot[1] (+0x04): 0x00443D20 (RegisterCommands)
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
