#pragma once
#include <cstdint>

// Verified against DeadSectorDemo-Win64-Shipping.exe
// Size: 152,339,968 bytes | Version: ++Milo+milo_main-CL-15448 (2026-12-06 14:21:01)
namespace ds {

// ---- Global RVAs ----
constexpr uintptr_t kRvaGNamesBlocks      = 0x89E9DD0; // FNamePool.Entries.Blocks[0]
constexpr uintptr_t kRvaGObjects          = 0x8AB8220; // FUObjectArray.ObjObjects (FChunkedFixedUObjectArray)
constexpr uintptr_t kRvaGWorld            = 0x8C442C8; // UWorld* GWorld
constexpr uintptr_t kRvaProcessEvent      = 0x1299DC0; // UObject::ProcessEvent (VTable index 72 / +0x240)
constexpr uintptr_t kRvaCheatShippingFlag = 0x8C8AE04; // uint8 bIsShipping checked by ZCheatComponent guard (0x50EAD80)
constexpr uintptr_t kRvaAbilityIgnoreCD   = 0x8C6E848; // uint8 GIgnoreAbilitySystemCooldowns (GAS CVar)

// ---- Key Native Function RVAs (CL-15448) ----
constexpr uintptr_t kRvaZEnemyForcedDeath      = 0x515C920; // void ZEnemy::ForcedDeath(void* cause)
constexpr uintptr_t kRvaZCharTick              = 0x5369480; // void ZCharacter::Tick(float dt)
constexpr uintptr_t kRvaPCTickActor            = 0x3CC5330; // void APlayerController::TickActor(...) — runs EVEN while ESC paused!
constexpr uintptr_t kRvaBodyApplyHit           = 0x4144B70; // void ZEnemyBodyVoxel::ApplyHit(body, hit, params, out, bSim)
constexpr uintptr_t kRvaZMoveGetMaxSpeed       = 0x534C660; // float ZCharacterMovementComponent::GetMaxSpeed()
constexpr uintptr_t kRvaZPSApplyDamage         = 0x53D8330; // void ZPlayerState::ApplyDamage(float dmg01, ...)
constexpr uintptr_t kRvaZPSSetHealth01         = 0x53DB870; // void ZPlayerState::SetHealth01(float newHp01) — ALL 17 damage/heal callers!
constexpr uintptr_t kRvaZWeaponServerFire      = 0x5A7ED90; // void ZWeaponComponent::ServerFire_Impl(ZShot* shot)
constexpr uintptr_t kRvaZWeaponFireOneShot     = 0x5A72C50; // void ZWeaponComponent::FireOneShot(double fireTime) — client raycast!
constexpr uintptr_t kRvaGetWeaponAmmoDef       = 0x59A7710; // MothAmmoDef* GetWeaponAmmoDef(ZWeaponDef* def, int32 energyOverride)
constexpr uintptr_t kRvaZMetaPickDraft         = 0x57A8880; // bool ZPlayerMetaComponent::ServerPickDraft_Core(int idx, int rev)
constexpr uintptr_t kRvaZMetaLookupUpgradeRow  = 0x41D15B0; // const ZFieldUpgradeRow* LookupUpgradeRow(uint8 id)
constexpr uintptr_t kRvaZMetaApplyUpgradeRow   = 0x41CF280; // void ApplyUpgradeRow(void* modStats, const ZFieldUpgradeRow* row)
constexpr uintptr_t kRvaZMetaRefreshMods       = 0x579D700; // void ZPlayerMetaComponent::RefreshAndRep()
constexpr uintptr_t kRvaZMetaOfferDraft        = 0x57AB750; // void ZPlayerMetaComponent::OfferDraft(int round)
constexpr uintptr_t kRvaZCheatSetHealth        = 0x53A4820; // ZCheatComponent::ServerSetHealth_Impl(bool bOn, int tag)
constexpr uintptr_t kRvaZCheatSetAmmo          = 0x53A40D0; // ZCheatComponent::ServerSetAmmo_Impl(bool bOn, int tag)
constexpr uintptr_t kRvaZCheatSpawn            = 0x53A4C00; // ZCheatComponent::ServerSpawn_Impl(FName id, int tag)
constexpr uintptr_t kRvaZCheatGive             = 0x53A3730; // ZCheatComponent::ServerGive_Impl(FName id, int tag)
constexpr uintptr_t kRvaAbilityCheatCore       = 0x5006C90; // void ZClassAbilityComponent::ServerCheat_Core(u8 cmd, int arg) [1=Ult, 2=ResetCD]
constexpr uintptr_t kRvaAbilitySetUltCharge    = 0x502ADC0; // void ZClassAbilityComponent::SetUltimateCharge(float charge01)
constexpr uintptr_t kRvaArsenalGetOrCreate     = 0x59B2E00; // ZArsenalKit* GetOrCreateArsenalKit(ZPlayerState* ps)
constexpr uintptr_t kRvaArsenalAddGrenades     = 0x59A6DD0; // int32 ZArsenalKit::AddGrenades(int32 delta)
constexpr uintptr_t kRvaSpawnParamsCtor        = 0x3F84F00; // void FActorSpawnParameters::FActorSpawnParameters()
constexpr uintptr_t kRvaWorldSpawnActor        = 0x3A2BA60; // AActor* UWorld::SpawnActor(UClass*, const FTransform*, const FActorSpawnParameters&)
constexpr uintptr_t kRvaActorFinishSpawning    = 0x3466990; // void AActor::FinishSpawning(const FTransform&, bool bIsDef, FComponentInstanceDataCache*, u8 mode)
constexpr uintptr_t kRvaAirCrateStaticClass    = 0x4D80730; // UClass* ZAirCrate::StaticClass()
constexpr uintptr_t kRvaAirCrateInitLoot       = 0x583EEA0; // void ZAirCrate::InitLoot(u8 mode, int32 seed)
constexpr uintptr_t kRvaAirCrateConfigureFall  = 0x5858A20; // void ZAirCrate::ConfigureFall(FName evId, i32 round, i32 tier, Vec3* from, Vec3* site, d fallAt, d fallS, FName snd, d lifeS)
constexpr uintptr_t kRvaSupplyDropStaticClass  = 0x50604E0; // UClass* ZSupplyDrop::StaticClass()
constexpr uintptr_t kRvaSupplyDropInit         = 0x508F700; // void ZSupplyDrop::Init(u8 kind 0..6)
constexpr uintptr_t kRvaRunEventsGetConfig     = 0x41B1B30; // const void* GetRunEventsConfig()
constexpr uintptr_t kRvaActorSetEnableCol      = 0x3477370; // void AActor::SetActorEnableCollision(bool bEnable)
constexpr uintptr_t kRvaProjectWorldToScreen   = 0x38E9190; // bool UGameplayStatics::ProjectWorldToScreen(PC*, FVector*, FVector2D*, bool)

// ---- Key Native VTable Byte Offsets (CL-15448) ----
constexpr uint32_t kVOffActorGetBounds         = 0x0358; // void AActor::GetActorBounds(bool bOnlyCol, FVector& Orig, FVector& Ext, bool bChild)
constexpr uint32_t kVOffMoveSetMode            = 0x0650; // void UCharacterMovementComponent::SetMovementMode(uint8 mode, uint8 custom)
constexpr uint32_t kVOffGSGetWorldTime         = 0x0768; // double AGameStateBase::GetServerWorldTimeSeconds()
constexpr uint32_t kVOffPrimSetColEnabled      = 0x0778; // void UPrimitiveComponent::SetCollisionEnabled(uint8 newType)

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
constexpr uint32_t kWorldTimeSeconds       = 0x0840; // double UWorld::TimeSeconds
constexpr uint32_t kLevelActors            = 0x00A0; // TArray<AActor*>

constexpr uint32_t kActorFlags60           = 0x0060; // bit 0x80 = bHidden
constexpr uint32_t kActorOwner             = 0x0160;
constexpr uint32_t kActorRole              = 0x0170; // 3 = ROLE_Authority
constexpr uint32_t kActorRootComp          = 0x01C0;

constexpr uint32_t kSceneBounds            = 0x0118; // FBoxSphereBounds: Origin(Vec3), BoxExtent(Vec3), SphereRadius(double)
constexpr uint32_t kSceneRelLocation       = 0x0150; // FVector (double x3)
constexpr uint32_t kSceneRelRotation       = 0x0168; // FRotator (double x3)
constexpr uint32_t kSceneRelScale          = 0x0180; // FVector (double x3)
constexpr uint32_t kSceneCompToWorld       = 0x01F0; // FTransform: Quat(0x20), Trans(0x18)@+0x20, Scale@+0x40
constexpr uint32_t kCapsuleHalfHeight      = 0x0550; // float
constexpr uint32_t kCapsuleRadius          = 0x0554; // float
constexpr uint32_t kBoxExtent              = 0x0550; // FVector (double x3) on UBoxComponent / ZHitBoxComponent

// ---- PlayerController / Camera / Character / Movement ----
constexpr uint32_t kControllerPlayerState  = 0x02C0; // AController::PlayerState (verified CL-15448)
constexpr uint32_t kPawnPlayerState        = 0x02D8; // APawn::PlayerState (verified CL-15448)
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
constexpr uint32_t kCharHealth             = 0x079C; // float
constexpr uint32_t kCharMaxHealth          = 0x07A0; // float
constexpr uint32_t kCharShoulderCam        = 0x0F18; // ZShoulderView* (CL-15448)

constexpr uint32_t kMoveVelocity           = 0x00E0; // FVector (double x3)
constexpr uint32_t kMoveGravityScale       = 0x01B0; // float
constexpr uint32_t kMoveJumpZVel           = 0x01B8; // float
constexpr uint32_t kMoveMode               = 0x0241; // uint8 (1=Walking, 5=Flying)
constexpr uint32_t kMoveMaxWalkSpeed       = 0x0288; // float
constexpr uint32_t kMoveMaxWalkCrouched    = 0x028C; // float
constexpr uint32_t kMoveMaxFlySpeed        = 0x0294; // float
constexpr uint32_t kMoveCheatFlying        = 0x0565; // bool bit
constexpr uint32_t kMoveSprintSpeed        = 0x0FD8; // float (CL-15448 ZCharacterMovementComponent)
constexpr uint32_t kMoveSpeedScale         = 0x111C; // float speed multiplier (CL-15448)

// ---- PlayerState / GameState / PlayerMeta ----
constexpr uint32_t kPSPoints               = 0x0388; // int32
constexpr uint32_t kPSDowned               = 0x0394; // bool
constexpr uint32_t kPSHealth01             = 0x0398; // float
constexpr uint32_t kPSPlayerName           = 0x0350; // APlayerState::PlayerNamePrivate (verified)

constexpr uint32_t kGSPlayerArray          = 0x02D0; // AGameStateBase::PlayerArray (verified)
constexpr uint32_t kGSRound                = 0x03F0; // int32 (CL-15448)
constexpr uint32_t kGSEnemiesLeft          = 0x0408; // int32 (CL-15448)
constexpr uint32_t kGSRoundEnemies         = 0x040C; // int32 (CL-15448)
constexpr uint32_t kGSFieldPower           = 0x0584; // bool  (CL-15448)

constexpr uint32_t kMetaTotalPicked        = 0x01C0; // int32 (CL-15448)
constexpr uint32_t kMetaDraft              = 0x0278; // ZDraftOffer: +0x00 Rev, +0x08 TArray<u8> Offers (+0x280), +0x18 Picked (+0x290), +0x20 Pending (+0x298)
constexpr uint32_t kMetaDraftOffers        = 0x0280; // TArray<uint8> Offers (ptr, num@+0x288, max@+0x28C)
constexpr uint32_t kMetaDraftPicked        = 0x0290; // int32 Picked (-1 when unpicked)
constexpr uint32_t kMetaDraftPendingNum    = 0x02A0; // int32 PendingRounds.Num
constexpr uint32_t kMetaModStats           = 0x0468; // active upgrade stat accumulator (CL-15448)
constexpr uint32_t kMetaUpgradeStacks      = 0x05A0; // int32[33] stack count per upgrade ID (CL-15448)
constexpr uint32_t kMetaPickedHistory      = 0x0640; // TArray<uint8> (CL-15448)

// ---- ZEnemy (size 0x8DA0 in CL-15448) ----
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
constexpr uint32_t kEnemyMaxHPMirror       = 0x196C; // int32 milli-HP mirror max
constexpr uint32_t kBodyCurHPOff           = 0x07E8; // CurHP inside BodyState (ZEnemy + 0x900)
constexpr uint32_t kHitDescPowerOff        = 0x001A; // uint16 Power inside ZVoxelHitDesc (0x4144B70 rdx)

// ---- Boss Direct BodyBox, Visual Component Arrays & Rep Offsets (verified live CL-15448) ----
constexpr uint32_t kAmalgamBodyBox         = 0x0348; // UBoxComponent*
constexpr uint32_t kAmalgamDmcRefs         = 0x0370; // TArray<UDynamicMeshComponent*>
constexpr uint32_t kAmalgamHp255           = 0x03CC; // uint8 Rep.Hp255 (Rep@0x3C8 + 0x04)
constexpr uint32_t kAmalgamDead            = 0x0408; // bool  Rep.bDead (Rep@0x3C8 + 0x40)
constexpr uint32_t kMeatWagonBodyBox       = 0x0350; // UBoxComponent*
constexpr uint32_t kMeatWagonDmcRefs       = 0x0380; // TArray<UDynamicMeshComponent*>
constexpr uint32_t kMeatWagonHp255         = 0x0398; // uint8 Rep.Hp255 (Rep@0x398 + 0x00)
constexpr uint32_t kMeatWagonDead          = 0x039F; // bool  Rep.bDead (Rep@0x398 + 0x07)
constexpr uint32_t kCentipedeBox           = 0x0338; // UBoxComponent*
constexpr uint32_t kCentipedeSegments      = 0x0438; // TArray<UObject*>
constexpr uint32_t kCentipedeDead          = 0x03E2; // bool  Rep.bDead (Rep@0x358 + 0x8A)
constexpr uint32_t kTurncoatBodyBox        = 0x0358; // UBoxComponent*
constexpr uint32_t kTurncoatDmcRefs        = 0x0388; // TArray<UDynamicMeshComponent*>
constexpr uint32_t kTurncoatHp255          = 0x03A8; // uint8 Rep.Hp255 (Rep@0x3A0 + 0x08)
constexpr uint32_t kTurncoatDead           = 0x03AD; // bool  Rep.bDead (Rep@0x3A0 + 0x0D)
constexpr uint32_t kMusterBodyBox          = 0x0350; // UBoxComponent*
constexpr uint32_t kMusterDmcRefs          = 0x0380; // TArray<UDynamicMeshComponent*>
constexpr uint32_t kMusterHp255            = 0x03A0; // uint8 Rep.Hp255 (Rep@0x398 + 0x08)
constexpr uint32_t kMusterDead             = 0x03A2; // bool  Rep.bDead (Rep@0x398 + 0x0A)
constexpr uint32_t kBloodSeedBodyBox       = 0x02D8; // UBoxComponent*
constexpr uint32_t kBloodSeedDmcRefs       = 0x02E0; // TArray<UDynamicMeshComponent*>
constexpr uint32_t kBloodSeedHp255         = 0x0308; // uint8 Rep.Hp255 (Rep@0x308 + 0x00)
constexpr uint32_t kBloodSeedDead          = 0x0309; // bool  Rep.bDead (Rep@0x308 + 0x01)
constexpr uint32_t kRudolphaBodyBox        = 0x0348; // UBoxComponent*
constexpr uint32_t kRudolphaDmcRefs        = 0x0370; // TArray<UDynamicMeshComponent*>
constexpr uint32_t kRudolphaHp255          = 0x0389; // uint8 Rep.Hp255 (Rep@0x388 + 0x01)
constexpr uint32_t kRudolphaDead           = 0x038B; // bool  Rep.bDead (Rep@0x388 + 0x03)
constexpr uint32_t kMesterIsms             = 0x0470; // TArray<UInstancedStaticMeshComponent*>
constexpr uint32_t kMesterWormCaps         = 0x0490; // TArray<UCapsuleComponent*>
constexpr uint32_t kEnemyPartsTransBase    = 0x2290; // 11 body parts FTransform (Quat@+0, Trans@+0x20, Scale@+0x40), stride 0x100
constexpr uint32_t kEnemyPartsBase         = 0x22B0; // 11 body parts world positions, stride 0x100 (double x3)
constexpr uint32_t kEnemyPartStride        = 0x0100;
constexpr uint32_t kEnemyHitCacheBase      = 0x84A0; // 11 live hitbox FTransform cache (stride 0x60, Trans@+0x20)
constexpr uint32_t kEnemyHitCacheStride    = 0x0060;
// Verified EZBodyPart enum order in CL-15448: 0=Torso, 1=Head, 2..9=Limbs, 10=Pelvis!
constexpr int      kEnemyPartTorso         = 0;
constexpr int      kEnemyPartHead          = 1;      // Tracks exact head world pos on standing AND short-leg crawlers!
constexpr int      kEnemyPartPelvis        = 10;
constexpr uint32_t kEnemyLifeState         = 0x78F0; // EZEnemyLife: 0=Alive, 2=Entering, 4=Dead/Corpse (CL-15448)
constexpr uint32_t kEnemyMoveSpeed         = 0x7D10; // float base walk/crawl speed (CL-15448)

// ---- ZWeaponComponent FireOneShot aim-interpolation state (verified CL-15448 0x5A72C50) ----
constexpr uint32_t kWepCompStartLoc        = 0x0280; // FVector (double x3)
constexpr uint32_t kWepCompEndLoc          = 0x0298; // FVector (double x3)
constexpr uint32_t kWepCompStartQuat       = 0x02B0; // FQuat (double x4)
constexpr uint32_t kWepCompEndQuat         = 0x02D0; // FQuat (double x4)
constexpr uint32_t kWepCompDeltaQuat       = 0x02F0; // FQuat (double x4)
constexpr uint32_t kWepCompHasPrev         = 0x0310; // uint8
constexpr uint32_t kWepCompRecoilCnt       = 0x0488; // int32 active recoil entries

// ---- Weapons & Pickups & Props ----
constexpr uint32_t kWepCompLoadout         = 0x0100; // TArray<ZWeaponDef*>
constexpr uint32_t kWepCompAmmo            = 0x0120; // TArray<ZAmmoSlot> (elem size 0x0C: int32 Mag, int32 Reserve, u8 FireMode, u8 Reloads)
constexpr uint32_t kWepCompCurrentSlot     = 0x0130; // uint8
constexpr uint32_t kWepCompReloading       = 0x0131; // bool

constexpr uint32_t kWepDefId               = 0x0030; // FName
constexpr uint32_t kWepDefDisplayName      = 0x0038; // FText
constexpr uint32_t kWepDefFamily           = 0x0048; // FName (Pistol/Smg/Rifle/Shotgun/Sniper/Lmg/Special/Melee/Thrown)
constexpr uint32_t kWepDefFireModel        = 0x0060; // uint8 (0=Ballistic, 1=Projectile, 2=Melee, 3=Thrown, 4=Beam)
constexpr uint32_t kWepDefDamage           = 0x0074; // float
constexpr uint32_t kWepDefRpm              = 0x007C; // float
constexpr uint32_t kWepDefElementChance    = 0x00B4; // float
constexpr uint32_t kWepDefProjSpeed        = 0x00BC; // float ZProjectileSpec::SpeedCmS (FireModel == 1)
constexpr uint32_t kWepDefProjGravity      = 0x00C0; // float ZProjectileSpec::GravityScale (FireModel == 1)
constexpr uint32_t kAmmoDefMuzzleVel       = 0x003C; // float MothAmmoDef::MuzzleVelocity (m/s)
constexpr uint32_t kAmmoDefRetained100m    = 0x0040; // float MothAmmoDef::VelocityRetainedAt100m
constexpr uint32_t kAmmoDefFlightScale     = 0x0048; // float MothAmmoDef::FlightScale (effSpeed = MuzzleVel * FlightScale * 100 cm/s)
constexpr uint32_t kAmmoDefSyncWindow      = 0x004C; // float MothAmmoDef::SyncWindowSeconds (~0.050s)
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

// ---- ZClassAbilityComponent & ZArsenalKit (verified live CL-15448) ----
constexpr uint32_t kAbilitySlots           = 0x1450; // TArray<ZSkillSlotNet> (stride 0x20: double FullAt@+0x00)
constexpr uint32_t kAbilityAttributes      = 0x1488; // ZClassAttributeSet*
constexpr uint32_t kAttrUltChargeCur       = 0x0044; // UltimateCharge (+0x38) -> CurrentValue (+0x0C)
constexpr uint32_t kArsenalGrenades        = 0x00D8; // int32 Grenades
constexpr uint32_t kArsenalMaxGrenades     = 0x00DC; // int32 MaxGrenades

} // namespace ds
