#pragma once

#include <cstdint>

namespace QuickCheck
{
    enum ClobberBit : uint32_t
    {
        CLOBBER_EAX  = 1u << 0,
        CLOBBER_ECX  = 1u << 1,
        CLOBBER_EDX  = 1u << 2,
        CLOBBER_EBX  = 1u << 3,
        CLOBBER_ESI  = 1u << 4,
        CLOBBER_EDI  = 1u << 5,
        CLOBBER_ESP  = 1u << 6,
        CLOBBER_XMM0 = 1u << 8,
        CLOBBER_XMM1 = 1u << 9,
        CLOBBER_XMM2 = 1u << 10,
        CLOBBER_XMM3 = 1u << 11,
        CLOBBER_XMM4 = 1u << 12,
        CLOBBER_XMM5 = 1u << 13,
        CLOBBER_XMM6 = 1u << 14,
        CLOBBER_XMM7 = 1u << 15,
    };

    struct alignas(16) FrozenSnapshot
    {
        bool     valid = false;
        uint32_t vtblRva = 0;
        uint32_t colliderSize = 0x2A0;
        uint8_t  collider[0x400]{};
        bool     hasSleep = false;
        uint8_t  sleep[0x60]{};
        bool     hasInst = false;
        uint8_t  inst[0x100]{};

        bool     hasArt = false;
        uint32_t artVtblRva = 0;
        uint8_t  artCollider[0x400]{};
        bool     hasArtSleep = false;
        uint8_t  artSleep[0x60]{};
        bool     hasArtInst = false;
        uint8_t  artInst[0x100]{};

        bool     hasAuto = false;
        uint8_t  autoData[0x2A00]{};
        bool     hasAutoMatrix = false;
        uint8_t  autoMatrix[0x40]{};

        bool     hasPed = false;
        uint8_t  pedData[0x2000]{};

        bool     hasObject = false;
        uint8_t  objectData[0x400]{};

        bool     hasBuilding = false;
        uint8_t  buildingData[0x200]{};

        bool     syntheticUpsideDown = false;
    };

    struct Report
    {
        char     name[96];
        uint32_t origAddr;
        bool     passed;
        bool     ulpOnly;
        bool     crashed;
        uint32_t exceptionCode;
        int32_t  firstDiffOffset;   // -1 if identical or ULP-only
        uint32_t origValAtDiff;
        uint32_t cppValAtDiff;
        uint32_t origRet;
        uint32_t cppRet;
        uint32_t clobberMask;       // bits dirtied by C++ that orig preserved
        char     detail[128];
    };

    using RunBatchFn = int(__cdecl*)(const FrozenSnapshot* snap, Report* outReports, int maxReports);
    using InitCaptureFn = int(__cdecl*)();
    using PollCaptureFn = int(__cdecl*)(Report* outReports, int maxReports);
    using ShutdownCaptureFn = void(__cdecl*)();
}
