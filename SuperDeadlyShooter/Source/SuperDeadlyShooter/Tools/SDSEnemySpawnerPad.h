#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SDSEnemySpawnerPad.generated.h"

class ASDSEnemyCharacter;
class UBoxComponent;
class USDSEnemyArchetypeDataAsset;
class UStaticMeshComponent;
class UTextRenderComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSDSEnemySpawnedSignature, ASDSEnemyCharacter*, SpawnedEnemy);

/**
 * Reusable designer tool actor that spawns one or more enemies when overlapped by the player,
 * with MaxActiveEnemies pruning, EnemyArchetype application, and optional auto-aggro.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSEnemySpawnerPad : public AActor
{
	GENERATED_BODY()

public:
	ASDSEnemySpawnerPad();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner")
	TObjectPtr<USDSEnemyArchetypeDataAsset> EnemyArchetype;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner", meta = (ClampMin = "1"))
	int32 SpawnCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner", meta = (ClampMin = "1"))
	int32 MaxActiveEnemies = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner")
	FVector SpawnOffset = FVector(0.f, 0.f, 100.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner")
	float SpawnSpreadRadius = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner")
	bool bAutoAggroPlayerOnSpawn = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner")
	FString PadLabel = TEXT("SPAWN ENEMY");

	UPROPERTY(BlueprintAssignable, Category = "Spawner")
	FOnSDSEnemySpawnedSignature OnEnemySpawned;

	UFUNCTION(BlueprintCallable, Category = "Spawner")
	void TriggerSpawn(AActor* TriggeringPlayer = nullptr);

	UFUNCTION(BlueprintCallable, Category = "Spawner")
	void SetPadLabel(const FString& NewLabel);

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UFUNCTION()
	void OnPadOverlapBegin(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	void PruneInactiveEnemies();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spawner")
	TObjectPtr<UBoxComponent> TriggerBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spawner")
	TObjectPtr<UStaticMeshComponent> PadMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spawner")
	TObjectPtr<UTextRenderComponent> LabelText;

	UPROPERTY()
	TArray<TWeakObjectPtr<ASDSEnemyCharacter>> ActiveEnemies;
};
