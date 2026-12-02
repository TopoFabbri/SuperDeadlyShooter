#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SDSEncounterDirector.generated.h"

class ASDSEnemyCharacter;
class ASDSEnemySpawnPortal;
class USDSWaveConfigDataAsset;
struct FSDSEndingTier;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FSDSOnEncounterEnemySpawnedSignature,
	ASDSEnemyCharacter*, SpawnedEnemy,
	ASDSEnemySpawnPortal*, SourcePortal
);

/**
 * Timer-driven modular encounter spawner that maintains a configurable enemy population
 * across ASDSEnemySpawnPortal actors at safe distances from the player.
 */
UCLASS(Blueprintable)
class SUPERDEADLYSHOOTER_API ASDSEncounterDirector : public AActor
{
	GENERATED_BODY()

public:
	ASDSEncounterDirector();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter")
	TObjectPtr<USDSWaveConfigDataAsset> WaveConfig;

	/** Optional explicit portal list; auto-discovers all ASDSEnemySpawnPortal actors in the world if empty. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter")
	TArray<TObjectPtr<ASDSEnemySpawnPortal>> SpawnPortals;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter")
	bool bAutoStartOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter", meta = (ClampMin = "0.0"))
	float InitialStartDelay = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Pool")
	bool bUseEnemyPool = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Pool", meta = (ClampMin = "0"))
	int32 InitialPoolSize = 8;

	UPROPERTY(BlueprintAssignable, Category = "Encounter|Events")
	FSDSOnEncounterEnemySpawnedSignature OnEncounterEnemySpawned;

	UFUNCTION(BlueprintCallable, Category = "Encounter")
	void StartEncounters();

	UFUNCTION(BlueprintCallable, Category = "Encounter")
	void StopEncounters();

	UFUNCTION(BlueprintPure, Category = "Encounter")
	int32 GetActiveEnemyCount() const;

	UFUNCTION(BlueprintCallable, Category = "Encounter")
	ASDSEnemyCharacter* TrySpawnOneEnemy();

	UFUNCTION(BlueprintCallable, Category = "Encounter")
	void SetSurvivalBonusConcurrentSlots(int32 InBonusSlots);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void BeginInitialBurstAndLoop();
	void HandleSpawnTick();
	void PruneInactiveEnemies();
	ASDSEnemySpawnPortal* SelectSafePortal(const APawn* PlayerPawn) const;
	USDSWaveConfigDataAsset* ResolveWaveConfig();
	void EnsureDefaultBehaviorAndLoot(ASDSEnemyCharacter* SpawnedEnemy, class USDSEnemyArchetypeDataAsset* Archetype) const;

	UFUNCTION()
	void HandleEndingEvaluated(const FSDSEndingTier& EvaluatedEnding, int32 FinalKillCount);

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<ASDSEnemyCharacter>> ActiveEnemies;

	UPROPERTY(Transient)
	TObjectPtr<class USDSLootTableDataAsset> FallbackLootTable;

	FTimerHandle StartDelayTimerHandle;
	FTimerHandle SpawnLoopTimerHandle;
	bool bEncountersRunning = false;
	int32 SurvivalBonusConcurrentSlots = 0;
};
