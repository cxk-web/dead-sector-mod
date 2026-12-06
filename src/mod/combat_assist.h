#pragma once
#include <cmath>
#include <cstdlib>
#include "game_actions.h"

namespace ds_mod {

// ZShot struct verified from ZWeaponComponent.ServerFire (size = 0x48)
struct ZShotParam {
    uint32_t   shotId;   // +0x00
    uint8_t    slot;     // +0x04
    uint8_t    pad0[3];  // +0x05
    ue5::Vec3f origin;   // +0x08
    ue5::Vec3f aim;      // +0x14
    float      spread;   // +0x20
    uint16_t   firedStep;// +0x24
    uint16_t   pad1;     // +0x26
    ue5::TArray<uint8_t> steps; // +0x28
    ue5::TArray<uint8_t> hits;  // +0x38
};

inline bool IsTriggerActive(int mode, int customVk) {
    bool lmb = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    bool rmb = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
    switch (mode) {
        case 0: return lmb;
        case 1: return rmb;
        case 2: return lmb && rmb;
        case 3: return true;
        case 4: return customVk > 0 && customVk < 255 && ((GetAsyncKeyState(customVk) & 0x8000) != 0);
        default: return false;
    }
}

inline ue5::Vec3 GetTargetPartWorld(const EnemySnap& e, int part) {
    // Part[1]=Head, Part[10]=Chest, Part[0]=Pelvis — dynamically tracks standing AND short-leg crawlers!
    if (part == 0) return e.headPos;
    if (part == 1) return e.chestPos;
    return e.pelvisPos;
}

inline bool FindBestTarget(const ue5::CamView& cam, float fovPx, int priority, int part, bool visOnly,
                           ue5::Vec3& outWorld, float& outSx, float& outSy) {
    if (!cam.valid) return false;
    std::vector<EnemySnap> snap;
    RefreshEnemiesForFrame(snap, cam.loc);
    if (snap.empty()) return false;

    float cx = cam.screenW * 0.5f, cy = cam.screenH * 0.5f;
    float bestScore = 1e9f;
    bool found = false;

    for (const auto& e : snap) {
        if (visOnly && !e.visible) continue;
        if (e.distM > C.espEnemyMaxDist) continue;
        ue5::Vec3 wp = GetTargetPartWorld(e, part);
        float sx = 0.f, sy = 0.f;
        if (!ue5::ProjectW2S(cam, wp, sx, sy)) continue;
        float dx = sx - cx, dy = sy - cy;
        float pxDist = std::sqrt(dx * dx + dy * dy);
        if (pxDist > fovPx) continue;
        float score = (priority == 0) ? pxDist : e.distM;
        if (score < bestScore) {
            bestScore = score;
            outWorld = wp;
            outSx = sx;
            outSy = sy;
            found = true;
        }
    }
    return found;
}

// Smooth damped relative mouse assist (deadzone + fractional accumulator + step clamp — zero overshoot jitter!)
inline void TickAimAssist(const ue5::CamView& cam) {
    static float s_remX = 0.f, s_remY = 0.f;
    g_aimHasLock = false;
    if (!C.aimEnabled || g_menuOpen || !cam.valid) { s_remX = s_remY = 0.f; return; }

    ue5::Vec3 wp{};
    float sx = 0.f, sy = 0.f;
    if (!FindBestTarget(cam, C.aimFov, C.aimPriority, C.aimPart, C.aimVisOnly, wp, sx, sy)) {
        s_remX = s_remY = 0.f;
        return;
    }

    g_aimHasLock = true;
    g_aimLockX = sx;
    g_aimLockY = sy;

    if (!IsTriggerActive(C.aimTrigger, C.aimKey)) { s_remX = s_remY = 0.f; return; }

    float dx = sx - cam.screenW * 0.5f;
    float dy = sy - cam.screenH * 0.5f;
    float errPx = std::sqrt(dx * dx + dy * dy);

    if (errPx > 2.5f) {
        // Tuned damped gain (0.04..0.28 across strength 0..10) + adaptive slowdown near target to prevent oscillation
        float str01 = std::max(0.f, std::min(1.f, C.aimStrength / 10.f));
        float gain = 0.04f + str01 * str01 * 0.24f;
        if (errPx < 14.f) gain *= (errPx / 14.f);
        float stepX = dx * gain + s_remX;
        float stepY = dy * gain + s_remY;
        const float kMaxStep = 34.f;
        stepX = std::max(-kMaxStep, std::min(kMaxStep, stepX));
        stepY = std::max(-kMaxStep, std::min(kMaxStep, stepY));
        int mx = (int)truncf(stepX);
        int my = (int)truncf(stepY);
        s_remX = stepX - (float)mx;
        s_remY = stepY - (float)my;
        if (mx != 0 || my != 0) {
            INPUT in{};
            in.type = INPUT_MOUSE;
            in.mi.dwFlags = MOUSEEVENTF_MOVE;
            in.mi.dx = mx;
            in.mi.dy = my;
            SendInput(1, &in, sizeof(INPUT));
        }
    } else {
        s_remX = s_remY = 0.f;
    }

    if (C.aimAutoFire && errPx < 18.f) {
        static ULONGLONG s_lastAuto = 0;
        ULONGLONG now = GetTickCount64();
        if (now - s_lastAuto > 90) {
            s_lastAuto = now;
            INPUT clk[2]{};
            clk[0].type = INPUT_MOUSE; clk[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
            clk[1].type = INPUT_MOUSE; clk[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
            SendInput(2, clk, sizeof(INPUT));
        }
    }
}

// Update BT visual lock indicator on worker loop
inline void TickBtIndicator(const ue5::CamView& cam) {
    g_btHasLock = false;
    if (!C.btEnabled || !cam.valid) return;
    ue5::Vec3 wp{};
    float sx = 0.f, sy = 0.f;
    if (FindBestTarget(cam, C.btFov, C.btPriority, C.btPart, C.btVisOnly, wp, sx, sy)) {
        g_btHasLock = true;
        g_btLockX = sx;
        g_btLockY = sy;
    }
}

// ---- True Silent Bullet Tracking Hook (ZWeaponComponent::FireOneShot, RVA 0x5A72C50, stealLen=7) ----
// Redirects startQuat/endQuat BEFORE client ballistic raycast & ZShot.Hits generation, then restores cleanly!
inline ue5::InlineHook g_fireOneShotHook;
using FireOneShotFn = void(__fastcall*)(void* self, double fireTime);

inline void __fastcall HookFireOneShot(void* self, double fireTime) {
    uintptr_t wc = (uintptr_t)self;
    bool patched = false;
    ue5::Quat origStartQ{}, origEndQ{}, origDeltaQ{};
    uint8_t   origHasPrev = 0;
    int32_t   origRecoilCnt = 0;
    uintptr_t spreadDef = 0;
    float     origSpread = 0.f, origAdsSpread = 0.f;

    if (wc == g_localWepAtom.load(std::memory_order_relaxed) &&
        C.btEnabled && !g_menuOpen && IsTriggerActive(C.btTrigger, C.btKey) &&
        ue5::CanRead(wc, ds::kWepCompRecoilCnt + 8)) {
        bool roll = (C.btChance >= 99.5f) || ((float)(rand() % 100) < C.btChance);
        uintptr_t pc = g_localPCAtom.load(std::memory_order_relaxed);
        if (roll && pc && g_bw > 0 && g_bh > 0) {
            ue5::CamView cam = ReadCameraLive(pc, g_bw, g_bh);
            ue5::Vec3 targetPos{};
            float sx = 0.f, sy = 0.f;
            if (cam.valid && FindBestTarget(cam, C.btFov, C.btPriority, C.btPart, C.btVisOnly, targetPos, sx, sy)) {
                ue5::Vec3 orig = ue5::SafeRead<ue5::Vec3>(wc + ds::kWepCompEndLoc);
                if (!std::isfinite(orig.x) || (orig.x == 0.0 && orig.y == 0.0 && orig.z == 0.0)) {
                    orig = ue5::SafeRead<ue5::Vec3>(wc + ds::kWepCompStartLoc);
                }
                if (!std::isfinite(orig.x) || (orig.x == 0.0 && orig.y == 0.0 && orig.z == 0.0)) {
                    orig = cam.loc;
                }
                ue5::Vec3 dir = (targetPos - orig).Normalized();
                if (dir.Length() > 0.5) {
                    origStartQ    = ue5::SafeRead<ue5::Quat>(wc + ds::kWepCompStartQuat);
                    origEndQ      = ue5::SafeRead<ue5::Quat>(wc + ds::kWepCompEndQuat);
                    origDeltaQ    = ue5::SafeRead<ue5::Quat>(wc + ds::kWepCompDeltaQuat);
                    origHasPrev   = ue5::SafeRead<uint8_t>(wc + ds::kWepCompHasPrev);
                    origRecoilCnt = ue5::SafeRead<int32_t>(wc + ds::kWepCompRecoilCnt);

                    ue5::Quat qAim = ue5::DirToQuat(dir);
                    ue5::Quat qId{ 0.0, 0.0, 0.0, 1.0 };
                    ue5::SafeWrite<ue5::Quat>(wc + ds::kWepCompStartQuat, qAim);
                    ue5::SafeWrite<ue5::Quat>(wc + ds::kWepCompEndQuat,   qAim);
                    ue5::SafeWrite<ue5::Quat>(wc + ds::kWepCompDeltaQuat, qId);
                    ue5::SafeWrite<uint8_t>(wc + ds::kWepCompHasPrev, 0);
                    ue5::SafeWrite<int32_t>(wc + ds::kWepCompRecoilCnt, 0);

                    // Temporarily zero active weapon spread so bullet hits dead-center
                    uint8_t curSlot = ue5::SafeRead<uint8_t>(wc + ds::kWepCompCurrentSlot);
                    uintptr_t loadPtr = ue5::SafeRead<uintptr_t>(wc + ds::kWepCompLoadout);
                    int32_t   loadCnt = ue5::SafeRead<int32_t>(wc + ds::kWepCompLoadout + 8);
                    if (loadPtr && curSlot < loadCnt) {
                        uintptr_t def = ue5::SafeRead<uintptr_t>(loadPtr + (uintptr_t)curSlot * 8);
                        if (ue5::CanRead(def, ds::kWepDefAdsSpreadScale + 4)) {
                            spreadDef = def;
                            origSpread    = ue5::SafeRead<float>(def + ds::kWepDefSpreadRad);
                            origAdsSpread = ue5::SafeRead<float>(def + ds::kWepDefAdsSpreadScale);
                            ue5::SafeWrite<float>(def + ds::kWepDefSpreadRad, 0.f);
                            ue5::SafeWrite<float>(def + ds::kWepDefAdsSpreadScale, 0.f);
                        }
                    }
                    patched = true;
                }
            }
        }
    }

    ((FireOneShotFn)g_fireOneShotHook.tramp)(self, fireTime);

    if (patched) {
        ue5::SafeWrite<ue5::Quat>(wc + ds::kWepCompStartQuat, origStartQ);
        ue5::SafeWrite<ue5::Quat>(wc + ds::kWepCompEndQuat,   origEndQ);
        ue5::SafeWrite<ue5::Quat>(wc + ds::kWepCompDeltaQuat, origDeltaQ);
        ue5::SafeWrite<uint8_t>(wc + ds::kWepCompHasPrev, origHasPrev);
        ue5::SafeWrite<int32_t>(wc + ds::kWepCompRecoilCnt, origRecoilCnt);
        if (spreadDef) {
            ue5::SafeWrite<float>(spreadDef + ds::kWepDefSpreadRad, origSpread);
            ue5::SafeWrite<float>(spreadDef + ds::kWepDefAdsSpreadScale, origAdsSpread);
        }
    }
}

inline bool InstallFireOneShotHook() {
    if (!ue5::g_base) return false;
    static const uint8_t kPro[7] = { 0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x56 };
    return ue5::InstallInlineHook(g_fireOneShotHook, ue5::g_base + ds::kRvaZWeaponFireOneShot, (void*)&HookFireOneShot, 7, kPro, sizeof(kPro));
}

} // namespace ds_mod
