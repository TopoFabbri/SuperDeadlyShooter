#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Quest/SDSDoorUnlockCondition.h"
#include "SDSKeyDoorUnlockCondition.generated.h"

/**
 * Unlock condition that checks whether the instigator's AbilitySystemComponent
 * has the required key GameplayTag (e.g. Item.Key.0001).
 */
UCLASS(Blueprintable, EditInlineNew, DefaultToInstanced)
class SUPERDEADLYSHOOTER_API USDSKeyDoorUnlockCondition : public USDSDoorUnlockCondition
{
	GENERATED_BODY()

public:
	USDSKeyDoorUnlockCondition();

	virtual bool IsConditionMet_Implementation(const AActor* Instigator) const override;
	virtual FText GetFailureMessage_Implementation() const override;
	virtual FGameplayTag GetConditionTag_Implementation() const override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UnlockCondition")
	FGameplayTag RequiredKeyTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UnlockCondition")
	FText MissingKeyMessage;
};
