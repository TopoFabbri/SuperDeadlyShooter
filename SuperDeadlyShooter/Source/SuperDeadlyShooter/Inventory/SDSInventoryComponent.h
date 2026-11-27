// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "SDSInventoryComponent.generated.h"

class UAbilitySystemComponent;
class USDSInventoryItemDataAsset;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSDSOnInventoryChangedSignature);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(
	FSDSOnCurrentObjectChangedSignature,
	USDSInventoryItemDataAsset*, NewItem,
	int32, NewIndex,
	int32, TotalCount
);

/**
 * Quest & Puzzle item inventory component with [Q] Current Object cycling
 * and AbilitySystemComponent loose-tag synchronization.
 */
UCLASS(ClassGroup = (Inventory), meta = (BlueprintSpawnableComponent))
class SUPERDEADLYSHOOTER_API USDSInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USDSInventoryComponent();

	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FSDSOnInventoryChangedSignature OnInventoryChanged;

	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FSDSOnCurrentObjectChangedSignature OnCurrentObjectChanged;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool AddItem(USDSInventoryItemDataAsset* ItemData);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void CycleCurrentObject();

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool ConsumeCurrentObject();

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveItemByTag(FGameplayTag ItemTag);

	UFUNCTION(BlueprintPure, Category = "Inventory")
	USDSInventoryItemDataAsset* GetCurrentEquippedObject() const;

	UFUNCTION(BlueprintPure, Category = "Inventory")
	bool HasItem(FGameplayTag ItemTag) const;

	UFUNCTION(BlueprintPure, Category = "Inventory")
	const TArray<USDSInventoryItemDataAsset*>& GetStoredItems() const;

	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetCurrentEquippedIndex() const { return CurrentEquippedIndex; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TArray<TObjectPtr<USDSInventoryItemDataAsset>> StoredItems;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 CurrentEquippedIndex = INDEX_NONE;

private:
	UAbilitySystemComponent* GetOwnerASC() const;
	void SyncLooseTagForItem(FGameplayTag ItemTag, bool bShouldHaveTag);
	void BroadcastCurrentObjectChanged();
};
