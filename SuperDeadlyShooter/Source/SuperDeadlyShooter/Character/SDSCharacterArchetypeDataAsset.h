// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "SDSCharacterArchetypeDataAsset.generated.h"

class USDSHitZoneDataAsset;
class USkeletalMesh;

/**
 * USDSCharacterArchetypeDataAsset
 * Data asset defining character archetype stats, scale, and debug visualization settings.
 */
UCLASS(BlueprintType)
class SUPERDEADLYSHOOTER_API USDSCharacterArchetypeDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Optional skeletal mesh override for characters using this archetype. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Archetype")
	TObjectPtr<USkeletalMesh> CharacterMesh;

	/** Display name for this character archetype. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Archetype")
	FText ArchetypeName = FText::FromString(TEXT("Default Bob"));

	/** Gameplay tag identifying this archetype. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Archetype")
	FGameplayTag ArchetypeTag;

	/** Maximum health for characters using this archetype. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Archetype")
	float MaxHealth = 100.f;

	/** Base movement speed for characters using this archetype. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Archetype")
	float MoveSpeed = 600.f;

	/** Base melee attack damage for this archetype. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Archetype")
	float BaseMeleeDamage = 25.f;

	/** Base ranged attack damage for this archetype. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Archetype")
	float BaseRangedDamage = 15.f;

	/** Visual scale applied to the character mesh/actor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Archetype")
	FVector VisualScale = FVector::OneVector;

	/** Optional hit-zone damage multiplier override for characters using this archetype. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Archetype|Combat")
	TObjectPtr<USDSHitZoneDataAsset> HitZoneConfigOverride;

	/** Debug color used for visualization and prototyping. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Archetype")
	FLinearColor DebugColor = FLinearColor::Green;

	/** Creates and populates a transient or outer-owned runtime archetype preset instance. */
	UFUNCTION(BlueprintCallable, Category = "Archetype")
	static USDSCharacterArchetypeDataAsset* CreateRuntimePreset(
		UObject* Outer,
		const FText& InName,
		float InMaxHealth,
		float InMoveSpeed,
		float InMeleeDamage,
		float InRangedDamage,
		const FLinearColor& InColor);
};
