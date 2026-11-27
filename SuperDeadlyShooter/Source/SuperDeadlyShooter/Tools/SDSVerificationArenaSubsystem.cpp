#include "Tools/SDSVerificationArenaSubsystem.h"

#include "Quest/SDSDestinyDoor.h"
#include "Quest/SDSKeyPickupActor.h"

#include "AI/SDSEnemyAIComponent.h"
#include "AI/SDSEnemyArchetypeDataAsset.h"
#include "AI/SDSEnemyCharacter.h"
#include "AI/SDSEnemyMeleeAttackBehavior.h"
#include "Character/SDSCharacterArchetypeDataAsset.h"
#include "Components/BrushComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/SDSDeveloperSettings.h"
#include "Core/SDSGameplayTags.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Interaction/SDSInteractableComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Model.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavigationSystem.h"
#include "Pickups/SDSLootDropComponent.h"
#include "Pickups/SDSLootTableDataAsset.h"
#include "Pickups/SDSPickupActor.h"
#include "Pickups/SDSPickupDataAsset.h"
#include "SuperDeadlyShooter.h"
#include "Tools/SDSAmmoReadoutActor.h"
#include "Tools/SDSArchetypePadActor.h"
#include "Tools/SDSDamageTriggerPadActor.h"
#include "Tools/SDSEndingReadoutActor.h"
#include "Tools/SDSEnemyAggroLineActor.h"
#include "Tools/SDSEnemySpawnerPad.h"
#include "Tools/SDSKillScoreButtonActor.h"
#include "Tools/SDSInteractablePropActor.h"
#include "Tools/SDSStatReadoutWallActor.h"
#include "Tools/SDSTargetDummyActor.h"
#include "Tools/SDSStatusBoardActor.h"
#include "Tools/SDSVerificationMarker.h"
#include "Inventory/SDSInventoryItemDataAsset.h"
#include "Inventory/SDSInventoryItemPickupActor.h"
#include "Tools/SDSWeaponPickupActor.h"
#include "Weapons/SDSWeaponDataAsset.h"

bool USDSVerificationArenaSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}

	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld();
}

void USDSVerificationArenaSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	const USDSDeveloperSettings* Settings = USDSDeveloperSettings::Get();
	if (!Settings || !Settings->bAutoBuildVerificationArena)
	{
		return;
	}

	if (!Settings->bBuildInAnyMap)
	{
		const FString CurrentMapName = UGameplayStatics::GetCurrentLevelName(&InWorld, true);
		if (CurrentMapName != Settings->VerificationArenaMapName.ToString())
		{
			return;
		}
	}

	const FTransform SpawnTransform = ResolveSpawnTransform(InWorld);
	const FVector SpawnLocation = SpawnTransform.GetLocation();
	const FRotator SpawnRotation = SpawnTransform.GetRotation().Rotator();
	const FVector ForwardDir = FRotator(0.f, SpawnRotation.Yaw, 0.f).Vector();

	// Spawn Station 01 Verification Marker directly under the player spawn if none exists
	bool bHasMarker = false;
	for (TActorIterator<ASDSVerificationMarker> It(&InWorld); It; ++It)
	{
		bHasMarker = true;
		break;
	}

	if (!bHasMarker)
	{
		// Offset Z slightly below PlayerStart center so the floor pad rests near ground level
		const FVector MarkerLocation(SpawnLocation.X, SpawnLocation.Y, FMath::Max(0.f, SpawnLocation.Z - 90.f));
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		if (ASDSVerificationMarker* Marker = InWorld.SpawnActor<ASDSVerificationMarker>(MarkerLocation, FRotator::ZeroRotator, SpawnParams))
		{
			Marker->ConfigureMarker(
				Settings->DefaultPadColor,
				FText::FromString(TEXT("STATION 01: FOUNDATION VERIFICATION")),
				FText::FromString(TEXT("Look ahead at the 3D Status Board"))
			);
		}
	}

	// Spawn Status Board 400 units in front of the player, facing back toward the player
	bool bHasStatusBoard = false;
	for (TActorIterator<ASDSStatusBoardActor> It(&InWorld); It; ++It)
	{
		bHasStatusBoard = true;
		break;
	}

	if (!bHasStatusBoard)
	{
		const FVector BoardLocation = FVector(SpawnLocation.X, SpawnLocation.Y, FMath::Max(0.f, SpawnLocation.Z - 90.f)) + ForwardDir * 400.f;
		const FRotator BoardRotation = (-ForwardDir).Rotation();

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		if (ASDSStatusBoardActor* Board = InWorld.SpawnActor<ASDSStatusBoardActor>(BoardLocation, BoardRotation, SpawnParams))
		{
			Board->RefreshStatusDisplay();
		}
	}

	SDS_LOG(Log, TEXT("VerificationArenaSubsystem initialized Station 01 (NativeTagsLoaded=%s, Count=%d)"),
		SDSGameplayTags::AreNativeTagsLoaded() ? TEXT("OK") : TEXT("FAILED"),
		SDSGameplayTags::GetRegisteredTagCount());

	// Station 02: Look-target pillars (TARGET A, B, C) & jumpable blue platform
	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* CylinderMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	const FVector GroundOrigin(SpawnLocation.X, SpawnLocation.Y, FMath::Max(0.f, SpawnLocation.Z - 90.f));
	const FVector RightDir = FRotator(0.f, SpawnRotation.Yaw, 0.f).Quaternion().GetRightVector();

	auto SpawnLabelledMesh = [&](const FVector& Loc, const FVector& Scale, UStaticMesh* Mesh, const FLinearColor& Color, const TCHAR* Label, float LabelZOffset)
	{
		if (!Mesh) return;
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AStaticMeshActor* Actor = InWorld.SpawnActor<AStaticMeshActor>(Loc, FRotator::ZeroRotator, Params))
		{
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
			UTextRenderComponent* TextComp = NewObject<UTextRenderComponent>(Actor);
			TextComp->RegisterComponent();
			TextComp->AttachToComponent(SMC, FAttachmentTransformRules::KeepRelativeTransform);
			TextComp->SetRelativeLocation(FVector(0.f, 0.f, LabelZOffset));
			TextComp->SetRelativeRotation((-ForwardDir).Rotation());
			TextComp->SetHorizontalAlignment(EHTA_Center);
			TextComp->SetWorldSize(28.f);
			TextComp->SetTextRenderColor(FColor::White);
			TextComp->SetText(FText::FromString(Label));
		}
	};

	// TARGET A (Left), TARGET B (Front-Right), TARGET C (Elevated)
	SpawnLabelledMesh(GroundOrigin + ForwardDir * 350.f - RightDir * 350.f + FVector(0.f, 0.f, 100.f), FVector(0.8f, 0.8f, 2.0f), CylinderMesh, FLinearColor(0.9f, 0.25f, 0.2f), TEXT("TARGET A (LEFT)"), 65.f);
	SpawnLabelledMesh(GroundOrigin + ForwardDir * 650.f + RightDir * 150.f + FVector(0.f, 0.f, 100.f), FVector(0.8f, 0.8f, 2.0f), CylinderMesh, FLinearColor(0.9f, 0.65f, 0.1f), TEXT("TARGET B (FRONT)"), 65.f);
	SpawnLabelledMesh(GroundOrigin + ForwardDir * 550.f + RightDir * 400.f + FVector(0.f, 0.f, 260.f), FVector(0.9f, 0.9f, 1.2f), CubeMesh, FLinearColor(0.8f, 0.2f, 0.8f), TEXT("TARGET C (ELEVATED)"), 80.f);

	// Jumpable blue platform + Station 02 Marker
	const FVector PlatformLoc = GroundOrigin + ForwardDir * 350.f + RightDir * 250.f + FVector(0.f, 0.f, 35.f);
	SpawnLabelledMesh(PlatformLoc, FVector(2.5f, 2.5f, 0.7f), CubeMesh, FLinearColor(0.1f, 0.45f, 1.0f), TEXT(""), 0.f);

	FActorSpawnParameters MarkerParams;
	MarkerParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ASDSVerificationMarker* S02Marker = InWorld.SpawnActor<ASDSVerificationMarker>(PlatformLoc + FVector(0.f, 0.f, 40.f), FRotator::ZeroRotator, MarkerParams))
	{
		S02Marker->ConfigureMarker(
			FLinearColor(0.1f, 0.45f, 1.0f),
			FText::FromString(TEXT("STATION 02: MOVEMENT & CAMERA GOAL")),
			FText::FromString(TEXT("Look at TARGET A/B/C, then jump onto this platform"))
		);
	}

	// Station 03: Character Archetype Pads (Scout, Default Bob, Heavy) + 3D Stat Readout Wall
	const FVector S03Origin = GroundOrigin - RightDir * 550.f + ForwardDir * 150.f;
	USDSCharacterArchetypeDataAsset* ScoutPreset = USDSCharacterArchetypeDataAsset::CreateRuntimePreset(
		&InWorld, FText::FromString(TEXT("Scout")), 60.f, 950.f, 15.f, 10.f, FLinearColor(0.1f, 0.85f, 0.95f));
	USDSCharacterArchetypeDataAsset* BobPreset = USDSCharacterArchetypeDataAsset::CreateRuntimePreset(
		&InWorld, FText::FromString(TEXT("Default Bob")), 100.f, 600.f, 25.f, 15.f, FLinearColor(0.15f, 0.9f, 0.25f));
	USDSCharacterArchetypeDataAsset* HeavyPreset = USDSCharacterArchetypeDataAsset::CreateRuntimePreset(
		&InWorld, FText::FromString(TEXT("Heavy")), 250.f, 320.f, 40.f, 20.f, FLinearColor(0.95f, 0.45f, 0.1f));

	auto SpawnArchetypePad = [&](const FVector& Loc, USDSCharacterArchetypeDataAsset* Preset, const TCHAR* Label)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ASDSArchetypePadActor* Pad = InWorld.SpawnActor<ASDSArchetypePadActor>(Loc, FRotator::ZeroRotator, Params))
		{
			Pad->ConfigurePad(Preset, FText::FromString(Label));
		}
	};

	SpawnArchetypePad(S03Origin - RightDir * 220.f, ScoutPreset, TEXT("PAD A: SCOUT\nSpeed 950 | HP 60"));
	SpawnArchetypePad(S03Origin, BobPreset, TEXT("PAD B: DEFAULT BOB\nSpeed 600 | HP 100"));
	SpawnArchetypePad(S03Origin + RightDir * 220.f, HeavyPreset, TEXT("PAD C: HEAVY\nSpeed 320 | HP 250"));

	FActorSpawnParameters WallParams;
	WallParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	InWorld.SpawnActor<ASDSStatReadoutWallActor>(S03Origin + ForwardDir * 260.f, (-ForwardDir).Rotation(), WallParams);

	// Station 04: Universal Damage Receiver, Hit Feedback & Death Tool
	const FVector S04Origin = S03Origin + ForwardDir * 600.f;
	FActorSpawnParameters S04Params;
	S04Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ASDSTargetDummyActor* Dummy = InWorld.SpawnActor<ASDSTargetDummyActor>(
		S04Origin + RightDir * 150.f,
		(-ForwardDir).Rotation(),
		S04Params
	);

	if (ASDSDamageTriggerPadActor* DamagePad = InWorld.SpawnActor<ASDSDamageTriggerPadActor>(
		S04Origin - RightDir * 150.f,
		FRotator::ZeroRotator,
		S04Params))
	{
		DamagePad->SetTargetActor(Dummy);
	}

	// =========================================================================
	// Station 05: Modular Weapon & Hitscan Firing Line
	// =========================================================================
	const FVector S05Origin = GroundOrigin + RightDir * 550.f + ForwardDir * 150.f;
	FActorSpawnParameters S05Params;
	S05Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ASDSVerificationMarker* FiringLineMarker = InWorld.SpawnActor<ASDSVerificationMarker>(
		S05Origin,
		FRotator::ZeroRotator,
		S05Params))
	{
		FiringLineMarker->ConfigureMarker(
			FLinearColor(1.0f, 0.85f, 0.0f, 1.0f),
			FText::FromString(TEXT("STATION 05: FIRING LINE")),
			FText::FromString(TEXT("LMB: Shoot 50HP Targets | R: Reload")));
	}

	const float TargetOffsets[3] = { -180.f, 0.f, 180.f };
	for (int32 i = 0; i < 3; ++i)
	{
		const FVector TargetLoc = S05Origin + ForwardDir * 500.f + RightDir * TargetOffsets[i];
		if (ASDSTargetDummyActor* Target = InWorld.SpawnActor<ASDSTargetDummyActor>(
			TargetLoc,
			(-ForwardDir).Rotation(),
			S05Params))
		{
			Target->ConfigureTarget(50.f, FLinearColor(0.85f, 0.12f, 0.12f, 1.0f), FString::Printf(TEXT("TARGET %d"), i + 1));
		}
	}

	InWorld.SpawnActor<ASDSAmmoReadoutActor>(
		S05Origin + RightDir * 220.f + ForwardDir * 120.f + FVector(0.f, 0.f, 140.f),
		(-ForwardDir).Rotation(),
		S05Params);

	// -------------------------------------------------------------------------
	// Station 06: Manual Interaction (Supply Drawer + Security Lever)
	// -------------------------------------------------------------------------
	const FVector S06Origin = S05Origin + ForwardDir * 650.f;
	FActorSpawnParameters S06Params;
	S06Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ASDSVerificationMarker* S06Marker = InWorld.SpawnActor<ASDSVerificationMarker>(
		S06Origin,
		(-ForwardDir).Rotation(),
		S06Params))
	{
		S06Marker->ConfigureMarker(
			FLinearColor(0.2f, 0.75f, 0.95f, 1.0f),
			FText::FromString(TEXT("STATION 06: MANUAL INTERACTION")),
			FText::FromString(TEXT("Aim at Drawer/Lever & Press [E]")));
	}

	if (ASDSInteractablePropActor* Drawer = InWorld.SpawnActor<ASDSInteractablePropActor>(
		S06Origin + ForwardDir * 150.f - RightDir * 110.f,
		(-ForwardDir).Rotation(),
		S06Params))
	{
		Drawer->ConfigureAsSupplyDrawer();
	}

	if (ASDSInteractablePropActor* Lever = InWorld.SpawnActor<ASDSInteractablePropActor>(
		S06Origin + ForwardDir * 150.f + RightDir * 110.f,
		(-ForwardDir).Rotation(),
		S06Params))
	{
		Lever->ConfigureAsSecurityLever();
	}

	// -------------------------------------------------------------------------
	// Station 07: Proximity Auto-Pickup & Weighted Loot Drop Table
	// -------------------------------------------------------------------------
	const FVector S07Origin = S06Origin + ForwardDir * 650.f;
	FActorSpawnParameters S07Params;
	S07Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ASDSVerificationMarker* S07Marker = InWorld.SpawnActor<ASDSVerificationMarker>(
		S07Origin,
		(-ForwardDir).Rotation(),
		S07Params))
	{
		S07Marker->ConfigureMarker(
			FLinearColor(0.15f, 0.9f, 0.35f, 1.0f),
			FText::FromString(TEXT("STATION 07: PICKUPS & LOOT")),
			FText::FromString(TEXT("Step on -40HP Pad -> Collect Pickups -> Destroy Loot Dummy")));
	}

	if (ASDSDamageTriggerPadActor* SelfDamagePad = InWorld.SpawnActor<ASDSDamageTriggerPadActor>(
		S07Origin - RightDir * 180.f,
		FRotator::ZeroRotator,
		S07Params))
	{
		SelfDamagePad->ConfigurePad(40.0f, TEXT("-40 HP TEST PAD"), true);
	}

	USDSPickupDataAsset* HealthPackPreset = USDSPickupDataAsset::CreateDefaultHealthPackPreset(&InWorld);
	USDSPickupDataAsset* MainAmmoPreset = USDSPickupDataAsset::CreateDefaultMainArmAmmoPreset(&InWorld);

	if (ASDSPickupActor* HealthPickup = InWorld.SpawnActor<ASDSPickupActor>(
		S07Origin + ForwardDir * 160.f - RightDir * 80.f,
		(-ForwardDir).Rotation(),
		S07Params))
	{
		HealthPickup->InitializeFromData(HealthPackPreset);
	}

	if (ASDSPickupActor* AmmoPickup = InWorld.SpawnActor<ASDSPickupActor>(
		S07Origin + ForwardDir * 160.f + RightDir * 80.f,
		(-ForwardDir).Rotation(),
		S07Params))
	{
		AmmoPickup->InitializeFromData(MainAmmoPreset);
	}

	if (ASDSTargetDummyActor* LootDummy = InWorld.SpawnActor<ASDSTargetDummyActor>(
		S07Origin + ForwardDir * 350.f + RightDir * 180.f,
		(-ForwardDir).Rotation(),
		S07Params))
	{
		LootDummy->ConfigureTarget(50.0f, FLinearColor(0.2f, 0.85f, 0.45f, 1.0f), TEXT("LOOT DUMMY (100% DROP)"));

		USDSLootDropComponent* LootDropper = NewObject<USDSLootDropComponent>(LootDummy, TEXT("LootDropComponent"));
		LootDropper->SetLootTable(USDSLootTableDataAsset::CreateGuaranteedLootTablePreset(&InWorld, HealthPackPreset));
		LootDropper->RegisterComponent();
	}

	InWorld.SpawnActor<ASDSStatReadoutWallActor>(
		S07Origin - RightDir * 350.f + ForwardDir * 150.f,
		(-ForwardDir).Rotation(),
		S07Params);

	InWorld.SpawnActor<ASDSAmmoReadoutActor>(
		S07Origin + RightDir * 350.f + ForwardDir * 120.f + FVector(0.f, 0.f, 140.f),
		(-ForwardDir).Rotation(),
		S07Params);

	// -------------------------------------------------------------------------
	// Station 08: Enemy Archetype & AI Perception / Navigation Chase Tool
	// -------------------------------------------------------------------------
	bool bHasNavBounds = false;
	for (TActorIterator<ANavMeshBoundsVolume> It(&InWorld); It; ++It)
	{
		bHasNavBounds = true;
		break;
	}

	if (!bHasNavBounds)
	{
		FActorSpawnParameters NavParams;
		NavParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ANavMeshBoundsVolume* NavVolume = InWorld.SpawnActor<ANavMeshBoundsVolume>(
			GroundOrigin + ForwardDir * 1000.f,
			FRotator::ZeroRotator,
			NavParams))
		{
			UModel* BrushModel = NewObject<UModel>(NavVolume);
			BrushModel->Initialize(nullptr, true);
			BrushModel->Bounds = FBoxSphereBounds(FBox(FVector(-6000.f, -6000.f, -500.f), FVector(6000.f, 6000.f, 1500.f)));
			NavVolume->Brush = BrushModel;

			if (UBrushComponent* BrushComp = NavVolume->GetBrushComponent())
			{
				BrushComp->Brush = BrushModel;
				BrushComp->UpdateBounds();
			}

			if (UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(&InWorld))
			{
				NavSys->OnNavigationBoundsUpdated(NavVolume);
				NavSys->Build();
			}
		}
	}

	const FVector S08Origin = S07Origin + ForwardDir * 700.f;
	FActorSpawnParameters S08Params;
	S08Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ASDSVerificationMarker* S08Marker = InWorld.SpawnActor<ASDSVerificationMarker>(
		S08Origin,
		(-ForwardDir).Rotation(),
		S08Params))
	{
		S08Marker->ConfigureMarker(
			FLinearColor(1.0f, 0.85f, 0.1f, 1.0f),
			FText::FromString(TEXT("STATION 08: AI AGGRO ZONE")),
			FText::FromString(TEXT("Cross yellow Aggro Line -> Verify 550 vs 280 Chase Speed -> Shoot to Kill")));
	}

	ASDSEnemyAggroLineActor* AggroLine = InWorld.SpawnActor<ASDSEnemyAggroLineActor>(
		S08Origin + ForwardDir * 120.f + FVector(0.f, 0.f, 95.f),
		ForwardDir.Rotation(),
		S08Params);

	USDSEnemyArchetypeDataAsset* FastGhoulPreset = USDSEnemyArchetypeDataAsset::CreateRuntimeEnemyPreset(
		&InWorld,
		FText::FromString(TEXT("Fast Ghoul")),
		50.f,
		550.f,
		15.f,
		0.f,
		FLinearColor(1.0f, 0.3f, 0.1f, 1.0f),
		1500.f,
		160.f);
	if (FastGhoulPreset)
	{
		FastGhoulPreset->VisualScale = FVector(0.85f, 0.85f, 0.9f);
	}

	USDSEnemyArchetypeDataAsset* SlowBrutePreset = USDSEnemyArchetypeDataAsset::CreateRuntimeEnemyPreset(
		&InWorld,
		FText::FromString(TEXT("Slow Brute")),
		100.f,
		280.f,
		25.f,
		0.f,
		FLinearColor(0.6f, 0.15f, 0.95f, 1.0f),
		1500.f,
		160.f);
	if (SlowBrutePreset)
	{
		SlowBrutePreset->VisualScale = FVector(1.35f, 1.35f, 1.25f);
	}

	if (ASDSEnemyCharacter* FastGhoul = InWorld.SpawnActor<ASDSEnemyCharacter>(
		S08Origin + ForwardDir * 520.f - RightDir * 160.f + FVector(0.f, 0.f, 90.f),
		(-ForwardDir).Rotation(),
		S08Params))
	{
		FastGhoul->ApplyArchetype(FastGhoulPreset);
		if (FastGhoul->GetEnemyAIComponent())
		{
			FastGhoul->GetEnemyAIComponent()->SetAutoAggroByRadius(false);
		}
		if (AggroLine)
		{
			AggroLine->LinkedEnemies.Add(FastGhoul);
		}
	}

	if (ASDSEnemyCharacter* SlowBrute = InWorld.SpawnActor<ASDSEnemyCharacter>(
		S08Origin + ForwardDir * 520.f + RightDir * 160.f + FVector(0.f, 0.f, 90.f),
		(-ForwardDir).Rotation(),
		S08Params))
	{
		SlowBrute->ApplyArchetype(SlowBrutePreset);
		if (SlowBrute->GetEnemyAIComponent())
		{
			SlowBrute->GetEnemyAIComponent()->SetAutoAggroByRadius(false);
		}
		if (AggroLine)
		{
			AggroLine->LinkedEnemies.Add(SlowBrute);
		}
	}

	// ------------------------------------------------------------------------
	// Station 09: Enemy Combat Execution Tool (Melee Attack + Loot Drop)
	// ------------------------------------------------------------------------
	const FVector S09Origin = S08Origin + ForwardDir * 700.f;
	FActorSpawnParameters S09Params;
	S09Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ASDSVerificationMarker* S09Marker = InWorld.SpawnActor<ASDSVerificationMarker>(
		S09Origin + FVector(0.f, 0.f, 10.f),
		(-ForwardDir).Rotation(),
		S09Params))
	{
		S09Marker->ConfigureMarker(
			FLinearColor(0.15f, 0.85f, 0.3f, 1.0f),
			FText::FromString(TEXT("STATION 09: MELEE COMBAT & LOOT")),
			FText::FromString(TEXT("Step on Spawner Pad -> Melee Stalker attacks (100 -> 85 HP), kill to drop loot")));
	}

	USDSEnemyArchetypeDataAsset* MeleeStalkerPreset = NewObject<USDSEnemyArchetypeDataAsset>(&InWorld, TEXT("S09_MeleeStalkerArchetype"));
	MeleeStalkerPreset->ArchetypeName = FText::FromString(TEXT("Melee Stalker"));
	MeleeStalkerPreset->MaxHealth = 50.f;
	MeleeStalkerPreset->MoveSpeed = 420.f;
	MeleeStalkerPreset->BaseMeleeDamage = 15.f;
	MeleeStalkerPreset->AttackRange = 160.f;
	MeleeStalkerPreset->AttackCooldown = 1.2f;
	MeleeStalkerPreset->DebugColor = FLinearColor(0.95f, 0.25f, 0.1f);

	USDSEnemyMeleeAttackBehavior* MeleeBehavior = NewObject<USDSEnemyMeleeAttackBehavior>(MeleeStalkerPreset);
	MeleeBehavior->AttackRange = 160.f;
	MeleeBehavior->AttackCooldown = 1.2f;
	MeleeBehavior->FallbackDamage = 15.f;
	MeleeStalkerPreset->AttackBehavior = MeleeBehavior;

	USDSLootTableDataAsset* S09LootTable = NewObject<USDSLootTableDataAsset>(&InWorld, TEXT("S09_MeleeStalkerLootTable"));
	S09LootTable->OverallDropChance = 1.0f;
	{
		FSDSLootTableEntry HealthEntry;
		HealthEntry.PickupData = USDSPickupDataAsset::CreateDefaultHealthPackPreset(&InWorld);
		HealthEntry.Weight = 1.0f;
		S09LootTable->Entries.Add(HealthEntry);

		FSDSLootTableEntry AmmoEntry;
		AmmoEntry.PickupData = USDSPickupDataAsset::CreateDefaultMainArmAmmoPreset(&InWorld);
		AmmoEntry.Weight = 1.0f;
		S09LootTable->Entries.Add(AmmoEntry);
	}
	MeleeStalkerPreset->LootTable = S09LootTable;

	if (ASDSEnemySpawnerPad* SpawnerPad = InWorld.SpawnActor<ASDSEnemySpawnerPad>(
		S09Origin + ForwardDir * 120.f + FVector(0.f, 0.f, 52.f),
		ForwardDir.Rotation(),
		S09Params))
	{
		SpawnerPad->EnemyArchetype = MeleeStalkerPreset;
		SpawnerPad->SpawnCount = 1;
		SpawnerPad->MaxActiveEnemies = 1;
		SpawnerPad->SpawnOffset = FVector(350.f, 0.f, 90.f);
		SpawnerPad->bAutoAggroPlayerOnSpawn = true;
		SpawnerPad->SetPadLabel(TEXT("SPAWN MELEE STALKER"));
	}

	InWorld.SpawnActor<ASDSStatReadoutWallActor>(
		S09Origin + RightDir * 240.f + FVector(0.f, 0.f, 120.f),
		(-RightDir).Rotation(),
		S09Params);

	// Station 10: Destiny Door & Key_asset_0001
	const FVector S10Origin = S09Origin + ForwardDir * 700.f;
	FActorSpawnParameters S10Params;
	S10Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ASDSVerificationMarker* S10Marker = InWorld.SpawnActor<ASDSVerificationMarker>(
		S10Origin + FVector(0.f, 0.f, 10.f),
		(-ForwardDir).Rotation(),
		S10Params))
	{
		S10Marker->ConfigureMarker(
			FLinearColor(1.0f, 0.8f, 0.15f, 1.0f),
			FText::FromString(TEXT("STATION 10: THE DESTINY DOOR")),
			FText::FromString(TEXT("Try Door (Locked) -> Pick up Key_asset_0001 -> Open Door (Green)")));
	}

	ASDSDestinyDoor* DestinyDoor = InWorld.SpawnActor<ASDSDestinyDoor>(
		S10Origin + ForwardDir * 220.f,
		ForwardDir.Rotation(),
		S10Params);

	InWorld.SpawnActor<ASDSKeyPickupActor>(
		S10Origin - RightDir * 220.f,
		ForwardDir.Rotation(),
		S10Params);

	// -------------------------------------------------------------------------
	// Station 11: Kill Counter & Dynamic Ending Evaluator (Endings A, B, C, Z)
	// -------------------------------------------------------------------------
	const FVector S11Origin = S10Origin + RightDir * 380.f;
	FActorSpawnParameters S11Params;
	S11Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ASDSVerificationMarker* S11Marker = InWorld.SpawnActor<ASDSVerificationMarker>(
		S11Origin + FVector(0.f, 0.f, 10.f),
		(-ForwardDir).Rotation(),
		S11Params))
	{
		S11Marker->ConfigureMarker(
			FLinearColor(0.25f, 0.85f, 1.0f, 1.0f),
			FText::FromString(TEXT("STATION 11: KILL COUNTER & ENDING EVALUATOR")),
			FText::FromString(TEXT("Pick up Key -> Press [E] Set Kills -> Open Destiny Door | Or step on Hazard Pad [Final Z]")));
	}

	if (ASDSKillScoreButtonActor* BtnFinalA = InWorld.SpawnActor<ASDSKillScoreButtonActor>(
		S11Origin + ForwardDir * 140.f - RightDir * 180.f,
		(-ForwardDir).Rotation(),
		S11Params))
	{
		BtnFinalA->ConfigureButton(
			ESDSKillScoreButtonMode::SetKills,
			5,
			FText::FromString(TEXT("Set Kills = 5 [Final A]")),
			FLinearColor(0.15f, 0.85f, 1.0f, 1.0f),
			DestinyDoor);
	}

	if (ASDSKillScoreButtonActor* BtnFinalB = InWorld.SpawnActor<ASDSKillScoreButtonActor>(
		S11Origin + ForwardDir * 140.f - RightDir * 60.f,
		(-ForwardDir).Rotation(),
		S11Params))
	{
		BtnFinalB->ConfigureButton(
			ESDSKillScoreButtonMode::SetKills,
			35,
			FText::FromString(TEXT("Set Kills = 35 [Final B]")),
			FLinearColor(1.0f, 0.75f, 0.15f, 1.0f),
			DestinyDoor);
	}

	if (ASDSKillScoreButtonActor* BtnFinalC = InWorld.SpawnActor<ASDSKillScoreButtonActor>(
		S11Origin + ForwardDir * 140.f + RightDir * 60.f,
		(-ForwardDir).Rotation(),
		S11Params))
	{
		BtnFinalC->ConfigureButton(
			ESDSKillScoreButtonMode::SetKills,
			105,
			FText::FromString(TEXT("Set Kills = 105 [Final C]")),
			FLinearColor(0.25f, 1.0f, 0.45f, 1.0f),
			DestinyDoor);
	}

	if (ASDSKillScoreButtonActor* BtnFinalZ = InWorld.SpawnActor<ASDSKillScoreButtonActor>(
		S11Origin + ForwardDir * 140.f + RightDir * 180.f,
		(-ForwardDir).Rotation(),
		S11Params))
	{
		BtnFinalZ->ConfigureButton(
			ESDSKillScoreButtonMode::TriggerPlayerDeath,
			0,
			FText::FromString(TEXT("Trigger Player Death [Final Z]")),
			FLinearColor(1.0f, 0.15f, 0.15f, 1.0f),
			nullptr);
	}

	InWorld.SpawnActor<ASDSEndingReadoutActor>(
		S11Origin + ForwardDir * 290.f + FVector(0.f, 0.f, 120.f),
		(-ForwardDir).Rotation(),
		S11Params);

	if (ASDSDamageTriggerPadActor* HazardPad = InWorld.SpawnActor<ASDSDamageTriggerPadActor>(
		S11Origin + RightDir * 280.f,
		FRotator::ZeroRotator,
		S11Params))
	{
		HazardPad->ConfigurePad(9999.0f, TEXT("LETHAL HAZARD PAD [FINAL Z]"), true);
	}

	// =========================================================================
	// Station 15: Physics Projectile, Weapon Rack & Ricochet Bounce Test
	// Dedicated left-lane station forward of Station 04 (no overlap with S03/S04)
	// =========================================================================
	const FVector S15Origin = GroundOrigin - RightDir * 550.f + ForwardDir * 1450.f;
	FActorSpawnParameters S15Params;
	S15Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ASDSVerificationMarker* S15Marker = InWorld.SpawnActor<ASDSVerificationMarker>(
		S15Origin,
		FRotator::ZeroRotator,
		S15Params))
	{
		S15Marker->ConfigureMarker(
			FLinearColor(1.0f, 0.4f, 0.1f, 1.0f),
			FText::FromString(TEXT("PROJECTILE BOUNCE TEST")),
			FText::FromString(TEXT("Equip Launcher [E] -> Fire at Angled Wall to hit Corner Dummies")));
	}

	// Weapon Rack (3 pedestals: Grenade Launcher, Shotgun, Assault Rifle)
	const FVector RackBase = S15Origin + RightDir * 260.f;
	const FRotator RackRot = (-RightDir).Rotation();

	if (ASDSWeaponPickupActor* LauncherPickup = InWorld.SpawnActor<ASDSWeaponPickupActor>(
		RackBase - ForwardDir * 140.f,
		RackRot,
		S15Params))
	{
		LauncherPickup->ConfigureWeaponPickup(
			USDSWeaponDataAsset::CreateDefaultGrenadeLauncherPreset(&InWorld),
			FLinearColor(1.0f, 0.35f, 0.05f, 1.0f));
	}

	if (ASDSWeaponPickupActor* ShotgunPickup = InWorld.SpawnActor<ASDSWeaponPickupActor>(
		RackBase,
		RackRot,
		S15Params))
	{
		ShotgunPickup->ConfigureWeaponPickup(
			USDSWeaponDataAsset::CreateDefaultShotgunPreset(&InWorld),
			FLinearColor(1.0f, 0.8f, 0.15f, 1.0f));
	}

	if (ASDSWeaponPickupActor* RiflePickup = InWorld.SpawnActor<ASDSWeaponPickupActor>(
		RackBase + ForwardDir * 140.f,
		RackRot,
		S15Params))
	{
		RiflePickup->ConfigureWeaponPickup(
			USDSWeaponDataAsset::CreateDefaultMainRiflePreset(&InWorld),
			FLinearColor(0.2f, 0.8f, 1.0f, 1.0f));
	}

	// Angled 45-degree Ricochet Deflector Wall in front of the Bounce Test marker
	const FVector DeflectorLoc = S15Origin + ForwardDir * 550.f + FVector(0.f, 0.f, 150.f);
	const FRotator DeflectorRot(0.f, SpawnRotation.Yaw + 45.f, 0.f);
	if (CubeMesh)
	{
		if (AStaticMeshActor* DeflectorWall = InWorld.SpawnActor<AStaticMeshActor>(DeflectorLoc, DeflectorRot, S15Params))
		{
			if (UStaticMeshComponent* WallMesh = DeflectorWall->GetStaticMeshComponent())
			{
				WallMesh->SetMobility(EComponentMobility::Movable);
				WallMesh->SetStaticMesh(CubeMesh);
				WallMesh->SetWorldScale3D(FVector(0.4f, 4.0f, 3.0f));
				if (UMaterialInstanceDynamic* DynMat = WallMesh->CreateAndSetMaterialInstanceDynamic(0))
				{
					DynMat->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor(0.15f, 0.65f, 0.95f, 1.0f));
					DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.15f, 0.65f, 0.95f, 1.0f));
				}
			}
		}

		// Corner Cover Baffle Wall blocking direct fire to the 3 clustered dummies
		const FVector BaffleLoc = S15Origin + ForwardDir * 330.f - RightDir * 360.f + FVector(0.f, 0.f, 150.f);
		if (AStaticMeshActor* BaffleWall = InWorld.SpawnActor<AStaticMeshActor>(BaffleLoc, ForwardDir.Rotation(), S15Params))
		{
			if (UStaticMeshComponent* BaffleMesh = BaffleWall->GetStaticMeshComponent())
			{
				BaffleMesh->SetMobility(EComponentMobility::Movable);
				BaffleMesh->SetStaticMesh(CubeMesh);
				BaffleMesh->SetWorldScale3D(FVector(0.4f, 3.2f, 3.0f));
				if (UMaterialInstanceDynamic* DynMat = BaffleMesh->CreateAndSetMaterialInstanceDynamic(0))
				{
					DynMat->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor(0.25f, 0.25f, 0.28f, 1.0f));
					DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.25f, 0.25f, 0.28f, 1.0f));
				}
			}
		}
	}

	// 3 Clustered Target Dummies tucked behind the corner baffle wall
	const FVector ClusterCenter = S15Origin + ForwardDir * 550.f - RightDir * 420.f;
	const FVector DummyOffsets[3] = {
		FVector::ZeroVector,
		ForwardDir * 95.f - RightDir * 60.f,
		-ForwardDir * 95.f - RightDir * 60.f
	};
	for (int32 i = 0; i < 3; ++i)
	{
		if (ASDSTargetDummyActor* CornerDummy = InWorld.SpawnActor<ASDSTargetDummyActor>(
			ClusterCenter + DummyOffsets[i],
			RightDir.Rotation(),
			S15Params))
		{
			CornerDummy->ConfigureTarget(100.f, FLinearColor(0.9f, 0.2f, 0.1f, 1.0f), FString::Printf(TEXT("CORNER DUMMY %d"), i + 1));
		}
	}

	// Station 17: 2-Weapon Swap & Quest Item Inventory
	const FVector S17Origin(500.f, -1250.f, 5.f);
	if (ASDSVerificationMarker* S17Marker = InWorld.SpawnActor<ASDSVerificationMarker>(S17Origin + FVector(0.f, 0.f, 120.f), FRotator::ZeroRotator, S15Params))
	{
		S17Marker->ConfigureMarker(FLinearColor(0.25f, 0.9f, 0.65f, 1.0f), FText::FromString(TEXT("STATION 17: 2-WEAPON SWAP & INVENTORY")), FText::FromString(TEXT("[E] Pick Up Items | [Q] Cycle Object | [E] Swap Shotgun")));
	}
	auto SpawnS17Item = [&](const FVector& Offset, USDSInventoryItemDataAsset* ItemAsset)
	{
		if (ASDSInventoryItemPickupActor* Pickup = InWorld.SpawnActor<ASDSInventoryItemPickupActor>(S17Origin + Offset, FRotator::ZeroRotator, S15Params))
		{
			Pickup->ConfigureItemPickup(ItemAsset);
		}
	};
	SpawnS17Item(FVector(140.f, -180.f, 0.f), USDSInventoryItemDataAsset::CreateDefaultRustyCogPreset(&InWorld));
	SpawnS17Item(FVector(140.f, -60.f, 0.f), USDSInventoryItemDataAsset::CreateDefaultAncientFusePreset(&InWorld));
	SpawnS17Item(FVector(140.f, 60.f, 0.f), USDSInventoryItemDataAsset::CreateDefaultKey0001Preset(&InWorld));

	if (ASDSWeaponPickupActor* S17SwapPedestal = InWorld.SpawnActor<ASDSWeaponPickupActor>(S17Origin + FVector(140.f, 180.f, 0.f), FRotator(0.f, 180.f, 0.f), S15Params))
	{
		S17SwapPedestal->bSwapWithEquippedWeapon = true;
		S17SwapPedestal->ConfigureWeaponPickup(USDSWeaponDataAsset::CreateDefaultShotgunPreset(&InWorld), FLinearColor(0.95f, 0.35f, 0.2f, 1.0f));
	}

	// Station 18: Puzzle Combinator & Wrong-Combination Feedback
	const FVector S18Origin(500.f, 1350.f, 5.f);
	if (ASDSVerificationMarker* S18Marker = InWorld.SpawnActor<ASDSVerificationMarker>(S18Origin + FVector(0.f, 0.f, 120.f), FRotator::ZeroRotator, S15Params))
	{
		S18Marker->ConfigureMarker(FLinearColor(0.95f, 0.65f, 0.2f, 1.0f), FText::FromString(TEXT("STATION 18: PUZZLE COMBINATOR & FEEDBACK")), FText::FromString(TEXT("[E] Pick Up Items | [Q] Cycle Object | [E] Power Box")));
	}
	auto SpawnS18Item = [&](const FVector& Offset, USDSInventoryItemDataAsset* ItemAsset)
	{
		if (ASDSInventoryItemPickupActor* Pickup = InWorld.SpawnActor<ASDSInventoryItemPickupActor>(S18Origin + Offset, FRotator::ZeroRotator, S15Params))
		{
			Pickup->ConfigureItemPickup(ItemAsset);
		}
	};
	SpawnS18Item(FVector(140.f, -180.f, 0.f), USDSInventoryItemDataAsset::CreateDefaultRustyCogPreset(&InWorld));
	SpawnS18Item(FVector(140.f, -80.f, 0.f), USDSInventoryItemDataAsset::CreateDefaultAncientFusePreset(&InWorld));

	ASDSInteractablePropActor* S18GlassCage = InWorld.SpawnActor<ASDSInteractablePropActor>(S18Origin + FVector(160.f, 160.f, 0.f), FRotator(0.f, 180.f, 0.f), S15Params);
	if (S18GlassCage)
	{
		S18GlassCage->ConfigureAsGlassCage();
	}
	SpawnS18Item(FVector(160.f, 160.f, 55.f), USDSInventoryItemDataAsset::CreateDefaultKey0001Preset(&InWorld));

	if (ASDSInteractablePropActor* S18PowerBox = InWorld.SpawnActor<ASDSInteractablePropActor>(S18Origin + FVector(140.f, 40.f, 0.f), FRotator(0.f, 180.f, 0.f), S15Params))
	{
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
}

FTransform USDSVerificationArenaSubsystem::ResolveSpawnTransform(UWorld& InWorld) const
{
	for (TActorIterator<APlayerStart> It(&InWorld); It; ++It)
	{
		if (const APlayerStart* PlayerStart = *It)
		{
			return PlayerStart->GetActorTransform();
		}
	}

	return FTransform(FRotator::ZeroRotator, FVector(0.f, 0.f, 100.f));
}
