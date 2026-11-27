#include "Tools/SDSBuildPurgatoryAssetsCommandlet.h"

#include "AI/SDSEnemyArchetypeDataAsset.h"
#include "AI/SDSEnemyMeleeAttackBehavior.h"
#include "Camera/SDSCameraProfileDataAsset.h"
#include "Character/SDSCharacterArchetypeDataAsset.h"
#include "Core/SDSGameplayTags.h"
#include "Encounters/SDSEncounterDirector.h"
#include "Encounters/SDSEnemySpawnPortal.h"
#include "Encounters/SDSWaveConfigDataAsset.h"
#include "Endings/SDSEndingConfigurationDataAsset.h"
#include "Pickups/SDSLootTableDataAsset.h"
#include "Pickups/SDSPickupActor.h"
#include "Pickups/SDSPickupDataAsset.h"
#include "Quest/SDSDestinyDoor.h"
#include "Quest/SDSKeySpawnManager.h"
#include "Quest/SDSKeySpawnPoint.h"
#include "SuperDeadlyShooter.h"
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
			NavVolume->BrushBuilder = CubeBuilder;
			NavVolume->BrushType = EBrushType::Brush_Add;
			CubeBuilder->Build(World, NavVolume);

			if (UBrushComponent* BrushComp = NavVolume->GetBrushComponent())
			{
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

	// 8. Build clean /Game/Maps/L_VerificationArena
	{
		const FString ArenaMapPath = TEXT("/Game/Maps/L_VerificationArena");
		UPackage* MapPkg = CreatePackage(*ArenaMapPath);
		UWorld* World = UWorld::CreateWorld(EWorldType::Editor, false, FName(TEXT("L_VerificationArena")), MapPkg, false);
		if (World)
		{
			World->SetFlags(RF_Public | RF_Standalone);
			World->AddToRoot();

			SpawnStaticBlock(World, FVector(0.f, 0.f, -50.f), FRotator::ZeroRotator, FVector(100.f, 100.f, 1.f), CubeMesh, FloorMat, TEXT("Architecture"), TEXT("ArenaFloor"));

			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

			if (APlayerStart* PlayerStart = World->SpawnActor<APlayerStart>(FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, SpawnParams))
			{
				PlayerStart->SetActorLabel(TEXT("PlayerStart_Verification"));
			}
			if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector(0.f, 0.f, 1000.f), FRotator(-45.f, -35.f, 0.f), SpawnParams))
			{
				if (UDirectionalLightComponent* DLC = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
				{
					DLC->SetMobility(EComponentMobility::Movable);
					DLC->SetIntensity(5.0f);
				}
			}
			if (ASkyLight* SkyLight = World->SpawnActor<ASkyLight>(FVector(0.f, 0.f, 800.f), FRotator::ZeroRotator, SpawnParams))
			{
				if (USkyLightComponent* SLC = SkyLight->GetLightComponent())
				{
					SLC->SetMobility(EComponentMobility::Movable);
					SLC->bRealTimeCapture = true;
				}
			}
			World->SpawnActor<ASkyAtmosphere>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
			World->SpawnActor<AExponentialHeightFog>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);

			FAssetRegistryModule::AssetCreated(World);
			SaveAssetPackage(World, ArenaMapPath);
			World->RemoveFromRoot();
			World->DestroyWorld(false);
		}
	}

	UE_LOG(LogSuperDeadlyShooter, Log, TEXT("SDSBuildPurgatoryAssetsCommandlet completed all assets and maps."));
#endif
	return 0;
}
