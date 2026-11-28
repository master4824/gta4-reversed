#include "StdInc.h"
#include "Game/FileMgr.h"
#include "Core/Hook.h"
#include "Core/Log.h"
#include <Windows.h>
#include <ShlObj.h>
#include <Shlwapi.h>
#include <cstring>

namespace
{
    template <typename T>
    T& Ref(uintptr_t addr) {
        return *reinterpret_cast<T*>(Core::Rebase(addr));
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
        Core::Hook::Call<char*>(0x00D0ECA0, path, docsRoot, 511);
        path[511] = '\0';
        PathAppendA(path, subFolder);

        if (!PathFileExistsA(path)) {
            return false;
        }

        Core::Hook::CallMethod<void>(0x005B2190, reinterpret_cast<void*>(Core::Rebase(0x0108A3C0)), path);

        if (Core::Hook::Call<const char*>(0x00D0E9E0, clipName, ".cli") != nullptr) {
            Core::Hook::Call<int>(0x00D0C8E4, path, "%s", clipName);
        } else {
            Core::Hook::Call<int>(0x00D0C8E4, path, "%s.cli", clipName);
        }

        auto* stream = Core::Hook::Call<rage::fiStream*>(0x007B2740, path, "rb");
        if (stream != nullptr) {
            Core::Hook::Call<int>(0x007B29E0, stream);
            Core::Hook::Call<int>(0x007B20F0, reinterpret_cast<char*>(Core::Rebase(resetPathOnHit)));
            return true;
        }

        Core::Hook::Call<int>(0x007B20F0, reinterpret_cast<char*>(Core::Rebase(resetPathOnMiss)));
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

    Core::Log::Info("CFileMgr hooks installed (14 functions)");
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
    const char* curDir = GetCurrentDir();
    size_t i = 0;
    do
    {
        fullPath[i] = curDir[i];
    }
    while (curDir[i++] != '\0');

    const size_t pathLen = std::strlen(path) + 1;
    std::memcpy(fullPath + i - 1, path, pathLen);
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

// --- Merged from part_1_answer.txt ---
long __cdecl CFileMgr::InitMyDocumentsPaths() {
    auto* docsA = reinterpret_cast<char*>(Core::Rebase(0x010F1BA0));
    auto* baseDocsA = reinterpret_cast<char*>(Core::Rebase(0x010F1DA0));
    const int episode = Ref<int>(0x010F8078);

    if (SHGetFolderPathA(nullptr, CSIDL_PERSONAL, nullptr, 0, docsA) >= 0) {
        if (episode == 0 || episode == 1 || episode == 2) {
            AppendEpisodePathA(docsA, baseDocsA, episode);
        }
    }

    auto* docsW = reinterpret_cast<wchar_t*>(Core::Rebase(0x010F29A0));
    auto* baseDocsW = reinterpret_cast<wchar_t*>(Core::Rebase(0x010F2DA0));
    const HRESULT hr = SHGetFolderPathW(nullptr, CSIDL_PERSONAL, nullptr, 0, docsW);
    if (hr >= 0) {
        const int epW = Ref<int>(0x010F8078);
        if (epW == 0 || epW == 1 || epW == 2) {
            AppendEpisodePathW(docsW, baseDocsW, epW);
            return 1;
        }
        return epW;
    }
    return hr;
}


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

int __cdecl CFileMgr::MountCommonDevices() {
    char commonDir[512]{};
    char platformDir[512]{};
    char audioDir[512]{};

    std::memcpy(commonDir, "common/", 8);
    std::memcpy(platformDir, "pc/", 4);
    std::memcpy(audioDir, "pc/audio/", 10);

    Core::Hook::CallMethod<void>(0x005B43F0, reinterpret_cast<void*>(Core::Rebase(0x00F0EC08)), commonDir, 0);
    Core::Hook::CallMethod<void>(0x005B4480, reinterpret_cast<void*>(Core::Rebase(0x00F0EC08)), "common:/");

    Core::Hook::CallMethod<void>(0x005B43F0, reinterpret_cast<void*>(Core::Rebase(0x00F0F028)), commonDir, 0);
    Core::Hook::CallMethod<void>(0x005B4480, reinterpret_cast<void*>(Core::Rebase(0x00F0F028)), "commonimg:/");

    Core::Hook::CallMethod<void>(0x005B43F0, reinterpret_cast<void*>(Core::Rebase(0x00F0E9F8)), platformDir, 0);
    Core::Hook::CallMethod<void>(0x005B4480, reinterpret_cast<void*>(Core::Rebase(0x00F0E9F8)), "platform:/");

    Core::Hook::CallMethod<void>(0x005B43F0, reinterpret_cast<void*>(Core::Rebase(0x00F0EE18)), platformDir, 0);
    Core::Hook::CallMethod<void>(0x005B4480, reinterpret_cast<void*>(Core::Rebase(0x00F0EE18)), "platformimg:/");

    Core::Hook::CallMethod<void>(0x005B43F0, reinterpret_cast<void*>(Core::Rebase(0x00F0F238)), audioDir, 1);
    return Core::Hook::CallMethod<int>(0x005B4480, reinterpret_cast<void*>(Core::Rebase(0x00F0F238)), "audio:/");
}

long __cdecl CFileMgr::Initialise() {
    auto* rootBuf = reinterpret_cast<char*>(Core::Rebase(0x010F15A0));
    const char* rootDir = GetRootDir();
    size_t idx = 0;
    do {
        rootBuf[idx] = rootDir[idx];
    } while (rootDir[idx++] != '\0');

    auto* deviceMgr = reinterpret_cast<void*>(Core::Rebase(0x0108A3C0));
    Core::Hook::CallMethod<void>(0x005B2190, deviceMgr, rootBuf);

    Ref<uintptr_t>(0x01849DF0) = reinterpret_cast<uintptr_t>(&FileMgrNoopCallback);
    MountCommonDevices();

    if (Core::Hook::CallMethod<uint8_t>(0x005B27F0, deviceMgr, "update", reinterpret_cast<const char*>(Core::Rebase(0x00D53516))) != 0) {
        Core::Hook::Call<void>(0x005ABC20, rootBuf);
    } else {
        Core::Hook::Call<void>(0x005ABC20, static_cast<char*>(nullptr));
    }

    Ref<uintptr_t>(0x01849DF0) = reinterpret_cast<uintptr_t>(&FileMgrNoopCallback);
    Core::Hook::Call<char*>(0x00D11683, rootBuf, 512);
    const size_t rootLen = std::strlen(rootBuf);
    rootBuf[rootLen] = '\\';
    rootBuf[rootLen + 1] = '\0';

    const int episode = Ref<int>(0x010F8078);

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
        const int epW = Ref<int>(0x010F8078);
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

void* __fastcall HttpUploaderCtor(void* self, void* /*edx*/, uint8_t createThread) {
    auto* obj = static_cast<uint8_t*>(self);

    *reinterpret_cast<uint32_t*>(obj + 0x14) = 0;
    *reinterpret_cast<uint16_t*>(obj + 0x18) = 0;
    *reinterpret_cast<uint16_t*>(obj + 0x1A) = 0;
    *reinterpret_cast<uint32_t*>(obj + 0x1C) = 0;
    *reinterpret_cast<uint16_t*>(obj + 0x20) = 0;
    *reinterpret_cast<uint16_t*>(obj + 0x22) = 0;
    *reinterpret_cast<uint32_t*>(obj + 0x24) = 0;
    *reinterpret_cast<uint16_t*>(obj + 0x28) = 0;
    *reinterpret_cast<uint16_t*>(obj + 0x2A) = 0;
    *reinterpret_cast<uint32_t*>(obj + 0x3C) = 0;
    *reinterpret_cast<uint16_t*>(obj + 0x40) = 0;
    *reinterpret_cast<uint16_t*>(obj + 0x42) = 0;
    *reinterpret_cast<uint32_t*>(obj + 0xA0) = 0;
    *reinterpret_cast<uint16_t*>(obj + 0xA4) = 0;
    *reinterpret_cast<uint16_t*>(obj + 0xA6) = 0;
    *reinterpret_cast<uint32_t*>(obj + 0x1AC) = 0;
    *reinterpret_cast<uint16_t*>(obj + 0x1B0) = 0;
    *reinterpret_cast<uint16_t*>(obj + 0x1B2) = 0;
    *reinterpret_cast<uint32_t*>(obj + 0x1B4) = 0;
    *reinterpret_cast<uint16_t*>(obj + 0x1B8) = 0;
    *reinterpret_cast<uint16_t*>(obj + 0x1BA) = 0;

    auto* buf0 = Core::Hook::Call<char*>(0x004011D0, 0x80);
    *reinterpret_cast<char**>(obj + 0x00) = buf0;
    *buf0 = '\0';

    auto* buf1 = Core::Hook::Call<char*>(0x004011D0, 0x80);
    *reinterpret_cast<char**>(obj + 0x04) = buf1;
    *buf1 = '\0';

    auto* buf2 = Core::Hook::Call<char*>(0x004011D0, 0x40);
    *reinterpret_cast<char**>(obj + 0x08) = buf2;
    *buf2 = '\0';

    *reinterpret_cast<uint32_t*>(obj + 0x2C) = 0;
    *reinterpret_cast<uint32_t*>(obj + 0x30) = 0;
    *reinterpret_cast<uint32_t*>(obj + 0x10) = 0;
    *reinterpret_cast<uint32_t*>(obj + 0x34) = 0;
    *reinterpret_cast<uint32_t*>(obj + 0x38) = 0;
    obj[0x44] = 0;
    obj[0x94] = 0;
    obj[0x6C] = 0;
    *reinterpret_cast<uint32_t*>(obj + 0x0C) = 0;
    obj[0xA8] = 0;
    obj[0xA9] = 0;
    *reinterpret_cast<uint32_t*>(obj + 0x98) = 0;

    Core::Hook::Call<int>(0x007B25F0, reinterpret_cast<const char*>(Core::Rebase(0x00D529DF)));

    void* userInfoStream = Core::Hook::Call<void*>(0x007AF280);
    if (userInfoStream != nullptr) {
        Core::Hook::CallMethod<void>(
            0x007AF950,
            obj,
            "userinfo",
            reinterpret_cast<void*>(Core::Rebase(0x00D52BB4)),
            userInfoStream);
    }

    obj[0x1BC] = createThread;
    if (createThread != 0) {
        obj[0x1CC] = 0;
        const int invalidThread = Ref<int>(0x00E3447C);
        *reinterpret_cast<int*>(obj + 0x1C0) = invalidThread;

        void* sem1 = Core::Hook::Call<void*>(0x005A8650, 0);
        *reinterpret_cast<void**>(obj + 0x1C4) = sem1;
        void* sem2 = Core::Hook::Call<void*>(0x005A8650, 0);
        *reinterpret_cast<void**>(obj + 0x1C8) = sem2;

        if (sem2 != nullptr && sem1 != nullptr) {
            const int threadId = Core::Hook::Call<int>(
                0x005A87C0,
                static_cast<uintptr_t>(Core::Rebase(0x007B1E70)),
                obj,
                0x4000u,
                0,
                "Http Uploading",
                1,
                0);
            *reinterpret_cast<int*>(obj + 0x1C0) = threadId;
            if (threadId != Ref<int>(0x00E3447C)) {
                Core::Hook::Call<void>(0x005A8690, *reinterpret_cast<void**>(obj + 0x1C4));
            }
        }

        if (*reinterpret_cast<int*>(obj + 0x1C0) == Ref<int>(0x00E3447C)) {
            void*& s1 = *reinterpret_cast<void**>(obj + 0x1C4);
            if (s1 != nullptr) {
                Core::Hook::Call<void>(0x005A86F0, s1);
                s1 = nullptr;
            }
            void*& s2 = *reinterpret_cast<void**>(obj + 0x1C8);
            if (s2 != nullptr) {
                Core::Hook::Call<void>(0x005A86F0, s2);
                s2 = nullptr;
            }
        }
    }

    return obj;
}

void InstallHooks() {
    Core::Hook::Install(0x007B1EF0, &HttpUploaderCtor);
}

} // namespace CFileMgrAux
