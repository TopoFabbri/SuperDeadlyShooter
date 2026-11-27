#include "Quest/SDSSurvivalTimerUnlockCondition.h"

#include "Core/SDSGameplayTags.h"
#include "Encounters/SDSEncounterDirector.h"
#include "EngineUtils.h"

USDSSurvivalTimerUnlockCondition::USDSSurvivalTimerUnlockCondition()
{
	RemainingSeconds = SurvivalDurationSeconds;
}

bool USDSSurvivalTimerUnlockCondition::IsConditionMet_Implementation(const AActor* Instigator) const
{
	return RemainingSeconds <= 0.0f;
}

FText USDSSurvivalTimerUnlockCondition::GetFailureMessage_Implementation() const
{
	const int32 SecondsLeft = FMath::Max(0, FMath::CeilToInt(RemainingSeconds));
	return FText::Format(
		NSLOCTEXT("SDSQuest", "SurvivalTimerLocked", "Survive {0}s more to unlock"),
		FText::AsNumber(SecondsLeft));
}

FGameplayTag USDSSurvivalTimerUnlockCondition::GetConditionTag_Implementation() const
{
	return SDSGameplayTags::Quest_Door_Timer;
}

void USDSSurvivalTimerUnlockCondition::TickCondition_Implementation(float DeltaTime, AActor* OwnerActor)
{
	if (!bInitialized)
	{
		RemainingSeconds = SurvivalDurationSeconds;
		bInitialized = true;
	}

	if (bTimerActive && RemainingSeconds > 0.0f)
	{
		RemainingSeconds = FMath::Max(0.0f, RemainingSeconds - DeltaTime);
	}

	if (bEscalationEnabled && !bEscalationTriggered && RemainingSeconds <= EscalationThresholdSeconds)
	{
		bEscalationTriggered = true;
		ApplyEscalationBonus(OwnerActor, EscalationBonusConcurrentSlots);
	}
}

void USDSSurvivalTimerUnlockCondition::ResetCondition_Implementation()
{
	RemainingSeconds = SurvivalDurationSeconds;
	bInitialized = true;
	bEscalationTriggered = false;
}

void USDSSurvivalTimerUnlockCondition::FastForwardToSeconds(float TargetRemainingSeconds)
{
	RemainingSeconds = FMath::Max(0.0f, TargetRemainingSeconds);
	bInitialized = true;
}

void USDSSurvivalTimerUnlockCondition::ApplyEscalationBonus(AActor* OwnerActor, int32 BonusSlots) const
{
	UWorld* World = OwnerActor ? OwnerActor->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	for (TActorIterator<ASDSEncounterDirector> It(World); It; ++It)
	{
		if (ASDSEncounterDirector* Director = *It)
		{
			Director->SetSurvivalBonusConcurrentSlots(BonusSlots);
		}
	}
}
