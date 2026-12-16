#include "StdInc.h"
#include "Game/FileMgr.h"
#include "Core/Hook.h"
#include "Core/Log.h"
#include <Windows.h>
#include <ShlObj.h>
#include <Shlwapi.h>
#include <cstdio>
#include <cstring>
#include <intrin.h>

namespace
{
    // 0x004011D0: RAGE TLS allocator Allocate(size, align=16, heap=0)
    void* RageAlloc(size_t size) {
        auto** tls0 = *reinterpret_cast<void***>(__readfsdword(0x2C));
        void* allocator = tls0[2];
        auto* vtbl = *reinterpret_cast<void***>(allocator);
        using AllocFn = void*(__thiscall*)(void*, size_t, uint32_t, uint32_t);
        return reinterpret_cast<AllocFn>(vtbl[2])(allocator, size, 16u, 0u);
    }

    // 0x005B1C10: RAGE TLS allocator Free
    void RageFree(void* ptr) {
        if (!ptr)
            return;
        auto** tls0 = *reinterpret_cast<void***>(__readfsdword(0x2C));
        void* allocator = tls0[2];
        auto* vtbl = *reinterpret_cast<void***>(allocator);
        using FreeFn = void(__thiscall*)(void*, void*);
        reinterpret_cast<FreeFn>(vtbl[3])(allocator, ptr);
    }

    __declspec(naked) void __cdecl CallSub5B2130_Raw(const char* /*src*/, char* /*dst*/, uintptr_t /*fn*/) {
        __asm {
            push esi
            mov eax, [esp + 8]
            mov esi, [esp + 12]
            call dword ptr [esp + 16]
            pop esi
            ret
        }
    }

    __declspec(naked) uint8_t __cdecl CallSub5B2370_Raw(
        void* /*searchDevice*/, uint32_t /*bufSize*/, const char* /*name*/, const char* /*ext*/, char* /*outBuf*/, uintptr_t /*fn*/) {
        __asm {
            push esi
            mov eax, [esp + 28]
            mov esi, [esp + 24]
            mov edx, [esp + 20]
            push edx
            mov edx, [esp + 20]
            push edx
            mov edx, [esp + 20]
            push edx
            mov ecx, [esp + 20]
            push ecx
            call eax
            pop esi
            ret
        }
    }

    // 0x005B2190: Set search paths on rage::fiDeviceRelative/search path device
    void SetDeviceSearchPath(void* searchDevice, const char* pathSpec) {
        auto* dev = static_cast<uint8_t*>(searchDevice);
        *reinterpret_cast<int32_t*>(dev + 0x1804) = 0;
        if (pathSpec == nullptr)
            return;

        char buf[512]{};
        std::strncpy(buf, pathSpec, sizeof(buf) - 1);
        buf[sizeof(buf) - 1] = '\0';
        *reinterpret_cast<int32_t*>(dev + 0x1808) = 0;

        for (char* tok = std::strtok(buf, ";"); tok != nullptr; tok = std::strtok(nullptr, ";")) {
            int32_t& count = *reinterpret_cast<int32_t*>(dev + 0x1804);
            if (*tok == '*') {
                *reinterpret_cast<int32_t*>(dev + 0x1808) = count;
                ++tok;
            }
            (void)std::strchr(tok, ':');
            char* dst = reinterpret_cast<char*>(dev + (count << 9));
            CallSub5B2130_Raw(tok, dst, Core::Rebase(0x005B2130));
            ++count;
            if (count >= 4)
                break;
        }

        if (*reinterpret_cast<int32_t*>(dev + 0x1804) == 0) {
            dev[0] = '\0';
            *reinterpret_cast<int32_t*>(dev + 0x1804) = 1;
        }
    }

    // 0x005B27F0: Check if file exists through search path device
    uint8_t CheckDeviceFileExists(void* searchDevice, const char* name, const char* ext) {
        char buf[512]{};
        return CallSub5B2370_Raw(searchDevice, 0x200u, name, ext, buf, Core::Rebase(0x005B2370));
    }

    // 0x005B43F0: Initialize fiDeviceRelative local root path
    void MountLocalDevicePath(void* deviceLocal, const char* path, uint8_t flag) {
        char buf[512]{};
        Core::Hook::CallMethod<void>(
            0x005B24E0,
            reinterpret_cast<void*>(Core::Rebase(0x0108A3C0)),
            buf,
            0x200,
            path,
            reinterpret_cast<const char*>(Core::Rebase(0x00DF8947)),
            0);

        auto* devBytes = static_cast<uint8_t*>(deviceLocal);
        devBytes[0x20C] = flag;
        *reinterpret_cast<uint32_t*>(devBytes + 0x204) =
            Core::Hook::Call<uint32_t>(0x005ABC80, buf, static_cast<uint32_t>(flag));

        char* storedPath = reinterpret_cast<char*>(devBytes + 4);
        std::strncpy(storedPath, buf, 0x200);
        const size_t len = std::strlen(storedPath);
        if (len > 0 && storedPath[len - 1] == '/') {
            storedPath[len - 1] = '\0';
        }
    }

    // 0x005B4480: Mount fiDeviceRelative under alias (e.g. "common:/")
    uint8_t MountLocalDeviceAlias(void* deviceLocal, const char* mountName) {
        auto* devBytes = static_cast<uint8_t*>(deviceLocal);
        const uint8_t flag = devBytes[0x20C];
        if (Core::Hook::Call<uint8_t>(0x005ABE20, mountName, deviceLocal, static_cast<uint32_t>(flag)) == 0)
            return 0;

        if (mountName != nullptr)
            *reinterpret_cast<int32_t*>(devBytes + 0x208) = static_cast<int32_t>(std::strlen(mountName)) - 1;
        else
            *reinterpret_cast<int32_t*>(devBytes + 0x208) = -1;

        return 1;
    }

    // 0x005ABC20: Mount "update:/" device
    void MountUpdateArchive(const char* rootPath) {
        if (rootPath != nullptr) {
            char buf[256]{};
            std::sprintf(buf, "%supdate", rootPath);
            void* updateDev = reinterpret_cast<void*>(Core::Rebase(0x0108A0D8));
            MountLocalDevicePath(updateDev, buf, 1);
            MountLocalDeviceAlias(updateDev, "update:/");
        }

        Core::Hook::Call<void>(
            0x005ABE20,
            "update:/",
            reinterpret_cast<void*>(Core::Rebase(0x0108A0D0)),
            1);
    }

    // 0x007AF280: Load and decrypt userinfo.dat into a memory stream device
    void* LoadUserInfoMemStream() {
        CFileMgr::SetDirRgsc(reinterpret_cast<const char*>(Core::Rebase(0x00D52B82)));
        rage::fiStream* file = CFileMgr::OpenFile("userinfo.dat", "r");
        if (!file)
            return nullptr;

        const int32_t fileLen = CFileMgr::GetFileLength(file);
        if (fileLen <= 0)
            return nullptr;

        void* rawBuf = RageAlloc(static_cast<size_t>(fileLen));
        const int32_t bytesRead = CFileMgr::Read(file, rawBuf, fileLen);
        if (bytesRead == -1) {
            RageFree(rawBuf);
            CFileMgr::CloseFile(file);
            return nullptr;
        }

        CFileMgr::CloseFile(file);

        uint32_t decSize = 0;
        void* decMem = Core::Hook::Call<void*>(0x007AF230, rawBuf, bytesRead, &decSize);
        RageFree(rawBuf);
        if (!decMem)
            return nullptr;

        void* copyBuf = RageAlloc(decSize);
        std::memcpy(copyBuf, decMem, decSize);
        LocalFree(decMem);

        char memName[512]{};
        Core::Hook::Call<void>(
            0x005AC820, memName, 0x200, copyBuf, decSize, 1, "userinfo.dat");
        void* memDevice = Core::Hook::Call<void*>(0x005AC350, 1);
        return Core::Hook::Call<void*>(0x005B5020, memName, memDevice);
    }

    void __cdecl FileMgrNoopCallback() {}

    void AppendEpisodePathA(char* episodeBuf, char* baseBuf, int episodeId) {
        baseBuf[0] = '\0';
        PathAppendA(baseBuf, episodeBuf);
        PathAppendA(baseBuf, "Rockstar Games\\GTA IV\\");
        if (episodeId == 0) {
            PathAppendA(episodeBuf, "Rockstar Games\\GTA IV\\");
        } else if (episodeId == 1) {
            PathAppendA(episodeBuf, "Rockstar Games\\TLaD\\");
        } else if (episodeId == 2) {
            PathAppendA(episodeBuf, "Rockstar Games\\TBoGT\\");
        }
    }

    void AppendEpisodePathW(wchar_t* episodeBuf, wchar_t* baseBuf, int episodeId) {
        baseBuf[0] = L'\0';
        PathAppendW(baseBuf, episodeBuf);
        PathAppendW(baseBuf, L"Rockstar Games\\GTA IV\\");
        if (episodeId == 0) {
            PathAppendW(episodeBuf, L"Rockstar Games\\GTA IV\\");
        } else if (episodeId == 1) {
            PathAppendW(episodeBuf, L"Rockstar Games\\TLaD\\");
        } else if (episodeId == 2) {
            PathAppendW(episodeBuf, L"Rockstar Games\\TBoGT\\");
        }
    }

    bool TryOpenClipInFolder(
        const char* docsRoot,
        const char* subFolder,
        const char* clipName,
        uintptr_t resetPathOnHit,
        uintptr_t resetPathOnMiss) {
        char path[512]{};
        std::strncpy(path, docsRoot, 511);
        path[511] = '\0';
        PathAppendA(path, subFolder);

        if (!PathFileExistsA(path)) {
            return false;
        }

        SetDeviceSearchPath(reinterpret_cast<void*>(Core::Rebase(0x0108A3C0)), path);

        if (std::strstr(clipName, ".cli") != nullptr) {
            std::sprintf(path, "%s", clipName);
        } else {
            std::sprintf(path, "%s.cli", clipName);
        }

        auto* stream = CFileMgr::OpenFile(path, "rb");
        if (stream != nullptr) {
            CFileMgr::CloseFile(stream);
            CFileMgr::SetDir(reinterpret_cast<const char*>(Core::Rebase(resetPathOnHit)));
            return true;
        }

        CFileMgr::SetDir(reinterpret_cast<const char*>(Core::Rebase(resetPathOnMiss)));
        return false;
    }

    const char* (__cdecl* const kGetRootDir)() = &CFileMgr::GetRootDir;

    void __declspec(naked) HookedGetRootDir()
    {
        __asm {
            push ecx
            push edx
            mov eax, kGetRootDir
            call eax
            pop edx
            pop ecx
            ret
        }
    }
}

void CFileMgr::InjectHooks()
{
    Core::Hook::Install(0x7B20B0, &HookedGetRootDir);
    Core::Hook::Install(0x7B20C0, &CFileMgr::IsRelativePath);
    Core::Hook::Install(0x7B20F0, &CFileMgr::SetDir);
    Core::Hook::Install(0x7B25F0, &CFileMgr::SetDirRgsc);
    Core::Hook::Install(0x7B26F0, &CFileMgr::LoadFile);
    Core::Hook::Install(0x7B2740, &CFileMgr::OpenFile);
    Core::Hook::Install(0x7B2850, &CFileMgr::OpenFileForWriting);
    Core::Hook::Install(0x7B2870, &CFileMgr::OpenFileForAppending);
    Core::Hook::Install(0x7B28A0, &CFileMgr::Read);
    Core::Hook::Install(0x7B28C0, &CFileMgr::Write);
    Core::Hook::Install(0x7B28E0, &CFileMgr::Seek);
    Core::Hook::Install(0x7B28F0, &CFileMgr::ReadLine);
    Core::Hook::Install(0x7B2960, &CFileMgr::LoadLine);
    Core::Hook::Install(0x7B29E0, &CFileMgr::CloseFile);
    Core::Hook::Install(0x7B29F0, &CFileMgr::GetFileLength);
    Core::Hook::Install(0x7B2A00, &CFileMgr::Tell);
    Core::Hook::Install(0x007B2470, &CFileMgr::InitMyDocumentsPaths);
    Core::Hook::Install(0x007B2A10, &CFileMgr::FindClipEpisode);
    Core::Hook::Install(0x007B2CE0, &CFileMgr::MountCommonDevices);
    Core::Hook::Install(0x007B2DF0, &CFileMgr::Initialise);
    CFileMgrAux::InstallHooks();

    Core::Log::Info("CFileMgr hooks installed (20 functions)");
}

// 0x7B20B0
const char* __cdecl CFileMgr::GetRootDir()
{
    return reinterpret_cast<const char*>(Core::Rebase(0xD533CF));
}

// 0x7B20C0
bool __cdecl CFileMgr::IsRelativePath(const char* path)
{
    if (!path)
        return true;

    const char ch = *path;
    if (ch == '/' || ch == '\\' || ch == '\0' || std::strchr(path, ':') != nullptr)
        return false;

    return true;
}

// 0x007B20F0
void __cdecl CFileMgr::SetDir(const char* path)
{
    uint8_t csLock[8]{};
    Core::Hook::CallMethod<void>(
        0x005BC2A0,
        csLock,
        reinterpret_cast<void*>(Core::Rebase(0x010F3EA8)));

    char* curDir = GetCurrentDir();
    curDir[0] = '\0';

    if (IsRelativePath(path))
        std::strcpy(curDir, reinterpret_cast<const char*>(Core::Rebase(0x010F15A0)));

    if (path[0] != '\0')
    {
        std::strcat(curDir, path);
        const size_t pathLen = std::strlen(path);
        if (path[pathLen - 1] != '\\' && path[pathLen - 1] != '/')
            std::strcat(curDir, reinterpret_cast<const char*>(Core::Rebase(0x00D5383C)));
    }

    SetDeviceSearchPath(reinterpret_cast<void*>(Core::Rebase(0x0108A3C0)), curDir);
    Core::Hook::CallMethod<void>(0x005BC2D0, csLock);
}

// 0x007B25F0
void __cdecl CFileMgr::SetDirRgsc(const char* subDir)
{
    uint8_t csLock[8]{};
    Core::Hook::CallMethod<void>(
        0x005BC2A0,
        csLock,
        reinterpret_cast<void*>(Core::Rebase(0x010F3EA8)));

    char* curDir = GetCurrentDir();
    std::strcpy(curDir, reinterpret_cast<const char*>(Core::Rebase(0x010F1FA0)));

    if (subDir[0] != '\0')
    {
        std::strcat(curDir, subDir);
        const size_t len = std::strlen(subDir);
        if (subDir[len - 1] != '\\' && subDir[len - 1] != '/')
            std::strcat(curDir, reinterpret_cast<const char*>(Core::Rebase(0x00D53B9C)));

        if (!PathFileExistsA(curDir))
            SHCreateDirectoryExA(nullptr, curDir, nullptr);
    }

    SetDeviceSearchPath(reinterpret_cast<void*>(Core::Rebase(0x0108A3C0)), curDir);
    Core::Hook::CallMethod<void>(0x005BC2D0, csLock);
}

// 0x7B26F0
int32 __cdecl CFileMgr::LoadFile(const char* path, uint8* outBuffer)
{
    void* device = reinterpret_cast<void*>(Core::Rebase(0x108A3C0));
    auto* stream = Core::Hook::CallMethod<rage::fiStream*>(
        0x5B2740, device, path, reinterpret_cast<const void*>(Core::Rebase(0xD53517)), 0, 1);
    if (!stream)
        return -1;

    const int32 size = stream->Size();
    stream->Read(outBuffer, size);
    outBuffer[size] = 0;
    stream->Close();
    return size;
}

// 0x7B2740
rage::fiStream* __cdecl CFileMgr::OpenFile(const char* path, const char* mode)
{
    void* device = reinterpret_cast<void*>(Core::Rebase(0x108A3C0));
    uint8 readOnly = 1;
    bool isWrite = false;

    if (mode && *mode)
    {
        for (const char* p = mode; *p; ++p)
        {
            if (*p == 'a')
                readOnly = 0;
            else if (*p == 'w')
                isWrite = true;
        }
        if (isWrite)
        {
            return Core::Hook::CallMethod<rage::fiStream*>(
                0x5B27B0, device, path, reinterpret_cast<const void*>(Core::Rebase(0xD53521)), 0);
        }
    }

    char fullPath[256];
    std::strcpy(fullPath, GetCurrentDir());
    std::strcat(fullPath, path);
    _strlwr(fullPath);

    return Core::Hook::CallMethod<rage::fiStream*>(
        0x5B2740, device, path, reinterpret_cast<const void*>(Core::Rebase(0xD53522)), 0, static_cast<int32>(readOnly));
}

// 0x7B2850
rage::fiStream* __cdecl CFileMgr::OpenFileForWriting(const char* path)
{
    return OpenFile(path, reinterpret_cast<const char*>(Core::Rebase(0xD53BA0)));
}

// 0x7B2870
rage::fiStream* __cdecl CFileMgr::OpenFileForAppending(const char* path)
{
    rage::fiStream* stream = OpenFile(path, reinterpret_cast<const char*>(Core::Rebase(0xD53BA4)));
    if (stream)
    {
        const int32 size = stream->Size();
        stream->Seek(size);
    }
    return stream;
}

// 0x7B28A0
int32 __cdecl CFileMgr::Read(rage::fiStream* file, void* buffer, int32 size)
{
    return file->Read(buffer, size);
}

// 0x7B28C0
int32 __cdecl CFileMgr::Write(rage::fiStream* file, const void* buffer, int32 size)
{
    return file->Write(buffer, size);
}

// 0x7B28E0
int32 __cdecl CFileMgr::Seek(rage::fiStream* file, int32 offset)
{
    return file->Seek(offset);
}

// 0x7B28F0
uint8 __cdecl CFileMgr::ReadLine(rage::fiStream* file, char* buffer, int32 maxLen)
{
    const int32 len = rage::fiStream::ReadLineTrimmed(buffer, maxLen - 1, file);
    if (!len)
    {
        if (file->Tell() >= file->Size())
            return 0;
    }

    int32 i = 0;
    if (len > 0)
    {
        while (i < len)
        {
            const char ch = buffer[i];
            if (ch == '\0')
                return 1;
            if (ch == '\n')
                break;
            if (ch == '\r')
                buffer[i] = '\0';
            ++i;
        }
    }
    buffer[i] = '\0';
    return 1;
}

// 0x7B2960
char* __cdecl CFileMgr::LoadLine(rage::fiStream* file, uint8 replaceControlChars)
{
    char* buf = GetLineBuffer();
    if (!ReadLine(file, buf, 1024))
        return nullptr;

    if (buf[0] != '\0' && replaceControlChars)
    {
        for (char* p = buf; *p != '\0'; ++p)
        {
            if ((*p < ' ' && *p >= 0) || *p == ',')
                *p = ' ';
        }
    }

    while (*buf == ' ')
        ++buf;

    return buf;
}

// 0x7B29E0
int32 __cdecl CFileMgr::CloseFile(rage::fiStream* file)
{
    return file->Close();
}

// 0x7B29F0
int32 __cdecl CFileMgr::GetFileLength(rage::fiStream* file)
{
    return file->Size();
}

// 0x7B2A00
int32 __cdecl CFileMgr::Tell(rage::fiStream* file)
{
    return file->Tell();
}

// 0x007B2470
long __cdecl CFileMgr::InitMyDocumentsPaths() {
    auto* docsA = reinterpret_cast<char*>(Core::Rebase(0x010F1BA0));
    auto* baseDocsA = reinterpret_cast<char*>(Core::Rebase(0x010F1DA0));
    const int episode = Core::StaticRef<int>(0x010F8078);

    if (SHGetFolderPathA(nullptr, CSIDL_PERSONAL, nullptr, 0, docsA) >= 0) {
        if (episode == 0 || episode == 1 || episode == 2) {
            AppendEpisodePathA(docsA, baseDocsA, episode);
        }
    }

    auto* docsW = reinterpret_cast<wchar_t*>(Core::Rebase(0x010F29A0));
    auto* baseDocsW = reinterpret_cast<wchar_t*>(Core::Rebase(0x010F2DA0));
    const HRESULT hr = SHGetFolderPathW(nullptr, CSIDL_PERSONAL, nullptr, 0, docsW);
    if (hr >= 0) {
        const int epW = Core::StaticRef<int>(0x010F8078);
        if (epW == 0 || epW == 1 || epW == 2) {
            AppendEpisodePathW(docsW, baseDocsW, epW);
            return 1;
        }
        return epW;
    }
    return hr;
}

// 0x007B2A10
int __cdecl CFileMgr::FindClipEpisode(const char* clipName) {
    char docsRoot[512]{};
    if (SHGetFolderPathA(nullptr, CSIDL_PERSONAL, nullptr, 0, docsRoot) < 0) {
        return -1;
    }

    if (TryOpenClipInFolder(docsRoot, "Rockstar Games\\GTA IV\\Videos\\Clips", clipName, 0x00D53523, 0x00D5353B)) {
        return 0;
    }
    if (TryOpenClipInFolder(docsRoot, "Rockstar Games\\TLaD\\Videos\\Clips", clipName, 0x00D5354A, 0x00D5354B)) {
        return 1;
    }
    if (TryOpenClipInFolder(docsRoot, "Rockstar Games\\TBoGT\\Videos\\Clips", clipName, 0x00D5355B, 0x00D5355E)) {
        return 2;
    }
    return -1;
}

// 0x007B2CE0
int __cdecl CFileMgr::MountCommonDevices() {
    char commonDir[512]{};
    char platformDir[512]{};
    char audioDir[512]{};

    std::memcpy(commonDir, "common/", 8);
    std::memcpy(platformDir, "pc/", 4);
    std::memcpy(audioDir, "pc/audio/", 10);

    MountLocalDevicePath(reinterpret_cast<void*>(Core::Rebase(0x00F0EC08)), commonDir, 0);
    MountLocalDeviceAlias(reinterpret_cast<void*>(Core::Rebase(0x00F0EC08)), "common:/");

    MountLocalDevicePath(reinterpret_cast<void*>(Core::Rebase(0x00F0F028)), commonDir, 0);
    MountLocalDeviceAlias(reinterpret_cast<void*>(Core::Rebase(0x00F0F028)), "commonimg:/");

    MountLocalDevicePath(reinterpret_cast<void*>(Core::Rebase(0x00F0E9F8)), platformDir, 0);
    MountLocalDeviceAlias(reinterpret_cast<void*>(Core::Rebase(0x00F0E9F8)), "platform:/");

    MountLocalDevicePath(reinterpret_cast<void*>(Core::Rebase(0x00F0EE18)), platformDir, 0);
    MountLocalDeviceAlias(reinterpret_cast<void*>(Core::Rebase(0x00F0EE18)), "platformimg:/");

    MountLocalDevicePath(reinterpret_cast<void*>(Core::Rebase(0x00F0F238)), audioDir, 1);
    return static_cast<int>(MountLocalDeviceAlias(reinterpret_cast<void*>(Core::Rebase(0x00F0F238)), "audio:/"));
}

// 0x007B2DF0
long __cdecl CFileMgr::Initialise() {
    auto* rootBuf = reinterpret_cast<char*>(Core::Rebase(0x010F15A0));
    std::strcpy(rootBuf, GetRootDir());

    auto* deviceMgr = reinterpret_cast<void*>(Core::Rebase(0x0108A3C0));
    SetDeviceSearchPath(deviceMgr, rootBuf);

    Core::StaticRef<uintptr_t>(0x01849DF0) = reinterpret_cast<uintptr_t>(&FileMgrNoopCallback);
    MountCommonDevices();

    if (CheckDeviceFileExists(deviceMgr, "update", reinterpret_cast<const char*>(Core::Rebase(0x00D53516))) != 0) {
        MountUpdateArchive(rootBuf);
    } else {
        MountUpdateArchive(nullptr);
    }

    Core::StaticRef<uintptr_t>(0x01849DF0) = reinterpret_cast<uintptr_t>(&FileMgrNoopCallback);
    if (GetCurrentDirectoryA(512, rootBuf) == 0) {
        rootBuf[0] = '\0';
    }
    const size_t rootLen = std::strlen(rootBuf);
    rootBuf[rootLen] = '\\';
    rootBuf[rootLen + 1] = '\0';

    const int episode = Core::StaticRef<int>(0x010F8078);

    auto* localAppA = reinterpret_cast<char*>(Core::Rebase(0x010F17A0));
    auto* baseLocalAppA = reinterpret_cast<char*>(Core::Rebase(0x010F19A0));
    if (SHGetFolderPathA(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, localAppA) >= 0) {
        if (episode == 0 || episode == 1 || episode == 2) {
            AppendEpisodePathA(localAppA, baseLocalAppA, episode);
        }
    }

    auto* docsA = reinterpret_cast<char*>(Core::Rebase(0x010F1BA0));
    auto* baseDocsA = reinterpret_cast<char*>(Core::Rebase(0x010F1DA0));
    if (SHGetFolderPathA(nullptr, CSIDL_PERSONAL, nullptr, 0, docsA) >= 0) {
        if (episode == 0 || episode == 1 || episode == 2) {
            AppendEpisodePathA(docsA, baseDocsA, episode);
        }
    }

    auto* rgscA = reinterpret_cast<char*>(Core::Rebase(0x010F1FA0));
    if (SHGetFolderPathA(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, rgscA) >= 0) {
        PathAppendA(rgscA, "Rockstar Games\\RGSC\\");
    }

    auto* localAppW = reinterpret_cast<wchar_t*>(Core::Rebase(0x010F21A0));
    auto* baseLocalAppW = reinterpret_cast<wchar_t*>(Core::Rebase(0x010F25A0));
    if (SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, localAppW) >= 0) {
        baseLocalAppW[0] = L'\0';
        PathAppendW(baseLocalAppW, localAppW);
        PathAppendW(baseLocalAppW, L"Rockstar Games\\GTA IV\\");
        PathAppendW(localAppW, L"Rockstar Games\\GTA IV\\");
    }

    auto* docsW = reinterpret_cast<wchar_t*>(Core::Rebase(0x010F29A0));
    auto* baseDocsW = reinterpret_cast<wchar_t*>(Core::Rebase(0x010F2DA0));
    if (SHGetFolderPathW(nullptr, CSIDL_PERSONAL, nullptr, 0, docsW) >= 0) {
        const int epW = Core::StaticRef<int>(0x010F8078);
        if (epW == 0 || epW == 1 || epW == 2) {
            AppendEpisodePathW(docsW, baseDocsW, epW);
        }
    }

    auto* rgscW = reinterpret_cast<wchar_t*>(Core::Rebase(0x010F31A0));
    const HRESULT hr = SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, rgscW);
    if (hr >= 0) {
        return PathAppendW(rgscW, L"Rockstar Games\\RGSC\\") ? 1 : 0;
    }
    return hr;
}

namespace CFileMgrAux {

// 0x007B1EF0
void* __fastcall HttpUploaderCtor(void* self, void* /*edx*/, uint8_t createThread) {
    auto* uploader = static_cast<CHttpUploader*>(self);

    uploader->m_arr14  = {};
    uploader->m_arr1C  = {};
    uploader->m_arr24  = {};
    uploader->m_arr3C  = {};
    uploader->m_arrA0  = {};
    uploader->m_arr1AC = {};
    uploader->m_arr1B4 = {};

    uploader->m_pBuf0 = static_cast<char*>(RageAlloc(0x80));
    uploader->m_pBuf0[0] = '\0';

    uploader->m_pBuf1 = static_cast<char*>(RageAlloc(0x80));
    uploader->m_pBuf1[0] = '\0';

    uploader->m_pBuf2 = static_cast<char*>(RageAlloc(0x40));
    uploader->m_pBuf2[0] = '\0';

    uploader->m_nUnk2C = 0;
    uploader->m_nUnk30 = 0;
    uploader->m_nUnk10 = 0;
    uploader->m_nUnk34 = 0;
    uploader->m_nUnk38 = 0;
    uploader->m_nUnk44 = 0;
    uploader->m_nUnk94 = 0;
    uploader->m_nUnk6C = 0;
    uploader->m_nUnk0C = 0;
    uploader->m_nUnkA8 = 0;
    uploader->m_nUnkA9 = 0;
    uploader->m_nUnk98 = 0;

    CFileMgr::SetDirRgsc(reinterpret_cast<const char*>(Core::Rebase(0x00D529DF)));

    void* userInfoStream = LoadUserInfoMemStream();
    if (userInfoStream != nullptr) {
        Core::Hook::CallMethod<void>(
            0x007AF950,
            uploader,
            "userinfo",
            reinterpret_cast<void*>(Core::Rebase(0x00D52BB4)),
            userInfoStream);
    }

    uploader->m_bCreateThread = createThread;
    if (createThread != 0) {
        uploader->m_nUnk1CC = 0;
        const int invalidThread = Core::StaticRef<int>(0x00E3447C);
        uploader->m_nThreadId = invalidThread;

        HANDLE sem1 = CreateSemaphoreA(nullptr, 0, 0x7FFF, nullptr);
        uploader->m_hSemaphore1 = sem1;
        HANDLE sem2 = CreateSemaphoreA(nullptr, 0, 0x7FFF, nullptr);
        uploader->m_hSemaphore2 = sem2;

        if (sem2 != nullptr && sem1 != nullptr) {
            const int threadId = Core::Hook::Call<int>(
                0x005A87C0,
                static_cast<uintptr_t>(Core::Rebase(0x007B1E70)),
                uploader,
                0x4000u,
                0,
                "Http Uploading",
                1,
                0);
            uploader->m_nThreadId = threadId;
            if (threadId != invalidThread && uploader->m_hSemaphore1 != nullptr) {
                WaitForSingleObject(uploader->m_hSemaphore1, INFINITE);
            }
        }

        if (uploader->m_nThreadId == invalidThread) {
            if (uploader->m_hSemaphore1 != nullptr) {
                CloseHandle(uploader->m_hSemaphore1);
                uploader->m_hSemaphore1 = nullptr;
            }
            if (uploader->m_hSemaphore2 != nullptr) {
                CloseHandle(uploader->m_hSemaphore2);
                uploader->m_hSemaphore2 = nullptr;
            }
        }
    }

    return uploader;
}

void InstallHooks() {
    Core::Hook::Install(0x007B1EF0, &HttpUploaderCtor);
}

} // namespace CFileMgrAux
