#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SDSKeySpawnManager.generated.h"

class ASDSKeyPickupActor;
class ASDSKeySpawnPoint;

UENUM(BlueprintType)
enum class ESDSKeySpawnMode : uint8
{
	RandomFromSpawnPoints,
	FixedSpawnPoint
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FSDSOnKeySpawnedSignature,
	ASDSKeyPickupActor*, SpawnedKey,
	ASDSKeySpawnPoint*, ChosenPoint
);

/**
 * Spawns Key_asset_0001 at either a fixed ASDSKeySpawnPoint or a weighted-random
 * point from designated exploration alcoves.
 */
UCLASS(Blueprintable)
class SUPERDEADLYSHOOTER_API ASDSKeySpawnManager : public AActor
{
	GENERATED_BODY()

public:
	ASDSKeySpawnManager();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Key")
	ESDSKeySpawnMode SpawnMode = ESDSKeySpawnMode::RandomFromSpawnPoints;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Key", meta = (EditCondition = "SpawnMode == ESDSKeySpawnMode::FixedSpawnPoint"))
	TObjectPtr<ASDSKeySpawnPoint> FixedSpawnPoint;

	/** Optional explicit candidate list; auto-discovers all ASDSKeySpawnPoint actors in the world if empty. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Key")
	TArray<TObjectPtr<ASDSKeySpawnPoint>> CandidateSpawnPoints;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Key")
	TSubclassOf<ASDSKeyPickupActor> KeyActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Key")
	bool bSpawnOnBeginPlay = true;

	UPROPERTY(BlueprintAssignable, Category = "Quest|Events")
	FSDSOnKeySpawnedSignature OnKeySpawned;

	UFUNCTION(BlueprintCallable, Category = "Quest|Key")
	ASDSKeyPickupActor* SpawnKey();

	UFUNCTION(BlueprintPure, Category = "Quest|Key")
	ASDSKeyPickupActor* GetSpawnedKeyActor() const { return SpawnedKeyActor.Get(); }

	UFUNCTION(BlueprintPure, Category = "Quest|Key")
	ASDSKeySpawnPoint* GetSelectedSpawnPoint() const { return SelectedSpawnPoint.Get(); }

protected:
	virtual void BeginPlay() override;

private:
	ASDSKeySpawnPoint* ChooseSpawnPoint() const;

	UPROPERTY(Transient)
	TWeakObjectPtr<ASDSKeyPickupActor> SpawnedKeyActor;

	UPROPERTY(Transient)
	TWeakObjectPtr<ASDSKeySpawnPoint> SelectedSpawnPoint;
};
