// Copyright Epic Games, Inc. All Rights Reserved.

#include "Inventory/SDSInventoryComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Inventory/SDSInventoryItemDataAsset.h"

USDSInventoryComponent::USDSInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool USDSInventoryComponent::AddItem(USDSInventoryItemDataAsset* ItemData)
{
	if (!ItemData)
	{
		return false;
	}

	StoredItems.Add(ItemData);

	if (ItemData->ItemTag.IsValid())
	{
		SyncLooseTagForItem(ItemData->ItemTag, true);
	}

	const bool bWasEmpty = (CurrentEquippedIndex == INDEX_NONE);
	if (bWasEmpty)
	{
		CurrentEquippedIndex = 0;
	}

	OnInventoryChanged.Broadcast();
	BroadcastCurrentObjectChanged();
	return true;
}

void USDSInventoryComponent::CycleCurrentObject()
{
	if (StoredItems.Num() == 0)
	{
		CurrentEquippedIndex = INDEX_NONE;
		BroadcastCurrentObjectChanged();
		return;
	}

	if (CurrentEquippedIndex == INDEX_NONE)
	{
		CurrentEquippedIndex = 0;
	}
	else
	{
		CurrentEquippedIndex = (CurrentEquippedIndex + 1) % StoredItems.Num();
	}

	BroadcastCurrentObjectChanged();
}

bool USDSInventoryComponent::ConsumeCurrentObject()
{
	if (!StoredItems.IsValidIndex(CurrentEquippedIndex))
	{
		return false;
	}

	USDSInventoryItemDataAsset* RemovedItem = StoredItems[CurrentEquippedIndex];
	StoredItems.RemoveAt(CurrentEquippedIndex);

	if (RemovedItem && RemovedItem->ItemTag.IsValid() && !HasItem(RemovedItem->ItemTag))
	{
		SyncLooseTagForItem(RemovedItem->ItemTag, false);
	}

	if (StoredItems.Num() == 0)
	{
		CurrentEquippedIndex = INDEX_NONE;
	}
	else if (CurrentEquippedIndex >= StoredItems.Num())
	{
		CurrentEquippedIndex = 0;
	}

	OnInventoryChanged.Broadcast();
	BroadcastCurrentObjectChanged();
	return true;
}

bool USDSInventoryComponent::RemoveItemByTag(FGameplayTag ItemTag)
{
	if (!ItemTag.IsValid())
	{
		return false;
	}

	const int32 FoundIndex = StoredItems.IndexOfByPredicate([&ItemTag](const USDSInventoryItemDataAsset* Item)
	{
		return Item && Item->ItemTag == ItemTag;
	});

	if (FoundIndex == INDEX_NONE)
	{
		return false;
	}

	StoredItems.RemoveAt(FoundIndex);

	if (!HasItem(ItemTag))
	{
		SyncLooseTagForItem(ItemTag, false);
	}

	if (StoredItems.Num() == 0)
	{
		CurrentEquippedIndex = INDEX_NONE;
	}
	else if (CurrentEquippedIndex >= StoredItems.Num())
	{
		CurrentEquippedIndex = 0;
	}

	OnInventoryChanged.Broadcast();
	BroadcastCurrentObjectChanged();
	return true;
}

USDSInventoryItemDataAsset* USDSInventoryComponent::GetCurrentEquippedObject() const
{
	return StoredItems.IsValidIndex(CurrentEquippedIndex) ? StoredItems[CurrentEquippedIndex].Get() : nullptr;
}

bool USDSInventoryComponent::HasItem(FGameplayTag ItemTag) const
{
	if (!ItemTag.IsValid())
	{
		return false;
	}

	return StoredItems.ContainsByPredicate([&ItemTag](const USDSInventoryItemDataAsset* Item)
	{
		return Item && Item->ItemTag == ItemTag;
	});
}

const TArray<USDSInventoryItemDataAsset*>& USDSInventoryComponent::GetStoredItems() const
{
	return reinterpret_cast<const TArray<USDSInventoryItemDataAsset*>&>(StoredItems);
}

UAbilitySystemComponent* USDSInventoryComponent::GetOwnerASC() const
{
	AActor* Owner = GetOwner();
	if (const IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(Owner))
	{
		return ASI->GetAbilitySystemComponent();
	}
	return Owner ? Owner->FindComponentByClass<UAbilitySystemComponent>() : nullptr;
}

void USDSInventoryComponent::SyncLooseTagForItem(FGameplayTag ItemTag, bool bShouldHaveTag)
{
	if (UAbilitySystemComponent* ASC = GetOwnerASC())
	{
		if (bShouldHaveTag)
		{
			if (!ASC->HasMatchingGameplayTag(ItemTag))
			{
				ASC->AddLooseGameplayTag(ItemTag);
			}
		}
		else
		{
			if (ASC->HasMatchingGameplayTag(ItemTag))
			{
				ASC->RemoveLooseGameplayTag(ItemTag);
			}
		}
	}
}

void USDSInventoryComponent::BroadcastCurrentObjectChanged()
{
	OnCurrentObjectChanged.Broadcast(GetCurrentEquippedObject(), CurrentEquippedIndex, StoredItems.Num());
}
