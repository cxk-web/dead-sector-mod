#pragma once
#include <cstdint>

// Verified against DeadSectorDemo-Win64-Shipping.exe
// Size: 155,212,288 bytes | Version: ++Milo+milo_main-CL-16282 (Steam BuildID 27313529, 2026-12-11 20:48)
namespace ds {

// ---- Global RVAs (CL-16282) ----
constexpr uintptr_t kRvaGNamesBlocks      = 0x8C8C2D0; // FNamePool.Entries.Blocks[0] (FNamePool @ 0x8C8C2C0 + 0x10)
constexpr uintptr_t kRvaGObjects          = 0x8D5A720; // FUObjectArray.ObjObjects (FChunkedFixedUObjectArray)
constexpr uintptr_t kRvaGWorld            = 0x8EE8208; // UWorld* GWorld
constexpr uintptr_t kRvaProcessEvent      = 0x12A4D60; // UObject::ProcessEvent (VTable index 72 / +0x240)
constexpr uintptr_t kRvaCheatShippingFlag = 0x8F2FBC4; // uint8 bIsShipping checked by ZCheatComponent guard (0x51A58F0)
constexpr uintptr_t kRvaAbilityIgnoreCD   = 0x8F12870; // uint8 GIgnoreAbilitySystemCooldowns (GAS CVar)

// ---- Key Native Function RVAs (CL-16282) ----
constexpr uintptr_t kRvaZEnemyForcedDeath      = 0x5DC1920; // void ZEnemy::ForcedDeath(void* cause)
constexpr uintptr_t kRvaZCharTick              = 0x5438880; // void ZCharacter::Tick(float dt)
constexpr uintptr_t kRvaPCTickActor            = 0x3D37D10; // void APlayerController::TickActor(...) — runs EVEN while ESC paused!
constexpr uintptr_t kRvaBodyApplyHit           = 0x41B9CE0; // void ZEnemyBodyVoxel::ApplyHit(body, hit, params, out, bSim)
constexpr uintptr_t kRvaZMoveGetMaxSpeed       = 0x54555F0; // float ZCharacterMovementComponent::GetMaxSpeed()
constexpr uintptr_t kRvaZPSApplyDamage         = 0x54C5430; // void ZPlayerState::ApplyDamage(float dmg01, ...)
constexpr uintptr_t kRvaZPSSetHealth01         = 0x54C7890; // void ZPlayerState::SetHealth01(float newHp01) — ALL damage/heal callers!
constexpr uintptr_t kRvaZWeaponServerFire      = 0x5C3DD00; // void ZWeaponComponent::ServerFire_Impl(ZShot* shot)
constexpr uintptr_t kRvaZWeaponFireOneShot     = 0x5C35D60; // void ZWeaponComponent::FireOneShot(double fireTime) — client raycast!
constexpr uintptr_t kRvaZWeaponGiveWeapon      = 0x5C44E50; // int32 ZWeaponComponent::GiveWeapon(ZWeaponDef* def) — Host Authority!
constexpr uintptr_t kRvaGetWeaponAmmoDef       = 0x5B3BC40; // MothAmmoDef* GetWeaponAmmoDef(ZWeaponDef* def, int32 energyOverride)
constexpr uintptr_t kRvaZMetaPickDraft         = 0x593A9D0; // bool ZPlayerMetaComponent::ServerPickDraft_Core(int idx, int rev)
constexpr uintptr_t kRvaZMetaLookupUpgradeRow  = 0x4247990; // const ZFieldUpgradeRow* LookupUpgradeRow(uint8 id)
constexpr uintptr_t kRvaZMetaApplyUpgradeRow   = 0x4245660; // void ApplyUpgradeRow(void* modStats, const ZFieldUpgradeRow* row)
constexpr uintptr_t kRvaZMetaRefreshMods       = 0x59329B0; // void ZPlayerMetaComponent::RefreshAndRep()
constexpr uintptr_t kRvaZMetaRebuildModStats   = 0x593C4C0; // void ZPlayerMetaComponent::RebuildModStats() — preserves class/permanent perks!
constexpr uintptr_t kRvaZMetaOfferDraft        = 0x593DC90; // void ZPlayerMetaComponent::OfferDraft(int round)
constexpr uintptr_t kRvaZCheatSetHealth        = 0x5469FD0; // ZCheatComponent::ServerSetHealth_Impl(bool bOn, int tag)
constexpr uintptr_t kRvaZCheatSetAmmo          = 0x54697B0; // ZCheatComponent::ServerSetAmmo_Impl(bool bOn, int tag)
constexpr uintptr_t kRvaZCheatSpawn            = 0x546A920; // ZCheatComponent::ServerSpawn_Impl(FName id, int tag)
constexpr uintptr_t kRvaZCheatGive             = 0x5468740; // ZCheatComponent::ServerGive_Impl(FName id, int tag)
constexpr uintptr_t kRvaAbilityCheatCore       = 0x50EDFF0; // void ZClassAbilityComponent::ServerCheat_Core(u8 cmd, int arg) [1=Ult, 2=ResetCD]
constexpr uintptr_t kRvaAbilitySetUltCharge    = 0x50FEE60; // void ZClassAbilityComponent::SetUltimateCharge(float charge01)
constexpr uintptr_t kRvaArsenalGetOrCreate     = 0x5B42240; // ZArsenalKit* GetOrCreateArsenalKit(ZPlayerState* ps)
constexpr uintptr_t kRvaArsenalAddGrenades     = 0x5B3B070; // int32 ZArsenalKit::AddGrenades(int32 delta)
constexpr uintptr_t kRvaSpawnParamsCtor        = 0x3FECB00; // void FActorSpawnParameters::FActorSpawnParameters()
constexpr uintptr_t kRvaWorldSpawnActor        = 0x3A8E920; // AActor* UWorld::SpawnActor(UClass*, const FTransform*, const FActorSpawnParameters&)
constexpr uintptr_t kRvaActorFinishSpawning    = 0x34C68D0; // void AActor::FinishSpawning(const FTransform&, bool bIsDef, FComponentInstanceDataCache*, u8 mode)
constexpr uintptr_t kRvaAirCrateStaticClass    = 0x4E25F50; // UClass* ZAirCrate::StaticClass()
constexpr uintptr_t kRvaAirCrateInitLoot       = 0x59C8740; // void ZAirCrate::InitLoot(u8 mode, int32 seed)
constexpr uintptr_t kRvaAirCrateConfigureFall  = 0x59E39E0; // void ZAirCrate::ConfigureFall(FName evId, i32 round, i32 tier, Vec3* from, Vec3* site, d fallAt, d fallS, FName snd, d lifeS)
constexpr uintptr_t kRvaSupplyDropStaticClass  = 0x510C540; // UClass* ZSupplyDrop::StaticClass()
constexpr uintptr_t kRvaSupplyDropInit         = 0x5119E30; // void ZSupplyDrop::ApplyKind() — write KindNet@+0x2D8 first (Init inlined in CL-16282)
constexpr uintptr_t kRvaRunEventsGetConfig     = 0x4227EF0; // const void* GetRunEventsConfig()
constexpr uintptr_t kRvaActorSetEnableCol      = 0x34D7270; // void AActor::SetActorEnableCollision(bool bEnable)
constexpr uintptr_t kRvaProjectWorldToScreen   = 0x394A490; // bool UGameplayStatics::ProjectWorldToScreen(PC*, FVector*, FVector2D*, bool)
constexpr uintptr_t kRvaWorldGetWorldSettings  = 0x4005020; // AWorldSettings* UWorld::GetWorldSettings(bool bCheckStreamingPersistent, bool bChecked)
constexpr uintptr_t kRvaKismetLineTraceSingle  = 0x39FF5E0; // bool UKismetSystemLibrary::LineTraceSingle(...)
constexpr uintptr_t kRvaCloseNetConnection     = 0x3834B40; // void CloseNetConnection(UNetConnection* conn) -> FNetCloseResult + UNetConnection::Close(0x3B25940)

// ---- Key Native VTable Byte Offsets (CL-16282, verified) ----
constexpr uint32_t kVOffActorGetBounds         = 0x0358; // void AActor::GetActorBounds(bool bOnlyCol, FVector& Orig, FVector& Ext, bool bChild)
constexpr uint32_t kVOffGunsmithClientOpen     = 0x04F8; // void ZGunsmithComponent::ClientOpen(ZGunsmithBench* Bench)
constexpr uint32_t kVOffWepCompServerSelect    = 0x0518; // void ZWeaponComponent::ServerSelect(uint8 slot)
constexpr uint32_t kVOffPCGetNetConnection     = 0x0570; // UNetConnection* APlayerController::GetNetConnection()
constexpr uint32_t kVOffActorTeleportTo        = 0x05F8; // bool AActor::TeleportTo(const FVector& DestLoc, const FRotator& DestRot, bool bIsATest, bool bNoCheck)
constexpr uint32_t kVOffMoveSetMode            = 0x0650; // void UCharacterMovementComponent::SetMovementMode(uint8 mode, uint8 custom)
constexpr uint32_t kVOffGSGetWorldTime         = 0x0768; // double AGameStateBase::GetServerWorldTimeSeconds()
constexpr uint32_t kVOffPrimSetColEnabled      = 0x0778; // void UPrimitiveComponent::SetCollisionEnabled(uint8 newType)
constexpr uint32_t kVOffWorldSetTimeDilation   = 0x07A0; // float AWorldSettings::SetTimeDilation(float NewTimeDilation)
constexpr uint32_t kVOffCtrlLineOfSightTo      = 0x07C0; // bool AController::LineOfSightTo(const AActor* Other, const FVector& ViewPoint, bool bAltChecks)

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

// ---- UWorld / ULevel / AActor / Components (CL-15522) ----
constexpr uint32_t kWorldPersistentLevel   = 0x0030;
constexpr uint32_t kWorldAuthorityGameMode = 0x01A8;
constexpr uint32_t kWorldGameState         = 0x01B0;
constexpr uint32_t kWorldLevels            = 0x01C8;
constexpr uint32_t kWorldGameInstance      = 0x0228;
constexpr uint32_t kWorldTimeSeconds       = 0x0840; // double UWorld::TimeSeconds
constexpr uint32_t kWorldSettingsTimeDil   = 0x0400; // float AWorldSettings::TimeDilation (CL-16282 verified)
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

// ---- PlayerController / Camera / Character / Movement (AActor grew +0x10 in CL-15522) ----
constexpr uint32_t kControllerPlayerState  = 0x02D0; // AController::PlayerState (CL-15522)
constexpr uint32_t kPawnPlayerState        = 0x02E8; // APawn::PlayerState (CL-15522)
constexpr uint32_t kPCPlayer               = 0x0368;
constexpr uint32_t kPCAcknowledgedPawn     = 0x0370;
constexpr uint32_t kPCMyHUD                = 0x0378;
constexpr uint32_t kPCCameraManager        = 0x0380;
constexpr uint32_t kPCNetConnection        = 0x0540; // UNetConnection* APlayerController::NetConnection (CL-16282 verified)
constexpr uint32_t kPCControlRot           = 0x0340; // AController::ControlRotation (CL-15522)
constexpr uint32_t kPCIsLocal              = 0x06E4; // APlayerController::IsLocalController (CL-15522)
constexpr uint32_t kCamCachePOV            = 0x1580; // FMinimalViewInfo: Loc(0x00, 3d), Rot(0x18, 3d), FOV(0x30, float) (+0x10 from AActor growth)

constexpr uint32_t kCharMesh               = 0x0348;
constexpr uint32_t kCharMovement           = 0x0350;
constexpr uint32_t kCharCapsule            = 0x0358;
constexpr uint32_t kCharCamera             = 0x0690;
constexpr uint32_t kCharWeaponComp         = 0x06B0;
constexpr uint32_t kCharFirstPersonGun     = 0x06C0;
constexpr uint32_t kCharThirdPersonGun     = 0x06C8;
constexpr uint32_t kCharSoldierBody        = 0x06E0;
constexpr uint32_t kCharHealth             = 0x07AC; // float
constexpr uint32_t kCharMaxHealth          = 0x07B0; // float
constexpr uint32_t kCharShoulderCam        = 0x0F68; // ZShoulderView* (CL-16014: +0x40)

constexpr uint32_t kMoveVelocity           = 0x00E0; // FVector (double x3)
constexpr uint32_t kMoveGravityScale       = 0x01B0; // float
constexpr uint32_t kMoveJumpZVel           = 0x01B8; // float
constexpr uint32_t kMoveMode               = 0x0241; // uint8 (1=Walking, 5=Flying)
constexpr uint32_t kMoveMaxWalkSpeed       = 0x0288; // float
constexpr uint32_t kMoveMaxWalkCrouched    = 0x028C; // float
constexpr uint32_t kMoveMaxFlySpeed        = 0x0294; // float
constexpr uint32_t kMoveCheatFlying        = 0x0565; // bool bit
constexpr uint32_t kMoveSprintSpeed        = 0x0FD8; // float (unused; speed via GetMaxSpeed hook)
constexpr uint32_t kMoveStaminaBaseMax     = 0x0FE0; // float ZMoveStamina base max stamina (CL-16282 verified)
constexpr uint32_t kMoveStaminaExhausted   = 0x1015; // uint8 sprint exhaustion lockout flag (CL-16282 verified)
constexpr uint32_t kMoveStaminaCur         = 0x1018; // float current sprint stamina (CL-16282 verified)
constexpr uint32_t kMoveSpeedScale         = 0x111C; // float (unused; speed via GetMaxSpeed hook)
constexpr uint32_t kMoveStaminaScale       = 0x1128; // float Marathon stamina multiplier (CL-16282 verified)

// ---- PlayerState / GameState / PlayerMeta (CL-15522) ----
constexpr uint32_t kPSPawnPrivate          = 0x0340; // APawn* APlayerState::PawnPrivate (CL-16282 verified)
constexpr uint32_t kPSPoints               = 0x0398; // int32
constexpr uint32_t kPSDowned               = 0x03A4; // bool
constexpr uint32_t kPSHealth01             = 0x03A8; // float
constexpr uint32_t kPSPlayerName           = 0x0360; // APlayerState::PlayerNamePrivate (CL-15522)

constexpr uint32_t kGSPlayerArray          = 0x02E0; // AGameStateBase::PlayerArray (CL-15522)
constexpr uint32_t kGSRound                = 0x0400; // int32 (CL-15522)
constexpr uint32_t kGSEnemiesLeft          = 0x0418; // int32 (CL-15522)
constexpr uint32_t kGSRoundEnemies         = 0x041C; // int32 (CL-15522)
constexpr uint32_t kGSFieldPower           = 0x05A5; // bool  (CL-16282: +0x10 after BossElements)

constexpr uint32_t kMetaTotalPicked        = 0x01C0; // int32 (CL-15522)
constexpr uint32_t kMetaDraft              = 0x0278; // ZDraftOffer: +0x00 Rev, +0x08 TArray<u8> Offers (+0x280), +0x18 Picked (+0x290), +0x20 Pending (+0x298)
constexpr uint32_t kMetaDraftOffers        = 0x0280; // TArray<uint8> Offers (ptr, num@+0x288, max@+0x28C)
constexpr uint32_t kMetaDraftPicked        = 0x0290; // int32 Picked (-1 when unpicked)
constexpr uint32_t kMetaDraftPendingNum    = 0x02A0; // int32 PendingRounds.Num
constexpr uint32_t kMetaModStats           = 0x0478; // active upgrade stat accumulator (CL-16014: +0x10)
constexpr uint32_t kMetaUpgradeStacks      = 0x05B0; // int32[33] stack count per upgrade ID (CL-16014: +0x10)
constexpr uint32_t kMetaPickedHistory      = 0x0650; // TArray<uint8> (CL-16014: +0x10)

// ---- ZEnemy (size 0x9290 in CL-16282, +0x10 mid-class vs CL-16014) ----
constexpr uint32_t kEnemySpawnInfo         = 0x0350; // ZEnemySpawnInfo (Kind @ +0x35B, HpPm @ +0x35C, SpdPm @ +0x35E)
constexpr uint32_t kEnemyForcedDeath       = 0x03A8; // bool
constexpr uint32_t kEnemyDeathMode         = 0x04D0; // uint8 DeathRep.Mode (CL-16014: +0x58)
constexpr uint32_t kEnemyCapsule           = 0x0580; // UCapsuleComponent* (CL-16014: +0x68)
constexpr uint32_t kEnemyPoseMesh          = 0x0588; // USkeletalMeshComponent* (CL-16014: +0x68)
constexpr uint32_t kEnemyCrowdMove         = 0x0590; // ZCrowdMovement* (CL-16014: +0x68)
constexpr uint32_t kEnemyHitBox            = 0x05A8; // ZHitBoxComponent* (CL-16014: +0x68)
constexpr uint32_t kEnemyCurHP             = 0x11B8; // int32 milli-HP (BodyState@0x9D0 + 0x7E8)
constexpr uint32_t kEnemyMaxHP             = 0x11BC; // int32 milli-HP
constexpr uint32_t kEnemyCurHPMirror       = 0x1A38; // int32 milli-HP mirror
constexpr uint32_t kEnemyMaxHPMirror       = 0x1A3C; // int32 milli-HP mirror max
constexpr uint32_t kBodyCurHPOff           = 0x07E8; // CurHP inside BodyState (ZEnemy + 0x9D0)
constexpr uint32_t kHitDescPowerOff        = 0x001A; // uint16 Power inside ZVoxelHitDesc (0x41B9CE0 rdx)

// ---- Boss Direct BodyBox, Visual Component Arrays & Rep Offsets (verified CL-16282) ----
constexpr uint32_t kAmalgamBodyBox         = 0x0360; // UBoxComponent* (CL-16282: +0x08)
constexpr uint32_t kAmalgamDmcRefs         = 0x0388; // TArray<UDynamicMeshComponent*> (CL-16282: +0x08)
constexpr uint32_t kAmalgamHp255           = 0x03E4; // uint8 Rep.Hp255 (Rep@0x3E0 + 0x04, CL-16282: +0x08)
constexpr uint32_t kAmalgamDead            = 0x0420; // bool  Rep.bDead (Rep@0x3E0 + 0x40, CL-16282: +0x08)
constexpr uint32_t kMeatWagonBodyBox       = 0x0360; // UBoxComponent*
constexpr uint32_t kMeatWagonDmcRefs       = 0x0390; // TArray<UDynamicMeshComponent*>
constexpr uint32_t kMeatWagonHp255         = 0x03A8; // uint8 Rep.Hp255 (Rep@0x3A8 + 0x00)
constexpr uint32_t kMeatWagonDead          = 0x03AF; // bool  Rep.bDead (Rep@0x3A8 + 0x07)
constexpr uint32_t kCentipedeBox           = 0x0350; // UBoxComponent* (CL-16282: +0x08)
constexpr uint32_t kCentipedeSegments      = 0x0450; // TArray<UObject*> (CL-16282: +0x08)
constexpr uint32_t kCentipedeDead          = 0x03FA; // bool  Rep.bDead (Rep@0x370 + 0x8A, CL-16282: +0x08)
constexpr uint32_t kTurncoatBodyBox        = 0x0368; // UBoxComponent*
constexpr uint32_t kTurncoatDmcRefs        = 0x0398; // TArray<UDynamicMeshComponent*>
constexpr uint32_t kTurncoatHp255          = 0x03B8; // uint8 Rep.Hp255 (Rep@0x3B0 + 0x08)
constexpr uint32_t kTurncoatDead           = 0x03BD; // bool  Rep.bDead (Rep@0x3B0 + 0x0D)
constexpr uint32_t kMusterBodyBox          = 0x0360; // UBoxComponent*
constexpr uint32_t kMusterDmcRefs          = 0x0390; // TArray<UDynamicMeshComponent*>
constexpr uint32_t kMusterHp255            = 0x03B0; // uint8 Rep.Hp255 (Rep@0x3A8 + 0x08)
constexpr uint32_t kMusterDead             = 0x03B2; // bool  Rep.bDead (Rep@0x3A8 + 0x0A)
constexpr uint32_t kBloodSeedBodyBox       = 0x02E8; // UBoxComponent*
constexpr uint32_t kBloodSeedDmcRefs       = 0x02F0; // TArray<UDynamicMeshComponent*>
constexpr uint32_t kBloodSeedHp255         = 0x0318; // uint8 Rep.Hp255 (Rep@0x318 + 0x00)
constexpr uint32_t kBloodSeedDead          = 0x0319; // bool  Rep.bDead (Rep@0x318 + 0x01)
constexpr uint32_t kRudolphaBodyBox        = 0x0360; // UBoxComponent* (CL-16282: +0x08)
constexpr uint32_t kRudolphaDmcRefs        = 0x0388; // TArray<UDynamicMeshComponent*> (CL-16282: +0x08)
constexpr uint32_t kRudolphaHp255          = 0x03A1; // uint8 Rep.Hp255 (Rep@0x3A0 + 0x01, CL-16282: +0x08)
constexpr uint32_t kRudolphaDead           = 0x03A3; // bool  Rep.bDead (Rep@0x3A0 + 0x03, CL-16282: +0x08)
constexpr uint32_t kMesterIsms             = 0x0488; // TArray<UInstancedStaticMeshComponent*> (CL-16282: +0x08)
constexpr uint32_t kMesterWormCaps         = 0x04A8; // TArray<UCapsuleComponent*> (CL-16282: +0x08)
constexpr uint32_t kEnemyPartsTransBase    = 0x2360; // 11 body parts FTransform (Quat@+0, Trans@+0x20, Scale@+0x40), stride 0x100
constexpr uint32_t kEnemyPartsBase         = 0x2380; // 11 body parts world positions, stride 0x100 (double x3)
constexpr uint32_t kEnemyPartStride        = 0x0100;
constexpr uint32_t kEnemyHitCacheBase      = 0x8670; // 11 live hitbox FTransform cache (stride 0x60, Trans@+0x20) (CL-16282: +0x10)
constexpr uint32_t kEnemyHitCacheStride    = 0x0060;
// Verified EZBodyPart enum order (CL-16282):
// 0=Torso, 1=Head, 2=ArmL, 3=ArmR, 4=ForearmL, 5=ForearmR, 6=ThighL, 7=ThighR, 8=ShinL, 9=ShinR, 10=Pelvis
constexpr int      kEnemyPartTorso         = 0;
constexpr int      kEnemyPartHead          = 1;      // Tracks exact head world pos on standing AND short-leg crawlers!
constexpr int      kEnemyPartArmL          = 2;
constexpr int      kEnemyPartArmR          = 3;
constexpr int      kEnemyPartForearmL      = 4;
constexpr int      kEnemyPartForearmR      = 5;
constexpr int      kEnemyPartThighL        = 6;
constexpr int      kEnemyPartThighR        = 7;
constexpr int      kEnemyPartShinL         = 8;
constexpr int      kEnemyPartShinR         = 9;
constexpr int      kEnemyPartPelvis        = 10;
constexpr uint32_t kEnemyLifeState         = 0x7A50; // EZEnemyLife: 0=Alive, 2=Entering, 4=Dead/Corpse (CL-16282: +0x10)
constexpr uint32_t kEnemyMoveSpeed         = 0x7ED8; // float base walk/crawl speed (CL-16282: +0x10)

// ---- ZWeaponComponent FireOneShot aim-interpolation state (verified CL-15522 0x5AD1220) ----
constexpr uint32_t kWepCompStartLoc        = 0x0280; // FVector (double x3)
constexpr uint32_t kWepCompEndLoc          = 0x0298; // FVector (double x3)
constexpr uint32_t kWepCompStartQuat       = 0x02B0; // FQuat (double x4)
constexpr uint32_t kWepCompEndQuat         = 0x02D0; // FQuat (double x4)
constexpr uint32_t kWepCompDeltaQuat       = 0x02F0; // FQuat (double x4)
constexpr uint32_t kWepCompHasPrev         = 0x0310; // uint8
constexpr uint32_t kWepCompRecoilCnt       = 0x0488; // int32 active recoil entries

// ---- Weapons & Pickups & Props (CL-16282 verified) ----
constexpr uint32_t kWepCompMaxCarry        = 0x00E0; // int32 ZWeaponComponent::MaxCarry (weapon slot cap!)
constexpr uint32_t kWepCompLoadout         = 0x0100; // TArray<ZWeaponDef*>
constexpr uint32_t kWepCompBuilds          = 0x0110; // TArray<ZWeaponBuild> (stride 0x30: FName WeaponId@+0, uint8 Mark@+8, TArray Fitted@+10, TArray Nodes@+20)
constexpr uint32_t kWepBuildStride         = 0x0030;
constexpr uint32_t kWepBuildMarkOff        = 0x0008; // uint8 Gunsmith Mark tier
constexpr uint32_t kWepCompAmmo            = 0x0120; // TArray<ZAmmoSlot> (elem size 0x0C: int32 Mag, int32 Reserve, u8 FireMode, u8 Reloads)
constexpr uint32_t kWepCompCurrentSlot     = 0x0130; // uint8
constexpr uint32_t kWepCompReloading       = 0x0131; // bool

constexpr uint32_t kWepDefId               = 0x0030; // FName
constexpr uint32_t kWepDefDisplayName      = 0x0038; // FText
constexpr uint32_t kWepDefFamily           = 0x0048; // FName (Pistol/Smg/Rifle/Shotgun/Sniper/Lmg/Special/Melee/Thrown)
constexpr uint32_t kWepDefFireModel        = 0x0060; // uint8 (0=Hitscan/Ballistic, 1=Projectile, 2=Melee, 3=Thrown, 4=Beam)
constexpr uint32_t kWepDefDamageClass      = 0x0061; // uint8 EZDamageClass
constexpr uint32_t kWepDefPierceTier       = 0x0068; // int32 armor/cover pierce tier (clamped <=3 in engine)
constexpr uint32_t kWepDefMuzzleEnergyJ    = 0x006C; // int32 muzzle energy Joules (drives MothAmmoDef cover pen)
constexpr uint32_t kWepDefDamage           = 0x0078; // float (CL-16014: +0x04 after ProfileId)
constexpr uint32_t kWepDefPellets          = 0x007C; // int32 pellet count per shot
constexpr uint32_t kWepDefRpm              = 0x0080; // float (CL-16014: +0x04)
constexpr uint32_t kWepDefAutomatic        = 0x0088; // uint8 bAutomatic (verified SetBitFunc 0x14EACB0)
constexpr uint32_t kWepDefFireModes        = 0x0090; // TArray<ZFireModeSpec> (stride 0x10: u8 Mode@+0, i32 BurstCount@+4, f32 Rpm@+8, f32 BurstCooldown@+C)
constexpr uint32_t kWepDefRangeM           = 0x00A4; // float effective range meters
constexpr uint32_t kWepDefFalloffStartM    = 0x00A8; // float damage falloff start meters
constexpr uint32_t kWepDefFalloffMinScale  = 0x00AC; // float damage falloff minimum scale
constexpr uint32_t kWepDefElement          = 0x00B8; // uint8 EZElementTag (0=None, 1=Fire, 2=Frost, 3=Shock, 4=Acid)
constexpr uint32_t kWepDefElementChance    = 0x00BC; // float (CL-16014: +0x08 after DeadTimeCycleScale)
constexpr uint32_t kWepDefElementPower     = 0x00C0; // float elemental potency multiplier
constexpr uint32_t kWepDefProjSpeed        = 0x00C4; // float ZProjectileSpec::SpeedCmS (FireModel == 1, CL-16014: +0x08)
constexpr uint32_t kWepDefProjGravity      = 0x00C8; // float ZProjectileSpec::GravityScale (FireModel == 1, CL-16014: +0x08)
constexpr uint32_t kAmmoDefMuzzleVel       = 0x003C; // float MothAmmoDef::MuzzleVelocity (m/s)
constexpr uint32_t kAmmoDefRetained100m    = 0x0040; // float MothAmmoDef::VelocityRetainedAt100m
constexpr uint32_t kAmmoDefFlightScale     = 0x0048; // float MothAmmoDef::FlightScale (effSpeed = MuzzleVel * FlightScale * 100 cm/s)
constexpr uint32_t kAmmoDefSyncWindow      = 0x004C; // float MothAmmoDef::SyncWindowSeconds (~0.050s)
constexpr uint32_t kAmmoDefPenBudget       = 0x0050; // float MothAmmoDef::PenetrationBudget
constexpr uint32_t kAmmoDefMaxHops         = 0x005C; // int32 MothAmmoDef::MaxHops
constexpr uint32_t kWepDefSpreadRad        = 0x01B8; // float (CL-16014: +0x08)
constexpr uint32_t kWepDefAdsSpreadScale   = 0x01BC; // float (CL-16014: +0x08)
constexpr uint32_t kWepDefRecoilRad        = 0x01C0; // float (CL-16014: +0x08)
constexpr uint32_t kWepDefLivingPierce     = 0x01E0; // int32 living-target extra penetrations (verified 0x5C38F1A / 0x5B46525, engine cap 8)
constexpr uint32_t kWepDefMagSize          = 0x01E8; // int32 (CL-16014: +0x08)
constexpr uint32_t kWepDefReserveMax       = 0x01EC; // int32 (CL-16014: +0x08)
constexpr uint32_t kWepDefReloadSeconds    = 0x01F0; // float (CL-16014: +0x08)
constexpr uint32_t kWepDefPrice            = 0x01FC; // int32 (CL-16014: +0x08)
constexpr uint32_t kWepDefIsTool           = 0x0218; // bool bTool (CL-16014: +0x08)

constexpr uint32_t kWallBuyDef             = 0x0310; // ZWeaponDef* (CL-16282: ZShopProp +0x28)
constexpr uint32_t kGunDropDef             = 0x0308; // ZWeaponDef* (CL-16282: ZShopProp +0x28)
constexpr uint32_t kGunDropTaken           = 0x0320; // bool        (CL-16282: ZShopProp +0x28)
constexpr uint32_t kSupplyCrateOpens       = 0x030C; // int32       (CL-16282: ZShopProp +0x28)
constexpr uint32_t kBlackMarketPhase       = 0x02D8; // uint8       (inherits Actor, unchanged)
constexpr uint32_t kLootCacheWallCache     = 0x0308; // bool bWallCache (CL-16282: ZShopProp +0x28)
constexpr uint32_t kLootCacheLooted        = 0x0310; // bool bLooted    (CL-16282: ZShopProp +0x28)
constexpr uint32_t kAirCrateSiteIdx        = 0x02C8; // int32 init -1 before InitLoot (CL-16282 verified)
constexpr uint32_t kAirCrateSiteSub        = 0x02CC; // int32 init  0 before InitLoot (CL-16282 verified)
constexpr uint32_t kAirCratePresent        = 0x03F8; // bool bPresent (CL-16282: ZShopProp +0x28)
constexpr uint32_t kSupplyDropKindNet      = 0x02D8; // uint8 ZSupplyDrop::KindNet (written before ApplyKind)

constexpr uint32_t kUpgradesAssetRows      = 0x0060; // ZUpgradesAsset + 0x28(Rules) + 0x38(Upgrades) -> TArray<ZFieldUpgradeRow> (stride 0x38)
constexpr uint32_t kCheatInfAmmo           = 0x00C8; // bool
constexpr uint32_t kCheatInfHealth         = 0x00C9; // bool

// ---- ZClassAbilityComponent & ZArsenalKit (verified CL-15522) ----
constexpr uint32_t kAbilitySlots           = 0x1450; // TArray<ZSkillSlotNet> (stride 0x20: double FullAt@+0x00)
constexpr uint32_t kAbilityAttributes      = 0x1488; // ZClassAttributeSet*
constexpr uint32_t kAttrUltChargeCur       = 0x0044; // UltimateCharge (+0x38) -> CurrentValue (+0x0C)
constexpr uint32_t kArsenalGrenades        = 0x00D8; // int32 Grenades
constexpr uint32_t kArsenalMaxGrenades     = 0x00DC; // int32 MaxGrenades

} // namespace ds
