#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SDSInteractionScannerComponent.generated.h"

class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FSDSOnFocusedInteractableChangedSignature, bool, bHasTarget, const FText&, DisplayName, const FText&, ActionPrompt);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSDSOnInteractionFeedbackSignature, const FText&, FeedbackMessage);

/**
 * Performs a center-screen camera line trace each tick to detect ISDSInteractableInterface targets
 * and executes interaction on demand.
 */
UCLASS(ClassGroup = (Interaction), meta = (BlueprintSpawnableComponent))
class SUPERDEADLYSHOOTER_API USDSInteractionScannerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USDSInteractionScannerComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Interaction")
	bool TryInteract();

	UFUNCTION(BlueprintPure, Category = "Interaction")
	UObject* GetFocusedInteractable() const { return FocusedInteractable.Get(); }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction", meta = (ClampMin = "50.0"))
	float InteractionDistance = 350.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Audio")
	TObjectPtr<USoundBase> DefaultInteractFailSound;

	UPROPERTY(BlueprintAssignable, Category = "Interaction|Events")
	FSDSOnFocusedInteractableChangedSignature OnFocusedInteractableChanged;

	UPROPERTY(BlueprintAssignable, Category = "Interaction|Events")
	FSDSOnInteractionFeedbackSignature OnInteractionFeedback;

private:
	void UpdateFocusFromTrace();
	UObject* ResolveInteractableFromActor(AActor* HitActor) const;
	void BroadcastFocusState(bool bHasTarget, const FText& DisplayName, const FText& ActionPrompt);

	TWeakObjectPtr<UObject> FocusedInteractable;
	FText LastDisplayName;
	FText LastActionPrompt;
	bool bHadFocusedTarget = false;
};
