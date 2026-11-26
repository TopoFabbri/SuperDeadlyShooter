#include "AI/SDSEnemyArchetypeDataAsset.h"
#include "AI/SDSEnemyAttackBehavior.h"
#include "Pickups/SDSLootTableDataAsset.h"

USDSEnemyArchetypeDataAsset* USDSEnemyArchetypeDataAsset::CreateRuntimeEnemyPreset(
	UObject* Outer,
	const FText& InName,
	float InMaxHealth,
	float InMoveSpeed,
	float InMeleeDamage,
	float InRangedDamage,
	const FLinearColor& InColor,
	float InAggroRadius,
	float InAttackRange)
{
	UObject* EffectiveOuter = Outer ? Outer : GetTransientPackage();
	USDSEnemyArchetypeDataAsset* Preset = NewObject<USDSEnemyArchetypeDataAsset>(EffectiveOuter);
	if (Preset)
	{
		Preset->ArchetypeName = InName;
		Preset->MaxHealth = InMaxHealth;
		Preset->MoveSpeed = InMoveSpeed;
		Preset->BaseMeleeDamage = InMeleeDamage;
		Preset->BaseRangedDamage = InRangedDamage;
		Preset->DebugColor = InColor;
		Preset->AggroRadius = InAggroRadius;
		Preset->LoseSightRadius = InAggroRadius * 1.5f;
		Preset->AttackRange = InAttackRange;
	}
	return Preset;
}
