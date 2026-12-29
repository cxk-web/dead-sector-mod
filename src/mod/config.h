#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cerrno>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <algorithm>
#include "i18n_deadsector.h"

namespace ds_mod {

struct Config {
    int uiLang = 0; // 0=简中, 1=繁中, 2=EN

    // ---- 1. Enemy ESP (Independent) ----
    bool  espEnemy        = false;
    bool  espBox2D        = true;
    bool  espBox3D        = false;
    bool  espSkeleton     = false;
    bool  espVisCheck     = false;
    bool  espName         = true;
    bool  espDist         = true;
    bool  espHpText       = true;
    bool  espHpBar        = true;
    bool  espHeadDot      = true;
    bool  espShortLegTag  = true;
    bool  espRays         = false;
    bool  espIsland       = true;
    float espEnemyMaxDist = 250.f;

    // ---- 1b. Tactical HUD & Teammate ESP ----
    bool  espOffscreen       = false;
    float espOffscreenRadius = 260.f;
    bool  espCrosshair       = false;
    bool  espTargetInfo      = true;
    bool  espTeammate        = false;
    bool  espTeammateBox     = true;
    bool  espTeammateDowned  = true;

    // ---- 2. Weapon ESP (Independent) ----
    bool  espWeapon       = false;
    float espWeaponDist   = 150.f;
    bool  espWepWallBuy   = true;
    bool  espWepDrop      = true;
    bool  espWepCrate     = true;
    bool  espWepMarket    = true;
    bool  espWepShowName  = true;
    bool  espWepShowFam   = true;
    bool  espWepShowDist  = true;
    bool  espWepShowPrice = true;
    bool  espWepFam[ds_i18n::WF_COUNT] = { true, true, true, true, true, true, true, true, true };

    // ---- 3. Prop ESP (Independent) ----
    bool  espProp           = false;
    float espPropDist       = 150.f;
    bool  espPropGunsmith   = true;  // ZGunsmithBench
    bool  espPropCache      = true;  // ZLootCache
    bool  espPropHideLoot   = true;  // Hide bLooted == 1
    bool  espPropWallOnly   = false; // Show only bWallCache == 1
    bool  espPropAmmo       = true;  // ZAmmoStation / ZFieldAmmoCrate / ZAmmoCache (CL-18352)
    bool  espPropTonic      = true;  // ZTonicStation (CL-18352)
    bool  espPropSupplyDrop = true;  // ZSupplyDrop pickups (CL-18352)
    bool  espPropGen        = true;  // ZGenerator
    bool  espPropAirCrate   = true;  // ZAirCrate
    bool  espPropShowDist   = true;

    // ---- 4. Aim Assist & Trajectory Assist ----
    bool  aimEnabled      = false;
    bool  aimVisOnly      = false;
    bool  aimAutoFire     = false;
    bool  aimDrawFov      = true;
    bool  aimDrawLine     = false;
    bool  aimPredict      = true;
    float aimLeadScale    = 1.0f;
    float aimFov          = 180.f;
    float aimStrength     = 5.f;
    int   aimPriority     = 0; // 0=Crosshair, 1=Distance
    int   aimPart         = 0; // 0=Head (Part[1]), 1=Chest (Part[10]), 2=Pelvis/Legs (Part[0])
    int   aimTrigger      = 0; // 0=Fire, 1=ADS, 2=Both, 3=Always, 4=Custom
    int   aimKey          = VK_RBUTTON;

    bool  btEnabled       = false;
    bool  btVisOnly       = false;
    bool  btDrawFov       = true;
    bool  btDrawLine      = false;
    bool  btPredict       = true;
    float btLeadScale     = 1.0f;
    float btFov           = 200.f;
    float btChance        = 100.f;
    int   btPriority      = 0;
    int   btPart          = 0;
    int   btTrigger       = 0;
    int   btKey           = VK_LBUTTON;

    // ---- 5. Weapon Tuning & Deep Mods (v1.7) ----
    bool  infMag          = false;
    bool  infReserve      = false;
    bool  infGrenades     = false;
    bool  noRecoil        = false;
    bool  noSpread        = false;
    float wepDamageMul    = 1.f;
    float wepRpmMul       = 1.f;
    float wepReloadMul    = 1.f;
    float elemChance      = -1.f; // <0 = untouched, 0..100 = override
    int   refillKey       = 0;

    int   wepForceElement = 0;    // 0=Vanilla, 1=Fire, 2=Frost, 3=Shock, 4=Acid
    float wepElemPowerMul = 1.f;  // 1.0..10.0
    bool  wepFullAuto     = false;
    bool  wepNoFalloff    = false;
    bool  wepInstantBall  = false; // High-velocity / zero-drop laser ballistics
    float wepBulletSpdMul = 1.f;   // 1.0..8.0
    int   wepPierceBonus  = 0;     // 0..8 living-target + cover penetration bonus
    int   wepPelletMul    = 1;     // 1..20 pellet count multiplier (engine ray cap 62)
    int   wepMaxCarry     = 0;     // 0=Vanilla, 3..8 expanded carry slots
    bool  wepFreeShop     = false; // Zero-cost weapon prices (WallBuy/Shop defs)

    // ---- 6. Enemy Management (No Wave / No Loop) ----
    float enemyHpMul        = 1.f;
    float enemySpeedMul     = 1.f;
    bool  oneHitKill        = false;
    bool  freezeEnemies     = false;
    bool  autoClear         = false;
    bool  vacuumEnemies     = false;
    float vacuumDist        = 4.5f;
    bool  vacuumIncludeBoss = false;
    int   vacuumKey         = 0;
    int   summonCount       = 1;

    // ---- 7. Player State & Movement (No Loop) ----
    bool  godMode         = false;
    bool  skillNoCooldown = false;
    bool  infStamina      = false;
    float playerSpeedMul  = 1.f;
    float jumpMul         = 1.f;
    float gravityScale    = 1.f;
    bool  infPoints       = false;
    bool  timeScaleOn     = false;
    float timeScale       = 1.f;
    int   timeScaleKey    = 0;
    bool  supplyMagnet    = false;
    bool  flyMode         = false;
    bool  noclipMode      = false;
    float flySpeed        = 12.f;
    float blinkMaxDist    = 60.f;
    int   blinkKey        = 0;
    int   bookmarkKey     = 0;

    // ---- 8. Camera, Co-op Squad Buffs & Host Room Guard (v1.8) ----
    bool  thirdPerson     = false;
    float tpDist          = 3.2f;
    float tpFov           = 90.f;
    int   tpKey           = 0;
    bool  coopAllGod      = false; // Host: All-squad God Mode (blocks ApplyDamage & SetHealth01 for all players)
    bool  coopAutoRevive  = false; // Host: Auto-revive downed teammates
    bool  coopAllInfAmmo  = false; // Host: Refill squad ammo & grenades continuously
    bool  hostAntiFly     = false; // Host: Reset flying/speed-hacking remote clients back to ground
    bool  hostAntiCrash   = false; // Host: Cap active standard enemies to prevent spam/crash
    int   hostMaxEnemies  = 120;   // 40..250 safety cap for hostAntiCrash

    // ---- 9. ESP Colors (RGB 0xRRGGBB) ----
    int colEnemyBox     = 0x76EBFF;
    int colEnemyVis     = 0x4CFF88;
    int colEnemyOcc     = 0xFF5566;
    int colEnemyHead    = 0xFFEB55;
    int colEnemyRays    = 0x8B6CFF;
    int colEnemyName    = 0xFFFFFF;
    int colEnemyHpBar   = 0x4CFF88;
    int colWepWall      = 0x64D8FF;
    int colWepDrop      = 0xFFD166;
    int colWepCrate     = 0xC6B2FF;
    int colWepMarket    = 0xFF8C66;
    int colPropGunsmith = 0xFF9F43;
    int colPropCache    = 0x55EFC4;
    int colPropAmmo     = 0x56CCF2;
    int colPropTonic    = 0xFF7EB3;
    int colPropDrop     = 0xFFE66D;
    int colPropExtra    = 0xA29BFE;
    int colSkeleton     = 0xFFE680;
    int colOffscreen    = 0xFF6B81;
    int colCrosshair    = 0x76EBFF;
    int colTeammate     = 0x55EFC4;
    int colTeammateDown = 0xFF5566;
};

inline Config C;

inline const wchar_t* T(const wchar_t* sc, const wchar_t* tc, const wchar_t* en) {
    return C.uiLang == 0 ? sc : (C.uiLang == 1 ? tc : en);
}

inline std::wstring ConfigPath() {
    wchar_t dir[MAX_PATH]{};
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", dir, MAX_PATH);
    if (!n || n >= MAX_PATH - 40) GetTempPathW(MAX_PATH, dir);
    std::wstring p = std::wstring(dir) + L"\\DeadSectorMod";
    CreateDirectoryW(p.c_str(), nullptr);
    return p + L"\\config.ini";
}

enum CfgKind { CF_BOOL, CF_INT, CF_FLOAT, CF_HEX };
struct CfgEntry { const char* key; CfgKind kind; void* ptr; float lo, hi; };

inline const std::vector<CfgEntry>& GetCfgTable() {
    static const std::vector<CfgEntry> tbl = {
        { "uiLang", CF_INT, &C.uiLang, 0, 2 },
        { "espEnemy", CF_BOOL, &C.espEnemy, 0, 1 },
        { "espBox2D", CF_BOOL, &C.espBox2D, 0, 1 },
        { "espBox3D", CF_BOOL, &C.espBox3D, 0, 1 },
        { "espSkeleton", CF_BOOL, &C.espSkeleton, 0, 1 },
        { "espVisCheck", CF_BOOL, &C.espVisCheck, 0, 1 },
        { "espName", CF_BOOL, &C.espName, 0, 1 },
        { "espDist", CF_BOOL, &C.espDist, 0, 1 },
        { "espHpText", CF_BOOL, &C.espHpText, 0, 1 },
        { "espHpBar", CF_BOOL, &C.espHpBar, 0, 1 },
        { "espHeadDot", CF_BOOL, &C.espHeadDot, 0, 1 },
        { "espShortLegTag", CF_BOOL, &C.espShortLegTag, 0, 1 },
        { "espRays", CF_BOOL, &C.espRays, 0, 1 },
        { "espIsland", CF_BOOL, &C.espIsland, 0, 1 },
        { "espEnemyMaxDist", CF_FLOAT, &C.espEnemyMaxDist, 10, 500 },
        { "espOffscreen", CF_BOOL, &C.espOffscreen, 0, 1 },
        { "espOffscreenRadius", CF_FLOAT, &C.espOffscreenRadius, 100, 500 },
        { "espCrosshair", CF_BOOL, &C.espCrosshair, 0, 1 },
        { "espTargetInfo", CF_BOOL, &C.espTargetInfo, 0, 1 },
        { "espTeammate", CF_BOOL, &C.espTeammate, 0, 1 },
        { "espTeammateBox", CF_BOOL, &C.espTeammateBox, 0, 1 },
        { "espTeammateDowned", CF_BOOL, &C.espTeammateDowned, 0, 1 },

        { "espWeapon", CF_BOOL, &C.espWeapon, 0, 1 },
        { "espWeaponDist", CF_FLOAT, &C.espWeaponDist, 10, 300 },
        { "espWepWallBuy", CF_BOOL, &C.espWepWallBuy, 0, 1 },
        { "espWepDrop", CF_BOOL, &C.espWepDrop, 0, 1 },
        { "espWepCrate", CF_BOOL, &C.espWepCrate, 0, 1 },
        { "espWepMarket", CF_BOOL, &C.espWepMarket, 0, 1 },
        { "espWepShowName", CF_BOOL, &C.espWepShowName, 0, 1 },
        { "espWepShowFam", CF_BOOL, &C.espWepShowFam, 0, 1 },
        { "espWepShowDist", CF_BOOL, &C.espWepShowDist, 0, 1 },
        { "espWepShowPrice", CF_BOOL, &C.espWepShowPrice, 0, 1 },
        { "espWepFam0", CF_BOOL, &C.espWepFam[0], 0, 1 },
        { "espWepFam1", CF_BOOL, &C.espWepFam[1], 0, 1 },
        { "espWepFam2", CF_BOOL, &C.espWepFam[2], 0, 1 },
        { "espWepFam3", CF_BOOL, &C.espWepFam[3], 0, 1 },
        { "espWepFam4", CF_BOOL, &C.espWepFam[4], 0, 1 },
        { "espWepFam5", CF_BOOL, &C.espWepFam[5], 0, 1 },
        { "espWepFam6", CF_BOOL, &C.espWepFam[6], 0, 1 },
        { "espWepFam7", CF_BOOL, &C.espWepFam[7], 0, 1 },
        { "espWepFam8", CF_BOOL, &C.espWepFam[8], 0, 1 },

        { "espProp", CF_BOOL, &C.espProp, 0, 1 },
        { "espPropDist", CF_FLOAT, &C.espPropDist, 10, 300 },
        { "espPropGunsmith", CF_BOOL, &C.espPropGunsmith, 0, 1 },
        { "espPropCache", CF_BOOL, &C.espPropCache, 0, 1 },
        { "espPropHideLoot", CF_BOOL, &C.espPropHideLoot, 0, 1 },
        { "espPropWallOnly", CF_BOOL, &C.espPropWallOnly, 0, 1 },
        { "espPropAmmo", CF_BOOL, &C.espPropAmmo, 0, 1 },
        { "espPropTonic", CF_BOOL, &C.espPropTonic, 0, 1 },
        { "espPropSupplyDrop", CF_BOOL, &C.espPropSupplyDrop, 0, 1 },
        { "espPropGen", CF_BOOL, &C.espPropGen, 0, 1 },
        { "espPropAirCrate", CF_BOOL, &C.espPropAirCrate, 0, 1 },
        { "espPropShowDist", CF_BOOL, &C.espPropShowDist, 0, 1 },

        { "aimEnabled", CF_BOOL, &C.aimEnabled, 0, 1 },
        { "aimVisOnly", CF_BOOL, &C.aimVisOnly, 0, 1 },
        { "aimAutoFire", CF_BOOL, &C.aimAutoFire, 0, 1 },
        { "aimDrawFov", CF_BOOL, &C.aimDrawFov, 0, 1 },
        { "aimDrawLine", CF_BOOL, &C.aimDrawLine, 0, 1 },
        { "aimPredict", CF_BOOL, &C.aimPredict, 0, 1 },
        { "aimLeadScale", CF_FLOAT, &C.aimLeadScale, 0.f, 2.f },
        { "aimFov", CF_FLOAT, &C.aimFov, 20, 800 },
        { "aimStrength", CF_FLOAT, &C.aimStrength, 0, 10 },
        { "aimPriority", CF_INT, &C.aimPriority, 0, 3 },
        { "aimPart", CF_INT, &C.aimPart, 0, 2 },
        { "aimTrigger", CF_INT, &C.aimTrigger, 0, 4 },
        { "aimKey", CF_INT, &C.aimKey, 0, 255 },

        { "btEnabled", CF_BOOL, &C.btEnabled, 0, 1 },
        { "btVisOnly", CF_BOOL, &C.btVisOnly, 0, 1 },
        { "btDrawFov", CF_BOOL, &C.btDrawFov, 0, 1 },
        { "btDrawLine", CF_BOOL, &C.btDrawLine, 0, 1 },
        { "btPredict", CF_BOOL, &C.btPredict, 0, 1 },
        { "btLeadScale", CF_FLOAT, &C.btLeadScale, 0.f, 2.f },
        { "btFov", CF_FLOAT, &C.btFov, 20, 800 },
        { "btChance", CF_FLOAT, &C.btChance, 0, 100 },
        { "btPriority", CF_INT, &C.btPriority, 0, 3 },
        { "btPart", CF_INT, &C.btPart, 0, 2 },
        { "btTrigger", CF_INT, &C.btTrigger, 0, 4 },
        { "btKey", CF_INT, &C.btKey, 0, 255 },

        { "infMag", CF_BOOL, &C.infMag, 0, 1 },
        { "infReserve", CF_BOOL, &C.infReserve, 0, 1 },
        { "infGrenades", CF_BOOL, &C.infGrenades, 0, 1 },
        { "noRecoil", CF_BOOL, &C.noRecoil, 0, 1 },
        { "noSpread", CF_BOOL, &C.noSpread, 0, 1 },
        { "wepDamageMul", CF_FLOAT, &C.wepDamageMul, 0.1f, 50.f },
        { "wepRpmMul", CF_FLOAT, &C.wepRpmMul, 0.2f, 10.f },
        { "wepReloadMul", CF_FLOAT, &C.wepReloadMul, 0.2f, 10.f },
        { "elemChance", CF_FLOAT, &C.elemChance, -1.f, 100.f },
        { "refillKey", CF_INT, &C.refillKey, 0, 255 },
        { "wepForceElement", CF_INT, &C.wepForceElement, 0, 4 },
        { "wepElemPowerMul", CF_FLOAT, &C.wepElemPowerMul, 1.f, 10.f },
        { "wepFullAuto", CF_BOOL, &C.wepFullAuto, 0, 1 },
        { "wepNoFalloff", CF_BOOL, &C.wepNoFalloff, 0, 1 },
        { "wepInstantBall", CF_BOOL, &C.wepInstantBall, 0, 1 },
        { "wepBulletSpdMul", CF_FLOAT, &C.wepBulletSpdMul, 1.f, 8.f },
        { "wepPierceBonus", CF_INT, &C.wepPierceBonus, 0, 8 },
        { "wepPelletMul", CF_INT, &C.wepPelletMul, 1, 20 },
        { "wepMaxCarry", CF_INT, &C.wepMaxCarry, 0, 8 },
        { "wepFreeShop", CF_BOOL, &C.wepFreeShop, 0, 1 },

        { "enemyHpMul", CF_FLOAT, &C.enemyHpMul, 0.05f, 9999999.f },
        { "enemySpeedMul", CF_FLOAT, &C.enemySpeedMul, 0.1f, 5.f },
        { "oneHitKill", CF_BOOL, &C.oneHitKill, 0, 1 },
        { "freezeEnemies", CF_BOOL, &C.freezeEnemies, 0, 1 },
        { "autoClear", CF_BOOL, &C.autoClear, 0, 1 },
        { "vacuumEnemies", CF_BOOL, &C.vacuumEnemies, 0, 1 },
        { "vacuumDist", CF_FLOAT, &C.vacuumDist, 1.5f, 15.f },
        { "vacuumIncludeBoss", CF_BOOL, &C.vacuumIncludeBoss, 0, 1 },
        { "vacuumKey", CF_INT, &C.vacuumKey, 0, 255 },

        { "godMode", CF_BOOL, &C.godMode, 0, 1 },
        { "skillNoCooldown", CF_BOOL, &C.skillNoCooldown, 0, 1 },
        { "infStamina", CF_BOOL, &C.infStamina, 0, 1 },
        { "playerSpeedMul", CF_FLOAT, &C.playerSpeedMul, 1.f, 20.f },
        { "jumpMul", CF_FLOAT, &C.jumpMul, 0.5f, 5.f },
        { "gravityScale", CF_FLOAT, &C.gravityScale, 0.1f, 2.f },
        { "infPoints", CF_BOOL, &C.infPoints, 0, 1 },
        { "timeScaleOn", CF_BOOL, &C.timeScaleOn, 0, 1 },
        { "timeScale", CF_FLOAT, &C.timeScale, 0.15f, 3.f },
        { "timeScaleKey", CF_INT, &C.timeScaleKey, 0, 255 },
        { "supplyMagnet", CF_BOOL, &C.supplyMagnet, 0, 1 },
        { "flyMode", CF_BOOL, &C.flyMode, 0, 1 },
        { "noclipMode", CF_BOOL, &C.noclipMode, 0, 1 },
        { "flySpeed", CF_FLOAT, &C.flySpeed, 2.f, 40.f },
        { "blinkMaxDist", CF_FLOAT, &C.blinkMaxDist, 10.f, 200.f },
        { "blinkKey", CF_INT, &C.blinkKey, 0, 255 },
        { "bookmarkKey", CF_INT, &C.bookmarkKey, 0, 255 },

        { "thirdPerson", CF_BOOL, &C.thirdPerson, 0, 1 },
        { "tpDist", CF_FLOAT, &C.tpDist, 1.f, 12.f },
        { "tpFov", CF_FLOAT, &C.tpFov, 45.f, 120.f },
        { "tpKey", CF_INT, &C.tpKey, 0, 255 },
        { "coopAllGod", CF_BOOL, &C.coopAllGod, 0, 1 },
        { "coopAutoRevive", CF_BOOL, &C.coopAutoRevive, 0, 1 },
        { "coopAllInfAmmo", CF_BOOL, &C.coopAllInfAmmo, 0, 1 },
        { "hostAntiFly", CF_BOOL, &C.hostAntiFly, 0, 1 },
        { "hostAntiCrash", CF_BOOL, &C.hostAntiCrash, 0, 1 },
        { "hostMaxEnemies", CF_INT, &C.hostMaxEnemies, 40, 250 },

        { "colEnemyBox", CF_HEX, &C.colEnemyBox, 0, 0xFFFFFF },
        { "colEnemyVis", CF_HEX, &C.colEnemyVis, 0, 0xFFFFFF },
        { "colEnemyOcc", CF_HEX, &C.colEnemyOcc, 0, 0xFFFFFF },
        { "colEnemyHead", CF_HEX, &C.colEnemyHead, 0, 0xFFFFFF },
        { "colEnemyRays", CF_HEX, &C.colEnemyRays, 0, 0xFFFFFF },
        { "colEnemyName", CF_HEX, &C.colEnemyName, 0, 0xFFFFFF },
        { "colEnemyHpBar", CF_HEX, &C.colEnemyHpBar, 0, 0xFFFFFF },
        { "colWepWall", CF_HEX, &C.colWepWall, 0, 0xFFFFFF },
        { "colWepDrop", CF_HEX, &C.colWepDrop, 0, 0xFFFFFF },
        { "colWepCrate", CF_HEX, &C.colWepCrate, 0, 0xFFFFFF },
        { "colWepMarket", CF_HEX, &C.colWepMarket, 0, 0xFFFFFF },
        { "colPropGunsmith", CF_HEX, &C.colPropGunsmith, 0, 0xFFFFFF },
        { "colPropCache", CF_HEX, &C.colPropCache, 0, 0xFFFFFF },
        { "colPropAmmo", CF_HEX, &C.colPropAmmo, 0, 0xFFFFFF },
        { "colPropTonic", CF_HEX, &C.colPropTonic, 0, 0xFFFFFF },
        { "colPropDrop", CF_HEX, &C.colPropDrop, 0, 0xFFFFFF },
        { "colPropExtra", CF_HEX, &C.colPropExtra, 0, 0xFFFFFF },
        { "colSkeleton", CF_HEX, &C.colSkeleton, 0, 0xFFFFFF },
        { "colOffscreen", CF_HEX, &C.colOffscreen, 0, 0xFFFFFF },
        { "colCrosshair", CF_HEX, &C.colCrosshair, 0, 0xFFFFFF },
        { "colTeammate", CF_HEX, &C.colTeammate, 0, 0xFFFFFF },
        { "colTeammateDown", CF_HEX, &C.colTeammateDown, 0, 0xFFFFFF },
    };
    return tbl;
}

enum class ConfigRead { Loaded, Missing, Invalid, Error };
inline ConfigRead ReadConfigFile(const wchar_t* path, bool validateOnly, bool requireAllKeys = true) {
    FILE* f = _wfopen(path, L"rb");
    if (!f) return errno == ENOENT ? ConfigRead::Missing : ConfigRead::Error;
    // Field pointers refer to live settings. Defer every assignment until EOF.
    struct Change { const CfgEntry* field; double value; };
    std::vector<Change> pending;
    bool valid = true;
    bool firstLine = true, marked = false, complete = false;
    std::vector<const void*> seen;
    char line[1024];
    for (int ch = fgetc(f); valid && ch != EOF; ch = fgetc(f)) {
        size_t n = 0;
        while (ch != EOF && ch != '\n') {
            if (!ch || n == sizeof(line) - 1) { valid = false; break; }
            line[n++] = (char)ch;
            ch = fgetc(f);
        }
        if (!valid) break;
        line[n] = 0;
        char* key = line;
        if (firstLine && n >= 3 && !memcmp(line, "\xEF\xBB\xBF", 3)) key += 3;
        firstLine = false;
        while (n > (size_t)(key - line) && strchr(" \t\r", line[n-1])) line[--n] = 0;
        key += strspn(key, " \t\r");
        if (!*key) continue;
        if (!strcmp(key, ";format=1")) {
            if (marked || !pending.empty()) { valid = false; break; }
            marked = true;
            continue;
        }
        if (!strcmp(key, ";complete")) {
            if (!marked || complete) { valid = false; break; }
            complete = true;
            continue;
        }
        if (*key == ';' || *key == '#') continue;
        // Only blank lines and comments may follow the end marker.
        if (complete) { valid = false; break; }
        if (!strcmp(key, "[DeadSectorMod]")) continue;
        char* eq = strchr(key, '=');
        if (!eq || eq == key) { valid = false; break; }
        char* val = eq + 1;
        while (eq > key && (eq[-1] == ' ' || eq[-1] == '\t')) --eq;
        *eq = 0;
        for (const auto& e : GetCfgTable()) {
            if (strcmp(key, e.key)) continue; // tolerate newer keys
            char* tail = nullptr;
            errno = 0;
            double value = e.kind == CF_FLOAT ? strtof(val, &tail)
                                              : (double)strtol(val, &tail, e.kind == CF_HEX ? 16 : 10);
            if (errno || tail == val || *tail || !std::isfinite(value) ||
                (e.kind == CF_BOOL && value != 0 && value != 1) ||
                (e.kind == CF_HEX && (value < 0 || value > 0xFFFFFF))) {
                valid = false;
                break;
            }
            if (std::find(seen.begin(), seen.end(), &e) == seen.end()) seen.push_back(&e);
            pending.push_back({&e, (std::max)((double)e.lo, (std::min)((double)e.hi, value))});
            break;
        }
    }
    bool readError = ferror(f) != 0;
    if (fclose(f) != 0) readError = true;
    if (readError) return ConfigRead::Error;
    if (!valid || pending.empty() || (marked && !complete)) return ConfigRead::Invalid;
    if (validateOnly) {
        if (requireAllKeys) return seen.size() == GetCfgTable().size() ? ConfigRead::Loaded : ConfigRead::Invalid;
        return ConfigRead::Loaded;
    }
    for (const auto& change : pending) {
        const auto& e = *change.field;
        if (e.kind == CF_BOOL) *(bool*)e.ptr = change.value != 0;
        else if (e.kind == CF_FLOAT) *(float*)e.ptr = (float)change.value;
        else *(int*)e.ptr = (int)change.value;
    }
    return ConfigRead::Loaded;
}

inline ConfigRead LoadConfig() {
    return ReadConfigFile(ConfigPath().c_str(), false, false);
}

inline bool SaveConfig(bool* backupFailed = nullptr) {
    if (backupFailed) *backupFailed = false;
    std::wstring dest = ConfigPath();
    // Keep the previous file intact until the new one has been flushed and closed.
    wchar_t temp[MAX_PATH]{};
    auto dir = dest.substr(0, dest.find_last_of(L'\\'));
    if (!GetTempFileNameW(dir.c_str(), L"cfg", 0, temp)) return false;
    FILE* f = _wfopen(temp, L"w");
    bool ok = f != nullptr;
    if (f) {
        ok = ok && fprintf(f, ";format=1\n[DeadSectorMod]\n") >= 0;
        for (const auto& e : GetCfgTable()) {
            if (e.kind == CF_BOOL) ok = ok && fprintf(f, "%s=%d\n", e.key, *(bool*)e.ptr ? 1 : 0) >= 0;
            else if (e.kind == CF_INT) ok = ok && fprintf(f, "%s=%d\n", e.key, *(int*)e.ptr) >= 0;
            else if (e.kind == CF_HEX) ok = ok && fprintf(f, "%s=%06X\n", e.key, (*(int*)e.ptr) & 0xFFFFFF) >= 0;
            else ok = ok && fprintf(f, "%s=%.4f\n", e.key, *(float*)e.ptr) >= 0;
        }
        ok = ok && fprintf(f, ";complete\n") >= 0;
        if (fclose(f) != 0) ok = false;
    }
    // Only complete, parseable files may replace the recovery copy.
    const std::wstring backup = dest + L".bak";
    const std::wstring staged = std::wstring(temp) + L".bak";
    if (ok) ok = (ReadConfigFile(temp, true, true) == ConfigRead::Loaded);
    bool rotate = ok && (ReadConfigFile(dest.c_str(), true, false) == ConfigRead::Loaded);
    if (rotate) ok = CopyFileW(dest.c_str(), staged.c_str(), TRUE) != FALSE;
    if (!ok || !MoveFileExW(temp, dest.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(temp);
        if (rotate && ok) DeleteFileW(staged.c_str());
        return false;
    }
    if (rotate && !MoveFileExW(staged.c_str(), backup.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        // The primary file is already committed. Keep the previous backup intact.
        DeleteFileW(staged.c_str());
        if (backupFailed) *backupFailed = true;
    }
    return true;
}

inline DWORD DeleteConfig() {
    const auto path = ConfigPath();
    if (DeleteFileW(path.c_str())) return ERROR_SUCCESS;
    return GetLastError();
}

inline void ResetConfigDefaults() {
    int lang = C.uiLang;
    C = Config{};
    C.uiLang = lang;
}

} // namespace ds_mod
