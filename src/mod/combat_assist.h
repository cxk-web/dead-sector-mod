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

// Exact 4-iteration ballistic intercept solver for MothBallistics (FireModel=0), Projectiles (FireModel=1), & Beams (FireModel=4)
inline ue5::Vec3 PredictInterceptPoint(const ue5::Vec3& shootOrigin, const ue5::Vec3& targetPos,
                                       const ue5::Vec3& targetVel, const WeaponBallistics& bal,
                                       bool enabled, float leadScale) {
    if (!enabled || leadScale <= 0.001f) return targetPos;
    double spd    = bal.valid ? (double)bal.speedCmS : 25000.0;
    double ret100 = bal.valid ? std::max(0.4, std::min(1.0, (double)bal.ret100)) : 0.85;
    double syncW  = bal.valid ? std::max(0.0, std::min(0.15, (double)bal.syncWinS)) : 0.050;
    double grav   = bal.valid ? (double)bal.gravityCmS2 : 980.0;

    // Instant beam / melee: compensate only 1-frame tick ordering (~16ms)
    if (spd < 500.0) {
        return targetPos + targetVel * (0.016 * (double)leadScale);
    }

    ue5::Vec3 pred = targetPos;
    double tFlight = 0.0;
    for (int iter = 0; iter < 4; ++iter) {
        double distCm = (pred - shootOrigin).Length();
        double distM  = distCm * 0.01;
        double drag   = 1.0 - 0.5 * (1.0 - ret100) * std::min(1.5, distM * 0.01);
        double effSpd = std::max(500.0, spd * drag);
        tFlight = std::min(2.0, distCm / effSpd);

        // MothBallistics steps synchronously for syncW (50ms) on fire frame; beyond syncW is real-time flight + 1-tick hitbox latency
        double tMove = ((tFlight > syncW) ? (tFlight - syncW) : 0.0) + 0.018;
        pred = targetPos + targetVel * (tMove * (double)leadScale);
    }
    // Gravity drop compensation over full ballistic flight time
    if (grav > 1.0 && tFlight > 0.0) {
        pred.z += 0.5 * grav * tFlight * tFlight * (double)leadScale;
    }
    return pred;
}

inline bool IsBossPriorityTarget(const EnemySnap& e) {
    return e.isBoss || e.kind == 5 || e.kind == 6 || e.kind == 7 || e.kind == 12;
}

inline bool FindBestTarget(const ue5::CamView& cam, float fovPx, int priority, int part, bool visOnly,
                           bool predict, float leadScale, const WeaponBallistics& bal,
                           ue5::Vec3& outPredWorld, ue5::Vec3& outVel, float& outSx, float& outSy,
                           EnemySnap* outSnap = nullptr) {
    if (!cam.valid) return false;
    std::vector<EnemySnap> snap;
    RefreshEnemiesForFrame(snap, cam.loc);
    if (snap.empty()) return false;

    float cx = cam.screenW * 0.5f, cy = cam.screenH * 0.5f;
    float bestScore = 1e12f;
    bool found = false;

    for (const auto& e : snap) {
        if (visOnly && !e.visible) continue;
        if (e.distM > C.espEnemyMaxDist) continue;
        ue5::Vec3 rawWp = GetTargetPartWorld(e, part);
        ue5::Vec3 predWp = PredictInterceptPoint(cam.loc, rawWp, e.velocity, bal, predict, leadScale);
        float sx = 0.f, sy = 0.f;
        if (!ue5::ProjectW2S(cam, predWp, sx, sy)) continue;
        float dx = sx - cx, dy = sy - cy;
        float pxDist = std::sqrt(dx * dx + dy * dy);
        if (pxDist > fovPx) continue;
        float score = pxDist;
        if (priority == 1) score = e.distM;
        else if (priority == 2) score = (IsBossPriorityTarget(e) ? 0.f : 100000.f) + pxDist;
        else if (priority == 3) score = e.hp + pxDist * 0.01f;
        if (score < bestScore) {
            bestScore = score;
            outPredWorld = predWp;
            outVel = e.velocity;
            outSx = sx;
            outSy = sy;
            if (outSnap) *outSnap = e;
            found = true;
        }
    }
    return found;
}

// Smooth velocity-feedforward damped relative mouse assist (125Hz, ballistic lead + zero trailing lag on fast enemies!)
inline void TickAimAssist(const ue5::CamView& cam, float dtSec) {
    static float s_remX = 0.f, s_remY = 0.f;
    g_aimHasLock = false;
    if (!C.aimEnabled || g_menuOpen || !cam.valid) {
        s_remX = s_remY = 0.f;
        std::lock_guard<std::mutex> lk(g_lockInfoMtx);
        g_aimLockInfo.valid = false;
        return;
    }

    WeaponBallistics bal = ReadActiveBallistics();
    ue5::Vec3 wp{}, vel{};
    float sx = 0.f, sy = 0.f;
    EnemySnap locked{};
    if (!FindBestTarget(cam, C.aimFov, C.aimPriority, C.aimPart, C.aimVisOnly, C.aimPredict, C.aimLeadScale, bal, wp, vel, sx, sy, &locked)) {
        s_remX = s_remY = 0.f;
        std::lock_guard<std::mutex> lk(g_lockInfoMtx);
        g_aimLockInfo.valid = false;
        return;
    }

    g_aimHasLock = true;
    g_aimLockX = sx;
    g_aimLockY = sy;
    {
        std::lock_guard<std::mutex> lk(g_lockInfoMtx);
        g_aimLockInfo = { true, false, IsBossPriorityTarget(locked), locked.visible, locked.hp, locked.maxHp, locked.distM, sx, sy, locked.label };
    }

    if (!IsTriggerActive(C.aimTrigger, C.aimKey)) { s_remX = s_remY = 0.f; return; }

    float dx = sx - cam.screenW * 0.5f;
    float dy = sy - cam.screenH * 0.5f;
    float errPx = std::sqrt(dx * dx + dy * dy);
    float str01 = std::max(0.f, std::min(1.f, C.aimStrength / 10.f));

    // Screen-space target velocity feedforward: matches fast enemy motion without needing destabilizing high gain!
    float ffX = 0.f, ffY = 0.f;
    if (C.aimPredict && errPx < 110.f && vel.Length() > 15.0) {
        float nsx = 0.f, nsy = 0.f;
        double stepDt = std::max(0.004, std::min(0.025, (double)dtSec));
        if (ue5::ProjectW2S(cam, wp + vel * stepDt, nsx, nsy)) {
            float vxPx = std::max(-18.f, std::min(18.f, nsx - sx));
            float vyPx = std::max(-18.f, std::min(18.f, nsy - sy));
            float ffGain = 0.35f + str01 * 0.55f;
            ffX = vxPx * ffGain;
            ffY = vyPx * ffGain;
        }
    }

    if (errPx > 1.0f || std::fabs(ffX) > 0.3f || std::fabs(ffY) > 0.3f) {
        float gain = 0.07f + str01 * str01 * 0.36f;
        if (errPx < 4.5f) gain *= (0.45f + 0.55f * (errPx / 4.5f));
        float stepX = dx * gain + ffX + s_remX;
        float stepY = dy * gain + ffY + s_remY;
        const float kMaxStep = 55.f;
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

// Update BT visual lock indicator on worker loop (shows predicted intercept point!)
inline void TickBtIndicator(const ue5::CamView& cam) {
    g_btHasLock = false;
    if (!C.btEnabled || !cam.valid) {
        std::lock_guard<std::mutex> lk(g_lockInfoMtx);
        g_btLockInfo.valid = false;
        return;
    }
    WeaponBallistics bal = ReadActiveBallistics();
    ue5::Vec3 wp{}, vel{};
    float sx = 0.f, sy = 0.f;
    EnemySnap locked{};
    if (FindBestTarget(cam, C.btFov, C.btPriority, C.btPart, C.btVisOnly, C.btPredict, C.btLeadScale, bal, wp, vel, sx, sy, &locked)) {
        g_btHasLock = true;
        g_btLockX = sx;
        g_btLockY = sy;
        std::lock_guard<std::mutex> lk(g_lockInfoMtx);
        g_btLockInfo = { true, true, IsBossPriorityTarget(locked), locked.visible, locked.hp, locked.maxHp, locked.distM, sx, sy, locked.label };
    } else {
        std::lock_guard<std::mutex> lk(g_lockInfoMtx);
        g_btLockInfo.valid = false;
    }
}

// ---- True Silent Bullet Tracking Hook (ZWeaponComponent::FireOneShot, RVA 0x5A72C50, stealLen=7) ----
// Redirects StartLoc/StartQuat/EndQuat to exact ballistically-predicted intercept point BEFORE raycast, then restores cleanly!
inline ue5::InlineHook g_fireOneShotHook;
using FireOneShotFn = void(__fastcall*)(void* self, double fireTime);

inline void __fastcall HookFireOneShot(void* self, double fireTime) {
    ue5::ScopedHookCall hookGuard(g_fireOneShotHook);
    uintptr_t wc = (uintptr_t)self;
    bool patched = false;
    ue5::Vec3 origStartLoc{};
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
            WeaponBallistics bal = GetWeaponBallisticsMT(wc);
            ue5::Vec3 targetPos{}, targetVel{};
            float sx = 0.f, sy = 0.f;
            EnemySnap locked{};
            if (cam.valid && FindBestTarget(cam, C.btFov, C.btPriority, C.btPart, C.btVisOnly, C.btPredict, C.btLeadScale, bal, targetPos, targetVel, sx, sy, &locked)) {
                ue5::Vec3 orig = ue5::SafeRead<ue5::Vec3>(wc + ds::kWepCompEndLoc);
                if (!std::isfinite(orig.x) || (orig.x == 0.0 && orig.y == 0.0 && orig.z == 0.0)) {
                    orig = ue5::SafeRead<ue5::Vec3>(wc + ds::kWepCompStartLoc);
                }
                if (!std::isfinite(orig.x) || (orig.x == 0.0 && orig.y == 0.0 && orig.z == 0.0)) {
                    orig = cam.loc;
                }
                // Re-solve intercept from exact shot origin (eliminates camera-vs-muzzle offset in 3rd-person!)
                if (C.btPredict && (orig - cam.loc).Length() > 5.0) {
                    targetPos = PredictInterceptPoint(orig, GetTargetPartWorld(locked, C.btPart), targetVel, bal, C.btPredict, C.btLeadScale);
                }
                ue5::Vec3 dir = (targetPos - orig).Normalized();
                if (dir.Length() > 0.5) {
                    origStartLoc  = ue5::SafeRead<ue5::Vec3>(wc + ds::kWepCompStartLoc);
                    origStartQ    = ue5::SafeRead<ue5::Quat>(wc + ds::kWepCompStartQuat);
                    origEndQ      = ue5::SafeRead<ue5::Quat>(wc + ds::kWepCompEndQuat);
                    origDeltaQ    = ue5::SafeRead<ue5::Quat>(wc + ds::kWepCompDeltaQuat);
                    origHasPrev   = ue5::SafeRead<uint8_t>(wc + ds::kWepCompHasPrev);
                    origRecoilCnt = ue5::SafeRead<int32_t>(wc + ds::kWepCompRecoilCnt);

                    ue5::Quat qAim = ue5::DirToQuat(dir);
                    ue5::Quat qId{ 0.0, 0.0, 0.0, 1.0 };
                    ue5::SafeWrite<ue5::Vec3>(wc + ds::kWepCompStartLoc,  orig);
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
        ue5::SafeWrite<ue5::Vec3>(wc + ds::kWepCompStartLoc,  origStartLoc);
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
    static const uint8_t kPro[8] = { 0x40, 0x55, 0x53, 0x57, 0x41, 0x55, 0x41, 0x56 };
    return ue5::InstallInlineHook(g_fireOneShotHook, ue5::g_base + ds::kRvaZWeaponFireOneShot, (void*)&HookFireOneShot, 8, kPro, sizeof(kPro));
}

} // namespace ds_mod
