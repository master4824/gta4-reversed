#include "StdInc.h"
#include "Game/EventHandler.h"
#include "Core/Hook.h"
#include "Core/Log.h"

#include <cstring>

namespace Game
{

namespace
{

constexpr uintptr_t VTABLE_CEventHandler     = 0x00D8D214;
constexpr uintptr_t VTABLE_CEventGroup       = 0x00D90084;
constexpr uintptr_t VTABLE_CEventGlobalGroup = 0x00D9008C;

inline uint32_t PackARGB(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    return static_cast<uint32_t>(b) |
           ((static_cast<uint32_t>(g) |
             ((static_cast<uint32_t>(r) | (static_cast<uint32_t>(a) << 8)) << 8)) << 8);
}

// 0x00A6DD60 — ReturnZero_4 (__stdcall)
uint8_t __stdcall ReturnZero_4_Hook(int, int, int, int) { return 0; }
// 0x00A6DD70 — ReturnZero_3 (__stdcall)
uint8_t __stdcall ReturnZero_3_Hook(int, int, int) { return 0; }
// 0x00A6DD80 — ReturnZero_2 (__stdcall)
uint8_t __stdcall ReturnZero_2_Hook(int, int) { return 0; }

// 0x00A6E230 — GetScreenAspectRatio
double __cdecl GetScreenAspectRatio_Hook()
{
    return Core::Hook::CallMethod<double>(0x007B4110, &Core::StaticRef<uint8_t>(0x010F47E0), static_cast<uint8_t>(1));
}

// 0x00A6E240 — RegisterScriptCorona (__cdecl)
int __cdecl RegisterScriptCorona_Hook(
    float x, float y, float z, float size,
    int /*unused5*/, int /*unused6*/,
    uint8_t r, uint8_t g, uint8_t b)
{
    alignas(16) EvVec4 pos = { x, y, z, 0.0f };
    const int32_t ix = static_cast<int32_t>(static_cast<int64_t>(x - (-3000.0f)));
    const int32_t iy = static_cast<int32_t>(static_cast<int64_t>((y - (-3000.0f)) * -12001.0f));
    const int32_t coronaId = ix - iy;

    // ASM pushes 15 dwords (0x3C bytes): extra trailing 0 at arg_38
    return Core::Hook::Call<int>(
        0x007E1970,
        coronaId,
        static_cast<uint32_t>(r),
        static_cast<uint32_t>(g),
        static_cast<uint32_t>(b),
        20.0f,
        &pos,
        size * 10.0f,
        450.0f,
        1.5f,
        0,
        4.0f,
        0,
        0,
        0,
        0);
}

// 0x00A6E330 — DrawLightWithRange (__cdecl)
int __cdecl DrawLightWithRange_Hook(float x, float y, float z, int r, int g, int b, float range, float intensity)
{
    const int threadId = Core::Hook::Call<int>(0x00804230);
    alignas(16) EvVec4 color = { static_cast<float>(r) * 0.00390625f, static_cast<float>(g) * 0.00390625f, static_cast<float>(b) * 0.00390625f, 0.0f };
    alignas(16) EvVec4 pos   = { x, y, z, 0.0f };
    alignas(16) EvVec4 dirY  = { 0.0f, 1.0f, 0.0f, 0.0f };
    alignas(16) EvVec4 dirZ  = { 0.0f, 0.0f, 1.0f, 0.0f };

    return Core::Hook::Call<int>(
        0x008C60E0,
        0, 0, 0x201,
        &dirZ, &dirY, &pos, &color,
        intensity, 0,
        Core::StaticRef<int>(0x00F22284),
        range, range * 0.5f, range,
        -1, 0, threadId);
}

// 0x00A6E420 — DrawCheckpoint (__cdecl)
int __cdecl DrawCheckpoint_Hook(float x, float y, float z, float radius)
{
    if (z <= -100.0f)
        z = static_cast<float>(Core::Hook::Call<double>(0x009943A0, x, y, 4));
    alignas(16) EvVec4 pos = { x, y, z, 0.0f };
    return Core::Hook::Call<int>(0x00803460, 1, &pos, radius, 0xFF, 0, 0x80, 0xB2, 0);
}

// 0x00A6E4B0 — CreateScriptCheckpoint (__cdecl)
int __cdecl CreateScriptCheckpoint_Hook(float x, float y, float z, float radius, uint32_t handle)
{
    if (z <= -100.0f)
        z = static_cast<float>(Core::Hook::Call<double>(0x009943A0, x, y, 4));
    alignas(16) EvVec4 pos = { x, y, z, 0.0f };
    Core::Hook::Call<int>(0x008089E0, handle, static_cast<uint32_t>(0));
    return Core::Hook::Call<int>(0x00808FF0, 0, &pos, radius);
}

// 0x00A6E540 — DrawDebugSphereOrBox (__cdecl)
int __cdecl DrawDebugSphereOrBox_Hook(
    float x, float y, float z, float radius, float a5,
    uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    Core::StaticRef<uint8_t>(0x0118F0FA) = 1;
    Core::StaticRef<uint32_t>(0x0118F104) = PackARGB(r, g, b, a);
    return Core::Hook::Call<int>(0x00807420, x, y, z, radius, radius, a5, static_cast<uint32_t>(1), 0x0B);
}

// 0x00A6E5B0 — CreateScriptSearchlight (__cdecl)
int __cdecl CreateScriptSearchlight_Hook(int id, float x1, float y1, float z1, float x2, float y2, float z2, float radius)
{
    const int handle = Core::Hook::Call<int>(0x00808B70, x1, y1, z1, x2, y2, z2, radius, id);
    if (handle >= 0)
    {
        void* cleanup = Core::StaticRef<void*>(0x01544AD0);
        const int thread = Core::Hook::Call<int>(0x00804230);
        Core::Hook::CallMethod<void>(0x00926C60, cleanup, handle, 0x0B, thread, 0, 0);
    }
    return handle;
}

// 0x00A6E630 — DeleteScriptSearchlight (__cdecl)
int __cdecl DeleteScriptSearchlight_Hook(int handle)
{
    Core::Hook::Call<void>(0x00808C00, handle);
    void* cleanup = Core::StaticRef<void*>(0x01544AD0);
    const int thread = Core::Hook::Call<int>(0x00804230);
    return Core::Hook::CallMethod<int>(0x009270C0, cleanup, handle, 0x0B, thread, 0);
}

// 0x00A6E660 — DrawCheckpointRGB (__cdecl)
int __cdecl DrawCheckpointRGB_Hook(float x, float y, float z, float radius, int r, int g, int b)
{
    alignas(16) EvVec4 pos = { x, y, z, 0.0f };
    return Core::Hook::Call<int>(0x00803460, 1, &pos, radius, r, g, b, 0xB2, 0);
}

// 0x00A6E6C0 — DrawCheckpointRGBA (__cdecl)
int __cdecl DrawCheckpointRGBA_Hook(float x, float y, float z, float radius, int r, int g, int b, int a)
{
    alignas(16) EvVec4 pos = { x, y, z, 0.0f };
    return Core::Hook::Call<int>(0x00803460, 1, &pos, radius, r, g, b, a, 0);
}

// 0x00A6E7C0 — IsWidescreen
int __cdecl IsWidescreen_Hook()
{
    return Core::Hook::CallMethod<int>(0x007B4270, &Core::StaticRef<uint8_t>(0x010F47E0));
}

// 0x00A6E7D0 — IsHighRes
int __cdecl IsHighRes_Hook()
{
    return Core::Hook::Call<int>(0x00620D90);
}

// 0x00A6E7F0 — SetSpriteMaskFlag
uint8_t __cdecl SetSpriteMaskFlag_Hook(uint8_t val)
{
    Core::StaticRef<uint8_t>(0x0118F0D1) = val;
    return val;
}

// 0x00A6E800 — SetSpriteActiveFlag
uint8_t __cdecl SetSpriteActiveFlag_Hook(uint8_t val)
{
    Core::StaticRef<uint8_t>(0x0118F0E1) = val;
    return val;
}

// 0x00A6E810 — SetupScriptSprite (__cdecl)
uint8_t __cdecl SetupScriptSprite_Hook(
    uint32_t texHandle,
    float cx, float cy, float w, float h, float rotDeg,
    uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    const uint32_t tex = Core::Hook::CallMethod<uint32_t>(0x00809400, &Core::StaticRef<uint8_t>(0x0118C2D0), texHandle);
    if (!tex)
    {
        Core::StaticRef<uint8_t>(0x0118F0E1) = 0;
        return 0;
    }

    auto& item = Core::StaticRef<EvScriptDrawItem>(0x00F1C918);
    item.textureOrType = tex;
    item.unk18         = Core::StaticRef<uint32_t>(0x01180320);
    item.unk1C         = Core::StaticRef<uint32_t>(0x0118F0CC);
    item.colorARGB     = PackARGB(r, g, b, a);
    item.unk24         = 0;

    const float hw = w * 0.5f;
    const float hh = h * 0.5f;
    item.x1          = cx - hw;
    item.y1          = cy - hh;
    item.x2          = cx + hw;
    item.y2          = cy + hh;
    item.rotationRad = rotDeg * 0.017453292f;

    uint8_t fl = (item.flags & 0xEDu) | 0x0Cu;
    const uint8_t maskBit = (fl ^ Core::StaticRef<uint8_t>(0x0118F0D1)) & 1u;
    fl = (fl ^ maskBit) & 0xBFu;
    item.flags = fl;
    return maskBit;
}

// 0x00A6E920 — PlayMovie
int __cdecl PlayMovie_Hook()    { return Core::Hook::CallMethod<int>(0x00854370, &Core::StaticRef<uint8_t>(0x011DE8E0)); }
// 0x00A6E930 — StopMovie
int __cdecl StopMovie_Hook()    { return Core::Hook::CallMethod<int>(0x00854350, &Core::StaticRef<uint8_t>(0x011DE8E0)); }
// 0x00A6E940 — ReleaseMovie
int __cdecl ReleaseMovie_Hook() { return Core::Hook::CallMethod<int>(0x00854F10, &Core::StaticRef<uint8_t>(0x011DE8E0)); }
// 0x00A6E950 — SetMovieTime
int __cdecl SetMovieTime_Hook(float t)   { return Core::Hook::CallMethod<int>(0x008542E0, &Core::StaticRef<uint8_t>(0x011DE8E0), t); }
// 0x00A6E970 — SetMovieVolume
int __cdecl SetMovieVolume_Hook(float v) { return Core::Hook::CallMethod<int>(0x00854300, &Core::StaticRef<uint8_t>(0x011DE8E0), v); }

// 0x00A6EA50 — SetHudVisibilityFlags
uint32_t* __cdecl SetHudVisibilityFlags_Hook(uint8_t a1, uint8_t a2, uint8_t a3, uint8_t a4)
{
    uintptr_t hud = Core::StaticRef<uintptr_t>(0x011E4E68);
    if (!hud)
        return nullptr;

    uint32_t* flags = reinterpret_cast<uint32_t*>(hud + 0x944);
    if (a1) *flags &= ~0x100u; else *flags |= 0x100u;
    if (a2) *flags &= ~0x200u; else *flags |= 0x200u;
    if (a3) *flags &= ~0x400u; else *flags |= 0x400u;
    if (a4) *flags &= ~0x1000u; else *flags |= 0x1000u;
    return flags;
}

// 0x00A6EB00 — GetTextureResolution
int __cdecl GetTextureResolution_Hook(uint32_t texHandle, int* outW, int* outH)
{
    *outH = -1;
    *outW = -1;
    void* tex = Core::Hook::CallMethod<void*>(0x00809400, &Core::StaticRef<uint8_t>(0x0118C2D0), texHandle);
    if (!tex)
        return 0;

    using GetDimFn = int(__thiscall*)(void*);
    auto* vt = *reinterpret_cast<GetDimFn**>(tex);
    *outW = vt[7](tex); // +0x1C
    const int h = vt[8](tex); // +0x20
    *outH = h;
    return h;
}

// 0x00A6EB50 — TriggerPtfx
int __cdecl TriggerPtfx_Hook(const char* name, float x, float y, float z, float rx, float ry, float rz, float scale)
{
    alignas(16) EvVec4 pos = { x, y, z, 0.0f };
    alignas(16) EvVec4 rot = { rx * 0.017453292f, ry * 0.017453292f, rz * 0.017453292f, 0.0f };
    const uint32_t hash = Core::Hook::Call<uint32_t>(0x005B1C30, name, 0u);
    return Core::Hook::CallMethod<int>(0x007C9E00, &Core::StaticRef<uint8_t>(0x0110A890), hash, nullptr, &pos, &rot, -1, scale);
}

// 0x00A6EBF0 — StartPtfx
int __cdecl StartPtfx_Hook(const char* name, float x, float y, float z, float rx, float ry, float rz, float scale)
{
    alignas(16) EvVec4 pos = { x, y, z, 0.0f };
    alignas(16) EvVec4 rot = { rx * 0.017453292f, ry * 0.017453292f, rz * 0.017453292f, 0.0f };
    const uint32_t hash = Core::Hook::Call<uint32_t>(0x005B1C30, name, 0u);
    const int handle = Core::Hook::CallMethod<int>(0x007C9F00, &Core::StaticRef<uint8_t>(0x0110A890), hash, nullptr, &pos, &rot, -1, scale);
    if (handle)
    {
        void* cleanup = Core::StaticRef<void*>(0x01544AD0);
        const int thread = Core::Hook::Call<int>(0x00804230);
        Core::Hook::CallMethod<void>(0x00926C60, cleanup, handle, 5, thread, 0, 0);
    }
    return handle;
}

// 0x00A6ECB0 — StopPtfx
int __cdecl StopPtfx_Hook(int handle)
{
    Core::Hook::CallMethod<int>(0x007C7970, &Core::StaticRef<uint8_t>(0x0110A890), handle);
    void* cleanup = Core::StaticRef<void*>(0x01544AD0);
    const int thread = Core::Hook::Call<int>(0x00804230);
    return Core::Hook::CallMethod<int>(0x009270C0, cleanup, handle, 5, thread, 0);
}

// 0x00A6ECE0 — UpdatePtfxOffset
int __cdecl UpdatePtfxOffset_Hook(int handle, float x, float y, float z, float rx, float ry, float rz)
{
    alignas(16) EvVec4 pos = { x, y, z, 0.0f };
    alignas(16) EvVec4 rot = { rx * 0.017453292f, ry * 0.017453292f, rz * 0.017453292f, 0.0f };
    return Core::Hook::CallMethod<int>(0x007C85A0, &Core::StaticRef<uint8_t>(0x0110A890), handle, &pos, &rot);
}

// 0x00A6ED60 — SetPtfxTint
int __cdecl SetPtfxTint_Hook(int handle, float r, float g, float b, float a)
{
    return Core::Hook::CallMethod<int>(0x007C8670, &Core::StaticRef<uint8_t>(0x0110A890), handle, r, g, b, a);
}

// 0x00A6EDA0 — SetPtfxEvolution
int __cdecl SetPtfxEvolution_Hook(int handle, const char* evoName, float val)
{
    return Core::Hook::CallMethod<int>(0x007C8780, &Core::StaticRef<uint8_t>(0x0110A890), handle, evoName, val);
}

// 0x00A6EDE0 — SetPtfxGlobalScale
void __cdecl SetPtfxGlobalScale_Hook(float scale)
{
    Core::StaticRef<float>(0x01111D8C) = scale;
}

// 0x00A6EE10 — ResetTimecycleModifier
uintptr_t __cdecl ResetTimecycleModifier_Hook()
{
    Core::Hook::Call<void>(0x00886AA0);
    const uintptr_t obj = Core::StaticRef<uintptr_t>(0x011E8F0C);
    *reinterpret_cast<int32_t*>(obj + 0x260) = 2;
    return obj;
}

// 0x00A6EE40 — SetPedLodFlag
uint8_t __cdecl SetPedLodFlag_Hook(uint8_t val)
{
    Core::StaticRef<uint8_t>(0x010F4C32) = val;
    return val;
}

// 0x00A6EE50 — RemoveDecalsInRange
int __cdecl RemoveDecalsInRange_Hook(float x, float y, float z, float radius)
{
    alignas(16) EvVec4 pos = { x, y, z, 0.0f };
    return Core::Hook::CallMethod<int>(0x00910500, &Core::StaticRef<uint8_t>(0x013DD760), &pos, radius, 0, 0);
}

// 0x00A6EEA0..0x00A6EED0 — Thunks
int __cdecl Thunk_PlayMovie_Hook()       { return PlayMovie_Hook(); }
int __cdecl Thunk_StopMovie_Hook()       { return StopMovie_Hook(); }
int __cdecl Thunk_ReleaseMovie_Hook()    { return ReleaseMovie_Hook(); }
uintptr_t __cdecl Thunk_ResetTimecycle_Hook() { return ResetTimecycleModifier_Hook(); }

// 0x00A6EEE0 — NativeDispatch_8ArgsRet
struct ScrNativeContext
{
    uint32_t* pReturn;
    uint32_t  nArgCount;
    uint32_t* pArgs;
};

int __cdecl NativeDispatch_8ArgsRet_Hook(
    int(__cdecl* fn)(uint32_t, float, float, float, float, float, float, float),
    ScrNativeContext* ctx)
{
    const uint32_t* a = ctx->pArgs;
    float f[7];
    std::memcpy(f, a + 1, sizeof(f));
    const int res = fn(a[0], f[0], f[1], f[2], f[3], f[4], f[5], f[6]);
    *ctx->pReturn = static_cast<uint32_t>(res);
    return res;
}

// 0x00A6EF80 — NativeDispatch_2Vec3 (ASM-verified: exactly 7 stack args, NOT 13)
int __cdecl NativeDispatch_2Vec3_Hook(
    int(__cdecl* fn)(uint32_t, float, float, float, float, float, float),
    ScrNativeContext* ctx)
{
    const uint32_t* a = ctx->pArgs;
    float f[6];
    std::memcpy(f, a + 1, sizeof(f));
    return fn(a[0], f[0], f[1], f[2], f[3], f[4], f[5]);
}

// 0x00A6F010 — NativeDispatch_14Args
int __cdecl NativeDispatch_14Args_Hook(
    int(__cdecl* fn)(uint32_t, float, float, float, float, float, float, float, float, float, uint32_t, uint32_t, uint32_t, uint32_t),
    ScrNativeContext* ctx)
{
    const uint32_t* a = ctx->pArgs;
    float f[9];
    std::memcpy(f, a + 1, sizeof(f));
    return fn(a[0], f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7], f[8], a[10], a[11], a[12], a[13]);
}

// 0x00A6F0E0 — DrawScriptRectMask
int __cdecl DrawScriptRectMask_Hook(float cx, float cy, float w, float h)
{
    const uint32_t bufIdx = Core::StaticRef<uint32_t>(0x010F9AC0);
    auto* bufs = &Core::StaticRef<EvScriptDrawBuffer>(0x0118F108);
    EvScriptDrawBuffer& buf = bufs[bufIdx];

    if (buf.count < 0xC8u)
    {
        EvScriptDrawItem& item = buf.items[buf.count];
        item.flags         = (item.flags & 0xF1u) | 0x10u;
        item.textureOrType = 0;
        const float hw     = w * 0.5f;
        const float hh     = h * 0.5f;
        item.x1            = cx - hw;
        item.y1            = cy - hh;
        item.x2            = cx + hw;
        item.y2            = cy + hh;
        item.rotationRad   = 0.0f;
        item.unk18         = Core::StaticRef<uint32_t>(0x01180320);
        item.unk24         = 0;
        item.flags        &= ~0x20u;
        item.unk1C         = Core::StaticRef<uint32_t>(0x0118F0CC);
        item.flags        ^= (item.flags ^ Core::StaticRef<uint8_t>(0x0118F0D1)) & 1u;
        ++buf.count;
        Core::StaticRef<uint8_t>(0x0118034E) = 1;
    }
    return static_cast<int>(bufIdx * sizeof(EvScriptDrawBuffer));
}

// 0x00A6F260 — DrawScriptRect
int __cdecl DrawScriptRect_Hook(float cx, float cy, float w, float h, uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    const uint32_t bufIdx = Core::StaticRef<uint32_t>(0x010F9AC0);
    auto* bufs = &Core::StaticRef<EvScriptDrawBuffer>(0x0118F108);
    EvScriptDrawBuffer& buf = bufs[bufIdx];

    if (buf.count < 0xC8u)
    {
        EvScriptDrawItem& item = buf.items[buf.count];
        item.flags         = (item.flags & 0xEBu) | 0x0Au;
        item.textureOrType = 0;
        const float hw     = w * 0.5f;
        const float hh     = h * 0.5f;
        item.x1            = cx - hw;
        item.y1            = cy - hh;
        item.x2            = cx + hw;
        item.y2            = cy + hh;
        item.rotationRad   = 0.0f;
        item.unk18         = Core::StaticRef<uint32_t>(0x01180320);
        item.colorARGB     = PackARGB(r, g, b, a);
        item.unk24         = 0;
        item.unk1C         = Core::StaticRef<uint32_t>(0x0118F0CC);
        item.flags        ^= (item.flags ^ Core::StaticRef<uint8_t>(0x0118F0D1)) & 1u;
        ++buf.count;
        Core::StaticRef<uint8_t>(0x0118034E) = 1;
    }
    return static_cast<int>(bufIdx * sizeof(EvScriptDrawBuffer));
}

// 0x00A6F3F0 — DrawScriptSpriteUV
int __cdecl DrawScriptSpriteUV_Hook(
    uint32_t texture, int /*unused*/,
    float cx, float cy, float w, float h, float rotDeg,
    uint8_t r, uint8_t g, uint8_t b, uint8_t a,
    uint8_t flagBit6, uint8_t typeBits,
    float u1, float v1, float u2, float v2)
{
    const uint32_t bufIdx = Core::StaticRef<uint32_t>(0x010F9AC0);
    auto* bufs = &Core::StaticRef<EvScriptDrawBuffer>(0x0118F108);
    EvScriptDrawBuffer& buf = bufs[bufIdx];

    if (buf.count < 0xC8u)
    {
        EvScriptDrawItem& item = buf.items[buf.count];
        item.flags        ^= (item.flags ^ static_cast<uint8_t>(typeBits << 1)) & 0x1Eu;
        item.textureOrType = texture;
        const float hw     = w * 0.5f;
        const float hh     = h * 0.5f;
        item.x1            = cx - hw;
        item.y1            = cy - hh;
        item.x2            = cx + hw;
        item.y2            = cy + hh;
        item.rotationRad   = rotDeg * 0.017453292f;
        item.unk18         = Core::StaticRef<uint32_t>(0x01180320);
        item.colorARGB     = PackARGB(r, g, b, a);
        item.unk24         = 0;
        item.unk1C         = Core::StaticRef<uint32_t>(0x0118F0CC);
        item.flags        ^= (item.flags ^ Core::StaticRef<uint8_t>(0x0118F0D1)) & 1u;
        item.flags        ^= (item.flags ^ static_cast<uint8_t>(flagBit6 << 6)) & 0x40u;
        item.u1            = u1;
        item.v1            = v1;
        item.u2            = u2;
        item.v2            = v2;
        ++buf.count;
        Core::StaticRef<uint8_t>(0x0118034E) = 1;
    }
    return static_cast<int>(bufIdx * sizeof(EvScriptDrawBuffer));
}

} // namespace

// ============================================================================
// CEventHandler
// ============================================================================

// 0x00A6DCD0
void* CEventHandler::ComputeGetOffBoatResponse_Impl(void* /*evt*/, void* /*currentTask*/, void* /*activeTask*/)
{
    void* pool = Core::StaticRef<void*>(0x0164B01C);
    void* mem = Core::Hook::CallMethod<void*>(0x00439CB0, pool);
    if (mem)
    {
        void* task = Core::Hook::CallMethod<void*>(0x009B86A0, mem, -1);
        m_pEventResponseTask = task;
        return task;
    }
    m_pEventResponseTask = nullptr;
    return nullptr;
}

// 0x00A6DD10
CEventHandler* CEventHandler::Ctor_Impl(void* ped)
{
    m_vftable = reinterpret_cast<void*>(Core::Rebase(VTABLE_CEventHandler));
    m_pPed = ped;
    m_history.m_pCurrentTask        = nullptr;
    m_history.m_pNonTempEvent       = nullptr;
    m_history.m_pTempEvent          = nullptr;
    m_history.m_pStoredNonTempEvent = nullptr;
    m_history.m_pMovementEvent      = nullptr;
    Core::Hook::CallMethod<void*>(0x00AB79F0, &m_movementHandler, ped);
    m_pPhysicalResponseTask = nullptr;
    m_pEventResponseTask    = nullptr;
    m_pSecondaryTask0       = nullptr;
    m_pSecondaryTask2       = nullptr;
    m_pSecondaryTask4       = nullptr;
    return this;
}

// 0x00A6DD90
int CEventHandler::Dtor_Impl()
{
    m_vftable = reinterpret_cast<void*>(Core::Rebase(VTABLE_CEventHandler));
    Core::Hook::CallMethod<void>(0x00AB7A10, &m_movementHandler);
    int res = Core::Hook::CallMethod<int>(0x00A68690, &m_history);
    if (m_history.m_pStoredNonTempEvent)
    {
        using DtorFn = int(__thiscall*)(void*, int);
        res = (*reinterpret_cast<DtorFn**>(m_history.m_pStoredNonTempEvent))[0](m_history.m_pStoredNonTempEvent, 1);
        m_history.m_pStoredNonTempEvent = nullptr;
    }
    return res;
}

// 0x00A6E210
CEventHandler* CEventHandler::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Dtor_Impl();
    if ((flags & 1) != 0)
        Core::Hook::Call<void>(0x005B1C10, this);
    return this;
}

// ============================================================================
// CEventGroup / CEventGlobalGroup
// ============================================================================

// 0x00AA7A90
CEventGroup* CEventGroup::Ctor_Impl(void* ped)
{
    m_vftable = reinterpret_cast<void*>(Core::Rebase(VTABLE_CEventGroup));
    m_pPed    = ped;
    m_nCount  = 0;
    std::memset(m_apEvents, 0, sizeof(m_apEvents));
    return this;
}

// 0x00AA80C0
int CEventGroup::Dtor_Impl()
{
    m_vftable = reinterpret_cast<void*>(Core::Rebase(VTABLE_CEventGroup));
    return Core::Hook::CallMethod<int>(0x00AA7AE0, this, static_cast<uint8_t>(0));
}

// 0x00AA83D0
CEventGroup* CEventGroup::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Dtor_Impl();
    if ((flags & 1) != 0)
        Core::Hook::Call<void>(0x005B1C10, this);
    return this;
}

// 0x00AA83A0
CEventGlobalGroup* CEventGlobalGroup::Ctor_Impl()
{
    CEventGroup::Ctor_Impl(nullptr);
    m_vftable = reinterpret_cast<void*>(Core::Rebase(VTABLE_CEventGlobalGroup));
    return this;
}

// 0x00AA83C0
int CEventGlobalGroup::Dtor_Impl()
{
    m_vftable = reinterpret_cast<void*>(Core::Rebase(VTABLE_CEventGlobalGroup));
    return CEventGroup::Dtor_Impl();
}

// 0x00AA8420
CEventGlobalGroup* CEventGlobalGroup::ScalarDeletingDtor_Impl(uint8_t flags)
{
    Dtor_Impl();
    if ((flags & 1) != 0)
        Core::Hook::Call<void>(0x005B1C10, this);
    return this;
}

// ============================================================================
// Hook Installation
// ============================================================================

void EventHandler::InstallHooks()
{
    // 0x00A6DC50: harici ??_7CTaskSimpleDoNothing@@6B@ vtable adresi pakette yok -> orijinale delege.
    Core::Hook::Install(0x00A6DCD0, &CEventHandler::ComputeGetOffBoatResponse_Impl);
    Core::Hook::Install(0x00A6DD10, &CEventHandler::Ctor_Impl);
    Core::Hook::Install(0x00A6DD60, &ReturnZero_4_Hook);
    Core::Hook::Install(0x00A6DD70, &ReturnZero_3_Hook);
    Core::Hook::Install(0x00A6DD80, &ReturnZero_2_Hook);
    Core::Hook::Install(0x00A6DD90, &CEventHandler::Dtor_Impl);
    // 0x00A6DDB0: harici ??_R0?AVCTaskSimpleNM@@@8 / ??_R0?AVCTask@@@8 RTTI adresleri pakette yok -> orijinale delege.
    Core::Hook::Install(0x00A6E210, &CEventHandler::ScalarDeletingDtor_Impl);

    Core::Hook::Install(0x00A6E230, &GetScreenAspectRatio_Hook);
    Core::Hook::Install(0x00A6E240, &RegisterScriptCorona_Hook);
    Core::Hook::Install(0x00A6E330, &DrawLightWithRange_Hook);
    Core::Hook::Install(0x00A6E420, &DrawCheckpoint_Hook);
    Core::Hook::Install(0x00A6E4B0, &CreateScriptCheckpoint_Hook);
    Core::Hook::Install(0x00A6E540, &DrawDebugSphereOrBox_Hook);
    Core::Hook::Install(0x00A6E5B0, &CreateScriptSearchlight_Hook);
    Core::Hook::Install(0x00A6E630, &DeleteScriptSearchlight_Hook);
    Core::Hook::Install(0x00A6E660, &DrawCheckpointRGB_Hook);
    Core::Hook::Install(0x00A6E6C0, &DrawCheckpointRGBA_Hook);
    Core::Hook::Install(0x00A6E7C0, &IsWidescreen_Hook);
    Core::Hook::Install(0x00A6E7D0, &IsHighRes_Hook);
    Core::Hook::Install(0x00A6E7F0, &SetSpriteMaskFlag_Hook);
    Core::Hook::Install(0x00A6E800, &SetSpriteActiveFlag_Hook);
    Core::Hook::Install(0x00A6E810, &SetupScriptSprite_Hook);
    Core::Hook::Install(0x00A6E920, &PlayMovie_Hook);
    Core::Hook::Install(0x00A6E930, &StopMovie_Hook);
    Core::Hook::Install(0x00A6E940, &ReleaseMovie_Hook);
    Core::Hook::Install(0x00A6E950, &SetMovieTime_Hook);
    Core::Hook::Install(0x00A6E970, &SetMovieVolume_Hook);
    Core::Hook::Install(0x00A6EA50, &SetHudVisibilityFlags_Hook);
    // 0x00A6EAC0: harici xRight/yBottom global adresleri pakette yok -> orijinale delege.
    Core::Hook::Install(0x00A6EB00, &GetTextureResolution_Hook);
    Core::Hook::Install(0x00A6EB50, &TriggerPtfx_Hook);
    Core::Hook::Install(0x00A6EBF0, &StartPtfx_Hook);
    Core::Hook::Install(0x00A6ECB0, &StopPtfx_Hook);
    Core::Hook::Install(0x00A6ECE0, &UpdatePtfxOffset_Hook);
    Core::Hook::Install(0x00A6ED60, &SetPtfxTint_Hook);
    Core::Hook::Install(0x00A6EDA0, &SetPtfxEvolution_Hook);
    Core::Hook::Install(0x00A6EDE0, &SetPtfxGlobalScale_Hook);
    Core::Hook::Install(0x00A6EE10, &ResetTimecycleModifier_Hook);
    Core::Hook::Install(0x00A6EE40, &SetPedLodFlag_Hook);
    Core::Hook::Install(0x00A6EE50, &RemoveDecalsInRange_Hook);
    Core::Hook::Install(0x00A6EEA0, &Thunk_PlayMovie_Hook);
    Core::Hook::Install(0x00A6EEB0, &Thunk_StopMovie_Hook);
    Core::Hook::Install(0x00A6EEC0, &Thunk_ReleaseMovie_Hook);
    Core::Hook::Install(0x00A6EED0, &Thunk_ResetTimecycle_Hook);
    Core::Hook::Install(0x00A6EEE0, &NativeDispatch_8ArgsRet_Hook);
    Core::Hook::Install(0x00A6EF80, &NativeDispatch_2Vec3_Hook);
    Core::Hook::Install(0x00A6F010, &NativeDispatch_14Args_Hook);
    Core::Hook::Install(0x00A6F0E0, &DrawScriptRectMask_Hook);
    Core::Hook::Install(0x00A6F260, &DrawScriptRect_Hook);
    Core::Hook::Install(0x00A6F3F0, &DrawScriptSpriteUV_Hook);

    // CEventGroup / CEventGlobalGroup
    Core::Hook::Install(0x00AA7A90, &CEventGroup::Ctor_Impl);
    Core::Hook::Install(0x00AA80C0, &CEventGroup::Dtor_Impl);
    Core::Hook::Install(0x00AA83A0, &CEventGlobalGroup::Ctor_Impl);
    Core::Hook::Install(0x00AA83C0, &CEventGlobalGroup::Dtor_Impl);
    Core::Hook::Install(0x00AA83D0, &CEventGroup::ScalarDeletingDtor_Impl);
    Core::Hook::Install(0x00AA8420, &CEventGlobalGroup::ScalarDeletingDtor_Impl);

    Core::Log::Info("EventHandler: Hooks installed.");
}

} // namespace Game
