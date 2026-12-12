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
inline std::atomic<uint64_t>  g_mtTickCount{0};
inline std::atomic<bool>      g_unloadRestoreDone{false};
inline std::atomic<bool>      g_wantUnloadRestore{false};
inline std::atomic<uintptr_t> g_localPCAtom{0};
inline std::atomic<uintptr_t> g_localPSAtom{0};
inline std::atomic<uintptr_t> g_localMoveAtom{0};
inline std::atomic<uintptr_t> g_localWepAtom{0};

// ---- Active Weapon Exact Ballistics Cache (populated on Game Thread from MothAmmoDef / ZProjectileSpec!) ----
struct WeaponBallistics {
    uint8_t fireModel   = 0;       // 0=Ballistic, 1=Projectile, 2=Melee, 3=Thrown, 4=Beam
    float   speedCmS    = 25000.f; // Effective flight speed in cm/s (MuzzleVel * FlightScale * 100 or Proj.SpeedCmS)
    float   ret100      = 0.85f;   // VelocityRetainedAt100m (air drag)
    float   syncWinS    = 0.050f;  // MothBallistics SyncWindowSeconds (synchronous steps on fire frame)
    float   gravityCmS2 = 980.f;   // Gravity in cm/s^2
    bool    valid       = false;
};

inline std::mutex g_balMtx;
inline WeaponBallistics g_activeBallistics{};
inline std::unordered_map<uintptr_t, WeaponBallistics> g_wepBalCache;

inline WeaponBallistics GetWeaponBallisticsMT(uintptr_t wcomp) {
    WeaponBallistics out{};
    if (!ue5::g_base || !wcomp || !ue5::CanRead(wcomp, ds::kWepCompCurrentSlot + 4)) return out;
    uint8_t curSlot = ue5::SafeRead<uint8_t>(wcomp + ds::kWepCompCurrentSlot);
    uintptr_t loadPtr = ue5::SafeRead<uintptr_t>(wcomp + ds::kWepCompLoadout);
    int32_t   loadCnt = ue5::SafeRead<int32_t>(wcomp + ds::kWepCompLoadout + 8);
    if (!loadPtr || loadCnt <= 0 || curSlot >= loadCnt) return out;
    uintptr_t def = ue5::SafeRead<uintptr_t>(loadPtr + (uintptr_t)curSlot * 8);
    if (!ue5::CanRead(def, ds::kWepDefProjGravity + 8)) return out;

    {
        std::lock_guard<std::mutex> lk(g_balMtx);
        auto it = g_wepBalCache.find(def);
        if (it != g_wepBalCache.end()) {
            g_activeBallistics = it->second;
            return it->second;
        }
    }

    uint8_t fm = ue5::SafeRead<uint8_t>(def + ds::kWepDefFireModel);
    out.fireModel = fm;
    if (fm == 0) {
        using GetAmmoFn = void*(__fastcall*)(void*, int32_t);
        uintptr_t ammo = (uintptr_t)((GetAmmoFn)(ue5::g_base + ds::kRvaGetWeaponAmmoDef))((void*)def, 0);
        if (ue5::CanRead(ammo, ds::kAmmoDefSyncWindow + 4)) {
            float mv   = ue5::SafeRead<float>(ammo + ds::kAmmoDefMuzzleVel);
            float ret  = ue5::SafeRead<float>(ammo + ds::kAmmoDefRetained100m);
            float flt  = ue5::SafeRead<float>(ammo + ds::kAmmoDefFlightScale);
            float sync = ue5::SafeRead<float>(ammo + ds::kAmmoDefSyncWindow);
            if (flt <= 0.05f || flt > 5.f) flt = 1.f;
            float eff = mv * flt * 100.f;
            if (eff >= 2000.f && eff <= 300000.f) out.speedCmS = eff;
            if (ret >= 0.3f && ret <= 1.f) out.ret100 = ret;
            out.syncWinS = (sync >= 0.f && sync <= 0.25f) ? sync : 0.050f;
            out.gravityCmS2 = 980.f;
        }
        out.valid = true;
    } else if (fm == 1) {
        float pspd  = ue5::SafeRead<float>(def + ds::kWepDefProjSpeed);
        float pgrav = ue5::SafeRead<float>(def + ds::kWepDefProjGravity);
        out.speedCmS    = (pspd >= 300.f && pspd <= 200000.f) ? pspd : 3200.f;
        out.ret100      = 1.f;
        out.syncWinS    = 0.f;
        out.gravityCmS2 = (pgrav >= 0.f && pgrav <= 5.f) ? (pgrav * 980.f) : 980.f;
        out.valid = true;
    } else {
        out.speedCmS    = 0.f;
        out.ret100      = 1.f;
        out.syncWinS    = 0.f;
        out.gravityCmS2 = 0.f;
        out.valid = true;
    }

    {
        std::lock_guard<std::mutex> lk(g_balMtx);
        if (g_wepBalCache.size() > 128) g_wepBalCache.clear();
        g_wepBalCache[def] = out;
        g_activeBallistics = out;
    }
    return out;
}

inline WeaponBallistics ReadActiveBallistics() {
    std::lock_guard<std::mutex> lk(g_balMtx);
    return g_activeBallistics;
}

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
    JOB_SUMMON_AIRCRATE,
    JOB_SUMMON_SUPPLY_DROP,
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

// ---- Official Field Upgrade Application (ZPlayerMetaComponent::ServerPickDraft_Core 0x57A8880) ----
// Calls the FULL ServerPickDraft_Core path so multicast delegate 0x1489360E0 fires and applies real stats!
inline bool ApplyFieldUpgradeMT(uintptr_t meta, uint8_t upgradeId) {
    if (!meta || !ue5::IsLiveUObject(meta) || upgradeId >= 33 || !ue5::g_base) return false;
    using PickDraftFn = uint8_t(__fastcall*)(void*, int32_t, int32_t);
    auto pickDraft = (PickDraftFn)(ue5::g_base + ds::kRvaZMetaPickDraft);

    // Save existing draft TArray<uint8> Offers, Picked, and PendingRounds.Num so we never lose queued drafts or leak memory
    uintptr_t origPtr     = ue5::SafeRead<uintptr_t>(meta + ds::kMetaDraftOffers + 0x00);
    int32_t   origNum     = ue5::SafeRead<int32_t>(meta + ds::kMetaDraftOffers + 0x08);
    int32_t   origMax     = ue5::SafeRead<int32_t>(meta + ds::kMetaDraftOffers + 0x0C);
    int32_t   origPicked  = ue5::SafeRead<int32_t>(meta + ds::kMetaDraftPicked);
    int32_t   origPendNum = ue5::SafeRead<int32_t>(meta + ds::kMetaDraftPendingNum);

    uint8_t staged[4] = { upgradeId, 0, 0, 0 };
    ue5::SafeWrite<uintptr_t>(meta + ds::kMetaDraftOffers + 0x00, (uintptr_t)staged);
    ue5::SafeWrite<int32_t>(meta + ds::kMetaDraftOffers + 0x08, 1);
    ue5::SafeWrite<int32_t>(meta + ds::kMetaDraftOffers + 0x0C, 4);
    ue5::SafeWrite<int32_t>(meta + ds::kMetaDraftPicked, -1);
    ue5::SafeWrite<int32_t>(meta + ds::kMetaDraftPendingNum, 0);

    // rev = -1 bypasses Revision check (verified at 0x1457A88AD: test r8d,r8d; js ...)
    bool ok = pickDraft((void*)meta, 0, -1) != 0;

    // Restore original draft state cleanly
    ue5::SafeWrite<uintptr_t>(meta + ds::kMetaDraftOffers + 0x00, origPtr);
    ue5::SafeWrite<int32_t>(meta + ds::kMetaDraftOffers + 0x08, origNum);
    ue5::SafeWrite<int32_t>(meta + ds::kMetaDraftOffers + 0x0C, origMax);
    ue5::SafeWrite<int32_t>(meta + ds::kMetaDraftPicked, origPicked);
    ue5::SafeWrite<int32_t>(meta + ds::kMetaDraftPendingNum, origPendNum);

    if (ok) {
        // Immediately mirror stack count into Mod UI snapshot so there is 0ms lag!
        int32_t liveStk = ue5::SafeRead<int32_t>(meta + ds::kMetaUpgradeStacks + (uintptr_t)upgradeId * 4);
        std::lock_guard<std::mutex> lk(g_snapMtx);
        g_worldSnap.upgradeStacks[upgradeId] = liveStk;
    }
    return ok;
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

// ---- Enemy Attribute Tuning & Clear (Direct PersistentLevel->Actors scan — works every 3s forever!) ----
inline int ClearAllEnemiesMT() {
    if (!ue5::g_base || !GCls.clsZEnemy) return 0;
    uintptr_t world = ue5::GetGWorld();
    uintptr_t plevel = world ? ue5::SafeRead<uintptr_t>(world + ds::kWorldPersistentLevel) : 0;
    if (!ue5::CanRead(plevel, ds::kLevelActors + 16)) return 0;
    uintptr_t actorsPtr = ue5::SafeRead<uintptr_t>(plevel + ds::kLevelActors);
    int32_t   actorsCnt = ue5::SafeRead<int32_t>(plevel + ds::kLevelActors + 8);
    if (!actorsPtr || actorsCnt <= 0 || actorsCnt > 65536) return 0;

    using ForcedDeathFn = void(__fastcall*)(void*, void*);
    auto forceDie = (ForcedDeathFn)(ue5::g_base + ds::kRvaZEnemyForcedDeath);
    int killed = 0;
    for (int i = 0; i < actorsCnt; ++i) {
        uintptr_t e = ue5::SafeRead<uintptr_t>(actorsPtr + (uintptr_t)i * 8);
        if (!e || !ue5::IsLiveUObject(e)) continue;
        if (!ue5::IsA(e, GCls.clsZEnemy)) continue;
        uint8_t life = ue5::SafeRead<uint8_t>(e + ds::kEnemyLifeState);
        if (life != 0 && life != 2) continue;
        // ForcedDeath (0x515C920) requires LifeState == 0; transition Entering (2) -> Alive (0) first!
        if (life == 2) ue5::SafeWrite<uint8_t>(e + ds::kEnemyLifeState, 0);
        ue5::SafeWrite<int32_t>(e + ds::kEnemyCurHP, 0);
        ue5::SafeWrite<int32_t>(e + ds::kEnemyCurHPMirror, 0);
        forceDie((void*)e, nullptr);
        ++killed;
    }
    return killed;
}

inline void ApplyEnemyTuningMT(bool forceRestore = false) {
    // Note: Enemy HP Multiplier & One-Hit Kill are enforced directly in HookBodyApplyHit (0x4144B70)
    // so Body HP, per-part HP, AND voxel head/torso destruction all scale 1-to-1!
    bool needSpeed = !forceRestore && (C.freezeEnemies || fabsf(C.enemySpeedMul - 1.f) > 0.005f);
    if (!forceRestore && !needSpeed && g_enemyBase.empty()) return;

    std::vector<uintptr_t> list;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        for (const auto& e : g_enemySnap) list.push_back(e.actor);
    }
    for (uintptr_t e : list) {
        if (!ue5::IsLiveUObject(e) || !ue5::IsA(e, GCls.clsZEnemy)) continue;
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
            if (b.speed > 0.f) ue5::SafeWrite<float>(e + ds::kEnemyMoveSpeed, b.speed);
        } else if (b.speed > 0.f) {
            float spd = C.freezeEnemies ? 0.f : (b.speed * C.enemySpeedMul);
            ue5::SafeWrite<float>(e + ds::kEnemyMoveSpeed, spd);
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

    // God Mode HP maintenance on authoritative ZPlayerState::Health01 (+0x398)
    // (Custom Max HP is enforced cleanly via ZPlayerState::ApplyDamage hook!)
    if (!forceRestore && C.godMode && ws.localPS && ue5::IsLiveUObject(ws.localPS)) {
        ue5::SafeWrite<uint8_t>(ws.localPS + ds::kPSDowned, 0);
        ue5::SafeWrite<float>(ws.localPS + ds::kPSHealth01, 1.f);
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

    // Fly Mode (native SetMovementMode + camera-relative 3D Velocity; speed scaling handled by GetMaxSpeed hook!)
    (void)dt;
    if (ue5::CanRead(mv, ds::kMoveMaxFlySpeed + 8)) {
        if (forceRestore) {
            if (g_prevFly) {
                ue5::SafeWrite<float>(mv + ds::kMoveGravityScale, g_hasPlayerBase ? g_baseGravity : 1.f);
                ue5::SetMovementModeNative(mv, 1, 0); // MOVE_Walking
                g_prevFly = false;
            }
        } else {
            if (C.flyMode) {
                if (!g_prevFly || ue5::SafeRead<uint8_t>(mv + ds::kMoveMode) != 5) {
                    ue5::SafeWrite<float>(mv + ds::kMoveGravityScale, 0.f);
                    ue5::SetMovementModeNative(mv, 5, 0); // MOVE_Flying
                }
                ue5::SafeWrite<float>(mv + ds::kMoveMaxFlySpeed, C.flySpeed * 120.f);
                // Direct 3D velocity flight (WASD horizontal + Space/PgUp up + Ctrl/PgDn down)
                if (!g_menuOpen) {
                    ue5::CamView cam{};
                    g_cam.Read(cam);
                    ue5::Vec3 wish{ 0.0, 0.0, 0.0 };
                    if (cam.valid) {
                        if (GetAsyncKeyState('W') & 0x8000) wish = wish + cam.forward;
                        if (GetAsyncKeyState('S') & 0x8000) wish = wish - cam.forward;
                        if (GetAsyncKeyState('D') & 0x8000) wish = wish + cam.right;
                        if (GetAsyncKeyState('A') & 0x8000) wish = wish - cam.right;
                    }
                    if ((GetAsyncKeyState(VK_SPACE) & 0x8000) || (GetAsyncKeyState(VK_PRIOR) & 0x8000)) wish.z += 1.0;
                    if ((GetAsyncKeyState(VK_LCONTROL) & 0x8000) || (GetAsyncKeyState(VK_NEXT) & 0x8000)) wish.z -= 1.0;
                    double spd = (double)C.flySpeed * 100.0;
                    if (GetAsyncKeyState(VK_LSHIFT) & 0x8000) spd *= 1.8;
                    ue5::Vec3 vel = (wish.Length() > 0.05) ? (wish.Normalized() * spd) : ue5::Vec3{ 0.0, 0.0, 0.0 };
                    ue5::SafeWrite<ue5::Vec3>(mv + ds::kMoveVelocity, vel);
                }
                g_prevFly = true;
            } else if (g_prevFly) {
                ue5::SafeWrite<float>(mv + ds::kMoveGravityScale, g_hasPlayerBase ? g_baseGravity : 1.f);
                ue5::SetMovementModeNative(mv, 1, 0); // MOVE_Walking
                g_prevFly = false;
            }
        }
    }

    // Noclip: direct native AActor::SetActorEnableCollision (0x3477370 — ZERO ProcessEvent!)
    {
        bool wantNoClip = !forceRestore && C.noclipMode;
        if (wantNoClip != g_prevNoclip) {
            ue5::SetActorCollisionNative(ch, !wantNoClip);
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

// ---- Skill No Cooldown (ZClassAbilityComponent) & Infinite Grenades (ZArsenalKit) ----
inline void ApplySkillAndGrenadeMT(const WorldSnap& ws, bool forceRestore = false) {
    if (!ue5::g_base) return;

    // 1) GAS global IgnoreCooldowns CVar toggle + live ZClassAbilityComponent slot/ultimate refresh
    static bool s_prevNoCd = false;
    bool wantNoCd = !forceRestore && C.skillNoCooldown;
    if (wantNoCd != s_prevNoCd) {
        uint8_t* pCvar = (uint8_t*)(ue5::g_base + ds::kRvaAbilityIgnoreCD);
        if (!IsBadWritePtr(pCvar, 1)) *pCvar = wantNoCd ? 1 : 0;
        s_prevNoCd = wantNoCd;
    }
    if (wantNoCd && ws.localAbility && ue5::IsLiveUObject(ws.localAbility)) {
        // Check if any skill slot has a non-zero FullAt cooldown timestamp
        bool anyCd = false;
        uintptr_t slPtr = ue5::SafeRead<uintptr_t>(ws.localAbility + ds::kAbilitySlots);
        int32_t   slCnt = ue5::SafeRead<int32_t>(ws.localAbility + ds::kAbilitySlots + 8);
        if (slPtr && slCnt > 0 && slCnt <= 16) {
            for (int i = 0; i < slCnt; ++i) {
                if (ue5::SafeRead<double>(slPtr + (uintptr_t)i * 0x20) > 0.0) { anyCd = true; break; }
            }
        }
        if (anyCd) {
            using AbilityCheatFn = void(__fastcall*)(void*, uint8_t, int32_t);
            ScopedDevFlag guard;
            ((AbilityCheatFn)(ue5::g_base + ds::kRvaAbilityCheatCore))((void*)ws.localAbility, 2, 0);
        }
        // Keep UltimateCharge at 1.0 (100%)
        uintptr_t attrs = ue5::SafeRead<uintptr_t>(ws.localAbility + ds::kAbilityAttributes);
        if (ue5::CanRead(attrs, ds::kAttrUltChargeCur + 4)) {
            float ult = ue5::SafeRead<float>(attrs + ds::kAttrUltChargeCur);
            if (ult < 0.999f) {
                using SetUltFn = void(__fastcall*)(void*, float);
                ((SetUltFn)(ue5::g_base + ds::kRvaAbilitySetUltCharge))((void*)ws.localAbility, 1.f);
            }
        }
    }

    // 2) Infinite Grenades on ZArsenalKit (native AddGrenades updates HUD + server replication cleanly!)
    if (!forceRestore && C.infGrenades) {
        uintptr_t kit = ws.localArsenal;
        if (!ue5::IsLiveUObject(kit) && ws.localPS && ue5::IsLiveUObject(ws.localPS)) {
            using GetKitFn = void*(__fastcall*)(void*);
            kit = (uintptr_t)((GetKitFn)(ue5::g_base + ds::kRvaArsenalGetOrCreate))((void*)ws.localPS);
        }
        if (ue5::IsLiveUObject(kit) && ue5::CanRead(kit, ds::kArsenalMaxGrenades + 4)) {
            int32_t cur = ue5::SafeRead<int32_t>(kit + ds::kArsenalGrenades);
            int32_t mx  = ue5::SafeRead<int32_t>(kit + ds::kArsenalMaxGrenades);
            if (mx <= 0) mx = 4;
            if (cur < mx) {
                using AddGrenFn = int32_t(__fastcall*)(void*, int32_t);
                ((AddGrenFn)(ue5::g_base + ds::kRvaArsenalAddGrenades))((void*)kit, mx - cur);
            }
        }
    }
}

// ---- Native Airdrop Crate (ZAirCrate) & Supply Drop (ZSupplyDrop) Spawners ----
struct alignas(16) NativeFTransform {
    double qx, qy, qz, qw;
    double tx, ty, tz, tpad;
    double sx, sy, sz, spad;
};

inline double GetServerWorldTimeMT(uintptr_t world, uintptr_t gs) {
    if (gs && ue5::IsLiveUObject(gs)) {
        uintptr_t vt = ue5::SafeRead<uintptr_t>(gs);
        uintptr_t fn = vt ? ue5::SafeRead<uintptr_t>(vt + ds::kVOffGSGetWorldTime) : 0;
        if (fn > 0x10000) {
            using GetTimeFn = double(__fastcall*)(void*);
            double t = ((GetTimeFn)fn)((void*)gs);
            if (std::isfinite(t) && t >= 0.0) return t;
        }
    }
    return world ? ue5::SafeRead<double>(world + ds::kWorldTimeSeconds) : 0.0;
}

inline bool ComputeFrontSpawnPos(const WorldSnap& ws, double forwardDistCm, double zOffsetCm, ue5::Vec3& outPos) {
    if (!ws.localChar || !ue5::IsLiveUObject(ws.localChar)) return false;
    uintptr_t root = ue5::SafeRead<uintptr_t>(ws.localChar + ds::kActorRootComp);
    if (!ue5::CanRead(root, ds::kSceneCompToWorld + 0x38)) return false;
    ue5::Vec3 pPos = ue5::SafeRead<ue5::Vec3>(root + ds::kSceneCompToWorld + 0x20);
    ue5::CamView cam{};
    ue5::Vec3 fwd{ 1.0, 0.0, 0.0 };
    if (g_cam.Read(cam) && cam.valid) {
        fwd = { cam.forward.x, cam.forward.y, 0.0 };
        double len = sqrt(fwd.x * fwd.x + fwd.y * fwd.y);
        if (len > 0.01) { fwd.x /= len; fwd.y /= len; }
        else fwd = { 1.0, 0.0, 0.0 };
    }
    outPos = { pPos.x + fwd.x * forwardDistCm, pPos.y + fwd.y * forwardDistCm, pPos.z + zOffsetCm };
    return true;
}

inline bool SummonAirCrateMT(const WorldSnap& ws, bool instantDrop) {
    if (!ue5::g_base || !ws.world || !ue5::IsLiveUObject(ws.world)) return false;
    ue5::Vec3 site{};
    if (!ComputeFrontSpawnPos(ws, 260.0, -88.0, site)) return false;

    using StaticClsFn = void*(__fastcall*)();
    void* crateCls = ((StaticClsFn)(ue5::g_base + ds::kRvaAirCrateStaticClass))();
    if (!crateCls) return false;

    alignas(16) uint8_t params[0x90]{};
    using ParamsCtorFn = void(__fastcall*)(void*);
    ((ParamsCtorFn)(ue5::g_base + ds::kRvaSpawnParamsCtor))(params);
    params[0x30] = 1;    // AlwaysSpawn
    params[0x31] = 1;    // bDeferConstruction
    params[0x32] |= 4;   // bNoFail

    ue5::Vec3 fallFrom = instantDrop ? site : ue5::Vec3{ site.x, site.y, site.z + 1200.0 };
    NativeFTransform xf{};
    xf.qw = 1.0;
    xf.tx = fallFrom.x; xf.ty = fallFrom.y; xf.tz = fallFrom.z;
    xf.sx = 1.0; xf.sy = 1.0; xf.sz = 1.0;

    using SpawnActorFn = void*(__fastcall*)(void*, void*, const void*, const void*);
    void* crate = ((SpawnActorFn)(ue5::g_base + ds::kRvaWorldSpawnActor))((void*)ws.world, crateCls, &xf, params);
    if (!crate) return false;

    uintptr_t cAddr = (uintptr_t)crate;
    ue5::SafeWrite<int32_t>(cAddr + ds::kAirCrateSiteIdx, -1);
    ue5::SafeWrite<int32_t>(cAddr + ds::kAirCrateSiteSub, 0);
    ue5::SafeWrite<uint8_t>(cAddr + ds::kAirCratePresent, 1);

    int32_t seed = (int32_t)(GetTickCount() ^ 0x5A3C19U);
    using InitLootFn = void(__fastcall*)(void*, uint8_t, int32_t);
    ((InitLootFn)(ue5::g_base + ds::kRvaAirCrateInitLoot))(crate, 2, seed);

    // Pull default RunEvent AirCrate parameters from game config if present, with safe fallbacks
    uint64_t evId = 0;
    uint64_t landSnd = 0;
    int32_t tier = 3;
    double fallS = instantDrop ? 0.0 : 2.0;
    double lifeS = 300.0;
    using GetCfgFn = void*(__fastcall*)();
    uintptr_t cfg = (uintptr_t)((GetCfgFn)(ue5::g_base + ds::kRvaRunEventsGetConfig))();
    if (ue5::CanRead(cfg, 0x1C8)) {
        uintptr_t rArr = ue5::SafeRead<uintptr_t>(cfg + 0x1B8);
        int32_t   rCnt = ue5::SafeRead<int32_t>(cfg + 0x1C0);
        if (rArr && rCnt > 0 && rCnt <= 64) {
            evId    = ue5::SafeRead<uint64_t>(rArr + 0x00);
            int32_t t = ue5::SafeRead<int32_t>(rArr + 0x58);
            if (t >= 1) tier = t;
            landSnd = ue5::SafeRead<uint64_t>(rArr + 0x64);
        }
        double cfgLife = ue5::SafeRead<double>(cfg + 0x1B0);
        if (std::isfinite(cfgLife) && cfgLife >= 10.0) lifeS = cfgLife;
    }
    if (!evId) {
        ue5::FName fn = ue5::FindFNameByText("supply");
        evId = ((uint64_t)(uint32_t)fn.number << 32) | (uint32_t)fn.compIdx;
    }
    if (!landSnd) {
        ue5::FName fn = ue5::FindFNameByText("event.supply.land");
        landSnd = ((uint64_t)(uint32_t)fn.number << 32) | (uint32_t)fn.compIdx;
    }

    double nowS = GetServerWorldTimeMT(ws.world, ws.gameState);
    int32_t rnd = ws.round > 0 ? ws.round : 1;
    using ConfigFallFn = void(__fastcall*)(void*, uint64_t, int32_t, int32_t, const ue5::Vec3*, const ue5::Vec3*, double, double, uint64_t, double);
    ((ConfigFallFn)(ue5::g_base + ds::kRvaAirCrateConfigureFall))(crate, evId, rnd, tier, &fallFrom, &site, nowS, fallS, landSnd, lifeS);

    using FinishSpawnFn = void(__fastcall*)(void*, const void*, uint8_t, void*, uint8_t);
    ((FinishSpawnFn)(ue5::g_base + ds::kRvaActorFinishSpawning))(crate, &xf, 0, nullptr, 0);
    return true;
}

inline bool SummonSupplyDropMT(const WorldSnap& ws, uint8_t kind) {
    if (!ue5::g_base || !ws.world || !ue5::IsLiveUObject(ws.world)) return false;
    ue5::Vec3 pos{};
    if (!ComputeFrontSpawnPos(ws, 200.0, -55.0, pos)) return false;

    using StaticClsFn = void*(__fastcall*)();
    void* dropCls = ((StaticClsFn)(ue5::g_base + ds::kRvaSupplyDropStaticClass))();
    if (!dropCls) return false;

    alignas(16) uint8_t params[0x90]{};
    using ParamsCtorFn = void(__fastcall*)(void*);
    ((ParamsCtorFn)(ue5::g_base + ds::kRvaSpawnParamsCtor))(params);
    params[0x30] = 1; // AlwaysSpawn

    NativeFTransform xf{};
    xf.qw = 1.0;
    xf.tx = pos.x; xf.ty = pos.y; xf.tz = pos.z;
    xf.sx = 1.0; xf.sy = 1.0; xf.sz = 1.0;

    using SpawnActorFn = void*(__fastcall*)(void*, void*, const void*, const void*);
    void* drop = ((SpawnActorFn)(ue5::g_base + ds::kRvaWorldSpawnActor))((void*)ws.world, dropCls, &xf, params);
    if (!drop) return false;

    if (kind > 6) kind = 0;
    ue5::SafeWrite<uint8_t>((uintptr_t)drop + ds::kSupplyDropKindNet, kind);
    using DropApplyKindFn = void(__fastcall*)(void*);
    ((DropApplyKindFn)(ue5::g_base + ds::kRvaSupplyDropInit))(drop);
    return true;
}

inline std::atomic<bool> g_mtJobsBusy{false};

// ---- Execute queued Main-Thread Jobs ----
inline void ProcessMtJobs(const WorldSnap& ws) {
    if (g_mtJobsBusy.exchange(true, std::memory_order_acq_rel)) return;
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
            case JOB_SUMMON_AIRCRATE:
                if (SummonAirCrateMT(ws, job.argI != 0)) {
                    ShowToast(job.argI != 0
                        ? T(L"空投补给箱已直接落地前方", L"空投補給箱已直接落地前方", L"Air Crate dropped ahead")
                        : T(L"已召唤空投补给箱（伞降中）", L"已召喚空投補給箱（傘降中）", L"Air Crate inbound (parachuting)"));
                } else {
                    ShowToast(T(L"空投召唤失败（需在对局中且为房主）", L"空投召喚失敗（需在對局中且為房主）", L"Air Crate summon failed (Host/In-match)"));
                }
                break;
            case JOB_SUMMON_SUPPLY_DROP:
                if (SummonSupplyDropMT(ws, (uint8_t)job.argI)) {
                    ShowToast(T(L"已在前方召唤战地补给", L"已在前方召喚戰地補給", L"Supply Drop spawned ahead"));
                } else {
                    ShowToast(T(L"补给召唤失败（需在对局中且为房主）", L"補給召喚失敗（需在對局中且為房主）", L"Supply Drop failed (Host/In-match)"));
                }
                break;
            case JOB_RESTORE_ALL:
                ApplyWeaponTuningMT(ws.localChar, true);
                ApplyEnemyTuningMT(true);
                ApplyPlayerAndMoveMT(ws, 0.f, true);
                ApplySkillAndGrenadeMT(ws, true);
                g_unloadRestoreDone.store(true);
                break;
            default: break;
        }
    }
    g_mtJobsBusy.store(false, std::memory_order_release);
}

// ---- Periodic Game-Thread Projection Calibration & Boss Bounds Refresh ----
inline void CalibrateProjectionMT(uintptr_t pc, int sw, int sh) {
    if (!pc || sw <= 0 || sh <= 0 || !ue5::IsLiveUObject(pc)) return;
    uintptr_t pcm = ue5::SafeRead<uintptr_t>(pc + ds::kPCCameraManager);
    if (!ue5::CanRead(pcm, ds::kCamCachePOV + 0x40)) return;
    ue5::Vec3 loc = ue5::SafeRead<ue5::Vec3>(pcm + ds::kCamCachePOV + 0x00);
    ue5::Rotator rot = ue5::SafeRead<ue5::Rotator>(pcm + ds::kCamCachePOV + 0x18);
    float fov = ue5::SafeRead<float>(pcm + ds::kCamCachePOV + 0x30);
    if (fov < 10.f || fov > 170.f) return;

    ue5::CamView cv = ue5::BuildCamView(loc, rot, fov, sw, sh);
    ue5::Vec3 pCenter = loc + cv.forward * 1000.0;
    ue5::Vec3 pRight  = pCenter + cv.right * 200.0;
    ue5::Vec3 pUp     = pCenter + cv.up    * 200.0;
    ue5::Vec2 sC{}, sR{}, sU{};
    if (ue5::ProjectWorldToScreenNative(pc, pCenter, sC) &&
        ue5::ProjectWorldToScreenNative(pc, pRight,  sR) &&
        ue5::ProjectWorldToScreenNative(pc, pUp,     sU)) {
        double expected = ((double)sw * 0.5) * (200.0 / 1000.0) / cv.tanHalfFov;
        if (expected > 5.0) {
            double rx = (sR.x - sC.x) / expected;
            double ry = (sC.y - sU.y) / expected;
            if (std::isfinite(rx) && rx > 0.45 && rx < 2.2) ue5::g_projCorrX.store(rx, std::memory_order_relaxed);
            if (std::isfinite(ry) && ry > 0.45 && ry < 2.2) ue5::g_projCorrY.store(ry, std::memory_order_relaxed);
        }
    }
}

inline void RefreshBossBoundsMT() {
    std::vector<uintptr_t> bosses;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        for (const auto& e : g_enemySnap) {
            if (e.isBoss) bosses.push_back(e.actor);
        }
    }
    if (bosses.empty()) return;
    std::unordered_map<uintptr_t, CachedBounds> fresh;
    for (uintptr_t b : bosses) {
        if (!ue5::IsLiveUObject(b)) continue;
        ue5::Vec3 orig{}, ext{};
        // bOnlyColliding=true, bIncludeChild=false so detached child actors (e.g. ZAmalgamLimb) never stretch bounds!
        if (ue5::GetActorBoundsNative(b, true, orig, ext, false) &&
            ext.x >= 5.0 && ext.x <= 350.0 &&
            ext.y >= 5.0 && ext.y <= 350.0 &&
            ext.z >= 5.0 && ext.z <= 350.0) {
            fresh[b] = { orig, ext, true };
        }
    }
    std::lock_guard<std::mutex> lk(g_boundsMtx);
    g_bossBoundsCache = std::move(fresh);
}

// ---- Local PlayerState matching helper (never misses even before GameState sync!) ----
inline bool IsLocalPlayerStatePtr(void* ps) {
    uintptr_t p = (uintptr_t)ps;
    if (!p) return false;
    uintptr_t lps = g_localPSAtom.load(std::memory_order_relaxed);
    if (lps && p == lps) return true;
    uintptr_t lpc = g_localPCAtom.load(std::memory_order_relaxed);
    if (lpc && ue5::CanRead(p, ds::kActorOwner + 8) && ue5::SafeRead<uintptr_t>(p + ds::kActorOwner) == lpc) {
        g_localPSAtom.store(p, std::memory_order_relaxed);
        return true;
    }
    return false;
}

inline thread_local bool t_inPSApplyDmg = false;

// ---- ZPlayerState::ApplyDamage Hook (0x53D8330, stealLen=9) — Bulletproof God Mode ----
inline ue5::InlineHook g_psApplyDamageHook;
using PSApplyDamageFn = void(__fastcall*)(void* self, float dmg01, void* a3, void* a4, void* a5, uint64_t a6);

inline void __fastcall HookPSApplyDamage(void* self, float dmg01, void* a3, void* a4, void* a5, uint64_t a6) {
    if (IsLocalPlayerStatePtr(self) && dmg01 > 0.f && C.godMode) return;
    bool prev = t_inPSApplyDmg;
    t_inPSApplyDmg = true;
    ((PSApplyDamageFn)g_psApplyDamageHook.tramp)(self, dmg01, a3, a4, a5, a6);
    t_inPSApplyDmg = prev;
}

inline bool InstallPSApplyDamageHook() {
    if (!ue5::g_base) return false;
    static const uint8_t kPro[9] = { 0xF3, 0x0F, 0x11, 0x4C, 0x24, 0x10, 0x53, 0x41, 0x54 };
    return ue5::InstallInlineHook(g_psApplyDamageHook, ue5::g_base + ds::kRvaZPSApplyDamage, (void*)&HookPSApplyDamage, 9, kPro, sizeof(kPro));
}

// ---- ZPlayerState::SetHealth01 Hook (0x53DB870, stealLen=10) — Blocks ALL 15 direct Boss/Hazard HP drops in God Mode! ----
inline ue5::InlineHook g_psSetHealth01Hook;
using PSSetHealth01Fn = void(__fastcall*)(void* self, float newHp01);

inline void __fastcall HookPSSetHealth01(void* self, float newHp01) {
    if (!t_inPSApplyDmg && C.godMode && IsLocalPlayerStatePtr(self)) {
        float curHp01 = ue5::SafeRead<float>((uintptr_t)self + ds::kPSHealth01);
        if (newHp01 < curHp01) newHp01 = std::max(curHp01, 1.f);
    }
    ((PSSetHealth01Fn)g_psSetHealth01Hook.tramp)(self, newHp01);
}

inline bool InstallPSSetHealth01Hook() {
    if (!ue5::g_base) return false;
    static const uint8_t kPro[10] = { 0x80, 0xB9, 0x70, 0x01, 0x00, 0x00, 0x03, 0x0F, 0x57, 0xC0 };
    return ue5::InstallInlineHook(g_psSetHealth01Hook, ue5::g_base + ds::kRvaZPSSetHealth01, (void*)&HookPSSetHealth01, 10, kPro, sizeof(kPro));
}

// ---- ZCharacterMovementComponent::GetMaxSpeed Hook (0x534C660, stealLen=6) — True Walk/Sprint/Crouch/Fly Speed ----
inline ue5::InlineHook g_moveMaxSpeedHook;
using MoveGetMaxSpeedFn = float(__fastcall*)(void* mv);

inline float __fastcall HookMoveGetMaxSpeed(void* mv) {
    float spd = ((MoveGetMaxSpeedFn)g_moveMaxSpeedHook.tramp)(mv);
    if ((uintptr_t)mv == g_localMoveAtom.load(std::memory_order_relaxed)) {
        if (C.flyMode) return C.flySpeed * 120.f;
        if (C.playerSpeedMul > 0.05f && fabsf(C.playerSpeedMul - 1.f) > 0.005f) {
            spd *= C.playerSpeedMul;
        }
    }
    return spd;
}

inline bool InstallMoveMaxSpeedHook() {
    if (!ue5::g_base) return false;
    static const uint8_t kPro[6] = { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x57 };
    return ue5::InstallInlineHook(g_moveMaxSpeedHook, ue5::g_base + ds::kRvaZMoveGetMaxSpeed, (void*)&HookMoveGetMaxSpeed, 6, kPro, sizeof(kPro));
}

// ---- ZEnemyBodyVoxel::ApplyHit Hook (0x4144B70, stealLen=9) — True Enemy HP Multiplier & One-Hit Kill ----
// Scales incoming HitDesc->Power (+0x1A) BEFORE Body HP, per-part HP, AND voxel head/torso carving run!
inline ue5::InlineHook g_bodyApplyHitHook;
using BodyApplyHitFn = void(__fastcall*)(void* bodyState, void* hitDesc, void* partParams, void* outRes, uint8_t bSim);
inline std::mutex g_dmgFracMtx;
inline std::unordered_map<uintptr_t, double> g_dmgFrac;

inline void __fastcall HookBodyApplyHit(void* bodyState, void* hitDesc, void* partParams, void* outRes, uint8_t bSim) {
    auto orig = (BodyApplyHitFn)g_bodyApplyHitHook.tramp;
    if (!bSim && bodyState && hitDesc) {
        uintptr_t hd = (uintptr_t)hitDesc;
        uintptr_t bs = (uintptr_t)bodyState;
        if (C.oneHitKill) {
            uint16_t origPow = ue5::SafeRead<uint16_t>(hd + ds::kHitDescPowerOff);
            if (origPow > 0) {
                int32_t curHp = ue5::SafeRead<int32_t>(bs + ds::kBodyCurHPOff);
                if (curHp > 1) ue5::SafeWrite<int32_t>(bs + ds::kBodyCurHPOff, 1);
                ue5::SafeWrite<uint16_t>(hd + ds::kHitDescPowerOff, 60000);
                orig(bodyState, hitDesc, partParams, outRes, bSim);
                ue5::SafeWrite<uint16_t>(hd + ds::kHitDescPowerOff, origPow);
                return;
            }
        } else if (C.enemyHpMul > 0.01f && fabsf(C.enemyHpMul - 1.f) > 0.005f) {
            uint16_t origPow = ue5::SafeRead<uint16_t>(hd + ds::kHitDescPowerOff);
            if (origPow > 0) {
                double scaled = (double)origPow / (double)C.enemyHpMul;
                uint32_t outPow = 0;
                {
                    std::lock_guard<std::mutex> lk(g_dmgFracMtx);
                    if (g_dmgFrac.size() > 512) g_dmgFrac.clear();
                    double acc = g_dmgFrac[bs] + scaled;
                    double whole = floor(acc);
                    g_dmgFrac[bs] = acc - whole;
                    outPow = (whole >= 65535.0) ? 65535u : (whole > 0.0 ? (uint32_t)whole : 0u);
                }
                ue5::SafeWrite<uint16_t>(hd + ds::kHitDescPowerOff, (uint16_t)outPow);
                orig(bodyState, hitDesc, partParams, outRes, bSim);
                ue5::SafeWrite<uint16_t>(hd + ds::kHitDescPowerOff, origPow);
                return;
            }
        }
    }
    orig(bodyState, hitDesc, partParams, outRes, bSim);
}

inline bool InstallBodyApplyHitHook() {
    if (!ue5::g_base) return false;
    static const uint8_t kPro[9] = { 0x40, 0x55, 0x56, 0x41, 0x54, 0x41, 0x55, 0x41, 0x57 };
    return ue5::InstallInlineHook(g_bodyApplyHitHook, ue5::g_base + ds::kRvaBodyApplyHit, (void*)&HookBodyApplyHit, 9, kPro, sizeof(kPro));
}

// ---- APlayerController::TickActor Hook (0x3CC5330, stealLen=9) — Runs EVEN While ESC Paused! ----
// Ensures Field Upgrades & all queued Game-Thread actions execute & update UI immediately without closing ESC!
inline ue5::InlineHook g_pcTickHook;
using PCTickActorFn = void(__fastcall*)(void* self, float dt, int32_t tickType, void* tickFunc);

inline void __fastcall HookPCTickActor(void* self, float dt, int32_t tickType, void* tickFunc) {
    ((PCTickActorFn)g_pcTickHook.tramp)(self, dt, tickType, tickFunc);
    uintptr_t localPC = g_localPCAtom.load(std::memory_order_relaxed);
    if (!localPC) {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        localPC = g_worldSnap.localPC;
    }
    if (!localPC || (uintptr_t)self != localPC) return;

    bool hasJobs = false;
    {
        std::lock_guard<std::mutex> lk(g_jobMtx);
        hasJobs = !g_jobQueue.empty();
    }
    if (hasJobs || g_wantUnloadRestore.load(std::memory_order_relaxed)) {
        WorldSnap ws;
        {
            std::lock_guard<std::mutex> lk(g_snapMtx);
            ws = g_worldSnap;
        }
        if (g_wantUnloadRestore.load()) {
            ApplyWeaponTuningMT(ws.localChar, true);
            ApplyEnemyTuningMT(true);
            ApplyPlayerAndMoveMT(ws, dt, true);
            ApplySkillAndGrenadeMT(ws, true);
            g_unloadRestoreDone.store(true);
            return;
        }
        ProcessMtJobs(ws);
    }
}

inline bool InstallPCTickHook() {
    if (!ue5::g_base) return false;
    static const uint8_t kPro[9] = { 0x40, 0x57, 0x48, 0x81, 0xEC, 0xF0, 0x00, 0x00, 0x00 };
    return ue5::InstallInlineHook(g_pcTickHook, ue5::g_base + ds::kRvaPCTickActor, (void*)&HookPCTickActor, 9, kPro, sizeof(kPro));
}

// ---- Game-Thread Tick Hook (ZCharacter::Tick, RVA 0x5369480, stealLen=9, zero RIP-rel) ----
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

    // Publish authoritative local pointers for movement, damage, and fire hooks
    uintptr_t directPS = ue5::SafeRead<uintptr_t>(ws.localChar + ds::kPawnPlayerState);
    if (!ue5::IsLiveUObject(directPS)) directPS = ws.localPS;
    uintptr_t localWep = ue5::SafeRead<uintptr_t>(ws.localChar + ds::kCharWeaponComp);
    g_localPCAtom.store(ws.localPC, std::memory_order_relaxed);
    g_localPSAtom.store(directPS, std::memory_order_relaxed);
    g_localMoveAtom.store(ue5::SafeRead<uintptr_t>(ws.localChar + ds::kCharMovement), std::memory_order_relaxed);
    g_localWepAtom.store(localWep, std::memory_order_relaxed);
    if (localWep) GetWeaponBallisticsMT(localWep);

    if (g_wantUnloadRestore.load()) {
        ApplyWeaponTuningMT(ws.localChar, true);
        ApplyEnemyTuningMT(true);
        ApplyPlayerAndMoveMT(ws, dt, true);
        ApplySkillAndGrenadeMT(ws, true);
        g_unloadRestoreDone.store(true);
        return;
    }

    // Apply continuous gameplay state safely on Game Thread
    if (C.infMag || C.infReserve) RefillAmmoMT(ws.localChar, C.infMag, C.infReserve);
    ApplyWeaponTuningMT(ws.localChar, false);
    ApplyPlayerAndMoveMT(ws, dt, false);
    ApplySkillAndGrenadeMT(ws, false);

    // Throttle enemy tuning, boss bounds refresh, projection calibration, and auto-clear
    static ULONGLONG s_lastEnemyTune = 0;
    static ULONGLONG s_lastAutoClear = 0;
    static ULONGLONG s_lastCalib = 0;
    ULONGLONG now = GetTickCount64();
    if (now - s_lastCalib >= 300) {
        s_lastCalib = now;
        if (ws.localPC && g_bw > 0 && g_bh > 0) CalibrateProjectionMT(ws.localPC, g_bw, g_bh);
        RefreshBossBoundsMT();
    }
    if (now - s_lastEnemyTune >= 120) {
        s_lastEnemyTune = now;
        ApplyEnemyTuningMT(false);
    }
    if (!C.autoClear) {
        s_lastAutoClear = 0;
    } else if (now - s_lastAutoClear >= 3000) {
        s_lastAutoClear = now;
        ClearAllEnemiesMT();
    }

    ProcessMtJobs(ws);
}

inline bool InstallGameTickHook() {
    if (!ue5::g_base) return false;
    static const uint8_t kPro[6] = { 0x48, 0x8B, 0xC4, 0x55, 0x53, 0x57 };
    return ue5::InstallInlineHook(g_charTickHook, ue5::g_base + ds::kRvaZCharTick, (void*)&HookZCharTick, 10, kPro, sizeof(kPro));
}

} // namespace ds_mod
