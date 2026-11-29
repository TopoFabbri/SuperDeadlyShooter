#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Interface.h"
#include "SDSInteractableInterface.generated.h"

class USoundBase;

UINTERFACE(MinimalAPI, BlueprintType)
class USDSInteractableInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Interface for world objects or components that can be manually interacted with via aim-ray.
 */
class SUPERDEADLYSHOOTER_API ISDSInteractableInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	bool CanInteract(AActor* Instigator, FGameplayTag& OutFailReason) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void Interact(AActor* Instigator);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	FText GetInteractableDisplayName() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	FText GetActionPromptText() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	FText GetInteractionFailMessage(AActor* Instigator, FGameplayTag FailReason) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	USoundBase* GetInteractionFailSound(AActor* Instigator, FGameplayTag FailReason) const;
};
