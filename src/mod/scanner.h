#pragma once
#include <mutex>
#include <string>
#include <vector>
#include <unordered_map>
#include <cmath>
#include "../ue5/ue5_core.h"
#include "config.h"

namespace ds_mod {

// ---- Cached UClass pointers (resolved once per session) ----
struct ClassCache {
    uintptr_t clsZEnemy = 0;
    uintptr_t clsZCharacter = 0;
    uintptr_t clsZPlayerController = 0;
    uintptr_t clsZPlayerState = 0;
    uintptr_t clsZGameState = 0;
    uintptr_t clsZWallBuy = 0;
    uintptr_t clsZGunDrop = 0;
    uintptr_t clsZSupplyCrate = 0;
    uintptr_t clsZBlackMarket = 0;
    uintptr_t clsZZombieVend = 0;
    uintptr_t clsZGunsmithBench = 0;
    uintptr_t clsZLootCache = 0;
    uintptr_t clsZAmmoStation = 0;
    uintptr_t clsZFieldAmmoCrate = 0;
    uintptr_t clsZAmmoCache = 0;
    uintptr_t clsZTonicStation = 0;
    uintptr_t clsZGenerator = 0;
    uintptr_t clsZAirCrate = 0;
    uintptr_t clsZSupplyDrop = 0;
    uintptr_t clsZWeaponDef = 0;
    uintptr_t clsMothAmmoDef = 0;
    uintptr_t clsZUpgradesAsset = 0;
    uintptr_t clsZPlayerMeta = 0;
    uintptr_t clsZCheat = 0;
    uintptr_t clsZClassAbility = 0;
    uintptr_t clsZArsenalKit = 0;
    uintptr_t clsZGunsmithComp = 0;
    uintptr_t clsZSectorDoor = 0;
    uintptr_t clsZAmalgam = 0;
    uintptr_t clsZCentipede = 0;
    uintptr_t clsZTurncoat = 0;
    uintptr_t clsZRudolpha = 0;
    uintptr_t clsZMesterStoor = 0;
    uintptr_t clsZMeatWagon = 0;
    uintptr_t clsZMuster = 0;
    uintptr_t clsZBloodSeed = 0;
    bool resolved = false;
};

inline ClassCache GCls;

inline void ResolveClassesOnce() {
    if (GCls.resolved || !ue5::g_base) return;
    GCls.clsZEnemy            = ue5::FindObjectByName("ZEnemy", "Class");
    GCls.clsZCharacter        = ue5::FindObjectByName("ZCharacter", "Class");
    GCls.clsZPlayerController = ue5::FindObjectByName("ZPlayerController", "Class");
    GCls.clsZPlayerState      = ue5::FindObjectByName("ZPlayerState", "Class");
    GCls.clsZGameState        = ue5::FindObjectByName("ZGameState", "Class");
    GCls.clsZWallBuy          = ue5::FindObjectByName("ZWallBuy", "Class");
    GCls.clsZGunDrop          = ue5::FindObjectByName("ZGunDrop", "Class");
    GCls.clsZSupplyCrate      = ue5::FindObjectByName("ZSupplyCrate", "Class");
    GCls.clsZBlackMarket      = ue5::FindObjectByName("ZBlackMarket", "Class");
    GCls.clsZZombieVend       = ue5::FindObjectByName("ZZombieVend", "Class");
    GCls.clsZGunsmithBench    = ue5::FindObjectByName("ZGunsmithBench", "Class");
    GCls.clsZLootCache        = ue5::FindObjectByName("ZLootCache", "Class");
    GCls.clsZAmmoStation      = ue5::FindObjectByName("ZAmmoStation", "Class");
    GCls.clsZFieldAmmoCrate   = ue5::FindObjectByName("ZFieldAmmoCrate", "Class");
    GCls.clsZAmmoCache        = ue5::FindObjectByName("ZAmmoCache", "Class");
    GCls.clsZTonicStation     = ue5::FindObjectByName("ZTonicStation", "Class");
    GCls.clsZGenerator        = ue5::FindObjectByName("ZGenerator", "Class");
    GCls.clsZAirCrate         = ue5::FindObjectByName("ZAirCrate", "Class");
    GCls.clsZSupplyDrop       = ue5::FindObjectByName("ZSupplyDrop", "Class");
    GCls.clsZWeaponDef        = ue5::FindObjectByName("ZWeaponDef", "Class");
    GCls.clsMothAmmoDef       = ue5::FindObjectByName("MothAmmoDef", "Class");
    GCls.clsZUpgradesAsset    = ue5::FindObjectByName("ZUpgradesAsset", "Class");
    GCls.clsZPlayerMeta       = ue5::FindObjectByName("ZPlayerMetaComponent", "Class");
    GCls.clsZCheat            = ue5::FindObjectByName("ZCheatComponent", "Class");
    GCls.clsZClassAbility     = ue5::FindObjectByName("ZClassAbilityComponent", "Class");
    GCls.clsZArsenalKit       = ue5::FindObjectByName("ZArsenalKit", "Class");
    GCls.clsZGunsmithComp     = ue5::FindObjectByName("ZGunsmithComponent", "Class");
    GCls.clsZSectorDoor       = ue5::FindObjectByName("ZSectorDoor", "Class");
    GCls.clsZAmalgam          = ue5::FindObjectByName("ZAmalgam", "Class");
    GCls.clsZCentipede        = ue5::FindObjectByName("ZCentipede", "Class");
    GCls.clsZTurncoat         = ue5::FindObjectByName("ZTurncoat", "Class");
    GCls.clsZRudolpha         = ue5::FindObjectByName("ZRudolpha", "Class");
    GCls.clsZMesterStoor      = ue5::FindObjectByName("ZMesterStoor", "Class");
    GCls.clsZMeatWagon        = ue5::FindObjectByName("ZMeatWagon", "Class");
    GCls.clsZMuster           = ue5::FindObjectByName("ZMuster", "Class");
    GCls.clsZBloodSeed        = ue5::FindObjectByName("ZBloodSeed", "Class");
    GCls.resolved = (GCls.clsZEnemy != 0 && GCls.clsZCharacter != 0);
}

inline bool IsBossActorClass(uintptr_t cls) {
    if (!cls) return false;
    return (GCls.clsZAmalgam && cls == GCls.clsZAmalgam) ||
           (GCls.clsZCentipede && cls == GCls.clsZCentipede) ||
           (GCls.clsZTurncoat && cls == GCls.clsZTurncoat) ||
           (GCls.clsZRudolpha && cls == GCls.clsZRudolpha) ||
           (GCls.clsZMesterStoor && cls == GCls.clsZMesterStoor) ||
           (GCls.clsZMeatWagon && cls == GCls.clsZMeatWagon) ||
           (GCls.clsZMuster && cls == GCls.clsZMuster) ||
           (GCls.clsZBloodSeed && cls == GCls.clsZBloodSeed);
}

// Per-boss live bounds cache (populated on Game Thread via native AActor::GetActorBounds!)
struct CachedBounds {
    ue5::Vec3 origin{};
    ue5::Vec3 extent{};
    bool valid = false;
};
inline std::mutex g_boundsMtx;
inline std::unordered_map<uintptr_t, CachedBounds> g_bossBoundsCache;

// Per-enemy live visibility cache (populated on Game Thread via native AController::LineOfSightTo!)
inline std::mutex g_visMtx;
inline std::unordered_map<uintptr_t, bool> g_visCache;

inline bool QueryActorVisible(uintptr_t actor) {
    if (!C.espVisCheck && !(C.aimEnabled && C.aimVisOnly) && !(C.btEnabled && C.btVisOnly)) return true;
    std::lock_guard<std::mutex> lk(g_visMtx);
    auto it = g_visCache.find(actor);
    return (it != g_visCache.end()) ? it->second : true;
}

// ---- Snapshot Data Structures (3 independent ESPs + Armory/Upgrades/World) ----
struct EnemySnap {
    uintptr_t actor = 0;
    ue5::Vec3 rootPos{};
    ue5::Vec3 velocity{};     // Live 3D velocity in cm/s (ZCrowdMovement::Velocity or EMA tracker for Bosses)
    ue5::Vec3 headPos{};      // Exact Part[1] world pos (tracks standing AND short-leg crawlers!)
    ue5::Vec3 chestPos{};     // Exact Part[10] world pos
    ue5::Vec3 pelvisPos{};    // Exact Part[0] world pos
    ue5::Vec3 parts[11]{};    // Live 11 EZBodyPart world positions (populated when espSkeleton is enabled)
    bool      partsValid[11]{};
    ue5::Vec3 boxCenter{};    // Live ZHitBoxComponent world center
    ue5::Vec3 boxExtent{};    // Live ZHitBoxComponent 3-axis half-extents
    ue5::Quat boxRot{};       // Live ZHitBoxComponent world rotation
    float     capsuleHH = 90.f;
    float     hp = 0.f;
    float     maxHp = 100.f;
    float     distM = 0.f;
    uint8_t   kind = 0;
    bool      isShortLeg = false; // true when CapsuleHalfHeight < 65cm (dismembered legs / crawler)
    bool      isBoss = false;
    bool      visible = true;
    std::wstring label;
};

enum WeaponSpotKind : uint8_t {
    WSK_WALLBUY = 0,
    WSK_GUNDROP = 1,
    WSK_CRATE   = 2,
    WSK_MARKET  = 3
};

struct WeaponSpotSnap {
    uintptr_t actor = 0;
    WeaponSpotKind kind = WSK_WALLBUY;
    ue5::Vec3 pos{};
    float distM = 0.f;
    int famIdx = ds_i18n::WF_SPECIAL;
    int price = 0;
    std::wstring name;
};

enum PropSpotKind : uint8_t {
    PSK_GUNSMITH   = 0,
    PSK_CACHE      = 1,
    PSK_GEN        = 2,
    PSK_AIRCRATE   = 3,
    PSK_AMMO       = 4, // subKind: 0=ZAmmoStation, 1=ZFieldAmmoCrate, 2=ZAmmoCache(Ammo), 3=ZAmmoCache(Grenades)
    PSK_TONIC      = 5, // ZTonicStation
    PSK_SUPPLYDROP = 6  // ZSupplyDrop (subKind = KindNet 0..6)
};

struct PropSpotSnap {
    uintptr_t actor = 0;
    PropSpotKind kind = PSK_CACHE;
    ue5::Vec3 pos{};
    float distM = 0.f;
    bool bWallCache = false;
    bool bLooted = false;
    uint8_t subKind = 0;
};

struct WeaponDefEntry {
    uintptr_t asset = 0;
    ue5::FName id{};
    std::string idStr;
    std::wstring dispName;
    int famIdx = ds_i18n::WF_SPECIAL;
    float damage = 0.f;
    float rpm = 0.f;
    int mag = 0;
    int reserve = 0;
    int price = 0;
    bool isTool = false;
};

struct PlayerEntry {
    uintptr_t ps = 0;
    uintptr_t pawn = 0;
    std::wstring name;
    int points = 0;
    float hp01 = 1.f;
    bool downed = false;
    bool isLocal = false;
    ue5::Vec3 pos{};
    float distM = 0.f;
    bool hasPos = false;
};

struct CarriedWeaponEntry {
    int slot = 0;
    std::wstring name;
    uint8_t mark = 0;
    bool active = false;
};

struct WorldSnap {
    uintptr_t world = 0;
    uintptr_t localPC = 0;
    uintptr_t localChar = 0;
    uintptr_t localPS = 0;
    uintptr_t localMeta = 0;
    uintptr_t localCheat = 0;
    uintptr_t localAbility = 0;
    uintptr_t localArsenal = 0;
    uintptr_t localGunsmith = 0;
    uintptr_t gameState = 0;
    bool      inMatch = false;
    bool      isHost = true;
    int       round = 0;
    int       enemiesLeft = 0;
    int       points = 0;
    float     hp = 0.f;
    float     maxHp = 100.f;
    int       grenades = 0;
    int       maxGrenades = 0;
    int       currentSlot = 0;
    int       maxCarry = 2;
    bool      fieldPower = false;
    int       upgradeStacks[ds_i18n::kMaxUpgradeId]{};
    std::vector<CarriedWeaponEntry> loadout;
    std::vector<PlayerEntry> players;
};

// Thread-safe snapshots
inline ue5::SeqCam g_cam;
inline std::mutex g_snapMtx;
inline WorldSnap g_worldSnap;
inline std::vector<EnemySnap>      g_enemySnap;
inline std::vector<WeaponSpotSnap> g_weaponSpotSnap;
inline std::vector<PropSpotSnap>   g_propSpotSnap;
inline std::vector<WeaponDefEntry> g_armoryDefs;
inline bool g_armoryLoaded = false;

// Read all 44 ZWeaponDef assets once from GObjects
inline void EnsureArmoryLoaded() {
    if (g_armoryLoaded || !GCls.clsZWeaponDef) return;
    std::vector<WeaponDefEntry> list;
    uintptr_t chunks = ue5::SafeRead<uintptr_t>(ue5::g_base + ds::kRvaGObjects);
    int32_t numEl = ue5::SafeRead<int32_t>(ue5::g_base + ds::kRvaGObjects + ds::kGObjectsNumElemsOff);
    int32_t numCh = ue5::SafeRead<int32_t>(ue5::g_base + ds::kRvaGObjects + ds::kGObjectsNumChunksOff);
    if (!chunks || numEl <= 0 || numCh <= 0 || numCh > 128) return;

    for (int ci = 0; ci < numCh; ++ci) {
        uintptr_t ch = ue5::SafeRead<uintptr_t>(chunks + (uintptr_t)ci * 8);
        if (!ue5::CanRead(ch, 24)) continue;
        int cnt = std::min(65536, numEl - ci * 65536);
        for (int i = 0; i < cnt; ++i) {
            uintptr_t u = ue5::SafeRead<uintptr_t>(ch + (uintptr_t)i * ds::kFUObjectItemStride + ds::kFUObjectItemObjOff);
            if (!u || !ue5::CanRead(u, ds::kWepDefIsTool + 4)) continue;
            if (ue5::GetObjClass(u) != GCls.clsZWeaponDef) continue;
            std::string on = ue5::GetObjName(u);
            if (on.rfind("Default__", 0) == 0) continue;

            WeaponDefEntry e{};
            e.asset    = u;
            e.id       = ue5::SafeRead<ue5::FName>(u + ds::kWepDefId);
            e.idStr    = ue5::GetFName(e.id.compIdx);
            e.dispName = ue5::ReadFTextW(u + ds::kWepDefDisplayName);
            if (e.dispName.empty()) e.dispName = ue5::Utf8ToWide(on);
            std::string fam = ue5::GetFName(ue5::SafeRead<int32_t>(u + ds::kWepDefFamily));
            e.famIdx   = ds_i18n::FamilyToIndex(fam.c_str());
            e.damage   = ue5::SafeRead<float>(u + ds::kWepDefDamage);
            e.rpm      = ue5::SafeRead<float>(u + ds::kWepDefRpm);
            e.mag      = ue5::SafeRead<int32_t>(u + ds::kWepDefMagSize);
            e.reserve  = ue5::SafeRead<int32_t>(u + ds::kWepDefReserveMax);
            e.price    = ue5::SafeRead<int32_t>(u + ds::kWepDefPrice);
            e.isTool   = ue5::SafeRead<uint8_t>(u + ds::kWepDefIsTool) != 0;
            list.push_back(std::move(e));
        }
    }
    std::sort(list.begin(), list.end(), [](const WeaponDefEntry& a, const WeaponDefEntry& b) {
        if (a.famIdx != b.famIdx) return a.famIdx < b.famIdx;
        return a.dispName < b.dispName;
    });
    if (!list.empty()) {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        g_armoryDefs = std::move(list);
        g_armoryLoaded = true;
    }
}

// Fast direct live camera read (called directly in RenderFrame & Aimbot for ZERO frame/movement lag!)
inline ue5::CamView ReadCameraLive(uintptr_t pc, int screenW, int screenH) {
    ue5::CamView inv{};
    inv.valid = false;
    if (!pc || !ue5::CanRead(pc, ds::kPCCameraManager + 8)) return inv;
    uintptr_t pcm = ue5::SafeRead<uintptr_t>(pc + ds::kPCCameraManager);
    if (!ue5::CanRead(pcm, ds::kCamCachePOV + 0x40)) return inv;
    ue5::Vec3 loc = ue5::SafeRead<ue5::Vec3>(pcm + ds::kCamCachePOV + 0x00);
    ue5::Rotator rot = ue5::SafeRead<ue5::Rotator>(pcm + ds::kCamCachePOV + 0x18);
    float fov = ue5::SafeRead<float>(pcm + ds::kCamCachePOV + 0x30);
    ue5::CamView v = ue5::BuildCamView(loc, rot, fov, screenW, screenH);
    g_cam.Publish(v);
    return v;
}

// High-resolution finite-difference velocity estimator (used for Bosses & fallback when CrowdMove vel is 0)
struct ActorVelSample {
    ue5::Vec3 pos{};
    ue5::Vec3 vel{};
    int64_t   qpc = 0;
};
inline std::mutex g_velMtx;
inline std::unordered_map<uintptr_t, ActorVelSample> g_velTrack;

inline double QpcInvFreq() {
    static double s_inv = []() {
        LARGE_INTEGER f{};
        QueryPerformanceFrequency(&f);
        return f.QuadPart > 0 ? (1.0 / (double)f.QuadPart) : (1.0 / 10000000.0);
    }();
    return s_inv;
}

inline ue5::Vec3 UpdateActorVelTrack(uintptr_t actor, const ue5::Vec3& pos, bool hasDirectVel, const ue5::Vec3& directVel) {
    LARGE_INTEGER li{};
    QueryPerformanceCounter(&li);
    int64_t now = li.QuadPart;
    std::lock_guard<std::mutex> lk(g_velMtx);
    if (g_velTrack.size() > 512) g_velTrack.clear();
    auto& st = g_velTrack[actor];
    if (st.qpc == 0) {
        st.pos = pos;
        st.vel = hasDirectVel ? directVel : ue5::Vec3{ 0.0, 0.0, 0.0 };
        st.qpc = now;
        return st.vel;
    }
    double dt = (double)(now - st.qpc) * QpcInvFreq();
    if (hasDirectVel) {
        st.pos = pos;
        st.vel = directVel;
        st.qpc = now;
        return directVel;
    }
    if (dt >= 0.004) {
        if (dt <= 0.25) {
            ue5::Vec3 dp = pos - st.pos;
            ue5::Vec3 rawV = dp * (1.0 / dt);
            double spd = rawV.Length();
            if (std::isfinite(spd) && spd <= 3500.0) {
                st.vel = st.vel * 0.50 + rawV * 0.50;
                if (st.vel.Length() < 8.0) st.vel = { 0.0, 0.0, 0.0 };
            } else {
                st.vel = { 0.0, 0.0, 0.0 };
            }
        } else {
            st.vel = { 0.0, 0.0, 0.0 };
        }
        st.pos = pos;
        st.qpc = now;
    }
    return st.vel;
}

// Live-refresh a single ZEnemy's world coordinates & scaled HitBox OBB (0.002ms per enemy!)
inline bool RefreshZEnemyLive(EnemySnap& es, const ue5::Vec3& refPos) {
    uintptr_t e = es.actor;
    if (!ue5::CanRead(e, ds::kEnemyHitCacheBase + 0x200)) return false;
    uint8_t life = ue5::SafeRead<uint8_t>(e + ds::kEnemyLifeState);
    if (life != 0 && life != 2) return false;
    if (ue5::SafeRead<uint8_t>(e + ds::kEnemyDeathMode) != 0) return false;
    int32_t curMhp = ue5::SafeRead<int32_t>(e + ds::kEnemyCurHP);
    if (curMhp <= 0) return false;

    ue5::Vec3 root{};
    if (!ue5::GetActorLocation(e, root)) return false;
    es.rootPos = root;
    es.distM = (float)((root - refPos).Length() * 0.01);
    int32_t maxMhp = ue5::SafeRead<int32_t>(e + ds::kEnemyMaxHP);
    if (maxMhp < curMhp) maxMhp = curMhp;
    // Scale displayed HP 1-to-1 with HookBodyApplyHit damage scaling!
    float effMul = (!C.oneHitKill && C.enemyHpMul > 0.01f) ? C.enemyHpMul : 1.f;
    es.hp = curMhp * 0.001f * effMul;
    es.maxHp = maxMhp * 0.001f * effMul;

    uintptr_t cap = ue5::SafeRead<uintptr_t>(e + ds::kEnemyCapsule);
    es.capsuleHH = ue5::CanRead(cap, ds::kCapsuleHalfHeight + 8)
                 ? ue5::SafeRead<float>(cap + ds::kCapsuleHalfHeight) : 90.f;
    es.isShortLeg = (es.capsuleHH > 5.f && es.capsuleHH < 65.f);

    // Live ZHitBoxComponent OBB WITH ComponentToWorld.Scale3D applied (fixes scaled Elites/Brutes/Wardens/Hounds!)
    uintptr_t hb = ue5::SafeRead<uintptr_t>(e + ds::kEnemyHitBox);
    if (ue5::CanRead(hb, ds::kBoxExtent + 24)) {
        es.boxRot    = ue5::SafeRead<ue5::Quat>(hb + ds::kSceneCompToWorld + 0x00);
        es.boxCenter = ue5::SafeRead<ue5::Vec3>(hb + ds::kSceneCompToWorld + 0x20);
        ue5::Vec3 sc = ue5::SafeRead<ue5::Vec3>(hb + ds::kSceneCompToWorld + 0x40);
        ue5::Vec3 ex = ue5::SafeRead<ue5::Vec3>(hb + ds::kBoxExtent);
        double sx = (std::isfinite(sc.x) && std::fabs(sc.x) > 0.05 && std::fabs(sc.x) < 20.0) ? std::fabs(sc.x) : 1.0;
        double sy = (std::isfinite(sc.y) && std::fabs(sc.y) > 0.05 && std::fabs(sc.y) < 20.0) ? std::fabs(sc.y) : 1.0;
        double sz = (std::isfinite(sc.z) && std::fabs(sc.z) > 0.05 && std::fabs(sc.z) < 20.0) ? std::fabs(sc.z) : 1.0;
        es.boxExtent = { ex.x * sx, ex.y * sy, ex.z * sz };
    }
    if (es.boxExtent.z < 5.0 || es.boxExtent.z > 500.0) {
        es.boxCenter = root;
        es.boxExtent = { 34.0, 34.0, (double)es.capsuleHH };
        es.boxRot    = { 0, 0, 0, 1 };
    }

    // Verified EZBodyPart order: 0=Torso, 1=Head, 10=Pelvis!
    // Prefer live hitbox cache (+0x84A0 + idx*0x60 + 0x20), fallback to Parts array (+0x22B0 + idx*0x100)
    auto readPart = [&](int idx, const ue5::Vec3& fallback) -> ue5::Vec3 {
        ue5::Vec3 p = ue5::SafeRead<ue5::Vec3>(e + ds::kEnemyHitCacheBase + (uintptr_t)idx * ds::kEnemyHitCacheStride + 0x20);
        bool ok = std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) &&
                  (p.x != 0.0 || p.y != 0.0 || p.z != 0.0) &&
                  (p - root).Length() <= 320.0;
        if (!ok) {
            p = ue5::SafeRead<ue5::Vec3>(e + ds::kEnemyPartsBase + (uintptr_t)idx * ds::kEnemyPartStride);
            ok = std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) &&
                 (p.x != 0.0 || p.y != 0.0 || p.z != 0.0) &&
                 (p - root).Length() <= 320.0;
        }
        return ok ? p : fallback;
    };
    ue5::Vec3 fbHead   = { es.boxCenter.x, es.boxCenter.y, es.boxCenter.z + es.boxExtent.z * 0.65 };
    ue5::Vec3 fbTorso  = { es.boxCenter.x, es.boxCenter.y, es.boxCenter.z + es.boxExtent.z * 0.12 };
    ue5::Vec3 fbPelvis = { es.boxCenter.x, es.boxCenter.y, es.boxCenter.z - es.boxExtent.z * 0.22 };
    es.headPos   = readPart(ds::kEnemyPartHead,   fbHead);
    es.chestPos  = readPart(ds::kEnemyPartTorso,  fbTorso);
    es.pelvisPos = readPart(ds::kEnemyPartPelvis, fbPelvis);

    if (C.espSkeleton) {
        for (int pi = 0; pi < 11; ++pi) {
            ue5::Vec3 p = ue5::SafeRead<ue5::Vec3>(e + ds::kEnemyHitCacheBase + (uintptr_t)pi * ds::kEnemyHitCacheStride + 0x20);
            bool ok = std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) &&
                      (p.x != 0.0 || p.y != 0.0 || p.z != 0.0) &&
                      (p - root).Length() <= 240.0;
            if (!ok) {
                p = ue5::SafeRead<ue5::Vec3>(e + ds::kEnemyPartsBase + (uintptr_t)pi * ds::kEnemyPartStride);
                ok = std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) &&
                     (p.x != 0.0 || p.y != 0.0 || p.z != 0.0) &&
                     (p - root).Length() <= 240.0;
            }
            es.parts[pi] = p;
            es.partsValid[pi] = ok;
        }
    }

    es.visible = QueryActorVisible(e);

    // Live 3D velocity: prefer zero-lag ZCrowdMovement::Velocity (+0xE0), fallback to EMA tracker
    ue5::Vec3 directVel{ 0.0, 0.0, 0.0 };
    bool hasDirectVel = false;
    uintptr_t cm = ue5::SafeRead<uintptr_t>(e + ds::kEnemyCrowdMove);
    if (ue5::CanRead(cm, ds::kMoveVelocity + 24)) {
        ue5::Vec3 v = ue5::SafeRead<ue5::Vec3>(cm + ds::kMoveVelocity);
        double spd = v.Length();
        if (std::isfinite(spd) && spd >= 5.0 && spd <= 3500.0) {
            directVel = v;
            hasDirectVel = true;
        }
    }
    es.velocity = UpdateActorVelTrack(e, root, hasDirectVel, directVel);
    return true;
}

// Helper: read a USceneComponent's world-space FBoxSphereBounds (+0x118) with strict sanity bounds
inline bool ReadSceneCompBoundsSafe(uintptr_t comp, const ue5::Vec3& refRoot, double maxDistFromRoot,
                                    ue5::Vec3& outMin, ue5::Vec3& outMax) {
    if (!ue5::CanRead(comp, ds::kSceneBounds + 56)) return false;
    ue5::Vec3 org = ue5::SafeRead<ue5::Vec3>(comp + ds::kSceneBounds + 0x00);
    ue5::Vec3 ext = ue5::SafeRead<ue5::Vec3>(comp + ds::kSceneBounds + 0x18);
    if (!std::isfinite(org.x) || !std::isfinite(org.y) || !std::isfinite(org.z)) return false;
    if (!std::isfinite(ext.x) || !std::isfinite(ext.y) || !std::isfinite(ext.z)) return false;
    if (ext.x < 0.0 || ext.y < 0.0 || ext.z < 0.0) return false;
    double maxE = std::max(ext.x, std::max(ext.y, ext.z));
    if (maxE < 4.0 || maxE > 380.0) return false;
    if ((org - refRoot).Length() > maxDistFromRoot) return false;
    outMin = { org.x - ext.x, org.y - ext.y, org.z - ext.z };
    outMax = { org.x + ext.x, org.y + ext.y, org.z + ext.z };
    return true;
}

// Live-refresh a Boss/Special actor via live visual mesh Bounds union (DmcRefs/WormCaps/Isms/Segments) + BodyBox fallback!
inline bool RefreshBossLive(EnemySnap& es, const ue5::Vec3& refPos) {
    uintptr_t e = es.actor;
    if (!ue5::CanRead(e, ds::kActorRootComp + 8)) return false;
    if ((ue5::SafeRead<uint8_t>(e + ds::kActorFlags60) & 0x80) != 0) return false;

    uintptr_t cls = ue5::GetObjClass(e);
    uint32_t boxOff = 0, arrOff1 = 0, arrOff2 = 0, hpOff = 0, deadOff = 0;
    bool arrMayBeActors = false;
    if (cls == GCls.clsZAmalgam)         { boxOff = ds::kAmalgamBodyBox;   arrOff1 = ds::kAmalgamDmcRefs;    hpOff = ds::kAmalgamHp255;   deadOff = ds::kAmalgamDead; }
    else if (cls == GCls.clsZMeatWagon)  { boxOff = ds::kMeatWagonBodyBox; arrOff1 = ds::kMeatWagonDmcRefs;  hpOff = ds::kMeatWagonHp255; deadOff = ds::kMeatWagonDead; }
    else if (cls == GCls.clsZCentipede)  { boxOff = ds::kCentipedeBox;     arrOff1 = ds::kCentipedeSegments; arrMayBeActors = true;       deadOff = ds::kCentipedeDead; }
    else if (cls == GCls.clsZTurncoat)   { boxOff = ds::kTurncoatBodyBox;  arrOff1 = ds::kTurncoatDmcRefs;   hpOff = ds::kTurncoatHp255;  deadOff = ds::kTurncoatDead; }
    else if (cls == GCls.clsZMuster)     { boxOff = ds::kMusterBodyBox;    arrOff1 = ds::kMusterDmcRefs;     hpOff = ds::kMusterHp255;    deadOff = ds::kMusterDead; }
    else if (cls == GCls.clsZBloodSeed)  { boxOff = ds::kBloodSeedBodyBox; arrOff1 = ds::kBloodSeedDmcRefs;  hpOff = ds::kBloodSeedHp255; deadOff = ds::kBloodSeedDead; }
    else if (cls == GCls.clsZRudolpha)   { boxOff = ds::kRudolphaBodyBox;  arrOff1 = ds::kRudolphaDmcRefs;   hpOff = ds::kRudolphaHp255;  deadOff = ds::kRudolphaDead; }
    else if (cls == GCls.clsZMesterStoor){ arrOff1 = ds::kMesterWormCaps;  arrOff2 = ds::kMesterIsms; }

    // Skip dead bosses strictly via bDead!
    if (deadOff && ue5::CanRead(e, deadOff + 1) && ue5::SafeRead<uint8_t>(e + deadOff) != 0) return false;

    // Read real Hp255 (0..255 -> 0..100%; do not drop live bosses whose Hp255 hasn't replicated yet)
    if (hpOff && ue5::CanRead(e, hpOff + 1)) {
        uint8_t hp255 = ue5::SafeRead<uint8_t>(e + hpOff);
        es.hp = (hp255 > 0) ? ((float)hp255 * (100.f / 255.f)) : 100.f;
        es.maxHp = 100.f;
    } else {
        es.hp = 100.f;
        es.maxHp = 100.f;
    }

    ue5::Vec3 root{};
    if (!ue5::GetActorLocation(e, root)) return false;
    ue5::Vec3 prevRoot = es.rootPos;
    es.rootPos = root;
    es.distM = (float)((root - refPos).Length() * 0.01);

    // 1) Preferred: union live world-space USceneComponent::Bounds (+0x118) of the Boss's own visual mesh components!
    // Wraps full height/width of ZMuster/ZTurncoat/ZRudolpha/ZMeatWagon/ZAmalgam/ZCentipede/ZMesterStoor
    // while strictly rejecting detached child limbs > 450cm away!
    bool gotBox = false;
    {
        ue5::Vec3 uMin{ 1e12, 1e12, 1e12 }, uMax{ -1e12, -1e12, -1e12 };
        int hits = 0;
        auto scanArr = [&](uint32_t arrOff) {
            if (!arrOff || !ue5::CanRead(e, arrOff + 12)) return;
            uintptr_t ptr = ue5::SafeRead<uintptr_t>(e + arrOff);
            int32_t cnt   = ue5::SafeRead<int32_t>(e + arrOff + 8);
            if (!ptr || cnt <= 0 || cnt > 128) return;
            int lim = std::min(cnt, 32);
            for (int i = 0; i < lim; ++i) {
                uintptr_t obj = ue5::SafeRead<uintptr_t>(ptr + (uintptr_t)i * 8);
                if (!obj || !ue5::IsLiveUObject(obj)) continue;
                uintptr_t comp = obj;
                if (arrMayBeActors && ue5::CanRead(obj, ds::kActorRootComp + 8)) {
                    uintptr_t rc = ue5::SafeRead<uintptr_t>(obj + ds::kActorRootComp);
                    if (rc && ue5::CanRead(rc, ds::kSceneBounds + 56)) comp = rc;
                }
                ue5::Vec3 cMin{}, cMax{};
                if (ReadSceneCompBoundsSafe(comp, root, 450.0, cMin, cMax)) {
                    if (cMin.x < uMin.x) uMin.x = cMin.x;
                    if (cMin.y < uMin.y) uMin.y = cMin.y;
                    if (cMin.z < uMin.z) uMin.z = cMin.z;
                    if (cMax.x > uMax.x) uMax.x = cMax.x;
                    if (cMax.y > uMax.y) uMax.y = cMax.y;
                    if (cMax.z > uMax.z) uMax.z = cMax.z;
                    ++hits;
                }
            }
        };
        scanArr(arrOff1);
        scanArr(arrOff2);
        if (hits > 0) {
            ue5::Vec3 c{ (uMin.x + uMax.x) * 0.5, (uMin.y + uMax.y) * 0.5, (uMin.z + uMax.z) * 0.5 };
            ue5::Vec3 ex{
                std::max(18.0, std::min(420.0, (uMax.x - uMin.x) * 0.5)),
                std::max(18.0, std::min(420.0, (uMax.y - uMin.y) * 0.5)),
                std::max(18.0, std::min(420.0, (uMax.z - uMin.z) * 0.5))
            };
            es.boxCenter = c;
            es.boxExtent = ex;
            es.boxRot    = { 0, 0, 0, 1 };
            es.headPos   = { c.x, c.y, c.z + ex.z * 0.45 };
            es.chestPos  = c;
            es.pelvisPos = { c.x, c.y, c.z - ex.z * 0.25 };
            gotBox = true;
        }
    }

    // 2) Fallback: Boss's own BodyBox world-space Bounds (+0x118) or scaled BoxExtent
    if (!gotBox && boxOff && ue5::CanRead(e, boxOff + 8)) {
        uintptr_t bx = ue5::SafeRead<uintptr_t>(e + boxOff);
        ue5::Vec3 cMin{}, cMax{};
        if (ReadSceneCompBoundsSafe(bx, root, 450.0, cMin, cMax)) {
            ue5::Vec3 c{ (cMin.x + cMax.x) * 0.5, (cMin.y + cMax.y) * 0.5, (cMin.z + cMax.z) * 0.5 };
            ue5::Vec3 ex{
                std::max(18.0, std::min(380.0, (cMax.x - cMin.x) * 0.5)),
                std::max(18.0, std::min(380.0, (cMax.y - cMin.y) * 0.5)),
                std::max(18.0, std::min(380.0, (cMax.z - cMin.z) * 0.5))
            };
            es.boxCenter = c;
            es.boxExtent = ex;
            es.boxRot    = { 0, 0, 0, 1 };
            es.headPos   = { c.x, c.y, c.z + ex.z * 0.45 };
            es.chestPos  = c;
            es.pelvisPos = { c.x, c.y, c.z - ex.z * 0.25 };
            gotBox = true;
        }
    }

    // 3) Final fallback: clamped Game-Thread GetActorBounds(true, ..., false) or safe default
    if (!gotBox) {
        CachedBounds cb{};
        {
            std::lock_guard<std::mutex> lk(g_boundsMtx);
            auto it = g_bossBoundsCache.find(e);
            if (it != g_bossBoundsCache.end()) cb = it->second;
        }
        if (cb.valid && cb.extent.x >= 5.0 && cb.extent.x <= 350.0 &&
            cb.extent.y >= 5.0 && cb.extent.y <= 350.0 &&
            cb.extent.z >= 5.0 && cb.extent.z <= 350.0) {
            ue5::Vec3 delta = root - prevRoot;
            if (delta.Length() > 400.0) delta = { 0, 0, 0 };
            es.boxCenter = cb.origin + delta;
            es.boxExtent = cb.extent;
            es.boxRot    = { 0, 0, 0, 1 };
            es.headPos   = { es.boxCenter.x, es.boxCenter.y, es.boxCenter.z + es.boxExtent.z * 0.45 };
            es.chestPos  = es.boxCenter;
            es.pelvisPos = { es.boxCenter.x, es.boxCenter.y, es.boxCenter.z - es.boxExtent.z * 0.25 };
        } else {
            es.boxCenter = root;
            es.boxExtent = { 60.0, 60.0, 65.0 };
            es.boxRot    = { 0, 0, 0, 1 };
            es.headPos   = { root.x, root.y, root.z + 30.0 };
            es.chestPos  = root;
            es.pelvisPos = { root.x, root.y, root.z - 15.0 };
        }
    }
    es.velocity = UpdateActorVelTrack(e, es.boxCenter, false, {});
    es.visible = QueryActorVisible(e);
    return true;
}

inline std::wstring EnemyKindLabel(uint8_t kind, bool isShortLeg) {
    switch (kind) {
        case 0: return (isShortLeg && C.espShortLegTag) ? T(L"感染者[短腿]", L"感染者[短腿]", L"Crawler") : T(L"感染者", L"感染者", L"Walker");
        case 1: return (isShortLeg && C.espShortLegTag) ? T(L"疾跑者[短腿]", L"疾跑者[短腿]", L"Runner[Crawl]") : T(L"疾跑者", L"疾跑者", L"Runner");
        case 2: return T(L"暴徒精英", L"暴徒精英", L"Brute");
        case 3: return T(L"吐酸精英", L"吐酸精英", L"Spitter");
        case 4: return T(L"爬行者[短腿]", L"爬行者[短腿]", L"Crawler");
        case 5: return T(L"典狱长 Boss", L"典獄長 Boss", L"Warden");
        case 6: return T(L"聚合怪 Boss", L"聚合怪 Boss", L"Amalgam");
        case 7: return T(L"鲁道夫 Boss", L"魯道夫 Boss", L"Rudolpha");
        case 8: return T(L"圣诞夫人", L"聖誕夫人", L"MrsClaus");
        case 9: return T(L"圣诞老人", L"聖誕老人", L"Santa");
        case 10: return T(L"猎犬", L"獵犬", L"Hound");
        case 11: return T(L"姜饼人", L"薑餅人", L"Gingerbread");
        case 12: return T(L"雪人 Boss", L"雪人 Boss", L"Snowman");
        default: return (isShortLeg && C.espShortLegTag) ? T(L"感染者[短腿]", L"感染者[短腿]", L"Crawler") : T(L"感染者", L"感染者", L"Infected");
    }
}

inline std::wstring BossClassLabel(uintptr_t cls, uintptr_t actor) {
    if (cls == GCls.clsZMeatWagon)   return T(L"运尸车 Boss", L"運屍車 Boss", L"Meat Wagon");
    if (cls == GCls.clsZAmalgam)     return T(L"聚合怪 Boss", L"聚合怪 Boss", L"Amalgam");
    if (cls == GCls.clsZCentipede)   return T(L"蜈蚣 Boss",   L"蜈蚣 Boss",   L"Centipede");
    if (cls == GCls.clsZTurncoat)    return T(L"叛变者精英",  L"叛變者精英",  L"Turncoat");
    if (cls == GCls.clsZMesterStoor) return T(L"巨蠕虫 Boss", L"巨蠕蟲 Boss", L"MesterStoor");
    if (cls == GCls.clsZMuster)      return T(L"集结者精英",  L"集結者精英",  L"Muster");
    if (cls == GCls.clsZRudolpha)    return T(L"鲁道夫 Boss", L"魯道夫 Boss", L"Rudolpha");
    if (cls == GCls.clsZBloodSeed)   return T(L"血种 Boss",   L"血種 Boss",   L"Blood Seed");
    return ue5::Utf8ToWide(ue5::GetClassName(actor));
}

// Refresh ALL live enemies right before ESP render / Aimbot so player movement has ZERO lag!
inline void RefreshEnemiesForFrame(std::vector<EnemySnap>& out, const ue5::Vec3& refPos) {
    {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        out = g_enemySnap;
    }
    size_t writeIdx = 0;
    for (size_t i = 0; i < out.size(); ++i) {
        bool alive = out[i].isBoss ? RefreshBossLive(out[i], refPos) : RefreshZEnemyLive(out[i], refPos);
        if (alive) {
            if (writeIdx != i) out[writeIdx] = std::move(out[i]);
            ++writeIdx;
        }
    }
    out.resize(writeIdx);
}

// Helper: extract weapon info from ZWeaponDef*
inline void ReadWeaponDefInfo(uintptr_t wdef, std::wstring& outName, int& outFam, int& outPrice) {
    outFam = ds_i18n::WF_SPECIAL;
    outPrice = 0;
    outName = L"Weapon";
    if (!ue5::CanRead(wdef, ds::kWepDefPrice + 4)) return;
    outName = ue5::ReadFTextW(wdef + ds::kWepDefDisplayName);
    if (outName.empty()) outName = ue5::Utf8ToWide(ue5::GetObjName(wdef));
    std::string fam = ue5::GetFName(ue5::SafeRead<int32_t>(wdef + ds::kWepDefFamily));
    outFam = ds_i18n::FamilyToIndex(fam.c_str());
    outPrice = ue5::SafeRead<int32_t>(wdef + ds::kWepDefPrice);
}

// Scan UWorld->PersistentLevel->Actors and publish independent snapshots
inline void ScanWorldActors(int screenW, int screenH, bool scanStaticSpots) {
    ResolveClassesOnce();
    EnsureArmoryLoaded();

    uintptr_t world = ue5::GetGWorld();
    if (!world) {
        std::lock_guard<std::mutex> lk(g_snapMtx);
        g_worldSnap = WorldSnap{};
        g_enemySnap.clear();
        g_weaponSpotSnap.clear();
        g_propSpotSnap.clear();
        return;
    }

    uintptr_t plevel = ue5::SafeRead<uintptr_t>(world + ds::kWorldPersistentLevel);
    uintptr_t gs     = ue5::SafeRead<uintptr_t>(world + ds::kWorldGameState);
    if (!ue5::CanRead(plevel, ds::kLevelActors + 16)) return;

    uintptr_t actorsPtr = ue5::SafeRead<uintptr_t>(plevel + ds::kLevelActors);
    int32_t   actorsCnt = ue5::SafeRead<int32_t>(plevel + ds::kLevelActors + 8);
    if (!actorsPtr || actorsCnt <= 0 || actorsCnt > 65536) return;

    WorldSnap ws{};
    ws.world = world;
    ws.gameState = ue5::IsLiveUObject(gs) ? gs : 0;
    ws.isHost = (ue5::SafeRead<uintptr_t>(world + ds::kWorldAuthorityGameMode) != 0);

    std::vector<EnemySnap>      enemies;
    std::vector<WeaponSpotSnap> wepSpots;
    std::vector<PropSpotSnap>   propSpots;
    enemies.reserve(64);

    // First pass: locate local PC/Char and collect all relevant actors
    std::vector<uintptr_t> enemyActors;
    std::vector<uintptr_t> wepActors;
    std::vector<uintptr_t> propActors;

    for (int i = 0; i < actorsCnt; ++i) {
        uintptr_t a = ue5::SafeRead<uintptr_t>(actorsPtr + (uintptr_t)i * 8);
        if (!a || !ue5::CanRead(a, 0x28)) continue;
        uintptr_t cls = ue5::GetObjClass(a);
        if (!cls) continue;

        if (cls == GCls.clsZPlayerController) {
            if (ue5::SafeRead<uint8_t>(a + ds::kPCIsLocal) != 0 || !ws.localPC) {
                ws.localPC = a;
            }
        } else if (cls == GCls.clsZEnemy || IsBossActorClass(cls) || ue5::IsA(a, GCls.clsZEnemy)) {
            enemyActors.push_back(a);
        } else if (scanStaticSpots) {
            if (cls == GCls.clsZWallBuy || cls == GCls.clsZGunDrop || cls == GCls.clsZSupplyCrate ||
                cls == GCls.clsZBlackMarket || cls == GCls.clsZZombieVend) {
                wepActors.push_back(a);
            } else if (cls == GCls.clsZGunsmithBench || cls == GCls.clsZLootCache || cls == GCls.clsZGenerator ||
                       cls == GCls.clsZAirCrate || cls == GCls.clsZAmmoStation || cls == GCls.clsZFieldAmmoCrate ||
                       cls == GCls.clsZAmmoCache || cls == GCls.clsZTonicStation || cls == GCls.clsZSupplyDrop) {
                propActors.push_back(a);
            }
        }
    }

    if (ws.localPC) {
        uintptr_t pawn = ue5::SafeRead<uintptr_t>(ws.localPC + ds::kPCAcknowledgedPawn);
        if (ue5::IsLiveUObject(pawn) && ue5::IsA(pawn, GCls.clsZCharacter)) {
            ws.localChar = pawn;
            ws.inMatch = true;
            // Read local ZPlayerState directly from APawn::PlayerState (+0x2D8) — never depends on GameState!
            uintptr_t pps = ue5::SafeRead<uintptr_t>(pawn + ds::kPawnPlayerState);
            if (ue5::IsLiveUObject(pps)) ws.localPS = pps;
        }
        if (!ws.localPS) {
            uintptr_t cps = ue5::SafeRead<uintptr_t>(ws.localPC + ds::kControllerPlayerState);
            if (ue5::IsLiveUObject(cps)) ws.localPS = cps;
        }
        if (ws.localPS) {
            ws.points = ue5::SafeRead<int32_t>(ws.localPS + ds::kPSPoints);
            float hp01 = ue5::SafeRead<float>(ws.localPS + ds::kPSHealth01);
            ws.maxHp = 100.f;
            ws.hp = std::max(0.f, std::min(1.f, hp01)) * 100.f;
        }
    }

    ue5::CamView cam{};
    g_cam.Read(cam);
    ue5::Vec3 refPos = cam.valid ? cam.loc : ue5::Vec3{};
    if (!cam.valid && ws.localChar) ue5::GetActorLocation(ws.localChar, refPos);

    // Read GameState & Players
    if (ws.gameState && ue5::GetObjClass(ws.gameState) == GCls.clsZGameState) {
        ws.round       = ue5::SafeRead<int32_t>(ws.gameState + ds::kGSRound);
        ws.enemiesLeft = ue5::SafeRead<int32_t>(ws.gameState + ds::kGSEnemiesLeft);
        ws.fieldPower  = ue5::SafeRead<uint8_t>(ws.gameState + ds::kGSFieldPower) != 0;

        uintptr_t paPtr = ue5::SafeRead<uintptr_t>(ws.gameState + ds::kGSPlayerArray);
        int32_t   paCnt = ue5::SafeRead<int32_t>(ws.gameState + ds::kGSPlayerArray + 8);
        if (paPtr && paCnt > 0 && paCnt <= 32) {
            for (int i = 0; i < paCnt; ++i) {
                uintptr_t ps = ue5::SafeRead<uintptr_t>(paPtr + (uintptr_t)i * 8);
                if (!ue5::IsLiveUObject(ps)) continue;
                PlayerEntry pe{};
                pe.ps = ps;
                pe.pawn = ue5::SafeRead<uintptr_t>(ps + ds::kPSPawnPrivate);
                if (!ue5::IsLiveUObject(pe.pawn)) pe.pawn = 0;
                pe.name   = ue5::ReadFStringW(ps + ds::kPSPlayerName);
                if (pe.name.empty()) pe.name = L"Player";
                pe.points = ue5::SafeRead<int32_t>(ps + ds::kPSPoints);
                pe.hp01   = ue5::SafeRead<float>(ps + ds::kPSHealth01);
                pe.downed = ue5::SafeRead<uint8_t>(ps + ds::kPSDowned) != 0;
                // Check strictly if this PlayerState belongs to the local player
                uintptr_t psOwner = ue5::SafeRead<uintptr_t>(ps + ds::kActorOwner);
                bool matchesLocal = (ws.localPS && ps == ws.localPS) ||
                                    (ws.localPC && psOwner == ws.localPC) ||
                                    (ws.localChar && pe.pawn == ws.localChar);
                if (matchesLocal) {
                    ws.localPS = ps;
                    ws.points = pe.points;
                    ws.maxHp = 100.f;
                    ws.hp = std::max(0.f, std::min(1.f, pe.hp01)) * 100.f;
                    pe.isLocal = true;
                    if (!pe.pawn && ws.localChar) pe.pawn = ws.localChar;
                }
                if (pe.pawn && ue5::GetActorLocation(pe.pawn, pe.pos)) {
                    pe.hasPos = true;
                    pe.distM = (float)((pe.pos - refPos).Length() * 0.01);
                }
                ws.players.push_back(std::move(pe));
            }
            // Solo / Host fallback only when no player matched localPC/localChar yet
            if (ws.isHost && !ws.players.empty()) {
                bool anyLocal = false;
                for (const auto& p : ws.players) if (p.isLocal) { anyLocal = true; break; }
                if (!anyLocal) {
                    auto& p0 = ws.players[0];
                    p0.isLocal = true;
                    ws.localPS = p0.ps;
                    ws.points = p0.points;
                    ws.maxHp = 100.f;
                    ws.hp = std::max(0.f, std::min(1.f, p0.hp01)) * 100.f;
                }
            }
        }
    }

    // Locate ZPlayerMetaComponent, ZClassAbilityComponent, ZArsenalKit (outer = localPS), ZCheatComponent & ZGunsmithComponent lazily
    static uintptr_t s_cachedMeta = 0, s_cachedCheat = 0, s_cachedAbility = 0, s_cachedArsenal = 0, s_cachedGunsmith = 0;
    bool needMeta     = !ue5::IsLiveUObject(s_cachedMeta)     || ue5::SafeRead<uintptr_t>(s_cachedMeta     + ds::kUObjOuterOff) != ws.localPS;
    bool needAbility  = !ue5::IsLiveUObject(s_cachedAbility)  || ue5::SafeRead<uintptr_t>(s_cachedAbility  + ds::kUObjOuterOff) != ws.localPS;
    bool needArsenal  = !ue5::IsLiveUObject(s_cachedArsenal)  || ue5::SafeRead<uintptr_t>(s_cachedArsenal  + ds::kUObjOuterOff) != ws.localPS;
    bool needCheat    = !ue5::IsLiveUObject(s_cachedCheat)    || ue5::SafeRead<uintptr_t>(s_cachedCheat    + ds::kUObjOuterOff) != ws.localPC;
    bool needGunsmith = !ue5::IsLiveUObject(s_cachedGunsmith) ||
                        (ue5::SafeRead<uintptr_t>(s_cachedGunsmith + ds::kUObjOuterOff) != ws.localPC &&
                         ue5::SafeRead<uintptr_t>(s_cachedGunsmith + ds::kUObjOuterOff) != ws.localChar &&
                         ue5::SafeRead<uintptr_t>(s_cachedGunsmith + ds::kUObjOuterOff) != ws.localPS);
    if (needMeta)     s_cachedMeta = 0;
    if (needAbility)  s_cachedAbility = 0;
    if (needArsenal)  s_cachedArsenal = 0;
    if (needCheat)    s_cachedCheat = 0;
    if (needGunsmith) s_cachedGunsmith = 0;
    if ((needMeta || needAbility || needArsenal || needCheat || needGunsmith) && (ws.localPS || ws.localPC || ws.localChar)) {
        uintptr_t chunks = ue5::SafeRead<uintptr_t>(ue5::g_base + ds::kRvaGObjects);
        int32_t numEl = ue5::SafeRead<int32_t>(ue5::g_base + ds::kRvaGObjects + ds::kGObjectsNumElemsOff);
        int32_t numCh = ue5::SafeRead<int32_t>(ue5::g_base + ds::kRvaGObjects + ds::kGObjectsNumChunksOff);
        for (int ci = 0; ci < numCh && (needMeta || needAbility || needArsenal || needCheat || needGunsmith); ++ci) {
            uintptr_t ch = ue5::SafeRead<uintptr_t>(chunks + (uintptr_t)ci * 8);
            int cnt = std::min(65536, numEl - ci * 65536);
            for (int i = 0; i < cnt; ++i) {
                uintptr_t u = ue5::SafeRead<uintptr_t>(ch + (uintptr_t)i * ds::kFUObjectItemStride + ds::kFUObjectItemObjOff);
                if (!u) continue;
                uintptr_t outer = ue5::SafeRead<uintptr_t>(u + ds::kUObjOuterOff);
                bool isLocalOuter = (ws.localPS && outer == ws.localPS) || (ws.localPC && outer == ws.localPC) || (ws.localChar && outer == ws.localChar);
                if (!isLocalOuter) continue;
                uintptr_t uc = ue5::GetObjClass(u);
                if (ws.localPS && outer == ws.localPS) {
                    if (needMeta && GCls.clsZPlayerMeta && uc == GCls.clsZPlayerMeta) { s_cachedMeta = u; needMeta = false; }
                    else if (needAbility && GCls.clsZClassAbility && uc == GCls.clsZClassAbility) { s_cachedAbility = u; needAbility = false; }
                    else if (needArsenal && GCls.clsZArsenalKit && uc == GCls.clsZArsenalKit) { s_cachedArsenal = u; needArsenal = false; }
                }
                if (needCheat && ws.localPC && outer == ws.localPC && GCls.clsZCheat && uc == GCls.clsZCheat) {
                    s_cachedCheat = u; needCheat = false;
                }
                if (needGunsmith && GCls.clsZGunsmithComp && uc == GCls.clsZGunsmithComp) {
                    s_cachedGunsmith = u; needGunsmith = false;
                }
            }
        }
    }
    ws.localMeta     = s_cachedMeta;
    ws.localCheat    = s_cachedCheat;
    ws.localAbility  = s_cachedAbility;
    ws.localArsenal  = s_cachedArsenal;
    ws.localGunsmith = s_cachedGunsmith;
    if (ws.localArsenal && ue5::CanRead(ws.localArsenal, ds::kArsenalMaxGrenades + 4)) {
        ws.grenades    = ue5::SafeRead<int32_t>(ws.localArsenal + ds::kArsenalGrenades);
        ws.maxGrenades = ue5::SafeRead<int32_t>(ws.localArsenal + ds::kArsenalMaxGrenades);
    }
    if (ws.localMeta && ue5::CanRead(ws.localMeta + ds::kMetaUpgradeStacks, ds_i18n::kMaxUpgradeId * 4)) {
        for (int i = 0; i < ds_i18n::kMaxUpgradeId; ++i) {
            ws.upgradeStacks[i] = ue5::SafeRead<int32_t>(ws.localMeta + ds::kMetaUpgradeStacks + i * 4);
        }
    }
    if (ws.localChar && ue5::IsLiveUObject(ws.localChar)) {
        uintptr_t wc = ue5::SafeRead<uintptr_t>(ws.localChar + ds::kCharWeaponComp);
        if (ue5::CanRead(wc, ds::kWepCompCurrentSlot + 4)) {
            ws.maxCarry    = ue5::SafeRead<int32_t>(wc + ds::kWepCompMaxCarry);
            ws.currentSlot = (int)ue5::SafeRead<uint8_t>(wc + ds::kWepCompCurrentSlot);
            uintptr_t loadPtr = ue5::SafeRead<uintptr_t>(wc + ds::kWepCompLoadout);
            int32_t   loadCnt = ue5::SafeRead<int32_t>(wc + ds::kWepCompLoadout + 8);
            uintptr_t bldPtr  = ue5::SafeRead<uintptr_t>(wc + ds::kWepCompBuilds);
            int32_t   bldCnt  = ue5::SafeRead<int32_t>(wc + ds::kWepCompBuilds + 8);
            if (loadPtr && loadCnt > 0 && loadCnt <= 12) {
                for (int i = 0; i < loadCnt; ++i) {
                    uintptr_t def = ue5::SafeRead<uintptr_t>(loadPtr + (uintptr_t)i * 8);
                    CarriedWeaponEntry ce{};
                    ce.slot = i;
                    ce.active = (i == ws.currentSlot);
                    if (def) {
                        int fam = 0, pr = 0;
                        ReadWeaponDefInfo(def, ce.name, fam, pr);
                    }
                    if (ce.name.empty()) ce.name = L"Weapon";
                    if (bldPtr && i < bldCnt) {
                        ce.mark = ue5::SafeRead<uint8_t>(bldPtr + (uintptr_t)i * ds::kWepBuildStride + ds::kWepBuildMarkOff);
                    }
                    ws.loadout.push_back(std::move(ce));
                }
            }
        }
    }

    // Process living enemies (ZEnemy + all Boss/Elite classes including ZMeatWagon, ZMuster, ZBloodSeed)
    (void)screenW; (void)screenH;
    for (uintptr_t e : enemyActors) {
        uintptr_t cls = ue5::GetObjClass(e);
        bool isStdEnemy = (cls == GCls.clsZEnemy || ue5::IsA(e, GCls.clsZEnemy));
        EnemySnap es{};
        es.actor = e;
        es.isBoss = !isStdEnemy;

        if (isStdEnemy) {
            if (!RefreshZEnemyLive(es, refPos)) continue;
            es.kind = ue5::SafeRead<uint8_t>(e + ds::kEnemySpawnInfo + 0x0B);
            es.label = EnemyKindLabel(es.kind, es.isShortLeg);
        } else {
            if (!RefreshBossLive(es, refPos)) continue;
            es.label = BossClassLabel(cls, e);
        }

        enemies.push_back(std::move(es));
    }

    if (scanStaticSpots) {
        // Weapon ESP spots
        for (uintptr_t a : wepActors) {
            ue5::Vec3 pos{};
            if (!ue5::GetActorLocation(a, pos)) continue;
            uintptr_t cls = ue5::GetObjClass(a);
            WeaponSpotSnap s{};
            s.actor = a;
            s.pos = pos;
            s.distM = (float)((pos - refPos).Length() * 0.01);

            if (cls == GCls.clsZWallBuy) {
                s.kind = WSK_WALLBUY;
                uintptr_t def = ue5::SafeRead<uintptr_t>(a + ds::kWallBuyDef);
                ReadWeaponDefInfo(def, s.name, s.famIdx, s.price);
            } else if (cls == GCls.clsZGunDrop) {
                if (ue5::SafeRead<uint8_t>(a + ds::kGunDropTaken) != 0) continue;
                s.kind = WSK_GUNDROP;
                uintptr_t def = ue5::SafeRead<uintptr_t>(a + ds::kGunDropDef);
                ReadWeaponDefInfo(def, s.name, s.famIdx, s.price);
            } else if (cls == GCls.clsZSupplyCrate) {
                s.kind = WSK_CRATE;
                s.famIdx = ds_i18n::WF_SPECIAL;
                s.name = T(L"武器补给箱", L"武器補給箱", L"Supply Crate");
            } else if (cls == GCls.clsZBlackMarket) {
                s.kind = WSK_MARKET;
                s.famIdx = ds_i18n::WF_SPECIAL;
                s.name = T(L"黑市军火", L"黑市軍火", L"Black Market");
            } else if (cls == GCls.clsZZombieVend) {
                if ((ue5::SafeRead<uint8_t>(a + ds::kActorFlags60) & 0x80) != 0) continue;
                bool isMkt = ue5::SafeRead<uint8_t>(a + ds::kZombieVendIsMarket) != 0;
                s.kind = WSK_MARKET;
                s.famIdx = ds_i18n::WF_SPECIAL;
                s.name = isMkt ? T(L"黑市军火", L"黑市軍火", L"Black Market")
                               : T(L"丧尸贩卖机", L"喪屍販賣機", L"Zombie Vend");
            }
            wepSpots.push_back(std::move(s));
        }

        // Prop ESP spots (Gunsmith Bench + Loot Caches + Ammo/Tonic Stations + Supply/Air Drops + Generator)
        for (uintptr_t a : propActors) {
            if ((ue5::SafeRead<uint8_t>(a + ds::kActorFlags60) & 0x80) != 0) continue;
            ue5::Vec3 pos{};
            if (!ue5::GetActorLocation(a, pos)) continue;
            uintptr_t cls = ue5::GetObjClass(a);
            PropSpotSnap s{};
            s.actor = a;
            s.pos = pos;
            s.distM = (float)((pos - refPos).Length() * 0.01);

            if (cls == GCls.clsZGunsmithBench) {
                s.kind = PSK_GUNSMITH;
            } else if (cls == GCls.clsZLootCache) {
                s.kind = PSK_CACHE;
                s.bWallCache = ue5::SafeRead<uint8_t>(a + ds::kLootCacheWallCache) != 0;
                s.bLooted    = ue5::SafeRead<uint8_t>(a + ds::kLootCacheLooted) != 0;
            } else if (cls == GCls.clsZGenerator) {
                s.kind = PSK_GEN;
            } else if (cls == GCls.clsZAirCrate) {
                if (ue5::SafeRead<uint8_t>(a + ds::kAirCratePresent) == 0) continue;
                s.kind = PSK_AIRCRATE;
            } else if (cls == GCls.clsZAmmoStation) {
                s.kind = PSK_AMMO;
                s.subKind = 0;
            } else if (cls == GCls.clsZFieldAmmoCrate) {
                s.kind = PSK_AMMO;
                s.subKind = 1;
            } else if (cls == GCls.clsZAmmoCache) {
                s.kind = PSK_AMMO;
                s.subKind = ue5::SafeRead<uint8_t>(a + ds::kAmmoCacheGrenades) != 0 ? 3 : 2;
            } else if (cls == GCls.clsZTonicStation) {
                s.kind = PSK_TONIC;
            } else if (cls == GCls.clsZSupplyDrop) {
                if (ue5::SafeRead<uint8_t>(a + ds::kSupplyDropTake) != 0) continue;
                s.kind = PSK_SUPPLYDROP;
                s.subKind = ue5::SafeRead<uint8_t>(a + ds::kSupplyDropKindNet);
            }
            propSpots.push_back(std::move(s));
        }
    }

    std::lock_guard<std::mutex> lk(g_snapMtx);
    g_worldSnap = std::move(ws);
    g_enemySnap = std::move(enemies);
    if (scanStaticSpots) {
        g_weaponSpotSnap = std::move(wepSpots);
        g_propSpotSnap   = std::move(propSpots);
    }
}

} // namespace ds_mod
