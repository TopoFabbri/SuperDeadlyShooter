// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "SDSEndingConfigurationDataAsset.generated.h"

/**
 * Defines a single ending outcome tier evaluated from the player's run statistics.
 */
USTRUCT(BlueprintType)
struct SUPERDEADLYSHOOTER_API FSDSEndingTier
{
	GENERATED_BODY()

	/** Gameplay tag identifying this ending tier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ending")
	FGameplayTag EndingIDTag;

	/** Display title shown on the ending screen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ending")
	FText EndingTitle;

	/** Subtitle indicating Bob's assigned role in the Agent Pool. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ending")
	FText AgentPoolRoleSubtitle;

	/** Narrative description explaining Bob's fate in the Agent Pool. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ending", meta=(MultiLine=true))
	FText NarrativeLoreDescription;

	/** Inclusive minimum kill count required for this tier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ending")
	int32 MinKills = 0;

	/** Inclusive maximum kill count for this tier (-1 means unbounded). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ending")
	int32 MaxKills = -1;

	/** Accent color used to theme the ending UI. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ending")
	FLinearColor ThemeColor = FLinearColor::White;
};

/**
 * Data asset mapping kill-count tiers and the game-over state to ending definitions.
 */
UCLASS(BlueprintType)
class SUPERDEADLYSHOOTER_API USDSEndingConfigurationDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Ordered list of victory ending tiers evaluated by kill count. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ending")
	TArray<FSDSEndingTier> EndingTiers;

	/** Ending configuration presented when Bob dies before completing the run. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ending")
	FSDSEndingTier GameOverEnding;

	/** Evaluates and returns the matching ending tier for the given kill count. */
	UFUNCTION(BlueprintPure, Category="Ending")
	FSDSEndingTier EvaluateEndingForKills(int32 KillCount) const;

	/** Creates a transient runtime configuration populated with the default Final A/B/C/Z tiers. */
	static USDSEndingConfigurationDataAsset* CreateDefaultRuntimeConfig(UObject* Outer);
};
