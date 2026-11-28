#pragma once

#include "CoreMinimal.h"
#include "Quest/SDSDoorUnlockCondition.h"
#include "SDSSurvivalTimerUnlockCondition.generated.h"

/**
 * Unlock condition that unlocks ASDSDestinyDoor after surviving for SurvivalDurationSeconds.
 * Optionally escalates ASDSEncounterDirector concurrent enemy slots when remaining time drops below threshold.
 */
UCLASS(Blueprintable, EditInlineNew)
class SUPERDEADLYSHOOTER_API USDSSurvivalTimerUnlockCondition : public USDSDoorUnlockCondition
{
	GENERATED_BODY()

public:
	USDSSurvivalTimerUnlockCondition();

	virtual bool IsConditionMet_Implementation(const AActor* Instigator) const override;
	virtual FText GetFailureMessage_Implementation() const override;
	virtual FGameplayTag GetConditionTag_Implementation() const override;
	virtual void TickCondition_Implementation(float DeltaTime, AActor* OwnerActor) override;
	virtual void ResetCondition_Implementation() override;

	UFUNCTION(BlueprintCallable, Category = "Quest|Door")
	void FastForwardToSeconds(float TargetRemainingSeconds);

	UFUNCTION(BlueprintPure, Category = "Quest|Door")
	float GetRemainingSeconds() const { return RemainingSeconds; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UnlockCondition|Survival", meta = (ClampMin = "1.0"))
	float SurvivalDurationSeconds = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UnlockCondition|Survival")
	bool bTimerActive = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UnlockCondition|Survival")
	bool bEscalationEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UnlockCondition|Survival", meta = (ClampMin = "0.0"))
	float EscalationThresholdSeconds = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UnlockCondition|Survival", meta = (ClampMin = "0"))
	int32 EscalationBonusConcurrentSlots = 2;

private:
	void ApplyEscalationBonus(AActor* OwnerActor, int32 BonusSlots) const;

	float RemainingSeconds = 120.0f;
	bool bInitialized = false;
	bool bEscalationTriggered = false;
};
