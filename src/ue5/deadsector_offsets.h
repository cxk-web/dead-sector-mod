#pragma once
#include <cstdint>

// Verified against DeadSectorDemo-Win64-Shipping.exe
// Size: 144,729,600 bytes | Version: ++Milo+milo_main-CL-14783 (2026-12-06)
namespace ds {

// ---- Global RVAs ----
constexpr uintptr_t kRvaGNamesBlocks      = 0x82EAA90; // FNamePool.Entries.Blocks[0]
constexpr uintptr_t kRvaGObjects          = 0x83B8AA0; // FUObjectArray.ObjObjects (FChunkedFixedUObjectArray)
constexpr uintptr_t kRvaGWorld            = 0x8542DA8; // UWorld* GWorld
constexpr uintptr_t kRvaProcessEvent      = 0x12661A0; // UObject::ProcessEvent (VTable index 72 / +0x240)
constexpr uintptr_t kRvaCheatShippingFlag = 0x85872F4; // uint8 bIsShipping checked by ZCheatComponent guard (0x4E49800)

// ---- Key Native Function RVAs ----
constexpr uintptr_t kRvaZEnemyForcedDeath      = 0x4EB35D0; // void ZEnemy::ForcedDeath(void* cause)
constexpr uintptr_t kRvaZEnemyTick             = 0x4EDD2B0; // void ZEnemy::Tick(float dt)
constexpr uintptr_t kRvaZCharTick              = 0x5080910; // void ZCharacter::Tick(float dt)
constexpr uintptr_t kRvaZWeaponServerFire      = 0x56D95E0; // void ZWeaponComponent::ServerFire_Impl(ZShot* shot)
constexpr uintptr_t kRvaZWeaponTryFireOnce     = 0x56E9B20; // bool ZWeaponComponent::TryFireOnce()
constexpr uintptr_t kRvaZMetaPickDraft         = 0x547B730; // void ZPlayerMetaComponent::ServerPickDraft_Impl(int idx, int rev)
constexpr uintptr_t kRvaZMetaLookupUpgradeRow  = 0x3FD1D10; // const ZFieldUpgradeRow* LookupUpgradeRow(uint8 id)
constexpr uintptr_t kRvaZMetaApplyUpgradeRow   = 0x3FC7E40; // void ApplyUpgradeRow(void* modStats, const ZFieldUpgradeRow* row)
constexpr uintptr_t kRvaZMetaRefreshMods       = 0x5468E90; // void ZPlayerMetaComponent::RefreshAndRep()
constexpr uintptr_t kRvaZMetaOfferDraft        = 0x547FBD0; // void ZPlayerMetaComponent::OfferDraft(int round)
constexpr uintptr_t kRvaZCheatSetHealth        = 0x50B8820; // ZCheatComponent::ServerSetHealth_Impl(bool bOn, int tag)
constexpr uintptr_t kRvaZCheatSetAmmo          = 0x50B82B0; // ZCheatComponent::ServerSetAmmo_Impl(bool bOn, int tag)
constexpr uintptr_t kRvaZCheatSpawn            = 0x50B8DA0; // ZCheatComponent::ServerSpawn_Impl(FName id, int tag)
constexpr uintptr_t kRvaZCheatGive             = 0x50B78F0; // ZCheatComponent::ServerGive_Impl(FName id, int tag)

// ---- FUObjectArray / UObject / UStruct / FField ----
constexpr uint32_t kFUObjectItemStride     = 0x18;
constexpr uint32_t kFUObjectItemObjOff     = 0x08;
constexpr uint32_t kGObjectsNumElemsOff    = 0x14;
constexpr uint32_t kGObjectsNumChunksOff   = 0x1C;
constexpr uint32_t kUObjFlagsOff           = 0x08;
constexpr uint32_t kUObjIndexOff           = 0x0C;
constexpr uint32_t kUObjClassOff           = 0x10;
constexpr uint32_t kUObjNameOff            = 0x18; // FName { int32 CompIdx, int32 Number }
constexpr uint32_t kUObjOuterOff           = 0x20;
constexpr uint32_t kUFieldNextOff          = 0x28;
constexpr uint32_t kUStructSuperOff        = 0x40;
constexpr uint32_t kUStructChildrenOff     = 0x48;
constexpr uint32_t kUStructChildPropsOff   = 0x50;
constexpr uint32_t kUStructPropSizeOff     = 0x58;
constexpr uint32_t kUFuncFlagsOff          = 0xB0;
constexpr uint32_t kUFuncExecOff           = 0xD8;
constexpr uint32_t kProcessEventVIdx       = 72;

// ---- UWorld / ULevel / AActor / Components ----
constexpr uint32_t kWorldPersistentLevel   = 0x0030;
constexpr uint32_t kWorldAuthorityGameMode = 0x01A8;
constexpr uint32_t kWorldGameState         = 0x01B0;
constexpr uint32_t kWorldLevels            = 0x01C8;
constexpr uint32_t kWorldGameInstance      = 0x0228;
constexpr uint32_t kLevelActors            = 0x00A0; // TArray<AActor*>

constexpr uint32_t kActorFlags60           = 0x0060; // bit 0x80 = bHidden
constexpr uint32_t kActorOwner             = 0x0160;
constexpr uint32_t kActorRole              = 0x0170; // 3 = ROLE_Authority
constexpr uint32_t kActorRootComp          = 0x01C0;

constexpr uint32_t kSceneRelLocation       = 0x0150; // FVector (double x3)
constexpr uint32_t kSceneRelRotation       = 0x0168; // FRotator (double x3)
constexpr uint32_t kSceneRelScale          = 0x0180; // FVector (double x3)
constexpr uint32_t kSceneCompToWorld       = 0x01F0; // FTransform: Quat(0x20), Trans(0x18)@+0x20, Scale@+0x40
constexpr uint32_t kCapsuleHalfHeight      = 0x0550; // float
constexpr uint32_t kCapsuleRadius          = 0x0554; // float
constexpr uint32_t kBoxExtent              = 0x0550; // FVector (double x3) on UBoxComponent / ZHitBoxComponent

// ---- PlayerController / Camera / Character / Movement ----
constexpr uint32_t kPCPlayer               = 0x0358;
constexpr uint32_t kPCAcknowledgedPawn     = 0x0360;
constexpr uint32_t kPCMyHUD                = 0x0368;
constexpr uint32_t kPCCameraManager        = 0x0370;
constexpr uint32_t kPCControlRot           = 0x0330; // AController::ControlRotation (verified)
constexpr uint32_t kPCIsLocal              = 0x06D4;
constexpr uint32_t kCamCachePOV            = 0x1570; // FMinimalViewInfo: Loc(0x00, 3d), Rot(0x18, 3d), FOV(0x30, float)

constexpr uint32_t kCharMesh               = 0x0338;
constexpr uint32_t kCharMovement           = 0x0340;
constexpr uint32_t kCharCapsule            = 0x0348;
constexpr uint32_t kCharCamera             = 0x0680;
constexpr uint32_t kCharWeaponComp         = 0x06A0;
constexpr uint32_t kCharFirstPersonGun     = 0x06B0;
constexpr uint32_t kCharThirdPersonGun     = 0x06B8;
constexpr uint32_t kCharSoldierBody        = 0x06D0;
constexpr uint32_t kCharHealth             = 0x079C; // float (verified live: 110.0)
constexpr uint32_t kCharMaxHealth          = 0x07A0; // float (verified live: 110.0)
constexpr uint32_t kCharShoulderCam        = 0x0CA8; // ZShoulderView*

constexpr uint32_t kMoveGravityScale       = 0x01B0; // float
constexpr uint32_t kMoveJumpZVel           = 0x01B8; // float
constexpr uint32_t kMoveMode               = 0x0241; // uint8 (1=Walking, 5=Flying)
constexpr uint32_t kMoveMaxWalkSpeed       = 0x0288; // float
constexpr uint32_t kMoveMaxWalkCrouched    = 0x028C; // float
constexpr uint32_t kMoveMaxFlySpeed        = 0x0294; // float
constexpr uint32_t kMoveCheatFlying        = 0x0565; // bool bit

// ---- PlayerState / GameState / PlayerMeta ----
constexpr uint32_t kPSPoints               = 0x0388; // int32
constexpr uint32_t kPSDowned               = 0x0394; // bool
constexpr uint32_t kPSHealth01             = 0x0398; // float
constexpr uint32_t kPSPlayerName           = 0x0350; // APlayerState::PlayerNamePrivate (verified)

constexpr uint32_t kGSPlayerArray          = 0x02D0; // AGameStateBase::PlayerArray (verified)
constexpr uint32_t kGSRound                = 0x03D8; // int32
constexpr uint32_t kGSEnemiesLeft          = 0x03F0; // int32
constexpr uint32_t kGSRoundEnemies         = 0x03F4; // int32
constexpr uint32_t kGSFieldPower           = 0x0544; // bool

constexpr uint32_t kMetaDraft              = 0x0218; // ZDraftOffer { int32 Rev, int32 Round, TArray<uint8> Offers (+0x220), int32 Picked (+0x230), TArray<int32> Queue (+0x238) }
constexpr uint32_t kMetaModStats           = 0x03B8; // active upgrade stat accumulator
constexpr uint32_t kMetaUpgradeStacks      = 0x04F0; // int32[33] stack count per upgrade ID
constexpr uint32_t kMetaPickedHistory      = 0x0590; // TArray<uint8>

// ---- ZEnemy (size 0x82B0) ----
constexpr uint32_t kEnemySpawnInfo         = 0x0340; // ZEnemySpawnInfo (Kind @ +0x34B, HpPm @ +0x34C, SpdPm @ +0x34E)
constexpr uint32_t kEnemyForcedDeath       = 0x0398; // bool
constexpr uint32_t kEnemyDeathMode         = 0x0468; // uint8 (0=not dead)
constexpr uint32_t kEnemyCapsule           = 0x0508; // UCapsuleComponent* (90cm standing, 36cm short-leg!)
constexpr uint32_t kEnemyPoseMesh          = 0x0510; // USkeletalMeshComponent*
constexpr uint32_t kEnemyCrowdMove         = 0x0518; // ZCrowdMovement*
constexpr uint32_t kEnemyHitBox            = 0x0530; // ZHitBoxComponent* (live tight OBB for standing & short-leg!)
constexpr uint32_t kEnemyCurHP             = 0x10E8; // int32 milli-HP (84200 = 84.2 HP, 0 when dead)
constexpr uint32_t kEnemyMaxHP             = 0x10EC; // int32 milli-HP
constexpr uint32_t kEnemyCurHPMirror       = 0x1968; // int32 milli-HP mirror
constexpr uint32_t kEnemyPartsBase         = 0x22B0; // 11 body parts world positions, stride 0x100 (double x3)
constexpr uint32_t kEnemyPartStride        = 0x0100;
constexpr int      kEnemyPartPelvis        = 0;
constexpr int      kEnemyPartHead          = 1;      // Tracks exact head world pos on standing AND short-leg crawlers!
constexpr int      kEnemyPartChest         = 10;
constexpr uint32_t kEnemyLifeState         = 0x6F90; // EZEnemyLife: 0=Alive, 2=Entering, 4=Dead/Corpse
constexpr uint32_t kEnemyMoveSpeed         = 0x73B0; // float base walk/crawl speed

// ---- Weapons & Pickups & Props ----
constexpr uint32_t kWepCompLoadout         = 0x0100; // TArray<ZWeaponDef*>
constexpr uint32_t kWepCompAmmo            = 0x0120; // TArray<ZAmmoSlot> (elem size 0x0C: int32 Mag, int32 Reserve, u8 FireMode, u8 Reloads)
constexpr uint32_t kWepCompCurrentSlot     = 0x0130; // uint8
constexpr uint32_t kWepCompReloading       = 0x0131; // bool

constexpr uint32_t kWepDefId               = 0x0030; // FName
constexpr uint32_t kWepDefDisplayName      = 0x0038; // FText
constexpr uint32_t kWepDefFamily           = 0x0048; // FName (Pistol/Smg/Rifle/Shotgun/Sniper/Lmg/Special/Melee/Thrown)
constexpr uint32_t kWepDefDamage           = 0x0074; // float
constexpr uint32_t kWepDefRpm              = 0x007C; // float
constexpr uint32_t kWepDefElementChance    = 0x00B4; // float
constexpr uint32_t kWepDefSpreadRad        = 0x01B0; // float
constexpr uint32_t kWepDefAdsSpreadScale   = 0x01B4; // float
constexpr uint32_t kWepDefRecoilRad        = 0x01B8; // float
constexpr uint32_t kWepDefMagSize          = 0x01E0; // int32
constexpr uint32_t kWepDefReserveMax       = 0x01E4; // int32
constexpr uint32_t kWepDefReloadSeconds    = 0x01E8; // float
constexpr uint32_t kWepDefPrice            = 0x01F0; // int32
constexpr uint32_t kWepDefIsTool           = 0x0208; // bool

constexpr uint32_t kWallBuyDef             = 0x02D8; // ZWeaponDef*
constexpr uint32_t kGunDropDef             = 0x02D0; // ZWeaponDef*
constexpr uint32_t kGunDropTaken           = 0x02E8; // bool
constexpr uint32_t kSupplyCrateOpens       = 0x02D4; // int32
constexpr uint32_t kBlackMarketPhase       = 0x02C8; // uint8
constexpr uint32_t kLootCacheWallCache     = 0x02D0; // bool bWallCache
constexpr uint32_t kLootCacheLooted        = 0x02D8; // bool bLooted
constexpr uint32_t kAirCratePresent        = 0x03C0; // bool bPresent

constexpr uint32_t kUpgradesAssetRows      = 0x0060; // ZUpgradesAsset + 0x28(Rules) + 0x38(Upgrades) -> TArray<ZFieldUpgradeRow> (stride 0x38)
constexpr uint32_t kCheatInfAmmo           = 0x00C8; // bool
constexpr uint32_t kCheatInfHealth         = 0x00C9; // bool

} // namespace ds
