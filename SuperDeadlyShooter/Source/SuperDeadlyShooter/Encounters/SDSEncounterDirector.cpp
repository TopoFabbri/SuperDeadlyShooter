#include "Encounters/SDSEncounterDirector.h"

#include "AI/SDSEnemyAIComponent.h"
#include "AI/SDSEnemyArchetypeDataAsset.h"
#include "AI/SDSEnemyCharacter.h"
#include "AI/SDSEnemyMeleeAttackBehavior.h"
#include "Combat/SDSDamageHandlerComponent.h"
#include "Combat/SDSDamageableInterface.h"
#include "Core/SDSDeveloperSettings.h"
#include "Encounters/SDSEnemyPoolSubsystem.h"
#include "Encounters/SDSEnemySpawnPortal.h"
#include "Encounters/SDSWaveConfigDataAsset.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Pickups/SDSLootDropComponent.h"
#include "Pickups/SDSLootTableDataAsset.h"
#include "Pickups/SDSPickupDataAsset.h"
#include "SuperDeadlyShooter.h"
#include "SuperDeadlyShooterGameModeBase.h"
#include "TimerManager.h"

ASDSEncounterDirector::ASDSEncounterDirector()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ASDSEncounterDirector::BeginPlay()
{
	Super::BeginPlay();

	ResolveWaveConfig();

	if (SpawnPortals.IsEmpty())
	{
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<ASDSEnemySpawnPortal> It(World); It; ++It)
			{
				if (ASDSEnemySpawnPortal* Portal = *It)
				{
					SpawnPortals.Add(Portal);
				}
			}
		}
	}

	if (UWorld* World = GetWorld())
	{
		if (ASuperDeadlyShooterGameModeBase* GameMode = Cast<ASuperDeadlyShooterGameModeBase>(World->GetAuthGameMode()))
		{
			GameMode->OnEndingEvaluated.AddUniqueDynamic(this, &ASDSEncounterDirector::HandleEndingEvaluated);
		}

		if (bUseEnemyPool && InitialPoolSize > 0)
		{
			if (USDSEnemyPoolSubsystem* EnemyPool = World->GetSubsystem<USDSEnemyPoolSubsystem>())
			{
				EnemyPool->PrewarmPool(InitialPoolSize);
			}
		}
	}

	SDS_LOG(Log, TEXT("EncounterDirector ready: Portals=%d, WaveConfig=%s"),
		SpawnPortals.Num(),
		WaveConfig ? *WaveConfig->GetName() : TEXT("NULL"));

	if (bAutoStartOnBeginPlay)
	{
		StartEncounters();
	}
}

void ASDSEncounterDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopEncounters();
	Super::EndPlay(EndPlayReason);
}

void ASDSEncounterDirector::StartEncounters()
{
	if (bEncountersRunning)
	{
		return;
	}

	bEncountersRunning = true;

	if (InitialStartDelay <= 0.0f)
	{
		BeginInitialBurstAndLoop();
	}
	else
	{
		GetWorldTimerManager().SetTimer(
			StartDelayTimerHandle,
			this,
			&ASDSEncounterDirector::BeginInitialBurstAndLoop,
			InitialStartDelay,
			false);
	}
}

void ASDSEncounterDirector::StopEncounters()
{
	bEncountersRunning = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StartDelayTimerHandle);
		World->GetTimerManager().ClearTimer(SpawnLoopTimerHandle);
	}
}

int32 ASDSEncounterDirector::GetActiveEnemyCount() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<ASDSEnemyCharacter>& WeakEnemy : ActiveEnemies)
	{
		const ASDSEnemyCharacter* Enemy = WeakEnemy.Get();
		if (Enemy && !ISDSDamageableInterface::Execute_IsDead(const_cast<ASDSEnemyCharacter*>(Enemy)))
		{
			++Count;
		}
	}
	return Count;
}

void ASDSEncounterDirector::BeginInitialBurstAndLoop()
{
	if (!bEncountersRunning)
	{
		return;
	}

	USDSWaveConfigDataAsset* Config = ResolveWaveConfig();
	if (!Config)
	{
		return;
	}

	const int32 BurstCount = FMath::Max(0, Config->InitialSpawnBurst);
	for (int32 Index = 0; Index < BurstCount; ++Index)
	{
		if (!TrySpawnOneEnemy())
		{
			break;
		}
	}

	const float Interval = FMath::Max(0.5f, Config->SpawnInterval);
	GetWorldTimerManager().SetTimer(
		SpawnLoopTimerHandle,
		this,
		&ASDSEncounterDirector::HandleSpawnTick,
		Interval,
		true);
}

void ASDSEncounterDirector::HandleSpawnTick()
{
	if (!bEncountersRunning)
	{
		return;
	}

	TrySpawnOneEnemy();
}

void ASDSEncounterDirector::PruneInactiveEnemies()
{
	ActiveEnemies.RemoveAll([](const TWeakObjectPtr<ASDSEnemyCharacter>& WeakEnemy)
	{
		ASDSEnemyCharacter* Enemy = WeakEnemy.Get();
		return !Enemy || ISDSDamageableInterface::Execute_IsDead(Enemy);
	});
}

ASDSEnemyCharacter* ASDSEncounterDirector::TrySpawnOneEnemy()
{
	UWorld* World = GetWorld();
	USDSWaveConfigDataAsset* Config = ResolveWaveConfig();
	if (!World || !Config)
	{
		return nullptr;
	}

	int32 CurrentKills = 0;
	if (const ASuperDeadlyShooterGameModeBase* GameMode = Cast<ASuperDeadlyShooterGameModeBase>(World->GetAuthGameMode()))
	{
		if (GameMode->HasEvaluatedEnding())
		{
			StopEncounters();
			return nullptr;
		}
		CurrentKills = GameMode->GetEnemyKillCount();
	}

	PruneInactiveEnemies();

	const int32 MaxAllowed = Config->GetEffectiveMaxConcurrentEnemies(CurrentKills) + FMath::Max(0, SurvivalBonusConcurrentSlots);
	if (ActiveEnemies.Num() >= MaxAllowed)
	{
		return nullptr;
	}

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0);
	ASDSEnemySpawnPortal* SelectedPortal = SelectSafePortal(PlayerPawn);
	if (!SelectedPortal)
	{
		return nullptr;
	}

	USDSEnemyArchetypeDataAsset* SelectedArchetype = Config->RollEnemyArchetype(CurrentKills);
	if (!SelectedArchetype)
	{
		return nullptr;
	}

	const FTransform SpawnTransform = SelectedPortal->GetSpawnTransform();
	ASDSEnemyCharacter* SpawnedEnemy = nullptr;

	if (bUseEnemyPool)
	{
		if (USDSEnemyPoolSubsystem* EnemyPool = World->GetSubsystem<USDSEnemyPoolSubsystem>())
		{
			SpawnedEnemy = EnemyPool->AcquireEnemy(SpawnTransform, SelectedArchetype);
		}
	}

	if (!SpawnedEnemy)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		SpawnedEnemy = World->SpawnActor<ASDSEnemyCharacter>(
			ASDSEnemyCharacter::StaticClass(),
			SpawnTransform.GetLocation(),
			SpawnTransform.GetRotation().Rotator(),
			SpawnParams);

		if (SpawnedEnemy)
		{
			SpawnedEnemy->ApplyArchetype(SelectedArchetype);
		}
	}

	if (!SpawnedEnemy)
	{
		return nullptr;
	}

	EnsureDefaultBehaviorAndLoot(SpawnedEnemy, SelectedArchetype);

	if (Config->bAutoAggroSpawnedEnemies && PlayerPawn)
	{
		if (USDSEnemyAIComponent* AIComp = SpawnedEnemy->GetEnemyAIComponent())
		{
			AIComp->TriggerAggro(PlayerPawn);
		}
	}

	SelectedPortal->PlaySpawnPulse();
	ActiveEnemies.Add(SpawnedEnemy);
	OnEncounterEnemySpawned.Broadcast(SpawnedEnemy, SelectedPortal);

	SDS_LOG(Log, TEXT("EncounterDirector spawned %s at portal %s (Active=%d/%d)"),
		*SelectedArchetype->ArchetypeName.ToString(),
		*SelectedPortal->GetName(),
		ActiveEnemies.Num(),
		MaxAllowed);

	return SpawnedEnemy;
}

ASDSEnemySpawnPortal* ASDSEncounterDirector::SelectSafePortal(const APawn* PlayerPawn) const
{
	USDSWaveConfigDataAsset* Config = WaveConfig.Get();
	const float MinSafeDist = Config ? Config->MinSafeSpawnDistanceFromPlayer : 700.0f;
	const float MaxPreferredDist = Config ? Config->MaxPreferredSpawnDistanceFromPlayer : 3200.0f;

	TArray<ASDSEnemySpawnPortal*> PreferredPortals;
	TArray<ASDSEnemySpawnPortal*> SafePortals;
	ASDSEnemySpawnPortal* FarthestPortal = nullptr;
	float FarthestDistSq = -1.0f;

	for (const TObjectPtr<ASDSEnemySpawnPortal>& PortalPtr : SpawnPortals)
	{
		ASDSEnemySpawnPortal* Portal = PortalPtr.Get();
		if (!Portal || !Portal->bPortalEnabled)
		{
			continue;
		}

		if (!PlayerPawn)
		{
			SafePortals.Add(Portal);
			continue;
		}

		const float DistSq = FVector::DistSquared2D(Portal->GetActorLocation(), PlayerPawn->GetActorLocation());
		if (DistSq > FarthestDistSq)
		{
			FarthestDistSq = DistSq;
			FarthestPortal = Portal;
		}

		if (DistSq >= FMath::Square(MinSafeDist))
		{
			SafePortals.Add(Portal);
			if (DistSq <= FMath::Square(MaxPreferredDist))
			{
				PreferredPortals.Add(Portal);
			}
		}
	}

	if (!PreferredPortals.IsEmpty())
	{
		return PreferredPortals[FMath::RandRange(0, PreferredPortals.Num() - 1)];
	}
	if (!SafePortals.IsEmpty())
	{
		return SafePortals[FMath::RandRange(0, SafePortals.Num() - 1)];
	}
	return FarthestPortal;
}

USDSWaveConfigDataAsset* ASDSEncounterDirector::ResolveWaveConfig()
{
	if (WaveConfig)
	{
		return WaveConfig;
	}

	if (const USDSDeveloperSettings* Settings = USDSDeveloperSettings::Get())
	{
		if (!Settings->DefaultWaveConfig.IsNull())
		{
			WaveConfig = Settings->DefaultWaveConfig.LoadSynchronous();
		}
	}

	if (!WaveConfig)
	{
		WaveConfig = USDSWaveConfigDataAsset::CreateDefaultPurgatoryWaveConfig(this);
	}

	return WaveConfig;
}

void ASDSEncounterDirector::EnsureDefaultBehaviorAndLoot(ASDSEnemyCharacter* SpawnedEnemy, USDSEnemyArchetypeDataAsset* Archetype) const
{
	if (!SpawnedEnemy || !Archetype)
	{
		return;
	}

	if (!Archetype->AttackBehavior)
	{
		USDSEnemyMeleeAttackBehavior* DefaultMelee = NewObject<USDSEnemyMeleeAttackBehavior>(Archetype);
		DefaultMelee->AttackRange = Archetype->AttackRange;
		DefaultMelee->AttackCooldown = Archetype->AttackCooldown;
		DefaultMelee->FallbackDamage = FMath::Max(10.0f, Archetype->BaseMeleeDamage);
		Archetype->AttackBehavior = DefaultMelee;
	}

	if (USDSLootDropComponent* LootComp = SpawnedEnemy->GetLootDropComponent())
	{
		if (!LootComp->LootTable)
		{
			if (!Archetype->LootTable)
			{
				if (!const_cast<ASDSEncounterDirector*>(this)->FallbackLootTable)
				{
					USDSLootTableDataAsset* CreatedTable = NewObject<USDSLootTableDataAsset>(const_cast<ASDSEncounterDirector*>(this));
					CreatedTable->OverallDropChance = 0.65f;

					FSDSLootTableEntry HealthEntry;
					HealthEntry.PickupData = USDSPickupDataAsset::CreateDefaultHealthPackPreset(CreatedTable);
					HealthEntry.Weight = 1.0f;
					CreatedTable->Entries.Add(HealthEntry);

					FSDSLootTableEntry AmmoEntry;
					AmmoEntry.PickupData = USDSPickupDataAsset::CreateDefaultMainArmAmmoPreset(CreatedTable);
					AmmoEntry.Weight = 1.0f;
					CreatedTable->Entries.Add(AmmoEntry);

					const_cast<ASDSEncounterDirector*>(this)->FallbackLootTable = CreatedTable;
				}
				Archetype->LootTable = FallbackLootTable;
			}
			LootComp->SetLootTable(Archetype->LootTable);
		}
	}
}

void ASDSEncounterDirector::HandleEndingEvaluated(const FSDSEndingTier& EvaluatedEnding, int32 FinalKillCount)
{
	StopEncounters();
}

void ASDSEncounterDirector::SetSurvivalBonusConcurrentSlots(int32 InBonusSlots)
{
	SurvivalBonusConcurrentSlots = FMath::Max(0, InBonusSlots);
}
