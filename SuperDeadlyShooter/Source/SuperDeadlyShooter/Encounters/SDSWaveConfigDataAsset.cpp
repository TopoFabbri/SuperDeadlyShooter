#include "Encounters/SDSWaveConfigDataAsset.h"

#include "AI/SDSEnemyArchetypeDataAsset.h"
#include "AI/SDSEnemyMeleeAttackBehavior.h"
#include "AI/SDSEnemyRangedAttackBehavior.h"
#include "Pickups/SDSLootTableDataAsset.h"
#include "Pickups/SDSPickupDataAsset.h"
#include "UObject/Package.h"

USDSEnemyArchetypeDataAsset* USDSWaveConfigDataAsset::RollEnemyArchetype(int32 CurrentKillCount) const
{
	TArray<const FSDSWeightedEnemyEntry*> EligibleEntries;
	float TotalWeight = 0.0f;

	for (const FSDSWeightedEnemyEntry& Entry : EnemyPool)
	{
		if (Entry.EnemyArchetype != nullptr && Entry.Weight > 0.0f && CurrentKillCount >= Entry.MinKillsToUnlock)
		{
			EligibleEntries.Add(&Entry);
			TotalWeight += Entry.Weight;
		}
	}

	if (EligibleEntries.IsEmpty() || TotalWeight <= 0.0f)
	{
		return nullptr;
	}

	float Roll = FMath::FRandRange(0.0f, TotalWeight);
	for (const FSDSWeightedEnemyEntry* Entry : EligibleEntries)
	{
		Roll -= Entry->Weight;
		if (Roll <= 0.0f)
		{
			return Entry->EnemyArchetype.Get();
		}
	}

	return EligibleEntries.Last()->EnemyArchetype.Get();
}

int32 USDSWaveConfigDataAsset::GetEffectiveMaxConcurrentEnemies(int32 CurrentKillCount) const
{
	if (!bEscalateWithKills)
	{
		return FMath::Max(1, MaxConcurrentEnemies);
	}

	const int32 ExtraSlots = FMath::Max(0, CurrentKillCount) / FMath::Max(1, KillsPerExtraConcurrentSlot);
	return FMath::Clamp(
		MaxConcurrentEnemies + ExtraSlots,
		1,
		FMath::Max(MaxConcurrentEnemies, MaxEscalatedConcurrentEnemies));
}

USDSWaveConfigDataAsset* USDSWaveConfigDataAsset::CreateDefaultPurgatoryWaveConfig(UObject* Outer)
{
	UObject* EffectiveOuter = Outer ? Outer : GetTransientPackage();
	USDSWaveConfigDataAsset* Config = NewObject<USDSWaveConfigDataAsset>(EffectiveOuter);
	if (!Config)
	{
		return nullptr;
	}

	USDSLootTableDataAsset* SharedLootTable = NewObject<USDSLootTableDataAsset>(Config);
	if (SharedLootTable)
	{
		SharedLootTable->OverallDropChance = 0.65f;

		FSDSLootTableEntry HealthEntry;
		HealthEntry.PickupData = USDSPickupDataAsset::CreateDefaultHealthPackPreset(SharedLootTable);
		HealthEntry.Weight = 1.0f;
		SharedLootTable->Entries.Add(HealthEntry);

		FSDSLootTableEntry AmmoEntry;
		AmmoEntry.PickupData = USDSPickupDataAsset::CreateDefaultMainArmAmmoPreset(SharedLootTable);
		AmmoEntry.Weight = 1.0f;
		SharedLootTable->Entries.Add(AmmoEntry);
	}

	auto AddEnemyPreset = [Config, SharedLootTable](
		const TCHAR* Name,
		float MaxHP,
		float Speed,
		float MeleeDmg,
		const FLinearColor& Color,
		float AggroRadius,
		float AttackRange,
		const FVector& VisualScale,
		float Weight,
		int32 MinKillsToUnlock)
	{
		USDSEnemyArchetypeDataAsset* Archetype = USDSEnemyArchetypeDataAsset::CreateRuntimeEnemyPreset(
			Config,
			FText::FromString(Name),
			MaxHP,
			Speed,
			MeleeDmg,
			0.0f,
			Color,
			AggroRadius,
			AttackRange);

		if (!Archetype)
		{
			return;
		}

		Archetype->VisualScale = VisualScale;
		Archetype->LootTable = SharedLootTable;

		USDSEnemyMeleeAttackBehavior* MeleeBehavior = NewObject<USDSEnemyMeleeAttackBehavior>(Archetype);
		if (MeleeBehavior)
		{
			MeleeBehavior->AttackRange = AttackRange;
			MeleeBehavior->FallbackDamage = MeleeDmg;
			Archetype->AttackBehavior = MeleeBehavior;
		}

		FSDSWeightedEnemyEntry PoolEntry;
		PoolEntry.EnemyArchetype = Archetype;
		PoolEntry.Weight = Weight;
		PoolEntry.MinKillsToUnlock = MinKillsToUnlock;
		Config->EnemyPool.Add(PoolEntry);
	};

	AddEnemyPreset(
		TEXT("Melee Stalker"),
		50.0f,
		420.0f,
		15.0f,
		FLinearColor(0.95f, 0.25f, 0.1f, 1.0f),
		2200.0f,
		160.0f,
		FVector::OneVector,
		2.0f,
		0);

	AddEnemyPreset(
		TEXT("Fast Ghoul"),
		40.0f,
		540.0f,
		12.0f,
		FLinearColor(1.0f, 0.45f, 0.1f, 1.0f),
		2400.0f,
		150.0f,
		FVector(0.85f, 0.85f, 0.9f),
		1.5f,
		0);

	AddEnemyPreset(
		TEXT("Slow Brute"),
		110.0f,
		290.0f,
		25.0f,
		FLinearColor(0.6f, 0.15f, 0.95f, 1.0f),
		2200.0f,
		175.0f,
		FVector(1.3f, 1.3f, 1.25f),
		1.0f,
		5);

	auto AddRangedPreset = [Config, SharedLootTable](
		const TCHAR* Name,
		float MaxHP,
		float Speed,
		float RangedDmg,
		const FLinearColor& Color,
		float AggroRadius,
		float AttackRange,
		float PreferredRange,
		float Cooldown,
		ESDSRangedFireMode FireMode,
		int32 BurstCount,
		float SpreadDeg,
		bool bBounce,
		const FVector& VisualScale,
		float Weight,
		int32 MinKillsToUnlock)
	{
		USDSEnemyArchetypeDataAsset* Archetype = USDSEnemyArchetypeDataAsset::CreateRuntimeEnemyPreset(
			Config,
			FText::FromString(Name),
			MaxHP,
			Speed,
			0.0f,
			RangedDmg,
			Color,
			AggroRadius,
			AttackRange);

		if (!Archetype)
		{
			return;
		}

		Archetype->LoseSightRadius = AggroRadius + 800.0f;
		Archetype->AttackCooldown = Cooldown;
		Archetype->VisualScale = VisualScale;
		Archetype->LootTable = SharedLootTable;

		USDSEnemyRangedAttackBehavior* RangedBehavior = NewObject<USDSEnemyRangedAttackBehavior>(Archetype);
		if (RangedBehavior)
		{
			RangedBehavior->FireMode = FireMode;
			RangedBehavior->AttackRange = AttackRange;
			RangedBehavior->PreferredCombatRange = PreferredRange;
			RangedBehavior->AttackCooldown = Cooldown;
			RangedBehavior->BurstCount = BurstCount;
			RangedBehavior->AccuracySpread = SpreadDeg;
			RangedBehavior->FallbackDamage = RangedDmg;
			RangedBehavior->bProjectileBounce = bBounce;
			Archetype->AttackBehavior = RangedBehavior;
		}

		FSDSWeightedEnemyEntry PoolEntry;
		PoolEntry.EnemyArchetype = Archetype;
		PoolEntry.Weight = Weight;
		PoolEntry.MinKillsToUnlock = MinKillsToUnlock;
		Config->EnemyPool.Add(PoolEntry);
	};

	AddRangedPreset(
		TEXT("Purgatory Sentinel"),
		65.0f,
		340.0f,
		12.0f,
		FLinearColor(0.95f, 0.15f, 0.45f, 1.0f),
		2400.0f,
		1350.0f,
		950.0f,
		2.0f,
		ESDSRangedFireMode::Trace,
		2,
		2.0f,
		false,
		FVector(0.95f, 0.95f, 1.15f),
		1.2f,
		0);

	AddRangedPreset(
		TEXT("Purgatory Bombardier"),
		95.0f,
		260.0f,
		22.0f,
		FLinearColor(1.0f, 0.55f, 0.05f, 1.0f),
		2400.0f,
		1450.0f,
		1050.0f,
		2.8f,
		ESDSRangedFireMode::Projectile,
		1,
		3.0f,
		true,
		FVector(1.25f, 1.25f, 1.15f),
		0.8f,
		5);

	return Config;
}
