#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Interaction/SDSInteractableInterface.h"
#include "SDSDestinyDoor.generated.h"

class UNiagaraComponent;
class UPointLightComponent;
class USoundBase;
class USDSDoorUnlockCondition;
class UStaticMeshComponent;
class UTextRenderComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSDSOnPlayerEscapedPurgatorySignature, AActor*, EscapingPlayer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSDSOnSurvivalTimerUpdatedSignature, float, RemainingSeconds, bool, bTimerCompleted);

/**
 * Destiny Door that blocks escape until UnlockConditions are satisfied.
 * Implements ISDSInteractableInterface with live lock indicator and smooth hinge swing.
 */
UCLASS(Blueprintable)
class SUPERDEADLYSHOOTER_API ASDSDestinyDoor : public AActor, public ISDSInteractableInterface
{
	GENERATED_BODY()

public:
	ASDSDestinyDoor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	// ~ISDSInteractableInterface
	virtual bool CanInteract_Implementation(AActor* InteractingActor, FGameplayTag& OutFailReason) const override;
	virtual void Interact_Implementation(AActor* InteractingActor) override;
	virtual FText GetInteractableDisplayName_Implementation() const override;
	virtual FText GetActionPromptText_Implementation() const override;
	virtual FText GetInteractionFailMessage_Implementation(AActor* InteractingActor, FGameplayTag FailReason) const override;
	virtual USoundBase* GetInteractionFailSound_Implementation(AActor* InteractingActor, FGameplayTag FailReason) const override;
	// ~End ISDSInteractableInterface

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> DoorFrameMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> DoorHingePivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> DoorPanelMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> LockIndicatorMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> LockIndicatorLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTextRenderComponent> DoorStatusLabel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNiagaraComponent> DoorAuraComponent;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category = "Quest|Door")
	TArray<TObjectPtr<USDSDoorUnlockCondition>> UnlockConditions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Door")
	bool bRequireAllConditions = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Door")
	bool bEnableSurvivalTimer = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Door", meta = (ClampMin = "10.0", ClampMax = "170.0"))
	float DoorSwingAngle = 95.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Door", meta = (ClampMin = "0.5"))
	float DoorSwingSpeed = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Audio")
	TObjectPtr<USoundBase> UnlockSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Audio")
	TObjectPtr<USoundBase> OpenSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Audio")
	TObjectPtr<USoundBase> LockedSound;

	UPROPERTY(BlueprintAssignable, Category = "Quest|Events")
	FSDSOnPlayerEscapedPurgatorySignature OnPlayerEscapedPurgatory;

	UPROPERTY(BlueprintAssignable, Category = "Quest|Events")
	FSDSOnSurvivalTimerUpdatedSignature OnSurvivalTimerUpdated;

	/** Resets the door back to closed state so it can be re-tested in the same PIE session. */
	UFUNCTION(BlueprintCallable, Category = "Quest|Door")
	void ResetDoorState();

	UFUNCTION(BlueprintPure, Category = "Quest|Door")
	float GetSurvivalTimerRemainingSeconds() const;

private:
	bool EvaluateConditions(const AActor* InteractingActor, FText* OutFirstFailure = nullptr) const;
	void UpdateLockVisuals(bool bUnlocked);

	bool bIsUnlocked = false;
	bool bIsOpened = false;
	float ConditionCheckTimer = 0.0f;
	float CurrentSwingAngle = 0.0f;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> LockIndicatorMat;
};
