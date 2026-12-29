#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <atomic>
#include "deadsector_offsets.h"

namespace ue5 {

struct Vec3 {
    double x = 0, y = 0, z = 0;
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }
    double Length() const { return std::sqrt(x * x + y * y + z * z); }
    Vec3 Normalized() const { double l = Length(); return l > 1e-6 ? Vec3{x / l, y / l, z / l} : Vec3{0, 0, 0}; }
};

struct Vec3f { float x = 0, y = 0, z = 0; };

struct Rotator { double pitch = 0, yaw = 0, roll = 0; };

struct Quat { double x = 0, y = 0, z = 0, w = 1; };

struct Transform {
    Quat rot;
    Vec3 trans;
    double _pad0;
    Vec3 scale;
    double _pad1;
};

struct FName {
    int32_t compIdx = 0;
    int32_t number = 0;
};

template <typename T>
struct TArray {
    T* data = nullptr;
    int32_t count = 0;
    int32_t max = 0;
};

struct FString {
    wchar_t* data = nullptr;
    int32_t count = 0;
    int32_t max = 0;
};

struct ZAmmoSlot {
    int32_t mag;
    int32_t reserve;
    uint8_t fireMode;
    uint8_t reloads;
    uint16_t pad;
};

struct ZFieldUpgradeRow {
    uint8_t id;
    uint8_t pad0[7];
    FString name;
    double value;
    FString desc;
    uint8_t category;
    uint8_t rarity;
    uint8_t pad1[6];
};

// Safe memory probe (SEH-free fast virtual range check + IsBadReadPtr guard)
inline bool IsValidPtr(uintptr_t p) {
    return p >= 0x10000000ULL && p <= 0x7FFFFFFFFFFFULL && (p & 1) == 0;
}
inline bool CanRead(uintptr_t p, size_t sz = 8) {
    if (!IsValidPtr(p)) return false;
    return !IsBadReadPtr((const void*)p, sz);
}
template <typename T>
inline T SafeRead(uintptr_t addr, T fallback = T{}) {
    if (!CanRead(addr, sizeof(T))) return fallback;
    T out{};
    std::memcpy(&out, (const void*)addr, sizeof(T));
    return out;
}
template <typename T>
inline bool SafeWrite(uintptr_t addr, const T& val) {
    if (!IsValidPtr(addr) || IsBadWritePtr((void*)addr, sizeof(T))) return false;
    std::memcpy((void*)addr, &val, sizeof(T));
    return true;
}

inline uintptr_t g_base = 0;
inline size_t    g_imgSize = 0;

inline bool InitBase() {
    HMODULE hm = GetModuleHandleW(nullptr);
    if (!hm) return false;
    g_base = (uintptr_t)hm;
    auto* dos = (const IMAGE_DOS_HEADER*)g_base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    auto* nt = (const IMAGE_NT_HEADERS64*)(g_base + dos->e_lfanew);
    g_imgSize = nt->OptionalHeader.SizeOfImage;
    return true;
}

inline std::string GetFName(int32_t compIdx) {
    if (compIdx <= 0 || !g_base) return "None";
    uint32_t blk = (uint32_t)compIdx >> 16;
    uint32_t off = ((uint32_t)compIdx & 0xFFFFu) * 2u;
    if (blk >= 8192) return "";
    uintptr_t blkPtr = SafeRead<uintptr_t>(g_base + ds::kRvaGNamesBlocks + (uintptr_t)blk * 8);
    if (!CanRead(blkPtr + off, 4)) return "";
    uint16_t hdr = SafeRead<uint16_t>(blkPtr + off);
    uint32_t len = hdr >> 6;
    if (len == 0 || len > 256) return "";
    if (hdr & 1) {
        if (!CanRead(blkPtr + off + 2, len * 2)) return "";
        const wchar_t* ws = (const wchar_t*)(blkPtr + off + 2);
        int need = WideCharToMultiByte(CP_UTF8, 0, ws, (int)len, nullptr, 0, nullptr, nullptr);
        if (need <= 0) return "";
        std::string s(need, '\0');
        WideCharToMultiByte(CP_UTF8, 0, ws, (int)len, &s[0], need, nullptr, nullptr);
        return s;
    }
    if (!CanRead(blkPtr + off + 2, len)) return "";
    return std::string((const char*)(blkPtr + off + 2), len);
}

// Resolve an existing FName ComparisonIndex from FNamePool (case-insensitive)
inline FName FindFNameByText(const char* needle) {
    FName out{};
    if (!needle || !needle[0] || !g_base) return out;
    size_t nlen = std::strlen(needle);
    for (uint32_t blk = 0; blk < 256; ++blk) {
        uintptr_t blkPtr = SafeRead<uintptr_t>(g_base + ds::kRvaGNamesBlocks + (uintptr_t)blk * 8);
        if (!CanRead(blkPtr, 64)) break;
        uint32_t off = 0;
        while (off + 2 < 0x20000u) {
            if (!CanRead(blkPtr + off, 2)) break;
            uint16_t hdr = SafeRead<uint16_t>(blkPtr + off);
            uint32_t len = hdr >> 6;
            if (len == 0) break;
            uint32_t byteLen = (hdr & 1) ? (len * 2) : len;
            if (!(hdr & 1) && len == nlen && CanRead(blkPtr + off + 2, len)) {
                if (_strnicmp((const char*)(blkPtr + off + 2), needle, len) == 0) {
                    out.compIdx = (int32_t)((blk << 16) | (off >> 1));
                    out.number = 0;
                    return out;
                }
            }
            off += ((2u + byteLen + 1u) & ~1u);
        }
    }
    return out;
}

inline std::string GetObjName(uintptr_t uobj) {
    if (!CanRead(uobj, 0x28)) return "None";
    int32_t idx = SafeRead<int32_t>(uobj + ds::kUObjNameOff);
    return GetFName(idx);
}

inline uintptr_t GetObjClass(uintptr_t uobj) {
    return CanRead(uobj, 0x28) ? SafeRead<uintptr_t>(uobj + ds::kUObjClassOff) : 0;
}

inline std::string GetClassName(uintptr_t uobj) {
    uintptr_t cls = GetObjClass(uobj);
    return cls ? GetObjName(cls) : "";
}

inline bool IsA(uintptr_t uobj, uintptr_t targetClass) {
    if (!uobj || !targetClass) return false;
    uintptr_t cur = GetObjClass(uobj);
    for (int d = 0; d < 16 && cur; ++d) {
        if (cur == targetClass) return true;
        cur = SafeRead<uintptr_t>(cur + ds::kUStructSuperOff);
    }
    return false;
}

inline std::wstring ReadFStringW(uintptr_t addr) {
    if (!CanRead(addr, 16)) return L"";
    uintptr_t p = SafeRead<uintptr_t>(addr);
    int32_t cnt = SafeRead<int32_t>(addr + 8);
    if (!p || cnt <= 0 || cnt > 512 || !CanRead(p, (size_t)cnt * 2)) return L"";
    std::wstring s((const wchar_t*)p, (size_t)cnt);
    while (!s.empty() && s.back() == L'\0') s.pop_back();
    return s;
}

inline std::wstring ReadFTextW(uintptr_t addr) {
    uintptr_t td = SafeRead<uintptr_t>(addr);
    if (!CanRead(td, 0x40)) return L"";
    for (uint32_t off : {0x28u, 0x30u, 0x20u, 0x18u}) {
        std::wstring s = ReadFStringW(td + off);
        if (!s.empty() && s[0] >= 32) return s;
    }
    return L"";
}

inline std::string WideToUtf8(const std::wstring& ws) {
    if (ws.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), (int)ws.size(), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return "";
    std::string out(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), (int)ws.size(), &out[0], n, nullptr, nullptr);
    return out;
}

inline std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    if (n <= 0) return L"";
    std::wstring out(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &out[0], n);
    return out;
}

// Validate UObject is still live in GUObjectArray at its recorded InternalIndex
inline bool IsLiveUObject(uintptr_t uobj) {
    if (!g_base || !CanRead(uobj, 0x28)) return false;
    uintptr_t vt = SafeRead<uintptr_t>(uobj);
    if (vt < g_base || vt >= g_base + g_imgSize) return false;
    int32_t idx = SafeRead<int32_t>(uobj + ds::kUObjIndexOff);
    int32_t numEl = SafeRead<int32_t>(g_base + ds::kRvaGObjects + ds::kGObjectsNumElemsOff);
    if (idx < 0 || idx >= numEl) return false;
    uintptr_t chunks = SafeRead<uintptr_t>(g_base + ds::kRvaGObjects);
    if (!CanRead(chunks, 8)) return false;
    uintptr_t ch = SafeRead<uintptr_t>(chunks + (uintptr_t)(idx >> 16) * 8);
    if (!CanRead(ch, 24)) return false;
    uintptr_t slotObj = SafeRead<uintptr_t>(ch + (uintptr_t)(idx & 0xFFFF) * ds::kFUObjectItemStride + ds::kFUObjectItemObjOff);
    return slotObj == uobj;
}

inline uintptr_t GetGWorld() {
    if (!g_base) return 0;
    uintptr_t w = SafeRead<uintptr_t>(g_base + ds::kRvaGWorld);
    return IsLiveUObject(w) ? w : 0;
}

// Scan GObjects for a Class/Function/Object by exact short name (and optional class name)
inline uintptr_t FindObjectByName(const char* name, const char* reqClass = nullptr) {
    if (!g_base || !name) return 0;
    uintptr_t chunks = SafeRead<uintptr_t>(g_base + ds::kRvaGObjects);
    int32_t numEl = SafeRead<int32_t>(g_base + ds::kRvaGObjects + ds::kGObjectsNumElemsOff);
    int32_t numCh = SafeRead<int32_t>(g_base + ds::kRvaGObjects + ds::kGObjectsNumChunksOff);
    if (!chunks || numEl <= 0 || numCh <= 0 || numCh > 128) return 0;
    for (int ci = 0; ci < numCh; ++ci) {
        uintptr_t ch = SafeRead<uintptr_t>(chunks + (uintptr_t)ci * 8);
        if (!CanRead(ch, 24)) continue;
        int cnt = numEl - ci * 65536;
        if (cnt > 65536) cnt = 65536;
        for (int i = 0; i < cnt; ++i) {
            uintptr_t u = SafeRead<uintptr_t>(ch + (uintptr_t)i * ds::kFUObjectItemStride + ds::kFUObjectItemObjOff);
            if (!u || !CanRead(u, 0x28)) continue;
            if (GetObjName(u) == name) {
                if (!reqClass || GetClassName(u) == reqClass) return u;
            }
        }
    }
    return 0;
}

inline uintptr_t FindFunctionOnClass(uintptr_t uclass, const char* funcName) {
    if (!uclass || !funcName) return 0;
    for (uintptr_t cur = uclass; cur && CanRead(cur, 0x60); cur = SafeRead<uintptr_t>(cur + ds::kUStructSuperOff)) {
        uintptr_t child = SafeRead<uintptr_t>(cur + ds::kUStructChildrenOff);
        for (int guard = 0; child && guard < 512 && CanRead(child, 0x30); ++guard) {
            if (GetObjName(child) == funcName) return child;
            child = SafeRead<uintptr_t>(child + ds::kUFieldNextOff);
        }
    }
    return 0;
}

inline int32_t FindPropertyOffset(uintptr_t ustruct, const char* propName) {
    if (!ustruct || !propName) return -1;
    for (uintptr_t cur = ustruct; cur && CanRead(cur, 0x60); cur = SafeRead<uintptr_t>(cur + ds::kUStructSuperOff)) {
        uintptr_t ff = SafeRead<uintptr_t>(cur + ds::kUStructChildPropsOff);
        for (int guard = 0; ff && guard < 512 && CanRead(ff, 0x50); ++guard) {
            int32_t nidx = SafeRead<int32_t>(ff + 0x20);
            if (GetFName(nidx) == propName) return SafeRead<int32_t>(ff + 0x44);
            ff = SafeRead<uintptr_t>(ff + 0x18);
        }
    }
    return -1;
}

// Call UObject::ProcessEvent (MUST be invoked on the UE5 Game Thread!)
using ProcessEventFn = void(__fastcall*)(void* obj, void* fn, void* params);
inline void CallProcessEvent(uintptr_t obj, uintptr_t fn, void* params) {
    if (!obj || !fn || !g_base) return;
    auto pe = (ProcessEventFn)(g_base + ds::kRvaProcessEvent);
    pe((void*)obj, (void*)fn, params);
}

// ---- Pure C++ UE5 Camera Projection (Seqlock lock-free snapshot + auto-calibrated aspect) ----
struct Vec2 { double x = 0, y = 0; };

struct CamView {
    Vec3 loc;
    Rotator rot;
    Vec3 forward; // X axis
    Vec3 right;   // Y axis
    Vec3 up;      // Z axis
    double tanHalfFov = 1.0;
    double aspectCorrX = 1.0; // Auto-calibrated against UGameplayStatics::ProjectWorldToScreen (handles 16:10 / 21:9 / MaintainYFOV!)
    double aspectCorrY = 1.0;
    int screenW = 1920;
    int screenH = 1080;
    bool valid = false;
};

// Auto-calibrated projection correction factors (updated on Game Thread via native ProjectWorldToScreen)
inline std::atomic<double> g_projCorrX{1.0};
inline std::atomic<double> g_projCorrY{1.0};

struct SeqCam {
    std::atomic<uint32_t> seq{0};
    CamView data{};

    void Publish(const CamView& v) {
        uint32_t s = seq.load(std::memory_order_relaxed);
        seq.store(s + 1, std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_release);
        data = v;
        seq.store(s + 2, std::memory_order_release);
    }
    bool Read(CamView& out) const {
        for (int tries = 0; tries < 8; ++tries) {
            uint32_t s1 = seq.load(std::memory_order_acquire);
            if (s1 & 1) continue;
            CamView tmp = data;
            std::atomic_thread_fence(std::memory_order_acquire);
            uint32_t s2 = seq.load(std::memory_order_relaxed);
            if (s1 == s2) { out = tmp; return tmp.valid; }
        }
        return false;
    }
};

inline CamView BuildCamView(const Vec3& loc, const Rotator& rot, float fovDeg, int sw, int sh) {
    CamView c{};
    c.loc = loc;
    c.rot = rot;
    c.screenW = sw;
    c.screenH = sh;
    constexpr double kDeg2Rad = 3.14159265358979323846 / 180.0;
    double sp = std::sin(rot.pitch * kDeg2Rad), cp = std::cos(rot.pitch * kDeg2Rad);
    double sy = std::sin(rot.yaw   * kDeg2Rad), cy = std::cos(rot.yaw   * kDeg2Rad);
    double sr = std::sin(rot.roll  * kDeg2Rad), cr = std::cos(rot.roll  * kDeg2Rad);

    // Standard UE FRotationMatrix axes (X=Forward, Y=Right, Z=Up)
    c.forward = { cp * cy, cp * sy, sp };
    c.right   = { sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp };
    c.up      = { -(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp };
    if (fovDeg < 10.f || fovDeg > 170.f) fovDeg = 90.f;
    c.tanHalfFov = std::tan((double)fovDeg * 0.5 * kDeg2Rad);
    c.aspectCorrX = g_projCorrX.load(std::memory_order_relaxed);
    c.aspectCorrY = g_projCorrY.load(std::memory_order_relaxed);
    c.valid = (sw > 0 && sh > 0);
    return c;
}

inline bool ProjectW2S(const CamView& c, const Vec3& world, float& sx, float& sy, float* outDepth = nullptr) {
    if (!c.valid) return false;
    Vec3 d = world - c.loc;
    double tx = d.x * c.right.x   + d.y * c.right.y   + d.z * c.right.z;
    double ty = d.x * c.up.x      + d.y * c.up.y      + d.z * c.up.z;
    double tz = d.x * c.forward.x + d.y * c.forward.y + d.z * c.forward.z;
    if (outDepth) *outDepth = (float)tz;
    if (tz < 1.0) return false;
    double halfW = c.screenW * 0.5;
    double halfH = c.screenH * 0.5;
    double baseScale = halfW / (tz * c.tanHalfFov);
    sx = (float)(halfW + tx * baseScale * c.aspectCorrX);
    sy = (float)(halfH - ty * baseScale * c.aspectCorrY);
    return true;
}

// Convert a unit world direction vector into UE5 FQuat such that Rotate(q, (1,0,0)) == dir
inline Quat DirToQuat(const Vec3& dir) {
    Vec3 d = dir.Normalized();
    double zc = d.z < -1.0 ? -1.0 : (d.z > 1.0 ? 1.0 : d.z);
    double pitch = std::asin(zc);
    double yaw   = std::atan2(d.y, d.x);
    double cy = std::cos(yaw * 0.5),   sy = std::sin(yaw * 0.5);
    double cp = std::cos(pitch * 0.5), sp = std::sin(pitch * 0.5);
    return { sy * sp, -cy * sp, sy * cp, cy * cp };
}

// Direct native UE5 helpers (ZERO ProcessEvent — safe on Game Thread!)
inline bool ProjectWorldToScreenNative(uintptr_t pc, const Vec3& world, Vec2& outScreen) {
    if (!g_base || !pc) return false;
    using Fn = uint8_t(__fastcall*)(void*, const Vec3*, Vec2*, uint8_t);
    auto fn = (Fn)(g_base + ds::kRvaProjectWorldToScreen);
    return fn((void*)pc, &world, &outScreen, 0) != 0;
}

inline void SetActorCollisionNative(uintptr_t actor, bool bEnable) {
    if (!g_base || !actor) return;
    using Fn = void(__fastcall*)(void*, uint8_t);
    auto fn = (Fn)(g_base + ds::kRvaActorSetEnableCol);
    fn((void*)actor, bEnable ? 1 : 0);
}

inline bool GetActorBoundsNative(uintptr_t actor, bool bOnlyColliding, Vec3& outOrigin, Vec3& outExtent, bool bIncludeChild = true) {
    if (!CanRead(actor, 8)) return false;
    uintptr_t vt = SafeRead<uintptr_t>(actor);
    if (!CanRead(vt + ds::kVOffActorGetBounds, 8)) return false;
    uintptr_t fnAddr = SafeRead<uintptr_t>(vt + ds::kVOffActorGetBounds);
    if (!fnAddr) return false;
    using Fn = void(__fastcall*)(void*, uint8_t, Vec3*, Vec3*, uint8_t);
    ((Fn)fnAddr)((void*)actor, bOnlyColliding ? 1 : 0, &outOrigin, &outExtent, bIncludeChild ? 1 : 0);
    return std::isfinite(outOrigin.x) && std::isfinite(outExtent.x) && std::isfinite(outExtent.z);
}

inline void SetMovementModeNative(uintptr_t mv, uint8_t newMode, uint8_t customMode = 0) {
    if (!CanRead(mv, 8)) return;
    uintptr_t vt = SafeRead<uintptr_t>(mv);
    if (!CanRead(vt + ds::kVOffMoveSetMode, 8)) return;
    uintptr_t fnAddr = SafeRead<uintptr_t>(vt + ds::kVOffMoveSetMode);
    if (!fnAddr) return;
    using Fn = void(__fastcall*)(void*, uint8_t, uint8_t);
    ((Fn)fnAddr)((void*)mv, newMode, customMode);
}

// Native AController::LineOfSightTo (VTable +0x7C0, MUST run on Game Thread!)
inline bool LineOfSightToNative(uintptr_t pc, uintptr_t otherActor, const Vec3& viewPoint, bool bAltChecks = false) {
    if (!CanRead(pc, 8) || !otherActor) return true;
    uintptr_t vt = SafeRead<uintptr_t>(pc);
    if (!CanRead(vt + ds::kVOffCtrlLineOfSightTo, 8)) return true;
    uintptr_t fnAddr = SafeRead<uintptr_t>(vt + ds::kVOffCtrlLineOfSightTo);
    if (!fnAddr) return true;
    using Fn = uint8_t(__fastcall*)(void*, const void*, const Vec3*, uint8_t);
    return ((Fn)fnAddr)((void*)pc, (const void*)otherActor, &viewPoint, bAltChecks ? 1 : 0) != 0;
}

// Native AActor::TeleportTo (VTable +0x5F8, MUST run on Game Thread!)
inline bool TeleportActorNative(uintptr_t actor, const Vec3& destLoc, const Rotator& destRot, bool bNoCheck = true) {
    if (!CanRead(actor, 8)) return false;
    uintptr_t vt = SafeRead<uintptr_t>(actor);
    if (!CanRead(vt + ds::kVOffActorTeleportTo, 8)) return false;
    uintptr_t fnAddr = SafeRead<uintptr_t>(vt + ds::kVOffActorTeleportTo);
    if (!fnAddr) return false;
    using Fn = uint8_t(__fastcall*)(void*, const Vec3*, const Rotator*, uint8_t, uint8_t);
    return ((Fn)fnAddr)((void*)actor, &destLoc, &destRot, 0, bNoCheck ? 1 : 0) != 0;
}

// Native UWorld::GetWorldSettings + AWorldSettings::SetTimeDilation (MUST run on Game Thread!)
inline float GetGlobalTimeDilationNative(uintptr_t world) {
    if (!g_base || !world || !IsLiveUObject(world)) return 1.f;
    using GetWSFn = void*(__fastcall*)(void*, uint8_t, uint8_t);
    void* ws = ((GetWSFn)(g_base + ds::kRvaWorldGetWorldSettings))((void*)world, 0, 1);
    if (!ws || !CanRead((uintptr_t)ws, ds::kWorldSettingsTimeDil + 4)) return 1.f;
    float v = SafeRead<float>((uintptr_t)ws + ds::kWorldSettingsTimeDil);
    return std::isfinite(v) ? v : 1.f;
}

inline bool SetGlobalTimeDilationNative(uintptr_t world, float dilation) {
    if (!g_base || !world || !IsLiveUObject(world)) return false;
    using GetWSFn = void*(__fastcall*)(void*, uint8_t, uint8_t);
    void* ws = ((GetWSFn)(g_base + ds::kRvaWorldGetWorldSettings))((void*)world, 0, 1);
    if (!ws || !CanRead((uintptr_t)ws, 8)) return false;
    uintptr_t vt = SafeRead<uintptr_t>((uintptr_t)ws);
    if (!CanRead(vt + ds::kVOffWorldSetTimeDilation, 8)) return false;
    uintptr_t fnAddr = SafeRead<uintptr_t>(vt + ds::kVOffWorldSetTimeDilation);
    if (!fnAddr) return false;
    using SetDilFn = float(__fastcall*)(void*, float);
    ((SetDilFn)fnAddr)(ws, dilation);
    return true;
}

// Native UKismetSystemLibrary::LineTraceSingle (RVA 0x39FF5E0, MUST run on Game Thread!)
// Returns true on blocking hit and populates outImpactPoint (+0x28) & outImpactNormal (+0x58).
inline bool LineTraceSingleNative(uintptr_t worldCtx, const Vec3& start, const Vec3& end,
                                  uintptr_t ignoreActor, Vec3& outImpactPoint, Vec3& outImpactNormal) {
    if (!g_base || !worldCtx) return false;
    TArray<uintptr_t> ignoreArr{};
    uintptr_t ignoreBuf[1] = { ignoreActor };
    if (ignoreActor) {
        ignoreArr.data = ignoreBuf;
        ignoreArr.count = 1;
        ignoreArr.max = 1;
    }
    alignas(16) uint8_t hitBuf[0x140]{};
    using TraceFn = uint8_t(__fastcall*)(void*, const Vec3*, const Vec3*, uint8_t, uint8_t,
                                         const void*, uint8_t, void*, uint8_t);
    uint8_t hit = ((TraceFn)(g_base + ds::kRvaKismetLineTraceSingle))(
        (void*)worldCtx, &start, &end, 0, 0, &ignoreArr, 0, hitBuf, 1);
    if (!hit) return false;
    std::memcpy(&outImpactPoint,  hitBuf + 0x28, sizeof(Vec3));
    std::memcpy(&outImpactNormal, hitBuf + 0x58, sizeof(Vec3));
    return std::isfinite(outImpactPoint.x) && std::isfinite(outImpactPoint.y) && std::isfinite(outImpactPoint.z);
}

// Native ZWeaponComponent::ServerSelect (VTable +0x518, Game Thread)
inline bool WeaponSelectSlotNative(uintptr_t wcomp, uint8_t slot) {
    if (!CanRead(wcomp, 8)) return false;
    uintptr_t vt = SafeRead<uintptr_t>(wcomp);
    if (!CanRead(vt + ds::kVOffWepCompServerSelect, 8)) return false;
    uintptr_t fnAddr = SafeRead<uintptr_t>(vt + ds::kVOffWepCompServerSelect);
    if (!fnAddr) return false;
    using Fn = void(__fastcall*)(void*, uint8_t);
    ((Fn)fnAddr)((void*)wcomp, slot);
    return true;
}

// Native ZGunsmithComponent::ClientOpen (VTable +0x4F8, Game Thread) — opens Gunsmith UI remotely!
inline bool GunsmithClientOpenNative(uintptr_t gunsmithComp, uintptr_t benchActor) {
    if (!CanRead(gunsmithComp, 8)) return false;
    uintptr_t vt = SafeRead<uintptr_t>(gunsmithComp);
    if (!CanRead(vt + ds::kVOffGunsmithClientOpen, 8)) return false;
    uintptr_t fnAddr = SafeRead<uintptr_t>(vt + ds::kVOffGunsmithClientOpen);
    if (!fnAddr) return false;
    using Fn = void(__fastcall*)(void*, void*);
    ((Fn)fnAddr)((void*)gunsmithComp, (void*)benchActor);
    return true;
}

// Native ZWeaponComponent::GiveWeapon (RVA 0x5C44E50, Host Authority, Game Thread) — grants weapon to ANY player!
inline int32_t WeaponGiveDefNative(uintptr_t wcomp, uintptr_t wepDef) {
    if (!g_base || !wcomp || !wepDef || !IsLiveUObject(wcomp) || !IsLiveUObject(wepDef)) return -1;
    using Fn = int32_t(__fastcall*)(void*, void*);
    return ((Fn)(g_base + ds::kRvaZWeaponGiveWeapon))((void*)wcomp, (void*)wepDef);
}

// Native APlayerController::GetNetConnection (VTable +0x570, fallback +0x540, Game Thread)
inline uintptr_t GetPCNetConnectionNative(uintptr_t pc) {
    if (!CanRead(pc, ds::kPCNetConnection + 8)) return 0;
    uintptr_t vt = SafeRead<uintptr_t>(pc);
    if (CanRead(vt + ds::kVOffPCGetNetConnection, 8)) {
        uintptr_t fnAddr = SafeRead<uintptr_t>(vt + ds::kVOffPCGetNetConnection);
        if (fnAddr > 0x10000) {
            using Fn = void*(__fastcall*)(void*);
            uintptr_t conn = (uintptr_t)((Fn)fnAddr)((void*)pc);
            if (conn) return conn;
        }
    }
    return SafeRead<uintptr_t>(pc + ds::kPCNetConnection);
}

// Native engine wrapper 0x3834B40 -> constructs FNetCloseResult(0x0E) and invokes UNetConnection::Close(0x3B25940)
inline bool CloseNetConnectionNative(uintptr_t netConn) {
    if (!g_base || !netConn || !IsLiveUObject(netConn)) return false;
    using Fn = void(__fastcall*)(void*);
    ((Fn)(g_base + ds::kRvaCloseNetConnection))((void*)netConn);
    return true;
}

// Rotate a local offset by FQuat
inline Vec3 RotateByQuat(const Quat& q, const Vec3& v) {
    double tx = 2.0 * (q.y * v.z - q.z * v.y);
    double ty = 2.0 * (q.z * v.x - q.x * v.z);
    double tz = 2.0 * (q.x * v.y - q.y * v.x);
    return {
        v.x + q.w * tx + (q.y * tz - q.z * ty),
        v.y + q.w * ty + (q.z * tx - q.x * tz),
        v.z + q.w * tz + (q.x * ty - q.y * tx)
    };
}

// Read Actor world location via RootComponent::ComponentToWorld (+0x1F0 + 0x20), fallback RelativeLocation
inline bool GetActorLocation(uintptr_t actor, Vec3& out) {
    uintptr_t root = SafeRead<uintptr_t>(actor + ds::kActorRootComp);
    if (!CanRead(root, 0x240)) return false;
    out = SafeRead<Vec3>(root + ds::kSceneCompToWorld + 0x20);
    if (out.x == 0 && out.y == 0 && out.z == 0) {
        out = SafeRead<Vec3>(root + ds::kSceneRelLocation);
    }
    return std::isfinite(out.x) && std::isfinite(out.y) && std::isfinite(out.z);
}

// ---- Minimal ±1.5GB CodeCave & Safe Inline Hook Manager ----
struct InlineHook {
    uintptr_t target = 0;
    uintptr_t tramp = 0;
    uint8_t   origBytes[32]{};
    size_t    stealLen = 0;
    bool      active = false;
    std::atomic<int32_t> inFlight{0};
};

struct ScopedHookCall {
    InlineHook& hk;
    explicit ScopedHookCall(InlineHook& h) : hk(h) { hk.inFlight.fetch_add(1, std::memory_order_acquire); }
    ~ScopedHookCall() { hk.inFlight.fetch_sub(1, std::memory_order_release); }
};

inline bool WaitInlineHookIdle(InlineHook& hk, DWORD maxMs = 1500) {
    ULONGLONG start = GetTickCount64();
    while (hk.inFlight.load(std::memory_order_acquire) > 0) {
        if (GetTickCount64() - start >= maxMs) return false;
        Sleep(5);
    }
    return true;
}

inline uintptr_t AllocNearCave(uintptr_t nearAddr, size_t size = 4096) {
    uintptr_t step = 0x10000;
    for (int i = 1; i < 24576; ++i) { // up to +-1.5GB
        for (int dir : {1, -1}) {
            uintptr_t cand = (nearAddr & ~0xFFFFULL) + (int64_t)dir * (int64_t)i * (int64_t)step;
            if (cand < 0x10000000ULL) continue;
            void* p = VirtualAlloc((void*)cand, size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
            if (p) return (uintptr_t)p;
        }
    }
    return 0;
}

inline bool InstallInlineHook(InlineHook& hk, uintptr_t target, void* detour, size_t stealLen,
                              const uint8_t* expectBytes = nullptr, size_t expectLen = 0) {
    if (hk.active || !target || !detour || stealLen < 5 || stealLen > 24) return false;
    if (!CanRead(target, stealLen)) return false;
    uint8_t b0 = *(const uint8_t*)target;
    if (b0 == 0xE9 || b0 == 0xEB || b0 == 0xFF) return false; // Refuse double-hook!
    if (expectBytes && expectLen > 0 && std::memcmp((const void*)target, expectBytes, expectLen) != 0) {
        return false; // Refuse mismatched prologue (e.g. after game update)
    }
    uintptr_t cave = AllocNearCave(target, 4096);
    if (!cave) return false;

    std::memcpy(hk.origBytes, (void*)target, stealLen);
    hk.target = target;
    hk.stealLen = stealLen;
    hk.tramp = cave;

    // Trampoline at cave+0: [stolen bytes][FF 25 00 00 00 00 <abs64 target+stealLen>]
    uint8_t* t = (uint8_t*)cave;
    std::memcpy(t, hk.origBytes, stealLen);
    t[stealLen + 0] = 0xFF; t[stealLen + 1] = 0x25;
    *(int32_t*)(t + stealLen + 2) = 0;
    *(uint64_t*)(t + stealLen + 6) = (uint64_t)(target + stealLen);

    // Detour relay at cave+0x40: [FF 25 00 00 00 00 <abs64 detour>]
    uint8_t* r = (uint8_t*)(cave + 0x40);
    r[0] = 0xFF; r[1] = 0x25;
    *(int32_t*)(r + 2) = 0;
    *(uint64_t*)(r + 6) = (uint64_t)detour;

    int64_t rel = (int64_t)(cave + 0x40) - (int64_t)(target + 5);
    if (rel < INT32_MIN || rel > INT32_MAX) {
        VirtualFree((void*)cave, 0, MEM_RELEASE);
        return false;
    }

    DWORD oldProt = 0;
    if (!VirtualProtect((void*)target, stealLen, PAGE_EXECUTE_READWRITE, &oldProt)) {
        VirtualFree((void*)cave, 0, MEM_RELEASE);
        return false;
    }
    uint8_t patch[32];
    std::memset(patch, 0x90, stealLen);
    patch[0] = 0xE9;
    *(int32_t*)(patch + 1) = (int32_t)rel;
    std::memcpy((void*)target, patch, stealLen);
    VirtualProtect((void*)target, stealLen, oldProt, &oldProt);
    FlushInstructionCache(GetCurrentProcess(), (void*)target, stealLen);
    hk.active = true;
    return true;
}

inline void RemoveInlineHook(InlineHook& hk) {
    if (!hk.active || !hk.target) return;
    DWORD oldProt = 0;
    if (VirtualProtect((void*)hk.target, hk.stealLen, PAGE_EXECUTE_READWRITE, &oldProt)) {
        std::memcpy((void*)hk.target, hk.origBytes, hk.stealLen);
        VirtualProtect((void*)hk.target, hk.stealLen, oldProt, &oldProt);
        FlushInstructionCache(GetCurrentProcess(), (void*)hk.target, hk.stealLen);
    }
    hk.active = false;
    // Caller should Sleep(40..120) before calling FreeInlineHook(hk)!
}

inline void FreeInlineHook(InlineHook& hk) {
    if (hk.tramp) {
        VirtualFree((void*)hk.tramp, 0, MEM_RELEASE);
        hk.tramp = 0;
    }
}

} // namespace ue5
