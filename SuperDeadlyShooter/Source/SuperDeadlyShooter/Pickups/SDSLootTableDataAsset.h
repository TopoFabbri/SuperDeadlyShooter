#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SDSLootTableDataAsset.generated.h"

class USDSPickupDataAsset;

/**
 * Single weighted entry in a USDSLootTableDataAsset.
 */
USTRUCT(BlueprintType)
struct FSDSLootTableEntry
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loot")
	TObjectPtr<USDSPickupDataAsset> PickupData;

	/** Relative selection weight among eligible entries. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "0.0"))
	float Weight = 1.0f;

	/** Optional drop chance override [0..1]; negative values use PickupData->DropProbability. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float DropChanceOverride = -1.0f;
};

/**
 * Weighted loot drop table rolled on character/target death to select a USDSPickupDataAsset.
 */
UCLASS(BlueprintType)
class SUPERDEADLYSHOOTER_API USDSLootTableDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loot")
	TArray<FSDSLootTableEntry> Entries;

	/** Overall probability [0..1] that anything drops from this table at all. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float OverallDropChance = 1.0f;

	/** Rolls OverallDropChance, filters eligible entries, and returns a weighted random pickup (or nullptr). */
	UFUNCTION(BlueprintCallable, Category = "Loot")
	USDSPickupDataAsset* RollLoot() const;

	/** Creates a transient 100%-drop loot table containing a single guaranteed pickup. */
	UFUNCTION(BlueprintCallable, Category = "Loot|Presets")
	static USDSLootTableDataAsset* CreateGuaranteedLootTablePreset(UObject* Outer, USDSPickupDataAsset* GuaranteedPickup);
};
