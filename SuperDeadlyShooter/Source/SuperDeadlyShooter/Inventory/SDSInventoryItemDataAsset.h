// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "SDSInventoryItemDataAsset.generated.h"

class UStaticMesh;
class UTexture2D;

/**
 * DataAsset defining a quest/puzzle inventory item (Rusty Cog, Ancient Fuse, Key_0001, etc.).
 */
UCLASS(BlueprintType)
class SUPERDEADLYSHOOTER_API USDSInventoryItemDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FGameplayTag ItemTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FText ItemName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item|Visuals")
	TSoftObjectPtr<UTexture2D> ItemIcon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item|Visuals")
	TSoftObjectPtr<UStaticMesh> WorldMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item|Visuals")
	FLinearColor VisualTint = FLinearColor::White;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	bool bConsumeOnUse = true;

	/** Creates a runtime/commandlet preset for Rusty Cog (Item.Puzzle.Cog). */
	static USDSInventoryItemDataAsset* CreateDefaultRustyCogPreset(UObject* Outer = nullptr);

	/** Creates a runtime/commandlet preset for Ancient Fuse (Item.Puzzle.Fuse). */
	static USDSInventoryItemDataAsset* CreateDefaultAncientFusePreset(UObject* Outer = nullptr);

	/** Creates a runtime/commandlet preset for Key_0001 (Item.Key.0001). */
	static USDSInventoryItemDataAsset* CreateDefaultKey0001Preset(UObject* Outer = nullptr);
};
