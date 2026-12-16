#pragma once
#include "Rage/fiStream.h"
#include <cstdint>

struct SHttpArrayHeader
{
    uint32_t m_nUnk00 = 0;    // +0x00
    uint16_t m_nCount = 0;    // +0x04
    uint16_t m_nCapacity = 0; // +0x06
};
VALIDATE_SIZE(SHttpArrayHeader, 0x08);

struct CHttpUploader
{
    char*            m_pBuf0 = nullptr;     // +0x00
    char*            m_pBuf1 = nullptr;     // +0x04
    char*            m_pBuf2 = nullptr;     // +0x08
    uint32_t         m_nUnk0C = 0;          // +0x0C
    uint32_t         m_nUnk10 = 0;          // +0x10
    SHttpArrayHeader m_arr14{};             // +0x14
    SHttpArrayHeader m_arr1C{};             // +0x1C
    SHttpArrayHeader m_arr24{};             // +0x24
    uint32_t         m_nUnk2C = 0;          // +0x2C
    uint32_t         m_nUnk30 = 0;          // +0x30
    uint32_t         m_nUnk34 = 0;          // +0x34
    uint32_t         m_nUnk38 = 0;          // +0x38
    SHttpArrayHeader m_arr3C{};             // +0x3C
    uint8_t          m_nUnk44 = 0;          // +0x44
    uint8_t          m_pad45[0x27]{};       // +0x45..+0x6B
    uint8_t          m_nUnk6C = 0;          // +0x6C
    uint8_t          m_pad6D[0x27]{};       // +0x6D..+0x93
    uint8_t          m_nUnk94 = 0;          // +0x94
    uint8_t          m_pad95[3]{};          // +0x95..+0x97
    uint32_t         m_nUnk98 = 0;          // +0x98
    uint8_t          m_pad9C[4]{};          // +0x9C..+0x9F
    SHttpArrayHeader m_arrA0{};             // +0xA0
    uint8_t          m_nUnkA8 = 0;          // +0xA8
    uint8_t          m_nUnkA9 = 0;          // +0xA9
    uint8_t          m_padAA[0x102]{};      // +0xAA..+0x1AB
    SHttpArrayHeader m_arr1AC{};            // +0x1AC
    SHttpArrayHeader m_arr1B4{};            // +0x1B4
    uint8_t          m_bCreateThread = 0;   // +0x1BC
    uint8_t          m_pad1BD[3]{};         // +0x1BD..+0x1BF
    int32_t          m_nThreadId = 0;       // +0x1C0
    void*            m_hSemaphore1 = nullptr;// +0x1C4
    void*            m_hSemaphore2 = nullptr;// +0x1C8
    uint8_t          m_nUnk1CC = 0;         // +0x1CC
    uint8_t          m_pad1CD[3]{};         // +0x1CD..+0x1CF
};
VALIDATE_SIZE(CHttpUploader, 0x1D0);
VALIDATE_OFFSET(CHttpUploader, m_pBuf0,         0x00);
VALIDATE_OFFSET(CHttpUploader, m_arr14,         0x14);
VALIDATE_OFFSET(CHttpUploader, m_arr3C,         0x3C);
VALIDATE_OFFSET(CHttpUploader, m_nUnk44,        0x44);
VALIDATE_OFFSET(CHttpUploader, m_nUnk6C,        0x6C);
VALIDATE_OFFSET(CHttpUploader, m_nUnk94,        0x94);
VALIDATE_OFFSET(CHttpUploader, m_nUnk98,        0x98);
VALIDATE_OFFSET(CHttpUploader, m_arrA0,         0xA0);
VALIDATE_OFFSET(CHttpUploader, m_arr1AC,        0x1AC);
VALIDATE_OFFSET(CHttpUploader, m_bCreateThread, 0x1BC);
VALIDATE_OFFSET(CHttpUploader, m_nThreadId,     0x1C0);
VALIDATE_OFFSET(CHttpUploader, m_hSemaphore1,   0x1C4);
VALIDATE_OFFSET(CHttpUploader, m_hSemaphore2,   0x1C8);
VALIDATE_OFFSET(CHttpUploader, m_nUnk1CC,       0x1CC);

class CFileMgr
{
public:
    static char* GetCurrentDir() { return reinterpret_cast<char*>(Core::Rebase(0x10F13A0)); }
    static char* GetLineBuffer() { return reinterpret_cast<char*>(Core::Rebase(0x10F4348)); }

    static void InjectHooks();

    static const char*     __cdecl GetRootDir();
    static bool            __cdecl IsRelativePath(const char* path);
    static void            __cdecl SetDir(const char* path);                                   // 0x007B20F0
    static void            __cdecl SetDirRgsc(const char* subDir);                              // 0x007B25F0
    static int32           __cdecl LoadFile(const char* path, uint8* outBuffer);
    static rage::fiStream* __cdecl OpenFile(const char* path, const char* mode);
    static rage::fiStream* __cdecl OpenFileForWriting(const char* path);
    static rage::fiStream* __cdecl OpenFileForAppending(const char* path);
    static int32           __cdecl Read(rage::fiStream* file, void* buffer, int32 size);
    static int32           __cdecl Write(rage::fiStream* file, const void* buffer, int32 size);
    static int32           __cdecl Seek(rage::fiStream* file, int32 offset);
    static uint8           __cdecl ReadLine(rage::fiStream* file, char* buffer, int32 maxLen);
    static char*           __cdecl LoadLine(rage::fiStream* file, uint8 replaceControlChars);
    static int32           __cdecl CloseFile(rage::fiStream* file);
    static int32           __cdecl GetFileLength(rage::fiStream* file);
    static int32           __cdecl Tell(rage::fiStream* file);
    static long            __cdecl InitMyDocumentsPaths();                                      // 0x007B2470
    static int32           __cdecl FindClipEpisode(const char* clipName);                       // 0x007B2A10
    static int32           __cdecl MountCommonDevices();                                        // 0x007B2CE0
    static long            __cdecl Initialise();                                                // 0x007B2DF0
};

namespace CFileMgrAux {
    void* __fastcall HttpUploaderCtor(void* self, void* edx, uint8_t createThread);             // 0x007B1EF0
    void InstallHooks();
}
