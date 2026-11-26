#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "SDSLootDropComponent.generated.h"

class ASDSPickupActor;
class USDSLootTableDataAsset;

/**
 * Attaches to any enemy or target dummy with a USDSDamageHandlerComponent.
 * Rolls LootTable on death and spawns the resulting ASDSPickupActor.
 */
UCLASS(ClassGroup = (Loot), meta = (BlueprintSpawnableComponent))
class SUPERDEADLYSHOOTER_API USDSLootDropComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USDSLootDropComponent();

	UFUNCTION(BlueprintCallable, Category = "Loot")
	void SetLootTable(USDSLootTableDataAsset* InLootTable) { LootTable = InLootTable; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TObjectPtr<USDSLootTableDataAsset> LootTable;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TSubclassOf<ASDSPickupActor> PickupActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	FVector SpawnOffset = FVector(0.0f, 0.0f, 35.0f);

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleOwnerDied(AActor* Victim, AActor* Killer, FGameplayTag DamageTypeTag);
};
