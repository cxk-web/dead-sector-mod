#pragma once
#include <mutex>
#include <deque>
#include <unordered_map>
#include <cmath>
#include "scanner.h"
#include "ui_widgets.h"

namespace ds_mod {

// ---- Baseline snapshots for clean restoration on disable or unload ----
struct WeaponBaseline {
    float damage = 0.f;
    float rpm = 0.f;
    float reloadSec = 0.f;
    float spreadRad = 0.f;
    float adsSpread = 0.f;
    float recoilRad = 0.f;
    float elemChance = 0.f;
};

struct EnemyBaseline {
    int32_t maxHp = 0;
    float   speed = 0.f;
};

inline std::unordered_map<uintptr_t, WeaponBaseline> g_wepBase;
inline std::unordered_map<uintptr_t, EnemyBaseline>  g_enemyBase;
inline float g_baseWalkSpeed = 0.f;
inline float g_baseCrouchSpeed = 0.f;
inline float g_baseGravity = 1.f;
inline float g_baseMaxHp = 110.f;
inline int   g_savedPoints = -1;
inline bool  g_hasPlayerBase = false;
inline bool  g_prevInfHealth = false;
inline bool  g_prevInfAmmo = false;
inline bool  g_prevFly = false;
inline bool  g_prevNoclip = false;
inline bool  g_prevTP = false;
inline std::atomic<uint64_t> g_mtTickCount{0};
inline std::atomic<bool>     g_unloadRestoreDone{false};
inline std::atomic<bool>     g_wantUnloadRestore{false};

// ---- Main-Thread Job Queue ----
enum MtJobKind : int {
    JOB_REFILL_AMMO = 1,
    JOB_GIVE_UPGRADE,
    JOB_RANDOM_UPGRADE,
    JOB_ALL_UPGRADES,
    JOB_TRIGGER_DRAFT,
    JOB_GIVE_WEAPON,
    JOB_CLEAR_ENEMIES,
    JOB_SUMMON_ENEMY,
    JOB_REVIVE_HEAL,
    JOB_POWER_ON,
    JOB_OPEN_DOORS,
    JOB_ADD_POINTS,
    JOB_TP_PLAYERS_HERE,
    JOB_RESTORE_ALL
};

struct MtJob {
    MtJobKind kind = JOB_REFILL_AMMO;
    int       argI = 0;
    ue5::FName argName{};
};

inline std::mutex        g_jobMtx;
inline std::deque<MtJob> g_jobQueue;

inline void QueueJob(MtJobKind kind, int argI = 0, ue5::FName argName = {}) {
    std::lock_guard<std::mutex> lk(g_jobMtx);
    if (g_jobQueue.size() < 256) g_jobQueue.push_back({ kind, argI, argName });
}

// Scoped helper for invoking ZCheatComponent native helpers safely on Game Thread
struct ScopedDevFlag {
    uint8_t* ptr = nullptr;
    uint8_t  orig = 1;
    ScopedDevFlag() {
        if (ue5::g_base) {
            ptr = (uint8_t*)(ue5::g_base + ds::kRvaCheatShippingFlag);
            if (!IsBadWritePtr(ptr, 1)) { orig = *ptr; *ptr = 0; }
            else ptr = nullptr;
        }
    }
    ~ScopedDevFlag() {
        if (ptr) *ptr = orig;
    }
};

// ---- Official Field Upgrade Application (ZPlayerMetaComponent) ----
inline bool ApplyFieldUpgradeMT(uintptr_t meta, uint8_t upgradeId) {
    if (!meta || !ue5::IsLiveUObject(meta) || upgradeId >= 33 || !ue5::g_base) return false;
    using LookupFn  = const void*(__fastcall*)(uint8_t);
    using ApplyFn   = void(__fastcall*)(void*, const void*);
    using RefreshFn = void(__fastcall*)(void*);

    auto lookupRow  = (LookupFn)(ue5::g_base + ds::kRvaZMetaLookupUpgradeRow);
    auto applyRow   = (ApplyFn)(ue5::g_base + ds::kRvaZMetaApplyUpgradeRow);
    auto refreshMod = (RefreshFn)(ue5::g_base + ds::kRvaZMetaRefreshMods);

    const void* row = lookupRow(upgradeId);
    if (!row) return false;

    // Increment stack counter at meta + 0x4F0 + id*4 and total count at meta + 0x1B8
    int32_t curStacks = ue5::SafeRead<int32_t>(meta + ds::kMetaUpgradeStacks + (uintptr_t)upgradeId * 4);
    ue5::SafeWrite<int32_t>(meta + ds::kMetaUpgradeStacks + (uintptr_t)upgradeId * 4, curStacks + 1);
    int32_t totalPicked = ue5::SafeRead<int32_t>(meta + ds::kMetaTotalPicked);
    ue5::SafeWrite<int32_t>(meta + ds::kMetaTotalPicked, totalPicked + 1);

    // Apply stat modifier directly via game's own ApplyUpgradeRow(&meta->ModStats, row) and refresh
    applyRow((void*)(meta + ds::kMetaModStats), row);
    refreshMod((void*)meta);
    return true;
}

inline void TriggerDraftMT(uintptr_t meta, int round) {
    if (!meta || !ue5::IsLiveUObject(meta) || !ue5::g_base) return;
    using OfferFn = void(__fastcall*)(void*, int32_t);
    auto offer = (OfferFn)(ue5::g_base + ds::kRvaZMetaOfferDraft);
    offer((void*)meta, round > 0 ? round : 1);
}

// ---- Refill Ammo directly on ZWeaponComponent::State.Ammo ----
inline void RefillAmmoMT(uintptr_t localChar, bool mag, bool reserve) {
    if (!localChar || !ue5::IsLiveUObject(localChar)) return;
    uintptr_t wcomp = ue5::SafeRead<uintptr_t>(localChar + ds::kCharWeaponComp);
    if (!ue5::CanRead(wcomp, ds::kWepCompCurrentSlot + 4)) return;

    uintptr_t loadPtr = ue5::SafeRead<uintptr_t>(wcomp + ds::kWepCompLoadout);
    int32_t   loadCnt = ue5::SafeRead<int32_t>(wcomp + ds::kWepCompLoadout + 8);
    uintptr_t ammoPtr = ue5::SafeRead<uintptr_t>(wcomp + ds::kWepCompAmmo);
    int32_t   ammoCnt = ue5::SafeRead<int32_t>(wcomp + ds::kWepCompAmmo + 8);
    if (!loadPtr || !ammoPtr || loadCnt <= 0 || ammoCnt <= 0) return;

    int n = std::min(loadCnt, std::min(ammoCnt, 8));
    for (int i = 0; i < n; ++i) {
        uintptr_t def = ue5::SafeRead<uintptr_t>(loadPtr + (uintptr_t)i * 8);
        if (!ue5::CanRead(def, ds::kWepDefReserveMax + 8)) continue;
        int32_t maxMag = ue5::SafeRead<int32_t>(def + ds::kWepDefMagSize);
        int32_t maxRes = ue5::SafeRead<int32_t>(def + ds::kWepDefReserveMax);
        uintptr_t slotAddr = ammoPtr + (uintptr_t)i * sizeof(ue5::ZAmmoSlot);
        if (!ue5::CanRead(slotAddr, sizeof(ue5::ZAmmoSlot))) continue;
        if (mag && maxMag > 0) {
            int32_t cur = ue5::SafeRead<int32_t>(slotAddr + 0);
            if (cur < maxMag) ue5::SafeWrite<int32_t>(slotAddr + 0, maxMag);
        }
        if (reserve && maxRes > 0) {
            int32_t cur = ue5::SafeRead<int32_t>(slotAddr + 4);
            if (cur < maxRes) ue5::SafeWrite<int32_t>(slotAddr + 4, maxRes);
        }
    }
}

// ---- Weapon Tuning (with baseline tracking & restore) ----
inline void ApplyWeaponTuningMT(uintptr_t localChar, bool forceRestore = false) {
    if (!localChar || !ue5::IsLiveUObject(localChar)) return;
    uintptr_t wcomp = ue5::SafeRead<uintptr_t>(localChar + ds::kCharWeaponComp);
    if (!ue5::CanRead(wcomp, ds::kWepCompCurrentSlot + 4)) return;

    uintptr_t loadPtr = ue5::SafeRead<uintptr_t>(wcomp + ds::kWepCompLoadout);
    int32_t   loadCnt = ue5::SafeRead<int32_t>(wcomp + ds::kWepCompLoadout + 8);
    if (!loadPtr || loadCnt <= 0 || loadCnt > 8) return;

    for (int i = 0; i < loadCnt; ++i) {
        uintptr_t def = ue5::SafeRead<uintptr_t>(loadPtr + (uintptr_t)i * 8);
        if (!ue5::CanRead(def, ds::kWepDefReloadSeconds + 8)) continue;

        auto it = g_wepBase.find(def);
        if (it == g_wepBase.end()) {
            WeaponBaseline b{};
            b.damage     = ue5::SafeRead<float>(def + ds::kWepDefDamage);
            b.rpm        = ue5::SafeRead<float>(def + ds::kWepDefRpm);
            b.reloadSec  = ue5::SafeRead<float>(def + ds::kWepDefReloadSeconds);
            b.spreadRad  = ue5::SafeRead<float>(def + ds::kWepDefSpreadRad);
            b.adsSpread  = ue5::SafeRead<float>(def + ds::kWepDefAdsSpreadScale);
            b.recoilRad  = ue5::SafeRead<float>(def + ds::kWepDefRecoilRad);
            b.elemChance = ue5::SafeRead<float>(def + ds::kWepDefElementChance);
            it = g_wepBase.emplace(def, b).first;
        }
        const WeaponBaseline& b = it->second;
        if (forceRestore) {
            ue5::SafeWrite<float>(def + ds::kWepDefDamage,        b.damage);
            ue5::SafeWrite<float>(def + ds::kWepDefRpm,           b.rpm);
            ue5::SafeWrite<float>(def + ds::kWepDefReloadSeconds, b.reloadSec);
            ue5::SafeWrite<float>(def + ds::kWepDefSpreadRad,     b.spreadRad);
            ue5::SafeWrite<float>(def + ds::kWepDefAdsSpreadScale,b.adsSpread);
            ue5::SafeWrite<float>(def + ds::kWepDefRecoilRad,     b.recoilRad);
            ue5::SafeWrite<float>(def + ds::kWepDefElementChance, b.elemChance);
        } else {
            ue5::SafeWrite<float>(def + ds::kWepDefDamage,        b.damage * C.wepDamageMul);
            ue5::SafeWrite<float>(def + ds::kWepDefRpm,           b.rpm * C.wepRpmMul);
            ue5::SafeWrite<float>(def + ds::kWepDefReloadSeconds, b.reloadSec / std::max(0.2f, C.wepReloadMul));
            ue5::SafeWrite<float>(def + ds::kWepDefSpreadRad,     C.noSpread ? 0.f : b.spreadRad);
            ue5::SafeWrite<float>(def + ds::kWepDefAdsSpreadScale,C.noSpread ? 0.f : b.adsSpread);
            ue5::SafeWrite<float>(def + ds::kWepDefRecoilRad,     C.noRecoil ? 0.f : b.recoilRad);
            if (C.elemChance >= 0.f) {
                ue5::SafeWrite<float>(def + ds::kWepDefElementChance, C.elemChance * 0.01f);
            } else {
                ue5::SafeWrite<float>(def + ds::kWepDefElementChance, b.elemChance);
            }
        }
    }
}

// ---- Enemy Attribute Tuning & Clear (No Wave / No Loop) ----
inline void ClearAllEnemiesMT() {
    if (!ue5::g_base) return;
    using ForcedDeathFn = void(__fastcall*)(void*, void*);
    auto forceDie = (ForcedDeathFn)(ue5::g_base + ds::kRvaZEnemyForcedDeath);
    std::vector<uintptr_t> list;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        for (const auto& e : g_enemySnap) list.push_back(e.actor);
    }
    for (uintptr_t e : list) {
        if (!ue5::IsLiveUObject(e)) continue;
        if (ue5::GetObjClass(e) == GCls.clsZEnemy && ue5::SafeRead<uint8_t>(e + ds::kEnemyLifeState) == 0) {
            ue5::SafeWrite<int32_t>(e + ds::kEnemyCurHP, 0);
            ue5::SafeWrite<int32_t>(e + ds::kEnemyCurHPMirror, 0);
            ue5::SafeWrite<uint8_t>(e + ds::kEnemyForcedDeath, 1);
            forceDie((void*)e, nullptr);
        }
    }
}

inline void ApplyEnemyTuningMT(bool forceRestore = false) {
    bool needHp    = !forceRestore && (C.oneHitKill || fabsf(C.enemyHpMul - 1.f) > 0.005f);
    bool needSpeed = !forceRestore && (C.freezeEnemies || fabsf(C.enemySpeedMul - 1.f) > 0.005f);
    if (!forceRestore && !needHp && !needSpeed && g_enemyBase.empty()) return;

    std::vector<uintptr_t> list;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        for (const auto& e : g_enemySnap) list.push_back(e.actor);
    }
    for (uintptr_t e : list) {
        if (!ue5::IsLiveUObject(e) || ue5::GetObjClass(e) != GCls.clsZEnemy) continue;
        if (ue5::SafeRead<uint8_t>(e + ds::kEnemyLifeState) != 0) continue;

        auto it = g_enemyBase.find(e);
        if (it == g_enemyBase.end()) {
            EnemyBaseline b{};
            b.maxHp = ue5::SafeRead<int32_t>(e + ds::kEnemyMaxHP);
            b.speed = ue5::SafeRead<float>(e + ds::kEnemyMoveSpeed);
            it = g_enemyBase.emplace(e, b).first;
        }
        const EnemyBaseline& b = it->second;
        if (forceRestore) {
            if (b.maxHp > 0) {
                ue5::SafeWrite<int32_t>(e + ds::kEnemyMaxHP, b.maxHp);
                int32_t cur = ue5::SafeRead<int32_t>(e + ds::kEnemyCurHP);
                if (cur > b.maxHp) {
                    ue5::SafeWrite<int32_t>(e + ds::kEnemyCurHP, b.maxHp);
                    ue5::SafeWrite<int32_t>(e + ds::kEnemyCurHPMirror, b.maxHp);
                }
            }
            if (b.speed > 0.f) ue5::SafeWrite<float>(e + ds::kEnemyMoveSpeed, b.speed);
        } else {
            if (C.oneHitKill) {
                ue5::SafeWrite<int32_t>(e + ds::kEnemyCurHP, 100);
                ue5::SafeWrite<int32_t>(e + ds::kEnemyCurHPMirror, 100);
            } else if (fabsf(C.enemyHpMul - 1.f) > 0.005f && b.maxHp > 0) {
                int64_t nm = (int64_t)((double)b.maxHp * (double)C.enemyHpMul);
                if (nm < 1000) nm = 1000;
                if (nm > 2000000000LL) nm = 2000000000LL;
                int32_t curMax = ue5::SafeRead<int32_t>(e + ds::kEnemyMaxHP);
                if (curMax != (int32_t)nm) {
                    ue5::SafeWrite<int32_t>(e + ds::kEnemyMaxHP, (int32_t)nm);
                    ue5::SafeWrite<int32_t>(e + ds::kEnemyCurHP, (int32_t)nm);
                    ue5::SafeWrite<int32_t>(e + ds::kEnemyCurHPMirror, (int32_t)nm);
                }
            }
            if (b.speed > 0.f) {
                float spd = C.freezeEnemies ? 0.f : (b.speed * C.enemySpeedMul);
                ue5::SafeWrite<float>(e + ds::kEnemyMoveSpeed, spd);
            }
        }
    }
    if (forceRestore) g_enemyBase.clear();
}

// ---- Player State, Movement, Doors, Power, Third Person ----
inline void ApplyPlayerAndMoveMT(const WorldSnap& ws, float dt, bool forceRestore = false) {
    if (!ws.localChar || !ue5::IsLiveUObject(ws.localChar)) return;
    uintptr_t ch = ws.localChar;
    uintptr_t mv = ue5::SafeRead<uintptr_t>(ch + ds::kCharMovement);

    if (!g_hasPlayerBase && ue5::CanRead(mv, ds::kMoveMaxFlySpeed + 8)) {
        g_baseWalkSpeed   = ue5::SafeRead<float>(mv + ds::kMoveMaxWalkSpeed);
        g_baseCrouchSpeed = ue5::SafeRead<float>(mv + ds::kMoveMaxWalkCrouched);
        g_baseGravity     = ue5::SafeRead<float>(mv + ds::kMoveGravityScale);
        g_baseMaxHp       = ue5::SafeRead<float>(ch + ds::kCharMaxHealth);
        if (g_baseWalkSpeed < 100.f) g_baseWalkSpeed = 450.f;
        if (g_baseMaxHp < 10.f) g_baseMaxHp = 110.f;
        g_hasPlayerBase = true;
    }

    // ZCheatComponent official Infinite Health / Infinite Ammo flags
    if (ws.localCheat && ue5::IsLiveUObject(ws.localCheat)) {
        bool wantGod  = !forceRestore && C.godMode;
        bool wantAmmo = !forceRestore && (C.infMag && C.infReserve);
        if (wantGod != g_prevInfHealth) {
            using SetBoolFn = void(__fastcall*)(void*, uint8_t, int32_t);
            ScopedDevFlag guard;
            ((SetBoolFn)(ue5::g_base + ds::kRvaZCheatSetHealth))((void*)ws.localCheat, wantGod ? 1 : 0, 0);
            g_prevInfHealth = wantGod;
        }
        if (wantAmmo != g_prevInfAmmo) {
            using SetBoolFn = void(__fastcall*)(void*, uint8_t, int32_t);
            ScopedDevFlag guard;
            ((SetBoolFn)(ue5::g_base + ds::kRvaZCheatSetAmmo))((void*)ws.localCheat, wantAmmo ? 1 : 0, 0);
            g_prevInfAmmo = wantAmmo;
        }
    }

    // Max HP & God Mode HP maintenance
    if (forceRestore) {
        if (g_hasPlayerBase) ue5::SafeWrite<float>(ch + ds::kCharMaxHealth, g_baseMaxHp);
    } else {
        float targetMax = C.useCustomMaxHp ? C.customMaxHp : g_baseMaxHp;
        if (targetMax >= 10.f) {
            float curMax = ue5::SafeRead<float>(ch + ds::kCharMaxHealth);
            if (fabsf(curMax - targetMax) > 0.5f) {
                ue5::SafeWrite<float>(ch + ds::kCharMaxHealth, targetMax);
                if (C.useCustomMaxHp) ue5::SafeWrite<float>(ch + ds::kCharHealth, targetMax);
            }
        }
        if (C.godMode) {
            float mx = ue5::SafeRead<float>(ch + ds::kCharMaxHealth);
            if (mx >= 10.f) ue5::SafeWrite<float>(ch + ds::kCharHealth, mx);
        }
    }

    // Points maintenance
    if (ws.localPS && ue5::IsLiveUObject(ws.localPS)) {
        if (!forceRestore && C.infPoints) {
            if (g_savedPoints < 0) g_savedPoints = ue5::SafeRead<int32_t>(ws.localPS + ds::kPSPoints);
            ue5::SafeWrite<int32_t>(ws.localPS + ds::kPSPoints, 999999);
        } else if (g_savedPoints >= 0) {
            ue5::SafeWrite<int32_t>(ws.localPS + ds::kPSPoints, g_savedPoints);
            g_savedPoints = -1;
        }
    }

    // Walk Speed, Fly & Noclip
    if (ue5::CanRead(mv, ds::kMoveCheatFlying + 8)) {
        if (forceRestore) {
            if (g_hasPlayerBase) {
                ue5::SafeWrite<float>(mv + ds::kMoveMaxWalkSpeed, g_baseWalkSpeed);
                ue5::SafeWrite<float>(mv + ds::kMoveMaxWalkCrouched, g_baseCrouchSpeed);
                ue5::SafeWrite<float>(mv + ds::kMoveGravityScale, g_baseGravity);
                ue5::SafeWrite<uint8_t>(mv + ds::kMoveMode, 1); // Walking
            }
        } else {
            if (g_hasPlayerBase) {
                ue5::SafeWrite<float>(mv + ds::kMoveMaxWalkSpeed, g_baseWalkSpeed * C.playerSpeedMul);
                ue5::SafeWrite<float>(mv + ds::kMoveMaxWalkCrouched, g_baseCrouchSpeed * C.playerSpeedMul);
            }
            if (C.flyMode) {
                ue5::SafeWrite<float>(mv + ds::kMoveGravityScale, 0.f);
                ue5::SafeWrite<uint8_t>(mv + ds::kMoveMode, 5); // MOVE_Flying
                ue5::SafeWrite<float>(mv + ds::kMoveMaxFlySpeed, C.flySpeed * 120.f);
                // Vertical control with PageUp / PageDown (or Space / Ctrl)
                ue5::Vec3 loc{};
                uintptr_t root = ue5::SafeRead<uintptr_t>(ch + ds::kActorRootComp);
                if (ue5::CanRead(root, ds::kSceneRelLocation + 24)) {
                    loc = ue5::SafeRead<ue5::Vec3>(root + ds::kSceneRelLocation);
                    double vz = 0.0;
                    if (GetAsyncKeyState(VK_PRIOR) & 0x8000) vz += (double)C.flySpeed * 80.0 * dt;
                    if (GetAsyncKeyState(VK_NEXT)  & 0x8000) vz -= (double)C.flySpeed * 80.0 * dt;
                    if (vz != 0.0) {
                        loc.z += vz;
                        ue5::SafeWrite<ue5::Vec3>(root + ds::kSceneRelLocation, loc);
                    }
                }
                g_prevFly = true;
            } else if (g_prevFly) {
                ue5::SafeWrite<float>(mv + ds::kMoveGravityScale, g_baseGravity);
                ue5::SafeWrite<uint8_t>(mv + ds::kMoveMode, 1);
                g_prevFly = false;
            }
        }
    }

    // Noclip: toggle actor collision enabled flag on capsule
    uintptr_t cap = ue5::SafeRead<uintptr_t>(ch + ds::kCharCapsule);
    if (ue5::CanRead(cap, 0x100)) {
        bool wantNoClip = !forceRestore && C.noclipMode;
        if (wantNoClip != g_prevNoclip) {
            // AActor::bActorEnableCollision is in AActor+0x5C (bit 0x40 in UE5); also call SetActorEnableCollision via ProcessEvent!
            static uintptr_t fnSetCol = 0;
            if (!fnSetCol) {
                uintptr_t clsAct = ue5::FindObjectByName("Actor", "Class");
                if (clsAct) fnSetCol = ue5::FindFunctionOnClass(clsAct, "SetActorEnableCollision");
            }
            if (fnSetCol) {
                uint8_t param = wantNoClip ? 0 : 1;
                ue5::CallProcessEvent(ch, fnSetCol, &param);
            }
            g_prevNoclip = wantNoClip;
        }
    }

    // Third Person via native ZShoulderView / Camera relative offset
    uintptr_t camComp = ue5::SafeRead<uintptr_t>(ch + ds::kCharCamera);
    if (ue5::CanRead(camComp, ds::kSceneRelLocation + 24)) {
        bool wantTP = !forceRestore && C.thirdPerson;
        if (wantTP) {
            ue5::Vec3 rel{ -(double)C.tpDist * 100.0, 45.0, 78.0 };
            ue5::SafeWrite<ue5::Vec3>(camComp + ds::kSceneRelLocation, rel);
            // Adjust FOV on CameraComponent (standard UE5 UCameraComponent::FieldOfView is around +0x250..0x290; cache via reflection)
            static int32_t s_fovOff = -2;
            if (s_fovOff == -2) {
                uintptr_t clsCam = ue5::FindObjectByName("CameraComponent", "Class");
                s_fovOff = clsCam ? ue5::FindPropertyOffset(clsCam, "FieldOfView") : -1;
            }
            if (s_fovOff > 0) ue5::SafeWrite<float>(camComp + (uint32_t)s_fovOff, C.tpFov);
            g_prevTP = true;
        } else if (g_prevTP) {
            ue5::Vec3 rel{ 0.0, 0.0, 64.0 };
            ue5::SafeWrite<ue5::Vec3>(camComp + ds::kSceneRelLocation, rel);
            g_prevTP = false;
        }
    }
}

// ---- Execute queued Main-Thread Jobs ----
inline void ProcessMtJobs(const WorldSnap& ws) {
    for (int iter = 0; iter < 4; ++iter) {
        MtJob job{};
        {
            std::lock_guard<std::mutex> lk(g_jobMtx);
            if (g_jobQueue.empty()) break;
            job = g_jobQueue.front();
            g_jobQueue.pop_front();
        }
        switch (job.kind) {
            case JOB_REFILL_AMMO:
                RefillAmmoMT(ws.localChar, true, true);
                ShowToast(T(L"弹药已补满", L"彈藥已補滿", L"Ammo refilled"));
                break;
            case JOB_GIVE_UPGRADE:
                if (ApplyFieldUpgradeMT(ws.localMeta, (uint8_t)job.argI)) {
                    ShowToast(T(L"战地升级已生效", L"戰地升級已生效", L"Field Upgrade applied"));
                }
                break;
            case JOB_RANDOM_UPGRADE: {
                uint8_t rid = (uint8_t)(GetTickCount() % 33);
                if (ApplyFieldUpgradeMT(ws.localMeta, rid)) {
                    ShowToast(T(L"已随机获取战地升级", L"已隨機獲得戰地升級", L"Random Field Upgrade applied"));
                }
                break;
            }
            case JOB_ALL_UPGRADES:
                for (uint8_t i = 0; i < 33; ++i) ApplyFieldUpgradeMT(ws.localMeta, i);
                ShowToast(T(L"全部 33 项战地升级已发放", L"全部 33 項戰地升級已發放", L"All 33 Field Upgrades granted"));
                break;
            case JOB_TRIGGER_DRAFT:
                TriggerDraftMT(ws.localMeta, ws.round > 0 ? ws.round : 1);
                ShowToast(T(L"已触发战地升级抽选", L"已觸發戰地升級抽選", L"Field Upgrade draft triggered"));
                break;
            case JOB_GIVE_WEAPON:
                if (ws.localCheat && ue5::IsLiveUObject(ws.localCheat) && job.argName.compIdx > 0) {
                    using GiveFn = void(__fastcall*)(void*, ue5::FName, int32_t);
                    ScopedDevFlag guard;
                    ((GiveFn)(ue5::g_base + ds::kRvaZCheatGive))((void*)ws.localCheat, job.argName, 0);
                    ShowToast(T(L"枪械已发放至装备栏", L"槍械已發放至裝備欄", L"Weapon granted"));
                }
                break;
            case JOB_CLEAR_ENEMIES:
                ClearAllEnemiesMT();
                ShowToast(T(L"已清理当前全部敌人", L"已清理目前全部敵人", L"Cleared all active enemies"));
                break;
            case JOB_SUMMON_ENEMY:
                if (ws.localCheat && ue5::IsLiveUObject(ws.localCheat) && job.argName.compIdx > 0) {
                    using SpawnFn = void(__fastcall*)(void*, ue5::FName, int32_t);
                    ScopedDevFlag guard;
                    int cnt = std::max(1, std::min(20, job.argI));
                    for (int k = 0; k < cnt; ++k) {
                        ((SpawnFn)(ue5::g_base + ds::kRvaZCheatSpawn))((void*)ws.localCheat, job.argName, 0);
                    }
                    ShowToast(T(L"已生成目标敌人", L"已生成目標敵人", L"Enemies spawned"));
                }
                break;
            case JOB_REVIVE_HEAL:
                if (ws.localChar && ue5::IsLiveUObject(ws.localChar)) {
                    float mx = ue5::SafeRead<float>(ws.localChar + ds::kCharMaxHealth);
                    ue5::SafeWrite<float>(ws.localChar + ds::kCharHealth, mx > 10.f ? mx : 110.f);
                }
                if (ws.localPS && ue5::IsLiveUObject(ws.localPS)) {
                    ue5::SafeWrite<uint8_t>(ws.localPS + ds::kPSDowned, 0);
                    ue5::SafeWrite<float>(ws.localPS + ds::kPSHealth01, 1.f);
                }
                ShowToast(T(L"已复活并回满生命", L"已復活並回滿生命", L"Revived & healed to full"));
                break;
            case JOB_POWER_ON:
                if (ws.gameState && ue5::IsLiveUObject(ws.gameState)) {
                    ue5::SafeWrite<uint8_t>(ws.gameState + ds::kGSFieldPower, 1);
                    uintptr_t fnOnRep = ue5::FindFunctionOnClass(GCls.clsZGameState, "OnRep_FieldPower");
                    if (fnOnRep) ue5::CallProcessEvent(ws.gameState, fnOnRep, nullptr);
                    ShowToast(T(L"全场电源已接通", L"全場電源已接通", L"Field power activated"));
                }
                break;
            case JOB_OPEN_DOORS: {
                uintptr_t world = ue5::GetGWorld();
                uintptr_t plevel = world ? ue5::SafeRead<uintptr_t>(world + ds::kWorldPersistentLevel) : 0;
                uintptr_t aptr = plevel ? ue5::SafeRead<uintptr_t>(plevel + ds::kLevelActors) : 0;
                int32_t acnt = plevel ? ue5::SafeRead<int32_t>(plevel + ds::kLevelActors + 8) : 0;
                uintptr_t fnDestroy = 0;
                uintptr_t clsAct = ue5::FindObjectByName("Actor", "Class");
                if (clsAct) fnDestroy = ue5::FindFunctionOnClass(clsAct, "K2_DestroyActor");
                int opened = 0;
                for (int i = 0; i < acnt && aptr; ++i) {
                    uintptr_t a = ue5::SafeRead<uintptr_t>(aptr + (uintptr_t)i * 8);
                    if (a && ue5::GetObjClass(a) == GCls.clsZSectorDoor && fnDestroy) {
                        ue5::CallProcessEvent(a, fnDestroy, nullptr);
                        ++opened;
                    }
                }
                ShowToast(opened > 0 ? T(L"已打开全部区域门", L"已打開全部區域門", L"All sector doors opened")
                                     : T(L"当前无待开区域门", L"目前無待開區域門", L"No sector doors found"));
                break;
            }
            case JOB_ADD_POINTS:
                if (ws.localPS && ue5::IsLiveUObject(ws.localPS)) {
                    int32_t cur = ue5::SafeRead<int32_t>(ws.localPS + ds::kPSPoints);
                    ue5::SafeWrite<int32_t>(ws.localPS + ds::kPSPoints, cur + job.argI);
                }
                break;
            case JOB_RESTORE_ALL:
                ApplyWeaponTuningMT(ws.localChar, true);
                ApplyEnemyTuningMT(true);
                ApplyPlayerAndMoveMT(ws, 0.f, true);
                g_unloadRestoreDone.store(true);
                break;
            default: break;
        }
    }
}

// ---- Game-Thread Tick Hook (ZCharacter::Tick, RVA 0x5080910, stealLen=9, zero RIP-rel) ----
inline ue5::InlineHook g_charTickHook;
using CharTickFn = void(__fastcall*)(void* self, float dt);

inline void __fastcall HookZCharTick(void* self, float dt) {
    ((CharTickFn)g_charTickHook.tramp)(self, dt);

    // Run once per frame ONLY for the local player's ZCharacter
    WorldSnap ws;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        ws = g_worldSnap;
    }
    if ((uintptr_t)self != ws.localChar) return;
    g_mtTickCount.fetch_add(1, std::memory_order_relaxed);

    if (g_wantUnloadRestore.load()) {
        ApplyWeaponTuningMT(ws.localChar, true);
        ApplyEnemyTuningMT(true);
        ApplyPlayerAndMoveMT(ws, dt, true);
        g_unloadRestoreDone.store(true);
        return;
    }

    // Fast camera publish right on game thread for zero-jitter ESP!
    if (ws.localPC && g_bw > 0 && g_bh > 0) {
        RefreshCameraFromPC(ws.localPC, g_bw, g_bh);
    }

    // Apply continuous gameplay state safely on Game Thread
    if (C.infMag || C.infReserve) RefillAmmoMT(ws.localChar, C.infMag, C.infReserve);
    ApplyWeaponTuningMT(ws.localChar, false);
    ApplyPlayerAndMoveMT(ws, dt, false);

    // Throttle enemy tuning & auto-clear on game thread
    static ULONGLONG s_lastEnemyTune = 0;
    static ULONGLONG s_lastAutoClear = 0;
    ULONGLONG now = GetTickCount64();
    if (now - s_lastEnemyTune >= 120) {
        s_lastEnemyTune = now;
        ApplyEnemyTuningMT(false);
    }
    if (C.autoClear && now - s_lastAutoClear >= 3000) {
        s_lastAutoClear = now;
        ClearAllEnemiesMT();
    }

    ProcessMtJobs(ws);
}

inline bool InstallGameTickHook() {
    if (!ue5::g_base) return false;
    static const uint8_t kPro[5] = { 0x48, 0x8B, 0xC4, 0x55, 0x53 };
    return ue5::InstallInlineHook(g_charTickHook, ue5::g_base + ds::kRvaZCharTick, (void*)&HookZCharTick, 9, kPro, sizeof(kPro));
}

} // namespace ds_mod
