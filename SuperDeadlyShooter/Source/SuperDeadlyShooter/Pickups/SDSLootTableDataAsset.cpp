#include "Pickups/SDSLootTableDataAsset.h"

#include "Pickups/SDSPickupDataAsset.h"

USDSPickupDataAsset* USDSLootTableDataAsset::RollLoot() const
{
	if (Entries.Num() == 0 || OverallDropChance <= 0.0f)
	{
		return nullptr;
	}

	if (OverallDropChance < 1.0f && FMath::FRand() > OverallDropChance)
	{
		return nullptr;
	}

	TArray<const FSDSLootTableEntry*> EligibleEntries;
	float TotalWeight = 0.0f;

	for (const FSDSLootTableEntry& Entry : Entries)
	{
		if (!Entry.PickupData || Entry.Weight <= 0.0f)
		{
			continue;
		}

		const float EffectiveChance = Entry.DropChanceOverride >= 0.0f
			? Entry.DropChanceOverride
			: Entry.PickupData->DropProbability;

		if (EffectiveChance <= 0.0f)
		{
			continue;
		}

		if (EffectiveChance < 1.0f && FMath::FRand() > EffectiveChance)
		{
			continue;
		}

		EligibleEntries.Add(&Entry);
		TotalWeight += Entry.Weight;
	}

	if (EligibleEntries.Num() == 0 || TotalWeight <= 0.0f)
	{
		return nullptr;
	}

	const float Roll = FMath::FRandRange(0.0f, TotalWeight);
	float Accumulated = 0.0f;

	for (const FSDSLootTableEntry* Entry : EligibleEntries)
	{
		Accumulated += Entry->Weight;
		if (Roll <= Accumulated)
		{
			return Entry->PickupData;
		}
	}

	return EligibleEntries.Last()->PickupData;
}

USDSLootTableDataAsset* USDSLootTableDataAsset::CreateGuaranteedLootTablePreset(
	UObject* Outer,
	USDSPickupDataAsset* GuaranteedPickup)
{
	UObject* ResolvedOuter = Outer ? Outer : GetTransientPackage();
	USDSLootTableDataAsset* Table = NewObject<USDSLootTableDataAsset>(ResolvedOuter);
	Table->OverallDropChance = 1.0f;

	if (GuaranteedPickup)
	{
		FSDSLootTableEntry Entry;
		Entry.PickupData = GuaranteedPickup;
		Entry.Weight = 1.0f;
		Entry.DropChanceOverride = 1.0f;
		Table->Entries.Add(Entry);
	}

	return Table;
}
