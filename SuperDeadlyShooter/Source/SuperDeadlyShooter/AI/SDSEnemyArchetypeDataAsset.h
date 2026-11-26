#pragma once

#include "CoreMinimal.h"
#include "Character/SDSCharacterArchetypeDataAsset.h"
#include "SDSEnemyArchetypeDataAsset.generated.h"

class USDSLootTableDataAsset;
class USDSEnemyAttackBehavior;

/**
 * Enemy archetype extending USDSCharacterArchetypeDataAsset with AI perception, combat range, loot table, and attack behavior.
 */
UCLASS(BlueprintType)
class SUPERDEADLYSHOOTER_API USDSEnemyArchetypeDataAsset : public USDSCharacterArchetypeDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|AI")
	float AggroRadius = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|AI")
	float LoseSightRadius = 2200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat")
	float AttackRange = 160.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat")
	float AttackCooldown = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Loot")
	TObjectPtr<USDSLootTableDataAsset> LootTable;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Enemy|Combat")
	TObjectPtr<USDSEnemyAttackBehavior> AttackBehavior;

	UFUNCTION(BlueprintCallable, Category = "Enemy|Archetype")
	static USDSEnemyArchetypeDataAsset* CreateRuntimeEnemyPreset(
		UObject* Outer,
		const FText& InName,
		float InMaxHealth,
		float InMoveSpeed,
		float InMeleeDamage,
		float InRangedDamage,
		const FLinearColor& InColor,
		float InAggroRadius = 1500.f,
		float InAttackRange = 160.f);
};
