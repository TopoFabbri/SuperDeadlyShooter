#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Interaction/SDSInteractableInterface.h"
#include "SDSInteractableComponent.generated.h"

class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSDSOnInteractedSignature, AActor*, Instigator, bool, bNewActivatedState);

/**
 * Reusable component that makes an actor interactable with smooth procedural transform interpolation
 * and extensibility hooks for inventory/puzzle requirements.
 */
UCLASS(ClassGroup = (Interaction), meta = (BlueprintSpawnableComponent))
class SUPERDEADLYSHOOTER_API USDSInteractableComponent : public UActorComponent, public ISDSInteractableInterface
{
	GENERATED_BODY()

public:
	USDSInteractableComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ~ISDSInteractableInterface
	virtual bool CanInteract_Implementation(AActor* Instigator, FGameplayTag& OutFailReason) const override;
	virtual void Interact_Implementation(AActor* Instigator) override;
	virtual FText GetInteractableDisplayName_Implementation() const override;
	virtual FText GetActionPromptText_Implementation() const override;
	virtual FText GetInteractionFailMessage_Implementation(AActor* Instigator, FGameplayTag FailReason) const override;
	// ~End ISDSInteractableInterface

	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void SetTargetComponentToMove(USceneComponent* InTarget);

	UFUNCTION(BlueprintPure, Category = "Interaction")
	bool IsActivated() const { return bIsActivated; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|UI")
	FText InteractableDisplayName = NSLOCTEXT("SDSInteraction", "DefaultName", "Interactable");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|UI")
	FText ActionPromptText = NSLOCTEXT("SDSInteraction", "DefaultAction", "Open");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|UI")
	FText ActivatedActionPromptText = NSLOCTEXT("SDSInteraction", "DefaultActivatedAction", "Close");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Behavior")
	bool bCanToggleOnOff = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Behavior")
	bool bIsActivated = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Transform")
	TObjectPtr<USceneComponent> TargetComponentToMove;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Transform")
	FVector ActivatedRelativeLocationOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Transform")
	FRotator ActivatedRelativeRotationOffset = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Transform", meta = (ClampMin = "0.1"))
	float InterpSpeed = 8.0f;

	// Session 18 Extensibility Hooks
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Puzzle")
	FGameplayTag RequiredEquippedItemTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Puzzle")
	FText WrongCombinationText = NSLOCTEXT("SDSInteraction", "WrongCombination", "Wrong Combination");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Puzzle")
	bool bConsumeEquippedItemOnSuccess = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Puzzle")
	bool bRequiresExternalActivation = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Puzzle")
	TArray<TObjectPtr<AActor>> LinkedTargetActorsToActivate;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Audio")
	TObjectPtr<USoundBase> InteractSuccessSound;

	UFUNCTION(BlueprintCallable, Category = "Interaction|Puzzle")
	void ActivateFromLink(AActor* Instigator);

	UPROPERTY(BlueprintAssignable, Category = "Interaction|Events")
	FSDSOnInteractedSignature OnInteracted;

private:
	void CaptureInitialTransform();

	FVector InitialRelativeLocation = FVector::ZeroVector;
	FRotator InitialRelativeRotation = FRotator::ZeroRotator;
	bool bHasCapturedInitialTransform = false;
};
