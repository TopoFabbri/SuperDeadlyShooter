#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SDSEnemyPoolSubsystem.generated.h"

class ASDSEnemyCharacter;
class USDSEnemyArchetypeDataAsset;

/**
 * World subsystem managing a reusable pool of ASDSEnemyCharacter actors.
 * Avoids repeated SpawnActor/Destroy overhead and reclaims corpses after their death lifetime expires.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API USDSEnemyPoolSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Deinitialize() override;

	/** Pre-spawns Count deactivated enemies into the available pool. */
	UFUNCTION(BlueprintCallable, Category = "Encounter|Pool")
	void PrewarmPool(int32 Count, TSubclassOf<ASDSEnemyCharacter> EnemyClass = nullptr);

	/** Acquires an enemy from the pool (or spawns a new one if empty), activates it at SpawnTransform, and optionally applies Archetype. */
	UFUNCTION(BlueprintCallable, Category = "Encounter|Pool")
	ASDSEnemyCharacter* AcquireEnemy(const FTransform& SpawnTransform, USDSEnemyArchetypeDataAsset* Archetype = nullptr, TSubclassOf<ASDSEnemyCharacter> EnemyClass = nullptr);

	/** Deactivates and returns Enemy to the available pool for future reuse. */
	UFUNCTION(BlueprintCallable, Category = "Encounter|Pool")
	void ReleaseEnemy(ASDSEnemyCharacter* Enemy);

	UFUNCTION(BlueprintPure, Category = "Encounter|Pool")
	int32 GetAvailableCount() const { return AvailableEnemies.Num(); }

	UFUNCTION(BlueprintPure, Category = "Encounter|Pool")
	int32 GetActiveCount() const { return ActiveEnemies.Num(); }

private:
	ASDSEnemyCharacter* SpawnPooledEnemy(const FTransform& SpawnTransform, TSubclassOf<ASDSEnemyCharacter> EnemyClass);

	UPROPERTY(Transient)
	TArray<TObjectPtr<ASDSEnemyCharacter>> AvailableEnemies;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ASDSEnemyCharacter>> ActiveEnemies;
};
