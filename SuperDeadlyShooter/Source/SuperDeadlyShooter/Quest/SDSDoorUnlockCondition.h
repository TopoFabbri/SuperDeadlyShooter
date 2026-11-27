#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/NoExportTypes.h"
#include "SDSDoorUnlockCondition.generated.h"

/**
 * Abstract strategy object representing a single unlock condition for ASDSDestinyDoor.
 * Designers can subclass or configure instances inline on the door actor.
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced)
class SUPERDEADLYSHOOTER_API USDSDoorUnlockCondition : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Quest|Door")
	bool IsConditionMet(const AActor* Instigator) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Quest|Door")
	FText GetFailureMessage() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Quest|Door")
	FGameplayTag GetConditionTag() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Quest|Door")
	void TickCondition(float DeltaTime, AActor* OwnerActor);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Quest|Door")
	void ResetCondition();
};
