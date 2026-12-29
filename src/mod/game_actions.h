#pragma once
#include <mutex>
#include <deque>
#include <unordered_map>
#include <cmath>
#include "scanner.h"
#include "ui_widgets.h"

namespace ds_mod {

// ---- Baseline snapshots for clean restoration on disable or unload ----
struct FireModeBaseline {
    uint8_t mode = 0;
    int32_t burstCount = 1;
    float   burstCooldown = 0.f;
};

struct WeaponBaseline {
    float   damage = 0.f;
    float   rpm = 0.f;
    float   reloadSec = 0.f;
    float   spreadRad = 0.f;
    float   adsSpread = 0.f;
    float   recoilRad = 0.f;
    float   elemChance = 0.f;
    float   elemPower = 1.f;
    uint8_t element = 0;
    uint8_t bAutomatic = 0;
    int32_t pierceTier = 0;
    int32_t livingPierce = 0;
    int32_t muzzleEnergyJ = 0;
    int32_t pellets = 1;
    float   rangeM = 100.f;
    float   falloffStartM = 50.f;
    float   falloffMinScale = 0.5f;
    float   projSpeed = 3200.f;
    float   projGravity = 1.f;
    int32_t price = 0;
    std::vector<FireModeBaseline> fireModes;
};

struct AmmoDefBaseline {
    float   muzzleVel = 0.f;
    float   ret100 = 0.85f;
    float   syncWin = 0.05f;
    float   penBudget = 0.f;
    int32_t maxHops = 0;
};

struct EnemyBaseline {
    int32_t maxHp = 0;
    float   speed = 0.f;
};

inline std::unordered_map<uintptr_t, WeaponBaseline>  g_wepBase;
inline std::unordered_map<uintptr_t, AmmoDefBaseline> g_ammoBase;
inline std::unordered_map<uintptr_t, int32_t>         g_shopPriceBase;
inline std::unordered_map<uintptr_t, EnemyBaseline>   g_enemyBase;
inline int32_t g_baseMaxCarry = -1;
inline bool    g_prevInstantBall = false;
inline float   g_prevBulletSpdMul = 1.f;
inline float g_baseWalkSpeed = 0.f;
inline float g_baseCrouchSpeed = 0.f;
inline float g_baseGravity = 1.f;
inline float g_baseJumpZ = 420.f;
inline float g_baseMaxHp = 110.f;
inline int   g_savedPoints = -1;
inline bool  g_hasPlayerBase = false;
inline bool  g_prevInfHealth = false;
inline bool  g_prevInfAmmo = false;
inline bool  g_prevFly = false;
inline bool  g_prevNoclip = false;
inline bool  g_prevTP = false;
inline ue5::Vec3 g_baseCamRelLoc{ 0.0, 0.0, 64.0 };
inline bool  g_hasBaseCamLoc = false;
inline float g_baseCamFov = -1.f;
inline uintptr_t g_lastWorldPtr = 0;
inline uintptr_t g_lastCharPtr = 0;
inline bool  g_prevTimeActive = false;
inline float g_prevTimeVal = 1.f;

// Teleport Bookmarks (4 custom saved locations)
struct TeleportBookmark {
    bool         valid = false;
    ue5::Vec3    pos{};
    ue5::Rotator rot{};
};
inline std::mutex       g_bmMtx;
inline TeleportBookmark g_bookmarks[4]{};
inline std::atomic<int> g_activeBookmark{0};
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
        if (C.wepInstantBall) {
            out.speedCmS    = 200000.f;
            out.ret100      = 1.f;
            out.syncWinS    = 0.25f;
            out.gravityCmS2 = 0.f;
        } else {
            int32_t energyJ = ue5::SafeRead<int32_t>(def + ds::kWepDefMuzzleEnergyJ);
            float baseSpd = (energyJ >= 2000) ? 31000.f : ((energyJ >= 900) ? 26000.f : 21000.f);
            out.speedCmS    = baseSpd * std::max(1.f, C.wepBulletSpdMul);
            out.ret100      = (energyJ >= 1500) ? 0.90f : 0.84f;
            out.syncWinS    = 0.050f;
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
    JOB_TP_TO_POS,
    JOB_TP_NEAREST_SPOT,
    JOB_BLINK_CROSSHAIR,
    JOB_SAVE_BOOKMARK,
    JOB_TP_BOOKMARK,
    JOB_COOP_REVIVE_PLAYER,
    JOB_COOP_GIVE_POINTS,
    JOB_COOP_TP_TO_PLAYER,
    JOB_COOP_PULL_PLAYER,
    JOB_COOP_REFILL_PLAYER,
    JOB_COOP_TOGGLE_FREEZE,
    JOB_COOP_UNFREEZE_ALL,
    JOB_COOP_KICK_PLAYER,
    JOB_COOP_REVIVE_ALL,
    JOB_COOP_REFILL_ALL,
    JOB_COOP_POINTS_ALL,
    JOB_COOP_GIVE_WEAPON_ONE,
    JOB_COOP_GIVE_WEAPON_ALL,
    JOB_COOP_GIVE_UPGRADE_ONE,
    JOB_COOP_GIVE_UPGRADE_ALL,
    JOB_GIVE_UPGRADE_MULTI,
    JOB_RESET_UPGRADES,
    JOB_GUNSMITH_SET_MARK,
    JOB_GUNSMITH_OPEN_UI,
    JOB_WEAPON_SELECT_SLOT,
    JOB_RESTORE_ALL
};

struct MtJob {
    MtJobKind  kind = JOB_REFILL_AMMO;
    int        argI = 0;
    ue5::FName argName{};
    uintptr_t  argPtr = 0;
    ue5::Vec3  argVec{};
};

inline std::mutex        g_jobMtx;
inline std::deque<MtJob> g_jobQueue;

inline void QueueJob(MtJobKind kind, int argI = 0, ue5::FName argName = {}, uintptr_t argPtr = 0, ue5::Vec3 argVec = {}) {
    std::lock_guard<std::mutex> lk(g_jobMtx);
    if (g_jobQueue.size() < 256) g_jobQueue.push_back({ kind, argI, argName, argPtr, argVec });
}

// Scoped helper for invoking ZCheatComponent native helpers safely on Game Thread
inline std::atomic<int> g_allowCheatDepth{0};
inline ue5::InlineHook g_cheatGuardHook;
using CheatGuardFn = uint8_t(__fastcall*)(void* pc, void* outErr, void* outMsg);

inline uint8_t __fastcall HookCheatGuard(void* pc, void* outErr, void* outMsg) {
    ue5::ScopedHookCall hookGuard(g_cheatGuardHook);
    if (g_allowCheatDepth.load(std::memory_order_relaxed) > 0) return 0; // Allow our scoped mod invocation
    return ((CheatGuardFn)g_cheatGuardHook.tramp)(pc, outErr, outMsg);
}

inline bool InstallCheatGuardHook() {
    if (!ue5::g_base) return false;
    static const uint8_t kPro[8] = { 0x40, 0x53, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x40 };
    return ue5::InstallInlineHook(g_cheatGuardHook, ue5::g_base + ds::kRvaZCheatGuard, (void*)&HookCheatGuard, 8, kPro, sizeof(kPro));
}

struct ScopedDevFlag {
    uint8_t* ptr = nullptr;
    uint8_t  orig = 1;
    ScopedDevFlag() {
        g_allowCheatDepth.fetch_add(1, std::memory_order_relaxed);
        if (ue5::g_base) {
            ptr = (uint8_t*)(ue5::g_base + ds::kRvaCheatShippingFlag);
            if (!IsBadWritePtr(ptr, 1)) { orig = *ptr; *ptr = 0; }
            else ptr = nullptr;
        }
    }
    ~ScopedDevFlag() {
        if (ptr) *ptr = orig;
        g_allowCheatDepth.fetch_sub(1, std::memory_order_relaxed);
    }
};

// ---- Official Field Upgrade Application (ZPlayerMetaComponent::ServerPickDraft_Core 0x57A8880) ----
// Calls the FULL ServerPickDraft_Core path so multicast delegate 0x1489360E0 fires and applies real stats!
inline bool ApplyFieldUpgradeMT(uintptr_t meta, uint8_t upgradeId) {
    if (!meta || !ue5::IsLiveUObject(meta) || upgradeId >= ds_i18n::kMaxUpgradeId || !ue5::g_base) return false;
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

// ---- Official Field Upgrade Reset (ZPlayerMetaComponent::RebuildModStats 0x593C4C0 + RefreshAndRep 0x59329B0) ----
// Preserves class passive & permanent meta unlocks while cleanly clearing all in-match field upgrades!
inline bool ResetFieldUpgradesMT(uintptr_t meta) {
    if (!meta || !ue5::IsLiveUObject(meta) || !ue5::g_base) return false;
    for (int i = 0; i < ds_i18n::kMaxUpgradeId; ++i) {
        ue5::SafeWrite<int32_t>(meta + ds::kMetaUpgradeStacks + (uintptr_t)i * 4, 0);
    }
    ue5::SafeWrite<int32_t>(meta + ds::kMetaPickedHistory + 8, 0); // PickedHistory.Num = 0
    ue5::SafeWrite<int32_t>(meta + ds::kMetaTotalPicked, 0);

    using VoidMetaFn = void(__fastcall*)(void*);
    ((VoidMetaFn)(ue5::g_base + ds::kRvaZMetaRebuildModStats))((void*)meta);
    ((VoidMetaFn)(ue5::g_base + ds::kRvaZMetaRefreshMods))((void*)meta);

    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        for (int i = 0; i < ds_i18n::kMaxUpgradeId; ++i) g_worldSnap.upgradeStacks[i] = 0;
    }
    return true;
}

// ---- Gunsmith Mark Upgrade & Remote Bench UI (Game Thread) ----
inline bool GunsmithSetMarkMT(const WorldSnap& ws, int mode) {
    // mode: 0 = current slot +1 Mark (up to 5), 1 = current slot Mark V (5), 2 = all carried slots Mark V (5)
    if (!ws.localChar || !ue5::IsLiveUObject(ws.localChar)) return false;
    uintptr_t wc = ue5::SafeRead<uintptr_t>(ws.localChar + ds::kCharWeaponComp);
    if (!ue5::CanRead(wc, ds::kWepCompCurrentSlot + 4)) return false;
    uintptr_t bldPtr = ue5::SafeRead<uintptr_t>(wc + ds::kWepCompBuilds);
    int32_t   bldCnt = ue5::SafeRead<int32_t>(wc + ds::kWepCompBuilds + 8);
    uint8_t   curSlot = ue5::SafeRead<uint8_t>(wc + ds::kWepCompCurrentSlot);
    if (!bldPtr || bldCnt <= 0 || bldCnt > 12) return false;

    int updated = 0;
    auto applySlot = [&](int s) {
        if (s < 0 || s >= bldCnt) return;
        uintptr_t addr = bldPtr + (uintptr_t)s * ds::kWepBuildStride + ds::kWepBuildMarkOff;
        uint8_t cur = ue5::SafeRead<uint8_t>(addr);
        uint8_t nxt = (mode == 0) ? (uint8_t)std::min(5, (int)cur + 1) : 5;
        ue5::SafeWrite<uint8_t>(addr, nxt);
        ++updated;
    };
    if (mode == 2) {
        for (int i = 0; i < bldCnt; ++i) applySlot(i);
    } else {
        applySlot((int)curSlot);
    }
    if (updated > 0) {
        // Trigger replication/refresh via OnRep_Loadout if present
        uintptr_t fnRep = ue5::FindFunctionOnClass(ue5::GetObjClass(wc), "OnRep_Loadout");
        if (fnRep) ue5::CallProcessEvent(wc, fnRep, nullptr);
    }
    return updated > 0;
}

inline bool GunsmithOpenRemoteMT(const WorldSnap& ws) {
    if (!ws.localGunsmith || !ue5::IsLiveUObject(ws.localGunsmith)) return false;
    uintptr_t bench = 0;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        for (const auto& p : g_propSpotSnap) {
            if (p.kind == PSK_GUNSMITH && ue5::IsLiveUObject(p.actor)) { bench = p.actor; break; }
        }
    }
    return ue5::GunsmithClientOpenNative(ws.localGunsmith, bench);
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

inline void RestoreWeaponDefBaseline(uintptr_t def, const WeaponBaseline& b) {
    if (!ue5::IsLiveUObject(def) || !ue5::CanRead(def, ds::kWepDefPrice + 8)) return;
    ue5::SafeWrite<float>(def + ds::kWepDefDamage,          b.damage);
    ue5::SafeWrite<float>(def + ds::kWepDefRpm,             b.rpm);
    ue5::SafeWrite<float>(def + ds::kWepDefReloadSeconds,   b.reloadSec);
    ue5::SafeWrite<float>(def + ds::kWepDefSpreadRad,       b.spreadRad);
    ue5::SafeWrite<float>(def + ds::kWepDefAdsSpreadScale,  b.adsSpread);
    ue5::SafeWrite<float>(def + ds::kWepDefRecoilRad,       b.recoilRad);
    ue5::SafeWrite<uint8_t>(def + ds::kWepDefElement,       b.element);
    ue5::SafeWrite<float>(def + ds::kWepDefElementChance,   b.elemChance);
    ue5::SafeWrite<float>(def + ds::kWepDefElementPower,    b.elemPower);
    ue5::SafeWrite<uint8_t>(def + ds::kWepDefAutomatic,     b.bAutomatic);
    ue5::SafeWrite<int32_t>(def + ds::kWepDefPierceTier,    b.pierceTier);
    ue5::SafeWrite<int32_t>(def + ds::kWepDefLivingPierce,  b.livingPierce);
    ue5::SafeWrite<int32_t>(def + ds::kWepDefMuzzleEnergyJ, b.muzzleEnergyJ);
    ue5::SafeWrite<int32_t>(def + ds::kWepDefPellets,       b.pellets);
    ue5::SafeWrite<float>(def + ds::kWepDefRangeM,          b.rangeM);
    ue5::SafeWrite<float>(def + ds::kWepDefFalloffStartM,   b.falloffStartM);
    ue5::SafeWrite<float>(def + ds::kWepDefFalloffMinScale, b.falloffMinScale);
    ue5::SafeWrite<float>(def + ds::kWepDefProjSpeed,       b.projSpeed);
    ue5::SafeWrite<float>(def + ds::kWepDefProjGravity,     b.projGravity);
    uintptr_t fmPtr = ue5::SafeRead<uintptr_t>(def + ds::kWepDefFireModes);
    int32_t   fmCnt = ue5::SafeRead<int32_t>(def + ds::kWepDefFireModes + 8);
    if (fmPtr && fmCnt > 0) {
        int n = std::min(fmCnt, (int)b.fireModes.size());
        for (int fi = 0; fi < n; ++fi) {
            uintptr_t eAddr = fmPtr + (uintptr_t)fi * 0x10;
            if (!ue5::CanRead(eAddr, 0x10)) break;
            ue5::SafeWrite<uint8_t>(eAddr + 0x00, b.fireModes[fi].mode);
            ue5::SafeWrite<int32_t>(eAddr + 0x04, b.fireModes[fi].burstCount);
            ue5::SafeWrite<float>(eAddr + 0x0C,   b.fireModes[fi].burstCooldown);
        }
    }
}

inline void RestoreAmmoDefBaseline(uintptr_t ammo, const AmmoDefBaseline& ab) {
    if (!ue5::CanRead(ammo, ds::kAmmoDefMaxHops + 4)) return;
    ue5::SafeWrite<float>(ammo + ds::kAmmoDefMuzzleVel,    ab.muzzleVel);
    ue5::SafeWrite<float>(ammo + ds::kAmmoDefRetained100m, ab.ret100);
    ue5::SafeWrite<float>(ammo + ds::kAmmoDefSyncWindow,   ab.syncWin);
    ue5::SafeWrite<float>(ammo + ds::kAmmoDefPenBudget,    ab.penBudget);
    ue5::SafeWrite<int32_t>(ammo + ds::kAmmoDefMaxHops,    ab.maxHops);
}

inline void InvalidateWeaponRuntimeMT(uintptr_t wcomp) {
    if (!wcomp || !ue5::CanRead(wcomp, ds::kWepCompRuntimeGen + 4)) return;
    int32_t gen = ue5::SafeRead<int32_t>(wcomp + ds::kWepCompRuntimeGen);
    ue5::SafeWrite<int32_t>(wcomp + ds::kWepCompRuntimeGen, gen + 1);
}

inline std::vector<uintptr_t> CollectLiveMothAmmoDefs() {
    std::vector<uintptr_t> out;
    if (!ue5::g_base || !GCls.clsMothAmmoDef) return out;
    uintptr_t chunks = ue5::SafeRead<uintptr_t>(ue5::g_base + ds::kRvaGObjects);
    int32_t numEl = ue5::SafeRead<int32_t>(ue5::g_base + ds::kRvaGObjects + ds::kGObjectsNumElemsOff);
    int32_t numCh = ue5::SafeRead<int32_t>(ue5::g_base + ds::kRvaGObjects + ds::kGObjectsNumChunksOff);
    if (!chunks || numEl <= 0 || numCh <= 0 || numCh > 128) return out;
    for (int ci = 0; ci < numCh; ++ci) {
        uintptr_t ch = ue5::SafeRead<uintptr_t>(chunks + (uintptr_t)ci * 8);
        if (!ue5::CanRead(ch, 24)) continue;
        int cnt = std::min(65536, numEl - ci * 65536);
        for (int i = 0; i < cnt; ++i) {
            uintptr_t u = ue5::SafeRead<uintptr_t>(ch + (uintptr_t)i * ds::kFUObjectItemStride + ds::kFUObjectItemObjOff);
            if (!u || !ue5::CanRead(u, ds::kAmmoDefMaxHops + 4)) continue;
            if (ue5::GetObjClass(u) != GCls.clsMothAmmoDef) continue;
            if ((ue5::SafeRead<uint32_t>(u + ds::kUObjFlagsOff) & 0x00000010u) != 0) continue; // skip RF_ClassDefaultObject
            out.push_back(u);
        }
    }
    return out;
}

// ---- Weapon Tuning & v1.7 Deep Mods (with full baseline tracking & clean unload restore) ----
inline void ApplyWeaponTuningMT(uintptr_t localChar, bool forceRestore = false) {
    // 1) Free Shop / WallBuy Weapon Prices across all loaded ZWeaponDef assets
    {
        bool wantFree = !forceRestore && C.wepFreeShop;
        if (wantFree || !g_shopPriceBase.empty()) {
            std::vector<uintptr_t> allDefs;
            {
                std::lock_guard<std::mutex> lk(g_snapMtx);
                allDefs.reserve(g_armoryDefs.size());
                for (const auto& d : g_armoryDefs) if (d.asset) allDefs.push_back(d.asset);
            }
            if (wantFree) {
                for (uintptr_t def : allDefs) {
                    if (!ue5::CanRead(def, ds::kWepDefPrice + 4)) continue;
                    if (g_shopPriceBase.find(def) == g_shopPriceBase.end()) {
                        g_shopPriceBase[def] = ue5::SafeRead<int32_t>(def + ds::kWepDefPrice);
                    }
                    if (ue5::SafeRead<int32_t>(def + ds::kWepDefPrice) != 0) {
                        ue5::SafeWrite<int32_t>(def + ds::kWepDefPrice, 0);
                    }
                }
            } else {
                for (const auto& kv : g_shopPriceBase) {
                    if (ue5::CanRead(kv.first, ds::kWepDefPrice + 4)) {
                        ue5::SafeWrite<int32_t>(kv.first + ds::kWepDefPrice, kv.second);
                    }
                }
                g_shopPriceBase.clear();
            }
        }
    }

    if (forceRestore) {
        // Restore EVERY modified ZWeaponDef and MothAmmoDef, even swapped-out or dropped weapons!
        for (const auto& kv : g_wepBase) RestoreWeaponDefBaseline(kv.first, kv.second);
        g_wepBase.clear();
        for (const auto& kv : g_ammoBase) RestoreAmmoDefBaseline(kv.first, kv.second);
        g_ammoBase.clear();
        g_prevInstantBall = false;
        g_prevBulletSpdMul = 1.f;
        {
            std::lock_guard<std::mutex> lk(g_balMtx);
            g_wepBalCache.clear();
        }
        if (localChar && ue5::IsLiveUObject(localChar)) {
            uintptr_t wcomp = ue5::SafeRead<uintptr_t>(localChar + ds::kCharWeaponComp);
            if (ue5::CanRead(wcomp, ds::kWepCompCurrentSlot + 4)) {
                if (g_baseMaxCarry > 0) ue5::SafeWrite<int32_t>(wcomp + ds::kWepCompMaxCarry, g_baseMaxCarry);
                InvalidateWeaponRuntimeMT(wcomp);
            }
        }
        return;
    }

    if (!localChar || !ue5::IsLiveUObject(localChar)) return;
    uintptr_t wcomp = ue5::SafeRead<uintptr_t>(localChar + ds::kCharWeaponComp);
    if (!ue5::CanRead(wcomp, ds::kWepCompCurrentSlot + 4)) return;

    // 2) Loadout Slot Expansion (ZWeaponComponent::MaxCarry @ +0x00E0)
    {
        if (g_baseMaxCarry < 0) {
            int32_t curMax = ue5::SafeRead<int32_t>(wcomp + ds::kWepCompMaxCarry);
            if (curMax >= 1 && curMax <= 12) g_baseMaxCarry = curMax;
            else g_baseMaxCarry = 2;
        }
        if (C.wepMaxCarry <= 0) {
            if (g_baseMaxCarry > 0) ue5::SafeWrite<int32_t>(wcomp + ds::kWepCompMaxCarry, g_baseMaxCarry);
        } else {
            int32_t wantSlots = std::max(g_baseMaxCarry, std::min(8, C.wepMaxCarry));
            ue5::SafeWrite<int32_t>(wcomp + ds::kWepCompMaxCarry, wantSlots);
        }
    }

    // Invalidate Aimbot/BT ballistics cache whenever ballistic tuning changes so lead prediction stays exact!
    if (C.wepInstantBall != g_prevInstantBall || fabsf(C.wepBulletSpdMul - g_prevBulletSpdMul) > 0.01f) {
        g_prevInstantBall  = C.wepInstantBall;
        g_prevBulletSpdMul = C.wepBulletSpdMul;
        std::lock_guard<std::mutex> lk(g_balMtx);
        g_wepBalCache.clear();
    }

    uintptr_t loadPtr = ue5::SafeRead<uintptr_t>(wcomp + ds::kWepCompLoadout);
    int32_t   loadCnt = ue5::SafeRead<int32_t>(wcomp + ds::kWepCompLoadout + 8);
    if (!loadPtr || loadCnt <= 0 || loadCnt > 12) return;

    std::vector<uintptr_t> activeDefs;
    activeDefs.reserve((size_t)loadCnt);
    bool needAmmoMod = (C.wepInstantBall || C.wepBulletSpdMul > 1.02f || C.wepPierceBonus > 0);
    if (!needAmmoMod && !g_ammoBase.empty()) {
        for (const auto& kv : g_ammoBase) RestoreAmmoDefBaseline(kv.first, kv.second);
        g_ammoBase.clear();
    }

    bool anyDefChanged = false;
    auto writeF = [&](uintptr_t addr, float v) {
        if (fabsf(ue5::SafeRead<float>(addr) - v) > 1e-5f) { ue5::SafeWrite<float>(addr, v); anyDefChanged = true; }
    };
    auto writeI = [&](uintptr_t addr, int32_t v) {
        if (ue5::SafeRead<int32_t>(addr) != v) { ue5::SafeWrite<int32_t>(addr, v); anyDefChanged = true; }
    };
    auto writeU8 = [&](uintptr_t addr, uint8_t v) {
        if (ue5::SafeRead<uint8_t>(addr) != v) { ue5::SafeWrite<uint8_t>(addr, v); anyDefChanged = true; }
    };

    uintptr_t ammoSlotsPtr = ue5::SafeRead<uintptr_t>(wcomp + ds::kWepCompAmmo);
    int32_t   ammoSlotsCnt = ue5::SafeRead<int32_t>(wcomp + ds::kWepCompAmmo + 8);
    static bool s_prevFullAuto = false;

    for (int i = 0; i < loadCnt; ++i) {
        uintptr_t def = ue5::SafeRead<uintptr_t>(loadPtr + (uintptr_t)i * 8);
        if (!ue5::CanRead(def, ds::kWepDefPrice + 8)) continue;
        activeDefs.push_back(def);

        auto it = g_wepBase.find(def);
        if (it == g_wepBase.end()) {
            WeaponBaseline b{};
            b.damage          = ue5::SafeRead<float>(def + ds::kWepDefDamage);
            b.rpm             = ue5::SafeRead<float>(def + ds::kWepDefRpm);
            b.reloadSec       = ue5::SafeRead<float>(def + ds::kWepDefReloadSeconds);
            b.spreadRad       = ue5::SafeRead<float>(def + ds::kWepDefSpreadRad);
            b.adsSpread       = ue5::SafeRead<float>(def + ds::kWepDefAdsSpreadScale);
            b.recoilRad       = ue5::SafeRead<float>(def + ds::kWepDefRecoilRad);
            b.elemChance      = ue5::SafeRead<float>(def + ds::kWepDefElementChance);
            b.elemPower       = ue5::SafeRead<float>(def + ds::kWepDefElementPower);
            b.element         = ue5::SafeRead<uint8_t>(def + ds::kWepDefElement);
            b.bAutomatic      = ue5::SafeRead<uint8_t>(def + ds::kWepDefAutomatic);
            b.pierceTier      = ue5::SafeRead<int32_t>(def + ds::kWepDefPierceTier);
            b.livingPierce    = ue5::SafeRead<int32_t>(def + ds::kWepDefLivingPierce);
            b.muzzleEnergyJ   = ue5::SafeRead<int32_t>(def + ds::kWepDefMuzzleEnergyJ);
            b.pellets         = ue5::SafeRead<int32_t>(def + ds::kWepDefPellets);
            b.rangeM          = ue5::SafeRead<float>(def + ds::kWepDefRangeM);
            b.falloffStartM   = ue5::SafeRead<float>(def + ds::kWepDefFalloffStartM);
            b.falloffMinScale = ue5::SafeRead<float>(def + ds::kWepDefFalloffMinScale);
            b.projSpeed       = ue5::SafeRead<float>(def + ds::kWepDefProjSpeed);
            b.projGravity     = ue5::SafeRead<float>(def + ds::kWepDefProjGravity);
            b.price           = ue5::SafeRead<int32_t>(def + ds::kWepDefPrice);

            uintptr_t fmPtr = ue5::SafeRead<uintptr_t>(def + ds::kWepDefFireModes);
            int32_t   fmCnt = ue5::SafeRead<int32_t>(def + ds::kWepDefFireModes + 8);
            if (fmPtr && fmCnt > 0 && fmCnt <= 8) {
                for (int fi = 0; fi < fmCnt; ++fi) {
                    uintptr_t eAddr = fmPtr + (uintptr_t)fi * 0x10;
                    if (!ue5::CanRead(eAddr, 0x10)) break;
                    FireModeBaseline fmb{};
                    fmb.mode          = ue5::SafeRead<uint8_t>(eAddr + 0x00);
                    fmb.burstCount    = ue5::SafeRead<int32_t>(eAddr + 0x04);
                    fmb.burstCooldown = ue5::SafeRead<float>(eAddr + 0x0C);
                    b.fireModes.push_back(fmb);
                }
            }
            it = g_wepBase.emplace(def, std::move(b)).first;
            anyDefChanged = true;
        }
        const WeaponBaseline& b = it->second;

        uintptr_t fmPtr = ue5::SafeRead<uintptr_t>(def + ds::kWepDefFireModes);
        int32_t   fmCnt = ue5::SafeRead<int32_t>(def + ds::kWepDefFireModes + 8);
        uint8_t   fireModel = ue5::SafeRead<uint8_t>(def + ds::kWepDefFireModel);

        writeF(def + ds::kWepDefDamage,         b.damage * C.wepDamageMul);
        writeF(def + ds::kWepDefRpm,            b.rpm * C.wepRpmMul);
        writeF(def + ds::kWepDefReloadSeconds,  b.reloadSec / std::max(0.2f, C.wepReloadMul));
        writeF(def + ds::kWepDefSpreadRad,      C.noSpread ? 0.f : b.spreadRad);
        writeF(def + ds::kWepDefAdsSpreadScale, C.noSpread ? 0.f : b.adsSpread);
        writeF(def + ds::kWepDefRecoilRad,      C.noRecoil ? 0.f : b.recoilRad);

        // Force Element Enchant (0=Vanilla, 1=Fire, 2=Frost, 3=Shock, 4=Acid) + Power Mul
        uint8_t wantElem = (C.wepForceElement >= 1 && C.wepForceElement <= 4) ? (uint8_t)C.wepForceElement : b.element;
        writeU8(def + ds::kWepDefElement, wantElem);
        if (C.elemChance >= 0.f) {
            writeF(def + ds::kWepDefElementChance, C.elemChance * 0.01f);
        } else if (C.wepForceElement >= 1) {
            writeF(def + ds::kWepDefElementChance, std::max(b.elemChance, 1.f));
        } else {
            writeF(def + ds::kWepDefElementChance, b.elemChance);
        }
        float basePow = (b.elemPower > 0.05f) ? b.elemPower : 1.f;
        writeF(def + ds::kWepDefElementPower, basePow * C.wepElemPowerMul);

        // Full-Auto Fire Control Conversion (handles BOTH explicit FireModes[] AND implicit default[0=Semi, 1=Auto])
        writeU8(def + ds::kWepDefAutomatic, C.wepFullAuto ? 1 : b.bAutomatic);
        if (fmPtr && fmCnt > 0) {
            int n = std::min(fmCnt, (int)b.fireModes.size());
            for (int fi = 0; fi < n; ++fi) {
                uintptr_t eAddr = fmPtr + (uintptr_t)fi * 0x10;
                if (C.wepFullAuto) {
                    writeU8(eAddr + 0x00, 2); // EZFireMode::Auto
                    writeI(eAddr + 0x04, 1);
                    writeF(eAddr + 0x0C, 0.f);
                } else {
                    writeU8(eAddr + 0x00, b.fireModes[fi].mode);
                    writeI(eAddr + 0x04, b.fireModes[fi].burstCount);
                    writeF(eAddr + 0x0C, b.fireModes[fi].burstCooldown);
                }
            }
        } else if (ammoSlotsPtr && i < ammoSlotsCnt && b.bAutomatic == 0) {
            uintptr_t fmSlotAddr = ammoSlotsPtr + (uintptr_t)i * sizeof(ue5::ZAmmoSlot) + 8;
            if (C.wepFullAuto) {
                if (ue5::SafeRead<uint8_t>(fmSlotAddr) == 0) ue5::SafeWrite<uint8_t>(fmSlotAddr, 1);
            } else if (s_prevFullAuto) {
                if (ue5::SafeRead<uint8_t>(fmSlotAddr) == 1) ue5::SafeWrite<uint8_t>(fmSlotAddr, 0);
            }
        }

        // Living-Target Penetration (+0x1E0) + Armor/Cover Pierce (+0x68 & MuzzleEnergyJ +0x6C) + Pellet Multiplier (cap 62)
        writeI(def + ds::kWepDefLivingPierce,  b.livingPierce + C.wepPierceBonus);
        writeI(def + ds::kWepDefPierceTier,    (C.wepPierceBonus > 0) ? std::max(3, b.pierceTier + C.wepPierceBonus) : b.pierceTier);
        writeI(def + ds::kWepDefMuzzleEnergyJ, (C.wepPierceBonus > 0) ? std::max(b.muzzleEnergyJ, b.muzzleEnergyJ * (1 + C.wepPierceBonus)) : b.muzzleEnergyJ);
        int32_t basePel = std::max(1, b.pellets);
        int32_t wantPel = (C.wepPelletMul > 1) ? std::min(62, basePel * C.wepPelletMul) : b.pellets;
        writeI(def + ds::kWepDefPellets, wantPel);

        // Zero Damage Falloff
        if (C.wepNoFalloff) {
            writeF(def + ds::kWepDefRangeM,          std::max(b.rangeM, 600.f));
            writeF(def + ds::kWepDefFalloffStartM,   std::max(b.falloffStartM, 600.f));
            writeF(def + ds::kWepDefFalloffMinScale, 1.f);
        } else {
            writeF(def + ds::kWepDefRangeM,          b.rangeM);
            writeF(def + ds::kWepDefFalloffStartM,   b.falloffStartM);
            writeF(def + ds::kWepDefFalloffMinScale, b.falloffMinScale);
        }

        // Projectile Velocity & Zero Gravity (Grenade/Rocket launchers)
        if (fireModel == 1) {
            float spdMul = C.wepInstantBall ? std::max(4.f, C.wepBulletSpdMul) : C.wepBulletSpdMul;
            writeF(def + ds::kWepDefProjSpeed,   b.projSpeed * spdMul);
            writeF(def + ds::kWepDefProjGravity, C.wepInstantBall ? 0.f : b.projGravity);
        }
    }
    s_prevFullAuto = C.wepFullAuto;

    // 3) Ballistic MothAmmoDef tuning across all live ZRound_* MothAmmoDef assets (safe, zero ZWeaponRuntime corruption!)
    if (needAmmoMod) {
        static ULONGLONG s_lastAmmoScan = 0;
        static std::vector<uintptr_t> s_liveAmmos;
        ULONGLONG nowMs = GetTickCount64();
        if (s_liveAmmos.empty() || nowMs - s_lastAmmoScan >= 1500) {
            s_lastAmmoScan = nowMs;
            s_liveAmmos = CollectLiveMothAmmoDefs();
        }
        float spdMul = C.wepInstantBall ? std::max(5.f, C.wepBulletSpdMul) : C.wepBulletSpdMul;
        for (uintptr_t ammo : s_liveAmmos) {
            if (!ue5::IsLiveUObject(ammo) || !ue5::CanRead(ammo, ds::kAmmoDefMaxHops + 4)) continue;
            auto ait = g_ammoBase.find(ammo);
            if (ait == g_ammoBase.end()) {
                AmmoDefBaseline ab{};
                ab.muzzleVel = ue5::SafeRead<float>(ammo + ds::kAmmoDefMuzzleVel);
                ab.ret100    = ue5::SafeRead<float>(ammo + ds::kAmmoDefRetained100m);
                ab.syncWin   = ue5::SafeRead<float>(ammo + ds::kAmmoDefSyncWindow);
                ab.penBudget = ue5::SafeRead<float>(ammo + ds::kAmmoDefPenBudget);
                ab.maxHops   = ue5::SafeRead<int32_t>(ammo + ds::kAmmoDefMaxHops);
                ait = g_ammoBase.emplace(ammo, ab).first;
            }
            const AmmoDefBaseline& ab = ait->second;
            ue5::SafeWrite<float>(ammo + ds::kAmmoDefMuzzleVel,    ab.muzzleVel * spdMul);
            ue5::SafeWrite<float>(ammo + ds::kAmmoDefRetained100m, C.wepInstantBall ? 1.f : ab.ret100);
            ue5::SafeWrite<float>(ammo + ds::kAmmoDefSyncWindow,   C.wepInstantBall ? 0.25f : ab.syncWin);
            ue5::SafeWrite<float>(ammo + ds::kAmmoDefPenBudget,    ab.penBudget + (float)C.wepPierceBonus * 250.f);
            ue5::SafeWrite<int32_t>(ammo + ds::kAmmoDefMaxHops,    ab.maxHops + C.wepPierceBonus);
        }
    }

    // Immediately restore any weapon that was swapped out or dropped from the current loadout
    for (auto it = g_wepBase.begin(); it != g_wepBase.end(); ) {
        if (std::find(activeDefs.begin(), activeDefs.end(), it->first) == activeDefs.end()) {
            RestoreWeaponDefBaseline(it->first, it->second);
            it = g_wepBase.erase(it);
            anyDefChanged = true;
        } else {
            ++it;
        }
    }

    // Crucial for CL-18352: bump ZWeaponComponent::RuntimeGeneration (+0x668) whenever any ZWeaponDef changed
    // so GetWeaponRuntime() natively rebuilds cached FireModes, Damage, RPM, Spread, Recoil, Pellets, Reload & Element!
    if (anyDefChanged) {
        InvalidateWeaponRuntimeMT(wcomp);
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
        g_baseJumpZ       = ue5::SafeRead<float>(mv + ds::kMoveJumpZVel);
        g_baseMaxHp       = 100.f;
        if (g_baseWalkSpeed < 100.f) g_baseWalkSpeed = 450.f;
        if (g_baseGravity < 0.05f || g_baseGravity > 10.f) g_baseGravity = 1.f;
        if (g_baseJumpZ < 100.f || g_baseJumpZ > 2000.f) g_baseJumpZ = 420.f;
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
                ue5::SafeWrite<float>(mv + ds::kMoveGravityScale, g_hasPlayerBase ? (g_baseGravity * C.gravityScale) : C.gravityScale);
                ue5::SetMovementModeNative(mv, 1, 0); // MOVE_Walking
                g_prevFly = false;
            }
        }

        // Super Jump & Low Gravity (when not flying) + clean restoration
        if (forceRestore) {
            ue5::SafeWrite<float>(mv + ds::kMoveJumpZVel,     g_hasPlayerBase ? g_baseJumpZ   : 420.f);
            ue5::SafeWrite<float>(mv + ds::kMoveGravityScale, g_hasPlayerBase ? g_baseGravity : 1.f);
        } else if (!C.flyMode) {
            ue5::SafeWrite<float>(mv + ds::kMoveJumpZVel,     (g_hasPlayerBase ? g_baseJumpZ   : 420.f) * C.jumpMul);
            ue5::SafeWrite<float>(mv + ds::kMoveGravityScale, (g_hasPlayerBase ? g_baseGravity : 1.f)   * C.gravityScale);
        }
    }

    // Infinite Sprint Stamina (CL-16282 verified: ZCharacterMovementComponent +0x1015 exhausted, +0x1018 cur, +0xFE0 baseMax * +0x1128 scale)
    if (!forceRestore && C.infStamina && ue5::CanRead(mv, ds::kMoveStaminaScale + 4)) {
        ue5::SafeWrite<uint8_t>(mv + ds::kMoveStaminaExhausted, 0);
        float baseMax = ue5::SafeRead<float>(mv + ds::kMoveStaminaBaseMax);
        float scale   = ue5::SafeRead<float>(mv + ds::kMoveStaminaScale);
        if (!std::isfinite(baseMax) || baseMax <= 0.1f || baseMax > 10000.f) baseMax = 100.f;
        if (!std::isfinite(scale)   || scale   <= 0.1f || scale   > 20.f)    scale   = 1.f;
        float fullStam = baseMax * scale;
        float curStam  = ue5::SafeRead<float>(mv + ds::kMoveStaminaCur);
        if (!std::isfinite(curStam) || curStam < fullStam * 0.99f) {
            ue5::SafeWrite<float>(mv + ds::kMoveStaminaCur, fullStam);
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
        static int32_t s_fovOff = -2;
        if (s_fovOff == -2) {
            uintptr_t clsCam = ue5::FindObjectByName("CameraComponent", "Class");
            s_fovOff = clsCam ? ue5::FindPropertyOffset(clsCam, "FieldOfView") : -1;
        }
        bool wantTP = !forceRestore && C.thirdPerson;
        if (wantTP) {
            if (!g_prevTP) {
                ue5::Vec3 origLoc = ue5::SafeRead<ue5::Vec3>(camComp + ds::kSceneRelLocation);
                if (std::isfinite(origLoc.x) && std::isfinite(origLoc.y) && std::isfinite(origLoc.z)) {
                    g_baseCamRelLoc = origLoc;
                    g_hasBaseCamLoc = true;
                }
                if (s_fovOff > 0) {
                    float origFov = ue5::SafeRead<float>(camComp + (uint32_t)s_fovOff);
                    if (std::isfinite(origFov) && origFov >= 10.f && origFov <= 170.f) g_baseCamFov = origFov;
                }
            }
            ue5::Vec3 rel{ -(double)C.tpDist * 100.0, 45.0, 78.0 };
            ue5::SafeWrite<ue5::Vec3>(camComp + ds::kSceneRelLocation, rel);
            if (s_fovOff > 0) ue5::SafeWrite<float>(camComp + (uint32_t)s_fovOff, C.tpFov);
            g_prevTP = true;
        } else if (g_prevTP) {
            ue5::Vec3 rel = g_hasBaseCamLoc ? g_baseCamRelLoc : ue5::Vec3{ 0.0, 0.0, 64.0 };
            ue5::SafeWrite<ue5::Vec3>(camComp + ds::kSceneRelLocation, rel);
            if (s_fovOff > 0 && g_baseCamFov >= 10.f && g_baseCamFov <= 170.f) {
                ue5::SafeWrite<float>(camComp + (uint32_t)s_fovOff, g_baseCamFov);
            }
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

// ---- Global Time Dilation (Bullet Time / Speed-up, continuously re-enforced after Dead Time!) ----
inline void ApplyTimeDilationMT(uintptr_t world, bool forceRestore = false) {
    if (!world || !ue5::IsLiveUObject(world)) return;
    bool want = !forceRestore && C.timeScaleOn;
    float target = want ? std::max(0.15f, std::min(3.0f, C.timeScale)) : 1.0f;
    if (want) {
        // Re-apply immediately whenever Dead Time (or any game event) overwrites AWorldSettings::TimeDilation (+0x400)!
        float live = ue5::GetGlobalTimeDilationNative(world);
        if (!g_prevTimeActive || fabsf(live - target) > 0.005f || fabsf(target - g_prevTimeVal) > 0.005f) {
            if (ue5::SetGlobalTimeDilationNative(world, target)) {
                g_prevTimeActive = true;
                g_prevTimeVal = target;
            }
        }
    } else if (g_prevTimeActive || forceRestore) {
        if (ue5::SetGlobalTimeDilationNative(world, 1.0f)) {
            g_prevTimeActive = false;
            g_prevTimeVal = 1.0f;
        }
    }
}

// ---- Native LineOfSight Visibility Refresh (Game Thread, throttled ~65ms, zero hooks!) ----
inline void RefreshVisibilityMT(uintptr_t localPC) {
    if (!localPC || !ue5::IsLiveUObject(localPC)) return;
    if (!C.espVisCheck && !(C.aimEnabled && C.aimVisOnly) && !(C.btEnabled && C.btVisOnly)) return;
    ue5::CamView cam{};
    if (!g_cam.Read(cam) || !cam.valid) return;

    std::vector<uintptr_t> actors;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        actors.reserve(g_enemySnap.size());
        for (const auto& e : g_enemySnap) {
            if (e.distM <= C.espEnemyMaxDist) actors.push_back(e.actor);
        }
    }
    std::unordered_map<uintptr_t, bool> fresh;
    fresh.reserve(actors.size());
    for (uintptr_t a : actors) {
        if (!ue5::IsLiveUObject(a)) continue;
        bool vis = ue5::LineOfSightToNative(localPC, a, cam.loc, false);
        fresh[a] = vis;
    }
    std::lock_guard<std::mutex> lk(g_visMtx);
    g_visCache = std::move(fresh);
}

// ---- Enemy Vacuum (Pull living enemies to front of player, Solo/Host only!) ----
inline void ApplyVacuumEnemiesMT(const WorldSnap& ws) {
    if (!C.vacuumEnemies || !ws.localChar || !ue5::IsLiveUObject(ws.localChar)) return;
    ue5::Vec3 center{};
    if (!ComputeFrontSpawnPos(ws, (double)C.vacuumDist * 100.0, 10.0, center)) return;

    std::vector<std::pair<uintptr_t, bool>> targets;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        for (const auto& e : g_enemySnap) {
            if (e.isBoss && !C.vacuumIncludeBoss) continue;
            targets.push_back({ e.actor, e.isBoss });
        }
    }
    int idx = 0;
    for (const auto& kv : targets) {
        uintptr_t e = kv.first;
        if (!ue5::IsLiveUObject(e)) continue;
        if (!kv.second && ue5::SafeRead<uint8_t>(e + ds::kEnemyLifeState) != 0) continue;
        // Slight spiral ring scatter (radius 45cm) prevents stacked NaN physics collisions
        double ang = (double)idx * 2.3999632; // golden angle
        double rad = std::min(90.0, 22.0 * std::sqrt((double)(idx + 1)));
        ue5::Vec3 dst{ center.x + std::cos(ang) * rad, center.y + std::sin(ang) * rad, center.z };
        ue5::Rotator rot{ 0.0, 0.0, 0.0 };
        ue5::TeleportActorNative(e, dst, rot, true);
        ++idx;
        if (idx >= 48) break;
    }
}

// ---- Supply Drop Magnet (Pull ZSupplyDrop pickups to player feet, Solo/Host!) ----
inline void ApplySupplyMagnetMT(const WorldSnap& ws) {
    if (!C.supplyMagnet || !ws.localChar || !ue5::IsLiveUObject(ws.localChar)) return;
    uintptr_t world = ue5::GetGWorld();
    uintptr_t plevel = world ? ue5::SafeRead<uintptr_t>(world + ds::kWorldPersistentLevel) : 0;
    if (!ue5::CanRead(plevel, ds::kLevelActors + 16)) return;
    ue5::Vec3 pPos{};
    if (!ue5::GetActorLocation(ws.localChar, pPos)) return;

    uintptr_t dropCls = GCls.clsZSupplyDrop;
    if (!dropCls && ue5::g_base) {
        using StaticClsFn = void*(__fastcall*)();
        dropCls = (uintptr_t)((StaticClsFn)(ue5::g_base + ds::kRvaSupplyDropStaticClass))();
        GCls.clsZSupplyDrop = dropCls;
    }
    if (!dropCls) return;

    uintptr_t aptr = ue5::SafeRead<uintptr_t>(plevel + ds::kLevelActors);
    int32_t   acnt = ue5::SafeRead<int32_t>(plevel + ds::kLevelActors + 8);
    if (!aptr || acnt <= 0 || acnt > 65536) return;

    ue5::Rotator zrot{ 0.0, 0.0, 0.0 };
    for (int i = 0; i < acnt; ++i) {
        uintptr_t a = ue5::SafeRead<uintptr_t>(aptr + (uintptr_t)i * 8);
        if (!a || !ue5::IsLiveUObject(a)) continue;
        if (ue5::GetObjClass(a) != dropCls) continue;
        ue5::Vec3 dpos{};
        if (!ue5::GetActorLocation(a, dpos)) continue;
        double dist = (dpos - pPos).Length();
        if (dist > 60.0 && dist < 15000.0) {
            ue5::TeleportActorNative(a, { pPos.x, pPos.y, pPos.z - 25.0 }, zrot, true);
        }
    }
}

// ---- Teleport / Blink / Nearest Spot Helpers (Game Thread) ----
inline bool TeleportLocalPlayerMT(const WorldSnap& ws, const ue5::Vec3& dst, const ue5::Rotator* optRot = nullptr) {
    if (!ws.localChar || !ue5::IsLiveUObject(ws.localChar)) return false;
    ue5::Rotator rot{};
    if (optRot) rot = *optRot;
    else if (ws.localPC && ue5::CanRead(ws.localPC, ds::kPCControlRot + 24))
        rot = ue5::SafeRead<ue5::Rotator>(ws.localPC + ds::kPCControlRot);
    return ue5::TeleportActorNative(ws.localChar, dst, rot, true);
}

inline bool BlinkCrosshairMT(const WorldSnap& ws) {
    if (!ws.localChar || !ue5::IsLiveUObject(ws.localChar) || !ws.world) return false;
    ue5::CamView cam{};
    if (!g_cam.Read(cam) || !cam.valid) return false;
    double maxCm = (double)std::max(10.f, std::min(200.f, C.blinkMaxDist)) * 100.0;
    ue5::Vec3 start = cam.loc + cam.forward * 45.0;
    ue5::Vec3 end   = cam.loc + cam.forward * maxCm;
    ue5::Vec3 hitPt{}, hitNorm{};
    ue5::Vec3 dst{};
    if (ue5::LineTraceSingleNative(ws.world, start, end, ws.localChar, hitPt, hitNorm)) {
        // Step off impacted surface along normal + lift to capsule half-height so player never clips into floors/walls
        double nLen = hitNorm.Length();
        if (nLen > 0.1) hitNorm = hitNorm * (1.0 / nLen);
        else hitNorm = { 0.0, 0.0, 1.0 };
        dst = hitPt + hitNorm * 58.0;
        if (hitNorm.z > 0.5) dst.z = hitPt.z + 92.0;
    } else {
        dst = end;
    }
    return TeleportLocalPlayerMT(ws, dst);
}

inline bool TeleportNearestSpotMT(const WorldSnap& ws, int spotKind) {
    // 0=Gunsmith, 1=Unlooted Stash, 2=AirCrate, 3=BlackMarket, 4=Generator
    if (!ws.localChar || !ue5::IsLiveUObject(ws.localChar)) return false;
    ue5::Vec3 pPos{};
    if (!ue5::GetActorLocation(ws.localChar, pPos)) return false;

    double bestDist = 1e18;
    ue5::Vec3 bestPos{};
    bool found = false;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        if (spotKind == 3) {
            for (const auto& s : g_weaponSpotSnap) {
                if (s.kind != WSK_MARKET) continue;
                double d = (s.pos - pPos).Length();
                if (d < bestDist) { bestDist = d; bestPos = s.pos; found = true; }
            }
        } else {
            PropSpotKind want = (spotKind == 0) ? PSK_GUNSMITH : (spotKind == 1 ? PSK_CACHE : (spotKind == 2 ? PSK_AIRCRATE : PSK_GEN));
            for (const auto& s : g_propSpotSnap) {
                if (s.kind != want) continue;
                if (spotKind == 1 && s.bLooted) continue;
                double d = (s.pos - pPos).Length();
                if (d < bestDist) { bestDist = d; bestPos = s.pos; found = true; }
            }
        }
    }
    if (!found) return false;
    return TeleportLocalPlayerMT(ws, { bestPos.x, bestPos.y, bestPos.z + 115.0 });
}

// ---- v1.8 Co-op Squad Buffs & Host Room Guard State / Helpers (Game Thread) ----
struct FrozenPlayerState {
    ue5::Vec3 anchorPos{};
    float     origWalkSpeed = 0.f;
    bool      savedSpeed = false;
};

inline std::mutex g_coopGuardMtx;
inline std::unordered_map<uintptr_t, FrozenPlayerState> g_frozenPlayers;
inline std::unordered_map<uintptr_t, ue5::Vec3>         g_safeGroundPos;
inline std::unordered_map<uintptr_t, ULONGLONG>         g_antiFlyLastTick;
inline std::unordered_map<uintptr_t, uintptr_t>         g_playerMetaCache;
inline std::atomic<int>                                 g_antiFlyBlockedCnt{0};
inline std::atomic<int>                                 g_antiCrashCulledCnt{0};

inline bool IsPlayerFrozen(uintptr_t ps) {
    if (!ps) return false;
    std::lock_guard<std::mutex> lk(g_coopGuardMtx);
    return g_frozenPlayers.find(ps) != g_frozenPlayers.end();
}

inline int FrozenPlayerCount() {
    std::lock_guard<std::mutex> lk(g_coopGuardMtx);
    return (int)g_frozenPlayers.size();
}

// Locate ANY player's ZPlayerMetaComponent (Outer == targetPS) lazily via GObjects
inline uintptr_t FindPlayerMetaMT(const WorldSnap& ws, uintptr_t targetPS) {
    if (!targetPS || !ue5::IsLiveUObject(targetPS) || !GCls.clsZPlayerMeta) return 0;
    if (targetPS == ws.localPS && ue5::IsLiveUObject(ws.localMeta)) return ws.localMeta;
    {
        auto it = g_playerMetaCache.find(targetPS);
        if (it != g_playerMetaCache.end() && ue5::IsLiveUObject(it->second) &&
            ue5::SafeRead<uintptr_t>(it->second + ds::kUObjOuterOff) == targetPS) {
            return it->second;
        }
    }
    uintptr_t chunks = ue5::SafeRead<uintptr_t>(ue5::g_base + ds::kRvaGObjects);
    int32_t numEl = ue5::SafeRead<int32_t>(ue5::g_base + ds::kRvaGObjects + ds::kGObjectsNumElemsOff);
    int32_t numCh = ue5::SafeRead<int32_t>(ue5::g_base + ds::kRvaGObjects + ds::kGObjectsNumChunksOff);
    if (!chunks || numEl <= 0 || numCh <= 0 || numCh > 128) return 0;
    for (int ci = 0; ci < numCh; ++ci) {
        uintptr_t ch = ue5::SafeRead<uintptr_t>(chunks + (uintptr_t)ci * 8);
        if (!ue5::CanRead(ch, 24)) continue;
        int cnt = std::min(65536, numEl - ci * 65536);
        for (int i = 0; i < cnt; ++i) {
            uintptr_t u = ue5::SafeRead<uintptr_t>(ch + (uintptr_t)i * ds::kFUObjectItemStride + ds::kFUObjectItemObjOff);
            if (!u) continue;
            if (ue5::SafeRead<uintptr_t>(u + ds::kUObjOuterOff) != targetPS) continue;
            if (ue5::GetObjClass(u) == GCls.clsZPlayerMeta) {
                if (g_playerMetaCache.size() > 32) g_playerMetaCache.clear();
                g_playerMetaCache[targetPS] = u;
                return u;
            }
        }
    }
    return 0;
}

inline bool RevivePlayerMT(uintptr_t ps) {
    if (!ps || !ue5::IsLiveUObject(ps)) return false;
    ue5::SafeWrite<uint8_t>(ps + ds::kPSDowned, 0);
    ue5::SafeWrite<float>(ps + ds::kPSHealth01, 1.f);
    if (ue5::g_base && ue5::SafeRead<uint8_t>(ps + ds::kActorRole) == 3) {
        using SetHp01Fn = void(__fastcall*)(void*, float);
        ((SetHp01Fn)(ue5::g_base + ds::kRvaZPSSetHealth01))((void*)ps, 1.f);
    }
    return true;
}

inline bool RefillPlayerArsenalMT(uintptr_t ps, uintptr_t pawn) {
    bool did = false;
    if (!pawn && ps && ue5::IsLiveUObject(ps)) {
        pawn = ue5::SafeRead<uintptr_t>(ps + ds::kPSPawnPrivate);
    }
    if (pawn && ue5::IsLiveUObject(pawn)) {
        RefillAmmoMT(pawn, true, true);
        did = true;
    }
    if (ps && ue5::IsLiveUObject(ps) && ue5::g_base) {
        using GetKitFn = void*(__fastcall*)(void*);
        uintptr_t kit = (uintptr_t)((GetKitFn)(ue5::g_base + ds::kRvaArsenalGetOrCreate))((void*)ps);
        if (ue5::IsLiveUObject(kit) && ue5::CanRead(kit, ds::kArsenalMaxGrenades + 4)) {
            int32_t cur = ue5::SafeRead<int32_t>(kit + ds::kArsenalGrenades);
            int32_t mx  = ue5::SafeRead<int32_t>(kit + ds::kArsenalMaxGrenades);
            if (mx <= 0) mx = 4;
            if (cur < mx) {
                using AddGrenFn = int32_t(__fastcall*)(void*, int32_t);
                ((AddGrenFn)(ue5::g_base + ds::kRvaArsenalAddGrenades))((void*)kit, mx - cur);
            }
            did = true;
        }
    }
    return did;
}

inline bool GiveWeaponToPlayerMT(uintptr_t ps, uintptr_t wepDef) {
    if (!ps || !wepDef || !ue5::IsLiveUObject(ps) || !ue5::IsLiveUObject(wepDef)) return false;
    uintptr_t pawn = ue5::SafeRead<uintptr_t>(ps + ds::kPSPawnPrivate);
    if (!ue5::IsLiveUObject(pawn)) return false;
    uintptr_t wc = ue5::SafeRead<uintptr_t>(pawn + ds::kCharWeaponComp);
    if (!ue5::IsLiveUObject(wc)) return false;
    return ue5::WeaponGiveDefNative(wc, wepDef) >= 0;
}

inline int ToggleFreezePlayerMT(const WorldSnap& ws, uintptr_t ps) {
    // Returns: 1 = frozen, 0 = unfrozen, -1 = failed / refused (local player)
    if (!ws.isHost || !ps || ps == ws.localPS || !ue5::IsLiveUObject(ps)) return -1;
    std::lock_guard<std::mutex> lk(g_coopGuardMtx);
    auto it = g_frozenPlayers.find(ps);
    if (it != g_frozenPlayers.end()) {
        if (it->second.savedSpeed) {
            uintptr_t pawn = ue5::SafeRead<uintptr_t>(ps + ds::kPSPawnPrivate);
            uintptr_t mv   = ue5::IsLiveUObject(pawn) ? ue5::SafeRead<uintptr_t>(pawn + ds::kCharMovement) : 0;
            if (ue5::IsLiveUObject(mv) && ue5::CanRead(mv, ds::kMoveMaxWalkSpeed + 4)) {
                ue5::SafeWrite<float>(mv + ds::kMoveMaxWalkSpeed, it->second.origWalkSpeed);
            }
        }
        g_frozenPlayers.erase(it);
        return 0;
    }
    uintptr_t pawn = ue5::SafeRead<uintptr_t>(ps + ds::kPSPawnPrivate);
    if (!ue5::IsLiveUObject(pawn)) return -1;
    FrozenPlayerState st{};
    if (!ue5::GetActorLocation(pawn, st.anchorPos)) return -1;
    uintptr_t mv = ue5::SafeRead<uintptr_t>(pawn + ds::kCharMovement);
    if (ue5::IsLiveUObject(mv) && ue5::CanRead(mv, ds::kMoveMaxWalkSpeed + 4)) {
        float cur = ue5::SafeRead<float>(mv + ds::kMoveMaxWalkSpeed);
        if (std::isfinite(cur) && cur > 10.f) {
            st.origWalkSpeed = cur;
            st.savedSpeed = true;
            ue5::SafeWrite<float>(mv + ds::kMoveMaxWalkSpeed, 0.f);
        }
    }
    g_frozenPlayers[ps] = st;
    return 1;
}

inline void UnfreezeAllPlayersMT() {
    std::lock_guard<std::mutex> lk(g_coopGuardMtx);
    for (const auto& kv : g_frozenPlayers) {
        if (!kv.second.savedSpeed || !ue5::IsLiveUObject(kv.first)) continue;
        uintptr_t pawn = ue5::SafeRead<uintptr_t>(kv.first + ds::kPSPawnPrivate);
        uintptr_t mv   = ue5::IsLiveUObject(pawn) ? ue5::SafeRead<uintptr_t>(pawn + ds::kCharMovement) : 0;
        if (ue5::IsLiveUObject(mv) && ue5::CanRead(mv, ds::kMoveMaxWalkSpeed + 4)) {
            ue5::SafeWrite<float>(mv + ds::kMoveMaxWalkSpeed, kv.second.origWalkSpeed);
        }
    }
    g_frozenPlayers.clear();
}

inline bool KickPlayerMT(const WorldSnap& ws, uintptr_t targetPS) {
    if (!ws.isHost || !targetPS || targetPS == ws.localPS || !ue5::IsLiveUObject(targetPS)) return false;
    uintptr_t pc = ue5::SafeRead<uintptr_t>(targetPS + ds::kActorOwner);
    if (!pc || pc == ws.localPC || !ue5::IsLiveUObject(pc)) return false;
    uintptr_t conn = ue5::GetPCNetConnectionNative(pc);
    if (!conn || !ue5::IsLiveUObject(conn)) return false;
    // Remove from frozen list before disconnecting
    {
        std::lock_guard<std::mutex> lk(g_coopGuardMtx);
        g_frozenPlayers.erase(targetPS);
        g_safeGroundPos.erase(targetPS);
        g_antiFlyLastTick.erase(targetPS);
    }
    return ue5::CloseNetConnectionNative(conn);
}

inline void ApplyCoopAndHostGuardMT(const WorldSnap& ws, bool forceRestore = false) {
    if (forceRestore) {
        UnfreezeAllPlayersMT();
        std::lock_guard<std::mutex> lk(g_coopGuardMtx);
        g_safeGroundPos.clear();
        g_antiFlyLastTick.clear();
        g_playerMetaCache.clear();
        return;
    }
    if (!ws.isHost || !ws.inMatch) return;

    ULONGLONG now = GetTickCount64();

    // 1) Auto-Revive Downed Teammates
    if (C.coopAutoRevive) {
        for (const auto& p : ws.players) {
            if (!p.ps || !ue5::IsLiveUObject(p.ps)) continue;
            bool downed = ue5::SafeRead<uint8_t>(p.ps + ds::kPSDowned) != 0;
            float hp01  = ue5::SafeRead<float>(p.ps + ds::kPSHealth01);
            if (downed || hp01 <= 0.02f) RevivePlayerMT(p.ps);
        }
    }

    // 2) Continuous Squad Infinite Ammo & Grenades (throttled ~250ms)
    static ULONGLONG s_lastSquadAmmo = 0;
    if (C.coopAllInfAmmo && now - s_lastSquadAmmo >= 250) {
        s_lastSquadAmmo = now;
        for (const auto& p : ws.players) {
            if (!p.ps || !ue5::IsLiveUObject(p.ps)) continue;
            RefillPlayerArsenalMT(p.ps, p.pawn);
        }
    }

    // 3) Enforce Frozen Remote Players (pin location + zero walk speed)
    {
        std::lock_guard<std::mutex> lk(g_coopGuardMtx);
        for (auto it = g_frozenPlayers.begin(); it != g_frozenPlayers.end(); ) {
            uintptr_t ps = it->first;
            if (!ue5::IsLiveUObject(ps)) { it = g_frozenPlayers.erase(it); continue; }
            uintptr_t pawn = ue5::SafeRead<uintptr_t>(ps + ds::kPSPawnPrivate);
            if (ue5::IsLiveUObject(pawn)) {
                ue5::Vec3 cur{};
                if (ue5::GetActorLocation(pawn, cur) && (cur - it->second.anchorPos).Length() > 15.0) {
                    ue5::Rotator zrot{ 0.0, 0.0, 0.0 };
                    ue5::TeleportActorNative(pawn, it->second.anchorPos, zrot, true);
                }
                uintptr_t mv = ue5::SafeRead<uintptr_t>(pawn + ds::kCharMovement);
                if (ue5::IsLiveUObject(mv) && ue5::CanRead(mv, ds::kMoveMaxWalkSpeed + 4)) {
                    ue5::SafeWrite<float>(mv + ds::kMoveMaxWalkSpeed, 0.f);
                }
            }
            ++it;
        }
    }

    // 4) Host Anti-Fly & Abnormal Speed Guard for Remote Clients
    if (C.hostAntiFly) {
        std::lock_guard<std::mutex> lk(g_coopGuardMtx);
        for (auto it = g_safeGroundPos.begin(); it != g_safeGroundPos.end(); ) {
            if (!ue5::IsLiveUObject(it->first)) {
                g_antiFlyLastTick.erase(it->first);
                it = g_safeGroundPos.erase(it);
            } else {
                ++it;
            }
        }
        for (const auto& p : ws.players) {
            if (p.isLocal || !p.ps || !p.pawn || !ue5::IsLiveUObject(p.pawn)) continue;
            if (g_frozenPlayers.find(p.ps) != g_frozenPlayers.end()) continue;
            uintptr_t mv = ue5::SafeRead<uintptr_t>(p.pawn + ds::kCharMovement);
            if (!ue5::IsLiveUObject(mv) || !ue5::CanRead(mv, ds::kMoveMode + 4)) continue;
            uint8_t mode = ue5::SafeRead<uint8_t>(mv + ds::kMoveMode);
            ue5::Vec3 vel = ue5::SafeRead<ue5::Vec3>(mv + ds::kMoveVelocity);
            double horizSpd = std::sqrt(vel.x * vel.x + vel.y * vel.y);
            ue5::Vec3 curPos{};
            if (!ue5::GetActorLocation(p.pawn, curPos)) continue;

            if (mode == 5 || (std::isfinite(horizSpd) && horizSpd > 2200.0)) {
                ue5::SetMovementModeNative(mv, 1, 0); // Force back to MOVE_Walking
                auto sit = g_safeGroundPos.find(p.ps);
                if (sit != g_safeGroundPos.end()) {
                    ue5::Rotator zrot{ 0.0, 0.0, 0.0 };
                    ue5::TeleportActorNative(p.pawn, sit->second, zrot, true);
                }
                ULONGLONG& lastCntTick = g_antiFlyLastTick[p.ps];
                if (now - lastCntTick >= 1000) {
                    lastCntTick = now;
                    g_antiFlyBlockedCnt.fetch_add(1, std::memory_order_relaxed);
                }
            } else if (mode == 1 && std::isfinite(horizSpd) && horizSpd < 1500.0) {
                g_safeGroundPos[p.ps] = curPos;
            }
        }
    }

    // 5) Host Anti-Crash Entity Cap (throttled ~350ms, culls excess farthest standard enemies above hostMaxEnemies)
    static ULONGLONG s_lastAntiCrash = 0;
    if (C.hostAntiCrash && ue5::g_base && now - s_lastAntiCrash >= 350) {
        s_lastAntiCrash = now;
        int cap = std::max(40, std::min(250, C.hostMaxEnemies));
        std::vector<std::pair<float, uintptr_t>> stdEnemies;
        {
            std::lock_guard<std::mutex> lk(g_snapMtx);
            for (const auto& e : g_enemySnap) {
                if (!e.isBoss) stdEnemies.push_back({ e.distM, e.actor });
            }
        }
        if ((int)stdEnemies.size() > cap) {
            std::sort(stdEnemies.begin(), stdEnemies.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
            using ForcedDeathFn = void(__fastcall*)(void*, void*);
            auto killFn = (ForcedDeathFn)(ue5::g_base + ds::kRvaZEnemyForcedDeath);
            int excess = std::min(24, (int)stdEnemies.size() - cap);
            int culled = 0;
            for (int i = 0; i < excess; ++i) {
                uintptr_t e = stdEnemies[i].second;
                if (!ue5::IsLiveUObject(e)) continue;
                if (ue5::SafeRead<uint8_t>(e + ds::kEnemyLifeState) == 0) {
                    killFn((void*)e, nullptr);
                    ++culled;
                }
            }
            if (culled > 0) g_antiCrashCulledCnt.fetch_add(culled, std::memory_order_relaxed);
        }
    }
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
                uint8_t rid = ds_i18n::kFieldUpgrades[GetTickCount() % ds_i18n::kFieldUpgradeCount].id;
                if (ApplyFieldUpgradeMT(ws.localMeta, rid)) {
                    ShowToast(T(L"已随机获取战地升级", L"已隨機獲得戰地升級", L"Random Field Upgrade applied"));
                }
                break;
            }
            case JOB_ALL_UPGRADES:
                for (int i = 0; i < ds_i18n::kFieldUpgradeCount; ++i) ApplyFieldUpgradeMT(ws.localMeta, ds_i18n::kFieldUpgrades[i].id);
                ShowToast(T(L"全部 40 项战地升级已发放", L"全部 40 項戰地升級已發放", L"All 40 Field Upgrades granted"));
                break;
            case JOB_TRIGGER_DRAFT:
                TriggerDraftMT(ws.localMeta, ws.round > 0 ? ws.round : 1);
                ShowToast(T(L"已触发战地升级抽选", L"已觸發戰地升級抽選", L"Field Upgrade draft triggered"));
                break;
            case JOB_GIVE_WEAPON: {
                bool gave = false;
                // Prefer direct native ZWeaponComponent::GiveWeapon (bypasses ZCheatComponent host guard completely!)
                if (ws.localChar && ue5::IsLiveUObject(ws.localChar) && job.argName.compIdx > 0) {
                    uintptr_t wc = ue5::SafeRead<uintptr_t>(ws.localChar + ds::kCharWeaponComp);
                    uintptr_t matchDef = 0;
                    {
                        std::lock_guard<std::mutex> lk(g_snapMtx);
                        for (const auto& d : g_armoryDefs) {
                            if (d.id.compIdx == job.argName.compIdx && d.asset) { matchDef = d.asset; break; }
                        }
                    }
                    if (wc && matchDef && ue5::IsLiveUObject(matchDef)) {
                        int32_t slot = ue5::WeaponGiveDefNative(wc, matchDef);
                        if (slot >= 0) {
                            ue5::WeaponSelectSlotNative(wc, (uint8_t)slot);
                            InvalidateWeaponRuntimeMT(wc);
                            gave = true;
                        }
                    }
                }
                if (!gave && ws.localCheat && ue5::IsLiveUObject(ws.localCheat) && job.argName.compIdx > 0) {
                    using GiveFn = void(__fastcall*)(void*, ue5::FName, int32_t);
                    ScopedDevFlag guard;
                    ((GiveFn)(ue5::g_base + ds::kRvaZCheatGive))((void*)ws.localCheat, job.argName, 0);
                    gave = true;
                }
                if (gave) ShowToast(T(L"枪械已发放至装备栏", L"槍械已發放至裝備欄", L"Weapon granted"));
                break;
            }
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
                RevivePlayerMT(ws.localPS);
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
            case JOB_TP_TO_POS:
                if (TeleportLocalPlayerMT(ws, job.argVec)) {
                    ShowToast(T(L"已传送至目标位置", L"已傳送至目標位置", L"Teleported to destination"));
                }
                break;
            case JOB_TP_NEAREST_SPOT:
                if (TeleportNearestSpotMT(ws, job.argI)) {
                    ShowToast(T(L"已传送至最近目标点位", L"已傳送至最近目標點位", L"Teleported to nearest spot"));
                } else {
                    ShowToast(T(L"当前场景未检测到该类点位", L"目前場景未偵測到該類點位", L"No matching spot found in scene"));
                }
                break;
            case JOB_BLINK_CROSSHAIR:
                if (BlinkCrosshairMT(ws)) {
                    ShowToast(T(L"已闪现至准星位置", L"已閃現至準星位置", L"Blinked to crosshair"), 1400);
                }
                break;
            case JOB_SAVE_BOOKMARK: {
                int slot = std::max(0, std::min(3, job.argI));
                ue5::Vec3 pPos{};
                if (ws.localChar && ue5::GetActorLocation(ws.localChar, pPos)) {
                    ue5::Rotator rot{};
                    if (ws.localPC && ue5::CanRead(ws.localPC, ds::kPCControlRot + 24))
                        rot = ue5::SafeRead<ue5::Rotator>(ws.localPC + ds::kPCControlRot);
                    std::lock_guard<std::mutex> lk(g_bmMtx);
                    g_bookmarks[slot] = { true, pPos, rot };
                    g_activeBookmark = slot;
                    ShowToast(T(L"坐标书签已保存", L"座標書籤已儲存", L"Bookmark saved"));
                }
                break;
            }
            case JOB_TP_BOOKMARK: {
                int slot = std::max(0, std::min(3, job.argI));
                TeleportBookmark bm{};
                { std::lock_guard<std::mutex> lk(g_bmMtx); bm = g_bookmarks[slot]; }
                if (bm.valid && TeleportLocalPlayerMT(ws, bm.pos, &bm.rot)) {
                    ShowToast(T(L"已传送回保存的书签点", L"已傳送回儲存的書籤點", L"Teleported to bookmark"));
                } else {
                    ShowToast(T(L"该书签位为空", L"該書籤位為空", L"Bookmark slot is empty"));
                }
                break;
            }
            case JOB_COOP_REVIVE_PLAYER:
                if (RevivePlayerMT(job.argPtr)) {
                    ShowToast(T(L"已远程满血复活该队友", L"已遠端滿血復活該隊友", L"Teammate revived & healed"));
                }
                break;
            case JOB_COOP_GIVE_POINTS:
                if (job.argPtr && ue5::IsLiveUObject(job.argPtr)) {
                    int32_t cur = ue5::SafeRead<int32_t>(job.argPtr + ds::kPSPoints);
                    ue5::SafeWrite<int32_t>(job.argPtr + ds::kPSPoints, cur + job.argI);
                    ShowToast(T(L"已向该队友赠送点数", L"已向該隊友贈送點數", L"Points granted to teammate"));
                }
                break;
            case JOB_COOP_TP_TO_PLAYER:
                if (job.argPtr && ue5::IsLiveUObject(job.argPtr)) {
                    uintptr_t pawn = ue5::SafeRead<uintptr_t>(job.argPtr + ds::kPSPawnPrivate);
                    ue5::Vec3 tpos{};
                    if (ue5::IsLiveUObject(pawn) && ue5::GetActorLocation(pawn, tpos)) {
                        TeleportLocalPlayerMT(ws, { tpos.x + 80.0, tpos.y, tpos.z + 40.0 });
                        ShowToast(T(L"已传送至该队友身边", L"已傳送至該隊友身邊", L"Teleported to teammate"));
                    }
                }
                break;
            case JOB_COOP_PULL_PLAYER:
                if (job.argPtr && ue5::IsLiveUObject(job.argPtr)) {
                    uintptr_t pawn = ue5::SafeRead<uintptr_t>(job.argPtr + ds::kPSPawnPrivate);
                    ue5::Vec3 dst{};
                    if (ue5::IsLiveUObject(pawn) && ComputeFrontSpawnPos(ws, 160.0, 20.0, dst)) {
                        ue5::Rotator zrot{ 0.0, 0.0, 0.0 };
                        ue5::TeleportActorNative(pawn, dst, zrot, true);
                        ShowToast(T(L"已将该队友拉至前方", L"已將該隊友拉至前方", L"Pulled teammate to you"));
                    }
                }
                break;
            case JOB_COOP_REFILL_PLAYER:
                if (RefillPlayerArsenalMT(job.argPtr, 0)) {
                    ShowToast(T(L"已为该队友补满弹药与手雷", L"已為該隊友補滿彈藥與手雷", L"Teammate ammo & grenades refilled"));
                }
                break;
            case JOB_COOP_TOGGLE_FREEZE: {
                int res = ToggleFreezePlayerMT(ws, job.argPtr);
                if (res == 1)      ShowToast(T(L"已冻结该玩家行动", L"已凍結該玩家行動", L"Player frozen"));
                else if (res == 0) ShowToast(T(L"已解冻该玩家", L"已解凍該玩家", L"Player unfrozen"));
                else               ShowToast(T(L"无法冻结自己或非房主状态", L"無法凍結自己或非房主狀態", L"Cannot freeze self / requires Host"));
                break;
            }
            case JOB_COOP_UNFREEZE_ALL:
                UnfreezeAllPlayersMT();
                ShowToast(T(L"已解冻全部玩家", L"已解凍全部玩家", L"All players unfrozen"));
                break;
            case JOB_COOP_KICK_PLAYER:
                if (KickPlayerMT(ws, job.argPtr)) {
                    ShowToast(T(L"已将该客机踢出房间", L"已將該客機踢出房間", L"Player kicked from lobby"));
                } else {
                    ShowToast(T(L"踢出失败（仅房主可踢远程客机）", L"踢出失敗（僅房主可踢遠端客機）", L"Kick failed (Host & remote client only)"));
                }
                break;
            case JOB_COOP_REVIVE_ALL: {
                int cnt = 0;
                for (const auto& p : ws.players) { if (RevivePlayerMT(p.ps)) ++cnt; }
                ShowToast(cnt > 0 ? T(L"全队已满血复活", L"全隊已滿血復活", L"All squad members revived & healed")
                                  : T(L"当前无活跃玩家", L"目前無活躍玩家", L"No active players"));
                break;
            }
            case JOB_COOP_REFILL_ALL: {
                int cnt = 0;
                for (const auto& p : ws.players) { if (RefillPlayerArsenalMT(p.ps, p.pawn)) ++cnt; }
                ShowToast(cnt > 0 ? T(L"全队弹药与手雷已补满", L"全隊彈藥與手雷已補滿", L"Squad ammo & grenades refilled")
                                  : T(L"当前无活跃玩家", L"目前無活躍玩家", L"No active players"));
                break;
            }
            case JOB_COOP_POINTS_ALL: {
                int cnt = 0;
                for (const auto& p : ws.players) {
                    if (!p.ps || !ue5::IsLiveUObject(p.ps)) continue;
                    int32_t cur = ue5::SafeRead<int32_t>(p.ps + ds::kPSPoints);
                    ue5::SafeWrite<int32_t>(p.ps + ds::kPSPoints, cur + job.argI);
                    ++cnt;
                }
                ShowToast(cnt > 0 ? T(L"已向全队赠送点数", L"已向全隊贈送點數", L"Points granted to all players")
                                  : T(L"当前无活跃玩家", L"目前無活躍玩家", L"No active players"));
                break;
            }
            case JOB_COOP_GIVE_WEAPON_ONE: {
                uintptr_t def = 0;
                {
                    std::lock_guard<std::mutex> lk(g_snapMtx);
                    if (job.argI >= 0 && job.argI < (int)g_armoryDefs.size()) def = g_armoryDefs[job.argI].asset;
                }
                if (GiveWeaponToPlayerMT(job.argPtr, def)) {
                    ShowToast(T(L"已向该队友发放选定枪械", L"已向該隊友發放選定槍械", L"Weapon granted to teammate"));
                } else {
                    ShowToast(T(L"发放失败（需房主权限且队友已进场）", L"發放失敗（需房主權限且隊友已進場）", L"Weapon grant failed (Host / active pawn)"));
                }
                break;
            }
            case JOB_COOP_GIVE_WEAPON_ALL: {
                uintptr_t def = 0;
                {
                    std::lock_guard<std::mutex> lk(g_snapMtx);
                    if (job.argI >= 0 && job.argI < (int)g_armoryDefs.size()) def = g_armoryDefs[job.argI].asset;
                }
                int cnt = 0;
                if (def) {
                    for (const auto& p : ws.players) {
                        if (GiveWeaponToPlayerMT(p.ps, def)) ++cnt;
                    }
                }
                ShowToast(cnt > 0 ? T(L"已向全队发放选定枪械", L"已向全隊發放選定槍械", L"Weapon granted to entire squad")
                                  : T(L"发放失败（需房主权限）", L"發放失敗（需房主權限）", L"Squad weapon grant failed (Host only)"));
                break;
            }
            case JOB_COOP_GIVE_UPGRADE_ONE: {
                uintptr_t meta = FindPlayerMetaMT(ws, job.argPtr);
                if (meta && ApplyFieldUpgradeMT(meta, (uint8_t)job.argI)) {
                    ShowToast(T(L"已为该队友发放选定战地升级", L"已為該隊友發放選定戰地升級", L"Field Upgrade granted to teammate"));
                } else {
                    ShowToast(T(L"战地升级发放失败（未找到队友组件）", L"戰地升級發放失敗（未找到隊友組件）", L"Upgrade grant failed (meta not found)"));
                }
                break;
            }
            case JOB_COOP_GIVE_UPGRADE_ALL: {
                int cnt = 0;
                for (const auto& p : ws.players) {
                    uintptr_t meta = FindPlayerMetaMT(ws, p.ps);
                    if (meta && ApplyFieldUpgradeMT(meta, (uint8_t)job.argI)) ++cnt;
                }
                ShowToast(cnt > 0 ? T(L"已为全队发放选定战地升级", L"已為全隊發放選定戰地升級", L"Field Upgrade granted to entire squad")
                                  : T(L"战地升级发放失败（需房主权限）", L"戰地升級發放失敗（需房主權限）", L"Squad upgrade grant failed"));
                break;
            }
            case JOB_TP_PLAYERS_HERE: {
                ue5::Vec3 baseDst{};
                if (ComputeFrontSpawnPos(ws, 180.0, 20.0, baseDst)) {
                    int pulled = 0;
                    ue5::Rotator zrot{ 0.0, 0.0, 0.0 };
                    for (const auto& p : ws.players) {
                        if (p.isLocal || !p.pawn || !ue5::IsLiveUObject(p.pawn)) continue;
                        double ang = (double)pulled * 1.5707963;
                        ue5::Vec3 dst{ baseDst.x + std::cos(ang) * 90.0, baseDst.y + std::sin(ang) * 90.0, baseDst.z };
                        if (ue5::TeleportActorNative(p.pawn, dst, zrot, true)) ++pulled;
                    }
                    ShowToast(pulled > 0 ? T(L"已将全部队友拉至身边", L"已將全部隊友拉至身邊", L"Pulled all teammates here")
                                         : T(L"当前无可拉取的队友", L"目前無可拉取的隊友", L"No remote teammates found"));
                }
                break;
            }
            case JOB_GIVE_UPGRADE_MULTI: {
                uint8_t uid = (uint8_t)(job.argI & 0xFF);
                int cnt = std::max(1, std::min(20, (job.argI >> 8) & 0xFF));
                int applied = 0;
                for (int k = 0; k < cnt; ++k) {
                    if (ApplyFieldUpgradeMT(ws.localMeta, uid)) ++applied;
                }
                if (applied > 0) {
                    wchar_t tb[64];
                    swprintf(tb, 64, T(L"战地升级已叠加 +%d 层", L"戰地升級已疊加 +%d 層", L"Granted +%d upgrade stacks"), applied);
                    ShowToast(tb);
                }
                break;
            }
            case JOB_RESET_UPGRADES:
                if (ResetFieldUpgradesMT(ws.localMeta)) {
                    ShowToast(T(L"已清空全部局内战地升级（保留职业被动）", L"已清空全部局內戰地升級（保留職業被動）", L"All field upgrades cleared"));
                }
                break;
            case JOB_GUNSMITH_SET_MARK:
                if (GunsmithSetMarkMT(ws, job.argI)) {
                    ShowToast(job.argI == 0
                        ? T(L"当前武器枪匠 Mark 等级 +1", L"目前武器槍匠 Mark 等級 +1", L"Active weapon Mark +1")
                        : (job.argI == 1
                            ? T(L"当前武器已满级强化 (Mark V)", L"目前武器已滿級強化 (Mark V)", L"Active weapon upgraded to Mark V")
                            : T(L"全部随身武器已满级强化 (Mark V)", L"全部隨身武器已滿級強化 (Mark V)", L"All carried weapons upgraded to Mark V")));
                } else {
                    ShowToast(T(L"枪匠强化失败（请先装备武器）", L"槍匠強化失敗（請先裝備武器）", L"Gunsmith upgrade failed (equip a weapon first)"));
                }
                break;
            case JOB_GUNSMITH_OPEN_UI:
                if (GunsmithOpenRemoteMT(ws)) {
                    ShowToast(T(L"已远程呼出枪匠工作台", L"已遠端呼出槍匠工作台", L"Opened Gunsmith Bench UI"));
                } else {
                    ShowToast(T(L"未找到枪匠组件（请在对局内使用）", L"未找到槍匠組件（請在對局內使用）", L"Gunsmith component not ready"));
                }
                break;
            case JOB_WEAPON_SELECT_SLOT:
                if (ws.localChar && ue5::IsLiveUObject(ws.localChar)) {
                    uintptr_t wc = ue5::SafeRead<uintptr_t>(ws.localChar + ds::kCharWeaponComp);
                    if (wc && ue5::WeaponSelectSlotNative(wc, (uint8_t)job.argI)) {
                        ShowToast(T(L"已切换至指定武器槽位", L"已切換至指定武器槽位", L"Switched weapon slot"), 1200);
                    }
                }
                break;
            case JOB_RESTORE_ALL:
                ApplyWeaponTuningMT(ws.localChar, true);
                ApplyEnemyTuningMT(true);
                ApplyPlayerAndMoveMT(ws, 0.f, true);
                ApplySkillAndGrenadeMT(ws, true);
                ApplyTimeDilationMT(ws.world, true);
                ApplyCoopAndHostGuardMT(ws, true);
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

inline bool ShouldProtectPlayerState(void* ps) {
    if (!ps) return false;
    if (C.godMode && IsLocalPlayerStatePtr(ps)) return true;
    if (C.coopAllGod && ue5::CanRead((uintptr_t)ps, ds::kActorRole + 1) &&
        ue5::SafeRead<uint8_t>((uintptr_t)ps + ds::kActorRole) == 3) {
        return true;
    }
    return false;
}

inline thread_local bool t_inPSApplyDmg = false;

// ---- ZPlayerState::ApplyDamage Hook (0x54C5430, stealLen=9) — Bulletproof Local & All-Squad God Mode ----
inline ue5::InlineHook g_psApplyDamageHook;
using PSApplyDamageFn = void(__fastcall*)(void* self, float dmg01, void* a3, void* a4, void* a5, uint64_t a6);

inline void __fastcall HookPSApplyDamage(void* self, float dmg01, void* a3, void* a4, void* a5, uint64_t a6) {
    ue5::ScopedHookCall hookGuard(g_psApplyDamageHook);
    if (dmg01 > 0.f && ShouldProtectPlayerState(self)) return;
    bool prev = t_inPSApplyDmg;
    t_inPSApplyDmg = true;
    ((PSApplyDamageFn)g_psApplyDamageHook.tramp)(self, dmg01, a3, a4, a5, a6);
    t_inPSApplyDmg = prev;
}

inline bool InstallPSApplyDamageHook() {
    if (!ue5::g_base) return false;
    static const uint8_t kPro[8] = { 0xF3, 0x0F, 0x11, 0x4C, 0x24, 0x10, 0x53, 0x57 };
    return ue5::InstallInlineHook(g_psApplyDamageHook, ue5::g_base + ds::kRvaZPSApplyDamage, (void*)&HookPSApplyDamage, 8, kPro, sizeof(kPro));
}

// ---- ZPlayerState::SetHealth01 Hook (0x54C7890, stealLen=10) — Blocks ALL direct Boss/Hazard HP drops for Local & Squad! ----
inline ue5::InlineHook g_psSetHealth01Hook;
using PSSetHealth01Fn = void(__fastcall*)(void* self, float newHp01);

inline void __fastcall HookPSSetHealth01(void* self, float newHp01) {
    ue5::ScopedHookCall hookGuard(g_psSetHealth01Hook);
    if (!t_inPSApplyDmg && ShouldProtectPlayerState(self)) {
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
    ue5::ScopedHookCall hookGuard(g_moveMaxSpeedHook);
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
    static const uint8_t kPro[8] = { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x10, 0x57 };
    return ue5::InstallInlineHook(g_moveMaxSpeedHook, ue5::g_base + ds::kRvaZMoveGetMaxSpeed, (void*)&HookMoveGetMaxSpeed, 8, kPro, sizeof(kPro));
}

// ---- ZEnemyBodyVoxel::ApplyHit Hook (0x4144B70, stealLen=9) — True Enemy HP Multiplier & One-Hit Kill ----
// Scales incoming HitDesc->Power (+0x1A) BEFORE Body HP, per-part HP, AND voxel head/torso carving run!
inline ue5::InlineHook g_bodyApplyHitHook;
using BodyApplyHitFn = void(__fastcall*)(void* bodyState, void* hitDesc, void* partParams, void* outRes, uint8_t bSim);
inline std::mutex g_dmgFracMtx;
inline std::unordered_map<uintptr_t, double> g_dmgFrac;

inline void __fastcall HookBodyApplyHit(void* bodyState, void* hitDesc, void* partParams, void* outRes, uint8_t bSim) {
    ue5::ScopedHookCall hookGuard(g_bodyApplyHitHook);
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
    static const uint8_t kPro[8] = { 0x40, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56 };
    return ue5::InstallInlineHook(g_bodyApplyHitHook, ue5::g_base + ds::kRvaBodyApplyHit, (void*)&HookBodyApplyHit, 8, kPro, sizeof(kPro));
}

// ---- APlayerController::TickActor Hook (0x3CC5330, stealLen=9) — Runs EVEN While ESC Paused! ----
// Ensures Field Upgrades & all queued Game-Thread actions execute & update UI immediately without closing ESC!
inline ue5::InlineHook g_pcTickHook;
using PCTickActorFn = void(__fastcall*)(void* self, float dt, int32_t tickType, void* tickFunc);

inline void __fastcall HookPCTickActor(void* self, float dt, int32_t tickType, void* tickFunc) {
    ue5::ScopedHookCall hookGuard(g_pcTickHook);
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
            ApplyTimeDilationMT(ws.world, true);
            ApplyCoopAndHostGuardMT(ws, true);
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
inline void (*g_mtAimTickFn)(uintptr_t pc, float dt) = nullptr;
inline ue5::InlineHook g_charTickHook;
using CharTickFn = void(__fastcall*)(void* self, float dt);

inline void __fastcall HookZCharTick(void* self, float dt) {
    ue5::ScopedHookCall hookGuard(g_charTickHook);
    ((CharTickFn)g_charTickHook.tramp)(self, dt);

    // Run once per frame ONLY for the local player's ZCharacter
    WorldSnap ws;
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        ws = g_worldSnap;
    }
    if ((uintptr_t)self != ws.localChar) return;
    g_mtTickCount.fetch_add(1, std::memory_order_relaxed);

    // Reset per-match / per-pawn cached baselines cleanly when changing maps or respawning
    if (ws.world != g_lastWorldPtr) {
        g_lastWorldPtr = ws.world;
        g_lastCharPtr  = ws.localChar;
        g_enemyBase.clear();
        g_hasPlayerBase = false;
        g_baseMaxCarry  = -1;
        g_savedPoints   = -1;
        g_prevInfHealth = false;
        g_prevInfAmmo   = false;
        g_prevFly       = false;
        g_prevNoclip    = false;
        g_prevTP        = false;
        g_hasBaseCamLoc = false;
        g_baseCamFov    = -1.f;
        g_prevTimeActive = false;
        { std::lock_guard<std::mutex> lk(g_dmgFracMtx);   g_dmgFrac.clear(); }
        { std::lock_guard<std::mutex> lk(g_balMtx);       g_wepBalCache.clear(); }
        { std::lock_guard<std::mutex> lk(g_boundsMtx);    g_bossBoundsCache.clear(); }
        { std::lock_guard<std::mutex> lk(g_visMtx);       g_visCache.clear(); }
        { std::lock_guard<std::mutex> lk(g_velMtx);       g_velTrack.clear(); }
        {
            std::lock_guard<std::mutex> lk(g_coopGuardMtx);
            g_frozenPlayers.clear();
            g_safeGroundPos.clear();
            g_antiFlyLastTick.clear();
            g_playerMetaCache.clear();
        }
    } else if (ws.localChar != g_lastCharPtr) {
        g_lastCharPtr   = ws.localChar;
        g_hasPlayerBase = false;
        g_prevFly       = false;
        g_prevNoclip    = false;
        g_prevTP        = false;
        g_hasBaseCamLoc = false;
        g_baseCamFov    = -1.f;
    }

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
        ApplyTimeDilationMT(ws.world, true);
        ApplyCoopAndHostGuardMT(ws, true);
        g_unloadRestoreDone.store(true);
        return;
    }

    // Apply continuous gameplay state safely on Game Thread
    if (g_mtAimTickFn && ws.localPC) g_mtAimTickFn(ws.localPC, dt);
    if (C.infMag || C.infReserve) RefillAmmoMT(ws.localChar, C.infMag, C.infReserve);
    ApplyWeaponTuningMT(ws.localChar, false);
    ApplyPlayerAndMoveMT(ws, dt, false);
    ApplySkillAndGrenadeMT(ws, false);
    ApplyTimeDilationMT(ws.world, false);
    ApplyCoopAndHostGuardMT(ws, false);

    // Throttle enemy tuning, visibility LOS, vacuum, supply magnet, boss bounds refresh, projection calibration, and auto-clear
    static ULONGLONG s_lastEnemyTune = 0;
    static ULONGLONG s_lastAutoClear = 0;
    static ULONGLONG s_lastCalib = 0;
    static ULONGLONG s_lastVis = 0;
    static ULONGLONG s_lastVacuum = 0;
    static ULONGLONG s_lastMagnet = 0;
    ULONGLONG now = GetTickCount64();
    if (now - s_lastCalib >= 300) {
        s_lastCalib = now;
        if (ws.localPC && g_bw > 0 && g_bh > 0) CalibrateProjectionMT(ws.localPC, g_bw, g_bh);
        RefreshBossBoundsMT();
    }
    if (now - s_lastVis >= 65) {
        s_lastVis = now;
        if (ws.localPC) RefreshVisibilityMT(ws.localPC);
    }
    if (C.vacuumEnemies && now - s_lastVacuum >= 50) {
        s_lastVacuum = now;
        ApplyVacuumEnemiesMT(ws);
    }
    if (C.supplyMagnet && now - s_lastMagnet >= 120) {
        s_lastMagnet = now;
        ApplySupplyMagnetMT(ws);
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
    static const uint8_t kPro[9] = { 0x48, 0x8B, 0xC4, 0x55, 0x57, 0x48, 0x8D, 0x68, 0xA1 };
    return ue5::InstallInlineHook(g_charTickHook, ue5::g_base + ds::kRvaZCharTick, (void*)&HookZCharTick, 9, kPro, sizeof(kPro));
}

} // namespace ds_mod
