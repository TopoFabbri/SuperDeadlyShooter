// Copyright Epic Games, Inc. All Rights Reserved.

#include "Endings/SDSEndingConfigurationDataAsset.h"

#include "Core/SDSGameplayTags.h"

FSDSEndingTier USDSEndingConfigurationDataAsset::EvaluateEndingForKills(int32 KillCount) const
{
	for (const FSDSEndingTier& Tier : EndingTiers)
	{
		if (KillCount >= Tier.MinKills && (Tier.MaxKills < 0 || KillCount <= Tier.MaxKills))
		{
			return Tier;
		}
	}

	const FSDSEndingTier* BestFallback = nullptr;
	for (const FSDSEndingTier& Tier : EndingTiers)
	{
		if (Tier.MinKills <= KillCount && (!BestFallback || Tier.MinKills > BestFallback->MinKills))
		{
			BestFallback = &Tier;
		}
	}

	if (BestFallback)
	{
		return *BestFallback;
	}

	if (EndingTiers.Num() > 0)
	{
		return EndingTiers[0];
	}

	return FSDSEndingTier();
}

USDSEndingConfigurationDataAsset* USDSEndingConfigurationDataAsset::CreateDefaultRuntimeConfig(UObject* Outer)
{
	UObject* ResolvedOuter = Outer ? Outer : GetTransientPackage();
	USDSEndingConfigurationDataAsset* Config = NewObject<USDSEndingConfigurationDataAsset>(ResolvedOuter);

	FSDSEndingTier FinalA;
	FinalA.EndingIDTag = SDSGameplayTags::Ending_FinalA;
	FinalA.EndingTitle = FText::FromString(TEXT("FINAL A - FISH PARTICLE"));
	FinalA.AgentPoolRoleSubtitle = FText::FromString(TEXT("Agent Pool Role: Background Fish Particle"));
	FinalA.NarrativeLoreDescription = FText::FromString(
		TEXT("Bob slipped through the facility with minimal engagement. Deemed low-impact by the Agent Pool, his consciousness is assigned to a background fish particle school, drifting endlessly out of focus.")
	);
	FinalA.MinKills = 0;
	FinalA.MaxKills = 20;
	FinalA.ThemeColor = FLinearColor(0.15f, 0.85f, 1.0f, 1.0f);

	FSDSEndingTier FinalB;
	FinalB.EndingIDTag = SDSGameplayTags::Ending_FinalB;
	FinalB.EndingTitle = FText::FromString(TEXT("FINAL B - RANDOM NPC"));
	FinalB.AgentPoolRoleSubtitle = FText::FromString(TEXT("Agent Pool Role: Unnamed Background NPC"));
	FinalB.NarrativeLoreDescription = FText::FromString(
		TEXT("Bob proved capable under fire, yet stopped short of total dominance. The Agent Pool promotes him out of particle duty and deploys him as an unnamed background NPC patrolling another simulation.")
	);
	FinalB.MinKills = 21;
	FinalB.MaxKills = 50;
	FinalB.ThemeColor = FLinearColor(1.0f, 0.75f, 0.15f, 1.0f);

	FSDSEndingTier FinalBPlus;
	FinalBPlus.EndingIDTag = SDSGameplayTags::Ending_FinalBPlus;
	FinalBPlus.EndingTitle = FText::FromString(TEXT("FINAL B+ - MINI-BOSS"));
	FinalBPlus.AgentPoolRoleSubtitle = FText::FromString(TEXT("Agent Pool Role: Act II Sub-Boss"));
	FinalBPlus.NarrativeLoreDescription = FText::FromString(
		TEXT("Bob carved through dozens of threats, outgrowing mere background NPC duty. The Agent Pool assigns him a dedicated arena as an Act II Sub-Boss—feared by casuals, yet still one tier shy of Protagonist.")
	);
	FinalBPlus.MinKills = 51;
	FinalBPlus.MaxKills = 100;
	FinalBPlus.ThemeColor = FLinearColor(1.0f, 0.45f, 0.1f, 1.0f);

	FSDSEndingTier FinalC;
	FinalC.EndingIDTag = SDSGameplayTags::Ending_FinalC;
	FinalC.EndingTitle = FText::FromString(TEXT("FINAL C - MAIN CHARACTER"));
	FinalC.AgentPoolRoleSubtitle = FText::FromString(TEXT("Agent Pool Role: Protagonist of Main Reality"));
	FinalC.NarrativeLoreDescription = FText::FromString(
		TEXT("Bob eliminated every threat standing in his path and shattered the Agent Pool's metrics. Escaping disposable instancing forever, he claims the lead slot as Protagonist of Main Reality.")
	);
	FinalC.MinKills = 101;
	FinalC.MaxKills = -1;
	FinalC.ThemeColor = FLinearColor(0.25f, 1.0f, 0.45f, 1.0f);

	Config->EndingTiers = { FinalA, FinalB, FinalBPlus, FinalC };

	FSDSEndingTier FinalZ;
	FinalZ.EndingIDTag = SDSGameplayTags::Ending_FinalZ;
	FinalZ.EndingTitle = FText::FromString(TEXT("FINAL Z - GARBAGE COLLECTED"));
	FinalZ.AgentPoolRoleSubtitle = FText::FromString(TEXT("Agent Pool Role: Deallocated Memory"));
	FinalZ.NarrativeLoreDescription = FText::FromString(
		TEXT("Bob fell before reaching extraction. With no active references remaining, the Agent Pool marks his instance stale and reclaims his memory during the next garbage collection pass.")
	);
	FinalZ.MinKills = 0;
	FinalZ.MaxKills = -1;
	FinalZ.ThemeColor = FLinearColor(1.0f, 0.15f, 0.15f, 1.0f);

	Config->GameOverEnding = FinalZ;

	return Config;
}
