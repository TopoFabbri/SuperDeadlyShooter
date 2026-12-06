#include "Tools/SDSBuildPurgatoryAssetsCommandlet.h"

#include "AI/SDSEnemyAIComponent.h"
#include "AI/SDSEnemyArchetypeDataAsset.h"
#include "AI/SDSEnemyCharacter.h"
#include "AI/SDSEnemyMeleeAttackBehavior.h"
#include "AI/SDSEnemyRangedAttackBehavior.h"
#include "Camera/SDSCameraProfileDataAsset.h"
#include "Character/SDSCharacterArchetypeDataAsset.h"
#include "Core/SDSGameplayTags.h"
#include "Encounters/SDSEncounterDirector.h"
#include "Encounters/SDSEnemySpawnPortal.h"
#include "Encounters/SDSWaveConfigDataAsset.h"
#include "Endings/SDSEndingConfigurationDataAsset.h"
#include "Interaction/SDSInteractableComponent.h"
#include "Pickups/SDSLootDropComponent.h"
#include "Pickups/SDSLootTableDataAsset.h"
#include "Pickups/SDSPickupActor.h"
#include "Pickups/SDSPickupDataAsset.h"
#include "Quest/SDSDestinyDoor.h"
#include "Quest/SDSKeyPickupActor.h"
#include "Quest/SDSKeySpawnManager.h"
#include "Quest/SDSKeySpawnPoint.h"
#include "SuperDeadlyShooter.h"
#include "Tools/SDSAmmoReadoutActor.h"
#include "Tools/SDSArchetypePadActor.h"
#include "Tools/SDSDamageTriggerPadActor.h"
#include "Tools/SDSEndingReadoutActor.h"
#include "Tools/SDSEnemyAggroLineActor.h"
#include "Tools/SDSEnemySpawnerPad.h"
#include "Tools/SDSInteractablePropActor.h"
#include "Tools/SDSKillScoreButtonActor.h"
#include "Tools/SDSStatReadoutWallActor.h"
#include "Tools/SDSStatusBoardActor.h"
#include "Tools/SDSTargetDummyActor.h"
#include "Tools/SDSVerificationMarker.h"
#include "Inventory/SDSInventoryItemDataAsset.h"
#include "Inventory/SDSInventoryItemPickupActor.h"
#include "Tools/SDSWeaponPickupActor.h"
#include "Weapons/SDSHitscanFireBehavior.h"
#include "Weapons/SDSWeaponDataAsset.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Builders/CubeBuilder.h"
#include "Components/BrushComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PointLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavigationSystem.h"
#include "UObject/SavePackage.h"
#endif

USDSBuildPurgatoryAssetsCommandlet::USDSBuildPurgatoryAssetsCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

#if WITH_EDITOR
namespace SDSCommandletHelpers
{
	template <typename TAsset>
	TAsset* CreateOrReplaceAsset(const FString& PackagePath, bool& bOutSuccess)
	{
		bOutSuccess = false;
		UPackage* Package = CreatePackage(*PackagePath);
		if (!Package)
		{
			return nullptr;
		}
		Package->FullyLoad();

		const FName AssetName = FPackageName::GetShortFName(*PackagePath);
		TAsset* Existing = FindObject<TAsset>(Package, *AssetName.ToString());
		TAsset* Asset = Existing ? Existing : NewObject<TAsset>(Package, AssetName, RF_Public | RF_Standalone);
		if (Asset)
		{
			Asset->SetFlags(RF_Public | RF_Standalone);
			if (!Existing)
			{
				FAssetRegistryModule::AssetCreated(Asset);
			}
			bOutSuccess = true;
		}
		return Asset;
	}

	bool SaveAssetPackage(UObject* Asset, const FString& PackagePath)
	{
		if (!Asset)
		{
			return false;
		}
		UPackage* Package = Asset->GetOutermost();
		Package->MarkPackageDirty();

		const FString Extension = Asset->IsA<UWorld>()
			? FPackageName::GetMapPackageExtension()
			: FPackageName::GetAssetPackageExtension();
		const FString Filename = FPackageName::LongPackageNameToFilename(PackagePath, Extension);

		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		SaveArgs.SaveFlags = SAVE_NoError;
		return UPackage::SavePackage(Package, Asset, *Filename, SaveArgs);
	}

	UMaterialInstanceConstant* CreatePurgatoryMaterial(
		const FString& PackagePath,
		UMaterialInterface* ParentMaterial,
		const FLinearColor& Color)
	{
		bool bOk = false;
		UMaterialInstanceConstant* MatInst = CreateOrReplaceAsset<UMaterialInstanceConstant>(PackagePath, bOk);
		if (!MatInst || !ParentMaterial)
		{
			return nullptr;
		}
		MatInst->SetParentEditorOnly(ParentMaterial);
		MatInst->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Color")), Color);
		MatInst->PostEditChange();
		SaveAssetPackage(MatInst, PackagePath);
		return MatInst;
	}

	AStaticMeshActor* SpawnStaticBlock(
		UWorld* World,
		const FVector& Location,
		const FRotator& Rotation,
		const FVector& Scale,
		UStaticMesh* Mesh,
		UMaterialInterface* Material,
		const FName& FolderPath,
		const FString& Label)
	{
		if (!World || !Mesh)
		{
			return nullptr;
		}

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(Location, Rotation, Params);
		if (!Actor)
		{
			return nullptr;
		}

		Actor->SetMobility(EComponentMobility::Static);
		if (UStaticMeshComponent* SMC = Actor->GetStaticMeshComponent())
		{
			SMC->SetStaticMesh(Mesh);
			SMC->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			if (Material)
			{
				SMC->SetMaterial(0, Material);
			}
		}
		Actor->SetActorScale3D(Scale);
		Actor->SetFolderPath(FolderPath);
		Actor->SetActorLabel(Label);
		return Actor;
	}
}
#endif

int32 USDSBuildPurgatoryAssetsCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	using namespace SDSCommandletHelpers;

	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* CylinderMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UMaterialInterface* BaseShapeMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	if (!CubeMesh || !CylinderMesh || !BaseShapeMat)
	{
		UE_LOG(LogSuperDeadlyShooter, Error, TEXT("SDSBuildPurgatoryAssetsCommandlet: Failed to load Engine BasicShapes."));
		return 1;
	}

	// 1. Environment & UI Material Instances
	UMaterialInstanceConstant* FloorMat = CreatePurgatoryMaterial(TEXT("/Game/Environment/MI_Purgatory_Floor"), BaseShapeMat, FLinearColor(0.08f, 0.09f, 0.12f, 1.0f));
	UMaterialInstanceConstant* WallMat = CreatePurgatoryMaterial(TEXT("/Game/Environment/MI_Purgatory_Wall"), BaseShapeMat, FLinearColor(0.14f, 0.15f, 0.20f, 1.0f));
	UMaterialInstanceConstant* CoverMat = CreatePurgatoryMaterial(TEXT("/Game/Environment/MI_Purgatory_Cover"), BaseShapeMat, FLinearColor(0.22f, 0.24f, 0.30f, 1.0f));
	UMaterialInstanceConstant* ShrineMat = CreatePurgatoryMaterial(TEXT("/Game/Environment/MI_Purgatory_Shrine"), BaseShapeMat, FLinearColor(0.16f, 0.14f, 0.12f, 1.0f));
	UMaterialInstanceConstant* GoldAccentMat = CreatePurgatoryMaterial(TEXT("/Game/Environment/MI_Purgatory_AccentGold"), BaseShapeMat, FLinearColor(0.85f, 0.68f, 0.18f, 1.0f));
	CreatePurgatoryMaterial(TEXT("/Game/UI/MI_UI_PurgatoryAccent"), BaseShapeMat, FLinearColor(0.15f, 0.85f, 1.0f, 1.0f));

	// 2. Player Archetype (/Game/Characters/Player)
	bool bCreated = false;
	USDSCharacterArchetypeDataAsset* BobArchetype = CreateOrReplaceAsset<USDSCharacterArchetypeDataAsset>(TEXT("/Game/Characters/Player/DA_PlayerArchetype_Bob"), bCreated);
	if (BobArchetype)
	{
		BobArchetype->ArchetypeName = FText::FromString(TEXT("Default Bob"));
		BobArchetype->MaxHealth = 100.0f;
		BobArchetype->MoveSpeed = 600.0f;
		BobArchetype->BaseMeleeDamage = 25.0f;
		BobArchetype->BaseRangedDamage = 15.0f;
		BobArchetype->DebugColor = FLinearColor(0.15f, 0.9f, 0.25f, 1.0f);
		SaveAssetPackage(BobArchetype, TEXT("/Game/Characters/Player/DA_PlayerArchetype_Bob"));
	}

	// 3. Pickups & Loot Table (/Game/Pickups)
	USDSPickupDataAsset* HealthPickupData = CreateOrReplaceAsset<USDSPickupDataAsset>(TEXT("/Game/Pickups/DA_Pickup_HealthPack"), bCreated);
	if (HealthPickupData)
	{
		HealthPickupData->PickupName = FText::FromString(TEXT("Health Pack"));
		HealthPickupData->PickupTypeTag = SDSGameplayTags::Pickup_Type_Health;
		HealthPickupData->Value = 50.0f;
		HealthPickupData->DropProbability = 0.7f;
		HealthPickupData->ProximityRadius = 140.0f;
		HealthPickupData->DisplayMesh = SphereMesh;
		HealthPickupData->TintColor = FLinearColor(0.15f, 0.95f, 0.30f, 1.0f);
		HealthPickupData->MeshScale = FVector(0.45f, 0.45f, 0.45f);
		SaveAssetPackage(HealthPickupData, TEXT("/Game/Pickups/DA_Pickup_HealthPack"));
	}

	USDSPickupDataAsset* AmmoPickupData = CreateOrReplaceAsset<USDSPickupDataAsset>(TEXT("/Game/Pickups/DA_Pickup_MainArmAmmo"), bCreated);
	if (AmmoPickupData)
	{
		AmmoPickupData->PickupName = FText::FromString(TEXT("Main Arm Ammo"));
		AmmoPickupData->PickupTypeTag = SDSGameplayTags::Pickup_Type_Ammo_MainArm;
		AmmoPickupData->Value = 15.0f;
		AmmoPickupData->DropProbability = 0.8f;
		AmmoPickupData->ProximityRadius = 140.0f;
		AmmoPickupData->DisplayMesh = CubeMesh;
		AmmoPickupData->TintColor = FLinearColor(0.15f, 0.65f, 1.0f, 1.0f);
		AmmoPickupData->MeshScale = FVector(0.50f, 0.35f, 0.35f);
		SaveAssetPackage(AmmoPickupData, TEXT("/Game/Pickups/DA_Pickup_MainArmAmmo"));
	}

	USDSPickupDataAsset* SideArmAmmoData = CreateOrReplaceAsset<USDSPickupDataAsset>(TEXT("/Game/Pickups/DA_Pickup_SideArmAmmo"), bCreated);
	if (SideArmAmmoData)
	{
		SideArmAmmoData->PickupName = FText::FromString(TEXT("Side Arm Ammo"));
		SideArmAmmoData->PickupTypeTag = SDSGameplayTags::Pickup_Type_Ammo_SideArm;
		SideArmAmmoData->Value = 16.0f;
		SideArmAmmoData->DropProbability = 0.7f;
		SideArmAmmoData->ProximityRadius = 140.0f;
		SideArmAmmoData->DisplayMesh = CubeMesh;
		SideArmAmmoData->TintColor = FLinearColor(1.0f, 0.85f, 0.15f, 1.0f);
		SideArmAmmoData->MeshScale = FVector(0.38f, 0.28f, 0.28f);
		SaveAssetPackage(SideArmAmmoData, TEXT("/Game/Pickups/DA_Pickup_SideArmAmmo"));
	}

	USDSLootTableDataAsset* DefaultLootTable = CreateOrReplaceAsset<USDSLootTableDataAsset>(TEXT("/Game/Pickups/DA_LootTable_PurgatoryDefault"), bCreated);
	if (DefaultLootTable)
	{
		DefaultLootTable->OverallDropChance = 0.65f;
		DefaultLootTable->Entries.Empty();

		FSDSLootTableEntry HealthEntry;
		HealthEntry.PickupData = HealthPickupData;
		HealthEntry.Weight = 1.0f;
		DefaultLootTable->Entries.Add(HealthEntry);

		FSDSLootTableEntry AmmoEntry;
		AmmoEntry.PickupData = AmmoPickupData;
		AmmoEntry.Weight = 1.0f;
		DefaultLootTable->Entries.Add(AmmoEntry);

		SaveAssetPackage(DefaultLootTable, TEXT("/Game/Pickups/DA_LootTable_PurgatoryDefault"));
	}

	// 4. Enemy Archetypes (/Game/Characters/Enemies)
	auto CreateEnemyAsset = [&](
		const FString& Path,
		const TCHAR* Name,
		float HP,
		float Speed,
		float MeleeDmg,
		const FLinearColor& Color,
		float AggroRadius,
		float AttackRange,
		const FVector& Scale) -> USDSEnemyArchetypeDataAsset*
	{
		bool bOk = false;
		USDSEnemyArchetypeDataAsset* Enemy = CreateOrReplaceAsset<USDSEnemyArchetypeDataAsset>(Path, bOk);
		if (!Enemy)
		{
			return nullptr;
		}
		Enemy->ArchetypeName = FText::FromString(Name);
		Enemy->MaxHealth = HP;
		Enemy->MoveSpeed = Speed;
		Enemy->BaseMeleeDamage = MeleeDmg;
		Enemy->BaseRangedDamage = 0.0f;
		Enemy->DebugColor = Color;
		Enemy->AggroRadius = AggroRadius;
		Enemy->LoseSightRadius = AggroRadius + 800.0f;
		Enemy->AttackRange = AttackRange;
		Enemy->AttackCooldown = 1.2f;
		Enemy->VisualScale = Scale;
		Enemy->LootTable = DefaultLootTable;

		USDSEnemyMeleeAttackBehavior* Melee = NewObject<USDSEnemyMeleeAttackBehavior>(Enemy);
		Melee->AttackRange = AttackRange;
		Melee->AttackCooldown = 1.2f;
		Melee->FallbackDamage = MeleeDmg;
		Enemy->AttackBehavior = Melee;

		SaveAssetPackage(Enemy, Path);
		return Enemy;
	};

	USDSEnemyArchetypeDataAsset* StalkerAsset = CreateEnemyAsset(
		TEXT("/Game/Characters/Enemies/DA_Enemy_MeleeStalker"),
		TEXT("Melee Stalker"), 50.0f, 420.0f, 15.0f,
		FLinearColor(0.95f, 0.25f, 0.1f, 1.0f), 2200.0f, 160.0f, FVector::OneVector);

	USDSEnemyArchetypeDataAsset* GhoulAsset = CreateEnemyAsset(
		TEXT("/Game/Characters/Enemies/DA_Enemy_FastGhoul"),
		TEXT("Fast Ghoul"), 40.0f, 540.0f, 12.0f,
		FLinearColor(1.0f, 0.45f, 0.1f, 1.0f), 2400.0f, 150.0f, FVector(0.85f, 0.85f, 0.9f));

	USDSEnemyArchetypeDataAsset* BruteAsset = CreateEnemyAsset(
		TEXT("/Game/Characters/Enemies/DA_Enemy_SlowBrute"),
		TEXT("Slow Brute"), 110.0f, 290.0f, 25.0f,
		FLinearColor(0.6f, 0.15f, 0.95f, 1.0f), 2200.0f, 175.0f, FVector(1.3f, 1.3f, 1.25f));

	auto CreateRangedEnemyAsset = [&](
		const FString& Path,
		const TCHAR* Name,
		float HP,
		float Speed,
		float RangedDmg,
		const FLinearColor& Color,
		float AggroRadius,
		float AttackRange,
		float PreferredRange,
		float Cooldown,
		ESDSRangedFireMode FireMode,
		int32 BurstCount,
		float SpreadDeg,
		bool bBounce,
		const FVector& Scale) -> USDSEnemyArchetypeDataAsset*
	{
		bool bOk = false;
		USDSEnemyArchetypeDataAsset* Enemy = CreateOrReplaceAsset<USDSEnemyArchetypeDataAsset>(Path, bOk);
		if (!Enemy)
		{
			return nullptr;
		}
		Enemy->ArchetypeName = FText::FromString(Name);
		Enemy->MaxHealth = HP;
		Enemy->MoveSpeed = Speed;
		Enemy->BaseMeleeDamage = 0.0f;
		Enemy->BaseRangedDamage = RangedDmg;
		Enemy->DebugColor = Color;
		Enemy->AggroRadius = AggroRadius;
		Enemy->LoseSightRadius = AggroRadius + 800.0f;
		Enemy->AttackRange = AttackRange;
		Enemy->AttackCooldown = Cooldown;
		Enemy->VisualScale = Scale;
		Enemy->LootTable = DefaultLootTable;

		USDSEnemyRangedAttackBehavior* Ranged = NewObject<USDSEnemyRangedAttackBehavior>(Enemy);
		Ranged->FireMode = FireMode;
		Ranged->AttackRange = AttackRange;
		Ranged->PreferredCombatRange = PreferredRange;
		Ranged->AttackCooldown = Cooldown;
		Ranged->BurstCount = BurstCount;
		Ranged->AccuracySpread = SpreadDeg;
		Ranged->FallbackDamage = RangedDmg;
		Ranged->bProjectileBounce = bBounce;
		Enemy->AttackBehavior = Ranged;

		SaveAssetPackage(Enemy, Path);
		return Enemy;
	};

	USDSEnemyArchetypeDataAsset* SentinelAsset = CreateRangedEnemyAsset(
		TEXT("/Game/Data/Enemies/DA_EnemyArchetype_PurgatorySentinel"),
		TEXT("Purgatory Sentinel"), 65.0f, 340.0f, 12.0f,
		FLinearColor(0.95f, 0.15f, 0.45f, 1.0f), 2400.0f, 1350.0f, 950.0f, 2.0f,
		ESDSRangedFireMode::Trace, 2, 2.0f, false, FVector(0.95f, 0.95f, 1.15f));

	USDSEnemyArchetypeDataAsset* BombardierAsset = CreateRangedEnemyAsset(
		TEXT("/Game/Data/Enemies/DA_EnemyArchetype_PurgatoryBombardier"),
		TEXT("Purgatory Bombardier"), 95.0f, 260.0f, 22.0f,
		FLinearColor(1.0f, 0.55f, 0.05f, 1.0f), 2400.0f, 1450.0f, 1050.0f, 2.8f,
		ESDSRangedFireMode::Projectile, 1, 3.0f, true, FVector(1.25f, 1.25f, 1.15f));

	// 5. Weapons (/Game/Weapons)
	USDSWeaponDataAsset* MainRifle = CreateOrReplaceAsset<USDSWeaponDataAsset>(TEXT("/Game/Weapons/DA_Weapon_MainRifle"), bCreated);
	if (MainRifle)
	{
		MainRifle->WeaponName = FText::FromString(TEXT("Purgatory Assault Rifle"));
		MainRifle->SlotTag = SDSGameplayTags::Weapon_Slot_MainArm;
		MainRifle->DamageTypeTag = SDSGameplayTags::Damage_Type_Ranged_Trace;
		MainRifle->Damage = 25.0f;
		MainRifle->ClipSize = 10;
		MainRifle->AmmoCapacity = 30;
		MainRifle->FireRate = 5.0f;
		MainRifle->bAutomaticFire = true;
		MainRifle->ReloadDuration = 1.5f;
		MainRifle->bAutoReloadOnEmpty = true;
		MainRifle->FireBehavior = NewObject<USDSHitscanFireBehavior>(MainRifle);
		SaveAssetPackage(MainRifle, TEXT("/Game/Weapons/DA_Weapon_MainRifle"));
	}

	USDSWeaponDataAsset* SideArmPistol = CreateOrReplaceAsset<USDSWeaponDataAsset>(TEXT("/Game/Weapons/DA_Weapon_SideArmPistol"), bCreated);
	if (SideArmPistol)
	{
		SideArmPistol->WeaponName = FText::FromString(TEXT("Purgatory Sidearm Pistol"));
		SideArmPistol->SlotTag = SDSGameplayTags::Weapon_Slot_SideArm;
		SideArmPistol->DamageTypeTag = SDSGameplayTags::Damage_Type_Ranged_Trace;
		SideArmPistol->Damage = 18.0f;
		SideArmPistol->ClipSize = 8;
		SideArmPistol->AmmoCapacity = 48;
		SideArmPistol->FireRate = 4.0f;
		SideArmPistol->bAutomaticFire = false;
		SideArmPistol->ReloadDuration = 1.2f;
		SideArmPistol->bAutoReloadOnEmpty = true;
		USDSHitscanFireBehavior* PistolFire = NewObject<USDSHitscanFireBehavior>(SideArmPistol);
		if (PistolFire)
		{
			PistolFire->MaxRange = 6000.0f;
			PistolFire->TracerColor = FColor(255, 215, 60);
		}
		SideArmPistol->FireBehavior = PistolFire;
		SaveAssetPackage(SideArmPistol, TEXT("/Game/Weapons/DA_Weapon_SideArmPistol"));
	}

	// 6. Core DataAssets (/Game/Data)
	USDSWaveConfigDataAsset* WaveConfig = CreateOrReplaceAsset<USDSWaveConfigDataAsset>(TEXT("/Game/Data/DA_WaveConfig_Purgatory"), bCreated);
	if (WaveConfig)
	{
		WaveConfig->EnemyPool.Empty();
		if (StalkerAsset)
		{
			FSDSWeightedEnemyEntry E1;
			E1.EnemyArchetype = StalkerAsset;
			E1.Weight = 2.0f;
			E1.MinKillsToUnlock = 0;
			WaveConfig->EnemyPool.Add(E1);
		}
		if (GhoulAsset)
		{
			FSDSWeightedEnemyEntry E2;
			E2.EnemyArchetype = GhoulAsset;
			E2.Weight = 1.5f;
			E2.MinKillsToUnlock = 0;
			WaveConfig->EnemyPool.Add(E2);
		}
		if (BruteAsset)
		{
			FSDSWeightedEnemyEntry E3;
			E3.EnemyArchetype = BruteAsset;
			E3.Weight = 1.0f;
			E3.MinKillsToUnlock = 5;
			WaveConfig->EnemyPool.Add(E3);
		}
		if (SentinelAsset)
		{
			FSDSWeightedEnemyEntry E4;
			E4.EnemyArchetype = SentinelAsset;
			E4.Weight = 1.2f;
			E4.MinKillsToUnlock = 0;
			WaveConfig->EnemyPool.Add(E4);
		}
		if (BombardierAsset)
		{
			FSDSWeightedEnemyEntry E5;
			E5.EnemyArchetype = BombardierAsset;
			E5.Weight = 0.8f;
			E5.MinKillsToUnlock = 5;
			WaveConfig->EnemyPool.Add(E5);
		}
		WaveConfig->MaxConcurrentEnemies = 6;
		WaveConfig->InitialSpawnBurst = 3;
		WaveConfig->SpawnInterval = 4.0f;
		WaveConfig->MinSafeSpawnDistanceFromPlayer = 700.0f;
		WaveConfig->MaxPreferredSpawnDistanceFromPlayer = 3200.0f;
		WaveConfig->bAutoAggroSpawnedEnemies = true;
		WaveConfig->bEscalateWithKills = true;
		WaveConfig->KillsPerExtraConcurrentSlot = 20;
		WaveConfig->MaxEscalatedConcurrentEnemies = 12;
		SaveAssetPackage(WaveConfig, TEXT("/Game/Data/DA_WaveConfig_Purgatory"));
	}

	USDSCameraProfileDataAsset* CameraProfile = CreateOrReplaceAsset<USDSCameraProfileDataAsset>(TEXT("/Game/Data/DA_CameraProfile_FPS"), bCreated);
	if (CameraProfile)
	{
		CameraProfile->PerspectiveMode = ESDSCameraPerspective::FirstPerson;
		CameraProfile->FOV = 90.0f;
		SaveAssetPackage(CameraProfile, TEXT("/Game/Data/DA_CameraProfile_FPS"));
	}

	USDSEndingConfigurationDataAsset* EndingConfig = CreateOrReplaceAsset<USDSEndingConfigurationDataAsset>(TEXT("/Game/Data/DA_EndingConfig_Default"), bCreated);
	if (EndingConfig)
	{
		USDSEndingConfigurationDataAsset* Defaults = USDSEndingConfigurationDataAsset::CreateDefaultRuntimeConfig(GetTransientPackage());
		EndingConfig->EndingTiers = Defaults->EndingTiers;
		EndingConfig->GameOverEnding = Defaults->GameOverEnding;
		SaveAssetPackage(EndingConfig, TEXT("/Game/Data/DA_EndingConfig_Default"));
	}

	// 7. Build /Game/Maps/L_Purgatory_Main
	if (!Params.Contains(TEXT("VerificationArenaOnly")))
	{
		const FString MainMapPath = TEXT("/Game/Maps/L_Purgatory_Main");
		UPackage* MapPkg = CreatePackage(*MainMapPath);
		UWorld* World = UWorld::CreateWorld(EWorldType::Editor, false, FName(TEXT("L_Purgatory_Main")), MapPkg, false);
		if (!World)
		{
			UE_LOG(LogSuperDeadlyShooter, Error, TEXT("Failed to create L_Purgatory_Main UWorld."));
			return 1;
		}
		World->SetFlags(RF_Public | RF_Standalone);
		World->AddToRoot();

		// Floor & Perimeter Walls (4800 x 4800 cm arena, Z=0 floor top)
		SpawnStaticBlock(World, FVector(0.f, 0.f, -50.f), FRotator::ZeroRotator, FVector(48.f, 48.f, 1.f), CubeMesh, FloorMat, TEXT("Architecture"), TEXT("ArenaFloor"));
		SpawnStaticBlock(World, FVector(2400.f, 0.f, 400.f), FRotator::ZeroRotator, FVector(1.f, 49.f, 9.f), CubeMesh, WallMat, TEXT("Architecture"), TEXT("Wall_North"));
		SpawnStaticBlock(World, FVector(-2400.f, 0.f, 400.f), FRotator::ZeroRotator, FVector(1.f, 49.f, 9.f), CubeMesh, WallMat, TEXT("Architecture"), TEXT("Wall_South"));
		SpawnStaticBlock(World, FVector(0.f, 2400.f, 400.f), FRotator::ZeroRotator, FVector(49.f, 1.f, 9.f), CubeMesh, WallMat, TEXT("Architecture"), TEXT("Wall_East"));
		SpawnStaticBlock(World, FVector(0.f, -2400.f, 400.f), FRotator::ZeroRotator, FVector(49.f, 1.f, 9.f), CubeMesh, WallMat, TEXT("Architecture"), TEXT("Wall_West"));

		// Central Destiny Shrine Dais + Gold Corner Trim
		SpawnStaticBlock(World, FVector(0.f, 0.f, 10.f), FRotator::ZeroRotator, FVector(6.5f, 6.5f, 0.2f), CubeMesh, ShrineMat, TEXT("Architecture"), TEXT("CentralShrine_Dais"));
		const FVector ShrineCorners[4] = {
			FVector(290.f, 290.f, 150.f),
			FVector(290.f, -290.f, 150.f),
			FVector(-290.f, 290.f, 150.f),
			FVector(-290.f, -290.f, 150.f)
		};
		for (int32 i = 0; i < 4; ++i)
		{
			SpawnStaticBlock(World, ShrineCorners[i], FRotator::ZeroRotator, FVector(0.55f, 0.55f, 3.0f), CylinderMesh, GoldAccentMat, TEXT("Architecture"), FString::Printf(TEXT("ShrinePillar_%d"), i + 1));
		}

		// 4 Tactical Cover Quadrants + Alcove Framing Walls (>= 350cm navigation corridors)
		const FVector QuadrantSigns[4] = {
			FVector(1.f, 1.f, 1.f),
			FVector(1.f, -1.f, 1.f),
			FVector(-1.f, 1.f, 1.f),
			FVector(-1.f, -1.f, 1.f)
		};
		for (int32 i = 0; i < 4; ++i)
		{
			const float SX = QuadrantSigns[i].X;
			const float SY = QuadrantSigns[i].Y;
			SpawnStaticBlock(World, FVector(850.f * SX, 850.f * SY, 190.f), FRotator::ZeroRotator, FVector(1.8f, 1.8f, 3.8f), CubeMesh, CoverMat, TEXT("Cover"), FString::Printf(TEXT("MonolithPillar_%d"), i + 1));
			SpawnStaticBlock(World, FVector(1350.f * SX, 650.f * SY, 80.f), FRotator::ZeroRotator, FVector(0.7f, 3.2f, 1.6f), CubeMesh, CoverMat, TEXT("Cover"), FString::Printf(TEXT("CoverWall_A_%d"), i + 1));
			SpawnStaticBlock(World, FVector(650.f * SX, 1350.f * SY, 80.f), FRotator::ZeroRotator, FVector(3.2f, 0.7f, 1.6f), CubeMesh, CoverMat, TEXT("Cover"), FString::Printf(TEXT("CoverWall_B_%d"), i + 1));
		}

		// Alcove Framing Walls
		SpawnStaticBlock(World, FVector(1950.f, 320.f, 130.f), FRotator::ZeroRotator, FVector(4.5f, 0.6f, 2.6f), CubeMesh, WallMat, TEXT("Cover"), TEXT("AlcoveWall_North_E"));
		SpawnStaticBlock(World, FVector(1950.f, -320.f, 130.f), FRotator::ZeroRotator, FVector(4.5f, 0.6f, 2.6f), CubeMesh, WallMat, TEXT("Cover"), TEXT("AlcoveWall_North_W"));
		SpawnStaticBlock(World, FVector(720.f, 1950.f, 130.f), FRotator::ZeroRotator, FVector(0.6f, 4.5f, 2.6f), CubeMesh, WallMat, TEXT("Cover"), TEXT("AlcoveWall_East_N"));
		SpawnStaticBlock(World, FVector(80.f, 1950.f, 130.f), FRotator::ZeroRotator, FVector(0.6f, 4.5f, 2.6f), CubeMesh, WallMat, TEXT("Cover"), TEXT("AlcoveWall_East_S"));
		SpawnStaticBlock(World, FVector(720.f, -1950.f, 130.f), FRotator::ZeroRotator, FVector(0.6f, 4.5f, 2.6f), CubeMesh, WallMat, TEXT("Cover"), TEXT("AlcoveWall_West_N"));
		SpawnStaticBlock(World, FVector(80.f, -1950.f, 130.f), FRotator::ZeroRotator, FVector(0.6f, 4.5f, 2.6f), CubeMesh, WallMat, TEXT("Cover"), TEXT("AlcoveWall_West_S"));

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		// Player Start (South Entry facing +X toward Central Shrine)
		if (APlayerStart* PlayerStart = World->SpawnActor<APlayerStart>(FVector(-1850.f, 0.f, 100.f), FRotator::ZeroRotator, SpawnParams))
		{
			PlayerStart->SetFolderPath(TEXT("Quest"));
			PlayerStart->SetActorLabel(TEXT("PlayerStart_SouthEntry"));
		}

		// Central Destiny Door (facing -X toward South Entry)
		if (ASDSDestinyDoor* DestinyDoor = World->SpawnActor<ASDSDestinyDoor>(FVector(0.f, 0.f, 20.f), FRotator(0.f, 180.f, 0.f), SpawnParams))
		{
			DestinyDoor->SetFolderPath(TEXT("Quest"));
			DestinyDoor->SetActorLabel(TEXT("DestinyDoor_Center"));
		}

		// 4 Key Spawn Points + Key Spawn Manager
		struct FKeyPointSpec
		{
			FVector Loc;
			FRotator Rot;
			const TCHAR* Zone;
			bool bDefault;
		};
		const FKeyPointSpec KeySpecs[4] = {
			{ FVector(1950.f, 0.f, 0.f), FRotator(0.f, 180.f, 0.f), TEXT("North Sanctum"), true },
			{ FVector(400.f, 1950.f, 0.f), FRotator(0.f, -90.f, 0.f), TEXT("East Vault"), false },
			{ FVector(400.f, -1950.f, 0.f), FRotator(0.f, 90.f, 0.f), TEXT("West Archive"), false },
			{ FVector(1650.f, -1650.f, 0.f), FRotator(0.f, 45.f, 0.f), TEXT("Northwest Crypt"), false }
		};
		TArray<TObjectPtr<ASDSKeySpawnPoint>> KeyPoints;
		for (int32 i = 0; i < 4; ++i)
		{
			if (ASDSKeySpawnPoint* Point = World->SpawnActor<ASDSKeySpawnPoint>(KeySpecs[i].Loc, KeySpecs[i].Rot, SpawnParams))
			{
				Point->ZoneName = FText::FromString(KeySpecs[i].Zone);
				Point->bIsFixedDefaultPoint = KeySpecs[i].bDefault;
				Point->SetFolderPath(TEXT("Quest"));
				Point->SetActorLabel(FString::Printf(TEXT("KeySpawnPoint_%s"), KeySpecs[i].Zone));
				KeyPoints.Add(Point);
			}
		}

		if (ASDSKeySpawnManager* KeyMgr = World->SpawnActor<ASDSKeySpawnManager>(FVector(0.f, 0.f, 200.f), FRotator::ZeroRotator, SpawnParams))
		{
			KeyMgr->SpawnMode = ESDSKeySpawnMode::RandomFromSpawnPoints;
			KeyMgr->CandidateSpawnPoints = KeyPoints;
			KeyMgr->SetFolderPath(TEXT("Quest"));
			KeyMgr->SetActorLabel(TEXT("KeySpawnManager"));
		}

		// 6 Enemy Spawn Portals + Encounter Director
		struct FPortalSpec
		{
			FVector Loc;
			FRotator Rot;
			const TCHAR* Tag;
		};
		const FPortalSpec PortalSpecs[6] = {
			{ FVector(1850.f, 1850.f, 0.f), FRotator(0.f, -135.f, 0.f), TEXT("Portal_NE") },
			{ FVector(1850.f, -1100.f, 0.f), FRotator(0.f, 150.f, 0.f), TEXT("Portal_NW") },
			{ FVector(1150.f, 2050.f, 0.f), FRotator(0.f, -110.f, 0.f), TEXT("Portal_EastNorth") },
			{ FVector(-1150.f, 2050.f, 0.f), FRotator(0.f, -70.f, 0.f), TEXT("Portal_EastSouth") },
			{ FVector(1150.f, -2050.f, 0.f), FRotator(0.f, 110.f, 0.f), TEXT("Portal_WestNorth") },
			{ FVector(-1150.f, -2050.f, 0.f), FRotator(0.f, 70.f, 0.f), TEXT("Portal_WestSouth") }
		};
		TArray<TObjectPtr<ASDSEnemySpawnPortal>> Portals;
		for (int32 i = 0; i < 6; ++i)
		{
			if (ASDSEnemySpawnPortal* Portal = World->SpawnActor<ASDSEnemySpawnPortal>(PortalSpecs[i].Loc, PortalSpecs[i].Rot, SpawnParams))
			{
				Portal->PortalTag = FName(PortalSpecs[i].Tag);
				Portal->SetFolderPath(TEXT("Encounters"));
				Portal->SetActorLabel(PortalSpecs[i].Tag);
				Portals.Add(Portal);
			}
		}

		if (ASDSEncounterDirector* Director = World->SpawnActor<ASDSEncounterDirector>(FVector(0.f, 0.f, 250.f), FRotator::ZeroRotator, SpawnParams))
		{
			Director->WaveConfig = WaveConfig;
			Director->SpawnPortals = Portals;
			Director->SetFolderPath(TEXT("Encounters"));
			Director->SetActorLabel(TEXT("EncounterDirector"));
		}

		// 6 Pickup Caches (3 Health, 3 MainArm Ammo)
		const FVector HealthLocs[3] = {
			FVector(-1550.f, -350.f, 10.f),
			FVector(250.f, 1750.f, 10.f),
			FVector(1750.f, -220.f, 10.f)
		};
		for (int32 i = 0; i < 3; ++i)
		{
			if (ASDSPickupActor* Pickup = World->SpawnActor<ASDSPickupActor>(HealthLocs[i], FRotator::ZeroRotator, SpawnParams))
			{
				Pickup->InitializeFromData(HealthPickupData);
				Pickup->SetFolderPath(TEXT("Pickups"));
				Pickup->SetActorLabel(FString::Printf(TEXT("Pickup_Health_%d"), i + 1));
			}
		}

		const FVector AmmoLocs[3] = {
			FVector(-1550.f, 350.f, 10.f),
			FVector(250.f, -1750.f, 10.f),
			FVector(1750.f, 220.f, 10.f)
		};
		for (int32 i = 0; i < 3; ++i)
		{
			if (ASDSPickupActor* Pickup = World->SpawnActor<ASDSPickupActor>(AmmoLocs[i], FRotator::ZeroRotator, SpawnParams))
			{
				Pickup->InitializeFromData(AmmoPickupData);
				Pickup->SetFolderPath(TEXT("Pickups"));
				Pickup->SetActorLabel(FString::Printf(TEXT("Pickup_Ammo_%d"), i + 1));
			}
		}

		// Dynamic Lumen Lighting & Atmosphere
		if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector(0.f, 0.f, 1200.f), FRotator(-48.f, -35.f, 0.f), SpawnParams))
		{
			if (UDirectionalLightComponent* DLC = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
			{
				DLC->SetMobility(EComponentMobility::Movable);
				DLC->SetIntensity(4.5f);
				DLC->SetLightColor(FLinearColor(0.86f, 0.91f, 1.0f));
			}
			Sun->SetFolderPath(TEXT("Lighting"));
			Sun->SetActorLabel(TEXT("DirectionalLight_Purgatory"));
		}

		if (ASkyLight* SkyLight = World->SpawnActor<ASkyLight>(FVector(0.f, 0.f, 1000.f), FRotator::ZeroRotator, SpawnParams))
		{
			if (USkyLightComponent* SLC = SkyLight->GetLightComponent())
			{
				SLC->SetMobility(EComponentMobility::Movable);
				SLC->bRealTimeCapture = true;
				SLC->SetIntensity(1.0f);
			}
			SkyLight->SetFolderPath(TEXT("Lighting"));
			SkyLight->SetActorLabel(TEXT("SkyLight_Purgatory"));
		}

		if (ASkyAtmosphere* SkyAtmo = World->SpawnActor<ASkyAtmosphere>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams))
		{
			SkyAtmo->SetFolderPath(TEXT("Lighting"));
			SkyAtmo->SetActorLabel(TEXT("SkyAtmosphere"));
		}

		if (AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>(FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, SpawnParams))
		{
			if (UExponentialHeightFogComponent* FogComp = Fog->GetComponent())
			{
				FogComp->SetFogDensity(0.012f);
			}
			Fog->SetFolderPath(TEXT("Lighting"));
			Fog->SetActorLabel(TEXT("ExponentialHeightFog"));
		}

		if (APostProcessVolume* PPV = World->SpawnActor<APostProcessVolume>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams))
		{
			PPV->bUnbound = true;
			PPV->SetFolderPath(TEXT("Lighting"));
			PPV->SetActorLabel(TEXT("PostProcessVolume_Global"));
		}

		if (APointLight* ShrineLight = World->SpawnActor<APointLight>(FVector(0.f, 0.f, 420.f), FRotator::ZeroRotator, SpawnParams))
		{
			if (UPointLightComponent* PLC = ShrineLight->PointLightComponent)
			{
				PLC->SetMobility(EComponentMobility::Movable);
				PLC->SetIntensity(8000.f);
				PLC->SetAttenuationRadius(1100.f);
				PLC->SetLightColor(FLinearColor(1.0f, 0.82f, 0.35f));
			}
			ShrineLight->SetFolderPath(TEXT("Lighting"));
			ShrineLight->SetActorLabel(TEXT("PointLight_ShrineBeacon"));
		}

		// Navigation (NavMeshBoundsVolume covering full 4800x4800 arena)
		if (ANavMeshBoundsVolume* NavVolume = World->SpawnActor<ANavMeshBoundsVolume>(FVector(0.f, 0.f, 200.f), FRotator::ZeroRotator, SpawnParams))
		{
			UCubeBuilder* CubeBuilder = NewObject<UCubeBuilder>(NavVolume);
			CubeBuilder->X = 5200.f;
			CubeBuilder->Y = 5200.f;
			CubeBuilder->Z = 1600.f;

			UModel* BrushModel = NewObject<UModel>(NavVolume);
			BrushModel->Initialize(nullptr, true);
			BrushModel->Bounds = FBoxSphereBounds(FBox(
				FVector(-CubeBuilder->X * 0.5f, -CubeBuilder->Y * 0.5f, -CubeBuilder->Z * 0.5f),
				FVector(CubeBuilder->X * 0.5f, CubeBuilder->Y * 0.5f, CubeBuilder->Z * 0.5f)));
			NavVolume->Brush = BrushModel;
			NavVolume->BrushBuilder = CubeBuilder;
			NavVolume->BrushType = EBrushType::Brush_Add;
			CubeBuilder->Build(World, NavVolume);

			if (UBrushComponent* BrushComp = NavVolume->GetBrushComponent())
			{
				BrushComp->Brush = BrushModel;
				BrushComp->UpdateBounds();
			}
			if (UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World))
			{
				NavSys->OnNavigationBoundsUpdated(NavVolume);
			}
			NavVolume->SetFolderPath(TEXT("Navigation"));
			NavVolume->SetActorLabel(TEXT("NavMeshBoundsVolume_Arena"));
		}

		FAssetRegistryModule::AssetCreated(World);
		const bool bSavedMain = SaveAssetPackage(World, MainMapPath);
		World->RemoveFromRoot();
		World->DestroyWorld(false);

		if (!bSavedMain)
		{
			UE_LOG(LogSuperDeadlyShooter, Error, TEXT("Failed to save /Game/Maps/L_Purgatory_Main."));
			return 1;
		}
		UE_LOG(LogSuperDeadlyShooter, Log, TEXT("Saved /Game/Maps/L_Purgatory_Main successfully."));
	}

	// 8. Build dedicated manual /Game/Maps/L_VerificationArena (3-Lane Campus Layout)
	{
		// Ensure persistent DataAssets exist for all Verification Arena stations
		USDSCharacterArchetypeDataAsset* ScoutArchetype = CreateOrReplaceAsset<USDSCharacterArchetypeDataAsset>(TEXT("/Game/Characters/Player/DA_Character_Scout"), bCreated);
		if (ScoutArchetype)
		{
			if (USDSCharacterArchetypeDataAsset* Template = USDSCharacterArchetypeDataAsset::CreateRuntimePreset(
				GetTransientPackage(), FText::FromString(TEXT("Scout")), 60.f, 950.f, 15.f, 10.f, FLinearColor(0.1f, 0.85f, 0.95f)))
			{
				UEngine::CopyPropertiesForUnrelatedObjects(Template, ScoutArchetype);
			}
			SaveAssetPackage(ScoutArchetype, TEXT("/Game/Characters/Player/DA_Character_Scout"));
		}

		USDSCharacterArchetypeDataAsset* HeavyArchetype = CreateOrReplaceAsset<USDSCharacterArchetypeDataAsset>(TEXT("/Game/Characters/Player/DA_Character_Heavy"), bCreated);
		if (HeavyArchetype)
		{
			if (USDSCharacterArchetypeDataAsset* Template = USDSCharacterArchetypeDataAsset::CreateRuntimePreset(
				GetTransientPackage(), FText::FromString(TEXT("Heavy")), 250.f, 320.f, 40.f, 20.f, FLinearColor(0.95f, 0.45f, 0.1f)))
			{
				UEngine::CopyPropertiesForUnrelatedObjects(Template, HeavyArchetype);
			}
			SaveAssetPackage(HeavyArchetype, TEXT("/Game/Characters/Player/DA_Character_Heavy"));
		}

		USDSPickupDataAsset* HealthPackDA = LoadObject<USDSPickupDataAsset>(nullptr, TEXT("/Game/Pickups/DA_Pickup_HealthPack.DA_Pickup_HealthPack"));
		USDSPickupDataAsset* MainAmmoDA = LoadObject<USDSPickupDataAsset>(nullptr, TEXT("/Game/Pickups/DA_Pickup_MainArmAmmo.DA_Pickup_MainArmAmmo"));
		USDSLootTableDataAsset* GuaranteedLootDA = CreateOrReplaceAsset<USDSLootTableDataAsset>(TEXT("/Game/Pickups/DA_LootTable_GuaranteedHealth"), bCreated);
		if (GuaranteedLootDA && HealthPackDA)
		{
			GuaranteedLootDA->OverallDropChance = 1.0f;
			GuaranteedLootDA->Entries.Reset();
			FSDSLootTableEntry Entry;
			Entry.PickupData = HealthPackDA;
			Entry.Weight = 1.0f;
			GuaranteedLootDA->Entries.Add(Entry);
			SaveAssetPackage(GuaranteedLootDA, TEXT("/Game/Pickups/DA_LootTable_GuaranteedHealth"));
		}

		USDSWeaponDataAsset* MainRifleDA = LoadObject<USDSWeaponDataAsset>(nullptr, TEXT("/Game/Weapons/DA_Weapon_MainRifle.DA_Weapon_MainRifle"));
		USDSWeaponDataAsset* LauncherDA = CreateOrReplaceAsset<USDSWeaponDataAsset>(TEXT("/Game/Weapons/DA_Weapon_GrenadeLauncher"), bCreated);
		if (LauncherDA)
		{
			if (USDSWeaponDataAsset* Template = USDSWeaponDataAsset::CreateDefaultGrenadeLauncherPreset(GetTransientPackage()))
			{
				UEngine::CopyPropertiesForUnrelatedObjects(Template, LauncherDA);
				LauncherDA->FireBehavior = DuplicateObject<USDSWeaponFireBehavior>(Template->FireBehavior, LauncherDA);
				SaveAssetPackage(LauncherDA, TEXT("/Game/Weapons/DA_Weapon_GrenadeLauncher"));
			}
		}

		USDSWeaponDataAsset* ShotgunDA = CreateOrReplaceAsset<USDSWeaponDataAsset>(TEXT("/Game/Weapons/DA_Weapon_Shotgun"), bCreated);
		if (ShotgunDA)
		{
			if (USDSWeaponDataAsset* Template = USDSWeaponDataAsset::CreateDefaultShotgunPreset(GetTransientPackage()))
			{
				UEngine::CopyPropertiesForUnrelatedObjects(Template, ShotgunDA);
				ShotgunDA->FireBehavior = DuplicateObject<USDSWeaponFireBehavior>(Template->FireBehavior, ShotgunDA);
				SaveAssetPackage(ShotgunDA, TEXT("/Game/Weapons/DA_Weapon_Shotgun"));
			}
		}

		auto CreateItemAsset = [&](const FString& Path, USDSInventoryItemDataAsset* Template) -> USDSInventoryItemDataAsset*
		{
			USDSInventoryItemDataAsset* ItemDA = CreateOrReplaceAsset<USDSInventoryItemDataAsset>(Path, bCreated);
			if (ItemDA && Template)
			{
				UEngine::CopyPropertiesForUnrelatedObjects(Template, ItemDA);
				SaveAssetPackage(ItemDA, Path);
			}
			return ItemDA;
		};

		USDSInventoryItemDataAsset* RustyCogDA = CreateItemAsset(TEXT("/Game/Data/Items/DA_Item_RustyCog"), USDSInventoryItemDataAsset::CreateDefaultRustyCogPreset(GetTransientPackage()));
		USDSInventoryItemDataAsset* AncientFuseDA = CreateItemAsset(TEXT("/Game/Data/Items/DA_Item_AncientFuse"), USDSInventoryItemDataAsset::CreateDefaultAncientFusePreset(GetTransientPackage()));
		USDSInventoryItemDataAsset* Key0001DA = CreateItemAsset(TEXT("/Game/Data/Items/DA_Item_Key0001"), USDSInventoryItemDataAsset::CreateDefaultKey0001Preset(GetTransientPackage()));

		USDSEnemyArchetypeDataAsset* FastGhoulDA = LoadObject<USDSEnemyArchetypeDataAsset>(nullptr, TEXT("/Game/Characters/Enemies/DA_Enemy_FastGhoul.DA_Enemy_FastGhoul"));
		USDSEnemyArchetypeDataAsset* SlowBruteDA = LoadObject<USDSEnemyArchetypeDataAsset>(nullptr, TEXT("/Game/Characters/Enemies/DA_Enemy_SlowBrute.DA_Enemy_SlowBrute"));
		USDSEnemyArchetypeDataAsset* MeleeStalkerDA = LoadObject<USDSEnemyArchetypeDataAsset>(nullptr, TEXT("/Game/Characters/Enemies/DA_Enemy_MeleeStalker.DA_Enemy_MeleeStalker"));

		const FString ArenaMapPath = TEXT("/Game/Maps/L_VerificationArena");
		const FString ArenaMapFilename = FPackageName::LongPackageNameToFilename(ArenaMapPath, FPackageName::GetMapPackageExtension());
		if (IFileManager::Get().FileExists(*ArenaMapFilename))
		{
			IFileManager::Get().Delete(*ArenaMapFilename, false, true);
		}
		UPackage* MapPkg = CreatePackage(*ArenaMapPath);
		UWorld* World = UWorld::CreateWorld(EWorldType::Editor, false, FName(TEXT("L_VerificationArena")), MapPkg, false);
		if (World)
		{
			World->SetFlags(RF_Public | RF_Standalone);
			World->AddToRoot();

			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

			// 00_Environment: Spacious 16,000 x 10,000 cm floor + lighting
			SpawnStaticBlock(World, FVector(4500.f, 0.f, -50.f), FRotator::ZeroRotator, FVector(160.f, 100.f, 1.f), CubeMesh, FloorMat, TEXT("00_Environment"), TEXT("ArenaFloor"));

			if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector(0.f, 0.f, 1000.f), FRotator(-45.f, -35.f, 0.f), SpawnParams))
			{
				Sun->SetFolderPath(FName(TEXT("00_Environment")));
				if (UDirectionalLightComponent* DLC = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
				{
					DLC->SetMobility(EComponentMobility::Movable);
					DLC->SetIntensity(5.0f);
				}
			}
			if (ASkyLight* SkyLight = World->SpawnActor<ASkyLight>(FVector(0.f, 0.f, 800.f), FRotator::ZeroRotator, SpawnParams))
			{
				SkyLight->SetFolderPath(FName(TEXT("00_Environment")));
				if (USkyLightComponent* SLC = SkyLight->GetLightComponent())
				{
					SLC->SetMobility(EComponentMobility::Movable);
					SLC->bRealTimeCapture = true;
				}
			}
			if (ASkyAtmosphere* Sky = World->SpawnActor<ASkyAtmosphere>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams))
			{
				Sky->SetFolderPath(FName(TEXT("00_Environment")));
			}
			if (AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams))
			{
				Fog->SetFolderPath(FName(TEXT("00_Environment")));
			}

			// NavMesh covering the entire arena
			if (ANavMeshBoundsVolume* NavVolume = World->SpawnActor<ANavMeshBoundsVolume>(FVector(4500.f, 0.f, 200.f), FRotator::ZeroRotator, SpawnParams))
			{
				NavVolume->SetFolderPath(FName(TEXT("00_Environment")));
				NavVolume->SetActorLabel(TEXT("NavMeshBounds_VerificationArena"));
				UModel* BrushModel = NewObject<UModel>(NavVolume);
				BrushModel->Initialize(nullptr, true);
				BrushModel->Bounds = FBoxSphereBounds(FBox(FVector(-8500.f, -5500.f, -500.f), FVector(8500.f, 5500.f, 1500.f)));
				NavVolume->Brush = BrushModel;
				if (UBrushComponent* BrushComp = NavVolume->GetBrushComponent())
				{
					BrushComp->Brush = BrushModel;
					BrushComp->UpdateBounds();
				}
			}

			auto SpawnBayPad = [&](const FVector& Center, const FVector& Scale, const FName& Folder, const FString& Name)
			{
				SpawnStaticBlock(World, FVector(Center.X, Center.Y, -2.f), FRotator::ZeroRotator, Scale, CubeMesh, CoverMat, Folder, Name);
			};

			auto SpawnLabelledBlock = [&](const FVector& Loc, const FVector& Scale, UStaticMesh* Mesh, const FLinearColor& Color, const TCHAR* Label, float LabelZOffset, const FName& Folder, const FString& ActorName)
			{
				if (!Mesh) return;
				if (AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(Loc, FRotator::ZeroRotator, SpawnParams))
				{
					Actor->SetFolderPath(Folder);
					Actor->SetActorLabel(ActorName);
					Actor->SetMobility(EComponentMobility::Movable);
					UStaticMeshComponent* SMC = Actor->GetStaticMeshComponent();
					SMC->SetStaticMesh(Mesh);
					SMC->SetWorldScale3D(Scale);
					SMC->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
					if (UMaterialInstanceDynamic* DynMat = SMC->CreateAndSetMaterialInstanceDynamic(0))
					{
						DynMat->SetVectorParameterValue(TEXT("Color"), Color);
						DynMat->SetVectorParameterValue(TEXT("BaseColor"), Color);
					}
					if (Label && FCString::Strlen(Label) > 0)
					{
						UTextRenderComponent* TextComp = NewObject<UTextRenderComponent>(Actor);
						TextComp->RegisterComponent();
						TextComp->AttachToComponent(SMC, FAttachmentTransformRules::KeepRelativeTransform);
						TextComp->SetRelativeLocation(FVector(0.f, 0.f, LabelZOffset));
						TextComp->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
						TextComp->SetHorizontalAlignment(EHTA_Center);
						TextComp->SetWorldSize(28.f);
						TextComp->SetTextRenderColor(FColor::White);
						TextComp->SetText(FText::FromString(Label));
					}
				}
			};

			// =================================================================
			// Station 01: Foundation Verification (Center Spawn Plaza: 0, 0)
			// =================================================================
			const FName F01(TEXT("Station_01_Foundation"));
			SpawnBayPad(FVector(200.f, 0.f, 0.f), FVector(9.f, 7.f, 0.05f), F01, TEXT("S01_BayPad"));
			if (APlayerStart* PlayerStart = World->SpawnActor<APlayerStart>(FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, SpawnParams))
			{
				PlayerStart->SetFolderPath(F01);
				PlayerStart->SetActorLabel(TEXT("PlayerStart_Verification"));
			}
			if (ASDSVerificationMarker* S01Marker = World->SpawnActor<ASDSVerificationMarker>(FVector(0.f, 0.f, 5.f), FRotator::ZeroRotator, SpawnParams))
			{
				S01Marker->SetFolderPath(F01);
				S01Marker->SetActorLabel(TEXT("S01_Marker"));
				S01Marker->ConfigureMarker(FLinearColor::Green, FText::FromString(TEXT("STATION 01: FOUNDATION VERIFICATION")), FText::FromString(TEXT("Look ahead at the 3D Status Board")));
			}
			if (ASDSStatusBoardActor* Board = World->SpawnActor<ASDSStatusBoardActor>(FVector(450.f, 0.f, 5.f), FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				Board->SetFolderPath(F01);
				Board->SetActorLabel(TEXT("S01_StatusBoard"));
			}

			// =================================================================
			// Station 16: Side Arm Pistol & Player Melee (500, -850)
			// =================================================================
			const FName F16(TEXT("Station_16_SideArmAndMelee"));
			const FVector S16Origin(500.f, -850.f, 5.f);
			SpawnBayPad(S16Origin + FVector(120.f, 0.f, 0.f), FVector(9.f, 8.f, 0.05f), F16, TEXT("S16_BayPad"));
			if (ASDSVerificationMarker* S16Marker = World->SpawnActor<ASDSVerificationMarker>(S16Origin, FRotator::ZeroRotator, SpawnParams))
			{
				S16Marker->SetFolderPath(F16);
				S16Marker->SetActorLabel(TEXT("S16_Marker"));
				S16Marker->ConfigureMarker(FLinearColor(1.0f, 0.85f, 0.15f, 1.0f), FText::FromString(TEXT("STATION 16: SIDE ARM & MELEE")), FText::FromString(TEXT("[2/Scroll] Pistol | Yellow Ammo | [V] Melee Dummy")));
			}
			if (ASDSPickupActor* S16SideArmAmmo = World->SpawnActor<ASDSPickupActor>(S16Origin + FVector(160.f, -140.f, 0.f), FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				S16SideArmAmmo->SetFolderPath(F16);
				S16SideArmAmmo->SetActorLabel(TEXT("S16_SideArmAmmoPickup"));
				S16SideArmAmmo->InitializeFromData(SideArmAmmoData);
			}
			if (ASDSTargetDummyActor* S16MeleeDummy = World->SpawnActor<ASDSTargetDummyActor>(S16Origin + FVector(280.f, 140.f, 0.f), FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				S16MeleeDummy->SetFolderPath(F16);
				S16MeleeDummy->SetActorLabel(TEXT("S16_MeleeDummy"));
				S16MeleeDummy->ConfigureTarget(100.f, FLinearColor(0.95f, 0.55f, 0.15f, 1.0f), TEXT("MELEE TEST DUMMY"));
			}

			// =================================================================
			// Station 17: 2-Weapon Swap & Quest Item Inventory (500, -1250, 5)
			// =================================================================
			const FName F17(TEXT("Station_17_InventoryAndSwap"));
			const FVector S17Origin(500.f, -1250.f, 5.f);
			SpawnBayPad(S17Origin + FVector(120.f, 0.f, 0.f), FVector(9.f, 8.f, 0.05f), F17, TEXT("S17_BayPad"));
			if (ASDSVerificationMarker* S17Marker = World->SpawnActor<ASDSVerificationMarker>(S17Origin + FVector(0.f, 0.f, 120.f), FRotator::ZeroRotator, SpawnParams))
			{
				S17Marker->SetFolderPath(F17);
				S17Marker->SetActorLabel(TEXT("S17_Marker"));
				S17Marker->ConfigureMarker(FLinearColor(0.25f, 0.9f, 0.65f, 1.0f), FText::FromString(TEXT("STATION 17: 2-WEAPON SWAP & INVENTORY")), FText::FromString(TEXT("[E] Pick Up Items | [Q] Cycle Object | [E] Swap Shotgun")));
			}
			auto SpawnS17Item = [&](const FVector& Offset, USDSInventoryItemDataAsset* ItemAsset, const FString& Label)
			{
				if (ASDSInventoryItemPickupActor* Pickup = World->SpawnActor<ASDSInventoryItemPickupActor>(S17Origin + Offset, FRotator::ZeroRotator, SpawnParams))
				{
					Pickup->SetFolderPath(F17);
					Pickup->SetActorLabel(Label);
					Pickup->ConfigureItemPickup(ItemAsset);
				}
			};
			SpawnS17Item(FVector(140.f, -180.f, 0.f), RustyCogDA, TEXT("S17_Item_RustyCog"));
			SpawnS17Item(FVector(140.f, -60.f, 0.f), AncientFuseDA, TEXT("S17_Item_AncientFuse"));
			SpawnS17Item(FVector(140.f, 60.f, 0.f), Key0001DA, TEXT("S17_Item_Key0001"));

			if (ASDSWeaponPickupActor* S17SwapPedestal = World->SpawnActor<ASDSWeaponPickupActor>(S17Origin + FVector(140.f, 180.f, 0.f), FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				S17SwapPedestal->SetFolderPath(F17);
				S17SwapPedestal->SetActorLabel(TEXT("S17_ShotgunSwapPedestal"));
				S17SwapPedestal->bSwapWithEquippedWeapon = true;
				S17SwapPedestal->ConfigureWeaponPickup(ShotgunDA, FLinearColor(0.95f, 0.35f, 0.2f, 1.0f));
			}

			// =================================================================
			// Station 18: Puzzle Combinator & Wrong-Combination Feedback (500, 1350, 5)
			// =================================================================
			const FName F18(TEXT("Station_18_PuzzleCombinator"));
			const FVector S18Origin(500.f, 1350.f, 5.f);
			SpawnBayPad(S18Origin + FVector(120.f, 0.f, 0.f), FVector(9.f, 8.f, 0.05f), F18, TEXT("S18_BayPad"));
			if (ASDSVerificationMarker* S18Marker = World->SpawnActor<ASDSVerificationMarker>(S18Origin + FVector(0.f, 0.f, 120.f), FRotator::ZeroRotator, SpawnParams))
			{
				S18Marker->SetFolderPath(F18);
				S18Marker->SetActorLabel(TEXT("S18_Marker"));
				S18Marker->ConfigureMarker(FLinearColor(0.95f, 0.65f, 0.2f, 1.0f), FText::FromString(TEXT("STATION 18: PUZZLE COMBINATOR & FEEDBACK")), FText::FromString(TEXT("[E] Pick Up Items | [Q] Cycle Object | [E] Power Box")));
			}
			auto SpawnS18Item = [&](const FVector& Offset, USDSInventoryItemDataAsset* ItemAsset, const FString& Label)
			{
				if (ASDSInventoryItemPickupActor* Pickup = World->SpawnActor<ASDSInventoryItemPickupActor>(S18Origin + Offset, FRotator::ZeroRotator, SpawnParams))
				{
					Pickup->SetFolderPath(F18);
					Pickup->SetActorLabel(Label);
					Pickup->ConfigureItemPickup(ItemAsset);
				}
			};
			SpawnS18Item(FVector(140.f, -180.f, 0.f), RustyCogDA, TEXT("S18_Item_RustyCog"));
			SpawnS18Item(FVector(140.f, -80.f, 0.f), AncientFuseDA, TEXT("S18_Item_AncientFuse"));

			ASDSInteractablePropActor* S18GlassCage = World->SpawnActor<ASDSInteractablePropActor>(S18Origin + FVector(160.f, 160.f, 0.f), FRotator(0.f, 180.f, 0.f), SpawnParams);
			if (S18GlassCage)
			{
				S18GlassCage->SetFolderPath(F18);
				S18GlassCage->SetActorLabel(TEXT("S18_GlassCage"));
				S18GlassCage->ConfigureAsGlassCage();
			}
			SpawnS18Item(FVector(160.f, 160.f, 55.f), Key0001DA, TEXT("S18_Item_Key0001"));

			if (ASDSInteractablePropActor* S18PowerBox = World->SpawnActor<ASDSInteractablePropActor>(S18Origin + FVector(140.f, 40.f, 0.f), FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				S18PowerBox->SetFolderPath(F18);
				S18PowerBox->SetActorLabel(TEXT("S18_PowerBox"));
				S18PowerBox->ConfigureAsPowerBox();
				if (USDSInteractableComponent* PowerBoxComp = S18PowerBox->GetInteractableComponent())
				{
					PowerBoxComp->RequiredEquippedItemTag = SDSGameplayTags::Item_Puzzle_Fuse;
					PowerBoxComp->bConsumeEquippedItemOnSuccess = true;
					if (S18GlassCage)
					{
						PowerBoxComp->LinkedTargetActorsToActivate.Add(S18GlassCage);
					}
				}
			}

			// =================================================================
			// Left Wing (Y = -2200): Stations 02, 03, 04, 05, 15
			// =================================================================
			// Station 02: Movement & Camera Goal (1200, -2200)
			const FName F02(TEXT("Station_02_Movement"));
			const FVector S02Origin(1200.f, -2200.f, 5.f);
			SpawnBayPad(S02Origin, FVector(10.f, 11.f, 0.05f), F02, TEXT("S02_BayPad"));
			SpawnLabelledBlock(S02Origin + FVector(-200.f, -350.f, 100.f), FVector(0.8f, 0.8f, 2.0f), CylinderMesh, FLinearColor(0.9f, 0.25f, 0.2f), TEXT("TARGET A (LEFT)"), 65.f, F02, TEXT("S02_TargetA"));
			SpawnLabelledBlock(S02Origin + FVector(250.f, 0.f, 100.f), FVector(0.8f, 0.8f, 2.0f), CylinderMesh, FLinearColor(0.9f, 0.65f, 0.1f), TEXT("TARGET B (FRONT)"), 65.f, F02, TEXT("S02_TargetB"));
			SpawnLabelledBlock(S02Origin + FVector(150.f, 350.f, 260.f), FVector(0.9f, 0.9f, 1.2f), CubeMesh, FLinearColor(0.8f, 0.2f, 0.8f), TEXT("TARGET C (ELEVATED)"), 80.f, F02, TEXT("S02_TargetC"));
			SpawnLabelledBlock(S02Origin + FVector(0.f, 0.f, 35.f), FVector(2.5f, 2.5f, 0.7f), CubeMesh, FLinearColor(0.1f, 0.45f, 1.0f), TEXT(""), 0.f, F02, TEXT("S02_JumpPlatform"));
			if (ASDSVerificationMarker* S02Marker = World->SpawnActor<ASDSVerificationMarker>(S02Origin + FVector(0.f, 0.f, 75.f), FRotator::ZeroRotator, SpawnParams))
			{
				S02Marker->SetFolderPath(F02);
				S02Marker->SetActorLabel(TEXT("S02_Marker"));
				S02Marker->ConfigureMarker(FLinearColor(0.1f, 0.45f, 1.0f), FText::FromString(TEXT("STATION 02: MOVEMENT & CAMERA GOAL")), FText::FromString(TEXT("Look at TARGET A/B/C, then jump onto this platform")));
			}

			// Station 03: Character Archetype Pads (2800, -2200)
			const FName F03(TEXT("Station_03_Archetypes"));
			const FVector S03Origin(2800.f, -2200.f, 5.f);
			SpawnBayPad(S03Origin, FVector(10.f, 10.f, 0.05f), F03, TEXT("S03_BayPad"));
			auto PlaceArchetypePad = [&](const FVector& Loc, USDSCharacterArchetypeDataAsset* Preset, const TCHAR* Label, const FString& Name)
			{
				if (ASDSArchetypePadActor* Pad = World->SpawnActor<ASDSArchetypePadActor>(Loc, FRotator::ZeroRotator, SpawnParams))
				{
					Pad->SetFolderPath(F03);
					Pad->SetActorLabel(Name);
					Pad->ConfigurePad(Preset, FText::FromString(Label));
				}
			};
			PlaceArchetypePad(S03Origin + FVector(0.f, -260.f, 0.f), ScoutArchetype, TEXT("PAD A: SCOUT\nSpeed 950 | HP 60"), TEXT("S03_Pad_Scout"));
			PlaceArchetypePad(S03Origin, BobArchetype, TEXT("PAD B: DEFAULT BOB\nSpeed 600 | HP 100"), TEXT("S03_Pad_Bob"));
			PlaceArchetypePad(S03Origin + FVector(0.f, 260.f, 0.f), HeavyArchetype, TEXT("PAD C: HEAVY\nSpeed 320 | HP 250"), TEXT("S03_Pad_Heavy"));
			if (ASDSStatReadoutWallActor* S03Wall = World->SpawnActor<ASDSStatReadoutWallActor>(S03Origin + FVector(300.f, 0.f, 0.f), FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				S03Wall->SetFolderPath(F03);
				S03Wall->SetActorLabel(TEXT("S03_StatReadoutWall"));
			}

			// Station 04: Damage Receiver & Hit Feedback (4400, -2200)
			const FName F04(TEXT("Station_04_DamageReceiver"));
			const FVector S04Origin(4400.f, -2200.f, 5.f);
			SpawnBayPad(S04Origin, FVector(8.f, 8.f, 0.05f), F04, TEXT("S04_BayPad"));
			ASDSTargetDummyActor* S04Dummy = World->SpawnActor<ASDSTargetDummyActor>(S04Origin + FVector(0.f, 180.f, 0.f), FRotator(0.f, 180.f, 0.f), SpawnParams);
			if (S04Dummy)
			{
				S04Dummy->SetFolderPath(F04);
				S04Dummy->SetActorLabel(TEXT("S04_TargetDummy"));
			}
			if (ASDSDamageTriggerPadActor* S04Pad = World->SpawnActor<ASDSDamageTriggerPadActor>(S04Origin + FVector(0.f, -180.f, 0.f), FRotator::ZeroRotator, SpawnParams))
			{
				S04Pad->SetFolderPath(F04);
				S04Pad->SetActorLabel(TEXT("S04_DamageTriggerPad"));
				S04Pad->SetTargetActor(S04Dummy);
			}

			// Station 05: Hitscan Firing Line (6000, -2200)
			const FName F05(TEXT("Station_05_FiringLine"));
			const FVector S05Origin(6000.f, -2200.f, 5.f);
			SpawnBayPad(S05Origin + FVector(200.f, 0.f, 0.f), FVector(11.f, 9.f, 0.05f), F05, TEXT("S05_BayPad"));
			if (ASDSVerificationMarker* S05Marker = World->SpawnActor<ASDSVerificationMarker>(S05Origin, FRotator::ZeroRotator, SpawnParams))
			{
				S05Marker->SetFolderPath(F05);
				S05Marker->SetActorLabel(TEXT("S05_Marker"));
				S05Marker->ConfigureMarker(FLinearColor(1.0f, 0.85f, 0.0f, 1.0f), FText::FromString(TEXT("STATION 05: FIRING LINE")), FText::FromString(TEXT("LMB: Shoot 50HP Targets | R: Reload")));
			}
			const float S05Offsets[3] = { -200.f, 0.f, 200.f };
			for (int32 i = 0; i < 3; ++i)
			{
				if (ASDSTargetDummyActor* Target = World->SpawnActor<ASDSTargetDummyActor>(S05Origin + FVector(520.f, S05Offsets[i], 0.f), FRotator(0.f, 180.f, 0.f), SpawnParams))
				{
					Target->SetFolderPath(F05);
					Target->SetActorLabel(FString::Printf(TEXT("S05_Target_%d"), i + 1));
					Target->ConfigureTarget(50.f, FLinearColor(0.85f, 0.12f, 0.12f, 1.0f), FString::Printf(TEXT("TARGET %d"), i + 1));
				}
			}
			if (ASDSAmmoReadoutActor* S05Ammo = World->SpawnActor<ASDSAmmoReadoutActor>(S05Origin + FVector(120.f, 260.f, 140.f), FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				S05Ammo->SetFolderPath(F05);
				S05Ammo->SetActorLabel(TEXT("S05_AmmoReadout"));
			}

			// Station 15: Weapon Rack & Projectile Bounce Test (7800, -2200)
			const FName F15(TEXT("Station_15_WeaponsAndBounce"));
			const FVector S15Origin(7800.f, -2200.f, 5.f);
			SpawnBayPad(S15Origin + FVector(250.f, 0.f, 0.f), FVector(12.f, 12.f, 0.05f), F15, TEXT("S15_BayPad"));
			if (ASDSVerificationMarker* S15Marker = World->SpawnActor<ASDSVerificationMarker>(S15Origin, FRotator::ZeroRotator, SpawnParams))
			{
				S15Marker->SetFolderPath(F15);
				S15Marker->SetActorLabel(TEXT("S15_Marker"));
				S15Marker->ConfigureMarker(FLinearColor(1.0f, 0.4f, 0.1f, 1.0f), FText::FromString(TEXT("STATION 15: WEAPON RACK & BOUNCE TEST")), FText::FromString(TEXT("Equip Launcher [E] -> Fire at Angled Wall to hit Corner Dummies")));
			}
			const FVector RackBase = S15Origin + FVector(0.f, 280.f, 0.f);
			const FRotator RackRot(0.f, -90.f, 0.f);
			if (ASDSWeaponPickupActor* LauncherPickup = World->SpawnActor<ASDSWeaponPickupActor>(RackBase + FVector(-150.f, 0.f, 0.f), RackRot, SpawnParams))
			{
				LauncherPickup->SetFolderPath(F15);
				LauncherPickup->SetActorLabel(TEXT("S15_Weapon_GrenadeLauncher"));
				LauncherPickup->ConfigureWeaponPickup(LauncherDA, FLinearColor(1.0f, 0.35f, 0.05f, 1.0f));
			}
			if (ASDSWeaponPickupActor* ShotgunPickup = World->SpawnActor<ASDSWeaponPickupActor>(RackBase, RackRot, SpawnParams))
			{
				ShotgunPickup->SetFolderPath(F15);
				ShotgunPickup->SetActorLabel(TEXT("S15_Weapon_Shotgun"));
				ShotgunPickup->ConfigureWeaponPickup(ShotgunDA, FLinearColor(1.0f, 0.8f, 0.15f, 1.0f));
			}
			if (ASDSWeaponPickupActor* RiflePickup = World->SpawnActor<ASDSWeaponPickupActor>(RackBase + FVector(150.f, 0.f, 0.f), RackRot, SpawnParams))
			{
				RiflePickup->SetFolderPath(F15);
				RiflePickup->SetActorLabel(TEXT("S15_Weapon_MainRifle"));
				RiflePickup->ConfigureWeaponPickup(MainRifleDA, FLinearColor(0.2f, 0.8f, 1.0f, 1.0f));
			}
			SpawnStaticBlock(World, S15Origin + FVector(550.f, 0.f, 150.f), FRotator(0.f, 45.f, 0.f), FVector(0.4f, 4.0f, 3.0f), CubeMesh, ShrineMat, F15, TEXT("S15_DeflectorWall"));
			SpawnStaticBlock(World, S15Origin + FVector(330.f, -360.f, 150.f), FRotator::ZeroRotator, FVector(0.4f, 3.2f, 3.0f), CubeMesh, WallMat, F15, TEXT("S15_CoverBaffleWall"));
			const FVector ClusterCenter = S15Origin + FVector(550.f, -420.f, 0.f);
			const FVector DummyOffsets[3] = { FVector::ZeroVector, FVector(95.f, -60.f, 0.f), FVector(-95.f, -60.f, 0.f) };
			for (int32 i = 0; i < 3; ++i)
			{
				if (ASDSTargetDummyActor* CornerDummy = World->SpawnActor<ASDSTargetDummyActor>(ClusterCenter + DummyOffsets[i], FRotator(0.f, 90.f, 0.f), SpawnParams))
				{
					CornerDummy->SetFolderPath(F15);
					CornerDummy->SetActorLabel(FString::Printf(TEXT("S15_CornerDummy_%d"), i + 1));
					CornerDummy->ConfigureTarget(100.f, FLinearColor(0.9f, 0.2f, 0.1f, 1.0f), FString::Printf(TEXT("CORNER DUMMY %d"), i + 1));
				}
			}

			// =================================================================
			// Center Spine (Y = 0): Stations 06, 07, 08, 09
			// =================================================================
			// Station 06: Manual Interaction (1600, 0)
			const FName F06(TEXT("Station_06_Interaction"));
			const FVector S06Origin(1600.f, 0.f, 5.f);
			SpawnBayPad(S06Origin, FVector(8.f, 8.f, 0.05f), F06, TEXT("S06_BayPad"));
			if (ASDSVerificationMarker* S06Marker = World->SpawnActor<ASDSVerificationMarker>(S06Origin, FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				S06Marker->SetFolderPath(F06);
				S06Marker->SetActorLabel(TEXT("S06_Marker"));
				S06Marker->ConfigureMarker(FLinearColor(0.2f, 0.75f, 0.95f, 1.0f), FText::FromString(TEXT("STATION 06: MANUAL INTERACTION")), FText::FromString(TEXT("Aim at Drawer/Lever & Press [E]")));
			}
			if (ASDSInteractablePropActor* Drawer = World->SpawnActor<ASDSInteractablePropActor>(S06Origin + FVector(180.f, -130.f, 0.f), FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				Drawer->SetFolderPath(F06);
				Drawer->SetActorLabel(TEXT("S06_SupplyDrawer"));
				Drawer->ConfigureAsSupplyDrawer();
			}
			if (ASDSInteractablePropActor* Lever = World->SpawnActor<ASDSInteractablePropActor>(S06Origin + FVector(180.f, 130.f, 0.f), FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				Lever->SetFolderPath(F06);
				Lever->SetActorLabel(TEXT("S06_SecurityLever"));
				Lever->ConfigureAsSecurityLever();
			}

			// Station 07: Pickups & Loot (3200, 0)
			const FName F07(TEXT("Station_07_PickupsAndLoot"));
			const FVector S07Origin(3200.f, 0.f, 5.f);
			SpawnBayPad(S07Origin + FVector(150.f, 0.f, 0.f), FVector(10.f, 10.f, 0.05f), F07, TEXT("S07_BayPad"));
			if (ASDSVerificationMarker* S07Marker = World->SpawnActor<ASDSVerificationMarker>(S07Origin, FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				S07Marker->SetFolderPath(F07);
				S07Marker->SetActorLabel(TEXT("S07_Marker"));
				S07Marker->ConfigureMarker(FLinearColor(0.15f, 0.9f, 0.35f, 1.0f), FText::FromString(TEXT("STATION 07: PICKUPS & LOOT")), FText::FromString(TEXT("Step on -40HP Pad -> Collect Pickups -> Destroy Loot Dummy")));
			}
			if (ASDSDamageTriggerPadActor* SelfDamagePad = World->SpawnActor<ASDSDamageTriggerPadActor>(S07Origin + FVector(0.f, -200.f, 0.f), FRotator::ZeroRotator, SpawnParams))
			{
				SelfDamagePad->SetFolderPath(F07);
				SelfDamagePad->SetActorLabel(TEXT("S07_SelfDamagePad"));
				SelfDamagePad->ConfigurePad(40.0f, TEXT("-40 HP TEST PAD"), true);
			}
			if (ASDSPickupActor* HealthPickup = World->SpawnActor<ASDSPickupActor>(S07Origin + FVector(180.f, -90.f, 0.f), FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				HealthPickup->SetFolderPath(F07);
				HealthPickup->SetActorLabel(TEXT("S07_HealthPickup"));
				HealthPickup->InitializeFromData(HealthPackDA);
			}
			if (ASDSPickupActor* AmmoPickup = World->SpawnActor<ASDSPickupActor>(S07Origin + FVector(180.f, 90.f, 0.f), FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				AmmoPickup->SetFolderPath(F07);
				AmmoPickup->SetActorLabel(TEXT("S07_AmmoPickup"));
				AmmoPickup->InitializeFromData(MainAmmoDA);
			}
			if (ASDSTargetDummyActor* LootDummy = World->SpawnActor<ASDSTargetDummyActor>(S07Origin + FVector(360.f, 180.f, 0.f), FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				LootDummy->SetFolderPath(F07);
				LootDummy->SetActorLabel(TEXT("S07_LootDummy"));
				LootDummy->ConfigureTarget(50.0f, FLinearColor(0.2f, 0.85f, 0.45f, 1.0f), TEXT("LOOT DUMMY (100% DROP)"));
				USDSLootDropComponent* LootDropper = NewObject<USDSLootDropComponent>(LootDummy, TEXT("LootDropComponent"));
				LootDropper->SetLootTable(GuaranteedLootDA);
				LootDummy->AddInstanceComponent(LootDropper);
			}
			if (ASDSStatReadoutWallActor* S07Wall = World->SpawnActor<ASDSStatReadoutWallActor>(S07Origin + FVector(150.f, -380.f, 0.f), FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				S07Wall->SetFolderPath(F07);
				S07Wall->SetActorLabel(TEXT("S07_StatReadoutWall"));
			}
			if (ASDSAmmoReadoutActor* S07Ammo = World->SpawnActor<ASDSAmmoReadoutActor>(S07Origin + FVector(120.f, 380.f, 140.f), FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				S07Ammo->SetFolderPath(F07);
				S07Ammo->SetActorLabel(TEXT("S07_AmmoReadout"));
			}

			// Station 08: AI Aggro & Chase (4800, 0)
			const FName F08(TEXT("Station_08_AIAggro"));
			const FVector S08Origin(4800.f, 0.f, 5.f);
			SpawnBayPad(S08Origin + FVector(250.f, 0.f, 0.f), FVector(11.f, 9.f, 0.05f), F08, TEXT("S08_BayPad"));
			if (ASDSVerificationMarker* S08Marker = World->SpawnActor<ASDSVerificationMarker>(S08Origin, FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				S08Marker->SetFolderPath(F08);
				S08Marker->SetActorLabel(TEXT("S08_Marker"));
				S08Marker->ConfigureMarker(FLinearColor(1.0f, 0.85f, 0.1f, 1.0f), FText::FromString(TEXT("STATION 08: AI AGGRO ZONE")), FText::FromString(TEXT("Cross yellow Aggro Line -> Verify 550 vs 280 Chase Speed -> Shoot to Kill")));
			}
			ASDSEnemyAggroLineActor* AggroLine = World->SpawnActor<ASDSEnemyAggroLineActor>(S08Origin + FVector(140.f, 0.f, 95.f), FRotator::ZeroRotator, SpawnParams);
			if (AggroLine)
			{
				AggroLine->SetFolderPath(F08);
				AggroLine->SetActorLabel(TEXT("S08_AggroLine"));
			}
			if (ASDSEnemyCharacter* FastGhoul = World->SpawnActor<ASDSEnemyCharacter>(S08Origin + FVector(520.f, -180.f, 90.f), FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				FastGhoul->SetFolderPath(F08);
				FastGhoul->SetActorLabel(TEXT("S08_FastGhoul"));
				FastGhoul->SetDefaultArchetype(FastGhoulDA);
				if (FastGhoul->GetEnemyAIComponent())
				{
					FastGhoul->GetEnemyAIComponent()->SetAutoAggroByRadius(false);
				}
				if (AggroLine)
				{
					AggroLine->LinkedEnemies.Add(FastGhoul);
				}
			}
			if (ASDSEnemyCharacter* SlowBrute = World->SpawnActor<ASDSEnemyCharacter>(S08Origin + FVector(520.f, 180.f, 90.f), FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				SlowBrute->SetFolderPath(F08);
				SlowBrute->SetActorLabel(TEXT("S08_SlowBrute"));
				SlowBrute->SetDefaultArchetype(SlowBruteDA);
				if (SlowBrute->GetEnemyAIComponent())
				{
					SlowBrute->GetEnemyAIComponent()->SetAutoAggroByRadius(false);
				}
				if (AggroLine)
				{
					AggroLine->LinkedEnemies.Add(SlowBrute);
				}
			}

			// Station 09: Melee Combat & Loot (6600, 0)
			const FName F09(TEXT("Station_09_MeleeCombat"));
			const FVector S09Origin(6600.f, 0.f, 5.f);
			SpawnBayPad(S09Origin + FVector(200.f, 0.f, 0.f), FVector(10.f, 9.f, 0.05f), F09, TEXT("S09_BayPad"));
			if (ASDSVerificationMarker* S09Marker = World->SpawnActor<ASDSVerificationMarker>(S09Origin, FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				S09Marker->SetFolderPath(F09);
				S09Marker->SetActorLabel(TEXT("S09_Marker"));
				S09Marker->ConfigureMarker(FLinearColor(0.15f, 0.85f, 0.3f, 1.0f), FText::FromString(TEXT("STATION 09: MELEE COMBAT & LOOT")), FText::FromString(TEXT("Step on Spawner Pad -> Melee Stalker attacks (100 -> 85 HP), kill to drop loot")));
			}
			if (ASDSEnemySpawnerPad* SpawnerPad = World->SpawnActor<ASDSEnemySpawnerPad>(S09Origin + FVector(140.f, 0.f, 52.f), FRotator::ZeroRotator, SpawnParams))
			{
				SpawnerPad->SetFolderPath(F09);
				SpawnerPad->SetActorLabel(TEXT("S09_SpawnerPad"));
				SpawnerPad->EnemyArchetype = MeleeStalkerDA;
				SpawnerPad->SpawnCount = 1;
				SpawnerPad->MaxActiveEnemies = 1;
				SpawnerPad->SpawnOffset = FVector(350.f, 0.f, 90.f);
				SpawnerPad->bAutoAggroPlayerOnSpawn = true;
				SpawnerPad->SetPadLabel(TEXT("SPAWN MELEE STALKER"));
			}
			if (ASDSStatReadoutWallActor* S09Wall = World->SpawnActor<ASDSStatReadoutWallActor>(S09Origin + FVector(0.f, 260.f, 120.f), FRotator(0.f, -90.f, 0.f), SpawnParams))
			{
				S09Wall->SetFolderPath(F09);
				S09Wall->SetActorLabel(TEXT("S09_StatReadoutWall"));
			}

			// =================================================================
			// Right Wing (Y = +2200): Stations 10 & 11
			// =================================================================
			// Station 10: The Destiny Door (3200, +2200)
			const FName F10(TEXT("Station_10_DestinyDoor"));
			const FVector S10Origin(3200.f, 2200.f, 5.f);
			SpawnBayPad(S10Origin + FVector(120.f, 0.f, 0.f), FVector(9.f, 8.f, 0.05f), F10, TEXT("S10_BayPad"));
			if (ASDSVerificationMarker* S10Marker = World->SpawnActor<ASDSVerificationMarker>(S10Origin, FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				S10Marker->SetFolderPath(F10);
				S10Marker->SetActorLabel(TEXT("S10_Marker"));
				S10Marker->ConfigureMarker(FLinearColor(1.0f, 0.8f, 0.15f, 1.0f), FText::FromString(TEXT("STATION 10: THE DESTINY DOOR")), FText::FromString(TEXT("Try Door (Locked) -> Pick up Key_asset_0001 -> Open Door (Green)")));
			}
			ASDSDestinyDoor* DestinyDoor = World->SpawnActor<ASDSDestinyDoor>(S10Origin + FVector(240.f, 0.f, 0.f), FRotator::ZeroRotator, SpawnParams);
			if (DestinyDoor)
			{
				DestinyDoor->SetFolderPath(F10);
				DestinyDoor->SetActorLabel(TEXT("S10_DestinyDoor"));
			}
			if (ASDSKeyPickupActor* KeyPickup = World->SpawnActor<ASDSKeyPickupActor>(S10Origin + FVector(0.f, -240.f, 0.f), FRotator::ZeroRotator, SpawnParams))
			{
				KeyPickup->SetFolderPath(F10);
				KeyPickup->SetActorLabel(TEXT("S10_KeyPickup"));
			}

			// Station 11: Kill Counter & Ending Evaluator (5000, +2200)
			const FName F11(TEXT("Station_11_Endings"));
			const FVector S11Origin(5000.f, 2200.f, 5.f);
			SpawnBayPad(S11Origin + FVector(150.f, 0.f, 0.f), FVector(10.f, 10.f, 0.05f), F11, TEXT("S11_BayPad"));
			if (ASDSVerificationMarker* S11Marker = World->SpawnActor<ASDSVerificationMarker>(S11Origin, FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				S11Marker->SetFolderPath(F11);
				S11Marker->SetActorLabel(TEXT("S11_Marker"));
				S11Marker->ConfigureMarker(FLinearColor(0.25f, 0.85f, 1.0f, 1.0f), FText::FromString(TEXT("STATION 11: KILL COUNTER & ENDING EVALUATOR")), FText::FromString(TEXT("Pick up Key -> Press [E] Set Kills -> Open Destiny Door | Or step on Hazard Pad [Final Z]")));
			}
			auto PlaceEndingBtn = [&](const FVector& Loc, ESDSKillScoreButtonMode Mode, int32 Kills, const TCHAR* Label, const FLinearColor& Color, ASDSDestinyDoor* Door, const FString& Name)
			{
				if (ASDSKillScoreButtonActor* Btn = World->SpawnActor<ASDSKillScoreButtonActor>(Loc, FRotator(0.f, 180.f, 0.f), SpawnParams))
				{
					Btn->SetFolderPath(F11);
					Btn->SetActorLabel(Name);
					Btn->ConfigureButton(Mode, Kills, FText::FromString(Label), Color, Door);
				}
			};
			PlaceEndingBtn(S11Origin + FVector(140.f, -210.f, 0.f), ESDSKillScoreButtonMode::SetKills, 5, TEXT("Set Kills = 5 [Final A]"), FLinearColor(0.15f, 0.85f, 1.0f, 1.0f), DestinyDoor, TEXT("S11_Btn_FinalA"));
			PlaceEndingBtn(S11Origin + FVector(140.f, -70.f, 0.f), ESDSKillScoreButtonMode::SetKills, 35, TEXT("Set Kills = 35 [Final B]"), FLinearColor(1.0f, 0.75f, 0.15f, 1.0f), DestinyDoor, TEXT("S11_Btn_FinalB"));
			PlaceEndingBtn(S11Origin + FVector(140.f, 70.f, 0.f), ESDSKillScoreButtonMode::SetKills, 105, TEXT("Set Kills = 105 [Final C]"), FLinearColor(0.25f, 1.0f, 0.45f, 1.0f), DestinyDoor, TEXT("S11_Btn_FinalC"));
			PlaceEndingBtn(S11Origin + FVector(140.f, 210.f, 0.f), ESDSKillScoreButtonMode::TriggerPlayerDeath, 0, TEXT("Trigger Player Death [Final Z]"), FLinearColor(1.0f, 0.15f, 0.15f, 1.0f), nullptr, TEXT("S11_Btn_FinalZ"));

			if (ASDSEndingReadoutActor* EndingReadout = World->SpawnActor<ASDSEndingReadoutActor>(S11Origin + FVector(300.f, 0.f, 120.f), FRotator(0.f, 180.f, 0.f), SpawnParams))
			{
				EndingReadout->SetFolderPath(F11);
				EndingReadout->SetActorLabel(TEXT("S11_EndingReadout"));
			}
			if (ASDSDamageTriggerPadActor* HazardPad = World->SpawnActor<ASDSDamageTriggerPadActor>(S11Origin + FVector(0.f, 320.f, 0.f), FRotator::ZeroRotator, SpawnParams))
			{
				HazardPad->SetFolderPath(F11);
				HazardPad->SetActorLabel(TEXT("S11_LethalHazardPad"));
				HazardPad->ConfigurePad(9999.0f, TEXT("LETHAL HAZARD PAD [FINAL Z]"), true);
			}

			FAssetRegistryModule::AssetCreated(World);
			const bool bSavedArena = SaveAssetPackage(World, ArenaMapPath);
			World->RemoveFromRoot();
			World->DestroyWorld(false);
			if (!bSavedArena)
			{
				UE_LOG(LogSuperDeadlyShooter, Error, TEXT("Failed to save /Game/Maps/L_VerificationArena."));
				return 1;
			}
			UE_LOG(LogSuperDeadlyShooter, Log, TEXT("Saved /Game/Maps/L_VerificationArena successfully."));
		}
	}

	UE_LOG(LogSuperDeadlyShooter, Log, TEXT("SDSBuildPurgatoryAssetsCommandlet completed all assets and maps."));
#endif
	return 0;
}
