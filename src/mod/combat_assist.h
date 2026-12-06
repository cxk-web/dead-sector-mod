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
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        snap = g_enemySnap;
    }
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

// Smooth relative mouse assist (called in worker loop at ~60Hz when menu is closed)
inline void TickAimAssist(const ue5::CamView& cam) {
    g_aimHasLock = false;
    if (!C.aimEnabled || g_menuOpen || !cam.valid) return;

    ue5::Vec3 wp{};
    float sx = 0.f, sy = 0.f;
    if (!FindBestTarget(cam, C.aimFov, C.aimPriority, C.aimPart, C.aimVisOnly, wp, sx, sy)) return;

    g_aimHasLock = true;
    g_aimLockX = sx;
    g_aimLockY = sy;

    if (!IsTriggerActive(C.aimTrigger, C.aimKey)) return;

    float dx = sx - cam.screenW * 0.5f;
    float dy = sy - cam.screenH * 0.5f;
    float gain = 0.08f + (C.aimStrength / 10.f) * 0.52f;
    int mx = (int)roundf(dx * gain);
    int my = (int)roundf(dy * gain);
    if (mx != 0 || my != 0) {
        INPUT in{};
        in.type = INPUT_MOUSE;
        in.mi.dwFlags = MOUSEEVENTF_MOVE;
        in.mi.dx = mx;
        in.mi.dy = my;
        SendInput(1, &in, sizeof(INPUT));
    }

    if (C.aimAutoFire && std::sqrt(dx * dx + dy * dy) < 18.f) {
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

// ---- Silent Bullet Tracking Hook (ZWeaponComponent::ServerFire_Impl, RVA 0x56D95E0, stealLen=10) ----
inline ue5::InlineHook g_serverFireHook;
using ServerFireFn = void(__fastcall*)(void* self, ZShotParam* shot);

inline void __fastcall HookServerFire(void* self, ZShotParam* shot) {
    if (shot && ue5::CanRead((uintptr_t)shot, sizeof(ZShotParam))) {
        if (C.noSpread) shot->spread = 0.f;
        if (C.btEnabled && !g_menuOpen && IsTriggerActive(C.btTrigger, C.btKey)) {
            bool roll = (C.btChance >= 99.5f) || ((float)(rand() % 100) < C.btChance);
            ue5::CamView cam{};
            if (roll && g_cam.Read(cam)) {
                ue5::Vec3 targetPos{};
                float sx = 0.f, sy = 0.f;
                if (FindBestTarget(cam, C.btFov, C.btPriority, C.btPart, C.btVisOnly, targetPos, sx, sy)) {
                    ue5::Vec3 orig{ (double)shot->origin.x, (double)shot->origin.y, (double)shot->origin.z };
                    ue5::Vec3 dir = (targetPos - orig).Normalized();
                    if (dir.Length() > 0.5) {
                        shot->aim.x = (float)dir.x;
                        shot->aim.y = (float)dir.y;
                        shot->aim.z = (float)dir.z;
                        shot->spread = 0.f;
                    }
                }
            }
        }
    }
    ((ServerFireFn)g_serverFireHook.tramp)(self, shot);
}

inline bool InstallServerFireHook() {
    if (!ue5::g_base) return false;
    static const uint8_t kPro[6] = { 0x40, 0x55, 0x53, 0x56, 0x41, 0x54 };
    return ue5::InstallInlineHook(g_serverFireHook, ue5::g_base + ds::kRvaZWeaponServerFire, (void*)&HookServerFire, 10, kPro, sizeof(kPro));
}

} // namespace ds_mod
