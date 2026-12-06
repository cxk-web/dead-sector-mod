#pragma once
#include <mutex>
#include <string>
#include <vector>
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
    uintptr_t clsZGunsmithBench = 0;
    uintptr_t clsZLootCache = 0;
    uintptr_t clsZGenerator = 0;
    uintptr_t clsZAirCrate = 0;
    uintptr_t clsZWeaponDef = 0;
    uintptr_t clsZUpgradesAsset = 0;
    uintptr_t clsZPlayerMeta = 0;
    uintptr_t clsZCheat = 0;
    uintptr_t clsZSectorDoor = 0;
    uintptr_t clsZAmalgam = 0;
    uintptr_t clsZCentipede = 0;
    uintptr_t clsZTurncoat = 0;
    uintptr_t clsZRudolpha = 0;
    uintptr_t clsZMesterStoor = 0;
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
    GCls.clsZGunsmithBench    = ue5::FindObjectByName("ZGunsmithBench", "Class");
    GCls.clsZLootCache        = ue5::FindObjectByName("ZLootCache", "Class");
    GCls.clsZGenerator        = ue5::FindObjectByName("ZGenerator", "Class");
    GCls.clsZAirCrate         = ue5::FindObjectByName("ZAirCrate", "Class");
    GCls.clsZWeaponDef        = ue5::FindObjectByName("ZWeaponDef", "Class");
    GCls.clsZUpgradesAsset    = ue5::FindObjectByName("ZUpgradesAsset", "Class");
    GCls.clsZPlayerMeta       = ue5::FindObjectByName("ZPlayerMetaComponent", "Class");
    GCls.clsZCheat            = ue5::FindObjectByName("ZCheatComponent", "Class");
    GCls.clsZSectorDoor       = ue5::FindObjectByName("ZSectorDoor", "Class");
    GCls.clsZAmalgam          = ue5::FindObjectByName("ZAmalgam", "Class");
    GCls.clsZCentipede        = ue5::FindObjectByName("ZCentipede", "Class");
    GCls.clsZTurncoat         = ue5::FindObjectByName("ZTurncoat", "Class");
    GCls.clsZRudolpha         = ue5::FindObjectByName("ZRudolpha", "Class");
    GCls.clsZMesterStoor      = ue5::FindObjectByName("ZMesterStoor", "Class");
    GCls.resolved = (GCls.clsZEnemy != 0 && GCls.clsZCharacter != 0);
}

// ---- Snapshot Data Structures (3 independent ESPs + Armory/Upgrades/World) ----
struct EnemySnap {
    uintptr_t actor = 0;
    ue5::Vec3 rootPos{};
    ue5::Vec3 headPos{};      // Exact Part[1] world pos (tracks standing AND short-leg crawlers!)
    ue5::Vec3 chestPos{};     // Exact Part[10] world pos
    ue5::Vec3 pelvisPos{};    // Exact Part[0] world pos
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
    PSK_GUNSMITH = 0,
    PSK_CACHE    = 1,
    PSK_GEN      = 2,
    PSK_AIRCRATE = 3
};

struct PropSpotSnap {
    uintptr_t actor = 0;
    PropSpotKind kind = PSK_CACHE;
    ue5::Vec3 pos{};
    float distM = 0.f;
    bool bWallCache = false;
    bool bLooted = false;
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
};

struct WorldSnap {
    uintptr_t world = 0;
    uintptr_t localPC = 0;
    uintptr_t localChar = 0;
    uintptr_t localPS = 0;
    uintptr_t localMeta = 0;
    uintptr_t localCheat = 0;
    uintptr_t gameState = 0;
    bool      inMatch = false;
    bool      isHost = true;
    int       round = 0;
    int       enemiesLeft = 0;
    int       points = 0;
    float     hp = 0.f;
    float     maxHp = 110.f;
    bool      fieldPower = false;
    int       upgradeStacks[33]{};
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
            if (!u || !ue5::CanRead(u, 0x210)) continue;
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

// Fast camera publish (called on game thread or worker thread)
inline void RefreshCameraFromPC(uintptr_t pc, int screenW, int screenH) {
    if (!pc || !ue5::IsLiveUObject(pc)) {
        ue5::CamView inv{}; inv.valid = false;
        g_cam.Publish(inv);
        return;
    }
    uintptr_t pcm = ue5::SafeRead<uintptr_t>(pc + ds::kPCCameraManager);
    if (!ue5::CanRead(pcm, ds::kCamCachePOV + 0x40)) return;
    ue5::Vec3 loc = ue5::SafeRead<ue5::Vec3>(pcm + ds::kCamCachePOV + 0x00);
    ue5::Rotator rot = ue5::SafeRead<ue5::Rotator>(pcm + ds::kCamCachePOV + 0x18);
    float fov = ue5::SafeRead<float>(pcm + ds::kCamCachePOV + 0x30);
    g_cam.Publish(ue5::BuildCamView(loc, rot, fov, screenW, screenH));
}

// Helper: extract weapon info from ZWeaponDef*
inline void ReadWeaponDefInfo(uintptr_t wdef, std::wstring& outName, int& outFam, int& outPrice) {
    outFam = ds_i18n::WF_SPECIAL;
    outPrice = 0;
    outName = L"Weapon";
    if (!ue5::CanRead(wdef, 0x200)) return;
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
        } else if (cls == GCls.clsZEnemy || (GCls.clsZAmalgam && cls == GCls.clsZAmalgam) ||
                   (GCls.clsZCentipede && cls == GCls.clsZCentipede) || (GCls.clsZTurncoat && cls == GCls.clsZTurncoat) ||
                   (GCls.clsZRudolpha && cls == GCls.clsZRudolpha) || (GCls.clsZMesterStoor && cls == GCls.clsZMesterStoor)) {
            enemyActors.push_back(a);
        } else if (scanStaticSpots) {
            if (cls == GCls.clsZWallBuy || cls == GCls.clsZGunDrop || cls == GCls.clsZSupplyCrate || cls == GCls.clsZBlackMarket) {
                wepActors.push_back(a);
            } else if (cls == GCls.clsZGunsmithBench || cls == GCls.clsZLootCache || cls == GCls.clsZGenerator || cls == GCls.clsZAirCrate) {
                propActors.push_back(a);
            }
        }
    }

    if (ws.localPC) {
        RefreshCameraFromPC(ws.localPC, screenW, screenH);
        uintptr_t pawn = ue5::SafeRead<uintptr_t>(ws.localPC + ds::kPCAcknowledgedPawn);
        if (ue5::IsLiveUObject(pawn) && ue5::GetObjClass(pawn) == GCls.clsZCharacter) {
            ws.localChar = pawn;
            ws.hp    = ue5::SafeRead<float>(pawn + ds::kCharHealth);
            ws.maxHp = ue5::SafeRead<float>(pawn + ds::kCharMaxHealth);
            ws.inMatch = true;
        }
    }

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
                pe.name   = ue5::ReadFStringW(ps + ds::kPSPlayerName);
                if (pe.name.empty()) pe.name = L"Player";
                pe.points = ue5::SafeRead<int32_t>(ps + ds::kPSPoints);
                pe.hp01   = ue5::SafeRead<float>(ps + ds::kPSHealth01);
                pe.downed = ue5::SafeRead<uint8_t>(ps + ds::kPSDowned) != 0;
                // Check if owner matches localPC or pawn matches localChar
                uintptr_t psOwner = ue5::SafeRead<uintptr_t>(ps + ds::kActorOwner);
                if (psOwner == ws.localPC || i == 0) {
                    if (!ws.localPS || psOwner == ws.localPC) {
                        ws.localPS = ps;
                        ws.points = pe.points;
                        pe.isLocal = true;
                    }
                }
                ws.players.push_back(std::move(pe));
            }
        }
    }

    // Locate ZPlayerMetaComponent (outer = localPS) & ZCheatComponent (outer = localPC) lazily
    static uintptr_t s_cachedMeta = 0, s_cachedCheat = 0;
    if (!ue5::IsLiveUObject(s_cachedMeta) || ue5::SafeRead<uintptr_t>(s_cachedMeta + ds::kUObjOuterOff) != ws.localPS) {
        s_cachedMeta = 0;
        if (ws.localPS && GCls.clsZPlayerMeta) {
            uintptr_t chunks = ue5::SafeRead<uintptr_t>(ue5::g_base + ds::kRvaGObjects);
            int32_t numEl = ue5::SafeRead<int32_t>(ue5::g_base + ds::kRvaGObjects + ds::kGObjectsNumElemsOff);
            int32_t numCh = ue5::SafeRead<int32_t>(ue5::g_base + ds::kRvaGObjects + ds::kGObjectsNumChunksOff);
            for (int ci = 0; ci < numCh && !s_cachedMeta; ++ci) {
                uintptr_t ch = ue5::SafeRead<uintptr_t>(chunks + (uintptr_t)ci * 8);
                int cnt = std::min(65536, numEl - ci * 65536);
                for (int i = 0; i < cnt; ++i) {
                    uintptr_t u = ue5::SafeRead<uintptr_t>(ch + (uintptr_t)i * ds::kFUObjectItemStride + ds::kFUObjectItemObjOff);
                    if (!u) continue;
                    if (ue5::SafeRead<uintptr_t>(u + ds::kUObjOuterOff) == ws.localPS && ue5::GetObjClass(u) == GCls.clsZPlayerMeta) {
                        s_cachedMeta = u; break;
                    }
                }
            }
        }
    }
    if (!ue5::IsLiveUObject(s_cachedCheat) || ue5::SafeRead<uintptr_t>(s_cachedCheat + ds::kUObjOuterOff) != ws.localPC) {
        s_cachedCheat = 0;
        if (ws.localPC && GCls.clsZCheat) {
            uintptr_t chunks = ue5::SafeRead<uintptr_t>(ue5::g_base + ds::kRvaGObjects);
            int32_t numEl = ue5::SafeRead<int32_t>(ue5::g_base + ds::kRvaGObjects + ds::kGObjectsNumElemsOff);
            int32_t numCh = ue5::SafeRead<int32_t>(ue5::g_base + ds::kRvaGObjects + ds::kGObjectsNumChunksOff);
            for (int ci = 0; ci < numCh && !s_cachedCheat; ++ci) {
                uintptr_t ch = ue5::SafeRead<uintptr_t>(chunks + (uintptr_t)ci * 8);
                int cnt = std::min(65536, numEl - ci * 65536);
                for (int i = 0; i < cnt; ++i) {
                    uintptr_t u = ue5::SafeRead<uintptr_t>(ch + (uintptr_t)i * ds::kFUObjectItemStride + ds::kFUObjectItemObjOff);
                    if (!u) continue;
                    if (ue5::SafeRead<uintptr_t>(u + ds::kUObjOuterOff) == ws.localPC && ue5::GetObjClass(u) == GCls.clsZCheat) {
                        s_cachedCheat = u; break;
                    }
                }
            }
        }
    }
    ws.localMeta = s_cachedMeta;
    ws.localCheat = s_cachedCheat;
    if (ws.localMeta && ue5::CanRead(ws.localMeta + ds::kMetaUpgradeStacks, 33 * 4)) {
        for (int i = 0; i < 33; ++i) {
            ws.upgradeStacks[i] = ue5::SafeRead<int32_t>(ws.localMeta + ds::kMetaUpgradeStacks + i * 4);
        }
    }

    ue5::CamView cam{};
    g_cam.Read(cam);
    ue5::Vec3 refPos = cam.valid ? cam.loc : ue5::Vec3{};

    // Process living enemies (with full short-leg / 11-part procedural anatomy + HitBox OBB)
    for (uintptr_t e : enemyActors) {
        uintptr_t cls = ue5::GetObjClass(e);
        bool isStdEnemy = (cls == GCls.clsZEnemy);
        if (isStdEnemy) {
            uint8_t life = ue5::SafeRead<uint8_t>(e + ds::kEnemyLifeState);
            if (life != 0 && life != 2) continue; // Only live (0) or entering (2), skip corpses (4)!
            if (ue5::SafeRead<uint8_t>(e + ds::kEnemyDeathMode) != 0) continue;
            if (ue5::SafeRead<uint8_t>(e + ds::kEnemyForcedDeath) != 0) continue;
        }
        ue5::Vec3 root{};
        if (!ue5::GetActorLocation(e, root)) continue;

        EnemySnap es{};
        es.actor = e;
        es.rootPos = root;
        es.distM = (float)((root - refPos).Length() * 0.01); // UE cm -> meters
        es.isBoss = !isStdEnemy;

        if (isStdEnemy) {
            int32_t curMhp = ue5::SafeRead<int32_t>(e + ds::kEnemyCurHP);
            int32_t maxMhp = ue5::SafeRead<int32_t>(e + ds::kEnemyMaxHP);
            if (curMhp <= 0) continue; // Dead guard
            if (maxMhp < curMhp) maxMhp = curMhp;
            es.hp    = curMhp * 0.001f;
            es.maxHp = maxMhp * 0.001f;

            uintptr_t cap = ue5::SafeRead<uintptr_t>(e + ds::kEnemyCapsule);
            es.capsuleHH = ue5::CanRead(cap, ds::kCapsuleHalfHeight + 8)
                         ? ue5::SafeRead<float>(cap + ds::kCapsuleHalfHeight) : 90.f;
            es.isShortLeg = (es.capsuleHH > 5.f && es.capsuleHH < 65.f);

            // Live ZHitBoxComponent OBB (auto-adapts to standing 90cm AND short-leg 36cm crawlers!)
            uintptr_t hb = ue5::SafeRead<uintptr_t>(e + ds::kEnemyHitBox);
            if (ue5::CanRead(hb, ds::kBoxExtent + 24)) {
                es.boxRot    = ue5::SafeRead<ue5::Quat>(hb + ds::kSceneCompToWorld + 0x00);
                es.boxCenter = ue5::SafeRead<ue5::Vec3>(hb + ds::kSceneCompToWorld + 0x20);
                es.boxExtent = ue5::SafeRead<ue5::Vec3>(hb + ds::kBoxExtent);
            }
            if (es.boxExtent.z < 5.0 || es.boxExtent.z > 400.0) {
                es.boxCenter = root;
                es.boxExtent = { 34.0, 34.0, (double)es.capsuleHH };
                es.boxRot    = { 0, 0, 0, 1 };
            }

            // Read 11-part procedural body world coordinates (Part[1]=Head, Part[10]=Chest, Part[0]=Pelvis)
            auto readPart = [&](int idx, const ue5::Vec3& fallback) -> ue5::Vec3 {
                ue5::Vec3 p = ue5::SafeRead<ue5::Vec3>(e + ds::kEnemyPartsBase + (uintptr_t)idx * ds::kEnemyPartStride);
                if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) return fallback;
                // Sanity check: must be within 160cm of enemy root (guards detached/dismembered limb!)
                if ((p - root).Length() > 160.0) return fallback;
                return p;
            };
            ue5::Vec3 fbHead   = { es.boxCenter.x, es.boxCenter.y, es.boxCenter.z + es.boxExtent.z * 0.72 };
            ue5::Vec3 fbChest  = { es.boxCenter.x, es.boxCenter.y, es.boxCenter.z + es.boxExtent.z * 0.15 };
            ue5::Vec3 fbPelvis = { es.boxCenter.x, es.boxCenter.y, es.boxCenter.z - es.boxExtent.z * 0.20 };
            es.headPos   = readPart(ds::kEnemyPartHead,   fbHead);
            es.chestPos  = readPart(ds::kEnemyPartChest,  fbChest);
            es.pelvisPos = readPart(ds::kEnemyPartPelvis, fbPelvis);

            es.kind = ue5::SafeRead<uint8_t>(e + ds::kEnemySpawnInfo + 0x0B);
            if (es.isShortLeg && C.espShortLegTag) {
                es.label = T(L"感染者[短腿]", L"感染者[短腿]", L"Crawler");
            } else {
                es.label = T(L"感染者", L"感染者", L"Infected");
            }
        } else {
            // Special / Boss actors (ZAmalgam, ZCentipede, ZTurncoat, ZRudolpha, ZMesterStoor)
            es.hp = 1000.f; es.maxHp = 1000.f;
            es.boxCenter = root;
            es.boxExtent = { 60.0, 60.0, 110.0 };
            es.boxRot    = { 0, 0, 0, 1 };
            es.headPos   = { root.x, root.y, root.z + 85.0 };
            es.chestPos  = root;
            es.pelvisPos = { root.x, root.y, root.z - 35.0 };
            es.label     = ue5::Utf8ToWide(ue5::GetClassName(e));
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
            }
            wepSpots.push_back(std::move(s));
        }

        // Prop ESP spots (Gunsmith Bench + Loot Caches / Hidden Stashes + Generator / AirCrate)
        for (uintptr_t a : propActors) {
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
                s.bLooted = ue5::SafeRead<uint8_t>(a + ds::kLootCacheLooted) != 0;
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
