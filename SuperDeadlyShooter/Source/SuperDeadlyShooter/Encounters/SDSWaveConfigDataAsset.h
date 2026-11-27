#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SDSWaveConfigDataAsset.generated.h"

class USDSEnemyArchetypeDataAsset;

/**
 * Weighted enemy archetype entry with kill-count unlock gating for modular encounter waves.
 */
USTRUCT(BlueprintType)
struct FSDSWeightedEnemyEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter")
	TObjectPtr<USDSEnemyArchetypeDataAsset> EnemyArchetype = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter", meta = (ClampMin = "0.01"))
	float Weight = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter", meta = (ClampMin = "0"))
	int32 MinKillsToUnlock = 0;
};

/**
 * Data asset configuring enemy spawn pool weights, population caps, spawn safety bounds,
 * and kill-based escalation for ASDSEncounterDirector.
 */
UCLASS(BlueprintType)
class SUPERDEADLYSHOOTER_API USDSWaveConfigDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter")
	TArray<FSDSWeightedEnemyEntry> EnemyPool;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter", meta = (ClampMin = "1"))
	int32 MaxConcurrentEnemies = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter", meta = (ClampMin = "0"))
	int32 InitialSpawnBurst = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter", meta = (ClampMin = "0.5"))
	float SpawnInterval = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Safety", meta = (ClampMin = "0.0"))
	float MinSafeSpawnDistanceFromPlayer = 700.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Safety", meta = (ClampMin = "100.0"))
	float MaxPreferredSpawnDistanceFromPlayer = 3200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter")
	bool bAutoAggroSpawnedEnemies = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Escalation")
	bool bEscalateWithKills = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Escalation", meta = (ClampMin = "1"))
	int32 KillsPerExtraConcurrentSlot = 20;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Escalation", meta = (ClampMin = "1"))
	int32 MaxEscalatedConcurrentEnemies = 12;

	/** Rolls a weighted-random enemy archetype unlocked for the given kill count. */
	UFUNCTION(BlueprintCallable, Category = "Encounter")
	USDSEnemyArchetypeDataAsset* RollEnemyArchetype(int32 CurrentKillCount) const;

	/** Returns the effective concurrent enemy cap, escalated by kill count when enabled. */
	UFUNCTION(BlueprintCallable, Category = "Encounter")
	int32 GetEffectiveMaxConcurrentEnemies(int32 CurrentKillCount) const;

	/** Creates a default Purgatory wave config with Melee Stalker, Fast Ghoul, Slow Brute, and shared loot table. */
	UFUNCTION(BlueprintCallable, Category = "Encounter")
	static USDSWaveConfigDataAsset* CreateDefaultPurgatoryWaveConfig(UObject* Outer);
};
