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

    // Smoothly attenuate lead at point-blank range (< 2m) to prevent close-quarters velocity jitter
    double rawDistCm = (targetPos - shootOrigin).Length();
    double closeScale = std::min(1.0, std::max(0.0, (rawDistCm - 60.0) / 140.0));
    double effLeadScale = (double)leadScale * closeScale;
    if (effLeadScale <= 0.001) return targetPos;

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
        pred = targetPos + targetVel * (tMove * effLeadScale);
    }
    // Gravity drop compensation over full ballistic flight time
    if (grav > 1.0 && tFlight > 0.0) {
        pred.z += 0.5 * grav * tFlight * tFlight * effLeadScale;
    }
    return pred;
}

inline double WrapAngle180(double deg) {
    deg = std::fmod(deg, 360.0);
    if (deg > 180.0)  deg -= 360.0;
    if (deg <= -180.0) deg += 360.0;
    return deg;
}

inline double ClampAxis360(double deg) {
    deg = std::fmod(deg, 360.0);
    if (deg < 0.0) deg += 360.0;
    return deg;
}

inline std::atomic<uintptr_t> g_aimStickyActor{0};

inline bool IsBossPriorityTarget(const EnemySnap& e) {
    return e.isBoss || e.kind == 5 || e.kind == 6 || e.kind == 7 || e.kind == 12;
}

inline bool FindBestTarget(const ue5::CamView& cam, float fovPx, int priority, int part, bool visOnly,
                           bool predict, float leadScale, const WeaponBallistics& bal,
                           ue5::Vec3& outPredWorld, ue5::Vec3& outVel, float& outSx, float& outSy,
                           EnemySnap* outSnap = nullptr, uintptr_t stickyActor = 0) {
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
        bool isSticky = (stickyActor != 0 && e.actor == stickyActor);
        float maxFov = isSticky ? (fovPx * 1.15f) : fovPx;
        if (pxDist > maxFov) continue;
        float score = pxDist;
        if (priority == 1) score = e.distM;
        else if (priority == 2) score = (IsBossPriorityTarget(e) ? 0.f : 100000.f) + pxDist;
        else if (priority == 3) score = e.hp + pxDist * 0.01f;
        // Hysteresis bonus prevents rapid target flicking between adjacent enemies in hordes
        if (isSticky) {
            if (priority == 0 || priority == 2) score = std::max(0.f, score * 0.65f - 20.f);
            else score *= 0.72f;
        }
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

// Game-Thread exact 3D angular ControlRotation aimbot (runs inside ZCharacter::Tick — zero queue lag, zero overshoot!)
inline void TickAimAssistMT(uintptr_t pc, float dt) {
    static bool s_hasPrevCtrl = false;
    static ue5::Rotator s_prevCtrl{};
    static double s_biasYaw = 0.0, s_biasPitch = 0.0;
    static uintptr_t s_velActor = 0;
    static ue5::Vec3 s_smoothVel{};

    if (!C.aimEnabled || g_menuOpen || !pc || dt <= 0.0001f || dt > 0.25f) {
        g_aimStickyActor.store(0, std::memory_order_relaxed);
        s_hasPrevCtrl = false;
        s_velActor = 0;
        return;
    }

    int sw = g_bw.load(std::memory_order_relaxed);
    int sh = g_bh.load(std::memory_order_relaxed);
    if (sw <= 0 || sh <= 0) return;

    if (!IsTriggerActive(C.aimTrigger, C.aimKey) || C.aimStrength <= 0.01f) {
        g_aimStickyActor.store(0, std::memory_order_relaxed);
        s_hasPrevCtrl = false;
        s_velActor = 0;
        return;
    }

    if (!ue5::CanRead(pc, ds::kPCControlRot + sizeof(ue5::Rotator))) return;
    ue5::CamView cam = ReadCameraLive(pc, sw, sh);
    if (!cam.valid) return;

    ue5::Rotator ctrlRot = ue5::SafeRead<ue5::Rotator>(pc + ds::kPCControlRot);
    if (!std::isfinite(ctrlRot.pitch) || !std::isfinite(ctrlRot.yaw)) return;

    // Measure exact recoil / view-bob offset between last frame's written ControlRotation and resulting CamCachePOV
    if (s_hasPrevCtrl) {
        double rawBiasYaw   = WrapAngle180(cam.rot.yaw   - s_prevCtrl.yaw);
        double rawBiasPitch = WrapAngle180(cam.rot.pitch - s_prevCtrl.pitch);
        if (std::fabs(rawBiasYaw) < 12.0 && std::fabs(rawBiasPitch) < 12.0) {
            s_biasYaw   = s_biasYaw   * 0.55 + rawBiasYaw   * 0.45;
            s_biasPitch = s_biasPitch * 0.55 + rawBiasPitch * 0.45;
        } else {
            s_biasYaw = s_biasPitch = 0.0;
        }
    } else {
        double rawBiasYaw   = WrapAngle180(cam.rot.yaw   - ctrlRot.yaw);
        double rawBiasPitch = WrapAngle180(cam.rot.pitch - ctrlRot.pitch);
        s_biasYaw   = (std::fabs(rawBiasYaw)   < 12.0) ? rawBiasYaw   : 0.0;
        s_biasPitch = (std::fabs(rawBiasPitch) < 12.0) ? rawBiasPitch : 0.0;
    }

    WeaponBallistics bal = ReadActiveBallistics();
    uintptr_t sticky = g_aimStickyActor.load(std::memory_order_relaxed);
    ue5::Vec3 wp{}, vel{};
    float sx = 0.f, sy = 0.f;
    EnemySnap locked{};
    if (!FindBestTarget(cam, C.aimFov, C.aimPriority, C.aimPart, C.aimVisOnly, C.aimPredict, C.aimLeadScale, bal, wp, vel, sx, sy, &locked, sticky)) {
        g_aimStickyActor.store(0, std::memory_order_relaxed);
        s_hasPrevCtrl = false;
        s_velActor = 0;
        return;
    }

    g_aimStickyActor.store(locked.actor, std::memory_order_relaxed);

    // Smooth target velocity for the locked actor to eliminate sudden lead spikes when enemies turn/collide
    if (C.aimPredict) {
        if (s_velActor != locked.actor) {
            s_velActor = locked.actor;
            s_smoothVel = vel;
        } else {
            double vAlpha = 1.0 - std::exp(-18.0 * (double)dt);
            s_smoothVel = s_smoothVel * (1.0 - vAlpha) + vel * vAlpha;
        }
        wp = PredictInterceptPoint(cam.loc, GetTargetPartWorld(locked, C.aimPart), s_smoothVel, bal, true, C.aimLeadScale);
    } else {
        s_velActor = locked.actor;
    }

    // Exact 3D direction -> world Euler angles from live camera origin
    ue5::Vec3 dir = wp - cam.loc;
    double horiz = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    if (horiz < 1e-3 && std::fabs(dir.z) < 1e-3) return;

    constexpr double kRad2Deg = 180.0 / 3.14159265358979323846;
    double desiredYaw   = std::atan2(dir.y, dir.x) * kRad2Deg;
    double desiredPitch = std::atan2(dir.z, horiz) * kRad2Deg;

    // Predicted camera orientation after this frame's UpdateCamera = ctrlRot + measured recoil/bob bias
    double curYaw   = ctrlRot.yaw   + s_biasYaw;
    double curPitch = ctrlRot.pitch + s_biasPitch;
    double errYaw   = WrapAngle180(desiredYaw   - curYaw);
    double errPitch = WrapAngle180(desiredPitch - curPitch);

    // Micro deadzone (0.04 deg ~ <0.5 px) eliminates sub-pixel jitter while locked
    double errMag = std::sqrt(errYaw * errYaw + errPitch * errPitch);
    if (errMag < 0.04) {
        s_prevCtrl = ctrlRot;
        s_hasPrevCtrl = true;
        return;
    }

    // Critically-damped frame-rate-independent exponential convergence: alpha in (0, 1.0] -> mathematically zero overshoot!
    float str01 = std::max(0.f, std::min(1.f, C.aimStrength / 10.f));
    double alpha = 1.0;
    if (str01 < 0.995f) {
        double rate = 4.0 + (double)str01 * (double)str01 * 46.0;
        alpha = 1.0 - std::exp(-rate * (double)dt);
    }

    double newYaw   = ClampAxis360(ctrlRot.yaw + errYaw * alpha);
    double curPitchSigned = WrapAngle180(ctrlRot.pitch);
    double newPitchSigned = std::max(-89.0, std::min(89.0, curPitchSigned + errPitch * alpha));
    double newPitch = ClampAxis360(newPitchSigned);

    ue5::Rotator outRot{ newPitch, newYaw, ctrlRot.roll };
    ue5::SafeWrite<ue5::Rotator>(pc + ds::kPCControlRot, outRot);
    s_prevCtrl = outRot;
    s_hasPrevCtrl = true;
}

// Overlay visual lock indicator & auto-fire (actual aiming runs overshoot-free on Game Thread via TickAimAssistMT)
inline void TickAimAssist(const ue5::CamView& cam, float /*dtSec*/) {
    g_aimHasLock = false;
    if (!C.aimEnabled || g_menuOpen || !cam.valid) {
        std::lock_guard<std::mutex> lk(g_lockInfoMtx);
        g_aimLockInfo.valid = false;
        return;
    }

    WeaponBallistics bal = ReadActiveBallistics();
    uintptr_t sticky = g_aimStickyActor.load(std::memory_order_relaxed);
    ue5::Vec3 wp{}, vel{};
    float sx = 0.f, sy = 0.f;
    EnemySnap locked{};
    if (!FindBestTarget(cam, C.aimFov, C.aimPriority, C.aimPart, C.aimVisOnly, C.aimPredict, C.aimLeadScale, bal, wp, vel, sx, sy, &locked, sticky)) {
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

    if (!IsTriggerActive(C.aimTrigger, C.aimKey)) return;

    float dx = sx - cam.screenW * 0.5f;
    float dy = sy - cam.screenH * 0.5f;
    float errPx = std::sqrt(dx * dx + dy * dy);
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
    ue5::Quat origStartQ{}, origEndQ{};
    uint8_t   origHasPrev = 0;
    int32_t   origRecoilCnt = 0;
    uintptr_t spreadRt = 0;
    float     origRtSpread = 0.f, origRtAdsSpread = 0.f;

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
                    origHasPrev   = ue5::SafeRead<uint8_t>(wc + ds::kWepCompHasPrev);
                    origRecoilCnt = ue5::SafeRead<int32_t>(wc + ds::kWepCompRecoilCnt);

                    ue5::Quat qAim = ue5::DirToQuat(dir);
                    ue5::SafeWrite<ue5::Vec3>(wc + ds::kWepCompStartLoc,  orig);
                    ue5::SafeWrite<ue5::Quat>(wc + ds::kWepCompStartQuat, qAim);
                    ue5::SafeWrite<ue5::Quat>(wc + ds::kWepCompEndQuat,   qAim);
                    ue5::SafeWrite<uint8_t>(wc + ds::kWepCompHasPrev, 0);
                    ue5::SafeWrite<int32_t>(wc + ds::kWepCompRecoilCnt, 0);

                    // Temporarily zero cached ZWeaponRuntime spread so bullet hits dead-center
                    if (ue5::g_base) {
                        uint8_t curSlot = ue5::SafeRead<uint8_t>(wc + ds::kWepCompCurrentSlot);
                        using GetRuntimeFn = void*(__fastcall*)(void*, int32_t);
                        uintptr_t rt = (uintptr_t)((GetRuntimeFn)(ue5::g_base + ds::kRvaGetWeaponRuntime))((void*)wc, (int32_t)curSlot);
                        if (ue5::CanRead(rt, ds::kWepRtAdsSpreadOff + 4)) {
                            spreadRt = rt;
                            origRtSpread    = ue5::SafeRead<float>(rt + ds::kWepRtSpreadOff);
                            origRtAdsSpread = ue5::SafeRead<float>(rt + ds::kWepRtAdsSpreadOff);
                            ue5::SafeWrite<float>(rt + ds::kWepRtSpreadOff, 0.f);
                            ue5::SafeWrite<float>(rt + ds::kWepRtAdsSpreadOff, 0.f);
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
        ue5::SafeWrite<uint8_t>(wc + ds::kWepCompHasPrev, origHasPrev);
        ue5::SafeWrite<int32_t>(wc + ds::kWepCompRecoilCnt, origRecoilCnt);
        if (spreadRt) {
            ue5::SafeWrite<float>(spreadRt + ds::kWepRtSpreadOff, origRtSpread);
            ue5::SafeWrite<float>(spreadRt + ds::kWepRtAdsSpreadOff, origRtAdsSpread);
        }
    }
}

inline bool InstallFireOneShotHook() {
    if (!ue5::g_base) return false;
    static const uint8_t kPro[8] = { 0x48, 0x89, 0x5C, 0x24, 0x18, 0x55, 0x56, 0x57 };
    return ue5::InstallInlineHook(g_fireOneShotHook, ue5::g_base + ds::kRvaZWeaponFireOneShot, (void*)&HookFireOneShot, 8, kPro, sizeof(kPro));
}

} // namespace ds_mod
