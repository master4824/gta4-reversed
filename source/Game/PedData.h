#pragma once

class CPed;
class CPedFormation;

struct CPedDataSlot
{
    void* m_pPtr = nullptr; // +0x00
    int32 m_nId = -1;       // +0x04
};

struct CPedDataSub8
{
    uint32       m_nUnk00 = 0;      // +0x00
    CPedDataSlot m_slots[7]{};      // +0x04..+0x3B
    CPedDataSlot m_leaderSlot{};    // +0x3C..+0x43
    float        m_fUnk44 = 0.0f;   // +0x44

    bool __thiscall HasMember(void* ptr);
    int32 __thiscall CountAllSlots();
    int32 __thiscall CountRegularSlots();
};

VALIDATE_SIZE(CPedDataSlot, 0x08);
VALIDATE_SIZE(CPedDataSub8, 0x48);
VALIDATE_OFFSET(CPedDataSub8, m_slots,      0x04);
VALIDATE_OFFSET(CPedDataSub8, m_leaderSlot, 0x3C);

struct CPedGroup
{
    uint8          m_pad00[0x08]{};       // +0x00..+0x07
    CPedDataSub8   m_membership{};        // +0x08..+0x4F
    CPedFormation* m_pFormation = nullptr;// +0x50
    uint8          m_nUnk54 = 0;          // +0x54
    uint8          m_nUnk55 = 0;          // +0x55
    uint16         m_nFlags = 0;          // +0x56
    uint32         m_nUnk58 = 0;          // +0x58
};

VALIDATE_SIZE(CPedGroup, 0x5C);
VALIDATE_OFFSET(CPedGroup, m_membership, 0x08);
VALIDATE_OFFSET(CPedGroup, m_pFormation, 0x50);
VALIDATE_OFFSET(CPedGroup, m_nUnk55,     0x55);
VALIDATE_OFFSET(CPedGroup, m_nFlags,     0x56);
VALIDATE_OFFSET(CPedGroup, m_nUnk58,     0x58);

class CPedData
{
public:
    float  m_fUnk00 = 0.0f;       // +0x00
    uint32 m_aUnk04[11]{};        // +0x04..+0x2F
    uint32 m_aUnk30[11]{};        // +0x30..+0x5B
    uint8  m_aUnk5C[11]{};        // +0x5C..+0x66
    uint8  m_aUnk67[11]{};        // +0x67..+0x71
    uint8  m_nLodFlags = 0;       // +0x72
    uint8  m_pad73[0x0D]{};       // +0x73..+0x7F
    uint8  m_sub80[0x90]{};       // +0x80..+0x10F
    uint8  m_sub110[0x1A]{};      // +0x110..+0x129
    uint8  m_pad12A[2]{};         // +0x12A..+0x12B
    int32  m_nUnk12C = 0;         // +0x12C
    uint32 m_nUnk130 = 0;         // +0x130
    int32  m_nUnk134 = 0;         // +0x134
    uint32 m_nUnk138 = 0;         // +0x138
    int32  m_nUnk13C = 0;         // +0x13C
    uint8  m_nUnk140 = 0;         // +0x140
    uint8  m_nUnk141 = 0;         // +0x141
    uint8  m_nUnk142 = 0;         // +0x142
    uint8  m_nUnk143 = 0;         // +0x143
    float  m_fUnk144 = 0.0f;      // +0x144
    void*  m_pUnk148 = nullptr;   // +0x148
    uint32 m_nUnk14C = 0;         // +0x14C
    int32  m_nUnk150 = 0;         // +0x150
    uint8  m_nUnk154 = 0;         // +0x154
    uint8  m_nUnk155 = 0;         // +0x155
    uint8  m_pad156[2]{};         // +0x156..+0x157
    uint32 m_nUnk158 = 0;         // +0x158
    uint32 m_aUnk15C[5]{};        // +0x15C..+0x16F
    uint32 m_nUnk170 = 0;         // +0x170
    int32  m_nUnk174 = -1;        // +0x174
    uint32 m_nUnk178 = 0;         // +0x178
    uint8  m_nUnk17C = 0;         // +0x17C
    uint8  m_pad17D[3]{};         // +0x17D..+0x17F
    float  m_fUnk180 = 0.0f;      // +0x180

    static void InjectHooks();

    // Slice 1 (0xA66720..0xA66C6F)
    CPedData* __thiscall Ctor();
    void __thiscall Dtor();
    uint8 __thiscall UpdateLodFlags(CPed* ped);
    int32 __thiscall HasEntry3C() const;
    void* __thiscall GetEntry3C() const;
    int32 __thiscall HasSlotEntry(int32 index) const;
    void* __thiscall GetSlotPtr(int32 index) const;
    int32 __thiscall GetSlotModelIndex(int32 index) const;
    int32 __thiscall FindSlotIndex(const void* ptr) const;
    int32 __thiscall GetActiveSlotOrder(const void* ptr) const;
    int32 __thiscall IsEntry3C(const void* ptr) const;
    bool __thiscall HasSlotPtr(const void* ptr) const;

    // Slice 2 (0xA66C70..0xA6701F)
    void __thiscall SetFlag56Bit0();
    void __thiscall ClearFlag56Bit0AndSetBit2();
    static void* __cdecl CreateDefaultSub50();
    bool __thiscall SetSub50ByType(int32 type);
    bool __thiscall CheckSub55Match();
    bool __thiscall SetSub50(void* obj);
    void __thiscall NotifySub55IfActive();
    bool __thiscall HasMemberUsingTarget(void* target);
    static void __cdecl IncrementGlobalCounter();
    static void* __cdecl GetPedGroupByPed(const void* ped);
    static int32 __cdecl GetPoolIndex(const void* ptr);
    static int32 __cdecl GetPedSub4DA(const void* ped);
    static bool __cdecl ArePedsInSameGroup(void* ped1, void* ped2);
    static void __cdecl ResetGroupsByUnk58(uint32 val);
};

VALIDATE_SIZE(CPedData, 0x184);
VALIDATE_OFFSET(CPedData, m_nLodFlags, 0x72);
VALIDATE_OFFSET(CPedData, m_sub80,     0x80);
VALIDATE_OFFSET(CPedData, m_sub110,    0x110);
VALIDATE_OFFSET(CPedData, m_nUnk12C,   0x12C);
VALIDATE_OFFSET(CPedData, m_pUnk148,   0x148);
VALIDATE_OFFSET(CPedData, m_aUnk15C,   0x15C);
VALIDATE_OFFSET(CPedData, m_fUnk180,   0x180);
